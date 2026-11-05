/* DATA-OK: synthetic record images, a synthetic D_80098844 table and entries, derived by hand from the asm; no game data. */
/* Equivalence test of st06's func_80110CFC (text_8010FF90.c, FUNCTIONAL): the record set-up. Modelled from the asm, in its order:
 * sh 0 at +0x54/+0x58, sw 0 at +0x64, lbu/ori 2/sb +0; jal func_8002F9C4(rec, rec + 3); sw 0x02000200 at +0x158, sw 0x200 at +0x15C,
 * sh 0x5E at +0x32C, sw 0 at +0x330/+0x334/+0x340/+0x344/+0x354, sb 0 at +0x36C/+0x36B, sw &D_80125278 + byte +3 * 0x50 at +0x364,
 * sb (byte +0x32E & 1) at +0x36A, v1 = byte 8 of the entry (word D_80098844)[byte +2] << 4, sw &D_8012526C at +0x78, sh v1 at +0x6E/
 * +0xB0/+0xB2, sb (byte +0xC & 0x10 ? 3 : 1) at +8, sb 0 at +9/+0xA/+0xB; jal func_800322A8(rec, 4, 0); sh 0x4210 at +0x15E.
 * Both callees are recording doubles (order, arguments, the record at each call), and func_8002F9C4 rewrites +2, +3, +0xC and +0x32E
 * (all read after it); then the whole 0x400-byte image. Cases: both
 * f0C branches, table and entries in KSEG0 and KSEG1, f02/f03 at both ends, the low bit of +0x32E, entry bytes up to 0xFF. */
#include "ftcov.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"

void st06__func_80110CFC(StgRec *);
#define REC 0x1a0000u
#define DW 0x00098844u /* the word D_80098844 (main data, in ps1ram) */
#define TB 0x00181000u /* the synthetic table: 256 words */
#define DB 0x00182000u /* the synthetic entries: 256 of 0x10 bytes */

static u8 e02, e03, e0c, e32e;
static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    (void)a; (void)b; (void)c;
    if (n == 0 && kind == FTG_F9C4) {
        /* PS1-layout: +2, +3, +0xC and +0x32E, the fields read after the call */
        r[2] = e02;
        r[3] = e03;
        r[0xC] = e0c;
        r[0x32E] = e32e;
    }
    return 0;
}

void functest_st06_func_80110CFC(void) {
    static const u8 f02s[] = {0, 1, 0x7f, 0xff};
    static const u8 f03s[] = {0, 1, 0x33, 0xff};
    static const u8 e8s[] = {0, 1, 0x10, 0xff};
    static const u8 b32e[] = {0, 1, 0xfe, 0xff};
    u8 saved[FTC_SNAP], init[FTC_SNAP], at1[FTC_SNAP], ex[FTC_SNAP];
    static u8 tsave[0x400], dsave[0x1000];
    u8 dwsave[4];
    u8 *r = ps1ram + REC;
    unsigned a, b, k, i, n = 0;
    memcpy(saved, r, sizeof saved);
    memcpy(tsave, ps1ram + TB, sizeof tsave);
    memcpy(dsave, ps1ram + DB, sizeof dsave);
    memcpy(dwsave, ps1ram + DW, 4);
    for (a = 0; a < 4; a++) for (b = 0; b < 2; b++) for (k = 0; k < 2; k++) for (i = 0; i < 4; i++, n++) {
        u32 seg = k ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
        u8 f02 = f02s[a], f03 = f03s[(a + i) & 3], e8 = e8s[i], g = b32e[(i + k) & 3];
        u32 j, v1 = (u32)e8 << 4;
        ftc_fill(ps1ram + DB, 0x1000, n + 3);
        for (j = 0; j < 256; j++) ftc_put32(ps1ram, TB + 4 * j, seg + DB + 0x10 * j);
        ps1ram[DB + 0x10 * f02 + 8] = e8;
        ps1ram[DB + 0x10 * ((f02 + 1) & 0xff) + 8] = (u8)~e8;
        ftc_put32(ps1ram, DW, seg + TB);
        ftc_fill(init, sizeof init, n);
        init[2] = (u8)~f02;                         /* PS1-layout: func_8002F9C4 stores the values used */
        init[3] = (u8)(f03 + 1);
        init[0xC] = (u8)(b ? init[0xC] & ~0x10 : init[0xC] | 0x10);
        init[0x32E] = (u8)~g;
        e02 = f02;
        e03 = f03;
        e0c = (u8)(b ? init[0xC] | 0x10 : init[0xC] & ~0x10);
        e32e = g;
        memcpy(at1, init, sizeof at1);
        ftc_put16(at1, 0x54, 0);
        ftc_put16(at1, 0x58, 0);
        ftc_put32(at1, 0x64, 0);
        at1[0] |= 2;
        memcpy(ex, at1, sizeof ex);
        ex[2] = e02;
        ex[3] = e03;
        ex[0xC] = e0c;
        ex[0x32E] = e32e;
        ftc_put32(ex, 0x158, 0x02000200u);
        ftc_put32(ex, 0x15C, 0x200u);
        ftc_put16(ex, 0x32C, 0x5E);
        ftc_put32(ex, 0x330, 0);
        ftc_put32(ex, 0x334, 0);
        ftc_put32(ex, 0x340, 0);
        ftc_put32(ex, 0x344, 0);
        ftc_put32(ex, 0x354, 0);
        ex[0x36C] = 0;
        ex[0x36B] = 0;
        ftc_put32(ex, 0x364, PS1_A(ps1ram + 0x125278u) + f03 * 0x50u); /* &D_80125278 */
        ex[0x36A] = g & 1;
        ftc_put32(ex, 0x78, PS1_A(ps1ram + 0x12526Cu));               /* &D_8012526C */
        ftc_put16(ex, 0x6E, v1);
        ftc_put16(ex, 0xB0, v1);
        ftc_put16(ex, 0xB2, v1);
        ex[8] = b ? 3 : 1;
        ex[9] = 0;
        ex[0xA] = 0;
        ex[0xB] = 0;
        memcpy(r, init, sizeof init);
        ftc_begin(REC);
        ftc_effect = effect;
        st06__func_80110CFC((StgRec *)r);
        ftc_end();
        FT_CHECK(ftc_n == 2);
        FT_CHECK(ftc_is(0, FTG_F9C4, ftc_p(REC), ftc_p(REC + 3), 0));
        FT_CHECK(ftc_is(1, FTG_22A8, ftc_p(REC), 4, 0));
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
