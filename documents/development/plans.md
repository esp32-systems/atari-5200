# The plan

## What the owner asked for

On 28th December 2026 : an emulator of the Atari 5200, of the same design as the others, from atari-8-bit's chips. Accurate cycles, every kind of cartridge from 4K to the Super Carts, chosen by itself. The controllers from gamepads, keys and the mouse, with sticks that go to the middle or don't, the keypad, and the trak-ball. Two and four sockets.

## Decisions

- The chips are copied from `atari-8-bit`, and changed here.
- **The 6502 is CreatiVision's**, so that the licence can be MIT.
- The kind of a 16K cartridge is worked out from its program. A list of checksums was to be the first way, but wasn't needed.
- Sticks go to the middle unless asked not to, as nearly everybody will use keys or a gamepad.
- A gamepad's right stick is the second controller if there is only one gamepad, for Robotron: 2084 and Space Dungeon.
- The mouse isn't used until it is chosen, as moving it by accident would spoil a game.

## Phases

- [x] 1. The framework, renamed, and a local repository
- [x] 2. The machine : memory, chips, cartridges. *Done when the collection's games start*
- [x] 3. The controllers
- [x] 4. The menu, settings, debugger and `control.py`
- [x] 5. Tests
- [x] 6. It fits on the board, and compiles for it with no warnings
- [x] 7. All of the collection run, and its pictures looked at
- [x] 8. The documents
- [ ] 9. Run it on the board
- [ ] 10. GitHub, and version 1.0

## Put off till later

| Question | What was done meanwhile |
| --- | --- |
| A real console sees no key while POKEY's debounce is on, says Altirra's manual, but games converted from Atari's computers want one | The key is seen |
| What is read where nothing is, on a real one | $FF. "B.C.'s Quest For Tires" runs from there, so it would tell |
| Why "HANG (hangs the 5200)" hangs a real one | Nothing. It runs here |
| A line for this in `common/testall.txt`, which is the owner's | None yet : `atari-5200`'s test is `source/tests/atari-5200/run.py` |
