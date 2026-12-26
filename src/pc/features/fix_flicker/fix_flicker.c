/* The 2.0 option "Fix flicker" (fix_flicker.h). */
#include "fix_flicker.h"

#include "gpu_select.h"

#include "../options/option_table.h"

static void changed(int before, int on) {
    /* Close the Vulkan journal under the old rule. At most one readback,
     * and a failed read replays the old commands before we change the flag.
     * A failure can change a developer run's default, so the value is read after it. */
    (void)before;
    (void)on;
    if (gpu_select_mode() == GPU_SELECT_VULKAN) (void)gpu_select_vram();
    gpu_soft_set_offset_wrap(!pc_option(PC_OPT_FIX_FLICKER));
}

static void renderer_changed(GpuSelectMode mode) {
    pc_option_set_running(PC_OPT_RENDERER, mode == GPU_SELECT_VULKAN); /* shadow displays the original */
}

void pc_fix_flicker_install(void) {
    gpu_select_on_mode(renderer_changed);
    pc_option_on_change(PC_OPT_FIX_FLICKER, changed);
}
