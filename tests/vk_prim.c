/* Extra checks for the synthetic GPUSCN02 scenes, using the capture replay. */
#define main vkcmp_main
#include "../src/pc/gpuvk/vkcmp.c"
#undef main
#include "classcensus.h"

/* A raw 16-bit triangle samples (1,1) everywhere. Only its +u neighbour
 * carries the high bit. Substitute that whole texel at one interior pixel. */
static int neighbour(void) {
    u32 area = 0xe407ffff, upload[] = {0xa0000000, 0x00010001, 0x00010002, 0x801f001f};
    u32 tri[] = {0x25000000, 0x00100010, 0x0101, 0x00100020, 0x01000101, 0x00200010, 0x0101};
    u16 sample = 0x801f;
    GpuSoftEnv env;
    const Row *row = &rows[0x25];

    gpu_soft_reset();
    gpu_vk_reset();
    memset(rows, 0, sizeof(rows));
    gpu_soft_gp0(&area, 1);
    gpu_vk_gp0(&area, 1);
    gpu_soft_gp0(upload, 4);
    gpu_vk_gp0(upload, 4);
    memcpy(prev, gpu_soft_vram(), sizeof(prev));
    gpu_soft_env(&env);
    gpu_soft_gp0(tri, 7);
    gpu_vk_gp0(tri, 7);
    if (gpu_soft_vram()[18 * VRAM_W + 18] != 0x001f ||
        !gpu_vk_write_vram(18, 18, 1, 1, &sample) || compare(0x25, tri, 7, &env) ||
        row->differ != 1 || row->mask != 1 || row->tested != 1 || row->far ||
        diff_du[0] != 1 || diff_dv[0] != 0 || print_rows()) {
        fprintf(stderr, "Neighbour texel control failed\n");
        return 1;
    }
    puts("Neighbour texel ALLOWED: +1 u, same colour, opposite mask bit PASS");
    return 0;
}

/* Compare an interior 4x4 tile at scale two against the original pixel
 * grid. The reference sees E1 dither only for the opt-in case. */
static int scaled_phase(void) {
    u32 triangle[] = {0x300a0807, 0, 0x0a0807, 24, 0x0a0807, 24u << 16};
    u32 area = 0xe407ffff, mode = 0xe1000200, off = 0xe1000000;
    u16 got[64], ref[16];
    unsigned i;
    int enabled;

    for (enabled = 0; enabled < 2; enabled++) {
        gpu_soft_reset();
        gpu_vk_reset();
        if (enabled) {
            gpu_vk_scaled_dither(1);
        }
        gpu_soft_gp0(&area, 1);
        gpu_vk_gp0(&area, 1);
        gpu_soft_gp0(enabled ? &mode : &off, 1);
        gpu_vk_gp0(&mode, 1);
        gpu_soft_gp0(triangle, 6);
        gpu_vk_gp0(triangle, 6);
        if (!gpu_soft_read_vram(4, 4, 4, 4, ref) || !gpu_vk_read_display(8, 8, 8, 8, got)) {
            fprintf(stderr, "scale 2 dither mismatch (enabled=%d)\n", enabled);
            return 1;
        }
        for (i = 0; i < 64; i++) {
            if (got[i] != ref[(i / 16) * 4 + (i % 8) / 2]) {
                fprintf(stderr, "scale 2 dither pixel %u (enabled=%d)\n", i, enabled);
                return 1;
            }
        }
    }
    puts("Scale 2 dither: default off and original pixel phase PASS");
    return 0;
}

/* The kinds of drawing no scene of the game sends (the class census, tools/pc/vk_classcensus.py, over the 372 release legs and
 * the 31 stages found none: docs/design-2.0/renderer-plan.md, "Scenes for the side-by-side check"), as a made-up list through
 * both renderers. Which kinds a command of the list is of says classcensus_kinds (psx-spx's rules, no code of either renderer);
 * every command's picture is compared by the harness, and here nothing may differ: the list has only flat colours, lines and
 * raw texels at one texel a pixel. Each kind has its own command code in the list, so a control can aim at it: the first
 * command of that code gets one wrong pixel on the Vulkan side (the harness's --wrong-pixel), the read one wrong pixel in the
 * rectangle it reads, and the run must then count a difference. */
#define XY(x, y) (((u32)(y) << 16) | (u32)(x))
#define UNSEEN_READ (NO_CODE + 1u)
enum { UNSEEN_TEX_W = 32, UNSEEN_TEX_H = 32, UNSEEN_READ_W = 128, UNSEEN_READ_H = 40 };

static u32 unseen_count[CC_COUNT];
static u32 unseen_reads, unseen_bad_reads;

static int unseen_send(const u32 *words, u32 count) {
    u32 cmd = words[0] >> 24;
    GpuSoftEnv env;
    u32 kinds, k;

    gpu_soft_env(&env);
    kinds = classcensus_kinds(words[0], cmd >= 0x24 && cmd <= 0x2F && (cmd & 4u) && count > 4 ? words[4] : 0, env.e);
    for (k = 0; k < CC_COUNT; k++) {
        unseen_count[k] += (kinds >> k) & 1u;
    }
    if (play_command(words, count, NULL)) {
        return -1;
    }
    return cmd == 0xA0 ? compare(0xA0, NULL, 0, &env) : 0;
}

/* one run of the list; `wrong`: NO_CODE, a command code or UNSEEN_READ. Returns the differing pixels and wrong read words it
 * counted, or -1 when a renderer failed. */
static long unseen_run(u32 wrong) {
    static u32 tex[3 + UNSEEN_TEX_W * UNSEEN_TEX_H / 2];
    static const u32 setup[] = {0xe3000000, 0xe407ffff, 0xe5000000, 0xe1000101, 0xe2000000, 0xe6000000};
    static const u32 fill[] = {0x02203040, XY(0, 256), XY(320, 240)};
    static const u32 polyline[] = {0x48f08040, XY(10, 266), XY(60, 266), XY(60, 290), XY(20, 280), 0x55555555};
    static const u32 dither_on[] = {0xe1000301}, dither_off[] = {0xe1000101};
    static const u32 dline_a[] = {0x500000ff, XY(10, 300), 0x0000ff00, XY(150, 300)};
    static const u32 dline_b[] = {0x50102030, XY(10, 305), 0x00f0e0d0, XY(100, 330)};
    static const u32 dline_c[] = {0x5800ff00, XY(160, 300), 0x000000ff, XY(210, 304), 0x00ff0000, XY(180, 330), 0x55555555};
    static const u32 window_on[] = {0xe2000421}, window_off[] = {0xe2000000};
    static const u32 wquad[] = {0x2d808080, XY(10, 340), 0x0000, XY(42, 340), 0x01010020, XY(10, 372), 0x2000, XY(42, 372), 0x2020};
    static const u32 wrect[] = {0x65808080, XY(60, 340), 0x0404, XY(40, 24)};
    static const u32 semi3_on[] = {0xe1000161}, semi3_off[] = {0xe1000101};
    static const u32 srect[] = {0x62808080, XY(10, 390), XY(30, 20)};
    static const u32 stri[] = {0x22ff4020, XY(50, 390), XY(90, 390), XY(50, 420)};
    static const u32 squad[] = {0x2f808080, XY(100, 390), 0x0000, XY(132, 390), 0x01610020, XY(100, 422), 0x2000, XY(132, 422), 0x2020};
    static const u32 sline[] = {0x42c0c0c0, XY(140, 390), XY(170, 410)};
    static const u32 mask_set[] = {0xe6000001}, mask_check[] = {0xe6000002}, mask_both[] = {0xe6000003}, mask_off[] = {0xe6000000};
    static const u32 mrect[] = {0x60a0b0c0, XY(10, 430), XY(40, 20)};
    static const u32 mtri[] = {0x20304050, XY(60, 430), XY(90, 430), XY(60, 450)};
    static const u32 mup[] = {0xa0000000, XY(100, 430), XY(4, 2), 0x7fff001f, 0x03e07c00, 0x0001001f, 0x7c1f03ff};
    static const u32 mcopy[] = {0x80000000, XY(10, 430), XY(120, 430), XY(20, 10)};
    static const u32 cquad[] = {0x28ffffff, XY(0, 425), XY(150, 425), XY(0, 455), XY(150, 455)};
    static const u32 ccopy[] = {0x80000000, XY(0, 300), XY(20, 432), XY(60, 12)};
    static const u32 cup[] = {0xa0000000, XY(98, 428), XY(4, 2), 0x00ff7c00, 0x001f03e0, 0x7fff0001, 0x56781234};
    static const u32 brect[] = {0x60c0b0a0, XY(30, 440), XY(100, 12)};
    static const u32 rd[] = {0xc0000000, XY(0, 420), XY(UNSEEN_READ_W, UNSEEN_READ_H)};
    static const struct { const u32 *w; u32 n; } list[] = {
        {setup, 1}, {setup + 1, 1}, {setup + 2, 1}, {setup + 3, 1}, {setup + 4, 1}, {setup + 5, 1}, {tex, 3 + UNSEEN_TEX_W * UNSEEN_TEX_H / 2},
        {fill, 3}, {polyline, 6},
        {dither_on, 1}, {dline_a, 4}, {dline_b, 4}, {dline_c, 7}, {dither_off, 1},
        {window_on, 1}, {wquad, 9}, {wrect, 4}, {window_off, 1},
        {semi3_on, 1}, {srect, 3}, {stri, 4}, {squad, 9}, {sline, 3}, {semi3_off, 1},
        {mask_set, 1}, {mrect, 3}, {mtri, 4}, {mup, 7}, {mcopy, 4},
        {mask_check, 1}, {cquad, 5}, {ccopy, 4}, {cup, 7},
        {mask_both, 1}, {brect, 3}, {mask_off, 1}};
    uint64_t differ = 0;
    u32 i;

    tex[0] = 0xa0000000;
    tex[1] = XY(64, 0);
    tex[2] = XY(UNSEEN_TEX_W, UNSEEN_TEX_H);
    for (i = 0; i < UNSEEN_TEX_W * UNSEEN_TEX_H / 2; i++) {       /* no texel 0 (a textured primitive leaves that one out); every third with bit 15 */
        u32 a = ((2 * i * 37u + 5u) & 0x7fffu) | 1u, b = (((2 * i + 1) * 37u + 5u) & 0x7fffu) | 1u;

        tex[3 + i] = (a | (i % 3 == 0 ? 0x8000u : 0u)) | ((b | (i % 3 == 1 ? 0x8000u : 0u)) << 16);
    }
    gpu_soft_reset();
    gpu_vk_reset();
    memset(rows, 0, sizeof(rows));
    memset(prev, 0, sizeof(prev));
    memset(unseen_count, 0, sizeof(unseen_count));
    unseen_reads = unseen_bad_reads = 0;
    wrong_code = wrong == UNSEEN_READ ? NO_CODE : wrong;
    wrong_done = 0;
    for (i = 0; i < sizeof(list) / sizeof(list[0]); i++) {
        if (unseen_send(list[i].w, list[i].n)) {
            wrong_code = NO_CODE;
            return -1;
        }
    }
    wrong_code = NO_CODE;
    if (wrong == UNSEEN_READ) {
        u16 bad = gpu_soft_vram()[(420 + 7) * VRAM_W + 5] ^ 1u;

        if (!gpu_vk_write_vram(5, 420 + 7, 1, 1, &bad)) {
            return -1;
        }
    }
    if (unseen_send(rd, 3)) {
        return -1;
    }
    for (i = 0; i < UNSEEN_READ_W * UNSEEN_READ_H / 2; i++) {
        u32 ref = gpu_soft_gpuread(), got = gpu_vk_gpuread();
        const u16 *px = gpu_soft_vram() + (420 + (2 * i) / UNSEEN_READ_W) * VRAM_W + (2 * i) % UNSEEN_READ_W;

        unseen_reads++;
        unseen_bad_reads += ref != got || (wrong != UNSEEN_READ && ref != ((u32)px[0] | ((u32)px[1] << 16)));
    }
    for (i = 0; i < 256; i++) {
        differ += rows[i].differ;
    }
    return gpu_vk_error() ? -1 : (long)(differ + unseen_bad_reads);
}

static int unseen(void) {
    static const struct { int kind; u32 code; } kinds[] = {
        {CC_POLYLINE, 0x48}, {CC_DITHER_LINE, 0x50}, {CC_WINDOW_POLYGON, 0x2d}, {CC_WINDOW_RECTANGLE, 0x65}, {CC_SEMI_3, 0x62},
        {CC_MASK_SET, 0x60}, {CC_MASK_CHECK, 0x28}, {CC_READ, UNSEEN_READ}};
    u32 counts[CC_COUNT], i;
    long clean = unseen_run(NO_CODE);
    int bad = 0;

    memcpy(counts, unseen_count, sizeof(counts));
    if (clean != 0 || unseen_reads != UNSEEN_READ_W * UNSEEN_READ_H / 2) {
        fprintf(stderr, "Unseen kinds: the made-up list differs: %ld pixels or read words (%u of %u read words wrong)\n", clean,
                (unsigned)unseen_bad_reads, (unsigned)unseen_reads);
        (void)print_rows();
        return 1;
    }
    for (i = 0; i < sizeof(kinds) / sizeof(kinds[0]); i++) {
        long control;

        if (counts[kinds[i].kind] == 0) {
            fprintf(stderr, "Unseen kinds: the made-up list holds no command of the kind %s\n", classcensus_name(kinds[i].kind));
            bad = 1;
            continue;
        }
        control = unseen_run(kinds[i].code);
        if (control <= 0 || (kinds[i].code != UNSEEN_READ && (!wrong_done || rows[kinds[i].code].differ == 0)) ||
            (kinds[i].code == UNSEEN_READ && unseen_bad_reads == 0)) {
            fprintf(stderr, "Unseen kinds: control of %s: one wrong pixel was not counted (%ld)\n", classcensus_name(kinds[i].kind), control);
            bad = 1;
            continue;
        }
        printf("Unseen kind %s: %u commands of the made-up list, nothing differs; control (one wrong pixel): %ld counted PASS\n",
               classcensus_name(kinds[i].kind), (unsigned)counts[kinds[i].kind], control);
    }
    return bad;
}

/* ---- m7-shadowscope20afix1: polygons with a vertex outside VRAM's rows and columns -------------------------------------------
 * The Cardon scene's ground polygons have a vertex at y = 1023 under the drawing offset 256: the sum wraps to -769 (gpu_soft.c,
 * R14), the polygon is some 1,780 rows tall, and the two renderers disagreed about one pixel along its edge. Here such polygons
 * go through both renderers flat and white on black, so that every pixel is exact:
 *   - the two game commands' vertices (triangle and quad), each also with its vertices in the other order (the other winding),
 *     and with the wrapping vertex at 767 (the sum 1023: the last that does not wrap) and 768 (the first that does);
 *   - the same on the other axis (x under the offset 256);
 *   - a hunt: random triangles and quads under random offsets and drawing areas, with and without the wrap;
 *   - the two game commands word for word, textured, through the harness's judge (no far pixel).
 * Three sides must agree on every pixel: the software GPU's VRAM, the Vulkan GPU's native VRAM, and an oracle written here from
 * the rule alone (a pixel at an integer position is inside, or on a top or a left edge; psx-spx's size limit; the sum wrapped to
 * 11 signed bits or not). At scale N the Vulkan GPU's large picture is judged by the scale's own rule: the same rule on the
 * vertices times N, at every pixel of the drawing area times N.
 * A planted fault (`pc_vkprim --wrapped FAULT`) must end with 1 and its line `wrapped: FAULT ... found`. */
typedef struct {
    s32 x, y;
} WPt;

typedef struct {
    const char *name;
    int quad;
    WPt v[4];           /* as the command holds them, before the offset */
    s32 off_x, off_y;
    s32 ax0, ay0, aw, ah;
} WCase;

/* the list's drawing area and the hunt's (larger) are read at every scale up to 8: both fit w_disp */
enum { W_AREA_W = 320, W_AREA_H = 240, W_MAX_SCALE = 8, W_HUNT_W = 512, W_HUNT_H = 256, W_HUNT = 200, W_HUNT_MIN = 20 };
enum { WF_NONE, WF_PIXEL, WF_DISPLAY, WF_ORACLE, WF_VACANT, WF_TEXTURE, WF_TEXEL2, WF_MOVE, WF_PAIRS, WF_STEEP, WF_STEEPV, WF_PAIR1, WF_PAIR2,
       WF_LAST = WF_PAIR2 };

static u16 w_disp[(size_t)W_HUNT_W * W_MAX_SCALE * W_HUNT_H * W_MAX_SCALE];
static int w_fault;
static u32 w_seed;

static u32 w_rand(void) {
    w_seed ^= w_seed << 13;
    w_seed ^= w_seed >> 17;
    w_seed ^= w_seed << 5;
    return w_seed;
}

static s32 w_range(s32 lo, s32 hi) {
    return lo + (s32)(w_rand() % (u32)(hi - lo + 1));
}

static s32 w_clamp11(s32 v) {
    return v < -1024 ? -1024 : v > 1023 ? 1023 : v;
}

/* the oracle's own sum of a vertex and the offset */
static s32 w_sum(s32 v, s32 off, int wrap) {
    s32 s = v + off;

    return wrap ? ((s + 1024) & 2047) - 1024 : s;
}

/* the oracle: is the pixel at (px, py) of the picture `n` times as large covered by the triangle a, b, c times n? */
static int w_tri_covers(WPt a, WPt b, WPt c, s32 n, s32 px, s32 py) {
    WPt p[3];
    int64_t area;
    int k;

    p[0] = a;
    p[1] = b;
    p[2] = c;
    area = (int64_t)(b.x - a.x) * (c.y - a.y) - (int64_t)(b.y - a.y) * (c.x - a.x);
    if (area == 0) {
        return 0;
    }
    if (area < 0) {
        p[1] = c;
        p[2] = b;
    }
    for (k = 0; k < 3; k++) {
        WPt s = p[k], e = p[(k + 1) % 3];
        int64_t ex = (int64_t)(e.x - s.x) * n, ey = (int64_t)(e.y - s.y) * n;
        int64_t w = ex * (py - (int64_t)s.y * n) - ey * (px - (int64_t)s.x * n);

        if (w < 0 || (w == 0 && !(ey < 0 || (ey == 0 && ex > 0)))) {
            return 0;       /* outside, or on an edge that is neither a top nor a left one */
        }
    }
    return 1;
}

static int w_far(WPt a, WPt b) {
    s32 dx = a.x > b.x ? a.x - b.x : b.x - a.x, dy = a.y > b.y ? a.y - b.y : b.y - a.y;

    return dx > 1023 || dy > 511;
}

/* the oracle for a whole command: the summed vertices in `s`, and 0 when psx-spx's size limit leaves the polygon undrawn */
static int w_drawn(const WCase *c, int wrap, WPt s[4]) {
    int i, nv = c->quad ? 4 : 3;

    for (i = 0; i < nv; i++) {
        s[i].x = w_sum(c->v[i].x, c->off_x, wrap);
        s[i].y = w_sum(c->v[i].y, c->off_y, wrap);
    }
    if (w_fault == WF_ORACLE) {
        s[1].x += 1;
    }
    if (w_far(c->v[0], c->v[1]) || w_far(c->v[1], c->v[2]) || w_far(c->v[2], c->v[0])) {
        return 0;
    }
    return !(c->quad && (w_far(c->v[1], c->v[2]) || w_far(c->v[2], c->v[3]) || w_far(c->v[3], c->v[1])));
}

static int w_covers(const WCase *c, const WPt s[4], int drawn, s32 n, s32 px, s32 py) {
    return drawn && (w_tri_covers(s[0], s[1], s[2], n, px, py) || (c->quad && w_tri_covers(s[1], s[2], s[3], n, px, py)));
}

/* One polygon through both renderers. Returns the number of sides that disagree somewhere (0: all agree), or -1 when a
 * renderer failed; *covered: the pixels the oracle has inside the drawing area at scale 1. */
static int w_case(const WCase *c, u32 scale, int wrap, long *covered, int spoil) {
    u32 words[16], n = 0, i;
    WPt s[4];
    int drawn, bad = 0, said = 0, first = 1;
    s32 x, y;
    /* the command's colour as VRAM holds it, known here and not taken from a renderer: a polygon that covers no pixel of the
     * original grid can still cover pixels of the large picture (hunt 55 of the seed 5EEDCAFE at scale 4, a sliver between two rows) */
    const u16 white = 0x7FFF;
    const u16 *soft;

    gpu_soft_set_offset_wrap(wrap);
    gpu_soft_reset();
    gpu_vk_reset();
    words[n++] = E3(c->ax0, c->ay0);
    words[n++] = E4(c->ax0 + c->aw - 1, c->ay0 + c->ah - 1);
    words[n++] = E5(c->off_x, c->off_y);
    words[n++] = CMD(c->quad ? 0x28 : 0x20, RGB(255, 255, 255));
    for (i = 0; i < (c->quad ? 4u : 3u); i++) {
        words[n++] = ((((u32)c->v[i].y) & 0x7FFu) << 16) | (((u32)c->v[i].x) & 0x7FFu);
    }
    /* gp0 returns the commands it ran: the three settings and the polygon */
    if (gpu_soft_gp0(words, n) != 4 || gpu_vk_gp0(words, n) != 4) {
        return -1;
    }
    drawn = w_drawn(c, wrap, s);
    soft = gpu_soft_vram();
    *covered = 0;
    /* the software GPU against the oracle, over all of VRAM */
    for (y = 0; y < (s32)VRAM_H; y++) {
        for (x = 0; x < (s32)VRAM_W; x++) {
            int in = x >= c->ax0 && x < c->ax0 + c->aw && y >= c->ay0 && y < c->ay0 + c->ah && w_covers(c, s, drawn, 1, x, y);
            u16 got = soft[(size_t)y * VRAM_W + x];

            *covered += in;
            if (in && first) {
                first = 0;
                if (spoil && !gpu_vk_write_vram((u32)x, (u32)y, 1, 1, &(u16){0x0001})) {
                    return -1;
                }
            }
            if ((got != 0) != in || (in && got != white)) {
                if (!said) {
                    printf("wrapped: %s scale %u wrap %d: the software GPU and the oracle differ at (%d, %d): %04X, oracle %s\n", c->name,
                           (unsigned)scale, wrap, x, y, (unsigned)got, in ? "inside" : "outside");
                }
                said = 1;
            }
        }
    }
    bad += said;
    /* the Vulkan GPU's native VRAM against the software GPU's, word for word */
    if (!gpu_vk_read_vram(0, 0, VRAM_W, VRAM_H, cur)) {
        return -1;
    }
    if (w_fault != WF_DISPLAY) {
        for (i = 0, said = 0; i < VRAM_WORDS && !said; i++) {
            if (cur[i] != soft[i]) {
                printf("wrapped: %s scale %u wrap %d: native VRAM differs at (%u, %u): original %04X, vulkan %04X\n", c->name,
                       (unsigned)scale, wrap, (unsigned)(i % VRAM_W), (unsigned)(i / VRAM_W), (unsigned)soft[i], (unsigned)cur[i]);
                said = 1;
            }
        }
        bad += said;
    }
    /* the large picture against the oracle at this scale, over the drawing area */
    if (!gpu_vk_read_display((u32)c->ax0 * scale, (u32)c->ay0 * scale, (u32)c->aw * scale, (u32)c->ah * scale, w_disp)) {
        return -1;
    }
    for (y = 0, said = 0; y < c->ah * (s32)scale && !said; y++) {
        for (x = 0; x < c->aw * (s32)scale && !said; x++) {
            int in = w_covers(c, s, drawn, (s32)scale, c->ax0 * (s32)scale + x, c->ay0 * (s32)scale + y);
            u16 got = w_disp[(size_t)y * (size_t)(c->aw * (s32)scale) + (size_t)x];

            if (got != (in ? white : 0)) {
                printf("wrapped: %s scale %u wrap %d: the large picture differs from the scale's rule at (%d, %d): %04X, oracle %s\n",
                       c->name, (unsigned)scale, wrap, c->ax0 * (s32)scale + x, c->ay0 * (s32)scale + y, (unsigned)got,
                       in ? "inside" : "outside");
                said = 1;
            }
        }
    }
    return bad + said;
}

#define WV(x, y) {x, y}
#define W_Y(name, quad, a, b, c, d) {name, quad, {a, b, c, d}, 0, 256, 0, 256, W_AREA_W, W_AREA_H}
#define W_X(name, quad, a, b, c, d) {name, quad, {a, b, c, d}, 256, 0, 704, 0, W_AREA_W, W_AREA_H}
/* the drawing area and offset of the y cases are the Cardon scene's (E3040000 E407BD3F E5080000); `draws`: a pixel is expected
 * with the wrap (1), without it (2), both (3) or never (0), which the oracle must confirm (no case passes by drawing nothing
 * where it is meant to draw) */
static const struct {
    WCase c;
    int draws;
} w_fixed[] = {
    {W_Y("triangle of the game (y 1023)", 0, WV(209, 550), WV(286, 1023), WV(230, 754), WV(0, 0)), 1},
    {W_Y("triangle of the game, turned", 0, WV(209, 550), WV(230, 754), WV(286, 1023), WV(0, 0)), 1},
    {W_Y("quad of the game (y 1023)", 1, WV(231, 734), WV(401, 734), WV(287, 1023), WV(592, 1023)), 1},
    {W_Y("quad of the game, turned", 1, WV(401, 734), WV(231, 734), WV(592, 1023), WV(287, 1023)), 1},
    {W_Y("triangle, y 767 (the sum 1023 does not wrap)", 0, WV(209, 550), WV(286, 767), WV(230, 754), WV(0, 0)), 0},
    {W_Y("triangle, y 768 (the sum 1024 wraps)", 0, WV(209, 550), WV(286, 768), WV(230, 754), WV(0, 0)), 1},
    {W_Y("triangle, y 768, turned", 0, WV(209, 550), WV(230, 754), WV(286, 768), WV(0, 0)), 1},
    {W_Y("quad, y 767", 1, WV(231, 734), WV(401, 734), WV(287, 767), WV(592, 767)), 0},
    {W_Y("quad, y 768", 1, WV(231, 734), WV(401, 734), WV(287, 768), WV(592, 768)), 1},
    {W_Y("quad, y 768, turned", 1, WV(401, 734), WV(231, 734), WV(592, 768), WV(287, 768)), 1},
    {W_X("triangle, x 767 (no wrap)", 0, WV(550, 100), WV(767, 180), WV(700, 220), WV(0, 0)), 3},
    {W_X("triangle, x 768 (wraps)", 0, WV(550, 100), WV(768, 180), WV(700, 220), WV(0, 0)), 3},
    {W_X("triangle, x 1023", 0, WV(550, 100), WV(1023, 180), WV(700, 220), WV(0, 0)), 3},
    {W_X("triangle, x 1023, turned", 0, WV(550, 100), WV(700, 220), WV(1023, 180), WV(0, 0)), 3},
    {W_X("quad, x 767", 1, WV(550, 60), WV(550, 200), WV(767, 90), WV(767, 230)), 3},
    {W_X("quad, x 768", 1, WV(550, 60), WV(550, 200), WV(768, 90), WV(768, 230)), 3},
    {W_X("quad, x 1023", 1, WV(550, 60), WV(550, 200), WV(1023, 90), WV(1023, 230)), 3},
    {W_X("quad, x 1023, turned", 1, WV(550, 200), WV(550, 60), WV(1023, 230), WV(1023, 90)), 3},
};

/* a random polygon of the hunt; *beyond: a summed vertex lies outside twice a viewport of VRAM's size (-512..1535, -256..767) */
static void w_random(WCase *c, int wrap, int *beyond) {
    s32 cx, cy;
    int i;

    c->name = "hunt";
    c->quad = (int)(w_rand() & 1u);
    c->off_x = w_range(-1024, 1023);
    c->off_y = w_range(-1024, 1023);
    c->aw = W_HUNT_W;
    c->ah = W_HUNT_H;
    c->ax0 = w_range(0, (s32)VRAM_W - c->aw);
    c->ay0 = w_range(0, (s32)VRAM_H - c->ah);
    cx = w_range(-1024, 1023);
    cy = w_range(-1024, 1023);
    if (w_fault == WF_VACANT) {         /* the fault `vacant` keeps every polygon inside VRAM */
        c->off_x = c->off_y = 0;
        cx = w_range(300, 700);
        cy = w_range(150, 350);
    } else if (w_rand() & 1u) {
        /* half of them aimed: the middle's sum inside VRAM on one axis and, on the other, about the seam of the wrap (the sum
         * 1023 | -1024) or, without the wrap, about the edge of twice VRAM's size */
        s32 tx = w_range(100, 900), ty = w_range(50, 450);
        int side = (int)(w_rand() & 1u);

        if (w_rand() & 1u) {
            tx = wrap ? w_range(963, 1083) : side ? w_range(-700, -400) : w_range(1400, 1700);
        } else {
            ty = wrap ? w_range(963, 1083) : side ? w_range(-450, -150) : w_range(650, 950);
        }
        c->off_x = w_clamp11(tx / 2 + w_range(-100, 100));
        c->off_y = w_clamp11(ty / 2 + w_range(-100, 100));
        cx = w_clamp11(tx - c->off_x);
        cy = w_clamp11(ty - c->off_y);
    }
    if (!wrap && w_fault != WF_VACANT && (w_rand() & 1u)) {
        /* without the wrap, half of them built from their sums: one vertex outside twice VRAM's size on one side, the others in
         * or near a drawing area that lies at that side, every pair inside psx-spx's size limit; then an offset under which
         * every vertex fits its 11 bits */
        WPt sum[4];
        s32 lo, hi, side = (s32)(w_rand() & 3u);
        s32 minx, maxx, miny, maxy;

        c->ax0 = side == 0 ? w_range(0, 200) : side == 1 ? (s32)VRAM_W - c->aw : c->ax0;
        c->ay0 = side == 2 ? w_range(0, 100) : side == 3 ? (s32)VRAM_H - c->ah : c->ay0;
        sum[0].x = side == 0 ? w_range(-800, -513) : side == 1 ? w_range(1536, 1800) : w_range(c->ax0 - 200, c->ax0 + c->aw + 200);
        sum[0].y = side == 2 ? w_range(-400, -257) : side == 3 ? w_range(768, 900) : w_range(c->ay0 - 100, c->ay0 + c->ah + 100);
        do {
            for (i = 1; i < 4; i++) {
                lo = side < 2 ? c->ax0 : c->ax0 - 200;
                hi = side < 2 ? c->ax0 + c->aw : c->ax0 + c->aw + 200;
                lo = side == 1 && lo < sum[0].x - 1023 ? sum[0].x - 1023 : lo;
                hi = side == 0 && hi > sum[0].x + 1023 ? sum[0].x + 1023 : hi;
                sum[i].x = w_range(lo, hi);
                lo = side >= 2 ? c->ay0 : c->ay0 - 100;
                hi = side >= 2 ? c->ay0 + c->ah : c->ay0 + c->ah + 100;
                lo = side == 3 && lo < sum[0].y - 511 ? sum[0].y - 511 : lo;
                hi = side == 2 && hi > sum[0].y + 511 ? sum[0].y + 511 : hi;
                sum[i].y = w_range(lo, hi);
            }
        } while (c->quad && (sum[1].x == sum[0].x || sum[1].x == sum[3].x));
        /* the vertex outside is not always the first of the command */
        i = (int)(w_rand() % (c->quad ? 4u : 3u));
        {
            WPt t = sum[0];

            sum[0] = sum[i];
            sum[i] = t;
        }
        minx = maxx = sum[0].x;
        miny = maxy = sum[0].y;
        for (i = 1; i < 4; i++) {
            minx = sum[i].x < minx ? sum[i].x : minx;
            maxx = sum[i].x > maxx ? sum[i].x : maxx;
            miny = sum[i].y < miny ? sum[i].y : miny;
            maxy = sum[i].y > maxy ? sum[i].y : maxy;
        }
        c->off_x = w_range(maxx - 1023 < -1024 ? -1024 : maxx - 1023, minx + 1024 > 1023 ? 1023 : minx + 1024);
        c->off_y = w_range(maxy - 1023 < -1024 ? -1024 : maxy - 1023, miny + 1024 > 1023 ? 1023 : miny + 1024);
        for (i = 0; i < 4; i++) {
            c->v[i].x = sum[i].x - c->off_x;
            c->v[i].y = sum[i].y - c->off_y;
        }
    } else {
        do {
            for (i = 0; i < 4; i++) {
                c->v[i].x = w_clamp11(cx + w_range(-500, 500));
                c->v[i].y = w_clamp11(cy + w_range(-250, 250));
            }
            /* not a rectangle with sides along the axes: the Vulkan GPU keeps those on the original grid at every scale */
        } while (c->quad && (c->v[1].x == c->v[0].x || c->v[1].x == c->v[3].x));
    }
    *beyond = 0;
    for (i = 0; i < (c->quad ? 4 : 3); i++) {
        s32 x = w_sum(c->v[i].x, c->off_x, wrap), y = w_sum(c->v[i].y, c->off_y, wrap);

        *beyond |= x < -512 || x > 1535 || y < -256 || y > 767;
    }
}

/* the commands of the Cardon scene word for word (frames 4895 and 4899 of the run m7-shadowscope20a reported; frame 4897, the far
 * pixel left after the viewport's repair: at (248, 457) the software GPU's v is 21.0015 and takes texel 21, the exact v is 20.986
 * and the Vulkan GPU takes texel 20, one texel apart), on a made-up texture and palette, through the harness's judge: no far
 * pixel, every differing pixel judged */
static const u32 w_env[] = {0xE3040000u, 0xE407BD3Fu, 0xE5080000u, 0xE100041Du, 0xE2000000u};
static u32 w_pal[16];       /* the made-up palette: a texel's entry is 1 to 15, entry e of row v and column word c is 1 + (c + v) % 15 */

/* the scene's settings, the made-up texture and its palette, to the software GPU and (vk) the Vulkan GPU: 0, or -1 */
static int w_texture(int vk) {
    static u32 up[3 + 64 * 32 / 2];
    u32 clut[3 + 8], i;

    up[0] = 0xA0000000u;
    up[1] = (256u << 16) | 832u;        /* the page 1Dh: (832, 256), 4 bits a texel */
    up[2] = (32u << 16) | 64u;
    for (i = 0; i < 64u * 32u / 2u; i++) {
        up[3 + i] = 0x11111111u * (1u + (i + i / 32u) % 15u);       /* every texel an entry 1 to 15: none transparent */
    }
    clut[0] = 0xA0000000u;
    clut[1] = (505u << 16) | 0u;        /* the palette 7E40h: (0, 505) */
    clut[2] = (1u << 16) | 16u;
    for (i = 0; i < 8; i++) {
        clut[3 + i] = P5(2 * i + 1, 31 - 2 * i, 10 + i) | (P5(31 - i, 2 * i + 2, 20 - i) << 16);
        w_pal[2 * i] = clut[3 + i] & 0xFFFFu;
        w_pal[2 * i + 1] = clut[3 + i] >> 16;
    }
    if (gpu_soft_gp0(w_env, 5) != 5 || gpu_soft_gp0(up, 3 + 64 * 32 / 2) != 1 || gpu_soft_gp0(clut, 11) != 1) {
        return -1;
    }
    return vk && (gpu_vk_gp0(w_env, 5) != 5 || gpu_vk_gp0(up, 3 + 64 * 32 / 2) != 1 || gpu_vk_gp0(clut, 11) != 1) ? -1 : 0;
}

static const u32 w_tri[] = {0x24808080u, 0x022600D1u, 0x7E4000FFu, 0x03FF011Eu, 0x001D1FFFu, 0x02F200E6u, 0x000010FFu};
static const u32 w_tri2[] = {0x24808080u, 0x022000D1u, 0x7E4000FFu, 0x03FF011Fu, 0x001D1FFFu, 0x02E800E7u, 0x000010FFu};
static const u32 w_quad[] = {0x2C808080u, 0x02DE00E7u, 0x7E4000C0u, 0x02DE0191u, 0x001D00DFu, 0x03FF011Fu, 0x00001FC0u, 0x03FF0250u,
                             0x00001FDFu};
/* Two more commands of the game word for word, each the one far pixel of a situation run with "Fix flicker" off (2026-12-24): a
 * 2Ch quad of the town (frame 6295; page 1Ch, palette 7C40h; the third vertex's sum wraps: y 785 + 256) and a semi-transparent 2Eh
 * quad of the arena (frame 7615; page 5 with mode 2, background minus texel, palette 3EF4h; three of its sums wrap, so its two
 * triangles lie over each other). */
static const u32 w_quad_town[] = {0x2C808080u, 0x02C1FFC2u, 0x7C406FC0u, 0x02A9011Bu, 0x001C6FDFu, 0x0311FFC2u, 0x000077C0u, 0x02F9011Bu,
                                  0x000077DFu};
static const u32 w_quad_arena[] = {0x2E808080u, 0x03050002u, 0x3EF4E0E0u, 0x02F20053u, 0x0045E0FFu, 0x034A0001u, 0x2E80FFE0u, 0x03320060u,
                                   0x3EF4FFFFu};

/* one GP0(A0h) of 4-bit texels to both renderers: the VRAM words x0..x0+w-1, y0..y0+h-1 of the page at (px, py); the texel (u, v)
 * is the palette entry 1 + (u + vmul v) % 15, so the texel one or two away in either direction is another entry (vmul 4), or
 * each of the 15 texels up to two columns and one row away is an entry of its own (vmul 5) */
static int w_texels(u32 px, u32 py, u32 x0, u32 y0, u32 w, u32 h, u32 vmul) {
    static u32 up[3 + 512];
    u32 i, j, n = w * h / 2;

    if ((w & 1u) != 0 || n > 512) {
        return -1;
    }
    up[0] = 0xA0000000u;
    up[1] = (y0 << 16) | x0;
    up[2] = (h << 16) | w;
    for (i = 0; i < n; i++) {
        up[3 + i] = 0;
        for (j = 0; j < 8; j++) {
            u32 u = 4 * (x0 + (2 * i) % w - px) + j, v = y0 + (2 * i) / w - py;

            up[3 + i] |= (1u + (u + vmul * v) % 15u) << (4 * j);
        }
    }
    return gpu_soft_gp0(up, 3 + n) == 1 && gpu_vk_gp0(up, 3 + n) == 1 ? 0 : -1;
}

/* the textures and palettes of the two quads above, and a grey ground under the drawing area for the semi-transparent one; the
 * arena's palette has the semi-transparency bit in every entry and channels of at most 12, so that grey 25 minus one texel and
 * minus two are told apart: 0, or -1 */
static int w_texture2(void) {
    static const u32 fill[] = {0x02C8C8C8u, (256u << 16) | 0u, (240u << 16) | 320u};
    u32 clut[2][3 + 8], i;

    for (i = 0; i < 2; i++) {
        clut[i][0] = 0xA0000000u;
        clut[i][1] = i == 0 ? (497u << 16) | 0u : (251u << 16) | 832u;      /* the palettes 7C40h: (0, 497), and 3EF4h: (832, 251) */
        clut[i][2] = (1u << 16) | 16u;
    }
    for (i = 0; i < 16; i++) {
        u32 town = w_pal[i], arena = 0x8000u | P5(i % 13u, (3 * i) % 13u, (5 * i) % 13u);

        clut[0][3 + i / 2] = (i & 1u) ? clut[0][3 + i / 2] | (town << 16) : town;
        clut[1][3 + i / 2] = (i & 1u) ? clut[1][3 + i / 2] | (arena << 16) : arena;
    }
    if (w_texels(768, 256, 814, 364, 12, 16, 4) != 0 || w_texels(320, 0, 374, 216, 10, 40, 4) != 0) {
        return -1;
    }
    for (i = 0; i < 2; i++) {
        if (gpu_soft_gp0(clut[i], 11) != 1 || gpu_vk_gp0(clut[i], 11) != 1) {
            return -1;
        }
    }
    return gpu_soft_gp0(fill, 3) == 1 && gpu_vk_gp0(fill, 3) == 1 ? 0 : -1;
}

/* For the town's quad once more: the ground again, and its palette with the entries 4, 8 and 12 transparent (0000h), so that in
 * the strip where its two triangles lie over each other the first shows through the second's holes: 0, or -1 */
static int w_holes(void) {
    static const u32 fill[] = {0x02C8C8C8u, (256u << 16) | 0u, (240u << 16) | 320u};
    u32 clut[3 + 8], i;

    clut[0] = 0xA0000000u;
    clut[1] = (497u << 16) | 0u;
    clut[2] = (1u << 16) | 16u;
    for (i = 0; i < 16; i++) {
        u32 c = i != 0 && i % 4u == 0 ? 0u : w_pal[i];

        clut[3 + i / 2] = (i & 1u) ? clut[3 + i / 2] | (c << 16) : c;
    }
    return gpu_soft_gp0(clut, 11) == 1 && gpu_vk_gp0(clut, 11) == 1 && gpu_soft_gp0(fill, 3) == 1 && gpu_vk_gp0(fill, 3) == 1 ? 0 : -1;
}

/* A third command of the game word for word, the one far pixel of the situation `special-weapon` (2026-12-24; both states of
 * "Fix flicker"): a semi-transparent 2Eh quad of sub-city 1's street (frame 5916; page Eh with mode 1, background plus texel,
 * palette 3D08h; colour 30h, 30h, 48h). No sum wraps: the quad is a sliver seen from its edge, (71,116) (65,125) (71,115)
 * (66,124), and its two triangles lie over each other all the same. The second runs 66 texels of u a pixel, so the quad's u
 * step is 2. The pixel (68, 120) lies on the edge both triangles share, half way along it: u 80.5 and v 81.5 in each. */
static const u32 w_quad_street[] = {0x2E483030u, 0x00740047u, 0x3D08455Au, 0x007D0041u, 0x002E5E5Du, 0x00730047u, 0x00004544u, 0x007C0042u,
                                    0x00005E40u};

/* For the street's quad: the game's drawing area and offset of that frame (the upper buffer, no offset), black under it, its
 * texture (vmul 5: no two of the 15 moves within its steps give a texel the same entry) and its palette. Entry e (1 to 15,
 * d = e - 8) is, after the command's colour (a texel channel c gives c * 30h >> 7, or c * 48h >> 7 for blue), red d*d % 8,
 * green d*d / 8 and blue d + 7, with the semi-transparency bit: two entries added to black never saturate, and the sum of
 * two entries names both (d1 + d2 and d1*d1 + d2*d2), so no other two entries give the same pixel: 0, or -1 */
static int w_street(void) {
    static const u32 env[] = {0xE3000000u, 0xE403BD3Fu, 0xE5000000u, 0xE100042Eu, 0xE2000000u};
    static const u32 fill[] = {0x02000000u, 0u, (240u << 16) | 320u};
    u32 clut[3 + 8], i;

    clut[0] = 0xA0000000u;
    clut[1] = (244u << 16) | 128u;      /* the palette 3D08h: (128, 244) */
    clut[2] = (1u << 16) | 16u;
    for (i = 0; i < 16; i++) {
        u32 sq = (i > 8 ? i - 8 : 8 - i) * (i > 8 ? i - 8 : 8 - i);
        u32 c = i == 0 ? 0u : 0x8000u | P5(((sq % 8u) * 128u + 47u) / 48u, ((sq / 8u) * 128u + 47u) / 48u, ((i - 1u) * 128u + 71u) / 72u);

        clut[3 + i / 2] = (i & 1u) ? clut[3 + i / 2] | (c << 16) : c;
    }
    if (gpu_soft_gp0(env, 5) != 5 || gpu_vk_gp0(env, 5) != 5 || w_texels(896, 0, 910, 64, 12, 36, 5) != 0) {     /* the page Eh: (896, 0) */
        return -1;
    }
    return gpu_soft_gp0(clut, 11) == 1 && gpu_vk_gp0(clut, 11) == 1 && gpu_soft_gp0(fill, 3) == 1 && gpu_vk_gp0(fill, 3) == 1 ? 0 : -1;
}

static u16 w_pic[2][VRAM_WORDS];

/* The fault `pair2`, for the quad `w` about to be drawn from the picture `prev` under `e`: the software GPU's picture with the
 * first triangle's texels two rows away (out of the judge's reach) and the second's as they are, and the first pixel where that
 * picture is none of the pictures the judge accepts (each triangle's texels moved by up to su in u and sv in v: 81 pictures at
 * the steps 1, 1). `flip` (the street's quad, whose texture gives a texel two rows away the entry of one a row back): the picture
 * as it came with bit 4 of the red channel flipped in every pixel the quad changed, in place of the two rows. The steps are the
 * caller's own figures, not the judge's. Leaves the software GPU as it found it. The pixel's VRAM index and, in *colour, its
 * colour in that picture; VRAM_WORDS when there is none. */
static u32 w_pair2(const u32 *w, u32 n, const GpuSoftEnv *e, s32 su, s32 sv, int flip, u16 *colour) {
    static u8 other[VRAM_WORDS];
    const u16 *soft = gpu_soft_vram();
    u32 i;
    s32 nu = 2 * su + 1, moves = nu * (2 * sv + 1), m1, m2;

    soft_restore(prev, e);
    gpu_soft_set_texel_move(0, flip ? 0 : 2);
    gpu_soft_set_texel_move_second(0, 0);
    (void)gpu_soft_gp0(w, n);
    memcpy(w_pic[0], soft, sizeof(w_pic[0]));
    for (i = 0; i < VRAM_WORDS; i++) {
        other[i] = !flip || w_pic[0][i] != prev[i];
        w_pic[0][i] ^= flip && w_pic[0][i] != prev[i] ? 0x0010u : 0u;
    }
    for (m1 = 0; m1 < moves; m1++) {
        for (m2 = 0; m2 < moves; m2++) {
            soft_restore(prev, e);
            gpu_soft_set_texel_move(m1 % nu - su, m1 / nu - sv);
            gpu_soft_set_texel_move_second(m2 % nu - su, m2 / nu - sv);
            (void)gpu_soft_gp0(w, n);
            for (i = 0; i < VRAM_WORDS; i++) {
                other[i] &= soft[i] != w_pic[0][i];
            }
        }
    }
    gpu_soft_set_texel_move(0, 0);
    soft_restore(prev, e);
    for (i = 0; i < VRAM_WORDS && !other[i]; i++) {
    }
    *colour = i < VRAM_WORDS ? w_pic[0][i] : 0;
    return i;
}

/* The other side of the judge's pairs, for the same quad: the first pixel, and in *colour its colour, that a pair of different moves
 * within su, sv gives and no single move within them does. A judge that knows the pairs calls it near, one that does not calls it
 * far. The renderer used to leave such a pixel by itself (a tie on the shared edge, taken either way); since ties are exact it has to be
 * planted. VRAM_WORDS when there is none. */
static u32 w_pair1(const u32 *w, u32 n, const GpuSoftEnv *e, s32 su, s32 sv, u16 *colour) {
    static u8 other[VRAM_WORDS];
    const u16 *soft = gpu_soft_vram();
    s32 nu = 2 * su + 1, moves = nu * (2 * sv + 1), m1, m2, m;
    u32 i = VRAM_WORDS;

    for (m1 = 0; m1 < moves && i == VRAM_WORDS; m1++) {
        for (m2 = 0; m2 < moves && i == VRAM_WORDS; m2++) {
            soft_restore(prev, e);
            gpu_soft_set_texel_move(m1 % nu - su, m1 / nu - sv);
            gpu_soft_set_texel_move_second(m2 % nu - su, m2 / nu - sv);
            (void)gpu_soft_gp0(w, n);
            memcpy(w_pic[0], soft, sizeof(w_pic[0]));
            for (i = 0; i < VRAM_WORDS; i++) {
                other[i] = w_pic[0][i] != prev[i];
            }
            for (m = 0; m < moves; m++) {
                soft_restore(prev, e);
                gpu_soft_set_texel_move(m % nu - su, m / nu - sv);
                (void)gpu_soft_gp0(w, n);
                for (i = 0; i < VRAM_WORDS; i++) {
                    other[i] &= soft[i] != w_pic[0][i];
                }
            }
            for (i = 0; i < VRAM_WORDS && !other[i]; i++) {
            }
        }
    }
    gpu_soft_set_texel_move(0, 0);
    soft_restore(prev, e);
    *colour = i < VRAM_WORDS ? w_pic[0][i] : 0;
    return i;
}

/* the software GPU's picture of the textured polygon `w` on the made-up texture, its texels moved by (du, dv): 0, or -1 */
static int w_picture(const u32 *w, u32 n, s32 du, s32 dv, u16 *out) {
    int r;

    gpu_soft_set_offset_wrap(1);
    gpu_soft_reset();
    if (w_texture(0) != 0) {
        return -1;
    }
    gpu_soft_set_texel_move(du, dv);
    r = gpu_soft_gp0(w, n) == 1 ? 0 : -1;
    gpu_soft_set_texel_move(0, 0);
    memcpy(out, gpu_soft_vram(), sizeof(w_pic[0]));
    return r;
}

/* The judge's device itself (gpu_soft_set_texel_move), on the software GPU alone, by one definition: a polygon drawn with its
 * texels moved by (du, dv) is, word for word, the polygon drawn with every vertex's texture coordinates moved by (du, dv), as long
 * as no coordinate leaves 0..255; a pixel's coordinate that would leave the range stays at its end (a triangle whose u is 255, or
 * whose v is 0, everywhere is the same picture when moved outward: a wrap to the other side would take another column or row of
 * the made-up texture). Each case also has to differ from the polygon as it came, or it proves nothing. The fault `move` asks the
 * software GPU for two more rows than the case says: every case must then fail. Returns the cases that failed, or -1. */
static int w_moved(void) {
    static const u32 flat_v[] = {0x24808080u, 0x022000D1u, 0x7E4000FFu, 0x03FF011Fu, 0x001D00FFu, 0x02E800E7u, 0x000000FFu};
    static const struct {
        const char *name;
        const u32 *w;
        u32 n;
        s32 du, dv;
        int shifted;        /* 1: against the vertices' coordinates moved; 0: against the polygon as it came (the range's end) */
    } cases[] = {
        {"quad 2Ch, texels (1, 1) against its vertices moved", w_quad, 9, 1, 1, 1},
        {"quad 2Ch, texels (-1, 1) against its vertices moved", w_quad, 9, -1, 1, 1},
        {"triangle 24h, texels (0, 1) against its vertices moved", w_tri, 7, 0, 1, 1},
        {"triangle 24h of frame 4897, texels (-1, 1) against its vertices moved", w_tri2, 7, -1, 1, 1},
        {"triangle with u 255 everywhere, texels (1, 0): the picture as it came", w_tri2, 7, 1, 0, 0},
        {"triangle with v 0 everywhere, texels (0, -1): the picture as it came", flat_v, 7, 0, -1, 0},
    };
    u32 i, k, failed = 0;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        u32 w[9], idx = 1, nv = cases[i].n == 9 ? 4u : 3u, v;
        size_t differ = 0, moved_px = 0;
        s32 other_dv = cases[i].shifted ? cases[i].dv : 1;     /* a move that is no clamp, to see that the case can differ */

        memcpy(w, cases[i].w, cases[i].n * sizeof(u32));
        for (v = 0; v < nv && cases[i].shifted; v++) {
            s32 tu, tv;

            idx += 1;       /* past the position word (a flat polygon: no colour words) */
            tu = (s32)(w[idx] & 0xFFu) + cases[i].du;
            tv = (s32)((w[idx] >> 8) & 0xFFu) + cases[i].dv;
            if (tu < 0 || tu > 255 || tv < 0 || tv > 255) {
                printf("wrapped: moved: %s: a coordinate leaves 0..255: not a case of this kind\n", cases[i].name);
                return -1;
            }
            w[idx] = (w[idx] & ~0xFFFFu) | (u32)tu | ((u32)tv << 8);
            idx++;
        }
        if (w_picture(w, cases[i].n, 0, 0, w_pic[0]) != 0
            || w_picture(cases[i].w, cases[i].n, cases[i].du, cases[i].dv + 2 * (w_fault == WF_MOVE), w_pic[1]) != 0) {
            return -1;
        }
        for (k = 0; k < VRAM_WORDS; k++) {
            differ += w_pic[0][k] != w_pic[1][k];
        }
        /* the control: the polygon as it came against a move inside the range */
        if (w_picture(cases[i].w, cases[i].n, 0, 0, w_pic[0]) != 0
            || w_picture(cases[i].w, cases[i].n, cases[i].shifted ? cases[i].du : 0, other_dv, w_pic[1]) != 0) {
            return -1;
        }
        for (k = 0; k < VRAM_WORDS; k++) {
            moved_px += w_pic[0][k] != w_pic[1][k];
        }
        printf("wrapped: moved: %s: %zu pixels differ (a move inside the range changes %zu)%s\n", cases[i].name, differ, moved_px,
               differ != 0 || moved_px == 0 ? ": FAIL" : "");
        failed += differ != 0 || moved_px == 0;
    }
    if (w_fault == WF_MOVE) {       /* found only when every case saw it */
        return failed == sizeof(cases) / sizeof(cases[0]) ? (int)failed : 0;
    }
    return (int)failed;
}

static int w_textured(u32 scale) {
    const u32 *const tri = w_tri, *const tri2 = w_tri2, *const quad = w_quad;
    u32 i, planted = VRAM_WORDS;
    u16 planted_colour = 0;
    int k, bad = 0, folded_bad = 0, street_bad = 0;

    gpu_soft_set_offset_wrap(1);
    gpu_soft_reset();
    gpu_vk_reset();
    memset(rows, 0, sizeof(rows));
    if (w_texture(1) != 0) {
        return -1;
    }
    for (k = 0; k < (w_fault == WF_NONE || w_fault == WF_PAIR1 ? 8 : 7); k++) {
        static const char *const names[] = {"triangle 24h", "quad 2Ch", "triangle 24h of frame 4897", "quad 2Ch of the town",
                                            "quad 2Eh of the arena", "quad 2Ch of the town on a texture with transparent texels",
                                            "quad 2Eh of sub-city 1's street",
                                            "quad 2Eh of the street with a pixel that only a pair gives"};
        const u32 *w = k == 0 ? tri : k == 1 ? quad : k == 2 ? tri2 : k == 4 ? w_quad_arena : k >= 6 ? w_quad_street : w_quad_town;
        u32 n = k == 0 || k == 2 ? 7u : 9u, code = w[0] >> 24;
        int folded = k >= 4;        /* the three whose far pixels lay where the quad's triangles lie over each other */
        GpuSoftEnv e;

        if ((k == 3 && w_texture2() != 0) || (k == 5 && w_holes() != 0) || (k >= 6 && w_street() != 0)) {
            return -1;
        }
        /* the faults of the judge's pairs (vkcmp.c, far_pixels): `pairs` tries none; `steep` and `steepv` judge the quad with a
         * step of 3 in u, in v (the first step that gets no pairs); `pair1` gives pairs only to a quad whose steps are 1 (the rule
         * before the street's quad, whose u step is 2); `pair2` plants what no pair within reach gives. Each must leave far
         * pixels in a folded quad, `pair1` in the street's with the planted pixel (w_pair1: also drawn without a fault, where that
         * pixel must be the one that differs and be near) and in no other. */
        no_pairs = w_fault == WF_PAIRS && folded;
        step_floor[0] = w_fault == WF_STEEP && folded ? 3 : 0;
        step_floor[1] = w_fault == WF_STEEPV && folded ? 3 : 0;
        pair_step = w_fault == WF_PAIR1 ? 1 : 0;
        show_far = w_fault == WF_NONE ? 4 : 0;      /* a far pixel is printed with what it would need (vkcmp.c, compare) */
        memset(&rows[code], 0, sizeof(rows[code]));     /* each command its own figures */
        memcpy(prev, gpu_soft_vram(), sizeof(prev));
        gpu_soft_env(&e);
        if (w_fault == WF_PAIR2 && folded) {
            planted = w_pair2(w, n, &e, k == 6 ? 2 : 1, 1, k == 6, &planted_colour);
            if (planted == VRAM_WORDS) {
                printf("wrapped: FAULT pair2: the game's %s: no pixel that only a pair out of reach gives\n", names[k]);
                return -1;
            }
        }
        if (k == 7 && (planted = w_pair1(w, n, &e, 2, 1, &planted_colour)) == VRAM_WORDS) {
            printf("wrapped: the game's %s: there is none\n", names[k]);
            return -1;
        }
        if (gpu_soft_gp0(w, n) != 1 || gpu_vk_gp0(w, n) != 1) {
            return -1;
        }
        if (((w_fault == WF_PAIR2 && folded) || k == 7) && !gpu_vk_write_vram(planted % VRAM_W, planted / VRAM_W, 1, 1, &planted_colour)) {
            return -1;
        }
        if (w_fault == WF_TEXTURE) {    /* the game's fault itself: the Vulkan side leaves the background at one covered pixel */
            const u16 *soft = gpu_soft_vram();

            for (i = 0; i < VRAM_WORDS && soft[i] == prev[i]; i++) {
            }
            if (i == VRAM_WORDS || !gpu_vk_write_vram(i % VRAM_W, i / VRAM_W, 1, 1, &prev[i])) {
                return -1;
            }
        }
        if (w_fault == WF_TEXEL2 && k == 0) {
            /* a texel two rows away where the step is one: the Vulkan side gets, at the first covered pixel, the palette entry two
             * after the software GPU's (this triangle's u is 255 everywhere, so a move in u changes no entry, a row changes it by
             * one, and two is out of the judge's reach) */
            const u16 *soft = gpu_soft_vram();
            u32 e2;

            for (i = 0; i < VRAM_WORDS && soft[i] == prev[i]; i++) {
            }
            for (e2 = 1; e2 < 16 && (i == VRAM_WORDS || w_pal[e2] != soft[i]); e2++) {
            }
            if (i == VRAM_WORDS || e2 == 16 || !gpu_vk_write_vram(i % VRAM_W, i / VRAM_W, 1, 1, &(u16){(u16)w_pal[(e2 + 1) % 15 + 1]})) {
                printf("wrapped: FAULT texel2: no covered pixel with an entry of the palette to plant it on\n");
                return -1;
            }
        }
        if (compare(code, w, n, &e) != 0) {
            return -1;
        }
        show_far = 0;
        no_pairs = 0;
        step_floor[0] = step_floor[1] = 0;
        pair_step = 0;
        folded_bad += folded && rows[code].far != 0;
        street_bad += k == 7 && rows[code].far != 0;
        bad |= k == 7 && rows[code].differ == 0;        /* the planted pixel was not even seen */
        if (rows[code].touched == 0 || rows[code].far != 0 || rows[code].tested != rows[code].differ || rows[code].mask != 0) {
            printf("wrapped: the game's %s scale %u: %llu pixels touched, %llu differ, %llu far, %llu without a verdict, %llu mask\n",
                   names[k], (unsigned)scale, (unsigned long long)rows[code].touched,
                   (unsigned long long)rows[code].differ, (unsigned long long)rows[code].far,
                   (unsigned long long)(rows[code].differ - rows[code].tested), (unsigned long long)rows[code].mask);
            bad = 1;        /* the next command is still drawn and judged: each prints its own line */
            continue;
        }
        printf("wrapped: the game's %s scale %u: %llu pixels touched, %llu differ, all near, 0 far\n", names[k],
               (unsigned)scale, (unsigned long long)rows[code].touched, (unsigned long long)rows[code].differ);
    }
    if (w_fault == WF_PAIR2) {      /* planted in the three folded quads: found only when all three saw it */
        return folded_bad == 3;
    }
    if (w_fault == WF_PAIR1) {      /* found by the street's quad, and the two whose steps are 1 still judged by their pairs */
        return street_bad == 1 && folded_bad == 1;
    }
    if (w_fault == WF_PAIRS || w_fault == WF_STEEP || w_fault == WF_STEEPV) {       /* found by a folded quad, not by anything else */
        return folded_bad != 0;
    }
    return bad;
}

/* everything at one scale: 0 equal, 1 a difference (or a case that proves nothing), -1 a renderer failed */
static int w_scale(u32 scale) {
    int wrap, bad = 0, r;
    u32 i;
    long covered;

    for (wrap = 1; wrap >= 0; wrap--) {
        u32 failed = 0, beyond_draws = 0, hunt_failed = 0;

        for (i = 0; i < sizeof(w_fixed) / sizeof(w_fixed[0]); i++) {
            int spoil = (w_fault == WF_PIXEL || w_fault == WF_DISPLAY) && i == 0 && wrap == 1;

            r = w_case(&w_fixed[i].c, scale, wrap, &covered, spoil);
            if (r < 0) {
                return -1;
            }
            if (((w_fixed[i].draws >> (wrap ? 0 : 1)) & 1) != (covered > 0)) {
                printf("wrapped: %s scale %u wrap %d: the oracle has %ld pixels in the drawing area, the case is listed as %s\n",
                       w_fixed[i].c.name, (unsigned)scale, wrap, covered, ((w_fixed[i].draws >> (wrap ? 0 : 1)) & 1) ? "drawing" : "empty");
                r++;
            }
            failed += r != 0;
        }
        printf("wrapped: scale %u wrap %d: %u polygons of the list, %u differ\n", (unsigned)scale, wrap,
               (unsigned)(sizeof(w_fixed) / sizeof(w_fixed[0])), (unsigned)failed);
        bad |= failed != 0;
        /* VKPRIM_HUNT_SEED=HEX: another hunt (a seed of the caller's choice, eight hex digits, not 0); the line of a
         * differing polygon prints the seed it ran under */
        w_seed = 0x20261223u;
        if (getenv("VKPRIM_HUNT_SEED") != NULL) {
            char *end;
            unsigned long given = strtoul(getenv("VKPRIM_HUNT_SEED"), &end, 16);

            if (*end != '\0' || end - getenv("VKPRIM_HUNT_SEED") != 8 || (u32)given == 0) {
                printf("wrapped: VKPRIM_HUNT_SEED is not eight hex digits above 0\n");
                return 2;
            }
            w_seed = (u32)given;
        }
        w_seed += scale * 16u + (u32)wrap;
        for (i = 0; i < W_HUNT; i++) {
            WCase c;
            int beyond;

            w_random(&c, wrap, &beyond);
            r = w_case(&c, scale, wrap, &covered, 0);
            if (r < 0) {
                return -1;
            }
            if (r != 0) {
                printf("wrapped: hunt %u (seed %08X) scale %u wrap %d: %s offset (%d, %d) area (%d, %d) vertices (%d, %d) (%d, %d) (%d, %d) "
                       "(%d, %d)\n", (unsigned)i, 0x20261223u + scale * 16u + (u32)wrap, (unsigned)scale, wrap, c.quad ? "quad" : "triangle",
                       c.off_x, c.off_y, c.ax0, c.ay0, c.v[0].x, c.v[0].y, c.v[1].x, c.v[1].y, c.v[2].x, c.v[2].y, c.v[3].x, c.v[3].y);
            }
            hunt_failed += r != 0;
            beyond_draws += beyond && covered > 0;
        }
        printf("wrapped: scale %u wrap %d: hunt of %u random polygons, %u with a vertex outside twice VRAM's size and a pixel in the "
               "drawing area, %u differ\n", (unsigned)scale, wrap, (unsigned)W_HUNT, (unsigned)beyond_draws, (unsigned)hunt_failed);
        if (beyond_draws < W_HUNT_MIN) {
            printf("wrapped: scale %u wrap %d: the hunt holds fewer than %u such polygons: it proves nothing\n", (unsigned)scale, wrap,
                   (unsigned)W_HUNT_MIN);
            bad = 1;
        }
        bad |= hunt_failed != 0;
    }
    gpu_soft_set_offset_wrap(1);
    r = w_textured(scale);
    if (r >= 0 && scale == 1) {     /* the software GPU alone: once */
        int m = w_moved();

        r = m < 0 ? -1 : (r || m);
    }
    return r < 0 ? -1 : (bad || r);
}

static int wrapped(const char *fault) {
    static const char *const names[] = {"", "pixel", "display", "oracle", "vacant", "texture", "texel2", "move", "pairs", "steep", "steepv", "pair1",
                                        "pair2"};
    static const u32 scales[] = {1, 2, 4, 8};
    char err[512];
    u32 i;
    int bad = 0;

    for (w_fault = WF_NONE; fault != NULL && strcmp(fault, names[w_fault]) != 0;) {
        if (++w_fault > WF_LAST) {
            fprintf(stderr, "wrapped: no such fault: %s\n", fault);
            return 2;
        }
    }
    for (i = 0; i < sizeof(scales) / sizeof(scales[0]); i++) {
        int r;

        if (w_fault != WF_NONE && scales[i] != (w_fault == WF_DISPLAY ? 2u : 1u)) {
            continue;       /* a fault is planted at one scale: the large picture's at 2, the others at 1 */
        }
        if (gpu_vk_init(scales[i], NULL, err, sizeof(err))) {
            fprintf(stderr, "wrapped: scale %u: %s\n", (unsigned)scales[i], err);
            return 3;
        }
        r = w_scale(scales[i]);
        if (r < 0) {
            fprintf(stderr, "wrapped: scale %u: %s\n", (unsigned)scales[i], gpu_vk_error() ? gpu_vk_error() : "a renderer did not take its words");
            gpu_vk_shutdown();
            return 3;
        }
        gpu_vk_shutdown();
        bad |= r;
    }
    if (w_fault != WF_NONE) {
        printf("wrapped: FAULT %s: %s\n", names[w_fault], bad ? "found" : "NOT FOUND");
    } else {
        printf("wrapped: %s\n", bad ? "FAIL" : "PASS (scales 1, 2, 4, 8; with and without the wrap; the list and the hunt at each)");
    }
    return bad;
}

int main(int argc, char **argv) {
    SweepChecks checks = {0};
    u32 scenes;
    size_t size = 0;
    u8 *data;
    char err[512];
    int rc;

    if ((argc == 2 || argc == 3) && strcmp(argv[1], "--wrapped") == 0) {
        return wrapped(argc == 3 ? argv[2] : NULL);
    }
    if (argc != 2 || !(data = read_file(argv[1], &size))) {
        return 2;
    }
    if (gpu_vk_init(1, NULL, err, sizeof(err))) {
        fprintf(stderr, "%s\n", err);
        free(data);
        return 3;
    }
    rc = play_image(data, size, &scenes, &checks);
    free(data);
    if (rc) {
        fprintf(stderr, "scene %u: %s\n", scene_no, gpu_vk_error() ? gpu_vk_error() : "invalid sweep or failed readback");
    } else {
        printf("V1-V6: %u scenes, %u unsupported commands, %u GPUREAD words, %u wrong\n", scenes, checks.skipped, checks.reads, checks.bad_reads);
        printf("Texture window: %u commands, %u mismatches\n", checks.windows, checks.bad_windows);
        rc = checks.skipped || !checks.reads || checks.bad_reads || !checks.windows || checks.bad_windows || neighbour() || unseen();
    }
    gpu_vk_shutdown();
    if (!rc) {
        if (gpu_vk_init(2, NULL, err, sizeof(err))) {
            fprintf(stderr, "%s\n", err);
            return 3;
        }
        rc = scaled_phase();
        gpu_vk_shutdown();
    }
    return rc;
}
