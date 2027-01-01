# Architecture

All documents are listed in the [index](README.md).

This repository has two ways to the same game.
`src/` is the matching decompilation: C++ that Visual C++ 6.0 compiles to the same machine code as the original `RCRacers.exe`, checked function by function with `tools/matching.py` (`tools/check.py` checks the engine).
`engine/`, `app/` and `tests/` are the fan-made engine, in modern C++17, that reads the data files of an installed copy of the game and takes the game's rules from `src/`, rewritten for readability.
The engine never compiles files from `src/`, loads no code from the original executable and uses no original DLLs.

The engine reads every file format of the game and draws the race picture (backdrop, models, sprites, depth) at any window size.
The sprites and props of the track scripts become draw calls in `engine/sim/script_draw`; the graphics options set the brightness of the track palette and leave out the ambient sprites.
Escape and the pause key of a race are `RacePause` in `app/race_loop`.
The simulation (`engine/sim`), the pickup boxes, the six weapons and the sound run, and so does the whole circuit mode (`flow/cup`).
The mouse drives as a stick (`sim/driver_input`, [race](architecture/race.md)); joysticks and wheels drive through the bindings ([menus](architecture/menus.md#joysticks-and-wheels)).

## Layers

Each line lists what the folder includes.
Dependencies point downwards only, no cycles.

```
app        command line, settings, main loop      -> every engine folder
launcher   the settings window before the game    -> platform, data, core
ui         menu pages, controls, text             -> flow, platform, gfx, audio, data, core
sim        the race simulation                    -> world, gfx, audio (commands), data
platform   window, presenters, sound device, pad  -> gfx, audio, data, core
world      a track as the game sees it            -> data
flow       players, tracks, field, race, cup      -> data
gfx        images, camera, rasterizer, race view  -> data
audio      mixer, sound rules, music, commands    -> data, core (no device)
data       readers for the original file formats
core       settings, background mode
anvil      shared code of all re projects (log, test frame), fetched on a fixed tag, used by any layer
```

Four includes go against this order and are meant:

- `engine/sim/race_runner.h` includes `flow/race_setup.h`, it implements `RaceRunner`.
- `engine/sim/driver_input.h` includes `platform/pad.h` and `platform/input.h`, which are portable and have no system header.
- `engine/data/avi.h` includes `gfx/image.h`.
- `engine/sim/race_sim.h` includes `flow/cheats.h`, a race and the upgrade shop type the same words.

## Modules

| Folder | Responsibility | Depends on |
|---|---|---|
| `engine/core` | settings file, background mode, where the folder of the original is (`folders`) | anvil |
| `engine/data` | resource blocks (`.rbx`), LZO1X, bitmap sets (`.bmx`), palettes (`.plx`), the intro film (`avi`: RIFF AVI, Cinepak decoder, PCM sound; fills a `gfx/image.h` Image, header only) | anvil, gfx (`image.h`) |
| `engine/gfx` | 32-bit images, BMP output, the track camera, the software rasterizer of the original (triangles, textures, lines, sprites with depth), model drawing, the race picture from a draw list, the view with zoom, text over the picture with the game's own fonts (`hud`) | data |
| `engine/world` | loading a track: backdrop, palette, depth image and track model | data |
| `engine/audio` | the software mixer (44100 Hz stereo, 16 channels like the original's DirectSound device), the volume rules and announcer queue of `soundfx.cpp`, the sound commands the simulation and the menus write, the sound bank (`sx_<n>.wav` from the track archive, `main.rbx`, `RCRacers.tbv`), the music files, `SoundSystem` that holds all of it | data, core, anvil (`anvil::vorbis`) |
| `engine/platform` | window (the one of `anvil::win32` with the two modes of this game and its events as a `WindowInput`), presenters, joysticks and wheels (`joystick`, winmm); portable, without any system header: `input.h`, the input of one frame and the state of a joystick, and `pad`, the layout of a gamepad | gfx, audio, data, core |
| `engine/sim` | the race simulation on a fixed logic step: random numbers, the route and its waypoints, the height grid, track parts, car types, the vehicle with its driving, collision and progress, the race clock and ranking, state dump and resync, the race picture from the simulation | world, gfx, data, audio (the command list only), flow (`race_setup.h`), platform (`pad.h`, `input.h`) |
| `engine/flow` | the menu session: player list and files (`players`), tracks (`tracks`), the preferences read from `RCRacers.ini` (`prefs`), the race description and result with the interface to the race (`race_setup`), the field of a race (`field`), the rules of a cup (`cup`) | data |
| `engine/ui` | the original's GUI: pages, controls, the canvas they draw on, fonts and text, the screens (main menu, name, track, car, paint, results, the cup pages in `cup_screens`) and `MenuFlow`, the way from the main menu to a race and back; `intro` the logos before the main menu when the intro is not skipped, after which `MenuScreen` plays `Intro.avi` (`data/avi`) | flow, data, gfx, platform, audio, core |
| `app` | `funkflitzer.exe` (Windows, `main.cpp`) and `funkflitzer` (macOS arm64 and Linux, `main_sdl.cpp`) | everything |
| `launcher` | `re-funkflitzer-launcher.exe` and its controls (`funk_launcher`, below) | anvil launcher, core (settings), data (controls), platform (CD music) |
| `setup` | `re-funkflitzer-setup.exe`, the installer (below) | anvil setup, core (ini) |
| `tests` | `funkflitzer_test.exe`, runs without game data (data cases are skipped) | everything |

## Input

Each window fills a `WindowInput` per frame (`platform/input.h`): keys that went down and up, pointer, movement and whether the left and right button are held.
The controls page needs the held buttons and releases to bind a chord.
A race turns the device of each human into the driving keys with `driver_keys` (`sim/driver_input`): `control<n>.ini` names the active device, `DeviceInput` carries the mouse stick, the joystick and its tuning.
Joysticks are read into a `JoystickState` by `platform/joystick` (winmm) or `app/sdl_joystick` (SDL).

## Data flow

How a race is built up, step by step, is in [architecture/race.md](architecture/race.md): Backdrop and view, Names, map and texts over the race, Presenters, Race picture, Split screen, Simulation, Track script, Pickups and weapons, Picture of the simulated race, Switches, Draw list files.

## Around a race

- **Demo:** `MenuFlow` counts the idle time of the main menu and starts `run_demo`, which takes its field from `demo_field` (`flow/field`). `RaceSetup::demo` makes it race mode 4 in the simulation (`RaceSim::is_demo`), so the race runners need no switch of their own.
- **Loading screen:** a race of the menus runs `sim::RaceIntro` (`sim/race_intro`) through `RaceLoopOptions::intro` inside `run_race_loop`, before the first logic step. The music of the race starts when it ends.
- **Cheats:** `flow/cheats` recognises the typed words. A race and the upgrade shop each keep their own, the simulation reads them where the original does.

## Sound

### Sound commands

The simulation never plays a sound.
`RaceSim::sound` (`audio::SoundLog`) is a list of the calls the original makes (`StartSound`, `StartSoundAt`, `UpdateSound`, `StopSound`: the start sign, motors with `EngineSound`, jolts, landings, splashes, bumps, laps, the finish, track script sounds).
It is off until somebody listens, so a recording at tolerance 0 and a run with the sound on are the same race (test `sim_sound_changes_nothing`).
Where a sound depends on the place in the view, the log asks `SoundLog::loudness` at the moment of the call (`RacePicture::loudness`, `GetLoudness` 0x00412bc0); the player does not know the view.
The sim steps the random generator where the original does, also for sounds that are not heard, and the same draw picks the sound: the bump sound (`PlayBumpSound` 0x00412320), the minutes left of an open-ended race (`Vehicles::OnStep` 0x00422df0) and the leader line.
The exception is the trap sound, whose draw in the original depends on whether a sound has finished playing.
The leader line is the end of `UpdateRanking` (0x004228c0): one second after a human has taken the lead, unless its rank had changed in the three seconds before.

### Player and mixer

`audio::SoundPlayer` plays the list as `PlayEffect` (0x0040caa0) does: the announcer lines 3200 to 3328 wait in a queue of four, engines 3033 to 3038 and the announcer have their own volume in a race, the effects play at full device volume in a race and at the volume of the settings outside of one.
`Mixer` follows the DirectSound device (`src/chaos/sound/direct.cpp`): 16 channels, a new sound takes the weakest channel with a priority not above its own, volume steps by `g_attenuation`, nothing below 5 percent.
`mix(int16_t*, frames)` is a plain function, so tests and recordings render sound without a device.

### Music

The music is `music/track<NN>.ogg` or `.wav` in the game folder (the original played the CD: track 10 in the menus, 11 for results, `MusicID % 1000 + 1` of `RCRacers.ini` in a race); a missing file is silence, a track repeats at its end.
`audio/cd_import` writes these files from a `.cue` image of the CD, `platform/cd_drive` (Windows) from a CD drive, real or emulated: track NN of the disc becomes `music/trackNN.wav`, a track that has a file stays, a half copied one is removed.
Switch: `-import-music <file.cue|cd>` (`cd` on Windows only).
Ogg Vorbis is decoded by `anvil::vorbis` (stb_vorbis inside, public domain or MIT).

### Volumes and unattended runs

The window path (`app/window_race`, `ui/menu_screen`) owns a `SoundSystem` and a `re::win32::AudioOutput` (anvil: DirectSound, so that Windows XP works) that pulls from it on its own thread.
The animation frames of the menus write their sound commands (5, 6, 8) when a different frame comes up; `MenuFlow` asks for the menu music and the sounds of the results page.
Volumes are `[sound]` in `funkflitzer.ini` (`master_volume`, `sfx_volume`, `engine_volume`, `voice_volume`, `music_volume`, 0 to 100, defaults 100, 100, 100, 100 and 70; `sound_volume` and `announcer_volume` of older releases are still read) and `-sound-volume`, `-engine-volume`, `-announcer-volume`, `-music-volume`.
Unattended runs (`-shot`, `-quit`, background mode) open no device; in background mode the mix is still pulled at the pace of the clock and thrown away.
Videos (`-record`, `-menu -record`) carry the effects, mixed per picture (`samples_due`), without music unless `-record-music`.

## Menus

The menus are in [architecture/menus.md](architecture/menus.md): Pages and drawing, Flow of a single race, Race field, Cup, Option pages, Controls page, Game pads, Race against a friend, Player files and car dialog, Turning car models, Comparing pages and intro film.

## Launcher

`re-funkflitzer-launcher.exe` (`launcher/`) is the launcher of [anvil](https://github.com/maluramichael/anvil) ("Big Box", its `docs/launcher.md` and `docs/launcher-ui.md`): window, widgets, ini handling, command line and test switches are anvil's,
this repository only declares what is particular to the game in `launcher/funkflitzer_launcher.cpp` and brings its pictures (`launcher/art/`: the title picture beside Play, the game's name, the spine of its case on the settings pages, and the icon).
It must sit in the folder of `funkflitzer.exe`; Play starts `funkflitzer.exe -menu` from there.
The pages are Game, Picture, Sound and Controls, the standard of anvil (`re/launcher/standard.h`). Developer switches have no control: `-set -<switch>=<value>` hands them to the game.

It keeps the file of the launcher before it: `funkflitzer.ini` of the data folder (`data_folder`, `engine/core/folders.h`: beside the program, else in the user folder), ANSI, `[display]` and `[sound]` read exactly like the engine does (`parse_settings`), and `[launcher]` with game folder (`-game`) and save folder (`-save`).
From Windows 10 1903 on, game and launcher work in UTF-8 (`app/utf8.manifest`), so folders with any letters work; a `funkflitzer.ini` that the setup wrote in the code page of the system is read as such and the launcher rewrites it (`engine/core/folders.h`).
Only changed values are written, everything else stays.
Developer switches given with `-set` are never remembered.
"Copy music from CD" copies the audio tracks of the game CD (drive, or the `.cue` chosen above the button) on a thread of its own, with a button to stop it.
Switches for runs without a mouse: `-game <dir>`, `-ini <file>`, `-set <id>=<value>`, `-save`, `-play` (starts the engine in background mode, waits and returns its exit code), `-tab <page or number>`, `-shot <file.png>`, `-quit [s]`, `-background`, `-size WxH`.
`tests/test_launcher.cpp` holds that every setting of the engine and every switch `app/main.cpp` reads for the menus has a control or a reason in `kNoControl`.

## Setup

`re-funkflitzer-setup.exe` (`setup/`, target `re-funkflitzer-setup`) is `anvil::setup` with what belongs to this game (`setup/setup.cpp`), built like the engine (v141_xp, static runtime, no admin rights).
It carries `funkflitzer.exe`, `re-funkflitzer-launcher.exe`, `LICENSE` and `NOTICE` as `RCDATA` and no game files, installs them per user to `%LOCALAPPDATA%\Programs\re-funkflitzer` with a Start menu shortcut to the launcher and an Apps entry, and writes the chosen game folder into `[launcher]` of `funkflitzer.ini` so the launcher starts ready to play.
The check of the game folder (`setup/game_check.*`, three non-empty files, no hash of the exe because the engine only reads data) is a static library that `tests/test_setup.cpp` runs too.
The silent modes, exit codes and test switches are in [installer.md](installer.md).

## Rules

- File data is untrusted input: every reader checks offsets and sizes against the bytes it has.
- Only `platform` and `app` include `windows.h` for windows and devices.
  `platform` is built on Windows only, except `pad` and `input.h`; on the Mac the window, the keys, the gamepads, the joysticks and the picture output come from SDL2 (`anvil::sdl` and `app/`: `main_sdl`, `sdl_input`, `sdl_gamepad`, `sdl_joystick`, `sdl_race`), and everything below `app`, the menus included, is the same code on both systems.
- `d3d9.dll` is loaded at run time, the exe starts without DirectX 9 and falls back to GDI.
- Background mode (`FUNKFLITZER_BACKGROUND=1` or `-background`): window off all screens, never activated, a change to borderless is only recorded, no settings file.
  The test program always runs in it.
- On macOS and Linux `fsin`, `fcos` and `fpatan` are the C library functions (`engine/sim/x87.h`), so only the 32 bit Windows build computes bit for bit like the original, and `tools/oracle_check.py` is a Windows check.
- Format, lint, AddressSanitizer and the leak check: `uv run --no-project python -I tools/check.py`.
- Git hooks are in `.githooks/`, switched on once per clone with `git config core.hooksPath .githooks` (also covers its worktrees).
  They refuse private data in files and commit texts and merge commits (`re-history`, false alarms go into `.re-allow`); before a push they also check format and the lint of the changed files (`tools/check.py` on Windows, `tools/check.sh` elsewhere).

## macOS (Apple Silicon, native arm64) and Linux

### Build and menus

`cmake -S . -B .local/build-mac && cmake --build .local/build-mac` with Apple clang and SDL2 (Homebrew `sdl2`); anvil comes with `ANVIL_SDL=ON`.
The Windows build (Visual Studio 2022, v141_xp, Win32) is unchanged.
`.local/build-mac/app/funkflitzer` started without arguments (or with `-menu`) opens the main menu; the menus, the cup, the option pages and the players are the code of `engine/ui`, the same as on Windows.

### Input and game pads

`app/sdl_input` turns the SDL events into the `WindowInput` the menus take, `app/sdl_race` runs the races, on Windows `app/window_race`.
The race itself is on every system `run_race_loop` (`app/race_loop`), without a system header: a logic step every 16 ms, the pictures between them, the F10 menu, Esc leaves, the finish stays for two seconds. A demo race (`RaceSetup::demo`, [rules](original.md#the-demo-race)) has neither, any key ends it.
It sees the window only through `RaceWindow`, so `tests/test_race_loop.cpp` runs it without one; `Win32RaceWindow` (`app/window_race`) and `SdlRaceWindow` (`app/sdl_race`) are the two real ones.
The gamepads are read by anvil (`re/gamepad.h`: XInput on Windows, `SDL_GameController` with `app/sdl_gamepad`, plugged in at any time) and laid out by `platform/pad`, the same on every system: the first pad drives player 1 and works the menus, the second drives player 2, none with `-original` or without the focus.
`app/sdl_joystick` reads the joysticks and wheels a player can drive with through the bindings ([menus](architecture/menus.md#joysticks-and-wheels)).

### Files and switches

Settings, players and bound keys go into `funkflitzer.ini` and `save/` of the data folder (`data_folder`): next to the program, else in the user folder; an `.app` keeps them in `~/Library/Application Support/funkflitzer`.
`-track <name>` (with `-cars 1..4`, `-laps n`, `-aionly`) races at once without menus (arrows or W A S D, Space fires, Esc quits).
Option+Enter switches full screen.
The menus open a window of the size in `[display]` of `funkflitzer.ini` (1920 x 1080 by default), unattended runs one of the largest whole multiple of 800 x 600 that fits.

### Linux, logs and tests

Linux builds the same program and the launcher from the same sources; its log is `funkflitzer.log` in the data folder.
The game folder follows the rule of both programs (`find_game_folder`, `engine/core/folders.h`): `-game` or `-data <dir>`, else the folder of the program if it has `Data/main.rbx`, else the current folder, else `game` of `[launcher]` in `funkflitzer.ini`, else (not on Windows) `~/Games/funk-flitzer`; the Mac holds the data files only (no `RCRacers.exe`).
The log is `~/Library/Logs/funkflitzer.log`.
Tests: `.local/build-mac/tests/funkflitzer_test <game folder>` (without the window, launcher and setup tests of Windows).
For unattended runs `-background` with `-press <list>` (control ids, key names, `text:<name>`) drives the menus and `-shot <file.bmp>` writes the last picture.

### Sound and what is missing

The sound of the race is the same as on Windows (`audio::SoundSystem`, pulled by `re::sdl::AudioOutput`, volumes from `[sound]` in `funkflitzer.ini` next to the program, `-background` opens no device, the mix runs on silently).
When the intro film stops, both programs log `film sound: <s> given, <s> mixed, peak <n>`, so `-menu -original -background` shows whether the film is heard; the same holds on Windows, where `-seconds <n>` ends the hidden run (`tests/test_film_sound.cpp` starts both programs).
## Where things are

| I want to | Look at |
|---|---|
| add a command line switch | `app/main.cpp`, `parse` and `apply` (Windows), `app/main_sdl.cpp`, `parse` (Mac and Linux) |
| change the keys of the Mac race | `engine/sim/driver_input.cpp`, `driver_keys` for Windows and SDL (`Vehicle::on_input` takes the held keys) |
| change the layout of the gamepad | `engine/platform/pad.cpp` (Windows and Mac) |
| add a setting | `engine/core/settings.h`, then `known_values` and `apply` in `settings.cpp` |
| read another file format | `engine/data/` |
| change window modes | `engine/platform/window.h`, the window itself is `re::win32::Window` of anvil |
| add or change a menu screen | `engine/ui/`, one file per screen, then `screens.cpp` and `menu_flow.cpp` |
| change how a race of the menus is set up or scored | `engine/sim/race_runner.cpp` (`options_for`, `result_of`) |
| change how models are drawn | `engine/gfx/model_draw.cpp`, rasterizer in `engine/gfx/surface.cpp` |
| change how a vehicle drives | `engine/sim/vehicle_physics.cpp`, driving decisions in `vehicle.cpp`, walls in `vehicle_collision.cpp` |
| change the race rules or start | `engine/sim/race_sim.cpp` |
| add a test | `tests/test_<module>.cpp`, `RE_TEST(name)` or `RE_TEST_DATA(name)` |
