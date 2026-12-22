/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, flag numbers, scratchpad offsets and masks derived by hand from the asm. */
/* Equivalence test of `Stg_entry_setup` (MATCHING since m7-farmhits7) of the st03 overlay (src/ovl/st03/area_spawns_and_forest_scenes.c; the C symbol of the PC build is st03__Stg_entry_setup; m7-card-t9i).
 * It sets up the draw parameters of the title controller's entry D_800C1B61 selects (the sibling of st05's `Stg_entry_setup` (was `func_801008F4`), whose test is st05_Stg_entry_setup_dbl.c).
 * All six callees are replaced by **recording doubles** (test doubles of pc_functest, not the production functions; the hooks are NULL outside this test):
 *   Backdrop_load_layers (the table), Sce_flag_test (flag query), Stage_spawn_entry_list (spawn list), Scene_apply_environment (block and record), Map_overlay_select_stage_row (mode) and the asm
 *   Stg_setup_area_locks (C since the commit after this one's, but in the same translation unit, so tools/pc/configure_pc.py FUNCTEST_OVL_DOUBLES weakens it and wraps.c defines
 *   the strong st03__Stg_setup_area_locks: the generic hook, FTG_ST03_7B4).
 * Every double logs one record at entry: the kind, both arguments (a pointer as the RAM offset it points to), a snapshot of the state the asm's stores depend on (scratchpad
 * 0x40..0x57, the three Game_work bytes D_800C1B89..8B, D_800B55FE, the player record's byte 0 and byte 0x44E, D_800C1B61, D_800C1B62, D_800C356D) and **the complete inputs of
 * the production callee** (capture(): audited from the callees' C; the spawn list up to and including its -1 terminator, the eleven table words and the records they point to, the
 * block and the record, the globals, pool words and Sce_flag bytes each reads, and for Stg_setup_area_locks the flag bytes of its table entries and, when St03_landing_effects_spawned is 1, the four
 * words at St03_landing_effect_handles), then performs the case's scripted effect (a store into the image, "the callee changed this byte":
 * D_800C1B61 or D_800C1B62 after the n-th call of a kind) and returns the case's scripted value (the flag query of a flag number: any nonzero pattern is true). The doubles have no
 * other effect, so the whole image after the C run is the function's own stores and the scripted ones.
 *
 * **Fixtures** (seed_entry, fixture_ok): a case is in the game's data domain (the entry byte 0..4, D_800C1B62 0..11, every scripted value too) unless it is marked `stress`. The five
 * entries' tables are seeded structurally valid (table words that are RAM addresses of the right segment and alignment, eleven child words each null or the address of a 22-byte
 * record, spawn lists of supported kinds ended by a -1 flag within the block, block indices 0..35, record extents), and fixture_ok() asserts that after all setup stores for the start
 * values and for every value a scripted store can give the two bytes; domain_ok_now() asserts it again after every store of the run, and args_ok() the pointer arguments of the
 * logged calls. St03_landing_effects_spawned is 0 or 1 in every case (Case.sel; both in the literal rows, the grid, which runs each place value with 0 and with 1, and the random cases); when it is 1
 * the four words at St03_landing_effect_handles, which St03_set_forest_landing_effects_state_2 writes through (StgRec destinations), are seeded as valid addresses (KSEG0/KSEG1, aligned, a whole 0x574-byte record inside the RAM)
 * and sel_ok() asserts that in the same places as the rest (a domain case with St03_landing_effects_spawned 1 and an invalid word is a failed fixture). The table St03_area_lock_ids gets 0..8 nonzero flag
 * numbers (seed_flagtab) and the Sce_flag array is random through the byte of the largest flag (0x8DF >> 3). A `stress` case (an entry byte outside 0..4, D_800C1B62 above 11: raw bytes, outside the game's data) keeps random words for the entries that have no structure and is
 * counted apart; it exercises the function's branches on any byte, not the game's data.
 *
 * **Controls** (run_controls): for the domain cases without a scripted store, each byte a callee reads (written out by hand from the audit: every field of the list's records and
 * its terminator, `list + 40` among them, the table words and children, the block and record ends, the globals and the pool words, the flag bytes, D_800C1B62, the table St03_area_lock_ids
 * and its entries, the Sce_flag bytes of the flags a + 0x7C0 and a + 0x7E0 of every active entry of St03_area_lock_ids, and the four St03_landing_effect_handles words when St03_landing_effects_spawned is 1) is changed at the entry of its real compiled call and put back before the call returns, so the final image is untouched; the log of that run must differ from the
 * unchanged run's (a snapshot that did not take the byte lets it survive) and the image must equal it (the change was undone). Every one must be rejected.
 *
 * The expectation is `model()`, the asm of Stg_entry_setup step by step in its order (Stg_entry_setup.s of the matching build's split) on a copy of the start image, with its
 * registers: **the entry byte is loaded into t0 after Backdrop_load_layers and the branch tests use t0**; the tables after the branch read it again (the flag queries may have
 * changed it), and the block and record indices read it again after Stage_spawn_entry_list. D_800C1B62 is loaded once, signed, after the draw parameters. It makes the same calls through
 * the same record function, so the call log (count, order, arguments, snapshots) and the final 2 MiB image and scratchpad must equal the C run's.
 *
 * Independent of the model, `literal rows` state the expected call list (kind, arguments), the scratchpad 0x40..0x57 and the state bytes by literal numbers and require the
 * rest of the image to be unchanged. Flawed models (the controls: a cached entry byte after the queries or after Stage_spawn_entry_list, the branches of D_800C1B62 swapped, flag 0x1A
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
#include <stdlib.h>
#include <string.h>

void st03__Stg_entry_setup(void);

#define O_IDX 0x000C1B61u
#define O_B62 0x000C1B62u
#define O_PLACE 0x000C356Du
#define O_89 0x000C1B89u /* D_800C1B89, 8A, 8B */
#define O_PL 0x000B51B0u /* the player record: byte 0 and byte 0x44E, which is D_800B55FE (0xB51B0 + 0x44E) */
#define O_55FE (O_PL + 0x44Eu)
#define O_T146 0x001146C4u /* five words: the tables Backdrop_load_layers gets */
#define O_T491 0x00114918u /* five words: the spawn lists */
#define O_T4B7 0x00114B7Cu /* five words */
#define O_REC 0x00114BA0u  /* five 40-byte records */
#define O_BLK 0x00114D08u  /* the blocks (8 bytes apart in the index) */
#define O_BIDX 0x00114F08u /* five words: the block index */
#define O_T4 0x00164004u   /* five 8-byte entries x, y, w, h, word */
#define O_STAGE 0x000C1B60u /* Game_stage; Stage_spawn_entry_list reads the halfword (the entry byte D_800C1B61 is its high byte) */
#define O_356C 0x000C356Cu  /* Backdrop_load_layers reads this byte (-1: look at the scene record's first byte) */
#define O_4C48 0x000C4C48u  /* the scene record; Backdrop_load_layers reads its first byte */
#define O_SCEF 0x000BE378u  /* Sce_flag: Sce_flag_test reads the byte (flag >> 3) */
#define O_88 0x000C1B88u    /* the word Stage_spawn_entry_list compares with the stage for a kind 0x60 entry of selector 0x11 */
#define O_PLACED 0x0009888Cu /* Pool_player_in_use: read and written for a kind 0 entry */
#define O_7E0 0x001152E0u   /* st03 St03_landing_effects_spawned (Stg_setup_area_locks compares it with 1) */
#define O_7E4 0x001152E4u   /* st03 St03_area_lock_ids: the 8-byte table Stg_setup_area_locks hands to Scene_apply_area_lock_rows */
#define O_7EC 0x001152ECu   /* st03 St03_area_lock_flag_rows: the 8-byte entries, indexed by D_800C1B62 (and 12..14) */
#define O_CA70 0x0011CA70u  /* st03 St03_landing_effect_handles: four destination addresses (StgRec) St03_set_forest_landing_effects_state_2 writes through when St03_landing_effects_spawned is 1 */
#define STGREC_SIZE 0x574u  /* sizeof(StgRec) */
#define DEST(i) (0x001B0000u + (i)*0x600u) /* the four destination records */
#define CHILD(e, i) (0x001A4000u + ((e)*11u + (i)) * 0x40u) /* the 22-byte records the eleven table words point at */
#define TAB(e) (0x001A0000u + (e)*0x100u) /* the 44-byte draw table of entry e (Backdrop_load_layers's argument) */
#define LST(e) (0x001A1000u + (e)*0x100u) /* the spawn list of entry e */
#define SRC(e) (O_BLK + 8u * ((e) + 1u))
#define REC(e) (O_REC + 40u * (e))
#define NREC 5u             /* records of a spawn list (up to), terminator not counted */
#define LSTMAX 9u           /* the snapshot walks up to this many 20-byte records (an unterminated list stops here) */

/* the in-use words of the six pools Stage_spawn_entry_list's helpers allocate from (Pool_take_class20_actor/498/518/618/6BC/734): the only state they read */
static const u32 POOLW[] = {0x000987E8u, 0x00098B20u, 0x000987CCu, 0x00098838u, 0x0009883Cu, 0x000987ECu, 0x000989CCu};

enum { K_Q = 1, K_22, K_EA, K_71, K_DC, K_7B, K_N };

typedef struct {
    u32 kind, a, b;
    u8 st[40];
    u32 inlen;
    u8 in[0x200]; /* the callee's complete inputs (capture()) */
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
    int stress; /* 1: raw-byte stress, outside the game's data domain (entry byte not 0..4, D_800C1B62 not 0..11): the fixture rules are not applied */
    u32 sel;    /* St03_landing_effects_spawned: 0 or 1 (1: Stg_setup_area_locks calls St03_set_forest_landing_effects_state_2, which reads the four words at St03_landing_effect_handles) */
} Case;

enum {
    F_NONE, F_CACHE_IDX, F_CACHE_IDX2, F_B62_SWAP, F_Q_SWAP, F_Q3_ALWAYS, F_OR1, F_E0_ZERO, F_DEF_ONE, F_PLACE_U, F_89_WRONG, F_ORDER, F_NO_DC, F_NO_7B, F_STRAY_RAM, F_STRAY_SCR,
    F_B1_NO_8B, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "cached entry byte (tables after the queries)", "cached entry byte (after Stage_spawn_entry_list)", "D_800C1B62 branches swapped",
                                               "flags 0x1A and 3 swapped", "flag 3 also asked after 0x1A", "|= 1", "entry 0/2 byte 0x44E zero", "default byte 0x44E one",
                                               "unsigned place", "Game_work byte 0x89 wrong", "calls swapped (800371A0 before 8002EA50)", "Map_overlay_select_stage_row never called",
                                               "Stg_setup_area_locks never called", "stray RAM store", "stray scratchpad store", "entry 1 (b62 != 0) leaves 0x8B"};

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

static int in_ram(u32 off, u32 len) {
    return off != 0xFFFFFFFFu && off <= PS1_RAM_SIZE && len <= PS1_RAM_SIZE - off;
}
static void snap(u8 *dst, u32 from, u32 len) {
    if (in_ram(from, len)) {
        memcpy(dst, ps1ram + from, len);
    }
}
/* the signed first byte of the spawn record at `off` (-1 ends a list); 0 outside the RAM */
static int is_term(u32 off) { return in_ram(off, 1) && (s8)ps1ram[off] == -1; }

/* The complete inputs of the production callee the double stands for, taken at its entry (audited from the C of the callees, src/main; the helpers they call included):
 *   Sce_flag_test(n)      the flag number and the byte (n >> 3) of Sce_flag;
 *   Backdrop_load_layers(tab)    D_800C356C, the scene record's first byte, the eleven table words (44 bytes) and, for each word that is not null, the 22 bytes (eleven
 *                         halfwords) of the record it points to;
 *   Stage_spawn_entry_list(l, p)   place, every 20-byte record of the list up to and including the one whose flag byte is -1 (a list without one: the first LSTMAX records), the word D_800C1B88,
 *                         Game_stage's halfword, Pool_player_in_use and the seven in-use words of the six pools its helpers allocate from;
 *   Scene_apply_environment(s, p)   the 256 bytes at s and the 40 at p (nothing else: its stores and the libgpu calls read only these);
 *   Map_overlay_select_stage_row(0)      nothing but its argument: a zero argument stores Map_overlay_flags and returns before the table;
 *   st03 Stg_setup_area_locks()  D_800C1B62, St03_landing_effects_spawned, the 8-byte table St03_area_lock_ids, its entry St03_area_lock_flag_rows[D_800C1B62] and the entries 12..14, the flag bytes 0 and 1 of Sce_flag (flags 0, 2
 *                         and 0xE; Scene_apply_area_lock_rows's own reads are the 8 bytes of each of the two tables), the Sce_flag bytes Scene_apply_area_lock_rows -> Scene_update_paired_slot_flags read and write for
 *                         the first table's entries a (flags a + 0x7C0 and a + 0x7E0: bytes (a + 0x7C0) >> 3 and (a + 0x7E0) >> 3), taken for every entry up to the first zero (a
 *                         superset: the second table's byte 0xFF skips an entry, which this does not look at), and, when St03_landing_effects_spawned is 1, the four words at St03_landing_effect_handles
 *                         (St03_set_forest_landing_effects_state_2 writes one byte through each; nothing else of those records is read).
 * No callee reads the scratchpad before writing it (Backdrop_load_layers stores 0x54 and reads it back; Scene_apply_environment stores 0x78), so no scratchpad byte is an input.
 * The expected side (model()) logs through the same function, so a difference of any of these between the C run and the model at a call is a rejected call log. */
static u32 capture(u8 *d, u32 kind, u32 a, u32 b) {
    u32 n = 0, i, r;
#define TAKE(off, len) \
    do {               \
        snap(d + n, (off), (len)); \
        n += (len);    \
    } while (0)

    switch (kind) {
    case K_Q: TAKE(O_SCEF + (a >> 3), 1); break;
    case K_22:
        TAKE(O_356C, 1);
        TAKE(O_4C48, 1);
        TAKE(a, 44);
        for (i = 0; i < 11; i++) {
            u32 w = in_ram(a, 44) ? rd32(a + 4 * i) : 0;

            if (w != 0) {
                TAKE(poff(w), 22);
            } else {
                n += 22;
            }
        }
        break;
    case K_EA:
        for (r = 0; r < LSTMAX && in_ram(a, 20u * (r + 1)); r++) {
            TAKE(a + 20 * r, 20);
            if (is_term(a + 20 * r)) {
                break;
            }
        }
        TAKE(O_88, 4);
        TAKE(O_STAGE, 2);
        TAKE(O_PLACED, 4);
        for (i = 0; i < sizeof(POOLW) / sizeof(POOLW[0]); i++) {
            TAKE(POOLW[i], 4);
        }
        break;
    case K_71:
        TAKE(a, 0x100);
        TAKE(b, 0x28);
        break;
    case K_7B:
        TAKE(O_B62, 1);
        TAKE(O_7E0, 4);
        TAKE(O_7E4, 8);
        TAKE(O_7EC + 8u * (u32)sb(O_B62), 8);
        TAKE(O_7EC + 8u * 12u, 24);
        TAKE(O_SCEF, 2);
        for (i = 0; i < 8; i++) { /* two flag bytes (flags a + 0x7C0, a + 0x7E0) for each entry of the first table up to its first zero; 16 slots, the rest zero */
            u32 av = ps1ram[O_7E4 + i];

            if (av == 0) {
                break;
            }
            TAKE(O_SCEF + ((av + 0x7C0u) >> 3), 1);
            TAKE(O_SCEF + ((av + 0x7E0u) >> 3), 1);
        }
        n += 16 - 2 * i;
        if (rd32(O_7E0) == 1) {
            TAKE(O_CA70, 16);
        } else {
            n += 16;
        }
        break;
    default: break;
    }
#undef TAKE
    return n;
}

/* A control (`pert`): at the entry of the nth call of `kind` the byte at ps1ram[off] is changed (xor mask) before the call's inputs are taken and put back right after,
 * before the call returns, so the image after the whole run is untouched: only an input snapshot that covers the byte sees it. The log of such a run must differ from the
 * unperturbed one (cases `run_controls`). */
typedef struct {
    int on;
    u32 kind, nth, off;
    u8 mask;
} Pert;
static Pert pert;
static int pert_hit; /* the control's byte was changed at the call */

/* the state the game's data has for the entry byte and D_800C1B62 now: asserts the fixture rules of the domain cases after every store (scripted ones included) */
static int domain_ok_now(void);
static int domain_bad;

/* the one record function of the doubles and of the model: log the call, apply the scripted effect, return the scripted value */
static s32 call(u32 kind, u32 a, u32 b) {
    Call *c;
    u32 n = nth_of[kind]++, i;
    u8 saved = 0;
    int flipped = 0;

    if (pert.on && pert.kind == kind && pert.nth == n && pert.off < PS1_RAM_SIZE) {
        saved = ps1ram[pert.off];
        ps1ram[pert.off] ^= pert.mask;
        flipped = 1;
        pert_hit++;
    }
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
        c->inlen = capture(c->in, kind, a, b);
        FT_CHECK(c->inlen <= sizeof(c->in));
    }
    if (flipped) {
        ps1ram[pert.off] = saved;
    }
    curlog->n++;
    for (i = 0; i < cur->nmut; i++) {
        if (cur->mut[i].kind == kind && cur->mut[i].nth == n) {
            ps1ram[cur->mut[i].off] = cur->mut[i].val;
        }
    }
    if (!cur->stress && !domain_ok_now()) {
        domain_bad++;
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
    ft_hook_Sce_flag_test = h_q;
    ft_hook_Backdrop_load_layers = h_22;
    ft_hook_Stage_spawn_entry_list = h_ea;
    ft_hook_Scene_apply_environment = h_71;
    ft_hook_Map_overlay_select_stage_row = h_dc;
    ft_gen_hook = h_gen;
}

static void uninstall(void) {
    ft_hook_Sce_flag_test = NULL;
    ft_hook_Backdrop_load_layers = NULL;
    ft_hook_Stage_spawn_entry_list = NULL;
    ft_hook_Scene_apply_environment = NULL;
    ft_hook_Map_overlay_select_stage_row = NULL;
    ft_gen_hook = NULL;
}

/* Stg_entry_setup.s: the asm in its order, registers named as the asm names them */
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
        a1 = (flaw == F_CACHE_IDX2 ? t0 : sb(O_IDX)); /* the reload after Stage_spawn_entry_list */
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

/* ---- the game's data domain and the fixtures the test seeds for it ----
 * Game data the production callees follow: the five entries (D_800C1B61 0..4) of the title controller's tables; entry e's table word names a 44-byte draw table of eleven
 * words, each null or the address (RAM, KSEG0 or KSEG1, aligned) of a 22-byte record of eleven halfwords; its spawn-list word names a list of 20-byte records of supported kinds
 * (0x00, 0x20, 0x40, 0x60, 0x80, 0xC0, 0xE0; a kind 0 record's player index 0 or 1) ended by a record whose flag byte is -1; its block index (0..35) names a 256-byte block at
 * St03_environment_blocks + 8 * index; its record is the 40 bytes at St03_entry_environment_records + 40 * e. D_800C1B62 is 0..11 (an assumption: the entries before St03_area_lock_flag_rows's three flag-selected ones 12..14).
 * A case is in the domain unless `stress` (raw bytes: an entry byte or D_800C1B62 outside it, whose table contents are random bytes). */
#define DOM_IDX_MAX 4u
#define DOM_B62_MAX 11u
static const u8 SPAWN_KIND[] = {0x00, 0x20, 0x40, 0x60, 0x80, 0xC0, 0xE0};
static const char *dom_why;

static int ptr_ok(u32 w, u32 align, u32 extent) {
    u32 seg = w >> 29, off = w & 0x1FFFFFFFu;

    return (seg == 4u || seg == 5u) && off % align == 0 && in_ram(off, extent);
}
static int kind_ok(u8 k) {
    u32 i;

    for (i = 0; i < sizeof(SPAWN_KIND); i++) {
        if (SPAWN_KIND[i] == k) {
            return 1;
        }
    }
    return 0;
}
#define DOM_FAIL(msg) \
    do {              \
        dom_why = (msg); \
        return 0;     \
    } while (0)
/* the list at RAM offset `off`: records of supported kinds, a terminator within NREC records (all of them inside the RAM) */
static int list_ok(u32 off) {
    u32 r;

    for (r = 0; r <= NREC; r++) {
        u32 q = off + 20u * r;

        if (!in_ram(q, 20)) {
            DOM_FAIL("spawn list leaves the RAM");
        }
        if (is_term(q)) {
            return 1;
        }
        if (!kind_ok(ps1ram[q + 1])) {
            DOM_FAIL("spawn record of an unsupported kind");
        }
        if (ps1ram[q + 1] == 0 && ps1ram[q + 3] > 1) {
            DOM_FAIL("spawn record of kind 0 with a player index above 1");
        }
    }
    DOM_FAIL("spawn list without a terminator");
}
static int entry_ok(u32 e) {
    u32 w, i, t;

    if (e > DOM_IDX_MAX) {
        DOM_FAIL("entry byte outside 0..4");
    }
    w = rd32(O_T146 + 4 * e);
    if (!ptr_ok(w, 4, 44)) {
        DOM_FAIL("table word: segment, alignment or extent");
    }
    t = poff(w);
    for (i = 0; i < 11; i++) {
        u32 c = rd32(t + 4 * i);

        if (c != 0 && !ptr_ok(c, 2, 22)) {
            DOM_FAIL("child pointer of the table: segment, alignment or extent");
        }
    }
    w = rd32(O_T491 + 4 * e);
    if (!ptr_ok(w, 4, 20)) {
        DOM_FAIL("spawn list word: segment, alignment or extent");
    }
    if (!list_ok(poff(w))) {
        return 0;
    }
    if (rd32(O_BIDX + 4 * e) > 35u || !in_ram(O_BLK + 8u * rd32(O_BIDX + 4 * e), 0x100)) {
        DOM_FAIL("block index");
    }
    if (!in_ram(O_REC + 40u * e, 40) || !in_ram(O_T4 + 8u * e, 8)) {
        DOM_FAIL("record or table entry extent");
    }
    return 1;
}
static int b62_ok(u32 b) {
    if (b > DOM_B62_MAX || !in_ram(O_7EC + 8u * b, 8)) {
        DOM_FAIL("D_800C1B62 outside 0..11");
    }
    return 1;
}
/* St03_landing_effects_spawned is 0 or 1; when it is 1 St03_set_forest_landing_effects_state_2 runs and writes through the four words at St03_landing_effect_handles: each a KSEG0/KSEG1 address of a whole StgRec, aligned, in the RAM */
static int sel_ok(void) {
    u32 sel = rd32(O_7E0), i;

    if (sel > 1u) {
        DOM_FAIL("St03_landing_effects_spawned is not 0 or 1");
    }
    if (sel == 1u) {
        for (i = 0; i < 4; i++) {
            if (!ptr_ok(rd32(O_CA70 + 4 * i), 4, STGREC_SIZE)) {
                DOM_FAIL("St03_landing_effect_handles destination: segment, alignment or extent");
            }
        }
    }
    return 1;
}
static int domain_ok_now(void) {
    return entry_ok(ps1ram[O_IDX]) && b62_ok(ps1ram[O_B62]) && sel_ok();
}
/* after the setup stores: the start values and every value a scripted store can give the two bytes */
static int fixture_ok(const Case *k) {
    u32 i;

    dom_why = "";
    if (!entry_ok(k->idx) || !b62_ok(k->b62) || !sel_ok()) {
        return 0;
    }
    for (i = 0; i < k->nmut; i++) {
        if (k->mut[i].off == O_IDX && !entry_ok(k->mut[i].val)) {
            return 0;
        }
        if (k->mut[i].off == O_B62 && !b62_ok(k->mut[i].val)) {
            return 0;
        }
    }
    return 1;
}
/* the pointer arguments of the logged calls: a table, a list, a block and a record that lie in the RAM, aligned */
static int args_ok(const Log *l) {
    u32 i;

    for (i = 0; i < l->n && i < MAXCALL; i++) {
        const Call *c = &l->c[i];

        if (c->kind == K_22 && !(in_ram(c->a, 44) && c->a % 4 == 0)) {
            return 0;
        }
        if (c->kind == K_EA && !(in_ram(c->a, 20) && c->a % 4 == 0)) {
            return 0;
        }
        if (c->kind == K_71 && !(in_ram(c->a, 0x100) && in_ram(c->b, 0x28) && c->a % 4 == 0 && c->b % 4 == 0)) {
            return 0;
        }
    }
    return 1;
}

/* the first table of Stg_setup_area_locks's Scene_apply_area_lock_rows calls (St03_area_lock_ids): 0..8 nonzero flag numbers a, then a zero (the walk stops at it; eight need no zero) */
static void seed_flagtab(void) {
    u32 i, cnt = rng() % 9u;

    for (i = 0; i < 8; i++) {
        ps1ram[O_7E4 + i] = i < cnt ? (u8)(1u + rng() % 255u) : 0;
    }
}

/* the four destination records and the words St03_landing_effect_handles holds for them (St03_set_forest_landing_effects_state_2's active branch; seeded whatever St03_landing_effects_spawned is) */
static void seed_dest(void) {
    u32 i;

    fill_random(DEST(0), 4 * 0x600u);
    for (i = 0; i < 4; i++) {
        wr32(O_CA70 + 4 * i, ((rng() & 1u) ? PS1_KSEG0_BASE : PS1_KSEG1_BASE) | DEST(i));
    }
}

/* the structure behind entry e's top-level words (the eleven table words and the records, the spawn list); nrec = 0: a random count 1..NREC */
static void seed_entry(u32 e, u32 nrec) {
    u32 i, r;

    wr32(O_T146 + 4 * e, ((rng() & 1u) ? PS1_KSEG0_BASE : PS1_KSEG1_BASE) | TAB(e));
    for (i = 0; i < 11; i++) {
        fill_random(CHILD(e, i), 0x40);
        wr32(TAB(e) + 4 * i, (rng() % 4u == 0) ? 0u : (((rng() & 1u) ? PS1_KSEG0_BASE : PS1_KSEG1_BASE) | CHILD(e, i)));
    }
    wr32(O_T491 + 4 * e, ((rng() & 1u) ? PS1_KSEG0_BASE : PS1_KSEG1_BASE) | LST(e));
    if (nrec == 0) {
        nrec = 1u + rng() % NREC;
    }
    fill_random(LST(e), 0x100);
    for (r = 0; r < nrec; r++) {
        u32 q = LST(e) + 20u * r;

        ps1ram[q] = (u8)(rng() % 0x7Fu); /* a flag byte that is not -1 */
        ps1ram[q + 1] = SPAWN_KIND[rng() % sizeof(SPAWN_KIND)];
        ps1ram[q + 3] = (u8)(rng() & 1u); /* the player index of a kind 0 record */
    }
    ps1ram[LST(e) + 20u * nrec] = 0xFF;
    wr32(O_BIDX + 4 * e, rng() % 36u);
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
    fill_random(0x001A4000, 0x1000);
    fill_random(0x001F0000, 0x100);
    fill_random(0x00098700, 0x500); /* the pools' in-use words, Pool_player_in_use */
    fill_random(0x000BE300, 0x200); /* Sce_flag: through the flag bytes of a + 0x7E0 (a up to 255: byte 0x11B) */
    fill_random(0x000C3500, 0x100); /* D_800C356C */
    fill_random(0x000C4C00, 0x100); /* the scene record */
    ps1ram[O_IDX] = k->idx;
    ps1ram[O_B62] = k->b62;
    ps1ram[O_PLACE] = k->place;
    seed_flagtab();
    wr32(O_7E0, k->sel);
    seed_dest();
    ps1ram[O_55FE] = (u8)rng();
    for (i = -130; i < 130; i++) {
        wr32(O_BIDX + (u32)(4 * i), rng() % 36u); /* the block index: small and non-negative, like the game's */
        wr32(O_T146 + (u32)(4 * i), ((rng() & 1u) ? PS1_KSEG0_BASE : PS1_KSEG1_BASE) | (0x001A0000u + (rng() & 0x1Fu) * 0x40u)); /* the table addresses: RAM addresses, like the game's */
        wr32(O_T491 + (u32)(4 * i), ((rng() & 1u) ? PS1_KSEG0_BASE : PS1_KSEG1_BASE) | (0x001A1000u + (rng() & 0x1Fu) * 0x40u));
    }
    for (e = 0; e < 5; e++) {
        seed_entry(e, 0); /* the five entries of the game's domain get their structure whatever the case (a stress case's other entry bytes keep the random words above) */
    }
}

static int ncases, nstress;
static int rejected[F_NFLAW];
static int npath[3];

static void report_img(const char *what, const u8 *got, const u8 *want, u32 len, const Case *k) {
    u32 i;

    for (i = 0; i < len; i++) {
        if (got[i] != want[i]) {
            fprintf(stderr, "st03 Stg_entry_setup: %s: %s differs at 0x%X: C 0x%02X, model 0x%02X\n", k->name, what, i, got[i], want[i]);
            return;
        }
    }
}

/* ---- controls: an input changed at a call's entry and put back before the call returns ---- */
static u32 rdi(u32 off) {
    u32 v;

    memcpy(&v, init_ram + off, 4);
    return v;
}
typedef struct {
    u32 kind, nth, off;
    u8 mask;
} Tgt;
#define MAXTGT 400
static Tgt tgt[MAXTGT];
static u32 ntgt;
static int ncontrols, nctl_rejected, nctl_flag, nctl_dest, nsel_dom[2], nact[9]; /* the controls on the flag bytes of the table entries and on the St03_landing_effect_handles words; the domain cases by St03_landing_effects_spawned */
static Log p_log;

static void add_tgt(u32 kind, u32 nth, u32 off, u8 mask) {
    if (ntgt < MAXTGT) {
        tgt[ntgt].kind = kind;
        tgt[ntgt].nth = nth;
        tgt[ntgt].off = off;
        tgt[ntgt].mask = mask;
        ntgt++;
    }
}

/* The bytes each callee reads, written out by hand from the audit above (not taken from capture()): for the case starting from init_ram/init_scr, whose run left base_log and
 * base_ram/base_scr: each byte is changed at the entry of its call, the run is repeated with the same doubles, and its call log must differ from the unchanged run's (the
 * snapshot saw the byte) while its final image is the unchanged run's (the byte was put back). */
static void run_controls(const Case *k, const Log *base, const u8 *base_ram, const u8 *base_scr) {
    u32 e = init_ram[O_IDX], i, r, n, w, t, l, blk, rec, ch, kq = 0, c, act, n0;
    static const u8 OFS[] = {0, 1, 2, 4, 7, 8, 12, 19}; /* a spawn record's flag, kind, the halfwords at 2 and 4, the byte at 7, the word at 8, the vector's first and last byte */

    ntgt = 0;
    t = poff(rdi(O_T146 + 4 * e));
    add_tgt(K_22, 0, O_356C, 1);
    add_tgt(K_22, 0, O_4C48, 1);
    for (i = 0; i < 11; i++) {
        add_tgt(K_22, 0, t + 4 * i, 1);
        add_tgt(K_22, 0, t + 4 * i + 3, 1);
        w = rdi(t + 4 * i);
        if (w != 0) {
            ch = poff(w);
            add_tgt(K_22, 0, ch, 1);
            add_tgt(K_22, 0, ch + 11, 0x10);
            add_tgt(K_22, 0, ch + 21, 0x80);
        }
    }
    l = poff(rdi(O_T491 + 4 * e));
    for (n = 0; (s8)init_ram[l + 20 * n] != -1; n++) {
    }
    for (r = 0; r < n; r++) {
        for (i = 0; i < sizeof(OFS); i++) {
            add_tgt(K_EA, 0, l + 20 * r + OFS[i], 1);
        }
    }
    add_tgt(K_EA, 0, l + 20 * n, 1); /* the terminator's flag byte (-1 becomes -2) */
    if (n >= 2) {
        add_tgt(K_EA, 0, l + 40, 1); /* the reviewer's control: bit 0 of list + 40 */
    }
    add_tgt(K_EA, 0, O_88, 1);
    add_tgt(K_EA, 0, O_88 + 3, 1);
    add_tgt(K_EA, 0, O_STAGE, 1);
    add_tgt(K_EA, 0, O_PLACED, 1);
    add_tgt(K_EA, 0, O_PLACED + 3, 1);
    for (i = 0; i < sizeof(POOLW) / sizeof(POOLW[0]); i++) {
        add_tgt(K_EA, 0, POOLW[i], 1);
        add_tgt(K_EA, 0, POOLW[i] + 3, 0x80);
    }
    blk = O_BLK + 8u * rdi(O_BIDX + 4 * e);
    rec = O_REC + 40u * e;
    add_tgt(K_71, 0, blk, 1);
    add_tgt(K_71, 0, blk + 0x7F, 1);
    add_tgt(K_71, 0, blk + 0xFF, 1);
    add_tgt(K_71, 0, rec, 1);
    add_tgt(K_71, 0, rec + 0x20, 1);
    add_tgt(K_71, 0, rec + 0x23, 1);
    add_tgt(K_71, 0, rec + 0x27, 1);
    for (c = 0; c < base->n && c < MAXCALL; c++) {
        if (base->c[c].kind == K_Q) {
            add_tgt(K_Q, kq++, O_SCEF + (base->c[c].a >> 3), (u8)(0x80u >> (base->c[c].a & 7u)));
        }
    }
    add_tgt(K_7B, 0, O_B62, 1);
    add_tgt(K_7B, 0, O_7E0, 1);
    add_tgt(K_7B, 0, O_7E4, 1);
    add_tgt(K_7B, 0, O_7E4 + 7, 1);
    add_tgt(K_7B, 0, O_7EC + 8u * init_ram[O_B62], 1);
    add_tgt(K_7B, 0, O_7EC + 8u * init_ram[O_B62] + 7, 1);
    add_tgt(K_7B, 0, O_7EC + 96, 1);
    add_tgt(K_7B, 0, O_7EC + 96 + 23, 1);
    add_tgt(K_7B, 0, O_SCEF, 1);
    add_tgt(K_7B, 0, O_SCEF + 1, 1);
    for (act = 0; act < 8 && init_ram[O_7E4 + act] != 0; act++) {
    }
    n0 = ntgt;
    for (i = 0; i < 8 && init_ram[O_7E4 + i] != 0; i++) { /* Scene_apply_area_lock_rows -> Scene_update_paired_slot_flags: flags a + 0x7C0 and a + 0x7E0 of each active entry (the exact bit of the flag) */
        u32 fa = init_ram[O_7E4 + i] + 0x7C0u, fb = init_ram[O_7E4 + i] + 0x7E0u;

        add_tgt(K_7B, 0, O_SCEF + (fa >> 3), (u8)(0x80u >> (fa & 7u)));
        add_tgt(K_7B, 0, O_SCEF + (fb >> 3), (u8)(0x80u >> (fb & 7u)));
    }
    FT_CHECK(ntgt - n0 == 2 * act); /* two controls for each active entry of the first table */
    nctl_flag += (int)(ntgt - n0);
    nact[act]++;
    n0 = ntgt;
    if (rdi(O_7E0) == 1) { /* St03_set_forest_landing_effects_state_2's four destination words */
        for (i = 0; i < 4; i++) {
            add_tgt(K_7B, 0, O_CA70 + 4 * i, 1);
            add_tgt(K_7B, 0, O_CA70 + 4 * i + 3, 0x80);
        }
    }
    FT_CHECK(ntgt - n0 == (rdi(O_7E0) == 1 ? 8u : 0u)); /* eight when St03_landing_effects_spawned is 1, none otherwise */
    nctl_dest += (int)(ntgt - n0);

    for (i = 0; i < ntgt; i++) {
        int differs;

        memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
        memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
        memset(&p_log, 0, sizeof(p_log));
        curlog = &p_log;
        memset(nth_of, 0, sizeof(nth_of));
        cur = k;
        pert.on = 1;
        pert.kind = tgt[i].kind;
        pert.nth = tgt[i].nth;
        pert.off = tgt[i].off;
        pert.mask = tgt[i].mask;
        pert_hit = 0;
        install();
        st03__Stg_entry_setup();
        uninstall();
        pert.on = 0;
        ncontrols++;
        differs = !logs_equal(base, &p_log, &r);
        if (!differs) {
            fprintf(stderr, "st03 Stg_entry_setup: %s: control survived: kind %u, byte 0x%X (mask 0x%02X) changed at its entry and restored: the call log did not see it\n", k->name, tgt[i].kind,
                    tgt[i].off, tgt[i].mask);
        } else {
            nctl_rejected++;
        }
        FT_CHECK(pert_hit == 1);
        FT_CHECK(differs);
        FT_CHECK(memcmp(ps1ram, base_ram, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, base_scr, PS1_SCRATCH_SIZE) == 0); /* the change was undone: the image is the unchanged run's */
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
}

/* one case: the C run with the doubles, then the model (unflawed: must agree), then each flaw not yet rejected (must differ) */
static void run_case(const Case *k, int with_flaws, int with_controls) {
    int f, ok_ram, ok_scr, ok_log;
    u32 first = 0;

    build_image(k);
    if (!k->stress) {
        if (!fixture_ok(k)) {
            fprintf(stderr, "st03 Stg_entry_setup: %s: the fixture is not valid: %s\n", k->name, dom_why);
        }
        FT_CHECK(fixture_ok(k)); /* after every setup store, for the start values and each scripted value */
    }
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);

    cur = k;
    memset(&c_log, 0, sizeof(c_log));
    curlog = &c_log;
    memset(nth_of, 0, sizeof(nth_of));
    domain_bad = 0;
    install();
    st03__Stg_entry_setup();
    uninstall();
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);
    ncases++;
    FT_CHECK(c_log.n <= MAXCALL);
    if (k->stress) {
        nstress++;
    } else {
        FT_CHECK(domain_bad == 0); /* the structures stayed valid at every call, after the scripted stores too */
        FT_CHECK(args_ok(&c_log));
        nsel_dom[k->sel & 1u]++;
    }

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
                fprintf(stderr, "st03 Stg_entry_setup: %s: call log differs at call %u (C %u calls, model %u): C kind %u a 0x%X b 0x%X, model kind %u a 0x%X b 0x%X\n", k->name, first,
                        c_log.n, m_log.n, first < MAXCALL ? c_log.c[first].kind : 0, first < MAXCALL ? c_log.c[first].a : 0, first < MAXCALL ? c_log.c[first].b : 0,
                        first < MAXCALL ? m_log.c[first].kind : 0, first < MAXCALL ? m_log.c[first].a : 0, first < MAXCALL ? m_log.c[first].b : 0);
                if (first < MAXCALL && c_log.n == m_log.n) {
                    report_img("snapshot", c_log.c[first].st, m_log.c[first].st, sizeof(c_log.c[first].st), k);
                    report_img("callee inputs", c_log.c[first].in, m_log.c[first].in, sizeof(c_log.c[first].in), k);
                }
            }
            if (!ok_ram) {
                u32 i;

                for (i = 0; i < PS1_RAM_SIZE; i++) {
                    if (c_ram[i] != ps1ram[i]) {
                        fprintf(stderr, "st03 Stg_entry_setup: %s: ps1ram differs at 0x%X: C 0x%02X, model 0x%02X\n", k->name, i, c_ram[i], ps1ram[i]);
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
    if (with_controls && !k->stress && k->nmut == 0) {
        run_controls(k, &c_log, c_ram, c_scr);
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
    rng_state = 0x77100524u; /* the rows' structures are pseudo-random but the same on every run */
    for (e = 0; e < 5; e++) {
        u32 t = O_T4 + 8u * e;

        seed_entry(e, e + 1); /* entry e: a list of e + 1 records, then the terminator; the words below name the same tables and lists */

        ps1ram[t + 0] = (u8)(2 + e); /* x */
        ps1ram[t + 1] = (u8)(4 + e); /* y */
        ps1ram[t + 2] = (u8)(6 + e); /* w */
        ps1ram[t + 3] = (u8)(8 + e); /* h */
        wr32(t + 4, 0x01010101u * (e + 1));
        wr32(O_T146 + 4 * e, PS1_KSEG0_BASE | TAB(e));
        wr32(O_T491 + 4 * e, PS1_KSEG1_BASE | LST(e));
        wr32(O_T4B7 + 4 * e, 0xE100u + 0x11u * e);
        wr32(O_BIDX + 4 * e, e + 1);
    }
    fill_random(0x00098700, 0x500);
    fill_random(0x000BE300, 0x200);
    fill_random(0x000C3500, 0x100);
    fill_random(0x000C4C00, 0x100);
    fill_random(O_7EC, 15 * 8);
    seed_flagtab();
    wr32(O_7E0, k->sel);
    seed_dest();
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
    {{"row 1: entry 0, flag 0x1A", 0, 0, 0xFE, {0x80, 0}, {{0}}, 0, 0, 0}, 6, {{K_22, TAB(0), 0}, {K_Q, 0x1A, 0}, TAIL(0, 0xFFFFFFFEu)}, 0, 0, I89, I8A, I8B, IP0, 1},
    /* 2: entry 0, flag 0x1A clear: byte 0x44E = 0 */
    {{"row 2: entry 0, flag 0x1A clear", 0, 0, 1, {0, 5}, {{0}}, 0, 0, 1}, 6, {{K_22, TAB(0), 0}, {K_Q, 0x1A, 0}, TAIL(0, 1)}, 0, 0, I89, I8A, I8B, IP0, 0},
    /* 3: entry 1, flag 0x1A set: Game_work 3, 1, 0, D_800B55FE 1; byte 0x44E untouched */
    {{"row 3: entry 1, flag 0x1A", 1, 0, 2, {1, 0}, {{0}}, 0, 0, 0}, 6, {{K_22, TAB(1), 0}, {K_Q, 0x1A, 0}, TAIL(1, 2)}, 1, 1, 3, 1, 0, IP0, 1},
    /* 4: entry 1, flags 0x1A and 3 clear: D_800B55FE 0, the player's byte 0 |= 3 */
    {{"row 4: entry 1, flags 0x1A and 3 clear", 1, 0, 3, {0, 0}, {{0}}, 0, 0, 1}, 7, {{K_22, TAB(1), 0}, {K_Q, 0x1A, 0}, {K_Q, 3, 0}, TAIL(1, 3)}, 1, 1, I89, I8A, I8B, IP0 | 3, 0},
    /* 5: entry 1, flag 3 set: nothing stored */
    {{"row 5: entry 1, flag 3", 1, 0, 0x7F, {0, 0x10000}, {{0}}, 0, 0, 0}, 7, {{K_22, TAB(1), 0}, {K_Q, 0x1A, 0}, {K_Q, 3, 0}, TAIL(1, 0x7F)}, 1, 1, I89, I8A, I8B, IP0, IP4},
    /* 6: entry 2, flag 0x1A set: 1 */
    {{"row 6: entry 2, flag 0x1A", 2, 0, 0x80, {0xFFFFFFFFu, 0}, {{0}}, 0, 0, 0}, 6, {{K_22, TAB(2), 0}, {K_Q, 0x1A, 0}, TAIL(2, 0xFFFFFF80u)}, 2, 2, I89, I8A, I8B, IP0, 1},
    /* 7: entry 3, D_800C1B62 0: the default, byte 0x44E = 0, no query */
    {{"row 7: entry 3", 3, 0, 0, {1, 1}, {{0}}, 0, 0, 1}, 5, {{K_22, TAB(3), 0}, TAIL(3, 0)}, 3, 3, I89, I8A, I8B, IP0, 0},
    /* 8: entry 1, D_800C1B62 5: Game_work 3, 1, 0 and byte 0x44E = 1, no query */
    {{"row 8: entry 1, b62 5", 1, 5, 1, {0, 0}, {{0}}, 0, 0, 0}, 5, {{K_22, TAB(1), 0}, TAIL(1, 1)}, 1, 1, 3, 1, 0, IP0, 1},
    /* 9: entry 0, D_800C1B62 0x80 (negative, nonzero): 1 without a query */
    {{"row 9: entry 0, b62 0x80 (stress: outside the domain)", 0, 0x80, 1, {0, 0}, {{0}}, 0, 1, 0}, 5, {{K_22, TAB(0), 0}, TAIL(0, 1)}, 0, 0, I89, I8A, I8B, IP0, 1},
    /* 10: entry 2, D_800C1B62 1: 1 */
    {{"row 10: entry 2, b62 1", 2, 1, 1, {0, 0}, {{0}}, 0, 0, 1}, 5, {{K_22, TAB(2), 0}, TAIL(2, 1)}, 2, 2, I89, I8A, I8B, IP0, 1},
    /* 11: entry 4, D_800C1B62 0xFF: the default, 0 */
    {{"row 11: entry 4, b62 0xFF (stress: outside the domain)", 4, 0xFF, 1, {1, 1}, {{0}}, 0, 1, 0}, 5, {{K_22, TAB(4), 0}, TAIL(4, 1)}, 4, 4, I89, I8A, I8B, IP0, 0},
    /* 12: entry 0 becomes 3 during the first flag query: the branch was decided by t0 = 0 (byte 0x44E = 1), the tables after it are entry 3's (the word at 0x50, the spawn list,
     * the block, the record) */
    {{"row 12: entry byte becomes 3 during the query", 0, 0, 1, {1, 0}, {{K_Q, 0, O_IDX, 3}}, 1, 0, 0}, 6, {{K_22, TAB(0), 0}, {K_Q, 0x1A, 0}, TAIL(3, 1)}, 0, 3, I89, I8A, I8B, IP0, 1},
    /* 13: entry 0 becomes 4 during Stage_spawn_entry_list: the block and the record are entry 4's, the spawn list entry 0's */
    {{"row 13: entry byte becomes 4 during Stage_spawn_entry_list", 0, 0, 1, {0, 0}, {{K_EA, 0, O_IDX, 4}}, 1, 0, 0}, 6,
     {{K_22, TAB(0), 0}, {K_Q, 0x1A, 0}, {K_EA, LST(0), 1}, {K_71, SRC(4), REC(4)}, {K_DC, 0, 0}, {K_7B, 0, 0}}, 0, 0, I89, I8A, I8B, IP0, 0},
    /* 14: entry 0 becomes 1 during Backdrop_load_layers: t0 = 1 (the branch of entry 1, flag 0x1A set), the rectangle is entry 1's */
    {{"row 14: entry byte becomes 1 during Backdrop_load_layers", 0, 0, 1, {1, 0}, {{K_22, 0, O_IDX, 1}}, 1, 0, 0}, 6, {{K_22, TAB(0), 0}, {K_Q, 0x1A, 0}, TAIL(1, 1)}, 1, 1, 3, 1, 0, IP0, 1},
};

static void rect(u8 *s, u32 e, u32 e50) {
    s[0] = (u8)(2 + e); /* PS1-layout */
    s[1] = (u8)(4 + e); /* PS1-layout */
    s[2] = (u8)(8 + 2 * e); /* PS1-layout */
    s[3] = (u8)(12 + 2 * e); /* PS1-layout */
    s[4] = (u8)(6 + e); /* PS1-layout */
    s[6] = (u8)(8 + e); /* PS1-layout */
    s[8] = s[9] = s[10] = s[11] = (u8)(e + 1); /* PS1-layout */
    s[12] = 0x00; /* STAGE_CLEAR_FIRST */ /* PS1-layout */
    s[13] = 0xC0; /* PS1-layout */
    s[14] = 0x15; /* PS1-layout */
    s[15] = 0x80; /* PS1-layout */
    s[16] = (u8)(0x11 * e50); /* PS1-layout */
    s[17] = 0xE1; /* PS1-layout */
}

static void run_literal(const Row *r) {
    u32 i;
    int ok = 1;
    u8 scr[0x18];

    cur = &r->c;
    literal_image(&r->c);
    if (!r->c.stress) {
        if (!fixture_ok(&r->c)) {
            fprintf(stderr, "st03 Stg_entry_setup: %s: the fixture is not valid: %s\n", r->c.name, dom_why);
        }
        FT_CHECK(fixture_ok(&r->c));
    }
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);
    memset(&c_log, 0, sizeof(c_log));
    curlog = &c_log;
    memset(nth_of, 0, sizeof(nth_of));
    domain_bad = 0;
    install();
    st03__Stg_entry_setup();
    uninstall();
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);
    ncases++;
    if (r->c.stress) {
        nstress++;
    } else {
        FT_CHECK(domain_bad == 0);
        FT_CHECK(args_ok(&c_log));
        nsel_dom[r->c.sel & 1u]++;
        if (r->c.nmut == 0) {
            run_controls(&r->c, &c_log, c_ram, c_scr); /* from the start image, which init_ram still is */
        }
    }
    if (c_log.n != r->n) {
        fprintf(stderr, "st03 Stg_entry_setup: %s: %u calls, want %u\n", r->c.name, c_log.n, r->n);
        ok = 0;
    }
    for (i = 0; ok && i < r->n && i < MAXCALL; i++) {
        if (c_log.c[i].kind != r->e[i].kind || c_log.c[i].a != r->e[i].a || c_log.c[i].b != r->e[i].b) {
            fprintf(stderr, "st03 Stg_entry_setup: %s: call %u is kind %u a 0x%X b 0x%X, want kind %u a 0x%X b 0x%X\n", r->c.name, i, c_log.c[i].kind, c_log.c[i].a, c_log.c[i].b,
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
                fprintf(stderr, "st03 Stg_entry_setup: %s: ps1ram at 0x%X is 0x%02X, want 0x%02X\n", r->c.name, i, ps1ram[i], init_ram[i]);
                break;
            }
        }
        ok = 0;
    }
    if (memcmp(g_scratch, init_scr, PS1_SCRATCH_SIZE) != 0) {
        for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
            if (g_scratch[i] != init_scr[i]) {
                fprintf(stderr, "st03 Stg_entry_setup: %s: scratchpad at 0x%X is 0x%02X, want 0x%02X\n", r->c.name, i, g_scratch[i], init_scr[i]);
                break;
            }
        }
        ok = 0;
    }
    FT_CHECK(ok);
}

/* a random case: in the game's domain (entry byte 0..4, D_800C1B62 0..11, scripted stores of values in it too) unless `stress` (raw bytes for either) */
static void random_case(Case *k, u32 i, int stress) {
    static char nm[64];
    static const u8 IDX[] = {5, 6, 7, 8, 0x7F, 0x80, 0xFE, 0xFF};
    static const u32 Q[] = {0, 0, 1, 0x80, 0x10000, 1u << 31, 0xFFFFFFFFu};
    u32 j;

    snprintf(nm, sizeof(nm), stress ? "random stress %u" : "random %u", i);
    memset(k, 0, sizeof(*k));
    k->name = nm;
    k->stress = stress;
    k->idx = stress ? ((rng() & 1u) ? IDX[rng() % sizeof(IDX)] : (u8)(rng() % 5u)) : (u8)(rng() % 5u);
    k->b62 = (rng() & 1u) ? 0 : stress ? (u8)rng() : (u8)(rng() % 12u);
    k->place = (rng() & 1u) ? (u8)(rng() % 4u) : (u8)rng();
    k->sel = rng() & 1u;
    k->q[0] = Q[rng() % 7u];
    k->q[1] = Q[rng() % 7u];
    k->nmut = rng() % 4u;
    for (j = 0; j < k->nmut; j++) {
        static const u32 KINDS[] = {K_Q, K_22, K_EA, K_71, K_DC};

        k->mut[j].kind = KINDS[rng() % 5u];
        k->mut[j].nth = rng() % 3u;
        if (rng() & 1u) {
            k->mut[j].off = O_IDX;
            k->mut[j].val = stress ? ((rng() & 1u) ? (u8)(rng() % 5u) : (u8)rng()) : (u8)(rng() % 5u);
        } else {
            k->mut[j].off = O_B62;
            k->mut[j].val = stress ? ((rng() & 1u) ? (u8)(rng() % 3u) : (u8)rng()) : (u8)(rng() % 12u);
        }
    }
    /* a stress case with no raw byte anywhere is a domain case: keep it labelled by what it holds */
    if (stress) {
        int raw = k->idx > DOM_IDX_MAX || k->b62 > DOM_B62_MAX;

        for (j = 0; j < k->nmut; j++) {
            raw |= (k->mut[j].off == O_IDX && k->mut[j].val > DOM_IDX_MAX) || (k->mut[j].off == O_B62 && k->mut[j].val > DOM_B62_MAX);
        }
        k->stress = raw;
    }
}

void functest_st03_Stg_entry_setup(void) {
    u32 i, bi, ii, pi, qi, q3, ni;
    /* entry bytes and D_800C1B62 values inside the game's domain and outside it (raw-byte stress: negative values reach the table rows before the first) */
    static const u8 IDXV[] = {0, 1, 2, 3, 4};
    static const u8 IDXS[] = {5, 6, 7, 8, 0x7F, 0x80, 0xFE, 0xFF};
    static const u8 B62V[] = {0, 1, 5, 11};
    static const u8 B62S[] = {0x80, 0xFF};
    static const u8 PLACE[] = {0, 1, 2, 0x7F, 0x80, 0xFF};
    static Case grid;
    int f;
    u32 si;
    int ngrid_sel[2] = {0, 0};

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    for (i = 0; i < sizeof(ROWS) / sizeof(ROWS[0]); i++) {
        run_literal(&ROWS[i]);
    }
    /* every entry byte x D_800C1B62 edge x the flag answers x the place edges, no scripted effect; the flawed models run on the first ones; the controls on a few */
    for (ni = 0; ni < sizeof(IDXV) + sizeof(IDXS); ni++) {
        u8 idx = ni < sizeof(IDXV) ? IDXV[ni] : IDXS[ni - sizeof(IDXV)];

        for (bi = 0; bi < sizeof(B62V) + sizeof(B62S); bi++) {
            u8 b62 = bi < sizeof(B62V) ? B62V[bi] : B62S[bi - sizeof(B62V)];

            for (qi = 0; qi < 3; qi++) {
                for (q3 = 0; q3 < 2; q3++) {
                    for (pi = 0; pi < sizeof(PLACE) * 2; pi++) { /* the second pass over the place values has St03_landing_effects_spawned = 1 */
                        si = pi / sizeof(PLACE);
                        memset(&grid, 0, sizeof(grid));
                        grid.name = "grid";
                        grid.idx = idx;
                        grid.b62 = b62;
                        grid.place = PLACE[pi % sizeof(PLACE)];
                        grid.sel = si;
                        ngrid_sel[si]++;
                        grid.stress = idx > DOM_IDX_MAX || b62 > DOM_B62_MAX;
                        grid.q[0] = qi == 0 ? 0 : qi == 1 ? 1 : (1u << 31);
                        grid.q[1] = q3 ? 0x10000u : 0;
                        ii = ni < sizeof(IDXV) ? ni : 99;
                        run_case(&grid, ii < 5 && qi < 2, ii < 5 && bi < 2 && qi < 2 && q3 == 0 && pi % sizeof(PLACE) == 0);
                        npath[idx == 0 ? 0 : idx == 1 ? 1 : 2]++;
                    }
                }
            }
        }
    }
    /* scripted effects on the entry byte and D_800C1B62 at each call, and random: in the domain, then stress; the controls on the first domain cases without a scripted store */
    for (i = 0; i < 3000; i++) {
        Case k;

        random_case(&k, i, 0);
        run_case(&k, 1, i < 200);
    }
    for (i = 0; i < 1000; i++) {
        Case k;

        random_case(&k, i, 1);
        run_case(&k, 1, 0);
    }
    if (getenv("FT_VERBOSE")) {
        fprintf(stderr, "st03 Stg_entry_setup: %d cases (%d stress; domain with St03_landing_effects_spawned 0: %d, 1: %d), %d controls (%d rejected; %d on the flag bytes, %d on St03_landing_effect_handles)\n", ncases, nstress, nsel_dom[0],
                nsel_dom[1], ncontrols, nctl_rejected, nctl_flag, nctl_dest);
    }
    FT_CHECK(ncases > 5500);
    FT_CHECK(nstress > 500 && nstress < ncases);
    FT_CHECK(npath[0] > 0 && npath[1] > 0 && npath[2] > 0);
    FT_CHECK(ncontrols > 3000 && nctl_rejected == ncontrols);
    FT_CHECK(nctl_flag > 100 && nctl_dest > 100); /* controls on the flag bytes of the table entries and on the four St03_landing_effect_handles words ran */
    for (f = 0; f < 9; f++) {
        FT_CHECK(nact[f] > 0); /* controls ran with every count of active entries in St03_area_lock_ids, 0..8 */
    }
    FT_CHECK(ngrid_sel[0] > 0 && ngrid_sel[0] == ngrid_sel[1]); /* the grid runs every case with St03_landing_effects_spawned 0 and with 1 */
    FT_CHECK(nsel_dom[0] > 1000 && nsel_dom[1] > 1000); /* the domain cases have St03_landing_effects_spawned 0 and 1 */
    for (f = F_CACHE_IDX; f < F_NFLAW; f++) {
        if (!rejected[f]) {
            fprintf(stderr, "st03 Stg_entry_setup: the flawed model \"%s\" was never rejected\n", FLAW_NAME[f]);
        }
        FT_CHECK(rejected[f] > 0);
    }

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(g_scratch, keep_scr, PS1_SCRATCH_SIZE) == 0);
    uninstall();
}
