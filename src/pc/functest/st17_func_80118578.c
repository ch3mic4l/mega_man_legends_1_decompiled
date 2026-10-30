/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table addresses and byte values read off the asm. */
/* Equivalence test of the FUNCTIONAL `func_80118578` of the st17 overlay (src/ovl/st17/text_8011552C.c; the C symbol of the PC build is st17__func_80118578). The expectation comes from the original
 * asm, read instruction by instruction: w = the word +0x10 of the record. w == 0: the byte D_800B55F8 becomes 0; bit 1 (mask 0x02) is cleared in the byte D_800B51B0[0], in the byte the word +0x28
 * points to and in the byte the word +0x24 points to (read, and, written back, in that order); then func_8001EAE8(D_80121A6C), func_8001EAE8(D_80121A6C + 0x14) and func_8011896C(D_800C3558, 1).
 * w == 1: func_800316BC() (the pool slot taker) runs; a null result ends it; otherwise the byte +0 of the slot becomes 1, +2 becomes 6, +0xF becomes 0. Any other w: nothing is touched, nothing is
 * called. func_8001EAE8 goes through the generic hook (ft_st1a_wrap), func_8011896C is C in the overlay and runs for real (sets the request globals D_800C3560.., checked below), func_800316BC runs for real on
 * the pool words D_800987EC (in use) and D_800A2D08 (slots of 0x24 bytes). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <string.h>

void st17__func_80118578(StgRec *r);

#define BIT31 (1u << 31)
#define REC 0x00140000u
#define PLW 0x000B51B0u /* D_800B51B0 */
#define F55F8 0x000B55F8u /* D_800B55F8 */
#define POOL 0x000A2D08u
#define INUSE 0x000987EC
#define A1A6C 0x00121A6Cu /* D_80121A6C */
#define OBJ28 0x00140400u
#define OBJ24 0x00140440u
#define REQ 0x000C3560u /* D_800C3560..D_800C3571, the request block func_8011896C writes */
#define SRC 0x000B55E8u /* D_800B55E8..D_800B55F3, where it copies from */
#define REQ_LEN 0x12u
#define SRC_LEN 0x0Cu

static u32 n_eae8;
static long long eae8_arg[4];

static long long gen(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (kind == FTG_EAE8) {
        if (n_eae8 < 4) {
            eae8_arg[n_eae8] = a;
        }
        n_eae8++;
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

void functest_st17_func_80118578(void) {
    static const u32 W[] = {0, 1, 2, 3, 0xFFFFFFFFu, BIT31, 0x100};
    static const u8 B[] = {0x00, 0x02, 0xFD, 0xFF, 0x06, 0xA5};
    static u8 keep_rec[0x60], keep_obj[0x80], keep_plw[4], keep_f[4], keep_pool[0x24 * 2 + 0x40], keep_use[4], keep_req[REQ_LEN], keep_src[SRC_LEN];
    u32 wi, pi, qi, ri, ui, k;

    memcpy(keep_rec, ps1ram + REC, sizeof(keep_rec));
    memcpy(keep_obj, ps1ram + OBJ28, sizeof(keep_obj));
    memcpy(keep_plw, ps1ram + PLW, 4);
    memcpy(keep_f, ps1ram + F55F8, 4);
    memcpy(keep_pool, ps1ram + POOL - 0x20, sizeof(keep_pool));
    memcpy(keep_use, ps1ram + INUSE, 4);
    memcpy(keep_req, ps1ram + REQ, REQ_LEN);
    memcpy(keep_src, ps1ram + SRC, SRC_LEN);
    ft_gen_hook = gen;
    ft_st1a_wrap = 1;
    for (wi = 0; wi < sizeof(W) / sizeof(W[0]); wi++) {
        for (pi = 0; pi < sizeof(B); pi++) {
            for (qi = 0; qi < sizeof(B); qi++) {
                for (ri = 0; ri < sizeof(B); ri++) {
                    for (ui = 0; ui < 3; ui++) {
                        static const u32 USE[] = {0xFFFFFFFFu, 0, BIT31};
                        u8 want_plw = B[pi], want_o28 = B[qi], want_o24 = B[ri];
                        u8 want_f = 0x5A;
                        int slot = (USE[ui] & BIT31) == 0; /* slot 0 free */

                        memset(ps1ram + REC, 0xA5, 0x60);
                        memset(ps1ram + POOL - 0x20, 0xC7, sizeof(keep_pool));
                        memset(ps1ram + OBJ28, 0x77, 0x80);
                        wr32(REC + 0x10, W[wi]);
                        wr32(REC + 0x28, (u32)PS1_KSEG0_BASE | OBJ28);
                        wr32(REC + 0x24, (u32)PS1_KSEG0_BASE | OBJ24);
                        wr32(INUSE, USE[ui]);
                        ps1ram[PLW] = B[pi];
                        ps1ram[OBJ28] = B[qi];
                        ps1ram[OBJ24] = B[ri];
                        ps1ram[F55F8] = 0x5A;
                        for (k = 0; k < REQ_LEN; k++) {
                            ps1ram[REQ + k] = (u8)(0x90 + k);
                        }
                        for (k = 0; k < SRC_LEN; k++) {
                            ps1ram[SRC + k] = (u8)(0x30 + k);
                        }
                        n_eae8 = 0;
                        st17__func_80118578((StgRec *)(ps1ram + REC));
                        if (W[wi] == 0) {
                            want_f = 0;
                            want_plw = B[pi] & 0xFD;
                            want_o28 = B[qi] & 0xFD;
                            want_o24 = B[ri] & 0xFD;
                            FT_CHECK(n_eae8 == 2);
                            FT_CHECK(eae8_arg[0] == (long long)(size_t)(ps1ram + A1A6C));
                            FT_CHECK(eae8_arg[1] == (long long)(size_t)(ps1ram + A1A6C + 0x14));
                            /* func_8011896C(D_800C3558, 1): +0xF = arg1, +0xC = -1, +0xE = 0x17, +0xD = 0, +0x11 = +0x10 = 0xFF, words copied from the source block */
                            FT_CHECK(ps1ram[REQ + 0xF] == 1);
                            FT_CHECK(ps1ram[REQ + 0xC] == 0xFF);
                            FT_CHECK(ps1ram[REQ + 0xE] == 0x17);
                            FT_CHECK(ps1ram[REQ + 0xD] == 0);
                            FT_CHECK(ps1ram[REQ + 0x11] == 0xFF);
                            FT_CHECK(ps1ram[REQ + 0x10] == 0xFF);
                            FT_CHECK(memcmp(ps1ram + REQ + 0x0, ps1ram + SRC + 0x0, 2) == 0);
                            FT_CHECK(memcmp(ps1ram + REQ + 0x2, ps1ram + SRC + 0x2, 2) == 0);
                            FT_CHECK(memcmp(ps1ram + REQ + 0x4, ps1ram + SRC + 0x4, 2) == 0);
                            FT_CHECK(memcmp(ps1ram + REQ + 0xA, ps1ram + SRC + 0xA, 2) == 0);
                        } else {
                            FT_CHECK(n_eae8 == 0);
                            for (k = 0; k < REQ_LEN; k++) {
                                FT_CHECK(ps1ram[REQ + k] == (u8)(0x90 + k)); /* the request block is untouched */
                            }
                        }
                        FT_CHECK(ps1ram[F55F8] == want_f);
                        FT_CHECK(ps1ram[PLW] == want_plw);
                        FT_CHECK(ps1ram[OBJ28] == want_o28);
                        FT_CHECK(ps1ram[OBJ24] == want_o24);
                        FT_CHECK(rd32(REC + 0x10) == W[wi]); /* the record is only read */
                        if (W[wi] == 1 && slot) {
                            FT_CHECK(ps1ram[POOL + 0] == 1);
                            FT_CHECK(ps1ram[POOL + 2] == 6);
                            FT_CHECK(ps1ram[POOL + 0xF] == 0);
                        } else {
                            FT_CHECK(ps1ram[POOL + 0] == 0xC7);
                            FT_CHECK(ps1ram[POOL + 2] == 0xC7);
                            FT_CHECK(ps1ram[POOL + 0xF] == 0xC7);
                        }
                    }
                }
            }
        }
    }
    ft_st1a_wrap = 0;
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, keep_rec, sizeof(keep_rec));
    memcpy(ps1ram + OBJ28, keep_obj, sizeof(keep_obj));
    memcpy(ps1ram + PLW, keep_plw, 4);
    memcpy(ps1ram + F55F8, keep_f, 4);
    memcpy(ps1ram + POOL - 0x20, keep_pool, sizeof(keep_pool));
    memcpy(ps1ram + INUSE, keep_use, 4);
    memcpy(ps1ram + REQ, keep_req, REQ_LEN);
    memcpy(ps1ram + SRC, keep_src, SRC_LEN);
}
