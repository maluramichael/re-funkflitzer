# Building

How to build re-funkflitzer, an unofficial fan-made engine for Funk-Flitzer, from source.

The repository has two builds: the engine that plays the game, and the matching code of the decompilation.

## The engine

Windows: Visual Studio 2022 with the `v141_xp` toolset, CMake 3.20 or newer, git.

```
cmake -S . -B .local/build -G "Visual Studio 17 2022" -A Win32 -T v141_xp
cmake --build .local/build --config Release
```

The programs are in `.local/build/app/Release`: `funkflitzer.exe` and `re-funkflitzer-launcher.exe`. The setup is the target `re-funkflitzer-setup`.

Or in one step, which also copies `funkflitzer.exe`, `re-funkflitzer-launcher.exe`, `funkflitzer_test.exe` and `re-funkflitzer-setup.exe` to `.local/bin`:

```
uv run --no-project python -I tools/build.py [--no-test] [--version x.y.z] [--game <folder>] [--filter <text>]
uv run --no-project python -I tools/build_setup.py [--version x.y.z]
```

`build.py` runs the tests unless you pass `--no-test`, with the game data of `--game` or `.local/game`. `--filter race_loop` runs only the cases whose name contains `race_loop`, for the change at hand; the full run without it is the one to run before a push. `build_setup.py` builds the same and runs the tests without game data, as for a release.

macOS (Apple Silicon): Apple clang, CMake and SDL2 from Homebrew.

```
cmake -S . -B .local/build-mac -DCMAKE_BUILD_TYPE=Release
cmake --build .local/build-mac
```

Linux: clang or gcc, CMake 3.20 or newer, git and SDL2 with its development headers. The packages the CI installs on Ubuntu 24.04:

```
sudo apt-get install -y cmake libsdl2-dev libgl1-mesa-dev libfreetype-dev libfontconfig1-dev libpng-dev
cmake -S . -B .local/build-linux -DCMAKE_BUILD_TYPE=Release
cmake --build .local/build-linux
```

The Linux download (`re-funkflitzer-linux-<machine>.tar.gz`, SDL2 built in, glibc 2.28 or newer) is built and started in Docker containers, on any host: `uv run --no-project python -I tools/linux_package.py build`, then `... try --image debian:12 [--data <game folder>]`. On GitHub the job `linux` of `build.yml` does the same for x86_64, and a release carries the archive.

On macOS and Linux the programs are in the `app` folder of the build: `funkflitzer` and `re-funkflitzer-launcher`. The CI builds them on Linux (`.github/workflows/platforms.yml`), runs the launcher tests and the tests of the SDL window (keys, menus, game pads) and the tests without game data with the sanitizers of clang (`linux-tests.yml`).

Raise the pinned tag of [anvil](https://github.com/maluramichael/anvil):

```
uv run --no-project python -I tools/anvil_bump.py --to <tag> --cmd "uv run --no-project python -I tools/build.py"
```

Without `--cmd` the call does not work in this repo (its default check configures without `-A Win32 -T v141_xp`). On macOS pass `--cmd "sh tools/check.sh"`.

### Time per race picture on macOS

The race picture is drawn in software, turned into colours on the CPU and scaled by SDL.
Measured on 2026-12-30: Release build, `-track frogpond -aionly -seconds 20`, `vsync = 0`, a window of 3840 x 2160 real pixels, on a machine busy with other work.

| Machine | Window | `zoom` | ms per picture |
|---|---|---|---|
| Apple M5 Max (MacBook Pro) | 3840 x 2160 | 1 | 6.1 |
| Apple M5 Max (MacBook Pro) | 3840 x 2160 | 2 | 6.0 |
| Apple M5 Max (MacBook Pro) | 3840 x 2160 | 0.5 | 6.1 |

All are below the 8 ms that leave room at 60 pictures a second, so there is no second render backend.
Most of the time is spent presenting, which includes waiting for the display; turning the picture into colours took 0.1 to 1.2 ms.
On a Retina screen `-size` counts points: `-size 1920x1080` gave this window.

## Command line

```
funkflitzer -menu [-skipintro] [-original] [-game|-data <folder>] [-save <folder>]
funkflitzer -race FROGPOND -aionly [-count <n>] [-laps <n>]
funkflitzer -menushot <page> -out <file.bmp>
funkflitzer ... [-background] [-shot <file.bmp>] [-quit]
```

`-autopilot` lets the computer drive your car. All switches for pictures, videos and comparisons with the original are in [architecture/race.md](architecture/race.md).

## Tests and checks

```
.local/build/tests/Release/funkflitzer_test.exe <game folder>
uv run --no-project python -I tools/check.py
uv run --no-project python -I tools/check_files.py
```

Without a game folder the tests that need game data skip themselves. `tools/check.py` checks format, lint and the tests under AddressSanitizer (and builds with clang in WSL if you have it), with `--full` also for memory leaks and, if there is a game folder in `.local/game`, the game data cases under AddressSanitizer and in the leak check (which takes very long with them). On macOS and Linux `sh tools/check.sh` checks format and lint, builds with AddressSanitizer and runs the tests that need no game data (needs `uv`), `--fix` formats all files. `tools/check_files.py` refuses game files, programs and decompiled code.

## The matching code

You need Windows, [uv](https://docs.astral.sh/uv/), Visual C++ 6.0 with Service Pack 3 and your own `RCRacers.exe` (SHA-256 `3c4d9cc5dd8f5ca16105c71ce2a2241fc93d209525eafc99546111ba852fdb72`).

1. Put the compiler (`BIN`, `INCLUDE`, `LIB`) into `.local/tc/sp3`, or set `RCR_TC` to its folder. The build adds a manifest next to each program in `BIN`: without one, Windows leaks kernel memory on every compiler start.
2. Put `RCRacers.exe` into `.local/orig`.
3. Run the comparison:

```
uv run tools/matching.py              # build everything and compare all functions
uv run tools/matching.py 0x453f80     # show the difference of one function
```

The comparison uses [reccmp](https://github.com/isledecomp/reccmp).

## Folders

| Path | What is in it |
|---|---|
| `src/chaos` | original engine, rebuilt: graphics, resources, text, input, sound |
| `src/sim` | vehicles, physics, tracks, weapons |
| `src/menus`, `src/shell` | menus, windows, program frame |
| `engine`, `app` | our engine in modern C++ that plays the game with the original data ([architecture](architecture.md)) |
| `launcher`, `setup` | what the launcher of anvil gets from this game, the installer |
| `tests` | tests, some of them need the game data |
| `tools` | build, comparison, search for matching spellings, gallery (`tools/shots.py`) |
| `docs/funktionen.csv` | every function with address, size and origin |

Switch the git hooks on once per clone with `git config core.hooksPath .githooks`.
