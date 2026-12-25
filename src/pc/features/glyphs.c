/* Text-box button pictures. Row four holds pad pictures; key_names.c owns the spare rows.
 * All coordinates below are VRAM words, except inside the pixel artist.
 * The font page is watched, read and written through the renderer switch
 * (gpu_select.h, "the listeners"): the pixels are the drawing renderer's. */
#include "glyphs.h"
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
static void (*names)(const Glyph *);

void pc_glyph_on_names(void (*update)(const Glyph *)) {
    names = update;
    if (page) names(shown);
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

/* A three-column initial leaves an empty column on either side of a pair
 * and one between letters. Each nibble holds one row. */
static const u32 initials[128] = {
    ['B']=0x656556, ['C']=0x344443, ['D']=0x655556, ['E']=0x746447,
    ['F']=0x746444, ['H']=0x557555, ['I']=0x722227, ['K']=0x556655,
    ['L']=0x444447, ['M']=0x577555, ['P']=0x655644, ['R']=0x655665,
    ['S']=0x342116, ['T']=0x722222, ['V']=0x555552, ['W']=0x555775,
    ['Z']=0x711247, ['1']=0x262227, ['2']=0x611247, ['3']=0x612116
};

static const char frame[2][12][13] = {
    {
        "033333333330", "320000000021", "300000000001", "300000000001",
        "300000000001", "300000000001", "300000000001", "300000000001",
        "300000000001", "320000000021", "022222222220", "001111111100"
    }, {
        "000033330000", "002320023200", "032000000210", "030000000010",
        "320000000021", "300000000001", "300000000001", "320000000021",
        "020000000010", "012000000210", "001220022100", "000011110000"
    }
};

/* Rotate the same five-pixel head and one-pixel stem about the cell centre. */
static int arrow(int x, int y, int turns) {
    while (turns-- > 0) {
        int old = x;
        x = y;
        y = 11 - old;
    }
    return (y >= 2 && y <= 4 && x >= 7 - y && x <= 3 + y) ||
           (x == 5 && y >= 5 && y <= 9);
}

void pc_glyph_art(const Glyph *glyph, u16 words[12][3]) {
    const char (*edge)[13] = frame[glyph->style == GLYPH_FACE];
    const char *directions = "^>v<";
    const char *direction = glyph->label[0] && !glyph->label[1] ? strchr(directions, glyph->label[0]) : NULL;
    int x, y, i;
    for (y = 0; y < 12; y++) {
        for (x = 0; x < 12; x++) {
            int shade = edge[y][x] - '0';
            if (glyph->style == GLYPH_MOUSE_NUMBER && y == 2 && x >= 4 && x <= 7) shade = 2;
            if (direction && arrow(x, y, (int)(direction - directions))) shade = 3;
            for (i = 0; !direction && i < 2 && glyph->label[i]; i++) {
                int col = x - (glyph->label[1] ? 2 + i * 4 : 4);
                unsigned c = (unsigned char)glyph->label[i];
                u32 ink = c < 128 && letters[c] ? letters[c] : letters['?'];
                if (!i && glyph->label[1] && c < 128 && initials[c]) ink = initials[c] << 1;
                if (col >= 0 && col < 4 && y >= 3 && y < 9 &&
                    (ink & (1u << ((8 - y) * 4 + 3 - col)))) shade = 3;
            }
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
        if (names) names(NULL);
        for (i = 0; i < 8; i++) move_cell(i, originals[i], 0);
        page = 0;
        memset(originals, 0, sizeof(originals));
    }
    tiles = 0;
}

GlyphLayout pc_glyph_layout(void) {
    return option;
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
    if (names) names(shown);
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
