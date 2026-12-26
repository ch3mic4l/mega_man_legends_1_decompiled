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
enum { MOUSE_NONE, MOUSE_BUTTONS = PC_INPUT_MOUSE_BUTTONS, WHEEL_UP, WHEEL_DOWN };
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
static bool steers;                            /* the look reaches Mega Man: pc_input_steer */

static float motion_x, motion_y;               /* counts since the last pass */
static float carry_x, carry_y;                 /* fractions of a unit */
static s32 look_x, look_y;
static bool look_mouse;                        /* the last pass with any look had mouse motion */
static bool look_stick;                        /* this pass's look had the right stick past its dead zone */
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
    look_stick = false;
}

static void forget_actions(void) {
    ok_event = ok_mouse = ok_held = ok_pressed = false;
    wheel_ok_left[0] = wheel_ok_left[1] = 0;
    wheel_ok_part = 0.0f;
    forget_look();
}

/* The mouse's OK button presses Cross while a menu or a text box is up. Control scheme 1.0 has no mouse button of its own: there a button the player
 * gave to a pad button keeps only that. */
static bool ok_is_cross(void) {
    int i;

    if (screen == PC_INPUT_PLAY || ok_source == MOUSE_NONE) return false;
    for (i = 0; !modern && i < 16; i++) {
        if (button_source[i] == ok_source) return false;
    }
    return true;
}

static void update_capture(void) {
    static bool warned;
    bool capture = window != NULL && focused && steers && screen != PC_INPUT_MENU && (wanted() & PC_INPUT_LOOK);

    if (capture == captured) return;
    captured = capture;
    motion_x = motion_y = 0.0f;
    /* SDL drops the motion that still waits in its queue when the mode changes: what was moved while the mouse was free turns nothing. */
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

void pc_input_steer(int on) {
    steers = on != 0;
    update_capture();
}

void pc_input_set_screen(PcInputScreen now) {
    PcInputScreen before = screen;

    screen = now == PC_INPUT_PLAY ? before : now;    /* the one of the two that is no play */
    if ((before == PC_INPUT_PLAY) != (now == PC_INPUT_PLAY) && (modern ? ok_source != MOUSE_NONE : ok_is_cross())) {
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
    pc_pad_sdl_menu_arrows(modern && screen != PC_INPUT_PLAY);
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
static bool source_down(int source);

void pc_input_pass(void) {
    u32 want = focused ? wanted() : 0;    /* without the focus every action is neutral */

    if ((want & PC_INPUT_LOOK) && screen != PC_INPUT_MENU) {
        float mouse = MOUSE_UNITS * (float)settings.mouse_sensitivity / 100.0f;
        float stick = STICK_UNITS * (float)settings.stick_sensitivity / 100.0f;
        float x, y;

        /* SDL's y grows downwards for both */
        stick_look(&x, &y);
        look_stick = x != 0.0f || y != 0.0f;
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

int pc_input_look_stick(void) {
    return look_stick;
}

int pc_input_stick_there(void) {
    return pc_pad_sdl_gamepad_count() > 0;
}

u16 pc_input_gamepad_held(void) {
    return pc_pad_sdl_gamepads();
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

int pc_input_ok_alone(void) {
    return pc_pad_sdl_ok_alone() || (focused && ok_bound && !ok_is_cross() && source_down(ok_source));
}

u16 pc_input_ok_bits(void) {
    return pc_pad_sdl_ok_bits();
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

static const char *mouse_name(int source) {
    static char text[24];
    static const char *const names[] = {"none", "left", "middle", "right", "x1", "x2"};

    if (source == WHEEL_UP) return "wheel_up";
    if (source == WHEEL_DOWN) return "wheel_down";
    if (source < (int)SDL_arraysize(names)) return names[source];
    snprintf(text, sizeof(text), "button%d", source);
    return text;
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

int pc_input_mouse_ok_source(void) {
    int cross = ok_bound ? MOUSE_NONE : pc_input_mouse_source(PC_PAD_CROSS);

    if (ok_source != MOUSE_NONE && ok_source <= MOUSE_BUTTONS) return ok_source;
    return cross != MOUSE_NONE && (cross <= MOUSE_BUTTONS || ok_source == MOUSE_NONE) ? cross : ok_source;
}

u16 pc_input_mouse_mask(void) {
    bool ok = ok_is_cross();
    u16 mask = 0;
    int i;

    if (modern && !focused) return 0;
    for (i = 0; i < 16; i++) {
        int source = source_for(i);
        if (ok && source == ok_source) continue;
        if (source_down(source)) mask |= (u16)(1u << i);
    }
    if (ok && focused && source_down(ok_source)) mask |= PC_PAD_CROSS;
    return mask;
}

u16 pc_input_mouse_ok_mask(void) {
    bool as_cross = ok_is_cross();
    int i, cross = ok_bound ? MOUSE_NONE : pc_input_mouse_source(PC_PAD_CROSS);
    u16 mask = as_cross && focused && source_down(ok_source) ? PC_PAD_CROSS : 0;

    if (modern && !focused) return 0;
    for (i = 0; i < 16; i++) {
        int source = source_for(i);

        if ((source == ok_source && !as_cross) || (source == cross && source != ok_source)) {
            if (source_down(source)) mask |= (u16)(1u << i);
        }
    }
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
    pc_pad_sdl_menu_arrows(modern && screen != PC_INPUT_PLAY);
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

/* --- bindings while the game runs (bind.h) --- */

/* The gamepad inputs the gate knows: SDL's buttons, the two triggers, then the left stick's left, right, up and down. */
enum { PAD_TRIGGERS = SDL_GAMEPAD_BUTTON_COUNT, PAD_STICK = PAD_TRIGGERS + 2, PAD_INPUTS = PAD_STICK + 4 };
SDL_COMPILE_TIME_ASSERT(pad_inputs_fit, PAD_INPUTS <= 64);

static bool key_held[SDL_SCANCODE_COUNT];
static bool key_dead[SDL_SCANCODE_COUNT];                 /* held since the last pc_bind_let_go: its repeats are nobody's */
static u32 mouse_held;                                    /* as buttons_down, which a let-go clears */
static int wheel_quiet = PC_BIND_WHEEL_QUIET;             /* vblanks since the last notch, up to this */
static bool wheel_dead;                                   /* the wheel was turning at the last pc_bind_let_go and still is */
static struct {
    SDL_JoystickID id;
    uint64_t dead;                                             /* by input: held since the last pc_bind_let_go */
} pad_gate[PC_PAD_SDL_MAX_GAMEPADS];
static struct {
    PcCapture state;
    PcBindColumn column;
    int input;
    int left;                                             /* vblanks */
    float wheel;
} capture;

u32 pc_bind_row(int index) {
    return pc_pad_sdl_row(index);
}

/* a gamepad's input is its source + 1: SDL's first button is 0 */
int pc_bind_default(PcBindColumn column, u32 bit, int n, int modern) {
    if (column == PC_BIND_MOUSE) return bit == PC_INPUT_OK_BIT && n == 0 ? SDL_BUTTON_LEFT : PC_BIND_NONE;
    return pc_pad_sdl_default_source(column == PC_BIND_GAMEPAD, bit, n, modern) + (column == PC_BIND_GAMEPAD);
}

int pc_bind_input(PcBindColumn column, const char *name) {
    int source;

    if (column == PC_BIND_MOUSE) return mouse_source(name);
    source = pc_pad_sdl_source_named(column == PC_BIND_GAMEPAD, name);
    return source == PC_PAD_SDL_BAD_NAME ? -1 : source + (column == PC_BIND_GAMEPAD);
}

const char *pc_bind_name(PcBindColumn column, int input) {
    if (input == PC_BIND_NONE) return "none";
    if (column == PC_BIND_MOUSE) return mouse_name(input);
    return pc_pad_sdl_source_name(column == PC_BIND_GAMEPAD, input - (column == PC_BIND_GAMEPAD));
}

/* --- the names a player reads (bind.h, pc_bind_names) --- */

/* Prefer the name used by bindings. Narrow places use the legends found on keys, keeping
 * keypad, side and direction distinctions even for the unusual SDL names. */
static void key_names(PcBindNames *n, int key) {
    static const struct { const char *name, *shorter; } forms[] = {
        {"Backspace","Bksp"}, {"PrintScreen","PrtSc"}, {"PageUp","PgUp"}, {"PageDown","PgDn"},
        {"ScrollLock","ScrLk"}, {"CapsLock","Caps"}, {"Numlock","NumLk"}, {"Insert","Ins"}, {"Delete","Del"},
        {"NonUSBackslash","ISO \\"}, {"Application","App"}, {"VolumeUp","Vol+"}, {"VolumeDown","Vol-"},
        {"Keypad = (AS400)","AS400 ="}, {"Keypad Backspace","KP Bksp"}, {"Keypad MemStore","KP MS"},
        {"Keypad MemRecall","KP MR"}, {"Keypad MemClear","KP MC"}, {"Keypad MemAdd","KP M+"},
        {"Keypad MemSubtract","KP M-"}, {"Keypad MemMultiply","KP M*"}, {"Keypad MemDivide","KP M/"},
        {"Keypad ClearEntry","KP CE"}, {"Keypad Binary","KP Bin"}, {"Keypad Octal","KP Oct"},
        {"Keypad Decimal","KP Dec"}, {"Keypad Hexadecimal","KP Hex"}, {"Clear / Again","Clr/Again"},
        {"ThousandsSeparator","1000 sep"}, {"DecimalSeparator","Dec sep"}, {"CurrencyUnit","Curr unit"},
        {"CurrencySubUnit","Curr sub"}, {"ChannelUp","Ch+"}, {"ChannelDown","Ch-"},
        {"MediaPlay","Play"}, {"MediaPause","AV Pause"}, {"MediaRecord","Record"}, {"MediaFastForward","Fast fwd"},
        {"MediaRewind","Rewind"}, {"MediaTrackNext","Next trk"}, {"MediaTrackPrevious","Prev trk"},
        {"MediaStop","AV Stop"}, {"MediaPlayPause","Play/Pause"}, {"MediaSelect","AV Select"},
        {"AC Properties","AC Props"}, {"AC Bookmarks","AC Marks"}, {"AC Forward","AC Fwd"}, {"AC Refresh","AC Reload"}
    };
    static const struct { const char *prefix, *abbr; } prefixes[] = {
        {"Left ","L "}, {"Right ","R "}, {"International ","Intl "}, {"Language ","Lang "}, {"Keypad ","KP "}
    };
    const char *name = key == SDL_SCANCODE_UNKNOWN ? "Unbound" : key == SDL_SCANCODE_RETURN ? "Enter" :
                       SDL_GetScancodeName((SDL_Scancode)key);
    snprintf(n->whole, sizeof(n->whole), "%s", name);
    for (size_t i = 0; i < SDL_arraysize(forms); i++) {
        if (!strcmp(name, forms[i].name)) {
            snprintf(n->brief, sizeof(n->brief), "%s", forms[i].shorter);
            return;
        }
    }
    for (size_t i = 0; i < SDL_arraysize(prefixes); i++) {
        size_t len = strlen(prefixes[i].prefix);
        if (!strncmp(name, prefixes[i].prefix, len)) {
            snprintf(n->brief, sizeof(n->brief), "%s%s", prefixes[i].abbr, name + len);
            return;
        }
    }
    snprintf(n->brief, sizeof(n->brief), "%s", name);
}

/* The last strip of a text line has 46 pixels of ink (../key_names.c). Keep an ordinary legend when it
 * fits, and distinguish keypad, media, browser and mouse sources. */
static void key_tight(PcBindNames *n, int key) {
    static const struct { const char *legend, *tight; } forms[] = {
        {"Space","Spc"}, {"Unbound","None"}, {"L Shift","LShft"}, {"R Shift","RShft"},
        {"Execute","Exec"}, {"AltErase","AltEr"}, {"Separator","Sep"}, {"Clr/Again","ClrAg"},
        {"1000 sep","1kSp"}, {"Dec sep","DSep"}, {"Curr unit","Curr"}, {"Curr sub","C sub"},
        {"AS400 =","AS4="}, {"KP 00","K00"}, {"KP 000","K000"}, {"KP Enter","KPEnt"}, {"KP Bksp","KPBk"},
        {"KP Tab","KTab"}, {"KP Space","KPSp"}, {"KP XOR","KXor"}, {"KP +/-","KP+-"},
        {"KP Clear","KPClr"}, {"KP Oct","KOct"}, {"KP Dec","KDec"}, {"KP Hex","KHex"},
        {"ModeSwitch","Mode"}, {"AV Pause","AV II"}, {"Fast fwd","Fast"}, {"Next trk","Next"},
        {"Prev trk","Prev"}, {"AV Stop","AV St"}, {"Play/Pause","PlayII"}, {"AV Select","AVSl"},
        {"AC New","New"}, {"AC Open","Open"}, {"AC Close","Close"}, {"AC Exit","Exit"},
        {"AC Save","Save"}, {"AC Print","Print"}, {"AC Props","Props"}, {"AC Search","Srch"},
        {"AC Home","WebH"}, {"AC Back","Back"}, {"AC Fwd","Fwd"}, {"AC Stop","WebS"},
        {"AC Reload","Rld"}, {"AC Marks","Fav"}, {"SoftLeft","Sft L"}, {"SoftRight","Sft R"},
        {"EndCall","Hang"}
    };
    const char *shortest = n->brief;
    if (key == SDL_SCANCODE_RETURN2) shortest = "Ret2";
    else if (!strncmp(shortest, "Lang ", 5)) {
        snprintf(n->tight, sizeof(n->tight), "Lng%c", shortest[5]);
        return;
    } else {
        for (size_t i = 0; i < SDL_arraysize(forms); i++)
            if (!strcmp(shortest, forms[i].legend)) {
                shortest = forms[i].tight;
                break;
            }
    }
    snprintf(n->tight, sizeof(n->tight), "%s", shortest);
}

static void mouse_names(PcBindNames *n, int mouse) {
    static const char *const names[] = {"", "Left click", "Middle click", "Right click", "Side 1", "Side 2"};
    static const char *const brief[] = {"", "L-click", "Mid-click", "R-click", "Side 1", "Side 2"};
    static const char *const tight[] = {"", "LMB", "MMB", "RMB", "Side1", "Side2"};
    if (mouse == MOUSE_NONE) {
        snprintf(n->whole, sizeof(n->whole), "Unbound");
        snprintf(n->brief, sizeof(n->brief), "Unbound");
        snprintf(n->tight, sizeof(n->tight), "None");
    } else if (mouse <= SDL_BUTTON_X2) {
        snprintf(n->tight, sizeof(n->tight), "%s", tight[mouse]);
        snprintf(n->whole, sizeof(n->whole), "%s", names[mouse]);
        snprintf(n->brief, sizeof(n->brief), "%s", brief[mouse]);
    } else if (mouse > MOUSE_BUTTONS) {
        /* `Whup` and `Whdn` were hard to read: the wheel and its direction are two words in every form. The last strip of a text line
         * (46 pixels) has no room for `down` beside any other letter, so only there it is `dn` */
        snprintf(n->tight, sizeof(n->tight), "Whl %s", mouse == WHEEL_UP ? "up" : "dn");
        snprintf(n->whole, sizeof(n->whole), "Wheel %s", mouse == WHEEL_UP ? "up" : "down");
        snprintf(n->brief, sizeof(n->brief), "Whl %s", mouse == WHEEL_UP ? "up" : "down");
    } else {
        snprintf(n->tight, sizeof(n->tight), "M%d", mouse);
        snprintf(n->whole, sizeof(n->whole), "Mouse %d", mouse);
        snprintf(n->brief, sizeof(n->brief), "Mouse %d", mouse);
    }
}

void pc_bind_names(PcBindColumn column, int input, PcBindNames *out) {
    memset(out, 0, sizeof(*out));
    if (column == PC_BIND_KEYBOARD) {
        key_names(out, input);
        key_tight(out, input);
    } else if (column == PC_BIND_MOUSE) {
        mouse_names(out, input);
    }
}

const char *pc_bind_refused(PcBindColumn column, int input) {
    if (column == PC_BIND_KEYBOARD && input == SDL_SCANCODE_ESCAPE) return "This key opens the menu.";
    if (column == PC_BIND_KEYBOARD && input == SDL_SCANCODE_F11) return "This key turns full screen on and off.";
    /* the settings file has names only: one that does not lead back to the input would be another one after a restart */
    if (pc_bind_input(column, pc_bind_name(column, input)) != input) {
        return column == PC_BIND_KEYBOARD ? "This key cannot be used." : "This button cannot be used.";
    }
    return NULL;
}

int pc_bind_moved_key(u32 bit, const char *name) {
    return pc_pad_sdl_moved_key(bit, name);
}

int pc_bind_apply(PcBindColumn column, u32 bit, const char *name) {
    if (column != PC_BIND_MOUSE) {
        return *name == 0 ? pc_pad_sdl_bind_default(column == PC_BIND_GAMEPAD, bit) : pc_pad_sdl_bind(column == PC_BIND_GAMEPAD, bit, name);
    }
    if (*name != 0) return pc_input_bind_mouse(bit, name);
    if (bit != PC_INPUT_OK_BIT) return pc_input_bind_mouse(bit, "none");
    ok_source = SDL_BUTTON_LEFT;
    ok_bound = false;
    return 0;
}

static int pad_input_down(SDL_Gamepad *pad, int input) {
    int x = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);

    switch (input - PAD_TRIGGERS) {
    case 0: return SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) >= PC_PAD_SDL_TRIGGER_MIN;
    case 1: return SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) >= PC_PAD_SDL_TRIGGER_MIN;
    case 2: return x <= -PC_PAD_SDL_STICK_MIN;
    case 3: return x >= PC_PAD_SDL_STICK_MIN;
    case 4: return y <= -PC_PAD_SDL_STICK_MIN;
    case 5: return y >= PC_PAD_SDL_STICK_MIN;
    default: return SDL_GetGamepadButton(pad, (SDL_GamepadButton)input);
    }
}

static uint64_t pad_down(SDL_Gamepad *pad) {
    uint64_t down = 0;
    int i;

    for (i = 0; i < PAD_INPUTS; i++) {
        if (pad_input_down(pad, i)) down |= (uint64_t)1 << i;
    }
    return down;
}

static bool anything_held(void) {
    int i;

    for (i = 0; i < SDL_SCANCODE_COUNT; i++) {
        if (key_held[i]) return true;
    }
    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        SDL_Gamepad *pad = pc_pad_sdl_gamepad(i);

        if (pad != NULL && pad_down(pad) != 0) return true;
    }
    return mouse_held != 0 || wheel_quiet < PC_BIND_WHEEL_QUIET;
}

void pc_bind_let_go(void) {
    int i;

    for (i = 0; i < SDL_SCANCODE_COUNT; i++) key_dead[i] = key_held[i];
    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        SDL_Gamepad *pad = pc_pad_sdl_gamepad(i);

        pad_gate[i].id = pad != NULL ? SDL_GetGamepadID(pad) : 0;
        pad_gate[i].dead = pad != NULL ? pad_down(pad) : 0;
    }
    wheel_dead = wheel_quiet < PC_BIND_WHEEL_QUIET;
    pc_pad_sdl_release_keys();
    pc_input_reset();
}

/* the dead inputs of this gamepad; NULL when it was not there at the let-go */
static uint64_t *dead_inputs(SDL_JoystickID id) {
    int i;

    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        if (id != 0 && pad_gate[i].id == id) return &pad_gate[i].dead;
    }
    return NULL;
}

int pc_input_gate_pad(SDL_Gamepad *pad, int source, int pressed) {
    uint64_t *dead;

    if (source < 0) return 0;
    dead = dead_inputs(SDL_GetGamepadID(pad));
    if (!pressed) {
        if (dead != NULL) *dead &= ~((uint64_t)1 << source);
        return 0;
    }
    return capture.state == PC_CAPTURE_OFF && (dead == NULL || !(*dead >> source & 1));
}

int pc_input_gate_stick(SDL_Gamepad *pad, int axis, int value) {
    int low = pc_input_gate_pad(pad, PAD_STICK + 2 * axis, value <= -PC_PAD_SDL_STICK_MIN);
    int high = pc_input_gate_pad(pad, PAD_STICK + 2 * axis + 1, value >= PC_PAD_SDL_STICK_MIN);

    return low || high ? value : 0;
}

int pc_capture_start(PcBindColumn column) {
    if (column == PC_BIND_GAMEPAD && pc_pad_sdl_gamepad_count() == 0) return -1;
    memset(&capture, 0, sizeof(capture));
    capture.state = PC_CAPTURE_LET_GO;
    capture.column = column;
    capture.left = PC_CAPTURE_VBLANKS;
    pc_bind_let_go();
    return 0;
}

PcCapture pc_capture_state(int *input) {
    *input = capture.state == PC_CAPTURE_TAKEN ? capture.input : PC_BIND_NONE;
    return capture.state;
}

int pc_capture_left(void) {
    return capture.left;
}

void pc_capture_stop(void) {
    if (capture.state == PC_CAPTURE_OFF) return;
    capture.state = PC_CAPTURE_OFF;
    pc_bind_let_go();
}

static bool capture_waits(void) {
    return capture.state == PC_CAPTURE_LET_GO || capture.state == PC_CAPTURE_LISTENING;
}

static void capture_press(PcBindColumn column, int input) {
    if (capture.state != PC_CAPTURE_LISTENING || column != capture.column) return;
    capture.state = PC_CAPTURE_TAKEN;
    capture.input = input;
}

/* SDL sends no event for a Guide button pressed again within a quarter second of its release, so the gamepads are read as well. Everything was
 * let go before the capture listened: what is down is new. */
static void capture_poll(void) {
    int i, input;

    if (capture.column != PC_BIND_GAMEPAD) return;
    for (i = 0; i < PC_PAD_SDL_MAX_GAMEPADS; i++) {
        SDL_Gamepad *pad = pc_pad_sdl_gamepad(i);

        for (input = 0; pad != NULL && input < PAD_STICK; input++) {
            if (pad_input_down(pad, input)) capture_press(PC_BIND_GAMEPAD, input + 1);
        }
    }
}

void pc_input_capture_vblank(void) {
    if (wheel_quiet < PC_BIND_WHEEL_QUIET) wheel_quiet++;
    else wheel_dead = false;
    capture_poll();
    if (!capture_waits()) return;
    if (capture.left-- <= 0 || (capture.column == PC_BIND_GAMEPAD && pc_pad_sdl_gamepad_count() == 0)) {
        capture.state = PC_CAPTURE_GAVE_UP;
    } else if (capture.state == PC_CAPTURE_LET_GO && !anything_held()) {
        capture.state = PC_CAPTURE_LISTENING;
        capture.left = PC_CAPTURE_VBLANKS;
    }
}

bool pc_input_owns_key(const SDL_Event *event) {
    SDL_Scancode key = event->key.scancode;

    if ((event->type != SDL_EVENT_KEY_DOWN && event->type != SDL_EVENT_KEY_UP) || (unsigned)key >= SDL_SCANCODE_COUNT) return false;
    if (event->type == SDL_EVENT_KEY_UP) return key_held[key];
    return capture.state != PC_CAPTURE_OFF || (event->key.repeat && key_dead[key]);
}

bool pc_input_gate_event(const SDL_Event *event) {
    bool on = capture.state != PC_CAPTURE_OFF;
    SDL_Scancode key = event->key.scancode;
    int button = event->button.button;
    SDL_Gamepad *pad;
    uint64_t *dead;
    float y;

    switch (event->type) {
    case SDL_EVENT_KEY_DOWN:
        if ((unsigned)key >= SDL_SCANCODE_COUNT) return on;
        if (event->key.repeat && (on || key_dead[key])) return true;
        key_held[key] = true;
        key_dead[key] = false;
        if (on && key == SDL_SCANCODE_ESCAPE) {
            if (capture_waits()) capture.state = PC_CAPTURE_GAVE_UP;
        } else if (on) {
            capture_press(PC_BIND_KEYBOARD, key);
        }
        return on;
    case SDL_EVENT_KEY_UP:
        if ((unsigned)key < SDL_SCANCODE_COUNT) key_held[key] = key_dead[key] = false;
        return false;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (button < 1 || button > MOUSE_BUTTONS) return on;
        mouse_held |= 1u << (button - 1);
        if (on) capture_press(PC_BIND_MOUSE, button);
        return on;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (button >= 1 && button <= MOUSE_BUTTONS) mouse_held &= ~(1u << (button - 1));
        return false;
    case SDL_EVENT_MOUSE_WHEEL:
        wheel_quiet = 0;
        if (capture.state != PC_CAPTURE_LISTENING) return on || wheel_dead;
        y = event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -event->wheel.y : event->wheel.y;
        capture.wheel = capture.wheel * y < 0.0f ? y : capture.wheel + y;
        if (fabsf(capture.wheel) >= 1.0f) capture_press(PC_BIND_MOUSE, capture.wheel > 0.0f ? WHEEL_UP : WHEEL_DOWN);
        return true;
    case SDL_EVENT_MOUSE_MOTION:
        return on;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        pad = SDL_GetGamepadFromID(event->gbutton.which);
        if (on && pad != NULL) capture_press(PC_BIND_GAMEPAD, event->gbutton.button + 1);
        return on;
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
        dead = dead_inputs(event->gbutton.which);
        if (dead != NULL) *dead &= ~((uint64_t)1 << event->gbutton.button);
        return false;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        pad = SDL_GetGamepadFromID(event->gaxis.which);
        if (on && pad != NULL && event->gaxis.value >= PC_PAD_SDL_TRIGGER_MIN) {
            if (event->gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER) capture_press(PC_BIND_GAMEPAD, PAD_TRIGGERS + 1);
            if (event->gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) capture_press(PC_BIND_GAMEPAD, PAD_TRIGGERS + 2);
        }
        dead = dead_inputs(event->gaxis.which);
        if (dead != NULL && event->gaxis.value < PC_PAD_SDL_TRIGGER_MIN) {
            if (event->gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER) *dead &= ~((uint64_t)1 << PAD_TRIGGERS);
            if (event->gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) *dead &= ~((uint64_t)1 << (PAD_TRIGGERS + 1));
        }
        return on;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        memset(key_held, 0, sizeof(key_held));
        memset(key_dead, 0, sizeof(key_dead));
        mouse_held = 0;
        wheel_quiet = PC_BIND_WHEEL_QUIET;
        wheel_dead = false;
        if (capture_waits()) capture.state = PC_CAPTURE_GAVE_UP;
        return false;
    default:
        return false;
    }
}
