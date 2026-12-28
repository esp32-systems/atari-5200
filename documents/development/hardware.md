# The machine

Facts about the real one that the code depends on. `sources.md` says where they are from. The tests check most of them, but against this, not against a real console.

It is an Atari 400's chips at other addresses : a 6502 at 1.789773MHz, ANTIC, the GTIA and POKEY, with 16K of RAM. It has no PIA, keyboard or serial devices. It was only made for NTSC : 262 lines of 114 cycles, 59.92 times a second.

## Addresses

| | |
| --- | --- |
| $0000-$3FFF | RAM |
| $4000-$BFFF | The cartridge |
| $C000-$CFFF | The GTIA, every 32 |
| $D400-$D4FF | ANTIC, every 16 |
| $E800-$EFFF | POKEY, every 16 |
| $F800-$FFFF | The ROM, 2K. $F000 is the same |

- **ANTIC isn't at $D500.** Bounty Bob Strikes Back writes there, and goes wrong if it is.
- The cartridge starts at the address in $BFFE. $BFFD is $FF to leave out the title, and otherwise it has the year's second digit, with $BFFC the first.

## Time

- A cycle is two colour clocks, and a colour clock is two high resolution pixels.
- The picture is lines 8 to 247. The vertical blank's NMI is in line 248, and a display list interrupt in the last line of its mode, both at cycle 8.
- **ANTIC takes cycles from the 6502** : 9 a line to refresh the memory, and one for each byte of the display list, players, missiles, the screen and characters.
- Writing to WSYNC stops the 6502 until cycle 105, after one more cycle.

## The controllers

| | |
| --- | --- |
| The stick | Two of POKEY's pots, which count to 228. It goes from about 6 to 222, and the middle is about 114. It has no spring |
| The bottom button | The GTIA's TRIG0 to TRIG3 |
| The keypad | POKEY's keyboard. Bits 1 to 4 of its code |
| The top button | POKEY's SHIFT, and its BREAK interrupt |

**CONSOL**, the GTIA's four outputs : bits 0 and 1 choose the controller whose keypad and top button POKEY sees. Bit 2 gives the sticks their power : with none they read 228.

| Code | | Code | | Code | | Code | |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 15 | 1 | 14 | 2 | 13 | 3 | 12 | START |
| 11 | 4 | 10 | 5 | 9 | 6 | 8 | PAUSE |
| 7 | 7 | 6 | 8 | 5 | 9 | 4 | RESET |
| 3 | * | 2 | 0 | 1 | # | 0 | Nothing |

- The rest of the code's bits aren't wired, so a key is seen in several places. With the debounce off (SKCTL bit 0), as the ROM has it, a held key interrupts every 32 lines.
- With the debounce on, a real one is said to see no keys. Here it does : see `../limits.md`.
- SKSTAT's "a key is down" is only so for about 3 lines in 32, with the debounce off.
- **The trak-ball** is seen as a stick, pushed by how fast it turns. Its pots read the middle, 114, when a stick's have no power. Games know it by that.

## Cartridges

| | |
| --- | --- |
| 4K, 8K | Over and over, from $8000 |
| 16K, one chip | $8000-$BFFF |
| 16K, two chips | The first 8K at $4000 and $6000, the second at $8000 and $A000 |
| 32K | $4000-$BFFF |
| Bounty Bob, 40K | A 4K window at $4000 and one at $5000, with four banks each, and 8K at $8000 and $A000. $4FF6-$4FF9 choose the first's, and $5FF6-$5FF9 the second's |
| Super Cart, 64K-512K | Banks of 32K. $BFD0-$BFDF choose the lower two bits, by the address's bits 2 and 3, $BFC0-$BFCF the upper two, and $BFE0 up the last bank |

Banks change for reading and for writing.

## The two consoles

The first has four sockets. The second has two, and another ROM. A few early games don't work with that ROM, here or on a real one.
