/* Keyboard and gamepad input for the pad core (pad_sdl.h; docs/pc-port.md, "Clock and pad"). */
#include "pad_sdl.h"

#include <stddef.h>
#include <string.h>

typedef struct {
    int source;    /* an SDL_Scancode or an SDL_GamepadButton */
    u16 bit;       /* the PC_PAD_ bit it presses */
} Mapping;

/* The mapping tables: the only place the assignment is written. */
static Mapping k_keys[] = {
    {SDL_SCANCODE_UP, PC_PAD_UP},
    {SDL_SCANCODE_DOWN, PC_PAD_DOWN},
    {SDL_SCANCODE_LEFT, PC_PAD_LEFT},
    {SDL_SCANCODE_RIGHT, PC_PAD_RIGHT},
    {SDL_SCANCODE_Z, PC_PAD_CROSS},
    {SDL_SCANCODE_X, PC_PAD_CIRCLE},
    {SDL_SCANCODE_A, PC_PAD_SQUARE},
    {SDL_SCANCODE_S, PC_PAD_TRIANGLE},
    {SDL_SCANCODE_Q, PC_PAD_L1},
    {SDL_SCANCODE_W, PC_PAD_R1},
    {SDL_SCANCODE_1, PC_PAD_L2},
    {SDL_SCANCODE_2, PC_PAD_R2},
    {SDL_SCANCODE_RETURN, PC_PAD_START},
    {SDL_SCANCODE_KP_ENTER, PC_PAD_START},
    {SDL_SCANCODE_RSHIFT, PC_PAD_SELECT},
    {SDL_SCANCODE_UNKNOWN, PC_PAD_L3},
    {SDL_SCANCODE_UNKNOWN, PC_PAD_R3},
};

/* Sources after SDL's button range name its two trigger axes. */
#define LEFT_TRIGGER SDL_GAMEPAD_BUTTON_COUNT
#define RIGHT_TRIGGER (SDL_GAMEPAD_BUTTON_COUNT + 1)

static Mapping k_buttons[] = {
    {SDL_GAMEPAD_BUTTON_SOUTH, PC_PAD_CROSS},
    {SDL_GAMEPAD_BUTTON_EAST, PC_PAD_CIRCLE},
    {SDL_GAMEPAD_BUTTON_WEST, PC_PAD_SQUARE},
    {SDL_GAMEPAD_BUTTON_NORTH, PC_PAD_TRIANGLE},
    {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, PC_PAD_L1},
    {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, PC_PAD_R1},
    {SDL_GAMEPAD_BUTTON_BACK, PC_PAD_SELECT},
    {SDL_GAMEPAD_BUTTON_START, PC_PAD_START},
    {SDL_GAMEPAD_BUTTON_DPAD_UP, PC_PAD_UP},
    {SDL_GAMEPAD_BUTTON_DPAD_DOWN, PC_PAD_DOWN},
    {SDL_GAMEPAD_BUTTON_DPAD_LEFT, PC_PAD_LEFT},
    {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, PC_PAD_RIGHT},
    {SDL_GAMEPAD_BUTTON_LEFT_STICK, PC_PAD_L3},
    {SDL_GAMEPAD_BUTTON_RIGHT_STICK, PC_PAD_R3},
    {LEFT_TRIGGER, PC_PAD_L2},
    {RIGHT_TRIGGER, PC_PAD_R2},
};

#define N_KEYS (sizeof(k_keys) / sizeof(k_keys[0]))
#define N_BUTTONS (sizeof(k_buttons) / sizeof(k_buttons[0]))

static bool key_down[N_KEYS];
static SDL_Gamepad *gamepads[PC_PAD_SDL_MAX_GAMEPADS];

static PcPadSdlAdmit admit_filter;
static void *admit_user;

int pc_pad_sdl_bind(int gamepad, u16 bit, const char *name) {
    Mapping *map = gamepad ? k_buttons : k_keys;
    size_t count = gamepad ? N_BUTTONS : N_KEYS, i;
    int source, found = 0;

    if (strcmp(name, "none") == 0) {
        source = gamepad ? SDL_GAMEPAD_BUTTON_INVALID : SDL_SCANCODE_UNKNOWN;
    } else if (gamepad) {
        /* SDL mapping strings retain a/b/x/y; accept the SDL3 positional names too. */
        if (strcmp(name, "south") == 0) name = "a";
        else if (strcmp(name, "east") == 0) name = "b";
        else if (strcmp(name, "west") == 0) name = "x";
        else if (strcmp(name, "north") == 0) name = "y";
        source = strcmp(name, "left_trigger") == 0 ? LEFT_TRIGGER :
                 strcmp(name, "right_trigger") == 0 ? RIGHT_TRIGGER : (int)SDL_GetGamepadButtonFromString(name);
        if (source == SDL_GAMEPAD_BUTTON_INVALID) return -1;
    } else {
        source = SDL_GetScancodeFromName(name);
        if (source == SDL_SCANCODE_UNKNOWN || source == SDL_SCANCODE_ESCAPE || source == SDL_SCANCODE_F11) return -1;
    }
    for (i = 0; i < count; i++) {
        if (map[i].bit == bit) {
            /* START has two default keys. An explicit binding replaces both. */
            map[i].source = !found ? source : (gamepad ? SDL_GAMEPAD_BUTTON_INVALID : SDL_SCANCODE_UNKNOWN);
            found = 1;
        }
    }
    return found ? 0 : -1;
}

void pc_pad_sdl_set_admit_filter(PcPadSdlAdmit admit, void *user) {
    admit_filter = admit;
    admit_user = user;
}

static void open_gamepad(SDL_JoystickID id) {
    int i;

    if (admit_filter != NULL && !admit_filter(id, admit_user)) {
        return;
    }
    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        if (gamepads[i] != NULL && SDL_GetGamepadID(gamepads[i]) == id) {
            return;    /* already open */
        }
    }
    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        if (gamepads[i] == NULL) {
            gamepads[i] = SDL_OpenGamepad(id);
            return;
        }
    }
}

static void close_gamepad(SDL_JoystickID id) {
    int i;

    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        if (gamepads[i] != NULL && SDL_GetGamepadID(gamepads[i]) == id) {
            SDL_CloseGamepad(gamepads[i]);
            gamepads[i] = NULL;
        }
    }
}

int pc_pad_sdl_init(void) {
    int count = 0;
    SDL_JoystickID *ids;
    int i;

    if (!SDL_WasInit(SDL_INIT_GAMEPAD)) {
        return -1;
    }
    for (i = 0; i < (int)N_KEYS; i++) {
        key_down[i] = false;
    }
    ids = SDL_GetGamepads(&count);
    if (ids != NULL) {
        for (i = 0; i < count; i++) {
            open_gamepad(ids[i]);
        }
        SDL_free(ids);
    }
    pc_pad_set_source(pc_pad_sdl_mask);
    return 0;
}

void pc_pad_sdl_quit(void) {
    int i;

    pc_pad_set_source(NULL);
    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        if (gamepads[i] != NULL) {
            SDL_CloseGamepad(gamepads[i]);
            gamepads[i] = NULL;
        }
    }
    for (i = 0; i < (int)N_KEYS; i++) {
        key_down[i] = false;
    }
}

void pc_pad_sdl_handle_event(const SDL_Event *event) {
    size_t i;

    switch (event->type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        for (i = 0; i < N_KEYS; i++) {
            if (k_keys[i].source != SDL_SCANCODE_UNKNOWN && (int)event->key.scancode == k_keys[i].source) {
                key_down[i] = event->key.down;
            }
        }
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        for (i = 0; i < N_KEYS; i++) {
            key_down[i] = false;
        }
        break;
    case SDL_EVENT_GAMEPAD_ADDED:
        open_gamepad(event->gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_REMOVED:
        close_gamepad(event->gdevice.which);
        break;
    default:
        break;
    }
}

static u16 gamepad_mask(SDL_Gamepad *pad) {
    u16 m = 0;
    size_t i;
    int x = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX);
    int y = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);    /* SDL: up is negative */

    for (i = 0; i < N_BUTTONS; i++) {
        int source = k_buttons[i].source;
        int pressed = source == LEFT_TRIGGER ? SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) >= PC_PAD_SDL_TRIGGER_MIN :
                      source == RIGHT_TRIGGER ? SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) >= PC_PAD_SDL_TRIGGER_MIN :
                      source != SDL_GAMEPAD_BUTTON_INVALID && SDL_GetGamepadButton(pad, (SDL_GamepadButton)source);
        if (pressed) {
            m |= k_buttons[i].bit;
        }
    }
    if (x <= -PC_PAD_SDL_STICK_MIN) {
        m |= PC_PAD_LEFT;
    }
    if (x >= PC_PAD_SDL_STICK_MIN) {
        m |= PC_PAD_RIGHT;
    }
    if (y <= -PC_PAD_SDL_STICK_MIN) {
        m |= PC_PAD_UP;
    }
    if (y >= PC_PAD_SDL_STICK_MIN) {
        m |= PC_PAD_DOWN;
    }
    return m;
}

u16 pc_pad_sdl_mask(void) {
    u16 m = 0;
    size_t i;

    for (i = 0; i < N_KEYS; i++) {
        if (key_down[i]) {
            m |= k_keys[i].bit;
        }
    }
    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        if (gamepads[i] != NULL) {
            m |= gamepad_mask(gamepads[i]);
        }
    }
    return m;
}

int pc_pad_sdl_gamepad_count(void) {
    int n = 0, i;

    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        n += gamepads[i] != NULL;
    }
    return n;
}
