/* M6 exit test 5 (docs/pc-port.md, "Clock and pad"): SDL3 keyboard and gamepad input reaches the pad buffers. Headless: SDL's dummy video
 * driver, synthetic key events through SDL_PushEvent, and a virtual gamepad (SDL_AttachVirtualJoystick) whose buttons and axes this
 * program sets. After each step the clock moves to the next vblank and port 1's four bytes are compared with the psx-spx table (hand-derived:
 * 0 = pressed). Run by `make pc-test`; no window is ever opened, no game data is read. A real controller or keyboard is the user's [U]
 * check, which `pc_padinput --interactive` is (below; the game's main loop is task 12).
 *
 * Isolation: the dummy video driver does not hide the machine's controllers from SDL's joystick layer, so the input layer is given an
 * admission filter (pad_sdl.h) that opens only the virtual pads this program attaches and admits by id, hot-plug included. A real
 * controller plugged in (held buttons and all) cannot change a result; unrelated virtual pads, attached before init and while running,
 * stand in for it and are tested to have no effect.
 *
 *     pc_padinput
 *
 * Prints one summary line `pc-padinput: PASS (N checks, ...)` / `FAIL (...)`; exit 0 / 1 (a check failed) / 2 (SDL3 could not start).
 *
 * Interactive mode, for the real keyboard and controller (the user's check of exit test 5; never part of `make pc-test`, an automated run
 * never uses it):
 *
 *     pc_padinput --interactive [--timeout SECONDS]      (default 60; Escape or closing the window ends it earlier)
 *
 * It opens a small window on SDL's real video driver (a keyboard needs a focused window), every gamepad SDL reports (no admission filter),
 * and runs the pad core on the virtual clock at one vblank per 1/60 s: port 1's four bytes are printed whenever they change, with the
 * buttons they say are held, and shown in the window. It refuses to start unless stdin and stdout are a terminal. Exit 0 (ended by Escape,
 * the window or the timeout), 2 (usage, no terminal, SDL3 or the window could not start). */
#include "psyq/libapi.h"
#include "psyq/libetc.h"

#include "clock.h"
#include "pad.h"
#include "pad_sdl.h"

#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int n_checks, n_failed;

static void check(int ok, const char *what, int line) {
    n_checks++;
    if (!ok) {
        n_failed++;
        fprintf(stderr, "padinput.c:%d: FAILED: %s\n", line, what);
    }
}

#define CHECK(c) check((c) != 0, #c, __LINE__)

static u8 port1[8], port2[8];

/* the clock moves to the next vblank (the pad refresh is at the boundary), pending events are handed to the input layer first, as the
 * frontend's loop does once per frame */
static void frame(void) {
    SDL_Event ev;

    SDL_UpdateGamepads();
    while (SDL_PollEvent(&ev)) {
        pc_pad_sdl_handle_event(&ev);
    }
    pc_clock_advance(pc_clock_ticks_to_vblank());
}

static void expect_bytes(u8 b0, u8 b1, const char *what, int line) {
    int ok = port1[0] == 0x00 && port1[1] == 0x41 && port1[2] == b0 && port1[3] == b1;

    check(ok, what, line);
    if (!ok) {
        fprintf(stderr, "  port 1: %02X %02X %02X %02X, wanted 00 41 %02X %02X\n", port1[0], port1[1], port1[2], port1[3], b0, b1);
    }
    check(port2[0] == 0xFF && port2[1] == 0 && port2[2] == 0 && port2[3] == 0, "port 2 empty", line);
}

#define EXPECT(b0, b1, what) expect_bytes((b0), (b1), (what), __LINE__)

static void key(SDL_Scancode sc, int down) {
    SDL_Event e;

    memset(&e, 0, sizeof(e));
    e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    e.key.scancode = sc;
    e.key.down = down != 0;
    CHECK(SDL_PushEvent(&e));
}

typedef struct {
    SDL_Scancode sc;
    u8 b0, b1;
    const char *what;
} KeyCase;

/* the keyboard defaults of the mapping (pad_sdl.h), each key alone, with the bytes hand-derived from the psx-spx bit table */
static const KeyCase key_cases[] = {
    {SDL_SCANCODE_UP, 0xEF, 0xFF, "Up -> UP"},
    {SDL_SCANCODE_RIGHT, 0xDF, 0xFF, "Right -> RIGHT"},
    {SDL_SCANCODE_DOWN, 0xBF, 0xFF, "Down -> DOWN"},
    {SDL_SCANCODE_LEFT, 0x7F, 0xFF, "Left -> LEFT"},
    {SDL_SCANCODE_Z, 0xFF, 0xBF, "Z -> CROSS"},
    {SDL_SCANCODE_X, 0xFF, 0xDF, "X -> CIRCLE"},
    {SDL_SCANCODE_A, 0xFF, 0x7F, "A -> SQUARE"},
    {SDL_SCANCODE_S, 0xFF, 0xEF, "S -> TRIANGLE"},
    {SDL_SCANCODE_Q, 0xFF, 0xFB, "Q -> L1"},
    {SDL_SCANCODE_W, 0xFF, 0xF7, "W -> R1"},
    {SDL_SCANCODE_1, 0xFF, 0xFE, "1 -> L2"},
    {SDL_SCANCODE_2, 0xFF, 0xFD, "2 -> R2"},
    {SDL_SCANCODE_RETURN, 0xF7, 0xFF, "Enter -> START"},
    {SDL_SCANCODE_KP_ENTER, 0xF7, 0xFF, "Keypad Enter -> START"},
    {SDL_SCANCODE_RSHIFT, 0xFE, 0xFF, "Right Shift -> SELECT"},
    {SDL_SCANCODE_F5, 0xFF, 0xFF, "an unmapped key does nothing"},
};

static void test_keyboard(void) {
    size_t i;

    frame();
    EXPECT(0xFF, 0xFF, "no key");
    for (i = 0; i < sizeof(key_cases) / sizeof(key_cases[0]); i++) {
        key(key_cases[i].sc, 1);
        EXPECT(0xFF, 0xFF, "an event alone changes nothing before the next frame");
        frame();
        expect_bytes(key_cases[i].b0, key_cases[i].b1, key_cases[i].what, __LINE__);
        key(key_cases[i].sc, 0);
        frame();
        EXPECT(0xFF, 0xFF, "release");
    }
    /* chords and the measured cases: L1+START F7 FB, CROSS BF, UP EF */
    key(SDL_SCANCODE_Q, 1);
    key(SDL_SCANCODE_RETURN, 1);
    frame();
    EXPECT(0xF7, 0xFB, "L1+START");
    key(SDL_SCANCODE_Q, 0);
    frame();
    EXPECT(0xF7, 0xFF, "START alone after L1 is released");
    key(SDL_SCANCODE_RETURN, 0);
    frame();
    EXPECT(0xFF, 0xFF, "released");
    /* two keys for one button: held until both are up */
    key(SDL_SCANCODE_RETURN, 1);
    key(SDL_SCANCODE_KP_ENTER, 1);
    frame();
    key(SDL_SCANCODE_RETURN, 0);
    frame();
    EXPECT(0xF7, 0xFF, "START held by the keypad key");
    key(SDL_SCANCODE_KP_ENTER, 0);
    frame();
    EXPECT(0xFF, 0xFF, "START released");
    /* a repeated key-down changes nothing */
    key(SDL_SCANCODE_Z, 1);
    key(SDL_SCANCODE_Z, 1);
    frame();
    EXPECT(0xFF, 0xBF, "CROSS");
    /* losing the window's focus releases every key (no stuck button) */
    {
        SDL_Event e;

        memset(&e, 0, sizeof(e));
        e.type = SDL_EVENT_WINDOW_FOCUS_LOST;
        CHECK(SDL_PushEvent(&e));
    }
    frame();
    EXPECT(0xFF, 0xFF, "focus lost releases the keys");
}

/* the virtual gamepads: type GAMEPAD with 6 axes and 15 buttons gets SDL's default gamepad mapping, button index = SDL_GamepadButton and axis
 * index = SDL_GamepadAxis (LEFTX, LEFTY, RIGHTX, RIGHTY, LEFT_TRIGGER, RIGHT_TRIGGER). `pa` is the main pad (admitted); `pb` a second
 * admitted one; `u1` and `u2` are not admitted: they stand for whatever else is plugged into the machine. */
typedef struct {
    SDL_Joystick *joy;
    SDL_JoystickID id;
} VPad;

static VPad pa, pb, u1, u2;

#define MAX_ADMITTED 4
static SDL_JoystickID admitted[MAX_ADMITTED];
static int n_admitted;

static bool admit_ours(SDL_JoystickID id, void *user) {
    int i;

    (void)user;
    for (i = 0; i < n_admitted; i++) {
        if (admitted[i] == id) {
            return true;
        }
    }
    return false;
}

static void vbutton(VPad *p, SDL_GamepadButton b, int down) {
    CHECK(SDL_SetJoystickVirtualButton(p->joy, (int)b, down != 0));
}

static void vaxis(VPad *p, SDL_GamepadAxis a, int value) {
    CHECK(SDL_SetJoystickVirtualAxis(p->joy, (int)a, (Sint16)value));
}

static void button(SDL_GamepadButton b, int down) {
    vbutton(&pa, b, down);
}

static void axis(SDL_GamepadAxis a, int value) {
    vaxis(&pa, a, value);
}

/* SDL scales a virtual joystick's raw axis (-32768..32767) onto the trigger's 0..32767, so a trigger's gamepad value is reached by searching
 * the raw value that gives it; the test then states the value it means to test, as the input layer sees it */
static void vtrigger(VPad *p, SDL_GamepadAxis a, int value) {
    int raw;
    int found = 0;

    for (raw = 2 * value - 32770; raw <= 2 * value - 32764 && !found; raw++) {
        if (raw < -32768 || raw > 32767) {
            continue;
        }
        vaxis(p, a, raw);
        SDL_UpdateJoysticks();
        found = SDL_GetGamepadAxis(SDL_GetGamepadFromID(p->id), a) == value;
    }
    check(found, "a raw axis value gives the trigger value wanted", __LINE__);
}

static void trigger(SDL_GamepadAxis a, int value) {
    vtrigger(&pa, a, value);
}

typedef struct {
    SDL_GamepadButton b;
    u8 b0, b1;
    const char *what;
} ButtonCase;

static const ButtonCase button_cases[] = {
    {SDL_GAMEPAD_BUTTON_SOUTH, 0xFF, 0xBF, "SOUTH -> CROSS"},
    {SDL_GAMEPAD_BUTTON_EAST, 0xFF, 0xDF, "EAST -> CIRCLE"},
    {SDL_GAMEPAD_BUTTON_WEST, 0xFF, 0x7F, "WEST -> SQUARE"},
    {SDL_GAMEPAD_BUTTON_NORTH, 0xFF, 0xEF, "NORTH -> TRIANGLE"},
    {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, 0xFF, 0xFB, "left shoulder -> L1"},
    {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, 0xFF, 0xF7, "right shoulder -> R1"},
    {SDL_GAMEPAD_BUTTON_BACK, 0xFE, 0xFF, "BACK -> SELECT"},
    {SDL_GAMEPAD_BUTTON_START, 0xF7, 0xFF, "START -> START"},
    {SDL_GAMEPAD_BUTTON_LEFT_STICK, 0xFD, 0xFF, "left stick click -> L3"},
    {SDL_GAMEPAD_BUTTON_RIGHT_STICK, 0xFB, 0xFF, "right stick click -> R3"},
    {SDL_GAMEPAD_BUTTON_DPAD_UP, 0xEF, 0xFF, "D-pad up -> UP"},
    {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, 0xDF, 0xFF, "D-pad right -> RIGHT"},
    {SDL_GAMEPAD_BUTTON_DPAD_DOWN, 0xBF, 0xFF, "D-pad down -> DOWN"},
    {SDL_GAMEPAD_BUTTON_DPAD_LEFT, 0x7F, 0xFF, "D-pad left -> LEFT"},
};

/* plugs in a virtual gamepad; `admit` puts its id on the input layer's list before its hot-plug event is handled */
static int attach_gamepad(VPad *p, const char *name, int admit) {
    SDL_VirtualJoystickDesc desc;
    SDL_JoystickID id;
    SDL_Event ev;

    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = 6;
    desc.nbuttons = 15;
    desc.name = name;
    id = SDL_AttachVirtualJoystick(&desc);
    if (id == 0) {
        fprintf(stderr, "padinput.c: SDL_AttachVirtualJoystick: %s\n", SDL_GetError());
        return -1;
    }
    p->id = id;
    p->joy = SDL_OpenJoystick(id);
    if (p->joy == NULL) {
        fprintf(stderr, "padinput.c: SDL_OpenJoystick: %s\n", SDL_GetError());
        return -1;
    }
    if (admit) {
        if (n_admitted >= MAX_ADMITTED) {
            return -1;
        }
        admitted[n_admitted++] = id;
    }
    /* the hot-plug event reaches the input layer, which opens it as a gamepad if it admits it */
    SDL_UpdateJoysticks();
    while (SDL_PollEvent(&ev)) {
        pc_pad_sdl_handle_event(&ev);
    }
    return 0;
}

/* unplugs a virtual gamepad and lets the input layer see the removal */
static void detach_gamepad(VPad *p) {
    SDL_Event ev;

    SDL_CloseJoystick(p->joy);
    CHECK(SDL_DetachVirtualJoystick(p->id));
    p->joy = NULL;
    SDL_UpdateJoysticks();
    while (SDL_PollEvent(&ev)) {
        pc_pad_sdl_handle_event(&ev);
    }
}

/* every button, both triggers and the left stick held on a pad nobody admitted: what a real controller lying on the desk with a held
 * button looks like to the input layer */
static void hold_everything(VPad *p) {
    int b;

    for (b = 0; b < 15; b++) {
        vbutton(p, (SDL_GamepadButton)b, 1);
    }
    vaxis(p, SDL_GAMEPAD_AXIS_LEFTX, 32767);
    vaxis(p, SDL_GAMEPAD_AXIS_LEFTY, -32768);
    vaxis(p, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 32767);
    vaxis(p, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767);
    SDL_UpdateJoysticks();
}

static void test_gamepad(void) {
    size_t i;

    CHECK(pc_pad_sdl_gamepad_count() == 1);    /* ours; u1, held in every way, was never opened */
    frame();
    EXPECT(0xFF, 0xFF, "gamepad at rest, with an unadmitted pad held in every way beside it");
    for (i = 0; i < sizeof(button_cases) / sizeof(button_cases[0]); i++) {
        button(button_cases[i].b, 1);
        frame();
        expect_bytes(button_cases[i].b0, button_cases[i].b1, button_cases[i].what, __LINE__);
        button(button_cases[i].b, 0);
        frame();
        EXPECT(0xFF, 0xFF, "gamepad button release");
    }

    /* triggers: more than half is pressed, half or less is not (SDL's trigger axis runs 0..32767) */
    trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 16383);
    trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 16383);
    frame();
    EXPECT(0xFF, 0xFF, "triggers just below the threshold");
    trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, PC_PAD_SDL_TRIGGER_MIN);
    frame();
    EXPECT(0xFF, 0xFE, "left trigger at the threshold -> L2");
    trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767);
    frame();
    EXPECT(0xFF, 0xFC, "both triggers -> L2+R2");
    trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 0);
    frame();
    EXPECT(0xFF, 0xFD, "right trigger alone -> R2");
    trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 0);
    frame();
    EXPECT(0xFF, 0xFF, "triggers released");

    /* the left stick as a second D-pad: inside the dead zone nothing, from the threshold on a direction (SDL: up and left are negative) */
    axis(SDL_GAMEPAD_AXIS_LEFTX, 16000);
    axis(SDL_GAMEPAD_AXIS_LEFTY, -16000);
    frame();
    EXPECT(0xFF, 0xFF, "stick inside the dead zone");
    axis(SDL_GAMEPAD_AXIS_LEFTY, -PC_PAD_SDL_STICK_MIN);
    frame();
    EXPECT(0xEF, 0xFF, "stick up -> UP");
    axis(SDL_GAMEPAD_AXIS_LEFTX, PC_PAD_SDL_STICK_MIN);
    frame();
    EXPECT(0xCF, 0xFF, "stick up-right -> UP+RIGHT");
    axis(SDL_GAMEPAD_AXIS_LEFTY, 32767);
    axis(SDL_GAMEPAD_AXIS_LEFTX, -32768);
    frame();
    EXPECT(0x3F, 0xFF, "stick down-left -> DOWN+LEFT");
    axis(SDL_GAMEPAD_AXIS_LEFTX, 0);
    axis(SDL_GAMEPAD_AXIS_LEFTY, 0);
    frame();
    EXPECT(0xFF, 0xFF, "stick released");
    /* the right stick is not a D-pad */
    axis(SDL_GAMEPAD_AXIS_RIGHTX, 32767);
    axis(SDL_GAMEPAD_AXIS_RIGHTY, -32768);
    frame();
    EXPECT(0xFF, 0xFF, "right stick ignored");
    axis(SDL_GAMEPAD_AXIS_RIGHTX, 0);
    axis(SDL_GAMEPAD_AXIS_RIGHTY, 0);

    /* keyboard and gamepad together: ORed; the D-pad button and the stick for the same direction are one press */
    key(SDL_SCANCODE_Z, 1);
    button(SDL_GAMEPAD_BUTTON_DPAD_UP, 1);
    axis(SDL_GAMEPAD_AXIS_LEFTY, -32768);
    frame();
    EXPECT(0xEF, 0xBF, "keyboard + gamepad");
    key(SDL_SCANCODE_Z, 0);
    button(SDL_GAMEPAD_BUTTON_DPAD_UP, 0);
    frame();
    EXPECT(0xEF, 0xFF, "stick still holds UP");
    axis(SDL_GAMEPAD_AXIS_LEFTY, 0);
    frame();
    EXPECT(0xFF, 0xFF, "everything released");
}

/* an unrelated controller plugged in while the program runs (its hot-plug event goes through the same handler) changes nothing: not the count,
 * not a byte, whatever is held on it */
static void test_extra_device(void) {
    CHECK(attach_gamepad(&u2, "padinput unrelated pad 2", 0) == 0);
    CHECK(pc_pad_sdl_gamepad_count() == 1);
    hold_everything(&u2);
    frame();
    EXPECT(0xFF, 0xFF, "an unadmitted pad plugged in while running, everything held on it");
    button(SDL_GAMEPAD_BUTTON_EAST, 1);
    frame();
    EXPECT(0xFF, 0xDF, "our pad still gives its own bytes alone");
    button(SDL_GAMEPAD_BUTTON_EAST, 0);
    frame();
    EXPECT(0xFF, 0xFF, "released");
    detach_gamepad(&u2);    /* its removal event: not ours to close */
    CHECK(pc_pad_sdl_gamepad_count() == 1);
    frame();
    EXPECT(0xFF, 0xFF, "an unadmitted pad unplugged");
}

/* several admitted pads: their buttons are ORed (any pad drives port 1) */
static void test_multi_pad(void) {
    CHECK(attach_gamepad(&pb, "padinput virtual gamepad 2", 1) == 0);
    CHECK(pc_pad_sdl_gamepad_count() == 2);
    frame();
    EXPECT(0xFF, 0xFF, "two pads at rest");
    button(SDL_GAMEPAD_BUTTON_SOUTH, 1);
    vbutton(&pb, SDL_GAMEPAD_BUTTON_EAST, 1);
    frame();
    EXPECT(0xFF, 0x9F, "CROSS on one pad, CIRCLE on the other -> both");
    vbutton(&pb, SDL_GAMEPAD_BUTTON_SOUTH, 1);
    frame();
    EXPECT(0xFF, 0x9F, "CROSS on both pads is one press");
    button(SDL_GAMEPAD_BUTTON_SOUTH, 0);
    frame();
    EXPECT(0xFF, 0x9F, "CROSS still held by the second pad");
    vbutton(&pb, SDL_GAMEPAD_BUTTON_SOUTH, 0);
    vbutton(&pb, SDL_GAMEPAD_BUTTON_EAST, 0);
    vtrigger(&pb, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767);
    vaxis(&pb, SDL_GAMEPAD_AXIS_LEFTY, -32768);
    button(SDL_GAMEPAD_BUTTON_DPAD_RIGHT, 1);
    frame();
    EXPECT(0xCF, 0xFD, "R2 and the stick's UP on the second pad, RIGHT on the first");
    /* the second pad is unplugged while it holds buttons: only its part goes */
    detach_gamepad(&pb);
    CHECK(pc_pad_sdl_gamepad_count() == 1);
    frame();
    EXPECT(0xDF, 0xFF, "the second pad unplugged: the first pad's RIGHT remains");
    button(SDL_GAMEPAD_BUTTON_DPAD_RIGHT, 0);
    frame();
    EXPECT(0xFF, 0xFF, "released");
}

static void test_unplug(void) {
    button(SDL_GAMEPAD_BUTTON_SOUTH, 1);
    frame();
    EXPECT(0xFF, 0xBF, "CROSS held on the gamepad");
    /* the pad is unplugged while a button is down: the input layer closes it, the button is gone */
    detach_gamepad(&pa);
    CHECK(pc_pad_sdl_gamepad_count() == 0);
    frame();
    EXPECT(0xFF, 0xFF, "gamepad unplugged");
}

/* the filter is what isolates the test, not the enumeration: without it the same devices are opened */
static void test_production_enumeration(void) {
    CHECK(attach_gamepad(&u2, "padinput unrelated pad 2", 0) == 0);
    pc_pad_sdl_quit();
    pc_pad_sdl_set_admit_filter(NULL, NULL);
    CHECK(pc_pad_sdl_init() == 0);
    CHECK(pc_pad_sdl_gamepad_count() >= 2);    /* u1 and u2 (up to the 4 slots when real pads come first) */
    pc_pad_sdl_quit();
    pc_pad_sdl_set_admit_filter(admit_ours, NULL);
    CHECK(pc_pad_sdl_init() == 0);
    CHECK(pc_pad_sdl_gamepad_count() == 0);    /* admitted list holds only pads that are detached by now */
    detach_gamepad(&u2);
}

/* --- interactive mode ----------------------------------------------------------------------------------------------------------- */

#define LIVE_DEFAULT_TIMEOUT 60
#define LIVE_MS_PER_FRAME 16    /* one NTSC vblank is 1/59.94 s */

static const struct {
    u16 bit;
    const char *name;
} live_buttons[] = {
    {PC_PAD_UP, "UP"},         {PC_PAD_DOWN, "DOWN"},     {PC_PAD_LEFT, "LEFT"},       {PC_PAD_RIGHT, "RIGHT"},
    {PC_PAD_CROSS, "CROSS"},   {PC_PAD_CIRCLE, "CIRCLE"}, {PC_PAD_SQUARE, "SQUARE"},   {PC_PAD_TRIANGLE, "TRIANGLE"},
    {PC_PAD_L1, "L1"},         {PC_PAD_R1, "R1"},         {PC_PAD_L2, "L2"},           {PC_PAD_R2, "R2"},
    {PC_PAD_START, "START"},   {PC_PAD_SELECT, "SELECT"}, {PC_PAD_L3, "L3"},           {PC_PAD_R3, "R3"},
};

/* the buttons port 1's bytes 2 and 3 say are held (0 = pressed), as "UP CROSS" or "-" */
static void live_names(char *out, size_t size) {
    u16 held = (u16)(~(port1[2] | (port1[3] << 8)));
    size_t n = 0;
    unsigned k;

    out[0] = '-';
    out[1] = 0;
    for (k = 0; k < sizeof(live_buttons) / sizeof(live_buttons[0]); k++) {
        if (held & live_buttons[k].bit) {
            n += (size_t)snprintf(out + n, size - n, "%s%s", n != 0 ? " " : "", live_buttons[k].name);
            if (n >= size) {
                break;
            }
        }
    }
}

static int usage_live(const char *why) {
    fprintf(stderr, "pc-padinput: %s\nusage: pc_padinput --interactive [--timeout SECONDS]   (or no argument: the automated test)\n", why);
    return 2;
}

static int interactive(int argc, char **argv) {
    int timeout = LIVE_DEFAULT_TIMEOUT, i;
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    u8 last[4] = {0xAA, 0xAA, 0xAA, 0xAA};
    Uint64 start;
    int running = 1;
    char names[160], line[240];

    for (i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--timeout") == 0 && i + 1 < argc) {
            char *end;
            long v = strtol(argv[++i], &end, 10);

            if (*end != 0 || v < 1 || v > 3600) {
                return usage_live("--timeout wants a whole number of seconds from 1 to 3600");
            }
            timeout = (int)v;
        } else {
            return usage_live("unknown or incomplete argument");
        }
    }
    if (!isatty(0) || !isatty(1)) {
        return usage_live("--interactive needs a terminal on stdin and stdout (it is for a person at a real keyboard or controller)");
    }
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_AUTO_UPDATE_JOYSTICKS, "0");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        fprintf(stderr, "pc-padinput: SDL_Init: %s\n", SDL_GetError());
        return 2;
    }
    if (!SDL_CreateWindowAndRenderer("pc_padinput (Escape quits)", 560, 120, 0, &window, &renderer)) {
        fprintf(stderr, "pc-padinput: no window: %s\n", SDL_GetError());
        SDL_Quit();
        return 2;
    }
    pc_pad_reset();
    pc_clock_reset();
    ResetCallback();
    InitPAD(port1, 8, port2, 8);
    StartPAD();
    if (pc_pad_sdl_init() != 0) {
        fprintf(stderr, "pc-padinput: pc_pad_sdl_init failed\n");
        SDL_Quit();
        return 2;
    }
    printf("pc_padinput --interactive: video driver %s, %d gamepad(s) open at startup, %d s timeout. Escape or closing the window quits.\n",
           SDL_GetCurrentVideoDriver(), pc_pad_sdl_gamepad_count(), timeout);
    printf("keys: arrows = D-pad, Z X A S = CROSS CIRCLE SQUARE TRIANGLE, Q W = L1 R1, 1 2 = L2 R2, Enter = START, Right Shift = SELECT\n");
    printf("port 1 bytes (00 41 b2 b3; 0 = pressed) are printed whenever they change\n");
    fflush(stdout);
    start = SDL_GetTicks();
    while (running && SDL_GetTicks() - start < (Uint64)timeout * 1000) {
        SDL_Event ev;

        SDL_UpdateGamepads();
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT || (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_ESCAPE)) {
                running = 0;
            }
            if (ev.type == SDL_EVENT_GAMEPAD_ADDED) {
                const char *name = SDL_GetJoystickNameForID(ev.gdevice.which);
                pc_pad_sdl_handle_event(&ev);
                printf("gamepad added: %s (%u), %d gamepad(s) open\n", name ? name : "unknown",
                       (unsigned)ev.gdevice.which, pc_pad_sdl_gamepad_count());
                fflush(stdout);
            } else if (ev.type == SDL_EVENT_GAMEPAD_REMOVED) {
                const char *name = SDL_GetJoystickNameForID(ev.gdevice.which);
                pc_pad_sdl_handle_event(&ev);
                printf("gamepad removed: %s (%u), %d gamepad(s) open\n", name ? name : "unknown",
                       (unsigned)ev.gdevice.which, pc_pad_sdl_gamepad_count());
                fflush(stdout);
            } else {
                pc_pad_sdl_handle_event(&ev);
            }
        }
        pc_clock_advance(pc_clock_ticks_to_vblank());
        live_names(names, sizeof(names));
        snprintf(line, sizeof(line), "port 1: %02X %02X %02X %02X  %s", port1[0], port1[1], port1[2], port1[3], names);
        if (memcmp(last, port1, 4) != 0) {
            memcpy(last, port1, 4);
            printf("%s\n", line);
            fflush(stdout);
        }
        SDL_SetRenderDrawColor(renderer, 24, 24, 32, 255);
        SDL_RenderClear(renderer);
        SDL_SetRenderDrawColor(renderer, 230, 230, 230, 255);
        SDL_RenderDebugText(renderer, 12, 16, line);
        SDL_RenderDebugTextFormat(renderer, 12, 48, "gamepads open: %d   Escape quits", pc_pad_sdl_gamepad_count());
        SDL_RenderPresent(renderer);
        SDL_Delay(LIVE_MS_PER_FRAME);
    }
    printf("pc_padinput --interactive: %s\n", running ? "timeout" : "ended");
    pc_pad_sdl_quit();
    StopPAD();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

int main(int argc, char **argv) {
    Uint32 init;

    if (argc > 1) {
        if (strcmp(argv[1], "--interactive") == 0) {
            return interactive(argc, argv);
        }
        return usage_live("unknown argument");
    }

    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_AUTO_UPDATE_JOYSTICKS, "0");    /* this program pumps them itself, once per frame */
    init = SDL_INIT_VIDEO | SDL_INIT_GAMEPAD;
    if (!SDL_Init(init)) {
        fprintf(stderr, "pc-padinput: SDL_Init: %s\n", SDL_GetError());
        printf("pc-padinput: FAIL (SDL3 did not start: %s)\n", SDL_GetError());
        return 2;
    }
    pc_pad_reset();
    pc_clock_reset();
    ResetCallback();
    InitPAD(port1, 8, port2, 8);
    StartPAD();
    /* only the pads attached below as ours are opened; u1 is plugged in before init, with everything held, and is not ours */
    pc_pad_sdl_set_admit_filter(admit_ours, NULL);
    if (attach_gamepad(&u1, "padinput unrelated pad 1", 0) != 0) {
        printf("pc-padinput: FAIL (the virtual gamepad could not be attached)\n");
        SDL_Quit();
        return 2;
    }
    hold_everything(&u1);
    if (pc_pad_sdl_init() != 0) {
        printf("pc-padinput: FAIL (pc_pad_sdl_init)\n");
        SDL_Quit();
        return 2;
    }
    CHECK(pc_pad_sdl_gamepad_count() == 0);

    test_keyboard();
    if (attach_gamepad(&pa, "padinput virtual gamepad", 1) != 0) {
        printf("pc-padinput: FAIL (the virtual gamepad could not be attached)\n");
        pc_pad_sdl_quit();
        SDL_Quit();
        return 2;
    }
    test_gamepad();
    test_extra_device();
    test_multi_pad();
    test_unplug();
    test_production_enumeration();

    pc_pad_sdl_quit();
    StopPAD();
    SDL_Quit();
    if (n_failed != 0) {
        printf("pc-padinput: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-padinput: PASS (%d checks; SDL %s, dummy video driver, virtual gamepad)\n", n_checks, "3");
    return 0;
}
