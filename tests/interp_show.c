/* Driver of tests/test_interp_show.py: one event a line, one answer a line. */
#include "show.h"
#include <stdio.h>

static unsigned fails, drawn, asked, missing;

static bool replay(void *user, double t) {
    unsigned k = ++asked;

    (void)user;
    printf("%.4f ", t);
    if (k == fails) return false;
    drawn = k;
    return true;
}

static bool ready(void *user, unsigned step) {
    (void)user;
    return step <= drawn && step != missing;
}

int main(void) {
    static PcShow s;
    const PcShowDraw draw = {replay, ready, NULL};
    char op;
    unsigned a, b, c, d, e;

    while (scanf(" %c %u %u %u %u %u", &op, &a, &b, &c, &d, &e) == 6) {
        PcShowPicture p;

        if (op == 'T') {
            pc_show_top(&s, a, (PcShowArea){0, b, d & 1}, (PcInterpReason)c, d >> 1);
            puts("-");
        } else if (op == 'F') {
            printf("%u\n", pc_show_flip(&s, 0, a));
        } else if (op == 'W') {
            fails = b;
            asked = drawn = 0;
            printf("%d\n", (int)pc_show_walk(&s, a, &draw));
        } else if (op == 'M') {
            pc_show_missed(&s);
            puts("-");
        } else {
            missing = c;
            pc_show_present(&s, (PcShowArea){0, a, b}, (PcShowArea){0, d, e}, &draw, &p);
            printf("%d %u %u %d %u %u %u\n", p.frame.picture, p.step, p.y, p.known, p.from, p.to, s.refused);
        }
    }
    return 0;
}
