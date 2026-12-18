/* DATA-OK: synthetic actor images, table bytes and effect records. m7-mainname33 r1: st06 Stg_hopper_bounce_drop, the
 * state 4 path whose three effect position stores lost their `(u16)` casts (formlint PLAIN MATCHES). ASM (state 4, the word
 * +0x35C without mask 0x20000000): when lh +0x34C equals lbu St06_hopper_puff_frames[f0B] and lh +0x37C < 3, up to four times: fx :=
 * Pool_take_small_effect(), NULL ends the loop; fx+0 := 3, fx+2 := 0x83, fx+3 := 0; with j := lbu St06_hopper_puff_points[f0B * 4 + i], the
 * halfwords fx+0x1C := lhu +0x180 + 8j, fx+0x1E := lhu +0x182 + 8j - 0xC * i, fx+0x20 := lhu +0x184 + 8j; after the loop
 * (also after a NULL) f0B := (f0B + 1) & 3. Then always +0x34C := (lhu +0x34C + 1) & 0x3F and f15E := 0x190C. The test
 * plans the allocator calls and checks the whole record window, the effect records and the tables afterwards. Its
 * halfwords use the full 16-bit range (0x8000.. and the borrow of the subtraction), the compare's sign (+0x34C 0xFFFF
 * against a table byte 0xFF) and every NULL position. Mutants killed: an `(u8)` cast, `+ off`, the `& 3` dropped, the
 * NULL check after the stores. The record window, the effect window and both tables are saved and put back. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st06__Stg_hopper_bounce_drop(StgRec *);
extern u8 St06_hopper_puff_frames[], St06_hopper_puff_points[];

#define HD_REC 0x140000u
#define HD_WIN 0x400u /* the record (0x380) and a margin */
#define HD_FX 0x150000u
#define HD_FXSZ 0x40u
#define HD_FXWIN (5 * HD_FXSZ)

static unsigned hd_calls, hd_null_at;

static u16 g16(const u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; }
static void p16(u8 *p, unsigned o, u16 v) { memcpy(p + o, &v, 2); }

static long long hd_debris(int kind, long long a, long long b, long long c) {
    unsigned n = hd_calls++;
    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_31618);
    FT_CHECK(n < 4);
    if (n == hd_null_at || n >= 4) return 0;
    return (long long)(intptr_t)(ps1ram + HD_FX + n * HD_FXSZ);
}

/* the asm on images: rec (0x400 bytes), fx (5 records), the tables t84 (4) and t88 (16) */
static unsigned hd_model(u8 *rec, u8 *fx, const u8 *t84, const u8 *t88) {
    unsigned calls = 0, i;
    if ((s16)g16(rec, 0x34C) == (s16)t84[rec[0xB]] && (s16)g16(rec, 0x37C) < 3) { /* PS1-layout: +0x34C, f0B (+0xB), +0x37C */
        for (i = 0; i < 4; i++) {
            u8 *e;
            unsigned j;
            calls++;
            if (i == hd_null_at) break;
            e = fx + i * HD_FXSZ;
            e[0] = 3; e[2] = 0x83; e[3] = 0; /* PS1-layout: kind, f2, f3 */
            j = t88[rec[0xB] * 4 + i]; /* PS1-layout: f0B */
            p16(e, 0x1C, g16(rec, 0x180 + 8 * j));
            p16(e, 0x1E, (u16)(g16(rec, 0x182 + 8 * j) - 0xC * i));
            p16(e, 0x20, g16(rec, 0x184 + 8 * j));
        }
        rec[0xB] = (u8)((rec[0xB] + 1) & 3); /* PS1-layout: f0B */
    }
    p16(rec, 0x34C, (u16)((g16(rec, 0x34C) + 1) & 0x3F));
    p16(rec, 0x15E, 0x190C);
    return calls;
}

static unsigned hd_rng = 0x2545F491u;
static unsigned hd_next(void) { hd_rng ^= hd_rng << 13; hd_rng ^= hd_rng >> 17; hd_rng ^= hd_rng << 5; return hd_rng; }

void functest_st06_Stg_hopper_bounce_drop(void) {
    static const s16 f37C[] = {0, 2, 3, -1, 0x7FFF, (s16)0x8000};
    u8 saved[HD_WIN], saved_fx[HD_FXWIN], s84[4], s88[16];
    u8 want[HD_WIN], want_fx[HD_FXWIN], t84[4], t88[16];
    FtGenHook *o1 = ft_hook_debris;
    unsigned f0B, k, nul, eq, round, i, loops = 0, hits = 0;
    u8 *rec = ps1ram + HD_REC, *fx = ps1ram + HD_FX;

    memcpy(saved, rec, HD_WIN); memcpy(saved_fx, fx, HD_FXWIN);
    memcpy(s84, St06_hopper_puff_frames, 4); memcpy(s88, St06_hopper_puff_points, 16);
    ft_hook_debris = hd_debris;
    for (f0B = 0; f0B < 4; f0B++)
    for (k = 0; k < sizeof f37C / sizeof f37C[0]; k++)
    for (nul = 0; nul <= 4; nul++)
    for (eq = 0; eq < 4; eq++)
    for (round = 0; round < 3; round++) {
        u32 w35C;
        unsigned calls;
        for (i = 0; i < HD_WIN; i++) rec[i] = (u8)(hd_next() | 1); /* every byte non-zero: a stray clear shows */
        for (i = 0; i < HD_FXWIN; i++) fx[i] = (u8)(hd_next() | 1);
        for (i = 0; i < 4; i++) t84[i] = (u8)hd_next();
        for (i = 0; i < 16; i++) t88[i] = (u8)(hd_next() % 11); /* rows of f180[11]: an index past it is UB in the C (pc-san) */
        rec[0xA] = 4; rec[0xB] = (u8)f0B; /* PS1-layout: state and f0B bytes */
        w35C = hd_next() & ~0x20000000u;
        memcpy(rec + 0x35C, &w35C, 4); /* PS1-layout: the word +0x35C, mask clear */
        p16(rec, 0x37C, (u16)f37C[k]);
        switch (eq) {
        case 0: p16(rec, 0x34C, t84[f0B]); break;                    /* equal */
        case 1: t84[f0B] = 0xFF; p16(rec, 0x34C, 0xFFFF); break;      /* lh -1 against lbu 0xFF: not equal */
        case 2: t84[f0B] = 0xFF; p16(rec, 0x34C, 0x00FF); break;      /* equal at 0xFF */
        default: p16(rec, 0x34C, (u16)(t84[f0B] + 0x100)); break;     /* differs above the byte */
        }
        if (round == 1) for (i = 0; i < 16; i++) p16(rec, 0x180 + 8 * t88[i] + 2, (u16)(0x8000 | hd_next())); /* high vy */
        if (round == 2) for (i = 0; i < 16; i++) p16(rec, 0x180 + 8 * t88[i] + 2, (u16)(hd_next() % 0x30)); /* borrow */
        memcpy(St06_hopper_puff_frames, t84, 4); memcpy(St06_hopper_puff_points, t88, 16);
        memcpy(want, rec, HD_WIN); memcpy(want_fx, fx, HD_FXWIN);
        hd_null_at = nul;
        calls = hd_model(want, want_fx, t84, t88);
        hd_calls = 0;
        st06__Stg_hopper_bounce_drop((StgRec *)rec);
        FT_CHECK(hd_calls == calls);
        FT_CHECK(memcmp(rec, want, HD_WIN) == 0);
        FT_CHECK(memcmp(fx, want_fx, HD_FXWIN) == 0);
        FT_CHECK(memcmp(St06_hopper_puff_frames, t84, 4) == 0 && memcmp(St06_hopper_puff_points, t88, 16) == 0);
        loops++;
        if (calls > 1) hits++;
    }
    FT_CHECK(loops == 4 * 6 * 5 * 4 * 3 && hits > 0);
    ft_hook_debris = o1;
    memcpy(St06_hopper_puff_frames, s84, 4); memcpy(St06_hopper_puff_points, s88, 16);
    memcpy(rec, saved, HD_WIN); memcpy(fx, saved_fx, HD_FXWIN);
}
