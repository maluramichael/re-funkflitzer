> [!WARNING]
> **Brand new and barely tested.** We are pushing hard to get this playable, so expect bugs, crashes and things that feel wrong.
>
> **How far can you play?** Probably the whole circuit mode, from signing in to the winners' podium. Download the setup below and try it with your own copy.
>
> **Testers and helpers wanted.** Do you remember how Funk-Flitzer (or 3-D Ultra Radio Control Racers) drove? Race a track next to the original and tell us what is off: the feel of the car, speeds, weapons, computer drivers or texts. You need your copy of the game, no code. [How to help with testing](https://github.com/maluramichael/re-funkflitzer/blob/master/docs/testing.md), or come and say hi on [Discord](https://malura.de/go/discord?ref=re-funkflitzer).

re-funkflitzer 0.2.0 lets you drive with mouse, joystick or wheel and has a download for Linux. You need your own copy of Funk-Flitzer.

## New since 0.1.0

- **Mouse driving** as in the original: the mouse is a stick that stays where you push it.
- **Joystick and wheel:** choose the device on the controls page, bind axes, hat and buttons, or switch on "Game Pad".
- **Tuning page:** dead zone and range for accelerate, brake and steering.
- **Two inputs on one control:** hold one and press or move a second to bind both together.
- **Lists:** drag the thumb of the scroll bar, hold the arrows to keep scrolling.
- **Mac and Linux:** closing the window asks before quitting, as on Windows.
- **Linux download** and a **portable zip** for Windows.
- **Game folder:** the game runs from any folder, also with `-data <folder>` and without the launcher; folder names may have any letters.

Mouse, joystick and wheel were tested by programs only: nobody has tried them with real hardware.

## Not there yet

- The demo race, the loading screen and the typed cheats.
- Force feedback.
- A download for macOS. It can be built from source ([how](https://github.com/maluramichael/re-funkflitzer/blob/master/docs/building.md)).

## What you need

- Your own copy of Funk-Flitzer. It is developed against the German retail version; other editions are untried.
- Windows XP SP3 or later. It is a 32 bit program, so 64 bit Windows 10 and 11 run it. It has not been run on an XP machine yet.
- Or Linux, x86_64, glibc 2.28 or newer, X11 or Wayland. It has not been tried on a real desktop.

## Install

**Windows, setup**

1. Download `re-funkflitzer-setup.exe` below and run it. Windows may show "Windows protected your PC" because the file is not signed: click "More info", then "Run anyway".
2. Choose the folder of your game: the one with `RCRacers.exe`, `RCRacers.tbv` and `Data`.
3. Click "Install". re-funkflitzer goes to `%LOCALAPPDATA%\Programs\re-funkflitzer`, for your user only, no admin rights. Your game folder is only read, never changed.
4. Start "re-funkflitzer" from the Start menu and press Play in the launcher.

**Linux**

1. Unpack `re-funkflitzer-linux-x86_64.tar.gz` to a folder you may write to, for example `~/Games/re-funkflitzer`. Settings, saves and logs are kept there.
2. Copy the folder of your installed game to this computer, for example to `~/Games/funk-flitzer`.
3. Start `./funkflitzer-launcher`, choose that folder and press Play.

## Portable

`re-funkflitzer-0.2.0-portable.zip` is the Windows program without an installer. Unzip it anywhere you can write to, start `funkflitzer-launcher.exe` and choose the folder of your game.

## Good to know

- Music needs the CD tracks copied once: the launcher button "Copy music from CD" on the Sound page.
- The log is `funkflitzer.log` beside the program. Please attach it when you [report a problem](https://github.com/maluramichael/re-funkflitzer/issues/new/choose).
- Uninstall through Windows "Installed apps". Settings and saved players are kept.

Funk-Flitzer is one of the classics we are rebuilding. You can find all of them on [games.devnetik.de](https://games.devnetik.de).
