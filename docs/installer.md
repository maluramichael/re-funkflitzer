# Setup (re-funkflitzer-setup.exe)

Follows section 12 of the re-playbook. The window, the command line, installing and uninstalling are `anvil::setup` ([docs/setup.md of anvil](https://github.com/maluramichael/anvil/blob/master/docs/setup.md)), the same for all our fan engines. This game adds `setup/setup.cpp` (names, texts, the two hooks below) and `setup/game_check.*`.

Releases up to 0.3.0 installed the launcher as `funkflitzer-launcher.exe`. An update removes that file, so one launcher is left and the shortcuts point to `re-funkflitzer-launcher.exe`; an uninstall removes both.

## What the setup does

One English dialog, built like the engine (v141_xp, static runtime, subsystem 5.01, so it starts on Windows XP SP3). It carries `funkflitzer.exe` (`RCDATA` 2000), `re-funkflitzer-launcher.exe` (2001), `LICENSE.txt` (2002) and `NOTICE.txt` (2003, both with CRLF), no game files.

1. Game folder: the dialog presets the folder of the last installation (value `GameDir` of the own Apps entry), otherwise it stays empty and "Browse..." chooses one. No shop registry is read, none is known for this game.
2. Check (`setup/game_check.cpp`): the folder must be a full path and hold `RCRacers.exe`, `RCRacers.tbv` and `Data\\main.rbx`, none of them empty. Otherwise the dialog names the missing file and "Install" stays off.
3. Install per user to `%LOCALAPPDATA%\\Programs\\re-funkflitzer`, the folder of the last installation or one typed into the dialog, no admin rights: both programs, `LICENSE.txt`, `NOTICE.txt`, a copy of the setup for the uninstall, a Start menu shortcut `re-funkflitzer` to the launcher and, if ticked, one on the desktop, the Apps entry `HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\re-funkflitzer` with the game folder in `GameDir`.
4. The chosen game folder is written to `game=` in `[launcher]` of `funkflitzer.ini` next to the programs, in the code page of the system (a folder with letters outside of it in UTF-8). Everything else in the file stays, so an update keeps the player's settings.
5. Uninstall (button, or the Apps entry): programs, logs, license files, shortcuts and Apps entry go. `funkflitzer.ini` and the folder `save` (players, keys) stay, and with them the install folder; without them the folder is removed too. The game folder is only read, never changed. The installed copy of the setup removes itself after its end.

## Setup or zip

The same files without an installer: `tools/build_setup.py --portable` packs `.local/bin/re-funkflitzer-<version>-portable.zip` with one folder `re-funkflitzer`: both programs, `LICENSE.txt`, `NOTICE.txt` and `README.txt` (`setup/portable-readme.txt`). The function and the list `PORTABLE` come from the re-playbook template. It writes nothing to the registry or the Start menu. CI builds it on every push and attaches it to a release.

## Silent mode and test switches

```
re-funkflitzer-setup.exe /S /game <dir> [/dir <dir>] [/desktop] [/force]
re-funkflitzer-setup.exe /S /uninstall
```

| Exit code | Meaning |
|---|---|
| 0 | ok |
| 1 | error (reason in the log) |
| 3 | no game data in the folder |

Code 2 (unknown version without `/force`) never happens: no version is checked. The log is always `%TEMP%\\re-funkflitzer-setup.log`.

- `/testroot <dir>`: program to `<dir>\\app`, shortcuts to `<dir>\\startmenu` and `<dir>\\desktop`, Apps entry below `HKCU\\Software\\anvil-setup-test`, one per test folder. Nothing shows up for the user, and the uninstall removes the test key again.
- `-background`, `-shot <file.png> -quit` for the window: shown off all screens without activation, no message box; `-shot` saves the inside of the window, `-quit` closes it. `FUNKFLITZER_BACKGROUND` has the same effect.

The setup is a GUI program, so PowerShell does not wait for it: use `Start-Process -Wait -PassThru` to get the exit code.

## Decisions

- **No SHA-256 comparison.** The engine only reads data files and does not care which version of `RCRacers.exe` lies next to it. A hash check would report working installations as unknown, so only presence and a size above zero are checked. The playbook allows this. A damaged file shows up when the engine loads it.
- **Per user, not next to the game.** The engine writes `funkflitzer.ini`, `funkflitzer.log` and `save` next to itself, which needs a writable folder. The game folder may lie under Program Files.
- **Icon.** `app/windows/funkflitzer.ico`, given to `anvil_add_setup`. Shortcuts and `DisplayIcon` point at the launcher exe.
- **Version.** `-DFUNKFLITZER_VERSION=x.y.z` at configure time, default `dev` (title bar and `DisplayVersion`). `tools/build_setup.py --version x.y.z` builds the setup with it. `tools/release.py` tags `v<version>` from the `project()` line of `CMakeLists.txt`, and `.github/workflows/build.yml` publishes the setup for that tag.
- **Unsigned.** SmartScreen warns the first time a downloaded copy starts: "More info", "Run anyway".

## Tests

`funkflitzer_test` (`tests/test_setup.cpp`):

- `setup_checks_the_game_folder`: the check of the game folder on folders in the temp folder.
- `setup_installs_updates_and_uninstalls`: the built setup, silent and with `/testroot`, from folders with umlauts and Cyrillic letters: no game (3), install, an update over changed settings, uninstall that keeps `funkflitzer.ini` and `save`.

Not tested: Windows XP, the window with real clicks, a launcher start from the installed folder.
