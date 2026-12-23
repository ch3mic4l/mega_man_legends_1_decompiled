/* Native, single game thread. Keep the projected FIFO separate from the
 * destination index: one projection can be stored into several packets. */
#include "record.h"
#include "../interp/history.h"
#include "runtime.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    PcVertex vertex;
    int valid;
} Slot;

typedef struct {
    uintptr_t address;
    size_t next;
    Slot slot;
} Entry;

int pc_precise_enabled;
unsigned pc_precise_clears;
static Slot fifo[3];
static Entry *entries;
static size_t capacity, used;
enum { BUCKETS = 4096 };
static size_t heads[BUCKETS]; /* one-based links survive realloc */
static unsigned bank;
static uint16_t pass;

static uint16_t pass_counter(void) {
    return g_scratch[2] | (uint16_t)g_scratch[3] << 8;
}

/* Keep the previous OT address index alive until the bank flips. */
void pc_precise_begin_history(void) {
    for (unsigned i = 0; i < 3; i++) fifo[i].vertex.projection = 0;
}

void pc_precise_clear(void) {
    pc_precise_clears++;
    memset(fifo, 0, sizeof fifo);
    memset(heads, 0, sizeof heads);
    used = 0;
    bank = g_scratch[0];
    pass = pass_counter();
}

/* Game_run_frame_loop walks the previous pass BEFORE flipping scratch[0].
 * Its counter increments between construction and consumption. An idle
 * intervening pass can hide two flips, so bound the age as well. */
static void sync_frame(void) {
    if (bank != g_scratch[0] || (uint16_t)(pass_counter() - pass) > 1)
        pc_precise_clear();
}

void pc_precise_enable(int on) {
    pc_precise_enabled = !!on;
    pc_precise_clear();
    if (!on) {
        free(entries);
        entries = NULL;
        capacity = 0;
    }
}

static Slot *find_slot(const void *address, int create) {
    uintptr_t key = (uintptr_t)address;
    size_t bucket = ((key >> 2) ^ (key >> 14)) % BUCKETS;
    for (size_t i = heads[bucket]; i; i = entries[i - 1].next)
        if (entries[i - 1].address == key)
            return &entries[i - 1].slot;
    if (!create)
        return NULL;
    if (used == capacity) {
        if (capacity > SIZE_MAX / sizeof(Entry) / 2)
            return NULL;
        size_t count = capacity ? 2 * capacity : 1024;
        Entry *more = realloc(entries, count * sizeof(Entry));
        if (!more)
            return NULL; /* renderer falls back to the integer word */
        entries = more;
        capacity = count;
    }
    Entry *e = &entries[used++];
    e->address = key;
    e->next = heads[bucket];
    heads[bucket] = used;
    return &e->slot;
}

int pc_precise_lookup(const void *address, uint32_t screen, PcVertex *out) {
    if (!pc_precise_enabled)
        return 0;
    sync_frame();
    Slot *s = find_slot(address, 0);
    if (!s || !s->valid || s->vertex.screen != screen)
        return 0;
    *out = s->vertex;
    return 1;
}

static void push(void) {
    fifo[0] = fifo[1];
    fifo[1] = fifo[2];
}

void pc_hook_precise_project(const int64_t view[3], int64_t scale, int32_t ir1, int32_t ir2,
                             const uint32_t ctrl[32], uint32_t screen, const int64_t input[3], int normal) {
    sync_frame();
    push();
    PcVertex *v = &fifo[2].vertex;
    /* Same signed MAC0 totals as RTPS, including its limited reciprocal.
     * Preserve the unclipped result even when the game saturates SXY. */
    v->x = (scale * ir1 + (int32_t)ctrl[24]) / 65536.0;
    v->y = (scale * ir2 + (int32_t)ctrl[25]) / 65536.0;
    for (int i = 0; i < 3; i++)
        v->view[i] = view[i] / 4096.0;
    memcpy(v->transform, ctrl, sizeof v->transform);
    v->screen = screen;
    for (int i = 0; i < 3; i++) v->input[i] = (int16_t)input[i];
    pc_history_project(v, ctrl, normal);
    fifo[2].valid = 1;
}

void pc_hook_precise_write(unsigned reg) {
    sync_frame();
    if (reg == 15) {
        push();
        reg = 14;
    }
    fifo[reg - 12].valid = 0;
}

void pc_hook_precise_store(unsigned reg, const void *address, uint32_t word) {
    sync_frame();
    Slot *src = reg >= 12 && reg <= 15 ? &fifo[reg == 15 ? 2 : reg - 12] : NULL;
    int valid = src && src->valid && src->vertex.screen == word;
    Slot *dst = find_slot(address, valid);
    if (valid) pc_history_store(&src->vertex, dst != NULL);
    if (dst) {
        if (valid)
            *dst = *src;
        else
            dst->valid = 0;
    }
}
