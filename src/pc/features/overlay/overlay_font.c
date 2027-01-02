/* The overlay layer's letters (overlay.h): the game's own, read from its font page in video memory while the game runs, never stored here
 * or in the program. For a character that page lacks, and until the game has loaded it, our own line drawing of printable ASCII, made for
 * this file, put into a cell of the same size.
 *
 * A glyph of ours is a list of strokes separated by spaces. A stroke is a list of points, two letters each: x then y, 'A' = 0. y runs from
 * the top of the capitals (0) over the top of the small letters (5) and the baseline (14) to the bottom of the descenders (18). A stroke
 * that starts with '~' is a curve: its inner points are control points, and it passes half-way between each two of them. */
#include "overlay.h"

#include <math.h>
#include <string.h>

static const char *const glyphs[] = {
    /*   */ "",
    /* ! */ "AAAJ AOAO",
    /* " */ "AAAD DADD",
    /* # */ "DACO HAGO AEJE AKJK",
    /* $ */ "~IDIAEAAAAHEHIHIOEOAOAL EAEO",
    /* % */ "IAAO ~CAAAACAECEEEECEACA ~GKEKEMEOGOIOIMIKGK",
    /* & */ "~IOCGBEBAEAHAHDDGAHAKAOEOIOIJ",
    /* ' */ "AAAD",
    /* ( */ "~DAAEAHAKDO",
    /* ) */ "~AADEDHDKAO",
    /* * */ "DCDI ADGH GDAH",
    /* + */ "EDEL AHIH",
    /* , */ "BOAQ",
    /* - */ "AHFH",
    /* . */ "AOAO",
    /* / */ "GAAO",
    /* 0 */ "~EAAAAHAOEOIOIHIAEA",
    /* 1 */ "BDEAEO AOIO",
    /* 2 */ "~ADAAEAIAIFAO AOIO",
    /* 3 */ "~ADAAEAHAHHDH ~DHIHIOEOAOAL",
    /* 4 */ "GOGAAKIK",
    /* 5 */ "IAAAAG ~AGEGIGIOEOAOAL",
    /* 6 */ "~HAEAAAAHAOEOIOIGEGAGAK",
    /* 7 */ "AAIADO",
    /* 8 */ "~EABABHEHHHHAEA ~EHAHAOEOIOIHEH",
    /* 9 */ "~BOEOIOIHIAEAAAAIEIIIIE",
    /* : */ "AGAG AOAO",
    /* ; */ "BGBG BOAQ",
    /* < */ "GCAHGM",
    /* = */ "AFHF AJHJ",
    /* > */ "ACGHAM",
    /* ? */ "~ADAAEAIAIEEHEK EOEO",
    /* @ */ "~IIIFFFDFDIDLFLILII ~IIILLLLHLAGAAAAHAOGOJO",
    /* A */ "AOEAIO BJHJ",
    /* B */ "AAAO ~AAEAHAHHEHAH ~AHEHIHIOEOAO",
    /* C */ "~IDIAEAAAAHAOEOIOIL",
    /* D */ "AAAO ~AADAIAIHIODOAO",
    /* E */ "IAAAAOIO AHGH",
    /* F */ "IAAAAO AHGH",
    /* G */ "~IDIAEAAAAHAOEOIOIKIH IHFH",
    /* H */ "AAAO IAIO AHIH",
    /* I */ "AAEA CACO AOEO",
    /* J */ "~GAGJGOCOAOAK",
    /* K */ "AAAO IAAI DFIO",
    /* L */ "AAAOIO",
    /* M */ "AOAAFIKAKO",
    /* N */ "AOAAIOIA",
    /* O */ "~FAAAAHAOFOKOKHKAFA",
    /* P */ "AAAO ~AAEAIAIIEIAI",
    /* Q */ "~FAAAAHAOFOKOKHKAFA GKLP",
    /* R */ "AAAO ~AAEAIAIIEIAI EIIO",
    /* S */ "~IDIAEAAAAHEHIHIOEOAOAL",
    /* T */ "AAIA EAEO",
    /* U */ "~AAAHAOEOIOIHIA",
    /* V */ "AAEOIA",
    /* W */ "AADOGDJOMA",
    /* X */ "AAIO IAAO",
    /* Y */ "AAEHIA EHEO",
    /* Z */ "AAIAAOIO",
    /* [ */ "DAAAAODO",
    /* \ */ "AAGO",
    /* ] */ "AADADOAO",
    /* ^ */ "AEDAGE",
    /* _ */ "AQIQ",
    /* ` */ "AACD",
    /* a */ "GFGO ~GIGFDFAFAJAODOGOGL",
    /* b */ "AAAO ~AIAFDFGFGJGODOAOAL",
    /* c */ "~GIGFDFAFAJAODOGOGL",
    /* d */ "GAGO ~GIGFDFAFAJAODOGOGL",
    /* e */ "AJGJ ~GJGFDFAFAJAODOGOGM",
    /* f */ "~FAEACACECO AFEF",
    /* g */ "~GIGFDFAFAJAODOGOGL ~GFGOGSDSASAR",
    /* h */ "AAAO ~AIAFDFGFGJGO",
    /* i */ "AFAO ABAB",
    /* j */ "~CFCOCSAS CBCB",
    /* k */ "AAAO GFAL CJGO",
    /* l */ "~AAAKAOCO",
    /* m */ "AFAO ~AIAFCFFFFJFO ~FIFFHFKFKJKO",
    /* n */ "AFAO ~AIAFDFGFGJGO",
    /* o */ "~DFAFAJAODOGOGJGFDF",
    /* p */ "AFAS ~AIAFDFGFGJGODOAOAL",
    /* q */ "GFGS ~GIGFDFAFAJAODOGOGL",
    /* r */ "AFAO ~AIAFDFEF",
    /* s */ "~GHGFDFAFAJDJGJGODOAOAM",
    /* t */ "~CBCKCOEOFO AFFF",
    /* u */ "GFGO ~GLGODOAOAJAF",
    /* v */ "AFDOGF",
    /* w */ "AFCOFGIOKF",
    /* x */ "AFGO GFAO",
    /* y */ "AFDO GFCS",
    /* z */ "AFGFAOGO",
    /* { */ "~DACACDCHAH ~AHCHCKCODO",
    /* | */ "AAAS",
    /* } */ "~AABABDBHDH ~DHBHBKBOAO",
    /* ~ */ "~AIBFDHFJGG",
};

/* The game's text code for each character, seen on its page (docs/design-2.0/glyphs.md): a row of the page is 21 codes, the last one unused. */
#define NONE 0xFF
static const u8 codes[PC_OVERLAY_CHARS] = {
    /*   ! " # $ % & ' */ 79, 13, 93, NONE, NONE, 98, 75, 12,
    /* ( ) * + , - . / */ 17, 18, NONE, 97, 92, 82, 94, 78,
    /* 0 to 9          */ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
    /* : ; < = > ? @   */ 19, 130, NONE, 131, NONE, 14, NONE,
    /* A to T          */ 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40,
    /* U to Z          */ 42, 43, 44, 45, 46, 47,
    /* [ \ ] ^ _ `     */ NONE, NONE, NONE, NONE, NONE, NONE,
    /* a to n          */ 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61,
    /* o to z          */ 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74,
    /* { | } ~         */ NONE, NONE, NONE, 81,
};

/* --- our own letters, drawn into cells --- */

/* Where a capital lies in its cell, as the game's do: a free column on the left, two free rows above, one row below for the shadow. */
#define CELL_LEFT 1.0f
#define CAPITAL_TOP 2.0f
#define CAPITAL_ROWS 9
#define INK 1        /* palette indices: the letter and its shadow */
#define SHADOW 3
#define SPACE_STEP 8 /* until the game's page is there */

#define SCALE (CAPITAL_ROWS - 1.0f) / 14.0f /* a stroke's units to the cell's pixels: the middle of the first row to that of the last */
#define CURVE_STEPS 6                       /* straight pieces per bend */
#define HALF_STROKE 0.5f                    /* in the cell's pixels */

typedef struct {
    float near2[PC_OVERLAY_CELL][PC_OVERLAY_CELL]; /* the squared distance from each pixel's centre to the nearest stroke */
} Ink;

static void line(Ink *ink, float ax, float ay, float bx, float by) {
    float dx = bx - ax, dy = by - ay, len2 = dx * dx + dy * dy;
    int x, y;

    for (y = 0; y < PC_OVERLAY_CELL; y++) {
        for (x = 0; x < PC_OVERLAY_CELL; x++) {
            float px = (float)x - ax, py = (float)y - ay;
            float t = len2 > 0.0f ? fminf(fmaxf((px * dx + py * dy) / len2, 0.0f), 1.0f) : 0.0f;
            float ex = px - t * dx, ey = py - t * dy;

            ink->near2[y][x] = fminf(ink->near2[y][x], ex * ex + ey * ey);
        }
    }
}

static void point(const char *s, float out[2]) {
    out[0] = (float)(s[0] - 'A') * SCALE + CELL_LEFT;
    out[1] = fminf((float)(s[1] - 'A') * SCALE + CAPITAL_TOP, PC_OVERLAY_CELL - 1.0f); /* descenders are short, the cell ends there */
}

static void stroke(Ink *ink, const char *s, int n, int curved) {
    float from[2], to[2], mid[2];
    int i, k;

    point(s, from);
    for (i = 1; i < n; i++) {
        point(s + 2 * i, to);
        if (!curved || i == n - 1) {
            line(ink, from[0], from[1], to[0], to[1]);
        } else {
            float x = from[0], y = from[1];

            memcpy(mid, to, sizeof(mid));
            point(s + 2 * (i + 1), to);
            if (i + 1 < n - 1) {
                to[0] = (to[0] + mid[0]) / 2.0f;
                to[1] = (to[1] + mid[1]) / 2.0f;
            }
            for (k = 1; k <= CURVE_STEPS; k++) {
                float t = (float)k / CURVE_STEPS, u = 1.0f - t;
                float nx = u * u * from[0] + 2.0f * u * t * mid[0] + t * t * to[0], ny = u * u * from[1] + 2.0f * u * t * mid[1] + t * t * to[1];

                line(ink, x, y, nx, ny);
                x = nx;
                y = ny;
            }
            if (i + 1 == n - 1) {
                return;
            }
        }
        memcpy(from, to, sizeof(from));
    }
}

static void draw_own(PcOverlayFont *f, int c) {
    const char *s = glyphs[c];
    Ink ink;
    int x, y, n, curved;

    for (y = 0; y < PC_OVERLAY_CELL; y++) {
        for (x = 0; x < PC_OVERLAY_CELL; x++) {
            ink.near2[y][x] = 1e9f;
        }
    }
    while (*s != 0) {
        curved = *s == '~';
        s += curved;
        n = (int)strcspn(s, " ");
        stroke(&ink, s, n / 2, curved);
        s += n;
        s += *s == ' ';
    }
    for (y = 0; y < PC_OVERLAY_CELL; y++) {
        for (x = 0; x < PC_OVERLAY_CELL; x++) {
            f->cell[c][y][x] = ink.near2[y][x] <= HALF_STROKE * HALF_STROKE + 0.05f ? INK : 0;
        }
    }
    for (y = 0; y < PC_OVERLAY_CELL; y++) {
        for (x = 0; x < PC_OVERLAY_CELL; x++) {
            if (f->cell[c][y][x] == 0 && ((x > 0 && f->cell[c][y][x - 1] == INK) || (y > 0 && f->cell[c][y - 1][x] == INK))) {
                f->cell[c][y][x] = SHADOW;
            }
        }
    }
}

/* --- reading the game's --- */

const char *pc_overlay_strokes(char c) {
    unsigned i = (unsigned char)c - ' ';

    return i < sizeof(glyphs) / sizeof(glyphs[0]) ? glyphs[i] : "";
}

int pc_overlay_text_code(char c) {
    unsigned i = (unsigned char)c - ' ';

    return i < PC_OVERLAY_CHARS && codes[i] != NONE ? codes[i] : -1;
}

static int texel(const PcOverlayFont *f, int x, int y) {
    return f->page[y][x / 4] >> (x % 4 * 4) & 15;
}

/* The letters use the texel values 0 to 3 only and are not all empty, and their palette is there: anything else in that place is not the font. */
static int page_is_font(const PcOverlayFont *f) {
    int x, y, any = 0;

    for (y = 0; y < PC_OVERLAY_PAGE_H; y++) {
        for (x = 0; x < PC_OVERLAY_PAGE_W; x++) {
            if ((f->page[y][x] & 0xCCCC) != 0) {
                return 0;
            }
            any |= f->page[y][x];
        }
    }
    return any != 0 && (f->clut[1] | f->clut[2] | f->clut[3]) != 0;
}

/* how many columns of the cell hold ink, from the left */
static int ink_width(const PcOverlayFont *f, int c) {
    int x, y, w = 0;

    for (y = 0; y < PC_OVERLAY_CELL; y++) {
        for (x = w; x < PC_OVERLAY_CELL; x++) {
            if (f->cell[c][y][x] != 0) {
                w = x + 1;
            }
        }
    }
    return w;
}

static void build(PcOverlayFont *f, const PcOverlayGameFont *game) {
    static const u8 plain[4][4] = {{0, 0, 0, 0}, {255, 255, 255, 255}, {128, 128, 128, 255}, {0, 0, 0, 255}};
    int c, i, x, y;

    memset(f->cell, 0, sizeof(f->cell));
    memcpy(f->palette, plain, sizeof(plain));
    for (i = 1; f->from_game && i < 4; i++) {
        for (x = 0; x < 3; x++) {
            int v = f->clut[i] >> (5 * x) & 31;

            f->palette[i][x] = (u8)((u32)v << 3 | (u32)v >> 2);
        }
    }
    for (c = 0; c < PC_OVERLAY_CHARS; c++) {
        int code = f->from_game && codes[c] != NONE ? codes[c] : -1;

        for (y = 0; code >= 0 && y < PC_OVERLAY_CELL; y++) {
            for (x = 0; x < PC_OVERLAY_CELL; x++) {
                f->cell[c][y][x] = (u8)texel(f, code % 21 * PC_OVERLAY_CELL + x, code / 21 * PC_OVERLAY_CELL + y);
            }
        }
        f->ink[c] = (u8)ink_width(f, c);
        if (c == 0 || f->ink[c] != 0) {
            f->advance[c] = code >= 0 ? game->advances[code] : SPACE_STEP;
        } else {
            draw_own(f, c);
            f->ink[c] = (u8)ink_width(f, c);
            f->advance[c] = f->ink[c]; /* the shadow keeps the letters apart */
        }
        if (f->advance[c] > PC_OVERLAY_CELL) {
            f->advance[c] = PC_OVERLAY_CELL;
        }
    }
}

void pc_overlay_font_read(PcOverlayFont *f, const PcOverlayGameFont *game) {
    const u16 *page = game->vram + 256 * 1024 + 960, *palette = game->vram + (game->cluts[0] >> 6 & 511) * 1024 + (game->cluts[0] & 63) * 16;
    int y, changed = f->version == 0;

    for (y = 0; y < PC_OVERLAY_PAGE_H; y++) {
        if (memcmp(f->page[y], page + y * 1024, sizeof(f->page[y])) != 0) {
            memcpy(f->page[y], page + y * 1024, sizeof(f->page[y]));
            changed = 1;
        }
    }
    if (memcmp(f->clut, palette, sizeof(f->clut)) != 0) {
        memcpy(f->clut, palette, sizeof(f->clut));
        changed = 1;
    }
    if (memcmp(f->window, game->window, sizeof(f->window)) != 0 || memcmp(f->edges, game->edges, sizeof(f->edges)) != 0) {
        memcpy(f->window, game->window, sizeof(f->window));
        memcpy(f->edges, game->edges, sizeof(f->edges));
        changed = 1;
    }
    if (changed) {
        f->from_game = page_is_font(f);
        build(f, game);
        f->version++;
    }
}
