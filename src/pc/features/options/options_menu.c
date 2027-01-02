/* The new pages of the game's Options screen: page, cursor, presses and drawing (options_menu.h). */
#include "options_menu.h"

#include "pad.h"
#include "../aim/crosshair.h"

#include <stdio.h>
#include <string.h>

/* As the game's own list: a held direction repeats after 13 passes, then every second one (Moji_draw_AD_choice_toggle_cursor). */
#define REPEAT_AFTER 13
#define DIRECTIONS (PC_PAD_UP | PC_PAD_DOWN | PC_PAD_LEFT | PC_PAD_RIGHT)

#define LINE PC_OVERLAY_CELL  /* a line of text, in the game's pixels */
#define GAP 6                 /* between two texts of one line */
#define TITLE_X 104           /* from the heading's left to the game's word "Options" */
#define BAR_W 60
#define BAR_H 4
#define POSITION_W 1          /* the bar beside a page with more rows than lines */
#define NUMBER_W 18           /* room for "10" beside the bar */

static const PcOverlayColor bright = {255, 255, 255, 255}, dark = {128, 128, 128, 255}; /* the game's shades 0x80 and 0x40 */

static struct {
    int page, cursor;
    int repeat; /* passes the direction has been held */
    void (*changed)(PcOptionId id);
    const PcOptionsSubPage *sub[PC_OPT_COUNT];
    const PcOptionsSubPage *up; /* the row's own page that is open, or NULL */
} menu;

/* --- the rows of a page --- */

static int row_at(int page, int index) {
    for (int i = 0; i < PC_OPT_COUNT; i++) {
        PcOptionId id = pc_option_in_menu(i);

        if ((int)pc_option_row(id)->page == page - 1 && pc_option_shown(id) && index-- == 0) return (int)id;
    }
    return -1;
}

static int row_count(int page) {
    int n = 0;

    while (row_at(page, n) >= 0) n++;
    return n;
}

void pc_options_menu_open(void) {
    if (menu.up != NULL) menu.up->close();
    menu.up = NULL;
    menu.page = menu.cursor = menu.repeat = 0;
}

void pc_options_menu_sub_page(PcOptionId row, const PcOptionsSubPage *page) {
    menu.sub[row] = page;
}

int pc_options_menu_sub(void) {
    return menu.up != NULL;
}

int pc_options_menu_page(void) {
    return menu.page;
}

int pc_options_menu_row(void) {
    return menu.page == 0 ? -1 : row_at(menu.page, menu.cursor);
}

void pc_options_menu_on_change(void (*changed)(PcOptionId id)) {
    menu.changed = changed;
}

/* --- presses --- */

static PcOptionsCue set(PcOptionId id, int value) {
    int before = pc_option_stored(id);

    if (pc_option_reason(id) != NULL || value == before || pc_option_set(id, value) != 0) return PC_OPTIONS_CUE_NONE;
    if (menu.changed != NULL) menu.changed(id);
    return PC_OPTIONS_CUE_CHANGE;
}

/* FSR 2.3 or 3.1 is in force, which 60 FPS excludes. */
static int sixty_shut_out(void) {
    return pc_option_stored(PC_OPT_FRAME_RATE) != 1 && pc_option(PC_OPT_UPSCALER) >= 2;
}

/* The next value on that side which the page offers; one past the end, which the table refuses, when there is none. */
static int beside(PcOptionId id, int value, int step) {
    const PcOptionRow *row = pc_option_row(id);

    do value += step;
    while (value >= row->low && value <= row->high &&
           (!pc_option_value_shown(id, value) ||
            (id == PC_OPT_UPSCALER && value >= 2 && pc_option_value_reason(id, value)) ||
            (id == PC_OPT_FRAME_RATE && value == 1 && sixty_shut_out())));     /* taking it would switch FSR off unasked */
    return value;
}

static PcOptionsCue move(int step) {
    int n = row_count(menu.page);

    menu.cursor = (menu.cursor + step + n) % n;
    return PC_OPTIONS_CUE_MOVE;
}

/* The direction that counts in this pass, or 0. */
static u16 direction(u16 held, u16 pressed) {
    if (pressed & DIRECTIONS) {
        menu.repeat = 0;
        return pressed & DIRECTIONS;
    }
    if ((held & DIRECTIONS) == 0) {
        menu.repeat = 0;
        return 0;
    }
    if (menu.repeat < REPEAT_AFTER) {
        menu.repeat++;
        return 0;
    }
    menu.repeat = REPEAT_AFTER - 1;
    return held & DIRECTIONS;
}

PcOptionsCue pc_options_menu_pass(u16 held, u16 pressed) {
    u16 turn = pressed & (PC_PAD_L2 | PC_PAD_R2), way;
    PcOptionId id;
    const PcOptionRow *row;
    int value;

    if (menu.up != NULL) {
        int stay = 1;
        PcOptionsCue cue = menu.up->pass(held, pressed, &stay);

        if (!stay) menu.up = NULL;
        return cue;
    }
    if (turn == PC_PAD_L2 || turn == PC_PAD_R2) {
        menu.page = (menu.page + (turn == PC_PAD_R2 ? 1 : PC_OPTIONS_PAGES - 1)) % PC_OPTIONS_PAGES;
        menu.cursor = menu.repeat = 0;
        return PC_OPTIONS_CUE_CHANGE;
    }
    if (menu.page == 0) return PC_OPTIONS_CUE_NONE;
    way = direction(held, pressed);
    if (way & PC_PAD_UP) return move(-1);
    if (way & PC_PAD_DOWN) return move(1);
    id = (PcOptionId)pc_options_menu_row();
    row = pc_option_row(id);
    value = pc_option_stored(id);
    if (way & PC_PAD_LEFT) return set(id, beside(id, value, -1)); /* the table refuses a value past either end */
    if (way & PC_PAD_RIGHT) return set(id, beside(id, value, 1));
    if ((pressed & PC_PAD_CROSS) && row->kind == PC_OPTION_ACTION) {
        if (menu.sub[id] == NULL || pc_option_reason(id) != NULL) return PC_OPTIONS_CUE_NONE;
        menu.up = menu.sub[id];
        menu.repeat = 0;
        menu.up->open();
        return PC_OPTIONS_CUE_CHANGE;
    }
    if (pressed & PC_PAD_CROSS) {
        int next = beside(id, value, 1);

        return set(id, next <= row->high ? next : row->low); /* the first value is always offered */
    }
    return PC_OPTIONS_CUE_NONE;
}

/* --- drawing --- */

/* A place for an item w x h whose top left corner is x, y, in the game's pixels. It is given from the picture's middle, so the page stays
 * there when the picture is stretched. The hundredth keeps an odd width from being rounded away from its pixel. */
static PcOverlayPlace at(float x, float y, float w, float h) {
    return (PcOverlayPlace){PC_OVERLAY_CENTRE, (x + w / 2.0f - 160.0f + 0.01f) * PC_OVERLAY_GAME_PIXEL,
                            (y + h / 2.0f - PC_OVERLAY_GAME_LINES / 2.0f + 0.01f) * PC_OVERLAY_GAME_PIXEL};
}

static float width(const PcOverlay *o, const char *text) {
    return pc_overlay_text_width(o->font, PC_OVERLAY_GAME_TEXT, text) * PC_OVERLAY_GAME_LINES;
}

static void text(PcOverlay *o, float x, float y, PcOverlayColor color, const char *s) {
    if (*s != 0) pc_overlay_text(o, at(x, y, width(o, s), LINE), PC_OVERLAY_GAME_TEXT, color, s);
}

/* One line high, however many pixels it has. */
static float picture_width(const PcOverlayPicture *p) {
    return (float)p->w * LINE / (float)p->h;
}

static void picture(PcOverlay *o, float x, float y, PcOverlayColor color, const PcOverlayPicture *p) {
    if (p->rgba != NULL) {
        float w = picture_width(p);

        pc_overlay_picture(o, at(x, y, w, LINE), w * PC_OVERLAY_GAME_PIXEL, LINE * PC_OVERLAY_GAME_PIXEL, p, color);
    }
}

static void box(PcOverlay *o, float x, float y, float w, PcOverlayColor color) {
    pc_overlay_box(o, at(x, y, w, BAR_H), w * PC_OVERLAY_GAME_PIXEL, BAR_H * PC_OVERLAY_GAME_PIXEL, 0.0f, color);
}

static void window(PcOverlay *o, const PcOptionsWindow *w) {
    float full_w = (float)(w->w + 2 * w->margin), full_h = (float)(w->h + 2 * w->margin);

    pc_overlay_window(o, at((float)(w->x - w->margin), (float)(w->y - w->margin), full_w, full_h), full_w * PC_OVERLAY_GAME_PIXEL,
                      full_h * PC_OVERLAY_GAME_PIXEL);
}

/* The heading's text around the game's "Options", which stands in the middle: "L2 General" at the left, "1/4 R2" at the right. */
static void draw_place(PcOverlay *o, const PcOptionsWindow *w, const PcOptionsIcons *icons) {
    char line[PC_OVERLAY_MAX_TEXT];
    float y = (float)w->y + (float)(w->h - LINE) / 2.0f, right = (float)(w->x + w->w);
    if (icons->keys) {
        const Glyph *l = icons->keys + 5, *r = icons->keys + 7;
        const char *page = menu.page == 0 ? "General" : pc_option_page_name((PcOptionPage)(menu.page - 1));
        float x = (float)w->x;
        snprintf(line, sizeof(line), "%d/%d", menu.page + 1, PC_OPTIONS_PAGES);
        if (width(o, l->name) + GAP + width(o, page) < TITLE_X &&
            width(o, r->name) + GAP + width(o, line) < w->w - TITLE_X - width(o, "Options")) {
            text(o, x, y, bright, l->name);
            text(o, x + width(o, l->name) + GAP, y, bright, page);
            text(o, right - width(o, r->name) - GAP - width(o, line), y, bright, line);
            text(o, right - width(o, r->name), y, bright, r->name);
        } else {
            PcOptionsWindow strip = {w->x, w->y - 24, w->w, LINE, w->margin};
            int compact = width(o, l->name) + GAP + width(o, r->name) > w->w;
            const char *next = compact ? r->compact : r->name;
            window(o, &strip);
            text(o, x, (float)strip.y, bright, compact ? l->compact : l->name);
            text(o, right - width(o, next), (float)strip.y, bright, next);
            text(o, x, y, bright, page);
            text(o, right - width(o, line), y, bright, line);
        }
        return;
    }

    picture(o, (float)w->x, y, bright, &icons->l2);
    text(o, (float)(w->x + LINE + GAP), y, bright, menu.page == 0 ? "General" : pc_option_page_name((PcOptionPage)(menu.page - 1)));
    snprintf(line, sizeof(line), "%d/%d", menu.page + 1, PC_OPTIONS_PAGES);
    text(o, right - LINE - GAP - width(o, line), y, bright, line);
    picture(o, right - LINE, y, bright, &icons->r2);
}

/* A value too long for its line loses what stands in brackets; the help then shows it whole. */
static int shorten(const PcOverlay *o, char *out, size_t size, const char *value, float room) {
    char *cut;

    snprintf(out, size, "%s", value);
    if (width(o, out) <= room || (cut = strstr(out, " (")) == NULL) return 0;
    *cut = 0;
    return 1;
}

static void draw_help(PcOverlay *o, const PcOptionsWindow *w, const char *help) {
    float y = (float)w->y;

    for (int line = 0; line < w->h / LINE && *help != 0; line++, y += LINE) {
        char part[PC_OVERLAY_MAX_TEXT];
        size_t n = strlen(help), fits;

        /* the longest start of the text that ends at a word and fits */
        for (fits = n; fits > 0; fits--) {
            if (fits >= sizeof(part) || (help[fits] != 0 && help[fits] != ' ')) continue;
            memcpy(part, help, fits);
            part[fits] = 0;
            if (width(o, part) <= (float)w->w) break;
        }
        if (fits == 0) return;
        text(o, (float)w->x, y, bright, part);
        help += fits;
        help += *help == ' ';
    }
}

/* The row's value, right-aligned. Returns the help it asks for, or NULL. */
static const char *draw_value(PcOverlay *o, const PcOptionsWindow *w, float y, PcOptionId id, const PcOptionsIcons *icons) {
    const PcOptionRow *row = pc_option_row(id);
    int greyed = pc_option_reason(id) != NULL, value = greyed ? pc_option(id) : pc_option_stored(id);
    PcOverlayColor color = pc_option_value_reason(id, value) != NULL ? dark : bright;
    float right = (float)(w->x + w->w);
    char line[PC_OVERLAY_MAX_TEXT];

    switch (row->kind) {
    case PC_OPTION_TOGGLE:
        text(o, right - width(o, "On"), y, value ? color : dark, "On");
        text(o, right - width(o, "On") - 2 * GAP - width(o, "Off"), y, value ? dark : color, "Off");
        break;
    case PC_OPTION_RANGE:
        snprintf(line, sizeof(line), "%d", value);
        text(o, right - width(o, line), y, color, line);
        right -= NUMBER_W + BAR_W;
        y += (float)(LINE - BAR_H) / 2.0f;
        box(o, right, y, BAR_W, (PcOverlayColor){64, 64, 64, 255});
        box(o, right, y, (float)(BAR_W * (value - row->low + 1)) / (float)(row->high - row->low + 1), color);
        break;
    case PC_OPTION_CHOICE:
        if ((unsigned char)row->values[value].text[0] >= 0x80) { /* the four shapes, which are pictures in the game's font */
            if (icons->keys) text(o, right - width(o, "Shapes"), y, color, "Shapes");
            else picture(o, right - picture_width(&icons->shapes), y, color, &icons->shapes);
        } else {
            int cut = shorten(o, line, sizeof(line), row->values[value].text, (float)w->w - LINE - width(o, row->label) - GAP);

            text(o, right - width(o, line), y, color, line);
            if (cut) return row->values[value].text;
        }
        break;
    case PC_OPTION_ACTION:
        break;
    }
    return NULL;
}

/* Which part of the page is on show: a thin bar in the window's right margin. */
static void draw_position(PcOverlay *o, const PcOptionsWindow *w, int first, int shown, int n) {
    float x = (float)(w->x + w->w) + (float)(w->margin - POSITION_W) / 2.0f, line = (float)w->h / (float)n;
    float y = (float)w->y + line * (float)first, h = line * (float)shown;

    pc_overlay_box(o, at(x, (float)w->y, POSITION_W, (float)w->h), POSITION_W * PC_OVERLAY_GAME_PIXEL, (float)w->h * PC_OVERLAY_GAME_PIXEL,
                   0.0f, (PcOverlayColor){64, 64, 64, 255});
    pc_overlay_box(o, at(x, y, POSITION_W, h), POSITION_W * PC_OVERLAY_GAME_PIXEL, h * PC_OVERLAY_GAME_PIXEL, 0.0f, bright);
}

static void help_line(PcOverlay *o, const PcOptionsWindow *w, int line, PcOverlayColor color, const char *s) {
    float span = width(o, s);
    float size = span > w->w ? LINE * (float)w->w / span : LINE;
    pc_options_draw_text_sized(o, (float)w->x, (float)(w->y + line * LINE), size, color, s);
}

static const char *short_reason(const char *why) {
    if (!strcmp(why, "Needs depth and motion data")) return "needs depth/motion";
    if (!strcmp(why, "Not included in this build")) return "not included";
    if (!strcmp(why, "Works at 30 FPS")) return "30 FPS only";
    if (!strcmp(why, "Stopped on this graphics card")) return "stopped";
    return "unsupported GPU";
}

static int upscaler_help(PcOverlay *o, const PcOptionsWindow *hint, const char *help) {
    const char *a = pc_option_value_reason(PC_OPT_UPSCALER, 2);
    const char *b = pc_option_value_reason(PC_OPT_UPSCALER, 3);
    if (a || b) {
        char line[PC_OVERLAY_MAX_TEXT];
        if (a && b && strcmp(a, b))
            snprintf(line, sizeof(line), "FSR 2.3: %s, 3.1: %s", short_reason(a), short_reason(b));
        else
            snprintf(line, sizeof(line), "FSR %s: %s", a && b ? "2.3/3.1" : a ? "2.3" : "3.1", a ? a : b);
        int stored = pc_option_stored(PC_OPT_UPSCALER);
        if ((stored == 2 && a) || (stored == 3 && b))
            help = pc_option_row(PC_OPT_UPSCALER)->help;
        help_line(o, hint, 0, bright, help);
        help_line(o, hint, 1, dark, line);
        return 1;
    }
    return 0;
}

static int frame_rate_help(PcOverlay *o, const PcOptionsWindow *hint, const char *help) {
    if (pc_option_reason(PC_OPT_FRAME_RATE) != NULL || !sixty_shut_out()) return 0;
    help_line(o, hint, 0, bright, help);
    help_line(o, hint, 1, dark, pc_option_value_reason(PC_OPT_FRAME_RATE, 1));
    return 1;
}

void pc_options_menu_draw(PcOverlay *o, const PcOptionsLayout *layout, const PcOptionsIcons *icons) {
    const PcOptionsWindow *list = &layout->list;
    const char *help = "";
    int n = row_count(menu.page), step, top, shown, first;

    if (menu.page == 0) {
        draw_place(o, &layout->heading, icons);
        return;
    }
    if (menu.up != NULL) {
        menu.up->draw(o, layout, icons);
        return;
    }
    window(o, &layout->heading);
    window(o, list);
    window(o, &layout->help);
    text(o, (float)(layout->heading.x + TITLE_X), (float)layout->heading.y + (float)(layout->heading.h - LINE) / 2.0f, bright, "Options");
    draw_place(o, &layout->heading, icons);
    step = n * 3 * LINE / 2 <= list->h ? 3 * LINE / 2 : LINE; /* the game's 18 pixels a line where they fit */
    top = list->y + (step - LINE) / 2;
    shown = n * step <= list->h ? n : list->h / step; /* a page with more rows than lines moves on with the cursor */
    first = menu.cursor < shown ? 0 : menu.cursor - shown + 1;
    if (shown < n) draw_position(o, list, first, shown, n);
    for (int i = first; i < first + shown; i++) {
        PcOptionId id = (PcOptionId)row_at(menu.page, i);
        float y = (float)(top + (i - first) * step);
        const char *whole = draw_value(o, list, y, id, icons), *said = pc_option_help(id);

        text(o, (float)(list->x + LINE), y, pc_option_reason(id) != NULL ? dark : bright, pc_option_row(id)->label);
        if (i == menu.cursor) {
            picture(o, (float)list->x, y, bright, &icons->cursor);
            help = whole != NULL && *said == 0 ? whole : said;
        }
    }
    int selected = pc_options_menu_row();
    PcOptionsWindow hint = layout->help;
    if (selected == PC_OPT_UPSCALER && upscaler_help(o, &hint, help)) return;
    if (selected == PC_OPT_FRAME_RATE && frame_rate_help(o, &hint, help)) return;
    if (selected == PC_OPT_CROSSHAIR || (selected >= PC_OPT_CROSSHAIR_COLOR && selected <= PC_OPT_CROSSHAIR_OPACITY)) {
        /* Reserve the end of the help window even when it explains a disabled row. */
        float x = (float)(hint.x + hint.w - 48), y = (float)hint.y;
        hint.w -= 48 + GAP;
        pc_overlay_box(o, at(x, y, 24, 24), 24 * PC_OVERLAY_GAME_PIXEL, 24 * PC_OVERLAY_GAME_PIXEL, 0,
                       (PcOverlayColor){32, 32, 32, 255});
        pc_overlay_box(o, at(x + 24, y, 24, 24), 24 * PC_OVERLAY_GAME_PIXEL, 24 * PC_OVERLAY_GAME_PIXEL, 0,
                       (PcOverlayColor){224, 224, 224, 255});
        pc_crosshair_mark(o, at(x, y, 48, 24));
    }
    draw_help(o, &hint, help);
}

/* --- for a row's own page --- */

float pc_options_draw_width(const PcOverlay *o, const char *s) {
    return width(o, s);
}

void pc_options_draw_text(PcOverlay *o, float x, float y, PcOverlayColor color, const char *s) {
    text(o, x, y, color, s);
}

void pc_options_draw_picture(PcOverlay *o, float x, float y, PcOverlayColor color, const PcOverlayPicture *p) {
    picture(o, x, y, color, p);
}

void pc_options_draw_text_sized(PcOverlay *o, float x, float y, float size, PcOverlayColor color, const char *s) {
    if (*s != 0) pc_overlay_text(o, at(x, y, width(o, s) * size / LINE, size), size * PC_OVERLAY_GAME_PIXEL, color, s);
}

void pc_options_draw_picture_sized(PcOverlay *o, float x, float y, float size, PcOverlayColor color, const PcOverlayPicture *p) {
    if (p->rgba != NULL) pc_overlay_picture(o, at(x, y, size, size), size * PC_OVERLAY_GAME_PIXEL, size * PC_OVERLAY_GAME_PIXEL, p, color);
}

void pc_options_draw_window(PcOverlay *o, const PcOptionsWindow *w) {
    window(o, w);
}

void pc_options_draw_help(PcOverlay *o, const PcOptionsWindow *w, const char *help) {
    draw_help(o, w, help);
}

u16 pc_options_menu_direction(u16 held, u16 pressed) {
    return direction(held, pressed);
}
