#ifndef PC_OPTION_TABLE_H
#define PC_OPTION_TABLE_H

#include <stddef.h>
#include <stdio.h>
#include "../upscale/upscale.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The option table of 2.0 (docs/pc-port/option-table.md, "Option table"; docs/playing.md, "Options"): every setting a 2.0 feature has is one row
 * here. The ids are in menu order but for the newest (pc_option_in_menu has the pages' order). The menu, the config file's [options] section and --option all read this one table, and a feature asks
 * pc_option(). No SDL, no game memory.
 *
 * To add a feature: set its row's `built`, read pc_option() (or install pc_option_on_change). Nothing else keeps a setting. */

typedef enum {
    PC_OPT_SCHEME,
    PC_OPT_MOUSE_SENSITIVITY,
    PC_OPT_STICK_SENSITIVITY,
    PC_OPT_INVERT_STICK,
    PC_OPT_CROSSHAIR_COLOR,
    PC_OPT_CROSSHAIR_SIZE,
    PC_OPT_CROSSHAIR_OPACITY,
    PC_OPT_BUTTON_PICTURES,
    PC_OPT_BINDINGS,
    PC_OPT_DISPLAY,
    PC_OPT_RENDERER,
    PC_OPT_RESOLUTION,
    PC_OPT_SMOOTH_EDGES,
    PC_OPT_UPSCALER,
    PC_OPT_UPSCALER_QUALITY,
    PC_OPT_FRAME_RATE,
    PC_OPT_FIX_FLICKER,
    PC_OPT_STEADY_MODELS,
    PC_OPT_SCALING,
    PC_OPT_FILTER,
    PC_OPT_RUN_AND_SHOOT,
    PC_OPT_FAST_LOADING,
    PC_OPT_SAVE_ANYWHERE,
    PC_OPT_PLAY_TIMER,
    PC_OPT_SKIP_CUTSCENES,
    PC_OPT_MASH_TEXT,
    PC_OPT_LONG_DROPS,
    PC_OPT_PAUSE_BACKGROUND,
    PC_OPT_CROSSHAIR,
    PC_OPT_COUNT
} PcOptionId;

typedef enum {
    PC_OPTION_CONTROLS,
    PC_OPTION_GRAPHICS,
    PC_OPTION_GAME,
    PC_OPTION_PAGE_COUNT
} PcOptionPage;

typedef enum {
    PC_OPTION_TOGGLE, /* Off / On */
    PC_OPTION_CHOICE, /* one of `values` */
    PC_OPTION_RANGE,  /* low..high in steps of 1 */
    PC_OPTION_ACTION  /* opens a page of its own; holds no value */
} PcOptionKind;

/* When a changed value comes into force. */
typedef enum {
    PC_OPTION_NOW,
    PC_OPTION_ON_CLOSE,  /* when the options page closes */
    PC_OPTION_NEXT_LOAD, /* at the next area load */
    PC_OPTION_RESTART    /* when the game is started again */
} PcOptionMoment;

/* Another row that has to be in use (reading anything but its `off` value) first; without a reason there is no such row. */
typedef struct {
    PcOptionId row;
    const char *reason; /* as shown when it is not */
} PcOptionNeed;

typedef struct {
    const char *name; /* in the config file and on the command line */
    const char *text; /* as shown */
    const char *help; /* NULL: the row's */
    PcOptionNeed needs;
    int later; /* 1: this value's feature is not in this build, though the row's is */
} PcOptionValue;

/* A `fallback`, and so a stored value, that is no value: nobody chose one, and it reads as pc_option_default(). pc_option_set refuses it. */
#define PC_OPTION_FOLLOWS (-1)

typedef struct {
    const char *key; /* page.name */
    PcOptionPage page;
    const char *label;
    const char *help; /* "" for none */
    PcOptionKind kind;
    PcOptionMoment applies;
    const PcOptionValue *values; /* a toggle's or choice's; a value is an index into it */
    int low, high;               /* a toggle or choice: 0 and its last index */
    int fallback;                /* the row's default, or PC_OPTION_FOLLOWS */
    int player;                  /* Player default for a PC_OPTION_FOLLOWS row. Developers use off except for Fix flicker, which tracks the renderer. */
    int off;                     /* 1.0's behaviour, what a greyed row reads as. The same as `fallback` where 1.0 has no such setting */
    int built;                   /* 0: the feature is not in this build (pc_option_shown) */
    int unlisted;                /* 1: on no page of the Options screen (pc_option_shown), for anybody. The key is as valid as any in the
                                  * settings file and with --option, and --list-options names it with "not on screen" as its page */
    PcOptionNeed needs;
    /* Where the value lives when it is not the row's own key in [options]; at most one of the two is set. */
    unsigned game_byte;  /* the offset in Game_work of the game's own saved setting (the pad layout, ...), or 0. No row uses it yet: the
                          * options page, which shows the game's settings beside these, adds the rows and the access */
    const char *setting; /* an existing config key, or NULL */
} PcOptionRow;

const char *pc_option_page_name(PcOptionPage page);
const PcOptionRow *pc_option_row(PcOptionId id);
/* The rows in the order the pages show them, index 0 to PC_OPT_COUNT - 1: the ids' order, but Crosshair, the newest id, stands directly above
 * Crosshair color. (A new id goes to the end, so that the numbers of the others stay: tests and kept runs name rows by them.) */
PcOptionId pc_option_in_menu(int index);
/* The default for the current kind of start, used until a value is chosen. */
int pc_option_default(PcOptionId id);
/* 1: a player started the program (--play, the launcher, no arguments); 0, as at first: a developer run, with the original defaults unless using High resolution. */
void pc_option_player_start(int player);
/* A value as the settings file or the table keeps it: PC_OPTION_FOLLOWS, which nobody chose, is the row's default of the moment. */
int pc_option_read(PcOptionId id, int value);
/* The row with this key, or -1. */
int pc_option_find(const char *key);
/* 1 when [options] holds the row's value. */
int pc_option_in_config(PcOptionId id);

/* The value in force: what a feature acts on. A greyed row, or one set to a greyed value, reads as `off`. */
int pc_option(PcOptionId id);
/* The value the player chose, in force or not: what the menu shows and the config file keeps. */
int pc_option_stored(PcOptionId id);
/* Stores a value; it comes into force at the row's moment. -1 (and no change) when the row has no such value. */
int pc_option_set(PcOptionId id, int value);
/* Puts every stored value into force: once, at start-up, before the game runs. */
void pc_option_start(void);
/* What really runs, for a row that applies at a restart: a command-line switch or a failure can make it another value than the stored
 * one. From then on this is what the row reads as, and what the rows that need it go by; the stored value stays the player's. */
void pc_option_set_running(PcOptionId id, int value);
/* The moment has come: puts the values waiting for it into force. */
void pc_option_moment(PcOptionMoment moment);
/* Once per pass of the frame loop, with the first two bytes of the game's state record: tells when an area load is due. */
void pc_option_pass(int game_state, int game_step);

/* Why the row (or this value of it) is greyed, as shown to the player; NULL when it can be used. */
const char *pc_option_reason(PcOptionId id);
const char *pc_option_value_reason(PcOptionId id, int value);
/* 0: the row is `unlisted`, or the feature is not in this build and a player started the program, so the pages leave the row (or this value
 * of it) out. A developer run shows a row that is not built greyed. What a player can change, such as the control scheme, never hides a row. */
int pc_option_shown(PcOptionId id);
int pc_option_value_shown(PcOptionId id, int value);

/* The renderer reports a new device, or NULL on loss. Probe synchronously,
 * retaining only the names and the two independent answers. */
typedef const char *(*PcUpscaleProbe)(struct VkDev *, UpscaleVersion, int, char *);
void pc_option_probe(struct VkDev *dev, PcUpscaleProbe probe);
void pc_option_before_device(int kit);
/* In a window the device is asked with the first game picture. From this call to the next probe pc_option_upscaler_awaited says
 * which of FSR 2.3 and 3.1 (the row's value, 2 or 3) will be in force if the device agrees, 0 for none: the renderer draws at its size
 * from the start, and nothing jumps when the answer comes. `kit`: the build has them. */
void pc_option_await_device(int kit);
int pc_option_upscaler_awaited(void);
/* `frame_rate`: the value of that row in the settings the launcher holds. */
const char *pc_option_upscaler_preview(int renderer, int frame_rate, int value);
/* FSR 2.3 or 3.1 (0 or 1) stopped while it ran: greyed until the next probe or -1, the stored value kept. */
void pc_option_upscaler_failed(int version);
/* What "Upscaler quality" draws at for a Resolution of `scale`: whole scales only, the next one up from the library's ratio, at least 2. */
int pc_option_drawn_scale(int quality, int scale);
/* For the quality texts: the Resolution's scale and the size of the picture in the window. */
void pc_option_output(int scale, unsigned width, unsigned height);
/* A feature's own test of what this system can run, asked for each value (NULL answer: it can). */
typedef const char *(*PcOptionCheck)(int value);
void pc_option_set_check(PcOptionId id, PcOptionCheck check);
/* The row's line of help as things stand: why its stored value is greyed, else the feature's own text (NULL answer: it has none now), else
 * the value's, else the row's. "" for none. */
const char *pc_option_help(PcOptionId id);
typedef const char *(*PcOptionHelp)(void);
void pc_option_set_help(PcOptionId id, PcOptionHelp help);
/* Called whenever what pc_option() reads changes, from pc_option_start() on, which calls it once if the row then reads anything but `off`.
 * It does not matter whether the value was stored before or after the handler was installed. Installed after the start, the handler is
 * called at once if the row reads anything else than the last handler heard (`off`, if there was none). One handler per row. */
typedef void (*PcOptionChanged)(int before, int now);
void pc_option_on_change(PcOptionId id, PcOptionChanged changed);

/* A value by its config name; -1 when the row has no such value. */
int pc_option_parse(PcOptionId id, const char *text);
/* The config name of a value (of PC_OPTION_FOLLOWS: the default's); -1 when the row has no such value or it does not fit. */
int pc_option_name(PcOptionId id, int value, char *out, size_t size);
/* --option KEY=VALUE: stores the value and returns the row, or -1 with a message. */
int pc_option_command(const char *text, char *err, size_t size);
/* --list-options: one line per row, tab-separated: key, values, a player's default, page ("not on screen": an `unlisted` row), label, when it
 * applies, why it is greyed ("-": it is not). */
void pc_option_list(FILE *out);

#ifdef __cplusplus
}
#endif

#endif
