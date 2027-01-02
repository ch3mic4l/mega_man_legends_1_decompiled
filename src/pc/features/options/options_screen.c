/* The new pages on the game's Options screen: when it is open, the buttons, the picture and saving (options_screen.h). */
#include "options_screen.h"
#include "bindings.h"
#include "bindings_page.h"
#include "options_menu.h"
#include "../key_names.h"

#include "../glyph_art.h"
#include "../glyphs.h"

#include "gpu_classic.h"
#include "gpu_select.h"
#include "hooks.h"
#include "mojislot.h"
#include "pad.h"
#include "padstate.h"
#include "taskrec.h"

#include <string.h>

extern MojiSlot Moji_work[];
extern u32 Pad_layout_message[];    /* the text of the game's page, which slot 0 shows */
extern u8 Game_work[];              /* +0 the main state: 4 = the START menu */
extern u8 Pad_state_port1[];        /* a PadState */
extern const u8 Moji_glyph_advances[], Moji_window_colours[], Moji_window_gradients[], Moji_window_colour_by_end[];
extern const u16 Moji_colour_cluts[];
void Sound_queue_command(u16 id, s32 word_a, s32 word_b);

#define SLOTS 5
#define SLOT_SHOWN (1u << 31)
#define SLOT_WAITS (1u << 24)        /* the answer command has the player's buttons */
#define ANSWER_COMMAND 0x97
enum { START_MENU = 4, TITLE_OPTIONS = 6 };
enum { TURNS = PC_PAD_L2 | PC_PAD_R2, LEAVES = PC_PAD_START | PC_PAD_TRIANGLE | PC_PAD_L1 | PC_PAD_R1 };
enum { CODE_CURSOR = 0x60, CODE_CIRCLE = 0x54, CODE_TRIANGLE, CODE_CROSS, CODE_SQUARE, CODE_L2 = 0x59, CODE_R2 = 0x5B };

static struct {
    PcHookFn next;
    int (*save)(const unsigned char changed[PC_OPT_COUNT]);
    unsigned char changed[PC_OPT_COUNT];
    int dirty, open;
    int left_page;      /* closed from a new page: the game's page stays out of the picture until its windows are gone */
    u16 raw;            /* the buttons held in the last pass */
    int (*ok)(void);    /* an input that is OK alone is held (pc_options_screen_ok); NULL: there is none */
    int ok_held;        /* its answer in the last pass */
    u16 hidden;         /* buttons kept from the game, and from a page they turned to, until they are let go */
    PcOverlayFont font;
    PcOverlay list[2];
    const u8 *colours;  /* the game's colours for this screen's windows: not those of its message windows */
    int shown;          /* the list that belongs to the picture on show; the other is the next picture's */
} s;

/* --- the state of the game's screen --- */

static int text_shown(void) {
    return (Moji_work[0].flags & SLOT_SHOWN) != 0 && Moji_work[0].w48 == (s32)Pad_layout_message[0];
}

/* The title keeps the windows up while it fades out: the screen is closed by then. */
static int is_open(void) {
    return text_shown() && (Game_work[0] == START_MENU || Title_task_rec.b.state == TITLE_OPTIONS);
}

int pc_options_screen_up(void) {
    return is_open();
}

static int takes_buttons(void) {
    return (Moji_work[0].flags & SLOT_WAITS) != 0 && MOJI_SCRIPT_CMD(&Moji_work[0])->op == ANSWER_COMMAND;
}

/* --- buttons --- */

static void note_change(PcOptionId id) {
    s.changed[id] = 1;
    s.dirty = 1;
}

void pc_options_screen_ok(int (*held)(void)) {
    s.ok = held;
    s.ok_held = 0;
}

/* The changed rows go to `save`. One that says it failed leaves them waiting: the next close of the screen and the program's end give
 * them to it again, with what was changed since. */
static void keep_changes(void) {
    if (s.dirty && s.save != NULL && s.save(s.changed) != 0) return;
    memset(s.changed, 0, sizeof(s.changed));
    s.dirty = 0;
}

void pc_options_screen_close(void) {
    if (!s.open) return;
    s.open = 0;
    pc_option_moment(PC_OPTION_ON_CLOSE);
    /* key bindings whose own save failed are tried again at the same moments as the rows; a bindings page still up saves at its close below */
    if (!pc_options_menu_sub()) pc_bindings_page_keep();
    keep_changes();
    s.left_page = pc_options_menu_page() != 0;
    pc_options_menu_open();
}

void pc_options_screen_end(void) {
    int open = s.open;

    pc_options_screen_close();
    if (!open) { /* what could not be saved at an earlier close: this is the last moment for it */
        pc_bindings_page_keep();
        keep_changes();
    }
}

static void on_pads_update(void) {
    PadState *pad = (PadState *)Pad_state_port1;
    u16 raw, pressed, withheld;
    int ok;

    if (s.next != NULL) s.next();
    raw = pc_pad_mask();
    pressed = raw & ~s.raw;
    s.raw = raw;
    /* OK's own input is in no pad mask: its press is a press of Cross for the pages, and nothing for the game. It is read in every pass, so
     * one held as the screen opens, or since it was bound, is no press. */
    ok = s.ok != NULL && s.ok();
    if (ok && !s.ok_held) pressed |= PC_PAD_CROSS;
    s.ok_held = ok;
    s.hidden &= raw;
    if (is_open()) {
        s.open = 1;
        if (takes_buttons()) {
            int page = pc_options_menu_page(), sub = pc_options_menu_sub();
            PcOptionsCue cue = pc_options_menu_pass(raw & ~s.hidden, pressed);

            /* a row's own page opened or closed: what is held then belongs to neither side */
            if (pc_options_menu_page() != page || pc_options_menu_sub() != sub) s.hidden = raw;
            if (cue != PC_OPTIONS_CUE_NONE) Sound_queue_command(cue == PC_OPTIONS_CUE_MOVE ? 0x81 : 0x82, 1, 0);
        }
        s.hidden |= raw & (pc_options_menu_sub() ? 0xFFFF : pc_options_menu_page() == 0 ? TURNS : (u16)~LEAVES);
    } else {
        pc_options_screen_close();
    }
    withheld = s.hidden;
    if (withheld != 0 && pad->id != PC_PAD_STATUS_NONE) {
        pad->raw |= withheld; /* active low */
    }
}

/* The gamepad's buttons are named on the Key bindings page as their pictures are drawn: the layout in force, "Auto" by the connected one's type. */
static int pad_names(void) {
    GlyphLayout layout = pc_glyph_pad_layout();

    return layout == GLYPH_YBAX ? 1 : layout == GLYPH_XABY ? 2 : 0;
}

/* --- the picture --- */

static const u8 *cell_pixels(u8 *out, int stride, int code) {
    int left = code % 21 * PC_OVERLAY_CELL, top = code / 21 * PC_OVERLAY_CELL;

    for (int y = 0; y < PC_OVERLAY_CELL; y++) {
        for (int x = 0; x < PC_OVERLAY_CELL; x++) {
            int texel = s.font.page[top + y][(left + x) / 4] >> (left + x) % 4 * 4 & 3;

            memcpy(out + (y * stride + x) * 4, s.font.palette[texel], 4);
        }
    }
    return out;
}

/* The game's own picture of a face button, which the option "Button pictures" may have put another one over. */
static const u8 *own_pixels(u8 *out, int code) {
    u16 words[12][3];

    if (!pc_glyph_original(code - CODE_CIRCLE, words)) return cell_pixels(out, PC_OVERLAY_CELL, code);
    for (int y = 0; y < PC_OVERLAY_CELL; y++) {
        for (int x = 0; x < PC_OVERLAY_CELL; x++) memcpy(out + (y * PC_OVERLAY_CELL + x) * 4, s.font.palette[words[y][x / 4] >> x % 4 * 4 & 3], 4);
    }
    return out;
}

/* Picture i of the eight, sharp; `across` of its kind side by side in `art`, this one at place `at`. */
static void sharp_icon(u32 *art, int across, int at, const Glyph *glyph) {
    static u32 one[PC_GLYPH_SIDE * PC_GLYPH_SIDE];

    pc_glyph_sharp(glyph, NULL, PC_OVERLAY_CELL, PC_GLYPH_FINE, one);
    for (int y = 0; y < PC_GLYPH_SIDE; y++) {
        memcpy(art + (y * across + at) * PC_GLYPH_SIDE, one + y * PC_GLYPH_SIDE, PC_GLYPH_SIDE * sizeof(*one));
    }
}

/* The overlay is drawn in the window's own pixels, so the button pictures need not be the font page's cells. With the option off they are. */
static void sharp_icons(PcOptionsIcons *made, const u8 order[4], u32 version) {
    static u32 l2[PC_GLYPH_SIDE * PC_GLYPH_SIDE], r2[PC_GLYPH_SIDE * PC_GLYPH_SIDE], own[4][PC_GLYPH_SIDE * PC_GLYPH_SIDE];
    static u32 shapes[4 * PC_GLYPH_SIDE * PC_GLYPH_SIDE];

    if (pc_glyph_shown(0) == NULL) return;
    sharp_icon(l2, 1, 0, pc_glyph_shown(CODE_L2 - CODE_CIRCLE));
    sharp_icon(r2, 1, 0, pc_glyph_shown(CODE_R2 - CODE_CIRCLE));
    made->l2 = (PcOverlayPicture){(const u8 *)l2, PC_GLYPH_SIDE, PC_GLYPH_SIDE, version};
    made->r2 = (PcOverlayPicture){(const u8 *)r2, PC_GLYPH_SIDE, PC_GLYPH_SIDE, version};
    for (int i = 0; i < 4; i++) {
        int button = order[i] - CODE_CIRCLE;

        sharp_icon(shapes, 4, i, pc_glyph_shown(button));
        sharp_icon(own[i], 1, 0, &(Glyph){.style = GLYPH_ORIGINAL, .original = button});
        made->own[i] = (PcOverlayPicture){(const u8 *)own[i], PC_GLYPH_SIDE, PC_GLYPH_SIDE, version};
    }
    made->shapes = (PcOverlayPicture){(const u8 *)shapes, 4 * PC_GLYPH_SIDE, PC_GLYPH_SIDE, version};
}

static const PcOptionsIcons *icons(void) {
    static PcOptionsIcons made;
    static u8 cursor[12 * 12 * 4], l2[12 * 12 * 4], r2[12 * 12 * 4], shapes[48 * 12 * 4], own[4][12 * 12 * 4];
    static const u8 order[4] = {CODE_TRIANGLE, CODE_CIRCLE, CODE_CROSS, CODE_SQUARE};
    static u32 version, font, pictures;

    if (version == 0 || font != s.font.version || pictures != pc_glyph_changes()) {
        version++;
        font = s.font.version;
        pictures = pc_glyph_changes();
        for (int i = 0; i < 4; i++) cell_pixels(shapes + i * 12 * 4, 48, order[i]);
        made = (PcOptionsIcons){.cursor = {cell_pixels(cursor, 12, CODE_CURSOR), 12, 12, version},
                                .l2 = {cell_pixels(l2, 12, CODE_L2), 12, 12, version},
                                .r2 = {cell_pixels(r2, 12, CODE_R2), 12, 12, version},
                                .shapes = {shapes, 48, 12, version}};
        for (int i = 0; i < 4; i++) made.own[i] = (PcOverlayPicture){own_pixels(own[i], order[i]), 12, 12, version};
        sharp_icons(&made, order, version);
    }
    made.keys = pc_glyph_page_keys(pc_key_names());
    return &made;
}

/* The three windows of the game's page, from the top: heading, list, help. 0 while they are not all there. */
static int read_layout(PcOptionsLayout *layout) {
    PcOptionsWindow found[3];
    int n = 0;

    for (int i = 0; i < SLOTS; i++) {
        const MojiSlot *slot = &Moji_work[i];
        PcOptionsWindow w = {(s16)slot->x, (s16)slot->y, slot->wcells * 12, slot->hcells * 12, (s16)slot->hB4 + 1};
        int at = n;

        if (!(slot->flags & SLOT_SHOWN)) continue;
        if (n++ == 3) return 0;
        for (; at > 0 && found[at - 1].y > w.y; at--) found[at] = found[at - 1];
        found[at] = w;
    }
    if (n != 3) return 0;
    *layout = (PcOptionsLayout){found[0], found[1], found[2]};
    s.colours = Moji_window_colours + 6 * Moji_window_colour_by_end[Moji_work[0].endIdx]; /* as Moji_draw_window_background */
    /* Subtract the entire picture before the usual half blend. Keep the game's
     * tint and gradient, and leave the shared message palette alone. */
    static u8 inside[6] = {0, 0, 0, 255, 255, 255};
    memcpy(inside, s.colours, 3);
    s.colours = inside;
    return 1;
}

/* The game draws a pass's picture at its start, from the packets of the pass before, and shows the one drawn before that. So the list made
 * here belongs to the picture now drawn, and the one made last time to the picture now shown. Answers whether the walk is filtered. */
static int on_walk(void) {
    PcOverlay *list = &s.list[s.shown];
    static PcOptionsLayout layout;
    int page = pc_options_menu_page();

    s.shown ^= 1;
    list->count = 0;
    if (!text_shown()) s.left_page = 0;
    if (s.left_page) return 1;
    /* The title can leave Options one walk before on_pads_update sets
     * left_page. Filter the remaining Options packets on every page. */
    if (!s.open || !is_open()) return text_shown();
    if (page == 0 && !takes_buttons()) return 1;
    /* the game's page may already be closing under a new page, which keeps the places it had */
    if ((!takes_buttons() || !read_layout(&layout)) && page == 0) return 0;
    if (s.colours == NULL) return 0;
    pc_overlay_font_read(&s.font, &(PcOverlayGameFont){gpu_select_vram(), Moji_glyph_advances, Moji_colour_cluts, s.colours, Moji_window_gradients});
    if (!s.font.from_game) return 0;
    pc_overlay_clear(list, &s.font);
    pc_options_menu_draw(list, &layout, icons());
    if (page == 0) return text_shown(); /* General keeps its own lettering and frame. */
    return page != 0;
}

/* The game's page is six packets a window and a 12x12 sprite a letter. */
static int keep_packet(const u32 *tag) {
    if (!s.left_page && pc_options_menu_page() == 0) {
        /* General uses the game's two flat quads. Only the first drawn
         * (subtractive) quad changes, just as for the overlay above. */
        if (tag[1] >> 24 == 0x2A) {
            for (int i = 0; i < SLOTS; i++) {
                if ((Moji_work[i].flags & SLOT_SHOWN) && PS1_P(const u32, Moji_work[i].prim[1]) == tag) return GPU_WALK_WHITE;
            }
        }
        return 1;
    }
    if ((tag[1] >> 24 & 0xFC) == 0x64 && (tag[4] == (PC_OVERLAY_CELL << 16 | PC_OVERLAY_CELL) ||
        ((tag[4] >> 16) == 12 && (tag[3] >> 8 & 255) >= 84 && (tag[3] >> 8 & 255) < 240))) return 0;
    for (int i = 0; i < SLOTS; i++) {
        for (int k = 0; k < 6; k++) {
            if ((Moji_work[i].flags & SLOT_SHOWN) && PS1_P(const u32, Moji_work[i].prim[k]) == tag) return 0;
        }
    }
    return 1;
}

const PcOverlay *pc_options_screen_overlay(void) {
    return s.list[s.shown].count != 0 ? &s.list[s.shown] : NULL;
}

void pc_options_screen_install(int (*save)(const unsigned char changed[PC_OPT_COUNT])) {
    static const GpuWalkFilter filter = {on_walk, keep_packet};

    s.save = save;
    pc_options_menu_open();
    pc_options_menu_on_change(note_change);
    pc_options_menu_sub_page(PC_OPT_BINDINGS, &pc_bindings_page);
    pc_bindings_pad_names(pad_names);
    s.next = pc_hooks_set_pads_update(on_pads_update);
    gpu_set_walk_filter(&filter);
    pc_overlay_layer_set(PC_OVERLAY_LAYER_OPTIONS, pc_options_screen_overlay);
}
