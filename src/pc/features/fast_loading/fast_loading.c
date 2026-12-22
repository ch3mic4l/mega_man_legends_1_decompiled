/* The first 2.0 option: fast loading (fast_loading.h). */
#include "fast_loading.h"

#include "../options/option_table.h"

/* Report option changes. The transition samples the value and owns both drive switches. */
static void changed(int before, int on) {
    (void)before;
    printf("pc_game: fast loading: %s\n", on ? "on" : "off");
}

void pc_fast_loading_install(void) {
    pc_option_on_change(PC_OPT_FAST_LOADING, changed);
}
