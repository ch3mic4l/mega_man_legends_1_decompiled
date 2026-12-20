/* DATA-OK: synthetic queue words and layout offsets, not game data.
 * Independent model of Shadow_draw_queue.s: a signed, cached count controls a
 * 12-byte address walk. Before each call, +6 becomes lhu(+8) >> 14. The call
 * receives (record, +8 & 0x3FFF, (lhu(+6) & 0xF000) >> 6,
 * lhu(+6) & 0xFFF, signed lh(+0xA)), using the old +6. Finally count = 0.
 * Check every argument and the complete guarded queue image at call entry.
 * The fixture changes count on the first call to distinguish a cached bound.
 * The double forwards to the real renderer whenever this fixture is inactive.
 */
#include "functest.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <limits.h>
#include <string.h>

/* Same compatible record type and prototype as game_8002C794.c. */
typedef struct {
    u16 x;
    s16 ground_y;
    u16 z;
    s16 angle_spread;
    u16 radius_bits;
    s16 drop_height;
} QueueRec;
PS1_LAYOUT(QueueRec, 12);
void Shadow_draw_queue(void);
void __real_Shadow_draw_queued_quad(QueueRec *rec, s32 a, s32 b, s32 c, s32 d);

#define QUEUE 0xACE00u
#define COUNT 0x987D8u
#define GUARD 16u
#define RECORDS 64u
#define IMAGE (GUARD + 12u * RECORDS + GUARD)

typedef struct {
    u32 address;
    s32 a, b, c, d;
} ExpectedCall;
static ExpectedCall calls[RECORDS];
static u8 expected[IMAGE];
static u32 next_call, call_count;
static int active;

static u16 read16(const u8 *p) {
    return (u16)((u32)p[0] | (u32)p[1] << 8); /* PS1-layout */
}

static void write16(u8 *p, u16 v) {
    p[0] = (u8)v; /* PS1-layout */
    p[1] = (u8)(v >> 8); /* PS1-layout */
}

static s32 signed16(u16 v) {
    return v < 0x8000u ? (s32)v : (s32)v - 0x10000;
}

static void count_set(s32 n) {
    memcpy(ps1ram + COUNT, &n, sizeof(n));
}

static s32 count_get(void) {
    s32 n;
    memcpy(&n, ps1ram + COUNT, sizeof(n));
    return n;
}

void Shadow_draw_queued_quad(QueueRec *rec, s32 a, s32 b, s32 c, s32 d) {
    ExpectedCall *want;
    u8 *p;

    if (!active) {
        __real_Shadow_draw_queued_quad(rec, a, b, c, d);
        return;
    }
    FT_CHECK(next_call < call_count);
    if (next_call >= call_count) return;
    want = &calls[next_call];
    FT_CHECK((u8 *)rec == ps1ram + want->address);
    FT_CHECK(a == want->a);
    FT_CHECK(b == want->b);
    FT_CHECK(c == want->c);
    FT_CHECK(d == want->d);
    p = expected + GUARD + 12u * next_call;
    write16(p + 6 /* PS1-layout */, (u16)(read16(p + 8) >> 14)); /* PS1-layout */
    FT_CHECK(memcmp(ps1ram + QUEUE - GUARD, expected, IMAGE) == 0);
    next_call++;
    /* An ordinary callee may write this global; the asm has already saved n. */
    count_set(-17);
}

static u32 rng = 0xCB180001u;
static u32 draw(void) {
    rng = rng * 1664525u + 1013904223u;
    return rng;
}

static void scene(s32 n, u32 packed, u32 width, u32 height, int randomize) {
    u32 k, address;

    for (k = 0; k < IMAGE; k++) expected[k] = (u8)(k * 37u + 91u);
    for (k = 0; k < RECORDS; k++) {
        u8 *p = expected + GUARD + 12u * k;
        u32 v = packed, w = width, h = height;
        if (randomize) {
            v = draw();
            w = draw();
            h = draw();
        }
        write16(p + 6, (u16)v); /* PS1-layout */
        write16(p + 8, (u16)w); /* PS1-layout */
        write16(p + 10, (u16)h); /* PS1-layout */
    }
    memcpy(ps1ram + QUEUE - GUARD, expected, IMAGE);
    count_set(n);
    /* Instruction model walks addresses, without the production record view. */
    call_count = n > 0 ? (u32)n : 0;
    address = QUEUE;
    for (k = 0; k < call_count; k++, address += 12) {
        const u8 *p = ps1ram + address;
        u32 v = read16(p + 6 /* PS1-layout */), w = read16(p + 8); /* PS1-layout */
        calls[k].address = address;
        calls[k].a = w % 16384u;
        calls[k].b = (v / 4096u) * 64u;
        calls[k].c = v % 4096u;
        calls[k].d = signed16(read16(p + 10)); /* PS1-layout */
    }
    next_call = 0;
    active = 1;
    Shadow_draw_queue();
    active = 0;
    FT_CHECK(next_call == call_count);
    FT_CHECK(count_get() == 0);
    FT_CHECK(memcmp(ps1ram + QUEUE - GUARD, expected, IMAGE) == 0);
}

void functest_Shadow_draw_queue(void) {
    static const s32 lengths[] = {INT_MIN, -1, 0, 1, 2, 3, 63, 64};
    static const u32 lows[] = {0, 1, 0x7FF, 0x800, 0xFFE, 0xFFF};
    static const u32 heights[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF};
    u32 i, hi, wi, lo, h;

    for (i = 0; i < sizeof(lengths) / sizeof(lengths[0]); i++) {
        for (hi = 0; hi < 16; hi++) {
            for (wi = 0; wi < 4; wi++) {
                for (lo = 0; lo < sizeof(lows) / sizeof(lows[0]); lo++) {
                    for (h = 0; h < sizeof(heights) / sizeof(heights[0]); h++) {
                        scene(lengths[i], hi * 4096u + lows[lo], wi * 16384u + lows[lo], heights[h], 0);
                    }
                }
            }
        }
    }
    for (i = 0; i < 1000; i++) {
        u32 n = draw() % 65u;
        scene((s32)n, 0, 0, 0, 1);
    }
}
