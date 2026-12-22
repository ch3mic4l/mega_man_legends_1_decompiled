/* The pad bytes with the 2.0 input layer present and nothing bound to it are those of 1.0.1 (task input20a).
 *
 * base_mask() is a frozen copy of what src/pc/sdl/pad_sdl.c did at 9997f8d6fb (the 1.0.1 merge), with its default bindings. Never change it
 * with pad_sdl.c: it is what pad_sdl.c is compared with. The same random keys, gamepad state, mouse events and focus losses go to both,
 * and port 1's bytes are compared after every frame. */
#include "padinput.h"

#include "pad.h"
#include "pad_sdl.h"

#include <string.h>

typedef struct {
    int source;
    u16 bit;
} BaseMap;

static const BaseMap base_keys[] = {
    {SDL_SCANCODE_UP, PC_PAD_UP},         {SDL_SCANCODE_DOWN, PC_PAD_DOWN},      {SDL_SCANCODE_LEFT, PC_PAD_LEFT},
    {SDL_SCANCODE_RIGHT, PC_PAD_RIGHT},   {SDL_SCANCODE_Z, PC_PAD_CROSS},        {SDL_SCANCODE_X, PC_PAD_CIRCLE},
    {SDL_SCANCODE_A, PC_PAD_SQUARE},      {SDL_SCANCODE_S, PC_PAD_TRIANGLE},     {SDL_SCANCODE_Q, PC_PAD_L1},
    {SDL_SCANCODE_W, PC_PAD_R1},          {SDL_SCANCODE_1, PC_PAD_L2},           {SDL_SCANCODE_2, PC_PAD_R2},
    {SDL_SCANCODE_RETURN, PC_PAD_START},  {SDL_SCANCODE_KP_ENTER, PC_PAD_START}, {SDL_SCANCODE_RSHIFT, PC_PAD_SELECT},
};

static const BaseMap base_buttons[] = {
    {SDL_GAMEPAD_BUTTON_SOUTH, PC_PAD_CROSS},         {SDL_GAMEPAD_BUTTON_EAST, PC_PAD_CIRCLE},
    {SDL_GAMEPAD_BUTTON_WEST, PC_PAD_SQUARE},         {SDL_GAMEPAD_BUTTON_NORTH, PC_PAD_TRIANGLE},
    {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, PC_PAD_L1},    {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, PC_PAD_R1},
    {SDL_GAMEPAD_BUTTON_BACK, PC_PAD_SELECT},         {SDL_GAMEPAD_BUTTON_START, PC_PAD_START},
    {SDL_GAMEPAD_BUTTON_DPAD_UP, PC_PAD_UP},          {SDL_GAMEPAD_BUTTON_DPAD_DOWN, PC_PAD_DOWN},
    {SDL_GAMEPAD_BUTTON_DPAD_LEFT, PC_PAD_LEFT},      {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, PC_PAD_RIGHT},
    {SDL_GAMEPAD_BUTTON_LEFT_STICK, PC_PAD_L3},       {SDL_GAMEPAD_BUTTON_RIGHT_STICK, PC_PAD_R3},
};

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static bool base_down[COUNT(base_keys)];

static u16 base_mask(SDL_Gamepad *pad) {
    int x = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);
    u16 m = 0;
    size_t i;

    for (i = 0; i < COUNT(base_keys); i++) {
        if (base_down[i]) m |= base_keys[i].bit;
    }
    for (i = 0; i < COUNT(base_buttons); i++) {
        if (SDL_GetGamepadButton(pad, (SDL_GamepadButton)base_buttons[i].source)) m |= base_buttons[i].bit;
    }
    if (SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) >= 16384) m |= PC_PAD_L2;
    if (SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) >= 16384) m |= PC_PAD_R2;
    if (x <= -16384) m |= PC_PAD_LEFT;
    if (x >= 16384) m |= PC_PAD_RIGHT;
    if (y <= -16384) m |= PC_PAD_UP;
    if (y >= 16384) m |= PC_PAD_DOWN;
    return m;
}

static u32 rng_state = 0x4D4D4C31u;

static u32 rng(u32 n) {
    rng_state = rng_state * 1664525u + 1013904223u;
    return (rng_state >> 8) % n;
}

/* one random host input, given to SDL and to the frozen copy's key state */
static void random_input(VPad *pad) {
    SDL_Event e;
    size_t i;

    memset(&e, 0, sizeof(e));
    switch (rng(9)) {
    case 0:
    case 1:
        i = rng(COUNT(base_keys));
        base_down[i] = !base_down[i];
        key((SDL_Scancode)base_keys[i].source, base_down[i]);
        break;
    case 2:    /* a key 1.0 has no use for */
        key((SDL_Scancode)(SDL_SCANCODE_F1 + rng(10)), (int)rng(2));
        break;
    case 3:
        vbutton(pad, (SDL_GamepadButton)rng(15), (int)rng(2));
        break;
    case 4:    /* sticks and triggers; the right stick too */
        vaxis(pad, (SDL_GamepadAxis)rng(6), (int)rng(65536) - 32768);
        break;
    case 5:
        e.type = SDL_EVENT_MOUSE_MOTION;
        e.motion.xrel = (float)rng(200) - 100.0f;
        e.motion.yrel = (float)rng(200) - 100.0f;
        CHECK(SDL_PushEvent(&e));
        break;
    case 6:
        e.button.down = rng(2) != 0;
        e.type = e.button.down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.button = (Uint8)(1 + rng(8));
        CHECK(SDL_PushEvent(&e));
        break;
    case 7:
        e.type = SDL_EVENT_MOUSE_WHEEL;
        e.wheel.y = (float)rng(7) - 3.0f;
        CHECK(SDL_PushEvent(&e));
        break;
    default:
        e.type = rng(4) != 0 ? SDL_EVENT_WINDOW_FOCUS_GAINED : SDL_EVENT_WINDOW_FOCUS_LOST;
        if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST) memset(base_down, 0, sizeof(base_down));
        CHECK(SDL_PushEvent(&e));
        break;
    }
}

void test_base_pad(VPad *pad) {
    SDL_Gamepad *gamepad = SDL_GetGamepadFromID(pad->id);
    u16 seen = 0, want;
    u32 step, i;

    CHECK(gamepad != NULL && pc_pad_sdl_gamepad_count() == 1);
    memset(base_down, 0, sizeof(base_down));
    for (step = 0; step < 20000; step++) {
        for (i = rng(4); i != 0; i--) random_input(pad);
        frame();
        want = base_mask(gamepad);
        seen |= want;
        if (pc_pad_sdl_mask() != want || port1[0] != 0x00 || port1[1] != 0x41 || port1[2] != (u8)~want || port1[3] != (u8)(~want >> 8)) {
            break;
        }
    }
    CHECK(step == 20000);       /* else: the first step whose pad bytes are not 1.0's */
    CHECK(seen == 0xFFFF);      /* every button was held at some time */
    for (i = 0; i < COUNT(base_keys); i++) key((SDL_Scancode)base_keys[i].source, 0);
    for (i = 0; i < 15; i++) vbutton(pad, (SDL_GamepadButton)i, 0);
    for (i = 0; i < 4; i++) vaxis(pad, (SDL_GamepadAxis)i, 0);
    vaxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768);
    frame();
    CHECK(pc_pad_sdl_mask() == 0);
}
