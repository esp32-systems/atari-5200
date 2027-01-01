// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      control.c
//      Purpose :   Control of the 5200 from the PC, over the serial link.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A program on the PC (source/scripts/control.py) sends commands over the serial
//      link : on the board the USB-C port the log uses, in the runtime a TCP port (-control).
//      They are done by CTLUpdate(), between its frames.
//
//      A command is a line of text : a word, then its arguments, separated by spaces. Every
//      number, and every name or data, is in hex (names and data as two digits a byte), so
//      nothing needs quoting. The reply is a line : "OK", perhaps followed by a space and
//      the answer, or "ERR" and a message.
//
//      HELLO                       Start : the log is turned off. OK ATARI5200CONTROL <version>
//      BYE                         End : the log is turned on again (also after 10s silence).
//      STATUS                      OK <paused> <frames left to run> <frame count>
//      DIR <dir>                   OK <entries> : each <D or F>:<size>:<name>, comma separated
//      READ <file> <offset> <n>    OK <data> : up to n bytes (n up to 4096) from offset
//      WRITE <file> <offset> <data>   Write into an existing file (extending it at its end)
//      ZERO <file> <offset> <n>    Write zeros, as WRITE
//      CREATE <file>               A new empty file (replacing any)
//      DELETE <file>               Delete a file, or an empty directory
//      RENAME <old> <new>
//      MKDIR <dir>
//      REGS                        OK then the 6502's A X Y S P PC
//      SETREG <reg> <value>        One of them
//      PEEK <address> <n>          OK <data> : up to 4096 bytes, as the 6502 sees them now, but not the chips
//      POKE <address> <data>
//      CHIPS                       OK <data> : POKEY's 16 registers as written, its pots, and ANTIC's DMACTL, CHACTL, list
//                                  (low, high), PMBASE, CHBASE, NMIEN, NMIST
//      RESET                       Turn it off and on. (RESET on the controller is KEYPAD's.)
//      CART [<name>]               OK <kind> <banks> <name> : what cartridge is in, or put one in, or - for none, and restart
//      KIND [<n>]                  OK <n> <what it is> : CARKIND's order in atari5200_module.h ; 0 works it out. Then RESET
//      PORTS [<n>]                 OK <n> : the console with 4 sockets, or 2. Then RESET
//      TURBO [<n>]                 OK <n> : the 6502's, 0 or 1
//      JOYSTICK <n> <bits>         Hold a controller, 0 to 3 : 1 up, 2 down, 4 left, 8 right, 10 bottom button, 20 top button
//      STICK <n> <x> <y>           Hold its stick there, 0 to E4 each way (72 is the middle), or let go if there is no place
//      KEYPAD <n> [<key>]          Hold a key, 0-9 * # s(tart) p(ause) r(eset), or let go
//      MOUSEIS [<n>]               OK <n> : 0 not used, 1 the stick, 2 the trak-ball
//      MOUSE <x> <y> [<buttons>]   Move it (16 bits, signed), with buttons down : 1 left, 2 right, 4 middle
//      PAUSE, RESUME               Stop and start it  
//      RUN <frames>                Run that many frames, then pause
//      SPEED [n]                   OK <n> : times real speed, 0 flat out
//      KEYS <modifiers> [codes]    Hold these USB keys (hex pairs, 6 at most), until the next KEYS
//      NETWORK [<in>]              OK <state> <address> : 0 off, 1 broken, 2 no cable, 3 no address,
//                                  4 ready. <in> 0 pretends that the cable is out, 1 in
//      REPORT <type> <id> <data>   Pretend that a USB device sent this : D (its descriptor), G
//                                  (a pad), U (unplugged) or M (mouse). id is its VID and PID
//      STATS                       OK <us> <cycles> <us busy> <frames> <drawn> <free memory>
//      SOUND                       OK <data> : the last 10ms played, 16 bit samples, left, right
//      TASKS                       OK <name>:<core>:<us>, ... since the last TASKS (the board)
//      LINE <y>                    OK <count><colour>... : a line of the display (720), count 3
//                                  digits, colour 6 (red, green, blue) ; or = as the one above
//

#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "control_module.h"
#include "hid_module.h"
#include "hid_module_local.h"
#include "atari5200_module.h"
#include "network_module.h"
#include "keyboard_module.h"
#include "sound_module.h"
#include "storage_module.h"
#include "display_module.h"

#define VERSION         (1)
#define MAX_REPORT      (512)                                                       // and a USB report
#define MAX_DATA        (4096)                                                      // Bytes a command or reply carries
#define LINE_SIZE       (DSP_WIDTH * 9 + 64)                                        // (A LINE, with every pixel different)
#define TIMEOUT_MS      (10000)                                                     // Silence : the log comes back.
#define TIME_SLICE_MS   (20)                                                        // Longest CTLUpdate() runs for

static char *command = NULL;                                                        // The line coming in
static int commandLength = 0;
static char *reply;                                                                 // The line going out
static uint8_t *data;                                                               // (These are malloced : in PSRAM on the board.)
static bool connected = false;
static uint32_t lastCommand;

// *******************************************************************************************
//
//                                      Arguments
//
// *******************************************************************************************

static char *arguments[4];
static int argumentCount;

static bool waiting = false;                                                        // For the ROMs : there is no machine
static bool isNew = false;
#include "control_shared.h"

// *******************************************************************************************
//
//                                      The machine's commands
//
// *******************************************************************************************

static void _Registers(void) {
    const uint8_t values[] = { m6502.a,m6502.x,m6502.y,m6502.s,m6502.p };
    _Reply("OK");
    for (int i = 0;i < 5;i++) _AddText(" %02X",values[i]);
    _AddText(" %04X",m6502.pc);
}

static void _SetRegister(void) {
    static const struct { const char *name;uint8_t *value; } bytes[] = {
        { "A",&m6502.a },{ "X",&m6502.x },{ "Y",&m6502.y },{ "S",&m6502.s },{ "P",&m6502.p }
    };
    uint32_t value;
    if (argumentCount < 3 || !_Number(2,&value)) { _Error("arguments",0);return; }
    char *r = arguments[1];
    for (char *p = r;*p != '\0';p++) *p = toupper(*p);
    bool found = false;
    for (int i = 0;i < 5;i++) if (strcmp(r,bytes[i].name) == 0) { *bytes[i].value = value;found = true; }
    if (strcmp(r,"PC") == 0) { m6502.pc = value;m6502.jammed = false;found = true; }
    if (found) _Reply("OK"); else _Error("register",0);
}

static void _Peek(void) {
    uint32_t address,count;
    if (!_Number(1,&address) || !_Number(2,&count) || count > MAX_DATA) { _Error("arguments",0);return; }
    for (uint32_t i = 0;i < count;i++) data[i] = MEMPeek(address + i);
    _Reply("OK ");
    _AddHex(data,count);
}

static void _Poke(void) {
    uint32_t address;
    int count = _Bytes(2,data,MAX_DATA);
    if (!_Number(1,&address) || count < 0) { _Error("arguments",0);return; }
    for (int i = 0;i < count;i++) MEMPoke(address + i,data[i]);
    _Reply("OK");
}

bool CTLHasNewCartridge(void) { const bool was = isNew;isNew = false;return was; }

static void _Cartridge(void) {
    char name[FS_MAXFILENAMESIZE+1];
    if (argumentCount > 1) {
        if (!_Name(1,name) || !CARInsert((strcmp(name,"-") == 0) ? "" : name)) { _Error(CARProblem(),0);return; }
        MCHPower();isNew = true;
    }
    _Reply("OK");_AddText(" %X",cartridge.kind);_AddText(" %X",cartridge.bank[0]);_AddText("%X ",cartridge.bank[1]);
    _AddHex((const uint8_t *)CARWhere(),strlen(CARWhere()));
}

static void _Kind(void) {
    uint32_t n;
    if (_Number(1,&n) && !CARSetKind(n)) { _Error("it is the wrong size for that",0);return; }
    _Reply("OK");_AddText(" %X ",cartridge.kind);strcat(reply,CARKindName(cartridge.kind));
}

static void _Ports(void) {
    uint32_t n;
    if (_Number(1,&n)) {
        if ((n != 2 && n != 4) || !MCHHasROM(n)) { _Error("it has no ROM",0);return; }
        MCHSetPorts(n);
    }
    _Reply("OK");_AddText(" %X",MCHGetPorts());
}

static void _Turbo(void) {
    uint32_t n;
    if (_Number(1,&n)) MCHSetTurbo(n != 0);
    _Reply("OK");_AddText(" %X",MCHGetTurbo());
}

static void _Mouse(void) {
    uint32_t dx,dy,buttons = 0;
    if (!_Number(1,&dx) || !_Number(2,&dy)) { _Error("numbers",0);return; }
    _Number(3,&buttons);
    PADMoveMouse((int16_t)dx,(int16_t)dy,buttons);
    _Reply("OK");
}

static void _MouseIs(void) {
    uint32_t n;
    if (_Number(1,&n)) { if (n >= PAD_MICE) { _Error("arguments",0);return; } PADSetMouse(n); }
    _Reply("OK");_AddText(" %X",PADGetMouse());
}

static void _Joystick(void) {
    uint32_t n,bits;
    if (!_Number(1,&n) || !_Number(2,&bits) || n >= PAD_PLAYERS || bits > 0x3F) { _Error("arguments",0);return; }
    PADHold(n,bits);
    _Reply("OK");
}

static void _Stick(void) {
    uint32_t n,x,y;
    if (!_Number(1,&n) || n >= PAD_PLAYERS) { _Error("arguments",0);return; }
    if (!_Number(2,&x) || !_Number(3,&y)) PADHoldStick(n,-1,-1);
    else if (x > 228 || y > 228) { _Error("arguments",0);return; }
    else PADHoldStick(n,x,y);
    _Reply("OK");
}

static void _Keypad(void) {
    uint32_t n;
    if (!_Number(1,&n) || n >= PAD_PLAYERS) { _Error("arguments",0);return; }
    const int key = (argumentCount > 2) ? PADFindKey(arguments[2][0]) : PAD_NONE;
    if (argumentCount > 2 && key == PAD_NONE) { _Error("key",0);return; }
    PADHoldKey(n,key);
    _Reply("OK");
}

static void _Speed(void) {
    uint32_t n;
    if (argumentCount > 1) {
        if (!_Number(1,&n) || n > MCH_MAX_SPEED) { _Error("arguments",0);return; }
        MCHSetSpeed(n);
    }
    _Reply("OK");_AddText(" %X",MCHGetSpeed());
}

static void _Run(void) {
    uint32_t frames;
    if (!_Number(1,&frames)) { _Error("arguments",0);return; }
    MCHRunFrames(frames);
    MCHDrawNextFrame();                                                            // (So a picture is of now.)
    _Reply("OK");
}

static void _Chips(void) {
    const ANTIC *a = &atari.antic;
    uint8_t pots[8];
    for (int i = 0;i < 8;i++) pots[i] = atari.pokey.pot[i];
    const uint8_t others[] = { a->dmactl,a->chactl,a->list & 0xFF,a->list >> 8,a->pmbase,a->chbase,a->nmien,a->nmist };
    _Reply("OK ");
    _AddHex(atari.pokey.reg,sizeof(atari.pokey.reg));_AddHex(pots,sizeof(pots));_AddHex(others,sizeof(others));
}

static void _Statistics(void) {
    const MCHSTATISTICS *s = MCHGetStatistics();
    snprintf(reply,LINE_SIZE,"OK %llX %llX %llX %X %X %X",(unsigned long long)COMClockMicroseconds(),
             (unsigned long long)s->cycles,(unsigned long long)s->busy,(unsigned)s->frames,(unsigned)s->drawn,
             (unsigned)COMGetFreeSystemMemory());
}

// *******************************************************************************************
//
//                                      Commands
//
// *******************************************************************************************

static void _Execute(void) {
    argumentCount = 0;                                                              // Split into words.
    char *p = command;
    while (*p != '\0' && argumentCount < 4) {
        while (*p == ' ') p++;
        if (*p == '\0') break;
        arguments[argumentCount++] = p;
        while (*p != ' ' && *p != '\0') p++;
        if (*p == ' ') *p++ = '\0';
    }
    if (argumentCount == 0) return;                                                 // (Blank : no reply.)
    char *word = arguments[0];
    for (char *q = word;*q != '\0';q++) *q = toupper(*q);
    if (strcmp(word,"HELLO") == 0) {
        connected = true;COMSetLogging(false);
        snprintf(reply,LINE_SIZE,"OK ATARI5200CONTROL %d",VERSION);
    } else if (!connected) {                                                        // Anything else first : ignored.
        return;
    } else if (waiting && strcmp(word,"STATUS") == 0) { _Reply("OK 1 0 0");         // Paused
    } else if (waiting && !_IsForFiles(word)) { _Error("it is waiting for its ROMs",0);
    } else if (strcmp(word,"BYE") == 0) { _Reply("OK"); }
    else if (strcmp(word,"STATUS") == 0) { _Reply("OK");_AddText(" %d",MCHIsPaused());_AddText(" %X",MCHFramesLeft());_AddText(" %X",MCHGetStatistics()->frames); }
    else if (strcmp(word,"REGS") == 0) _Registers();
    else if (strcmp(word,"SETREG") == 0) _SetRegister();
    else if (strcmp(word,"PEEK") == 0) _Peek();
    else if (strcmp(word,"POKE") == 0) _Poke();
    else if (strcmp(word,"TURBO") == 0) _Turbo();
    else if (strcmp(word,"JOYSTICK") == 0) _Joystick();
    else if (strcmp(word,"RESET") == 0) { MCHPower();_Reply("OK"); }
    else if (strcmp(word,"CART") == 0) _Cartridge();
    else if (strcmp(word,"KIND") == 0) _Kind();
    else if (strcmp(word,"PORTS") == 0) _Ports();
    else if (strcmp(word,"MOUSE") == 0) _Mouse();
    else if (strcmp(word,"MOUSEIS") == 0) _MouseIs();
    else if (strcmp(word,"STICK") == 0) _Stick();
    else if (strcmp(word,"KEYPAD") == 0) _Keypad();
    else if (strcmp(word,"CHIPS") == 0) _Chips();
    else if (strcmp(word,"PAUSE") == 0) { MCHPause(true);MCHDrawNextFrame();_Reply("OK"); }
    else if (strcmp(word,"RESUME") == 0) { MCHPause(false);_Reply("OK"); }
    else if (strcmp(word,"RUN") == 0) _Run();
    else if (strcmp(word,"SPEED") == 0) _Speed();
    else if (strcmp(word,"STATS") == 0) _Statistics();
    else if (_SharedCommand(word)) { }
    else _Error("unknown command",0);
    strcat(reply,"\n");
    COMSerialWriteBlock((const uint8_t *)reply,strlen(reply));
    if (strcmp(word,"BYE") == 0) { connected = false;COMSetLogging(true); }
}

/**
 * @brief      Do any commands that have come in, for up to 20ms.
 */
void CTLUpdate(void) {
    uint32_t start = COMClock();
    int c;
    if (command == NULL) {
        char *lines = malloc(LINE_SIZE * 2 + MAX_DATA);
        if (lines == NULL) return;
        command = lines;reply = lines + LINE_SIZE;data = (uint8_t *)(lines + LINE_SIZE * 2);
    }
    while (COMClock() - start < TIME_SLICE_MS && (c = COMSerialRead()) >= 0) {
        if (c == '\n' || c == '\r') {
            command[commandLength] = '\0';
            if (commandLength > 0) {
                _Execute();
                lastCommand = COMClock();                                           // (Afterwards, as some take a while.)
            }
            commandLength = 0;
        } else if (commandLength < LINE_SIZE - 1) {
            command[commandLength++] = c;
        }
    }
    if (connected && COMClock() - lastCommand > TIMEOUT_MS) {                       // Gone quiet : the log back.
        connected = false;COMSetLogging(true);
    }
}
