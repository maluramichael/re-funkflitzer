# Architecture

This repository has two ways to the same game. `src/` is the matching decompilation: C++ that Visual C++ 6.0 compiles to the same machine code as the original `RCRacers.exe`, checked function by function with `tools/check.py`. `engine/`, `app/` and `tests/` are an own engine in modern C++17 that reads the data files of an installed copy of the game and takes the game's rules from `src/`, rewritten for readability. The engine never compiles files from `src/`, loads no code from the original executable and uses no original DLLs.

The engine is at an early stage: it reads the archives, images and palettes and shows the backdrop of any track at any window size.

## Layers

Dependencies point downwards only. No cycles.

```
app            command line, settings, main loop
  platform     window, presenters (Direct3D 9, GDI)
  world        a track as the game sees it
    gfx        images, the race view
      data     readers for the original file formats
        core   settings, background mode
          anvil  shared code of all re projects (log, test frame), fetched on a fixed tag
```

## Modules

| Folder | Responsibility | Depends on |
|---|---|---|
| `engine/core` | settings file, background mode | anvil |
| `engine/data` | resource blocks (`.rbx`), LZO1X, bitmap sets (`.bmx`), palettes (`.plx`) | core |
| `engine/gfx` | 32-bit images, BMP output, the race view with zoom | data |
| `engine/world` | loading a track: backdrop and palette | data |
| `engine/platform` | window (windowed, borderless, Alt+Enter), presenters | gfx, core |
| `app` | `funkflitzer.exe` | everything |
| `tests` | `funkflitzer_test.exe`, runs without game data (data cases are skipped) | everything |

## Data flow

`<track>.rbx` in the game's `Data` folder is a resource block. `track.bmx` in it is one 8-bit frame of 2400 x 1800 pixels, LZO-packed, and `track.plx` its palette. `world/track` loads both, `gfx/view` cuts the part around the view centre at the window size (zoom 1 is one backdrop pixel per screen pixel) and converts it to 32 bit. The presenter shows the finished image 1:1: Direct3D 9 when available, GDI otherwise. Both give the same pixels.

## Rules

- File data is untrusted input: every reader checks offsets and sizes against the bytes it has.
- Only `platform` and `app` include `windows.h` for windows and devices.
- `d3d9.dll` is loaded at run time, the exe starts without DirectX 9 and falls back to GDI.
- Background mode (`FUNKFLITZER_BACKGROUND=1` or `-background`): window off all screens, never activated, no borderless mode, no settings file. The test program always runs in it.
- Format, lint, AddressSanitizer and the leak check: `pwsh -File tools/check.ps1`.

## Where things are

| I want to | Look at |
|---|---|
| add a command line switch | `app/main.cpp`, `parse` and `apply` |
| add a setting | `engine/core/settings.h`, then `known_values` and `apply` in `settings.cpp` |
| read another file format | `engine/data/` |
| change window modes | `engine/platform/window.cpp` |
| add a test | `tests/test_<module>.cpp`, `RE_TEST(name)` or `RE_TEST_DATA(name)` |
