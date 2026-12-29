"""uv run --no-project python -I tools/test_oracle_check.py"""
import subprocess
import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
SCRIPT = TOOLS / "oracle_check.py"
NO_SUCH_ORACLE = TOOLS / "no-such-oracle"


def run(*args):
    return subprocess.run([sys.executable, str(SCRIPT), *args], capture_output=True, text=True, timeout=60)


class Require(unittest.TestCase):
    def test_missing_oracle_is_skipped_without_require(self):
        r = run("--oracle", str(NO_SUCH_ORACLE))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("skipped", r.stdout)

    def test_missing_oracle_is_an_error_with_require(self):
        r = run("--require", "--oracle", str(NO_SUCH_ORACLE))
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
        self.assertIn(str(NO_SUCH_ORACLE), r.stdout)

    def test_missing_trace_is_an_error_with_require(self):
        # tools/ holds no trace.txt, so every case of CASES lacks its trace
        r = run("--require", "--exe", str(SCRIPT), "--game", str(TOOLS), "--oracle", str(TOOLS))
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
        self.assertIn("trace.txt", r.stdout)
        self.assertIn("olap", r.stdout)


if __name__ == "__main__":
    unittest.main()
