/* What the Skip prompt names is what skips: random bindings of OK and Cross on the keyboard, the mouse and a virtual gamepad, through the real
 * input layer. The input pc_glyph_ok gives is held for three seconds and OK must be held in every pass, then let go. What a device has for OK is
 * worked out here from the names bound, and a gamepad's picture is read back by a table of this file. */
#include "features/glyphs.h"
#include "features/input/bind.h"
#include "features/input/input.h"
#include "features/input/input_sdl.h"
#include "pad.h"
#include "pad_sdl.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "pc_skip_ok.c:%d: %s (%s)\n", __LINE__, #c, about); exit(1); } } while (0)

enum { NONE = 0, HOLD = 180, TRIALS = 4000 };
static const char *const keys[] = {"none", "Z", "Space", "Return", "F5", "Left Shift", "Up", "Keypad 3"};
static const char *const mice[] = {"none", "left", "right", "middle", "x1", "button9", "wheel_up", "wheel_down"};
static const char *const pads[] = {"none", "a", "b", "x", "y", "leftshoulder", "right_trigger", "back"};
static const char *const labels[] = {"?", "A", "B", "X", "Y", "LB", "RT", "Vw"};       /* the letters of the layout asked for here */
static const char *const *const names[PC_BIND_COLUMNS] = {keys, mice, pads};
enum { NAMES = 8, WHEEL = 6 };

static PcPadSource source;
static SDL_Joystick *joy;
static SDL_JoystickID ours;
static char about[256] = "start";
static u32 rng = 20;

PcPadSource pc_pad_set_source(PcPadSource s) { source = s; return NULL; }
GlyphLayout pc_glyph_layout(void) { return GLYPH_YBAX; }
void pc_glyph_refresh(void) {}
static bool admit(SDL_JoystickID id, void *user) { (void)user; return id == ours; }

static int any(int n) {
    rng = rng * 1664525u + 1013904223u;
    return (int)((rng >> 16) % (u32)n);
}

static void pump(void) {
    SDL_Event e;

    SDL_UpdateJoysticks();
    while (SDL_PollEvent(&e)) pc_pad_sdl_handle_event(&e);
}

/* Presses or lets go input `n` of a column's names; a wheel turns one notch for each press. */
static void press(int column, int n, bool down) {
    SDL_Event e = {0};

    if (column == PC_BIND_KEYBOARD) {
        e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        e.key.scancode = SDL_GetScancodeFromName(keys[n]);
        e.key.down = down;
    } else if (column == PC_BIND_MOUSE && n >= WHEEL) {
        if (!down) return;
        e.type = SDL_EVENT_MOUSE_WHEEL;
        e.wheel.y = n == WHEEL ? 1.0f : -1.0f;
    } else if (column == PC_BIND_MOUSE) {
        static const u8 buttons[] = {0, SDL_BUTTON_LEFT, SDL_BUTTON_RIGHT, SDL_BUTTON_MIDDLE, SDL_BUTTON_X1, 9};

        e.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.button = buttons[n];
        e.button.down = down;
    } else {
        static const int buttons[] = {-1, SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
                                      SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, -1, SDL_GAMEPAD_BUTTON_BACK};

        if (buttons[n] >= 0) SDL_SetJoystickVirtualButton(joy, buttons[n], down);
        else SDL_SetJoystickVirtualAxis(joy, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, down ? 32767 : -32768);
        pump();
        return;
    }
    pc_pad_sdl_handle_event(&e);
}

/* Passes of two vertical blanks; how many of them had OK held */
static int held(int vblanks) {
    int n = 0;

    for (int i = 0; i < vblanks; i += 2) {
        (void)source();
        (void)source();
        pc_input_pass();
        n += pc_input_ok_held();
    }
    return n;
}

static void plug_in(void) {
    SDL_VirtualJoystickDesc desc;

    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = 6;
    desc.nbuttons = 15;
    ours = SDL_AttachVirtualJoystick(&desc);
    REQUIRE(ours != 0 && (joy = SDL_OpenJoystick(ours)) != NULL);
    SDL_SetJoystickVirtualAxis(joy, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768);
    SDL_SetJoystickVirtualAxis(joy, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768);
}

int main(void) {
    static const char *const columns[] = {"keyboard", "mouse", "gamepad"};
    int count[PC_BIND_COLUMNS] = {0}, nothing = 0, other = 0, wheel = 0;

    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    REQUIRE(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD));
    pc_pad_sdl_set_admit_filter(admit, NULL);
    plug_in();
    REQUIRE(pc_pad_sdl_init() == 0 && source != NULL);
    pump();
    REQUIRE(pc_pad_sdl_gamepad_count() == 1);
    pc_pad_sdl_handle_event(&(SDL_Event){.type = SDL_EVENT_WINDOW_FOCUS_GAINED});
    pc_input_want(PC_INPUT_SKIP, PC_INPUT_OK);

    for (int trial = 0; trial < TRIALS; trial++) {
        int ok[PC_BIND_COLUMNS], cross[PC_BIND_COLUMNS], has[PC_BIND_COLUMNS], hand = any(PC_BIND_COLUMNS), input, column, n = NONE, at;
        Glyph glyph;

        pc_input_scheme(any(2));
        pc_input_set_screen(PC_INPUT_PLAY);
        at = snprintf(about, sizeof(about), "trial %d, %s in hand", trial, columns[hand]);
        for (int c = 0; c < PC_BIND_COLUMNS; c++) {
            int own = any(2);

            cross[c] = any(NAMES);
            ok[c] = own ? any(NAMES) : -1;
            REQUIRE(pc_bind_apply((PcBindColumn)c, PC_PAD_CROSS, names[c][cross[c]]) == 0);
            REQUIRE(pc_bind_apply((PcBindColumn)c, PC_INPUT_OK_BIT, own ? names[c][ok[c]] : "") == 0);
            /* without an input of its own OK is Cross's; the mouse has its left button */
            has[c] = own ? ok[c] : c == PC_BIND_MOUSE ? 1 : cross[c];
            at += snprintf(about + at, sizeof(about) - (size_t)at, ", %s: OK %s Cross %s", columns[c], own ? names[c][ok[c]] : "default",
                           names[c][cross[c]]);
        }
        /* the device used last, by an input that is nothing here */
        if (hand == PC_BIND_KEYBOARD) {
            pc_pad_sdl_handle_event(&(SDL_Event){.key = {.type = SDL_EVENT_KEY_DOWN, .scancode = SDL_SCANCODE_F7, .down = true}});
            pc_pad_sdl_handle_event(&(SDL_Event){.key = {.type = SDL_EVENT_KEY_UP, .scancode = SDL_SCANCODE_F7}});
        } else if (hand == PC_BIND_MOUSE) {
            pc_pad_sdl_handle_event(&(SDL_Event){.motion = {.type = SDL_EVENT_MOUSE_MOTION, .xrel = 1.0f}});
        } else {
            SDL_SetJoystickVirtualButton(joy, SDL_GAMEPAD_BUTTON_LEFT_STICK, true);
            pump();
            SDL_SetJoystickVirtualButton(joy, SDL_GAMEPAD_BUTTON_LEFT_STICK, false);
            pump();
        }
        pc_input_set_screen(PC_INPUT_TEXT);
        REQUIRE(held(8) == 0);

        column = pc_glyph_ok(&input, &glyph);
        if (has[PC_BIND_KEYBOARD] == NONE && has[PC_BIND_GAMEPAD] == NONE && (has[PC_BIND_MOUSE] == NONE || has[PC_BIND_MOUSE] >= WHEEL)) {
            nothing++;                                      /* nobody can hold anything: no answer is right */
            continue;
        }
        if (column == PC_BIND_GAMEPAD) {
            for (n = NAMES - 1; n > NONE && strcmp(glyph.label, labels[n]) != 0; n--) {}
        } else {
            for (n = NAMES - 1; n > NONE && pc_bind_input((PcBindColumn)column, names[column][n]) != input; n--) {}
        }
        REQUIRE(n != NONE && n == has[column]);
        REQUIRE(column != PC_BIND_MOUSE || n < WHEEL);
        if (has[hand] != NONE && !(hand == PC_BIND_MOUSE && has[hand] >= WHEEL)) REQUIRE(column == hand);
        press(column, n, true);
        REQUIRE(held(HOLD + 20) == (HOLD + 20) / 2);
        press(column, n, false);
        (void)held(4);
        REQUIRE(held(8) == 0);
        count[column]++;

        /* another input of the column holds nothing */
        n = 1 + any(NAMES - 1);
        if (n != has[column] && !(column == PC_BIND_MOUSE && (n >= WHEEL || (ok[column] < 0 && n == cross[column])))) {
            press(column, n, true);
            REQUIRE(held(20) == 0);
            press(column, n, false);
            (void)held(4);
            other++;
        }
        /* and a wheel that is OK, turned a notch every four passes, is let go between the notches: why it is not named while there is anything
         * else. Only a notch in every pass (30 a second) holds it. */
        if (has[PC_BIND_MOUSE] >= WHEEL) {
            for (int passes = 4; passes >= 1; passes -= 3) {
                int most = 0, run = 0;

                for (int i = 0; i < HOLD / 2; i++) {
                    if (i % passes == 0) press(PC_BIND_MOUSE, has[PC_BIND_MOUSE], true);
                    run = held(2) ? run + 1 : 0;
                    if (run > most) most = run;
                }
                REQUIRE(passes == 1 ? most == HOLD / 2 : most < passes);
                (void)held(60);
            }
            wheel++;
        }
    }
    printf("pc-skip-ok: keyboard=%d mouse=%d gamepad=%d other=%d wheel=%d nothing=%d\n", count[0], count[1], count[2], other, wheel, nothing);
    return 0;
}
