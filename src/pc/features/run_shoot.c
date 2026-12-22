#include "run_shoot.h"
#include "pc_hooks.h"
#include "seekrec.h"
#include "plwork.h"
#include <string.h>

static int run_shoot;

void pc_run_shoot_set(int enabled) {
    run_shoot = enabled;
}

s32 Actor_try_weapon_request(u8 *actor, s32 request);

/* Stage triggers check the weapon again after the action handlers have
 * restored it. Only the buster may bypass that last check. */
int pc_run_can_interact(u8 *actor) {
    PL_WORK *p = (PL_WORK *)actor;
    /* PS1-layout: queued weapon +0x177 and request bits +0x176. */
    return run_shoot && p->f171 == 1 && (p->f174 & 0xC0) == 0x80 &&
           actor[0x177] != 2 && (actor[0x176] & 3) != 1;
}

/* PS1-layout: hide only buster inputs and requests across BOTH handlers.
 * The first chooses the action, the second may reset the attack animation
 * or suppress displacement if it sees a shot. Keep the snapshot per call. */
PcBuster pc_run_begin(u8 *actor) {
    PL_WORK *p = (PL_WORK *)actor;
    PcBuster shot = {0};
    /* PS1-layout: queued attack +0x177 and request bits +0x176. */
    if (!run_shoot || p->f171 != 1 || p->f09 > 6 || p->f09 == 3 || p->f09 == 5 ||
        (p->f174 & 0x40) || actor[0x177] == 2 || (actor[0x176] & 3) == 1)
        return shot;

    u16 held, pressed;
    /* PS1-layout: held +0x11C, pressed +0x11E, queue +0x177 and request +0x176. */
    memcpy(&held, actor + 0x11C, sizeof held);
    memcpy(&pressed, actor + 0x11E, sizeof pressed);
    u16 fire = p->btn_normal_attack;
    if (!p->f09 && !(held & (p->btn_forward | p->btn_back | p->btn_side_left | p->btn_side_right |
                             p->btn_turn_left | p->btn_turn_right | p->btn_modifier | p->btn_snap_turn)))
        return shot;
    if (((held | pressed) & (p->btn_special_attack | p->btn_aim)) ||
        (pressed & p->btn_jump) ||
        !(((held | pressed) & fire) || (p->f174 & 0x80) ||
          actor[0x177] == 1 || (actor[0x176] & 3) == 2))
        return shot;

    /* PS1-layout: +0x175..0x177 attack requests, +0x104 animation, +0x100 frame, +0x11C/0x11E pad. */
    shot = (PcBuster){held, pressed, p->f09, p->f174, actor[0x175],
                      actor[0x176], actor[0x177], actor[0x104], actor[0x100]};
    held &= ~fire;
    pressed &= ~fire;
    memcpy(actor + 0x11C, &held, sizeof held);
    memcpy(actor + 0x11E, &pressed, sizeof pressed);
    p->f174 &= 4;
    actor[0x176] &= ~3;
    actor[0x177] = 0;
    return shot;
}

/* PS1-layout: keep the original eligibility at the time of the press.
 * A run startup clears bit zero until its animation reaches the loop. */
void pc_run_end(u8 *actor, PcBuster shot) {
    PL_WORK *p = (PL_WORK *)actor;
    if (!(shot.held | shot.pressed | shot.flags | shot.request | shot.queued))
        return;
    /* PS1-layout: held +0x11C and pressed +0x11E. */
    memcpy(actor + 0x11C, &shot.held, sizeof shot.held);
    memcpy(actor + 0x11E, &shot.pressed, sizeof shot.pressed);
    if (shot.flags & 0x80) {
        /* PS1-layout: +0x104 weapon animation and +0x100 frame. */
        p->f174 = shot.flags | 6;
        actor[0x104] = shot.animation;
        actor[0x100] = shot.frame;
        return;
    }
    if (shot.action <= 1 && ((SeekRec *)actor)->target)
        return;
    /* PS1-layout: +0x175 eligibility, +0x176 request and +0x177 queued attack. */
    actor[0x176] |= shot.request & 3;
    actor[0x177] = shot.queued;
    u8 allowed = actor[0x175];
    actor[0x175] = shot.allowed;
    Actor_try_weapon_request(actor, 1);
    actor[0x175] = allowed;
}
