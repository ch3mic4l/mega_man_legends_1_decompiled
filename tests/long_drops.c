/* The drop handlers of src/main/stage_fx.c and the small-effect pool of src/main/pool_bearing.c, run pass by pass with the 2.0 option
 * "Drops last longer" (src/pc/features/long_drops.c) off or on. Built and judged by tests/test_long_drops.py, which holds the
 * expected numbers; this program only reports what happened. No game data: the stage is a flat floor and the tables are zero but
 * for the reach of the pick-up test.
 *
 *     long_drops off|on life            one drop of each kind and size: its passes lying and blinking
 *     long_drops off|on twin SEED       random drops and other effects: one line per pass with a digest of all pool memory
 *     long_drops off|on full SEED       a full pool, then takes: who gives way
 *     long_drops off|on reuse           a drop taken by the player in its second wait, and the next drop in its slot
 *     long_drops off|on switch          the option switched during a drop's life */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "ps1ptr.h"
#include "stgpos.h"
#include "psyq/libgte.h"
#include "../src/pc/features/options/option_table.h"

enum { SLOTS = 64, RECORD = 0x48, DROP = 0x87, OTHER = 0x10, FAR = 20000 };

/* --- what the two game files and the feature link against --- */
u8 Pool_class80_records[SLOTS * RECORD];
s32 Pool_class80_in_use[2], Pool_class80_pending[2];
int pc_interp_keys_enabled;
void pc_keys_slot(const void *record, unsigned offset, int live) { (void)record; (void)offset; (void)live; }
void pc_keys_part(const char *file, unsigned line, int part) { (void)file; (void)line; (void)part; }

s16 Player_work_pos[1] = {FAR}, D_800B51C6[1], D_800B51C8[1];
u16 Pickup_reach[16] = {40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40}, Pickup_amounts[64], Pickup_life_amounts[64];
s8 Game_stage_mode[1];
u8 Stage_pickup_contact_rows[0x60], Stage_pickup_floor_clearances[0x60];
u16 Stage_pickup_base_scales[8] = {0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0, 0, 0};

static unsigned rand_calls, rand_state, zenny, life, sounds;

int psyq_rand(void) {
    rand_calls++;
    rand_state = rand_state * 1103515245u + 12345u;
    return (int)((rand_state >> 16) & 0x7FFF);
}

/* Addresses of this program's own objects, as 32-bit offsets from one of them. */
static u8 anchor;
u32 ps1_from_host(const void *p) { return (u32)((const u8 *)p - &anchor); }
void *ps1_to_host(u32 addr) { return &anchor + (s32)addr; }

void Table_lookup_entry_stage(u8 *rec, u8 *key) { (void)rec; (void)key; }
s32 Sound_queue_command_at(s32 id, StgPos *pos) { (void)id; (void)pos; sounds++; return 0; }
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m) { (void)r; return m; }
MATRIX *RotMatrixY(s32 r, MATRIX *m) { (void)r; return m; }
MATRIX *ScaleMatrix(MATRIX *m, VECTOR *v) { (void)v; return m; }
s32 Game_zenny_add(s32 amount, s32 mode, s32 which) { (void)amount; (void)mode; (void)which; zenny++; return 0; }
void Player_change_life(s32 amount, s32 player_slot) { (void)amount; (void)player_slot; life++; }
/* the floor throws the drop back up */
s32 Contact_reflect_speed(SVECTOR *spd, s32 mask) { (void)mask; spd->vy = (s16)-spd->vy; return 0; }
s32 Map_probe_floor(u8 *pos, s32 *vec, s32 dy, u32 cls) { (void)pos; (void)vec; (void)dy; (void)cls; return 0; }
/* A flat floor at height 0 (down is positive). */
s32 Contact_move_effect(StgPos *dst, StgPos *src, s32 mode, void *tab) {
    (void)src; (void)mode; (void)tab;
    if (dst->y < 0) return 0;
    dst->y = 0;
    return 0x1000;
}

u8 *Pool_take_small_effect(void);
void Stage_pickup_start(u8 *rec);
void Stage_pickup_move(u8 *rec);
void Stage_pickup_wait(u8 *rec);
void Stage_pickup_blink(u8 *rec);
void Stage_pickup_free(u8 *rec);
void Stage_pickup_take_hop(u8 *rec);
void Stage_pickup_take_rise(u8 *rec);
void Stage_pickup_take_end(u8 *rec);
/* the order of Stage_pickup_handlers (main's data, 0x8008A6A8) */
static void (*const handlers[8])(u8 *) = {Stage_pickup_start, Stage_pickup_move, Stage_pickup_wait, Stage_pickup_blink,
                                          Stage_pickup_free, Stage_pickup_take_hop, Stage_pickup_take_rise, Stage_pickup_take_end};

/* --- the test's own book of each slot, kept apart from the feature's --- */
static int age[SLOTS];      /* passes since the drop came to rest; -1 before */
static int waited[SLOTS], blinked[SLOTS], flips[SLOTS], first_blink[SLOTS];
static unsigned pass_no;

static u8 *record(int slot) { return Pool_class80_records + slot * RECORD; }
static int used(int slot) { return (int)(((u32)Pool_class80_in_use[slot / 32] << (slot % 32)) >> 31); }

static void fail(const char *what) {
    printf("BROKEN %s\n", what);
    exit(3);
}

/* A drop as Stage_pickup_spray fills it: kind 0 a refractor shard, kind 1 a life cube. */
static int drop(int kind, int size, int height) {
    u8 *rec = Pool_take_small_effect();
    int slot;

    if (rec == NULL) return -1;
    slot = (int)((rec - Pool_class80_records) / RECORD);
    rec[0] = kind ? 0x19 : 0x15;
    rec[3] = (u8)kind;
    rec[2] = DROP;
    rec[9] = 0;
    rec[0xA] = (u8)size;
    *(s16 *)(rec + 0x3A) = (s16)-height;
    *(u16 *)(rec + 0x3E) = 0x1000;
    *(u16 *)(rec + 0x2E) = (u16)-12;
    *(u16 *)(rec + 0x34) = 5;
    age[slot] = -1;
    waited[slot] = blinked[slot] = flips[slot] = first_blink[slot] = 0;
    return slot;
}

/* Some other effect: this program never steps it. */
static int other(void) {
    u8 *rec = Pool_take_small_effect();

    if (rec == NULL) return -1;
    rec[0] = 1;
    rec[2] = OTHER;
    return (int)((rec - Pool_class80_records) / RECORD);
}

static void release(int slot) {
    Pool_class80_in_use[slot / 32] &= ~(s32)(0x80000000u >> (slot % 32));
    Pool_class80_pending[slot / 32] &= ~(s32)(0x80000000u >> (slot % 32));
}

/* One pass: every drop's handler in slot order, then the frees take effect (Pool_flush_pending_frees). */
static void pass(void) {
    pass_no++;
    for (int slot = 0; slot < SLOTS; slot++) {
        u8 *rec = record(slot);
        int state, shown;

        if (!used(slot) || rec[0] == 0 || rec[2] != DROP) continue;
        state = rec[8];
        shown = rec[0] & 2;
        if (state > 7) fail("a state past the handler table");
        if (state == 2) waited[slot]++;
        if (state == 3) {
            if (blinked[slot]++ == 0) first_blink[slot] = rec[0xB];
        }
        if (age[slot] >= 0) age[slot]++;
        handlers[state](rec);
        if (state == 3 && (rec[0] & 2) != shown) flips[slot]++;
        if (state == 1 && rec[8] == 2) age[slot] = 0;
    }
    for (int bank = 0; bank < 2; bank++) {
        Pool_class80_in_use[bank] &= ~Pool_class80_pending[bank];
        Pool_class80_pending[bank] = 0;
    }
}

static u32 digest(void) {
    u32 hash = 2166136261u;

    for (size_t i = 0; i < sizeof(Pool_class80_records); i++) hash = (hash ^ Pool_class80_records[i]) * 16777619u;
    hash = (hash ^ (u32)Pool_class80_in_use[0]) * 16777619u;
    hash = (hash ^ (u32)Pool_class80_in_use[1]) * 16777619u;
    hash = (hash ^ rand_calls) * 16777619u;
    hash = (hash ^ sounds) * 16777619u;
    return (hash ^ zenny ^ (life << 16)) * 16777619u;
}

static void run_out(int slot, const char *label) {
    int limit = 2000;

    while (used(slot) && --limit > 0) pass();
    if (limit == 0) fail("a drop that never goes");
    printf("%s wait %d blink %d countdown %d flips %d rand %u\n", label, waited[slot], blinked[slot], first_blink[slot], flips[slot],
           rand_calls);
}

static void life_case(void) {
    for (int kind = 0; kind < 2; kind++) {
        for (int size = 0; size < 5; size++) {
            char label[64];
            int slot;

            rand_state = (unsigned)(kind * 16 + size + 1);
            rand_calls = 0;
            slot = drop(kind, size, 60 + size * 7);
            snprintf(label, sizeof(label), "kind %d size %d", kind, size);
            run_out(slot, label);
        }
    }
}

static void twin_case(unsigned seed) {
    unsigned script = seed * 2654435761u + 1;
    int far = 1;

    rand_state = seed;
    for (int n = 0; n < 1200; n++) {
        int blinking = 0, lying = 0, count = 0;

        script = script * 1664525u + 1013904223u;
        if ((script >> 24) % 9 == 0) drop((int)((script >> 8) & 1), (int)((script >> 10) % 5), 30 + (int)((script >> 13) % 90));
        if ((script >> 24) % 23 == 1) {
            int slot = other();
            if (slot >= 0 && ((script >> 5) & 3) == 0) release(slot);
        }
        /* the player walks through now and then, by this program's own clock */
        if ((script >> 20) % 97 == 3) far = !far;
        Player_work_pos[0] = far ? FAR : 0;
        pass();
        for (int slot = 0; slot < SLOTS; slot++) {
            if (!used(slot) || record(slot)[2] != DROP) continue;
            count++;
            lying += record(slot)[8] == 2;
            blinking += record(slot)[8] == 3;
        }
        printf("pass %u digest %08x drops %d lying %d blinking %d rand %u taken %u\n", pass_no, digest(), count, lying, blinking, rand_calls,
               zenny + life);
    }
}

static void full_case(unsigned seed) {
    unsigned script = seed * 40503u + 7;
    int made = 0, others = 0;
    u32 before[SLOTS];

    rand_state = seed;
    /* drops made over 420 passes, so that every age from falling to the long blink's end is there; then the rest filled */
    for (int n = 0; n < 420; n++) {
        script = script * 1664525u + 1013904223u;
        if ((script >> 24) % 8 == 0 && made < 48 && drop((int)((script >> 8) & 1), (int)((script >> 10) % 5), 40) >= 0) made++;
        pass();
    }
    /* only the free slots are filled: a take from the full pool belongs to the takes below, which are judged */
    for (int slot = 0; slot < SLOTS; slot++) others += !used(slot);
    for (int n = 0; n < others; n++) {
        if (other() < 0) fail("a free slot was not handed out");
    }
    for (int slot = 0; slot < SLOTS; slot++) {
        u8 *rec = record(slot);

        if (!used(slot)) fail("the pool is not full");
        before[slot] = 2166136261u;
        for (int i = 0; i < RECORD; i++) before[slot] = (before[slot] ^ rec[i]) * 16777619u;
        if (rec[2] == DROP) printf("drop slot %d state %d countdown %d age %d\n", slot, rec[8], rec[0xB], age[slot]);
    }
    printf("filled others %d\n", others);
    for (int n = 0; n < SLOTS + 2; n++) {
        static u8 was[SLOTS];
        u8 *rec;
        int slot, clean = 1, kept = 1;

        for (int k = 0; k < SLOTS; k++) was[k] = record(k)[2];
        rec = Pool_take_small_effect();
        if (rec == NULL) {
            printf("take %d none\n", n);
            break;
        }
        slot = (int)((rec - Pool_class80_records) / RECORD);
        /* the head as a take leaves it, the pool still full, every other record as it was */
        for (int i = 2; i < 0x14; i++) clean &= rec[i] == (i == 6 ? 3 : 0);
        clean &= rec[0] == 0 && used(slot) && Pool_class80_pending[0] == 0 && Pool_class80_pending[1] == 0;
        for (int k = 0; k < SLOTS; k++) {
            u32 hash = 2166136261u;

            if (k == slot) continue;
            for (int i = 0; i < RECORD; i++) hash = (hash ^ record(k)[i]) * 16777619u;
            kept &= hash == before[k] && used(k);
        }
        printf("take %d slot %d was %s age %d clean %d kept %d\n", n, slot, was[slot] == DROP ? "drop" : "other", age[slot], clean, kept);
        rec[0] = 1; /* the new owner: some other effect */
        rec[2] = OTHER;
        before[slot] = 2166136261u;
        for (int i = 0; i < RECORD; i++) before[slot] = (before[slot] ^ rec[i]) * 16777619u;
    }
}

static void reuse_case(void) {
    int slot, again, limit = 2000;

    rand_state = 5;
    slot = drop(0, 2, 50);
    while (age[slot] < 200 && --limit > 0) pass(); /* in its second wait with the option on; long gone with it off */
    printf("first lying %d state %d\n", waited[slot], used(slot) ? record(slot)[8] : -1);
    if (used(slot)) {
        Player_work_pos[0] = 0;
        while (used(slot) && --limit > 0) pass();
        Player_work_pos[0] = FAR;
    }
    printf("first taken %u\n", zenny);
    again = drop(1, 3, 50);
    if (again != slot) fail("the next drop is not in the same slot");
    run_out(again, "second");
}

static void switch_case(int start) {
    int slot, limit = 2000;

    rand_state = 9;
    slot = drop(0, 1, 50);
    while (age[slot] < 100 && --limit > 0) pass();
    pc_option_set(PC_OPT_LONG_DROPS, !start);
    run_out(slot, "switched at 100");
    pc_option_set(PC_OPT_LONG_DROPS, start);
    slot = drop(1, 4, 50);
    while (age[slot] < 200 && used(slot) && --limit > 0) pass();
    pc_option_set(PC_OPT_LONG_DROPS, !start);
    run_out(slot, "switched at 200");
}

int main(int argc, char **argv) {
    int on;

    if (argc < 3 || (strcmp(argv[1], "off") != 0 && strcmp(argv[1], "on") != 0)) return 2;
    on = strcmp(argv[1], "on") == 0;
    /* `off` sets nothing: it is the table's own state of a developer run */
    if (on && pc_option_set(PC_OPT_LONG_DROPS, 1) != 0) return 2;
    printf("option %d\n", pc_option(PC_OPT_LONG_DROPS));
    if (strcmp(argv[2], "life") == 0) life_case();
    else if (strcmp(argv[2], "twin") == 0 && argc == 4) twin_case((unsigned)strtoul(argv[3], NULL, 10));
    else if (strcmp(argv[2], "full") == 0 && argc == 4) full_case((unsigned)strtoul(argv[3], NULL, 10));
    else if (strcmp(argv[2], "reuse") == 0) reuse_case();
    else if (strcmp(argv[2], "switch") == 0) switch_case(on);
    else return 2;
    return 0;
}
