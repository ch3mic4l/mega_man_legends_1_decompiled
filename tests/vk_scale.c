/* V9. Run with tools/pc/vk_scale.sh. Use the harness file reader but replay
 * without per-command repair. Never print pixels from captures. */
#define main comparison_main
#include "../src/pc/gpuvk/vkcmp.c"
#undef main
#include <time.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "V9 line %d scale %u: %s\n", __LINE__, n, #expr); exit(1); } } while (0)
#define SEND(a) gpu_vk_gp0(a, sizeof(a) / sizeof(*a))
#define XY(x,y) ((u32)(x) | ((u32)(y) << 16))
static u32 n, seed;
static const u32 area = 0xe407ffff;
enum { CAPTURES = 9 };
static u16 image[1024*1024], native[VRAM_WORDS], reference[CAPTURES][VRAM_WORDS];
static const char *names[CAPTURES] = {"title","stage","street","talk","items","parts","options","map","shop"};

static u32 random_word(void) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static void start(void) {
    gpu_vk_reset();
    gpu_vk_gp0(&area, 1);
}

typedef struct { int x, y; } Point;

static int edge(Point a, Point b, int x, int y) {
    return (b.x-a.x)*(y-a.y) - (b.y-a.y)*(x-a.x);
}

/* Half planes at integer positions, independent of Vulkan's viewport,
 * floating-point interpolation and the software GPU's span walker. */
static int inside(Point *v, int x, int y) {
    int sign = edge(v[0], v[1], v[2].x, v[2].y), i;
    if (!sign) return 0;
    for (i = 0; i < 3; i++) {
        Point a = v[i], b = v[(i + (sign > 0 ? 1 : 2)) % 3];
        int e = edge(a,b,x,y);
        if (e < 0 || (!e && (a.y < b.y || (a.y == b.y && a.x > b.x)))) return 0;
    }
    return 1;
}

static void triangles(void) {
    Point v[64][3];
    u32 i, k, x, y, side = 128*n, fine = 0;
    start();
    for (i = 0; i < 64; i++) {
        u32 draw[4] = {0x200000ff};
        for (k = 0; k < 3; k++) {
            u32 a = (i%8)*16 + random_word()%16, b = (i/8)*16 + random_word()%16;
            draw[k+1] = XY(a,b);
            v[i][k] = (Point){(int)(a*n),(int)(b*n)};
        }
        SEND(draw);
    }
    CHECK(gpu_vk_read_display(0,0,side,side,image));
    CHECK(gpu_vk_read_vram(0,0,128,128,native));
    for (y = 0; y < side; y++) {
        for (x = 0; x < side; x++) {
            u16 actual = image[y*side+x], coarse = native[(y/n)*128+x/n];
            CHECK(actual == 31*inside(v[(y/(16*n))*8+x/(16*n)], (int)x, (int)y));
            if (y%n == 0 && x%n == 0) CHECK(actual == coarse);
            fine += actual != coarse;
        }
    }
    CHECK(n == 1 || fine > 0);
    printf("V9 N=%u 64 triangles %u edge samples, %u changed subpixels, integer reduction error 0\n",n,side*side,fine);
}

/* Additive mode makes a hole, single hit and double hit distinct. Test
 * separate draws (including the snapshot barrier) and a single quad. */
static void seams(void) {
    u32 pair[] = {0xe1000020, 0x22000040, 0, 17, XY(0,13),
                  0x22000040, 17, XY(0,13), XY(17,13),
                  0x62000040, XY(17,0), XY(3,13), 0x62000040, XY(20,0), XY(5,13),
                  0x2a000040, XY(0,13), XY(25,13), XY(0,26), XY(25,26)};
    u32 diamond[] = {0x2a000040, XY(10,0), XY(20,10), XY(0,10), XY(10,20)};
    Point corners[] = {{10*n,0}, {20*n,10*n}, {0,10*n}, {10*n,20*n}};
    start();
    SEND(pair);
    CHECK(gpu_vk_read_display(0,0,25*n,26*n,image));
    for (u32 i = 0; i < 25*26*n*n; i++) CHECK(image[i] == 8);
    start();
    gpu_vk_gp0(pair,1);
    SEND(diamond);
    CHECK(gpu_vk_read_display(0,0,20*n,20*n,image));
    for (u32 y = 0; y < 20*n; y++) {
        for (u32 x = 0; x < 20*n; x++) {
            int hit = inside(corners,x,y) || inside(corners+1,x,y);
            CHECK(image[y*20*n+x] == 8*hit);
        }
    }
}

static void sprites(void) {
    u16 tex[64];
    u32 cmds[] = {0xe1003108, 0x65000000, 0, 0x0707, XY(8,8),
                  0x2f808080, 8, 0x0707, 15, 0x01080700, XY(8,7), 7, XY(15,7), 0,
                  0xe1000200, 0x500b0c09, XY(0,10), 0x888888, XY(14,12)};
    GpuVkStats stats;
    start();
    for (u32 i = 0; i < 64; i++) tex[i] = (u16)(0x8000 + 17*i);
    CHECK(gpu_vk_write_vram(512,0,8,8,tex));
    gpu_vk_filter_3d(1);
    SEND(cmds);
    gpu_vk_filter_3d(0);
    gpu_vk_stats(&stats);
    CHECK(stats.rectangles == 1 && stats.sprites == 1 && stats.lines == 1 && !stats.polygons);
    CHECK(gpu_vk_read_vram(0,0,16,16,native) && native[0] == tex[63]);
    CHECK(gpu_vk_read_display(0,0,16*n,16*n,image));
    for (u32 i = 0; i < 256*n*n; i++) {
        u32 k = i/(16*n*n)*16+(i%(16*n))/n;
        if (image[i] != native[k])
            fprintf(stderr,"synthetic sprite x=%u y=%u got=%04x expected=%04x\n",
                    i%(16*n), i/(16*n), image[i], native[k]);
        CHECK(image[i] == native[k]);
    }
}

/* Title_draw_lower_quads, with a direct-colour coordinate pattern in
 * place of the indexed page. Exercise the complete last row and column. */
static void panels(void) {
    static u16 tex[256*256], base[5][256*24];
    for (u32 i = 0; i < 256*256; i++) tex[i] = 0x8000 | (i & 32767);
    start();
    CHECK(gpu_vk_write_vram(512,0,256,256,tex));
    gpu_vk_filter_3d(1);
    for (u32 flip = 0; flip < 5; flip++) {
        u32 u = flip&1 ? 255 : 0, v = flip&2 ? 200 : 176;
        u32 end = flip == 4 ? 1 : 255-u;
        u32 cmd[] = {0x2c808080, XY(32,208), u+256*v, XY(288,208), 0x01080000+end+256*v,
                     XY(32,232), u+256*(376-v), XY(288,232), end+256*(376-v)};
        SEND(cmd);
        CHECK(gpu_vk_read_vram(32,208,256,24,native));
        CHECK(native[0] == tex[u+256*v]);
        if (n == 1) memcpy(base[flip],native,sizeof(base[flip]));
        CHECK(!memcmp(base[flip],native,sizeof(base[flip])));
        CHECK(gpu_vk_read_display(32*n,208*n,256*n,24*n,image));
        for (u32 i = 0; i < 256*24*n*n; i++)
            CHECK(image[i] == base[flip][i/(256*n*n)*256+i%(256*n)/n]);
    }
    gpu_vk_filter_3d(0);
    GpuVkStats stats;
    u32 reject[] = {0x28808080,0,16,XY(0,16),XY(17,16),
                    0x38808080,0,0x808081,16,0x808080,XY(0,16),0x808080,XY(16,16)};
    SEND(reject);
    gpu_vk_stats(&stats);
    CHECK(stats.sprites == 5 && stats.polygons == 2);
    printf("V9 N=%u title 256x24 all flips and stretched strip exact\n",n);
}

/* Two indexed rectangles and a 2Eh map cell. Subtraction of a fractional
 * green value makes the last pixel of an odd span distinguishable. */
static void indexed(void) {
    static u16 base[12*10];
    u16 clut[256] = {0}, packed[] = {0x4321,0x8765,0xcba9,0x1211,0x1413,0x1615,0x1817,0x1a19,0x1c1b};
    u16 cell[2*5];
    u32 draw[] = {0xe1000008,0x65000000,0,0x00300000,XY(12,1),
                  0xe1000088,0x65000000,XY(0,1),0x00300006,XY(12,1),
                  0x60808080,XY(0,2),XY(12,8),
                  0x2e404040,XY(0,2),0x00300100,XY(12,2),0x00480106,
                  XY(0,10),0x0500,XY(12,10),0x0506};
    start();
    for (u32 i = 1; i < 256; i++) clut[i] = 0x8060 | (i & 31);
    for (u32 i = 0; i < 10; i++) cell[i] = 0x1111;
    CHECK(gpu_vk_write_vram(768,0,256,1,clut));
    CHECK(gpu_vk_write_vram(512,0,9,1,packed));
    CHECK(gpu_vk_write_vram(512,1,2,5,cell));
    SEND(draw);
    CHECK(gpu_vk_read_vram(0,0,12,10,native));
    for (u32 i = 0; i < 12; i++) {
        CHECK(native[i] == clut[i+1]);
        CHECK(native[12+i] == clut[i+17]);
    }
    u32 lone = 0;
    for (u32 i = 24; i < 120; i++) {
        CHECK(native[i] == 0xc1f0 || native[i] == 0xc1d0);
        lone += native[i] == 0xc1d0;
    }
    CHECK(lone && lone < 96);
    if (n == 1) memcpy(base,native,sizeof(base));
    CHECK(!memcmp(base,native,sizeof(base)));
    CHECK(gpu_vk_read_display(0,0,12*n,10*n,image));
    for (u32 i = 0; i < 120*n*n; i++) {
        u32 k = i/(12*n*n)*12+i%(12*n)/n;
        if (k < 24) CHECK(image[i] == base[k]); /* palette */
        else CHECK(image[i] == native[k]); /* 2Eh */
    }
    printf("V9 N=%u 4-bit, 8-bit and stretched 2Eh exact\n",n);
}

/* Fixed-seed twins. A direct texture ramp changes at most one step
 * per texel on either axis. Additive blending exercises the RT snapshot. */
static void shaded(void) {
    static u16 base[128*128];
    u16 tex[16*16];
    u32 background[] = {0xe1000020,0x60404040,0,XY(128,128)};
    start();
    for (u32 i = 0; i < 256; i++) tex[i] = 0x8000 | (i/16)*32 | (i%16);
    CHECK(gpu_vk_write_vram(512,0,16,16,tex));
    SEND(background);
    for (u32 i = 0; i < 64; i++) {
        u32 x = i%8*16, y = i/8*16;
        u32 a = XY(x,y+random_word()%4), b = XY(x+12+random_word()%4,y);
        u32 c = XY(x+random_word()%4,y+12+random_word()%4);
        u32 draw[] = {0x27000000,a,random_word()&0xf0f,b,0x01280000|(random_word()&0xf0f),c,random_word()&0xf0f};
        u32 grad[] = {0x32000000|(random_word()&0x7f7f7f),a,random_word()&0x7f7f7f,b,random_word()&0x7f7f7f,c};
        if (i&1) SEND(draw); else SEND(grad);
    }
    CHECK(gpu_vk_read_display(0,0,128*n,128*n,image));
    CHECK(gpu_vk_read_vram(0,0,128,128,native));
    if (n == 1) memcpy(base,native,sizeof(base));
    CHECK(!memcmp(base,native,sizeof(base)));
    for (u32 i = 0; i < 128*128; i++) {
        if (!near_px(image[i/128*128*n*n+i%128*n],base[i],1)) {
            fprintf(stderr,"V9 scaled triangle mismatch N=%u tile=%u x=%u y=%u got=%04x expected=%04x\n",
                    n,i/2048*8+i%128/16,i%128,i/128,image[i/128*128*n*n+i%128*n],base[i]);
            exit(1);
        }
    }
    printf("V9 N=%u 32 textured + 32 Gouraud reduction within one step\n",n);
}

static void filtering(void) {
    u16 tex[2] = {31,992}, pair[2];
    u32 draw[] = {0x25000000,0,0,8,0x01080001,XY(0,8),0};
    start();
    CHECK(gpu_vk_write_vram(512,0,2,1,tex));
    for (int i = 0; i < 2; i++) {
        gpu_vk_filter_3d(i);
        SEND(draw);
        /* At u=1/2 both channels land on a rounding tie. Use u=3/4
         * so a sub-ulp change in interpolation cannot change the result. */
        CHECK(gpu_vk_read_display(6*n,0,1,1,pair+i));
    }
    gpu_vk_filter_3d(0);
    if (n > 1) CHECK(pair[0] == 992 && pair[1] == (8+23*32));
    else CHECK(pair[0] == 992 && pair[1] == 992);
    CHECK(gpu_vk_read_vram(6,0,1,1,native) && native[0] == 992);
}

static void streams(void) {
    u32 reads = 0;
    start();
    gpu_soft_reset();
    gpu_soft_gp0(&area,1);
    for (u32 i = 0; i < 48; i++) {
        u32 x = random_word()%9, y = random_word()%9;
        u32 stream[] = {0xe6000000 | (random_word()&3), 0xe1000000 | ((i%4)<<5),
                        0xa0000000, XY(x,y), XY(3,1), random_word(), random_word(),
                        0x22000000 | (random_word()&0xffffff), XY(x,y), XY(x+7,y+2), XY(x+2,y+7),
                        0x62000000 | (random_word()&0xffffff), XY(y,x), XY(4,3),
                        0x80000000, XY(x,y), XY(x+1,y), XY(7,4),
                        0xc0000000, 0, XY(17,15)};
        gpu_soft_gp0(stream,sizeof(stream)/sizeof(*stream));
        gpu_vk_gp0(stream,6);
        gpu_vk_gp0(stream+6,sizeof(stream)/sizeof(*stream)-6);
        for (u32 k = 0; k < 129; k++) {
            CHECK(gpu_vk_gpuread() == gpu_soft_gpuread());
            reads++;
        }
        CHECK(gpu_vk_read_vram(0,0,17,15,native));
        for (u32 k = 0; k < 255; k++) CHECK(native[k] == gpu_soft_vram()[k/17*1024+k%17]);
    }
    printf("V9 N=%u seams, sprites, filter, 48 mixed transfers, %u port words PASS\n",n,reads);
}

/* Ties (docs/design-2.0/renderer-plan.md, "Ties"). The expected value is worked out here from the corners in 64-bit
 * integers: no code of either renderer, no float. The texture's word at (u, v) is u + 256 v, so a pixel says which texel it took. */
enum { TIE_W = 320, TIE_H = 240, TIE_SHAPES = 24 };
/* TIE_CUT: triangles that reach past the picture on every side. TIE_FILTER: the four-tap filter, whose corner is floor(value). */
enum { TIE_TEXTURE, TIE_COLOUR, TIE_PAIRS, TIE_CUT, TIE_FILTER, TIE_WHOLE, TIE_OFF_GRID, TIE_KINDS };
static u16 tie_got[TIE_W * 8 * TIE_H * 8];

/* floor(value + half/2) at (x, y) of the scaled grid; `how`: 1 on a tie, else 0 */
static int tie_value(Point *v, const int *a, int half, int x, int y, int *how) {
    int64_t w0 = edge(v[1], v[2], x, y), w1 = edge(v[2], v[0], x, y), w2 = edge(v[0], v[1], x, y);
    int64_t den = w0 + w1 + w2, num = w0 * a[0] + w1 * a[1] + w2 * a[2];
    if (den < 0) den = -den, num = -num;
    int64_t top = 2 * num + half * den, q = top / (2 * den);
    if (q * 2 * den > top) q--;
    *how = q * 2 * den == top;
    return (int)q;
}

/* Every other shape has a right angle on the grid and steps of 1/2 and 1/4 texel a pixel, up or down: ties by the row. The rest are
 * any triangle with corners inside w x h, up to its whole size; from 16 on slivers, two corners one or two pixels apart. */
static void tie_shape(u32 i, int right, int bottom, Point *v, int *us, int *vs, int *bs) {
    int w = 16 << (i / 2 % 4), k, down = i / 8 & 1;
    if ((i & 1) || i >= 16) {
        for (k = 0; k < 3; k++) {
            v[k] = (Point){(int)(random_word() % (u32)right), (int)(random_word() % (u32)bottom)};
            if (k == 2 && i >= 16)
                v[2] = (Point){v[1].x + (v[1].x > right / 2 ? -1 : 1) * (int)(i & 1), v[1].y + (v[1].y > bottom / 2 ? -1 : 1) * (int)(1 + (i >> 1 & 1))};
            us[k] = (int)(random_word() & 255);
            vs[k] = (int)(random_word() & 255);
            bs[k] = (int)(random_word() & 255);
        }
        return;
    }
    v[0] = (Point){5, 3};
    v[1] = (Point){5 + w, 3};
    v[2] = (Point){5, 3 + w};
    us[0] = us[2] = down ? 201 : 40;
    us[1] = us[0] + (down ? -w / 2 : w / 2);
    vs[0] = vs[1] = down ? 40 : 201;
    vs[2] = vs[0] + (down ? w / 4 : -w / 4);
    bs[0] = bs[1] = bs[2] = 128;
}

static void ties(void) {
    static u16 page[256 * 256], holes[256 * 256];
    u16 flat = 0x4210;      /* 16 in each channel: times a colour c, over 128, is c */
    u32 before = seed, up = 0, down = 0, drawn[TIE_KINDS] = {0}, near_edge = 0;
    /* every other texel of `holes` is transparent, the rest one colour: a pixel says which corner the filter took */
    for (u32 i = 0; i < 256 * 256; i++) page[i] = (u16)i, holes[i] = ((i ^ i >> 8) & 1) ? 0 : 0x7fff;
    for (u32 kind = 0; kind < TIE_KINDS; kind++) {
        if (kind >= TIE_FILTER && n == 1) continue;     /* the filter and exact corners act above scale 1 only */
        for (u32 i = 0; i < TIE_SHAPES; i++) {
            Point v[3], big[3];
            int us[3], vs[3], bs[3];
            double px[3], py[3];
            GpuVkCorner at[3];
            int cut = kind == TIE_CUT, left = cut ? TIE_W / 2 : 0, top = cut ? TIE_H / 2 : 0;
            tie_shape(i, TIE_W << cut, TIE_H << cut, v, us, vs, bs);
            if (cut && !(i & 1) && i < 16) for (u32 k = 0; k < 3; k++) v[k].x += left - 12, v[k].y += top - 12;
            if (!edge(v[0], v[1], v[2].x, v[2].y)) continue;
            start();
            CHECK(gpu_vk_write_vram(512, 0, 256, 256, kind == TIE_FILTER ? holes : page));
            CHECK(gpu_vk_write_vram(800, 0, 1, 1, &flat));
            for (u32 k = 0; k < 3; k++) {
                int off = kind == TIE_OFF_GRID;
                big[k] = (Point){(v[k].x - left) * (int)n, (v[k].y - top) * (int)n};
                px[k] = v[k].x + (off ? (int)(random_word() % 15 - 7) / 16.0 : 0);
                py[k] = v[k].y + (off ? (int)(random_word() % 15 - 7) / 16.0 : 0);
                at[k] = (GpuVkCorner){(float)px[k], (float)py[k], 0, 0};
            }
            if (kind == TIE_COLOUR || kind == TIE_PAIRS) {
                u32 c[3];
                for (u32 k = 0; k < 3; k++) c[k] = (u32)us[k] | (u32)vs[k] << 8 | (u32)bs[k] << 16;
                u32 plain[] = {0x30000000 | c[0], XY(v[0].x, v[0].y), c[1], XY(v[1].x, v[1].y), c[2], XY(v[2].x, v[2].y)};
                /* page x 768, 15-bit: texel (32, 0) is VRAM (800, 0) */
                u32 pairs[] = {0x34000000 | c[0], XY(v[0].x, v[0].y), 32, c[1], XY(v[1].x, v[1].y), 0x010c0020, c[2], XY(v[2].x, v[2].y), 32};
                if (kind == TIE_COLOUR) SEND(plain); else SEND(pairs);
            } else {
                u32 draw[] = {0x25000000, XY(v[0].x, v[0].y), (u32)(us[0] | vs[0] << 8), XY(v[1].x, v[1].y),
                              0x01080000u | (u32)(us[1] | vs[1] << 8), XY(v[2].x, v[2].y), (u32)(us[2] | vs[2] << 8)};
                u32 offset = 0xe5000000 | ((u32)-left & 2047) | ((u32)-top & 2047) << 11;
                gpu_vk_gp0(&offset, 1);
                gpu_vk_filter_3d(kind == TIE_FILTER);
                GpuVkStats was, is;
                gpu_vk_stats(&was);
                if (kind >= TIE_WHOLE) gpu_vk_exact(3, at);     /* right before its polygon: any other command drops it */
                SEND(draw);
                gpu_vk_stats(&is);
                CHECK(is.exact - was.exact == (kind >= TIE_WHOLE) && "drawn with exact corners");
                gpu_vk_filter_3d(0);
            }
            CHECK(gpu_vk_read_display(0, 0, TIE_W * n, TIE_H * n, tie_got));
            double a = (px[1]-px[0])*(py[2]-py[0]) - (py[1]-py[0])*(px[2]-px[0]), margin[2];
            for (int k = 0; k < 2; k++) {       /* what 1/256 of a drawn pixel, the card's grid for corners, is in texels */
                const int *t = k ? vs : us;
                double gx = ((t[1]-t[0])*(py[2]-py[0]) - (t[2]-t[0])*(py[1]-py[0])) / a, gy = ((t[2]-t[0])*(px[1]-px[0]) - (t[1]-t[0])*(px[2]-px[0])) / a;
                margin[k] = ((gx < 0 ? -gx : gx) + (gy < 0 ? -gy : gy)) / (256 * n) + 0.0005;
            }
            for (int y = 0; y < (int)(TIE_H * n); y++) {
                int first = -1;
                for (int x = 0; x < (int)(TIE_W * n); x++) {
                    u16 got = tie_got[(u32)y * TIE_W * n + (u32)x];
                    int tu, tv, tb;
                    if (kind == TIE_OFF_GRID) {     /* inside, and further from a texel's edge than the margin */
                        double x1 = (double)x/n, y1 = (double)y/n, w[3], u = 0, t = 0;
                        int k, in = 1;
                        for (k = 0; k < 3; k++) {
                            int p = (k+1)%3, q = (k+2)%3;
                            w[k] = ((px[q]-px[p])*(y1-py[p]) - (py[q]-py[p])*(x1-px[p])) / a;
                            in &= w[k] > 0.02;
                            u += w[k]*us[k];
                            t += w[k]*vs[k];
                        }
                        u += .5, t += .5;
                        double fu = u - (int)u, ft = t - (int)t;
                        if (!in || a*a < 1e8 || fu < margin[0] || fu > 1-margin[0] || ft < margin[1] || ft > 1-margin[1]) continue;
                        u16 want = (u16)((int)u | (int)t << 8);
                        drawn[kind]++;
                        if (got != want)
                            fprintf(stderr, "V9 off the grid N=%u shape=%u x=%d y=%d got=%04x u=%f v=%f\n", n, i, x, y, got, u, t);
                        CHECK(got == want && "off the grid");
                        continue;
                    }
                    if (!inside(big, x, y)) {
                        CHECK(got == 0);
                        continue;
                    }
                    if (first < 0) first = x;
                    int cx = kind == TIE_PAIRS && n == 1 ? first + ((x - first) & ~1) : x;      /* R10 */
                    int half = kind != TIE_FILTER;
                    int u = tie_value(big, us, half, cx, y, &tu), t = tie_value(big, vs, half, cx, y, &tv), b = tie_value(big, bs, half, cx, y, &tb);
                    u16 want = kind == TIE_COLOUR || kind == TIE_PAIRS ? (u16)(u >> 3 | t >> 3 << 5 | b >> 3 << 10) : (u16)(u | t << 8);
                    if (kind == TIE_FILTER) want = holes[(u & 255) | (t & 255) << 8];
                    if (got != want) {
                        fprintf(stderr, "V9 tie N=%u kind=%u shape=%u x=%d y=%d got=%04x expected=%04x tie=%d%d%d\n",
                                n, kind, i, x, y, got, want, tu, tv, tb);
                        CHECK(got == want && "a tie goes up");
                    }
                    drawn[kind]++;
                    if (!(i & 1) && i < 16) {
                        if (i / 8 & 1) down += (u32)tu, up += (u32)tv; else up += (u32)tu, down += (u32)tv;
                    } else near_edge += (u32)(tu + tv);
                }
            }
        }
        CHECK(drawn[kind] > 1000);
    }
    seed = before;      /* the tests after this one draw the same shapes at every scale */
    CHECK(up > 100 && down > 100);
    printf("V9 N=%u ties: %u rising, %u falling, %u in any triangle; pixels %u texture, %u colour, %u pairs, %u cut, %u filter, %u whole exact, %u off the grid\n",
           n, up, down, near_edge, drawn[0], drawn[1], drawn[2], drawn[3], drawn[4], drawn[5], drawn[6]);
}

#ifdef TIE_PROBE
/* How far a card's interpolated value is from the true one (tools/pc/vk_scale.sh builds this with a shader that writes the bits of
 * v_uv.x (part 0, 1) and v_col.r (part 2, 3), the part being the command's CLUT column). What prim.frag's round_at needs is that the
 * error times twice the area (its `area`, in scaled pixels) times 2 stays below 2^31. The shapes go up to the largest triangle the GPU draws,
 * 1023 x 511, and down to slivers of the same length whose value runs over its whole range in a pixel or less. */
static void probe(void) {
    enum { BIG_W = 1024, BIG_H = 512 };
    static u16 page[256 * 256];
    size_t bytes = (size_t)BIG_W * n * BIG_H * n * sizeof(u16);
    u16 *half[2] = {malloc(bytes), malloc(bytes)};
    double most[2] = {0}, step_at[2] = {0}, product[2] = {0}, step_most = 0;
    uint64_t seen = 0;
    CHECK(half[0] && half[1]);
    memset(page, 0x55, sizeof(page));
    for (u32 i = 0; i < 2 * TIE_SHAPES + 2; i++) {
        Point v[3], big[3];
        int us[3], vs[3], bs[3], whole = i >= TIE_SHAPES;
        tie_shape(i % TIE_SHAPES, whole ? 1023 : TIE_W, whole ? 511 : TIE_H, v, us, vs, bs);
        if (i >= 2 * TIE_SHAPES) {      /* the largest one, its value from 0 to 255 */
            int m = i & 1;
            v[0] = (Point){0, m ? 511 : 0};
            v[1] = (Point){1023, m ? 0 : 511};
            v[2] = (Point){m ? 1023 : 0, 511};
            us[0] = bs[0] = 0, us[1] = bs[1] = 255, us[2] = bs[2] = m ? 255 : 0;
        }
        if (!edge(v[0], v[1], v[2].x, v[2].y)) continue;
        for (u32 k = 0; k < 3; k++) big[k] = (Point){v[k].x * (int)n, v[k].y * (int)n};
        double area2 = edge(v[0], v[1], v[2].x, v[2].y), scaled = (area2 < 0 ? -area2 : area2) * n * n;
        int x0 = BIG_W, y0 = BIG_H, x1 = 0, y1 = 0;
        for (u32 k = 0; k < 3; k++) {
            if (v[k].x < x0) x0 = v[k].x;
            if (v[k].x > x1) x1 = v[k].x;
            if (v[k].y < y0) y0 = v[k].y;
            if (v[k].y > y1) y1 = v[k].y;
        }
        u32 wide = (u32)(x1 - x0 + 1) * n, high = (u32)(y1 - y0 + 1) * n;
        for (u32 what = 0; what < 2; what++) {
            const int *a = what ? bs : us;
            double gx = ((a[1]-a[0])*(double)(v[2].y-v[0].y) - (a[2]-a[0])*(double)(v[1].y-v[0].y)) / area2;
            double gy = ((a[2]-a[0])*(double)(v[1].x-v[0].x) - (a[1]-a[0])*(double)(v[2].x-v[0].x)) / area2;
            double step = (gx < 0 ? -gx : gx) + (gy < 0 ? -gy : gy);
            for (u32 part = 0; part < 2; part++) {
                u32 clut = (2 * what + part) << 16;
                u32 draw[] = {0x34000000 | (u32)bs[0], XY(v[0].x, v[0].y), clut | (u32)us[0], (u32)bs[1], XY(v[1].x, v[1].y),
                              0x01080000u | (u32)us[1], (u32)bs[2], XY(v[2].x, v[2].y), (u32)us[2]};
                start();
                CHECK(gpu_vk_write_vram(512, 0, 256, 256, page));
                SEND(draw);
                CHECK(gpu_vk_read_display((u32)x0 * n, (u32)y0 * n, wide, high, half[part]));
            }
            for (u32 y = 0; y < high; y++) for (u32 x = 0; x < wide; x++) {
                int px = x0 * (int)n + (int)x, py = y0 * (int)n + (int)y;
                if (!inside(big, px, py)) continue;
                size_t at = (size_t)y * wide + x;
                u32 bits = half[0][at] | (u32)half[1][at] << 16;
                double w0 = edge(big[1], big[2], px, py), w1 = edge(big[2], big[0], px, py), w2 = edge(big[0], big[1], px, py);
                double truth = (w0*a[0] + w1*a[1] + w2*a[2]) / (w0 + w1 + w2);
                float f;
                memcpy(&f, &bits, 4);
                CHECK(f == f);
                double off = f > truth ? f - truth : truth - f;
                seen++;
                if (step > step_most) step_most = step;
                if (off > most[what]) most[what] = off, step_at[what] = step;
                if (2 * off * scaled > product[what]) product[what] = 2 * off * scaled;
            }
        }
    }
    free(half[0]);
    free(half[1]);
    printf("V9 probe N=%u %llu values, steepest %.0f a pixel: largest error %.9f texel (at %.2f texels a pixel), %.9f colour step (at %.2f a pixel); "
           "times 2 area at most %.0f and %.0f of 2147483648\n",
           n, (unsigned long long)seen, step_most, most[0], step_at[0], most[1], step_at[1], product[0], product[1]);
    CHECK(seen > 100000 && step_most > 255);
    CHECK(product[0] > 0 && product[1] > 0);        /* a probe that measures nothing proves nothing */
    CHECK(product[0] < 536870912.0 && product[1] < 536870912.0 && "a card's error stays far below what round_at can take");
}
#endif

static double now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return 1e3*t.tv_sec + 1e-6*t.tv_nsec;
}

static int compare_display(int index, const u16 *ref, const u16 *samples, const char *fault) {
    const u32 w = 320, h = 240;
    u32 exact = 0;
    int items = !strcmp(names[index],"items");
    int menu = items || !strcmp(names[index],"parts") || !strcmp(names[index],"options");
    u32 far = 0, missing = 0, changed = 0;
    int street = !strcmp(names[index],"street");
    for (u32 r = 0; r < h; r++) {
        for (u32 c = 0; c < w; c++) {
            u16 got = samples[r*w*n*n+c*n];
            const u16 *p = ref+r*1024+c;
            /* Special Items heading and the opaque life gauge body. */
            if ((items && r >= 30 && r < 48 && c >= 108 && c < 208) ||
                (street && c >= 12 && c <= 27 && r >= 150 && r <= 179))
                for (u32 j = 0; j < n; j++)
                    for (u32 i = 0; i < n; i++)
                        if (samples[(r*n+j)*w*n+c*n+i] != *p) exact++;
            if (got == *p) continue;
            changed++;
            int near = 0, found = 0;
            for (int j = -1; j <= 1; j++)
                for (int i = -1; i <= 1; i++)
                    if (r+j < h && c+i < w) {
                        if (near_px(got,p[j*1024+i],1)) near = 1;
                        if (near_px(*p,samples[(r+j)*w*n*n+(c+i)*n],1)) found = 1;
                    }
            if (!near) far++;
            if (!found) missing++;
        }
    }
    int ok = !exact && (n == 1 || menu ? changed == 0 : far <= 64 && missing <= 9);
    printf("V9 N=%u %s %s changed=%u far=%u missing=%u exact=%u %s\n",
           n,names[index],fault ? fault : "display",changed,far,missing,exact,ok ? "PASS" : "FAIL");
    return ok;
}

/* Review probe rectangles, half-open. Select ink and replacement ground
 * from native VRAM only. Damage one fresh copy per test. */
/* Ink minima from the independent 4x sheet probe 261222-153258-e81304.
 * Require the full bar area and at least 1800 contrasting gauge pixels. */
enum Removal { LETTERS, BAR, GAUGE, SUBPIXEL };
static void remove_part(int index, const u16 *ref, const u16 *samples, const char *name,
                        enum Removal kind, u32 minimum, int left, int top, int right, int bottom) {
    size_t bytes = 320*240*n*n*sizeof(u16);
    u16 *copy = malloc(bytes);
    CHECK(copy);
    memcpy(copy,samples,bytes);
    u32 affected = 0;
    for (int y = top; y < bottom; y++) {
        const u16 *row = ref+y*1024;
        for (int x = left; x < right; x++) {
            u16 *block = copy+y*320*n*n+x*n;
            u16 fill = 2 | (2<<5) | (2<<10);
            u16 bg = ref[(y < 190 ? 130 : 200)*1024+60];
            if (kind == SUBPIXEL) {
                block[1] ^= 1;
                affected++;
                continue;
            }
            if (kind == LETTERS) {
                if ((row[x]&31) <= 5) continue;
                int ground = -1;
                for (int d = 1; d < right-left; d++) {
                    if (x-d >= left && (row[x-d]&31) <= 5) { ground = x-d; break; }
                    if (x+d < right && (row[x+d]&31) <= 5) { ground = x+d; break; }
                }
                CHECK(ground >= 0);
                fill = row[ground];
            } else if (kind == GAUGE) {
                fill = bg;
            }
            /* Count visible native pixels, ignoring the mask bit. */
            if (!near_px(row[x]&32767,fill&32767,kind == GAUGE ? 2 : 0) &&
                (kind != BAR || !near_px(row[x]&32767,bg&32767,2))) affected++;
            for (u32 j = 0; j < n; j++)
                for (u32 i = 0; i < n; i++) block[j*320*n+i] = fill;
        }
    }
    printf("V9 removal %s native=%u box=%d\n",name,affected,(right-left)*(bottom-top));
    CHECK(affected >= minimum);
    CHECK(!compare_display(index,ref,copy,name));
    free(copy);
}

static void picture(int index, u32 origin, u32 mode) {
    const u32 widths[] = {256,320,512,640};
    u32 x = origin&1023, y = (origin>>10)&511;
    u32 w = (mode&64) ? 368 : widths[mode&3], h = (mode&36)==36 ? 480 : 240;
    u16 *samples = malloc(w*h*n*n*sizeof(u16));
    char path[80];
    CHECK(samples && !(mode&16));
    CHECK(w == 320 && h == 240);
    CHECK(gpu_vk_read_display(x*n,y*n,w*n,h*n,samples));
    const u16 *ref = reference[index]+y*1024+x;
    CHECK(x+w <= 1024 && y+h <= 512);
    CHECK(compare_display(index,ref,samples,NULL));
    if (n != 4) {
        free(samples);
        return;
    }
    if (!strcmp(names[index],"talk")) {
        remove_part(index,ref,samples,"Buy",LETTERS,117,35,52,60,66);
        remove_part(index,ref,samples,"Cancel",LETTERS,133,35,77,84,90);
        remove_part(index,ref,samples,"choices",LETTERS,388,22,52,96,90);
        remove_part(index,ref,samples,"money",LETTERS,130,94,27,120,42);
    }
    if (!strcmp(names[index],"street")) {
        remove_part(index,ref,samples,"segment",BAR,30,17,155,23,160);
        remove_part(index,ref,samples,"bar",BAR,192,17,149,23,181);
        remove_part(index,ref,samples,"gauge",GAUGE,1800,2,134,38,228);
        remove_part(index,ref,samples,"probe-gauge",GAUGE,1800,0,132,40,230);
        remove_part(index,ref,samples,"off-grid",SUBPIXEL,1,17,155,18,156);
    }
    snprintf(path,sizeof(path),"build/%s.ppm",names[index]);
    FILE *out = fopen(path,"wb");
    CHECK(out);
    fprintf(out,"P6\n%u %u\n255\n",8*w,4*h);
    for (u32 row = 0; row < h*4; row++) {
        for (u32 col = 0; col < w*8; col++) {
            u16 word = col < w*4 ? reference[index][(y+row/4)*1024+x+col/4] : samples[row*w*4+col-w*4];
            for (int c = 0; c < 3; c++) fputc(((word>>(5*c))&31)*255/31,out);
        }
    }
    CHECK(!ferror(out) && fclose(out)==0);
    free(samples);
    printf("V9 sheet %d display %ux%u at %u,%u\n",index,w,h,x,y);
}

/* The synthetic file has many scenes. The captures have one each,
 * four passes including the three-pass lead. Time through the read fence. */
static void replay(const char *path, int index) {
    size_t size = 0, pos = 12;
    u8 *data = read_file(path,&size);
    u32 rect = 0, line = 0, sprite = 0, poly = 0;
    CHECK(data && size>=12 && !memcmp(data,"GPUSCN02",8));
    u32 scenes = le32(data+8), tagged[256] = {0}, other[256] = {0};
    CHECK(scenes && (index < 0 || scenes == 1));
    for (u32 s = 0; s < scenes; s++) {
        u32 origin = 0, mode = 0, off = 1;
        GpuVkStats stats;
        CHECK(pos+2 <= size);
        pos += 2 + data[pos] + 256*data[pos+1];
        CHECK(pos+8 <= size);
        u32 count = le32(data+pos+4);
        pos += 8;
        CHECK(count <= (size-pos)/4);
        u32 *words = malloc((count+1)*sizeof(u32));
        CHECK(words);
        for (u32 i = 0; i < count; i++, pos+=4) words[i] = le32(data+pos);
        gpu_vk_reset();
        CHECK(gpu_vk_read_vram(0,0,1,1,native));
        double begin = now_ms();
        for (u32 at = 0; at < count;) {
            u32 header = words[at++], len = header&0xffffff, kind = header>>24;
            CHECK(len <= count-at && kind <= KIND_META);
            if (kind == KIND_GP0_CMD && len) {
                u32 op = words[at]>>24;
                GpuVkStats before;
                gpu_vk_stats(&before);
                gpu_vk_gp0(words+at,len);
                gpu_vk_stats(&stats);
                tagged[op] += stats.sprites - before.sprites;
                other[op] += stats.polygons - before.polygons;
            }
            if (kind == KIND_GP0_DATA) gpu_vk_gp0(words+at,len);
            if (kind == KIND_READ) for (u32 j = 0; j < len; j++) gpu_vk_gpuread();
            if (kind == KIND_GP1) {
                for (u32 j = 0; j < len; j++) {
                    u32 v = words[at+j];
                    gpu_vk_gp1(v);
                    switch ((v>>24)&63) {
                    case 0: origin = mode = 0; off = 1; break;
                    case 3: off = v&1; break;
                    case 5: origin = v; break;
                    case 8: mode = v&127; break;
                    }
                }
            }
            at += len;
        }
        CHECK(gpu_vk_read_vram(0,0,1024,512,native));
        double ms = now_ms()-begin;
        gpu_vk_stats(&stats);
        rect += stats.rectangles;
        line += stats.lines;
        sprite += stats.sprites;
        poly += stats.polygons;
        if (index >= 0) {
            CHECK(!off);
            if (n == 1) memcpy(reference[index],native,sizeof(native));
            CHECK(!memcmp(reference[index],native,sizeof(native)));
            printf("V9 N=%u %s %.3f ms/pass native exact\n",n,path,ms/4);
            picture(index,origin,mode);
        }
        free(words);
    }
    CHECK(pos == size);
    printf("V9 N=%u %s scenes=%u rect=%u line=%u sprite=%u 3D=%u\n",n,path,scenes,rect,line,sprite,poly);
    for (u32 op = 32; n == 1 && op < 64; op++) {
        if (tagged[op] || other[op])
            printf("V9 %s %02x quad sprites=%u other polygons=%u\n",path,op,tagged[op],other[op]);
    }
    free(data);
}

int main(int argc, char **argv) {
    char error[512];
    GpuVkStats stats;
    CHECK(argc == 2+CAPTURES || argc == 1);
    CHECK(gpu_vk_init(9,NULL,error,sizeof(error)) != 0);
    for (n = 1; n <= 8; n++) {
#ifndef TIE_PROBE
        if (argc == 1 && n != 1 && n != 3) continue;
#endif
        seed = 0x784bc235;
        if (gpu_vk_init(n,NULL,error,sizeof(error))) {
            fprintf(stderr,"%s\n",error);
            return 2;
        }
        gpu_vk_stats(&stats);
        if (getenv("MML_CARD")) {
            CHECK(!gpu_vk_device_is_cpu());
            CHECK(strcmp(getenv("MML_CARD"), gpu_vk_device_name()) == 0);
        }
        printf("V9 N=%u %s limit=%u allocated=%zu\n",n,gpu_vk_device_name(),stats.dimension_limit,stats.allocation_bytes);
        CHECK(n <= stats.dimension_limit);
#ifdef TIE_PROBE
        probe();
        gpu_vk_shutdown();
        continue;
#endif
        triangles();
        ties();
        shaded();
        seams();
        sprites();
        panels();
        indexed();
        filtering();
        streams();
        if (argc > 1) {
            if (n == 1) replay(argv[1],-1);
            for (int i = 0; i < CAPTURES; i++) {
                char path[80];
                snprintf(path,sizeof(path),"build/%s.scn",names[i]);
                CHECK(!strcmp(path,argv[i+2]));
                for (int trial = 0; trial < (i < 2 ? 3 : 1); trial++)
                    replay(path,i);
            }
        }
        gpu_vk_shutdown();
    }
    return 0;
}
