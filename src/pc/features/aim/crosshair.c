/* Mouse aim on the completed game picture. Restore the map probe workspace before returning. */
#include "crosshair.h"
#include "aim.h"
#include "targets.h"
#include "actorhelpers.h"
#include "actorhit.h"
#include "gamedb.h"
#include "gte_state.h"
#include "memmap.h"
#include "movecheck.h"
#include "ps1ops.h"
#include "plwork.h"
#include "psyq/libgte.h"

#include <string.h>

extern u32 D_80098934[];
extern GameDB Display_buffers[];
extern u8 Projectile_homing_speed_table[];

typedef struct {
    int visible;
    PcOverlayPlace centre;
} Mark;
NATIVE_ONLY(Mark);

static Mark marks[2];

extern u8 Projectile_homing_contact_bounds[];

/* The equipped SHL window holds the bounds assigned to +0x78 by each
 * launch routine (config/symbols.us.ovl.shl_*.txt). Child pool IDs all
 * have class 0x10. Probe current, previous in Contact_probe_actor order. */
static int endpoint(int slot, SVECTOR angles, double world[3]) {
    static const unsigned bounds[] = {
        0, 0, 0x808, 0x618, 0, 0xDB0, 0x890, 0, 0x8CC, 0xEF8, 0x704, 0x77C, 0, 0xAA8
    };
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    if (slot < 1 || slot > 13 || !bounds[slot]) slot = 1;
    s32 *box = slot == 1 ? (s32 *)Projectile_homing_contact_bounds :
               PS1_P(s32, PS1_OVL_WINDOW_FIRST + bounds[slot]);
    int range = Weapon_get_slot_range(Player_work, slot);
    int steps = range, speed, gravity = 0;
    switch (slot) {
    case 2:
        speed = (s8)PLW_U8(0x507) >= 3 ? 120 : 100;
        /* Even-sized random ranges have a mean of -1 after doubling. */
        angles.vx--;
        angles.vy--;
        break;
    case 3: speed = 8; break;
    case 5: speed = range; gravity = 512; steps = 151; break;
    case 6:
        angles.vx -= 24;
        speed = range + 16;
        gravity = 512;
        steps = 90;
        break;
    case 8: speed = *PS1_P(u16, PS1_OVL_WINDOW_FIRST + 0x8D8 + 2 * PLW_U8(0x536)); break;
    case 9: speed = 50; steps = range / 50 - 1; break;
    case 10:
        angles.vx -= 0x80;
        speed = range;
        gravity = 512;
        steps = 256; /* two complete periods of the signed vertical speed */
        break;
    case 11: angles.vx = 0; speed = 40; gravity = 512; steps = 256; break;
    case 13:
        speed = *PS1_P(s8, PS1_OVL_WINDOW_FIRST + 0xA58 + PLW_U8(0x55E));
        steps = 64;
        break;
    default: speed = Projectile_homing_speed_table[pl->f4F4.f4FE]; break;
    }
    if (steps <= 0 || speed <= 0 || !PS1_GET_SCRATCH_WORD(0x48)) return 0;
    MATRIX launch;
    RotMatrixYXZ(&angles, &launch);
    s16 point[4] = {0}, previous[4];
    /* PS1-layout: muzzle triples copied by Player_start_hit_effect. */
    memcpy(point, slot == 1 ? &PLW_U8(0x3E0) : &PLW_U8(0x3C8), 6);
    s32 pos[3], velocity[3];
    for (int i = 0; i < 3; ++i) {
        int axis = -launch.m[i][2];
        pos[i] = point[i] * 256;
        if (slot == 13) pos[i] += (axis * 30) >> 4;
        velocity[i] = slot == 3 ? 0 : (s16)((axis * speed) >> 4);
    }
    u8 saved[1024];
    memcpy(saved, MEMMAP_PTR(SCRATCHPAD(0)), sizeof(saved));
    memcpy(previous, point, sizeof(point));
    if (slot == 5) {
        /* Shl05 launches with the previous point four horizontal steps back. */
        for (int i = 0; i <= 2; i += 2)
            previous[i] = (pos[i] - 4 * velocity[i] + 128) >> 8;
    }
    int hit = 0;
    SVECTOR way = {-launch.m[0][2], -launch.m[1][2], -launch.m[2][2], 0};
    pc_targets_begin(slot, box);
    for (int n = 0; n <= steps; ++n) {
        for (int i = 0; i < 3; ++i) point[i] = (pos[i] + (slot == 5 ? 128 : 0)) >> 8;
        /* Shl05_resolve_shot_contact corrects the new point before the
         * next flying update probes it. Stop at that first bounce. */
        if (slot == 5) {
            StgPos dst, src;
            memcpy(&dst, point, sizeof(dst));
            memcpy(&src, previous, sizeof(src));
            hit = Contact_move_effect(&dst, &src, 1, box);
            memcpy(point, &dst, sizeof(dst));
            if (hit) break;
        }
        hit = pc_targets_stop(pos, point, previous);
        if (hit) break;
        hit = Map_probe_move_blocked((u8 *)point, (u8 *)previous, box, 0x10);
        /* A blocked launch or world wrap has no free segment to search.
         * Shl05's bounce above stays on the shot's whole step, as in the game:
         * its mark can step 3 to 6 pixels along a side wall, also backwards.
         * Halving that step missed real shots by 6.621 pixels (limit 4).
         * For ordinary map stops walk along the original stride so short axes
         * don't accumulate error. The first blocked point counts: behind a
         * corner the way can be free again, so halving would miss it. */
        if (hit > 0 && n && point[1] - previous[1] < 32768 && previous[1] - point[1] < 32768) {
            s16 sample[4] = {0};
            for (int part = 1; part <= 128; ++part) {
                for (int i = 0; i < 3; ++i)
                    sample[i] = previous[i] + (((point[i] - previous[i]) * part + 64) >> 7);
                if (Map_probe_move_blocked((u8 *)sample, (u8 *)previous, box, 0x10)) break;
            }
            memcpy(point, sample, sizeof(sample)); /* part 128 is the blocked point itself */
        }
        if (hit || n == steps) break;
        memcpy(previous, point, sizeof(point));
        if (pc_targets_steer(n + 1, point, &way)) {
            velocity[0] = (s16)((way.vx * speed) >> 4);
            velocity[1] = (s16)((way.vy * speed) >> 4);
            velocity[2] = (s16)((way.vz * speed) >> 4);
        }
        velocity[1] = (s16)(velocity[1] + gravity);
        for (int i = 0; i < 3; ++i) {
            if (slot == 3 && n < 15) velocity[i] += -launch.m[i][2] / 2;
            if (slot == 5) {
                if (velocity[i] > 0x6000) velocity[i] = 0x6000;
                if (velocity[i] < -0x6000) velocity[i] = -0x6000;
            }
            pos[i] += velocity[i];
        }
    }
    pc_targets_end();
    memcpy(MEMMAP_PTR(SCRATCHPAD(0)), saved, sizeof(saved));
    if (!hit && (slot == 10 || slot == 11)) return 0;
    for (int i = 0; i < 3; ++i) world[i] = point[i];
    return 1;
}

/* At frame top the OT about to be submitted belongs to the pass just
 * closed. Its display environment shows the OTHER page. Keep both marks
 * until the presenter knows which page the GPU actually displays. */
void pc_crosshair_capture(void) {
    PcAimCrosshair aim;
    pc_aim_crosshair(&aim);
    if (!aim.shown) {
        memset(marks, 0, sizeof(marks));
        return;
    }
    int page = D_80098934[0] == PS1_A(&Display_buffers[1]);
    Mark *mark = &marks[page];
    mark->visible = 0;
    if (D_80098934[0] != PS1_A(&Display_buffers[page])) return;

    const PL_WORK *pl = (const PL_WORK *)Player_work;
    int special = (pl->f174 & 0x40) != 0;
    double world[3], camera[3];
    SVECTOR angles = {aim.pitch, aim.yaw, 0, 0};
    if (!endpoint(special ? pl->f170 : pl->f171, angles, world)) return;
    const MATRIX *view = MEMMAP_PTR(SCRATCHPAD(8));
    const s32 *translation = MEMMAP_PTR(SCRATCHPAD(0x30));
    for (int i = 0; i < 3; i++) {
        camera[i] = translation[i];
        for (int j = 0; j < 3; j++) camera[i] += view->m[i][j] * world[j] / 4096.0;
    }
    if (camera[2] <= 0) return;
    double scale = (pc_gte.ctrl[26] & 0xffffu) / camera[2];
    double x = (s32)pc_gte.ctrl[24] / 65536.0 + camera[0] * scale;
    double y = (s32)pc_gte.ctrl[25] / 65536.0 + camera[1] * scale;
    if (x < 0 || x >= 320 || y < 0 || y >= 240) return;
    mark->centre = (PcOverlayPlace){PC_OVERLAY_CENTRE, (x - 159.5) / 240, (y - 119.5) / 240};
    mark->visible = 1;
}

/* Neither display page can reuse a sight from before a change of controls. */
void pc_crosshair_clear(void) {
    memset(marks, 0, sizeof(marks));
}

int pc_crosshair_place(unsigned page, PcOverlayPlace *centre) {
    if (page > 1 || !marks[page].visible) return 0;
    *centre = marks[page].centre;
    return 1;
}

void pc_crosshair_draw(PcOverlay *overlay, unsigned page) {
    if (page > 1 || !marks[page].visible || !pc_aim_on()) return;
    pc_crosshair_mark(overlay, marks[page].centre);
}
