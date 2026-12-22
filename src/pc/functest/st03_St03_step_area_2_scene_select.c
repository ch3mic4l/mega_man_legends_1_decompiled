/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, flag numbers, state numbers and masks derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `St03_step_area_2_scene_select` of the st03 overlay (src/ovl/st03/area_spawns_and_forest_scenes.c; the C symbol of the PC build is st03__St03_step_area_2_scene_select; m7-card-t9zx): the state
 * handler of stage 3's title-style controller (a switch on the state byte at +4: 0 picks the next screen from the scene-flag queries, 2 and 3 wait for a flag, 4 saves the
 * first slot of the actor table Scene_slot_actors across a scene change and 5 frees the record the slot names).
 *
 * **Callees.** The scene-flag query Sce_flag_test (ft_hook_Sce_flag_test), Moji_start_stage_message, Sce_flag_set and Sce_flag_clear (the generic hook ft_gen_hook), Pool_defer_class20_free (its own
 * hook) and the asm routine Stg_run_queued_obj_slot of the overlay (a strong definition here: the stub is weak) are **recording doubles** (test doubles of pc_functest, not the production
 * functions; the hooks are NULL outside this test), and so are the overlay's C functions Stg_spawn_list_by_index (queues and spawns the entry's objects) and Stg_run_queued_obj_handlers (runs the queued
 * objects' handlers): both are in the same translation unit as St03_step_area_2_scene_select, so tools/pc/configure_pc.py FUNCTEST_OVL_DOUBLES weakens them and wraps.c defines the strong
 * st03__Stg_spawn_list_by_index / st03__Stg_run_queued_obj_handlers (the generic hook, FTG_ST03_AB0 / FTG_ST03_BA0). A double logs one record at entry: the kind, both arguments (a pointer as the RAM
 * offset it points to) and a snapshot of the state the function's stores depend on (the scene record D_800C4C48 up to +0x2F, which holds the slot Scene_slot_actors, the controller's state
 * byte and the player's life). The flag query answers a case's scripted value (any nonzero pattern is true). **Everything else runs for real, in the C run and in the model**:
 * Scene_start_transition (the scene change: it clears the 16 words of the record from +0x24, the slot Scene_slot_actors among them), Scene_spawn_record (the spawn of the flag 0xC branch, with the four
 * pool allocators) and Pool_class_of_id. Their effects are in the image, so a wrong call, argument or order shows in the final RAM image or in a snapshot of the next logged call.
 * (Stg_spawn_list_by_index and Stg_run_queued_obj_handlers ran for real here until m7-card-t9zz2; their own bodies are MATCHING C without a test of their own now, and a bug in them is not seen here.)
 *
 * **Fixtures.** The record St03_area_2_spawn_record the state 0 branch of flag 0xC spawns from has a class byte (a valid pool class) and a kind byte; the four pools' in-use words always have at
 * least two free slots (that spawn needs a free slot). The slot table Scene_slot_actors holds valid RAM addresses. The controller sits at an unrelated address (placement 0), with its state
 * byte on the first byte of the scene record (placement 1) or on D_800C4C4C (placement 2): the stores of the scene change and the controller's own state store then overlap, which
 * tells their order.
 *
 * **Expectation.** `model()` is the asm of St03_step_area_2_scene_select step by step in its order (St03_step_area_2_scene_select.s of the matching build's split) on a copy of the start image, with its
 * registers: the state byte is loaded once for the dispatch; **the state store sits in the delay slot of the call in the branch of flags 1 and 2 (before Scene_start_transition)**; the
 * slot Scene_slot_actors is loaded before the scene change of state 4 and stored back after it, and loaded for the test and the argument of the free in state 5. It calls the doubles through
 * the same record function and the real callees directly, so the call log (count, order, arguments, snapshots) and the final 2 MiB image and scratchpad must equal the C run's.
 *
 * Independent of the model, `literal rows` state the expected call list, the controller's state byte, the scene record bytes the scene change writes and D_800C4C4C by
 * literal numbers, and for the rows without a spawn that the rest of the image is unchanged. Flawed models (a wrong argument in a branch, a wrong next state, a query missing or
 * asked twice, the scene change before the state store, the scene-state byte before the scene change, the queue run (Stg_run_queued_obj_handlers) missing or after Stg_spawn_list_by_index, the slot not stored back, the
 * free always, never or on the wrong byte, the wrong argument of the scene change, a flag tested as 16 bits, a stray RAM store and a stray scratchpad store) run on the same cases and
 * **must each be rejected** at least once; the unflawed model never is. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/titlectl.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "stgspawn.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st03__St03_step_area_2_scene_select(TitleCtl *c);
void Scene_start_transition(s32 mode);

#define O_CTL 0x001A8000u    /* placement 0 of the controller */
#define O_SCN 0x000C4C48u    /* D_800C4C48, the scene record (byte 0 is the placement 1 state byte) */
#define O_C4C4C 0x000C4C4Cu  /* D_800C4C4C: SCENE_STATE_BYTE, the placement 2 state byte */
#define O_SLOT 0x000C4C6Cu   /* Scene_slot_actors, slot 0 of the actor table (32 words) */
#define O_LIFE 0x000B521Eu   /* the player's life (PL_WORK + 0x6E) */
#define O_P754 0x00116754u   /* St03_area_2_spawn_record: the spawn record state 0's branch of flag 0xC spawns from */
#define SREC(i) (0x001B0000u + (i) * 0x100u) /* what slot i of the actor table holds when no spawn replaced it */
#define QBIT(n) ((1u << 31) >> (n)) /* the bit of slot n in a pool's in-use word */

/* the flags the function asks, in a case's bit order */
static const u32 FL[12] = {6, 0x17, 1, 2, 0x1A, 0xC, 0x22, 0x45, 0xE, 0xD, 4, 0x604};
enum { B_6, B_17, B_1, B_2, B_1A, B_C, B_22, B_45, B_E, B_D, B_4, B_604 };
#define FB(b) (1u << (b))

enum { K_Q = 1, K_53A08, K_DA8C, K_DCD0, K_FREE, K_CC4, K_AB0, K_BA0, K_N };

typedef struct {
    u32 kind, a, b;
    u8 st[0x38];
} Call;

#define MAXCALL 16
typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    const char *name;
    u8 state;
    u32 fl;     /* bit i: the flag FL[i] answers true */
    u32 qv;     /* the nonzero value a true flag answers */
    u8 place;   /* 0: the controller at O_CTL; 1: its state byte is the scene record's byte 0; 2: it is D_800C4C4C */
    s16 life;   /* the player's life */
    u8 slotb;   /* the byte at the record slot 0 names */
    u32 seed;
} Case;

enum {
    F_NONE, F_AB0_A_B, F_AB0_6D_7, F_AB0_6E_7, F_NO_Q4, F_ST_17_3, F_DDE4_FIRST, F_SCN_FIRST, F_DDE4_ARG, F_NO_BA0, F_BA0_LATE, F_NO_CC4, F_CC4_COND, F_OBJ_KEEP, F_SLOT_LOST,
    F_FREE_ALWAYS, F_FREE_NEVER, F_DA8C_ARG, F_DDE4_61, F_Q_HALF, F_ST_2_STORE, F_NO_Q22, F_DCD0_ARG, F_STRAY_RAM, F_STRAY_SCR, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {
    "none", "Stg_spawn_list_by_index(0xB) for flag 0x1A", "Stg_spawn_list_by_index(7) for flag 4", "Stg_spawn_list_by_index(7) for the default", "flag 4 not asked", "state 3 after flag 0x17",
    "scene change before the state store", "scene-state byte before the scene change", "scene change 9", "queue run missing", "queue run after Stg_spawn_list_by_index", "Stg_run_queued_obj_slot missing",
    "Stg_run_queued_obj_slot when flag 0x45 is set", "object flag kept", "slot not stored back", "free always", "free never", "Sce_flag_set(0x47)", "scene change 0x62 in state 5",
    "flag tested as 16 bits", "state 2 stored with flag 0x604", "flag 0x22 not asked", "Sce_flag_clear(0x605)", "stray RAM store", "stray scratchpad store"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 cur_ctl;
static int flaw;
static int active; /* the doubles are installed */

static u32 rng_state = 0x100BF8u;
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
static u32 poff(u32 word) { return word & 0x1FFFFFu; }
static u32 kseg(u32 off) { return ((rng() & 1u) ? PS1_KSEG0_BASE : PS1_KSEG1_BASE) | off; }

/* the one record function of the doubles and of the model: log the call, return the scripted value */
static s32 call(u32 kind, u32 a, u32 b) {
    if (curlog->n < MAXCALL) {
        Call *c = &curlog->c[curlog->n];

        memset(c, 0, sizeof(*c));
        c->kind = kind;
        c->a = a;
        c->b = b;
        memcpy(c->st, ps1ram + O_SCN, 0x30);
        c->st[0x34] = ps1ram[cur_ctl + 4];
        memcpy(c->st + 0x35, ps1ram + O_LIFE, 2);
    }
    curlog->n++;
    if (kind == K_Q) {
        u32 i;

        for (i = 0; i < 12; i++) {
            if (FL[i] == a && (cur->fl & FB(i))) {
                return (s32)cur->qv;
            }
        }
    }
    return 0;
}

static s32 h_q(u32 n) { return call(K_Q, n, 0); }
static void h_free(u8 *rec) { call(K_FREE, hoff(rec), 0); }
static long long h_gen(int kind, long long a, long long b, long long c) {
    (void)c;
    switch (kind) {
    case FTG_53A08: call(K_53A08, (u32)a, (u32)b); break;
    case FTG_DA8C: call(K_DA8C, (u32)a, 0); break;
    case FTG_DCD0: call(K_DCD0, (u32)a, 0); break;
    case FTG_ST03_AB0: call(K_AB0, (u32)a, 0); break;
    case FTG_ST03_BA0: call(K_BA0, 0, 0); break;
    default: FT_CHECK(0 && "a callee this test does not expect"); break;
    }
    return 0;
}

/* the overlay's Stg_run_queued_obj_slot (s8, as st03 defines it): the closure's weak copy is replaced by this one (a call outside the test aborts like the stub) */
void st03__Stg_run_queued_obj_slot(s8 n);
void st03__Stg_run_queued_obj_slot(s8 arg0) {
    if (!active) {
        fprintf(stderr, "st03__Stg_run_queued_obj_slot called outside its test\n");
        abort();
    }
    call(K_CC4, (u32)arg0, 0);
}

static void install(void) {
    ft_hook_Sce_flag_test = h_q;
    ft_hook_Pool_defer_class20_free = h_free;
    ft_gen_hook = h_gen;
    active = 1;
}
static void uninstall(void) {
    active = 0;
    ft_hook_Sce_flag_test = NULL;
    ft_hook_Pool_defer_class20_free = NULL;
    ft_gen_hook = NULL;
}

/* St03_step_area_2_scene_select.s: the asm in its order, registers named as the asm names them; the callees that run for real are called directly */
static int q(u32 n) {
    s32 v = call(K_Q, n, 0);

    return (flaw == F_Q_HALF ? (v & 0xFFFF) : v) != 0;
}
static void st(u8 v) {
    ps1ram[cur_ctl + 4] = v;
}
static void model(void) {
    u32 v1 = ps1ram[cur_ctl + 4], s0, a0;
    u8 *obj;
    int return_stub = 0;

    if (v1 == 3) {
        if (q(0x1A)) {
            call(K_53A08, 0, 0x67);
            if (flaw != F_NO_BA0 && flaw != F_BA0_LATE) {
                call(K_BA0, 0, 0);
            }
            call(K_AB0, (u32)(flaw == F_AB0_A_B ? 0xB : 0xA), 0);
            if (flaw == F_BA0_LATE) {
                call(K_BA0, 0, 0);
            }
            st(0xFF);
        }
    } else if (v1 == 0) {
        if (q(6)) {
            call(K_AB0, (u32)(0x10), 0);
            st(0xFF);
        } else if (q(0x17)) {
            call(K_AB0, (u32)(0xC), 0);
            st(flaw == F_ST_17_3 ? 3 : 2);
        } else if (q(1) && q(2)) {
            if (flaw == F_DDE4_FIRST) {
                Scene_start_transition(8);
                st(2);
            } else if (flaw == F_SCN_FIRST) {
                st(2);
                ps1ram[O_C4C4C] = 3;
                Scene_start_transition(8);
                return_stub = 1;
            } else {
                st(2); /* the delay slot of the call */
                Scene_start_transition(flaw == F_DDE4_ARG ? 9 : 8);
            }
            if (!return_stub) {
                ps1ram[O_C4C4C] = 3;
            }
        } else if (q(0x1A)) {
            call(K_AB0, (u32)(flaw == F_AB0_A_B ? 0xB : 0xA), 0);
            st(0xFF);
        } else if (q(0xC)) {
            call(K_AB0, (u32)(9), 0);
            if (flaw == F_NO_Q22 || q(0x22)) {
                if (q(0x45) == (flaw == F_CC4_COND)) {
                    if (flaw != F_NO_CC4) {
                        call(K_CC4, 0, 0);
                    }
                    obj = Scene_spawn_record(ps1ram + O_P754);
                    if (flaw != F_OBJ_KEEP) {
                        obj[6] &= 0xDF; /* PS1-layout */
                    }
                }
            }
            st(0xFF);
        } else if (q(0xE)) {
            call(K_AB0, (u32)(8), 0);
            st(0xFF);
        } else {
            if (q(0xD)) {
                call(K_AB0, (u32)(7), 0);
            } else if (flaw == F_NO_Q4 ? 0 : q(4)) {
                call(K_AB0, (u32)(flaw == F_AB0_6D_7 ? 7 : 6), 0);
            } else {
                call(K_AB0, (u32)(flaw == F_AB0_6E_7 ? 7 : 6), 0);
            }
            call(K_DA8C, 0x60A, 0);
            st(0xFF);
        }
    } else if (v1 == 2) {
        if (q(6)) {
            st(0xFF);
        } else if (q(0x604)) {
            call(K_DCD0, flaw == F_DCD0_ARG ? 0x605 : 0x604, 0);
            Scene_start_transition(8);
            ps1ram[O_C4C4C] = 4;
            if (flaw == F_ST_2_STORE) {
                st(0xFF);
            }
        }
    } else if (v1 == 4) {
        s0 = rd32(O_SLOT);
        Scene_start_transition(0x60);
        if (flaw != F_SLOT_LOST) {
            wr32(O_SLOT, s0);
        }
        st(5);
    } else if (v1 == 5) {
        if (q(0x45)) {
            a0 = rd32(O_SLOT);
            if (flaw == F_FREE_ALWAYS || (flaw != F_FREE_NEVER && (s8)ps1ram[poff(a0)] != 0)) {
                call(K_FREE, poff(a0), 0);
            }
            Scene_start_transition(flaw == F_DDE4_61 ? 0x62 : 0x61);
            call(K_DA8C, flaw == F_DA8C_ARG ? 0x47 : 0x46, 0);
            st(0xFF);
        }
    }
    if (flaw == F_STRAY_RAM) {
        ps1ram[0x1F0000] ^= 1;
    }
    if (flaw == F_STRAY_SCR) {
        g_scratch[0x10] ^= 1;
    }
}

static const u8 CLASSES[] = {0x20, 0x40, 0x60, 0xE0};

/* the in-use word of a pool of `n` slots (bit 31 - i): random, at least two of the n slots free */
static u32 poolw(u32 n) {
    u32 w = rng();
    u32 i = rng() % n, j = (i + 1u + rng() % (n - 1u)) % n;

    w &= ~((QBIT(i)) | (QBIT(j)));
    return w;
}

static void build_image(const Case *k) {
    u32 i, ctl = k->place == 0 ? O_CTL : k->place == 1 ? O_SCN - 4u : O_C4C4C - 4u;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0, PS1_SCRATCH_SIZE);
    rng_state = k->seed | 1u;
    fill_random(0x001B0000, 0x2000);
    ps1ram[O_P754] = (u8)(rng() % 0x20u);
    ps1ram[O_P754 + 3] = CLASSES[rng() % 4u];
    for (i = 0; i < 32; i++) {
        wr32(O_SLOT + 4u * i, kseg(SREC(i)));
    }
    ps1ram[SREC(0)] = k->slotb;
    wr32(0x000987E8, poolw(16)); /* Pool_take_class20_actor's pool: 16 slots */
    wr32(0x00098B20, poolw(4));  /* Pool_take_class40_actor's: 4 */
    wr32(0x000987CC, poolw(32)); /* Pool_take_class60_actor's: 32 */
    wr32(0x000989CC, poolw(32)); /* Pool_take_classE0_object's: 32 */
    memcpy(ps1ram + O_LIFE, &k->life, 2);
    ps1ram[ctl + 4] = k->state;
    cur_ctl = ctl;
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

static int ncases;
static int rejected[F_NFLAW];
static int nstate[6], nab0, nba0, nfree, nplace[3];

static void run_c(const Case *k) {
    build_image(k);
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);
    cur = k;
    memset(&c_log, 0, sizeof(c_log));
    curlog = &c_log;
    install();
    st03__St03_step_area_2_scene_select((TitleCtl *)(ps1ram + cur_ctl));
    uninstall();
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);
    FT_CHECK(c_log.n <= MAXCALL);
}

static void run_case(const Case *k, int with_flaws) {
    int f;
    u32 first = 0;

    run_c(k);
    ncases++;
    if (k->state <= 5 && k->state != 1) {
        nstate[k->state]++;
    }
    nplace[k->place]++;
    for (first = 0; first < c_log.n && first < MAXCALL; first++) {
        nab0 += c_log.c[first].kind == K_AB0;
        nba0 += c_log.c[first].kind == K_BA0;
        nfree += c_log.c[first].kind == K_FREE;
    }
    for (f = 0; f < F_NFLAW; f++) {
        int ok_log, ok_ram, ok_scr;

        if (f != F_NONE && (!with_flaws || rejected[f])) {
            continue;
        }
        memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
        memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
        memset(&m_log, 0, sizeof(m_log));
        curlog = &m_log;
        cur = k;
        install();
        flaw = f;
        model();
        flaw = F_NONE;
        uninstall();
        ok_log = logs_equal(&c_log, &m_log, &first);
        ok_ram = memcmp(c_ram, ps1ram, PS1_RAM_SIZE) == 0;
        ok_scr = memcmp(c_scr, g_scratch, PS1_SCRATCH_SIZE) == 0;
        if (f == F_NONE) {
            if (!ok_log) {
                fprintf(stderr, "st03 St03_step_area_2_scene_select: %s: call log differs at call %u (C %u calls, model %u): C kind %u a 0x%X b 0x%X, model kind %u a 0x%X b 0x%X\n", k->name, first, c_log.n,
                        m_log.n, first < MAXCALL ? c_log.c[first].kind : 0, first < MAXCALL ? c_log.c[first].a : 0, first < MAXCALL ? c_log.c[first].b : 0,
                        first < MAXCALL ? m_log.c[first].kind : 0, first < MAXCALL ? m_log.c[first].a : 0, first < MAXCALL ? m_log.c[first].b : 0);
            }
            if (!ok_ram) {
                u32 i;

                for (i = 0; i < PS1_RAM_SIZE; i++) {
                    if (c_ram[i] != ps1ram[i]) {
                        fprintf(stderr, "st03 St03_step_area_2_scene_select: %s: ps1ram differs at 0x%X: C 0x%02X, model 0x%02X\n", k->name, i, c_ram[i], ps1ram[i]);
                        break;
                    }
                }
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
    Exp e[12];
    u8 st;         /* the controller's state byte after the call */
    int scn;       /* the scene change ran: byte 0 is 1, byte 1 is `mode`, D_800C4C4C is `c4c` */
    u8 mode, c4c;
    int pure;      /* no spawn: the image outside the controller's byte and the scene record is unchanged */
} Row;

static const Row ROWS[] = {
    /* state 0 */
    {{"flag 6", 0, FB(B_6), 1, 0, 100, 0, 11}, 2, {{K_Q, 6, 0}, {K_AB0, 0x10, 0}}, 0xFF, 0, 0, 0, 0},
    {{"flag 0x17", 0, FB(B_17), 0x10000, 0, 100, 0, 12}, 3, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_AB0, 0xC, 0}}, 2, 0, 0, 0, 0},
    {{"flags 1, 2", 0, FB(B_1) | FB(B_2), (1u << 31), 0, 100, 0, 13}, 4, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 2, 0}}, 2, 1, 8, 3, 1},
    {{"flags 1, 2, life < 0", 0, FB(B_1) | FB(B_2), 1, 0, -1, 0, 14}, 4, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 2, 0}}, 2, 0, 0, 3, 1},
    {{"flag 1 alone, then 0x1A", 0, FB(B_1) | FB(B_1A), 1, 0, 100, 0, 15}, 6, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 2, 0}, {K_Q, 0x1A, 0}, {K_AB0, 0xA, 0}}, 0xFF, 0, 0, 0, 0},
    {{"flag 0xC alone", 0, FB(B_C), 1, 0, 100, 0, 16}, 7, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 0x1A, 0}, {K_Q, 0xC, 0}, {K_AB0, 9, 0}, {K_Q, 0x22, 0}}, 0xFF, 0, 0, 0, 0},
    {{"flags 0xC, 0x22, 0x45", 0, FB(B_C) | FB(B_22) | FB(B_45), 1, 0, 100, 0, 17}, 8, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 0x1A, 0}, {K_Q, 0xC, 0}, {K_AB0, 9, 0}, {K_Q, 0x22, 0}, {K_Q, 0x45, 0}}, 0xFF, 0, 0, 0, 0},
    {{"flags 0xC, 0x22", 0, FB(B_C) | FB(B_22), 1, 0, 100, 0, 18}, 9, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 0x1A, 0}, {K_Q, 0xC, 0}, {K_AB0, 9, 0}, {K_Q, 0x22, 0}, {K_Q, 0x45, 0}, {K_CC4, 0, 0}}, 0xFF, 0, 0, 0, 0},
    {{"flag 0xE", 0, FB(B_E), 1, 0, 100, 0, 19}, 7, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 0x1A, 0}, {K_Q, 0xC, 0}, {K_Q, 0xE, 0}, {K_AB0, 8, 0}}, 0xFF, 0, 0, 0, 0},
    {{"flag 0xD", 0, FB(B_D), 1, 0, 100, 0, 20}, 9, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 0x1A, 0}, {K_Q, 0xC, 0}, {K_Q, 0xE, 0}, {K_Q, 0xD, 0}, {K_AB0, 7, 0}, {K_DA8C, 0x60A, 0}}, 0xFF, 0, 0, 0, 0},
    {{"flag 4", 0, FB(B_4), 1, 0, 100, 0, 21}, 10, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 0x1A, 0}, {K_Q, 0xC, 0}, {K_Q, 0xE, 0}, {K_Q, 0xD, 0}, {K_Q, 4, 0}, {K_AB0, 6, 0}, {K_DA8C, 0x60A, 0}}, 0xFF, 0, 0, 0, 0},
    {{"no flag", 0, 0, 1, 0, 100, 0, 22}, 10, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 0x1A, 0}, {K_Q, 0xC, 0}, {K_Q, 0xE, 0}, {K_Q, 0xD, 0}, {K_Q, 4, 0}, {K_AB0, 6, 0}, {K_DA8C, 0x60A, 0}}, 0xFF, 0, 0, 0, 0},
    /* state 2 */
    {{"state 2, flag 6", 2, FB(B_6) | FB(B_604), 1, 0, 100, 0, 31}, 1, {{K_Q, 6, 0}}, 0xFF, 0, 0, 0, 1},
    {{"state 2, flag 0x604", 2, FB(B_604), 1, 0, 100, 0, 32}, 3, {{K_Q, 6, 0}, {K_Q, 0x604, 0}, {K_DCD0, 0x604, 0}}, 2, 1, 8, 4, 1},
    {{"state 2, no flag", 2, 0, 1, 0, 100, 0, 33}, 2, {{K_Q, 6, 0}, {K_Q, 0x604, 0}}, 2, 0, 0, 0, 1},
    /* state 3: the queued objects' handlers run (Stg_run_queued_obj_handlers) before Stg_spawn_list_by_index replaces the queue */
    {{"state 3, flag 0x1A", 3, FB(B_1A), 1, 0, 100, 0, 41}, 4, {{K_Q, 0x1A, 0}, {K_53A08, 0, 0x67}, {K_BA0, 0, 0}, {K_AB0, 0xA, 0}}, 0xFF, 0, 0, 0, 0},
    {{"state 3, no flag", 3, 0, 1, 0, 100, 0, 42}, 1, {{K_Q, 0x1A, 0}}, 3, 0, 0, 0, 1},
    /* state 4 */
    {{"state 4", 4, 0, 1, 0, 100, 0, 51}, 0, {{0, 0, 0}}, 5, 1, 0x60, 0, 1},
    {{"state 4, life < 0", 4, 0, 1, 0, -5, 0, 52}, 0, {{0, 0, 0}}, 5, 0, 0, 0, 1},
    /* state 5 */
    {{"state 5, flag, byte 0", 5, FB(B_45), 1, 0, 100, 0, 61}, 2, {{K_Q, 0x45, 0}, {K_DA8C, 0x46, 0}}, 0xFF, 1, 0x61, 0, 1},
    {{"state 5, flag, byte 0x80", 5, FB(B_45), 0x10000, 0, 100, 0x80, 62}, 3, {{K_Q, 0x45, 0}, {K_FREE, SREC(0), 0}, {K_DA8C, 0x46, 0}}, 0xFF, 1, 0x61, 0, 1},
    {{"state 5, no flag", 5, 0, 1, 0, 100, 7, 63}, 1, {{K_Q, 0x45, 0}}, 5, 0, 0, 0, 1},
    /* other states do nothing */
    {{"state 1", 1, 0xFFF, 1, 0, 100, 1, 71}, 0, {{0, 0, 0}}, 1, 0, 0, 0, 1},
    {{"state 0xFF", 0xFF, 0xFFF, 1, 0, 100, 1, 72}, 0, {{0, 0, 0}}, 0xFF, 0, 0, 0, 1},
    {{"state 6", 6, 0xFFF, 1, 0, 100, 1, 73}, 0, {{0, 0, 0}}, 6, 0, 0, 0, 1},
};

/* the call list is the first n rows of e[]; state 4's has none (n is 0) */
static void run_literal(const Row *r) {
    u32 i;
    const Case *k = &r->c;
    u32 scn0, ctl;

    run_c(k);
    ctl = cur_ctl;
    ncases++;
    scn0 = init_ram[O_SCN];
    if (c_log.n != r->n) {
        fprintf(stderr, "st03 St03_step_area_2_scene_select: row %s: %u calls, expected %u\n", k->name, c_log.n, r->n);
    }
    FT_CHECK(c_log.n == r->n);
    for (i = 0; i < r->n && i < c_log.n; i++) {
        if (c_log.c[i].kind != r->e[i].kind || c_log.c[i].a != r->e[i].a || c_log.c[i].b != r->e[i].b) {
            fprintf(stderr, "st03 St03_step_area_2_scene_select: row %s: call %u is kind %u a 0x%X b 0x%X, expected kind %u a 0x%X b 0x%X\n", k->name, i, c_log.c[i].kind, c_log.c[i].a, c_log.c[i].b,
                    r->e[i].kind, r->e[i].a, r->e[i].b);
        }
        FT_CHECK(c_log.c[i].kind == r->e[i].kind && c_log.c[i].a == r->e[i].a && c_log.c[i].b == r->e[i].b);
    }
    if (c_ram[ctl + 4] != r->st) {
        fprintf(stderr, "st03 St03_step_area_2_scene_select: row %s: state byte 0x%02X, expected 0x%02X\n", k->name, c_ram[ctl + 4], r->st);
    }
    FT_CHECK(c_ram[ctl + 4] == r->st);
    if (r->scn) {
        FT_CHECK(c_ram[O_SCN] == 1);
        FT_CHECK(c_ram[O_SCN + 1] == r->mode);
        FT_CHECK(c_ram[O_C4C4C] == r->c4c);
    } else if (r->c4c != 0) {
        FT_CHECK(c_ram[O_C4C4C] == r->c4c);
    }
    if (r->scn) {
        /* (the record check above) */
    } else if (k->state == 0 || k->state == 2 || k->state == 3) {
        FT_CHECK(c_ram[O_SCN] == scn0); /* no scene change: the record is untouched */
    }
    if (k->state == 4) {
        FT_CHECK(memcmp(c_ram + O_SLOT, init_ram + O_SLOT, 4) == 0); /* slot 0 stored back after the scene change cleared it */
    }
    if (r->pure) {
        for (i = 0; i < PS1_RAM_SIZE; i++) {
            if (i == ctl + 4 || (i >= O_SCN && i < O_SCN + 0xA8) || i == O_C4C4C) {
                continue;
            }
            if (c_ram[i] != init_ram[i]) {
                fprintf(stderr, "st03 St03_step_area_2_scene_select: row %s: byte 0x%X changed (0x%02X to 0x%02X)\n", k->name, i, init_ram[i], c_ram[i]);
                FT_CHECK(0);
                break;
            }
        }
        FT_CHECK(memcmp(c_scr, init_scr, PS1_SCRATCH_SIZE) == 0);
    }
    /* the model agrees with the row too (and so does it with every other case below) */
    run_case(k, 0);
    ncases--;
}

static void random_case(Case *k, u32 i) {
    static const u8 STATES[] = {0, 0, 0, 2, 3, 4, 5, 5, 1, 6, 0x80, 0xFE, 0xFF};
    static const u32 QV[] = {1, 0x10000, (1u << 31), 0xFFFFFFFFu, 0x7777};
    static const u8 SB[] = {0, 1, 0x7F, 0x80, 0xFF};

    memset(k, 0, sizeof(*k));
    k->name = "random";
    k->state = STATES[rng() % sizeof(STATES)];
    k->fl = rng() & 0xFFFu;
    k->qv = QV[rng() % 5u];
    k->place = (u8)(rng() % 3u);
    k->life = (s16)((rng() % 4u == 0) ? -(s32)(rng() % 0x7FFFu) - 1 : (s32)(rng() % 0x7FFFu));
    k->slotb = SB[rng() % 5u];
    k->seed = 0x9E3779B9u * (i + 1u);
}

void functest_st03_St03_step_area_2_scene_select(void) {
    u32 i, fl, sti, pl;
    int f;
    static Case g;
    static const u8 STS[] = {0, 2, 3, 4, 5};

    /* the base image: random everywhere, the state a case builds on */
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i++) {
        ps1ram[i] = (u8)rng();
    }
    memcpy(base_ram, ps1ram, PS1_RAM_SIZE);

    for (i = 0; i < sizeof(ROWS) / sizeof(ROWS[0]); i++) {
        run_literal(&ROWS[i]);
    }
    /* every subset of the twelve flags in every state, the three placements of the controller and both signs of the life (state 0 alone: all 4096 subsets, the others a part) */
    for (sti = 0; sti < sizeof(STS); sti++) {
        for (fl = 0; fl < 4096u; fl++) {
            if (STS[sti] != 0 && (fl & ~(FB(B_6) | FB(B_1A) | FB(B_45) | FB(B_604))) != 0) {
                continue; /* the other states ask only these four flags */
            }
            for (pl = 0; pl < 3; pl++) {
                if (STS[sti] == 0 && pl != 0 && (fl & 0x3FFu) != (FB(B_1) | FB(B_2))) {
                    continue; /* the placements matter where the scene change runs under the controller's own store */
                }
                memset(&g, 0, sizeof(g));
                g.name = "grid";
                g.state = STS[sti];
                g.fl = fl;
                g.qv = (fl & 1u) ? 0x10000u : (1u << 31);
                g.place = (u8)pl;
                g.life = (fl & 0x10u) ? -3 : 100;
                g.slotb = (u8)(fl & 0x20u ? 0x80 : (fl & 3u));
                g.seed = 0x1234567u * (fl + 1u) + sti * 97u + pl;
                run_case(&g, pl == 0 && (STS[sti] != 0 || fl < 64u || (fl & 0x100u) != 0));
            }
        }
    }
    for (i = 0; i < 1500; i++) {
        Case k;

        random_case(&k, i);
        run_case(&k, 1);
    }
    FT_CHECK(ncases > 2500);
    FT_CHECK(nstate[0] > 4000 && nstate[2] > 20 && nstate[3] > 20 && nstate[4] > 20 && nstate[5] > 20);
    FT_CHECK(nab0 > 1000); /* Stg_spawn_list_by_index was called in many cases */
    FT_CHECK(nba0 > 30);   /* state 3 ran the queue (Stg_run_queued_obj_handlers) */
    FT_CHECK(nfree > 50);
    FT_CHECK(nplace[0] > 0 && nplace[1] > 0 && nplace[2] > 0);
    if (getenv("FT_VERBOSE")) {
        fprintf(stderr, "st03 St03_step_area_2_scene_select: %d cases (states 0/2/3/4/5: %d/%d/%d/%d/%d; %d Stg_spawn_list_by_index, %d Stg_run_queued_obj_handlers calls, %d frees)\n", ncases, nstate[0], nstate[2], nstate[3], nstate[4], nstate[5],
                nab0, nba0, nfree);
    }
    for (f = F_AB0_A_B; f < F_NFLAW; f++) {
        if (!rejected[f]) {
            fprintf(stderr, "st03 St03_step_area_2_scene_select: the flawed model \"%s\" was never rejected\n", FLAW_NAME[f]);
        }
        FT_CHECK(rejected[f] > 0);
    }

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    uninstall();
}
