# /// script
# requires-python = ">=3.12"
# dependencies = ["capstone", "tree-sitter==0.27.0", "tree-sitter-cpp==0.23.4"]
# ///
"""Search for the spelling of one function that Visual C++ 6 turns into the original bytes.

uv run tools/permute.py <src file> <address> [--minutes 1] [--jobs 12] [--seed 1]
uv run tools/permute.py --open [--rounds 3]     every annotated function below 100 %, a minute each

Two ways of making children share one population: blind rewriting, and aimed rewriting that crosses two
variants and mostly changes the lines whose code is wrong (the compiler's line numbers tell which).

The ten best variants of a function are kept in build/permute/<address>/top.json. The next run
goes on from there, also after the source changed.

Starts from the function as it stands in the source file, rewrites it at random (statement
order, temporaries, types, loops, conditions, inline helpers), compiles and keeps what comes
closer. Hundreds of variants go into one translation unit, so a variant costs milliseconds.
The source file is never touched. Results: build/permute/<address>/best.cpp (and match.cpp).

A hit compares instructions with addresses blanked. Confirm it with tools/matching.py. Rewrites may
change the meaning on the way; only an identical result says anything about the source.
"""

import argparse
import difflib
import functools
import json
import multiprocessing as mp
import os
import random
import re
import struct
import subprocess
import sys
import time
from pathlib import Path

import tree_sitter_cpp
from capstone import CS_ARCH_X86, CS_MODE_32, Cs
from tree_sitter import Language, Parser

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build_match as build  # noqa: E402
import matching  # noqa: E402
import guard  # noqa: E402
import tricks  # noqa: E402
from libmatch import code_sections, pe_text  # noqa: E402

ROOT = build.ROOT
IMAGE = range(0x401000, 0x1200000)  # operands in here are addresses
REGS = re.compile(r"\b(e?(?:ax|bx|cx|dx|si|di|bp)|[abcd][lh])\b")
INT_TYPES = ["int", "unsigned int", "unsigned char", "char", "short", "unsigned short", "bool"]
PARSER = Parser(Language(tree_sitter_cpp.language()))


# --- machine code -------------------------------------------------------------------------------


def instructions(code, offsets=None):
    out = []
    for where, _, mnemonic, ops in Cs(CS_ARCH_X86, CS_MODE_32).disasm_lite(code, 0):
        if offsets is not None:
            offsets.append(where)
        ops = "X" if mnemonic == "call" and ops.startswith("0x") else ops
        ops = re.sub(r"0x[0-9a-f]+", lambda m: "X" if int(m[0], 16) in IMAGE else m[0], ops)
        out.append(f"{mnemonic} {ops}")
    while out and out[-1].startswith(("nop", "int3")):
        out.pop()
    return out


def shape(ins):
    """Instruction without register names, stack offsets and jump distances."""
    ins = re.sub(r"\[esp[^\]]*\]", "[S]", ins)
    if ins[0] == "j":
        return ins.split()[0]
    return REGS.sub("r", ins)


def differences(ours, target):
    """What has to change to get from our code to the target, as a set of tokens that hold for any game:
    "- x" goes away, "+ x" is new, "~ x" stands elsewhere, "registers" and "stack" if only those differ."""
    a, b = [re.sub(r"0x[0-9a-f]{2,}|\b[1-9]\d\b", "N", shape(i)) for i in ours], [re.sub(r"0x[0-9a-f]{2,}|\b[1-9]\d\b", "N", shape(i)) for i in target]
    minus, plus, out = set(), set(), set()
    for tag, i0, i1, j0, j1 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if tag != "equal":
            minus.update(a[i0:i1])
            plus.update(b[j0:j1])
            continue
        for x, y in zip(ours[i0:i1], target[j0:j1]):
            if x != y:
                out.add("registers" if REGS.findall(x) != REGS.findall(y) else "stack")
    return out | {f"~ {t}" for t in minus & plus} | {f"- {t}" for t in minus - plus} | {f"+ {t}" for t in plus - minus}


class Effects:
    """Which rewrite tends to cause which differences, counted by learn.py on functions that are solved."""

    def __init__(self, path, rewrites):
        data = json.loads(path.read_text(encoding="utf-8"))
        self.rewrites, self.known = rewrites, data["rewrites"]
        self.total = max(sum(r["changed"] for r in self.known.values()), 1)
        self.common = {}
        for r in self.known.values():
            for token, count in r["tokens"].items():
                self.common[token] = self.common.get(token, 0) + count

    @functools.lru_cache(3000)
    def weights(self, listing, target):
        """The rewrites, the ones that caused such differences before come up more often."""
        tokens = [t for t in differences(listing.split("\n"), target.split("\n")) if t in self.common]
        out = []
        for rewrite, weight in self.rewrites:
            r = self.known.get(rewrite_name(rewrite))
            if r and tokens:
                lifts = []
                for t in tokens:
                    usual = self.common[t] / self.total
                    lifts.append(min((r["tokens"].get(t, 0) + 5 * usual) / (r["changed"] + 5) / usual, 8))
                weight *= 0.2 + sum(lifts) / len(lifts)
            out.append((rewrite, weight))
        return out


def rewrite_name(rewrite):
    return rewrite.name if isinstance(rewrite, tricks.Rule) else rewrite.__name__


def line_tables(obj):
    """symbol -> [(code offset, line relative to the opening brace)], from the COFF line numbers (/Zd)."""
    _, nsect, _, symptr, _, optsz, _ = struct.unpack_from("<HHIIIHH", obj)
    strtab = symptr + 18 * struct.unpack_from("<I", obj, 12)[0]
    out = {}
    for n in range(nsect):
        fields = struct.unpack_from("<8sIIIIIIHHI", obj, 20 + optsz + 40 * n)
        pointer, count, rows = fields[6], fields[8], None
        for r in range(count):
            where, line = struct.unpack_from("<IH", obj, pointer + 6 * r)
            if line:
                rows.append((where, line))
                continue
            raw = obj[symptr + 18 * where : symptr + 18 * where + 8]
            if raw[:4] == b"\0\0\0\0":
                start = strtab + struct.unpack_from("<I", raw, 4)[0]
                name = obj[start : obj.index(b"\0", start)].decode("latin1")
            else:
                name = raw.rstrip(b"\0").decode("latin1")
            rows = out.setdefault(name, [])
    return out


def original(address):
    """Instructions up to the next known function (the sizes in the list can be too short)."""
    rows = (ROOT / "docs/funktionen.csv").read_text(encoding="utf-8").splitlines()[1:]
    later = [a for a in (int(r.split(",")[0], 16) for r in rows) if a > address]
    base, text = pe_text(build.ORIG)
    return instructions(text[address - base : min(later) - base])


class Scorer:
    def __init__(self, target):
        self.target = target
        self.shapes = [shape(i) for i in target]

    def __call__(self, ours, blame=None):
        """Penalty points, 0 = identical. blame collects index of our instruction -> points."""
        if ours == self.target:
            return 0
        blame = {} if blame is None else blame
        matcher = difflib.SequenceMatcher(None, self.shapes, [shape(i) for i in ours], autojunk=False)
        score = 1
        for tag, a0, a1, b0, b1 in matcher.get_opcodes():
            if tag != "equal":
                score += 50 * (a1 - a0 + b1 - b0)
                for b in range(b0, b1) or (max(b0 - 1, 0), b0):  # missing code: blame its neighbours
                    blame[b] = blame.get(b, 0) + 50
                continue
            for b, (theirs, mine) in enumerate(zip(self.target[a0:a1], ours[b0:b1]), b0):
                if theirs != mine:
                    regs = sum(x != y for x, y in zip(REGS.findall(theirs), REGS.findall(mine)))
                    points = 8 * regs if regs else 2
                    score += points
                    blame[b] = blame.get(b, 0) + points
        return score


# --- source rewriting ---------------------------------------------------------------------------


WALKED = {}  # node id -> its nodes; walking a tree costs more than anything else here


def walk(node):
    found = WALKED.get(node)
    if found is None:
        found, stack = [], [node]
        while stack:
            n = stack.pop()
            found.append(n)
            stack.extend(reversed(n.named_children))
        if node.type == "function_definition":
            WALKED[node] = found
    return found


@functools.lru_cache(40)
def parsed(text):
    """Parents are rewritten many times over, so their trees are kept."""
    return Source(text, WORKER["types"])


def declared_types(text):
    """Member, variable and function types by name."""
    types = {}
    for m in re.finditer(r"^\s*(?:static |virtual |inline |extern )*((?:const )?(?:unsigned )?\w+(?: ?\*+)?)\s+(\w+)\s*(\[|;|\()", text, re.M):
        if m[1] not in ("return", "else", "delete", "new"):
            types.setdefault(m[2], m[1] + ("*" if m[3] == "[" else ""))
    return types


def known_types():
    """The same for all of the project's headers."""
    types = {}
    for path in (ROOT / "src").rglob("*.h"):
        types = declared_types(path.read_text(encoding="utf-8")) | types
    return types


class Source:
    """One variant: optional inline helpers followed by the function."""

    def __init__(self, text, types):
        self.text = text
        self.raw = text.encode()
        self.root = PARSER.parse(self.raw).root_node
        self.types = types
        self.functions = [n for n in self.root.named_children if n.type == "function_definition"]

    def str(self, node):
        return self.raw[node.start_byte : node.end_byte].decode()

    def edit(self, *edits):
        self.touched = [(start, end) for start, end, _ in edits]
        raw = self.raw
        for start, end, new in sorted(edits, key=lambda e: (e[0], e[1]), reverse=True):
            raw = raw[:start] + new.encode() + raw[end:]
        return raw.decode()

    def replace(self, node, new):
        return (node.start_byte, node.end_byte, new)

    def variables(self, function):
        """name -> type for parameters and locals."""
        out = {}
        for n in walk(function):
            if n.type in ("parameter_declaration", "declaration"):
                base, decl = n.child_by_field_name("type"), n.child_by_field_name("declarator")
                if not base or not decl:
                    continue
                stars = ""
                while decl.type != "identifier":
                    if decl.type in ("pointer_declarator", "array_declarator"):
                        stars += "*"
                    elif decl.type == "reference_declarator":
                        decl = decl.named_children[0]
                        continue
                    inner = decl.child_by_field_name("declarator")
                    if inner is None:
                        break
                    decl = inner
                if decl.type == "identifier":
                    const = "const " if any(c.type == "type_qualifier" for c in n.named_children) else ""
                    out[self.str(decl)] = const + self.str(base) + stars
        return out

    def type_of(self, node, variables, source=None):
        """source: where the node comes from if it is not part of this text"""
        where = source or self
        kind, text = node.type, where.str(node)
        if kind == "identifier":
            return variables.get(text) or self.types.get(text)
        if kind == "field_expression":
            return self.types.get(where.str(node.child_by_field_name("field")))
        if kind == "parenthesized_expression":
            return self.type_of(node.named_children[0], variables, source)
        if kind == "number_literal":
            return "float" if "." in text else "int"
        if kind == "call_expression":
            return self.types.get(where.str(node.child_by_field_name("function")).split("::")[-1].split(".")[-1])
        if kind == "cast_expression":
            return where.str(node.child_by_field_name("type"))
        if kind == "subscript_expression":
            inner = self.type_of(node.child_by_field_name("argument"), variables, source)
            return inner[:-1].strip() if inner and inner.endswith("*") else None
        if kind == "pointer_expression":
            inner = self.type_of(node.child_by_field_name("argument"), variables, source)
            if not inner:
                return None
            return inner + "*" if text[0] == "&" else inner[:-1].strip() if inner.endswith("*") else None
        if kind == "binary_expression":
            if where.str(node.child_by_field_name("operator")) in ("==", "!=", "<", ">", "<=", ">=", "&&", "||"):
                return "int"
            return self.type_of(node.child_by_field_name("left"), variables, source)
        return None


def statements(block):
    return [c for c in block.named_children if c.type != "comment"]


def blocks(s, function):
    return [n for n in walk(function) if n.type == "compound_statement"]


def fresh(s, prefix):
    used = [int(x) for x in re.findall(rf"\b{prefix}_(\d+)\b", s.text)]
    return f"{prefix}_{max((x for x in used if x < 900), default=0) + 1}"  # 900 and up: pull_helpers


def is_value(node):
    """An expression that is read, not written or declared."""
    p = node.parent
    if p is None or p.type in ("update_expression", "pointer_expression", "init_declarator", "declaration", "parameter_declaration", "function_declarator", "field_expression", "pointer_declarator", "array_declarator", "reference_declarator"):
        if p is not None and p.type == "init_declarator":
            return p.child_by_field_name("value") == node
        if p is not None and p.type == "field_expression":
            return p.child_by_field_name("argument") == node
        if p is not None and p.type == "pointer_expression":
            return p.children[0].type == "*"
        return False
    if p.type == "assignment_expression":
        return p.child_by_field_name("right") == node
    if p.type == "call_expression":
        return p.child_by_field_name("function") != node
    return p.type not in ("expression_statement", "delete_expression", "qualified_identifier", "template_function")


VALUES = ("identifier", "field_expression", "binary_expression", "call_expression", "subscript_expression", "number_literal", "pointer_expression", "cast_expression")


def m_move(s, f, rng):
    block = rng.choice([b for b in blocks(s, f) if len(statements(b)) > 1])
    items = statements(block)
    i = rng.randrange(len(items))
    j = max(0, min(len(items) - 1, i + rng.choice([-3, -2, -1, -1, 1, 1, 2, 3])))
    if i == j:
        return None
    moved, anchor = items[i], items[j]
    at = anchor.start_byte if j < i else anchor.end_byte
    text = s.str(moved) + "\n" if j < i else "\n" + s.str(moved)
    return s.edit((moved.start_byte, moved.end_byte, ""), (at, at, text))


def simple_inits(s, f):
    out = []
    for n in walk(f):
        if n.type == "declaration" and n.parent.type == "compound_statement":
            d = n.child_by_field_name("declarator")
            if d is not None and d.type == "init_declarator" and d.child_by_field_name("value") is not None:
                name = d.child_by_field_name("declarator")
                while name.type == "pointer_declarator":
                    name = name.child_by_field_name("declarator")
                if name.type == "identifier":
                    out.append((n, d, s.str(name)))
    return out


def m_split(s, f, rng):
    n, d, name = rng.choice(simple_inits(s, f))
    head = s.raw[n.start_byte : d.child_by_field_name("declarator").end_byte].decode()
    if head.startswith("const ") and "*" not in head:
        head = head[6:]
    value = s.str(d.child_by_field_name("value"))
    block = rng.choice([n.parent, f.child_by_field_name("body")])
    before = [x for x in statements(block) if x.start_byte <= n.start_byte]
    at = rng.choice(before).start_byte
    if at == n.start_byte:
        return s.edit(s.replace(n, f"{head};\n{name} = {value};"))
    return s.edit((at, at, f"{head};\n"), s.replace(n, f"{name} = {value};"))


def m_merge(s, f, rng):
    """T x; ... x = e;  ->  T x = e;"""
    options = []
    for n in walk(f):
        if n.type == "declaration" and n.parent.type == "compound_statement":
            d = n.child_by_field_name("declarator")
            name = d
            while name is not None and name.type == "pointer_declarator":
                name = name.child_by_field_name("declarator")
            if name is None or name.type != "identifier":
                continue
            for m in walk(f):
                if m.type == "expression_statement" and m.named_children and m.named_children[0].type == "assignment_expression":
                    a = m.named_children[0]
                    if s.str(a.child_by_field_name("left")) == s.str(name) and s.str(a).split("=")[0].strip() == s.str(name):
                        options.append((n, m, a))
                        break
    n, m, a = rng.choice(options)
    return s.edit((n.start_byte, n.end_byte, ""), s.replace(m, f"{s.str(n)[:-1]} = {s.str(a.child_by_field_name('right'))};"))


def m_inline_temp(s, f, rng):
    n, d, name = rng.choice(simple_inits(s, f))
    value = s.str(d.child_by_field_name("value"))
    uses = [u for u in walk(f) if u.type == "identifier" and s.str(u) == name and u.start_byte > n.end_byte and is_value(u)]
    total = [u for u in walk(f) if u.type == "identifier" and s.str(u) == name and u.start_byte > n.end_byte]
    if not uses:
        return None
    new = value if re.fullmatch(r"[\w.>\-]+", value) and "->" in value or value.isidentifier() or value.isdigit() else f"({value})"
    if len(uses) == len(total) and rng.random() < 0.7:
        return s.edit((n.start_byte, n.end_byte, ""), *[s.replace(u, new) for u in uses])
    return s.edit(s.replace(rng.choice(uses), new))


def enclosing(node, rng):
    """Statement in a block to put a declaration in front of, sometimes further out."""
    while True:
        while node.parent and node.parent.type != "compound_statement":
            node = node.parent
        if node.parent is None:
            return None
        outer = node.parent.parent
        if outer is None or outer.type == "function_definition" or rng.random() < 0.7:
            return node
        node = node.parent


def m_make_temp(s, f, rng):
    body = f.child_by_field_name("body")
    nodes = [n for n in walk(body) if n.type in VALUES and is_value(n)]
    node = rng.choice(nodes)
    kind = s.type_of(node, s.variables(f))
    if not kind or rng.random() < 0.1:
        kind = rng.choice(INT_TYPES[:3])
    if kind == "void":
        return None
    at = enclosing(node, rng)
    if at is None:
        return None
    if rng.random() < 0.3:  # further up in the same block
        at = rng.choice([x for x in statements(at.parent) if x.start_byte <= at.start_byte])
    name, text = fresh(s, "t"), s.str(node)
    uses = [node]
    if rng.random() < 0.5:
        uses = [n for n in nodes if s.str(n) == text and n.start_byte >= at.start_byte and (rng.random() < 0.8 or n == node)]
        uses = [n for n in uses if not any(o != n and o.start_byte <= n.start_byte and n.end_byte <= o.end_byte for o in uses)]
    at = at.start_byte
    return s.edit((at, at, f"{kind} {name} = {text};\n"), *[s.replace(u, name) for u in uses])


FLIP = {"<": ">", ">": "<", "<=": ">=", ">=": "<=", "==": "==", "!=": "!=", "+": "+", "*": "*", "&": "&", "|": "|", "^": "^"}


def m_commute(s, f, rng):
    n = rng.choice([n for n in walk(f) if n.type == "binary_expression" and s.str(n.child_by_field_name("operator")) in FLIP])
    left, op, right = (s.str(n.child_by_field_name(x)) for x in ("left", "operator", "right"))
    return s.edit(s.replace(n, f"{right} {FLIP[op]} {left}"))


def m_associate(s, f, rng):
    """(a + b) + c  ->  a + (b + c)"""
    options = []
    for n in walk(f):
        if n.type == "binary_expression":
            left = n.child_by_field_name("left")
            op = s.str(n.child_by_field_name("operator"))
            if op in "+*" and left.type == "binary_expression" and s.str(left.child_by_field_name("operator")) == op:
                options.append((n, left, op))
    n, left, op = rng.choice(options)
    a, b, c = s.str(left.child_by_field_name("left")), s.str(left.child_by_field_name("right")), s.str(n.child_by_field_name("right"))
    return s.edit(s.replace(n, rng.choice([f"{a} {op} ({b} {op} {c})", f"{a} {op} {c} {op} {b}", f"({a} {op} {c}) {op} {b}"])))


def m_index(s, f, rng):
    n = rng.choice([n for n in walk(f) if n.type == "subscript_expression"])
    base = s.str(n.child_by_field_name("argument"))
    index = re.sub(r"^\[|\]$", "", s.raw[n.child_by_field_name("argument").end_byte : n.end_byte].decode())
    return s.edit(s.replace(n, rng.choice([f"*({base} + {index})", f"*({index} + {base})", f"*(&{base}[{index}])"])))


def conditions(s, f):
    out = []
    for n in walk(f):
        if n.type in ("if_statement", "while_statement", "for_statement", "do_statement", "conditional_expression"):
            c = n.child_by_field_name("condition")
            if c is not None and c.type == "condition_clause":
                c = c.child_by_field_name("value")
            elif c is not None and c.type == "parenthesized_expression":
                c = c.named_children[0]
            if c is not None:
                out.append(c)
    for c in out:
        if c.type == "binary_expression" and s.str(c.child_by_field_name("operator")) in ("&&", "||"):
            out += [c.child_by_field_name("left"), c.child_by_field_name("right")]
    return out


def m_truth(s, f, rng):
    c = rng.choice(conditions(s, f))
    text = s.str(c)
    if c.type == "unary_expression" and text[0] == "!":
        return s.edit(s.replace(c, f"{text[1:]} == 0"))
    if c.type == "binary_expression":
        left, op, right = (s.str(c.child_by_field_name(x)) for x in ("left", "operator", "right"))
        options = {("==", "0"): f"!({left})", ("!=", "0"): left, (">", "0"): f"{left} >= 1", (">=", "1"): f"{left} > 0"}
        new = options.get((op, right)) or {"<": f"{left} <= {right} - 1", "<=": f"!({left} > {right})", ">": f"!({left} <= {right})"}.get(op)
        return s.edit(s.replace(c, new)) if new else None
    return s.edit(s.replace(c, f"{text} != 0"))


def negate(s, c):
    text = s.str(c)
    if c.type == "unary_expression" and text[0] == "!":
        return text[1:]
    if c.type == "binary_expression":
        op = s.str(c.child_by_field_name("operator"))
        swap = {"==": "!=", "!=": "==", "<": ">=", ">=": "<", ">": "<=", "<=": ">"}
        if op in swap:
            return f"{s.str(c.child_by_field_name('left'))} {swap[op]} {s.str(c.child_by_field_name('right'))}"
    return f"!({text})"


def m_if(s, f, rng):
    n = rng.choice([n for n in walk(f) if n.type == "if_statement"])
    c = n.child_by_field_name("condition")
    c = c.child_by_field_name("value") if c.type == "condition_clause" else c.named_children[0]
    then, other = n.child_by_field_name("consequence"), n.child_by_field_name("alternative")
    if other is not None:
        body = other.named_children[0] if other.type == "else_clause" else other
        return s.edit(s.replace(n, f"if ({negate(s, c)}) {s.str(body)} else {s.str(then)}"))
    if c.type == "binary_expression":
        op = s.str(c.child_by_field_name("operator"))
        left, right = s.str(c.child_by_field_name("left")), s.str(c.child_by_field_name("right"))
        if op == "&&":
            return s.edit(s.replace(n, f"if ({left}) {{ if ({right}) {s.str(then)} }}"))
    items = statements(then) if then.type == "compound_statement" else []
    if len(items) == 1 and items[0].type == "if_statement" and items[0].child_by_field_name("alternative") is None:
        i = items[0].child_by_field_name("condition")
        return s.edit(s.replace(n, f"if (({s.str(c)}) && {s.str(i)}) {s.str(items[0].child_by_field_name('consequence'))}"))
    return s.edit(s.replace(n, f"if ({negate(s, c)}) {{ }} else {s.str(then)}"))


def m_loop(s, f, rng):
    n = rng.choice([n for n in walk(f) if n.type in ("for_statement", "while_statement", "do_statement")])
    body = n.child_by_field_name("body")
    inner = s.str(body)[1:-1] if body.type == "compound_statement" else s.str(body)
    if n.type == "for_statement":
        init, cond, step = (n.child_by_field_name(x) for x in ("initializer", "condition", "update"))
        init = s.str(init).rstrip(";") + ";" if init is not None else ""
        cond, step = s.str(cond) if cond is not None else "1", s.str(step) + ";" if step is not None else ""
        return s.edit(s.replace(n, rng.choice([
            f"{init}\nwhile ({cond}) {{ {inner} {step} }}",
            f"{init}\nif ({cond}) {{ do {{ {inner} {step} }} while ({cond}); }}",
            f"{init}\nfor (; {cond};) {{ {inner} {step} }}",
        ])))
    if n.type == "while_statement":
        c = n.child_by_field_name("condition")
        return s.edit(s.replace(n, f"if {s.str(c)} {{ do {{ {inner} }} while {s.str(c)}; }}"))
    c = n.child_by_field_name("condition")
    return s.edit(s.replace(n, f"while {s.str(c)} {{ {inner} }}"))


def m_update(s, f, rng):
    n = rng.choice([n for n in walk(f) if n.type in ("update_expression", "assignment_expression")])
    text = s.str(n)
    if n.type == "update_expression":
        name, op = s.str(n.child_by_field_name("argument")), "+" if "++" in text else "-"
        return s.edit(s.replace(n, rng.choice([f"{op}{op}{name}", f"{name}{op}{op}", f"{name} {op}= 1", f"{name} = {name} {op} 1"])))
    left, right = n.child_by_field_name("left"), n.child_by_field_name("right")
    op = s.str(n.child_by_field_name("operator"))
    if op != "=":
        return s.edit(s.replace(n, f"{s.str(left)} = {s.str(left)} {op[:-1]} ({s.str(right)})"))
    if right.type == "binary_expression" and s.str(right.child_by_field_name("left")) == s.str(left):
        return s.edit(s.replace(n, f"{s.str(left)} {s.str(right.child_by_field_name('operator'))}= {s.str(right.child_by_field_name('right'))}"))
    return None


def m_type(s, f, rng):
    n = rng.choice([n for n in walk(f) if n.type in ("declaration", "parameter_declaration") and n.child_by_field_name("type") is not None])
    t = n.child_by_field_name("type")
    if s.str(t) not in INT_TYPES:
        return None
    return s.edit(s.replace(t, rng.choice([x for x in INT_TYPES if x != s.str(t)])))


def m_chain(s, f, rng):
    """a = 0; b = 0;  ->  a = b = 0;  and back"""
    options = []
    for b in blocks(s, f):
        items = statements(b)
        for x, y in zip(items, items[1:]):
            if all(i.type == "expression_statement" and i.named_children and i.named_children[0].type == "assignment_expression" for i in (x, y)):
                a, c = x.named_children[0], y.named_children[0]
                if s.str(a.child_by_field_name("right")) == s.str(c.child_by_field_name("right")):
                    options.append((x, y, a, c))
    x, y, a, c = rng.choice(options)
    first, second = (a, c) if rng.random() < 0.5 else (c, a)
    return s.edit((x.start_byte, y.end_byte, f"{s.str(first.child_by_field_name('left'))} = {s.str(second)};"))


def m_reuse(s, f, rng):
    """Keep a value in an existing variable of the same type instead of a new one."""
    n, d, name = rng.choice(simple_inits(s, f))
    variables = s.variables(f)
    others = [v for v, t in variables.items() if v != name and t.replace("const ", "") == variables.get(name, "").replace("const ", "")]
    other = rng.choice(others)
    later = [u for u in walk(f) if u.type == "identifier" and s.str(u) == name and u.start_byte > n.end_byte]
    return s.edit(s.replace(n, f"{other} = {s.str(d.child_by_field_name('value'))};"), *[s.replace(u, other) for u in later])


def m_scope(s, f, rng):
    """Put a run of statements into its own braces (changes stack slots and lifetimes), or remove braces."""
    nested = [b for b in blocks(s, f) if b.parent.type == "compound_statement"]
    if nested and rng.random() < 0.5:
        b = rng.choice(nested)
        return s.edit(s.replace(b, s.str(b)[1:-1]))
    items = statements(rng.choice(blocks(s, f)))
    i = rng.randrange(len(items))
    j = rng.randrange(i, len(items))
    return s.edit((items[i].start_byte, items[i].start_byte, "{\n"), (items[j].end_byte, items[j].end_byte, "\n}"))


def m_return(s, f, rng):
    n = rng.choice([n for n in walk(f) if n.type == "return_statement" and n.named_children])
    name = fresh(s, "t")
    return s.edit(s.replace(n, f"{{ {s.str(f.child_by_field_name('type'))} {name} = {s.str(n.named_children[0])}; return {name}; }}"))


def qualifier(s, f):
    m = re.search(r"(\w+)::~?\w+\s*\($", s.raw[f.start_byte : f.child_by_field_name("declarator").end_byte].decode().split("(")[0] + "(")
    return m[1] + "::" if m else ""


def m_helper(s, f, rng):
    """Move a run of statements into an inline function, as if the original had called one there."""
    items = statements(rng.choice(blocks(s, f)))
    i = rng.randrange(len(items))
    j = rng.randrange(i, min(len(items), i + 5))
    picked, rest = items[i : j + 1], [n for n in walk(f) if n.start_byte >= items[j].end_byte]
    variables, inside, used, written, returns = s.variables(f), set(), [], set(), False
    for item in picked:
        for n in walk(item):
            if n.type in ("break_statement", "continue_statement"):
                return None
            returns |= n.type == "return_statement"
            if n.type == "identifier" and s.str(n) in variables:
                name, p = s.str(n), n.parent
                if p.type in ("init_declarator", "declaration", "pointer_declarator") and not is_value(n):
                    inside.add(name)
                elif name not in used:
                    used.append(name)
                if (p.type == "assignment_expression" and p.child_by_field_name("left") == n) or p.type == "update_expression" or (p.type == "pointer_expression" and p.children[0].type == "&"):
                    written.add(name)
    if returns and (items[j] != statements(f.child_by_field_name("body"))[-1]):
        return None
    after = {s.str(n) for n in rest if n.type == "identifier"}
    escaping = inside & after
    if len(escaping) > 1 or (escaping and returns):
        return None
    outer = [v for v in used if v not in inside]
    rng.random() < 0.5 and rng.shuffle(outer)
    name, where = fresh(s, "helper"), qualifier(s, f)
    params, args = [], []
    for v in outer:
        kind = variables[v]
        if v in written and v in after and rng.random() < 0.9:
            params.append(f"{kind}& {v}")
        else:
            params.append(f"{kind} {v}")
        args.append(v)
    body = "\n".join(s.str(p) for p in picked)
    call = f"{name}({', '.join(args)});"
    kind = "void"
    if returns:
        kind, call = s.str(f.child_by_field_name("type")), "return " + call
    elif escaping:
        out = escaping.pop()
        kind, call, body = variables[out], f"{variables[out]} {out} = {call}", f"{body}\nreturn {out};"
    definition = f"inline {kind} {where}{name}({', '.join(params)})\n{{\n{body}\n}}\n\n"
    return s.edit((f.start_byte, f.start_byte, definition), (picked[0].start_byte, picked[-1].end_byte, call))


def m_getter(s, f, rng):
    """Read a member through an inline accessor."""
    nodes = [n for n in walk(f.child_by_field_name("body")) if n.type == "field_expression" and is_value(n)]
    node = rng.choice(nodes)
    variables = s.variables(f)
    owner, kind = node.child_by_field_name("argument"), s.type_of(node, variables)
    base = s.type_of(owner, variables)
    if not kind or not base or not base.endswith("*"):
        return None
    name = fresh(s, "helper")
    member = s.str(node.child_by_field_name("field"))
    definition = f"inline {kind} {qualifier(s, f)}{name}({base} p_this)\n{{\nreturn p_this->{member};\n}}\n\n"
    same = [n for n in nodes if s.str(n) == s.str(node)] if rng.random() < 0.5 else [node]
    return s.edit((f.start_byte, f.start_byte, definition), *[s.replace(n, f"{name}({s.str(owner)})") for n in same])


def m_dead(s, f, rng):
    """A use without code, as checks leave behind that are compiled out in release builds."""
    body = f.child_by_field_name("body")
    nodes = [n for n in walk(body) if n.type in ("identifier", "field_expression", "binary_expression") and is_value(n)]
    at = rng.choice([x for b in blocks(s, f) for x in statements(b)])
    at = at.start_byte if rng.random() < 0.4 else at.end_byte
    return s.edit((at, at, f"\nif ({s.str(rng.choice(nodes))}) {{ }}\n"))


def m_drop(s, f, rng):
    """Remove an empty if, or a local nobody reads."""
    options = [n for n in walk(f) if n.type == "if_statement" and not n.child_by_field_name("consequence").named_children and n.child_by_field_name("alternative") is None]
    words = re.findall(r"\w+", s.str(f))
    options += [n for n, _, name in simple_inits(s, f) if words.count(name) == 1]
    return s.edit(s.replace(rng.choice(options), ""))


def m_plain(s, f, rng):
    """Drop braces, parentheses, else branches and comparisons that say nothing."""
    options = []
    for n in walk(f):
        if n.type == "parenthesized_expression" and n.parent.type not in ("if_statement", "while_statement", "do_statement", "switch_statement"):
            options.append((n, s.str(n)[1:-1]))
        if n.type == "compound_statement" and n.parent.type == "compound_statement":
            options.append((n, s.str(n)[1:-1]))
        if n.type == "else_clause" and not n.named_children[0].named_children:
            options.append((n, ""))
        if n.type == "binary_expression" and s.str(n).endswith("!= 0"):
            options.append((n, s.str(n.child_by_field_name("left"))))
        if n.type == "expression_statement" and re.fullmatch(r"(\w+) = \1;", s.str(n)):
            options.append((n, ""))
        if n.type == "binary_expression" and s.str(n.child_by_field_name("operator")) in ("&&", "||"):
            options += [(n, s.str(n.child_by_field_name("left"))), (n, s.str(n.child_by_field_name("right")))]
    n, new = rng.choice(options)
    return s.edit(s.replace(n, new))


def m_inline_helper(s, f, rng):
    """Undo m_getter."""
    helpers = {m[1]: m[2] for m in re.finditer(r"inline [^\n]*\b(helper_\d+)\([^\n]*\bp_this\)\s*\{\s*return p_this->(\w+);", s.text)}
    n = rng.choice([n for n in walk(f) if n.type == "call_expression" and s.str(n.child_by_field_name("function")) in helpers])
    owner = s.str(n.child_by_field_name("arguments"))[1:-1]
    return s.edit(s.replace(n, f"{owner}->{helpers[s.str(n.child_by_field_name('function'))]}"))


def m_drop_helper(s, f, rng):
    h = rng.choice(s.functions[:-1])
    name = re.search(r"helper_\d+", s.str(h))[0]
    return s.edit(s.replace(h, "")) if len(re.findall(rf"\b{name}\b", s.text)) == 1 else None


MUTATIONS = [
    (m_move, 10), (m_split, 5), (m_merge, 3), (m_inline_temp, 7), (m_make_temp, 12), (m_commute, 6),
    (m_associate, 2), (m_index, 2), (m_truth, 3), (m_if, 3), (m_loop, 4), (m_update, 3), (m_type, 4),
    (m_chain, 2), (m_reuse, 3), (m_scope, 2), (m_return, 1), (m_helper, 4), (m_getter, 2),
    (m_dead, 4), (m_drop, 2), (m_plain, 4), (m_inline_helper, 1), (m_drop_helper, 1),
]  # fmt: skip
# the tricks share about a third of all attempts
TRICKS = [(rule, 0.5) for rule in tricks.load()]
# after a match: only what makes the text plainer
TIDY = [(m_plain, 8), (m_drop, 6), (m_inline_temp, 10), (m_merge, 6), (m_drop_helper, 3), (m_inline_helper, 3), (m_move, 5), (m_type, 3), (m_truth, 3), (m_commute, 2), (m_update, 1), (m_if, 2)]


def effort(text, base):
    """How far a text is from something a person would write: size, invented names, distance to the base."""
    words, plain = re.findall(r"\w+|[^\w\s]", text), re.findall(r"\w+|[^\w\s]", base)
    odd = len(set(re.findall(r"\b(?:t|helper)_\d+\b", text)))
    common = sum(m.size for m in difflib.SequenceMatcher(None, plain, words, autojunk=False).get_matching_blocks())
    return len(words) + 12 * odd + len(words) + len(plain) - 2 * common


def declared_name(node):
    while node is not None and node.type != "identifier":
        node = node.child_by_field_name("declarator") or (node.named_children[0] if node.type == "reference_declarator" else None)
    return node


def well_scoped(root):
    """No local used outside its scope and none declared twice. VC6 reports an unknown name only once
    per file, so a batch would lose one bad variant per compiler run."""

    def visit(node, scopes, local):
        kind = node.type
        if kind == "identifier":
            name = node.text
            return name not in local or any(name in scope for scope in scopes)
        if kind in ("declaration", "parameter_declaration"):
            for child in node.named_children:
                value = child.child_by_field_name("value") if child.type == "init_declarator" else None
                if value is not None and not visit(value, scopes, local):
                    return False
                name = declared_name(child) if child.type.endswith("declarator") or child.type == "identifier" else None
                if name is not None and child.type != "type_identifier":
                    if name.text in scopes[-1]:
                        return False
                    scopes[-1].add(name.text)
            return True
        if kind == "field_expression":
            return visit(node.child_by_field_name("argument"), scopes, local)
        if kind == "compound_statement":
            scopes = [*scopes, set()]
        return all(visit(child, scopes, local) for child in node.named_children)

    for f in root.named_children:
        if f.type != "function_definition":
            continue
        local = set()
        for n in walk(f):
            if n.type in ("declaration", "parameter_declaration"):
                local |= {d.text for c in n.named_children if c.type.endswith("declarator") or c.type == "identifier" if (d := declared_name(c)) is not None}
        parameters = [n for n in walk(f.child_by_field_name("declarator")) if n.type == "parameter_declaration"]
        names = {d.text for n in parameters if (d := declared_name(n.child_by_field_name("declarator"))) is not None}
        body = f.child_by_field_name("body")
        scopes = [names]
        if not all(visit(child, scopes, local) for child in body.named_children):
            return False
    return True


def touches(s, line):
    """Does the last edit change or border on a line with this text?"""
    for start, end in s.touched:
        first = s.raw.rfind(b"\n", 0, start) + 1
        last = s.raw.find(b"\n", end)
        if line in s.raw[first : last if last >= 0 else len(s.raw)].decode():
            return True
    return False


def mutate(text, types, rng, count, rewrites=MUTATIONS, hot=()):
    """hot: [(line, points)], the lines that produce wrong code. Three of four rewrites go there."""
    for _ in range(count):
        line = rng.choices(*zip(*hot))[0] if hot and rng.random() < 0.75 else None
        s = parsed(text) if WORKER else Source(text, types)
        if not s.functions:
            return None
        if len(WALKED) > 400:
            WALKED.clear()
        for attempt in range(60 if line else 20):
            f = s.functions[-1] if rng.random() < 0.85 else rng.choice(s.functions)
            rewrite = rng.choices(*zip(*rewrites))[0]
            try:
                new = rewrite(s, f, rng)
            except (IndexError, ValueError, AttributeError, StopIteration, TypeError):  # nothing to rewrite here
                continue
            if not new or new == text or (line and attempt < 50 and not touches(s, line)):
                continue
            root = PARSER.parse(new.encode()).root_node
            if not root.has_error and well_scoped(root):
                text = re.sub(r"\n\s*\n+(?!inline|\w+ \w+::)", "\n", new)
                break
    return text


def cross(base, mother, father, rng):
    """Child of two variants: each change against the base comes from one of them."""
    numbers = [int(x) for x in re.findall(r"\b(?:t|helper)_(\d+)\b", mother) if int(x) < 900]
    shift = max(numbers, default=0)
    father = re.sub(r"\b(t|helper)_(\d+)\b", lambda m: m[0] if int(m[2]) >= 900 else f"{m[1]}_{int(m[2]) + shift}", father)
    lines = [line.strip() for line in base.splitlines() if line.strip()]
    changes = []
    for text in (mother, father):
        own = [line.strip() for line in text.splitlines() if line.strip()]
        ops = difflib.SequenceMatcher(None, lines, own, autojunk=False).get_opcodes()
        changes.append([(i0, i1, own[j0:j1]) for tag, i0, i1, j0, j1 in ops if tag != "equal"])
    keep = rng.choice([0.5, 0.7, 0.9])
    picked = [c for c in changes[0] if rng.random() < keep]
    for c in changes[1]:
        if rng.random() < 0.6 and not any(c[0] < o[1] and o[0] < c[1] or c[0] == o[0] for o in picked):
            picked.append(c)
    for i0, i1, new in sorted(picked, key=lambda c: c[0], reverse=True):
        lines[i0:i1] = new
    return "\n".join(lines) + "\n"


# --- compiling many variants at once ------------------------------------------------------------


class Batch:
    """Compiles variants side by side. Methods become methods of one derived class per variant."""

    def __init__(self, prefix, function, folder):
        self.prefix, self.folder = prefix, folder
        head = function[: function.index("{")]
        m = re.search(r"(?:(\w+)::)?(~?\w+)\s*\(", head)
        self.owner, self.name = m[1], m[2]
        if self.owner and self.name.lstrip("~") == self.owner:
            raise SystemExit("constructors and destructors are not supported")
        folder.mkdir(parents=True, exist_ok=True)
        self.env = dict(os.environ, INCLUDE=str(build.TC / "INCLUDE"), LIB=str(build.TC / "LIB"))
        self.env["PATH"] = f"{build.TC / 'BIN'};{self.env['PATH']}"
        (folder / "prefix.h").write_text(prefix + "\n#define COMMA_(a, b) (a, b)\n", encoding="utf-8")
        (folder / "prefix.cpp").write_text('#include "prefix.h"\n', encoding="utf-8")
        self.flags = [f for f in build.CFLAGS if f not in ("/Zi", "/W3")] + ["/W0", "/Zd"]
        # the text before the function is compiled once, every batch starts from that state
        (folder / "prefix.pch").unlink(missing_ok=True)
        done = self.run("/Ycprefix.h", "/Foprefix.obj", "prefix.cpp")
        if done.returncode:
            raise SystemExit(done.stdout.decode("cp850", "replace")[:800])
        self.prefix = '#include "prefix.h"\n'

    def run(self, *args):
        return subprocess.run(
            [str(build.TC / "BIN/CL.EXE"), *self.flags, "/Fpprefix.pch", "/I.", f"/I{ROOT / 'src'}", *args],
            cwd=self.folder, env=self.env, capture_output=True, timeout=120,
        )  # fmt: skip

    def unit(self, n, text):
        text = re.sub(r"\bhelper_(\d+)\b", rf"helper_\1_v{n}", text)
        if not self.owner:
            return re.sub(rf"\b{self.name}\b(?=\s*\()", f"{self.name}_v{n}", text)
        text = text.replace(f"{self.owner}::", f"V{n}::")
        heads = re.findall(rf"^((?:inline )?[^\n;{{}}=]*?)V{n}::([^{{;]*?\)(?: const)?)\s*\{{", text, re.M)
        members = "".join(f" {kind.replace('inline ', '')}{rest};" for kind, rest in heads)
        return f"struct V{n} : {self.owner} {{{members} }};\n{text}"

    def compile(self, texts):
        """index -> code bytes for every variant that compiles."""
        out = self.compile_once(texts)
        if out is None and len(texts) > 1:  # too many bad ones: the halves separately
            half, lines = len(texts) // 2, {}
            out = {}
            for start, part in ((0, texts[:half]), (half, texts[half:])):
                out |= {n + start: code for n, code in self.compile(part).items()}
                lines |= {n + start: table for n, table in self.lines.items()}
            self.lines = lines
        return out or {}

    def compile_once(self, texts):
        self.lines = {}
        alive = {n: self.unit(n, t) for n, t in enumerate(texts)}
        obj = self.folder / "batch.obj"
        for _ in range(12):
            lines, spans = self.prefix.count("\n") + 1, []
            parts = [self.prefix]
            for n, unit in alive.items():
                spans.append((lines, n))
                parts.append(unit + "\n")
                lines += unit.count("\n") + 1
            (self.folder / "batch.cpp").write_text("".join(parts), encoding="utf-8")
            obj.unlink(missing_ok=True)
            try:
                done = self.run("/Yuprefix.h", "/Fobatch.obj", "batch.cpp")
            except subprocess.TimeoutExpired:
                return {}
            if not done.returncode:
                break
            bad = set()
            for m in re.finditer(r"batch\.cpp\((\d+)\) : (?:fatal )?error", done.stdout.decode("cp850", "replace")):
                hit = [n for start, n in spans if start <= int(m[1])]
                if not hit:
                    self.last_error = done.stdout.decode("cp850", "replace")[:600]
                    return {}
                bad.add(hit[-1])
            if not bad:
                self.last_error = done.stdout.decode("cp850", "replace")[:600]
                return {}
            for n in bad:
                del alive[n]
            if not alive:
                return {}
        else:
            return None
        if not obj.exists():
            return {}
        out, self.lines = {}, {}
        tables = line_tables(obj.read_bytes())
        wanted = re.compile(rf"\?{re.escape(self.name)}@V(\d+)@@" if self.owner else rf"\?{re.escape(self.name)}_v(\d+)@@")
        for code, masked, symbols in code_sections(obj.read_bytes()):
            for _, symbol in symbols:
                if m := wanted.match(symbol):
                    patched = bytearray(code)
                    for offset in sorted(masked)[::4]:
                        patched[offset : offset + 4] = struct.pack("<I", IMAGE.start)
                    out[int(m[1])] = bytes(patched)
                    self.lines[int(m[1])] = tables.get(symbol, [])
        return out


WORKER = {}


def start_worker(prefix, function, target, folder, types, seed, use_tricks, effects):
    ident = mp.current_process()._identity[0]
    WORKER.update(
        batch=Batch(prefix, function, folder / f"w{ident}"), scorer=Scorer(target), types=types,
        rng=random.Random(seed * 1000 + ident), seen=set(), codes=set(), target="\n".join(target),
    )  # fmt: skip
    WORKER["rewrites"] = MUTATIONS + TRICKS if use_tricks else MUTATIONS
    WORKER["effects"] = Effects(effects, WORKER["rewrites"]) if effects else None


def hot_lines(text, table, offsets, blame):
    """Points per source line. Line numbers count from the opening brace of the function."""
    lines = text.splitlines()
    starts = [n for n, line in enumerate(lines) if line.startswith("{") or (line.endswith("{") and not line.startswith((" ", "\t")))]
    body = max((n for n in starts if n and re.search(r"\)\s*(const)?\s*$", lines[n - 1])), default=0)
    points = {}
    for index, value in blame.items():
        if index < len(offsets):
            number = next((line for where, line in reversed(table) if where <= offsets[index]), None)
            if number is not None and 0 <= body + number < len(lines):
                line = lines[body + number].strip()
                if len(line) > 1:
                    points[line] = points.get(line, 0) + value
    return list(points.items())


def work(job):
    """parents: [(text, hot lines, listing)]. One generation: children by crossing and by rewriting."""
    parents, base, size, genetic = job
    rng, texts = WORKER["rng"], []
    for _ in range(size * 2):
        if len(texts) == size:
            break
        child, hot, listing = rng.choice(parents)
        count = rng.choice([1, 1, 1, 2, 2, 3, 5])
        if genetic and len(parents) > 1 and rng.random() < 0.3:
            child = cross(base, child, rng.choice(parents)[0], rng)
            root = PARSER.parse(child.encode()).root_node
            if root.has_error or not well_scoped(root):
                continue
            count = rng.choice([0, 0, 1, 2])
        child = mutate(child, WORKER["types"], rng, count, WORKER["effects"].weights(listing, WORKER["target"]) if WORKER["effects"] else WORKER["rewrites"], hot=hot if genetic else ())
        if child and hash(child) not in WORKER["seen"] and len(child) < 9000:
            WORKER["seen"].add(hash(child))
            texts.append(child)
    out, seen, batch = [], set(), WORKER["batch"]
    for n, code in batch.compile(texts).items():
        if hash(code) in WORKER["codes"]:
            continue
        WORKER["codes"].add(hash(code))
        offsets, blame = [], {}
        listing = instructions(code, offsets)
        key = hash("\n".join(listing))
        if key not in seen:
            seen.add(key)
            score = WORKER["scorer"](listing, blame)
            out.append((score, len(texts[n]), "\n".join(listing), texts[n], hot_lines(texts[n], batch.lines[n], offsets, blame) if genetic else []))
    return len(texts), out


def tidy_work(job):
    """Variants of matching texts; returns the ones that still match, plainest first."""
    texts, base, size = job
    rng = WORKER["rng"]
    children = {mutate(rng.choice(texts), WORKER["types"], rng, rng.choice([1, 1, 2, 3]), TIDY) for _ in range(size)} - {None}
    children = list(children)
    hits = [children[n] for n, code in WORKER["batch"].compile(children).items() if instructions(code) == WORKER["scorer"].target]
    return sorted(((effort(t, base), t) for t in hits))[:10]


# --- search -------------------------------------------------------------------------------------


def split_source(path, address):
    text = path.read_text(encoding="utf-8")
    marker = re.search(rf"// FUNCTION: RCRACERS {address:#010x}\n", text, re.I)
    if not marker:
        raise SystemExit(f"{address:#010x} is not annotated in {path}")
    after = re.search(r"\n// (FUNCTION|STUB|GLOBAL|SYNTHETIC|LIBRARY):", text[marker.end() :])
    end = marker.end() + after.start() if after else len(text)
    return text[: marker.start()], text[marker.end() : end].strip() + "\n"


def pull_helpers(prefix, function, limit=4):
    """Copy the file's own inline functions that the function calls in front of it, so they can change too."""
    root = PARSER.parse(prefix.encode()).root_node
    raw, names, out = prefix.encode(), {}, function
    for node in reversed(root.named_children):
        text = raw[node.start_byte : node.end_byte].decode()
        m = re.match(r"(?:static )?inline [^(;{]*?(\w+)\s*\(", text)
        if node.type != "function_definition" or not m or "::" in text.split("(")[0] or len(names) == limit:
            continue
        if re.search(rf"(?<![\w.>:]){m[1]}\s*\(", out):
            names[f"helper_{900 + len(names)}"] = m[1]
            new = f"helper_{900 + len(names) - 1}"
            out = re.sub(rf"(?<![\w.>:]){m[1]}(?=\s*\()", new, text + "\n\n" + out)
    return out, names


def name_commas(text):
    """(a = b, a < c) as COMMA_(a = b, a < c): the parser takes the comma operator for an error."""
    at = 0
    while m := re.compile(r"(?<=[(&|!=?:,])(\s*)\((?=[^()]*=)").search(text, at):
        depth, comma, at = 0, False, m.end()
        for where in range(m.end() - 1, len(text)):
            depth += {"(": 1, ")": -1}.get(text[where], 0)
            comma |= text[where] == "," and depth == 1
            if not depth:
                break
        if comma:
            text = text[: m.end() - 1] + "COMMA_" + text[m.end() - 1 :]
    return text


def restore(text, names):
    text = text.replace("COMMA_(", "(")
    for new, old in names.items():
        text = re.sub(rf"\b{new}\b", old, text)
    return text


def top_variants(pool, count=10):
    """The best variants, at most three with the same score so that the list stays mixed."""
    out, per_score = [], {}
    for entry in sorted(pool.values(), key=lambda e: (e[0], e[1])):
        per_score[entry[0]] = per_score.get(entry[0], 0) + 1
        if per_score[entry[0]] <= 3:
            out.append({"score": entry[0], "text": entry[2]})
        if len(out) == count:
            break
    return out


def shrink(base, text, batch, target):
    """Undo every changed line group that the match does not need."""
    changed = True
    while changed:
        changed = False
        a, b = base.splitlines(), text.splitlines()
        tries = []
        for tag, i0, i1, j0, j1 in difflib.SequenceMatcher(None, b, a, autojunk=False).get_opcodes():
            if tag != "equal":
                tries.append("\n".join(b[:i0] + a[j0:j1] + b[i1:]) + "\n")
        for n, code in sorted(batch.compile(tries).items()) if tries else []:
            if instructions(code) == target and len(tries[n]) <= len(text) + 40 and tries[n] != text:
                text, changed = tries[n], True
                break
    return text


def search(path, address, minutes, jobs, seed, size, quiet=False, patience=45, tidy_rounds=25, strategy="mixed", fresh_start=False, draft=None, use_tricks=True, effects=None):
    prefix, function = split_source(path, address)
    function = name_commas(draft or function)
    target, types = original(address), known_types()
    folder = build.BUILD / "permute" / f"{address:08x}"
    plain_function = function
    function, names = pull_helpers(prefix, function)
    batch, scorer = Batch(prefix, plain_function, folder / "main"), Scorer(target)
    first = batch.compile([function])
    if 0 not in first:
        raise SystemExit(f"the starting point does not compile:\n{getattr(batch, 'last_error', '')}")
    start = instructions(first[0])
    best = scorer(start)
    print(f"{address:#010x}: start {best}, {len(target)} instructions", flush=True)
    pool = {"\n".join(start): [best, len(function), function, 0, []]}  # listing -> score, length, text, visits
    top_file = folder / "top.json"
    if top_file.exists() and not fresh_start:  # scores are measured again: declarations around the function may have changed
        texts = [e["text"] for e in json.loads(top_file.read_text(encoding="utf-8"))]
        for n, code in batch.compile(texts).items():
            listing = instructions(code)
            pool.setdefault("\n".join(listing), [scorer(listing), len(texts[n]), texts[n], 0, []])
        kept = min(pool.values(), key=lambda e: e[0])
        print(f"  going on from {len(pool) - 1} kept variants, best {kept[0]}", flush=True)
        best = kept[0]
        if best == 0:
            function, start = kept[2], target
    # Aimed children climb faster, blind ones are cheaper and jump further: half of the batches each.
    mode = {"mixed": lambda n: n % 2 == 0, "aimed": lambda n: True, "blind": lambda n: False}[strategy]
    origin, round_best, progress = {k: list(v) for k, v in pool.items()}, best, time.time()
    everything = dict(origin)
    tried, began, rng, found = 0, time.time(), random.Random(seed), function if best == 0 else None
    restarts = 0
    with mp.Pool(jobs, start_worker, (prefix, plain_function, target, folder, types, seed, use_tricks, effects)) as workers:
        pending, sent = [], 0
        while not found and time.time() - began < minutes * 60:
            while len(pending) < jobs + 2:
                ranked = sorted(pool.items(), key=lambda i: i[1][0] + 4 * i[1][3] ** 0.5 + i[1][1] / 100)
                parents = [ranked[min(int(rng.expovariate(0.12)), len(ranked) - 1)] for _ in range(6)]
                for _, entry in parents:
                    entry[3] += 1
                pending.append(workers.apply_async(work, (([(entry[2], entry[4], listing) for listing, entry in parents], function, size, mode(sent)),)))
                sent += 1
            done = [p for p in pending if p.ready()]
            if not done:
                time.sleep(0.02)
                continue
            pending = [p for p in pending if p not in done]
            for result in done:
                count, rows = result.get()
                tried += count
                for score, length, listing, text, hot in rows:
                    old = pool.get(listing)
                    if old is None:
                        pool[listing] = [score, length, text, 0, hot]
                    elif length < old[1]:
                        old[1], old[2], old[4] = length, text, hot
                    elif not old[4]:  # the starting point has no line information yet
                        old[2], old[4] = text, hot
                    if score < round_best:
                        round_best, progress = score, time.time()
                    if score < best:
                        best = score
                        (folder / "best.cpp").write_text(restore(text, names), encoding="utf-8")
                        if not quiet:
                            print(f"  {time.time() - began:6.1f}s {tried:7} tried  score {best}", flush=True)
                    if score == 0:
                        found = text
                        break
            for key in sorted(pool, key=lambda k: pool[k][0])[:30]:
                everything[key] = pool[key]
            if time.time() - progress > patience:  # stuck: start over, every other time from the best so far
                restarts += 1
                keep = [(k, v) for k, v in pool.items() if v[0] == round_best][:3] if restarts % 3 == 0 else origin.items()
                pool = {k: [v[0], v[1], v[2], 0, v[4]] for k, v in keep}
                round_best, progress = min(v[0] for v in pool.values()), time.time()
            if len(pool) > 1500:
                for key in sorted(pool, key=lambda k: pool[k][0] + 4 * pool[k][3] ** 0.5)[800:]:
                    del pool[key]
        seconds = time.time() - began
        if found and tried:
            found = shrink(function, found, batch, target)
            plain = [(effort(found, function), found)]
            for _ in range(tidy_rounds):
                jobs_ = [([t for _, t in plain], function, size)] * jobs
                plain = sorted({*plain, *(row for rows in workers.map(tidy_work, jobs_) for row in rows)})[:12]
            found = shrink(function, plain[0][1], batch, target)
        workers.terminate()
    top_file.write_text(json.dumps(top_variants({**everything, **pool}), indent=1), encoding="utf-8")
    if found:
        (folder / "match.cpp").write_text(restore(found, names), encoding="utf-8")
    print(f"{address:#010x}: {'MATCH' if found else f'best {best}'} after {tried} variants, {seconds:.0f} s ({tried / max(seconds, 1):.0f}/s)", flush=True)
    return found and restore(found, names), best, tried, seconds


def open_functions():
    """(source, address, percent) for everything annotated that reccmp does not see at 100 %."""
    done = subprocess.run(["uv", "run", str(ROOT / "tools/matching.py"), "--all"], capture_output=True, text=True, encoding="utf-8", env={**os.environ, "PYTHONIOENCODING": "utf-8", "NO_COLOR": "1"})
    if done.returncode:
        raise SystemExit(done.stdout[-1500:] + done.stderr[-1500:])
    rows = re.findall(r"^(0x[0-9a-f]{8})\s+([\d.]+)%.*?(\S+\.cpp)\s*$", done.stdout, re.M)
    return [(ROOT / src, int(address, 16), float(percent)) for address, percent, src in rows if float(percent) < 100 and not matching.handwritten(int(address, 16))]


def run_open(a):
    todo, table = open_functions(), {}
    print(f"{len(todo)} functions below 100 %", flush=True)
    for number in range(a.rounds):
        for source, address, percent in list(todo):
            try:
                found, best, tried, _ = search(source, address, a.minutes, a.jobs, a.seed + number, a.batch, quiet=True, patience=20, strategy=a.strategy)
            except SystemExit as error:  # constructors, or a source that does not compile right now
                print(f"{address:#010x}: skipped, {str(error)[:200]}", flush=True)
                todo.remove((source, address, percent))
                continue
            row = table.setdefault(address, {"file": source.name, "reccmp": percent, "scores": []})
            row["scores"].append(best)
            if found:
                todo.remove((source, address, percent))
    print("\naddress     reccmp  best score per round (0 = identical)")
    for address, row in table.items():
        print(f"{address:#010x}  {row['reccmp']:5.1f}%  {' -> '.join(map(str, row['scores']))}  {row['file']}")
    return 0


def main():
    guard.limit()  # idle priority and a hard memory limit, the workers inherit both
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("source", type=Path, nargs="?")
    p.add_argument("address", type=lambda x: int(x, 16), nargs="?")
    p.add_argument("--open", action="store_true")
    p.add_argument("--strategy", choices=["mixed", "aimed", "blind"], default="mixed", help="aimed: cross variants and rewrite the lines that produce wrong code")
    p.add_argument("--rounds", type=int, default=3)
    p.add_argument("--minutes", type=float, default=1)
    p.add_argument("--jobs", type=int, default=12)
    p.add_argument("--seed", type=int, default=1)
    p.add_argument("--batch", type=int, default=250)
    a = p.parse_args()
    if a.open:
        return run_open(a)
    if a.address is None:
        p.error("give a source file and an address, or --open")
    found, *_ = search(a.source.resolve(), a.address, a.minutes, a.jobs, a.seed, a.batch, strategy=a.strategy)
    if found:
        print(found)
    else:
        best = build.BUILD / "permute" / f"{a.address:08x}" / "best.cpp"  # only written on an improvement
        print(best.read_text(encoding="utf-8") if best.exists() else "nothing better than the source")
    return 0 if found else 1


if __name__ == "__main__":
    sys.exit(main())
