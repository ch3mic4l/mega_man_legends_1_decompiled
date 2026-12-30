/* Driven by tests/test_upscale_live.py: src/pc/features/upscale/picture.c by a list of words, one answer line each. */
#include "../src/pc/features/upscale/picture.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        unsigned a = 0, b = 0, c = 0;
        int d = 0;

        if (sscanf(argv[i], "want:%d", &d) == 1) {
            pc_upscale_want(d);
        } else if (sscanf(argv[i], "begin:%u:%u:%u:%d", &a, &b, &c, &d) == 4) {     /* page, serial, clears, version */
            PcUpscalePicture p = {.version = d, .serial = b};

            pc_upscale_begun((int)a, &p, c);
        } else if (sscanf(argv[i], "shown:%u:%u", &a, &b) == 2) {                   /* page, clears */
            const PcUpscalePicture *p = pc_upscale_shown((int)a, b);

            printf("shown %u\n", p != NULL ? (unsigned)p->serial : 0u);
        } else if (strcmp(argv[i], "forget") == 0) {
            pc_upscale_forget();
        } else if (sscanf(argv[i], "window:%u:%u:%u", &a, &b, &c) == 3) {
            pc_upscale_window(a, b, c);
        } else if (sscanf(argv[i], "output:%u:%u", &a, &b) == 2) {
            UpscaleSize s = {0, 0, 0, 0};
            int yes = pc_upscale_output(a, b, &s);

            printf("output %d %ux%u %ux%u\n", yes, s.width, s.height, s.output_width, s.output_height);
        } else if (sscanf(argv[i], "went:%d", &d) == 1) {
            pc_upscale_went(d);
        } else if (strcmp(argv[i], "through") == 0) {
            printf("through %d\n", pc_upscale_through());
        } else if (strncmp(argv[i], "fail:", 5) == 0) {
            pc_upscale_fail(argv[i] + 5);
        } else if (strcmp(argv[i], "failure") == 0) {
            printf("failure %s\n", pc_upscale_failure() != NULL ? pc_upscale_failure() : "none");
        } else if (strcmp(argv[i], "retry") == 0) {
            pc_upscale_retry();
        } else {
            fprintf(stderr, "no word %s\n", argv[i]);
            return 2;
        }
    }
    return 0;
}
