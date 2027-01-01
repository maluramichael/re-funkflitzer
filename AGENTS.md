# For coding agents

re-funkflitzer is an unofficial fan-made engine for Funk-Flitzer (1999), written in C++, next to a matching decompilation of the original `RCRacers.exe`. The engine reads the data files of the player's own copy and has to behave like the original game. People read [CONTRIBUTING.md](CONTRIBUTING.md); this file is the short version for you, plus what you would otherwise search for.

## Hard limits

- Never add game files, original programs or decompiler output, also not renamed or translated line by line. Your user may decompile their own copy and you may read the result to understand the behaviour. Then write down in words what it does, and write new code from that, in the structure of this engine. Name program and address as the source, for example `0x0040caa0`.
- Never download the game or ask for a download. Without game data, work with the tests that need none.
- Do not invent how the original behaves. Look in `docs/`, measure, or ask your user. Mark what is a guess as a guess, in the code comment and in the pull request.
- Do not claim a test, a level or a screenshot you did not run. Say what is untested.
- Do not open issues or pull requests without your user having read them.

## Build and test

| What | Command |
|---|---|
| Engine, Windows | `cmake -S . -B .local/build -G "Visual Studio 17 2022" -A Win32 -T v141_xp`, then `cmake --build .local/build --config Release` |
| Engine and tests in one step (Windows) | `uv run --no-project python -I tools/build.py [--no-test] [--filter <text>]`, programs in `.local/bin`; `--filter` runs only the cases whose name contains the text |
| Raise the anvil pin (macOS: `--cmd "sh tools/check.sh"`). Without `--cmd` the call does not work in this repo (its default check configures without `-A Win32 -T v141_xp`). | `uv run --no-project python -I tools/anvil_bump.py --to <tag> --cmd "uv run --no-project python -I tools/build.py"` |
| Setup (Windows) | `uv run --no-project python -I tools/build_setup.py [--version x.y.z]` |
| Engine, macOS | `cmake -S . -B .local/build-mac -DCMAKE_BUILD_TYPE=Release`, then `cmake --build .local/build-mac` |
| Engine, Linux | `cmake -S . -B .local/build-linux -DCMAKE_BUILD_TYPE=Release`, then `cmake --build .local/build-linux` |
| Tests | `.local/build/tests/Release/funkflitzer_test.exe <game folder> [<text>]`, the text picks cases as `build.py --filter` does, without a build of the other programs |
| The cases your change can break, each with its reason; `--run` builds and runs them, the push hook the cheapest 90 s of them (`--explain <case>`, `--full`; how it chooses: the head of [tools/affected.py](tools/affected.py)) | `uv run --no-project python -I tools/affected.py [--run]` |
| Before a pull request | `uv run --no-project python -I tools/check.py` (macOS, Linux: `sh tools/check.sh`, format and lint only), `uv run --no-project python -I tools/check_files.py` |
| Clean code ratchet, no file worse than `.sauber-basis.json` (clang-tidy part needs `tools/check.py --only tidy --all` once; macOS, Linux: add `--only text`) | `uv run --no-project python -I tools/sauber.py --gate` |
| Progress list after a new feature (`progress/features.txt`); `--run` records a full run with game data (Windows) | `uv run --no-project python -I tools/progress.py [--run]`, `--check` in CI |
| Matching code (Visual C++ 6.0) | `uv run tools/matching.py [address]` |

Requirements: [docs/building.md](docs/building.md). Tests that need game data skip themselves without it, so "passed" with many skipped cases says little about the game: report the number of skipped cases. `tools/check.py` without `--full` builds no Debug build: after changes in `engine/` also run `--only asan,leak`, the Debug assertions on GitHub find accesses behind the end of a vector.

See a change without opening a window (needs game data):

```
funkflitzer -game <folder> -race FROGPOND -aionly -frames <folder>/ -steps 301 -every 300
funkflitzer -game <folder> -menushot MainMenu.tbi -out picture.bmp
```

Look at the picture before you say it is right.

## Where things are

| Folder | |
|---|---|
| `engine/data/` | readers for the game files |
| `engine/sim/`, `engine/flow/` | race simulation, cup and menu flow |
| `engine/ui/`, `engine/audio/`, `engine/gfx/` | menus, sound, drawing |
| `app/`, `launcher/`, `setup/` | command line, launcher, installer |
| `src/` | the matching decompilation, built with Visual C++ 6.0, not part of the engine |
| `tests/` | `test_<module>.cpp`, `RE_TEST(name)`, with game data `RE_TEST_DATA(name)`; damaged files for every reader in `test_broken_files.cpp`, a new format gets a smallest file in `small_files.h` |

[docs/architecture.md](docs/architecture.md) has the table "I want to ... look at ...". Every function of the original with its address is in `docs/funktionen.csv`, how Visual C++ 6.0 translates a spelling in `docs/codegen.md` (German).

## Code quality

Write simple, direct code that reads from top to bottom, and leave every place you work in a little cleaner than you found it. Read these two before larger work, they hold for all our game engines: [50 C++ mistakes and how to avoid them](https://github.com/maluramichael/anvil/blob/master/docs/cpp-rules.md) and [clean code](https://github.com/maluramichael/anvil/blob/master/docs/clean-code.md) (structure, managers, ECS, call chains, comments). What this file says about this project goes first.

- Search before you write: use or extend the helper that exists. The same logic or value in two places becomes one, when both change for the same reason.
- Do not let huge files and functions grow. Put new code into a file of its own and move out the part you work on, by topic.
- Every resource has one owner that frees it. No `new`, `delete` or `malloc`, a raw pointer never owns, every member has a value where it is declared.
- Game files, saves and network data are untrusted: check sizes, counts, offsets and nesting before you allocate, index or loop. Broken data throws an exception that names the file, it never crashes.
- No chains like `a->b()->c()->d()`: pass in what is needed. Name a class after what it does, not `Manager`, `Helper` or `Util`.
- A variable earns its line when it names something new, is used more than once or is expensive. No leftovers in the diff.
- A comment says only what the code cannot: a trap, a reason, the source of a fact, an oddity of the original. Never what the next line does. Comments get old, so read the code itself, and change or delete the comment together with the code.
- A clean-up changes no behaviour and gets its own commit. Anything larger or elsewhere: tell your user and suggest a pull request of its own.
- Changed a lot? Run the tests of the modules you changed and of those that use them, and compare with the state before. A test that passed before and fails now is yours to fix, not to adapt or skip.
- Everything others see is in English: code, names, comments, commits, branches, issues, pull requests, reviews, messages to other developers and their agents. What you talk about with your own user is up to you.

## Conventions the compiler does not tell you

- The repository holds no game files and no machine code of the original: no Ghidra projects or archives (`*.gpr`, `*.rep`, `*.gar`), no `__declspec(naked)` assembly in `src/`.
- A guess about the original is marked `assumption:` in the code. What you find out about it goes with its address into `docs/`.
- The matching decompilation in `src/` is the exception to the code quality rules: its form follows the original machine code. Do not tidy it up.
- The original behaviour is the default or stays selectable. An improvement is an option.
- A new switch or setting gets its control in `launcher/funkflitzer_launcher.cpp` in the same commit, or a reason in `tests/test_launcher.cpp` (`kNoControl`). Launcher widgets and logic that are missing are built in [anvil](https://github.com/maluramichael/anvil), not here.
- The simulation computes bit for bit like the original (x87): a value the machine code keeps in a register is a `double`, a value it stores is rounded to float (`F()`), `fsin`, `fcos` and `fpatan` run as x87 instructions (`engine/sim/x87.cpp`). `Matrix3` keeps the storage order of the original, see `src/math/matrix.h`.
- `engine/ui` and `engine/platform` changes can break the Mac build without the Windows build noticing: everything below `app` is shared except `platform`.
- Windows, tests and `-shot` runs go in background mode (`FUNKFLITZER_BACKGROUND=1`). A test never opens a visible window.
- Windows XP has to keep working: 32 bit, no newer imports (`tools/xp_check.py`).
- Code, comments, commit messages and new documentation in English. The pictures of the README gallery are listed in `docs/images/shots.txt` and taken with `tools/shots.py`.
- One topic per pull request. Clean-up of the code you touch belongs to it as its own commit, other clean-up does not ([Code quality](#code-quality)). Fill in the template, with screenshots when something can be seen.
- Switch the git hooks on once per clone: `git config core.hooksPath .githooks`.
