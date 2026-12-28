# What it doesn't do

## What it hasn't got

- **PAL.** The 5200 was only sold where television was NTSC.
- The voice and the VCS adapter, which plug into the cartridge's or the expansion socket.
- Kinds of cartridge other than those in `usage.md`.

## What differs

- ANTIC reads a whole line when it starts. A change to the screen's memory in the middle of a line is seen in the next.
- A cartridge's banks change when the 6502 reads or writes the places that change them, but not when it runs instructions from them. No known one does.
- **Keys are seen by programs that leave POKEY's debounce on**, though Altirra's manual says that a real console sees none then. Some games converted from Atari's computers, such as Claim Jumper and Livewire, couldn't be started otherwise.
- What is read where there is nothing is always $FF.
- The colours are worked out, not measured.

## Games that don't work

- **As on a real one**, a few early games don't work on the console with two sockets : Pitfall! and Mountain King don't here. Use the one with four.
- "Magical Fairy Force (Alpha 1)", "B.C.'s Quest For Tires (Atari 8-bit conversion)" and "Boogie Demo" : see `validation.md`.

## Speed

On the board it is at full speed : 60 pictures a second, all of them drawn. Bosconian (512K), Bounty Bob and Robotron use between a third and a half of one of the two processors.
