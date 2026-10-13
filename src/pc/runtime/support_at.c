/* `pc_game --support-at` (support_at.h). */
#include "support_at.h"

#include <stdio.h>

int pc_support_at_parse(const char *moment, PcSupportAt *out, char *err, size_t err_size) {
    PcSupportAt at;
    char why[160];

    if (pc_moment_parse(moment, &at.moment, why, sizeof(why)) != 0) {
        if (err != NULL && err_size != 0) {
            snprintf(err, err_size, "--support-at: %s", why);
        }
        return -1;
    }
    *out = at;
    return 0;
}

int pc_support_at_apply(u8 *game, char *err, size_t err_size) {
    if (game[0] != PC_SUPPORT_AT_STATE) {
        if (err != NULL && err_size != 0) {
            snprintf(err, err_size, "--support-at: the game is in state %u (sub %u), not in state %d (in a stage): nothing written", (unsigned)game[0],
                     (unsigned)game[1], PC_SUPPORT_AT_STATE);
        }
        return -1;
    }
    game[PC_SUPPORT_AT_REQUEST] = PC_SUPPORT_AT_VALUE;
    return 0;
}
