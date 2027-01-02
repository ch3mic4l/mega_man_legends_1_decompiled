/* 2.0: running while locked on (lock_run.h). */
#include "lock_run.h"
#include "aim/aim.h"
#include "camerawork.h"
#include "pc_hooks.h"
#include "plwork.h"

#define REC16(rec, off) (*(u16 *)((rec) + (off))) /* PS1-layout */
/* PS1-layout: the fields of the player's record PL_WORK does not name, and two it does, as the handlers below read them. */
enum {
    PHASE = 0x0A,          /* a byte; the halfword clears the parameter after it too */
    VELOCITY = 0x44,       /* three halfwords */
    MOVE_WAY = 0x112,      /* two bytes: the way he runs, 0 to 3, and the one before it */
    MOVE_ANGLE = 0x116,
    TURN_SPEED = 0xB4,
    AIM_PITCH = 0x108, AIM_BEARING = 0x10A, LOCK_PITCH_SPEED = 0x10E,
    HELD = 0x11C, PRESSED = 0x11E,
    REQUEST = 0x176, QUEUED = 0x177
};
enum { STAND = 0, WALK = 1, RUN = 2, TURN = 4, QUICK_TURN = 5, SIDE_STEP = 6, JUMP = 7, LAND = 8, LEAP = 9, STANCE = 0x0E }; /* his action byte */
enum { AIM_VIEW = 3 };     /* Camera_work.state while the stance's view is up */

extern s32 Nearobj_target[];
extern u32 Hud_drawn_gauges[];
extern u8 D_800C1B93[];
extern s8 Game_manual_aim_forced[];
void Actor_action_aim_target(u8 *rec);
void Actor_anim_request(void *rec, u8 anim, s16 phase, u8 force);
void Actor_action_set_flag0(u8 *rec);
s32 Actor_manual_aim_requested(u8 *actor);
void Camera_set_aim_pitch(s32 pitch, s32 unused);
void Camera_reset_aim_view(void);

static int option_on;
static int view;            /* the stance's view and aim are up, and it is this file, not the stance, that keeps them */
static int stepped;         /* this pass's player step kept them */
static int leading;         /* begin found him moving: end runs the lock's step */
static u16 aim_held, aim_pressed;

void pc_lock_run_set(int on) {
    option_on = on != 0;    /* a view that is up is put down by the next step */
}

/* One word of the record's buttons; the game's own pair rule: left and right together are neither. */
static int moving(const PL_WORK *p, u16 held) {
    u16 sides = p->btn_side_left | p->btn_side_right, side = held & sides;

    return (held & (p->btn_forward | p->btn_back)) != 0 || (side != 0 && side != sides);
}

/* A special weapon or the kick, asked for or at work: both stop him, as without the button. */
static int plants_him(u8 *rec) {
    const PL_WORK *p = (PL_WORK *)rec;
    u16 buttons = REC16(rec, HELD) | REC16(rec, PRESSED);

    if ((buttons & p->btn_special_attack) || (p->f174 & 0x40) || rec[QUEUED] == 2 || (rec[REQUEST] & 3) == 1) return 1;
    return p->f171 != 1 && ((buttons & p->btn_normal_attack) || (p->f174 & 0x80) || rec[QUEUED] == 1 || (rec[REQUEST] & 3) == 2);
}

static int ground(int action) {
    return action <= RUN || action == TURN || action == SIDE_STEP;
}

/* The game's short actions between two steps of a run. Each keeps its own rule, heading included; only the view stays up. */
static int passing(int action) {
    return action == QUICK_TURN || action == JUMP || action == LAND || action == LEAP;
}

/* What the stance does when its button is let go (Actor_action_check_aim_exit). */
static void put_down(u8 *rec) {
    if (!view) return;
    view = 0;
    if (Camera_work.state == AIM_VIEW) Camera_reset_aim_view();
    REC16(rec, AIM_PITCH) = 0;
}

static int has_target(void) {
    return Nearobj_target[0] != 0 && (Hud_drawn_gauges[0] & 2);
}

void pc_hook_lock_run_begin(u8 *rec) {
    PL_WORK *p = (PL_WORK *)rec;
    u16 held;
    int go;

    if (rec != Player_work) return;
    leading = 0;
    held = REC16(rec, HELD);
    if (!option_on || !pc_aim_lock_held(rec) || D_800C1B93[0] != 0 || Game_manual_aim_forced[0] != 0) {
        put_down(rec);
        return;
    }
    go = moving(p, held) && !plants_him(rec);
    if (p->f09 == STANCE) {
        view = 0;           /* the stance keeps its own */
        if (!go) return;
        p->f09 = STAND;     /* straight to the chooser, with heading, pitch and view as they are */
        REC16(rec, PHASE) = 0;
        view = 1;
    } else if (!go && (p->f09 == STAND || (view && ground(p->f09) && plants_him(rec)))) {
        if (view) {
            /* Some special weapons may be fired on the run (Weapon_attack_rows); with the lock-on he stands for them all, as ever. The run is
             * ended as its own last phase ends it (Actor_action_turn_in_place), before the weapon asks for its picture: with the old way left in the
             * record the next run that way has no first picture, never passes its second phase and lets no weapon be used. */
            if (p->f09 != STAND) {
                REC16(rec, MOVE_WAY) = REC16(rec, MOVE_ANGLE) = REC16(rec, TURN_SPEED) = 0;
                Actor_action_set_flag0(rec);
                Actor_anim_request(rec, 0, 0, 0);
            }
            /* the stance past its first step, which would level the aim */
            p->f09 = STANCE;
            REC16(rec, PHASE) = 1;
            REC16(rec, VELOCITY) = REC16(rec, VELOCITY + 2) = REC16(rec, VELOCITY + 4) = 0;
            view = 0;
        }
        return;
    } else if (!ground(p->f09)) {
        if (passing(p->f09)) stepped = view;
        else put_down(rec);
        return;
    }
    if (!view) {            /* the lock starts from level, as at the stance's first step */
        REC16(rec, AIM_PITCH) = REC16(rec, AIM_BEARING) = REC16(rec, LOCK_PITCH_SPEED) = 0;
        view = 1;
    }
    /* the game's question, asked as its stance asks it: the answer takes this pass's look back from his heading */
    if (has_target()) Actor_manual_aim_requested(rec);
    leading = 1;
    /* the movement handlers, and the run and shoot after this hook, see the pad of a player who does not aim */
    aim_held = held & p->btn_aim;
    aim_pressed = REC16(rec, PRESSED) & p->btn_aim;
    REC16(rec, HELD) &= (u16)~p->btn_aim;
    REC16(rec, PRESSED) &= (u16)~p->btn_aim;
}

/* The stance's step for heading, pitch and view alone: nothing of what it does to buttons, animation or turn speed stays. It is told that the buster
 * is at work (then it asks for no animation) and that no button but the lock's is down. */
static void follow(u8 *rec) {
    PL_WORK *p = (PL_WORK *)rec;
    u16 held = REC16(rec, HELD), phase = REC16(rec, PHASE), turn = REC16(rec, TURN_SPEED);
    s8 flags = p->f174;

    /* a target closer than the turn can follow never gets the heading set to its bearing, which is what keeps it within one turn */
    p->rot.y &= 0xFFF;
    REC16(rec, PHASE) = 1;
    REC16(rec, HELD) = held & (p->btn_aim | p->btn_snap_turn);
    p->f174 = (s8)((flags & 0x3F) | 0x80);
    Actor_action_aim_target(rec);
    REC16(rec, PHASE) = phase;
    REC16(rec, HELD) = held;
    REC16(rec, TURN_SPEED) = turn;
    p->f174 = flags;
}

void pc_hook_lock_run_end(u8 *rec) {
    PL_WORK *p = (PL_WORK *)rec;

    if (rec != Player_work || !leading) return;
    leading = 0;
    REC16(rec, HELD) |= aim_held;
    REC16(rec, PRESSED) |= aim_pressed;
    /* after the step he took and the wall that stopped it: a shot of this pass leaves with the heading it has here */
    if (ground(p->f09)) follow(rec);
    else if (!passing(p->f09)) {
        put_down(rec);
        return;
    }
    stepped = 1;
}

/* The camera's step: the stance's view stands still with him, so it is set again here, where his place in this pass is final (collision, steps, lifts). */
void pc_hook_lock_run_camera(void) {
    int kept = stepped;

    stepped = 0;
    if (!view) return;
    if (Camera_work.state != AIM_VIEW) {
        view = 0;           /* the game put it down: a hit, a place of its own */
    } else if (kept) {
        Camera_set_aim_pitch((s16)REC16(Player_work, AIM_PITCH), 0x15E);
    } else if (Camera_work.f04 == 1 && Camera_work.follow_state == 0 && Camera_work.lock == 0 && Camera_work.mode == 0) {
        put_down(Player_work);  /* his own step did not run: a scene has him. While the scene has the camera too, this waits */
    }
}
