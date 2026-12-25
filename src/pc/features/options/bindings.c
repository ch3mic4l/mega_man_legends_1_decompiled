/* The bindings page's model: the table of inputs, its rules, the settings file (bindings.h). */
#include "bindings.h"

#include "../input/input.h"
#include "pad.h"

#include <ctype.h>
#include <stdarg.h>
#include <string.h>

enum { ROWS = PC_USER_BUTTONS + 1 };    /* the settings file has a key for each button and for OK */

/* A cell with no input of its own (own 0) has the default. */
typedef struct {
    int own, input;
} Cell;
typedef struct {
    Cell cell[ROWS][PC_BIND_COLUMNS];
} Table;

static Table table;
static PcUserConfig *config;
static const char *config_path;
static int dirty;
static int in_launcher;                 /* pc_bindings_open: the input layer is not touched */

static PcBindingsState state;
static char message[96];
static int asked_row, asked_other;      /* the row that is given an input, and the one that has it */
static PcBindColumn asked_column;
static Table answer;                    /* the table after a swap */
static Table before;                    /* the table before the last change */

/* The option's state, in one place. Scheme 2.0 fires with the left mouse button and locks on (the game's L2) with the right one. The
 * launcher comes before the options are set: there it is the settings file's, as the game's start will take it. */
static int scheme_2(void) {
    if (in_launcher) {
        int value = pc_option_read(PC_OPT_SCHEME, config->options[PC_OPT_SCHEME]);
        return value > 0 && pc_option_value_reason(PC_OPT_SCHEME, value) == NULL;
    }
    return pc_option(PC_OPT_SCHEME) != 0;
}

int pc_bindings_rows(void) {
    int n = 0;

    while (n < ROWS && pc_bind_row(n) != 0) n++;
    return n;
}

u32 pc_bindings_bit(int row) {
    return pc_bind_row(row);
}

static int row_of(u32 bit) {
    int row = 0;

    while (pc_bind_row(row) != bit) row++;
    return row;
}

/* The key of the settings file. */
static const char *key_of(int row) {
    u32 bit = pc_bind_row(row);
    int i;

    for (i = 0; i < PC_USER_BUTTONS; i++) {
        if (bit == 1u << i) return pc_user_button_name(i);
    }
    return "ok";
}

static char *setting(int row, PcBindColumn column) {
    u32 bit = pc_bind_row(row);
    int i;

    for (i = 0; i < PC_USER_BUTTONS; i++) {
        if (bit != 1u << i) continue;
        return column == PC_BIND_KEYBOARD ? config->keyboard[i] : column == PC_BIND_MOUSE ? config->mouse[i] : config->gamepad[i];
    }
    return column == PC_BIND_KEYBOARD ? config->keyboard_ok : column == PC_BIND_MOUSE ? config->mouse_ok : config->gamepad_ok;
}

/* --- the table --- */

static int is_ok(int row) {
    return pc_bind_row(row) == PC_INPUT_OK_BIT;
}

static int is_cross(int row) {
    return pc_bind_row(row) == PC_PAD_CROSS;
}

/* The n-th default input of a cell. */
static int normal(int row, PcBindColumn column, int n) {
    if (column == PC_BIND_MOUSE && n == 0 && scheme_2()) {
        if (pc_bind_row(row) == PC_PAD_SQUARE) return pc_bind_input(PC_BIND_MOUSE, "left");
        if (pc_bind_row(row) == PC_PAD_L2) return pc_bind_input(PC_BIND_MOUSE, "right");
    }
    return pc_bind_default(column, pc_bind_row(row), n, scheme_2());
}

/* Right click also enters the stance needed for lock-on. L2 owns the
 * button for swaps. Giving either row a different binding breaks the pair. */
static int paired(const Table *t, int row, PcBindColumn column) {
    return column == PC_BIND_MOUSE && pc_bind_row(row) == PC_PAD_R2 && scheme_2() &&
           !t->cell[row][column].own && !t->cell[row_of(PC_PAD_L2)][column].own;
}

/* A displaced direction still means movement. A direction picked explicitly means the pad bit. */
enum { CHOSEN = 1, MOVED = 2 };

static int direction(int row, int column) {
    return column == PC_BIND_KEYBOARD && (pc_bind_row(row) & (PC_PAD_LEFT | PC_PAD_RIGHT));
}

/* The n-th input of a cell; OK's own only, not the one it follows. */
static int input_at(const Table *t, int row, PcBindColumn column, int n) {
    const Cell *c = &t->cell[row][column];

    if (paired(t, row, column)) row = row_of(PC_PAD_L2);
    if (!c->own) return normal(row, column, n);
    return n == 0 ? c->input : PC_BIND_NONE;
}

static int has(const Table *t, int row, PcBindColumn column, int input) {
    int n, at;

    for (n = 0; input != PC_BIND_NONE && (at = input_at(t, row, column, n)) != PC_BIND_NONE; n++) {
        if (at == input) return 1;
    }
    return 0;
}

/* Two rows that may have the same input: OK with any button of the mouse, with Cross elsewhere. */
static int may_share(PcBindColumn column, int a, int b) {
    return (is_ok(a) && (column == PC_BIND_MOUSE || is_cross(b))) || (is_ok(b) && (column == PC_BIND_MOUSE || is_cross(a)));
}

/* The other row that has the input, or -1. */
static int holder(const Table *t, PcBindColumn column, int input, int row) {
    int r, rows = pc_bindings_rows();

    for (r = 0; r < rows; r++) {
        if (r != row && !may_share(column, r, row) && has(t, r, column, input)) return r;
    }
    return -1;
}

/* A cell that says its default is the default; an OK with Cross's own input follows Cross. */
static void tidy(Table *t) {
    int row, rows = pc_bindings_rows(), ok = row_of(PC_INPUT_OK_BIT), cross = row_of(PC_PAD_CROSS);
    int column;

    for (column = 0; column < PC_BIND_COLUMNS; column++) {
        for (row = 0; row < rows; row++) {
            Cell *c = &t->cell[row][column];

            if (column == PC_BIND_MOUSE && pc_bind_row(row) == PC_PAD_R2 && scheme_2()) continue;
            if (!is_ok(row) && c->own && c->input == normal(row, column, 0) && normal(row, column, 1) == PC_BIND_NONE) c->own = 0;
        }
        if (column != PC_BIND_MOUSE && t->cell[ok][column].own && has(t, cross, column, t->cell[ok][column].input)) t->cell[ok][column].own = 0;
    }
}

/* An input on a device that is always there. A gamepad can be unplugged, so it does not count here. */
static int at_hand(const Table *t, int row) {
    return input_at(t, row, PC_BIND_KEYBOARD, 0) != PC_BIND_NONE || input_at(t, row, PC_BIND_MOUSE, 0) != PC_BIND_NONE;
}

/* Remember each row's inputs before the scheme changes. For OK, input_at
 * excludes keys and buttons it only follows through Cross. They belong
 * to Cross, so losing them cannot count as losing OK's own last input. */
enum { HAND = 1, PAD = 2 };
static int available[ROWS];

static int sources(const Table *t, int row) {
    return (at_hand(t, row) ? HAND : 0) | (input_at(t, row, PC_BIND_GAMEPAD, 0) != PC_BIND_NONE ? PAD : 0);
}

static void remember(void) {
    for (int row = 0; row < pc_bindings_rows(); row++) available[row] = sources(&table, row);
}

/* The groups in which OK follows Cross and Cross has an input: that input is OK as well. */
static int followed(const Table *t, int row) {
    int cross = row_of(PC_PAD_CROSS), groups = 0;

    if (!is_ok(row)) return 0;
    if (!t->cell[row][PC_BIND_KEYBOARD].own && input_at(t, cross, PC_BIND_KEYBOARD, 0) != PC_BIND_NONE) groups |= HAND;
    if (!t->cell[row][PC_BIND_GAMEPAD].own && input_at(t, cross, PC_BIND_GAMEPAD, 0) != PC_BIND_NONE) groups |= PAD;
    return groups;
}

/* Only an explicit clear can surrender its own input group. Reset all
 * explicitly requests every default, even the empty ones. An OK that goes
 * back to following Cross keeps a group as long as Cross has an input there. */
static int lost(const Table *next, int row, int cleared, int column) {
    int allowed = row == cleared ? (column == PC_BIND_GAMEPAD ? PAD : HAND) : 0;

    return available[row] & ~(sources(next, row) | followed(next, row)) & ~allowed;
}

/* The game's menus: Cross confirms, Triangle goes back, Up and Down reach the other lines (this page's "Reset all" too). */
static int must_stay(int row) {
    u32 bit = pc_bind_row(row);

    if (bit == PC_PAD_R2) return 1; /* R2: alone it turns the Options screen to every page, so to Controls, where this page is */
    return is_cross(row) || bit == PC_PAD_TRIANGLE || bit == PC_PAD_UP || bit == PC_PAD_DOWN || bit == PC_PAD_START; /* Start: the title and the START menu open by it alone */
}

/* The row works in a menu without a gamepad: a mouse button that is OK as well confirms there, whatever else it is. A button that
 * L2 has too (2.0's right click) presses both, and L2 with R2 turns no page (options_menu.c): it is not R2's own. */
static int menu_hand(const Table *t, int row) {
    int mouse = input_at(t, row, PC_BIND_MOUSE, 0);

    if (input_at(t, row, PC_BIND_KEYBOARD, 0) != PC_BIND_NONE) return 1;
    if (pc_bind_row(row) == PC_PAD_R2 && has(t, row_of(PC_PAD_L2), PC_BIND_MOUSE, mouse)) return 0;
    return mouse != PC_BIND_NONE && (is_cross(row) || !has(t, row_of(PC_INPUT_OK_BIT), PC_BIND_MOUSE, mouse));
}

/* --- the settings --- */

static int silent;                       /* a second look at lines already warned about */

static void warn(const char *format, ...) {
    va_list args;

    if (silent) return;
    va_start(args, format);
    fprintf(stderr, "pc_game: config %s: ", config_path);
    vfprintf(stderr, format, args);
    fputc('\n', stderr);
    va_end(args);
}

static const char *const section[PC_BIND_COLUMNS] = {"keyboard", "mouse", "gamepad"};

static void twice(Table *saved, int row, int column) {
    warn("%s.%s has an input that another button needs; using default", section[column], key_of(row));
    saved->cell[row][column].own = 0;
}

/* The row whose saved input this is, or -1. */
static int claimed(const Table *saved, int column, int input, int row) {
    int r, rows = pc_bindings_rows();

    for (r = 0; r < rows; r++) {
        const Cell *c = &saved->cell[r][column];

        if (r != row && c->own && c->input == input && input != PC_BIND_NONE && !may_share((PcBindColumn)column, r, row)) return r;
    }
    return -1;
}

/* A default another row's saved input took. The row keeps what is left of its defaults (START has two), else it gets the default of the row
 * that took it, or of the row that took that one, and so on: a swap, as the page makes it. 0, or -1 and the row at the end of the chain, which
 * has no default to give. */
static int displace(Table *t, const Table *saved, int row, int column, int *end) {
    Cell *c = &t->cell[row][column];
    int n, input, taken = 0, left = PC_BIND_NONE, r;

    for (n = 0; (input = normal(row, column, n)) != PC_BIND_NONE; n++) {
        if (claimed(saved, column, input, row) >= 0) taken = 1;
        else if (left == PC_BIND_NONE) left = input;
    }
    if (!taken) return 0;
    c->own = direction(row, column) ? MOVED : CHOSEN;
    c->input = left;
    if (left != PC_BIND_NONE) return 0;
    input = normal(row, column, 0);
    while ((r = claimed(saved, column, input, row)) >= 0) {
        *end = r;
        input = normal(r, column, 0);
        /* OK's default is not free to give: the left mouse button is shared */
        if (input == PC_BIND_NONE || is_ok(r)) return column == PC_BIND_MOUSE ? 0 : -1;
    }
    c->input = input;
    return 0;
}

/* What the file's inputs come to: `out`. An input of `saved` that cannot stay is taken out of it. */
static void resolve(Table *saved, Table *out) {
    int column, row, r, end, again, rows = pc_bindings_rows();

    tidy(saved);
    for (column = 0; column < PC_BIND_COLUMNS; column++) {
        for (row = 0; row < rows; row++) {
            for (r = 0; r < row; r++) {
                const Cell *a = &saved->cell[r][column], *b = &saved->cell[row][column];

                if (a->own && b->own && a->input != PC_BIND_NONE && a->input == b->input && !may_share((PcBindColumn)column, r, row)) {
                    twice(saved, row, column);
                }
            }
        }
    }
    do {
        *out = *saved;
        again = 0;
        for (column = 0; column < PC_BIND_COLUMNS && !again; column++) {
            for (row = 0; row < rows && !again; row++) {
                if (saved->cell[row][column].own || is_ok(row) || displace(out, saved, row, column, &end) == 0) continue;
                twice(saved, end, column);
                again = 1;
            }
        }
        for (row = 0; row < rows && !again; row++) {
            if (!must_stay(row) || menu_hand(out, row)) continue;
            warn("%s has no key or mouse button of its own; using the default key", key_of(row));
            saved->cell[row][PC_BIND_KEYBOARD].own = 0;
            again = 1;
        }
    } while (again);
    tidy(out);
}

/* The name a cell has in the settings file: "" for the default. */
static const char *cell_name(const Table *t, int row, PcBindColumn column) {
    const Cell *c = &t->cell[row][column];

    return c->own ? pc_bind_name(column, input_at(t, row, column, 0)) : "";
}

static void put_into_force(void) {
    int row, column, rows = pc_bindings_rows();

    for (row = 0; row < rows; row++) {
        for (column = 0; column < PC_BIND_COLUMNS; column++) {
            const char *name = cell_name(&table, row, (PcBindColumn)column);
            if (column == PC_BIND_MOUSE && !is_ok(row))
                name = pc_bind_name(column, input_at(&table, row, column, 0));
            if (table.cell[row][column].own == MOVED)
                pc_bind_moved_key(pc_bind_row(row), name);
            else
                pc_bind_apply((PcBindColumn)column, pc_bind_row(row), name);
        }
    }
}

/* The table the settings' lines give. */
static void read_settings(Table *out) {
    static Table saved;
    int row, column, rows = pc_bindings_rows();

    memset(&saved, 0, sizeof(saved));
    for (row = 0; config != NULL && row < rows; row++) {
        for (column = 0; column < PC_BIND_COLUMNS; column++) {
            const char *name = setting(row, (PcBindColumn)column);
            int moved = direction(row, column) && !strncmp(name, "moved:", 6);
            if (moved) name += 6;
            int input = *name != 0 ? pc_bind_input((PcBindColumn)column, name) : PC_BIND_NONE;

            if (*name == 0) continue;
            if (input < 0 || (input != PC_BIND_NONE && pc_bind_refused((PcBindColumn)column, input) != NULL)) {
                warn("invalid %s.%s; using default", section[column], key_of(row));
                continue;
            }
            saved.cell[row][column] = (Cell){moved ? MOVED : CHOSEN, input};
        }
    }
    resolve(&saved, out);
}

static void load(void) {
    read_settings(&table);
    /* A file or scheme change is already in force. Report losses without
     * rewriting the player's settings when switching schemes and back. */
    for (int row = 0; row < pc_bindings_rows(); row++) {
        int missing = lost(&table, row, -1, -1);
        if (!missing) continue;
        char label[16];
        pc_bindings_label(row, label, sizeof(label));
        const char *what = missing == PAD ? "gamepad button" : missing == HAND ? "key or mouse button" : "input";
        warn("%s now has no %s", label, what);
        if (!message[0]) snprintf(message, sizeof(message), "%s has no %s. Check bindings.", label, what);
        else snprintf(message, sizeof(message), "Buttons lost inputs. Check bindings.");
    }
    remember();
    put_into_force();
}

static void take_settings(PcUserConfig *settings, const char *path) {
    memset(available, 0, sizeof(available));
    config = settings;
    config_path = path;
    dirty = 0;
    state = PC_BINDINGS_IDLE;
    message[0] = 0;
}

void pc_bindings_start(PcUserConfig *settings, const char *path) {
    in_launcher = 0;
    take_settings(settings, path);
    load();
}

void pc_bindings_refresh(void) {
    if (in_launcher || config == NULL) return;
    pc_bindings_cancel();
    load();
    pc_bind_let_go();
}

int pc_bindings_save(char *err, size_t size) {
    if (!dirty || config == NULL) return 0;
    if (pc_user_config_save(config_path, config, err, size) != 0) return -1;
    dirty = 0;
    return 0;
}

/* --- texts --- */

void pc_bindings_label(int row, char *out, size_t size) {
    snprintf(out, size, "%s", is_ok(row) ? "OK" : key_of(row));
    if (size > 0) out[0] = (char)toupper((unsigned char)out[0]);
}

static int (*pad_names)(void);

void pc_bindings_pad_names(int (*names)(void)) {
    pad_names = names;
}

/* `brief`: the name for a narrow place, where an input has one. */
static void input_text(PcBindColumn column, int input, int brief, char *out, size_t size) {
    /* the shapes, YBAX, XABY: as the pictures have it now (pc_bindings_pad_names), else by the value of "Button pictures", "Auto" as the shapes */
    static const struct {
        const char *name, *text[3];
    } pad[] = {
        {"a", {"×", "A", "B"}},           {"b", {"○", "B", "A"}},           {"x", {"□", "X", "Y"}},      {"y", {"△", "Y", "X"}},
        {"leftshoulder", {"L1", "LB", "L"}},   {"rightshoulder", {"R1", "RB", "R"}},
        {"left_trigger", {"L2", "LT", "ZL"}},  {"right_trigger", {"R2", "RT", "ZR"}},
        {"back", {"Select", "View", "-"}},     {"start", {"Start", "Menu", "+"}},
        {"leftstick", {"L3", "L3", "L3"}},     {"rightstick", {"R3", "R3", "R3"}},
        {"dpup", {"Up", "Up", "Up"}},          {"dpdown", {"Down", "Down", "Down"}},
        {"dpleft", {"Left", "Left", "Left"}},  {"dpright", {"Right", "Right", "Right"}},
    };
    const char *name = pc_bind_name(column, input);
    int pictures = pad_names != NULL ? pad_names() : pc_option(PC_OPT_BUTTON_PICTURES);
    size_t i;

    if (column != PC_BIND_GAMEPAD) { /* a key and the mouse: the one name the text boxes and START have too (bind.h) */
        PcBindNames names;

        pc_bind_names(column, input, &names);
        snprintf(out, size, "%s", input == PC_BIND_NONE ? "" : brief ? names.brief : names.whole);
        return;
    }
    if (input == PC_BIND_NONE) name = "";
    for (i = 0; i < sizeof(pad) / sizeof(*pad); i++) {
        if (strcmp(name, pad[i].name) == 0) name = pad[i].text[pictures == 1 || pictures == 2 ? pictures : 0];
    }
    if (strncmp(name, "button", 6) == 0) snprintf(out, size, "Button %s", name + 6);
    else snprintf(out, size, "%s", name);
    if (size > 0) out[0] = (char)toupper((unsigned char)out[0]);
}

void pc_bindings_input_text(PcBindColumn column, int input, char *out, size_t size) {
    input_text(column, input, 0, out, size);
}

/* A cell's inputs, one after the other (START has two keys). */
static void inputs_text(const Table *t, int row, PcBindColumn column, int brief, char *out, size_t size) {
    size_t used = 0;
    int n, input;

    out[0] = 0;
    for (n = 0; (input = input_at(t, row, column, n)) != PC_BIND_NONE && used < size; n++) {
        if (n > 0) used += (size_t)snprintf(out + used, size - used, ", ");
        if (used >= size) break;
        input_text(column, input, brief, out + used, size - used);
        used += strlen(out + used);
    }
}

void pc_bindings_cell(int row, PcBindColumn column, PcBindingCell *cell) {
    static const Table defaults;
    int shown = row, usual = row;

    cell->is_default = !table.cell[row][column].own;
    cell->follows = is_ok(row) && column != PC_BIND_MOUSE && cell->is_default;
    if (is_ok(row) && column != PC_BIND_MOUSE) usual = row_of(PC_PAD_CROSS);
    if (cell->follows) shown = usual;
    inputs_text(&table, shown, column, 0, cell->text, sizeof(cell->text));
    inputs_text(&table, shown, column, 1, cell->brief, sizeof(cell->brief));
    if (is_ok(row) && column == PC_BIND_MOUSE && cell->is_default) {    /* until it is changed, Cross's button is OK too */
        int cross = input_at(&table, row_of(PC_PAD_CROSS), column, 0);

        if (cross != PC_BIND_NONE && cross != input_at(&table, row, column, 0)) {
            size_t used = strlen(cell->text);

            used += (size_t)snprintf(cell->text + used, sizeof(cell->text) - used, ", ");
            input_text(column, cross, 0, cell->text + used, sizeof(cell->text) - used);
            used = strlen(cell->brief);
            used += (size_t)snprintf(cell->brief + used, sizeof(cell->brief) - used, ", ");
            input_text(column, cross, 1, cell->brief + used, sizeof(cell->brief) - used);
        }
    }
    /* OK's default is to follow Cross, whatever Cross has now */
    inputs_text(is_ok(row) && usual != row ? &table : &defaults, usual, column, 0, cell->normal, sizeof(cell->normal));
}

const char *pc_bindings_message(void) {
    return message;
}

int pc_bindings_seconds(void) {
    return (pc_capture_left() + 59) / 60;
}

/* --- changes --- */

static int refuse(const char *format, ...) {
    va_list args;

    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    return -1;
}

/* Check a proposed edit before accepting it or offering a swap. */
static int check(const Table *t, int edited, PcBindColumn column, int clear) {
    char label[16];
    int row, rows = pc_bindings_rows();

    for (row = 0; row < rows; row++) {
        if (lost(t, row, clear ? edited : -1, column)) {
            pc_bindings_label(row, label, sizeof(label));
            if (row == edited) {
                if (scheme_2() && pc_bind_row(row) == PC_PAD_R2 && column == PC_BIND_MOUSE)
                    return refuse("Reset L2 first to give R2 the right button.");
                return refuse("Give %s another %s first.", label, column == PC_BIND_GAMEPAD ? "gamepad button" : "key or mouse button");
            }
            return refuse("Used by %s, which has no other. Change %s first.", label, label);
        }
        if (!must_stay(row) || menu_hand(t, row)) continue;
        pc_bindings_label(row, label, sizeof(label));
        return refuse("%s must keep a key or mouse button of its own.", label);
    }
    return 0;
}

/* Writes the cell's line. 1 when that changes it. */
static int write_line(int row, PcBindColumn column) {
    const char *name = cell_name(&table, row, column);
    char *kept = setting(row, column);
    char moved[PC_USER_BINDING_MAX];

    /* A swap on the page can give a direction a non-default key that cannot be inferred from the other lines. */
    if (table.cell[row][column].own == MOVED) {
        snprintf(moved, sizeof(moved), "moved:%s", name);
        name = moved;
    }

    if (strcmp(kept, name) == 0) return 0;
    snprintf(kept, PC_USER_BINDING_MAX, "%s", name);
    dirty = 1;
    return 1;
}

static int same_cell(const Table *a, const Table *b, int row, int column) {
    const Cell *x = &a->cell[row][column], *y = &b->cell[row][column];

    return x->own == y->own && input_at(a, row, column, 0) == input_at(b, row, column, 0);
}

/* The lines the player did not touch stay as they are, a name this program would write differently and a bad one too, as long as the file
 * gives the table all the same. Where it does not (a line was refused or swapped because of one that is now different), the cells in question
 * get their line. Each round writes one line at least that no round writes again. */
static void write_what_differs(void) {
    static Table now;
    int row, column, rows = pc_bindings_rows(), wrote, differs;

    silent = 1;
    do {
        read_settings(&now);
        wrote = differs = 0;
        for (row = 0; row < rows; row++) {
            for (column = 0; column < PC_BIND_COLUMNS; column++) {
                if (same_cell(&now, &table, row, column)) continue;
                differs = 1;
                wrote |= write_line(row, (PcBindColumn)column);
            }
        }
    } while (wrote);
    for (row = 0; differs && row < rows; row++) {    /* they have their lines, and another one is in the way: every cell gets one */
        for (column = 0; column < PC_BIND_COLUMNS; column++) write_line(row, (PcBindColumn)column);
    }
    silent = 0;
}

/* The lines of the cells the last change made different, and of those the player changed: this row (-1: every row) of the column (-1: every
 * column). */
static void write_change(int changed_row, int changed_column) {
    int row, column, rows = pc_bindings_rows();

    for (row = 0; row < rows; row++) {
        for (column = 0; column < PC_BIND_COLUMNS; column++) {
            int touched = (changed_row < 0 || changed_row == row) && (changed_column < 0 || changed_column == column);

            if (touched || !same_cell(&before, &table, row, column)) write_line(row, (PcBindColumn)column);
        }
    }
    write_what_differs();
}

/* Puts the table into force and into the settings; the row and the column as for write_change. */
static void commit(const Table *next, int row, int column) {
    before = table;
    table = *next;
    remember();
    if (!in_launcher) {
        put_into_force();
        pc_bind_let_go();
    }
    state = PC_BINDINGS_IDLE;
    message[0] = 0;
    if (config != NULL) write_change(row, column);
}

/* Gives the cell the input, or its default (`reset`). An input of another row's is asked about first; the other row then gets what the cell had. */
static int give(int row, PcBindColumn column, int input, int reset) {
    Table next = table;
    Cell *c = &next.cell[row][column];
    char label[16];
    int other = holder(&table, column, input, row), had = input_at(&table, row, column, 0), n, left;

    if (paired(&table, row_of(PC_PAD_R2), column) && (pc_bind_row(row) & (PC_PAD_L2 | PC_PAD_R2))) {
        if (reset || input == had) return 0;
        /* L2 keeps right click when R2 moves. It is not free to give away. */
        if (pc_bind_row(row) == PC_PAD_R2) had = PC_BIND_NONE;
    }
    /* Right click belongs to L2. Rejoin it without offering it for trade. */
    if (column == PC_BIND_MOUSE && scheme_2() && pc_bind_row(row) == PC_PAD_R2 &&
        c->own && other == row_of(PC_PAD_L2) && !table.cell[other][column].own) {
        other = -1;
        reset = 1;
    }
    asked_row = row;
    asked_other = other;
    asked_column = column;
    *c = (Cell){1, input};
    if (other >= 0) {
        for (n = 0; had == PC_BIND_NONE && (left = input_at(&table, other, column, n)) != PC_BIND_NONE; n++) {
            if (left != input) had = left;    /* START's other key */
        }
        next.cell[other][column] = (Cell){1, had};
        if (direction(other, column) && had != PC_BIND_NONE) next.cell[other][column].own = MOVED;
    }
    if (reset) {
        c->own = 0;
        for (n = 0; (left = normal(row, column, n)) != PC_BIND_NONE; n++) {
            if (holder(&next, column, left, row) >= 0) *c = (Cell){1, input};    /* START gets back the one that is free */
        }
    }
    tidy(&next);
    if (check(&next, row, column, 0) != 0) return -1;
    if (other < 0) {
        commit(&next, row, column);
        return 0;
    }
    pc_bindings_label(other, label, sizeof(label));
    refuse("Already used by %s.", label);
    answer = next;
    state = PC_BINDINGS_CONFLICT;
    return 0;
}

static int busy(void) {
    if (state != PC_BINDINGS_IDLE) return 1;
    message[0] = 0;
    return 0;
}

int pc_bindings_change(int row, PcBindColumn column) {
    if (busy()) return -1;
    if (pc_capture_start(column) != 0) return refuse("No controller is connected.");
    asked_row = row;
    asked_column = column;
    state = PC_BINDINGS_LET_GO;
    return 0;
}

int pc_bindings_clear(int row, PcBindColumn column) {
    Table next = table;

    if (busy()) return -1;
    next.cell[row][column] = (Cell){1, PC_BIND_NONE};
    tidy(&next);
    if (check(&next, row, column, 1) != 0) return -1;
    commit(&next, row, column);
    return 0;
}

int pc_bindings_reset(int row, PcBindColumn column) {
    if (busy()) return -1;
    return give(row, column, normal(row, column, 0), 1);
}

void pc_bindings_reset_all(void) {
    static const Table defaults;

    if (!busy()) commit(&defaults, -1, -1);
}

PcBindingsState pc_bindings_pass(void) {
    const char *why;
    int input;

    if (state != PC_BINDINGS_LET_GO && state != PC_BINDINGS_LISTENING) return state;
    switch (pc_capture_state(&input)) {
    case PC_CAPTURE_LET_GO:
        break;
    case PC_CAPTURE_LISTENING:
        state = PC_BINDINGS_LISTENING;
        break;
    case PC_CAPTURE_TAKEN:
        pc_capture_stop();
        state = PC_BINDINGS_IDLE;
        why = pc_bind_refused(asked_column, input);
        if (why != NULL) refuse("%s", why);
        else give(asked_row, asked_column, input, 0);
        break;
    default:
        pc_capture_stop();
        state = PC_BINDINGS_IDLE;
        refuse("Nothing changed.");
        break;
    }
    return state;
}

void pc_bindings_answer(int swap) {
    if (state != PC_BINDINGS_CONFLICT) return;
    state = PC_BINDINGS_IDLE;
    message[0] = 0;
    if (swap) commit(&answer, asked_row, asked_column);
}

void pc_bindings_cancel(void) {
    pc_capture_stop();
    state = PC_BINDINGS_IDLE;
    message[0] = 0;
}

/* --- the launcher (bindings_launcher.h) --- */

void pc_bindings_open(PcUserConfig *settings) {
    in_launcher = 1;
    take_settings(settings, NULL);
    silent = 1;    /* the game's start says it */
    read_settings(&table);
    remember();
    silent = 0;
}

static int row_of_button(int button) {
    return row_of(1u << button);
}

/* A cell's inputs by their names in the settings file. */
static const char *names(int row, PcBindColumn column) {
    static char text[2 * PC_USER_BINDING_MAX];
    size_t used = 0;
    int n, input;

    snprintf(text, sizeof(text), "None");
    for (n = 0; (input = input_at(&table, row, column, n)) != PC_BIND_NONE && used < sizeof(text); n++) {
        used += (size_t)snprintf(text + used, sizeof(text) - used, "%s%s", n > 0 ? ", " : "", pc_bind_name(column, input));
    }
    return text;
}

const char *pc_bindings_shown(int button, int gamepad) {
    return names(row_of_button(button), gamepad ? PC_BIND_GAMEPAD : PC_BIND_KEYBOARD);
}

/* The launcher does not ask: an input of another button's is swapped, and the message says so. */
static int give_at_once(int row, PcBindColumn column, int input, int reset) {
    char label[16];

    if (give(row, column, input, reset) != 0) return -1;
    if (state != PC_BINDINGS_CONFLICT) return 0;
    pc_bindings_answer(1);
    pc_bindings_label(asked_other, label, sizeof(label));
    refuse("%s had this input and now has: %s.", label, names(asked_other, column));
    return 0;
}

int pc_bindings_take(int button, int gamepad, int input) {
    PcBindColumn column = gamepad ? PC_BIND_GAMEPAD : PC_BIND_KEYBOARD;
    const char *why = pc_bind_refused(column, input);

    if (busy()) return -1;
    if (why != NULL) return refuse("%s", why);
    return give_at_once(row_of_button(button), column, input, 0);
}

int pc_bindings_put_back(int button, int gamepad) {
    PcBindColumn column = gamepad ? PC_BIND_GAMEPAD : PC_BIND_KEYBOARD;
    int row = row_of_button(button);

    if (busy()) return -1;
    return give_at_once(row, column, normal(row, column, 0), 1);
}

void pc_bindings_put_back_all(void) {
    static const PcBindColumn columns[] = {PC_BIND_KEYBOARD, PC_BIND_GAMEPAD};
    Table next = table;
    size_t i;
    int row;

    if (busy()) return;
    for (i = 0; i < sizeof(columns) / sizeof(*columns); i++) {
        for (row = 0; row < pc_bindings_rows(); row++) next.cell[row][columns[i]].own = 0;
    }
    for (i = 0; i < sizeof(columns) / sizeof(*columns); i++) commit(&next, -1, columns[i]);
}
