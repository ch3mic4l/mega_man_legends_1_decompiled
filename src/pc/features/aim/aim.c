/* 2.0 mouse and right-stick aim (aim.h). */
#include "aim.h"

#include "../input/input.h"
#include "plwork.h"

#define PITCH_MAX 0x200    /* Actor_aim_pitch_step's clamp */
#define STICK_TAIL 30      /* passes the stick's crosshair stays after the last pass he aimed in: one second of the game */
#define ACT_AIM_STANCE 0x0E /* his action byte in the aim stance (Actor_action_aim_target) */
#define WEAPON_ACTION 0xC0 /* +0x174: a weapon's action runs, the buster's (0x80) or the special weapon's (0x40): he fires */

/* The player record's fields PL_WORK does not name yet. PS1-layout: a halfword at a byte offset of the record. */
#define REC16(rec, off) (*(s16 *)((u8 *)(rec) + (off))) /* PS1-layout */
enum {
    REC_AIM_PITCH = 0x108,        /* the game's aim pitch */
    REC_AIM_PITCH_SPEED = 0x10C,  /* its speed while a pitch button is held */
    REC_LOCK_PITCH_SPEED = 0x10E, /* its speed while the lock-on follows a target */
    REC_INPUT = 0x11C             /* four halfwords: held, pressed and the two Player_step_input copies after them */
};

static int option_on;
static s32 aim_pitch;            /* the player's own: only the look moves it. As in the game, up is negative (Projectile_init_homing) */
static int locked;               /* the game's lock-on set the pitch in the last pass that read the pad */
static s32 lock_pitch;           /* what it set: the shots' and the crosshair's while `locked`, never the player's own */
static u16 pad_lock;             /* the stance's and the lock-on button, those that a gamepad holds */
static u16 pad_now, pad_was[2];  /* what the gamepads held in this pass and in the two before it */
static int own_in_record;        /* the game's field holds the player's own pitch, not a lock's */
static int pending;              /* this pass's look has not reached him yet */
static int looked;               /* this pass's look turned him, from `heading` */
static s16 heading;
static int used, in_play;        /* the game read the pad for him in this pass, in the last pass */
static PL_WORK *player;          /* the record it read the pad for: his heading is read from it when the crosshair is asked for */
static int aim_age;              /* passes since the last one he aimed in (aimed), STICK_TAIL + 1: longer ago than the crosshair stays, or never */

/* The pitch a shot takes now. */
static s32 shot_pitch(void) {
    return locked ? lock_pitch : aim_pitch;
}

/* The stick's part of the crosshair's rule (aim.h): in the pass that just ended the game read the pad for him and he aimed. The right stick was
 * out of its dead zone, he stood in the aim stance, the lock-on followed a target, or a weapon's action ran. Walking, turning with the game's own buttons and jumping are none of them. */
static int aimed(void) {
    return used && player != NULL &&
           (pc_input_look_stick() || locked || player->f09 == ACT_AIM_STANCE || (player->f174 & WEAPON_ACTION) != 0);
}

/* The one place that says whether the scheme is on. */
static int aim_on(void) {
    return option_on;
}

void pc_aim_set(int on) {
    option_on = on != 0;
    aim_pitch = 0;
    pending = looked = used = in_play = locked = pad_lock = own_in_record = 0;
    pad_now = pad_was[0] = pad_was[1] = 0;
    player = NULL;
    aim_age = STICK_TAIL + 1;
    pc_input_want(PC_INPUT_AIM, option_on ? PC_INPUT_LOOK : 0);
}

int pc_aim_on(void) {
    return aim_on();
}

int pc_aim_steered(void) {
    return used;
}

void pc_aim_pass(void) {
    if (!aim_on()) return;
    /* the clock of the stick's crosshair runs in every pass, also in those that do not read the pad: a menu or a text longer than its tail ends it */
    if (aimed()) aim_age = 0;
    else if (aim_age <= STICK_TAIL) aim_age++;
    /* The last pass did not read the pad for him (a scene, a text box, a menu): its look is gone, whole units and the fraction of a unit the
     * input layer kept from it, so the first pass that reads the pad again turns by its own look alone. Between two passes that both read
     * the pad the fraction stays: slow motion adds up. */
    if (!used) {
        pc_input_look_restart();
        locked = 0;
    }
    /* The game's word lags behind the pad by a pass or two, no more. A button that no gamepad held for so long is a key's or the mouse's,
     * also when the word never dropped it: both were held and the pad was let go or unplugged. */
    pad_was[1] = pad_was[0];
    pad_was[0] = pad_now;
    pad_now = pc_input_gamepad_held();
    pad_lock &= pad_now | pad_was[0] | pad_was[1];
    in_play = used;
    used = looked = 0;
    pending = 1;
}

void pc_aim_player_input(void *rec) {
    PL_WORK *pl = rec;
    u16 turn, held, press;
    int i;

    if (!aim_on()) return;
    used = 1;
    locked = 0; /* until this pass's stance step follows a target again */
    /* A gamepad's press levels his aim, as the original's stance does at its start: the stick's crosshair is gone a second after he
     * aimed, and nothing shows an old pitch then. The stance's
     * own button always does, the other one when it comes first. Kept until the button is let go in the game's own word, or two passes after
     * the pad's (pc_aim_pass). */
    held = (u16)REC16(rec, REC_INPUT) & (pl->btn_aim | pl->btn_snap_turn);
    pad_now |= pc_input_gamepad_held();
    press = pc_input_gamepad_held() & held & ~pad_lock;
    if ((press & pl->btn_aim) || (press && pad_lock == 0)) aim_pitch = 0;
    pad_lock = (pad_lock | pc_input_gamepad_held()) & held;
    /* the game's own turn (a speed that ramps while a button is held) would fight the look */
    turn = pl->btn_turn_left | pl->btn_turn_right;
    for (i = 0; i < 4; i++) REC16(rec, REC_INPUT + 2 * i) &= (s16)~turn;
    if (pending) {
        /* once a pass: the look pc_input_pass took at the top of this pass */
        pending = 0;
        looked = pc_input_look_x() != 0;
        heading = pl->rot.y;
        /* without a look the heading stays as the game wrote it: -0x80 and 0xF80 are one direction, but the game's own steps round them differently */
        if (pc_input_look_x() != 0) pl->rot.y = (s16)((u32)(pl->rot.y + pc_input_look_x()) & 0xFFF);
        aim_pitch = aim_pitch - pc_input_look_y(); /* the look's up is positive */
        if (aim_pitch > PITCH_MAX) aim_pitch = PITCH_MAX;
        if (aim_pitch < -PITCH_MAX) aim_pitch = -PITCH_MAX;
    }
    player = pl;
}

void pc_aim_stance_pitch(void *rec, int lock_on) {
    if (!aim_on()) return;
    if (lock_on) {
        /* the game moved its pitch towards the target: this pass's shots take it. The player's own pitch waits, moved by the look alone, and is
         * back as soon as the button is let go or the target is gone. */
        locked = 1;
        lock_pitch = REC16(rec, REC_AIM_PITCH);
        own_in_record = 0;
        /* the stick does not move, unseen, what comes back when the target dies in the hold */
        if (pad_lock) aim_pitch = 0;
    } else {
        /* over what the stance's entry and its pitch buttons just wrote: the result is that of not running them */
        REC16(rec, REC_AIM_PITCH) = (s16)aim_pitch;
        REC16(rec, REC_AIM_PITCH_SPEED) = 0;
        own_in_record = 1;
    }
}

int pc_aim_shot_pitch(int *pitch) {
    if (!aim_on()) return 0;
    *pitch = shot_pitch();
    return 1;
}

/* The lock-on is held: the button that asks for it, or a gamepad's aim button alone. */
static int lock_asked(void *rec) {
    PL_WORK *pl = rec;

    return (REC16(rec, REC_INPUT) & pl->btn_snap_turn) != 0 || (pad_lock & pl->btn_aim) != 0;
}

int pc_aim_lock_held(void *rec) {
    return aim_on() && (REC16(rec, REC_INPUT) & ((PL_WORK *)rec)->btn_aim) != 0 && lock_asked(rec);
}

int pc_aim_manual(void *rec, int *manual) {
    PL_WORK *pl = rec;

    if (!aim_on()) return 0;
    *manual = !lock_asked(rec);
    if (*manual) return 1;
    /* the game asks only with a target there: its lock follows in this step. The look does not turn him in it: a fast one is quicker than the
     * lock's own turn (0x80 a pass) and would keep every shot beside the target */
    if (looked) pl->rot.y = heading;
    looked = 0;
    if (own_in_record) {
        /* the lock begins in this step, from level as in the original, not from the player's own pitch */
        REC16(rec, REC_AIM_PITCH) = REC16(rec, REC_LOCK_PITCH_SPEED) = 0;
        own_in_record = 0;
    }
    return 1;
}

void pc_aim_player_placed(void *rec) {
    (void)rec;
    aim_pitch = 0;
    locked = 0;
}

s32 pc_aim_pitch(void) {
    return aim_pitch;
}

void pc_aim_crosshair(PcAimCrosshair *out) {
    out->shown = aim_on() && in_play && player != NULL &&
                 (pc_input_look_mouse() || (pc_input_stick_there() && aim_age <= STICK_TAIL));
    /* His heading as it is now, not as hook 1 left it: the mode step that follows the hook in the same pass turns him too (the lock-on
     * turn of the aim stance, the quick turn, ...), and a shot takes the heading of the moment it is spawned (Player_start_hit_effect). */
    out->yaw = player != NULL ? player->rot.y & 0xFFF : 0;
    out->pitch = shot_pitch();
}
