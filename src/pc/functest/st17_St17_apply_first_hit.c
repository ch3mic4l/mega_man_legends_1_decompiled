/* DATA-OK: test fixtures, not game data. The hex literals are table addresses and record offsets read off the asm; the table words are formula values. */
/* Equivalence test of `St17_apply_first_hit` of the st17 overlay (src/ovl/st17/text_80109334.c; the C symbol of the PC build is st17__St17_apply_first_hit). The expectation comes from the original
 * asm, read instruction by instruction: byte +9 of the record is 3: return, nothing touched. Otherwise the eight words of St17_orbit_near_hit_entries at stride 8 (offsets 0, 8, ... 0x38) are masked with 0xFFFFFF in
 * order; the first nonzero one, h, is the hit. No hit: return. A hit: the halfword +0x6E becomes (+0x6E - h) & 0xFFFF; Sound_queue_command(0xA0, 0, 0); the halfword +0x15E becomes 0x7FFF; if the signed
 * halfword +0x6E is then 0 or less, St17_cursor_effect_start(record) is called (C now: the real one runs, and its first act, Actor_anim_select_yaw_pose(record, 9, 0), is recorded through the generic hook as the evidence of the call, with the byte +9 = 3 it ends on). Sound_queue_command is recorded through the generic hook too. The pool
 * allocator is steered to fake records and the tables St17_cursor_effect_start reads are zeroed, so the real callee runs on defined memory. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <string.h>

void st17__St17_apply_first_hit(StgRec *r);

#define REC 0x00140000u
#define TAB 0x00122AC8u /* St17_orbit_near_hit_entries */

#define POOL 0x00150000u /* fake pool records for Pool_take_small_effect, POOL + 0x80 * k */
#define T8 0x0011BCC8u /* St17_cursor_effect_picks / D_8011BCC9, 16 bytes read by St17_cursor_effect_start */

static u32 n_snd, n_b68c, n_pool;
static u32 snd_a, snd_b, snd_c;
static intptr_t b68c_arg;

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_A008) {
        snd_a = (u32)a;
        snd_b = (u32)b;
        snd_c = (u32)c;
        n_snd++;
    } else if (kind == FTG_22A8) {
        b68c_arg = (intptr_t)a; /* first act of St17_cursor_effect_start: Actor_anim_select_yaw_pose(rec, 9, 0) */
        n_b68c += (b == 9 && c == 0);
    }
    return 0;
}

static long long pool(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    if (kind == FTG_31618 && n_pool < 4) {
        return (long long)(intptr_t)(ps1ram + POOL + 0x80 * n_pool++);
    }
    return 0;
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

void functest_st17_St17_apply_first_hit(void) {
    static const u8 F09[] = {0, 3, 4};
    /* the hit entry (-1: none), its word (the top byte is ignored by the mask), and the f6E start values: they end on both sides of 0 and exactly on it */
    static const s32 HIT[] = {-1, 0, 1, 3, 7};
    static const u32 WORD[] = {0x00000001u, 0x00000064u, 0xFF123456u, 0x00FFFFFFu};
    static const u16 F6E[] = {0, 1, 100, 0x1000, 0x8000, 0xFFFF};
    static u8 keep_rec[0x580], keep_tab[0x40], keep_pool[0x200], keep_t[16];
    u32 fi, hi, wi, vi, e, k;

    memcpy(keep_rec, ps1ram + REC, sizeof(keep_rec));
    memcpy(keep_tab, ps1ram + TAB, sizeof(keep_tab));
    memcpy(keep_pool, ps1ram + POOL, sizeof(keep_pool));
    memcpy(keep_t, ps1ram + T8, sizeof(keep_t));
    ft_gen_hook = gen;
    ft_hook_debris = pool;
    for (fi = 0; fi < sizeof(F09); fi++) {
        for (hi = 0; hi < sizeof(HIT) / sizeof(HIT[0]); hi++) {
            for (wi = 0; wi < sizeof(WORD) / sizeof(WORD[0]); wi++) {
                for (vi = 0; vi < sizeof(F6E) / sizeof(F6E[0]); vi++) {
                    u32 h = WORD[wi] & 0x00FFFFFFu;
                    u16 want6e = (u16)(F6E[vi] - h);
                    int took = (F09[fi] != 3) && HIT[hi] >= 0;

                    /* entries before the hit hold only the ignored top byte; the ones after it hold a decoy word, which must stay unused */
                    memset(ps1ram + TAB, 0, 0x40);
                    for (e = 0; e < 8; e++) {
                        if (HIT[hi] >= 0 && (s32)e == HIT[hi]) {
                            wr32(TAB + 8 * e, WORD[wi]);
                        } else if (HIT[hi] >= 0 && (s32)e > HIT[hi]) {
                            wr32(TAB + 8 * e, 0x00000777u);
                        } else {
                            wr32(TAB + 8 * e, 0xAB000000u);
                        }
                        for (k = 4; k < 8; k++) {
                            ps1ram[TAB + 8 * e + k] = 0x5C; /* the other word of an entry is never read */
                        }
                    }
                    memset(ps1ram + REC, 0xA5, 0x580);
                    memset(ps1ram + T8, 0, 16);
                    memset(ps1ram + POOL, 0xCD, 0x200);
                    for (k = 0; k < 4; k++) {
                        ps1ram[POOL + 0x80 * k + 0xB] = 0x20;
                    }
                    ps1ram[REC + 9] = F09[fi];
                    wr16(REC + 0x6E, F6E[vi]);
                    wr16(REC + 0x15E, 0x1234);
                    n_snd = n_b68c = n_pool = 0;
                    st17__St17_apply_first_hit((StgRec *)(ps1ram + REC));
                    if (!took) {
                        FT_CHECK(n_snd == 0 && n_b68c == 0);
                        FT_CHECK(rd16(REC + 0x6E) == F6E[vi]);
                        FT_CHECK(rd16(REC + 0x15E) == 0x1234);
                    } else {
                        FT_CHECK(n_snd == 1);
                        FT_CHECK(snd_a == 0xA0 && snd_b == 0 && snd_c == 0);
                        FT_CHECK(rd16(REC + 0x6E) == want6e);
                        FT_CHECK(rd16(REC + 0x15E) == 0x7FFF);
                        if ((s16)want6e <= 0) {
                            FT_CHECK(n_b68c == 1);
                            FT_CHECK(b68c_arg == (intptr_t)(ps1ram + REC) && ps1ram[REC + 9] == 3);
                        } else {
                            FT_CHECK(n_b68c == 0);
                        }
                    }
                    FT_CHECK(ps1ram[REC + 9] == ((took && (s16)want6e <= 0) ? 3 : F09[fi]));
                    FT_CHECK(ps1ram[REC + 0x6D] == 0xA5 && ps1ram[REC + 0x70] == 0xA5);
                    FT_CHECK(rd32(TAB) == (HIT[hi] == 0 ? WORD[wi] : 0xAB000000u)); /* the table is only read */
                }
            }
        }
    }
    ft_hook_debris = NULL;
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, keep_rec, sizeof(keep_rec));
    memcpy(ps1ram + TAB, keep_tab, sizeof(keep_tab));
    memcpy(ps1ram + POOL, keep_pool, sizeof(keep_pool));
    memcpy(ps1ram + T8, keep_t, sizeof(keep_t));
}
