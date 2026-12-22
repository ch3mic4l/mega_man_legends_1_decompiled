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

/* Keep the stock chooser for competing requests, aim, walk and jump.
 * A live buster may finish after Square is released. */
int pc_fire_blocks_move(const u8 *actor) {
    const PL_WORK *p = (const PL_WORK *)actor;
    u16 held;
    /* PS1-layout: request flags at 0x176 and queued request at 0x177. */
    if (!enabled() || p->f171 != 0 || (p->f174 & 0x40) ||
        actor[0x177] == 2 || (actor[0x176] & 3) == 1) {
        return 1;
    }
    /* PS1-layout: held and edge words at 0x11C/0x11E, request bytes at 0x176/0x177. */
    held = buttons(actor, 0x11C);
    return (held & (p->btn_special_attack | p->btn_modifier | p->btn_aim | p->btn_jump)) ||
           (buttons(actor, 0x11E) & (p->btn_jump | p->btn_special_attack)) ||
           !(held & (p->btn_forward | p->btn_back | p->btn_side_left | p->btn_side_right)) ||
           !((held & p->btn_normal_attack) || (p->f174 & 0x80) ||
             actor[0x177] == 1 || (actor[0x176] & 3) == 2);
}

s32 Actor_try_move_forward(u8 *actor);
s32 Actor_try_move_left(u8 *actor, s32 use_edge);
s32 Actor_try_move_right(u8 *actor, s32 use_edge);
s32 Actor_try_move_back(u8 *actor, s32 use_edge);
s32 Actor_try_weapon_request(u8 *actor, s32 request);

/* Idle has already given aim and interactions first refusal. Pick the
 * direction before requesting the shot so the game selects its run pose. */
int pc_run_start(u8 *actor) {
    /* PS1-layout: idle substate at 0x0B. */
    if (pc_fire_blocks_move(actor) || actor[0xB] ||
        !(Actor_try_move_forward(actor) || Actor_try_move_left(actor, 0) ||
          Actor_try_move_right(actor, 0) || Actor_try_move_back(actor, 0))) {
        return 0;
    }
    Actor_try_weapon_request(actor, 1);
    pc_run_keep_weapon(actor);
    return 1;
}

/* Backward movement normally queues a press for idle. Service held fire
 * each pass here as the other three facings do, including repeat shots. */
void pc_hook_run_back(u8 *actor, u32 *pressed) {
    if (!pc_fire_blocks_move(actor)) {
        Actor_try_weapon_request(actor, 1);
        *pressed &= ~((PL_WORK *)actor)->btn_normal_attack;
    }
}

void pc_hook_run_weapon_kind(u8 *actor, s32 selector, s32 *kind) {
    /* PS1-layout: movement action at 0x09. */
    if (actor[9] == 2 && (selector == 0 || selector == 4) && !pc_fire_blocks_move(actor)) {
        *kind = 1; /* request 1 uses the independent animation instead of cancelling the run */
    }
}

/* Direction changes run through phase zero. Keep the active shot and
 * its frame counter across the reset, including a shot begun at rest. */
int pc_run_keep_weapon(u8 *actor) {
    /* PS1-layout: action/phase at 0x09/0x0A, weapon at 0x171 and flags at 0x174. */
    if (enabled() && actor[9] == 2 && actor[0xA] == 0 && actor[0x171] == 0 &&
        (actor[0x174] & 0xC0) == 0x80) {
        /* PS1-layout: 0x174 selects the secondary animation and blend mode. */
        actor[0x174] |= 6;
        return 1;
    }
    return 0;
}

void pc_hook_run_pose(u8 *actor) {
    /* PS1-layout: action 0x09, weapon 0x171 and attack flags 0x174. */
    if (enabled() && actor[9] == 2 && actor[0x171] == 0 && (actor[0x174] & 0xC0) == 0x80) {
        /* Actor_anim_select does not write the mode until the next step. */
        /* PS1-layout: secondary pose mode halfword at 0x106..0x107. */
        actor[0x106] = 2;
        actor[0x107] = 0;
    }
}

/* Only action 2 owns run speed. Consume a pending impulse exactly once
 * without a second move. Stationary and airborne recoil stay original. */
int pc_run_owns_speed(u8 *actor) {
    /* PS1-layout: action 0x09 and weapon 0x171. */
    if (!enabled() || actor[9] != 2 || actor[0x171] != 0) {
        return 0;
    }
    /* PS1-layout: four-byte recoil impulse at 0x198. */
    memset(actor + 0x198, 0, 4);
    return 1;
}
