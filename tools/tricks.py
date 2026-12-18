"""Compiler tricks: pairs of spellings that mean the same and compile differently.

The rules are data (tricks/rules.toml), nothing in here or there knows the game:

    a, b      two spellings with placeholders. $x is an expression, name or type, $$x; any number of statements.
              Rules work in both directions unless both = false.
    top       text put at the start of the function when a becomes b, before: text in front of the statement
    test      a small function that contains spelling a. learn.py compiles it both ways.

Placeholders that only appear on the new side: $new.. is a fresh local, $any.. some variable of the function,
$T_x the type of $x.
"""

import re
import tomllib
from pathlib import Path

import tree_sitter_cpp
from tree_sitter import Language, Parser

FOLDER = Path(__file__).resolve().parent / "tricks"
PARSER = Parser(Language(tree_sitter_cpp.language()))
HOLE = re.compile(r"\$\$\w+;?|\$\w+")
LOOSE = ("binary_expression", "conditional_expression", "assignment_expression", "cast_expression", "unary_expression", "pointer_expression", "comma_expression")


def children(node):
    return [c for c in node.children if c.type != "comment"]


def body_of(node):
    return [c for c in node.named_children if c.type != "comment"]


class Side:
    """One spelling, parsed. nodes: a run of statements, or a single expression."""

    def __init__(self, text):
        self.text = text.strip()
        self.is_code = self.text.endswith((";", "}"))
        source = f"void f() {{ {self.text} }}" if self.is_code else f"void f() {{ hole = {self.text}; }}"
        root = PARSER.parse(source.encode()).root_node
        if root.has_error:
            raise ValueError(f"cannot parse: {self.text}")
        block = root.named_children[0].child_by_field_name("body")
        self.nodes = body_of(block)
        if not self.is_code:
            self.nodes = [self.nodes[0].named_children[0].child_by_field_name("right")]


def many(node):
    """Name of a $$x; placeholder."""
    text = node.text.decode()
    return text[:-1] if node.type == "expression_statement" and re.fullmatch(r"\$\$\w+;", text) else None


def same(pattern, node, binds):
    """New bindings if the node has the form of the pattern, else None."""
    if not pattern.named_children and HOLE.fullmatch(text := pattern.text.decode()):
        found = node.text.decode()
        if text in binds:
            return binds if binds[text][0] == found else None
        return None if node.type.endswith("statement") else {**binds, text: (found, node.type)}
    if pattern.type == "compound_statement":  # braces around one statement are optional in the source
        return run(body_of(pattern), body_of(node) if node.type == "compound_statement" else [node], binds, True)
    if pattern.type != node.type:
        return None
    mine, theirs = children(pattern), children(node)
    if not mine and not theirs:
        return binds if pattern.text == node.text else None
    if len(mine) != len(theirs):
        return None
    for p, n in zip(mine, theirs):
        binds = same(p, n, binds)
        if binds is None:
            return None
    return binds


def run(patterns, nodes, binds, whole):
    """Match a run of statements from the start of nodes. whole: nothing may be left over."""
    if not patterns:
        if whole and nodes:
            return None
        return {**binds, "": nodes}
    name = many(patterns[0])
    if name:
        for count in range(len(nodes), -1, -1) if whole or len(patterns) == 1 else range(len(nodes) + 1):
            found = run(patterns[1:], nodes[count:], {**binds, name: ("\n".join(n.text.decode() for n in nodes[:count]), "")}, whole)
            if found is not None:
                return found
        return None
    if not nodes:
        return None
    found = same(patterns[0], nodes[0], binds)
    return None if found is None else run(patterns[1:], nodes[1:], found, whole)


def places(side, function):
    """Every (start, end, bindings, node) where a spelling occurs."""
    out, stack = [], [function.child_by_field_name("body")]
    while stack:
        node = stack.pop()
        stack.extend(node.named_children)
        if not side.is_code:
            binds = same(side.nodes[0], node, {}) if node.type != "compound_statement" else None
            if binds is not None:
                out.append((node.start_byte, node.end_byte, binds, node))
        elif node.type == "compound_statement":
            items = body_of(node)
            for i in range(len(items)):
                binds = run(side.nodes, items[i:], {}, False)
                if binds is not None:
                    rest = binds.pop("")
                    last = items[len(items) - len(rest) - 1]
                    if last.end_byte > items[i].start_byte:
                        out.append((items[i].start_byte, last.end_byte, binds, items[i]))
    return out


class Rule:
    def __init__(self, entry, backwards=False):
        self.name = entry["id"] + ("<" if backwards else "")
        self.entry = entry
        self.old, self.new = (Side(entry[x]) for x in ("ba" if backwards else "ab"))
        self.top, self.before = ("", "") if backwards else (entry.get("top", ""), entry.get("before", ""))
        self.where = {} if backwards else entry.get("where", {})

    def __call__(self, s, f, rng):
        """A new text, or None. s and f: Source and function node of permute.py."""
        found = places(self.old, f)
        if not found:
            return None
        start, end, binds, node = rng.choice(found)
        variables = s.variables(f)
        for name, wanted in self.where.items():
            if not re.fullmatch(wanted, binds["$" + name][0]):
                return None
        numbers = [int(x) for x in re.findall(r"\bt_(\d+)\b", s.text)]
        counter, made = max(numbers, default=0), {}

        def fill(m):
            nonlocal counter
            name = m[0].rstrip(";") if m[0].startswith("$$") else m[0]
            if name in binds:
                text, kind = binds[name]
                return f"({text})" if kind in LOOSE else text
            if name.startswith("$T_"):
                text, kind = binds["$" + name[3:]]
                snippet = type(s)(f"void f() {{ x = {text}; }}", s.types)
                value = body_of(snippet.functions[0].child_by_field_name("body"))[0].named_children[0].child_by_field_name("right")
                node_type = s.type_of(value, variables, snippet)
                if not node_type:
                    raise ValueError("type unknown")
                return node_type
            if name not in made:
                if name.startswith("$any"):
                    made[name] = rng.choice(sorted(set(variables) - {text for text, _ in binds.values()}))
                else:
                    counter += 1
                    made[name] = f"t_{counter}"
            return made[name]

        new = HOLE.sub(fill, self.new.text)
        edits = [(start, end, new)]
        if self.top:
            at = f.child_by_field_name("body").start_byte + 1
            edits.append((at, at, "\n" + HOLE.sub(fill, self.top)))
        if self.before:
            while node.parent is not None and node.parent.type != "compound_statement":
                node = node.parent
            edits.append((node.start_byte, node.start_byte, HOLE.sub(fill, self.before) + "\n"))
        return s.edit(*edits)


def load(path=FOLDER / "rules.toml"):
    rules = []
    for entry in tomllib.loads(path.read_text(encoding="utf-8"))["rule"]:
        try:
            rules.append(Rule(entry))
            if entry.get("both", True):
                rules.append(Rule(entry, backwards=True))
        except ValueError as error:
            raise SystemExit(f"{path.name}, {entry['id']}: {error}") from None
    return rules
