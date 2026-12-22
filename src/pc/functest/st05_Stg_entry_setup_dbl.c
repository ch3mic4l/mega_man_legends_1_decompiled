/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, flag numbers, scratchpad offsets and masks derived by hand from the asm. */
/* Equivalence test of `Stg_entry_setup` of the st05 overlay (src/ovl/st05/title_intro_raid_scenes.c, MATCHING since m7-swfix15; the C symbol of the PC build is st05__Stg_entry_setup) with **recording
 * doubles for its callees** (m7-card-t9b r2, finding 1). The sibling test st05_Stg_entry_setup.c runs the real callees on one fixture family and compares the final images;
 * it cannot see a changed argument that the callee ignores (the spawn list's `place` is a boolean to the real Stage_spawn_entry_list), a cached or reloaded byte the callee does not
 * read, or the two branches that reach asm functions. This one replaces the nine callees through the hooks of wraps.h (**test doubles, not the production functions**; the
 * hooks are NULL outside this test, the replacement lives in `pc_functest` only and never enters `pc_game`):
 *
 *   Sce_flag_test (flag query), Backdrop_load_layers, Map_cell_tile, Stage_idx_swap_node (asm: the doubles keep the program from stopping there), Stage_spawn_entry_list, Scene_apply_environment,
 *   Map_overlay_select_stage_row and, called by the same-object St05_apply_chapter_lock_rows (which `ld --wrap` does not reach, so it runs for real and is observed through its own callees),
 *   Scene_apply_area_lock_rows and st05's Stg_bind_window_node_to_tile (C since wave 6c; in the same overlay as St05_apply_chapter_lock_rows, so a FUNCTEST_OVL_DOUBLES entry rather than a `--wrap`).
 *
 * Every double logs one record at entry: the kind, both arguments (a pointer as the RAM offset it points to, a value as it is), a snapshot of the state the asm's stores
 * and the callee's reads depend on (scratchpad 0x40..0x57, D_800B5320, D_800B5321, D_800B55FE, D_800C1B61, D_800C1B62, D_800C356D, D_800989FC) and the bytes the production
 * callee reads (the 44-byte table of Backdrop_load_layers, the 8 bytes at the point Map_cell_tile reads -- its scratchpad 0x40..0x4B inputs are in the state snapshot --, the 40
 * bytes of the spawn list, the 256-byte block and the 40-byte record of Scene_apply_environment, the id and pair bytes of Scene_apply_area_lock_rows), then performs the case's scripted effect (a
 * store into the image, "the callee changed this byte": D_800C1B61 or D_800C1B62 after the n-th call of a kind) and returns the case's scripted value (the flag query of a
 * flag number: any nonzero pattern is true; the tile Map_cell_tile returns, 1st and 2nd call). The doubles have no other effect, so the whole image after the C run is the
 * function's own stores and the scripted ones.
 *
 * The expectation is `model()`, the asm of Stg_entry_setup and St05_apply_chapter_lock_rows step by step in its order (Stg_entry_setup.s, St05_apply_chapter_lock_rows.s of the matching build's split) on a copy
 * of the start image, with its registers: every table read comes from the image as it is at that point, **the entry byte is reloaded where the asm reloads it** (after
 * Backdrop_load_layers into t0, which the branch tests use; after the flag queries for the tables' index and the place byte; after Stage_spawn_entry_list for the record and block indices), and
 * D_800C1B62 is reloaded after Scene_apply_area_lock_rows and again for the Stg_bind_window_node_to_tile test, signed for the offset and for zero, unsigned for the `- 9 < 2` test. It makes the same calls
 * through the same record function, so the call log (count, order, arguments, snapshots) and the final 2 MiB image and scratchpad must equal the C run's.
 *
 * Independent of the model, `literal rows` (7 hand-derived fixtures) state the expected call list (kind, arguments), the scratchpad 0x40..0x57, the three state bytes and
 * D_800989FC by literal numbers and require the rest of the image to be unchanged. Flawed models (the controls: a cached entry byte, a cached D_800C1B62, the missing
 * two-call branch, the spawn `place` clamped to 1, two calls swapped, a swapped pair of arguments, a never-called Stg_bind_window_node_to_tile, a stray RAM store, a stray scratchpad store, an
 * unsigned D_800C1B62 offset, a wrong second cell address) run on the same cases and **must each be rejected** at least once; the unflawed model must never be.
 * Whether the game path reaches the callees this test replaces: the measured recipe (Continue with the save card, entry 1, sub-entry 0) reaches Backdrop_load_layers, Stage_spawn_entry_list,
 * Scene_apply_environment, Map_overlay_select_stage_row, Scene_apply_area_lock_rows and Sce_flag_test for real (the sibling test and their own tests cover them) and skips the two asm branches (Map_cell_tile /
 * Stage_idx_swap_node with flag 0x214 set and 0x24A clear, entry 0; Stg_bind_window_node_to_tile with D_800C1B62 9 or 10, entry 0). The entry byte takes 0..4 (five table rows; larger values were not audited), D_800C1B62 any byte. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void st05__Stg_entry_setup(void);

#define O_IDX 0x000C1B61u
#define O_B62 0x000C1B62u
#define O_PLACE 0x000C356Du
#define O_5320 0x000B5320u
#define O_5321 0x000B5321u
#define O_55FE 0x000B55FEu
#define O_89FC 0x000989FCu
#define O_DCFC 0x0012DCFCu /* five words: the tables Backdrop_load_layers gets */
#define O_DFB8 0x0012DFB8u /* five words: the spawn lists */
#define O_E1F4 0x0012E1F4u /* five words */
#define O_E208 0x0012E208u /* five 40-byte records */
#define O_E2D0 0x0012E2D0u /* the blocks (8 bytes apart in the index) */
#define O_E438 0x0012E438u /* five words: the block index */
#define O_E44C 0x0012E44Cu /* the two cell points (Map_cell_tile), 8 bytes apart */
#define O_T4 0x00164004u   /* five 8-byte entries x, y, w, h, word */
#define O_9B4 0x001309B4u  /* the id bytes (St05_apply_chapter_lock_rows) */
#define O_9BC 0x001309BCu  /* 8-byte entries of the state bytes */

enum { K_Q = 1, K_22, K_48, K_AC, K_EA, K_71, K_DC, K_E4, K_7D, K_N };

typedef struct {
    u32 kind, a, b;
    u8 st[40];
    u8 mem[0x130];
} Call;

#define MAXCALL 24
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
    u32 q[7]; /* the flag queries' answers: 0x208, 0x235, 0x214, 0x24A, 9, 1, 2 */
    u32 r48[2];
    Mut mut[3];
    u32 nmut;
} Case;

enum { F_NONE, F_CACHE_IDX, F_CACHE_B62, F_NO_PAIR, F_PLACE1, F_ORDER, F_SWAP_AC, F_NO_7D, F_STRAY_RAM, F_STRAY_SCR, F_B62_UNSIGNED, F_CELL_B, F_NFLAW };
static const char *const FLAW_NAME[F_NFLAW] = {"none", "cached entry byte", "cached D_800C1B62", "no two-call branch", "place clamped to 1", "calls swapped (800371A0 before 8002EA50)",
                                               "effect-call arguments swapped", "Stg_bind_window_node_to_tile never called", "stray RAM store", "stray scratchpad store", "unsigned D_800C1B62 offset",
                                               "second cell at +4 bytes"};

static u8 init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 nth_of[K_N];
static int flaw;

static u32 rng_state = 0x1008F5u;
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

static u32 qslot(u32 n) {
    switch (n) {
    case 0x208: return 0;
    case 0x235: return 1;
    case 0x214: return 2;
    case 0x24A: return 3;
    case 9: return 4;
    case 1: return 5;
    case 2: return 6;
    }
    return 7;
}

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
        c->st[24] = ps1ram[O_5320];
        c->st[25] = ps1ram[O_5321];
        c->st[26] = ps1ram[O_55FE];
        c->st[27] = ps1ram[O_IDX];
        c->st[28] = ps1ram[O_B62];
        c->st[29] = ps1ram[O_PLACE];
        memcpy(c->st + 32, ps1ram + O_89FC, 4);
        switch (kind) {
        case K_22: snap(c->mem, a, 44); break;
        case K_48: snap(c->mem, a, 8); break;
        case K_EA: snap(c->mem, a, 40); break;
        case K_71: snap(c->mem, a, 0x100); snap(c->mem + 0x100, b, 0x28); break;
        case K_E4: snap(c->mem, a, 8); snap(c->mem + 8, b, 8); break;
        }
    }
    curlog->n++;
    for (i = 0; i < cur->nmut; i++) {
        if (cur->mut[i].kind == kind && cur->mut[i].nth == n) {
            ps1ram[cur->mut[i].off] = cur->mut[i].val;
        }
    }
    switch (kind) {
    case K_Q: return (s32)(qslot(a) < 7 ? cur->q[qslot(a)] : 0x7777u);
    case K_48: return (s32)(n < 2 ? cur->r48[n] : 0x7777u);
    case K_AC: return 0x5A5A5A5A;
    }
    return 0;
}

static s32 h_q(u32 n) { return call(K_Q, n, 0); }
static void h_22(u32 *t) { call(K_22, hoff(t), 0); }
static s32 h_48(s16 *p) { return call(K_48, hoff(p), 0); }
static s32 h_ac(s32 a, s32 b) { return call(K_AC, (u32)a, (u32)b); }
static void h_ea(u8 *l, s32 place) { call(K_EA, hoff(l), (u32)place); }
static void h_71(u8 *s, u8 *p) { call(K_71, hoff(s), hoff(p)); }
static void h_dc(s32 a) { call(K_DC, (u32)a, 0); }
static void h_e4(void *a, void *b) { call(K_E4, hoff(a), hoff(b)); }
static void h_7d(void) { call(K_7D, 0, 0); }

static void install(void) {
    ft_hook_Sce_flag_test = h_q;
    ft_hook_Backdrop_load_layers = h_22;
    ft_hook_Map_cell_tile = h_48;
    ft_hook_Stage_idx_swap_node = h_ac;
    ft_hook_Stage_spawn_entry_list = h_ea;
    ft_hook_Scene_apply_environment = h_71;
    ft_hook_Map_overlay_select_stage_row = h_dc;
    ft_hook_Scene_apply_area_lock_rows = h_e4;
    ft_hook_st05__Stg_bind_window_node_to_tile = h_7d;
}

static void uninstall(void) {
    ft_hook_Sce_flag_test = NULL;
    ft_hook_Backdrop_load_layers = NULL;
    ft_hook_Map_cell_tile = NULL;
    ft_hook_Stage_idx_swap_node = NULL;
    ft_hook_Stage_spawn_entry_list = NULL;
    ft_hook_Scene_apply_environment = NULL;
    ft_hook_Map_overlay_select_stage_row = NULL;
    ft_hook_Scene_apply_area_lock_rows = NULL;
    ft_hook_st05__Stg_bind_window_node_to_tile = NULL;
}

static s32 sb(u32 off) { return (s8)ps1ram[off]; }
static u32 ub(u32 off) { return ps1ram[off]; }
#define SCR(off) ((u8 *)MEMMAP_PTR(SCRATCHPAD(off)))
/* a table word taken as the address the callee gets: the RAM offset it names (KSEG0 and KSEG1 mirror) */
static u32 poff(u32 word) { return word & 0x1FFFFFu; }

/* St05_apply_chapter_lock_rows.s */
static void model_6B28(void) {
    s32 b62, t0;
    u32 a1;

    b62 = sb(O_B62);
    a1 = O_9BC + (u32)((flaw == F_B62_UNSIGNED ? (s32)ub(O_B62) : b62) * 8);
    call(K_E4, O_9B4, a1);
    t0 = flaw == F_CACHE_B62 ? b62 : sb(O_B62); /* the second load */
    if (t0 == 0) {
        if (call(K_Q, 1, 0) != 0) {
            call(K_E4, O_9B4, O_9BC + 0x68);
        } else if (call(K_Q, 2, 0) != 0) {
            call(K_E4, O_9B4, O_9BC + 0x60);
        }
    }
    {
        u32 v = (flaw == F_CACHE_B62 ? (u32)(u8)b62 : ub(O_B62)) - 9; /* lbu, addiu -9, sltiu 2 */

        if (v < 2u && sb(O_IDX) == 0 && flaw != F_NO_7D) {
            call(K_7D, 0, 0);
        }
    }
    wr32(O_89FC, 0);
}

/* Stg_entry_setup.s: the asm in its order, registers named as the asm names them */
static void model(void) {
    s32 t0, a0, a1, a2, v0, v1, idx, place;
    u32 ea_a, wl71;

    idx = sb(O_IDX);
    call(K_22, poff(rd32(O_DCFC + 4u * (u32)idx)), 0);
    t0 = sb(O_IDX); /* reloaded after the call */
    a0 = t0 * 8;
    v0 = (s32)ub(O_T4 + 2 + (u32)a0);
    *(u16 *)SCR(0x44) = (u16)v0;
    v1 = (s32)ub(O_T4 + 3 + (u32)a0);
    *(u16 *)SCR(0x46) = (u16)v1;
    a1 = (s32)ub(O_T4 + 0 + (u32)a0);
    *SCR(0x40) = (u8)a1;
    a2 = (s32)ub(O_T4 + 1 + (u32)a0);
    v0 = v0 + a1;
    *SCR(0x42) = (u8)v0;
    v1 = v1 + a2;
    *SCR(0x41) = (u8)a2;
    *SCR(0x43) = (u8)v1;
    v0 = (s32)rd32(O_T4 + 4 + (u32)a0);
    *(u32 *)SCR(0x4C) = STAGE_CLEAR_FIRST;
    *(u32 *)SCR(0x48) = (u32)v0;
    if (t0 == 0) {
        if (call(K_Q, 0x208, 0) != 0) {
            ps1ram[O_5320] = 4;
            ps1ram[O_5321] = 0;
            ps1ram[O_55FE] = 0xFF;
        } else if (call(K_Q, 0x235, 0) != 0) {
            ps1ram[O_5321] = 1;
            ps1ram[O_5320] = 0;
            ps1ram[O_55FE] = 0xFF;
        } else {
            ps1ram[O_55FE] = 0;
        }
        if (call(K_Q, 0x214, 0) != 0 && call(K_Q, 0x24A, 0) == 0 && flaw != F_NO_PAIR) {
            s32 r = call(K_48, O_E44C, 0);

            call(K_AC, (u32)r, flaw == F_SWAP_AC ? 0xF0100u : 0xF0000u);
            r = call(K_48, flaw == F_CELL_B ? O_E44C + 4 : O_E44C + 8, 0);
            call(K_AC, (u32)r, flaw == F_SWAP_AC ? 0xF0000u : 0xF0100u);
        }
    } else if (t0 == 1) {
        if (call(K_Q, 9, 0) == 0) {
            ps1ram[O_55FE] = 1;
        }
    }
    v0 = (flaw == F_CACHE_IDX ? t0 : sb(O_IDX)) * 4; /* the reload after the queries */
    place = sb(O_PLACE);
    a0 = (s32)rd32(O_DFB8 + (u32)v0);
    v0 = (s32)rd32(O_E1F4 + (u32)v0);
    *(u32 *)SCR(0x50) = (u32)v0;
    ea_a = poff((u32)a0);
    if (flaw == F_PLACE1 && place > 1) {
        place = 1;
    }
    if (flaw == F_ORDER) {
        a1 = flaw == F_CACHE_IDX ? t0 : sb(O_IDX);
        v1 = a1 * 4;
        wl71 = O_E2D0 + (u32)((s32)rd32(O_E438 + (u32)v1) * 8);
        call(K_71, wl71, O_E208 + (u32)((v1 + a1) * 8));
        call(K_EA, ea_a, (u32)place);
    } else {
        call(K_EA, ea_a, (u32)place);
        a1 = flaw == F_CACHE_IDX ? t0 : sb(O_IDX); /* the reload after Stage_spawn_entry_list */
        v1 = a1 * 4;
        a1 = (v1 + a1) * 8; /* 40 * entry */
        a0 = (s32)rd32(O_E438 + (u32)v1);
        call(K_71, O_E2D0 + (u32)(a0 * 8), O_E208 + (u32)a1);
    }
    call(K_DC, 0, 0);
    model_6B28();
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

    memset(ps1ram, 0, PS1_RAM_SIZE);
    memset(g_scratch, 0, PS1_SCRATCH_SIZE);
    fill_random(0x000B5300, 0x100);
    fill_random(0x000BE000, 0x400);
    fill_random(0x000B51B0, 0x600);
    fill_random(O_E208, 5 * 40);
    fill_random(O_E2D0, 0x200);
    fill_random(O_E44C, 16);
    fill_random(O_T4, 5 * 8);
    fill_random(O_9B4, 8 + 0x80 * 8 + 0x400);
    fill_random(0x001A0000, 0x2000);
    fill_random(0x001F0000, 0x100);
    ps1ram[O_IDX] = k->idx;
    ps1ram[O_B62] = k->b62;
    ps1ram[O_PLACE] = k->place;
    ps1ram[O_5320] = (u8)rng();
    ps1ram[O_5321] = (u8)rng();
    ps1ram[O_55FE] = (u8)rng();
    wr32(O_89FC, 0x5A5A0001u | (rng() & 0xFFFE0u));
    for (e = 0; e < 5; e++) {
        u32 hi = (rng() & 1u) ? PS1_KSEG0_BASE : PS1_KSEG1_BASE;

        wr32(O_DCFC + 4 * e, hi | (0x001A0000u + e * 0x100u));
        wr32(O_DFB8 + 4 * e, (hi ^ (PS1_KSEG0_BASE ^ PS1_KSEG1_BASE)) | (0x001A1000u + e * 0x100u));
        wr32(O_E1F4 + 4 * e, rng());
        wr32(O_E438 + 4 * e, rng() % 36u); /* the block index: small and non-negative, like the game's (a negative one is a 32-bit wrap on the PS1 and a 64-bit index here) */
    }
}

static int ncases;
static int rejected[F_NFLAW];
static int npath[8];

static void report_img(const char *what, const u8 *got, const u8 *want, u32 len, const Case *k) {
    u32 i;

    for (i = 0; i < len; i++) {
        if (got[i] != want[i]) {
            fprintf(stderr, "st05 Stg_entry_setup (doubles): %s: %s differs at 0x%X: C 0x%02X, model 0x%02X\n", k->name, what, i, got[i], want[i]);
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
    st05__Stg_entry_setup();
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
                fprintf(stderr, "st05 Stg_entry_setup (doubles): %s: call log differs at call %u (C %u calls, model %u): C kind %u a 0x%X b 0x%X, model kind %u a 0x%X b 0x%X\n", k->name, first,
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
                        fprintf(stderr, "st05 Stg_entry_setup (doubles): %s: ps1ram differs at 0x%X: C 0x%02X, model 0x%02X\n", k->name, i, c_ram[i], ps1ram[i]);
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
    Exp e[16];
    u8 scr[0x18];             /* scratchpad 0x40..0x57 after the call */
    u8 s5320, s5321, s55fe;   /* D_800B5320, D_800B5321, D_800B55FE after the call */
} Row;

#define TAB(e) (0x001A0000u + (e)*0x100u)
#define LST(e) (0x001A1000u + (e)*0x100u)
#define SRC(e) (O_E2D0 + 8u * ((e) + 1u))
#define REC(e) (O_E208 + 40u * (e))

static void literal_image(const Case *k, u8 s5320, u8 s5321, u8 s55fe) {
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
        wr32(O_DCFC + 4 * e, PS1_KSEG0_BASE | TAB(e));
        wr32(O_DFB8 + 4 * e, PS1_KSEG1_BASE | LST(e));
        wr32(O_E1F4 + 4 * e, 0xE100u + 0x11u * e);
        wr32(O_E438 + 4 * e, e + 1);
        ps1ram[TAB(e)] = (u8)(0x90 + e); /* so a snapshot of the table is not all zero */
        ps1ram[LST(e)] = (u8)(0xA0 + e);
    }
    ps1ram[O_IDX] = k->idx;
    ps1ram[O_B62] = k->b62;
    ps1ram[O_PLACE] = k->place;
    ps1ram[O_5320] = s5320;
    ps1ram[O_5321] = s5321;
    ps1ram[O_55FE] = s55fe;
    wr32(O_89FC, 0xDEADBEEFu);
}

static const Row ROWS[] = {
    /* 1: entry 0, flag 0x208 (answer 0x80), 0x214 set (0x10000), 0x24A clear: the two-call branch; D_800C1B62 0 with St05_apply_chapter_lock_rows's flag 1 clear, flag 2 set */
    {{"row 1: entry 0, 0x208, effect calls, sub-entry 0 flag 2", 0, 0, 1, {0x80, 0, 0x10000, 0, 0, 0, 1}, {0x1111, 0x2222}, {{0}}, 0},
     15,
     {{K_22, TAB(0), 0}, {K_Q, 0x208, 0}, {K_Q, 0x214, 0}, {K_Q, 0x24A, 0}, {K_48, O_E44C, 0}, {K_AC, 0x1111, 0xF0000}, {K_48, O_E44C + 8, 0}, {K_AC, 0x2222, 0xF0100},
      {K_EA, LST(0), 1}, {K_71, SRC(0), REC(0)}, {K_DC, 0, 0}, {K_E4, O_9B4, O_9BC}, {K_Q, 1, 0}, {K_Q, 2, 0}, {K_E4, O_9B4, O_9BC + 0x60}},
     {2, 4, 8, 12, 6, 0, 8, 0, 1, 1, 1, 1, 0x00, 0xC0, 0x15, 0x80, 0x00, 0xE1, 0, 0, 0, 0, 0, 0},
     4, 0, 0xFF},
    /* 2: entry 0, flag 0x235, 0x214 clear, D_800C1B62 10: Stg_bind_window_node_to_tile */
    {{"row 2: entry 0, 0x235, b62 10 -> Stg_bind_window_node_to_tile", 0, 10, 0, {0, 0x4000, 0, 0, 0, 0, 0}, {0, 0}, {{0}}, 0},
     9,
     {{K_22, TAB(0), 0}, {K_Q, 0x208, 0}, {K_Q, 0x235, 0}, {K_Q, 0x214, 0}, {K_EA, LST(0), 0}, {K_71, SRC(0), REC(0)}, {K_DC, 0, 0}, {K_E4, O_9B4, O_9BC + 0x50}, {K_7D, 0, 0}},
     {2, 4, 8, 12, 6, 0, 8, 0, 1, 1, 1, 1, 0x00, 0xC0, 0x15, 0x80, 0x00, 0xE1, 0, 0, 0, 0, 0, 0},
     0, 1, 0xFF},
    /* 3: entry 0, neither flag, 0x214 and 0x24A both set: no effect calls; D_800C1B62 9 -> Stg_bind_window_node_to_tile */
    {{"row 3: entry 0, no 0x208/0x235, 0x24A set, b62 9", 0, 9, 0xFF, {0, 0, 1, 0xFFFFFFFFu, 0, 0, 0}, {0, 0}, {{0}}, 0},
     10,
     {{K_22, TAB(0), 0}, {K_Q, 0x208, 0}, {K_Q, 0x235, 0}, {K_Q, 0x214, 0}, {K_Q, 0x24A, 0}, {K_EA, LST(0), 0xFFFFFFFFu}, {K_71, SRC(0), REC(0)}, {K_DC, 0, 0},
      {K_E4, O_9B4, O_9BC + 0x48}, {K_7D, 0, 0}},
     {2, 4, 8, 12, 6, 0, 8, 0, 1, 1, 1, 1, 0x00, 0xC0, 0x15, 0x80, 0x00, 0xE1, 0, 0, 0, 0, 0, 0},
     0x55, 0x66, 0},
    /* 4: entry 1, flag 9 clear: D_800B55FE = 1; D_800C1B62 5 */
    {{"row 4: entry 1, flag 9 clear", 1, 5, 0xFF, {0, 0, 0, 0, 0, 0, 0}, {0, 0}, {{0}}, 0},
     6,
     {{K_22, TAB(1), 0}, {K_Q, 9, 0}, {K_EA, LST(1), 0xFFFFFFFFu}, {K_71, SRC(1), REC(1)}, {K_DC, 0, 0}, {K_E4, O_9B4, O_9BC + 0x28}},
     {3, 5, 10, 14, 7, 0, 9, 0, 2, 2, 2, 2, 0x00, 0xC0, 0x15, 0x80, 0x11, 0xE1, 0, 0, 0, 0, 0, 0},
     0x55, 0x66, 1},
    /* 5: entry 2: no flag query in Stg_entry_setup; D_800C1B62 0 with flag 1 set: the +0x68 pair; place 2 passed on as 2 */
    {{"row 5: entry 2, place 2, sub-entry 0 flag 1", 2, 0, 2, {0, 0, 0, 0, 0, 7, 0}, {0, 0}, {{0}}, 0},
     7,
     {{K_22, TAB(2), 0}, {K_EA, LST(2), 2}, {K_71, SRC(2), REC(2)}, {K_DC, 0, 0}, {K_E4, O_9B4, O_9BC}, {K_Q, 1, 0}, {K_E4, O_9B4, O_9BC + 0x68}},
     {4, 6, 12, 16, 8, 0, 10, 0, 3, 3, 3, 3, 0x00, 0xC0, 0x15, 0x80, 0x22, 0xE1, 0, 0, 0, 0, 0, 0},
     0x55, 0x66, 0x77},
    /* 6: entry 0, the flag query 0x208 changes D_800C1B61 to 3 (the callee changed it): the asm reloads it for the tables after the queries, but not for its t0 tests; D_800C1B62 0x80 */
    {{"row 6: entry byte becomes 3 during the first query, b62 0x80", 0, 0x80, 4, {1, 0, 0, 0, 0, 0, 0}, {0, 0}, {{K_Q, 0, O_IDX, 3}}, 1},
     7,
     {{K_22, TAB(0), 0}, {K_Q, 0x208, 0}, {K_Q, 0x214, 0}, {K_EA, LST(3), 4}, {K_71, SRC(3), REC(3)}, {K_DC, 0, 0}, {K_E4, O_9B4, O_9BC - 0x400}},
     {2, 4, 8, 12, 6, 0, 8, 0, 1, 1, 1, 1, 0x00, 0xC0, 0x15, 0x80, 0x33, 0xE1, 0, 0, 0, 0, 0, 0},
     4, 0, 0xFF},
    /* 7: entry 0, D_800C1B62 becomes 9 in the first Scene_apply_area_lock_rows (the reload decides: no flag query 1/2, Stg_bind_window_node_to_tile is called) */
    {{"row 7: b62 becomes 9 after the first row call", 0, 0, 1, {0, 0, 0, 0, 0, 0, 1}, {0, 0}, {{K_E4, 0, O_B62, 9}}, 1},
     9,
     {{K_22, TAB(0), 0}, {K_Q, 0x208, 0}, {K_Q, 0x235, 0}, {K_Q, 0x214, 0}, {K_EA, LST(0), 1}, {K_71, SRC(0), REC(0)}, {K_DC, 0, 0}, {K_E4, O_9B4, O_9BC}, {K_7D, 0, 0}},
     {2, 4, 8, 12, 6, 0, 8, 0, 1, 1, 1, 1, 0x00, 0xC0, 0x15, 0x80, 0x00, 0xE1, 0, 0, 0, 0, 0, 0},
     0x55, 0x66, 0},
};

static void run_literal(const Row *r) {
    u32 i;
    int ok = 1;

    cur = &r->c;
    literal_image(&r->c, 0x55, 0x66, 0x77);
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);
    memset(&c_log, 0, sizeof(c_log));
    curlog = &c_log;
    memset(nth_of, 0, sizeof(nth_of));
    install();
    st05__Stg_entry_setup();
    uninstall();
    ncases++;
    if (c_log.n != r->n) {
        fprintf(stderr, "st05 Stg_entry_setup (doubles): %s: %u calls, want %u\n", r->c.name, c_log.n, r->n);
        ok = 0;
    }
    for (i = 0; ok && i < r->n && i < MAXCALL; i++) {
        if (c_log.c[i].kind != r->e[i].kind || c_log.c[i].a != r->e[i].a || c_log.c[i].b != r->e[i].b) {
            fprintf(stderr, "st05 Stg_entry_setup (doubles): %s: call %u is kind %u a 0x%X b 0x%X, want kind %u a 0x%X b 0x%X\n", r->c.name, i, c_log.c[i].kind, c_log.c[i].a, c_log.c[i].b,
                    r->e[i].kind, r->e[i].a, r->e[i].b);
            ok = 0;
        }
    }
    /* the image: the literal changes, nothing else */
    memcpy(init_scr + 0x40, r->scr, 0x18);
    init_ram[O_5320] = r->s5320;
    init_ram[O_5321] = r->s5321;
    init_ram[O_55FE] = r->s55fe;
    memset(init_ram + O_89FC, 0, 4);
    for (i = 0; i < r->c.nmut; i++) {
        init_ram[r->c.mut[i].off] = r->c.mut[i].val; /* the row's scripted effect stays in the image */
    }
    if (memcmp(ps1ram, init_ram, PS1_RAM_SIZE) != 0) {
        for (i = 0; i < PS1_RAM_SIZE; i++) {
            if (ps1ram[i] != init_ram[i]) {
                fprintf(stderr, "st05 Stg_entry_setup (doubles): %s: ps1ram at 0x%X is 0x%02X, want 0x%02X\n", r->c.name, i, ps1ram[i], init_ram[i]);
                break;
            }
        }
        ok = 0;
    }
    if (memcmp(g_scratch, init_scr, PS1_SCRATCH_SIZE) != 0) {
        for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
            if (g_scratch[i] != init_scr[i]) {
                fprintf(stderr, "st05 Stg_entry_setup (doubles): %s: scratchpad at 0x%X is 0x%02X, want 0x%02X\n", r->c.name, i, g_scratch[i], init_scr[i]);
                break;
            }
        }
        ok = 0;
    }
    FT_CHECK(ok);
}

static u32 pick_q(void) {
    static const u32 V[] = {0, 0, 1, 0x80, 0x10000, 1u << 31, 0xFFFFFFFFu};

    return V[rng() % 7u];
}

static void random_case(Case *k, u32 i) {
    static char nm[48];
    u32 j;

    snprintf(nm, sizeof(nm), "random %u", i);
    memset(k, 0, sizeof(*k));
    k->name = nm;
    k->idx = (u8)(rng() % 5u);
    k->b62 = (rng() & 3u) ? (u8)(rng() % 0x20u) : (u8)rng();
    k->place = (rng() & 1u) ? (u8)(rng() % 4u) : (u8)rng();
    for (j = 0; j < 7; j++) {
        k->q[j] = pick_q();
    }
    k->r48[0] = rng();
    k->r48[1] = rng();
    k->nmut = rng() % 4u;
    for (j = 0; j < k->nmut; j++) {
        static const u32 KINDS[] = {K_Q, K_22, K_EA, K_E4, K_71, K_DC};

        k->mut[j].kind = KINDS[rng() % 6u];
        k->mut[j].nth = rng() % 3u;
        if (rng() & 1u) {
            k->mut[j].off = O_IDX;
            k->mut[j].val = (u8)(rng() % 5u);
        } else {
            k->mut[j].off = O_B62;
            k->mut[j].val = (rng() & 1u) ? (u8)(rng() % 12u) : (u8)rng();
        }
    }
}

void functest_st05_Stg_entry_setup_dbl(void) {
    u32 i, idx, m, bi;
    static const u8 B62[] = {0, 1, 5, 9, 10, 0x80, 0xFF};
    static Case grid;
    int f;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    for (i = 0; i < sizeof(ROWS) / sizeof(ROWS[0]); i++) {
        run_literal(&ROWS[i]);
    }
    /* every entry x D_800C1B62 edge x the seven flag answers (a subset of the patterns of 0 / nonzero), no scripted effect; the flawed models run on these first */
    for (idx = 0; idx < 5; idx++) {
        for (bi = 0; bi < sizeof(B62); bi++) {
            for (m = 0; m < 128; m++) {
                u32 j;

                memset(&grid, 0, sizeof(grid));
                grid.name = "grid";
                grid.idx = (u8)idx;
                grid.b62 = B62[bi];
                grid.place = (u8)(m % 5u == 0 ? 0xFFu : m % 5u);
                for (j = 0; j < 7; j++) {
                    grid.q[j] = ((m >> j) & 1u) ? ((j & 1u) ? 0x80u : 1u) : 0u;
                }
                grid.r48[0] = 0x10000u + idx;
                grid.r48[1] = 0xFFFF0000u + bi;
                run_case(&grid, idx == 0 && bi < 3 && m < 64);
                npath[idx == 0 ? 0 : idx == 1 ? 1 : 2]++;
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
            fprintf(stderr, "st05 Stg_entry_setup (doubles): the flawed model \"%s\" was never rejected\n", FLAW_NAME[f]);
        }
        FT_CHECK(rejected[f] > 0);
    }

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    uninstall();
}
