/* The new pages on the game's Options screen: when it is open, the buttons, the picture and saving (options_screen.h). */
#include "options_screen.h"
#include "options_menu.h"
#include "../key_names.h"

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
    void (*save)(const unsigned char changed[PC_OPT_COUNT]);
    unsigned char changed[PC_OPT_COUNT];
    int dirty, open;
    int left_page;      /* closed from a new page: the game's page stays out of the picture until its windows are gone */
    u16 raw;            /* the buttons held in the last pass */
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

void pc_options_screen_close(void) {
    if (!s.open) return;
    s.open = 0;
    pc_option_moment(PC_OPTION_ON_CLOSE);
    if (s.dirty && s.save != NULL) s.save(s.changed);
    memset(s.changed, 0, sizeof(s.changed));
    s.dirty = 0;
    s.left_page = pc_options_menu_page() != 0;
    pc_options_menu_open();
}

static void on_pads_update(void) {
    PadState *pad = (PadState *)Pad_state_port1;
    u16 raw, pressed, withheld;

    if (s.next != NULL) s.next();
    raw = pc_pad_mask();
    pressed = raw & ~s.raw;
    s.raw = raw;
    s.hidden &= raw;
    if (is_open()) {
        s.open = 1;
        if (takes_buttons()) {
            int page = pc_options_menu_page();
            PcOptionsCue cue = pc_options_menu_pass(raw & ~s.hidden, pressed);

            if (pc_options_menu_page() != page) s.hidden = raw;
            if (cue != PC_OPTIONS_CUE_NONE) Sound_queue_command(cue == PC_OPTIONS_CUE_MOVE ? 0x81 : 0x82, 1, 0);
        }
        s.hidden |= raw & (pc_options_menu_page() == 0 ? TURNS : (u16)~LEAVES);
    } else {
        pc_options_screen_close();
    }
    withheld = s.hidden;
    if (withheld != 0 && pad->id != PC_PAD_STATUS_NONE) {
        pad->raw |= withheld; /* active low */
    }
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

static const PcOptionsIcons *icons(void) {
    static PcOptionsIcons made;
    static u8 cursor[12 * 12 * 4], l2[12 * 12 * 4], r2[12 * 12 * 4], shapes[48 * 12 * 4];
    static const u8 order[4] = {CODE_TRIANGLE, CODE_CIRCLE, CODE_CROSS, CODE_SQUARE};

    if (made.cursor.version != s.font.version) {
        for (int i = 0; i < 4; i++) cell_pixels(shapes + i * 12 * 4, 48, order[i]);
        made = (PcOptionsIcons){.cursor = {cell_pixels(cursor, 12, CODE_CURSOR), 12, 12, s.font.version},
                                .l2 = {cell_pixels(l2, 12, CODE_L2), 12, 12, s.font.version},
                                .r2 = {cell_pixels(r2, 12, CODE_R2), 12, 12, s.font.version},
                                .shapes = {shapes, 48, 12, s.font.version}};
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
    if (!s.open || !is_open()) return 0;
    /* the game's page may already be closing under a new page, which keeps the places it had */
    if ((!takes_buttons() || !read_layout(&layout)) && page == 0) return 0;
    if (s.colours == NULL) return 0;
    pc_overlay_font_read(&s.font, &(PcOverlayGameFont){gpu_select_vram(), Moji_glyph_advances, Moji_colour_cluts, s.colours, Moji_window_gradients});
    if (!s.font.from_game) return 0;
    pc_overlay_clear(list, &s.font);
    pc_options_menu_draw(list, &layout, icons());
    return page != 0;
}

/* The game's page is six packets a window and a 12x12 sprite a letter. */
static int keep_packet(const u32 *tag) {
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

void pc_options_screen_install(void (*save)(const unsigned char changed[PC_OPT_COUNT])) {
    static const GpuWalkFilter filter = {on_walk, keep_packet};

    s.save = save;
    pc_options_menu_open();
    pc_options_menu_on_change(note_change);
    s.next = pc_hooks_set_pads_update(on_pads_update);
    gpu_set_walk_filter(&filter);
    pc_overlay_layer_set(PC_OVERLAY_LAYER_OPTIONS, pc_options_screen_overlay);
}
