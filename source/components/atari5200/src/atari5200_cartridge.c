// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      atari5200_cartridge.c
//      Purpose :   Cartridges : what kind each is, and their banks.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A cartridge has the 32K from $4000 to $BFFF, and two lines that say which half is being read. What isn't wired shows the
//      same things again.
//
//          4K, 8K          Over and over, from $8000
//          16K, one chip   $8000-$BFFF. Nothing is at $4000
//          16K, two chips  The first 8K twice, from $4000, and the second twice, from $8000
//          32K             All of it
//          Bounty Bob      40K. A 4K window at $4000 and one at $5000, with four banks each, and 8K twice from $8000. Using $4FF6 to
//                          $4FF9 chooses the first's bank, and $5FF6 to $5FF9 the second's. Files have the 8K at the end, or first
//          Super Cart      64K to 512K, in banks of 32K. Using $BFD0-$BFDF chooses the bank's lower two bits, by bits 2 and 3 of the
//                          address, $BFC0-$BFCF its upper two, and $BFE0 up the last bank : which is what the console looks at first
//
//      A plain file doesn't say which it is. Its size does, but for the two kinds of 16K : there, the code is looked at. Each JSR
//      goes to the start of a routine, which mostly has the end of another before it. With the wrong kind they go to the middle
//      of things. A .car file has a header with its kind.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "common_module.h"
#include "storage_module.h"
#include "archive_module.h"
#include "atari5200_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define HEADER          (16)                                                        // A .car file's
#define K               (1024)
#define LOW             (0x40)                                                      // Pages
#define HIGH            (0x80)
#define READ_SIZE       (65536)
#define MOST_FILE       (1024 * K)
#define TITLE           (0xBFE8)
#define TITLE_SIZE      (20)
#define START           (0xBFFE)

CARTRIDGE cartridge;
static uint8_t *image = NULL;
static CARKIND found = CAR_AUTOMATIC;                                               // What was worked out,
static CARKIND chosen = CAR_AUTOMATIC;                                              // and what was asked for instead
static char where[FS_MAXFILENAMESIZE+1] = "";
static const char *problem = "";

static const struct { const char *name;int least,most; } kinds[CAR_KINDS] = {
    { "Automatic",0,0 },{ "4K",4 * K,4 * K },{ "8K",8 * K,8 * K },{ "16K, one chip",16 * K,16 * K },{ "16K, two chips",16 * K,16 * K },
    { "32K",32 * K,32 * K },{ "Bounty Bob, 40K",40 * K,40 * K },{ "Bounty Bob, 8K first",40 * K,40 * K },{ "Super Cart",64 * K,512 * K }
};

const char *CARWhere(void) { return where; }
const char *CARProblem(void) { return problem; }
const char *CARKindName(CARKIND kind) { return kinds[kind].name; }
int CARGetKind(void) { return chosen; }

static bool _Fails(const char *why) { problem = why;return false; }

static uint8_t *_Allocate(int size) {
    #ifdef RUNTIME
    return malloc(size);
    #else
    return heap_caps_malloc(size,MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
    #endif
}

static uint32_t _Sum(const uint8_t *data,int size) {                                // CRC-32
    uint32_t sum = 0xFFFFFFFF;
    for (int i = 0;i < size;i++) {
        sum ^= data[i];
        for (int bit = 0;bit < 8;bit++) sum = (sum >> 1) ^ ((sum & 1) ? 0xEDB88320 : 0);
    }
    return ~sum;
}

// *******************************************************************************************
//
//                                        What kind is it ?
//
// *******************************************************************************************

/**
 * @return     true if a routine could start here : after an RTS, an RTI or a JMP.
 */
static bool _IsRoutine(const uint8_t *data,int at) { return at >= 3 && (data[at - 1] == 0x60 || data[at - 1] == 0x40 || data[at - 3] == 0x4C); }

/**
 * @brief      16K : one chip, or two ? Which way do more of its JSRs go to routines ?
 */
static CARKIND _WhichChips(const uint8_t *data) {
    int one = 0,two = 0;
    for (int i = 0;i < 16 * K - 2;i++) {
        const int a = data[i + 1] | (data[i + 2] << 8);
        if (data[i] != 0x20 || a < 0x4000 || a >= 0xC000) continue;
        const int inChip = a & (8 * K - 1);
        if (_IsRoutine(data,(a < 0x8000) ? inChip : 8 * K + inChip)) two++;
        if (a >= 0x8000 && _IsRoutine(data,a - 0x8000)) one++;
    }
    const uint8_t start = data[16 * K - 1];
    return ((start >= 0x40 && start < 0x80) || two > one * 2) ? CAR_16K_TWO : CAR_16K_ONE;
}

static CARKIND _WhichKind(const uint8_t *data,int size) {
    switch (size) {
        case 4 * K:     return CAR_4K;
        case 8 * K:     return CAR_8K;
        case 16 * K:    return _WhichChips(data);
        case 32 * K:    return CAR_32K;
        case 40 * K:    {
            const uint8_t start = data[size - 1];                                   // Is the 8K, with where it starts in its last bytes, at the end ?
            return (start >= 0x80 && start < 0xC0) ? CAR_BOUNTY : CAR_BOUNTY_FIRST;
        }
        case 64 * K: case 128 * K: case 256 * K: case 512 * K: return CAR_SUPER;
        default:        return CAR_AUTOMATIC;
    }
}

/**
 * @brief      The kinds in a .car file's header, of which most are for Atari's computers.
 */
static CARKIND _KindInHeader(const uint8_t *header) {
    switch (header[7] | (header[6] << 8) | (header[5] << 16) | (header[4] << 24)) {
        case 4:     return CAR_32K;
        case 6:     return CAR_16K_TWO;
        case 7:     return CAR_BOUNTY;
        case 16:    return CAR_16K_ONE;
        case 19:    return CAR_8K;
        case 20:    return CAR_4K;
        case 71 ... 74: return CAR_SUPER;
        case 159:   return CAR_BOUNTY_FIRST;
        default:    return CAR_AUTOMATIC;
    }
}

bool CARSetKind(int kind) {
    if (kind < 0 || kind >= CAR_KINDS) return false;
    if (kind != CAR_AUTOMATIC && (cartridge.size < kinds[kind].least || cartridge.size > kinds[kind].most)) return false;
    chosen = kind;
    cartridge.kind = (chosen != CAR_AUTOMATIC) ? chosen : found;
    return true;
}

// *******************************************************************************************
//
//                                          Its banks
//
// *******************************************************************************************

static void KEEPINRAM(_MapBank)(void) {
    const uint8_t *data = cartridge.data;
    switch (cartridge.kind) {
        case CAR_BOUNTY: case CAR_BOUNTY_FIRST: {
            const uint8_t *banks = data + ((cartridge.kind == CAR_BOUNTY) ? 0 : 8 * K);
            for (int i = 0;i < 2;i++) {
                const uint8_t *bank = banks + (i * 4 + cartridge.bank[i]) * 4 * K;
                MEMMap(LOW + i * 16,15,bank,false);MEMMap(LOW + i * 16 + 15,1,bank + 15 * 256,true);
            }
            break;
        }
        case CAR_SUPER: {
            const uint8_t *bank = data + (cartridge.bank[0] & (cartridge.size / (32 * K) - 1)) * 32 * K;
            MEMMap(LOW,127,bank,false);MEMMap(LOW + 127,1,bank + 127 * 256,true);
            break;
        }
        default:    break;
    }
}

void CARReset(void) {
    const uint8_t *data = cartridge.data;
    cartridge.bank[0] = cartridge.bank[1] = 0;
    if (data == NULL) return;
    switch (cartridge.kind) {
        case CAR_4K:        for (int p = HIGH;p < 0xC0;p += 0x10) MEMMap(p,16,data,false);break;
        case CAR_8K:        for (int p = HIGH;p < 0xC0;p += 0x20) MEMMap(p,32,data,false);break;
        case CAR_16K_ONE:   MEMMap(HIGH,64,data,false);break;
        case CAR_16K_TWO:   for (int p = LOW;p < 0xC0;p += 0x20) MEMMap(p,32,data + ((p < HIGH) ? 0 : 8 * K),false);break;
        case CAR_32K:       MEMMap(LOW,128,data,false);break;
        case CAR_BOUNTY: case CAR_BOUNTY_FIRST: {
            const uint8_t *fixed = data + ((cartridge.kind == CAR_BOUNTY) ? 32 * K : 0);
            MEMMap(HIGH,32,fixed,false);MEMMap(HIGH + 32,32,fixed,false);
            break;
        }
        case CAR_SUPER:     cartridge.bank[0] = 15;break;
        default:            break;
    }
    _MapBank();
}

void KEEPINRAM(CARAccess)(uint16_t a) {
    const int low = a & 0xFFF;
    if (cartridge.kind == CAR_SUPER) {
        if (a < 0xBFC0) return;
        const int bank = cartridge.bank[0],two = (a >> 2) & 3;
        const int next = (a >= 0xBFE0) ? 15 : (a >= 0xBFD0) ? (bank & 12) | two : (bank & 3) | (two << 2);
        if (next == bank) return;
        cartridge.bank[0] = next;_MapBank();
    } else if (a < 0x6000 && low >= 0xFF6 && low <= 0xFF9) {
        uint8_t *bank = &cartridge.bank[(a >> 12) & 1];
        if (*bank == low - 0xFF6) return;
        *bank = low - 0xFF6;_MapBank();
    }
}

void CARGetTitle(char *title) {
    for (int i = 0;i < TITLE_SIZE;i++) title[i] = (cartridge.data == NULL) ? ' ' : (MEMGet(TITLE + i) & 0x3F) + ' ';
    title[TITLE_SIZE] = '\0';
}

// *******************************************************************************************
//
//                                         Putting it in
//
// *******************************************************************************************

static bool _IsWanted(const char *name,uint32_t size) {
    const char *dot = strrchr(name,'.');
    return dot != NULL && size <= MOST_FILE && (strcasecmp(dot,".a52") == 0 || strcasecmp(dot,".bin") == 0 || strcasecmp(dot,".rom") == 0 || strcasecmp(dot,".car") == 0);
}

bool CARInsertData(const char *name,const uint8_t *data,int size) {
    if (size > HEADER && memcmp(data,"PK\x03\x04",4) == 0) {
        ARCENTRY entry;
        if (!ARCFind(data,size,0,_IsWanted,&entry)) return _Fails("There is no cartridge in the ZIP");
        uint8_t *file = ARCExtract(data,size,&entry);
        if (file == NULL) return _Fails("The ZIP is damaged");
        const bool ok = (entry.size < 4 || memcmp(file,"PK\x03\x04",4) != 0) && CARInsertData(name,file,entry.size);
        free(file);
        return ok;
    }
    CARKIND kind = CAR_AUTOMATIC;
    if (size > HEADER && memcmp(data,"CART",4) == 0) {
        kind = _KindInHeader(data);
        if (kind == CAR_AUTOMATIC) return _Fails("It isn't a 5200's cartridge");
        data += HEADER;size -= HEADER;
        if (size < kinds[kind].least || size > kinds[kind].most) return _Fails("It is the wrong size for its kind");
    }
    const uint32_t sum = _Sum(data,size);
    if (kind == CAR_AUTOMATIC) kind = _WhichKind(data,size);
    if (kind == CAR_AUTOMATIC || (kind == CAR_SUPER && (size & (size - 1)) != 0)) return _Fails("It isn't the size of a 5200's cartridge");
    uint8_t *copy = _Allocate(size);
    if (copy == NULL) return _Fails("There isn't enough memory for it");
    memcpy(copy,data,size);
    free(image);
    image = copy;
    cartridge = (CARTRIDGE){ .data = image,.size = size,.kind = kind,.sum = sum };
    found = kind;chosen = CAR_AUTOMATIC;
    snprintf(where,sizeof(where),"%s",name);
    LOG("Cartridge : %s, %s, CRC %08X",name,kinds[kind].name,(unsigned)sum);
    return true;
}

bool CARInsert(const char *name) {
    if (name[0] == '\0') { free(image);image = NULL;memset(&cartridge,0,sizeof(cartridge));where[0] = '\0';chosen = CAR_AUTOMATIC;return true; }
    const int32_t h = FSOpenMode((char *)name,FSMODE_READ);
    if (h < 0) return _Fails("It can't be read");
    const int32_t size = FSSize(h);
    uint8_t *data = (size > 0 && size <= MOST_FILE) ? _Allocate(size) : NULL;
    bool ok = data != NULL;
    for (int32_t at = 0;at < size && ok;at += READ_SIZE) {
        const int32_t count = (size - at < READ_SIZE) ? size - at : READ_SIZE;
        STGLoading();                                                               // Flash the LED
        ok = FSRead(h,data + at,count) == count;
    }
    FSClose(h);
    ok = ok ? CARInsertData(name,data,size) : _Fails("It can't be read");
    free(data);
    return ok;
}
