/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `MainGate_setup_area_1_intro` of the st1a overlay (src/ovl/st1a/main_gate_scenes.c; the C symbol of the PC build is st1a__MainGate_setup_area_1_intro): the intro step of the stage, a three-state
 * machine on the byte at +5 of its record (s2) with the player record s1 = Player_work. The asm (456 bytes), in order:
 *   state 0: Actor_end_check(s1) == 0 returns; Pool_apply_flags(0x15E, 0x80); byte +0xA = 0x80 (stored before Map_cell_tile runs: the delay slot of its jal); v = Map_cell_tile(St1a_area_1_intro_tile_point);
 *     halfword St1a_area_1_intro_tile = v; i = (s16)v; halfword St1a_area_1_intro_saved_tile_b = the halfword at D_8015C002 + 12 * i; byte Player_work_kind (= s1 + 8) = 3; byte D_800B51B9 (= s1 + 9) = 0; byte +5 += 1; return.
 *   state 1: Stage_queue_sound_entry(0xBC, 1, 1); byte +5 += 1; falls into state 2.   state 2: continues.   states 3.. (any other value): return.
 *   state 2 (common): Camera_init_scene_motion(0, 0, 0); word D_800BC7F0 = &St1a_area_1_intro_camera_commands; word +0xA4 = &St1a_area_1_intro_scene_cues; word +0xC = 0; s1[8] = 3; halfword s1+0x43A = -1; word s1+0x42C = 0xFFFF0000;
 *     halfword s1+0x442 = 0x800; v0 = s1[0xBD]; s1[9] = 1; halfwords s1+0x438, 0x43C, 0x440, 0x444 = 0; words s1+0x428, 0x430 = 0; s1[0x448] = 0x30; s1[0xBD] = v0 | 0x10 (stored before
 *     Scene_spawn_record runs: the delay slot of its jal); Scene_spawn_record(St1a_area_1_intro_spawn_records); bytes +4 = 1, +5 = 0, +6 = 0; byte +7 = 0 (before Camera_step_scene_script runs: the delay slot of its jal);
 *     Camera_step_scene_script(); Scene_step_script_record().
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the callees as **recording doubles** (wraps.h: the generic hook `ft_gen_hook` and, for Map_cell_tile,
 * `ft_hook_Map_cell_tile`; test doubles of pc_functest only): one log record per call (callee, arguments with pointers as RAM offsets, a snapshot of the record and the player at the call) and
 * the scripted results (Actor_end_check: 0, 1, 0x100 or a word with only the top bit; Map_cell_tile: a word whose low halfword is the tile index, negative or not, the upper one noise). The C's call log, and the
 * whole of ps1ram and the scratchpad afterwards, must equal the model's. (2) By construction (independent of the model): the fields of a finished state 2, of a finished state 0 and the
 * untouched image for the other states. Model-only controls (each must differ from the asm model on at least three cases): fBD |= 0x20, state 1 not falling into state 2, state 0 adding 2,
 * the byte +0xA stored after Map_cell_tile, the tile index not sign-extended, St1a_area_1_intro_tile narrowed to a byte, byte +7 stored after Camera_step_scene_script, fBD stored after Scene_spawn_record, Stage_queue_sound_entry's
 * last argument 0, Pool_apply_flags's arguments swapped, the Actor_end_check test narrowed to a byte, Scene_spawn_record's argument moved by 4, the final state byte +5 = 1, the index stride 8, the state
 * 3 and above run as state 2. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st1a__MainGate_setup_area_1_intro(StgRec *rec);

#define REC 0x001F0000u
#define SZ_R 0x100u
#define PLO 0x000B51B0u /* Player_work */
#define SZ_P 0x5F4u
#define IDX 0x0015C002u /* D_8015C002 */
#define A_F708 0x0012F708u
#define A_EB4C 0x0012EB4Cu
#define A_F580 0x0012F580u
#define A_E958 0x0012E958u
#define G_BC7F0 0x000BC7F0u
#define G_96F4 0x001396F4u
#define G_96F8 0x001396F8u
#define NFLAW 15
#define MAXCALL 10
#define K_48C60 FTG_N /* the log kind of Map_cell_tile (own hook) */

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
    u8 pl[SZ_P];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static Log *curlog;
static u8 *cur_ram;
static s32 ret42238, ret48C60;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void event(int kind, long long a, long long b, long long c) {
    if (curlog->n < MAXCALL) {
        Call *r = &curlog->c[curlog->n];

        memset(r, 0, sizeof *r);
        r->kind = kind;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
        memcpy(r->rec, cur_ram + REC, SZ_R);
        memcpy(r->pl, cur_ram + PLO, SZ_P);
    }
    curlog->n++;
}

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_42238) {
        event(kind, hoff((const void *)(intptr_t)a), 0, 0);
        return ret42238;
    }
    if (kind == FTG_EAE8)
        event(kind, hoff((const void *)(intptr_t)a), 0, 0);
    else
        event(kind, a, b, c);
    return 0;
}
static s32 hook48C60(s16 *p) {
    event(K_48C60, hoff(p), 0, 0);
    return ret48C60;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC, *p = im + PLO;
    u32 f5 = r[5], tile, v0; /* PS1-layout */
    int common = 0;

    l->n = 0;
    curlog = l;
    cur_ram = im;
    /* PS1-layout: the record's bytes +4..+7, +0xA, the words +0xA4 and +0xC, the player's bytes and halfwords at the offsets of the asm above */
    if (f5 == 0) {
        s32 q = ret42238;

        event(FTG_42238, PLO, 0, 0);
        if (flaw == 12 ? (u8)q == 0 : q == 0)
            return;
        if (flaw == 11)
            event(FTG_EE90, 0x80, 0x15E, 0);
        else
            event(FTG_EE90, 0x15E, 0x80, 0);
        if (flaw != 4)
            r[0xA] = 0x80; /* PS1-layout */
        event(K_48C60, A_F708, 0, 0);
        if (flaw == 4)
            r[0xA] = 0x80; /* PS1-layout */
        tile = (u32)ret48C60;
        if (flaw == 6)
            wr16(im + G_96F4, tile & 0xFF);
        else
            wr16(im + G_96F4, tile);
        {
            s32 i = flaw == 5 ? (s32)(u16)tile : (s32)(s16)tile;

            wr16(im + G_96F8, rd16(im + ((IDX + (u32)((flaw == 14 ? 8 : 12) * i)) & 0x1FFFFEu)));
        }
        p[8] = 3; /* PS1-layout */
        p[9] = 0; /* PS1-layout */
        r[5] = (u8)(f5 + (flaw == 3 ? 2u : 1u)); /* PS1-layout */
        return;
    }
    if (f5 == 1) {
        event(FTG_F580, 0xBC, 1, flaw == 9 ? 0 : 1);
        r[5] = (u8)(f5 + 1); /* PS1-layout */
        common = flaw != 2;
    } else if (f5 == 2 || (flaw == 15 && f5 >= 3)) {
        common = 1;
    }
    if (!common)
        return;
    event(FTG_E6C0, 0, 0, 0);
    wr32(im + G_BC7F0, PS1_KSEG0_BASE | A_EB4C);
    wr32(r + 0xA4, PS1_KSEG0_BASE | A_F580); /* PS1-layout */
    wr32(r + 0xC, 0); /* PS1-layout */
    p[8] = 3; /* PS1-layout */
    wr16(p + 0x43A, 0xFFFF); /* PS1-layout */
    wr32(p + 0x42C, 0xFFFF0000u); /* PS1-layout */
    wr16(p + 0x442, 0x800); /* PS1-layout */
    v0 = p[0xBD]; /* PS1-layout */
    p[9] = 1; /* PS1-layout */
    wr16(p + 0x438, 0); /* PS1-layout */
    wr16(p + 0x43C, 0); /* PS1-layout */
    wr32(p + 0x428, 0); /* PS1-layout */
    wr32(p + 0x430, 0); /* PS1-layout */
    wr16(p + 0x440, 0); /* PS1-layout */
    wr16(p + 0x444, 0); /* PS1-layout */
    p[0x448] = 0x30; /* PS1-layout */
    if (flaw != 8)
        p[0xBD] = (u8)(v0 | (flaw == 1 ? 0x20u : 0x10u)); /* PS1-layout */
    event(FTG_EAE8, flaw == 13 ? A_E958 + 4 : A_E958, 0, 0);
    if (flaw == 8)
        p[0xBD] = (u8)(v0 | 0x10u); /* PS1-layout */
    r[4] = 1; /* PS1-layout */
    r[5] = flaw == 10 ? 1 : 0; /* PS1-layout */
    r[6] = 0; /* PS1-layout */
    if (flaw != 7)
        r[7] = 0; /* PS1-layout */
    event(FTG_EC0C, 0, 0, 0);
    if (flaw == 7)
        r[7] = 0; /* PS1-layout */
    event(FTG_F070, 0, 0, 0);
}

static int run_case(const char *what, u32 seed, unsigned t, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f;
    u8 *r, *p;
    static const u8 f5v[] = {0, 1, 2, 0, 1, 2, 3, 0x7F, 0xFF, 0, 2, 1};
    static const s32 q42[] = {0, 1, 0x100, (s32)(PS1_KSEG0_BASE), 5, 0};

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + k] = (u8)(s >> 16);
    }
    for (k = 0; k < SZ_P; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[PLO + k] = (u8)(s >> 16);
    }
    ps1ram[REC + 5] = f5v[t % (sizeof f5v)];
    s = s * 1664525u + 1013904223u;
    ret42238 = q42[(s >> 20) % 6u];
    s = s * 1664525u + 1013904223u;
    {
        s32 idx = (s32)((s >> 8) % 2400u) - 200; /* -200..2199: the table lies at 0x15C002 + 12 * idx, inside RAM */

        s = s * 1664525u + 1013904223u;
        ret48C60 = (s32)(((s >> 16) << 16) | ((u32)idx & 0xFFFF));
    }
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, &mlog, 0);

    clog.n = 0;
    curlog = &clog;
    cur_ram = ps1ram;
    ft_gen_hook = gen;
    ft_st1a_wrap = 1;
    ft_hook_Map_cell_tile = hook48C60;
    st1a__MainGate_setup_area_1_intro((StgRec *)(ps1ram + REC));
    ft_gen_hook = NULL;
    ft_st1a_wrap = 0;
    ft_hook_Map_cell_tile = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st1a MainGate_setup_area_1_intro (%s, seed %u): the call log differs (%d calls, model %d)\n", what, seed, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st1a MainGate_setup_area_1_intro (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st1a MainGate_setup_area_1_intro (%s): a scratchpad store\n", what);
        ok = 0;
    }

    /* (2) by construction, on the C's result (the initial image is keep_ram) */
    r = ps1ram + REC;
    p = ps1ram + PLO;
    {
        u32 f5 = keep_ram[REC + 5];
        int good = 1;

        if (f5 == 0 && ret42238 == 0) {
            good = memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0 && clog.n == 1;
        } else if (f5 == 0) {
            s32 i = (s32)(s16)ret48C60;

            good = r[5] == 1 && r[0xA] == 0x80 && p[8] == 3 && p[9] == 0 && rd16(ps1ram + G_96F4) == (u16)ret48C60 && /* PS1-layout */
                   rd16(ps1ram + G_96F8) == rd16(keep_ram + IDX + 12 * i) && clog.n == 3;
        } else if (f5 == 1 || f5 == 2) {
            good = r[4] == 1 && r[5] == 0 && r[6] == 0 && r[7] == 0 && rd32(r + 0xA4) == (PS1_KSEG0_BASE | A_F580) && rd32(r + 0xC) == 0 && p[8] == 3 && p[9] == 1 && /* PS1-layout */
                   rd16(p + 0x43A) == 0xFFFF && rd32(p + 0x42C) == 0xFFFF0000u && rd16(p + 0x442) == 0x800 && p[0x448] == 0x30 && p[0xBD] == (u8)(keep_ram[PLO + 0xBD] | 0x10) && /* PS1-layout */
                   rd32(p + 0x428) == 0 && rd32(p + 0x430) == 0 && rd16(p + 0x438) == 0 && rd16(p + 0x43C) == 0 && rd16(p + 0x440) == 0 && rd16(p + 0x444) == 0 && /* PS1-layout */
                   rd32(ps1ram + G_BC7F0) == (PS1_KSEG0_BASE | A_EB4C) && clog.n == (int)(f5 == 1 ? 5 : 4);
        } else {
            good = memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0 && clog.n == 0;
        }
        if (!good) {
            fprintf(stderr, "st1a MainGate_setup_area_1_intro (%s, seed %u): by construction: a field is wrong (state %u)\n", what, seed, f5);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            Log al;

            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    return ok;
}

void functest_st1a_MainGate_setup_area_1_intro(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 2654435761u) >> 24);
    for (i = 0; i < 1200; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, 0x5000u + i * 7u, i, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st1a MainGate_setup_area_1_intro: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
