# Installing the Atari 5200 emulator

The emulator runs on the Olimex ESP32-P4-PC board, or on a Windows or Linux PC. Either way you need two things: the emulator itself, and the console's ROM. It is not included, because it is copyright. The file `roms.md` says what it is. Games aren't included either.

## Installing it on the board

You need the file `atari-5200-board.bin`. You copy it to the board over USB with a program called esptool.

1. Go to https://github.com/espressif/esptool/releases and download the file for your computer. Its name includes `windows`, `linux` or `macos`.
2. Unpack it into a folder, and copy `atari-5200-board.bin` into the folder that contains the esptool program.
3. Plug a USB cable into your PC and the board's USB-C socket.
4. Open a terminal in that folder. On Windows, open the folder in Explorer, type `cmd` in the address bar and press Enter.
5. On Windows, type:

   ```
   esptool.exe write-flash 0 atari-5200-board.bin
   ```

   On Linux or a Mac, type:

   ```
   ./esptool write-flash 0 atari-5200-board.bin
   ```

When it has finished, the board restarts and runs the emulator.

If you build it yourself, the file is `source/atari-5200/build/board/p4/firmware.factory.bin`.

### Adding the ROM and games

1. Put the board's SD card in your PC.
2. Make a folder on it called `systems`, inside that one called `roms`, and inside that one called `atari-5200`.
3. Copy the ROM, `co19156.u8`, into the `atari-5200` folder. (Or `co19156a.a8` : see `roms.md`.)
4. Copy your games (`.a52`, `.bin`, `.car`, or `.zip` files with one in each) into the `atari-5200` folder.
5. Put the card back in the board and restart it. It shows a list of the games.

If the ROM is missing, the screen tells you. Restart the board after adding it.

### If it doesn't work

**esptool can't find the board.** Check that the cable is in the USB-C socket, and that it isn't a cable that only charges. If it still fails, tell esptool which port to use, by putting `--port COM3` (or whichever it is) before `write-flash`. On Windows, Device Manager shows this under "Ports".

**Linux says "Permission denied".** Type the command below, then log out and log in again:

```
sudo usermod -aG dialout $USER
```

**The port is busy.** Close any other program that is using the board, such as a serial terminal.

## Installing it on Windows

There is nothing to install: the emulator runs from its own folder.

1. Unpack the Windows download into a folder, such as `C:\atari-5200`. Keep `atari-5200.exe` and `SDL3.dll` together.
2. In that folder, make a folder called `roms`, and inside that a folder called `atari-5200`.
3. Copy the ROM and your games into it.
4. Double-click `atari-5200.exe`. It shows a list of the games. Choose one with the arrow keys, and press Return.

If the window says that a ROM is missing, it isn't there or has the wrong name. Check it against `roms.md`.

F1 is the START button, the arrow keys are the stick, and X fires. `usage.md` has the rest.
