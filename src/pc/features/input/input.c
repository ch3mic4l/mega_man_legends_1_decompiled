/* The 2.0 actions over the bindings of pad_sdl.c (input.h). */
#include "input_sdl.h"

#include "pad.h"
#include "pad_sdl.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define MOUSE_UNITS 1.0f     /* angle units a count at 100 % */
#define STICK_UNITS 72.0f    /* angle units a pass at full deflection and 100 % */
#define LOOK_MAX 32767.0f

/* Mouse sources: 0 none, SDL's button numbers 1..32, then the wheel. */
enum { MOUSE_NONE, MOUSE_BUTTONS = 32, WHEEL_UP, WHEEL_DOWN };
enum { WHEEL_PERIOD = 2 * PC_INPUT_WHEEL_VBLANKS };

static int button_source[16];                  /* by PC_PAD_ bit number */
static u32 explicit_mouse;
static bool modern;
static int ok_source = SDL_BUTTON_LEFT;
static bool ok_bound;                          /* the player bound OK: it no longer follows Cross */

static u32 buttons_down;                       /* bit n - 1: SDL button n */
static int wheel_left[2];                      /* up, down: vblanks its presses and gaps still take */
static float wheel_part;                       /* a high-resolution wheel's part of a notch */
/* The actions count the wheel apart from the pad bytes: only what is turned with the focus, from zero each time the focus changes. */
static int wheel_ok_left[2];                   /* up, down: vblanks the notches that pressed OK still take */
static float wheel_ok_part;

static PcInputSettings settings = {100, 100, 0, 0};
static u32 wants[PC_INPUT_USERS];
static PcInputScreen screen;
static SDL_Window *window;
static bool focused, captured;

static float motion_x, motion_y;               /* counts since the last pass */
static float carry_x, carry_y;                 /* fractions of a unit */
static s32 look_x, look_y;
static bool look_mouse;                        /* the last pass with any look had mouse motion */
static bool ok_event, ok_mouse, ok_pad;        /* went down since the last pass; the mouse holds it; a trigger held it last time */
static bool ok_held, ok_pressed;

static u32 wanted(void) {
    u32 all = 0;
    int i;

    for (i = 0; i < PC_INPUT_USERS; i++) all |= wants[i];
    return all;
}

static void forget_look(void) {
    motion_x = motion_y = carry_x = carry_y = 0.0f;
    look_x = look_y = 0;
}

static void forget_actions(void) {
    ok_event = ok_mouse = ok_held = ok_pressed = false;
    wheel_ok_left[0] = wheel_ok_left[1] = 0;
    wheel_ok_part = 0.0f;
    forget_look();
}

static void update_capture(void) {
    static bool warned;
    bool capture = window != NULL && focused && screen != PC_INPUT_MENU && (wanted() & PC_INPUT_LOOK);

    if (capture == captured) return;
    captured = capture;
    motion_x = motion_y = 0.0f;
    if (!SDL_SetWindowRelativeMouseMode(window, capture) && !warned) {
        /* Motion still arrives until the pointer reaches the edge of the screen. */
        fprintf(stderr, "pc_game: cannot capture the mouse: %s\n", SDL_GetError());
        warned = true;
    }
}

void pc_input_want(PcInputUser user, u32 actions) {
    u32 before = wanted(), started;

    wants[user] = actions;
    started = wanted() & ~before;
    if (started & PC_INPUT_LOOK) forget_look();
    if (started & PC_INPUT_OK) ok_event = ok_held = ok_pressed = false;
    update_capture();
}

void pc_input_set_screen(PcInputScreen now) {
    if (modern && (screen == PC_INPUT_PLAY) != (now == PC_INPUT_PLAY) && ok_source) {
        /* Only OK changes meaning, and even it can already be Cross. */
        u32 actions = 0;
        for (int i = 0; i < 16; i++)
            if (pc_input_mouse_source(1u << i) == ok_source) actions |= 1u << i;
        if (actions != PC_PAD_CROSS) {
            if (ok_source <= MOUSE_BUTTONS) buttons_down &= ~(1u << (ok_source - 1));
            else {
                wheel_left[ok_source - WHEEL_UP] = wheel_ok_left[ok_source - WHEEL_UP] = 0;
                wheel_part = wheel_ok_part = 0.0f;
            }
            ok_event = ok_mouse = ok_held = ok_pressed = false;
        }
        forget_look();
    }
    screen = now;
    if (screen == PC_INPUT_PLAY) ok_mouse = false;
    update_capture();
}

void pc_input_settings(const PcInputSettings *s) {
    settings = *s;
}

/* the right stick's deflection past the dead zone, squared: fine near the centre, 1 at the edge */
static void stick_look(float *x, float *y) {
    int raw_x, raw_y;
    float length, rate;

    pc_pad_sdl_right_stick(&raw_x, &raw_y);
    length = sqrtf((float)raw_x * (float)raw_x + (float)raw_y * (float)raw_y);
    if (length <= PC_INPUT_STICK_DEAD) {
        *x = *y = 0.0f;
        return;
    }
    rate = SDL_min((length - PC_INPUT_STICK_DEAD) / (32767.0f - PC_INPUT_STICK_DEAD), 1.0f);
    *x = (float)raw_x / length * rate * rate;
    *y = (float)raw_y / length * rate * rate;
}

static s32 take_units(float *carry, float units) {
    float sum = SDL_clamp(*carry + units, -LOOK_MAX, LOOK_MAX);
    s32 whole = (s32)sum;

    *carry = sum - (float)whole;
    return whole;
}

static bool cross_mouse_down(void);

void pc_input_pass(void) {
    u32 want = focused ? wanted() : 0;    /* without the focus every action is neutral */

    if ((want & PC_INPUT_LOOK) && screen != PC_INPUT_MENU) {
        float mouse = MOUSE_UNITS * (float)settings.mouse_sensitivity / 100.0f;
        float stick = STICK_UNITS * (float)settings.stick_sensitivity / 100.0f;
        float x, y;

        /* SDL's y grows downwards for both */
        stick_look(&x, &y);
        if (motion_x != 0.0f || motion_y != 0.0f) {
            look_mouse = true;
        } else if (x != 0.0f || y != 0.0f) {
            look_mouse = false;
        }
        look_x = take_units(&carry_x, motion_x * mouse + x * stick);
        look_y = take_units(&carry_y, motion_y * (settings.mouse_invert_y ? mouse : -mouse) + y * (settings.stick_invert_y ? stick : -stick));
        motion_x = motion_y = 0.0f;
    } else {
        forget_look();
    }
    ok_pressed = (want & PC_INPUT_OK) && ok_event;
    ok_held = ok_pressed || ((want & PC_INPUT_OK) && (ok_mouse || pc_pad_sdl_ok(0) || pc_pad_sdl_ok(1) ||
                                                    (!ok_bound && cross_mouse_down())));
    ok_event = false;
}

s32 pc_input_look_x(void) {
    return look_x;
}

s32 pc_input_look_y(void) {
    return look_y;
}

int pc_input_look_mouse(void) {
    return look_mouse;
}

void pc_input_look_restart(void) {
    carry_x = carry_y = 0.0f;
}

int pc_input_ok_held(void) {
    return ok_held;
}

int pc_input_ok_pressed(void) {
    return ok_pressed;
}

int pc_input_mouse_captured(void) {
    return captured;
}

static int mouse_source(const char *name) {
    static const struct {
        const char *name;
        int source;
    } names[] = {
        {"none", MOUSE_NONE},      {"left", SDL_BUTTON_LEFT}, {"middle", SDL_BUTTON_MIDDLE}, {"right", SDL_BUTTON_RIGHT},
        {"x1", SDL_BUTTON_X1},     {"x2", SDL_BUTTON_X2},     {"wheel_up", WHEEL_UP},        {"wheel_down", WHEEL_DOWN},
    };
    char text[16];
    size_t i;
    int n;

    for (i = 0; i < SDL_arraysize(names); i++) {
        if (strcmp(name, names[i].name) == 0) return names[i].source;
    }
    for (n = SDL_BUTTON_X2 + 1; n <= MOUSE_BUTTONS; n++) {
        snprintf(text, sizeof(text), "button%d", n);
        if (strcmp(name, text) == 0) return n;
    }
    return -1;
}

int pc_input_bind_mouse(u32 bit, const char *name) {
    int source = mouse_source(name), i;

    if (source < 0) return -1;
    if (bit == PC_INPUT_OK_BIT) {
        ok_source = source;
        ok_bound = true;
        return 0;
    }
    for (i = 0; i < 16; i++) {
        if (bit == 1u << i) {
            button_source[i] = source;
            explicit_mouse |= bit;
            return 0;
        }
    }
    return -1;
}

static bool source_down(int source) {
    int left;

    if (source == MOUSE_NONE) return false;
    if (source <= MOUSE_BUTTONS) return buttons_down >> (source - 1) & 1;
    left = wheel_left[source - WHEEL_UP];
    return left > 0 && (left - 1) % WHEEL_PERIOD >= PC_INPUT_WHEEL_VBLANKS;
}

/* Explicit bindings can form chords. A source used by a chord no longer
 * carries its implicit gameplay binding, even if the latter was omitted. */
static int source_for(int i) {
    u32 bit = 1u << i;
    if (!modern || (explicit_mouse & bit)) return button_source[i];
    /* R2 enters the stance in which L2 requests lock-on. */
    int source = bit == PC_PAD_SQUARE ? SDL_BUTTON_LEFT :
                 (bit == PC_PAD_L2 || bit == PC_PAD_R2) ? SDL_BUTTON_RIGHT : 0;
    if (source)
        for (int j = 0; j < 16; j++)
            if (button_source[j] == source) return 0;
    return source;
}

int pc_input_mouse_source(u32 bit) {
    int i;
    for (i = 0; i < 16; i++)
        if (bit == (1u << i)) return source_for(i);
    return 0;
}

u16 pc_input_mouse_mask(void) {
    u16 mask = 0;
    int i;

    if (modern && !focused) return 0;
    for (i = 0; i < 16; i++) {
        int source = source_for(i);
        if (modern && screen != PC_INPUT_PLAY && source == ok_source) continue;
        if (source_down(source)) mask |= (u16)(1u << i);
    }
    if (modern && screen != PC_INPUT_PLAY && source_down(ok_source)) mask |= PC_PAD_CROSS;
    return mask;
}

/* Cross's mouse button is down; for the wheel, a notch turned with the focus still holds it */
static bool cross_mouse_down(void) {
    int i;

    for (i = 0; i < 16; i++) {
        int source = button_source[i];

        if (1u << i == PC_PAD_CROSS) {
            int left;

            if (source < WHEEL_UP) return source_down(source);
            left = wheel_ok_left[source - WHEEL_UP];
            return left > 0 && (left - 1) % WHEEL_PERIOD >= PC_INPUT_WHEEL_VBLANKS;
        }
    }
    return false;
}

void pc_input_ok_press(void) {
    if (focused && (wanted() & PC_INPUT_OK)) ok_event = true;
}

static void mouse_pressed(int source) {
    int i;

    if (!focused) return;
    if (source == ok_source && screen != PC_INPUT_PLAY) {
        ok_mouse = source <= MOUSE_BUTTONS;
        pc_input_ok_press();
    }
    for (i = 0; i < 16; i++) {
        if (!ok_bound && 1u << i == PC_PAD_CROSS && button_source[i] == source) pc_input_ok_press();
    }
}

static void mouse_button(int button, bool down) {
    u32 bit;

    if (button < 1 || button > MOUSE_BUTTONS) return;
    bit = 1u << (button - 1);
    if (down && !(buttons_down & bit)) {
        buttons_down |= bit;
        mouse_pressed(button);
    } else if (!down) {
        buttons_down &= ~bit;
        if (button == ok_source) ok_mouse = false;
    }
}

static void mouse_wheel(const SDL_MouseWheelEvent *wheel) {
    float y = wheel->direction == SDL_MOUSEWHEEL_FLIPPED ? -wheel->y : wheel->y;
    int way = y > 0.0f ? 0 : 1;

    if (y == 0.0f) return;
    if (wheel_part * y < 0.0f) wheel_part = 0.0f;    /* turned back */
    wheel_part += SDL_clamp(y, -(float)PC_INPUT_WHEEL_MAX, (float)PC_INPUT_WHEEL_MAX);
    while (fabsf(wheel_part) >= 1.0f) {
        wheel_part -= way == 0 ? 1.0f : -1.0f;
        if (wheel_left[way] <= (PC_INPUT_WHEEL_MAX - 1) * WHEEL_PERIOD) wheel_left[way] += WHEEL_PERIOD;
    }
    if (!focused) return;
    if (wheel_ok_part * y < 0.0f) wheel_ok_part = 0.0f;
    wheel_ok_part += SDL_clamp(y, -(float)PC_INPUT_WHEEL_MAX, (float)PC_INPUT_WHEEL_MAX);
    while (fabsf(wheel_ok_part) >= 1.0f) {
        wheel_ok_part -= way == 0 ? 1.0f : -1.0f;
        if (wheel_ok_left[way] <= (PC_INPUT_WHEEL_MAX - 1) * WHEEL_PERIOD) wheel_ok_left[way] += WHEEL_PERIOD;
        mouse_pressed(WHEEL_UP + way);
    }
}

void pc_input_vblank(void) {
    bool pad = pc_pad_sdl_ok_trigger();
    int i;

    for (i = 0; i < 2; i++) {
        if (wheel_left[i] > 0) wheel_left[i]--;
        if (wheel_ok_left[i] > 0) wheel_ok_left[i]--;
    }
    if (pad && !ok_pad) pc_input_ok_press();
    ok_pad = pad;
}

void pc_input_reset(void) {
    buttons_down = 0;
    wheel_left[0] = wheel_left[1] = 0;
    wheel_part = 0.0f;
    forget_actions();
}

void pc_input_scheme(int enabled) {
    modern = enabled != 0;
    pc_pad_sdl_scheme(enabled);
    pc_input_reset();
    look_mouse = false;
    ok_pad = false;
}

void pc_input_layout(int layout) {
    pc_pad_sdl_side_buttons(modern && screen == PC_INPUT_PLAY && layout == 1);
}

/* what went down without the focus is no press once it is back */
static void focus_gained(void) {
    if (focused) return;
    focused = true;
    if (modern) pc_input_reset();
    forget_actions();
    ok_pad = pc_pad_sdl_ok_trigger();
}

void pc_input_handle_event(const SDL_Event *event) {
    switch (event->type) {
    case SDL_EVENT_MOUSE_MOTION:
        if (captured) {
            motion_x += event->motion.xrel;
            motion_y += event->motion.yrel;
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        mouse_button(event->button.button, event->button.down);
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        mouse_wheel(&event->wheel);
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
        focus_gained();
        update_capture();
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        focused = false;
        pc_input_reset();
        update_capture();
        break;
    default:
        break;
    }
}

void pc_input_attach(SDL_Window *w) {
    focused = false;
    update_capture();    /* the old window lets the mouse go */
    forget_actions();
    window = w;
    if (w != NULL && (SDL_GetWindowFlags(w) & SDL_WINDOW_INPUT_FOCUS)) focus_gained();
    update_capture();
}
