#ifndef PC_INTERP_MOTION_H
#define PC_INTERP_MOTION_H

#include "common.h"
#include "../precise/record.h"
#include "../../gpu/vk/vk_backend.h"
#include <stdbool.h>
#include <stdio.h>

/* Motion vectors for the velocity picture (docs/design-2.0/motion-vectors.md; renderer-plan.md, row P6). Not game-facing:
 * nothing here writes the game's RAM, a GP0 word or a pixel of the colour picture.
 *
 * Every polygon on its way to the Vulkan renderer gets, per corner, the corner's place in the previous game pass minus its
 * place in this one, from the answers of between.c (the one resolver: records, history, keys, cut rules), or the class that
 * says why there is none. A polygon has a vector only when every corner has one; else it takes its first such corner's
 * class and the vector (0, 0). Lines, rectangles and whatever comes without an ordering-table address are NO_RECORD.
 *
 * The numbers are the velocity picture's fourth channel (vk_backend.h, GPU_VK_MOTION_*). */
typedef enum {
    PC_MOTION_KNOWN = GPU_VK_MOTION_KNOWN,
    PC_MOTION_NO_RECORD = GPU_VK_MOTION_NO_RECORD,      /* no projection record: a 2D element, a hand-built corner, an expired or foreign id */
    PC_MOTION_CUT = GPU_VK_MOTION_CUT,                  /* the two passes are no pair (pc_interp_eligible, the camera's cut rules, a broken list) */
    PC_MOTION_NEW_OBJECT = GPU_VK_MOTION_NEW_OBJECT,    /* its object or part was not drawn in the pass before */
    PC_MOTION_OBJECT_JUMP = GPU_VK_MOTION_OBJECT_JUMP,  /* its object moved beyond its kind's limit, or its slot was reused */
    PC_MOTION_UNRESOLVED = GPU_VK_MOTION_UNRESOLVED,    /* the resolver refused it: a wrapped coordinate, another lens */
    PC_MOTION_CLASSES = GPU_VK_MOTION_CLASSES
} PcMotionClass;

const char *pc_motion_class_name(unsigned cls);

/* The one function that says whether motion vectors are wanted: MML_VK_VELOCITY=1 today (vk/velocity.h). */
bool pc_motion_wanted(void);
/* Once before boot, when wanted: the answers (pc_between_answers) and the sink switch's callback. False: not wanted, or
 * the answers could not be switched on. */
bool pc_motion_enable(void);
bool pc_motion_on(void);
/* The same in play, for FSR 2.3 and 3.1 (features/upscale/live.c), at the top of a pass. pc_motion_stop gives everything back that
 * pc_motion_start took; what a developer switched on before stays. */
bool pc_motion_start(void);
void pc_motion_stop(void);
/* Top of every pass (after pc_between_pass): the stage the counts of the polygons drawn next go to. */
void pc_motion_pass(int stage);

#define PC_MOTION_STAGES 64
typedef struct {
    uint64_t polygons[PC_MOTION_STAGES + 1][PC_MOTION_CLASSES];     /* per stage (others under PC_MOTION_STAGES), by class */
} PcMotionStats;
const PcMotionStats *pc_motion_stats(void);
/* `motion: stage S polygons N known K no-record ... ` per stage with polygons, then the total. */
void pc_motion_report(FILE *out);

/* between.c: one corner of a polygon the ordering-table walk is drawing now. `exact`: the place pc_steady_corner gave it
 * when it is drawn there, NULL when it is drawn at its whole pixel. `by`: previous place minus this one, in PS1 pixels,
 * in the same kind of place (exact against exact, whole pixel against whole pixel). */
PcMotionClass pc_between_motion(const PcVertex *v, u32 word, const GpuVkCorner *exact, float by[2]);

#endif
