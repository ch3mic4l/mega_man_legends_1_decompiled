#include "common.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "vararg.h"
#include "debugtext.h"
#include "objhdr.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "psyq/libc.h"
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
#include "gamehelpers.h"
#include "cdqueue.h"
#include "stgreq_ids.h"
#include "stgmodel.h"
#include "jointdraw.h"

/* DATA-OK: code, not data. The hex literals here are field offsets, scratchpad addresses, masks and GTE register numbers; the unit passed the
 * hygiene check's 1024-literal limit as more of its functions became C. */

/* Draws one model block (a ModelHead) for Model_draw_jointed_unflagged: projects its vertices through the GTE into the
 * scratchpad (screen xy at 0x100, depth at 0x300), then adds each front-facing triangle (code 0x24) and quad (code 0x2C) to the ordering table
 * as a textured polygon in the primitive buffer. The polygon colour is the word at scratchpad 0xE4, sampled once at the start of each list
 * (triangles, then quads); the head's word w only carries texture state
 * (its high half is or-ed into the CLUT field, its low half into the texture-page field). Nothing is drawn when the block has no vertices. */
#ifdef NON_MATCHING
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
typedef struct {
    u16 uv0, uv1, uv2, uv3; /* texture words of the corners (the quad uses all four) */
    u32 idx;                /* vertex indices: bytes 0..2 (and 3 for a quad) */
} ModelFace;
PS1_LAYOUT(ModelFace, 0x0C);

/* Complete 0x100-byte render-control block, before the projected buffers. */
typedef struct {
    u8 reserved00[0x3C]; u32 ordering_table;
    u8 reserved40[0x30]; u32 packet;
    u8 reserved74[0x6C]; u32 clut, colour;
    u8 reservedE8[0x18];
} ModelDrawControl;
PS1_LAYOUT(ModelDrawControl, 0x100);
void Model_block_draw(ModelHead *blk) {
    ModelDrawControl *work = SPAD(0);
    /* Byte indices address the scratch buffers directly, including their overlap;
     * do not impose an artificial 128-element C member boundary. */
    u32 *sxy = SPAD(0x100);
    u16 *sz = SPAD(0x300);
    u32 texture_state = blk->w;
    u32 i, nvert;
    u32 depth;
    u32 *ot;
    u32 *prim;
    ModelFace *face;
    u32 *vtx_in;
    u32 corners, colour;
    u32 next0, next1, next2, next3, next4, next5;

    nvert = blk->nvert;
    if (nvert != 0) {
        vtx_in = PS1_P(u32, blk->vtx);
        gte_lwc2(0, vtx_in, 0);
        gte_lwc2(1, vtx_in, 4);
        gte_lwc2(2, vtx_in, 8);
        gte_lwc2(3, vtx_in, 12);
        gte_lwc2(4, vtx_in, 16);
        gte_lwc2(5, vtx_in, 20);
        for (i = 0; i < nvert; i += 3) {
            gte_rtpt();
            vtx_in += 6;
            next0 = vtx_in[0];
            next1 = vtx_in[1];
            next2 = vtx_in[2];
            next3 = vtx_in[3];
            next4 = vtx_in[4];
            next5 = vtx_in[5];
            gte_swc2(12, sxy, 0);
            gte_swc2(13, sxy, 4);
            gte_swc2(14, sxy, 8);
            sz[0] = gte_mfc2_nd(17);
            sz[1] = gte_mfc2_nd(18);
            sz[2] = gte_mfc2_nd(19);
            gte_mtc2(0, next0);
            gte_mtc2(1, next1);
            gte_mtc2(2, next2);
            gte_mtc2(3, next3);
            gte_mtc2(4, next4);
            gte_mtc2(5, next5);
            sxy += 3;
            sz += 3;
        }
        sxy = SPAD(0x100);
        sz = SPAD(0x300);
        /* A packet can overwrite the scratch colour. Each list uses
         * its entry value, so quads sample it again after triangles. */
        i = blk->ntri;
        colour = work->colour | 0x24000000;
        face = PS1_P(ModelFace, blk->tri);
        for (; i != 0; i--, face++) {
            corners = face->idx;
            gte_lwc2(12, &sxy[corners & 0xFF], 0);
            gte_lwc2(14, &sxy[(corners >> 16) & 0xFF], 0);
            gte_lwc2(13, &sxy[(corners >> 8) & 0xFF], 0);
            gte_nclip();
            if ((s32)gte_mfc2(24) > 0) {
                prim = PS1_P(u32, work->packet);
                work->packet += 0x20;
                gte_swc2(12, prim, 8);
                gte_swc2(13, prim, 0x10);
                gte_swc2(14, prim, 0x18);
                PC_HOOK(precise_copy, &prim[2], &sxy[corners & 0xFF]);
                PC_HOOK(precise_copy, &prim[4], &sxy[(corners >> 8) & 0xFF]);
                PC_HOOK(precise_copy, &prim[6], &sxy[(corners >> 16) & 0xFF]);
                gte_mtc2(17, sz[corners & 0xFF]);
                gte_mtc2(18, sz[(corners >> 8) & 0xFF]);
                gte_mtc2(19, sz[(corners >> 16) & 0xFF]);
                gte_avsz3();
                gte_swc2(7, &depth, 0);
                ot = PS1_P(u32, work->ordering_table) + (depth >> 1);
                addPrimLen(ot, prim, 7);
                prim[1] = colour;
                prim[3] = (texture_state & 0xFFFF0000) | face->uv0 | work->clut;
                prim[5] = (texture_state << 16) | face->uv1 | 0x200000;
                prim[7] = face->uv2;
            }
        }
        i = blk->nquad;
        colour = work->colour | 0x2C000000;
        face = PS1_P(ModelFace, blk->quad);
        for (; i != 0; i--, face++) {
            corners = face->idx;
            gte_lwc2(12, &sxy[corners & 0xFF], 0);
            gte_lwc2(14, &sxy[(corners >> 16) & 0xFF], 0);
            gte_lwc2(13, &sxy[(corners >> 8) & 0xFF], 0);
            gte_nclip();
            if ((s32)gte_mfc2(24) > 0) {
                prim = PS1_P(u32, work->packet);
                work->packet += 0x28;
                gte_swc2(12, prim, 8);
                gte_swc2(13, prim, 0x10);
                gte_swc2(14, prim, 0x18);
                PC_HOOK(precise_copy, &prim[2], &sxy[corners & 0xFF]);
                PC_HOOK(precise_copy, &prim[4], &sxy[(corners >> 8) & 0xFF]);
                PC_HOOK(precise_copy, &prim[6], &sxy[(corners >> 16) & 0xFF]);
                prim[8] = sxy[corners >> 24];
                PC_HOOK(precise_copy, &prim[8], &sxy[corners >> 24]);
                gte_mtc2(16, sz[corners & 0xFF]);
                gte_mtc2(17, sz[(corners >> 8) & 0xFF]);
                gte_mtc2(18, sz[(corners >> 16) & 0xFF]);
                gte_mtc2(19, sz[corners >> 24]);
                gte_avsz4();
                gte_swc2(7, &depth, 0);
                ot = PS1_P(u32, work->ordering_table) + (depth >> 1);
                addPrimLen(ot, prim, 9);
                prim[1] = colour;
                prim[3] = (texture_state & 0xFFFF0000) | face->uv0 | work->clut;
                prim[5] = (texture_state << 16) | face->uv1 | 0x200000;
                prim[7] = face->uv2;
                prim[9] = face->uv3;
            }
        }
    }
}

#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/actor_math", Model_block_draw);
#endif

extern u8 Pool_child_effect_records[], D_8009F108[], Pool_class40_records[], Pool_class60_records[], Pool_class80_records[], Pool_classC0_records[], Pool_classE0_records[], D_800BBA90[];
extern u32 Pool_child_effect_in_use[], Pool_class20_in_use[], Pool_class40_in_use[], Pool_class60_in_use[], Pool_classC0_in_use[], Pool_classE0_in_use[]; /* [] externs: the original reads them by lui/lw (this file has no $gp access) */
extern s32 Pool_class80_in_use[]; /* the 64-record pool's two in-use words */
/* Native fixture: src/pc/functest/Pool_reset_actor_pools.c. */
/* Empties the actor pools (the player pool only when with_players is nonzero) and numbers their slots: each slot's byte at +1 holds the
 * pool's kind in the high bits and its index in the low ones. Their allocation counters and pending bits are cleared too. */
extern u32 Pool_child_effect_pending[], Pool_class20_pending[], Pool_class40_pending[], Pool_class60_pending[], Pool_class80_pending_high[], Pool_classC0_pending[], Pool_classE0_pending[], Pool_class80_in_use_high[]; /* one word each; [] externs: read by lui/lw (this file has no $gp access) */
extern s32 Pool_class80_pending[];

/* Numbers a pool's slots: byte +1 of record i (records of `size` bytes) = kind | i. */
#define POOL_NUMBER_SLOTS(pool, count, size)                       \
    for (i = 0, off = 0; i < (count); i++, off += (size)) {        \
        (pool)[off + 1] = kind | i; /* PS1-layout: the slot byte */ \
    }
void Pool_reset_actor_pools(s32 with_players) {
    u32 i, off; /* the slot index and the byte offset of its record */
    s32 kind;   /* the pool's kind bits, set ahead of the clear as the original does */

    PC_HOOK(key_reset, with_players, Player_work);
    if (with_players != 0) {
        kind = 0;
        Memory_range_zero(Player_work, Player_work + 0xBE4 /* PS1-layout: inclusive last word of two complete player records */);
        POOL_NUMBER_SLOTS(Player_work, 2, 0x5F4);
    }
    kind = 0x10;
    Memory_range_zero(Pool_child_effect_records, Pool_child_effect_records + 0x10BC);
    Pool_child_effect_in_use[0] = 0;
    Pool_child_effect_pending[0] = 0;
    POOL_NUMBER_SLOTS(Pool_child_effect_records, 0x10, 0x10C);
    kind = 0x20;
    Memory_range_zero(D_8009F108, D_8009F108 + 0x3BFC);
    Pool_class20_in_use[0] = 0;
    Pool_class20_pending[0] = 0;
    POOL_NUMBER_SLOTS(D_8009F108, 0x10, 0x3C0);
    kind = 0x40;
    Memory_range_zero(Pool_class40_records, Pool_class40_records + 0x168C);
    Pool_class40_in_use[0] = 0;
    Pool_class40_pending[0] = 0;
    POOL_NUMBER_SLOTS(Pool_class40_records, 4, 0x5A4);
    kind = 0x60;
    Memory_range_zero(Pool_class60_records, Pool_class60_records + 0x217C);
    Pool_class60_in_use[0] = 0;
    Pool_class60_pending[0] = 0;
    POOL_NUMBER_SLOTS(Pool_class60_records, 0x20, 0x10C);
    kind = 0x80;
    Memory_range_zero(Pool_class80_records, Pool_class80_records + 0x11FC);
    Pool_class80_in_use[0] = 0;
    Pool_class80_in_use_high[0] = 0;
    Pool_class80_pending[0] = 0;
    Pool_class80_pending_high[0] = 0;
    POOL_NUMBER_SLOTS(Pool_class80_records, 0x40, 0x48);
    kind = 0xC0;
    Memory_range_zero(Pool_classC0_records, Pool_classC0_records + 0x23C);
    Pool_classC0_in_use[0] = 0;
    Pool_classC0_pending[0] = 0;
    POOL_NUMBER_SLOTS(Pool_classC0_records, 0x10, 0x24);
    kind = 0xE0;
    Memory_range_zero(Pool_classE0_records, Pool_classE0_records + 0x9FC);
    Pool_classE0_in_use[0] = 0;
    Pool_classE0_pending[0] = 0;
    POOL_NUMBER_SLOTS(Pool_classE0_records, 0x20, 0x50);
    Memory_range_zero(D_800BBA90, D_800BBA90 + 0x264);
    Memory_range_zero(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), MEMMAP_PTR(STAGE_CLEAR_LOW_LAST));
}
#undef POOL_NUMBER_SLOTS

extern u32 Pool_player_in_use; /* bit 31 - n: the player n has been placed */
/* Native fixture: src/pc/functest/Stage_spawn_entry_list.c. */
extern s8 Game_stage[];
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class40_actor(void);
u8 *Pool_take_class60_actor(void);
u8 *Pool_take_small_effect(void);
u8 *Pool_take_classC0_object(void);
u8 *Pool_take_classE0_object(void);

/* Game_work +0x78: a flag byte (the support car is out), and the word it starts, whose bytes 1..2 hold its stage and area. */
typedef union {
    s8 active;
    u32 word;
} GameStageMark;
PS1_LAYOUT(GameStageMark, 4);
extern u8 D_800C1B88[]; /* a GameStageMark */

/* One entry of a stage's spawn list; a flag of -1 ends the list. */
typedef struct {
    s8 flag;
    u8 type; /* 0x00 a player, 0x20..0xE0 an object pool */
    union {
        u16 h;
        u8 b[2]; /* the selector, the player index */
    } h2;
    u16 h4;
    u8 pad6;
    u8 b7; /* the heading, in 1/256 turns */
    u32 w8;
    StgPos pos;
} SpawnRec;
PS1_LAYOUT(SpawnRec, 0x14);

/* The common head of every spawned record. */
typedef struct {
    u8 flag;
    u8 f01;
    u16 f02;
    u16 f04;
    u8 pad06[2];
    u32 f08;
    u32 f0C;
    u8 pad10[4];
} SpawnHead;
PS1_LAYOUT(SpawnHead, 0x14);

/* A player's record or an actor of class 0x20, 0x40 or 0x60, as far as a spawn fills it. */
typedef struct {
    SpawnHead head;
    StgPos pos;
    StgPos32 fix;
    StgPos pos2;
    StgPos32 fix2;
    StgPos32 ang;
    StgPos rot;
    StgPos rot2;
} SpawnActor;
PS1_LAYOUT(SpawnActor, 0x64);

/* An object of class 0x80, 0xC0 or 0xE0, as far as a spawn fills it. */
typedef struct {
    SpawnHead head;
    StgPos pos;
    s16 x, y, z, pad22;
    u8 pad24[0x14];
    StgPos spawn_pos;
} SpawnObject;
PS1_LAYOUT(SpawnObject, 0x40);

static inline void Spawn_head(SpawnHead *head, SpawnRec *entry) {
    head->flag = entry->flag;
    head->f02 = entry->h2.h;
    head->f04 = entry->h4;
    head->f0C = entry->w8;
}

static inline void Spawn_pose(SpawnActor *actor, SpawnRec *entry) {
    actor->fix.x = actor->fix2.x = (u32)entry->pos.x << 16;
    actor->fix.y = actor->fix2.y = (u32)entry->pos.y << 16;
    actor->fix.z = actor->fix2.z = (u32)entry->pos.z << 16;
    actor->pos = actor->pos2 = entry->pos;
    actor->rot.x = actor->rot2.x = 0;
    actor->rot.y = actor->rot2.y = entry->b7 << 4;
    actor->rot.z = actor->rot2.z = 0;
}

static inline void Spawn_place(SpawnObject *object, SpawnRec *entry) {
    object->spawn_pos = entry->pos;
    object->x = entry->pos.x;
    object->y = entry->pos.y;
    object->z = entry->pos.z;
}

/* Creates a record for each entry of a stage's spawn list. Players are only placed when `place` is set. The support car (class 0x60, selector
 * 0x11) only appears where it was left. An entry whose pool is full, or of an unknown kind, is skipped. */
void Stage_spawn_entry_list(u8 *list, s32 place) {
    SpawnActor *actor;
    SpawnObject *object;

    while (((SpawnRec *)list)->flag != -1) {
        SpawnRec *entry = (SpawnRec *)list;

        switch (entry->type) {
        case 0x00:
            if (place != 0) {
                PL_WORK *player = (PL_WORK *)Player_work + 1; /* PS1-layout: the second of the two player records */

                Pool_player_in_use |= (1u << 31) >> entry->h2.b[1];
                if (entry->h2.b[1] == 0) {
                    player--;
                }
                PC_HOOK(key_take, player, 0);
                Spawn_head((SpawnHead *)player, entry);
                ((SpawnHead *)player)->f08 = 0;
                Spawn_pose((SpawnActor *)player, entry);
            }
            break;
        case 0x20:
            actor = (SpawnActor *)Pool_take_class20_actor();
            if (actor != NULL) {
                Spawn_head(&actor->head, entry);
                Spawn_pose(actor, entry);
            }
            break;
        case 0x40:
            actor = (SpawnActor *)Pool_take_class40_actor();
            if (actor != NULL) {
                Spawn_head(&actor->head, entry);
                Spawn_pose(actor, entry);
            }
            break;
        case 0x60:
            if (entry->h2.b[0] == 0x11 &&
                (((GameStageMark *)D_800C1B88)->active == 0 ||
                 (s32)(((GameStageMark *)D_800C1B88)->word << 8) >> 16 != (s16)PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]))) {
                break;
            }
            actor = (SpawnActor *)Pool_take_class60_actor();
            if (actor != NULL) {
                Spawn_head(&actor->head, entry);
                Spawn_pose(actor, entry);
            }
            break;
        case 0x80:
            object = (SpawnObject *)Pool_take_small_effect();
            if (object != NULL) {
                Spawn_head(&object->head, entry);
                Spawn_place(object, entry);
            }
            break;
        case 0xC0:
            object = (SpawnObject *)Pool_take_classC0_object();
            if (object != NULL) {
                Spawn_head(&object->head, entry);
                object->pos = entry->pos;
            }
            break;
        case 0xE0:
            object = (SpawnObject *)Pool_take_classE0_object();
            if (object != NULL) {
                Spawn_head(&object->head, entry);
                Spawn_place(object, entry);
            }
            break;
        }
        list += sizeof(SpawnRec);
    }
}

void Pool_defer_class40_free(u8 *rec);
void Pool_defer_class60_free(u8 *rec);
void Pool_release_small_effect(u8 *rec);
void Pool_defer_classE0_free(u8 *rec);

/* Native fixture: src/pc/functest/Pool_apply_flags.c. */
void Pool_apply_hold_flags(u8 *slot, s32 flags);
void Contact_clear_carry_links(s32 object_addr); /* the address of the freed record, as its PS1 address (the callee compares it with the words stored in the records) */
void Pool_defer_classC0_free(u8 *rec);

/* Applies hold or removal flags to the pools selected by pool_mask. Each
 * occupancy word is sampled when its bank is entered. Class 0x80 has two
 * 32-slot banks. Mask bits 5 and 6 select records in either bank by the
 * high bit of their class byte. The title pool keeps its flags at byte 0.
 * PS1-layout: each byte cursor walks records of its pool's fixed stride. */
void Pool_apply_flags(s32 pool_mask, s32 flags) {
    s32 i;
    s32 g;
    u8 *actor;
    u8 *class40;
    u8 *child;
    u8 *flagged;
    u8 *class80;
    u8 *classC0;
    u8 *classE0;
    u8 *title;
    u32 occupied;

    if (pool_mask & 1) {
        PL_WORK *player = (PL_WORK *)Player_work;

        occupied = Pool_player_in_use;
        for (i = 0; i < 2; i++, player++) {
            if ((s32)(occupied << i) < 0) {
                if (flags & 0x80) {
                    PC_HOOK(key_free, player);
                    Pool_player_in_use &= ~((1u << 31) >> i);
                    player->f00 = 0;
                } else {
                    Pool_apply_hold_flags((u8 *)player, flags);
                }
            }
        }
    }
    if (pool_mask & 2) {
        actor = D_8009F108;
        occupied = Pool_class20_in_use[0];
        for (i = 0; i < 0x10; i++, actor += 0x3C0) {
            if ((s32)(occupied << i) < 0) {
                if (flags & 0x80) {
                    Contact_clear_carry_links(PS1_A(actor));
                    Pool_defer_class20_free(actor);
                } else {
                    Pool_apply_hold_flags(actor, flags);
                }
            }
        }
    }
    if (pool_mask & 4) {
        class40 = Pool_class40_records;
        occupied = Pool_class40_in_use[0];
        for (i = 0; i < 4; i++, class40 += 0x5A4) {
            if ((s32)(occupied << i) < 0) {
                if (flags & 0x80) {
                    Contact_clear_carry_links(PS1_A(class40));
                    Pool_defer_class40_free(class40);
                } else {
                    Pool_apply_hold_flags(class40, flags);
                }
            }
        }
    }
    if (pool_mask & 8) {
        child = Pool_child_effect_records;
        occupied = Pool_child_effect_in_use[0];
        for (i = 0; i < 0x10; i++, child += 0x10C) {
            if ((s32)(occupied << i) < 0) {
                if (flags & 0x80) {
                    Contact_clear_carry_links(PS1_A(child));
                    Pool_defer_child_effect_free(child);
                } else {
                    Pool_apply_hold_flags(child, flags);
                }
            }
        }
    }
    if (pool_mask & 0x10) {
        flagged = Pool_class60_records;
        occupied = Pool_class60_in_use[0];

        for (i = 0; i < 0x20; i++, flagged += 0x10C) {
            if (((s32)(occupied << i) < 0) || (flagged[0] & 3)) {
                if (flags & 0x80) {
                    Contact_clear_carry_links(PS1_A(flagged));
                    Pool_defer_class60_free(flagged);
                } else {
                    Pool_apply_hold_flags(flagged, flags);
                }
            }
        }
    }
    if (pool_mask & 0x20) {
        class80 = Pool_class80_records;

        for (i = 0; i < 2; i++) {
            occupied = Pool_class80_in_use[i]; /* one occupancy word per bank of 32 records */

            for (g = 0; g < 0x20; g++, class80 += 0x48) {
                /* PS1-layout: byte +2 selects the upper class in each 0x48-byte record. */
                if (((s32)(occupied << g) < 0) && class80[2] >= 0x80) {
                    if (flags & 0x80) {
                        Pool_release_small_effect(class80);
                    } else {
                        Pool_apply_hold_flags(class80, flags);
                    }
                }
            }
        }
    }
    if (pool_mask & 0x40) {
        class80 = Pool_class80_records;

        for (i = 0; i < 2; i++) {
            occupied = Pool_class80_in_use[i];

            for (g = 0; g < 0x20; g++, class80 += 0x48) {
                /* PS1-layout: byte +2 selects the lower class in each 0x48-byte record. */
                if (((s32)(occupied << g) < 0) && class80[2] < 0x80) {
                    if (flags & 0x80) {
                        Pool_release_small_effect(class80);
                    } else {
                        Pool_apply_hold_flags(class80, flags);
                    }
                }
            }
        }
    }
    if (pool_mask & 0x80) {
        classC0 = Pool_classC0_records;
        occupied = Pool_classC0_in_use[0];
        for (i = 0; i < 0x10; i++, classC0 += 0x24) {
            if ((s32)(occupied << i) < 0) {
                if (flags & 0x80) {
                    Pool_defer_classC0_free(classC0);
                } else {
                    Pool_apply_hold_flags(classC0, flags);
                }
            }
        }
    }
    if (pool_mask & 0x100) {
        classE0 = Pool_classE0_records;
        occupied = Pool_classE0_in_use[0];
        for (i = 0; i < 0x20; i++, classE0 += 0x50) {
            if ((s32)(occupied << i) < 0) {
                if (flags & 0x80) {
                    Contact_clear_carry_links(PS1_A(classE0));
                    Pool_defer_classE0_free(classE0);
                } else {
                    Pool_apply_hold_flags(classE0, flags);
                }
            }
        }
    }
    if (pool_mask & 0x200) {
        title = D_800BBA90;

        for (i = 0; i < 0xB; i++, title += 0x38) {
            if (title[0] & 3) {
                if (flags & 0x80) {
                    title[0] = 0;
                } else {
                    if (flags & 1) {
                        title[0] ^= 1;
                    }
                    if (flags & 4) {
                        title[0] ^= 2;
                    }
                    if (flags & 2) {
                        title[0] |= 1;
                    }
                    if (flags & 8) {
                        title[0] |= 2;
                    }
                }
            }
        }
    }
}

/* Applies the hold flags to a live pool slot. Flags 0x01 and 0x04
 * toggle the two hold bits at +6. Flags 0x02 and 0x08 can set
 * the same bits after the toggles. */
void Pool_apply_hold_flags(u8 *slot, s32 flags) {
    if (flags & 1) {
        slot[6] ^= 1; /* PS1-layout: hold flags at +6. */
    }
    if (flags & 4) {
        slot[6] ^= 2; /* PS1-layout: hold flags at +6. */
    }
    if (flags & 2) {
        slot[6] |= 1; /* PS1-layout: hold flags at +6. */
    }
    if (flags & 8) {
        slot[6] |= 2; /* PS1-layout: hold flags at +6. */
    }
}

void Pool_shift_dual_positions(u8 *slot, s16 *offset);
void Pool_shift_selected_position(u8 *slot, s16 *offset);
void Pool_shift_short_position(u8 *slot, s16 *offset);
void Pool_defer_classC0_free(u8 *rec);

/* Frees or shifts the live slots of the pools set in `pools` (0x2 D_8009F108, 0x4 Pool_class40_records, 0x8 Pool_child_effect_records, 0x10 Pool_class60_records, 0x20 / 0x40
 * the 64 records of Pool_class80_records with byte +2 >= 0x80 / below it, 0x80 Pool_classC0_records, 0x100 Pool_classE0_records): a slot with mask 0x20 of byte +6 goes to
 * the pool's shift handler with `offset` (skipped when NULL), any other to the pool's free function. Game_play_state calls it with the camera
 * move or NULL. MATCHING (m7-regperm1): one record pointer per pool, the bank word read as `Pool_class80_in_use[i]` on each outer pass. */
void Pool_free_or_shift(s32 pools, s16 *offset) {
    s32 i;
    s32 j;
    u8 *rec02;
    u8 *rec04;
    u8 *rec08;
    u8 *rec10;
    u8 *rec64;
    u8 *rec80;
    u8 *rec100;
    u32 bits;

    if (pools & 2) {
        rec02 = D_8009F108;
        bits = Pool_class20_in_use[0];
        for (i = 0; i < 0x10; i++, rec02 += 0x3C0) { /* PS1-layout */
            if ((s32)(bits << i) < 0) {
                if (rec02[6] & 0x20) {
                    if (offset != NULL) {
                        Pool_shift_dual_positions(rec02, offset);
                    }
                } else {
                    Pool_defer_class20_free(rec02);
                }
            }
        }
    }
    if (pools & 4) {
        rec04 = Pool_class40_records;
        bits = Pool_class40_in_use[0];
        for (i = 0; i < 4; i++, rec04 += 0x5A4) {
            if ((s32)(bits << i) < 0) {
                if (rec04[6] & 0x20) {
                    if (offset != NULL) {
                        Pool_shift_dual_positions(rec04, offset);
                    }
                } else {
                    Pool_defer_class40_free(rec04);
                }
            }
        }
    }
    if (pools & 8) {
        rec08 = Pool_child_effect_records;
        bits = Pool_child_effect_in_use[0];
        for (i = 0; i < 0x10; i++, rec08 += 0x10C) {
            if ((s32)(bits << i) < 0) {
                if (rec08[6] & 0x20) {
                    if (offset != NULL) {
                        Pool_shift_dual_positions(rec08, offset);
                    }
                } else {
                    Pool_defer_child_effect_free(rec08);
                }
            }
        }
    }
    if (pools & 0x10) {
        rec10 = Pool_class60_records;
        bits = Pool_class60_in_use[0];
        for (i = 0; i < 0x20; i++, rec10 += 0x10C) {
            if ((s32)(bits << i) < 0) {
                if (rec10[6] & 0x20) {
                    if (offset != NULL) {
                        Pool_shift_dual_positions(rec10, offset);
                    }
                } else {
                    Pool_defer_class60_free(rec10);
                }
            }
        }
    }
    if (pools & 0x20) {
        rec64 = Pool_class80_records;
        for (i = 0; i < 2; i++) {
            bits = Pool_class80_in_use[i];
            for (j = 0; j < 0x20; j++, rec64 += 0x48) {
                if ((s32)(bits << j) < 0 && rec64[2] >= 0x80) {
                    if (rec64[6] & 0x20) {
                        if (offset != NULL) {
                            Pool_shift_selected_position(rec64, offset);
                        }
                    } else {
                        Pool_release_small_effect(rec64);
                    }
                }
            }
        }
    }
    if (pools & 0x40) {
        rec64 = Pool_class80_records;
        for (i = 0; i < 2; i++) {
            bits = Pool_class80_in_use[i];
            for (j = 0; j < 0x20; j++, rec64 += 0x48) {
                if ((s32)(bits << j) < 0 && rec64[2] < 0x80) {
                    if (rec64[6] & 0x20) {
                        if (offset != NULL) {
                            Pool_shift_selected_position(rec64, offset);
                        }
                    } else {
                        Pool_release_small_effect(rec64);
                    }
                }
            }
        }
    }
    if (pools & 0x80) {
        rec80 = Pool_classC0_records;
        bits = Pool_classC0_in_use[0];
        for (i = 0; i < 0x10; i++, rec80 += 0x24) {
            if ((s32)(bits << i) < 0) {
                if (rec80[6] & 0x20) {
                    if (offset != NULL) {
                        Pool_shift_short_position(rec80, offset);
                    }
                } else {
                    Pool_defer_classC0_free(rec80);
                }
            }
        }
    }
    if (pools & 0x100) {
        rec100 = Pool_classE0_records;
        bits = Pool_classE0_in_use[0];
        for (i = 0; i < 0x20; i++, rec100 += 0x50) {
            if ((s32)(bits << i) < 0) {
                if (rec100[6] & 0x20) {
                    if (offset != NULL) {
                        Pool_shift_selected_position(rec100, offset);
                    }
                } else {
                    Pool_defer_classE0_free(rec100);
                }
            }
        }
    }
}


/* Pool_shift_dual_positions and Pool_shift_short_position both add to
 * these coordinates as unsigned halfwords, wrapping at 16 bits. */
typedef struct {
    u8 pad00[0x14];
    u16 x;
    u8 pad16[2];
    u16 z;
} PoolShiftXZ;
PS1_LAYOUT(PoolShiftXZ, 0x1A);

/* Moves both X/Z positions of a retained slot in the pools selected by masks
 * 0x02 through 0x10. Applies the same offset to the short coordinates and
 * to their 16.16 counterparts. */
void Pool_shift_dual_positions(u8 *slot, s16 *offset) {
    ((PoolShiftXZ *)slot)->x += offset[0];
    ((PoolShiftXZ *)slot)->z += offset[2];
    ((StgMove *)slot)->fix.x += (u32)(s32)offset[0] << 16;
    ((StgMove *)slot)->fix.z += (u32)(s32)offset[2] << 16;
    *(u16 *)(slot + 0x2C) += offset[0]; /* PS1-layout */
    *(u16 *)(slot + 0x30) += offset[2]; /* PS1-layout */
    ((StgMove *)slot)->fix2.x += (u32)(s32)offset[0] << 16;
    ((StgMove *)slot)->fix2.z += (u32)(s32)offset[2] << 16;
}

/* Moves a retained slot's selected short X/Z position. Flag mask 0x04 in
 * its first byte selects +0x38/+0x3C instead of +0x1C/+0x20. */
void Pool_shift_selected_position(u8 *slot, s16 *offset) {
    if (slot[0] & 4) { /* PS1-layout: the pool record's flag byte (+0) and the halfword pairs at +0x1C and +0x38 */
        *(u16 *)(slot + 0x38) += offset[0]; /* PS1-layout */
        *(u16 *)(slot + 0x3C) += offset[2]; /* PS1-layout */
    } else {
        *(u16 *)(slot + 0x1C) += offset[0]; /* PS1-layout */
        *(u16 *)(slot + 0x20) += offset[2]; /* PS1-layout */
    }
}

/* Moves the X/Z position at +0x14/+0x18 of a retained 0x24-byte slot
 * from the pool selected by mask 0x80. */
void Pool_shift_short_position(u8 *slot, s16 *offset) {
    ((PoolShiftXZ *)slot)->x += offset[0];
    ((PoolShiftXZ *)slot)->z += offset[2];
}

s32 Table_lookup_entry(u8 *rec, u32 table, u8 *key);

/* One-call wrapper: calls Table_lookup_entry(rec, ENTRY_TABLE_STAGE, key). */
void Table_lookup_entry_stage(u8 *rec, u8 *key) {
    Table_lookup_entry(rec, ENTRY_TABLE_STAGE, key);
}

/* The entry lookup Table_lookup_entry over the table at ENTRY_TABLE_ALT (the wrapper st05's St05_init_landing_actor uses for a stage object whose byte +3 is 1). */
void Table_lookup_entry_alt(u8 *rec, u8 *key) {
    Table_lookup_entry(rec, ENTRY_TABLE_ALT, key);
}

/* The entry lookup Table_lookup_entry over the table at ENTRY_TABLE_SUPPORT (the wrapper the SUPPORT screen's weapon list uses, one call for each of its forty records). */
void Table_lookup_entry_support(void *rec, void *key) {
    Table_lookup_entry(rec, ENTRY_TABLE_SUPPORT, key);
}

/* Native equivalence test retained: src/pc/functest/Table_lookup_entry.c. */
void Memory_copy_words(s32 *src, s32 *dst, s32 count);

typedef struct {
    u8 cls;
    u8 b1;
    u8 b2;
    u8 pad3;
    u32 p4; /* PS1 addresses */
    u32 p8;
    u32 pC;
} EntryRec;
PS1_LAYOUT(EntryRec, 16);

/* Looks the record rec up in the table at the PS1 address `table` (a count word, then 16-byte entries): the entry whose class byte is
 * the class Pool_class_of_id gives for rec's byte +1 (0x60 becomes 0x10 when rec's byte +2 is 0x80 or more), whose byte +1 is rec's byte +2 and,
 * when key is not null, whose byte +2 is *key. A hit copies from the entry into rec: classes 0x20 and 0x40 copy 0x18 words from the entry's
 * +4 (+0x10) to rec +0xF8 and set rec +0x88 (the entry's +4), +0x90 (its +0xC), +0x9C (the word the entry's +8 points to) and +0xA0 (that
 * address + 4); 0x10 and 0x60 set +0x88; 0x80 and 0xE0 set +0x14; any other class only counts as found. Returns 1 for a hit; no hit
 * stores 0 to the trap address (the PS1 faults there) and returns 0. */
/* FAKEMATCH(addr-across-call): table += 4 survives Pool_class_of_id (M33, user 2026-11-10); fault address allowed by user 2026-11-30 FM8-R R3. */
s32 Table_lookup_entry(u8 *rec, u32 table, u8 *key) {
    s32 n = *PS1_P(u32, table);
    EntryRec *e;
    s32 cls;
    s32 i;

    table += 4;
    /* PS1-layout: rec's bytes +1 (kind) and +2 (sub-key), its words +0x14, +0x88, +0x90, +0x9C, +0xA0 and the 0x18 words at +0xF8 */
    cls = Pool_class_of_id(rec[1]);
    if (cls == 0x60 && rec[2] >= 0x80) {
        cls = 0x10;
    }
    for (e = PS1_P(EntryRec, table), i = 0; i < n; i++, e++) {
        if (cls != e->cls || rec[2] != e->b1 || (key != 0 && *key != e->b2)) {
            continue;
        }
        switch (cls) {
        case 0x20:
        case 0x40:
            /* e->p4 and e->p8 are reread: cached in locals they miss (42 and 14 lines, 444 -> 424 / 432 B; formlint) */
            Memory_copy_words(PS1_P(s32, e->p4 + 0x10), (s32 *)(rec + 0xF8), 0x18); /* PS1-layout */
            *(u32 *)(rec + 0x9C) = *PS1_P(u32, e->p8); /* PS1-layout */
            *(u32 *)(rec + 0xA0) = e->p8 + 4;
            *(u32 *)(rec + 0x88) = e->p4;
            *(u32 *)(rec + 0x90) = e->pC;
            break;
        case 0x10:
        case 0x60:
            *(u32 *)(rec + 0x88) = e->p4;
            break;
        case 0x80:
        case 0xE0:
            *(u32 *)(rec + 0x14) = e->p4;
            break;
        }
        return 1;
    }
    *(s32 *)MEMMAP_PTR(ENTRY_NOT_FOUND_TRAP) = 0;
    return 0;
}


void Contact_clear_carry_links(s32 object_addr);
void Pool_defer_class20_free(u8 *rec);
void Pool_defer_child_effect_free(u8 *rec);

/* Frees the live records of the actor pools whose pointer word (+0x88 in the four big pools, +0x14 in the two small ones) does not lie in the entry area
 * (above ENTRY_AREA_BELOW): the pools D_8009F108, Pool_class40_records, Pool_child_effect_records, Pool_class60_records and Pool_classE0_records first call Contact_clear_carry_links with the record's address, then
 * every one calls its pool's release function; the 64 records of Pool_class80_records (two banks of 32, the bank's in-use word Pool_class80_in_use[bank]) are only released.
 * Each in-use word is read once, before its loop. Equivalence test (kept from the FUNCTIONAL stage): src/pc/functest/Pool_free_below_entry_area.c. */
void Pool_free_below_entry_area(u8 *unused) { /* the asm takes no argument; st05 passes the player's record, which is ignored */
    u8 *rec;
    u8 *bank_rec; /* the 64-record pool's own pointer (sharing `rec` gives it another register: 49 differing lines) */
    u32 bits;
    s32 i;
    s32 j;

    rec = D_8009F108;
    bits = Pool_class20_in_use[0];
    for (i = 0; i < 0x10; i++, rec += 0x3C0) {
        if ((s32)(bits << i) < 0 && *(u32 *)(rec + 0x88) <= ENTRY_AREA_BELOW) { /* PS1-layout */
            Contact_clear_carry_links(PS1_A(rec));
            Pool_defer_class20_free(rec);
        }
    }
    rec = Pool_class40_records;
    bits = Pool_class40_in_use[0];
    for (i = 0; i < 4; i++, rec += 0x5A4) {
        if ((s32)(bits << i) < 0 && *(u32 *)(rec + 0x88) <= ENTRY_AREA_BELOW) { /* PS1-layout */
            Contact_clear_carry_links(PS1_A(rec));
            Pool_defer_class40_free(rec);
        }
    }
    rec = Pool_child_effect_records;
    bits = Pool_child_effect_in_use[0];
    for (i = 0; i < 0x10; i++, rec += 0x10C) {
        if ((s32)(bits << i) < 0 && *(u32 *)(rec + 0x88) <= ENTRY_AREA_BELOW) { /* PS1-layout */
            Contact_clear_carry_links(PS1_A(rec));
            Pool_defer_child_effect_free(rec);
        }
    }
    rec = Pool_class60_records;
    bits = Pool_class60_in_use[0];
    for (i = 0; i < 0x20; i++, rec += 0x10C) {
        if ((s32)(bits << i) < 0 && *(u32 *)(rec + 0x88) <= ENTRY_AREA_BELOW) { /* PS1-layout */
            Contact_clear_carry_links(PS1_A(rec));
            Pool_defer_class60_free(rec);
        }
    }
    bank_rec = Pool_class80_records;
    for (i = 0; i < 2; i++) {
        bits = Pool_class80_in_use[i];
        for (j = 0; j < 0x20; j++, bank_rec += 0x48) {
            if ((s32)(bits << j) < 0 && *(u32 *)(bank_rec + 0x14) <= ENTRY_AREA_BELOW) { /* PS1-layout */
                Pool_release_small_effect(bank_rec);
            }
        }
    }
    rec = Pool_classE0_records;
    bits = Pool_classE0_in_use[0];
    for (i = 0; i < 0x20; i++, rec += 0x50) {
        if ((s32)(bits << i) < 0 && *(u32 *)(rec + 0x14) <= ENTRY_AREA_BELOW) { /* PS1-layout */
            Contact_clear_carry_links(PS1_A(rec));
            Pool_defer_classE0_free(rec);
        }
    }
}

/* The pool class of an object id (a record's byte +1): id & 0x10 below 0x20, else id & 0xE0 with 0xA0
 * folded into 0x80. Nearobj_lookup_id switches on exactly these classes (0, 0x10, 0x20, 0x40, 0x60, 0x80,
 * 0xC0, 0xE0) to pick the pool and its stride; the contact, shadow and stage callers test them too. */
s32 Pool_class_of_id(u32 id) {
    s32 pool_class;

    if (id < 0x20) {
        pool_class = id & 0x10;
    } else {
        pool_class = id & 0xE0;
        if (pool_class == 0xA0) {
            pool_class = 0x80;
        }
    }
    return pool_class;
}

s32 *Offset_rotate_y(s32 *out, s32 yaw, s16 forward, s16 up, s16 side);

/* Moves the actor record by a rotated offset: Offset_rotate_y turns (forward, up, side) by the angle at +0x56 into a 4-word vector (the fourth
 * word is a pad it still writes); the first three are added to the fixed-point position at +0x1C; Math_round_fixed_to_s16 then refreshes the
 * 16-bit position at +0x14 from it. */
void Actor_move_by_heading(u8 *actor, s32 forward, s32 up, s32 side) {
    s32 offset[4]; /* a VECTOR: Offset_rotate_y writes all four words */

    Offset_rotate_y(offset, ((StgMove *)actor)->rot.y, forward, up, side);
    ((StgMotionArr *)actor)->fix.values[0] += offset[0];
    ((StgMotionArr *)actor)->fix.values[1] += offset[1];
    ((StgMotionArr *)actor)->fix.values[2] += offset[2];
    Math_round_fixed_to_s16(((StgMotionArr *)actor)->fix.values, ((StgMotionArr *)actor)->pos.values);
}

/* Scripted moves in st03 and st05 pass 0x50 or 0x200 along the player's heading.
 * Add the rotated offset to savedFix (+0x428) and derive savedPos (+0x438)
 * from the result. Player_step_input copies both back into the live pose
 * on scripted or cleared input when bit 0x10 of fBD requests the restore. */
void Player_move_saved_position(PL_WORK *player, s32 forward, s32 up, s32 side) {
    s32 offset[4]; /* a VECTOR: Offset_rotate_y writes all four words */

    Offset_rotate_y(offset, player->rot.y,  forward,  up,  side);
    player->savedFix.x += offset[0];
    player->savedFix.y += offset[1];
    player->savedFix.z += offset[2];
    Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
}

/* Rotate a local offset by heading and add it to the fixed-point
 * position. Refresh the 16-bit position from the updated coordinates. */
void Position_add_rotated_offset(s16 *pos, s32 *fixed_pos, s32 heading, s32 forward, s32 up, s32 side) {
    s32 offset[4]; /* A VECTOR: Offset_rotate_y writes all four words */

    Offset_rotate_y(offset, heading, (s16)forward, (s16)up, (s16)side);
    fixed_pos[0] += offset[0];
    fixed_pos[1] += offset[1];
    fixed_pos[2] += offset[2];
    Math_round_fixed_to_s16(fixed_pos, pos);
}

/* MATCHING (m7-swfix20) */
/* Turns a local offset by a heading about the Y axis and stores the result as a VECTOR (four words, the pad word included); returns `out`.
 * The offset is `side` (x), `up` (y) and `forward` (z, negated: forward is -z), each a halfword taken as 20.12 fixed point (shifted down
 * to 16.4 on the way in); `yaw` is the heading in 4096ths of a turn. A negative `forward` flips `forward` and `side` and adds half a turn
 * (0x800) to the heading first. The actor and player movement steps (Actor_move_by_heading and the overlays) call it and add the result to a
 * fixed-point position. */
s32 *Offset_rotate_y(s32 *out, s32 yaw, s16 forward, s16 up, s16 side) {
    VECTOR local, rotated;
    MATRIX turn;

    if (forward < 0) {
        forward = -forward;
        side = -side;
        yaw += 0x800;
    }
    /* PS1-layout: the identity, a word at a time */
    ((s32 *)&turn)[0] = 0x1000;
    ((s32 *)&turn)[1] = 0;
    ((s32 *)&turn)[2] = 0x1000;
    ((s32 *)&turn)[3] = 0;
    ((s32 *)&turn)[4] = 0x1000;
    ((s32 *)&turn)[5] = 0;
    ((s32 *)&turn)[6] = 0;
    ((s32 *)&turn)[7] = 0;
    RotMatrixY(yaw, &turn);
    local.vx = (s32)((u32)(s32)side << 16) >> 4;
    local.vy = (s32)((u32)(s32)up << 16) >> 4;
    local.vz = -((s32)((u32)(s32)forward << 16) >> 4);
    ApplyMatrixLV(&turn, &local, &rotated);
    *(VECTOR *)out = rotated;
    return out;
}

/* For each of the three words of fix, stores into the matching halfword of pos the word >> 16
 * (arithmetic) plus 1 if the word has mask 0x8000 set (a rounded high halfword). */
void Math_round_fixed_to_s16(s32 *fix, s16 *pos) {
    s32 v;

    v = fix[0];
    pos[0] = (v >> 16) + ((v >> 15) & 1);
    v = fix[1];
    pos[1] = (v >> 16) + ((v >> 15) & 1);
    v = fix[2];
    pos[2] = (v >> 16) + ((v >> 15) & 1);
}

/* Rotates a world point about a pivot using the matrix's rotation.
 * ApplyMatrixLV takes the 32-bit displacement from the pivot. Adding
 * the pivot back places the rotated point in world coordinates. */
void Math_rotate_point_about_pivot(MATRIX *rotation, VECTOR *point, VECTOR *pivot) {
    VECTOR relative;
    VECTOR rotated;

    relative.vx = point->vx - pivot->vx;
    relative.vy = point->vy - pivot->vy;
    relative.vz = point->vz - pivot->vz;
    ApplyMatrixLV(rotation, &relative, &rotated);
    point->vx = pivot->vx + rotated.vx;
    point->vy = pivot->vy + rotated.vy;
    point->vz = pivot->vz + rotated.vz;
}

/* The distance between the positions of two actor records: SquareRoot0 of the sum of the squared per-axis differences (kept as halfwords on the stack, as the asm does). */
s32 Actor_position_distance(Pos14 *a, Pos14 *b) {
    SVECTOR d;
    s32 dx, dy, dz;

    dx = d.vx = b->x - a->x;
    dy = d.vy = b->y - a->y;
    dz = d.vz = b->z - a->z;
    return SquareRoot0(dx * dx + dy * dy + dz * dz);
}

/* The distance in 3D between the points a and b (three halfwords each): SquareRoot0 of the sum of the squares of the differences. */
s32 Math_distance_3s16_rec(u8 *a, u8 *b) {
    SVECTOR d;

    d.vx = ((s16 *)b)[0] - ((s16 *)a)[0]; /* PS1-layout: the callers pass byte pointers into records and tables */
    d.vy = ((s16 *)b)[1] - ((s16 *)a)[1];
    d.vz = ((s16 *)b)[2] - ((s16 *)a)[2];
    return SquareRoot0(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz);
}

/* The distance in the horizontal plane (x and z, halfwords) between the points a and b: SquareRoot0 of the sum of the squares. */
s32 Math_horizontal_distance(s16 *a, s16 *b) {
    VECTOR d;
    s32 dx, dz;

    d.vx = b[0] - a[0];
    d.vz = b[2] - a[2];
    dx = d.vx;
    dz = d.vz;
    return SquareRoot0(dx * dx + dz * dz);
}

/* The squared distance in the horizontal plane (x and z) between the positions a and b: Math_horizontal_distance without the square root. */
s32 Math_horizontal_distance_squared(StgPos *a, StgPos *b) {
    VECTOR d;
    s32 dx, dz;

    d.vx = b->x - a->x;
    d.vz = b->z - a->z;
    dx = d.vx;
    dz = d.vz;
    return dx * dx + dz * dz;
}

void SetRotMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);
s32 RotTrans(SVECTOR *v0, VECTOR *v1, s32 *flag);

/* Rotate the target's offset into the stage object's local axes using its heading.
 * Store the rotated offset and return its component signs and relative magnitude tests.
 * Each halfword in scales controls one magnitude test, as in Actor_probe_player_direction. */
s32 Actor_probe_target_direction(u8 *object, u8 *target, s16 *scales, s32 *offset) {
    MATRIX rotation;
    SVECTOR delta;
    s32 flag;
    s32 direction_flags;
    s32 x;
    s32 dy;

    ((s32 *)&rotation)[1] = 0;
    ((s32 *)&rotation)[2] = 0x1000;
    ((s32 *)&rotation)[3] = 0;
    ((s32 *)&rotation)[4] = 0x1000;
    ((s32 *)&rotation)[5] = 0;
    ((s32 *)&rotation)[6] = 0;
    ((s32 *)&rotation)[7] = 0;
    delta.vx = *(u16 *)(target + 0xC4) - *(u16 *)(object + 0xC4); /* PS1-layout */
    dy = *(u16 *)(target + 0xC6) - *(u16 *)(object + 0xC6); /* PS1-layout */
    delta.vy = dy;
    delta.vz = *(u16 *)(target + 0xC8) - *(u16 *)(object + 0xC8); /* PS1-layout */
    ((s32 *)&rotation)[0] = 0x1000;
    RotMatrixY(0x800 - ((StgMove *)object)->rot.y, &rotation);
    SetRotMatrix(&rotation);
    SetTransMatrix(&rotation);
    RotTrans(&delta, (VECTOR *)offset, &flag);
    x = offset[0];
    direction_flags = (u32)x >> 31;
    if (offset[1] < 0) {
        direction_flags |= 4;
    }
    if (offset[2] < 0) {
        direction_flags |= 0x10;
    } else {
        s32 shift = 9 - scales[0];

        if (x >= 0 ? (s32)((u32)x << shift) < offset[2] : (s32)((u32)(-x) << shift) < offset[2]) {
            direction_flags |= 2;
        }
    }
    {
        s32 magnitude, shift = 9 - scales[1];

        if (offset[1] >= 0) {
            magnitude = (u32)offset[1] << shift;
        } else {
            magnitude = (u32)(-offset[1]) << shift;
        }
        if (offset[2] >= 0 ? magnitude < offset[2] : magnitude < -offset[2]) {
            direction_flags |= 8;
        }
    }
    {
        s32 magnitude, shift = 9 - scales[2];

        if (offset[2] >= 0) {
            magnitude = (u32)offset[2] << shift;
        } else {
            magnitude = (u32)(-offset[2]) << shift;
        }
        if (offset[0] >= 0 ? magnitude < offset[0] : magnitude < -offset[0]) {
            direction_flags |= 0x20;
        }
    }
    return direction_flags;
}

/* Probes from the actor toward the player using the actor's yaw
 * halfword at +0x56. The caller supplies the axis scales and receives
 * the rotated offset and the probe flags from Actor_probe_player_direction. */
s32 Actor_probe_player_from_heading(u8 *actor, u8 *player, SVECTOR *scales, VECTOR *offset) {
    return Actor_probe_player_direction(actor, player, scales, offset, ((StgMove *)actor)->rot.y);
}

/* Writes the player offset in the actor's view at 0x800 - yaw.
 * Bits 0, 2 and 4 report negative X, Y and Z. Bits 1, 3 and 5 compare
 * the magnitude of each axis, scaled by 9 minus its scale halfword,
 * against forward Z, absolute Z and absolute X, respectively.
 * The K&R definition narrows the word yaw argument in the callee. */
s32 Actor_probe_player_direction(actor, player, scales, offset, yaw)
u8 *actor;
u8 *player;
SVECTOR *scales;
VECTOR *offset;
s16 yaw;
{
    MATRIX view;
    SVECTOR relative;
    s32 transform_flags;
    s32 direction_flags;
    s32 x;
    s32 delta_y;

    ((s32 *)&view)[1] = 0;
    ((s32 *)&view)[2] = 0x1000;
    ((s32 *)&view)[3] = 0;
    ((s32 *)&view)[4] = 0x1000;
    ((s32 *)&view)[5] = 0;
    ((s32 *)&view)[6] = 0;
    ((s32 *)&view)[7] = 0;
    relative.vx = *(u16 *)(player + 0x14) - *(u16 *)(actor + 0x14);
    delta_y = *(u16 *)(player + 0x16) - *(u16 *)(actor + 0x16);
    ((s32 *)&view)[0] = 0x1000;
    relative.vy = delta_y;
    relative.vz = *(u16 *)(player + 0x18) - *(u16 *)(actor + 0x18);
    RotMatrixY(0x800 - yaw, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    RotTrans(&relative, offset, &transform_flags);
    x = offset->vx;
    direction_flags = (u32)x >> 31;
    if (offset->vy < 0) {
        direction_flags |= 4;
    }
    if (offset->vz < 0) {
        direction_flags |= 0x10;
    } else {
        s32 shift = 9 - scales->vx;

        if (x >= 0 ? (x << shift) < offset->vz : (-x << shift) < offset->vz) {
            direction_flags |= 2;
        }
    }
    {
        s32 scaled_magnitude, shift = 9 - scales->vy;

        if (offset->vy >= 0) {
            scaled_magnitude = offset->vy << shift;
        } else {
            scaled_magnitude = -offset->vy << shift;
        }
        if (offset->vz >= 0 ? scaled_magnitude < offset->vz : scaled_magnitude < -offset->vz) {
            direction_flags |= 8;
        }
    }
    {
        s32 scaled_magnitude, shift = 9 - scales->vz;

        if (offset->vz >= 0) {
            scaled_magnitude = offset->vz << shift;
        } else {
            scaled_magnitude = -offset->vz << shift;
        }
        if (offset->vx >= 0 ? scaled_magnitude < offset->vx : scaled_magnitude < -offset->vx) {
            direction_flags |= 0x20;
        }
    }
    return direction_flags;
}

/* Rotates the displacement from origin to point into the supplied view.
 * Mask 0x10 marks a point behind the origin. For a point ahead, 0x02
 * marks the horizontal window used to admit the chase. The X halfword
 * of limits controls the X scaling before comparison with local Z. */
s32 Math_test_horizontal_view(SVECTOR *a, SVECTOR *b, SVECTOR *c, s16 angle) {
    MATRIX m;
    SVECTOR d;
    VECTOR o;
    s32 flag;
    s32 r;
    s32 x;
    s32 sh;
    s32 depth;

    ((s32 *)&m)[1] = 0;
    ((s32 *)&m)[2] = 0x1000;
    ((s32 *)&m)[3] = 0;
    ((s32 *)&m)[4] = 0x1000;
    ((s32 *)&m)[5] = 0;
    ((s32 *)&m)[6] = 0;
    ((s32 *)&m)[7] = 0;
    d.vx = b->vx - a->vx;
    d.vy = b->vy - a->vy;
    d.vz = b->vz - a->vz;
    ((s32 *)&m)[0] = 0x1000;
    RotMatrixY(0x800 - angle, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTrans(&d, &o, &flag);
    r = 0;
    depth = o.vz;
    if (depth < 0) {
        r = 0x10;
    } else {
        sh = 9 - c->vx;
        x = o.vx;
        if (x >= 0 ? (s32)((u32)x << sh) < depth : (s32)((u32)(-x) << sh) < depth) {
            r |= 2;
        }
    }
    return r;
}

void Math_aim_at_target_with_lead(u8 *obj, PL_WORK *tgt, s32 speed, s32 cap, s32 lead);

/* Aims the record `obj` at the record `tgt` (the player's PL_WORK or a stage record; its halfword position copy at +0xC4): Math_aim_at_target_with_lead with the lead 0x100.
 * speed and cap are narrowed to halfwords here (the callers pass full words: the narrowing sits in the original's prologue). */
void Math_aim_at_target(u8 *obj, u8 *tgt, s32 speed_, s32 cap_) {
    /* Keep both halfword copies: widening speed or cap alone changes 4 linked lines and 52 B to 44 B each. */
    s16 speed = speed_;
    s16 cap = cap_;
    Math_aim_at_target_with_lead(obj, (PL_WORK *)tgt, speed, cap, 0x100);
}

void Math_compute_launch_velocity(s16 *origin, s16 *target_pos, s16 *velocity_out, s16 *steps_out, s32 speed, s32 cap, s32 lead);

/* Aim from the record position at +0x14 to the target position copy at +0xC4.
 * Store velocity at record +0x44 and step count at target +0xCA. Clear the
 * record's +0x4C and +0x50 halfwords and copy lead to +0x4E. */
void Math_aim_at_target_with_lead(u8 *obj, PL_WORK *tgt, s32 speed_, s32 cap_, s32 lead_) {
    StgEffectMotionRec *motion = (StgEffectMotionRec *)obj;
    s16 speed = speed_;
    /* Keep the halfword copies of the word arguments. Widening speed, cap
     * or lead alone changes 5, 3 or 7 linked lines and 120 B to 112 B each. */
    s16 cap = cap_;
    s16 lead = lead_;
    Math_compute_launch_velocity((s16 *)(obj + 0x14) /* PS1-layout */, (s16 *)((u8 *)tgt + 0xC4) /* PS1-layout */, (s16 *)(obj + 0x44) /* PS1-layout */, (s16 *)((u8 *)tgt + 0xCA) /* PS1-layout */, speed, cap, lead);
    motion->f50 = 0;
    motion->f4C = 0;
    motion->accel_y = lead;
}

/* Computes 8.8 launch velocity and a step count between two halfword positions for Math_aim_at_target_with_lead.
 * cap limits the horizontal distance in the vertical calculation, and lead reduces vertical
 * velocity in proportion to flight time. A zero distance or speed clears both outputs. The
 * original narrows the three word arguments to halfwords in the prologue. */
void Math_compute_launch_velocity(s16 *origin, s16 *target_pos, s16 *velocity_out, s16 *steps_out, s32 speed_, s32 cap_, s32 lead_) {
    /* Widening speed, cap or lead changes 36, 25 or 25 linked lines,
     * and reduces the 728 B body to 720, 720 or 724 B respectively. */
    s16 speed = speed_;
    s16 cap = cap_;
    s16 lead = lead_;
    VECTOR delta;    /* target position minus origin */
    VECTOR velocity;    /* the velocity, 8.8 fixed point */
    s32 distance;    /* 3D distance */
    s32 horizontal_distance;    /* horizontal distance, limited to cap */

    delta.vx = target_pos[0] - origin[0];
    delta.vy = target_pos[1] - origin[1];
    delta.vz = target_pos[2] - origin[2];
    distance = SquareRoot0(delta.vx * delta.vx + delta.vy * delta.vy + delta.vz * delta.vz);
    horizontal_distance = SquareRoot0(delta.vx * delta.vx + delta.vz * delta.vz);
    if (cap != 0 && !(horizontal_distance < cap)) {
        horizontal_distance = cap;
    }
    if (distance != 0 && speed != 0) {
        velocity.vx = (s32)((u32)(speed * delta.vx) << 8) / distance;
        if (horizontal_distance != 0) {
            velocity.vy = (speed * (s32)((u32)delta.vy << 8)) / horizontal_distance - (lead * (horizontal_distance >> 1)) / speed;
        } else {
            velocity.vy = speed * (s32)((u32)delta.vy << 8);
        }
        velocity.vz = (s32)((u32)(speed * delta.vz) << 8) / distance;
        velocity_out[0] = velocity.vx;
        velocity_out[1] = velocity.vy;
        velocity_out[2] = velocity.vz;
        *steps_out = distance / speed;
    } else {
        velocity_out[0] = 0;
        velocity_out[1] = 0;
        velocity_out[2] = 0;
        *steps_out = 0;
    }
}

s16 Math_compute_target_launch_pitch(u8 *source, u8 *target, s16 speed, s16 cap, s16 gravity);
s16 Math_compute_launch_pitch(s16 *from, s16 *to, s16 c, s16 d, s16 e); /* pitch between position triples `from` and `to` (halfwords x, y, z); inputs are read only */

/* Use gravity 0x100 for the launch pitch between two records. */
s16 Math_compute_target_launch_pitch_default(u8 *source, u8 *target, s16 speed, s16 cap) {
    return Math_compute_target_launch_pitch(source, target, speed, cap, 0x100);
}

/* Solve the launch pitch using the source position and the target's
 * aim position. The signed halfword triples start at +0x14 and +0xC4. */
s16 Math_compute_target_launch_pitch(u8 *source, u8 *target, s16 speed, s16 cap, s16 gravity) {
    return Math_compute_launch_pitch((s16 *)(source + 0x14) /* PS1-layout */, (s16 *)(target + 0xC4) /* PS1-layout */, speed, cap, gravity);
}

/* Equivalence test: src/pc/functest/Math_compute_launch_pitch.c (kept). */
/* Computes launch pitch for Math_compute_target_launch_pitch and stage aiming.
 * Uses the capped horizontal separation and an 8.8 vertical delta in the angle
 * calculation. Zero speed returns 0. With zero horizontal separation the pitch
 * is a quarter turn, with its sign selected by the vertical comparison. */
/* FAKEMATCH(frame-pad, edited body): frame_gap[2] pads sp+0x1C..0x27, covered only by the sibling Actor_action_aim_target in another file, actor_actions.c (refused 2026-11-07) */
s16 Math_compute_launch_pitch(s16 *from, s16 *to, s16 speed, s16 cap, s16 gravity) {
    s32 work[3];
    s32 frame_gap[2]; /* never used (the marker above names the device) */
    s32 distance, result;
    work[0] = to[0] - from[0];
    work[1] = to[1] - from[1];
    work[2] = to[2] - from[2];
    distance = SquareRoot0((s32)((u32)work[0] * (u32)work[0] + (u32)work[2] * (u32)work[2]));
    if (cap != 0 && distance >= cap) distance = cap;
    if (speed != 0) {
        if (distance != 0) {
            /* Low-word products, as in the asm; callers avoid its divide trap. */
            work[1] = (s32)((u32)work[1] << 8);
            work[1] = (s32)((u32)((s32)((u32)speed * (u32)work[1]) / distance) -
                         (u32)((s32)((u32)gravity * (u32)(distance >> 1)) / speed));
            result = 0x400 - ratan2(speed * 256, work[1]);
        } else {
            result = to[1] > from[1] ? 0x400 : -0x400;
        }
    } else {
        result = 0;
    }
    return result;
}

/* Aim an effect record at a point. Store the scaled 8.8 velocity and the number of steps.
 * A zero distance clears both outputs. A nonzero distance requires a nonzero speed.
 * The three other movement halfwords are cleared in either case. */
void Effect_set_velocity_toward_point(u8 *effect, StgPos *target, s32 speed) {
    StgEffectMotionRec *motion = (StgEffectMotionRec *)effect;
    VECTOR delta;
    VECTOR velocity;
    s32 distance;

    delta.vx = target->x - motion->pos.x;
    delta.vy = target->y - motion->pos.y;
    delta.vz = target->z - motion->pos.z;
    distance = SquareRoot0(delta.vx * delta.vx + delta.vy * delta.vy + delta.vz * delta.vz); /* Caching x/y/z alone changes 14/17/15 lines, 484 B to 488/492/492 B. */
    if (distance != 0) {
        velocity.vx = (s32)((u32)((s16)speed * delta.vx) << 8) / distance;
        velocity.vy = (s32)((u32)((s16)speed * delta.vy) << 8) / distance;
        velocity.vz = (s32)((u32)((s16)speed * delta.vz) << 8) / distance;
        motion->vel_x = velocity.vx;
        motion->vel_y = velocity.vy;
        motion->vel_z = velocity.vz;
        motion->f4A = distance / (s16)speed;
    } else {
        motion->vel_x = 0;
        motion->vel_y = 0;
        motion->vel_z = 0;
        motion->f4A = 0;
    }
    motion->f4C = 0;
    motion->accel_y = 0;
    motion->f50 = 0;
}

/* The bearing from the position `a` to `b`, each a VECTOR of 16.16 words (x +0, z +8), 0..0xFFF: Bearing_between_svec's twin on words (catan of dx / (dz >> 12), +0x800; the dz == 0 case
 * is 0xC00 for dx >= 0, else 0x400). */
s32 Bearing_between_vec(VECTOR *a, VECTOR *b) {
    s32 dz = (b->vz - a->vz) >> 12;
    s32 dx = b->vx - a->vx;
    s32 result;

    if (dz > 0) {
        result = catan(dx / dz) + 0x800;
    } else if (dz < 0) {
        result = (0x1000 - catan(-dx / dz)) & 0xFFF;
    } else {
        result = (dx >= 0) ? 0xC00 : 0x400;
    }
    return result;
}

/* From the differences of a and b (dz = (vz difference) << 4, dx = (vx difference) << 16): dz > 0
 * returns catan(dx / dz) + 0x800; dz < 0 returns (0x1000 - catan(-dx / dz)) & 0xFFF; dz == 0
 * returns 0xC00 if dx >= 0, else 0x400. */
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b) {
    s32 dz = (s32)((u32)(b->vz - a->vz) << 4);
    s32 dx = (s32)((u32)(b->vx - a->vx) << 16);
    s32 result;

    if (dz > 0) {
        result = catan(dx / dz) + 0x800;
    } else if (dz < 0) {
        result = (0x1000 - catan((s32)(0u - (u32)dx) / dz)) & 0xFFF;
    } else {
        result = (dx >= 0) ? 0xC00 : 0x400;
    }
    return result;
}

/* Returns the XZ bearing from origin to target plus half a turn.
 * The actor lock-on update masks the result to its 12-bit heading. */
s32 Math_bearing_between_positions(void *origin, void *target) {
    SVECTOR *from = origin;
    SVECTOR *to = target;

    return ratan2(to->vx - from->vx, to->vz - from->vz) + 0x800;
}

/* The elevation from `a` to `b`: (0x1000 - ratan2(horizontal distance, dy)) & 0xFFF, the distance SquareRoot0(dx * dx + dz * dz). */
s32 Math_pitch_between_positions(void *a, void *b) {
    SVECTOR *from = a;
    SVECTOR *to = b;
    s32 dist = SquareRoot0((to->vx - from->vx) * (to->vx - from->vx) + (to->vz - from->vz) * (to->vz - from->vz));

    return (0x1000 - ratan2(dist, to->vy - from->vy)) & 0xFFF;
}

/* The part of the record Model_init_joint_record fills (`dst`): a position (x, y, z halfwords at +0x14, copied at +0xAC and as 16.16 words at +0x1C), two 16-byte table rows, a word from the owner's
 * +0x88 record, a colour word and the owner pointer. */
typedef struct { u32 w[4]; } Row16x4;
typedef struct {
    u8 pad0[0xB];
    u8 f0B;
    u8 padC[8];
    s16 x, y, z; /* 0x14 */
    u8 pad1A[2];
    s32 sx, sy, sz; /* 0x1C */
    u8 pad28[0x88 - 0x28];
    u32 f88;
    Row16x4 a, b; /* 0x8C, 0x9C */
    s16 x2, y2, z2; /* 0xAC */
    u8 padB2[2];
    u32 fB4;
    u32 objB8; /* a PS1 address */
} Dst31324;
PS1_LAYOUT(Dst31324, 0xBC);
typedef struct { s16 x, y, z, pad; } Pos8;
typedef struct { Row16x4 a, b; } Row32;
/* The part of the owner record Model_init_joint_record reads: the byte at +0xF9 + 4 * i (set to -1 here), 8-byte positions from +0x180 and 32-byte rows from +0x240. */
typedef struct {
    u8 pad0[0x88];
    u32 p88; /* a PS1 address */
    u8 pad8C[0xF9 - 0x8C];
    s8 fl[0x180 - 0xF9];
    Pos8 pos[8]; /* 0x180 */
} Obj31324;
PS1_LAYOUT(Obj31324, 0x1C0);
/* Initializes a destination record from one joint of a model owner.
 * Copies the joint matrix and position, including a 16.16 position copy.
 * Points at model row joint + 1 and takes the owner's joint byte, leaving -1.
 * The consumer of the destination record is unknown. */
void Model_init_joint_record(Obj31324 *owner, Dst31324 *destination, s16 joint) {
    destination->a = ((Row32 *)((u8 *)owner + joint * 32 + 0x240))->a; /* PS1-layout: the rows start at +0x240; a local row pointer costs the order of the index add (1 line) */
    destination->b = ((Row32 *)((u8 *)owner + joint * 32 + 0x240))->b;
    destination->f88 = *(u32 *)(PS1_P(u8, owner->p88) + 0x70) + (joint + 1) * 20;
    destination->fB4 = 0x808080;
    destination->objB8 = PS1_A(owner);
    destination->x2 = destination->x = owner->pos[joint].x;
    destination->y2 = destination->y = owner->pos[joint].y;
    destination->z2 = destination->z = owner->pos[joint].z;
    destination->sx = (u32)(s32)destination->x << 16;
    destination->sy = (u32)(s32)destination->y << 16;
    destination->sz = (u32)(s32)destination->z << 16;
    owner = (Obj31324 *)((u8 *)owner + joint * 4);
    destination->f0B = owner->fl[0];
    owner->fl[0] = -1;
}
