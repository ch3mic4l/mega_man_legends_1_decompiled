/* DATA-OK: synthetic scripted record, player and globals. The hex literals are record and player offsets, flag numbers and stage ids
 * read from the asm (st13 Stg_scene_flag_wait_and_shrink.s, 0x274 bytes). */
/* Equivalence tests for st13 Stg_scene_flag_wait_and_shrink, st0e Stg_scene_flag_wait_and_shrink and st14 Stg_scene_flag_wait_and_shrink.
 * All three asm bodies have the same 157 instructions, including delay slots, after normalizing local branch labels.
 * The expectation is the asm, read instruction by instruction:
 *   - the 8 bytes at +0x38 are copied to a stack position whose halfword +2 drops by 0x96; Nearobj_append_single(&that, 0x96, 0, 0x8000, the byte
 *     +1, rec + 0x30, 0x04000001, 0, 0x80);
 *   - if the state byte +0xA (read after that call) is zero, call Sce_flag_test(Game_stage == 0xE ? 0x608 : 0x605).
 *     If that call returns nonzero: Moji_work_stop_all(),
 *     Moji_start_stage_message(0, 9), state = 1, D_800B526D (the player's byte +0xBD) |= 0x40 (read after the calls);
 *   - then Game_stage (re-read) picks 0x60B (0xE) or 0x608; the state (re-read) must be 1 and the word D_80098A58 not negative (read before
 *     the call), else return. Sce_flag_test(flag) zero, or the low byte of D_80098A58 (read after the call) nonzero: the player's byte
 *     +0xBD &= 0xBF, state = 0, then Game_stage (re-read) 0xE: Sce_flag_clear(0x608), 0x14: Sce_flag_clear(0x605), else no call;
 *   - otherwise: the byte +0xB zero: Sound_queue_command_at(0x17A, rec + 0x38) and +0xB = +0xB (re-read) + 1; the word +0x2C nonzero: -= 0x40,
 *     return; zero: +8 = 2, the player's +0xBD &= 0xBF, Sce_flag_set(Game_stage (re-read) == 0xE ? 0x1E : 0x27), then the word +0x48
 *     (read after that call) is an object's PS1 address whose byte +8 = 2 (stored in the delay slot, before) Fade_start_task(8).
 * Each callee is a recording double (the generic hook, and the own hooks of Sce_flag_test, Sound_queue_command_at and Nearobj_append_single): the call's
 * kind and arguments and a snapshot of the record window, the player and the globals are compared with the model's plan. In the
 * `change` pass some calls poke what the asm reads after them, so a read moved before the call sees another value: Nearobj_append_single
 * the state; Moji_start_stage_message Game_stage and the player's +0xBD; Sce_flag_test D_80098A58's low byte and the player's +0xBD;
 * Sound_queue_command_at +0xB, Game_stage and the word timer +0x2C (^ 0x40: zero <-> 0x40, so an early timer read takes the other path);
 * Sce_flag_set the word +0x48. Moji_work_stop_all, Sce_flag_clear and Fade_start_task poke nothing.
 * A few hand-written rows check the model itself; one has a zero word +0x48 (the 32-slot allocator Pool_take_classE0_object full: the parent's
 * initializer stores no link), where the asm's unchecked follow stores 2 at low RAM +8 (PS1_P_LOW: the start of the RAM image). */
#include "fullmem.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include "startscr.h"
#include "ps1ptr.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st13__Stg_scene_flag_wait_and_shrink(u8 *);
void __real_st0e__Stg_scene_flag_wait_and_shrink(StgRec *);
void __real_st14__Stg_scene_flag_wait_and_shrink(u8 *);
extern u8 Game_stage[]; /* one declaration with the other fixtures (u8); read here as the signed byte the asm loads (lb) */

typedef void (*SceneStep)(u8 *);

#define BASE 0x140000u
#define SIZE 0x80u
#define OTHER 0x100u /* a second object inside the window: the word +0x48 points at it */
#define WIN (OTHER + 0x10u)
#define FLAG -1
#define SOUND -2
#define EFFECT -3
#define MAXEV 8

typedef struct {
    int kind;
    long long a, b;
    s32 result;
    u8 win[WIN], pl[sizeof(PL_WORK)];
    s8 stage;
    s32 msg;
    u8 pos[8];
    u8 low; /* low RAM byte +8 (the zero link's target) */
} Ev;

static u8 expected[WIN], player[sizeof(PL_WORK)];
static s8 stage;
static s32 msg;
static Ev events[MAXEV];
static unsigned planned, seen, change;
static s32 answers[2];
static unsigned zero_link; /* the hand row whose word +0x48 is 0 */
static u8 low8; /* the model's low RAM byte +8 */

static void p32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }
static u32 g32(const u8 *p, unsigned o) { u32 v; memcpy(&v, p + o, 4); return v; }

/* The poke a call makes in the change pass (to the model's image and to the live state alike). */
static void poke(int kind, u8 *win, u8 *pl, s8 *st, s32 *m) {
    if (!change) return;
    /* PS1-layout: win[0xA] is the state byte, win[0xB] the sound-once byte, +0x2C the timer word, +0x48 the object word (record
     * offsets); pl[0xBD] the player's byte D_800B526D */
    if (kind == EFFECT) win[0xA] ^= 1;              /* the state is read after Nearobj_append_single */
    else if (kind == FTG_53A08) { *st = *st == 0xE ? 0x14 : 0xE; pl[0xBD] ^= 0x01; } /* Game_stage and +0xBD read after the state-0 calls */
    else if (kind == FLAG) { *m ^= 0x01; pl[0xBD] ^= 0x02; } /* D_80098A58's low byte and +0xBD (the &= 0xBF) read after it */
    else if (kind == SOUND) { win[0xB] += 0x10; *st = *st == 0xE ? 0x5 : 0xE; p32(win, 0x2C, g32(win, 0x2C) ^ 0x40); } /* +0xB, Game_stage, the timer read again */
    else if (kind == FTG_DA8C) p32(win, 0x48, g32(win, 0x48) == PS1_KSEG0_BASE + BASE + OTHER ? PS1_KSEG0_BASE + BASE + OTHER + 4 : PS1_KSEG0_BASE + BASE + OTHER);
}

static void event(int kind, long long a, long long b, s32 result, const u8 *pos) {
    unsigned n = planned++;
    FT_CHECK(n < MAXEV);
    if (n >= MAXEV) return;
    events[n].kind = kind; events[n].a = a; events[n].b = b; events[n].result = result;
    memcpy(events[n].win, expected, WIN); memcpy(events[n].pl, player, sizeof(player));
    events[n].stage = stage; events[n].msg = msg; events[n].low = low8;
    if (pos) memcpy(events[n].pos, pos, 8);
    poke(kind, expected, player, &stage, &msg);
}

static s32 observe(int kind, long long a, long long b, const u8 *pos) {
    unsigned n = seen++;
    s32 m;
    FT_CHECK(n < planned);
    if (n >= planned) return 0;
    FT_CHECK(kind == events[n].kind && a == events[n].a && b == events[n].b);
    FT_CHECK(memcmp(ps1ram + BASE, events[n].win, WIN) == 0 && memcmp(Player_work, events[n].pl, sizeof(player)) == 0);
    FT_CHECK((s8)Game_stage[0] == events[n].stage && D_80098A58 == events[n].msg && ps1ram[8] == events[n].low);
    if (pos) FT_CHECK(memcmp(pos, events[n].pos, 8) == 0);
    m = D_80098A58;
    poke(kind, ps1ram + BASE, Player_work, (s8 *)&Game_stage[0], &m);
    D_80098A58 = m;
    return events[n].result;
}

static long long generic(int k, long long a, long long b, long long c) {
    (void)c;
    if (k == FTG_53A30 || k == FTG_53A08 || k == FTG_DA8C || k == FTG_DCD0 || k == FTG_17C30) return observe(k, a, b, NULL);
    FT_CHECK(0); /* no other callee */
    return 0;
}
static s32 flag(u32 n) { return observe(FLAG, n, 0, NULL); }
static void sound(s16 id, void *pos) { observe(SOUND, id, (long long)((u8 *)pos - ps1ram), NULL); }
static s32 effect(u8 *pos, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    FT_CHECK(b == 0x96 && c == 0 && d == 0x8000 && e == ps1ram[BASE + 1]);
    FT_CHECK(f == ps1ram + BASE + 0x30 && g == 0x04000001 && h == 0 && i == 0x80);
    return observe(EFFECT, 0, 0, pos);
}

/* The asm over the image, in its order. */
static void model(void) {
    u8 pos[8];
    u16 y;
    unsigned ans = 0;
    s32 fl;
    memcpy(pos, expected + 0x38, 8);
    memcpy(&y, pos + 2, 2); y = (u16)(y - 0x96); memcpy(pos + 2, &y, 2);
    event(EFFECT, 0, 0, 0, pos);
    if (expected[0xA] == 0) {
        fl = answers[ans++];
        event(FLAG, stage == 0xE ? 0x608 : 0x605, 0, fl, NULL);
        if (fl != 0) {
            event(FTG_53A30, 0, 0, 0, NULL);
            event(FTG_53A08, 0, 9, 0, NULL);
            expected[0xA] = 1;
            player[0xBD] |= 0x40; /* D_800B526D is the player's byte +0xBD */
        }
    }
    {
        u32 flag2 = stage == 0xE ? 0x60B : 0x608;
        if (expected[0xA] != 1 || msg < 0) return;
        fl = answers[ans++];
        event(FLAG, flag2, 0, fl, NULL);
    }
    if (fl == 0 || (u8)msg != 0) {
        player[0xBD] &= 0xBF;
        expected[0xA] = 0;
        if (stage == 0xE) event(FTG_DCD0, 0x608, 0, 0, NULL);
        else if (stage == 0x14) event(FTG_DCD0, 0x605, 0, 0, NULL);
        return;
    }
    if (expected[0xB] == 0) {
        event(SOUND, 0x17A, BASE + 0x38, 0, NULL);
        expected[0xB]++;
    }
    if (g32(expected, 0x2C) != 0) { p32(expected, 0x2C, g32(expected, 0x2C) - 0x40); return; }
    expected[8] = 2;
    player[0xBD] &= 0xBF;
    event(FTG_DA8C, stage == 0xE ? 0x1E : 0x27, 0, 0, NULL);
    if (g32(expected, 0x48) == 0) low8 = 2; /* the zero link: low RAM +8 */
    else expected[g32(expected, 0x48) - (PS1_KSEG0_BASE + BASE) + 8] = 2;
    event(FTG_17C30, 8, 0, 0, NULL);
}

/* a0, a1: the answers of the first and second Sce_flag_test made (state 1 makes only one) */
typedef struct { u8 state, f0B; s8 stage; s32 msg; u32 timer; s32 a0, a1; } Case;

static void run(SceneStep step, const Case *c, unsigned seed) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed);
    for (i = 0; i < sizeof(player); i++) player[i] = (u8)(i * 53 + seed);
    expected[0xA] = c->state; expected[0xB] = c->f0B; expected[8] = (u8)(seed * 3);
    p32(expected, 0x2C, c->timer); p32(expected, 0x48, zero_link ? 0 : PS1_KSEG0_BASE + BASE + OTHER + (seed & 1) * 4);
    stage = c->stage; msg = c->msg; answers[0] = c->a0; answers[1] = c->a1;
    memcpy(ps1ram + BASE, expected, WIN); memcpy(Player_work, player, sizeof(player));
    Game_stage[0] = (u8)stage; D_80098A58 = msg;
    low8 = ps1ram[8] = (u8)(seed * 5 + 1);
    planned = seen = 0;
    model();
    step(ps1ram + BASE);
    FT_CHECK(seen == planned);
    FT_CHECK(memcmp(ps1ram + BASE, expected, WIN) == 0 && memcmp(Player_work, player, sizeof(player)) == 0);
    FT_CHECK((s8)Game_stage[0] == stage && D_80098A58 == msg && ps1ram[8] == low8);
}

/* Hand rows: the model's plan against the asm read by hand (kinds and first arguments, in order). */
static void hand(SceneStep step, const Case *c, unsigned seed, unsigned n, const int *kinds, const long long *a) {
    unsigned i;
    change = 0;
    run(step, c, seed);
    FT_CHECK(planned == n);
    for (i = 0; i < n && i < planned; i++) FT_CHECK(events[i].kind == kinds[i] && events[i].a == a[i]);
}

static FmImg entry_image, restored_image;
static void run_fixture(SceneStep step) {
    static const u8 states[] = {0, 1, 2, 0xFF};
    static const u8 f0Bs[] = {0, 1, 0xFF};
    static const s8 stages[] = {0xE, 0x14, 0x5, -2};
    static const s32 msgs[] = {0, 1, 0x100, 0xFF, (s32)(1u << 31), 0x7FFFFF00, -1};
    static const u32 timers[] = {0, 1, 0x40, 0xFFFFFFFFu};
    static const s32 flags[] = {0, 1, -1, 0x100};
    u8 saved[WIN], pl_saved[sizeof(player)];
    u8 stage_saved = Game_stage[0];
    s32 msg_saved = D_80098A58;
    u8 low_saved = ps1ram[8];
    unsigned s, f, g, m, t, a, b, seed = 0;
    (void)fm_copy; (void)fm_pattern; (void)fm_cmp; (void)fm_far_controls;
    fm_save(&entry_image);
    memcpy(saved, ps1ram + BASE, WIN); memcpy(pl_saved, Player_work, sizeof(player));
    ft_gen_hook = generic; ft_hook_Sce_flag_test = flag; ft_hook_Sound_queue_command_at = sound; ft_hook_Nearobj_append_single = effect;
    {   /* state 0, Cardon Ruins, both flags set, timer 0: the whole first path */
        static const Case c = {0, 0, 0xE, 0, 0, 1, 1};
        static const int k[] = {EFFECT, FLAG, FTG_53A30, FTG_53A08, FLAG, SOUND, FTG_DA8C, FTG_17C30};
        static const long long a[] = {0, 0x608, 0, 0, 0x60B, 0x17A, 0x1E, 8};
        hand(step, &c, 1, 8, k, a);
        FT_CHECK(ps1ram[BASE + 0xA] == 1 && ps1ram[BASE + 8] == 2 && ps1ram[BASE + 0xB] == 1 && ps1ram[BASE + OTHER + 4 + 8] == 2);
    }
    {   /* the same path with a zero word +0x48 (allocation failed): 2 goes to low RAM +8, then Fade_start_task(8) */
        static const Case c = {0, 0, 0x14, 0, 0, 1, 1};
        static const int k[] = {EFFECT, FLAG, FTG_53A30, FTG_53A08, FLAG, SOUND, FTG_DA8C, FTG_17C30};
        static const long long a[] = {0, 0x605, 0, 0, 0x608, 0x17A, 0x27, 8};
        zero_link = 1;
        hand(step, &c, 6, 8, k, a);
        zero_link = 0;
        FT_CHECK(ps1ram[8] == 2 && events[7].low == 2 && events[6].low != 2 && ps1ram[BASE + 8] == 2 && g32(ps1ram + BASE, 0x48) == 0);
    }
    {   /* state 1, Lake Ruins, flag clear: the reset path with 0x605 */
        static const Case c = {1, 0, 0x14, 0, 0, 0, 0};
        static const int k[] = {EFFECT, FLAG, FTG_DCD0};
        static const long long a[] = {0, 0x608, 0x605};
        hand(step, &c, 2, 3, k, a);
        FT_CHECK(ps1ram[BASE + 0xA] == 0);
    }
    {   /* state 1, f0B set, timer 0x40: timer drops to 0 and returns */
        static const Case c = {1, 1, 0x5, 0, 0x40, 1, 0};
        static const int k[] = {EFFECT, FLAG};
        static const long long a[] = {0, 0x608};
        hand(step, &c, 3, 2, k, a);
        FT_CHECK(g32(ps1ram + BASE, 0x2C) == 0);
    }
    {   /* state 1, D_80098A58 negative: no flag test */
        static const Case c = {1, 0, 0xE, (s32)(1u << 31), 0, 1, 1};
        static const int k[] = {EFFECT};
        static const long long a[] = {0};
        hand(step, &c, 4, 1, k, a);
    }
    {   /* state 1, flag set, low byte of D_80098A58 nonzero, stage 5: reset with no call */
        static const Case c = {1, 0, 0x5, 0x100 | 1, 0, 1, 0};
        static const int k[] = {EFFECT, FLAG};
        static const long long a[] = {0, 0x608};
        hand(step, &c, 5, 2, k, a);
        FT_CHECK(ps1ram[BASE + 0xA] == 0);
    }
    for (change = 0; change < 2; change++)
    for (s = 0; s < 4; s++) for (f = 0; f < 3; f++) for (g = 0; g < 4; g++) for (m = 0; m < 7; m++) for (t = 0; t < 4; t++)
    for (a = 0; a < 4; a++) for (b = 0; b < 4; b++) {
        Case c;
        c.state = states[s]; c.f0B = f0Bs[f]; c.stage = stages[g]; c.msg = msgs[m]; c.timer = timers[t]; c.a0 = flags[a]; c.a1 = flags[b];
        run(step, &c, seed++);
    }
    ft_gen_hook = NULL; ft_hook_Sce_flag_test = NULL; ft_hook_Sound_queue_command_at = NULL; ft_hook_Nearobj_append_single = NULL;
    Game_stage[0] = stage_saved; D_80098A58 = msg_saved; ps1ram[8] = low_saved;
    memcpy(ps1ram + BASE, saved, WIN); memcpy(Player_work, pl_saved, sizeof(player));
    fm_load(&entry_image); fm_save(&restored_image); FT_CHECK(fm_equal(&entry_image, &restored_image));
}

void functest_st13_Stg_scene_flag_wait_and_shrink(void) {
    run_fixture(st13__Stg_scene_flag_wait_and_shrink);
}

/* Other fixtures replace these two overlay functions with recording doubles.
 * Enter their real bodies here while the callee hooks are active. */
static void step_st0e(u8 *rec) {
    __real_st0e__Stg_scene_flag_wait_and_shrink((StgRec *)rec);
}

void functest_st0e_Stg_scene_flag_wait_and_shrink(void) {
    run_fixture(step_st0e);
}

void functest_st14_Stg_scene_flag_wait_and_shrink(void) {
    run_fixture(__real_st14__Stg_scene_flag_wait_and_shrink);
}
