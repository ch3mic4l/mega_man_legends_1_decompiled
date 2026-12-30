/* Linked into the real game by tests/test_options_live.py: a player at the keyboard of `pc_game --play` with a window (SDL's dummy one). It waits for
 * what the game shows, not for pass numbers, so the same script works whatever the options do to the game's timing.
 *
 * LIVE is the script, words with blanks between them; a key is SDL's name for it, with _ for a blank, or Mouse for its left button, and A+B are two
 * keys at once. LIVE_DROP names a key (or all: every key) that is lost on the way while a menu or a text box has the input; LIVE_TWIN prints the game's memory and
 * picture, the pictures of the buttons, the memory without the first pad's record and the names of keys in messages, and the memory without those names
 * (the game's own sprites instead) on every pass as checksums:
 *     KEY         down for 4 passes, then 12 without a key          KEY:N       down for N passes, then 2 without
 *     .N          N passes without a key                            ?STATE      until the game is there
 *     STATE~KEY   KEY every 16 passes until the game is there; KEY,KEY takes turns; a KEY *key:NAME, *mb:N or *pb:N is that device's
 *                 own event (a key with a gamepad plugged in too, a mouse button, a gamepad's button)
 *                                                                   @N~KEY:P    KEY in 4 passes of 8, for P passes
 *     =NAME       prints a `mark` line                              !NAME       LIVE_SHOTS/NAME.png: the next picture in the window
 *     +KEY        down until the word -                             -           lets go of every key
 *     %STATE~KEY  taps KEY, 4 passes of 8, until the game is there; the tap that brought it there is let go in its own time
 *     *blur *focus  the window loses the focus, or has it again. With Pause in background on (a player's default) the game stands still between the
 *                 two and no word is read: a script that counts passes there names the option off, or says *away
 *     *away:MS:X,Y  the window loses the focus and has it again after MS milliseconds of real time (100 to 10000), whatever the game does meanwhile;
 *                 the mouse is moved by X,Y half-way and once more just before the end (*away:MS: it is not). Then an `away` line: `ms` asked, `took`
 *                 the real time and `passes` the game's passes from the loss to the first pass after the return (1: it stood still), `waits` how often
 *                 the program waited for an event, `rel` and `cursor` the window's relative mode and SDL's pointer while it waited (-1: it never did)
 *     *returns    from here on a window the game waits for has the focus again after RETURNS_MS of real time: for a random player, who may turn
 *                 Pause in background on in Options before a *blur
 *     *support    asks for the support car's menu as the stage objects do (as --support-at)
 *     *unplug     the gamepad is gone; the keys are pressed on the keyboard again
 *     *pad        plugs a gamepad in, *pad:VVVV:PPPP one of that vendor and product; from here on the keys' buttons are pressed on it
 *     *modern      switch to scheme 2.0 when a scheme 1.0 recording hands over to the player
 *     *down *up   the left mouse button, whatever the keys do meanwhile
 *     *look:X,Y   moves the mouse                               *stick:X,Y  puts the gamepad's right stick there; *left:X,Y the left one
 *     *key:KEY:D  the key down (D 1) or up (0), with a gamepad plugged in too; D 2: the event a keyboard repeats while the key stays down
 *     *mb:N:D     the mouse's button N (SDL's numbers: 1 left, 2 middle, 3 right)     *wheel:N    turns the wheel N notches up
 *     *pb:N:D     the gamepad's button N (SDL_GamepadButton)    *unplug     takes the gamepad away
 *     *focus:D    the window gets (1) or loses (0) the focus    *quit       the window is closed
 *     *question   the next "Quit the game?" question is answered with Escape at its tenth picture, and a mark `question` says so. The question holds
 *                 the game, so no word is read while it is up: one that comes without this word ends the run (exit 7, `stuck question`)
 *     *questions  every question from here on is answered so (a random player may open Quit game at any time)
 *     *gameover   in play: GAME OVER begins, as when Mega Man's last record is done (the game's main state 9, step 0)
 *     *hold:N     on PRESS START (state 2, sub 3): sets the hold countdown (Title_task_rec.b.f04, default 900) to N (1..900)
 *     *ini:NAME   prints the settings file LIVE_INI as an `ini NAME` line, `|` for a line's end
 *     *names      with a page of the Options layer up: a `name` line for every input of the three columns that has a name it can be saved by
 *                 (fields parted by \037: column, input, the settings file's name, the refusal or nothing, then the text the Key bindings
 *                 page has for it, its brief name and its tight one, each after its width in the game's pixels in the font on show; a
 *                 controller's input has the first only), then a `names` line with their count
 *     *measure    a `measure` line (width, text) for each text of LIVE_MEASURE, which parts them by `|`, in the font on show
 *     *rand:S:N   while the Key bindings page is up, N passes at most: each pass one key or mouse button of RANDOM goes down or up, by seed S;
 *                 then everything is let go and a `rand` line says how many passes it was
 * A mark's `seen` is the buttons the game's own pad record has now; `leak` those it had in any pass with the Key bindings page up (`subn` passes);
 * `late` those it had after the page closed from a button held without a break since then.
 * A mark's `sets` is how many lists of things to draw over the picture the window was handed since the run's start, `clocks` in how many of them the
 * play time's line stood, `sights` in how many an aiming mark, `full` how many were too long to judge; `sight` the marks of the last one, and
 * `crosshair` the Crosshair row as in force/as stored.
 * A mark's `drawn` is everything the Options layer draws, `x;y;width;text|` in the game's pixels, a picture as `#`; `high` has the height
 * of each of them in the same order (a line's letters are 12 high). `keys` is last: while the text boxes and START show key names, the three
 * forms of each of the eight buttons' (parted by \037, a button's ended by \002), in the font's order: Circle, Triangle, Cross, Square, L1, L2, R1, R2.
 *     *size:W,H   gives the window that size                    *room:N     the graphics device has memory for scale N at most from now on
 *     *lose       the graphics device fails                    *lost       the window's part of it fails, and cannot be started again
 *     *blur *focus  the window loses the keyboard, and has it again
 * With LIVE_CRASH set the graphics driver takes the program down when it is started; with LIVE_NO_WINDOW the window cannot be shown through it.
 * Each press that changes a row of the Graphics page prints a `took` line; with LIVE_QUIET set the menu plays no sound for it.
 * A `mouse` line says who has the mouse, on the first pass and on every pass on which one of its fields but `scene` changes (so each step of the
 * title's task has its line, Continue's card screen too, where nothing else changes; tests/test_title_mouse.py judges them): `captured` the input layer's word, `rel` the window's relative mode as SDL has it (-1: no window), `cursor` SDL's pointer shown, `scheme`,
 * `focus` by the focus events the program was given (-1: none yet), `owner`, and by this file's own reading of the game's memory, not the program's:
 * `title` (from the title task's first pass until a stage is loaded; as the pass began), `had` (since then the player had Mega Man in hand in some
 * pass, this one too), `run` (for how many passes in a row he had as this one began, up to 3) and `play` (he has him in this pass). The state `hand`
 * is the sixth pass in a row in which he has him: the opening's last three passes have him so before the first room is loaded, and the game does not
 * read the pad for him there. *free:X,Y moves the mouse only while the window has it free. *same:X,Y moves it only where the program before
 * m7-titlemouse20a and the one after it agree on who has it, told from the game and not from either: with a menu's screen up, and once he was in
 * hand for six passes in a row since the title (not in the title's intro, nor from the menu's last passes to that sixth pass). LIVE_STEER plants a fault there: `always` is the program
 * before m7-titlemouse20a (the screen alone decides), `never` one that never takes the mouse, `late` one that takes it four passes after its time,
 * `keep` one that turns him by what the mouse was moved while it was free.
 * A game that waits for the focus for STILL_MS of real time, longer than any *away, ends the run too: exit code 7, `stuck focus`, the reason on stderr.
 * A state that does not come in LIMIT passes ends the run with exit code 7. The states are in there(). */
#include "../features/options/bindings_page.h"
#include "../features/options/option_table.h"
#include "../features/options/options_menu.h"
#include "../features/renderer_opt.h"
#include "../features/steady_models.h"
#include "../features/skip/skip.h"
#include "../gpu/vk/vk_backend.h"
#include "../gpu/vk/present.h"
#include "../features/aim/aim.h"
#include "../features/input/input.h"
#include "../features/input/input_sdl.h"
#include "../features/input/bind.h"
#include "../features/key_names.h"
#include "../features/options/bindings.h"
#include "clock.h"
#include "gpu_select.h"
#include "gpu_soft.h"
#include "hooks.h"
#include "mojislot.h"
#include "ps1ptr.h"
#include "pad.h"
#include "padstate.h"
#include "plwork.h"
#include "png.h"
#include "psyq/libgpu.h"
#include "taskrec.h"
#include "video.h"
#include <SDL3/SDL.h>

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIMIT 9000
#define AWAY_MS 10000
#define STILL_MS 15000
#define RETURNS_MS 300

extern u8 ps1ram[], Game_work[], D_800C4C48[], Pad_state_port1[];
extern s8 Game_stage;
extern MojiSlot Moji_work[];
extern u32 Pad_layout_message[], Start_menu_step[];
extern s32 Card_screen_state[];
extern s32 D_80098AB4[]; /* the title task's record at +0xC: the menu's cursor */

#define LEFT_BUTTON SDL_SCANCODE_COUNT    /* the key name Mouse: its left button */

static char *words[8000];
static int count, at, left, pause_left, began = -1, at_title = 1, text_moves;
static SDL_Scancode down[4];
static SDL_Joystick *pad;
static char shot[64], overlay[2048], drawn[8192], high[1024], key_forms[1024];
static unsigned overlay_sets, overlay_clocks, overlay_sights, overlay_full; /* since the run's start (__wrap_pc_video_set_overlay) */
static int sight_now;
static const PcOverlayFont *font_shown; /* of the Options layer's text in the list shown last */
static int answer_question, question_pictures;
static PcInputScreen owner;
static u16 leak, late, dead;
static int sub_passes, was_sub;
static u32 room = 8;
static int in_hand;      /* passes in a row with Mega Man in hand, this one too (mouse_trace), up to 8 */
static int mouse_focus = -1;
static int returns;      /* *returns was said */
static struct {
    int ms, x, y, waits, rel, cursor;
    Uint64 since;
    u32 pass;
    SDL_AtomicInt back;
} away;
static int in_play;      /* since the title he was in hand for six passes in a row (mouse_trace) */

/* The buttons the game has: what its pad routine made of the last read. */
static u16 pad_seen(void) {
    const PadState *p = (const PadState *)Pad_state_port1;

    return p->id != 0xFF ? p->now : 0;
}

static int window_up(void) {
    int i;

    for (i = 0; i < 5; i++) {
        if (Moji_work[i].flags >> 31) return 1;
    }
    return 0;
}

static int options_up(void) {
    return (Moji_work[0].flags >> 31) != 0 && Moji_work[0].w48 == (s32)Pad_layout_message[0];
}

/* Observe every delivered packet, including the walk between the title
 * task exit and the next pad update. A turned page can hide all three. */
static void watch_window(const u32 *packet, u32 n, void *user) {
    (void)user;
    if (n != 5 || packet[0] >> 24 != 0x2A) return;
    if (!options_up()) {
        printf("outside %u %d %d %06x\n", pc_hooks_frames_completed() + 1, (s16)packet[1], (s16)(packet[1] >> 16), packet[0] & 0xffffff);
        return;
    }
    for (int i = 0; i < 5; i++) {
        if (!(Moji_work[i].flags >> 31) || packet != PS1_P(const u32, Moji_work[i].prim[1]) + 1) continue;
        if ((packet[0] & 0xffffff) != 0xffffff) {
            fprintf(stderr, "light Options window pass=%u page=%d slot=%d rgb=%06x\n",
                    pc_hooks_frames_completed() + 1, pc_options_menu_page(), i, packet[0] & 0xffffff);
            exit(12);
        }
        printf("window %u %d %06x\n", pc_hooks_frames_completed() + 1, i, packet[0] & 0xffffff);
    }
}

/* The command each text window stands at (0: no window), the first five windows' in one number, the first at the top. */
static unsigned long long text_ops(void) {
    unsigned long long ops = 0;

    for (int i = 0; i < 5; i++) ops = ops << 8 | (Moji_work[i].flags >> 31 && Moji_work[i].w6C != 0 ? *PS1_P(u8, Moji_work[i].w6C) : 0);
    return ops;
}

/* The windows whose list the game itself lets Triangle leave (flag 0x8000), the first window the lowest bit. */
static unsigned text_leaves(void) {
    unsigned bits = 0;

    for (int i = 0; i < 5; i++) bits |= (Moji_work[i].flags >> 31 && Moji_work[i].flags & 0x8000) << i;
    return bits;
}

static int there(const char *state) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    int free = Game_work[0] == 3 && !at_title && D_800C4C48[0] == 0 && (pl->f00 & pl->f06 & 1);

    if (strcmp(state, "hold") == 0) return Title_task_rec.b.state == 2 && Title_task_rec.b.sub == 3;
    if (strcmp(state, "title") == 0) return at_title && Title_task_rec.b.state == 4 && !options_up();
    if (strcmp(state, "start") == 0) return Title_task_rec.b.state == 2;    /* PRESS START */
    if (strcmp(state, "options") == 0) return options_up();
    if (strcmp(state, "closed") == 0) return !options_up();
    if (strcmp(state, "game") == 0) return !at_title;
    if (strcmp(state, "scene") == 0) return !at_title && Game_work[0] == 3 && D_800C4C48[0] != 0;
    if (strcmp(state, "text") == 0) return !at_title && Game_work[0] == 3 && window_up();
    if (strcmp(state, "free") == 0) return free;
    if (strcmp(state, "play") == 0) return free && !window_up();
    if (strcmp(state, "hand") == 0) return in_hand >= 6;
    if (strcmp(state, "menu") == 0) return Game_work[0] == 4 && window_up() && !options_up();
    if (strcmp(state, "reset") == 0) return at_title;
    if (strcmp(state, "demo") == 0) return Title_task_rec.b.state == 2 && Title_task_rec.b.stage_toggle == 0;      /* the title's other stage, its demo */
    if (strcmp(state, "front") == 0) return Title_task_rec.b.state == 2 && Title_task_rec.b.stage_toggle != 0;     /* the title's own stage */
    if (strncmp(state, "stage", 5) == 0) return free && Game_stage == atoi(state + 5);
    if (strncmp(state, "main", 4) == 0) return !at_title && Game_work[0] == atoi(state + 4);
    fprintf(stderr, "live: no state %s\n", state);
    exit(8);
}

/* The pad's button for a key of the default bindings; the two triggers are axes. */
static void pad_key(SDL_Scancode code, bool pressed) {
    static const struct {
        SDL_Scancode key;
        int button;
    } buttons[] = {{SDL_SCANCODE_RETURN, SDL_GAMEPAD_BUTTON_START}, {SDL_SCANCODE_RSHIFT, SDL_GAMEPAD_BUTTON_BACK},
                   {SDL_SCANCODE_Z, SDL_GAMEPAD_BUTTON_SOUTH},      {SDL_SCANCODE_X, SDL_GAMEPAD_BUTTON_EAST},
                   {SDL_SCANCODE_S, SDL_GAMEPAD_BUTTON_NORTH},      {SDL_SCANCODE_A, SDL_GAMEPAD_BUTTON_WEST},
                   {SDL_SCANCODE_Q, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER}, {SDL_SCANCODE_W, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
                   {SDL_SCANCODE_UP, SDL_GAMEPAD_BUTTON_DPAD_UP},   {SDL_SCANCODE_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN},
                   {SDL_SCANCODE_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT}, {SDL_SCANCODE_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT}};
    size_t i;

    if (code == SDL_SCANCODE_1 || code == SDL_SCANCODE_2) {
        SDL_SetJoystickVirtualAxis(pad, code == SDL_SCANCODE_1 ? SDL_GAMEPAD_AXIS_LEFT_TRIGGER : SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, pressed ? 32767 : -32768);
        return;
    }
    for (i = 0; i < SDL_arraysize(buttons); i++) {
        if (buttons[i].key == code) {
            SDL_SetJoystickVirtualButton(pad, buttons[i].button, pressed);
            return;
        }
    }
    fprintf(stderr, "live: no button for %s\n", SDL_GetScancodeName(code));
    exit(8);
}

static void plug(const char *ids) {
    SDL_VirtualJoystickDesc desc;

    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    desc.name = "test pad";
    if (sscanf(ids, ":%hx:%hx", &desc.vendor_id, &desc.product_id) == 1) exit(8);
    pad = SDL_OpenJoystick(SDL_AttachVirtualJoystick(&desc));
    if (pad == NULL) {
        fprintf(stderr, "live: no gamepad: %s\n", SDL_GetError());
        exit(9);
    }
    pad_key(SDL_SCANCODE_1, false);
    pad_key(SDL_SCANCODE_2, false);
}

static void mouse(const char *word);

static SDL_Scancode named(const char *name) {
    return strcmp(name, "Mouse") == 0 ? LEFT_BUTTON : SDL_GetScancodeFromName(name);
}

static void key(SDL_Scancode code, bool pressed) {
    const char *lost = getenv("LIVE_DROP");
    SDL_Event e;

    if (pressed && owner != PC_INPUT_PLAY && lost != NULL && (strcmp(lost, "all") == 0 || code == named(lost))) {
        if (code == LEFT_BUTTON && strcmp(lost, "all") != 0) mouse("*look:1,0");    /* the button pictures still change to the mouse's names */
        return;
    }
    if (code == LEFT_BUTTON) {
        mouse(pressed ? "*down" : "*up");
        return;
    }
    if (pad != NULL) {
        pad_key(code, pressed);
        return;
    }
    memset(&e, 0, sizeof(e));
    e.type = pressed ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    e.key.scancode = code;
    e.key.down = pressed;
    if (!SDL_PushEvent(&e)) exit(9);
}

static void release(void) {
    int i;

    for (i = 0; i < 4 && down[i] != SDL_SCANCODE_UNKNOWN; i++) key(down[i], false);
    memset(down, 0, sizeof(down));
}

static void press(const char *keys) {
    char text[64], *name;
    int n = 0;

    snprintf(text, sizeof(text), "%s", keys);
    for (name = strtok(text, "+"); name != NULL && n < 4; name = strtok(NULL, "+")) {
        for (char *c = name; *c != '\0'; c++) if (*c == '_') *c = ' ';
        down[n] = named(name);
        if (down[n] == SDL_SCANCODE_UNKNOWN) {
            fprintf(stderr, "live: no key %s\n", name);
            exit(8);
        }
        key(down[n++], true);
    }
}

/* Sums the font page's cells of the four face buttons and the four shoulder buttons, or everything else on that texture page. */
static u32 font(int buttons) {
    u32 h = 2166136261u;
    int x, y;

    for (y = 256; y < 512; y++) {
        for (x = 960; x < 1024; x++) {
            if ((y >= 304 && y < 316 && x < 984) == buttons) h = (h ^ gpu_soft_vram()[y * 1024 + x]) * 16777619u;
        }
    }
    return h;
}

static void say(const char *kind, const char *name) {
    static const PcOptionId ids[] = {PC_OPT_BUTTON_PICTURES, PC_OPT_RUN_AND_SHOOT, PC_OPT_FAST_LOADING, PC_OPT_SAVE_ANYWHERE,
                                     PC_OPT_PLAY_TIMER,      PC_OPT_SKIP_CUTSCENES, PC_OPT_MASH_TEXT,
                                     PC_OPT_SCHEME,          PC_OPT_MOUSE_SENSITIVITY, PC_OPT_STICK_SENSITIVITY, PC_OPT_INVERT_STICK,
                                     PC_OPT_LONG_DROPS, PC_OPT_PAUSE_BACKGROUND}; /* new rows at the end: the scripts read the others by their place */
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    char options[SDL_arraysize(ids) + 1], stored[8 * PC_OPT_COUNT + 1] = "";
    int bind[3];
    size_t i;
    SDL_Window **windows = SDL_GetWindows(NULL);
    int w = 0, h = 0, mice = 0;

    if (windows != NULL && windows[0] != NULL) SDL_GetWindowSizeInPixels(windows[0], &w, &h);
    SDL_free(windows);
    SDL_free(SDL_GetMice(&mice));

    pc_bindings_page_cursor(&bind[0], &bind[1], &bind[2]);
    for (i = 0; i < SDL_arraysize(ids); i++) options[i] = (char)('0' + pc_option(ids[i]));
    options[i] = '\0';
    for (i = 0; i < PC_OPT_COUNT; i++) snprintf(stored + strlen(stored), 8, "%d,", pc_option_stored((PcOptionId)i));

    key_forms[0] = 0;
    if (pc_key_names() != NULL) { /* the names the text boxes and START show for the eight buttons, in the font's order (glyphs.h) */
        size_t used = 0;

        for (int i = 0; i < 8 && used < sizeof(key_forms) - 1; i++) {
            const Glyph *g = &pc_key_names()[i];

            used += (size_t)snprintf(key_forms + used, sizeof(key_forms) - used, "%s\037%s\037%s\002", g->name, g->compact, g->tight);
        }
    }
    printf("%s %s pass=%u vblank=%u main=%d stage=%d scene=%d/%02x title=%d title_sub=%d cursor=%d step=%08x text=%d moves=%d x=%d z=%d options=%s stored=%s "
           "yaw=%d pitch=%d act=%d fire=%02x pad=%04x seen=%04x leak=%04x late=%04x subn=%d owner=%d cells=%08x font=%08x y=%d page=%d row=%d sub=%d bind=%d,%d,%d renderer=%d/%d resolution=%d/%d scale=%d smooth=%d/%u steady=%d/%d/%d flicker=%d fsr=%d window=%dx%d captured=%d mice=%d ops=%010llx leaves=%02x card=%08x crosshair=%d/%d sets=%u clocks=%u sights=%u sight=%d full=%u overlay=[%s] drawn=[%s] high=[%s] keys=[%s]\n", kind, name,
           pc_hooks_frames_completed() + 1, pc_clock_vblanks(), Game_work[0], Game_stage, D_800C4C48[0], D_800C4C48[1], Title_task_rec.b.state, Title_task_rec.b.sub, (s8)D_80098AB4[0],
           Start_menu_step[0], window_up(), text_moves, pl->pos.x, pl->pos.z, options, stored, pl->rot.y, pc_aim_pitch(), pl->f09, pl->f174, pc_pad_mask(), pad_seen(), leak, late, sub_passes, owner, font(1), font(0),
           pl->pos.y, pc_options_menu_page(), pc_options_menu_row(), pc_options_menu_sub(), bind[0], bind[1], bind[2],
           pc_option(PC_OPT_RENDERER), pc_option_stored(PC_OPT_RENDERER), pc_option(PC_OPT_RESOLUTION), pc_option_stored(PC_OPT_RESOLUTION),
           pc_render_scale_now(), pc_option(PC_OPT_SMOOTH_EDGES), (unsigned)gpu_select_shrink(),
           pc_option(PC_OPT_STEADY_MODELS), pc_option_stored(PC_OPT_STEADY_MODELS), pc_steady_models_active(), pc_option(PC_OPT_FIX_FLICKER), pc_option(PC_OPT_UPSCALER), w, h, pc_input_mouse_captured(), mice, text_ops(), text_leaves(), (unsigned)Card_screen_state[0],
           pc_option(PC_OPT_CROSSHAIR), pc_option_stored(PC_OPT_CROSSHAIR), overlay_sets, overlay_clocks, overlay_sights, sight_now, overlay_full, overlay, drawn, high, key_forms);
    fflush(stdout);
}

static void mouse(const char *word) {
    SDL_Event e;

    memset(&e, 0, sizeof(e));
    if (sscanf(word, "*look:%f,%f", &e.motion.xrel, &e.motion.yrel) == 2) {
        e.type = SDL_EVENT_MOUSE_MOTION;
    } else {
        e.type = word[1] == 'd' ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.button = SDL_BUTTON_LEFT;
        e.button.down = word[1] == 'd';
    }
    if (!SDL_PushEvent(&e)) exit(9);
}

/* The words that are one event of a device. */
static void device(const char *word) {
    SDL_Event e;
    char name[32];
    int n, d;

    memset(&e, 0, sizeof(e));
    if (sscanf(word, "*key:%31[^:]:%d", name, &d) == 2) {
        for (char *c = name; *c != '\0'; c++) if (*c == '_') *c = ' ';
        e.type = d ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        e.key.scancode = SDL_GetScancodeFromName(name);
        e.key.down = d != 0;
        e.key.repeat = d == 2;
        if (e.key.scancode == SDL_SCANCODE_UNKNOWN) exit(8);
    } else if (sscanf(word, "*mb:%d:%d", &n, &d) == 2) {
        e.type = d ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.button = (Uint8)n;
        e.button.down = d != 0;
    } else if (sscanf(word, "*wheel:%d", &n) == 1) {
        e.type = SDL_EVENT_MOUSE_WHEEL;
        e.wheel.y = (float)n;
        e.wheel.integer_y = n;
    } else if (sscanf(word, "*pb:%d:%d", &n, &d) == 2) {
        if (pad == NULL || !SDL_SetJoystickVirtualButton(pad, n, d != 0)) exit(8);
        return;
    } else if (sscanf(word, "*focus:%d", &d) == 1) {
        e.type = d ? SDL_EVENT_WINDOW_FOCUS_GAINED : SDL_EVENT_WINDOW_FOCUS_LOST;
    } else if (strcmp(word, "*quit") == 0) {
        e.type = SDL_EVENT_QUIT;
    } else if (strcmp(word, "*unplug") == 0) {
        SDL_JoystickID id = pad != NULL ? SDL_GetJoystickID(pad) : 0;

        if (pad == NULL) exit(8);
        SDL_CloseJoystick(pad);
        pad = NULL;
        if (!SDL_DetachVirtualJoystick(id)) exit(9);
        return;
    } else {
        fprintf(stderr, "live: bad word %s\n", word);
        exit(8);
    }
    if (!SDL_PushEvent(&e)) exit(9);
}

static void ini(const char *name) {
    const char *path = getenv("LIVE_INI");
    FILE *f = path != NULL ? fopen(path, "r") : NULL;
    int c;

    printf("ini %s ", name);
    if (f == NULL) {
        printf("(no file)\n");
    } else {
        while ((c = fgetc(f)) != EOF) putchar(c == '\n' ? '|' : c);
        fclose(f);
        printf("\n");
    }
    fflush(stdout);
}

/* A text's width on the Key bindings page, in the game's pixels: its letters in the font on show, a face button's shape a letter cell. */
static float shown_width(const char *text) {
    static const char *const shapes[4] = {"\xe2\x96\xb3", "\xe2\x97\x8b", "\xc3\x97", "\xe2\x96\xa1"};
    char letters[PC_OVERLAY_MAX_TEXT];
    size_t n = 0;
    float cells = 0.0f;

    if (font_shown == NULL) {
        printf("names: no text of the Options layer has been shown\n");
        exit(8);
    }
    while (*text != 0 && n < sizeof(letters) - 1) {
        int i;

        for (i = 0; i < 4 && strncmp(text, shapes[i], strlen(shapes[i])) != 0; i++) {}
        if (i < 4) {
            cells += PC_OVERLAY_CELL;
            text += strlen(shapes[i]);
        } else {
            letters[n++] = *text++;
        }
    }
    if (*text != 0) {
        printf("names: a text is longer than the overlay takes\n");
        exit(8);
    }
    letters[n] = 0;
    return cells + pc_overlay_text_width(font_shown, PC_OVERLAY_GAME_TEXT, letters) * PC_OVERLAY_GAME_LINES;
}

static void names(void) {
    /* the last input a column can have: SDL's scancodes; the mouse's 32 buttons, then the wheel up and down; the gate's 64 gamepad inputs */
    static const int last[PC_BIND_COLUMNS] = {SDL_SCANCODE_COUNT - 1, 34, 64};
    int count = 0;

    for (int column = 0; column < PC_BIND_COLUMNS; column++) {
        for (int input = 1; input <= last[column]; input++) {
            const char *saved = pc_bind_name((PcBindColumn)column, input), *refused = pc_bind_refused((PcBindColumn)column, input);
            char text[PC_OVERLAY_MAX_TEXT];

            if (saved[0] == 0) continue;
            PcBindNames forms;

            pc_bindings_input_text((PcBindColumn)column, input, text, sizeof(text));
            pc_bind_names((PcBindColumn)column, input, &forms);
            printf("name\037%d\037%d\037%s\037%s\037%.0f\037%s\037%.0f\037%s\037%.0f\037%s\n", column, input, saved, refused != NULL ? refused : "",
                   shown_width(text), text, shown_width(forms.brief), forms.brief, shown_width(forms.tight), forms.tight);
            count++;
        }
    }
    printf("names %d\n", count);
}

static void measure(void) {
    const char *list = getenv("LIVE_MEASURE");
    char text[PC_OVERLAY_MAX_TEXT];

    if (list == NULL) {
        printf("measure: LIVE_MEASURE is not set\n");
        exit(8);
    }
    while (*list != 0) {
        size_t n = strcspn(list, "|");

        if (n >= sizeof(text)) exit(8);
        memcpy(text, list, n);
        text[n] = 0;
        printf("measure\037%.0f\037%s\n", shown_width(text), text);
        list += n + (list[n] != 0);
    }
}

/* One random event of the keyboard or the mouse a pass. Triangle's key and Escape are not among them: they end the page or the program. */
static int random_input(const char *word, int passes) {
    static const char *const RANDOM[] = {"Up", "Down", "Left", "Right", "Z", "X", "A", "Q", "W", "1", "2", "Return", "Right Shift", "K", "I", "J", "Space"};
    enum { KEYS = SDL_arraysize(RANDOM), INPUTS = KEYS + 3 };
    static bool held[INPUTS];
    static unsigned state;
    unsigned seed;
    SDL_Event e;
    int limit, i, end;

    if (sscanf(word, "*rand:%u:%d", &seed, &limit) != 2) exit(8);
    if (passes == 1) state = seed;
    end = passes > limit || !pc_options_menu_sub();
    for (i = 0; i < INPUTS; i++) {
        if (end ? !held[i] : i != 0) continue;
        if (!end) {
            state = state * 1103515245u + 12345u;
            i = (int)((state >> 16) % INPUTS);
        }
        held[i] = !held[i];
        memset(&e, 0, sizeof(e));
        if (i < KEYS) {
            e.type = held[i] ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
            e.key.scancode = SDL_GetScancodeFromName(RANDOM[i]);
            e.key.down = held[i];
            if (e.key.scancode == SDL_SCANCODE_UNKNOWN) exit(8);
        } else {
            e.type = held[i] ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
            e.button.button = (Uint8)(i - KEYS + 1);
            e.button.down = held[i];
        }
        if (!SDL_PushEvent(&e)) exit(9);
        if (!end) break;
    }
    if (end) {
        printf("rand %u passes=%d of %d\n", seed, passes - 1, limit);
        fflush(stdout);
    }
    return end;
}

/* A device's input that STATE~*WORD holds: down (WORD:1), and up again. */
static char held_device[48];

static void hold_device(const char *word, int is_down) {
    char event[64], name[48];

    snprintf(name, sizeof(name), "%s", word);
    snprintf(event, sizeof(event), "%s:%d", name, is_down);
    device(event);
    snprintf(held_device, sizeof(held_device), "%s", is_down ? name : "");
}

static void release_all(void) {
    release();
    if (held_device[0] != '\0') hold_device(held_device, 0);
}

static void moved_away(void) {
    SDL_Event e;

    if (away.x == 0 && away.y == 0) return;
    memset(&e, 0, sizeof(e));
    e.type = SDL_EVENT_MOUSE_MOTION;
    e.motion.xrel = (float)away.x;
    e.motion.yrel = (float)away.y;
    if (!SDL_PushEvent(&e)) exit(9);
}

/* SDL's timer thread: the game may be standing still, so nothing here waits for a pass. */
static Uint32 SDLCALL come_back(void *half, SDL_TimerID id, Uint32 interval) {
    static SDL_Event e;

    (void)id, (void)interval;
    moved_away();
    if (!*(int *)half) {
        *(int *)half = 1;
        return (Uint32)(away.ms - away.ms / 2);
    }
    e.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
    SDL_SetAtomicInt(&away.back, 1);
    if (!SDL_PushEvent(&e)) exit(9);
    return 0;
}

static int go_away(const char *word, int first) {
    static int half;
    SDL_Event e;
    int end = 0;

    if (first) {
        memset(&away, 0, sizeof(away));
        away.rel = away.cursor = -1;
        if ((sscanf(word, "*away:%d%n", &away.ms, &end) != 1 || word[end] != '\0') &&
            (sscanf(word, "*away:%d:%d,%d%n", &away.ms, &away.x, &away.y, &end) != 3 || word[end] != '\0')) end = 0;
        if (end == 0 || away.ms < 100 || away.ms > AWAY_MS || mouse_focus != 1) {
            fprintf(stderr, "live: %s: *away:MS or *away:MS:X,Y, 100 to %d ms, in a window with the focus\n", word, AWAY_MS);
            exit(8);
        }
        away.since = SDL_GetTicks();
        away.pass = pc_hooks_frames_completed();
        half = 0;
        memset(&e, 0, sizeof(e));
        e.type = SDL_EVENT_WINDOW_FOCUS_LOST;
        if (!SDL_PushEvent(&e) || SDL_AddTimer((Uint32)(away.ms / 2), come_back, &half) == 0) exit(9);
        return 0;
    }
    if (!SDL_GetAtomicInt(&away.back) || mouse_focus != 1) return 0;
    printf("away pass=%u ms=%d took=%d passes=%u waits=%d rel=%d cursor=%d\n", pc_hooks_frames_completed() + 1, away.ms, (int)(SDL_GetTicks() - away.since),
           pc_hooks_frames_completed() - away.pass, away.waits, away.rel, away.cursor);
    fflush(stdout);
    return 1;
}

#ifdef LIVE_SCORE
#include "memmap.h"
#include "rec16.h"
extern u8 D_800989D4, Moji_name_entry_glyphs[];
static int watching_score;

void __real_Sound_queue_command(u16 id, s32 a, s32 b);
void __wrap_Sound_queue_command(u16 id, s32 a, s32 b) {
    if (watching_score && id >= 0x81 && id <= 0x83) printf("cue %x %d %d\n", id, a, b);
    __real_Sound_queue_command(id, a, b);
}

/* Substitute the entire stage bank in a disposable Continue run, before any conversation. */
static void start_score(int entry) {
    FILE *bank = fopen(getenv("LIVE_BANK"), "rb");
    if (!bank) exit(8);
    size_t n = fread(PS1_P(u8, STAGE_MSG_DATA), 1, 65536, bank);
    if (!n || ferror(bank) || fgetc(bank) != EOF || fclose(bank)) exit(8);
    D_800989D4 = 0;
    memset(&Score_records[0], 0xff, sizeof(Score_records[0]));
    if (!Moji_start_stage_message(0, entry)) exit(8);
    watching_score = 1;
}

static int letter_index(unsigned glyph) {
    for (int i = 0; i < 37; ++i)
        if (Moji_name_entry_glyphs[i] == glyph) return i;
    return -1;
}

static void score_pass(void) {
    MojiSlot *s = Moji_work;
    int editing = s->flags >> 31 && s->w6C && MOJI_SCRIPT_CMD(s)->op == 0xce && (s->flags & 0x1000000);
    u16 stored[6];
    memcpy(stored, (u8 *)&Score_records[0] + 4, sizeof(stored));
    printf("score %u %d %d %d ", pc_hooks_frames_completed(), Game_work[0], editing ? s->b71 : -1, editing ? s->h86 : -1);
    if (editing) {
        if (!s->b72 || s->b72 > 6) exit(8);
        for (int i = 0; i < s->b72; ++i) printf("%02d", letter_index(MOJI_ENTRY_CELL(s, i)->glyph));
    } else printf("-");
    printf(" ");
    for (int i = 0; i < 6; ++i) printf("%02d", letter_index(stored[i]));
    printf("\n");
}
#endif

/* One word a pass at most; 1: it is done. */
static int step(char *word) {
    char *tail;
    int first = began < 0;

    if (first) began = 0;
    began++;
#ifdef LIVE_SCORE
    if (!strncmp(word, "*score:", 7)) {
        start_score(atoi(word + 7));
        return 1;
    }
#endif
    if (word[0] == '=') {
        say("mark", word + 1);
        return 1;
    }
    if (word[0] == '!') {
        if (first) snprintf(shot, sizeof(shot), "%s", word + 1);
        return shot[0] == '\0';
    }
    if (word[0] == '.') return began > atoi(word + 1);
    if (strncmp(word, "*away", 5) == 0) return go_away(word, first);
    if (strcmp(word, "*returns") == 0) {
        returns = 1;
        return 1;
    }
    if (!strcmp(word, "*blur") || !strcmp(word, "*focus") || !strcmp(word, "*repeat")) {
        SDL_Event event = {0};
        if (!strcmp(word, "*repeat")) {
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.scancode = SDL_SCANCODE_ESCAPE;
            event.key.down = event.key.repeat = true;
        } else {
            event.type = !strcmp(word, "*blur") ? SDL_EVENT_WINDOW_FOCUS_LOST : SDL_EVENT_WINDOW_FOCUS_GAINED;
        }
        if (!SDL_PushEvent(&event)) exit(9);
        return 1;
    }
    if (word[0] == '+') {
        release();
        press(word + 1);
        return 1;
    }
    if (strcmp(word, "*support") == 0) {
        if (Game_work[0] != 3) exit(8);
        Game_work[0x81] = 1; /* PS1-layout: the game record's request byte (support_at.c) */
        return 1;
    }
    if (strncmp(word, "*size:", 6) == 0) {
        SDL_Window **windows = SDL_GetWindows(NULL);
        int w, h;

        if (sscanf(word, "*size:%d,%d", &w, &h) != 2 || windows == NULL || windows[0] == NULL || !SDL_SetWindowSize(windows[0], w, h)) exit(8);
        SDL_free(windows);
        return 1;
    }
    if (strncmp(word, "*room:", 6) == 0) {
        room = (u32)atoi(word + 6);
        return 1;
    }
    if (strcmp(word, "*lose") == 0) {
        vkback_inject_failure("the device was lost (test)");
        return 1;
    }
    if (strcmp(word, "*lost") == 0) {
        vkpresent_test_faults(VKPRESENT_FAULT_DEVICE_LOST | VKPRESENT_FAULT_OPEN);
        return 1;
    }
    if (strcmp(word, "*blur") == 0 || strcmp(word, "*focus") == 0) {
        SDL_Event e;

        memset(&e, 0, sizeof(e));
        e.type = word[1] == 'b' ? SDL_EVENT_WINDOW_FOCUS_LOST : SDL_EVENT_WINDOW_FOCUS_GAINED;
        if (!SDL_PushEvent(&e)) exit(9);
        return 1;
    }
    if (strcmp(word, "*unplug") == 0) {
        SDL_JoystickID id = SDL_GetJoystickID(pad);

        SDL_CloseJoystick(pad);
        pad = NULL;
        if (!SDL_DetachVirtualJoystick(id)) exit(9);
        return 1;
    }
    if (strncmp(word, "*pad", 4) == 0) {
        plug(word + 4);
        return 1;
    }
    if (strncmp(word, "*ini:", 5) == 0) {
        ini(word + 5);
        return 1;
    }
    if (strcmp(word, "*names") == 0) {
        names();
        return 1;
    }
    if (strcmp(word, "*measure") == 0) {
        measure();
        return 1;
    }
    if (strncmp(word, "*rand:", 6) == 0) return random_input(word, began);
    if (strcmp(word, "*modern") == 0) {
        if (pc_option_set(PC_OPT_SCHEME, 1) != 0) exit(8);
        pc_option_moment(PC_OPTION_ON_CLOSE);
        if (pc_option(PC_OPT_SCHEME) != 1) exit(8);
        return 1;
    }
    if (strcmp(word, "*gameover") == 0) {
        if (Game_work[0] != 3) exit(8);
        Game_work[0] = 9; /* PS1-layout: the game record's state and step, as the player's last record leaves them (actor_actions.c, Actor_state_save) */
        Game_work[1] = 0;
        return 1;
    }
    if (strncmp(word, "*hold:", 6) == 0) {
        char *end = NULL;
        long n = strtol(word + 6, &end, 10);

        if (end == word + 6 || *end != '\0' || Title_task_rec.b.state != 2 || Title_task_rec.b.sub != 3 || n < 1 || n > 0x384) exit(8);
        *(u16 *)&Title_task_rec.b.f04 = (u16)n; /* PS1-layout: Title_step_scene_hold's u16 countdown at +4 */
        return 1;
    }
    if (strcmp(word, "*question") == 0 || strcmp(word, "*questions") == 0) {
        answer_question = word[9] == 's' ? 2 : 1;
        return 1;
    }
    if (strcmp(word, "*down") == 0 || strcmp(word, "*up") == 0 || strncmp(word, "*look:", 6) == 0) {
        mouse(word);
        return 1;
    }
    if (strncmp(word, "*free:", 6) == 0) {
        SDL_Window **windows = SDL_GetWindows(NULL);
        char look[48];

        if (windows == NULL || windows[0] == NULL) exit(8);
        snprintf(look, sizeof(look), "*look:%s", word + 6);
        if (!SDL_GetWindowRelativeMouseMode(windows[0])) mouse(look);
        SDL_free(windows);
        return 1;
    }
    if (strncmp(word, "*same:", 6) == 0) {
        char look[48];

        snprintf(look, sizeof(look), "*look:%s", word + 6);
        if (owner == PC_INPUT_MENU || in_play) mouse(look);
        return 1;
    }
    if (strncmp(word, "*key:", 5) == 0 || strncmp(word, "*mb:", 4) == 0 || strncmp(word, "*pb:", 4) == 0 || strncmp(word, "*wheel:", 7) == 0 ||
        strncmp(word, "*focus:", 7) == 0 || strcmp(word, "*quit") == 0 || strcmp(word, "*unplug") == 0) {
        device(word);
        return 1;
    }
    if (strncmp(word, "*stick:", 7) == 0) {
        int x, y;

        if (pad == NULL || sscanf(word, "*stick:%d,%d", &x, &y) != 2) exit(8);
        SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, (Sint16)x);
        SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY, (Sint16)y);
        return 1;
    }
    if (strncmp(word, "*left:", 6) == 0) {
        int x, y;

        if (pad == NULL || sscanf(word, "*left:%d,%d", &x, &y) != 2) exit(8);
        SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTX, (Sint16)x);
        SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTY, (Sint16)y);
        return 1;
    }
    if (word[0] == '-') {
        release();
        return 1;
    }
    if (word[0] == '%') {
        static int came;
        char state[32];

        tail = strchr(word, '~');
        if (tail == NULL) exit(8);
        snprintf(state, sizeof(state), "%.*s", (int)(tail - word - 1), word + 1);
        if (first) came = 0;
        came |= there(state);
        if (began % 8 == 1 && !came) press(tail + 1);
        if (began % 8 == 5) release();
        if (began > LIMIT) {
            say("stuck", word);
            exit(7);
        }
        return came && down[0] == SDL_SCANCODE_UNKNOWN;
    }
    if (strcmp(word, "*blur") == 0 || strcmp(word, "*focus") == 0) {
        SDL_Event e;

        memset(&e, 0, sizeof(e));
        e.type = word[1] == 'b' ? SDL_EVENT_WINDOW_FOCUS_LOST : SDL_EVENT_WINDOW_FOCUS_GAINED;
        if (!SDL_PushEvent(&e)) exit(9);
        return 1;
    }
    if (word[0] == '@') {
        char text[64];
        int passes;

        if (sscanf(word, "@8~%63[^:]:%d", text, &passes) != 2) exit(8);
        if (began % 8 == 1) press(text);
        if (began % 8 == 5) release();
        return began >= passes;
    }
    if ((tail = strchr(word, '~')) != NULL || word[0] == '?') {
        char state[32];

        snprintf(state, sizeof(state), "%.*s", tail != NULL ? (int)(tail - word) : 31, word[0] == '?' ? word + 1 : word);
        if (there(state)) {
            release_all();
            return 1;
        }
        if (began > LIMIT) {
            say("stuck", word);
            exit(7);
        }
        if (tail != NULL && began % 16 == 1) {
            char keys[64], *second;

            snprintf(keys, sizeof(keys), "%s", tail + 1);
            if ((second = strchr(keys, ',')) != NULL) *second++ = '\0';
            if (second != NULL && began / 16 % 2 == 1) memmove(keys, second, strlen(second) + 1);
            if (keys[0] == '*') hold_device(keys, 1);
            else press(keys);
        }
        if (tail != NULL && began % 16 == 5) release_all();
        return 0;
    }
    if (first) {
        char keys[64];

        tail = strchr(word, ':');
        snprintf(keys, sizeof(keys), "%.*s", tail != NULL ? (int)(tail - word) : 63, word);
        left = tail != NULL ? atoi(tail + 1) : 4;
        pause_left = tail != NULL ? 2 : 12;
        press(keys);
    }
    if (left > 0) {
        left--;
        return 0;
    }
    release();
    return pause_left-- == 0;
}

/* Who has the mouse (the `mouse` lines). */
static float kept_x, kept_y;
static int kept_away;     /* the mouse was taken again with the focus, not by a later pass */

static void mouse_trace(void) {
    static char was[160];
    static int run, had, title = 1;
    char now[160];
    SDL_Window **windows = SDL_GetWindows(NULL);
    int rel = windows != NULL && windows[0] != NULL ? SDL_GetWindowRelativeMouseMode(windows[0]) : -1;
    int play = there("play");

    SDL_free(windows);
    had = !at_title && (had || play);
    snprintf(now, sizeof(now), "captured=%d rel=%d cursor=%d scheme=%d focus=%d owner=%d title=%d had=%d run=%d play=%d main=%d tstate=%d tsub=%d",
             pc_input_mouse_captured(), rel, SDL_CursorVisible(), pc_option(PC_OPT_SCHEME), mouse_focus, owner, title, had, run, play, Game_work[0],
             Title_task_rec.b.state, Title_task_rec.b.sub);
    run = play ? run + (run < 3) : 0;
    in_hand = play ? in_hand + (in_hand < 8) : 0;
    in_play = !at_title && (in_play || in_hand >= 6);
    title = at_title;
    if (strcmp(now, was) != 0) {
        printf("mouse pass=%u %s scene=%d\n", pc_hooks_frames_completed() + 1, now, D_800C4C48[0]);
        fflush(stdout);
    }
    memcpy(was, now, sizeof(was));
}

void __real_pc_input_handle_event(const SDL_Event *event);
void __wrap_pc_input_handle_event(const SDL_Event *event) {
    const char *fault = getenv("LIVE_STEER");

    if (event->type == SDL_EVENT_WINDOW_FOCUS_GAINED) mouse_focus = 1;
    if (event->type == SDL_EVENT_WINDOW_FOCUS_LOST) mouse_focus = 0;
    if (fault != NULL && strcmp(fault, "keep") == 0 && event->type == SDL_EVENT_MOUSE_MOTION && !pc_input_mouse_captured()) {
        kept_x += event->motion.xrel;
        kept_y += event->motion.yrel;
    }
    __real_pc_input_handle_event(event);
    if (fault != NULL && strcmp(fault, "keep") == 0 && event->type == SDL_EVENT_WINDOW_FOCUS_GAINED && pc_input_mouse_captured()) {
        /* What *away moved it by, which the program drops before it comes here. The program forgets the look once more after its wait: the next pass gets it. */
        kept_x += 2.0f * (float)away.x;
        kept_y += 2.0f * (float)away.y;
        kept_away = 1;
    }
}

/* The program waits for the focus here (src/pc/sdl/video.c, pc_video_wait_focus), and no pass comes and no word is read until it has it. */
bool __real_SDL_WaitEventTimeout(SDL_Event *event, Sint32 ms);
#ifdef LIVE_OWN_WAIT        /* pc_focus_live.c, appended to this file, has the wrap: it calls this one in place of the real function */
static bool live_wait(SDL_Event *event, Sint32 ms) {
#else
bool __wrap_SDL_WaitEventTimeout(SDL_Event *event, Sint32 ms) {
#endif
    static u32 pass = UINT32_MAX;
    static Uint64 since, before; /* before: how long it had stood still when the guard looked last */
    static int sent;
    SDL_Window **windows = SDL_GetWindows(NULL);

    if (pass != pc_hooks_frames_completed()) {
        pass = pc_hooks_frames_completed();
        since = SDL_GetTicks();
        before = 0;
        sent = 0;
    }
    if (away.waits++ == 0) {
        away.rel = windows != NULL && windows[0] != NULL ? SDL_GetWindowRelativeMouseMode(windows[0]) : -1;
        away.cursor = SDL_CursorVisible();
    }
    SDL_free(windows);
    if (returns && !sent && SDL_GetTicks() - since >= RETURNS_MS) {
        SDL_Event e;

        memset(&e, 0, sizeof(e));
        e.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
        if (!SDL_PushEvent(&e)) exit(9);
        sent = 1;
    }
    Uint64 still = SDL_GetTicks() - since;
    if (still > STILL_MS) {
        fprintf(stderr, "live: the game waits for the window's focus (Pause in background is on) and no pass comes, so no word of the script is read: "
                "stopped before `%s`. Say *away:MS, or give the run --option game.pause_background=off\n", at < count ? words[at] : "the end");
        fprintf(stderr, "live: stood still %llu ms, %llu ms at the look before, the guard is %d ms\n", (unsigned long long)still, (unsigned long long)before, STILL_MS);
        say("stuck", "focus");
        exit(7);
    }
    before = still;
    return __real_SDL_WaitEventTimeout(event, ms);
}

void __real_pc_input_steer(int on);
void __wrap_pc_input_steer(int on) {
    const char *fault = getenv("LIVE_STEER");
    int before = pc_input_mouse_captured();

    if (fault != NULL && strcmp(fault, "always") != 0 && strcmp(fault, "never") != 0 && strcmp(fault, "keep") != 0 && strcmp(fault, "late") != 0) exit(8);
    if (fault != NULL && strcmp(fault, "late") == 0) {
        static u32 since;
        static int was;

        if (on && !was) since = pc_hooks_frames_completed();
        was = on;
        on = on && pc_hooks_frames_completed() - since >= 4;
    }
    __real_pc_input_steer(fault == NULL || strcmp(fault, "keep") == 0 || strcmp(fault, "late") == 0 ? on : strcmp(fault, "always") == 0);
    if ((!before || kept_away) && pc_input_mouse_captured() && (kept_x != 0.0f || kept_y != 0.0f)) {
        SDL_Event e;

        memset(&e, 0, sizeof(e));
        e.type = SDL_EVENT_MOUSE_MOTION;
        e.motion.xrel = kept_x;
        e.motion.yrel = kept_y;
        kept_x = kept_y = 0.0f;
        kept_away = 0;
        __real_pc_input_handle_event(&e);
    }
}

/* One changed word always changes it: every step has an inverse. Eight bytes at a time, since SDL_crc32 takes most of a run's time. */
static unsigned long long checksum(const void *data, size_t size) {
    unsigned long long sum = 0, word;
    size_t i;

    for (i = 0; i < size; i += sizeof(word)) {
        memcpy(&word, (const char *)data + i, sizeof(word));
        sum = (sum ^ word) * 0x9E3779B97F4A7C15ull;
        sum ^= sum >> 32;
    }
    return sum;
}

/* The names of keys in a message (key_names.c) are written into the game's own sprites, in its memory: another place, piece of the font page and width.
 * For each word of those sprites: what the game wrote, and what the names made of it. Only the four fields below may be theirs. */
enum { RAM_WORDS = 2 * 1024 * 1024 / 4 };
static u32 games[RAM_WORDS], named_word[RAM_WORDS];
/* Only words where the two versions have ever differed can need restoring.
 * Keep each index once, even across messages. Both values above are refreshed
 * on every visit, including a later sprite that needs no substitution. */
static bool listed[RAM_WORDS];
static u32 candidates[RAM_WORDS];
static size_t candidate_count;

void __real_pc_hook_key_name(void *slot, void *sprite);
void __wrap_pc_hook_key_name(void *slot, void *sprite) {
    static struct { SPRT *at, game; } message[4096];
    static size_t count;
    size_t i;

    if (getenv("LIVE_TWIN") != NULL && sprite != NULL) {
        if (count == SDL_arraysize(message)) exit(9);
        message[count].at = sprite;
        message[count++].game = *(SPRT *)sprite;
    }
    __real_pc_hook_key_name(slot, sprite);
    if (sprite != NULL) return;
    for (i = 0; i < count; i++) {       /* the message is whole: the names are in its last line too */
        SPRT now = message[i].game;
        size_t word = (size_t)((u8 *)message[i].at - ps1ram) / 4, w;

        if (word > RAM_WORDS - sizeof(now) / 4) exit(9);
        now.x0 = message[i].at->x0;
        now.u0 = message[i].at->u0;
        now.v0 = message[i].at->v0;
        now.w = message[i].at->w;
        memcpy(&games[word], &message[i].game, sizeof(now));
        memcpy(&named_word[word], &now, sizeof(now));
        for (w = word; w < word + sizeof(now) / 4; w++) {
            if (games[w] != named_word[w] && !listed[w]) {
                listed[w] = true;
                candidates[candidate_count++] = (u32)w;
            }
        }
    }
    count = 0;
}

/* The game's memory with those sprites as the game wrote them. A word that something has written since is judged as it is. */
static const u8 *unnamed(void) {
    static u32 memory[RAM_WORDS];
    size_t i;

    bool copied = false;
    for (i = 0; i < candidate_count; i++) {
        u32 w = candidates[i], current;
        memcpy(&current, ps1ram + 4 * w, sizeof(current));
        if (current != named_word[w] || current == games[w]) continue;
        if (!copied) memcpy(memory, ps1ram, sizeof(memory));
        copied = true;
        memory[w] = games[w];
    }
    return copied ? (const u8 *)memory : ps1ram;
}

void __real_pc_hook_frame(void);
void __wrap_pc_hook_frame(void) {
    static int was_main = -1, was_scene = -1;
    static s32 was_text[5];
    int scene, i;

    if (words[0] == NULL) {
        char *text = strdup(getenv("LIVE"));
        SDL_Event e;
        if (getenv("LIVE_WINDOWS")) gpu_select_set_packet_listener(watch_window, NULL, NULL);

        for (text = strtok(text, " \n"); text != NULL; text = strtok(NULL, " \n")) {
            if (count == (int)SDL_arraysize(words)) exit(8);
            words[count++] = text;
        }
        memset(&e, 0, sizeof(e));
        e.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
        if (count == 0 || (!SDL_PushEvent(&e) && SDL_WasInit(SDL_INIT_VIDEO) != 0)) exit(9);     /* a run without a window has no events */
    }
    __real_pc_hook_frame();
    if (getenv("LIVE_TWIN")) {
        size_t record = (size_t)(Pad_state_port1 - ps1ram), after = record + sizeof(PadState);
        const u8 *games_own = unnamed();
        unsigned long long raw = checksum(ps1ram, sizeof(games));

        printf("twin %u %016llx %016llx %08x %016llx %016llx\n", pc_hooks_frames_completed() + 1,
               raw, checksum(gpu_soft_vram(), 1024 * 512 * sizeof(u16)), font(1),
               checksum(games_own, record) ^ checksum(games_own + after, 2 * 1024 * 1024 - after),
               games_own == ps1ram ? raw : checksum(games_own, sizeof(games)));
        if (getenv("LIVE_CONFIRM")) {
            /* Cross in pad history, Card_screen_step and the four MojiSlot
             * held words (+0xB8, stride 0xC4). Retain every other bit. */
            static u8 copy[sizeof(games)];
            const size_t fields[] = {record + 3, record + 0x27, record + 0x29, record + 0x2B, record + 0x2D,
                                     0x98919, 0xBB771, 0xBB835, 0xBB8F9, 0xBB9BD, 0xB52D1, 0xB52CD}; /* Player_work + 0x120 and +0x11C */
            unsigned bits = 0;
            size_t k;
            memcpy(copy, ps1ram, sizeof(copy));
            for (k = 0; k < SDL_arraysize(fields); ++k) {
                size_t pos = fields[k];
                bits |= ((copy[pos] >> 6) & 1u) << k;
                copy[pos] &= ~0x40;
            }
            printf("confirm %u %016llx %u\n", pc_hooks_frames_completed() + 1, checksum(copy, sizeof(copy)), bits);
        }
    }
    if (Title_task_rec.b.state < 4) at_title = 1;       /* the title and its demos; 4 is its menu, 5 Continue, 6 Options */
    else if (Game_work[0] == 1) at_title = 0;
    mouse_trace();
    for (i = 0; i < 5; i++) {
        text_moves += Moji_work[i].flags >> 31 && Moji_work[i].w6C != was_text[i];
        was_text[i] = Moji_work[i].w6C;
    }
    if (pc_options_menu_sub()) {
        sub_passes++;
        leak |= pad_seen();
        dead = 0;
    } else {
        if (was_sub) dead = pc_pad_mask();
        dead &= pc_pad_mask();
        late |= pad_seen() & dead;
    }
    was_sub = pc_options_menu_sub();
    scene = D_800C4C48[0] != 0 ? D_800C4C48[1] : -1;
    if (Game_work[0] != was_main || scene != was_scene) say("state", at < count ? words[at] : "-");
    was_main = Game_work[0];
    was_scene = scene;
    if (getenv("LIVE_TRACE") != NULL && at < count) say("pass", words[at]);
#ifdef LIVE_SCORE
    if (watching_score) score_pass();
#endif
    while (at < count && step(words[at])) {
        char kind = words[at++][0];

        began = -1;
        if (kind != '=') break;
    }
    if (at == count) {
        say("mark", "end");
        exit(0);
    }
}

/* Who owns the input: PC_INPUT_PLAY, _TEXT or _MENU. */
void __real_pc_input_set_screen(PcInputScreen now);
void __wrap_pc_input_set_screen(PcInputScreen now) {
    owner = now;
    if (now == PC_INPUT_TEXT && pc_skip_state().show == PC_SKIP_SHOWN && Game_stage == 0 && D_800C4C48[1] == 1) fprintf(stderr, "opening prompt active\n");
    __real_pc_input_set_screen(now);
}

/* The menu's answer to a press: a change on the Graphics page (not a turn of the page) is told, and silent with LIVE_QUIET. */
PcOptionsCue __real_pc_options_menu_pass(u16 held, u16 pressed);
PcOptionsCue __wrap_pc_options_menu_pass(u16 held, u16 pressed) {
    int page = pc_options_menu_page(), row = pc_options_menu_row();
    PcOptionsCue cue = __real_pc_options_menu_pass(held, pressed);

    if (cue != PC_OPTIONS_CUE_CHANGE || pc_options_menu_page() != page || row < 0 || pc_option_row((PcOptionId)row)->page != PC_OPTION_GRAPHICS) return cue;
    printf("took pass=%u %s\n", pc_hooks_frames_completed() + 1, pc_option_row((PcOptionId)row)->key);
    fflush(stdout);
    return getenv("LIVE_QUIET") != NULL ? PC_OPTIONS_CUE_NONE : cue;
}

/* As fast as the machine can. */
PcVideo *__real_pc_video_open_player(int scale, int pace, const PcUserConfig *config, int fullscreen, char *err, size_t n);
PcVideo *__wrap_pc_video_open_player(int scale, int pace, const PcUserConfig *config, int fullscreen, char *err, size_t n) {
    (void)pace;
    if (getenv("LIVE_SHOTS") != NULL) pc_video_keep_shown(1);
    return __real_pc_video_open_player(scale, 0, config, fullscreen, err, n);
}

void __real_pc_video_set_overlay(PcVideo *v, const PcOverlay *o);
void __wrap_pc_video_set_overlay(PcVideo *v, const PcOverlay *o) {
    size_t n = 0, m = 0;
    int i, clock, arms;

    overlay[0] = high[0] = '\0';
    for (i = 0; o != NULL && i < o->count && n < sizeof(overlay) - 1; i++) {
        if (o->item[i].look.text[0] != '\0') n += (size_t)snprintf(overlay + n, sizeof(overlay) - n, "%s|", o->item[i].look.text);
    }
    /* every list handed to the window since the run's start: how many there were, in how many the play time's line stood ("... time HH:MM:SS") and
     * in how many an aiming mark; `sight_now` the marks of this one. A list too long to judge is counted apart, never as an empty one */
    overlay_sets++;
    sight_now = 0;
    for (i = 0, clock = 0, arms = 0; o != NULL && i < o->count; i++) {
        const char *time = strstr(o->item[i].look.text, " time ");

        /* a mark is one faded mask or, at full opacity (the default), four boxes that carry the mark's square (pc_overlay_cross) */
        if (o->item[i].look.kind == PC_OVERLAY_CROSS) sight_now++;
        if (o->item[i].look.kind == PC_OVERLAY_BOX && o->item[i].look.cross_side > 0) arms++;
        if (o->item[i].look.kind == PC_OVERLAY_TEXT && time != NULL && strspn(time + 6, "0123456789:") >= 8) clock = 1;
    }
    sight_now += (arms + 3) / 4;        /* a part of a mark counts as a mark: never fewer than there are */
    overlay_clocks += clock;
    overlay_sights += sight_now != 0;
    if (o != NULL && o->count >= PC_OVERLAY_MAX_ITEMS) overlay_full++;
    for (n = 0, i = 0, drawn[0] = '\0'; o != NULL && i < o->count && n < sizeof(drawn) - 1; i++) {
        const PcOverlayLook *look = &o->item[i].look;
        int is_text = look->kind == PC_OVERLAY_TEXT;
        float w = is_text ? pc_overlay_text_width(look->font, look->h, look->text) : look->w;

        if (is_text) font_shown = look->font;
        if (o->item[i].place.anchor != PC_OVERLAY_CENTRE || (!is_text && look->kind != PC_OVERLAY_PICTURE)) continue;
        n += (size_t)snprintf(drawn + n, sizeof(drawn) - n, "%.0f;%.0f;%.0f;%s|", (o->item[i].place.x - w / 2) * 240 + 160,
                              (o->item[i].place.y - look->h / 2) * 240 + 120, w * 240, is_text ? look->text : "#");
        if (m < sizeof(high) - 1) m += (size_t)snprintf(high + m, sizeof(high) - m, "%.1f|", look->h * 240);
    }
    __real_pc_video_set_overlay(v, o);
}

static void picture(const char *name, const u8 *rgb, u32 w, u32 h) {
    char path[512];
    FILE *f;

    snprintf(path, sizeof(path), "%s/%s.png", getenv("LIVE_SHOTS"), name);
    if ((f = fopen(path, "wb")) == NULL || pc_png_write_rgb(f, rgb, w, h) != 0) exit(9);
    fclose(f);
}

/* The Vulkan presenter's window; the other one's is below. */
int __real_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n);
#ifdef LIVE_OWN_PRESENT        /* a program appended to this file (pc_quit_live.c, pc_crosshair_live.c) has the wrap: it calls this one in place of the real function */
static int live_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n) {
#else
int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n) {
#endif
    int result = __real_pc_video_present(v, rgb, w, h, err, n);
    u32 ww, wh, i;

    /* The Quit question (src/pc/game/frontend.c menu_input) holds the game and with it the script: only this function still runs. */
    if (strstr(overlay, "Quit the game?") == NULL) {
        question_pictures = 0;
    } else if (++question_pictures == 10 && answer_question) {
        say("mark", "question");
        key(SDL_SCANCODE_ESCAPE, true);
        key(SDL_SCANCODE_ESCAPE, false);
        if (answer_question == 1) answer_question = 0;
#ifndef LIVE_OWN_PRESENT /* an appended program answers its questions itself */
    } else if (question_pictures == 20000) {       /* nobody answers it, or the answer did not close it */
        say("stuck", "question");
        exit(7);
#endif
    }
    const u8 *shown = shot[0] != '\0' ? pc_video_shown(v, &ww, &wh) : NULL;

    if (shown != NULL) {
        u8 *three = malloc((size_t)ww * wh * 3);

        if (three == NULL) exit(9);
        for (i = 0; i < ww * wh; i++) memcpy(three + i * 3, shown + i * 4, 3);
        picture(shot, three, ww, wh);
        free(three);
        shot[0] = '\0';
    }
    return result;
}

/* As the renderer does without room: first without the larger picture of "Smooth edges", then smaller. */
int __real_vkback_set_picture(u32 scale, u32 shrink, char *why, size_t why_size);
int __wrap_vkback_set_picture(u32 scale, u32 shrink, char *why, size_t why_size) {
    return __real_vkback_set_picture(scale < room ? scale : room, scale * shrink <= room ? shrink : 1, why, why_size);
}

/* The driver takes the program down (LIVE_CRASH), as a broken one does. */
int __real_vkback_start(u32 scale, char *why, size_t why_size);
int __wrap_vkback_start(u32 scale, char *why, size_t why_size) {
    if (getenv("LIVE_CRASH") != NULL) raise(SIGKILL);
    if (getenv("LIVE_NO_WINDOW") != NULL) vkpresent_test_faults(VKPRESENT_FAULT_OPEN);
    return __real_vkback_start(scale, why, why_size);
}

bool __real_SDL_RenderPresent(SDL_Renderer *r);
bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {
    if (shot[0] != '\0') {
        const char *folder = getenv("LIVE_SHOTS");
        SDL_RendererLogicalPresentation mode;
        SDL_Surface *s, *rgb;
        int w, h;

        SDL_GetRenderLogicalPresentation(r, &w, &h, &mode);
        SDL_SetRenderLogicalPresentation(r, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
        s = SDL_RenderReadPixels(r, NULL);
        SDL_SetRenderLogicalPresentation(r, w, h, mode);
        rgb = s != NULL ? SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGB24) : NULL;
        if (rgb == NULL) exit(9);
        if (rgb->pitch != rgb->w * 3) exit(9);
        if (folder != NULL) picture(shot, rgb->pixels, (u32)rgb->w, (u32)rgb->h);
        SDL_DestroySurface(rgb);
        SDL_DestroySurface(s);
        shot[0] = '\0';
    }
    return __real_SDL_RenderPresent(r);
}
