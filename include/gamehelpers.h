#ifndef GAMEHELPERS_H
#define GAMEHELPERS_H

#include "common.h"
#include "ps1ptr.h"

/* Two main helpers that func_80016798 (src/main/game_800155A4.c), func_80011C90's neighbours (src/main/game.c) and the pc_functest wrappers (src/pc/functest/wraps.c)
 * call: one declaration each, included by the definition, the callers and the wrapping unit. */

/* Starts a fade (src/main/game_80017618.c): the request number is unsigned (the definition's type; the overlay units include this header or declare it `u32` themselves) */
void func_80017C30(u32 arg0);

/* Zeroes the words from `first` up to and including `last` (src/main/game_80017618.c; docs/hard.md) */
void func_800177CC(void *first, void *last);

/* Clears the four 12-byte records at Screen_fx_slot (src/main/game_800485E4.c) */
void func_80063EF0(void);
void func_80063BA8(void);
/* The START screen's third step uses these (src/main/game_800485E4.c): func_8005D95C returns the byte D_800BBD87 (nonzero: the choice is allowed), func_8005D9C4 is asm,
 * func_8005EBA4 / func_8005EBB4 set the halfwords D_800BBD94 / D_800BBD96 */
s32 func_8005D95C(void);
void func_8005D9C4(void);
void func_8005EBA4(s16 value);
void func_8005EBB4(s16 value);
void func_80063F28(s32 idx); /* stops the screen effect slot idx, or all four with a negative idx (src/main/game_8006259C.c, MATCHING) */

/* Keys off the voice `voice` (SsUtKeyOffV; src/main/game_80017618.c; the pause and map screens key off the voices 0x10, 0x16 and 0x17 on entry). The parameter is an s16, the definition's type. */
void func_8001B2F0(s16 voice);

/* Ends the running thread (src/main/game.c): frees its slot, closes it and switches to the main thread; the stage-load steps call it when they are done */
void func_80012ECC(void);

/* One item of the lit-model lists (src/main/game_80037534.c; Light_stage_models and Light_fixed_models hand it each eight-byte entry) */
void Light_bake_item_faces(u8 *item);

/* The pause and map screens' helpers (src/main/game_8001F23C.c and src/main/game_800485E4.c, asm except func_8001F5E4): func_8001F5E4 and func_8005EBE4 take nothing, func_8005EC34 returns
 * the step to add to the screen's sub-state (a count, read whole). */
void func_8001F5E4(void);
void func_8005EBE4(void);
s32 func_8005EC34(void);

/* The player's sound requests on the return to play (src/main/game_8005ECE0.c, C): each screen that hands back to play (main state 3, step 1) calls it,
 * Start_menu_state (state 4, START), Map_view_state (state 7, the map view) and Island_map_screen_state (state 8, SELECT). It takes the player's record (D_800B51B0; a host pointer on the PC). */
void Player_resume_sounds(u8 *player);

/* The two per-frame helpers of the SELECT screen's Map_view_state (src/main/game_800485E4.c): the first runs when the screen opens, the second every frame after it */
void Map_view_reset(void);
void Map_view_update(void);

/* The message-window helpers (src/main/game_800485E4.c, game_8005ECE0.c and game_8006259C.c; Moji_work_stop_all is C in the first, Start_status_strip_draw asm in the second, Screen_fx_start C in the third, func_8005382C asm in the first): Moji_work_stop_all closes the message windows, func_8005382C (declared where it is defined) starts the text
 * request `text` (a PS1 address of message data) in a slot, Screen_fx_start (slot, preset and mode) is called by the START screen's first step with (0, 0x20006), Start_status_strip_draw with nothing */
void Moji_work_stop_all(void);
void Screen_fx_start(s32 slot, s32 preset_mode);
void Buster_sort_parts_by_stat1(u8 *unused); /* the siblings of Buster_sort_parts_by_stat4 sorting by the row byte +4, +5, +6 (game_8005ECE0.c; the argument is not used) */
void Buster_sort_parts_by_stat2(u8 *unused);
void Buster_sort_parts_by_stat3(u8 *unused);
void Buster_sort_parts_by_stat4(u8 *unused); /* sorts the player's 32 list bytes at +0x454 by a key byte of the rows at 0x8008FE60 (game_8005ECE0.c; the argument is not used) */
void Buster_levels_rebuild(void); /* called by the message-window answer command Moji_cmd_E4_answer_swap after its list swap; takes no argument (the asm overwrites a0 at once); C in game_8005ECE0.c */

/* One of the four 12-byte records at Screen_fx_slot (the screen-effect slots that func_80064060 steps by the handler D_8008DD64[kind]): the active byte, the started byte, the handler kind, a parameter, a mode byte and a word */
typedef struct {
    s8 active;
    s8 started;
    s8 kind;
    s8 pad3;
    s8 param;
    s8 mode;
    s8 pad6[2];
    s32 word;
} EffectRec;
PS1_LAYOUT(EffectRec, 12);

/* The type of the screen-effect handlers (the table D_8008DD64, indexed by an EffectRec's kind; func_80064060 calls them through PS1_FN) */
typedef void KindFn(EffectRec *r);

/* One 16-byte entry of the sprite table the strip effect's record points at (`rec->word`; PS1-layout): byte +0 is free, byte +1 is the mode (negative ends the table; the original reads the two as
 * one halfword, the mode its signed high byte), then the sprite's position, texture word and size */
typedef struct {
    u16 modehw;
    s8 pad2[2];
    u32 pos;
    u32 tex;
    u32 size;
} FxStripEntry;
PS1_LAYOUT(FxStripEntry, 16);

/* One 16-byte entry of the item table the grid effect's record points at (`rec->word`; PS1-layout): the cell number (6 cells to a row, 0x2C by 0x28 apart), the mode (negative ends the table; it chooses
 * the texture word), the scene-flag number the mode asks about (and the two after it), the offset of the cell, the texture word and the size word */
typedef struct {
    u16 cellmode; /* the cell number in the low byte, the mode (signed) in the high byte: the original reads the two as one halfword */
    s16 flag;
    s16 dx;
    s16 dy;
    u32 tex;
    u32 size;
} FxItemEntry;
PS1_LAYOUT(FxItemEntry, 16);

/* The screen-effect handler of the START screen's strip effect (src/main/game_80064060.c, FUNCTIONAL): func_80064060 calls it through D_8008DD64[kind]; draws the sprite table `rec->word` points at. */
void Fx_strip_draw(EffectRec *rec);
/* The screen-effect handler of the item grid (kind 1 of D_8008DD64; src/main/game_80064060.c, FUNCTIONAL): draws the item table `rec->word` points at. */
void Fx_grid_draw(EffectRec *rec);
void Start_status_strip_draw(void);
/* The number drawer Start_status_strip_draw calls (src/main/game_8005ECE0.c, asm): writes up to `flags & 0xFF` digit sprites of `value` (a 5-word primitive each: the digit i from the left at
 * `xy` + 7 * i, y in the high halfword) into the primitive chain at the PS1 address `prim` and returns the PS1 address after the last one; flag bit 0x100 skips leading zeros, 0x200
 * also the last digit of a zero */
u32 Start_strip_digits_draw(u32 prim, u32 xy, s32 value, s32 flags);
/* The second digit drawer (src/main/game_8005ECE0.c, asm): same arguments and result as Start_strip_digits_draw; func_80062118 calls it for the two status numbers */
u32 Start_pair_digits_draw(u32 prim, u32 xy, s32 value, s32 flags);

/* The frame's display work (src/main/game_800485E4.c): draws the 7 x 5 sprite grid into the display buffer's ordering table; Title_continue_step and func_8005EC34 call it */
void func_80062368(void);

/* The type of the START screen's step routines (the table D_8008DBB0, called by func_8005EC34 through PS1_FN with the address of the state word D_800A38F0; the answer is added to the step number) */
typedef s32 StateStepFn(u32 *state_word);

/* The START screen's second step (entry 1 of D_8008DBB0; src/main/game_8005ECE0.c, MATCHING; its test is src/pc/functest/Start_select_main_step.c, which asserts the type): draws the status strip, then
 * chooses the next step from the message window's answer or the pad */
StateStepFn Start_select_main_step;
StateStepFn Start_down_menu_step; /* the START-DOWN step (src/main/game_8005ECE0.c, FUNCTIONAL; test src/pc/functest/Start_down_menu_step.c) */

/* The type of the stage-load step routines (the tables Fade_task_handlers and D_800821BC, called through PS1_FN) */
typedef void ModeFn(void);

/* Three loading-screen steps (entries 4, 5 and 8 of D_800821BC; src/main/game_80017618.c; Load_screen_close_ring FUNCTIONAL, Load_screen_bands_close FAKEMATCH, Load_screen_end_step MATCHING; their tests include this header and compare the types) */
ModeFn Load_screen_close_ring;
ModeFn Load_screen_bands_close;
ModeFn Load_screen_end_step;

/* The scene's view set-up (Scene_view_draw; src/main/game_800203A8.c, MATCHING) that the SUPPORT screen's Support_draw_view calls every frame:
 * the camera focus (a pointer to four words, D_801DC214 there), the distance (D_801DC224), the yaw (D_801DC228) and the pitch (D_801DC22C); no result */
void Scene_view_draw(s32 *focus, s32 dist, s32 yaw, s32 pitch);

/* The subdividing tile draw's second half (src/main/game_8001F23C.c, FUNCTIONAL, handwritten original; its test is src/pc/functest/Tile_split_quad.c): draws the quad that Tile_draw_subdivided left in
 * scratchpad as a 3 x 3 grid (four quads, up to four triangles) and returns the fourth quad's address (a PS1 address, as the write pointer held it) */
u32 Tile_split_quad(void);

/* Aims the scene camera at the vector vec (four words) from the distance a1 with the angles a2 (yaw) and a3 (pitch) (src/main/game_80037534.c; Scene_view_draw hands it its four arguments on) */
void func_80037FB4(s32 *vec, s32 a1, s32 a2, s32 a3);

/* Runs a model block of the form [header, n words, pairs...] (src/main/game_8001F23C.c; an entry of the ModelFn table D_80089890, depth is unused): Scene_view_draw runs the one at SCENE_MODEL_BLOCK */
void Model_draw_block_mode1(u8 *data, s32 depth);

/* Draws one jointed model record (src/main/game_8001F23C.c, FUNCTIONAL); the SUPPORT screen's Support_draw_models hands it each of its two command buffers */
void Model_draw_jointed(u8 *obj);

/* Four routines the SUPPORT screen's "Enhance Weapon" step Support_roll_enhance_weapon calls (the types are the ones its test wraps): func_80037594 (src/main/game_80037534.c, C, no arguments);
 * func_8005C24C (src/main/game_800485E4.c, C) takes a word and stores its low byte; func_80053AA4 (game_800485E4.c, asm) takes the number of a message slot (its low byte); Game_zenny_add (game_800426F8.c, asm) takes an
 * amount, a mode word (0 in the call) and a selector (0 in the call): it adds the amount to the Zenny D_800C1B2C, clamped, and subtracts it from D_800C1B30 (selector 0) or D_800C1B34 */
void func_80037594(void);
void func_8005C24C(s32 value);
/* Sets the byte D_80098830 from the low byte of a word (src/main/game_800485E4.c, C): Start_down_menu_step passes the unnarrowed sum slot + 0x80, so the parameter is a word and the byte store narrows */
void func_8005C218(s32 value);
void func_80053AA4(s32 slot);
/* Sets the word D_80098AF4 (src/main/game_800485E4.c, C): the SUPPORT screen's weapon steps hand it the price (ten times a table halfword) of the part the cursor is on, and the stage text calls it too */
void func_8005C224(s32 value);
/* Clears the byte +7 of the 8-byte block it is given (src/main/game_800358F0.c, C): the stage overlays call it on the block of an object's sub-record before the object starts (st05's Stg_turn_shoot_substate) */
void func_80036470(u8 *block);
/* The chase-record step (src/main/game_800358F0.c, FUNCTIONAL, test src/pc/functest/func_800364B0.c): advances the 0x10-byte chase record blk that follows the actor record obj, for the signed heading arg2, and returns whether the record is still
 * running (see the comment at the definition); the stage overlays call it on the block of an object's sub-record, and func_8003648C passes the halfword +0x56 of the object as the heading */
s32 func_800364B0(u8 *blk, u8 *obj, s32 arg2);
/* Whether the Zenny D_800C1B2C fall short of a price (src/main/game_800426F8.c, C): the argument is the NEGATED price, the result -1 when the Zenny are below the price and 0 when they cover it (nothing is
 * paid here); the SUPPORT screen's Support_roll_enhance_choice calls it. */
s32 func_8004327C(s32 cost);
/* Adds amount to the Zenny D_800C1B2C when mode is 0 (a gain is clamped to 999,999; a payment is also counted in the spend counters Game_work + 0x20 / + 0x24 by which), and does nothing for another mode. The asm leaves a scratch value in v0: the s32 result is meaningless and declared only because Moji_cmd_C8_add_price_zenny / Moji_cmd_D2_pay_price_zenny match with it (void does not). */
s32 Game_zenny_add(s32 amount, s32 mode, s32 which);
/* Matching form of Game_zenny_add's spend counters (permuter, 12 min): the subtraction through an inline function keeps the load and the store of each counter from sharing one address register. (In a header:
 * tools/gprobe.py takes the C functions of a source file for its MATCHING ones and an inlined helper there is "not defined".) */
static inline s32 Zenny_spent_sub(s32 total, s32 cost) {
    return total - cost;
}
/* The sibling of Game_zenny_add for the other pick-up kinds (game_800426F8.c, asm): an amount (a halfword, loaded unsigned) and a mode word (0 in the call); Stage_effect_pickup_test calls it. */
void func_80043340(s32 amount, s32 mode);
/* The pick-up test of a stage effect record (src/main/game_80043F34.c, FUNCTIONAL; test src/pc/functest/Stage_effect_pickup_test.c): rec is the host pointer of the record. */
void Stage_effect_pickup_test(u8 *rec);
/* The model draw (game_8001F23C.c, FUNCTIONAL): draws the record at rec (the block at +0x14 of a SUPPORT work record) with the flag byte; and the 64-entry sine table (game.c fills it, step 0x40 of 0x1000). */
void Model_draw_placed(u8 *rec, s32 flags);
extern s16 D_800BBCF8[];

/* The entry lookup over the table at ENTRY_TABLE_SUPPORT (src/main/game_8002D004.c, C): the SUPPORT screen's weapon list hands it each record and the address of the record's byte 3 */
void func_8002FA10(void *rec, void *key);

/* The lit-model list's walk over the six header words at DRAW_LIST_FIRST (src/main/game_80037534.c) */
void Light_fixed_models(void);

/* Applies the flags `b` (bit 0x80 kills the records, the other bits hold/release them) to the actor pools picked by the mask `a` (src/main/game_8002D004.c, FUNCTIONAL, test src/pc/functest/func_8002EE90.c); the
 * START screen and the screen-effect starters (game_800485E4.c, game_8005ECE0.c, game_8006259C.c) call it. */
void func_8002EE90(s32 a, s32 b);

/* Map halfword at a position in stage-rectangle entry n (game_800485E4.c). */
s32 func_80048D08(s32 n, s16 *pos);

#endif
