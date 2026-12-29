"""Genetic search over behaviour preserving source mutations of all functions below 100 %.

uv run tools/evolve.py run <seconds> [address ...] [--src <dir>]   search; state in .local/evolve, a restart resumes
                                                   EVOLVE_WORKERS processes (default 14), idle priority
uv run tools/evolve.py report                                      best score per function
uv run tools/evolve.py apply                                       take over improvements that tools/matching.py confirms
uv run tools/evolve.py test                                        self-check of parser and mutations

Scores are our own instruction comparison (one file compiled, addresses blanked), only matching.py counts.
The mutations need not preserve behaviour: a body is taken over only if its code is the original's.
"""

import copy
import difflib
import functools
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
from collections import Counter
from concurrent.futures import FIRST_COMPLETED, BrokenExecutor, ProcessPoolExecutor, ThreadPoolExecutor, wait

from capstone import CS_ARCH_X86, CS_MODE_32, Cs

import build_match as build
import matching
import variants

ROOT = build.ROOT
WORK = ROOT / ".local/evolve"
POPULATION = 12
COMPILERS = 16
BATCH = 12  # variants per compiler call
SLICE = 90  # seconds a worker stays with one function without progress
MAX_GROWTH = 2  # a child may be this much longer than the source body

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
        end = text.find("*/", i + 2)
        return len(text) if end < 0 else end + 2  # -1 + 2 jumped backwards and looped until memory ran out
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
            before = self.i
            out.append(self.statement())
            assert self.i > before, "parser stuck"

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
    globals_, returns = {}, {}
    for path in (*src.rglob("*.h"), *src.rglob("*.cpp")):
        text = path.read_text(encoding="utf-8")
        for m in re.finditer(r"^(?:extern )?((?:unsigned )?\w+ ?\*{0,2}) ?(g_\w+)(?: = [^;]+)?;", text, re.M):
            globals_.setdefault(m[2], set()).add(m[1].strip())
        for m in re.finditer(r"^\s*(?:virtual |inline |static )?((?:unsigned )?\w+ ?\*{0,2}) ?(?:__fastcall )?(?:\w+::)?(\w+)\([^;{}]*\)(?: const)?\s*[;{]", text, re.M):
            if m[1].split()[0] not in ("return", "else", "new", "delete", "case", "goto"):
                returns.setdefault(m[2], set()).add(m[1].strip())
    one = lambda found: {k: next(iter(v)) for k, v in found.items() if len(v) == 1}
    return one(members), structs, one(globals_), one(returns)


class Context:
    def __init__(self, signature, tree, members, structs, globals_=None, returns=None, inlines=None):
        self.structs, self.globals, self.returns, self.inlines = structs, globals_ or {}, returns or {}, inlines or {}
        self.members = members
        self.locals, self.params = {}, {}
        params = signature[signature.find("(") + 1 : signature.rfind(")")]
        for p in split_top(params, ","):
            m = declaration(p.strip() + ";")
            if m:
                self.locals[m["name"]] = self.params[m["name"]] = m["type"]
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


def own_exits(node):
    """Statements inside a loop body whose break would leave this loop."""
    if node[0] == "s":
        yield node
    elif node[0] in ("b", "if"):
        kids = node[1] if node[0] == "b" else [c for c in node[2:] if c is not None]
        for kid in kids:
            yield from own_exits(kid)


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
    for b in blocks(tree):
        for loop, after in zip(b[1], b[1][1:]):
            if loop[0] in ("for", "while", "do") and after[0] == "s" and after[1].startswith("return"):
                body = loop[1] if loop[0] == "do" else loop[-1]
                found += [("exit", (node, after[1])) for node in own_exits(body) if node[1] in ("break;", after[1])]
    if not found:
        return False
    how, at = rng.choice(found)
    if how == "exit":
        node, result = at
        node[1] = result if node[1] == "break;" else "break;"
    elif how == "flip":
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


def m_swap(tree, rng, ctx):
    """Exchange two neighbouring statements, dependent or not: the score judges."""
    found = [(b[1], i) for b in blocks(tree) for i in range(len(b[1]) - 1) if b[1][i][0] == b[1][i + 1][0] == "s"]
    if not found:
        return False
    items, i = rng.choice(found)
    items[i], items[i + 1] = items[i + 1], items[i]
    return True


def m_stack(tree, rng, ctx):
    """Where a local is declared decides its stack slot and often its register."""
    found = [(b, i, d) for b in blocks(tree) for i, n in enumerate(b[1]) if n[0] == "s" and (d := declaration(n[1]))]
    if not found:
        return False
    block, i, d = rng.choice(found)
    items, name = block[1], d["name"]
    how = rng.choice(["top", "move", "move", "sink", "assign"])
    if how == "move":
        node = items.pop(i)
        first = next((k for k, x in enumerate(items) if re.search(rf"\b{name}\b", render(x))), len(items))
        items.insert(rng.randrange(first + 1), node)
    elif how == "sink":
        users = [k for k in range(i + 1, len(items)) if re.search(rf"\b{name}\b", render(items[k]))]
        inner = users and [n for n in walk(items[users[0]]) if n[0] == "b" and re.search(rf"\b{name}\b", render(n))]
        if not inner or len(users) > 1:
            return False
        rng.choice(inner)[1].insert(0, items.pop(i))
    else:
        if d["type"].endswith("&") or d["const"] and d["init"]:
            return False
        plain = f"{d['type']} {name};"
        if d["init"]:
            items[i] = ["s", f"{name} = {d['init']};"]
        else:
            del items[i]
        if how == "top" or not d["init"]:
            tree[1].insert(rng.randrange(1 + next((k for k, x in enumerate(tree[1]) if x[0] != "s" or not declaration(x[1])), len(tree[1]))), ["s", plain])
        else:
            items.insert(rng.randrange(i + 1), ["s", plain])
    return True


RETYPE = ["int", "unsigned int", "short", "unsigned short", "char", "unsigned char", "long", "float", "double"]


def m_retype(tree, rng, ctx):
    found = []
    for n in walk(tree):
        k = 1
        if n[0] in ("s", "for"):
            text = n[1] if n[0] == "s" else n[1] + ";"
            d = declaration(text)
            if d and (d["type"] in RETYPE or d["type"] == "unsigned"):
                found.append((n, k, d["type"]))
    if not found:
        return False
    node, k, old = rng.choice(found)
    group = ["float", "double"] if old in ("float", "double") else RETYPE[:7]
    new = rng.choice([t for t in group if t != old])
    node[k] = node[k].replace(old, new, 1)
    return True


def terms(expr):
    """Top level operands of a chain of one operator: (operator, operands) or None."""
    for op in ("+", "*"):
        parts = [p.strip() for p in split_top(expr.replace("->", "\x00").replace("++", "\x01"), op)]
        parts = [p.replace("\x00", "->").replace("\x01", "++") for p in parts]
        if len(parts) > 1 and all(p and p[-1] not in "+-*/=<>!&|" for p in parts):
            if op == "*" and any(len(split_top(p, c)) > 1 for p in parts for c in "-<>=&|?"):
                continue
            if op == "+" and any(len(split_top(p, c)) > 1 for p in parts for c in "<>=&|?"):
                continue
            return op, parts
    return None


def groups(text):
    """(start, end) of the right hand side and of every parenthesised part."""
    assign = ASSIGN.search(text)
    if assign and text.endswith(";"):
        yield assign.end(), len(text) - 1
    if text.startswith("return ") and text.endswith(";"):
        yield 7, len(text) - 1
    for i, c in enumerate(text):
        if c == "(":
            try:
                yield i + 1, closing(text, i)
            except ValueError:
                return


def m_terms(tree, rng, ctx):
    """Order and bracketing of sums and products, which is the order of the FPU instructions."""
    found = []
    for node, i in expression_slots(tree):
        for a, b in groups(node[i]):
            chain = terms(node[i][a:b].strip())
            if chain:
                found.append((node, i, a, b, *chain))
    if not found:
        return False
    node, i, a, b, op, parts = rng.choice(found)
    if len(parts) > 2 and rng.random() < 0.5:
        k = rng.randrange(len(parts) - 1)
        parts[k : k + 2] = [f"({parts[k]} {op} {parts[k + 1]})"]
    else:
        x, y = rng.sample(range(len(parts)), 2)
        parts[x], parts[y] = parts[y], parts[x]
    node[i] = node[i][:a] + (" " if node[i][a - 1 : a] == "=" else "") + f" {op} ".join(parts) + node[i][b:]
    return True


def m_block(tree, rng, ctx):
    """Add or remove braces around statements: stack slots of locals are reused between blocks."""
    add = [(b[1], i) for b in blocks(tree) for i in range(len(b[1])) if b[1][i][0] != "c"]
    drop = [(b[1], i) for b in blocks(tree) for i, n in enumerate(b[1]) if n[0] == "b"]
    if drop and rng.random() < 0.7:
        items, i = rng.choice(drop)
        items[i : i + 1] = items[i][1]
        return True
    if not add:
        return False
    items, i = rng.choice(add)
    j = rng.randrange(i + 1, len(items) + 1)
    if any(x[0] == "c" and x[1].startswith("case") for x in items[i:j]):
        return False
    items[i:j] = [["b", items[i:j]]]
    return True


def m_param(tree, rng, ctx):
    """Work on a copy of a parameter."""
    found = [(n, t) for n, t in ctx.params.items() if re.search(rf"\b{n}\b", render(tree)) and not t.endswith("&")]
    if not found:
        return False
    name, type_ = rng.choice(found)
    copy_ = next(f"copy{n}" for n in range(1, 99) if f"copy{n}" not in ctx.locals)
    pattern = re.compile(rf"(?<![\w.>]){name}\b")
    for node in walk(tree):
        for i in range(1, len(node)):
            if isinstance(node[i], str):
                node[i] = pattern.sub(copy_, node[i])
    # a reference keeps the parameter's own slot: the result of a conversion is stored there at once
    by_reference = "&" if rng.random() < 0.4 else ""
    tree[1].insert(0, ["s", f"{type_}{by_reference} {copy_} = {name};"])
    return True


def m_ref(tree, rng, ctx):
    """A reference or pointer to an element that is named several times, or a reference to a plain member
    declared early: that turns the operand order and base register of every access to it."""
    if rng.random() < 0.5:
        return member_reference(tree, rng, ctx)
    found = []
    for b in blocks(tree):
        for i, node in enumerate(b[1]):
            text = render(node)
            for m in re.finditer(r"(?<![\w.>])((?:\w+(?:->|\.))*(m_\w+))\[(\w+)\]", text):
                type_ = ctx.members.get(m[2])
                if type_ and text.count(m[0]) + sum(render(x).count(m[0]) for x in b[1][i + 1 :]) > 1:
                    found.append((b[1], i, m[0], type_))
    if not found:
        return False
    items, i, expr, type_ = rng.choice(found)
    name = next(f"item{n}" for n in range(1, 99) if f"item{n}" not in ctx.locals)
    pointer = rng.random() < 0.5 and not type_.endswith("*")

    def replace(node):
        for k in range(1, len(node)):
            if isinstance(node[k], str):
                if pointer:
                    node[k] = node[k].replace(expr + ".", name + "->").replace("&" + expr, name).replace(expr, "*" + name)
                else:
                    node[k] = node[k].replace(expr, name)
            elif isinstance(node[k], list):
                if node[0] == "b":
                    for x in node[k]:
                        replace(x)
                else:
                    replace(node[k])

    for node in items[i:]:
        replace(node)
    items.insert(i, ["s", f"{type_}* {name} = &{expr};" if pointer else f"{type_}& {name} = {expr};"])
    return True


def member_reference(tree, rng, ctx):
    body = rng.choice([next(iter(blocks(tree)), None), *blocks(tree)])
    text = render(body) if body else ""
    plain = {"int", "float", "short", "char", "bool", "long", "unsigned int", "unsigned", "unsigned short", "unsigned char"}
    found = sorted({(m[1], ctx.members[m[2]]) for m in re.finditer(r"(?<![\w.>])((?:\w+(?:->|\.))*(m_\w+))\b(?![\[(.]|->)", text)
                    if ctx.members.get(m[2]) and (ctx.members[m[2]] in plain or ctx.members[m[2]].endswith("*"))})
    if not found or body is None:
        return False
    expr, type_ = rng.choice(found)
    name = next(f"field{n}" for n in range(1, 99) if f"field{n}" not in ctx.locals)

    def replace(node):
        for k in range(1, len(node)):
            if isinstance(node[k], str):
                node[k] = re.sub(rf"(?<![\w.>]){re.escape(expr)}\b", name, node[k])
            elif isinstance(node[k], list):
                if node[0] == "b":
                    for x in node[k]:
                        replace(x)
                else:
                    replace(node[k])

    items = body[1]
    for node in items:
        replace(node)
    items.insert(rng.randrange(min(len(items), 4)) if items else 0, ["s", f"{type_}& {name} = {expr};"])
    return True


def m_shape(tree, rng, ctx):
    """More equivalent spellings: nested ifs, pretested loops, ternaries, off by one bounds."""
    found = []
    for node in walk(tree):
        if node[0] == "if":
            if node[3] is None and len(split_top(node[1].replace("&&", "\x02"), "\x02")) > 1 and "||" not in node[1]:
                found.append(("nest", node))
            if node[3] is None:
                inner = node[2][1] if node[2][0] == "b" else [node[2]]
                if len(inner) == 1 and inner[0][0] == "if" and inner[0][3] is None:
                    found.append(("join", node))
            a, b = node[2], node[3]
            if b is not None:
                a = a[1][0] if a[0] == "b" and len(a[1]) == 1 else a
                b = b[1][0] if b[0] == "b" and len(b[1]) == 1 else b
                ma = a[0] == "s" and re.match(r"([\w.>\[\]-]+) = ([^?]+);$", a[1])
                mb = b[0] == "s" and re.match(r"([\w.>\[\]-]+) = ([^?]+);$", b[1])
                if ma and mb and ma[1] == mb[1]:
                    found.append(("select", (node, ma[1], ma[2], mb[2])))
        if node[0] == "while":
            found.append(("guard", node))
        if node[0] == "b":
            for i, child in enumerate(node[1]):
                m = child[0] == "s" and re.fullmatch(r"((?:[\w.\[\]]|->)+) = ((?:[\w.\[\]]|->)+) = (-?\w+);", child[1])
                if m:
                    found.append(("unchain", (node[1], i, m)))
        if (node[0] == "for" and not "".join(node[1:4]).strip(" ;")) or (node[0] == "while" and node[1] in ("1", "true")):
            found.append(("forever", node))
    for slot in expression_slots(tree):
        for m in re.finditer(r"(<=|>=|(?<![-<>])<|(?<![-<>])>) (\d+)\b(?!\.)", slot[0][slot[1]]):
            found.append(("bound", (slot, m.span(), m[1], int(m[2]))))
    if not found:
        return False
    how, at = rng.choice(found)
    if how == "nest":
        parts = split_top(at[1].replace("&&", "\x02"), "\x02")
        k = rng.randrange(1, len(parts))
        first = " && ".join(p.strip() for p in parts[:k])
        second = " && ".join(p.strip() for p in parts[k:])
        at[1:] = [first, ["b", [["if", second, at[2], None]]], None]
    elif how == "join":
        inner = at[2][1][0] if at[2][0] == "b" else at[2]
        at[1:] = [f"({at[1]}) && ({inner[1]})" if "||" in at[1] + inner[1] else f"{at[1]} && {inner[1]}", inner[2], None]
    elif how == "select":
        node, target, a, b = at
        node[:] = ["s", f"{target} = {node[1]} ? {a} : {b};"]
    elif how == "forever":
        at[:] = ["while", "1", at[4]] if at[0] == "for" else ["for", "", "", "", at[2]]
    elif how == "unchain":
        items, i, m = at
        items[i : i + 1] = [["s", f"{m[2]} = {m[3]};"], ["s", f"{m[1]} = {m[3]};"]]
    elif how == "guard":
        at[:] = ["if", at[1], ["b", [["do", at[2], at[1]]]], None]
    else:
        (node, i), (a, b), op, n = at
        other, m = {"<": ("<=", n - 1), "<=": ("<", n + 1), ">": (">=", n + 1), ">=": (">", n - 1)}[op]
        node[i] = node[i][:a] + f"{other} {m}" + node[i][b:]
    return True


def simple_statements(tree):
    """(items, index) of every simple statement in a block."""
    return [(b[1], i) for b in blocks(tree) for i, n in enumerate(b[1]) if n[0] == "s"]


SCALARS = {"int", "unsigned int", "unsigned", "short", "unsigned short", "char", "unsigned char", "bool", "long", "unsigned long",
           "float", "double", "BOOL", "DWORD", "UINT", "HDC", "HWND", "HANDLE"}


def fresh(ctx, stem):
    return next(f"{stem}{n}" for n in range(1, 99) if f"{stem}{n}" not in ctx.locals)


def m_hoist(tree, rng, ctx):
    """A global, parameter or call result into a local in front of the statement that uses it."""
    found = []
    for b in blocks(tree):
        for i, node in enumerate(b[1]):
            if node[0] not in ("s", "if", "switch") or re.search(r"&&|\|\||\?", node[1]):
                continue
            matches = list(TOKEN.finditer(node[1]))
            tokens = [m[0] for m in matches]
            assign = next((k for k, t in enumerate(tokens) if t == "="), -1) if node[0] == "s" else -1
            for s, e in all_primaries(tokens):
                if s <= assign or (s and tokens[s - 1] in ("&", "++", "--", "new", "delete")) or (e < len(tokens) and tokens[e] in ("++", "--", "=")):
                    continue
                expr = node[1][matches[s].start() : matches[e - 1].end()]
                type_ = ctx.globals.get(expr) or ctx.params.get(expr)
                call = re.fullmatch(r"(?:(?:[\w\]]|->|\.|::)*?)(\w+)\(.*\)", expr)
                if not type_ and call and not (e == len(tokens) - 1 and s == 0):
                    type_ = ctx.returns.get(call[1])
                if type_ and (type_ in SCALARS or type_.endswith("*")):
                    found.append((b[1], i, expr, type_))
    if not found:
        return False
    items, i, expr, type_ = rng.choice(found)
    name = fresh(ctx, "hold")
    pattern = re.compile(r"(?<![\w.>])" + re.escape(expr) + r"(?![\w(]|\s*=(?!=))")
    items[i][1], count = pattern.subn(name, items[i][1], count=1)
    if not count:
        return False
    if re.fullmatch(r"\w+", expr):  # the same value further down, as far as it goes
        for node in items[i : i + 1 + rng.choice([0, 0, 1, 2, 9])]:
            for x in walk(node):
                for k in range(1, len(x)):
                    if isinstance(x[k], str) and rng.random() < 0.8:
                        x[k] = pattern.sub(name, x[k])
    items.insert(i, ["s", f"{type_} {name} = {expr};"])
    return True


def m_settle(tree, rng, ctx):
    """Put the result of a call where its local is used next, the reverse of m_hoist."""
    found = []
    for items, i in simple_statements(tree):
        d = declaration(items[i][1])
        if d and d["init"] and has_call(d["init"]) and i + 1 < len(items):
            rest = "\n".join(render(x) for x in items[i + 1 :])
            if len(re.findall(rf"\b{d['name']}\b", rest)) == 1 and items[i + 1][0] in ("s", "if", "switch"):
                if re.search(rf"\b{d['name']}\b", items[i + 1][1]):
                    found.append((items, i, d))
    if not found:
        return False
    items, i, d = rng.choice(found)
    items[i + 1][1] = re.sub(rf"\b{d['name']}\b", lambda _: d["init"], items[i + 1][1])
    del items[i]
    return True


def m_delete(tree, rng, ctx):
    """delete as destructor call and release of the memory kept in a pointer of its own."""
    found = [(items, i) for items, i in simple_statements(tree) if re.match(r"delete [^\[]", items[i][1])]
    if not found:
        return False
    items, i = rng.choice(found)
    expr = items[i][1][7:].rstrip(";").strip()
    cast = re.match(r"\((\w+)\*\) ?", expr)
    plain = expr[cast.end() :] if cast else expr
    type_ = cast[1] if cast else (ctx.globals.get(expr) or ctx.locals.get(expr) or ctx.members.get(expr) or "").rstrip("* ")
    if not type_:
        return False
    name = fresh(ctx, "memory")
    items[i : i + 1] = [["s", f"void* {name} = {plain};"], ["s", f"({expr})->~{type_}();"], ["s", f"operator delete({name});"]]
    return True


def m_step(tree, rng, ctx):
    """p++ as a statement of its own or inside the last use before it."""
    found = []
    for items, i in simple_statements(tree):
        m = re.fullmatch(r"(\w+)(\+\+|--);|(\+\+|--)(\w+);", items[i][1])
        if m and i and items[i - 1][0] == "s":
            name = m[1] or m[4]
            if len(re.findall(rf"\b{name}\b", items[i - 1][1])) == 1 and not declaration(items[i - 1][1]):
                found.append(("in", items, i, name, m[2] or m[3]))
        for m in re.finditer(r"(?<![\w.>])(\w+)(\+\+|--)(?=[\])) ;])", items[i][1]):
            if items[i][1] != m[0] + ";":
                found.append(("out", items, i, m, None))
    for node in walk(tree):
        if node[0] == "for" and node[3]:
            found.append(("body", node, None, None, None))
        if node[0] == "for" and node[4][0] == "b" and node[4][1] and re.fullmatch(r"\w+(\+\+|--);|\w+ [+-]= \w+;", node[4][1][-1][1] if node[4][1][-1][0] == "s" else ""):
            found.append(("head", node, None, None, None))
    if not found:
        return False
    how, items, i, at, op = rng.choice(found)
    if how == "in":
        items[i - 1][1] = re.sub(rf"\b{at}\b", at + op, items[i - 1][1])
        del items[i]
    elif how == "out":
        text = items[i][1]
        items[i][1] = text[: at.start()] + at[1] + text[at.end() :]
        items.insert(i + 1, ["s", f"{at[1]}{at[2]};"])
    elif how == "body":
        parts = split_top(items[3], ",")
        if "continue" in render(items[4]):
            return False
        if items[4][0] != "b":
            items[4] = ["b", [items[4]]]
        items[4][1].append(["s", parts.pop(rng.randrange(len(parts))).strip() + ";"])
        items[3] = ",".join(parts).strip()
    else:
        step = items[4][1].pop()[1].rstrip(";")
        items[3] = rng.choice([f"{items[3]}, {step}", f"{step}, {items[3]}"]) if items[3] else step
    return True


def m_alias(tree, rng, ctx):
    """int left = count - 1; ... left--; as count - 1 and count--, without the local."""
    found = []
    for items, i in simple_statements(tree):
        d = declaration(items[i][1])
        m = d and d["init"] and re.fullmatch(r"(\w+)(?: ([+-]) (\w+))?", d["init"])
        if m and m[1] in ctx.locals:
            found.append((items, i, d["name"], m))
    if not found:
        return False
    items, i, name, m = rng.choice(found)
    value = f"({m[0]})" if m[2] else m[1]
    step = re.compile(rf"(?<![\w.>]){name}(?=\+\+|--| [+-]= )|(?<=\+\+|--){name}\b")
    for later in items[i + 1 :]:
        for node, k in expression_slots(later):
            node[k] = re.sub(rf"(?<![\w.>]){name}\b", lambda _: value, step.sub(m[1], node[k]))
    del items[i]
    return True


def inline_functions(text):
    """name -> [(parameters as (type, name), body without braces)] of the free inline functions in a text."""
    found = {}
    for m in re.finditer(r"^inline [\w &*]+?\b(\w+)\(([^()]*)\)\s*(?=\{)", text, re.M):
        params = [re.fullmatch(r"\s*(.+?)\s*(\w+)\s*", p) for p in split_top(m[2], ",")]
        if all(params):
            body = text[m.end() : closing(text, m.end()) + 1]
            found.setdefault(m[1], []).append(([(q[1], q[2]) for q in params], body))
    return found


def m_expand(tree, rng, ctx):
    """Write out the call of an inline function, so that the other mutations reach what is inside."""
    found = []
    for items, i in [(b[1], i) for b in blocks(tree) for i, n in enumerate(b[1]) if n[0] in ("s", "if")]:
        for m in re.finditer(r"(?<![\w.>:])(\w+)\(", items[i][1]):
            args = m[1] in ctx.inlines and split_top(items[i][1][m.end() : closing(items[i][1], m.end() - 1)], ",")
            for params, body in ctx.inlines[m[1]] if args else ():
                if len(params) == len(args):
                    found.append((items, i, m, [a.strip() for a in args], params, body))
    if not found:
        return False
    items, i, m, args, params, body = rng.choice(found)
    text = items[i][1]
    end = closing(text, m.end() - 1) + 1
    inner = parse(body)
    names = {d["name"]: fresh(ctx, d["name"]) for x in walk(inner) if x[0] == "s" and (d := declaration(x[1]))}
    before = []
    for (type_, name), arg in zip(params, args):
        simple = re.fullmatch(r"-?(?:[\w.\[\]]|->)+", arg)
        if type_.endswith("&") or (simple and rng.random() < 0.6):
            names[name] = arg if re.fullmatch(r"(?:[\w.\[\]]|->)+", arg) else f"({arg})"
        else:
            names[name] = fresh(ctx, name.removeprefix("p_"))
            before.append(["s", f"{type_.removeprefix('const ')} {names[name]} = {arg};"])
    pattern = re.compile(r"(?<![\w.>])(" + "|".join(map(re.escape, names)) + r")\b") if names else None
    for x in walk(inner):
        for k in range(1, len(x)):
            if isinstance(x[k], str) and pattern:
                x[k] = pattern.sub(lambda q: names[q[1]], x[k])
    statements = before + inner[1]
    last = statements[-1] if statements else None
    if last and last[0] == "s" and last[1].startswith("return "):
        items[i][1] = text[: m.start()] + f"({last[1][7:-1]})" + text[end:]
        items[i:i] = statements[:-1]
    elif m.start() == 0 and text[end:] == ";" and not any(x[0] == "s" and x[1].startswith("return") for x in walk(inner)):
        wrap = any(x[0] == "s" and declaration(x[1]) for x in statements) and rng.random() < 0.5
        items[i : i + 1] = [["b", statements]] if wrap else statements
    else:
        return False
    return True


# Inline functions the original may have had at a place: arguments by value or by reference decide what is
# copied, spilled or kept on the FPU. run() puts them in front of the function; a hit is only a lead, it has
# to be rewritten with a method that means something, so apply() leaves such bodies alone.
HELPERS = """template <class T> inline T ByValue(T p_v) { return p_v; }
template <class T> inline const T& ByRef(const T& p_v) { return p_v; }
template <class T, class U> inline void Put(T& p_d, U p_v) { p_d = p_v; }
template <class T, class U> inline void PutRef(T& p_d, const U& p_v) { p_d = p_v; }
template <class T, class U> inline void Put2(T& p_a, T& p_b, U p_x, U p_y) { p_a = p_x; p_b = p_y; }
template <class T, class U> inline void Put2Ref(T& p_a, T& p_b, const U& p_x, const U& p_y) { p_a = p_x; p_b = p_y; }
"""
HELPER = re.compile(r"\b(ByValue|ByRef|Put2Ref|Put2|PutRef|Put)\(")


def m_helper(tree, rng, ctx):
    found = []
    assign = lambda node: node[0] == "s" and not declaration(node[1]) and re.fullmatch(r"((?:[\w.\[\]]|->)+) = ([^=]+);", node[1])
    for items, i in simple_statements(tree):
        m = assign(items[i])
        if m:
            found.append(("one", items, i, m, None))
            n = i + 1 < len(items) and assign(items[i + 1])
            if n:
                found += 2 * [("two", items, i, m, n)]
    for node, k in expression_slots(tree):
        if m := HELPER.search(node[k]):
            found.append(("drop", node, k, m, None))
        matches = list(TOKEN.finditer(node[k]))
        tokens = [m[0] for m in matches]
        for s, e in all_primaries(tokens):
            expr = node[k][matches[s].start() : matches[e - 1].end()]
            if (s == 0 and node[0] == "s") or (s and tokens[s - 1] in ("&", "++", "--", "new", "delete", "=")) or (e < len(tokens) and (tokens[e] in ("++", "--") or ASSIGN.fullmatch(tokens[e]))):
                continue
            if ctx.type_of(expr) in ("float", "double", "int", "unsigned int"):
                found.append(("value", node, k, (matches[s].start(), matches[e - 1].end()), expr))
    if not found:
        return False
    how, at, i, m, n = rng.choice(found)
    ref = rng.choice(["", "Ref"])
    if how == "one":
        at[i][1] = f"Put{ref}({m[1]}, {m[2]});"
    elif how == "two":
        at[i : i + 2] = [["s", f"Put2{ref}({m[1]}, {n[1]}, {m[2]}, {n[2]});"]]
    elif how == "value":
        at[i] = at[i][: m[0]] + f"{'ByRef' if ref else 'ByValue'}({n})" + at[i][m[1] :]
    else:
        end = closing(at[i], m.end() - 1)
        parts = [p.strip() for p in split_top(at[i][m.end() : end], ",")]
        if m[1].startswith("By"):
            at[i] = at[i][: m.start()] + parts[0] + at[i][end + 1 :]
        elif len(parts) == 2:
            at[i] = f"{parts[0]} = {parts[1]};"
        else:
            at[:] = ["b", [["s", f"{parts[0]} = {parts[2]};"], ["s", f"{parts[1]} = {parts[3]};"]]]
    return True


def m_cast(tree, rng, ctx):
    """Rounding and width of one operand, and comparisons written the other way round."""
    found = []
    for node, k in expression_slots(tree):
        for m in re.finditer(r"\((?:float|double|int|short|unsigned int|unsigned short)\) ?(?=[\w(])", node[k]):
            found.append((node, k, m.span(), ""))
        matches = list(TOKEN.finditer(node[k]))
        tokens = [m[0] for m in matches]
        for s, e in all_primaries(tokens):
            expr = node[k][matches[s].start() : matches[e - 1].end()]
            if (s == 0 and node[0] == "s") or (s and tokens[s - 1] in ("&", "++", "--", "new", "delete")) or (e < len(tokens) and (tokens[e] in ("++", "--") or ASSIGN.fullmatch(tokens[e]))):
                continue
            type_ = ctx.type_of(expr)
            if type_ in ("float", "double"):
                found.append((node, k, (matches[s].start(), matches[e - 1].end()), f"({rng.choice(['double', 'float'])}) {expr}"))
            elif type_ in ("int", "unsigned int", "short", "unsigned short", "unsigned char"):
                found.append((node, k, (matches[s].start(), matches[e - 1].end()), f"({rng.choice(['int', 'unsigned int'])}) {expr}"))
        if node[0] in ("if", "while") and k == 1 and not re.search(r"&&|\|\|", node[k]):
            m = re.fullmatch(r"([^<>=!]+) (<=|>=|<|>) ([^<>=!]+)", node[k].replace("->", "\x00"))
            if m:
                other = {"<": ">=", ">=": "<", ">": "<=", "<=": ">"}[m[2]]
                found += 3 * [(node, k, (0, len(node[k])), f"!({m[1]} {other} {m[3]})".replace("\x00", "->"))]
    if not found:
        return False
    node, k, (a, b), text = rng.choice(found)
    node[k] = node[k][:a] + text + node[k][b:]
    return True


def m_tail(tree, rng, ctx):
    """Copy what follows an if into both branches, or take a common end out of them."""
    found = []
    for b in blocks(tree):
        for i, node in enumerate(b[1]):
            if node[0] != "if":
                continue
            if i + 1 < len(b[1]) and not any(x[0] == "c" or (x[0] == "s" and declaration(x[1])) for x in b[1][i + 1 :]):
                found.append(("copy", b[1], i))
            a, c = node[2], node[3]
            if c is not None and a[0] == c[0] == "b" and a[1] and c[1] and a[1][-1] == c[1][-1]:
                found.append(("merge", b[1], i))
    if not found:
        return False
    how, items, i = rng.choice(found)
    node = items[i]
    if how == "merge":
        items.insert(i + 1, node[2][1].pop())
        node[3][1].pop()
        return True
    n = rng.choice([1, 1, 2, 3, len(items)])
    tail = items[i + 1 : i + 1 + n]
    for k in (2, 3):
        child = node[k] if node[k] is not None else ["b", []]
        if not ends_in_jump(child):
            node[k] = ["b", (child[1] if child[0] == "b" else [child]) + copy.deepcopy(tail)]
    del items[i + 1 : i + 1 + n]
    return True


def m_address(tree, rng, ctx):
    """&a[i] and a + i, p[0] and *p, the order of && and ||, 1 - x and -(x - 1)."""
    found = []
    for node, k in expression_slots(tree):
        for m in re.finditer(r"&((?:\w+(?:->|\.))*\w+)\[([^\[\]]+)\](?![.\[]|->)", node[k]):
            found.append((node, k, m.span(), rng.choice([f"({m[1]} + {m[2]})", f"({m[2]} + {m[1]})"])))
        for m in re.finditer(r"(?<![\w.>])(\w+)\[0\]", node[k]):
            found.append((node, k, m.span(), f"(*{m[1]})"))
        for m in re.finditer(r"(?<=[=(,] )\*(\w+)(?![\w.(\[]|->)", node[k]):
            found.append((node, k, m.span(), f"{m[1]}[0]"))
        for sign in ("&&", "||"):
            parts = split_top(node[k].replace(sign, "\x02"), "\x02")
            if node[0] in ("if", "while") and len(parts) > 1 and not re.search(r"\|\||&&", "".join(parts)):
                x = rng.randrange(len(parts) - 1)
                parts = [p.strip() for p in parts]
                parts[x], parts[x + 1] = parts[x + 1], parts[x]
                found.append((node, k, (0, len(node[k])), f" {sign} ".join(parts)))
        for m in re.finditer(r"(?<=[=(,] )((?:[\w.\[\]]|->)+) - ((?:[\w.\[\]]|->)+)(?=[;),])", node[k]):
            found.append((node, k, m.span(), f"-({m[2]} - {m[1]})"))
    if not found:
        return False
    node, k, (a, b), text = rng.choice(found)
    node[k] = node[k][:a] + text + node[k][b:]
    return True


def m_carry(tree, rng, ctx):
    """for (int i = 0; ..; i++) { T* x = &a[i]; as T* x = &a[i] in front and x = &a[i] in the step."""
    found = []
    for b in blocks(tree):
        for i, node in enumerate(b[1]):
            if node[0] != "for" or node[4][0] != "b" or not node[4][1] or not node[3]:
                continue
            counter = re.match(r"(?:\w+ )*(\w+) = ", node[1])
            for k, inner in enumerate(node[4][1][:3]):
                d = declaration(inner[1]) if inner[0] == "s" else None
                if d and d["init"] and "&" not in d["type"] and counter and re.search(rf"\b{counter[1]}\b", d["init"]):
                    found.append((b[1], i, node, k, d))
    if not found:
        return False
    items, i, node, k, d = rng.choice(found)
    del node[4][1][k]
    front = [["s", node[1] + ";"], ["s", f"{d['const'] or ''}{d['type']} {d['name']} = {d['init']};"]]
    node[1], node[3] = "", f"{node[3]}, {d['name']} = {d['init']}"
    items[i:i] = front
    return True


def m_path(tree, rng, ctx):
    """One use of a pointer or reference to an element through the element itself, or the other way round."""
    found = []
    for items, i in simple_statements(tree):
        d = declaration(items[i][1])
        if not d or not d["init"] or not re.search(r"[*&]$", d["type"].strip()):
            continue
        name, init, pointer = d["name"], d["init"], d["type"].strip().endswith("*")
        whole = init[1:] if pointer and init.startswith("&") else init if not pointer else None
        if not whole or has_call(whole):
            continue
        access = name + ("->" if pointer else ".")
        for later in items[i + 1 :]:
            for node, k in expression_slots(later):
                for m in re.finditer(rf"(?<![\w.>]){re.escape(access)}", node[k]):
                    found.append((node, k, m, whole + "."))
                for m in re.finditer(rf"(?<![\w.>]){re.escape(whole)}\.", node[k]):
                    found.append((node, k, m, access))
    if not found:
        return False
    node, k, m, text = rng.choice(found)
    node[k] = node[k][: m.start()] + text + node[k][m.end() :]
    return True


def signed_terms(expr):
    """a - b + 1 -> [("+", "a"), ("-", "b"), ("+", "1")], None if there is anything weaker than a sum."""
    tokens = list(TOKEN.finditer(expr))
    depth, sign, start, out = 0, "+", 0, []
    for n, m in enumerate(tokens):
        depth += m[0] in ("(", "[")
        depth -= m[0] in (")", "]")
        if depth:
            continue
        if m[0] in ("?", ":", "&", "|", "^", "<<", ">>", "<", ">", "&&", "||", "==", "!=", ",", "++", "--", "<=", ">="):
            return None
        if m[0] in ("+", "-") and n and tokens[n - 1][0] not in ("*", "/", "%", "+", "-"):
            out.append((sign, expr[start : m.start()].strip()))
            sign, start = m[0], m.end()
    out.append((sign, expr[start:].strip()))
    return out if all(t for _, t in out) else None


def m_split(tree, rng, ctx):
    """x = a - b + 1; as x = a; x -= b; x += 1;"""
    found = []
    for items, i in simple_statements(tree):
        m = re.fullmatch(r"((?:[\w &*]+[ *])?)([\w.\[\]>-]+?) = ([^=].*);", items[i][1])
        terms = m and not m[2].endswith("-") and not has_call(m[3]) and signed_terms(m[3])
        if terms and 1 < len(terms) < 5 and not (idents(m[2]) - ctx.locals.keys() - ctx.fields) & idents(m[3]):
            found.append((items, i, m, terms))
    if not found:
        return False
    items, i, m, terms = rng.choice(found)
    cut = rng.randrange(1, len(terms))
    first = " ".join(f"{s} {t}" if n else t for n, (s, t) in enumerate(terms[:cut]))
    items[i : i + 1] = [["s", f"{m[1]}{m[2]} = {first};"], *(["s", f"{m[2]} {s}= {t};"] for s, t in terms[cut:])]
    return True


def m_back(tree, rng, ctx):
    """x = a + w - 1; with w unused afterwards as w += a - 1; x = w;"""
    found = []
    for items, i in simple_statements(tree):
        m = re.fullmatch(r"(.+?) = ([^=].*);", items[i][1])
        terms = m and not has_call(m[2]) and signed_terms(m[2])
        if not terms or len(terms) < 2:
            continue
        rest = "\n".join(render(x) for x in items[i + 1 :])
        for n, (sign, t) in enumerate(terms):
            if sign == "+" and re.fullmatch(r"[A-Za-z_][\w.]*", t) and t.split(".")[0] in ctx.locals:
                if not re.search(rf"(?<![\w.>]){re.escape(t)}\b", rest) and not ctx.locals[t.split(".")[0]].endswith(("*", "&")):
                    found.append((items, i, m, terms, n))
    if not found:
        return False
    items, i, m, terms, n = rng.choice(found)
    w = terms.pop(n)[1]
    if rng.random() < 0.5 and terms[0][0] == "+":
        value = " ".join(f"{s} {t}" if k else t for k, (s, t) in enumerate(terms))
        extra = [["s", f"{w} += {value};"]]
    else:
        extra = [["s", f"{w} {s}= {t};"] for s, t in terms]
    items[i : i + 1] = [*extra, ["s", f"{m[1]} = {w};"]]
    return True


MUTATIONS = [(m_reorder, 3), (m_operands, 4), (m_temp, 3), (m_inline, 3), (m_declaration, 2), (m_control, 3), (m_struct, 1),
             (m_swap, 2), (m_stack, 6), (m_retype, 2), (m_terms, 3), (m_block, 1), (m_param, 1), (m_ref, 2), (m_shape, 2),
             (m_hoist, 3), (m_settle, 1), (m_delete, 0.3), (m_step, 2), (m_alias, 1), (m_cast, 2), (m_tail, 1), (m_address, 1), (m_helper, 2), (m_expand, 3),
             (m_carry, 1.5), (m_path, 3), (m_split, 2), (m_back, 1.5)]


def mutate(tree, rng, signature, types, count, used=None):
    done = 0
    for _ in range(count * 6):
        fn = rng.choices([m for m, _ in MUTATIONS], [w for _, w in MUTATIONS])[0]
        ctx = Context(signature, tree, *types)
        try:
            if fn(tree, rng, ctx):
                done += 1
                if used is not None:
                    used.append(fn.__name__)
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
        name = re.search(r"(?:(\w+)::)?(~?\w+)\s*\(", self.signature)
        self.name = name and name.groups()
        self.symbol = None
        self.theirs = variants.instructions(original_code(address))
        self.population, self.seen, self.tried, self.stale, self.asm = [], set(), 0, 0, set()

    def candidates(self, sections):
        name = self.name
        if name is None:
            return sections
        cls, fn = name
        key = f"??0{cls}@@" if cls and cls == fn else f"??1{cls}@@" if fn.startswith("~") else f"?{fn}@{cls}@@" if cls else f"?{fn}@@"
        return [s for s in sections if any(key in n for n in s[1])] or sections


@functools.cache
def function_starts():
    lines = (ROOT / "docs/funktionen.csv").read_text(encoding="utf-8").splitlines()[1:]
    return sorted({int(line.split(",")[0], 16) for line in lines} | set(matching.annotated()))


def original_code(address):
    """The function's code in the original: up to the first ret or jmp behind the furthest branch target.

    Switch jump tables follow that and are left out. A jump behind the next function is a call."""
    base, text = variants.pe_text(build.ORIG)
    limit = min((a for a in function_starts() if a > address), default=address + 0x4000)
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
            creationflags=subprocess.IDLE_PRIORITY_CLASS,
        )
    except (subprocess.TimeoutExpired, OSError) as error:
        return None, f"{type(error).__name__}: {error}"
    if done.returncode:
        return None, done.stdout.decode("cp850", "replace")
    try:
        return read_object(local.dir / "v.obj"), ""
    except OSError as error:  # one lost object must not end an hour of search
        return None, str(error)


def read_object(path):
    sections = []
    obj = path.read_bytes()
    if len(obj) < 20:  # CL can leave an empty object behind: a lost object, like a missing one
        raise OSError(f"empty object {path.name}")
    for code, masked, symbols in variants.code_sections(obj):
        patched = bytearray(code)
        for offset in sorted(masked)[::4]:
            patched[offset : offset + 4] = struct.pack("<I", variants.IMAGE.start)
        end = len(patched)  # relocated dwords at the very end are a switch jump table
        while end >= 4 and all(k in masked for k in range(end - 4, end)):
            end -= 4
        del patched[end:]
        sections.append((bytes(patched), [n for _, n in symbols]))
    return sections


def with_hdrstop(head):
    """Mark the end of the includes for the precompiled header, without moving any line if possible."""
    lines = head.split("\n")
    last = max((i for i, line in enumerate(lines) if line.startswith("#include")), default=None)
    if last is None:
        return None
    if last + 1 < len(lines) and not lines[last + 1].strip():
        lines[last + 1] = "#pragma hdrstop"
    else:
        lines.insert(last + 1, "#pragma hdrstop")
    return "\n".join(lines)


def slim(head, keep=0):
    """head without the bodies of the other functions: compiling those took most of the time.

    Bodies up to keep characters stay, the compiler inlines short functions without being asked."""
    out, at = [], 0
    for m in re.finditer(r"^// (?:FUNCTION|STUB): RCRACERS 0x[0-9a-fA-F]+[^\n]*\n", head, re.M):
        if m.start() < at:
            continue
        i = m.end()
        while i < len(head) and head[i] not in "{;":
            i = closing(head, i) + 1 if head[i] == "(" else skip_token(head, i)
        if i >= len(head) or head[i] == ";":
            continue  # the last one is the function itself
        signature = head[m.end() : i]
        if re.match(r"\s*(inline|template|static|class|struct)\b", signature) or head[m.start() - 1 : m.start()] not in ("\n", ""):
            continue
        if closing(head, i) - i < keep:
            continue
        out.append(head[at : m.start()])
        if "::" not in signature[: signature.find("(")]:
            out.append(signature.strip() + ";\n")
        at = closing(head, i) + 1
    return "".join(out) + head[at:]


def slimmed(t):
    """t with the shortest surroundings that leave its code alone, and its score."""
    first = score(t, t.body, t.include)
    for keep in (0, 500, 2000) if first else ():
        short = copy.copy(t)
        short.head, short.tail = slim(t.head, keep), "\n"
        if (score(short, t.body, t.include) or [0, 0])[1] == first[1]:
            t.head, t.tail = short.head, short.tail
            break
    return first


class Batch:
    """Many variants per compiler call: starting CL costs more than compiling one of these files."""

    def __init__(self, t):
        self.t = t
        self.dir = WORK / "cc" / f"batch{os.getpid()}-{threading.get_ident()}"
        self.dir.mkdir(parents=True, exist_ok=True)
        self.head = with_hdrstop(t.head)
        flags = [f for f in build.cflags(t.source) if f != "/Z7"]
        self.command = [str(build.TC / "BIN/CL.EXE"), *flags, *[f"/I{p}" for p in t.include]]
        self.pch = []
        if self.head:
            (self.dir / "h.cpp").write_text(self.head + t.body + t.tail, encoding="utf-8")
            if self.cl(["/Yc", "/Fpp.pch", "h.cpp"]) == 0:
                self.pch = ["/Yu", "/Fpp.pch"]

    def cl(self, args):
        env = {**os.environ, "INCLUDE": str(build.TC / "INCLUDE"), "LIB": str(build.TC / "LIB")}
        env["PATH"] = f"{build.TC / 'BIN'};{env['PATH']}"
        try:
            return subprocess.run(self.command + args, cwd=self.dir, env=env, capture_output=True, timeout=300,
                                  stdin=subprocess.DEVNULL, creationflags=subprocess.IDLE_PRIORITY_CLASS).returncode
        except (subprocess.TimeoutExpired, OSError):
            return 1

    def compile(self, bodies):
        """Sections of each body, None where it does not compile."""
        names = [f"b{k}" for k in range(len(bodies))]
        for name, body in zip(names, bodies):
            (self.dir / f"{name}.obj").unlink(missing_ok=True)
            (self.dir / f"{name}.cpp").write_text((self.head if self.pch else self.t.head) + body + self.t.tail, encoding="utf-8")
        self.cl(self.pch + [f"{name}.cpp" for name in names])
        out = []
        for name in names:
            try:
                out.append(read_object(self.dir / f"{name}.obj"))
            except OSError:
                out.append(None)
        return out


def noregs(i):
    """Without register names and stack slots."""
    i = re.sub(r"\[e[sb]p( [+-] 0x[0-9a-f]+| [+-] \d+)?\]", "[stack]", i)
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
    return None if sections is None else judge(target, sections, {})


def judge(target, sections, known):
    """Score compiled sections. known maps the hash of code already seen to its score."""
    pool = [s for s in sections if target.symbol in s[1]] if target.symbol else target.candidates(sections)
    best = None
    for code, names in pool:
        ours = variants.instructions(code)
        key = hashlib.md5("\n".join(ours).encode()).hexdigest()
        value = known.get(key)
        if value is None:
            value = known[key] = similarity(target.theirs, ours)
        if best is None or value > best[0]:
            best = (value, key, names[0] if names else None)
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
        found = {a: p for a, p in found.items() if a in below and not matching.handwritten(a)}
    return found


# ---------------------------------------------------------------- search


def state_file(address):
    return WORK / "state" / f"{address:08x}.json"


def save(t):
    state_file(t.address).write_text(json.dumps({
        "source": str(t.source), "base": t.body, "symbol": t.symbol, "tried": t.tried, "stale": t.stale,
        "start": t.start, "population": t.population}), encoding="utf-8")


def tidy(body):
    """Collapse nested helpers and casts and drop locals nobody reads, all of it only fills the length limit."""
    while True:
        short = re.sub(r"\b(ByValue|ByRef)\((ByValue|ByRef)\(((?:[^()]|\([^()]*\))*)\)\)", r"\2(\3)", body)
        short = re.sub(r"\((float|double|int|unsigned int)\) \((?:float|double|int|unsigned int)\) ", r"(\1) ", short)
        short = re.sub(r"\(\(([\w.]+)\)\)", r"(\1)", short)
        for line in re.findall(r"^ *[\w &*]+?[ &*]\w+(?: = [^();]+)?;$", short, re.M):
            d = declaration(line.strip())
            if d and len(re.findall(rf"\b{d['name']}\b", short)) == 1:
                short = short.replace(line + "\n", "", 1)
        if short == body:
            return body
        body = short


def insert(t, value, asm, body):
    for entry in t.population:
        if entry[1] == asm:  # same code: the shorter text wins, with some neutral drift
            if len(body) < len(entry[2]) or (random.random() < 0.1 and len(body) < 1.1 * len(entry[2])):
                entry[2] = body
            return
    t.population.append([value, asm, body])
    t.population.sort(key=lambda e: -e[0])
    del t.population[POPULATION:]


def child(t, rng, types, used):
    pick = lambda: min(rng.sample(t.population, min(3, len(t.population))), key=lambda e: -e[0])[2]
    for _ in range(20):
        body = pick()
        if len(t.population) > 1 and rng.random() < 0.25:
            body = crossover(t.body, body, pick(), rng)
        if len(body) > MAX_GROWTH * len(t.body):
            continue
        try:
            tree = parse(body)
            used.clear()
            mutate(tree, rng, t.signature, types, rng.choice([1, 1, 1, 2, 2, 3, 5]), used)
            body = tidy(render(tree))
        except (ValueError, AssertionError, IndexError):
            continue
        except MemoryError:  # keep the text that did it
            (WORK / f"memory_{t.address:08x}.txt").write_text(body, encoding="utf-8")
            raise
        if len(body) <= MAX_GROWTH * len(t.body) and body not in t.seen:
            t.seen.add(body)
            return body
    return None


def work(t, types, seconds, end):
    """One worker process on one function until it is hit or stops improving."""
    types = (*types, inline_functions("\n".join(p.read_text(encoding="utf-8") for p in t.include[0].rglob("*.h")) + "\n" + t.head))
    rng, used, gains, tried, known = random.Random(), [], Counter(), 0, {}
    batch = Batch(t)
    began = stop = time.time()
    while time.time() - stop < seconds and time.time() - began < 3 * seconds and time.time() < end and t.population[0][0] < 1:
        children = []
        for _ in range(BATCH):
            body = child(t, rng, types, used)
            if body is not None:
                children.append((body, set(used)))
        if not children:
            break
        for (body, mutations), sections in zip(children, batch.compile([b for b, _ in children])):
            tried += 1
            result = sections and judge(t, sections, known)
            if not result:
                continue
            value, asm, _ = result
            if value > t.population[0][0]:
                stop = time.time()
                gains.update(mutations)
            if value >= t.population[-1][0] or len(t.population) < POPULATION:
                insert(t, value, asm, body)
    return t.population, tried, gains


def prospect(t):
    """Bytes times the chance to get them: close ones first, idle ones later."""
    best = t.population[0][0]
    chance = 8 if best >= 0.99 else 5 if best >= 0.95 else 2 if best >= 0.8 else 0.4
    return t.size * chance / (1 + 3 * t.stale) ** 1.5


def run(seconds, addresses, src):
    import ctypes

    import guard

    guard.limit()  # a worker once grew to 219 GB

    ctypes.windll.kernel32.SetPriorityClass(ctypes.windll.kernel32.GetCurrentProcess(), 0x40)  # idle, children inherit it
    workers = int(os.environ.get("EVOLVE_WORKERS", 14))
    WORK.joinpath("state").mkdir(parents=True, exist_ok=True)
    shutil.rmtree(WORK / "cc", ignore_errors=True)
    shutil.rmtree(WORK / "head", ignore_errors=True)  # search the committed state, src/ may be mid-edit
    WORK.joinpath("head").mkdir()
    tar = subprocess.run(["git", "archive", "HEAD", "src"], cwd=ROOT, capture_output=True, check=True).stdout
    with tarfile.open(fileobj=io.BytesIO(tar)) as archive:
        archive.extractall(WORK / "head", filter="data")
    snapshot = WORK / "head/src"
    types = header_types(src if any(src.rglob("*.h")) else snapshot)
    sizes = {int(line.split(",")[0], 16): int(line.split(",")[1])
             for line in (ROOT / "docs/funktionen.csv").read_text(encoding="utf-8").splitlines()[1:]}
    skip = {int(a, 16) for a in os.environ.get("EVOLVE_SKIP", "").split()}
    targets = []
    for address, path in sorted(open_functions(src).items()):
        if addresses and address not in addresses or address in skip:
            continue
        copy_path = snapshot / path.relative_to(src) if src == ROOT / "src" else path
        try:
            t = Target(address, copy_path)
        except (ValueError, IndexError, OSError) as error:
            print(f"{address:#010x} skipped: {error}")
            continue
        t.include = [snapshot, copy_path.parent]
        marker = t.head.rindex(f"// FUNCTION: RCRACERS {address:#010x}")
        t.head = t.head[:marker] + HELPERS + t.head[marker:]
        t.size = sizes.get(address, 16)
        targets.append(t)

    def start(t):
        first = slimmed(t)
        saved = state_file(t.address)
        if saved.exists():
            old = json.loads(saved.read_text(encoding="utf-8"))
            if old["base"] == t.body:
                t.symbol, t.tried, t.population, t.start = old["symbol"], old["tried"], old["population"], old["start"]
                t.stale = old.get("stale", 0)
                t.population = [e for e in t.population if len(e[2]) <= MAX_GROWTH * len(t.body)] or t.population[:1]
                return
        if first is None:
            t.start = None
            return
        t.start, t.symbol = first[0], first[2]
        t.population = [[first[0], first[1], render(parse(t.body))]]
        again = score(t, t.population[0][2], t.include)  # the reformatted text is what gets mutated
        t.population = [[again[0], again[1], t.population[0][2]]] if again else [[first[0], first[1], t.body]]
        save(t)

    with ThreadPoolExecutor(workers) as pool:
        list(pool.map(start, targets))
    failed = [t for t in targets if t.start is None]
    same = [t for t in targets if t.start == 1]
    (WORK / "identical_but_not.txt").write_text("".join(f"{t.address:#010x} {t.source.name}\n" for t in same))
    print(f"{len(failed)} do not compile, {len(same)} have the original's shape already (wrong name or call: identical_but_not.txt)")
    live = [t for t in targets if t.start is not None and t.population[0][0] < 1]
    print(f"{len(live)} functions, {sum(t.size for t in live)} bytes to search", flush=True)
    began = last = time.time()
    running, gains, compiles, hits, hit_bytes = {}, Counter(), 0, 0, 0
    pool, strikes = ProcessPoolExecutor(workers), Counter()
    try:
        while True:
            while live and len(running) < workers and time.time() - began < seconds - 20:
                busy = Counter(t.address for t in running.values())
                least = min(busy[t.address] for t in live)
                t = max((t for t in live if busy[t.address] == least), key=prospect)
                t.seen = set()
                running[pool.submit(work, t, types, SLICE, began + seconds)] = t
            if not running:
                break
            done, _ = wait(running, return_when=FIRST_COMPLETED)
            broken = False
            for future in done:
                t = running.pop(future)
                before = t.population[0][0]
                try:
                    found, tried, gained = future.result()
                except Exception as error:  # one broken function must not end the night
                    strikes[t.address] += 1
                    print(f"{t.address:#010x} failed ({strikes[t.address]}): {error!r}", flush=True)
                    if strikes[t.address] > 1 and t in live:
                        live.remove(t)
                    broken = broken or isinstance(error, BrokenExecutor)
                    continue
                t.tried += tried
                compiles += tried
                if before == 1:
                    continue  # another worker was faster
                codes = {e[1] for e in found}
                merged = sorted(found + [e for e in t.population if e[1] not in codes], key=lambda e: -e[0])
                t.population = merged[:POPULATION]
                gains.update(gained)
                best = t.population[0][0]
                t.stale = 0 if best > before else t.stale + 1
                save(t)
                if best == 1:
                    live.remove(t)
                    hits, hit_bytes = hits + 1, hit_bytes + t.size
                    print(f"{time.time() - began:6.0f}s HIT {t.address:#010x} {t.size} bytes ({before:.4f})", flush=True)
            if broken:  # every other future of this pool is lost too, their functions are free again
                pool.shutdown(cancel_futures=True)
                pool, running = ProcessPoolExecutor(workers), {}
            if time.time() - last > 300:
                last = time.time()
                print(f"{time.time() - began:6.0f}s: {compiles} compiles ({compiles / (last - began):.0f}/s), "
                      f"{hits} hits, {hit_bytes} bytes", flush=True)
    finally:
        pool.shutdown()
    print(f"done: {compiles} compiles, {hits} hits, {hit_bytes} bytes; improvements by mutation: {dict(gains.most_common())}")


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


def flatter(body):
    """Without one or all superfluous blocks, with nested conditions joined."""
    tree = parse(body)
    total = sum(x[0] == "b" for b in blocks(tree) for x in b[1])
    for wanted in (None, *range(total)):
        tree, n = parse(body), -1

        def unwrap(items):
            nonlocal n
            out = []
            for x in items:
                if x[0] == "b":
                    n += 1
                    out += unwrap(x[1]) if wanted is None or n == wanted else [x]
                else:
                    out.append(x)
            return out

        for b in blocks(tree):
            b[1][:] = unwrap(b[1])
        yield render(tree)
    for k in range(sum(x[0] == "if" for x in walk(parse(body)))):
        tree = parse(body)
        node = [x for x in walk(tree) if x[0] == "if"][k]
        inner = node[2][1][0] if node[2][0] == "b" and len(node[2][1]) == 1 else None
        if node[3] is None and inner and inner[0] == "if" and inner[3] is None and "||" not in node[1] + inner[1]:
            node[1:] = [f"{node[1]} && {inner[1]}", inner[2], None]
            yield render(tree)


def minimise(t, body, types, pool):
    """Smallest variant found that still compiles to exactly the code of body."""
    want = score(t, body, t.include)[1]
    base = render(parse(t.body))

    def cost(text):
        hunks = reverts(*(re.sub(r"^ +", "", x, flags=re.M) for x in (base, text)))[0]  # nesting alone costs nothing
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
        kept = same(singles + sorted((others | set(shortcuts(body)) | set(flatter(body))) - {body}))
        if not kept:
            return body
        together = [h for h, c in zip(hunks, singles) if c in kept]
        all_at_once = same([undo(a, b, together)]) if len(together) > 1 else []
        body = all_at_once[0] if all_at_once else min(kept, key=cost)


def checked():
    subprocess.run([sys.executable, str(ROOT / "tools/matching.py")], capture_output=True, check=True, timeout=900)
    data = json.loads((ROOT / "build/report.json").read_text(encoding="utf-8"))["data"]
    ours = matching.annotated()
    return {int(e["address"], 16): e["matching"] for e in data if int(e["address"], 16) in ours}


def apply():
    """Splice improved bodies into src/ and keep only what reccmp confirms without losses elsewhere."""
    # only identical bodies: partial gains are full of filler and stay in the state folder for the next run
    better = {a: s for a, s in states() if s["population"][0][0] == 1 and s["start"] < 1 and not HELPER.search(s["population"][0][2])}
    before = checked()
    where = matching.annotated()
    types = header_types(ROOT / "src")
    import guard

    guard.limit()  # parallel compiles, like run()
    with ThreadPoolExecutor(int(os.environ.get("EVOLVE_WORKERS", 6))) as pool:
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
                t.source.write_text(t.head + re.sub(r"\}\n[ \t]*else\b", "} else", better[a]["population"][0][2]) + t.tail, encoding="utf-8", newline="\n")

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
    assert skip_token("x /* open", 2) == 9  # used to return 1 and loop
    assert list(swaps("x = a * b;")) == ["x = b * a;"]
    assert list(swaps("x = c / a * b;")) == [] and list(swaps("x = c - a + b;")) == []
    assert list(swaps("if (a < m_b->c)")) == ["if (m_b->c > a)"]
    assert signed_terms("a - b + f(c + 1)") == [("+", "a"), ("-", "b"), ("+", "f(c + 1)")] and signed_terms("a & b") is None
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
