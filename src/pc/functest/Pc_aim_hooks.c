/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols and values chosen by hand. */
/* The sites of the 2.0 aim hooks in the game's C (include/pc_hooks.h; m7-aim20a), with handlers of this file's own installed through
 * pc_hooks_set_aim: where each hook is reached, what it is handed and what the game does with its answer. The handlers the game ships
 * (src/pc/features/aim/) are tested by pc_padinput (src/pc/padinput/aim.c); with no handler installed the hooks do nothing, which every
 * other function test of these functions runs as.
 *   - Camera_get_shot_pitch: an answer is returned as it is, the aim camera's flag set or clear; no answer: the game's own value.
 *   - Actor_manual_aim_requested: asked only while the saved option Game_work +0x56 is clear; its answer is returned; no answer: the game's.
 *   - Actor_action_aim_target, through the recording doubles of its own test (wraps.h, ft_hook_Actor_action_aim_target): on the manual path
 *     the hook comes after Actor_aim_pitch_from_input and before Camera_set_aim_pitch, so the pitch it stores is the one the camera gets; on
 *     the lock-on path it comes after the game's own step of +0x108 and right before the camera call, and sees the pitch the camera gets.
 * Player_step_input's site (the pad branch only) and Player_place_at_spawn's are not run here: the first dispatches the player's whole mode. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "hooks.h"
#include "memmap.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

s32 __real_Camera_get_shot_pitch(void);
s32 __real_Actor_manual_aim_requested(u8 *rec);
void Actor_action_aim_target(u8 *rec);

#define REC 0x00124000u      /* the record under test (chain.h's CH_REC) */
#define REC_SIZE 0x200u
#define TGT_OFF 0x000E8000u  /* a target record */
#define W_TGT 0x00097D08u    /* Nearobj_target */
#define W_FLAGS 0x00098B18u  /* Hud_drawn_gauges */
#define B_SHOT_ON 0x000A3960u /* Camera_shot_pitch_enabled */
#define W_SHOT 0x000A396Cu   /* D_800A396C */
#define B_FORCED 0x000C1B66u /* Game_manual_aim_forced */
#define B_MODE 0x000C1B93u   /* D_800C1B93 */

static const struct {
    u32 off, size;
} touched[] = {{REC, REC_SIZE}, {TGT_OFF, 0x40}, {W_TGT, 4}, {W_FLAGS, 4}, {B_SHOT_ON, 1}, {W_SHOT, 4}, {B_FORCED, 1}, {B_MODE, 1}};
static u8 saved[0x400];

static void keep(int restore) {
    u8 *p = saved;
    size_t i;

    for (i = 0; i < sizeof(touched) / sizeof(touched[0]); i++) {
        if (restore) {
            memcpy(ps1ram + touched[i].off, p, touched[i].size);
        } else {
            memcpy(p, ps1ram + touched[i].off, touched[i].size);
        }
        p += touched[i].size;
    }
}

static void w16(u32 off, s32 v) {
    s16 h = (s16)v;

    memcpy(ps1ram + REC + off, &h, 2);
}
static s32 r16(u32 off) {
    s16 h;

    memcpy(&h, ps1ram + REC + off, 2);
    return h;
}
static void w32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}

/* what happened, in order */
enum { EV_PITCH_INPUT = 1, EV_HOOK, EV_CAMERA, EV_OTHER };
static struct {
    int kind;
    s32 a, b;
} events[16];
static int n_events;

static void event(int kind, s32 a, s32 b) {
    if (n_events < 16) {
        events[n_events].kind = kind;
        events[n_events].a = a;
        events[n_events].b = b;
    }
    n_events++;
}

static int shot_answers, manual_answers, shot_asked, manual_asked;
static int shot_value, manual_value;
static void *manual_rec;

static void h_player_input(void *rec) {
    (void)rec;
}
static void h_aim_pitch(void *rec, int lock_on) {
    FT_CHECK((u8 *)rec == ps1ram + REC);
    event(EV_HOOK, lock_on, r16(0x108));
    if (!lock_on) {
        w16(0x108, 0x123);
        w16(0x10C, 0);
    }
}
static int h_shot_pitch(int *pitch) {
    shot_asked++;
    if (shot_answers) *pitch = shot_value;
    return shot_answers;
}
static int h_manual_aim(void *rec, int *manual) {
    manual_asked++;
    manual_rec = rec;
    if (manual_answers) *manual = manual_value;
    return manual_answers;
}
static void h_player_placed(void *rec) {
    (void)rec;
}
static const PcAimHooks handlers = {h_player_input, h_aim_pitch, h_shot_pitch, h_manual_aim, h_player_placed};

/* the doubles of Actor_action_aim_target's callees */
static s32 manual_double;
static long long callee(int fn, long long a, long long b, long long c, long long d) {
    (void)c;
    (void)d;
    switch (fn) {
    case FTE_3F224:
        return manual_double;
    case FTE_41EF4:    /* Actor_aim_pitch_from_input: a pitch button held */
        event(EV_PITCH_INPUT, 0, 0);
        w16(0x108, 0x77);
        w16(0x10C, 9);
        return 0;
    case FTE_39630:    /* Camera_set_aim_pitch(pitch, 0x15E) */
        event(EV_CAMERA, (s32)a, (s32)b);
        return 0;
    case FTE_3129C:    /* Math_pitch_between_positions: the target is 0x60 up */
        return 0xC00 + 0x60;
    default:
        event(EV_OTHER, fn, 0);
        return 0;
    }
}

static void test_shot_pitch(void) {
    /* no answer: the game's own, flag clear and set */
    shot_answers = 0;
    ps1ram[B_SHOT_ON] = 0;
    w32(W_SHOT, 0x1C0);
    FT_CHECK(__real_Camera_get_shot_pitch() == 0);
    ps1ram[B_SHOT_ON] = 1;
    FT_CHECK(__real_Camera_get_shot_pitch() == 0x1C0);
    FT_CHECK(shot_asked == 2);
    /* an answer wins, the aim camera up or not, both limits and a negative value whole */
    shot_answers = 1;
    shot_value = 0x200;
    FT_CHECK(__real_Camera_get_shot_pitch() == 0x200);
    ps1ram[B_SHOT_ON] = 0;
    FT_CHECK(__real_Camera_get_shot_pitch() == 0x200);
    shot_value = -0x200;
    FT_CHECK(__real_Camera_get_shot_pitch() == -0x200);
    FT_CHECK(shot_asked == 5);
    /* no handler installed: as before the hook */
    pc_hooks_set_aim(NULL);
    FT_CHECK(__real_Camera_get_shot_pitch() == 0);
    ps1ram[B_SHOT_ON] = 0x80;
    FT_CHECK(__real_Camera_get_shot_pitch() == 0x1C0 && shot_asked == 5);
    pc_hooks_set_aim(&handlers);
}

static void test_manual_aim(void) {
    u8 *rec = ps1ram + REC;

    w16(0x11C, 0x0100);    /* the button of +0x13E held: the game's own answer in mode 0 is "manual" */
    w16(0x13E, 0x0100);
    w16(0x140, 0x0200);
    ps1ram[B_MODE] = 0;
    /* the saved option forces manual aim: the hook is not asked */
    ps1ram[B_FORCED] = 1;
    manual_answers = 1;
    manual_value = 0;
    FT_CHECK(__real_Actor_manual_aim_requested(rec) == 1 && manual_asked == 0);
    /* else its answer is the result, against the game's own in both senses */
    ps1ram[B_FORCED] = 0;
    FT_CHECK(__real_Actor_manual_aim_requested(rec) == 0 && manual_asked == 1 && manual_rec == rec);
    w16(0x11C, 0);
    manual_value = 1;
    FT_CHECK(__real_Actor_manual_aim_requested(rec) == 1 && manual_asked == 2);
    /* no answer: the game's own (mode 0: the button; mode 1: manual unless +0x140 is held) */
    manual_answers = 0;
    FT_CHECK(__real_Actor_manual_aim_requested(rec) == 0);
    w16(0x11C, 0x0100);
    FT_CHECK(__real_Actor_manual_aim_requested(rec) == 1);
    ps1ram[B_MODE] = 1;
    FT_CHECK(__real_Actor_manual_aim_requested(rec) == 1);
    w16(0x11C, 0x0200);
    FT_CHECK(__real_Actor_manual_aim_requested(rec) == 0 && manual_asked == 6);
}

static void test_stance(void) {
    u8 *rec = ps1ram + REC;

    ft_hook_Actor_action_aim_target = callee;
    /* the manual path, on the stance's first pass (it zeroes +0x108): pitch buttons, the hook, the camera with the hook's pitch */
    memset(rec, 0, REC_SIZE);
    w16(0x108, 0x55);
    w32(W_TGT, 0);
    n_events = 0;
    Actor_action_aim_target(rec);
    FT_CHECK(n_events == 4);
    FT_CHECK(events[0].kind == EV_PITCH_INPUT);
    FT_CHECK(events[1].kind == EV_HOOK && events[1].a == 0 && events[1].b == 0x77);
    FT_CHECK(events[2].kind == EV_CAMERA && events[2].a == 0x123 && events[2].b == 0x15E);
    FT_CHECK(events[3].kind == EV_OTHER && events[3].a == FTE_42094);
    FT_CHECK(r16(0x108) == 0x123 && r16(0x10C) == 0 && rec[0xA] /* PS1-layout: CH_REC */ == 1);
    /* the same with a target the player does not lock on to (the hook of Actor_manual_aim_requested said "manual") */
    w32(W_TGT, PS1_KSEG0_BASE + TGT_OFF);
    w32(W_FLAGS, 2);
    manual_double = 1;
    n_events = 0;
    Actor_action_aim_target(rec);
    FT_CHECK(n_events == 4 && events[1].kind == EV_HOOK && events[1].a == 0 && events[2].kind == EV_CAMERA && events[2].a == 0x123);
    /* the lock-on path: the game steps its pitch towards the target (0x123 -> 0x60 by the speed -4), then the hook sees what the camera gets */
    manual_double = 0;
    n_events = 0;
    Actor_action_aim_target(rec);
    FT_CHECK(n_events >= 2);
    FT_CHECK(events[n_events - 2].kind == EV_HOOK && events[n_events - 2].a == 1 && events[n_events - 2].b == 0x11F);
    FT_CHECK(events[n_events - 1].kind == EV_CAMERA && events[n_events - 1].a == 0x11F && events[n_events - 1].b == 0x15E);
    FT_CHECK(r16(0x108) == 0x11F);
    {
        int i, hooks = 0;

        for (i = 0; i < n_events && i < 16; i++) hooks += events[i].kind == EV_HOOK;
        FT_CHECK(hooks == 1);
    }
    ft_hook_Actor_action_aim_target = NULL;
}

void functest_Pc_aim_hooks(void) {
    static u8 after[0x400];

    keep(0);
    pc_hooks_set_aim(&handlers);
    shot_asked = manual_asked = 0;
    test_shot_pitch();
    test_manual_aim();
    test_stance();
    pc_hooks_set_aim(NULL);
    keep(1);
    /* the restore: every range this test wrote holds its bytes of before */
    memcpy(after, saved, sizeof(after));
    keep(0);
    FT_CHECK(memcmp(after, saved, sizeof(after)) == 0);
    printf("Pc_aim_hooks: done\n");
}
