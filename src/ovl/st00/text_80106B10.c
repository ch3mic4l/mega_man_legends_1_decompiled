/* DATA-OK: code, not data. The hex literals are record field offsets, masks and flag values; the unit passed the hygiene check's 1024-literal limit as more of its
 * functions became C. */
#include "common.h"
#include "nearobj.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "scene.h"
#include "gte.h"
#include "ovl/stgrec.h"
#include "ovl/stgnear.h"
#include "objhdr.h"
#include "stgspawn.h"
#include "stagedata.h"
#include "ovl/stganim.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "stgscroll.h"
#include "actoranim.h"
#include "stgqueue.h"
#include "sndseq.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "mojislot.h"
#include "distbyte.h"
#include "bearing.h"
#include "stage_id.h"
extern u32 D_8011D21C[], D_8011CA48[], D_8011CA10[], D_8011CA20[], D_8011CA28[], D_8011CA58[], D_8011CA70[], D_8011CA8C[], D_8011CAA0[], D_8011CAB8[], D_8011CAC0[], D_8011CF48[], D_8011C48C[];
extern u32 D_800C4C88[]; /* the main EXE's table of stage-object record addresses */
void func_80113EA4(StgRec *);
void func_80113E10(StgRec *);
void func_80112BDC(StgRec *);
extern u16 D_8011CDA8[];
extern u32 D_8011CDC0[], D_8011CDC4[];
extern u8 D_8011CDCC[], D_8011CDCD[], D_8011CDCE[], D_8011CDCF[];
extern u32 D_8011CA08[], D_8011CD60[], D_8011CD68[], D_8011CD94[], D_8011CD9C[], D_8011C2E0[], D_8011C2A8[], D_8011C4DC[], D_8011C47C[];
extern volatile u32 D_80122468; /* a stored address (u32 slot) */
extern u16 D_8012246C;
extern volatile u32 D_80122460; /* stored address (u32 slot) */
extern u16 D_80122464;
typedef struct { u8 id; u8 pad1; s16 ticks; } StgSeq; /* PS1-layout, 4 bytes */
PS1_LAYOUT(StgSeq, 4);
extern u32 D_8011A4D0[], D_8011A5B0[], D_8011A5D4[], D_8011A604[], D_8011A644[], D_8011A6CC[];
typedef struct {
    u16 flag;
    u8 val;
    u8 pad3;
} Ent4;
extern Ent4 D_8011ADF8[]; /* the flag 0xFFFF ends the list */
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_8002F9C4(u8 *, u8 *);
extern u32 D_8011CF28[], D_8011CF2C; /* the animation script addresses */
extern u8 D_8011CA94[], D_8011CA95[]; /* byte pairs: the u/v base of the six rounds of St00_step_model_texture_frames */
u8 *Model_table_entry(u32, u32);
extern u32 D_8011D10C[]; /* the second animation script table (Stg_anim_start) */
void func_800319F4(u8 *arg0);
s32 Stg_anim_advance(StgAnim *);
void Stg_anim_palette_step(StgAnim *);
extern u16 D_8011D178[], D_8011D17A[], D_8011D17C[]; /* a table of {u16 palette slot, u16 colour count, u16 fade flag}, 6 bytes per script */
extern u8 D_800AD168[]; /* main's image-word table */
void func_80119580(StgAnim *);
void func_800176DC(void *, void *, s32);
extern u16 D_8011CF38[], D_8011CF3A[]; /* a table of {u16 palette slot, u16 fade flag}, 4 bytes per script */
s32 func_8011974C(StgAnim *);
typedef struct { u16 f0, f2, f4; } StgTrig; /* PS1-layout, 6 bytes */
PS1_LAYOUT(StgTrig, 6);
extern u8 D_800C4C48[]; /* main's scene record */
extern s32 D_800C4C64;
void func_8010C5D0(StgRec *, s32);
void Stg_step_sequences_ab(StgRec *);
extern s32 D_8011CD74[]; /* a table of s32 steps */
extern u8 D_80122424;
u8 *Pool_take_classC0_object(void); /* main: the next free slot of the 16-slot pool of 0x24 bytes */
typedef struct { u8 kind; u8 pad1; u8 f2; u8 f3; u8 f4; u8 f5; } StgPoolSlot; /* PS1-layout, partial: the pool slot's first bytes */
PS1_LAYOUT(StgPoolSlot, 6); /* the view's extent, not the allocator's 0x24-byte stride */
extern s8 D_80122428, D_8012242C, D_80122430, D_80122434, D_80122438;
extern u32 D_8011C338[], D_8011C3A4[];
extern u32 D_80122470, D_80122474; /* stored addresses (u32 slots) */
void func_8010C820(StgRec *);
void func_80118960(StgRec *);
void func_80118814(StgRec *);
void func_80118518(StgRec *);
void func_80118264(StgRec *);
void StgFx_step_growing_fade(StgFx *);
void StgFx_step_radial_fall(StgRec *);
void func_80116B7C(StgRec *);
void func_80116BB8(StgRec *);
void func_80116A9C(StgRec *);
void func_800322A8(u8 *, s32, s32);
void func_80031988(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_8003187C(u8 *arg0);
void func_80031824(u8 *arg0);
extern s8 D_800C1B61[], D_800C356D[], Game_stage[];
extern u32 D_8009888C;
extern u32 D_8011A6F0[], D_8011AB3C[], D_8011AC40[], D_8011AC54[], D_8011ADE4[], D_8011AD1C[], D_8011A0FC[];
/* The table at D_80164004 (outside this overlay's own data, loaded with the stage chunk): 8-byte entries of x, y, w, h and a
 * word; the original addresses each field as a symbol of its own. */
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
void func_8001DA8C(u32);
void func_80022FD4(u32 *);
void func_8002EA50(u8 *, s32);
void func_800371A0(u8 *, u8 *);
void func_8005DC10(s32);
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];
extern u32 D_800BC7F0;
extern u32 D_8011AF4C[], D_8011AE0C[], D_8011B2E8[];
extern u8 D_8011B377[];
void func_8001E6C0(s32, s32, s32);
extern s16 D_80098A72;
extern s8 D_800C356C[], D_800C3570[];
extern s16 D_800C3560[], D_800C3562[], D_800C3564[], D_800C356A[];
extern u8 D_800C3571[];
s32 func_80042238(u8 *);
void func_80042314(u8 *);
void Cd_enqueue_4_id(u32);
void Cd_enqueue_2(s32, s32, s32);
s32 func_8001D878(void);
void func_80017C30(u32);
void func_8001EC0C(void);
void func_8001F070(void);
s32 func_8001DE84(void);
void func_8001DCD0(u32);
void func_80100324(void);
void Stg_entry_setup(void);
void St00_start_transition_from_event(void);
/* A semi-transparent full-screen tile (320 x 240 at 0,0, colour r, g, b) and a draw-mode packet (texture page t), both taken from
 * the primitive buffer (the pointer in scratchpad 0x70, 0x28 bytes for each) and put at the head of the display buffer's ordering table. */
void Stg_draw_color_overlay(u8 r, u8 g, u8 b, u16 t);
void func_80100738(TitleCtl *c);
void func_801007F0(TitleCtl *c);
void func_8010086C(TitleCtl *c);
void func_8010089C(TitleCtl *c);
void func_801008A4(TitleCtl *c);
void func_801008D4(TitleCtl *c);
void func_80100920(TitleCtl *c);
extern s8 D_800A2D0B;
void func_801009B0(TitleCtl *c);
void func_80100A3C(TitleCtl *c);
void func_80100A70(TitleCtl *c);
void func_80100A94(TitleCtl *c);
void func_80100BE8(TitleCtl *c);
void func_80100C30(TitleCtl *c);
void func_80100D34(TitleCtl *c);
void func_80100D6C(TitleCtl *c);
void func_80100E9C(TitleCtl *c);
void func_80100ECC(TitleCtl *c);
/* Title controller state 5: sets up the 16 records of D_8011AE0C (each 0x14 bytes, a stored address per record from the table
 * at D_8011B377 for all but the first, colour 0x808080), colours the controller's three objects, makes the effect record the
 * controller keeps at 0x64 and points the callback record at D_8011B2E8. */
void func_80100EFC(TitleCtl *c);
void func_8010102C(TitleCtl *c);
void func_801010C4(TitleCtl *c);
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
extern u32 D_8011BE9C[];
/* The per-frame wrapper of an actor slot whose group sits at +0x328 (PS1-layout; the twin of func_80104864 with the state handler row D_8011BE9C): remembers
 * the animation (byte +0xAC into +0xAD), copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at
 * +0x32A, runs the handler, restarts the animation (func_800322A8) if it changed it or else steps it (func_80032488), runs func_8002C8CC with 0x30 and
 * 0x200 with record flag bit 2 and, with record flag bit 1 and group flag 4, copies the 8 bytes at +0x180 to +0x334 and starts the effect func_800341BC
 * on them. Clears the word +0x33C. */
void func_8010226C(ObjHdr *h);
extern u32 D_80098844; /* one word: the per-kind table's address (scalar, user ruling 2026-11-10 question 29) */
extern u8 D_8011BED4[];
s32 func_80048E6C(u8 *);
void func_80036478(u8 *, u8, u32);
/* Sets an actor slot up (PS1-layout; the twin of func_8010648C with the group at +0x328 and its record at +0x32C..+0x378): flag bit 1, size words 0x200, the
 * group's flags 0 (flag bit 5 of +3) or 0xE, the record index +0x32E = 1 with bit 4 of +0xC, func_80036478 on +0x34C with the descriptor byte +0xF of the table
 * D_80098844 (by the byte +2, then the record index), the halfwords +0x35C.. cleared and +0x362 = 4, +0x3A = +0x1A, the halfwords +0x6E, +0xB0, +0xB2 =
 * descriptor byte +8 * 16 * ((+0xF & 0x7F) + 1), the state handler row D_8011BED4. With flag bit 6 of +3: state row 1, 8, y += 0x20 and animation 0xC; else on the
 * ground (func_80048E6C into y), animation 0. */
void func_80102410(StgRec *rec);
extern u32 D_8011BEA8[];
s32 func_8003648C(void *, u8 *);
void func_80047228(void *, void *, s32);
s32 Stg_turn_pick_weighted(StgRec *);
s32 func_801041B0(StgRec *);
/* The per-frame wrapper of an actor slot whose group sits at +0x328 (PS1-layout; the twin of func_80104BE4 with the state handler row D_8011BEA8): group flag 4
 * of +0x10 follows func_8003648C on the group's +0x24 unless record flag bit 5 of +3; group flag bit 1 runs func_801041B0; the handler runs; group flag bit 0 (state
 * done) picks the next state (1: from +0xE; 6: 5 below +0x6E < 0x33, else 9 with group flag 0x10, else Stg_turn_pick_weighted; any other: 9 or Stg_turn_pick_weighted), clears +0xA, flag
 * bit 6 of +3 and the group flag. Counts the group halfwords +0x34, +0x36, +0xA down; with group flag 0x40 counts +0x38 down and on underflow starts an effect record
 * (kind 5, 0x80, 0x41, the position) and the sound 0xA1 at +0x180. */
void func_80102600(StgRec *rec);
void func_80102864(StgRec *h);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout): phase 0 sets +0xAC = 1, takes +0x66 = |func_80031BEC's turn toward the player (limit 0x800)| / 8,
 * the group's +0x4 = 8 and +0x8 = 0 and falls into phase 1, which counts +0x4 down (below 0: flag 1) and turns +0x56 by the turn (limit +0x66), kept in the group's +0x44. */
void func_801029B4(StgRec *rec);
void func_80102FC0(StgRec *obj);
extern u8 D_8011BEEC[];
extern u8 D_8011BEF8[];
s32 func_8004B414(u8 *);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the byte +0xA is the phase, 0 and 1 fall into 2). Phase 0 sets the animation 0xC and, with
 * record flag bit 6 of +3, the step table D_8011BEF8 (group +0x3C holds its PS1 address, +0x2 = 7, +0x4 its first byte, +0x8 the descriptor byte +0xB; +0x44 = 8)
 * or else D_8011BEEC (+0x44 = 0x10); group flag 4 clears when +0x6E is not positive. Phase 1 goes to 2 when the counter +0x4 is negative. Phase 2 counts +0x4 down,
 * sets +0x46 and moves the record (func_8002FEA4) by the table byte +0xB+1 less the counter; func_8004B414's result goes to +0x48: 0x1000 plays sound 0xDE and
 * steps +0xB by 2: below 0xA back to phase 1 with the next table byte as the counter, else flag 1 (when +0x6E is not positive) or phase 3 (animation 0x11, counter 0x12).
 * Phase 3 counts +0x4 down (flags 9 when it goes negative), else turns +0x56 by func_80031BEC's angle toward the player. */
void func_8010388C(StgRec *rec);
extern s16 D_800B5206[];
s32 func_80031198(SVECTOR *, SVECTOR *);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout, as func_8010388C's): +0x36E = the heading from the player (D_800B51C4) to the record less the player's yaw. Phase 0 sets
 * +0xAC = 1, the group's +0x4 = 0x5A and +0x8 = 0 and falls into phase 1. Phase 1 leaves with +0x9 = 3 (and +0xA, +0xB = 0) when +0x80 is above 0x480000 and group flag 0x10
 * is set; else it turns +0x56 by func_80031BEC's angle (limit 0x20, kept in the group's +0x44), moves the record (func_8002FEA4), takes func_8004B414's result into +0x48
 * (sound 0xB0 when +0xA6 is 1) and the height +0x16 from func_80048E6C. A height more than 0x20 from +0x2E restores the motion block from its second copy, and it or a +0x48
 * with bits 0xF00 sends the record to +0x9 = 1, +0xA = 0, +0xE = 4. Otherwise group flag 1 is cleared (with +0x36 = 0 and +0x80 <= 0x11FFF, +0x9 = 0xA) or, unless
 * flag 0x10 is set, set; with +0x34 = 0, +0x80 <= 0x11FFFF, a turn |+0x44| < 0x10 and (+0x46 + 0x400) & 0xFFF < 0x800 the record goes to +0x9 = 4. */
void func_80103B58(StgRec *rec);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the twin of func_80103B58's tail): phase 0 sets +0xAC = 4, the group's +0x4 = 0x2D and +0x8 =
 * the descriptor byte +0xA of D_80098844 (by the byte +2, then the group's halfword +6) and falls into phase 1, which plays sound 0xB5 when +0xA6 is 1, counts the group's
 * +0x4 down (at or below 0: +0x36 = 0x2D and flag 1), turns +0x56 by func_80031BEC's angle (limit 0x20, kept in +0x44), moves the record, takes func_8004B414's result into
 * +0x48 and the height +0x16 from func_80048E6C; a height more than 0x20 from +0x2E restores the motion block from its second copy. */
void func_80103DFC(StgRec *rec);
u8 *func_80031518(void);
/* Starts the effect of an actor slot (PS1-layout): an actor of func_80031518 (its PS1 address goes to +0x374; none: nothing more) is marked live (byte +0 = 1) and, by the group
 * halfword +6 (+0x32E): 0: byte +2 = 6, +3 = 0, the height word +0x20 = the record's less 0x3C0000, +0x9C = 0x20, +0xA0 = 0x10 and sound 0xB2; else byte +2 = 9, +3 = 3 and the height
 * less 0x500000. The effect gets the record's words +0x1C and +0x24 and the yaw +0x56 (at +0x64), func_80030150 on its +0x1C / +0x14 and func_8002FFC4 (yaw, 0x6E0). */
void func_80104078(StgRec *rec);
extern StgPos D_8011BF08;
/* The animation step of an actor slot whose group sits at +0x328 (PS1-layout; called by func_80102600 when group flag bit 1 is set; always returns 1): the group
 * word +0x14 gives the tick (low 24 bits) and the mode bits (0x38000000; none: sound 0xA3). The tick is taken off +0x6E (the old value goes to +0xB2); at or below
 * 0 the group flag 2 is cleared and 0x48 set and the tick becomes the step length of the descriptor (D_80098844 by the byte +2, the halfword group +6, byte +9).
 * With group flag 8 the step counter +0xA runs up by the tick: below the length (and bit 0x20000000 clear) the sound is 0xA0 (the first descriptor sets the
 * animation 6), else, unless the animation is 5, sound 0xA2 and the turn: func_80031198 gives the angle to the target (the position, or D_8011BF08 when group
 * flag +0x22 bit 0 is clear) into +0x44, the animation becomes 7 or 8 by which side the angle lies and +0x56 the angle (or its opposite), +0xA and +0x332 clear.
 * Without group flag 8 the counter is only tested for the sound (0xA0, or 0xA2 unless the animation is 5). Then +0x15E = 0x7FFF and record flag bit 6 of +3 clears. */
s32 func_801041B0(StgRec *rec);
extern u32 D_8011BF2C[];
/* The same wrapper as func_801062EC for the actor slots whose record has no matrix (state handler row D_8011BF2C): after the handler, func_8002C8CC
 * runs only with flag bit 2 of the record, and the effect func_800341BC (0x30, no last argument) only with record flag bit 1 and group flag 4. */
void func_80104864(ObjHdr *h);
void Stg_kind_actor_init(StgRec *actor);
extern u32 D_8011BF38[];
void func_80047148(void *, void *);
void func_80104BE4(StgRec *rec);
void Stg_kind_actor_release(StgRec *rec);
void func_80105740(StgRec *rec);
extern u32 D_8011C000[];
/* An actor slot's per-frame wrapper (PS1-layout: the matrix at +0x208, the group at +0x348 and its record at +0x37C): remembers the animation
 * (byte +0xAC into +0xAD), copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at
 * +0x34A, runs the state handler D_8011C000[byte +8], then restarts the animation (func_800322A8) if the handler changed it or else steps it
 * (func_80032488), scales the matrix when the group's flag 0x20 is set, runs func_8002C8CC with 0x30 and 0x200 and, with flag 8, copies the
 * 8 bytes at +0x180 to +0x354 and starts the effect func_800341BC on them. Clears the word +0x35C. */
void func_801062EC(ObjHdr *h);
extern u8 D_8011C014[];
/* Sets an actor slot up (PS1-layout: the halfwords +0x54, +0x58, the word +0x64, the group at +0x348 and its record at +0x34C..+0x384, the table
 * D_80098844 of object descriptors by the byte +2 whose byte +8 goes into the halfwords +0x6E, +0xB0 and +0xB2): flag bit 1, size words 0x200, the group's
 * flags 0x2C, func_80036478 on +0x36C, the state handler row D_8011C014, state 1 and animation 0, colour 0x4210 and the byte +0xFF = -1. */
void func_8010648C(StgRec *rec);
extern u32 D_8011C00C[];
void func_80106584(StgRec *rec);
void func_801066B8(StgRec *rec);
void func_801066D8(StgRec *rec);
/* A two-phase action of a stage record (PS1-layout), phase byte +0xA: phase 0 starts it (phase 1, +0xAC and +0xFF cleared, a counter of 8 at +0x34C, +0x350 cleared) and
 * falls into phase 1, which counts +0x34C down: while it stays non-negative func_8002FEA4(rec, 0x40, 0, 0) and +0x384 += 0x100; once it goes negative
 * func_8002FEA4(rec, 0x200, 0, 0), +0x384 += 0x800 and bit 0 of the halfword +0x348 is set. */
void func_8010673C(StgRec *rec);
void Stg_interactive_object_setup(StgRec *);
s32 func_801073A4(StgRec *);
s32 func_801073F0(u8 *);
s32 func_8001A050(s32, StgPos *);
void func_8002EE90(s32, s32);
void func_80063BC8(s32, s32, s32, s32);
void func_80051B68(u8 *, s32, s32, u32);
extern u32 D_80098A58;

/* The state handler of an interactive stage object (PS1-layout: the group flags are the halfword at +0x308), state byte +8: 0 runs Stg_interactive_object_setup and goes on; 1 starts the
 * animation 0 when func_801073A4 answers nonzero, else animation 2 (speed 0x10) and sets group flag 2; 2 waits for the player to be bound to the record (PL_WORK f184) and
 * lets func_801073F0 end the wait (nonzero: next state; zero: the player is released); 3 waits for func_80042238 on the player, then puts the player in state 3 with the
 * animation 0x30, clears his word +0xC, func_8002EE90(0x3FE, 1) and marks the record (flag bits 1); 4 goes on; 5 starts the animation 1 and sound 0x103 until the group
 * flag 2 comes up; 7 (nonzero func_801073A4) acts by the signed bytes +0xD, +0xE and +0xC: kind 0 / 1 func_80063BC8, bit 0x80 func_8005C150 and scene flag 0x400 + byte +0xC,
 * else func_8005C150 / func_80063BC8 (+0xC = 0x40 or 0x42) and scene flag 0x400 + byte +0xC and the player's animation 0x35; zero: func_8005C150(2, 2, 0, 0); 8 (unless
 * D_80098A58 has bit 0x08000000) animation 2 and sound 0x104 until the group flag 2; 6 and 9 step the animation, moving on when the signed byte +0xA7 goes negative; 10
 * releases the player (func_8002EE90(0x3FE, 2), func_80042314, f184 = 0, his flag 2) and clears group flag 2, back to state 1. Every call ends with func_80051B68 and the
 * effect func_800341BC (0x28) with the group's word at +0x320, cleared afterwards. */
#ifdef NON_MATCHING
/* FUNCTIONAL: the matching form needs the state 7 multiply followed by division (it only recreates scheduling) and the carry
 * temporary `next` holding the state byte across the f00 and f06 stores (carry-temp, refused 2026-11-02). */
void Stg_interactive_object_state(StgRec *obj) {
    StgEffect308 *grp = (StgEffect308 *)((u8 *)obj + 0x308); /* PS1-layout: group flags and effect vector */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 next;

    switch (obj->f08) {
    case 0:
        Stg_interactive_object_setup(obj);
        obj->f08 = obj->f08 + 1;
        /* fallthrough */
    case 1:
        if (func_801073A4(obj) & 0xFF) {
            func_800322A8((u8 *)obj, 0, 0);
        } else {
            func_800322A8((u8 *)obj, 2, 0x10);
            grp->f308 |= 2;
        }
        obj->f08 = obj->f08 + 1;
        /* fallthrough */
    case 2:
        if (pl->f184 != PS1_A(obj)) {
            break;
        }
        if (func_801073F0((u8 *)obj) & 0xFF) { /* a byte answer: without the mask, 28 differing lines, 1076 B (tools/formlint.py) */
            obj->f08 = obj->f08 + 1;
        } else {
            pl->f184 = 0;
        }
        break;
    case 3:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            PS1_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            func_8002EE90(0x3FE, 1);
            next = obj->f08 + 1;
            obj->f00 = obj->f00 | 1;
            obj->f06 = obj->f06 | 1;
            obj->f08 = next;
        }
        break;
    case 4:
        obj->f08 = obj->f08 + 1;
        break;
    case 5:
        if (!(grp->f308 & 2)) {
            func_800322A8((u8 *)obj, 1, 0);
            func_8001A050(0x103, &obj->pos);
        } else {
            obj->f08 = obj->f08 + 1;
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 7:
        if (func_801073A4(obj) & 0xFF) { /* a byte answer: without the mask, 23 differing lines, 1076 B (tools/formlint.py) */
            s8 v = obj->f0D; /* s8: as an s32, 36 differing lines, 1072 B (tools/formlint.py) */

            if (v == 0) {
                func_80063BC8(PS1_A(&obj->pos), 2, 0, (s8)obj->f0E);
            } else if (v == 1) {
                func_80063BC8(PS1_A(&obj->pos), 2, 0, 0);
            } else if (v & 0x80) {
                s32 n = ((v & 0x7F) << 8) | obj->f0E;

                func_8005C150(2, 1, n, 0);
                func_8001DA8C((s8)obj->f0C + 0x400);
            } else if ((s8)obj->f0E == -1) {
                func_8005C150(2, 2, 0, 0);
            } else {
                s32 c = obj->f0C;

                if (c == 0x40 || c == 0x42) {
                    func_80063BC8(PS1_A(&obj->pos), 2, 0, 0xC);
                } else {
                    func_8005C150(2, 0, obj->f0E, 0);
                }
                func_8001DA8C((s8)obj->f0C + 0x400);
                pl->f448 = 0x35;
            }
        } else {
            func_8005C150(2, 2, 0, 0);
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 8:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        if (!(grp->f308 & 2)) {
            func_800322A8((u8 *)obj, 2, 0);
            func_8001A050(0x104, &obj->pos);
        } else {
            obj->f08 = obj->f08 + 1;
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 6:
    case 9:
        if (obj->fA7 < 0) {
            obj->f08 = obj->f08 + 1;
        }
        func_80032488(obj);
        break;
    case 10:
        func_8002EE90(0x3FE, 2);
        func_80042314((u8 *)pl);
        pl->f184 = 0;
        pl->f00 = pl->f00 | 2;
        grp->f308 &= 0xFFFD;
        obj->f08 = 1;
        break;
    }
    func_80051B68((u8 *)obj, 1, 0, 0);
    func_800341BC((u8 *)&obj->pos, 0x28, 0, 0x8000, obj->f01, (u8 *)&grp->f320, 0x04000000, 0, 0x80); /* PS1-layout */
    STG_SET_HALF_PAIR(grp->f320.vx, grp->f320.vy, 0, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text_80106B10", Stg_interactive_object_state);
#endif

typedef void StgU8Fn(u8 *);
extern u32 D_8011C028[];
/* The same function as st09's Stg_interactive_object_run (identical asm: tools/families.py). */
/* Updates f308 from the probe when active and dispatches the actor through
 * D_8011C028. Advances animation if fAC matches the saved selection, then
 * clears the status word at 0x320.
 * Slot 1 of the interactive object's two-entry table D_8011C020 (slot 0 Stg_interactive_object_state): its per-frame run through the five-entry f08 table. */
void Stg_interactive_object_run(StgRec *rec) {
    u8 *sub;
    s32 flags;

    rec->fAD = rec->fAC;
    sub = (u8 *)rec + 0x308; /* PS1-layout */
    rec->f15E = 0x4210;
    if (rec->f08 != 0) {
        if (func_8003648C((u8 *)rec + 0x328, (u8 *)rec) != 0) { /* PS1-layout */
            /* f308 is read in each arm: cached in a local the function differs (23 differing lines, 280 -> 272 B) */
            flags = rec->f308 | 1;
        } else {
            flags = rec->f308 & 0xFFFE;
        }
        rec->f308 = flags;
    }
    PS1_FN(StgU8Fn, D_8011C028[rec->f08])((u8 *)rec);
    if (rec->f08 == 0) {
        func_80051B68((u8 *)rec, 1, -1, 0x01000000);
    } else {
        func_800341BC(sub + 8 /* PS1-layout */, *(s16 *)(sub + 0x16) /* PS1-layout */, 0, 0x8000, rec->f01, sub + 0x18 /* PS1-layout */, *(s32 *)(sub + 4) /* PS1-layout */, 0, 0);
    }
    if (rec->fAD == (u8)rec->fAC) {
        func_80032488(rec);
    }
    *(u32 *)(sub + 0x18) = 0; /* PS1-layout */
}

extern u32 D_8008CE74;

/* A timed step handler on f09, the state byte its countdown: 0 calls Stg_interactive_object_setup and animation 0; 1 waits until Player_work f184 holds this
 * record and func_801073F0 answers nonzero in its low byte (else clears f184); 3 starts text slot 4, animation 1 and sound 0x103, then 4 clears
 * f184 and sets the countdown to 1; 5 counts it down and at 0 sets f08 = 1, f09 = 0, the countdown 0x2D and f30C/f30E = 2/0x48C. Family
 * F164: st00 Stg_interactive_object_talk, st09 Stg_interactive_object_talk, st0e Stg_interactive_object_talk, st13 Stg_interactive_object_talk, st14 Stg_interactive_object_talk, st1a Stg_interactive_object_talk, st1d Stg_interactive_object_talk.
 * Slot 0 of the interactive object's f08 table D_8011C028: waits to be the player's selection, then shows text slot 4. */
void Stg_interactive_object_talk(u8 *obj) {
    StgRec *rec = (StgRec *)obj; /* the table passes the record as u8 * */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgArea308 *group = (StgArea308 *)((u8 *)rec + 0x308); /* PS1-layout: D7 R1, the asm forms this address at the top (addiu a0,s0,0x308 in the delay slot before the switch) and stores the f30C/f30E pair through it in case 5, with no call between */

    switch (rec->f09) {
    case 0:
        Stg_interactive_object_setup(rec);
        func_800322A8((u8 *)rec, 0, 0);
        rec->f09 = rec->f09 + 1;
        break;
    case 1:
        if (pl->f184 == PS1_A(rec)) {
            if (func_801073F0((u8 *)rec) & 0xFF) { /* the mask is the original's (andi 0xFF on the s32 answer): without it 11 lines differ, 348 B vs 352 B */
                rec->f09 = rec->f09 + 1;
            } else {
                pl->f184 = 0;
            }
        }
        break;
    case 2:
        rec->f09 = rec->f09 + 1;
        break;
    case 3:
        func_8005382C(4, D_8008CE74, -1);
        func_800322A8((u8 *)rec, 1, 0);
        func_8001A050(0x103, &rec->pos);
        rec->f09 = rec->f09 + 1;
        /* fallthrough */
    case 4:
        pl->f184 = 0;
        rec->state = 1;
        rec->f09 = rec->f09 + 1;
        break;
    case 5:
        rec->state = rec->state - 1;
        if (rec->state == 0) { /* reread of the stored state: caching it in a u8 local gives 8 differing lines, 352 -> 348 B (formlint) */
            rec->f08 = 1;
            rec->f09 = 0;
            rec->state = 0x2D;
            PS1_SET_HALF_PAIR(group->f30C, group->f30E, 2, 0x48C);
        }
        break;
    }
}

void Stg_interactive_object_take_damage(StgRec *);
/* The same function as st09's Stg_interactive_object_countdown (identical asm: tools/families.py). */
/* Ticks the linked countdown and advances the actor state when it expires.
 * Calls Stg_interactive_object_take_damage to process damage.
 * Slot 1 of the interactive object's f08 table D_8011C028: ticks its countdown and steps on when it runs out; damage through Stg_interactive_object_take_damage. */
void Stg_interactive_object_countdown(u8 *obj) {
    StgRec *rec = (StgRec *)obj; /* PS1-layout: the table is called with u8 * */
    /* u8 kept: widening `step` to s32/u32 gives 5 differing lines (112 -> 104 B) (formlint) */
    u8 step = rec->f09;
    /* u8 kept: widening `left` to s32/u32 gives 5 differing lines (112 -> 108 B) (formlint) */
    u8 left;

    switch (step) {
    case 0:
        rec->f09 = step + 1;
    case 1:
        left = *((u8 *)rec + 0xA) - 1; /* PS1-layout: the countdown byte past f09 */
        *((u8 *)rec + 0xA) = left; /* PS1-layout */
        if (left == 0) {
            rec->f08 = 3;
            rec->f09 = 0;
        }
        break;
    }
    Stg_interactive_object_take_damage(rec);
}

s32 Stg_interactive_object_spawn_ahead(StgRec *);
/* The same function as st09's Stg_interactive_object_spawn_three (identical asm: tools/families.py). */
/* Waits for mask 0x01 of f308 before running the timed animation sequence.
 * Calls Stg_interactive_object_take_damage to process damage.
 * Slot 3 of the interactive object's five-entry f08 table D_8011C028 (slot 0 Stg_interactive_object_talk, slot 1 Stg_interactive_object_countdown): once group flag 1 of +0x308 is set it spawns three records (Stg_interactive_object_spawn_ahead) four frames apart, then goes back to slot 1 with state 0x1E. */
void Stg_interactive_object_spawn_three(u8 *h) {
    StgRec *rec = (StgRec *)h; /* the table passes the record as u8 * */
    u16 *pad;

    pad = &rec->f308; /* the original forms this address before the switch (addiu a0,s0,0x308); reading rec->f308 in the case compiles lhu 0x308(s0) instead */
    switch (rec->f09) {
    case 0:
        if (*pad & 1) {
            rec->f09 += 1;
        }
        break;
    case 1:
    case 3:
    case 5:
        /* the & 0xFF mask is the original's (andi v0,v0,0xff after the call); without it 10 lines differ and the function shrinks from 220 to 216 bytes */
        if (Stg_interactive_object_spawn_ahead(rec) & 0xFF) {
            rec->state = 4;
            rec->f09 += 1;
        }
        break;
    case 2:
    case 4:
    case 6:
        rec->state -= 1;
        if (rec->state == 0) {
            rec->f09 += 1;
        }
        break;
    case 7:
        rec->f08 = 1;
        rec->f09 = 0;
        rec->state = 0x1E;
        break;
    }
    Stg_interactive_object_take_damage(rec);
}

/* The same function as st09's Stg_interactive_object_destroy (identical asm: tools/families.py). */
/* Tries to allocate and initialize a kind 5 effect using the position at 0x310.
 * On success calls func_80047148 and releases the actor through func_80031824.
 * Slot 4 of the interactive object's f08 table D_8011C028; Stg_interactive_object_take_damage selects it when f6E reaches 0. */
void Stg_interactive_object_destroy(u8 *h) {
    StgRec *rec = (StgRec *)h; /* the table passes the record as u8 * */
    StgFx *fx = (StgFx *)func_80031618();

    if (fx != 0) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0;
        fx->f38 = *(StgPos *)((u8 *)rec + 0x310); /* PS1-layout */
        func_80047148(rec, &rec->pos);
        func_80031824((u8 *)rec);
    }
}

/* Calls func_80031824(record_bytes). */
void func_80107384(u8 *record_bytes) {
    func_80031824(record_bytes);
}

s32 Sce_flag_test(u32 n);

/* Readiness test of a stage record: 1 when scene flag 0x400 + f0C is still clear and the
 * signed byte f0E is set (not -1), else 0. States 1 and 7 of Stg_interactive_object_state wait on it; they
 * test only the low byte. Written as an early return: a single `return a && b` form turns
 * into gcc's store-flag tail. */
s32 func_801073A4(StgRec *obj) {
    if (Sce_flag_test(obj->f0C + 0x400) != 0 || (s8)obj->f0E == -1) {
        return 0;
    }
    return 1;
}

/* The check of Stg_interactive_object_state's state 2 (the player is bound to the record): copies the record's 8-byte point +0x180 to its +0xC4 and the player's position into the player's
 * word group at +0xC4, then asks func_80030418 whether the player is blocked toward the record (the probe {2, 9, 4}): returns 1 (go on) when bit 0x10 of its answer is clear,
 * else 0 (the caller releases the player). */
s32 func_80030418(u8 *, u8 *, s16 *, s32 *);
/* Copies the position block at +0x180 of obj to +0xC4 of obj and the pos of D_800B51B0 to its fC4, calls func_80030418(obj, D_800B51B0, {2, 9, 4},
 * buffer); returns 0 when the result has bit 0x10 set, else 1. */
s32 func_801073F0(u8 *obj) {
    s32 res[4];
    s16 probe[3];

    *(StgPos *)(obj + 0xC4) = *(StgPos *)(obj + 0x180); /* PS1-layout */
    ((PL_WORK *)D_800B51B0)->fC4 = ((PL_WORK *)D_800B51B0)->pos;
    probe[0] = 2;
    probe[1] = 9;
    probe[2] = 4;
    if (func_80030418(obj, D_800B51B0, probe, res) & 0x10) {
        return 0;
    }
    return 1;
}

/* The same function as st09's Stg_interactive_object_take_damage (identical asm: tools/families.py). */
/* Reads the packed hit word and updates the actor's health and colour.
 * Sets the defeat state when the hit depletes its health.
 * Called each frame by Stg_interactive_object_countdown and Stg_interactive_object_spawn_three; at zero f6E it selects slot 4 (Stg_interactive_object_destroy). */
void Stg_interactive_object_take_damage(StgRec *rec) {
    u32 amt;
    u32 w;

    w = *(u32 *)&rec->f320; /* vx and vy as one word */
    amt = w & (0x1000000 - 1); /* low 24 bits: the damage amount */
    if ((amt != 0) && (w & 0x38000000)) {
        rec->fB2 = rec->f6E;
        rec->f6E -= amt;
        rec->f30A = 0xA;
        if (rec->f6E <= 0) {
            rec->f08 = 4;
            rec->f09 = 0;
        }
        rec->f15E = 0x7FFF;
    }
}

/* The point an offset (x, y, z) from an object's origin lands on when the object is turned by `yaw` about Y (PS1-layout: a rotation matrix of the angle on the stack, the vector
 * (z, y, -x) rotated by it): an offset whose x is negative is mirrored first (x and z negated, the angle turned half a circle, 0x800). Stores the rotated vector (x, y, z, w)
 * in `out` and returns it.
 * Stg_interactive_object_setup turns its box corner by the heading f56 with it. */
StgPos *Stg_turn_offset_by_heading(StgPos *out, s32 yaw, s16 x, s16 y, s16 z) {
    SVECTOR v;
    StgPos r;
    MATRIX m;

    if (x < 0) {
        x = -x;
        z = -z;
        yaw += 0x800;
    }
    /* matching form: the matrix is initialised with word stores */
    *(s32 *)&m = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0x4) = 0; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0x8) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0xC) = 0; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0x10) = 0x1000; /* PS1-layout */
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 0;
    RotMatrixY(yaw, &m);
    v.vx = z;
    v.vy = y;
    v.vz = -x;
    ApplyMatrixSV(&m, &v, (SVECTOR *)&r);
    *out = r;
    return out;
}

/* Takes a record from func_80031518; if there is one it becomes a kind-3 effect at rec's position raised by 0x3C, with f64 from rec->f56.
 * Calls func_8002FEA4(rec, 0x6E, 0, 0) and func_8001A050(0xB2, &rec->pos) with rec's pos and fix restored from pos2 and fix2.
 * Returns whether a record was taken. The same function as st09's Stg_interactive_object_spawn_ahead (identical asm: tools/families.py).
 * Called by Stg_interactive_object_spawn_three (slot 3 of the interactive object's f08 table) once per spawn. */
s32 Stg_interactive_object_spawn_ahead(StgRec *rec) {
    u8 *obj;
    StgMove *r;
    StgMove *m;

    obj = func_80031518();
    if (obj != NULL) {
        m = (StgMove *)obj;
        r = (StgMove *)rec;
        obj[0] = 3; /* PS1-layout */
        obj[2] = 6; /* PS1-layout */
        obj[3] = 0; /* PS1-layout */
        func_8002FEA4((u8 *)rec, 0x6E, 0, 0);
        r->pos.y -= 0x3C;
        m->pos = r->pos;
        m->fix.x = (s32)((u32)m->pos.x << 0x10);
        m->fix.y = (s32)((u32)m->pos.y << 0x10);
        m->fix.z = (s32)((u32)m->pos.z << 0x10);
        *(u16 *)(obj + 0x64) = rec->f56; /* PS1-layout */
        *(u32 *)(obj + 0x9C) = 0x20; /* PS1-layout */
        *(u32 *)(obj + 0xA0) = 0x10; /* PS1-layout */
        r->pos = r->pos2;
        r->fix = r->fix2;
        func_8001A050(0xB2, &r->pos);
    }
    return obj != NULL;
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
/* The sub-record at 0x4E0 and the two words after it, as func_8010FBB8 keeps its address in a register (PS1-layout: the StgTabRec members, then the flags/link word
 * at 0x14 (0x4F4) and the word func_800341BC reads and writes after it). */
typedef struct {
    s16 f00;        /* 0x00 */
    s16 f02;        /* 0x02 */
    s16 f04;        /* 0x04 */
    s16 f06;        /* 0x06 */
    s16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A */
    u8 posblk[8];   /* 0x0C, the position pair (StgTabRec f0C and f10) */
    u32 f14;        /* 0x14 */
    u32 f18;        /* 0x18 */
} StgTabLink;
PS1_LAYOUT(StgTabLink, 0x1C);
extern u32 D_8011C054[];
void func_80033A28(u8 *arg0);
void func_8003346C(u8 *arg0);
/* The same function as st09's func_8010FBB8 (identical asm: tools/families.py). */
/* Dispatches the actor through D_8011C054 and updates animation from the
 * state change. Calls the collision helper and clears the linked status. */
void func_801076E8(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgMove *m = (StgMove *)rec;
    StgTabLink *t;
    u8 ac; /* u8: widened to s32/u32 the function differs (2 differing lines) */

    rec->fAD = rec->fAC;
    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    rec->f15E = 0x4210;
    t = (StgTabLink *)((u8 *)rec + 0x4E0); /* PS1-layout: the sub-record and the words after it (0x4EC position, 0x4F4 flags/link) */
    t->f02 = rand();
    PS1_FN(StgFn, D_8011C054[rec->f08])(rec);
    if (t->f00 & 0x10) {
        ac = rec->fAC;
        if (rec->fAD != ac) {
            func_800322A8((u8 *)rec, ac, 0);
        } else {
            func_80032488(rec);
        }
    } else {
        func_80033A28((u8 *)rec);
        func_8003346C((u8 *)rec);
    }
    if (rec->f00 & 2) {
        func_8002C8CC((u8 *)rec, 0x100, 0x200, 0);
    }
    if ((rec->f00 & 1) && (t->f00 & 8)) {
        *(Bytes8 *)((u8 *)t + 0xC) = *(Bytes8 *)((u8 *)rec + 0x180); /* PS1-layout: the 8 bytes at 0x180 to 0x4EC */
        func_800341BC((u8 *)t + 0xC /* PS1-layout */, 0xD0, 0, 0x8000, rec->f01, (u8 *)t + 0x14 /* PS1-layout */, (u16)t->f08 | 0x04880008, 0x800000, 0);
    }
    *(u32 *)((u8 *)t + 0x14) = 0; /* PS1-layout: word at 0x4F4 */
}

typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[2];
    s32 f4;         /* 0x04 */
    s32 f8;         /* 0x08 */
    u8 padC[8];
    s32 f14;        /* 0x14 */
    s32 f18;        /* 0x18 */
    u8 pad1C[0x18];
    u32 link34;     /* 0x34, address of a child object (a StgRec) */
    u32 link38;     /* 0x38, address of a child object (a StgRec) */
} Stg4E0Grp;
PS1_LAYOUT(Stg4E0Grp, 0x3C);

extern u32 D_8009884C;
extern u8 D_8011C0A4[];
void Hud_row_take(u8 *, s32, s32, s32, s32);

/* Set-up of a stage object with two child objects (from func_80031518, type 0x25): the links are the group's at +0x4E0; a failed take
 * lets go of the children (func_8003187C, func_800318D8). Sets the group flags, draw words, state row, life (descriptor byte << 5) and the ground
 * height. Byte f03 non-zero: slot flag f107 = -1, mode 1, animation 0 and the HUD row (Hud_row_take); else mode 4, f09 = 0xE, animation 1. */
void func_801078B8(StgRec *obj) {
    Stg4E0Grp *grp = (Stg4E0Grp *)((u8 *)obj + 0x4E0); /* PS1-layout */
    u8 *child;
    s32 life;
    s32 height;

    child = func_80031518();
    grp->link34 = PS1_A(child);
    if (child != 0) {
        PS1_P(StgRec, grp->link34)->f00 = 0x25;
        PS1_P(StgRec, grp->link34)->f02 = 0xA;
        PS1_P(StgRec, grp->link34)->f03 = 0;
        PS1_P(StgRec, grp->link34)->f0C = obj->f01;
        PS1_P(StgRec, grp->link34)->f0D = 2;
        PS1_P(StgRec, grp->link34)->f0E = 0x40;
        PS1_P(StgRec, grp->link34)->f0F = 1;
    } else {
        func_8003187C((u8 *)obj);
    }
    child = func_80031518();
    grp->link38 = PS1_A(child);
    if (child != 0) {
        /* NEEDED: the child is reached through the group's link word (PS1_P(..., grp->link38)) at each store; a local holding the pointer is 34 lines off and 28 B shorter (656 -> 628 B). */
        PS1_P(StgRec, grp->link38)->f00 = 0x25;
        PS1_P(StgRec, grp->link38)->f02 = 0xA;
        PS1_P(StgRec, grp->link38)->f03 = 1;
        PS1_P(StgRec, grp->link38)->f0C = obj->f01;
        PS1_P(StgRec, grp->link38)->f0D = 4;
        if (obj->f03 != 0) {
            PS1_P(StgRec, grp->link38)->f0E = 1;
        } else {
            PS1_P(StgRec, grp->link38)->f0E = 0;
        }
    } else {
        func_8003187C((u8 *)obj);
        func_800318D8(PS1_P(u8, grp->link34));
    }
    obj->f54 = 0;
    obj->f58 = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, 0);
    obj->f158 = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    grp->flags = 0x1E;
    grp->f4 = 0;
    grp->f8 = 0;
    grp->f14 = 0;
    grp->f18 = 0;
    /* NEEDED: the table row is read again through obj->f02 / obj->f03 for the descriptor bytes +0xF and +8; caching obj->f02 in a local is 75 lines off (656 -> 648 B). */
    func_80036478((u8 *)grp + 0x24, PS1_P(u8, PS1_P(u32, D_8009884C)[obj->f02])[obj->f03 * 0x10 + 0xF], -0x60); /* PS1-layout */
    life = PS1_P(u8, PS1_P(u32, D_8009884C)[obj->f02])[obj->f03 * 0x10 + 8] << 5;
    obj->f78 = PS1_A(D_8011C0A4);
    obj->f10 = 0;
    obj->f6E = life;
    obj->fB0 = life;
    obj->fB2 = life;
    height = func_80048E6C((u8 *)obj);
    ((StgMove *)obj)->pos.y = height;
    ((StgMove *)obj)->fix.y = (u32)(s32)height << 16;
    if (obj->f03 != 0) {
        obj->f107 = -1;
        obj->f08 = 1;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        func_800322A8((u8 *)obj, 0, 0);
        Hud_row_take((u8 *)obj, 0, 0, 0x51, 0x203050);
    } else {
        obj->f08 = 4;
        obj->f09 = 0xE;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        func_800322A8((u8 *)obj, 1, 0);
    }
    obj->f15E = 0x4210;
}

s32 func_8010A448(StgRec *);
extern u32 D_8011C068[];
void func_8005D6E8(u8 *);
/* The same function as st09's func_80110018 (identical asm: tools/families.py). */
/* Dispatches the actor through D_8011C068, updates its substate from linked
 * flags and health, and ticks the countdown. On the opening-ruin defeat
 * path, sets event flag 0x606 and removes the actor's HUD row. */
void func_80107B48(StgRec *rec) {
    u16 *fl = (u16 *)rec->f4E0;
    s32 fv;

    if (func_8003648C((u8 *)rec + 0x504, (u8 *)rec) != 0) { /* PS1-layout */
        fl[0] |= 0x20;
    } else {
        fl[0] &= 0xFFDF;
    }
    if (fl[0] & 2) {
        func_8010A448(rec);
    }
    PS1_FN(StgFn, D_8011C068[rec->f09])(rec);
    if (fl[0] & 1) {
        if (rec->f6E <= 0) {
            rec->f09 = 0;
            if (Game_stage[0] == STAGE_OPENING_RUIN) {
                fv = fl[0];
                if (!(fv & 0x40)) {
                    fl[0] = fv | 0x40;
                    func_8001DA8C(0x606);
                    func_8005D6E8((u8 *)rec);
                }
            }
        } else {
            s32 m = rec->f09;
            switch (m) {
            case 2:
                rec->f09 = 1;
                break;
            case 3:
                rec->f09 = rec->f0D;
                break;
            case 0:
            case 4:
                rec->f09 = 3;
                rec->f0D = 1;
                break;
            default:
                if (fl[0] & 0x20) {
                    rec->f09 = 1;
                } else {
                    rec->f09 = 0;
                }
                break;
            }
        }
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
        fl[0] &= 0xFFFE;
    }
    if (((StgTabRec *)fl)->f0A != 0) {
        ((StgTabRec *)fl)->f0A = ((StgTabRec *)fl)->f0A - 1;
    }
}

/* The sub-record at 0x4E0 as func_801101D4 steps it (PS1-layout, 0x40 bytes): a flag halfword, two countdowns (0x0A and 0x3C), the position pair at 0x0C and
 * the block at 0x14 whose first word func_800341BC reads and clears. */
typedef struct {
    u16 f00;        /* 0x00 */
    u8 pad02[0x6];
    u16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A */
    u8 posblk[8];   /* 0x0C */
    u8 blk14[0x28]; /* 0x14, the word func_800341BC reads and clears and the 4 bytes after it (it touches 8) */
    s16 f3C;        /* 0x3C */
    u8 pad3E[0x2];
} StgFlagTab;
PS1_LAYOUT(StgFlagTab, 0x40);
/* The same function as st09's func_801101D4 (identical asm: tools/families.py). */
/* Dispatches the actor through D_8011C068 and updates its state from the
 * linked flags and countdown. Uses func_800341BC to update contact. */
void func_80107D04(StgRec *rec) {
    StgFlagTab *t = (StgFlagTab *)((u8 *)rec + 0x4E0); /* PS1-layout: sub-record behind the record */

    if (func_8003648C((u8 *)rec + 0x504, (u8 *)rec) != 0) { /* PS1-layout */
        t->f00 |= 0x20;
    } else {
        t->f00 &= 0xFFDF;
    }
    if (t->f00 & 2) {
        func_8010A448(rec);
    }
    PS1_FN(StgFn, D_8011C068[rec->f09])(rec); /* f09 is reread here, not cached in a local: a local changes 36 lines */
    if (t->f00 & 1) {
        switch (rec->f09) {
        case 3:
        case 10:
            rec->f09 = rec->f0D;
            break;
        case 4:
            if (rec->f6E <= 0) {
                rec->f09 = 5;
            } else {
                rec->f09 = 8;
            }
            break;
        default:
            rec->f09 = 8;
            break;
        }
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        t->f00 &= 0xFFFE;
    }
    if (t->f0A != 0) {
        t->f0A = t->f0A - 1;
    }
    if (t->f3C != 0) {
        t->f3C = t->f3C - 1;
    }
    if (rec->f00 & 2) {
        func_8002C8CC((u8 *)rec, 0x100, 0x200, 0);
    }
    if ((rec->f00 & 1) && (t->f00 & 8)) {
        *(Bytes8 *)t->posblk = *(Bytes8 *)((u8 *)rec + 0x180); /* PS1-layout: the 8 bytes at 0x180 to 0x4EC */
        func_800341BC(t->posblk, 0xD0, 0, 0x8000, rec->f01, t->blk14, t->f08 | 0x04880000, 0x800000, 0);
    }
    *(u32 *)t->blk14 = 0;
}

/* The same function as st09's func_801103D0 (identical asm: tools/families.py). */
/* Releases the actor through func_8003187C and the two linked records
 * through func_800318D8. */
void func_80107F00(StgRec *rec) {
    func_8003187C((u8 *)rec);
    func_800318D8(PS1_P(u8, *(u32 *)((u8 *)rec + 0x514))); /* PS1-layout */
    func_800318D8(PS1_P(u8, *(u32 *)((u8 *)rec + 0x518))); /* PS1-layout */
}

/* The same function as st09's func_80110410 (identical asm: tools/families.py). */
/* Sets fAC and updates mask 0x01 of the linked flags when the actor's
 * flags and linked status allow it. */
void func_80107F40(StgRec *rec) {
    StgTabLink *t = (StgTabLink *)((u8 *)rec + 0x4E0); /* PS1-layout: the sub-record and the words after it */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 0;
        t->f08 = 0;
        /* fall through */
    case 1:
        if ((t->f00 & 0x20) || (t->f14 & PSX_TAG_ADDR_MASK) != 0) {
            t->f00 = t->f00 | 1;
        }
        break;
    }
}

typedef struct {
    u8 pad0[4];
    s16 cnt;
    s16 f6;
    s16 f8;
    u8 padA[0xA];
    u32 f14;
} Stg4E0;

/* A patrol step of a stage object (PS1-layout: the group at +0x4E0, its counter at +0x4E4 and pause at +0x4E6), phase byte +0xA. Phase 0 sets animation +0xAC = 1 and the counter
 * +0x4E4 = 0x50, +0x4E8 = 0, and falls into phase 1. Phase 1: with the distance word +0x80 at most 0xC7FFF the object is close, takes its animation from +0xAD and asks func_80031DCC
 * whether the player lies within 0x800 of its heading (mode +9 = 6; else +9 = 3 with +0xD = 6) and ends the phase. Otherwise the counter counts down (negative: the same bearing
 * test gives mode 2, or 3 with +0xD = 2, and the pause +0x4E6 = 0x3C), the heading +0x56 turns toward the player (func_80031BEC, limit 0x20), the object moves (func_8002FEA4 with
 * 0x100), takes func_8004B414's hit mask, plays sound 0xC8 every fourth frame (+0xA4) and drops to the ground (func_80048E6C into +0x16 and the fixed-point +0x20). A height more
 * than 0x20 from +0x2E restores the motion block from its second copy, and that or a hit in the mask 0xF00 gives mode +9 = 3, +0xD = 1 and ends the phase. */
void func_80107FAC(StgRec *obj) {
    Stg4E0 *t = (Stg4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 hit;
    s32 h;
    s32 y;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 1;
        t->cnt = 0x50;
        t->f8 = 0;
        /* fall through */
    case 1:
        if ((u32)obj->f80 <= 0xC7FFF) {
            obj->fAC = obj->fAD;
            if (func_80031DCC((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x80, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) != 0) {
                obj->f09 = 6;
            } else {
                obj->f09 = 3;
                obj->f0D = 6;
            }
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            return;
        }
        t->cnt--;
        if (t->cnt < 0) {
            if (func_80031DCC((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x80, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) != 0) {
                obj->f09 = 2;
            } else {
                obj->f09 = 3;
                obj->f0D = 2;
            }
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            t->f6 = 0x3C;
        }
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x20)) & 0xFFF;
        func_8002FEA4((u8 *)obj, 0x100, 0, 0);
        hit = func_8004B414((u8 *)obj);
        if ((obj->fA4 & 3) == 0) {
            func_8001A050(0xC8, &obj->pos);
        }
        h = func_80048E6C((u8 *)obj);
        obj->pos.y = h;
        ((StgMove *)obj)->fix.y = (u32)(s32)h << 16;
        y = obj->pos.y;
        if (y - ((StgMove *)obj)->pos2.y >= 0 ? y - ((StgMove *)obj)->pos2.y >= 0x21 : ((StgMove *)obj)->pos2.y - y >= 0x21) {
            obj->f09 = 3;
            obj->f0D = 1;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->fAC = obj->fAD;
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            return;
        }
        if (hit & 0xF00) {
            obj->f09 = 3;
            obj->f0D = 1;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->fAC = obj->fAD;
        }
        return;
    }
}

typedef struct {
    u8 pad00[8];
    u16 f08;
    u8 pad0A[0x32];
    s16 f3C;
} St00Patrol;
PS1_LAYOUT(St00Patrol, 0x3E);

extern s16 D_8011C0B4[4];
extern s16 D_8011C0C0[4];
extern s16 D_8011C12C[4];

/* Update the patrol state, turning toward the player and probing the ground as it moves.
 * MATCHING since m7-stagerule1 (F687): the C of st09 func_801106F0 (identical asm). */
void func_80108220(StgRec *rec) {
    St00Patrol *tail = (St00Patrol *)((u8 *)rec + 0x4E0); /* PS1-layout */
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    s32 ground_y;
    u32 dist_x;
    u32 dist_z;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 1;
        tail->f08 = 0;
        /* fall through */
    case 1:
        dist_x = player->pos.x - D_8011C0B4[0];
        dist_z = player->pos.z - D_8011C0B4[1];
        if (dist_x < (u32)D_8011C0B4[2] && dist_z < (u32)D_8011C0B4[3]) {
            rec->f09 = 0xA;
            rec->f0D = 9;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            return;
        }
        dist_x = D_800B51C4[0] - D_8011C12C[0];
        dist_z = D_800B51C8[0] - D_8011C12C[1];
        if ((u32)D_8011C12C[2] < dist_x || (u32)D_8011C12C[3] < dist_z) {
            rec->f09 = 0;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            /* NEEDED: fAD is read again below; caching it in a local gives 688 B, 21 lines off against 692 B, 0 off */
            rec->fAC = rec->fAD;
            return;
        }
        if ((u32)rec->f80 <= 0xC7FFF) {
            rec->fAC = rec->fAD;
            if (func_80031DCC((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x80, (VECTOR *)&player->fix, (s32)player->rot.y, 0x800) != 0) {
                rec->f09 = 0xD;
            } else {
                rec->f09 = 3;
                rec->f0D = 0xD;
            }
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            return;
        }
        if (tail->f3C == 0 && (u32)rec->f80 > 0x200000) {
            if (func_80031DCC((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x400, (VECTOR *)&player->fix, (s32)player->rot.y, 0x800) != 0) {
                rec->f09 = 0xC;
            } else {
                rec->f09 = 3;
                rec->f0D = 0xC;
            }
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            return;
        }
        func_8002FEA4((u8 *)rec, 0x100, 0, 0);
        func_8004B414((u8 *)rec);
        if ((rec->fA4 & 3) == 0) {
            func_8001A050(0xC8, &rec->pos);
        }
        ground_y = func_80048E6C((u8 *)rec);
        rec->pos.y = ground_y;
        ((StgMove *)rec)->fix.y = (u32)(s32)ground_y << 16;
        dist_x = rec->pos.x - D_8011C0C0[0];
        dist_z = rec->pos.z - D_8011C0C0[1];
        if ((u32)D_8011C0C0[2] < dist_x || (u32)D_8011C0C0[3] < dist_z) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 0xB;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        }
        return;
    }
}

s32 func_80031E60(VECTOR *, s32, s32, VECTOR *, s32, s32);
extern s16 D_8011C14C[3];

/* A patrol step of a stage object (PS1-layout: the group at +0x4E0, its counter at +0x4E4, pause at +0x4E6, word at +0x4F4), phase byte +0xA. Phase 0 sets animation +0xAC = 2, +0x4E8 = 0
 * and reloads the counter from the pause, and falls into phase 1. Phase 1 counts the counter down; negative, bit 0x02000000 of the group word +0x4F4 or a distance word +0x80 of at
 * most 0x47FFF set group flag bit 0 and return. Otherwise the object moves (func_8002FEA4 with 0x200), takes func_8004B414's hit mask and drops to the ground (func_80048E6C): a
 * height more than 0x20 from +0x2E (the motion block is restored from its second copy) or a hit in the mask 0xF00 gives mode +9 = 3, +0xD = 2, the phase cleared and the pause
 * +0x4E6 = the counter; func_80031E60's answer (the player's bearing) gives +0xD = 1 the same way. With +0xA6 = 1 it throws three effects (func_80031618: type 5, byte +2 = 0x80,
 * +3 = 0x42, offset D_8011C14C[i] from the object) at the positions it moves through, then func_800398F8 and sound 0xC2. */
void func_801084D4(StgRec *obj) {
    Stg4E0 *t = (Stg4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgFx *fx;
    s32 hit;
    s32 y;
    s32 h;
    s32 i;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 2;
        t->f8 = 0;
        t->cnt = t->f6;
        /* fall through */
    case 1:
        t->cnt--;
        if (t->cnt < 0 || (t->f14 & 0x02000000) || (u32)obj->f80 <= 0x47FFF) {
            *(u16 *)t |= 1;
            return;
        }
        func_8002FEA4((u8 *)obj, 0x200, 0, 0);
        hit = func_8004B414((u8 *)obj);
        h = func_80048E6C((u8 *)obj);
        obj->pos.y = h;
        ((StgMove *)obj)->fix.y = (u32)(s32)h << 16;
        y = obj->pos.y;
        if (y - ((StgMove *)obj)->pos2.y >= 0 ? y - ((StgMove *)obj)->pos2.y >= 0x21 : ((StgMove *)obj)->pos2.y - y >= 0x21) {
            obj->f09 = 3;
            obj->f0D = 2;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->fAC = obj->fAD;
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            t->f6 = t->cnt;
            return;
        }
        if (hit & 0xF00) {
            obj->f09 = 3;
            obj->f0D = 2;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->fAC = obj->fAD;
            t->f6 = t->cnt;
            return;
        }
        if (func_80031E60((VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800, (VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x400) != 0) {
            obj->f09 = 3;
            obj->f0D = 1;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->fAC = obj->fAD;
            t->f6 = t->cnt;
            return;
        }
        if (obj->fA6 == 1) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 0x42;
                    func_8002FEA4((u8 *)obj, D_8011C14C[i], 0, 0);
                    fx->f38 = ((StgMove *)obj)->pos;
                    fx->f38.y = func_80048E6C((u8 *)obj);
                    ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
                    ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
                }
            }
            func_800398F8(0x1E, 0x7D0, 0x1388, (s16 *)&((StgMove *)obj)->pos);
            func_8001A050(0xC2, &((StgMove *)obj)->pos);
        }
        return;
    }
}

/* The sub-record at 0x4E0 as func_80110CA0 steps it (PS1-layout, 0x44 bytes): a flag halfword, a frame countdown, a spare halfword, the index of the
 * current table entry and the address of the entry table (StgSeqEnt). */
typedef struct {
    u16 f00;        /* 0x00 */
    u8 pad02[0x2];
    u16 f04;        /* 0x04 */
    u8 pad06[0x2];
    s16 f08;        /* 0x08 */
    u8 pad0A[0x34];
    s16 f3E;        /* 0x3E */
    u32 f40;        /* 0x40, address of a StgSeqEnt table (PS1_P) */
} StgSeqTab;
PS1_LAYOUT(StgSeqTab, 0x44);
/* One 12-byte entry of that table: a heading step and the box (origin and extent) the record must stay in. */
typedef struct {
    u16 f00;        /* 0x00 */
    u8 pad02[0x2];
    s16 f04;        /* 0x04 */
    s16 f06;        /* 0x06 */
    s16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A */
} StgSeqEnt;
PS1_LAYOUT(StgSeqEnt, 0xC);
extern u8 D_8011C0C8[];
extern u8 D_8011C0F8[];
extern s16 D_8011C154[3];
/* The same function as st09's func_80110CA0 (identical asm: tools/families.py). */
/* Advances the actor's table-driven movement and turns, sampling ground
 * height through func_80048E6C. Uses fA6 to trigger sounds and effects. */
void func_801087D0(StgRec *rec) {
    StgSeqTab *t;
    StgSeqEnt *e;
    StgFx *fx;
    s32 i;
    s16 y; /* narrow: the result is stored to pos.y and shifted from the same register */
    u32 dx; /* both differences are taken before the test: the second subtraction then fills the branch delay slot */
    u32 dz;

    t = (StgSeqTab *)((u8 *)rec + 0x4E0); /* PS1-layout: sub-record behind the record */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 2;
        t->f04 = 0x20;
        t->f08 = 0;
        t->f3E = 0;
        t->f00 &= 0xFFFB;
        if (rec->f56 >= 0x801) {
            t->f40 = PS1_A(D_8011C0C8);
        } else {
            t->f40 = PS1_A(D_8011C0F8);
        }
        /* fall through */
    case 1:
        e = PS1_P(StgSeqEnt, t->f3E * 0xC + t->f40); /* index scaled first, then the base, as the original adds them */
        dx = ((StgMove *)rec)->pos.x - e->f04;
        dz = ((StgMove *)rec)->pos.z - e->f06;
        if (dx < (u32)e->f08 && dz < (u32)e->f0A) {
            t->f04 = t->f04 - 1;
            if ((s16)t->f04 < 0) {
                t->f04 = 0x20;
                t->f3E = t->f3E + 1;
                if (t->f3E >= 4) {
                    rec->state = 2;
                    rec->fAC = 2;
                    t->f04 = 0x20;
                    goto step_fall;
                }
            } else {
                rec->fAC = 3;
                rec->f56 = (rec->f56 + PS1_P(StgSeqEnt, t->f3E * 0xC + t->f40)->f00) & 0xFFF;
                return;
            }
        } else {
            rec->fAC = 2;
            func_8002FEA4((u8 *)rec, 0x200, 0, 0);
            func_8004B414((u8 *)rec);
            y = func_80048E6C((u8 *)rec);
            ((StgMove *)rec)->pos.y = y;
            rec->f20 = (u32)y << 16;
        }
        if (rec->fA6 & 1) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 0x42;
                    fx->f0D = 2;
                    func_8002FEA4((u8 *)rec, D_8011C154[i], 0, 0);
                    fx->f38 = ((StgMove *)rec)->pos;
                    fx->f38.y = func_80048E6C((u8 *)rec);
                    ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                    ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
                }
            }
            func_800398F8(0x1E, 0x7D0, 0x1388, (s16 *)&((StgMove *)rec)->pos);
            func_8001A050(0xC2, &((StgMove *)rec)->pos);
        }
        break;
    case 2:
step_fall:
        func_8002FEA4((u8 *)rec, 0x200, 0, 0);
        func_8004B414((u8 *)rec);
        y = func_80048E6C((u8 *)rec);
        ((StgMove *)rec)->pos.y = y;
        rec->f20 = (u32)y << 16;
        if (rec->fA6 & 1) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 0x42;
                    fx->f0D = 2;
                    func_8002FEA4((u8 *)rec, D_8011C154[i], 0, 0);
                    fx->f38 = ((StgMove *)rec)->pos;
                    ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                    ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
                }
            }
            func_800398F8(0x1E, 0x7D0, 0x1388, (s16 *)&((StgMove *)rec)->pos);
            func_8001A050(0xC2, &((StgMove *)rec)->pos);
        }
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 < 0) {
            t->f00 |= 5;
        }
        break;
    }
}

/* Turn state at the actor's +0x4E0. */
typedef struct {
    u16 flags, f02, countdown, f06, f08;
} St00TurnState;
PS1_LAYOUT(St00TurnState, 10);

/* Turns toward the player over twelve steps, sets the turn flag at expiry,
 * and plays sound 0xC8 on alternating frames. */
void func_80108C18(StgRec *rec) {
    St00TurnState *turnState = (St00TurnState *)rec->f4E0;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s16 turn; /* NEEDED: s32 is 8 lines off, 296 vs 304 bytes; asm sign-extends the quotient with sll/sra. */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 3;
        turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) / 12;
        turnState->countdown = 12;
        turnState->f08 = 0;
        rec->f66 = turn < 0 ? -turn : turn;
        /* fall through */
    case 1:
        turnState->countdown--;
        if ((s16)turnState->countdown <= 0)
            turnState->flags |= 1;
        turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->f66);
        rec->f56 = ((u32)rec->f56 + (u32)turn) & 0xFFF;
        if (rec->fA4 & 1)
            func_8001A050(0xC8, &rec->pos);
        break;
    }
}

extern u16 D_8011C0F0[4];
extern u16 D_8011C0CC[4];
/* The same function as st09's Stg_turn_to_box_midpoint (identical asm: tools/families.py). */
/* Chooses a box midpoint using player position and actor facing.
 * Steps the actor's yaw and sets mask 0x01 of the linked flags on completion. */
void Stg_turn_to_box_midpoint(StgRec *rec) {
    u16 *fl = (u16 *)((u8 *)rec + 0x4E0); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0; /* held in a register across the switch, as the original does */
    SVECTOR goal;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 3;
        if (rec->f56 > 0x800) {
            if (func_80031DCC((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x400, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) == 0) {
                goal.vy = 0;
                goal.vx = D_8011C0F0[0] + ((s16)D_8011C0F0[2] >> 1);
                goal.vz = D_8011C0F0[1] + ((s16)D_8011C0F0[3] >> 1);
            } else {
                goto near_box; /* both branches reach one shared copy of the near-box code */
            }
        } else if (func_80031DCC((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x400, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) != 0) {
            goal.vy = 0;
            goal.vx = D_8011C0F0[0] + ((s16)D_8011C0F0[2] >> 1);
            goal.vz = D_8011C0F0[1] + ((s16)D_8011C0F0[3] >> 1);
        } else {
near_box:
            goal.vy = 0;
            goal.vx = D_8011C0CC[0] + ((s16)D_8011C0CC[2] >> 1);
            goal.vz = D_8011C0CC[1] + ((s16)D_8011C0CC[3] >> 1);
        }
        rec->f66 = func_80031BEC((SVECTOR *)&rec->pos, &goal, rec->f56, 0x800) / 12;
        fl[2] = 0xC;
        fl[4] = 0;
        /* fallthrough */
    case 1:
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        if (rec->fA4 & 1) {
            func_8001A050(0xC8, &rec->pos);
        }
        fl[2]--;
        if ((s16)fl[2] <= 0) {
            if (rec->f56 > 0x800) {
                rec->f56 = 0xC00;
            } else {
                rec->f56 = 0x400;
            }
            fl[0] |= 1;
        }
        return;
    }
}

/* Switch on state. State 0: sets state to 1, fAC to 3, the halfword at +0x4E4 to 0x10 and the one
 * at +0x4E8 to 0, then falls into state 1. State 1: f56 = (f56 + 0x80) & 0xFFF; when mask 0x01 of
 * fA4 is set, func_8001A050(0xC8, &pos); then the halfword at +0x4E4 is decremented and, when it is
 * <= 0 (signed), mask 0x01 is set in the halfword at +0x4E0. */
void func_80108F80(StgRec *rec) {
    StgTabLink *t = (StgTabLink *)((u8 *)rec + 0x4E0); /* PS1-layout: the sub-record and the words after it */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 3;
        t->f04 = 0x10;
        t->f08 = 0;
        /* fall through */
    case 1:
        rec->f56 = (rec->f56 + 0x80) & 0xFFF;
        if (rec->fA4 & 1) {
            func_8001A050(0xC8, &rec->pos);
        }
        /* t->f04 is reread for the test: cached in a local it gives 4 differing lines, 184 -> 180 B (formlint) */
        t->f04 = t->f04 - 1;
        if (t->f04 <= 0) {
            t->f00 = t->f00 | 1;
        }
        break;
    }
}

/* The same function as st09's func_80111508 (identical asm: tools/families.py). */
/* Moves the actor during its countdown and samples the ground height.
 * Restores the previous position when the height change exceeds the limit. */
void func_80109038(StgRec *rec) {
    u16 *fl = (u16 *)((u8 *)rec + 0x4E0); /* PS1-layout */
    s32 v;
    s32 d;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 4;
        rec->f44 = 0;
        fl[2] = 0x1C;
        fl[4] = 0;
        fl[0] &= 0xFFFB;
        /* fallthrough */
    case 1:
        fl[2]--;
        if ((s16)fl[2] <= 0) {
            fl[0] |= 5;
        }
        func_8002FEA4((u8 *)rec, (s32)((u32)(s32)rec->f44 << 3), 0, 0);
        func_8004B414((u8 *)rec);
        v = func_80048E6C((u8 *)rec);
        ((StgMove *)rec)->pos.y = v; /* PS1-layout */
        ((StgMove *)rec)->fix.y = (s32)((u32)v << 0x10); /* PS1-layout */
        d = ((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y; /* PS1-layout */
        if (d >= 0) {
            if (d < 0x21) {
                return;
            }
            /* the copy is written in both arms (a shared tail or a goto does not match) */
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2; /* PS1-layout */
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2; /* PS1-layout */
            return;
        }
        if (((StgMove *)rec)->pos2.y - ((StgMove *)rec)->pos.y >= 0x21) { /* PS1-layout */
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2; /* PS1-layout */
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2; /* PS1-layout */
        }
        return;
    }
}

/* The sub-record at 0x4E0 of the record func_80111B08 steps (PS1-layout: only the fields seen): a flag halfword, a frame countdown, a spare halfword
 * and the addresses of two linked objects (StgRec). */
typedef struct {
    u16 f00;        /* 0x00 */
    u8 pad02[0x2];
    u16 f04;        /* 0x04 */
    u8 pad06[0x2];
    s16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A */
    u8 pad0C[0x8];
    u32 f14;        /* 0x14, the hit word (0x4F4): low 24 bits the damage, bits 27-28 hit flags */
    u8 pad18[0x1C];
    u32 f34;        /* 0x34, address of an object (a StgRec) */
    u32 f38;        /* 0x38, address of an object (a StgRec) */
} StgSeq4E0;
PS1_LAYOUT(StgSeq4E0, 0x3C);
extern u16 D_8011C15C[];
/* State handler of an actor with two linked objects (the sub-record at +0x4E0 holds a frame countdown at +4 and the addresses of the linked objects at +0x34 and
 * +0x38). States 0 and 1 count 0x12 frames down and, every fourth frame, make an effect (kind 5) at the position of the next of the vectors at +0x180: the heading
 * is turned by an entry of D_8011C15C, func_8002FEA4 moves the actor to that vector, the moved position goes to the effect and the actor's position, motion and
 * heading are put back. State 2 counts 4 more frames and sets six byte slots (+0xFB + 4 * i, i = 6..11) to -1. State 3 calls func_8002FEA4 with the angle step f46 (which
 * grows by f4E) while the height sinks by 0x46; when func_8004B414 reports bit 12 it clears bit 1 of the flags, asks func_80031E60 for a turn result, sets byte +9 of
 * each linked object that is not flagged (1 or 2), clears their state halfwords, makes up to six effects (one per vector) and moves to state 4. State 4 waits until bit 0
 * of byte +0xE is set on both linked objects, then calls func_8005D6E8, func_8003187C and func_800318D8 (on the actor and on each linked object) and func_80047228.
 * The same function as st09's func_80111650 (identical asm: tools/families.py). */
void func_80109180(StgRec *actor) {
    StgSeq4E0 *seq;
    StgFx *effect;
    StgPos saved_pos;
    StgPos32 saved_fix;
    PL_WORK *player;
    StgRec *linked;
    s16 i; /* s16 needed: s32 is 96 differing lines, 1208 -> 1188 B; asm: `sll v0,s2,16; sra v0,v0,16` narrows the counter (s2/v0) that an addiu steps */
    u32 frames;
    u16 step; /* u16 needed: u32 or s32 is 2 differing lines */

    seq = (StgSeq4E0 *)((u8 *)actor + 0x4E0); /* PS1-layout: sub-record behind the record */
    player = (PL_WORK *)D_800B51B0;
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->f0B = 0;
        seq->f04 = 0x12;
    case 1:
        frames = seq->f04 - 1;
        seq->f04 = frames;
        if ((s16)frames < 0) { /* (s16) kept: without it 22 differing lines, 1208 -> 1164 B */
            actor->state = 2;
            actor->fAC = 4;
            actor->fAD = 0xFF;
            seq->f04 = 4;
            goto case2;
        }
        if ((frames & 3) == 0) {
            effect = (StgFx *)func_80031618();
            if (effect != NULL) {
                effect->kind = 5;
                effect->f2 = 0x80;
                effect->f3 = 0x40;
                saved_pos = actor->pos;
                saved_fix = ((StgMove *)actor)->fix;
                actor->f56 = (actor->f56 + D_8011C15C[actor->f0B]) & 0xFFF;
                actor->pos = *(StgPos *)&actor->f180[actor->f0B];
                func_8002FEA4((u8 *)actor, 0xB40, 0, 0);
                effect->f38 = actor->pos;
                actor->pos = saved_pos;
                ((StgMove *)actor)->fix = saved_fix;
                actor->f56 = (actor->f56 - D_8011C15C[actor->f0B]) & 0xFFF;
            }
            actor->f0B = actor->f0B + 1;
        }
        break;
    case 2:
    case2:
        seq->f04 = seq->f04 - 1;
        if ((s16)seq->f04 >= 0) { /* (s16) kept: without it 29 differing lines, 1208 -> 1132 B */
            break;
        }
        actor->state = 3;
        actor->f46 = 0;
        actor->f4E = 4;
        for (i = 6; i < 12; i++) {
            *(s8 *)((u8 *)actor + ((u32)(s32)i << 2) + 0xFB) = -1; /* PS1-layout: the top byte of the word at 0xF8 + 4 * i */
        }
    case 3:
        func_8002FEA4((u8 *)actor, 0, actor->f46 * 16, 0); /* f46 is read twice, not cached: a local changes 43 lines, 1208 -> 1204 B */
        step = actor->f46;
        step = step + actor->f4E;
        actor->f46 = step;
        actor->f20 = (u32)(*(u16 *)&actor->pos.y = actor->pos.y - 0x46) << 16; /* the stored halfword, shifted up: the original shifts the register it stored */
        if (func_8004B414((u8 *)actor) & 0x1000) {
            actor->f00 &= 0xFD;
            i = func_80031E60((VECTOR *)&player->fix, (s32)player->rot.y, 0x800, (VECTOR *)&((StgMove *)actor)->fix, actor->f56, 0x400);
            linked = PS1_P(StgRec, seq->f34);
            if (!(linked->f0E & 1)) { /* linked->f0E is read four times, not cached: a local changes 6 lines, 1208 -> 1196 B */
                linked->f09 = ((linked->f0E & 0x10) || i != 0) ? 2 : 1;
            }
            linked = PS1_P(StgRec, seq->f38);
            if (!(linked->f0E & 1)) {
                linked->f09 = ((linked->f0E & 0x10) || i != 0) ? 2 : 1;
            }
            ((StgStateHw *)PS1_P(StgRec, seq->f34))->state_f0B = 0;
            ((StgStateHw *)PS1_P(StgRec, seq->f38))->state_f0B = 0;
            for (i = 0; i < 6; i++) {
                effect = (StgFx *)func_80031618();
                if (effect == NULL) {
                    break;
                }
                effect->kind = 5;
                effect->f2 = 0x80;
                effect->f3 = 0x40;
                effect->f38 = *(StgPos *)&actor->f180[i];
                *(s8 *)((u8 *)actor + ((u32)(s32)i << 2) + 0xFB) = -1; /* PS1-layout */
            }
            actor->state = 4;
        }
        actor->f20 = (u32)(*(u16 *)&actor->pos.y = actor->pos.y + 0x46) << 16;
        break;
    case 4:
        if ((PS1_P(StgRec, seq->f34)->f0E & 1) && (PS1_P(StgRec, seq->f38)->f0E & 1)) {
            func_8005D6E8((u8 *)actor);
            func_8003187C((u8 *)actor);
            func_800318D8((u8 *)PS1_P(StgRec, seq->f34));
            func_800318D8((u8 *)PS1_P(StgRec, seq->f38));
            func_80047228(actor, &actor->f180[0], actor->f03);
        }
        break;
    }
}

extern s16 D_8011C168[3];
/* The same function as st09's func_80111B08 (identical asm: tools/families.py). */
/* Runs the timed animation sequence and updates the linked records.
 * Requests sounds and tries to allocate effects during the sequence. */
void func_80109638(StgRec *rec) {
    StgSeq4E0 *t;
    StgFx *fx;
    s32 i;

    t = (StgSeq4E0 *)((u8 *)rec + 0x4E0); /* PS1-layout: sub-record behind the record */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 0xB;
        t->f04 = 0xD;
        t->f08 = 0;
        func_8001A050(0xBF, &rec->pos);
        /* fallthrough */
    case 1:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        rec->state = 2;
        t->f04 = 0xA;
        PS1_P(StgRec, t->f34)->f09 = 3;
        PS1_P(StgRec, t->f38)->f09 = 3;
        ((StgStateHw *)PS1_P(StgRec, t->f34))->state_f0B = 0;
        ((StgStateHw *)PS1_P(StgRec, t->f38))->state_f0B = 0;
        /* fallthrough */
    case 2:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        rec->state = 3;
        rec->fAC = rec->fAC + 1;
        t->f04 = 0x14;
        func_8001A050(0xC0, &rec->pos);
        /* fallthrough */
    case 3:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 < 0) {
            rec->state = 4;
            t->f04 = 0xA;
            goto count_pause;
        }
        if ((s16)t->f04 == 3) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 0x42;
                    func_8002FEA4((u8 *)rec, D_8011C168[i], 0, 0);
                    fx->f38 = ((StgMove *)rec)->pos;
                    ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                    ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
                }
            }
            func_800398F8(0x1E, 0x7D0, 0x1388, (s16 *)&rec->pos);
            func_8001A050(0xC1, &rec->pos);
        }
        break;
    case 4:
    count_pause: /* case 4, also entered from case 3 once its countdown runs out */
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        rec->state = 5;
        rec->fAC = rec->fAC + 1;
        t->f04 = 0xF;
        /* fallthrough */
    case 5:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 < 0) {
            t->f00 = t->f00 | 1;
        }
        break;
    }
}

extern s16 D_8011C170[3];
/* The same function as st09's func_80111DC0 (identical asm: tools/families.py). */
/* Runs the timed animation sequence, updating the linked records and
 * requesting sounds and effects. Selects the next substate at the end. */
void func_801098F0(StgRec *rec) {
    StgSeq4E0 *t;
    StgFx *fx;
    s32 i;
    s32 prev;

    t = (StgSeq4E0 *)((u8 *)rec + 0x4E0); /* PS1-layout: sub-record behind the record */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 0xB;
        t->f04 = 0xD;
        t->f08 = 0;
        func_8001A050(0xBF, &rec->pos);
        /* fallthrough */
    case 1:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        rec->state = 2;
        t->f04 = 0xA;
        PS1_P(StgRec, t->f34)->f09 = 3;
        PS1_P(StgRec, t->f38)->f09 = 3;
        ((StgStateHw *)PS1_P(StgRec, t->f34))->state_f0B = 0;
        ((StgStateHw *)PS1_P(StgRec, t->f38))->state_f0B = 0;
        /* fallthrough */
    case 2:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        rec->state = 3;
        rec->fAC = rec->fAC + 1;
        t->f04 = 0x14;
        func_8001A050(0xC0, &rec->pos);
        /* fallthrough */
    case 3:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 < 0) {
            rec->state = 4;
            t->f04 = 0xA;
            goto count_pause;
        }
        if ((s16)t->f04 == 3) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 0x42;
                    fx->f0D = 2;
                    func_8002FEA4((u8 *)rec, D_8011C170[i], 0, 0);
                    fx->f38 = ((StgMove *)rec)->pos;
                    ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                    ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
                }
            }
            func_800398F8(0x1E, 0x7D0, 0x1388, (s16 *)&rec->pos);
            func_8001A050(0xC1, &rec->pos);
        }
        break;
    case 4:
    count_pause: /* case 4, also entered from case 3 once its countdown runs out */
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        rec->state = 5;
        rec->fAC = rec->fAC + 1;
        t->f04 = 0xF;
        /* fallthrough */
    case 5:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 < 0) {
            if ((u32)rec->f80 <= 0xC7FFF) {
                prev = rec->fAD; /* read in each arm, as the original loads it before the stores */
                rec->f09 = 3;
                rec->f0D = 0xD;
            } else {
                prev = rec->fAD;
                rec->f09 = 0xA;
                rec->f0D = 8;
            }
            ((StgStateHw *)rec)->state_f0B = 0;
            rec->fAC = prev;
        }
        break;
    }
}

/* A phase handler of the +0x4E0 actor slot (PS1-layout; byte +0xA is the phase, g = the group at +0x4E0 with the countdown halfword +4 and the pointers to two
 * child records at +0x34 / +0x38; the twin of func_80109F6C and of st09 func_801120A8). Phase 0 clears group flag 4, sets the animation 6, the countdown 0x32 and
 * plays sound 0xC3, then falls into phase 1: the countdown runs out, then phase 2 (countdown 0x14); while it runs, the player outside the window (0x100 around the
 * record's yaw, 0x800 around the player's) sends the record to phase 4 (animation 9, countdown 0xB), and at countdown 8 the children that do not have flag 1 get
 * their state 4 and both children their phase cleared (sound 0xC4). Phase 2 waits for the countdown 0 and flag 4/1 of both children (clears flag 4, countdown
 * 0xA), phase 3 the same with flag 2/1 (clears flag 2, countdown 0xB; while waiting at 0 it raises flag 8 of both children). Phase 4 counts down and then picks
 * the record state 2 (the player inside the 0x80 window) or 3 with f0D = 2, clears the phase, sets the halfword +6 to 0x3C and group flag 4. */
void func_80109BD8(StgRec *obj) {
    u8 *g = (u8 *)obj + 0x4E0; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 t;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 6;
        *(u16 *)(g + 4) = 0x32; /* PS1-layout */
        *(u16 *)(g + 8) = 0; /* PS1-layout */
        *(u16 *)g &= 0xFFFB;
        func_8001A050(0xC3, &obj->pos);
    case 1:
        t = *(u16 *)(g + 4) - 1; /* PS1-layout */
        *(u16 *)(g + 4) = t; /* PS1-layout */
        if ((s32)((u32)t << 16) < 0) {
            obj->state = 2;
            obj->fAC = obj->fAC + 1;
            *(u16 *)(g + 4) = 0x14; /* PS1-layout */
        } else {
            if (func_80031DCC((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x100, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) == 0) {
                obj->state = 4;
                obj->fAC = 9;
                *(u16 *)(g + 4) = 0xB; /* PS1-layout */
                return;
            }
            if (*(s16 *)(g + 4) == 8) { /* PS1-layout */
                if (!(PS1_P(StgRec, *(u32 *)(g + 0x34))->f0E & 1)) { /* PS1-layout */
                    PS1_P(StgRec, *(u32 *)(g + 0x34))->f09 = 4; /* PS1-layout */
                }
                if (!(PS1_P(StgRec, *(u32 *)(g + 0x38))->f0E & 1)) { /* PS1-layout */
                    PS1_P(StgRec, *(u32 *)(g + 0x38))->f09 = 4; /* PS1-layout */
                }
                *(u16 *)((u8 *)PS1_P(StgRec, *(u32 *)(g + 0x34)) + 0xA) = 0; /* PS1-layout */
                *(u16 *)((u8 *)PS1_P(StgRec, *(u32 *)(g + 0x38)) + 0xA) = 0; /* PS1-layout */
                func_8001A050(0xC4, &obj->pos);
            }
            return;
        }
    case 2:
        if (*(s16 *)(g + 4) /* PS1-layout */ == 0 && (PS1_P(StgRec, *(u32 *)(g + 0x34) /* PS1-layout */)->f0E & 5) && (PS1_P(StgRec, *(u32 *)(g + 0x38) /* PS1-layout */)->f0E & 5)) {
            obj->state = 3;
            obj->fAC = obj->fAC + 1;
            *(u16 *)(g + 4) = 0xA; /* PS1-layout */
            *(s8 *)&PS1_P(StgRec, *(u32 *)(g + 0x34))->f0E &= ~4; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
            *(s8 *)&PS1_P(StgRec, *(u32 *)(g + 0x38))->f0E &= ~4; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
        } else {
            if (*(s16 *)(g + 4) != 0) { /* PS1-layout */
                *(u16 *)(g + 4) /* PS1-layout */ = *(u16 *)(g + 4) /* PS1-layout */ - 1;
            }
            return;
        }
    case 3:
        if (*(s16 *)(g + 4) /* PS1-layout */ == 0 && (PS1_P(StgRec, *(u32 *)(g + 0x34) /* PS1-layout */)->f0E & 3) && (PS1_P(StgRec, *(u32 *)(g + 0x38) /* PS1-layout */)->f0E & 3)) {
            obj->state = 4;
            obj->fAC = obj->fAC + 1;
            *(u16 *)(g + 4) = 0xB; /* PS1-layout */
            *(s8 *)&PS1_P(StgRec, *(u32 *)(g + 0x34))->f0E &= ~2; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
            *(s8 *)&PS1_P(StgRec, *(u32 *)(g + 0x38))->f0E &= ~2; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
        } else {
            if (*(s16 *)(g + 4) != 0) { /* PS1-layout */
                *(u16 *)(g + 4) /* PS1-layout */ = *(u16 *)(g + 4) /* PS1-layout */ - 1;
            } else {
                PS1_P(StgRec, *(u32 *)(g + 0x34))->f0E |= 8; /* PS1-layout */
                PS1_P(StgRec, *(u32 *)(g + 0x38))->f0E |= 8; /* PS1-layout */
            }
            return;
        }
    case 4:
        t = *(u16 *)(g + 4) - 1; /* PS1-layout */
        *(u16 *)(g + 4) = t; /* PS1-layout */
        if ((s32)((u32)t << 16) < 0) {
            if (func_80031DCC((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x80, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) != 0) {
                obj->f09 = 2;
            } else {
                obj->f09 = 3;
                obj->f0D = 2;
            }
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            *(u16 *)(g + 6) = 0x3C; /* PS1-layout */
            *(u16 *)g |= 4;
        }
        break;
    }
}

/* The twin of func_80109BD8 with the same four countdown phases (the walk-up, the wait for the two child records, the countdown): the differences are the
 * last phase, which sets the record state 0xA with f0D = 8, the halfwords +6 = 0x3C and +0x3C = 0x78 and group flag 4, without asking the distance. */
void func_80109F6C(StgRec *obj) {
    u8 *g = (u8 *)obj + 0x4E0; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 t;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 6;
        *(u16 *)(g + 4) = 0x32; /* PS1-layout */
        *(u16 *)(g + 8) = 0; /* PS1-layout */
        *(u16 *)g &= 0xFFFB;
        func_8001A050(0xC3, &obj->pos);
    case 1:
        t = *(u16 *)(g + 4) - 1; /* PS1-layout */
        *(u16 *)(g + 4) = t; /* PS1-layout */
        if ((s32)((u32)t << 16) < 0) {
            obj->state = 2;
            obj->fAC = obj->fAC + 1;
            *(u16 *)(g + 4) = 0x14; /* PS1-layout */
        } else {
            if (func_80031DCC((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x100, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) == 0) {
                obj->state = 4;
                obj->fAC = 9;
                *(u16 *)(g + 4) = 0xB; /* PS1-layout */
                return;
            }
            if (*(s16 *)(g + 4) == 8) { /* PS1-layout */
                if (!(PS1_P(StgRec, *(u32 *)(g + 0x34))->f0E & 1)) { /* PS1-layout */
                    PS1_P(StgRec, *(u32 *)(g + 0x34))->f09 = 4; /* PS1-layout */
                }
                if (!(PS1_P(StgRec, *(u32 *)(g + 0x38))->f0E & 1)) { /* PS1-layout */
                    PS1_P(StgRec, *(u32 *)(g + 0x38))->f09 = 4; /* PS1-layout */
                }
                *(u16 *)((u8 *)PS1_P(StgRec, *(u32 *)(g + 0x34)) + 0xA) = 0; /* PS1-layout */
                *(u16 *)((u8 *)PS1_P(StgRec, *(u32 *)(g + 0x38)) + 0xA) = 0; /* PS1-layout */
                func_8001A050(0xC4, &obj->pos);
            }
            return;
        }
    case 2:
        if (*(s16 *)(g + 4) /* PS1-layout */ == 0 && (PS1_P(StgRec, *(u32 *)(g + 0x34) /* PS1-layout */)->f0E & 5) && (PS1_P(StgRec, *(u32 *)(g + 0x38) /* PS1-layout */)->f0E & 5)) {
            obj->state = 3;
            obj->fAC = obj->fAC + 1;
            *(u16 *)(g + 4) = 0xA; /* PS1-layout */
            *(s8 *)&PS1_P(StgRec, *(u32 *)(g + 0x34))->f0E &= ~4; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
            *(s8 *)&PS1_P(StgRec, *(u32 *)(g + 0x38))->f0E &= ~4; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
        } else {
            if (*(s16 *)(g + 4) != 0) { /* PS1-layout */
                *(u16 *)(g + 4) /* PS1-layout */ = *(u16 *)(g + 4) /* PS1-layout */ - 1;
            }
            return;
        }
    case 3:
        if (*(s16 *)(g + 4) /* PS1-layout */ == 0 && (PS1_P(StgRec, *(u32 *)(g + 0x34) /* PS1-layout */)->f0E & 3) && (PS1_P(StgRec, *(u32 *)(g + 0x38) /* PS1-layout */)->f0E & 3)) {
            obj->state = 4;
            obj->fAC = obj->fAC + 1;
            *(u16 *)(g + 4) = 0xB; /* PS1-layout */
            *(s8 *)&PS1_P(StgRec, *(u32 *)(g + 0x34))->f0E &= ~2; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
            *(s8 *)&PS1_P(StgRec, *(u32 *)(g + 0x38))->f0E &= ~2; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
        } else {
            if (*(s16 *)(g + 4) != 0) { /* PS1-layout */
                *(u16 *)(g + 4) /* PS1-layout */ = *(u16 *)(g + 4) /* PS1-layout */ - 1;
            } else {
                PS1_P(StgRec, *(u32 *)(g + 0x34))->f0E |= 8; /* PS1-layout */
                PS1_P(StgRec, *(u32 *)(g + 0x38))->f0E |= 8; /* PS1-layout */
            }
            return;
        }
    case 4:
        t = *(u16 *)(g + 4) - 1; /* PS1-layout */
        *(u16 *)(g + 4) = t; /* PS1-layout */
        if ((s32)((u32)t << 16) < 0) {
            obj->f09 = 0xA;
            obj->f0D = 8;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            *(u16 *)(g + 6) = 0x3C; /* PS1-layout */
            *(u16 *)(g + 0x3C) = 0x78; /* PS1-layout */
            *(u16 *)g |= 4;
        }
        break;
    }
}

/* The sub-record at 0x4E0 of the record as func_801127A4 sees it (PS1-layout: offsets from 0x4E0 in the comments, 0x44 bytes). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x2];
    s16 f04;        /* 0x04 */
    u8 pad6[0x2];
    s16 f08;        /* 0x08, record 0x4E8 */
    u8 padA[0x34];
    s16 f3E;        /* 0x3E */
    u32 f40;        /* 0x40, address of a data table */
} Stg4E0View;
PS1_LAYOUT(Stg4E0View, 0x44);
extern s16 D_8011C138[];
extern s16 D_8011C13A;
extern s16 D_8011C13C;
extern s16 D_8011C13E;
extern s16 D_8011C144[];
extern s16 D_8011C146;
extern s16 D_8011C148;
extern s16 D_8011C14A;
/* The same function as st09's func_801127A4 (identical asm: tools/families.py). */
/* Tests the player against two boxes and selects the actor's facing and
 * the corresponding sequence record. */
void func_8010A2D4(StgRec *rec) {
    PL_WORK *pl;
    u32 st = rec->state; /* read before the player pointer is formed (matching: the plain switch (rec->state) loads it after) */
    s16 *r1; /* the rectangle's address is formed in each test (matching: it is also the base of the table address stored below) */
    s16 *r2;
    s32 dx; /* both offsets are computed before the first test (matching order) */
    s32 dz;
    Stg4E0View *sub = (Stg4E0View *)((u8 *)rec + 0x4E0); /* PS1-layout */

    pl = (PL_WORK *)D_800B51B0;
    switch (st) {
    case 0:
        rec->state = 1;
        rec->fAC = 0;
        sub->f08 = 0;
        /* fall through */
    case 1:
        r1 = D_8011C138;
        /* `pl->pos.x` is read 2 times: cached in a local it gives 65 differing lines (372 -> 388 B) (formlint) */
        dx = pl->pos.x - *r1;
        /* `pl->pos.z` is read 2 times: cached in a local it gives 69 differing lines (372 -> 388 B) (formlint) */
        dz = pl->pos.z - D_8011C13A;
        if ((u32)dx < (u32)D_8011C13C && (u32)dz < (u32)D_8011C13E) {
            rec->f09 = 9;
            rec->state = 1;
            rec->fAC = 2;
            sub->f04 = 0x20;
            sub->flags &= 0xFFFB;
            rec->f56 = 0;
            sub->f3E = 3;
            sub->f40 = PS1_A(r1) - 0x70 /* PS1-layout: the table D_8011E1C8, 0x70 bytes before the rectangle */;
            return;
        }
        r2 = D_8011C144;
        dx = pl->pos.x - *r2;
        dz = pl->pos.z - D_8011C146;
        if ((u32)dx < (u32)D_8011C148 && (u32)dz < (u32)D_8011C14A) {
            rec->f09 = 9;
            rec->state = 1;
            rec->fAC = 2;
            rec->pos.z += 0x200;
            rec->f24 = (u32)(u16)rec->pos.z << 0x10;
            sub->f04 = 0x20;
            sub->flags &= 0xFFFB;
            rec->f56 = 0x800;
            sub->f3E = 1;
            sub->f40 = PS1_A(r2) - 0x4C /* PS1-layout: the table D_8011E1F8, 0x4C bytes before the rectangle */;
        }
        return;
    }
}
void func_80032488(void *rec);
void func_8010BCC8(u8 *);
extern u8 D_8011CCBC[];
extern u8 D_8011CDCC[];
extern u8 D_8011CDD8[];
extern u8 D_8011CE28[];
extern u8 D_8011CE68[];
extern u8 D_8011CEF0[];
void func_80100330(void);
extern s32 D_800989FC;
void func_801005F4(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011DD20[];
extern u8 D_800989F8[];
void func_8010061C(void);
void func_8010071C(StgRec *arg0);
extern u32 D_8011DD64[];
void func_8010074C(StgRec *arg0);
void func_80100AF8(void);
s32 func_8002FE74(u32 arg0);
extern s32 D_8011DD60;
extern u32 D_8011EA60[];
void func_80100D14(s8 arg0);
void func_80103A48(u8 *arg0);
extern u8 D_8011DEA4[];
s32 func_80105190(StgRec *arg0);
void func_80105D20(u8 *arg0);
void func_801063A4(StgRec *arg0);
u8 *func_80031618(void);
void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);
void func_80106424(StgRec *arg0);
extern u8 D_8011DF08[];
s32 func_80106C44(StgRec *arg0);
extern u32 D_8011DF18[];
void func_801076FC(StgRec *arg0);
extern u32 D_8011DF34[];
void func_80107CDC(ObjHdr *h);
void func_80108098(StgRec *h);
void func_80108384(StgRec *arg0);
void func_80108C70(u8 *arg0);
extern u8 D_8011DFB8[];
s32 func_80109BB8(StgRec *arg0);
extern u32 D_8011DFBC[];
typedef void StgFnV1(StgRec *, s32);
void func_80109ED4(ObjHdr *h);
extern u32 D_8011DFC4[];
void func_8010A574(StgRec *arg0, s32 arg1);
void func_8010A9B0(u8 *arg0);
void func_8010B998(u8 *arg0);
void func_8010BE0C(StgRec *arg0);
void func_8010C470(StgRec *arg0);
extern u32 D_8011E060[];
void func_8010C5F8(StgRec *arg0);
void func_8010C6DC(StgRec *arg0);
void func_8010C6F8(StgRec *arg0);
void func_8010C720(StgRec *arg0);
extern u32 D_8011E07C[];
void func_8010CAB4(StgRec *arg0);
void func_8010CC98(StgRec *arg0);
void func_8010D2FC(u8 *arg0);
extern u32 D_8011E09C[];
void func_8010D584(ObjHdr *h);
extern u32 D_8011E0D8[];
void func_8010DED8(StgRec *arg0);
void func_8010E248(StgRec *);
void func_8010E2C8(StgRec *);
void func_8010E208(StgRec *arg0);
void func_8010E3B0(void);
void func_8010E460(u8 *arg0);
extern u32 D_8011E110[];
void func_8010EA34(StgRec *obj);
s8 func_8010FA68(StgRec *);
extern u32 D_8011E128[];
void func_8010EDD4(StgRec *rec);
extern u32 D_8011E134[];
void func_8010F020(StgRec *arg0);
extern u32 D_8011E154[];
void func_8010FBB8(ObjHdr *h);
s32 func_80112918(StgRec *);
extern u32 D_8011E168[];
void func_80110018(StgRec *arg0);
#define HIT_TAB_BYTE9(rec) (PS1_P(u8, *PS1_P(u32, D_8009884C + (rec)->f02 * 4))[(rec)->f03 * 0x10 + 9]) /* PS1-layout: byte +9 of the 16-byte entry (f03) of the table (f02) */
s32 func_80042208(void);
/* The same function as st09's func_80112918 (identical asm: tools/families.py). */
/* Reads the hit word and updates health, colour and reaction flags.
 * Requests a hit sound and updates the linked flags. */
s32 func_8010A448(StgRec *rec) {
    StgSeq4E0 *t = (StgSeq4E0 *)((u8 *)rec + 0x4E0); /* PS1-layout: sub-record behind the record */
    u32 w;
    s32 dmg;
    s32 nhp;
    s32 lim;
    s32 id;

    w = t->f14;
    dmg = w & 0x00FFFFFF; /* the damage in the low 24 bits (not an OT link) */
    if (dmg != 0) {
        if (w & 0x18000000) {
            rec->fB2 = rec->f6E;
            rec->f6E -= dmg;
            nhp = rec->f6E;
            if (nhp <= 0) {
                if (Game_stage[0] != STAGE_OPENING_RUIN) {
                    rec->f6E = 0;
                    t->f00 = (t->f00 & 0xFFFD) | 4;
                    dmg = HIT_TAB_BYTE9(rec);
                    rec->f09 = 4;
                    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                } else if (func_80042208() != 0) {
                    rec->f6E = 0;
                    t->f00 &= 0xFFFD;
                } else {
                    rec->f6E = 1;
                }
            }
            if (t->f00 & 4) {
                t->f0A += (dmg < 10) ? 10 : dmg;
                lim = HIT_TAB_BYTE9(rec) * 4;
                if ((dmg < lim) && (t->f0A < lim)) {
                    func_8001A050(0xA0, &rec->pos);
                } else {
                    func_8001A050(0xA2, &rec->pos);
                    rec->f09 = 4;
                    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                    t->f0A = 0;
                }
            } else {
                lim = HIT_TAB_BYTE9(rec) * 4;
                id = 0xA2;
                if (dmg < lim) {
                    id = 0xA0;
                    if (t->f0A >= lim) {
                        id = 0xA2;
                    }
                }
                func_8001A050(id, &rec->pos);
            }
            rec->f15E = 0x7FFF;
            PS1_P(u8, t->f34)[0xE] |= 0x20; /* PS1-layout: byte +0xE of the linked object */
            PS1_P(u8, t->f38)[0xE] |= 0x20; /* PS1-layout */
        } else {
            func_8001A050(0xA3, &rec->pos);
        }
    }
    return 1;
}

extern u32 D_8011C178[];
void func_80032304(u8 *, s32, s32);

/* The per-frame wrapper of an actor slot whose group sits at +0x4E0 (PS1-layout; the twin of func_8010226C, whose group is at +0x328, with the state handler row
 * D_8011C178): remembers the animation (byte +0xAC into +0xAD), copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random
 * halfword at +0x4E2, runs the handler, restarts the animation (func_80032304) if it changed it or else steps it (func_80032538), copies the group's halfword +0x38 to
 * scratchpad 0x13C, runs func_8003346C, func_8002C8CC with 0x80 and 0x200 with record flag bit 2 and, with record flag bit 1 and group flag 8, copies the 8 bytes at
 * +0x180 to +0x4EC and starts the effect func_800341BC on them. Clears the word +0x4F4. The group is the typed StgNear4E0 sub-record (D7 ruling 2026-10-26). */
void func_8010A68C(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    StgNear4E0 *grp;

    obj->fAD = obj->fAC;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    ((StgNear4E0 *)((u8 *)obj + 0x4E0))->f02 = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_8011C178[obj->f08])(obj);
    grp = (StgNear4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout */
    if (obj->fAD != *(u8 *)&obj->fAC) {
        func_80032304((u8 *)obj, *(u8 *)&obj->fAC, 0);
    } else {
        func_80032538(obj);
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x13C)) = grp->f38;
    func_8003346C((u8 *)obj);
    if (obj->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x80, 0x200, 0);
    }
    if ((obj->f00 & 1) && (grp->flags & 8)) {
        grp->pos = obj->f180[0];
        func_800341BC((u8 *)&grp->pos, 0x50, 0, 0x8000, obj->f01, (u8 *)grp + 0x14 /* PS1-layout */, grp->attr | 0x5880000, 0x800000, 0);
    }
    grp->f14 = 0;
}

extern u8 D_8011C1B4[];
s32 func_80049448(u8 *);

/* The actor slot's group at +0x4E0 as this setup writes it (PS1-layout; the same view as st13's text_80110A10.c, whose
 * func_801119CC is this function's twin). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x2];
    s16 f04;        /* 0x04, a countdown */
    s16 f06;        /* 0x06, its reload */
    s16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A, a countdown */
    u8 pad0C[0x8];
    u32 f14;        /* 0x14, the hit word */
    u32 f18;        /* 0x18 */
    u8 pad1C[0x8];
    u8 f24[0x10];   /* 0x24, set up by func_80036478 */
    s16 f34;        /* 0x34, a countdown */
    s16 f36;        /* 0x36, a countdown */
    s16 f38;        /* 0x38 */
    s16 f3A;        /* 0x3A, the step of f38 */
    u16 f3C;        /* 0x3C, the flag id (set from the record's pos.w) */
    s16 f3E;        /* 0x3E, the height */
} StgSlot4E0;
PS1_LAYOUT(StgSlot4E0, 0x40);
/* Sets an actor slot up: mask 0x02 of f00, the scale and colour, its group at +0x4E0 (flags 0x2E, counters cleared, func_80036478 on
 * f24), life from the descriptor D_8009884C[f02] row f0D (byte 8 * 16) into f6E, fB0 and fB2, and the handler row D_8011C1B4. With the
 * low bits of f03 clear the height comes from func_80049448 and f09 = 1, else the ground height (func_80048E6C) and f09 = 0.
 * The same function as st13's func_801119CC (identical asm: tools/families.py). */
void func_8010A844(StgRec *obj) {
    StgSlot4E0 *grp;
    s32 life;
    s16 height; /* codegen: s16 (s32: 21 differing lines) */

    obj->f54 = 0;
    obj->f58 = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, 0);
    obj->f158 = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0); /* f15E is set again at the end */
    grp = (StgSlot4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout: the group runs past f4E0 to +0x51F */
    grp->flags = 0x2E;
    STG_SET_HALF_PAIR(grp->f04, grp->f06, 0, 0);
    STG_SET_HALF_PAIR(grp->f08, grp->f0A, 0, 0);
    grp->f14 = 0;
    grp->f18 = 0;
    /* codegen: obj->f02 and obj->f0D are read at each use (f02 cached in a local: 67 differing lines; f0D: 69, 388 -> 392 B) */
    func_80036478(grp->f24, PS1_P(u8, PS1_P(u32, D_8009884C)[obj->f02])[obj->f0D * 16 + 0xF], -0x60);
    STG_SET_HALF_PAIR(grp->f34, grp->f36, 0, 0);
    STG_SET_HALF_PAIR(grp->f38, grp->f3A, 0, 0);
    grp->f3C = obj->pos.w;
    life = PS1_P(u8, PS1_P(u32, D_8009884C)[obj->f02])[obj->f0D * 16 + 8] << 4;
    obj->f78 = PS1_A(D_8011C1B4);
    obj->f10 = 0;
    obj->f6E = life;
    obj->fB0 = life;
    obj->fB2 = life;
    if ((obj->f03 & 0x7F) == 0) {
        height = func_80049448((u8 *)obj);
        grp->f3E = height;
        obj->pos.y = height;
        obj->f20 = (u32)(s32)height << 16;
        obj->f08 = 1;
        obj->f09 = 1;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        func_800322A8((u8 *)obj, 1, 0);
    } else {
        height = grp->f3E = func_80048E6C((u8 *)obj);
        obj->f20 = (u32)(s32)height << 16;
        obj->pos.y = height;
        obj->f08 = 1;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        func_800322A8((u8 *)obj, 0, 0);
    }
    obj->f15E = 0x4210;
}
