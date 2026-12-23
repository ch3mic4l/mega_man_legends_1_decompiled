/* Mouse aim on the completed game picture. Only host memory is written. */
#include "crosshair.h"
#include "aim.h"
#include "actorhelpers.h"
#include "gamedb.h"
#include "gte_state.h"
#include "memmap.h"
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

/* A straight launch before contact, steering or random spread. Slot 1
 * counts steps at the buster speed. Slot 2 has two speeds and slot 3
 * accelerates for its first fifteen steps. For attacks without a fixed
 * flight range keep the ordinary buster sight. */
static double reach(const PL_WORK *pl, int *special) {
    int slot = (pl->f174 & 0x40) ? pl->f170 : pl->f171;
    int frames, ramp;

    *special = (pl->f174 & 0x40) != 0;
    switch (slot) {
    case 2:
        return Weapon_get_slot_range(Player_work, 2) * ((s8)PLW_U8(0x507) >= 3 ? 120 : 100);
    case 3:
        frames = Weapon_get_slot_range(Player_work, 3);
        ramp = frames < 15 ? frames : 15;
        return 8.0 * ramp * (frames - (ramp - 1) * 0.5);
    case 8:
        /* Shl08_speed_scales in the equipped shell window. The velocity
         * is a unit vector in 12-bit fixed point, scaled by 16 per step. */
        return Weapon_get_slot_range(Player_work, 8) *
               *PS1_P(u16, PS1_OVL_WINDOW_FIRST + 0x8D8 + 2 * PLW_U8(0x536));
    case 13:
        /* Shl0d_beam_step_factors. The beam starts 30 units forward
         * of the weapon and reaches 64 steps at full extension. */
        return 30 + 64 * *PS1_P(s8, PS1_OVL_WINDOW_FIRST + 0xA58 + PLW_U8(0x55E));
    case 5:
        return Weapon_get_slot_range(Player_work, 5);
    case 6:
        return 90 * Weapon_get_slot_range(Player_work, 6);
    case 10:
        /* The ballistic shell has no flight timer. Show the point where
         * it returns to muzzle height, with gravity of two units/step. */
        return Weapon_get_slot_range(Player_work, 10);
    default:
        *special = 0;
        return Weapon_get_slot_range(Player_work, 1) * Projectile_homing_speed_table[pl->f4F4.f4FE];
    }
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

    int special;
    double distance = reach((const PL_WORK *)Player_work, &special);
    if (distance <= 0) return;
    s16 origin[3];
    /* PS1-layout: the two muzzle triples copied by Player_start_hit_effect. */
    memcpy(origin, &PLW_U8(special ? 0x3C8 : 0x3E0), sizeof(origin));
    int slot = special ? ((const PL_WORK *)Player_work)->f170 : 1;
    SVECTOR angles = {aim.pitch, aim.yaw, 0, 0};
    if (slot == 10) angles.vx -= 0x80;
    MATRIX launch;
    RotMatrixYXZ(&angles, &launch);
    const MATRIX *view = MEMMAP_PTR(SCRATCHPAD(8));
    const s32 *translation = MEMMAP_PTR(SCRATCHPAD(0x30)); /* unscaled, Camera_build_orbit_matrix */
    double drop = 0;
    if (slot == 10 || slot == 5) {
        /* y(n) - y(0) = n * vy + n * (n + 1). For downward
         * launches use the first step, the only forward sample. */
        double steps = launch.m[1][2] * distance / 4096.0 - 1;
        if (steps < 1) steps = 1;
        if (slot == 5 && steps > 151) steps = 151;
        distance *= steps;
        drop = steps * (steps + 1);
    }
    double world[3], camera[3];
    for (int i = 0; i < 3; i++) {
        world[i] = origin[i] - launch.m[i][2] * distance / 4096.0;
    }
    world[1] += drop;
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

void pc_crosshair_draw(PcOverlay *overlay, unsigned page) {
    if (page > 1 || !marks[page].visible || !pc_aim_on() || overlay->count > PC_OVERLAY_MAX_ITEMS - 4) return;
    PcOverlayPlace p = marks[page].centre;
    for (int i = 0; i < 2; i++) {
        PcOverlayColor ink = i ? (PcOverlayColor){255, 255, 255, 255} : (PcOverlayColor){0, 0, 0, 255};
        float length = (i ? 9 : 11) * PC_OVERLAY_GAME_PIXEL;
        float width = (i ? 1 : 3) * PC_OVERLAY_GAME_PIXEL;
        pc_overlay_box(overlay, p, length, width, 0, ink);
        pc_overlay_box(overlay, p, width, length, 0, ink);
    }
}
