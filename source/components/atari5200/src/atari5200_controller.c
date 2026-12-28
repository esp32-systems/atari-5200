// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      atari5200_controller.c
//      Purpose :   The 5200's controllers, from gamepads, keys, the mouse and scripts.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A controller has a stick, whose place POKEY measures (0 to 228) once a frame ; a button on each side at the bottom, for the
//      GTIA ; and one on each side at the top, 0-9 * #, START, PAUSE and RESET, which POKEY sees of one controller at a time.
//
//      The real stick has no spring, so it stays where it is left : games are written for that. That is horrid with keys, so here
//      it goes to the middle when it is let go, unless asked not to. If it stays, a key or a gamepad's stick moves it along.
//
//      The mouse can be the first controller's stick, and stays where it is left. Or it can be the trak-ball, which looks like a
//      stick that is pushed over by how fast it is turned. Games know one, as it is in the middle even with the power
//      off, when a stick isn't. Keys and gamepads turn it too.
//
//      A real stick can't get to 0 or 228 : it goes from about 6 to 222.
//

#include <string.h>
#include "common_module.h"
#include "keyboard_module.h"
#include "usb_keycodes.h"
#include "atari5200_module.h"

#define MIDDLE          (114)                                                       // As POKEY has it
#define REACH           (108)                                                       // Each way
#define NO_POWER        (228)
#define MOST            (127)                                                       // Of a stick, here
#define SLIDE           (6)                                                         // How far it moves in a frame, if it stays
#define MOUSE_STICK_BY  (3)                                                         // A stick's part for each pixel, x 4
#define BALL_BY         (12)                                                        // and the trak-ball's
#define SELECT          (0x03)                                                      // The GTIA's outputs
#define POWER           (0x04)

typedef struct { uint8_t code,button; } KEYBUTTON;

static const KEYBUTTON arrows[] = {
    { KEY_LEFT,PAD_LEFT },{ KEY_RIGHT,PAD_RIGHT },{ KEY_UP,PAD_UP },{ KEY_DOWN,PAD_DOWN },
    { KEY_X,PAD_FIRE },{ KEY_SPACE,PAD_FIRE },{ KEY_Z,PAD_TOP },{ 0,0 }
};
static const KEYBUTTON letters[] = {
    { KEY_A,PAD_LEFT },{ KEY_D,PAD_RIGHT },{ KEY_W,PAD_UP },{ KEY_S,PAD_DOWN },{ KEY_H,PAD_FIRE },{ KEY_G,PAD_TOP },{ 0,0 }
};
static const struct { const char *name;const KEYBUTTON *keys[2]; } layouts[PAD_LAYOUTS] = {
    { "Arrows 1, WASD 2",{ arrows,letters } },
    { "WASD 1, arrows 2",{ letters,arrows } },
    { "Not used",{ NULL,NULL } }
};

//
//      The keypad. It is the first controller's, or the second's with SHIFT.
//
static const struct { uint8_t code;int8_t key; } keypad[] = {
    { KEY_0,PAD_0 },{ KEY_1,PAD_1 },{ KEY_2,PAD_2 },{ KEY_3,PAD_3 },{ KEY_4,PAD_4 },{ KEY_5,PAD_5 },{ KEY_6,PAD_6 },{ KEY_7,PAD_7 },
    { KEY_8,PAD_8 },{ KEY_9,PAD_9 },{ KEY_KP0,PAD_0 },{ KEY_KP1,PAD_1 },{ KEY_KP2,PAD_2 },{ KEY_KP3,PAD_3 },{ KEY_KP4,PAD_4 },
    { KEY_KP5,PAD_5 },{ KEY_KP6,PAD_6 },{ KEY_KP7,PAD_7 },{ KEY_KP8,PAD_8 },{ KEY_KP9,PAD_9 },
    { KEY_MINUS,PAD_STAR },{ KEY_KPASTERISK,PAD_STAR },{ KEY_EQUAL,PAD_HASH },{ KEY_KPSLASH,PAD_HASH },
    { KEY_F1,PAD_START },{ KEY_ENTER,PAD_START },{ KEY_KPENTER,PAD_START },{ KEY_F2,PAD_PAUSE },{ KEY_PAUSE,PAD_PAUSE },{ KEY_P,PAD_PAUSE },{ KEY_F3,PAD_RESET }
};
#define KEYS            ((int)(sizeof(keypad) / sizeof(keypad[0])))

static PADINPUT pads[PAD_PLAYERS];                                                  // From gamepads,
static struct { uint8_t bits;int key,x,y; } held[PAD_PLAYERS];                      // and scripts
static struct { int x,y;bool isFire,isTop;int key; } now[PAD_PLAYERS];              // What each is
static int layout = 0,mouse = MOUSE_NONE,rightStick = RIGHT_PLAYER2;
static bool isCentring = true;
static int mouseX = 0,mouseY = 0,movedX = 0,movedY = 0,mouseButtons = 0;            // Its place as a stick (x 4), what it has moved since the last frame
static int ballX = 0,ballY = 0;
static uint8_t outputs = 0;

void PADSetGamepad(int n,const PADINPUT *p) { pads[n & 3] = *p; }
void PADHold(int n,uint8_t bits) { held[n & 3].bits = bits; }
void PADHoldKey(int n,int key) { held[n & 3].key = key; }
void PADHoldStick(int n,int x,int y) { held[n & 3].x = x;held[n & 3].y = y; }
void PADSetKeys(int n) { layout = n; }
int PADGetKeys(void) { return layout; }
const char *PADKeysName(int n) { return layouts[n].name; }
void PADSetMouse(int what) { mouse = what;mouseX = mouseY = movedX = movedY = ballX = ballY = 0; }
int PADGetMouse(void) { return mouse; }
void PADSetCentres(int on) { isCentring = on != 0; }
int PADGetCentres(void) { return isCentring; }
void PADSetRight(int what) { rightStick = what; }
int PADGetRight(void) { return rightStick; }

int PADFindKey(char c) {
    static const char names[] = "#0*r987p654s321";                                  // From PAD_HASH
    const char *p = strchr(names,c);
    return (c == '\0' || p == NULL) ? PAD_NONE : (int)(p - names) + PAD_HASH;
}

static int _Limit(int n,int most) { return (n < -most) ? -most : (n > most) ? most : n; }

void PADMoveMouse(int dx,int dy,int buttons) {
    movedX += dx;movedY += dy;mouseButtons = buttons;
    mouseX = _Limit(mouseX + dx * MOUSE_STICK_BY,MOST * 4);mouseY = _Limit(mouseY + dy * MOUSE_STICK_BY,MOST * 4);
    if (buttons & 4) mouseX = mouseY = 0;                                           // The middle one
}

// *******************************************************************************************
//
//                                     What each controller is doing
//
// *******************************************************************************************

/**
 * @brief      POKEY sees the keypad of the one that is chosen, and the sticks.
 */
static void KEEPINRAM(_Wire)(int64_t time) {
    const int sockets = MCHGetPorts(),chosen = outputs & SELECT;
    POKKeypad(&atari.pokey,(chosen < sockets) ? now[chosen].key : PAD_NONE,chosen < sockets && now[chosen].isTop,time);
    for (int n = 0;n < PAD_PLAYERS;n++) {
        const bool isBall = n == 0 && mouse == MOUSE_BALL;
        int x = MIDDLE + now[n].x * REACH / MOST,y = MIDDLE + now[n].y * REACH / MOST;
        if (held[n].x >= 0) { x = held[n].x;y = held[n].y; }
        if (!(outputs & POWER)) x = y = isBall ? MIDDLE : NO_POWER;
        if (n >= sockets) x = y = NO_POWER;
        atari.pokey.pot[n * 2] = x;atari.pokey.pot[n * 2 + 1] = y;
    }
}

void KEEPINRAM(PADSelect)(uint8_t lines,int64_t time) {
    if (((lines ^ outputs) & (SELECT | POWER)) == 0) return;
    outputs = lines;
    _Wire(time);
}

/**
 * @brief      A gamepad's right stick, as the keypad : 5 is in the middle, so that is by its button.
 */
int PADKeypadOf(int x,int y) {
    static const int8_t keys[3][3] = { { PAD_1,PAD_2,PAD_3 },{ PAD_4,PAD_NONE,PAD_6 },{ PAD_7,PAD_8,PAD_9 } };
    #define THIRD(v) (((v) < -MOST / 2) ? 0 : ((v) > MOST / 2) ? 2 : 1)
    return keys[THIRD(y)][THIRD(x)];
}

void PADUpdate(void) {
    const bool isShift = KBDIsUSBKeyDown(KEY_LEFTSHIFT) || KBDIsUSBKeyDown(KEY_RIGHTSHIFT);
    int typed = PAD_NONE;
    if (layout != PAD_LAYOUTS - 1) for (int i = 0;i < KEYS && typed == PAD_NONE;i++) if (KBDIsUSBKeyDown(keypad[i].code)) typed = keypad[i].key;
    for (int n = 0;n < PAD_PLAYERS;n++) {
        const PADINPUT *p = &pads[n];
        uint8_t bits = held[n].bits | p->buttons;
        if (n < 2) for (const KEYBUTTON *k = layouts[layout].keys[n];k != NULL && k->code != 0;k++) if (KBDIsUSBKeyDown(k->code)) bits |= k->button;
        int x = p->x + ((bits & PAD_RIGHT) ? MOST : 0) - ((bits & PAD_LEFT) ? MOST : 0),y = p->y + ((bits & PAD_DOWN) ? MOST : 0) - ((bits & PAD_UP) ? MOST : 0);
        int key = (held[n].key != PAD_NONE) ? held[n].key : p->key;
        if (typed != PAD_NONE && n == (isShift ? 1 : 0)) key = typed;
        if (n == 0 && mouse != MOUSE_NONE) {
            if (mouseButtons & 1) bits |= PAD_FIRE;
            if (mouseButtons & 2) bits |= PAD_TOP;
        }
        if (n == 0 && mouse == MOUSE_BALL) {                                        // Two frames together, as a mouse's movement is lumpy
            ballX = (ballX + movedX * BALL_BY) / 2;ballY = (ballY + movedY * BALL_BY) / 2;
            x += ballX;y += ballY;
        } else if (n == 0 && mouse == MOUSE_STICK) { x += mouseX / 4;y += mouseY / 4; }
        else if (!isCentring) { x = now[n].x + _Limit(x,MOST) * SLIDE / MOST;y = now[n].y + _Limit(y,MOST) * SLIDE / MOST; }
        now[n].x = _Limit(x,MOST);now[n].y = _Limit(y,MOST);
        now[n].isFire = (bits & PAD_FIRE) != 0;now[n].isTop = (bits & PAD_TOP) != 0;now[n].key = key;
        GTISetTrigger(&atari.gtia,n,now[n].isFire && n < MCHGetPorts());
    }
    movedX = movedY = 0;
    _Wire(MCHClock());
}

void PADReset(void) {
    static bool isStarted = false;
    for (int n = 0;n < PAD_PLAYERS && !isStarted;n++) { held[n].key = pads[n].key = PAD_NONE;held[n].x = held[n].y = -1; }
    isStarted = true;outputs = 0;
    for (int n = 0;n < PAD_PLAYERS;n++) { now[n].x = now[n].y = 0;now[n].key = PAD_NONE; }
}
