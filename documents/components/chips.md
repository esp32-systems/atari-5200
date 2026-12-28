# ANTIC, the GTIA and POKEY

They are atari-8-bit's, and know nothing of the machine.

**`antic` does a whole line at its start.** It reads the display list, players, screen and characters, and leaves a line of colour clocks, each a playfield number. It also lists the cycles that this took, which are the 6502's loss. So a change to the screen's memory in the middle of a line is seen in the next.

**`gtia` draws as the line goes.** Before the 6502 touches one of its registers, `GTIRun` draws up to there. So colours and players can change in the middle of a line. Priorities are the logic that Atari published. The collision registers are worked out from what was drawn when they are read.

**`pokey`** is the timers, keypad, pots and random numbers in `pokey.c`, and the sound in `pokey_sound.c`, which runs on the other core from a queue of writes. What differs from atari-8-bit's :

- It has a keypad, whose key the machine gives it, and no keyboard or serial devices.
- With the debounce off, a key that is held interrupts every 32 lines, and SKSTAT only says so for a few.
- With it on, the key is seen once, though it is seen in several places as its wires aren't all there.
