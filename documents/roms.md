# The ROMs

They are copyright, and aren't here.

**`/systems/roms/atari-5200/` on the SD card**, each as a file of its own, with the name it has below.

- They can be sent to a board that is running, even one that is waiting for them : `python3 source/scripts/control.py roms`.
- **On the PC** the "SD card" is the `-storage` directory, so it is `systems/roms/atari-5200/` in that. If they aren't there, `build/roms/atari-5200/`, beside the program, is looked in.

**Either will do.** If only one is there, that is the console it is.

| File | Bytes | What it is | SHA-256 |
| --- | --- | --- | --- |
| `co19156.u8` | 2048 | The console with four sockets for controllers. Use this if you can, as every game works with it | `06b250f18983d058c0f156ce7ee88ae48b6eaf11e6f10f21dccf6ac7ffb6a6af` |
| `co19156a.a8` | 2048 | The one with two | `e6ffcda0c9178f24c34f3751619203bba9b0789e5a5dc7f3814bd0f57937c817` |

The sums are of the files that the owner supplied, on 28th December 2026. They weren't compared with others.

If you have them in a zip file or a directory, whatever they are called, this finds them by their sums and puts them in `build/roms/atari-5200` :

```
python3 source/scripts/getroms.py <zip file or directory>
```

There is no official place to download them. They can be read from a console's own chip, which is U8 on the first console, and A8 on the second.

## Cartridges

They are copyright too, but for some written since by people who give them away. Put them in `/software/atari-5200` on the card, where the menu looks first. They can be anywhere else on it too. `usage.md` has the kinds.
