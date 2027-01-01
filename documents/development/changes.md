# Changes, newest first

## 1st January 2027 : version 1.5

- **Ctrl-F11 opens the menu**, and closes it. It was Print Screen, which Windows and Linux use for a picture of the screen. Print Screen is now an ordinary key.
- **The Windows and Linux downloads have `control.py`**, which works the emulator from a script or the command line. It needs Python 3. `control.md` has its commands.
- `install.md` explains the launcher, which keeps several emulators on the board.

## 1st January 2027 : version 1.4

- **On the SD card, everything but the ROMs is in `/software/atari-5200`**, which was `/atari-5200`. Move yours, or it won't find them. That is the games, the disks, and the settings. The ROMs stay in `/systems/roms/atari-5200`.
- **On the PC, a file is started by its name by itself**, as the last thing on the line. `-start` is for one on the storage. `usage.md` has them.
- The parts that the emulators have in common are in one place, https://github.com/esp32-systems/components, as `source/shared`. Nothing is different to use. A `git clone` needs `--recurse-submodules`, or the first `make` fetches it.

## 29th December 2026 : version 1.3

- **On the SD card, the ROMs go in `/systems/roms/atari-5200`**, which were in `/roms`. **Everything else is in `/atari-5200`**, and not in `/5200`. Move yours, or it won't find them.
- **A quick tap of Scroll Lock always stops it for the debugger**, and quick taps of the debugger's own keys work too. One that was let go before the debugger looked was missed.
- **The network code follows a page that has moved on the PC too**, as it does on the board. Nothing here opens pages yet.
- **The lists of files show everything.** What can't be used here is grey, after the rest.

## 28th December 2026 : version 1.2

- **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift, on a board that has the launcher.

## 1.1

28th December 2026. Cartridges go in `/5200` on the SD card, where the list starts. The settings are there too, and not in `/atari-5200`, so they have to be chosen again. The ROMs stay in `/roms/atari-5200`.

## 1.0

28th December 2026. The first version.

- The console with four sockets for controllers, and the one with two.
- Cartridges : 4K, 8K, 16K of both kinds, 32K, Bounty Bob's 40K, and Super Carts of 64K to 512K, as plain files, `.car` files, or in a `.zip`. The kind is worked out.
- Controllers from the keyboard, gamepads and the mouse, which can be the trak-ball. Sticks go to the middle, or stay.
- The menu, settings, debugger, turbo and `control.py`.
