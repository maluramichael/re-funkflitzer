"""uv run --with tree-sitter==0.27.0 --with tree-sitter-cpp==0.23.4 python -m unittest discover -s tools -p test_permute.py"""

import random
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import permute as p  # noqa: E402

BASE = """int Sum(int p_count, const int* p_values)
{
    int total = 0;
    for (int i = 0; i < p_count; i++) {
        total += p_values[i];
    }
    return total;
}
"""


def scoped(text):
    return p.well_scoped(p.PARSER.parse(text.encode()).root_node)


class Permute(unittest.TestCase):
    def test_score(self):
        target = ["push esi", "mov eax, dword ptr [esi + 4]", "ret "]
        score = p.Scorer(target)
        self.assertEqual(score(list(target)), 0)
        blame = {}
        other_register = score(["push esi", "mov ecx, dword ptr [esi + 4]", "ret "], blame)
        self.assertEqual(list(blame), [1])
        self.assertLess(other_register, score(["push esi", "ret "]))

    def test_scope(self):
        self.assertTrue(scoped(BASE))
        self.assertFalse(scoped(BASE.replace("    int total = 0;\n", "").replace("return total;", "int total = 0;\n    return total;")))
        self.assertFalse(scoped(BASE.replace("int total = 0;", "int total = 0;\n    int total = 1;")))

    def test_children_stay_valid(self):
        rng = random.Random(1)
        children = [p.mutate(BASE, {}, rng, 2) for _ in range(200)]
        self.assertGreater(len(set(children)), 50)
        self.assertTrue(all(scoped(c) for c in children))

    def test_cross_takes_changes_of_both(self):
        mother, father = BASE.replace("int total = 0", "char total = 0"), BASE.replace("i++", "++i")
        both = [p.cross(BASE, mother, father, random.Random(n)) for n in range(40)]
        self.assertTrue(any("char total" in c and "++i" in c for c in both))


if __name__ == "__main__":
    unittest.main()
