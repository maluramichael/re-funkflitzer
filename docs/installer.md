# Setup (re-funkflitzer-setup.exe)

Follows section 12 of the re-playbook. Built from the setup of re-silver (`setup/` and `docs/installer.md` there) and re-nfsu, adapted to this engine.

## What the setup does

A Win32 program with one English dialog, built like the engine (v141_xp, static runtime, subsystem 5.01, so it starts on Windows XP SP3). It carries `funkflitzer.exe` (`RCDATA` 2000), `funkflitzer-launcher.exe` (2001), `LICENSE` (2002) and `NOTICE` (2003) of the repository root, no game files. LICENSE and NOTICE are written with CRLF (`configure_file(... @ONLY NEWLINE_STYLE CRLF)`) and installed as `LICENSE.txt` and `NOTICE.txt`.

1. Game folder: the dialog presets the folder of the last installation (value `GameDir` of the own Apps entry), otherwise it stays empty and "Browse..." chooses one. No shop registry is read, none is known for this game.
2. Check (`setup/game_check.cpp`): the folder must be a full path and hold `RCRacers.exe`, `RCRacers.tbv` and `Data\main.rbx`, none of them empty. Otherwise the dialog names the missing file and "Install" stays off.
3. Install per user to `%LOCALAPPDATA%\Programs\re-funkflitzer` (or the folder of the last installation), no admin rights: both programs, `LICENSE.txt`, `NOTICE.txt`, a copy of the setup for the uninstall, a Start menu shortcut `re-funkflitzer` to the launcher and, if ticked, one on the desktop, the Apps entry `HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\re-funkflitzer` with the game folder in `GameDir`.
4. The chosen game folder is written to `game=` in `[launcher]` of `funkflitzer.ini` next to the programs, the key the launcher reads. Other launcher values and the engine's `[display]` and `[sound]` stay as they are, so a reinstall keeps the player's settings. The launcher then starts ready to play.
5. Uninstall (button, or the Apps entry): both programs, `funkflitzer.log`, `funkflitzer-launcher.log`, `LICENSE.txt`, `NOTICE.txt`, shortcuts and Apps entry go. `funkflitzer.ini` and the folder `save` (players, keys) stay, and with them the install folder; without them the folder is removed too. The game folder is only read, never changed.
6. Self-delete: the copy of the setup removes itself through a hidden `cmd` that tries to delete the file until it works (at most about 10 minutes), then removes the folder if it is empty. It starts after the last message box ("has been removed"), not earlier, so the exe is gone from memory by then however long the player takes to click OK.

## Setup or zip

The same files without an installer: `tools/build_setup.py --portable` packs `.local/bin/re-funkflitzer-<version>-portable.zip` with one folder `re-funkflitzer`: both programs, `LICENSE.txt`, `NOTICE.txt` and `README.txt` (`setup/portable-readme.txt`). The function and the list `PORTABLE` come from the re-playbook template. It writes nothing to the registry or the Start menu. CI builds it on every push and attaches it to a release.

## Silent mode and test switches

```
re-funkflitzer-setup.exe /S /game <dir> [/desktop] [/force]
re-funkflitzer-setup.exe /S /uninstall
```

| Exit code | Meaning |
|---|---|
| 0 | ok |
| 1 | error (reason in the log) |
| 3 | no game data in the folder |

Code 2 (unknown version without `/force`) never happens: no version is checked. `/force` is accepted and does nothing, so calls work like in the other re-projects. The log is always `%TEMP%\re-funkflitzer-setup.log`.

- `/testroot <dir>`: program to `<dir>\app`, shortcuts to `<dir>\startmenu` and `<dir>\desktop`, Apps entry to `HKCU\Software\re-funkflitzer-test`. Nothing shows up for the user. `UninstallString` of the test entry carries the same `/testroot`, and the uninstall removes the test key again.
- `-background`, `-shot <file.bmp>`, `-quit` for the window: shown behind everything and off all screens without activation (`SetWindowPos` with `SWP_SHOWWINDOW`, `re::kBackgroundPos`), no message box, `-shot` saves the window through `PrintWindow` and closes, `-quit` closes after half a second. `FUNKFLITZER_BACKGROUND` has the same effect.

The setup is a GUI program, so PowerShell does not wait for it: use `Start-Process -Wait -PassThru` to get the exit code.

## Decisions

- **No SHA-256 comparison.** The engine only reads data files and does not care which version of `RCRacers.exe` lies next to it. A hash check would report working installations as unknown, so only presence and a size above zero are checked. The playbook allows this. A damaged file shows up when the engine loads it.
- **Per user, not next to the game.** The engine writes `funkflitzer.ini`, `funkflitzer.log` and `save` next to itself, which needs a writable folder. The game folder may lie under Program Files.
- **Manifest `asInvoker`.** Without a manifest Windows takes a program with "setup" in its name for an installer and asks for admin rights.
- **Icon.** `setup/setup.rc` embeds `app/windows/funkflitzer.ico`. Shortcuts and `DisplayIcon` point at the launcher exe.
- **Dialog code of its own.** The launcher is anvil's, the setup still has its own short Win32 dialog.
- **Version.** `-DFUNKFLITZER_VERSION=x.y.z` at configure time, default `dev` (title bar and `DisplayVersion`). `tools/build_setup.py --version x.y.z` builds the setup with it. `tools/release.py` tags `v<version>` from the `project()` line of `CMakeLists.txt`, and `.github/workflows/build.yml` publishes the setup for that tag.
- **Unsigned.** SmartScreen warns the first time a downloaded copy starts: "More info", "Run anyway".

## Tests

`funkflitzer_test` case `setup_checks_the_game_folder` (`tests/test_setup.cpp`) runs the check of the game folder on folders in the temp folder: no folder, relative path, empty folder, an empty or misnamed `main.rbx`, all three files present, a missing `RCRacers.tbv`. Install and uninstall were run by hand with `/testroot` into a temp folder: exit codes 0 and 3, programs, license files, both shortcuts and the `funkflitzer.ini` line present after the install, the Apps test key with `/testroot` in its uninstall strings, a reinstall keeping other ini values, the uninstall keeping `funkflitzer.ini` and `save`, and the folder, the setup copy and the test key gone when nothing was left. Not tested: Windows XP, the window with real clicks, a launcher start from the installed folder.
