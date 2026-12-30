/* Test of the PC GTE (`make pc-test`): the register file, every register-access quirk, the FLAG rules, the division
 * and every command psx-spx documents, on hand-derived cases (docs/pc-port/gte.md, "GTE"). No SDL3, no game code.
 *
 * Every expected value is worked out by hand in the comment above its check (the arithmetic of psx-spx's formula on
 * small numbers), never read off a run of the code. The comparison with PCSX-Redux is `make pc-gte` (M6 task 8,
 * part 2). Where psx-spx is silent, the case says [A] (a part 1 assumption, docs/pc-port/gte.md, "GTE": each is now decided
 * there) or [M] (measured on PCSX-Redux).
 *
 * The cases go through include/gte.h's macros (the PC form: calls into src/pc/gte/) wherever a command is executed,
 * and through pc_gte_* for the register file.
 * Prints one summary line; exit 0 if every check passed, 1 otherwise. */
#include "gte.h"
#include "gte_state.h"
#include "runtime.h"
#if __has_include("../features/precise/record.h")
#include "../features/interp/history.h"
#include "../features/precise/record.h"
#include "pc_hooks.h"
#include <time.h>
#endif

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SIGN_BIT (1u << 31)

static int n_checks, n_failed;

static void check_eq(uint32_t got, uint32_t want, const char *what, int line) {
    n_checks++;
    if (got != want) {
        n_failed++;
        fprintf(stderr, "gtetest.c:%d: FAILED: %s = 0x%08X, want 0x%08X\n", line, what, (unsigned)got, (unsigned)want);
    }
}

#define EQ(got, want) check_eq((uint32_t)(got), (uint32_t)(want), #got, __LINE__)
#define D(n) pc_gte_mfc2(n)     /* data register, as MFC2 reads it */
#define C(n) pc_gte_cfc2(n)     /* control register, as CFC2 reads it */
#define SETD(n, v) pc_gte_mtc2((n), (uint32_t)(v))
#define SETC(n, v) pc_gte_ctc2((n), (uint32_t)(v))

/* data / control register numbers used below */
enum { VZ0 = 1, VZ1 = 3, VZ2 = 5, RGBC = 6, OTZ = 7, IR0 = 8, IR1 = 9, IR2 = 10, IR3 = 11, SXY0 = 12, SXY1 = 13, SXY2 = 14, SXYP = 15, SZ0 = 16,
       SZ1 = 17, SZ2 = 18, SZ3 = 19, RGB0 = 20, RGB1 = 21, RGB2 = 22, RES1 = 23, MAC0 = 24, MAC1 = 25, MAC2 = 26,
       MAC3 = 27, IRGB = 28, ORGB = 29, LZCS = 30, LZCR = 31 };
enum { RT = 0, TRX = 5, TRY = 6, TRZ = 7, LLM = 8, RBK = 13, GBK = 14, BBK = 15, LCM = 16, RFC = 21, GFC = 22, BFC = 23,
       OFX = 24, OFY = 25, HREG = 26, DQA = 27, DQB = 28, ZSF3 = 29, ZSF4 = 30, FLAG = 31 };

/* ---- helpers ------------------------------------------------------------------------------------------------- */

static uint32_t pair(int lo, int hi) { return ((uint32_t)hi << 16) | ((uint32_t)lo & 0xFFFFu); }

/* a matrix from nine s16 elements, row-major, into the control registers at `base` (two per register, M11 low) */
static void set_matrix(int base, const int m[9]) {
    SETC(base + 0, pair(m[0], m[1]));
    SETC(base + 1, pair(m[2], m[3]));
    SETC(base + 2, pair(m[4], m[5]));
    SETC(base + 3, pair(m[6], m[7]));
    SETC(base + 4, (uint32_t)m[8]);
}

static void set_scaled_identity(int base, int s) {
    const int m[9] = {s, 0, 0, 0, s, 0, 0, 0, s};
    set_matrix(base, m);
}

static void set_vec(int i, int x, int y, int z) {      /* V0..V2 */
    SETD(2 * i, pair(x, y));
    SETD(2 * i + 1, (uint32_t)z);
}

static void set_ir(int a, int b, int c) {
    SETD(IR1, (uint32_t)a);
    SETD(IR2, (uint32_t)b);
    SETD(IR3, (uint32_t)c);
}

static void set3(int first, uint32_t a, uint32_t b, uint32_t c, int ctrl) {
    for (int i = 0; i < 3; i++) {
        uint32_t v = i == 0 ? a : (i == 1 ? b : c);
        if (ctrl)
            SETC(first + i, v);
        else
            SETD(first + i, v);
    }
}

/* ---- registers: MTC2 / MFC2 ---------------------------------------------------------------------------------- */

static void test_sign_extension(void) {
    pc_gte_reset();
    /* psx-spx "GTE Saturation": writing 12008900h to a 16-bit register stores FFFF8900h (low half 8900h, bit 15 set),
     * no saturation and no FLAG bit */
    SETD(1, 0x12008900);
    EQ(D(1), 0xFFFF8900);
    EQ(C(FLAG), 0);
    SETD(1, 0x00007FFF);                        /* bit 15 clear: positive */
    EQ(D(1), 0x00007FFF);
    SETD(3, 0x00018000);                        /* VZ1: low half 8000h -> FFFF8000h */
    EQ(D(3), 0xFFFF8000);
    SETD(5, 0xFFFFFFFF);                        /* VZ2: low half FFFFh -> -1 */
    EQ(D(5), 0xFFFFFFFF);
    SETD(IR0, 0x00019000);                      /* IR0..IR3 are 16-bit signed too */
    EQ(D(IR0), 0xFFFF9000);
    SETD(IR1, 0x7FFF);
    SETD(IR2, 0x8000);
    SETD(IR3, 0x00010001);
    EQ(D(IR1), 0x00007FFF);
    EQ(D(IR2), 0xFFFF8000);
    EQ(D(IR3), 0x00000001);
    /* VXYn: two packed halves, read back as written (psx-spx "16bit Vectors") */
    SETD(0, (SIGN_BIT | 0x00017FFF));
    EQ(D(0), (SIGN_BIT | 0x00017FFF));
    /* SZ0..SZ3 are unsigned 16-bit: zero-extended (psx-spx "Screen XYZ Coordinate FIFOs") */
    SETD(SZ0, 0xFFFF1234);
    EQ(D(SZ0), 0x00001234);
    SETD(SZ3, 0x0001FFFF);
    EQ(D(SZ3), 0x0000FFFF);
    SETD(SZ1, 0x8000);                          /* not sign-extended */
    EQ(D(SZ1), 0x00008000);
    /* OTZ: psx-spx marks it "R" ("OTZ=Result, R"), but PCSX-Redux accepts MTC2 to it (measured by pc-gte, docs/pc-port/gte.md "GTE",
     * "Measured against PCSX-Redux"): the low 16 bits, zero-extended like the SZ registers. */
    SETD(OTZ, 0x12345678);
    EQ(D(OTZ), 0x00005678);
    SETD(OTZ, 0xFFFF8001);
    EQ(D(OTZ), 0x00008001);
    /* the 32-bit registers keep all 32 bits: RGBC, RGB0..2, RES1, MAC0..MAC3, LZCS */
    SETD(RGBC, 0xA1B2C3D4);
    EQ(D(RGBC), 0xA1B2C3D4);
    SETD(RGB0, 0x01020304);
    SETD(RGB1, 0x05060708);
    SETD(RGB2, 0x090A0B0C);
    EQ(D(RGB0), 0x01020304);
    EQ(D(RGB1), 0x05060708);
    EQ(D(RGB2), 0x090A0B0C);
    SETD(MAC0, SIGN_BIT);
    SETD(MAC3, 0xDEADBEEF);
    EQ(D(MAC0), SIGN_BIT);
    EQ(D(MAC3), 0xDEADBEEF);
    /* RES1 is read/write and has neither a mirror nor a move-on-write: RGB2 does not change, nothing shifts */
    SETD(RES1, 0xCAFEF00D);
    EQ(D(RES1), 0xCAFEF00D);
    EQ(D(RGB2), 0x090A0B0C);
    EQ(D(RGB1), 0x05060708);
}

static void test_sxyp(void) {
    pc_gte_reset();
    SETD(SXY0, 1);
    SETD(SXY1, 2);
    SETD(SXY2, 3);
    EQ(D(SXYP), 3);                             /* SXYP is a mirror of SXY2 */
    SETD(SXYP, 4);                              /* a write moves SXY2/SXY1 to SXY1/SXY0 */
    EQ(D(SXY0), 2);
    EQ(D(SXY1), 3);
    EQ(D(SXY2), 4);
    EQ(D(SXYP), 4);
    SETD(SXY2, 9);                              /* a write to SXY2 itself moves nothing */
    EQ(D(SXY0), 2);
    EQ(D(SXY1), 3);
    EQ(D(SXYP), 9);
    SETD(SXY0, (SIGN_BIT | 0x00007FFF));                     /* all three keep both halves */
    EQ(D(SXY0), (SIGN_BIT | 0x00007FFF));
    EQ(D(SXY1), 3);
    SETD(SXYP, 0xFFFF0000);
    EQ(D(SXY0), 3);
    EQ(D(SXY1), 9);
    EQ(D(SXY2), 0xFFFF0000);
}

static void test_irgb_orgb(void) {
    pc_gte_reset();
    /* IRGB 7FFFh: R = G = B = 1Fh, each x 80h in IR1..IR3: 1Fh * 80h = 0F80h (psx-spx "cop2r28 - IRGB") */
    SETD(IRGB, 0x7FFF);
    EQ(D(IR1), 0x0F80);
    EQ(D(IR2), 0x0F80);
    EQ(D(IR3), 0x0F80);
    EQ(D(ORGB), 0x7FFF);                        /* 0F80h / 80h = 1Fh in every field */
    EQ(D(IRGB), 0x7FFF);                        /* IRGB reads as the mirror of ORGB */
    /* IRGB 8421h: bit 15 is not used; bits 0-4 = 00001b, 5-9 = (8421h >> 5) & 1Fh = 421h & 1Fh = 1,
     * 10-14 = (8421h >> 10) & 1Fh = 21h & 1Fh = 1: IR1 = IR2 = IR3 = 1 * 80h */
    SETD(IRGB, 0xFFFF8421);
    EQ(D(IR1), 0x80);
    EQ(D(IR2), 0x80);
    EQ(D(IR3), 0x80);
    EQ(D(ORGB), (1 << 10) | (1 << 5) | 1);
    /* ORGB from the IR registers: IR1 = -5 -> -5 >> 7 = -1 -> saturated to 0; IR2 = 7FFFh -> FFh -> 1Fh;
     * IR3 = 0100h -> 2. ORGB = 2 << 10 | 1Fh << 5 | 0 = 0800h + 03E0h = 0BE0h. No FLAG bit (psx-spx: "no overflow or
     * saturation flags are set") */
    set_ir(-5, 0x7FFF, 0x0100);
    EQ(D(ORGB), 0x0BE0);
    EQ(C(FLAG), 0);
    /* 1000h..7FFFh / 80h saturate to 1Fh: 1000h >> 7 = 20h -> 1Fh; 0F80h >> 7 = 1Fh exactly */
    set_ir(0x1000, 0x0F80, 0x0F7F);             /* 0F7Fh >> 7 = 1Eh */
    EQ(D(ORGB), (0x1E << 10) | (0x1F << 5) | 0x1F);
    /* ORGB is read-only: a write changes nothing */
    SETD(ORGB, 0x1234);
    EQ(D(ORGB), (0x1E << 10) | (0x1F << 5) | 0x1F);
    EQ(D(IR1), 0x1000);
}

static void test_lzcs_lzcr(void) {
    pc_gte_reset();
    /* LZCR = leading zeroes of a positive LZCS, leading ones of a negative one; 1..32 (psx-spx "cop2r31 - LZCR") */
    static const struct { uint32_t lzcs, lzcr; } t[] = {
        {0x00000000, 32},       /* 32 zeroes */
        {0x00000001, 31},       /* bits 31..1 are zero */
        {0x00FF0000, 8},        /* the top byte is 00h */
        {0x7FFFFFFF, 1},        /* bit 31 only */
        {0xFFFFFFFF, 32},       /* 32 ones */
        {0xFFFFFFFE, 31},       /* bits 31..1 are one */
        {SIGN_BIT, 1},        /* bit 31 is one, bit 30 is zero */
        {0xC0000000, 2},        /* two ones */
        {0xFFFF0000, 16},       /* sixteen ones */
        {0xFFF00000, 12},
        {0x000FFFFF, 12},       /* twelve zeroes */
    };
    for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++) {
        SETD(LZCS, t[i].lzcs);
        EQ(D(LZCS), t[i].lzcs);
        check_eq(D(LZCR), t[i].lzcr, "LZCR", __LINE__);
    }
    SETD(LZCS, 0x0000FFFF);
    SETD(LZCR, 5);                              /* read-only */
    EQ(D(LZCR), 16);
    /* LZCR is a stored register, computed when LZCS is written: after a reset (LZCS = 0) it is 0 until the first write
     * (measured on PCSX-Redux; psx-spx is silent on the power-on state). Writing LZCS = 0 then gives 32. */
    pc_gte_reset();
    EQ(D(LZCS), 0);
    EQ(D(LZCR), 0);
    SETD(LZCS, 0);
    EQ(D(LZCR), 32);
}

/* ---- registers: CTC2 / CFC2 ---------------------------------------------------------------------------------- */

static void test_control_registers(void) {
    pc_gte_reset();
    /* the last matrix element of each matrix is a 16-bit register: read back sign-extended; the packed words are not */
    SETC(4, 0x12348000);
    EQ(C(4), 0xFFFF8000);                       /* RT33 */
    SETC(12, 0x00007FFF);
    EQ(C(12), 0x00007FFF);                      /* L33 */
    SETC(20, 0xFFFF0001);
    EQ(C(20), 0x00000001);                      /* LB3 */
    SETC(0, (SIGN_BIT | 0x00017FFF));
    EQ(C(0), (SIGN_BIT | 0x00017FFF));                       /* RT11 | RT12 */
    SETC(19, 0xFFFF8000);
    EQ(C(19), 0xFFFF8000);
    /* TR, BK, FC, OFX, OFY, DQB: all 32 bits come back as written (psx-spx "GTE Control Register Summary") */
    for (int r = TRX; r <= TRZ; r++) {
        SETC(r, (SIGN_BIT | 0x00000001u) + (uint32_t)r);
        EQ(C(r), (SIGN_BIT | 0x00000001u) + (uint32_t)r);
    }
    SETC(RBK, 0xFFFFFFFF);
    SETC(GBK, 0x7FFFFFFF);
    SETC(BFC, SIGN_BIT);
    SETC(OFX, 0x00A00000);
    SETC(OFY, 0xFF780000);
    SETC(DQB, 0x01000000);
    EQ(C(RBK), 0xFFFFFFFF);
    EQ(C(GBK), 0x7FFFFFFF);
    EQ(C(BFC), SIGN_BIT);
    EQ(C(OFX), 0x00A00000);
    EQ(C(OFY), 0xFF780000);
    EQ(C(DQB), 0x01000000);
    /* H (cnt26): psx-spx "BUG: ... values +8000h..+FFFFh are returned as FFFF8000h..FFFFFFFFh" */
    SETC(HREG, 0x0000F000);
    EQ(C(HREG), 0xFFFFF000);
    SETC(HREG, 0x00007FFF);
    EQ(C(HREG), 0x00007FFF);
    /* DQA, ZSF3, ZSF4: 16-bit, sign-expanded on read */
    SETC(DQA, 0x00018000);
    EQ(C(DQA), 0xFFFF8000);
    SETC(ZSF3, 0x00000555);
    SETC(ZSF4, 0xABCD9400);
    EQ(C(ZSF3), 0x00000555);
    EQ(C(ZSF4), 0xFFFF9400);
}

static void test_flag_register(void) {
    pc_gte_reset();
    /* writes are masked to 7FFFF000h (bits 30..12 are read/write, 0..11 and 31 not), bit 31 recomputed as the OR of
     * bits 30..23 and 18..13 (psx-spx "GTE Saturation") */
    SETC(FLAG, 0xFFFFFFFF);
    EQ(C(FLAG), 0xFFFFF000);                    /* 7FFFF000h | bit 31 */
    SETC(FLAG, (SIGN_BIT | 0x00000FFF));                     /* only bit 31 and bits 0..11: nothing is left */
    EQ(C(FLAG), 0);
    SETC(FLAG, 0x00001000);                     /* bit 12 (IR0) is not in the OR set */
    EQ(C(FLAG), 0x00001000);
    SETC(FLAG, 0x00002000);                     /* bit 13 (SY2) is */
    EQ(C(FLAG), (SIGN_BIT | 0x00002000));
    SETC(FLAG, 0x00040000);                     /* bit 18 (SZ3/OTZ) is */
    EQ(C(FLAG), (SIGN_BIT | 0x00040000));
    SETC(FLAG, 0x00080000);                     /* bits 19..22 (colour FIFO B, G, R; IR3) are not */
    EQ(C(FLAG), 0x00080000);
    SETC(FLAG, 0x00400000);
    EQ(C(FLAG), 0x00400000);
    SETC(FLAG, 0x00800000);                     /* bit 23 (IR2) is */
    EQ(C(FLAG), (SIGN_BIT | 0x00800000));
    SETC(FLAG, 0x40000000);                     /* bit 30 (MAC1 positive) is */
    EQ(C(FLAG), 0xC0000000);
    SETC(FLAG, 0x00000000);
    /* a command resets FLAG at its start: NCLIP of an all-zero FIFO sets nothing */
    SETC(FLAG, 0x7FFFF000);
    gte_nclip();
    EQ(C(FLAG), 0);
}

static void test_memory_forms(void) {
    pc_gte_reset();
    /* the source words sit in ps1ram, where the game's data lives (this also makes the link pull in the arena) */
    static const uint8_t src[8] = {0x78, 0x56, 0x34, 0x12, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t *buf = ps1ram + 0x1000;
    memcpy(buf, src, sizeof src);
    static const struct {
        unsigned reg;
        uint32_t expected;
    } halfword_regs[] = {
        {VZ0, 0xFFFF8900}, {VZ1, 0xFFFF8900}, {VZ2, 0xFFFF8900},
        {IR0, 0xFFFF8900}, {IR1, 0xFFFF8900}, {IR2, 0xFFFF8900}, {IR3, 0xFFFF8900},
        {OTZ, 0x8900}, {SZ0, 0x8900}, {SZ1, 0x8900}, {SZ2, 0x8900}, {SZ3, 0x8900},
    };
    const uint8_t with_pad[] = {0x00, 0x89, 0xA5, 0x5A};
    const uint8_t without_pad[] = {0x00, 0x89};
    for (unsigned i = 0; i < sizeof halfword_regs / sizeof *halfword_regs; ++i) {
        unsigned reg = halfword_regs[i].reg;

        gte_lwc2(reg, with_pad, 0);
        EQ(D(reg), halfword_regs[i].expected);
        SETD(reg, 0);
        /* A four-byte read here crosses into an ASan stack redzone. */
        gte_lwc2(reg, without_pad, 0);
        EQ(D(reg), halfword_regs[i].expected);
    }
    gte_lwc2(RGBC, buf, 0);                     /* 12345678h */
    EQ(D(RGBC), 0x12345678);
    gte_lwc2(SXYP, buf, 4);                     /* LWC2 of SXYP pushes like MTC2 [A] */
    EQ(D(SXY2), 0xFFFFFFFF);
    EQ(D(SXY1), 0);
    /* SWC2: MFC2's value, little-endian */
    uint8_t out[12];
    memset(out, 0xEE, sizeof out);
    gte_swc2(RGBC, out, 0);
    EQ(out[0], 0x78);
    EQ(out[1], 0x56);
    EQ(out[2], 0x34);
    EQ(out[3], 0x12);
    SETD(IRGB, 0x7FFF);
    gte_swc2(ORGB, out, 4);                     /* 0x00007FFF */
    EQ(out[4], 0xFF);
    EQ(out[5], 0x7F);
    EQ(out[6], 0);
    EQ(out[7], 0);
    gte_swc2(SXYP, out, 8);                     /* SXYP reads SXY2 */
    EQ(out[8], 0xFF);
    EQ(out[11], 0xFF);
    /* the macro forms of the register moves */
    gte_mtc2(IR1, 0x00018000);
    EQ(gte_mfc2(IR1), 0xFFFF8000);
    gte_ctc2(HREG, 0xF000);
    EQ(gte_cfc2(HREG), 0xFFFFF000);
    EQ(gte_mfc2_nd(IR1), 0xFFFF8000);
    EQ(gte_cfc2_nd(HREG), 0xFFFFF000);
}

static void test_raw_state(void) {
    /* the vector harness's view: get_regs reads each register as MFC2 / CFC2 would; set_regs writes them back without
     * side effects (no SXYP push, no IRGB write into IR1..3, FLAG bit 31 recomputed) */
    pc_gte_reset();
    SETD(0, 0x00020001);
    SETD(1, 0x8000);
    SETD(SXY0, 10);
    SETD(SXY1, 20);
    SETD(SXY2, 30);
    SETD(IR1, 0x0F80);
    SETD(LZCS, 0x0000FFFF);
    SETC(HREG, 0xFFFF);
    SETC(FLAG, 0x00800000);
    uint32_t a[64], b[64];
    pc_gte_get_regs(a);
    EQ(a[1], 0xFFFF8000);
    EQ(a[SXYP], 30);                            /* SXYP reads as SXY2 */
    EQ(a[ORGB], 0x001F);                        /* IR1 = 0F80h -> 1Fh in the red field only (IR2, IR3 are 0) */
    EQ(a[IRGB], 0x001F);
    EQ(a[LZCR], 16);
    EQ(a[32 + HREG], 0xFFFFFFFF);
    EQ(a[32 + FLAG], (SIGN_BIT | 0x00800000));
    pc_gte_reset();
    a[SXYP] = 0x1234;                           /* ignored: no push */
    a[IRGB] = 0x7FFF;                           /* ignored: IR1..3 come from their own slots */
    a[ORGB] = 0x5555;
    a[LZCR] = 3;
    a[OTZ] = 0x0A0B;
    a[32 + FLAG] = 0x00800000;                  /* bit 31 clear: set_regs recomputes it */
    pc_gte_set_regs(a);
    pc_gte_get_regs(b);
    EQ(b[SXY0], 10);
    EQ(b[SXY1], 20);
    EQ(b[SXY2], 30);
    EQ(b[SXYP], 30);
    EQ(b[IR1], 0x0F80);
    EQ(b[IR2], 0);
    EQ(b[ORGB], 0x001F);
    EQ(b[LZCR], 16);
    EQ(b[OTZ], 0x0A0B);
    EQ(b[32 + HREG], 0xFFFFFFFF);
    EQ(b[32 + FLAG], (SIGN_BIT | 0x00800000));
    int same = 1;
    for (int i = 0; i < 64; i++)
        same &= (i == SXYP || i == IRGB || i == ORGB || i == LZCR || i == 32 + FLAG) ? 1 : a[i] == b[i];
    EQ(same, 1);
}

/* ---- the division -------------------------------------------------------------------------------------------- */

static void test_unr_table(void) {
    const uint8_t *t = pc_gte_unr_table();
    /* psx-spx: unr_table[i] = max(0, (40000h / (i + 100h) + 1) / 2 - 101h), 257 entries, i = 0..100h.
     * i = 0:     40000h / 100h = 400h;      (400h + 1) / 2 = 200h;                200h - 101h = FFh
     * i = 1:     40000h / 101h = 3FCh;      (3FCh + 1) / 2 = 1FEh;                1FEh - 101h = FDh
     * i = 80h:   40000h / 180h = 2AAh;      (2AAh + 1) / 2 = 155h;                155h - 101h = 54h
     * i = C0h:   40000h / 1C0h = 249h;      (249h + 1) / 2 = 125h;                125h - 101h = 24h
     * i = FEh:   40000h / 1FEh = 202h;      (202h + 1) / 2 = 101h;                101h - 101h = 0
     * i = FFh:   40000h / 1FFh = 201h;      (201h + 1) / 2 = 101h;                0
     * i = 100h:  40000h / 200h = 200h;      (200h + 1) / 2 = 100h;                100h - 101h < 0 -> 0 (max) */
    EQ(t[0x00], 0xFF);
    EQ(t[0x01], 0xFD);
    EQ(t[0x80], 0x54);
    EQ(t[0xC0], 0x24);
    EQ(t[0xFE], 0x00);
    EQ(t[0xFF], 0x00);
    EQ(t[0x100], 0x00);
    /* checked against psx-spx's printed table: every 16th entry as the page lists it, and the sum and the 32-bit
     * FNV-1a hash of all 257 entries (computed from the printed table, not from this generator) */
    static const uint8_t every16[17] = {0xFF, 0xE1, 0xC6, 0xAE, 0x99, 0x85, 0x73, 0x63, 0x54,
                                        0x47, 0x3A, 0x2E, 0x24, 0x19, 0x10, 0x07, 0x00};
    for (int i = 0; i <= 16; i++)
        check_eq(t[i * 16], every16[i], "unr_table[16 * i]", __LINE__);
    uint32_t sum = 0, fnv = 0x811C9DC5u;
    int monotone = 1;
    for (int i = 0; i <= 0x100; i++) {
        sum += t[i];
        fnv = (fnv ^ t[i]) * 0x01000193u;
        if (i > 0 && t[i] > t[i - 1])
            monotone = 0;
    }
    EQ(sum, 25186);
    EQ(fnv, 0xD73341FF);
    EQ(monotone, 1);                            /* a reciprocal estimate never rises */
}

static void test_division(void) {
    int ovf;
    /* H = 400h, SZ3 = 100h: H >= 2 * SZ3 is false for 200h but true for 400h > 200h: overflow, n = 1FFFFh */
    EQ(pc_gte_divide(0x400, 0x100, &ovf), 0x1FFFF);
    EQ(ovf, 1);
    EQ(pc_gte_divide(0x200, 0x100, &ovf), 0x1FFFF);     /* H = 2 * SZ3 (SZ3 = H/2): overflow, "H < SZ3*2" is false */
    EQ(ovf, 1);
    EQ(pc_gte_divide(0x400, 0x000, &ovf), 0x1FFFF);     /* SZ3 = 0 */
    EQ(ovf, 1);
    EQ(pc_gte_divide(0x000, 0x000, &ovf), 0x1FFFF);
    EQ(ovf, 1);
    /* H = 100h, SZ3 = 100h. z = clz16(100h) = 7; n = 100h << 7 = 8000h; d = 100h << 7 = 8000h;
     * u = unr[(8000h - 7FC0h) >> 7] + 101h = unr[0] + 101h = FFh + 101h = 200h;
     * d = (2000080h - 8000h * 200h) >> 8 = (2000080h - 1000000h) >> 8 = 1000080h >> 8 = 10000h;
     * d = (80h + 10000h * 200h) >> 8 = 2000080h >> 8 = 20000h;
     * n = (8000h * 20000h + 8000h) >> 16 = 100008000h >> 16 = 10000h. Exact: ((100h*20000h/100h)+1)/2 = 10000h. */
    EQ(pc_gte_divide(0x100, 0x100, &ovf), 0x10000);
    EQ(ovf, 0);
    /* H = 1000h, SZ3 = 4000h: z = 1; n = 2000h; d = 8000h; u, d as above (d = 20000h at the end):
     * n = (2000h * 20000h + 8000h) >> 16 = 40008000h >> 16 = 4000h. Exact: (1000h * 20000h / 4000h + 1) / 2 = 4000h. */
    EQ(pc_gte_divide(0x1000, 0x4000, &ovf), 0x4000);
    EQ(ovf, 0);
    /* H = 1000h, SZ3 = C000h: z = 0; n = 1000h; d = C000h; idx = (C000h - 7FC0h) >> 7 = 4040h >> 7 = 80h;
     * u = unr[80h] + 101h = 54h + 101h = 155h;
     * d = (2000080h - C000h * 155h) >> 8: C000h * 155h = 49152 * 341 = 16760832 = FFC000h; 2000080h - FFC000h = 1004080h;
     *     >> 8 = 10040h;
     * d = (80h + 10040h * 155h) >> 8: 10040h * 155h = 65600 * 341 = 22369600; + 128 = 22369728; >> 8 = 87381 = 15555h;
     * n = (1000h * 15555h + 8000h) >> 16 = 1555D000h >> 16 = 1555h. */
    EQ(pc_gte_divide(0x1000, 0xC000, &ovf), 0x1555);
    EQ(ovf, 0);
    /* H = 400h, SZ3 = 700h: z = 5; n = 8000h; d = E000h; idx = (E000h - 7FC0h) >> 7 = 6040h >> 7 = C0h;
     * u = unr[C0h] + 101h = 24h + 101h = 125h = 293;
     * d = (2000080h - E000h * 125h) >> 8: 57344 * 293 = 16801792; 33554560 - 16801792 = 16752768; >> 8 = 65440 = FFA0h;
     * d = (80h + FFA0h * 125h) >> 8: 65440 * 293 = 19173920; + 128 = 19174048; >> 8 = 74898 = 12492h;
     * n = (8000h * 12492h + 8000h) >> 16 = (74898 + 1) * 8000h >> 16 = 74899 / 2 = 37449 = 9249h. */
    EQ(pc_gte_divide(0x400, 0x700, &ovf), 0x9249);
    EQ(ovf, 0);
    /* H = 400h, SZ3 = 201h (H < 2 * SZ3 = 402h): z = 6; n = 400h << 6 = 10000h; d = 201h << 6 = 8040h;
     * idx = (8040h - 7FC0h) >> 7 = 80h >> 7 = 1; u = unr[1] + 101h = FDh + 101h = 1FEh = 510;
     * d = (2000080h - 8040h * 1FEh) >> 8: 32832 * 510 = 16744320; 33554560 - 16744320 = 16810240; >> 8 = 65665 = 10081h;
     * d = (80h + 10081h * 1FEh) >> 8: 65665 * 510 = 33489150; + 128 = 33489278; >> 8 = 130817 = 1FF01h;
     * n = (10000h * 1FF01h + 8000h) >> 16 = 1FF01h. The exact quotient is ((400h*20000h/201h)+1)/2 = 1FF00h: the
     * hardware's estimate is one above it (psx-spx "GTE Division Inaccuracy"). */
    EQ(pc_gte_divide(0x400, 0x201, &ovf), 0x1FF01);
    EQ(ovf, 0);
    /* H = F000h is unsigned in the division (the sign-extension is only on the register read): SZ3 = 8000h:
     * z = 0; n = F000h; d = 8000h, u = 200h, d = 10000h, then 20000h; n = (F000h * 20000h + 8000h) >> 16 = 1E000h. */
    EQ(pc_gte_divide(0xF000, 0x8000, &ovf), 0x1E000);
    EQ(ovf, 0);
    /* psx-spx: FE3Fh / 7F20h gives the estimate 20000h, saturated to 1FFFFh without the overflow flag. By hand:
     * z = 1; n = FE3Fh << 1 = 1FC7Eh; d = FE40h; idx = (FE40h - 7FC0h) >> 7 = 7E80h >> 7 = FDh; unr[FDh] = 01h (the
     * entry "01h" of the last row of the table), u = 102h = 258;
     * d = (2000080h - FE40h * 102h) >> 8: 65088 * 258 = 16792704; 33554560 - 16792704 = 16761856; >> 8 = 65476 = FFC4h;
     * d = (80h + FFC4h * 102h) >> 8: 65476 * 258 = 16892808; + 128 = 16892936; >> 8 = 65988 = 101C4h;
     * n = (1FC7Eh * 101C4h + 8000h) >> 16 = 8589954680 >> 16 = 131072 = 20000h -> min(1FFFFh) = 1FFFFh. */
    EQ(pc_gte_divide(0xFE3F, 0x7F20, &ovf), 0x1FFFF);
    EQ(ovf, 0);
}

/* ---- RTPS / RTPT --------------------------------------------------------------------------------------------- */

static void rtps_setup(void) {
    pc_gte_reset();
    set_scaled_identity(RT, 0x1000);            /* RT = 1.0 * I (1,3,12 fixed point) */
    /* the registers through the macro forms and from memory: V0 = (10h, 20h, 400h) */
    gte_ctc2(TRX, 0x100);
    gte_ctc2(TRY, 0xFFFFFE00);                  /* -200h */
    gte_ctc2(TRZ, 0x300);
    gte_ctc2(HREG, 0x400);
    gte_ctc2(OFX, 0x00A00000);                  /* 160.0 in 16.16 */
    gte_ctc2(OFY, 0x00780000);                  /* 120.0 */
    gte_ctc2(DQA, 0x200);
    gte_ctc2(DQB, (0xFFu << 24));                  /* -1000000h */
    uint32_t v0[2] = {0x00200010, 0x400};       /* VXY0 = (x 10h, y 20h), VZ0 = 400h */
    gte_lwc2(0, v0, 0);
    gte_lwc2(1, v0, 4);
    SETD(SXY0, 0x11);                           /* FIFOs with known contents, to see them move */
    SETD(SXY1, 0x22);
    SETD(SXY2, 0x33);
    SETD(SZ0, 1);
    SETD(SZ1, 2);
    SETD(SZ2, 3);
    SETD(SZ3, 4);
}

static void test_rtps(void) {
    /* sf = 1: MAC1 = (TRX*1000h + 1000h*10h) >> 12 = TRX + 10h = 100h + 10h = 110h
     *         MAC2 = TRY + 20h = -200h + 20h = -1E0h (FFFFFE20h)
     *         MAC3 = TRZ + 400h = 300h + 400h = 700h.   IR1..3 = MAC1..3, SZ3 = MAC3 = 700h.
     * n = ((H*20000h/SZ3)+1)/2 = 9249h = 37449 (the hand division above).
     * SX2: MAC0 = n * IR1 + OFX = 37449 * 272 + A00000h = 10186128 + 10485760 = 20671888; / 10000h = 315.4 -> 13Bh.
     * SY2: MAC0 = n * IR2 + OFY = 37449 * -480 + 780000h = -17975520 + 7864320 = -10111200; SAR 16 = -155 (floor of
     *      -154.28; [A] psx-spx writes "/", this takes the shift: SXY2 = FF65h in the high half).
     * IR0: MAC0 = n * DQA + DQB = 37449 * 200h - 1000000h = 19173888 - 16777216 = 2396672 = 249200h; / 1000h = 249h.
     * FIFO: SXY0 = old SXY1 = 22h, SXY1 = old SXY2 = 33h; SZ0..SZ2 = old SZ1..SZ3 = 2, 3, 4. FLAG = 0. */
    rtps_setup();
    gte_rtps();
    EQ(D(MAC1), 0x110);
    EQ(D(MAC2), 0xFFFFFE20);
    EQ(D(MAC3), 0x700);
    EQ(D(IR1), 0x110);
    EQ(D(IR2), 0xFFFFFE20);
    EQ(D(IR3), 0x700);
    EQ(D(SZ3), 0x700);
    EQ(D(SXY2), 0xFF65013B);
    EQ(D(SXYP), 0xFF65013B);
    EQ(D(MAC0), 0x249200);
    EQ(D(IR0), 0x249);
    EQ(D(SXY0), 0x22);
    EQ(D(SXY1), 0x33);
    EQ(D(SZ0), 2);
    EQ(D(SZ1), 3);
    EQ(D(SZ2), 4);
    EQ(C(FLAG), 0);
    /* the fake command number (bits 20-24) is ignored by the hardware: RTPS with fake = 1Fh is the same command */
    uint32_t a[64], b[64];
    pc_gte_get_regs(a);
    rtps_setup();
    gte_cmd(GTE_IMM(0x1F, 0x01, 1, 0, 0, 0, 0));
    pc_gte_get_regs(b);
    EQ(memcmp(a, b, sizeof a), 0);

    /* sf = 0: MAC1 = TRX*1000h + 1000h*10h = 100000h + 10000h = 110000h; MAC2 = -200000h + 20000h = -1E0000h
     * (FFE20000h); MAC3 = 300000h + 400000h = 700000h. IR1 = 110000h -> 7FFFh (FLAG.24); IR2 -> -8000h (FLAG.23);
     * IR3 -> 7FFFh but FLAG.22 only if MAC3 SAR 12 = 700h leaves -8000h..7FFFh: it does not (psx-spx "GTE Coordinate
     * Calculation Commands": "only if MAC3 SAR 12 exceeds"). SZ3 = MAC3 SAR 12 = 700h, n = 9249h as before.
     * SX2: MAC0 = 37449 * 7FFFh + A00000h = 1227091383 + 10485760 = 1237577143; >> 16 = 18883 -> saturated 3FFh (FLAG.14).
     * SY2: MAC0 = 37449 * -8000h + 780000h = -1227128832 + 7864320 = -1219264512; >> 16 = -18605 -> -400h (FLAG.13).
     * IR0 = 249h as before. FLAG = bits 24, 23, 14, 13 + bit 31 = 81806000h. */
    rtps_setup();
    gte_cmd(GTE_IMM(0x01, 0x01, 0, 0, 0, 0, 0));
    EQ(D(MAC1), 0x110000);
    EQ(D(MAC2), 0xFFE20000);
    EQ(D(MAC3), 0x700000);
    EQ(D(IR1), 0x7FFF);
    EQ(D(IR2), 0xFFFF8000);
    EQ(D(IR3), 0x7FFF);
    EQ(D(SZ3), 0x700);
    EQ(D(SXY2), 0xFC0003FF);
    EQ(D(IR0), 0x249);
    EQ(C(FLAG), 0x81806000);
}

static void test_rtps_flags(void) {
    /* division overflow: TR = (0, 0, 100h), V0 = 0, H = 400h: SZ3 = 100h, H >= 2 * SZ3: n = 1FFFFh, FLAG.17.
     * IR1 = IR2 = 0, OFX = OFY = 0: SX2 = SY2 = 0. DQA = 1, DQB = 0: MAC0 = 1FFFFh; IR0 = 1FFFFh >> 12 = 1Fh.
     * FLAG = bit 17 + bit 31 = 80020000h. */
    pc_gte_reset();
    set_scaled_identity(RT, 0x1000);
    SETC(TRZ, 0x100);
    SETC(HREG, 0x400);
    SETC(DQA, 1);
    gte_rtps();
    EQ(D(SZ3), 0x100);
    EQ(D(SXY2), 0);
    EQ(D(MAC0), 0x1FFFF);
    EQ(D(IR0), 0x1F);
    EQ(C(FLAG), (SIGN_BIT | 0x00020000));
    /* SZ3 = H/2 exactly (200h) overflows too; 201h does not (the estimate 1FF01h, hand-derived above): then
     * IR1 = TRX = 10h gives MAC0 = 1FF01h * 10h = 1FF010h; >> 16 = 1Fh = SX2 (FLAG 0) */
    SETC(TRZ, 0x200);
    gte_rtps();
    EQ(C(FLAG), (SIGN_BIT | 0x00020000));
    SETC(TRZ, 0x201);
    SETC(TRX, 0x10);
    gte_rtps();
    EQ(C(FLAG), 0);
    EQ(D(SXY2) & 0xFFFF, 0x1F);
    /* behind the camera: TRZ = -100h: MAC3 = -100h, SZ3 = 0 (FLAG.18), IR3 = -100h (lm = 0; FLAG.22 not set: in
     * range), division by zero: FLAG.17. FLAG = bits 18, 17 + bit 31 = 80060000h */
    SETC(TRX, 0);
    SETC(TRZ, 0xFFFFFF00);
    gte_rtps();
    EQ(D(SZ3), 0);
    EQ(D(IR3), 0xFFFFFF00);
    EQ(C(FLAG), (SIGN_BIT | 0x00060000));
    /* lm = 1: the stored IR3 is clamped to 0, but FLAG.22 stays clear (psx-spx: "always checked as if lm=0") */
    gte_cmd(GTE_IMM(0x01, 0x01, 1, 0, 0, 0, 1));
    EQ(D(IR3), 0);
    EQ(C(FLAG), (SIGN_BIT | 0x00060000));
    /* lm = 1, IR1 = -10h: IR1 -> 0 with FLAG.24 (IR1 follows lm) */
    SETC(TRX, 0xFFFFFFF0);
    SETC(TRZ, 0x400);
    gte_cmd(GTE_IMM(0x01, 0x01, 1, 0, 0, 0, 1));
    EQ(D(IR1), 0);
    EQ(C(FLAG) & (1u << 24), 1u << 24);
    /* the H register is unsigned in the calculation: H = F000h, SZ3 = 7FFFh (TRZ = 7FFFh: IR3 = 7FFFh in range).
     * n lies in 1E000h..1EFFFh (F000h/7FFFh = 1.875..: n is 1E003h), so SX2 = n * 10h >> 16 = 1Eh, no overflow flag */
    pc_gte_reset();
    set_scaled_identity(RT, 0x1000);
    SETC(TRX, 0x10);
    SETC(TRZ, 0x7FFF);
    SETC(HREG, 0xF000);
    gte_rtps();
    EQ(D(SXY2) & 0xFFFF, 0x1E);
    EQ(C(FLAG), 0);
}

static void test_rtpt(void) {
    /* three vertices (x, 0, z) with x = 100h and z = 400h, 800h, 1000h; RT = I, TR = 0, H = 400h, OFX = OFY = 0.
     * SZn = zn. n(400h/400h) = 10000h (hand-derived above, H = SZ3 = 100h scaled), n(400h/800h) = 8000h,
     * n(400h/1000h) = 4000h: z = 400h: n = 400h << 5 = 8000h, d = 8000h -> 10000h; z = 800h: n = 400h << 4 = 4000h,
     * d = 8000h -> (4000h * 20000h + 8000h) >> 16 = 8000h; z = 1000h: n = 2000h -> 4000h.
     * SX = n * 100h >> 16 = 100h, 80h, 40h; SY = 0 (IR2 = 0). The SXY FIFO takes three pushes: SXY0..2 = P0, P1, P2.
     * The SZ FIFO takes three pushes: SZ0 = old SZ3 (4), SZ1..3 = 400h, 800h, 1000h. IR1 = 100h from the last. */
    uint32_t rtpt0;

    pc_gte_reset();
    rtpt0 = pc_gte_rtpt_count();
    set_scaled_identity(RT, 0x1000);
    SETC(HREG, 0x400);
    set_vec(0, 0x100, 0, 0x400);
    set_vec(1, 0x100, 0, 0x800);
    set_vec(2, 0x100, 0, 0x1000);
    SETD(SZ3, 4);
    SETD(SXY0, 0xAAAA);
    gte_rtpt();
    EQ(D(SXY0), 0x100);
    EQ(D(SXY1), 0x80);
    EQ(D(SXY2), 0x40);
    EQ(D(SZ0), 4);
    EQ(D(SZ1), 0x400);
    EQ(D(SZ2), 0x800);
    EQ(D(SZ3), 0x1000);
    EQ(D(IR1), 0x100);
    EQ(D(IR3), 0x1000);
    EQ(C(FLAG), 0);
    /* the RTPT count (pc_game --cd-timing cpu): one per RTPT, none for RTPS, and pc_gte_reset leaves it */
    EQ(pc_gte_rtpt_count() - rtpt0, 1);
    gte_rtps();
    pc_gte_reset();
    EQ(pc_gte_rtpt_count() - rtpt0, 1);
}

/* ---- NCLIP, AVSZ3, AVSZ4 ------------------------------------------------------------------------------------- */

static void test_nclip(void) {
    pc_gte_reset();
    /* P0 = (0, 0), P1 = (10, 0), P2 = (0, 10): SX0*SY1 + SX1*SY2 + SX2*SY0 - SX0*SY2 - SX1*SY0 - SX2*SY1
     * = 0 + 10*10 + 0 - 0 - 0 - 0 = 100 */
    SETD(SXY0, pair(0, 0));
    SETD(SXY1, pair(10, 0));
    SETD(SXY2, pair(0, 10));
    gte_nclip();
    EQ(D(MAC0), 100);
    /* P1 = (0, 10), P2 = (10, 0) swaps the winding: 0 + 0 + 0 - 0 - 0 - 10*10 = -100 */
    SETD(SXY1, pair(0, 10));
    SETD(SXY2, pair(10, 0));
    gte_nclip();
    EQ(D(MAC0), 0xFFFFFF9C);
    /* collinear: (0,0), (5,5), (10,10): 0*5 + 5*10 + 10*0 - 0*10 - 5*0 - 10*5 = 50 - 50 = 0 */
    SETD(SXY1, pair(5, 5));
    SETD(SXY2, pair(10, 10));
    gte_nclip();
    EQ(D(MAC0), 0);
    /* negative coordinates: (-5,-5), (5,-5), (-5,5): SX0*SY1 = 25, SX1*SY2 = 25, SX2*SY0 = 25 (sum 75);
     * SX0*SY2 = -25, SX1*SY0 = -25, SX2*SY1 = 25 (sum -25); 75 - (-25) = 100 */
    SETD(SXY0, pair(-5, -5));
    SETD(SXY1, pair(5, -5));
    SETD(SXY2, pair(-5, 5));
    gte_nclip();
    EQ(D(MAC0), 100);
    /* the fake bits and the MVMVA bits are ignored: Wipeout 2097's 0140006h (fake 01h, bit 18 set; psx-spx "GTE Opcode
     * Summary") is NCLIP too */
    SETD(MAC0, 0);
    gte_cmd(0x0140006);
    EQ(D(MAC0), 100);
    /* overflow: P0 = (-8000h, -8000h), P1 = (7FFFh, -8000h), P2 = (-8000h, 7FFFh): (SX1-SX0)*(SY2-SY0) -
     * (SX2-SX0)*(SY1-SY0) = FFFFh * FFFFh - 0 = FFFE0001h = 4294836225 > 7FFFFFFFh: FLAG.16 (MAC0 positive),
     * MAC0 = the low 32 bits = FFFE0001h. FLAG = bit 16 only: 00010000h (bit 16 is not in the bit-31 set) */
    SETD(SXY0, pair(-0x8000, -0x8000));
    SETD(SXY1, pair(0x7FFF, -0x8000));
    SETD(SXY2, pair(-0x8000, 0x7FFF));
    gte_nclip();
    EQ(D(MAC0), 0xFFFE0001);
    EQ(C(FLAG), (SIGN_BIT | 0x00010000));
    /* swapped winding: -FFFE0001h: FLAG.15, MAC0 = 2^32 - FFFE0001h = 0001FFFFh */
    SETD(SXY1, pair(-0x8000, 0x7FFF));
    SETD(SXY2, pair(0x7FFF, -0x8000));
    gte_nclip();
    EQ(D(MAC0), 0x0001FFFF);
    EQ(C(FLAG), (SIGN_BIT | 0x00008000));
}

static void test_avsz(void) {
    pc_gte_reset();
    /* AVSZ3: MAC0 = ZSF3 * (SZ1 + SZ2 + SZ3) = 555h * (100h + 200h + 300h) = 1365 * 1536 = 2096640 = 1FFE00h;
     * OTZ = MAC0 >> 12 = 511 = 1FFh (2096640 / 4096 = 511.875) */
    SETC(ZSF3, 0x555);
    SETD(SZ0, 0x1000);                          /* not part of AVSZ3 */
    SETD(SZ1, 0x100);
    SETD(SZ2, 0x200);
    SETD(SZ3, 0x300);
    gte_avsz3();
    EQ(D(MAC0), 0x1FFE00);
    EQ(D(OTZ), 0x1FF);
    EQ(C(FLAG), 0);
    /* AVSZ4: MAC0 = ZSF4 * (SZ0 + SZ1 + SZ2 + SZ3) = 400h * (1000h + 600h) = 1024 * 5632 = 5767168 = 580000h;
     * OTZ = 580000h >> 12 = 580h */
    SETC(ZSF4, 0x400);
    gte_avsz4();
    EQ(D(MAC0), 0x580000);
    EQ(D(OTZ), 0x580);
    /* saturation: ZSF3 = 7FFFh, SZ1 = SZ2 = SZ3 = FFFFh: MAC0 = 7FFF * 2FFFDh = 6442156035 > 7FFFFFFFh: FLAG.16,
     * stored = 6442156035 - 2^32 = 7FFB8003h; OTZ = 6442156035 >> 12 = 1572...> FFFFh -> FFFFh with FLAG.18.
     * FLAG = bits 18, 16 + bit 31 (bit 18 is in the set) = 80050000h */
    SETC(ZSF3, 0x7FFF);
    SETD(SZ1, 0xFFFF);
    SETD(SZ2, 0xFFFF);
    SETD(SZ3, 0xFFFF);
    gte_avsz3();
    EQ(D(MAC0), 0x7FFB8003);
    EQ(D(OTZ), 0xFFFF);
    EQ(C(FLAG), (SIGN_BIT | 0x00050000));
    /* negative ZSF3 = -1000h, sum 100h: MAC0 = -100000h; OTZ = -256 -> 0, FLAG.18 */
    SETC(ZSF3, 0xFFFFF000);
    SETD(SZ1, 0x100);
    SETD(SZ2, 0);
    SETD(SZ3, 0);
    gte_avsz3();
    EQ(D(MAC0), 0xFFF00000);
    EQ(D(OTZ), 0);
    EQ(C(FLAG), (SIGN_BIT | 0x00040000));
}

/* ---- MVMVA, SQR, OP ------------------------------------------------------------------------------------------ */

static void mvmva_setup(void) {
    pc_gte_reset();
    set_scaled_identity(RT, 0x1000);            /* RT = 1.0 I, LLM = 2.0 I, LCM = 3.0 I */
    set_scaled_identity(LLM, 0x2000);
    set_scaled_identity(LCM, 0x3000);
    set_vec(0, 1, 2, 3);
    set_vec(1, 4, 5, 6);
    set_vec(2, 7, 8, 9);
    set_ir(10, 11, 12);
    set3(TRX, 100, 200, 300, 1);
    set3(RBK, 1000, 2000, 3000, 1);
    set3(RFC, 10000, 20000, 30000, 1);
}

static void test_mvmva_grid(void) {
    /* sf = 1, lm = 0, diagonal matrices: MAC = (T * 1000h + s * 1000h * vec) SAR 12 = T + s * vec per component, with
     * s = 1, 2, 3 for RT, LLM, LCM, vec = V0 (1,2,3), V1 (4,5,6), V2 (7,8,9) or IR (10,11,12), and T = TR (100,200,300),
     * BK (1000,2000,3000) or none (0). All results are far from saturation, so IR = MAC and FLAG = 0.
     * cv = 2 (the far colour) is the bug psx-spx describes: each row adds only its last two products (no FC, no first
     * column): for a diagonal matrix row 1 = M12*Vy + M13*Vz = 0, row 2 = M22*Vy = s * vec[1], row 3 = M33*Vz = s *
     * vec[2]. The full sums with FC = (10000, 20000, 30000) plus at most 36 stay below 7FFFh, so FLAG = 0. */
    static const int vec[4][3] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}, {10, 11, 12}};
    static const int tv[4][3] = {{100, 200, 300}, {1000, 2000, 3000}, {0, 0, 0}, {0, 0, 0}};
    int combos = 0;
    for (int mx = 0; mx < 3; mx++)
        for (int v = 0; v < 4; v++)
            for (int cv = 0; cv < 4; cv++) {
                mvmva_setup();
                gte_mvmva(1, mx, v, cv, 0);
                for (int i = 0; i < 3; i++) {
                    int want = cv == 2 ? (i == 0 ? 0 : (mx + 1) * vec[v][i])
                                       : (mx + 1) * vec[v][i] + (cv == 3 ? 0 : tv[cv][i]);
                    EQ(D(MAC1 + i), want);
                    EQ(D(IR1 + i), want);
                }
                EQ(C(FLAG), 0);
                combos++;
            }
    EQ(combos, 48);
}

static void test_mvmva_details(void) {
    /* the far colour bug with a full matrix: RT = [[1,2,3],[4,5,6],[-1,-2,-3]] * 1000h, V1 = (1, 10, 100), sf = 1.
     * Only the last two products are added: MAC1 = 2*10 + 3*100 = 320; MAC2 = 5*10 + 6*100 = 650;
     * MAC3 = -2*10 - 3*100 = -320 (no translation, no first column). With FC = (10000h, 0, 0) the full sum of row 1
     * would be FC + 1 + 20 + 300 = 65857 > 7FFFh: FLAG.24 is set although the stored IR1 = 320 (psx-spx: "some bits in
     * the FLAG register seem to be adjusted as if the full operation would have been executed" [A: the IR flag of
     * the full sum]). FLAG = 81000000h. */
    pc_gte_reset();
    const int rt[9] = {0x1000, 0x2000, 0x3000, 0x4000, 0x5000, 0x6000, -0x1000, -0x2000, -0x3000};
    set_matrix(RT, rt);
    set_vec(1, 1, 10, 100);
    SETC(RFC, 0x10000);
    gte_mvmva(1, 0, 1, 2, 0);
    EQ(D(MAC1), 320);
    EQ(D(MAC2), 650);
    EQ(D(MAC3), 0xFFFFFEC0);
    EQ(D(IR3), 0xFFFFFEC0);
    EQ(C(FLAG), 0x81000000);

    /* the garbage matrix (mx = 3): rows (-R*10h, +R*10h, IR0), (RT13, RT13, RT13), (RT22, RT22, RT22) with R = 3
     * (RGBC's low byte), IR0 = 5, RT13 = 7, RT22 = 11; V0 = (2, 3, 4), sf = 0, no translation:
     * MAC1 = -48*2 + 48*3 + 5*4 = -96 + 144 + 20 = 68; MAC2 = 7 * (2+3+4) = 63; MAC3 = 11 * 9 = 99 */
    pc_gte_reset();
    const int rt2[9] = {0, 0, 7, 0, 11, 0, 0, 0, 0};
    set_matrix(RT, rt2);
    SETD(RGBC, 0x00000003);
    SETD(IR0, 5);
    set_vec(0, 2, 3, 4);
    gte_mvmva(0, 3, 0, 3, 0);
    EQ(D(MAC1), 68);
    EQ(D(MAC2), 63);
    EQ(D(MAC3), 99);
    EQ(C(FLAG), 0);

    /* IR saturation follows lm: M11 = 2, V1 = -7000h, sf = 0: MAC1 = -E000h = -57344: lm = 0 -> IR1 = -8000h,
     * lm = 1 -> 0; both set FLAG.24 (+ bit 31 = 81000000h). The positive twin: +E000h -> 7FFFh, FLAG.24. */
    pc_gte_reset();
    const int rt3[9] = {2, 0, 0, 0, 0, 0, 0, 0, 0};
    set_matrix(RT, rt3);
    set_vec(0, -0x7000, 0, 0);
    gte_mvmva(0, 0, 0, 3, 0);
    EQ(D(MAC1), 0xFFFF2000);
    EQ(D(IR1), 0xFFFF8000);
    EQ(C(FLAG), 0x81000000);
    gte_mvmva(0, 0, 0, 3, 1);
    EQ(D(IR1), 0);
    EQ(C(FLAG), 0x81000000);
    set_vec(0, 0x7000, 0, 0);
    gte_mvmva(0, 0, 0, 3, 1);
    EQ(D(IR1), 0x7FFF);
    EQ(C(FLAG), 0x81000000);

    /* 44-bit overflow: TRX = 7FFFFFFFh, RT11 = 1000h, V0.x = 1, sf = 0: MAC1 = 7FFFFFFFh * 1000h + 1000h * 1 =
     * 7FFFFFFF000h + 1000h = 80000000000h = 2^43: positive overflow, FLAG.30; wrapped to 44 bits = -2^43, whose low
     * 32 bits are 0 -> MAC1 = 0 [A: wrap]; IR1 comes from the signed 32-bit MAC1 = 0: IR1 = 0, no IR flag.
     * TRY = 80000000h, RT22 = 1000h, V0.y = -1: MAC2 = -80000000h * 1000h - 1000h = -2^43 - 1000h: negative
     * overflow, FLAG.26; wrapped = 2^43 - 1000h = 7FFFFFFF000h, low 32 bits FFFFF000h -> MAC2 = -1000h as a signed
     * 32-bit value; IR2 = -1000h (inside -8000h..7FFFh), no IR flag.
     * FLAG = 30, 26 + bit 31 = C4000000h. */
    pc_gte_reset();
    const int rt4[9] = {0x1000, 0, 0, 0, 0x1000, 0, 0, 0, 0};
    set_matrix(RT, rt4);
    SETC(TRX, 0x7FFFFFFF);
    SETC(TRY, SIGN_BIT);
    set_vec(0, 1, -1, 0);
    gte_mvmva(0, 0, 0, 0, 0);
    EQ(D(MAC1), 0);
    EQ(D(IR1), 0);
    EQ(D(MAC2), 0xFFFFF000);
    EQ(D(IR2), 0xFFFFF000);
    EQ(D(MAC3), 0);
    EQ(C(FLAG), 0xC4000000);
}

static void test_mvmva_32bit_cut(void) {
    /* psx-spx: MAC1..3 are signed 32-bit registers and IR / the colour FIFO come from those values ("the 32bit MACn
     * values divided by 16"). With sf = 0 a total above 31 bits therefore wraps in MACn before IR sees it. */
    const int rt[9] = {0x1000, 0, 0, 0, 0, 0, 0, 0, 0};

    /* (1) the reviewer's case: TRX = 100000h, nothing else, sf = 0, cv = TR: total = 100000h * 1000h = 2^32 (far inside
     * 44 bits, no FLAG.30): MAC1 = 2^32 mod 2^32 = 0, so IR1 = 0 and no saturation flag. FLAG = 0. */
    pc_gte_reset();
    SETC(TRX, 0x100000);
    gte_mvmva(0, 0, 0, 0, 0);
    EQ(D(MAC1), 0);
    EQ(D(IR1), 0);
    EQ(D(MAC2), 0);
    EQ(D(IR2), 0);
    EQ(C(FLAG), 0);

    /* (2) just inside the signed 32-bit range: TRX = 7FFFFh -> 7FFFF000h, RT11 = 1000h * V0.x = 1 -> 1000h would be
     * 80000000h; use RT11 = FFFh instead: 7FFFF000h + FFFh = 7FFFFFFFh. MAC1 = 7FFFFFFFh (positive), IR1 saturates
     * to 7FFFh, FLAG.24 (+ bit 31). FLAG = 81000000h. */
    pc_gte_reset();
    set_matrix(RT, rt);
    SETC(TRX, 0x7FFFF);
    set_vec(0, 1, 0, 0);
    SETC(RT, 0x0FFF);                           /* RT11 = FFFh, RT12 = 0 */
    gte_mvmva(0, 0, 0, 0, 0);
    EQ(D(MAC1), 0x7FFFFFFF);
    EQ(D(IR1), 0x7FFF);
    EQ(C(FLAG), 0x81000000);

    /* (3) one more: RT11 = 1000h: 7FFFF000h + 1000h = 80000000h = 2^31, which does not fit the signed register:
     * MAC1 = 80000000h (= -2^31), so IR1 saturates NEGATIVE to -8000h (lm = 0), FLAG.24. With lm = 1: IR1 = 0, FLAG.24.
     * There is no 44-bit flag (2^31 < 2^43). FLAG = 81000000h. */
    SETC(RT, 0x1000);
    gte_mvmva(0, 0, 0, 0, 0);
    EQ(D(MAC1), SIGN_BIT);
    EQ(D(IR1), 0xFFFF8000);
    EQ(C(FLAG), 0x81000000);
    gte_mvmva(0, 0, 0, 0, 1);
    EQ(D(MAC1), SIGN_BIT);
    EQ(D(IR1), 0);
    EQ(C(FLAG), 0x81000000);

    /* (4) the same boundary with sf = 1: total = TRX * 1000h = 7FFFFFFFh * 1000h = 7FFFFFFF000h = 2^43 - 1000h is the
     * largest 44-bit value that is no overflow: MAC1 = 7FFFFFFF000h SAR 12 = 7FFFFFFFh, IR1 = 7FFFh (FLAG.24), no
     * FLAG.30. Adding RT11 * V0.x = 1000h gives 2^43: FLAG.30, wrapped to -2^43, SAR 12 = -2^31: MAC1 = 80000000h,
     * IR1 = -8000h, FLAG.24: FLAG = 30, 24 + bit 31 = C1000000h. */
    pc_gte_reset();
    set_matrix(RT, rt);
    SETC(TRX, 0x7FFFFFFF);
    gte_mvmva(1, 0, 0, 0, 0);
    EQ(D(MAC1), 0x7FFFFFFF);
    EQ(D(IR1), 0x7FFF);
    EQ(C(FLAG), 0x81000000);
    set_vec(0, 1, 0, 0);
    gte_mvmva(1, 0, 0, 0, 0);
    EQ(D(MAC1), SIGN_BIT);
    EQ(D(IR1), 0xFFFF8000);
    EQ(C(FLAG), 0xC1000000);
}

static void test_sqr(void) {
    /* sf = 1, IR = (100h, -200h, 10h): MAC = IR^2 >> 12 = 10000h >> 12 = 10h, 40000h >> 12 = 40h, 100h >> 12 = 0 */
    pc_gte_reset();
    set_ir(0x100, -0x200, 0x10);
    gte_sqr(1);
    EQ(D(MAC1), 0x10);
    EQ(D(MAC2), 0x40);
    EQ(D(MAC3), 0);
    EQ(D(IR1), 0x10);
    EQ(D(IR2), 0x40);
    EQ(C(FLAG), 0);
    /* sf = 0, IR = (3, -4, 7FFFh): 9, 16, 7FFFh^2 = 3FFF0001h; IR3 saturates at 7FFFh (FLAG.22, not in the bit-31 set) */
    set_ir(3, -4, 0x7FFF);
    gte_sqr(0);
    EQ(D(MAC1), 9);
    EQ(D(MAC2), 16);
    EQ(D(MAC3), 0x3FFF0001);
    EQ(D(IR3), 0x7FFF);
    EQ(C(FLAG), 0x00400000);
    /* sf = 1, IR3 = 7FFFh: 3FFF0001h >> 12 = 3FFF0h -> IR3 7FFFh, FLAG.22 */
    gte_sqr(1);
    EQ(D(MAC3), 0x3FFF0);
    EQ(D(IR3), 0x7FFF);
    EQ(C(FLAG), 0x00400000);
}

static void test_op(void) {
    /* RT11 = 2, RT22 = 3, RT33 = 5 (D1, D2, D3); IR = (7, 11, 13), sf = 0:
     * MAC1 = IR3*D2 - IR2*D3 = 13*3 - 11*5 = 39 - 55 = -16; MAC2 = IR1*D3 - IR3*D1 = 35 - 26 = 9;
     * MAC3 = IR2*D1 - IR1*D2 = 22 - 21 = 1. IR = (-16, 9, 1) (lm = 0). */
    pc_gte_reset();
    const int rt[9] = {2, 0, 0, 0, 3, 0, 0, 0, 5};
    set_matrix(RT, rt);
    set_ir(7, 11, 13);
    gte_op(0);
    EQ(D(MAC1), 0xFFFFFFF0);
    EQ(D(MAC2), 9);
    EQ(D(MAC3), 1);
    EQ(D(IR1), 0xFFFFFFF0);
    EQ(D(IR2), 9);
    EQ(D(IR3), 1);
    EQ(C(FLAG), 0);
    /* lm = 1: IR1 = -16 -> 0 with FLAG.24 (81000000h) */
    set_ir(7, 11, 13);
    gte_cmd(GTE_IMM(0x17, 0x0C, 0, 0, 0, 0, 1));
    EQ(D(MAC1), 0xFFFFFFF0);
    EQ(D(IR1), 0);
    EQ(C(FLAG), 0x81000000);
    /* sf = 1: each MAC >> 12: -16 >> 12 = -1 (floor, [A]), 9 >> 12 = 0, 1 >> 12 = 0 */
    set_ir(7, 11, 13);
    gte_op(1);
    EQ(D(MAC1), 0xFFFFFFFF);
    EQ(D(MAC2), 0);
    EQ(D(MAC3), 0);
    EQ(D(IR1), 0xFFFFFFFF);
}

/* ---- the colour commands ------------------------------------------------------------------------------------- */

/* LLM = LCM = 1.0 I; BK = (100h, 100h, 100h); FC = (1000h, 0, 1000h); RGBC = code 3Ch, B 20h, G 40h, R 80h;
 * IR0 = 800h (0.5). The colour FIFO holds recognisable words. */
static void color_setup(void) {
    pc_gte_reset();
    set_scaled_identity(LLM, 0x1000);
    set_scaled_identity(LCM, 0x1000);
    set3(RBK, 0x100, 0x100, 0x100, 1);
    set3(RFC, 0x1000, 0, 0x1000, 1);
    SETD(RGBC, 0x3C204080);
    SETD(IR0, 0x800);
    SETD(RGB0, 0x11111111);
    SETD(RGB1, 0x22222222);
    SETD(RGB2, 0x33333333);
}

static void test_ncs_nct(void) {
    /* NCS, V0 = (800h, 400h, 200h): step 1 (LLM * V0) >> 12 = V0 (identity); step 2 (BK * 1000h + LCM * IR) >> 12 =
     * BK + IR = (900h, 500h, 300h) = MAC = IR; colour FIFO = MAC / 16 = (90h, 50h, 30h) with CODE 3Ch:
     * RGB2 = 3Ch << 24 | 30h << 16 | 50h << 8 | 90h = 3C305090h; RGB0, RGB1 take the old RGB1, RGB2. */
    color_setup();
    set_vec(0, 0x800, 0x400, 0x200);
    gte_ncs();
    EQ(D(MAC1), 0x900);
    EQ(D(MAC2), 0x500);
    EQ(D(MAC3), 0x300);
    EQ(D(IR1), 0x900);
    EQ(D(IR2), 0x500);
    EQ(D(IR3), 0x300);
    EQ(D(RGB2), 0x3C305090);
    EQ(D(RGB1), 0x33333333);
    EQ(D(RGB0), 0x22222222);
    EQ(C(FLAG), 0);
    /* NCT: V0 as above -> (90h, 50h, 30h); V1 = (100h, 100h, 100h): BK + IR = 200h each -> 20h each;
     * V2 = (-200h, 2000h, 0): step 1 with lm = 1: IR1 = -200h -> 0 (FLAG.24), IR2 = 2000h, IR3 = 0; step 2:
     * (100h + 0, 100h + 2000h, 100h + 0) = (100h, 2100h, 100h) -> colours 10h, 2100h / 16 = 210h -> FFh (FLAG.20: the
     * green channel), 10h. FIFO = [3C305090h, 3C202020h, 3C10FF10h]; MAC = IR = (100h, 2100h, 100h).
     * FLAG = bits 24, 20 + bit 31 = 81100000h. */
    color_setup();
    set_vec(0, 0x800, 0x400, 0x200);
    set_vec(1, 0x100, 0x100, 0x100);
    set_vec(2, -0x200, 0x2000, 0);
    gte_nct();
    EQ(D(RGB0), 0x3C305090);
    EQ(D(RGB1), 0x3C202020);
    EQ(D(RGB2), 0x3C10FF10);
    EQ(D(MAC1), 0x100);
    EQ(D(MAC2), 0x2100);
    EQ(D(IR2), 0x2100);
    EQ(C(FLAG), 0x81100000);
}

static void test_ncc(void) {
    /* NCCS: after the light and colour steps IR = (900h, 500h, 300h); MAC = [R*IR1, G*IR2, B*IR3] << 4 >> 12 with
     * (R, G, B) = (80h, 40h, 20h): R: 80h * 900h = 48000h; << 4 = 480000h; >> 12 = 480h; G: 40h * 500h = 14000h ->
     * 140h; B: 20h * 300h = 6000h -> 60h. Colours MAC / 16 = (48h, 14h, 6h): RGB2 = 3C061448h. IR = MAC. */
    color_setup();
    set_vec(0, 0x800, 0x400, 0x200);
    gte_nccs();
    EQ(D(MAC1), 0x480);
    EQ(D(MAC2), 0x140);
    EQ(D(MAC3), 0x60);
    EQ(D(IR1), 0x480);
    EQ(D(IR2), 0x140);
    EQ(D(IR3), 0x60);
    EQ(D(RGB2), 0x3C061448);
    EQ(C(FLAG), 0);
    /* CC starts from the IR registers: IR = (800h, 400h, 200h): BK + IR = (900h, 500h, 300h), the same NCCS result */
    color_setup();
    set_ir(0x800, 0x400, 0x200);
    gte_cc();
    EQ(D(MAC1), 0x480);
    EQ(D(MAC2), 0x140);
    EQ(D(MAC3), 0x60);
    EQ(D(RGB2), 0x3C061448);
    /* NCCT: V0 as above -> RGB (48h, 14h, 6h); V1 = (100h)*3: IR = 200h: R 80h*200h = 10000h << 4 >> 12 = 100h -> 10h,
     * G 40h * 200h = 8000h -> 80h -> 8, B 20h * 200h = 4000h -> 40h -> 4: (10h, 8h, 4h); V2 = 0: IR = BK = 100h:
     * R 8000h -> 80h -> 8, G 4000h -> 40h -> 4, B 2000h -> 20h -> 2: (8, 4, 2).
     * FIFO = [3C061448h, 3C040810h, 3C020408h]; MAC = IR = (80h, 40h, 20h). */
    color_setup();
    set_vec(0, 0x800, 0x400, 0x200);
    set_vec(1, 0x100, 0x100, 0x100);
    set_vec(2, 0, 0, 0);
    gte_ncct();
    EQ(D(RGB0), 0x3C061448);
    EQ(D(RGB1), 0x3C040810);
    EQ(D(RGB2), 0x3C020408);
    EQ(D(MAC1), 0x80);
    EQ(D(MAC2), 0x40);
    EQ(D(MAC3), 0x20);
    EQ(C(FLAG), 0);
}

static void test_ncd(void) {
    /* NCDS: as NCCS up to MAC = [R*IR1, ...] << 4 = (480000h, 140000h, 60000h) (before the shift), then
     * MAC + (FC - MAC) * IR0 with FC << 12 = (1000000h, 0, 1000000h), IR0 = 800h (0.5), SAR 12:
     * R: (1000000h - 480000h) >> 12 = B80h; B80h * 800h + 480000h = 5C0000h + 480000h = A40000h; >> 12 = A40h -> A4h
     * G: (0 - 140000h) >> 12 = -140h; -140h * 800h + 140000h = -A0000h + 140000h = A0000h; >> 12 = A0h -> 0Ah
     * B: (1000000h - 60000h) >> 12 = FA0h; FA0h * 800h + 60000h = 7D0000h + 60000h = 830000h; >> 12 = 830h -> 83h
     * IR = MAC = (A40h, A0h, 830h); RGB2 = 3C830AA4h. */
    color_setup();
    set_vec(0, 0x800, 0x400, 0x200);
    gte_ncds();
    EQ(D(MAC1), 0xA40);
    EQ(D(MAC2), 0xA0);
    EQ(D(MAC3), 0x830);
    EQ(D(IR1), 0xA40);
    EQ(D(IR2), 0xA0);
    EQ(D(IR3), 0x830);
    EQ(D(RGB2), 0x3C830AA4);
    EQ(C(FLAG), 0);
    /* CDP from IR = (800h, 400h, 200h): the same */
    color_setup();
    set_ir(0x800, 0x400, 0x200);
    gte_cdp();
    EQ(D(MAC1), 0xA40);
    EQ(D(RGB2), 0x3C830AA4);
    /* NCDT: V0 -> (A4h, 0Ah, 83h). V1 = (100h)*3, IR = 200h: pre = (80h*200h*16, 40h*200h*16, 20h*200h*16) =
     * (100000h, 80000h, 40000h): R: (1000000h - 100000h) >> 12 = F00h; F00h * 800h + 100000h = 880000h; >> 12 = 880h
     * -> 88h; G: -80000h >> 12 = -80h; -80h * 800h + 80000h = 40000h -> 40h -> 04h; B: (1000000h - 40000h) >> 12 =
     * FC0h; FC0h * 800h + 40000h = 820000h -> 820h -> 82h. V2 = 0: IR = 100h: pre = (80000h, 40000h, 20000h):
     * R: F80h * 800h + 80000h = 840000h -> 840h -> 84h; G: -40h * 800h + 40000h = 20000h -> 20h -> 02h;
     * B: FE0h * 800h + 20000h = 810000h -> 810h -> 81h.
     * FIFO = [3C830AA4h, 3C820488h, 3C810284h]; IR = MAC = (840h, 20h, 810h). */
    color_setup();
    set_vec(0, 0x800, 0x400, 0x200);
    set_vec(1, 0x100, 0x100, 0x100);
    set_vec(2, 0, 0, 0);
    gte_ncdt();
    EQ(D(RGB0), 0x3C830AA4);
    EQ(D(RGB1), 0x3C820488);
    EQ(D(RGB2), 0x3C810284);
    EQ(D(IR1), 0x840);
    EQ(D(IR2), 0x20);
    EQ(D(IR3), 0x810);
    EQ(C(FLAG), 0);
}

static void test_depth_cue(void) {
    /* DCPL: IR = (100h)*3; pre = [R*IR1, ...] << 4 = (80000h, 40000h, 20000h): the NCDT V2 case above:
     * colours (84h, 02h, 81h), IR = MAC = (840h, 20h, 810h), RGB2 = 3C810284h */
    color_setup();
    set_ir(0x100, 0x100, 0x100);
    gte_dpcl();
    EQ(D(RGB2), 0x3C810284);
    EQ(D(IR1), 0x840);
    EQ(D(IR2), 0x20);
    EQ(D(IR3), 0x810);
    EQ(C(FLAG), 0);
    /* DPCS: pre = [R, G, B] << 16 = (800000h, 400000h, 200000h); IR0 = 800h; FC << 12 = (1000000h, 0, 1000000h):
     * R: (1000000h - 800000h) >> 12 = 800h; 800h * 800h + 800000h = C00000h; >> 12 = C00h -> C0h
     * G: -400000h >> 12 = -400h; -400h * 800h + 400000h = 200000h -> 200h -> 20h
     * B: (1000000h - 200000h) >> 12 = E00h; E00h * 800h + 200000h = 900000h -> 900h -> 90h
     * RGB2 = 3C9020C0h; IR = (C00h, 200h, 900h) */
    color_setup();
    gte_dpcs();
    EQ(D(RGB2), 0x3C9020C0);
    EQ(D(IR1), 0xC00);
    EQ(D(IR2), 0x200);
    EQ(D(IR3), 0x900);
    EQ(D(MAC1), 0xC00);
    EQ(C(FLAG), 0);
    /* DPCT takes (R, G, B) from RGB0, three times (the FIFO moves down each time), CODE from RGBC (3Ch).
     * RGB0 = (80h, 40h, 20h), RGB1 = (40h, 40h, 40h), RGB2 = 0. Pass 1 = the DPCS case: (C0h, 20h, 90h).
     * Pass 2 (40h, 40h, 40h): pre = 400000h each: R: (1000000h - 400000h) >> 12 = C00h; C00h * 800h + 400000h = A00000h
     * -> A00h -> A0h; G: -400h * 800h + 400000h = 200000h -> 20h; B: as R -> A0h. Pass 3 (0, 0, 0): R: 1000h *
     * 800h = 800000h -> 800h -> 80h; G: 0; B: 80h.
     * RGB0..2 = [3C9020C0h, 3CA020A0h, 3C800080h]. */
    color_setup();
    SETD(RGB0, 0xAA204080);
    SETD(RGB1, 0xBB404040);
    SETD(RGB2, 0xCC000000);
    gte_dpct();
    EQ(D(RGB0), 0x3C9020C0);
    EQ(D(RGB1), 0x3CA020A0);
    EQ(D(RGB2), 0x3C800080);
    EQ(C(FLAG), 0);
    /* INTPL: IR = (100h, 200h, 300h): pre = IR << 12 = (100000h, 200000h, 300000h); IR0 = 800h:
     * R: (1000000h - 100000h) >> 12 = F00h; F00h * 800h + 100000h = 880000h -> 880h -> 88h
     * G: -200000h >> 12 = -200h; -200h * 800h + 200000h = 100000h -> 100h -> 10h
     * B: (1000000h - 300000h) >> 12 = D00h; D00h * 800h + 300000h = 980000h -> 980h -> 98h
     * RGB2 = 3C981088h; IR = (880h, 100h, 980h) */
    color_setup();
    set_ir(0x100, 0x200, 0x300);
    gte_intpl();
    EQ(D(RGB2), 0x3C981088);
    EQ(D(IR1), 0x880);
    EQ(D(IR2), 0x100);
    EQ(D(IR3), 0x980);
    EQ(C(FLAG), 0);
}

static void test_gpf_gpl(void) {
    /* GPF sf = 1: MAC = IR * IR0 >> 12 with IR0 = 800h: IR = (1000h, -1000h, 20h): 800000h >> 12 = 800h, -800h,
     * 10000h >> 12 = 10h. Colours MAC / 16: 80h; -80h -> 0 (FLAG.20, the green channel); 1.
     * RGB2 = 3Ch << 24 | 01h << 16 | 00h << 8 | 80h = 3C010080h. IR = (800h, -800h, 10h). FLAG = 00100000h (bit 20 is not in
     * the bit-31 set) */
    pc_gte_reset();
    SETD(RGBC, 0x3C000000);
    SETD(IR0, 0x800);
    set_ir(0x1000, -0x1000, 0x20);
    gte_gpf(1);
    EQ(D(MAC1), 0x800);
    EQ(D(MAC2), 0xFFFFF800);
    EQ(D(MAC3), 0x10);
    EQ(D(IR2), 0xFFFFF800);
    EQ(D(RGB2), 0x3C010080);
    EQ(C(FLAG), 0x00100000);
    /* lm = 1: IR2 = -800h -> 0 and FLAG.23 (+ bit 31, + FLAG.20): 80900000h */
    set_ir(0x1000, -0x1000, 0x20);
    gte_cmd(GTE_IMM(0x19, 0x3D, 1, 0, 0, 0, 1));
    EQ(D(IR2), 0);
    EQ(C(FLAG), (SIGN_BIT | 0x00900000));
    /* colour saturation both ways: IR = (7FFFh, 0, -10h), IR0 = 1000h, sf = 1: MAC1 = 7FFFh, MAC3 = -10h;
     * 7FFFh / 16 = 7FFh -> FFh (FLAG.21, red); 0 -> 0 (no flag); -10h / 16 = -1 -> 0 (FLAG.19, blue).
     * RGB2 = 3C0000FFh; FLAG = 00280000h */
    SETD(IR0, 0x1000);
    set_ir(0x7FFF, 0, -0x10);
    gte_gpf(1);
    EQ(D(RGB2), 0x3C0000FF);
    EQ(C(FLAG), 0x00280000);
    /* GPL sf = 1: (IR * IR0 + (MAC << 12)) >> 12 with MAC = (10h, 20h, -10h), IR = (1000h, 2000h, 400h), IR0 = 800h:
     * MAC1 = 10h + 800h = 810h; MAC2 = 20h + 1000h = 1020h; MAC3 = -10h + 200h = 1F0h. Colours 81h, 102h -> FFh
     * (FLAG.20), 1Fh: RGB2 = 3C1FFF81h. FLAG = 00100000h */
    pc_gte_reset();
    SETD(RGBC, 0x3C000000);
    SETD(IR0, 0x800);
    SETD(MAC1, 0x10);
    SETD(MAC2, 0x20);
    SETD(MAC3, 0xFFFFFFF0);
    set_ir(0x1000, 0x2000, 0x400);
    gte_gpl(1);
    EQ(D(MAC1), 0x810);
    EQ(D(MAC2), 0x1020);
    EQ(D(MAC3), 0x1F0);
    EQ(D(RGB2), 0x3C1FFF81);
    EQ(C(FLAG), 0x00100000);
    /* GPL sf = 0: MAC1 = 1000h * 800h + 10h = 800010h -> IR1 = 7FFFh, FLAG.24 */
    SETD(MAC1, 0x10);
    SETD(MAC2, 0);
    SETD(MAC3, 0);
    set_ir(0x1000, 0, 0);
    gte_gpl(0);
    EQ(D(MAC1), 0x800010);
    EQ(D(IR1), 0x7FFF);
    EQ(C(FLAG) & (1u << 24), 1u << 24);
    /* GPL sf = 1 overflows 44 bits internally (psx-spx: "44bit overflows can occur internally when sf=1"):
     * MAC1 = 7FFFFFFFh, IR1 = 7FFFh, IR0 = 1000h: (7FFFFFFFh << 12) + 7FFFh * 1000h = 7FFFFFFF000h + 7FFF000h =
     * 80007FFE000h > 7FFFFFFFFFFh: FLAG.30 [A: wrapped to 44 bits = 80007FFE000h - 2^44, >> 12 = -7FFF8002h ->
     * MAC1 = 80007FFEh; IR1 -> -8000h, FLAG.24; the colour is negative: FLAG.21].
     * FLAG = 30, 24, 21 + bit 31 = C1200000h */
    SETD(IR0, 0x1000);
    SETD(MAC1, 0x7FFFFFFF);
    set_ir(0x7FFF, 0, 0);
    gte_gpl(1);
    EQ(D(MAC1), (SIGN_BIT | 0x00007FFE));
    EQ(D(IR1), 0xFFFF8000);
    EQ(C(FLAG), 0xC1200000);
    /* the reviewer's case, GPL sf = 0, MAC1 = 7FFFFFFFh, IR0 = IR1 = 1: MAC1 = 1 * 1 + 7FFFFFFFh = 80000000h, which is
     * -2^31 in the signed 32-bit register. IR1 comes from that value: -8000h (lm = 0), FLAG.24. The colour FIFO takes
     * MAC1 / 16 = -8000000h -> 0, FLAG.21 (red). MAC2 = MAC3 = 0 and IR2 = IR3 = 0. RGB2 = 3C000000h.
     * FLAG = 24, 21 + bit 31 = 81200000h. */
    pc_gte_reset();
    SETD(RGBC, 0x3C000000);
    SETD(IR0, 1);
    SETD(MAC1, 0x7FFFFFFF);
    set_ir(1, 0, 0);
    gte_gpl(0);
    EQ(D(MAC1), SIGN_BIT);
    EQ(D(IR1), 0xFFFF8000);
    EQ(D(RGB2), 0x3C000000);
    EQ(C(FLAG), 0x81200000);
    /* and the largest value that still fits: MAC1 = 7FFFFFFEh: 1 + 7FFFFFFEh = 7FFFFFFFh, IR1 = 7FFFh (FLAG.24), the
     * red colour 7FFFFFFFh / 16 = 7FFFFFFh -> FFh (FLAG.21): RGB2 = 3C0000FFh, FLAG = 81200000h */
    SETD(MAC1, 0x7FFFFFFE);
    set_ir(1, 0, 0);                            /* the first command left IR1 = -8000h */
    gte_gpl(0);
    EQ(D(MAC1), 0x7FFFFFFF);
    EQ(D(IR1), 0x7FFF);
    EQ(D(RGB2), 0x3C0000FF);
    EQ(C(FLAG), 0x81200000);
}

/* ---- command words ------------------------------------------------------------------------------------------- */

/* Behaviours measured on PCSX-Redux where psx-spx is silent (docs/pc-port/gte.md "GTE", "Measured against PCSX-Redux"). Every
 * expected value is derived by hand below. */
static void test_measured(void) {
    /* (1) the 44-bit overflow is checked after each addition, and the running value wraps to 44 bits. MVMVA sf = 0, cv = TR:
     * TRX = 7FFFFFFFh * 1000h = 7FFFFFFF000h = 2^43 - 1000h (no overflow); + RT11 * VX = 1000h * 1 = 2^43: positive
     * overflow (FLAG.30), wrapped to -2^43; + RT12 * VY = -1000h * 2 = -2000h: -2^43 - 2000h is below -2^43: negative
     * overflow (FLAG.27), wrapped to 2^43 - 2000h = 7FFFFFFE000h. (The sum of everything, 2^43 - 2000h, overflows nothing: a
     * check of the total alone would give FLAG = 0.) MAC1 = low 32 bits of 7FFFFFFE000h = FFFFE000h = -2000h, IR1 = -2000h.
     * FLAG = 30, 27 + bit 31 = C8000000h. */
    pc_gte_reset();
    SETC(RT, pair(0x1000, -0x1000));
    SETC(TRX, 0x7FFFFFFF);
    set_vec(0, 1, 2, 0);
    gte_mvmva(0, 0, 0, 0, 0);
    EQ(D(MAC1), 0xFFFFE000);
    EQ(D(IR1), 0xFFFFE000);
    EQ(D(MAC2), 0);
    EQ(C(FLAG), 0xC8000000);

    /* (2) SZ3 of RTPS is the 44-bit MAC3 total SAR 12, not the 32-bit MAC3: sf = 0, TRZ = 100000h (2^20), nothing else:
     * the total is 2^20 * 1000h = 2^32, MAC3 = 0, IR3 = 0; SZ3 = 2^32 >> 12 = 100000h -> FFFFh (FLAG.18); FLAG.22 as well
     * (100000h is outside IR3's range). H = 0, SZ3 = FFFFh: n = 0, SX2 = SY2 = 0, MAC0 = IR0 = 0.
     * FLAG = 22, 18 + bit 31 = 80440000h. */
    pc_gte_reset();
    SETC(TRZ, 0x100000);
    pc_gte_cmd(0x000001);                       /* RTPS, sf = 0 (gte_rtps() is sf = 1) */
    EQ(D(MAC3), 0);
    EQ(D(IR3), 0);
    EQ(D(SZ3), 0xFFFF);
    EQ(C(FLAG), SIGN_BIT | 0x440000);

    /* (3) SX2 comes from the full MAC0 total, not the stored 32-bit MAC0: sf = 1, TRX = 7FFFh (MAC1 = IR1 = 7FFFh), SZ3 = 0
     * and H = 0 (H >= SZ3 * 2: overflow, n = 1FFFFh, FLAG.17). MAC0 = 1FFFFh * 7FFFh = 7FFFh * 20000h - 7FFFh =
     * FFFE0000h - 7FFFh = FFFD8001h = 4294606849, above 7FFFFFFFh: FLAG.16; SX2 = 4294606849 >> 16 = FFFDh = 65533 ->
     * 3FFh (FLAG.14); as the stored 32-bit value (-360447) it would be -6 and not saturate. SY2: 1FFFFh * 0 + 0 = 0. DQ: 1FFFFh * 0 + 0 = 0.
     * FLAG = 17, 16, 14 + bit 31 = 80034000h; SXY2 = 000003FFh. */
    pc_gte_reset();
    SETC(TRX, 0x7FFF);
    gte_rtps();
    EQ(D(IR1), 0x7FFF);
    EQ(D(SXY2), 0x000003FF);
    EQ(C(FLAG), SIGN_BIT | 0x034000);

    /* (4) RTPT: only the last vertex's depth cue (MAC0, IR0, FLAG.12/15/16) counts. sf = 1, RT33 = 1000h (the z of the
     * vertex), H = 100h, DQA = 100h, DQB = 0, V0 = V1 = (0, 0, 0), V2 = (0, 0, 1000h). Vertices 0 and 1: SZ3 = 0 -> division
     * overflow (n = 1FFFFh, FLAG.17); a depth cue there would be 1FFFFh * 100h = 1FFFF00h >> 12 = 1FFFh > 1000h (FLAG.12).
     * Vertex 2: SZ3 = 1000h, n close to 1000h, MAC0 close to 100000h, IR0 close to 100h: in range. FLAG = 17 + bit 31 =
     * 80020000h (no FLAG.12). */
    pc_gte_reset();
    SETC(RT + 4, 0x1000);                       /* RT33 */
    SETC(HREG, 0x100);
    SETC(DQA, 0x100);
    set_vec(0, 0, 0, 0);
    set_vec(1, 0, 0, 0);
    set_vec(2, 0, 0, 0x1000);
    gte_rtpt();
    EQ(C(FLAG), SIGN_BIT | 0x020000);
    check_eq(D(IR0) >= 0xF0 && D(IR0) <= 0x110, 1, "IR0 near 100h", __LINE__);

    /* (5) the far colour bug (cv = 2): the IR saturation flag of the first stage, FC * 1000h + the first product, is checked
     * as lm = 0 whatever lm is; the result is the last two products. sf = 0, lm = 1, M11 = -1, V0.x = 100h, RFC = 0: the
     * first stage is 0 + (-100h) = -100h: with lm = 0 in range (no flag; with lm = 1 it would set FLAG.24). Stage two: 0.
     * MAC1 = IR1 = 0, FLAG = 0. */
    pc_gte_reset();
    SETC(RT, 0xFFFF);                           /* M11 = -1, M12 = 0 */
    set_vec(0, 0x100, 0, 0);
    gte_mvmva(0, 0, 0, 2, 1);
    EQ(D(MAC1), 0);
    EQ(D(IR1), 0);
    EQ(C(FLAG), 0);
    /* and a first stage above the range: RFC = 8 (8 * 1000h = 8000h) + M11 * V0.x = 1 * 100h = 8100h > 7FFFh: FLAG.24 */
    SETC(RT, 1);
    SETC(RFC, 8);
    gte_mvmva(0, 0, 0, 2, 0);
    EQ(D(MAC1), 0);
    EQ(D(IR1), 0);
    EQ(C(FLAG), 0x81000000);
}

static void test_unnamed_commands(void) {
    /* psx-spx's opcode summary lists the real command numbers without a name as "N/A" (no behaviour given), except
     * 00h, which it describes only as "modifies similar registers than RTPS..." without a formula. That is too vague to
     * implement: DEPARTURE from the (vague) text, every such number, 00h included, is a no-op that leaves every
     * register unchanged, FLAG included (it is not reset). Measured: PCSX-Redux changes no register either but raises a
     * ReservedInstruction exception (docs/pc-port/gte.md, "GTE"). This test pins the no-op, it is not a conformance check of 00h. */
    static const unsigned named[] = {0x01, 0x06, 0x0C, 0x10, 0x11, 0x12, 0x13, 0x14, 0x16, 0x1B, 0x1C, 0x1E, 0x20,
                                     0x28, 0x29, 0x2A, 0x2D, 0x2E, 0x30, 0x3D, 0x3E, 0x3F};
    int unknown = 0, changed = 0;
    for (unsigned op = 0; op < 64; op++) {
        int isnamed = 0;
        for (unsigned i = 0; i < sizeof named / sizeof named[0]; i++)
            isnamed |= named[i] == op;
        if (isnamed)
            continue;
        mvmva_setup();
        SETC(FLAG, 0x00040000);
        uint32_t before[64], after[64];
        pc_gte_get_regs(before);
        gte_cmd(GTE_IMM(0x01, op, 1, 0, 0, 0, 0));
        gte_cmd(GTE_IMM(0x1F, op, 0, 3, 3, 3, 1));
        pc_gte_get_regs(after);
        unknown++;
        changed += memcmp(before, after, sizeof before) != 0;
    }
    EQ(unknown, 64 - 22);
    EQ(changed, 0);
    EQ(pc_gte_decode(0x4B38041C & 0x1FFFFFF).op, 0x1C);
    EQ(pc_gte_decode(0x4A4DA412 & 0x1FFFFFF).mx, 2);
    EQ(pc_gte_decode(0x4A4DA412 & 0x1FFFFFF).v, 3);
    EQ(pc_gte_decode(0x4A4DA412 & 0x1FFFFFF).cv, 1);
    EQ(pc_gte_decode(0x4A4DA412 & 0x1FFFFFF).lm, 1);
    EQ(pc_gte_decode(0x4A4DA412 & 0x1FFFFFF).sf, 1);
    /* the macros encode what gte_macros.inc's comments say */
    EQ(GTE_IMM(0x01, 0x01, 1, 0, 0, 0, 0), 0x180001);
    EQ(GTE_IMM(0x04, 0x12, 1, 2, 3, 1, 1), 0x4DA412);
}

#ifdef PC_PRECISE_RECORD_H
static void project_triangle(void) {
    pc_gte_reset();
    set_scaled_identity(RT, 4096);
    SETC(HREG, 512);
    SETC(OFX, 0x4000);
    set_vec(0, 3, -1, 1024);
    set_vec(1, 4, 1, 2048);
    set_vec(2, 8, 2, 4096);
    gte_rtpt();
    for (unsigned i = 0; i < 3; i++)
        pc_gte_swc2(SXY0 + i, ps1ram + 4 * i);
}

static uint32_t ram_hash(void) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < PS1_RAM_SIZE; i++)
        h = (h ^ ps1ram[i]) * 16777619u;
    return h;
}

/* Identical RTPT inputs must leave identical packets and GTE registers
 * on every pass. Only the external lookup table may differ. */
static void test_record_twins(void) {
    uint32_t seed = 0x5eed1234, result[2][74];
    for (int pass = 0; pass < 256; pass++) {
        int xy[6];
        for (int i = 0; i < 6; i++) {
            seed = seed * 1664525u + 1013904223u;
            xy[i] = (int)(seed >> 20) - 2048;
        }
        for (int on = 0; on < 2; on++) {
            uint32_t *p = result[on], centre;
            memset(p, 0, sizeof result[on]);
            pc_precise_enable(on);
            pc_gte_reset();
            set_scaled_identity(RT, 4096);
            SETC(HREG, 512);
            for (int i = 0; i < 3; i++)
                set_vec(i, xy[2*i], xy[2*i+1], 768);
            gte_rtpt();
            pc_gte_swc2(SXY0, p + 2);
            pc_gte_swc2(SXY1, p + 8);
            pc_gte_swc2(SXY2, &centre);
            p[4] = (p[2] & 0xffff0000u) | (p[8] & 65535);
            p[6] = (p[8] & 0xffff0000u) | (p[2] & 65535);
            PC_HOOK(precise_splice, p);
            p[0] = centre;
            PC_HOOK(precise_copy, p, &centre);
            for (int i = 0; i < 32; i++) {
                p[10+i] = D(i);
                p[42+i] = C(i);
            }
        }
        if (memcmp(result[0], result[1], sizeof result[0])) {
            fprintf(stderr, "recorder twins first difference pass %d\n", pass);
            EQ(1, 0);
            break;
        }
    }
    pc_precise_enable(0);
}

static void test_packet_records(void) {
    PcVertex v = {0};
    uint32_t ctrl[32] = {0};
    uint32_t p[10] = {0}, c = 0x30001, saved[10];
    int64_t view[3] = {0, 0, 4096 * 512}, input[3] = {5, 6, 7};
    int evaluated = 0;
    PC_HOOK(precise_copy, p + ++evaluated, p);
    PC_HOOK(precise_splice, p + ++evaluated);
    PC_HOOK(precise_reflect, p + ++evaluated, &c);
    EQ(evaluated, 0);
    EQ(pc_history_enable(true), 1);     /* the record goes on with it; its samples number the projected corners */
    pc_history_begin();
    /* Half-pixel inputs (-2.5,1.5), (4.5,5.5) and (1.5,3.5). */
    p[2] = 0x1fffd;
    p[4] = 0x10004;
    p[6] = 0x5fffd;
    p[8] = 0x50004;
    memcpy(saved, p, sizeof p);
    pc_hook_precise_project(view, 32768, -5, 3, ctrl, p[2], input, 0);
    pc_hook_precise_project(view, 32768, 9, 11, ctrl, p[8], input, 0);
    pc_hook_precise_project(view, 32768, 3, 7, ctrl, c, input, 0);
    pc_hook_precise_store(12, p + 2, p[2]);
    pc_hook_precise_store(13, p + 8, p[8]);
    pc_hook_precise_store(14, &c, c);
    PC_HOOK(precise_splice, p);
    EQ(pc_precise_lookup(p + 2, p[2], &v), 1);
    EQ(v.projection == 1 && v.number == 1 && v.input[0] == 5, 1);
    EQ(pc_precise_lookup(p + 4, p[4], &v), 1);
    EQ(v.x == 4.5 && v.y == 1.5 && v.view[2] == 512, 1);
    EQ(v.projection | v.number | (unsigned)v.input[0], 0);
    EQ(pc_precise_lookup(p + 6, p[6], &v), 1);
    EQ(v.x == -2.5 && v.y == 5.5 && v.view[2] == 512, 1);
    EQ(v.projection | v.number | (unsigned)v.input[0], 0);
    EQ(memcmp(saved, p, sizeof p), 0);
    p[4] = p[8];
    pc_hook_precise_store(13, p + 4, p[4]);
    p[6] = 0x1fffe;
    p[8] = 0x50005;
    PC_HOOK(precise_reflect, p, &c);
    EQ(pc_precise_lookup(p + 6, p[6], &v), 1);
    EQ(v.x == -1.5 && v.y == 1.5 && v.view[2] == 512, 1);
    EQ(v.projection | v.number | (unsigned)v.input[0], 0);
    EQ(pc_precise_lookup(p + 8, p[8], &v), 1);
    EQ(v.x == 5.5 && v.y == 5.5 && v.view[2] == 512, 1);
    EQ(v.projection | v.number | (unsigned)v.input[0], 0);
    c++;
    PC_HOOK(precise_reflect, p, &c);
    EQ(pc_precise_lookup(p + 8, p[8], &v), 0);
    pc_history_enable(false);
}

static void test_record(void) {
    test_record_twins();
    test_packet_records();
    static uint8_t before[PS1_RAM_SIZE];
    PcVertex v = {0};
    uint32_t word;
    uint8_t saved[12];
    memcpy(saved, ps1ram, sizeof saved);
    project_triangle();
    EQ(pc_precise_lookup(ps1ram, D(SXY0), &v), 0);
    memcpy(before, ps1ram, sizeof before);
    uint32_t off = ram_hash();
    memcpy(ps1ram, saved, sizeof saved);
    pc_precise_enable(1);
    project_triangle();
    EQ(ram_hash(), off);
    EQ(memcmp(before, ps1ram, sizeof before), 0);
    /* H/Z = 1/2, 1/4, 1/8. Last two vertices pack identically. */
    EQ(pc_precise_lookup(ps1ram, D(SXY0), &v), 1);
    EQ(v.x == 1.75 && v.y == -0.5 && v.view[2] == 1024, 1);
    EQ(D(SXY1), D(SXY2));
    EQ(pc_precise_lookup(ps1ram + 4, D(SXY1), &v), 1);
    EQ(v.view[2] == 2048, 1);
    SETC(TRX, 7);
    pc_gte_swc2(SXYP, &word);
    EQ(pc_precise_lookup(&word, word, &v), 1);
    EQ(v.view[2] == 4096 && v.transform[TRX] == 0, 1);
    PC_HOOK(precise_copy, &word, ps1ram + 4);
    EQ(pc_precise_lookup(&word, word, &v), 1);
    EQ(v.view[2] == 2048, 1);
    PC_HOOK(precise_copy, &word, ps1ram);
    EQ(pc_precise_lookup(&word, word, &v), 0);
    pc_gte_swc2(SXYP, &word);
    EQ(pc_precise_lookup(&word, word ^ 1, &v), 0);
    SETD(SXYP, word);
    pc_gte_swc2(SXY2, &word);
    EQ(pc_precise_lookup(&word, word, &v), 0);
    pc_gte_swc2(SXY1, &word);
    EQ(pc_precise_lookup(&word, word, &v), 1);
    EQ(v.view[2] == 4096, 1);
    gte_rtps();
    pc_gte_swc2(SXY2, &word);
    EQ(pc_precise_lookup(&word, word, &v), 1);
    EQ(v.x == 5.25 && v.view[0] == 10 && v.transform[TRX] == 7, 1);
    g_scratch[2]++;
    EQ(pc_precise_lookup(&word, word, &v), 1);
    g_scratch[0] ^= 1;
    EQ(pc_precise_lookup(&word, word, &v), 0);
    pc_gte_swc2(SXY2, &word);
    EQ(pc_precise_lookup(&word, word, &v), 0);
    g_scratch[0] ^= 1;
    g_scratch[2]--;
    pc_precise_enable(0);
    memcpy(ps1ram, saved, sizeof saved);
}

/* Optional synthetic CPU time per pass, excluding renderer lookups. */
static void benchmark_record(void) {
    static uint32_t words[3072];
    project_triangle();
    for (int run = 0; run < 4; run++) {
        pc_precise_enable(run & 1);
        clock_t start = clock();
        for (int frame = 0; frame < 500; frame++) {
            g_scratch[0] ^= 1;
            for (int i = 0; i < 3072; i += 3) {
                gte_rtpt();
                for (int j = 0; j < 3; j++)
                    pc_gte_swc2(SXY0 + j, &words[i + j]);
            }
        }
        printf("3072 vertices, record %s, %.2f us/frame\n", run & 1 ? "on" : "off",
               (clock() - start) * 1e6 / CLOCKS_PER_SEC / 500);
    }
    pc_precise_enable(0);
}
#endif

int gte_replay(const char *in_path, const char *out_path);      /* replay.c */

int main(int argc, char **argv) {
#ifdef PC_PRECISE_RECORD_H
    if (argc == 2 && strcmp(argv[1], "--bench-record") == 0) {
        benchmark_record();
        return 0;
    }
#endif
    if (argc == 4 && strcmp(argv[1], "--replay") == 0)
        return gte_replay(argv[2], argv[3]);
    if (argc != 1) {
        fprintf(stderr, "usage: pc_gtetest [--replay IN OUT]\n");
        return 2;
    }
    test_sign_extension();
    test_sxyp();
    test_irgb_orgb();
    test_lzcs_lzcr();
    test_control_registers();
    test_flag_register();
    test_memory_forms();
    test_raw_state();
    test_unr_table();
    test_division();
    test_rtps();
    test_rtps_flags();
    test_rtpt();
    test_nclip();
    test_avsz();
    test_mvmva_grid();
    test_mvmva_details();
    test_mvmva_32bit_cut();
    test_sqr();
    test_op();
    test_ncs_nct();
    test_ncc();
    test_ncd();
    test_depth_cue();
    test_gpf_gpl();
    test_measured();
    test_unnamed_commands();
#ifdef PC_PRECISE_RECORD_H
    test_record();
#endif
    if (n_failed != 0) {
        printf("pc-gtetest: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-gtetest: PASS (%d checks)\n", n_checks);
    return 0;
}
