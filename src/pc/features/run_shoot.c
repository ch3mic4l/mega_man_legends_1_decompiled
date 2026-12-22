#include "run_shoot.h"
#include "plwork.h"
#include <string.h>

static int run_shoot;

void pc_run_shoot_set(int enabled) {
    run_shoot = enabled;
}

static int enabled(void) {
    return run_shoot;
}

/* PS1-layout: the same held/edge words as ActButtons in actor_actions.c. */
static u16 buttons(const u8 *actor, int offset) {
    u16 value;
    memcpy(&value, actor + offset, sizeof(value));
    return value;
}

/* The linked row at index 1 admits moving requests and spawns the
 * homing projectile. Row 0 is the kick, including its hit impulse. */
static int moving_shot(const u8 *actor) {
    const PL_WORK *p = (const PL_WORK *)actor;
    /* PS1-layout: held and pressed words, request bits and queued weapon. */
    if (!enabled() || p->f171 != 1 || (p->f174 & 0x40) ||
        actor[0x177] == 2 || (actor[0x176] & 3) == 1) {
        return 0;
    }
    u16 held = buttons(actor, 0x11C);
    if ((held | buttons(actor, 0x11E)) & (p->btn_special_attack | p->btn_jump | p->btn_aim)) {
        return 0;
    }
    return (held & p->btn_normal_attack) || (p->f174 & 0x80) ||
           (actor[0x176] & 3) == 2; /* PS1-layout */
}

s32 Actor_try_move_forward(u8 *actor);
s32 Actor_try_move_left(u8 *actor, s32 use_edge);
s32 Actor_try_move_right(u8 *actor, s32 use_edge);
s32 Actor_try_move_back(u8 *actor, s32 use_edge);
s32 Actor_try_walk_forward(u8 *actor);
s32 Actor_try_side_step(u8 *actor, s32 use_edge);
s32 Actor_try_walk_backward(u8 *actor, s32 use_edge);
s32 Actor_try_weapon_request(u8 *actor, s32 request);

/* Aim and interactions have had first refusal. Pick movement before
 * requesting the shot so the weapon uses the independent channel. */
int pc_run_start(u8 *actor) {
    PL_WORK *p = (PL_WORK *)actor;
    if (!moving_shot(actor) || (!p->f09 && p->f0B)) {
        return 0;
    }
    if (buttons(actor, 0x11C) & p->btn_modifier) {
        u16 held = buttons(actor, 0x11C);
        if (p->f09 == 1 && (held & (p->f0B ? p->btn_back : p->btn_forward))) {
            /* Keep the current walk phase and footstep timing. */
            Actor_try_weapon_request(actor, 1);
            return 1;
        }
        if (!(Actor_try_walk_forward(actor) || Actor_try_side_step(actor, 0) ||
              Actor_try_walk_backward(actor, 0))) {
            return 0;
        }
    } else if (!(Actor_try_move_forward(actor) || Actor_try_move_left(actor, 0) ||
                 Actor_try_move_right(actor, 0) || Actor_try_move_back(actor, 0))) {
        return 0;
    }
    Actor_try_weapon_request(actor, 1);
    if (p->f174 & 0x80) p->f174 |= 6;
    return 1;
}

/* The backward chooser alone queues a press for idle. Use the same
 * request as the forward chooser, including repeats on held fire. */
void pc_hook_run_back(u8 *actor, u32 *pressed) {
    PL_WORK *p = (PL_WORK *)actor;
    if (moving_shot(actor) && (buttons(actor, 0x11C) & p->btn_back)) {
        Actor_try_weapon_request(actor, 1);
        *pressed &= ~p->btn_normal_attack;
    }
}

/* Direction changes pass through phase zero. Preserve the shot counter. */
int pc_run_keep_weapon(u8 *actor) {
    PL_WORK *p = (PL_WORK *)actor;
    if (enabled() && p->f09 == 2 && !p->f0A && p->f171 == 1 && (p->f174 & 0xC0) == 0x80) {
        p->f174 |= 6;
        return 1;
    }
    return 0;
}

/* Let the original walk step drive animation, turning and displacement.
 * With neither a pending request nor active bits it cannot return early.
 * Restore the active bit after the step, preserving its movement flags. */
u8 pc_run_walk_begin(u8 *actor) {
    PL_WORK *p = (PL_WORK *)actor;
    /* PS1-layout: queued weapon at +0x177. */
    if (enabled() && p->f171 == 1 && (p->f174 & 0xC0) == 0x80 && !actor[0x177]) {
        p->f174 &= ~0x80;
        return 0x80;
    }
    return 0;
}
