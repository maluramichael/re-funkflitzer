"""Tests of the logic in check and machine:

    uv run --no-project python -I tools/test_tools.py
"""
from __future__ import annotations

import contextlib
import io
import os
import subprocess
import sys
import time
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))
import check
import machine


class Check(unittest.TestCase):
    def test_steps(self):
        self.assertEqual(check.options([]).steps, ["format", "tidy", "asan", "linux"])
        self.assertEqual(check.options(["--full"]).steps, list(check.STEPS))
        self.assertEqual(check.options(["--only", "asan,leak"]).steps, ["asan", "leak"])
        self.assertEqual(check.options(["--fix"]).steps, ["format"])
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
            check.options(["--only", "test"])

    def test_leaks(self):
        self.assertEqual(check.leak_problem("x\nleaks: 0 bytes in 3 measurements\n"), "")
        self.assertIn("5 bytes", check.leak_problem("leaks: 5 bytes in 3 measurements\n"))
        self.assertIn("nothing", check.leak_problem("all tests passed\n"))
        self.assertIn("nothing", check.leak_problem("leaks: 0 bytes in 0 measurements\n"))

    def test_slowest_cases(self):
        starts = [("a", 0.0), ("b", 5.0), ("c", 5.5)]
        self.assertEqual([line.split()[-1] for line in check.slowest(starts, 25.0)], ["c", "a"])  # b is under 1 s
        self.assertEqual(len(check.slowest(starts, 25.0, 1)), 1)
        self.assertEqual(check.slowest([], 25.0), [])

    def test_leak_step_takes_game_data_only_on_request(self):
        self.assertFalse(check.options(["--full"]).leak_data)
        self.assertTrue(check.options(["--full", "--leak-data"]).leak_data)

    def test_settings_are_lines_that_check_sh_can_read(self):
        text = (TOOLS / "check.py").read_text(encoding="utf-8")
        for name in ("FOLDERS", "EXTENSIONS", "TIDY_SKIP"):
            self.assertRegex(text, rf'(?m)^{name} = "', name)


class Machine(unittest.TestCase):
    @unittest.skipUnless(machine.WINDOWS, "named mutexes")
    def test_a_taken_mutex_stops_after_the_limit_and_a_killed_holder_frees_it(self):
        name = f"re-test-slot-{os.getpid()}"
        hold = (f"import sys, time; sys.path.insert(0, {str(TOOLS)!r}); import machine\n"
                f"with machine.mutex(({name!r},), 10, 'busy'): print('held', flush=True); time.sleep(60)")
        with subprocess.Popen([sys.executable, "-c", hold], stdout=subprocess.PIPE, encoding="utf-8") as holder:
            self.assertEqual(holder.stdout.readline().strip(), "held")
            begin = time.monotonic()
            with self.assertRaisesRegex(SystemExit, "busy"), machine.mutex((name,), 1.5, "busy"):
                pass
            self.assertLess(time.monotonic() - begin, 5)
            holder.kill()
            holder.wait()
        with machine.mutex((name,), 5, "busy"):  # abandoned: ours
            pass


if __name__ == "__main__":
    unittest.main()
