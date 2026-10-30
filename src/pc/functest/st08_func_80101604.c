/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, record offsets and masks derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `st08:func_80101604` (src/ovl/st08/text.c; the C symbol of the PC build is st08__func_80101604): one step of a timed stage state, with the
 * stage record arg0, the player record P = D_800B51B0 and the pool allocator func_80031418 (REAL, no double). The asm (404 bytes), in order:
 *   - the word C = D_800C4C54 is incremented and stored; C >= 900 (signed): byte +4 of the record = 6, return (nothing else is touched);
 *   - C % 300 == 0 (C = 300 or 600): func_80031418(); a non-zero result is a slot: byte +0 = 1, byte +2 = 8, byte +8 = 2 (the allocator's own stores are in its test);
 *   - A = halfword D_800C0C2A &= (P.f12C | P.f12E | P.f13A | P.f13C | 9); B = halfword D_800C0C26 &= (P.f134 | P.f12C | P.f12E | P.f13A | P.f13C | 9);
 *   - stick = signed halfword D_800B51C4 < -200: B &= ~P.f12C, then A &= ~P.f12C;
 *   - stick > 200: B &= ~P.f12E, then A &= ~P.f12E (on the values the first block left).
 * Expectation: `expect()` applies the list above to an image of the touched RAM, by construction (the allocator's result is a free pool: slot 0 at D_8009F108 with the in-use bit
 * 31 set, or a full pool: nothing). The C's whole image afterwards must equal it. Model-only controls (each must differ from the asm model on at least three cases): the count test
 * at 899 or 901, the modulo at 299 or 301, the stick test <= or >= , f12E in place of f12C, the 9 bits dropped, f134 dropped, A and B swapped, the spawn field values. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <string.h>
#include <stdint.h>

void st08__func_80101604(StgRec *arg0);

#define REC 0x001F0000u
#define SZ_R 0x10u
#define PLAYER 0x000B51B0u
#define SZ_P 0x5F4u
#define STICK 0x000B51C4u /* D_800B51C4, inside the player image */
#define CNT 0x000C4C54u
#define PAD2A 0x000C0C2Au
#define PAD26 0x000C0C26u
#define INUSE 0x000987E8u
#define POOL 0x0009F108u
#define SZ_POOL 0x3C0u /* slot 0 */
#define NMUT 9

typedef struct {
    s32 cnt;
    int stick;
    int free_pool;
    u16 f12C, f12E, f134, f13A, f13C, a, b;
} Case;

typedef struct {
    u8 rec[SZ_R];
    u8 pl[SZ_P];
    u8 cnt[4];
    u8 pad[0x10]; /* 0xC0C20.. */
    u8 inuse[4];
    u8 pool[SZ_POOL];
} Img;

static u32 rng_state = 0x10160481u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void get_img(Img *g) {
    memcpy(g->rec, ps1ram + REC, SZ_R);
    memcpy(g->pl, ps1ram + PLAYER, SZ_P);
    memcpy(g->cnt, ps1ram + CNT, 4);
    memcpy(g->pad, ps1ram + 0xC0C20, 0x10);
    memcpy(g->inuse, ps1ram + INUSE, 4);
    memcpy(g->pool, ps1ram + POOL, SZ_POOL);
}

static void put_img(const Img *g) {
    memcpy(ps1ram + REC, g->rec, SZ_R);
    memcpy(ps1ram + PLAYER, g->pl, SZ_P);
    memcpy(ps1ram + CNT, g->cnt, 4);
    memcpy(ps1ram + 0xC0C20, g->pad, 0x10);
    memcpy(ps1ram + INUSE, g->inuse, 4);
    memcpy(ps1ram + POOL, g->pool, SZ_POOL);
}

static u16 h16(const u8 *p) {
    u16 v;

    memcpy(&v, p, 2);
    return v;
}
static void s16_(u8 *p, u16 v) {
    memcpy(p, &v, 2);
}

/* the asm on an image; `mut` != 0 is a hand mutant of it */
static void expect(Img *g, int mut, int free_pool) {
    s32 c;
    u16 f12C = h16(g->pl + 0x12C), f12E = h16(g->pl + 0x12E), f134 = h16(g->pl + 0x134), f13A = h16(g->pl + 0x13A), f13C = h16(g->pl + 0x13C);
    s16 stick = (s16)h16(g->pl + (STICK - PLAYER));
    u16 a = h16(g->pad + 0xA), b = h16(g->pad + 0x6), m;
    u16 nine = mut == 4 ? 0 : 9;
    int lim = mut == 1 ? 899 : mut == 2 ? 901 : 900;
    int mod = mut == 3 ? 299 : 300;

    memcpy(&c, g->cnt, 4);
    c = (s32)((u32)c + 1u);
    memcpy(g->cnt, &c, 4);
    if (c >= lim) {
        g->rec[4] = 6;
        return;
    }
    if (c % mod == 0 && free_pool) {
        /* the allocator: slot 0, in-use bit 31, byte +6 = 3 and zero words; then the stage's three stores */
        u32 w;

        memcpy(&w, g->inuse, 4);
        w |= 1u << 31;
        memcpy(g->inuse, &w, 4);
        {
            static const u8 zw[] = {0x04, 0x08, 0x0C, 0x10, 0x74, 0x78};

            for (w = 0; w < sizeof(zw); w++)
                memset(g->pool + zw[w], 0, 4);
        }
        memset(g->pool + 2, 0, 2);
        g->pool[6] = 3;
        g->pool[0] = 1;
        g->pool[2] = 8;
        g->pool[8] = mut == 8 ? 3 : 2;
    }
    m = f12C | f12E | f13A | f13C | nine;
    a &= m;
    b &= (mut == 5 ? 0 : f134) | m;
    if (mut == 6) {
        u16 t = a;

        a = b;
        b = t;
    }
    if (mut == 7 ? stick <= -200 : stick < -200) {
        b &= (u16)~f12C;
        a &= (u16)~f12C;
    }
    if (mut == 0 ? stick > 200 : stick >= 200) {
        b &= (u16)~f12E;
        a &= (u16)~f12E;
    }
    s16_(g->pad + 0xA, a);
    s16_(g->pad + 0x6, b);
}

void functest_st08_func_80101604(void) {
    static const s32 counts[] = {0, 1, 298, 299, 300, 598, 599, 600, 601, 897, 898, 899, 900, 901, 1000, 12000, INT32_MAX, INT32_MIN};
    static const int sticks[] = {-32768, -300, -201, -200, -199, -1, 0, 1, 199, 200, 201, 300, 32767};
    Img keep, in, want, got, mutimg;
    Case k;
    int killed[NMUT] = {0}, i, j, n = 0, m;

    get_img(&keep);
    for (i = 0; i < (int)(sizeof(counts) / sizeof(counts[0])); i++) {
        for (j = 0; j < (int)(sizeof(sticks) / sizeof(sticks[0])); j++) {
            for (m = 0; m < 3; m++, n++) {
                k.cnt = counts[i];
                k.stick = sticks[j];
                k.free_pool = (n & 1) == 0;
                k.f12C = m == 0 ? 0x0100 : (u16)rng();
                k.f12E = m == 0 ? 0x0200 : (u16)rng();
                k.f134 = m == 0 ? 0x0400 : (u16)rng();
                k.f13A = m == 0 ? 0x0800 : (u16)rng();
                k.f13C = m == 0 ? 0x1000 : (u16)rng();
                k.a = m == 0 ? 0xFFFF : (u16)rng();
                k.b = m == 0 ? 0xFFFF : (u16)rng();
                memset(ps1ram + REC, 0x33, SZ_R);
                memset(ps1ram + PLAYER, 0x5A, SZ_P);
                memcpy(ps1ram + CNT, &k.cnt, 4);
                memset(ps1ram + 0xC0C20, 0xC3, 0x10);
                {
                    s16 sv = (s16)k.stick;
                    u32 iu = k.free_pool ? 0u : 0xFFFFFFFFu;

                    memcpy(ps1ram + PLAYER + 0x12C, &k.f12C, 2);
                    memcpy(ps1ram + PLAYER + 0x12E, &k.f12E, 2);
                    memcpy(ps1ram + PLAYER + 0x134, &k.f134, 2);
                    memcpy(ps1ram + PLAYER + 0x13A, &k.f13A, 2);
                    memcpy(ps1ram + PLAYER + 0x13C, &k.f13C, 2);
                    memcpy(ps1ram + STICK, &sv, 2);
                    memcpy(ps1ram + PAD2A, &k.a, 2);
                    memcpy(ps1ram + PAD26, &k.b, 2);
                    memcpy(ps1ram + INUSE, &iu, 4);
                }
                memset(ps1ram + POOL, 0x77, SZ_POOL);
                get_img(&in);

                want = in;
                expect(&want, 0, k.free_pool);
                st08__func_80101604((StgRec *)(ps1ram + REC));
                get_img(&got);
                FT_CHECK(memcmp(&got, &want, sizeof(Img)) == 0);

                for (int q = 1; q < NMUT; q++) {
                    mutimg = in;
                    expect(&mutimg, q, k.free_pool);
                    if (memcmp(&mutimg, &want, sizeof(Img)) != 0)
                        killed[q]++;
                }
            }
        }
    }
    for (int q = 1; q < NMUT; q++)
        FT_CHECK(killed[q] >= 3);
    put_img(&keep);
}
