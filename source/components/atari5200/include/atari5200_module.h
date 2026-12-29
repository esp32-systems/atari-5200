// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      atari5200_module.h
//      Purpose :   The Atari 5200 : everything that its parts, the application and control.c use.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "cpu6502.h"
#include "antic_module.h"
#include "gtia_module.h"
#include "pokey_module.h"
#include "roms_module.h"

#define MCH_NAME        "atari-5200"                                                // Its settings' file
#define MCH_DIRECTORY   "atari-5200"                                                // Its games, and its ROM, in STG_ROMS
#define MCH_MAX_SPEED   (16)
#define MCH_LINES       (ANT_LAST_LINE - ANT_FIRST_LINE)
#define MCH_ALL_LINES   (262)
#define MCH_CLOCK       (1789773)                                                   // Cycles a second

enum { ROM_FOUR,ROM_TWO,MCH_ROMS };                                                 // The console with four sockets for controllers, and the later one with two

typedef struct {
    ANTIC antic;
    GTIA gtia;
    POKEY pokey;
    uint8_t *ram;                                                                   // 16K
} ATARI5200;
extern ATARI5200 atari;

typedef struct { uint8_t pixels[GTI_PIXELS],line; } __attribute__((aligned(4))) VIDEOLINE;

typedef struct {
    uint64_t cycles,busy;                                                           // CPU cycles, and microseconds
    uint32_t frames,drawn;
    int outOfStep;                                                                  // With the display, microseconds. -1 : not kept
} MCHSTATISTICS;

//
//      atari5200_machine.c
//
bool MCHInitialise(void);                                                           // Early, for its memory. false if there isn't enough
void MCHSetROMs(const ROMFILE *roms);                                               // In the order above, before MCHPower(). One may be missing.
void MCHPower(void);                                                                // Turn it off, and on
void MCHSetPorts(int n);                                                            // 4 or 2 : from the next MCHPower()
int MCHGetPorts(void);
bool MCHHasROM(int ports);
void MCHSetArtifacts(int n);                                                        // 0, or 1 or 2 : a television's colours of high resolution's lone dots
int MCHGetArtifacts(void);
void MCHRunFrame(bool draw);
int64_t MCHClock(void);                                                             // Cycles since the start
int MCHLine(void);                                                                  // Where it is in the frame
void MCHSetTurbo(bool on);                                                          // The 6502's
bool MCHGetTurbo(void);
void MCHAdjustTurbo(int taken,int most);
uint8_t MCHReadChip(uint16_t a,int left);                                           // For the CPU : the chips, and pages of a cartridge that change its banks.
void MCHWriteChip(uint16_t a,uint8_t d,int left);                                   // left is how many cycles there will be after this instruction
//
//      atari5200_memory.c
//
bool MEMInitialise(void);
void MEMReset(const uint8_t *rom);
void MEMMap(int page,int pages,const uint8_t *from,bool isWatched);                 // Part of a cartridge. NULL : nothing. Watched : CARAccess() is told
const uint8_t *const *MEMGetAnticPages(void);
uint8_t MEMGet(uint16_t address);                                                   // Whatever is there, if it isn't a chip
uint8_t MEMPeek(uint16_t address);                                                  // The same, for the debugger and control.c
void MEMPoke(uint16_t address,uint8_t d);                                           // RAM only
//
//      atari5200_cartridge.c
//
typedef enum { CAR_AUTOMATIC,CAR_4K,CAR_8K,CAR_16K_ONE,CAR_16K_TWO,CAR_32K,CAR_BOUNTY,CAR_BOUNTY_FIRST,CAR_SUPER,CAR_KINDS } CARKIND;
typedef struct {
    const uint8_t *data;                                                            // NULL for none
    int size;
    CARKIND kind;
    uint32_t sum;                                                                   // CRC-32
    uint8_t bank[2];
} CARTRIDGE;
extern CARTRIDGE cartridge;
bool CARInsert(const char *name);                                                   // A file on the storage, or "" for none
bool CARInsertData(const char *name,const uint8_t *data,int size);                  // (It is copied.)
const char *CARWhere(void);
const char *CARProblem(void);                                                       // Why it couldn't be
void CARReset(void);
void CARAccess(uint16_t a);                                                         // It may change its banks
const char *CARKindName(CARKIND kind);
bool CARSetKind(int kind);                                                          // Not what was worked out. false : it can't be, for its size
int CARGetKind(void);                                                               // CAR_AUTOMATIC, unless it was
void CARGetTitle(char *title);                                                      // What the console shows : 20 characters, and a zero
//
//      atari5200_controller.c
//
#define PAD_PLAYERS     (4)
enum { PAD_UP = 1,PAD_DOWN = 2,PAD_LEFT = 4,PAD_RIGHT = 8,PAD_FIRE = 16,PAD_TOP = 32 };
enum { PAD_NONE = -1,PAD_HASH = 1,PAD_0,PAD_STAR,PAD_RESET,PAD_9,PAD_8,PAD_7,PAD_PAUSE,PAD_6,PAD_5,PAD_4,PAD_START,PAD_3,PAD_2,PAD_1 }; // As POKEY sees them
enum { MOUSE_NONE,MOUSE_STICK,MOUSE_BALL,PAD_MICE };
enum { RIGHT_NONE,RIGHT_PLAYER2,RIGHT_KEYPAD,PAD_RIGHTS };                          // A gamepad's right stick
#define PAD_LAYOUTS     (3)
typedef struct { int8_t x,y;uint8_t buttons;int8_t key; } PADINPUT;                 // -127 to 127, PAD_FIRE and PAD_TOP, and a key or PAD_NONE
void PADReset(void);
void PADUpdate(void);                                                               // Once a frame
void PADSelect(uint8_t lines,int64_t now);                                          // The GTIA's four outputs : which keypad, and if the sticks have power
void PADSetGamepad(int n,const PADINPUT *p);
void PADHold(int n,uint8_t bits);                                                   // PAD_xxx, from control.py or -press
void PADHoldKey(int n,int key);
void PADHoldStick(int n,int x,int y);                                               // What POKEY reads, 0 to 228. -1 to let go
int PADFindKey(char c);                                                             // 0-9 * # s p r, or PAD_NONE
int PADKeypadOf(int x,int y);                                                       // The key that a stick pushed that way is
void PADMoveMouse(int dx,int dy,int buttons);
void PADSetMouse(int what);
int PADGetMouse(void);
void PADSetCentres(int on);                                                         // It goes back to the middle when it is let go
int PADGetCentres(void);
void PADSetRight(int what);
int PADGetRight(void);
void PADSetKeys(int n);
int PADGetKeys(void);
const char *PADKeysName(int n);
//
//      atari5200_run.c
//
bool MCHUpdate(void);                                                               // Run a frame, if it is time for one
void MCHSetSpeed(int times);                                                        // 0 is flat out
int MCHGetSpeed(void);
void MCHPause(bool on);
bool MCHIsPaused(void);
void MCHRunFrames(uint32_t frames);                                                 // Then pause
uint32_t MCHFramesLeft(void);
void MCHDrawNextFrame(void);
int MCHFrameTime(void);                                                             // Microseconds
MCHSTATISTICS *MCHGetStatistics(void);
//
//      atari5200_video.c
//
bool VIDInitialise(void);
bool VIDReady(void);                                                                // The last frame has all been drawn
void VIDFrame(void);                                                                // One has ended
void VIDFlush(void);                                                                // Wait until it has
void VIDRedraw(void);                                                               // All of the next
bool VIDIsWanted(int line,const void *from,int size,const void *more,int moreSize); // Of a frame's lines, each in turn : is what it is made from new ?
void VIDLine(int line,const uint8_t *pixels);
//
//      atari5200_sound.c
//
bool AUDInitialise(int sampleRate);
void AUDReset(int64_t now);
void AUDWrite(int reg,uint8_t d,int64_t now);                                       // POKEY's
void AUDAdvance(int64_t now);
void AUDFill(int16_t *stereo,int frames);
int AUDTake(int16_t *stereo,int most);                                              // For -samples : what there is up to now
