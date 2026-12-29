"""Checks the simulation against the recorded runs of the original (.local/oracle), tolerance 0.

uv run tools/oracle_check.py [--exe path/to/funkflitzer.exe] [--game .local/play] [--oracle .local/oracle] [--require]

Run it before a push that touches engine/sim. Without the oracle data or the game folder it says so and exits 0.
With --require a missing oracle folder, game folder, exe or trace.txt is an error (exit 2) instead of a skip.

Why these runs and why -laps 1: -resync takes the number of laps from RCRacers.ini (Prefs/raceLength) unless -laps
is given, and the game rewrites that file. With raceLength=5 the same code differs in 3000 of 4500 steps. The traces
lap1, lap2 and the m* function traces were recorded from the matching build (src/), not from the original, and that
build still rounds differently in 0x4260f0; they are no reference. Every trace below comes from the original.
"""

import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
import guard  # noqa: E402

# name, race, vehicles, extra switches, most steps allowed to differ
# The olap, olap3, o4car, u4car and h1 traces were recorded without picking up boxes, so they need -nocollect.
CASES = [
    ("olap", "FROGPOND", 1, ["-nocollect"], 0),
    ("olap", "FROGPOND", 1, ["-free", "-nocollect"], 0),
    ("olap3", "FROGPOND", 1, ["-free", "-nocollect"], 0),
    ("o4car", "FROGPOND", 4, ["-free", "-nocollect"], 0),
    ("u4car", "UNDERCON", 4, ["-free", "-nocollect"], 0),
    ("h1", "FROGPOND", 1, ["-human", "-free", "-nocollect", "-from", "345"], 0),
    ("w6n", "FROGPOND", 4, [], 0),
    ("w6n", "FROGPOND", 4, ["-free"], 0),
    ("w6u", "UNDERCON", 4, [], 0),
    ("w6u", "UNDERCON", 4, ["-free"], 0),
]


def main_folder():
    """In a worktree the untracked .local lives in the main folder."""
    if (ROOT / ".local").is_dir():
        return ROOT
    common = subprocess.run(["git", "rev-parse", "--path-format=absolute", "--git-common-dir"], cwd=ROOT,
                            capture_output=True, text=True).stdout.strip()
    return Path(common).parent


def traces_missing(oracle):
    """Names of the CASES whose trace.txt is not in the oracle folder."""
    return [name for name, *_ in CASES if not (oracle / name / "trace.txt").is_file()]


def main():
    top = main_folder()
    p = argparse.ArgumentParser()
    p.add_argument("--exe", default=str(top / ".local/build/app/Release/funkflitzer.exe"))
    p.add_argument("--game", default=str(top / ".local/play"))
    p.add_argument("--oracle", default=str(top / ".local/oracle"))
    p.add_argument("--require", action="store_true", help="a missing oracle, game, exe or trace is an error, not a skip")
    a = p.parse_args()
    exe, game, oracle = Path(a.exe), Path(a.game), Path(a.oracle)
    if not oracle.is_dir() or not game.is_dir():
        if a.require:
            gone = [str(q) for q in (oracle, game) if not q.is_dir()]
            print(f"oracle check failed: missing {', '.join(gone)}")
            return 2
        print(f"oracle check skipped: no {oracle} or {game} on this machine")
        return 0
    if not exe.is_file():
        msg = f"{exe} is missing, build the target funkflitzer first"
        if a.require:
            print(f"oracle check failed: {msg}")
            return 2
        sys.exit(msg)
    if a.require and traces_missing(oracle):
        print(f"oracle check failed: no trace.txt in {oracle} for {', '.join(traces_missing(oracle))}")
        return 2
    guard.limit(process_gb=2, total_gb=8)
    out = top / ".local/oracle-check"
    out.mkdir(exist_ok=True)

    bad = 0
    for name, race, count, extra, allowed in CASES:
        trace = oracle / name / "trace.txt"
        if not trace.is_file():
            print(f"skip   {name}: no trace")
            continue
        report = out / f"{name}{'-' + extra[0].lstrip('-') if extra else ''}.txt"
        cmd = [str(exe), "-game", str(game), "-race", race, "-aionly", "-laps", "1", "-count", str(count),
               "-resync", str(trace), *extra, "-tol", "0", "-out", str(report)]
        done = subprocess.run(cmd, capture_output=True, timeout=600)
        text = report.read_text(encoding="utf-8", errors="replace") if report.is_file() else ""
        m = re.search(r"^(?:resync|free run): \d+ records, (\d+) steps compared, (\d+) steps differ", text, re.M)
        if not m:
            print(f"FAIL   {name} {' '.join(extra)}: no result (exit {done.returncode})")
            bad += 1
            continue
        steps, differ = int(m.group(1)), int(m.group(2))
        ok = differ <= allowed
        bad += not ok
        print(f"{'ok    ' if ok else 'FAIL  '} {name} {' '.join(extra) or '(single step)'}: {differ} of {steps} steps "
              f"differ (allowed {allowed}){'' if ok else ', first: ' + text.splitlines()[0][:160]}")
    print("oracle check:", "FAILED" if bad else "passed")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
