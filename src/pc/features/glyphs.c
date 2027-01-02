/* Text-box button pictures. Row four holds pad pictures; key_names.c owns the spare rows.
 * All coordinates below are VRAM words, except inside the pixel artist.
 * The font page is watched, read and written through the renderer switch
 * (gpu_select.h, "the listeners"): the pixels are the drawing renderer's. */
#include "glyphs.h"
#include "glyph_art.h"
#include "options/option_table.h"
#include "../gpu/gpu_select.h"

#include <string.h>

enum { X = 960, Y = 256, ROW = Y + 48 };
typedef u16 Cell[12][3];
static Cell originals[8];
static Glyph shown[8];
static int page; /* the recognised font is in VRAM and its cells are saved */
static unsigned tiles;
static GlyphLayout option;
static PcGlyphNames names;

/* What the High resolution renderer draws in the cells' place (vk_backend.h, GpuVkPicture): the eight, then the strips of the names. */
static GpuVkPicture strips[PC_GLYPH_STRIPS];
static u8 picture_of[GPU_VK_PICTURES];
static u32 changes;

static void paint(u32 index, u32 scale, u32 *rgba) {
    int i = picture_of[index], strip = i - 8;
    const Glyph *g = &shown[i % 8];

    pc_glyph_sharp(g, strip < 0 ? NULL : strip < 8 ? g->name : strip < 16 ? g->compact : g->tight, strip < 0 ? 12 : strips[strip].w, scale, rgba);
}

/* Call after every change of the page's pictures, and with `page` 0 when they leave it. */
static void sharpen(void) {
    GpuVkPicture list[GPU_VK_PICTURES];
    u32 n = 0;
    int i;

    changes++;
    for (i = 0; page && i < 8 + PC_GLYPH_STRIPS; i++) {
        GpuVkPicture p = i < 8 ? (GpuVkPicture){(u8)(12 * i), 48, 12} : strips[i - 8];

        if (p.w == 0) continue;
        picture_of[n] = (u8)i;
        list[n++] = p;
    }
    vkback_pictures(list, n, paint);
}

static void tell(const Glyph *now) {
    memset(strips, 0, sizeof(strips));
    if (names) names(now, strips);
}

void pc_glyph_on_names(PcGlyphNames update) {
    names = update;
    if (!page) return;
    tell(shown);
    sharpen();
}

/* Four columns by six rows, high nibble first. Narrow lowercase forms
 * distinguish the second letters of the short key names. */
static const u32 letters[128] = {
    ['A']=0x699f99, ['B']=0xe9e99e, ['C']=0x788887, ['D']=0xe9999e,
    ['E']=0xf8e88f, ['F']=0xf8e888, ['G']=0x788b97, ['H']=0x99f999,
    ['I']=0xe4444e, ['J']=0x711196, ['K']=0x9aca99, ['L']=0x88888f,
    ['M']=0x9ff999, ['N']=0x9ddb99, ['O']=0x699996, ['P']=0xe99e88,
    ['Q']=0x6999b7, ['R']=0xe99ea9, ['S']=0x78611e, ['T']=0xe44444,
    ['U']=0x999996, ['V']=0x999966, ['W']=0x999ff9, ['X']=0x996699,
    ['Y']=0x996444, ['Z']=0xf1248f, ['0']=0x69bd96, ['1']=0x4c444e,
    ['2']=0x69124f, ['3']=0xe1611e, ['4']=0x26af22, ['5']=0xf8e11e,
    ['6']=0x68e996, ['7']=0xf12244, ['8']=0x696996, ['9']=0x699716,
    ['b']=0x88e99e, ['d']=0x117997, ['e']=0x0069f7, ['k']=0x889ca9,
    ['m']=0x009ff9, ['n']=0x00e999, ['p']=0x0e99e8, ['t']=0x04e446,
    ['w']=0x0099f6, ['^']=0x4ae444, ['v']=0x444ea4, ['<']=0x048f84,
    ['>']=0x021f12, ['+']=0x044e44, ['-']=0x000f00, ['?']=0x691204,
    ['=']=0x00f0f0, ['[']=0x644446, [']']=0xc4444c, [';']=0x040044,
    ['\'']=0x440000, [',']=0x000048, ['.']=0x000004, ['/']=0x112488,
    ['\\']=0x884211, ['`']=0x840000
};

/* The four letters of the round buttons, bold: six columns by eight rows, the leftmost column the high bit of six. */
static const struct { char letter; u8 row[8]; } bold[] = {
    {'A', {0x1e, 0x3f, 0x33, 0x33, 0x3f, 0x3f, 0x33, 0x33}},
    {'B', {0x3e, 0x3f, 0x33, 0x3e, 0x3f, 0x33, 0x3f, 0x3e}},
    {'X', {0x33, 0x33, 0x1e, 0x0c, 0x0c, 0x1e, 0x33, 0x33}},
    {'Y', {0x33, 0x33, 0x33, 0x1e, 0x0c, 0x0c, 0x0c, 0x0c}}
};

/* A button is a bright shape with dark letters cut out of it, the page's texel 1 and 3: no ring to run together with the letter, and as far
 * from the letters of the text, bright with a dark shadow, as the page's four values allow. Texel 2 softens the corners. */
static const char solid[2][12][13] = {
    {
        "000000000000", "021111111120", "111111111111", "111111111111",
        "111111111111", "111111111111", "111111111111", "111111111111",
        "111111111111", "111111111111", "021111111120", "000000000000"
    }, {
        "000211112000", "021111111120", "021111111120", "211111111112",
        "111111111111", "111111111111", "111111111111", "111111111111",
        "211111111112", "021111111120", "021111111120", "000211112000"
    }
};

/* Rotate the same five-pixel head and two-pixel stem about the cell centre. */
static int arrow(int x, int y, int turns) {
    while (turns-- > 0) {
        int old = x;
        x = y;
        y = 11 - old;
    }
    return (y >= 2 && y <= 5 && x >= 7 - y && x <= 4 + y) || ((x == 5 || x == 6) && y >= 6 && y <= 9);
}

static int letter(const Glyph *glyph, int x, int y) {
    static const u8 from[8] = {0, 1, 1, 2, 3, 4, 4, 5};     /* the six rows of `letters` in eight */
    int i, pair = glyph->label[1] != 0;

    if (y < 2 || y > 9) return 0;
    for (i = 0; glyph->style == GLYPH_FACE && i < 4; i++) {
        if (bold[i].letter == glyph->label[0]) return x >= 3 && x <= 8 && (bold[i].row[y - 2] >> (8 - x) & 1) != 0;
    }
    for (i = 0; i < 2 && glyph->label[i]; i++) {
        unsigned c = (unsigned char)glyph->label[i];
        u32 ink = c < 128 && letters[c] ? letters[c] : letters['?'];
        int col = x - (pair ? 1 + i * 6 : 4);

        ink >>= (5 - from[y - 2]) * 4;
        if (col >= 0 && col < 4 && (ink & (8u >> col))) return 1;
        if (!pair && col > 0 && col < 5 && (ink & (8u >> (col - 1)))) return 1;     /* alone it has room for a stroke twice as wide */
    }
    return 0;
}

void pc_glyph_art(const Glyph *glyph, u16 words[12][3]) {
    const char *directions = "^>v<";
    const char *direction = glyph->label[0] && !glyph->label[1] ? strchr(directions, glyph->label[0]) : NULL;
    int x, y;
    for (y = 0; y < 12; y++) {
        for (x = 0; x < 12; x++) {
            int shade = solid[glyph->style == GLYPH_FACE][y][x] - '0';
            if (direction ? arrow(x, y, (int)(direction - directions)) : letter(glyph, x, y)) shade = 3;
            /* A mouse button from ten on has no letter that tells it from a key's picture: a line under it does. */
            if (glyph->style == GLYPH_MOUSE_NUMBER && y == 10 && x >= 3 && x <= 8) shade = 3;
            if (x % 4 == 0) words[y][x / 4] = 0;
            words[y][x / 4] |= (u16)((u32)shade << (4 * (x % 4)));
        }
    }
}

void pc_glyph_pixels(const Glyph *glyph, u16 words[12][3]) {
    if (glyph->style != GLYPH_ORIGINAL) pc_glyph_art(glyph, words);
    else if (page) memcpy(words, originals[glyph->original], sizeof(Cell));     /* on the page itself another picture may stand in its place */
    else (void)gpu_select_read_rect((u32)(X + glyph->original * 3), ROW, 3, 12, &words[0][0]);
}

static void move_cell(int i, Cell cell, int save) {
    if (save) (void)gpu_select_read_rect((u32)(X + i * 3), ROW, 3, 12, &cell[0][0]);
    else (void)gpu_select_write_rect((u32)(X + i * 3), ROW, 3, 12, &cell[0][0]);
}

static void forget(void) {
    int i;
    if (page) {
        tell(NULL);
        for (i = 0; i < 8; i++) move_cell(i, originals[i], 0);
        page = 0;
        memset(originals, 0, sizeof(originals));
        sharpen();
    }
    tiles = 0;
}

GlyphLayout pc_glyph_layout(void) {
    return option;
}

const Glyph *pc_glyph_shown(int i) {
    return page && i >= 0 && i < 8 ? &shown[i] : NULL;
}

u32 pc_glyph_changes(void) {
    return changes;
}

int pc_glyph_original(int i, u16 words[12][3]) {
    if (!page || i < 0 || i >= 8) return 0;
    memcpy(words, originals[i], sizeof(originals[i]));
    return 1;
}

void pc_glyph_refresh(void) {
    Glyph current[8];
    int i;
    if (pc_glyph_layout() == GLYPH_OFF) {
        forget();
        return;
    }
    if (!page) return;
    pc_glyph_bindings(pc_glyph_layout(), current);
    if (!memcmp(current, shown, sizeof(shown))) return;
    for (i = 0; i < 8; i++) {
        Cell art;
        if (current[i].style == GLYPH_ORIGINAL) {
            move_cell(i, originals[current[i].original], 0);
        } else {
            pc_glyph_art(&current[i], art);
            move_cell(i, art, 0);
        }
    }
    memcpy(shown, current, sizeof(shown));
    tell(shown);
    sharpen();
}

static int recognised(void) {
    static u16 ram[64 * 256];
    u32 hash = 2166136261u;
    int x, y;
    if (!gpu_select_read_rect(X, Y, 64, 256, ram)) return 0;
    for (y = 0; y < 256; y++) {
        for (x = 0; x < 64; x++) {
            u16 word = ram[y * 64 + x];
            hash = (hash ^ (word & 255u)) * 16777619u;
            hash = (hash ^ (word >> 8)) * 16777619u;
        }
    }
    return hash == 0x7056c9f1u;  /* FNV-1a of the complete US KAIFONT page, low byte first. */
}

static void capture(void) {
    int i;
    if (!recognised()) return;
    page = 1;
    for (i = 0; i < 8; i++) move_cell(i, originals[i], 1);
    memset(shown, 0, sizeof(shown));
    pc_glyph_refresh();
}

static void watch(GpuWrite event, u32 x, u32 y, u32 w, u32 h) {
    if (event == GPU_WATCH_START) {
        if (!page) capture();
        return;
    }
    /* Page runs to both VRAM edges, so this also catches wrapped writes. */
    if (!w || !h || x + w <= X || y + h <= Y) return;
    if (event != GPU_UPLOAD_END) {
        if (page) forget(); /* restore before even a one-word overwrite */
        if (event == GPU_WRITE || w != 32 || h != 32 || x < X || y < Y || x % 32 || y % 32)
            tiles = 0;
        else
            tiles &= ~(1u << (((y - Y) / 32) * 2 + (x - X) / 32));
        return;
    }
    if (w == 32 && h == 32 && x >= X && y >= Y && !(x % 32) && !(y % 32)) {
        tiles |= 1u << (((y - Y) / 32) * 2 + (x - X) / 32);
        if (tiles != 0xffffu) return;
    } else if (x != X || y != Y || w != 64 || h != 256) {
        return;
    }
    tiles = 0;
    capture();
}

static void apply(GlyphLayout layout) {
    option = layout;
    gpu_select_watch(layout == GLYPH_OFF ? NULL : watch);
    pc_glyph_refresh();
}

static void changed(int before, int now) {
    static const GlyphLayout layouts[] = {GLYPH_SHAPES, GLYPH_YBAX, GLYPH_XABY, GLYPH_AUTO};
    (void)before;
    (void)now;
    apply(layouts[pc_option(PC_OPT_BUTTON_PICTURES)]);
}

void pc_glyph_install(int switch_given) {
    GlyphLayout requested = option;
    /* Registration can immediately report a non-default stored layout. */
    pc_option_on_change(PC_OPT_BUTTON_PICTURES, changed);
    if (switch_given) apply(requested);
    else changed(0, 0);
}

int pc_glyph_option(const char *name) {
    static const char *const names[] = {"off", "auto", "YBAX", "XABY", "△○×□"};
    int i;
    for (i = GLYPH_OFF; i <= GLYPH_SHAPES; i++) {
        if (strcmp(name, names[i])) continue;
        apply((GlyphLayout)i);
        return 0;
    }
    return -1;
}
