/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, flag bits and expected bytes derived by hand. */
/* Equivalence test of `Actor_action_step` (MATCHING since m7-lane6gap1) (src/main/actor_actions.c): the per-frame step of an actor record (stage rung of
 * `build/pc/fncov/default.json`). The asm is read from Actor_action_step.s of the matching build's split. R is the record at a fixed address in `ps1ram`:
 *
 *   - R+0x2C..0x43 = R+0x14..0x2B (8 bytes, then 4 words) and R+0x5C..0x63 = R+0x54..0x5B; then loaded together: R+0xAC, halfword R+0x6E, R+0x74, R+0xBD,
 *     R+0x76 and stored R+0xAD, R+0xB2, R+0x75, R+0x77, R+0xBD (bit 3 cleared); Map_probe_trigger_part(R+0x14) (the collision probe, real);
 *   - a nonzero answer: R+9 = 0xA, R+0xA = 0, R+0xB = the low byte; a zero answer with the 24 bits at R+8..0xA (bytes 9, 0xA) equal to 0xA00: R+0xA = 1;
 *   - R+0x449 (signed byte) zero: R+0x110 (signed) zero: R+6 |= 3 then Player_hit_react(R) (asm); positive: R+0x111 is decremented and stored; negative result:
 *     R+0x71 = 0, R+0x110 = 0, R+6 |= 3; else bit 1 of the new value set: R+6 &= 0xFD, clear: R+6 |= 3; R+0x110 negative: R+6 |= 3; R+0x449 nonzero: R+6 |= 3;
 *   - the word R+0x188 = 0, then R+0x174 (signed) & 0xC0: 0x80 Weapon_dispatch_normal(R), another nonzero value Weapon_dispatch_special(R) (both are stand-ins of the test: asm stubs until m7-userpath23 / m7-userpath29);
 *   - unless R+0xBD (signed) has bit 7: the word Actor_action_first_handlers[R+9] called with R, then (R+9 loaded again) Actor_action_second_handlers[R+9] called with R;
 *   - Contact_move_actor(R) (the position update, real); with R+0x74 (signed) = 1 and the result's bit 0x2000 and R+9 in 7..8 and R+0xA below 4: Actor_anim_request(R, 0x15,
 *     0, 1), R+0xA = 4, halfwords R+0x46 and R+0x4E = 0; last Hit_queue_target(R) (the list, real).
 *
 * The two handler tables in dispatch order (Actor_action_first_handlers, then Actor_action_second_handlers, 21 entries each). Of the 42 words, the before table's entries 5, 7, 8
 * (the same function), 9, 10, 12 and 15..20 are production C (Actor_action_first_nop_5, Actor_action_choose_jump_followup, Actor_action_first_nop_9, Actor_action_first_nop_10, Actor_action_first_nop_12, Actor_action_first_nop_15.. Actor_action_first_nop_20);
 * the other 9 of the before table (0..4, 6, 11, 13, 14) and ALL 21 of the after table are still asm and are not run by the PC build. Two table modes:
 *   PRODUCTION (the rows and random cases marked `prod`, and half of the random cases): the 42 words hold the game's own addresses; the production C handlers run for real,
 *     Actor_action_choose_jump_followup (entries 7 and 8) included; each asm handler's address is bound to a labelled stand-in (`st_N`, the table `st_addr`) that only logs "x<index>" (before
 *     table) or "y<index>" (after table), with no effect on the record: THE EFFECTS OF THE 30 ASM HANDLERS ARE NOT COVERED, only which entry the table read selected.
 *     The three helpers Actor_action_choose_jump_followup calls (Actor_try_ledge_step, Actor_try_steered_leap, Actor_try_weapon_request, and behind the last Weapon_dispatch_attack_request, Weapon_apply_attack_selection, Weapon_select_normal_attack_animation, Weapon_select_special_attack_animation,
 *     Actor_test_pool_room, Actor_anim_request) are production C, run for real: the PRODUCTION rows of action 7 and 8 pin their effects through Actor_action_choose_jump_followup with complete literal
 *     images (Actor_try_steered_leap's two answers 1 and its 0; Actor_try_weapon_request's four accepts and refusals, the +0x174 / +0x178 / +0x104 stores of Weapon_apply_attack_selection behind them, the gate of
 *     Actor_test_pool_room through Actor_effect_limits[0] and the zero row of Weapon_attack_rows; each helper's reach shown by a byte it alone changes), and the random cases of these two actions
 *     (a vector block for Actor_try_ledge_step behind R+0x78, the fields Actor_try_weapon_request reads biased) compare the model and the C over the whole chain. NOT COVERED here: Actor_try_ledge_step's
 *     success path (its wall scene: the rows use its two early answers 0, +0x74 = 0 and the halfword +0x46 not above 0; the random cases never reach it, counted: 0; its own test
 *     src/pc/functest/Actor_try_ledge_step.c pins it), so an Actor_action_choose_jump_followup that skipped Actor_try_ledge_step or ignored its answer 1 is not caught by this test.
 *   RECORDER (the older rows, labelled `supplemental dispatch coverage`): all 42 words point at two pairs of recorders of the test (even / odd action), the before one
 *     logs its R+9 and, when R+0x5F0 has bit 0, sets R+9 to R+0x5F1 % 21, so the second table read, which loads R+9 again, takes a different entry. This covers the
 *     dispatch (the byte read twice, the entry by the byte) with changing actions that no production handler provides; it replaces production handlers by test code and says
 *     nothing about them.
 * The two direct callees (Weapon_dispatch_special, Weapon_dispatch_normal, C since m7-userpath29 / m7-userpath23: the test replaces both by effect-less stand-ins through `ld --wrap` hooks, as the asm stubs were; Player_hit_react is production C since m7-userpath2, see run_case) are stand-ins, which the test reaches in a child
 * process with MML_PC_MISSING=log (they print their name once on stderr and return): the child's stderr file must name exactly those the rows have reached so far, in
 * the row where each is first reached (the stubs have no effect to compare, so the effects of these two callees are not covered here: Weapon_dispatch_special and Weapon_dispatch_normal have their own code; their calls are only seen as a set).
 *
 * Two independent expectations: (1) the literal rows `fixtures`: a record built by hand, the expected bytes = the copies (by construction) plus per-row
 * patches, the handler log as text, the stub names reached, the queue; scenes: empty (the probe and the position update do nothing), one that makes the probe
 * answer 4 (a box with the part flag 0x4000 around the point), and the floor-raise one of Contact_move_actor's rows (result 0x2006); (2) `model()`, the asm's code
 * above with its registers over the record's bytes, calling the same real chain (the production handlers of the table in the mode); for every row the model must equal the
 * literal image, and the C too, on the whole record (0x600 bytes), the scratchpad window 0x30..0x13F (`lit_scratch`: the initial window plus the stores the asm chain
 * makes for the row's scene, derived from the callees' descriptions: the point copy at S+0xC0 and the destination at S+0xC8, S+0xF6 the mode byte, S+0x100..0x117 and the
 * differences S+0xD8..0xDD zero, the cell list at S+0x118 of the scene's one tile, S+0x124..0x12F cleared, the trimmed box and marker of the probe's hit, the clamped y at
 * S+0xC2 and its difference at S+0xD2 of the floor scene; every other byte as it was), the list buffer (every byte) and the logs. A collateral-store control applies one stray
 * store to both results of every row (record, scratchpad window, list buffer); the literal image must reject it. Random records and scenes (seeded) with coverage asserts. Run in a child process
 * (its checks are its own; the parent checks its exit status and the stub text). Hand mutations of the C that this test fails are listed in the commit. */
#include "functest.h"
#include "fullimg.h"
#include "trigscene.h"
#include "wraps.h"

#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "r4.h"

#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

void Actor_action_step(u8 *rec);
s32 Map_probe_trigger_part(SVECTOR *pos);
s32 Contact_move_actor(u8 *rec);
void Actor_anim_request(void *, u8, s16, u8);
void Hit_queue_target(u8 *rec);
s32 Map_clip_box(s16 *box, s32 unused_type);
s32 Map_clip_wall_right_top(s16 *box, s32 type);
s32 Map_clip_wall_left_top(s16 *box, s32 type);
void Actor_action_first_nop_5(void);
void Actor_action_choose_jump_followup(u8 *rec);
void Actor_action_first_nop_9(void);
void Actor_action_first_nop_10(void);
void Actor_action_first_nop_12(void);
void Actor_action_first_nop_15(void);
void Actor_action_first_nop_16(void);
void Actor_action_first_nop_17(void);
void Actor_action_first_nop_18(void);
void Actor_action_first_nop_19(void);
void Actor_action_first_nop_20(void);
extern u32 Actor_action_second_handlers[21];
extern u32 Actor_action_first_handlers[21];
extern u32 Hit_target_queue_tail[1];

#define REC 0x00124000u
#define T_ROWS 0x00089A88u /* Weapon_attack_rows in ps1ram: the 12-byte rows Actor_try_weapon_request reads (first byte) by the signed bytes R+0x170 / R+0x171 */
#define T_GATE 0x000899E0u /* Actor_effect_limits (first byte): Actor_test_pool_room's limit for the mode 0 */
#define T_CNT 0x0009856Cu  /* Actor_effect_counts_by_class in ps1ram: the 16 per-class counters Actor_test_pool_room zeroes and counts into */
#define T_POOL 0x000BFB20u /* Pool_child_effect_records: the 16-slot actor pool (0x10C bytes a slot; flag byte +0 bit 0 = live, class byte +2 minus 0x80) */
#define T_MODE 0x000B5320u /* D_800B5320: the current mode (signed byte) */
#define T_SEL 0x000B56A7u  /* Player_effect_limit_rows: the selector bytes, mode * 8 (Player_mode6_effect_limit_row for the mode 6) */
#define CNT_LO (T_CNT - 0x20u) /* the counter window of the snapshots: the 16 counters and 0x20 bytes either side (a negative class writes in front of them) */
#define CNT_LEN 0x50u
#define VEC 0x00127000u    /* a vector block of six halfwords for Actor_try_ledge_step (R+0x78 holds its PS1 address) */
#define REC_LEN 0x600u
#define QBUF 0x00126000u
#define QLEN 0x40u
#define SP_LO 0x30u
#define SP_LEN 0x110u
#define F5224 0x000B5224u
#define ORG 62

#define S_EMPTY 0
#define S_HIT 1
#define S_FLOOR 2

typedef void RecFn(u8 *rec);

/* the game's own handler addresses, by action byte (the words of Actor_action_first_handlers and Actor_action_second_handlers in the EXE: code addresses only) */
static const u32 prod_before[21] = {PS1_KSEG0_BASE + 0x03F5D8u, PS1_KSEG0_BASE + 0x03F7F0u, PS1_KSEG0_BASE + 0x03F97Cu, PS1_KSEG0_BASE + 0x03FDA8u, PS1_KSEG0_BASE + 0x03FE1Cu, PS1_KSEG0_BASE + 0x03FFA8u, PS1_KSEG0_BASE + 0x03FFB0u, PS1_KSEG0_BASE + 0x0400B8u, PS1_KSEG0_BASE + 0x0400B8u, PS1_KSEG0_BASE + 0x040130u, PS1_KSEG0_BASE + 0x040138u,
                                    PS1_KSEG0_BASE + 0x040140u, PS1_KSEG0_BASE + 0x040170u, PS1_KSEG0_BASE + 0x040178u, PS1_KSEG0_BASE + 0x040224u, PS1_KSEG0_BASE + 0x040294u, PS1_KSEG0_BASE + 0x04029Cu, PS1_KSEG0_BASE + 0x0402A4u, PS1_KSEG0_BASE + 0x0402ACu, PS1_KSEG0_BASE + 0x0402B4u, PS1_KSEG0_BASE + 0x0402BCu};
static const u32 prod_after[21] = {PS1_KSEG0_BASE + 0x03CB20u, PS1_KSEG0_BASE + 0x03CBF8u, PS1_KSEG0_BASE + 0x03CD4Cu, PS1_KSEG0_BASE + 0x03D1E0u, PS1_KSEG0_BASE + 0x03D6DCu, PS1_KSEG0_BASE + 0x03D7D4u, PS1_KSEG0_BASE + 0x03D960u, PS1_KSEG0_BASE + 0x03DA34u, PS1_KSEG0_BASE + 0x03DC5Cu, PS1_KSEG0_BASE + 0x03E224u, PS1_KSEG0_BASE + 0x03E4A8u,
                                   PS1_KSEG0_BASE + 0x03E6B0u, PS1_KSEG0_BASE + 0x03E860u, PS1_KSEG0_BASE + 0x03EB08u, PS1_KSEG0_BASE + 0x03EEC0u, PS1_KSEG0_BASE + 0x03F288u, PS1_KSEG0_BASE + 0x03F3E8u, PS1_KSEG0_BASE + 0x03F498u, PS1_KSEG0_BASE + 0x03F4E8u, PS1_KSEG0_BASE + 0x03F538u, PS1_KSEG0_BASE + 0x03F588u};
/* the production C functions among the before table's entries (NULL: still asm, bound to a stand-in); the whole after table is asm */
static void (*const before_c[21])(void) = {NULL, NULL, NULL, NULL, NULL, Actor_action_first_nop_5, NULL, (void (*)(void))Actor_action_choose_jump_followup, (void (*)(void))Actor_action_choose_jump_followup, Actor_action_first_nop_9,
                                           Actor_action_first_nop_10, NULL, Actor_action_first_nop_12, NULL, NULL, Actor_action_first_nop_15, Actor_action_first_nop_16, Actor_action_first_nop_17, Actor_action_first_nop_18, Actor_action_first_nop_19,
                                           Actor_action_first_nop_20};
static const char *const before_c_name[21] = {NULL, NULL, NULL, NULL, NULL, "Actor_action_first_nop_5", NULL, "Actor_action_choose_jump_followup", "Actor_action_choose_jump_followup", "Actor_action_first_nop_9", "Actor_action_first_nop_10", NULL,
                                              "Actor_action_first_nop_12", NULL, NULL, "Actor_action_first_nop_15", "Actor_action_first_nop_16", "Actor_action_first_nop_17", "Actor_action_first_nop_18", "Actor_action_first_nop_19", "Actor_action_first_nop_20"};

/* The labelled stand-ins of the asm handlers (id 0..8: the before table's entries that are asm, in index order; id 9..29: the after table's 21): only a log line, "x<i>"
 * or "y<i>" (the table and its index), no effect on the record. Each id is a function of its own so that the address the table read selected shows in the log. */
static void h_before(u8 *rec);
static void h_after(u8 *rec);
static void h_before_odd(u8 *rec);
static void h_after_odd(u8 *rec);
static void st_log(int id);
#define ST_LIST(X) X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7) X(8) X(9) X(10) X(11) X(12) X(13) X(14) X(15) X(16) X(17) X(18) X(19) X(20) X(21) X(22) X(23) X(24) X(25) X(26) X(27) X(28) X(29)
#define ST_DEF(n)                      \
    static void st_##n(u8 *rec) {      \
        (void)rec;                     \
        st_log(n);                     \
    }
#define ST_REF(n) (void (*)(void))st_##n,
ST_LIST(ST_DEF)
static void (*const st_fn[30])(void) = {ST_LIST(ST_REF)};
#define N_ST 30

#define HB_ADDR (PS1_KSEG0_BASE + 0x1F0000u)
#define HA_ADDR (PS1_KSEG0_BASE + 0x1F0010u)
#define HBO_ADDR (PS1_KSEG0_BASE + 0x1F0020u)
#define HAO_ADDR (PS1_KSEG0_BASE + 0x1F0030u)

/* the R4 table, built at run time (sorted by address, no repeats): the three box tests, the four recorders, the production C handlers, the 30 stand-ins */
typedef struct {
    u32 addr;
    void (*fn)(void);
    const char *name;
} R4Src;
static Ps1FnEntry r4_e[48];
static const char *r4_n[48];
static char st_name[N_ST][12];
static Ps1FnTable r4_t;

static void r4_build(void) {
    static R4Src src[48];
    int n = 0, i, j, id = 0;

    src[n++] = (R4Src){PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))Map_clip_box, "Map_clip_box"};
    src[n++] = (R4Src){PS1_KSEG0_BASE + 0x4E490u, (void (*)(void))Map_clip_wall_right_top, "Map_clip_wall_right_top"};
    src[n++] = (R4Src){PS1_KSEG0_BASE + 0x4E750u, (void (*)(void))Map_clip_wall_left_top, "Map_clip_wall_left_top"};
    src[n++] = (R4Src){HB_ADDR, (void (*)(void))h_before, "h_before"};
    src[n++] = (R4Src){HA_ADDR, (void (*)(void))h_after, "h_after"};
    src[n++] = (R4Src){HBO_ADDR, (void (*)(void))h_before_odd, "h_before_odd"};
    src[n++] = (R4Src){HAO_ADDR, (void (*)(void))h_after_odd, "h_after_odd"};
    for (i = 0; i < 21; i++) {
        if (before_c[i] != NULL) {
            if (i > 0 && prod_before[i] == prod_before[i - 1])
                continue; /* entries 7 and 8 are one function */
            src[n++] = (R4Src){prod_before[i], before_c[i], before_c_name[i]};
        } else {
            snprintf(st_name[id], sizeof(st_name[id]), "st_x%d", i);
            src[n++] = (R4Src){prod_before[i], st_fn[id], st_name[id]};
            id++;
        }
    }
    for (i = 0; i < 21; i++) {
        snprintf(st_name[id], sizeof(st_name[id]), "st_y%d", i);
        src[n++] = (R4Src){prod_after[i], st_fn[id], st_name[id]};
        id++;
    }
    for (i = 1; i < n; i++) { /* insertion sort by address */
        R4Src t = src[i];

        for (j = i - 1; j >= 0 && src[j].addr > t.addr; j--)
            src[j + 1] = src[j];
        src[j + 1] = t;
    }
    for (i = 0; i < n; i++) {
        r4_e[i].addr = src[i].addr;
        r4_e[i].fn = src[i].fn;
        r4_n[i] = src[i].name;
    }
    r4_t = (Ps1FnTable){r4_e, r4_n, (u32)n, NULL, 0};
}

typedef struct {
    u8 kind, val;
} LogEnt;
static LogEnt hlog[64];
static int hlog_n;

static void hb(u8 *rec, u8 kind) {
    if (hlog_n < 64) {
        hlog[hlog_n].kind = kind;
        hlog[hlog_n++].val = rec[9]; /* PS1-layout */
    }
    if (rec[0x5F0] & 1) { /* PS1-layout */
        rec[9] = (u8)(rec[0x5F1] % 21); /* PS1-layout */
    }
    rec[0x5F2] = rec[9]; /* PS1-layout */
}
static void ha(u8 *rec, u8 kind) {
    if (hlog_n < 64) {
        hlog[hlog_n].kind = kind;
        hlog[hlog_n++].val = rec[9]; /* PS1-layout */
    }
}
static const unsigned char before_asm_idx[9] = {0, 1, 2, 3, 4, 6, 11, 13, 14};
static void st_log(int id) {
    if (hlog_n < 64) {
        hlog[hlog_n].kind = id < 9 ? 'x' : 'y';
        hlog[hlog_n++].val = id < 9 ? before_asm_idx[id] : (u8)(id - 9);
    }
}
/* the tables hold one handler for the even actions and another for the odd ones: the log tells which entry the second read took */
static void h_before(u8 *rec) {
    hb(rec, 'B');
}
static void h_before_odd(u8 *rec) {
    hb(rec, 'D');
}
static void h_after(u8 *rec) {
    ha(rec, 'A');
}
static void h_after_odd(u8 *rec) {
    ha(rec, 'C');
}

static void set_table(TsScene *s) {
    s->table[0] = PS1_FN_ADDR(Map_clip_box);
    s->table[1] = PS1_FN_ADDR(Map_clip_box);
    s->table[2] = PS1_FN_ADDR(Map_clip_wall_right_top);
    s->table[3] = PS1_FN_ADDR(Map_clip_wall_left_top);
    s->table[4] = PS1_KSEG0_BASE + 0x4EA10u;
    s->table[5] = PS1_KSEG0_BASE + 0x4ECD0u;
    s->table[6] = PS1_KSEG0_BASE + 0x4EF90u;
    s->table[7] = PS1_KSEG0_BASE + 0x4F150u;
}

static u32 rng_state = 0x3C88Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static s32 rnd(s32 lo, s32 hi) {
    return lo + (s32)(rng() % (u32)(hi - lo + 1));
}
static u32 rd32(const u8 *p) {
    u32 v;

    memcpy(&v, p, 4);
    return v;
}
static u32 rd16u(const u8 *p) {
    u16 v;

    memcpy(&v, p, 2);
    return v;
}
static void wr16(u8 *p, u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}
static void wr32(u8 *p, u32 off, u32 v) {
    memcpy(p + off, &v, 4);
}

/* diagnostics go to the parent's stderr (the child's own stderr is the stub-text file) */
static int diag_fd = 2;
static int child_fail;
static void diag(const char *fmt, ...) {
    char buf[400];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    (void)!write(diag_fd, buf, strlen(buf));
}
#define CHK(cond)                                                                                                                                              \
    do {                                                                                                                                                       \
        if (!(cond)) {                                                                                                                                         \
            child_fail++;                                                                                                                                      \
            diag("Actor_action_step: check failed: %s (line %d)\n", #cond, __LINE__);                                                                              \
        }                                                                                                                                                      \
    } while (0)

#define CALL_4174C 1u
#define CALL_426F8 2u
#define CALL_42734 4u
#define CALL_DIRECT (CALL_4174C | CALL_426F8 | CALL_42734)
/* Player_hit_react is C now (m7-userpath2): the model still notes its call, but only the two asm callees are stubs the child's log can show. */
#define CALL_STUBS (CALL_426F8 | CALL_42734)

typedef struct {
    unsigned calls; /* the stub calls the model made */
    int reread, skipped, snd, queued, hit, phase1, cd_pos, cd_neg, cd_set, cd_clr, cd_zero;
} Stat;

/* the asm, instruction by instruction, with its registers; the real callees are called, the three stubs are noted */
static void model(u8 *r, Stat *st) {
    u32 v0, v1, a0, a1, a2, a3, t;
    u32 w[4], pair[2];

    memcpy(&pair[0], r + 0x14, 4); /* PS1-layout */ /* lwl/lwr of the 8 bytes: both halves are loaded before the stores */
    memcpy(&pair[1], r + 0x18, 4); /* PS1-layout */
    memcpy(w, r + 0x1C, 16); /* PS1-layout */
    memcpy(r + 0x2C, pair, 8); /* PS1-layout */
    memcpy(r + 0x34, w, 16); /* PS1-layout */
    memcpy(&pair[0], r + 0x54, 4); /* PS1-layout */
    memcpy(&pair[1], r + 0x58, 4); /* PS1-layout */
    memcpy(r + 0x5C, pair, 8); /* PS1-layout */
    v1 = r[0xAC]; /* PS1-layout */
    a1 = rd16u(r + 0x6E); /* PS1-layout */
    a2 = r[0x74]; /* PS1-layout */
    v0 = r[0xBD]; /* PS1-layout */
    a3 = r[0x76]; /* PS1-layout */
    v0 &= 0xF7u;
    r[0xAD] = (u8)v1; /* PS1-layout */
    wr16(r, 0xB2, a1);
    r[0x75] = (u8)a2; /* PS1-layout */
    r[0x77] = (u8)a3; /* PS1-layout */
    r[0xBD] = (u8)v0; /* PS1-layout */ /* the delay slot of the call */
    v0 = (u32)Map_probe_trigger_part((SVECTOR *)(r + 0x14)); /* PS1-layout */
    a0 = v0;
    if (a0 != 0) {
        r[9] = 0xA; /* PS1-layout */
        r[0xA] = 0; /* PS1-layout */
        r[0xB] = (u8)a0; /* PS1-layout */
        st->hit++;
    } else {
        v1 = rd32(r + 8) & 0xFFFF00u; /* PS1-layout */
        if (v1 == 0xA00u) {
            r[0xA] = 1; /* PS1-layout */
            st->phase1++;
        }
    }
    v0 = (u32)(s32)(s8)r[0x449]; /* PS1-layout */
    if (v0 == 0) {
        v0 = (u32)(s32)(s8)r[0x110]; /* PS1-layout */
        if (v0 == 0) {
            v0 = r[6]; /* PS1-layout */
            v0 |= 3;
            r[6] = (u8)v0; /* PS1-layout */
            st->calls |= CALL_4174C;
            st->cd_zero++;
            goto after_flag;
        }
        if ((s32)v0 <= 0) {
            st->cd_neg++;
            goto set_bits;
        }
        v0 = r[0x111]; /* PS1-layout */
        v1 = v0 - 1;
        v0 = v1 << 24;
        r[0x111] = (u8)v1; /* PS1-layout */
        if ((s32)v0 >= 0) {
            v0 = v1 & 2;
            if (v0 == 0) {
                st->cd_set++;
                goto set_bits;
            }
            v0 = r[6]; /* PS1-layout */
            v0 &= 0xFDu;
            st->cd_clr++;
            r[6] = (u8)v0; /* PS1-layout */
            goto after_flag;
        }
        v0 = r[6]; /* PS1-layout */
        r[0x71] = 0; /* PS1-layout */
        r[0x110] = 0; /* PS1-layout */
        st->cd_pos++;
        goto set_bits_loaded;
    }
set_bits:
    v0 = r[6]; /* PS1-layout */
set_bits_loaded:
    v0 |= 3;
    r[6] = (u8)v0; /* PS1-layout */
after_flag:
    v0 = (u32)(s32)(s8)r[0x174]; /* PS1-layout */
    v1 = v0 & 0xC0u;
    wr32(r, 0x188, 0);
    if (v1 != 0) {
        if (v1 != 0x80u) {
            st->calls |= CALL_426F8;
        } else {
            st->calls |= CALL_42734;
        }
    }
    v0 = (u32)(s32)(s8)r[0xBD]; /* PS1-layout */
    if ((v0 & 0x80u) == 0) {
        v0 = r[9]; /* PS1-layout */
        t = Actor_action_first_handlers[v0]; /* the table index is the byte, the entry a PS1 address */
        PS1_FN(RecFn, t)(r);
        v0 = r[9]; /* PS1-layout */
        t = Actor_action_second_handlers[v0];
        PS1_FN(RecFn, t)(r);
    } else {
        st->skipped++;
    }
    a0 = (u32)Contact_move_actor(r);
    v1 = (u32)(s32)(s8)r[0x74]; /* PS1-layout */
    if (v1 == 1 && (a0 & 0x2000u) != 0) {
        v0 = r[9] - 7u; /* PS1-layout */
        if (v0 < 2u) {
            v0 = r[0xA]; /* PS1-layout */
            if (v0 < 4u) {
                Actor_anim_request(r, 0x15, 0, 1);
                r[0xA] = 4; /* PS1-layout */
                wr16(r, 0x46, 0);
                wr16(r, 0x4E, 0);
                st->snd++;
            }
        }
    }
    Hit_queue_target(r);
}

/* what the runs leave: the record, the scratchpad window, the list pointer and buffer, the handler log */
typedef struct {
    u8 rec[REC_LEN];
    u8 sp[SP_LEN];
    u8 cnt[CNT_LEN]; /* the counter window around Actor_effect_counts_by_class */
    u32 qptr;
    u8 qbuf[QLEN];
    LogEnt log[64];
    int log_n;
} Snap;

static void take(Snap *s) {
    memcpy(s->rec, ps1ram + REC, REC_LEN);
    memcpy(s->sp, g_scratch + SP_LO, SP_LEN);
    memcpy(s->cnt, ps1ram + CNT_LO, CNT_LEN);
    s->qptr = Hit_target_queue_tail[0];
    memcpy(s->qbuf, ps1ram + QBUF, QLEN);
    memcpy(s->log, hlog, sizeof(hlog));
    s->log_n = hlog_n;
}
static void put(const Snap *s) {
    memcpy(ps1ram + REC, s->rec, REC_LEN);
    memcpy(g_scratch + SP_LO, s->sp, SP_LEN);
    memcpy(ps1ram + CNT_LO, s->cnt, CNT_LEN);
    Hit_target_queue_tail[0] = s->qptr;
    memcpy(ps1ram + QBUF, s->qbuf, QLEN);
    hlog_n = 0;
}

static const char *diff_snap(const Snap *a, const Snap *b) {
    static char buf[96];
    u32 k;

    for (k = 0; k < REC_LEN; k++)
        if (a->rec[k] != b->rec[k]) {
            snprintf(buf, sizeof(buf), "record +0x%X (0x%02X vs 0x%02X)", k, a->rec[k], b->rec[k]);
            return buf;
        }
    for (k = 0; k < SP_LEN; k++)
        if (a->sp[k] != b->sp[k]) {
            snprintf(buf, sizeof(buf), "scratchpad 0x%X (0x%02X vs 0x%02X)", SP_LO + k, a->sp[k], b->sp[k]);
            return buf;
        }
    for (k = 0; k < CNT_LEN; k++)
        if (a->cnt[k] != b->cnt[k]) {
            snprintf(buf, sizeof(buf), "counter window 0x%X (0x%02X vs 0x%02X)", CNT_LO + k, a->cnt[k], b->cnt[k]);
            return buf;
        }
    if (a->qptr != b->qptr)
        return "list pointer";
    if (memcmp(a->qbuf, b->qbuf, QLEN) != 0)
        return "list buffer";
    if (a->log_n != b->log_n || memcmp(a->log, b->log, (size_t)a->log_n * sizeof(LogEnt)) != 0)
        return "handler log";
    return NULL;
}

static void fmt_log(const Snap *s, char *out, size_t n) {
    int i;
    size_t o = 0;

    out[0] = 0; /* PS1-layout */
    for (i = 0; i < s->log_n && o + 8 < n; i++)
        o += (size_t)snprintf(out + o, n - o, "%s%c%u", i ? " " : "", s->log[i].kind, s->log[i].val);
}

/* the file of the child's stderr: the stubs' lines */
static int err_fd = -1;
static char *stub_text(void) {
    static char buf[2048];
    ssize_t n = pread(err_fd, buf, sizeof(buf) - 1, 0);

    buf[n > 0 ? n : 0] = 0;
    return buf;
}
static unsigned stub_mask(void) {
    const char *t = stub_text();

    return (strstr(t, "Weapon_dispatch_special") != NULL ? CALL_426F8 : 0u) |
           (strstr(t, "Weapon_dispatch_normal") != NULL ? CALL_42734 : 0u);
}
static unsigned seen_calls; /* the union of what the model called so far (the three direct stubs) */

static void scene_write(int kind) {
    static TsScene s;

    memset(&s, 0, sizeof(s));
    s.orgx = ORG;
    s.orgz = ORG;
    if (kind == S_HIT) {
        TsRec *q = &s.rec[1];
        TsBox *b = &q->l8.box[0];

        s.tile[17] = 1;
        q->hi = 0x80;
        q->l8.nbox = 1;
        b->x0 = (u16)-5;
        b->x1 = 5;
        b->z0 = (u16)-5;
        b->z1 = 5;
        b->cnt = 1;
        b->part[0].y0 = (u16)-5;
        b->part[0].y1 = 5;
        b->part[0].type = 0x0D;
        b->part[0].param = 0xC000; /* the probe's flag 0x4000, and bit 15: the position update skips the part (R+1 >= 0x10) */
    } else if (kind == S_FLOOR) {
        s.tile[34] = (s16)0xC100;
    }
    set_table(&s);
    ts_write(&s);
}

typedef struct {
    u32 off, size, val;
} Patch;

typedef struct {
    const char *name;
    int scene;
    Patch init[18];  /* on a zero record */
    Patch expect[10]; /* on top of the copies */
    const char *log; /* the handler log, "B<R+9> A<R+9>" */
    unsigned calls;  /* the stubs that this row reaches (all of the row, by name) */
    int queued;
    u8 gate;  /* Actor_effect_limits[0]: Actor_test_pool_room's limit for the mode 0 (selector 0): 1 makes it answer 1 with no live slot, 0 makes it answer 0 */
    u8 cnt0;  /* the row reaches Actor_test_pool_room: the 16 stale counters at Actor_effect_counts_by_class are zeroed (and the live slots counted into counter 0) */
    u8 live;  /* live slots of the class 0x80 (counted into counter 0) the row's pool holds, first slots first */
    int prod; /* 1: the production tables (labelled stand-ins for the asm handlers); 0: the recorders (supplemental dispatch coverage) */
} Fx;

#define Z {0, 0, 0}
#define B1 {1, 1, 0x40}
static const Fx fixtures[] = {
    /* the first rows: each stub is first reached in a row of its own, and no other stub is */
    {.name = "copies (R+0x2C.., R+0x5C.., R+0xAD, R+0xB2, R+0x75, R+0x77), handlers skipped by R+0xBD bit 7, the first stub", .scene = S_EMPTY,
     .init = {B1, {0x14, 2, 0x0102}, {0x16, 2, 0x0304}, {0x18, 2, 0x0506}, {0x1A, 2, 0x0708}, {0x1C, 4, 0x11223344}, {0x20, 4, 0x55667788}, {0x24, 4, 0x99AABBCC}, {0x28, 4, 0xDDEEFF00}, {0xBD, 1, 0xFF}, {0x54, 4, 0xA1A2A3A4}, {0x58, 4, 0xB1B2B3B4}, {0xAC, 1, 0x5C}, {0x6E, 2, 0x6E6F}, {0x74, 1, 0x74}, {0x76, 1, 0x76}},
     .expect = {{6, 1, 3}, Z}, .log = "", .calls = CALL_4174C},
    {.name = "R+0x449 set, R+0x174 = 0x40: Weapon_dispatch_special", .scene = S_EMPTY, .init = {B1, {0x449, 1, 1}, {0x174, 1, 0x40}, {0xBD, 1, 0x80}, {0x188, 4, 0xDEADBEEF}},
     .expect = {{6, 1, 3}, {0xBD, 1, 0x80}, Z}, .log = "", .calls = CALL_4174C | CALL_426F8},
    {.name = "R+0x174 = 0x80: Weapon_dispatch_normal", .scene = S_EMPTY, .init = {B1, {0x449, 1, 1}, {0x174, 1, 0x80}, {0xBD, 1, 0x80}},
     .expect = {{6, 1, 3}, {0xBD, 1, 0x80}, Z}, .log = "", .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "R+0x174 = 0xC0 (not 0x80): Weapon_dispatch_special again, no stub of the countdown", .scene = S_EMPTY, .init = {B1, {0x449, 1, 1}, {0x174, 1, 0xC0}, {0xBD, 1, 0x80}},
     .expect = {{6, 1, 3}, {0xBD, 1, 0x80}, Z}, .log = "", .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "R+0x174 = 0x3F: neither", .scene = S_EMPTY, .init = {B1, {0x449, 1, 1}, {0x174, 1, 0x3F}, {0xBD, 1, 0x80}}, .expect = {{6, 1, 3}, {0xBD, 1, 0x80}, Z}, .log = "",
     .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "handlers of action 0: before 0, after 0", .scene = S_EMPTY, .init = {B1}, .expect = {{6, 1, 3}, Z}, .log = "B0 A0", .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "handlers of action 20 (the last table entry)", .scene = S_EMPTY, .init = {B1, {9, 1, 20}}, .expect = {{6, 1, 3}, {9, 1, 20}, {0x5F2, 1, 20}, Z}, .log = "B20 A20",
     .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "the second table read sees the first handler's change of R+9 (2 -> 5)", .scene = S_EMPTY, .init = {B1, {9, 1, 2}, {0x5F0, 1, 1}, {0x5F1, 1, 26}},
     .expect = {{6, 1, 3}, {9, 1, 5}, {0x5F2, 1, 5}, Z}, .log = "B2 C5", .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "probe answers 4: action 0xA, phase 0, R+0xB = 4 (R+9 was 3, R+0xA 9)", .scene = S_HIT, .init = {{1, 1, 0x20}, {9, 1, 3}, {0xA, 1, 9}},
     .expect = {{6, 1, 3}, {9, 1, 0xA}, {0xA, 1, 0}, {0xB, 1, 4}, {0x5F2, 1, 0xA}, Z}, .log = "B10 A10", .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "no answer, R+9 = 0xA, R+0xA = 0: phase 1 (R+8 = 0x77 low byte ignored)", .scene = S_EMPTY, .init = {B1, {8, 1, 0x77}, {9, 1, 0xA}, {0xA, 1, 0}},
     .expect = {{6, 1, 3}, {0xA, 1, 1}, {0x5F2, 1, 0xA}, Z}, .log = "B10 A10", .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "no answer, R+9 = 0xA, R+0xA = 2: unchanged", .scene = S_EMPTY, .init = {B1, {9, 1, 0xA}, {0xA, 1, 2}}, .expect = {{6, 1, 3}, {0x5F2, 1, 0xA}, Z}, .log = "B10 A10",
     .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "no answer, R+9 = 9, R+0xA = 0: unchanged", .scene = S_EMPTY, .init = {B1, {9, 1, 9}}, .expect = {{6, 1, 3}, {0x5F2, 1, 9}, Z}, .log = "D9 C9",
     .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    /* the countdown: R+0x449 zero, R+0x110 nonzero (no Player_hit_react) */
    {.name = "countdown R+0x110 = 3, R+0x111 = 5: new value 4, bit 1 clear: R+6 |= 3", .scene = S_EMPTY, .init = {B1, {0x110, 1, 3}, {0x111, 1, 5}}, .expect = {{6, 1, 3}, {0x111, 1, 4}, Z},
     .log = "B0 A0", .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "countdown, new value 3 (bit 1 set): R+6 &= 0xFD, no |3", .scene = S_EMPTY, .init = {B1, {6, 1, 0xFF}, {0x110, 1, 3}, {0x111, 1, 4}},
     .expect = {{6, 1, 0xFD}, {0x111, 1, 3}, Z}, .log = "B0 A0", .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "countdown, R+0x111 = 0: wraps to 0xFF (negative): R+0x71 = 0, R+0x110 = 0, R+6 |= 3", .scene = S_EMPTY, .init = {B1, {0x71, 1, 0x55}, {0x110, 1, 3}, {0x111, 1, 0}},
     .expect = {{6, 1, 3}, {0x71, 1, 0}, {0x110, 1, 0}, {0x111, 1, 0xFF}, Z}, .log = "B0 A0", .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "countdown, R+0x111 = 0x81 -> 0x80: negative as a byte too", .scene = S_EMPTY, .init = {B1, {0x71, 1, 0x55}, {0x110, 1, 1}, {0x111, 1, 0x81}},
     .expect = {{6, 1, 3}, {0x71, 1, 0}, {0x110, 1, 0}, {0x111, 1, 0x80}, Z}, .log = "B0 A0", .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "R+0x110 negative: R+6 |= 3, R+0x111 untouched", .scene = S_EMPTY, .init = {B1, {0x110, 1, 0xFF}, {0x111, 1, 9}}, .expect = {{6, 1, 3}, Z}, .log = "B0 A0",
     .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "R+0x449 negative: R+6 |= 3 and the countdown is not looked at", .scene = S_EMPTY, .init = {B1, {0x449, 1, 0x80}, {0x110, 1, 3}, {0x111, 1, 5}},
     .expect = {{6, 1, 3}, Z}, .log = "B0 A0", .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    /* the sound: the floor raise of Contact_move_actor (y -0x400 -> 0xFC81), mode R+0x74 = 1, action 7 or 8, phase below 4 */
    {.name = "sound: R+9 = 7, R+0xA = 3, result 0x2006: Actor_anim_request(0x15), phase 4, R+0x46 and R+0x4E cleared", .scene = S_FLOOR,
     .init = {B1, {0x16, 2, 0xFC00}, {0x74, 1, 1}, {9, 1, 7}, {0xA, 1, 3}, {0x46, 2, 0x1111}, {0x4E, 2, 0x2222}},
     .expect = {{6, 1, 3}, {0x16, 2, 0xFC81}, {0x20, 4, 0xFC810000u}, {0xAC, 1, 0x15}, {0xAD, 1, 0xFF}, {0xA, 1, 4}, {0x5F2, 1, 7}, {0x46, 2, 0}, {0x4E, 2, 0}}, .log = "D7 C7",
     .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "sound, R+9 = 8", .scene = S_FLOOR, .init = {B1, {0x16, 2, 0xFC00}, {0x74, 1, 1}, {9, 1, 8}, {0xA, 1, 0}, {0x46, 2, 0x1111}, {0x4E, 2, 0x2222}},
     .expect = {{6, 1, 3}, {0x16, 2, 0xFC81}, {0x20, 4, 0xFC810000u}, {0xAC, 1, 0x15}, {0xAD, 1, 0xFF}, {0xA, 1, 4}, {0x5F2, 1, 8}, {0x46, 2, 0}, {0x4E, 2, 0}}, .log = "B8 A8",
     .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "no sound with R+9 = 6", .scene = S_FLOOR, .init = {B1, {0x16, 2, 0xFC00}, {0x74, 1, 1}, {9, 1, 6}, {0xA, 1, 3}, {0x46, 2, 0x1111}},
     .expect = {{6, 1, 3}, {0x16, 2, 0xFC81}, {0x20, 4, 0xFC810000u}, {0x5F2, 1, 6}, Z}, .log = "B6 A6", .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "no sound with R+9 = 9", .scene = S_FLOOR, .init = {B1, {0x16, 2, 0xFC00}, {0x74, 1, 1}, {9, 1, 9}, {0xA, 1, 3}},
     .expect = {{6, 1, 3}, {0x16, 2, 0xFC81}, {0x20, 4, 0xFC810000u}, {0x5F2, 1, 9}, Z}, .log = "D9 C9", .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "no sound with R+0xA = 4", .scene = S_FLOOR, .init = {B1, {0x16, 2, 0xFC00}, {0x74, 1, 1}, {9, 1, 7}, {0xA, 1, 4}},
     .expect = {{6, 1, 3}, {0x16, 2, 0xFC81}, {0x20, 4, 0xFC810000u}, {0x5F2, 1, 7}, Z}, .log = "D7 C7", .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    {.name = "no sound with R+0x74 = 3 (the mode byte takes F6 = 3 and is not 1)", .scene = S_FLOOR, .init = {B1, {0x16, 2, 0xFC00}, {0x74, 1, 3}, {9, 1, 7}, {0xA, 1, 3}},
     .expect = {{6, 1, 3}, {0x16, 2, 0xFC81}, {0x20, 4, 0xFC810000u}, {0x5F2, 1, 7}, Z}, .log = "D7 C7", .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    /* the list: Hit_queue_target */
    {.name = "R+0 = 1: the record is queued (buffer word = its address, pointer + 4), R+0x7C cleared", .scene = S_EMPTY, .init = {B1, {0, 1, 1}, {0x7C, 2, 0x1234}},
     .expect = {{6, 1, 3}, Z}, .log = "B0 A0", .calls = CALL_4174C | CALL_426F8 | CALL_42734, .queued = 1},
    {.name = "R+0 = 2 queued, R+0 = 0xFC not", .scene = S_EMPTY, .init = {B1, {0, 1, 2}}, .expect = {{6, 1, 3}, Z}, .log = "B0 A0", .calls = CALL_4174C | CALL_426F8 | CALL_42734, .queued = 1},
    {.name = "R+0 = 0xFC: not queued, R+0x7C cleared", .scene = S_EMPTY, .init = {B1, {0, 1, 0xFC}, {0x7C, 2, 0x4321}}, .expect = {{6, 1, 3}, Z}, .log = "B0 A0",
     .calls = CALL_4174C | CALL_426F8 | CALL_42734},
    /* PRODUCTION tables (`prod`): the game's own 42 handler addresses; the before table's C entries (5, 7, 8, 9, 10, 12, 15..20) run for real, the asm handlers are labelled
     * stand-ins that log "x<i>" (before) / "y<i>" (after) and do nothing */
    {.name = "PRODUCTION action 0: both handlers asm (stand-ins x0, y0)", .prod = 1, .scene = S_EMPTY, .init = {B1}, .expect = {{6, 1, 3}, Z}, .log = "x0 y0", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 5: the before handler is the production Actor_action_first_nop_5 (empty), the after one asm (y5)", .prod = 1, .scene = S_EMPTY, .init = {B1, {9, 1, 5}},
     .expect = {{6, 1, 3}, Z}, .log = "y5", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 6: Actor_action_choose_after_side_step (x6 y6)", .prod = 1, .scene = S_EMPTY, .init = {B1, {9, 1, 6}}, .expect = {{6, 1, 3}, Z}, .log = "x6 y6", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 9: Actor_action_first_nop_9 (C), y9", .prod = 1, .scene = S_EMPTY, .init = {B1, {9, 1, 9}}, .expect = {{6, 1, 3}, Z}, .log = "y9", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 11: phase 2 attempts a sideways leap (x11 y11)", .prod = 1, .scene = S_EMPTY, .init = {B1, {9, 1, 11}}, .expect = {{6, 1, 3}, Z}, .log = "x11 y11", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 14: Actor_action_check_aim_exit is asm (x14 y14)", .prod = 1, .scene = S_EMPTY, .init = {B1, {9, 1, 14}}, .expect = {{6, 1, 3}, Z}, .log = "x14 y14", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 20: Actor_action_first_nop_20 (C), y20", .prod = 1, .scene = S_EMPTY, .init = {B1, {9, 1, 20}}, .expect = {{6, 1, 3}, Z}, .log = "y20", .calls = CALL_DIRECT},
    /* Actor_action_choose_jump_followup (entries 7 and 8) through its three helpers, all production C now (Actor_try_ledge_step, Actor_try_steered_leap, Actor_try_weapon_request, the last through the real Weapon_dispatch_attack_request /
     * Weapon_apply_attack_selection / Actor_test_pool_room): each row's expected bytes are derived by hand from the asm (the helpers' own tests pin the details). The tables: Weapon_attack_rows's row 0 first byte
     * is 1 (so s3 = s4 = 1 for the +0x170 / +0x171 bytes 0 and Weapon_dispatch_attack_request gets a nonzero third argument; row 1 is 0, a refusal), Actor_effect_limits[0] = the row's `gate` (1: Actor_test_pool_room
     * answers 1 for the mode 0 with empty slots, 0: it answers 0). R+0x176 starts as 0x55 in most rows: Actor_try_weapon_request clears it whenever it is reached, so the byte shows whether it
     * ran. The request argument of Actor_action_choose_jump_followup's call is the constant 2, so Weapon_dispatch_attack_request only ever sees request 2. Not run: Actor_try_ledge_step's success path (a wall scene; its own
     * test pins it), so its two early answers 0 are the only ones used here. */
    {.name = "PRODUCTION action 7: +0x74 = 1 and +0x46 negative: Actor_try_ledge_step answers 0; +0x112 = 2 skips Actor_try_weapon_request (+0x176 stays)", .prod = 1, .scene = S_EMPTY,
     .init = {B1, {9, 1, 7}, {0x74, 1, 1}, {0x46, 2, 0x8000}, {0x112, 1, 2}, {0x176, 1, 0x55}}, .expect = {{6, 1, 3}, Z}, .log = "y7", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 7: +0x74 = 0 (Actor_try_ledge_step answers 0 at once), +0xA = 0: Actor_try_steered_leap not consulted, Actor_try_weapon_request runs and clears +0x176", .prod = 1, .scene = S_EMPTY,
     .init = {B1, {9, 1, 7}, {0x176, 1, 0x55}}, .expect = {{6, 1, 3}, {0x176, 1, 0}, Z}, .log = "y7", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 7: +0x74 = 1, +0x46 = 0: Actor_try_ledge_step answers 0, Actor_try_weapon_request runs", .prod = 1, .scene = S_EMPTY,
     .init = {B1, {9, 1, 7}, {0x74, 1, 1}, {0x176, 1, 0x55}}, .expect = {{6, 1, 3}, {0x176, 1, 0}, Z}, .log = "y7", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 8: +0x74 = 0, +0xA = 1: Actor_try_steered_leap answers 1 (a = b = m = 0: +9 = 9, +0xA = 0), Actor_try_weapon_request skipped; the after table reads 9", .prod = 1, .scene = S_EMPTY,
     .init = {B1, {9, 1, 8}, {0xA, 1, 1}, {0x176, 1, 0x55}}, .expect = {{6, 1, 3}, {9, 1, 9}, {0xA, 2, 0}, Z}, .log = "y9", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 8: Actor_try_steered_leap's second answer (a = 1, b = 4, +0x11C = 6: m = 4 = b): +9 = 9, +0xA = 0x100", .prod = 1, .scene = S_EMPTY,
     .init = {B1, {9, 1, 8}, {0xA, 1, 1}, {0x128, 2, 1}, {0x12A, 2, 4}, {0x11C, 2, 6}, {0x176, 1, 0x55}}, .expect = {{6, 1, 3}, {9, 1, 9}, {0xA, 2, 0x100}, Z}, .log = "y9", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 8: Actor_try_steered_leap answers 0 (a = 1, b = 2, +0x11C = 4: m = 0): +9 kept, Actor_try_weapon_request runs (+0x176 & 3 = 1, +0x4FA not above 0: only the clear)", .prod = 1,
     .scene = S_EMPTY, .init = {B1, {9, 1, 8}, {0xA, 1, 1}, {0x128, 2, 1}, {0x12A, 2, 2}, {0x11C, 2, 4}, {0x176, 1, 0x55}}, .expect = {{6, 1, 3}, {0x176, 1, 0}, Z}, .log = "y8", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 8: Actor_try_steered_leap answers 0 and +0x112 = 2: Actor_try_weapon_request skipped (+0x176 stays)", .prod = 1, .scene = S_EMPTY,
     .init = {B1, {9, 1, 8}, {0xA, 1, 1}, {0x128, 2, 1}, {0x12A, 2, 2}, {0x11C, 2, 4}, {0x112, 1, 2}, {0x176, 1, 0x55}}, .expect = {{6, 1, 3}, Z}, .log = "y8", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 7 through Actor_try_weapon_request (a): +0x177 = 1, +0x13A & +0x11C, +0x175 = 5, Weapon_dispatch_attack_request(R, 0, 2, 1) -> Weapon_apply_attack_selection(R, 0): +0x174 = 0x86; accept", .prod = 1,
     .scene = S_EMPTY, .init = {B1, {9, 1, 7}, {0x177, 1, 1}, {0x13A, 2, 0x10}, {0x11C, 2, 0x10}, {0x175, 1, 5}, {0x176, 1, 0x57}, {0x178, 2, 0x1234}},
     .expect = {{6, 1, 3}, {0x174, 1, 0x86}, {0x178, 2, 1}, {0x177, 1, 0}, {0x176, 1, 0}, Z}, .log = "y7", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 7 through Actor_try_weapon_request (b): +0x177 = 2, +0x13C & +0x11C, +0x175 = 3, Actor_test_pool_room answers 1, Weapon_apply_attack_selection(R, 2): +0x174 = 0x45; accept", .prod = 1,
     .scene = S_EMPTY, .gate = 1, .cnt0 = 1, .init = {B1, {9, 1, 7}, {0x177, 1, 2}, {0x13C, 2, 0x20}, {0x11C, 2, 0x20}, {0x175, 1, 3}, {0x176, 1, 0x55}, {0x178, 2, 0x1234}},
     .expect = {{6, 1, 3}, {0x174, 1, 0x45}, {0x178, 2, 1}, {0x177, 1, 0}, {0x176, 1, 0}, Z}, .log = "y7", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 7 through Actor_try_weapon_request (b), two live slots of the class 0x80 and the limit 3: counter 0 = 2 < 3, Actor_test_pool_room answers 1: accept (+0x174 = 0x45)", .prod = 1,
     .scene = S_EMPTY, .gate = 3, .cnt0 = 1, .live = 2, .init = {B1, {9, 1, 7}, {0x177, 1, 2}, {0x13C, 2, 0x20}, {0x11C, 2, 0x20}, {0x175, 1, 3}, {0x176, 1, 0x55}, {0x178, 2, 0x1234}},
     .expect = {{6, 1, 3}, {0x174, 1, 0x45}, {0x178, 2, 1}, {0x177, 1, 0}, {0x176, 1, 0}, Z}, .log = "y7", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 7 through Actor_try_weapon_request (b), two live slots and the limit 2: counter 0 = 2 is not below 2, Actor_test_pool_room answers 0: no accept, only +0x176 cleared (the (d) test fails the same way)", .prod = 1,
     .scene = S_EMPTY, .gate = 2, .cnt0 = 1, .live = 2, .init = {B1, {9, 1, 7}, {0x177, 1, 2}, {0x13C, 2, 0x20}, {0x11C, 2, 0x20}, {0x175, 1, 3}, {0x4FA, 2, 0x100}, {0x176, 1, 0x55}, {0x178, 2, 0x1234}},
     .expect = {{6, 1, 3}, {0x176, 1, 0}, Z}, .log = "y7", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 7 through Actor_try_weapon_request (b) with Actor_test_pool_room answering 0: no accept; (d) fails the same test: only +0x176 cleared", .prod = 1,
     .scene = S_EMPTY, .gate = 0, .cnt0 = 1, .init = {B1, {9, 1, 7}, {0x177, 1, 2}, {0x13C, 2, 0x20}, {0x11C, 2, 0x20}, {0x175, 1, 3}, {0x4FA, 2, 0x100}, {0x176, 1, 0x55}, {0x178, 2, 0x1234}},
     .expect = {{6, 1, 3}, {0x176, 1, 0}, Z}, .log = "y7", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 8 through Actor_try_weapon_request (c): +0x13A & +0x11C, +0x4FA > 0, +0x175 = 7, Weapon_dispatch_attack_request(R, 4, 2, 1) -> Weapon_apply_attack_selection(R, 4): +0x174 = 0x86, +0x104 = 0x62 (mode 8, +0x112 = 3), tail clears", .prod = 1,
     .scene = S_EMPTY, .init = {B1, {9, 1, 8}, {0x112, 1, 3}, {0x13A, 2, 8}, {0x11C, 2, 8}, {0x4FA, 2, 0x100}, {0x175, 1, 7}, {0x176, 1, 0x55}, {0x178, 2, 0x1234}, {0x105, 1, 7}, {0x100, 1, 9}},
     .expect = {{6, 1, 3}, {0x176, 1, 0}, {0x174, 1, 0x86}, {0x104, 1, 0x62}, {0x178, 2, 0}, {0x105, 1, 0}, {0x100, 1, 0}, Z}, .log = "y8", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 7 through Actor_try_weapon_request (d): +0x13C & +0x11C, +0x4FA > 0, +0x175 = 3, Actor_test_pool_room answers 1, Weapon_dispatch_attack_request(R, 6, 2, 1) -> Weapon_apply_attack_selection(R, 6): +0x174 = 0x45, +0x104 = 0x40", .prod = 1,
     .scene = S_EMPTY, .gate = 1, .cnt0 = 1, .init = {B1, {9, 1, 7}, {0x112, 1, 1}, {0x13C, 2, 2}, {0x11C, 2, 2}, {0x4FA, 2, 0x100}, {0x175, 1, 3}, {0x176, 1, 0x55}, {0x178, 2, 0x1234}, {0x105, 1, 7}, {0x100, 1, 9}},
     .expect = {{6, 1, 3}, {0x176, 1, 0}, {0x174, 1, 0x45}, {0x104, 1, 0x40}, {0x178, 2, 0}, {0x105, 1, 0}, {0x100, 1, 0}, Z}, .log = "y7", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 7 through Actor_try_weapon_request, row 1 of Weapon_attack_rows is 0: Weapon_dispatch_attack_request refuses (a), (c): no accept, +0x174 and +0x178 unchanged, +0x176 cleared", .prod = 1,
     .scene = S_EMPTY, .init = {B1, {9, 1, 7}, {0x171, 1, 1}, {0x177, 1, 1}, {0x13A, 2, 0x10}, {0x11C, 2, 0x10}, {0x502, 2, 0x100}, {0x175, 1, 5}, {0x176, 1, 0x55}, {0x178, 2, 0x1234}},
     .expect = {{6, 1, 3}, {0x176, 1, 0}, Z}, .log = "y7", .calls = CALL_DIRECT},
    {.name = "PRODUCTION action 7 through Actor_try_weapon_request, +0x174 = 0x40: nothing is tested, +0x176 cleared (and Weapon_dispatch_special runs in the step's first half)", .prod = 1, .scene = S_EMPTY,
     .init = {B1, {9, 1, 7}, {0x174, 1, 0x40}, {0x177, 1, 1}, {0x13A, 2, 0x10}, {0x11C, 2, 0x10}, {0x175, 1, 5}, {0x176, 1, 0x55}}, .expect = {{6, 1, 3}, {0x176, 1, 0}, Z}, .log = "y7", .calls = CALL_DIRECT},
    {.name = "PRODUCTION sound: action 7 through the production Actor_action_choose_jump_followup (+0x46 negative: Actor_try_ledge_step answers 0), then the floor raise starts Actor_anim_request(0x15)", .prod = 1, .scene = S_FLOOR,
     .init = {B1, {0x16, 2, 0xFC00}, {0x74, 1, 1}, {9, 1, 7}, {0xA, 1, 3}, {0x46, 2, 0x8000}, {0x4E, 2, 0x2222}},
     .expect = {{6, 1, 3}, {0x16, 2, 0xFC81}, {0x20, 4, 0xFC810000u}, {0xAC, 1, 0x15}, {0xAD, 1, 0xFF}, {0xA, 1, 4}, {0x46, 2, 0}, {0x4E, 2, 0}}, .log = "y7", .calls = CALL_DIRECT},
    {.name = "PRODUCTION sound: action 8", .prod = 1, .scene = S_FLOOR, .init = {B1, {0x16, 2, 0xFC00}, {0x74, 1, 1}, {9, 1, 8}, {0xA, 1, 0}, {0x46, 2, 0x8000}, {0x4E, 2, 0x2222}},
     .expect = {{6, 1, 3}, {0x16, 2, 0xFC81}, {0x20, 4, 0xFC810000u}, {0xAC, 1, 0x15}, {0xAD, 1, 0xFF}, {0xA, 1, 4}, {0x46, 2, 0}, {0x4E, 2, 0}}, .log = "y8", .calls = CALL_DIRECT},
    {.name = "PRODUCTION probe hit: action 0xA (the odd entry 10: Actor_action_first_nop_10, then asm y10)", .prod = 1, .scene = S_HIT, .init = {{1, 1, 0x20}, {9, 1, 3}, {0xA, 1, 9}},
     .expect = {{6, 1, 3}, {9, 1, 0xA}, {0xA, 1, 0}, {0xB, 1, 4}}, .log = "y10", .calls = CALL_DIRECT},
};

static void apply_init(u8 *r, const Patch *p, int n) {
    int i;

    for (i = 0; i < n; i++) {
        if (p[i].size == 0)
            continue;
        if (p[i].size == 1)
            r[p[i].off] = (u8)p[i].val;
        else if (p[i].size == 2)
            wr16(r, p[i].off, p[i].val);
        else
            wr32(r, p[i].off, p[i].val);
    }
}

static void common_setup(int scene, int prod) {
    u32 k;

    for (k = SP_LO; k < SP_LO + SP_LEN; k++)
        g_scratch[k] = 0xA6;
    scene_write(scene);
    ps1ram[F5224] = 0;
    for (k = 0; k < 21; k++) {
        if (prod) {
            Actor_action_first_handlers[k] = prod_before[k];
            Actor_action_second_handlers[k] = prod_after[k];
        } else {
            Actor_action_first_handlers[k] = k & 1 ? HBO_ADDR : HB_ADDR;
            Actor_action_second_handlers[k] = k & 1 ? HAO_ADDR : HA_ADDR;
        }
    }
    Hit_target_queue_tail[0] = PS1_KSEG0_BASE + QBUF;
    memset(ps1ram + QBUF, 0xEE, QLEN);
    for (k = 0; k < 17; k++)
        ps1ram[T_ROWS + (s32)(k - 8) * 12] = 0;
    ps1ram[T_ROWS] = 1;
    ps1ram[T_GATE] = 0;
    /* Actor_test_pool_room's inputs, built here and not left to what the memory held: an empty pool (every flag byte clear, the class byte 0x80 = counter 0), the mode 0 with the
     * selector byte 0 (so the limit is Actor_effect_limits[0 * 16 + 0], the row's `gate`), and STALE counters (0xA0 + k) in a sentinel (0xC3) window, so that its zeroing is observable */
    for (k = 0; k < 16; k++) {
        ps1ram[T_POOL + k * 0x10Cu + 0] = 0;
        ps1ram[T_POOL + k * 0x10Cu + 2] = 0x80;
    }
    ps1ram[T_MODE] = 0;
    ps1ram[T_SEL] = 0;
    memset(ps1ram + CNT_LO, 0xC3, CNT_LEN);
    for (k = 0; k < 16; k++)
        ps1ram[T_CNT + k] = (u8)(0xA0u + k);
}

static void run_pair(const char *what, Snap *ms, Snap *cs, Stat *st, const Snap *start) {
    const char *d;
    u8 area_before[TS_AREA_LEN];

    memcpy(area_before, ps1ram + TS_AREA, TS_AREA_LEN);
    put(start);
    memset(st, 0, sizeof(*st));
    model(ps1ram + REC, st);
    take(ms);
    put(start);
    Actor_action_step(ps1ram + REC);
    take(cs);
    d = diff_snap(cs, ms);
    if (d != NULL)
        diag("Actor_action_step %s: C differs from the model in the %s\n", what, d);
    CHK(d == NULL);
    CHK(memcmp(ps1ram + TS_AREA, area_before, TS_AREA_LEN) == 0);
    seen_calls |= st->calls;
}

static unsigned fx_fail;

/* the literal scratchpad window after a row: the initial window plus the stores the chain makes (derived from the callees' descriptions, see the header): the point and
 * the destination (the copy of the same 8 bytes) at S+0xC0 / S+0xC8, the mode byte at S+0xF6, S+0xFF = 0, S+0x100..0x117 = 0, the differences S+0xD8..0xDD = 0 (the
 * destination is the point), the three words S+0x124.. cleared; the scene's one listed tile (S+0x118) with the per-cell differences S+0xD0..0xD5; the hit scene's trimmed
 * box (S+0xF0 / 0xF4 = -5, S+0xF8 / 0xFC = 5) and marker 4; the floor scene's clamped y at S+0xC2 (0xFC81 for the row's y of 0xFC00) with its difference 0x81 at S+0xD2 */
static void lit_scratch(const Fx *x, const u8 *r0, const u8 *sp0, u8 *w) {
    u32 k;

    memcpy(w, sp0, SP_LEN);
#define W(o) w[(o)-SP_LO]
    for (k = 0; k < 8; k++) {
        W(0xC0 + k) = r0[0x14 + k];
        W(0xC8 + k) = r0[0x14 + k];
    }
    W(0xF6) = r0[0x74]; /* PS1-layout */
    W(0xFF) = 0;
    for (k = 0x100; k < 0x118; k++)
        W(k) = 0;
    for (k = 0xD8; k < 0xDE; k++)
        W(k) = 0;
    for (k = 0x124; k < 0x130; k++)
        W(k) = 0;
    if (x->scene == S_HIT || x->scene == S_FLOOR) {
        W(0x118) = x->scene == S_HIT ? 0x11 : 0x22;
        W(0x119) = 0;
        for (k = 0xD0; k < 0xD6; k++)
            W(k) = 0;
    }
    if (x->scene == S_HIT) {
        W(0xF0) = 0xFB;
        W(0xF1) = 0xFF;
        W(0xF4) = 0xFB;
        W(0xF5) = 0xFF;
        W(0xF8) = 5;
        W(0xF9) = 0;
        W(0xFC) = 5;
        W(0xFD) = 0;
        W(0xFE) = 4;
    }
    if (x->scene == S_FLOOR) {
        W(0xC2) = 0x81;
        W(0xC3) = 0xFC;
        W(0xD2) = 0x81;
    }
#undef W
}

static void fx_run(const Fx *x) {
    static Snap start, ms, cs;
    static Stat st;
    static u8 want[REC_LEN], want_sp[SP_LEN], want_q[QLEN], want_cnt[CNT_LEN];
    char lg[200];
    int i;
    u32 k;
    unsigned before_fail = fx_fail;

    common_setup(x->scene, x->prod);
    ps1ram[T_GATE] = x->gate;
    for (k = 0; k < x->live; k++)
        ps1ram[T_POOL + k * 0x10Cu] = 1;
    memset(start.rec, 0, REC_LEN);
    apply_init(start.rec, x->init, 18);
    memcpy(start.sp, g_scratch + SP_LO, SP_LEN);
    memcpy(start.cnt, ps1ram + CNT_LO, CNT_LEN);
    start.qptr = Hit_target_queue_tail[0];
    memcpy(start.qbuf, ps1ram + QBUF, QLEN);
    run_pair(x->name, &ms, &cs, &st, &start);
    /* the literal record: the copies by construction, then the row's patches */
    memcpy(want, start.rec, REC_LEN);
    for (k = 0; k < 0x18; k++)
        want[0x2C + k] = start.rec[0x14 + k];
    for (k = 0; k < 8; k++)
        want[0x5C + k] = start.rec[0x54 + k];
    want[0xAD] = start.rec[0xAC];
    want[0xB2] = start.rec[0x6E];
    want[0xB3] = start.rec[0x6F];
    want[0x75] = start.rec[0x74];
    want[0x77] = start.rec[0x76];
    want[0xBD] = start.rec[0xBD] & 0xF7u;
    for (k = 0; k < 4; k++)
        want[0x188 + k] = 0;
    want[0x7C] = 0;
    want[0x7D] = 0;
    apply_init(want, x->expect, 10);
    for (i = 0; i < (int)REC_LEN; i++)
        if (want[i] != cs.rec[i] || want[i] != ms.rec[i]) {
            diag("Actor_action_step fixture \"%s\": record +0x%X: literal 0x%02X, model 0x%02X, C 0x%02X\n", x->name, i, want[i], ms.rec[i], cs.rec[i]);
            fx_fail++;
            break;
        }
    /* the literal scratchpad window and list buffer */
    lit_scratch(x, start.rec, start.sp, want_sp);
    memset(want_q, 0xEE, QLEN);
    if (x->queued)
        wr32(want_q, 0, PS1_KSEG0_BASE + REC);
    if (fi_cmp(x->name, "C scratchpad window", want_sp, cs.sp, SP_LO, SP_LEN))
        fx_fail++;
    if (fi_cmp(x->name, "model scratchpad window", want_sp, ms.sp, SP_LO, SP_LEN))
        fx_fail++;
    /* the literal counter window: the stale seed unchanged, or after Actor_test_pool_room the 16 counters zero plus one per live slot in counter 0 (the class byte 0x80), every other byte as it was */
    memcpy(want_cnt, start.cnt, CNT_LEN);
    if (x->cnt0) {
        memset(want_cnt + (T_CNT - CNT_LO), 0, 16);
        want_cnt[T_CNT - CNT_LO] = x->live;
    }
    if (fi_cmp(x->name, "C counter window", want_cnt, cs.cnt, CNT_LO, CNT_LEN))
        fx_fail++;
    if (fi_cmp(x->name, "model counter window", want_cnt, ms.cnt, CNT_LO, CNT_LEN))
        fx_fail++;
    if (fi_cmp(x->name, "C list buffer", want_q, cs.qbuf, QBUF, QLEN))
        fx_fail++;
    if (fi_cmp(x->name, "model list buffer", want_q, ms.qbuf, QBUF, QLEN))
        fx_fail++;
    fmt_log(&cs, lg, sizeof(lg));
    if (strcmp(lg, x->log) != 0) {
        diag("Actor_action_step fixture \"%s\": handler log \"%s\" want \"%s\"\n", x->name, lg, x->log);
        fx_fail++;
    }
    if (x->queued) {
        u32 want_ptr = PS1_KSEG0_BASE + QBUF + 4;

        if (cs.qptr != want_ptr || ms.qptr != want_ptr) {
            diag("Actor_action_step fixture \"%s\": list pointer C 0x%08X model 0x%08X\n", x->name, cs.qptr, ms.qptr);
            fx_fail++;
        }
    } else if (cs.qptr != PS1_KSEG0_BASE + QBUF || ms.qptr != PS1_KSEG0_BASE + QBUF) {
        diag("Actor_action_step fixture \"%s\": the list pointer changed\n", x->name);
        fx_fail++;
    }
    /* the stub text names exactly what the rows so far reached */
    if (stub_mask() != (x->calls & CALL_STUBS) || st.calls & ~x->calls) {
        diag("Actor_action_step fixture \"%s\": stubs reached 0x%X (model call set 0x%X) want 0x%X\n", x->name, stub_mask(), st.calls, x->calls);
        fx_fail++;
    }
    /* the collateral-store control: a row that matched everywhere; one stray store applied to both results (the record, the scratchpad window, the list buffer) keeps them
     * equal to each other, and the literal images must reject it */
    if (fx_fail == before_fail) {
        if (!fi_control(want, cs.rec, ms.rec, REC_LEN) || !fi_control(want_sp, cs.sp, ms.sp, SP_LEN) || !fi_control(want_q, cs.qbuf, ms.qbuf, QLEN) ||
            !fi_control(want_cnt, cs.cnt, ms.cnt, CNT_LEN)) {
            diag("Actor_action_step fixture \"%s\": a collateral-store control was not rejected\n", x->name);
            fx_fail++;
        }
    }
}

/* ---- random records and scenes ---- */
typedef struct {
    unsigned n, hit, phase1, reread, skipped, snd, queued, cdz, cdpos, cdset, cdclr, nonzero_res, b68_reached, b68_accept, m40710, step40818;
} Counts;
static Counts ct;

static void gen_scene(TsScene *s, s16 *pos, u8 *b1, int *flag8000) {
    static const s16 xs[] = {0x0900, 0x0A80, 0x0B00, 0x0C00, 0x0D00, 0x0E80, 0x0F00};
    int i, r, b, j;
    s32 px, pz;

    memset(s, 0, sizeof(*s));
    px = rng() % 2 ? rnd(-0x800, 0x3000) : xs[rng() % 7] + (s32)(rng() % 64);
    pz = rng() % 2 ? rnd(-0x800, 0x3000) : xs[rng() % 7] + (s32)(rng() % 64);
    s->orgx = (u8)(61 + (int)(rng() % 3));
    s->orgz = (u8)(61 + (int)(rng() % 3));
    pos[0] = (s16)px;
    pos[1] = (s16)rnd(-0x1000, 0x200);
    pos[2] = (s16)pz;
    pos[3] = (s16)rng();
    *flag8000 = rng() % 2;
    *b1 = (u8)(*flag8000 ? rnd(0, 0xF) : rnd(0x10, 0xFF));
    for (i = 0; i < TS_W * TS_H; i++) {
        u32 t = rng() % 20;

        s->tile[i] = t < 4 ? 0 : t < 10 ? (s16)(0x8000 | (rng() & 0x7FFF)) : (s16)(1 + (int)(rng() % 2));
    }
    for (r = 1; r <= 2; r++) {
        TsRec *q = &s->rec[r];
        TsList *l = &q->l8;

        q->org[0] = (u16)rnd(-200, 200);
        q->org[1] = (u16)rnd(-200, 200);
        q->org[2] = (u16)rnd(-200, 200);
        q->flags = 0;
        q->hi = 0x80;
        l->nbox = (int)(rng() % 3);
        for (b = 0; b < l->nbox; b++) {
            TsBox *x = &l->box[b];

            /* an extent of at least 6 around the point (the tests divide by it); flag 0x8000: 0x400 to the right (the update would call Map_part_collide for a nonzero
             * answer), else the parts carry bit 15 (the update skips them) */
            x->x0 = (u16)(px - (s16)q->org[0] + rnd(-8, -3) + (*flag8000 ? 0x400 : 0));
            x->x1 = (u16)(px - (s16)q->org[0] + rnd(3, 8) + (*flag8000 ? 0x400 : 0));
            x->z0 = (u16)(pz - (s16)q->org[2] + rnd(-8, -3));
            x->z1 = (u16)(pz - (s16)q->org[2] + rnd(3, 8));
            x->cnt = 1 + (int)(rng() % 2);
            for (j = 0; j < TS_MAXPART; j++) {
                x->part[j].y0 = (u16)rnd(-50, 50);
                x->part[j].y1 = (u16)rnd(-50, 50);
                x->part[j].param = (u16)rng();
                if (*flag8000)
                    x->part[j].param &= 0x7FFF;
                else
                    x->part[j].param |= 0x8000;
                if (rng() % 3 == 0)
                    x->part[j].param |= 0x4000;
                x->part[j].type = rng() % 3 == 0 ? (u16)(0x0C + (rng() % 2)) : (u16)(rng() % 0x40);
            }
        }
    }
    set_table(s);
}

static void run_case(void) {
    static TsScene s;
    static Snap start, ms, cs;
    static Stat st;
    s16 pos[4];
    u8 b1;
    int f8000, k, prod;
    char what[32];
    u32 i;

    gen_scene(&s, pos, &b1, &f8000);
    prod = (int)(rng() & 1);
    common_setup(S_EMPTY, prod);
    ts_write(&s);
    /* Player_hit_react is production C now (its own test: Player_hit_react.c) and the model does not model it: its scene byte (physical 0xC4C48) is set, so it
     * returns at once on the random records, whose +0x188 and +0x73 are random. The fixtures leave +0x188 and +0x73 zero (the small path: no change). */
    ps1ram[0xC4C48] = 1;
    for (i = 0; i < REC_LEN; i++)
        start.rec[i] = (u8)rng();
    start.rec[1] = b1;
    memcpy(start.rec + 0x14, pos, 8);
    memset(start.rec + 0x78, 0, 4); /* no vector (Contact_move_actor's own test has them) */
    start.rec[0] = (u8)rng();
    start.rec[9] = rng() % 2 == 0 ? (u8)(7 + rng() % 2) : rng() % 4 == 0 ? 0xA : (u8)(rng() % 21);
    start.rec[0xA] = rng() % 3 == 0 ? 0 : rng() % 2 ? (u8)(rng() % 4) : (u8)(rng() % 7);
    start.rec[0x74] = rng() % 4 != 0 ? 1 : (u8)rng();
    start.rec[0x449] = rng() % 5 == 0 ? (u8)rng() : 0;
    k = (int)(rng() % 10);
    start.rec[0x110] = k < 4 ? 0 : k < 8 ? (u8)(1 + rng() % 4) : (u8)(0xFF - rng() % 3);
    start.rec[0x111] = rng() % 2 ? (u8)(rng() % 8) : (u8)rng();
    start.rec[0x174] = rng() % 2 ? (u8)((rng() % 4) * 0x40 + rng() % 0x40) : (u8)rng();
    start.rec[0xBD] = (u8)rng();
    start.rec[0x5F0] = (u8)rng();
    if (prod && (start.rec[9] == 7 || start.rec[9] == 8)) {
        /* Actor_action_choose_jump_followup runs its helpers on this record: a vector block for Actor_try_ledge_step (random halfwords), and in half of these cases the fields Actor_try_weapon_request reads set so that its
         * branches, Weapon_dispatch_attack_request / Weapon_apply_attack_selection / Actor_test_pool_room behind them, run (the byte rows -1..2 of Weapon_attack_rows and the limit Actor_effect_limits[0] random in 0..2) */
        u32 q, nlive;

        wr32(start.rec, 0x78, PS1_KSEG0_BASE + VEC);
        for (q = 0; q < 6; q++)
            wr16(ps1ram + VEC, q * 2, q == 5 ? (rng() % 3 == 0 ? (u32)rng() : (u32)rnd(-0x40, 0x40)) : (u32)rnd(-1, 1)); /* the windows -1..1 keep every box extent above 0 */
        if (rng() % 4 != 0) {
            start.rec[0x174] &= 0x3F;
            start.rec[0xBD] &= 0x7F; /* the handlers are not skipped */
            start.rec[0x177] = (u8)(rng() % 4 == 0 ? 0 : 1 + rng() % 2);
            start.rec[0x175] = rng() % 2 ? 7 : (u8)(rng() % 8);
            if (rng() % 2)
                start.rec[0x74] = 0; /* Actor_try_ledge_step answers 0 at once, Actor_try_steered_leap can be consulted */
            if (rng() % 2)
                start.rec[0xA] = 1;
            wr16(start.rec, 0x128, rng() % 4);
            wr16(start.rec, 0x12A, rng() % 4);
            wr16(start.rec, 0x13A, rng() % 3 ? (rng() & 0xFF) : 0);
            wr16(start.rec, 0x13C, rng() % 3 ? (rng() & 0xFF) : 0);
            wr16(start.rec, 0x11C, rng() & 0xFF);
            start.rec[0x170] = (u8)rnd(-1, 2);
            start.rec[0x171] = (u8)rnd(-1, 2);
            start.rec[0x176] = (u8)rng();
            start.rec[0x112] = (u8)(rng() % 4);
            for (q = 0; q < 4; q++) {
                wr16(start.rec, 0x4FA + (s32)(q - 1) * 8, (u32)rnd(-2, 3));
                ps1ram[T_ROWS + (s32)(q - 1) * 12] = (u8)(rng() % 3);
            }
            ps1ram[T_GATE] = (u8)(rng() % 3);
            nlive = rng() % 3;
            for (q = 0; q < nlive; q++)
                ps1ram[T_POOL + q * 0x10Cu] = 1; /* 0..2 live slots of the class 0x80: counter 0 = n against the limit */
        }
    }
    memcpy(start.sp, g_scratch + SP_LO, SP_LEN);
    memcpy(start.cnt, ps1ram + CNT_LO, CNT_LEN);
    start.qptr = Hit_target_queue_tail[0];
    memcpy(start.qbuf, ps1ram + QBUF, QLEN);
    snprintf(what, sizeof(what), "random case %u%s", ct.n, prod ? " prod" : "");
    run_pair(what, &ms, &cs, &st, &start);
    ct.n++;
    ct.hit += st.hit > 0;
    ct.phase1 += st.phase1 > 0;
    ct.reread += (start.rec[0x5F0] & 1) && !(start.rec[0xBD] & 0x80) && ms.rec[9] != start.rec[9] && ms.log_n == 2 && ms.log[1].val != ms.log[0].val;
    ct.skipped += st.skipped;
    ct.snd += st.snd;
    ct.queued += ms.qptr != PS1_KSEG0_BASE + QBUF;
    ct.cdz += st.cd_zero;
    ct.cdpos += st.cd_pos;
    ct.cdset += st.cd_set;
    ct.cdclr += st.cd_clr;
    if (prod && (start.rec[9] == 7 || start.rec[9] == 8)) {
        ct.b68_reached += start.rec[0x176] != 0 && ms.rec[0x176] == 0;                              /* Actor_try_weapon_request clears +0x176 whenever it runs */
        ct.b68_accept += start.rec[0x177] != 0 && ms.rec[0x177] == 0 && ms.rec[0x178] == 1;        /* its accept */
        ct.m40710 += start.rec[9] == 8 && ms.rec[9] == 9 && start.rec[0xA] == 1;                    /* Actor_try_steered_leap's answer 1 */
        ct.step40818 += ms.rec[9] == 0xD;                                                            /* Actor_try_ledge_step's success stores 0xD */
    }
}

/* the stand-in of Weapon_dispatch_normal (production C since m7-userpath23): what the asm stub did, one line on the child's stderr and no effect */
static void stub_426F8(u8 *arg0) {
    static int said;

    (void)arg0;
    if (!said) {
        said = 1;
        fprintf(stderr, "pc_missing_func: Weapon_dispatch_special (stand-in of this test: no effect)\n");
    }
}

static void stub_42734(u8 *arg0) {
    static int said;

    (void)arg0;
    if (!said) {
        said = 1;
        fprintf(stderr, "pc_missing_func: Weapon_dispatch_normal (stand-in of this test: no effect)\n");
    }
}

static int body(void) {
    int i;

    ft_hook_Weapon_dispatch_normal = stub_42734;
    ft_hook_Weapon_dispatch_special = stub_426F8;
    r4_build();
    pc_r4_install(&r4_t);
    seen_calls = 0;
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    CHK(fx_fail == 0);
    for (i = 0; i < 5000; i++)
        run_case();
    diag("counts: n %u hit %u phase1 %u reread %u skipped %u snd %u queued %u cdz %u cdpos %u cdset %u cdclr %u\n", ct.n, ct.hit, ct.phase1, ct.reread, ct.skipped, ct.snd, ct.queued, ct.cdz, ct.cdpos, ct.cdset, ct.cdclr);
    CHK(ct.hit > 100 && ct.phase1 > 100 && ct.reread > 100 && ct.skipped > 500);
    CHK(ct.snd > 20 && ct.queued > 500 && ct.cdz > 500 && ct.cdpos > 50 && ct.cdset > 50 && ct.cdclr > 50);
    diag("helpers: Actor_try_weapon_request reached %u, accepted %u, Actor_try_steered_leap answered 1 %u, Actor_try_ledge_step stepped %u\n", ct.b68_reached, ct.b68_accept, ct.m40710, ct.step40818);
    CHK(ct.b68_reached > 100 && ct.b68_accept > 20 && ct.m40710 > 20);
    CHK(seen_calls == CALL_DIRECT);
    CHK(stub_mask() == CALL_STUBS);
    return child_fail;
}

void functest_Actor_action_step(void) {
    FILE *tmp;
    pid_t pid;
    int status = -1;
    char text[2048];
    size_t n;
    int stubs = 0;
    const char *p;

    fflush(stdout);
    fflush(stderr);
    tmp = tmpfile();
    FT_CHECK(tmp != NULL);
    if (tmp == NULL)
        return;
    pid = fork();
    FT_CHECK(pid >= 0);
    if (pid < 0)
        return;
    if (pid == 0) {
        int rc;

        diag_fd = dup(2);
        err_fd = fileno(tmp);
        dup2(err_fd, 2);
        setenv("MML_PC_MISSING", "log", 1);
        rc = body();
        _exit(rc == 0 ? 0 : 1);
    }
    waitpid(pid, &status, 0);
    FT_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    rewind(tmp);
    n = fread(text, 1, sizeof(text) - 1, tmp);
    text[n] = 0;
    if (!(WIFEXITED(status) && WEXITSTATUS(status) == 0))
        fprintf(stderr, "Actor_action_step: the child ended with status 0x%X; its stderr:\n%s\n", status, text);
    for (p = strstr(text, "pc_missing_func:"); p != NULL; p = strstr(p + 1, "pc_missing_func:")) /* PS1-layout */
        stubs++;
    FT_CHECK(stubs == 2);
    FT_CHECK(strstr(text, "Weapon_dispatch_special") != NULL && strstr(text, "Weapon_dispatch_normal") != NULL);
    fclose(tmp);
}
