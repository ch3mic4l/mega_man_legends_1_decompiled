/* Option B. The watched US font has 240 x 156 spare texels below the letters.
 * Eight rows hold long, compact and narrow names. Five hold narrow copies of the
 * ordinary letters for crowded lines. The debug font starts at x = 240. */
#include "key_names.h"
#include "overlay/overlay.h"
#include "gpu_select.h"
#include "hooks.h"
#include "mojislot.h"
#include "psyq/libgpu.h"

#include <string.h>

extern const u8 Moji_glyph_advances[], Moji_window_colours[], Moji_window_gradients[];
extern const u16 Moji_colour_cluts[];

enum { TOP = 84, WIDTH = 240, SHORT = 116, TIGHT = 192, LETTERS = 96, BUTTON = 0x54, CODES = 132 };
static u16 strips[156][WIDTH / 4];
static int step[3][8], narrow[CODES];
static const Glyph *active;

const Glyph *pc_key_names(void) {
    return active;
}

static void put(int x, int y, int ink) {
    if (!ink) return;
    int shift = x % 4 * 4;
    u16 *word = &strips[y][x / 4];
    *word = (u16)((*word & ~(15u << shift)) | ((u32)ink << shift));
}

static int label(const PcOverlayFont *font, int row, int start, int room, const char *name) {
    int width = 0, pen = 0;
    for (const char *p = name; *p; p++) {
        int c = *p - ' ';
        int end = pen + font->ink[c];
        if (end > width) width = end;
        pen += font->advance[c];
    }
    int span = width < room - 2 ? width : room - 2;
    pen = 0;
    for (const char *p = name; *p; p++) {
        int c = *p - ' ';
        for (int y = 0; y < 12; y++)
            for (int x = 0; x < font->ink[c]; x++)
                put(start + 1 + (pen + x) * span / width, row * 12 + y, font->cell[c][y][x]);
        pen += font->advance[c];
    }
    return span + 2;
}

static void update(const Glyph *keys) {
    static PcOverlayFont font;
    if (!keys || !keys[0].name[0]) keys = NULL;
    if (!keys && !active) return;
    memset(strips, 0, sizeof(strips));
    if (keys) {
        pc_overlay_font_read(&font, &(PcOverlayGameFont){gpu_select_vram(), Moji_glyph_advances, Moji_colour_cluts,
                                                         Moji_window_colours, Moji_window_gradients});
        for (int i = 0; i < 8; i++) {
            step[0][i] = label(&font, i, 0, SHORT, keys[i].name);
            step[1][i] = label(&font, i, SHORT, TIGHT - SHORT, keys[i].compact);
            step[2][i] = label(&font, i, TIGHT, WIDTH - TIGHT, keys[i].compact);
        }
        for (int i = 0; i < CODES; i++) {
            int advance = Moji_glyph_advances[i];
            narrow[i] = (advance * 2 + 2) / 3;
            if (i % 21 == 20) continue;
            for (int y = 0; y < 12; y++) {
                for (int x = 0; x < 12; x++) {
                    int u = i % 21 * 12 + x;
                    int ink = font.page[i / 21 * 12 + y][u / 4] >> (u % 4 * 4) & 3;
                    put(i % 30 * 8 + x * 2 / 3, LETTERS + i / 30 * 12 + y, ink);
                }
            }
        }
    }
    /* On a pad change, disable or page overwrite, restore the known empty rows. */
    (void)gpu_select_write_rect(960, 256 + TOP, WIDTH / 4, 156, &strips[0][0]);
    active = keys;
}

/* The game has already positioned each sprite, including absolute coordinates,
 * colour changes and menu columns. Keep the command state and packet count intact. */
static SPRT *line[320];
static int count;

static int code_of(const SPRT *s) {
    return s->v0 / 12 * 21 + s->u0 / 12;
}

static void fit(const MojiSlot *slot) {
    int extra[3] = {0}, buttons = 0;
    if (!count) return;
    int left = (s16)slot->x, right = left + slot->wcells * 12;
    int start = line[0]->x0;
    for (int i = 0; i < count; i++) {
        int code = code_of(line[i]), k = code - BUTTON;
        if ((unsigned)k < 8) {
            buttons++;
            extra[0] += step[0][k] - 12;
            extra[1] += step[1][k] - 12;
            extra[2] += step[2][k] - 12;
        } else {
            extra[2] += narrow[code] - Moji_glyph_advances[code];
        }
    }
    if (!buttons) return;
    /* The Turn label in the left column can be drawn separately from its
     * choices. Leave the label and cursor their first five cells. */
    if (start >= left + 60 && code_of(line[0]) == BUTTON + 4) left += 60;
    int end = line[count - 1]->x0 + Moji_glyph_advances[code_of(line[count - 1])];
    int mode = 0;
    while (mode < 2 && end + extra[mode] - start > right - left) mode++;
    int dx = end + extra[mode] > right ? right - end - extra[mode] : 0;
    for (int i = 0; i < count; i++) {
        SPRT *s = line[i];
        int code = code_of(s), k = code - BUTTON;
        s->x0 += dx;
        if ((unsigned)k < 8) {
            s->u0 = mode == 2 ? TIGHT : mode ? SHORT : 0;
            s->v0 = TOP + k * 12;
            s->w = step[mode][k];
            dx += s->w - 12;
        } else if (mode == 2) {
            s->u0 = code % 30 * 8;
            s->v0 = TOP + LETTERS + code / 30 * 12;
            s->w = 8;
            dx += narrow[code] - Moji_glyph_advances[code];
        }
    }
}

static void sprite(void *window, void *packet) {
    SPRT *s = packet;
    if (!active) return;
    /* DB positions the choices on the same baseline as Turn. The first
     * choice begins with a space, so split at the L1 sprite itself. */
    const MojiSlot *slot = window;
    if (!s || count == 320 || (count && line[count - 1]->y0 != s->y0) ||
        (code_of(s) == BUTTON + 4 && s->x0 >= (s16)slot->x + 60)) {
        fit(window);
        count = 0;
    }
    if (s) line[count++] = s;
}

void pc_key_names_install(void) {
    pc_glyph_on_names(update);
    pc_hooks_set_key_name(sprite);
}
