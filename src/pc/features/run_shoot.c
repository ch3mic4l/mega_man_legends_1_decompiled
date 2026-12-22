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

/* PS1-layout: hide only buster inputs and requests across BOTH handlers.
 * The first chooses the action, the second may reset the attack animation
 * or suppress displacement if it sees a shot. Keep the snapshot per call. */
PcBuster pc_run_begin(u8 *actor) {
    PL_WORK *p = (PL_WORK *)actor;
    PcBuster shot = {0};
    if (!run_shoot || p->f171 != 1 || p->f09 > 6 || p->f09 == 3 || p->f09 == 5 ||
        (p->f174 & 0x40) || actor[0x177] == 2 || (actor[0x176] & 3) == 1)
        return shot;

    u16 held, pressed;
    memcpy(&held, actor + 0x11C, sizeof held);
    memcpy(&pressed, actor + 0x11E, sizeof pressed);
    u16 fire = p->btn_normal_attack;
    if (((held | pressed) & (p->btn_special_attack | p->btn_aim)) ||
        (pressed & p->btn_jump) ||
        !(((held | pressed) & fire) || (p->f174 & 0x80) ||
          actor[0x177] == 1 || (actor[0x176] & 3) == 2))
        return shot;

    shot = (PcBuster){held, pressed, p->f09, actor[0x174], actor[0x175],
                      actor[0x176], actor[0x177], actor[0x104], actor[0x100]};
    held &= ~fire;
    pressed &= ~fire;
    memcpy(actor + 0x11C, &held, sizeof held);
    memcpy(actor + 0x11E, &pressed, sizeof pressed);
    actor[0x174] &= 4;
    actor[0x176] &= ~3;
    actor[0x177] = 0;
    return shot;
}

/* PS1-layout: keep the original eligibility at the time of the press.
 * A run startup clears bit zero until its animation reaches the loop. */
void pc_run_end(u8 *actor, PcBuster shot) {
    if (!(shot.held | shot.pressed | shot.flags | shot.request | shot.queued))
        return;
    memcpy(actor + 0x11C, &shot.held, sizeof shot.held);
    memcpy(actor + 0x11E, &shot.pressed, sizeof shot.pressed);
    if (shot.flags & 0x80) {
        actor[0x174] = shot.flags | 6;
        actor[0x104] = shot.animation;
        actor[0x100] = shot.frame;
        return;
    }
    if (shot.action <= 1 && ((SeekRec *)actor)->target)
        return;
    actor[0x176] |= shot.request & 3;
    actor[0x177] = shot.queued;
    u8 allowed = actor[0x175];
    actor[0x175] = shot.allowed;
    Actor_try_weapon_request(actor, 1);
    actor[0x175] = allowed;
}
