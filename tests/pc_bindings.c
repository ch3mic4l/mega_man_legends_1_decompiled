/* The key bindings' test program (tests/test_pc_bindings.py): the page's model over the real input layer, window pump and settings writer, driven
 * by SDL events and a virtual gamepad on SDL's dummy video driver. The definition it checks, after every step of a random sequence:
 *
 *     Pressing an input holds exactly the buttons whose cells show it, and OK when OK's cell shows it.
 *
 * Scheme twin: after a trip to the other scheme and back, the same sequence of key downs and ups gives
 * identical pad and OK states on every pass and every cell is unchanged. Nothing is held at the switch.
 *
 * What a cell shows is read from its text alone, never from the model's table.
 *
 *     pc_bindings random SEED STEPS | cases | load | names | twin SEED PASSES [start] | one-change |
 *     scheme | ok | defaults | walk SEED | compare SEED CASES | press FILE... | edits SEED FILE...
 *
 * `press` tells for each settings file which inputs press each button, by pressing them all; the caller compares that with the launcher's
 * window. `edits` changes each file in the launcher's way and in the page's, in turns, and checks what each leaves in the file.
 *
 * `ok`, `defaults` and `walk` are parts of `scheme` by themselves. `compare` loads random settings, makes ONE edit in each and prints both
 * tables and the answer: the caller runs it with two versions of bindings.c.
 *
 * The settings file is the player's (pc_user_paths). Prints one line per failure; exit 0 / 1 (a check failed) / 2 (no SDL). */
#include "bindings.h"
#include "../src/pc/features/input/input_sdl.h"
#include "../src/pc/features/overlay/overlay.h"
#include "pad.h"
#include "pad_sdl.h"
#include "user_config.h"
#include "video.h"

#include <SDL3/SDL.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

enum { TRIGGER = SDL_GAMEPAD_BUTTON_COUNT, PAD_INPUTS = TRIGGER + 2, MOUSE_INPUTS = 34, WHEEL_UP = 33 };

static PcPadSource pad_source;
PcPadSource pc_pad_set_source(PcPadSource source) {
    PcPadSource old = pad_source;
    pad_source = source;
    return old;
}

static PcUserConfig config;
static PcUserPaths paths;
static PcVideo *video;
static SDL_Joystick *stick;
static SDL_JoystickID stick_id;
static unsigned long checks, pressed_inputs, captures, conflicts, swaps, refusals;
static int failures;

#define CHECK(c, ...) (checks++, (c) ? (void)0 : failed(__LINE__, #c, __VA_ARGS__))
static void failed(int line, const char *what, const char *format, ...) {
    va_list args;

    if (++failures > 20) return;
    va_start(args, format);
    printf("FAIL line %d: %s: ", line, what);
    vprintf(format, args);
    printf("\n");
    va_end(args);
}

static uint32_t rng;
static uint32_t rnd(uint32_t n) {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng % n;
}

/* --- the host's side --- */

static u16 mask;

static void frame(void) {
    pc_video_pump(video);
    mask = pad_source();
    pc_input_pass();
}

static void push_key(SDL_Scancode key, int down, int repeat) {
    SDL_Event e;

    memset(&e, 0, sizeof(e));
    e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    e.key.scancode = key;
    e.key.key = SDL_GetKeyFromScancode(key, SDL_KMOD_NONE, false);
    e.key.down = down;
    e.key.repeat = repeat;
    SDL_PushEvent(&e);
}

static void push_focus(int gained) {
    SDL_Event e;

    memset(&e, 0, sizeof(e));
    e.type = gained ? SDL_EVENT_WINDOW_FOCUS_GAINED : SDL_EVENT_WINDOW_FOCUS_LOST;
    SDL_PushEvent(&e);
}

/* a wheel is let go when no notch has come for a while */
static int release_frames(PcBindColumn column, int input) {
    return column == PC_BIND_MOUSE && input >= WHEEL_UP ? PC_BIND_WHEEL_QUIET + 2 : 2;
}

static void put(PcBindColumn column, int input, int down) {
    SDL_Event e;

    memset(&e, 0, sizeof(e));
    if (column == PC_BIND_KEYBOARD) {
        push_key((SDL_Scancode)input, down, 0);
    } else if (column == PC_BIND_GAMEPAD) {
        int button = input - 1;

        if (stick == NULL) return;
        if (button < TRIGGER) SDL_SetJoystickVirtualButton(stick, button, down);
        else SDL_SetJoystickVirtualAxis(stick, button == TRIGGER ? SDL_GAMEPAD_AXIS_LEFT_TRIGGER : SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, down ? 32767 : -32768);
    } else if (input >= WHEEL_UP) {
        if (!down) return;
        e.type = SDL_EVENT_MOUSE_WHEEL;
        e.wheel.y = input == WHEEL_UP ? 1.0f : -1.0f;
        SDL_PushEvent(&e);
    } else {
        e.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.button = (Uint8)input;
        e.button.down = down;
        SDL_PushEvent(&e);
    }
}

static void plug(int in) {
    if (in && stick == NULL) {
        SDL_VirtualJoystickDesc desc;

        SDL_INIT_INTERFACE(&desc);
        desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
        desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
        desc.name = "test pad";
        stick_id = SDL_AttachVirtualJoystick(&desc);
        stick = SDL_OpenJoystick(stick_id);
        if (stick == NULL) {
            fprintf(stderr, "no virtual gamepad: %s\n", SDL_GetError());
            exit(2);
        }
        put(PC_BIND_GAMEPAD, TRIGGER + 1, 0);
        put(PC_BIND_GAMEPAD, TRIGGER + 2, 0);
    } else if (!in && stick != NULL) {
        SDL_CloseJoystick(stick);
        SDL_DetachVirtualJoystick(stick_id);
        stick = NULL;
    }
    frame();
    frame();
}

static bool only_mine(SDL_JoystickID id, void *user) {
    (void)user;
    return SDL_IsJoystickVirtual(id);
}

/* --- the page's side --- */

static bool shows(const char *text, const char *input) {
    size_t t = strlen(text), n = strlen(input);

    if (n == 0) return false;
    if (strcmp(text, input) == 0) return true;
    if (t < n + 2) return false;
    return (strncmp(text, input, n) == 0 && strncmp(text + n, ", ", 2) == 0) ||
           (strcmp(text + t - n, input) == 0 && strncmp(text + t - n - 2, ", ", 2) == 0);
}

typedef struct {
    char text[PC_USER_BUTTONS + 1][PC_BIND_COLUMNS][48];
} Page;

static void read_page(Page *page) {
    PcBindingCell cell;
    int row, column;

    memset(page, 0, sizeof(*page));
    for (row = 0; row < pc_bindings_rows(); row++) {
        for (column = 0; column < PC_BIND_COLUMNS; column++) {
            pc_bindings_cell(row, column, &cell);
            strcpy(page->text[row][column], cell.text);
        }
    }
}

static const char *text_of(PcBindColumn column, int input) {
    static char text[48];

    pc_bindings_input_text(column, input, text, sizeof(text));
    return text;
}

static int input_count(PcBindColumn column) {
    return column == PC_BIND_KEYBOARD ? SDL_SCANCODE_COUNT - 1 : column == PC_BIND_MOUSE ? MOUSE_INPUTS : PAD_INPUTS;
}

/* an input the pump keeps to itself, or one SDL has no name for */
static bool testable(PcBindColumn column, int input) {
    if (column == PC_BIND_KEYBOARD && (input == SDL_SCANCODE_ESCAPE || input == SDL_SCANCODE_F11)) return false;
    if (column == PC_BIND_GAMEPAD && stick == NULL) return false;
    return pc_bind_name(column, input)[0] != 0;
}

/* 1: the presses below are made with a menu up, where an arrow key that has no row is a direction in control scheme 2.0. The page says what an
 * input does in play, so that is where all others are made. */
static int in_menu;

static u32 menu_arrow(int key) {
    return key == SDL_SCANCODE_UP ? PC_PAD_UP : key == SDL_SCANCODE_DOWN ? PC_PAD_DOWN : key == SDL_SCANCODE_LEFT ? PC_PAD_LEFT
           : key == SDL_SCANCODE_RIGHT ? PC_PAD_RIGHT : 0;
}

/* A mouse input in the OK row is OK while a prompt or a menu is up. There it is Cross and no more, but in control scheme 1.0 one that has a pad
 * button's row too is that button. In play it is what the other rows say. */
static void check_mouse_ok(int input, u32 want, const char *when) {
    const char *text = text_of(PC_BIND_MOUSE, input);
    u16 pad = (u16)want, up = pad != 0 && !pc_option(PC_OPT_SCHEME) ? pad : PC_PAD_CROSS;
    int text_up, i;

    for (text_up = 0; text_up < 2; text_up++) {
        pc_input_set_screen(text_up ? PC_INPUT_TEXT : PC_INPUT_PLAY);
        put(PC_BIND_MOUSE, input, 1);
        frame();
        CHECK(mask == (text_up ? up : pad), "%s: OK's %s gives %04x with a prompt %d, not %04x", when, text, mask, text_up, text_up ? up : pad);
        if (text_up) {
            CHECK(pc_input_ok_held(), "%s: OK's %s is not OK", when, text);
            CHECK(pc_input_ok_bits() == up, "%s: OK's %s puts %04x into the mask", when, text, pc_input_ok_bits());
        }
        put(PC_BIND_MOUSE, input, 0);
        for (i = 0; i < (input >= WHEEL_UP ? 2 * PC_INPUT_WHEEL_VBLANKS + PC_BIND_WHEEL_QUIET : 1); i++) frame();
        CHECK(mask == 0 && !pc_input_ok_held() && pc_input_ok_bits() == 0, "%s: after OK's %s: mask %04x", when, text, mask);
    }
    pc_input_set_screen(PC_INPUT_PLAY);
}

static void check_input(const Page *page, PcBindColumn column, int input, const char *when) {
    const char *text = text_of(column, input);
    /* SDL calls two keys "Return": the name means the first, and the other one, which cannot be bound, does nothing */
    bool own = pc_bind_input(column, pc_bind_name(column, input)) == input;
    u32 want = 0;
    int row, i;

    if (!testable(column, input)) return;
    for (row = 0; row < pc_bindings_rows(); row++) {
        if (own && shows(page->text[row][column], text)) want |= pc_bindings_bit(row);
    }
    if (in_menu && column == PC_BIND_KEYBOARD && want == 0 && pc_option(PC_OPT_SCHEME)) want = menu_arrow(input);
    pressed_inputs++;
    CHECK(mask == 0 && !pc_input_ok_held(), "%s: before %s: mask %04x ok %d", when, text, mask, pc_input_ok_held());
    if (column == PC_BIND_MOUSE && (want & PC_INPUT_OK_BIT)) {
        check_mouse_ok(input, want, when);
        return;
    }
    put(column, input, 1);
    frame();
    CHECK(mask == (u16)want, "%s: %s gives %04x, the page says %04x", when, text, mask, (u16)want);
    CHECK(!pc_input_ok_held() == !(want & PC_INPUT_OK_BIT), "%s: %s gives ok %d", when, text, pc_input_ok_held());
    CHECK(pc_input_ok_bits() == (want & PC_INPUT_OK_BIT ? (u16)want : 0), "%s: %s: OK puts %04x into the mask", when, text, pc_input_ok_bits());
    put(column, input, 0);
    for (i = 0; i < (input >= WHEEL_UP && column == PC_BIND_MOUSE ? 2 * PC_INPUT_WHEEL_VBLANKS + PC_BIND_WHEEL_QUIET : 1); i++) frame();
    CHECK(mask == 0 && !pc_input_ok_held(), "%s: after %s: mask %04x", when, text, mask);
    CHECK(pc_input_ok_bits() == 0, "%s: after %s: OK still puts %04x", when, text, pc_input_ok_bits());
}

static void check_all(const char *when) {
    Page page;
    int column, input;

    read_page(&page);
    for (column = 0; column < PC_BIND_COLUMNS; column++) {
        for (input = 1; input <= input_count(column); input++) check_input(&page, column, input, when);
    }
}

static int row_named(const char *name) {
    char label[16];
    int row;

    for (row = 0; row < pc_bindings_rows(); row++) {
        pc_bindings_label(row, label, sizeof(label));
        if (SDL_strcasecmp(label, name) == 0) return row;
    }
    printf("FAIL no row %s\n", name);
    exit(1);
}

/* 2.0's right click is L2 and R2 as long as no line gives either another input. A line "right" for L2, from the other scheme, is its default. */
static int right_click_is_both(void) {
    return pc_option(PC_OPT_SCHEME) && !config.mouse[9][0] && (!config.mouse[8][0] || !strcmp(config.mouse[8], "right"));
}

/* confirm and back are at hand without a gamepad; no input is in two rows that may not share */
static void check_rules(const Page *page, const char *when) {
    static const char *const kept[] = {"triangle", "up", "down", "start", "r2"};      /* R2: alone it turns the Options pages */
    int cross = row_named("cross"), ok = row_named("ok"), l2 = row_named("l2"), a, b, column;

    CHECK(page->text[cross][PC_BIND_KEYBOARD][0] || page->text[cross][PC_BIND_MOUSE][0], "%s: nothing confirms", when);
    for (a = 0; a < (int)SDL_arraysize(kept); a++) {    /* a mouse button that is OK too confirms in a menu */
        const char *mouse = page->text[row_named(kept[a])][PC_BIND_MOUSE];
        /* a button L2 has too presses both, which turns no page */
        int with_l2 = row_named(kept[a]) == row_named("r2") && mouse[0] && shows(page->text[l2][PC_BIND_MOUSE], mouse);

        CHECK(page->text[row_named(kept[a])][PC_BIND_KEYBOARD][0] || (mouse[0] && !with_l2 && !shows(page->text[ok][PC_BIND_MOUSE], mouse)),
              "%s: no %s in menus", when, kept[a]);
    }
    for (column = 0; column < PC_BIND_COLUMNS; column++) {
        for (a = 0; a < pc_bindings_rows(); a++) {
            for (b = 0; b < a; b++) {
                if (column == PC_BIND_MOUSE && right_click_is_both() && a == row_named("r2") && b == row_named("l2") &&
                    !strcmp(page->text[a][column], "Right button") && !strcmp(page->text[b][column], "Right button")) continue;
                if (a == ok && (column == PC_BIND_MOUSE || b == cross)) continue;
                CHECK(!page->text[a][column][0] || strcmp(page->text[a][column], page->text[b][column]) != 0, "%s: %s twice", when,
                      page->text[a][column]);
            }
        }
    }
}

static void load(void) {
    char err[512];

    if (pc_user_config_load(paths.config, &config, NULL, err, sizeof(err)) != 0) {
        printf("FAIL load: %s\n", err);
        exit(1);
    }
    pc_bindings_start(&config, paths.config);
}

static void check_reload(const char *when) {
    static Page before, after;
    char err[512];
    int row, column;

    read_page(&before);
    CHECK(pc_bindings_save(err, sizeof(err)) == 0, "%s: %s", when, err);
    load();
    read_page(&after);
    for (row = 0; row < pc_bindings_rows(); row++) {
        for (column = 0; column < PC_BIND_COLUMNS; column++) {
            CHECK(strcmp(before.text[row][column], after.text[row][column]) == 0, "%s: row %d column %d: \"%s\" came back as \"%s\"", when, row,
                  column, before.text[row][column], after.text[row][column]);
        }
    }
}

/* nothing reaches the game or OK */
static void quiet(int frames, const char *when) {
    while (frames-- > 0) {
        frame();
        CHECK(mask == 0 && !pc_input_ok_held() && !pc_input_ok_pressed(), "%s: mask %04x ok %d reaches the game", when, mask, pc_input_ok_held());
    }
}

static PcBindingsState wait_state(PcBindingsState wanted, int frames) {
    PcBindingsState now = pc_bindings_pass();

    while (now != wanted && frames-- > 0) {
        quiet(1, "waiting");
        now = pc_bindings_pass();
    }
    return now;
}

static bool same_page(const Page *a, const Page *b) {
    return memcmp(a, b, sizeof(*a)) == 0;
}

static int random_input(PcBindColumn column) {
    static const SDL_Scancode keys[] = {SDL_SCANCODE_Z, SDL_SCANCODE_X, SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER,
                                        SDL_SCANCODE_SPACE, SDL_SCANCODE_K, SDL_SCANCODE_F11, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_COMMA};

    if (column == PC_BIND_KEYBOARD && rnd(4)) return keys[rnd(SDL_arraysize(keys))];
    if (column == PC_BIND_MOUSE && rnd(3)) return 1 + (int)rnd(5);
    return 1 + (int)rnd((uint32_t)input_count(column));
}

static void random_change(int row, PcBindColumn column) {
    static Page before, after;
    PcBindColumn held_column = rnd(PC_BIND_COLUMNS), other_column = rnd(PC_BIND_COLUMNS);
    int held = rnd(3) ? 0 : random_input(held_column), input = random_input(column), event = (int)rnd(12), second = 0;
    char text[48], had[48];
    PcBindingsState now;

    if (held_column == PC_BIND_KEYBOARD && (held == SDL_SCANCODE_F11 || held == SDL_SCANCODE_ESCAPE)) held = 0;
    if (held_column == PC_BIND_MOUSE && held >= WHEEL_UP) held = 0;
    if (held) {
        put(held_column, held, 1);
        frame();
    }
    read_page(&before);
    if (pc_bindings_change(row, column) != 0) {
        CHECK(column == PC_BIND_GAMEPAD && stick == NULL, "change refused: %s", pc_bindings_message());
        refusals++;
        put(held_column, held, 0);
        frame();
        return;
    }
    captures++;
    if (held && !(held_column == PC_BIND_GAMEPAD && stick == NULL)) {
        CHECK(wait_state(PC_BINDINGS_LISTENING, 5) == PC_BINDINGS_LET_GO, "listens with an input held");
        put(held_column, held, 0);
    }
    CHECK(wait_state(PC_BINDINGS_LISTENING, 5) == PC_BINDINGS_LISTENING, "does not listen: %s", pc_bindings_message());
    if (event == 0) {                                     /* the wait ends */
        CHECK(wait_state(PC_BINDINGS_IDLE, PC_CAPTURE_VBLANKS - 10) == PC_BINDINGS_LISTENING, "gave up too early");
        CHECK(wait_state(PC_BINDINGS_IDLE, 20) == PC_BINDINGS_IDLE, "still waits");
    } else if (event == 1) {                              /* the focus goes, with a key down that comes up elsewhere */
        push_focus(0);
        quiet(2, "no focus");
        CHECK(pc_bindings_pass() == PC_BINDINGS_IDLE, "waits without the focus");
        push_focus(1);
        quiet(1, "focus back");
    } else if (event == 2 && column == PC_BIND_GAMEPAD) { /* unplugged */
        plug(0);
        quiet(2, "unplugged");
        CHECK(pc_bindings_pass() == PC_BINDINGS_IDLE, "waits for a gamepad that is gone");
        plug(1);
    } else if (event == 3) {
        pc_bindings_cancel();
        quiet(1, "cancelled");
    }
    if (event <= 1 || event == 3 || (event == 2 && column == PC_BIND_GAMEPAD)) {
        read_page(&after);
        CHECK(same_page(&before, &after), "a change given up changed the page");
        return;
    }
    if (event == 4) {                                     /* two inputs in one frame: the first one counts */
        second = random_input(other_column);
        /* two of one gamepad have no order */
        if ((other_column == PC_BIND_GAMEPAD && (column == PC_BIND_GAMEPAD || stick == NULL)) || (other_column == column && second == input)) second = 0;
        if (other_column == PC_BIND_KEYBOARD && second == SDL_SCANCODE_ESCAPE) second = 0;
    }
    strcpy(text, text_of(column, input));
    strcpy(had, before.text[row][column]);
    put(column, input, 1);
    if (second) put(other_column, second, 1);
    quiet(1, "the press");
    now = pc_bindings_pass();
    CHECK(now == PC_BINDINGS_IDLE || now == PC_BINDINGS_CONFLICT, "%s not taken: state %d", text, now);
    if (column == PC_BIND_KEYBOARD && input != SDL_SCANCODE_ESCAPE) push_key(input, 1, 1);
    quiet(3, "the press is held");                        /* also with the change in force */
    put(column, input, 0);
    if (second) put(other_column, second, 0);
    quiet(release_frames(column, input), "the release");
    if (second) quiet(release_frames(other_column, second), "the second release");
    if (now == PC_BINDINGS_CONFLICT) {
        int swap = (int)rnd(3), other, owner = -1;
        char label[16], expected[96];

        conflicts++;
        read_page(&after);
        CHECK(same_page(&before, &after), "changed before the answer");
        for (other = 0; other < pc_bindings_rows(); other++) {
            if (other == row || !shows(before.text[other][column], text)) continue;
            pc_bindings_label(other, label, sizeof(label));
            snprintf(expected, sizeof(expected), "Already used by %s.", label);
            if (strcmp(expected, pc_bindings_message()) == 0) owner = other;
        }
        CHECK(owner >= 0, "%s: \"%s\" names no row that shows it", text, pc_bindings_message());
        pc_bindings_answer(swap);
        read_page(&after);
        if (!swap) {
            CHECK(same_page(&before, &after), "changed after a no");
        } else if (owner >= 0) {
            swaps++;
            CHECK(shows(after.text[row][column], text), "%s swapped in, the cell shows %s", text, after.text[row][column]);
            CHECK(!shows(after.text[owner][column], text), "%s is still in the other row", text);
            CHECK(had[0] == 0 || strstr(had, ", ") != NULL || strcmp(after.text[owner][column], had) == 0, "the other row shows %s, not %s",
                  after.text[owner][column], had);
        }
    } else {
        read_page(&after);
        if (pc_bindings_message()[0]) {
            refusals++;
            CHECK(same_page(&before, &after), "refused and changed: %s", pc_bindings_message());
        } else {
            CHECK(shows(after.text[row][column], text), "%s taken, the cell shows \"%s\"", text, after.text[row][column]);
        }
    }
}

static void random_run(uint32_t seed, int steps) {
    char when[64];
    int step;

    rng = seed * 2654435761u + 1;
    for (step = 0; step < steps; step++) {
        static Page page, after;
        int row = (int)rnd((uint32_t)pc_bindings_rows()), n;
        PcBindColumn column = rnd(PC_BIND_COLUMNS);
        PcBindingCell cell;

        snprintf(when, sizeof(when), "seed %u step %d", seed, step);
        switch (rnd(12)) {
        case 0:
        case 1:
            if (pc_bindings_clear(row, column) == 0) {
                pc_bindings_cell(row, column, &cell);
                CHECK(cell.text[0] == 0 || cell.follows, "%s: cleared, shows %s", when, cell.text);
            } else {
                refusals++;
                CHECK(pc_bindings_message()[0] != 0, "%s: refused without a word", when);
            }
            break;
        case 2:
        case 3:
            if (pc_bindings_reset(row, column) == 0) {
                if (pc_bindings_pass() == PC_BINDINGS_CONFLICT) pc_bindings_answer(1);
                pc_bindings_cell(row, column, &cell);
                CHECK(shows(cell.normal, cell.text) || strcmp(cell.normal, cell.text) == 0 || (column == PC_BIND_MOUSE && cell.is_default),
                      "%s: reset, shows %s, default %s", when, cell.text, cell.normal);
            } else {
                refusals++;
                CHECK(pc_bindings_message()[0] != 0, "%s: refused without a word", when);
            }
            break;
        case 4:
            if (rnd(4) == 0) pc_bindings_reset_all();
            break;
        case 5:
            plug(stick == NULL);
            break;
        case 6:    /* the control scheme changes: the mouse's defaults with it */
            pc_option_set(PC_OPT_SCHEME, (int)rnd(2));
            pc_bindings_refresh();
            break;
        case 7:
            check_reload(when);
            break;
        default:
            random_change(row, column);
            break;
        }
        frame();
        read_page(&page);
        check_rules(&page, when);
        for (n = 0; n < 12; n++) {
            PcBindColumn c = rnd(PC_BIND_COLUMNS);
            check_input(&page, c, random_input(c), when);
        }
        if (step % 25 == 24) check_all(when);
        read_page(&after);
        CHECK(same_page(&page, &after), "%s: pressing changed the page", when);
    }
    check_all("the end");
    check_reload("the end");
    CHECK(captures > (unsigned long)steps / 5 && conflicts > 0 && swaps > 0 && refusals > 0, "captures %lu conflicts %lu swaps %lu refusals %lu",
          captures, conflicts, swaps, refusals);
}

/* --- chosen cases --- */

static void bind(const char *row, PcBindColumn column, int input) {
    pc_bindings_change(row_named(row), column);
    wait_state(PC_BINDINGS_LISTENING, 5);
    put(column, input, 1);
    quiet(1, "bind");
    pc_bindings_pass();
    put(column, input, 0);
    quiet(release_frames(column, input), "bind");
}

static const char *cell_text(const char *row, PcBindColumn column) {
    static PcBindingCell cell;

    pc_bindings_cell(row_named(row), column, &cell);
    return cell.text;
}

#define SAYS(text) CHECK(strcmp(pc_bindings_message(), text) == 0, "says \"%s\"", pc_bindings_message())
#define SHOWS(row, column, text) CHECK(strcmp(cell_text(row, column), text) == 0, "shows \"%s\"", cell_text(row, column))

/* R2 alone turns the Options screen to every page: it keeps a key or a mouse button of its own, as Start does. L2 may lose everything.
 * In scheme 2.0 the right click R2 has with L2 presses both, which turns nothing: it is not R2's own. */
static void select_scheme(int modern);

static void r2_keeps_an_input(void) {
    static Page before, after;
    static PcUserConfig saved;
    int r2 = row_named("r2"), l2 = row_named("l2"), modern;

    for (modern = 0; modern <= 1; modern++) {
        pc_bindings_reset_all();
        select_scheme(modern);      /* fails when the scheme is not in force: an option set and not applied left 2.0 out of this test */
        if (modern) SHOWS("r2", PC_BIND_MOUSE, "Right button");
        CHECK(pc_bindings_clear(l2, PC_BIND_KEYBOARD) == 0, "scheme %d: L2's key cannot be cleared: %s", modern, pc_bindings_message());
        read_page(&before);
        saved = config;
        /* a clear */
        CHECK(pc_bindings_clear(r2, PC_BIND_KEYBOARD) != 0, "scheme %d: R2 lost its only key by a clear", modern);
        SAYS("R2 must keep a key or mouse button of its own.");
        /* a swap: L3 has no key to give back. In 1.0 R2 would have nothing at all, in 2.0 the right click with L2 */
        bind("l3", PC_BIND_KEYBOARD, SDL_SCANCODE_2);
        CHECK(pc_bindings_pass() == PC_BINDINGS_IDLE, "scheme %d: R2 lost its only key by a swap", modern);
        SAYS(modern ? "R2 must keep a key or mouse button of its own." : "Used by R2, which has no other. Change R2 first.");
        pc_bindings_cancel();
        read_page(&after);
        CHECK(same_page(&before, &after) && !memcmp(&saved, &config, sizeof(saved)), "scheme %d: a refused edit of R2 changed something", modern);
        /* a key given to another row that has one: R2 gets that row's */
        bind("l1", PC_BIND_KEYBOARD, SDL_SCANCODE_2);
        SAYS("Already used by R2.");
        pc_bindings_answer(1);
        SHOWS("r2", PC_BIND_KEYBOARD, modern ? "3" : "Q");
        /* a mouse button of its own: then the key may go; a button that is OK's too is not enough, nor one given to OK later.
         * In 2.0 the left button is Square's as well, which would ask about a swap: Square lets it go first */
        if (modern) CHECK(pc_bindings_clear(row_named("square"), PC_BIND_MOUSE) == 0, "Square's left button cannot be cleared: %s", pc_bindings_message());
        bind("r2", PC_BIND_MOUSE, SDL_BUTTON_LEFT);
        SHOWS("r2", PC_BIND_MOUSE, "Left button");
        CHECK(pc_bindings_clear(r2, PC_BIND_KEYBOARD) != 0, "scheme %d: R2 is left on OK's button alone", modern);
        SAYS("R2 must keep a key or mouse button of its own.");
        bind("r2", PC_BIND_MOUSE, SDL_BUTTON_X1);
        SHOWS("r2", PC_BIND_MOUSE, "Side button 1");
        CHECK(pc_bindings_clear(r2, PC_BIND_KEYBOARD) == 0, "scheme %d: R2 with a mouse button of its own: %s", modern, pc_bindings_message());
        bind("ok", PC_BIND_MOUSE, SDL_BUTTON_X1);
        SAYS("R2 must keep a key or mouse button of its own.");
        CHECK(pc_bindings_clear(r2, PC_BIND_MOUSE) != 0, "scheme %d: R2 lost its only mouse button", modern);
        SAYS("R2 must keep a key or mouse button of its own.");
        put(PC_BIND_MOUSE, SDL_BUTTON_X1, 1);
        frame();
        CHECK(mask == PC_PAD_R2, "scheme %d: R2's own mouse button gives %04x", modern, mask);
        put(PC_BIND_MOUSE, SDL_BUTTON_X1, 0);
        frame();
        check_all(modern ? "R2 on the mouse, scheme 2.0" : "R2 on the mouse");
        check_reload(modern ? "R2 on the mouse, scheme 2.0" : "R2 on the mouse");
        if (modern) {
            /* back to the right click with L2: that is no input of R2's own */
            CHECK(pc_bindings_reset(l2, PC_BIND_MOUSE) == 0, "L2's mouse cell: %s", pc_bindings_message());
            read_page(&before);
            bind("r2", PC_BIND_MOUSE, SDL_BUTTON_RIGHT);
            read_page(&after);
            CHECK(same_page(&before, &after), "R2 without a key went back to the right click it has with L2");
            SAYS("R2 must keep a key or mouse button of its own.");
            put(PC_BIND_MOUSE, SDL_BUTTON_RIGHT, 1);
            frame();
            CHECK(mask == PC_PAD_L2, "L2's right click gives %04x while R2 has a button of its own", mask);
            put(PC_BIND_MOUSE, SDL_BUTTON_RIGHT, 0);
            frame();
        }
    }
    pc_bindings_reset_all();
    select_scheme(0);
    printf("R2 keeps an input: schemes %d failures %d\n", modern, failures);
}

static void cases(void) {
    PcBindingCell cell;
    int i, quit;

    CHECK(pc_bindings_rows() == PC_USER_BUTTONS + 1 && pc_bind_row(PC_USER_BUTTONS + 1) == 0, "the model has no place for a new row");
    for (i = 0; i < pc_bindings_rows(); i++) {    /* every row has a place in both of the layer's tables */
        CHECK(pc_bind_apply(PC_BIND_GAMEPAD, pc_bindings_bit(i), "") == 0 && pc_bind_apply(PC_BIND_MOUSE, pc_bindings_bit(i), "") == 0, "row %d", i);
    }
    SHOWS("start", PC_BIND_KEYBOARD, "Return, Keypad Enter");
    SHOWS("ok", PC_BIND_KEYBOARD, "Z");
    SHOWS("ok", PC_BIND_MOUSE, "Left button");
    SHOWS("square", PC_BIND_MOUSE, "");
    check_all("defaults");

    pc_option_set(PC_OPT_SCHEME, 1);    /* the row is not in this build unless compiled with every feature */
    pc_bindings_refresh();
    if (pc_option(PC_OPT_SCHEME)) {
        SHOWS("square", PC_BIND_MOUSE, "Left button");
        SHOWS("l2", PC_BIND_MOUSE, "Right button");
        SHOWS("ok", PC_BIND_MOUSE, "Left button");
        check_all("scheme 2.0");
    }
    pc_option_set(PC_OPT_SCHEME, 0);
    pc_bindings_refresh();
    SHOWS("l2", PC_BIND_MOUSE, "");

    /* the program's own keys: refused, and they do not act */
    bind("cross", PC_BIND_KEYBOARD, SDL_SCANCODE_F11);
    SAYS("This key turns full screen on and off.");
    bind("cross", PC_BIND_KEYBOARD, SDL_SCANCODE_ESCAPE);
    SAYS("Nothing changed.");
    CHECK(pc_video_pump(video) == 0, "Escape closed the game");
    SHOWS("cross", PC_BIND_KEYBOARD, "Z");

    /* Escape held on after giving up: its repeats do not close the game either */
    pc_bindings_change(row_named("cross"), PC_BIND_KEYBOARD);
    push_key(SDL_SCANCODE_ESCAPE, 1, 0);
    quiet(1, "Escape");
    pc_bindings_pass();
    push_key(SDL_SCANCODE_ESCAPE, 1, 1);
    CHECK(pc_video_pump(video) == 0, "Escape's repeat closed the game");
    push_key(SDL_SCANCODE_ESCAPE, 0, 0);
    quiet(1, "Escape");

    /* a swap */
    bind("cross", PC_BIND_KEYBOARD, SDL_SCANCODE_X);
    SAYS("Already used by Circle.");
    pc_bindings_answer(1);
    SHOWS("cross", PC_BIND_KEYBOARD, "X");
    SHOWS("circle", PC_BIND_KEYBOARD, "Z");
    SHOWS("ok", PC_BIND_KEYBOARD, "X");
    pc_bindings_reset_all();

    /* a Guide button pressed twice within SDL's quarter second is taken all the same */
    put(PC_BIND_GAMEPAD, SDL_GAMEPAD_BUTTON_GUIDE + 1, 1);
    frame();
    put(PC_BIND_GAMEPAD, SDL_GAMEPAD_BUTTON_GUIDE + 1, 0);
    frame();
    bind("cross", PC_BIND_GAMEPAD, SDL_GAMEPAD_BUTTON_GUIDE + 1);
    SHOWS("cross", PC_BIND_GAMEPAD, "Guide");
    SHOWS("ok", PC_BIND_GAMEPAD, "Guide");
    pc_bindings_cell(row_named("ok"), PC_BIND_GAMEPAD, &cell);
    CHECK(strcmp(cell.normal, "Guide") == 0, "OK's default shows %s", cell.normal);
    pc_bindings_reset_all();

    /* one of START's two keys goes, the other stays */
    bind("l3", PC_BIND_KEYBOARD, SDL_SCANCODE_RETURN);
    SAYS("Already used by Start.");
    pc_bindings_answer(1);
    SHOWS("start", PC_BIND_KEYBOARD, "Keypad Enter");
    pc_bindings_reset_all();

    /* a row that would be left with nothing */
    bind("l3", PC_BIND_KEYBOARD, SDL_SCANCODE_Q);
    SAYS("Used by L1, which has no other. Change L1 first.");
    CHECK(pc_bindings_clear(row_named("cross"), PC_BIND_KEYBOARD) != 0, "cleared the only confirm");
    SAYS("Cross must keep a key or mouse button of its own.");
    CHECK(pc_bindings_clear(row_named("triangle"), PC_BIND_KEYBOARD) != 0, "cleared the only back");
    SAYS("Triangle must keep a key or mouse button of its own.");
    CHECK(pc_bindings_clear(row_named("down"), PC_BIND_KEYBOARD) != 0, "cleared the only way down");
    SAYS("Down must keep a key or mouse button of its own.");
    CHECK(pc_bindings_clear(row_named("start"), PC_BIND_KEYBOARD) != 0, "cleared the only way into the menus");
    SAYS("Start must keep a key or mouse button of its own.");
    bind("triangle", PC_BIND_MOUSE, SDL_BUTTON_LEFT);
    SHOWS("triangle", PC_BIND_MOUSE, "Left button");
    CHECK(pc_bindings_clear(row_named("triangle"), PC_BIND_KEYBOARD) != 0, "back is left on OK's button alone");
    bind("triangle", PC_BIND_MOUSE, SDL_BUTTON_X1);
    CHECK(pc_bindings_clear(row_named("triangle"), PC_BIND_KEYBOARD) == 0, "%s", pc_bindings_message());
    bind("ok", PC_BIND_MOUSE, SDL_BUTTON_X1);
    SAYS("Triangle must keep a key or mouse button of its own.");
    pc_bindings_reset_all();
    r2_keeps_an_input();

    /* the rest of a flick of the wheel is nobody's; after a rest the wheel is Cross */
    pc_bindings_change(row_named("cross"), PC_BIND_MOUSE);
    CHECK(wait_state(PC_BINDINGS_LISTENING, 5) == PC_BINDINGS_LISTENING, "does not listen");
    for (i = 0; i < 6; i++) {
        put(PC_BIND_MOUSE, WHEEL_UP, 1);
        quiet(4, "a flick");
        pc_bindings_pass();
    }
    SHOWS("cross", PC_BIND_MOUSE, "Wheel up");
    quiet(PC_BIND_WHEEL_QUIET + 2, "the wheel rests");
    put(PC_BIND_MOUSE, WHEEL_UP, 1);
    frame();
    CHECK(mask == PC_PAD_CROSS, "the wheel gives %04x", mask);
    for (i = 0; i < PC_BIND_WHEEL_QUIET + 2 * PC_INPUT_WHEEL_VBLANKS; i++) frame();
    pc_bindings_reset_all();
    bind("cross", PC_BIND_MOUSE, SDL_BUTTON_MIDDLE);
    SHOWS("ok", PC_BIND_MOUSE, "Left button, Middle button");
    CHECK(pc_bindings_clear(row_named("cross"), PC_BIND_KEYBOARD) == 0, "%s", pc_bindings_message());
    CHECK(pc_bindings_clear(row_named("cross"), PC_BIND_MOUSE) != 0, "cleared the last confirm");
    check_all("cross on the mouse");
    check_reload("cross on the mouse");
    pc_bindings_reset_all();

    /* a held button of another device does not reach the game, and is let go at the change */
    put(PC_BIND_GAMEPAD, SDL_GAMEPAD_BUTTON_SOUTH + 1, 1);
    frame();
    CHECK(mask == PC_PAD_CROSS, "mask %04x", mask);
    CHECK(pc_bindings_clear(row_named("l1"), PC_BIND_GAMEPAD) == 0, "%s", pc_bindings_message());
    quiet(3, "held across a change");
    put(PC_BIND_GAMEPAD, SDL_GAMEPAD_BUTTON_SOUTH + 1, 0);
    quiet(1, "let go");
    put(PC_BIND_GAMEPAD, SDL_GAMEPAD_BUTTON_SOUTH + 1, 1);
    frame();
    CHECK(mask == PC_PAD_CROSS, "pressed anew: mask %04x", mask);
    put(PC_BIND_GAMEPAD, SDL_GAMEPAD_BUTTON_SOUTH + 1, 0);
    frame();
    plug(0);
    CHECK(pc_bindings_change(0, PC_BIND_GAMEPAD) != 0, "waits for no gamepad");
    SAYS("No controller is connected.");

    /* Outside capture Escape requests the menu. */
    push_key(SDL_SCANCODE_ESCAPE, 1, 0);
    quit = pc_video_pump(video);
    CHECK(quit == 0 && pc_video_escape(video), "Escape did not request the menu");
}

/* Every input that can be bound comes back from the file as itself, by the names the launcher writes. */
static void names(void) {
    int column, input, n[PC_BIND_COLUMNS] = {0};
    char err[512];

    for (column = 0; column < PC_BIND_COLUMNS; column++) {
        for (input = 1; input <= input_count(column); input++) {
            const char *name = pc_bind_name(column, input), *launcher;
            char *kept = column == PC_BIND_KEYBOARD ? config.keyboard[9] : column == PC_BIND_MOUSE ? config.mouse[9] : config.gamepad[9];

            if (pc_bind_refused(column, input) != NULL) continue;
            n[column]++;
            launcher = column == PC_BIND_KEYBOARD ? SDL_GetScancodeName(input) : column == PC_BIND_MOUSE ? name :
                       input == TRIGGER + 1 ? "left_trigger" : input == TRIGGER + 2 ? "right_trigger" : SDL_GetGamepadStringForButton(input - 1);
            CHECK(strcmp(name, launcher) == 0, "%s, the launcher writes %s", name, launcher);
            strcpy(kept, launcher);
            CHECK(pc_user_config_save(paths.config, &config, err, sizeof(err)) == 0, "%s", err);
            CHECK(pc_user_config_load(paths.config, &config, NULL, err, sizeof(err)) == 0, "%s", err);
            CHECK(strcmp(kept, launcher) == 0 && pc_bind_input(column, kept) == input, "%s came back as %s", launcher, kept);
        }
        config.keyboard[9][0] = config.gamepad[9][0] = config.mouse[9][0] = 0;
    }
    printf("names keyboard %d mouse %d gamepad %d\n", n[0], n[1], n[2]);
}

/* The bytes of a run without a change: the caller compares two of these. */
static void twin(uint32_t seed, int passes) {
    int held[PC_BIND_COLUMNS][4] = {{0}}, i;

    rng = seed * 2654435761u + 1;
    for (i = 0; i < passes; i++) {
        PcBindColumn column = rnd(PC_BIND_COLUMNS);
        int *slot = &held[column][rnd(4)];

        if (rnd(200) == 0) {
            push_focus(0);
            memset(held[PC_BIND_KEYBOARD], 0, sizeof(held[0]));
            memset(held[PC_BIND_MOUSE], 0, sizeof(held[0]));
            frame();
            push_focus(1);
        } else if (*slot) {
            put(column, *slot, 0);
            *slot = 0;
        } else {
            *slot = random_input(column);
            if (column == PC_BIND_KEYBOARD && (*slot == SDL_SCANCODE_ESCAPE || *slot == SDL_SCANCODE_F11)) *slot = SDL_SCANCODE_A;
            put(column, *slot, 1);
        }
        if (rnd(50) == 0) pc_input_set_screen(rnd(3));
        frame();
        printf("pass %d %04x %d %d\n", i, mask, pc_input_ok_held(), pc_input_ok_pressed());
    }
}

static void load_file(const char *path) {
    char err[512];

    if (pc_user_config_load(path, &config, NULL, err, sizeof(err)) != 0) {
        printf("FAIL load %s: %s\n", path, err);
        exit(1);
    }
    pc_option_set(PC_OPT_SCHEME, pc_option_read(PC_OPT_SCHEME, config.options[PC_OPT_SCHEME]));
    pc_option_moment(PC_OPTION_ON_CLOSE);
    pc_input_scheme(pc_option(PC_OPT_SCHEME));
}

static const char *settings_name(PcBindColumn column, int input) {
    if (column == PC_BIND_KEYBOARD) return SDL_GetScancodeName((SDL_Scancode)input);
    if (input > TRIGGER) return input == TRIGGER + 1 ? "left_trigger" : "right_trigger";
    return SDL_GetGamepadStringForButton((SDL_GamepadButton)(input - 1));
}

typedef struct {
    char text[2][PC_USER_BUTTONS][256];    /* keyboard, gamepad: the inputs that press the button */
} Pressed;

static void press_all(Pressed *pressed) {
    static const PcBindColumn columns[] = {PC_BIND_KEYBOARD, PC_BIND_GAMEPAD};
    int c, input, button;

    memset(pressed, 0, sizeof(*pressed));
    for (c = 0; c < 2; c++) {
        for (input = 1; input <= input_count(columns[c]); input++) {
            const char *name = settings_name(columns[c], input);

            if (name == NULL || *name == 0 || (c == 0 && (input == SDL_SCANCODE_ESCAPE || input == SDL_SCANCODE_F11))) continue;
            put(columns[c], input, 1);
            frame();
            for (button = 0; button < PC_USER_BUTTONS; button++) {
                char *text = pressed->text[c][button];
                size_t used = strlen(text);

                if (mask & (1u << button)) snprintf(text + used, sizeof(pressed->text[c][button]) - used, "%s%s", used ? ", " : "", name);
            }
            put(columns[c], input, 0);
            frame();
            CHECK(mask == 0, "after %s: mask %04x", name, mask);
        }
        for (button = 0; button < PC_USER_BUTTONS; button++) {
            if (pressed->text[c][button][0] == 0) strcpy(pressed->text[c][button], "None");
        }
    }
}

static void press(int count, char **files) {
    static const char *const heads[] = {"keyboard", "gamepad"};
    static Pressed pressed;
    int i, c, button;

    pc_option_player_start(1);  /* as the launcher whose labels are compared: a file that names no scheme has 2.0 */
    for (i = 0; i < count; i++) {
        load_file(files[i]);
        pc_bindings_start(&config, files[i]);
        press_all(&pressed);
        printf("FILE %s\n", files[i]);
        for (c = 0; c < 2; c++) {
            for (button = 0; button < PC_USER_BUTTONS; button++) printf("%s.%s=%s\n", heads[c], pc_user_button_name(button), pressed.text[c][button]);
        }
    }
}

/* The table by its texts, OK and the mouse too, with "the default" told from the same input chosen. */
typedef struct {
    Page page;
    char is_default[PC_USER_BUTTONS + 1][PC_BIND_COLUMNS];
} Shown;

static void read_shown(Shown *shown) {
    PcBindingCell cell;
    int row, column;

    memset(shown, 0, sizeof(*shown));
    for (row = 0; row < pc_bindings_rows(); row++) {
        for (column = 0; column < PC_BIND_COLUMNS; column++) {
            pc_bindings_cell(row, column, &cell);
            strcpy(shown->page.text[row][column], cell.text);
            shown->is_default[row][column] = (char)cell.is_default;
        }
    }
}

static char *line_of(PcUserConfig *settings, int row, int column) {
    u32 bit = pc_bindings_bit(row);
    int button = 0;

    if (bit == PC_INPUT_OK_BIT) return column == PC_BIND_KEYBOARD ? settings->keyboard_ok : column == PC_BIND_MOUSE ? settings->mouse_ok : settings->gamepad_ok;
    while (bit != 1u << button) button++;
    return column == PC_BIND_KEYBOARD ? settings->keyboard[button] : column == PC_BIND_MOUSE ? settings->mouse[button] : settings->gamepad[button];
}

static unsigned long kept_lines, needed_lines;

/* One change by the player: the settings and what is shown before and after it, and the cells the player touched. */
typedef struct {
    PcUserConfig old, saved;
    Shown before, after;
    char touched[PC_USER_BUTTONS + 1][PC_BIND_COLUMNS];
} Change;

static Change changes[4];
static int change_count;

static Change *change_begin(void) {
    Change *change = &changes[change_count++];

    memset(change, 0, sizeof(*change));
    change->old = config;
    read_shown(&change->before);
    return change;
}

static void change_end(Change *change) {
    change->saved = config;
    read_shown(&change->after);
}

/* A change writes nothing the player did not touch: a line that differs belongs to a cell that was touched or shows something else now, unless
 * the file without the other lines' changes would not give what the player sees. Loads other settings into the model. */
static void check_lines(Change *change, const char *when) {
    static PcUserConfig least;
    static Shown then;
    int row, column, others = 0;

    least = change->old;
    for (row = 0; row < pc_bindings_rows(); row++) {
        for (column = 0; column < PC_BIND_COLUMNS; column++) {
            int same = strcmp(change->before.page.text[row][column], change->after.page.text[row][column]) == 0 &&
                       change->before.is_default[row][column] == change->after.is_default[row][column];

            if (!same || change->touched[row][column]) strcpy(line_of(&least, row, column), line_of(&change->saved, row, column));
            else if (strcmp(line_of(&change->old, row, column), line_of(&change->saved, row, column)) != 0) others++;
            else if (*line_of(&change->old, row, column)) kept_lines++;
        }
    }
    if (others == 0) return;
    needed_lines += (unsigned long)others;
    pc_bindings_open(&least);
    read_shown(&then);
    CHECK(memcmp(&change->after, &then, sizeof(then)) != 0, "%s: %d lines nobody touched changed without a need", when, others);
}

static void launcher_changes(const char *when) {
    int n = 1 + (int)rnd(4), row, button, gamepad;

    while (n-- > 0) {
        Change *change = change_begin();
        int input, refused;
        char had[256];

        button = (int)rnd(PC_USER_BUTTONS);
        gamepad = (int)rnd(2);
        row = 0;
        while (pc_bindings_bit(row) != 1u << button) row++;
        strcpy(had, pc_bindings_shown(button, gamepad));
        switch (rnd(8)) {
        case 0:
            pc_bindings_put_back_all();
            for (row = 0; row < pc_bindings_rows(); row++) change->touched[row][PC_BIND_KEYBOARD] = change->touched[row][PC_BIND_GAMEPAD] = 1;
            for (row = 0; row < PC_USER_BUTTONS; row++) {
                CHECK(config.keyboard[row][0] == 0 && config.gamepad[row][0] == 0, "%s: a line is left after Reset all", when);
            }
            break;
        case 1:
        case 2:
            refused = pc_bindings_put_back(button, gamepad);
            change->touched[row][gamepad ? PC_BIND_GAMEPAD : PC_BIND_KEYBOARD] |= !refused;
            CHECK(!refused || (pc_bindings_message()[0] && memcmp(&change->old, &config, sizeof(config)) == 0), "%s: refused, and changed", when);
            break;
        default:
            input = random_input(gamepad ? PC_BIND_GAMEPAD : PC_BIND_KEYBOARD);
            refused = pc_bindings_take(button, gamepad, input);
            change->touched[row][gamepad ? PC_BIND_GAMEPAD : PC_BIND_KEYBOARD] |= !refused;
            if (refused) {
                CHECK(pc_bindings_message()[0] && memcmp(&change->old, &config, sizeof(config)) == 0, "%s: refused, and changed", when);
                CHECK(strcmp(had, pc_bindings_shown(button, gamepad)) == 0, "%s: refused, and shows another input", when);
                refusals++;
            } else {
                const char *name = settings_name(gamepad ? PC_BIND_GAMEPAD : PC_BIND_KEYBOARD, input);

                CHECK(shows(pc_bindings_shown(button, gamepad), name), "%s: given %s, shows %s", when, name, pc_bindings_shown(button, gamepad));
                captures++;
                swaps += pc_bindings_message()[0] != 0;
            }
            break;
        }
        change_end(change);
    }
}

static void page_changes(void) {
    int n = 1 + (int)rnd(3);

    while (n-- > 0) {
        Change *change = change_begin();
        int row = (int)rnd((uint32_t)pc_bindings_rows()), done, input, left;
        PcBindColumn column = rnd(PC_BIND_COLUMNS);

        switch (rnd(4)) {
        case 0:
            done = pc_bindings_clear(row, column) == 0;
            break;
        case 1:
            done = pc_bindings_reset(row, column) == 0;
            if (pc_bindings_pass() == PC_BINDINGS_CONFLICT) pc_bindings_answer(1);
            break;
        default:
            pc_bindings_change(row, column);
            wait_state(PC_BINDINGS_LISTENING, 5);
            input = random_input(column);
            put(column, input, 1);
            frame();
            if (pc_bindings_pass() == PC_BINDINGS_CONFLICT) pc_bindings_answer(1);
            put(column, input, 0);
            for (left = release_frames(column, input) + 1; left > 0; left--) frame();
            done = pc_bindings_message()[0] == 0;
            break;
        }
        change->touched[row][column] = (char)done;
        change_end(change);
    }
}

/* Launcher, game, page, launcher: at each change of place the other one shows the same, and the inputs do it. */
static void edits(uint32_t seed, int count, char **files) {
    static Shown before, after;
    static Pressed pressed;
    char err[512], when[512];
    int i, turn, button, c;

    rng = seed * 2654435761u + 1;
    for (i = 0; i < count; i++) {
        for (turn = 0; turn < 3; turn++) {
            snprintf(when, sizeof(when), "%s turn %d", files[i], turn);
            change_count = 0;
            load_file(files[i]);
            if (turn != 1) pc_bindings_open(&config);
            else pc_bindings_start(&config, files[i]);
            read_shown(&before);
            if (turn == 2) CHECK(memcmp(&before, &after, sizeof(before)) == 0, "%s: the launcher shows something else than the page left", when);
            if (turn != 1) launcher_changes(when);
            else page_changes();
            read_shown(&after);
            CHECK((turn != 1 ? pc_user_config_save(files[i], &config, err, sizeof(err)) : pc_bindings_save(err, sizeof(err))) == 0, "%s: %s", when, err);
            for (c = 0; c < 2; c++) {
                for (button = 0; button < PC_USER_BUTTONS; button++) strcpy(pressed.text[c][button], pc_bindings_shown(button, c));
            }
            while (change_count > 0) check_lines(&changes[--change_count], when);
            load_file(files[i]);
            pc_bindings_start(&config, files[i]);
            read_shown(&before);
            CHECK(memcmp(&before, &after, sizeof(before)) == 0, "%s: the saved file gives something else", when);
            if (i % 10 == 0) {
                static Pressed live;

                press_all(&live);
                for (c = 0; c < 2; c++) {
                    for (button = 0; button < PC_USER_BUTTONS; button++) {
                        CHECK(strcmp(live.text[c][button], pressed.text[c][button]) == 0, "%s: %s: shown %s, pressed by %s", when,
                              pc_user_button_name(button), pressed.text[c][button], live.text[c][button]);
                    }
                }
            }
        }
    }
    CHECK(kept_lines > 0 && needed_lines > 0 && captures > 0 && swaps > 0 && refusals > 0, "a case never came up");
    printf("lines kept=%lu needed=%lu\n", kept_lines, needed_lines);
}

static void select_scheme(int modern) {
    CHECK(pc_option_set(PC_OPT_SCHEME, modern) == 0, "cannot set scheme");
    pc_option_moment(PC_OPTION_ON_CLOSE);
    CHECK(pc_option(PC_OPT_SCHEME) == modern, "scheme %d not applied", modern);
    pc_input_scheme(modern);
    pc_bindings_refresh();
    frame();
}

static void scheme_pass(const char *when) {
    static Page page;
    u32 bits = 0;
    read_page(&page);
    for (int row = 0; row < pc_bindings_rows(); row++) bits |= pc_bindings_bit(row);
    CHECK(bits == 0x1ffff && pc_bindings_rows() == 17, "%s: incomplete rows %x", when, bits);
    check_rules(&page, when);
    for (in_menu = 1; in_menu >= 0; in_menu--) {
        pc_input_set_screen(in_menu ? PC_INPUT_MENU : PC_INPUT_PLAY);
        for (int key = 1; key < SDL_SCANCODE_COUNT; key++) check_input(&page, PC_BIND_KEYBOARD, key, when);
    }
    in_menu = 0;
    check_input(&page, PC_BIND_MOUSE, SDL_BUTTON_RIGHT, when);
    check_input(&page, PC_BIND_MOUSE, SDL_BUTTON_MIDDLE, when);
    pc_input_set_screen(PC_INPUT_MENU);
    put(PC_BIND_MOUSE, SDL_BUTTON_LEFT, 1);
    frame();
    CHECK(mask == PC_PAD_CROSS && pc_input_ok_held(), "%s: menu click %04x", when, mask);
    put(PC_BIND_MOUSE, SDL_BUTTON_LEFT, 0);
    frame();
    pc_input_set_screen(PC_INPUT_PLAY);
}

/* Independent display order. OK can own inputs or follow Cross. */
static const char *const buttons[] = {
    "Up", "Down", "Left", "Right", "Cross", "Circle", "Square", "Triangle",
    "L1", "R1", "L2", "R2", "Start", "Select", "L3", "R3", "OK"
};

enum { BIND, SWAP, CLEAR, RESET, ALL, SWITCH };
enum { UP = 0, DOWN = 1, CROSS = 4, SQUARE = 6, TRIANGLE = 7, L2 = 10, R2 = 11, START = 12, OK = 16, LINES = 17 };    /* places in buttons[] */

/* What an edit must come to, worked out from the page's texts and the rules in bindings.h, with nothing from bindings.c: the defaults are
 * written out here. A cell of its own has one input or none; one at its default has what the table below says. */
typedef struct {
    char own[LINES][PC_BIND_COLUMNS], input[LINES][PC_BIND_COLUMNS][48];
    int modern;
} Expected;

static const char *usual(int modern, int row, int col, int n) {
    static const char *const keys[2][LINES] = {
        {"Up", "Down", "Left", "Right", "Z", "X", "A", "S", "Q", "W", "1", "2", "Return", "Right Shift", "", "", ""},
        {"W", "S", "A", "D", "Space", "Left Shift", "F", "E", "3", "4", "Q", "2", "Return", "Right Shift", "", "", ""}};
    static const char *const pad[LINES] = {"Up", "Down", "Left", "Right", "×", "○", "□", "△", "L1", "R1", "L2", "R2", "Start", "Select", "L3", "R3", ""};

    if (n == 1) return row == START && col == PC_BIND_KEYBOARD ? "Keypad Enter" : "";
    if (n > 1) return "";
    if (col == PC_BIND_KEYBOARD) return keys[modern][row];
    if (col == PC_BIND_GAMEPAD) return pad[row];
    return row == OK || (modern && row == SQUARE) ? "Left button" : modern && row == L2 ? "Right button" : "";
}

/* R2 has the right click with L2, as long as both are at their defaults. */
static int with_l2(const Expected *t) {
    return t->modern && !t->own[R2][PC_BIND_MOUSE] && !t->own[L2][PC_BIND_MOUSE];
}

/* The n-th input of a cell; for OK only its own, not Cross's. */
static const char *input_of(const Expected *t, int row, int col, int n) {
    if (t->own[row][col]) return n ? "" : t->input[row][col];
    if (row == R2 && col == PC_BIND_MOUSE) return with_l2(t) && !n ? "Right button" : "";
    return usual(t->modern, row, col, n);
}

static int in_cell(const Expected *t, int row, int col, const char *input) {
    return *input && (!strcmp(input_of(t, row, col, 0), input) || !strcmp(input_of(t, row, col, 1), input));
}

static int owner(const Expected *t, int row, int col, const char *input) {
    for (int r = 0; r < LINES; r++) {
        int shared = (row == OK && (col == PC_BIND_MOUSE || r == CROSS)) || (r == OK && (col == PC_BIND_MOUSE || row == CROSS));
        if (r != row && !shared && in_cell(t, r, col, input)) return r;
    }
    return -1;
}

static void own(Expected *t, int row, int col, const char *input) {
    char copy[48];

    snprintf(copy, sizeof(copy), "%s", input);
    t->own[row][col] = 1;
    strcpy(t->input[row][col], copy);
}

static void settle(Expected *t) {
    for (int col = 0; col < PC_BIND_COLUMNS; col++) {
        for (int row = 0; row < OK; row++) {
            if (row == R2 && col == PC_BIND_MOUSE && t->modern) continue;
            if (t->own[row][col] && !strcmp(t->input[row][col], usual(t->modern, row, col, 0)) && !*usual(t->modern, row, col, 1)) t->own[row][col] = 0;
        }
        if (col != PC_BIND_MOUSE && t->own[OK][col] && in_cell(t, CROSS, col, t->input[OK][col])) t->own[OK][col] = 0;
    }
}

static void from_page(Expected *t, const Shown *page, int modern) {
    memset(t, 0, sizeof(*t));
    t->modern = modern;
    for (int row = 0; row < LINES; row++) {
        for (int col = 0; col < PC_BIND_COLUMNS; col++) {
            if (!page->is_default[row][col]) own(t, row, col, page->page.text[row][col]);
        }
    }
}

static void to_page(const Expected *t, Shown *page) {
    memset(page, 0, sizeof(*page));
    for (int row = 0; row < LINES; row++) {
        for (int col = 0; col < PC_BIND_COLUMNS; col++) {
            char *text = page->page.text[row][col];
            int from = row == OK && col != PC_BIND_MOUSE && !t->own[row][col] ? CROSS : row;
            const char *second = input_of(t, from, col, 1);

            page->is_default[row][col] = !t->own[row][col];
            if (row == OK && col == PC_BIND_MOUSE && !t->own[row][col] && strcmp(input_of(t, CROSS, col, 0), "Left button")) second = input_of(t, CROSS, col, 0);
            strcpy(text, input_of(t, from, col, 0));
            if (*second) {
                strcat(text, ", ");
                strcat(text, second);
            }
        }
    }
}

static void expect_edit(Expected *t, int op, int row, int col, const char *input) {
    Expected was = *t;
    char had[48];
    int other, half = col == PC_BIND_MOUSE && row == R2 && t->modern;

    snprintf(had, sizeof(had), "%s", input_of(t, row, col, 0));
    if (op == CLEAR) {
        own(t, row, col, "");
        settle(t);
        return;
    }
    if (op == RESET) input = usual(t->modern, row, col, 0);
    if (col == PC_BIND_MOUSE && with_l2(t) && (row == L2 || row == R2)) {
        if (op == RESET || !strcmp(input, had)) return;
        if (row == R2) had[0] = 0;
    }
    if (half && op != RESET && t->own[R2][col] && !t->own[L2][col] && !strcmp(input, "Right button")) op = RESET, input = "";
    other = owner(t, row, col, input);
    own(t, row, col, input);
    if (other >= 0) {
        for (int n = 0; n < 2 && !*had; n++) {
            if (strcmp(input_of(&was, other, col, n), input)) snprintf(had, sizeof(had), "%s", input_of(&was, other, col, n));
        }
        own(t, other, col, had);
    }
    if (op == RESET) {
        t->own[row][col] = 0;
        for (int n = 0; n < 2; n++) {
            if (owner(t, row, col, usual(t->modern, row, col, n)) >= 0) own(t, row, col, input);
        }
    }
    settle(t);
}

enum { BY_HAND = 1, BY_PAD = 2 };

/* The groups of a row that have an input. `after`: an OK that follows Cross has Cross's; before an edit it has nothing of its own to lose. */
static int groups_of(const Expected *t, int row, int after) {
    int cross = after && row == OK;

    return (*input_of(t, row, PC_BIND_KEYBOARD, 0) || *input_of(t, row, PC_BIND_MOUSE, 0) ||
            (cross && !t->own[row][PC_BIND_KEYBOARD] && *input_of(t, CROSS, PC_BIND_KEYBOARD, 0)) ? BY_HAND : 0) |
           (*input_of(t, row, PC_BIND_GAMEPAD, 0) || (cross && !t->own[row][PC_BIND_GAMEPAD] && *input_of(t, CROSS, PC_BIND_GAMEPAD, 0)) ? BY_PAD : 0);
}

/* The sentence that refuses the edit from `was` to `next`; "" when it is allowed. */
static const char *expected_refusal(const Expected *was, const Expected *next, int op, int row, int col) {
    static char said[96];

    for (int r = 0; r < LINES; r++) {
        int gone = groups_of(was, r, 0) & ~groups_of(next, r, 1);
        const char *mouse = input_of(next, r, PC_BIND_MOUSE, 0);

        if (op == CLEAR && r == row) gone &= ~(col == PC_BIND_GAMEPAD ? BY_PAD : BY_HAND);
        if (gone && r != row) snprintf(said, sizeof(said), "Used by %s, which has no other. Change %s first.", buttons[r], buttons[r]);
        else if (gone && r == R2 && was->modern && col == PC_BIND_MOUSE) strcpy(said, "Reset L2 first to give R2 the right button.");
        else if (gone) snprintf(said, sizeof(said), "Give %s another %s first.", buttons[r], gone == BY_PAD ? "gamepad button" : "key or mouse button");
        if (gone) return said;
        /* Start: the title and the START menu open by it alone; R2: the Options pages turn by it alone */
        if (r != UP && r != DOWN && r != CROSS && r != TRIANGLE && r != START && r != R2) continue;
        if (r == R2 && in_cell(next, L2, PC_BIND_MOUSE, mouse)) mouse = "";    /* the right click with L2 presses both: not R2's own */
        if (*input_of(next, r, PC_BIND_KEYBOARD, 0) || (*mouse && (r == CROSS || !in_cell(next, OK, PC_BIND_MOUSE, mouse)))) continue;
        snprintf(said, sizeof(said), "%s must keep a key or mouse button of its own.", buttons[r]);
        return said;
    }
    return "";
}

/* The launcher has the settings file's scheme, not the game's. */
static void open_launcher(int modern) {
    config.options[PC_OPT_SCHEME] = modern;
    pc_bindings_open(&config);
}

static int button_of(int row) {
    int button = 0;

    while (pc_bindings_bit(row) != 1u << button) button++;
    return button;
}

static void empty_defaults(int modern) {
    static Shown before, after;
    static PcUserConfig saved;
    int cases = 0;

    select_scheme(modern);
    for (int row = 0; row < 16; row++) {
        for (int col = 0; col < 2; col++) {
            /* L3 and R3 have no key. Only 2.0 has mouse defaults. */
            if (!col && row < 14) continue;
            if (col && modern && (row == 6 || row == 10 || row == 11)) continue;
            pc_bindings_reset_all();
            bind(buttons[row], col, col ? SDL_BUTTON_MIDDLE : SDL_SCANCODE_K);
            if (col) pc_bindings_clear(row, PC_BIND_KEYBOARD);
            read_shown(&before);
            saved = config;
            int rc = pc_bindings_reset(row, col);
            read_shown(&after);
            CHECK(before.page.text[row][col][0] && !before.page.text[row][!col][0] &&
                  rc == -1 && *pc_bindings_message() && !memcmp(&before, &after, sizeof(before)) &&
                  !memcmp(&saved, &config, sizeof(saved)), "empty reset scheme %d %s col %d", modern, buttons[row], col);
            cases++;
        }
    }
    /* OK's default on the keyboard and the gamepad is Cross's input: empty when Cross has none there. */
    for (int col = 0; col < PC_BIND_COLUMNS; col += 2) {
        for (int empty = 0; empty <= 1; empty++) {
            pc_bindings_reset_all();
            if (!col) {
                CHECK(!pc_bindings_clear(OK, PC_BIND_MOUSE), "clear OK mouse");
                bind("cross", PC_BIND_MOUSE, SDL_BUTTON_X1);
            }
            bind("ok", col, col ? SDL_GAMEPAD_BUTTON_GUIDE + 1 : SDL_SCANCODE_K);
            if (empty) CHECK(!pc_bindings_clear(CROSS, col), "clear Cross col %d", col);
            read_shown(&before);
            saved = config;
            int rc = pc_bindings_reset(OK, col);
            read_shown(&after);
            if (empty)
                CHECK(rc == -1 && !strcmp(pc_bindings_message(), col ? "Give OK another gamepad button first." : "Give OK another key or mouse button first.") &&
                      !memcmp(&before, &after, sizeof(before)) && !memcmp(&saved, &config, sizeof(saved)),
                      "empty reset scheme %d OK col %d: %s", modern, col, pc_bindings_message());
            else
                CHECK(rc == 0 && after.is_default[OK][col] && !strcmp(after.page.text[OK][col], usual(modern, CROSS, col, 0)),
                      "reset to Cross scheme %d OK col %d: %s", modern, col, pc_bindings_message());
            cases++;
        }
    }
    pc_bindings_reset_all();
    printf("empty defaults scheme %d cases %d\n", modern, cases);
}

/* What random edits reach too seldom: in each group, OK goes back to a Cross that has an input there, and to one that has none.
 * The walk makes these edits now and then, as steps like the others. */
typedef struct { int op, row, col, input; } Planned;
enum { PLANS = 4, PLANNED = 6, EVERY = 150 };
#define RANDOM {-1, 0, 0, 0}
#define PLAN_PAD {BIND, OK, PC_BIND_GAMEPAD, SDL_GAMEPAD_BUTTON_GUIDE + 1}
#define PLAN_KEY {BIND, OK, PC_BIND_KEYBOARD, SDL_SCANCODE_K}, {CLEAR, OK, PC_BIND_MOUSE, 0}
static const Planned plans[PLANS][PLANNED] = {
    {{ALL, 0, 0, 0}, PLAN_PAD, {RESET, OK, PC_BIND_GAMEPAD, 0}, RANDOM, RANDOM, RANDOM},
    {{ALL, 0, 0, 0}, PLAN_PAD, {CLEAR, CROSS, PC_BIND_GAMEPAD, 0}, {RESET, OK, PC_BIND_GAMEPAD, 0}, RANDOM, RANDOM},
    {{ALL, 0, 0, 0}, PLAN_KEY, {RESET, OK, PC_BIND_KEYBOARD, 0}, RANDOM, RANDOM},
    {{ALL, 0, 0, 0}, {BIND, CROSS, PC_BIND_MOUSE, SDL_BUTTON_X1}, PLAN_KEY, {CLEAR, CROSS, PC_BIND_KEYBOARD, 0}, {RESET, OK, PC_BIND_KEYBOARD, 0}},
};

/* Model the two groups of usable inputs from visible text. Only a clear
 * releases its group, reset all requests even empty defaults, and a scheme
 * change must announce any lost group. Each reload is a no-op twin. */
static void column_walk(uint32_t seed, int modern) {
    static Shown old, now, reload;
    static PcUserConfig saved;
    static Expected was, next, shown;
    static Shown want;
    int edits[3] = {0}, count = 0, actions[6] = {0}, ok_edits = 0, back_to_cross[2] = {0}, no_cross[2] = {0}, refusals_seen = 0;

    rng = seed;
    select_scheme(modern);
    CHECK(!pc_bindings_clear(row_named("l2"), PC_BIND_KEYBOARD), "clear L2 key: %s", pc_bindings_message());
    for (int step = 1; count < 1500 && step <= 15000 && !failures; step++) {
        int pick = (int)rnd(4), row = pick == 0 ? OK : pick == 1 ? CROSS : (int)rnd(SDL_arraysize(buttons));    /* the two that share, often */
        PcBindColumn col = (PcBindColumn)rnd(3);
        int input = col == PC_BIND_KEYBOARD ? SDL_SCANCODE_A + (int)rnd(26) :
                    col == PC_BIND_MOUSE ? 1 + (int)rnd(5) : 1 + (int)rnd(15);
        int roll = (int)rnd(24), refused = 0;
        int op = roll == 0 ? ALL : roll < 3 ? SWITCH : roll < 7 ? CLEAR : roll < 12 ? RESET : BIND;
        const Planned *plan = step % EVERY < PLANNED && step >= EVERY ? &plans[step / EVERY % PLANS][step % EVERY] : NULL;
        char when[100];

        if (plan && plan->op >= 0) op = plan->op, row = plan->row, col = plan->col, input = plan->input;

        snprintf(when, sizeof(when), "walk %u step %d op %d row %d col %d input %d", seed, step, op, row, col, input);
        read_shown(&old);
        saved = config;
        from_page(&was, &old, modern);
        next = was;
        const char *refusal = "";
        if (op != ALL && op != SWITCH) {
            expect_edit(&next, op, row, col, text_of(col, input));
            refusal = expected_refusal(&was, &next, op, row, col);
        }
        to_page(&next, &want);
        switch (op) {
        case ALL: pc_bindings_reset_all(); break;
        case SWITCH: modern = !modern; select_scheme(modern); break;
        case RESET: refused = pc_bindings_reset(row, col); break;
        case CLEAR: refused = pc_bindings_clear(row, col); break;
        default: bind(buttons[row], col, input); break;
        }
        int asked = pc_bindings_pass() == PC_BINDINGS_CONFLICT;
        if (op == BIND && !asked && *pc_bindings_message()) refused = -1;
        if (asked) {
            pc_bindings_answer(1);
            if (op == BIND) op = SWAP;
        }
        read_shown(&now);
        if (refused)
            CHECK(*pc_bindings_message() && !memcmp(&old, &now, sizeof(old)) && !memcmp(&saved, &config, sizeof(saved)),
                  "%s: refusal changed bindings or was silent", when);
        for (int i = 0; i < (int)SDL_arraysize(buttons); i++) {
            int ok = i == 16;
            if (op == ALL) {
                CHECK(now.is_default[i][0] && now.is_default[i][1] && now.is_default[i][2] &&
                      !!now.page.text[i][0][0] == (i < 14 || ok) && now.page.text[i][2][0] &&
                      !!now.page.text[i][1][0] == (ok || (modern && (i == 6 || i == 10 || i == 11))),
                      "%s: wrong page default row %d", when, i);
                continue;
            }
            int clear = op == CLEAR && !refused && i == row;
            int told = op == SWITCH && *pc_bindings_message();
            /* Only OK's default key and pad display another row's input: nothing of its own to lose. */
            int old_key = old.page.text[i][0][0] && !(ok && old.is_default[i][0]);
            /* After an edit Cross's input is OK's too. */
            int new_key = now.page.text[i][0][0];
            int old_pad = old.page.text[i][2][0] && !(ok && old.is_default[i][2]);
            int new_pad = now.page.text[i][2][0];
            CHECK(told || (clear && col != 2) || !(old_key || old.page.text[i][1][0]) ||
                  new_key || now.page.text[i][1][0], "%s: lost last key or mouse on row %d", when, i);
            CHECK(told || (clear && col == 2) || !old_pad || new_pad,
                  "%s: lost pad on row %d", when, i);
        }
        if (op == SWITCH) {
            int gone = 0;
            from_page(&shown, &now, modern);
            for (int i = 0; i < LINES; i++) gone |= groups_of(&was, i, 0) & ~groups_of(&shown, i, 1);
            CHECK(!gone == !*pc_bindings_message(), "%s: groups lost %d, told \"%s\"", when, gone, pc_bindings_message());
        } else if (op != ALL) {
            CHECK(!refused == !*refusal && (!refused || !strcmp(refusal, pc_bindings_message())), "%s: the rule says \"%s\", the page \"%s\"", when,
                  refusal, refused ? pc_bindings_message() : "");
            CHECK(refused || !memcmp(&want, &now, sizeof(now)), "%s: another table than the edit asks for", when);
            refusals_seen += refused != 0;
            int group = col == PC_BIND_GAMEPAD ? BY_PAD : BY_HAND;
            if (groups_of(&was, OK, 0) & group & ~groups_of(&next, OK, 0) && op != CLEAR && !next.own[OK][col]) {
                if (refused) no_cross[col == PC_BIND_GAMEPAD]++;
                else back_to_cross[col == PC_BIND_GAMEPAD]++;
            }
        }
        check_rules(&now.page, when);
        pc_bindings_refresh();
        frame();
        read_shown(&reload);
        CHECK(!memcmp(&now, &reload, sizeof(now)), "%s: changed on reload", when);
        if (memcmp(&old, &now, sizeof(old))) {
            actions[op]++;
            if (op != ALL && op != SWITCH) edits[col]++;
            if (op != ALL && op != SWITCH && row == 16) ok_edits++;
            count++;
        }
    }
    /* a walk stops at its first failure: only one that ran to its end can say what never came up */
    if (failures) return;
    CHECK(count == 1500 && back_to_cross[0] && back_to_cross[1] && no_cross[0] && no_cross[1] && refusals_seen && ok_edits &&
          edits[0] && edits[1] && edits[2] && actions[BIND] && actions[SWAP] && actions[CLEAR] && actions[RESET] && actions[ALL] && actions[SWITCH], "walk %u incomplete", seed);
    printf("walk %u refused %d, OK back to Cross %d and %d, to an empty Cross %d and %d (key or mouse, gamepad)\n", seed, refusals_seen, back_to_cross[0],
           back_to_cross[1], no_cross[0], no_cross[1]);
    printf("walk %u keyboard %d mouse %d gamepad %d bind %d swap %d clear %d reset %d all %d switch %d\n",
           seed, edits[0], edits[1], edits[2], actions[BIND], actions[SWAP], actions[CLEAR], actions[RESET], actions[ALL], actions[SWITCH]);
    /* R2's only key, from the defaults of the scheme the walk ended in. After the walk: a walk stops at the first failure anywhere, and
     * this check before it kept the walk's own check of a silent refusal from ever being reached by its planted fault. */
    saved = config;
    pc_bindings_reset_all();
    CHECK(pc_bindings_clear(row_named("r2"), PC_BIND_KEYBOARD) != 0 && !strcmp(pc_bindings_message(), "R2 must keep a key or mouse button of its own."),
          "walk %u: R2's only key cleared: %s", seed, pc_bindings_message());
    config = saved;
    pc_bindings_refresh();
    frame();
}

static void key_mask(SDL_Scancode key, u16 expected, int modern, int layout) {
    pc_input_set_screen(PC_INPUT_PLAY);
    pc_input_layout(layout);
    push_key(key, 1, 0);
    frame();
    CHECK(mask == expected, "movement scheme %d layout %d key %d got %04x expected %04x", modern, layout, key, mask, expected);
    push_key(key, 0, 0);
    frame();
    pc_input_layout(layout);
}

/* --- OK and Cross --- */

static void ok_fresh(const PcUserConfig *first, int modern) {
    pc_bindings_cancel();
    config = *first;
    select_scheme(modern);
    pc_bindings_reset_all();
}

/* OK has no input of its own in this column: it shows Cross's, and that input is both. The settings give the same again. */
static void ok_follows(PcBindColumn col, int input, const char *when) {
    static Shown before, after;
    PcBindingCell cell;

    pc_bindings_start(&config, paths.config);
    pc_bindings_cell(OK, col, &cell);
    CHECK(cell.follows && !strcmp(cell.text, text_of(col, input)) && !strcmp(cell.text, cell_text("cross", col)), "%s: OK shows \"%s\"", when, cell.text);
    put(col, input, 1);
    frame();
    CHECK(mask == PC_PAD_CROSS && pc_input_ok_held(), "%s: held: mask %04x ok %d", when, mask, pc_input_ok_held());
    put(col, input, 0);
    frame();
    read_shown(&before);
    pc_bindings_refresh();
    frame();
    read_shown(&after);
    CHECK(!memcmp(&before, &after, sizeof(before)) && !*pc_bindings_message(), "%s: changed on reload, says \"%s\"", when, pc_bindings_message());
}

/* The help window of the page is 264 x 24 of the game's pixels: two lines of 12, broken at spaces. A letter's step is 12 at most, its cell:
 * a sentence that fits with that step for every letter fits in the game's font. */
static void check_fits(const char *sentence) {
    static PcOverlayFont font;
    char part[96];
    int lines = 0;

    font.version = 1;
    memset(font.advance, PC_OVERLAY_CELL, sizeof(font.advance));
    memset(font.ink, PC_OVERLAY_CELL, sizeof(font.ink));
    while (*sentence && lines < 9) {
        size_t n = strlen(sentence);
        for (;; n--) {
            if (sentence[n] && sentence[n] != ' ') continue;
            snprintf(part, sizeof(part), "%.*s", (int)n, sentence);
            if (n == 0 || pc_overlay_text_width(&font, 12.0f, part) <= 264.0f) break;
        }
        CHECK(n > 0, "a word is wider than the help window: %s", sentence);
        if (n == 0) return;
        sentence += n + (sentence[n] == ' ');
        lines++;
    }
    CHECK(lines <= 2, "%d lines in the help window", lines);
}

static void ok_and_cross(int modern) {
    enum { GUIDE = SDL_GAMEPAD_BUTTON_GUIDE + 1, PAD_CROSS = SDL_GAMEPAD_BUTTON_SOUTH + 1 };
    static Shown before, after;
    static PcUserConfig first, saved;
    const int cross_key = modern ? SDL_SCANCODE_SPACE : SDL_SCANCODE_Z;
    char when[80];

    first = config;
#define WHEN(...) snprintf(when, sizeof(when), __VA_ARGS__)
#define DONE(call) CHECK((call) == 0 && pc_bindings_pass() == PC_BINDINGS_IDLE && !*pc_bindings_message(), "%s refused: %s", when, pc_bindings_message())
    /* 1. OK's gamepad button, reset */
    WHEN("OK follows 1 scheme %d", modern);
    ok_fresh(&first, modern);
    bind("ok", PC_BIND_GAMEPAD, GUIDE);
    SHOWS("ok", PC_BIND_GAMEPAD, "Guide");
    DONE(pc_bindings_reset(OK, PC_BIND_GAMEPAD));
    ok_follows(PC_BIND_GAMEPAD, PAD_CROSS, when);
    /* 2. OK's key without its mouse button, reset; 3. the same, given Cross's key */
    for (int give = 0; give <= 1; give++) {
        WHEN("OK follows %d scheme %d", 2 + give, modern);
        ok_fresh(&first, modern);
        bind("ok", PC_BIND_KEYBOARD, SDL_SCANCODE_K);
        CHECK(!pc_bindings_clear(OK, PC_BIND_MOUSE), "clear OK mouse");
        if (give) bind("ok", PC_BIND_KEYBOARD, cross_key);
        DONE(give ? 0 : pc_bindings_reset(OK, PC_BIND_KEYBOARD));
        ok_follows(PC_BIND_KEYBOARD, cross_key, when);
    }
    /* 4. Cross takes OK's input; 5. Cross's default is OK's own, and Cross is reset. On the page and in the launcher, both groups. */
    for (int pad = 0; pad <= 1; pad++) {
        PcBindColumn col = pad ? PC_BIND_GAMEPAD : PC_BIND_KEYBOARD;
        int input = pad ? GUIDE : SDL_SCANCODE_K, home = pad ? PAD_CROSS : cross_key;
        for (int launcher = 0; launcher <= 1; launcher++) {
            for (int reset = 0; reset <= 1; reset++) {
                WHEN("OK follows %d scheme %d pad %d launcher %d", 4 + reset, modern, pad, launcher);
                ok_fresh(&first, modern);
                if (!pad) CHECK(!pc_bindings_clear(OK, PC_BIND_MOUSE), "clear OK mouse");
                if (reset) bind("cross", col, input);
                bind("ok", col, reset ? home : input);
                CHECK((config.mouse_ok[0] == 0) == pad && *line_of(&config, OK, col), "%s: set-up", when);
                if (launcher) {
                    open_launcher(modern);
                    SHOWS("circle", PC_BIND_KEYBOARD, modern ? "Left Shift" : "X");
                }
                if (launcher) DONE(reset ? pc_bindings_put_back(14, pad) : pc_bindings_take(14, pad, input));
                else if (reset) DONE(pc_bindings_reset(CROSS, col));
                else {
                    bind("cross", col, input);
                    DONE(0);
                }
                ok_follows(col, reset ? home : input, when);
            }
        }
    }
    /* 6. The other scheme gives Cross the key that is OK's own. */
    WHEN("OK follows 6 scheme %d", modern);
    ok_fresh(&first, !modern);
    bind("ok", PC_BIND_KEYBOARD, cross_key);
    if (pc_bindings_pass() == PC_BINDINGS_CONFLICT) pc_bindings_answer(1);
    CHECK(!pc_bindings_clear(OK, PC_BIND_MOUSE), "clear OK mouse");
    select_scheme(modern);
    DONE(0);
    ok_follows(PC_BIND_KEYBOARD, cross_key, when);
    /* The nearest that stay refused: Cross has no input in the group, whatever it has in the others. */
    for (int pad = 0; pad <= 1; pad++) {
        PcBindColumn col = pad ? PC_BIND_GAMEPAD : PC_BIND_KEYBOARD;
        WHEN("OK has nothing to follow scheme %d pad %d", modern, pad);
        ok_fresh(&first, modern);
        if (!pad) bind("cross", PC_BIND_MOUSE, SDL_BUTTON_X1);
        bind("ok", col, pad ? GUIDE : SDL_SCANCODE_K);
        if (!pad) CHECK(!pc_bindings_clear(OK, PC_BIND_MOUSE), "clear OK mouse");
        CHECK(!pc_bindings_clear(CROSS, col), "clear Cross: %s", pc_bindings_message());
        CHECK(*cell_text("cross", pad ? PC_BIND_KEYBOARD : PC_BIND_GAMEPAD), "%s: Cross has nothing elsewhere", when);
        read_shown(&before);
        saved = config;
        int rc = pc_bindings_reset(OK, col);
        read_shown(&after);
        CHECK(rc == -1 && !strcmp(pc_bindings_message(), pad ? "Give OK another gamepad button first." : "Give OK another key or mouse button first.") &&
              !memcmp(&before, &after, sizeof(before)) && !memcmp(&saved, &config, sizeof(saved)), "%s: rc %d %s", when, rc, pc_bindings_message());
        if (pad) check_fits(pc_bindings_message());
    }
    /* Another row takes OK's last input: OK's cell is empty then, it does not follow Cross, who has one. */
    for (int pad = 0; pad <= 1; pad++) {
        ok_fresh(&first, modern);
        PcBindColumn column = pad ? PC_BIND_GAMEPAD : PC_BIND_KEYBOARD;
        int input = pad ? SDL_GAMEPAD_BUTTON_GUIDE + 1 : SDL_SCANCODE_K;
        if (!pad) CHECK(!pc_bindings_clear(row_named("ok"), PC_BIND_MOUSE), "clear OK mouse");
        bind("ok", column, input);
        SHOWS("ok", column, pad ? "Guide" : "K");
        if (pad) CHECK(!pc_bindings_clear(row_named("l1"), column), "clear L1 pad");
        for (int launcher = 0; launcher <= 1; launcher++) {
            if (launcher) open_launcher(modern);
            read_shown(&before);
            saved = config;
            int result = 0;
            if (launcher) result = pc_bindings_take(pad ? 10 : 1, pad, input); /* L1 or L3 bit index */
            else bind(pad ? "l1" : "l3", column, input);
            read_shown(&after);
            CHECK((!launcher || result == -1) && pc_bindings_pass() == PC_BINDINGS_IDLE &&
                  !strcmp(pc_bindings_message(), "Used by OK, which has no other. Change OK first.") &&
                  !memcmp(&before, &after, sizeof(before)) && !memcmp(&saved, &config, sizeof(saved)),
                  "OK refusal scheme %d pad %d launcher %d: %s", modern, pad, launcher, pc_bindings_message());
            pc_bindings_cancel();
        }
        pc_bindings_start(&config, paths.config);
    }
#undef WHEN
#undef DONE
    config = first;
    printf("OK and Cross scheme %d failures %d\n", modern, failures);
}

/* Random settings, one edit in each: both tables, and whether it was refused. The two that share and the rows without a key come often, and so
 * does an input another row has. In every third case one row, OK mostly, has a single input in a group, and the edit is about that input. */
static void print_shown(const Shown *shown) {
    for (int row = 0; row < LINES; row++) {
        for (int col = 0; col < PC_BIND_COLUMNS; col++) printf("%s%s|", shown->page.text[row][col], shown->is_default[row][col] ? "*" : "");
    }
}

static int some_input(int col) {
    return col == PC_BIND_KEYBOARD ? SDL_SCANCODE_A + (int)rnd(26) : col == PC_BIND_MOUSE ? 1 + (int)rnd(5) : 1 + (int)rnd(15);
}

static int some_row(void) {
    static const int often[] = {OK, OK, OK, CROSS, CROSS, L2, R2, 14, 15};
    return rnd(2) ? often[rnd(SDL_arraysize(often))] : (int)rnd(LINES);
}

static void compare(uint32_t seed, int cases) {
    static const char *const ops[] = {"clear", "reset", "give", "take", "put_back"};
    static PcUserConfig first;
    static Shown shown;
    char said[96];

    first = config;
    rng = seed;
    for (int n = 0; n < cases; n++) {
        int modern = (int)rnd(2), lines = 1 + (int)rnd(8), refused, swapped, rc = 0;
        config = first;
        for (int i = 0; i < lines; i++) {
            int row = some_row(), col = (int)rnd(3), none = !rnd(3), input = some_input(col);
            strcpy(line_of(&config, row, col), none ? "none" : pc_bind_name(col, input));
        }
        int op = (int)rnd(5), row = some_row(), col = (int)rnd(3), input = some_input(col), other = some_row(), use = (int)rnd(3) == 0;
        if (rnd(3) == 0) {
            other = rnd(3) ? OK : some_row();
            col = (int)rnd(3);
            strcpy(line_of(&config, other, col), pc_bind_name(col, some_input(col)));
            if (col != PC_BIND_GAMEPAD) strcpy(line_of(&config, other, col == PC_BIND_MOUSE ? PC_BIND_KEYBOARD : PC_BIND_MOUSE), "none");
            if (op == 1 || rnd(4) == 0) row = other;
            use = 1;
        }
        if (op == 2 && rnd(16) == 0) {    /* R2 gets the right click it may have already; half the time L2 has nothing else */
            modern = 1;
            row = R2, col = PC_BIND_MOUSE, input = SDL_BUTTON_RIGHT, use = 0;
            if (rnd(2)) strcpy(line_of(&config, L2, PC_BIND_KEYBOARD), "none");
        }
        if (op >= 3) {    /* the launcher shows the buttons only, and no mouse */
            if (row == OK) row = CROSS;
            if (col == PC_BIND_MOUSE) col = PC_BIND_GAMEPAD, input = some_input(col);
        }
        if (use) {
            const char *line = line_of(&config, other, col);
            int taken = *line ? pc_bind_input(col, line) : pc_bind_default(col, pc_bindings_bit(other), 0, modern);
            if (taken > 0) input = taken;
        }
        select_scheme(modern);
        pc_bindings_start(&config, paths.config);
        if (op >= 3) open_launcher(modern);
        read_shown(&shown);
        printf("CASE\037%d\037%d\037%s\037%s\037%d\037%s\037", n, modern, ops[op], buttons[row], col, pc_bind_name(col, input));
        print_shown(&shown);
        if (op == 0) rc = pc_bindings_clear(row, col);
        else if (op == 1) rc = pc_bindings_reset(row, col);
        else if (op == 2) bind(buttons[row], col, input);
        else if (op == 3) rc = pc_bindings_take(button_of(row), col == PC_BIND_GAMEPAD, input);
        else rc = pc_bindings_put_back(button_of(row), col == PC_BIND_GAMEPAD);
        snprintf(said, sizeof(said), "%s", pc_bindings_message());
        swapped = pc_bindings_pass() == PC_BINDINGS_CONFLICT;
        refused = op == 2 ? !swapped && *said : rc != 0;
        if (swapped) pc_bindings_answer(1);
        read_shown(&shown);
        printf("\037%s\037%s\037", refused ? "refused" : "allowed", said);
        print_shown(&shown);
        printf("\n");
        pc_bindings_cancel();
    }
    config = first;
    pc_bindings_start(&config, paths.config);
}

/* L2 gets the right button in scheme 1.0; in 2.0 that is its default, and R2 has it too. The nearest settings are no such pair. */
static void right_click(void) {
    static const char *const lines[][2] = {{"middle", ""}, {"none", ""}, {"right", "right"}, {"", "right"}, {"", "middle"}, {"right", "none"}};
    static PcUserConfig first;

    first = config;
    ok_fresh(&first, 0);
    bind("l2", PC_BIND_MOUSE, SDL_BUTTON_RIGHT);
    CHECK(!strcmp(config.mouse[8], "right") && !config.mouse[9][0] && !right_click_is_both(), "right click set-up: L2 \"%s\"", config.mouse[8]);
    SHOWS("r2", PC_BIND_MOUSE, "");
    select_scheme(1);
    SHOWS("l2", PC_BIND_MOUSE, "Right button");
    SHOWS("r2", PC_BIND_MOUSE, "Right button");
    CHECK(right_click_is_both(), "right click: L2's line \"%s\" is not its default", config.mouse[8]);
    put(PC_BIND_MOUSE, SDL_BUTTON_RIGHT, 1);
    frame();
    CHECK(mask == (PC_PAD_L2 | PC_PAD_R2), "right click after the other scheme: mask %04x", mask);
    put(PC_BIND_MOUSE, SDL_BUTTON_RIGHT, 0);
    frame();
    for (int i = 0; i < (int)SDL_arraysize(lines); i++) {
        strcpy(config.mouse[8], lines[i][0]);
        strcpy(config.mouse[9], lines[i][1]);
        CHECK(!right_click_is_both(), "right click: a pair with L2 \"%s\" R2 \"%s\"", lines[i][0], lines[i][1]);
    }
    config = first;
    pc_bindings_start(&config, paths.config);
}

static void schemes(void) {
    static const char *const rows[] = {"ok", "ok", "ok", "l3", "r3", "r1"};
    static const char *const keys[] = {"Space", "E", "F", "E", "E", "E"};
    static Shown before, after;
    static PcUserConfig original, saved;
    original = config;
    select_scheme(1);
    saved = config;
    bind("r2", PC_BIND_MOUSE, SDL_BUTTON_RIGHT);
    CHECK(pc_bindings_pass() == PC_BINDINGS_IDLE && !*pc_bindings_message() && !memcmp(&saved, &config, sizeof(saved)),
          "pair asked: %s", pc_bindings_message());
    pc_bindings_cancel();
    /* a row's last key or mouse button is not given away: L1's key in this scheme is 3, and L3 has none to give back */
    bind("l3", PC_BIND_KEYBOARD, SDL_SCANCODE_3);
    CHECK(pc_bindings_pass() == PC_BINDINGS_IDLE && !strcmp(pc_bindings_message(), "Used by L1, which has no other. Change L1 first.") &&
          !memcmp(&saved, &config, sizeof(saved)), "took L1's last key: %s", pc_bindings_message());
    pc_bindings_cancel();
    pc_bindings_refresh();
    SHOWS("r2", PC_BIND_MOUSE, "Right button");
    SHOWS("l2", PC_BIND_MOUSE, "Right button");
    put(PC_BIND_MOUSE, SDL_BUTTON_RIGHT, 1);
    frame();
    CHECK(mask == (PC_PAD_L2 | PC_PAD_R2), "paired mask %04x", mask);
    put(PC_BIND_MOUSE, SDL_BUTTON_RIGHT, 0);
    frame();
    /* Review walk: R2 to Middle, then its key cleared (the button is its own now), L2 to Side button 1,
     * then reset R2's mouse. */
    bind("r2", PC_BIND_MOUSE, SDL_BUTTON_MIDDLE);
    SHOWS("r2", PC_BIND_MOUSE, "Middle button");
    CHECK(!pc_bindings_clear(row_named("r2"), PC_BIND_KEYBOARD), "clear R2's key, with a mouse button of its own: %s", pc_bindings_message());
    bind("l2", PC_BIND_MOUSE, SDL_BUTTON_X1);
    SHOWS("l2", PC_BIND_MOUSE, "Side button 1");
    read_shown(&before);
    saved = config;
    int rc = pc_bindings_reset(row_named("r2"), PC_BIND_MOUSE);
    read_shown(&after);
    CHECK(rc == -1 && pc_bindings_pass() == PC_BINDINGS_IDLE && !memcmp(&before, &after, sizeof(before)) &&
          !memcmp(&config, &saved, sizeof(saved)) && !strcmp(pc_bindings_message(), "Reset L2 first to give R2 the right button."),
          "R2 reset lost its last input, changed settings or says another sentence: %s", pc_bindings_message());
    bind("r2", PC_BIND_MOUSE, SDL_BUTTON_X1);
    CHECK(pc_bindings_pass() == PC_BINDINGS_CONFLICT && !strcmp(pc_bindings_message(), "Already used by L2."),
          "unexpected pair with custom L2 scheme %d", pc_option(PC_OPT_SCHEME));
    pc_bindings_answer(0);
    CHECK(!pc_bindings_reset(row_named("l2"), PC_BIND_MOUSE), "reset L2");
    CHECK(!pc_bindings_reset(row_named("r2"), PC_BIND_KEYBOARD), "R2's key back: %s", pc_bindings_message());      /* without it the right click would be all R2 has */
    bind("r2", PC_BIND_MOUSE, SDL_BUTTON_RIGHT);
    CHECK(pc_bindings_pass() == PC_BINDINGS_IDLE && !*pc_bindings_message() && !config.mouse[8][0] && !config.mouse[9][0],
          "R2 rejoin asked or changed L2: %s", pc_bindings_message());
    pc_bindings_cancel();
    pc_bindings_refresh();
    SHOWS("r2", PC_BIND_MOUSE, "Right button");
    SHOWS("l2", PC_BIND_MOUSE, "Right button");
    /* the other scheme has no right click for L2: without its key L2 has nothing there, and the page says so */
    CHECK(!pc_bindings_clear(row_named("l2"), PC_BIND_KEYBOARD), "clear L2's key: %s", pc_bindings_message());
    select_scheme(0);
    CHECK(strstr(pc_bindings_message(), "L2 has no key or mouse button"), "silent scheme loss: %s", pc_bindings_message());
    SHOWS("r2", PC_BIND_KEYBOARD, "2");
    select_scheme(1);
    SHOWS("r2", PC_BIND_MOUSE, "Right button");
    /* a settings file from before the rule, or edited by hand: R2 without a key gets its default key when the file is read, as Start does;
     * the file itself is not written */
    for (int scheme = 1; scheme >= 0; scheme--) {
        static const char *const mouse[] = {"", "left", "x1"};      /* the right click with L2 (2.0) or nothing; OK's button; one of its own */
        for (int i = 0; i < 3; i++) {
            config = original;
            strcpy(config.keyboard[9], "none");
            strcpy(config.keyboard[8], "none");
            strcpy(config.mouse[9], mouse[i]);
            saved = config;
            select_scheme(scheme);
            CHECK(!strcmp(cell_text("r2", PC_BIND_KEYBOARD), i == 2 ? "" : "2") && !cell_text("l2", PC_BIND_KEYBOARD)[0] && !memcmp(&saved.keyboard, &config.keyboard, sizeof(saved.keyboard)),
                  "repaired file scheme %d mouse \"%s\": R2 shows \"%s\"", scheme, mouse[i], cell_text("r2", PC_BIND_KEYBOARD));
            read_shown(&after);
            check_rules(&after.page, "a file without R2's key");
            put(PC_BIND_KEYBOARD, SDL_SCANCODE_2, 1);
            frame();
            CHECK(mask == (i == 2 ? 0 : PC_PAD_R2), "repaired file scheme %d mouse \"%s\": the key 2 gives %04x", scheme, mouse[i], mask);
            put(PC_BIND_KEYBOARD, SDL_SCANCODE_2, 0);
            frame();
        }
    }
    config = original;
    select_scheme(1);
    printf("review reset and rejoin failures %d\n", failures);
    config = original;
    select_scheme(0);
    bind("l2", PC_BIND_MOUSE, SDL_BUTTON_RIGHT);
    bind("r2", PC_BIND_MOUSE, SDL_BUTTON_RIGHT);
    CHECK(pc_bindings_pass() == PC_BINDINGS_CONFLICT && !strcmp(pc_bindings_message(), "Already used by L2."),
          "unexpected pair with custom L2 scheme %d", pc_option(PC_OPT_SCHEME));
    pc_bindings_answer(0);
    for (int modern = 0; modern <= 1; modern++) {
        /* Run the walk before the OK setup. It stops at the first failure,
         * including a damaged default that the setup would also trip. */
        config = original;
        column_walk(7071 + modern, modern);
        ok_and_cross(modern);
        config = original;
        empty_defaults(modern);
        for (int layout = 1; layout <= 2; layout++) {
            config = original;
            strcpy(config.keyboard[12], "A");
            select_scheme(modern);
            key_mask(SDL_SCANCODE_A, PC_PAD_TRIANGLE, modern, layout);
            key_mask(modern ? SDL_SCANCODE_E : SDL_SCANCODE_LEFT, modern && layout == 1 ? PC_PAD_L1 : PC_PAD_LEFT, modern, layout);
            if (!modern) key_mask(SDL_SCANCODE_S, PC_PAD_SQUARE, modern, layout);
            config = original;
            select_scheme(modern);
            bind("triangle", PC_BIND_KEYBOARD, modern ? SDL_SCANCODE_D : SDL_SCANCODE_RIGHT);
            SAYS("Already used by Right.");
            pc_bindings_answer(1);
            pc_bindings_refresh();
            frame();
            key_mask(modern ? SDL_SCANCODE_E : SDL_SCANCODE_S, modern && layout == 1 ? PC_PAD_R1 : PC_PAD_RIGHT, modern, layout);
            bind("right", PC_BIND_KEYBOARD, SDL_SCANCODE_K);
            pc_bindings_refresh();
            frame();
            key_mask(SDL_SCANCODE_K, PC_PAD_RIGHT, modern, layout);
            printf("movement scheme %d layout %d failures %d\n", modern, layout, failures);
        }
    }
    for (int i = 0; i < 6; i++) {
        config = original;
        strcpy(line_of(&config, row_named(rows[i]), PC_BIND_KEYBOARD), keys[i]);
        if (i == 5) strcpy(line_of(&config, row_named("square"), PC_BIND_KEYBOARD), "W");
        select_scheme(0);
        read_shown(&before);
        scheme_pass("before");
        select_scheme(1);
        SHOWS("cross", PC_BIND_KEYBOARD, "Space");
        SHOWS("ok", PC_BIND_KEYBOARD, "Space");
        SHOWS("triangle", PC_BIND_KEYBOARD, i == 5 ? "4" : "E");
        SHOWS("square", PC_BIND_KEYBOARD, i == 5 ? "W" : "F");
        SHOWS("up", PC_BIND_KEYBOARD, i == 5 ? "F" : "W");
        SHOWS("r1", PC_BIND_KEYBOARD, i == 5 ? "E" : "4");
        SHOWS("l2", PC_BIND_MOUSE, "Right button");
        SHOWS("r2", PC_BIND_MOUSE, "Right button");
        scheme_pass("modern");
        select_scheme(0);
        read_shown(&after);
        CHECK(!memcmp(&before, &after, sizeof(before)), "%s=%s changed on return", rows[i], keys[i]);
        scheme_pass("return");
        printf("round trip %s=%s failures=%d\n", rows[i], keys[i], failures);
    }
    config = original;
    strcpy(config.mouse[9], "none");
    select_scheme(1);
    SHOWS("r2", PC_BIND_MOUSE, "");
    scheme_pass("R2 cleared");
    config = original;
    strcpy(config.mouse[8], "middle");
    select_scheme(1);
    SHOWS("r2", PC_BIND_MOUSE, "");
    scheme_pass("L2 moved");
    config = original;
    select_scheme(0);
    rng = 20261222;
    int switches = 0, changes_done = 0;
    for (int step = 1; step <= 500 && !failures; step++) {
        char when[64], label[32];
        snprintf(when, sizeof(when), "seed 20261222 step %d", step);
        if (!rnd(4)) {
            select_scheme(!pc_option(PC_OPT_SCHEME));
            switches++;
        } else {
            read_shown(&before);
            int attempts = 0;
            do {
                CHECK(++attempts <= 100, "%s: no edit accepted", when);
                int row = (int)rnd(17);
                pc_bindings_label(row, label, sizeof(label));
                bind(label, PC_BIND_KEYBOARD, SDL_SCANCODE_A + (int)rnd(26));
                if (pc_bindings_pass() == PC_BINDINGS_CONFLICT) pc_bindings_answer(1);
                read_shown(&after);
            } while (!failures && !memcmp(&before, &after, sizeof(before)));
            changes_done++;
        }
        int modern = pc_option(PC_OPT_SCHEME);
        saved = config;
        read_shown(&before);
        scheme_pass(when);
        select_scheme(!modern);
        select_scheme(modern);
        read_shown(&after);
        CHECK(!memcmp(&before, &after, sizeof(before)) && !memcmp(&saved, &config, sizeof(saved)), "%s: round trip changed settings", when);
        scheme_pass(when);
    }
    CHECK(changes_done + switches == 500 && switches && changes_done, "incomplete sequence");
    printf("seed 20261222 edits %d switches %d\n", changes_done, switches);
    /* the right click R2 has with L2 is no input of its own: its key stays (m7-bindpage20afix3). Last, so that the walks above, which
     * stop at any failure, are still reached by the planted fault of a silent refusal */
    config = original;
    select_scheme(1);
    saved = config;
    SHOWS("r2", PC_BIND_MOUSE, "Right button");
    CHECK(pc_bindings_clear(row_named("r2"), PC_BIND_KEYBOARD) != 0 && !memcmp(&saved, &config, sizeof(saved)), "R2's key cleared with the right click alone left");
    SAYS("R2 must keep a key or mouse button of its own.");
    config = original;
    select_scheme(0);
}

int main(int argc, char **argv) {
    const char *mode = argc > 1 ? argv[1] : "";
    char err[512];
    int i, column;

    setvbuf(stdout, NULL, _IOLBF, 0);
    pc_pad_sdl_set_admit_filter(only_mine, NULL);
    if (pc_user_paths(&paths, err, sizeof(err)) != 0 || (video = pc_video_open(1, 0, err, sizeof(err))) == NULL) {
        fprintf(stderr, "%s\n", err);
        return 2;
    }
    pc_input_want(PC_INPUT_SKIP, PC_INPUT_OK);
    pc_input_set_screen(PC_INPUT_PLAY);
    push_focus(1);
    plug(1);
    if (strcmp(mode, "twin") == 0) {
        if (argc > 4) load();
        twin((uint32_t)atoi(argv[2]), atoi(argv[3]));
        return 0;
    }
    load();
    if (strcmp(mode, "scheme") == 0) {
        schemes();
    } else if (strcmp(mode, "ok") == 0) {
        for (i = 0; i <= 1; i++) ok_and_cross(i);
        right_click();
    } else if (strcmp(mode, "defaults") == 0) {
        for (i = 0; i <= 1; i++) empty_defaults(i);
    } else if (strcmp(mode, "walk") == 0) {
        column_walk((uint32_t)atoi(argv[2]), !(atoi(argv[2]) & 1));
    } else if (strcmp(mode, "compare") == 0) {
        setvbuf(stdout, NULL, _IOFBF, 1 << 16);
        compare((uint32_t)atoi(argv[2]), atoi(argv[3]));
    } else if (strcmp(mode, "random") == 0) {
        random_run((uint32_t)atoi(argv[2]), atoi(argv[3]));
    } else if (strcmp(mode, "cases") == 0) {
        cases();
    } else if (strcmp(mode, "names") == 0) {
        names();
    } else if (strcmp(mode, "one-change") == 0) {
        bind("cross", PC_BIND_KEYBOARD, SDL_SCANCODE_J);
        CHECK(pc_bindings_save(err, sizeof(err)) == 0, "%s", err);
    } else if (strcmp(mode, "press") == 0) {
        press(argc - 2, argv + 2);
    } else if (strcmp(mode, "edits") == 0) {
        edits((uint32_t)atoi(argv[2]), argc - 3, argv + 3);
    } else if (strcmp(mode, "load") == 0) {
        static Page page;
        static const char *const heads[] = {"keyboard", "mouse", "gamepad"};
        char label[16];

        read_page(&page);
        check_rules(&page, "loaded");
        check_all("loaded");
        for (i = 0; i < pc_bindings_rows(); i++) {
            pc_bindings_label(i, label, sizeof(label));
            for (column = 0; column < PC_BIND_COLUMNS; column++) printf("%s.%s=%s\n", heads[column], label, page.text[i][column]);
        }
    } else {
        return 2;
    }
    printf("checks=%lu pressed=%lu captures=%lu conflicts=%lu swaps=%lu refusals=%lu failures=%d\n", checks, pressed_inputs, captures, conflicts,
           swaps, refusals, failures);
    return failures != 0;
}
