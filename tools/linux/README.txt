re-funkflitzer for Linux (x86_64)

A new engine for Funk-Flitzer (1999). It brings no game files: you need the folder
of your own installation (with Data and RCRacers.ini).

1. Unpack the archive to a folder you may write to, for example ~/Games/re-funkflitzer.
   Settings, save games and logs are kept there, beside the programs.
2. Copy the folder of your installed game to this computer, for example to
   ~/Games/funk-flitzer. The game's files are only read.
3. Start ./re-funkflitzer-launcher, choose that folder and press Play.

Without the launcher:  ./funkflitzer -game ~/Games/funk-flitzer

Without -game the program looks for the game data in its own folder (if it has
Data/main.rbx), then in the current folder, then in ~/Games/funk-flitzer.

Needed: a 64-bit system with glibc 2.28 or newer (Debian 10, Ubuntu 20.04,
Fedora 29, SteamOS 3 or later) and X11 or Wayland. SDL2 is built into the
programs. The button that opens a folder dialog uses zenity or kdialog; without
them type or paste the path.

An update: unpack the new archive over the old folder. Your settings and save
games stay.

Source and bug reports: https://github.com/maluramichael/re-funkflitzer
Licences: LICENSE, NOTICE and SDL2-LICENSE.txt
