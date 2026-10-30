#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libcd.h"
#include "psyq/libgpu.h"
#include "psyq/libsnd.h"
#include "psyq/libgte.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "stgscroll.h"
#include "scene.h"
#include "cdqueue.h"
#include "gamehelpers.h"
#include "sndseq.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "ovl/titlectl.h"



extern u8 D_80098198[2]; /* a halfword in the gp window: the low byte here, the high byte is D_80098199; two elements: stays small data */
extern u8 D_80098199;

extern u32 D_80098B60;

#ifdef NON_MATCHING
/* FUNCTIONAL: reads the next little-endian signed halfword of the scene stream,
 * writes its bytes to the shared pair and advances the stream address by two.
 * The stores retain the asm order when the stream overlaps the shared pair.
 * Equivalence test: src/pc/functest/func_8001DD88.c. */
s16 func_8001DD88(void) {
    u8 *stream = PS1_P(u8, D_80098B60);
    u8 high;

    /* PS1-layout: stream bytes +0/+1, then advance the address by 2. */
    D_80098198[0] = stream[0];
    PS1_ORDER(); /* A translated stream may alias the shared low byte. */
    high = stream[1];
    D_80098B60 = PS1_A(stream + 2);
    D_80098199 = high;
    PS1_ORDER(); /* The high-byte symbol aliases D_80098198[1]. */
    return (s16)(D_80098198[0] | (D_80098198[1] * 256));
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001DD88", func_8001DD88);
#endif

/* Stores the two bytes at arg0 as the pair (D_80098198, D_80098199) and returns the pair as a halfword. */
s16 func_8001DDC0(u8 *arg0) {
    /* PS1-layout: bytes 0 and 1 of the pair */
    D_80098198[0] = arg0[0];
    D_80098199 = arg0[1];
    return *(s16 *)D_80098198;
}
