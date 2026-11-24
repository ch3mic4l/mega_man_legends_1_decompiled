#include "common.h"
#include "ps1ptr.h"
#include "ps1ops.h"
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

/* Reads a signed halfword at the saved stream address D_80098B60, advances it
 * by two, and updates the shared byte pair D_80098198 / D_80098199.
 * Retains byte-store order for overlapping streams. */
/* FAKEMATCH(carry-temp, F1, edited body): hold the high byte across the stream update (2026-11-02) and wrap its store to keep it before the pair load (2026-11-18). */
s16 Load_read_stream_halfword(void) {
    u8 *stream = PS1_P(u8, D_80098B60);
    u32 high;

    /* PS1-layout: stream bytes +0/+1, then advance the address by 2. */
    D_80098198[0] = stream[0];
    PS1_ORDER(); /* A translated stream may alias the shared low byte. */
    high = stream[1];
    D_80098B60 = PS1_A(stream + 2);
    do { D_80098199 = high; } while (0);
    PS1_ORDER(); /* The high-byte symbol aliases D_80098198[1]. */
    return PS1_GET_BYTE_PAIR_HALF(D_80098198[0], D_80098199);
}

/* Copies the two source bytes into the loader's shared halfword buffer
 * (D_80098198 and D_80098199) and returns the resulting signed value. */
s16 Load_copy_halfword(u8 *src) {
    /* PS1-layout: bytes 0 and 1 of the pair */
    D_80098198[0] = src[0];
    D_80098199 = src[1];
    return PS1_GET_BYTE_PAIR_HALF(D_80098198[0], D_80098199); /* one lh over the pair (the s16 return converts it) */
}
