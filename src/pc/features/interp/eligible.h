#ifndef PC_INTERP_ELIGIBLE_H
#define PC_INTERP_ELIGIBLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* N7 camera capture (docs/design-2.0/interpolation.md, "Camera fallback").
 * Honor camera_reset first. Beyond 1393 world units or 1488 turn units show
 * the new pass unchanged. Object limit provisional. */
enum {
    PC_INTERP_EYE_LIMIT = 1393,
    PC_INTERP_OBJECT_LIMIT = 1024,
    PC_INTERP_TURN_LIMIT = 1488
};

typedef struct {
    int32_t x, y, z;
} PcInterpPoint;

typedef struct {
    unsigned stage, area;
    bool skip_scene_draw, skip_draw_otag, skip_put_env;
    unsigned prim_bank;
    bool menu, display_24bit, full_clear, has_camera;
    PcInterpPoint eye;
    int yaw, pitch; /* 0x1000 units per revolution */
    /* Incoming transition only. Any outright placement or restore sets reset. */
    bool camera_reset;
    unsigned vblanks; /* elapsed since the previous walk */
} PcInterpPass;

typedef enum {
    PC_INTERP_OK, PC_INTERP_FIRST, PC_INTERP_SKIP_SCENE, PC_INTERP_SKIP_OTAG,
    PC_INTERP_SKIP_ENV, PC_INTERP_BANK, PC_INTERP_MENU, PC_INTERP_MOVIE,
    PC_INTERP_NO_CLEAR, PC_INTERP_NO_CAMERA, PC_INTERP_STAGE, PC_INTERP_AREA,
    PC_INTERP_INTERVAL, PC_INTERP_RESET, PC_INTERP_EYE, PC_INTERP_YAW, PC_INTERP_PITCH,
    PC_INTERP_NEW_OBJECT, PC_INTERP_REUSED_SLOT, PC_INTERP_TELEPORT
} PcInterpReason;

/* Consecutive same-map, single-view samples. Clear on a gap. */
typedef struct {
    PcInterpPoint position, step;
    bool sampled, stepped;
} PcFollowHistory;

bool pc_interp_follow_cut(PcFollowHistory *history, PcInterpPoint position, bool follows);

/* Previous may be NULL. A menu means a menu pass, not a HUD over play. */
PcInterpReason pc_interp_eligible(const PcInterpPass *previous, const PcInterpPass *current);

/* Local to one keyed object in an eligible pair. NULL previous means no transform. */
PcInterpReason pc_interp_object(const PcInterpPoint *previous, const PcInterpPoint *current,
                                bool same_generation);
const char *pc_interp_reason(PcInterpReason reason);
/* Optional caller-owned log line. No output or retained state in the evaluator. */
int pc_interp_log(char *out, size_t size, unsigned pass, const PcInterpPass *current, PcInterpReason reason);

#endif
