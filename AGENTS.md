# For coding agents

re-funkflitzer is a new engine in C++ for Funk-Flitzer (1999), next to a matching decompilation of the original `RCRacers.exe`. The engine reads the data files of the player's own copy and has to behave like the original game. People read [CONTRIBUTING.md](CONTRIBUTING.md); this file is the short version for you, plus what you would otherwise search for.

## Hard limits

- Never add game files, original programs or decompiler output, also not renamed or translated line by line. Your user may decompile their own copy and you may read the result to understand the behaviour. Then write down in words what it does, and write new code from that. Name the address as the source, for example `0x0040caa0`. No Ghidra projects or archives (`*.gpr`, `*.rep`, `*.gar`).
- The repository holds no machine code of the original: no `__declspec(naked)` assembly in `src/`.
- Never download the game or ask for a download. Without game data, work with the tests that need none.
- Do not invent how the original behaves. Look in `docs/`, measure, or ask your user. Mark what is a guess as `assumption:`, in the code comment and in the pull request. What you find out about the original goes with its address into `docs/`.
- Do not claim a test, a race or a screenshot you did not run. Say what is untested.
- Do not open issues or pull requests without your user having read them.

## Build and test

| What | Command |
|---|---|
| Engine, Windows | `cmake -S . -B .local/build -G "Visual Studio 17 2022" -A Win32 -T v141_xp`, then `cmake --build .local/build --config Release` |
| Engine, macOS | `cmake -S . -B .local/build-mac -DCMAKE_BUILD_TYPE=Release`, then `cmake --build .local/build-mac` |
| Tests | `.local/build/tests/Release/funkflitzer_test.exe <game folder>` |
| Before a pull request | `pwsh -File tools/check.ps1`, `uv run --no-project python -I tools/check_files.py` |
| Matching code (Visual C++ 6.0) | `uv run tools/check.py [address]` |

Requirements: [docs/building.md](docs/building.md). Tests that need game data skip themselves without it, so "passed" with many skipped cases says little about the game: report the number of skipped cases. `check.ps1` without `-Full` builds no Debug build: after changes in `engine/` also run `-Only asan,leak`, the Debug assertions on GitHub find accesses behind the end of a vector.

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
| `tests/` | `test_<module>.cpp`, `RE_TEST(name)`, with game data `RE_TEST_DATA(name)` |

[docs/architecture.md](docs/architecture.md) has the table "I want to ... look at ...". Every function of the original with its address is in `docs/funktionen.csv`, how Visual C++ 6.0 translates a spelling in `docs/codegen.md` (German).

## Conventions the compiler does not tell you

- The original behaviour is the default or stays selectable. An improvement is an option.
- A new switch or setting gets its control in `launcher/funkflitzer_launcher.cpp` in the same commit, or a reason in `tests/test_launcher.cpp` (`kNoControl`). Launcher widgets and logic that are missing are built in [anvil](https://github.com/maluramichael/anvil), not here.
- The simulation computes bit for bit like the original (x87): a value the machine code keeps in a register is a `double`, a value it stores is rounded to float (`F()`), `fsin`, `fcos` and `fpatan` run as x87 instructions (`engine/sim/x87.cpp`). `Matrix3` keeps the storage order of the original, see `src/math/matrix.h`.
- `engine/ui` and `engine/platform` changes can break the Mac build without the Windows build noticing: everything below `app` is shared except `platform`.
- Windows, tests and `-shot` runs go in background mode (`FUNKFLITZER_BACKGROUND=1`). A test never opens a visible window.
- Windows XP has to keep working: 32 bit, no newer imports (`tools/xp_check.py`).
- Code, comments, commit messages and new documentation in English. The pictures of the README gallery are listed in `docs/images/shots.txt` and taken with `tools/shots.py`.
- One topic per pull request, no unrelated clean-up. Fill in the template, with screenshots when something can be seen.
- Switch the git hooks on once per clone: `git config core.hooksPath .githooks`.
