/* 2.0 mouse and right-stick aim (aim.h). */
#include "aim.h"

#include "../input/input.h"
#include "plwork.h"

#define PITCH_MAX 0x200    /* Actor_aim_pitch_step's clamp */

/* The player record's fields PL_WORK does not name yet. PS1-layout: a halfword at a byte offset of the record. */
#define REC16(rec, off) (*(s16 *)((u8 *)(rec) + (off))) /* PS1-layout */
enum {
    REC_AIM_PITCH = 0x108,        /* the game's aim pitch */
    REC_AIM_PITCH_SPEED = 0x10C,  /* its speed while a pitch button is held */
    REC_INPUT = 0x11C             /* four halfwords: held, pressed and the two Player_step_input copies after them */
};

static int option_on;
static s32 aim_pitch;            /* the player's own: only the look moves it */
static int locked;               /* the game's lock-on set the pitch in the last pass that read the pad */
static s32 lock_pitch;           /* what it set: the shots' and the crosshair's while `locked`, never the player's own */
static int pending;              /* this pass's look has not reached him yet */
static int used, in_play;        /* the game read the pad for him in this pass, in the last pass */
static PL_WORK *player;          /* the record it read the pad for: his heading is read from it when the crosshair is asked for */

/* The pitch a shot takes now. */
static s32 shot_pitch(void) {
    return locked ? lock_pitch : aim_pitch;
}

/* The one place that says whether the scheme is on. */
static int aim_on(void) {
    return option_on;
}

void pc_aim_set(int on) {
    option_on = on != 0;
    aim_pitch = 0;
    pending = used = in_play = locked = 0;
    player = NULL;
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
    /* The last pass did not read the pad for him (a scene, a text box, a menu): its look is gone, whole units and the fraction of a unit the
     * input layer kept from it, so the first pass that reads the pad again turns by its own look alone. Between two passes that both read
     * the pad the fraction stays: slow motion adds up. */
    if (!used) {
        pc_input_look_restart();
        locked = 0;
    }
    in_play = used;
    used = 0;
    pending = 1;
}

void pc_aim_player_input(void *rec) {
    PL_WORK *pl = rec;
    u16 turn;
    int i;

    if (!aim_on()) return;
    used = 1;
    locked = 0; /* until this pass's stance step follows a target again */
    /* the game's own turn (a speed that ramps while a button is held) would fight the look */
    turn = pl->btn_turn_left | pl->btn_turn_right;
    for (i = 0; i < 4; i++) REC16(rec, REC_INPUT + 2 * i) &= (s16)~turn;
    if (pending) {
        /* once a pass: the look pc_input_pass took at the top of this pass */
        pending = 0;
        /* without a look the heading stays as the game wrote it: -0x80 and 0xF80 are one direction, but the game's own steps round them differently */
        if (pc_input_look_x() != 0) pl->rot.y = (s16)((u32)(pl->rot.y + pc_input_look_x()) & 0xFFF);
        aim_pitch = aim_pitch + pc_input_look_y();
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
    } else {
        /* over what the stance's entry and its pitch buttons just wrote: the result is that of not running them */
        REC16(rec, REC_AIM_PITCH) = (s16)aim_pitch;
        REC16(rec, REC_AIM_PITCH_SPEED) = 0;
    }
}

int pc_aim_shot_pitch(int *pitch) {
    if (!aim_on()) return 0;
    *pitch = shot_pitch();
    return 1;
}

int pc_aim_manual(void *rec, int *manual) {
    PL_WORK *pl = rec;

    if (!aim_on()) return 0;
    *manual = (REC16(rec, REC_INPUT) & pl->btn_snap_turn) == 0;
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
    out->shown = aim_on() && in_play && player != NULL && pc_input_look_mouse();
    /* His heading as it is now, not as hook 1 left it: the mode step that follows the hook in the same pass turns him too (the lock-on
     * turn of the aim stance, the quick turn, ...), and a shot takes the heading of the moment it is spawned (Player_start_hit_effect). */
    out->yaw = player != NULL ? player->rot.y & 0xFFF : 0;
    out->pitch = shot_pitch();
}
