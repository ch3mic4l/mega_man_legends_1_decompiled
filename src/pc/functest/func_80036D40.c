/* Equivalence test of the FUNCTIONAL `func_80036D40` (src/main/game_800320B8.c), the "arrived" path of a chase record (state 1): the object's position is
 * within 100 of the record's on all axes after the move, so the slot is freed and bit 0 of the word at +4 of the stored address is set; returns 1.
 * The expectation comes from the original asm (func_80036D40.s of the matching build's split), read instruction by instruction, blk the 0x14-byte record:
 *
 *   - the id (blk+6) picks the object through func_80036294; a nonzero first byte, a word at +0x80 up to 0x2EFFFFF, state blk+7 == 1;
 *   - the move: sp30 = object position - blk position (each axis within the 0x687E window), VectorNormalS, func_80033F04 steers the velocity (blk+8..+0xC),
 *     the position moves by (velocity * 25 >> 10), func_80049C54 checks the move at the full step and at the half step, the timer blk+0xE is decremented;
 *   - arrived: lw v1 = the word at blk+0x10 (the object's address as func_80036C50 stored it, masked with 0x7FFFFF: **no 0x80000000**, KUSEG, which the PS1
 *     dereferences as RAM), blk+7 = 0, blk+6 = 0, then **a0 = D_80098560 and a1 = word [v1+4] are both loaded before the store of D_80098560 - 1**, then
 *     the word [v1+4] = a1 | 1 (when v1+4 is D_80098560 itself, both reads see the old counter and the final word is old | 1, not (old - 1) | 1).
 *
 * The callees: func_80036294, func_80033F04 and func_80049C54 are asm (stubs on the PC), called directly, so this test links its own definitions (the stubs are
 * weak): **labelled stand-ins, not the production callees**: func_80036294(id) returns the test's object for id 5 (a trap for any other id); func_80033F04 leaves the
 * velocity as it was (out = cur); func_80049C54 reports no collision (0) and records its two calls. VectorNormalS is the real HLE (its result is overwritten
 * by the next call). The scene is built so the asm's arithmetic arrives: position (1000, 2000, 3000), velocity (800, -1200, 1600) -> step (19, -30, 39) ->
 * (1019, 1970, 3039), the object at (1020, 1970, 3040).
 *
 * The expected state is written by construction from the asm's order (the record, the object, the flagged word and the counter, all of them with guards around).
 * Cases: the flagged word is an ordinary record; the flagged word is the counter's own neighbour (blk+0x10 = 0x0009855C, so [v1+4] is D_80098560). Data is
 * synthetic, in `ps1ram`. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

s32 func_80036D40(u8 *blk);

#define BLK_OFF 0x000C8000u
#define OBJ_OFF 0x000C9000u
#define FLG_OFF 0x000CA000u
#define CNT_OFF 0x00098560u /* D_80098560 */
#define TAB_OFF 0x00097D18u /* D_80097D18 */
#define BLK_LEN 0x14u
#define OBJ_LEN 0x100u
#define FLG_LEN 0x20u
#define GUARD 0x10u
#define ID 5u

static int so_calls, so_trap, hit_calls, steer_calls;
static u8 *hit_dst[2];
static u8 *hit_tab[2];
static u32 hit_mask[2];
static s16 hit_vec[2][3];
static u8 *steer_cur;
static s32 steer_a, steer_b;

/* stand-in (not the production callee): the object of id ID */
u8 *func_80036294(u8 id) {
    so_calls++;
    if (id != ID) {
        so_trap++;
        return NULL;
    }
    return ps1ram + OBJ_OFF;
}

/* stand-in: the velocity stays as it was */
void func_80033F04(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b) {
    (void)dir;
    steer_calls++;
    steer_cur = (u8 *)cur;
    steer_a = a;
    steer_b = b;
    *out = *cur;
}

/* stand-in: no collision; records the call and the position it was asked about */
s32 func_80049C54(SVECTOR *dst, SVECTOR *src, u8 *tab, u32 mask) {
    if (hit_calls < 2) {
        hit_dst[hit_calls] = (u8 *)dst;
        hit_tab[hit_calls] = tab;
        hit_mask[hit_calls] = mask;
        hit_vec[hit_calls][0] = src->vx;
        hit_vec[hit_calls][1] = src->vy;
        hit_vec[hit_calls][2] = src->vz;
    }
    hit_calls++;
    return 0;
}

static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static void fill(u8 *p, u32 n, u32 seed) {
    u32 k;
    for (k = 0; k < n; k++)
        p[k] = (u8)(((k + seed) * 5u + 0x31u) | 1u);
}

/* the words of one case; `alias` makes the stored address point at the counter's neighbour */
static void run_case(int alias, u32 counter) {
    u8 blk0[GUARD + BLK_LEN + GUARD], obj0[OBJ_LEN], flg0[FLG_LEN];
    u8 wblk[GUARD + BLK_LEN + GUARD], wobj[OBJ_LEN], wflg[FLG_LEN];
    u8 *blk = ps1ram + BLK_OFF, *obj = ps1ram + OBJ_OFF, *flg = ps1ram + FLG_OFF;
    u32 flag_addr = alias ? CNT_OFF - 4u : FLG_OFF; /* the masked address (no 0x80000000) */
    u32 want_cnt = counter - 1, k, cnt_after;
    s32 ret;
    int ok;

    fill(blk0, sizeof(blk0), 1);
    fill(obj0, sizeof(obj0), 2);
    fill(flg0, sizeof(flg0), 3);
    /* the record: position (1000, 2000, 3000), id, state 1, velocity (800, -1200, 1600), timer 5, flag, the masked address */
    put16(blk0 + GUARD + 0, 1000);
    put16(blk0 + GUARD + 2, 2000);
    put16(blk0 + GUARD + 4, 3000);
    blk0[GUARD + 6] = ID;
    blk0[GUARD + 7] = 1;
    put16(blk0 + GUARD + 8, 800);
    put16(blk0 + GUARD + 0xA, (u16)-1200);
    put16(blk0 + GUARD + 0xC, 1600);
    blk0[GUARD + 0xE] = 5;
    put32(blk0 + GUARD + 0x10, flag_addr);
    /* the object: a nonzero first byte, the word at +0x80 small, the position (1020, 1970, 3040) at +0x14 */
    obj0[0] = 1;
    put32(obj0 + 0x80, 0x1000);
    put16(obj0 + 0x14, 1020);
    put16(obj0 + 0x16, 1970);
    put16(obj0 + 0x18, 3040);
    /* the flagged word: the word at +4 has bit 0 clear */
    put32(flg0 + 4, 0x40);

    /* by construction, from the asm's order */
    memcpy(wblk, blk0, sizeof(wblk));
    memcpy(wobj, obj0, sizeof(wobj));
    memcpy(wflg, flg0, sizeof(wflg));
    put16(wblk + GUARD + 8, 800); /* BX(8..0xC) = the steered velocity (the stand-in keeps it) */
    put16(wblk + GUARD + 0xA, (u16)-1200);
    put16(wblk + GUARD + 0xC, 1600);
    put16(wblk + GUARD + 0, 1019); /* 1000 + (800 * 25 >> 10) */
    put16(wblk + GUARD + 2, 1970); /* 2000 + (-1200 * 25 >> 10 = -30) */
    put16(wblk + GUARD + 4, 3039); /* 3000 + (1600 * 25 >> 10) */
    wblk[GUARD + 0xE] = 4;
    wblk[GUARD + 6] = 0;
    wblk[GUARD + 7] = 0;
    if (alias) {
        /* [v1 + 4] is the counter: a0 and a1 both read the old counter, then the counter = old - 1, then the word = old | 1 */
        want_cnt = counter | 1u;
    } else {
        put32(wflg + 4, 0x41);
    }

    memcpy(blk - GUARD, blk0, sizeof(blk0));
    memcpy(obj, obj0, OBJ_LEN);
    memcpy(flg, flg0, FLG_LEN);
    put32(ps1ram + CNT_OFF, counter);
    so_calls = so_trap = hit_calls = steer_calls = 0;

    ret = func_80036D40(blk);

    memcpy(&cnt_after, ps1ram + CNT_OFF, 4);
    ok = ret == 1 && memcmp(blk - GUARD, wblk, sizeof(wblk)) == 0 && memcmp(obj, wobj, OBJ_LEN) == 0 && memcmp(flg, wflg, FLG_LEN) == 0 && cnt_after == want_cnt;
    if (!ok) {
        fprintf(stderr, "func_80036D40(alias %d, counter %u): ret %d, counter 0x%X want 0x%X\n", alias, counter, ret, cnt_after, want_cnt);
        for (k = 0; k < sizeof(wblk); k++)
            if (blk[(s32)k - (s32)GUARD] != wblk[k]) {
                fprintf(stderr, "  record byte %d: got 0x%02X want 0x%02X\n", (int)k - (int)GUARD, blk[(s32)k - (s32)GUARD], wblk[k]);
                break;
            }
        for (k = 0; k < FLG_LEN; k++)
            if (flg[k] != wflg[k]) {
                fprintf(stderr, "  flagged word byte %u: got 0x%02X want 0x%02X\n", k, flg[k], wflg[k]);
                break;
            }
    }
    FT_CHECK(ok);
    /* the callees as the asm calls them: the object once, the steering once, the collision check twice */
    FT_CHECK(so_calls == 1 && so_trap == 0 && steer_calls == 1 && hit_calls == 2);
    FT_CHECK(steer_cur == blk + 8 && steer_a == 0x424 && steer_b == 0xF746EA4);
    FT_CHECK(hit_dst[0] == blk && hit_tab[0] == ps1ram + TAB_OFF && hit_mask[0] == 0xFFFF && hit_tab[1] == ps1ram + TAB_OFF && hit_mask[1] == 0xFFFF);
    FT_CHECK(hit_vec[0][0] == 1019 && hit_vec[0][1] == 1970 && hit_vec[0][2] == 3039);
    /* the half step: 1000 + (19 >> 1), 2000 + (-30 >> 1), 3000 + (39 >> 1) */
    FT_CHECK(hit_vec[1][0] == 1009 && hit_vec[1][1] == 1985 && hit_vec[1][2] == 3019);
    FT_CHECK(get32(blk + 0x10) == flag_addr); /* the stored address word is not touched */
}

void functest_func_80036D40(void) {
    run_case(0, 7);
    run_case(0, 1);
    run_case(1, 2); /* old 2: the asm ends at 3, a re-read after the store would end at 1 */
    run_case(1, 4); /* old 4: the asm ends at 5, the old C order at 3 */
    memset(ps1ram + BLK_OFF - GUARD, 0, GUARD + BLK_LEN + GUARD);
    memset(ps1ram + OBJ_OFF, 0, OBJ_LEN);
    memset(ps1ram + FLG_OFF, 0, FLG_LEN);
    memset(ps1ram + CNT_OFF, 0, 4);
}
