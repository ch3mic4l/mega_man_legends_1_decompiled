/* Equivalence test of `Camera_yaw_distance` (src/main/game_80037534.c, MATCHING since m7-swfix17): the shorter angular distance, on a circle of 0x1000, between
 * the yaw `arg0` and the camera's own yaw word D_800A3968.
 * The expectation comes from the original asm, read instruction by instruction (Camera_yaw_distance.s of the matching build's split):
 *
 *   - the camera word is loaded as a whole word; both it and the argument are masked with 0xFFF (a = argument, c = camera), so every bit above
 *     bit 11 of either, the sign bit included, is dropped;
 *   - a signed compare `a < c` picks the branch: if a < c the two arcs are c - a and a - (c - 0x1000); otherwise a - c and c - (a - 0x1000);
 *     the first arc is the plain difference and the second its complement to 0x1000, so near + far is always 0x1000;
 *   - a second signed compare `far < near`: the result is `far` when it is smaller, else `near` (a tie returns near, the same number), so the
 *     result is min(d, 0x1000 - d) with d = |a - c|: 0 when a == c, never above 0x800.
 *
 * Two independent expectations per call: (1) by construction, min(d, 0x1000 - d) from the masked values (a formula, for every one of the 4096 x
 * 4096 masked pairs); (2) `asm_model()`, the asm's two arcs and compares. Each pair is also called with random bits above bit 11 on both inputs.
 * Neither calls the C. Hand-derived pins first. The camera word is synthetic data in `ps1ram` at its symbol's offset. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

s32 Camera_yaw_distance(s32 arg0, s32 cam_yaw); /* cam_yaw: unread (the caller passes the block's yaw word too) */

#define YAW_OFF 0x000A3968u /* D_800A3968: the camera yaw word */

static u32 rng_state = 0x3A218u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void set_yaw(u32 v) {
    memcpy(ps1ram + YAW_OFF, &v, 4);
}

/* the asm on 32-bit registers */
static s32 asm_model(s32 a0, u32 word) {
    s32 a = a0 & 0xFFF;
    s32 c = (s32)(word & 0xFFF);
    s32 near, far;

    if (a < c) {
        near = c - a;
        far = a - (c - 0x1000);
    } else {
        near = a - c;
        far = c - (a - 0x1000);
    }
    return far < near ? far : near;
}

/* by construction: the shorter way round a circle of 0x1000 */
static s32 by_construction(s32 a0, u32 word) {
    s32 a = a0 & 0xFFF;
    s32 c = (s32)(word & 0xFFF);
    s32 d = a > c ? a - c : c - a;

    return d <= 0x1000 - d ? d : 0x1000 - d;
}

static void pin(s32 arg, u32 word, s32 want) {
    set_yaw(word);
    FT_CHECK(Camera_yaw_distance(arg, (s32)word) == want);
    FT_CHECK(asm_model(arg, word) == want);
    FT_CHECK(by_construction(arg, word) == want);
}

/* the second argument differs from the global yaw word: the asm reads only the global, so a body that read `cam_yaw` fails here */
static void pin_arg(s32 arg, u32 word, s32 cam_yaw, s32 want) {
    set_yaw(word);
    FT_CHECK(Camera_yaw_distance(arg, cam_yaw) == want);
    FT_CHECK(asm_model(arg, word) == want);
}

void functest_Camera_yaw_distance(void) {
    u32 c, a, k;

    /* hand-derived pins: equal, the half circle both ways, one step either side of 0 across the wrap, high bits dropped */
    pin(0, 0, 0);
    pin(0x800, 0, 0x800);
    pin(0, 0x800, 0x800);
    pin(0x801, 0, 0x7FF);   /* the long way round is shorter */
    pin(0x7FF, 0, 0x7FF);
    pin(0xFFF, 0, 1);       /* one step below 0 across the wrap */
    pin(0, 0xFFF, 1);
    pin(0x1234, 0x1234, 0); /* equal */
    pin(0x400, 0xC00, 0x800);
    pin(0x100, 0xF00, 0x200); /* across the wrap: 0x100 + 0x1000 - 0xF00 */
    pin(0xF00, 0x100, 0x200);
    pin(0x1000, 0, 0);        /* the argument's bit 12 is dropped */
    pin(-1, 0, 1);            /* all bits set: 0xFFF */
    pin(0x7FFFFFFF, (u32)1 << 31, 1);   /* 0xFFF against 0 */
    pin((s32)((u32)1 << 31), 0x12345678u, 0x678);
    pin(0x12345678, 0x00000678u, 0);
    pin_arg(0, 0x100, 0x300, 0x100);     /* the argument 0x300 would give 0x300 */
    pin_arg(0x800, 0x800, 0x000, 0);     /* the argument 0 would give 0x800 */

    /* every masked pair, the unmasked bits random; one FT_CHECK per camera value */
    for (c = 0; c < 0x1000; c++) {
        int ok = 1;
        u32 first_bad = 0;

        for (a = 0; a < 0x1000; a++) {
            u32 word = c | (rng() << 12);
            s32 arg = (s32)(a | (rng() << 12));
            s32 want = by_construction(arg, word);

            set_yaw(word);
            if (Camera_yaw_distance(arg, (s32)word) != want || asm_model(arg, word) != want) {
                if (ok)
                    first_bad = a;
                ok = 0;
            }
        }
        if (!ok)
            fprintf(stderr, "Camera_yaw_distance: camera 0x%03X: first wrong argument 0x%03X\n", c, first_bad);
        FT_CHECK(ok);
    }

    /* the unmasked arguments are random too, with the plain camera word (no high bits) */
    for (k = 0; k < 4000; k++) {
        u32 word = rng() & 0xFFFu;
        s32 arg = (s32)rng();

        set_yaw(word);
        FT_CHECK(Camera_yaw_distance(arg, (s32)word) == by_construction(arg, word));
    }
}
