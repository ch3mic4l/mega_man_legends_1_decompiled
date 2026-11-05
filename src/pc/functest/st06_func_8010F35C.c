/* DATA-OK: synthetic record images, a synthetic D_80098844 table and entries, derived by hand from the asm; no game data. */
/* Equivalence test of st06's func_8010F35C (text_8010EE38.c, FUNCTIONAL): the record set-up. Modelled from the asm, in its order:
 * sh 0 at +0x54/+0x58, sw 0 at +0x64, lbu/ori 2/sb +0; jal func_8002F9C4(rec, rec + 3); sw 0x02000200 at +0x158, sw 0x200 at +0x15C,
 * sh 0x5E at +0x32C, sw 0 at +0x330/+0x334/+0x340/+0x344/+0x354, sh 0 at +0x362/+0x360, v = byte 8 of the entry (word D_80098844)[byte +2]
 * << 4 when byte +3 is 0, else << 3; sh v at +0x6E, lhu +0x6E to +0xB0/+0xB2, sw &D_80125240 at +0x78, sb (byte +0xC & 2 ? 4 : & 0x10 ? 3
 * : 1) at +8, sb 0 at +9, sh 0 at +0xA; jal func_800322A8(rec, 0, 0); sh 0x4210 at +0x15E. Both callees are recording doubles (order,
 * arguments, the record at each call), and func_8002F9C4 rewrites +2, +3 and +0xC (all read after it); then the whole 0x400-byte image.
 * Cases: the four mask combinations of byte +0xC, byte +3 zero and non-zero, table and entries in KSEG0 and KSEG1, f02 at both ends,
 * entry bytes up to 0xFF (the << 3 and << 4 results). */
#include "ftcov.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"

void st06__func_8010F35C(StgRec *);
#define REC 0x1a0000u
#define DW 0x00098844u /* the word D_80098844 (main data, in ps1ram) */
#define TB 0x00181000u /* the synthetic table: 256 words */
#define DB 0x00182000u /* the synthetic entries: 256 of 0x10 bytes */

static u8 e02, e03, e0c;
static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    (void)a; (void)b; (void)c;
    if (n == 0 && kind == FTG_F9C4) {
        /* PS1-layout: +2, +3 and +0xC, the fields read after the call */
        r[2] = e02;
        r[3] = e03;
        r[0xC] = e0c;
    }
    return 0;
}

void functest_st06_func_8010F35C(void) {
    static const u8 f02s[] = {0, 1, 0x7f, 0xff};
    static const u8 f03s[] = {1, 0x80, 0xff, 0x33};
    static const u8 e8s[] = {0, 1, 0x10, 0xff};
    static const u8 masks[] = {0x02, 0x10, 0x12, 0x00};
    static const u8 modes[] = {4, 3, 4, 1};
    u8 saved[FTC_SNAP], init[FTC_SNAP], at1[FTC_SNAP], ex[FTC_SNAP];
    static u8 tsave[0x400], dsave[0x1000];
    u8 dwsave[4];
    u8 *r = ps1ram + REC;
    unsigned a, m, z, k, i, n = 0;
    memcpy(saved, r, sizeof saved);
    memcpy(tsave, ps1ram + TB, sizeof tsave);
    memcpy(dsave, ps1ram + DB, sizeof dsave);
    memcpy(dwsave, ps1ram + DW, 4);
    for (a = 0; a < 4; a++) for (m = 0; m < 4; m++) for (z = 0; z < 2; z++) for (k = 0; k < 2; k++) for (i = 0; i < 4; i++, n++) {
        u32 seg = k ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
        u8 f02 = f02s[a], f03 = z ? f03s[(a + i) & 3] : 0, e8 = e8s[i];
        u32 j, v = (u32)e8 << (f03 == 0 ? 4 : 3);
        ftc_fill(ps1ram + DB, 0x1000, n + 7);
        for (j = 0; j < 256; j++) ftc_put32(ps1ram, TB + 4 * j, seg + DB + 0x10 * j);
        ps1ram[DB + 0x10 * f02 + 8] = e8;
        ps1ram[DB + 0x10 * ((f02 + 1) & 0xff) + 8] = (u8)~e8;
        ftc_put32(ps1ram, DW, seg + TB);
        ftc_fill(init, sizeof init, n);
        e02 = f02;
        e03 = f03;
        e0c = (u8)((init[0xC] & ~0x12) | masks[m]);
        init[2] = (u8)~f02;                         /* PS1-layout: func_8002F9C4 stores the values used */
        init[3] = z ? 0 : (u8)(n | 1);
        init[0xC] = (u8)((init[0xC] & ~0x12) | masks[(m + 1) & 3]);
        memcpy(at1, init, sizeof at1);
        ftc_put16(at1, 0x54, 0);
        ftc_put16(at1, 0x58, 0);
        ftc_put32(at1, 0x64, 0);
        at1[0] |= 2;
        memcpy(ex, at1, sizeof ex);
        ex[2] = e02;
        ex[3] = e03;
        ex[0xC] = e0c;
        ftc_put32(ex, 0x158, 0x02000200u);
        ftc_put32(ex, 0x15C, 0x200u);
        ftc_put16(ex, 0x32C, 0x5E);
        ftc_put32(ex, 0x330, 0);
        ftc_put32(ex, 0x334, 0);
        ftc_put32(ex, 0x340, 0);
        ftc_put32(ex, 0x344, 0);
        ftc_put32(ex, 0x354, 0);
        ftc_put16(ex, 0x362, 0);
        ftc_put16(ex, 0x360, 0);
        ftc_put16(ex, 0x6E, v);
        ftc_put16(ex, 0xB0, v);
        ftc_put16(ex, 0xB2, v);
        ftc_put32(ex, 0x78, PS1_A(ps1ram + 0x125240u));               /* &D_80125240 */
        ex[8] = modes[m];
        ex[9] = 0;
        ftc_put16(ex, 0xA, 0);
        memcpy(r, init, sizeof init);
        ftc_begin(REC);
        ftc_effect = effect;
        st06__func_8010F35C((StgRec *)r);
        ftc_end();
        FT_CHECK(ftc_n == 2);
        FT_CHECK(ftc_is(0, FTG_F9C4, ftc_p(REC), ftc_p(REC + 3), 0));
        FT_CHECK(ftc_is(1, FTG_22A8, ftc_p(REC), 0, 0));
        FT_CHECK(memcmp(ftc_log[0].snap, at1, sizeof at1) == 0);
        FT_CHECK(memcmp(ftc_log[1].snap, ex, sizeof ex) == 0);
        ftc_put16(ex, 0x15E, 0x4210u);
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
    }
    memcpy(r, saved, sizeof saved);
    memcpy(ps1ram + TB, tsave, sizeof tsave);
    memcpy(ps1ram + DB, dsave, sizeof dsave);
    memcpy(ps1ram + DW, dwsave, 4);
}
