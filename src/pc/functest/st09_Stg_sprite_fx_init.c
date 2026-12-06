/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm; the two three-byte tables are made up. */
/* Equivalence test of the FUNCTIONAL `Stg_sprite_fx_init` of the st09 overlay (src/ovl/st09/text_80116C14.c; the C symbol of the PC build is st09__Stg_sprite_fx_init): the set-up of a stage 9
 * effect record by the kind in its byte +3. It calls nothing. The asm (Stg_sprite_fx_init.s of the matching build's split, 656 bytes), in its order, R the record (a0):
 *   - R[0] |= 2; R[3] > 4 (unsigned): nothing else;
 *   - kind 0: +0x14 = 0x3D48000E, +0x22 = 0x40, +0x23 = 0x20, the halfword +0x24 = 0x30, +8 = 1, +0x18 = 0x2E808080, +0xB = 3;
 *   - kind 1: +0x14 = 0x3D48000E, s = (s8)R[0xC], the halfword +0x24 = 1, +8 = 2, +9 = 1, +0x22 = 0x40, +0x23 = 0x20, the halfword +0xA = 0; s 0: +0x18 = 0x2E000080, the halfword +0x26 = 8;
 *     s 1: 0x2E008000, 0x800; s 2: 0x2E008080, 0x808; any other s: nothing more;
 *   - kind 2: +0x18 = 0x2E000080, +0x14 = 0x3D48000E, +0x22 = 0x40, +0x23 = 0x20, +8 = 3, the halfword +0x26 = 0x10, the halfword +0xA = 0, the halfword +0x24 = 0x28, +9 = R[3];
 *   - kind 3: +0x14 = 0x3D48002E, +0x22 = 0xE0, +0x23 = 0x60, +8 = 4, +9 = 0xC, the halfword +0xA = 0, +0x18 = 0x2E808080, the halfword +0x26 = 0; the three bytes at St09_sprite_fx_case3_f24_bytes and at St09_sprite_fx_case3_f0C_bytes are
 *     copied to the stack (each byte loaded signed and stored); i = (s8)R[0xC] (read twice, before any store to it); the halfword +0x24 = the stack byte i of the first copy (loaded UNSIGNED, so
 *     0..255), R[0] = R[0] | 0x20 (read after that store), R[0xC] = the stack byte i of the second copy (the bytes 8..10 of the frame; i is 0..2 on the game's data);
 *   - kind 4: +0x14 = 0x3D08000E, +0x22 = 0xE0, +0x23 = 0x20, +8 = 3, +0x18 = 0x2E000080, +9 = 0, the halfword +0xA = 0, the halfword +0x26 = 0, the halfword +0x24 = 0x28, R[0] |= 0x20.
 * Independent of the model: (1) **literal rows**: for each kind (and each branch of kind 1 and each index of kind 3) the stores as numbers; the expected image is the initial 2 MiB image plus
 * those stores, compared byte for byte with the C's result and with the unflawed model's; (2) every byte outside the written ranges is unchanged (the literal image says so); a stray store
 * added to the literal image must be rejected (`fi`). Then `model()`, the asm in its order, over the same initial image: 2,000 random cases (the record at several RAM offsets, random bytes
 * everywhere, the tables random); the C's whole image must equal the model's. Flawed models run on the same cases and each must be rejected at least once. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st09__Stg_sprite_fx_init(void *h);

#define T0 0x0010029Cu /* St09_sprite_fx_case3_f24_bytes: three bytes */
#define T1 0x001002A0u /* St09_sprite_fx_case3_f0C_bytes: three bytes */

typedef unsigned long long U64;

typedef struct {
    const char *name;
    u32 rec;
    u8 c0, f3;
    s8 f0C;
    u8 t0[3], t1[3];
} Case;
typedef struct {
    u32 off;
    u32 len;
    U64 val; /* little endian */
} St;
typedef struct {
    Case cs;
    u32 nst;
    St st[16];
} Lit;

enum {
    F_NONE, F_NO_OR2, F_T0_T1, F_SIGNED24, F_B0A, F_K0_18, F_K0_NO0B, F_K1_S1, F_K2_09, F_K2_26, F_K3_NO20, F_K3_IDX8, F_K4_NO20, F_K4_09, F_DEFAULT_STORE, F_K3_24_T1, F_STRAY, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "R[0] |= 2 missing", "the two tables swapped", "the +0x24 byte loaded signed", "+0xA stored as a byte", "kind 0: +0x18 wrong",
                                               "kind 0: +0xB not stored", "kind 1: s 1 gives 0x2E008080", "kind 2: +9 = 0", "kind 2: +0x26 = 0x11", "kind 3: R[0] |= 0x20 missing",
                                               "kind 3: +0xC from the first copy", "kind 4: R[0] |= 0x20 missing", "kind 4: +9 = 1", "kinds above 4 store +0x14", "kind 3: +0x24 from the second copy", "stray RAM store"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static int flaw;
static int ncases, nlit, ncontrols;
static int rejected[F_NFLAW];

static u32 rng_state = 0x116C14u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static void wr16(u32 off, u32 v) {
    u16 h = (u16)v;
    memcpy(ps1ram + off, &h, 2);
}
static u32 rb(u32 off) {
    return ps1ram[off];
}
static void wb(u32 off, u32 v) {
    ps1ram[off] = (u8)v;
}

static void setup(const Case *cs) {
    u32 i;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    for (i = 0; i < 3; i++) {
        wb(T0 + i, cs->t0[i]);
        wb(T1 + i, cs->t1[i]);
    }
    wb(cs->rec, cs->c0);
    wb(cs->rec + 3, cs->f3);
    wb(cs->rec + 0xC, (u8)cs->f0C);
}

/* the asm, in its order (flawed variants in `flaw`) */
static void model(u32 o) {
    u8 sp[16];
    u32 i, k;
    s32 idx;

    if (flaw != F_NO_OR2) {
        wb(o, rb(o) | 2);
    }
    k = rb(o + 3);
    if (k > 4) {
        if (flaw == F_DEFAULT_STORE) {
            wr32(o + 0x14, 0x3D48000Eu);
        }
        return;
    }
    switch (k) {
    case 0:
        wr32(o + 0x14, 0x3D48000Eu);
        wb(o + 0x22, 0x40);
        wb(o + 0x23, 0x20);
        wr16(o + 0x24, 0x30);
        wb(o + 8, 1);
        wr32(o + 0x18, flaw == F_K0_18 ? 0x2E808000u : 0x2E808080u);
        if (flaw != F_K0_NO0B) {
            wb(o + 0xB, 3);
        }
        break;
    case 1:
        wr32(o + 0x14, 0x3D48000Eu);
        idx = (s8)rb(o + 0xC);
        wr16(o + 0x24, 1);
        wb(o + 8, 2);
        wb(o + 9, 1);
        wb(o + 0x22, 0x40);
        wb(o + 0x23, 0x20);
        if (flaw == F_B0A) {
            wb(o + 0xA, 0);
        } else {
            wr16(o + 0xA, 0);
        }
        if (idx == 0) {
            wr32(o + 0x18, 0x2E000080u);
            wr16(o + 0x26, 8);
        } else if (idx == 1) {
            wr32(o + 0x18, flaw == F_K1_S1 ? 0x2E008080u : 0x2E008000u);
            wr16(o + 0x26, 0x800);
        } else if (idx == 2) {
            wr32(o + 0x18, 0x2E008080u);
            wr16(o + 0x26, 0x808);
        }
        break;
    case 2:
        wr32(o + 0x18, 0x2E000080u);
        wr32(o + 0x14, 0x3D48000Eu);
        wb(o + 0x22, 0x40);
        wb(o + 0x23, 0x20);
        wb(o + 8, 3);
        wr16(o + 0x26, flaw == F_K2_26 ? 0x11 : 0x10);
        if (flaw == F_B0A) {
            wb(o + 0xA, 0);
        } else {
            wr16(o + 0xA, 0);
        }
        wr16(o + 0x24, 0x28);
        wb(o + 9, flaw == F_K2_09 ? 0 : rb(o + 3));
        break;
    case 3:
        wr32(o + 0x14, 0x3D48002Eu);
        wb(o + 0x22, 0xE0);
        wb(o + 0x23, 0x60);
        wb(o + 8, 4);
        wb(o + 9, 0xC);
        if (flaw == F_B0A) {
            wb(o + 0xA, 0);
        } else {
            wr16(o + 0xA, 0);
        }
        wr32(o + 0x18, 0x2E808080u);
        wr16(o + 0x26, 0);
        for (i = 0; i < 3; i++) {
            sp[i] = rb(flaw == F_T0_T1 ? T1 + i : T0 + i);
            sp[8 + i] = rb(flaw == F_T0_T1 ? T0 + i : T1 + i);
        }
        idx = (s8)rb(o + 0xC);
        if (flaw == F_SIGNED24) {
            wr16(o + 0x24, (u32)(s32)(s8)sp[idx]);
        } else {
            wr16(o + 0x24, flaw == F_K3_24_T1 ? sp[8 + idx] : sp[idx]);
        }
        if (flaw != F_K3_NO20) {
            wb(o, rb(o) | 0x20);
        }
        wb(o + 0xC, flaw == F_K3_IDX8 ? sp[idx] : sp[8 + idx]);
        break;
    default: /* 4 */
        wr32(o + 0x14, 0x3D08000Eu);
        wb(o + 0x22, 0xE0);
        wb(o + 0x23, 0x20);
        wb(o + 8, 3);
        wr32(o + 0x18, 0x2E000080u);
        wb(o + 9, flaw == F_K4_09 ? 1 : 0);
        if (flaw == F_B0A) {
            wb(o + 0xA, 0);
        } else {
            wr16(o + 0xA, 0);
        }
        wr16(o + 0x26, 0);
        wr16(o + 0x24, 0x28);
        if (flaw != F_K4_NO20) {
            wb(o, rb(o) | 0x20);
        }
        break;
    }
}

static void report_diff(const char *what, const char *which, const u8 *a, const u8 *b) {
    u32 i;

    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (a[i] != b[i]) {
            fprintf(stderr, "Stg_sprite_fx_init: %s: %s: ram differs at 0x%X: 0x%02X vs 0x%02X\n", what, which, i, a[i], b[i]);
            return;
        }
    }
}

/* the initial image, then the C, then the model over the same initial image (and a flawed model when `fl` is set) */
static void run_all(const Case *cs, int fl) {
    setup(cs);
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    if (fl == F_NONE) {
        st09__Stg_sprite_fx_init(ps1ram + cs->rec);
        memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    }
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
    flaw = fl;
    model(cs->rec);
    flaw = F_NONE;
    memcpy(m_ram, ps1ram, PS1_RAM_SIZE);
}

/* one case: C == model, and the flawed models each differ from the C's result somewhere in the sweep */
static void check_case(const Case *cs) {
    int f;

    run_all(cs, F_NONE);
    ncases++;
    if (memcmp(c_ram, m_ram, PS1_RAM_SIZE) != 0) {
        fprintf(stderr, "Stg_sprite_fx_init: case %s (rec 0x%X, kind %u, +0xC %d): the C differs from the model\n", cs->name, cs->rec, cs->f3, cs->f0C);
        report_diff(cs->name, "C vs model", c_ram, m_ram);
    }
    FT_CHECK(memcmp(c_ram, m_ram, PS1_RAM_SIZE) == 0);
    /* the flawed models write only within the record: run each over the initial window and compare that window with the C's result */
    for (f = F_NO_OR2; f < F_STRAY; f++) {
        memcpy(ps1ram + cs->rec, init_ram + cs->rec, 0x30);
        memcpy(ps1ram + T0, init_ram + T0, 8);
        flaw = f;
        model(cs->rec);
        flaw = F_NONE;
        if (memcmp(ps1ram + cs->rec, c_ram + cs->rec, 0x30) != 0 || memcmp(ps1ram + T0, c_ram + T0, 8) != 0) {
            rejected[f]++;
        }
        memcpy(ps1ram + cs->rec, m_ram + cs->rec, 0x30);
        memcpy(ps1ram + T0, m_ram + T0, 8);
    }
}

/* ---- literal rows ---- */
#define REC1 0x00140000u
static Lit lit[40];
static u32 nl;

static St *row(const char *name, u32 rec, u8 c0, u8 f3, s8 f0C, const u8 *t0, const u8 *t1) {
    Lit *l = &lit[nl++];

    memset(l, 0, sizeof(*l));
    l->cs.name = name;
    l->cs.rec = rec;
    l->cs.c0 = c0;
    l->cs.f3 = f3;
    l->cs.f0C = f0C;
    memcpy(l->cs.t0, t0, 3);
    memcpy(l->cs.t1, t1, 3);
    return l->st;
}
static void put(St *s, u32 *n, u32 off, u32 len, U64 val) {
    s[*n].off = off;
    s[*n].len = len;
    s[*n].val = val;
    (*n)++;
}
#define P(o, len, v) put(l->st, &l->nst, rec + (o), (len), (v))

static void build_rows(void) {
    static const u8 A[3] = {0x11, 0x82, 0x33}, B[3] = {0x44, 0x95, 0xE6};
    u32 rec = REC1, i;
    Lit *l;
    int kind_row;

    nl = 0;
    /* kinds above 4: only R[0] |= 2 */
    for (kind_row = 5; kind_row <= 0xFF; kind_row += 0x7B) {
        row("kind>4", rec, 0x10, (u8)kind_row, 3, A, B);
        l = &lit[nl - 1];
        P(0, 1, 0x12);
    }
    row("kind 0", rec, 0x00, 0, 0x55, A, B);
    l = &lit[nl - 1];
    P(0, 1, 0x02); P(0x14, 4, 0x3D48000Eu); P(0x22, 1, 0x40); P(0x23, 1, 0x20); P(0x24, 2, 0x30); P(8, 1, 1); P(0x18, 4, 0x2E808080u); P(0xB, 1, 3);
    for (i = 0; i < 5; i++) {
        static const s8 sel[5] = {0, 1, 2, 3, -1};
        static const u32 w18[5] = {0x2E000080u, 0x2E008000u, 0x2E008080u, 0, 0};
        static const u32 h26[5] = {8, 0x800, 0x808, 0, 0};

        row("kind 1", rec, 0x04, 1, sel[i], A, B);
        l = &lit[nl - 1];
        P(0, 1, 0x06); P(0x14, 4, 0x3D48000Eu); P(0x24, 2, 1); P(8, 1, 2); P(9, 1, 1); P(0x22, 1, 0x40); P(0x23, 1, 0x20); P(0xA, 2, 0);
        if (i < 3) {
            P(0x18, 4, w18[i]);
            P(0x26, 2, h26[i]);
        }
    }
    row("kind 2", rec, 0x80, 2, 7, A, B);
    l = &lit[nl - 1];
    P(0, 1, 0x82); P(0x18, 4, 0x2E000080u); P(0x14, 4, 0x3D48000Eu); P(0x22, 1, 0x40); P(0x23, 1, 0x20); P(8, 1, 3); P(0x26, 2, 0x10); P(0xA, 2, 0); P(0x24, 2, 0x28); P(9, 1, 2);
    for (i = 0; i < 3; i++) {
        row("kind 3", rec, 0x01, 3, (s8)i, A, B);
        l = &lit[nl - 1];
        P(0, 1, 0x23); P(0x14, 4, 0x3D48002Eu); P(0x22, 1, 0xE0); P(0x23, 1, 0x60); P(8, 1, 4); P(9, 1, 0xC); P(0xA, 2, 0); P(0x18, 4, 0x2E808080u); P(0x26, 2, 0);
        P(0x24, 2, A[i]); P(0xC, 1, B[i]);
    }
    row("kind 4", rec, 0x00, 4, 0, A, B);
    l = &lit[nl - 1];
    P(0, 1, 0x22); P(0x14, 4, 0x3D08000Eu); P(0x22, 1, 0xE0); P(0x23, 1, 0x20); P(8, 1, 3); P(0x18, 4, 0x2E000080u); P(9, 1, 0); P(0xA, 2, 0); P(0x26, 2, 0); P(0x24, 2, 0x28);
}

static void literal_rows(void) {
    u32 r, i;

    build_rows();
    for (r = 0; r < nl; r++) {
        const Lit *l = &lit[r];

        setup(&l->cs);
        memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
        memcpy(exp_ram, init_ram, PS1_RAM_SIZE);
        for (i = 0; i < l->nst; i++) {
            U64 v = l->st[i].val;
            u32 k;

            for (k = 0; k < l->st[i].len; k++) {
                exp_ram[l->st[i].off + k] = (u8)(v >> (8 * k));
            }
        }
        /* the C */
        st09__Stg_sprite_fx_init(ps1ram + l->cs.rec);
        if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
            fprintf(stderr, "Stg_sprite_fx_init: literal row %s (%u): the C differs from the literal image\n", l->cs.name, r);
            report_diff(l->cs.name, "C vs literal", ps1ram, exp_ram);
        }
        FT_CHECK(memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) == 0);
        /* the model */
        memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
        model(l->cs.rec);
        if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
            report_diff(l->cs.name, "model vs literal", ps1ram, exp_ram);
        }
        FT_CHECK(memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) == 0);
        /* a stray store in the literal image must be rejected */
        {
            u32 at = (r * 0x9E3779B1u) % PS1_RAM_SIZE;

            memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
            model(l->cs.rec);
            ps1ram[at] ^= 0x5A;
            ncontrols++;
            FT_CHECK(memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0);
        }
        nlit++;
        /* the flawed models on the literal rows count as rejections too */
        check_case(&l->cs);
    }
}

/* ---- the sweep ---- */
static void sweep(u32 n) {
    u32 i;

    for (i = 0; i < n; i++) {
        Case cs;
        u32 r = rng(), r2 = rng(), r3 = rng(), k;

        memset(&cs, 0, sizeof(cs));
        cs.name = "sweep";
        cs.c0 = (u8)r;
        cs.f3 = (u8)(((r >> 8) & 7u) == 7u ? (r >> 11) : (r >> 8) % 5u);
        cs.f0C = (s8)(r2 >> 8);
        if (cs.f3 == 3) {
            cs.f0C = (s8)((r2 >> 8) % 3u); /* the stack bytes beyond the copies are not the game's */
        } else if ((r3 & 3u) == 0) {
            cs.f0C = (s8)((r3 >> 4) % 4u); /* hits the branches of kind 1 more often */
        }
        for (k = 0; k < 3; k++) {
            cs.t0[k] = (u8)(r3 >> (8 * k));
            cs.t1[k] = (u8)(r2 >> (8 * k)) ^ 0x5Au;
        }
        switch ((r >> 20) % 4u) {
        case 0: cs.rec = REC1; break;
        case 1: cs.rec = 0x00100000u + ((r2 >> 4) & 0x3Cu); break;
        case 2: cs.rec = T0 + 8u + ((r2 >> 12) & 0x1Cu); break; /* right after the tables (the tables are rodata of the overlay: a record never overlaps them) */
        default: cs.rec = ((r2 >> 3) % 0x1F0000u) & ~3u; break;
        }
        if (cs.rec + 0x28u >= PS1_RAM_SIZE) {
            cs.rec = REC1;
        }
        check_case(&cs);
    }
}

void functest_st09_Stg_sprite_fx_init(void) {
    u32 i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    literal_rows();
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    sweep(2000);
    printf("Stg_sprite_fx_init: %d cases (%d literal rows); %d stray-byte controls; flawed models rejected:", ncases, nlit, ncontrols);
    for (i = F_NO_OR2; i < F_STRAY; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    for (i = F_NO_OR2; i < F_STRAY; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "Stg_sprite_fx_init: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
}
