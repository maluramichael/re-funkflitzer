> [!WARNING]
> **Brand new and barely tested.** We are pushing hard to get this playable, so expect bugs, crashes and things that feel wrong.
>
> **How far can you play?** Probably the whole circuit mode, from signing in to the winners' podium. Download it below and try it with your own copy.
>
> **Testers and helpers wanted.** Do you remember how Funk-Flitzer (or 3-D Ultra Radio Control Racers) drove? Race a track next to the original and tell us what is off: the feel of the car, speeds, weapons, computer drivers or texts. You need your copy of the game, no code. [How to help with testing](https://github.com/maluramichael/re-funkflitzer/blob/master/docs/testing.md), or come and say hi on [Discord](https://malura.de/go/discord?ref=re-funkflitzer).

re-funkflitzer is a new engine for Funk-Flitzer (1999). Test build 0.3.0. No compiler needed, but you need your own copy of Funk-Flitzer.

## New since 0.1.0

- **Demo race:** leave the main menu alone for 90 seconds and four computer cars race each other on a super cup track. The view goes from car to car, any key or button brings the menu back.
- **Loading screen:** a race begins with the picture and music of its track, in a cup with the stage and the laps, and then zooms into the track. A key or the left mouse button goes on at once.
- **Cheat words:** type them in a race: BOUNCY, STICKY, SLIPPERY, TURBO, WAR, GHOST, HITME, MOON, HEAVY and WIN. MONEY is typed in the upgrade shop. MONEY and WIN need the player name `i cheat`. The [manual](https://github.com/maluramichael/re-funkflitzer/blob/master/docs/manual.md#playing) says what each does.
- **Computer drivers:** in an easy race they now go around your car, as in the original.
- **Volume:** one master volume for everything, in the launcher and in the F10 menu.
- **Launcher:** the page "Workshop" with the developer switches is gone. "Cheats" (the teleporter) is now on the page "Game". The menu key moved to the page "Controls". Developer switches still work with `-set -<switch>=<value>`.

## Not there yet

- Force feedback. Joystick and wheel have not been tried with real hardware: tell us how yours behaves.
- A download for macOS. It can be built from source ([how](https://github.com/maluramichael/re-funkflitzer/blob/master/docs/building.md)).

## What you need

- Your own copy of Funk-Flitzer. It is developed against the German retail version; other editions are untried.
- Windows XP SP3 or later. It is a 32 bit program, so 64 bit Windows 10 and 11 run it. It has not been run on an XP machine yet.
- Or Linux on x86_64 with glibc 2.28 or newer (Ubuntu 20.04, Debian 10, SteamOS 3). It has only been tried on a virtual display, not on a real desktop.

## Install

1. Download `re-funkflitzer-setup.exe` below and run it. Windows may show "Windows protected your PC" because the file is not signed: click "More info", then "Run anyway".
2. Choose the folder of your game: the one with `RCRacers.exe`, `RCRacers.tbv` and `Data`.
3. Click "Install". re-funkflitzer goes to `%LOCALAPPDATA%\Programs\re-funkflitzer`, for your user only, no admin rights. Your game folder is only read, never changed.
4. Start "re-funkflitzer" from the Start menu and press Play in the launcher.

**Linux:** unpack `re-funkflitzer-linux-x86_64.tar.gz`, copy your installed game folder to the computer, start `./funkflitzer-launcher`, choose that folder and press Play.

## Portable

`re-funkflitzer-0.3.0-portable.zip` holds the same programs as the setup. Unzip it anywhere you can write to, start `funkflitzer-launcher.exe` and choose your game folder.

## Good to know

- Music needs the CD tracks copied once: the launcher button "Copy music from CD" on the Sound page.
- The log is `funkflitzer.log` beside the program. Please attach it when you [report a problem](https://github.com/maluramichael/re-funkflitzer/issues/new/choose).
- If you used the setup, uninstall it through Windows "Installed apps". Settings and saved players are kept.

Funk-Flitzer is one of the classics we are rebuilding. You can find all of them on [games.devnetik.de](https://games.devnetik.de).
