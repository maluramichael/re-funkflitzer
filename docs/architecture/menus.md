# Menus

Part of [architecture.md](../architecture.md).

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
`SimRaceRunner` plays a race without a window, `app/window_race` (Windows) and `app/sdl_race` (Mac, Linux) in the window with the keys of the controls page (both on the loop of `app/race_loop`), and `app/flow_record` records the whole way into a video, clicking the controls like a player.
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

The controls page (`prefs_controls.tbi`, opened by the main menu like the original) chooses the device of player 1 and 2 and binds it (`Session::bindings`): a click on a field waits five seconds for a key, the mouse or the joystick, and what it gets leaves every other driving and trick control of both players (`BindingCapture::Finish`, `0x00429ff0`).
"Save" writes `control<n>.ini` into the save folder, which `load_player_controls` reads over the game's own file. Like the original's `ControlMap::Save` (0x00450170) it holds one section per device and marks the active one (`data/controls`, `ControlBindings`); the race in the window gives the first human car the bindings of player 1 and the second (against a friend) those of player 2.
"Defaults" of every option page also resets device and bindings (`SetDefaultControls`, `0x004216b0`).
The joystick button chooses the first joystick if it is there, else the keyboard stays (`SelectBindingPlayer`, `0x0042abb0`); joysticks 2 to 4 are not offered, as in the original, but a file may name them.
With Joystick1 the page shows the switch "Game Pad" (`SelectDevice`, `0x0042aad0`); force feedback stays hidden, and the button 0x4ba opens the tuning page.
The switch (`OnSettingSwitch`, `0x0042ac40`) resets the bindings of the player, keeps the joystick active and is saved as `[Prefs] GamePad`; with it on, every input above 0.1 counts as 1 and the defaults are button1 accelerate, button2 brake, button8 fire (`Vehicle::OnInput`, `0x0041e7f0`, `SetDefaultControls`, `0x004216b0`).
The tuning page (`prefs_tuning.tbi`, `SetupTuningPrefs`, `0x0042aed0`) has a dead spot and a range slider, in percent, for accelerate, brake and steering (defaults 10 and 100), above the displays of the controls page. The values are `Prefs::tuning` and `scale_axis` applies them to every axis a joystick control is bound to (`ControlMap::ScaleAxis`, `0x0044f810`): 0 up to the dead spot, linear after it, 1 at the range, no clamp beyond. A range that ends at the dead spot gives a factor of 100 as in the original. Steering is one slider that sets TurnLeft and TurnRight. They are saved in `[Tuning]` of the save folder's `RCRacers.ini` as `AccelerateDeadSpot`, `AccelerateRange` and so on; `g_tunedControls` is {1, 2, 3}, so TurnRight is not saved and starts at 10 and 100 after a restart (`LoadSettings`, `0x0042e830`). "Back" returns to the controls page, which saves or cancels.
A field waiting for the joystick leaves out the axes that are off centre when it starts, takes an axis above 0.1, the hat and a button that goes down, which waits for its release like a mouse button (`BindingCapture::OnInput`, `0x0042a150`); meanwhile a gamepad sends no menu keys.
A field binds one input or a chord ("Control 1"): after Shift, Control, Alt or a mouse button it waits for a second input or for the release, which binds the first alone (`BindingCapture::OnInput`, `0x0042a150`).
The bars, the steering and the lamp of the page show how far the controls are held (`Session::control_value`, set by the window).

The mouse on this page differs from the original in two points:

- In the original its bindings cannot be changed: `OnBindingField` (`0x0042aab0`) turns a press into the command of the field for every device but the mouse, and it stands in for the control's own input (`ClickControl`, `0x00433240`), so nothing happens. Here the click opens the field; original mode keeps the dead fields.
- `BindingCapture::Start` (`0x00429ee0`) notes the axes that are already deflected for joysticks only. The stick of the mouse keeps its deflection from the menus, so the first movement would bind whatever axis that is. Here a field counts the movement from its start and takes the axis after more than 10 pixels, which is the 0.1 of `AddBinding` (`0x0044fca0`).

The names on the fields are those of the original, oddity included: `TranslateText` (`0x0042b1c0`) cuts the sign of an axis, so up and down both read "yaxis".

### Game pads

Besides the keys the race in the window reads XInput gamepads, the first for player 1 and the second for player 2 (`platform/gamepad`, loaded at run time, so the XP build runs without it): A or the right trigger accelerates, B or the left trigger brakes, the left stick or the pad steers, X or the right shoulder fires; only while the window has the focus and never in background mode.

### Joysticks and wheels

A player whose `control<n>.ini` has `[Joystick1]` to `[Joystick4]` as the active section drives with that joystick and the words bound there (`sim/driver_input`, `driver_keys`), in original mode too.
The number is the place among the connected joysticks.
`JoystickState` (`platform/input.h`) holds what the original keeps of one: six axes, one hat and eight buttons (`GameInputManager::OnUpdate`, `0x0044d200`).
Windows reads it through winmm (`platform/joystick`), the way the original takes without DirectInput (`MmGetState`, `0x00453230`), the SDL program through `SDL_Joystick` (`app/sdl_joystick`).

- The hat keeps an oddity of the original: it rounds the angle to the next quarter and takes everything from 315 degrees up for right, so up and left at once steers right.
- assumption: the axis letters (x y z r u v) name the same axes in winmm, in SDL and in the DirectInput of the original for common devices.
- Such a player does not get the fixed layout of the gamepad as well, as both may be the same device. Players with the keyboard or the mouse keep it.
- A joystick that is unplugged lets go of everything; the original keeps its last state.
- There is no force feedback.

### Race against a friend

Before a race against a friend the flow opens `race_setup.tbi` (`ui/race_keys`, `OnRaceSetup` 0x0042fc60) with the names and keys of both players.
In the original its key fields only show the keys: they carry the flag that ignores clicks (0x400) and `OnRaceSetup` has no case for them.
Here a click binds a key or the mouse as on the controls page (both use `ui/key_fields`), original mode leaves that out (`Session::original`).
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
