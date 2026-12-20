#ifndef OVL_STGREC_H
#define OVL_STGREC_H

/* Partial overlay of the stage-object record the overlays' state handlers work on (PS1-layout: offsets in the
 * comments; the total size is unknown, sizeof here is the end of the last field seen, rounded up to the 4-byte alignment). The same layout is used by
 * the duplicate handler families of every stage overlay; fields keep their offset as name until their use is
 * understood. Byte-offset access to this record belongs here, not in the handlers (CLAUDE.md C7). */
#include "ps1ptr.h"
#include "scenerec.h"
#include "ps1ops.h"
#include "psyq/libgte.h"
#include "stgpos.h"

/* The offset of a field in a record, for the layout checks below (PS1-layout, and the same on the 64-bit PC build). */
#if defined(VERSION_PC) && !defined(PS1_NO_GENERIC)   /* no pointer-to-integer cast: long is 32 bits on Windows (LLP64; docs/pc-windows.md); pc_check's C99 parse pass keeps the cast form */
#define STG_OFF(T, f) ((long)__builtin_offsetof(T, f))
#else
#define STG_OFF(T, f) ((long)&((T *)0)->f)
#endif

/* An 8-byte entry of the per-stage tables at the start of an overlay's data (indexed by D_800C1B62, handed to
 * Scene_apply_area_lock_rows); the words are not understood yet, stored addresses would be u32 (PS1-layout, 8 bytes). */
typedef struct { u32 f0, f4; } StgEnt8;
STATIC_ASSERT(sizeof(StgEnt8) == 8, stgent8_size);

/* A spark of the sparks effect (st0a, st0b, st0d, st17: 0x10 bytes): the address of the position it springs from (a StgPos, PS1_P), a phase byte and a
 * step byte, a life counter and four halfwords (two offsets from the source, then a rise and a drift). */
typedef struct {
    u32 src;        /* 0x00, address of a StgPos (PS1_P) */
    u8 phase;       /* 0x04 */
    u8 step;        /* 0x05 */
    s16 life;       /* 0x06 */
    s16 radius;         /* 0x08 */
    s16 x;         /* 0x0A */
    s16 y;         /* 0x0C */
    s16 z;         /* 0x0E */
} StgSpark;
PS1_LAYOUT(StgSpark, 0x10);

/* The flag/counter group at 0x348 of the record (8 bytes). */
typedef struct {
    u16 flags;   /* 0 */
    u8 f2;       /* 2 */
    u8 cnt;      /* 3 */
    s16 f4;      /* 4 */
    s16 f6;      /* 6 */
} StgSub;
STATIC_ASSERT(sizeof(StgSub) == 8, stgsub_size);

/* The group at 0x328 of the record (PS1-layout, 0x60 bytes seen; st09, st1a and st1d): a halfword pair at the start (f02 holds a mask in its low nibble),
 * the halfwords the st1a/st1d handlers count and index with (f04, f06, f08, f0A, f22, f34..f3A, f44, f46), three words (f14, f18, f40), a heading word at
 * 0x3C, a signed word at 0x48 and a table index at 0x4C (st09 Stg_branch_pick_weighted and its st1d twin walk a byte table with it). Reach it with a cast of
 * (u8 *)rec + 0x328 tagged PS1-layout; a word over two of the halfwords (+4, +8, +0x44) is still read as `*(u32 *)((u8 *)s + N)`. */
typedef struct {
    u16 f00;
    u16 f02;
    s16 f04;
    s16 f06;
    s16 f08;
    u16 f0A;
    u8 pad0C[0x8];
    u32 f14;
    u32 f18;
    u8 pad1C[0x6];
    u16 f22;
    u8 pad24[0x10];
    s16 f34;
    s16 f36;
    u16 f38;
    u16 f3A;
    u32 f3C;
    u32 f40;
    s16 f44;
    s16 f46;
    s32 f48;
    s32 f4C;
    u32 child0;     /* the first two of the four child record slots (StgRec f378 and f37C): addresses (PS1_P) st09 and st1d
                     * Stg_actor_with_children_defeat hands to Pool_release_small_effect (both lw; m7-subrechdr2) */
    u32 child1;
    u32 target;     /* 0x58 (StgRec f380/f382 as one word): address of the object the charge and the timed turn aim at (st09 and st1d set it to
                     * the player work; read with PS1_P; m7-subrechdr1) */
    s32 f5C;        /* 0x5C, the hit mask Contact_move_actor returns (st1d Stg_obj_links_hop_back and its mirror store it) */
} StgGrp328;
PS1_LAYOUT(StgGrp328, 0x60);

/* st06's record at 0x2C8 of the stage record (PS1-layout: offsets from 0x2C8 in the comments, with the StgRec offsets): the position saved from 0x14 and
 * four words. The handlers keep its address in a register next to the record's own. */
typedef struct {
    StgPos pos;     /* 0x00 (0x2C8) */
    u32 hit_word;        /* 0x08 (0x2D0) */
    u32 near_slots;        /* 0x0C (0x2D4) */
    u32 live_children;        /* 0x10 (0x2D8), a bit set of live child records (bit n: the child made with index n) */
    u32 child_select;        /* 0x14 (0x2DC) */
} StgSaved06;
STATIC_ASSERT(sizeof(StgSaved06) == 0x18, stgsaved06_size);

typedef struct { u32 word, tail; } St1dEffect;

/* st1d: fixed and rounded positions, four effect slots and state at record +0x3E0. */
typedef struct {
    s32 fix[3];
    u8 pad0C[4];
    s16 pos[4];
    St1dEffect eff18, eff20, eff28, eff30;
    u8 pad38[0xA];
    s16 f422;       /* Cleared by St1d_init_actor_and_child (halfword store; stored-lane ruling 2026-11-19). */
    u8 pad44[2];
    s16 turn_rate;       /* Turn rate used by func_80101904 and func_80102E10. */
    s16 angle;       /* Angle used by func_80101904 and func_80102E10. */
    s16 radius;       /* Set to 0xA00 by St1d_init_actor_and_child (halfword store; stored-lane ruling). */
    s16 timer;
    s16 spawn_timer;       /* Set to 0x3C by St1d_init_actor_and_child (halfword store; stored-lane ruling). */
    s16 wait_timer;       /* Frame timer tested by func_8010253C and Stg_start_sequence_a (st02). */
    u16 random;
    u16 stagger_damage;
    u8 pad56[2];
    u8 path_row;
    u8 child_id;
    u8 link_id;
    u8 damage_phase;
    u8 max_children;
    u8 pad5D[3];
} St1dFx3E0;
PS1_LAYOUT(St1dFx3E0, 0x60);

/* The halfwords at 0x158..0x15F of a StgRec: scale x, y, z (0x200 is the usual size) and a colour (0x4210 a mid grey).
 * StgRec keeps the fields scale_xy (a word over x and y) and f15C/f15E there, which every overlay uses (the PS1 compiler
 * has no anonymous unions): code that reads the halfwords takes this view of the record, (StgScale *)((u8 *)r + 0x158), tagged PS1-layout. */
typedef struct StgScale {
    s16 x;          /* 0x0 (StgRec 0x158) */
    s16 y;          /* 0x2 (0x15A) */
    s16 z;          /* 0x4 (0x15C) */
    u16 colour;     /* 0x6 (0x15E) */
} StgScale;
PS1_LAYOUT(StgScale, 0x8);

/* The halfwords at 0x1E0..0x1E7 of an st00 StgRec that bobs up and down (Stg_init_bobbing_object sets them, Stg_step_bobbing_object reads
 * them): pos.y = f1DA + ((amp * rsin(step * phase)) >> 12), and phase counts 0 .. period - 1. A view of pad1E0, which
 * st18 and st1d use as bytes: (StgWave *)r->pad1E0. */
typedef struct StgWave {
    s16 phase;      /* 0x0 (StgRec 0x1E0) */
    s16 period;     /* 0x2 (0x1E2) */
    s16 step;       /* 0x4 (0x1E4), 0x1000 / period: one sine turn a period */
    s16 amp;        /* 0x6 (0x1E6) */
} StgWave;
PS1_LAYOUT(StgWave, 0x8);

/* The halfwords at 0x308..0x30F of a StgRec as one area. The timed step handlers of family F164 (st00 Stg_interactive_object_talk and its copies)
 * form its address once at the top (addiu a0,s0,0x308 before the switch) and store the f30C/f30E pair through it (sw 0x4(a0));
 * the D7 R1 ruling of 2026-11-11 allows that typed one-use pointer. A view of the fields f308..f30E: (StgArea308 *)((u8 *)r + 0x308), tagged PS1-layout. */
typedef struct StgArea308 {
    u16 f308;       /* 0x0 (StgRec 0x308) */
    u16 f30A;       /* 0x2 (0x30A) */
    s16 f30C;       /* 0x4 (0x30C) */
    s16 f30E;       /* 0x6 (0x30E) */
} StgArea308;
PS1_LAYOUT(StgArea308, 0x8);

/* The record's field list in regions (m7-rectype1, docs/record-kinds.md): StgRec below is the regions in order, the generic layout
 * most kinds use. A per-kind record type (after StgRec) takes the same regions and replaces only the bytes its kind lays out
 * otherwise, so both are flat structs with the same field names and offsets everywhere else. Each region ends where a kind
 * type of this header starts its own fields; split a region further when a new kind needs it. */
/* StgRec 0x000..0x00E, before the kind-specific signed byte at 0x0F. */
#define STG_REC_HEAD_PREFIX \
    u8 f00;         /* 0x00 */ \
    u8 f01;         /* 0x01 */ \
    u8 f02;         /* 0x02 */ \
    u8 f03;         /* 0x03 */ \
    u8 f04;         /* 0x04 */ \
    u8 f05;         /* 0x05 */ \
    u8 f06;         /* 0x06 */ \
    u8 f07;         /* 0x07 */ \
    u8 f08;         /* 0x08 */ \
    u8 f09;         /* 0x09 */ \
    u8 state;       /* 0x0A */ \
    u8 f0B;         /* 0x0B */ \
    s8 f0C;         /* 0x0C */ \
    s8 f0D;         /* 0x0D */ \
    u8 f0E;         /* 0x0E */

/* StgRec f10 up to f28: STG_REC_010_B without its last word. */
#define STG_REC_010_TO_027 \
    s32 f10;        /* 0x10 */ \
    StgPos pos;     /* 0x14 */ \
    s32 f1C;        /* 0x1C */ \
    u32 f20;        /* 0x20 */ \
    u32 f24;        /* 0x24, address of an object (a StgRec) */
/* StgRec 0x010..0x02B. */
#define STG_REC_010_B \
    STG_REC_010_TO_027 \
    u32 f28;        /* 0x28, address of an object (a StgRec) */
/* StgRec 0x02C..0x037 in the generic layout. */
#define STG_REC_02C_GENERIC \
    u32 f2C;        /* 0x2C, address of an object (a StgRec) */ \
    u32 f30;        /* 0x30, address of an object (a StgRec) */ \
    u32 f34;        /* 0x34, address of an object (a StgRec) */
/* StgRec 0x038..0x047. */
#define STG_REC_038 \
    StgPos f38;     /* 0x38 */ \
    u32 f40;        /* 0x40 */ \
    s16 vel_x;      /* 0x44, velocity (main Motion_step_object: added << 12 to the fixed position f1C, or moved by through Actor_move_by_heading) */ \
    s16 vel_y;      /* 0x46, velocity y (f20; Actor_move_by_heading's up argument) */
/* StgRec 0x010..0x047. */
#define STG_REC_010_A \
    STG_REC_010_B \
    STG_REC_02C_GENERIC \
    STG_REC_038
/* StgRec 0x048..0x04B in the generic layout. */
#define STG_REC_048_GENERIC \
    s16 vel_z;      /* 0x48, velocity z (f24) */ \
    s16 f4A;        /* 0x4A */
/* StgRec 0x04C..0x0C3. */
#define STG_REC_04C \
    s16 accel_x;    /* 0x4C, acceleration: Motion_step_object adds it to vel_x each frame */ \
    STG_REC_04E_TO_090 \
    STG_REC_090_GENERIC
#define STG_REC_04E_TO_090 \
    STG_REC_04E_TO_064 \
    s16 f64;        /* 0x64 */ \
    s16 f66;        /* 0x66 */ \
    STG_REC_068_TO_090
#define STG_REC_04E_TO_064 \
    s16 accel_y;    /* 0x4E, acceleration added to vel_y (Motion_step_object; the z term is f50) */ \
    s16 f50;        /* 0x50 */ \
    s16 f52;        /* 0x52, cleared with f50 as one word (st14 func_8010C70C); st1a reads the word at 0x50 as an address */ \
    s16 rot_x;      /* 0x54, rotation angle x (main Actor_pose_build_yxz hands rot_x..rot_z to RotMatrixYXZ; Actor_pose_build_yaw uses f56 alone) */ \
    s16 f56;        /* 0x56, rotation angle y: the heading (kept to 12 bits; Actor_move_by_heading turns its offset by it) */ \
    s16 rot_z;      /* 0x58, rotation angle z */ \
    s16 f5A;        /* 0x5A */ \
    s16 prev_rot_x; /* 0x5C, rot_x of the previous frame (main Motion_step_object copies rot_x..rot_z and the pad halfword here before it moves) */ \
    s16 prev_rot_y; /* 0x5E, f56 of the previous frame */ \
    s16 prev_rot_z; /* 0x60, rot_z of the previous frame */ \
    s16 f62;        /* 0x62 */
#define STG_REC_068_TO_090 \
    STG_REC_068_TO_08C \
    s32 f8C;        /* 0x8C */
/* The region before f8C, for a kind with its own field there (shl_09's effect MATRIX, Shl09MatrixRec). */
#define STG_REC_068_TO_08C \
    u8 pad68[0x6]; \
    s16 f6E;        /* 0x6E */ \
    u8 f70;         /* 0x70 */ \
    u8 f71;         /* 0x71 */ \
    u8 f72;         /* 0x72 */ \
    u8 f73;         /* 0x73 */ \
    u8 f74;         /* 0x74 */ \
    u8 f75;         /* 0x75 */ \
    u8 f76;         /* 0x76 */ \
    u8 f77;         /* 0x77 */ \
    s32 f78;        /* 0x78 */ \
    s16 f7C;        /* 0x7C */ \
    u8 pad7E[0x2]; \
    s32 f80;        /* 0x80 */ \
    u8 pad84[0x4]; \
    s32 f88;        /* 0x88 */
#define STG_REC_090_GENERIC \
    STG_REC_090_TO_0AC \
    STG_REC_0AC_GENERIC
#define STG_REC_090_TO_0AC \
    s32 f90;        /* 0x90 */ \
    s32 f94;        /* 0x94 */ \
    u32 f98;        /* 0x98, address of another object record (PS1_P) */ \
    u32 f9C;        /* 0x9C */ \
    u32 fA0;        /* 0xA0 */ \
    u8 fA4;         /* 0xA4 */ \
    u8 fA5;         /* 0xA5 */ \
    s8 fA6;         /* 0xA6 */ \
    s8 fA7;         /* 0xA7 */ \
    u32 fA8;        /* 0xA8 */
/* The region from fAC on, for a kind with its own fields before it (shl_09's effect MATRIX, Shl09MatrixRec). */
#define STG_REC_0AC_GENERIC \
    s8 anim_id;     /* 0xAC, the animation number (main Actor_anim_start stores it; Motion_step_object restarts the animation through Actor_anim_select_yaw_pose when it differs from prev_anim_id) */ \
    u8 prev_anim_id; /* 0xAD, anim_id of the previous frame (Motion_step_object copies it; -1 forces a restart) */ \
    s16 fAE;        /* 0xAE */ \
    s16 fB0;        /* 0xB0 */ \
    s16 fB2;        /* 0xB2 */ \
    s32 fB4;        /* 0xB4 */ \
    u32 fB8;        /* 0xB8 */ \
    s16 fBC;        /* 0xBC */ \
    s16 fBE;        /* 0xBE */ \
    s32 fC0;        /* 0xC0 */
/* StgRec 0x010..0x0C3. */
#define STG_REC_010 \
    STG_REC_010_A \
    STG_REC_048_GENERIC \
    STG_REC_04C

/* StgRec 0x0C4..0x0CB in the generic layout. */
#define STG_REC_0C4_GENERIC \
    s32 fC4;        /* 0xC4 */ \
    u16 fC8;        /* 0xC8, descriptor flags for variant actors */ \
    u8 fCA;         /* 0xCA */ \
    u8 fCB;         /* 0xCB, countdown in some actor kinds */
/* StgRec 0x0CC..0x17F. */
#define STG_REC_0CC \
    s32 fCC;        /* 0xCC */ \
    s32 fD0;        /* 0xD0 */ \
    s32 fD4;        /* 0xD4 */ \
    u8 fD8;         /* 0xD8 */ \
    u8 fD9;         /* 0xD9 */ \
    u8 fDA;         /* 0xDA */ \
    u8 fDB;         /* 0xDB, flag bits */ \
    s16 fDC;        /* 0xDC */ \
    s16 fDE;        /* 0xDE */ \
    s16 fE0;        /* 0xE0 */ \
    s16 fE2;        /* 0xE2 */ \
    u32 fE4;        /* 0xE4 */ \
    u32 fE8;        /* 0xE8 */ \
    u32 fEC;        /* 0xEC */ \
    u32 fF0;        /* 0xF0 */ \
    s32 fF4;        /* 0xF4 */ \
    s32 fF8;        /* 0xF8 */ \
    u8 fFC;         /* 0xFC */ \
    u8 padFD[0x2]; \
    s8 fFF;         /* 0xFF, a flag byte set to 0 or -1 (st00 St00_matrix_actor_setup, st06 Stg_roaming_npc_step) */ \
    u8 f100;        /* 0x100 */ \
    u8 pad101[0x2]; \
    s8 f103;        /* 0x103, the slot flags at 4n+3 (0x103..0x14F) are s8, mostly set to -1 */ \
    u8 pad104[0x3]; \
    s8 f107;        /* 0x107 */ \
    u8 f108;        /* 0x108 */ \
    u8 f109;        /* 0x109, the upper half of a halfword at 0x108 in some kinds (per-kind, left as casts) */ \
    u8 f10A;        /* 0x10A, the low half of a halfword at 0x10A in some kinds (per-kind, left as casts) */ \
    s8 f10B;        /* 0x10B */ \
    u8 f10C;        /* 0x10C */ \
    u8 pad10D[0x2]; \
    s8 f10F;        /* 0x10F */ \
    u8 f110;        /* 0x110 */ \
    u8 pad111[0x2]; \
    s8 f113;        /* 0x113 */ \
    u8 f114;        /* 0x114 */ \
    u8 pad115[0x2]; \
    s8 f117;        /* 0x117 */ \
    u8 f118;        /* 0x118 */ \
    u8 pad119[0x2]; \
    s8 f11B;        /* 0x11B */ \
    u8 pad11C[0x3]; \
    s8 f11F;        /* 0x11F */ \
    u8 pad120[0x3]; \
    s8 f123;        /* 0x123 */ \
    u8 pad124[0x3]; \
    s8 f127;        /* 0x127 */ \
    u8 f128;        /* 0x128 */ \
    u8 pad129[0x1A]; \
    s8 f143;        /* 0x143 */ \
    u8 pad144[0x3]; \
    s8 f147;        /* 0x147 */ \
    u8 pad148[0x3]; \
    s8 f14B;        /* 0x14B */ \
    u8 pad14C[0x3]; \
    s8 f14F;        /* 0x14F */ \
    u8 pad150[0x8]; \
    u32 scale_xy;   /* 0x158, the scale x and y halfwords (main Actor_joint_pose_build scales the joints by them and f15C) (StgScale, the view of 0x158..0x15F, taken from the record base); every overlay stores them as one word */ \
    u16 f15C;       /* 0x15C, the scale z (StgScale.z). The original often stores z and the colour (f15E) as one word: write \
                     * that with STG_SET_SCALEZ_COLOUR (below; ruling 2026-11-07); a hand-written cast word store is refused (D14) */ \
    u16 f15E;       /* 0x15E, the colour (StgScale.colour, 0x4210 a mid grey) */ \
    MATRIX root_matrix; /* 0x160, the root rotation matrix: main Actor_joint_pose_build keeps its matrix argument here and builds joint 0 from it (st1d hands &root_matrix to it; st06 passes it to ApplyMatrix) */
/* StgRec 0x180..0x2C7 in the generic layout. */
#define STG_REC_180_GENERIC \
    SVECTOR f180[11]; /* 0x180, 8-byte vectors (vx, vy, vz, pad); copied whole (lwl/lwr pairs) and read as halfwords; the pad halfword of [0..4] (0x186 + 8 * i) is a brightness (0x4210 or 0x7FFF), and Sound_queue_command_at is handed the 16-byte pairs at 0x188 and 0x198 */ \
    s16 f1D8;       /* 0x1D8 */ \
    s16 f1DA;       /* 0x1DA */ \
    u8 f1DC;        /* 0x1DC */ \
    u8 f1DD;        /* 0x1DD */ \
    u8 f1DE;        /* 0x1DE, st0a also stores a halfword over it and f1DF: *(u16 *)&r->f1DE */ \
    u8 f1DF;        /* 0x1DF */ \
    u8 pad1E0[0xE8]; /* st00: the wave of a bobbing object at 0x1E0..0x1E7 (StgWave: (StgWave *)r->pad1E0); st09: three MATRIXes at 0x208, 0x228, 0x248; st0d and st18: 8-byte entries from 0x210 (halfword at +6: 0x216, 0x21E, 0x226) */
/* StgRec 0x2C8..0x307. */
#define STG_REC_2C8 \
    StgSaved06 f2C8; /* 0x2C8, st06's saved-position record (st19 uses the bytes from 0x2C8 as its own sub-record: cast from (u8 *)r + 0x2C8) */ \
    u8 pad2E0[0x28];
/* StgRec 0x308..0x347. */
#define STG_REC_308_EFFECT \
    u16 f308;       /* 0x308 */ \
    u16 f30A;       /* 0x30A */ \
    s16 f30C;       /* 0x30C */ \
    s16 f30E;       /* 0x30E */ \
    s16 f310;       /* 0x310 */ \
    s16 f312;       /* 0x312 */ \
    s32 f314;       /* 0x314 */ \
    s32 f318;       /* 0x318 */ \
    u16 f31C;       /* 0x31C, a word over f31C and f31E in st05 and st19: *(u32 *)&r->f31C */ \
    u16 f31E;       /* 0x31E */ \
    SVECTOR f320;   /* 0x320, copied whole by st0a and st0c; f322 is its vy (lh) */

typedef struct StgEffect308 {
    STG_REC_308_EFFECT
} StgEffect308;
PS1_LAYOUT(StgEffect308, 0x20);
STATIC_ASSERT(STG_OFF(StgEffect308, f320) == 0x18, stg_effect_308_off_18);

#define STG_REC_308_HEAD \
    STG_REC_308_EFFECT \
    u16 f328;       /* 0x328, unsigned flags (lhu); st0c Stg_track_player_pitch and others read it as (s16)r->f328 (lh) and compare it with the signed (s16)r->f368. Its address is also handed on (a sub-record): pass (u8 *)r + 0x328 */ \
    u16 f32A;       /* 0x32A */ \
    u16 f32C;       /* 0x32C, unsigned: st06 flag bits (lhu); signed uses read it as (s16)r->f32C (lh), e.g. st11 Stg_turning_actor_fire_burst and func_80105F7C */ \
    u16 f32E;       /* 0x32E */ \
    s16 f330;       /* 0x330 */ \
    s16 f332;       /* 0x332 */ \
    s16 f334;       /* 0x334, st06 stores a word over f334 and f336: *(u32 *)&r->f334 */ \
    s16 f336;       /* 0x336 */ \
    s32 f338;       /* 0x338 */ \
    u32 f33C;       /* 0x33C, address of an object (PS1_P) */ \
    u32 f340;       /* 0x340, address of an object (PS1_P) */ \
    u32 f344;       /* 0x344, address of an object (PS1_P) */
/* StgRec 0x308..0x34F. */
#define STG_REC_308 \
    STG_REC_308_HEAD \
    StgSub sub;     /* 0x348 */
/* StgRec 0x010..0x34F. */
#define STG_REC_HEAD_TAIL \
    STG_REC_010 \
    STG_REC_0C4_GENERIC \
    STG_REC_0CC \
    STG_REC_180_GENERIC \
    STG_REC_2C8 \
    STG_REC_308
#define STG_REC_HEAD \
    STG_REC_HEAD_PREFIX \
    u8 f0F;         /* 0x0F */ \
    STG_REC_HEAD_TAIL

/* StgRec 0x350..0x353 in the generic layout. */
#define STG_REC_350_GENERIC \
    s16 f350;       /* 0x350 */ \
    u16 f352;       /* 0x352 */
/* StgRec 0x354..0x363. */
#define STG_REC_354 \
    StgPos f354;    /* 0x354 */ \
    s16 f35C;       /* 0x35C */ \
    s16 f35E;       /* 0x35E */ \
    s16 f360;       /* 0x360 */ \
    s16 f362;       /* 0x362 */
/* StgRec 0x364..0x36B in the generic layout. */
#define STG_REC_364_GENERIC \
    s16 f364;       /* 0x364 */ \
    s16 f366;       /* 0x366 */ \
    u16 f368;       /* 0x368, unsigned for masking (lhu); st11 Stg_track_player_pitch and st0c Stg_track_player_pitch read it as (s16)r->f368 (lh) and compare it with the signed halfword at 0x328 ((s16)r->f328) */ \
    u8 f36A;        /* 0x36A, a flag byte in st0a/st0c/st10/st11 (masks 4, 8, 0x10); st04/st05 keep a rand() seed halfword in f36A and f36B, read with one lhu (STG_GET_BYTE_PAIR_HALF; user 2026-11-10, question 31) */ \
    u8 f36B;        /* 0x36B, a counter byte in st0a/st0c/st10/st11 */
/* StgRec 0x36C..0x36F in the generic layout. */
#define STG_REC_36C_GENERIC \
    u16 f36C;       /* 0x36C */ \
    u8 f36E;        /* 0x36E, a countdown byte in st0a/st0c/st10/st11; st00/st09/st14/st1a/st1d keep a heading halfword in f36E and f36F (STG_SET_BYTE_PAIR_HALF; user 2026-11-10) */ \
    u8 f36F;        /* 0x36F */
/* StgRec 0x370..0x4DF. */
#define STG_REC_370 \
    u32 f370;       /* 0x370, one word (user 2026-11-10); st0a, st0c, st10 and st11 use its low byte as a signed counter (*(s8 *)&r->f370) */ \
    u16 f374;       /* 0x374, a word over f374 and f376 in st19: *(u32 *)&r->f374 */ \
    u16 f376;       /* 0x376 */ \
    u16 f378;       /* 0x378, a word over f378 and f37A in st09 and st1a: *(u32 *)&r->f378 */ \
    u16 f37A;       /* 0x37A */ \
    s16 f37C;       /* 0x37C */ \
    s16 f37E;       /* 0x37E */ \
    s16 f380;       /* 0x380 */ \
    s16 f382;       /* 0x382 */ \
    /* 0x384..0x387: four bytes in most kinds (lbu/sb at 0x384, lb at 0x385 and 0x386); some kinds use 0x384 and 0x386 as \
     * halfwords (st04, st09/st14/st1a) and st09 St09_init_ground_offset_actor / st00 St00_matrix_actor_setup store all four as one word. */ \
    u8 f384;        /* 0x384 */ \
    s8 f385;        /* 0x385 */ \
    s8 f386;        /* 0x386, a signed countdown (lb) */ \
    u8 f387;        /* 0x387 */ \
    /* 0x388..0x38F: in some kinds the start of a 0x10-byte chase record (Chase_step_toward_player_with_yaw: three s16 position halfwords, the \
     * kind byte and the state byte); st09 keeps a height offset at 0x38C, st0b a countdown at 0x38C and a turret index at \
     * 0x38E, st19 two words at 0x388 and 0x38C (its own view). The chase record runs past f38F into pad390 and f395, which \
     * other kinds use, so it has no type of its own: callers pass (u8 *)r + 0x388 (PS1-layout), never &r->f388. */ \
    s16 f388;       /* 0x388 */ \
    s16 f38A;       /* 0x38A */ \
    s16 f38C;       /* 0x38C */ \
    u8 f38E;        /* 0x38E */ \
    u8 f38F;        /* 0x38F */ \
    u8 pad390[0x5]; \
    u8 f395;        /* 0x395 */ \
    u8 pad396[0x1C]; \
    u16 f3B2;       /* 0x3B2 */ \
    u8 f3B4;        /* 0x3B4 */ \
    u8 pad3B5[0x2B]; \
    St1dFx3E0 st1dFx; /* 0x3E0 */ \
    u16 f440;       /* 0x440 */ \
    u8 pad442[0x9E];
/* StgRec 0x36C..0x4DF, before the per-kind tail. */
#define STG_REC_36C_PREFIX \
    STG_REC_36C_GENERIC \
    STG_REC_370

#define STG_REC_36C \
    STG_REC_36C_PREFIX \
    u8 f4E0[0x14];  /* 0x4E0, a sub-record the overlays view as StgTabRec (st06), a script cursor (st07) ...: cast its address */ \
    u32 f4F4;       /* 0x4F4, a flag word (st13 Stg_actor_chaser_check_wall_and_ground clears it and ORs 1/4 into it: word stores prove the lane, the stored-lane ruling of 2026-11-19) */ \
    u8 pad4F8[0x8]; \
    s16 f500;       /* 0x500, a halfword counter (st0a Stg_step_woods_turning_actor: cleared, compared with 0x40, incremented) */ \
    u8 pad502[0x66]; \
    s16 f568;       /* 0x568 */ \
    s16 f56A;       /* 0x56A */ \
    u16 f56C;       /* 0x56C */ \
    s16 f56E;       /* 0x56E */ \
    s16 f570;       /* 0x570 */

typedef struct StgRec {
    STG_REC_HEAD
    STG_REC_350_GENERIC
    STG_REC_354
    STG_REC_364_GENERIC
    STG_REC_36C
} StgRec;
STATIC_ASSERT(sizeof(StgRec) == 0x574, stgrec_partial_end);
#ifndef VERSION_PC /* checked on the PS1 build: the fields are the same types on the PC build, which cannot take this form of offsetof as a constant */
/* The offsets of the fields named for the swarm leftovers (m7-headers1, m7-headers2) and the ones after them; sizeof above checks the total. */
STATIC_ASSERT(STG_OFF(StgRec, st1dFx) == 0x3E0, stgrec_off_st1dfx);
STATIC_ASSERT(STG_OFF(St1dFx3E0, turn_rate) == 0x46, st1dfx_off_426);
STATIC_ASSERT(STG_OFF(St1dFx3E0, angle) == 0x48, st1dfx_off_428);
STATIC_ASSERT(STG_OFF(St1dFx3E0, f422) == 0x42, st1dfx_off_422);
STATIC_ASSERT(STG_OFF(St1dFx3E0, radius) == 0x4A, st1dfx_off_42A);
STATIC_ASSERT(STG_OFF(St1dFx3E0, spawn_timer) == 0x4E, st1dfx_off_42E);
STATIC_ASSERT(STG_OFF(St1dFx3E0, wait_timer) == 0x50, st1dfx_off_430);
STATIC_ASSERT(STG_OFF(St1dFx3E0, random) == 0x52, st1dfx_off_432);
STATIC_ASSERT(STG_OFF(St1dFx3E0, path_row) == 0x58, st1dfx_off_438);
STATIC_ASSERT(STG_OFF(St1dFx3E0, max_children) == 0x5C, st1dfx_off_43c);
STATIC_ASSERT(STG_OFF(St1dFx3E0, timer) == 0x4C, st1dfx_off_42c);
STATIC_ASSERT(STG_OFF(St1dFx3E0, stagger_damage) == 0x54, st1dfx_off_434);
STATIC_ASSERT(STG_OFF(St1dFx3E0, child_id) == 0x59, st1dfx_off_439);
STATIC_ASSERT(STG_OFF(St1dFx3E0, damage_phase) == 0x5B, st1dfx_off_43b);
STATIC_ASSERT(STG_OFF(StgRec, f01) == 0x01, stgrec_off_f01);
STATIC_ASSERT(STG_OFF(StgRec, f02) == 0x02, stgrec_off_f02);
STATIC_ASSERT(STG_OFF(StgRec, f03) == 0x03, stgrec_off_f03);
STATIC_ASSERT(STG_OFF(StgRec, f04) == 0x04, stgrec_off_f04);
STATIC_ASSERT(STG_OFF(StgRec, f05) == 0x05, stgrec_off_f05);
STATIC_ASSERT(STG_OFF(StgRec, f06) == 0x06, stgrec_off_f06);
STATIC_ASSERT(STG_OFF(StgRec, f07) == 0x07, stgrec_off_f07);
STATIC_ASSERT(STG_OFF(StgRec, f08) == 0x08, stgrec_off_f08);
STATIC_ASSERT(STG_OFF(StgRec, f09) == 0x09, stgrec_off_f09);
STATIC_ASSERT(STG_OFF(StgRec, f0B) == 0x0B, stgrec_off_f0B);
STATIC_ASSERT(STG_OFF(StgRec, f0C) == 0x0C, stgrec_off_f0C);
STATIC_ASSERT(STG_OFF(StgRec, f0D) == 0x0D, stgrec_off_f0D);
STATIC_ASSERT(STG_OFF(StgRec, f0E) == 0x0E, stgrec_off_f0E);
STATIC_ASSERT(STG_OFF(StgRec, f0F) == 0x0F, stgrec_off_f0F);
STATIC_ASSERT(STG_OFF(StgRec, f10) == 0x10, stgrec_off_f10);
STATIC_ASSERT(STG_OFF(StgRec, f1C) == 0x1C, stgrec_off_f1C);
STATIC_ASSERT(STG_OFF(StgRec, f20) == 0x20, stgrec_off_f20);
STATIC_ASSERT(STG_OFF(StgRec, f24) == 0x24, stgrec_off_f24);
STATIC_ASSERT(STG_OFF(StgRec, f28) == 0x28, stgrec_off_f28);
STATIC_ASSERT(STG_OFF(StgRec, f2C) == 0x2C, stgrec_off_f2C);
STATIC_ASSERT(STG_OFF(StgRec, f30) == 0x30, stgrec_off_f30);
STATIC_ASSERT(STG_OFF(StgRec, f34) == 0x34, stgrec_off_f34);
STATIC_ASSERT(STG_OFF(StgRec, f38) == 0x38, stgrec_off_f38);
STATIC_ASSERT(STG_OFF(StgRec, f40) == 0x40, stgrec_off_f40);
STATIC_ASSERT(STG_OFF(StgRec, vel_x) == 0x44, stgrec_off_vel_x);
STATIC_ASSERT(STG_OFF(StgRec, vel_y) == 0x46, stgrec_off_vel_y);
STATIC_ASSERT(STG_OFF(StgRec, vel_z) == 0x48, stgrec_off_vel_z);
STATIC_ASSERT(STG_OFF(StgRec, f4A) == 0x4A, stgrec_off_f4A);
STATIC_ASSERT(STG_OFF(StgRec, accel_x) == 0x4C, stgrec_off_accel_x);
STATIC_ASSERT(STG_OFF(StgRec, accel_y) == 0x4E, stgrec_off_accel_y);
STATIC_ASSERT(STG_OFF(StgRec, f50) == 0x50, stgrec_off_f50);
STATIC_ASSERT(STG_OFF(StgRec, f52) == 0x52, stgrec_off_f52);
STATIC_ASSERT(STG_OFF(StgRec, rot_x) == 0x54, stgrec_off_rot_x);
STATIC_ASSERT(STG_OFF(StgRec, f56) == 0x56, stgrec_off_f56);
STATIC_ASSERT(STG_OFF(StgRec, rot_z) == 0x58, stgrec_off_rot_z);
STATIC_ASSERT(STG_OFF(StgRec, f5A) == 0x5A, stgrec_off_f5A);
STATIC_ASSERT(STG_OFF(StgRec, prev_rot_x) == 0x5C, stgrec_off_prev_rot_x);
STATIC_ASSERT(STG_OFF(StgRec, prev_rot_y) == 0x5E, stgrec_off_prev_rot_y);
STATIC_ASSERT(STG_OFF(StgRec, prev_rot_z) == 0x60, stgrec_off_prev_rot_z);
STATIC_ASSERT(STG_OFF(StgRec, f62) == 0x62, stgrec_off_f62);
STATIC_ASSERT(STG_OFF(StgRec, f64) == 0x64, stgrec_off_f64);
STATIC_ASSERT(STG_OFF(StgRec, f66) == 0x66, stgrec_off_f66);
STATIC_ASSERT(STG_OFF(StgRec, f6E) == 0x6E, stgrec_off_f6E);
STATIC_ASSERT(STG_OFF(StgRec, f70) == 0x70, stgrec_off_f70);
STATIC_ASSERT(STG_OFF(StgRec, f71) == 0x71, stgrec_off_f71);
STATIC_ASSERT(STG_OFF(StgRec, f72) == 0x72, stgrec_off_f72);
STATIC_ASSERT(STG_OFF(StgRec, f73) == 0x73, stgrec_off_f73);
STATIC_ASSERT(STG_OFF(StgRec, f75) == 0x75, stgrec_off_f75);
STATIC_ASSERT(STG_OFF(StgRec, f76) == 0x76, stgrec_off_f76);
STATIC_ASSERT(STG_OFF(StgRec, f77) == 0x77, stgrec_off_f77);
STATIC_ASSERT(STG_OFF(StgRec, f74) == 0x74, stgrec_off_f74);
STATIC_ASSERT(STG_OFF(StgRec, f78) == 0x78, stgrec_off_f78);
STATIC_ASSERT(STG_OFF(StgRec, f7C) == 0x7C, stgrec_off_f7C);
STATIC_ASSERT(STG_OFF(StgRec, f80) == 0x80, stgrec_off_f80);
STATIC_ASSERT(STG_OFF(StgRec, f88) == 0x88, stgrec_off_f88);
STATIC_ASSERT(STG_OFF(StgRec, f8C) == 0x8C, stgrec_off_f8C);
STATIC_ASSERT(STG_OFF(StgRec, f90) == 0x90, stgrec_off_f90);
STATIC_ASSERT(STG_OFF(StgRec, f94) == 0x94, stgrec_off_f94);
STATIC_ASSERT(STG_OFF(StgRec, f98) == 0x98, stgrec_off_f98);
STATIC_ASSERT(STG_OFF(StgRec, f9C) == 0x9C, stgrec_off_f9C);
STATIC_ASSERT(STG_OFF(StgRec, fA0) == 0xA0, stgrec_off_fA0);
STATIC_ASSERT(STG_OFF(StgRec, fA4) == 0xA4, stgrec_off_fA4);
STATIC_ASSERT(STG_OFF(StgRec, fA5) == 0xA5, stgrec_off_fA5);
STATIC_ASSERT(STG_OFF(StgRec, fA6) == 0xA6, stgrec_off_fA6);
STATIC_ASSERT(STG_OFF(StgRec, fA7) == 0xA7, stgrec_off_fA7);
STATIC_ASSERT(STG_OFF(StgRec, fA8) == 0xA8, stgrec_off_fA8);
STATIC_ASSERT(STG_OFF(StgRec, anim_id) == 0xAC, stgrec_off_anim_id);
STATIC_ASSERT(STG_OFF(StgRec, prev_anim_id) == 0xAD, stgrec_off_prev_anim_id);
STATIC_ASSERT(STG_OFF(StgRec, fAE) == 0xAE, stgrec_off_fAE);
STATIC_ASSERT(STG_OFF(StgRec, fB0) == 0xB0, stgrec_off_fB0);
STATIC_ASSERT(STG_OFF(StgRec, fB2) == 0xB2, stgrec_off_fB2);
STATIC_ASSERT(STG_OFF(StgRec, fB4) == 0xB4, stgrec_off_fB4);
STATIC_ASSERT(STG_OFF(StgRec, fB8) == 0xB8, stgrec_off_fB8);
STATIC_ASSERT(STG_OFF(StgRec, fBC) == 0xBC, stgrec_off_fBC);
STATIC_ASSERT(STG_OFF(StgRec, fBE) == 0xBE, stgrec_off_fBE);
STATIC_ASSERT(STG_OFF(StgRec, fC0) == 0xC0, stgrec_off_fC0);
STATIC_ASSERT(STG_OFF(StgRec, fC4) == 0xC4, stgrec_off_fC4);
STATIC_ASSERT(STG_OFF(StgRec, fC8) == 0xC8, stgrec_off_fC8);
STATIC_ASSERT(STG_OFF(StgRec, fCB) == 0xCB, stgrec_off_fCB);
STATIC_ASSERT(STG_OFF(StgRec, fCA) == 0xCA, stgrec_off_fCA);
STATIC_ASSERT(STG_OFF(StgRec, fCC) == 0xCC, stgrec_off_fCC);
STATIC_ASSERT(STG_OFF(StgRec, fD0) == 0xD0, stgrec_off_fD0);
STATIC_ASSERT(STG_OFF(StgRec, fD4) == 0xD4, stgrec_off_fD4);
STATIC_ASSERT(STG_OFF(StgRec, fD8) == 0xD8, stgrec_off_fD8);
STATIC_ASSERT(STG_OFF(StgRec, fD9) == 0xD9, stgrec_off_fD9);
STATIC_ASSERT(STG_OFF(StgRec, fDA) == 0xDA, stgrec_off_fDA);
STATIC_ASSERT(STG_OFF(StgRec, fDB) == 0xDB, stgrec_off_fDB);
STATIC_ASSERT(STG_OFF(StgRec, fDC) == 0xDC, stgrec_off_fDC);
STATIC_ASSERT(STG_OFF(StgRec, fDE) == 0xDE, stgrec_off_fDE);
STATIC_ASSERT(STG_OFF(StgRec, fE0) == 0xE0, stgrec_off_fE0);
STATIC_ASSERT(STG_OFF(StgRec, fE2) == 0xE2, stgrec_off_fE2);
STATIC_ASSERT(STG_OFF(StgRec, fE4) == 0xE4, stgrec_off_fE4);
STATIC_ASSERT(STG_OFF(StgRec, fE8) == 0xE8, stgrec_off_fE8);
STATIC_ASSERT(STG_OFF(StgRec, fEC) == 0xEC, stgrec_off_fEC);
STATIC_ASSERT(STG_OFF(StgRec, fF0) == 0xF0, stgrec_off_fF0);
STATIC_ASSERT(STG_OFF(StgRec, fF4) == 0xF4, stgrec_off_fF4);
STATIC_ASSERT(STG_OFF(StgRec, fF8) == 0xF8, stgrec_off_fF8);
STATIC_ASSERT(STG_OFF(StgRec, fFC) == 0xFC, stgrec_off_fFC);
STATIC_ASSERT(STG_OFF(StgRec, f100) == 0x100, stgrec_off_f100);
STATIC_ASSERT(STG_OFF(StgRec, f103) == 0x103, stgrec_off_f103);
STATIC_ASSERT(STG_OFF(StgRec, f107) == 0x107, stgrec_off_f107);
STATIC_ASSERT(STG_OFF(StgRec, f108) == 0x108, stgrec_off_f108);
STATIC_ASSERT(STG_OFF(StgRec, f109) == 0x109, stgrec_off_f109);
STATIC_ASSERT(STG_OFF(StgRec, f10A) == 0x10A, stgrec_off_f10A);
STATIC_ASSERT(STG_OFF(StgRec, f10B) == 0x10B, stgrec_off_f10B);
STATIC_ASSERT(STG_OFF(StgRec, f10C) == 0x10C, stgrec_off_f10C);
STATIC_ASSERT(STG_OFF(StgRec, f10F) == 0x10F, stgrec_off_f10F);
STATIC_ASSERT(STG_OFF(StgRec, f110) == 0x110, stgrec_off_f110);
STATIC_ASSERT(STG_OFF(StgRec, f113) == 0x113, stgrec_off_f113);
STATIC_ASSERT(STG_OFF(StgRec, f114) == 0x114, stgrec_off_f114);
STATIC_ASSERT(STG_OFF(StgRec, f117) == 0x117, stgrec_off_f117);
STATIC_ASSERT(STG_OFF(StgRec, f118) == 0x118, stgrec_off_f118);
STATIC_ASSERT(STG_OFF(StgRec, f11B) == 0x11B, stgrec_off_f11B);
STATIC_ASSERT(STG_OFF(StgRec, f11F) == 0x11F, stgrec_off_f11F);
STATIC_ASSERT(STG_OFF(StgRec, f123) == 0x123, stgrec_off_f123);
STATIC_ASSERT(STG_OFF(StgRec, f127) == 0x127, stgrec_off_f127);
STATIC_ASSERT(STG_OFF(StgRec, f128) == 0x128, stgrec_off_f128);
STATIC_ASSERT(STG_OFF(StgRec, f143) == 0x143, stgrec_off_f143);
STATIC_ASSERT(STG_OFF(StgRec, f147) == 0x147, stgrec_off_f147);
STATIC_ASSERT(STG_OFF(StgRec, f14B) == 0x14B, stgrec_off_f14B);
STATIC_ASSERT(STG_OFF(StgRec, f14F) == 0x14F, stgrec_off_f14F);
STATIC_ASSERT(STG_OFF(StgRec, scale_xy) == 0x158, stgrec_off_scale_xy);
STATIC_ASSERT(STG_OFF(StgRec, f15C) == 0x15C, stgrec_off_f15C);
STATIC_ASSERT(STG_OFF(StgRec, f15E) == 0x15E, stgrec_off_f15E);
STATIC_ASSERT(STG_OFF(StgRec, root_matrix) == 0x160, stgrec_off_root_matrix);
STATIC_ASSERT(STG_OFF(StgRec, f180) == 0x180, stgrec_off_f180);
STATIC_ASSERT(STG_OFF(StgRec, f1D8) == 0x1D8, stgrec_off_f1D8);
STATIC_ASSERT(STG_OFF(StgRec, f1DA) == 0x1DA, stgrec_off_f1DA);
STATIC_ASSERT(STG_OFF(StgRec, f1DC) == 0x1DC, stgrec_off_f1DC);
STATIC_ASSERT(STG_OFF(StgRec, f1DD) == 0x1DD, stgrec_off_f1DD);
STATIC_ASSERT(STG_OFF(StgRec, f1DE) == 0x1DE, stgrec_off_f1DE);
STATIC_ASSERT(STG_OFF(StgRec, f1DF) == 0x1DF, stgrec_off_f1DF);
STATIC_ASSERT(STG_OFF(StgRec, f2C8) == 0x2C8, stgrec_off_f2C8);
STATIC_ASSERT(STG_OFF(StgRec, f30A) == 0x30A, stgrec_off_f30A);
STATIC_ASSERT(STG_OFF(StgRec, f30C) == 0x30C, stgrec_off_f30C);
STATIC_ASSERT(STG_OFF(StgRec, f30E) == 0x30E, stgrec_off_f30E);
STATIC_ASSERT(STG_OFF(StgRec, f310) == 0x310, stgrec_off_f310);
STATIC_ASSERT(STG_OFF(StgRec, f312) == 0x312, stgrec_off_f312);
STATIC_ASSERT(STG_OFF(StgRec, f314) == 0x314, stgrec_off_f314);
STATIC_ASSERT(STG_OFF(StgRec, f318) == 0x318, stgrec_off_f318);
STATIC_ASSERT(STG_OFF(StgRec, f31C) == 0x31C, stgrec_off_f31C);
STATIC_ASSERT(STG_OFF(StgRec, f31E) == 0x31E, stgrec_off_f31E);
STATIC_ASSERT(STG_OFF(StgRec, f320) == 0x320, stgrec_off_f320);
STATIC_ASSERT(STG_OFF(StgRec, f328) == 0x328, stgrec_off_f328);
STATIC_ASSERT(STG_OFF(StgRec, f32A) == 0x32A, stgrec_off_f32A);
STATIC_ASSERT(STG_OFF(StgRec, f32E) == 0x32E, stgrec_off_f32E);
STATIC_ASSERT(STG_OFF(StgRec, f332) == 0x332, stgrec_off_f332);
STATIC_ASSERT(STG_OFF(StgRec, f334) == 0x334, stgrec_off_f334);
STATIC_ASSERT(STG_OFF(StgRec, f336) == 0x336, stgrec_off_f336);
STATIC_ASSERT(STG_OFF(StgRec, f338) == 0x338, stgrec_off_f338);
STATIC_ASSERT(STG_OFF(StgRec, f33C) == 0x33C, stgrec_off_f33C);
STATIC_ASSERT(STG_OFF(StgRec, f340) == 0x340, stgrec_off_f340);
STATIC_ASSERT(STG_OFF(StgRec, f344) == 0x344, stgrec_off_f344);
STATIC_ASSERT(STG_OFF(StgRec, f36E) == 0x36E, stgrec_off_f36E);
STATIC_ASSERT(STG_OFF(StgRec, f36F) == 0x36F, stgrec_off_f36F);
STATIC_ASSERT(STG_OFF(StgRec, f370) == 0x370, stgrec_off_f370);
STATIC_ASSERT(STG_OFF(StgRec, f374) == 0x374, stgrec_off_f374);
STATIC_ASSERT(STG_OFF(StgRec, f376) == 0x376, stgrec_off_f376);
STATIC_ASSERT(STG_OFF(StgRec, f378) == 0x378, stgrec_off_f378);
STATIC_ASSERT(STG_OFF(StgRec, f37A) == 0x37A, stgrec_off_f37A);
STATIC_ASSERT(STG_OFF(StgRec, f37C) == 0x37C, stgrec_off_f37C);
STATIC_ASSERT(STG_OFF(StgRec, f37E) == 0x37E, stgrec_off_f37E);
STATIC_ASSERT(STG_OFF(StgRec, f380) == 0x380, stgrec_off_f380);
STATIC_ASSERT(STG_OFF(StgRec, f382) == 0x382, stgrec_off_f382);
STATIC_ASSERT(STG_OFF(StgRec, f384) == 0x384, stgrec_off_f384);
STATIC_ASSERT(STG_OFF(StgRec, f386) == 0x386, stgrec_off_f386);
STATIC_ASSERT(STG_OFF(StgRec, f308) == 0x308, stgrec_off_f308);
STATIC_ASSERT(STG_OFF(StgRec, f32C) == 0x32C, stgrec_off_f32C);
STATIC_ASSERT(STG_OFF(StgRec, f330) == 0x330, stgrec_off_f330);
STATIC_ASSERT(STG_OFF(StgRec, f350) == 0x350, stgrec_off_f350);
STATIC_ASSERT(STG_OFF(StgRec, f352) == 0x352, stgrec_off_f352);
STATIC_ASSERT(STG_OFF(StgRec, f354) == 0x354, stgrec_off_f354);
STATIC_ASSERT(STG_OFF(StgRec, f35C) == 0x35C, stgrec_off_f35C);
STATIC_ASSERT(STG_OFF(StgRec, f35E) == 0x35E, stgrec_off_f35E);
STATIC_ASSERT(STG_OFF(StgRec, f360) == 0x360, stgrec_off_f360);
STATIC_ASSERT(STG_OFF(StgRec, f362) == 0x362, stgrec_off_f362);
STATIC_ASSERT(STG_OFF(StgRec, f364) == 0x364, stgrec_off_f364);
STATIC_ASSERT(STG_OFF(StgRec, f366) == 0x366, stgrec_off_f366);
STATIC_ASSERT(STG_OFF(StgRec, f368) == 0x368, stgrec_off_f368);
STATIC_ASSERT(STG_OFF(StgRec, f36A) == 0x36A, stgrec_off_f36A);
STATIC_ASSERT(STG_OFF(StgRec, f36B) == 0x36B, stgrec_off_f36B);
STATIC_ASSERT(STG_OFF(StgRec, f36C) == 0x36C, stgrec_off_f36C);
STATIC_ASSERT(STG_OFF(StgRec, f385) == 0x385, stgrec_off_f385);
STATIC_ASSERT(STG_OFF(StgRec, f387) == 0x387, stgrec_off_f387);
STATIC_ASSERT(STG_OFF(StgRec, f388) == 0x388, stgrec_off_f388);
STATIC_ASSERT(STG_OFF(StgRec, f38A) == 0x38A, stgrec_off_f38A);
STATIC_ASSERT(STG_OFF(StgRec, f38C) == 0x38C, stgrec_off_f38C);
STATIC_ASSERT(STG_OFF(StgRec, f38E) == 0x38E, stgrec_off_f38E);
STATIC_ASSERT(STG_OFF(StgRec, f38F) == 0x38F, stgrec_off_f38F);
STATIC_ASSERT(STG_OFF(StgRec, f395) == 0x395, stgrec_off_f395);
STATIC_ASSERT(STG_OFF(StgRec, f3B2) == 0x3B2, stgrec_off_f3B2);
STATIC_ASSERT(STG_OFF(StgRec, f3B4) == 0x3B4, stgrec_off_f3B4);
STATIC_ASSERT(STG_OFF(StgRec, f440) == 0x440, stgrec_off_f440);
STATIC_ASSERT(STG_OFF(StgRec, f4E0) == 0x4E0, stgrec_off_f4E0);
STATIC_ASSERT(STG_OFF(StgRec, f500) == 0x500, stgrec_off_f500);
STATIC_ASSERT(STG_OFF(StgRec, f568) == 0x568, stgrec_off_f568);
STATIC_ASSERT(STG_OFF(StgRec, f56A) == 0x56A, stgrec_off_f56A);
STATIC_ASSERT(STG_OFF(StgRec, f56C) == 0x56C, stgrec_off_f56C);
STATIC_ASSERT(STG_OFF(StgRec, f56E) == 0x56E, stgrec_off_f56E);
STATIC_ASSERT(STG_OFF(StgRec, f570) == 0x570, stgrec_off_f570);
#endif

/* A stage object's kind byte f02 selects its handler table. Use a per-kind record cast
 * at the kind-specific member expression (docs/record-kinds.md). */

/* st06 damage handlers: the owning actor record contains its hit/flag group.
 * Both f18 (the hit word) and f04 (flags) are accessed through
 * this declared group; no pointer is formed into an opaque byte tail. */
typedef struct StgDamageRec {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010
    STG_REC_0C4_GENERIC
    STG_REC_0CC
    STG_REC_180_GENERIC
    STG_REC_2C8
    STG_REC_308_EFFECT
    StgGrp328 group;
} StgDamageRec;
PS1_LAYOUT(StgDamageRec, 904);
STATIC_ASSERT(STG_OFF(StgDamageRec, group) == 0x328, stgdamage_group_offset);

/* The leash kind: a stage object that drifts near the ground (func_80108834 in st10) and turns back towards the home position
 * it took at spawn once it strays f0D units away (st10 Stg_leash_obj_init sets home, func_80108734 measures home_dist). The spawn
 * copies pos to home as one 8-byte record (unaligned word pair). The kind's table entry 0x4E
 * is reached through the scratchpad +0x58 dispatcher, which walks 0x3C0-byte slots. */
typedef struct StgLeashRec {
    STG_REC_HEAD
    s32 home_dist;  /* 0x350, Math_distance_3s16_rec(&pos, &home) >> 7 */
    STG_REC_354
    StgPos home;    /* 0x364, pos at spawn */
} StgLeashRec;
PS1_LAYOUT(StgLeashRec, 0x36C);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(StgLeashRec, home_dist) == 0x350, stgleashrec_off_home_dist);
STATIC_ASSERT(STG_OFF(StgLeashRec, home) == 0x364, stgleashrec_off_home);
#endif

/* The child-link kind (st0e kind 7 of St0e_object_subtype_handlers; st13 and st14 copies): its update (st0e Stg_switch_gate_frame_update) runs the states
 * D_8011068C (st13 St13_switch_gate_handlers, st14 St14_switch_gate_states). State 0, Stg_obj_init_child, creates a child object and stores its address at
 * 0x48 as one word; state 1 (st0e Stg_scene_flag_wait_and_shrink) reads that word back and sets the child's f08. */
typedef struct StgChildLinkRec {
    STG_REC_HEAD_PREFIX
    u8 f0F;         /* 0x0F */
    STG_REC_010_A
    u32 child;      /* 0x48, address of the child object (a StgRec) */
} StgChildLinkRec;
PS1_LAYOUT(StgChildLinkRec, 0x4C);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(StgChildLinkRec, child) == 0x48, stgchildlinkrec_off_child);
#endif

/* The turning-gate kind (st0e kind 0 of St0e_object_subtype_handlers; st13 and st14 copies), an 0x50-byte actor (Pool_classE0_records pool): its state 0
 * (st0e Stg_init_entry_object) stores 0 at +0x30 and +0x34 and the heading f0F << 24 >> 20 at +0x32, passes +0x30 to RotMatrixYXZ as an
 * SVECTOR, and later stores a ground height word at +0x2C; the f09 handlers (D_80110630) read the heading at +0x32 back. */
typedef struct StgTurnGate2C {
    u32 ground_y;   /* +0x0 (0x2C) */
    SVECTOR rot;    /* +0x4 (0x30): rot.vy the heading */
} StgTurnGate2C;
typedef struct StgTurnGateRec {
    STG_REC_HEAD_PREFIX
    u8 heading_byte;         /* 0x0F */
    STG_REC_010_B
    StgTurnGate2C gate; /* 0x2C */
} StgTurnGateRec;
/* Unused retry view for the P-Q2 (b) matrix/gate overlap. P123 remains FUNCTIONAL pending a padding-store ruling. The orchestrator chose a sibling
 * because PS1 cc1 rejects anonymous members and [P2] freezes the wait-player bodies.
 * The entry initialization also writes the last rotation word, including MATRIX padding. */
typedef struct StgTurnGateMatrixRec {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    s32 f10;
    s16 x, y;
    union {
        MATRIX m;
        struct {
            s16 z, w;
            s32 f1C;
            u32 f20, f24, f28;
            StgTurnGate2C gate;
        } fields;
    } view;
} StgTurnGateMatrixRec;
PS1_LAYOUT(StgTurnGateMatrixRec, sizeof(StgTurnGateRec));
PS1_LAYOUT(StgTurnGate2C, 0xC);
PS1_LAYOUT(StgTurnGateRec, 0x38);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(StgTurnGateMatrixRec, view.m) == STG_OFF(StgTurnGateRec, pos.z), stgturngatematrixrec_off_m);
STATIC_ASSERT(STG_OFF(StgTurnGateMatrixRec, view.fields.gate) == STG_OFF(StgTurnGateRec, gate), stgturngatematrixrec_off_gate);
STATIC_ASSERT(STG_OFF(StgTurnGateRec, gate) == 0x2C, stgturngaterec_off_gate);
#endif

/* A kind that copies one of f180[0..2] into +0xC4 as one eight-byte SVECTOR copy: the st0a/st0c/st10/st11 shooters and their
 * walking kin. The reader of those +0xC4 positions is Actor_probe_target_direction (it subtracts the record's +0xC4/+0xC6/+0xC8 from the
 * player's); the walker (st0a Stg_turning_actor_check_attack) calls it right after the f180[0] copy. The probe Actor_probe_player_direction these kinds also call
 * reads the positions at +0x14/+0x16/+0x18 instead and writes its turned offset through its fourth argument, not at +0xC4. */
typedef struct StgProbeRec {
    STG_REC_HEAD_PREFIX
    u8 f0F;         /* 0x0F */
    STG_REC_010
    SVECTOR probe;  /* 0xC4, the position Actor_probe_target_direction reads (a copy of one of f180[0..2]) */
    STG_REC_0CC
    STG_REC_180_GENERIC
    STG_REC_2C8
    STG_REC_308
} StgProbeRec;
PS1_LAYOUT(StgProbeRec, 0x350);

/* Sprite coordinates and shape bytes of kind 6 in the scratchpad +0x60 pool. */
typedef struct StgEffectMotionRec {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010_A
    STG_REC_048_GENERIC
    s16 f4C;
    STG_REC_04E_TO_090
    s16 effect_x;
    s16 effect_y;
    s16 effect_z;
    u8 shape_u;
    u8 shape_v;
} StgEffectMotionRec;
PS1_LAYOUT(StgEffectMotionRec, 0x98);
STATIC_ASSERT(STG_OFF(StgEffectMotionRec, effect_x) == 0x90, effect_motion_x);
STATIC_ASSERT(STG_OFF(StgEffectMotionRec, effect_y) == 0x92, effect_motion_y);
STATIC_ASSERT(STG_OFF(StgEffectMotionRec, effect_z) == 0x94, effect_motion_z);
STATIC_ASSERT(STG_OFF(StgEffectMotionRec, shape_u) == 0x96, effect_motion_u);
STATIC_ASSERT(STG_OFF(StgEffectMotionRec, shape_v) == 0x97, effect_motion_v);

/* Kind 0x37 in st14 and st1d uses three colour bytes and a sound latch at 0x64..0x67. */
typedef struct {
    StgPos position;
    u32 damage;
} StgVariantHit;

typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010_A
    STG_REC_048_GENERIC
    s16 f4C;
    STG_REC_04E_TO_064
    u8 colour_r;
    u8 colour_g;
    u8 colour_b;
    u8 sound_latch;
    STG_REC_068_TO_090
    STG_REC_090_GENERIC
    s32 fC4;
    u16 descriptor_flags;
    u8 fCA;
    u8 padCB[0x1];
    STG_REC_0CC
    STG_REC_180_GENERIC
    STG_REC_2C8
    STG_REC_308_HEAD
    StgVariantHit hit;
} StgVariantRec;
PS1_LAYOUT(StgVariantRec, 0x354);
STATIC_ASSERT(STG_OFF(StgVariantRec, colour_r) == 0x64, stgvariant_off_colour);
STATIC_ASSERT(STG_OFF(StgVariantRec, sound_latch) == 0x67, stgvariant_off_sound);
STATIC_ASSERT(STG_OFF(StgVariantRec, descriptor_flags) == 0xC8, stgvariant_off_flags);
STATIC_ASSERT(STG_OFF(StgVariantRec, hit) == 0x348, stgvariant_off_hit);
STATIC_ASSERT(STG_OFF(StgVariantHit, damage) == 8, stgvariant_hit_off_damage);

/* Kind 0x13 in st09 and st0e. The hit timer and target heading are independent halfwords. */
typedef struct {
    u8 phase;
    u8 turn_direction;
    u16 wander_timer;
    u16 pause_timer;
    u16 approach_timer;
    u16 hit_countdown;
    s16 target_heading;
    u8 chase[0x10]; /* chase record passed to Chase_step_toward_player */
    s32 chase_result;
    u32 ground_flags;
    StgPos hit_position;
    u32 hit;
    u32 fFC;
    SVECTOR hit_bearing;
    u16 proximity_flags;
    s16 turn_step;
} StgTurnMotionCC;

typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010
    STG_REC_0C4_GENERIC
    StgTurnMotionCC motion;
} StgTurnMotionRec;

PS1_LAYOUT(StgTurnMotionRec, 0x10C);
STATIC_ASSERT(STG_OFF(StgTurnMotionRec, motion) == 0xCC, turn_motion_off_motion);
STATIC_ASSERT(STG_OFF(StgTurnMotionRec, motion.hit_countdown) == 0xD4, turn_motion_off_hit_countdown);
STATIC_ASSERT(STG_OFF(StgTurnMotionRec, motion.target_heading) == 0xD6, turn_motion_off_target_heading);
STATIC_ASSERT(STG_OFF(StgTurnMotionRec, motion.ground_flags) == 0xEC, turn_motion_off_ground_flags);
STATIC_ASSERT(STG_OFF(StgTurnMotionRec, motion.hit_bearing) == 0x100, turn_motion_off_hit_bearing);
STATIC_ASSERT(STG_OFF(StgTurnMotionRec, motion.proximity_flags) == 0x108, turn_motion_off_proximity_flags);

/* The shooter's 0x308..0x36F as one region (the handlers keep its address in a register and reach the burst bytes from it):
 * the generic fields to 0x347, the shooter's own probe vectors at 0x348..0x363 (the kind's state table D_801161BC in st0a:
 * the init Stg_shooter_init stores the word at 0x348 and the halfwords at 0x34C/0x34E/0x350; Stg_track_player_pitch reads and refreshes the word; no
 * handler of the kind reads 0x352..0x363), then the generic 0x364.., then the shooter's own bytes at 0x36C..0x36E. */
typedef struct StgShooter308 {
    STG_REC_308_HEAD
    s32 prev_f80;   /* 0x40 (StgRec 0x348), f80 as of the previous update: set at init (Stg_shooter_init: sw 0x348); Stg_track_player_pitch
                     * compares f80 with it and stores the current f80 back before it returns */
    SVECTOR probe_shift; /* 0x44 (StgRec 0x34C), Actor_probe_player_direction's third argument: vx/vy/vz = 2, 9, 4 from Stg_shooter_init */
    VECTOR probe_offset; /* 0x4C (StgRec 0x354), Actor_probe_player_direction's fourth argument: the three words of the turned offset it writes */
    STG_REC_364_GENERIC
    s8 cooldown;    /* 0x64 (StgRec 0x36C), counts down to 0 before the next probe may start a burst */
    s8 burst;       /* 0x65 (StgRec 0x36D), shots left in the burst (3 at the start) */
    u8 countdown;   /* 0x66 (StgRec 0x36E), frames to the next shot (0x46 after a shot) */
    u8 f36F;        /* 0x67 (StgRec 0x36F) */
} StgShooter308;
PS1_LAYOUT(StgShooter308, 0x68);

/* The shooter kind of st0a, st0c, st10 and st11 (the burst handlers Stg_shooter_fire / Stg_shooter_wait_next_shot in st0a): the probe at
 * +0xC4 and the burst region at +0x308. */
typedef struct StgShooterRec {
    STG_REC_HEAD_PREFIX
    u8 f0F;         /* 0x0F */
    STG_REC_010
    SVECTOR probe;  /* 0xC4, as StgProbeRec */
    STG_REC_0CC
    STG_REC_180_GENERIC
    STG_REC_2C8
    StgShooter308 shooter; /* 0x308 */
} StgShooterRec;
PS1_LAYOUT(StgShooterRec, 0x370);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(StgProbeRec, probe) == 0xC4, stgproberec_off_probe);
STATIC_ASSERT(STG_OFF(StgProbeRec, f180) == 0x180, stgproberec_off_f180);
STATIC_ASSERT(STG_OFF(StgShooterRec, probe) == 0xC4, stgshooterrec_off_probe);
STATIC_ASSERT(STG_OFF(StgShooterRec, shooter) == 0x308, stgshooterrec_off_shooter);
STATIC_ASSERT(STG_OFF(StgShooter308, prev_f80) == 0x40, stgshooter308_off_prev_f80);
STATIC_ASSERT(STG_OFF(StgShooter308, probe_shift) == 0x44, stgshooter308_off_probe_shift);
STATIC_ASSERT(STG_OFF(StgShooter308, probe_offset) == 0x4C, stgshooter308_off_probe_offset);
STATIC_ASSERT(STG_OFF(StgShooterRec, shooter.probe_shift) == 0x34C, stgshooterrec_off_probe_shift);
STATIC_ASSERT(STG_OFF(StgShooterRec, shooter.probe_offset) == 0x354, stgshooterrec_off_probe_offset);
STATIC_ASSERT(STG_OFF(StgShooter308, f366) == 0x5E, stgshooter308_off_f366);
STATIC_ASSERT(STG_OFF(StgShooter308, countdown) == 0x66, stgshooter308_off_countdown);
#endif

/* STG_SET_SCALEZ_COLOUR(rec, z, colour): sets the scale z (f15C) and the colour (f15E) of a StgRec together. The
 * original writes the pair as one word store (low half z, high half colour); the user's ruling of 2026-11-07
 * (docs/lane-rules.md) allows this one named macro in MATCHING code, with the cast only here. PS1 (also PERMUTER and
 * M2CTX, which parse the plain C): the word store; PC: two plain u16 stores. z and colour must fit in 16 bits. A
 * hand-written cast word store or a union at +0x15C stays refused (devicelint D14). */
#ifdef VERSION_PC
#define STG_SET_SCALEZ_COLOUR(rec, z, colour) ((rec)->f15C = (z), (rec)->f15E = (colour))
#else
#define STG_SET_SCALEZ_COLOUR(rec, z, colour) (*(u32 *)&(rec)->f15C = (u32)(z) | ((u32)(colour) << 16))
#endif

/* STG_SET_HALF_PAIR / STG_SET_BYTE_PAIR: the stage names of PS1_SET_HALF_PAIR / PS1_SET_BYTE_PAIR (include/ps1ops.h;
 * ruling of 2026-11-08, limits there). Hand-written cast stores stay refused (devicelint D14). */
#define STG_SET_HALF_PAIR(lo_field, hi_field, lo, hi) PS1_SET_HALF_PAIR(lo_field, hi_field, lo, hi)
#define STG_SET_BYTE_PAIR(lo_field, hi_field, lo, hi) PS1_SET_BYTE_PAIR(lo_field, hi_field, lo, hi)

/* The stage names of the four-field and computed-pair macros, of the three-field computed word and of the byte-pair read
 * (include/ps1ops.h; rulings of 2026-11-10, limits there). */
#define STG_SET_BYTE_QUAD(f0, f1, f2, f3, v0, v1, v2, v3) PS1_SET_BYTE_QUAD(f0, f1, f2, f3, v0, v1, v2, v3)
#define STG_SET_HALF_BYTE_BYTE(h0, b2, b3, v0, v2, v3) PS1_SET_HALF_BYTE_BYTE(h0, b2, b3, v0, v2, v3)
#define STG_SET_BYTE_BYTE_HALF(b0, b1, h2, v0, v1, v2) PS1_SET_BYTE_BYTE_HALF(b0, b1, h2, v0, v1, v2)
#define STG_SET_HALF_PAIR_WORD(lo_field, hi_field, word) PS1_SET_HALF_PAIR_WORD(lo_field, hi_field, word)
#define STG_SET_BYTE_PAIR_HALF(lo_field, hi_field, half) PS1_SET_BYTE_PAIR_HALF(lo_field, hi_field, half)
#define STG_GET_BYTE_PAIR_HALF(lo_field, hi_field) PS1_GET_BYTE_PAIR_HALF(lo_field, hi_field)
#define STG_SET_HALF_BYTE_BYTE_WORD(h0, b2, b3, word) PS1_SET_HALF_BYTE_BYTE_WORD(h0, b2, b3, word)

/* The four box halfwords of an actor slot at +0x318 of the record (f4 is StgRec f31C, f6 is f31E; PS1-layout). */
typedef struct { s16 x, y, z, f6; } StgBox318;
PS1_LAYOUT(StgBox318, 8);

/* A 0x14-byte record set up from two tables indexed by the second argument (st06's sub-record at 0x4E0; PS1-layout: offsets in the comments). */
typedef struct {
    s16 f00;        /* 0x00 */
    s16 f02;        /* 0x02 */
    s16 f04;        /* 0x04 */
    s16 f06;        /* 0x06 */
    s16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A */
    s32 f0C;        /* 0x0C */
    s32 f10;        /* 0x10 */
} StgTabRec;
STATIC_ASSERT(sizeof(StgTabRec) == 0x14, stgtabrec_size);

/* The non-script views of StgTabRec's bytes (m7-frenb1, plan 2 row P2: the StgTabRec split; PS1-layout). StgTabRec itself stays the
 * script-pair cursor view (Stg_init_script_pair_cursor and its steppers). Same layout and placeholder members as StgTabRec. */
/* The oscillation state at +0x348 of the record (st0b St0b_init_oscillating_actor writes it, st0b and st0d Stg_step_oscillating_actor
 * read it: f00 the speed, f02 the amplitude, f04 the period, f06 the yaw step, f08 the phase, f0A the base height). */
typedef struct { s16 f00, f02, f04, f06, f08, f0A; s32 f0C, f10; } StgOscTab;
PS1_LAYOUT(StgOscTab, sizeof(StgTabRec));
/* st06 St06_init_scene_actor_flight's sub-record (its third argument): f00 cleared, f02 the probed height. */
typedef struct { s16 f00, f02, f04, f06, f08, f0A; s32 f0C, f10; } St06FlightTab;
PS1_LAYOUT(St06FlightTab, sizeof(StgTabRec));
/* st09 Stg_turn_to_box_midpoint's sub-record at +0x4E0 (flags, countdown and reset fields). */
typedef struct { s16 f00, f02, f04, f06, f08, f0A; s32 f0C, f10; } St09TurnTab;
PS1_LAYOUT(St09TurnTab, sizeof(StgTabRec));
/* (st13 Stg_actor_chaser_frame_update keeps StgTabRec: its FAKEMATCH body is the promoted one; m7-frenb1fix2.) */
/* st17 St17_step_point_5_spawn_pair's sub-record at +0x4E0: f04 the countdown, f06 the point of the four-position cycle. */
typedef struct { s16 f00, f02, f04, f06, f08, f0A; s32 f0C, f10; } St17SpawnCycle;
PS1_LAYOUT(St17SpawnCycle, sizeof(StgTabRec));
/* st1b's flutter talk actor sub-record at +0x4E0 (f00 set to 2, f0A the heading). */
typedef struct { s16 f00, f02, f04, f06, f08, f0A; s32 f0C, f10; } St1bFlutterTab;
PS1_LAYOUT(St1bFlutterTab, sizeof(StgTabRec));

/* The three bytes at +0x64 of the record (the same bytes as StgRec's f64 and the low half of f66; PS1-layout), set or tested one at a time by the
 * handlers that keep a pointer to them in a saved register. */
typedef struct {
    s8 red;          /* 0x00 */
    s8 green;          /* 0x01 */
    s8 blue;          /* 0x02 */
} StgBytes64;
PS1_LAYOUT(StgBytes64, 3);

/* The tail of the record as the handlers that address it from +0x348 see it (PS1-layout: offsets from 0x348 in the comments; the same bytes as
 * StgRec's f350, f352, f35C, f35E, f360, f362 and f366, which the compiler reaches through the sub pointer already in a register). */
typedef struct {
    u8 pad0[0x8];
    s16 countdown;         /* 0x08 (StgRec f350) */
    u16 home_heading;         /* 0x0A (StgRec f352) */
    u32 fC;         /* 0x0C (StgRec f354, the word over its x and y) */
    s16 centre_z;   /* 0x10 (StgRec f354.z): the z of the wander centre, f16 its half extent (Stg_wander_walk in 18 overlays, lh; m7-subrechdr1) */
    u8 pad12[2];
    s16 f14;        /* 0x14 (StgRec f35C) */
    s16 f16;        /* 0x16 (StgRec f35E) */
    s16 f18;        /* 0x18 (StgRec f360) */
    s16 f1A;        /* 0x1A (StgRec f362) */
    u8 pad1C[0x2];
    u16 f1E;        /* 0x1E (StgRec f366) */
} StgSubTail;
STATIC_ASSERT(sizeof(StgSubTail) == 0x20, stgsubtail_size);

/* The two words over StgRec f35C/f35E and f360/f362 (0x35C and 0x360) as st09 St09_init_ground_offset_actor clears them with word stores (sw 0x35C, sw 0x360):
 * reach them as ((StgWords35C *)((u8 *)r + 0x35C))->w0 and ->w4, tagged PS1-layout (a cast of &r->f35C reads past that s16). */
typedef struct {
    u32 w0;         /* 0x00 (StgRec 0x35C: f35C, f35E) */
    u32 w4;         /* 0x04 (StgRec 0x360: f360, f362) */
} StgWords35C;
PS1_LAYOUT(StgWords35C, 8);

/* StgRec's 16.16 position words f1C, f20 and f24 (record bytes 28..39) seen as six halfwords, as the stage code reads the integer
 * part of each with one lhu at record byte 30, 34 or 38 (WORDVIEW-Q2 (a), m7-wordview2): reach them as
 * ((StgRecPosHalves *)r)->f1C_hi, a view cast over the owner record r (never over a member), tagged PS1-layout. _hi is the
 * integer part, _lo the low half (the fraction; the effect records keep a u16 size or counter there: lhu, m7-wordview5).
 * Byte 230 is the high half of StgRec's fE4 word, an s16 the hoverer and cell-sequence code read with lh (m7-wordview5);
 * a halfword access of another width or sign stays raw. The PC build is little-endian like the PS1, so the halves sit
 * where they do on the PS1. Offsets are decimal: this header is at the hygiene hex-literal cap. */
typedef struct {
    u8 pad00[28];   /* StgRec bytes 0..27, not viewed here */
    u16 f1C_lo;     /* byte 28 (StgRec f1C, low half) */
    u16 f1C_hi;     /* byte 30 (StgRec f1C, high half) */
    u16 f20_lo;     /* byte 32 (StgRec f20, low half) */
    u16 f20_hi;     /* byte 34 (StgRec f20, high half) */
    u16 f24_lo;     /* byte 36 (StgRec f24, low half) */
    u16 f24_hi;     /* byte 38 (StgRec f24, high half) */
    u8 pad40[190];  /* StgRec bytes 40..229, not viewed here */
    s16 fE4_hi;     /* byte 230 (StgRec fE4, high half) */
} StgRecPosHalves;
PS1_LAYOUT(StgRecPosHalves, 232);
#ifndef VERSION_PC /* each low half starts its StgRec word, each high half sits 2 bytes into it (the PS1 build checks it, as above) */
STATIC_ASSERT(STG_OFF(StgRecPosHalves, f1C_hi) == STG_OFF(StgRec, f1C) + 2, stgrecposhalves_f1C);
STATIC_ASSERT(STG_OFF(StgRecPosHalves, f20_hi) == STG_OFF(StgRec, f20) + 2, stgrecposhalves_f20);
STATIC_ASSERT(STG_OFF(StgRecPosHalves, f24_hi) == STG_OFF(StgRec, f24) + 2, stgrecposhalves_f24);
STATIC_ASSERT(STG_OFF(StgRecPosHalves, f1C_lo) == STG_OFF(StgRec, f1C), stgrecposhalves_f1C_lo);
STATIC_ASSERT(STG_OFF(StgRecPosHalves, f20_lo) == STG_OFF(StgRec, f20), stgrecposhalves_f20_lo);
STATIC_ASSERT(STG_OFF(StgRecPosHalves, f24_lo) == STG_OFF(StgRec, f24), stgrecposhalves_f24_lo);
STATIC_ASSERT(STG_OFF(StgRecPosHalves, fE4_hi) == STG_OFF(StgRec, fE4) + 2, stgrecposhalves_fE4);
#endif

/* Three StgRec words that stage code moves whole, with one lw or sw over a pair of halfword members (m7-wordview4, census3 (c)
 * rows 3, 5 and 6): byte 68 over vel_x/vel_y (in some actor kinds a record address, a flag number or a map tile), byte 188
 * over fBC/fBE (a flag mask), byte 884 over f374/f376 (an object address, followed with PS1_P: C1). Reach them as
 * ((StgRecWords *)r)->w374, a view cast over the owner record r (never over a member), tagged PS1-layout; the u32 members
 * serve u32 accesses only (an s32 or halfword access stays raw). Offsets are decimal: this header is at the hygiene
 * hex-literal cap. */
typedef struct {
    u8 pad00[68];   /* StgRec bytes 0..67, not viewed here */
    u32 w44;        /* byte 68 (StgRec vel_x, vel_y) */
    u8 pad72[116];  /* StgRec bytes 72..187 */
    u32 wBC;        /* byte 188 (StgRec fBC, fBE) */
    u8 pad192[692]; /* StgRec bytes 192..883 */
    u32 w374;       /* byte 884 (StgRec f374, f376) */
} StgRecWords;
PS1_LAYOUT(StgRecWords, 888);
#ifndef VERSION_PC /* each word starts at its StgRec halfword pair (the PS1 build checks it, as above) */
STATIC_ASSERT(STG_OFF(StgRecWords, w44) == STG_OFF(StgRec, vel_x), stgrecwords_w44);
STATIC_ASSERT(STG_OFF(StgRecWords, wBC) == STG_OFF(StgRec, fBC), stgrecwords_wBC);
STATIC_ASSERT(STG_OFF(StgRecWords, w374) == STG_OFF(StgRec, f374), stgrecwords_w374);
#endif

/* The record tail from +0x348 as st0e St0e_step_spawned_child_actor and the per-frame step family (st14 Stg_actor_update, st09 Stg_actor_update, st1a
 * Stg_actor_update) use it: the 0x10-byte chase record that Chase_step_toward_player (Chase_step_toward_player_with_yaw) advances, then the
 * word at 0x358 that keeps the step's result (PS1-layout: offsets from 0x348; reach it as (StgChase348 *)((u8 *)r + 0x348)). */
typedef struct {
    u8 chase[0x10]; /* 0x00 (StgRec 0x348..0x357), the chase record */
    s32 hit;        /* 0x10 (StgRec 0x358), Chase_step_toward_player's result */
} StgChase348;
PS1_LAYOUT(StgChase348, 0x14);

/* The four halfwords at 0x308..0x30F (StgRec f308, f30A, f30C, f30E) as one group, as the F164 step handlers (st09 Stg_interactive_object_talk,
 * st1d Stg_interactive_object_talk) reach it from one base held in a register (PS1-layout: offsets from 0x308; reach it as
 * (StgHalves308 *)((u8 *)r + 0x308)). */
typedef struct {
    u16 f0;         /* 0x00 (StgRec f308) */
    u16 f2;         /* 0x02 (StgRec f30A) */
    s16 f4;         /* 0x04 (StgRec f30C) */
    s16 f6;         /* 0x06 (StgRec f30E) */
} StgHalves308;
PS1_LAYOUT(StgHalves308, 8);

/* StgSubTail extended through the 8-byte bearing record at +0x1C that Bearing_turn_quadrant reads (PS1-layout; st0c and st10 use it). */
typedef struct {
    u8 pad0[0x8];
    s16 f8;         /* 0x08 */
    u16 flinch_damage;         /* 0x0A */
    u8 padC[0x8];
    s16 f14;        /* 0x14 */
    s16 f16;        /* 0x16 */
    s16 f18;        /* 0x18 */
    u8 pad1A[0x4];
    u16 f1E;        /* 0x1E */
    u32 tail20;     /* 0x20 */
} StgDamageTail;
STATIC_ASSERT(sizeof(StgDamageTail) == 0x24, stgdamagetail_size);

/* The whole tail of the record from +0x348 to its end (PS1-layout, 0x3C bytes: record offsets 0x348..0x383): the StgSub group at the start and, at +0x38, the
 * address of the linked object (a StgRec), where StgRec has the halfwords f380 and f382. The countdown handlers reach the address through this view. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 f2;          /* 0x02 */
    u8 cnt;         /* 0x03 */
    s16 timer;         /* 0x04 */
    s16 f6;         /* 0x06 */
    s16 f8;         /* 0x08 (StgRec f350) */
    s16 fA;         /* 0x0A (StgRec f352), a countdown (lh) */
    u8 padC[8];
    u32 hit_flags;  /* 0x14 (StgRec f35C and f35E as one word): the hit result word whose address the handlers pass to Nearobj_append_single;
                     * readers test its bits 25 and 29 or its low 24 bits (the damage taken); Stg_roamer_frame clears it
                     * (m7-subrechdr1: 18 reader functions, all lw) */
    u8 pad18[28];
    u32 f34;        /* 0x34 (StgRec f37C as one word), compared unsigned */
    union {
        u32 link;   /* 0x38, address of the linked object (a StgRec) */
        struct {
            s16 f380;   /* 0x38 (StgRec f380) */
            s16 f382;   /* 0x3A (StgRec f382) */
        } h;
    } u38;
} StgTail348;
PS1_LAYOUT(StgTail348, 0x3C);

/* The record tail from +0x348 up to the two bytes at 0x3C and 0x3D (StgRec 0x384 and f385) that Stg_actor_knockback_step (st0e) clears and sets after
 * its animation calls (PS1-layout: cast the record with (StgTail348B *)((u8 *)r + 0x348), tagged PS1-layout). */
typedef struct {
    u8 pad0[0x3C];
    u8 patrol_count;         /* 0x3C (StgRec 0x384) */
    u8 countdown;         /* 0x3D (StgRec f385) */
} StgTail348B;
PS1_LAYOUT(StgTail348B, 0x3E);

/* The hit group at +0xC4 (StgRec fC4): the floor-hit result word, then the hit mask word at +4 (StgRec 0xC8) whose byte 2 (StgRec fCA) holds
 * the flag bits (PS1-layout: cast the record with (StgHitC4 *)((u8 *)r + 0xC4), tagged PS1-layout). */
typedef struct {
    s32 contact_result;         /* 0x00 (StgRec fC4) */
    union {
        u32 w;      /* 0x04 (StgRec 0xC8), the mask word */
        struct {
            u8 pad0[0x2];
            u8 flags;   /* 0x06 (StgRec fCA) */
            u8 pad3[0x1];
        } b;
    } hit_mask;
} StgHitC4;
PS1_LAYOUT(StgHitC4, 8);

/* The sub-record at 0xCC as the handlers that keep its address in a register see it (PS1-layout: offsets from 0xCC in the comments, with the
 * StgRec offsets the same bytes have; cast the record with (StgSubCC *)((u8 *)r + 0xCC), tagged PS1-layout). The bytes at 0x25 and 0x26 (StgRec
 * 0xF1, 0xF2) are a counter pair the player-contact code of about 10 overlays keeps there. */
typedef struct {
    s32 cell_table;        /* 0x00 (StgRec fCC) */
    s32 f04;        /* 0x04 (fD0) */
    u8 pad08[0x2];
    s16 heading_target;        /* 0x0A (0xD6) */
    u8 pad0C[0x2];
    u8 cell;         /* 0x0E (0xDA) */
    u8 flags;         /* 0x0F (0xDB), flag bits */
    s16 f10;        /* 0x10 (0xDC) */
    s16 f12;        /* 0x12 (0xDE) */
    s16 f14;        /* 0x14 (0xE0) */
    s16 f16;        /* 0x16 (0xE2) */
    u8 pad18[0x4];
    u32 f1C;        /* 0x1C (fE8) */
    u8 pad20[0x5];
    u8 message_latched;         /* 0x25 (0xF1) */
    u8 message_index;         /* 0x26 (0xF2) */
} StgSubCC;
STATIC_ASSERT(sizeof(StgSubCC) == 0x28, stgsubcc_size); /* the last field ends at 0x27, rounded up to the word alignment */
#ifndef VERSION_PC /* as the StgRec offsets above */
STATIC_ASSERT(STG_OFF(StgSubCC, f12) == 0x12, stgsubcc_off_f12);
STATIC_ASSERT(STG_OFF(StgSubCC, f14) == 0x14, stgsubcc_off_f14);
STATIC_ASSERT(STG_OFF(StgSubCC, f16) == 0x16, stgsubcc_off_f16);
#endif

/* The scene record as the handlers that call through its script record (script_record, a table of handler addresses, PS1_FN) see it:
 * SceneRec (include/scenerec.h), one type since m7-frenb1 (plan 2 row P1); its countdown is `countdown`, its link30 slots[3]. */
typedef SceneRec StgHdlRec;

/* The same record seen by the st16 step handlers: SceneRec (m7-frenb1 P1); their step byte (+0x04) is `state`, the frame counter `countdown`. */
typedef SceneRec StgStepHdl;
typedef void StgStepFn(StgStepHdl *);

/* A handler called through StgHdlRec's table, with the record it was found in. */
typedef void StgHdlFn(StgHdlRec *);

/* An entry of the st10 message-scene cue table addressed by StgRec's fA4..fA7. */
typedef struct {
    u8 flag;        /* byte 0, 255 ends the table */
    u8 pad1[3];
    u32 handler;    /* byte 4, address of a StgHdlFn (PS1_FN) */
} StgCueEnt;
PS1_LAYOUT(StgCueEnt, 8);

/* The record whose byte at 0x89 a setter writes (PS1-layout; overlaps StgRec's f88, so it is its own type). */
typedef struct {
    u8 pad0[0x89];
    u8 f89;         /* 0x89 */
} StgRec89;
STATIC_ASSERT(sizeof(StgRec89) == 0x8A, stgrec89_size);

/* A record initialised from a table entry (PS1-layout). One initialiser sends the entry's word to +4 and clears / sets to -1
 * the three bytes from 0x0C, the other the word to +8 and the bytes from 0x0F (the two halves of one 0x14-byte record).
 * StgInitA and StgInitB are the names the two initialisers' prototypes use (m7-d16main1: once two views, now one type). */
typedef struct {
    s16 frame;        /* 0x00 */
    s16 anim_entry;        /* 0x02 */
    u32 first_script;        /* 0x04 */
    u32 second_script;        /* 0x08 */
    u8 first_value;          /* 0x0C */
    s8 first_previous;          /* 0x0D */
    u8 first_index;          /* 0x0E */
    u8 second_value;          /* 0x0F */
    s8 second_previous;         /* 0x10 */
    u8 second_index;         /* 0x11 */
    u8 shadow_on;         /* 0x12, script-state byte: st1a 8011323C / 8011341C */
    u8 pad13;
} StgInit;
STATIC_ASSERT(sizeof(StgInit) == 0x14, stginit_size);
#ifndef VERSION_PC /* as for StgRec above */
STATIC_ASSERT(STG_OFF(StgInit, second_script) == 0x08, stginit_off_f08);
STATIC_ASSERT(STG_OFF(StgInit, first_value) == 0x0C, stginit_off_fC);
STATIC_ASSERT(STG_OFF(StgInit, second_value) == 0x0F, stginit_off_fF);
STATIC_ASSERT(STG_OFF(StgInit, second_index) == 0x11, stginit_off_f11);
STATIC_ASSERT(STG_OFF(StgInit, shadow_on) == 0x12, stginit_off_f12);
#endif
typedef StgInit StgInitA;
typedef StgInit StgInitB;

/* The motion block of the same record, for the handlers that copy it as a whole (PS1-layout: offsets in the comments; StgRec's f38 and
 * f40 overlap fix2: f38 covers its y and z, f40 is its w). Seen copied as pos2 = pos, fix2 = fix and rot2 = rot. */
typedef struct {
    u8 flags;         /* 0x00, the record's flags byte (StgRec f00; mask 0x02 set by st1a's Main Gate handlers) */
    u8 pad01[0x13];
    StgPos pos;     /* 0x14 */
    StgPos32 fix;   /* 0x1C */
    StgPos pos2;    /* 0x2C */
    StgPos32 fix2;  /* 0x34 */
    StgPos32 ang;   /* 0x44, the angles as 16.16 (rot is their upper halves) */
    StgPos rot;     /* 0x54 */
    StgPos rot2;    /* 0x5C */
} StgMove;
STATIC_ASSERT(sizeof(StgMove) == 0x64, stgmove_size);

/* The head of the same motion block with pos and fix as arrays, for Math_round_fixed_to_s16 (main), which indexes its two arguments [0..2]
 * (PS1-layout view over the record, as Shl05Motion in shl_05). */
typedef struct {
    u8 pad0[0x14];
    StgPosArr pos;    /* 0x14 */
    StgPos32Arr fix;  /* 0x1C */
} StgMotionArr;
PS1_LAYOUT(StgMotionArr, 0x2C);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(StgMotionArr, pos) == 0x14, stgmotionarr_pos);
STATIC_ASSERT(STG_OFF(StgMotionArr, fix) == 0x1C, stgmotionarr_fix);
#endif
/* The effect dispatcher's tail at actor +0x348. The effect call consumes both
 * words at +0x14, including the second word at actor +0x360. */
typedef struct {
    struct { u16 flags, random; s16 f4, f6; } control; /* 0x00 */
    s16 f350;                                      /* 0x08 */
    u16 countdown;                                 /* 0x0a */
    StgPos shadow;                                 /* 0x0c */
    u32 effect_words[2];                           /* 0x14 */
    u8 pad1c[0x1a];
    s16 timer;                                     /* 0x36 */
} StgEffectStepTail;
PS1_LAYOUT(StgEffectStepTail, 0x38);
STATIC_ASSERT(STG_OFF(StgEffectStepTail, control.random) == 2, effectstep_random);
STATIC_ASSERT(STG_OFF(StgEffectStepTail, countdown) == 0xa, effectstep_countdown);
STATIC_ASSERT(STG_OFF(StgEffectStepTail, shadow) == 0xc, effectstep_shadow);
STATIC_ASSERT(STG_OFF(StgEffectStepTail, effect_words) == 0x14, effectstep_words);
STATIC_ASSERT(STG_OFF(StgEffectStepTail, timer) == 0x36, effectstep_timer);

/* Current and previous motion blocks with array storage for indexed callees. */
typedef struct {
    u8 pad0[0x14];
    StgPosArr pos;
    StgPos32Arr fix;
    StgPosArr pos2;
    StgPos32Arr fix2;
    StgPos32 ang;
    StgPos rot;
    StgPos rot2;
} StgMoveArr;
PS1_LAYOUT(StgMoveArr, 0x64);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(StgMoveArr, pos) == 0x14, stgmovearr_pos);
STATIC_ASSERT(STG_OFF(StgMoveArr, fix) == 0x1C, stgmovearr_fix);
STATIC_ASSERT(STG_OFF(StgMoveArr, pos2) == 0x2C, stgmovearr_pos2);
STATIC_ASSERT(STG_OFF(StgMoveArr, fix2) == 0x34, stgmovearr_fix2);
#endif

/* PL_WORK's fC4 position as an array, for Position_add_rotated_offset (main), which indexes its pos argument [0..2] (PS1-layout view over the player
 * work, as StgMotionArr). */
typedef struct {
    u8 pad0[0xC4];
    StgPosArr target_pos;    /* 0xC4 */
} PlWorkPosArr;
PS1_LAYOUT(PlWorkPosArr, 0xCC);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(PlWorkPosArr, target_pos) == 0xC4, plworkposarr_fc4);
#endif

/* StgRec's fourth f180 vector (0x198) as an array, for Math_compute_launch_pitch (main), which indexes its two position arguments [0..2]
 * (PS1-layout view over the record, as PlWorkPosArr). */
typedef struct {
    u8 pad0[0x198];
    StgPosArr launch_pos;   /* 0x198, f180[3] */
} StgRecVec3Arr;
PS1_LAYOUT(StgRecVec3Arr, 0x1A0);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(StgRecVec3Arr, launch_pos) == 0x198, stgrecvec3arr_f198);
#endif

/* The two bytes `state` (0x0A) and f0B of a StgRec as one halfword, for the handlers that clear both with one store (PS1-layout view over
 * the head of the record). */
typedef struct {
    u8 pad0[0x0A];
    u16 state_f0B;  /* 0x0A */
} StgStateHw;
STATIC_ASSERT(sizeof(StgStateHw) == 0x0C, stgstatehw_size);

/* The short-lived effect/spawn record the handlers fill in or age (PS1-layout: offsets in the comments; the slot of the 64-record pool
 * Pool_class80_records that Pool_take_small_effect returns, 0x48 bytes; only the fields seen are named). */
typedef struct {
    u8 flag;       /* 0x00 */
    u8 pool_id; /* Byte 1: pool class and slot index, set by Pool_reset_actor_pools. */
    u8 kind;         /* 0x02 */
    u8 f3;         /* 0x03 */
    u8 pad4[0x2];
    u8 mask;        /* 0x06 */
    u8 pad7;
    u8 f08;        /* 0x08 */
    u8 f09;        /* 0x09 */
    u8 f0A;        /* 0x0A */
    u8 f0B;        /* 0x0B */
    u8 f0C;        /* 0x0C */
    u8 f0D;        /* 0x0D */
    u8 f0E;        /* 0x0E */
    s8 f0F;        /* 0x0F */
    u8 pad10[0x4];
    u32 f14;       /* 0x14 */
    s32 f18;       /* 0x18 */
    s16 f1C;       /* 0x1C */
    s16 f1E;       /* 0x1E */
    s16 f20;       /* 0x20 */
    u8 f22;        /* 0x22 */
    u8 f23;        /* 0x23 */
    s16 f24;       /* 0x24 */
    u16 f26;       /* 0x26 */
    s32 f28;       /* 0x28 */
    u32 f2C;       /* 0x2C */
    u32 f30;       /* 0x30 */
    u32 f34;       /* 0x34 */
    StgPos pos;    /* 0x38 */
    u32 f40;       /* 0x40 */
    u32 anchor;    /* 0x44, address (PS1_P) of the StgPos an attached effect follows: st17 St17_emit_sparks_below and
                    * St17_emit_sparks_negative_z read it (lw), Stg_update_attachment_spawns stores it (m7-subrechdr2) */
} StgFx;
STATIC_ASSERT(sizeof(StgFx) == 0x48, stgfx_end); /* the slot size of the pool Pool_take_small_effect hands out */

/* The 0x24-byte pool record that Pool_take_classC0_object hands out (16 slots; not the 0x48-byte StgFx pool), as the spawners that fill it see the word at 0x1C: the
 * address of a HED node (Stage_hed_find_node's result) (PS1-layout, 0x24 bytes). */
typedef struct {
    u8 flag;       /* 0x00 */
    u8 pool_id; /* Byte 1: pool class and slot index, set by Pool_reset_actor_pools. */
    u8 kind;         /* 0x02 */
    u8 f3;         /* 0x03 */
    u8 pad4[0x2];
    u8 mask;        /* 0x06 */
    u8 pad7;
    u8 pad08[0x4];
    u8 f0C;        /* 0x0C */
    u8 f0D;        /* 0x0D */
    u8 pad0E;
    u8 f0F;        /* 0x0F */
    u8 pad10[0xC];
    u32 hed_node;       /* 0x1C, address of a HED node */
    u8 pad20[0x4];
} StgFxNode;
PS1_LAYOUT(StgFxNode, 0x24);
#ifndef VERSION_PC /* as the StgRec offsets above */
STATIC_ASSERT(STG_OFF(StgFxNode, hed_node) == 0x1C, stgfxnode_f1c);
#endif

/* A stage-object handler: the per-state/per-kind tables of an overlay's object dispatchers (selected by a record byte) call it on the record. */
typedef void StgFn(StgRec *);

/* An effect handler: the per-kind tables an overlay's effect dispatcher selects from (by byte +3) call it on the effect record. */
typedef void StgFxFn(StgFx *);

/* A stage-object handler that is also handed the address of the record's word at 0x88 (the second argument). */
typedef void StgFn2(StgRec *, s32 *);

/* A handler that is also handed a second record (st1a's St1a_actor_track_cue_handlers: the dispatcher func_801124D0 passes its own two arguments on). */
typedef void StgFnRec2(StgRec *, StgRec *);

/* A handler of a per-state table whose caller keeps the record in a0 and hands two more records on in a1 and a2 (st1a's D_80132200 and D_80132208: the dispatcher passes its own three arguments on). */
typedef void StgFnRec3(StgRec *, StgRec *, StgRec *);

/* Main's allocator of effect records (src/main/game_8001F23C.c defines it as returning u8 *): cast the result to StgFx *. */
u8 *Pool_take_small_effect(void);
/* The same allocator's other entry (takes the first free slot of a 16-slot pool of 0x24-byte records; src/main/game_8001F23C.c). */
u8 *Pool_take_classC0_object(void);

#endif /* OVL_STGREC_H */
