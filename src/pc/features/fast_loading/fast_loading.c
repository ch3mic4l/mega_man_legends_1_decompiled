/* The first 2.0 option: fast loading (fast_loading.h). */
#include "fast_loading.h"

#include "cd_drive.h"
#include "cpu_time.h"

#include "../options/option_table.h"

/* The two switches of `--cd-timing off|cpu`. */
static void changed(int before, int on) {
    (void)before;
    pc_cpu_time_enable(!on);
    pc_cd_set_seek_bit(on);
    printf("pc_game: fast loading: %s\n", on ? "on" : "off");
}

void pc_fast_loading_install(void) {
    pc_option_on_change(PC_OPT_FAST_LOADING, changed);
}
