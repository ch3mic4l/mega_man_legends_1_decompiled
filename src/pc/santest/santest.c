/* The sanitizer tree's negative controls (`make pc-san-test`; docs/pc-port.md, "Sanitizers"). An ASan+UBSan build that finds nothing proves
 * nothing unless the sanitizers are live in it: tools/pc/san_test.py runs this program once per control and needs every one to fail the
 * way it names, and `none` to pass. Built only in the sanitizer tree (build/pc-san/pc_santest); no game data.
 *
 *     pc_santest CONTROL      CONTROL: none | heap-overflow | heap-use-after-free | stack-overflow | global-overflow | scratch-overflow |
 *                             index-bounds | leak | shift | divide-by-zero | misaligned
 *
 * The ASan controls overrun with memset (UBSan does not see inside it, so the report is ASan's own); `index-bounds` is UBSan's -fsanitize=bounds.
 * Every access goes through a volatile index or pointer so that the compiler can neither fold it away nor reject it. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ps1ptr.h"
#include "runtime.h"

static volatile int sink;
static int global_array[8];
static void *volatile leaked;

int main(int argc, char **argv) {
    const char *what = argc == 2 ? argv[1] : NULL;
    volatile int n = 8;       /* the index that is one past the end */
    volatile int zero = 0;

    if (what == NULL) {
        fprintf(stderr, "usage: pc_santest CONTROL\n");
        return 2;
    }
    if (strcmp(what, "none") == 0) {
        int *p = malloc(8 * sizeof(int));
        int local[8];

        memset(local, 0, sizeof(local));
        p[n - 1] = local[n - 1] + global_array[n - 1];
        sink = p[n - 1] + (int)g_scratch[PS1_SCRATCH_SIZE - 1];
        free(p);
    } else if (strcmp(what, "heap-overflow") == 0) {
        unsigned char *p = malloc(8 * sizeof(int));

        memset(p, 0, 8 * sizeof(int) + (size_t)zero + 1);
        sink = p[0];        /* the block is used afterwards: a memset on memory that is only freed is dead code */
        free(p);
    } else if (strcmp(what, "heap-use-after-free") == 0) {
        int *volatile p = malloc(8 * sizeof(int));

        free(p);
        sink = p[0];
    } else if (strcmp(what, "stack-overflow") == 0) {
        int local[8];

        memset(local, 0, sizeof(local) + (size_t)zero + 1);
        sink = local[0];
    } else if (strcmp(what, "global-overflow") == 0) {
        memset(global_array, 0, sizeof(global_array) + (size_t)zero + 1);
    } else if (strcmp(what, "index-bounds") == 0) {
        global_array[n] = 1;
    } else if (strcmp(what, "scratch-overflow") == 0) {      /* g_scratch is a plain global in the runtime: instrumented */
        memset(g_scratch, 0, PS1_SCRATCH_SIZE + (size_t)zero + 1);
    } else if (strcmp(what, "leak") == 0) {
        leaked = malloc(64);
        leaked = NULL;
    } else if (strcmp(what, "shift") == 0) {
        volatile int by = 32;

        sink = 1 << by;
    } else if (strcmp(what, "divide-by-zero") == 0) {
        sink = 100 / zero;
    } else if (strcmp(what, "misaligned") == 0) {
        static uint8_t bytes[16];
        uint32_t *volatile p = (uint32_t *)(bytes + 1);

        sink = (int)*p;
    } else {
        fprintf(stderr, "pc-santest: unknown control %s\n", what);
        return 2;
    }
    printf("pc-santest: PASS (control %s ran to the end)\n", what);
    return 0;
}
