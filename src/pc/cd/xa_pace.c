#include "xa_pace.h"

PcXaPaceResult pc_xa_pace_read(const PcXaPaceOps *ops, u32 target, int low_bytes, u32 stall_ms) {
    u32 last_sectors = ops->sectors_read(ops->user);
    int last_queued = ops->queued(ops->user);
    uint64_t deadline;

    if (last_queued < 0) {
        return PC_XA_PACE_FAILED;
    }
    deadline = ops->now_ms(ops->user) + stall_ms;
    for (;;) {
        u32 sectors;
        int queued;

        if (ops->failed(ops->user)) {
            return PC_XA_PACE_FAILED;
        }
        sectors = ops->sectors_read(ops->user);
        if (sectors >= target) {
            return PC_XA_PACE_DONE;
        }
        queued = ops->queued(ops->user);
        if (queued < 0) {
            return PC_XA_PACE_FAILED;
        }
        if (sectors != last_sectors || queued < last_queued) {    /* the drive delivered, or the device took audio */
            deadline = ops->now_ms(ops->user) + stall_ms;
        }
        last_sectors = sectors;
        last_queued = queued;
        if (queued < low_bytes) {
            ops->advance(ops->user, 60);
        } else {
            ops->delay_ms(ops->user, 5);
        }
        if (ops->now_ms(ops->user) > deadline) {
            return PC_XA_PACE_STALLED;
        }
    }
}

PcXaPaceResult pc_xa_pace_drain(const PcXaPaceOps *ops, u32 stall_ms) {
    int queued = ops->queued(ops->user);
    uint64_t deadline;

    if (queued < 0) {
        return PC_XA_PACE_FAILED;
    }
    deadline = ops->now_ms(ops->user) + stall_ms;
    while (queued > 0) {
        int now_queued;

        ops->delay_ms(ops->user, 10);
        now_queued = ops->queued(ops->user);
        if (now_queued < 0) {
            return PC_XA_PACE_FAILED;
        }
        if (now_queued < queued) {
            deadline = ops->now_ms(ops->user) + stall_ms;
        }
        queued = now_queued;
        if (queued > 0 && ops->now_ms(ops->user) > deadline) {
            return PC_XA_PACE_STALLED;
        }
    }
    return PC_XA_PACE_DONE;
}
