#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
#include "stgspawn.h"
#include "gamehelpers.h"
#include "cdqueue.h"
#include "scene.h"
#include "plwork.h"

extern u8 D_800C356E[], D_800C356F[]; /* the request bytes (include/stgreq_ids.h declares them as u8 scalars): unsized here, a scalar goes gp-relative under -G32 and the bytes lie out of the gp window */

/* Prefix of an actor record that the state handlers below touch (PS1-layout): a word at +0x10 that is zero while the handler may change the
 * state (func_8006849C tests the word at +0xC instead), the addresses of four sub-records at +0x24, +0x28, +0x2C, +0x30, and a word at +0x64 and one at +0xA4. */
typedef struct {
    u8 pad0[0xC];
    s32 word0C;
    s32 busy;
    u8 pad14[0x24 - 0x14];
    u32 sub24, sub28, sub2C, sub30;
    u8 pad34[0x64 - 0x34];
    s32 word64;
    u32 w68;
    s32 w6C, w70, w74;
    u8 pad78[0xA4 - 0x78];
    u32 wordA4;
} StateRec;
PS1_LAYOUT(StateRec, 0xA8);

/* Prefix of a sub-record: a byte at +0, state bytes at +9, +0xA and +0xD, words at +0x1C, +0x20 and +0x24, a halfword at +0x56 and, up to +0x21E,
 * the bytes and 15-bit colour halfwords that func_80068388 sets (PS1-layout). */
typedef struct {
    u8 b0;
    u8 pad1[8];
    u8 b9, bA;
    u8 padB[0xD - 0xB];
    u8 bD;
    u8 padE[0x1C - 0xE];
    u32 w1C;
    u32 w20;
    u32 w24;
    u8 pad28[0x56 - 0x28];
    s16 h56;
    u8 pad58[0x10B - 0x58];
    s8 b10B;
    u8 pad10C[0x117 - 0x10C];
    s8 b117;
    u8 pad118[0x143 - 0x118];
    s8 b143;
    u8 pad144[0x147 - 0x144];
    s8 b147;
    u8 pad148[0x14B - 0x148];
    s8 b14B;
    u8 pad14C[0x14F - 0x14C];
    s8 b14F;
    u8 pad150[0x18E - 0x150];
    s16 h18E;
    u8 pad190[0x19E - 0x190];
    s16 h19E;
    u8 pad1A0[0x1A6 - 0x1A0];
    s16 h1A6;
    u8 pad1A8[0x1B6 - 0x1A8];
    s16 h1B6;
    u8 pad1B8[0x1BE - 0x1B8];
    s16 h1BE;
    u8 pad1C0[0x1FE - 0x1C0];
    s16 h1FE;
    u8 pad200[0x206 - 0x200];
    s16 h206;
    u8 pad208[0x20E - 0x208];
    s16 h20E;
    u8 pad210[0x216 - 0x210];
    s16 h216;
    u8 pad218[0x21E - 0x218];
    s16 h21E;
} StateSub;
PS1_LAYOUT(StateSub, 0x220);

extern s16 D_800C3560[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s16 D_800C3562[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s16 D_800C3564[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s16 D_800C356A[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s8 D_800C356C[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s8 D_800C356D[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u8 D_800C3570[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u8 D_800C3571[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Clears the request block at D_800C3560..D_800C3571 and selects the Flutter takeoff stage
 * with the supplied entry index. The script selects entries 0, 1 and 2. */
void Scene_set_takeoff_request(s8 entry_index) {
    D_800C356C[0] = -1;
    D_800C356E[0] = 0x18;
    D_800C356F[0] = entry_index;
    D_800C3560[0] = 0;
    D_800C3562[0] = 0;
    D_800C3564[0] = 0;
    D_800C356A[0] = 0;
    D_800C356D[0] = 0;
    D_800C3571[0] = 0xFF;
    D_800C3570[0] = 0xFF;
}

extern u32 D_80098934[]; /* address of the current display buffer */
typedef struct {
    u8 pad0[0x74];
    P_TAG ot1; /* 0x74: the second ordering-table entry of the buffer's eight-entry table */
} EnvDB;
PS1_LAYOUT(EnvDB, 0x78);

/* Draws a semi-transparent flat rectangle over the whole screen (x 0, y 0, 0x140 x 0xF0; colour red, green, blue; draw mode from `tpage`): a TILE in the next 0x28 bytes of the primitive
 * buffer (the scratchpad cursor at +0x70) and, behind it in the buffer, the DR_MODE that sets the texture page; both linked into the second ordering-table entry of the current display buffer. */
void Scene_draw_color_overlay(u8 red, u8 green, u8 blue, u32 tpage) {
    u32 *prim_cursor = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    TILE *tile = PS1_P(TILE, *prim_cursor);
    DR_MODE *mode;
    EnvDB *disp_buf;

    setlen(tile, 3);
    setcode(tile, 0x60);
    tile->w = 0x140;
    tile->g0 = green;
    tile->y0 = 0;
    tile->x0 = 0;
    tile->h = 0xF0;
    tile->r0 = red;
    tile->b0 = blue;
    setSemiTrans(tile, 1);
    mode = PS1_P(DR_MODE, *prim_cursor + 0x28);
    *prim_cursor = PS1_A(mode);
    SetDrawMode(mode, 0, 0, ((tpage & 0xFFFF) << 5) | 0xF, NULL);
    *prim_cursor += 0x28;
    disp_buf = PS1_P(EnvDB, D_80098934[0]);
    addPrim(&disp_buf->ot1, tile);
    addPrim(&disp_buf->ot1, mode);
}

/* In the first frame of script row 0, resets actor slot 0 to phase 0, sets flag mask 0x02 and selects request entry 0. */
void Scene_prepare_takeoff_entry_0(StateRec *rec) {
    StateSub *actor;

    if (rec->busy == 0) {
        actor = PS1_P(StateSub, rec->sub24);
        actor->b9 = 0;
        actor->bA = 0;
        actor->b0 |= 2;
        Scene_set_takeoff_request(0);
    }
}

/* In the first frame of script row 1, selects request entry 1 and the starting phases
 * for actor slots 1 and 2. Clears flag mask 0x02 on actor 0 and sets it on the other three. */
void Scene_prepare_takeoff_entry_1(StateRec *rec) {
    StateSub *animated_sub;
    StateSub *flag_only_sub; /* codegen: a second pointer for the actor records that only get their flag bit changed; with `animated_sub` for all of them the registers swap (6 differing lines) */

    if (rec->busy == 0) {
        Scene_set_takeoff_request(1);
        flag_only_sub = PS1_P(StateSub, rec->sub24);
        flag_only_sub->b0 &= ~2;
        animated_sub = PS1_P(StateSub, rec->sub28);
        animated_sub->b9 = 0xB;
        animated_sub->w1C = 0xFE480000;
        animated_sub->bA = 0;
        animated_sub->w24 = 0xFE700000;
        animated_sub->b0 |= 2;
        animated_sub = PS1_P(StateSub, rec->sub2C);
        animated_sub->b9 = 0;
        animated_sub->bA = 0;
        animated_sub->b0 |= 2;
        flag_only_sub = PS1_P(StateSub, rec->sub30);
        flag_only_sub->b0 |= 2;
    }
}

/* In the first frame of script row 2, puts actor slot 2 in phase 1 and starts its next step at zero.
 * Sets flag mask 0x02 and seeds its word at +0x1C and halfword at +0x56. */
void func_80068344(StateRec *rec) {
    StateSub *actor;

    if (rec->busy == 0) {
        actor = PS1_P(StateSub, rec->sub2C);
        actor->b9 = 1;
        actor->h56 = 0x800;
        actor->b0 |= 2;
        actor->bA = 0;
        actor->w1C = 0xFEA20000;
    }
}

/* Steps the record's sub-record at +0x28 through five states keyed on the word at +0x10 (a counter that the idle handlers test for 0; here 0, 0x3E, 0x52, 0x79, 0xD2): the first sets state 1 with
 * words at +0x1C and +0x24; 0x3E and 0x79 set states 2 and 3; 0x52 changes the word at +0x24 and two bytes; 0xD2 sets state 4 and fills the colour halfwords.
 * The takeoff scene script uses this handler through the table at Scene_takeoff_handler_rows. */
void func_80068388(StateRec *rec) {
    StateSub *animated_sub;

    /* rec->busy and rec->sub28 are reread at each test on purpose: a local caching either gives 14 differing lines (276 -> 260 B for busy, 276 -> 268 B for sub28). */
    if (rec->busy == 0) {
        animated_sub = PS1_P(StateSub, rec->sub28);
        animated_sub->b9 = 1;
        animated_sub->w1C = 0xFE5C0000;
        animated_sub->w24 = 0xFF380000;
        animated_sub->b0 |= 2;
        animated_sub->bA = 0;
        animated_sub->h56 = 0xC00;
    }
    if (rec->busy == 0x3E) {
        animated_sub = PS1_P(StateSub, rec->sub28);
        animated_sub->b9 = 2;
        animated_sub->bA = 0;
    }
    if (rec->busy == 0x52) {
        animated_sub = PS1_P(StateSub, rec->sub28);
        animated_sub->w24 = 0xFF420000;
        animated_sub->b14B = -1;
        animated_sub->b14F = -1;
    }
    if (rec->busy == 0x79) {
        animated_sub = PS1_P(StateSub, rec->sub28);
        animated_sub->b9 = 3;
        animated_sub->bA = 0;
    }
    if (rec->busy == 0xD2) {
        animated_sub = PS1_P(StateSub, rec->sub28);
        animated_sub->b9 = 4;
        animated_sub->bA = 0;
        animated_sub->h18E = 0x2108;
        animated_sub->h19E = 0x2D6B;
        animated_sub->h1A6 = 0x2108;
        animated_sub->h1B6 = 0x2D6B;
        animated_sub->h1BE = 0x2108;
        animated_sub->h1FE = 0x2108;
        animated_sub->h206 = 0x2108;
        animated_sub->h20E = 0x2108;
        animated_sub->h216 = 0x2108;
        animated_sub->h21E = 0x2108;
        animated_sub->b10B = -1;
        animated_sub->b117 = -1;
        animated_sub->b143 = 0;
        animated_sub->b147 = 0;
    }
}

/* In script row 4, selects request entry 2 while word0C is zero and clears flag mask 0x02 on actor slots 1 and 2.
 * The mask uses the same signed temporary as func_8006890C. */
void func_8006849C(StateRec *rec) {
    StateSub *sub;

    if (rec->word0C == 0) {
        Scene_set_takeoff_request(2);
        sub = PS1_P(StateSub, rec->sub28);
        { s32 f = sub->b0; sub->b0 = f & ~2; }
        sub = PS1_P(StateSub, rec->sub2C);
        { s32 f = sub->b0; sub->b0 = f & ~2; }
    }
}

/* Steps the RGB555 color of one joint during the scene's color ramp. The halfwords start at +0x186 and have an 8-byte stride (PS1-layout).
 * Adds the RGB555 step 0x421 until the packed color reaches 0x4210. */
void Scene_step_joint_color(u8 *actor, s32 joint_index) {
    s16 *joint_color = (s16 *)(actor + joint_index * 8 + 0x186);
    s16 color = *joint_color; /* codegen: keep the field's signed halfword type for the initial comparison (s32 differs by 7 lines) */
    s16 next_color; /* codegen: compare the narrowed result to the target after the add (s32 differs by 9 lines) */

    if (color != 0x4210) {
        next_color = color + 0x421;
        *joint_color = next_color;
        if (next_color == 0x4210) {
            *joint_color = 0x4210;
        }
    }
}

/* A per-frame state handler keyed on the word at +0x10 (the frame counter of the state; `busy` elsewhere because 0 is its idle value). At 0: calls Scene_set_takeoff_request(1), gives the sub-record at +0x28
 * state 5 (state byte +0xA, the bytes +0x10B and +0x117 cleared, +0x143 and +0x147 = -1, words at +0x1C = 0xFE590000 and +0x24 = 0xFF3D0000, flag bit 1 set), sets the flag bit 1 of the one at +0x2C and
 * the record's words +0x64 = 1, +0x74 = 2, +0x68, +0x6C, +0x70 = 0. From 0xE through 0x14: steps the counters of ten entries of the sub-record at +0x28 (Scene_step_joint_color). At 0x39 and 0x57: its byte +0xD
 * is 1 and 0. From 0x5A through 0x78: the three words +0x68, +0x6C, +0x70 grow by 9 a frame and all three become 0xFF once the first reaches it. */
void Scene_step_color_ramp(StateRec *rec) {
    StateSub *scene_sub;

    if (rec->busy == 0) {
        Scene_set_takeoff_request(1);
        scene_sub = PS1_P(StateSub, rec->sub28);
        scene_sub->b9 = 5;
        scene_sub->w1C = 0xFE590000;
        scene_sub->w24 = 0xFF3D0000;
        scene_sub->bA = 0;
        scene_sub->b10B = 0;
        scene_sub->b117 = 0;
        scene_sub->b143 = -1;
        scene_sub->b147 = -1;
        scene_sub->b0 |= 2;
        scene_sub = PS1_P(StateSub, rec->sub2C);
        scene_sub->b0 |= 2;
        rec->word64 = 1;
        rec->w74 = 2;
        rec->w70 = 0;
        rec->w6C = 0;
        rec->w68 = 0;
    }
    if ((u32)(rec->busy - 0xE) < 7) {
        scene_sub = PS1_P(StateSub, rec->sub28);
        Scene_step_joint_color((u8 *)scene_sub, 1);
        Scene_step_joint_color((u8 *)scene_sub, 3);
        Scene_step_joint_color((u8 *)scene_sub, 6);
        Scene_step_joint_color((u8 *)scene_sub, 7);
        Scene_step_joint_color((u8 *)scene_sub, 4);
        Scene_step_joint_color((u8 *)scene_sub, 0xF);
        Scene_step_joint_color((u8 *)scene_sub, 0x10);
        Scene_step_joint_color((u8 *)scene_sub, 0x11);
        Scene_step_joint_color((u8 *)scene_sub, 0x12);
        Scene_step_joint_color((u8 *)scene_sub, 0x13);
    }
    if (rec->busy == 0x39) {
        scene_sub = PS1_P(StateSub, rec->sub28);
        scene_sub->bD = 1;
    }
    if (rec->busy == 0x57) {
        scene_sub = PS1_P(StateSub, rec->sub28);
        scene_sub->bD = 0;
    }
    if ((u32)(rec->busy - 0x5A) < 0x1F) {
        rec->w68 += 9;
        rec->w6C += 9;
        rec->w70 += 9;
        if (rec->w68 >= 0xFF) {
            rec->w70 = 0xFF;
            rec->w6C = 0xFF;
            rec->w68 = 0xFF;
        }
    }
}

/* In the first frame of script row 6, sets actor slot 2 to phase 1 and clears the scene word at +0x64.
 * Sets actor slot 3's byte at +0xE to -0x80. */
void func_80068728(StateRec *rec) {
    StateSub *actor;

    if (rec->busy == 0) {
        actor = PS1_P(StateSub, rec->sub2C);
        actor->b9 = 1;
        actor->bA = 0;
        rec->word64 = 0;
        *(s8 *)(PS1_P(u8, rec->sub30) + 0xE) = -0x80;
    }
}

/* Takeoff row 7 initializes slots 2 and 1 to phases 2 and 0xC and sets their positions.
 * At tick 0x11 it returns slot 2 to phase 0 and clears its step and halfword +0x56. */
void func_80068760(StateRec *rec) {
    StateSub *actor;

    /* Keep both rereads. Caching busy changes 6 lines (120 to 116 B), and caching sub2C changes 7 (120 to 108 B). */
    if (rec->busy == 0) {
        actor = PS1_P(StateSub, rec->sub2C);
        actor->b9 = 2;
        actor->w1C = 0xFECC0000;
        actor->bA = 0;
        actor->w24 = 0xFE840000;
        actor = PS1_P(StateSub, rec->sub28);
        actor->b9 = 0xC;
        actor->bA = 0;
        actor->w1C = 0xFE5C0000;
        actor->h56 = 0;
    }
    if (rec->busy == 0x11) {
        actor = PS1_P(StateSub, rec->sub2C);
        actor->b9 = 0;
        actor->bA = 0;
        actor->h56 = 0;
    }
}

/* Takeoff row 8 starts actor slot 1 in phase 6 at the stored position.
 * At tick 0x3C it clears that actor's byte +0xD, and at 0x66 it switches slot 2 to phase 3 with halfword +0x56 set to 0x800. */
void func_800687D8(StateRec *rec) {
    StateSub *actor;

    /* Keep both rereads. Caching busy changes 9 lines, and caching sub28 changes 7 (132 to 120 B in either case). */
    if (rec->busy == 0) {
        actor = PS1_P(StateSub, rec->sub28);
        actor->b9 = 6;
        actor->bD = 1;
        actor->bA = 0;
        actor->w1C = 0xFF380000;
        actor->w24 = 0xFF380000;
        actor->h56 = 0;
    }
    if (rec->busy == 0x3C) {
        actor = PS1_P(StateSub, rec->sub28);
        actor->bD = 0;
    }
    if (rec->busy == 0x66) {
        actor = PS1_P(StateSub, rec->sub2C);
        actor->b9 = 3;
        actor->bA = 0;
        actor->h56 = 0x800;
    }
}

/* Sets the sub-record at +0x2C to state 4 with its halfword at +0x56 = 0x800, while the record is idle. */
void func_8006885C(StateRec *rec) {
    StateSub *sub;

    if (rec->busy == 0) {
        sub = PS1_P(StateSub, rec->sub2C);
        sub->b9 = 4;
        sub->bA = 0;
        sub->h56 = 0x800;
    }
}

extern void func_80101D94(void); /* stage-18 overlay (src/ovl/st18/text.c) */

/* When the record's state word (+0x10, `busy`) is 0xA, calls the stage-18 overlay's func_80101D94, which takes a pool slot and sets it up as kind 1. The PC build reaches the overlay through a hook. */
void func_8006888C(StateRec *rec) {
    if (rec->busy == 0xA) {
#ifdef VERSION_PC
        PC_HOOK(st18_pool_slot_make);
#else
        func_80101D94();
#endif
    }
}

/* Sets the sub-record at +0x2C to state 5, while the record is idle. */
void func_800688BC(StateRec *rec) {
    StateSub *sub;

    if (rec->busy == 0) {
        sub = PS1_P(StateSub, rec->sub2C);
        sub->b9 = 5;
        sub->bA = 0;
    }
}

/* Sets the sub-record at +0x28 to state 7, while the record is idle. */
void func_800688E4(StateRec *rec) {
    StateSub *sub;

    if (rec->busy == 0) {
        sub = PS1_P(StateSub, rec->sub28);
        sub->b9 = 7;
        sub->bA = 0;
    }
}

/* While the record is idle: calls Scene_set_takeoff_request(0), puts the sub-record at +0x24 in state 1 (step 0) with its flag bit 1 set, and clears the flag bit 1 of the
 * sub-records at +0x28 and +0x2C. The flag byte is cleared through an `s32` temporary: `&= ~2` on the byte itself folds to `andi 0xFD` where the original
 * keeps the constant -3 in a register for both clears; the first sub-record has a pointer of its own (one `sub` for all three gives the wrong registers). */
void func_8006890C(StateRec *rec) {
    StateSub *sub;
    StateSub *first;

    if (rec->busy == 0) {
        Scene_set_takeoff_request(0);
        first = PS1_P(StateSub, rec->sub24);
        first->b9 = 1;
        first->bA = 0;
        first->b0 |= 2;
        sub = PS1_P(StateSub, rec->sub28);
        { s32 f = sub->b0; sub->b0 = f & ~2; }
        sub = PS1_P(StateSub, rec->sub2C);
        { s32 f = sub->b0; sub->b0 = f & ~2; }
    }
}

/* On entry to takeoff row 0xE, selects request entry 1 and enables drawing for actor slots 1 and 2 only.
 * Starts slot 2 at phase 6, step 0. Slot 0 has its own register, so its mask update uses the address directly. */
void func_80068998(StateRec *rec) {
    StateSub *actor;

    if (rec->busy == 0) {
        Scene_set_takeoff_request(1);
        PS1_P(StateSub, rec->sub24)->b0 &= ~2;
        actor = PS1_P(StateSub, rec->sub28);
        actor->b0 |= 2;
        actor = PS1_P(StateSub, rec->sub2C);
        actor->b9 = 6;
        actor->bA = 0;
        actor->b0 |= 2;
    }
}

/* Same as func_8006890C. */
void func_80068A24(StateRec *rec) {
    StateSub *sub;
    StateSub *first;

    if (rec->busy == 0) {
        Scene_set_takeoff_request(0);
        first = PS1_P(StateSub, rec->sub24);
        first->b9 = 1;
        first->bA = 0;
        first->b0 |= 2;
        sub = PS1_P(StateSub, rec->sub28);
        { s32 f = sub->b0; sub->b0 = f & ~2; }
        sub = PS1_P(StateSub, rec->sub2C);
        { s32 f = sub->b0; sub->b0 = f & ~2; }
    }
}

/* On entry to takeoff row 0x10, selects request entry 1 and clears the two low flags on actor slot 0.
 * Starts slot 1 at phase 8, step 0, and sets the visibility mask on slots 1 and 2. Slot 0 has its own register, so its mask update uses the address directly. */
void func_80068AB0(StateRec *rec) {
    StateSub *actor;

    if (rec->busy == 0) {
        Scene_set_takeoff_request(1);
        PS1_P(StateSub, rec->sub24)->b0 &= ~3;
        actor = PS1_P(StateSub, rec->sub28);
        actor->b9 = 8;
        actor->bA = 0;
        actor->b0 |= 2;
        actor = PS1_P(StateSub, rec->sub2C);
        actor->b0 |= 2;
    }
}

/* On entry to takeoff row 0x11, selects request entry 0 and sets both low flags on actor slot 0.
 * Clears the visibility mask on slots 1 and 2 through a word temporary so the compiler keeps the mask in a register, as in row 0xD. */
void func_80068B3C(StateRec *rec) {
    StateSub *actor;

    if (rec->busy == 0) {
        Scene_set_takeoff_request(0);
        PS1_P(StateSub, rec->sub24)->b0 |= 3;
        actor = PS1_P(StateSub, rec->sub28);
        { s32 flags = actor->b0; actor->b0 = flags & ~2; }
        actor = PS1_P(StateSub, rec->sub2C);
        { s32 flags = actor->b0; actor->b0 = flags & ~2; }
    }
}

/* Sets the state byte +0xA of the sub-record at +0x24 to 2, while the record is idle. */
void func_80068BC0(StateRec *rec) {
    if (rec->busy == 0) {
        PS1_P(StateSub, rec->sub24)->bA = 2;
    }
}

/* Two steps keyed on the word at +0x10: at 0 it calls Scene_set_takeoff_request(1), clears the flag bit 1 of the sub-record at +0x24, gives the sub-record at +0x28 state 9 (words +0x1C = 0xFF1F0000, +0x20 = 0xFFFB0000,
 * +0x24 = 0xFE700000, state byte +0xA cleared, halfword +0x56 = 0x400, flag bit 1 set) and sets the flag bit 1 of the one at +0x2C; at 0x32 the sub-record at +0x28 goes to state 0xA (flag bit 1 set).
 * The takeoff scene script uses this handler through the table at Scene_takeoff_handler_rows. */
void func_80068BE4(StateRec *rec) {
    StateSub *scene_sub;
    StateSub *flagged; /* codegen: a second pointer for the +0x24 sub-record, which only gets its flag bit cleared; with `scene_sub` the registers swap (3 differing lines) */

    if (rec->busy == 0) {
        Scene_set_takeoff_request(1);
        flagged = PS1_P(StateSub, rec->sub24);
        flagged->b0 &= ~2;
        scene_sub = PS1_P(StateSub, rec->sub28);
        scene_sub->b9 = 9;
        scene_sub->w1C = 0xFF1F0000;
        scene_sub->w20 = 0xFFFB0000;
        scene_sub->w24 = 0xFE700000;
        scene_sub->bA = 0;
        scene_sub->h56 = 0x400;
        scene_sub->b0 |= 2;
        scene_sub = PS1_P(StateSub, rec->sub2C);
        scene_sub->b0 |= 2;
    }
    if (rec->busy == 0x32) {
        scene_sub = PS1_P(StateSub, rec->sub28); /* read again: a local cached across both steps differs by 14 lines */
        scene_sub->b9 = 0xA;
        scene_sub->bA = 0;
        scene_sub->b0 |= 2;
    }
}

/* Sets the sub-record at +0x2C to state 7, while the record is idle. */
void func_80068CB8(StateRec *rec) {
    StateSub *sub;

    if (rec->busy == 0) {
        sub = PS1_P(StateSub, rec->sub2C);
        sub->b9 = 7;
        sub->bA = 0;
    }
}

extern u8 Scene_takeoff_spawn_records[]; /* four 0x14-byte spawn records; incomplete array preserves absolute addressing */
extern u8 Scene_takeoff_camera_commands[];
extern u8 Scene_takeoff_handler_rows[];
extern u32 D_800BC7F0[]; /* one word, the address of a word that is -1 while the script is stopped; extent unknown, an incomplete array preserves absolute addressing */
void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2);

/* Initializes the camera and its command cursor for the takeoff. Places the first handler row in the scene record,
 * spawns its four objects and clears the color overlay enable word at +0x64. */
void Scene_start_takeoff_script(StateRec *rec) {
    func_8001E6C0(0, 0, 0);
    D_800BC7F0[0] = PS1_A(Scene_takeoff_camera_commands);
    rec->wordA4 = PS1_A(Scene_takeoff_handler_rows);
    func_8001EAE8(Scene_takeoff_spawn_records);
    func_8001EAE8(Scene_takeoff_spawn_records + 0x14); /* PS1-layout: 0x14-byte records */
    func_8001EAE8(Scene_takeoff_spawn_records + 0x28);
    func_8001EAE8(Scene_takeoff_spawn_records + 0x3C);
    rec->word64 = 0;
}

typedef void ObjFn(StateRec *rec);

/* Calls the handler whose PS1 code address is the word at +4 of the record at +0xA4, while byte 8 is not 0xFF (PS1-layout: the address is followed with PS1_P). */
void Scene_run_takeoff_handler(u8 *scene) {
    /* PS1-layout: handler state byte at +0x08 and row address at +0xA4. */
    if (scene[8] != 0xFF) {
        u32 *handler_record = PS1_P(u32, *(u32 *)(scene + 0xA4)); /* PS1-layout: scene handler row address */

        PS1_FN(ObjFn, handler_record[1])((StateRec *)scene);
    }
}

/* Does nothing (an empty handler slot). */
void func_80068DA4(void) {
}

extern s16 D_80098A72[]; /* the fade-in countdown; extent unknown, an incomplete array preserves absolute addressing */
void Cd_enqueue_2(s32, s32, s32);
void func_8001D974(void);
s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001E390(u32 which);
void func_8001EC0C(void);
void func_8001F070(void);
s32 func_80042238(u8 *);
void func_80042314(u8 *);

/* The step handler of the scene's start object (a StateRec; the step is the byte at +4, PS1-layout). Step 0 waits for func_80042238 on the player's record D_800B51B0 and queues the read of the
 * chunk 0x2001000B (clearing the player's low two flag bits); step 1 waits for func_8001D878 and sets the counter at +0xC to 0x1E; step 2 counts it down; step 3 starts the scene script
 * (Scene_start_takeoff_script) and falls into step 4, which waits for the fade D_80098A72 and the script's cursor byte (the first byte of the record at +0xA4 being 0xFF, or func_8001DE84); step 5 runs the
 * script record's handler (Scene_run_takeoff_handler), the fade colour of the bytes +0x68, +0x6C, +0x70 and the word +0x74 (when the word at +0x64 is set), the two per-frame helpers and, at the word +0x14 =
 * 0x4680, the empty handler; when the step is 5 and the fade is over, it prepares the next scene's request block (D_800C3560..D_800C3571), clears the byte +0, queues the read with Cd_enqueue_2,
 * sets bit 0 of the player's flags, and ends with scene flag 0x2EB and the flag 0x55 set. */
void Scene_step_flutter_takeoff(u8 *rec) {
    /* PS1-layout: the bytes +0, +4, +0x68, +0x6C, +0x70, the halfword +0x74, the words +0xC, +0x14, +0x64, +0xA4 */
    switch (rec[4]) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            ((PL_WORK *)D_800B51B0)->f00 &= 0xFC;
            rec[4]++; /* PS1-layout */
            Cd_enqueue_4_id(0x2001000B);
        }
        return;
    case 1:
        if (func_8001D878() != 0) {
            *(s32 *)(rec + 0xC) = 0x1E; /* PS1-layout */
            rec[4]++; /* PS1-layout */
        }
        return;
    case 2:
        *(s32 *)(rec + 0xC) -= 1; /* PS1-layout */
        if (*(s32 *)(rec + 0xC) == 0) { /* PS1-layout */
            rec[4]++; /* PS1-layout */
            func_80017C30(2);
        }
        return;
    case 3:
        Scene_start_takeoff_script((StateRec *)rec);
        rec[4]++; /* PS1-layout */
        /* fall through */
    case 4:
        if (D_80098A72[0] == 0 && (*PS1_P(u8, *(u32 *)(rec + 0xA4)) == 0xFF || func_8001DE84() != 0)) { /* PS1-layout */
            func_80017C30(0xA);
            rec[4]++; /* PS1-layout */
        }
        /* fall through */
    case 5:
        Scene_run_takeoff_handler(rec);
        if (*(s32 *)(rec + 0x64) != 0) { /* PS1-layout */
            /* PS1-layout: the fade colour bytes +0x68, +0x6C, +0x70 and the halfword +0x74 */
            Scene_draw_color_overlay(rec[0x68], rec[0x6C], rec[0x70], *(u16 *)(rec + 0x74));
        }
        func_8001EC0C();
        func_8001F070();
        if (*(s32 *)(rec + 0x14) == 0x4680) { /* PS1-layout */
            func_80068DA4();
        }
        if (rec[4] == 5 && D_80098A72[0] == 0) { /* PS1-layout */
            D_800C356C[0] = 2;
            D_800C356E[0] = 0x1B;
            D_800C356F[0] = 6;
            D_800C3560[0] = -0x40;
            D_800C3562[0] = -1;
            D_800C3564[0] = 0xC0;
            D_800C356A[0] = 0x800;
            D_800C356D[0] = 0;
            D_800C3571[0] = 0xFF;
            D_800C3570[0] = 2;
            rec[0] = 0; /* PS1-layout */
            Cd_enqueue_2(0, 1, 0);
            ((PL_WORK *)D_800B51B0)->f00 |= 1;
            func_80042314(D_800B51B0);
            func_8001E390(0x2EB);
            func_8001DA8C(0x55);
            func_8001D974();
        }
        break;
    }
}
