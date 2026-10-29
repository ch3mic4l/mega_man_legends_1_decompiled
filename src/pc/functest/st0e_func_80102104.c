/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80102104` of the st0e overlay (src/ovl/st0e/text_8010148C.c; the C symbol of the PC build is st0e__func_80102104): a stage object's set-up.
 * The asm (func_80102104.s of the matching build's split, 208 bytes), in order, on the record `r` (a0):
 *   - r+0x54 = 0, r+0x58 = 0 (halfwords); func_8002F9C4(r, 0), with r+0x00 |= 2 (byte) in the call's delay slot, so the call already sees it;
 *   - r+0x158 = 0x02000200, r+0x15C = 0x200 (words); h = the byte at 8(P), P = ((u32 *)D_80098844)[r+0x02] (the table D_80098844 points to, indexed by the record's byte at +2);
 *   - r+0x15E = 0x4210 (halfword); r+0x08 = 1, r+0x74 = 1 (bytes); r+0x78 = r+0x10 = the address D_801102C8 (words); r+0xAC = 0 (byte); r+0x6E = r+0xB0 = r+0xB2 = h (halfwords);
 *   - func_800322A8(r, 0, 0); r+0x46 = r+0x44 = r+0x48 = 0, r+0x4E = 0x30 (halfwords); then it tail-calls func_801021D4 (a0 = r only; a1/a2 are whatever the caller left, the handler ignores both).
 *
 * Expectations. The three callees are recording doubles (wraps.h: the generic hook ft_gen_hook, FTG_F9C4, FTG_22A8, and FTG_ST0E_21D4, an FTG_D double of the overlay's own C function; the real
 * callees do not run). Each call is logged with its arguments (pointers as ps1ram offsets) and a snapshot of the record at that moment. (1) `model()`: the asm above in its order on a copy of
 * the image; the log and the whole of ps1ram and of the scratchpad after the C must equal the model's. (2) By construction (independent of the model): the values read straight from the
 * record. Flawed models (each must be rejected on at least three cases): the first byte stored after the first call, the halfwords before the first call stored after it, the second call's
 * arguments, the calls in another order, h from another table slot, h from another byte, the address stored off by 4, a wrong constant, the f4E constant, h left out of one halfword, h stored after
 * the second call, a stray store. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st0e__func_80102104(StgRec *arg0, s32 arg1, s32 arg2);
extern u8 D_801102C8[];

#define REC 0x001F2000u  /* the record (a synthetic offset in ps1ram) */
#define SZ_R 0x170u
#define TBLP 0x00098844u /* D_80098844: the pointer to the table */
#define TBL 0x001F3000u  /* the table: 256 words */
#define ENT 0x001F4000u  /* the entries, 0x10 bytes each */
#define MAXCALL 4
#define NFLAW 13

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
} Call;
typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

static const char *const FLAW_NAME[NFLAW] = {"none", "first byte stored after the call", "halfwords stored after the call", "second call's arguments", "calls swapped", "h from another slot", "h from another byte",
                                             "address off by 4", "wrong word constant", "wrong f4E", "h left out of f6E", "h stored after the second call", "stray store"};

static u8 base_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
static Log *curlog;
static int flaw, ncases, rejected[NFLAW];
static u32 rng_state = 0x102104u;

static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static void w32(u32 off, u32 v) { memcpy(ps1ram + off, &v, 4); }
static void w16(u32 off, u32 v) { u16 h = (u16)v; memcpy(ps1ram + off, &h, 2); }
static void w8(u32 off, u32 v) { ps1ram[off] = (u8)v; }
static u32 r32(u32 off) { u32 v; memcpy(&v, ps1ram + off, 4); return v; }
static u32 r16(u32 off) { u16 v; memcpy(&v, ps1ram + off, 2); return v; }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL) {
        return 0;
    }
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void call(int kind, long long a, long long b, long long c) {
    Call *r;

    if (curlog->n >= MAXCALL) {
        curlog->n++;
        return;
    }
    r = &curlog->c[curlog->n++];
    r->kind = kind;
    r->v[0] = a;
    r->v[1] = b;
    r->v[2] = c;
    memcpy(r->rec, ps1ram + REC, SZ_R);
}

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_F9C4) {
        call(kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), c);
    } else {
        call(kind, hoff((const void *)(intptr_t)a), b, c);
    }
    return 0;
}

static void model(void) {
    u32 h, tp, ent;

    w16(REC + 0x54, 0);
    w16(REC + 0x58, 0);
    if (flaw == 2) {
        w16(REC + 0x54, 0xFFFF);
    }
    if (flaw != 1) {
        w8(REC + 0x00, ps1ram[REC + 0x00] | 2);
    }
    if (flaw == 4) {
        call(FTG_22A8, REC, 0, 0);
    } else {
        call(FTG_F9C4, REC, 0, 0);
    }
    if (flaw == 1) {
        w8(REC + 0x00, ps1ram[REC + 0x00] | 2);
    }
    if (flaw == 2) {
        w16(REC + 0x54, 0);
    }
    w32(REC + 0x158, flaw == 8 ? 0x02000201u : 0x02000200u);
    w32(REC + 0x15C, 0x200);
    tp = r32(TBLP);
    tp = r32(tp - PS1_A(ps1ram) + 4 * (ps1ram[REC + 2] ^ (flaw == 5 ? 1u : 0u)));
    ent = tp - PS1_A(ps1ram);
    h = ps1ram[ent + (flaw == 6 ? 9u : 8u)];
    w16(REC + 0x15E, 0x4210);
    w8(REC + 0x08, 1);
    w8(REC + 0x74, 1);
    w32(REC + 0x78, PS1_A(D_801102C8) + (flaw == 7 ? 4u : 0u));
    w32(REC + 0x10, PS1_A(D_801102C8));
    w8(REC + 0xAC, 0);
    w16(REC + 0x6E, flaw == 10 ? 0 : h);
    if (flaw != 11) {
        w16(REC + 0xB0, h);
        w16(REC + 0xB2, h);
    }
    if (flaw == 4) {
        call(FTG_F9C4, REC, 0, 0);
    } else {
        call(FTG_22A8, REC, 0, flaw == 3 ? 1 : 0);
    }
    if (flaw == 11) {
        w16(REC + 0xB0, h);
        w16(REC + 0xB2, h);
    }
    w16(REC + 0x46, 0);
    w16(REC + 0x44, 0);
    w16(REC + 0x48, 0);
    w16(REC + 0x4E, flaw == 9 ? 0x31 : 0x30);
    if (flaw == 12) {
        w8(REC + 0x170, 0x5A);
    }
    call(FTG_ST0E_21D4, REC, 0, 0);
}

static void setup(u32 f02) {
    u32 i;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    w32(TBLP, PS1_A(ps1ram + TBL));
    for (i = 0; i < 256; i++) {
        w32(TBL + 4 * i, PS1_A(ps1ram + ENT + 0x10 * i));
    }
    w8(REC + 2, f02);
}

static int logs_equal(const Log *a, const Log *b) {
    u32 i;

    if (a->n != b->n || a->n > MAXCALL) {
        return 0;
    }
    for (i = 0; i < a->n; i++) {
        if (a->c[i].kind != b->c[i].kind || memcmp(a->c[i].v, b->c[i].v, sizeof(a->c[i].v)) != 0 || memcmp(a->c[i].rec, b->c[i].rec, SZ_R) != 0) {
            return 0;
        }
    }
    return 1;
}

static void check_case(u32 f02) {
    u32 f, ent;

    setup(f02);
    memset(&c_log, 0, sizeof(c_log));
    curlog = &c_log;
    ft_gen_hook = gen;
    st0e__func_80102104((StgRec *)(ps1ram + REC), 0, 0);
    ft_gen_hook = NULL;
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);
    /* by construction, straight from the record */
    ent = r32(r32(TBLP) - PS1_A(ps1ram) + 4 * f02) - PS1_A(ps1ram);
    FT_CHECK(r32(REC + 0x158) == 0x02000200u && r16(REC + 0x15C) == 0x200u && r16(REC + 0x15E) == 0x4210u);
    FT_CHECK(r32(REC + 0x78) == PS1_A(D_801102C8) && r32(REC + 0x10) == PS1_A(D_801102C8));
    FT_CHECK(r16(REC + 0x6E) == ps1ram[ent + 8] && r16(REC + 0xB0) == ps1ram[ent + 8] && r16(REC + 0xB2) == ps1ram[ent + 8]);
    FT_CHECK(r16(REC + 0x4E) == 0x30u && r16(REC + 0x44) == 0 && r16(REC + 0x46) == 0 && r16(REC + 0x48) == 0 && r16(REC + 0x54) == 0 && r16(REC + 0x58) == 0);
    FT_CHECK(ps1ram[REC + 0x08] == 1 && ps1ram[REC + 0x74] == 1 && ps1ram[REC + 0xAC] == 0 && (ps1ram[REC] & 2) != 0);
    FT_CHECK(c_log.n == 3 && c_log.c[0].kind == FTG_F9C4 && c_log.c[1].kind == FTG_22A8 && c_log.c[2].kind == FTG_ST0E_21D4);
    for (f = 0; f < NFLAW; f++) {
        int same;

        flaw = (int)f;
        setup(f02);
        memset(&m_log, 0, sizeof(m_log));
        curlog = &m_log;
        model();
        memcpy(m_ram, ps1ram, PS1_RAM_SIZE);
        same = logs_equal(&c_log, &m_log) && memcmp(c_ram, m_ram, PS1_RAM_SIZE) == 0 && memcmp(c_scr, g_scratch, PS1_SCRATCH_SIZE) == 0;
        if (f == 0) {
            if (!same) {
                fprintf(stderr, "st0e func_80102104 (f02 %u): the C differs from the asm model (calls %u/%u)\n", f02, c_log.n, m_log.n);
            }
            FT_CHECK(same);
        } else if (!same) {
            rejected[f]++;
        }
    }
    ncases++;
}

void functest_st0e_func_80102104(void) {
    u32 i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    for (i = 0; i < 256; i++) {
        check_case(i);
    }
    for (i = 0; i < 1500; i++) {
        u32 j, w;

        for (j = 0; j < SZ_R; j += 4) {
            w = rng();
            memcpy(base_ram + REC + j, &w, 4);
        }
        for (j = 0; j < 0x1000; j += 4) {
            w = rng();
            memcpy(base_ram + ENT + j, &w, 4);
        }
        check_case(rng() & 0xFFu);
    }
    FT_CHECK(ft_gen_hook == NULL);
    printf("func_80102104: %d cases; flawed models rejected:", ncases);
    for (i = 1; i < NFLAW; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    for (i = 1; i < NFLAW; i++) {
        if (rejected[i] < 3) {
            fprintf(stderr, "func_80102104: the flawed model \"%s\" was rejected only %d times\n", FLAW_NAME[i], rejected[i]);
        }
        FT_CHECK(rejected[i] >= 3);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
