#ifndef PLWORK_H
#define PLWORK_H

#include "common.h"
#include "ps1ptr.h"
#include "stgpos.h"
#include "psyq/libgte.h"

/* The last 0x100 bytes of the player's record (0x4F4..0x5F3), one sub-record because the save image copies all of it (eight 32-byte blocks). */
typedef struct {
    u8 words[0x8];  /* 0x4F4, the per-player words (8 bytes per slot, actorhelpers.h) */
    s8 f4FC;        /* 0x4FC, signed: indexes tables (Projectile_homing_texture_words, Projectile_homing_radius_table) */
    s8 f4FD;        /* 0x4FD, signed: capped at 7 with the other three by Buster_levels_rebuild */
    s8 f4FE;        /* 0x4FE, signed: indexes Projectile_homing_speed_table */
    s8 f4FF;        /* 0x4FF */
    u8 pad500[0x1E];
    s8 f51E;        /* 0x51E, signed: byte 2 of weapon slot 5, the level the support screen's enhancement raises (src/ovl/support/support_screen.c, step 8); indexes shl_05's eight-row D_80089C6C (velocity scale) */
    u8 pad51F[0x1D];
    s8 attachment_level;        /* 0x53C (record offset), signed: shl_09's attachment level (indexes Shl09_attachment_offsets / _scales / _radii) */
    u8 pad53D[0xB7];
} PlTail;
PS1_LAYOUT(PlTail, 0x100);

/* One unsigned byte of Player_work at a constant offset. Use only where the
 * typed PL_WORK view changes codegen and a byte match needs this exact access.
 * This is the only allowed byte-offset form. Bare Player_work[n] remains banned
 * in .c files (HARDHAND5-Q1 (a), user 2026-12-15). */
#define PLW_U8(off) Player_work[off]

/* The player's actor record at Player_work (0x800B51B0, 0x5F4 bytes; CLAUDE.md "Key facts"; PL_WORK is Capcom's name for the type, docs/naming.md).
 * main's code treats Player_work as two records 0x5F4 apart (a second player slot).
 *
 * One declaration for main and every overlay: a byte array, as before (an aggregate here would change how main's -G0 and small-extern
 * addressing sees it), and the typed record is a view of it: `PL_WORK *pl = (PL_WORK *)Player_work;`. Never spell a field of it as
 * `Player_work + n` when a name below covers it, and never as a symbol of its own (Player_work_pos etc. are other symbols, playerpos.h).
 *
 * PS1-layout: offsets in the comments. The first 0x64 bytes are the same "mover" part as StgRec's (stgrec.h StgMove). Only the fields
 * the code reads or writes are named; the gaps are padding. */
typedef struct {
    u8 f00;         /* 0x00, flag bits (bit 1 is set and cleared by the stage code) */
    u8 pad01[0x5];
    u8 f06;         /* 0x06, flag bits (|= 3 when the player is placed) */
    u8 pad07[0x1];
    u8 kind;        /* 0x08 */
    u8 f09;         /* 0x09 */
    u8 f0A;         /* 0x0A */
    u8 f0B;         /* 0x0B, cleared with kind/f09/f0A */
    u8 f0C;         /* 0x0C */
    u8 f0D;         /* 0x0D */
    s8 f0E;         /* 0x0E, signed countdown in st03 */
    u8 f0F;         /* 0x0F, cleared with f0C/f0D/f0E */
    u8 pad10[0x4];
    StgPos pos;     /* 0x14 */
    StgPos32 fix;   /* 0x1C */
    StgPos pos2;    /* 0x2C */
    StgPos32 fix2;  /* 0x34 */
    StgPos32 ang;   /* 0x44, the angles as 16.16 (rot is their upper halves) */
    StgPos rot;     /* 0x54 */
    StgPos rot2;    /* 0x5C */
    u8 pad64[0xA];
    s16 life;       /* 0x6E, the life (negative when the player is out; Player_life in the asm), against life_max */
    u8 pad70[0x1];
    s8 f71;         /* 0x71, signed: tested for sign */
    u8 pad72[0x2];
    u8 f74;         /* 0x74 */
    u8 f75;         /* 0x75 */
    s8 carry;         /* 0x76 */
    u8 pad77[0x30];
    s8 fA7;         /* 0xA7 */
    u8 padA8[0x8];
    s16 life_max;        /* 0xB0 */
    u8 padB2[0xB];
    u8 fBD;         /* 0xBD, flag bits (0x40 is set by the stage code) */
    u8 padBE[0x2];
    s32 carry_addr;        /* 0xC0 */
    StgPos fC4;     /* 0xC4, a position copied whole (lwl/lwr) and stored as halfwords */
    u8 padCC[0x44];
    u8 f110;        /* 0x110 */
    u8 f111;        /* 0x111 */
    u8 pad112[0x5];
    u8 f117;        /* 0x117 */
    u8 pad118[0xC];
    u16 btn_forward;       /* 0x124 */
    u16 btn_back;       /* 0x126 */
    u16 btn_turn_left;       /* 0x128 */
    u16 btn_turn_right;       /* 0x12A */
    u16 btn_side_left;       /* 0x12C */
    u16 btn_side_right;       /* 0x12E */
    u8 pad130[0x4];
    u16 btn_modifier;       /* 0x134 */
    u8 pad136[0x2];
    u16 btn_jump;       /* 0x138 */
    u16 btn_normal_attack;       /* 0x13A */
    u16 btn_special_attack;       /* 0x13C */
    u16 btn_snap_turn;       /* 0x13E */
    u16 btn_aim;       /* 0x140 */
    u8 pad142[0x26];
    u8 f168;        /* 0x168 */
    u8 f169;        /* 0x169 */
    u8 f16A;        /* 0x16A */
    u8 f16B;        /* 0x16B */
    u8 pad16C[0x4];
    s8 f170;        /* 0x170 */
    s8 f171;        /* 0x171 */
    u8 f172;        /* 0x172, copied to f170 by Stage_enter_selected_area */
    u8 f173;        /* 0x173, copied to f171 by Stage_enter_selected_area */
    s8 f174;        /* 0x174, signed: bits 0xC0 tested */
    u8 pad175[0x3];
    s8 attack_phase;        /* 0x178 */
    u8 pad179[0xB];
    u32 f184;       /* 0x184, the address of the object the player is bound to (compared with a record's address; PS1_P / PS1_A) */
    u8 pad188[0xC0];
    MATRIX matrix;    /* 0x248, the player's matrix (shl_09 copies it whole) */
    u8 pad268[0x140];
    u16 f3A8;       /* 0x3A8, the draw vertex: x, y (f3AA), z (f3AC); Player_draw_prepare projects it */
    u16 f3AA;       /* 0x3AA */
    u16 f3AC;       /* 0x3AC */
    u8 pad3AE[0x1A];
    StgPos weapon_pos;    /* 0x3C8, a position the sound requests are queued at */
    u8 pad3D0[0x1A];
    s16 f3EA;       /* 0x3EA */
    u8 pad3EC[0x3C];
    StgPos32 savedFix; /* 0x428 */
    StgPos savedPos;   /* 0x438 */
    StgPos savedRot;   /* 0x440 */
    u8 f448;        /* 0x448 */
    s8 f449;        /* 0x449 */
    u8 pad44A[0x3];
    u8 f44D;        /* 0x44D */
    u8 f44E;        /* 0x44E */
    s8 f44F;        /* 0x44F, signed (read with lb) */
    u8 pad450[0x4];
    u8 buster_part_order[0x20];  /* 0x454, 32 bytes: the player's list (sorted by Buster_sort_parts_by_stat4), copied by the save image */
    u8 f474[0x80];  /* 0x474 */
    PlTail f4F4;    /* 0x4F4, the last 0x100 bytes: the per-player words, the four stat bytes and the rest (copied whole by the save image) */
} PL_WORK;

/* Saved player motion, with arrays for Math_round_fixed_to_s16's indexed arguments. */
typedef struct {
    u8 pad0[0x428];
    StgPos32Arr savedFix;
    StgPosArr savedPos;
} PlSavedMotionArr;
PS1_LAYOUT(PlSavedMotionArr, 0x440);


PS1_LAYOUT(PL_WORK, 0x5F4);
#ifndef STG_OFF
#if defined(VERSION_PC) && !defined(PS1_NO_GENERIC)   /* no pointer-to-integer cast: long is 32 bits on Windows (LLP64; docs/pc-windows.md); pc_check's C99 parse pass keeps the cast form */
#define STG_OFF(T, f) ((long)__builtin_offsetof(T, f))
#else
#define STG_OFF(T, f) ((long)&((T *)0)->f)
#endif
#endif
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(PlSavedMotionArr, savedFix) == 0x428, plsavedmotionarr_fix);
STATIC_ASSERT(STG_OFF(PlSavedMotionArr, savedPos) == 0x438, plsavedmotionarr_pos);
#endif
#ifndef VERSION_PC /* checked on the PS1 build, as in ovl/stgrec.h: the PC build cannot take this form of offsetof as a constant */
/* The offset of every named member (sizeof above checks only the total, which compensating padding could keep). */
STATIC_ASSERT(STG_OFF(PL_WORK, f00) == 0x00, plwork_off_f00);
STATIC_ASSERT(STG_OFF(PL_WORK, f06) == 0x06, plwork_off_f06);
STATIC_ASSERT(STG_OFF(PL_WORK, kind) == 0x08, plwork_off_kind);
STATIC_ASSERT(STG_OFF(PL_WORK, f09) == 0x09, plwork_off_f09);
STATIC_ASSERT(STG_OFF(PL_WORK, f0A) == 0x0A, plwork_off_f0A);
STATIC_ASSERT(STG_OFF(PL_WORK, f0C) == 0x0C, plwork_off_f0C);
STATIC_ASSERT(STG_OFF(PL_WORK, f0D) == 0x0D, plwork_off_f0D);
STATIC_ASSERT(STG_OFF(PL_WORK, f0B) == 0x0B, plwork_off_f0B);
STATIC_ASSERT(STG_OFF(PL_WORK, f0E) == 0x0E, plwork_off_f0E);
STATIC_ASSERT(STG_OFF(PL_WORK, f0F) == 0x0F, plwork_off_f0F);
STATIC_ASSERT(STG_OFF(PL_WORK, pos) == 0x14, plwork_off_pos);
STATIC_ASSERT(STG_OFF(PL_WORK, fix) == 0x1C, plwork_off_fix);
STATIC_ASSERT(STG_OFF(PL_WORK, pos2) == 0x2C, plwork_off_pos2);
STATIC_ASSERT(STG_OFF(PL_WORK, fix2) == 0x34, plwork_off_fix2);
STATIC_ASSERT(STG_OFF(PL_WORK, ang) == 0x44, plwork_off_ang);
STATIC_ASSERT(STG_OFF(PL_WORK, rot) == 0x54, plwork_off_rot);
STATIC_ASSERT(STG_OFF(PL_WORK, rot2) == 0x5C, plwork_off_rot2);
STATIC_ASSERT(STG_OFF(PL_WORK, life) == 0x6E, plwork_off_life);
STATIC_ASSERT(STG_OFF(PL_WORK, f71) == 0x71, plwork_off_f71);
STATIC_ASSERT(STG_OFF(PL_WORK, f74) == 0x74, plwork_off_f74);
STATIC_ASSERT(STG_OFF(PL_WORK, f75) == 0x75, plwork_off_f75);
STATIC_ASSERT(STG_OFF(PL_WORK, carry) == 0x76, plwork_off_f76);
STATIC_ASSERT(STG_OFF(PL_WORK, fA7) == 0xA7, plwork_off_fA7);
STATIC_ASSERT(STG_OFF(PL_WORK, life_max) == 0xB0, plwork_off_fB0);
STATIC_ASSERT(STG_OFF(PL_WORK, fBD) == 0xBD, plwork_off_fBD);
STATIC_ASSERT(STG_OFF(PL_WORK, carry_addr) == 0xC0, plwork_off_fC0);
STATIC_ASSERT(STG_OFF(PL_WORK, fC4) == 0xC4, plwork_off_fC4);
STATIC_ASSERT(STG_OFF(PL_WORK, f110) == 0x110, plwork_off_f110);
STATIC_ASSERT(STG_OFF(PL_WORK, f111) == 0x111, plwork_off_f111);
STATIC_ASSERT(STG_OFF(PL_WORK, f117) == 0x117, plwork_off_f117);
STATIC_ASSERT(STG_OFF(PL_WORK, btn_forward) == 0x124, plwork_off_f124);
STATIC_ASSERT(STG_OFF(PL_WORK, btn_back) == 0x126, plwork_off_f126);
STATIC_ASSERT(STG_OFF(PL_WORK, btn_turn_left) == 0x128, plwork_off_f128);
STATIC_ASSERT(STG_OFF(PL_WORK, btn_turn_right) == 0x12A, plwork_off_f12A);
STATIC_ASSERT(STG_OFF(PL_WORK, btn_side_left) == 0x12C, plwork_off_f12C);
STATIC_ASSERT(STG_OFF(PL_WORK, btn_side_right) == 0x12E, plwork_off_f12E);
STATIC_ASSERT(STG_OFF(PL_WORK, btn_modifier) == 0x134, plwork_off_f134);
STATIC_ASSERT(STG_OFF(PL_WORK, btn_jump) == 0x138, plwork_off_f138);
STATIC_ASSERT(STG_OFF(PL_WORK, btn_normal_attack) == 0x13A, plwork_off_f13A);
STATIC_ASSERT(STG_OFF(PL_WORK, btn_special_attack) == 0x13C, plwork_off_f13C);
STATIC_ASSERT(STG_OFF(PL_WORK, btn_snap_turn) == 0x13E, plwork_off_f13E);
STATIC_ASSERT(STG_OFF(PL_WORK, btn_aim) == 0x140, plwork_off_f140);
STATIC_ASSERT(STG_OFF(PL_WORK, f168) == 0x168, plwork_off_f168);
STATIC_ASSERT(STG_OFF(PL_WORK, f169) == 0x169, plwork_off_f169);
STATIC_ASSERT(STG_OFF(PL_WORK, f16A) == 0x16A, plwork_off_f16A);
STATIC_ASSERT(STG_OFF(PL_WORK, f16B) == 0x16B, plwork_off_f16B);
STATIC_ASSERT(STG_OFF(PL_WORK, f170) == 0x170, plwork_off_f170);
STATIC_ASSERT(STG_OFF(PL_WORK, f171) == 0x171, plwork_off_f171);
STATIC_ASSERT(STG_OFF(PL_WORK, f172) == 0x172, plwork_off_f172);
STATIC_ASSERT(STG_OFF(PL_WORK, f173) == 0x173, plwork_off_f173);
STATIC_ASSERT(STG_OFF(PL_WORK, f184) == 0x184, plwork_off_f184);
STATIC_ASSERT(STG_OFF(PL_WORK, f3A8) == 0x3A8, plwork_off_f3A8);
STATIC_ASSERT(STG_OFF(PL_WORK, f3AA) == 0x3AA, plwork_off_f3AA);
STATIC_ASSERT(STG_OFF(PL_WORK, f3AC) == 0x3AC, plwork_off_f3AC);
STATIC_ASSERT(STG_OFF(PL_WORK, f3EA) == 0x3EA, plwork_off_f3EA);
STATIC_ASSERT(STG_OFF(PL_WORK, savedFix) == 0x428, plwork_off_savedFix);
STATIC_ASSERT(STG_OFF(PL_WORK, savedPos) == 0x438, plwork_off_savedPos);
STATIC_ASSERT(STG_OFF(PL_WORK, savedRot) == 0x440, plwork_off_savedRot);
STATIC_ASSERT(STG_OFF(PL_WORK, f448) == 0x448, plwork_off_f448);
STATIC_ASSERT(STG_OFF(PL_WORK, f449) == 0x449, plwork_off_f449);
STATIC_ASSERT(STG_OFF(PL_WORK, f44D) == 0x44D, plwork_off_f44D);
STATIC_ASSERT(STG_OFF(PL_WORK, f174) == 0x174, plwork_off_f174);
STATIC_ASSERT(STG_OFF(PL_WORK, attack_phase) == 0x178, plwork_off_f178);
STATIC_ASSERT(STG_OFF(PL_WORK, weapon_pos) == 0x3C8, plwork_off_f3C8);
STATIC_ASSERT(STG_OFF(PL_WORK, f44E) == 0x44E, plwork_off_f44E);
STATIC_ASSERT(STG_OFF(PL_WORK, f44F) == 0x44F, plwork_off_f44F);
STATIC_ASSERT(STG_OFF(PL_WORK, buster_part_order) == 0x454, plwork_off_f454);
STATIC_ASSERT(STG_OFF(PL_WORK, f474) == 0x474, plwork_off_f474);
STATIC_ASSERT(STG_OFF(PL_WORK, f4F4) == 0x4F4, plwork_off_f4F4);
STATIC_ASSERT(STG_OFF(PL_WORK, f4F4.f4FC) == 0x4FC, plwork_off_f4FC);
STATIC_ASSERT(STG_OFF(PL_WORK, f4F4.f4FE) == 0x4FE, plwork_off_f4FE);
STATIC_ASSERT(STG_OFF(PL_WORK, f4F4.f51E) == 0x51E, plwork_off_f51E);
#endif

extern u8 Player_work[];

/* PL_BASE_FROM_F09(pl, f09_ptr): the PL_WORK record's base, given the record `pl` and `f09_ptr`, a pointer to its byte f09 that the
 * original holds in a saved register across calls and steps back to the base for a callee taking the record. PS1: f09_ptr - 9 (the
 * interior pointer and the step back, as the original). PC: the record pointer itself (f09_ptr is not used for the address).
 * Allowed for st05 St05_finish_title_player_handoff only (user 2026-11-20 09:35, m7-ps1split2fix Q3; tools/fakematch.py SCOPED_SPLIT); any other
 * interior-pointer case comes back as a question.
 * ps1-split macros: PL_BASE_FROM_F09 (user 2026-11-20, st05 St05_finish_title_player_handoff only) */
#ifdef VERSION_PC
#define PL_BASE_FROM_F09(pl, f09_ptr) ((void)(f09_ptr), (u8 *)(pl))
#else
#define PL_BASE_FROM_F09(pl, f09_ptr) ((f09_ptr) - 9)
#endif

/* A per-frame step of the player's record (src/main/actor_math.c, asm): the stage objects' cut-scene handlers call it with the record, a speed-like value (0x50, 0x200) and two zeros. */
void Player_move_saved_position(PL_WORK *pl, s32 a1, s32 a2, s32 a3);

#endif /* PLWORK_H */
