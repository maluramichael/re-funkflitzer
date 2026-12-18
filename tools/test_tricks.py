"""uv run --with capstone --with tree-sitter==0.27.0 --with tree-sitter-cpp==0.23.4 python -m unittest discover -s tools -p test_tricks.py"""

import random
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import permute as p  # noqa: E402
import tricks  # noqa: E402

RULES = {r.name: r for r in tricks.load()}


def apply(name, text, seed=0):
    s = p.Source(text, p.declared_types(text))
    new = RULES[name](s, s.functions[-1], random.Random(seed))
    return new and " ".join(new.split())


class Tricks(unittest.TestCase):
    def test_every_rule_applies_to_its_own_test(self):
        for rule in RULES.values():
            if not rule.name.endswith("<"):
                with self.subTest(rule.name):
                    text = rule.entry["test"].replace(";", ";\n")
                    self.assertTrue(any(apply(rule.name, text, n) for n in range(12)))

    def test_statements_in_the_middle_are_kept(self):
        new = apply("loop-while-post-decrement", "void f(int n) { for (; n > 0; n--) { a(); b(); } }")
        self.assertEqual(new, "void f(int n) { while (n-- > 0) { a(); b(); } }")

    def test_backwards(self):
        new = apply("loop-while-post-decrement<", "void f(int n) { while (n-- > 0) { a(); } }")
        self.assertEqual(new, "void f(int n) { for (; n > 0; n--) { a(); } }")

    def test_same_placeholder_needs_same_text(self):
        self.assertIsNone(apply("loop-while-post-decrement", "void f(int n, int m) { for (; n > 0; m--) { a(); } }"))

    def test_text_at_the_top(self):
        new = apply("zero-in-variable", "int f(int a) { g(); if (a > 0) { return 1; } return 2; }")
        self.assertEqual(new, "int f(int a) { char t_1 = 0; g(); if (a > t_1) { return 1; } return 2; }")

    def test_expressions_keep_their_parentheses(self):
        self.assertEqual(apply("shift-times-two", "int f(int a, int b) { return (a - b) << 1; }"), "int f(int a, int b) { return (a - b) * 2; }")

    def test_comma_operator(self):
        self.assertEqual(p.name_commas("if (a && (v = f(b, c), v < 0)) {"), "if (a && COMMA_(v = f(b, c), v < 0)) {")


class Differences(unittest.TestCase):
    def test_tokens(self):
        self.assertEqual(p.differences(["mov eax, ebx", "ret "], ["mov eax, ecx", "ret "]), {"registers"})
        self.assertEqual(p.differences(["cdq ", "ret "], ["ret "]), {"- cdq "})


if __name__ == "__main__":
    unittest.main()
