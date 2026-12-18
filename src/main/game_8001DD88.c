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



extern u8 Load_halfword_buf_lo[2]; /* a halfword in the gp window: the low byte here, the high byte is Load_halfword_buf_hi; two elements: stays small data */
extern u8 Load_halfword_buf_hi;

extern u32 Load_stream_cursor;

/* Reads a signed halfword at the saved stream address Load_stream_cursor, advances it
 * by two, and updates the shared byte pair Load_halfword_buf_lo / Load_halfword_buf_hi.
 * Retains byte-store order for overlapping streams. */
/* FAKEMATCH(carry-temp, F1, edited body): hold the high byte across the stream update (2026-11-02) and wrap its store to keep it before the pair load (2026-11-18). */
s16 Load_read_stream_halfword(void) {
    u8 *stream = PS1_P(u8, Load_stream_cursor);
    u32 high;

    /* PS1-layout: stream bytes +0/+1, then advance the address by 2. */
    Load_halfword_buf_lo[0] = stream[0];
    PS1_ORDER(); /* A translated stream may alias the shared low byte. */
    high = stream[1];
    Load_stream_cursor = PS1_A(stream + 2);
    do { Load_halfword_buf_hi = high; } while (0);
    PS1_ORDER(); /* The high-byte symbol aliases Load_halfword_buf_lo[1]. */
    return PS1_GET_BYTE_PAIR_HALF(Load_halfword_buf_lo[0], Load_halfword_buf_hi);
}

/* Copies the two source bytes into the loader's shared halfword buffer
 * (Load_halfword_buf_lo and Load_halfword_buf_hi) and returns the resulting signed value. */
s16 Load_copy_halfword(u8 *src) {
    /* PS1-layout: bytes 0 and 1 of the pair */
    Load_halfword_buf_lo[0] = src[0];
    Load_halfword_buf_hi = src[1];
    return PS1_GET_BYTE_PAIR_HALF(Load_halfword_buf_lo[0], Load_halfword_buf_hi); /* one lh over the pair (the s16 return converts it) */
}
