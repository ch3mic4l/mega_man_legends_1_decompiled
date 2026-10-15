#ifndef SCENE_H
#define SCENE_H

#include "common.h"

/* Main's scene control (src/main/game_80017618.c). Shared by the definitions and every caller, so that all see the one type. */

/* Sets scene flag n (and the flags that follow from it). */
void func_8001DA8C(u32 n);

/* Starts scene arg0 (the record at D_800C4C48; only its low byte is stored, so the callers pass it unnarrowed, as the original does). */
void func_8001DDE4(s32 arg0);

/* Scene flag n (a bit of the table at Sce_flag); nonzero when set. */
s32 func_8001DA58(u32 n);

/* Clears scene flag n (for the flags 0x500..0x51F also removes its entry from the two lists D_800B5604 / D_800B5600). The reverse of func_8001DA8C. */
void func_8001DCD0(u32 n);

/* Applies the pairs of bytes of the table a, the flag parameters taken from the matching entries of the table b, up to the first zero byte of a. */
void func_8001E4C4(u8 *a, u8 *b);

/* The scene record's byte at +0x08 (D_800C4C48 + 8; the byte at +0x09 is D_800C4C51): the value the stage triggers compare with their a field. One
 * declaration for every unit, and a scalar: main's code addresses the byte by name (lbu %lo(D_800C4C50)(...)), and under -G0 a one-byte array or struct
 * costs it an instruction (the address is hoisted into a register). The pair is read as one halfword inside the scene record instead, through the
 * overlays' `extern u8 D_800C4C48[]`: `*(u16 *)(D_800C4C48 + 8)` (PS1-layout), never as a two-byte view of this one-byte scalar, or by name as Scene_key below. */
extern u8 D_800C4C50;

/* The same two bytes at the scene record's +8 (D_800C4C50, the low byte) and +9 (D_800C4C51, the high byte), read as the one halfword that some stage code
 * compares with constants like 0x1B00 (the original's `lhu %lo(D_800C4C50)`). A second C name for the same symbol, with its own type: the asm label makes the
 * object code (and the PC link) refer to D_800C4C50, while the one-byte scalar above stays the byte users' name. Only a halfword is read through it. */
extern u16 Scene_key __asm__("D_800C4C50");

/* The scene record's word at +0x04 (D_800C4C48 + 4): the scene's state. Main clears it and the overlays' handlers set it; main declares the word, so this is the one
 * declaration, and the overlays' byte accesses go through the byte view below (the low byte; PS1 and the PC build are little-endian). A scalar: under -G0 (main's two
 * files and every overlay) the address is absolute either way. */
extern s32 D_800C4C4C;
#define SCENE_STATE_BYTE (*(u8 *)&D_800C4C4C)

/* Three bytes of Game_work (+0x79, +0x7A, +0x7B) inside the word D_800C1B88 starts; main's units and st03 write them. One declaration for every unit:
 * unsigned byte arrays, unsized (main's -G32 unit game_80064060.c addresses them absolutely when it copies them from the save). A signed read of
 * one needs an explicit (s8) cast. */
extern u8 D_800C1B89[], D_800C1B8A[], D_800C1B8B[];

/* The entry point index (Game_work +0x51, Game_stage + 1): a signed byte, one declaration for every unit (an unsized array: main's -G32 unit game_800485E4.c
 * addresses it absolutely; the overlays and the other main units declare it themselves, the same type). */
extern s8 D_800C1B61[];

#endif
