/* The player's pacing loops (src/pc/xaplay/xaplay.c), apart from SDL so that a test can drive them with a controlled clock
 * (src/pc/xatest/xatest.c). The player runs at the audio's own speed, so how long a stream takes is the audio's length: the
 * watchdog therefore asks for *progress* (a sector delivered by the drive, or the device taking bytes from the queue), not for the
 * run to end by a fixed time. */
#ifndef PC_XA_PACE_H
#define PC_XA_PACE_H

#include "common.h"

#include <stdint.h>

typedef struct {
    uint64_t (*now_ms)(void *user);
    void (*delay_ms)(void *user, u32 ms);
    int (*queued)(void *user);             /* bytes waiting in the audio queue; negative: the query failed */
    u32 (*sectors_read)(void *user);       /* sectors the drive has delivered so far */
    void (*advance)(void *user, u32 ticks);/* move the drive model */
    int (*failed)(void *user);             /* an error was reported while decoding or queueing */
    void *user;
} PcXaPaceOps;

typedef enum {
    PC_XA_PACE_DONE = 0,
    PC_XA_PACE_STALLED,                    /* no progress for stall_ms */
    PC_XA_PACE_FAILED                      /* the queue query failed, or failed() */
} PcXaPaceResult;

/* until the drive has delivered `target` sectors: while fewer than `low_bytes` wait in the queue let the drive deliver (advance 60 ticks,
 * a sector at double speed), else wait 5 ms for the device. The deadline is stall_ms after the last progress. */
PcXaPaceResult pc_xa_pace_read(const PcXaPaceOps *ops, u32 target, int low_bytes, u32 stall_ms);

/* until the queue is empty: a bounded wait of its own; the deadline is stall_ms after the last time the queue shrank. */
PcXaPaceResult pc_xa_pace_drain(const PcXaPaceOps *ops, u32 stall_ms);

#endif
