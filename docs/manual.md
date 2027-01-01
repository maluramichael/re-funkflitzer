# Manual

re-funkflitzer is an unofficial fan-made engine for Funk-Flitzer. It brings no game files, you play with your own copy of the game.

## Install

On Windows, download `re-funkflitzer-setup.exe` from the [latest release](https://github.com/maluramichael/re-funkflitzer/releases/latest); on Linux, take `re-funkflitzer-linux-x86_64.tar.gz` from the same page ([Linux](#linux)); on macOS, [build it](building.md).

The setup installs the engine and the launcher for your user without admin rights, adds a Start menu entry and sets the game folder in the launcher. It is not signed, so SmartScreen may warn when you start it. Details: [installer](installer.md).

The game folder is the one with `Data` and `RCRacers.tbv`. The engine runs from any folder, also without the launcher: `funkflitzer.exe -data <folder>`. It takes the folder given with `-data` (or `-game`), else its own folder if the game lies there, else the current folder, else the one the setup or the launcher wrote down. The engine only reads it: settings, bound keys and players never go into the game folder.

**Where settings, saves and log are.** `funkflitzer.ini`, the folder `save` (or the save folder chosen in the launcher) and `funkflitzer.log` lie next to the program. When that folder cannot be written (installed under Program Files, a read-only medium, a Mac `.app`), they go into your user folder instead: `%APPDATA%\funkflitzer` on Windows, `~/Library/Application Support/funkflitzer` on macOS, `~/.config/funkflitzer` on Linux. The first time, a `funkflitzer.ini` next to the program is copied there; saves next to a folder that cannot be written are not. The Mac keeps the log in `~/Library/Logs/funkflitzer.log`. The first line of the log says which folder was chosen and why.

When the game ends with an error within ten seconds after Play, the launcher stays open, names the log and offers to open it.

## Launcher

![The launcher: the title picture with Play, four groups of settings and the game folder](images/launcher.png)

`re-funkflitzer-launcher.exe` shows the title picture with Play and one card for each group of settings (Game, Picture, Sound, Controls). It has a control for every setting and key (developer switches go through `-set -<switch>=<value>`). Beside an open group of settings stands the spine of the game's case: a click on it, "Back" or Esc leads back. Keys are bound by pressing them, Backspace clears one. It must sit in the folder of `funkflitzer.exe`.

It can be driven without a mouse: `-game <folder>`, `-ini <file>`, `-set <id>=<value>`, `-save`, `-play`, `-tab <page or number>`, `-shot <file.png>` (a picture of the window), `-size <width>x<height>`, `-background`, `-quit`.

## Playing

Started without switches, `funkflitzer.exe` opens the main menu, with the game next to it or in the current folder.

The keys are those of the game (`control1.ini` and `control2.ini`); they can be bound on the controls page of the game, before a race against a friend or on the Controls page of the launcher. Gamepads (XInput on Windows, SDL2 on the Mac) drive as well, with analog throttle, brake and steering like the joysticks of the original, also two against each other: the first pad is player 1 and works the menus, the second is player 2. A or the right trigger accelerates, B or the left trigger brakes, the left stick or the pad steers, X or the right shoulder button fires. The menus also take Tab, the arrows, Return and Escape.

The mouse drives as in the original, as a stick that stays where you push it: 100 pixels up are full throttle, down brakes, left and right steer, the left button fires. Choose the device of a player (keyboard, mouse or joystick) with the buttons of the controls page. To bind something else, click a field and move the mouse or press one of its two buttons; a button held while the mouse moves binds both together. In original mode the fields only show the mouse bindings, as in the original. Binding a key in the F10 menu or in the launcher makes the keyboard active again. The joystick button chooses the first connected joystick; without one the keyboard stays.

A joystick or wheel drives when it is chosen on the controls page (or `control1.ini` or `control2.ini` in the save folder has `active=true` under `[Joystick1]`). By default its x and y axes steer, accelerate and brake and the first button fires. To bind something else, click a field and move an axis, press the hat or a button; a button held while something else moves binds both together. The switch "Game Pad" makes every input above 10 % count fully and resets the bindings to button 1 accelerate, button 2 brake and button 8 fire. With a joystick chosen, the controls page has a button to the tuning page: a dead zone and a range for accelerate, brake and steering, in percent (10 and 100 at the start). Below the dead zone nothing happens, at the range the input is full. There is no force feedback. Not tried with a real joystick or wheel so far.

Leave the main menu alone for 90 seconds, without moving or holding the mouse, and the demo starts: four computer drivers on a track of the super cup, with the view going from car to car. Any key or mouse button (or a game pad button) ends it and brings the main menu back.

A race started from the menus begins with the loading screen of its track: the picture of the track, its music and, in a cup, the name of the stage and the number of laps or the time. Then the view zooms into the track. A key or the left mouse button skips the wait.

Cheat words are typed during a race, without Enter; typing the same word again switches it off, and a new race starts with all of them off. The game shows the word and "aktiviert" or "deaktiviert". MONEY is typed in the upgrade shop instead. MONEY and WIN only work for a player named `i cheat`.

| Word | What it does |
|---|---|
| MONEY | 200 dollars in the upgrade shop, at most 999.99 |
| WIN | you finish first, unless a car has finished already |
| BOUNCY | walls and other cars give back the whole speed |
| STICKY | full grip for every wheel, whatever tyres and oil say; goes before SLIPPERY |
| SLIPPERY | a fifth of the grip |
| TURBO | double top speed |
| WAR | every car that holds nothing gets a rocket |
| GHOST | every car is immune, flickers and drives through the others |
| HITME | computer drivers steer straight at a human car in their way |
| MOON | half gravity |
| HEAVY | double gravity; together with MOON it is the normal one |

Apart from MONEY and WIN the words change the race for everybody in it.

In a race Escape asks before you leave, as in the original: J leaves, N or Escape drives on. The question is in German, like the game. Once every car has finished, Escape goes straight to the result. The pause key stops the race and starts it again: it is `PauseGame` in the section `[Keyboard]` of `game.ini` in the game folder, P if that is not set.

The tracks have the sprites and props of the original, and the announcer says who has taken the lead.

## Options

The options pages of the game (race, sound, graphics) work, and "Save" writes them into `RCRacers.ini` of the save folder. The brightness slider of the graphics page changes the race picture, and "Animationen" switched off leaves out the ambient sprites of a track. The picture settings of the launcher set window mode, window size, renderer (Direct3D 9 or GDI), zoom of the race view, the borders around the menus and VSync.

"Skip the intro films" is on by default. With it off, the logos and `Intro.avi` play first; a key or a click skips them. "Original mode" (`original = 1` in `funkflitzer.ini`, or `-original`) turns off what the engine adds: the films play, gamepads do nothing and the page before a race against a friend only shows the keys.

## The F10 menu

F10 opens a settings menu while the game runs, in the menus and in a race, which stands still meanwhile. It has the settings of the launcher that can change there: the menu key (F1 to F12), intro films, original mode, window mode, zoom, borders, renderer, VSync, the performance display, the volumes and the keys of both players. Window size and save folder stay in the launcher. Page Up, Page Down or Tab change the tab, the arrows move and change a value, Enter acts, Esc or F10 closes. The mouse works too: a number goes down on the left half of its row and up on the right. Settings are written to `funkflitzer.ini`; renderer, VSync, intro films and original mode count from the next start.

With "Cheats" on (launcher, Game; `cheats = 1` in `[display]`, or `-cheats`) the menu has one more tab, Cheats, with the teleporter. It starts a single race against the computer on any track of the game folder, from the main menu or out of a race. You choose the car and its upgrades: as carried by the last player, none as in a new game, or all. A jump saves nothing, a cup under way stays as it was. Original mode has no teleporter.

## Performance display

Frames per second and frame time in a corner of the window, off unless you turn it on. Ctrl+F11 goes from off to small (the frame rate) to detailed (median frame time, the slowest 1 % and a curve) and back; the choice is kept in `funkflitzer.ini` as `performance_display` and `performance_corner` and can be set in the launcher and the F10 menu too. In a race the top right corner holds the name and the lap of the player, so pick another corner if you leave the display on. It lies on the window only: videos and test screenshots never contain it, and the autopilot does not show it.

## Music

The music of the original comes from the game CD. The engine plays it from `music/track<NN>.ogg` or `.wav` in the game folder. To copy it there, put the CD in the drive and press "Copy music from CD" on the Sound page of the launcher; for a CD image, choose its `.cue` above the button first. On the Mac: `funkflitzer -import-music <file.cue> -game <game folder>`.

## Videos

`funkflitzer -menu -cup -record cup.mp4 -game <game folder>` plays a whole amateur cup on autopilot into a video (Windows).

## macOS

The Mac program is built from source ([building](building.md)). It takes the data files of the game, no `RCRacers.exe`. The game folder is the folder of the program if it has `Data/main.rbx`, else the current folder, else `~/Games/funk-flitzer`, or `-game <folder>`. Option+Enter switches full screen. Videos are missing there. Zoom and VSync work as on Windows; the launcher greys the renderer, the Mac program has only one.

## Linux

Releases carry `re-funkflitzer-linux-x86_64.tar.gz` (glibc 2.28 or newer): unpack it to a folder you may write to, start `re-funkflitzer-launcher` and choose a copy of your game folder; `README.txt` in the archive has the details. Built from source ([building](building.md)), the two programs are in the `app` folder of the build. Upper and lower case of the data file names does not matter.

Window mode, window size, the borders around the menus, the volumes, intro films, original mode, keys, cheats, zoom and VSync work as on Windows. The renderer is greyed, and the other limits are those of macOS above. "Browse" opens the folder dialog of `zenity` or `kdialog`; without either, type the folder. The music CD is not read from a drive: choose the `.cue` of a CD image.

Tried without a real desktop only (virtual display, no sound card). Not tried: a real screen and graphics card, Wayland, sound output, gamepads, the folder dialog.
