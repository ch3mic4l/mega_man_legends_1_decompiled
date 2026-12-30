/* The controller ports (docs/pc-port/clock-and-pad.md, "Clock and pad"; the contract is in pad.h). */
#include "pad.h"

#include "runtime.h"

#include <string.h>

typedef struct {
    u8 *buf;
    s32 len;
} PadPort;

static struct {
    PadPort port[2];
    int inited;
    int started;
    s32 clear_mode;
    u16 mask;
    PcPadSource source;
} p;

void pc_pad_reset(void) {
    memset(&p, 0, sizeof(p));
}

void pc_pad_encode(u16 mask, u8 out[4]) {
    out[0] = PC_PAD_STATUS_OK;
    out[1] = PC_PAD_ID_DIGITAL;
    out[2] = (u8)(~mask & 0xFFu);
    out[3] = (u8)(((u16)~mask) >> 8);
}

static void record(PadPort *port, void *buf, s32 len, int index) {
    if (len < 0) {
        ps1_fatal("InitPAD: port %d buffer length %d is negative", index + 1, (int)len);
    }
    if (len > 0 && buf == NULL) {
        ps1_fatal("InitPAD: port %d has a length (%d) and no buffer", index + 1, (int)len);
    }
    port->buf = len > 0 ? (u8 *)buf : NULL;
    port->len = len;
}

void pc_pad_init(void *buf0, s32 len0, void *buf1, s32 len1) {
    record(&p.port[0], buf0, len0, 0);
    record(&p.port[1], buf1, len1, 1);
    p.inited = 1;
    p.started = 0;
}

static void refresh(void) {
    u8 enc[4];
    s32 i;

    if (p.source != NULL) {
        p.mask = p.source();
    }
    pc_pad_encode(p.mask, enc);
    for (i = 0; i < p.port[0].len; i++) {
        p.port[0].buf[i] = i < 4 ? enc[i] : 0;
    }
    for (i = 0; i < p.port[1].len; i++) {
        p.port[1].buf[i] = i == 0 ? PC_PAD_STATUS_NONE : 0;
    }
}

void pc_pad_start(void) {
    if (!p.inited) {
        ps1_fatal("StartPAD before InitPAD");
    }
    p.started = 1;
    refresh();
}

void pc_pad_stop(void) {
    p.started = 0;
}

void pc_pad_set_clear_mode(s32 mode) {
    if (mode != 0 && mode != 1) {
        ps1_fatal("ChangeClearPAD(%d): only 0 and 1 are known", (int)mode);
    }
    p.clear_mode = mode;
}

s32 pc_pad_clear_mode(void) {
    return p.clear_mode;
}

void pc_pad_vblank(void) {
    if (p.started) {
        refresh();
    }
}

void pc_pad_refresh_now(void) {
    if (p.started) {
        refresh();
    }
}

void pc_pad_set_mask(u16 mask) {
    p.mask = mask;
}

u16 pc_pad_mask(void) {
    return p.mask;
}

PcPadSource pc_pad_set_source(PcPadSource source) {
    PcPadSource old = p.source;

    p.source = source;
    return old;
}
