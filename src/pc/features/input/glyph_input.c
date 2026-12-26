/* Translate the active bindings, without changing what the game receives. */
#include "../glyphs.h"
#include "input_sdl.h"
#include "pad_sdl.h"

#include <string.h>
#include <stdio.h>

static GlyphLayout automatic(SDL_GamepadType type) {
    switch (type) {
    case SDL_GAMEPAD_TYPE_XBOX360:
    case SDL_GAMEPAD_TYPE_XBOXONE:
        return GLYPH_YBAX;
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
    case SDL_GAMEPAD_TYPE_GAMECUBE:
        return GLYPH_XABY;
    default:
        return GLYPH_SHAPES;
    }
}

static void label(Glyph *g, const char *s) {
    /* Output was cleared by pc_glyph_bindings. Copy at most two characters. */
    memcpy(g->label, s, strnlen(s, 2));
}

static void number(Glyph *g, char prefix, int n) {
    g->label[0] = n < 10 ? prefix : '0' + n / 10;
    g->label[1] = '0' + n % 10;
}

/* The names are the input layer's (bind.h, pc_bind_names): a key or a mouse input has the same ones wherever it is shown. */
static void names(Glyph *g, PcBindColumn column, int input) {
    PcBindNames n;

    pc_bind_names(column, input, &n);
    snprintf(g->name, sizeof(g->name), "%s", n.whole);
    snprintf(g->compact, sizeof(g->compact), "%s", n.brief);
    snprintf(g->tight, sizeof(g->tight), "%s", n.tight);
}

static void key_with_tight_form(Glyph *g, int key) {
    names(g, PC_BIND_KEYBOARD, key);
}

static void mouse_name(Glyph *g, int mouse) {
    names(g, PC_BIND_MOUSE, mouse);
}

static void keycap(Glyph *g, int key) {
    static const struct { int key; const char *name; } names[] = {
        {SDL_SCANCODE_SPACE,"Sp"}, {SDL_SCANCODE_RETURN,"En"}, {SDL_SCANCODE_KP_ENTER,"KE"},
        {SDL_SCANCODE_LSHIFT,"LS"}, {SDL_SCANCODE_RSHIFT,"RS"}, {SDL_SCANCODE_TAB,"Tb"},
        {SDL_SCANCODE_LCTRL,"LC"}, {SDL_SCANCODE_RCTRL,"RC"}, {SDL_SCANCODE_BACKSPACE,"Bk"},
        {SDL_SCANCODE_LALT,"LA"}, {SDL_SCANCODE_RALT,"RA"}, {SDL_SCANCODE_DELETE,"De"},
        {SDL_SCANCODE_HOME,"Hm"}, {SDL_SCANCODE_END,"Ed"}, {SDL_SCANCODE_INSERT,"In"},
        {SDL_SCANCODE_PAGEUP,"PU"}, {SDL_SCANCODE_PAGEDOWN,"PD"}, {SDL_SCANCODE_CAPSLOCK,"CL"},
        {SDL_SCANCODE_UP,"^"}, {SDL_SCANCODE_DOWN,"v"}, {SDL_SCANCODE_LEFT,"<"}, {SDL_SCANCODE_RIGHT,">"},
        {SDL_SCANCODE_UNKNOWN,"-"}
    };
    size_t i;
    const char *name;
    for (i = 0; i < SDL_arraysize(names); i++) {
        if (key == names[i].key) {
            label(g, names[i].name);
            return;
        }
    }
    if (key >= SDL_SCANCODE_F1 && key <= SDL_SCANCODE_F12) {
        number(g, 'F', key - SDL_SCANCODE_F1 + 1);
    } else if (key >= SDL_SCANCODE_KP_1 && key <= SDL_SCANCODE_KP_0) {
        number(g, 'K', (key - SDL_SCANCODE_KP_1 + 1) % 10);
    } else {
        name = SDL_GetScancodeName((SDL_Scancode)key);
        if (name && strlen(name) == 1) label(g, name);
        else number(g, 'K', key % 100);
    }
}

static void pad_picture(Glyph *g, GlyphLayout layout, int source) {
    /* In font order, then the two menu buttons. */
    static const int buttons[] = {
        SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_NORTH, SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_WEST,
        SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_COUNT,
        SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_COUNT + 1,
        SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_BACK,
        SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK,
        SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
        SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT
    };
    static const char *const labels[][10] = {
        {"B","Y","A","X","LB","LT","RB","RT","Mn","Vw"},
        {"A","X","B","Y","L","ZL","R","ZR","+","-"},
        {"","","","","","","","","St","Se"}
    };
    static const char *const shared[] = {"L3","R3","^",">","v","<"};
    int i;
    for (i = 0; i < 16; i++) {
        if (buttons[i] != source) continue;
        if (layout == GLYPH_SHAPES && i < 8) {
            g->style = GLYPH_ORIGINAL;
            g->original = i;
        } else {
            g->style = i < 4 ? GLYPH_FACE : GLYPH_CAP;
            label(g, i < 10 ? labels[layout - GLYPH_YBAX][i] : shared[i - 10]);
        }
        return;
    }
    if (source < 0) label(g, "?");
    else number(g, 'P', source);
}

GlyphLayout pc_glyph_pad_layout(void) {
    GlyphLayout layout = pc_glyph_layout();
    SDL_GamepadType type;

    if (layout == GLYPH_AUTO) {
        pc_pad_sdl_device(&type);
        layout = pc_pad_sdl_gamepad_count() != 0 ? automatic(type) : GLYPH_SHAPES;
    }
    return layout == GLYPH_YBAX || layout == GLYPH_XABY ? layout : GLYPH_SHAPES;
}

/* Headless replays have no SDL events. A real device always takes precedence. */
static int script_pad;

void pc_glyph_script_pad(void) {
    script_pad = 1;
    pc_glyph_refresh();
}

void pc_glyph_bindings(GlyphLayout layout, Glyph out[8]) {
    static const u32 bits[] = {PC_PAD_CIRCLE, PC_PAD_TRIANGLE, PC_PAD_CROSS, PC_PAD_SQUARE,
                               PC_PAD_L1, PC_PAD_L2, PC_PAD_R1, PC_PAD_R2};
    SDL_GamepadType type;
    PcDevice device = pc_pad_sdl_device(&type);
    int i;
    if (layout == GLYPH_AUTO) layout = automatic(type);
    memset(out, 0, 8 * sizeof(*out));
    if ((device == PC_DEVICE_NONE && !script_pad) || layout < GLYPH_YBAX || layout > GLYPH_SHAPES) {
        for (i = 0; i < 8; i++) {
            out[i].style = GLYPH_ORIGINAL;
            out[i].original = i;
        }
        return;
    }
    for (i = 0; i < 8; i++) {
        int mouse = pc_input_mouse_source(bits[i]);
        int key = pc_pad_sdl_source(0, bits[i]);
        if (device == PC_DEVICE_PAD || device == PC_DEVICE_NONE) {
            pad_picture(out + i, layout, pc_pad_sdl_source(1, bits[i]));
        } else if (mouse && (device == PC_DEVICE_MOUSE || !key)) {
            mouse_name(out + i, mouse);
            if (mouse > 32) label(out + i, mouse == 33 ? "W^" : "Wv");
            else {
                if (mouse >= 10) out[i].style = GLYPH_MOUSE_NUMBER;
                number(out + i, 'M', mouse);
            }
        } else {
            key_with_tight_form(out + i, key);
            keycap(out + i, key);
        }
    }
}

/* Lock-on can use one click for both shoulders. The Options page turn accepts
 * just one shoulder at a time, so show the separate keyboard inputs there. */
const Glyph *pc_glyph_page_keys(const Glyph *keys) {
    static Glyph pages[8];
    if (!keys || strcmp(keys[5].name, keys[7].name)) return keys;
    int left = pc_pad_sdl_source(0, PC_PAD_L2), right = pc_pad_sdl_source(0, PC_PAD_R2);
    int mouse = pc_input_mouse_source(PC_PAD_L2), other = pc_input_mouse_source(PC_PAD_R2);
    memcpy(pages, keys, sizeof(pages));
    if (mouse && mouse != other) mouse_name(pages + 5, mouse);
    else key_with_tight_form(pages + 5, left != right ? left : SDL_SCANCODE_UNKNOWN);
    if (other && other != mouse) mouse_name(pages + 7, other);
    else key_with_tight_form(pages + 7, left != right ? right : SDL_SCANCODE_UNKNOWN);
    return pages;
}

PcBindColumn pc_glyph_ok(int *input, Glyph *picture) {
    SDL_GamepadType type;
    PcDevice device = pc_pad_sdl_device(&type);
    GlyphLayout layout = pc_glyph_layout();
    int pad = pc_pad_sdl_ok_source(1), key = pc_pad_sdl_ok_source(0), mouse = pc_input_mouse_ok_source();
    int here = device == PC_DEVICE_KEY || device == PC_DEVICE_MOUSE, wheel = mouse > PC_INPUT_MOUSE_BUTTONS;

    memset(picture, 0, sizeof(*picture));
    if (mouse && ((here && !wheel && (device == PC_DEVICE_MOUSE || !key)) || (pad < 0 && !key))) {
        *input = mouse;
        return PC_BIND_MOUSE;
    }
    if (key && (here || pad < 0)) {
        *input = key;
        return PC_BIND_KEYBOARD;
    }
    if (layout == GLYPH_AUTO) layout = automatic(type);
    pad_picture(picture, layout == GLYPH_OFF ? GLYPH_SHAPES : layout, pad);
    *input = PC_BIND_NONE;
    return PC_BIND_GAMEPAD;
}
