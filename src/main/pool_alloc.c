#include "common.h"
#include "ps1ptr.h"
#include "vararg.h"
#include "debugtext.h"
#include "objhdr.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "psyq/libetc.h"
#include "gte.h"
#include "playerpos.h"
#include "bearing.h"
#include "meshdraw.h"
#include "scene.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "actorhit.h"

/* DATA-OK: code, not data. The hex literals here are field offsets, scratchpad addresses, masks and GTE register numbers; the unit passed the
 * hygiene check's 1024-literal limit as more of its functions became C. */

extern u8 D_8009F108[]; /* 16 slots of 0x3C0 bytes (the pool Pool_reset_actor_pools empties) */
extern u8 Pool_class40_records[]; /* 4 records of 0x5A4 bytes */
extern u8 Pool_class60_records[]; /* 32 slots of 0x10C bytes */
extern u8 Pool_child_effect_records[]; /* 16 slots of 0x10C bytes */
extern u32 Pool_class20_in_use, Pool_class40_in_use, Pool_class60_in_use, Pool_child_effect_in_use; /* the pools' in-use bits (bit 31 - n: slot n) */

/* The head of a pool slot, as the four allocators below clear it: the two words they reach through the type (the other header fields
 * are written by byte offset, tagged PS1-layout; the slot types of the pools differ past this head). */
typedef struct {
    u8 pad0[0x10];
    u32 f10;
    u8 pad14[0x64];
    u32 f78;
} PoolSlotHdr;
PS1_LAYOUT(PoolSlotHdr, 0x7C);

/* Takes the first free class 0x20 actor slot in D_8009F108 and initializes its header.
 * The saved in-use mask drives the search. The update reads Pool_class20_in_use again.
 * Returns 0 when all 16 slots are in use. */
u8 *Pool_take_class20_actor(void) {
    s32 slot_index;
    u32 in_use = Pool_class20_in_use;

    for (slot_index = 0; slot_index < 16; slot_index++) {
        if ((s32)(in_use << slot_index) >= 0) {
            u8 *slot = D_8009F108 + slot_index * 0x3C0;

            ((PoolSlotHdr *)slot)->f10 = 0;
            ((PoolSlotHdr *)slot)->f78 = 0;
            Pool_class20_in_use |= (1u << 31) >> slot_index;
            *(s16 *)(slot + 2) = 0; /* PS1-layout */
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            *(u32 *)(slot + 0x74) = 0;
            PC_HOOK(key_take, slot, 0);
            return slot;
        }
    }
    return 0;
}

/* Takes the first free class 0x40 actor slot in Pool_class40_records and initializes its header.
 * Uses Pool_class40_in_use for the four 0x5A4-byte slots. Returns 0 when all four are in use. */
u8 *Pool_take_class40_actor(void) {
    s32 slot_index;
    u32 in_use = Pool_class40_in_use;

    for (slot_index = 0; slot_index < 4; slot_index++) {
        if ((s32)(in_use << slot_index) >= 0) {
            u8 *slot = Pool_class40_records + slot_index * 0x5A4;

            ((PoolSlotHdr *)slot)->f10 = 0;
            ((PoolSlotHdr *)slot)->f78 = 0;
            Pool_class40_in_use |= (1u << 31) >> slot_index;
            *(s16 *)(slot + 2) = 0; /* PS1-layout */
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            *(u32 *)(slot + 0x74) = 0;
            PC_HOOK(key_take, slot, 0);
            return slot;
        }
    }
    return 0;
}

/* Takes the first free class 0x60 actor slot in Pool_class60_records and initializes its header.
 * Uses Pool_class60_in_use for the 32 slots of 0x10C bytes. Returns 0 when all 32 are in use. */
u8 *Pool_take_class60_actor(void) {
    s32 slot_index;
    u32 in_use = Pool_class60_in_use;

    for (slot_index = 0; slot_index < 0x20; slot_index++) {
        if ((s32)(in_use << slot_index) >= 0) {
            u8 *slot = Pool_class60_records + slot_index * 0x10C;

            ((PoolSlotHdr *)slot)->f10 = 0;
            ((PoolSlotHdr *)slot)->f78 = 0;
            Pool_class60_in_use |= (1u << 31) >> slot_index;
            *(s16 *)(slot + 2) = 0; /* PS1-layout */
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            *(u32 *)(slot + 0x74) = 0;
            PC_HOOK(key_take, slot, 0x88);
            return slot;
        }
    }
    return 0;
}

/* Takes the first free child effect slot in Pool_child_effect_records and initializes its header.
 * The hit-effect and SHL effect spawners use this 16-slot bank.
 * Returns 0 when all 16 slots are in use. */
u8 *Pool_take_child_effect_slot(void) {
    s32 slot_index;
    u32 in_use = Pool_child_effect_in_use;

    for (slot_index = 0; slot_index < 0x10; slot_index++) {
        if ((s32)(in_use << slot_index) >= 0) {
            u8 *slot = Pool_child_effect_records + slot_index * 0x10C;

            ((PoolSlotHdr *)slot)->f10 = 0;
            ((PoolSlotHdr *)slot)->f78 = 0;
            Pool_child_effect_in_use |= (1u << 31) >> slot_index;
            *(s16 *)(slot + 2) = 0; /* PS1-layout */
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            *(u32 *)(slot + 0x74) = 0;
            PC_HOOK(key_take, slot, 0x88);
            return slot;
        }
    }
    return 0;
}
