/* The option table of 2.0: the rows, their values and when a change comes into force (option_table.h). */
#include "option_table.h"

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

/* `built` of a row whose feature does not exist yet. The tests build the table a second time with 1. */
#ifndef PC_OPTION_LATER
#define PC_OPTION_LATER 0
#endif

/* Depth, motion, shift and the separate text layer feed the picture (features/upscale/live.h). The tests build it with 0 too. */
#ifndef PC_FSR_JOINED
#define PC_FSR_JOINED 1
#endif

#define NOT_BUILT "Not included in this build"
#define AT_30 "Works at 30 FPS"
#define NEEDS_SCHEME {PC_OPT_SCHEME, "Needs control scheme 2.0"}
#define CROSSHAIR_OFF "Crosshair is off"
#define NEEDS_RENDERER {PC_OPT_RENDERER, "Needs the High resolution renderer"}
#define NEEDS_UPSCALER {PC_OPT_UPSCALER, "Needs an upscaler"}

#define VALUES(list) .values = list, .high = sizeof(list) / sizeof(*list) - 1
#define TOGGLE .kind = PC_OPTION_TOGGLE, VALUES(toggle)
#define CHOICE(list) .kind = PC_OPTION_CHOICE, VALUES(list)
/* On for a player who has not chosen. See default_of for developer runs. */
#define PLAYER_ON .fallback = PC_OPTION_FOLLOWS, .player = 1
#define RANGE(from, to, start) .kind = PC_OPTION_RANGE, .low = from, .high = to, .fallback = start, .off = start

static const PcOptionValue toggle[] = {{.name = "off", .text = "Off"}, {.name = "on", .text = "On"}};
static const PcOptionValue schemes[] = {
    {.name = "1.0", .text = "1.0 (original)", .help = "The original game's controls. Works when you leave Options."}, {.name = "2.0", .text = "2.0 (mouse and stick aim)", .help = "The mouse or right stick aims. Works when you leave Options."}};
static const PcOptionValue pictures[] = {
    {.name = "shapes", .text = "△○×□", .help = "Controllers show shapes, keys their names. Works at once."}, {.name = "ybax", .text = "YBAX", .help = "Controllers show these letters, keys their names. Works at once."}, {.name = "xaby", .text = "XABY", .help = "Controllers show these letters, keys their names. Works at once."},
    {.name = "auto", .text = "Auto", .help = "Shows what is on your controller or keyboard. Works at once."}};
static const PcOptionValue displays[] = {{.name = "windowed", .text = "Windowed"}, {.name = "fullscreen", .text = "Full screen"}};
static const PcOptionValue renderers[] = {{.name = "original", .text = "Original"}, {.name = "high", .text = "High resolution"}};
static const PcOptionValue resolutions[] = { /* a name's number is the scale (render_scale.c) */
    {.name = "original", .text = "Original (320x240)"}, {.name = "2x", .text = "2x (640x480)"}, {.name = "3x", .text = "3x (960x720)"},
    {.name = "4x", .text = "4x (1280x960)"}, {.name = "6x", .text = "6x (1920x1440)"}, {.name = "8x", .text = "8x (2560x1920)"},
    {.name = "display", .text = "Display"}};
static char versions[2][40] = {"FSR 2.3", "FSR 3.1"};
static const char *refused[2] = {NOT_BUILT, NOT_BUILT};
static int awaited;              /* the device is still to be asked (pc_option_await_device) */
static const char *failed[2];   /* it ran and stopped (pc_option_upscaler_failed) */
static const PcOptionValue upscalers[] = {
    {.name = "off", .text = "Off"},
    {.name = "fsr1", .text = "FSR 1", .help = "Clean edges when the picture is enlarged. Works at once."},
    {.name = "fsr2.3", .text = versions[0], .needs = NEEDS_RENDERER},
    {.name = "fsr3.1", .text = versions[1], .needs = NEEDS_RENDERER}};
static char sizes[5][64];
static const PcOptionValue qualities[] = {
    {.name = "native", .text = "Native", .help = sizes[0]},
    {.name = "quality", .text = "Quality", .help = sizes[1]},
    {.name = "balanced", .text = "Balanced", .help = sizes[2]},
    {.name = "performance", .text = "Performance", .help = sizes[3]},
    {.name = "ultra", .text = "Ultra performance", .help = sizes[4]}};

int pc_option_drawn_scale(int quality, int scale) {
    static const int tenths[] = {10, 15, 17, 20, 30};   /* the library's own ratios */
    int drawn = (scale * 10 + tenths[quality] - 1) / tenths[quality];

    return drawn < 2 ? 2 : drawn;
}

/* The window's size, but never less than is drawn (features/upscale/picture.h). */
static void say_size(int quality, unsigned w, unsigned h, unsigned width, unsigned height) {
    snprintf(sizes[quality], sizeof(sizes[quality]), "Draws %ux%u for %ux%u. Works at once.", w, h, width > w ? width : w, height > h ? height : h);
}

void pc_option_output(int scale, unsigned width, unsigned height) {
    for (int i = 0; i < 5; i++)
        say_size(i, 320u * (unsigned)pc_option_drawn_scale(i, scale), 240u * (unsigned)pc_option_drawn_scale(i, scale), width, height);
}
static const PcOptionValue frame_rates[] = {{.name = "30", .text = "30 FPS (original)"}, {.name = "60", .text = "60 FPS"}};
static const PcOptionValue scalings[] = { /* the names of [display] fit */
    {.name = "4:3", .text = "4:3", .help = "The largest picture in the original shape. Works at once."}, {.name = "integer", .text = "Whole multiples", .help = "Every pixel the same size, with a border. Works at once."}, {.name = "stretch", .text = "Stretch", .help = "Stretches the picture to fill the window. Works at once."}};
static const PcOptionValue filters[] = {{.name = "nearest", .text = "Sharp", .help = "Hard, square pixels. Works at once."}, {.name = "linear", .text = "Smooth", .help = "Blends the pixels together. Works at once."}};

static const PcOptionValue sight_colors[] = {
    {.name = "white", .text = "White"},
    {.name = "red", .text = "Red"},
    {.name = "orange", .text = "Orange"},
    {.name = "yellow", .text = "Yellow"},
    {.name = "green", .text = "Green"},
    {.name = "cyan", .text = "Cyan"},
    {.name = "blue", .text = "Blue"},
    {.name = "pink", .text = "Pink"}};
static const PcOptionValue opacity[] = {
    {.name = "10", .text = "10%"},
    {.name = "20", .text = "20%"},
    {.name = "30", .text = "30%"},
    {.name = "40", .text = "40%"},
    {.name = "50", .text = "50%"},
    {.name = "60", .text = "60%"},
    {.name = "70", .text = "70%"},
    {.name = "80", .text = "80%"},
    {.name = "90", .text = "90%"},
    {.name = "100", .text = "100%"}};

static const PcOptionRow rows[PC_OPT_COUNT] = {
    [PC_OPT_SCHEME] = {.key = "controls.scheme", .page = PC_OPTION_CONTROLS, .label = "Control scheme", .help = "",
        CHOICE(schemes), PLAYER_ON, .applies = PC_OPTION_ON_CLOSE, .built = 1},
    [PC_OPT_MOUSE_SENSITIVITY] = {.key = "controls.mouse_sensitivity", .page = PC_OPTION_CONTROLS, .label = "Mouse sensitivity", .help = "How fast the mouse aims. Works at once.",
        RANGE(1, 10, 5), .needs = NEEDS_SCHEME, .built = 1},
    [PC_OPT_STICK_SENSITIVITY] = {.key = "controls.stick_sensitivity", .page = PC_OPTION_CONTROLS, .label = "Stick sensitivity", .help = "How fast the right stick aims. Works at once.",
        RANGE(1, 10, 5), .needs = NEEDS_SCHEME, .built = 1},
    [PC_OPT_INVERT_STICK] = {.key = "controls.invert_stick", .page = PC_OPTION_CONTROLS, .label = "Invert right stick", .help = "Swaps up and down on the right stick. Works at once.",
        TOGGLE, .needs = NEEDS_SCHEME, .built = 1},
    /* Off is a value only this row has: 1.0 has no mark to turn off, so the row's `off`, which a greyed row reads as, is On, and the three rows
     * below ask for the value itself (pc_option_reason). On in a developer run too: the kept pictures of scheme 2.0 have the mark. */
    [PC_OPT_CROSSHAIR] = {.key = "controls.crosshair", .page = PC_OPTION_CONTROLS, .label = "Crosshair", .help = "Shows the aiming mark. Works at once.",
        TOGGLE, .fallback = 1, .off = 1, .needs = NEEDS_SCHEME, .built = 1},
    [PC_OPT_CROSSHAIR_COLOR] = {.key = "controls.crosshair_color", .page = PC_OPTION_CONTROLS, .label = "Crosshair color", .help = "The color of the aiming mark. Works at once.",
        CHOICE(sight_colors), .needs = NEEDS_SCHEME, .built = 1},
    [PC_OPT_CROSSHAIR_SIZE] = {.key = "controls.crosshair_size", .page = PC_OPTION_CONTROLS, .label = "Crosshair size", .help = "The size of the aiming mark. Works at once.",
        RANGE(1, 10, 4), .needs = NEEDS_SCHEME, .built = 1},
    [PC_OPT_CROSSHAIR_OPACITY] = {.key = "controls.crosshair_opacity", .page = PC_OPTION_CONTROLS, .label = "Crosshair opacity", .help = "How solid the aiming mark is. Works at once.",
        CHOICE(opacity), .fallback = 9, .off = 9, .needs = NEEDS_SCHEME, .built = 1},
    [PC_OPT_BUTTON_PICTURES] = {.key = "controls.button_pictures", .page = PC_OPTION_CONTROLS, .label = "Button pictures", .help = "",
        CHOICE(pictures), .fallback = PC_OPTION_FOLLOWS, .player = 3, .built = 1},
    [PC_OPT_BINDINGS] = {.key = "controls.bindings", .page = PC_OPTION_CONTROLS, .label = "Key bindings",
        .help = "Change keys, mouse and controller buttons. Works at once.",
        .kind = PC_OPTION_ACTION, .built = 1},

    [PC_OPT_DISPLAY] = {.key = "graphics.display", .page = PC_OPTION_GRAPHICS, .label = "Display", .help = "A window or the whole screen, also with F11. Works at once.",
        CHOICE(displays), .setting = "[game] fullscreen", .built = 1},
    [PC_OPT_RENDERER] = {.key = "graphics.renderer", .page = PC_OPTION_GRAPHICS, .label = "Renderer",
        .help = "High resolution draws finer 3D. Works at the next start.",
        CHOICE(renderers), .applies = PC_OPTION_RESTART, .built = 1},
    [PC_OPT_RESOLUTION] = {.key = "graphics.resolution", .page = PC_OPTION_GRAPHICS, .label = "Resolution", .help = "How finely the game is drawn. Works at once.",
        CHOICE(resolutions), .needs = NEEDS_RENDERER, .built = 1},
    [PC_OPT_SMOOTH_EDGES] = {.key = "graphics.smooth_edges", .page = PC_OPTION_GRAPHICS, .label = "Smooth edges",
        .help = "Softens jagged edges. Works at once.",
        TOGGLE, .needs = NEEDS_RENDERER, .built = 1},
    [PC_OPT_UPSCALER] = {.key = "graphics.upscaler", .page = PC_OPTION_GRAPHICS, .label = "Upscaler", .help = "Enlarges the picture with clean edges. Works at once.",
        CHOICE(upscalers), .built = 1},
    [PC_OPT_UPSCALER_QUALITY] = {.key = "graphics.upscaler_quality", .page = PC_OPTION_GRAPHICS, .label = "Upscaler quality", .help = "Faster or finer upscaling. Works at once.",
        CHOICE(qualities), .needs = NEEDS_UPSCALER, .built = PC_OPTION_LATER || PC_FSR_JOINED},
    [PC_OPT_FRAME_RATE] = {.key = "graphics.frame_rate", .page = PC_OPTION_GRAPHICS, .label = "Frame rate",
        .help = "Smoother motion at 60. Game logic stays at 30. Works at once.",
        CHOICE(frame_rates), .needs = NEEDS_RENDERER, .built = 1},
    [PC_OPT_FIX_FLICKER] = {.key = "graphics.fix_flicker", .page = PC_OPTION_GRAPHICS, .label = "Fix flicker",
        .help = "Stops shapes flashing. On by default. Works at once.",
        TOGGLE, PLAYER_ON, .built = 1},
    /* At the original size it would do nothing: its own test greys "On" there (src/pc/features/steady_models.c). */
    [PC_OPT_STEADY_MODELS] = {.key = "graphics.steady_models", .page = PC_OPTION_GRAPHICS, .label = "Steady models",
        .help = "Less wobble at 2x or higher or with Smooth edges. Works at once.",
        TOGGLE, .needs = NEEDS_RENDERER, .built = 1},
    [PC_OPT_SCALING] = {.key = "graphics.scaling", .page = PC_OPTION_GRAPHICS, .label = "Scaling", .help = "",
        CHOICE(scalings), .setting = "[display] fit", .built = 1},
    [PC_OPT_FILTER] = {.key = "graphics.filter", .page = PC_OPTION_GRAPHICS, .label = "Filter", .help = "",
        CHOICE(filters), .setting = "[display] filter", .built = 1},

    [PC_OPT_RUN_AND_SHOOT] = {.key = "game.run_and_shoot", .page = PC_OPTION_GAME, .label = "Run and shoot", .help = "Fire the buster while you walk. Works when you leave Options.",
        TOGGLE, PLAYER_ON, .applies = PC_OPTION_ON_CLOSE, .built = 1},
    [PC_OPT_FAST_LOADING] = {.key = "game.fast_loading", .page = PC_OPTION_GAME, .label = "Fast loading",
        .help = "Speeds up memory card and stage loads. Works from the next load.",
        TOGGLE, PLAYER_ON, .applies = PC_OPTION_NEXT_LOAD, .built = 1},
    [PC_OPT_SAVE_ANYWHERE] = {.key = "game.save_anywhere", .page = PC_OPTION_GAME, .label = "Save anywhere", .help = "Adds Save to the START menu. Works when you leave Options.",
        TOGGLE, PLAYER_ON, .applies = PC_OPTION_ON_CLOSE, .built = 1},
    [PC_OPT_PAUSE_BACKGROUND] = {.key = "game.pause_background", .page = PC_OPTION_GAME, .label = "Pause in background",
        .help = "Pause the game and sound when you leave the window. Works at once.",
        TOGGLE, PLAYER_ON, .built = 1},
    /* Not on the screen (the user, 2026-12-29: the game's menus show its own time): the time is counted and saved either way, and this only
     * shows or hides its line on the ending's clear-time screen. An old settings file and --option keep the key. */
    [PC_OPT_PLAY_TIMER] = {.key = "game.play_timer", .page = PC_OPTION_GAME, .label = "Play timer", .help = "Your real time on the ending screen. Works at once.",
        TOGGLE, PLAYER_ON, .built = 1, .unlisted = 1},
    [PC_OPT_SKIP_CUTSCENES] = {.key = "game.skip_cutscenes", .page = PC_OPTION_GAME, .label = "Skip cutscenes",
        .help = "Start skips opening. Otherwise, Start + hold OK 3s. Works at once.",
        TOGGLE, PLAYER_ON, .built = 1},
    [PC_OPT_MASH_TEXT] = {.key = "game.mash_text", .page = PC_OPTION_GAME, .label = "Mash through text", .help = "All four face buttons move texts on. Works at once.",
        TOGGLE, PLAYER_ON, .built = 1},
    /* on for a player who has not chosen, off in a developer run (the user, 2026-12-24) */
    [PC_OPT_LONG_DROPS] = {.key = "game.long_drops", .page = PC_OPTION_GAME, .label = "Drops last longer",
        .help = "Drops can last twice as long after landing. Works at once.",
        TOGGLE, .fallback = PC_OPTION_FOLLOWS, .player = 1, .built = 1},
};

static struct {
    int ready;
    int started; /* pc_option_start has run: changes are told from then on */
    int stored[PC_OPT_COUNT];
    int in_force[PC_OPT_COUNT];
    int told[PC_OPT_COUNT]; /* what the row's `changed` last heard, `off` before it heard anything */
    int runs[PC_OPT_COUNT], running[PC_OPT_COUNT]; /* pc_option_set_running: said at all, and what */
    PcOptionCheck check[PC_OPT_COUNT];
    PcOptionHelp help[PC_OPT_COUNT];
    PcOptionChanged changed[PC_OPT_COUNT];
} table;

/* The defaults, before the first use: a feature may ask in a program that never calls pc_option_start. */
static void ready(void) {
    if (table.ready) return;
    if (!sizes[0][0]) pc_option_output(1, 320, 240);
    for (int i = 0; i < PC_OPT_COUNT; i++) {
        table.stored[i] = table.in_force[i] = rows[i].fallback;
        table.told[i] = rows[i].off;
    }
    table.ready = 1;
}

/* One change can switch other rows too (the renderer and all that needs it), so every row is looked at. */
static void tell_changes(void) {
    if (!table.started) return; /* values stored while the game sets itself up: pc_option_start tells the outcome */
    for (int i = 0; i < PC_OPT_COUNT; i++) {
        int before = table.told[i], now = pc_option((PcOptionId)i);

        if (now == before || table.changed[i] == NULL) continue;
        table.told[i] = now;
        table.changed[i](before, now);
    }
}

static const char *missing(const PcOptionNeed *need) {
    return need->reason != NULL && pc_option(need->row) == rows[need->row].off ? need->reason : NULL;
}

static const char *own_reason(PcOptionId id, int value);

static const char *picture_reason(void) {
    return PC_FSR_JOINED ? NULL : "Needs depth and motion data";
}

/* A launcher's optimistic answer must never enable a value in the game before its probe. */
static const char *preview = NOT_BUILT;

void pc_option_before_device(int kit) {
    preview = kit ? picture_reason() : NOT_BUILT;
}

const char *pc_option_upscaler_preview(int renderer, int frame_rate, int value) {
    if (value < 2) return pc_option_value_reason(PC_OPT_UPSCALER, value);
    const char *why = pc_option_reason(PC_OPT_RENDERER);
    if (why) return why;
    if (renderer != 1) return upscalers[value].needs.reason;
    return preview == NULL && frame_rate == 1 ? AT_30 : preview;
}

void pc_option_await_device(int kit) {
    awaited = kit && PC_FSR_JOINED;
}

int pc_option_upscaler_awaited(void) {
    int value;

    ready();
    value = pc_option_read(PC_OPT_UPSCALER, table.in_force[PC_OPT_UPSCALER]);
    if (!awaited || value < 2 || pc_option_reason(PC_OPT_UPSCALER) != NULL || missing(&upscalers[value].needs) != NULL) return 0;
    return table.in_force[PC_OPT_FRAME_RATE] == 1 && own_reason(PC_OPT_FRAME_RATE, 1) == NULL ? 0 : value;
}

void pc_option_probe(struct VkDev *dev, PcUpscaleProbe probe) {
    awaited = 0;
    for (int i = 0; i < 2; i++) {
        char name[32] = "";
        /* Ask about the card even while the game's picture inputs are missing. */
        const char *error = dev ? probe(dev, i ? UPSCALE_31 : UPSCALE_23, 1, name) : "device lost";
        int ok = !error && name[0];
        snprintf(versions[i], sizeof(versions[i]), "FSR %s", ok ? name : (i ? "3.1" : "2.3"));
        failed[i] = NULL;
        refused[i] = ok ? picture_reason() :
                     error && !strcmp(error, "Not in this build") ? NOT_BUILT : "Not supported by this graphics card";
    }
    tell_changes();
}

void pc_option_upscaler_failed(int version) {
    if (version < 0) failed[0] = failed[1] = NULL;
    else failed[version] = "Stopped on this graphics card";
    tell_changes();
}

static int has_value(const PcOptionRow *row, int value) {
    return row->kind != PC_OPTION_ACTION && value >= row->low && value <= row->high;
}


const char *pc_option_page_name(PcOptionPage page) {
    static const char *const names[PC_OPTION_PAGE_COUNT] = {"Controls", "Graphics", "Game"};
    return names[page];
}

static int player_start;

void pc_option_player_start(int player) {
    player_start = player;
    tell_changes();
}

/* The one place that tells a player's start from a developer run. */
static int default_of(PcOptionId id, int player) {
    if (rows[id].fallback != PC_OPTION_FOLLOWS) return rows[id].fallback;
    if (player) return rows[id].player;
    /* Preserve developer replays, including a switch back to the original renderer. */
    if (id == PC_OPT_FIX_FLICKER) return pc_option(PC_OPT_RENDERER) != rows[PC_OPT_RENDERER].off;
    return rows[id].off;
}

int pc_option_default(PcOptionId id) {
    return default_of(id, player_start);
}

int pc_option_read(PcOptionId id, int value) {
    return value == PC_OPTION_FOLLOWS ? pc_option_default(id) : value;
}

/* A row that waits for one that is not in the build is not there either. The Renderer row is in the table of every build; a program
 * built without the renderer says so through the row's check (src/pc/features/renderer_opt.c), for every value. */
static int in_build(PcOptionId id) {
    const char *why = rows[id].built && table.check[id] != NULL ? table.check[id](rows[id].off) : NULL;

    if (!rows[id].built || (why != NULL && strcmp(why, NOT_BUILT) == 0)) return 0;
    return rows[id].needs.reason == NULL || in_build(rows[id].needs.row);
}

int pc_option_shown(PcOptionId id) {
    if (rows[id].unlisted) return 0;
    return !player_start || (rows[id].built && in_build(id));
}

int pc_option_value_shown(PcOptionId id, int value) {
    const PcOptionNeed *need = rows[id].values != NULL ? &rows[id].values[value].needs : NULL;

    if (!player_start || need == NULL) return 1;
    return !rows[id].values[value].later && (need->reason == NULL || in_build(need->row));
}

_Static_assert(PC_OPT_CROSSHAIR == PC_OPT_COUNT - 1, "pc_option_in_menu moves the last id up");

PcOptionId pc_option_in_menu(int index) {
    if (index < PC_OPT_CROSSHAIR_COLOR) return (PcOptionId)index;
    return index == PC_OPT_CROSSHAIR_COLOR ? PC_OPT_CROSSHAIR : (PcOptionId)(index - 1);
}

const PcOptionRow *pc_option_row(PcOptionId id) {
    return &rows[id];
}

int pc_option_find(const char *key) {
    for (int i = 0; i < PC_OPT_COUNT; i++) {
        if (strcmp(rows[i].key, key) == 0) return i;
    }
    return -1;
}

int pc_option_in_config(PcOptionId id) {
    return rows[id].kind != PC_OPTION_ACTION && rows[id].setting == NULL && rows[id].game_byte == 0;
}

const char *pc_option_reason(PcOptionId id) {
    const char *reason = rows[id].built ? missing(&rows[id].needs) : NOT_BUILT;

    if (id == PC_OPT_UPSCALER_QUALITY && !reason && pc_option(PC_OPT_UPSCALER) < 2)
        return "Needs FSR 2.3 or 3.1";
    if (id >= PC_OPT_CROSSHAIR_COLOR && id <= PC_OPT_CROSSHAIR_OPACITY && !reason && !pc_option(PC_OPT_CROSSHAIR))
        return CROSSHAIR_OFF;
    return reason == NULL && table.check[id] != NULL ? table.check[id](rows[id].off) : reason;
}

/* Why the row itself cannot have the value, whatever the other of the pair below says. */
static const char *own_reason(PcOptionId id, int value) {
    const PcOptionRow *row = &rows[id];
    const char *reason = pc_option_reason(id);

    if (!reason && id == PC_OPT_UPSCALER && value >= 2 && !in_build(PC_OPT_RENDERER)) return NOT_BUILT;
    if (reason == NULL && row->values != NULL) reason = missing(&row->values[value].needs);
    if (reason == NULL && row->values != NULL && row->values[value].later) reason = NOT_BUILT;
    if (reason == NULL && id == PC_OPT_UPSCALER && value >= 2) reason = refused[value - 2] != NULL ? refused[value - 2] : failed[value - 2];
    if (reason == NULL && table.check[id] != NULL) reason = table.check[id](value);
    return reason;
}

/* FSR 2.3 and 3.1 have no motion data for the pictures in between, so they and 60 FPS shut each other out: whichever is in force greys
 * the other, and no stored value is touched. With both stored (a settings file), 60 FPS is in force. */
const char *pc_option_value_reason(PcOptionId id, int value) {
    const char *reason = own_reason(id, value);

    if (reason != NULL) return reason;
    if (id == PC_OPT_UPSCALER && value >= 2 && table.in_force[PC_OPT_FRAME_RATE] == 1 && own_reason(PC_OPT_FRAME_RATE, 1) == NULL)
        return AT_30;
    if (id == PC_OPT_FRAME_RATE && value == 1 && table.in_force[PC_OPT_FRAME_RATE] != 1 && pc_option(PC_OPT_UPSCALER) >= 2)
        return "FSR 2.3 and 3.1 work at 30 FPS";
    return NULL;
}

int pc_option(PcOptionId id) {
    int value;

    ready();
    value = pc_option_read(id, table.in_force[id]);
    return pc_option_value_reason(id, value) == NULL ? value : rows[id].off;
}

int pc_option_stored(PcOptionId id) {
    ready();
    return pc_option_read(id, table.stored[id]);
}

int pc_option_set(PcOptionId id, int value) {
    ready();
    if (!has_value(&rows[id], value)) return -1;
    table.stored[id] = value;
    if (rows[id].applies == PC_OPTION_NOW) pc_option_moment(PC_OPTION_NOW);
    return 0;
}

void pc_option_start(void) {
    ready();
    for (int i = 0; i < PC_OPT_COUNT; i++) table.in_force[i] = table.runs[i] ? table.running[i] : table.stored[i];
    table.started = 1;
    tell_changes();
}

void pc_option_set_running(PcOptionId id, int value) {
    ready();
    table.runs[id] = 1;
    table.running[id] = value;
    if (!table.started) return; /* pc_option_start takes it */
    table.in_force[id] = value;
    tell_changes();
}

void pc_option_moment(PcOptionMoment moment) {
    ready();
    for (int i = 0; i < PC_OPT_COUNT; i++) {
        if (rows[i].applies == moment) table.in_force[i] = table.stored[i];
    }
    tell_changes();
}

/* The main states (src/main/game_states.c): 0 starts a game, 1 enters a stage and 2 an area; 3 is play, whose steps 3 to 6 leave an area.
 * Those steps only stop the music and fade out, so the change is in force before the load's first disc request. */
void pc_option_pass(int game_state, int game_step) {
    if (game_state < 3 || (game_state == 3 && game_step >= 3 && game_step <= 6)) pc_option_moment(PC_OPTION_NEXT_LOAD);
}

void pc_option_set_check(PcOptionId id, PcOptionCheck check) {
    table.check[id] = check;
}

void pc_option_set_help(PcOptionId id, PcOptionHelp help) {
    table.help[id] = help;
}

const char *pc_option_help(PcOptionId id) {
    const PcOptionRow *row = &rows[id];
    int value = pc_option_stored(id);
    const char *help = pc_option_value_reason(id, value);

    if (help == NULL && table.help[id] != NULL) help = table.help[id]();
    if (help == NULL && row->values != NULL) help = row->values[value].help;
    return help != NULL ? help : row->help;
}

void pc_option_on_change(PcOptionId id, PcOptionChanged changed) {
    ready();
    table.changed[id] = changed;
    tell_changes();
}

int pc_option_parse(PcOptionId id, const char *text) {
    const PcOptionRow *row = &rows[id];

    if (row->kind == PC_OPTION_RANGE) {
        char *end;
        long value;

        if (!isdigit((unsigned char)*text)) return -1;
        errno = 0;
        value = strtol(text, &end, 10);
        return errno == 0 && *end == 0 && value >= row->low && value <= row->high ? (int)value : -1;
    }
    for (int i = 0; has_value(row, i); i++) {
        if (strcmp(row->values[i].name, text) == 0) return i;
    }
    return -1;
}

int pc_option_name(PcOptionId id, int value, char *out, size_t size) {
    const PcOptionRow *row = &rows[id];
    int n;

    value = pc_option_read(id, value);
    if (!has_value(row, value)) return -1;
    n = row->kind == PC_OPTION_RANGE ? snprintf(out, size, "%d", value) : snprintf(out, size, "%s", row->values[value].name);
    return n >= 0 && (size_t)n < size ? 0 : -1;
}

static void print_values(const PcOptionRow *row, FILE *out) {
    if (row->kind == PC_OPTION_ACTION) {
        fputs("-", out);
    } else if (row->kind == PC_OPTION_RANGE) {
        fprintf(out, "%d..%d", row->low, row->high);
    } else {
        for (int i = 0; i <= row->high; i++) fprintf(out, "%s%s", i != 0 ? "|" : "", row->values[i].name);
    }
}

int pc_option_command(const char *text, char *err, size_t size) {
    char key[64];
    const char *eq = strchr(text, '=');
    size_t length = eq != NULL ? (size_t)(eq - text) : 0;
    int id = -1, value;

    if (eq == NULL) {
        snprintf(err, size, "--option needs KEY=VALUE: %s", text);
        return -1;
    }
    if (length < sizeof(key)) {
        memcpy(key, text, length);
        key[length] = 0;
        id = pc_option_find(key);
    }
    if (id < 0) {
        snprintf(err, size, "--option: no option of that name (see --list-options): %s", text);
        return -1;
    }
    value = pc_option_parse((PcOptionId)id, eq + 1);
    if (value < 0) {
        snprintf(err, size, "--option: not a value of %s (see --list-options): %s", key, eq + 1);
        return -1;
    }
    pc_option_set((PcOptionId)id, value);
    return id;
}

void pc_option_list(FILE *out) {
    static const char *const moments[] = {"now", "on close", "next load", "restart"};

    for (int i = 0; i < PC_OPT_COUNT; i++) {
        const PcOptionRow *row = &rows[i];
        const char *reason = pc_option_reason((PcOptionId)i);
        char fallback[32] = "-";

        pc_option_name((PcOptionId)i, default_of((PcOptionId)i, 1), fallback, sizeof(fallback));
        fprintf(out, "%s\t", row->key);
        print_values(row, out);
        fprintf(out, "\t%s\t%s\t%s\t%s\t%s\n", fallback, row->unlisted ? "not on screen" : pc_option_page_name(row->page), row->label, moments[row->applies],
                reason != NULL ? reason : "-");
    }
}
