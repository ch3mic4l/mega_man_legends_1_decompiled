#ifndef PC_UPSCALE_JITTER_H
#define PC_UPSCALE_JITTER_H

#include "upscale.h"
#include "../interp/eligible.h"
#include "../../gpu/vk/gpu_vk.h"

/* One sequence per renderer. Zero it on teardown, including device loss,
 * and on any skipped or abandoned picture. The caller supplies the identity
 * of the settings in force, even for changes that keep the same dimensions. */
typedef struct {
    UpscaleSize size;
    unsigned settings, stage, area, scene, screen, page;
    bool movie, loading, fading, placement;
    PcInterpPoint eye;
    int yaw, pitch;
} UpscaleView;

typedef struct {
    UpscaleView last;
    unsigned next, generation;
    bool started;
} UpscaleSequence;

enum {
    CUT_FIRST = 1, CUT_SIZE = 2, CUT_SETTING = 4, CUT_MAP = 8,
    CUT_SCENE = 16, CUT_SCREEN = 32, CUT_MOVIE = 64, CUT_LOAD = 128,
    CUT_FADE = 256, CUT_CAMERA = 512
};

static inline unsigned upscale_cuts(const UpscaleView *a, const UpscaleView *b) {
    if (!a) return CUT_FIRST;
    unsigned cuts = 0;
    if (a->size.width != b->size.width || a->size.height != b->size.height ||
        a->size.output_width != b->size.output_width || a->size.output_height != b->size.output_height)
        cuts |= CUT_SIZE;
    if (a->settings != b->settings) cuts |= CUT_SETTING;
    if (a->stage != b->stage || a->area != b->area) cuts |= CUT_MAP;
    if (a->scene != b->scene) cuts |= CUT_SCENE;
    if (a->screen != b->screen || a->page != b->page) cuts |= CUT_SCREEN;
    if (a->movie != b->movie) cuts |= CUT_MOVIE;
    if (a->loading != b->loading) cuts |= CUT_LOAD;
    if (!a->fading && b->fading) cuts |= CUT_FADE;
    /* The game says "placed" again for a camera that stays where the last picture had it: nothing to forget. */
    bool moved = a->eye.x != b->eye.x || a->eye.y != b->eye.y || a->eye.z != b->eye.z || a->yaw != b->yaw || a->pitch != b->pitch;
    /* Reuse N7's wrapped camera thresholds only. Missing OT, menu and
     * frame pacing are not camera cuts. */
    PcInterpPass before = {.full_clear=true, .has_camera=true, .eye=a->eye, .yaw=a->yaw, .pitch=a->pitch};
    PcInterpPass after = {.full_clear=true, .has_camera=true, .eye=b->eye, .yaw=b->yaw, .pitch=b->pitch,
                          .camera_reset=b->placement && moved, .vblanks=2};
    if (pc_interp_eligible(&before, &after) != PC_INTERP_OK) cuts |= CUT_CAMERA;
    return cuts;
}

/* Call on disable or abandonment, before ordinary drawing resumes. */
static inline void upscale_stop(UpscaleSequence *s) {
    *s = (UpscaleSequence){0};
    gpu_vk_jitter(0, 0);
}

/* Before the first primitive, once per rendered picture. Keep this frame
 * with that picture until upscale_run (including across a display flip).
 * -1 means do not dispatch, never reuse the previous history. */
static inline int upscale_begin(UpscaleSequence *s, const UpscaleView *view, UpscaleFrame *frame) {
    unsigned generation = gpu_vk_generation();
    unsigned cuts = upscale_cuts(s->started && s->generation == generation ? &s->last : NULL, view);
    unsigned index = cuts ? 0 : s->next;
    int phases = upscale_jitter(view->size, index, &frame->jitter_x, &frame->jitter_y);
    if (!phases || !gpu_vk_jitter(frame->jitter_x, frame->jitter_y)) {
        upscale_stop(s);
        return -1;
    }
    frame->reset = cuts != 0;
    *s = (UpscaleSequence){*view, (index + 1) % (unsigned)phases, generation, true};
    return (int)cuts;
}
#endif
