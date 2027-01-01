<div align="center">

<img src="docs/images/banner.jpg" alt="Funk-Flitzer, unofficial fan-made engine. A radio controlled buggy chased by another car, from the intro film" width="100%">

# re-funkflitzer

<!-- links:start -->
[![Support me on Ko-fi](https://malura.de/assets/badge/kofi.svg)](https://malura.de/go/kofi?ref=re-funkflitzer) [![Check out my page](https://malura.de/assets/badge/malura.svg)](https://malura.de/go/site?ref=re-funkflitzer) [![Join the Discord](https://malura.de/assets/badge/discord.svg)](https://malura.de/go/discord?ref=re-funkflitzer)
<!-- links:end -->
[![License: Apache-2.0](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)

**An unofficial fan-made engine for Funk-Flitzer (1999), open source and written in C++, next to a matching decompilation of the original.**

Built by fans of the game, with no connection to the original developers or publishers.

Radio controlled cars, eight tracks and whatever you can pick up on the way.<br>
Bring your own copy of the game, the engine does the rest.

**[Download](https://github.com/maluramichael/re-funkflitzer/releases/latest)** · [Manual](docs/manual.md) · [Help test](docs/testing.md) · [Build it](docs/building.md) · [Progress](docs/progress.md) · [Discord](https://malura.de/go/discord?ref=re-funkflitzer) · [Roadmap](https://github.com/maluramichael/re-games) · [All our games](https://games.devnetik.de)

</div>

> [!NOTE]
> **This is an unofficial fan project.** It is not affiliated with or endorsed by the original developers or publishers. All game names and trademarks belong to their owners.
>
> The engine is our own C++ code. The [matching decompilation](#matching-decompilation) beside it is a separate part. This repository contains no game files: the engine reads your own copy of the game.

> [!WARNING]
> **Brand new and barely tested.** We are pushing hard to get this playable, so expect bugs, crashes and things that feel wrong.
>
> **How far can you play?** Probably the whole circuit mode, from signing in to the winners' podium. Download the setup from the [latest release](https://github.com/maluramichael/re-funkflitzer/releases/latest) and try it with your own copy.
>
> **Testers and helpers wanted.** Do you remember how Funk-Flitzer (or 3-D Ultra Radio Control Racers) drove? Race a track next to the original and tell us what is off: the feel of the car, speeds, weapons, computer drivers or texts. You need your copy of the game, no code. [How to help with testing](docs/testing.md), or come and say hi on [Discord](https://malura.de/go/discord?ref=re-funkflitzer).

## What you get

- **The whole circuit mode**: sign in, pick a cup, paint the car, qualifying, heats and final on every track, upgrades between the races, rankings and the winners' podium.
- **The original feel**: the race simulation computes bit for bit like the original.
- **What happens around a race**: the demo race of an idle main menu, the loading screen of every track and the typed cheat words.
- **Modern screens**: any window size, borderless fullscreen, a zoom for the race view and the menus of the original scaled to fit.
- **Keyboard, gamepad, mouse, joystick or wheel**, also two players against each other. Keys and buttons can be bound freely.
- **A launcher** with a control for every setting. No admin rights needed.
- **Videos** straight from the engine: a whole cup on autopilot as an mp4.

## Status

<!-- status:start -->
**40 of 45 known features tested.** As of 30 Dec 2026, details in [docs/progress.md](docs/progress.md).

<p align="center">
<picture>
<source media="(prefers-color-scheme: dark)" srcset="docs/progress-dark.svg">
<img src="docs/progress.svg" alt="40 of 45 known features tested" width="100%">
</picture>
</p>
<!-- status:end -->

Take these numbers with a grain of salt. "Known" is our own list of what the game can do, and we have surely missed things. "Tested" means an automated test passes, not that it feels like the original. Found something that is not on the list? Tell us.

Music comes from a copy of the CD tracks.

## Matching decompilation

**257,292 of 326,488 bytes of game code match exactly (78.81 %), 1,500 of 1,741 functions.** As of 18 December 2026.

The numbers count matching code, not how close the game feels to the original. In detail:

- Only functions whose instructions are identical count. Almost everything else exists as C++ too, but still compiles to something slightly different.
- 192 drawing and sound routines (28,140 bytes, 8.6 % of the game code) were written in assembly by hand in the original. This repository has them in C++ only, so it contains no machine code of the game. `uv run tools/gen_asm.py <addresses>` writes the assembly back as `__asm` from your own `RCRacers.exe`, byte for byte (`uv run tools/strip_asm.py` removes it again); with it about 87 % of the bytes match.
- The C runtime and the LZO library inside the executable are not part of these numbers.
- The matching code also links to a program of its own that runs with the original game data, in C++ only: main menu, a race against the computer from the menu to the results screen, and saving and loading a cup. Where the original reads memory it does not own, the code is fixed and no longer matches (`Particles::Add`). Sound effects work; music does not, because the game plays CD audio tracks. LZO decompression is an own implementation of the format, not the original library.

Names of classes, functions and variables are invented, except where the executable gives them away.

## Your ideas wanted

This is our own engine, so we can build whatever we want. Tell us what you would love to see, on [Discord](https://malura.de/go/discord?ref=re-funkflitzer) or as an [issue](https://github.com/maluramichael/re-funkflitzer/issues/new/choose). No idea is too weird.

The goal: as close to the original as we can get, with cool extras you can switch on if you like, and everything open to extend. What we are aiming for:

- **Mods**: change and extend the game without touching the engine.
- **Modern systems**: today's screens, controls and hardware.
- **Quality of life**: the small things you always missed back then.
- **Runs everywhere**: from Windows XP up to current Windows, plus Linux and macOS.

## Screenshots

<!-- gallery:start -->
<table>
<tr>
<td width="50%"><img src="docs/images/menu.jpg" alt="Main menu"><br>Main menu</td>
<td width="50%"><img src="docs/images/tracks.jpg" alt="The eight tracks"><br>The eight tracks</td>
</tr>
<tr>
<td width="50%"><img src="docs/images/frogpond.jpg" alt="The start on the frog pond"><br>The start on the frog pond</td>
<td width="50%"><img src="docs/images/backyard.jpg" alt="Over the bridge in the garden"><br>Over the bridge in the garden</td>
</tr>
<tr>
<td width="50%"><img src="docs/images/minigolf.jpg" alt="Past the sea serpent on the minigolf course"><br>Past the sea serpent on the minigolf course</td>
<td width="50%"><img src="docs/images/haunted.jpg" alt="The haunted course at night"><br>The haunted course at night</td>
</tr>
</table>
<!-- gallery:end -->

The pictures are from the engine itself and show data of the original game.

## Get started

1. Download `re-funkflitzer-setup.exe` from the [latest release](https://github.com/maluramichael/re-funkflitzer/releases/latest) and run it. The file is not signed, so Windows SmartScreen may warn: click "More info", then "Run anyway".
2. Choose the folder of your game in the setup: the one with `RCRacers.exe`, `RCRacers.tbv` and `Data`.
3. Start re-funkflitzer and press Play in the launcher.

**Without an installer:** releases also carry `re-funkflitzer-<version>-portable.zip`. Unzip it anywhere you can write to, start `re-funkflitzer-launcher.exe` and point it to the folder of your game. Settings and saves stay in that folder; to remove it, delete the folder.

**What runs where.** It is a 32 bit program for Windows XP SP3 and later, so 64 bit Windows 10 and 11 run it. An XP machine has not been tried yet. Releases also carry `re-funkflitzer-linux-x86_64.tar.gz` for Linux (glibc 2.28 or newer), tried on a virtual display only, not on a real desktop. On macOS you build it from source for now ([building](docs/building.md)).

**Which game.** It is developed against the German retail version, `RCRacers.exe` with SHA-256 `3c4d9cc5dd8f5ca16105c71ce2a2241fc93d209525eafc99546111ba852fdb72`. Other editions are untried.

**Something wrong?** [Open an issue](https://github.com/maluramichael/re-funkflitzer/issues/new/choose) and attach the log, `funkflitzer.log` beside the program (or in your user folder, see the [manual](docs/manual.md)). Everything else is in the [manual](docs/manual.md).

## Documentation

| Document | What is in it |
|---|---|
| [Manual](docs/manual.md) | launcher, keys, options, music, saves |
| [Building](docs/building.md) | tools, command line, tests, folders, the matching code |
| [Testing](docs/testing.md) | what to try and how to report it |
| [Architecture](docs/architecture.md) | how the engine and the decompilation fit together |
| [Installer](docs/installer.md) | the setup |
| [Code generation](docs/codegen.md) | which spelling makes Visual C++ 6.0 emit which code (German) |
| [All documents](docs/README.md) | index of the docs |

## Contributors

Racing a track and writing down what is off counts as much as code. Everyone who helps gets a place here.

AI tools are welcome, for code, texts and research. The same rules hold as without them: you have run it, you can explain it, and the code is written by you, not pasted from a decompiler.

<!-- contributors: one <td> per person, GitHub login and what they did (code, testing, translation, research). Ask first. -->
<table>
<tr>
<td align="center"><a href="https://github.com/maluramichael"><img src="https://github.com/maluramichael.png?size=96" width="72" height="72" alt="maluramichael"><br><sub><b>maluramichael</b></sub></a><br><sub>code</sub></td>
<td align="center"><a href="docs/testing.md"><b>You?</b></a><br><sub>testing, code,<br>translation</sub></td>
</tr>
</table>

## More games

Funk-Flitzer is one of the classics we write fan engines for. You can find all of them on [games.devnetik.de](https://games.devnetik.de). The [roadmap](https://github.com/maluramichael/re-games) shows what works in which game and what is planned.

## Legal

This repository contains no code from the original programs as machine code and no game files; the banner and the screenshots show artwork of the original game. The game, its data and its trademarks belong to their respective rights holders. This project is not affiliated with or endorsed by them.

Licensed under Apache-2.0, see [LICENSE](LICENSE) and [NOTICE](NOTICE). Built on [anvil](https://github.com/maluramichael/anvil).
