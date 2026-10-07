/* The memory-card BIOS calls, natively (docs/pc-card.md, "Memory card", "T3: operation model and HLE"): InitCARD, StartCARD, _bu_init, the
 * asynchronous card calls and the BIOS file calls on "bu00:" / "bu10:", over the operation model (src/pc/card/card_model.c) and the image core
 * (mcd.c). Each call returns what the original returned and leaves its events ready or busy through the kernel's event table (libkernel.c) before
 * it returns: timing is instant, no call moves the virtual clock. What card is in a slot is decided by the program (pc_card.h); with none attached
 * the slot is empty. Buffers are host pointers (callers pass PS1_P / MEMMAP_PTR values).
 *
 * `open`, `read`, `write` and `close` are defined under their native names psyq_open ... (include/psyq/libcard.h maps the game's calls, the host
 * libc exports the plain ones); tools/pc/closure.py lists them as aliases.
 *
 * The host layer (card_host.c, "T4: host side") brackets every call with two hooks: a call that changed the image is written back to the card's
 * file when the call is over. The hooks change nothing the game sees. */
#include "psyq/libapi.h"
#include "psyq/libcard.h"

#include "kernel.h"
#include "pc_card.h"
#include "runtime.h"

static CardModel model;
static const CardSink *sink_override;
static void (*hook_begin)(void);
static void (*hook_end)(void);

static const CardSink kernel_sink = {DeliverEvent, UnDeliverEvent, pc_kernel_undeliver_internal};

static void call_begin(void) {
    if (hook_begin != NULL) {
        hook_begin();
    }
}

static void call_end(void) {
    if (hook_end != NULL) {
        hook_end();
    }
}

const CardSink *pc_card_default_sink(void) {
    return &kernel_sink;
}

void pc_card_set_sink(const CardSink *sink) {
    sink_override = sink;
    model.sink = sink != NULL ? *sink : kernel_sink;
}

void pc_card_reset(void) {
    sink_override = NULL;
    cm_init(&model, &kernel_sink);
}

CardModel *pc_card_model(void) {
    return &model;
}

void pc_card_attach(uint32_t slot, uint8_t *img) {
    cm_attach(&model, slot, img);
}

void pc_card_set_call_hooks(void (*begin)(void), void (*end)(void)) {
    hook_begin = begin;
    hook_end = end;
}

/* [M] 0 on the first call, 1 on a later one (the C boot function ignores it) */
s32 InitCARD(s32 pad_enable) {
    s32 r;

    call_begin();
    r = cm_init_card(&model, pad_enable);
    call_end();
    return r;
}

s32 StartCARD(void) {
    s32 r;

    call_begin();
    r = cm_start_card(&model);
    call_end();
    return r;
}

s32 _bu_init(void) {
    s32 r;

    call_begin();
    r = cm_bu_init(&model);
    call_end();
    return r;
}

s32 _card_info(s32 chan) {
    s32 r;

    call_begin();
    r = cm_card_info(&model, chan);
    call_end();
    return r;
}

s32 _card_load(s32 chan) {
    s32 r;

    call_begin();
    r = cm_card_load(&model, chan);
    call_end();
    return r;
}

s32 _card_write(s32 chan, s32 sector, void *buf) {
    s32 r;

    call_begin();
    r = cm_card_write(&model, chan, sector, buf);
    call_end();
    return r;
}

/* [M] `_new_card` then `_card_write(chan, 63, 0)`: the buffer is RAM address 0, so sector 63 gets the 128 bytes at the start of ps1ram. */
s32 _card_clear(s32 chan) {
    s32 r;

    call_begin();
    r = cm_card_clear(&model, chan, ps1ram);
    call_end();
    return r;
}

void _new_card(void) {
    call_begin();
    cm_new_card(&model);
    call_end();
}

s32 psyq_open(const char *name, u32 flags) {
    s32 r;

    call_begin();
    r = cm_open(&model, name, flags);
    call_end();
    return r;
}

s32 psyq_read(s32 fd, void *buf, s32 n) {
    s32 r;

    call_begin();
    r = cm_read(&model, fd, buf, n);
    call_end();
    return r;
}

s32 psyq_write(s32 fd, void *buf, s32 n) {
    s32 r;

    call_begin();
    r = cm_write(&model, fd, buf, n);
    call_end();
    return r;
}

s32 psyq_close(s32 fd) {
    s32 r;

    call_begin();
    r = cm_close(&model, fd);
    call_end();
    return r;
}

s32 format(const char *dev) {
    s32 r;

    call_begin();
    r = cm_format(&model, dev);
    call_end();
    return r;
}

DIRENTRY *firstfile(const char *pattern, DIRENTRY *entry) {
    DIRENTRY *r;

    call_begin();
    r = cm_firstfile(&model, pattern, (uint8_t *)entry) ? entry : NULL;
    call_end();
    return r;
}

DIRENTRY *nextfile(DIRENTRY *entry) {
    DIRENTRY *r;

    call_begin();
    r = cm_nextfile(&model, (uint8_t *)entry) ? entry : NULL;
    call_end();
    return r;
}
