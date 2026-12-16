# Architecture

This repository has two ways to the same game. `src/` is the matching decompilation: C++ that Visual C++ 6.0 compiles to the same machine code as the original `RCRacers.exe`, checked function by function with `tools/check.py`. `engine/`, `app/` and `tests/` are an own engine in modern C++17 that reads the data files of an installed copy of the game and takes the game's rules from `src/`, rewritten for readability. The engine never compiles files from `src/`, loads no code from the original executable and uses no original DLLs.

The engine is at an early stage: it reads every file format of the game and draws the race picture (backdrop, models, sprites, depth) at any window size. The first part of the simulation is ported: computer-driven buggies drive a track on their own (`engine/sim`). The pickup boxes and the six weapons run too, and the sound plays (below); mouse control does not.

## Layers

Dependencies point downwards only. No cycles.

```
app            command line, settings, main loop
  ui           menu pages, controls, text, the way through the menus (uses flow, platform input types, data)
  flow         what the menus decide: players, tracks, the race field, the race and its result
  platform     window, presenters (Direct3D 9, GDI), the sound device (waveOut)
  sim          the race simulation (uses world, gfx, data, audio for the command list, core; nothing below includes it)
  world        a track as the game sees it
    gfx        images, camera, software rasterizer, the race view
      audio    the mixer, the sound rules of the original, the music, the sound commands (no device; uses data, core)
      data     readers for the original file formats
        core   settings, background mode
          anvil  shared code of all re projects (log, test frame), fetched on a fixed tag
```

## Modules

| Folder | Responsibility | Depends on |
|---|---|---|
| `engine/core` | settings file, background mode | anvil |
| `engine/data` | resource blocks (`.rbx`), LZO1X, bitmap sets (`.bmx`), palettes (`.plx`) | core |
| `engine/gfx` | 32-bit images, BMP output, the track camera, the software rasterizer of the original (triangles, textures, lines, sprites with depth), model drawing, the race picture from a draw list, the view with zoom | data |
| `engine/world` | loading a track: backdrop, palette, depth image and track model | data |
| `engine/audio` | the software mixer (44100 Hz stereo, 16 channels like the original's DirectSound device), the volume rules and announcer queue of `soundfx.cpp`, the sound commands the simulation and the menus write, the sound bank (`sx_<n>.wav` from the track archive, `main.rbx`, `RCRacers.tbv`), the music files, `SoundSystem` that holds all of it | data, core, stb_vorbis |
| `engine/platform` | window (windowed, borderless, Alt+Enter), presenters, the sound device (`audio_device`, waveOut, no XAudio2 or WASAPI so that Windows XP works) | gfx, audio, core |
| `engine/sim` | the race simulation on a fixed logic step: random numbers, the route and its waypoints, the height grid, track parts, car types, the vehicle with its driving, collision and progress, the race clock and ranking, state dump and resync, the race picture from the simulation | world, gfx, data, audio (the command list only), core |
| `engine/flow` | the menu session: player list and files (`players`), tracks (`tracks`), the preferences read from `RCRacers.ini` (`prefs`), the race description and result with the interface to the race (`race_setup`), the field of a race (`field`), the rules of a cup (`cup`) | data |
| `engine/ui` | the original's GUI: pages, controls, the canvas they draw on, fonts and text, the screens (main menu, name, track, car, paint, results, the cup pages in `cup_screens`) and `MenuFlow`, the way from the main menu to a race and back | flow, data, platform, audio |
| `app` | `funkflitzer.exe` | everything |
| `tests` | `funkflitzer_test.exe`, runs without game data (data cases are skipped) | everything |

## Data flow

`<track>.rbx` in the game's `Data` folder is a resource block. `track.bmx` in it is one 8-bit frame of 2400 x 1800 pixels, LZO-packed, and `track.plx` its palette. `world/track` loads both, `gfx/view` cuts the part around the view centre at the window size (zoom 1 is one backdrop pixel per screen pixel) and converts it to 32 bit. The presenter shows the finished image 1:1: Direct3D 9 when available, GDI otherwise. Both give the same pixels.

The race picture is drawn in 8 bit like the original: `gfx/race_scene` copies the backdrop and its depth image (`track.zbx`, 16 bit per pixel) into a `Surface`, then draws the calls of a draw list in order. `gfx/camera` takes the camera the backdrop was rendered from out of `track.mod` and projects world points onto backdrop pixels with a depth in the same units as `track.zbx`; `gfx/model_draw` turns, places and projects the vertices of a model part and hands the triangles to `gfx/surface`, the rasterizer ported from the original with the same integer stepping. A model behind a bridge or a pipe fails the depth test against the backdrop's depth and stays hidden. The finished 8-bit picture then goes through `gfx/view` like the plain backdrop.

The simulation (`engine/sim`) reads `RCRacers.ini`, `<track>.rbx` (`track.mod`, `track.grd`), `<track>.cs` and `main.rbx` once in `RaceSim::load` and then only runs `RaceSim::step`. Names, formulas and the order of every update follow `src/` with the address of the original function in a comment. It computes bit for bit like the original, which runs the x87 with control word 0x27f: a value the machine code keeps in a register is a `double` here, a value it stores is rounded to float (`F()`), float-to-int conversions round to nearest (`x87::ftol`, the original `__ftol` is a bare `fistp`), and `fsin`, `fcos` and `fpatan` run as x87 instructions (`sim/x87.cpp`). A step is 16 ms of race time, as in the original (62.5 steps a second). It moves the clock, updates the vehicles in index order (vehicle i sees the already updated vehicles below it, vehicle collisions included), runs the start sign and ranks the vehicles. Random numbers are stepped at every place the original steps them, the sounds of a human driver included, so the random state stays the same. A vehicle can be a human driver (vehicle 0 with `-human`, any place of the grid from the menus; keys from `control1.ini` through `data/controls`, applied once per frame before the steps like the original's message 0x1001) or the computer driver in the human car (`-autopilot`); the race ends when every vehicle has finished and the end delay has run out (`RaceSim::is_over`). The track script (`sim/script_vm`, `script_objects`, `script_functions`, `vehicle_script`) runs the start code in `RaceSim::load`, the tasks of the parts the vehicles touch and the values of vehicles, parts, props, sprites and sounds in the same order as the original, one frame later than the vehicles of the same step because a recorded frame already holds its script. Props and sprites only keep their values, the sound calls go into the sound command list (below), a script that leaves the known instructions stops (`ScriptVm::fault`). `AddPickup` of the script puts a box on the track (`sim/pickups`: `Pickups`, `PickupSlot`, `TrackAssets`, `SimModel`); a vehicle that touches a box takes its type into `Vehicle::pickup`, and `PickupSlot::use` starts the weapon when the computer driver (or the human fire key) asks for it (`sim/weapons`: rocket, bomb, oil, turbo, bubble, octopus, in `WeaponList`). Each weapon and box owns one of the 32 `SimModel` slots of `RaceSim::models`, the picture draws them after the original `VModel::Draw`. The original steps the random numbers of its drawing too (the flicker of a bubble in `Vehicle::OnDraw`, the splash of oil and the arcs of the octopus in `WeaponList::Draw`), and it draws once per rendered frame, not once per step; `RaceSim::Gap` says how many draw passes and flicker draws follow a step (`-resync` takes them from the counters of the trace; without a trace one pass per step). Not simulated: whether a vehicle is inside the view (bit 1 of the flags that `Vehicles::Prepare` sets from the camera, which decides whether the flicker draws a number), the sounds of the traps and skids of a human driver, the cheats of `g_cheats`. `sim/race_picture` follows the player (`RaceSim::player`) like the original (`SetView`) and builds the draw calls of the vehicles from their state for the same race scene as above. Left out: mouse control, the sounds of the weapons, the lightning arcs of the octopus, the smoke of the rocket and the trails (lines and billboards of the weapons, drawing only). Switches: `-race FROGPOND -aionly` shows a race in a window, `-count <n>` sets the number of vehicles, `-laps <n>` the laps, `-simdump <file> -steps <n>` writes the state of every step as text, `-frames <dir> -every <n>` saves the race picture, `-showcase-record <file.mp4>` (also `-record`) renders the race offscreen in 1920x1080 into a video, `-resync <trace>` replays a recorded run step by step from the recorded state (`-tol`, default 0.001; `-free [-from <n>]` loads the state once and runs freely; `-nocollect` leaves the pickups lying, for traces recorded with `PickupSlot::Collect` cut off; `-inject <record>:<vehicle>:<type>,...` gives a vehicle a pickup like the trace of the original did; `-frames` takes `-inject <step>:<vehicle>:<type>` too, for pictures of the weapons), `-fncheck <calls> -fn <hex>` checks one function against its recorded calls, `-seed <hex>` sets the random state at the start.

A draw list is plain text (format in `gfx/race_scene.h`). `funkflitzer -scene <list>` shows one, `-oracle <dir>` compares the engine's picture with a dump of the original game's screen and depth taken at the same moment, pixel by pixel.

## Sound

The simulation never plays a sound. `RaceSim::sound` (`audio::SoundLog`) is a list of the calls the original makes (`StartSound`, `StartSoundAt`, `UpdateSound`, `StopSound`: the start sign, motors with `EngineSound`, jolts, landings, splashes, bumps, laps, the finish, track script sounds), and it is off until somebody listens, so a recording at tolerance 0 and a run with the sound on are the same race (test `sim_sound_changes_nothing`). Where a sound depends on the place in the view, the log asks `SoundLog::loudness` at the moment of the call (`RacePicture::loudness`, `GetLoudness` 0x00412bc0); the player does not know the view. The sim steps the random generator only where the original does, so the choices the original makes with a draw the engine cannot repeat (which bump sound, the leader sound in `UpdateRanking`, the minute sounds of an open-ended race) use the frame counter instead.

`audio::SoundPlayer` plays the list as `PlayEffect` (0x0040caa0) does: the announcer lines 3200 to 3328 wait in a queue of four, engines 3033 to 3038 and the announcer have their own volume in a race, the effects play at full device volume in a race and at the volume of the settings outside of one. `Mixer` follows the DirectSound device (`src/chaos/sound/direct.cpp`): 16 channels, a new sound takes the weakest channel with a priority not above its own, volume steps by `g_attenuation`, nothing below 5 percent. `mix(int16_t*, frames)` is a plain function, so tests and recordings render sound without a device. The music is `music/track<NN>.ogg` or `.wav` in the game folder (the original played the CD: track 10 in the menus, 11 for results, `MusicID % 1000 + 1` of `RCRacers.ini` in a race); a missing file is silence, a track repeats at its end. Ogg Vorbis comes from `third_party/stb_vorbis` (unchanged, public domain or MIT).

The window path (`app/window_race`, `ui/menu_screen`) owns a `SoundSystem` and an `AudioDevice` that pulls from it on its own thread. The animation frames of the menus write their sound commands (5, 6, 8) when a different frame comes up; `MenuFlow` asks for the menu music and the sounds of the results page. Volumes are `[sound]` in `funkflitzer.ini` (`sound_volume`, `engine_volume`, `announcer_volume`, `music_volume`, 0 to 100, defaults 100, 100, 100 and 70) and `-sound-volume`, `-engine-volume`, `-announcer-volume`, `-music-volume`. Unattended runs (`-shot`, `-quit`, background mode) open no device. Videos (`-record`, `-menu -record`) carry the effects, mixed per picture (`samples_due`), without music unless `-record-music`.

## Menus

The menus follow the original's GUI. A page (`.tbi` in `RCRacers.tbv`) is a list of controls with a rectangle and a run of frames of an animation (`.tba`, bitmaps in `.tbb`, palette `.pal`); `data/tbpage` and `data/tbanim` read them, `ui/page` runs them like `TBIButton` (draw in id order, input in descending id order, flags and control types as in `src/chaos/gui`). Pages draw into an 8-bit `Canvas` at the page's own size (800 x 600 for the main menu); `ui/menu_screen` shows it centred in the window through `gfx/letterbox` (one factor for both axes, whole numbers where they keep three quarters of the size, never rounded up because the pages have buttons at their edges; around the page the page itself averaged to 32 x 24, stretched and darkened, or black with `borders = black` / `-borders black`), with the pointer mapped back. Each screen is one `Menu` subclass in its own file with the handlers of the original (`OnMainMenu`, `OnTrackSelect`, ...), named with the address of the original function. Fonts are the 1-bit `.tbf` files (`data/tbfont`, `ui/text`).

`MenuFlow` is the original's `GoOn` and `GoBack`: a screen puts a `Request` and the flow opens the next page. The path of a single race is main menu, name (`enter_name`), track, car, paint, race, results, main menu. A race is described by `RaceSetup` and answered by `RaceResult` (`flow/race_setup.h`); `RaceRunner` is the one interface to the simulation: `sim/race_runner` turns the field into `SimOptions` (one `SimDriver` per car, in grid order, the player on any place) and the places back into a `RaceResult`; `SimRaceRunner` plays a race without a window, `app/window_race` in the window with the keys of `control1.ini`, and `app/flow_record` records the whole way into a video, clicking the controls like a player. `StubRaceRunner` returns a plausible result for tests of the menus alone. `flow/field` puts the cars of a race together like `ShowTrackSelection`.

A cup ("Streckenrennen", mode 1) goes sign-in (`circ_signin`), the question whether a cup under way goes on (`cont_circuit`), the cup kind (`circuit_sel`), car and paint, then on every track the upgrade shop (`upgrade`), the ranking (`NextRace`), the qualifying of the player's group, its list, the heat and its list (`heat_results`), and at the end the final list and the rostrum (`circuit_results`). `flow/cup` is `Players` of `src/sim/players.cpp` on `PlayerFile::cup`: sixteen players, groups of four, the qualifying at 6/10 of the laps, points and prizes by place, lap times from `EASY<name>`/`HARD<name>` of `RCRacers.ini` for the groups nobody watches. The cup is saved with the player after every step, so a cup can be left and continued. The menus draw their random numbers from the session's generator, not the original's `g_random`; the cars of the sign-in and the scroll bars of the lists are left out, and a player cannot be deleted yet. `funkflitzer -menu -cup -record <mp4>` plays a whole amateur cup into a video. Player files are read and written in the original format (`data/playerfile`, an unchanged file is written back byte for byte); new players are only written into the folder given with `-save`.

Pages are compared with the original pixel by pixel: `funkflitzer -menushot <page>[:<id>=<frame>,...][,steps=<n>] -out <bmp>` renders a page offscreen and writes the 8-bit indices next to the image; `tools/menucmp.py` compares them with the index buffer the original draws, so palette dithering of window screenshots does not matter. Animated controls depend on time in the original, so the frame of those is given in the page argument. `funkflitzer -menu [-skipintro] [-save <dir>]` runs the whole flow in the window. The intro films are not part of the engine, the setting `skip_intro` (on by default) and `-skipintro` only document that.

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
| add or change a menu screen | `engine/ui/`, one file per screen, then `screens.cpp` and `menu_flow.cpp` |
| change how a race of the menus is set up or scored | `engine/sim/race_runner.cpp` (`options_for`, `result_of`) |
| change how models are drawn | `engine/gfx/model_draw.cpp`, rasterizer in `engine/gfx/surface.cpp` |
| change how a vehicle drives | `engine/sim/vehicle_physics.cpp`, driving decisions in `vehicle.cpp`, walls in `vehicle_collision.cpp` |
| change the race rules or start | `engine/sim/race_sim.cpp` |
| add a test | `tests/test_<module>.cpp`, `RE_TEST(name)` or `RE_TEST_DATA(name)` |
