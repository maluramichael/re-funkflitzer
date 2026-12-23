# re-funkflitzer

<!-- links:start -->
[![Support me on Ko-fi](https://malura.de/assets/badge/kofi.svg)](https://malura.de/go/kofi?ref=re-funkflitzer)
[![Check out my page](https://malura.de/assets/badge/malura.svg)](https://malura.de/go/site?ref=re-funkflitzer)
[![Join the Discord](https://malura.de/assets/badge/discord.svg)](https://malura.de/go/discord?ref=re-funkflitzer)
<!-- links:end -->

A matching decompilation of **Big Fun Funk-Flitzer** (Dynamix / Sierra, 1999), the German version of 3-D Ultra Radio Control Racers. The goal is readable C++ that compiles to the same machine code as the original `RCRacers.exe`, function by function, with the compiler of that time (Visual C++ 6.0).

Next to it grows an own engine in modern C++ that plays the game with the original data. There is no download yet: you build it yourself and need your own copy of the game. The repository contains no game files and no original executable.

## Status

**257,292 of 326,488 bytes of game code match exactly (78.81 %), 1,500 of 1,741 functions.** As of 18 December 2026.

- Only functions whose instructions are identical count. Almost everything else exists as C++ too, but still compiles to something slightly different.
- 192 drawing and sound routines (28,140 bytes, 8.6 % of the game code) were written in assembly by hand in the original. This repository has them in C++ only, so it contains no machine code of the game. `uv run tools/gen_asm.py <addresses>` writes the assembly back as `__asm` from your own `RCRacers.exe`, byte for byte (`uv run tools/strip_asm.py` removes it again); with it about 87 % of the bytes match.
- The C runtime and the LZO library inside the executable are not part of these numbers.
- The result links to an executable that runs with the original game data, in C++ only: main menu, a race against the computer from the menu to the results screen, and saving and loading a cup. Where the original reads memory it does not own, the code is fixed and no longer matches (`Particles::Add`). Sound effects work; music does not, because the game plays CD audio tracks. LZO decompression is an own implementation of the format, not the original library.

Names of classes, functions and variables are invented, except where the executable gives them away.

## Playing with the own engine

![A race on Froschteich](docs/images/engine-race.jpg)

What works today:

- The whole circuit mode: sign in, pick a cup, paint the buggy, qualifying, heats and the final on every track of the cup, upgrades between the races, rankings and the winners' podium. The race simulation computes bit for bit like the original.
- Races against the computer, the camera at the original's scale (the 800 x 600 section around your car, enlarged to the window; a wider window shows a bit more, the zoom setting changes the scale), and the menus of the original, scaled to any window size, with the turning cars on the results and sign-in pages and the intro films.
- The option pages for controls, race, sound and graphics. Keys can be bound freely for both players; Gamepads (XInput on Windows, SDL2 on the Mac) drive as well, with analog throttle, brake and steering like the joysticks of the original, also two against each other, and work the menus (stick or pad to move, A to choose, B to go back). The menus also take Tab, the arrows, Return and Escape like the original.
- A launcher for the game folder, picture, sound, the keys of both players and the developer switches, drawn as the box of the game. With your game data the box shows the buggy from your own workbench.
- Videos straight from the engine: `funkflitzer -menu -cup -record cup.mp4 -game <game folder>` plays a whole amateur cup on autopilot into a video.

![Upgrades between two races of a cup](docs/images/engine-cup-shop.jpg)
![The controls page](docs/images/engine-controls.jpg)
![Race results with the turning cars](docs/images/engine-results.jpg)

![The launcher](docs/images/launcher.png)

Building needs Visual Studio 2022 with the v141_xp toolset and CMake:

```
cmake -S . -B .local/build -G "Visual Studio 17 2022" -A Win32 -T v141_xp
cmake --build .local/build --config Release
```

Then start `.local/build/app/Release/funkflitzer-launcher.exe` and point it at your game folder (the one with `RCRacers.exe` and `Data`). `funkflitzer.exe` started without switches opens the main menu, with the game next to it or in the current folder. Settings, bound keys and players go into `funkflitzer.ini` and the folder `save` next to the engine (or the save folder chosen in the launcher), never into the game folder. The keys can be bound on the controls page of the game or on the Controls page of the launcher. The music of the original comes from the game CD; the engine plays it from `music/track<NN>.ogg` or `.wav` in the game folder. To copy it there, put the CD in the drive and press "Copy music from CD" on the Sound page of the launcher; for a CD image, choose its `.cue` above the button first. On the Mac: `funkflitzer -import-music <file.cue> -game <game folder>`. With "Skip the intro films" off, the Sierra and Big Fun logos and `Intro.avi` play first; a key or a click skips them. "Original mode" (`original = 1` in `funkflitzer.ini`, or `-original`) turns off what the engine adds: the films play and gamepads do nothing. Not there yet: the mouse and joysticks of the original controls page.

Or build the target `re-funkflitzer-setup` (`cmake --build .local/build --config Release --target re-funkflitzer-setup`) and run `.local/build/setup/Release/re-funkflitzer-setup.exe`: it installs the engine and the launcher for your user without admin rights, adds a Start menu entry and sets the game folder in the launcher. The setup is not signed, so SmartScreen may warn when you start it. Details: [installer](docs/installer.md).

## Building the matching code

You need Windows, [uv](https://docs.astral.sh/uv/), Visual C++ 6.0 with Service Pack 3 and your own `RCRacers.exe` (SHA-256 `3c4d9cc5dd8f5ca16105c71ce2a2241fc93d209525eafc99546111ba852fdb72`).

1. Put the compiler (`BIN`, `INCLUDE`, `LIB`) into `.local/tc/sp3`, or set `RCR_TC` to its folder. The build adds a manifest next to each program in `BIN`: without one, Windows leaks kernel memory on every compiler start.
2. Put `RCRacers.exe` into `.local/orig`.
3. Run the comparison:

```
uv run tools/check.py              # build everything and compare all functions
uv run tools/check.py 0x453f80     # show the difference of one function
```

The comparison uses [reccmp](https://github.com/isledecomp/reccmp).

## Layout

| Path | What is in it |
|---|---|
| `src/chaos` | engine: graphics, resources, text, input, sound |
| `src/sim` | vehicles, physics, tracks, weapons |
| `src/menus`, `src/shell` | menus, windows, program frame |
| `engine`, `app`, `launcher`, `setup`, `tests` | the own engine in modern C++ that plays the game with the original data, the launcher, the installer and the tests ([architecture](docs/architecture.md)) |
| `tools` | build, comparison and the search for matching spellings |
| `docs/funktionen.csv` | every function with address, size and origin |
| `docs/codegen.md` | which spelling makes Visual C++ 6.0 emit which code (in German) |

Questions and ideas: come to the [Discord](https://malura.de/go/discord?ref=re-funkflitzer).

## License

Apache License 2.0 for the work of this project, see [LICENSE](LICENSE) and [NOTICE](NOTICE). The game, its data and its trademarks belong to their owners. This project is not affiliated with or endorsed by Sierra, Dynamix or their successors.
