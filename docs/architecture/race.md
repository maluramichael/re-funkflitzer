# Data flow of a race

Part of [architecture.md](../architecture.md).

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

The controls of a human come from the active device of `control<n>.ini` (`sim/driver_input`): the keyboard, or the mouse as a stick that never centres itself.
`MoveAxis` (`0x0044d7e0`) gets the pointer position from `ForwardMouse` (`0x004066c0`) through `SetMouseState` (`0x0044da30`). It first stores the offset from the middle of the window, then overwrites it with `clamp(old + (position - last position) * 0.01, -1, 1)`; only this sum remains, so 100 pixels are a full deflection.
Nothing resets the axes after the constructor of the input manager (`0x0044cfc0`): the pointer moves the stick in the menus and in a pause too, and a race begins with the deflection it has. So the race runners keep one `MouseStick` for the whole program.
The first position of the original counts from (0, 0), which usually pushes the stick to the lower right end; here the first position is no movement.
A binding holds from 10 % deflection on, and `ScaleAxis` (`0x0044f810`) stretches the rest to 0 to 1. Fire needs exactly 1 (`Vehicle::OnInput`, `0x0041e7f0`), so an axis fires only at its end.
Control mode 1 of a vehicle (toggled by `Trick1`) is steering by screen direction with any device; the engine does not have it.

### Track script

The track script (`sim/script_vm`, `script_objects`, `script_functions`, `vehicle_script`) runs the start code in `RaceSim::load`, the tasks of the parts the vehicles touch and the values of vehicles, parts, props, sprites and sounds in the same order as the original, one frame later than the vehicles of the same step because a recorded frame already holds its script.
Props and sprites keep their values, `sim/script_draw` turns them into draw calls of the race picture ([original.md](../original.md)); the sound calls go into the sound command list ([architecture.md](../architecture.md), "Sound"), a script that leaves the known instructions stops (`ScriptVm::fault`).

### Pickups and weapons

`AddPickup` of the script puts a box on the track (`sim/pickups`: `Pickups`, `PickupSlot`, `TrackAssets`, `SimModel`); a vehicle that touches a box takes its type into `Vehicle::pickup`, and `PickupSlot::use` starts the weapon when the computer driver (or the human fire key) asks for it (`sim/weapons`: rocket, bomb, oil, turbo, bubble, octopus, in `WeaponList`).
Each weapon and box owns one of the 32 `SimModel` slots of `RaceSim::models`, the picture draws them after the original `VModel::Draw`.
The original steps the random numbers of its drawing too (the flicker of a bubble in `Vehicle::OnDraw`, the splash of oil and the arcs of the octopus in `WeaponList::Draw`), and it draws once per rendered frame, not once per step; `RaceSim::Gap` says how many draw passes and flicker draws follow a step (`-resync` takes them from the counters of the trace; without a trace one pass per step).
Not simulated: whether a vehicle is inside the view (bit 1 of the flags that `Vehicles::Prepare` sets from the camera, which decides whether the flicker draws a number), the cheats of `g_cheats`.

### Picture of the simulated race

`sim/race_picture` follows the player (`RaceSim::player`) like the original (`SetView`) and builds the draw calls of the sprites and props of the track script, the models and the vehicles from their state for the same race scene as above, in the order of `Race::Draw` (0x00413b20).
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
