// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      input.c
//      Purpose :   Keys that aren't the 5200's, gamepads, the mouse, and presses for tests.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Print Screen    The menu
//      Ctrl-Escape     Turn it off and on
//      Ctrl-F12        Turbo
//
//      A gamepad's left stick, or its cross, is the controller's. Its bottom and right buttons and triggers are the bottom button
//      and the top one. The left button is *, the top one #, the shoulders 1 and 2. Menu is START, View is PAUSE, and pushing the
//      left stick in RESET. The right stick can be the second controller's stick (Robotron and Space Dungeon want two at once, so it
//      is that if there is only one gamepad), or the keypad, where pushing it in is 5.
//
//      -press is for tests : "60:s 70:- 100:rf/l" holds the first controller's START from frame 60 to 70, then right and its bottom
//      button from frame 100, when the second has left. The letters are u d l r, f (bottom button), t (top), and the keypad's
//      0-9 * # s (START) p (PAUSE) e (RESET).
//

#include <stdlib.h>
#include <string.h>
#include "atari5200.h"
#include "atari5200_module.h"
#include "usb_keycodes.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define CTRL            (0x11)                                                      // Either
#define DEAD            (12)                                                        // A stick this near its middle is there
#define FULL            (110)                                                       // and this far out is all the way : cheap ones don't get to 127
#define MOST            (127)
#define PULLED          (64)                                                        // A trigger

static volatile bool powerWanted = false,turboWanted = false;
static const char *presses = NULL;                                                  // What is left of -press

static void _KeyChanged(uint8_t code,uint8_t modifiers,bool isDown) {               // (This is in the keyboard's task.)
    if (!isDown || MENKey(code)) return;
    #ifdef CPU_DEBUGGER
    DBGKeyPressed(code);
    if (DBGIsStopped()) return;                                                     // They are the debugger's.
    #endif
    if (code == KEY_ESC && (modifiers & CTRL)) powerWanted = true;
    if (code == KEY_F12 && (modifiers & CTRL)) turboWanted = true;
}

void INPInitialise(void) { KBDSetKeyHandler(_KeyChanged); }

bool INPStartFile(const char *name) {
    if (!CARInsert(name)) return false;
    MCHPower();
    return true;
}

// *******************************************************************************************
//
//                                      Presses for tests
//
// *******************************************************************************************

#define PRESSES         "udlrft0123456789*#spe/-"

bool INPSetPresses(const char *text) {
    for (const char *p = text;*p != '\0';) {
        if (strtol(p,(char **)&p,10) < 0 || *p++ != ':') return false;
        p += strspn(p,PRESSES);
        if (*p != '\0' && *p++ != ' ') return false;
    }
    presses = text;
    return true;
}

void INPFrame(uint32_t frame) {
    static const char buttons[] = "udlrft";                                         // PAD_xxx, from bit 0
    while (presses != NULL && *presses != '\0') {
        char *p;
        if (frame < strtoul(presses,&p,10)) return;
        uint8_t held[PAD_PLAYERS] = { 0 };
        int key[PAD_PLAYERS] = { PAD_NONE,PAD_NONE,PAD_NONE,PAD_NONE },n = 0;
        for (p++;*p != '\0' && *p != ' ';p++) {
            if (*p == '/' && n < PAD_PLAYERS - 1) { n++;continue; }
            const char *button = strchr(buttons,*p);
            if (button != NULL) held[n] |= 1 << (button - buttons); else if (*p != '-') key[n] = PADFindKey((*p == 'e') ? 'r' : *p);
        }
        for (int i = 0;i < PAD_PLAYERS;i++) { PADHold(i,held[i]);PADHoldKey(i,key[i]); }
        presses = (*p == ' ') ? p + 1 : p;
    }
}

// *******************************************************************************************
//
//                                    Gamepads and the mouse
//
// *******************************************************************************************

/**
 * @return     How far a stick is over, without the part near the middle that isn't steady.
 */
static int _Stick(int n) {
    const int size = abs(n);
    if (size < DEAD) return 0;
    const int over = (size >= FULL) ? MOST : (size - DEAD) * MOST / (FULL - DEAD);
    return (n < 0) ? -over : over;
}

static void _Gamepad(const HIDGAMEPAD *p,PADINPUT *in,PADINPUT *second) {
    static const struct { uint16_t button;int8_t key; } keys[] = {
        { HIDPAD_MENU,PAD_START },{ HIDPAD_VIEW,PAD_PAUSE },{ HIDPAD_LS,PAD_RESET },{ HIDPAD_X,PAD_STAR },{ HIDPAD_Y,PAD_HASH },
        { HIDPAD_LB,PAD_1 },{ HIDPAD_RB,PAD_2 }
    };
    in->x = (p->dx != 0) ? p->dx * MOST : _Stick(p->lx);in->y = (p->dy != 0) ? p->dy * MOST : _Stick(p->ly);
    if ((p->buttons & HIDPAD_A) || p->lt > PULLED) in->buttons |= PAD_FIRE;
    if ((p->buttons & HIDPAD_B) || p->rt > PULLED) in->buttons |= PAD_TOP;
    for (int i = 0;i < (int)(sizeof(keys) / sizeof(keys[0]));i++) if (p->buttons & keys[i].button) in->key = keys[i].key;
    if (PADGetRight() == RIGHT_KEYPAD) {
        const int key = (p->buttons & HIDPAD_RS) ? PAD_5 : PADKeypadOf(p->rx,p->ry);
        if (key != PAD_NONE) in->key = key;
    }
    if (second != NULL && PADGetRight() == RIGHT_PLAYER2) { second->x = _Stick(p->rx);second->y = _Stick(p->ry); }
}

static void _Mouse(void) {
    static int32_t lastX = 0,lastY = 0;
    static bool isKnown = false;
    int32_t x,y,buttons;
    if (!HIDGetMouseMovement(&x,&y)) return;
    HIDGetMouseStatus(NULL,NULL,&buttons);
    if (isKnown) PADMoveMouse(x - lastX,y - lastY,buttons);
    isKnown = true;lastX = x;lastY = y;
}

void INPUpdate(void) {
    PADINPUT in[PAD_PLAYERS];
    const HIDGAMEPAD *other = HIDReadGamepad(1);
    const bool isAlone = other == NULL || !other->connected;
    for (int i = 0;i < PAD_PLAYERS;i++) in[i] = (PADINPUT){ .key = PAD_NONE };
    for (int i = 0;i < PAD_PLAYERS;i++) {
        const HIDGAMEPAD *p = HIDReadGamepad(i);
        if (p != NULL && p->connected) _Gamepad(p,&in[i],(i == 0 && isAlone) ? &in[1] : NULL);
    }
    for (int i = 0;i < PAD_PLAYERS;i++) PADSetGamepad(i,&in[i]);
    _Mouse();
    if (turboWanted) { turboWanted = false;MCHSetTurbo(!MCHGetTurbo()); }
    if (powerWanted) { powerWanted = false;MCHPower(); }
}
