# The tests

All run on the PC. None needs the board.

| | Against | How long | |
| --- | --- | --- | --- |
| `python3 source/tests/atari-5200/run.py` | Worked out | Seconds | The memory map, each kind of cartridge, with and without a header, their banks, the two kinds of 16K, ZIP files, the keypad, sticks, buttons, sockets, trak-ball, the picture, `control.py`'s commands and gamepads. **It needs the console's ROM** (`../roms.md`), and TCP port 6716 |
| `python3 source/tests/atari-5200/run.py <directory>` | | A minute or two for 200 | The same, then runs every cartridge there, and sees that each draws something |
| `make -C source/shared/parts/6502-simple/test test` | Klaus Dormann's tests, and SingleStepTests | Under a minute | The 6502. It downloads them the first time |
| `make -C source/shared/parts/antic/test test` | Worked out | Seconds | Lines, cycles, scrolling, what is drawn |
| `make -C source/shared/parts/gtia/test test` | Worked out | Seconds | Colours, players, priorities, collisions, changes in a line |
| `make -C source/shared/parts/pokey/test test` | Worked out | Seconds | Timers, noises, the keypad, the sticks, frequencies |

GitHub runs the last four.

Done by hand : running the collection and looking at the pictures (`../validation.md`).

A run that ends by itself, and leaves a picture to look at :

```
build/atari-5200 -headless -speed 0 -load game.a52 -press "600:s 630:-" -frames 1200 -screenshot out.ppm
```
