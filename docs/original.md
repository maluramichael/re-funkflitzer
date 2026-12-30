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
