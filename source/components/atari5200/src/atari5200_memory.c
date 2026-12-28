// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      atari5200_memory.c
//      Purpose :   The 5200's memory, and the 6502 built into it.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      There is a pointer for each page, for reading, for writing, and for ANTIC. NULL is what has to be looked at closely : a
//      chip, or a page of a cartridge that changes its banks when it is used.
//
//          $0000-$3FFF     RAM
//          $4000-$BFFF     The cartridge
//          $C000-$CFFF     The GTIA
//          $D400-$D4FF     ANTIC
//          $E800-$EFFF     POKEY
//          $F000-$FFFF     The console's 2K ROM, twice
//
//      Nothing is at $D000, $D500 or $E000. (Bounty Bob Strikes Back writes to $D500, and that mustn't get to ANTIC.)
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "atari5200_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define PAGES           (256)
#define RAM_PAGES       (0x40)
#define CARTRIDGE_END   (0xC0)
#define CHIPS_END       (0xF0)
#define ROM_PAGES       (8)

static uint8_t *ram;
static const uint8_t *readPage[PAGES];
static uint8_t *writePage[PAGES];
static const uint8_t *allPage[PAGES];                                               // The same as readPage, but with those that are watched. NULL is only for chips
static uint8_t nowhere[PAGES],empty[PAGES];

bool MEMInitialise(void) {
    #ifdef RUNTIME
    ram = malloc(RAM_PAGES * PAGES);
    #else
    ram = heap_caps_malloc(RAM_PAGES * PAGES,MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    #endif
    atari.ram = ram;
    memset(empty,0xFF,sizeof(empty));
    return ram != NULL;
}

const uint8_t *const *MEMGetAnticPages(void) { return allPage; }

void KEEPINRAM(MEMMap)(int page,int pages,const uint8_t *from,bool isWatched) {
    for (int p = 0;p < pages;p++) {
        allPage[page + p] = (from == NULL) ? empty : from + p * PAGES;
        readPage[page + p] = isWatched ? NULL : allPage[page + p];
        writePage[page + p] = isWatched ? NULL : nowhere;
    }
}

/**
 * @brief      The machine as it is when it is turned on. The cartridge is put in after this.
 */
void MEMReset(const uint8_t *rom) {
    memset(ram,0,RAM_PAGES * PAGES);
    for (int p = 0;p < PAGES;p++) {
        const bool isChip = p >= CARTRIDGE_END && p < CHIPS_END;
        const uint8_t *from = (p < RAM_PAGES) ? ram + p * PAGES : (p < CARTRIDGE_END) ? empty : isChip ? NULL : rom + (p % ROM_PAGES) * PAGES;
        readPage[p] = allPage[p] = from;
        writePage[p] = (p < RAM_PAGES) ? ram + p * PAGES : isChip ? NULL : nowhere;
    }
}

uint8_t KEEPINRAM(MEMGet)(uint16_t a) {
    const uint8_t *p = allPage[a >> 8];
    return (p == NULL) ? 0xFF : p[a & 0xFF];
}
uint8_t MEMPeek(uint16_t a) { return MEMGet(a); }
void MEMPoke(uint16_t a,uint8_t d) { if (a < RAM_PAGES * PAGES) ram[a] = d; }

// *******************************************************************************************
//
//                                         The 6502
//
// *******************************************************************************************

//
//      How many cycles it will have left is in two of M6502Execute()'s locals. These are for the few accesses that are made in
//      other functions, which are never to a chip.
//
static const int cycles __attribute__((unused)) = 0,opCycles __attribute__((unused)) = 0;

#define LEFT                (cycles - (int)opCycles)
#define M6502_READ(ad)      ({ const uint32_t _a = (ad);const uint8_t *_p = readPage[_a >> 8];uint8_t _v; \
                               if (__builtin_expect(_p != NULL,1)) _v = _p[_a & 0xFF]; \
                               else { _v = MCHReadChip(_a,LEFT);M6502_RELOAD_LINES(); } \
                               _v; })
#define M6502_WRITE(ad,d)   { const uint32_t _a = (ad);uint8_t *_p = writePage[_a >> 8]; \
                              if (__builtin_expect(_p != NULL,1)) _p[_a & 0xFF] = (d); \
                              else { MCHWriteChip(_a,(d),LEFT);M6502_RELOAD_LINES(); } }
#define M6502_FETCH(ad)     ({ const uint32_t _f = (ad);const uint8_t *_q = readPage[_f >> 8]; \
                               __builtin_expect(_q != NULL,1) ? _q[_f & 0xFF] : _FetchClosely(_f); })
#define M6502_READ_ZP(a)    (ram[a])
#define M6502_WRITE_ZP(a,d) { ram[a] = (d); }
#define M6502_READ_STACK(a) (ram[a])
#define M6502_WRITE_STACK(a,d) { ram[a] = (d); }
#define M6502_LOCAL_LINES
#define M6502_THREADED

static uint8_t KEEPINRAM(_FetchClosely)(uint16_t a) {
    if (allPage[a >> 8] == NULL) return 0xFF;
    const uint8_t d = MEMGet(a);
    CARAccess(a);
    return d;
}

#include "m6502_execute.h"
