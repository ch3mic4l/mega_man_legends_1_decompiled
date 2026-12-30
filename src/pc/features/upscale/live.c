/* live.h: from the option to the pictures the window sends through FSR 2.3 or 3.1. */
#include "live.h"

#include "picture.h"
#include "../interp/motion.h"
#include "../options/option_table.h"
#include "../../gpu/gpu_select.h"
#ifdef MML_VK
#include "game_view.h"
#include "../../gte/gte_state.h"
#include "../../runtime/clock.h"
#endif

#define FIRST_TEMPORAL 2    /* graphics.upscaler: off, fsr1, fsr2.3, fsr3.1 */
#define GTE_H 26            /* the lens: the distance of the screen (SetGeomScreen) */

/* The kit runs, the renderer draws and the player chose it: which one, or -1. */
static int version(void) {
    int value = gpu_select_mode() == GPU_SELECT_VULKAN ? pc_option(PC_OPT_UPSCALER) : 0;

    return value >= FIRST_TEMPORAL ? value - FIRST_TEMPORAL : -1;
}

/* In force, or as good as in force until the device has been asked. */
static int drawn_for(void) {
    return version() >= 0 || (gpu_select_mode() == GPU_SELECT_VULKAN && pc_option_upscaler_awaited() != 0);
}

int pc_upscale_scale(int scale) {
    if (!drawn_for()) return scale;
    /* the row reads "native" until a version is in force */
    return pc_option_drawn_scale(version() >= 0 ? pc_option(PC_OPT_UPSCALER_QUALITY) : pc_option_stored(PC_OPT_UPSCALER_QUALITY), scale);
}

int pc_upscale_edge(void) {
    static int was;
    int on = drawn_for(), changed = on != was;

    was = on;
    if (changed) gpu_select_inputs(on);
    return changed;
}

/* A failure is for the size and the quality it came with: another choice, or a window of another size, tries again. */
static void retry(void) {
    static int resolution, quality;
    static UpscaleSize window;
    UpscaleSize now = {0, 0, 0, 0};
    int r = pc_option_stored(PC_OPT_RESOLUTION), q = pc_option_stored(PC_OPT_UPSCALER_QUALITY);

    (void)pc_upscale_output(640, 480, &now);
    if (pc_upscale_failure() == NULL ||
        (r == resolution && q == quality && now.output_width == window.output_width && now.output_height == window.output_height)) {
        if (pc_upscale_failure() == NULL) {
            resolution = r;
            quality = q;
            window = now;
        }
        return;
    }
    pc_upscale_retry();
    pc_option_upscaler_failed(-1);
}

#ifdef MML_VK
static UpscaleSequence sequence;
static int on, missing;
static u32 serial, last_vblank;

static void stop(void) {
    upscale_stop(&sequence);
    pc_upscale_forget();
    if (on) pc_motion_stop();
    on = 0;
}

void pc_upscale_pass(unsigned vblanks) {
    extern GameDB Display_buffers[];
    const RECT clip = Display_buffers[g_scratch[0] & 1].draw.clip;      /* where the picture after this boundary is drawn */
    const unsigned scale = gpu_select_scale(), passed = vblanks - last_vblank;
    const int page = clip.y != 0;
    PcUpscalePicture p = {.version = -1};
    int which;

    last_vblank = vblanks;
    if (pc_upscale_failure() != NULL && version() >= 0) pc_option_upscaler_failed(version());
    retry();
    which = version();
    pc_upscale_want(which);
    if (which < 0 || !gpu_select_inputs_made() || scale < 2) {      /* off, or the frame edge that makes the inputs is still to come */
        if (on || sequence.started) stop();
        missing = which < 0 ? 0 : missing + 1;
        if (missing == 10) pc_upscale_fail("no graphics memory for its inputs");
        return;
    }
    missing = 0;
    if (!on) {
        if (!pc_motion_start()) {
            pc_upscale_fail("no memory for the motion data");
            return;
        }
        on = 1;
    }
    p.serial = ++serial;
    if (clip.x == 0 && (clip.y == 0 || clip.y == 256) && clip.w == 320 && clip.h == 240 &&
        pc_upscale_output(320 * scale, 240 * scale, &p.size)) {
        const UpscaleView view = upscale_game_view(p.size, (unsigned)which << 8 | (unsigned)pc_option(PC_OPT_UPSCALER_QUALITY));

        if (upscale_begin(&sequence, &view, &p.frame) >= 0) {
            p.version = which;
            p.generation = vkback_generation();
            /* the time since the picture before, as the console's clock has it: a pause is no long picture */
            p.frame.milliseconds = (float)(passed < 1 ? 1 : passed > 6 ? 6 : passed) * (1000.0f / 59.94f);
            p.frame.projection_h = (float)(pc_gte_cfc2(GTE_H) & 0xFFFFu);
            if (p.frame.projection_h == 0) p.version = -1;      /* no lens set yet: nothing 3D has been drawn */
        }
    }
    /* A picture that is not going through FSR is shown as drawn, so it must not be drawn shifted. The one just finished has not been
     * in the window yet: when it cannot go through, the next one likely cannot either. */
    if (p.version < 0 || !pc_upscale_through() || !vkback_page_world(!page)) {
        vkback_unshifted();
        p.frame.jitter_x = p.frame.jitter_y = 0;
    }
    pc_upscale_begun(page, &p, vkback_page_clears(page));
}
#else
void pc_upscale_pass(unsigned vblanks) {
    (void)vblanks;
    retry();
    pc_upscale_want(version());
}
#endif
