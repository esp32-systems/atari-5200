# What was tried

28th December 2026. What is below was on the PC. On the board, Bosconian (512K), Bounty Bob and Robotron were measured, at full speed, and its owner tried it and passed it.

## The tests

`development/tests.md` says what they check. All pass. Among them are Klaus Dormann's 6502 tests, and 256000 of SingleStepTests'.

## Cartridges

The owner's collection of 215 : 69 that were sold, 29 prototypes, and 117 made or changed since by other people.

Each ran for 2800 frames, with START, 1, the buttons and the stick pressed at set times, and Claude looked at four pictures of each. A few didn't get past their titles with those, and were tried again with others. They weren't played through, nor compared with another emulator.

| | |
| --- | --- |
| Ran | All. None was refused, or stopped the emulator |
| Got to the game, or did what a demonstration or test does | All but those below |
| 16K, of both kinds | 36 of one chip and 46 of two, and each was worked out rightly |
| Bounty Bob Strikes Back, and Bosconian, a Super Cart of 512K | Both work |

## Those that don't get to a game

| | |
| --- | --- |
| Magical Fairy Force (Alpha 1) | It stops as the game starts. An interrupt's address in it is of data, not program. The other versions work |
| B.C.'s Quest For Tires (Atari 8-bit conversion) | It stops at the first scene. It jumps to $E45F, which is in the OS of Atari's computers, but where a 5200 has nothing |
| Boogie Demo | It shows Atari's title, and plays its music. Whether it has any more isn't known |
| Pastfinder (HIP demo) | A picture. That seems to be all there is |
| 5200 Menu | A list of games, which it hasn't got |
| HANG (hangs the 5200) | It runs, as Pac-Man. It hasn't been worked out why it stops a real one |

## Those that want something special

| | |
| --- | --- |
| Beamrider | 1, twice |
| Black Belt | START, then 0. It has no collisions, as it is a prototype |
| Combat II Demo | Wait for its title before START. If it is pressed earlier it stops, as it clears the memory that its stack is in. Whether a real one does wasn't looked into |
| Spitfire | `*` to choose the level, then START. START on the map flies |
| Time Runner | START, for a second |

## The console with two sockets

16 games were run with it, and Pitfall!, Mountain King, and the versions of those and K-Razy Shootout that people have changed for it. All work but the first two, which are known not to on a real one.

## The controllers, and other things

- Missile Command found the trak-ball, and its cross moved with the mouse, from `control.py`.
- Gamepads were tried with reports sent by `control.py`, not with a real one.
- The Windows version, in Wine, gave the same picture of Xevious as the Linux one.
- `-samples` with Boogie Demo's music was at a sensible level.
