/* Assembly model: lbu source[0], sb low; lbu source[1]; store source+2;
 * sb high; lh pair. Byte images retain aliasing for the overlapping cases. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "ps1ptr.h"
#include <string.h>
#include <stdio.h>

s16 Load_read_stream_halfword(void);
#define BASE 0x98000u
#define LEN 0xC00u
#define LOW 0x198u
#define STREAM 0xB60u
static u8 image[LEN];

static s16 model(u32 src) {
    u32 next = PS1_KSEG0_BASE + BASE + src + 2;
    u8 hi;
    image[LOW] = image[src];
    hi = image[src + 1];
    memcpy(image + STREAM, &next, 4);
    image[LOW + 1] = hi;
    return (s16)(image[LOW] + 256u * image[LOW + 1]);
}

void functest_Load_read_stream_halfword(void) {
    static const u32 sources[] = {0, 1, 0x100, LOW - 1, LOW, LOW + 1, STREAM - 1, STREAM, STREAM + 1, LEN - 3};
    unsigned i, tag, j;
    for (i = 0; i < sizeof(sources)/sizeof(sources[0]); i++) {
        for (tag = 0; tag < 256; tag++) {
            u32 src = sources[i];
            u32 addr = PS1_KSEG0_BASE + BASE + src;
            s16 want, got;
            for (j = 0; j < LEN; j++)
                image[j] = (u8)(j * 37u + tag * 13u);
            image[src] = (u8)tag;
            image[src + 1] = (u8)(255u - tag);
            memcpy(image + STREAM, &addr, 4);
            memcpy(ps1ram + BASE, image, LEN);
            want = model(src);
            got = Load_read_stream_halfword();
            if (got != want && tag == 0) {
                fprintf(stderr, "source %x got %x want %x\n", src, (unsigned short)got, (unsigned short)want);
                for (j = 0; j < LEN; j++) if (image[j] != ps1ram[BASE+j]) fprintf(stderr, "byte %x got %x want %x\n", j, ps1ram[BASE+j], image[j]);
            }
            FT_CHECK(got == want);
            FT_CHECK(memcmp(image, ps1ram + BASE, LEN) == 0);
        }
    }
}
