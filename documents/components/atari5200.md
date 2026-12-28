# The machine : `components/atari5200`

- `atari5200_memory.c` has a pointer for each page of 256 bytes : one table for reading, one for writing, one for ANTIC, and one for fetching instructions. No pointer means "look closely" : a chip, or a page of a cartridge that changes its banks when it is used. The 6502 is built into this file.
- **The table for fetches always has a pointer**, to a page of $FF if there is nothing, so it needs no check. That is a third off the 6502's code, which otherwise didn't fit in the board's internal RAM.
- **Time is in the machine's cycles.** At the start of a line, ANTIC says which of its 114 cycles it takes. The 6502 is counted in its own cycles, and they are turned into places in the line when it uses a chip. It is run up to the next time that anything could happen. After a write to a chip it stops, and that is worked out again.
- **WSYNC is to the cycle.** The 6502 does one more cycle after writing to it, then stops until 105.
- In turbo the 6502 has more cycles for each of its own. Everything else is as it was.
- `atari5200_cartridge.c` works out a cartridge's kind : by a `.car` header, or its size. For 16K it looks at each `JSR` in it. Most go to the start of a routine, which has the end of another just before it, and in the wrong layout they don't. All 82 in the collection come out right, so there is no list of checksums. The CRC-32 is in the log.
- `atari5200_controller.c` joins gamepads, keys, the mouse and scripts, and says where the sticks are. The trak-ball is a stick pushed by how fast the mouse moves.
- `atari5200_video.c` queues lines for core 1, which draws them three times the size. A line that hasn't changed isn't drawn.
- `atari5200_sound.c` queues writes to POKEY for core 1, with their times.
- `atari5200_run.c` keeps it to the right speed, and finds turbo's.
