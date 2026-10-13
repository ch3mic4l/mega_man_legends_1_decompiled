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

extern u8 D_8009F108[]; /* 16 slots of 0x3C0 bytes (the pool func_8002E7A8 empties) */
extern u8 D_800C3580[]; /* 4 records of 0x5A4 bytes */
extern u8 D_8009CF88[]; /* 32 slots of 0x10C bytes */
extern u8 D_800BFB20[]; /* 16 slots of 0x10C bytes */
extern u32 D_800987E8, D_80098B20, D_800987CC, D_800989F0; /* the pools' in-use bits (bit 31 - n: slot n) */

/* The head of a pool slot, as the four allocators below clear it: the two words they reach through the type (the other header fields
 * are written by byte offset, tagged PS1-layout; the slot types of the pools differ past this head). */
typedef struct {
    u8 pad0[0x10];
    u32 f10;
    u8 pad14[0x64];
    u32 f78;
} PoolSlotHdr;
PS1_LAYOUT(PoolSlotHdr, 0x7C);

/* Takes the first free slot of the pool D_8009F108 (16 slots of 0x3C0 bytes, in-use bits D_800987E8): marks it used, clears its header fields and returns it (0 when all 16 are used). The word
 * is read once before the loop (the test of every slot) and again for the update. */
u8 *func_80031418(void) {
    s32 i;
    u32 w = D_800987E8;

    for (i = 0; i < 16; i++) {
        if ((s32)(w << i) >= 0) {
            u8 *slot = D_8009F108 + i * 0x3C0;

            ((PoolSlotHdr *)slot)->f10 = 0;
            ((PoolSlotHdr *)slot)->f78 = 0;
            D_800987E8 |= (1u << 31) >> i;
            *(s16 *)(slot + 2) = 0; /* PS1-layout */
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            *(u32 *)(slot + 0x74) = 0;
            return slot;
        }
    }
    return 0;
}

/* Takes the first free record of the pool D_800C3580 (4 records of 0x5A4 bytes, in-use bits D_80098B20): marks it used, clears its header fields and returns it (0 when all 4 are used). */
u8 *func_80031498(void) {
    s32 i;
    u32 w = D_80098B20;

    for (i = 0; i < 4; i++) {
        if ((s32)(w << i) >= 0) {
            u8 *slot = D_800C3580 + i * 0x5A4;

            ((PoolSlotHdr *)slot)->f10 = 0;
            ((PoolSlotHdr *)slot)->f78 = 0;
            D_80098B20 |= (1u << 31) >> i;
            *(s16 *)(slot + 2) = 0; /* PS1-layout */
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            *(u32 *)(slot + 0x74) = 0;
            return slot;
        }
    }
    return 0;
}

/* Takes the first free slot of the pool D_8009CF88 (32 slots of 0x10C bytes, in-use bits D_800987CC): marks it used, clears its header fields and returns it (0 when all 32 are used). */
u8 *func_80031518(void) {
    s32 i;
    u32 w = D_800987CC;

    for (i = 0; i < 0x20; i++) {
        if ((s32)(w << i) >= 0) {
            u8 *slot = D_8009CF88 + i * 0x10C;

            ((PoolSlotHdr *)slot)->f10 = 0;
            ((PoolSlotHdr *)slot)->f78 = 0;
            D_800987CC |= (1u << 31) >> i;
            *(s16 *)(slot + 2) = 0; /* PS1-layout */
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            *(u32 *)(slot + 0x74) = 0;
            return slot;
        }
    }
    return 0;
}

/* Takes the first free slot of the pool D_800BFB20 (16 slots of 0x10C bytes, in-use bits D_800989F0): marks it used, clears its header fields and returns it (0 when all 16 are used). */
u8 *func_80031598(void) {
    s32 i;
    u32 w = D_800989F0;

    for (i = 0; i < 0x10; i++) {
        if ((s32)(w << i) >= 0) {
            u8 *slot = D_800BFB20 + i * 0x10C;

            ((PoolSlotHdr *)slot)->f10 = 0;
            ((PoolSlotHdr *)slot)->f78 = 0;
            D_800989F0 |= (1u << 31) >> i;
            *(s16 *)(slot + 2) = 0; /* PS1-layout */
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            *(u32 *)(slot + 0x74) = 0;
            return slot;
        }
    }
    return 0;
}
