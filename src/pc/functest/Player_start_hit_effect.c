/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table placements, masks and expected values derived by hand from the asm. */
/* Equivalence test of `Player_start_hit_effect` (MATCHING since m7-fablepass8; src/main/game_8003545C.c, 452 bytes, the play path's stop after Weapon_step_normal_attack, m7-userpath23): the effect record of one hit.
 * The asm is Player_start_hit_effect.s of the matching build's split. With R the actor record (a2), `index` (a3) and `side` (the fifth argument, on the stack; a0 and a1 are not used):
 *
 *   - fx = Pool_take_child_effect_slot() (asm, takes no argument); 0 ends the function at once, nothing written;
 *   - fx[3] = 0 (before the lookup); when index >= 0 (signed): r = Nearobj_slot_take(fx, D_800A2F50[index * 3] & 0x7FFFFF) (a signed byte), fx[0xD] = r, and fx[3] = 0x80 when r >= 0;
 *   - fx[0] = 1; the signed byte idx is R[0x170] for side != 0 and R[0x171] for side 0 (every access below is relative to that side: the position halfwords R+0x3C8/0x3CA/0x3CC for
 *     side != 0, R+0x3E0/0x3E2/0x3E4 for side 0): fx[2] = Weapon_hit_effect_types[idx * 12], the halfwords fx+0x14/0x16/0x18 = the position halfwords, in this order, one load and one store each;
 *   - the hit counter at R + idx * 8 + 0x4FA (a signed halfword, read once): when it is not 0x7FFF and idx is none of 4, 7, 0xC, 0xD, the counter - 1 is stored back (a halfword store:
 *     0x8000 becomes 0x7FFF);
 *   - then, reading fx and R again in this order: fx+0x1A = side (a halfword store), fx[0xC] = R[1], fx+0x1C = (s16 at fx+0x14) << 16, fx+0x20 = (s16 at fx+0x16) << 16,
 *     fx+0x24 = (s16 at fx+0x18) << 16, fx+0x64 = the halfword R+0x56.
 *
 * The two helpers are **recording doubles** (wraps.h: ft_hook_Pool_take_child_effect_slot and ft_hook_Nearobj_slot_take, `ld --wrap` in the test link only; the C calls them through the wrappers, the model
 * directly). A double logs a record at its **entry**: the call kind, the argument (the record as the RAM offset it points to, the address argument) and the whole RAM and scratchpad, which
 * must be **exactly the expected image at that point** (the entry image for the allocation; the entry image with the allocation double's scripted store and fx[3] = 0 for the lookup),
 * so the helper's inputs (the record, the row and everything else a production helper could read) are what the asm leaves there, and a store the C makes before a call, or makes
 * twice, or does not make, is seen. A double may also **store one scripted byte into the actor** at the call (the allocation double after its entry check; the lookup double likewise): the
 * asm reads every actor field after the calls (R[1], R+0x56, the idx byte, the positions), so a read hoisted above a call returns the stale byte, which the flawed models F_* below do.
 * The lookup double returns the row's scripted signed byte, the allocation double the record or 0.
 *
 * Expectations: (1) the literal rows `rows` (hand-derived: the record's bytes, the counter, the three words as numbers, the call lists): the complete image (the whole RAM and
 * scratchpad) = the entry image plus exactly the row's stores, compared byte for byte with the C's result and with the model's; `fi_control` on the record window and the far-store
 * controls (RAM +0x1F0010, scratchpad +0x1F00, applied to both results) must be rejected; (2) `model()`, the asm instruction by instruction on the same bytes, equal to the C on the whole
 * image and on the call lists (kind, argument, entry image checked in both); (3) the entry-image check itself is controlled: `entry_controls()` changes one byte (the record's byte
 * +3, the actor's byte +0x170, a byte far away) in a copy of the expected image, requires the check to reject it, and restores the byte (change-then-restore); (4) the flawed models F_*
 * (each reads, tests or stores the way a careless reading of the asm would) must each differ from the C on at least three runs; (5) seeded random cases at three actor placements with the
 * paths counted (null record, no lookup, lookup with a negative / zero / positive result, both sides, each skipped idx, the counter edges, negative idx with the slot and the position
 * inputs overlapping, the scripted stores). */
#include "chain.h"
#include "fullmem.h"

#include "actorhelpers.h"
#include "wraps.h"

extern u32 D_800A2F50[]; /* 12-byte rows, the first word's low 23 bits are the lookup's address argument */
extern u8 Weapon_hit_effect_types[];  /* the 12-byte rows of Weapon_attack_start_frames, byte +7 */

#define FX_OFF 0x00130000u /* the effect record in RAM (0x68 bytes: the window up to +0x70) */
#define FX_LEN 0x70u
#define ROW_OFF 0x000A2F50u /* D_800A2F50 */
#define TB_OFF 0x00089A8Bu  /* Weapon_hit_effect_types */
#define REC_A 0x00124000u   /* the actor, three placements */
#define REC_B 0x00001000u
#define REC_C 0x001FF000u
#define ALLOC_IN_USE_OFF 0x000989F0u /* Pool_child_effect_in_use: the in-use bits Pool_take_child_effect_slot reads */
#define REC_LEN 0xA00u /* the window: the slot counters reach +0x8F4, the idx bytes +0x171 */

/* the deliberately flawed models */
enum {
    F_NONE,
    F_REC1_EARLY,    /* R[1] read before the calls */
    F_POS_EARLY,     /* the position halfwords read before the calls */
    F_IDX_EARLY,     /* the idx byte read before the calls */
    F_R56_EARLY,     /* R+0x56 read before the calls */
    F_SIDE_SWAP,     /* the idx byte and the positions of the other side */
    F_NO_MASK,       /* the row word not masked by 0x7FFFFF */
    F_RET_GT,        /* fx[3] = 0x80 for r > 0 only */
    F_INDEX_GT,      /* the lookup for index > 0 only */
    F_NO_CLEAR3,     /* fx[3] not cleared before the lookup */
    F_HP_NO7FFF,     /* no test of 0x7FFF */
    F_HP_NO4,
    F_HP_NO7,
    F_HP_NOC,        /* 0xC not skipped */
    F_HP_NOD,        /* 0xD not skipped */
    F_HP_BEFORE_POS, /* the counter store before the position copies (differs when they overlap) */
    F_NO_SHIFT,      /* the words are the sign-extended halfwords, not shifted */
    F_SIDE_BYTE,     /* the side stored as a byte at +0x1A */
    F_TB_IDX,        /* fx[2] from Weapon_hit_effect_types[idx] (no times 12) */
    F_SLOT_8,        /* the counter at R + idx * 4 + 0x4FA */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    unsigned n_calls;
    int kind[3];
    u32 a[3], b[3];
} Calls;

typedef struct {
    s32 side, index;
    s32 idx;       /* the signed byte of the side */
    s32 idx_other; /* the other side's byte */
    s16 hp;
    s8 ret;        /* what the lookup double returns */
    u8 tb;         /* Weapon_hit_effect_types[idx * 12] */
    u32 row;       /* the row word D_800A2F50[index * 3] */
    s16 pos[3];    /* the side's position halfwords */
    u8 r1;         /* R[1] */
    u16 r56;       /* R+0x56 */
    int null;      /* the allocation double returns 0 */
    s32 s1off, s2off; /* the scripted stores (actor offset, -1: none) of the allocation and the lookup double */
    u8 s1val, s2val;
    int s_abs;     /* the scripted values are literal (a row); else they are xor'ed with the byte they replace, so that they change it */
} Case;

/* the expectations of a literal row: what the asm leaves (written by hand from the asm, not derived by the model) */
typedef struct {
    Case c;
    u8 want_fx3;    /* fx[3] at the end */
    int fxd_set;    /* fx[0xD] written (the lookup ran) */
    s16 want_hp;    /* the counter after */
    u32 w[3];       /* fx+0x1C, 0x20, 0x24 */
    u8 want_c;      /* fx[0xC]: R[1] after the scripted stores */
    u16 want_64;    /* fx+0x64 */
    u8 n_calls;
    u32 want_addr;  /* the lookup's address argument (the row word & 0x7FFFFF) */
    int skip_fx;    /* the record is not written (no record free) */
} Row;

static u32 recoff = REC_A;
static Calls *lg;           /* where the doubles log */
static int validate;        /* check the entry images in the doubles (baseline runs) */
static FmImg im_base, im_entry, im_exp2, im_c, im_m, im_want, im_f, im_now, im_start;
static const FmImg *alloc_exp = &im_entry; /* what the allocation double compares its entry image with (the controls point it at an independent copy) */
static Case cur;
static unsigned entry_fail, ctl_fail, entry_checked;
static unsigned ctl_fail_by[3]; /* the failures of the control runs by helper: the allocation, the lookup, any other check */

static u32 rd32u(const u8 *p) {
    u32 v;

    memcpy(&v, p, 4);
    return v;
}
static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

/* compares the live image with the expected one at a helper's entry; `ctl` runs (the controls) count a failure without failing the test */
static int ctl_mode, quiet_mode;

static int entry_ok(const FmImg *exp, const char *which) {
    int ok;

    fm_save(&im_now);
    ok = fm_equal(&im_now, exp);
    entry_checked++;
    if (!ok) {
        if (quiet_mode) {
            ctl_fail++;
            ctl_fail_by[strcmp(which, "Pool_take_child_effect_slot") == 0 ? 0 : strcmp(which, "Nearobj_slot_take") == 0 ? 1 : 2]++;
        } else
            entry_fail++;
        if (!quiet_mode) {
            fprintf(stderr, "Player_start_hit_effect: the image at the entry of %s is not the expected one\n", which);
            (void)fm_cmp("entry", "the live image", exp, &im_now);
        }
    }
    return ok;
}

static void entry_check(const FmImg *exp, const char *which) {
    int ok = entry_ok(exp, which);

    if (!ctl_mode)
        FT_CHECK(ok);
}

/* the allocation double */
static u8 *h_alloc(void) {
    lg->kind[lg->n_calls] = 1;
    lg->a[lg->n_calls] = 0;
    lg->b[lg->n_calls] = 0;
    lg->n_calls++;
    if (validate)
        entry_check(alloc_exp, "Pool_take_child_effect_slot");
    if (cur.s1off >= 0)
        ps1ram[recoff + (u32)cur.s1off] = cur.s1val;
    return cur.null ? NULL : ps1ram + FX_OFF;
}

/* the lookup double */
static s32 h_look(u8 *fx, s32 addr) {
    lg->kind[lg->n_calls] = 2;
    lg->a[lg->n_calls] = (u32)(fx - ps1ram);
    lg->b[lg->n_calls] = (u32)addr;
    lg->n_calls++;
    if (validate)
        entry_check(&im_exp2, "Nearobj_slot_take");
    if (cur.s2off >= 0)
        ps1ram[recoff + (u32)cur.s2off] = cur.s2val;
    return cur.ret;
}

static void fill(u32 off, u32 len, u32 mul, u32 add) {
    u32 k;

    for (k = 0; k < len; k++)
        ps1ram[off + k] = (u8)(add + k * mul);
}

/* the live image := the base pattern + the case's fixture; `cur` := the case with the scripted values resolved */
static void setup(const Case *c) {
    u8 *R;
    u32 pb;

    cur = *c;
    fm_load(&im_base);
    fill(FX_OFF, FX_LEN, 13, 0x5C);
    fill(recoff, REC_LEN, 7, 0x31);
    R = ps1ram + recoff;
    pb = c->side != 0 ? 0x3C8u : 0x3E0u;
    R[c->side != 0 ? 0x170 : 0x171] = (u8)c->idx;
    R[c->side != 0 ? 0x171 : 0x170] = (u8)c->idx_other;
    wr16(R, (s32)pb, (u32)(u16)c->pos[0]);
    wr16(R, (s32)pb + 2, (u32)(u16)c->pos[1]);
    wr16(R, (s32)pb + 4, (u32)(u16)c->pos[2]);
    R[1] = c->r1; /* PS1-layout */
    wr16(R, 0x56, c->r56);
    if (c->index >= 0)
        wr32(ps1ram + ROW_OFF + (u32)c->index * 12u, c->row);
    ps1ram[(u32)((s32)TB_OFF + c->idx * 12)] = c->tb;
    wr16(R + c->idx * 8, 0x4FA, (u32)(u16)c->hp); /* last: it may overlap a position halfword */
    if (!c->s_abs) {
        if (cur.s1off >= 0)
            cur.s1val = ps1ram[recoff + (u32)cur.s1off] ^ (u8)(c->s1val | 1);
        if (cur.s2off >= 0)
            cur.s2val = ps1ram[recoff + (u32)cur.s2off] ^ (u8)(c->s2val | 1);
    }
}

/* the asm */
static void hp_step(u8 *R, s32 idx) {
    u8 *slot = R + (FL(F_SLOT_8) ? idx * 4 : idx * 8) + 0x4FA;
    s32 hp = rd16s(slot);

    if ((FL(F_HP_NO7FFF) || hp != 0x7FFF) && (FL(F_HP_NO4) || idx != 4) && (FL(F_HP_NO7) || idx != 7) && (FL(F_HP_NOC) || idx != 0xC) && (FL(F_HP_NOD) || idx != 0xD))
        wr16(slot, 0, (u32)(hp - 1));
}

static void model(void) {
    u8 *R = ps1ram + recoff, *fx;
    s32 index = cur.index, side = cur.side, idx, r, sd, k;
    u32 pb, pre_r1 = R[1] /* PS1-layout */, pre_r56 = rd16u(R + 0x56) /* PS1-layout */, pre_pos[3];
    s32 pre_idx;

    sd = FL(F_SIDE_SWAP) ? side == 0 : side != 0;
    pb = sd ? 0x3C8u : 0x3E0u;
    pre_idx = (s8)R[sd ? 0x170 : 0x171];
    for (k = 0; k < 3; k++)
        pre_pos[k] = rd16u(R + pb + 2u * (u32)k);
    fx = h_alloc();
    if (fx == NULL)
        return;
    if (!FL(F_NO_CLEAR3))
        fx[3] = 0; /* PS1-layout */
    if (FL(F_INDEX_GT) ? index > 0 : index >= 0) {
        u32 row = rd32u(ps1ram + ROW_OFF + (u32)index * 12u);

        r = h_look(fx, (s32)(FL(F_NO_MASK) ? row : row & 0x7FFFFFu));
        fx[0xD] = (u8)r; /* PS1-layout */
        if (FL(F_RET_GT) ? r > 0 : r >= 0)
            fx[3] = 0x80; /* PS1-layout */
    }
    fx[0] = 1; /* PS1-layout */
    idx = FL(F_IDX_EARLY) ? pre_idx : (s8)R[sd ? 0x170 : 0x171];
    fx[2] = ps1ram[(u32)((s32)TB_OFF + (FL(F_TB_IDX) ? idx : idx * 12))]; /* PS1-layout */
    if (FL(F_HP_BEFORE_POS))
        hp_step(R, idx);
    for (k = 0; k < 3; k++)
        wr16(fx, 0x14 + 2 * k, FL(F_POS_EARLY) ? pre_pos[k] : rd16u(R + pb + 2u * (u32)k));
    if (!FL(F_HP_BEFORE_POS))
        hp_step(R, idx);
    if (FL(F_SIDE_BYTE))
        fx[0x1A] = (u8)side; /* PS1-layout */
    else
        wr16(fx, 0x1A, (u32)side);
    fx[0xC] = FL(F_REC1_EARLY) ? (u8)pre_r1 : R[1]; /* PS1-layout */
    for (k = 0; k < 3; k++)
        wr32(fx + 0x1C /* PS1-layout */ + 4 * k, FL(F_NO_SHIFT) ? (u32)rd16s(fx + 0x14 /* PS1-layout */ + 2 * k) : (u32)rd16s(fx + 0x14 /* PS1-layout */ + 2 * k) << 16);
    wr16(fx, 0x64, FL(F_R56_EARLY) ? pre_r56 : rd16u(R + 0x56)); /* PS1-layout */
}

static Calls lm, lc, lf;

static int calls_equal(const Calls *a, const Calls *b) {
    unsigned k;

    if (a->n_calls != b->n_calls)
        return 0;
    for (k = 0; k < a->n_calls; k++)
        if (a->kind[k] != b->kind[k] || a->a[k] != b->a[k] || a->b[k] != b->b[k])
            return 0;
    return 1;
}

/* the model, then the C, from the entry image (taken now); the entry image is put back after each */
static void run_both(const Case *c, int check_entries) {
    setup(c);
    fm_save(&im_entry);
    fm_copy(&im_exp2, &im_entry);
    if (cur.s1off >= 0)
        im_exp2.ram[recoff + (u32)cur.s1off] = cur.s1val;
    im_exp2.ram[FX_OFF + 3] = 0;
    validate = check_entries;
    flaw = F_NONE;
    memset(&lm, 0, sizeof(lm));
    lg = &lm;
    model();
    fm_save(&im_m);
    fm_load(&im_entry);
    memset(&lc, 0, sizeof(lc));
    lg = &lc;
    Player_start_hit_effect((SVECTOR *)(ps1ram + 0x100), 7, ps1ram + recoff, c->index, c->side);
    fm_save(&im_c);
    fm_load(&im_entry);
    validate = 0;
}

static unsigned rej[F_NFLAW], flawruns[F_NFLAW];

/* a flawed model on the entry image: rejected when its image or its calls differ from the C's */
static void run_flawed(int f) {
    validate = 0;
    memset(&lf, 0, sizeof(lf));
    lg = &lf;
    flaw = f;
    model();
    flaw = F_NONE;
    fm_save(&im_f);
    fm_load(&im_entry);
    flawruns[f]++;
    if (!fm_equal(&im_f, &im_c) || !calls_equal(&lf, &lc))
        rej[f]++;
}

typedef struct {
    unsigned n_cases, null, nolook, look_neg, look_zero, look_pos, side0, side1, skip4, skip7, skipC, skipD, hp7fff, hpwrap, idxneg, overlap, scripted1, scripted2, n_far, n_far_ok,
        n_place[3], ctl, ctl_ok, n_rows;
} Counts;
static Counts ct;
static unsigned row_fail;

static const Row rows[] = {
    /* side 0, no lookup (index -1), idx 2: the counter 10 -> 9 */
    {.c = {.side = 0, .index = -1, .idx = 2, .idx_other = 9, .hp = 10, .ret = 0, .tb = 0x33, .row = 0, .pos = {1, 2, 3}, .r1 = 0x5A, .r56 = 0x1234, .s1off = -1, .s2off = -1},
     .want_fx3 = 0, .fxd_set = 0, .want_hp = 9, .w = {0x00010000u, 0x00020000u, 0x00030000u}, .want_c = 0x5A, .want_64 = 0x1234, .n_calls = 1, .want_addr = 0},
    /* side 1, lookup result 0: fx[3] = 0x80, the address masked to 23 bits (0xFF812345 -> 0x012345), negative positions */
    {.c = {.side = 1, .index = 0, .idx = 3, .idx_other = 6, .hp = 5, .ret = 0, .tb = 0x44, .row = 0xFF812345u, .pos = {-1, -32768, 0x7FFF}, .r1 = 0xC3, .r56 = 0xFFFF, .s1off = -1, .s2off = -1},
     .want_fx3 = 0x80, .fxd_set = 1, .want_hp = 4, .w = {0xFFFF0000u, 0x40000000u * 2u /* -32768 << 16 */, 0x7FFF0000u}, .want_c = 0xC3, .want_64 = 0xFFFF, .n_calls = 2, .want_addr = 0x012345u},
    /* lookup result -1: fx[3] stays 0, fx[0xD] = 0xFF; idx 4: the counter is kept */
    {.c = {.side = 1, .index = 5, .idx = 4, .idx_other = 8, .hp = 7, .ret = -1, .tb = 0x10, .row = 0x00ABCDEFu, .pos = {10, -10, 300}, .r1 = 0x01, .r56 = 0x8000, .s1off = -1, .s2off = -1},
     .want_fx3 = 0, .fxd_set = 1, .want_hp = 7, .w = {0x000A0000u, 0xFFF60000u, 0x012C0000u}, .want_c = 0x01, .want_64 = 0x8000, .n_calls = 2, .want_addr = 0x2BCDEFu},
    /* result 127, row 0x7FFFFFFF -> 0x7FFFFF; idx 7: kept */
    {.c = {.side = 0, .index = 2, .idx = 7, .idx_other = 1, .hp = 0x100, .ret = 127, .tb = 0xFE, .row = 0x7FFFFFFFu, .pos = {0x100, 0x200, 0x300}, .r1 = 0x80, .r56 = 0x0001, .s1off = -1, .s2off = -1},
     .want_fx3 = 0x80, .fxd_set = 1, .want_hp = 0x100, .w = {0x01000000u, 0x02000000u, 0x03000000u}, .want_c = 0x80, .want_64 = 0x0001, .n_calls = 2, .want_addr = 0x7FFFFFu},
    /* idx 0xC: kept (a negative counter); the row word 0xFF800000 masks to the address 0 */
    {.c = {.side = 0, .index = 1, .idx = 0xC, .idx_other = 0xD, .hp = -5, .ret = 1, .tb = 0x01, .row = 0xFF800000u, .pos = {0, 0, 0}, .r1 = 0x00, .r56 = 0x0000, .s1off = -1, .s2off = -1},
     .want_fx3 = 0x80, .fxd_set = 1, .want_hp = -5, .w = {0, 0, 0}, .want_c = 0x00, .want_64 = 0x0000, .n_calls = 2, .want_addr = 0},
    /* idx 0xD: kept; result -128 */
    {.c = {.side = 1, .index = 3, .idx = 0xD, .idx_other = 0xC, .hp = 1, .ret = -128, .tb = 0x02, .row = 0x00000004u, .pos = {5, 6, 7}, .r1 = 0x7F, .r56 = 0x0102, .s1off = -1, .s2off = -1},
     .want_fx3 = 0, .fxd_set = 1, .want_hp = 1, .w = {0x00050000u, 0x00060000u, 0x00070000u}, .want_c = 0x7F, .want_64 = 0x0102, .n_calls = 2, .want_addr = 4},
    /* idx 0xB: decremented (0x7FFE -> 0x7FFD) */
    {.c = {.side = 0, .index = -1, .idx = 0xB, .idx_other = 0x4, .hp = 0x7FFE, .ret = 0, .tb = 0x03, .row = 0, .pos = {-5, -6, -7}, .r1 = 0x11, .r56 = 0x2222, .s1off = -1, .s2off = -1},
     .want_fx3 = 0, .fxd_set = 0, .want_hp = 0x7FFD, .w = {0xFFFB0000u, 0xFFFA0000u, 0xFFF90000u}, .want_c = 0x11, .want_64 = 0x2222, .n_calls = 1, .want_addr = 0},
    /* idx 0xE: decremented (0 -> -1) */
    {.c = {.side = 1, .index = -1, .idx = 0xE, .idx_other = 0x4, .hp = 0, .ret = 0, .tb = 0x04, .row = 0, .pos = {1, 1, 1}, .r1 = 0x12, .r56 = 0x3333, .s1off = -1, .s2off = -1},
     .want_fx3 = 0, .fxd_set = 0, .want_hp = -1, .w = {0x00010000u, 0x00010000u, 0x00010000u}, .want_c = 0x12, .want_64 = 0x3333, .n_calls = 1, .want_addr = 0},
    /* the counter 0x7FFF is kept */
    {.c = {.side = 0, .index = -1, .idx = 3, .idx_other = 5, .hp = 0x7FFF, .ret = 0, .tb = 0x05, .row = 0, .pos = {2, 3, 4}, .r1 = 0x13, .r56 = 0x4444, .s1off = -1, .s2off = -1},
     .want_fx3 = 0, .fxd_set = 0, .want_hp = 0x7FFF, .w = {0x00020000u, 0x00030000u, 0x00040000u}, .want_c = 0x13, .want_64 = 0x4444, .n_calls = 1, .want_addr = 0},
    /* the counter 0x8000 - 1 stored as a halfword: 0x7FFF */
    {.c = {.side = 1, .index = -1, .idx = 3, .idx_other = 5, .hp = -32768, .ret = 0, .tb = 0x06, .row = 0, .pos = {3, 4, 5}, .r1 = 0x14, .r56 = 0x5555, .s1off = -1, .s2off = -1},
     .want_fx3 = 0, .fxd_set = 0, .want_hp = 0x7FFF, .w = {0x00030000u, 0x00040000u, 0x00050000u}, .want_c = 0x14, .want_64 = 0x5555, .n_calls = 1, .want_addr = 0},
    /* a negative idx (-3: the table byte 36 bytes below Weapon_hit_effect_types, the counter 24 bytes below R + 0x4FA) */
    {.c = {.side = 0, .index = -1, .idx = -3, .idx_other = 5, .hp = 100, .ret = 0, .tb = 0x07, .row = 0, .pos = {6, 7, 8}, .r1 = 0x15, .r56 = 0x6666, .s1off = -1, .s2off = -1},
     .want_fx3 = 0, .fxd_set = 0, .want_hp = 99, .w = {0x00060000u, 0x00070000u, 0x00080000u}, .want_c = 0x15, .want_64 = 0x6666, .n_calls = 1, .want_addr = 0},
    /* idx -128 and 127 (the extremes of the slot) */
    {.c = {.side = 1, .index = -1, .idx = -128, .idx_other = 5, .hp = -2, .ret = 0, .tb = 0x08, .row = 0, .pos = {7, 8, 9}, .r1 = 0x16, .r56 = 0x7777, .s1off = -1, .s2off = -1},
     .want_fx3 = 0, .fxd_set = 0, .want_hp = -3, .w = {0x00070000u, 0x00080000u, 0x00090000u}, .want_c = 0x16, .want_64 = 0x7777, .n_calls = 1, .want_addr = 0},
    {.c = {.side = 0, .index = -1, .idx = 127, .idx_other = 5, .hp = 3, .ret = 0, .tb = 0x09, .row = 0, .pos = {8, 9, 10}, .r1 = 0x17, .r56 = 0x8888, .s1off = -1, .s2off = -1},
     .want_fx3 = 0, .fxd_set = 0, .want_hp = 2, .w = {0x00080000u, 0x00090000u, 0x000A0000u}, .want_c = 0x17, .want_64 = 0x8888, .n_calls = 1, .want_addr = 0},
    /* no record free: one call, nothing written (the scripted store of the allocation double still happens: R[1] = 0x77) */
    {.c = {.side = 0, .index = 4, .idx = 2, .idx_other = 9, .hp = 10, .ret = 0, .tb = 0x33, .row = 0x11111111u, .pos = {1, 2, 3}, .r1 = 0x5A, .r56 = 0x1234, .null = 1, .s1off = 1, .s1val = 0x77, .s_abs = 1, .s2off = -1},
     .want_fx3 = 0, .fxd_set = 0, .want_hp = 10, .w = {0, 0, 0}, .want_c = 0, .want_64 = 0, .n_calls = 1, .want_addr = 0, .skip_fx = 1},
    /* the allocation double stores R[1] = 0x77: the record's byte +0xC takes the new value (R[1] is read after the call) */
    {.c = {.side = 0, .index = -1, .idx = 2, .idx_other = 9, .hp = 10, .ret = 0, .tb = 0x33, .row = 0, .pos = {1, 2, 3}, .r1 = 0x5A, .r56 = 0x1234, .s1off = 1, .s1val = 0x77, .s_abs = 1, .s2off = -1},
     .want_fx3 = 0, .fxd_set = 0, .want_hp = 9, .w = {0x00010000u, 0x00020000u, 0x00030000u}, .want_c = 0x77, .want_64 = 0x1234, .n_calls = 1, .want_addr = 0},
    /* the lookup double stores the byte R+0x3CA = 0x55 (side 1, the y halfword 0x0200 -> 0x0255, read after the lookup) */
    {.c = {.side = 1, .index = 6, .idx = 3, .idx_other = 6, .hp = 8, .ret = 0, .tb = 0x44, .row = 0x00000030u, .pos = {1, 0x0200, 3}, .r1 = 0xC3, .r56 = 0xFFFF, .s1off = -1, .s2off = 0x3CA, .s2val = 0x55, .s_abs = 1},
     .want_fx3 = 0x80, .fxd_set = 1, .want_hp = 7, .w = {0x00010000u, 0x02550000u, 0x00030000u}, .want_c = 0xC3, .want_64 = 0xFFFF, .n_calls = 2, .want_addr = 0x30u},
    /* both stores in one run: the allocation double stores R[1] = 0x66, the lookup double the byte R+0x3E1 */
    {.c = {.side = 0, .index = 9, .idx = 5, .idx_other = 6, .hp = 20, .ret = 1, .tb = 0x45, .row = 0x00000090u, .pos = {0x0101, 0x0202, 0x0303}, .r1 = 0x5A, .r56 = 0x1357, .s1off = 1, .s1val = 0x66,
           .s2off = -1, .s_abs = 1},
     .want_fx3 = 0x80, .fxd_set = 1, .want_hp = 19, .w = {0x01010000u, 0x02020000u, 0x03030000u}, .want_c = 0x66, .want_64 = 0x1357, .n_calls = 2, .want_addr = 0x90u},
};

/* the literal image of a row: the entry image plus exactly the stores the asm makes */
static void want_row(const Row *x) {
    const Case *c = &x->c;
    u8 *fx = im_want.ram + FX_OFF;
    u8 *R = im_want.ram + recoff;
    u32 k;

    fm_copy(&im_want, &im_entry);
    if (c->s1off >= 0)
        R[c->s1off] = c->s1val;
    if (x->skip_fx)
        return;
    if (c->index >= 0 && c->s2off >= 0)
        R[c->s2off] = c->s2val;
    fx[0] = 1; /* PS1-layout */
    fx[2] = c->tb; /* PS1-layout */
    fx[3] = x->want_fx3; /* PS1-layout */
    fx[0xC] = x->want_c; /* PS1-layout */
    if (x->fxd_set)
        fx[0xD] = (u8)c->ret; /* PS1-layout */
    for (k = 0; k < 3; k++) {
        const u32 pos = (u32)(u16)(k == 1 && c->s2off == 0x3CA ? 0x0255 : c->pos[k]);

        fx[0x14 + 2 * k] = (u8)pos;
        fx[0x15 + 2 * k] = (u8)(pos >> 8);
        memcpy(fx + 0x1C + 4 * k, &x->w[k], 4); /* PS1-layout */
    }
    fx[0x1A] = (u8)c->side; /* PS1-layout */
    fx[0x1B] = 0; /* PS1-layout */
    fx[0x64] = (u8)x->want_64; /* PS1-layout */
    fx[0x65] = (u8)(x->want_64 >> 8); /* PS1-layout */
    R[0x4FA + c->idx * 8] = (u8)x->want_hp;
    R[0x4FB + c->idx * 8] = (u8)((u16)x->want_hp >> 8);
}

static void count_far(void) {
    ct.n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &ct.n_far);
}

static void row_run(const Row *x) {
    int ok, f;
    Calls want;

    recoff = REC_A;
    run_both(&x->c, 1);
    want_row(x);
    memset(&want, 0, sizeof(want));
    want.n_calls = x->n_calls;
    want.kind[0] = 1;
    want.kind[1] = 2;
    want.a[1] = FX_OFF;
    want.b[1] = x->want_addr;
    ok = !fm_cmp("row", "the C", &im_want, &im_c) && !fm_cmp("row", "the model", &im_want, &im_m) && calls_equal(&lc, &want) && calls_equal(&lm, &want);
    if (!ok)
        row_fail++;
    FT_CHECK(ok);
    FT_CHECK(fi_control(im_want.ram + recoff, im_c.ram + recoff, im_m.ram + recoff, REC_LEN));
    FT_CHECK(fi_control(im_want.ram + FX_OFF, im_c.ram + FX_OFF, im_m.ram + FX_OFF, FX_LEN));
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    ct.n_rows++;
}

static s16 pick_s16(void) {
    static const s16 edge[] = {0, 1, -1, 2, -2, 0x7FFF, -0x8000, 0x100, -0x100, 0x4000, -0x7FFF};
    u32 r = rng();

    return r % 5 < 2 ? edge[(r >> 4) % (sizeof(edge) / sizeof(edge[0]))] : (s16)(rng() >> 5);
}

static void gen(Case *c) {
    static const s8 idx_edge[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, -1, -2, -128, 127, 126, -127, -34, -36, -37, -39};
    static const s32 off_edge[] = {1, 0x56, 0x57, 0x170, 0x171, 0x3C8, 0x3C9, 0x3CA, 0x3CB, 0x3CC, 0x3E0, 0x3E1, 0x3E2, 0x3E3, 0x3E4, 0x3E5};
    static const s16 hp_edge[] = {0x7FFF, -32768, 0, 1, -1, 2, 0x7FFE, -2};
    static const s8 ret_edge[] = {-128, -1, 0, 1, 127};
    u32 t;

    memset(c, 0, sizeof(*c));
    c->side = (s32)(rng() % 2);
    t = rng() % 12;
    c->index = t < 2 ? -1 : t == 2 ? -(s32)(rng() % 1000) - 1 : t == 3 ? 0 : (s32)(rng() % 251);
    t = rng() % 10;
    c->idx = t < 5 ? idx_edge[rng() % sizeof(idx_edge)] : t == 5 ? (c->side != 0 ? -38 : -35) : (s8)rng();
    c->idx_other = (s8)rng();
    c->hp = rng() % 2 ? hp_edge[rng() % (sizeof(hp_edge) / sizeof(hp_edge[0]))] : (s16)(rng() >> 3);
    c->ret = rng() % 3 ? ret_edge[rng() % sizeof(ret_edge)] : (s8)rng();
    c->tb = (u8)rng();
    c->row = rng();
    c->pos[0] = pick_s16();
    c->pos[1] = pick_s16();
    c->pos[2] = pick_s16();
    c->r1 = (u8)rng();
    c->r56 = (u16)rng();
    c->null = rng() % 8 == 0;
    c->s1off = -1;
    c->s2off = -1;
    if (rng() % 3 == 0) {
        c->s1off = off_edge[rng() % (sizeof(off_edge) / sizeof(off_edge[0]))];
        c->s1val = (u8)rng();
    }
    if (rng() % 3 == 0) {
        c->s2off = off_edge[rng() % (sizeof(off_edge) / sizeof(off_edge[0]))];
        c->s2val = (u8)rng();
    }
}

static void run_case(void) {
    Case c;
    u32 pl, k;
    int ok, f;
    s32 idx;

    gen(&c);
    pl = rng() % 3;
    recoff = pl == 0 ? REC_A : pl == 1 ? REC_B : REC_C;
    run_both(&c, 1);
    ct.n_place[pl]++;
    ok = fm_equal(&im_c, &im_m) && calls_equal(&lc, &lm);
    if (!ok) {
        fprintf(stderr, "random case %u (side %d index %d idx %d): the C and the model differ\n", ct.n_cases, (int)c.side, (int)c.index, (int)c.idx);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
    }
    FT_CHECK(ok);
    idx = c.idx;
    ct.null += c.null;
    ct.nolook += !c.null && c.index < 0;
    ct.look_neg += !c.null && c.index >= 0 && c.ret < 0;
    ct.look_zero += !c.null && c.index >= 0 && c.ret == 0;
    ct.look_pos += !c.null && c.index >= 0 && c.ret > 0;
    ct.side0 += !c.null && c.side == 0;
    ct.side1 += !c.null && c.side != 0;
    ct.skip4 += !c.null && idx == 4;
    ct.skip7 += !c.null && idx == 7;
    ct.skipC += !c.null && idx == 0xC;
    ct.skipD += !c.null && idx == 0xD;
    ct.hp7fff += !c.null && c.hp == 0x7FFF;
    ct.hpwrap += !c.null && c.hp == -32768 && idx != 4 && idx != 7 && idx != 0xC && idx != 0xD;
    ct.idxneg += !c.null && idx < 0;
    ct.overlap += !c.null && ((c.side != 0 && idx == -38) || (c.side == 0 && idx == -35));
    ct.scripted1 += c.s1off >= 0;
    ct.scripted2 += !c.null && c.index >= 0 && c.s2off >= 0;
    if (ct.n_cases % 8 == 0) {
        fm_copy(&im_want, &im_m);
        count_far();
    }
    if (ct.n_cases < 4000)
        for (f = F_NONE + 1; f < F_NFLAW; f++)
            run_flawed(f);
    (void)k;
    ct.n_cases++;
}

/* the controls of the entry-image check: a byte changed in the live image must be seen, and seen no more once restored; and across the compiled call: with the expected image of the lookup
 * entry made wrong on purpose (the byte the allocation double stores left out), the C's run and the model's run each fail that one check, and with it restored neither does */
static void entry_controls(void) {
    const Row *x = &rows[16];
    unsigned before_a, before_l;
    static const u32 offs[] = {FX_OFF + 3, REC_A + 0x170, 0x001F0010u, ROW_OFF + 12, REC_A + 1, FX_OFF + 0x68};
    unsigned k, before;

    recoff = REC_A;
    run_both(&x->c, 0);
    setup(&x->c);
    fm_save(&im_entry);
    for (k = 0; k < sizeof(offs) / sizeof(offs[0]); k++) {
        quiet_mode = 1;
        ps1ram[offs[k]] ^= 0x5A; /* change */
        ct.ctl++;
        ct.ctl_ok += !entry_ok(&im_entry, "control");
        ps1ram[offs[k]] ^= 0x5A; /* restore */
        ct.ctl++;
        ct.ctl_ok += entry_ok(&im_entry, "control");
        quiet_mode = 0;
    }
    g_scratch[0x10] ^= 0x5A;
    quiet_mode = 1;
    ct.ctl++;
    ct.ctl_ok += !entry_ok(&im_entry, "control");
    g_scratch[0x10] ^= 0x5A;
    ct.ctl++;
    ct.ctl_ok += entry_ok(&im_entry, "control");
    quiet_mode = 0;
    /* the wrong expected image at the lookup's entry, through the compiled calls (the C) and the model: the first pair of runs with the byte the allocation double stores left wrong (change),
     * the second pair with it right (restore) */
    for (k = 0; k < 4; k++) {
        recoff = REC_A;
        setup(&x->c);
        fm_save(&im_entry);
        fm_copy(&im_exp2, &im_entry);
        im_exp2.ram[recoff + (u32)cur.s1off] = cur.s1val;
        im_exp2.ram[FX_OFF + 3] = 0;
        if (k < 2)
            im_exp2.ram[recoff + (u32)cur.s1off] ^= 0x5A; /* change */
        validate = 1;
        ctl_mode = 1;
        quiet_mode = 1;
        before = ctl_fail;
        memset(&lc, 0, sizeof(lc));
        lg = &lc;
        if (k % 2 == 0)
            Player_start_hit_effect((SVECTOR *)(ps1ram + 0x100), 7, ps1ram + recoff, x->c.index, x->c.side);
        else
            model();
        validate = 0;
        ctl_mode = 0;
        quiet_mode = 0;
        ct.ctl++;
        ct.ctl_ok += k < 2 ? ctl_fail == before + 1 : ctl_fail == before;
        fm_load(&im_entry);
    }
    /* the allocation's own control: the input Pool_take_child_effect_slot reads (its in-use word Pool_child_effect_in_use) is changed in the live image after an independent copy of the starting image was saved (the allocation
     * double compares with that copy), and the compiled caller runs (the C, then the model): the change must register as an allocation-entry failure (and, as the double does not put it back, as a
     * lookup-entry failure too); with the word restored first, the same runs must register neither */
    for (k = 0; k < 4; k++) {
        recoff = REC_A;
        setup(&x->c);
        fm_save(&im_start);
        fm_copy(&im_entry, &im_start);
        fm_copy(&im_exp2, &im_start);
        im_exp2.ram[recoff + (u32)cur.s1off] = cur.s1val;
        im_exp2.ram[FX_OFF + 3] = 0;
        if (k < 2)
            ps1ram[ALLOC_IN_USE_OFF] ^= 0x5A; /* change */
        alloc_exp = &im_start;
        validate = 1;
        ctl_mode = 1;
        quiet_mode = 1;
        before_a = ctl_fail_by[0];
        before_l = ctl_fail_by[1];
        memset(&lc, 0, sizeof(lc));
        lg = &lc;
        if (k % 2 == 0)
            Player_start_hit_effect((SVECTOR *)(ps1ram + 0x100), 7, ps1ram + recoff, x->c.index, x->c.side);
        else
            model();
        validate = 0;
        ctl_mode = 0;
        quiet_mode = 0;
        alloc_exp = &im_entry;
        ct.ctl++;
        ct.ctl_ok += k < 2 ? ctl_fail_by[0] == before_a + 1 && ctl_fail_by[1] == before_l + 1 : ctl_fail_by[0] == before_a && ctl_fail_by[1] == before_l;
        fm_load(&im_start);
    }
}

void functest_Player_start_hit_effect(void) {
    int i, f;
    static FmImg saved;
    unsigned nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    ft_hook_Pool_take_child_effect_slot = h_alloc;
    ft_hook_Nearobj_slot_take = h_look;
    FT_CHECK((u8 *)D_800A2F50 == ps1ram + ROW_OFF && (u8 *)Weapon_hit_effect_types == ps1ram + TB_OFF);
    for (i = 0; i < (int)nrows; i++)
        row_run(&rows[i]);
    FT_CHECK(row_fail == 0);
    FT_CHECK(ct.n_far == 2 * nrows && ct.n_far_ok == ct.n_far);
    entry_controls();
    FT_CHECK(ct.ctl == 2 * 6 + 2 + 4 + 4 && ct.ctl_ok == ct.ctl);
    for (i = 0; i < 6000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr,
                "80035724 counts: cases %u null %u nolook %u look -/0/+ %u %u %u side0 %u side1 %u skip4 %u skip7 %u skipC %u skipD %u hp7fff %u hpwrap %u idxneg %u overlap %u s1 %u s2 %u place %u %u %u far %u entries %u\n",
                ct.n_cases, ct.null, ct.nolook, ct.look_neg, ct.look_zero, ct.look_pos, ct.side0, ct.side1, ct.skip4, ct.skip7, ct.skipC, ct.skipD, ct.hp7fff, ct.hpwrap, ct.idxneg, ct.overlap,
                ct.scripted1, ct.scripted2, ct.n_place[0], ct.n_place[1], ct.n_place[2], ct.n_far, entry_checked);
    FT_CHECK(entry_fail == 0);
    FT_CHECK(ct.null > 300 && ct.nolook > 1000 && ct.look_neg > 300 && ct.look_zero > 100 && ct.look_pos > 300 && ct.side0 > 1500 && ct.side1 > 1500);
    FT_CHECK(ct.skip4 > 50 && ct.skip7 > 50 && ct.skipC > 50 && ct.skipD > 50 && ct.hp7fff > 100 && ct.hpwrap > 50 && ct.idxneg > 1000 && ct.overlap > 100);
    FT_CHECK(ct.scripted1 > 1500 && ct.scripted2 > 800);
    for (i = 0; i < 3; i++)
        FT_CHECK(ct.n_place[i] > 1500);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Player_start_hit_effect: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Player_start_hit_effect: %u rows + %u cases; %u entry-image checks (%u controls, all as expected), %u far-store controls (all rejected); flawed models rejected:", ct.n_rows, ct.n_cases,
           entry_checked, ct.ctl, ct.n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    ft_hook_Pool_take_child_effect_slot = NULL;
    ft_hook_Nearobj_slot_take = NULL;
    recoff = REC_A;
    fm_load(&saved);
}
