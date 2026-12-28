// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   The Atari 5200, on the board and on the PC.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      In the runtime, these options can be given (help.txt has them too) :
//
//          -load <file>        A cartridge from the PC, not the storage : .a52, .bin, .rom, .car, or a .zip with one in it
//          -start <path>       One on the storage
//          -kind <name>        What kind it is, if it is taken for the wrong one : 4k 8k one two 32k bounty bounty2 super
//          -ports <n>          The console with 4 sockets for controllers, or the later one with 2
//          -mouse <what>       none, stick or ball
//          -right <what>       What a gamepad's right stick is : none, two (the second controller) or keypad
//          -stays              Sticks stay where they are left, as real ones do
//          -artifacts          The colours an NTSC television makes of high resolution : -artifacts2 is the other way round
//          -turbo              The 6502 as fast as it will go
//          -speed <n>          Run at n times the speed, 1-16 ; 0 is flat out
//          -frames <n>         Run for n frames, then close
//          -press <text>       What to press, and when : see input.c
//          -screenshot <file>  Save the display (a PPM file on the PC) when it closes
//          -pictures <n> <f>   Save it every n frames too, as f0.ppm, f1.ppm ...
//          -samples <file>     Save the sound : 16 bits, left and right
//          -dump <file>        Save the 16K of RAM when it closes
//          -debug              Start stopped, in the debugger (Scroll Lock)
//

#include "atari5200.h"
#include "atari5200_module.h"
#include "control_module.h"
#include "network_module.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#define FLAT_OUT_US     (14000)
#define REPORT_FRAMES   (500)
#define MOST_LOADED     (1024 * 1024)

static int speed = -1;
static FILE *samples = NULL;                                                        // -samples
static uint32_t framesWanted = 0;
static const char *pictureFile = NULL,*dumpFile = NULL,*picturesFile = NULL,*kindName = NULL;
static uint32_t picturesEvery = 0;

static ROMFILE roms[MCH_ROMS + 1] = { { "co19156.u8",0x0800,true },{ "co19156a.a8",0x0800,true },{ NULL } }; // Either will do
static const char *loadFile = NULL,*startFile = NULL;

/**
 * @return     Which of some words it is, or -1. They end with NULL.
 */
static int _Which(const char *const *words,const char *word) {
    for (int i = 0;words[i] != NULL;i++) if (strcasecmp(words[i],word) == 0) return i;
    LOG("There is no %s",word);
    return -1;
}

static void _Options(void) {
    static const char *const mice[] = { "none","stick","ball",NULL },*const rights[] = { "none","two","keypad",NULL };
    for (int i = 0;i < COMArgumentCount();i++) {
        const char *option = COMArgument(i),*value = COMArgument(i + 1);
        #ifdef CPU_DEBUGGER
        if (strcmp(option,"-debug") == 0) DBGStartStopped();
        #endif
        if (strcmp(option,"-turbo") == 0) MCHSetTurbo(true);
        if (strcmp(option,"-stays") == 0) PADSetCentres(false);
        if (strcmp(option,"-artifacts") == 0) MCHSetArtifacts(1);
        if (strcmp(option,"-artifacts2") == 0) MCHSetArtifacts(2);
        if (value == NULL) continue;
        if (strcmp(option,"-ports") == 0) MCHSetPorts(atoi(value));
        if (strcmp(option,"-mouse") == 0 && _Which(mice,value) >= 0) PADSetMouse(_Which(mice,value));
        if (strcmp(option,"-right") == 0 && _Which(rights,value) >= 0) PADSetRight(_Which(rights,value));
        if (strcmp(option,"-kind") == 0) kindName = value;
        if (strcmp(option,"-speed") == 0) speed = atoi(value);
        if (strcmp(option,"-frames") == 0) framesWanted = atoi(value);
        if (strcmp(option,"-screenshot") == 0) pictureFile = value;
        if (strcmp(option,"-pictures") == 0 && COMArgument(i + 2) != NULL) { picturesEvery = atoi(value);picturesFile = COMArgument(i + 2); }
        if (strcmp(option,"-dump") == 0) dumpFile = value;
        if (strcmp(option,"-press") == 0 && !INPSetPresses(value)) LOG("-press %s makes no sense",value);
        if (strcmp(option,"-load") == 0) loadFile = value;
        if (strcmp(option,"-start") == 0) startFile = value;
        if (strcmp(option,"-samples") == 0) samples = fopen(value,"wb");
    }
}

/**
 * @brief      -load : a cartridge from the PC.
 */
static bool _Load(void) {
    FILE *f = fopen(loadFile,"rb");
    uint8_t *data = (f == NULL) ? NULL : malloc(MOST_LOADED);
    const int size = (data == NULL) ? 0 : (int)fread(data,1,MOST_LOADED,f);
    if (f != NULL) fclose(f);
    if (size == 0) { free(data);LOG("%s can't be loaded",loadFile);return false; }
    const char *name = strrchr(loadFile,'/');
    char where[FS_MAXFILENAMESIZE+1];
    snprintf(where,sizeof(where),"/%s",(name == NULL) ? loadFile : name + 1);
    const bool ok = CARInsertData(where,data,size);
    free(data);
    return ok;
}

/**
 * @brief      Save the display. It isn't drawn again, so it is of the last frame that was.
 */
static bool _SavePicture(const char *name) {
    FILE *f = fopen(name,"wb");
    if (f == NULL) { LOG("Can't write %s",name);return false; }
    fprintf(f,"P6\n%d %d\n255\n",DSP_WIDTH,DSP_HEIGHT);
    const uint8_t *p = DSPGetFrameBuffer();
    for (int i = 0;i < DSP_WIDTH * DSP_HEIGHT;i++,p += 3) { fputc(p[2],f);fputc(p[1],f);fputc(p[0],f); }
    return fclose(f) == 0;
}

/**
 * @brief      Call it before each frame : the next is drawn if it is to be saved, and the last is saved.
 */
static void _Pictures(uint32_t frame) {
    if (picturesEvery != 0 && frame != 0 && frame % picturesEvery == 0) {
        char name[512];
        snprintf(name,sizeof(name),"%s%u.ppm",picturesFile,(unsigned)(frame / picturesEvery - 1));
        _SavePicture(name);
    }
    if ((picturesEvery != 0 && (frame + 1) % picturesEvery == 0) || (pictureFile != NULL && frame + 1 == framesWanted)) MCHDrawNextFrame();
}

static bool _SaveMemory(void) {
    FILE *f = fopen(dumpFile,"wb");
    if (f == NULL) { LOG("Can't write %s",dumpFile);return false; }
    for (int a = 0;a < 0x4000;a++) fputc(MEMPeek(a),f);
    return fclose(f) == 0;
}

/**
 * @brief      While it waits for the first console's ROM : the second's will do.
 */
static void _Waiting(void) {
    static uint32_t last = 0;
    CTLUpdate();
    if (COMClock() - last < 1000) return;
    last = COMClock();
    if (ROMTryAgain(MCH_DIRECTORY,&roms[ROM_TWO])) roms[ROM_FOUR].isOptional = true;
}

/**
 * @brief      One of the two ROMs has to be there. If neither is, wait for one.
 */
static bool _LoadROMs(void) {
    if (!ROMLoad(MCH_DIRECTORY,roms,CTLUpdate)) return false;
    if (roms[ROM_FOUR].data == NULL && roms[ROM_TWO].data == NULL) {
        roms[ROM_FOUR].isOptional = false;
        CTLSetWaiting(true);
        if (!ROMLoad(MCH_DIRECTORY,roms,_Waiting)) return false;
        CTLSetWaiting(false);
    }
    MCHSetROMs(roms);
    return true;
}

static void _SaveSamples(void) {                                                    // -samples : a frame's
    static int16_t buffer[2 * 2048];
    for (int count = 1;count > 0;) { count = AUDTake(buffer,2048);fwrite(buffer,4,count,samples); }
}

#ifdef CPU_DEBUGGER
/**
 * @brief      The machine's own part of the debugger's screen.
 */
static void _Information(int item,const char **name,char *value) {
    static const char *names[] = { "LIN","CY","DL","IR","DMA","NMI","IEN","IST","BNK" };
    *name = names[item];
    switch (item) {
        case 0:     sprintf(value,"%d",MCHLine());break;
        case 1:     sprintf(value,"%d",MCHLine() * ANT_CYCLES + (int)(MCHClock() % ANT_CYCLES));break;
        case 2:     sprintf(value,"%04X",atari.antic.list);break;
        case 3:     sprintf(value,"%02X",atari.antic.instruction);break;
        case 4:     sprintf(value,"%02X",atari.antic.dmactl);break;
        case 5:     sprintf(value,"%02X",atari.antic.nmien);break;
        case 6:     sprintf(value,"%02X",atari.pokey.irqEnabled);break;
        case 7:     sprintf(value,"%02X",atari.pokey.irqWaiting);break;
        case 8:     sprintf(value,"%X %X",cartridge.bank[0],cartridge.bank[1]);break;
    }
}
#endif

int MAINPROGRAM(void) {
    STGInitialise();
    DSPInitialise();
    HIDInitialise();
    SNDInitialise();
    NETInitialise();
    if (!MCHInitialise()) { LOG("Not enough memory");return 1; }
    if (!_LoadROMs()) return 1;
    const bool hasSound = AUDInitialise(SNDGetSampleFrequency());
    INPInitialise();
    #ifdef CPU_DEBUGGER
    DBGSetMachine(MEMPeek,_Information,MCHPower);
    DBGSetIdle(CTLUpdate);                                                          // Commands work in it too.
    #endif
    SETSetVolume(SETGetVolume());
    SETLoad();
    _Options();
    if (hasSound && samples == NULL) SNDSetSource(AUDFill);
    if (loadFile != NULL && !_Load()) { LOG("%s can't be used : %s",loadFile,CARProblem());return 1; }
    if (startFile != NULL && !CARInsert(startFile)) { LOG("%s can't be started : %s",startFile,CARProblem());if (framesWanted != 0) return 1; }
    if (kindName != NULL) {
        static const char *const names[] = { "auto","4k","8k","one","two","32k","bounty","bounty2","super",NULL };
        if (!CARSetKind(_Which(names,kindName))) LOG("It can't be that kind");
    }
    MCHPower();
    if (cartridge.data == NULL && framesWanted == 0) MENChooseCartridge();
    if (speed >= 0) MCHSetSpeed(speed);
    LOG("Atari 5200 started");
    MCHSTATISTICS *s = MCHGetStatistics(),last = *s;
    while (COMAppRunning()) {
        const uint64_t from = COMClockMicroseconds();
        bool enough = false;
        CTLUpdate();
        if (CTLHasNewCartridge()) MENClose();
        if (MENUpdate()) { COMUpdate();continue; }
        INPUpdate();
        while (MCHUpdate()) {
            INPFrame(s->frames);
            _Pictures(s->frames);
            if (samples != NULL) _SaveSamples();
            enough = framesWanted != 0 && s->frames >= framesWanted;
            if (s->frames % REPORT_FRAMES == 0 && framesWanted == 0) {
                LOG("%d%% busy, %d of %d drawn, %dus out of step",
                    (int)((s->busy - last.busy) * 100 / ((uint64_t)REPORT_FRAMES * MCHFrameTime())),
                    (int)(s->drawn - last.drawn),REPORT_FRAMES,s->outOfStep);
                last = *s;
            }
            if (enough || MCHGetSpeed() != 0 || COMClockMicroseconds() - from >= FLAT_OUT_US) break;
        }
        if (enough) break;
        COMUpdate();
    }
    if (samples != NULL) fclose(samples);
    if (pictureFile != NULL && !_SavePicture(pictureFile)) return 1;
    if (dumpFile != NULL && !_SaveMemory()) return 1;
    return 0;
}
