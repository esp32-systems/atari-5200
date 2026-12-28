# Where it has got to

For whoever picks this up. Read it first, then `plans.md`.

**It works on the PC and on the board, where its owner has tried it and passed it.** It is an Atari 5200, with four sockets for controllers or two. All 215 cartridges of the owner's collection were run, and all but a few get to their games : see `../validation.md`. What is left is in `../todo.md`.

It is at https://github.com/esp32-systems/atari-5200, and version 1.0 is its first release.

## The rules

- `/aux/systems/common/reference.md` is how everything is done here.
- **The board isn't yours.** The owner has to say, each time, and `/aux/systems/board.md` says who has it.
- **Never commit ROMs or games.** They are in `build/` and `disks/`, which git ignores. Run `python3 /aux/systems/common/audit.py atari-5200` before any push.
- `source/scripts/control.py` is the same in every emulator. What is only for this one is in `machine.py`.

## Where things are

`source/components/atari5200` is the machine, and `antic`, `gtia`, `pokey` and `cpu6502` its chips. `source/atari-5200` is the program. `../components` has a page for each.

## Traps

- **ANTIC is only at $D400-$D4FF.** Bounty Bob Strikes Back writes to $D500.
- **A game that seems stuck probably wants a key**, or wants it held : Time Runner, a second of START. Black Belt wants START then 0, and Spitfire `*` then START.
- The board's internal RAM is nearly full. `M6502Execute` is built into `atari5200_memory.c`, so anything added to its reads or fetches is there many times. If it doesn't link, look there first.
- A name in `machine.py` replaces one the same in `control.py` : `Kind`, `KEYS` and `Mouse` did.
- "Text file busy" when building is an emulator that is still running.
- PlatformIO takes no notice of `make -j` : `PLATFORMIO_RUN_JOBS=4`.
