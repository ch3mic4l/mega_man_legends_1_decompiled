#include "eligible.h"

#include <stdio.h>

static PcInterpReason picture(const PcInterpPass *p) {
    if (p->skip_scene_draw) return PC_INTERP_SKIP_SCENE;
    if (p->skip_draw_otag) return PC_INTERP_SKIP_OTAG;
    if (p->skip_put_env) return PC_INTERP_SKIP_ENV;
    if (p->prim_bank) return PC_INTERP_BANK;
    if (p->menu) return PC_INTERP_MENU;
    if (p->display_24bit) return PC_INTERP_MOVIE;
    if (!p->full_clear) return PC_INTERP_NO_CLEAR;
    if (!p->has_camera) return PC_INTERP_NO_CAMERA;
    return PC_INTERP_OK;
}

static int64_t displacement(int32_t a, int32_t b, bool camera) {
    /* Camera_position_block stores sign-extended halfwords. Objects use full words. */
    if (camera) return (int32_t)(((uint32_t)b - (uint32_t)a + 32768u) & 65535u) - 32768;
    return (int64_t)b - a;
}

static bool moved(PcInterpPoint a, PcInterpPoint b, int limit, bool camera) {
    int64_t x = displacement(a.x, b.x, camera);
    int64_t y = displacement(a.y, b.y, camera);
    int64_t z = displacement(a.z, b.z, camera);
    /* Bound each component before squaring even for opposite int32 extremes. */
    if (x < -limit || x > limit || y < -limit || y > limit || z < -limit || z > limit) return true;
    return x*x + y*y + z*z > (int64_t)limit * limit;
}

bool pc_interp_follow_cut(PcFollowHistory *history, PcInterpPoint position, bool follows) {
    PcInterpPoint start = history->position;
    PcInterpPoint step = {
        (int32_t)displacement(start.x, position.x, true),
        (int32_t)displacement(start.y, position.y, true),
        (int32_t)displacement(start.z, position.z, true)
    };
    /* During a long fall speed exceeds 128 but gravity adds only three.
     * Compare vectors so a reversal at the same speed is still a cut. */
    bool cut = follows && history->sampled && moved(start, position, 128, true) &&
               (!history->stepped || moved(history->step, step, 3, false));
    *history = (PcFollowHistory){position, step, true, history->sampled && !cut};
    return cut;
}

static bool turned(unsigned a, unsigned b) {
    unsigned delta = (b - a) & 0xfffu;
    return delta > PC_INTERP_TURN_LIMIT && delta < 0x1000u - PC_INTERP_TURN_LIMIT;
}

PcInterpReason pc_interp_eligible(const PcInterpPass *previous, const PcInterpPass *current) {
    if (!previous) return PC_INTERP_FIRST;
    PcInterpReason reason = picture(current);
    if (reason != PC_INTERP_OK) return reason;
    reason = picture(previous);
    if (reason != PC_INTERP_OK) return reason;
    if (previous->stage != current->stage) return PC_INTERP_STAGE;
    if (previous->area != current->area) return PC_INTERP_AREA;
    if (current->vblanks < 2 || current->vblanks > 4) return PC_INTERP_INTERVAL;
    if (current->camera_reset) return PC_INTERP_RESET;
    if (moved(previous->eye, current->eye, PC_INTERP_EYE_LIMIT, true)) return PC_INTERP_EYE;
    if (turned(previous->yaw, current->yaw)) return PC_INTERP_YAW;
    if (turned(previous->pitch, current->pitch)) return PC_INTERP_PITCH;
    return PC_INTERP_OK;
}

PcInterpReason pc_interp_object(const PcInterpPoint *previous, const PcInterpPoint *current,
                                bool same_generation) {
    if (!previous) return PC_INTERP_NEW_OBJECT;
    if (!same_generation) return PC_INTERP_REUSED_SLOT;
    return moved(*previous, *current, PC_INTERP_OBJECT_LIMIT, false) ? PC_INTERP_TELEPORT : PC_INTERP_OK;
}

const char *pc_interp_reason(PcInterpReason reason) {
    const char *const names[] = {
        "ok", "first", "skip-scene", "skip-otag", "skip-env", "bank", "menu", "movie",
        "no-clear", "no-camera", "stage", "area", "interval", "reset", "eye", "yaw", "pitch",
        "new-object", "reused-slot", "teleport"
    };
    return (unsigned)reason < sizeof(names) / sizeof(*names) ? names[reason] : "unknown";
}

int pc_interp_log(char *out, size_t size, unsigned pass, const PcInterpPass *current, PcInterpReason reason) {
    return snprintf(out, size, "interp pass=%u stage=%u area=%u vblanks=%u reason=%s\n",
                    pass, current->stage, current->area, current->vblanks, pc_interp_reason(reason));
}
