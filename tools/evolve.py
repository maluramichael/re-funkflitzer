"""Genetic search over behaviour preserving source mutations of all functions below 100 %.

uv run tools/evolve.py run <seconds> [address ...] [--src <dir>]   search; state in .local/evolve, a restart resumes
uv run tools/evolve.py report                                      best score per function
uv run tools/evolve.py apply                                       take over improvements that tools/check.py confirms
uv run tools/evolve.py test                                        self-check of parser and mutations

Scores are our own instruction comparison (one file compiled, addresses blanked), only check.py counts.
"""

import copy
import difflib
import hashlib
import io
import json
import os
import random
import re
import shutil
import struct
import subprocess
import sys
import tarfile
import threading
import time
from concurrent.futures import FIRST_COMPLETED, ThreadPoolExecutor, wait

from capstone import CS_ARCH_X86, CS_MODE_32, Cs

import build
import check
import variants

ROOT = build.ROOT
WORK = ROOT / ".local/evolve"
POPULATION = 12
COMPILERS = 20

# ---------------------------------------------------------------- statement tree
# ['s', text] statement, ['c', text] comment or label, ['b', items] block,
# ['if', cond, then, else], ['for', init, cond, inc, body], ['while', cond, body],
# ['switch', expr, body], ['do', body, cond]


def skip_token(text, i):
    """Index after the comment, string or character literal starting at i, else i + 1."""
    two = text[i : i + 2]
    if two == "//":
        end = text.find("\n", i)
        return len(text) if end < 0 else end
    if two == "/*":
        return text.find("*/", i + 2) + 2
    if text[i] in "\"'":
        j = i + 1
        while text[j] != text[i]:
            j += 2 if text[j] == "\\" else 1
        return j + 1
    return i + 1


def closing(text, i):
    """Index of the bracket that closes the one at i."""
    depth = 0
    while i < len(text):
        if text[i] in "([{":
            depth += 1
        elif text[i] in ")]}":
            depth -= 1
            if not depth:
                return i
        i = skip_token(text, i)
    raise ValueError("unbalanced")


def split_top(text, sep):
    parts, depth, start, i = [], 0, 0, 0
    while i < len(text):
        c = text[i]
        depth += c in "([{"
        depth -= c in ")]}"
        if c == sep and not depth:
            parts.append(text[start:i])
            start = i + 1
        i = skip_token(text, i)
    return parts + [text[start:]]


class Parser:
    def __init__(self, text):
        self.text, self.i = text, 0

    def space(self):
        while self.i < len(self.text) and self.text[self.i].isspace():
            self.i += 1

    def word(self, word):
        self.space()
        if re.match(word + r"\b", self.text[self.i :]):
            self.i += len(word)
            return True
        return False

    def paren(self):
        self.space()
        end = closing(self.text, self.i)
        inner, self.i = self.text[self.i + 1 : end], end + 1
        return inner.strip()

    def items(self):
        out = []
        while True:
            self.space()
            if self.i >= len(self.text):
                return out
            out.append(self.statement())

    def statement(self):
        self.space()
        text, i = self.text, self.i
        if text.startswith(("//", "/*", "#"), i):
            self.i = skip_token(text, i) if text[i] != "#" else (text.find("\n", i) + 1 or len(text))
            return ["c", text[i : self.i].strip()]
        if text[i] == "{":
            end = closing(text, i)
            self.i = end + 1
            return ["b", Parser(text[i + 1 : end]).items()]
        label = re.match(r"(case\b[^:]*|default\s*|public|private|protected)\s*:(?!:)", text[i:])
        if label:
            self.i += label.end()
            return ["c", label[0]]
        if self.word("if"):
            node = ["if", self.paren(), self.statement(), None]
            if self.word("else"):
                node[3] = self.statement()
            return node
        if self.word("for"):
            init, cond, inc = (s.strip() for s in split_top(self.paren(), ";"))
            return ["for", init, cond, inc, self.statement()]
        if self.word("while"):
            return ["while", self.paren(), self.statement()]
        if self.word("switch"):
            return ["switch", self.paren(), self.statement()]
        if self.word("do"):
            body = self.statement()
            assert self.word("while")
            cond = self.paren()
            self.space()
            self.i += 1
            return ["do", body, cond]
        depth, j = 0, i
        while j < len(text):
            depth += text[j] in "([{"
            depth -= text[j] in ")]}"
            if text[j] == ";" and not depth:
                break
            j = skip_token(text, j)
        self.i = j + 1
        return ["s", re.sub(r"\s*\n\s*", " ", text[i : j + 1].strip())]


def parse(body):
    """Body including its braces."""
    return Parser(body).statement()


def render(node, indent=0):
    pad = "    " * indent
    kind = node[0]
    if kind in ("s", "c"):
        return pad + node[1]
    if kind == "b":
        return "\n".join([pad + "{", *[render(n, indent + 1) for n in node[1]], pad + "}"])

    def headed(head, child):
        if child[0] == "b":
            return "\n".join([f"{pad}{head} {{", *[render(n, indent + 1) for n in child[1]], pad + "}"])
        return f"{pad}{head}\n{render(child, indent + 1)}"

    if kind == "if":
        then = node[2]
        if node[3] is not None and then[0] == "if":
            then = ["b", [then]]  # the else must not bind to the inner if
        out = headed(f"if ({node[1]})", then)
        if node[3] is not None:
            other = node[3]
            out += f"\n{pad}else " + render(other, indent).lstrip() if other[0] == "if" else "\n" + headed("else", other)
        return out
    if kind == "for":
        return headed(f"for ({node[1]}; {node[2]}; {node[3]})".replace("(; ", "(;"), node[4])
    if kind in ("while", "switch"):
        return headed(f"{kind} ({node[1]})", node[2])
    body = headed("do", node[1])
    return f"{body} while ({node[2]});" if node[1][0] == "b" else f"{body}\n{pad}while ({node[2]});"


def with_blank_lines(original, text):
    """Put the empty lines of the original back where the line after them still exists."""
    old, new = original.split("\n"), text.split("\n")
    spaced, kept = set(), []
    for n, line in enumerate(old):
        if line.strip():
            kept.append(line.strip())
        else:
            spaced.add(len(kept))
    matcher = difflib.SequenceMatcher(None, kept, [x.strip() for x in new], autojunk=False)
    where = [b + k for a, b, n in matcher.get_matching_blocks() for k in range(n) if a + k in spaced]
    for at in sorted(where, reverse=True):
        new.insert(at, "")
    return "\n".join(new)


def walk(node):
    yield node
    kids = node[1] if node[0] == "b" else [c for c in node[1:] if isinstance(c, list)]
    for kid in kids:
        yield from walk(kid)


# ---------------------------------------------------------------- what a statement reads and writes

PURE = {"sqrt", "sin", "cos", "tan", "atan", "atan2", "fabs", "abs", "sizeof", "float", "int", "unsigned"}
ASSIGN = re.compile(r"(?<![=!<>+\-*/%&|^])(<<=|>>=|[+\-*/%&|^]=|=(?!=))")
TOKEN = re.compile(r"->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[+\-*/%&|^]=|::|\d+\.\d*(?:[eE][+-]?\d+)?f?|\w+|\S")
DECL = re.compile(r"^(?P<const>const )?(?P<type>(?:unsigned |signed )?[A-Za-z_]\w*(?:\s*[*&]+)?)(?:\s+|(?<=[*&]))(?P<name>[A-Za-z_]\w*)\s*(?:=\s*(?P<init>.+))?;$")


def declaration(text):
    m = DECL.match(text)
    return m if m and m["type"].split()[0] not in ("return", "delete", "goto", "case", "else") else None


def idents(text):
    return set(re.findall(r"\b[A-Za-z_]\w*", re.sub(r"\"[^\"]*\"|'[^']*'", "", text)))


def has_call(text):
    return any(name not in PURE for name in re.findall(r"\b([A-Za-z_]\w*)\s*\(", text))


def effects(node):
    """(written names, mentioned names) of a simple statement, None if it must not move."""
    if node[0] != "s":
        return None
    text = node[1]
    if has_call(text) or re.search(r"\+\+|--|\b(return|break|continue|new|delete|goto|throw)\b", text):
        return None
    d = declaration(text)
    if d:
        return {d["name"]}, idents(text)
    parts = ASSIGN.split(text.rstrip(";"), maxsplit=1)
    if len(parts) != 3:
        return None
    lhs = parts[0].strip()
    index = lhs.find("[")
    if lhs.startswith(("*", "(")) or (index >= 0 and not re.search(r"\bm_\w+\[", lhs)):
        return None  # a write through a pointer may alias anything
    names = re.findall(r"[A-Za-z_]\w*", lhs[:index] if index >= 0 else lhs)
    return {names[-1]}, idents(text)


def independent(a, b):
    ea, eb = effects(a), effects(b)
    return bool(ea and eb) and not (ea[0] & eb[1]) and not (eb[0] & ea[1])


# ---------------------------------------------------------------- types


def header_types(src):
    """member name -> type and struct name -> scalar field names, from all headers."""
    members, structs = {}, {}
    for header in src.rglob("*.h"):
        text = header.read_text(encoding="utf-8")
        for m in re.finditer(r"^\s*((?:unsigned )?\w+\*?)\s+(m_\w+)\s*(?:\[[^\]]*\])?;", text, re.M):
            members.setdefault(m[2], set()).add(m[1])
        for m in re.finditer(r"\b(?:struct|class) (\w+)\s*(?::[^{]*)?\{(.*?)\n\};", text, re.S):
            fields = re.findall(r"^\s*float\s+([\w, ]+);", m[2], re.M)
            names = [n.strip() for f in fields for n in f.split(",")]
            if names and len(names) <= 4 and not re.search(r"^\s*(?!float)\w+[ *]+m_\w+;", m[2], re.M):
                structs[m[1]] = names
    return {k: v.pop() for k, v in members.items() if len(v) == 1}, structs


class Context:
    def __init__(self, signature, tree, members, structs):
        self.structs = structs
        self.members = members
        self.locals = {}
        params = signature[signature.find("(") + 1 : signature.rfind(")")]
        for p in split_top(params, ","):
            m = declaration(p.strip() + ";")
            if m:
                self.locals[m["name"]] = m["type"]
        for node in walk(tree):
            if node[0] in ("s", "for"):
                m = declaration(node[1] if node[0] == "s" else node[1] + ";")
                if m:
                    self.locals[m["name"]] = m["type"]
        self.fields = {f for names in structs.values() for f in names}

    def type_of(self, expr):
        expr = expr.strip()
        if re.fullmatch(r"\d+\.\d*f?", expr):
            return "float"
        if re.fullmatch(r"[A-Za-z_]\w*", expr):
            return self.locals.get(expr) or self.members.get(expr)
        m = re.fullmatch(r"(?:[\w\[\]]+(?:->|\.))+(\w+)", expr)
        if m:
            return self.members.get(m[1]) or ("float" if m[1] in self.fields else None)
        for op in "+-*/":
            parts = split_top(expr, op)
            if len(parts) == 2 and all(self.type_of(p) == "float" for p in parts):
                return "float"
        return None


# ---------------------------------------------------------------- expressions


def primaries(tokens):
    """(start, end) token spans of operands: names, member chains, calls, numbers, parentheses."""
    spans, i = [], 0
    while i < len(tokens):
        t = tokens[i]
        if re.match(r"\w", t) or t == "(":
            start = i
            if t == "(":
                i = match_token(tokens, i)
            i += 1
            while i < len(tokens):
                if tokens[i] in ("->", ".", "::"):
                    i += 2
                elif tokens[i] in ("[", "("):
                    i = match_token(tokens, i) + 1
                else:
                    break
            spans.append((start, i))
        else:
            i += 1
    return spans


def match_token(tokens, i):
    depth = 0
    for j in range(i, len(tokens)):
        depth += tokens[j] in ("(", "[")
        depth -= tokens[j] in (")", "]")
        if not depth:
            return j
    raise ValueError("unbalanced")


def all_primaries(tokens, offset=0):
    for start, end in primaries(tokens):
        yield start + offset, end + offset
        for i in range(start, end):
            if tokens[i] in ("(", "[") and (i == start or tokens[i - 1] not in ("(", "[")):
                j = match_token(tokens, i)
                yield from all_primaries(tokens[i + 1 : j], offset + i + 1)


def swaps(text):
    """Every way of swapping the two operands of one commutative operator or comparison."""
    matches = list(TOKEN.finditer(text))
    tokens = [m[0] for m in matches]
    spans = list(all_primaries(tokens))
    by_start = {s: e for s, e in spans}
    low = {None, "(", "[", "=", ",", "return", "?", ":", "+=", "-=", "*=", "&&", "||"}
    for start, end in spans:
        if end >= len(tokens) or tokens[end] not in ("*", "+", "==", "!=", "<", ">", "<=", ">="):
            continue
        op = tokens[end]
        stop = by_start.get(end + 1)
        if stop is None:
            continue
        before = tokens[start - 1] if start else None
        after = tokens[stop] if stop < len(tokens) else None
        allowed = low | ({"+", "-", "==", "<", ">", "<=", ">=", "!="} if op == "*" else set())
        if before not in allowed:
            continue
        if after in (("*", "/", "%") if op != "*" else ()) or (op not in ("*", "+") and after in ("+", "-", "*", "/")):
            continue
        a = text[matches[start].start() : matches[end - 1].end()]
        b = text[matches[end + 1].start() : matches[stop - 1].end()]
        if a == b or has_call(a) or has_call(b) or "++" in a + b:
            continue
        mirrored = {"<": ">", ">": "<", "<=": ">=", ">=": "<="}.get(op, op)
        yield text[: matches[start].start()] + f"{b} {mirrored} {a}" + text[matches[stop - 1].end() :]


def expression_slots(tree):
    """(node, index) pairs whose string is an expression or statement."""
    for node in walk(tree):
        if node[0] in ("s", "if", "while", "switch"):
            yield node, 1
        elif node[0] == "for":
            yield from ((node, 1), (node, 2), (node, 3))
        elif node[0] == "do":
            yield node, 2


# ---------------------------------------------------------------- mutations


def blocks(tree):
    return [n for n in walk(tree) if n[0] == "b"]


def m_reorder(tree, rng, ctx):
    """Move a statement past independent neighbours."""
    moves = [(b[1], i) for b in blocks(tree) for i in range(len(b[1]) - 1) if independent(b[1][i], b[1][i + 1])]
    if not moves:
        return False
    items, i = rng.choice(moves)
    node = items[i]
    j = i + 1
    items[i], items[j] = items[j], node
    while j + 1 < len(items) and independent(node, items[j + 1]) and rng.random() < 0.5:
        items[j], items[j + 1] = items[j + 1], node
        j += 1
    return True


def m_operands(tree, rng, ctx):
    found = [(node, i, text) for node, i in expression_slots(tree) for text in swaps(node[i])]
    if not found:
        return False
    node, i, text = rng.choice(found)
    node[i] = text
    return True


def m_temp(tree, rng, ctx):
    """Hoist a subexpression into a local of known type."""
    found = []
    for b in blocks(tree):
        for i, node in enumerate(b[1]):
            if node[0] not in ("s", "if") or re.search(r"&&|\|\||\?", node[1]):
                continue
            matches = list(TOKEN.finditer(node[1]))
            tokens = [m[0] for m in matches]
            assign = next((k for k, t in enumerate(tokens) if t == "="), -1) if node[0] == "s" else -1
            spans = list(all_primaries(tokens))
            pairs = [(s, e2) for s, e in spans for s2, e2 in spans if e < len(tokens) and tokens[e] in "*+-" and s2 == e + 1
                     and (s == 0 or tokens[s - 1] in ("(", "=", ",", "return", "+", "-"))
                     and (e2 == len(tokens) or tokens[e2] in (")", ";", ",", "+", "-"))]
            for s, e in spans + pairs:
                if s <= assign:
                    continue
                expr = node[1][matches[s].start() : matches[e - 1].end()]
                type_ = ctx.type_of(expr)
                if type_ and not has_call(expr) and not re.fullmatch(r"[\d.]+f?|\w+", expr) and expr != node[1]:
                    found.append((b[1], i, expr, type_))
    if not found:
        return False
    items, i, expr, type_ = rng.choice(found)
    name = next(f"value{n}" for n in range(1, 99) if f"value{n}" not in ctx.locals)
    pattern = re.compile(r"(?<![\w.>])" + re.escape(expr) + r"(?![\w\[(]|\.|->)")
    node = items[i]
    node[1] = pattern.sub(name, node[1])
    if name not in node[1]:
        return False
    written = effects(node)
    for later in items[i + 1 :]:  # reuse it while nothing can have changed it
        e = effects(later)
        if e is None or (written and written[0] & idents(expr)) or rng.random() < 0.3:
            break
        written = e
        later[1] = pattern.sub(name, later[1])
    items.insert(i, ["s", f"{type_} {name} = {expr};"])
    ctx.locals[name] = type_
    return True


def m_inline(tree, rng, ctx):
    """Replace a local by its initialiser."""
    found = []
    for b in blocks(tree):
        for i, node in enumerate(b[1]):
            d = node[0] == "s" and declaration(node[1])
            if not d or not d["init"] or has_call(d["init"]) or "++" in d["init"]:
                continue
            if not (d["type"].endswith(("*", "&")) or ctx.type_of(d["init"]) == d["type"]):
                continue
            name, inputs = d["name"], idents(d["init"])
            uses = [k for k in range(i + 1, len(b[1])) if re.search(rf"\b{name}\b", render(b[1][k]))]
            if not uses:
                continue
            clean = True
            for k in range(i + 1, uses[-1] + 1):
                for n in walk(b[1][k]):
                    if n[0] == "s":
                        parts = ASSIGN.split(n[1], maxsplit=1)
                        target = idents(parts[0]) if len(parts) == 3 else set()
                        stepped = set(re.findall(r"(\w+)\s*(?:\+\+|--)", n[1])) | set(re.findall(r"(?:\+\+|--)\s*(\w+)", n[1]))
                        if name in target | stepped or inputs & stepped or (inputs & target and k != uses[-1]):
                            clean = False
                        if has_call(n[1]) and k != uses[-1]:
                            clean = False
            if clean:
                found.append((b[1], i, name, d["init"]))
    if not found:
        return False
    items, i, name, init = rng.choice(found)
    value = init if re.fullmatch(r"[\w.\[\]]+|(?:\w+(?:->|\.))+\w+", init) else f"({init})"
    for later in items[i + 1 :]:
        for node, k in expression_slots(later):
            node[k] = re.sub(rf"(?<![\w.>]){name}\b", lambda _: value, node[k])
    del items[i]
    return True


def m_declaration(tree, rng, ctx):
    """Split, join, move or const-qualify a declaration."""
    found = []
    for b in blocks(tree):
        for i, node in enumerate(b[1]):
            d = node[0] == "s" and declaration(node[1])
            if not d:
                continue
            name, type_ = d["name"], d["type"]
            assigned = any(re.search(rf"\b{name}\b\s*(?:[+\-*/|&^]?=(?!=)|\+\+|--)|(?:\+\+|--)\s*{name}\b|\b{name}\.\w+\s*=(?!=)|&\s*{name}\b", n[1])
                           for x in b[1][i + 1 :] for n in walk(x) if n[0] == "s")
            if d["init"] and not d["const"] and not type_.endswith("&"):
                found.append(("split", b[1], i, d))
            if d["init"] and not assigned:
                found.append(("const", b[1], i, d))
            if not d["init"] and not d["const"]:
                found.append(("move", b[1], i, d))
                if i + 1 < len(b[1]) and b[1][i + 1][0] == "s" and re.match(rf"{name} = ", b[1][i + 1][1]):
                    found.append(("join", b[1], i, d))
    if not found:
        return False
    how, items, i, d = rng.choice(found)
    name, type_ = d["name"], d["type"]
    if how == "split":
        items[i] = ["s", f"{name} = {d['init']};"]
        items.insert(i if rng.random() < 0.5 else 0, ["s", f"{type_} {name};"])
    elif how == "const":
        items[i] = ["s", f"{'' if d['const'] else 'const '}{type_} {name} = {d['init']};"]
    elif how == "join":
        items[i : i + 2] = [["s", f"{type_} {name} = {items[i + 1][1].split(' = ', 1)[1]}"]]
    else:
        node = items.pop(i)
        first = next((k for k, x in enumerate(items) if re.search(rf"\b{name}\b", render(x))), len(items))
        items.insert(rng.randrange(first + 1), node)
    return True


def ends_in_jump(node):
    if node[0] == "b":
        return bool(node[1]) and ends_in_jump(node[1][-1])
    return node[0] == "s" and node[1].startswith(("return", "break", "continue"))


def negate(cond):
    if cond.startswith("!(") and closing(cond, 1) == len(cond) - 1:
        return cond[2:-1]
    for a, b in (("==", "!="), ("!=", "==")):
        parts = cond.split(f" {a} ")
        if len(parts) == 2 and not re.search(r"&&|\|\|", cond):
            return f"{parts[0]} {b} {parts[1]}"
    return f"!{cond}" if re.fullmatch(r"[\w.\[\]]+|(?:\w+(?:->|\.))+\w+", cond) else f"!({cond})"


def m_control(tree, rng, ctx):
    """if/else and loop shapes."""
    found = []
    for node in walk(tree):
        if node[0] == "if" and node[3] is not None:
            found.append(("flip", node))
        if node[0] == "if":
            found.append(("zero", node))
        if node[0] == "for" and "continue" not in render(node[4]):
            found.append(("while", node))
    for b in blocks(tree):
        for i, node in enumerate(b[1]):
            if node[0] == "if" and ends_in_jump(node[2]):
                if node[3] is None and i + 1 < len(b[1]) and not any(x[0] == "c" or (x[0] == "s" and declaration(x[1])) for x in b[1][i + 1 :]):
                    found.append(("else", (b[1], i)))
                elif node[3] is not None:
                    found.append(("unelse", (b[1], i)))
            if node[0] == "s":
                if re.match(r"[\w.>\[\]-]+ [+\-*|&]= [^?]+;$", node[1]) or re.match(r"([\w.>\[\]-]+) = \1 [+\-*|&] [\w.>-]+;$", node[1]):
                    found.append(("compound", node))
                if re.fullmatch(r"(\+\+|--)[\w.>-]+;|[\w.>-]+(\+\+|--);", node[1]):
                    found.append(("step", node))
                if re.match(r"[\w.>\[\]-]+ = [^?;=]+ \? [^?:]+ : [^?:]+;$", node[1]):
                    found.append(("ternary", (b[1], i)))
    if not found:
        return False
    how, at = rng.choice(found)
    if how == "flip":
        at[1:] = [negate(at[1]), at[3], at[2]]
    elif how == "zero":
        c = at[1]
        if c.endswith(" != 0"):
            at[1] = c[:-5]
        elif c.endswith(" == 0"):
            at[1] = negate(c[:-5]) if re.fullmatch(r"[\w.>-]+", c[:-5]) else f"!({c[:-5]})"
        elif re.fullmatch(r"!(?:[\w.\[\]]|->)+", c):
            at[1] = f"{c[1:]} == 0"
        elif re.fullmatch(r"(?:[\w.\[\]]|->)+", c):
            at[1] = f"{c} != 0"
        else:
            return False
    elif how == "while":
        _, init, cond, inc, body = at
        inner = body[1] if body[0] == "b" else [body]
        loop = ["while", cond or "1", ["b", inner + ([["s", inc + ";"]] if inc else [])]]
        at[:] = ["b", [["s", init + ";"], loop]] if init else loop
    elif how == "else":
        items, i = at
        items[i][3] = ["b", items[i + 1 :]]
        del items[i + 1 :]
    elif how == "unelse":
        items, i = at
        other = items[i][3]
        items[i][3] = None
        items[i + 1 : i + 1] = other[1] if other[0] == "b" and not any(x[0] == "s" and declaration(x[1]) for x in other[1]) else [other]
    elif how == "compound":
        m = re.match(r"(\S+) ([+\-*|&])= (.+);$", at[1])
        if m:
            at[1] = f"{m[1]} = {m[1]} {m[2]} {m[3] if re.fullmatch(r'[\w.>-]+', m[3]) else '(' + m[3] + ')'};"
        else:
            m = re.match(r"(\S+) = \1 (\S) (.+);$", at[1])
            at[1] = f"{m[1]} {m[2]}= {m[3]};"
    elif how == "step":
        m = re.fullmatch(r"(\+\+|--)([\w.>-]+);|([\w.>-]+)(\+\+|--);", at[1])
        at[1] = f"{m[2]}{m[1]};" if m[1] else f"{m[4]}{m[3]};"
    else:
        items, i = at
        target, rest = items[i][1].rstrip(";").split(" = ", 1)
        cond, rest = rest.split(" ? ", 1)
        a, b = rest.split(" : ", 1)
        items[i] = ["if", cond, ["b", [["s", f"{target} = {a};"]]], ["b", [["s", f"{target} = {b};"]]]]
    return True


def m_struct(tree, rng, ctx):
    """Copy a struct whole or field by field."""
    found = []
    for b in blocks(tree):
        for i, node in enumerate(b[1]):
            if node[0] != "s":
                continue
            m = re.fullmatch(r"((?:\w+(?:->|\.))*\w+) = (\*?(?:\w+(?:->|\.))*\w+);", node[1])
            if m:
                last = re.findall(r"\w+", m[1])[-1]
                type_ = ctx.members.get(last) or ctx.locals.get(last)
                if type_ in ctx.structs:
                    found.append(("fields", b[1], i, (m[1], m[2].lstrip("*"), "->" if m[2].startswith("*") else ".", ctx.structs[type_])))
            m = re.fullmatch(r"(.+?)(\.|->)x = (.+?)(\.|->)x;", node[1])
            if m:
                for n in (4, 3):
                    names = "xyzw"[:n]
                    want = [f"{m[1]}{m[2]}{f} = {m[3]}{m[4]}{f};" for f in names]
                    if [x[1] for x in b[1][i : i + n]] == want and m[2] == ".":
                        found.append(("whole", b[1], i, (m[1], ("*" if m[4] == "->" else "") + m[3], n)))
                        break
    if not found:
        return False
    how, items, i, data = rng.choice(found)
    if how == "fields":
        left, right, dot, fields = data
        items[i : i + 1] = [["s", f"{left}.{f} = {right}{dot}{f};"] for f in fields]
    else:
        left, right, n = data
        items[i : i + n] = [["s", f"{left} = {right};"]]
    return True


MUTATIONS = [(m_reorder, 5), (m_operands, 4), (m_temp, 3), (m_inline, 2), (m_declaration, 3), (m_control, 3), (m_struct, 1)]


def mutate(tree, rng, signature, types, count):
    done = 0
    for _ in range(count * 6):
        fn = rng.choices([m for m, _ in MUTATIONS], [w for _, w in MUTATIONS])[0]
        ctx = Context(signature, tree, *types)
        try:
            done += bool(fn(tree, rng, ctx))
        except (ValueError, IndexError, TypeError, AttributeError):
            pass
        if done == count:
            break
    return done


def crossover(base, a, b, rng):
    """Random union of the line changes two variants made to the common ancestor."""
    base, a, b = base.split("\n"), a.split("\n"), b.split("\n")
    hunks = []
    for other in (a, b):
        for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, base, other, autojunk=False).get_opcodes():
            if tag != "equal" and rng.random() < 0.8:
                hunks.append((i1, i2, other[j1:j2]))
    rng.shuffle(hunks)
    taken = []
    for i1, i2, new in hunks:
        if all(i2 < k1 or i1 > k2 for k1, k2, _ in taken):
            taken.append((i1, i2, new))
    out = list(base)
    for i1, i2, new in sorted(taken, reverse=True):
        out[i1:i2] = new
    return "\n".join(out)


# ---------------------------------------------------------------- targets and scoring


class Target:
    def __init__(self, address, source):
        self.address, self.source = address, source
        text = source.read_text(encoding="utf-8")
        start = text.index(f"// FUNCTION: RCRACERS {address:#010x}")
        line = text.index("\n", start) + 1
        brace = i = line
        while True:  # the body brace is the first one outside parentheses and comments
            if text[i] == "(":
                i = closing(text, i) + 1
                continue
            if text[i] == "{":
                brace = i
                break
            i = skip_token(text, i)
        end = closing(text, brace) + 1
        self.head, self.signature = text[:brace], text[line:brace].strip()
        self.body, self.tail = text[brace:end], text[end:]
        self.name = re.search(r"(?:(\w+)::)?(~?\w+)\s*\(", self.signature)
        self.symbol = None
        self.theirs = variants.instructions(original_code(address))
        self.population, self.seen, self.tried, self.stale, self.asm = [], set(), 0, 0, set()

    def candidates(self, sections):
        name = self.name
        if name is None:
            return sections
        cls, fn = name[1], name[2]
        key = f"??0{cls}@@" if cls and cls == fn else f"??1{cls}@@" if fn.startswith("~") else f"?{fn}@{cls}@@" if cls else f"?{fn}@@"
        return [s for s in sections if any(key in n for n in s[1])] or sections


def original_code(address):
    """The function's code in the original: up to the first ret or jmp behind the furthest branch target.

    Switch jump tables follow that and are left out, as are neighbours missing from the function list."""
    base, text = variants.pe_text(build.ORIG)
    limit = address + 0x4000
    furthest, end = address, address
    for ins in Cs(CS_ARCH_X86, CS_MODE_32).disasm(text[address - base : limit - base], address):
        end = ins.address + ins.size
        table = re.match(r"dword ptr \[\w+\*4 \+ (0x[0-9a-f]+)\]", ins.op_str)
        if ins.mnemonic == "jmp" and table:
            at = int(table[1], 16) - base
            while address < (target := struct.unpack_from("<I", text, at)[0]) < limit:
                furthest, at = max(furthest, target), at + 4
        elif ins.mnemonic.startswith("j") and ins.op_str.startswith("0x"):
            target = int(ins.op_str, 16)
            if address < target < limit:
                furthest = max(furthest, target)
        if ins.mnemonic in ("ret", "jmp") and end > furthest:
            break
    return text[address - base : end - base]


local = threading.local()
counter = [0]
lock = threading.Lock()


def compile_text(source, text, include):
    if not hasattr(local, "dir"):
        with lock:
            counter[0] += 1
            local.dir = WORK / "cc" / f"{os.getpid()}-{counter[0]}"  # one folder per process and thread
        local.dir.mkdir(parents=True, exist_ok=True)
    src = local.dir / source.name
    src.write_text(text, encoding="utf-8")
    env = {**os.environ, "INCLUDE": str(build.TC / "INCLUDE"), "LIB": str(build.TC / "LIB")}
    env["PATH"] = f"{build.TC / 'BIN'};{env['PATH']}"
    try:
        for stale in ("v.obj", "v.pdb"):
            (local.dir / stale).unlink(missing_ok=True)
        done = subprocess.run(
            [str(build.TC / "BIN/CL.EXE"), *build.cflags(src), *[f"/I{p}" for p in include], "/Fov.obj", "/Fdv.pdb", src.name],
            cwd=local.dir, env=env, capture_output=True, timeout=120, stdin=subprocess.DEVNULL,
            creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS,
        )
    except (subprocess.TimeoutExpired, OSError) as error:
        return None, f"{type(error).__name__}: {error}"
    if done.returncode:
        return None, done.stdout.decode("cp850", "replace")
    sections = []
    try:
        obj = (local.dir / "v.obj").read_bytes()
    except OSError as error:  # one lost object must not end an hour of search
        return None, str(error)
    for code, masked, symbols in variants.code_sections(obj):
        patched = bytearray(code)
        for offset in sorted(masked)[::4]:
            patched[offset : offset + 4] = struct.pack("<I", variants.IMAGE.start)
        end = len(patched)  # relocated dwords at the very end are a switch jump table
        while end >= 4 and all(k in masked for k in range(end - 4, end)):
            end -= 4
        del patched[end:]
        sections.append((bytes(patched), [n for _, n in symbols]))
    return sections, ""


def noregs(i):
    return re.sub(r"\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?[sb]p)\b", "r", i)


def similarity(theirs, ours):
    """1.0 only when identical. A different register or offset costs less than a missing instruction."""
    if theirs == ours:
        return 1.0
    total = 0.0
    for shape in (lambda i: re.sub(r"^(j\w+) .*", r"\1", i), lambda i: noregs(re.sub(r"^(j\w+) .*", r"\1", i)),
                  lambda i: i.split(" ")[0]):
        total += difflib.SequenceMatcher(None, [shape(i) for i in theirs], [shape(i) for i in ours], autojunk=False).ratio()
    return min(total / 3, 0.9999)


def score(target, body, include):
    """(score, hash of the object code, symbol) or None when it does not compile."""
    sections, _ = compile_text(target.source, target.head + body + target.tail, include)
    if sections is None:
        return None
    pool = [s for s in sections if target.symbol in s[1]] if target.symbol else target.candidates(sections)
    best = None
    for code, names in pool:
        ours = variants.instructions(code)
        value = similarity(target.theirs, ours)
        if best is None or value > best[0]:
            best = (value, hashlib.md5("\n".join(ours).encode()).hexdigest(), names[0] if names else None)
    return best


def open_functions(src):
    """(address, file) of functions below 100 %: from build/report.json, or every marker under another --src."""
    found = {}
    for path in src.rglob("*.cpp"):
        for a in re.findall(r"// FUNCTION: RCRACERS (0x[0-9a-fA-F]+)", path.read_text(encoding="utf-8")):
            found[int(a, 16)] = path
    if src == ROOT / "src":
        report = json.loads((ROOT / "build/report.json").read_text(encoding="utf-8"))["data"]
        below = {int(e["address"], 16) for e in report if e["matching"] < 1}
        found = {a: p for a, p in found.items() if a in below}
    return found


# ---------------------------------------------------------------- search


def state_file(address):
    return WORK / "state" / f"{address:08x}.json"


def save(t):
    state_file(t.address).write_text(json.dumps({
        "source": str(t.source), "base": t.body, "symbol": t.symbol, "tried": t.tried,
        "start": t.start, "population": t.population}), encoding="utf-8")


def insert(t, value, asm, body):
    for entry in t.population:
        if entry[1] == asm:  # same code: neutral drift
            if random.random() < 0.3:
                entry[2] = body
            return
    t.population.append([value, asm, body])
    t.population.sort(key=lambda e: -e[0])
    del t.population[POPULATION:]


def child(t, rng, types):
    pick = lambda: min(rng.sample(t.population, min(3, len(t.population))), key=lambda e: -e[0])[2]
    for _ in range(20):
        body = pick()
        if len(t.population) > 1 and rng.random() < 0.25:
            body = crossover(t.body, body, pick(), rng)
        try:
            tree = parse(body)
            mutate(tree, rng, t.signature, types, rng.choice([1, 1, 1, 2, 2, 3, 5]))
            body = render(tree)
        except (ValueError, AssertionError, IndexError):
            continue
        if body not in t.seen:
            t.seen.add(body)
            return body
    return None


def run(seconds, addresses, src):
    WORK.joinpath("state").mkdir(parents=True, exist_ok=True)
    shutil.rmtree(WORK / "head", ignore_errors=True)  # search the committed state, src/ may be mid-edit
    WORK.joinpath("head").mkdir()
    tar = subprocess.run(["git", "archive", "HEAD", "src"], cwd=ROOT, capture_output=True, check=True).stdout
    with tarfile.open(fileobj=io.BytesIO(tar)) as archive:
        archive.extractall(WORK / "head", filter="data")
    snapshot = WORK / "head/src"
    types = header_types(src if any(src.rglob("*.h")) else snapshot)
    rng = random.Random()
    targets = []
    for address, path in sorted(open_functions(src).items()):
        if addresses and address not in addresses:
            continue
        copy_path = snapshot / path.relative_to(src) if src == ROOT / "src" else path
        try:
            t = Target(address, copy_path)
        except (ValueError, IndexError, OSError) as error:
            print(f"{address:#010x} skipped: {error}")
            continue
        t.include = [snapshot, copy_path.parent]
        t.origin = path
        targets.append(t)

    def start(t):
        saved = state_file(t.address)
        if saved.exists():
            old = json.loads(saved.read_text(encoding="utf-8"))
            if old["base"] == t.body:
                t.symbol, t.tried, t.population, t.start = old["symbol"], old["tried"], old["population"], old["start"]
                return
        first = score(t, t.body, t.include)
        if first is None:
            t.start = None
            return
        t.start, t.symbol = first[0], first[2]
        t.population = [[first[0], first[1], render(parse(t.body))]]
        again = score(t, t.population[0][2], t.include)  # the reformatted text is what gets mutated
        t.population = [[again[0], again[1], t.population[0][2]]] if again else [[first[0], first[1], t.body]]

    with ThreadPoolExecutor(COMPILERS) as pool:
        list(pool.map(start, targets))
        failed = [t for t in targets if t.start is None]
        for t in failed:
            print(f"{t.address:#010x} does not compile")
        live = [t for t in targets if t.start is not None and t.population[0][0] < 1]
        print(f"{len(live)} functions to search, {sum(t.start == 1 for t in targets if t.start)} identical at start", flush=True)
        began = last = time.time()
        running = {}
        while True:
            while live and len(running) < COMPILERS and time.time() - began < seconds:
                weights = [t.population[0][0] ** 8 / (1 + t.stale / 300) + 0.02 for t in live]
                t = rng.choices(live, weights)[0]
                body = child(t, rng, types)
                if body is None:
                    t.stale += 100
                    if t.stale > 3000:
                        live.remove(t)
                    continue
                running[pool.submit(score, t, body, t.include)] = (t, body)
            if not running:
                break
            done, _ = wait(running, return_when=FIRST_COMPLETED)
            for future in done:
                t, body = running.pop(future)
                t.tried += 1
                result = future.result()
                if result is None:
                    continue
                value, asm, _ = result
                if value > t.population[0][0]:
                    t.stale = 0
                    print(f"{time.time() - began:6.0f}s {t.address:#010x} {t.population[0][0]:.4f} -> {value:.4f}", flush=True)
                else:
                    t.stale += 1
                if value >= t.population[-1][0] or len(t.population) < POPULATION:
                    insert(t, value, asm, body)
                if value == 1.0 and t in live:
                    live.remove(t)
                    save(t)
            if time.time() - last > 60:
                last = time.time()
                for t in targets:
                    if t.start is not None:
                        save(t)
                hits = sum(t.population[0][0] == 1 for t in targets if t.start is not None)
                print(f"{time.time() - began:6.0f}s: {sum(t.tried for t in targets)} compiles, {hits} identical", flush=True)
    for t in targets:
        if t.start is not None:
            save(t)
    report()


def states():
    for path in sorted((WORK / "state").glob("*.json")):
        yield int(path.stem, 16), json.loads(path.read_text(encoding="utf-8"))


def report():
    rows = [(a, s["start"], s["population"][0][0], s["tried"]) for a, s in states()]
    for a, first, best, tried in sorted(rows, key=lambda r: -r[2]):
        print(f"{a:#010x}  {first:.4f} -> {best:.4f}  {tried} tried")
    print(f"{sum(r[2] == 1 for r in rows)} of {len(rows)} identical, {sum(r[2] > r[1] for r in rows)} improved")


# ---------------------------------------------------------------- take over


def reverts(base, current):
    """current with one of its differences to base taken back, and the list of those differences."""
    a, b = base.split("\n"), current.split("\n")
    hunks = [(i1, i2, j1, j2) for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if tag != "equal"]
    return hunks, a, b


def undo(a, b, hunks):
    out = list(b)
    for i1, i2, j1, j2 in sorted(hunks, key=lambda h: -h[2]):
        out[j1:j2] = a[i1:i2]
    return "\n".join(out)


def shortcuts(body):
    """Blunt edits for minimise, which keeps one only if the object code stays exactly the same.

    Only locals are substituted: another global or callee would hide behind the blanked addresses."""
    lines = body.split("\n")
    locals_ = {d["name"] for x in lines if (d := declaration(x.strip()))}
    for i, line in enumerate(lines):
        text = line.strip()
        if not text.endswith(";") or text.startswith(("return", "break", "continue")):
            continue
        yield "\n".join(lines[:i] + lines[i + 1 :])
        m = re.fullmatch(r"(?:(?:const )?[\w ]*?[\w*&] )?\*?(\w+) = (.+);", text)
        if m and m[1] in locals_ and not has_call(m[2]) and "++" not in m[2]:
            value = m[2] if re.fullmatch(r"[\w.]+|(?:\w+(?:->|\.))+\w+", m[2]) else f"({m[2]})"
            rest = [re.sub(rf"(?<![\w.>]){m[1]}\b", lambda _: value, x) for x in lines[i + 1 :]]
            yield "\n".join(lines[:i] + rest)
    for m in re.finditer(r"(?<![\w\]])\((\(.*?\)|(?:\w+(?:->|\.))*\w+)\)(?![ ]*[\w(*&])", body):
        yield body[: m.start()] + m[1] + body[m.end() :]
    for m in re.finditer(r"= \((.+)\);$", body, re.M):
        yield body[: m.start()] + f"= {m[1]};" + body[m.end() :]


def minimise(t, body, types, pool):
    """Smallest variant found that still compiles to exactly the code of body."""
    want = score(t, body, t.include)[1]
    base = render(parse(t.body))

    def cost(text):
        hunks = reverts(base, text)[0]
        return sum(max(i2 - i1, j2 - j1) for i1, i2, j1, j2 in hunks), text.count("\n"), len(text)

    def same(candidates):
        results = pool.map(lambda c: score(t, c, t.include), candidates)
        return [c for c, r in zip(candidates, results) if r and r[1] == want and cost(c) < cost(body)]

    while True:
        hunks, a, b = reverts(base, body)
        singles = [undo(a, b, [h]) for h in hunks]
        others = set()
        for seed in range(150):
            tree = parse(body)
            rng = random.Random(seed)
            try:
                rng.choice([m_inline, m_inline, m_declaration])(tree, rng, Context(t.signature, tree, *types))
            except (ValueError, IndexError, TypeError, AttributeError):
                continue
            others.add(render(tree))
        kept = same(singles + sorted((others | set(shortcuts(body))) - {body}))
        if not kept:
            return body
        together = [h for h, c in zip(hunks, singles) if c in kept]
        all_at_once = same([undo(a, b, together)]) if len(together) > 1 else []
        body = all_at_once[0] if all_at_once else min(kept, key=cost)


def checked():
    subprocess.run([sys.executable, str(ROOT / "tools/check.py")], capture_output=True, check=True, timeout=900)
    data = json.loads((ROOT / "build/report.json").read_text(encoding="utf-8"))["data"]
    ours = check.annotated()
    return {int(e["address"], 16): e["matching"] for e in data if int(e["address"], 16) in ours}


def apply():
    """Splice improved bodies into src/ and keep only what reccmp confirms without losses elsewhere."""
    # only identical bodies: partial gains are full of filler and stay in the state folder for the next run
    better = {a: s for a, s in states() if s["population"][0][0] == 1 and s["start"] < 1}
    before = checked()
    where = check.annotated()
    types = header_types(ROOT / "src")
    with ThreadPoolExecutor(COMPILERS) as pool:
        for a in [a for a in better if a in where and before.get(a, 0) < 1]:
            t = Target(a, ROOT / where[a])
            t.include = [ROOT / "src", t.source.parent]
            if t.body == better[a]["base"]:
                short = minimise(t, better[a]["population"][0][2], types, pool)
                better[a]["population"][0][2] = with_blank_lines(t.body, short)

    def splice(wanted):
        for path, text in originals.items():
            path.write_text(text, encoding="utf-8", newline="\n")
        for a in wanted:
            t = Target(a, ROOT / where[a])
            if t.body == better[a]["base"]:
                t.source.write_text(t.head + better[a]["population"][0][2] + t.tail, encoding="utf-8", newline="\n")

    wanted = [a for a in better if a in where and before.get(a, 0) < 1]
    originals = {ROOT / where[a]: (ROOT / where[a]).read_text(encoding="utf-8") for a in wanted}
    while wanted:
        splice(wanted)
        after = checked()
        useless = [a for a in wanted if after.get(a, 0) <= before.get(a, 0)]
        lost = [a for a in before if after.get(a, 0) < before[a] - 1e-9]
        if not useless and not lost:
            break
        files = {where[a] for a in lost}
        drop = set(useless) or {a for a in wanted if where[a] in files} or set(wanted)
        print(f"dropping {len(drop)}: {len(useless)} without gain, {len(lost)} functions lost")
        wanted = [a for a in wanted if a not in drop]
    if not wanted:
        splice([])
        after = checked()
    for a in wanted:
        print(f"{a:#010x}  {before.get(a, 0):.2%} -> {after[a]:.2%}  {where[a]}")
    print(f"{len(wanted)} taken over, {sum(after[a] == 1 for a in wanted)} of them now 100 %")


def test():
    assert declaration("int *piVar1;")["name"] == "piVar1" and declaration("float a = 1.0;")["type"] == "float"
    assert declaration("a * b;") is None or declaration("a * b;")["name"] == "b"
    body = """{
    float a = m_x;
    float b = m_y;
    // keep
    if (a == 0)
        return b * a;
    else if (b)
    {
        Use(a);
    }
    for (int i = 0; i < 3; i++)
        m_values[i] = a + b;
    switch (m_kind)
    {
    case 1:
        break;
    }
    return a;
}"""
    tree = parse(body)
    assert render(parse(render(tree))) == render(tree)
    assert independent(["s", "float a = m_x;"], ["s", "float b = m_y;"])
    assert not independent(["s", "a = m_x;"], ["s", "b = a;"])
    assert not independent(["s", "Use(a);"], ["s", "b = 1;"])
    assert not independent(["s", "*p = 1;"], ["s", "b = 1;"])
    assert list(swaps("x = a * b;")) == ["x = b * a;"]
    assert list(swaps("x = c / a * b;")) == [] and list(swaps("x = c - a + b;")) == []
    assert list(swaps("if (a < m_b->c)")) == ["if (m_b->c > a)"]
    rng = random.Random(1)
    for _ in range(3000):
        t = copy.deepcopy(tree)
        mutate(t, rng, "float A::F(int p)", ({"m_x": "float", "m_y": "float", "m_kind": "int"}, {}), 3)
        assert render(parse(render(t))) == render(t), render(t)
    print("ok")


def main():
    args = sys.argv[1:]
    src = ROOT / "src"
    if "--src" in args:
        i = args.index("--src")
        src = (ROOT / args[i + 1]).resolve()
        del args[i : i + 2]
    if args[0] == "run":
        run(float(args[1]), {int(a, 16) for a in args[2:]}, src)
    else:
        {"report": report, "apply": apply, "test": test}[args[0]]()


if __name__ == "__main__":
    main()
