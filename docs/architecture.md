# Architecture

This repository has two ways to the same game.
`src/` is the matching decompilation: C++ that Visual C++ 6.0 compiles to the same machine code as the original `RCRacers.exe`, checked function by function with `tools/matching.py` (`tools/check.py` checks the engine).
`engine/`, `app/` and `tests/` are an own engine in modern C++17 that reads the data files of an installed copy of the game and takes the game's rules from `src/`, rewritten for readability.
The engine never compiles files from `src/`, loads no code from the original executable and uses no original DLLs.

The engine reads every file format of the game and draws the race picture (backdrop, models, sprites, depth) at any window size.
The simulation (`engine/sim`), the pickup boxes, the six weapons and the sound run, and so does the whole circuit mode (`flow/cup`).
Mouse and joystick driving are missing.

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

Three includes go against this order and are meant:

- `engine/sim/race_runner.h` includes `flow/race_setup.h`, it implements `RaceRunner`.
- `engine/sim/driver_input.h` includes `platform/pad.h`, which is portable and has no system header.
- `engine/data/avi.h` includes `gfx/image.h`.

## Modules

| Folder | Responsibility | Depends on |
|---|---|---|
| `engine/core` | settings file, background mode | anvil |
| `engine/data` | resource blocks (`.rbx`), LZO1X, bitmap sets (`.bmx`), palettes (`.plx`), the intro film (`avi`: RIFF AVI, Cinepak decoder, PCM sound; fills a `gfx/image.h` Image, header only) | anvil, gfx (`image.h`) |
| `engine/gfx` | 32-bit images, BMP output, the track camera, the software rasterizer of the original (triangles, textures, lines, sprites with depth), model drawing, the race picture from a draw list, the view with zoom, text over the picture with the game's own fonts (`hud`) | data |
| `engine/world` | loading a track: backdrop, palette, depth image and track model | data |
| `engine/audio` | the software mixer (44100 Hz stereo, 16 channels like the original's DirectSound device), the volume rules and announcer queue of `soundfx.cpp`, the sound commands the simulation and the menus write, the sound bank (`sx_<n>.wav` from the track archive, `main.rbx`, `RCRacers.tbv`), the music files, `SoundSystem` that holds all of it | data, core, stb_vorbis |
| `engine/platform` | window (windowed, borderless, Alt+Enter), presenters, the sound device (`audio_device`, waveOut, no XAudio2 or WASAPI so that Windows XP works), the XInput gamepad; portable, without any system header: `input.h`, the input of one frame, and `pad`, the layout of a gamepad | gfx, audio, data, core |
| `engine/sim` | the race simulation on a fixed logic step: random numbers, the route and its waypoints, the height grid, track parts, car types, the vehicle with its driving, collision and progress, the race clock and ranking, state dump and resync, the race picture from the simulation | world, gfx, data, audio (the command list only), flow (`race_setup.h`), platform (`pad.h`) |
| `engine/flow` | the menu session: player list and files (`players`), tracks (`tracks`), the preferences read from `RCRacers.ini` (`prefs`), the race description and result with the interface to the race (`race_setup`), the field of a race (`field`), the rules of a cup (`cup`) | data |
| `engine/ui` | the original's GUI: pages, controls, the canvas they draw on, fonts and text, the screens (main menu, name, track, car, paint, results, the cup pages in `cup_screens`) and `MenuFlow`, the way from the main menu to a race and back; `intro` the logos before the main menu when the intro is not skipped, after which `MenuScreen` plays `Intro.avi` (`data/avi`) | flow, data, gfx, platform, audio, core |
| `app` | `funkflitzer.exe` (Windows, `main.cpp`) and `funkflitzer` (macOS arm64 and Linux, `main_sdl.cpp`) | everything |
| `launcher` | `funkflitzer-launcher.exe` and its controls (`funk_launcher`, below) | anvil launcher, core (settings), data (controls), platform (CD music) |
| `setup` | `re-funkflitzer-setup.exe`, the installer (below) | anvil (background mode) |
| `tests` | `funkflitzer_test.exe`, runs without game data (data cases are skipped) | everything |

## Data flow

### Backdrop and view

`<track>.rbx` in the game's `Data` folder is a resource block.
`track.bmx` in it is one 8-bit frame of 2400 x 1800 pixels, LZO-packed, and `track.plx` its palette.
`world/track` loads both, `gfx/view` cuts the part around the view centre at the window size (zoom 1 is one backdrop pixel per screen pixel) and converts it to 32 bit.
In a race `race_view` (`gfx/view`) sizes the race picture: the original's 800 x 600 enlarged by the factor of the menu pages (`fit_scale`: whole numbers where they keep three quarters of the size) times the zoom setting, so the cars keep the original's size on screen and a bigger or wider window has somewhat more around them (2576 x 1378: 1288 x 689 at factor 2).
Original mode shows exactly 800 x 600 with black bars.

### Names, map and texts over the race

`sim/race_hud` draws the drivers' names next to the cars (`Vehicles::DrawNames`, option `showNames`) and the track map (`Vehicles::DrawMap` 0x00422370, option `showMap`): the track's `map.bmx` (the backdrop as 128 x 96, drawn stippled) at the bottom right of the view with a 5 x 5 dot per car in its colour; `RacePicture::render` draws it, so the window, the Mac and the videos have it.
The texts over the race (names, lap and place, time) are `draw_race_hud`; the window, the Mac and the videos (`app/video_race_picture.h`) draw them on top.

### Presenters

The presenter (Direct3D 9 when available, GDI otherwise) shows menu pages, finished 32-bit images, 1:1.
The race view goes to it as the 8-bit picture (`draw_view`): `gfx/view` computes which picture column and row every window column and row shows (`ViewMap`), Direct3D 9 uploads the picture, that map and the palette and a pixel shader (`platform/view_ps.hlsl`, ps_2_0, compiled into `view_ps.h`) looks the colours up.
GDI, and cards without pixel shader 2.0 or textures of any size, do the same in software (`render_view`).
All ways give the same pixels, checked by `presenter_view_equals_software`.

### Race picture

The race picture is drawn in 8 bit like the original: `gfx/race_scene` copies the backdrop and its depth image (`track.zbx`, 16 bit per pixel) into a `Surface`, then draws the calls of a draw list in order.
`gfx/camera` takes the camera the backdrop was rendered from out of `track.mod` and projects world points onto backdrop pixels with a depth in the same units as `track.zbx`; `gfx/model_draw` turns, places and projects the vertices of a model part and hands the triangles to `gfx/surface`, the rasterizer ported from the original with the same integer stepping.
A model behind a bridge or a pipe fails the depth test against the backdrop's depth and stays hidden.
The finished 8-bit picture then goes through `gfx/view` like the plain backdrop.

### Split screen

`sim/race_picture` makes the draw list of a race and holds its views: one over the whole picture, or two halves side by side when two people race (`AssignViews` 0x00412e30, `SelectView` 0x00412f20).
Each view follows its own car, and `flip_view` (`flipView` of the page before the race, on by default) puts player 1 on the right.
As in the original, name, lap, place and the names next to the cars are drawn per view, with the status text at the outer edge of the half.
A player alone has it at the right edge too, and at the left one with `flipView` 0: `Vehicles::DrawStatus` 0x00421df0 takes the side from the lowest bit of the vehicle index and `flipView` turns it round.
A recording of the original (one player, a race of a cup) shows it at the right, in the first car colour (cyan).
The weapon a car carries stands beside the name, towards the middle of the view, as a picture of 32 x 32 (`PickupSlot::GetIcon` 0x004168c0: `<name>I.bmx` of the track, its frame counted by `Pickups::frame`), from two shots on with their number in a black box.
The line in the middle, the start sign, the time and the map are there once, over both halves (`FinishView` 0x00413090, `Vehicles::DrawOverlay` 0x00422530).
The turning pictures above a view (`finish.mod` with the place, `lap.mod` with the lap, `arrow.mod` for a player who has reached no waypoint for 180 steps) belong to the vehicle (`sim/vehicle_picture`, from `Finish` 0x0041deb0, `CountLap` 0x0041e2b0 and `OnStep` 0x0041e9f0) and are drawn only in its own view (`Vehicles::Prepare` 0x00421ac0).
Like the start sign they take their next pose every fourth step.
`sim/race_hud` writes the texts (`draw_race_texts`).
The window on Windows, the one on the Mac and the video all use these two.
The original can also show three and four views, the engine cannot.

### Simulation

The simulation (`engine/sim`) reads `RCRacers.ini`, `<track>.rbx` (`track.mod`, `track.grd`), `<track>.cs` and `main.rbx` once in `RaceSim::load` and then only runs `RaceSim::step`.
Names, formulas and the order of every update follow `src/` with the address of the original function in a comment.
It computes bit for bit like the original, which runs the x87 with control word 0x27f: a value the machine code keeps in a register is a `double` here, a value it stores is rounded to float (`F()`), float-to-int conversions round to nearest (`x87::ftol`, the original `__ftol` is a bare `fistp`), and `fsin`, `fcos` and `fpatan` run as x87 instructions (`sim/x87.cpp`).
A step is 16 ms of race time, as in the original (62.5 steps a second).
It moves the clock, updates the vehicles in index order (vehicle i sees the already updated vehicles below it, vehicle collisions included), runs the start sign and ranks the vehicles.
Random numbers are stepped at every place the original steps them, the sounds of a human driver included, so the random state stays the same.
A vehicle can be a human driver (vehicle 0 with `-human`, any place of the grid from the menus; keys from `control1.ini` through `data/controls`, applied once per frame before the steps like the original's message 0x1001) or the computer driver in the human car (`-autopilot`); the race ends when every vehicle has finished and the end delay has run out (`RaceSim::is_over`).

### Track script

The track script (`sim/script_vm`, `script_objects`, `script_functions`, `vehicle_script`) runs the start code in `RaceSim::load`, the tasks of the parts the vehicles touch and the values of vehicles, parts, props, sprites and sounds in the same order as the original, one frame later than the vehicles of the same step because a recorded frame already holds its script.
Props and sprites only keep their values, the sound calls go into the sound command list (below), a script that leaves the known instructions stops (`ScriptVm::fault`).

### Pickups and weapons

`AddPickup` of the script puts a box on the track (`sim/pickups`: `Pickups`, `PickupSlot`, `TrackAssets`, `SimModel`); a vehicle that touches a box takes its type into `Vehicle::pickup`, and `PickupSlot::use` starts the weapon when the computer driver (or the human fire key) asks for it (`sim/weapons`: rocket, bomb, oil, turbo, bubble, octopus, in `WeaponList`).
Each weapon and box owns one of the 32 `SimModel` slots of `RaceSim::models`, the picture draws them after the original `VModel::Draw`.
The original steps the random numbers of its drawing too (the flicker of a bubble in `Vehicle::OnDraw`, the splash of oil and the arcs of the octopus in `WeaponList::Draw`), and it draws once per rendered frame, not once per step; `RaceSim::Gap` says how many draw passes and flicker draws follow a step (`-resync` takes them from the counters of the trace; without a trace one pass per step).
Not simulated: whether a vehicle is inside the view (bit 1 of the flags that `Vehicles::Prepare` sets from the camera, which decides whether the flicker draws a number), the cheats of `g_cheats`.

### Picture of the simulated race

`sim/race_picture` follows the player (`RaceSim::player`) like the original (`SetView`) and builds the draw calls of the vehicles from their state for the same race scene as above.
It also draws what `Vehicle::OnDraw` and `WeaponList::Draw` add (wheel dust, splash, the trail and target marker of a rocket, the lightning of the octopus, sparks); weapons and boxes play their sounds.
The race in the window draws as many pictures as the machine and the monitor allow: each one blends the positions of the last two steps (`sim/blend.h`) and puts the current ones back, so the simulation never sees a blended value; `-original` shows the steps only.
The log names the number of pictures of a race.
Drawing the 8-bit picture in software is the largest part of a picture, not the step.
Left out: mouse and joystick driving.

### Switches

- `-race FROGPOND -aionly` shows a race in a window.
- `-count <n>` sets the number of vehicles, `-laps <n>` the laps.
- `-simdump <file> -steps <n>` writes the state of every step as text.
- `-frames <dir> -every <n>` saves the race picture.
- `-showcase-record <file.mp4>` (also `-record`) renders the race offscreen in 1920x1080 into a video.
- `-resync <trace>` replays a recorded run step by step from the recorded state (`-tol`, default 0.001).
  `-free [-from <n>]` loads the state once and runs freely.
  `-nocollect` leaves the pickups lying, for traces recorded with `PickupSlot::Collect` cut off.
  `-inject <record>:<vehicle>:<type>,...` gives a vehicle a pickup like the trace of the original did.
  `-frames` takes `-inject <step>:<vehicle>:<type>` too, for pictures of the weapons.
- `-fncheck <calls> -fn <hex>` checks one function against its recorded calls.
- `-seed <hex>` sets the random state at the start.

### Draw list files

A draw list is plain text (format in `gfx/race_scene.h`).
`funkflitzer -scene <list>` shows one, `-oracle <dir>` compares the engine's picture with a dump of the original game's screen and depth taken at the same moment, pixel by pixel.

## Sound

### Sound commands

The simulation never plays a sound.
`RaceSim::sound` (`audio::SoundLog`) is a list of the calls the original makes (`StartSound`, `StartSoundAt`, `UpdateSound`, `StopSound`: the start sign, motors with `EngineSound`, jolts, landings, splashes, bumps, laps, the finish, track script sounds).
It is off until somebody listens, so a recording at tolerance 0 and a run with the sound on are the same race (test `sim_sound_changes_nothing`).
Where a sound depends on the place in the view, the log asks `SoundLog::loudness` at the moment of the call (`RacePicture::loudness`, `GetLoudness` 0x00412bc0); the player does not know the view.
The sim steps the random generator only where the original does, so the choices the original makes with a draw the engine cannot repeat (which bump sound, the minute sounds of an open-ended race) use the frame counter instead.
The leader sound of `UpdateRanking` (0x004228c0, one second after a human takes the lead) is not played at all.

### Player and mixer

`audio::SoundPlayer` plays the list as `PlayEffect` (0x0040caa0) does: the announcer lines 3200 to 3328 wait in a queue of four, engines 3033 to 3038 and the announcer have their own volume in a race, the effects play at full device volume in a race and at the volume of the settings outside of one.
`Mixer` follows the DirectSound device (`src/chaos/sound/direct.cpp`): 16 channels, a new sound takes the weakest channel with a priority not above its own, volume steps by `g_attenuation`, nothing below 5 percent.
`mix(int16_t*, frames)` is a plain function, so tests and recordings render sound without a device.

### Music

The music is `music/track<NN>.ogg` or `.wav` in the game folder (the original played the CD: track 10 in the menus, 11 for results, `MusicID % 1000 + 1` of `RCRacers.ini` in a race); a missing file is silence, a track repeats at its end.
`audio/cd_import` writes these files from a `.cue` image of the CD, `platform/cd_drive` (Windows) from a CD drive, real or emulated: track NN of the disc becomes `music/trackNN.wav`, a track that has a file stays, a half copied one is removed.
Switch: `-import-music <file.cue|cd>` (`cd` on Windows only).
Ogg Vorbis comes from `third_party/stb_vorbis` (unchanged, public domain or MIT).

### Volumes and unattended runs

The window path (`app/window_race`, `ui/menu_screen`) owns a `SoundSystem` and an `AudioDevice` that pulls from it on its own thread.
The animation frames of the menus write their sound commands (5, 6, 8) when a different frame comes up; `MenuFlow` asks for the menu music and the sounds of the results page.
Volumes are `[sound]` in `funkflitzer.ini` (`sound_volume`, `engine_volume`, `announcer_volume`, `music_volume`, 0 to 100, defaults 100, 100, 100 and 70) and `-sound-volume`, `-engine-volume`, `-announcer-volume`, `-music-volume`.
Unattended runs (`-shot`, `-quit`, background mode) open no device; in background mode the mix is still pulled at the pace of the clock and thrown away.
Videos (`-record`, `-menu -record`) carry the effects, mixed per picture (`samples_due`), without music unless `-record-music`.

## Menus

### Pages and drawing

The menus follow the original's GUI.
A page (`.tbi` in `RCRacers.tbv`) is a list of controls with a rectangle and a run of frames of an animation (`.tba`, bitmaps in `.tbb`, palette `.pal`); `data/tbpage` and `data/tbanim` read them, `ui/page` runs them like `TBIButton` (draw in id order, input in descending id order, flags and control types as in `src/chaos/gui`).
Pages draw into an 8-bit `Canvas` at the page's own size (800 x 600 for the main menu); `ui/menu_screen` shows it centred in the window through `gfx/letterbox` (one factor for both axes, whole numbers where they keep three quarters of the size, never rounded up because the pages have buttons at their edges.
Around the page the page itself averaged to 32 x 24, stretched and darkened, or black with `borders = black` / `-borders black`).
The pointer is mapped back by `to_picture`, the rule `letterbox` draws with too: the page pixel under the middle of the window pixel.
Each screen is one `Menu` subclass in its own file with the handlers of the original (`OnMainMenu`, `OnTrackSelect`, ...), named with the address of the original function.
Fonts are the 1-bit `.tbf` files (`data/tbfont`, `ui/text`).

### Flow of a single race

`MenuFlow` is the original's `GoOn` and `GoBack`: a screen puts a `Request` and the flow opens the next page.
The path of a single race is main menu, name (`enter_name`), track, car, paint, race, results, main menu.
A race is described by `RaceSetup` and answered by `RaceResult` (`flow/race_setup.h`).
`RaceRunner` is the one interface to the simulation: `sim/race_runner` turns the field into `SimOptions` (one `SimDriver` per car, in the same order) and the places back into a `RaceResult`.
`SimRaceRunner` plays a race without a window, `app/window_race` in the window with the keys of `control1.ini`, and `app/flow_record` records the whole way into a video, clicking the controls like a player.
`StubRaceRunner` returns a plausible result for tests of the menus alone.

### Race field

`flow/field` puts the cars of a race together like `ShowTrackSelection` (0x00430030), `CupRules::race` those of a cup like `Players::SetupViews` (0x00427d30).
The computer cars of a single race are drawn at random, except in an easy race with all car types: there the ones whose upgrades are closest to those of player 1 drive (`CompareOpponents` 0x00430260), always the same for the same upgrades.
In both the players come first, player 1 always with index 0, then the computer cars.
The index is that of the vehicle in the simulation and decides its colour (`g_vehicleColors` 0x0046a208) and the side of its status text.
The place on the grid is a value of its own, `RacerEntry::grid` (`View::m_number`), and only says where the car starts and which car the track script means (`Track::SetValue` 0x0041b640).

### Cup

A cup ("Streckenrennen", mode 1) goes sign-in (`circ_signin`), the question whether a cup under way goes on (`cont_circuit`), the cup kind (`circuit_sel`), car and paint.
Then on every track come the upgrade shop (`upgrade`), the ranking (`NextRace`), the qualifying of the player's group, its list, the heat and its list (`heat_results`).
At the end come the final list and the rostrum (`circuit_results`).
`flow/cup` is `Players` of `src/sim/players.cpp` on `PlayerFile::cup`: sixteen players, groups of four, the qualifying at 6/10 of the laps, points and prizes by place, lap times from `EASY<name>`/`HARD<name>` of `RCRacers.ini` for the groups nobody watches.
The cup is saved with the player after every step, so a cup can be left and continued.
The menus draw their random numbers from the session's generator, not the original's `g_random`.
A player can be deleted at the sign-in (`delete_player.tbi`, `DeletePlayer` in `ui/cup_screens`, 0x42e260); a file of the game folder stays, the engine never writes there.
`funkflitzer -menu -cup -record <mp4>` plays a whole amateur cup into a video.
The lists of the cup pages have the scroll bars of the original (`ui/scroll_bar`, MyScrollBar): arrows and track move them, the thumb cannot be dragged since the menus see only presses.

### Option pages

The option pages (`ui/options`: race, sound, graphics, with tabs between them) change `flow/prefs`, the `[Prefs]` keys of the original.
"Save" writes them into `RCRacers.ini` of the save folder (`-save`, in the window by default `save` next to the exe; unattended runs write nothing without `-save`), which is read over the game's own file at the next start; "cancel" takes back what changed since the options were opened.
The race takes laps, race type and boxes from them (`RaceSetup`, `SimOptions::race_type` and `power_ups`).
The volumes of the sound page are those of `funkflitzer.ini` `[sound]` in the window and apply when the options are left.

### Controls page

The controls page (`prefs_controls.tbi`, opened by the main menu like the original) binds the keys of player 1 and 2 (`Session::keys`): a click on a field waits five seconds for a key, which then leaves every other control.
"Save" writes `control<n>.ini` into the save folder, which `load_player_keys` reads over the game's own file; the race in the window gives the first human car the keys of player 1 and the second (against a friend) those of player 2.
Only the keyboard: the mouse and joystick buttons of the page stay on the keyboard, the gamepad switches and the tuning page are hidden, a chord ("Control 1") can only come from the file since the menus see no key releases.
The bars, the steering and the lamp of the page show the bound keys as they are held (`Session::key_down`, set by the window).

### Game pads

Besides the keys the race in the window reads XInput gamepads, the first for player 1 and the second for player 2 (`platform/gamepad`, loaded at run time, so the XP build runs without it): A or the right trigger accelerates, B or the left trigger brakes, the left stick or the pad steers, X or the right shoulder fires; only while the window has the focus and never in background mode.

### Race against a friend

Before a race against a friend the flow opens `race_setup.tbi` (`ui/race_keys`, `OnRaceSetup` 0x0042fc60) with the names and keys of both players.
In the original its key fields only show the keys: they carry the flag that ignores clicks (0x400) and `OnRaceSetup` has no case for them.
Here a click binds a key as on the controls page (both use `ui/key_fields`), original mode leaves that out (`Session::original`).
"Weiter" saves keys and preferences and starts the race, "Hauptmenü" takes the keys back.
The two choices below set `flipView` (0 player 1 on the left, 1 on the right, the default), which places the two views of the original's split screen (0x0042fb80, `src/sim/splitview.cpp`); `RacePicture` draws these two views (`sim/race_picture`).

### Player files and car dialog

The dialog about the cars (`about_veh.tbi`, `AboutCars`, 0x004321e0 to 0x00432270) opens over the garage.
Player files are read and written in the original format (`data/playerfile`, an unchanged file is written back byte for byte); new players are only written into the folder given with `-save`.

### Turning car models

The turning car models of the results page and the cup sign-in (`VehicleDisplay`, `src/menus/vdraw.cpp`) are `gfx/vehicle_display`: each car is drawn into its own 100 x 100 `Surface` with the fixed menu camera (`Camera::set`) and the palette `vehicle.plx` of `results.rbx` or `c_signin.rbx` (the models come from `main.rbx`).
It comes out as a picture with a mask of the covered pixels.
`Menu::overlay` puts it on the page picture in `flow_picture` after the 8-bit canvas has become colours, so the cars show in the window and in recordings but not in `-menushot`.
All cars turn by 2 pi / 60 once per 50 ms of menu time (`VehicleDisplay::advance`): the original draws the controls in the idle pass of its dialog (message 0x2403), which `g_nextDialogIdle` lets run at most every 50 ms, so a turn takes 3 s (the real interval depends on the message traffic of the dialog and is not measured).

### Comparing pages and intro film

Pages are compared with the original pixel by pixel: `funkflitzer -menushot <page>[:<id>=<frame>,...][,steps=<n>] -out <bmp>` renders a page offscreen and writes the 8-bit indices next to the image; `tools/menucmp.py` compares them with the index buffer the original draws, so palette dithering of window screenshots does not matter.
Animated controls depend on time in the original, so the frame of those is given in the page argument.
`funkflitzer -menu [-skipintro] [-save <dir>]` runs the whole flow in the window.
After the logos `MenuScreen` plays the intro film `Intro.avi` (`start_film` in `ui/menu_screen`, PlayIntroVideo 0x405080).
The setting `skip_intro` (on by default) and `-skipintro` leave both out, `-original` turns the setting off.

## Launcher

`funkflitzer-launcher.exe` (`launcher/`) is the launcher of [anvil](https://github.com/maluramichael/anvil) ("Big Box", its `docs/launcher.md` and `docs/launcher-ui.md`): window, widgets, ini handling, command line and test switches are anvil's,
this repository only declares what is particular to the game in `launcher/funkflitzer_launcher.cpp` and brings its pictures (`launcher/art/`: the title picture beside Play, the game's name, the spine of its case on the settings pages, and the icon).
It must sit in the folder of `funkflitzer.exe`; Play starts `funkflitzer.exe -menu` from there.
The pages are Game, Picture, Sound, Controls and Workshop (developer switches).

It keeps the file of the launcher before it: `funkflitzer.ini` beside the program, ANSI, `[display]` and `[sound]` read exactly like the engine does (`parse_settings`), and `[launcher]` with game folder (`-game`), save folder (`-save`), laps, cup, music in the video and seed.
Only changed values are written, everything else stays.
Once-only switches (`-autopilot`, `-record`, `-shot`, `-quit`, `-background`) are never remembered.
"Copy music from CD" copies the audio tracks of the game CD (drive, or the `.cue` chosen above the button) on a thread of its own, with a button to stop it.
Switches for runs without a mouse: `-game <dir>`, `-ini <file>`, `-set <id>=<value>`, `-save`, `-play` (starts the engine in background mode, waits and returns its exit code), `-tab <page or number>`, `-shot <file.png>`, `-quit [s]`, `-background`, `-size WxH`.
`tests/test_launcher.cpp` holds that every setting of the engine and every switch `app/main.cpp` reads for the menus has a control.

## Setup

`re-funkflitzer-setup.exe` (`setup/`, target `re-funkflitzer-setup`) is a small Win32 installer built like the engine (v141_xp, static runtime, no admin rights).
It carries `funkflitzer.exe`, `funkflitzer-launcher.exe`, `LICENSE` and `NOTICE` as `RCDATA` and no game files, installs them per user to `%LOCALAPPDATA%\Programs\re-funkflitzer` with a Start menu shortcut to the launcher and an Apps entry, and writes the chosen game folder into `[launcher]` of `funkflitzer.ini` so the launcher starts ready to play.
The check of the game folder (`setup/game_check.*`, three non-empty files, no hash of the exe because the engine only reads data) is a static library that `tests/test_setup.cpp` runs too.
The silent modes, exit codes and test switches are in [installer.md](installer.md).

## Rules

- File data is untrusted input: every reader checks offsets and sizes against the bytes it has.
- Only `platform` and `app` include `windows.h` for windows and devices.
  `platform` is built on Windows only, except `pad` and `input.h`; on the Mac the window, the keys, the gamepads and the picture output come from SDL2 (`anvil::sdl` and `app/`: `main_sdl`, `sdl_input`, `sdl_gamepad`, `sdl_race`), and everything below `app`, the menus included, is the same code on both systems.
- `d3d9.dll` is loaded at run time, the exe starts without DirectX 9 and falls back to GDI.
- Background mode (`FUNKFLITZER_BACKGROUND=1` or `-background`): window off all screens, never activated, no borderless mode, no settings file.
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

`app/sdl_input` turns the SDL events into the `WindowInput` the menus take, `app/sdl_race` runs the races (status text in the original fonts, keys of the controls page, Esc leaves).
`app/sdl_gamepad` reads the gamepads (`SDL_GameController`, plugged in at any time) with the layout of `platform/pad`, the same as on Windows: the first pad drives player 1 and works the menus, the second drives player 2, none with `-original` or without the focus.

### Files and switches

Settings, players and bound keys go into `funkflitzer.ini` and `save/` next to the program; an `.app` keeps them in `~/Library/Application Support/funkflitzer`.
`-track <name>` (with `-cars 1..4`, `-laps n`, `-aionly`) races at once without menus (arrows or W A S D, Space fires, Esc quits).
Option+Enter switches full screen.
The menus open a window of the size in `[display]` of `funkflitzer.ini` (1920 x 1080 by default), unattended runs one of the largest whole multiple of 800 x 600 that fits.

### Linux, logs and tests

Linux builds the same program and the launcher from the same sources; its log is `funkflitzer.log` beside the program.
The game folder is the folder of the program if it has `Data/main.rbx`, else the current folder, else `~/Games/funk-flitzer`, or `-game <dir>`; the Mac holds the data files only (no `RCRacers.exe`).
The log is `~/Library/Logs/funkflitzer.log`.
Tests: `.local/build-mac/tests/funkflitzer_test <game folder>` (without the window, launcher and setup tests of Windows).
For unattended runs `-background` with `-press <list>` (control ids, key names, `text:<name>`) drives the menus and `-shot <file.bmp>` writes the last picture.

### Sound and what is missing

The sound of the race is the same as on Windows (`audio::SoundSystem`, pulled by `re::sdl::AudioOutput`, volumes from `[sound]` in `funkflitzer.ini` next to the program, `-background` opens no device, the mix runs on silently).
When the intro film stops, both programs log `film sound: <s> given, <s> mixed, peak <n>`, so `-menu -original -background` shows whether the film is heard; the same holds on Windows, where `-seconds <n>` ends the hidden run (`tests/test_film_sound.cpp` starts both programs).
What the Mac program lacks, unlike the Windows one: the exit question of the close box.

## Where things are

| I want to | Look at |
|---|---|
| add a command line switch | `app/main.cpp`, `parse` and `apply` (Windows), `app/main_sdl.cpp`, `parse` (Mac and Linux) |
| change the keys of the Mac race | `engine/sim/driver_input.cpp`, `driver_keys` for Windows and SDL (`Vehicle::on_input` takes the held keys) |
| change the layout of the gamepad | `engine/platform/pad.cpp` (Windows and Mac) |
| add a setting | `engine/core/settings.h`, then `known_values` and `apply` in `settings.cpp` |
| read another file format | `engine/data/` |
| change window modes | `engine/platform/window.cpp` |
| add or change a menu screen | `engine/ui/`, one file per screen, then `screens.cpp` and `menu_flow.cpp` |
| change how a race of the menus is set up or scored | `engine/sim/race_runner.cpp` (`options_for`, `result_of`) |
| change how models are drawn | `engine/gfx/model_draw.cpp`, rasterizer in `engine/gfx/surface.cpp` |
| change how a vehicle drives | `engine/sim/vehicle_physics.cpp`, driving decisions in `vehicle.cpp`, walls in `vehicle_collision.cpp` |
| change the race rules or start | `engine/sim/race_sim.cpp` |
| add a test | `tests/test_<module>.cpp`, `RE_TEST(name)` or `RE_TEST_DATA(name)` |
