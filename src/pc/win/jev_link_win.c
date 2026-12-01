/* The Jev link (src/pc/game/jev_link.c: the state line and replies through FIFOs, waited for with poll) in the Windows build
 * (docs/pc-windows.md): not ported. Windows has no FIFOs or poll on pipes; named pipes are the M11 route. The options parse as on Linux,
 * and --jev-* stops at the start with one message. */
#include "jev_link.h"

#include <stdio.h>
#include <string.h>

void pc_jev_options_init(PcJevOptions *o) {
    memset(o, 0, sizeof(*o));
    o->step = 6;
    o->wait_s = 120;
}

int pc_jev_start(const PcJevOptions *o, const char *root, char *err, size_t err_size) {
    (void)o;
    (void)root;
    snprintf(err, err_size, "the Jev link is not supported in the Windows build yet (M11: named pipes)");
    return -1;
}

int pc_jev_active(void) {
    return 0;
}

int pc_jev_recording(void) {
    return 0;
}

void pc_jev_script_mask(u16 mask) {
    (void)mask;
}

void pc_jev_top(const PcPassEvent *ev) {
    (void)ev;
}

void pc_jev_state_text(char *buf, size_t size) {
    if (size != 0) {
        *buf = '\0';                     /* the empty string: no Jev state on Windows yet */
    }
}
