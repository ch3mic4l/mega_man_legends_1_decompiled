/* The Key bindings page of the Options screen: cursor, presses and drawing (bindings_page.h) over the model (bindings.h). */
#include "bindings_page.h"
#include "bindings.h"

#include "pad.h"

#include <stdio.h>
#include <string.h>

#define LINE PC_OVERLAY_CELL  /* a line of text, in the game's pixels */
#define GAP 6                 /* between two texts of one line */
#define CELL_MIN 24           /* the least room a cell's text needs */

static const PcOverlayColor bright = {255, 255, 255, 255}, dark = {128, 128, 128, 255}, changed = {255, 216, 96, 255};
static const char *const heads[PC_BIND_COLUMNS] = {"Keyboard", "Mouse", "Controller"};
static const char *const waits[PC_BIND_COLUMNS] = {"Press the new key.", "Press the new mouse button.", "Press the new controller button."};

static struct {
    int line;               /* a row of the model, then Reset all, then Back */
    int column;
    int top;                /* the first row in sight */
    int ask_reset;          /* the question before Reset all is up */
    int yes;                /* the answer under a question's cursor */
    int quiet;              /* the cursor has moved since the model's message */
    PcBindingsState state;  /* as the last pass left it */
} page;

void pc_bindings_page_cursor(int *line, int *column, int *top) {
    *line = page.line;
    *column = page.column;
    *top = page.top;
}

/* --- presses --- */

static void save(void) {
    char err[256];

    if (pc_bindings_save(err, sizeof(err)) != 0) fprintf(stderr, "pc_game: the key bindings were not saved: %s\n", err);
}

static void open_page(void) {
    memset(&page, 0, sizeof(page));
    pc_bindings_cancel();
}

static void close_page(void) {
    pc_bindings_cancel();
    save();
    page.ask_reset = 0;
    page.state = PC_BINDINGS_IDLE;
}

/* A question is up: the model's (a swap) or the page's (Reset all). */
static int asking(void) {
    return page.ask_reset || page.state == PC_BINDINGS_CONFLICT;
}

static void ask(void) {
    page.yes = 0; /* the cursor starts on No */
}

static PcOptionsCue answer(int yes) {
    if (page.ask_reset) {
        page.ask_reset = 0;
        if (yes) pc_bindings_reset_all();
    } else {
        pc_bindings_answer(yes);
    }
    page.state = PC_BINDINGS_IDLE;
    page.quiet = 0;
    save();
    return PC_OPTIONS_CUE_CHANGE;
}

static PcOptionsCue move(int step) {
    int lines = pc_bindings_rows() + 2, rows = lines - 2, shown = rows < PC_BINDINGS_PAGE_SHOWN ? rows : PC_BINDINGS_PAGE_SHOWN;

    page.line = (page.line + step + lines) % lines;
    if (page.line < rows) {
        if (page.line < page.top) page.top = page.line;
        if (page.line >= page.top + shown) page.top = page.line - shown + 1;
    }
    page.quiet = 1;
    return PC_OPTIONS_CUE_MOVE;
}

static PcOptionsCue side(int step) {
    int rows = pc_bindings_rows();

    if (page.line < rows) page.column = (page.column + step + PC_BIND_COLUMNS) % PC_BIND_COLUMNS;
    else page.line = page.line == rows ? rows + 1 : rows;
    page.quiet = 1;
    return PC_OPTIONS_CUE_MOVE;
}

/* What the model made of a change: a question, a refusal with its message, or the change, which is saved at once. */
static PcOptionsCue done(int refused) {
    page.quiet = 0;
    page.state = pc_bindings_pass();
    if (refused) return PC_OPTIONS_CUE_NONE;
    if (page.state == PC_BINDINGS_CONFLICT) ask();
    else save();
    return PC_OPTIONS_CUE_CHANGE;
}

static PcOptionsCue pass(u16 held, u16 pressed, int *stay) {
    PcBindingsState before = page.state;
    int rows = pc_bindings_rows(), waited = before == PC_BINDINGS_LET_GO || before == PC_BINDINGS_LISTENING;
    u16 way;

    page.state = pc_bindings_pass();
    if (page.state == PC_BINDINGS_LET_GO || page.state == PC_BINDINGS_LISTENING) return PC_OPTIONS_CUE_NONE;
    if (waited) { /* the wait ended in this pass: its press is nobody's */
        page.quiet = 0;
        if (page.state == PC_BINDINGS_CONFLICT) ask();
        else save();
        return page.state == PC_BINDINGS_CONFLICT || pc_bindings_message()[0] == 0 ? PC_OPTIONS_CUE_CHANGE : PC_OPTIONS_CUE_NONE;
    }
    if (asking()) {
        /* Up and Down too: a player may clear Left and Right, and the model keeps Up and Down an input (bindings.c, must_stay) */
        if (pressed & (PC_PAD_LEFT | PC_PAD_RIGHT | PC_PAD_UP | PC_PAD_DOWN)) {
            page.yes = !page.yes;
            return PC_OPTIONS_CUE_MOVE;
        }
        if (pressed & PC_PAD_TRIANGLE) return answer(0);
        if (pressed & PC_PAD_CROSS) return answer(page.yes);
        return PC_OPTIONS_CUE_NONE;
    }
    way = pc_options_menu_direction(held, pressed);
    if (way & PC_PAD_UP) return move(-1);
    if (way & PC_PAD_DOWN) return move(1);
    if (way & PC_PAD_LEFT) return side(-1);
    if (way & PC_PAD_RIGHT) return side(1);
    if ((pressed & PC_PAD_TRIANGLE) || ((pressed & PC_PAD_CROSS) && page.line == rows + 1)) {
        close_page();
        *stay = 0;
        return PC_OPTIONS_CUE_CHANGE;
    }
    if ((pressed & PC_PAD_CROSS) && page.line == rows) {
        page.ask_reset = 1;
        ask();
        return PC_OPTIONS_CUE_CHANGE;
    }
    if (page.line >= rows) return PC_OPTIONS_CUE_NONE;
    if (pressed & PC_PAD_CROSS) return done(pc_bindings_change(page.line, (PcBindColumn)page.column) != 0);
    if (pressed & PC_PAD_SQUARE) return done(pc_bindings_clear(page.line, (PcBindColumn)page.column) != 0);
    if (pressed & PC_PAD_SELECT) return done(pc_bindings_reset(page.line, (PcBindColumn)page.column) != 0);
    return PC_OPTIONS_CUE_NONE;
}

/* --- drawing --- */

/* The picture a text of the model stands for at its start (the four shapes, UTF-8), and the bytes it takes; NULL for a letter. */
static const PcOverlayPicture *shape(const PcOptionsIcons *icons, const char *s, size_t *bytes) {
    static const char *const names[4] = {"△", "○", "×", "□"}; /* the order of PcOptionsIcons.own */

    for (int i = 0; i < 4; i++) {
        *bytes = strlen(names[i]);
        if (strncmp(s, names[i], *bytes) == 0) return &icons->own[i];
    }
    return NULL;
}

/* The start of `s` that fits `room`, at x, y: letters, and the shapes as the game's own pictures. Draws nothing without a list. Returns the
 * width it took; *cut = 1 when not all of it fitted. */
static float rich(PcOverlay *o, const PcOverlay *measure, const PcOptionsIcons *icons, float x, float y, PcOverlayColor color, const char *s,
                  float room, int *cut) {
    float used = 0.0f;

    *cut = 0;
    while (*s != 0) {
        char run[PC_OVERLAY_MAX_TEXT];
        size_t n = 0, bytes, fits;
        const PcOverlayPicture *p = shape(icons, s, &bytes);

        if (p != NULL) {
            if (used + LINE > room) break;
            if (o != NULL) pc_options_draw_picture(o, x + used, y, color, p);
            used += LINE;
            s += bytes;
            continue;
        }
        while (s[n] != 0 && n < sizeof(run) - 1 && shape(icons, s + n, &bytes) == NULL) n++;
        for (fits = n; fits > 0; fits--) {
            memcpy(run, s, fits);
            run[fits] = 0;
            if (used + pc_options_draw_width(measure, run) <= room) break;
        }
        if (fits > 0) {
            if (o != NULL) pc_options_draw_text(o, x + used, y, color, run);
            used += pc_options_draw_width(measure, run);
        }
        s += fits;
        if (fits < n) break;
    }
    *cut = *s != 0;
    return used;
}

static float rich_width(const PcOverlay *o, const PcOptionsIcons *icons, const char *s) {
    int cut;

    return rich(NULL, o, icons, 0.0f, 0.0f, bright, s, 100000.0f, &cut);
}

/* Where the columns begin: the cursor's place, a cell's text one cell further right. x[PC_BIND_COLUMNS] is the list's right end. */
static void columns(const PcOverlay *o, const PcOptionsWindow *list, float x[PC_BIND_COLUMNS + 1]) {
    float label = 0.0f, right = (float)(list->x + list->w), first, last;
    char text[16];

    for (int row = 0; row < pc_bindings_rows(); row++) {
        float w;

        pc_bindings_label(row, text, sizeof(text));
        w = pc_options_draw_width(o, text);
        if (w > label) label = w;
    }
    for (int row = 1; row <= pc_bindings_rows(); row++) { /* the head's count stands over the labels and may be the wider */
        float count;

        snprintf(text, sizeof(text), "%d/%d", row, pc_bindings_rows());
        count = pc_options_draw_width(o, text);
        if (count > label) label = count;
    }
    first = pc_options_draw_width(o, heads[0]) + GAP;
    last = pc_options_draw_width(o, heads[PC_BIND_COLUMNS - 1]);
    if (first < LINE + CELL_MIN) first = LINE + CELL_MIN;
    if (last < LINE + CELL_MIN) last = LINE + CELL_MIN;
    x[0] = (float)list->x + label + GAP;
    x[1] = x[0] + first;
    x[2] = right - last;
    x[3] = right;
    if (x[2] - x[1] < LINE + CELL_MIN) { /* a font too wide for the heads: three alike */
        x[1] = x[0] + (right - x[0]) / 3.0f;
        x[2] = x[0] + (right - x[0]) * 2.0f / 3.0f;
    }
}

static const char *or_none(const char *text) {
    return *text != 0 ? text : "-";
}

/* `question`, then Yes and No with the cursor at one of them. */
static void draw_question(PcOverlay *o, const PcOptionsWindow *w, float y, const PcOptionsIcons *icons, const char *question) {
    float x = (float)w->x;

    pc_options_draw_text(o, x, y, bright, question);
    x += pc_options_draw_width(o, question) + 2 * GAP;
    if (page.yes) pc_options_draw_picture(o, x, y, bright, &icons->cursor);
    pc_options_draw_text(o, x + LINE, y, bright, "Yes");
    x += LINE + pc_options_draw_width(o, "Yes") + 2 * GAP;
    if (!page.yes) pc_options_draw_picture(o, x, y, bright, &icons->cursor);
    pc_options_draw_text(o, x + LINE, y, bright, "No");
}

/* A face button as the rows' Controller column draws it (the game's own shape), then what it does. */
static float draw_button(PcOverlay *o, float x, float y, const PcOverlayPicture *p, const char *does) {
    char text[PC_OVERLAY_MAX_TEXT];

    pc_options_draw_picture(o, x, y, bright, p);
    x += LINE;
    snprintf(text, sizeof(text), " %s", does);
    pc_options_draw_text(o, x, y, bright, text);
    return x + pc_options_draw_width(o, text) + 2 * GAP;
}

/* The help of a cell: what the buttons do, and its default. A text the cell had no room for is shown whole. */
static void draw_cell_help(PcOverlay *o, const PcOptionsWindow *w, const PcOptionsIcons *icons, const PcBindingCell *cell, int was_cut) {
    float x = (float)w->x, y = (float)w->y, room = (float)w->w, used;
    int cut, both = 0;

    if (was_cut && strcmp(cell->text, cell->normal) != 0) {
        both = rich_width(o, icons, cell->text) + 2 * GAP + pc_options_draw_width(o, "Default: ") + rich_width(o, icons, or_none(cell->normal)) <= room;
        if (!both) { /* the whole text takes the buttons' line */
            rich(o, o, icons, x, y, bright, cell->text, room, &cut);
            y += LINE;
        }
    }
    if (y == (float)w->y) {
        x = draw_button(o, x, y, &icons->own[2], "change");
        x = draw_button(o, x, y, &icons->own[3], "clear");
        pc_options_draw_text(o, x, y, bright, "Select: reset");
        x = (float)w->x;
        y += LINE;
    }
    if (both) x += rich(o, o, icons, x, y, bright, cell->text, room, &cut) + 2 * GAP;
    pc_options_draw_text(o, x, y, bright, "Default: ");
    used = x - (float)w->x + pc_options_draw_width(o, "Default: ");
    rich(o, o, icons, (float)w->x + used, y, bright, or_none(cell->normal), room - used, &cut);
}

static void draw(PcOverlay *o, const PcOptionsLayout *layout, const PcOptionsIcons *icons) {
    const PcOptionsWindow *list = &layout->list, *help = &layout->help;
    int rows = pc_bindings_rows(), shown = list->h / LINE - 1, waiting = page.state == PC_BINDINGS_LET_GO || page.state == PC_BINDINGS_LISTENING;
    float x[PC_BIND_COLUMNS + 1], y = (float)layout->heading.y + (float)(layout->heading.h - LINE) / 2.0f, bottom;
    PcOverlayColor hand = waiting || asking() ? dark : bright;
    PcBindingCell under = {0};
    char text[PC_OVERLAY_MAX_TEXT];
    int under_cut = 0;

    if (shown > PC_BINDINGS_PAGE_SHOWN) shown = PC_BINDINGS_PAGE_SHOWN;
    if (shown > rows) shown = rows;
    if (shown < 1) shown = 1;
    if (page.top > rows - shown) page.top = rows - shown;
    columns(o, list, x);
    pc_options_draw_window(o, &layout->heading);
    pc_options_draw_window(o, list);
    pc_options_draw_window(o, help);

    /* the table's head */
    snprintf(text, sizeof(text), "%d/%d", page.line + 1, rows); /* the cursor's row; columns() keeps its room */
    if (page.line < rows) pc_options_draw_text(o, (float)list->x, y, bright, text);
    for (int c = 0; c < PC_BIND_COLUMNS; c++) pc_options_draw_text(o, x[c], y, bright, heads[c]);

    for (int i = 0; i < shown; i++) {
        int row = page.top + i;

        y = (float)(list->y + i * LINE);
        pc_bindings_label(row, text, sizeof(text));
        pc_options_draw_text(o, (float)list->x, y, bright, text);
        for (int c = 0; c < PC_BIND_COLUMNS; c++) {
            PcBindingCell cell;
            int cut;

            pc_bindings_cell(row, (PcBindColumn)c, &cell);
            rich(o, o, icons, x[c] + LINE, y, cell.follows ? dark : cell.is_default ? bright : changed, or_none(cell.text), x[c + 1] - x[c] - LINE - 2.0f,
                 &cut);
            if (row != page.line || c != page.column) continue;
            pc_options_draw_picture(o, x[c], y, hand, &icons->cursor);
            under = cell;
            under_cut = cut;
        }
    }
    bottom = (float)(list->y + shown * LINE);
    pc_options_draw_text(o, (float)list->x + LINE, bottom, bright, "Reset all");
    pc_options_draw_text(o, x[1] + LINE, bottom, bright, "Back");
    if (page.line >= rows) pc_options_draw_picture(o, page.line == rows ? (float)list->x : x[1], bottom, hand, &icons->cursor);

    y = (float)help->y;
    if (page.state == PC_BINDINGS_LET_GO) {
        pc_options_draw_text(o, (float)help->x, y, bright, "Let go of everything.");
    } else if (page.state == PC_BINDINGS_LISTENING) {
        pc_options_draw_text(o, (float)help->x, y, bright, waits[page.column]);
        snprintf(text, sizeof(text), "Esc: cancel   %d", pc_bindings_seconds());
        pc_options_draw_text(o, (float)help->x, y + LINE, bright, text);
    } else if (page.state == PC_BINDINGS_CONFLICT) {
        pc_options_draw_text(o, (float)help->x, y, bright, pc_bindings_message());
        draw_question(o, help, y + LINE, icons, "Swap the two?");
    } else if (page.ask_reset) {
        pc_options_draw_text(o, (float)help->x, y, bright, "Every row gets its default back.");
        draw_question(o, help, y + LINE, icons, "Reset all?");
    } else if (pc_bindings_message()[0] != 0 && !page.quiet) {
        pc_options_draw_help(o, help, pc_bindings_message());
    } else if (page.line == rows) {
        pc_options_draw_help(o, help, "Every row gets its default back.");
    } else if (page.line == rows + 1) {
        pc_options_draw_help(o, help, "Back to Controls.");
    } else {
        draw_cell_help(o, help, icons, &under, under_cut);
    }
}

const PcOptionsSubPage pc_bindings_page = {open_page, pass, draw, close_page};
