# Looking up the original

The analysis of `RCRacers.exe` is kept in a private Ghidra repository, `re-funkflitzer-ghidra`, cloned next to this one. It holds the original program, so it is not published.

It has the names, prototypes, structs and global types of the reconstruction in `src/`, and on each function a comment with the source file that rebuilds it, how close the bytes match and where the engine refers to it. In that folder:

```
uv run tools/ghidra.py sync
uv run tools/ghidra.py find PlayEffect        # or an address: 0x0040caa0
uv run tools/ghidra.py name 0x0040caa0 PlayEffect
uv run tools/ghidra.py comment 0x0040caa0 "what was found, or assumption: ..."
```

A `find` prints callers, callees, disassembly and decompiled code. New findings go back there, with a summary and the address here in `docs/`.

`tools/ghidra/ExportFunctions.java` writes the function list and the decompiled functions that `tools/seed.py` and `tools/tables.py` read; how to run it is in its header.

## Sprites and props of the track scripts

A script (`<track>.cs`) has a table of sprites (`Sprite`, 0x30 bytes) and one of props (`Prop`, 0x60 bytes). The tasks set their values, `Race::Draw` (0x00413b20) shows them in every view in this order: sprites from layer 0 on, models, props, vehicles, weapons, particles, sprites of the negative layers, overlay models. The engine does the same in `sim/script_draw`.

**Sprites**

- `SpriteList::Sort` (0x00415bd0) runs once when the script is loaded: a comb sort (0x00415b40) by layer, the highest first. It does not keep the order of equal layers, so the engine repeats it step by step.
- `SpriteList::Prepare` (0x00415c90) calls an empty function. `DrawBelow` (0x00415cb0) draws the shown sprites (flag 2) of the layers from 0 on, `DrawAbove` (0x00415ce0) the negative ones.
- `Sprite::Draw` (0x004156c0) shows picture `frame - 1` of `file<number>.bmx` in the track archive, nothing for frame 0 or past the last one.
- Without flag 1 the sprite sticks to the backdrop: the origin of the picture minus the scroll position. With `file<number + 1>.zbx` it is drawn through that depth mask, else over everything.
- With flag 1 it stands in the world at `position`, scaled to `size` by the camera, stippled with flag 8. A size of 0 keeps the pixels of the picture and pushes it inside the view. No track uses this: all sprites of the eight tracks stick to the backdrop.
- Flag 4 marks the ambient sprites, which the original leaves out when the option "Animationen" is off (`Prefs::m_ambient`). The engine does the same. `SetDefaultSettings` (0x0042ef50) switches the option on for a Pentium or newer with at least 31 MB, so it is on by default.

**Props**

- `CollectShownProps` (0x004187d0) runs when a script sets value 900: the first ten props with flag 1, in the order of their numbers.
- `Prop::Draw` (0x00418120) draws all parts of `file<number>.mod` with picture `frame - 1` of `file<number + 1>.bmx` as texture, colour 0 transparent, with the depth test, nothing for frame 0. The frame also chooses the mesh or key frame of the model.
- With value 912 the prop is fixed to a track part: its place is the middle of the box of the part plus the offset of its key frame, its rotation that of the key frame.
- The original writes that place back into the prop. The engine leaves the prop of the simulation alone. Only FROGPOND has props, one of them is shown now and then, and its script never reads the place.
- The texture index in the code is `frame - 1 % count`. For more than one picture that is `frame - 1`, for a single one it would be the picture behind the last. No track has such a prop.

Compared with the original: eight scenes with one car on all eight tracks, the draw calls and the screen recorded from it. The sprites come in the same order with the same masks, the prop of FROGPOND has the same place, rotation and texture to the last bit. The recorded draw calls give the same picture in the engine (one pixel differs on EXTREME, none elsewhere). The picture of our own simulation, at the step that fits the recorded screen best and at its scroll position, has this share of equal pixels:

| Track | Without sprites | With sprites |
|---|---|---|
| HAUNTED | 98.853 % | 99.992 % |
| MINIGOLF | 93.448 % | 99.985 % |
| HILLBILLY | 99.241 % | 99.718 % |
| ULTIMATE | 95.466 % | 99.703 % |
| UNDERCON | 95.072 % | 99.696 % |
| BACKYARD | 93.500 % | 99.307 % |

The rest seen in the pictures is the antenna of the car, which the original draws in white (`g_fixedColorIndex[16]` in `Vehicle::OnDraw`, 0x0041efa0) and the engine in colour 0, and the turning boxes, which stand at another angle. assumption: nothing else differs.

## The demo race

The main menu starts it after 90 seconds in which the mouse neither moved nor was held (`OnMainMenu` 0x00405470, timer of 1000 ms); resizing and switching the program set the count back, keys do not. Afterwards the main menu is back, without results.

`Race::m_mode` 4: `StartDemo` (0x004303d0) builds it, the race code asks for the mode in a few places. The engine has it as `RaceSetup::demo` and `RaceSim::is_demo`.

- **Field:** one random track of the super cup, then four computer drivers. Each is drawn as `Step() % 15` until the name is not in the field yet. All drive with the hard settings, the car type of the option page does not count, and the place on the grid is the order of the draws. Laps, race type, boxes, names and map come from the options.
- **View:** `ShowSingleView` (0x00412b90) shows car 0 in the whole picture. `Vehicles::UpdateRanking` (0x004228c0) counts `g_cameraTime` down from 600, also before the start, and then shows the next car, after the last one the first. The view cuts to it: `Vehicles::SetView` leaves a view at most 20 pixels behind its car, however far that is. assumption: the engine counts from its first step, the original may have run up to 30 steps while the track was loading.
- **Texts:** the status text is always at the left (`Vehicles::DrawStatus`, 0x00421df0), "Letzte Runde" never comes, because it asks for a human (0x00422100). `Messages::OnDraw` (0x00414e30) blinks "DEMO-MODUS - Drücken Sie eine Taste, um die Demo abzubrechen." at the bottom.
- **End by the player:** any key or held mouse button (0x00409c60). Moving the mouse does nothing, there is no pause and no question. A button of a game pad ends it too, that is an addition of the engine.
- **End by itself:** every car that finishes a race of laps sets `g_endDelay` to 180 steps again (`Vehicle::Finish`, 0x0041deb0). At 0 the best car still on the course is finished, which starts the 180 steps anew. So the race is over three seconds after the last car, and those are at most three seconds apart. The two seconds the engine shows the finish of other races do not follow.
- **Race by time:** only a human starts `g_endDelay` there, so such a demo runs until a key is pressed. The engine does the same.
- Afterwards the main menu is back, without results.

## The loading screen

Every race begins with it, a demo too: `Race::Draw` (0x00413b20) calls `Track::OnLoading` (0x0041c100) instead of drawing the race as long as `Track::m_state` is not 0. `Track::OnFrame` (0x0041bbe0) runs before it in the same picture. The engine has it as `sim/race_intro`, for the races of the menus.

| State | What happens |
|---|---|
| 4 | loads `loading<n>.bmx` (n = `GetTrackNumber`, 0x00430eb0, 1 to 8) and the palette, stops the music, starts the sound of the track |
| 5 | draws `load<n>.bmx`, 800 x 600, scaled to the screen; in a cup `DrawRaceTitle` (0x0041c5b0) over it. The time counts from here |
| 6, 7 | open the file of the track and copy it from the CD to `Data\swap.rbx`, 64 KB per picture. `DrawLoadingBar` (0x0041c500) shows frame `12 * copied / size` of the 13 |
| 8 | full bar, reads the track |
| 1 | unpacks backdrop and depth, moves the view to the first car |
| 2 | waits until the announcer is silent and 300 frames of 16 ms are over, or a key or the left mouse button is pressed. Then the sound of the track stops and the music of the race begins |
| 3 | the zoom, 60 frames |
| 9 | the copy failed, the race ends |

All pictures lie in `main.rbx`.

- **Bar:** with the track in `Data\` or on the same drive nothing is copied (0x0041bca0 sets both sizes to 1), so the bar is full from its first picture on. The engine shows that: one picture without a bar, then the full one.
- **Sound of the track:** numbers 3051 to 3058 (0x00462e90). They are pieces of 8 to 19 seconds, not a spoken name, they repeat and have the volume of the music (`PlayEffect`, 0x0040caa0). The announcer speaks in a cup only.
- **Cup:** a stippled box of 400 x 150 in the middle with title, stage and "Rennen über %d Runde(n)", or the time. Before a qualifying the announcer says one of four lines (3224 to 3227) on the first and the fourth track, and the number of laps (1 to 7) or minutes (1, 3, 4). A heat has no words.
- **Zoom:** `DrawBackdropPart` (0x004134e0) scales a part of the backdrop to the screen. Its corners move evenly from those of the whole backdrop to those of the view. Cars and texts are missing. The target is the first car in the undivided screen, also before a split race.
- **Race clock:** the frames count on, but `Track::OnStep` keeps the step from script and cars. The recorded races begin at frame 368, which fits 300 + 60 frames and the few pictures of loading.
- **Escape:** as soon as the track is read, Escape goes on to the zoom and asks at once; the question is drawn when the race is. Before that a race outside of a cup is left without a question. The engine reads the track before the loading screen and always asks.
- **Additions of the engine:** a button of the game pad goes on too, the F10 menu stops the time, and a view that is not 4:3 begins the zoom with the largest part of its own shape.

Read from the code, not compared with a recording of the original.

## Computer drivers go around the players

In an easy race a computer driver looks for a human car in its way (`Vehicle::Think`, 0x00420570): less than 36 units away, ahead of it on the line to its waypoint and less than 3.6 units beside that line. It then steers for the point 3.6 units beside the nearest one, on the side its waypoint line passes; closer than 3.6 units it takes the distance instead. In a normal race it drives on as if nobody was there.

Read from the code, not compared with a recording of the original: the recordings have no easy race with a human car.

## Cheat words

The original takes eleven words typed while it runs (`Cheats::Type` 0x00427b90, words at 0x0046a588): `MONEY`, `WIN`, `BOUNCY`, `STICKY`, `SLIPPERY`, `TURBO`, `WAR`, `GHOST`, `HITME`, `MOON`, `HEAVY`. `Application::Idle` (0x004017e0) feeds every key to them, in races and menus. The engine has them as `flow/cheats`, for the races of the menus and the upgrade shop.

- **Typing:** each word counts on its own how much of it is typed, in any case. A letter that does not fit starts that word over and is not taken as its first letter.
- **Keys without a character** (arrows, Shift, F keys, Escape) start all words over: `HandleKeyMessage` (0x004393e0) keeps the key and the character together at 0x010dbf34, and a key alone arrives as character 0.
- **Toggle:** a complete word switches the cheat on, the next time off, with `<WORD> aktiviert` or `deaktiviert` and sound 3014 or 3015.
- **Message:** `Messages::Show` (0x00414dc0) for 180 frames of the race clock. `Messages::OnDraw` (0x00414e30) blinks it in the large font, centred, 100 pixels from the top. Only a race draws it.
- **Cleared:** at every race start (`Vehicles::Load`) and when the upgrade shop opens (`SetupUpgradeShop`, 0x00431460).
- **MONEY:** in the upgrade shop only, for a player named `i cheat`: 200 dollars, at most 999.99 (`OnUpgradeShop`, 0x004318d0, pays with the next message of the page, within a second by its timer; the engine pays at once).
- **WIN:** for a player named `i cheat`: player 1 is first and finished, unless a car has finished already (`Vehicles::UpdateRanking`, 0x004228c0).

Nine words change how the cars drive, for everybody in the race:

- **BOUNCY:** a wall gives back the whole speed instead of the part `m_wallCollideCor` (`BounceOffWall`, 0x004115a0), and so do two cars (`BounceOffVehicle`, 0x00411b40, factor 1).
- **STICKY:** every wheel has the grip gravity * frame time * 5, whatever tyres and load say, also while the car spins on oil (0x004260f0).
- **SLIPPERY:** the grip of every wheel times 0.2 (0x004260f0). STICKY goes first when both are on.
- **TURBO:** double top speed, before the slow down and speed up against human players (`Fly` 0x00424ee0, 0x004260f0; also 0x00425920, the other way of driving that the engine does not have).
- **WAR:** a car that holds nothing and has no weapon running gets a rocket, pickup type 2 (`Vehicle::OnStep`, 0x0041e9f0).
- **GHOST:** the state of the bubble for all: immune, flickering, and cars drive through each other. Switching it off also ends a real bubble's protection (`OnStep`, 0x0041e9f0).
- **HITME:** a computer driver with a human car in its way steers straight at it, in normal races too (`Think`, 0x00420570, see above).
- **MOON and HEAVY:** half and double gravity. Both together are the normal one. Read by `Ground` (0x00424450, the shock absorbers), `Fly`, the slide on the roof (0x004253a0), the grip and the fall of 0x004260f0, and the bomb and the push of an explosion (0x00418ec0, 0x00419080, 0x004193a0).

Places of MOON and HEAVY that the engine has no code for: the flying dirt (`Particle::Update`, 0x004160c0), the hop of control 8 (`Vehicle::Reset`, 0x00423fc0) and the fall of an oil can (0x0041a030, a state the original never enters).

Read from the code, not compared with a recording of the original.
