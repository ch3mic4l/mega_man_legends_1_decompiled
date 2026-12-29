/* The Key bindings page of the Options screen: cursor, presses and drawing (bindings_page.h) over the model (bindings.h). */
#include "bindings_page.h"
#include "bindings.h"

#include "pad.h"

#include <stdio.h>
#include <string.h>

#define LINE PC_OVERLAY_CELL  /* a line of text, in the game's pixels */
#define GAP 6                 /* between two texts of one line */
#define CELL_MIN 24           /* the least room a cell's text needs */
#define CELL_PAD 2            /* between a cell's text and the next column */
#define SMALLEST 8.0f         /* the least height of a text that is made smaller to fit: two thirds of a line */
#define CUT_SIGN ".."         /* ends a text whose end is left out */
#define SLACK 0.01f           /* a width is a sum of fractions */
#define ROWS_MOST 64          /* more rows than the model has */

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

void pc_bindings_page_keep(void) {
    save();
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

static const char *or_none(const char *text) {
    return *text != 0 ? text : "-";
}

/* A text of the model at the line's size: its letters, and a letter cell for each shape. */
static float natural_width(const PcOverlay *o, const PcOptionsIcons *icons, const char *s) {
    float used = 0.0f;

    while (*s != 0) {
        char run[PC_OVERLAY_MAX_TEXT];
        size_t n = 0, bytes;

        if (shape(icons, s, &bytes) != NULL) {
            used += LINE;
            s += bytes;
            continue;
        }
        while (s[n] != 0 && n < sizeof(run) - 1 && shape(icons, s + n, &bytes) == NULL) n++;
        memcpy(run, s, n);
        run[n] = 0;
        used += pc_options_draw_width(o, run);
        s += n;
    }
    return used;
}

/* `s` at x, y in letters `size` high, their feet on the line's: letters, and the shapes as the game's own pictures. A text wider than `room`
 * ends in CUT_SIGN, which says that something is left out: never in the middle without a sign. Returns the width it took; *cut = 1 when
 * not all of it fitted. */
static float rich_sized(PcOverlay *o, const PcOptionsIcons *icons, float x, float y, PcOverlayColor color, const char *s, float size, float room,
                  int *cut) {
    float used = 0.0f, k = size / LINE, sign = pc_options_draw_width(o, CUT_SIGN) * k;
    int whole = natural_width(o, icons, s) * k <= room + SLACK;
    float limit = whole ? room + SLACK : room - sign;

    y += LINE - size;
    *cut = !whole;
    while (*s != 0) {
        char run[PC_OVERLAY_MAX_TEXT];
        size_t n = 0, bytes, fits, most = sizeof(run) - 1 - (whole ? 0 : strlen(CUT_SIGN));
        const PcOverlayPicture *p = shape(icons, s, &bytes);

        if (p != NULL) {
            if (used + size > limit) break;
            pc_options_draw_picture_sized(o, x + used, y, size, color, p);
            used += size;
            s += bytes;
            continue;
        }
        while (s[n] != 0 && n < most && shape(icons, s + n, &bytes) == NULL) n++;
        for (fits = n; fits > 0; fits--) {
            memcpy(run, s, fits);
            run[fits] = 0;
            if (used + pc_options_draw_width(o, run) * k <= limit) break;
        }
        run[fits] = 0;
        s += fits;
        if (fits < n) { /* the letters end here: the sign is part of them, one thing to draw */
            while (fits > 0 && (run[fits - 1] == ' ' || run[fits - 1] == ',')) run[--fits] = 0;
            strcat(run, CUT_SIGN);
            pc_options_draw_text_sized(o, x + used, y, size, color, run);
            return used + pc_options_draw_width(o, run) * k;
        }
        pc_options_draw_text_sized(o, x + used, y, size, color, run);
        used += pc_options_draw_width(o, run) * k;
    }
    if (!whole) {
        pc_options_draw_text_sized(o, x + used, y, size, color, CUT_SIGN);
        used += sign;
    }
    return used;
}

/* A text in `room`: at the line's size when it fits; else in smaller letters, down to SMALLEST; only then with its end left out for
 * CUT_SIGN. *as_it_is = 1 when it stands there whole and at the line's size. */
static float fitted(PcOverlay *o, const PcOptionsIcons *icons, float x, float y, PcOverlayColor color, const char *s, float room, int *as_it_is) {
    float natural = natural_width(o, icons, s), size = LINE, used;
    int cut;

    if (natural > room + SLACK) {
        size = LINE * room / natural;
        if (size < SMALLEST) size = SMALLEST;
    }
    used = rich_sized(o, icons, x, y, color, s, size, room, &cut);
    *as_it_is = size == LINE && !cut;
    return used;
}

/* The n-th input's name of a cell's text ("Enter, Keypad Enter"), with the comma that follows it; 0 when the text has no n-th. A name is
 * never empty, so a comma that begins one is the comma key's name. */
static int part(const char *s, int n, char out[PC_OVERLAY_MAX_TEXT]) {
    for (;; n--) {
        const char *end = *s != 0 ? strstr(s + 1, ", ") : NULL;
        size_t len = end != NULL ? (size_t)(end - s) + 1 : strlen(s);

        if (*s == 0) return 0;
        if (n == 0) {
            if (len > PC_OVERLAY_MAX_TEXT - 1) len = PC_OVERLAY_MAX_TEXT - 1;
            memcpy(out, s, len);
            out[len] = 0;
            return 1;
        }
        if (end == NULL) return 0;
        s = end + 2;
    }
}

/* The widest of a cell's names: what its column must hold at the line's size. */
static float widest_part(const PcOverlay *o, const PcOptionsIcons *icons, const char *s) {
    char name[PC_OVERLAY_MAX_TEXT];
    float most = 0.0f;

    for (int n = 0; part(s, n, name); n++) {
        float w = natural_width(o, icons, name);

        if (w > most) most = w;
    }
    return most;
}

/* The lines a cell takes in `room`: one when its text fits it, else one for each of its names. */
static int cell_lines(const PcOverlay *o, const PcOptionsIcons *icons, const char *s, float room) {
    char name[PC_OVERLAY_MAX_TEXT];
    int n = 0;

    if (natural_width(o, icons, s) <= room + SLACK) return 1;
    while (part(s, n, name)) n++;
    return n > 1 ? n : 1;
}

/* A cell's text in `room`, from y down: on one line when it fits, else its names one under the other, each as fitted() has it.
 * *as_it_is = 1 when every name stands there whole and at the line's size. */
static void draw_cell(PcOverlay *o, const PcOptionsIcons *icons, float x, float y, PcOverlayColor color, const char *s, float room, int *as_it_is) {
    char name[PC_OVERLAY_MAX_TEXT];

    if (cell_lines(o, icons, s, room) == 1) {
        fitted(o, icons, x, y, color, s, room, as_it_is);
        return;
    }
    *as_it_is = 1;
    for (int n = 0; part(s, n, name); n++) {
        int whole;

        fitted(o, icons, x, y + (float)(n * LINE), color, name, room, &whole);
        if (!whole) *as_it_is = 0;
    }
}

/* The columns' widths for cells whose widest names are text[] wide, their letters k of a line high: a column holds the cursor's place, its
 * widest name and CELL_PAD, and its head. The last head ends at the list's end and may begin left of its column, as far as the head
 * before it leaves room (`both`: the two heads side by side), so the last column need not be as wide as its word. Returns their sum. */
static float widths(const float head[PC_BIND_COLUMNS], const float text[PC_BIND_COLUMNS], float both, float k, float w[PC_BIND_COLUMNS]) {
    float sum = 0.0f;

    for (int c = 0; c < PC_BIND_COLUMNS; c++) {
        float least = c < PC_BIND_COLUMNS - 1 ? head[c] : both - w[c - 1];

        w[c] = LINE + k * text[c] + CELL_PAD;
        if (w[c] < LINE + CELL_MIN) w[c] = LINE + CELL_MIN;
        if (w[c] < least) w[c] = least;
        sum += w[c];
    }
    return sum;
}

/* Where the columns begin: the cursor's place, a cell's text one cell further right. x[PC_BIND_COLUMNS] is the list's right end. brief[c]: the
 * column shows the names for a narrow place.
 *
 * One rule for every name (docs/pc-options-pages.md, "Key bindings"): a column is as wide as its head and as the widest name of its cells of
 * all rows, in sight or not. By the brief names first; then a column at a time from the left gets the whole names, where all of a column's
 * still fit. Columns that need more than the list has even by the brief names are as wide as their widest names in letters made smaller
 * by one measure for all (fitted() then draws the names that are too wide that much smaller, the others as they are). Room that is left
 * is the mouse's. */
static void columns(const PcOverlay *o, const PcOptionsIcons *icons, const PcOptionsWindow *list, float x[PC_BIND_COLUMNS + 1],
                    int brief[PC_BIND_COLUMNS]) {
    float label = 0.0f, right = (float)(list->x + list->w), need[PC_BIND_COLUMNS], whole[PC_BIND_COLUMNS], head[PC_BIND_COLUMNS];
    float room, spare, over = 1.0f, both, w[PC_BIND_COLUMNS], k = 1.0f, first, last;
    char text[16];

    for (int row = 0; row < pc_bindings_rows(); row++) {
        float wide;

        pc_bindings_label(row, text, sizeof(text));
        wide = pc_options_draw_width(o, text);
        if (wide > label) label = wide;
    }
    for (int row = 1; row <= pc_bindings_rows(); row++) { /* the head's count stands over the labels and may be the wider */
        float count;

        snprintf(text, sizeof(text), "%d/%d", row, pc_bindings_rows());
        count = pc_options_draw_width(o, text);
        if (count > label) label = count;
    }
    x[0] = (float)list->x + label + GAP;
    x[PC_BIND_COLUMNS] = right;
    room = right - x[0];
    for (int c = 0; c < PC_BIND_COLUMNS; c++) {
        head[c] = pc_options_draw_width(o, heads[c]) + (c < PC_BIND_COLUMNS - 1 ? GAP : 0);
        if (head[c] < LINE + CELL_MIN) head[c] = LINE + CELL_MIN;
        need[c] = whole[c] = 0.0f;
        brief[c] = 1;
        for (int row = 0; row < pc_bindings_rows(); row++) {
            PcBindingCell cell;
            float wide;

            pc_bindings_cell(row, (PcBindColumn)c, &cell);
            wide = widest_part(o, icons, or_none(cell.brief));
            if (wide > need[c]) need[c] = wide;
            wide = widest_part(o, icons, or_none(cell.text));
            if (wide > whole[c]) whole[c] = wide;
        }
    }
    both = head[PC_BIND_COLUMNS - 2] + head[PC_BIND_COLUMNS - 1];
    if (widths(head, need, both, 1.0f, w) <= room + SLACK) {
        for (int c = 0; c < PC_BIND_COLUMNS; c++) { /* the whole names, where a column's all fit */
            float kept = need[c];

            need[c] = whole[c];
            if (widths(head, need, both, 1.0f, w) <= room + SLACK) brief[c] = 0;
            else need[c] = kept;
        }
    } else {
        float low = SMALLEST / LINE; /* `over`: letters that high need over the room */

        for (int i = 0; i < 16; i++) { /* the largest letters with which the widest names fit */
            k = (low + over) / 2.0f;
            if (widths(head, need, both, k, w) <= room + SLACK) low = k;
            else over = k;
        }
        k = low;
    }
    spare = room - widths(head, need, both, k, w);
    if (spare < -SLACK) { /* a font too wide for the heads, or names too wide in the smallest letters: three alike */
        x[1] = x[0] + room / 3.0f;
        x[2] = x[0] + room * 2.0f / 3.0f;
        return;
    }
    first = w[0];
    last = w[PC_BIND_COLUMNS - 1];
    x[1] = x[0] + first;
    x[2] = right - last; /* the room that is left is the mouse's */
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

/* The help of a cell: what the buttons do, and its default. `was_cut`: the cell does not show its inputs by their whole names at the line's
 * size (brief names, smaller letters or an end left out); the help then has them so. */
static void draw_cell_help(PcOverlay *o, const PcOptionsWindow *w, const PcOptionsIcons *icons, const PcBindingCell *cell, int was_cut) {
    float x = (float)w->x, y = (float)w->y, room = (float)w->w, used;
    int cut, both = 0; /* what fitted() says of the help's own texts is not asked */

    if (was_cut && strcmp(cell->text, cell->normal) != 0) {
        both = natural_width(o, icons, cell->text) + 2 * GAP + pc_options_draw_width(o, "Default: ") + natural_width(o, icons, or_none(cell->normal)) <= room;
        if (!both) { /* the whole text takes the buttons' line */
            fitted(o, icons, x, y, bright, cell->text, room, &cut);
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
    if (both) x += fitted(o, icons, x, y, bright, cell->text, room, &cut) + 2 * GAP;
    pc_options_draw_text(o, x, y, bright, "Default: ");
    used = x - (float)w->x + pc_options_draw_width(o, "Default: ");
    fitted(o, icons, (float)w->x + used, y, bright, or_none(cell->normal), room - used, &cut);
}

static void draw(PcOverlay *o, const PcOptionsLayout *layout, const PcOptionsIcons *icons) {
    const PcOptionsWindow *list = &layout->list, *help = &layout->help;
    int rows = pc_bindings_rows(), shown = list->h / LINE - 1, waiting = page.state == PC_BINDINGS_LET_GO || page.state == PC_BINDINGS_LISTENING;
    float x[PC_BIND_COLUMNS + 1], y = (float)layout->heading.y + (float)(layout->heading.h - LINE) / 2.0f, bottom, last;
    int brief[PC_BIND_COLUMNS], lines = 0, high[ROWS_MOST] = {0}, last_top;
    PcOverlayColor hand = waiting || asking() ? dark : bright;
    PcBindingCell under = {0};
    char text[PC_OVERLAY_MAX_TEXT];
    int under_cut = 0;

    if (shown > PC_BINDINGS_PAGE_SHOWN) shown = PC_BINDINGS_PAGE_SHOWN;
    if (shown > rows) shown = rows;
    if (shown < 1) shown = 1;
    if (rows > ROWS_MOST) rows = ROWS_MOST;
    columns(o, icons, list, x, brief);
    pc_options_draw_window(o, &layout->heading);
    pc_options_draw_window(o, list);
    pc_options_draw_window(o, help);

    /* the table's head */
    snprintf(text, sizeof(text), "%d/%d", page.line + 1, rows); /* the cursor's row; columns() keeps its room */
    if (page.line < rows) pc_options_draw_text(o, (float)list->x, y, bright, text);
    last = x[PC_BIND_COLUMNS] - pc_options_draw_width(o, heads[PC_BIND_COLUMNS - 1]); /* the last head ends at the list's end (columns()) */
    for (int c = 0; c < PC_BIND_COLUMNS; c++) pc_options_draw_text(o, c == PC_BIND_COLUMNS - 1 && last < x[c] ? last : x[c], y, bright, heads[c]);

    /* a row is as high as its highest cell: two names that have no room side by side stand one under the other. The rows from the top
     * one on that fit the list's lines are in sight, and the cursor's is one of them */
    for (int row = 0; row < rows; row++) {
        high[row] = 1;
        for (int c = 0; c < PC_BIND_COLUMNS; c++) {
            PcBindingCell cell;
            int n;

            pc_bindings_cell(row, (PcBindColumn)c, &cell);
            n = cell_lines(o, icons, or_none(brief[c] ? cell.brief : cell.text), x[c + 1] - x[c] - LINE - CELL_PAD);
            if (n > high[row]) high[row] = n;
        }
    }
    for (last_top = rows; last_top > 0 && lines + high[last_top - 1] <= shown; last_top--) lines += high[last_top - 1];
    if (page.top > last_top) page.top = last_top; /* the last rows fill the list, by their lines: the cursor on Reset all leaves the last row in sight */
    lines = 0;
    for (int row = page.top; page.line < rows && row <= page.line; row++) lines += high[row];
    while (lines > shown && page.top < page.line) lines -= high[page.top++];
    lines = 0;
    for (int row = page.top; row < rows && lines + high[row] <= shown; lines += high[row++]) {
        y = (float)(list->y + lines * LINE);
        pc_bindings_label(row, text, sizeof(text));
        pc_options_draw_text(o, (float)list->x, y, bright, text);
        for (int c = 0; c < PC_BIND_COLUMNS; c++) {
            PcBindingCell cell;
            int as_it_is;

            pc_bindings_cell(row, (PcBindColumn)c, &cell);
            draw_cell(o, icons, x[c] + LINE, y, cell.follows ? dark : cell.is_default ? bright : changed, or_none(brief[c] ? cell.brief : cell.text),
                      x[c + 1] - x[c] - LINE - CELL_PAD, &as_it_is);
            if (row != page.line || c != page.column) continue;
            pc_options_draw_picture(o, x[c], y, hand, &icons->cursor);
            under = cell;
            under_cut = !as_it_is || strcmp(brief[c] ? cell.brief : cell.text, cell.text) != 0;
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
