/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, flag numbers, scratchpad offsets and masks derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80100524` of the st03 overlay (src/ovl/st03/text.c; the C symbol of the PC build is st03__func_80100524; m7-card-t9i).
 * It sets up the draw parameters of the title controller's entry D_800C1B61 selects (the sibling of st05's func_801008F4, whose test is st05_func_801008F4_dbl.c).
 * All six callees are replaced by **recording doubles** (test doubles of pc_functest, not the production functions; the hooks are NULL outside this test):
 *   func_80022FD4 (the table), func_8001DA58 (flag query), func_8002EA50 (spawn list), func_800371A0 (block and record), func_8005DC10 (mode) and the asm
 *   func_801007B4 (C since the commit after this one's, but in the same translation unit, so tools/pc/configure_pc.py FUNCTEST_OVL_DOUBLES weakens it and wraps.c defines
 *   the strong st03__func_801007B4: the generic hook, FTG_ST03_7B4).
 * Every double logs one record at entry: the kind, both arguments (a pointer as the RAM offset it points to), a snapshot of the state the asm's stores and the callee's reads
 * depend on (scratchpad 0x40..0x57, the three Game_work bytes D_800C1B89..8B, D_800B55FE, the player record's byte 0 and byte 0x44E, D_800C1B61, D_800C1B62, D_800C356D) and
 * the bytes the production callee reads (the 44-byte table, the 40-byte spawn list, the 256-byte block and the 40-byte record), then performs the case's scripted effect (a
 * store into the image, "the callee changed this byte": D_800C1B61 or D_800C1B62 after the n-th call of a kind) and returns the case's scripted value (the flag query of a flag
 * number: any nonzero pattern is true). The doubles have no other effect, so the whole image after the C run is the function's own stores and the scripted ones.
 *
 * The expectation is `model()`, the asm of func_80100524 step by step in its order (func_80100524.s of the matching build's split) on a copy of the start image, with its
 * registers: **the entry byte is loaded into t0 after func_80022FD4 and the branch tests use t0**; the tables after the branch read it again (the flag queries may have
 * changed it), and the block and record indices read it again after func_8002EA50. D_800C1B62 is loaded once, signed, after the draw parameters. It makes the same calls through
 * the same record function, so the call log (count, order, arguments, snapshots) and the final 2 MiB image and scratchpad must equal the C run's.
 *
 * Independent of the model, `literal rows` state the expected call list (kind, arguments), the scratchpad 0x40..0x57 and the state bytes by literal numbers and require the
 * rest of the image to be unchanged. Flawed models (the controls: a cached entry byte after the queries or after func_8002EA50, the branches of D_800C1B62 swapped, flag 0x1A
 * and 3 swapped, the 0x1A branch of entry 1 also asking flag 3, the |= 3 turned into |= 1, a wrong byte 0x44E value for entries 0 and 2 or for the others, an unsigned
 * `place`, the wrong Game_work bytes, two calls swapped, a call missing, a stray RAM store and a stray scratchpad store) run on the same cases and **must each be rejected** at
 * least once; the unflawed model must never be. The entry byte takes 0..8, 0x7F, 0x80, 0xFE and 0xFF (negative values reach the table rows before the first), D_800C1B62 any
 * byte. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void st03__func_80100524(void);

#define O_IDX 0x000C1B61u
#define O_B62 0x000C1B62u
#define O_PLACE 0x000C356Du
#define O_89 0x000C1B89u /* D_800C1B89, 8A, 8B */
#define O_PL 0x000B51B0u /* the player record: byte 0 and byte 0x44E, which is D_800B55FE (0xB51B0 + 0x44E) */
#define O_55FE (O_PL + 0x44Eu)
#define O_T146 0x001146C4u /* five words: the tables func_80022FD4 gets */
#define O_T491 0x00114918u /* five words: the spawn lists */
#define O_T4B7 0x00114B7Cu /* five words */
#define O_REC 0x00114BA0u  /* five 40-byte records */
#define O_BLK 0x00114D08u  /* the blocks (8 bytes apart in the index) */
#define O_BIDX 0x00114F08u /* five words: the block index */
#define O_T4 0x00164004u   /* five 8-byte entries x, y, w, h, word */

enum { K_Q = 1, K_22, K_EA, K_71, K_DC, K_7B, K_N };

typedef struct {
    u32 kind, a, b;
    u8 st[40];
    u8 mem[0x130];
} Call;

#define MAXCALL 12
typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    u32 kind, nth, off; /* after the nth (0-based) call of `kind`, store `val` at ps1ram[off] */
    u8 val;
} Mut;

typedef struct {
    const char *name;
    u8 idx, b62, place;
    u32 q[2]; /* the flag queries' answers: 0x1A, 3 */
    Mut mut[3];
    u32 nmut;
} Case;

enum {
    F_NONE, F_CACHE_IDX, F_CACHE_IDX2, F_B62_SWAP, F_Q_SWAP, F_Q3_ALWAYS, F_OR1, F_E0_ZERO, F_DEF_ONE, F_PLACE_U, F_89_WRONG, F_ORDER, F_NO_DC, F_NO_7B, F_STRAY_RAM, F_STRAY_SCR,
    F_B1_NO_8B, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "cached entry byte (tables after the queries)", "cached entry byte (after func_8002EA50)", "D_800C1B62 branches swapped",
                                               "flags 0x1A and 3 swapped", "flag 3 also asked after 0x1A", "|= 1", "entry 0/2 byte 0x44E zero", "default byte 0x44E one",
                                               "unsigned place", "Game_work byte 0x89 wrong", "calls swapped (800371A0 before 8002EA50)", "func_8005DC10 never called",
                                               "func_801007B4 never called", "stray RAM store", "stray scratchpad store", "entry 1 (b62 != 0) leaves 0x8B"};

static u8 init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 nth_of[K_N];
static int flaw;

static u32 rng_state = 0x100524u;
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
static void fill_random(u32 off, u32 len) {
    u32 i;

    for (i = 0; i < len; i++) {
        ps1ram[off + i] = (u8)rng();
    }
}
static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}
static s32 sb(u32 off) { return (s8)ps1ram[off]; }
#define SCR(off) ((u8 *)MEMMAP_PTR(SCRATCHPAD(off)))
/* a table word taken as the address the callee gets: the RAM offset it names (KSEG0 and KSEG1 mirror) */
static u32 poff(u32 word) { return word & 0x1FFFFFu; }

static void snap(u8 *dst, u32 from, u32 len) {
    if (from != 0xFFFFFFFFu && from + len <= PS1_RAM_SIZE) {
        memcpy(dst, ps1ram + from, len);
    }
}

/* the one record function of the doubles and of the model: log the call, apply the scripted effect, return the scripted value */
static s32 call(u32 kind, u32 a, u32 b) {
    Call *c;
    u32 n = nth_of[kind]++, i;

    if (curlog->n < MAXCALL) {
        c = &curlog->c[curlog->n];
        memset(c, 0, sizeof(*c));
        c->kind = kind;
        c->a = a;
        c->b = b;
        memcpy(c->st, g_scratch + 0x40, 0x18);
        memcpy(c->st + 24, ps1ram + O_89, 3);
        c->st[27] = ps1ram[O_55FE];
        c->st[28] = ps1ram[O_PL];
        c->st[30] = ps1ram[O_IDX];
        c->st[31] = ps1ram[O_B62];
        c->st[32] = ps1ram[O_PLACE];
        switch (kind) {
        case K_22: snap(c->mem, a, 44); break;
        case K_EA: snap(c->mem, a, 40); break;
        case K_71: snap(c->mem, a, 0x100); snap(c->mem + 0x100, b, 0x28); break;
        }
    }
    curlog->n++;
    for (i = 0; i < cur->nmut; i++) {
        if (cur->mut[i].kind == kind && cur->mut[i].nth == n) {
            ps1ram[cur->mut[i].off] = cur->mut[i].val;
        }
    }
    if (kind == K_Q) {
        return (s32)(a == 0x1A ? cur->q[0] : a == 3 ? cur->q[1] : 0x7777u);
    }
    return 0;
}

static s32 h_q(u32 n) { return call(K_Q, n, 0); }
static void h_22(u32 *t) { call(K_22, hoff(t), 0); }
static void h_ea(u8 *l, s32 place) { call(K_EA, hoff(l), (u32)place); }
static void h_71(u8 *s, u8 *p) { call(K_71, hoff(s), hoff(p)); }
static void h_dc(s32 a) { call(K_DC, (u32)a, 0); }
static long long h_gen(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    if (kind == FTG_ST03_7B4) {
        call(K_7B, 0, 0);
    }
    return 0;
}

static void install(void) {
    ft_hook_func_8001DA58 = h_q;
    ft_hook_func_80022FD4 = h_22;
    ft_hook_func_8002EA50 = h_ea;
    ft_hook_func_800371A0 = h_71;
    ft_hook_func_8005DC10 = h_dc;
    ft_gen_hook = h_gen;
}

static void uninstall(void) {
    ft_hook_func_8001DA58 = NULL;
    ft_hook_func_80022FD4 = NULL;
    ft_hook_func_8002EA50 = NULL;
    ft_hook_func_800371A0 = NULL;
    ft_hook_func_8005DC10 = NULL;
    ft_gen_hook = NULL;
}

/* func_80100524.s: the asm in its order, registers named as the asm names them */
static void model(void) {
    s32 t0, a0, a1, a2, v0, v1, b62, place, idx;
    u32 ea_a, rec;

    idx = sb(O_IDX);
    call(K_22, poff(rd32(O_T146 + 4u * (u32)idx)), 0);
    t0 = sb(O_IDX); /* reloaded after the call */
    a0 = t0 * 8;
    v0 = (s32)ps1ram[O_T4 + 2 + (u32)a0];
    *(u16 *)SCR(0x44) = (u16)v0;
    v1 = (s32)ps1ram[O_T4 + 3 + (u32)a0];
    *(u16 *)SCR(0x46) = (u16)v1;
    a1 = (s32)ps1ram[O_T4 + 0 + (u32)a0];
    *SCR(0x40) = (u8)a1;
    a2 = (s32)ps1ram[O_T4 + 1 + (u32)a0];
    v0 = v0 + a1;
    *SCR(0x42) = (u8)v0;
    v1 = v1 + a2;
    *SCR(0x41) = (u8)a2;
    *SCR(0x43) = (u8)v1;
    v0 = (s32)rd32(O_T4 + 4 + (u32)a0);
    *(u32 *)SCR(0x4C) = STAGE_CLEAR_FIRST;
    *(u32 *)SCR(0x48) = (u32)v0;
    b62 = sb(O_B62);
    if (flaw == F_B62_SWAP) {
        b62 = !b62;
    }
    if (b62 == 0) {
        if (t0 == 1) {
            if (call(K_Q, flaw == F_Q_SWAP ? 3 : 0x1A, 0) != 0) {
                ps1ram[O_89] = flaw == F_89_WRONG ? 2 : 3;
                ps1ram[O_89 + 1] = 1;
                ps1ram[O_89 + 2] = 0;
                ps1ram[O_55FE] = 1;
                if (flaw == F_Q3_ALWAYS) {
                    call(K_Q, 3, 0);
                }
            } else if (call(K_Q, flaw == F_Q_SWAP ? 0x1A : 3, 0) == 0) {
                ps1ram[O_55FE] = 0;
                ps1ram[O_PL] |= flaw == F_OR1 ? 1 : 3;
            }
        } else if (t0 == 0 || t0 == 2) {
            v0 = call(K_Q, flaw == F_Q_SWAP ? 3 : 0x1A, 0) != 0 ? 1 : 0;
            ps1ram[O_55FE] = (u8)(flaw == F_E0_ZERO ? 0 : v0);
        } else {
            ps1ram[O_55FE] = flaw == F_DEF_ONE ? 1 : 0;
        }
    } else {
        if (t0 == 1) {
            ps1ram[O_89] = 3;
            ps1ram[O_89 + 1] = 1;
            if (flaw != F_B1_NO_8B) {
                ps1ram[O_89 + 2] = 0;
            }
            ps1ram[O_55FE] = 1;
        } else if (t0 == 0 || t0 == 2) {
            ps1ram[O_55FE] = (u8)(flaw == F_E0_ZERO ? 0 : 1);
        } else {
            ps1ram[O_55FE] = flaw == F_DEF_ONE ? 1 : 0;
        }
    }
    v0 = (flaw == F_CACHE_IDX ? t0 : sb(O_IDX)) * 4; /* the reload after the branch */
    place = flaw == F_PLACE_U ? (s32)ps1ram[O_PLACE] : sb(O_PLACE);
    a0 = (s32)rd32(O_T491 + (u32)v0);
    v0 = (s32)rd32(O_T4B7 + (u32)v0);
    *(u32 *)SCR(0x50) = (u32)v0;
    ea_a = poff((u32)a0);
    if (flaw == F_ORDER) {
        a1 = sb(O_IDX);
        v1 = a1 * 4;
        rec = O_REC + (u32)((v1 + a1) * 8);
        call(K_71, O_BLK + (u32)((s32)rd32(O_BIDX + (u32)v1) * 8), rec);
        call(K_EA, ea_a, (u32)place);
    } else {
        call(K_EA, ea_a, (u32)place);
        a1 = (flaw == F_CACHE_IDX2 ? t0 : sb(O_IDX)); /* the reload after func_8002EA50 */
        v1 = a1 * 4;
        a1 = (v1 + a1) * 8; /* 40 * entry */
        a0 = (s32)rd32(O_BIDX + (u32)v1);
        call(K_71, O_BLK + (u32)(a0 * 8), O_REC + (u32)a1);
    }
    if (flaw != F_NO_DC) {
        call(K_DC, 0, 0);
    }
    if (flaw != F_NO_7B) {
        call(K_7B, 0, 0);
    }
    if (flaw == F_STRAY_RAM) {
        ps1ram[0x1F0000] ^= 1;
    }
    if (flaw == F_STRAY_SCR) {
        g_scratch[0x58] ^= 1;
    }
}

static int logs_equal(const Log *a, const Log *b, u32 *first) {
    u32 i;

    if (a->n != b->n) {
        *first = a->n < b->n ? a->n : b->n;
        return 0;
    }
    for (i = 0; i < a->n && i < MAXCALL; i++) {
        if (memcmp(&a->c[i], &b->c[i], sizeof(Call)) != 0) {
            *first = i;
            return 0;
        }
    }
    return 1;
}

static void build_image(const Case *k) {
    u32 e;
    s32 i;

    memset(ps1ram, 0, PS1_RAM_SIZE);
    memset(g_scratch, 0, PS1_SCRATCH_SIZE);
    fill_random(0x000B5300, 0x100);
    fill_random(0x000B51B0, 0x600);
    fill_random(0x000C1B00, 0x400);
    fill_random(0x00113000, 0x4000); /* every table, for the entry bytes outside 0..4 as well (-128..127) */
    fill_random(0x00163000, 0x2000);
    fill_random(0x001A0000, 0x2000);
    fill_random(0x001F0000, 0x100);
    ps1ram[O_IDX] = k->idx;
    ps1ram[O_B62] = k->b62;
    ps1ram[O_PLACE] = k->place;
    ps1ram[O_55FE] = (u8)rng();
    for (i = -130; i < 130; i++) {
        wr32(O_BIDX + (u32)(4 * i), rng() % 36u); /* the block index: small and non-negative, like the game's */
        wr32(O_T146 + (u32)(4 * i), ((rng() & 1u) ? PS1_KSEG0_BASE : PS1_KSEG1_BASE) | (0x001A0000u + (rng() & 0x1Fu) * 0x40u)); /* the table addresses: RAM addresses, like the game's */
        wr32(O_T491 + (u32)(4 * i), ((rng() & 1u) ? PS1_KSEG0_BASE : PS1_KSEG1_BASE) | (0x001A1000u + (rng() & 0x1Fu) * 0x40u));
    }
    for (e = 0; e < 5; e++) {
        u32 hi = (rng() & 1u) ? PS1_KSEG0_BASE : PS1_KSEG1_BASE;

        wr32(O_T146 + 4 * e, hi | (0x001A0000u + e * 0x100u));
        wr32(O_T491 + 4 * e, (hi ^ (PS1_KSEG0_BASE ^ PS1_KSEG1_BASE)) | (0x001A1000u + e * 0x100u));
    }
}

static int ncases;
static int rejected[F_NFLAW];
static int npath[3];

static void report_img(const char *what, const u8 *got, const u8 *want, u32 len, const Case *k) {
    u32 i;

    for (i = 0; i < len; i++) {
        if (got[i] != want[i]) {
            fprintf(stderr, "st03 func_80100524: %s: %s differs at 0x%X: C 0x%02X, model 0x%02X\n", k->name, what, i, got[i], want[i]);
            return;
        }
    }
}

/* one case: the C run with the doubles, then the model (unflawed: must agree), then each flaw not yet rejected (must differ) */
static void run_case(const Case *k, int with_flaws) {
    int f, ok_ram, ok_scr, ok_log;
    u32 first = 0;

    build_image(k);
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);

    cur = k;
    memset(&c_log, 0, sizeof(c_log));
    curlog = &c_log;
    memset(nth_of, 0, sizeof(nth_of));
    install();
    st03__func_80100524();
    uninstall();
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);
    ncases++;
    FT_CHECK(c_log.n <= MAXCALL);

    for (f = 0; f < F_NFLAW; f++) {
        if (f != F_NONE && (!with_flaws || rejected[f])) {
            continue;
        }
        memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
        memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
        memset(&m_log, 0, sizeof(m_log));
        curlog = &m_log;
        memset(nth_of, 0, sizeof(nth_of));
        flaw = f;
        model();
        flaw = F_NONE;
        ok_log = logs_equal(&c_log, &m_log, &first);
        ok_ram = memcmp(c_ram, ps1ram, PS1_RAM_SIZE) == 0;
        ok_scr = memcmp(c_scr, g_scratch, PS1_SCRATCH_SIZE) == 0;
        if (f == F_NONE) {
            if (!ok_log) {
                fprintf(stderr, "st03 func_80100524: %s: call log differs at call %u (C %u calls, model %u): C kind %u a 0x%X b 0x%X, model kind %u a 0x%X b 0x%X\n", k->name, first,
                        c_log.n, m_log.n, first < MAXCALL ? c_log.c[first].kind : 0, first < MAXCALL ? c_log.c[first].a : 0, first < MAXCALL ? c_log.c[first].b : 0,
                        first < MAXCALL ? m_log.c[first].kind : 0, first < MAXCALL ? m_log.c[first].a : 0, first < MAXCALL ? m_log.c[first].b : 0);
                if (first < MAXCALL && c_log.n == m_log.n) {
                    report_img("snapshot", c_log.c[first].st, m_log.c[first].st, sizeof(c_log.c[first].st), k);
                    report_img("callee memory", c_log.c[first].mem, m_log.c[first].mem, sizeof(c_log.c[first].mem), k);
                }
            }
            if (!ok_ram) {
                u32 i;

                for (i = 0; i < PS1_RAM_SIZE; i++) {
                    if (c_ram[i] != ps1ram[i]) {
                        fprintf(stderr, "st03 func_80100524: %s: ps1ram differs at 0x%X: C 0x%02X, model 0x%02X\n", k->name, i, c_ram[i], ps1ram[i]);
                        break;
                    }
                }
            }
            if (!ok_scr) {
                report_img("scratchpad", c_scr, g_scratch, PS1_SCRATCH_SIZE, k);
            }
            FT_CHECK(ok_log);
            FT_CHECK(ok_ram);
            FT_CHECK(ok_scr);
        } else if (!(ok_log && ok_ram && ok_scr)) {
            rejected[f]++;
        }
    }
}

/* ---- literal rows: expectations written by hand, independent of model() ---- */
typedef struct {
    u32 kind, a, b;
} Exp;

typedef struct {
    Case c;
    u32 n;
    Exp e[8];
    u32 rect, e50;            /* the table row of the rectangle and of the word at 0x50 */
    u8 s89, s8a, s8b, spl0, s55fe; /* D_800C1B89..8B, the player's byte 0 and byte 0x44E (D_800B55FE) after the call */
} Row;

#define TAB(e) (0x001A0000u + (e)*0x100u)
#define LST(e) (0x001A1000u + (e)*0x100u)
#define SRC(e) (O_BLK + 8u * ((e) + 1u))
#define REC(e) (O_REC + 40u * (e))
/* the start values the rows' expectations are written against */
#define I89 0x11
#define I8A 0x22
#define I8B 0x33
#define IP0 0x40
#define IP4 0x99 /* the start value of the player's byte 0x44E */

static void literal_image(const Case *k) {
    u32 e;

    memset(ps1ram, 0, PS1_RAM_SIZE);
    memset(g_scratch, 0, PS1_SCRATCH_SIZE);
    for (e = 0; e < 5; e++) {
        u32 t = O_T4 + 8u * e;

        ps1ram[t + 0] = (u8)(2 + e); /* x */
        ps1ram[t + 1] = (u8)(4 + e); /* y */
        ps1ram[t + 2] = (u8)(6 + e); /* w */
        ps1ram[t + 3] = (u8)(8 + e); /* h */
        wr32(t + 4, 0x01010101u * (e + 1));
        wr32(O_T146 + 4 * e, PS1_KSEG0_BASE | TAB(e));
        wr32(O_T491 + 4 * e, PS1_KSEG1_BASE | LST(e));
        wr32(O_T4B7 + 4 * e, 0xE100u + 0x11u * e);
        wr32(O_BIDX + 4 * e, e + 1);
        ps1ram[TAB(e)] = (u8)(0x90 + e); /* so a snapshot of the table is not all zero */
        ps1ram[LST(e)] = (u8)(0xA0 + e);
    }
    ps1ram[O_IDX] = k->idx;
    ps1ram[O_B62] = k->b62;
    ps1ram[O_PLACE] = k->place;
    ps1ram[O_89] = I89;
    ps1ram[O_89 + 1] = I8A;
    ps1ram[O_89 + 2] = I8B;
    ps1ram[O_PL] = IP0;
    ps1ram[O_55FE] = IP4;
}

/* the six calls of the common tail for the table row e (callee addresses), and the callers' flag queries first */
#define TAIL(e, place) {K_EA, LST(e), (place)}, {K_71, SRC(e), REC(e)}, {K_DC, 0, 0}, {K_7B, 0, 0}

static const Row ROWS[] = {
    /* 1: entry 0, D_800C1B62 0, flag 0x1A set: byte 0x44E = 1; place -2 */
    {{"row 1: entry 0, flag 0x1A", 0, 0, 0xFE, {0x80, 0}, {{0}}, 0}, 6, {{K_22, TAB(0), 0}, {K_Q, 0x1A, 0}, TAIL(0, 0xFFFFFFFEu)}, 0, 0, I89, I8A, I8B, IP0, 1},
    /* 2: entry 0, flag 0x1A clear: byte 0x44E = 0 */
    {{"row 2: entry 0, flag 0x1A clear", 0, 0, 1, {0, 5}, {{0}}, 0}, 6, {{K_22, TAB(0), 0}, {K_Q, 0x1A, 0}, TAIL(0, 1)}, 0, 0, I89, I8A, I8B, IP0, 0},
    /* 3: entry 1, flag 0x1A set: Game_work 3, 1, 0, D_800B55FE 1; byte 0x44E untouched */
    {{"row 3: entry 1, flag 0x1A", 1, 0, 2, {1, 0}, {{0}}, 0}, 6, {{K_22, TAB(1), 0}, {K_Q, 0x1A, 0}, TAIL(1, 2)}, 1, 1, 3, 1, 0, IP0, 1},
    /* 4: entry 1, flags 0x1A and 3 clear: D_800B55FE 0, the player's byte 0 |= 3 */
    {{"row 4: entry 1, flags 0x1A and 3 clear", 1, 0, 3, {0, 0}, {{0}}, 0}, 7, {{K_22, TAB(1), 0}, {K_Q, 0x1A, 0}, {K_Q, 3, 0}, TAIL(1, 3)}, 1, 1, I89, I8A, I8B, IP0 | 3, 0},
    /* 5: entry 1, flag 3 set: nothing stored */
    {{"row 5: entry 1, flag 3", 1, 0, 0x7F, {0, 0x10000}, {{0}}, 0}, 7, {{K_22, TAB(1), 0}, {K_Q, 0x1A, 0}, {K_Q, 3, 0}, TAIL(1, 0x7F)}, 1, 1, I89, I8A, I8B, IP0, IP4},
    /* 6: entry 2, flag 0x1A set: 1 */
    {{"row 6: entry 2, flag 0x1A", 2, 0, 0x80, {0xFFFFFFFFu, 0}, {{0}}, 0}, 6, {{K_22, TAB(2), 0}, {K_Q, 0x1A, 0}, TAIL(2, 0xFFFFFF80u)}, 2, 2, I89, I8A, I8B, IP0, 1},
    /* 7: entry 3, D_800C1B62 0: the default, byte 0x44E = 0, no query */
    {{"row 7: entry 3", 3, 0, 0, {1, 1}, {{0}}, 0}, 5, {{K_22, TAB(3), 0}, TAIL(3, 0)}, 3, 3, I89, I8A, I8B, IP0, 0},
    /* 8: entry 1, D_800C1B62 5: Game_work 3, 1, 0 and byte 0x44E = 1, no query */
    {{"row 8: entry 1, b62 5", 1, 5, 1, {0, 0}, {{0}}, 0}, 5, {{K_22, TAB(1), 0}, TAIL(1, 1)}, 1, 1, 3, 1, 0, IP0, 1},
    /* 9: entry 0, D_800C1B62 0x80 (negative, nonzero): 1 without a query */
    {{"row 9: entry 0, b62 0x80", 0, 0x80, 1, {0, 0}, {{0}}, 0}, 5, {{K_22, TAB(0), 0}, TAIL(0, 1)}, 0, 0, I89, I8A, I8B, IP0, 1},
    /* 10: entry 2, D_800C1B62 1: 1 */
    {{"row 10: entry 2, b62 1", 2, 1, 1, {0, 0}, {{0}}, 0}, 5, {{K_22, TAB(2), 0}, TAIL(2, 1)}, 2, 2, I89, I8A, I8B, IP0, 1},
    /* 11: entry 4, D_800C1B62 0xFF: the default, 0 */
    {{"row 11: entry 4, b62 0xFF", 4, 0xFF, 1, {1, 1}, {{0}}, 0}, 5, {{K_22, TAB(4), 0}, TAIL(4, 1)}, 4, 4, I89, I8A, I8B, IP0, 0},
    /* 12: entry 0 becomes 3 during the first flag query: the branch was decided by t0 = 0 (byte 0x44E = 1), the tables after it are entry 3's (the word at 0x50, the spawn list,
     * the block, the record) */
    {{"row 12: entry byte becomes 3 during the query", 0, 0, 1, {1, 0}, {{K_Q, 0, O_IDX, 3}}, 1}, 6, {{K_22, TAB(0), 0}, {K_Q, 0x1A, 0}, TAIL(3, 1)}, 0, 3, I89, I8A, I8B, IP0, 1},
    /* 13: entry 0 becomes 4 during func_8002EA50: the block and the record are entry 4's, the spawn list entry 0's */
    {{"row 13: entry byte becomes 4 during func_8002EA50", 0, 0, 1, {0, 0}, {{K_EA, 0, O_IDX, 4}}, 1}, 6,
     {{K_22, TAB(0), 0}, {K_Q, 0x1A, 0}, {K_EA, LST(0), 1}, {K_71, SRC(4), REC(4)}, {K_DC, 0, 0}, {K_7B, 0, 0}}, 0, 0, I89, I8A, I8B, IP0, 0},
    /* 14: entry 0 becomes 1 during func_80022FD4: t0 = 1 (the branch of entry 1, flag 0x1A set), the rectangle is entry 1's */
    {{"row 14: entry byte becomes 1 during func_80022FD4", 0, 0, 1, {1, 0}, {{K_22, 0, O_IDX, 1}}, 1}, 6, {{K_22, TAB(0), 0}, {K_Q, 0x1A, 0}, TAIL(1, 1)}, 1, 1, 3, 1, 0, IP0, 1},
};

static void rect(u8 *s, u32 e, u32 e50) {
    s[0] = (u8)(2 + e);
    s[1] = (u8)(4 + e);
    s[2] = (u8)(8 + 2 * e);
    s[3] = (u8)(12 + 2 * e);
    s[4] = (u8)(6 + e);
    s[6] = (u8)(8 + e);
    s[8] = s[9] = s[10] = s[11] = (u8)(e + 1);
    s[12] = 0x00; /* STAGE_CLEAR_FIRST */
    s[13] = 0xC0;
    s[14] = 0x15;
    s[15] = 0x80;
    s[16] = (u8)(0x11 * e50);
    s[17] = 0xE1;
}

static void run_literal(const Row *r) {
    u32 i;
    int ok = 1;
    u8 scr[0x18];

    cur = &r->c;
    literal_image(&r->c);
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);
    memset(&c_log, 0, sizeof(c_log));
    curlog = &c_log;
    memset(nth_of, 0, sizeof(nth_of));
    install();
    st03__func_80100524();
    uninstall();
    ncases++;
    if (c_log.n != r->n) {
        fprintf(stderr, "st03 func_80100524: %s: %u calls, want %u\n", r->c.name, c_log.n, r->n);
        ok = 0;
    }
    for (i = 0; ok && i < r->n && i < MAXCALL; i++) {
        if (c_log.c[i].kind != r->e[i].kind || c_log.c[i].a != r->e[i].a || c_log.c[i].b != r->e[i].b) {
            fprintf(stderr, "st03 func_80100524: %s: call %u is kind %u a 0x%X b 0x%X, want kind %u a 0x%X b 0x%X\n", r->c.name, i, c_log.c[i].kind, c_log.c[i].a, c_log.c[i].b,
                    r->e[i].kind, r->e[i].a, r->e[i].b);
            ok = 0;
        }
    }
    /* the image: the literal changes, nothing else */
    memset(scr, 0, sizeof(scr));
    rect(scr, r->rect, r->e50);
    memcpy(init_scr + 0x40, scr, 0x18);
    init_ram[O_89] = r->s89;
    init_ram[O_89 + 1] = r->s8a;
    init_ram[O_89 + 2] = r->s8b;
    init_ram[O_PL] = r->spl0;
    init_ram[O_55FE] = r->s55fe;
    for (i = 0; i < r->c.nmut; i++) {
        init_ram[r->c.mut[i].off] = r->c.mut[i].val; /* the row's scripted effect stays in the image */
    }
    if (memcmp(ps1ram, init_ram, PS1_RAM_SIZE) != 0) {
        for (i = 0; i < PS1_RAM_SIZE; i++) {
            if (ps1ram[i] != init_ram[i]) {
                fprintf(stderr, "st03 func_80100524: %s: ps1ram at 0x%X is 0x%02X, want 0x%02X\n", r->c.name, i, ps1ram[i], init_ram[i]);
                break;
            }
        }
        ok = 0;
    }
    if (memcmp(g_scratch, init_scr, PS1_SCRATCH_SIZE) != 0) {
        for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
            if (g_scratch[i] != init_scr[i]) {
                fprintf(stderr, "st03 func_80100524: %s: scratchpad at 0x%X is 0x%02X, want 0x%02X\n", r->c.name, i, g_scratch[i], init_scr[i]);
                break;
            }
        }
        ok = 0;
    }
    FT_CHECK(ok);
}

static void random_case(Case *k, u32 i) {
    static char nm[48];
    static const u8 IDX[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 0x7F, 0x80, 0xFE, 0xFF};
    static const u32 Q[] = {0, 0, 1, 0x80, 0x10000, 1u << 31, 0xFFFFFFFFu};
    u32 j;

    snprintf(nm, sizeof(nm), "random %u", i);
    memset(k, 0, sizeof(*k));
    k->name = nm;
    k->idx = (rng() & 3u) ? (u8)(rng() % 5u) : IDX[rng() % sizeof(IDX)];
    k->b62 = (rng() & 1u) ? 0 : (u8)rng();
    k->place = (rng() & 1u) ? (u8)(rng() % 4u) : (u8)rng();
    k->q[0] = Q[rng() % 7u];
    k->q[1] = Q[rng() % 7u];
    k->nmut = rng() % 4u;
    for (j = 0; j < k->nmut; j++) {
        static const u32 KINDS[] = {K_Q, K_22, K_EA, K_71, K_DC};

        k->mut[j].kind = KINDS[rng() % 5u];
        k->mut[j].nth = rng() % 3u;
        if (rng() & 1u) {
            k->mut[j].off = O_IDX;
            k->mut[j].val = (rng() & 1u) ? (u8)(rng() % 5u) : (u8)rng();
        } else {
            k->mut[j].off = O_B62;
            k->mut[j].val = (rng() & 1u) ? (u8)(rng() % 3u) : (u8)rng();
        }
    }
}

void functest_st03_func_80100524(void) {
    u32 i, bi, ii, pi, qi, q3;
    static const u8 IDX[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 0x7F, 0x80, 0xFE, 0xFF};
    static const u8 B62[] = {0, 1, 5, 0x80, 0xFF};
    static const u8 PLACE[] = {0, 1, 2, 0x7F, 0x80, 0xFF};
    static Case grid;
    int f;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    for (i = 0; i < sizeof(ROWS) / sizeof(ROWS[0]); i++) {
        run_literal(&ROWS[i]);
    }
    /* every entry byte x D_800C1B62 edge x the flag answers x the place edges, no scripted effect; the flawed models run on the first ones */
    for (ii = 0; ii < sizeof(IDX); ii++) {
        for (bi = 0; bi < sizeof(B62); bi++) {
            for (qi = 0; qi < 3; qi++) {
                for (q3 = 0; q3 < 2; q3++) {
                    for (pi = 0; pi < sizeof(PLACE); pi++) {
                        memset(&grid, 0, sizeof(grid));
                        grid.name = "grid";
                        grid.idx = IDX[ii];
                        grid.b62 = B62[bi];
                        grid.place = PLACE[pi];
                        grid.q[0] = qi == 0 ? 0 : qi == 1 ? 1 : (1u << 31);
                        grid.q[1] = q3 ? 0x10000u : 0;
                        run_case(&grid, ii < 5 && qi < 2);
                        npath[IDX[ii] == 0 ? 0 : IDX[ii] == 1 ? 1 : 2]++;
                    }
                }
            }
        }
    }
    /* scripted effects on the entry byte and D_800C1B62 at each call, and random */
    for (i = 0; i < 4000; i++) {
        Case k;

        random_case(&k, i);
        run_case(&k, 1);
    }
    FT_CHECK(ncases > 4500);
    FT_CHECK(npath[0] > 0 && npath[1] > 0 && npath[2] > 0);
    for (f = F_CACHE_IDX; f < F_NFLAW; f++) {
        if (!rejected[f]) {
            fprintf(stderr, "st03 func_80100524: the flawed model \"%s\" was never rejected\n", FLAW_NAME[f]);
        }
        FT_CHECK(rejected[f] > 0);
    }

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    uninstall();
}
