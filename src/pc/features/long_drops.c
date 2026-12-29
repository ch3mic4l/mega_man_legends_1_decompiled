/* 2.0 "Drops last longer" (the option row game.long_drops; docs/pc-port/extern-object-bounds-and-decl-vs-decl-alias-hazards-m7-pcbounds1-r1-m7-pcbounds1fix-r1.md, "Drops last longer").
 *
 * A drop (a refractor shard or a life cube: the kind 0x87 records Stage_pickup_spray makes, src/main/stage_fx.c) that has come to
 * rest waits 0x96 = 150 passes (Stage_pickup_wait), blinks 30 to 37 (Stage_pickup_blink) and is freed. Its countdown is one byte
 * (+0xB), so 300 does not fit. With the option on the wait runs twice and the blink starts at twice its number:
 *   - the game ends the first wait itself, in the pass it always did, and draws the blink's number N there with its one rand()
 *     (Stage_pickup_wait): every later random number of the game is the one it would be with the option off. Right after the
 *     draw N is kept here and the drop is put back into its wait with 0x96 passes to go: 150 + 150 passes;
 *   - in the last pass of the added wait (the byte is 1 on entry) the drop is made a blinking one with N again, before the game's
 *     step, which then finds nothing to end: no second rand();
 *   - at the first pass of the blink the byte (N, 30 to 37) is doubled: 60 to 74 passes.
 * Nothing else is touched: the fall, the bounce, the spin, the blink's rhythm (one flip a pass), the pick-up test and the amounts
 * are the game's. Until a drop's first wait ends, game memory is the same with the option on and off; after it only the drop's
 * own record differs, until a drop that the original had lost is picked up or gives way.
 *
 * Which wait a drop is in, and its N, are kept here, one byte each per slot of the pool (64 records of 0x48 bytes,
 * Pool_class80_records); the first is set back when the drop comes to rest (Stage_pickup_move).
 *
 * The pool is shared with shot effects, sparks and explosions, and a full pool gives nothing (Pool_take_small_effect returns 0
 * and the caller leaves the piece out). So that nothing new goes missing because old drops lie longer, a drop gives way when the
 * pool is full: the one whose original time is over and who has the least time left is freed on the spot and its slot handed out.
 * The original time counts as over 150 + 30 passes after the drop came to rest, the shortest blink there is: with the longest a
 * slot the original had free again would be kept for up to 7 passes, a new drop or shot effect missing for it. A drop younger
 * than that stays, as it would without the option. A drop in its added time gives way whatever the option says now: switching
 * the option off does not shorten the time such a drop has left, so it must not take the slot from anything either. */
#include "long_drops.h"

#include <stdio.h>
#include <string.h>

#include "common.h"
#include "pc_hooks.h"
#include "playerpos.h"
#include "scene.h"
#include "options/option_table.h"

extern u8 Pool_class80_records[];
extern s32 Pool_class80_in_use[];
extern s32 Pool_class80_pending[];
extern u8 Game_work[];

enum {
    SLOTS = 64,
    RECORD = 0x48,
    DROP_ID = 0x87,   /* the record's byte +2 */
    STATE = 8,        /* the byte offsets of a drop's record (StgFxSpray, src/main/stage_fx.c) */
    TIMER = 0xB,
    WAITING = 2,      /* the states: Stage_pickup_wait and Stage_pickup_blink (Stage_pickup_handlers) */
    BLINKING = 3,
    REST = 0x96,      /* the wait's passes, as Stage_pickup_move sets them */
    BLINK_LEAST = 30, /* the blink's countdown: 0x1E + (rand() & 7) */
    BLINK_MOST = 37
};

/* A slot's drop: in its first wait, in its added one, or blinking after it. */
enum { FIRST, SECOND, LONG_BLINK };
static u8 phase[SLOTS];
static u8 drawn[SLOTS]; /* the blink's number rand() gave the drop of a slot in its added wait (30 to 37) */

/* The option's state, in one place. */
static int drops_on(void) {
    return pc_option(PC_OPT_LONG_DROPS);
}

static int slot_of(const u8 *rec) {
    return (int)((rec - Pool_class80_records) / RECORD);
}

static int in_pool(const u8 *rec) {
    return rec >= Pool_class80_records && rec < Pool_class80_records + SLOTS * RECORD && (rec - Pool_class80_records) % RECORD == 0;
}

void pc_hook_drop_rest(u8 *rec) {
    if (in_pool(rec)) phase[slot_of(rec)] = FIRST;
}

/* Stage_pickup_wait has ended the wait in this pass: the drop is a blinking one and its countdown is what rand() gave. */
void pc_hook_drop_drawn(u8 *rec) {
    if (!in_pool(rec) || rec[STATE] != BLINKING || phase[slot_of(rec)] != FIRST || !drops_on()) return;
    phase[slot_of(rec)] = SECOND;
    drawn[slot_of(rec)] = rec[TIMER];
    rec[STATE] = WAITING;
    rec[TIMER] = REST;
}

/* The last pass of the added wait, whatever the option says now: the wait ends as it began, without a second rand(). */
void pc_hook_drop_wait(u8 *rec) {
    if (!in_pool(rec) || rec[TIMER] != 1 || rec[STATE] != WAITING || phase[slot_of(rec)] != SECOND) return;
    rec[STATE] = BLINKING;
    rec[TIMER] = (u8)(drawn[slot_of(rec)] + 1); /* the step that follows leaves the number drawn */
}

void pc_hook_drop_blink(u8 *rec) {
    if (!in_pool(rec) || phase[slot_of(rec)] != SECOND) return;
    phase[slot_of(rec)] = LONG_BLINK; /* whatever the option says now: the doubling is tried once */
    if (drops_on() && rec[TIMER] <= BLINK_MOST) rec[TIMER] *= 2;
}

static int used(int slot) {
    return (int)(((u32)Pool_class80_in_use[slot / 32] << (slot % 32)) >> 31);
}

static int pending(int slot) {
    return (int)(((u32)Pool_class80_pending[slot / 32] << (slot % 32)) >> 31);
}

/* How soon the slot's drop would go, when its original time is over; -1: it is no such drop. */
static int time_left(int slot) {
    const u8 *rec = Pool_class80_records + slot * RECORD;

    if (!used(slot) || pending(slot) || rec[0] == 0 || rec[2] != DROP_ID) return -1; /* PS1-layout: the flag byte +0 and the id byte +2 */
    if (rec[STATE] == BLINKING && phase[slot] == LONG_BLINK) return rec[TIMER];
    if (rec[STATE] == BLINKING && phase[slot] == SECOND) return 2 * rec[TIMER]; /* its second wait has just ended */
    if (rec[STATE] == WAITING && phase[slot] == SECOND && rec[TIMER] <= REST - BLINK_LEAST) return 0x100 + rec[TIMER];
    return -1;
}

static struct {
    FILE *file;
    int failed;
    unsigned passes, high, high_pass, full, gave;
} trace;

u8 *pc_long_drops_give_way(void) {
    int best = -1, least = 0;
    u8 *rec;

    trace.full++;
    for (int slot = 0; slot < SLOTS; slot++) {
        int left = time_left(slot);

        if (left >= 0 && (best < 0 || left < least)) {
            best = slot;
            least = left;
        }
    }
    if (best < 0) return NULL;
    trace.gave++;
    /* The drop is freed (Pool_release_small_effect's cleared first byte) and the slot is taken again at once, its head set as
     * Pool_take_small_effect sets it: the in-use bit stays as it is. */
    rec = Pool_class80_records + best * RECORD;
    phase[best] = FIRST;
    pc_hook_key_free(rec);
    /* PS1-layout: the flag byte +0, the halfword +2 and the words +4 to +0x10, the byte +6 */
    rec[0] = 0;
    memset(rec + 2, 0, 0x12);
    rec[6] = 3;
    pc_hook_key_take(rec, 0x14);
    return rec;
}

void pc_long_drops_trace(FILE *file) {
    trace.file = file;
}

/* Developer (pc_game --drop-spray PASS:SPEC[:DX]): the game's own Stage_pickup_spray at the top of a pass, DX units beside the player,
 * so that a test sees every kind and size of drop, and a full pool, in the real game. It calls rand() as the game's sprays do. */
enum { SPRAYS = 64 };
static struct {
    unsigned pass;
    u32 spec;
    int dx;
} sprays[SPRAYS];
static int spray_count;

void Stage_pickup_spray(void *pos, u32 spec);

/* Developer (pc_game --drop-switch PASS:on|off, or PC_DROP_SWITCH_SCENE=1 in the environment: on at the first pass in which a scene
 * runs while a drop lies or blinks): the option changed at the top of a pass, as a player changes it in the Options screen while playing.
 * The trace gets a line `switch PASS on|off`. */
enum { SWITCHES = 8 };
static struct {
    unsigned pass;
    int on;
} switches[SWITCHES];
static int switch_count, switch_at_scene;

int pc_long_drops_switch(unsigned pass, int on) {
    if (switch_count == SWITCHES) return -1;
    switches[switch_count].pass = pass;
    switches[switch_count].on = on;
    switch_count++;
    return 0;
}

void pc_long_drops_switch_at_scene(void) {
    switch_at_scene = 1;
}

static void switch_to(unsigned pass, int on) {
    pc_option_set(PC_OPT_LONG_DROPS, on);
    if (trace.file != NULL && fprintf(trace.file, "switch %u %s\n", pass, on ? "on" : "off") < 0) trace.failed = 1;
}

static int lying_drop(void) {
    for (int slot = 0; slot < SLOTS; slot++) {
        const u8 *rec = Pool_class80_records + slot * RECORD;

        /* PS1-layout: the id byte +2 */
        if (used(slot) && rec[2] == DROP_ID && (rec[STATE] == WAITING || rec[STATE] == BLINKING)) return 1;
    }
    return 0;
}

int pc_long_drops_spray(unsigned pass, unsigned spec, int dx) {
    if (spray_count == SPRAYS) return -1;
    sprays[spray_count].pass = pass;
    sprays[spray_count].spec = spec;
    sprays[spray_count].dx = dx;
    spray_count++;
    return 0;
}

void pc_long_drops_pass(unsigned pass, unsigned vblanks) {
    unsigned use = 0, drops = 0;

    for (int k = 0; k < switch_count; k++) {
        if (switches[k].pass == pass) switch_to(pass, switches[k].on);
    }
    if (switch_at_scene && Scene_work.active != 0 && lying_drop()) {
        switch_at_scene = 0;
        switch_to(pass, 1);
    }
    for (int k = 0; k < spray_count; k++) {
        if (sprays[k].pass == pass) {
            s16 at[4] = {(s16)(Player_work_pos[0] + sprays[k].dx), D_800B51C6[0], D_800B51C8[0], 0};

            Stage_pickup_spray(at, sprays[k].spec);
        }
    }
    if (trace.file == NULL) return;
    trace.passes++;
    for (int slot = 0; slot < SLOTS; slot++) {
        use += (unsigned)used(slot);
        drops += used(slot) && Pool_class80_records[slot * RECORD + 2] == DROP_ID;
    }
    if (use > trace.high) {
        trace.high = use;
        trace.high_pass = pass;
    }
    if (drops == 0) return;
    if (fprintf(trace.file, "pass %u vb %u use %u full %u gave %u mode %u.%u scene %u drops %u:", pass, vblanks, use, trace.full, trace.gave,
                Game_work[0], Game_work[1], Scene_work.active, drops) < 0) {
        trace.failed = 1;
    }
    for (int slot = 0; slot < SLOTS; slot++) {
        const u8 *rec = Pool_class80_records + slot * RECORD;

        /* PS1-layout: slot:kind:size:state:countdown:shown, the record's bytes +3, +0xA, +8, +0xB and bit 1 of +0; the id byte +2 */
        if (used(slot) && rec[2] == DROP_ID &&
            fprintf(trace.file, " %d:%u:%u:%u:%u:%u", slot, rec[3], rec[0xA], rec[STATE], rec[TIMER], (rec[0] >> 1) & 1u) < 0) {
            trace.failed = 1;
        }
    }
    if (fputc('\n', trace.file) == EOF) trace.failed = 1;
}

int pc_long_drops_trace_end(void) {
    int failed;

    if (trace.file == NULL) return 0;
    if (fprintf(trace.file, "end passes %u high %u at %u full %u gave %u\n", trace.passes, trace.high, trace.high_pass, trace.full,
                trace.gave) < 0) {
        trace.failed = 1;
    }
    if (fclose(trace.file) != 0) trace.failed = 1;
    trace.file = NULL;
    failed = trace.failed;
    trace.failed = 0;
    return failed ? -1 : 0;
}
