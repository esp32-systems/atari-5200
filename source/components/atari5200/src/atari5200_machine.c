// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      atari5200_machine.c
//      Purpose :   The 5200 : its chips, and a frame.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A frame is 262 lines of 114 cycles. ANTIC does each line when it starts, and says which of its cycles are left for the
//      6502. So the 6502 is counted in its own cycles, and they are turned into places in the line when it uses a chip. It is run
//      up to what happens next : the end of the line, an interrupt, or a look at the keypad.
//
//      WSYNC stops it until near the end of the line, where the next is about to be drawn.
//
//      The 6502 looks for interrupts before the last cycle of an instruction. So one that comes in the last two waits for another
//      instruction. ANTIC's come in cycle 8, and start from cycle 10.
//
//      The GTIA's four outputs, a speaker and three switches on Atari's computers, choose whose keypad POKEY sees, and give the
//      sticks their power.
//
//      (From atari-8-bit's atari_machine.c.)
//

#include <string.h>
#include "common_module.h"
#include "atari5200_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define DRAW_LATE       (2)                                                         // Colour clocks from the cycle a register is written in, to it being seen
#define NOTICE          (2)                                                         // Cycles from an interrupt, until the 6502 can take it
#define TURBO_LEAST     (2)                                                         // Times as fast
#define TURBO_MOST      (64)
#define NEVER           (INT64_MAX / 2)
#define WSYNC           (10)                                                        // Registers
#define CONSOL          (31)
#define IS_ANTIC(a)     (((a) >> 8) == 0xD4)

ATARI5200 atari;
static ROMFILE roms[MCH_ROMS];
static int ports = 4;
static int64_t lineStart = 0;
static int used = 0;                                                                // Of the 6502's cycles in this line. In turbo, there are rate for each
static int rate = 1,budget = 0;
static bool running = false;                                                        // The CPU is,
static uint64_t ranFrom = 0;                                                        // and its count of cycles then
static int artifacts = 0;                                                           // As GTIA has it
static bool isHalted = false;                                                       // By WSYNC
static int64_t askedAt = NEVER;                                                     // When POKEY's interrupt went on
static int turboRate = TURBO_LEAST;
static bool turbo = false;

bool MCHHasROM(int n) { return roms[(n == 2) ? ROM_TWO : ROM_FOUR].data != NULL; }
void MCHSetPorts(int n) { ports = (n == 2) ? 2 : 4; }
int MCHGetPorts(void) { return ports; }
void MCHSetArtifacts(int n) { artifacts = n;atari.gtia.artifacts = n; }
int MCHGetArtifacts(void) { return artifacts; }
int MCHLine(void) { return atari.antic.line; }
void MCHSetTurbo(bool on) { turbo = on; }
bool MCHGetTurbo(void) { return turbo; }

/**
 * @brief      After a frame : change turbo's speed for what is left of the time.
 *
 * @param[in]  taken  How long it took, in microseconds
 * @param[in]  most   How long it can
 */
void MCHAdjustTurbo(int taken,int most) {
    if (!turbo || taken <= 0) return;
    int better = turboRate * most / taken;
    if (better > turboRate + 1) better = turboRate + 1;                             // Slowly up, but straight down.
    turboRate = (better < TURBO_LEAST) ? TURBO_LEAST : (better > TURBO_MOST) ? TURBO_MOST : better;
}

// *******************************************************************************************
//
//                                            Time
//
// *******************************************************************************************

/**
 * @return     The cycle in the line of one of the 6502's. Past the end of the line, ANTIC's aren't known yet.
 */
static inline int _CycleOf(int n) {
    n /= rate;
    return (n < atari.antic.free) ? atari.antic.freeAt[n] : ANT_CYCLES + n - atari.antic.free;
}

/**
 * @return     The time of the last cycle of an instruction, that has left this many of what was asked for.
 */
static inline int _Cycle(int left) { return _CycleOf(running ? used + budget - left - 1 : used); }

int64_t KEEPINRAM(MCHClock)(void) { return lineStart + _CycleOf(running ? used + (int)(m6502.totalCycles - ranFrom) : used); } // (It is stopped, in the debugger.)

// *******************************************************************************************
//
//                                         The chips
//
// *******************************************************************************************

/**
 * @brief      POKEY's interrupt, for an instruction that would start now.
 *
 * @param[in]  since  If it has just gone on, that was then
 *
 * @return     true if it is on, but too late for that instruction
 */
static bool KEEPINRAM(_CheckInterrupt)(int64_t now,int64_t since) {
    if (!POKInterrupt(&atari.pokey)) { askedAt = NEVER;M6502SetIRQ(false);return false; }
    if (askedAt == NEVER) askedAt = since;
    const bool isSeen = now >= askedAt + NOTICE;
    M6502SetIRQ(isSeen);
    return !isSeen;
}

uint8_t KEEPINRAM(MCHReadChip)(uint16_t a,int left) {
    const int cycle = _Cycle(left);
    switch (a >> 12) {
        case 0xC:
            GTIRun(&atari.gtia,cycle * 2 + DRAW_LATE);
            return GTIRead(&atari.gtia,a & 31);
        case 0xD:   return IS_ANTIC(a) ? ANTRead(&atari.antic,a & 15,cycle) : 0xFF;
        case 0xE:   return (a >= 0xE800) ? POKRead(&atari.pokey,a & 15,lineStart + cycle) : 0xFF;
        default: {
            const uint8_t d = MEMGet(a);
            CARAccess(a);
            return d;
        }
    }
}

void KEEPINRAM(MCHWriteChip)(uint16_t a,uint8_t d,int left) {
    const int cycle = _Cycle(left);
    const int64_t now = lineStart + cycle;
    if (a < 0xC000) CARAccess(a);
    else if (a < 0xD000) {
        GTIRun(&atari.gtia,cycle * 2 + DRAW_LATE);
        GTIWrite(&atari.gtia,a & 31,d);
        if ((a & 31) == CONSOL) { PADSelect(d,now);M6502StopExecution(); }
    } else if (IS_ANTIC(a)) {
        if ((a & 15) == WSYNC) { isHalted = true;M6502StopExecution(); } else ANTWrite(&atari.antic,a & 15,d);
    } else if (a >= 0xE800) {
        POKWrite(&atari.pokey,a & 15,d,now);
        if ((a & 15) <= POK_STIMER) AUDWrite(a & 15,d,now);
        _CheckInterrupt(now + 1,now);
        M6502StopExecution();                                                       // What happens next may have changed.
    }
}

// *******************************************************************************************
//
//                                          Running
//
// *******************************************************************************************

/**
 * @brief      Run the 6502 up to a cycle of this line. It can go a few past it.
 */
static void KEEPINRAM(_RunTo)(int cycle) {
    const ANTIC *a = &atari.antic;
    while (true) {
        if (isHalted) {                                                             // It goes on when the line gets to where WSYNC lets it.
            int n = used / rate;
            if (n >= a->free) return;                                               // (That is in the next line.)
            if (_CycleOf(used) >= ANT_SYNC_CYCLE) { used = a->free * rate;return; }
            if (cycle < ANT_SYNC_CYCLE) return;
            while (n < a->free && a->freeAt[n] < ANT_SYNC_CYCLE) n++;
            used = (n - 1) * rate;isHalted = false;                                 // It had done one more before it stopped.
        }
        const int at = _CycleOf(used);
        const int64_t now = lineStart + at,due = POKNext(&atari.pokey);
        POKRun(&atari.pokey,now);
        const bool isLate = _CheckInterrupt(now,(due < now) ? due : now);
        if (at >= cycle) return;
        int64_t next = lineStart + cycle;
        if (POKNext(&atari.pokey) < next) next = POKNext(&atari.pokey);
        const int to = (next <= now || isLate) ? at + 1 : (int)(next - lineStart);
        int n = used / rate;
        while (n < a->free && a->freeAt[n] < to) n++;
        budget = isLate ? 1 : n * rate - used;
        if (budget <= 0) budget = 1;
        running = true;ranFrom = m6502.totalCycles;
        #ifdef CPU_DEBUGGER
        const int done = DBGExecute(budget);
        #else
        const int done = M6502Execute(budget);
        #endif
        running = false;
        if (done <= 0 && !COMAppRunning()) return;                                  // Closed, in the debugger
        MCHGetStatistics()->cycles += done;
        used += done;
    }
}

/**
 * @brief      The rest of a line's picture, once the 6502 has done all that it will to it. Most lines are the same as in the last
 *             frame. One with no players is known from what ANTIC sent and the colours, so then it needn't be made at all.
 */
static void KEEPINRAM(_Picture)(int line,bool draw) {
    enum { SIDE = 4 };                                                              // Artifact colours come from the dots each side.
    GTIA *g = &atari.gtia;
    if (GTIIsPlain(g)) {
        if (!draw) return;
        const uint8_t made[12] __attribute__((aligned(4))) = { g->colour[0],g->colour[1],g->colour[2],g->colour[3],g->colour[4],g->prior,
                                     g->playerColour[0],g->playerColour[1],g->playerColour[2],g->playerColour[3],g->artifacts };
        if (!VIDIsWanted(line,g->field + GTI_FIRST - SIDE,GTI_CLOCKS + SIDE * 2,made,sizeof(made))) return;
        GTIRun(g,GTI_LINE);
    } else {
        GTIRun(g,GTI_LINE);
        if (!draw || !VIDIsWanted(line,g->pixels,GTI_PIXELS,NULL,0)) return;
    }
    VIDLine(line,g->pixels);
}

/**
 * @brief      Run a frame.
 *
 * @param[in]  draw  Show it
 */
void KEEPINRAM(MCHRunFrame)(bool draw) {
    ANTIC *a = &atari.antic;
    const int now = turbo ? turboRate : 1;
    PADUpdate();
    for (int line = 0;line < a->lines;line++) {
        const int over = used - a->free * rate;                                     // The last instruction can go past the end of its line.
        const bool isPicture = ANTLine(a,line);
        used = (over > 0) ? over : 0;
        if (line == 0 && now != rate) { used = used / rate * now;rate = now; }
        if (a->hasMissiles) GTISetMissiles(&atari.gtia,a->missile,line);
        for (int i = 0;i < 4 && a->hasPlayers;i++) GTISetPlayer(&atari.gtia,i,a->player[i],line);
        GTIStartLine(&atari.gtia,isPicture ? a->field : NULL);
        const uint8_t why = (line == ANT_LAST_LINE) ? ANT_VBI : ANTIsLastRow(a) ? ANT_DLI : 0;
        if (why != 0) {
            _RunTo(ANT_NMI_CYCLE);
            a->nmist = why;
            const bool isWanted = (a->nmien & why) != 0;
            _RunTo(ANT_NMI_CYCLE + NOTICE);
            if (isWanted) M6502NMI();
        }
        _RunTo(ANT_CYCLES);
        if (isPicture) _Picture(line - ANT_FIRST_LINE,draw);
        lineStart += ANT_CYCLES;
    }
    AUDAdvance(lineStart);
}

void MCHPower(void) {
    const uint8_t *rom = roms[(ports == 2) ? ROM_TWO : ROM_FOUR].data;
    if (rom == NULL) { rom = roms[(ports == 2) ? ROM_FOUR : ROM_TWO].data;ports = 6 - ports; } // It has only the other's.
    MEMReset(rom);
    CARReset();
    ANTSetMemory(&atari.antic,MEMGetAnticPages());
    ANTReset(&atari.antic,MCH_ALL_LINES);
    GTIReset(&atari.gtia,false);MCHSetArtifacts(artifacts);
    POKReset(&atari.pokey,lineStart);
    AUDReset(lineStart);
    PADReset();
    used = 0;isHalted = false;askedAt = NEVER;
    M6502Reset();
    VIDRedraw();
}

bool MCHInitialise(void) { return MEMInitialise() && POKInitialise() && VIDInitialise(); }

/**
 * @brief      Give it its ROMs. They stay where they are.
 */
void MCHSetROMs(const ROMFILE *files) { memcpy(roms,files,sizeof(roms)); }
