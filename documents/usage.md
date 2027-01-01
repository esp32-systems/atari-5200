# Using it

It is an Atari 5200. It needs a ROM : see `roms.md`. With no cartridge, it starts with a list of those on the storage.

## On a PC

```
make -C source/atari-5200 emulator
build/atari-5200 -load game.a52
```

It needs a C compiler, CMake and SDL3. `build/atari-5200 --help` lists the options.

| | |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-load <file>` | A cartridge from the PC : `.a52`, `.bin`, `.rom`, `.car`, or a `.zip` with one in it |
| `-start <path>` | One on the storage |
| `-kind <name>` | What kind it is, if it is taken for the wrong one : see below |
| `-ports <n>` | The console with 4 sockets for controllers, or the one with 2 |
| `-mouse <what>` | `none`, `stick` or `ball` |
| `-right <what>` | A gamepad's right stick : `none`, `two` (controller 2) or `keypad` |
| `-stays` | Sticks stay where they are left, as real ones do |
| `-artifacts` `-artifacts2` | The colours that an NTSC television makes of high resolution. The second has them the other way round |
| `-turbo` | The 6502 as fast as it will go |
| `-speed <n>` | Times real speed, 1 to 16. 0 is flat out |
| `-press <text>` | What to press, and when : `"60:s 70:- 100:rf"` is START for 10 frames, then right and the bottom button |
| `-frames <n>` `-screenshot <file>` `-pictures <n> <file>` `-samples <file>` `-dump <file>` | Run for so long, then save the picture, one every n frames, the sound, or the memory |
| `-storage <dir>` `-headless` `-control [port]` `-debug` | Where the "SD card" is, no window, `control.py`, and start in the debugger |

## The controllers

Each has a stick, a bottom and a top button on its sides, and a keypad. **Most games want START, and many want a number or `*` first.** Hold it for a moment : some look for it only now and then.

| | Controller 1 | Controller 2 |
| --- | --- | --- |
| The stick | The arrows | W, A, S, D |
| The bottom button, which fires | X or Space | H |
| The top button | Z | G |
| 0 to 9 | The same, or the number pad | With Shift |
| `*` | `-` or the number pad's `*` | With Shift |
| `#` | `=` or the number pad's `/` | With Shift |
| START, PAUSE, RESET | F1 or Enter, F2 or P or Pause, F3 | With Shift |

| A gamepad | |
| --- | --- |
| Left stick, or the cross | The stick |
| Bottom button (A), left trigger | The bottom button |
| Right button (B), right trigger | The top button |
| Menu, View | START, PAUSE |
| Left stick, pushed in | RESET |
| Left button (X), top button (Y) | `*`, `#` |
| The shoulders | 1, 2 |
| Right stick | Controller 2's stick, if there is one gamepad. Or the keypad, where pushing it in is 5. Or nothing |

The first gamepad is controller 1, the next controller 2, and so on.

**A stick goes to the middle when it is let go.** The real one doesn't, and a few games are easier if it stays where it is left : the menu's "A stick let go", or `-stays`.

**The mouse** can be controller 1's stick, which is then where the mouse has moved it to. The left button is the bottom button, the right button the top one, and the middle button puts the stick in the middle. Or it can be the **trak-ball**, for Centipede, Missile Command and others. Games look for one when they start, so turn it off and on after choosing it.

## Other keys

| | | | |
| --- | --- | --- | --- |
| Ctrl-F11 | The menu | Ctrl-Escape | Turn it off and on |
| Scroll Lock | The debugger | Ctrl-F12 | Turbo |

## The menu

| | |
| --- | --- |
| Cartridge | A list. A letter or a digit goes to the next name that starts with it. Choosing one starts it |
| Its kind | It is worked out. If it is wrong, change it, then turn it off and on |
| Turn it off and on | |
| Console | 4 controllers or 2 |
| Artifact colours | Hardly any games use them |
| Keys | Which keys are the controllers |
| A stick let go | Goes to the middle, or stays |
| Mouse | Not used, the stick, or the trak-ball |
| Gamepad's right stick | Not used, controller 2, or the keypad |
| Volume, 6502, Speed | 6502 is turbo, or not |

What you choose is kept in `atari-5200.cfg`, which on the board is in `/software/atari-5200` on the SD card.

## Cartridges

| `-kind` | |
| --- | --- |
| `4k` `8k` `32k` | By their size |
| `one` `two` | 16K, in that many chips. They are at different addresses, and a plain file doesn't say which it is, so the program in it is looked at |
| `bounty` `bounty2` | Bounty Bob Strikes Back, 40K. In the second the 8K that is always there is first in the file |
| `super` | 64K, 128K, 256K or 512K, as Bosconian is |

A `.car` file has a header that says. Others are plain, whatever they are called.

## The debugger

| | |
| --- | --- |
| Scroll Lock | Stop, and run again |
| F5, Escape | Run |
| F7, F8 | One instruction, or over a call |
| F9 | A breakpoint at the top line, or none |
| F2 | Back to where it is |
| F1 | Turn it off and on |
| F3, then F4 and F6 | The memory is a page of the RAM or ROM, and the one before or after |
| 0-9, A-F | The code's address. With Shift, the memory's |
| Up, Down | The memory, a screenful back or on |
| Tab, held | The picture |

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, starts cartridges, moves the sticks, presses the keypad, takes pictures, reads and changes memory, and measures the speed. [control.md](control.md) has all its commands, as `-h` does.

```
control.py shot   save the display, as shot.png
```

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The machine is stopped at once, as when the board is reset. Without the launcher it does nothing.
