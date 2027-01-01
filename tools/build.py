"""Builds engine, launcher, setup and funkflitzer_test.exe (Release, Win32, v141_xp) to .local/bin and runs the tests.

    uv run --no-project python -I tools/build.py [--no-test] [--version x.y.z] [--game <folder>] [--filter <text>]

--version sets the version of launcher and setup, without it the last one stays in the CMake cache.
Needs Visual Studio 2022 with "MSVC v141 x86/x64 (14.16)" and "C++ Windows XP Support for VS 2017 (v141)".
Game folder for the tests: --game, else "game_dir" of .local/machine.json, else .local/game. Without game data the
cases that need it report themselves as skipped. --filter runs only the cases whose name contains the text ("=name": only
that case), for the change at hand. Such a run writes no test-results.json, tools/progress.py --record keeps the last full
run. macOS and Linux: cmake, see docs/building.md.
"""
from __future__ import annotations

import argparse
import os
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import check_names
import machine
from machine import REPO, run

BUILT = ("app/Release/funkflitzer.exe", "app/Release/re-funkflitzer-launcher.exe",
         "tests/Release/funkflitzer_test.exe", "setup/Release/re-funkflitzer-setup.exe")


def main(argv: list[str] | None = None) -> None:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--no-test", action="store_true")
    p.add_argument("--version", help="for launcher and setup; without it the last one stays")
    p.add_argument("--game", metavar="FOLDER")
    p.add_argument("--filter", metavar="TEXT", help="only the test cases whose name contains TEXT")
    o = p.parse_args(argv)
    if not machine.WINDOWS:
        sys.exit("tools/build.py builds the Windows programs with Visual Studio; macOS and Linux: docs/building.md")
    check_names.main()

    build, bin_ = REPO / ".local/build", REPO / ".local/bin"
    if not (build / "CMakeCache.txt").is_file():
        run("cmake", "-S", REPO, "-B", build, "-G", "Visual Studio 17 2022", "-A", "Win32", "-T", "v141_xp",
            failure="CMake configuration failed")
    if o.version:
        run("cmake", "-S", REPO, "-B", build, f"-DFUNKFLITZER_VERSION={o.version}",
            failure="CMake configuration failed")
    with machine.build_slot():
        run("cmake", "--build", build, "--config", "Release", "--", "/nologo", "/v:minimal",
            "/p:XPDeprecationWarning=false", failure="build failed")

    bin_.mkdir(parents=True, exist_ok=True)
    for exe in BUILT:
        shutil.copy2(build / exe, bin_)
    print(f"built to {bin_}: {', '.join(Path(exe).name for exe in BUILT)}")
    if o.no_test:
        return
    game = o.game or machine.config(required=False).get("game_dir")
    if not game:
        game = machine.main_worktree() / ".local/game"  # a work tree has no game data of its own
    os.environ["FUNKFLITZER_BACKGROUND"] = "1"  # test windows without focus and sound
    run(bin_ / "funkflitzer_test.exe", game, *([o.filter] if o.filter else []), failure="funkflitzer_test failed")


if __name__ == "__main__":
    main()
