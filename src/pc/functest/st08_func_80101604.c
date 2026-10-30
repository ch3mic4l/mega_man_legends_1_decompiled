/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols and record offsets read off the asm; the field values are formula inputs. */
/* Equivalence test of the FUNCTIONAL `func_80101604` of the st08 overlay (src/ovl/st08/text.c; the C symbol of the PC build is st08__func_80101604). The expectation comes from the original asm,
 * read instruction by instruction: the word D_800C4C54 is incremented and stored; at 0x384 (900) or more the byte +4 of the record becomes 6 and nothing else happens. Otherwise, when the new count is
 * a multiple of 300 (signed: -300 and 0 count), func_80031418() is called (the real allocator runs here, steered by the in-use word D_800987E8) and, when it returns a slot, the bytes +0, +2 and +8 of
 * the slot become 1, 8 and 2. Then the halfwords D_800C0C2A and D_800C0C26 are and-ed with (f12C | f12E | f13A | f13C | 9) and (f134 | f12C | f12E | f13A | f13C | 9) of the player work D_800B51B0;
 * then when the signed halfword D_800B51C4 is below -0xC8 both are and-ed with ~f12C, and when it is 0xC9 or more with ~f12E. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <string.h>

void st08__func_80101604(StgRec *r);

#define PL 0x000B51B0u   /* D_800B51B0: the player work (the position halfwords D_800B51C4 are at +0x14) */
#define PL_LEN 0x140u
#define CNT 0x000C4C54u  /* D_800C4C54 */
#define MSK 0x000C0C20u  /* D_800C0C26 / D_800C0C2A */
#define MSK_LEN 0x10u
#define INUSE 0x000987E8u /* D_800987E8: the pool's in-use word */
#define POOL 0x0009F108u /* D_8009F108: slots of 0x3C0 bytes */
#define POOL_LEN 0x780u
#define REC 0x00140000u
#define REC_LEN 0x10u

static u32 rng_state = 0x101604u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static u16 rd16(u32 off) {
    u16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}
static void wr16(u32 off, u16 v) {
    memcpy(ps1ram + off, &v, 2);
}

void functest_st08_func_80101604(void) {
    static const s32 START[] = {-301, -1, 0, 1, 298, 299, 300, 598, 599, 898, 899, 900, 5000};
    static const u32 INU[] = {0x00000000u, 0xFFFF0000u};
    static const s16 Y[] = {-0xC9, -0xC8, -0xC7, 0, 0xC8, 0xC9, 0x7FFF, -0x8000};
    static u8 keep_pl[PL_LEN], keep_cnt[4], keep_msk[MSK_LEN], keep_inu[4], keep_pool[POOL_LEN], keep_rec[REC_LEN];
    u32 si, ii, yi, n, k;

    memcpy(keep_pl, ps1ram + PL, PL_LEN);
    memcpy(keep_cnt, ps1ram + CNT, 4);
    memcpy(keep_msk, ps1ram + MSK, MSK_LEN);
    memcpy(keep_inu, ps1ram + INUSE, 4);
    memcpy(keep_pool, ps1ram + POOL, POOL_LEN);
    memcpy(keep_rec, ps1ram + REC, REC_LEN);
    for (si = 0; si < sizeof(START) / sizeof(START[0]); si++) {
        for (ii = 0; ii < sizeof(INU) / sizeof(INU[0]); ii++) {
            for (yi = 0; yi < sizeof(Y) / sizeof(Y[0]); yi++) {
                for (n = 0; n < 6; n++) {
                    u16 a12c, a12e, a134, a13a, a13c, m26, m2a;
                    s32 cnt = START[si] + 1;
                    int alloc = cnt < 0x384 && cnt % 300 == 0 && INU[ii] != 0xFFFF0000u;
                    int tried = cnt < 0x384 && cnt % 300 == 0;
                    u16 w2a, w26;

                    /* the fields are drawn one at a time: the order of the draws is fixed */
                    a12c = (u16)rng();
                    a12e = (u16)rng();
                    a134 = (u16)rng();
                    a13a = (u16)rng();
                    a13c = (u16)rng();
                    m26 = (u16)rng();
                    m2a = (u16)rng();
                    if (n == 0) {
                        a12c = a12e = a134 = a13a = a13c = 0; /* only the constant 9 survives */
                    } else if (n == 1) {
                        a12c = a12e = 0xFFFFu; /* the two clears have the whole mask to clear */
                        a134 = a13a = a13c = 0;
                        m26 = m2a = 0xFFFFu;
                    }
                    memset(ps1ram + PL, 0x5A, PL_LEN);
                    wr16(PL + 0x12C, a12c);
                    wr16(PL + 0x12E, a12e);
                    wr16(PL + 0x134, a134);
                    wr16(PL + 0x13A, a13a);
                    wr16(PL + 0x13C, a13c);
                    wr16(PL + 0x14, (u16)Y[yi]);
                    wr32(CNT, (u32)START[si]);
                    memset(ps1ram + MSK, 0xC3, MSK_LEN);
                    wr16(0xC0C26, m26);
                    wr16(0xC0C2A, m2a);
                    wr32(INUSE, INU[ii]);
                    memset(ps1ram + POOL, 0xCD, POOL_LEN);
                    memset(ps1ram + REC, 0xA5, REC_LEN);
                    st08__func_80101604((StgRec *)(ps1ram + REC));

                    FT_CHECK(rd32(CNT) == (u32)cnt);
                    if (cnt >= 0x384) {
                        FT_CHECK(ps1ram[REC + 4] == 6);
                        FT_CHECK(rd32(INUSE) == INU[ii]);
                        FT_CHECK(rd16(0xC0C26) == m26 && rd16(0xC0C2A) == m2a);
                        FT_CHECK(ps1ram[POOL] == 0xCD && ps1ram[POOL + 2] == 0xCD && ps1ram[POOL + 8] == 0xCD);
                        continue;
                    }
                    FT_CHECK(ps1ram[REC + 4] == 0xA5);
                    if (alloc) {
                        FT_CHECK(rd32(INUSE) == 0x80000000u);
                        FT_CHECK(ps1ram[POOL] == 1 && ps1ram[POOL + 2] == 8 && ps1ram[POOL + 8] == 2);
                    } else {
                        FT_CHECK(rd32(INUSE) == INU[ii]);
                        FT_CHECK(ps1ram[POOL] == 0xCD && ps1ram[POOL + 2] == 0xCD && ps1ram[POOL + 8] == 0xCD);
                    }
                    (void)tried;
                    FT_CHECK(ps1ram[POOL + 0x3C0] == 0xCD && ps1ram[POOL + 0x3C2] == 0xCD && ps1ram[POOL + 0x3C8] == 0xCD);
                    w2a = (u16)(m2a & (a12c | a12e | a13a | a13c | 9));
                    w26 = (u16)(m26 & (a134 | a12c | a12e | a13a | a13c | 9));
                    if (Y[yi] < -0xC8) {
                        w26 = (u16)(w26 & ~a12c);
                        w2a = (u16)(w2a & ~a12c);
                    }
                    if (Y[yi] >= 0xC9) {
                        w26 = (u16)(w26 & ~a12e);
                        w2a = (u16)(w2a & ~a12e);
                    }
                    FT_CHECK(rd16(0xC0C26) == w26);
                    FT_CHECK(rd16(0xC0C2A) == w2a);
                    for (k = 0; k < MSK_LEN; k++) {
                        if (MSK + k < 0xC0C26 || (MSK + k >= 0xC0C28 && MSK + k < 0xC0C2A) || MSK + k >= 0xC0C2C) {
                            FT_CHECK(ps1ram[MSK + k] == 0xC3);
                        }
                    }
                    FT_CHECK(rd16(PL + 0x12C) == a12c && rd16(PL + 0x12E) == a12e && rd16(PL + 0x134) == a134);
                    FT_CHECK(rd16(PL + 0x13A) == a13a && rd16(PL + 0x13C) == a13c && rd16(PL + 0x14) == (u16)Y[yi]);
                }
            }
        }
    }
    memcpy(ps1ram + PL, keep_pl, PL_LEN);
    memcpy(ps1ram + CNT, keep_cnt, 4);
    memcpy(ps1ram + MSK, keep_msk, MSK_LEN);
    memcpy(ps1ram + INUSE, keep_inu, 4);
    memcpy(ps1ram + POOL, keep_pool, POOL_LEN);
    memcpy(ps1ram + REC, keep_rec, REC_LEN);
}
