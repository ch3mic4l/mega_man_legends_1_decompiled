/* DATA-OK: synthetic bytes only. PS1-layout record and effect-slot images.
 * m7-d16sweep4 r1: the launch from the second point that st0c func_80107530, st10 func_80107254 and st11 func_80105E6C
 * share (MATCHING; proposal row 7346), whose two STG_SET_BYTE_QUAD stores clear f08, f09, state, f0B and f0C..f0F.
 * ASM, in its order, on the record r (r+N the byte offset N): fx := Pool_take_small_effect(); fx != NULL: fx+0 := 5,
 * fx+2 := 0x80, fx+3 := 0x40, the 8 bytes fx+0x38 := the 8 bytes r+0x188 (f180[1]), Stage_pickup_drop_first(r, r+0x180);
 * then Contact_clear_carry_links(r's PS1 address); r+0 := 1, r+2 := 0, r+3 := 1, r+4 := 1, the words r+8 and r+0xC := 0, the 8
 * bytes r+0x14 := the 8 bytes r+0x190 (f180[2]), the words r+0x1C/+0x20/+0x24 := the halfwords r+0x188/+0x18A/+0x18C
 * (signed) << 16, Actor_move_by_heading(r, -0x300, -0x400, 0); the rotation's copy onto itself changes nothing.
 * The callees go through recording hooks (ft_hook_debris, ft_gen_hook FTG_47148, ft_hook_pool FTP_REF,
 * ft_hook_Actor_move_by_heading); the call log and the record and slot bytes must equal the model's. Negative controls: models
 * that clear f08/f09 only, leave the f0C word, or spill the clear into +0x10 must each differ from the C's image.
 * A file defines L2_SYM, L2_ENTRY and includes this header. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void L2_SYM(StgRec *);

#define L2_REC 0x140000u
#define L2_FX 0x140800u
#define L2_RWIN 0x200u
#define L2_FWIN 0x48u

enum { L2_ALLOC = 1, L2_HAND, L2_REF, L2_MOVE };

typedef struct {
    unsigned n;
    long long c[6][5];
} L2Log;

static L2Log l2_log;
static int l2_slot;

static void l2_call(L2Log *l, long long k, long long a, long long b, long long c, long long d) {
    if (l->n < 6) {
        l->c[l->n][0] = k; l->c[l->n][1] = a; l->c[l->n][2] = b; l->c[l->n][3] = c; l->c[l->n][4] = d;
    }
    l->n++;
}

static long long l2_alloc(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_31618);
    l2_call(&l2_log, L2_ALLOC, 0, 0, 0, 0);
    return l2_slot ? (long long)(intptr_t)(ps1ram + L2_FX) : 0;
}

static long long l2_gen(int kind, long long a, long long b, long long c) {
    (void)c;
    FT_CHECK(kind == FTG_47148);
    l2_call(&l2_log, L2_HAND, (u8 *)(intptr_t)a - ps1ram, (u8 *)(intptr_t)b - ps1ram, 0, 0);
    return 0;
}

static void l2_pool(int kind, long long a) {
    FT_CHECK(kind == FTP_REF);
    l2_call(&l2_log, L2_REF, a, 0, 0, 0);
}

static void l2_move(u8 *rec, s32 a, s32 b, s32 c) {
    l2_call(&l2_log, L2_MOVE, rec - ps1ram, a, b, c);
}

static void l2_w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static s32 l2_s16(const u8 *p) { return (s16)(p[0] | (p[1] << 8)); }

/* flaw 0: the asm; 1: f08/f09 only; 2: the f0C word left; 3: the clear spills into +0x10 */
static void l2_model(u8 *r, u8 *fx, int flaw, L2Log *l) {
    memset(l, 0, sizeof(*l));
    l2_call(l, L2_ALLOC, 0, 0, 0, 0);
    if (l2_slot) {
        fx[0] = 5; fx[2] = 0x80; fx[3] = 0x40;
        memcpy(fx + 0x38, r + 0x188, 8);
        l2_call(l, L2_HAND, L2_REC, L2_REC + 0x180, 0, 0);
    }
    l2_call(l, L2_REF, (long long)(intptr_t)(s32)PS1_A(ps1ram + L2_REC), 0, 0, 0);
    r[0] = 1; r[2] = 0; r[3] = 1; r[4] = 1;
    if (flaw == 1) {
        r[8] = 0; r[9] = 0;
    } else {
        l2_w32(r + 8, 0);
    }
    if (flaw != 2) {
        l2_w32(r + 0xC, 0);
    }
    if (flaw == 3) {
        r[0x10] = 0;
    }
    memcpy(r + 0x14, r + 0x190, 8);
    l2_w32(r + 0x1C, (u32)l2_s16(r + 0x188) << 16);
    l2_w32(r + 0x20, (u32)l2_s16(r + 0x18A) << 16);
    l2_w32(r + 0x24, (u32)l2_s16(r + 0x18C) << 16);
    l2_call(l, L2_MOVE, L2_REC, -0x300, -0x400, 0);
}

static void l2_fill(u8 *r, u8 *fx, unsigned seed) {
    unsigned i;
    for (i = 0; i < L2_RWIN; i++) {
        r[i] = (u8)(i * 53 + seed * 17 + 5) | 0x01; /* every byte non-zero */
    }
    for (i = 0; i < L2_FWIN; i++) {
        fx[i] = (u8)(i * 19 + seed);
    }
}

void L2_ENTRY(void) {
    static u8 sr[L2_RWIN], sf[L2_FWIN], er[L2_RWIN], ef[L2_FWIN];
    L2Log want, flawed;
    FtGenHook *od = ft_hook_debris, *og = ft_gen_hook;
    FtPoolHook *op = ft_hook_pool;
    FtMove *om = ft_hook_Actor_move_by_heading;
    unsigned seed;
    int flaw;

    memcpy(sr, ps1ram + L2_REC, L2_RWIN);
    memcpy(sf, ps1ram + L2_FX, L2_FWIN);
    for (seed = 0; seed < 64; seed++) {
        l2_slot = (int)(seed % 3) != 0;
        l2_fill(ps1ram + L2_REC, ps1ram + L2_FX, seed);
        l2_fill(er, ef, seed);
        l2_model(er, ef, 0, &want);
        ft_hook_debris = l2_alloc; ft_gen_hook = l2_gen; ft_hook_pool = l2_pool; ft_hook_Actor_move_by_heading = l2_move;
        memset(&l2_log, 0, sizeof(l2_log));
        L2_SYM((StgRec *)(ps1ram + L2_REC));
        ft_hook_debris = od; ft_gen_hook = og; ft_hook_pool = op; ft_hook_Actor_move_by_heading = om;
        FT_CHECK(l2_log.n == want.n && memcmp(l2_log.c, want.c, sizeof(want.c)) == 0);
        FT_CHECK(memcmp(ps1ram + L2_REC, er, L2_RWIN) == 0);
        FT_CHECK(memcmp(ps1ram + L2_FX, ef, L2_FWIN) == 0);
        for (flaw = 1; flaw <= 3; flaw++) {
            static u8 fr[L2_RWIN], ff[L2_FWIN];
            l2_fill(fr, ff, seed);
            l2_model(fr, ff, flaw, &flawed);
            FT_CHECK(memcmp(ps1ram + L2_REC, fr, L2_RWIN) != 0);
        }
    }
    memcpy(ps1ram + L2_REC, sr, L2_RWIN);
    memcpy(ps1ram + L2_FX, sf, L2_FWIN);
}
