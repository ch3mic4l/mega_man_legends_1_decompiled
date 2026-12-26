/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, record offsets and values chosen by hand. */
/* 2.0 aim through a lock-on turn of the game's own (m7-aim20afix1; the m7-aim20a review's finding 2): the crosshair is the rotation the game
 * really launches the shot with, also after the game itself turned Mega Man in the pass.
 *
 * What runs for real: the handlers of src/pc/features/aim/aim.c (the file itself, compiled into this one: pc_functest does not link the SDL
 * library that holds it), installed with pc_hooks_set_aim as pc_game installs them; the game's aim-stance step Actor_action_aim_target with
 * its own Actor_manual_aim_requested (which asks PC_HOOK(manual_aim)), Actor_turn_heading, Math_bearing_between_positions and
 * Math_pitch_between_positions; the shot's spawn Player_start_hit_effect (it copies the heading +0x56 into the shot's +0x64) and its first
 * step Projectile_init_homing (it launches the shot with RotMatrixYXZ of that yaw and Camera_get_shot_pitch(), which asks
 * PC_HOOK(shot_pitch)).
 * What does not: the dispatch above the stance step. Player_step_input, Actor_mode_step and Actor_action_step are not run (they need a
 * stage: collision, the animation data); the test makes Player_step_input's two steps itself, in its order: the four input halfwords, then
 * PC_HOOK(player_input), then the stance step. The input layer is this file's (a scripted look; the real one is pc_padinput's subject).
 * Doubles with no effect: Camera_set_aim_pitch (recorded), Actor_aim_pitch_from_input and Actor_aim_turn_step (the manual path's pitch
 * buttons and turn buttons: none is held), Actor_anim_request (skipped), Pool_take_child_effect_slot (hands out this file's record),
 * Nearobj_append_pair (the contact list), Sound_queue_command_at (the launch sound 0x9A, counted: the game's own appends to the sound queue
 * at Sound_queue_tail, which no stage has set up here).
 *
 * The scene: Mega Man at the origin, heading 0x100; a target 1000 units along +z, 400 lower, so its bearing is 0x800 and its
 * elevation is down. Pass 1, no lock-on button, look 0x30 down: the manual path, the 2.0 pitch 0x30 goes to +0x108. Pass 2, the lock-on button
 * held, look (+5, 0): hook 1 turns him to 0x105, then the game's lock-on turn (more than 0x80 away: a step of 0x80) to 0x185, and the
 * game's pitch step from level (not from his own 0x30) by its speed 4 to 4, the shot's pitch while locked; the player's own stays 0x30. The crosshair must
 * say (0x185, 4), and the shot spawned now must be launched with exactly that. A crosshair that kept the heading of hook 1 says 0x105 (the code before the fix).
 * Pass 3, still locked, no look: 0x205, and the pitch speed has grown to 8: 12; again the crosshair's and the next shot's. Pass 4, the
 * button let go, look (-0x10, 2 down): the manual path, the heading where the lock left it and the player's own pitch again, 0x1F5 and 0x32.
 *
 * Then the direction: the game's own elevation of a target 400 higher, and the climb of a shot fired there, are what a look up gives.
 * And a gamepad's stance button (R2) alone locks on.
 *
 * Then the twins (m7-lockaim20a): random looks, holds, targets (also none, gone in the middle, right above and below, at his own place) and
 * steps outside the stance, once with the lock-on button and once without. Definition: the button changes the player's own pitch on no pass, and
 * wherever the game followed no target in a pass, both runs' shots are launched with the same pitch, his own, kept here by adding up the looks
 * (the look's up is positive, the game's pitch has up negative). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "hooks.h"
#include "memmap.h"
#include "pc_hooks.h"
#include "psyq/libgte.h"
#include "runtime.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../features/aim/aim.c"

/* ---- the input layer aim.c calls: a scripted look ---- */
static s32 look_x_now, look_y_now;

void pc_input_look_restart(void); /* its prototype here too: this file also builds against an input.h from before the function existed */

void pc_input_want(PcInputUser user, u32 actions) {
    (void)user;
    (void)actions;
}
s32 pc_input_look_x(void) {
    return look_x_now;
}
s32 pc_input_look_y(void) {
    return look_y_now;
}
int pc_input_look_mouse(void) {
    return 1;
}
int pc_input_look_stick(void); /* prototypes as above: an input.h from before the stick's crosshair */
int pc_input_stick_there(void);
int pc_input_look_stick(void) {
    return 0;
}
int pc_input_stick_there(void) {
    return 0;
}
void pc_input_look_restart(void) {
}
static u16 pad_holds;
u16 pc_input_gamepad_held(void) {
    return pad_holds;
}

void Actor_action_aim_target(u8 *rec);
void Player_start_hit_effect(SVECTOR *vec, s32 found, u8 *rec, s32 index, s32 side);
void Projectile_init_homing(u8 *projectile);

#define P_OFF 0x000B51B0u      /* Player_work: player 0's record */
#define P_SIZE 0x5F4u
#define TGT_OFF 0x000E8000u    /* the target record; +0x100: the row Weapon_get_slot_hit_value reads */
#define TGT_SIZE 0x200u
#define FX_OFF 0x00130000u     /* the shot's record */
#define FX_SIZE 0x100u
#define W_TGT 0x00097D08u      /* Nearobj_target */
#define W_FLAGS 0x00098B18u    /* Hud_drawn_gauges */
#define W_STAT1 0x00089EB0u    /* Weapon_slot_stat_tables[1] */
#define B_REFILL 0x000BBDABu   /* D_800BBDAB: Hud_row1_reset_refill_counter clears it */
#define B_FORCED 0x000C1B66u   /* Game_manual_aim_forced */

enum { LOCK = 0x0100, STANCE = 0x0200, TURN_LEFT = 0x0004, TURN_RIGHT = 0x0008 };

static const struct {
    u32 off, size;
} touched[] = {{P_OFF, P_SIZE}, {TGT_OFF, TGT_SIZE}, {FX_OFF, FX_SIZE}, {W_TGT, 4}, {W_FLAGS, 4}, {W_STAT1, 4}, {B_REFILL, 1}, {B_FORCED, 1}};
static u8 saved[0xA00], after[0xA00];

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

static void w16(u32 base, u32 off, s32 v) {
    s16 h = (s16)v;

    memcpy(ps1ram + base + off, &h, 2);
}
static s32 r16(u32 base, u32 off) {
    s16 h;

    memcpy(&h, ps1ram + base + off, 2);
    return h;
}
static void w32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}

/* ---- the callees of the stance step ---- */
s32 __real_Actor_manual_aim_requested(u8 *rec);
void __real_Actor_turn_heading(u8 *rec, s32 a, s32 b);
s32 __real_Math_bearing_between_positions(void *from, void *to);
s32 __real_Math_pitch_between_positions(void *from, void *to);

static int n_camera, n_manual, n_turns, n_other;
static s32 camera_pitch;

static long long callee(int fn, long long a, long long b, long long c, long long d) {
    (void)d;
    switch (fn) {
    case FTE_3F224:    /* Actor_manual_aim_requested: the game's own, which asks the production handler */
        n_manual++;
        return __real_Actor_manual_aim_requested((u8 *)(intptr_t)a);
    case FTE_3F188:    /* Actor_turn_heading: the game's own turn */
        n_turns++;
        __real_Actor_turn_heading((u8 *)(intptr_t)a, (s32)b, (s32)c);
        return 0;
    case FTE_31268:
        return __real_Math_bearing_between_positions((void *)(intptr_t)a, (void *)(intptr_t)b);
    case FTE_3129C:
        return __real_Math_pitch_between_positions((void *)(intptr_t)a, (void *)(intptr_t)b);
    case FTE_39630:    /* Camera_set_aim_pitch(pitch, 0x15E) */
        n_camera++;
        camera_pitch = (s32)a;
        return 0;
    case FTE_41EF4:    /* Actor_aim_pitch_from_input: no pitch button is held */
    case FTE_42094:    /* Actor_aim_turn_step: no turn button is held (hook 1 cleared them) */
        return 0;
    default:
        n_other++;
        return 0;
    }
}

/* ---- the callees of the shot ---- */
static u8 *fx_alloc(void) {
    return ps1ram + FX_OFF;
}
static s32 no_contact(u8 *a, s32 b, u8 *a2, s32 b2, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    (void)a;
    (void)b;
    (void)a2;
    (void)b2;
    (void)c;
    (void)d;
    (void)e;
    (void)f;
    (void)g;
    (void)h;
    (void)i;
    return 0;
}
static int n_sound, n_sound_other;
static void launch_sound(s16 id, void *pos) {
    (void)pos;
    if (id == 0x9A) {
        n_sound++;
    } else {
        n_sound_other++;
    }
}
void __real_RotMatrixYXZ(SVECTOR *r, MATRIX *m);
static int n_launch;
static s32 launch_pitch, launch_yaw;
static void launch_rotation(SVECTOR *r, MATRIX *m) {
    n_launch++;
    launch_pitch = r->vx;
    launch_yaw = r->vy;
    __real_RotMatrixYXZ(r, m);
}

static const PcAimHooks production = {pc_aim_player_input, pc_aim_stance_pitch, pc_aim_shot_pitch, pc_aim_manual, pc_aim_player_placed};

/* One pass for Mega Man, as Player_step_input's pad branch and the stance step make it: the top of the pass, the pad's row into the four
 * input halfwords, PC_HOOK(player_input), then the mode's step (here: the aim stance's). */
static void pass(s32 look_x, s32 look_y, s32 held) {
    u8 *rec = ps1ram + P_OFF;
    int i;

    pc_aim_pass();
    look_x_now = look_x;
    look_y_now = look_y;
    for (i = 0; i < 4; i++) w16(P_OFF, 0x11C + 2 * (u32)i, held);
    pc_hook_player_input(rec);
    Actor_action_aim_target(rec);
}

/* The same pass when he does not stand in the aim stance: his other steps never reach PC_HOOK(aim_pitch). */
static void step_outside(s32 look_x, s32 look_y, s32 held) {
    int i;

    pc_aim_pass();
    look_x_now = look_x;
    look_y_now = look_y;
    for (i = 0; i < 4; i++) w16(P_OFF, 0x11C + 2 * (u32)i, held);
    pc_hook_player_input(ps1ram + P_OFF);
}

/* A shot fired now: the game's spawn, then the game's first step of the shot. Returns 1 when it was launched with the crosshair's rotation,
 * and the yaw the spawn copied is the heading. */
static int shot_is_crosshair(s32 yaw, s32 pitch) {
    u8 *rec = ps1ram + P_OFF;
    PcAimCrosshair cross;
    int before = n_launch;

    pc_aim_crosshair(&cross);
    memset(ps1ram + FX_OFF, 0, FX_SIZE);
    w16(P_OFF, 0x4FA, 0x7FFF);    /* the hit counter of slot 0: the value the spawn does not count down */
    Player_start_hit_effect(NULL, 0, rec, -1, 0);
    Projectile_init_homing(ps1ram + FX_OFF);
    if (n_launch == before + 1 && cross.yaw == yaw && cross.pitch == pitch && launch_yaw == cross.yaw && launch_pitch == cross.pitch &&
        r16(FX_OFF, 0x64) == yaw && r16(P_OFF, 0x56) == yaw) {
        return 1;
    }
    fprintf(stderr, "  crosshair yaw 0x%X pitch 0x%X, launched yaw 0x%X pitch 0x%X (%d launch), heading 0x%X; wanted 0x%X 0x%X\n",
            (unsigned)cross.yaw, (unsigned)cross.pitch, (unsigned)launch_yaw, (unsigned)launch_pitch, n_launch - before,
            (unsigned)r16(P_OFF, 0x56), (unsigned)yaw, (unsigned)pitch);
    return 0;
}

/* One run of the twins: the pitch its shots were launched with, and whether the game followed a target, on each pass. */
#define TWIN_PASSES 600
typedef struct {
    s32 look[TWIN_PASSES], own[TWIN_PASSES], shot[TWIN_PASSES];
    u8 followed[TWIN_PASSES];
} TwinRun;
static TwinRun twin_run[2];
static u32 dice;

static s32 roll(s32 n) {
    dice = dice * 1664525u + 1013904223u;
    return (s32)((dice >> 8) % (u32)n);
}

static void twin_play(TwinRun *run, u32 seed, int with_lock) {
    static const s16 places[][3] = {{0, 0, 1000}, {0, 300, 200}, {0, -400, 500}, {0, 0, 0}, {0, 200, 0}, {0, -200, 0}, {-300, 40, -900}};
    int hold = 0, stance = 0, target = 1, i;

    dice = seed;
    pc_aim_set(1);
    ps1ram[P_OFF + 0xA] = 0;
    for (i = 0; i < TWIN_PASSES; i++) {
        s32 look = roll(3) ? 0 : roll(61) - 30, turn = roll(5) ? 0 : roll(200) - 100;
        int turns = n_turns, launches = n_launch;

        if (roll(20) == 0) hold = !hold;
        if (roll(30) == 0) {
            stance = !stance;
            ps1ram[P_OFF + 0xA] = 0;    /* the stance's entry */
        }
        if (roll(25) == 0) {
            const s16 *at = places[roll(7)];
            int k;

            for (k = 0; k < 3; k++) w16(TGT_OFF, 0x14 + 2 * (u32)k, at[k]);
            target = roll(4) != 0;
            w32(W_TGT, target ? PS1_KSEG0_BASE + TGT_OFF : 0);
        }
        if (stance) {
            pass(turn, look, hold && with_lock ? LOCK : 0);
        } else {
            step_outside(turn, look, hold && with_lock ? LOCK : 0);
        }
        run->look[i] = look;
        run->followed[i] = n_turns != turns;
        run->own[i] = pc_aim_pitch();
        memset(ps1ram + FX_OFF, 0, FX_SIZE);
        w16(P_OFF, 0x4FA, 0x7FFF);
        Player_start_hit_effect(NULL, 0, ps1ram + P_OFF, -1, 0);
        Projectile_init_homing(ps1ram + FX_OFF);
        run->shot[i] = n_launch == launches + 1 ? launch_pitch : 0x7777;
    }
}

static void twins(void) {
    u32 seed;

    for (seed = 1; seed <= 24; seed++) {
        s32 own = 0;
        int i, followed = 0, bad = -1;

        twin_play(&twin_run[0], seed, 0);
        twin_play(&twin_run[1], seed, 1);
        for (i = 0; i < TWIN_PASSES && bad < 0; i++) {
            own -= twin_run[0].look[i];
            if (own > 0x200) own = 0x200;
            if (own < -0x200) own = -0x200;
            followed += twin_run[1].followed[i];
            if (twin_run[0].followed[i] || twin_run[0].own[i] != own || twin_run[1].own[i] != own || twin_run[0].shot[i] != own ||
                (!twin_run[1].followed[i] && twin_run[1].shot[i] != own)) {
                bad = i;
            }
        }
        if (bad >= 0) {
            fprintf(stderr, "  twins: seed %u, first at pass %d: own %d, without the lock %d shot %d, with it %d shot %d (followed %d)\n", (unsigned)seed, bad,
                    (int)own, (int)twin_run[0].own[bad], (int)twin_run[0].shot[bad], (int)twin_run[1].own[bad], (int)twin_run[1].shot[bad],
                    twin_run[1].followed[bad]);
        }
        FT_CHECK(bad < 0);
        FT_CHECK(followed >= 30);    /* the run with the button did lock on */
    }
}

extern s16 D_80092348[1025];    /* the library's quarter-wave table, which the launch's rotation reads: nothing has loaded it here */

/* Up is up, by the game's own bearing of a higher target and by the way its own launch sends the shot: the direction at +0xA4 (y down), not the
 * velocity at +0x44, which is 0 here because no weapon speed table is loaded. */
static void direction(void) {
    static s16 sines[1025];
    int i;

    memcpy(sines, D_80092348, sizeof(sines));
    for (i = 0; i <= 1024; i++) D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    w16(TGT_OFF, 0x14 + 2, -400);
    pc_aim_set(1);
    pass(0, 0x123, 0);
    pad_holds = STANCE;    /* its press levels what he had */
    for (i = 0; i < 40; i++) pass(0, -9, STANCE);    /* he looks down all the while; the gamepad's R2 alone locks on */
    FT_CHECK(r16(P_OFF, 0x108) < -0x80 && pc_aim_pitch() == 0);
    FT_CHECK(shot_is_crosshair(0x800, r16(P_OFF, 0x108)) && r16(FX_OFF, 0xA6) < 0);
    w32(W_TGT, 0);    /* it dies in the hold: straight ahead, and the stick moves the aim from there */
    pass(0, 0, STANCE);
    FT_CHECK(shot_is_crosshair(0x800, 0) && r16(FX_OFF, 0xA6) == 0);
    pass(0, -0x30, STANCE);
    FT_CHECK(shot_is_crosshair(0x800, 0x30) && r16(FX_OFF, 0xA6) > 0);
    w32(W_TGT, PS1_KSEG0_BASE + TGT_OFF);    /* the next one: from level again, up by 4 */
    pass(0, 0, STANCE);
    FT_CHECK(shot_is_crosshair(0x800, -4));
    pad_holds = 0;
    pass(0, 0, 0);
    pass(0, 0x100, STANCE);    /* the stance's key: his own aim, up */
    FT_CHECK(shot_is_crosshair(0x800, -0x100) && r16(FX_OFF, 0xA6) < 0);
    pass(0, 0, STANCE | LOCK);    /* the lock's key or the mouse: from level, and his own is kept */
    FT_CHECK(shot_is_crosshair(0x800, -4) && pc_aim_pitch() == -0x100);
    w16(TGT_OFF, 0x14 + 2, 0);
    memcpy(D_80092348, sines, sizeof(sines));
}

void functest_Pc_aim_lockon(void) {
    PcAimCrosshair cross;

    keep(0);
    memset(ps1ram + P_OFF, 0, P_SIZE);
    memset(ps1ram + TGT_OFF, 0, TGT_SIZE);
    ps1ram[P_OFF + 0xA] = 1;              /* the stance was entered before: its first pass would zero +0x108 */
    w16(P_OFF, 0x56, 0x100);              /* the heading */
    w16(P_OFF, 0x128, TURN_LEFT);
    w16(P_OFF, 0x12A, TURN_RIGHT);
    w16(P_OFF, 0x13E, LOCK);              /* the lock-on button */
    w16(P_OFF, 0x140, STANCE);
    w16(TGT_OFF, 0x14 + 2, 400);          /* the target's y: down is positive */
    w16(TGT_OFF, 0x14 + 4, 1000);         /* and z */
    w32(W_TGT, PS1_KSEG0_BASE + TGT_OFF);
    w32(W_FLAGS, 2);
    w32(W_STAT1, PS1_KSEG0_BASE + TGT_OFF + 0x100);
    ps1ram[B_FORCED] = 0;
    ft_hook_Actor_action_aim_target = callee;
    ft_skip_Actor_anim_request = 1;
    ft_hook_Pool_take_child_effect_slot = fx_alloc;
    ft_hook_Nearobj_append_pair = no_contact;
    ft_hook_RotMatrixYXZ = launch_rotation;
    ft_hook_Sound_queue_command_at = launch_sound;
    n_sound = n_sound_other = 0;
    n_camera = n_manual = n_turns = n_other = n_launch = 0;
    pc_hooks_set_aim(&production);
    pc_aim_set(1);

    /* pass 1: the manual path; the 2.0 pitch reaches the game's field and the camera */
    pass(0, -0x30, 0);
    FT_CHECK(r16(P_OFF, 0x56) == 0x100 && r16(P_OFF, 0x108) == 0x30 && pc_aim_pitch() == 0x30);
    FT_CHECK(n_manual == 1 && n_turns == 0 && n_camera == 1 && camera_pitch == 0x30);
    pc_aim_crosshair(&cross);
    FT_CHECK(cross.shown == 0 && cross.yaw == 0x100 && cross.pitch == 0x30);    /* the pass before did not read the pad */

    /* pass 2: a look of 5 to the side, which the lock takes back; then the game's lock-on turn by 0x80 and its pitch step by -4 */
    pass(5, 0, LOCK | TURN_LEFT);
    FT_CHECK(n_manual == 2 && n_turns == 1 && n_camera == 2 && camera_pitch == 4);
    FT_CHECK(r16(P_OFF, 0x10A) == 0x800 && r16(P_OFF, 0xB4) == 0x80);
    FT_CHECK(r16(P_OFF, 0x56) == 0x180 && r16(P_OFF, 0x108) == 4 && pc_aim_pitch() == 0x30);
    FT_CHECK(r16(P_OFF, 0x11C) == LOCK);    /* hook 1 took the turn button out */
    pc_aim_crosshair(&cross);
    FT_CHECK(cross.shown == 1);
    FT_CHECK(cross.yaw == 0x180);           /* not 0x105, the heading hook 1 left */
    FT_CHECK(shot_is_crosshair(0x180, 4));

    /* pass 3: still locked on, no look: the next step of both */
    pass(0, 0, LOCK);
    FT_CHECK(n_turns == 2 && r16(P_OFF, 0x56) == 0x200 && r16(P_OFF, 0x108) == 12 && pc_aim_pitch() == 0x30);
    FT_CHECK(shot_is_crosshair(0x200, 12));

    /* let go: the manual path again; the pitch is the player's own with this pass's look, the heading stays where the lock left it */
    pass(-0x10, -2, 0);
    FT_CHECK(n_turns == 2 && r16(P_OFF, 0x56) == 0x1F0 && r16(P_OFF, 0x108) == 0x32);
    FT_CHECK(shot_is_crosshair(0x1F0, 0x32));
    FT_CHECK(n_other == 0 && n_launch == 3);
    FT_CHECK(n_sound == 3 && n_sound_other == 0);    /* each shot played its launch sound, and nothing else asked for one */

    direction();
    twins();

    pc_aim_set(0);
    pc_hooks_set_aim(NULL);
    ft_hook_Actor_action_aim_target = NULL;
    ft_skip_Actor_anim_request = 0;
    ft_hook_Pool_take_child_effect_slot = NULL;
    ft_hook_Nearobj_append_pair = NULL;
    ft_hook_RotMatrixYXZ = NULL;
    ft_hook_Sound_queue_command_at = NULL;
    keep(1);
    /* the restore: every range this test wrote holds its bytes of before */
    memcpy(after, saved, sizeof(after));
    keep(0);
    FT_CHECK(memcmp(after, saved, sizeof(after)) == 0);
    printf("Pc_aim_lockon: done\n");
}
