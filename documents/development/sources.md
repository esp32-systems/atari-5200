# Sources

**No code was copied from any source in the first table** : they were read for facts.

| Source | What was taken from it |
| --- | --- |
| [Altirra Hardware Reference Manual](https://www.virtualdub.org/downloads/Altirra%20Hardware%20Reference%20Manual.pdf), by Avery Lee | The 5200's addresses, keypad, sticks, debounce and trak-ball, and how the Super Cart and Bounty Bob change banks |
| [AtariAge's forum, on the 5200's memory map](https://forums.atariage.com/topic/169971-5200-memory-map/) | Where ANTIC and the GTIA answer |
| The console's ROM, disassembled | How it starts a cartridge and reads the keypad |
| Bounty Bob Strikes Back, Claim Jumper, Livewire and others, disassembled where they went wrong | ANTIC isn't at $D500, banks change for writes, and games that leave the debounce on |
| Klaus Dormann's and SingleStepTests' 6502 tests | Tests of each instruction. Downloaded by the test |

Atari800 and Altirra are GPL, and their code wasn't used.

What the ROMs are is in `../roms.md`. They are not free to publish, and aren't in the repository. Nor are the cartridges that it was tried with.

## Code from the owner's other projects

As they were on 28th December 2026.

| | From | |
| --- | --- | --- |
| `antic`, `gtia`, `pokey`, `atari5200_machine.c`, `_video.c`, `_sound.c` | `atari-8-bit` | The 5200's addresses and controllers. No PIA, keyboard, disks or tapes |
| `cpu6502` | `creativision` | It is under the MIT licence. atari-8-bit's is under the GPL |
| `archive`, `input.c`, `menu.c`, `settings.c` | `nes` | The commands and menu are the 5200's |
| `environment`, `runtime`, `scripts`, `control`, `roms`, `display`, `usb`, `hid`, `keyboard`, `sound`, `storage`, `network`, `common` | `atari-8-bit` and `components` | Names changed |

`atari5200_memory.c`, `_cartridge.c` and `_controller.c` are new.

## Code by others

| | |
| --- | --- |
| `display/src/lt8912b.c`, `esp_lcd_lt8912b.h` | Espressif's HDMI bridge driver, Apache 2.0 |
| `common/src/font.c` | The font, from the Neo6502 firmware, MIT |
| `storage/src/usbkey.c` | By Veselin Sladkov and the owner |
| TinyUSB, ESP-IDF, esp_codec_dev | Downloaded when building |

**The licence is MIT** (`LICENSE`), with the parts by others in `NOTICE`.
