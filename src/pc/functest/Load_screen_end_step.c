/* Equivalence test of `Load_screen_end_step` (MATCHING since m7-swfix21; src/main/game_80017618.c): stage-load step 8, the last, which waits for the frame's buffer byte and then resets the two
 * display buffers' offsets and clip flags. The expectation comes from the original asm, read instruction by instruction (Load_screen_end_step.s of the matching build's split):
 *
 *   - the sub-state is the signed byte at Fade_ctl_substep: 0 and 1 are handled, anything else returns with nothing written (the frame is 0x20 bytes);
 *   - sub-state 0: b is the unsigned byte at scratchpad 0. b == 0: when the word Frame_skip_scene_draw is non-zero it is cleared (a word store), then return. b != 0: when Frame_skip_scene_draw is
 *     zero (and only then) the following stores happen, in this order: halfwords D_800C0C66 = 0, D_800C0C5E = 0, D_800C0C4A = 0x100; bytes D_800C0C74 = 1, D_800C0C72 = 0,
 *     D_800C0C73 = 1; halfwords D_800C0CF6 = 0x100, D_800C0CEE = 0x100, D_800C0CDA = 0; bytes D_800C0D04 = 1, D_800C0D02 = 0, D_800C0D03 = 1; words Frame_skip_draw_otag = 0, Frame_skip_scene_draw = 0;
 *     last the byte Fade_ctl_substep = (the sub-state read at the start, 0) + 1 = 1. A non-zero Frame_skip_scene_draw with b != 0 returns with nothing written;
 *   - sub-state 1: the word Frame_skip_draw_otag = 0, the halfword Fade_timer = 0, then a call of Thread_exit (the thread's end; here a recording double of this test: it must be called
 *     exactly once, with the stores before it done: the double copies the memory at the call and the test compares that copy, because the real call ends the thread and
 *     nothing after it runs), then return.
 *
 * Two independent expectations per call: (1) `construct()`, field by field from the description above; (2) `asm_model()`, the asm's loads and stores in order on a shadow image
 * (the same facts, in the asm's order; the byte value stored at Fade_ctl_substep comes from the sub-state loaded at the start). Neither calls the C. Synthetic data in `ps1ram` at the data
 * symbols' offsets; every byte of the windows is a sentinel. */
#include "functest.h"

#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdio.h>
#include <string.h>

_Static_assert(FT_SAME_TYPE(Load_screen_end_step, ModeFn), "Load_screen_end_step is a step of the table Load_screen_step_handlers (ModeFn)");


#define OFF_BUSY 0x00098810u /* Frame_skip_draw_otag: s32 */
#define OFF_FLAG 0x00098824u /* Frame_skip_scene_draw: s32 */
#define OFF_SUB 0x00098A6Bu  /* Fade_ctl_substep: s8 */
#define OFF_FADE 0x00098A72u /* Fade_timer: s16 */
#define W1_LO 0x00098800u    /* window 1: the variables above */
#define W1_LEN 0x300u
#define W2_LO 0x000C0C40u /* window 2: the display records' fields (0xC0C4A ... 0xC0D04) */
#define W2_LEN 0xD0u

static u8 shadow[PS1_RAM_SIZE];
static u8 want[PS1_RAM_SIZE];

static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}
static void wr16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}

/* The thread's end double returns (the production Thread_exit switches away and the code after it never runs on that thread), so what the test can observe is the memory at the
 * moment of the call: the hook copies both windows when it is called and the test compares that copy, not the memory after the function has returned. A store moved after the call
 * is therefore seen. */
static int ends;
static u8 at_end_w1[W1_LEN];
static u8 at_end_w2[W2_LEN];
static long long hook(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    if (kind == FTG_12ECC) {
        if (ends == 0) {
            memcpy(at_end_w1, ps1ram + W1_LO, W1_LEN);
            memcpy(at_end_w2, ps1ram + W2_LO, W2_LEN);
        }
        ends++;
    }
    return 0;
}

/* the asm on a shadow image; returns the number of calls of Thread_exit */
static int asm_model(u8 *img, u8 buf) {
    s32 sub = (s8)img[OFF_SUB];

    if (sub == 0) {
        if (buf == 0) {
            if (rd32(img, OFF_FLAG) != 0)
                wr32(img, OFF_FLAG, 0);
            return 0;
        }
        if (rd32(img, OFF_FLAG) != 0)
            return 0;
        wr16(img, 0xC0C66u, 0);
        wr16(img, 0xC0C5Eu, 0);
        wr16(img, 0xC0C4Au, 0x100);
        img[0xC0C74u] = 1;
        img[0xC0C72u] = 0;
        img[0xC0C73u] = 1;
        wr16(img, 0xC0CF6u, 0x100);
        wr16(img, 0xC0CEEu, 0x100);
        wr16(img, 0xC0CDAu, 0);
        img[0xC0D04u] = 1;
        img[0xC0D02u] = 0;
        img[0xC0D03u] = 1;
        wr32(img, OFF_BUSY, 0);
        wr32(img, OFF_FLAG, 0);
        img[OFF_SUB] = (u8)(sub + 1);
        return 0;
    }
    if (sub == 1) {
        wr32(img, OFF_BUSY, 0);
        wr16(img, OFF_FADE, 0);
        return 1;
    }
    return 0;
}

/* by construction */
static int construct(u8 *img, u8 buf, u8 sub, u32 flag) {
    if (sub == 1) {
        wr32(img, OFF_BUSY, 0);
        wr16(img, OFF_FADE, 0);
        return 1;
    }
    if (sub != 0)
        return 0;
    if (buf == 0) {
        if (flag != 0)
            wr32(img, OFF_FLAG, 0);
        return 0;
    }
    if (flag == 0) {
        static const struct {
            u32 off;
            u8 size;
            u16 val;
        } F[] = {{0xC0C66, 2, 0},     {0xC0C5E, 2, 0}, {0xC0C4A, 2, 0x100}, {0xC0C74, 1, 1}, {0xC0C72, 1, 0}, {0xC0C73, 1, 1}, {0xC0CF6, 2, 0x100},
                 {0xC0CEE, 2, 0x100}, {0xC0CDA, 2, 0}, {0xC0D04, 1, 1},     {0xC0D02, 1, 0}, {0xC0D03, 1, 1}};
        u32 i;

        for (i = 0; i < sizeof(F) / sizeof(F[0]); i++) {
            if (F[i].size == 2)
                wr16(img, F[i].off, F[i].val);
            else
                img[F[i].off] = (u8)F[i].val;
        }
        wr32(img, OFF_BUSY, 0);
        wr32(img, OFF_FLAG, 0);
        img[OFF_SUB] = 1;
    }
    return 0;
}

static void run_case(u8 sub, u8 buf, u32 flag, u32 tag) {
    u32 i, bad = 0;
    int ok, want_ends, c_ends;

    for (i = 0; i < W1_LEN; i++)
        ps1ram[W1_LO + i] = (u8)(((i * 0x2B + tag * 0x1D) & 0x7F) | 0x80);
    for (i = 0; i < W2_LEN; i++)
        ps1ram[W2_LO + i] = (u8)(((i * 0x3 + tag) & 0x7F) | 0x80);
    ps1ram[OFF_SUB] = sub;
    wr32(ps1ram, OFF_FLAG, flag);
    g_scratch[0] = buf;

    memcpy(shadow + W1_LO, ps1ram + W1_LO, W1_LEN);
    memcpy(shadow + W2_LO, ps1ram + W2_LO, W2_LEN);
    memcpy(want + W1_LO, ps1ram + W1_LO, W1_LEN);
    memcpy(want + W2_LO, ps1ram + W2_LO, W2_LEN);
    want_ends = asm_model(shadow, buf);
    c_ends = construct(want, buf, sub, flag);
    FT_CHECK(c_ends == want_ends);
    FT_CHECK(memcmp(shadow + W1_LO, want + W1_LO, W1_LEN) == 0 && memcmp(shadow + W2_LO, want + W2_LO, W2_LEN) == 0);

    ends = 0;
    memset(at_end_w1, 0xEE, sizeof at_end_w1);
    memset(at_end_w2, 0xEE, sizeof at_end_w2);
    ft_gen_hook = hook;
    Load_screen_end_step();
    ft_gen_hook = NULL;

    ok = memcmp(ps1ram + W1_LO, shadow + W1_LO, W1_LEN) == 0 && memcmp(ps1ram + W2_LO, shadow + W2_LO, W2_LEN) == 0 && ends == want_ends;
    /* the memory at the moment of the thread's end: the asm's final image (nothing is written after the call) */
    if (want_ends > 0)
        ok = ok && memcmp(at_end_w1, shadow + W1_LO, W1_LEN) == 0 && memcmp(at_end_w2, shadow + W2_LO, W2_LEN) == 0;
    if (!ok) {
        for (i = 0; i < W1_LEN; i++)
            if (ps1ram[W1_LO + i] != shadow[W1_LO + i]) {
                bad = W1_LO + i;
                break;
            }
        if (!bad)
            for (i = 0; i < W2_LEN; i++)
                if (ps1ram[W2_LO + i] != shadow[W2_LO + i]) {
                    bad = W2_LO + i;
                    break;
                }
        if (!bad && want_ends > 0) {
            for (i = 0; i < W1_LEN; i++)
                if (at_end_w1[i] != shadow[W1_LO + i]) {
                    bad = W1_LO + i;
                    fprintf(stderr, "Load_screen_end_step: at the thread's end 0x%X: got 0x%02X want 0x%02X\n", bad, at_end_w1[i], shadow[bad]);
                    break;
                }
            if (!bad)
                for (i = 0; i < W2_LEN; i++)
                    if (at_end_w2[i] != shadow[W2_LO + i]) {
                        bad = W2_LO + i;
                        fprintf(stderr, "Load_screen_end_step: at the thread's end 0x%X: got 0x%02X want 0x%02X\n", bad, at_end_w2[i], shadow[bad]);
                        break;
                    }
        }
        fprintf(stderr, "Load_screen_end_step: case %u (sub %u buf %u flag 0x%X): 0x%X: got 0x%02X want 0x%02X, thread ends %d want %d\n", tag, sub, buf, flag, bad, ps1ram[bad],
                shadow[bad], ends, want_ends);
    }
    FT_CHECK(ok);
}

void functest_Load_screen_end_step(void) {
    static const u8 SUBS[] = {0, 1, 2, 3, 0x7F, 0x80, 0xFF};
    static const u8 BUFS[] = {0, 1, 2, 0x7F, 0x80, 0xFF};
    static const u32 FLAGS[] = {0u, 1u, 0x100u, 0x10000u, 0x01000000u, 1u << 31, 0xFFFFFFFFu, 0xFFFFFF00u};
    enum { NS = sizeof(SUBS) / sizeof(SUBS[0]), NB = sizeof(BUFS) / sizeof(BUFS[0]), NF = sizeof(FLAGS) / sizeof(FLAGS[0]) };
    u32 tag = 1, s, b, f;

    /* every sub-state byte (signed: 0x80 and 0xFF are negative), the buffer byte at its edges, the flag word at its edges (any non-zero byte counts) */
    for (s = 0; s < NS; s++)
        for (b = 0; b < NB; b++)
            for (f = 0; f < NF; f++)
                run_case(SUBS[s], BUFS[b], FLAGS[f], tag++);
}
