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

static bool option_on;            /* until the option table (m7-opttable1) holds the row: pc_game --aim-2.0 */
static s32 aim_pitch;
static s32 pending_x, pending_y;  /* the pass's look, until the game reads the pad for him */
static bool pending;
static bool used, in_play;        /* the game read the pad for him in this pass, in the last pass */
static s32 shot_yaw;              /* his heading after that pass's turn */

/* The one place that says whether the scheme is on. */
static bool aim_on(void) {
    return option_on;
}

void pc_aim_set(int on) {
    option_on = on != 0;
    aim_pitch = 0;
    pending = used = in_play = false;
    pc_input_want(PC_INPUT_AIM, option_on ? PC_INPUT_LOOK : 0);
}

int pc_aim_on(void) {
    return aim_on();
}

void pc_aim_pass(void) {
    if (!aim_on()) return;
    /* a look the last pass did not use is dropped here: a scene never sees what the mouse did during it */
    in_play = used;
    used = false;
    pending_x = pc_input_look_x();
    pending_y = pc_input_look_y();
    pending = true;
}

void pc_aim_player_input(void *rec) {
    PL_WORK *pl = rec;
    u16 turn;
    int i;

    if (!aim_on()) return;
    used = true;
    /* the game's own turn (a speed that ramps while a button is held) would fight the look */
    turn = pl->btn_turn_left | pl->btn_turn_right;
    for (i = 0; i < 4; i++) REC16(rec, REC_INPUT + 2 * i) &= (s16)~turn;
    if (pending) {
        /* once a pass: the hook can only use the look pc_aim_pass took for this pass */
        pending = false;
        pl->rot.y = (s16)((u32)(pl->rot.y + pending_x) & 0xFFF);
        aim_pitch = aim_pitch + pending_y;
        if (aim_pitch > PITCH_MAX) aim_pitch = PITCH_MAX;
        if (aim_pitch < -PITCH_MAX) aim_pitch = -PITCH_MAX;
    }
    shot_yaw = pl->rot.y & 0xFFF;
}

void pc_aim_stance_pitch(void *rec, int lock_on) {
    if (!aim_on()) return;
    if (lock_on) {
        /* the game moved its pitch towards the target: the aim carries on from there when the button is let go */
        aim_pitch = REC16(rec, REC_AIM_PITCH);
    } else {
        /* over what the stance's entry and its pitch buttons just wrote: the result is that of not running them */
        REC16(rec, REC_AIM_PITCH) = (s16)aim_pitch;
        REC16(rec, REC_AIM_PITCH_SPEED) = 0;
    }
}

int pc_aim_shot_pitch(int *pitch) {
    if (!aim_on()) return 0;
    *pitch = aim_pitch;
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
}

s32 pc_aim_pitch(void) {
    return aim_pitch;
}

void pc_aim_crosshair(PcAimCrosshair *out) {
    out->shown = aim_on() && in_play && pc_input_look_mouse();
    out->yaw = shot_yaw;
    out->pitch = aim_pitch;
}
