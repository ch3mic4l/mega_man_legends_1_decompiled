#ifndef SCENE_H
#define SCENE_H

#include "common.h"
#include "ps1ptr.h"

/* Main's scene control (src/main/game_80017618.c). Shared by the definitions and every caller, so that all see the one type. */

/* The stage's main step and its per-frame step (src/main/game_8001F23C.c); callers discard the results. */
s32 Stage_main_step(void);
s32 Stage_enter_selected_area(void);

/* Sets scene flag n (and the flags that follow from it). */
void Sce_flag_set(u32 n);

/* Starts scene arg0 (the record at D_800C4C48; only its low byte is stored, so the callers pass it unnarrowed, as the original does). */
void Scene_start_transition(s32 arg0);

/* Scene flag n (a bit of the table at Sce_flag); nonzero when set. */
s32 Sce_flag_test(u32 n);

/* Clears scene flag n (for the flags 0x500..0x51F also removes its entry from the two lists Moji_scenario_list / Moji_scenario_short_list). The reverse of Sce_flag_set. */
void Sce_flag_clear(u32 n);

/* Applies the pairs of bytes of the table a, the flag parameters taken from the matching entries of the table b, up to the first zero byte of a. */
void Scene_apply_area_lock_rows(u8 *a, u8 *b);

/* The scene record's byte at +0x08 (D_800C4C48 + 8; the byte at +0x09 is D_800C4C51): the value the stage triggers compare with their a field. One
 * declaration for every unit, and a scalar: main's code addresses the byte by name (lbu %lo(D_800C4C50)(...)), and under -G0 a one-byte array or struct
 * costs it an instruction (the address is hoisted into a register). The pair is read as one halfword inside the scene record instead, through the
 * overlays' `extern u8 D_800C4C48[]`: `*(u16 *)(D_800C4C48 + 8)` (PS1-layout), never as a two-byte view of this one-byte scalar (or a second C name for it: an `__asm__` alias breaks the permuter's context). */
extern u8 D_800C4C50;

/* The scene record's word at +0x04 (D_800C4C48 + 4): the scene's state. Main clears it and the overlays' handlers set it; main declares the word, so this is the one
 * declaration, and the overlays' byte accesses go through the byte view below (the low byte; PS1 and the PC build are little-endian). A scalar: under -G0 (main's two
 * files and every overlay) the address is absolute either way. */
extern s32 D_800C4C4C;
#define SCENE_STATE_BYTE (*(u8 *)&D_800C4C4C)

/* Three bytes of Game_work (+0x79, +0x7A, +0x7B) inside the word D_800C1B88 starts; main's units and st03 write them. One declaration for every unit:
 * unsigned byte arrays, unsized (main's -G32 unit game_80064060.c addresses them absolutely when it copies them from the save). A signed read of
 * one needs an explicit (s8) cast. */
extern u8 D_800C1B89[], D_800C1B8A[], D_800C1B8B[];

/* Game_work's stage 5 / stage 6 counters (+0x38, +0x3C): signed words, as the save loader (game_80064060.c) copies them, one declaration for every unit (unsized: outside the gp
 * window, `[]` keeps absolute addressing at -G32). The counters are divided as unsigned at the access site (game_8003B5B4.c). */
extern s32 Game_project_total_5[], Game_project_total_4[];

/* A typed view of Game_work (D_800C1B10, 0x210 bytes, the block the save copies) for code that reaches several of its fields from one base, as
 * Stage_choice_setup's asm does (every access below is an offset of one register): f28..f3C the six stage 5 / stage 6 counters (st06 reads them as
 * Game_project_total_0..Game_project_total_4; f28..f34 go to Stage_apply_record_level / Stage_apply_city_hall_level as their u32 records, f38 / f3C are Game_project_total_5 / Game_project_total_4), stage the
 * stage index (Game_stage), f66 / f67 the stage 5 / stage 6 unit counts (Game_downtown_unit_count / Game_city_hall_unit_count). The other units keep their own declarations of
 * D_800C1B10 (config/xdecl_exceptions.yaml); the request bytes at +0x64 / +0x65 stay their own objects (Stage_downtown_setup_request / Stage_city_hall_setup_request, question 34). */
typedef struct {
    u8 pad00[0x28];
    u32 f28;
    u32 f2C;
    u32 f30;
    u32 f34;
    s32 f38;
    s32 f3C;
    u8 pad40[0x10];
    s8 stage;
    u8 pad51[0x15];
    u8 f66;
    u8 f67;
    u8 pad68[0x210 - 0x68];
} GameWork;
PS1_LAYOUT(GameWork, 0x210);

/* Game_work +0x64 / +0x65 (Stage_downtown_setup_request, Stage_city_hall_setup_request): the stage 5 and stage 6 timer set-up request bytes, two u8 objects as splat's bss labels have them
 * (user ruling 2026-11-10, question 34), not a word; the bytes at +0x66 / +0x67 follow as Game_downtown_unit_count / Game_city_hall_unit_count. Not declared here: each unit declares
 * them as its -G needs (config/xdecl_exceptions.yaml): the -G0 unit game_8003B5B4.c as the plain u8 scalars, the -G32 units game_80064060.c and
 * game_80037534.c unsized (`[]`, absolute addressing; a scalar is $gp-relative there). */

/* The entry point index (Game_work +0x51, Game_stage + 1): a signed byte, one declaration for every unit (an unsized array: main's -G32 unit game_800485E4.c
 * addresses it absolutely; the overlays and the other main units declare it themselves, the same type). */
extern s8 D_800C1B61[];

/* Game_work +0x54 (Game_pad_mask_selection): the row index sent to Actor_pad_masks_load and written by the save loader and the new-game set-up; a signed byte, one declaration for every
 * unit (an unsized array: outside the gp window, `[]` keeps absolute addressing at -G32; the -G0 unit game_80063058.c reads it signed with lb). */
extern s8 Game_pad_mask_selection[];

/* The scene record Scene_work (0x800C4C48, docs/key-facts.md), 0xA8 bytes: main's bss has it from D_800C4C48 up to the next object D_800C4CF0.
 * func_8001DDE4 (main's scene set-up) sets f00 = 1 and f01 = the mode (Scene_mode), clears f04, f08..f0B, f0C, f10, f14, f18, f1C and fA4, and clears the 16
 * slot words f24..f60. Main keeps its scalar declarations above (and its own Scene_mode ... Scene_script_record_address); the overlays read the
 * record through their own `extern u8 D_800C4C48[]` (the byte-array declaration of each overlay unit) with a `(SceneRec *)D_800C4C48` view.
 * f04 is the state word (D_800C4C4C), f08 / f09 the two bytes at D_800C4C50 / D_800C4C51 (f0A / f0B: D_800C4C52 / D_800C4C53), f10 the scene
 * counter word (D_800C4C58), f14 / f18 Scene_script_total_frames / Scene_script_first_selector_frames, f1C Scene_script_second_selector_frames (the stage triggers read it).
 * f24 and f28[] are the slot table Scene_slot_actors (f24 is slot 0, the object address the stage triggers read; f28[6] is D_800C4C88, f28[14]
 * D_800C4CA8), f64 the record address st00 passes to Pool_release_small_effect (D_800C4CAC), fA0 the record St17_alloc_kind_effect makes for st17's
 * linked object, fA4 Scene_script_record_address. Every address word is C1 (a PS1 address, followed with PS1_P). The rest is padding. */
typedef struct {
    u8 f00;
    u8 f01;
    u8 pad02[2];
    s32 f04;
    u8 f08;
    u8 f09;
    u8 f0A;
    u8 f0B;
    s32 f0C;
    s32 f10;
    s32 f14;
    s32 f18;
    s32 f1C;
    u8 pad20[4];
    u32 f24;     /* C1: slot 0 */
    u32 f28[15]; /* C1: slots 1..15 */
    u32 f64;     /* C1 */
    u8 pad68[0x38];
    u32 fA0;     /* C1 */
    u32 fA4;     /* C1 */
} SceneRec;
PS1_LAYOUT(SceneRec, 0xA8);

/* The scene record under its Capcom name, typed (m7-sceneal1): a second link name for D_800C4C48 (config/link_aliases.us.txt), so new
 * C reads its fields while older bodies of the same unit keep their `extern u8 D_800C4C48[]`. The overlays' links and, since
 * m7-funcretry1, main's own link define it (tools/ovl_symbols.py, "Second link names"); at -G32 the 0xA8-byte record is absolute, as
 * the unsized array is, so main's code is the same. On the PC the alias gets the same ps1ram bytes (tools/pc/gen_syms.py; checked by
 * the functests st17_St17_group_06_step_clips_and_cued_scripts and Hud_step). */
extern SceneRec Scene_work;

#endif
