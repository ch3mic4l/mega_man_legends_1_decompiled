/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, flag numbers, state numbers and masks derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80100BF8` of the st03 overlay (src/ovl/st03/text.c; the C symbol of the PC build is st03__func_80100BF8; m7-card-t9zx): the state
 * handler of stage 3's title-style controller (a switch on the state byte at +4: 0 picks the next screen from the scene-flag queries, 2 and 3 wait for a flag, 4 saves the
 * first slot of the actor table D_800C4C6C across a scene change and 5 frees the record the slot names).
 *
 * **Callees.** The scene-flag query func_8001DA58 (ft_hook_func_8001DA58), func_80053A08, func_8001DA8C and func_8001DCD0 (the generic hook ft_gen_hook), func_80031824 (its own
 * hook) and the asm routine func_80103CC4 of the overlay (a strong definition here: the stub is weak) are **recording doubles** (test doubles of pc_functest, not the production
 * functions; the hooks are NULL outside this test). A double logs one record at entry: the kind, both arguments (a pointer as the RAM offset it points to) and a snapshot of the state
 * the function's stores depend on (the scene record D_800C4C48 up to +0x2F, which holds the slot D_800C4C6C, D_8011536C, the controller's state byte and the player's life). The flag
 * query answers a case's scripted value (any nonzero pattern is true). **Everything else runs for real, in the C run and in the model**: func_8001DDE4 (the scene change: it clears the
 * 16 words of the record from +0x24, the slot D_800C4C6C among them), the overlay's func_80103AB0 (queues and spawns the entry's objects through func_8001EAE8 and func_8001E968 and
 * the four pool allocators), func_80103BA0 (runs the queued objects' handlers through the R4 table: two private callbacks log the call) and func_8002FE74. Their effects are in the
 * image, so a wrong call, argument or order shows in the final RAM image or in a snapshot of the next logged call.
 *
 * **Fixtures.** The 24 entries of the table D_80116578 each queue one object (sometimes two) whose spawn record names the object's slot (the record's first byte equals the entry number,
 * so D_8011536C tells which entry func_80103AB0 ran: bit 31 - entry), a class byte (a valid pool class, rarely an invalid one: the spawn then fails and the slot's own word is used) and a
 * byte that the actor keeps (+2), which tells the entry as well. The four pools' in-use words always have at least two free slots (the state 0 branch of D_80116754 spawns after
 * func_80103AB0 and needs a free slot). The slot table D_800C4C6C and the records of D_8011CB30 hold valid RAM addresses, the handler tables behind the scratchpad words 0x58 and 0x60
 * are filled with the two callbacks' addresses. The controller sits at an unrelated address (placement 0), with its state byte on the first byte of the scene record (placement 1)
 * or on D_800C4C4C (placement 2): the stores of the scene change and the controller's own state store then overlap, which tells their order.
 *
 * **Expectation.** `model()` is the asm of func_80100BF8 step by step in its order (func_80100BF8.s of the matching build's split) on a copy of the start image, with its
 * registers: the state byte is loaded once for the dispatch; **the state store sits in the delay slot of the call in the branch of flags 1 and 2 (before func_8001DDE4)**; the
 * slot D_800C4C6C is loaded before the scene change of state 4 and stored back after it, and loaded for the test and the argument of the free in state 5. It calls the doubles through
 * the same record function and the real callees directly, so the call log (count, order, arguments, snapshots) and the final 2 MiB image and scratchpad must equal the C run's.
 *
 * Independent of the model, `literal rows` state the expected call list, the controller's state byte, the scene record bytes the scene change writes, D_800C4C4C and D_8011536C by
 * literal numbers, and for the rows without a spawn that the rest of the image is unchanged. Flawed models (a wrong argument in a branch, a wrong next state, a query missing or
 * asked twice, the scene change before the state store, the scene-state byte before the scene change, the queue run missing or after func_80103AB0, the slot not stored back, the
 * free always, never or on the wrong byte, the wrong argument of the scene change, a flag tested as 16 bits, a stray RAM store and a stray scratchpad store) run on the same cases and
 * **must each be rejected** at least once; the unflawed model never is. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"
#include "stgspawn.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st03__func_80100BF8(TitleCtl *c);
void st03__func_80103AB0(s32 arg0);
void st03__func_80103BA0(void);
void func_8001DDE4(s32 mode);

#define O_CTL 0x001A8000u    /* placement 0 of the controller */
#define O_SCN 0x000C4C48u    /* D_800C4C48, the scene record (byte 0 is the placement 1 state byte) */
#define O_C4C4C 0x000C4C4Cu  /* D_800C4C4C: SCENE_STATE_BYTE, the placement 2 state byte */
#define O_SLOT 0x000C4C6Cu   /* D_800C4C6C, slot 0 of the actor table (32 words) */
#define O_LIFE 0x000B521Eu   /* the player's life (PL_WORK + 0x6E) */
#define O_ENT 0x00116578u    /* D_80116578: 8-byte entries {count, record address} */
#define O_BITS 0x0011536Cu   /* D_8011536C: the queued objects (bit 31 - n: D_8011CB30[n]) */
#define O_QREC 0x0011CB30u   /* D_8011CB30: the queued objects' records */
#define O_P754 0x00116754u   /* D_80116754: the spawn record state 0's branch of flag 0xC spawns from */
#define TAB(a) (0x001A0000u + (a) * 0x80u)   /* the spawn records of entry a (20 bytes each; the second at +20) */
#define SREC(i) (0x001B0000u + (i) * 0x100u) /* what slot i of the actor table holds when no spawn replaced it */
#define HREC(i) (0x001C0000u + (i) * 0x40u)  /* the records of D_8011CB30 */
#define T0 0x001D1000u /* the class 0x60 handler table (256 words), the scratchpad word 0x60 */
#define T1 0x001D1400u /* the class 0x20 table of tables, the scratchpad word 0x58 */
#define T2 0x001D1800u /* the second level of the class 0x20 handlers */
#define CB_A (PS1_KSEG0_BASE | 0x12340U)
#define CB_B (PS1_KSEG0_BASE | 0x12380U)
#define NENT 0x18u
#define QBIT(n) ((1u << 31) >> (n)) /* the bit D_8011536C gets for the queued object n */

/* the flags the function asks, in a case's bit order */
static const u32 FL[12] = {6, 0x17, 1, 2, 0x1A, 0xC, 0x22, 0x45, 0xE, 0xD, 4, 0x604};
enum { B_6, B_17, B_1, B_2, B_1A, B_C, B_22, B_45, B_E, B_D, B_4, B_604 };
#define FB(b) (1u << (b))

enum { K_Q = 1, K_53A08, K_DA8C, K_DCD0, K_FREE, K_CC4, K_CBA, K_CBB, K_N };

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
    u32 bits;   /* D_8011536C at the start */
    int single; /* every entry queues one object */
    u32 seed;
} Case;

enum {
    F_NONE, F_AB0_A_B, F_AB0_6D_7, F_AB0_6E_7, F_NO_Q4, F_ST_17_3, F_DDE4_FIRST, F_SCN_FIRST, F_DDE4_ARG, F_NO_BA0, F_BA0_LATE, F_NO_CC4, F_CC4_COND, F_OBJ_KEEP, F_SLOT_LOST,
    F_FREE_ALWAYS, F_FREE_NEVER, F_DA8C_ARG, F_DDE4_61, F_Q_HALF, F_ST_2_STORE, F_NO_Q22, F_DCD0_ARG, F_STRAY_RAM, F_STRAY_SCR, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {
    "none", "func_80103AB0(0xB) for flag 0x1A", "func_80103AB0(7) for flag 4", "func_80103AB0(7) for the default", "flag 4 not asked", "state 3 after flag 0x17",
    "scene change before the state store", "scene-state byte before the scene change", "scene change 9", "queue run missing", "queue run after func_80103AB0", "func_80103CC4 missing",
    "func_80103CC4 when flag 0x45 is set", "object flag kept", "slot not stored back", "free always", "free never", "func_8001DA8C(0x47)", "scene change 0x62 in state 5",
    "flag tested as 16 bits", "state 2 stored with flag 0x604", "flag 0x22 not asked", "func_8001DCD0(0x605)", "stray RAM store", "stray scratchpad store"};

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
        memcpy(c->st + 0x30, ps1ram + O_BITS, 4);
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
    default: FT_CHECK(0 && "a callee this test does not expect"); break;
    }
    return 0;
}

/* the asm routine func_80103CC4 of the overlay: the weak stub of the closure is replaced by this one (a call outside the test aborts like the stub) */
void st03__func_80103CC4(s32 arg0);
void st03__func_80103CC4(s32 arg0) {
    if (!active) {
        fprintf(stderr, "st03__func_80103CC4 called outside its test\n");
        abort();
    }
    call(K_CC4, (u32)arg0, 0);
}

static void cb_a(ObjHdr *o) { call(K_CBA, hoff(o), 0); }
static void cb_b(ObjHdr *o) { call(K_CBB, hoff(o), 0); }
static ObjCall *const cb_a_fn = cb_a;
static ObjCall *const cb_b_fn = cb_b;
static const Ps1FnEntry r4_e[] = {{CB_A, (void (*)(void))cb_a_fn}, {CB_B, (void (*)(void))cb_b_fn}};
static const char *const r4_n[] = {"cb_a", "cb_b"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 2, NULL, 0};

static void install(void) {
    ft_hook_func_8001DA58 = h_q;
    ft_hook_func_80031824 = h_free;
    ft_gen_hook = h_gen;
    pc_r4_install(&r4_t);
    active = 1;
}
static void uninstall(void) {
    active = 0;
    ft_hook_func_8001DA58 = NULL;
    ft_hook_func_80031824 = NULL;
    ft_gen_hook = NULL;
    pc_r4_install(NULL);
}

/* func_80100BF8.s: the asm in its order, registers named as the asm names them; the callees that run for real are called directly */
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
                st03__func_80103BA0();
            }
            st03__func_80103AB0(flaw == F_AB0_A_B ? 0xB : 0xA);
            if (flaw == F_BA0_LATE) {
                st03__func_80103BA0();
            }
            st(0xFF);
        }
    } else if (v1 == 0) {
        if (q(6)) {
            st03__func_80103AB0(0x10);
            st(0xFF);
        } else if (q(0x17)) {
            st03__func_80103AB0(0xC);
            st(flaw == F_ST_17_3 ? 3 : 2);
        } else if (q(1) && q(2)) {
            if (flaw == F_DDE4_FIRST) {
                func_8001DDE4(8);
                st(2);
            } else if (flaw == F_SCN_FIRST) {
                st(2);
                ps1ram[O_C4C4C] = 3;
                func_8001DDE4(8);
                return_stub = 1;
            } else {
                st(2); /* the delay slot of the call */
                func_8001DDE4(flaw == F_DDE4_ARG ? 9 : 8);
            }
            if (!return_stub) {
                ps1ram[O_C4C4C] = 3;
            }
        } else if (q(0x1A)) {
            st03__func_80103AB0(flaw == F_AB0_A_B ? 0xB : 0xA);
            st(0xFF);
        } else if (q(0xC)) {
            st03__func_80103AB0(9);
            if (flaw == F_NO_Q22 || q(0x22)) {
                if (q(0x45) == (flaw == F_CC4_COND)) {
                    if (flaw != F_NO_CC4) {
                        call(K_CC4, 0, 0);
                    }
                    obj = func_8001EAE8(ps1ram + O_P754);
                    if (flaw != F_OBJ_KEEP) {
                        obj[6] &= 0xDF; /* PS1-layout */
                    }
                }
            }
            st(0xFF);
        } else if (q(0xE)) {
            st03__func_80103AB0(8);
            st(0xFF);
        } else {
            if (q(0xD)) {
                st03__func_80103AB0(7);
            } else if (flaw == F_NO_Q4 ? 0 : q(4)) {
                st03__func_80103AB0(flaw == F_AB0_6D_7 ? 7 : 6);
            } else {
                st03__func_80103AB0(flaw == F_AB0_6E_7 ? 7 : 6);
            }
            call(K_DA8C, 0x60A, 0);
            st(0xFF);
        }
    } else if (v1 == 2) {
        if (q(6)) {
            st(0xFF);
        } else if (q(0x604)) {
            call(K_DCD0, flaw == F_DCD0_ARG ? 0x605 : 0x604, 0);
            func_8001DDE4(8);
            ps1ram[O_C4C4C] = 4;
            if (flaw == F_ST_2_STORE) {
                st(0xFF);
            }
        }
    } else if (v1 == 4) {
        s0 = rd32(O_SLOT);
        func_8001DDE4(0x60);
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
            func_8001DDE4(flaw == F_DDE4_61 ? 0x62 : 0x61);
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
    u32 a, i, ctl = k->place == 0 ? O_CTL : k->place == 1 ? O_SCN - 4u : O_C4C4C - 4u;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0, PS1_SCRATCH_SIZE);
    rng_state = k->seed | 1u;
    fill_random(0x001A0000, 0x2000);
    fill_random(0x001B0000, 0x2000);
    fill_random(0x001C0000, 0x800);
    for (a = 0; a < NENT; a++) {
        u32 cnt = (!k->single && rng() % 4u == 0) ? 2u : 1u, r;

        wr32(O_ENT + 8u * a, cnt);
        wr32(O_ENT + 8u * a + 4u, kseg(TAB(a)));
        for (r = 0; r < cnt; r++) {
            u32 o = TAB(a) + 20u * r;

            ps1ram[o] = (u8)(r == 0 ? a : (a + 0x10u) & 0x1Fu);
            ps1ram[o + 3] = (rng() % 8u == 0) ? (u8)rng() | 1u : CLASSES[rng() % 4u]; /* an odd byte is not a pool class */
        }
    }
    ps1ram[O_P754] = (u8)(rng() % 0x20u);
    ps1ram[O_P754 + 3] = CLASSES[rng() % 4u];
    for (i = 0; i < 32; i++) {
        wr32(O_SLOT + 4u * i, kseg(SREC(i)));
        wr32(O_QREC + 4u * i, kseg(HREC(i)));
    }
    ps1ram[SREC(0)] = k->slotb;
    wr32(O_BITS, k->bits);
    wr32(0x000987E8, poolw(16)); /* func_80031418's pool: 16 slots */
    wr32(0x00098B20, poolw(4));  /* func_80031498's: 4 */
    wr32(0x000987CC, poolw(32)); /* func_80031518's: 32 */
    wr32(0x000989CC, poolw(32)); /* func_80031734's: 32 */
    for (i = 0; i < 256; i++) {
        wr32(T0 + 4u * i, CB_A);
        wr32(T1 + 4u * i, PS1_KSEG0_BASE | T2);
        wr32(T2 + 4u * i, CB_B);
    }
    *(u32 *)(g_scratch + 0x58) = PS1_KSEG0_BASE | T1;
    *(u32 *)(g_scratch + 0x60) = PS1_KSEG0_BASE | T0;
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
static int nstate[6], nspawn, nhandler, nfree, nplace[3];

static void run_c(const Case *k) {
    build_image(k);
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);
    cur = k;
    memset(&c_log, 0, sizeof(c_log));
    curlog = &c_log;
    install();
    st03__func_80100BF8((TitleCtl *)(ps1ram + cur_ctl));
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
    if (rd32(O_BITS) != k->bits) {
        nspawn++;
    }
    for (first = 0; first < c_log.n && first < MAXCALL; first++) {
        nhandler += c_log.c[first].kind == K_CBA || c_log.c[first].kind == K_CBB;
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
                fprintf(stderr, "st03 func_80100BF8: %s: call log differs at call %u (C %u calls, model %u): C kind %u a 0x%X b 0x%X, model kind %u a 0x%X b 0x%X\n", k->name, first, c_log.n,
                        m_log.n, first < MAXCALL ? c_log.c[first].kind : 0, first < MAXCALL ? c_log.c[first].a : 0, first < MAXCALL ? c_log.c[first].b : 0,
                        first < MAXCALL ? m_log.c[first].kind : 0, first < MAXCALL ? m_log.c[first].a : 0, first < MAXCALL ? m_log.c[first].b : 0);
            }
            if (!ok_ram) {
                u32 i;

                for (i = 0; i < PS1_RAM_SIZE; i++) {
                    if (c_ram[i] != ps1ram[i]) {
                        fprintf(stderr, "st03 func_80100BF8: %s: ps1ram differs at 0x%X: C 0x%02X, model 0x%02X\n", k->name, i, c_ram[i], ps1ram[i]);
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
    Exp e[10];
    u8 st;         /* the controller's state byte after the call */
    int scn;       /* the scene change ran: byte 0 is 1, byte 1 is `mode`, D_800C4C4C is `c4c` */
    u8 mode, c4c;
    u32 bits;      /* D_8011536C after the call */
    int pure;      /* no spawn: the image outside the controller's byte and the scene record is unchanged */
} Row;

static const Row ROWS[] = {
    /* state 0 */
    {{"flag 6", 0, FB(B_6), 1, 0, 100, 0, 0, 1, 11}, 1, {{K_Q, 6, 0}}, 0xFF, 0, 0, 0, QBIT(0x10), 0},
    {{"flag 0x17", 0, FB(B_17), 0x10000, 0, 100, 0, 0, 1, 12}, 2, {{K_Q, 6, 0}, {K_Q, 0x17, 0}}, 2, 0, 0, 0, QBIT(0xC), 0},
    {{"flags 1, 2", 0, FB(B_1) | FB(B_2), (1u << 31), 0, 100, 0, 0, 1, 13}, 4, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 2, 0}}, 2, 1, 8, 3, 0, 1},
    {{"flags 1, 2, life < 0", 0, FB(B_1) | FB(B_2), 1, 0, -1, 0, 0, 1, 14}, 4, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 2, 0}}, 2, 0, 0, 3, 0, 1},
    {{"flag 1 alone, then 0x1A", 0, FB(B_1) | FB(B_1A), 1, 0, 100, 0, 0, 1, 15}, 5, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 2, 0}, {K_Q, 0x1A, 0}}, 0xFF, 0, 0, 0, QBIT(0xA), 0},
    {{"flag 0xC alone", 0, FB(B_C), 1, 0, 100, 0, 0, 1, 16}, 6, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 0x1A, 0}, {K_Q, 0xC, 0}, {K_Q, 0x22, 0}}, 0xFF, 0, 0, 0, QBIT(9), 0},
    {{"flags 0xC, 0x22, 0x45", 0, FB(B_C) | FB(B_22) | FB(B_45), 1, 0, 100, 0, 0, 1, 17}, 7, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 0x1A, 0}, {K_Q, 0xC, 0}, {K_Q, 0x22, 0}, {K_Q, 0x45, 0}}, 0xFF, 0, 0, 0, QBIT(9), 0},
    {{"flags 0xC, 0x22", 0, FB(B_C) | FB(B_22), 1, 0, 100, 0, 0, 1, 18}, 8, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 0x1A, 0}, {K_Q, 0xC, 0}, {K_Q, 0x22, 0}, {K_Q, 0x45, 0}, {K_CC4, 0, 0}}, 0xFF, 0, 0, 0, QBIT(9), 0},
    {{"flag 0xE", 0, FB(B_E), 1, 0, 100, 0, 0, 1, 19}, 6, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 0x1A, 0}, {K_Q, 0xC, 0}, {K_Q, 0xE, 0}}, 0xFF, 0, 0, 0, QBIT(8), 0},
    {{"flag 0xD", 0, FB(B_D), 1, 0, 100, 0, 0, 1, 20}, 8, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 0x1A, 0}, {K_Q, 0xC, 0}, {K_Q, 0xE, 0}, {K_Q, 0xD, 0}, {K_DA8C, 0x60A, 0}}, 0xFF, 0, 0, 0, QBIT(7), 0},
    {{"flag 4", 0, FB(B_4), 1, 0, 100, 0, 0, 1, 21}, 9, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 0x1A, 0}, {K_Q, 0xC, 0}, {K_Q, 0xE, 0}, {K_Q, 0xD, 0}, {K_Q, 4, 0}, {K_DA8C, 0x60A, 0}}, 0xFF, 0, 0, 0, QBIT(6), 0},
    {{"no flag", 0, 0, 1, 0, 100, 0, 0, 1, 22}, 9, {{K_Q, 6, 0}, {K_Q, 0x17, 0}, {K_Q, 1, 0}, {K_Q, 0x1A, 0}, {K_Q, 0xC, 0}, {K_Q, 0xE, 0}, {K_Q, 0xD, 0}, {K_Q, 4, 0}, {K_DA8C, 0x60A, 0}}, 0xFF, 0, 0, 0, QBIT(6), 0},
    /* state 2 */
    {{"state 2, flag 6", 2, FB(B_6) | FB(B_604), 1, 0, 100, 0, 0, 1, 31}, 1, {{K_Q, 6, 0}}, 0xFF, 0, 0, 0, 0, 1},
    {{"state 2, flag 0x604", 2, FB(B_604), 1, 0, 100, 0, 0, 1, 32}, 3, {{K_Q, 6, 0}, {K_Q, 0x604, 0}, {K_DCD0, 0x604, 0}}, 2, 1, 8, 4, 0, 1},
    {{"state 2, no flag", 2, 0, 1, 0, 100, 0, 0, 1, 33}, 2, {{K_Q, 6, 0}, {K_Q, 0x604, 0}}, 2, 0, 0, 0, 0, 1},
    /* state 3: the queued object (class 0x60 or 0x20 by the case's records) runs its handler before func_80103AB0 replaces the queue */
    {{"state 3, flag 0x1A", 3, FB(B_1A), 1, 0, 100, 0, 0, 1, 41}, 2, {{K_Q, 0x1A, 0}, {K_53A08, 0, 0x67}}, 0xFF, 0, 0, 0, QBIT(0xA), 0},
    {{"state 3, no flag", 3, 0, 1, 0, 100, 0, 0, 1, 42}, 1, {{K_Q, 0x1A, 0}}, 3, 0, 0, 0, 0, 1},
    /* state 4 */
    {{"state 4", 4, 0, 1, 0, 100, 0, 0, 1, 51}, 0, {{0, 0, 0}}, 5, 1, 0x60, 0, 0, 1},
    {{"state 4, life < 0", 4, 0, 1, 0, -5, 0, 0, 1, 52}, 0, {{0, 0, 0}}, 5, 0, 0, 0, 0, 1},
    /* state 5 */
    {{"state 5, flag, byte 0", 5, FB(B_45), 1, 0, 100, 0, 0, 1, 61}, 2, {{K_Q, 0x45, 0}, {K_DA8C, 0x46, 0}}, 0xFF, 1, 0x61, 0, 0, 1},
    {{"state 5, flag, byte 0x80", 5, FB(B_45), 0x10000, 0, 100, 0x80, 0, 1, 62}, 3, {{K_Q, 0x45, 0}, {K_FREE, SREC(0), 0}, {K_DA8C, 0x46, 0}}, 0xFF, 1, 0x61, 0, 0, 1},
    {{"state 5, no flag", 5, 0, 1, 0, 100, 7, 0, 1, 63}, 1, {{K_Q, 0x45, 0}}, 5, 0, 0, 0, 0, 1},
    /* other states do nothing */
    {{"state 1", 1, 0xFFF, 1, 0, 100, 1, 0, 1, 71}, 0, {{0, 0, 0}}, 1, 0, 0, 0, 0, 1},
    {{"state 0xFF", 0xFF, 0xFFF, 1, 0, 100, 1, 0, 1, 72}, 0, {{0, 0, 0}}, 0xFF, 0, 0, 0, 0, 1},
    {{"state 6", 6, 0xFFF, 1, 0, 100, 1, 0, 1, 73}, 0, {{0, 0, 0}}, 6, 0, 0, 0, 0, 1},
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
        fprintf(stderr, "st03 func_80100BF8: row %s: %u calls, expected %u\n", k->name, c_log.n, r->n);
    }
    FT_CHECK(c_log.n == r->n);
    for (i = 0; i < r->n && i < c_log.n; i++) {
        if (c_log.c[i].kind != r->e[i].kind || c_log.c[i].a != r->e[i].a || c_log.c[i].b != r->e[i].b) {
            fprintf(stderr, "st03 func_80100BF8: row %s: call %u is kind %u a 0x%X b 0x%X, expected kind %u a 0x%X b 0x%X\n", k->name, i, c_log.c[i].kind, c_log.c[i].a, c_log.c[i].b,
                    r->e[i].kind, r->e[i].a, r->e[i].b);
        }
        FT_CHECK(c_log.c[i].kind == r->e[i].kind && c_log.c[i].a == r->e[i].a && c_log.c[i].b == r->e[i].b);
    }
    if (c_ram[ctl + 4] != r->st) {
        fprintf(stderr, "st03 func_80100BF8: row %s: state byte 0x%02X, expected 0x%02X\n", k->name, c_ram[ctl + 4], r->st);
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
    if (r->bits != 0 || k->state == 0 || k->state == 3) {
        u32 b;

        memcpy(&b, c_ram + O_BITS, 4);
        if (b != r->bits) {
            fprintf(stderr, "st03 func_80100BF8: row %s: D_8011536C 0x%08X, expected 0x%08X\n", k->name, b, r->bits);
        }
        FT_CHECK(b == r->bits);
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
                fprintf(stderr, "st03 func_80100BF8: row %s: byte 0x%X changed (0x%02X to 0x%02X)\n", k->name, i, init_ram[i], c_ram[i]);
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
    k->bits = (rng() % 3u == 0) ? 0u : (rng() & rng());
    k->single = (int)(rng() & 1u);
    k->seed = 0x9E3779B9u * (i + 1u);
}

void functest_st03_func_80100BF8(void) {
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
                g.bits = (STS[sti] == 3 && (fl & 1u) == 0) ? QBIT((fl % 7u)) : 0;
                g.single = (int)(fl & 1u);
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
    FT_CHECK(nspawn > 1000); /* func_80103AB0 queued objects in many cases */
    FT_CHECK(nhandler > 30); /* the handlers of state 3's queue ran (class 0x20 and 0x60) */
    FT_CHECK(nfree > 50);
    FT_CHECK(nplace[0] > 0 && nplace[1] > 0 && nplace[2] > 0);
    if (getenv("FT_VERBOSE")) {
        fprintf(stderr, "st03 func_80100BF8: %d cases (states 0/2/3/4/5: %d/%d/%d/%d/%d; %d queued, %d handler calls, %d frees)\n", ncases, nstate[0], nstate[2], nstate[3], nstate[4], nstate[5],
                nspawn, nhandler, nfree);
    }
    for (f = F_AB0_A_B; f < F_NFLAW; f++) {
        if (!rejected[f]) {
            fprintf(stderr, "st03 func_80100BF8: the flawed model \"%s\" was never rejected\n", FLAW_NAME[f]);
        }
        FT_CHECK(rejected[f] > 0);
    }

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    uninstall();
}
