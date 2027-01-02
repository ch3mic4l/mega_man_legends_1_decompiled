/* The pictures of the Options screen (src/pc/features/options/options_screen.c, icons) without a game: the file itself is included and only that
 * function kept (tests/test_pc_glyph_pictures.py). The colours are docs/design-2.0/glyphs.md's, "Sharp pictures", written down here. */
#include "features/options/options_screen.c"

#include <stdio.h>
#include <stdlib.h>

#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "pc_option_icons.c:%d: %s\n", __LINE__, #c); exit(1); } } while (0)

static const char *const names[2][8] = {{"B", "Y", "A", "X", "LB", "LT", "RB", "RT"}, {"A", "X", "B", "Y", "L", "ZL", "R", "ZR"}};
static Glyph now[8];
static int on;
static u32 told;

const Glyph *pc_glyph_shown(int i) { return on ? &now[i] : NULL; }
u32 pc_glyph_changes(void) { return told; }
const Glyph *pc_key_names(void) { return NULL; }
const Glyph *pc_glyph_page_keys(const Glyph *keys) { return keys; }
int pc_glyph_original(int i, u16 words[12][3]) { (void)i; (void)words; return 0; }

static void layout(int which) {
    memset(now, 0, sizeof(now));
    for (int i = 0; i < 8; i++) {
        now[i].style = i < 4 ? GLYPH_FACE : GLYPH_CAP;
        strcpy(now[i].label, names[which][i]);
    }
    on = 1;
    told++;
}

/* the ground of disc `at`, left of its letter */
static char ground(const PcOverlayPicture *p, u32 at) {
    const u8 *c = p->rgba + ((size_t)48 * p->w + at * 96 + 12) * 4;

    REQUIRE(c[3] == 255);
    if (c[0] > 200 && c[1] > 150) return 'Y';
    return c[0] > 150 ? 'B' : c[1] > 110 ? 'A' : c[2] > 150 ? 'X' : '?';
}

static void is(const PcOverlayPicture *p, const char *text) {
    static u32 want[96 * 96];
    Glyph g = {.style = GLYPH_CAP};

    strcpy(g.label, text);
    pc_glyph_sharp(&g, NULL, 12, 8, want);
    REQUIRE(p->w == 96 && p->h == 96 && memcmp(p->rgba, want, sizeof(want)) == 0);
}

static int pixels_of(const PcOverlayPicture *p, int r, int g, int b) {
    int n = 0;

    for (size_t i = 0; i < (size_t)p->w * p->h; i++) n += p->rgba[i * 4] == r && p->rgba[i * 4 + 1] == g && p->rgba[i * 4 + 2] == b;
    return n;
}

int main(void) {
    static const int colour[4][3] = {{64, 224, 160}, {255, 92, 92}, {128, 176, 255}, {255, 144, 220}};     /* triangle, circle, cross, square */
    const PcOptionsIcons *i;
    u32 version;

    s.font.version = 5;
    for (int y = 0; y < PC_OVERLAY_PAGE_H; y++) memset(s.font.page[y], 0x11, sizeof(s.font.page[y]));
    memcpy(s.font.palette[1], (u8[]){180, 181, 182, 255}, 4);

    /* the option off: the page's cells */
    i = icons();
    REQUIRE(i->l2.w == 12 && i->r2.w == 12 && i->shapes.w == 48 && i->shapes.h == 12 && i->own[3].w == 12);
    REQUIRE(pixels_of(&i->l2, 180, 181, 182) == 144 && pixels_of(&i->shapes, 180, 181, 182) == 576);

    layout(0);
    i = icons();
    REQUIRE(i->shapes.w == 384 && i->shapes.h == 96 && i->cursor.w == 12);
    REQUIRE(ground(&i->shapes, 0) == 'Y' && ground(&i->shapes, 1) == 'B' && ground(&i->shapes, 2) == 'A' && ground(&i->shapes, 3) == 'X');
    is(&i->l2, "LT");
    is(&i->r2, "RT");
    for (int k = 0; k < 4; k++) {
        REQUIRE(i->own[k].w == 96 && i->own[k].h == 96);
        for (int c = 0; c < 4; c++) REQUIRE((pixels_of(&i->own[k], colour[c][0], colour[c][1], colour[c][2]) > 200) == (c == k));
    }
    version = i->l2.version;
    REQUIRE(icons()->l2.version == version);        /* drawn once */

    layout(1);                                      /* another gamepad, the font page's letters as they were */
    i = icons();
    REQUIRE(i->l2.version != version && i->shapes.version == i->l2.version);
    REQUIRE(ground(&i->shapes, 0) == 'X' && ground(&i->shapes, 1) == 'A' && ground(&i->shapes, 2) == 'B' && ground(&i->shapes, 3) == 'Y');
    is(&i->l2, "ZL");
    is(&i->r2, "ZR");

    on = 0;
    told++;
    i = icons();
    REQUIRE(i->l2.w == 12 && i->shapes.w == 48 && i->own[0].w == 12);
    puts("pc-option-icons: PASS");
    return 0;
}
