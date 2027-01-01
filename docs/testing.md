# Help us test

re-funkflitzer is an unofficial fan-made engine for Funk-Flitzer, and it gets better with every fan who tries it. You need your own copy of the game and an evening. No code. The best testers are people who remember how Funk-Flitzer drove.

The automated tests compare the race simulation with recordings of the original. They do not know whether the game feels right on your screen. That is what we ask you for.

## How it works

1. Get the game: download the setup from the [latest release](https://github.com/maluramichael/re-funkflitzer/releases/latest), choose the folder of your game in it and press Play in the launcher. On Linux, unpack the `linux` archive of the same release and start `re-funkflitzer-launcher`. On macOS, [build it](building.md).
2. Pick a track from the table. To get there fast, turn on "Cheats" on the page Game of the launcher (or start with `-cheats`), press F10 and take the tab Cheats: it starts a race on any track with the car and upgrades you choose.
3. Race it next to the original: the real game if you can run it, otherwise the video.
4. [Open an issue](https://github.com/maluramichael/re-funkflitzer/issues/new/choose) and tell us what differs. "Everything felt right" is a useful report too.

One track looked at closely helps more than a quick run through all of them.

## Tracks

The video is the English release of the original (3-D Ultra Radio Control Racers Deluxe); it has the same eight tracks.

| Track | English name | Video |
|---|---|---|
| Froschteich | Frog Pond | [1:20](https://www.youtube.com/watch?v=_IBiydQAEyY&t=80s) |
| Im Bau | Under Construction | [3:45](https://www.youtube.com/watch?v=_IBiydQAEyY&t=225s) |
| Hillbilly-Hügel | Hillbilly Hill | [6:15](https://www.youtube.com/watch?v=_IBiydQAEyY&t=375s) |
| Gartenkurs | Backyard | [8:45](https://www.youtube.com/watch?v=_IBiydQAEyY&t=525s) |
| Funk-Flitzer-Extrem | R/C Pro Extreme | [11:50](https://www.youtube.com/watch?v=_IBiydQAEyY&t=710s) |
| Minigolfkurs | Miniature Golf | [15:00](https://www.youtube.com/watch?v=_IBiydQAEyY&t=900s) |
| Verwunschener Kurs | Haunted | [17:40](https://www.youtube.com/watch?v=_IBiydQAEyY&t=1060s) |
| Ultimative Funk-Flitzer | Ultimate R/C | [21:15](https://www.youtube.com/watch?v=_IBiydQAEyY&t=1275s) |

For the circuit mode (qualifying, upgrades, rankings) there is a longer [video of an amateur circuit](https://www.youtube.com/watch?v=dqaJg2D_IqE&t=330s).

## What can be played

A single race against the computer, probably the whole circuit mode from signing in to the winners' podium, and two players against each other (the keys are set on the page before the race, on the controls page or in the launcher). Two players have one half of the screen each, the page before the race chooses the sides. A joystick or wheel is chosen and bound on the controls page (see the [manual](manual.md)); nobody has tried it with a real one.

## What to look at

**Feel.** Do the four cars (monster truck, stadium truck, baja bug, buggy) drive as you remember: acceleration, grip, jumps, landings, bumping into walls and other cars?

**Speed.** How long does a lap take? How fast are the computer drivers on each difficulty?

**Weapons and pickups.** Rocket, bomb, oil, turbo, bubble, octopus: do they appear where you expect them, and do they hit and last as in the original?

**Computer drivers.** Do they take the same lines, make the same mistakes, use their weapons at the same moments?

**Race and cup.** Start countdown, laps, finish, results, upgrades and prize money, the rostrum at the end: in the right order, with the right numbers?

**Picture and sound.** Missing sounds, wrong volumes, the announcer, the intro film, flickering or wrong drawing, especially where cars pass under bridges and pipes.

**Languages.** We develop against the German version. The English release is not tested: if you have it, tell us what works and what is wrong or missing. The launcher itself is in English.

## What a good report has

- the track, the mode and the car
- what happens here, and what the original does
- how you know: the real game (which version), a video with the time, or your memory. Memory is fine, just say so
- a screenshot or a short clip if something can be seen
- the date of the build (or the commit), your system and which version of the game you have
- the language you played in, the difficulty and whether you used the keyboard or a gamepad

Numbers beat adjectives, but a feeling is a start. "The buggy slides too much on the frog pond" is enough for us to go and measure it.

Please do not attach files of the game. Screenshots and clips are fine.

Whoever sends a report that helps gets a place with their avatar in the [README](../README.md#contributors), if they like. Just say so in the issue.

## Also wanted

- Does it run on a real Windows XP machine?
- Does it run with your gamepad?
- Do you have a wheel or a joystick? Choose it on the controls page, bind it, try the tuning page and drive a race. No real stick or wheel has been tried so far. Tell us the name of the device, which axes and buttons do what, and what happened.
- Linux: does the download start on your real desktop, with picture and sound?
