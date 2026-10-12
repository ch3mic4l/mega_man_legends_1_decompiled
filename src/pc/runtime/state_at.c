/* `pc_game --state-at` (state_at.h). */
#include "state_at.h"

#include <stdio.h>
#include <string.h>

static void set_err(char *err, size_t n, const char *what, const char *word) {
    if (err != NULL && n != 0) {
        snprintf(err, n, "--state-at: %s is not 0..255: %s", what, word);
    }
}

/* digits only, 0..255 */
static int parse_byte(const char *text, const char *what, u8 *out, char *err, size_t err_size) {
    unsigned v = 0;
    const char *p = text;

    if (*p == 0) {
        set_err(err, err_size, what, "(empty)");
        return -1;
    }
    for (; *p != 0; p++) {
        if (*p < '0' || *p > '9' || v > 255u) {
            set_err(err, err_size, what, text);
            return -1;
        }
        v = v * 10u + (unsigned)(*p - '0');
    }
    if (v > 255u) {
        set_err(err, err_size, what, text);
        return -1;
    }
    *out = (u8)v;
    return 0;
}

int pc_state_at_parse(const char *moment, const char *state, const char *sub, PcStateAt *out, char *err, size_t err_size) {
    PcStateAt at;
    char why[160];

    if (pc_moment_parse(moment, &at.moment, why, sizeof(why)) != 0) {
        if (err != NULL && err_size != 0) {
            snprintf(err, err_size, "--state-at: %s", why);
        }
        return -1;
    }
    if (parse_byte(state, "STATE", &at.state, err, err_size) != 0 || parse_byte(sub, "SUB", &at.sub, err, err_size) != 0) {
        return -1;
    }
    *out = at;
    return 0;
}

int pc_state_at_apply(const PcStateAt *at, u8 *game, u8 *screen) {
    game[0] = at->state;
    game[1] = at->sub;
    if (at->state == PC_STATE_AT_SCREEN_STATE) {
        memset(screen, 0, PC_STATE_AT_SCREEN_BYTES);
        return 1;
    }
    return 0;
}
