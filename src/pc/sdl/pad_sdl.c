/* Keyboard and gamepad input for the pad core (pad_sdl.h; docs/pc-port/clock-and-pad.md, "Clock and pad"). */
#include "pad_sdl.h"
#include "../features/input/input_sdl.h"

#include <stddef.h>
#include <string.h>
#ifdef _WIN32
#include <stdio.h>
#endif

typedef struct {
    int source;    /* an SDL_Scancode or an SDL_GamepadButton */
    u32 bit;       /* the PC_PAD_ bit it presses, or PC_INPUT_OK_BIT */
    int fallback;  /* the default source, kept when a binding replaces source */
} Mapping;

#define MAP(source, bit) {source, bit, source}

/* The mapping tables: the only place the assignment is written. */
static Mapping k_keys[] = {
    MAP(SDL_SCANCODE_UP, PC_PAD_UP),
    MAP(SDL_SCANCODE_DOWN, PC_PAD_DOWN),
    MAP(SDL_SCANCODE_LEFT, PC_PAD_LEFT),
    MAP(SDL_SCANCODE_RIGHT, PC_PAD_RIGHT),
    MAP(SDL_SCANCODE_Z, PC_PAD_CROSS),
    MAP(SDL_SCANCODE_X, PC_PAD_CIRCLE),
    MAP(SDL_SCANCODE_A, PC_PAD_SQUARE),
    MAP(SDL_SCANCODE_S, PC_PAD_TRIANGLE),
    MAP(SDL_SCANCODE_Q, PC_PAD_L1),
    MAP(SDL_SCANCODE_W, PC_PAD_R1),
    MAP(SDL_SCANCODE_1, PC_PAD_L2),
    MAP(SDL_SCANCODE_2, PC_PAD_R2),
    MAP(SDL_SCANCODE_RETURN, PC_PAD_START),
    MAP(SDL_SCANCODE_KP_ENTER, PC_PAD_START),
    MAP(SDL_SCANCODE_RSHIFT, PC_PAD_SELECT),
    MAP(SDL_SCANCODE_UNKNOWN, PC_PAD_L3),
    MAP(SDL_SCANCODE_UNKNOWN, PC_PAD_R3),
    MAP(SDL_SCANCODE_UNKNOWN, PC_INPUT_OK_BIT),
};

/* Sources after SDL's button range name its two trigger axes. */
#define LEFT_TRIGGER SDL_GAMEPAD_BUTTON_COUNT
#define RIGHT_TRIGGER (SDL_GAMEPAD_BUTTON_COUNT + 1)

static Mapping k_buttons[] = {
    MAP(SDL_GAMEPAD_BUTTON_SOUTH, PC_PAD_CROSS),
    MAP(SDL_GAMEPAD_BUTTON_EAST, PC_PAD_CIRCLE),
    MAP(SDL_GAMEPAD_BUTTON_WEST, PC_PAD_SQUARE),
    MAP(SDL_GAMEPAD_BUTTON_NORTH, PC_PAD_TRIANGLE),
    MAP(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, PC_PAD_L1),
    MAP(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, PC_PAD_R1),
    MAP(SDL_GAMEPAD_BUTTON_BACK, PC_PAD_SELECT),
    MAP(SDL_GAMEPAD_BUTTON_START, PC_PAD_START),
    MAP(SDL_GAMEPAD_BUTTON_DPAD_UP, PC_PAD_UP),
    MAP(SDL_GAMEPAD_BUTTON_DPAD_DOWN, PC_PAD_DOWN),
    MAP(SDL_GAMEPAD_BUTTON_DPAD_LEFT, PC_PAD_LEFT),
    MAP(SDL_GAMEPAD_BUTTON_DPAD_RIGHT, PC_PAD_RIGHT),
    MAP(SDL_GAMEPAD_BUTTON_LEFT_STICK, PC_PAD_L3),
    MAP(SDL_GAMEPAD_BUTTON_RIGHT_STICK, PC_PAD_R3),
    MAP(LEFT_TRIGGER, PC_PAD_L2),
    MAP(RIGHT_TRIGGER, PC_PAD_R2),
    MAP(SDL_GAMEPAD_BUTTON_INVALID, PC_INPUT_OK_BIT),
};

#define N_KEYS (sizeof(k_keys) / sizeof(k_keys[0]))
#define N_BUTTONS (sizeof(k_buttons) / sizeof(k_buttons[0]))

static bool key_down[N_KEYS];
static bool switched;
static u32 explicit_keys, blocked_buttons;
static bool wait_for_stick;
static bool side_buttons;
static void (*poll_owner)(void);

void pc_input_set_owner_poll(void (*poll)(void)) {
    poll_owner = poll;
}

/* Layout 1 strafes with the shoulders. Only translate movement defaults,
 * never a player's explicit pad binding or a menu direction. */
static u32 movement(u32 bit) {
    if (side_buttons && bit == PC_PAD_LEFT) return PC_PAD_L1;
    if (side_buttons && bit == PC_PAD_RIGHT) return PC_PAD_R1;
    return bit;
}

/* The arrow keys, which control scheme 2.0 binds to nothing: directions while a menu or a text box is up, beside W, A, S and D. One that has
 * a binding is that button and no more. */
static const struct {
    SDL_Scancode key;
    u32 bit;
} arrows[4] = {{SDL_SCANCODE_UP, PC_PAD_UP}, {SDL_SCANCODE_DOWN, PC_PAD_DOWN}, {SDL_SCANCODE_LEFT, PC_PAD_LEFT}, {SDL_SCANCODE_RIGHT, PC_PAD_RIGHT}};
static bool arrow_down[4], menu_arrows;

void pc_pad_sdl_menu_arrows(int on) {
    if (menu_arrows == (on != 0)) return;
    menu_arrows = on != 0;
    memset(arrow_down, 0, sizeof(arrow_down));    /* held since before: no press here */
}

static SDL_Gamepad *gamepads[PC_PAD_SDL_MAX_GAMEPADS];
static SDL_JoystickID last_pad;
static PcDevice last_device;

PcDevice pc_pad_sdl_device(SDL_GamepadType *type) {
    int i;
    *type = SDL_GAMEPAD_TYPE_UNKNOWN;
    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        if (!gamepads[i]) continue;
        *type = SDL_GetGamepadType(gamepads[i]);
        if (SDL_GetGamepadID(gamepads[i]) == last_pad) break;
    }
    return last_device;
}

int pc_pad_sdl_source(int gamepad, u32 bit) {
    const Mapping *map = gamepad ? k_buttons : k_keys;
    size_t n = gamepad ? N_BUTTONS : N_KEYS, i;
    for (i = 0; i < n; i++)
        if (map[i].bit == bit) return map[i].source;
    return gamepad ? SDL_GAMEPAD_BUTTON_INVALID : SDL_SCANCODE_UNKNOWN;
}

static u32 ok_bit[2] = {PC_PAD_CROSS, PC_PAD_CROSS};    /* keyboard, gamepad: OK is Cross until it is bound by itself */

int pc_pad_sdl_ok_source(int gamepad) {
    return pc_pad_sdl_source(gamepad, ok_bit[gamepad != 0]);
}

static PcPadSdlAdmit admit_filter;
static void *admit_user;

int pc_pad_sdl_source_named(int gamepad, const char *name) {
    int source;

    if (strcmp(name, "none") == 0) return gamepad ? SDL_GAMEPAD_BUTTON_INVALID : SDL_SCANCODE_UNKNOWN;
    if (gamepad) {
        /* SDL mapping strings retain a/b/x/y; accept the SDL3 positional names too. */
        if (strcmp(name, "south") == 0) name = "a";
        else if (strcmp(name, "east") == 0) name = "b";
        else if (strcmp(name, "west") == 0) name = "x";
        else if (strcmp(name, "north") == 0) name = "y";
        source = strcmp(name, "left_trigger") == 0 ? LEFT_TRIGGER :
                 strcmp(name, "right_trigger") == 0 ? RIGHT_TRIGGER : (int)SDL_GetGamepadButtonFromString(name);
        return source == SDL_GAMEPAD_BUTTON_INVALID ? PC_PAD_SDL_BAD_NAME : source;
    }
    source = SDL_GetScancodeFromName(name);
    return source == SDL_SCANCODE_UNKNOWN || source == SDL_SCANCODE_ESCAPE || source == SDL_SCANCODE_F11 ? PC_PAD_SDL_BAD_NAME : source;
}

const char *pc_pad_sdl_source_name(int gamepad, int source) {
    const char *name;

    if (!gamepad) return SDL_GetScancodeName((SDL_Scancode)source);
    if (source == LEFT_TRIGGER) return "left_trigger";
    if (source == RIGHT_TRIGGER) return "right_trigger";
    name = SDL_GetGamepadStringForButton((SDL_GamepadButton)source);
    return name != NULL ? name : "";
}

int pc_pad_sdl_bind(int gamepad, u32 bit, const char *name) {
    Mapping *map = gamepad ? k_buttons : k_keys;
    size_t count = gamepad ? N_BUTTONS : N_KEYS, i;
    int source = pc_pad_sdl_source_named(gamepad, name), found = 0;

    if (source == PC_PAD_SDL_BAD_NAME) return -1;
    for (i = 0; i < count; i++) {
        if (map[i].bit == bit) {
            /* START has two default keys. An explicit binding replaces both. */
            map[i].source = !found ? source : (gamepad ? SDL_GAMEPAD_BUTTON_INVALID : SDL_SCANCODE_UNKNOWN);
            found = 1;
        }
    }
    if (found && !gamepad) explicit_keys |= bit;
    if (bit == PC_INPUT_OK_BIT) ok_bit[gamepad != 0] = bit;
    return found ? 0 : -1;
}

int pc_pad_sdl_moved_key(u32 bit, const char *name) {
    if (pc_pad_sdl_bind(0, bit, name) != 0) return -1;
    explicit_keys &= ~bit;
    return 0;
}

static bool modern_keys;

static int default_key(const Mapping *key, int modern) {
    static const Mapping keys[] = {
        MAP(SDL_SCANCODE_W, PC_PAD_UP), MAP(SDL_SCANCODE_S, PC_PAD_DOWN),
        MAP(SDL_SCANCODE_A, PC_PAD_LEFT), MAP(SDL_SCANCODE_D, PC_PAD_RIGHT),
        MAP(SDL_SCANCODE_E, PC_PAD_TRIANGLE), MAP(SDL_SCANCODE_SPACE, PC_PAD_CROSS),
        MAP(SDL_SCANCODE_LSHIFT, PC_PAD_CIRCLE), MAP(SDL_SCANCODE_Q, PC_PAD_L2),
        MAP(SDL_SCANCODE_3, PC_PAD_L1), MAP(SDL_SCANCODE_4, PC_PAD_R1),
        MAP(SDL_SCANCODE_F, PC_PAD_SQUARE)
    };
    for (size_t i = 0; modern && i < SDL_arraysize(keys); i++)
        if (keys[i].bit == key->bit) return keys[i].source;
    return key->fallback;
}

int pc_pad_sdl_bind_default(int gamepad, u32 bit) {
    Mapping *map = gamepad ? k_buttons : k_keys;
    size_t count = gamepad ? N_BUTTONS : N_KEYS, i;
    int found = 0;

    for (i = 0; i < count; i++) {
        if (map[i].bit != bit) continue;
        map[i].source = gamepad ? map[i].fallback : default_key(&map[i], modern_keys);
        if (!gamepad) explicit_keys &= ~bit;
        found = 1;
    }
    if (bit == PC_INPUT_OK_BIT) ok_bit[gamepad != 0] = PC_PAD_CROSS;
    return found ? 0 : -1;
}

u32 pc_pad_sdl_row(int index) {
    size_t i, j;

    for (i = 0; i < N_KEYS; i++) {
        for (j = 0; j < i && k_keys[j].bit != k_keys[i].bit; j++) {}
        if (j == i && index-- == 0) return k_keys[i].bit;
    }
    return 0;
}

int pc_pad_sdl_default_source(int gamepad, u32 bit, int n, int modern) {
    const Mapping *map = gamepad ? k_buttons : k_keys;
    size_t count = gamepad ? N_BUTTONS : N_KEYS, i;

    for (i = 0; i < count; i++) {
        if (map[i].bit == bit && n-- == 0) return gamepad ? map[i].fallback : default_key(&map[i], modern);
    }
    return gamepad ? SDL_GAMEPAD_BUTTON_INVALID : SDL_SCANCODE_UNKNOWN;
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
#ifdef _WIN32
            /* the Windows first-look log (m7-winwindow1, docs/pc-windows.md): each gamepad the game takes, at start or plugged in */
            fprintf(stderr, "pc_game: gamepad %u \"%s\" opened=%d\n", (unsigned)id, SDL_GetGamepadNameForID(id), gamepads[i] != NULL);
#endif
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

/* the buttons on the input that has the row `ok` */
static u32 same_input(const Mapping *map, size_t count, u32 ok) {
    u32 m = 0;
    size_t i, j;

    for (i = 0; i < count; i++) {
        for (j = 0; map[i].bit == ok && j < count; j++) {
            if (map[j].source == map[i].source) m |= map[j].bit;
        }
    }
    return m;
}

static u16 ok_bits;

u16 pc_pad_sdl_ok_bits(void) {
    return ok_bits;
}

/* the pad core's source, asked at each vblank */
static u16 vblank_mask(void) {
    u16 m = pc_pad_sdl_mask();

    ok_bits = (u16)(pc_input_mouse_ok_mask() | (pc_pad_sdl_ok(0) ? same_input(k_keys, N_KEYS, ok_bit[0]) : 0) |
                    (pc_pad_sdl_ok(1) ? same_input(k_buttons, N_BUTTONS, ok_bit[1]) : 0));
    pc_input_vblank();
    pc_input_capture_vblank();
    return m;
}

int pc_pad_sdl_init(void) {
    int count = 0;
    SDL_JoystickID *ids;
    int i;

    if (!SDL_WasInit(SDL_INIT_GAMEPAD)) {
        return -1;
    }
    pc_pad_sdl_release_keys();
    pc_input_reset();
#ifdef _WIN32
    {   /* the Windows first-look log (m7-winwindow1): every joystick SDL sees (XInput, DirectInput, ...) and whether it is a gamepad */
        int njs = 0;
        SDL_JoystickID *js = SDL_GetJoysticks(&njs);

        fprintf(stderr, "pc_game: joysticks=%d\n", njs);
        for (i = 0; js != NULL && i < njs; i++) {
            fprintf(stderr, "pc_game: joystick %u \"%s\" gamepad=%d\n", (unsigned)js[i], SDL_GetJoystickNameForID(js[i]),
                    (int)SDL_IsGamepad(js[i]));
        }
        SDL_free(js);
    }
#endif
    ids = SDL_GetGamepads(&count);
    if (ids != NULL) {
        for (i = 0; i < count; i++) {
            open_gamepad(ids[i]);
        }
        SDL_free(ids);
    }
    pc_pad_set_source(vblank_mask);
    return 0;
}

void pc_pad_sdl_quit(void) {
    int i;

    last_device = PC_DEVICE_NONE;
    last_pad = 0;

    pc_pad_set_source(NULL);
    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        if (gamepads[i] != NULL) {
            SDL_CloseGamepad(gamepads[i]);
            gamepads[i] = NULL;
        }
    }
    pc_pad_sdl_release_keys();
    pc_input_reset();
}

/* the gamepad source of OK: Cross's until it is bound */
static int ok_button(void) {
    size_t i;

    for (i = 0; i < N_BUTTONS; i++) {
        if (k_buttons[i].bit == ok_bit[1]) return k_buttons[i].source;
    }
    return SDL_GAMEPAD_BUTTON_INVALID;
}

static bool is_open(SDL_JoystickID id) {
    int i;

    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        if (gamepads[i] != NULL && SDL_GetGamepadID(gamepads[i]) == id) return true;
    }
    return false;
}

void pc_pad_sdl_handle_event(const SDL_Event *event) {
    size_t i;

    if (poll_owner) poll_owner();
    if (pc_input_gate_event(event)) return;    /* a binding is being changed, or a key held since then repeats */
    pc_input_handle_event(event);
    if (event->type == SDL_EVENT_KEY_DOWN && !event->key.repeat) {
        last_device = PC_DEVICE_KEY;
    } else if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN || event->type == SDL_EVENT_MOUSE_WHEEL ||
               (event->type == SDL_EVENT_MOUSE_MOTION && (event->motion.xrel || event->motion.yrel))) {
        last_device = PC_DEVICE_MOUSE;
    } else if (event->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && is_open(event->gbutton.which)) {
        last_device = PC_DEVICE_PAD;
        last_pad = event->gbutton.which;
    } else if (event->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && is_open(event->gaxis.which) &&
               (event->gaxis.value >= PC_PAD_SDL_STICK_MIN || event->gaxis.value <= -PC_PAD_SDL_STICK_MIN)) {
        last_device = PC_DEVICE_PAD;
        last_pad = event->gaxis.which;
    }
    switch (event->type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        /* Even a key with no binding in the previous scheme can repeat. */
        if (switched && event->key.down && event->key.repeat) break;
        for (i = 0; i < SDL_arraysize(arrows); i++) {
            if (event->key.scancode == arrows[i].key && !(event->key.down && event->key.repeat)) arrow_down[i] = event->key.down;
        }
        for (i = 0; i < N_KEYS; i++) {
            if (k_keys[i].source != SDL_SCANCODE_UNKNOWN && (int)event->key.scancode == k_keys[i].source) {
                if (event->key.down && !key_down[i] && k_keys[i].bit == ok_bit[0]) pc_input_ok_press();
                key_down[i] = event->key.down;
            }
        }
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        pc_pad_sdl_release_keys();
        break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        /* the mask is polled; only OK must not lose a press shorter than a vblank */
        if ((int)event->gbutton.button == ok_button() && is_open(event->gbutton.which)) pc_input_ok_press();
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

/* Keep the physical directions distinct until after the held-input filter.
 * A menu or scheme change can change what they mean. */
#define STICK_LEFT (PC_INPUT_OK_BIT << 1)
#define STICK_RIGHT (PC_INPUT_OK_BIT << 2)

/* the PC_PAD_ bits a gamepad holds, PC_INPUT_OK_BIT and horizontal stick directions */
static u32 gamepad_mask(SDL_Gamepad *pad) {
    u32 m = 0;
    size_t i;
    int x = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX);
    int y = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);    /* SDL: up is negative */

    x = pc_input_gate_stick(pad, 0, x);
    y = pc_input_gate_stick(pad, 1, y);
    for (i = 0; i < N_BUTTONS; i++) {
        int source = k_buttons[i].source;
        int pressed = source == LEFT_TRIGGER ? SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) >= PC_PAD_SDL_TRIGGER_MIN :
                      source == RIGHT_TRIGGER ? SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) >= PC_PAD_SDL_TRIGGER_MIN :
                      source != SDL_GAMEPAD_BUTTON_INVALID && SDL_GetGamepadButton(pad, (SDL_GamepadButton)source);
        pressed = pc_input_gate_pad(pad, source, pressed);
        if (pressed) {
            m |= k_buttons[i].bit;
        }
    }
    if (x <= -PC_PAD_SDL_STICK_MIN) {
        m |= STICK_LEFT;
    }
    if (x >= PC_PAD_SDL_STICK_MIN) {
        m |= STICK_RIGHT;
    }
    if (y <= -PC_PAD_SDL_STICK_MIN) {
        m |= PC_PAD_UP;
    }
    if (y >= PC_PAD_SDL_STICK_MIN) {
        m |= PC_PAD_DOWN;
    }
    return m;
}

static bool key_bound(SDL_Scancode key) {
    size_t i;

    for (i = 0; i < N_KEYS; i++) {
        if (k_keys[i].source == (int)key) return true;
    }
    return false;
}

static u32 keyboard_mask(void) {
    u32 m = 0;
    size_t i;

    for (i = 0; i < N_KEYS; i++) {
        if (key_down[i]) {
            u32 bit = k_keys[i].bit;
            m |= (explicit_keys & bit) ? bit : movement(bit);
        }
    }
    for (i = 0; menu_arrows && i < SDL_arraysize(arrows); i++) {
        if (arrow_down[i] && !key_bound(arrows[i].key)) m |= arrows[i].bit;
    }
    return m;
}

static u32 raw_gamepads(void) {
    u32 m = 0;
    int i;

    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        if (gamepads[i] != NULL) {
            m |= gamepad_mask(gamepads[i]);
        }
    }
    return m;
}

void pc_pad_sdl_side_buttons(int shoulders) {
    if (side_buttons == (shoulders != 0)) return;
    /* A strafe held into a menu must not move the cursor. */
    for (size_t i = 0; i < N_KEYS; i++)
        if (!(explicit_keys & k_keys[i].bit) && (k_keys[i].bit & (PC_PAD_LEFT | PC_PAD_RIGHT))) key_down[i] = false;
    blocked_buttons |= raw_gamepads() & (STICK_LEFT | STICK_RIGHT);
    side_buttons = shoulders != 0;
}

static u32 gamepads_mask(void) {
    u32 m = raw_gamepads();
    blocked_buttons &= m;
    m &= ~blocked_buttons;
    if (m & STICK_LEFT) m |= movement(PC_PAD_LEFT);
    if (m & STICK_RIGHT) m |= movement(PC_PAD_RIGHT);
    return m & ~(STICK_LEFT | STICK_RIGHT);
}

void pc_pad_sdl_scheme(int modern) {
    modern_keys = modern != 0;
    switched = true;
    for (size_t i = 0; i < N_KEYS; i++) {
        key_down[i] = false;
        if (!(explicit_keys & k_keys[i].bit)) k_keys[i].source = default_key(&k_keys[i], modern_keys);
    }
    side_buttons = false;
    blocked_buttons = raw_gamepads();
    int x, y;
    wait_for_stick = false;
    pc_pad_sdl_right_stick(&x, &y);
    wait_for_stick = (float)x * x + (float)y * y > (float)PC_INPUT_STICK_DEAD * PC_INPUT_STICK_DEAD;
}

void pc_pad_sdl_release_keys(void) {
    size_t i;

    for (i = 0; i < N_KEYS; i++) key_down[i] = false;
    memset(arrow_down, 0, sizeof(arrow_down));
}

SDL_Gamepad *pc_pad_sdl_gamepad(int slot) {
    return gamepads[slot];
}

u16 pc_pad_sdl_mask(void) {
    if (poll_owner) poll_owner();
    return (u16)(keyboard_mask() | gamepads_mask() | pc_input_mouse_mask());
}

u16 pc_pad_sdl_gamepads(void) {
    return (u16)gamepads_mask();
}

int pc_pad_sdl_ok(int gamepad) {
    return ((gamepad ? gamepads_mask() : keyboard_mask()) & ok_bit[gamepad != 0]) != 0;
}

int pc_pad_sdl_ok_alone(void) {
    return ((keyboard_mask() | gamepads_mask()) & PC_INPUT_OK_BIT) != 0;
}

int pc_pad_sdl_ok_trigger(void) {
    int source = ok_button();

    return (source == LEFT_TRIGGER || source == RIGHT_TRIGGER) && pc_pad_sdl_ok(1);
}

void pc_pad_sdl_right_stick(int *x, int *y) {
    int i;

    *x = *y = 0;
    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        int px, py;

        if (gamepads[i] == NULL) {
            continue;
        }
        px = SDL_GetGamepadAxis(gamepads[i], SDL_GAMEPAD_AXIS_RIGHTX);
        py = SDL_GetGamepadAxis(gamepads[i], SDL_GAMEPAD_AXIS_RIGHTY);
        if ((float)px * px + (float)py * py > (float)*x * *x + (float)*y * *y) {
            *x = px;
            *y = py;
        }
    }
    if (wait_for_stick) {
        wait_for_stick = (float)*x * *x + (float)*y * *y > (float)PC_INPUT_STICK_DEAD * PC_INPUT_STICK_DEAD;
        *x = *y = 0;
    }
}

int pc_pad_sdl_gamepad_count(void) {
    int n = 0, i;

    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        n += gamepads[i] != NULL;
    }
    return n;
}
