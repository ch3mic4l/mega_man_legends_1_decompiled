/* The 2.0 option "Fix flicker" (fix_flicker.h). */
#include "fix_flicker.h"

#include "gpu_soft.h"

#include "../options/option_table.h"

static void changed(int before, int on) {
    (void)before;
    gpu_soft_set_offset_wrap(!on);
}

void pc_fix_flicker_install(void) {
    pc_option_on_change(PC_OPT_FIX_FLICKER, changed);
}
