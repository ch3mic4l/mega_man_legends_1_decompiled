/* Equivalence test of `Actor_end_check` (src/main/game_8003BE40.c, MATCHING since m7-swfix18): the per-frame check of an actor record. Title rung of
 * `build/pc/fncov/default.json`. Its callees are C and run for real: Actor_has_weapon_action (the asm reads the signed byte at +0x174 and tests it with 0xC0,
 * then the signed byte at +0x177: either nonzero gives 1, else 0) and Sound_key_off_voice (SsUtKeyOffV, the sound stub of src/pc/runtime/snd.h, which records
 * its call count and the latest argument).
 * The expectation comes from the original asm, read instruction by instruction (Actor_end_check.s of the matching build's split), record R:
 *
 *   - first, with no condition: byte 0xFF at R+0x449, and R+0xBD gets its bit 0x40 set (read-modify-write of the unsigned byte);
 *   - R+0 bit 0 clear: straight to the end sequence. Otherwise b8 = R+8: when it is not 1, go to the kind-3 test below;
 *   - b8 = 1: b9 = R+9: 0 calls Actor_has_weapon_action(R) and a zero result goes to the end sequence, a nonzero one on; 0xE reads the byte D_800C1B93 (Game_work
 *     + 0x83): zero skips the call, nonzero calls and decides as before; any other b9 skips the call;
 *   - then the word at R+8 is masked with 0xFFFF00 (bytes +9 and +0xA only) and compared with 0x20D00: equal stores 6 to R+0xA; then b8 is read again;
 *   - the kind-3 test (b8 = 3): equal goes to the end sequence, anything else returns 0 with nothing more done;
 *   - the end sequence: the halfword at R+0xB4 is cleared, voices 0x16 then 0x17 are keyed off (two calls), the result is 1.
 *
 * Two independent expectations per case: (1) by construction: "ends when not live, when a kind-1 record of sub-kind 0 (or 0xE with the flag) is no longer wanted, or
 * when it is kind 3; a kind-1 record with sub-kind 0xD and byte 0xA = 2 gets 6"; (2) `asm_model()`, the asm's branches in order. Neither calls the C. Synthetic data in
 * `ps1ram`: the record's 0x450 bytes random with margins around, the flag byte, every field set by the case, the record's bytes that a case does not set random
 * (so the mask's other bytes and +0xB are nonzero, and a wrong +0x174/+0x177 byte is seen); every byte of the window must be as predicted, and the sound
 * stub's call count and latest argument. The first key-off's argument (0x16) is not visible through the recording (only the count and the latest
 * argument are kept): a mutation of the first call's voice alone is not caught. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "snd.h"

#include <stdio.h>
#include <string.h>

s32 Actor_end_check(u8 *actor);

#define REC 0x00123000u
#define REC_WIN (REC - 0x40u)
#define REC_WLEN 0x540u
#define FLAG 0x000C1B93u /* D_800C1B93, Game_work + 0x83 */
#define FLAG_WIN (FLAG - 0x10u)
#define FLAG_WLEN 0x20u

typedef struct {
    u8 rec[REC_WLEN];
    u8 flag[FLAG_WLEN];
} Img;

static Img before, want_c, want_m;

static u32 rng_state = 0x42238u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

#define R(img, o) ((img).rec[0x40u + (o)])
#define F(img) ((img).flag[FLAG - FLAG_WIN])

typedef struct {
    int ended;
    s32 ret;
    int keyoffs; /* calls of SsUtKeyOffV */
    s32 lastvoice;
} Out;

/* the asm's branches, in order */
static Out asm_model(Img *img) {
    Out o;
    s32 v0, v1;

    memset(&o, 0, sizeof(o));
    R(*img, 0x449) = 0xFF;
    R(*img, 0xBD) = (u8)(R(*img, 0xBD) | 0x40);
    v1 = R(*img, 0) & 1;
    if (v1 == 0)
        goto end_seq;
    v1 = R(*img, 8);
    if (v1 != 1)
        goto L_DC;
    v1 = R(*img, 9);
    if (v1 == 0)
        goto L_A4;
    if (v1 != 0xE)
        goto L_B4;
    v0 = F(*img);
    if (v0 == 0)
        goto L_B8;
L_A4:
    /* Actor_has_weapon_action: the signed byte at +0x174 masked with 0xC0, then the signed byte at +0x177 */
    v0 = (((s8)R(*img, 0x174)) & 0xC0) != 0 ? 1 : (((s8)R(*img, 0x177)) != 0 ? 1 : 0);
    if (v0 == 0)
        goto end_seq;
L_B4:
L_B8:
    {
        u32 word = (u32)R(*img, 8) | ((u32)R(*img, 9) << 8) | ((u32)R(*img, 10) << 16) | ((u32)R(*img, 11) << 24);

        if ((word & 0xFFFF00u) == 0x20D00u)
            R(*img, 10) = 6;
    }
    v1 = R(*img, 8);
L_DC:
    if (v1 != 3) {
        o.ret = 0;
        return o;
    }
end_seq:
    R(*img, 0xB4) = 0;
    R(*img, 0xB5) = 0;
    o.keyoffs = 2;
    o.lastvoice = 0x17;
    o.ended = 1;
    o.ret = 1;
    return o;
}

/* by construction */
static Out by_construction(Img *img) {
    Out o;
    u8 b0 = R(*img, 0), kind = R(*img, 8), sub = R(*img, 9);
    int wanted_check = 0, wanted = 1;

    memset(&o, 0, sizeof(o));
    R(*img, 0x449) = 0xFF;
    R(*img, 0xBD) |= 0x40;
    if (!(b0 & 1)) {
        o.ended = 1;
    } else if (kind == 1) {
        wanted_check = (sub == 0) || (sub == 0xE && F(*img) != 0);
        if (wanted_check)
            wanted = ((R(*img, 0x174) & 0xC0) != 0) || R(*img, 0x177) != 0;
        if (!wanted) {
            o.ended = 1;
        } else {
            if (sub == 0x0D && R(*img, 10) == 2)
                R(*img, 10) = 6;
            /* a live kind-1 record that is still wanted goes on: kind is not 3 */
        }
    } else if (kind == 3) {
        o.ended = 1;
    }
    if (o.ended) {
        R(*img, 0xB4) = 0;
        R(*img, 0xB5) = 0;
        o.keyoffs = 2;
        o.lastvoice = 0x17;
        o.ret = 1;
    }
    return o;
}

static int ncalls, nended, nkind3, nnotlive, nunwanted, n6, nflagcase;

static void run_case(u8 b0, u8 kind, u8 sub, u8 ba, u8 flag, u8 b174, u8 b177) {
    u32 i;
    Out w, m;
    s32 got;
    const PcSndRecord *kr;
    int ok;

    for (i = 0; i < REC_WLEN; i++)
        before.rec[i] = (u8)rng();
    for (i = 0; i < FLAG_WLEN; i++)
        before.flag[i] = (u8)rng();
    R(before, 0) = b0;
    R(before, 8) = kind;
    R(before, 9) = sub;
    R(before, 10) = ba;
    F(before) = flag;
    R(before, 0x174) = b174;
    R(before, 0x177) = b177;
    want_c = before;
    want_m = before;
    w = by_construction(&want_c);
    m = asm_model(&want_m);
    FT_CHECK(w.ended == m.ended && w.ret == m.ret && w.keyoffs == m.keyoffs && w.lastvoice == m.lastvoice);
    FT_CHECK(memcmp(&want_c, &want_m, sizeof(Img)) == 0);

    memcpy(ps1ram + REC_WIN, before.rec, REC_WLEN);
    memcpy(ps1ram + FLAG_WIN, before.flag, FLAG_WLEN);
    pc_snd_reset();
    got = Actor_end_check(ps1ram + REC);
    kr = pc_snd_record(PC_SND_SsUtKeyOffV);
    ncalls++;
    if (m.ended) {
        nended++;
        if (!(b0 & 1))
            nnotlive++;
        else if (kind == 3)
            nkind3++;
        else
            nunwanted++;
    }
    if (kind == 1 && sub == 0x0D && ba == 2 && (b0 & 1))
        n6++;
    if (sub == 0xE && kind == 1 && (b0 & 1))
        nflagcase++;
    ok = got == m.ret && kr->calls == (u32)m.keyoffs && (m.keyoffs == 0 || kr->arg[0] == m.lastvoice) &&
         memcmp(ps1ram + REC_WIN, want_c.rec, REC_WLEN) == 0 && memcmp(ps1ram + FLAG_WIN, want_c.flag, FLAG_WLEN) == 0;
    if (!ok)
        fprintf(stderr, "Actor_end_check: b0 0x%02X kind %u sub 0x%02X +A %u flag %u +174 0x%02X +177 0x%02X: ret %d (want %d), key-offs %u (want %d)\n", b0, kind, sub,
                ba, flag, b174, b177, got, m.ret, kr->calls, m.keyoffs);
    FT_CHECK(ok);
}

void functest_Actor_end_check(void) {
    static const u8 B0[] = {0x01, 0x00, 0xFF, 0xFE, 0x03, 0x80, 0x81};
    static const u8 KIND[] = {1, 3, 0, 2, 4, 0xFF, 0x81, 0x11};
    static const u8 SUB[] = {0, 0xE, 0xD, 1, 0xF, 0x0C, 0xFF, 0x8E, 0x4E, 0x2D};
    static const u8 BA[] = {2, 6, 0, 3, 1, 0xFF, 0x82};
    static const u8 BYTE174[] = {0x00, 0x40, 0x80, 0xC0, 0x3F, 0x7F, 0xBF, 0xFF, 0x01};
    static const u8 BYTE177[] = {0x00, 0x01, 0x80, 0xFF, 0x7F};
    u32 a, b, c, d, e, i;

    ncalls = nended = nkind3 = nnotlive = nunwanted = n6 = nflagcase = 0;
    /* hand-derived pins: a not-live record ends (kind 3 or not); kind 1 / sub 0 with +0x174 = 0x40 is wanted, goes on and returns 0; with both bytes 0 it ends
     * and returns 1; sub 0xE decides on the flag; kind 3 ends; kind 2 returns 0 */
    run_case(0x00, 1, 0, 2, 0, 0x40, 0);
    run_case(0x01, 1, 0, 2, 0, 0x40, 0);
    run_case(0x01, 1, 0, 2, 0, 0x00, 0);
    run_case(0x01, 1, 0, 2, 0, 0x00, 0x01);
    run_case(0x01, 1, 0xE, 2, 0, 0x00, 0x00);
    run_case(0x01, 1, 0xE, 2, 1, 0x00, 0x00);
    run_case(0x01, 1, 0xD, 2, 0, 0x00, 0x00);
    run_case(0x01, 3, 0, 2, 0, 0x40, 0);
    run_case(0x01, 2, 0, 2, 0, 0x00, 0);
    for (a = 0; a < sizeof(B0); a++)
        for (b = 0; b < sizeof(KIND); b++)
            for (c = 0; c < sizeof(SUB); c++)
                for (d = 0; d < 2; d++)
                    for (e = 0; e < 2; e++) {
                        run_case(B0[a], KIND[b], SUB[c], BA[(a + b + c) % 7], (u8)(d ? 0xFF : 0), e ? 0x00 : 0x40, 0x00);
                        run_case(B0[a], KIND[b], SUB[c], 2, (u8)d, e ? 0x00 : 0xC0, e ? 0x01 : 0x00);
                    }
    /* the want-check bytes in all combinations, on the three sub-kinds that call and with the flag both ways */
    for (a = 0; a < sizeof(BYTE174); a++)
        for (b = 0; b < sizeof(BYTE177); b++)
            for (c = 0; c < 3; c++)
                for (d = 0; d < 2; d++)
                    run_case(0x01, 1, c == 0 ? 0 : c == 1 ? 0xE : 0xD, 2, (u8)d, BYTE174[a], BYTE177[b]);
    /* the sub-kind 0xD/+0xA pair: the mask sees +9 and +0xA only; +8 and +0xB are random, kind 1 and others */
    for (a = 0; a < sizeof(BA); a++)
        for (b = 0; b < sizeof(SUB); b++)
            for (c = 0; c < sizeof(KIND); c++)
                for (d = 0; d < 7; d++) {
                    run_case(B0[d], KIND[c], SUB[b], BA[a], 1, 0x40, 0x01);
                }
    for (i = 0; i < 30000; i++) {
        u32 r = rng();

        run_case((u8)((r & 3) ? 0x01 : (u8)(r >> 24)), (r & 4) ? 1 : KIND[(r >> 4) % 8], (r & 8) ? SUB[(r >> 8) % 10] : (u8)(r >> 12), BA[(r >> 16) % 7],
                 (u8)(rng() & 1 ? 0 : rng()), (rng() & 1) ? BYTE174[rng() % 9] : (u8)rng(), (rng() & 1) ? BYTE177[rng() % 5] : (u8)rng());
    }
    /* live kind-1 records of sub-kind 0 / 0xE with the want-check bytes mostly clear (the record is no longer wanted) */
    for (i = 0; i < 4000; i++) {
        u32 r = rng();

        run_case((u8)(0x01 | (r & 0xFE)), 1, (r & 0x100) ? 0 : 0xE, BA[(r >> 12) % 7], (u8)(r >> 20), (u8)(rng() & 0x3F), (rng() & 3) ? 0 : (u8)rng());
    }
    FT_CHECK(ncalls > 2000);
    FT_CHECK(nended > 1000);
    FT_CHECK(nnotlive > 300);
    FT_CHECK(nkind3 > 300);
    FT_CHECK(nunwanted > 300);
    FT_CHECK(n6 > 200);
    FT_CHECK(nflagcase > 500);
}
