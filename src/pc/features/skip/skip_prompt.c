/* The Skip Cutscene prompt on screen (skip_prompt.h): a window with the text, the input to hold and a ring that fills. The state is skip.c's, the
 * input glyph_input.c's. All sizes are the game's pixels (a picture is 240 high), so its text is as large as the game's own. */
#include "skip_prompt.h"

#include "../glyph_art.h"
#include "../glyphs.h"
#include "../options/bindings.h"
#include "../options/options_screen.h"
#include "../overlay/overlay.h"
#include "clock.h"
#include "mojislot.h"
#include "skip.h"

#include <string.h>

extern MojiSlot Moji_work[];
extern u8 D_800C4C48[];             /* Scene_work: +0 a scene runs */

enum {
    WINDOWS = 5,
    LINE = PC_OVERLAY_CELL,
    HEIGHT = 20,            /* the prompt's window, its frame included */
    RIGHT = 8,              /* from the picture's right edge */
    LOWEST = 200,           /* the window's top row at the bottom right: the play timer's strip (17 rows) stays free below it */
    HIGHEST = 12,           /* and at the top right */
    GAP = 2,                /* free rows between the prompt and a text box */
    INSET = 6, SPACE = 5, RING = 16, RING_WIDTH = 3, CAP_INSET = 3,
    LINGER = 8              /* vblanks a closed box still counts: the picture on show is up to two passes old */
};
#define WINDOW_SHOWN (1u << 31)

static const PcOverlayColor white = {255, 255, 255, 255}, track = {0, 0, 0, 176}, filled = {255, 208, 64, 255}, cap = {56, 64, 88, 255};

static struct {
    int up;                 /* the picture before had the prompt */
    int top;                /* its row then */
    struct {
        int top, bottom;    /* the rows of a text box, its frame included; bottom 0: none seen yet */
        u32 seen;
    } box[WINDOWS];
    PcOverlayPicture button;
    u32 version;
    u8 pixels[LINE * LINE * 4];                     /* the option "Button pictures" off: the font page's cell */
    u32 sharp[PC_GLYPH_SIDE * PC_GLYPH_SIDE];       /* else our own picture of `glyph` */
    Glyph glyph;
} s;

/* A box has its full size here from the first pass on, before it has unfolded on screen. */
static void look_at_boxes(u32 now) {
    for (int i = 0; i < WINDOWS; i++) {
        const MojiSlot *slot = &Moji_work[i];
        int frame = (s16)slot->hB6 + 1;

        if (!(slot->flags & WINDOW_SHOWN) || slot->hcells == 0) continue;
        s.box[i].top = (s16)slot->y - frame;
        s.box[i].bottom = (s16)slot->y + slot->hcells * LINE + frame;
        s.box[i].seen = now;
    }
}

/* Rows only: how far left the prompt reaches in the game's own columns depends on the scaling mode. */
static int is_free(int top, u32 now) {
    for (int i = 0; i < WINDOWS; i++) {
        if (s.box[i].bottom != 0 && now - s.box[i].seen < LINGER && top < s.box[i].bottom + GAP && top + HEIGHT + GAP > s.box[i].top) return 0;
    }
    return 1;
}

/* Bottom right, else top right, else the lowest free place between. */
static int find_place(u32 now) {
    if (is_free(LOWEST, now)) return LOWEST;
    if (is_free(HIGHEST, now)) return HIGHEST;
    for (int top = LOWEST - 1; top > HIGHEST; top--) {
        if (is_free(top, now)) return top;
    }
    return HIGHEST;
}

/* `right` and `top` of an item `h` high */
static PcOverlayPlace at(float right, float top, float h) {
    return (PcOverlayPlace){PC_OVERLAY_BOTTOM_RIGHT, right * PC_OVERLAY_GAME_PIXEL,
                            (PC_OVERLAY_GAME_LINES - top - h) * PC_OVERLAY_GAME_PIXEL};
}

static float width(const PcOverlay *o, const char *text) {
    return pc_overlay_text_width(o->font, PC_OVERLAY_GAME_TEXT, text) * PC_OVERLAY_GAME_LINES;
}

static const PcOverlayPicture *button_picture(const PcOverlayFont *font, const Glyph *glyph) {
    u8 pixels[sizeof(s.pixels)];
    u16 words[LINE][LINE / 4];

    if (pc_glyph_layout() != GLYPH_OFF) {
        if (s.button.w != PC_GLYPH_SIDE || memcmp(glyph, &s.glyph, sizeof(s.glyph)) != 0) {
            memcpy(&s.glyph, glyph, sizeof(s.glyph));
            pc_glyph_sharp(glyph, NULL, LINE, PC_GLYPH_FINE, s.sharp);
            s.button = (PcOverlayPicture){(const u8 *)s.sharp, PC_GLYPH_SIDE, PC_GLYPH_SIDE, ++s.version};
        }
        return &s.button;
    }
    pc_glyph_pixels(glyph, words);
    for (int y = 0; y < LINE; y++) {
        for (int x = 0; x < LINE; x++) memcpy(pixels + (y * LINE + x) * 4, font->palette[words[y][x / 4] >> x % 4 * 4 & 3], 4);
    }
    if (s.button.w != LINE || memcmp(pixels, s.pixels, sizeof(pixels)) != 0) {
        memcpy(s.pixels, pixels, sizeof(pixels));
        s.button = (PcOverlayPicture){s.pixels, LINE, LINE, ++s.version};
    }
    return &s.button;
}

static void draw(PcOverlay *o, const PcSkipState *state, int top) {
    const float px = PC_OVERLAY_GAME_PIXEL, row = (float)top;
    const char *label = state->show == PC_SKIP_SKIPPING ? "Skipping" : "Skip Cutscene";
    float input_w = 0.0f, right = RIGHT + INSET, ring_row = row + (HEIGHT - RING) / 2.0f, text_row = row + (HEIGHT - LINE) / 2.0f, full;
    char name[PC_OVERLAY_MAX_TEXT] = "";
    Glyph glyph;

    if (state->show == PC_SKIP_SHOWN) {     /* while it skips there is nothing to hold any more */
        int input;
        PcBindColumn column = pc_glyph_ok(&input, &glyph);

        if (column != PC_BIND_GAMEPAD) pc_bindings_input_text(column, input, name, sizeof(name));
        input_w = SPACE + (column == PC_BIND_GAMEPAD ? LINE : width(o, name) + 2 * CAP_INSET);
    }
    full = 2 * INSET + width(o, label) + input_w + SPACE + RING;
    pc_overlay_window(o, at(RIGHT, row, HEIGHT), full * px, HEIGHT * px);
    pc_overlay_ring(o, at(right, ring_row, RING), RING * px, RING_WIDTH * px, 0.0f, 1.0f, track);
    if (state->progress > 0.0f) pc_overlay_ring(o, at(right, ring_row, RING), RING * px, RING_WIDTH * px, 0.0f, state->progress, filled);
    right += RING + SPACE;
    if (name[0] != 0) {
        pc_overlay_box(o, at(right, text_row - 1, LINE + 2), (input_w - SPACE) * px, (LINE + 2) * px, 2 * px, cap);
        pc_overlay_text(o, at(right + CAP_INSET, text_row, LINE), PC_OVERLAY_GAME_TEXT, white, name);
    } else if (input_w > 0.0f) {
        pc_overlay_picture(o, at(right, text_row, LINE), LINE * px, LINE * px, button_picture(o->font, &glyph), white);
    }
    pc_overlay_text(o, at(right + input_w, text_row, LINE), PC_OVERLAY_GAME_TEXT, white, label);
}

/* Once for each picture shown. */
static const PcOverlay *skip_layer(void) {
    PcSkipState state = pc_skip_state();
    u32 now = pc_clock_vblanks();
    PcOverlay *o;

    look_at_boxes(now);
    /* the skip learns of the scene's end a pass late, and runs on while the last text closes */
    if (state.show == PC_SKIP_HIDDEN || D_800C4C48[0] == 0 || pc_options_screen_up() || pc_options_screen_overlay() != NULL) {
        s.up = 0;
        return NULL;
    }
    /* It stays where it is until a box would lie under it. While the scene runs unseen its boxes are not on show. */
    if (!s.up || (!state.unseen && !is_free(s.top, now))) s.top = find_place(now);
    s.up = 1;
    o = pc_overlay_layer_begin(PC_OVERLAY_LAYER_SKIP);
    draw(o, &state, s.top);
    return o;
}

void pc_skip_prompt_start(void) {
    pc_overlay_layer_set(PC_OVERLAY_LAYER_SKIP, skip_layer);
}
