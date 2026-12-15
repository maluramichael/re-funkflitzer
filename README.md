# re-funkflitzer

<!-- links:start -->
[![Support me on Ko-fi](https://malura.de/assets/badge/kofi.svg)](https://malura.de/go/kofi?ref=re-funkflitzer)
[![Check out my page](https://malura.de/assets/badge/malura.svg)](https://malura.de/go/site?ref=re-funkflitzer)
[![Join the Discord](https://malura.de/assets/badge/discord.svg)](https://malura.de/go/discord?ref=re-funkflitzer)
<!-- links:end -->

A matching decompilation of **Big Fun Funk-Flitzer** (Dynamix / Sierra, 1999), the German version of 3-D Ultra Radio Control Racers. The goal is readable C++ that compiles to the same machine code as the original `RCRacers.exe`, function by function, with the compiler of that time (Visual C++ 6.0).

This is source code for reading and research. There is no playable build and no download yet. The repository contains no game files and no original executable, you need your own copy of the game.

## Status

**256,575 of 326,488 bytes of game code match exactly (78.59 %), 1,498 of 1,741 functions.** As of 16 December 2026.

- Only functions whose instructions are identical count. Almost everything else exists as C++ too, but still compiles to something slightly different.
- 192 drawing and sound routines (28,140 bytes, 8.6 % of the game code) were written in assembly by hand in the original. This repository has them in C++ only, so it contains no machine code of the game. `uv run tools/gen_asm.py <addresses>` writes the assembly back as `__asm` from your own `RCRacers.exe`, byte for byte (`uv run tools/strip_asm.py` removes it again); with it about 87 % of the bytes match.
- The C runtime and the LZO library inside the executable are not part of these numbers.
- The result links to an executable that runs with the original game data, in C++ only: main menu, a race against the computer from the menu to the results screen, and saving and loading a cup. Where the original reads memory it does not own, the code is fixed and no longer matches (`Particles::Add`). Sound effects work; music does not, because the game plays CD audio tracks. LZO decompression is an own implementation of the format, not the original library.

Names of classes, functions and variables are invented, except where the executable gives them away.

## Building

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
| `engine`, `app`, `tests` | an own engine in modern C++ that reads the game data and plays a race from the main menu to the results: menus scaled to any window, four cars, weapons and pickups, sound and music from files; the race simulation computes bit for bit like the original ([architecture](docs/architecture.md)) |
| `tools` | build, comparison and the search for matching spellings |
| `docs/funktionen.csv` | every function with address, size and origin |
| `docs/codegen.md` | which spelling makes Visual C++ 6.0 emit which code (in German) |

Questions and ideas: come to the [Discord](https://malura.de/go/discord?ref=re-funkflitzer).

## License

Apache License 2.0 for the work of this project, see [LICENSE](LICENSE) and [NOTICE](NOTICE). The game, its data and its trademarks belong to their owners. This project is not affiliated with or endorsed by Sierra, Dynamix or their successors.
