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

static PcBindingsState state;
static char message[96];
static int asked_row;
static PcBindColumn asked_column;
static Table answer;                    /* the table after a swap */

/* The option's state, in one place. Scheme 2.0 fires with the left mouse button and locks on (the game's L2) with the right one. */
static int scheme_2(void) {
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
    return pc_bind_default(column, pc_bind_row(row), n);
}

/* The n-th input of a cell; OK's own only, not the one it follows. */
static int input_at(const Table *t, int row, PcBindColumn column, int n) {
    const Cell *c = &t->cell[row][column];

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

            if (!is_ok(row) && c->own && c->input == normal(row, column, 0) && normal(row, column, 1) == PC_BIND_NONE) c->own = 0;
        }
        if (column != PC_BIND_MOUSE && t->cell[ok][column].own && has(t, cross, column, t->cell[ok][column].input)) t->cell[ok][column].own = 0;
    }
}

/* An input on a device that is always there. A gamepad can be unplugged, so it does not count here. */
static int at_hand(const Table *t, int row) {
    return input_at(t, row, PC_BIND_KEYBOARD, 0) != PC_BIND_NONE || input_at(t, row, PC_BIND_MOUSE, 0) != PC_BIND_NONE;
}

/* The game's menus: Cross confirms, Triangle goes back, Up and Down reach the other lines (this page's "Reset all" too). */
static int must_stay(int row) {
    u32 bit = pc_bind_row(row);

    return is_cross(row) || bit == PC_PAD_TRIANGLE || bit == PC_PAD_UP || bit == PC_PAD_DOWN;
}

/* The row works in a menu without a gamepad: a mouse button that is OK as well confirms there, whatever else it is. */
static int menu_hand(const Table *t, int row) {
    int mouse = input_at(t, row, PC_BIND_MOUSE, 0);

    if (input_at(t, row, PC_BIND_KEYBOARD, 0) != PC_BIND_NONE) return 1;
    return mouse != PC_BIND_NONE && (is_cross(row) || !has(t, row_of(PC_INPUT_OK_BIT), PC_BIND_MOUSE, mouse));
}

/* --- the settings --- */

static void warn(const char *format, ...) {
    va_list args;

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
    c->own = 1;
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

static void resolve(Table *saved) {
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
        table = *saved;
        again = 0;
        for (column = 0; column < PC_BIND_COLUMNS && !again; column++) {
            for (row = 0; row < rows && !again; row++) {
                if (saved->cell[row][column].own || is_ok(row) || displace(&table, saved, row, column, &end) == 0) continue;
                twice(saved, end, column);
                again = 1;
            }
        }
        for (row = 0; row < rows && !again; row++) {
            if (!must_stay(row) || menu_hand(&table, row)) continue;
            warn("%s has no key or mouse button of its own; using the default key", key_of(row));
            saved->cell[row][PC_BIND_KEYBOARD].own = 0;
            again = 1;
        }
    } while (again);
    tidy(&table);
}

/* The name a cell has in the settings file: "" for the default. */
static const char *cell_name(const Table *t, int row, PcBindColumn column) {
    const Cell *c = &t->cell[row][column];

    return c->own ? pc_bind_name(column, c->input) : "";
}

static void put_into_force(void) {
    int row, column, rows = pc_bindings_rows();

    for (row = 0; row < rows; row++) {
        for (column = 0; column < PC_BIND_COLUMNS; column++) {
            const char *name = cell_name(&table, row, (PcBindColumn)column);
            int input = normal(row, (PcBindColumn)column, 0);

            /* a default that is this file's, not the input layer's */
            if (*name == 0 && input != pc_bind_default((PcBindColumn)column, pc_bind_row(row), 0)) name = pc_bind_name((PcBindColumn)column, input);
            pc_bind_apply((PcBindColumn)column, pc_bind_row(row), name);
        }
    }
}

static void load(void) {
    static Table saved;
    int row, column, rows = pc_bindings_rows();

    memset(&saved, 0, sizeof(saved));
    for (row = 0; config != NULL && row < rows; row++) {
        for (column = 0; column < PC_BIND_COLUMNS; column++) {
            const char *name = setting(row, (PcBindColumn)column);
            int input = *name != 0 ? pc_bind_input((PcBindColumn)column, name) : PC_BIND_NONE;

            if (*name == 0) continue;
            if (input < 0 || (input != PC_BIND_NONE && pc_bind_refused((PcBindColumn)column, input) != NULL)) {
                warn("invalid %s.%s; using default", section[column], key_of(row));
                continue;
            }
            saved.cell[row][column] = (Cell){1, input};
        }
    }
    resolve(&saved);
    put_into_force();
}

void pc_bindings_start(PcUserConfig *settings, const char *path) {
    config = settings;
    config_path = path;
    dirty = 0;
    state = PC_BINDINGS_IDLE;
    message[0] = 0;
    load();
}

void pc_bindings_refresh(void) {
    pc_bindings_cancel();
    if (config != NULL) load();
    else put_into_force();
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

void pc_bindings_input_text(PcBindColumn column, int input, char *out, size_t size) {
    /* by the value of "Button pictures": the shapes, YBAX, XABY. "Auto" has the shapes until the pictures know the gamepad's type. */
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
    static const struct {
        const char *name, *text;
    } mouse[] = {
        {"left", "Left button"}, {"middle", "Middle button"}, {"right", "Right button"}, {"x1", "Side button 1"}, {"x2", "Side button 2"},
        {"wheel_up", "Wheel up"}, {"wheel_down", "Wheel down"},
    };
    const char *name = pc_bind_name(column, input);
    int pictures = pc_option(PC_OPT_BUTTON_PICTURES);
    size_t i;

    if (input == PC_BIND_NONE) name = "";
    for (i = 0; column == PC_BIND_GAMEPAD && i < sizeof(pad) / sizeof(*pad); i++) {
        if (strcmp(name, pad[i].name) == 0) name = pad[i].text[pictures == 1 || pictures == 2 ? pictures : 0];
    }
    for (i = 0; column == PC_BIND_MOUSE && i < sizeof(mouse) / sizeof(*mouse); i++) {
        if (strcmp(name, mouse[i].name) == 0) name = mouse[i].text;
    }
    if (column != PC_BIND_KEYBOARD && strncmp(name, "button", 6) == 0) snprintf(out, size, "Button %s", name + 6);
    else snprintf(out, size, "%s", name);
    if (size > 0 && column != PC_BIND_KEYBOARD) out[0] = (char)toupper((unsigned char)out[0]);
}

/* A cell's inputs, one after the other (START has two keys). */
static void inputs_text(const Table *t, int row, PcBindColumn column, char *out, size_t size) {
    size_t used = 0;
    int n, input;

    out[0] = 0;
    for (n = 0; (input = input_at(t, row, column, n)) != PC_BIND_NONE && used < size; n++) {
        if (n > 0) used += (size_t)snprintf(out + used, size - used, ", ");
        if (used >= size) break;
        pc_bindings_input_text(column, input, out + used, size - used);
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
    inputs_text(&table, shown, column, cell->text, sizeof(cell->text));
    if (is_ok(row) && column == PC_BIND_MOUSE && cell->is_default) {    /* until it is changed, Cross's button is OK too */
        int cross = input_at(&table, row_of(PC_PAD_CROSS), column, 0);
        size_t used = strlen(cell->text);

        if (cross != PC_BIND_NONE && cross != input_at(&table, row, column, 0)) {
            used += (size_t)snprintf(cell->text + used, sizeof(cell->text) - used, ", ");
            pc_bindings_input_text(column, cross, cell->text + used, sizeof(cell->text) - used);
        }
    }
    /* OK's default is to follow Cross, whatever Cross has now */
    inputs_text(usual != row ? &table : &defaults, usual, column, cell->normal, sizeof(cell->normal));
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

/* 0 when the player can still use a menu. */
static int check(const Table *t) {
    char label[16];
    int row, rows = pc_bindings_rows();

    for (row = 0; row < rows; row++) {
        if (!must_stay(row) || menu_hand(t, row)) continue;
        pc_bindings_label(row, label, sizeof(label));
        return refuse("%s must keep a key or mouse button of its own.", label);
    }
    return 0;
}

static void commit(const Table *next) {
    int row, column, rows = pc_bindings_rows();

    table = *next;
    put_into_force();
    pc_bind_let_go();
    state = PC_BINDINGS_IDLE;
    message[0] = 0;
    if (config == NULL) return;
    for (row = 0; row < rows; row++) {
        for (column = 0; column < PC_BIND_COLUMNS; column++) {
            const char *name = cell_name(&table, row, (PcBindColumn)column);
            char *kept = setting(row, (PcBindColumn)column);

            if (strcmp(kept, name) == 0) continue;
            snprintf(kept, PC_USER_BINDING_MAX, "%s", name);
            dirty = 1;
        }
    }
}

/* Gives the cell the input, or its default (`reset`). An input of another row's is asked about first; the other row then gets what the cell had. */
static int give(int row, PcBindColumn column, int input, int reset) {
    Table next = table;
    Cell *c = &next.cell[row][column];
    char label[16];
    int other = holder(&table, column, input, row), had = input_at(&table, row, column, 0), n, left;

    *c = (Cell){1, input};
    if (other >= 0) {
        for (n = 0; had == PC_BIND_NONE && (left = input_at(&table, other, column, n)) != PC_BIND_NONE; n++) {
            if (left != input) had = left;    /* START's other key */
        }
        next.cell[other][column] = (Cell){1, had};
    }
    if (reset) {
        c->own = 0;
        for (n = 0; (left = normal(row, column, n)) != PC_BIND_NONE; n++) {
            if (holder(&next, column, left, row) >= 0) *c = (Cell){1, input};    /* START gets back the one that is free */
        }
    }
    tidy(&next);
    if (other >= 0) {
        pc_bindings_label(other, label, sizeof(label));
        /* the keyboard and the mouse stand for each other, the gamepad for itself */
        if (column == PC_BIND_GAMEPAD ? input_at(&next, other, column, 0) == PC_BIND_NONE : at_hand(&table, other) && !at_hand(&next, other)) {
            return refuse("Used by %s, which has no other. Change %s first.", label, label);
        }
    }
    if (check(&next) != 0) return -1;
    if (other < 0) {
        commit(&next);
        return 0;
    }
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
    if (check(&next) != 0) return -1;
    commit(&next);
    return 0;
}

int pc_bindings_reset(int row, PcBindColumn column) {
    if (busy()) return -1;
    return give(row, column, normal(row, column, 0), 1);
}

void pc_bindings_reset_all(void) {
    static const Table defaults;

    if (!busy()) commit(&defaults);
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
    if (swap) commit(&answer);
}

void pc_bindings_cancel(void) {
    pc_capture_stop();
    state = PC_BINDINGS_IDLE;
    message[0] = 0;
}
