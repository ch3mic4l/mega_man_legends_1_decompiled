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
extern volatile u32 D_80122478, D_80122480, D_80122490, D_80122498; /* stored addresses (u32 slots) */
extern u16 D_8012247C, D_80122484, D_80122494, D_8012249C;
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
extern u8 D_8011CA94[], D_8011CA95[]; /* byte pairs: the u/v base of the six rounds of func_8011381C */
u8 *Model_table_entry(u32, u32);
extern u32 D_8011D10C[]; /* the second animation script table (Stg_anim_start) */
void func_800319F4(u8 *arg0);
s32 func_80119B34(StgAnim *);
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
void func_8010C6B8(StgRec *);
extern s32 D_8011CD74[]; /* a table of s32 steps */
extern u8 D_80122424;
u8 *func_800316BC(void); /* main: the next free slot of the 16-slot pool of 0x24 bytes */
typedef struct { u8 kind; u8 pad1; u8 f2; u8 f3; u8 f4; u8 f5; } StgPoolSlot; /* PS1-layout, partial: the pool slot's first bytes */
PS1_LAYOUT(StgPoolSlot, 6); /* the view's extent, not the allocator's 0x24-byte stride */
extern s8 D_80122428, D_8012242C, D_80122430, D_80122434, D_80122438;
extern u32 D_8011C338[], D_8011C3A4[];
extern u32 D_8009884C; /* the descriptor table: a stored address per type byte */
s32 func_80049448(u8 *);
extern u32 D_80122470, D_80122474; /* stored addresses (u32 slots) */
void func_8010C820(StgRec *);
void func_80118960(StgRec *);
void func_80118814(StgRec *);
void func_80118518(StgRec *);
void func_80118264(StgRec *);
void func_801181E4(StgFx *);
void func_80117B88(StgRec *);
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
void func_80100614(u8 r, u8 g, u8 b, u16 t);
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
s32 func_80103FAC(StgRec *);
s32 func_801041B0(StgRec *);
/* The per-frame wrapper of an actor slot whose group sits at +0x328 (PS1-layout; the twin of func_80104BE4 with the state handler row D_8011BEA8): group flag 4
 * of +0x10 follows func_8003648C on the group's +0x24 unless record flag bit 5 of +3; group flag bit 1 runs func_801041B0; the handler runs; group flag bit 0 (state
 * done) picks the next state (1: from +0xE; 6: 5 below +0x6E < 0x33, else 9 with group flag 0x10, else func_80103FAC; any other: 9 or func_80103FAC), clears +0xA, flag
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
void func_80104DC8(StgRec *rec);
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
void func_80107384(u8 *record_bytes);
extern u32 D_8011C184[];
extern s16 D_8011C1C0, D_8011C1C2, D_8011C1C4, D_8011C1C6;
s32 func_8010C294(StgRec *);
s32 func_8010C35C(StgRec *);
/* The sub-record at 0x4E0 as these handlers use it (PS1-layout, the whole +0x4E0..+0x51F extent: a view, since other overlays view StgRec.f4E0 differently): flags at 0, a
 * frame countdown at 4, a word at 8, a countdown at 0xA, the damage word at 0x14, two countdowns at 0x34 and 0x36, the scene flag at 0x3C, the ground height at 0x3E. */
typedef struct {
    u16 flags;      /* 0x00 */
    u16 f02;        /* 0x02 */
    s16 timer;      /* 0x04 */
    u16 f06;        /* 0x06 */
    s16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A */
    u8 pad0C[8];
    u32 f14;        /* 0x14 */
    u8 pad18[0x1C];
    s16 f34;        /* 0x34 */
    s16 f36;        /* 0x36 */
    u16 f38;        /* 0x38 */
    u16 f3A;        /* 0x3A */
    u16 f3C;        /* 0x3C */
    s16 ground;     /* 0x3E */
} StgLiftSub;
PS1_LAYOUT(StgLiftSub, 0x40);
#define LIFT_SUB(o) ((StgLiftSub *)((u8 *)(o) + 0x4E0)) /* PS1-layout */
/* The per-frame state step of an actor slot whose group sits at +0x4E0 (PS1-layout; the twin of func_80102600, whose group is at +0x328, with the state handler row
 * D_8011C184): group flag 0x20 makes flag 0x10 follow func_8003648C on the group's +0x24; with group flag 2, func_8010C35C takes the hit when record bit 7 of +3 or the
 * scene flag in the group halfword +0x3C is set; in stage 0, with hit points above 0 and group flag 0x40 clear, a record that has left the box D_8011C1C0.. (x and z
 * distance as unsigned against the extents) goes to state 0xB and sets flag 0x40. The handler D_8011C184[byte +9] runs, and with group flag 1 (the state is done) the
 * next state follows: 4 goes to 5 (flag 0x10 set) or 0xA, 0 and 10 to 5 or 0, 11 to 1, 5 to 3, 6 to 8 to 5 while the hit points are above 0 or else spawn the effect
 * record (kind 5, 0x80, 0x40) at the position, func_8003187C, func_80047228 and the sound 0xA1, anything else to 3 (flag 0x10) or func_8010C294; the phase byte +0xA
 * clears with the flag. The group halfwords +0xA, +0x34 and +0x36 count down. */
void func_8010A9C8(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    StgFx *fx;

    if ((sub->flags & 0x20) && func_8003648C((u8 *)obj + 0x504, (u8 *)obj) != 0) { /* PS1-layout */
        sub->flags |= 0x10;
    } else {
        sub->flags &= 0xFFEF;
    }
    if ((sub->flags & 2) && ((obj->f03 & 0x80) || Sce_flag_test((u32)sub->f3C) != 0)) {
        func_8010C35C(obj);
    }
    if (Game_stage[0] == STAGE_OPENING_RUIN) {
        u32 dx = obj->pos.x - D_8011C1C0;
        u32 dz = obj->pos.z - D_8011C1C2;
        /* `obj->f6E` is read 2 times: cached in a local it gives 29 differing lines (800 -> 792 B) (formlint) */
        if (!(sub->flags & 0x40) && obj->f6E > 0 && (dx >= (u32)D_8011C1C4 || dz >= (u32)D_8011C1C6)) {
            obj->f09 = 0xB;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            sub->flags |= 0x40;
        }
    }
    /* `obj->f09` is read 2 times: cached in a local it gives 46 differing lines (800 -> 796 B) (formlint) */
    PS1_FN(StgFn, D_8011C184[obj->f09])(obj);
    if (sub->flags & 1) {
        switch (obj->f09) {
        case 4:
            if (!(sub->flags & 0x10)) {
                obj->f09 = 0xA;
            } else {
                obj->f09 = 5;
            }
            break;
        case 11:
            obj->f09 = 1;
            break;
        case 0:
        case 10:
            if (!(sub->flags & 0x10)) {
                obj->f09 = 0;
            } else {
                obj->f09 = 5;
            }
            break;
        case 6:
        case 7:
        case 8:
            if (obj->f6E > 0) {
                obj->f09 = 5;
                break;
            }
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x40;
                fx->f38 = obj->pos;
            }
            func_8003187C((u8 *)obj);
            func_80047228(obj, &obj->pos, obj->f0D);
            func_8001A050(0xA1, &obj->pos);
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            goto done;
        case 5:
            obj->f09 = 3;
            break;
        default:
            if (sub->flags & 0x10) {
                obj->f09 = 3;
            } else {
                func_8010C294(obj);
            }
            break;
        }
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    done:
        sub->flags &= 0xFFFE;
    }
    if (sub->f0A != 0) {
        sub->f0A -= 1;
    }
    if (sub->f34 != 0) {
        sub->f34 -= 1;
    }
    if (sub->f36 != 0) {
        sub->f36 -= 1;
    }
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at D_800C3580: one call of func_8003187C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010ACE8(StgRec *rec) {
    func_8003187C((u8 *)rec);
}

/* A waiting state handler of the +0x4E0 actor slot (PS1-layout; byte +0xA is the phase, 0 falls into 1): phase 0 sets the animation 0, +0x4E8 = 0 and the counter +0x4E4 = 0xF.
 * Phase 1 does nothing until the scene flag (record bit 7 of +3, or the flag in +0x51C) is set; then a damage word (low 24 bits of +0x4F4), or a counter below 0 with the mark
 * distance +0x80 at most 0x3BD07, sends the record to state 0xA, phase 0; otherwise a counter at or above 0 counts down, and group flag 0x10 raises group flag 1. */
void func_8010AD08(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    s16 count; /* needed narrow: s32 changes 13 lines of the asm and shrinks the function from 248 to 244 B (formlint) */

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 0;
        sub->f08 = 0;
        sub->timer = 0xF;
    case 1:
        if ((obj->f03 & 0x80) || Sce_flag_test(sub->f3C) != 0) {
            if (sub->f14 & 0xFFFFFF) {
                goto leave;
            }
            count = sub->timer;
            if (count < 0) {
                if ((u32)obj->f80 <= 0x3BD07) {
                leave:
                    obj->f09 = 0xA;
                    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
                    break;
                }
            } else {
                sub->timer = count - 1;
            }
            if (sub->flags & 0x10) {
                sub->flags |= 1;
            }
        }
        break;
    }
}

/* A state handler of the +0x4E0 actor slot (PS1-layout; byte +0xA is the phase, 0 and 1 are one run): phase 0 sets the animation 1, picks the counters +0x4E4 and +0x4E6
 * (10, or 5 when bit 0 of the random halfword +0x4E2 is set: the "fast" flag), the turn step +0x51A (-0x200, or 0x200 by bit 1 of it, doubled when bit 0 is set) and clears +0x4E8;
 * phase 1 counts +0x4E4 down and, at or below 0, moves to phase 2 with the byte +0xB stepped and +0x4E4 = 8, turning the angle +0x518 by the step; phase 2 counts
 * +0x4E4 down and, once negative, raises group flag 1 when +0xB is at least 4 and the scene flag is set, and returns to phase 1 with the counter +0x4E6. Whatever the
 * phase, when the scene flag (record bit 7 of +3, or the flag in +0x51C) is set and the record is within 0x1FFFF or has a damage word, it goes to state 4, phase 0,
 * and takes the animation back from +0xAD. */
void func_8010AE00(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    s32 fast;
    /* u16 kept: widening `count` to u32/s32 gives 5 differing lines (formlint) */
    u16 count;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 1;
        /* f02 is read twice, not cached: a local gives 10 differing lines, 504 -> 500 B (formlint) */
        fast = sub->f02 & 1;
        count = (8 >> fast) + (2 >> fast);
        sub->f06 = count;
        sub->timer = count;
        LIFT_SUB(obj)->f3A = (u32)((sub->f02 & 2) ? 0x200 : -0x200) << fast;
        sub->f08 = 0;
    case 1:
        count = sub->timer - 1;
        sub->timer = count;
        if ((s16)count <= 0) {
            obj->state = 2;
            obj->f0B++;
            sub->timer = 8;
        }
        sub->f38 = (sub->f38 + sub->f3A) & 0xFFF;
        break;
    case 2:
        count = sub->timer - 1;
        sub->timer = count;
        if ((s16)count < 0) {
            if (obj->f0B >= 4 && ((obj->f03 & 0x80) || Sce_flag_test(sub->f3C) != 0)) {
                sub->flags |= 1;
            }
            obj->state = 1;
            sub->timer = sub->f06;
        }
        break;
    }
    if (((obj->f03 & 0x80) || Sce_flag_test(sub->f3C) != 0) &&
        ((u32)obj->f80 <= 0x1FFFF || (sub->f14 & 0xFFFFFF))) {
        obj->f09 = 4;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        obj->fAC = obj->fAD;
        sub->flags &= 0xFFFE;
    }
}

/* A walking state handler of the +0x4E0 actor slot (PS1-layout; byte +0xA is the phase, 0 falls into 1): phase 0 sets the animation 3 and the counter +0x4E4 = 0x5A.
 * Phase 1 leaves for state 4 (phase 0, animation taken back from +0xAD) when the record is within 0x1FFFF of its mark (+0x80) or has a damage word (low 24 bits of +0x4F4);
 * otherwise it counts +0x4E4 down (group flag 1 at or below 0), turns +0x56 by +0x66, moves the record (func_8002FEA4 with 0x70), turns it half round when func_8004B414
 * reports a blocked cell (bits 0xF00), and, when the height has moved more than 0x20 from its second copy, restores the motion block from that copy and turns half round
 * again. Sound 0xD5 plays while +0xA6 is set. */
void func_8010AFF8(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    s32 y;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 3;
        sub->timer = 0x5A;
        sub->f08 = 0;
    case 1:
        if ((u32)obj->f80 <= 0x1FFFF || (sub->f14 & 0xFFFFFF)) {
            obj->f09 = 4;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->fAC = obj->fAD;
            return;
        }
        sub->timer -= 1;
        if (sub->timer <= 0) {
            sub->flags |= 1;
        }
        obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
        func_8002FEA4((u8 *)obj, 0x70, 0, 0);
        if (func_8004B414((u8 *)obj) & 0xF00) {
            obj->f56 = (obj->f56 + 0x800) & 0xFFF;
        }
        y = obj->pos.y;
        if (y - ((StgMove *)obj)->pos2.y >= 0 ? y - ((StgMove *)obj)->pos2.y >= 0x21 : ((StgMove *)obj)->pos2.y - y >= 0x21) {
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            obj->f56 = (obj->f56 + 0x800) & 0xFFF;
        }
        if (obj->fA6 != 0) {
            func_8001A050(0xD5, &obj->pos);
        }
        break;
    }
}

/* A walking state handler of the +0x4E0 actor slot that spits an effect (PS1-layout; byte +0xA is the phase, 0 falls into 1): phase 0 sets the animation 4, +0xB = 0 and
 * +0x4E8 = 0. Phase 1 returns the animation taken back from +0xAD and raises group flag 1 when group flag 0x10 is clear. Otherwise, with the counter +0x514 at 0 and the mark distance
 * +0x80 within 0x1FFFFF, an actor of func_80031518 is started at the record's vector +0x180 (byte +0 = 1, +2 = 6, the height 0x60 above, the fixed-point copies, +0x9C = +0xA0 = 0,
 * the yaw +0x64 from the group's +0x2) with the sound 0xB2, and the step +0xB runs up to the descriptor's byte +0xB (table D_8009884C by the type byte +2, row (s8)+0xD times 16;
 * +0x514 = 0x1E, else +0xB = 0 and +0x514 = 0x78); with +0x516 at 0 and +0x80 within 0x1FFFF it goes to state 4, phase 0, animation taken back from +0xAD. Then it turns +0x56 toward
 * the player by func_80031BEC (limit 0x20, kept in +0x66), moves the record (func_8002FEA4 with 0x100), asks func_8004B414, plays the sound 0xD5 while +0xA6 is set, and
 * with the bits 0xF00 goes to state 9, phase 0, animation back from +0xAD. A height more than 0x20 from its second copy restores the motion block from that copy. */
void func_8010B1C0(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *o;
    s32 turn;
    s32 hit;
    s32 dy;
    s32 height;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->f0B = 0;
        obj->fAC = 4;
        LIFT_SUB(obj)->f08 = 0;
    case 1:
        if (!(sub->flags & 0x10)) {
            obj->fAC = obj->fAD;
            sub->flags |= 1;
            break;
        }
        if (sub->f34 == 0 && (u32)obj->f80 <= 0x1FFFFF) {
            o = func_80031518();
            if (o != 0) {
                o[0] = 1; /* PS1-layout */
                o[2] = 6; /* PS1-layout */
                *(StgPos *)(o + 0x14) = *(StgPos *)&obj->f180[0]; /* PS1-layout */
                *(u16 *)(o + 0x16) += 0x60; /* PS1-layout */
                *(s32 *)(o + 0x1C) = (u32)*(s16 *)(o + 0x14) << 16; /* PS1-layout */
                *(s32 *)(o + 0x24) = (u32)*(s16 *)(o + 0x18) << 16; /* PS1-layout */
                *(s32 *)(o + 0x20) = (u32)*(s16 *)(o + 0x16) << 16; /* PS1-layout */
                *(u16 *)(o + 0x64) = sub->f02 & 0xFFF; /* PS1-layout */
                *(s32 *)(o + 0x9C) = 0; /* PS1-layout */
                *(s32 *)(o + 0xA0) = 0; /* PS1-layout */
                func_8001A050(0xB2, &obj->pos);
            }
            if (obj->f0B < PS1_P(u8, PS1_P(u32, D_8009884C)[obj->f02])[obj->f0D * 16 + 0xB]) { /* PS1-layout */
                obj->f0B = obj->f0B + 1;
                sub->f34 = 0x1E;
            } else {
                obj->f0B = 0;
                sub->f34 = 0x78;
            }
        } else if (sub->f36 == 0 && (u32)obj->f80 <= 0x1FFFF) {
            obj->f09 = 4;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->fAC = obj->fAD;
            break;
        }
        turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x20);
        obj->f66 = turn;
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        func_8002FEA4((u8 *)obj, 0x100, 0, 0);
        hit = func_8004B414((u8 *)obj);
        if (obj->fA6 != 0) {
            func_8001A050(0xD5, &obj->pos);
        }
        if (hit & 0xF00) {
            obj->f09 = 9;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->fAC = obj->fAD;
            break;
        }
        height = obj->pos.y;
        dy = height - ((StgMove *)obj)->pos2.y;
        if (dy >= 0 ? dy >= 0x21 : ((StgMove *)obj)->pos2.y - height >= 0x21) {
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
        }
        break;
    }
}

/* A state handler of the +0x4E0 actor slot that drops the record onto the ground (PS1-layout; byte +0xA is the phase; 0 falls into 1, 2 into 3 and 3 into 4): phase 0 sets
 * the animation 6, both +0x46 and +0x4E to 0x100, counter +0x4E4 = 0x14, +0x4E8 to the descriptor's byte +0xA (table D_8009884C by the type byte +2, row (s8)+0xD times 16) and
 * +0x51E to func_80048E6C's result. Phase 1 counts the counter down; below 0 it lifts the height +0x16 and its copy +0x182 by 0xC8 and goes to phase 2 (animation 7). Phase 2
 * moves the record down by +0x46 (func_8002FEA4), takes the height from the copy plus +0x46 / 16, speeds +0x46 up by +0x4E, and lands when func_8004B414 reports bit 0x1000 or
 * the old height was at or past +0x51E: height = +0x51E, animation 8, counter 3, sound 0xD3, phase 3. Phase 3 counts to below 0, then phase 4 sets the counter 0x19 and counts down:
 * below 0 it sets +0x516 = 0x78 and group flag 1. */
void func_8010B4B0(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    s32 y;
    s32 hit;
    s32 count;
    s32 top;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 6;
        obj->f46 = 0x100;
        obj->f4E = 0x100;
        sub->timer = 0x14;
        sub->f08 = PS1_P(u8, PS1_P(u32, D_8009884C)[obj->f02])[obj->f0D * 16 + 0xA];
        sub->ground = func_80048E6C((u8 *)obj);
    case 1:
        count = (u16)sub->timer - 1;
        sub->timer = count;
        if ((s16)count < 0) {
            obj->state = 2;
            obj->fAC = 7;
            obj->pos.y += 0xC8;
            obj->f180[0].vy += 0xC8;
            obj->f20 = (u32)(s32)obj->pos.y << 16;
        }
        break;
    case 2:
        func_8002FEA4((u8 *)obj, 0, obj->f46, 0);
        y = obj->pos.y;
        /* f46 is read again, not cached: func_8002FEA4 got the record and may change it (a cached local makes 83 differing lines, 536 -> 544 B) */
        obj->pos.y = obj->f180[0].vy + (obj->f46 >> 4);
        obj->f20 = (u32)(u16)obj->pos.y << 16;
        hit = func_8004B414((u8 *)obj) & 0x1000;
        obj->f46 += obj->f4E;
        if (hit || y >= sub->ground) {
            top = (u16)sub->ground; /* the (u16) is the asm's lhu */
            obj->state = 3;
            obj->fAC = 8;
            obj->pos.y = top;
            obj->f20 = (u32)top << 16;
            sub->timer = 3;
            func_8001A050(0xD3, &obj->pos);
        } else {
            obj->pos.y = y;
            obj->f20 = (u32)(u16)y << 16;
            break;
        }
    case 3:
        count = (u16)sub->timer - 1;
        sub->timer = count;
        if ((s16)count < 0) {
            obj->state = 4;
            sub->timer = 0x19;
    case 4:
            count = (u16)sub->timer - 1;
            sub->timer = count;
            if ((s16)count < 0) {
                sub->f36 = 0x78;
                sub->flags |= 1;
            }
        }
        break;
    }
}

/* The mirror of func_8010B4B0 for a record that rises (PS1-layout; byte +0xA is the phase; 0 falls into 1 and 2 into 3): phase 0 sets the animation 10, both +0x46 and +0x4E to
 * -0x100, counter +0x4E4 = 10, +0x4E8 = 0 and +0x51E to func_80049448's result (the height above). Phase 1 counts the counter down; at or below 0 it lowers the height +0x16 and its
 * copy +0x182 by 0x15E, plays the sound 0xD1 and goes to phase 2 (animation 11). Phase 2 moves the record by +0x46 (func_8002FEA4), takes the height from the copy minus +0x46 / 16,
 * speeds +0x46 up by +0x4E, and stops when func_8004B414 reports bit 0x2000 or the old height was at or below +0x51E: height = +0x51E, animation 12, counter 0x2D, sound 0xD2, phase 3.
 * Phase 3 plays the sound 0xD4 while +0xA6 is set and counts down: below 0 it sets group flag 1. */
void func_8010B6C8(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    s32 y;
    s32 hit;
    s32 count;
    s32 top;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 10;
        obj->f46 = -0x100;
        obj->f4E = -0x100;
        LIFT_SUB(obj)->timer = 10;
        LIFT_SUB(obj)->f08 = 0;
        LIFT_SUB(obj)->ground = func_80049448((u8 *)obj);
    case 1:
        count = (u16)sub->timer - 1;
        sub->timer = count;
        if ((s16)count <= 0) {
            obj->state = 2;
            obj->fAC = 11;
            obj->pos.y -= 0x15E;
            obj->f180[0].vy -= 0x15E;
            obj->f20 = (u32)(s32)obj->pos.y << 16;
            func_8001A050(0xD1, &obj->pos);
        }
        break;
    case 2:
        func_8002FEA4((u8 *)obj, 0, obj->f46, 0);
        y = obj->pos.y;
        /* f46 is read again, not cached: func_8002FEA4 got the record and may change it (a cached local makes 73 differing lines, 516 -> 524 B) */
        obj->pos.y = obj->f180[0].vy - (obj->f46 >> 4);
        obj->f20 = (u32)(u16)obj->pos.y << 16;
        hit = func_8004B414((u8 *)obj) & 0x2000;
        obj->f46 += obj->f4E;
        if (hit || LIFT_SUB(obj)->ground >= y) {
            top = (u16)LIFT_SUB(obj)->ground; /* the (u16) is the asm's lhu: 1 differing line without it (formlint) */
            obj->state = 3;
            obj->fAC = 12;
            LIFT_SUB(obj)->timer = 0x2D;
            obj->pos.y = top;
            obj->f20 = (u32)top << 16;
            func_8001A050(0xD2, &obj->pos);
        } else {
            obj->pos.y = y;
            obj->f20 = (u32)(u16)y << 16;
            break;
        }
    case 3:
        if (obj->fA6 != 0) {
            func_8001A050(0xD4, &obj->pos);
        }
        count = (u16)sub->timer - 1;
        sub->timer = count;
        if ((s16)count < 0) {
            sub->flags |= 1;
        }
        break;
    }
}

/* The same function as st13's func_80112A54 (identical asm: tools/families.py). */
/* Advances the actor's animation state with the lift timer and remaining
 * health. Updates the lift flags when the sequence ends. */
void func_8010B8CC(StgRec *rec) {
    StgLiftSub *sub;

    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 0xE;
        sub->timer = 3;
        sub->f08 = 0;
        sub->flags &= 0xFFFB;
        /* fall through */
    case 1:
        sub->timer--;
        if (sub->timer < 0) {
            rec->state = 2;
            rec->fAC = 0x10;
            sub->timer = 0x11;
    case 2:
            sub->timer--;
            if (sub->timer < 0) {
                if (rec->f6E > 0) {
                    rec->state = 3;
                    rec->fAC = 0x13;
                    sub->timer = 0x13;
                }
    case 3:
                sub->timer--;
                if (sub->timer < 0) {
                    sub->flags |= 5;
                }
            }
        }
        return;
    }
}

/* The same function as st13's func_80112B64 (identical asm: tools/families.py). */
/* Runs the actor's vertical movement and landing sequence. Reads ground
 * height and collision results, and updates position, animation and lift flags. */
void func_8010B9DC(StgRec *rec) {
    StgLiftSub *sub;
    s32 y; /* a word local: with s16 the compare reloads the halfword zero-extended and sign-extends it again */
    s32 hit;
    u16 ground;

    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 0xF;
        rec->f46 = 0x100;
        rec->f4E = 0x100;
        sub->timer = 3;
        sub->f08 = 0;
        sub->flags = sub->flags & 0xFFFB;
        sub->ground = func_80048E6C((u8 *)rec);
        /* fallthrough */
    case 1:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        rec->state = 2;
        rec->fAC = 0x11;
        rec->pos.y += 0xC8;
        rec->f180[0].vy += 0xC8;
        rec->f20 = (u32)(s32)rec->pos.y << 0x10;
        /* fallthrough */
    case 2:
        func_8002FEA4((u8 *)rec, 0, rec->f46, 0);
        y = rec->pos.y;
        rec->pos.y = rec->f180[0].vy + (rec->f46 >> 4);
        rec->f20 = (u32)(s32)rec->pos.y << 0x10;
        hit = func_8004B414((u8 *)rec);
        rec->f46 += rec->f4E;
        /* NEEDED: caching `sub->ground` in a local gives 9 differing lines (formlint). */
        if ((hit & 0x1000) || y >= sub->ground) {
            ground = sub->ground; /* kept as a reread: a cached local changes 9 lines */
            rec->pos.y = ground;
            rec->f20 = (u32)ground << 0x10;
            if (rec->f6E <= 0) {
                sub->flags |= 5;
                func_8001A050(0xD3, (StgPos *)&rec->pos);
                return;
            }
            rec->state = 3;
            rec->fAC = 0x10;
            sub->timer = 0x11;
        } else {
            rec->pos.y = y;
            rec->f20 = (u32)y << 0x10;
            return;
        }
        /* fallthrough */
    case 3:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        rec->state = 4;
        rec->fAC = 0x13;
        sub->timer = 0x13;
        /* fallthrough */
    case 4:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        sub->flags |= 5;
        break;
    }
}

/* A state handler of the +0x4E0 actor slot (PS1-layout; byte +0xA is the phase, 0 falls into 1, 1 into 2): phase 0 sets the animation 0x12, the group's +0x4 = 9 and +0x8 = 0,
 * clears group flag 4 and takes the ground height func_80048E6C into +0x3E. Phase 1 counts +0x4 down, sets +0x46 = 4 - counter and moves the record (func_8002FEA4) until the counter
 * goes negative or func_8004B414 reports 0x2000; then phase 2 (animation 0x11, +0x46 = +0x4E = 0x100). Phase 2 moves the record by +0x46, adds +0x4E to it and, on a hit (0x1000) or
 * once the height +0x16 reaches +0x3E, puts the record on +0x3E: with +0x6E not positive it copies the height to +0x182, sets group flags 5 and plays sound 0xD3; else phase 3
 * (animation 0x10, counter 0x11). Phases 3 and 4 count +0x4 down; at negative phase 3 goes to 4 (animation 0x13, counter 0x13) and phase 4 sets group flags 5. */
void func_8010BBF4(StgRec *rec) {
    StgLiftSub *sub = LIFT_SUB(rec);
    s16 count; /* needed narrow: s32 changes 8 lines of the asm and shrinks the function from 508 to 504 B (formlint) */
    s16 turn; /* needed narrow: s32 changes 8 lines of the asm (formlint) */
    s16 y; /* needed narrow: s32 changes 8 lines of the asm and shrinks the function from 508 to 496 B (formlint) */
    u32 top;
    s32 hit;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 0x12;
        sub->timer = 9;
        sub->f08 = 0;
        sub->flags &= 0xFFFB;
        sub->ground = func_80048E6C((u8 *)rec);
    case 1:
        count = sub->timer - 1;
        sub->timer = count;
        if (count >= 0) {
            turn = 4 - count;
            rec->f46 = turn;
            func_8002FEA4((u8 *)rec, 0, (u32)(s32)turn << 7, 0);
            if (!(func_8004B414((u8 *)rec) & 0x2000)) {
                break;
            }
        }
        rec->state = 2;
        rec->fAC = 0x11;
        rec->f46 = 0x100;
        rec->f4E = 0x100;
    case 2:
        func_8002FEA4((u8 *)rec, 0, rec->f46, 0);
        hit = func_8004B414((u8 *)rec) & 0x1000;
        rec->f46 += rec->f4E;
        if (hit || rec->pos.y >= sub->ground) {
            top = (u16)sub->ground; /* the (u16) is the asm's lhu: 1 differing line without it */
            rec->pos.y = top;
            rec->f20 = (u32)top << 16;
            if (rec->f6E <= 0) {
                rec->f180[0].vy = rec->pos.y;
                sub->flags |= 5;
                func_8001A050(0xD3, &rec->pos);
                break;
            }
            rec->state = 3;
            rec->fAC = 0x10;
            sub->timer = 0x11;
        } else {
            break;
        }
    case 3:
        y = sub->timer - 1;
        sub->timer = y;
        if (y >= 0) {
            break;
        }
        rec->state = 4;
        rec->fAC = 0x13;
        sub->timer = 0x13;
    case 4:
        y = sub->timer - 1;
        sub->timer = y;
        if (y < 0) {
            sub->flags |= 5;
        }
        break;
    }
}

/* A turning state handler of the +0x4E0 actor slot (PS1-layout; byte +0xA is the phase, 0 falls into 1): phase 0 sets the animation 4, +0x66 = func_80031BEC's turn toward the
 * player's position (limit 0x800) / 16, the counter +0x4E4 = 0x10 and +0x4E8 = 0. Phase 1 counts the counter down (group flag 1 at or below 0), turns +0x56 by +0x66 and plays the
 * sound 0xD5 while +0xA6 is set. */
void func_8010BDF0(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 count;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 4;
        obj->f66 = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 4;
        LIFT_SUB(obj)->timer = 0x10;
        LIFT_SUB(obj)->f08 = 0;
    case 1:
        count = (u16)sub->timer - 1;
        sub->timer = count;
        if ((s16)count <= 0) {
            sub->flags |= 1;
        }
        obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
        if (obj->fA6 != 0) {
            func_8001A050(0xD5, &obj->pos);
        }
        break;
    }
}

/* A state handler of the +0x4E0 actor slot that throws the record up and lets it fall back (PS1-layout; byte +0xA is the phase; 0 falls into 1 and 1 into 2): phase 0 sets the
 * animation 7, +0x66 = func_80031BEC's turn toward the player's position (limit 0x800) / 16, +0x46 = -0x200, +0x4E = 0x40, counter +0x4E4 = 0x10, +0x4E8 = 0, plays the sound 0xD1
 * and takes +0x51E from func_80048E6C. Phase 1 turns +0x56 by +0x66, moves the record by +0x46 (func_8002FEA4), speeds +0x46 up by +0x4E, and lands when func_8004B414 reports bit
 * 0x1000 or the height +0x16 has reached +0x51E: height = +0x51E, animation 8, counter 0xD, sound 0xD3, phase 2. Phase 2 counts the counter down; below 0 it sets group flag 1. */
void func_8010BED4(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 count;
    s32 top;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 7;
        obj->f66 = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 4;
        obj->f46 = -0x200;
        obj->f4E = 0x40;
        LIFT_SUB(obj)->timer = 0x10;
        LIFT_SUB(obj)->f08 = 0;
        func_8001A050(0xD1, &obj->pos);
        LIFT_SUB(obj)->ground = func_80048E6C((u8 *)obj);
    case 1:
        obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
        func_8002FEA4((u8 *)obj, 0, obj->f46, 0);
        obj->f46 += obj->f4E;
        if ((func_8004B414((u8 *)obj) & 0x1000) || obj->pos.y >= sub->ground) {
            /* sub->ground is read again here: a local gives 20 differing lines, 412 -> 420 B; the (u16) is the asm's lhu, 1 differing line without it (formlint) */
            top = (u16)sub->ground;
            obj->state = 2;
            obj->fAC = 8;
            obj->pos.y = top;
            obj->f20 = (u32)top << 16;
            sub->timer = 0xD;
            func_8001A050(0xD3, &obj->pos);
    case 2:
            count = (u16)sub->timer - 1;
            sub->timer = count;
            if ((s16)count < 0) {
                sub->flags |= 1;
            }
        }
        break;
    }
}

extern s16 D_8011C1C8[], D_8011C1CC[];
extern SVECTOR D_80122458[1];
/* A state handler of the +0x4E0 actor slot that walks to a spot (PS1-layout; byte +0xA is the phase, 0 falls into 1 and 1 into 2): phase 0 sets the animation 4, takes the
 * middle of the box D_8011C1C8 (x and z origin, then extents) as the target D_80122458 (y 0), counter +0x4E4 = 0x10 and clears group flag 4. Phase 1 counts it down, turning
 * +0x56 toward the target (func_80031BEC, limit 0x80); below 0 it goes to phase 2 with the animation 3 and the counter 0x12C. Phase 2 turns toward the target (limit 0x20),
 * moves the record (func_8002FEA4 with 0x70), asks func_8004B414, plays 0xD5 while +0xA6 is set, and counts down: below 0, or once the record is inside the box, group flag
 * 4 and 1 are set and 0x40 cleared. */
void func_8010C070(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    s32 count;
    u32 dx, dz;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 4;
        D_80122458[0].vy = 0;
        D_80122458[0].vx = D_8011C1C8[0] + (D_8011C1CC[0] >> 1);
        D_80122458[0].vz = D_8011C1C8[1] + (D_8011C1CC[1] >> 1);
        sub->timer = 0x10;
        sub->f08 = 0;
        sub->flags &= 0xFFFB;
    case 1:
        count = (u16)sub->timer - 1;
        sub->timer = count;
        if ((s16)count >= 0) {
            obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, D_80122458, obj->f56, 0x80)) & 0xFFF;
            return;
        }
        obj->state = 2;
        obj->fAC = 3;
        sub->f08 = 0;
        sub->timer = 0x12C;
    case 2:
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, D_80122458, obj->f56, 0x20)) & 0xFFF;
        func_8002FEA4((u8 *)obj, 0x70, 0, 0);
        func_8004B414((u8 *)obj);
        if (obj->fA6 != 0) {
            func_8001A050(0xD5, &obj->pos);
        }
        dx = obj->pos.x - D_8011C1C8[0];
        dz = obj->pos.z - D_8011C1C8[1];
        count = (u16)sub->timer - 1;
        sub->timer = count;
        if ((s16)count < 0 || (dx < (u32)D_8011C1CC[0] && dz < (u32)D_8011C1CC[1])) {
            sub->flags = (sub->flags | 5) & 0xFFBF;
        }
        break;
    }
}

extern u8 D_8011C1D0[];
/* The next state of the +0x4E0 actor slot's wandering (PS1-layout; always returns 1): the low nibble of the random halfword +0x4E2 is weighed against the running sums
 * of the four weights D_8011C1D0: the pick 0 sets the turn +0x66 to 0 (state 2), 1 sets it to 6, 2 to -6, and 3 or none sends the record to state 1 instead. */
s32 func_8010C294(StgRec *obj) {
    u8 *weight = D_8011C1D0;
    s16 sum = 0;
    s16 pick = 0;
    s32 roll = *(u16 *)((u8 *)obj + 0x4E2) & 0xF; /* PS1-layout */

    while (1) {
        sum = sum + *weight;
        if (roll < sum) {
            break;
        }
        pick = pick + 1;
        if (pick >= 4) {
            break;
        }
        weight++;
    }
    obj->f09 = 2;
    switch (pick) {
    case 0:
        obj->f66 = 0;
        break;
    case 1:
        obj->f66 = 6;
        break;
    case 2:
        obj->f66 = -6;
        break;
    default:
        obj->f09 = 1;
        break;
    }
    return 1;
}

/* The sub-record at 0x4E0 as this handler uses it (PS1-layout: flags at 0, a counter at 0x0A). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[8];
    s16 f0A;        /* 0x0A */
} StgSub4E0;
PS1_LAYOUT(StgSub4E0, 0x0C);

/* The damage step of the +0x4E0 actor slot: the 24-bit amount in the word at group +0x14 (nothing to do when it is 0; 0xA3 sounds without a
 * damage flag in bits 27..29) is taken from the life +0x6E (+0xB2 keeps the old value); when it runs out, group flag 4 is set and flag 2 cleared and the
 * amount becomes the descriptor's byte +9 times 16 (descriptor = table D_8009884C[type +2], row (s8)+0xD). Flag 4 set: that amount is added to the
 * halfword group +0xA, and once it reaches the descriptor's byte +9 times 16 the slot dies (sound 0xA2, the state +9 goes to 6 or 7, or, in the
 * three states 4, 5 and 10, to the effect record and the pool release when neither height probe equals +0x16); below that sound 0xA0. Flag 4 clear:
 * sound 0xA0 or 0xA2 by the same compare, nothing added. All paths that took the amount end with +0x15E = 0x7FFF. Always returns 1. */
s32 func_8010C35C(StgRec *rec) {
    StgSub4E0 *sub = (StgSub4E0 *)((u8 *)rec + 0x4E0); /* PS1-layout */
    u32 hitword = *(u32 *)((u8 *)rec + 0x4F4); /* PS1-layout */
    s32 dmg = hitword & 0x00FFFFFF; /* the low 24 bits of the word are the damage (not an OT link) */
    StgFx *fx;
    s32 id;

    if (dmg != 0) {
        if (hitword & 0x38000000) {
            s16 left; /* a halfword: widening it to s32 changes 23 lines and shrinks the function from 628 to 624 B */

            /* f6E is read twice, the copy to fB2 first: one cached read changes 30 lines and grows the function to 632 B */
            rec->fB2 = rec->f6E;
            left = rec->f6E - dmg;
            rec->f6E = left;
            if (left <= 0) {
                sub->flags = (sub->flags & 0xFFFD) | 4;
                dmg = PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[rec->f0D * 16 + 9] * 16; /* PS1-layout */
            }
            /* sub->flags is read again here: caching it from the update above changes 32 lines and shrinks the function to 616 B */
            if (sub->flags & 4) {
                sub->f0A += dmg;
                if (sub->f0A >= PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[rec->f0D * 16 + 9] * 16) { /* PS1-layout */
                    func_8001A050(0xA2, &rec->pos);
                    switch (rec->f09) {
                    case 0:
                        rec->f09 = 6;
                        break;
                    case 1:
                    case 2:
                    case 3:
                    case 9:
                    case 11:
                        rec->f09 = 7;
                        break;
                    case 4:
                    case 5:
                    case 10:
                        if (rec->pos.y == func_80048E6C((u8 *)rec)) {
                            rec->f09 = 6;
                        } else if (rec->pos.y == func_80049448((u8 *)rec)) {
                            rec->f09 = 7;
                        } else {
                            fx = (StgFx *)func_80031618();
                            if (fx != NULL) {
                                fx->kind = 5;
                                fx->f2 = 0x80;
                                fx->f3 = 0x40;
                                fx->f38 = rec->pos;
                            }
                            func_8003187C((u8 *)rec);
                            func_80047228(rec, &rec->pos, rec->f0D);
                            func_8001A050(0xA1, &rec->pos);
                        }
                        break;
                    }
                    ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: one halfword over state and f0B */
                    sub->f0A = 0;
                } else {
                    func_8001A050(0xA0, &rec->pos);
                }
            } else {
                id = 0xA0;
                if (sub->f0A >= PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[rec->f0D * 16 + 9] * 16) { /* PS1-layout */
                    id = 0xA2;
                }
                func_8001A050(id, &rec->pos);
            }
            rec->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &rec->pos);
        }
    }
    return 1;
}

/* D_80122460 = D_8011C2A8[table_index]; D_80122464 = 0; func_8002D320(f88, 0x110010, func_8002D404(the
 * byte at the address D_80122460, 0x2A, 0x33, 6)). */
void func_8010C5D0(StgRec *rec, s32 table_index) {
    D_80122460 = D_8011C2A8[table_index];
    D_80122464 = 0;
    func_8002D320(rec->f88, 0x110010, func_8002D404(*PS1_P(u8, D_80122460), 0x2A, 0x33, 6));
}

/* D_80122468 = D_8011C2E0[table_index]; D_8012246C = 0; func_8002D320(f88, 0x130012, func_8002D404(the
 * byte at the address D_80122468, 0x2A, 0x33, 6)). */
void func_8010C644(StgRec *rec, s32 table_index) {
    D_80122468 = D_8011C2E0[table_index];
    D_8012246C = 0;
    func_8002D320(rec->f88, 0x130012, func_8002D404(*PS1_P(u8, D_80122468), 0x2A, 0x33, 6));
}

#ifdef NON_MATCHING
/* Steps the two sprite-id sequences (entries {u8 id; u8 pad; s16 ticks}, 4 bytes): the cursor D_80122460 / D_80122468 stays
 * on an entry for `ticks` calls (counter D_80122464 / D_8012246C), then moves to the next one and sets that entry's sprite id;
 * an entry with ticks <= 0 jumps back by -ticks entries and restarts its count. A cursor is 0 until the first trigger of its list
 * sets it (func_8010C5D0, func_8010C644), and the original reads through it all the same (low RAM: PS1_P_LOW); a step is the asm's add on the stored address, so it keeps the cursor's alias.
 * FUNCTIONAL (checked against the asm by hand): 39 differing lines, 356 B against the 360 B symbol. The original keeps the
 * counter's address in a3 for its three accesses and updates the cursor through its address; reaching that needs an early
 * `&counter` local and a volatile cursor pointer (20 lines, docs/hard-m7-swfix14.md), both devices. */
void func_8010C6B8(StgRec *a) {
    StgSeq *p;
    u32 c; /* the cursor as the PS1 address stored (any alias, 0 included), never rebuilt from p */
    s16 d;
    u16 n;
    d = PS1_P_LOW(StgSeq, D_80122460)->ticks;
    if (d <= 0) {
        D_80122464 = 0;
        D_80122460 += d * 4;
    }
    n = D_80122464 + 1;
    D_80122464 = n;
    c = D_80122460;
    p = PS1_P_LOW(StgSeq, c);
    if ((s16)n == p->ticks) {
        D_80122460 = c + 4;
        D_80122464 = 0;
        func_8002D320(a->f88, 0x110010, func_8002D404(p[1].id, 0x2A, 0x33, 6));
    }
    d = PS1_P_LOW(StgSeq, D_80122468)->ticks;
    if (d <= 0) {
        D_8012246C = 0;
        D_80122468 += d * 4;
    }
    n = D_8012246C + 1;
    D_8012246C = n;
    c = D_80122468;
    p = PS1_P_LOW(StgSeq, c);
    if ((s16)n == p->ticks) {
        D_80122468 = c + 4;
        D_8012246C = 0;
        func_8002D320(a->f88, 0x130012, func_8002D404(p[1].id, 0x2A, 0x33, 6));
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text_8010A9C8", func_8010C6B8);
#endif

/* The two cursors D_80122470 / D_80122474 walk a list of 6-byte triggers {u16 a, b, c}, terminated by a first byte of 0xFF: a
 * trigger fires when its a and b equal the scene record's pair (D_800C4C50/D_800C4C64 for the first list, the record
 * D_800C4C48's +8 and +0x1C for the second), runs its handler with c and the cursor moves on. */
void func_8010C820(StgRec *a) {
    u8 *w = D_800C4C48;
    StgTrig *t = PS1_P(StgTrig, D_80122470);
    if (*(u8 *)t != 0xFF && t->f0 == *(u16 *)(D_800C4C48 + 8) && t->f2 == D_800C4C64) { /* PS1-layout: byte 0 of f0 */
        func_8010C5D0(a, t->f4);
        D_80122470 += 6;
    }
    t = PS1_P(StgTrig, D_80122474);
    if (*(u8 *)t != 0xFF && t->f0 == *(u16 *)(w + 8) && t->f2 == *(s32 *)(w + 0x1C)) { /* PS1-layout: D_800C4C48's fields */
        func_8010C644(a, t->f4);
        D_80122474 += 6;
    }
    func_8010C6B8(a);
}

/* f00 |= 2, calls func_8002F9C4(rec, 0), sets the three halfwords from 0x158 to 0x200, fAC = f78 = 0, f56 = 0x8A5, calls
 * func_800322A8(rec, 0, 0), sets D_80122470 = D_8011C338 and D_80122474 = D_8011C3A4 (addresses), f08++. */
void func_8010C930(StgRec *rec) {
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, 0);
    /* PS1-layout: three halfwords at 0x158..0x15C */
    ((u16 *)&rec->f158)[2] = 0x200;
    ((u16 *)&rec->f158)[1] = 0x200;
    ((u16 *)&rec->f158)[0] = 0x200;
    rec->fAC = 0;
    rec->f78 = 0;
    rec->f56 = 0x8A5;
    func_800322A8((u8 *)rec, (u8)rec->fAC, 0);
    D_80122470 = PS1_A(D_8011C338);
    D_80122474 = PS1_A(D_8011C3A4);
    rec->f08++;
}

/* When state is 0: fAC = 0, func_800322A8(rec, 0, 0), state++. */
void func_8010C9C8(StgRec *rec) {
    if (rec->state == 0) {
        rec->fAC = 0;
        func_800322A8((u8 *)rec, 0, 0);
        rec->state++;
    }
}

/* fAC = 0x10, f0E = 0, func_800322A8(rec, 0x10, 0), state++. */
void func_8010CA18(StgRec *rec) {
    rec->fAC = 0x10;
    rec->f0E = 0;
    func_800322A8((u8 *)rec, (u8)rec->fAC, 0);
    rec->state++;
}

extern u32 D_800C4C78; /* the address of a stage-object record (PS1_P), 0x10 below D_800C4C88 */

/* With *f98 (the byte at the address in f98) == 0x32 the record at D_800C4C78 gets f09 = 1 and state = 0; with *f98 == 0x3D, state++. */
void func_8010CA64(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x32) {
        PS1_P(StgRec, D_800C4C78)->f09 = 1;
        PS1_P(StgRec, D_800C4C78)->state = 0;
    }
    if (*PS1_P(u8, rec->f98) == 0x3D) {
        rec->state++;
    }
}

/* When *f98 (the byte at the address in f98) == 0x3D: state++. */
void func_8010CACC(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x3D) {
        rec->state++;
    }
}

/* fAC = 0x11, f0E = 1, func_800322A8(rec, 0x11, 0), state++. */
void func_8010CAFC(StgRec *rec) {
    rec->fAC = 0x11;
    rec->f0E = 1;
    func_800322A8((u8 *)rec, (u8)rec->fAC, 0);
    rec->state++;
}

/* When *f98 (the byte at the address in f98) == 0x17: f0C = 0x1E, state++. */
void func_8010CB4C(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x17) {
        rec->f0C = 0x1E;
        rec->state++;
    }
}

/* f0C -= 1; at 0 state++. */
void func_8010CB7C(StgRec *rec) {
    if (--rec->f0C == 0) {
        rec->state++;
    }
}

/* fix.z += 0x15D17; when *f98 (the byte at the address in f98) == 0x2C: state++. */
void func_8010CBB0(StgRec *rec) {
    ((StgMove *)rec)->fix.z += 0x15D17;
    if (*PS1_P(u8, rec->f98) == 0x2C) {
        rec->state++;
    }
}

/* When *f98 (the byte at the address in f98) == 0x3D: fAC = 0x12, f0E = 2, func_800322A8(rec, 0x12, 0), state++. */
void func_8010CBF4(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x3D) {
        rec->fAC = 0x12;
        rec->f0E = 2;
        func_800322A8((u8 *)rec, (u8)rec->fAC, 0);
        rec->state++;
    }
}

/* When *f98 (the byte at the address in f98) == 0x20: f0D = 0x1E, state++. */
void func_8010CC58(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x20) {
        rec->f0D = 0x1E;
        rec->state++;
    }
}

/* f0D -= 1; at 0 the record at D_800C4C78 gets f09 = 0 and state = 0, then fAC = 0x13, func_800322A8(rec, 0x13, 0), state++. */
void func_8010CC88(StgRec *rec) {
    if (--rec->f0D == 0) {
        PS1_P(StgRec, D_800C4C78)->f09 = 0;
        PS1_P(StgRec, D_800C4C78)->state = 0;
        rec->fAC = 0x13;
        func_800322A8((u8 *)rec, (u8)rec->fAC, 0);
        rec->state++;
    }
}

/* When *f98 (the byte at the address in f98) == 0x2D: fAC = 0x14, func_800322A8(rec, 0x14, 0), state++. */
void func_8010CD04(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x2D) {
        rec->fAC = 0x14;
        func_800322A8((u8 *)rec, 0x14, 0);
        rec->state++;
    }
}

/* fix.z += 0x30000; when *f98 (the byte at the address in f98) == 0x3B: state++. */
void func_8010CD60(StgRec *rec) {
    ((StgMove *)rec)->fix.z += 0x30000;
    if (*PS1_P(u8, rec->f98) == 0x3B) {
        rec->state++;
    }
}

/* Empty. */
void func_8010CDA0(StgRec *rec) {
}

extern u32 D_8011C440[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C440 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010CDA8(StgRec *obj) {
    PS1_FN(StgFn, D_8011C440[obj->state])(obj);
}

/* fAC = 0x15, func_800322A8(rec, 0x15, 0), state++. */
void func_8010CDE4(StgRec *rec) {
    rec->fAC = 0x15;
    func_800322A8((u8 *)rec, 0x15, 0);
    rec->state++;
}

/* fix.z += 0x50000. */
void func_8010CE2C(StgRec *rec) {
    ((StgMove *)rec)->fix.z += 0x50000;
}

extern u32 D_8011C474[];
void func_8001A008(u16, s32, s32);

/* Calls the handler D_8011C474[state]; then, when *f98 (the byte at the address in f98) is 2 or 0x16, func_8001A008(0x90, 0, 0x64). */
void func_8010CE40(StgRec *rec) {
    u8 phase;

    PS1_FN(StgFn, D_8011C474[rec->state])(rec);
    phase = *PS1_P(u8, rec->f98);
    if (phase == 2 || phase == 0x16) {
        func_8001A008(0x90, 0, 0x64);
    }
}

/* When state is 0: fAC = 0x16, func_800322A8(rec, 0x16, 0), state++. */
void func_8010CEB8(StgRec *rec) {
    if (rec->state == 0) {
        rec->fAC = 0x16;
        func_800322A8((u8 *)rec, 0x16, 0);
        rec->state++;
    }
}

/* fAC = 0x17, func_800322A8(rec, 0x17, 0), f108 = 0x14, f114 = 0x15, state++. */
void func_8010CF0C(StgRec *rec) {
    rec->fAC = 0x17;
    func_800322A8((u8 *)rec, 0x17, 0);
    rec->f108 = 0x14;
    rec->f114 = 0x15;
    rec->state++;
}

extern u32 D_800C4C70; /* addresses of three scene objects: two StgRec, one handed to func_80031988 */
extern u32 D_800C4CA8;
extern u32 D_800C4CAC;

/* With *f98 (the byte at the address in f98) == 0x78: the records at D_800C4C70 and D_800C4CA8 get f09 = 1 and func_80031988 is called on D_800C4CAC.
 * With *f98 == 0x7F: fAC = 0x18, func_800322A8(rec, 0x18, 0). */
void func_8010CF60(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x78) {
        PS1_P(StgRec, D_800C4C70)->f09 = 1;
        PS1_P(StgRec, D_800C4CA8)->f09 = 1;
        func_80031988(PS1_P(u8, D_800C4CAC));
    }
    if (*PS1_P(u8, rec->f98) == 0x7F) {
        rec->fAC = 0x18;
        func_800322A8((u8 *)rec, 0x18, 0);
    }
}

void func_8010CF0C(StgRec *);
void func_8010CF60(StgRec *);

/* State 0 calls func_8010CF0C(rec), any other state func_8010CF60(rec). */
void func_8010CFF8(StgRec *rec) {
    if (rec->state == 0) {
        func_8010CF0C(rec);
    } else {
        func_8010CF60(rec);
    }
}

/* When state is 0: fAC = 0x19, func_800322A8(rec, 0x19, 0), the record at D_800C4C70 gets f09 = 2, state++. */
void func_8010D038(StgRec *rec) {
    if (rec->state == 0) {
        rec->fAC = 0x19;
        func_800322A8((u8 *)rec, 0x19, 0);
        PS1_P(StgRec, D_800C4C70)->f09 = 2;
        rec->state++;
    }
}

/* fAC = 0x30, func_800322A8(rec, 0x30, 0), state++. */
void func_8010D09C(StgRec *rec) {
    rec->fAC = 0x30;
    func_800322A8((u8 *)rec, 0x30, 0);
    rec->state++;
}

/* When *f98 (the byte at the address in f98) == 0x26: fAC = 0x22, func_800322A8(rec, 0x22, 0), f0D = 0x2F, state++. */
void func_8010D0E4(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x26) {
        rec->fAC = 0x22;
        func_800322A8((u8 *)rec, 0x22, 0);
        rec->f0D = 0x2F;
        rec->state++;
    }
}

/* f0D -= 1; at 0 state++; fix.x += -0x1B3BE in either case. */
void func_8010D144(StgRec *rec) {
    if (--rec->f0D == 0) {
        rec->state++;
    }
    ((StgMove *)rec)->fix.x += -0x1B3BE; /* 0xFFFE4C42 */
}

/* Empty. */
void func_8010D184(StgRec *rec) {
}

/* Runs the state handler of a stage record: calls the function that the table D_8011C47C holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010D18C(StgRec *obj) {
    PS1_FN(StgFn, D_8011C47C[obj->state])(obj);
}

/* fAC = 0x1A, func_800322A8(rec, 0x1A, 0), state++. */
void func_8010D1C8(StgRec *rec) {
    rec->fAC = 0x1A;
    func_800322A8((u8 *)rec, 0x1A, 0);
    rec->state++;
}

/* fix.z -= 0x72492; when *f98 (the byte at the address in f98) == 0x15: state++. */
void func_8010D210(StgRec *rec) {
    ((StgMove *)rec)->fix.z -= 0x72492; /* PS1-layout: the motion block's fix.z at 0x24 */
    if (*PS1_P(u8, rec->f98) == 0x15) {
        rec->state++;
    }
}

/* Empty. */
void func_8010D254(StgRec *rec) {
}

/* Runs the state handler of a stage record: calls the function that the table D_8011C48C holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010D25C(StgRec *obj) {
    PS1_FN(StgFn, D_8011C48C[obj->state])(obj);
}

/* When state is 0: fAC = 0x1B, func_800322A8(rec, 0x1B, 0), state++. */
void func_8010D298(StgRec *rec) {
    if (rec->state == 0) {
        rec->fAC = 0x1B;
        func_800322A8((u8 *)rec, 0x1B, 0);
        rec->state++;
    }
}

/* fAC = 0x1C, func_800322A8(rec, 0x1C, 0), state++. */
void func_8010D2EC(StgRec *rec) {
    rec->fAC = 0x1C;
    func_800322A8((u8 *)rec, 0x1C, 0);
    rec->state++;
}

/* When the record at f98 has f00 == 9: state++. */
void func_8010D334(StgRec *rec) {
    if (PS1_P(StgRec, rec->f98)->f00 == 9) {
        rec->state++;
    }
}

/* fix.x goes down by 0x28000 each call; when the object at f98 has f00 == 0x20 the step is taken back and state++. */
void func_8010D364(StgRec *rec) {
    s32 x = ((StgMove *)rec)->fix.x;
    ((StgMove *)rec)->fix.x = x - 0x28000;
    if (PS1_P(StgRec, rec->f98)->f00 == 0x20) {
        ((StgMove *)rec)->fix.x = x;
        rec->state++;
    }
}

/* Empty. */
void func_8010D3A4(StgRec *rec) {
}

extern u32 D_8011C498[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C498 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010D3AC(StgRec *obj) {
    PS1_FN(StgFn, D_8011C498[obj->state])(obj);
}

/* fAC = 0x1D, func_800322A8(rec, 0x1D, 0), state++. */
void func_8010D3E8(StgRec *rec) {
    rec->fAC = 0x1D;
    func_800322A8((u8 *)rec, 0x1D, 0);
    rec->state++;
}

/* When the record at f98 has f00 == 8: state++. */
void func_8010D430(StgRec *rec) {
    if (PS1_P(StgRec, rec->f98)->f00 == 8) {
        rec->state++;
    }
}

/* fix.z -= 0x90000; when the record at f98 has f00 == 0xD: state++. */
void func_8010D460(StgRec *rec) {
    ((StgMove *)rec)->fix.z -= 0x90000;
    if (PS1_P(StgRec, rec->f98)->f00 == 0xD) {
        rec->state++;
    }
}

/* fix.z -= 0x90000 and fix.y += 0x73333; when the record at f98 has f00 == 0x26: state++. */
void func_8010D4A0(StgRec *rec) {
    ((StgMove *)rec)->fix.z -= 0x90000;
    ((StgMove *)rec)->fix.y += 0x73333;
    if (PS1_P(StgRec, rec->f98)->f00 == 0x26) {
        rec->state++;
    }
}

/* Empty. */
void func_8010D4F4(StgRec *rec) {
}

extern u32 D_8011C4A8[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C4A8 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010D4FC(StgRec *obj) {
    PS1_FN(StgFn, D_8011C4A8[obj->state])(obj);
}

/* The sibling of func_8010D3E8 with 0x1E: fAC = 0x1E, func_800322A8((u8 *)rec, 0x1E, 0), state++, and the scene object at D_800C4C70 gets f09 = 3. */
void func_8010D538(StgRec *rec) {
    rec->fAC = 0x1E;
    func_800322A8((u8 *)rec, 0x1E, 0);
    rec->state++;
    PS1_P(StgRec, D_800C4C70)->f09 = 3;
}

/* fix.z -= 0x200000. */
void func_8010D590(StgRec *rec) {
    ((StgMove *)rec)->fix.z -= 0x200000;
}

extern u32 D_8011C4BC[];

/* Calls the handler D_8011C4BC[state]; then, when the object at f98 has f00 == 3 or 0xB, func_8001A008(0x91, 0, 0x64). */
void func_8010D5A4(StgRec *rec) {
    u8 k;
    PS1_FN(StgFn, D_8011C4BC[rec->state])(rec);
    k = PS1_P(StgRec, rec->f98)->f00;
    if (k == 3 || k == 0xB) {
        func_8001A008(0x91, 0, 0x64);
    }
}

/* fAC = 0x1F, func_800322A8(rec, 0x1F, 0), state++. */
void func_8010D61C(StgRec *rec) {
    rec->fAC = 0x1F;
    func_800322A8((u8 *)rec, 0x1F, 0);
    rec->state++;
}

/* fix.z -= 0x208000; when *f98 (the byte at the address in f98) == 0x28: state++. */
void func_8010D664(StgRec *rec) {
    ((StgMove *)rec)->fix.z -= 0x208000; /* PS1-layout: the motion block's fix.z at 0x24 */
    if (*PS1_P(u8, rec->f98) == 0x28) {
        rec->state++;
    }
}

/* fix.z -= 0x140000; when *f98 (the byte at the address in f98) == 0x3C: state++. */
void func_8010D6A8(StgRec *rec) {
    ((StgMove *)rec)->fix.z -= 0x140000; /* PS1-layout: the motion block's fix.z at 0x24 */
    if (*PS1_P(u8, rec->f98) == 0x3C) {
        rec->state++;
    }
}

/* When *f98 (the byte at the address in f98) == 0x3F: state++. */
void func_8010D6E8(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x3F) {
        rec->state++;
    }
}

/* fAC = 0x20, func_800322A8(rec, 0x20, 0), state++. */
void func_8010D718(StgRec *rec) {
    rec->fAC = 0x20;
    func_800322A8((u8 *)rec, 0x20, 0);
    rec->state++;
}

/* Empty. */
void func_8010D760(StgRec *rec) {
}

extern u32 D_8011C4C4[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C4C4 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010D768(StgRec *obj) {
    PS1_FN(StgFn, D_8011C4C4[obj->state])(obj);
}

/* Calls the handler D_8011C4DC[f09]; then func_80030150(the three words from 0x1C, the three halfwords at 0x14); when f0C is 0, func_80032488(rec);
 * ends with func_8002C8CC(rec, 0x32, 0x2AB, 0). */
void func_8010D7A4(StgRec *rec) {
    PS1_FN(StgFn, D_8011C4DC[rec->f09])(rec);
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C, three halfwords at 0x14 */
    if (rec->f0C == 0) {
        func_80032488(rec);
    }
    func_8002C8CC((u8 *)rec, 0x32, 0x2AB, 0);
}

/* An object-loop handler (D_8011A5B0[5][1], slot 0x5C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_8010D824(ObjHdr *h) {
    D_800B51DC[0] = ((StgRec *)h)->pos.x;
    D_800B51DE[0] = ((StgRec *)h)->pos.y;
    D_800B51E0[0] = ((StgRec *)h)->pos.z;
    if (((StgRec *)h)->f08 != 0) {
        func_8010D7A4((StgRec *)h);
        func_8010C820((StgRec *)h);
    } else {
        func_8010C930((StgRec *)h);
    }
    D_800B51C4[0] = ((StgRec *)h)->pos.x;
    D_800B51C6[0] = ((StgRec *)h)->pos.y;
    D_800B51C8[0] = ((StgRec *)h)->pos.z;
}

extern u32 D_8011C5CC[];
/* Starts the first message/script list slot: stores the idx-th pointer of table D_8011C5CC in D_80122478, clears D_8012247C, then
 * calls func_8002D320 on obj's field f88 with a value from func_8002D404 of the first byte of that data. Called by
 * func_8010DAE0 with a trigger's value; idx is that value. */
void func_8010D8C0(StgRec *obj, s32 idx) {
    D_80122478 = D_8011C5CC[idx];
    D_8012247C = 0;
    func_8002D320(obj->f88, 0x110010, func_8002D404(*PS1_P(u8, D_80122478), 0x2A, 0x33, 6));
}

extern u32 D_8011C5F4[];
/* Same as func_8010D8C0 for the second list: stores the idx-th pointer of table D_8011C5F4 in D_80122480, clears D_80122484, then
 * calls func_8002D320 on obj's field f88. Called by func_8010DAE0 with a trigger's value; idx is that value. */
void func_8010D934(StgRec *obj, s32 idx) {
    D_80122480 = D_8011C5F4[idx];
    D_80122484 = 0;
    func_8002D320(obj->f88, 0x130012, func_8002D404(*PS1_P(u8, D_80122480), 0x2A, 0x33, 6));
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm (functest st00_func_8010D9A8). Best device-free form: 31 differing lines, 316 B against
 * the 312 B symbol (PS1_P_LOW reads, so a cursor of 0 needs no guard). Not reached: the original keeps each counter's address in a3
 * for its three accesses and reads the next entry's ticks after the cursor store; a `u16 *cnt = &counter` local reaches that
 * (22 lines, 312 B) but is the early-address device. */
/* Steps the two sprite-id sequences of func_8010C6B8's kind (entries {u8 id; u8 pad; s16 ticks}) once per call: the cursor
 * D_80122478 / D_80122480 stays on an entry for `ticks` calls (counter D_8012247C / D_80122484), then moves to the next entry
 * (a next entry with ticks <= 0 jumps back by -ticks entries), restarts the count and sets that entry's sprite id. A cursor of 0
 * reads the bottom of RAM, as the original does (PS1_P_LOW); a step adds to the stored address, keeping its alias. */
void func_8010D9A8(StgRec *obj) {
    StgSeq *p;
    u32 c, next; /* the cursor and its next entry as the PS1 addresses stored (any alias, 0 included), never rebuilt from p */
    s16 t;
    u16 n;

    n = D_8012247C + 1;
    D_8012247C = n;
    c = D_80122478;
    p = PS1_P_LOW(StgSeq, c);
    if ((s16)n == p->ticks) {
        next = c + 4;
        D_80122478 = next;
        t = p[1].ticks;
        if (t <= 0) {
            D_80122478 = next + t * 4;
        }
        D_8012247C = 0;
        func_8002D320(obj->f88, 0x110010, func_8002D404(PS1_P_LOW(StgSeq, D_80122478)->id, 0x2A, 0x33, 6));
    }
    n = D_80122484 + 1;
    D_80122484 = n;
    c = D_80122480;
    p = PS1_P_LOW(StgSeq, c);
    if ((s16)n == p->ticks) {
        next = c + 4;
        D_80122480 = next;
        t = p[1].ticks;
        if (t <= 0) {
            D_80122480 = next + t * 4;
        }
        D_80122484 = 0;
        func_8002D320(obj->f88, 0x130012, func_8002D404(PS1_P_LOW(StgSeq, D_80122480)->id, 0x2A, 0x33, 6));
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text_8010A9C8", func_8010D9A8);
#endif

extern u32 D_80122488;
void func_8010D8C0(StgRec *, s32);
extern u32 D_8012248C;
void func_8010D9A8(StgRec *);
void func_8010D934(StgRec *, s32);
/* The two cursors D_80122488 / D_8012248C walk a list of 6-byte triggers {u16 a, b, c}, terminated by a first byte of 0xFF: a
 * trigger fires when its a and b equal the scene record's pair (D_800C4C50/D_800C4C64 for the first list, the record
 * D_800C4C48's +8 and +0x1C for the second), runs its handler with c and the cursor moves on.
 * The same function as st00's func_8010C820 (identical asm: tools/families.py). */
void func_8010DAE0(StgRec *a) {
    u8 *w = D_800C4C48;
    StgTrig *t = PS1_P(StgTrig, D_80122488);
    if (*(u8 *)t != 0xFF && t->f0 == *(u16 *)(D_800C4C48 + 8) && t->f2 == D_800C4C64) { /* PS1-layout: byte 0 of f0 */
        func_8010D8C0(a, t->f4);
        D_80122488 += 6;
    }
    t = PS1_P(StgTrig, D_8012248C);
    if (*(u8 *)t != 0xFF && t->f0 == *(u16 *)(w + 8) && t->f2 == *(s32 *)(w + 0x1C)) { /* PS1-layout: D_800C4C48's fields */
        func_8010D934(a, t->f4);
        D_8012248C += 6;
    }
    func_8010D9A8(a);
}

extern u32 D_8011C630[], D_8011C684[];
/* Init step of a stage object: sets bit 1 (mask 2) of f00, calls func_8002F9C4(obj, 0), sets fAC = 0 and calls func_800322A8(obj, 0, 0),
 * sets the three scale halfwords to 0x200 and f15E to 0x2108, points D_80122488 / D_8012248C at D_8011C630 / D_8011C684, clears f78 and
 * advances f08. */
void func_8010DBF0(StgRec *obj) {
    StgScale *scale = (StgScale *)((u8 *)obj + 0x158); /* PS1-layout */

    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, 0);
    obj->fAC = 0;
    func_800322A8((u8 *)obj, 0, 0);
    scale->z = 0x200;
    scale->y = 0x200;
    scale->x = 0x200;
    D_80122488 = PS1_A(D_8011C630);
    D_8012248C = PS1_A(D_8011C684);
    obj->f15E = 0x2108;
    obj->f78 = 0;
    obj->f08++;
}

/* The same function as st00's func_80104764 (identical asm: tools/families.py). */
/* Calls func_80030150 to copy the integer parts of the fixed-point position
 * into the record's halfword position. */
void func_8010DC84(StgRec *rec) {
    /* the callee reads three words from +0x1C and writes three halfwords from +0x14 */
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
}

/* State step: sets the animation fAC to 2 and starts it, runs the position/motion update func_80030150 on obj, advances state.
 * Caller is not visible in C (state table). */
void func_8010DCAC(StgRec *obj) {
    obj->fAC = 2;
    func_80030150(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
    func_800322A8((u8 *)obj, *(u8 *)&obj->fAC, 0); /* lbu: fAC is s8 */
    obj->state++;
}

/* State step: func_8002FEA4 moves obj by 0x50 along its heading. */
void func_8010DD04(StgRec *obj) {
    func_8002FEA4((u8 *)obj, 0x50, 0, 0);
}

extern u32 D_8011C6EC[];
/* Object step: runs the state handler D_8011C6EC[state] on obj, then plays sound effect 0x90 when the byte pointed to by f98 is 6 or
 * 0x16 (likely an animation frame marker; exact meaning unknown). */
void func_8010DD2C(StgRec *obj) {
    u32 v;

    PS1_FN(StgFn, D_8011C6EC[obj->state])(obj);
    v = *PS1_P(u8, obj->f98);
    if (v == 6 || v == 0x16) {
        func_8001A008(0x90, 0, 0x64);
    }
}

/* State step: sets the animation fAC to 0x12 and starts it, runs func_80030150 on obj, advances state. */
void func_8010DDA4(StgRec *obj) {
    obj->fAC = 0x12;
    func_80030150(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
    func_800322A8((u8 *)obj, *(u8 *)&obj->fAC, 0); /* lbu: fAC is s8 */
    obj->state++;
}

/* State step: waits until the byte pointed to by f98 equals 5, then resets the animation to 0 and advances state. Runs func_80030150
 * on obj every call. */
void func_8010DDFC(StgRec *obj) {
    if (*PS1_P(u8, obj->f98) == 5) {
        obj->fAC = 0;
        func_800322A8((u8 *)obj, 0, 0);
        obj->state++;
    }
    func_80030150(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
}

/* Empty record handler; the record is unused. */
void func_8010DE60(StgRec *unused) {}

extern u32 D_8011C6F4[];
/* Object step: runs the state handler D_8011C6F4[state] on obj. */
void func_8010DE68(StgRec *obj) {
    PS1_FN(StgFn, D_8011C6F4[obj->state])(obj);
}

/* State step: starts animation 0x13 and advances state. */
void func_8010DEA4(StgRec *obj) {
    obj->fAC = 0x13;
    func_800322A8((u8 *)obj, 0x13, 0);
    obj->state++;
}

/* State step: once the byte pointed to by f98 equals 0x59, starts animation 0x14, sets f0E to 9 and f0F to 5 (meaning unknown) and
 * advances state. */
void func_8010DEEC(StgRec *obj) {
    if (*PS1_P(u8, obj->f98) == 0x59) {
        obj->fAC = 0x14;
        func_800322A8((u8 *)obj, 0x14, 0);
        obj->f0E = 9;
        obj->f0F = 5;
        obj->state++;
    }
}

/* Empty: the body does nothing. */
void func_8010DF54(StgRec *rec) {}

extern u32 D_8011C700[];
/* Object step: runs the state handler D_8011C700[state] on obj, then the motion update func_80030150. */
void func_8010DF5C(StgRec *obj) {
    PS1_FN(StgFn, D_8011C700[obj->state])(obj);
    func_80030150(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
}

/* State step: on state 0 starts animation 0x15 and advances state. */
void func_8010DFB0(StgRec *obj) {
    if (obj->state == 0) {
        obj->fAC = 0x15;
        func_800322A8((u8 *)obj, 0x15, 0);
        obj->state++;
    }
}

/* The same function as st00's func_8010CEB8 (identical asm: tools/families.py). */
/* Starts animation 0x16 through func_800322A8 on entry and advances the
 * record's state. */
void func_8010E004(StgRec *rec) {
    if (rec->state == 0) {
        rec->fAC = 0x16;
        func_800322A8((u8 *)rec, 0x16, 0);
        rec->state++;
    }
}

/* State step: on state 0 starts animation 0x17 and advances state. */
void func_8010E058(StgRec *obj) {
    if (obj->state == 0) {
        obj->fAC = 0x17;
        func_800322A8((u8 *)obj, 0x17, 0);
        obj->state++;
    }
}

/* State step: on state 0 starts animation 0x18 and advances state; every call runs func_8002FEA4 on obj with -0x17 and plays sound
 * effect 0x90 when the byte pointed to by f98 is 2 or 0x25. */
void func_8010E0AC(StgRec *obj) {
    u32 v;

    if (obj->state == 0) {
        obj->fAC = 0x18;
        func_800322A8((u8 *)obj, 0x18, 0);
        obj->state++;
    }
    func_8002FEA4((u8 *)obj, -0x17, 0, 0);
    v = *PS1_P(u8, obj->f98);
    if (v == 2 || v == 0x25) {
        func_8001A008(0x90, 0, 0x64);
    }
}

/* State step: starts animation 0x19, runs func_80030150 on obj and advances state. */
void func_8010E144(StgRec *obj) {
    obj->fAC = 0x19;
    func_800322A8((u8 *)obj, 0x19, 0);
    func_80030150(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
    obj->state++;
}

/* State step: advances state once the byte pointed to by f98 equals 0x1A; every call runs func_8002FEA4 on obj with -0x17. */
void func_8010E198(StgRec *obj) {
    if (*PS1_P(u8, obj->f98) == 0x1A) {
        obj->state++;
    }
    func_8002FEA4((u8 *)obj, -0x17, 0, 0);
}

/* The same function as st00's func_80104764 (identical asm: tools/families.py). */
/* Calls func_80030150 to copy the integer parts of the fixed-point position
 * into the record's halfword position. */
void func_8010E1E4(StgRec *rec) {
    /* the callee reads three words from +0x1C and writes three halfwords from +0x14 */
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
}

extern u32 D_8011C70C[];
/* Object step: runs the state handler D_8011C70C[state] on obj. */
void func_8010E20C(StgRec *obj) {
    PS1_FN(StgFn, D_8011C70C[obj->state])(obj);
}

/* State step: at state 0 starts animation 0x1C and advances the state. */
void func_8010E248(StgRec *obj) {
    if (obj->state == 0) {
        obj->fAC = 0x1C;
        func_800322A8((u8 *)obj, 0x1C, 0);
        obj->state++;
    }
}

/* State step: starts animation 0x1A, sets f0C to 0x2C (meaning unknown) and advances state. */
void func_8010E29C(StgRec *obj) {
    obj->fAC = 0x1A;
    func_800322A8((u8 *)obj, 0x1A, 0);
    obj->f0C = 0x2C;
    obj->state++;
}

/* The same function as st00's func_8010CB7C (identical asm: tools/families.py). */
/* Ticks the record's f0C countdown and advances its state when it reaches zero. */
void func_8010E2E8(StgRec *rec) {
    if (--rec->f0C == 0) {
        rec->state++;
    }
}

/* State step: advances state once the byte pointed to by f98 equals 0xF. */
void func_8010E31C(StgRec *obj) {
    if (*PS1_P(u8, obj->f98) == 0xF) {
        obj->state++;
    }
}

/* State step: moves f24 back by 0x140000; once the byte pointed to by f98 equals 0x1A, adds 0x300000 to f20 and advances state. */
void func_8010E34C(StgRec *obj) {
    obj->f24 += 0xFFEC0000;
    if (*PS1_P(u8, obj->f98) == 0x1A) {
        obj->f20 += 0x300000;
        obj->state++;
    }
}

/* State step: adds 0x300000 to the word at f20. */
void func_8010E394(StgRec *obj) {
    obj->f20 += 0x300000;
}

extern u32 D_8011C718[];
/* Object step: runs the state handler D_8011C718[state] on obj, then the motion update func_80030150. */
void func_8010E3A8(StgRec *obj) {
    PS1_FN(StgFn, D_8011C718[obj->state])(obj);
    func_80030150(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
}

/* State step: on state 0 sets the three position-like words f1C/f20/f24 to fixed values, starts animation 0x1B and advances state;
 * runs func_80030150 on obj every call. */
void func_8010E3FC(StgRec *obj) {
    if (obj->state == 0) {
        obj->f1C = 0x01F40000;
        obj->f20 = 0xE5EA0000;
        obj->f24 = 0xFB2C0000;
        obj->fAC = 0x1B;
        func_800322A8((u8 *)obj, 0x1B, 0);
        obj->state++;
    }
    func_80030150(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
}

extern u32 D_8011C72C[];
void func_8003346C(u8 *);
void func_80033A28(u8 *);
/* Object step: runs the handler D_8011C72C[f09] on obj; with f0C zero calls func_80032488, otherwise func_80033A28 and
 * func_8003346C; then func_8002C8CC (0x32, 0x2AB). */
void func_8010E474(StgRec *obj) {
    PS1_FN(StgFn, D_8011C72C[obj->f09])(obj);
    if (obj->f0C == 0) {
        func_80032488(obj);
    } else {
        func_80033A28((u8 *)obj);
        func_8003346C((u8 *)obj);
    }
    func_8002C8CC((u8 *)obj, 0x32, 0x2AB, 0);
}

/* The per-frame step of a st00 stage handler (queued-object table entry). It publishes the record's position to the two camera
 * position words (D_800B51DC.. before the step, D_800B51C4.. after it), runs the state step (func_8010E474 + func_8010DAE0 once
 * the record has a state, func_8010DBF0 while f08 is 0), and while the flag f0B is 1 counts f0D up to 4; each time it wraps, the
 * colour word f15E steps by 0x421 and the flag clears when it reaches 0x4210. h: the record. The owner and the camera words'
 * meaning are not known, so the name stays. */
void func_8010E500(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;

    D_800B51DC[0] = rec->pos.x;
    D_800B51DE[0] = rec->pos.y;
    D_800B51E0[0] = rec->pos.z;
    if (rec->f08 != 0) {
        func_8010E474(rec);
        func_8010DAE0(rec);
    } else {
        func_8010DBF0(rec);
    }
    if (rec->f0B != 0 && rec->f0B == 1) { /* both tests are in the asm (beqz, then bne against 1) */
        rec->f0D++;
        if (rec->f0D == 4) {
            rec->f0D = 0;
            rec->f15E += 0x421;
            if ((s16)rec->f15E == 0x4210) {
                rec->f0B = 0;
            }
        }
    }
    D_800B51C4[0] = rec->pos.x;
    D_800B51C6[0] = rec->pos.y;
    D_800B51C8[0] = rec->pos.z;
}

extern u32 D_8011C784[];
/* Starts the first message/script list slot (this overlay's second set): stores the idx-th pointer of table D_8011C784 in D_80122490,
 * clears D_80122494, then calls func_8002D320 on obj's field f88. Called by func_8010E818 with a trigger's value. */
void func_8010E5F8(StgRec *obj, s32 idx) {
    D_80122490 = D_8011C784[idx];
    D_80122494 = 0;
    func_8002D320(obj->f88, 0x110010, func_8002D404(*PS1_P(u8, D_80122490), 0x2A, 0x33, 6));
}

extern u32 D_8011C790[];
/* Same for the second list: stores the idx-th pointer of table D_8011C790 in D_80122498, clears D_8012249C, then calls
 * func_8002D320 on obj's field f88. Called by func_8010E818 with a trigger's value. */
void func_8010E66C(StgRec *obj, s32 idx) {
    D_80122498 = D_8011C790[idx];
    D_8012249C = 0;
    func_8002D320(obj->f88, 0x130012, func_8002D404(*PS1_P(u8, D_80122498), 0x2A, 0x33, 6));
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm (functest st00_func_8010E6E0). Best device-free form: 31 differing lines, 316 B against
 * the 312 B symbol (PS1_P_LOW reads, so a cursor of 0 needs no guard). Not reached: the original keeps each counter's address in a3
 * for its three accesses and reads the next entry's ticks after the cursor store; a `u16 *cnt = &counter` local reaches that
 * (22 lines, 312 B) but is the early-address device. */
/* Steps the two sprite-id sequences of func_8010C6B8's kind (entries {u8 id; u8 pad; s16 ticks}) once per call: the cursor
 * D_80122490 / D_80122498 stays on an entry for `ticks` calls (counter D_80122494 / D_8012249C), then moves to the next entry
 * (a next entry with ticks <= 0 jumps back by -ticks entries), restarts the count and sets that entry's sprite id. A cursor of 0
 * reads the bottom of RAM, as the original does (PS1_P_LOW); a step adds to the stored address, keeping its alias. */
void func_8010E6E0(StgRec *obj) {
    StgSeq *p;
    u32 c, next; /* the cursor and its next entry as the PS1 addresses stored (any alias, 0 included), never rebuilt from p */
    s16 t;
    u16 n;

    n = D_80122494 + 1;
    D_80122494 = n;
    c = D_80122490;
    p = PS1_P_LOW(StgSeq, c);
    if ((s16)n == p->ticks) {
        next = c + 4;
        D_80122490 = next;
        t = p[1].ticks;
        if (t <= 0) {
            D_80122490 = next + t * 4;
        }
        D_80122494 = 0;
        func_8002D320(obj->f88, 0x110010, func_8002D404(PS1_P_LOW(StgSeq, D_80122490)->id, 0x2A, 0x33, 6));
    }
    n = D_8012249C + 1;
    D_8012249C = n;
    c = D_80122498;
    p = PS1_P_LOW(StgSeq, c);
    if ((s16)n == p->ticks) {
        next = c + 4;
        D_80122498 = next;
        t = p[1].ticks;
        if (t <= 0) {
            D_80122498 = next + t * 4;
        }
        D_8012249C = 0;
        func_8002D320(obj->f88, 0x130012, func_8002D404(PS1_P_LOW(StgSeq, D_80122498)->id, 0x2A, 0x33, 6));
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text_8010A9C8", func_8010E6E0);
#endif

extern u32 D_801224A0;
void func_8010E5F8(StgRec *, s32);
extern u32 D_801224A4;
void func_8010E6E0(StgRec *);
void func_8010E66C(StgRec *, s32);
/* The two cursors D_801224A0 / D_801224A4 walk a list of 6-byte triggers {u16 a, b, c}, terminated by a first byte of 0xFF: a
 * trigger fires when its a and b equal the scene record's pair (D_800C4C50/D_800C4C64 for the first list, the record
 * D_800C4C48's +8 and +0x1C for the second), runs its handler with c and the cursor moves on.
 * The same function as st00's func_8010C820 (identical asm: tools/families.py). */
void func_8010E818(StgRec *a) {
    u8 *w = D_800C4C48;
    StgTrig *t = PS1_P(StgTrig, D_801224A0);
    if (*(u8 *)t != 0xFF && t->f0 == *(u16 *)(D_800C4C48 + 8) && t->f2 == D_800C4C64) { /* PS1-layout: byte 0 of f0 */
        func_8010E5F8(a, t->f4);
        D_801224A0 += 6;
    }
    t = PS1_P(StgTrig, D_801224A4);
    if (*(u8 *)t != 0xFF && t->f0 == *(u16 *)(w + 8) && t->f2 == *(s32 *)(w + 0x1C)) { /* PS1-layout: D_800C4C48's fields */
        func_8010E66C(a, t->f4);
        D_801224A4 += 6;
    }
    func_8010E6E0(a);
}

extern u32 D_8011C798[], D_8011C7B0[];
/* Init step of a stage object: sets bit 1 (mask 2) of f00, calls func_8002F9C4(obj, 0), clears f78, sets f158 = 0x02000200 and the word at
 * +0x15C = 0x42100200, calls func_800322A8(obj, 0, 0), points D_801224A0 / D_801224A4 at D_8011C798 / D_8011C7B0 and advances f08. */
void func_8010E928(StgRec *obj) {
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, 0);
    obj->f78 = 0;
    obj->f158 = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0x4210);
    func_800322A8((u8 *)obj, 0, 0);
    D_801224A0 = PS1_A(D_8011C798);
    D_801224A4 = PS1_A(D_8011C7B0);
    obj->f08++;
}

/* Empty: the body does nothing. */
void func_8010E9BC(StgRec *rec) {}

/* The same function as func_8010EDD4 (identical asm: tools/families.py). */
/* Starts animation 0x10 through func_800322A8 and advances the record's state. */
void func_8010E9C4(StgRec *rec) {
    func_800322A8((u8 *)rec, 0x10, 0);
    rec->state++;
}

/* State step: advances state once the byte pointed to by f98 equals 0x18. */
void func_8010EA04(StgRec *obj) {
    if (*PS1_P(u8, obj->f98) == 0x18) {
        obj->state++;
    }
}

/* State step: adds 0x50000 to the word at f24; once the byte pointed to by f98 equals 0x36 it starts animation 0x11, turns the yaw by 0x800 and advances state. */
void func_8010EA34(StgRec *obj) {
    obj->f24 += 0x50000;
    if (*PS1_P(u8, obj->f98) == 0x36) {
        func_800322A8((u8 *)obj, 0x11, 0);
        obj->f56 += 0x800;
        obj->state++;
    }
}

/* State step: adds 0x50000 to the word at f24, and advances state once the byte pointed to by f98 equals 0xE. */
void func_8010EAA0(StgRec *obj) {
    obj->f24 += 0x50000;
    if (*PS1_P(u8, obj->f98) == 0xE) {
        obj->state++;
    }
}

/* State step: adds 0x200000 to f24 each call; when the byte pointed to by f98 equals 0x1C starts animation 1 and advances state. */
void func_8010EAE0(StgRec *obj) {
    obj->f24 += 0x200000;
    if (*PS1_P(u8, obj->f98) == 0x1C) {
        func_800322A8((u8 *)obj, 1, 0);
        obj->state++;
    }
}

/* State step: plays sound effect 0x91 when the byte pointed to by f98 is 4 or 0xC, and adds 0x200000 to f24 each call. */
void func_8010EB44(StgRec *obj) {
    u32 v = *PS1_P(u8, obj->f98);
    if (v == 4 || v == 0xC) {
        func_8001A008(0x91, 0, 0x64);
    }
    obj->f24 += 0x200000;
}

extern u32 D_8011C7C4[];
/* Object step: runs the state handler D_8011C7C4[state] on obj. */
void func_8010EBA8(StgRec *obj) {
    PS1_FN(StgFn, D_8011C7C4[obj->state])(obj);
}

extern u32 D_8011C7DC[];
/* Object step: runs the handler D_8011C7DC[f09] on obj, then func_80030150, func_80032488 and func_8002C8CC (0x32, 0x2AB). */
void func_8010EBE4(StgRec *obj) {
    PS1_FN(StgFn, D_8011C7DC[obj->f09])(obj);
    func_80030150(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
    func_80032488(obj);
    func_8002C8CC((u8 *)obj, 0x32, 0x2AB, 0);
}

/* The per-frame step of a st00 stage handler (an ObjCall table entry): like func_8010E500 it publishes the record's position to the camera position words
 * (D_800B51DC.. before the step, D_800B51C4.. after it); it runs func_8010EBE4 while f08 is set, else func_8010E928, then func_8010E818. */
void func_8010EC54(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;

    D_800B51DC[0] = rec->pos.x;
    D_800B51DE[0] = rec->pos.y;
    D_800B51E0[0] = rec->pos.z;
    if (rec->f08 != 0) {
        func_8010EBE4(rec);
    } else {
        func_8010E928(rec);
    }
    func_8010E818(rec);
    D_800B51C4[0] = rec->pos.x;
    D_800B51C6[0] = rec->pos.y;
    D_800B51C8[0] = rec->pos.z;
}

/* Init step of a stage object (run while f08 is 0): sets fixed values in f1C/f20/f24, resets the animation (fAC = 0), sets the
 * scale halfwords to 0x200, clears f78 and a few bytes in the padding area, sets f15E and advances f08. Run by func_8010F074. */
void func_8010ECF0(StgRec *obj) {
    StgScale *scale = (StgScale *)((u8 *)obj + 0x158); /* PS1-layout */

    func_8002F9C4((u8 *)obj, 0);
    obj->f1C = 0x02000000;
    obj->f20 = 0xE3FF0000;
    obj->fAC = 0;
    obj->f24 = 0x03000000;
    func_800322A8((u8 *)obj, *(u8 *)&obj->fAC, 0); /* lbu: fAC is s8 */
    obj->f10B = -1;
    obj->f107 = -1;
    obj->f128 = 0xD;
    scale->z = 0x200;
    scale->y = 0x200;
    scale->x = 0x200;
    obj->f78 = 0;
    obj->f103 = 0;
    obj->f15E = 0x14A5;
    obj->f08++;
}

/* When state is 0: func_800322A8(rec, 0, 0) and state += 1. */
void func_8010ED88(StgRec *rec) {
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 0, 0);
        rec->state++;
    }
}

/* The same function as func_8010E9C4 (identical asm: tools/families.py). */
/* Starts animation 0x10 through func_800322A8 and advances the record's state. */
void func_8010EDD4(StgRec *rec) {
    func_800322A8((u8 *)rec, 0x10, 0);
    rec->state++;
}

/* State step: when the byte pointed to by f98 equals 0x12 starts animation 0x11 and advances state; every call runs func_8002FEA4
 * on obj with 0x17. */
void func_8010EE14(StgRec *obj) {
    if (*PS1_P(u8, obj->f98) == 0x12) {
        func_800322A8((u8 *)obj, 0x11, 0);
        obj->state++;
    }
    func_8002FEA4((u8 *)obj, 0x17, 0, 0);
}

/* State step: func_8002FEA4 moves obj by 0x17 along its heading. */
void func_8010EE7C(StgRec *obj) {
    func_8002FEA4((u8 *)obj, 0x17, 0, 0);
}

extern u32 D_8011C7E4[];
/* Object step: runs the state handler D_8011C7E4[state] on obj. */
void func_8010EEA4(StgRec *obj) {
    PS1_FN(StgFn, D_8011C7E4[obj->state])(obj);
}

/* State step: starts animation 0x12 and advances state. */
void func_8010EEE0(StgRec *obj) {
    func_800322A8((u8 *)obj, 0x12, 0);
    obj->state++;
}

/* State step: once the byte pointed to by f98 equals 0x77, starts animation 0x14 (without setting fAC) and advances state. */
void func_8010EF20(StgRec *obj) {
    if (*PS1_P(u8, obj->f98) == 0x77) {
        func_800322A8((u8 *)obj, 0x14, 0);
        obj->state++;
    }
}

/* Empty record handler; the record is unused. */
void func_8010EF74(StgRec *unused) {}

extern u32 D_8011C7F0[];
/* Object step: runs the state handler D_8011C7F0[state] on obj. */
void func_8010EF7C(StgRec *obj) {
    PS1_FN(StgFn, D_8011C7F0[obj->state])(obj);
}

/* When state is 0: func_800322A8(rec, 0x13, 0) and state += 1. */
void func_8010EFB8(StgRec *rec) {
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 0x13, 0);
        rec->state++;
    }
}

extern u32 D_8011C7FC[];
/* Object step (f08 != 0): runs the handler D_8011C7FC[f09] on obj, then func_80030150, func_8002C8CC (0x190, 0x200) and
 * func_80032488. Called by func_8010F074. */
void func_8010F004(StgRec *obj) {
    PS1_FN(StgFn, D_8011C7FC[obj->f09])(obj);
    func_80030150(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
    func_8002C8CC((u8 *)obj, 0x190, 0x200, 0);
    func_80032488(obj);
}

void func_8010F004(StgRec *obj);
void func_8010ECF0(StgRec *obj);
/* The same function as st00's func_80104474 (identical asm: tools/families.py). */
/* Dispatches this object's record to func_8010ECF0 or func_8010F004 using f08. */
void func_8010F074(ObjHdr *h) {
    if (((StgRec *)h)->f08 != 0) {
        func_8010F004((StgRec *)h);
        return;
    }
    func_8010ECF0((StgRec *)h);
}

/* Init step of a stage object: sets bit 1 (mask 2) of f00, calls func_8002F9C4(obj, 0), clears f78, sets f158 = 0x02000200 and the word at
 * +0x15C = 0x42100200, stores -1 at +0x10B and +0x107, 0 at +0x103 and 0xD at +0x128, calls func_800322A8(obj, 0, 0) and advances f08. */
void func_8010F0B4(StgRec *obj) {
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, 0);
    obj->f78 = 0;
    obj->f158 = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0x4210);
    obj->f10B = -1;
    obj->f107 = -1;
    obj->f103 = 0;
    obj->f128 = 0xD;
    func_800322A8((u8 *)obj, 0, 0);
    obj->f08++;
}

void func_800334C4(u8 *);
/* State step: on state 0 starts animation 0x0 and advances state; afterwards each call steps the animation (func_80032538) and runs func_800334C4. */
void func_8010F140(StgRec *obj) {
    if (obj->state == 0) {
        func_800322A8((u8 *)obj, 0x0, 0);
        obj->state++;
    } else {
        func_80032538(obj);
        func_800334C4((u8 *)obj);
    }
}

/* State step: on state 0 starts animation 0x15 and advances state; afterwards each call steps the animation (func_80032538) and runs func_800334C4. */
void func_8010F1A0(StgRec *obj) {
    if (obj->state == 0) {
        func_800322A8((u8 *)obj, 0x15, 0);
        obj->state++;
    } else {
        func_80032538(obj);
        func_800334C4((u8 *)obj);
    }
}

/* State step: on state 0 starts animation 0x16 and advances state; afterwards each call steps the animation (func_80032538) and runs func_800334C4. */
void func_8010F200(StgRec *obj) {
    if (obj->state == 0) {
        func_800322A8((u8 *)obj, 0x16, 0);
        obj->state++;
    } else {
        func_80032538(obj);
        func_800334C4((u8 *)obj);
    }
}

/* When state is 0: func_800322A8(rec, 0, 0) and state += 1. */
void func_8010F260(StgRec *rec) {
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 0, 0);
        rec->state++;
    }
}

extern u32 D_8011C80C[];
/* Object step (f08 != 0): runs func_80030150 on obj, then the handler D_8011C80C[f09], then func_8002C8CC (0x190, 0x200).
 * Called by func_8010F314. */
void func_8010F2AC(StgRec *obj) {
    func_80030150(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
    PS1_FN(StgFn, D_8011C80C[obj->f09])(obj);
    func_8002C8CC((u8 *)obj, 0x190, 0x200, 0);
}

void func_8010F2AC(StgRec *obj);
void func_8010F0B4(StgRec *obj);
/* The same function as st00's func_80104474 (identical asm: tools/families.py). */
/* Dispatches this object's record to func_8010F0B4 or func_8010F2AC using f08. */
void func_8010F314(ObjHdr *h) {
    if (((StgRec *)h)->f08 != 0) {
        func_8010F2AC((StgRec *)h);
        return;
    }
    func_8010F0B4((StgRec *)h);
}

extern u32 D_8011C84C[];
void func_80051BAC(u8 *);

/* An object handler (row of D_8011A5D4): runs the state handler (the row D_8011C84C by byte +8), steps the animation frame +0xF (0..5) unless flag 1 of byte +3 is set and, with the flag
 * clear, starts the effect func_800341BC at the three halfwords +0x90 (0x4000 when the state +0xA is set, else 0x8000) and calls func_80051BAC, then func_8002C8CC. */
void func_8010F354(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u16 pos[4]; /* the fourth halfword stands for the original's unwritten stack padding: func_800341BC reads eight bytes */

    PS1_FN(StgFn, D_8011C84C[rec->f08])(rec);
    if (!(rec->f03 & 1)) {
        rec->f0F++;
    }
    if ((s8)rec->f0F == 6) {
        rec->f0F = 0;
    }
    pos[0] = *(u16 *)((u8 *)rec + 0x90); /* PS1-layout */
    pos[1] = *(u16 *)((u8 *)rec + 0x92); /* PS1-layout */
    pos[2] = *(u16 *)((u8 *)rec + 0x94); /* PS1-layout */
    if (!(rec->f03 & 1)) {
        if (rec->state != 0) {
            func_800341BC((u8 *)pos, 0x20, 0, 0x4000, rec->f01, (u8 *)rec + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        } else {
            func_800341BC((u8 *)pos, 0x20, 0, 0x8000, rec->f01, (u8 *)rec + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        }
        func_80051BAC((u8 *)rec);
    }
    func_8002C8CC((u8 *)rec, 0x3C, 0x200, 0);
}

extern u16 D_8011C81C[], D_8011C81E[], D_8011C834[], D_8011C836[];
s32 func_8010FDD4(StgRec *);

/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (D_8011C834 with flag 0x80 of byte +3, else D_8011C81C), and starts the motion: func_8010FDD4 may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped. */
void func_8010F47C(StgRec *rec) {
    /* unused frame slot shared with the sibling functions func_8010F8E8, func_8010FC88 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original's frame has these 16 bytes */

    rec->f0B = 0;
    rec->state = 0;
    rec->f0C = 0;
    rec->f0E = 0;
    rec->f0F = 0;
    rec->f7C = 0;
    rec->f44 = (u32)(-rsin(rec->f64) * rec->f9C) >> 4;
    rec->f46 = -rec->fA0 << 8;
    rec->f48 = (u32)(-rcos(rec->f64) * rec->f9C) >> 4;
    rec->f4C = 0;
    rec->f50 = 0;
    rec->f9C = 0;
    rec->f88 = 0x3D48000E;
    rec->f4E = 0x200;
    rec->f8C = 0x2C808080;
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    *(s32 *)((u8 *)rec + 0x34) = rec->f1C - ((u32)rec->f44 << 10); /* PS1-layout */
    *(s32 *)((u8 *)rec + 0x38) = rec->f20; /* PS1-layout */
    *(s32 *)((u8 *)rec + 0x3C) = rec->f24 - ((u32)rec->f48 << 10); /* PS1-layout */
    func_80030150(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
    rec->f78 = 0;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 34 lines (504 -> 516 B) */
        *((u8 *)rec + 0x96) = D_8011C834[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_8011C836[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)rec + 0x96) = D_8011C81C[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_8011C81E[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)rec + 0x98) = 0x20; /* PS1-layout */
    rec->f74 = 1;
    rec->f00 |= 2;
    if ((s16)func_8010FDD4(rec)) { /* kept as written: cast `(s16)` removed changes 2 lines (504 -> 500 B) */
        rec->f08 = 3;
        rec->f0D = 0;
    }
    *(u16 *)((u8 *)rec + 0x90) = rec->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x94) = rec->pos.z; /* PS1-layout */
    rec->f0E &= 0xFB;
    rec->f08++;
}

void Stg_integrate_clamped_velocity(StgRec *);
void func_80110164(StgRec *, StgFx *);

/* State 1 of the record's handler row (see func_8010F47C): the flags +0x9C decide. Bit 0x20000000 starts a throw along the player's yaw (speeds +0x44/+0x48
 * = -sin/-cos * 32 >> 4, +0x46 = -0x1000, state 1). Else any of the hit flags (0x1C000000 in state 1, 0x1A000000 in state 0) or, with flag 1 of byte +3
 * clear, a set +0x7C ends the record: effect func_80110164, byte +0 = 0 and func_800318D8. Otherwise +0x34 takes the fixed position +0x1C and +0x2C the
 * 16-bit one, the shape bytes +0x96/+0x97 come from the frame tables as in func_8010F47C, Stg_integrate_clamped_velocity steps, func_8010FDD4 and the counter +0xC (0x96
 * steps, then state 3) may end the motion, and +0x90..+0x94 get the position (+0x92 less 0x10). */
/* FUNCTIONAL: the body copies the positions through StgPos32/StgPos views over the u32 fields +0x2C..+0x43 and stores halfwords into the s32 fields f90/f94 (UB-class views and cast stores over other fields, as st10 func_801085DC's StgPos view, refused 2026-11-10); the `pad[6]` frame pad (sibling func_80102600 outside the file) stays as written; re-tiered m7-fakematch3fix from the frame-pad marker; equivalence test src/pc/functest/st00_func_8010F674.c. */
#ifdef NON_MATCHING
void func_8010F674(StgRec *rec) {
    /* unused frame slot shared with the sibling functions func_80102600 (in this unit): the same 56 B frame, registers saved at sp+40/44/48, unused local area sp+16..39, sp+52..55 */
    s32 pad[6]; /* unused: the original's frame has these 24 bytes */
    u32 f = rec->f9C;
    StgFx *fx;

    if (f & 0x20000000) {
        rec->f44 = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        rec->f46 = -0x1000;
        rec->f48 = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        rec->state = 1;
        rec->f9C = 0;
    } else if (rec->state != 0) {
        if (!(f & 0x1C000000)) {
            goto cont;
        }
        goto hit;
    } else if (f & 0x1A000000) {
        goto hit;
    }
cont:
    rec->f9C = 0;
    if (!(rec->f03 & 1)) {
        if (rec->f7C != 0) {
hit:
            rec->f9C = 0;
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                func_80110164(rec, fx);
            }
            rec->f00 = 0;
            func_800318D8((u8 *)rec);
            return;
        }
    } else {
        rec->f7C = 0;
    }
    *(StgPos32 *)((u8 *)rec + 0x34) = *(StgPos32 *)((u8 *)rec + 0x1C); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0x2C) = rec->pos; /* PS1-layout */
    rec->f8C = 0x2C808080;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 36 lines (628 -> 636 B) */
        *((u8 *)rec + 0x96) = D_8011C834[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_8011C836[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)rec + 0x96) = D_8011C81C[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_8011C81E[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
    }
    Stg_integrate_clamped_velocity(rec);
    func_80030150(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    if ((s16)func_8010FDD4(rec)) { /* kept as written: cast `(s16)` removed changes 6 lines (628 -> 624 B) */
        rec->f08 = 3;
        rec->f0D = 0;
    }
    if (*(u8 *)&rec->f0C >= 0x96) {
        rec->f08 = 3;
        rec->f0D = 0;
    } else {
        rec->f0C++;
    }
    *(u16 *)((u8 *)rec + 0x90) = rec->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x94) = rec->pos.z; /* PS1-layout */
    *((u8 *)rec + 0x76) = 0; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text_8010A9C8", func_8010F674);
#endif

/* The same function as st05's func_80121FDC (identical asm: tools/families.py). */
/* Copies the integer position into the sprite fields and picks a texture pair
 * using f03 and f0F. Tries to allocate and initialize an effect, then releases
 * the actor through func_800318D8. */
void func_8010F8E8(StgRec *rec) {
    s32 x;
    s32 y;
    s32 z;
    StgFx *fx;
    /* unused frame slot shared with the sibling functions func_80113100, func_8011E334, func_80121B70 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger than the C needs */

    x = *(u16 *)((u8 *)rec + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
    y = *(u16 *)((u8 *)rec + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)rec + 0x26); /* PS1-layout */
    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    rec->pos.x = x;
    *(u16 *)((u8 *)rec + 0x90) = x; /* PS1-layout */
    rec->pos.y = y;
    *(u16 *)((u8 *)rec + 0x92) = y; /* PS1-layout */
    rec->pos.z = z;
    *(u16 *)((u8 *)rec + 0x94) = z; /* PS1-layout */
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 20 lines (268 -> 248 B) */
        *((u8 *)rec + 0x96) = D_8011C834[(s8)rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_8011C836[(s8)rec->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)rec + 0x96) = D_8011C81C[(s8)rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_8011C81E[(s8)rec->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)rec + 0x98) = 0x20; /* PS1-layout */
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        func_80110164(rec, fx);
    }
    rec->f00 = 0;
    func_800318D8((u8 *)rec);
}

/* State 1 of the record's other handler row (see func_8010F674, of which this is the variant without the +0x7C and flag-1 test): the flags +0x9C decide.
 * Bit 0x20000000 starts a throw along the player's yaw (speeds +0x44/+0x48 = -sin/-cos * 32 >> 4, +0x46 = -0x1000, states +8 and +0xA = 1, +0x4E = 0x200).
 * Else any hit flag (0x1C000000 in state 1, 0x1A000000 in state 0) ends the record: effect func_80110164, byte +0 = 0 and func_800318D8. Otherwise
 * the shape bytes +0x96/+0x97 come from the frame tables (as in func_8010F47C) while the speeds +0x44/+0x48 are not both 0, +0x34/+0x2C take the
 * positions, Stg_integrate_clamped_velocity steps, func_8010FDD4 may hit, +0x90..+0x94 get the position (+0x92 less 0x10), and the counter +0xD (at most 0x1E, flashing
 * the colour word +0x8C on every frame whose bit it shares with 1 or, from 0xF on, -1) runs out into the hit code, written out at each of its three places (a goto to one copy does not match). */
/* FUNCTIONAL: the speed test reads the s16 fields f44/f46 as one word through an s32 cast at +0x44 (a UB-class cast read, refused 2026-11-03), and the body also copies the positions through StgPos32/StgPos views over the u32 fields +0x2C..+0x43 and stores halfwords into the s32 fields f90/f94 (UB-class views and cast stores); the `pad[4]` frame pad (siblings in other overlays) stays as written; re-tiered m7-fakematch3fix from the frame-pad marker; equivalence test src/pc/functest/st00_func_8010F9F4.c. */
#ifdef NON_MATCHING
void func_8010F9F4(StgRec *rec) {
    /* unused frame slot shared with the sibling functions st03:func_80105694, st05:func_80108324, st05:func_80111F80 (in other stage overlays): the same 48 B frame, registers saved at sp+32/36/40, unused local area sp+16..31, sp+44..47 */
    s32 pad[4]; /* unused: the original's frame has these 16 bytes */
    StgFx *fx;
    s16 m;

    if (rec->f9C & 0x20000000) {
        rec->f44 = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        rec->f46 = -0x1000;
        rec->f48 = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        rec->state = 1;
        rec->f08 = 1;
        rec->f4C = 0;
        rec->f4E = 0x200;
        rec->f50 = 0;
        rec->f9C = 0;
    } else if (rec->state != 0) {
        if (rec->f9C & 0x1C000000) {
            rec->f9C = 0;
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                func_80110164(rec, fx);
            }
            rec->f00 = 0;
            func_800318D8((u8 *)rec);
            return;
        }
    } else if (rec->f9C & 0x1A000000) {
        rec->f9C = 0;
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            func_80110164(rec, fx);
        }
        rec->f00 = 0;
        func_800318D8((u8 *)rec);
        return;
    }
    rec->f9C = 0;
    if (*(s32 *)((u8 *)rec + 0x44) != 0 || rec->f48 != 0) { /* PS1-layout: the words +0x44/+0x46 */
        if (rec->f03 & 0x80) {
            /* kept as written: reread `rec->f0F` x4 cached in a local changes 39 lines (660 -> 664 B) */
            *((u8 *)rec + 0x96) = D_8011C834[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
            *((u8 *)rec + 0x97) = D_8011C836[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        } else {
            *((u8 *)rec + 0x96) = D_8011C81C[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
            *((u8 *)rec + 0x97) = D_8011C81E[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        }
    }
    *(StgPos32 *)((u8 *)rec + 0x34) = *(StgPos32 *)((u8 *)rec + 0x1C); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0x2C) = rec->pos; /* PS1-layout */
    Stg_integrate_clamped_velocity(rec);
    func_80030150(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    func_8010FDD4(rec);
    *(u16 *)((u8 *)rec + 0x90) = rec->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x94) = rec->pos.z; /* PS1-layout */
    if (rec->f0D < 0x1E) {
        if (rec->f0D < 0xF) {
            m = 1;
        } else {
            m = -1;
        }
        if (rec->f0D & m) {
            if ((u8)rec->f8C == 0xFF) {
                rec->f8C = 0x2C808080;
            } else {
                rec->f8C = 0x2CFFFFFF;
            }
        }
        rec->f0D = rec->f0D + 1;
    } else {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            func_80110164(rec, fx);
        }
        rec->f00 = 0;
        func_800318D8((u8 *)rec);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text_8010A9C8", func_8010F9F4);
#endif

/* The same function as st05's func_8012237C (identical asm: tools/families.py). */
/* Initializes the sprite fields using the actor's fixed-point position and
 * a texture pair selected by f03 and f0F. Saves the current position and
 * enables mask 0x02 of f00. */
void func_8010FC88(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    /* unused frame slot shared with the sibling functions func_80113100, func_8011E334, func_80121B70 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger than the C needs */

    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    rec->f7C = 0;
    *(u8 *)((u8 *)rec + 0x76) = 0; /* PS1-layout */
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x90) = m->pos.x; /* PS1-layout */
    *(s16 *)((u8 *)rec + 0x92) = m->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x94) = m->pos.z; /* PS1-layout */
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 19 lines (332 -> 300 B) */
        *((u8 *)rec + 0x96) = D_8011C834[(s8)rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_8011C836[(s8)rec->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)rec + 0x96) = D_8011C81C[(s8)rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_8011C81E[(s8)rec->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)rec + 0x98) = 0x20; /* PS1-layout */
    rec->f00 |= 2;
}

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
void func_801101BC(StgRec *, StgFx *);

/* The hit handler of the record: func_8004B414's hit mask (0: nothing happens). With mask bit 0x1000 (a bounce) a vertical speed +0x46 within
 * +-0xA00 stops the record (the six speed halfwords cleared, returns 1), else +0x46 becomes |v * 0xA0| >> 8 and +0x44/+0x48 are halved. The hit
 * effect: in stage 0xB with the height +0x16 = -1 (bounce only) func_80031930, sound 0x102 and the effect func_801101BC (given func_80031618's
 * record even when it is 0); else sound 0xB3 (not for the other mask in that stage case) and an effect record (kind 1, 0x83) that takes the 0x34
 * bytes at +0x88. func_8004AC8C gets the speeds and the mask. */
s32 func_8010FDD4(StgRec *rec) {
    s32 ret = 0;
    s32 hit = func_8004B414((u8 *)rec);
    StgFx *fx;

    if (hit != 0) {
        if (hit & 0x1000) {
            if (rec->f46 >= 0 ? rec->f46 <= 0xA00 : -rec->f46 <= 0xA00) {
                ret = 1;
                rec->f44 = 0;
                rec->f46 = 0;
                rec->f48 = 0;
                rec->f4C = 0;
                rec->f4E = 0;
                rec->f50 = 0;
            } else {
                s32 t = rec->f46 * 0xA0;
                u32 r;

                r = (u32)t >> 8;
                if (t < 0) {
                    r = (u32)-t >> 8;
                }
                rec->f46 = r;
                rec->f44 = rec->f44 >> 1;
                rec->f48 = rec->f48 >> 1;
            }
            if (Game_stage[0] == STAGE_LAKE_JYUN && rec->pos.y == -1) {
                func_80031930((u8 *)rec);
                func_8001A050(0x102, &rec->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
                func_801101BC(rec, fx);
            } else {
                func_8001A050(0xB3, &rec->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    fx->kind = 1;
                    fx->f2 = 0x83;
                    fx->f3 = 0;
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (!(Game_stage[0] == STAGE_LAKE_JYUN && rec->pos.y == -1)) {
                func_8001A050(0xB3, &rec->pos);
            }
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 1;
                fx->f2 = 0x83;
                fx->f3 = 0;
                *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
            }
        }
        func_8004AC8C((SVECTOR *)((u8 *)rec + 0x44), hit); /* PS1-layout */
    }
    return ret;
}

/* Velocity step: adds the accelerations f4C/f4E/f50 to the speeds f44/f46/f48, clamps each to +-0x6000 and adds each << 8 to the fixed-point position
 * f1C/f20/f24. The original then rewrites pos unchanged (STG_REWRITE_HALF). */
void Stg_integrate_clamped_velocity(StgRec *rec) {
    rec->f44 += rec->f4C;
    rec->f46 += rec->f4E;
    rec->f48 += rec->f50;
    if (rec->f44 < -0x6000) {
        rec->f44 = -0x6000;
    } else if (rec->f44 > 0x6000) {
        rec->f44 = 0x6000;
    }
    if (rec->f46 < -0x6000) {
        rec->f46 = -0x6000;
    } else if (rec->f46 > 0x6000) {
        rec->f46 = 0x6000;
    }
    if (rec->f48 < -0x6000) {
        rec->f48 = -0x6000;
    } else if (rec->f48 > 0x6000) {
        rec->f48 = 0x6000;
    }
    rec->f1C += (u32)rec->f44 << 8;
    rec->f20 += (u32)rec->f46 << 8;
    rec->f24 += (u32)rec->f48 << 8;
    STG_REWRITE_HALF(rec->pos.x);
    STG_REWRITE_HALF(rec->pos.y);
    STG_REWRITE_HALF(rec->pos.z);
}

/* Sets fx kind = 5 and f2 = 0x80; f3 = 0x42 when state is 0, else 2; f38 = the position of rec. */
void func_80110164(StgRec *rec, StgFx *fx) {
    fx->kind = 5;
    fx->f2 = 0x80;
    if (rec->state == 0) {
        fx->f3 = 0x42;
    } else {
        fx->f3 = 2;
    }
    fx->f38 = rec->pos;
}

/* Sets fx kind = 1, f2 = 0x19, f3 = 0; f38 = the position of rec. */
void func_801101BC(StgRec *rec, StgFx *fx) {
    fx->kind = 1;
    fx->f2 = 0x19;
    fx->f3 = 0;
    fx->f38 = rec->pos;
}

extern u32 D_8011C860[];
/* Object step: runs the state handler D_8011C860[f08] on obj, then clears fD0. */
void func_801101F8(ObjHdr *h) {
    PS1_FN(StgFn, D_8011C860[((StgRec *)h)->f08])((StgRec *)h);
    ((StgRec *)h)->fD0 = 0;
}

void func_80036470(u8 *block);
extern u8 D_8011C880[];
void func_8011032C(StgRec *obj);
/* The same function as st09's func_80114400 (identical asm: tools/families.py). */
/* Initializes the actor record and stores in fF0 the record func_80036294 returns for f0C.
 * Sets the starting state, scale and colour and calls func_8011032C. */
void func_80110244(StgRec *rec) {
    rec->fF0 = PS1_A(func_80036294(rec->f0C));
    if (!(rec->f0E & 1)) {
        rec->f00 |= 2;
    }
    STG_SET_HALF_PAIR(rec->f54, rec->f56, 0, 0);
    STG_SET_HALF_PAIR(rec->f58, rec->f5A, 0, 0);
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    rec->f88 = *(s32 *)(PS1_P(u8, rec->fF0) + 0x88); /* PS1-layout */
    rec->fB2 = rec->f0D;
    rec->fBC = 0x10;
    rec->fC0 = 0;
    rec->fC4 = 0;
    rec->fD0 = 0;
    func_80036470((u8 *)rec + 0xE0); /* PS1-layout */
    rec->fF4 = 0x1000;
    rec->fF8 = 0x1000;
    *(s32 *)((u8 *)rec + 0xFC) = 0x1000; /* PS1-layout */
    rec->f6E = 0x400;
    rec->f78 = PS1_A(D_8011C880);
    rec->f08 = 1;
    rec->f09 = 0;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    rec->fB4 = 0x808080;
    func_8011032C(rec);
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
/* The part of the record from 0xBC on that func_801144E8 works on (PS1-layout: offsets from 0xBC, with the StgRec offsets): the flag halfword, the
 * random halfword, the byte at 0xC4, the countdown at 0xC6, the 8-byte position copy at 0xC8, the near-object at 0xD0 and the parent record's address at 0xF0. */
typedef struct {
    u16 f00;        /* 0x00 (0xBC) */
    s16 f02;        /* 0x02 (0xBE) */
    u8 pad4[0x4];
    u8 f08;         /* 0x08 (0xC4) */
    u8 pad9;
    s16 f0A;        /* 0x0A (0xC6) */
    Bytes8 f0C;     /* 0x0C (0xC8) */
    u8 f14[8];      /* 0x14 (0xD0) */
    u8 pad1C[0x18];
    u32 f34;        /* 0x34 (0xF0) */
} StgTail144E8;
PS1_LAYOUT(StgTail144E8, 0x38);
s32 func_80111634(StgRec *rec);
extern u32 D_8011C86C[];
extern StgPos D_801224AC[1];
extern s16 D_801224AE[1];
extern s16 D_801224B0[1];
extern StgPos32 D_801224B4[1];
extern s32 D_801224B8;
extern s32 D_801224BC;
/* Per-frame step of the record: copies the position to pos2/fix2/rot2, picks the colour (white once when flag 0x20 of f0E is set) and a random value,
 * follows the parent's vector and matrix when flag 0x10 of the tail halfword is set, runs the state handler D_8011C86C[f09], then rebuilds the matrix
 * at 0x8C from rot (when the flag is clear), lets func_8002FEA4 move the record (0x40) and registers the near-object (record bit 0 and flag 8).
 * The same function as st09's func_801144E8 (identical asm: tools/families.py). */
void func_8011032C(StgRec *obj) {
    StgTail144E8 *tail = (StgTail144E8 *)((u8 *)obj + 0xBC); /* PS1-layout */

    *(Bytes8 *)&((StgMove *)obj)->pos2 = *(Bytes8 *)&((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    *(Bytes8 *)&((StgMove *)obj)->rot2 = *(Bytes8 *)&((StgMove *)obj)->rot;
    if (obj->f0E & 0x20) {
        obj->f0E &= 0xDF;
        obj->fB4 = 0x00FFFFFF; /* white */
    } else {
        obj->fB4 = 0x808080;
    }
    tail->f02 = rand();
    if ((obj->f00 & 2) && (tail->f00 & 0x10)) {
        ((StgMove *)obj)->pos = *(StgPos *)&PS1_P(StgRec, tail->f34)->f180[obj->f0D];
        ((StgMove *)obj)->fix.x = (s32)((u32)(s32)((StgMove *)obj)->pos.x << 16);
        ((StgMove *)obj)->fix.y = (s32)((u32)(s32)((StgMove *)obj)->pos.y << 16); /* x, y, z in this order: the other orders change the load order */
        ((StgMove *)obj)->fix.z = (s32)((u32)(s32)((StgMove *)obj)->pos.z << 16);
        *(Bytes8 *)((u8 *)obj + 0xAC) = *(Bytes8 *)&((StgMove *)obj)->pos; /* PS1-layout: the 8 bytes at 0xAC */
        *(MATRIX *)((u8 *)obj + 0x8C) = ((MATRIX *)((u8 *)PS1_P(StgRec, tail->f34) + 0x240))[obj->f0D]; /* PS1-layout */
        obj->fB2 = obj->f0D;
    }
    if (tail->f00 & 2) {
        func_80111634(obj);
    }
    PS1_FN(StgFn, D_8011C86C[obj->f09])(obj);
    if (tail->f00 & 1) {
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        tail->f00 &= 0xFFFE;
    }
    if (tail->f0A != 0) {
        tail->f0A--;
    }
    if (!(tail->f00 & 0x10)) {
        *(Bytes8 *)((u8 *)obj + 0xAC) = *(Bytes8 *)&((StgMove *)obj)->pos; /* PS1-layout: the 8 bytes at 0xAC */
        obj->fB2 = obj->f0D;
        D_801224AC[0].x = ((StgMove *)obj)->rot.z;
        D_801224AE[0] = ((StgMove *)obj)->rot.x;
        D_801224B0[0] = ((StgMove *)obj)->rot.y;
        RotMatrix((SVECTOR *)D_801224AC, (MATRIX *)((u8 *)obj + 0x8C) /* PS1-layout: the matrix, translation included, from 0x8C */);
        D_801224B4[0].x = 0x200;
        D_801224B8 = 0x200;
        D_801224BC = 0x200;
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x8C), (VECTOR *)D_801224B4); /* PS1-layout */
    }
    if (tail->f00 & 0x40) {
        D_801224AC[0] = ((StgMove *)obj)->pos;
        D_801224B4[0] = ((StgMove *)obj)->fix;
        func_8002FEA4((u8 *)obj, 0x1800, 0, 0);
        func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
        ((StgMove *)obj)->pos = D_801224AC[0];
        ((StgMove *)obj)->fix = D_801224B4[0];
    }
    if ((obj->f00 & 1) && (tail->f00 & 8)) {
        D_801224AC[0] = ((StgMove *)obj)->pos;
        D_801224B4[0] = ((StgMove *)obj)->fix;
        func_8002FEA4((u8 *)obj, 0x1800, 0, 0);
        tail->f0C = *(Bytes8 *)&((StgMove *)obj)->pos;
        ((StgMove *)obj)->pos = D_801224AC[0];
        ((StgMove *)obj)->fix = D_801224B4[0];
        func_8003430C((u8 *)tail + 0xC /* PS1-layout */, 0x50, (u8 *)&((StgMove *)obj)->pos, 0x40, 0x200, 0xA000, obj->f01, tail->f14, tail->f08 | 0x09880000, 0x800000, 0);
    }
}

/* D_8011C860 handler: passes the record to func_800318D8. */
void func_80110834(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

/* Empty record handler; the record is unused. */
void func_80110854(StgRec *rec) {}

/* The part of the record from 0xBC on that func_80114D5C works on (PS1-layout: offsets from 0xBC, with the StgRec offsets): the flag halfword, the
 * countdown, the byte at 0xC4, and the hit word at 0xD0. */
typedef struct {
    u16 f00;        /* 0x00 (0xBC) */
    u8 pad02[0x2];
    u16 f04;        /* 0x04 (0xC0), the countdown */
    u8 pad06[0x2];
    u8 f08;         /* 0x08 (0xC4) */
    u8 pad09[0xB];
    u32 f14;        /* 0x14 (0xD0), hit word */
} StgTail114D5C;
PS1_LAYOUT(StgTail114D5C, 0x18);
/* Same function as st09's func_80114A18 (identical asm). FUNCTIONAL: 3 lines off (19 with the relocation lines), the order of two prologue addiu. The player is thrown aside by func_8002FEA4 and put
 * back: phase 0 stores the heading both ways, the step toward the player /32; phase 1 flies the record up and across, phase 2 spawns a kind 7 effect. */
#ifdef NON_MATCHING
extern StgPos D_801224C4;
extern StgPos32 D_801224CC;
extern s32 D_800B51CC[];
void func_8011085C(StgRec *rec) {
    StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
    SVECTOR *plpos;
    StgFx *mypos;
    u16 rot;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 t;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        D_801224C4 = pl->pos;
        D_801224CC = *(StgPos32 *)D_800B51CC; /* PS1-layout: Player_work + 0x1C */
        plpos = (SVECTOR *)&pl->pos;
        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: the position */
        rot = pl->rot.y;
        rec->f54 = 0;
        rec->f58 = 0xC00;
        D_800B5206[0] = func_80031198(plpos, (SVECTOR *)mypos);
        if (rec->f0E & 0x40) {
            func_8002FEA4((u8 *)pl, 0, 0, 0x800);
        } else {
            func_8002FEA4((u8 *)pl, 0, 0, -0x800);
        }
        rec->f56 = func_80031198((SVECTOR *)mypos, plpos);
        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
        rec->f48 = (pl->pos.z - rec->pos.z) / 32;
        pl->pos = D_801224C4;
        pl->fix = D_801224CC;
        pl->rot.y = rot;
        tail->f04 = 0x15;
        tail->f08 = 0;
        tail->f00 = (tail->f00 & 0xFFEF) | 0x40;
    case 1:
        t = tail->f04 - 1;
        tail->f04 = t;
        rec->f46 = (0x10 - t) * 2;
        rec->pos.x += rec->f44;
        rec->pos.y += rec->f46;
        rec->pos.z += rec->f48;
        rec->f1C = (u32)(s32)rec->pos.x << 16;
        rec->f20 = (u32)(s32)rec->pos.y << 16;
        rec->f24 = (u32)(s32)rec->pos.z << 16;
        if ((func_8004B414((u8 *)rec) & 0x3F00) == 0 && (tail->f14 & 0x02000000) == 0) {
            break;
        }
        rec->state = 2;
    case 2:
        mypos = (StgFx *)func_80031618();
        if (mypos != NULL) {
            mypos->kind = 7;
            mypos->f2 = 0x80;
            mypos->f3 = 0;
            func_8002FEA4((u8 *)rec, 0x1000, 0, 0);
            mypos->f38 = rec->pos;
        }
        rec->f00 &= 0xFD;
        rec->f0E |= 1;
        tail->f00 = (tail->f00 | 1) & 0xFFA1;
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text_8010A9C8", func_8011085C);
#endif
/* The same function as st09's func_80114D5C (identical asm: tools/families.py). */
/* Updates the actor's vertical position and countdown using the linked record's
 * heading on entry. On timeout or contact, tries to spawn a kind 7 effect
 * and updates the actor and tail flags. */
void func_80110BA0(StgRec *rec) {
    StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
    s32 t;
    StgFx *fx;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->f48 = 0;
        rec->f54 = 0;
        rec->f56 = PS1_P(StgRec, rec->fF0)->f56;
        rec->f58 = 0xC00;
        tail->f04 = 0x20;
        tail->f08 = 0;
        tail->f00 = (tail->f00 & 0xFFEF) | 0x40;
    case 1:
        t = tail->f04 - 1;
        tail->f04 = t;
        if ((s16)t >= 0) {
            rec->f46 = (0x20 - t) * 2;
            rec->pos.y += rec->f46;
            rec->f20 = (u32)(s32)rec->pos.y << 16;
            if ((func_8004B414((u8 *)rec) & 0x3F00) == 0 && (tail->f14 & 0x02000000) == 0) {
                break;
            }
        }
        rec->state = 2;
    case 2:
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 7;
            fx->f2 = 0x80;
            fx->f3 = 0;
            fx->f38 = rec->pos;
        }
        rec->f00 &= 0xFD;
        rec->f0E |= 1;
        tail->f00 = (tail->f00 | 1) & 0xFFA1;
        break;
    }
}

/* The part of the record from 0xBC on that func_80114EE0 works on: a flag halfword, the phase timer, the scale vector at 0xF4. */
typedef struct {
    u16 flags;      /* 0x00 (record 0xBC) */
    u8 pad2[0x2];
    u16 timer;      /* 0x04 (record 0xC0) */
    u8 pad6[0x2];
    u8 f08;         /* 0x08 (record 0xC4) */
    u8 pad9[0x2F];
    VECTOR scale;   /* 0x38 (record 0xF4) */
} Stg114Scale;
PS1_LAYOUT(Stg114Scale, 0x48);
/* The same function as st09's func_80114EE0 (identical asm: tools/families.py). */
/* Applies a timed vertical scale to the actor's matrix through ScaleMatrix.
 * Restores the unit Y scale and sets mask 0x01 of the tail flags at the end. */
void func_80110D24(StgRec *rec) {
    Stg114Scale *p = (Stg114Scale *)((u8 *)rec + 0xBC); /* PS1-layout */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        p->timer = 0xA;
        p->f08 = 0;
        p->scale.vx = 0x1000;
        p->scale.vy = 0x1000;
        p->scale.vz = 0x1000;
        /* fall through */
    case 1:
        if ((s16)--p->timer >= 0) {
            p->scale.vy += 0x199;
            break;
        }
        rec->state = 2;
        p->timer = 0x1E;
        p->scale.vy = 0x2000;
        /* fall through */
    case 2:
        if ((s16)--p->timer >= 0) {
            break;
        }
        rec->state = 3;
        p->timer = 0xF;
        /* fall through */
    case 3:
        if ((s16)--p->timer < 0) {
            p->scale.vy = 0x1000;
            p->flags |= 1;
        } else {
            p->scale.vy -= 0x111;
        }
        break;
    }
    ScaleMatrix((MATRIX *)((u8 *)rec + 0x8C), &p->scale); /* PS1-layout */
}

/* The block at 0xBC of the record (PS1-layout: offsets from 0xBC in the comments): flag halfword, state timer, effect counter, hit word, parent. */
typedef struct {
    u16 f00;        /* 0x00 (StgRec fBC) */
    u8 pad02[0x2];
    s16 f04;        /* 0x04 (fC0), the state timer */
    u16 f06;        /* 0x06 (fC2), the effect counter */
    u8 f08;         /* 0x08 (fC4) */
    u8 pad09[0xB];
    u32 f14;        /* 0x14 (fD0), hit word */
    u8 pad18[0x1C];
    u32 f34;        /* 0x34 (fF0), address of the parent StgRec */
} StgBlkBC;
PS1_LAYOUT(StgBlkBC, 0x38);
void func_800398E0(s32 arg0);
s32 func_80031E60(VECTOR *a, s32 base1, s32 w1, VECTOR *b, s32 base2, s32 w2);
/* The same function as st09's func_80115014 (identical asm: tools/families.py). */
/* Moves the actor relative to the player and its parent's indexed position.
 * Uses the movement and collision helpers, updates the state and flags,
 * and requests sounds and kind 9 effects during the sequence. */
void func_80110E58(StgRec *rec) {
    StgBlkBC *blk = (StgBlkBC *)((u8 *)rec + 0xBC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgPos savePos;
    StgPos saveRot;
    StgPos32 saveFix;
    u16 t; /* matching form: an s32 local changes the timer's unsigned halfword reads and the decrement/store scheduling (19 listing lines) */
    s32 turn;
    s32 hitMask;
    StgFx *fx;

    if (rec->fD0 & 0x02000000) {
        blk->f08 = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->f54 = 0;
        rec->f56 = PS1_P(StgRec, blk->f34)->f56;
        rec->f58 = 0xC00;
        rec->f0E |= 0x10;
        blk->f04 = 0xA;
        blk->f06 = 0;
        blk->f00 = (blk->f00 & 0xFFEF) | 0x48;
        func_8001A050(0xC5, &rec->pos);
    case 1:
        t = blk->f04 - 1;
        blk->f04 = t;
        if ((s16)t < 0) {
            rec->state = 2;
            rec->f44 = 0x100;
            blk->f08 = 0x20;
            blk->f04 = 0x14;
        } else {
            /* matching: one call per arm (a ternary operand merges the tests of this case and case 8) */
            if (t & 1) {
                func_8002FEA4((u8 *)rec, 0x40, 0, 0);
            } else {
                func_8002FEA4((u8 *)rec, -0x40, 0, 0);
            }
            break;
        }
    case 2:
        t = blk->f04 - 1;
        blk->f04 = t;
        if ((s16)t >= 0) {
            /* matching: the halfword is read unsigned (lhu), then halved with its sign */
            s32 h = (s32)((u32)(u16)rec->f44 << 16) >> 17;
            rec->f44 = h;
            func_8002FEA4((u8 *)rec, (h + 8) * 0x10, 0xA0, 0);
            break;
        }
        rec->state = 3;
        rec->f46 = 0xC;
        rec->f4E = 4;
        rec->f44 = 0x30;
        rec->f4C = 0x10;
        blk->f04 = 8;
    case 3:
        if (blk->f04 != 0) {
            rec->f44 = rec->f44 + rec->f4C;
            blk->f04 = blk->f04 - 1;
        }
        func_8002FEA4((u8 *)rec, rec->f44 * 0x10, 0, 0);
        if ((func_8004B414((u8 *)rec) & 0x3F00) || (blk->f14 & 0x02000000)) {
            if (blk->f04 == 0) {
                rec->state = 5;
                rec->f0E |= 4;
                func_800398E0(0xA);
                func_8001A050(0xC6, &rec->pos);
            }
        }
        if (func_80031E60((VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800, (VECTOR *)&((StgMove *)rec)->fix, rec->f56, 0x400) != 0) {
            rec->state = 4;
        }
        break;
    case 4:
        func_8002FEA4((u8 *)rec, (rec->f44 + 8) * 0x10, 0, 0);
        hitMask = func_8004B414((u8 *)rec);
        rec->f44 = (s32)((u32)(u16)rec->f44 << 16) >> 17; /* matching: unsigned read (lhu) of f44, halved with its sign; stored after the call */
        if (hitMask & 0x3F00) {
            rec->state = 5;
            rec->f0E |= 4;
            func_800398E0(0xA);
            func_8001A050(0xC6, &rec->pos);
        }
        if (rec->f44 == 0) {
            rec->state = 5;
            rec->f0E |= 4;
        }
        break;
    case 5:
        if (!(rec->f0E & 8)) {
            break;
        }
        turn = func_80031BEC(&PS1_P(StgRec, blk->f34)->f180[rec->f0D], (SVECTOR *)&rec->pos, rec->f56, 0x20);
        rec->f56 = (rec->f56 + turn) & 0xFFF;
        if ((s16)turn != 0) {
            break;
        }
        rec->state = 6;
        savePos = rec->pos;
        saveFix = ((StgMove *)rec)->fix;
        saveRot = ((StgMove *)rec)->rot;
        ((StgMove *)rec)->rot = ((StgMove *)PS1_P(StgRec, blk->f34))->rot;
        rec->pos = *(StgPos *)&PS1_P(StgRec, blk->f34)->f180[rec->f0D];
        ((StgMove *)rec)->fix.x = (s32)((u32)rec->pos.x << 16);
        ((StgMove *)rec)->fix.y = (s32)((u32)rec->pos.y << 16);
        ((StgMove *)rec)->fix.z = (s32)((u32)rec->pos.z << 16);
        func_8002FEA4((u8 *)rec, 0x400, 0, 0);
        rec->f44 = (rec->pos.x - savePos.x) / 32;
        rec->f46 = (rec->pos.y - savePos.y) / 32;
        rec->f48 = (rec->pos.z - savePos.z) / 32;
        rec->pos = savePos;
        ((StgMove *)rec)->fix = saveFix;
        ((StgMove *)rec)->rot = saveRot;
        blk->f04 = 0x20;
    case 6:
        t = blk->f04 - 1;
        blk->f04 = t;
        if ((s16)t >= 0) {
            goto move_step; /* the same step as case 7's: one shared block in the original */
        }
        rec->state = 7;
        rec->f44 = (PS1_P(StgRec, blk->f34)->f180[rec->f0D].vx - rec->pos.x) / 16;
        rec->f46 = (PS1_P(StgRec, blk->f34)->f180[rec->f0D].vy - rec->pos.y) / 16;
        rec->f48 = (PS1_P(StgRec, blk->f34)->f180[rec->f0D].vz - rec->pos.z) / 16;
        blk->f04 = 0x10;
    case 7:
        t = blk->f04 - 1;
        blk->f04 = t;
        if ((s16)t >= 0) {
move_step:
            rec->pos.x = rec->pos.x + rec->f44;
            rec->pos.y = rec->pos.y + rec->f46;
            rec->pos.z = rec->pos.z + rec->f48;
            ((StgMove *)rec)->fix.x = (s32)((u32)rec->pos.x << 16);
            ((StgMove *)rec)->fix.y = (s32)((u32)rec->pos.y << 16);
            ((StgMove *)rec)->fix.z = (s32)((u32)rec->pos.z << 16);
            break;
        }
        rec->state = 8;
        blk->f04 = 4;
        func_8001A050(0xC7, &rec->pos);
    case 8:
        t = blk->f04 - 1;
        blk->f04 = t;
        if ((s16)t < 0) {
            blk->f00 = (blk->f00 | 0x11) & 0xFFB7;
            rec->f0E = (rec->f0E | 2) & 0xE7;
        } else {
            /* matching: one call per arm (a ternary operand merges the tests of this case and case 8) */
            if (t & 1) {
                func_8002FEA4((u8 *)rec, 0x40, 0, 0);
            } else {
                func_8002FEA4((u8 *)rec, -0x40, 0, 0);
            }
        }
        break;
    }
    if (rec->state < 5) {
        if (!(blk->f06++ & 1)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                savePos = rec->pos;
                saveFix = ((StgMove *)rec)->fix;
                func_8002FEA4((u8 *)rec, -0x300, 0, 0);
                fx->kind = 9;
                fx->f2 = 0xF;
                fx->f3 = 0;
                fx->f1C = rec->pos.x;
                fx->f1E = rec->pos.y;
                fx->f20 = rec->pos.z;
                rec->pos = savePos;
                ((StgMove *)rec)->fix = saveFix;
            }
        }
    }
}

/* The same function as st09's func_801157F0 (identical asm: tools/families.py). */
/* Reads the actor's hit word and applies damage when its flags allow it.
 * Updates health, colour and the defeat state, and selects a hit sound.
 * Returns 1. */
s32 func_80111634(StgRec *rec) {
    s32 v = rec->fD0;
    s32 dmg = v & 0x00FFFFFF;

    if (dmg != 0) {
        if (v & 0x38000000) {
            /* `rec->f6E` is read 2 times: cached in a local it gives 5 differing lines (formlint) */
            rec->f6E = rec->f6E - dmg;
            if (rec->f6E <= 0) {
                rec->f09 = 1;
                STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                func_8001A050(0xA2, &rec->pos);
            } else {
                func_8001A050(0xA0, &rec->pos);
            }
            rec->fB4 = 0x00FFFFFF;
        } else {
            func_8001A050(0xA3, &rec->pos);
        }
    }
    return 1;
}

extern u32 D_8011C88C[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C88C holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801116DC(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011C88C[obj->f08])(obj);
}
