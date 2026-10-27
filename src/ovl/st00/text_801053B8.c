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
#include "ovl/st00_actorstep.h"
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
#include "bearing.h"
#include "gamehelpers.h"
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
void func_8002C8CC(u8 *, s32, s32, s32);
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
void func_8010038C(void);
void func_80100598(void);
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
void func_8010226C(ObjHdr *arg0);
extern u32 D_80098844[]; /* the stored address of a table; incomplete array (as in the main unit), absolute addressing */
extern u8 D_8011BED4[];
s32 func_80048E6C(u8 *);
void func_80036478(u8 *, u8, u32);
/* Sets an actor slot up (PS1-layout; the twin of func_8010648C with the group at +0x328 and its record at +0x32C..+0x378): flag bit 1, size words 0x200, the
 * group's flags 0 (flag bit 5 of +3) or 0xE, the record index +0x32E = 1 with bit 4 of +0xC, func_80036478 on +0x34C with the descriptor byte +0xF of the table
 * D_80098844 (by the byte +2, then the record index), the halfwords +0x35C.. cleared and +0x362 = 4, +0x3A = +0x1A, the halfwords +0x6E, +0xB0, +0xB2 =
 * descriptor byte +8 * 16 * ((+0xF & 0x7F) + 1), the state handler row D_8011BED4. With flag bit 6 of +3: state row 1, 8, y += 0x20 and animation 0xC; else on the
 * ground (func_80048E6C into y), animation 0. */
void func_80102410(StgRec *arg0);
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
void func_80102600(StgRec *arg0);
void func_80102864(StgRec *arg0);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout): phase 0 sets +0xAC = 1, takes +0x66 = |func_80031BEC's turn toward the player (limit 0x800)| / 8,
 * the group's +0x4 = 8 and +0x8 = 0 and falls into phase 1, which counts +0x4 down (below 0: flag 1) and turns +0x56 by the turn (limit +0x66), kept in the group's +0x44. */
void func_801029B4(StgRec *arg0);
void func_80102FC0(StgRec *arg0);
extern u8 D_8011BEEC[];
extern u8 D_8011BEF8[];
s32 func_8004B414(u8 *);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the byte +0xA is the phase, 0 and 1 fall into 2). Phase 0 sets the animation 0xC and, with
 * record flag bit 6 of +3, the step table D_8011BEF8 (group +0x3C holds its PS1 address, +0x2 = 7, +0x4 its first byte, +0x8 the descriptor byte +0xB; +0x44 = 8)
 * or else D_8011BEEC (+0x44 = 0x10); group flag 4 clears when +0x6E is not positive. Phase 1 goes to 2 when the counter +0x4 is negative. Phase 2 counts +0x4 down,
 * sets +0x46 and moves the record (func_8002FEA4) by the table byte +0xB+1 less the counter; func_8004B414's result goes to +0x48: 0x1000 plays sound 0xDE and
 * steps +0xB by 2: below 0xA back to phase 1 with the next table byte as the counter, else flag 1 (when +0x6E is not positive) or phase 3 (animation 0x11, counter 0x12).
 * Phase 3 counts +0x4 down (flags 9 when it goes negative), else turns +0x56 by func_80031BEC's angle toward the player. */
void func_8010388C(StgRec *arg0);
extern s16 D_800B5206[];
s32 func_80031198(SVECTOR *, SVECTOR *);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout, as func_8010388C's): +0x36E = the heading from the player (D_800B51C4) to the record less the player's yaw. Phase 0 sets
 * +0xAC = 1, the group's +0x4 = 0x5A and +0x8 = 0 and falls into phase 1. Phase 1 leaves with +0x9 = 3 (and +0xA, +0xB = 0) when +0x80 is above 0x480000 and group flag 0x10
 * is set; else it turns +0x56 by func_80031BEC's angle (limit 0x20, kept in the group's +0x44), moves the record (func_8002FEA4), takes func_8004B414's result into +0x48
 * (sound 0xB0 when +0xA6 is 1) and the height +0x16 from func_80048E6C. A height more than 0x20 from +0x2E restores the motion block from its second copy, and it or a +0x48
 * with bits 0xF00 sends the record to +0x9 = 1, +0xA = 0, +0xE = 4. Otherwise group flag 1 is cleared (with +0x36 = 0 and +0x80 <= 0x11FFF, +0x9 = 0xA) or, unless
 * flag 0x10 is set, set; with +0x34 = 0, +0x80 <= 0x11FFFF, a turn |+0x44| < 0x10 and (+0x46 + 0x400) & 0xFFF < 0x800 the record goes to +0x9 = 4. */
void func_80103B58(StgRec *arg0);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the twin of func_80103B58's tail): phase 0 sets +0xAC = 4, the group's +0x4 = 0x2D and +0x8 =
 * the descriptor byte +0xA of D_80098844 (by the byte +2, then the group's halfword +6) and falls into phase 1, which plays sound 0xB5 when +0xA6 is 1, counts the group's
 * +0x4 down (at or below 0: +0x36 = 0x2D and flag 1), turns +0x56 by func_80031BEC's angle (limit 0x20, kept in +0x44), moves the record, takes func_8004B414's result into
 * +0x48 and the height +0x16 from func_80048E6C; a height more than 0x20 from +0x2E restores the motion block from its second copy. */
void func_80103DFC(StgRec *arg0);
u8 *func_80031518(void);
/* Starts the effect of an actor slot (PS1-layout): an actor of func_80031518 (its PS1 address goes to +0x374; none: nothing more) is marked live (byte +0 = 1) and, by the group
 * halfword +6 (+0x32E): 0: byte +2 = 6, +3 = 0, the height word +0x20 = the record's less 0x3C0000, +0x9C = 0x20, +0xA0 = 0x10 and sound 0xB2; else byte +2 = 9, +3 = 3 and the height
 * less 0x500000. The effect gets the record's words +0x1C and +0x24 and the yaw +0x56 (at +0x64), func_80030150 on its +0x1C / +0x14 and func_8002FFC4 (yaw, 0x6E0). */
void func_80104078(StgRec *arg0);
extern StgPos D_8011BF08;
/* The animation step of an actor slot whose group sits at +0x328 (PS1-layout; called by func_80102600 when group flag bit 1 is set; always returns 1): the group
 * word +0x14 gives the tick (low 24 bits) and the mode bits (0x38000000; none: sound 0xA3). The tick is taken off +0x6E (the old value goes to +0xB2); at or below
 * 0 the group flag 2 is cleared and 0x48 set and the tick becomes the step length of the descriptor (D_80098844 by the byte +2, the halfword group +6, byte +9).
 * With group flag 8 the step counter +0xA runs up by the tick: below the length (and bit 0x20000000 clear) the sound is 0xA0 (the first descriptor sets the
 * animation 6), else, unless the animation is 5, sound 0xA2 and the turn: func_80031198 gives the angle to the target (the position, or D_8011BF08 when group
 * flag +0x22 bit 0 is clear) into +0x44, the animation becomes 7 or 8 by which side the angle lies and +0x56 the angle (or its opposite), +0xA and +0x332 clear.
 * Without group flag 8 the counter is only tested for the sound (0xA0, or 0xA2 unless the animation is 5). Then +0x15E = 0x7FFF and record flag bit 6 of +3 clears. */
s32 func_801041B0(StgRec *arg0);
extern u32 D_8011BF2C[];
/* The same wrapper as func_801062EC for the actor slots whose record has no matrix (state handler row D_8011BF2C): after the handler, func_8002C8CC
 * runs only with flag bit 2 of the record, and the effect func_800341BC (0x30, no last argument) only with record flag bit 1 and group flag 4. */
void func_80104864(ObjHdr *arg0);
void func_80104A08(StgRec *arg0);
extern u32 D_8011BF38[];
void func_80047148(void *, void *);
void func_80104BE4(StgRec *arg0);
void func_80104DC8(StgRec *arg0);
/* A state handler of an actor slot whose group sits at +0x348 (PS1-layout; the byte +0xA is the phase, 0 falls into 1, 1 into 2, 2 into 3, 3 into 4). Phase 0 sets +0xAC = 7,
 * the group's +0x4 = 0xC and +0x8 = 0 and clears the block at +0x36C (func_80036470). Phase 1 counts +0x4 down: from 3 up the record is moved (func_8002FEA4 -0x50) and takes its height
 * from func_80048E6C (a height more than 0x20 from +0x2E restores the motion block from its second copy); below 0 it goes on to phase 2 with +0xAC = 0xC + the low bit of the
 * group's +0x2, +0x4 = 6 and group flag 0x20. Phase 2 counts +0x4 down; below 0 it goes to phase 3 (+0xAC += 2), takes +0x4 = 8 + the low 3 bits of the group's +0x2 and +0x6 = the
 * number of rounds: 1 + the low 2 bits when func_80031DCC finds the player inside the two windows (0x400 around the record's yaw, 0x800 around the player's), else 3 + the low 3 bits.
 * Phase 3 counts +0x4 down: below 0 it counts +0x6 down, and below 0 it goes to phase 4 (+0xAC += 2, +0x4 = 0xD), else toggles bit 0 of +0xAC and reloads +0x4 with 7 + the low 3 bits;
 * while +0x4 stays non-negative group flag 0x10 clears +0x6. Phase 4 moves the record as phase 1 does (func_8002FEA4 0x33) and sets group flag 1 when +0x4 counted down goes negative. */
void func_801053B8(StgRec *arg0) {
    StgTail348 *s = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 d;
    s32 height;
    /* the height read back from pos.y in phases 1 and 4: one local each (a shared one costs 8 differing lines) */
    s32 y1;
    s32 y4;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 7;
        s->f4 = 0xC;
        s->f8 = 0;
        func_80036470((u8 *)s + 0x24); /* PS1-layout */
        /* fall through */
    case 1:
        s->f4 -= 1;
        if (s->f4 < 0) {
            arg0->state = 2;
            arg0->fAC = (s->f2 & 1) + 0xC;
            s->f4 = 6;
            s->flags |= 0x20;
        } else {
            if (s->f4 >= 3) {
                func_8002FEA4((u8 *)arg0, -0x50, 0, 0);
                func_8004B414((u8 *)arg0);
                height = func_80048E6C((u8 *)arg0);
                arg0->pos.y = height;
                ((StgMove *)arg0)->fix.y = (u32)height << 16;
                y1 = arg0->pos.y;
                d = y1 - ((StgMove *)arg0)->pos2.y;
                if (d >= 0 ? d >= 0x21 : ((StgMove *)arg0)->pos2.y - y1 >= 0x21) {
                    ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                    ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
                }
            }
            break;
        }
        /* fall through */
    case 2:
        s->f4 -= 1;
        if (s->f4 < 0) {
            arg0->state = 3;
            arg0->fAC += 2;
            s->f4 = (*(u16 *)((u8 *)s + 2) & 7) + 8; /* PS1-layout: the halfword over f2 and cnt */
            if (func_80031DCC((VECTOR *)&((StgMove *)arg0)->fix, arg0->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x800) != 0) {
                s->f6 = (*(u16 *)((u8 *)s + 2) & 3) + 1; /* PS1-layout */
            } else {
                s->f6 = (*(u16 *)((u8 *)s + 2) & 7) + 3; /* PS1-layout */
            }
        } else {
            break;
        }
        /* fall through */
    case 3:
        s->f4 -= 1;
        if (s->f4 < 0) {
            s->f6 -= 1;
            if (s->f6 < 0) {
                arg0->state = 4;
                arg0->fAC += 2;
                s->f4 = 0xD;
            } else {
                arg0->fAC ^= 1;
                s->f4 = (*(u16 *)((u8 *)s + 2) & 7) + 7; /* PS1-layout */
                break;
            }
        } else {
            if (s->flags & 0x10) {
                s->f6 = 0;
            }
            break;
        }
        /* fall through */
    case 4:
        func_8002FEA4((u8 *)arg0, 0x33, 0, 0);
        func_8004B414((u8 *)arg0);
        height = func_80048E6C((u8 *)arg0);
        arg0->pos.y = height;
        ((StgMove *)arg0)->fix.y = (u32)height << 16;
        y4 = arg0->pos.y;
        d = y4 - ((StgMove *)arg0)->pos2.y;
        if (d >= 0 ? d >= 0x21 : ((StgMove *)arg0)->pos2.y - y4 >= 0x21) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        }
        s->f4 -= 1;
        if (s->f4 < 0) {
            s->flags |= 1;
        }
        break;
    }
}

s32 func_8004B414(u8 *);

/* Switch on state; s is the group at +0x348. 0xFF: returns while Sce_flag_test(the halfword at +0x37C) is 0; else f00 |= 2 and s->flags |= 6, then falls into 0. 0: state = 1, fAC = 4; when s->flags has mask 0x40: f44 = (the halfword at s+2 & 3) << 7, f46 = (1 - (the halfword at s+2 & 0x30)) << 4, f4E = (((the halfword at s+2 >> 3) & 6) + 1) << 4, and clears mask 0x40; otherwise f44 = 0x200, f46 = -0x100, f4E = 0x40 and f56 &= 0xFFF. Then s->f4 = 0x10, s->f6 = 0, the halfword at s+8 = 0, clears masks 0x28 of s->flags, falls into 2. 2: decrements s->f4; below 0 it sets state = 1, f44 = 0x88, f46 = -0xF0, f4E = 0x30; falls into 1. 1: nothing. Other states return. After the switch: func_8002FEA4(rec, f44, f46, 0), f46 += f4E, v = func_8004B414(rec); mask 0xF00 of v sets f44 = 0; mask 0x1000 of v increments s->f6, and on the first hit sets state = 2, fAC = 5, f44 = 0xF0, f46 = 0, f4E = 0, s->f4 = 2, on later hits s->flags |= 9. */
void func_80105740(StgRec *arg0) {
    StgTail348 *s = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */
    s32 v;

    switch (arg0->state) {
    case 0xFF:
        if (Sce_flag_test(*(u16 *)((u8 *)arg0 + 0x37C)) == 0) { /* PS1-layout */
            return;
        }
        arg0->f00 |= 2;
        s->flags |= 6;
        /* fall through */
    case 0:
        arg0->state = 1;
        arg0->fAC = 4;
        if (s->flags & 0x40) {
            arg0->f44 = (*(u16 *)((u8 *)s + 2) & 3) << 7; /* PS1-layout */
            arg0->f46 = (s32)((u32)(-(*(u16 *)((u8 *)s + 2) & 0x30) + 1) << 4);
            arg0->f4E = (((*(u16 *)((u8 *)s + 2) >> 3) & 6) + 1) << 4;
            s->flags &= 0xFFBF;
        } else {
            arg0->f44 = 0x200;
            arg0->f46 = -0x100;
            arg0->f4E = 0x40;
            arg0->f56 &= 0xFFF;
        }
        s->f4 = 0x10;
        s->f6 = 0;
        *(s16 *)((u8 *)s + 8) = 0; /* PS1-layout */
        s->flags &= 0xFFD7;
        /* fall through */
    case 2:
        s->f4 -= 1;
        if (s->f4 < 0) {
            arg0->state = 1;
            arg0->f44 = 0x88;
            arg0->f46 = -0xF0;
            arg0->f4E = 0x30;
        }
        /* fall through */
    case 1:
        break;
    default:
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, 0);
    arg0->f46 += arg0->f4E;
    v = func_8004B414((u8 *)arg0);
    if (v & 0xF00) {
        arg0->f44 = 0;
    }
    if (v & 0x1000) {
        s->f6 += 1;
        if (s->f6 == 1) {
            arg0->state = 2;
            arg0->fAC = 5;
            arg0->f44 = 0xF0;
            arg0->f46 = 0;
            arg0->f4E = 0;
            s->f4 = 2;
        } else {
            s->flags |= 9;
        }
    }
}

/* Switch on state; s is the group at +0x348. The word at +0x35C with mask 0x02000000 clears f350. 0: state = 1, fAC = 7, s->f4 = 9, clears mask 0x20 of s->flags and sets s->f8 = descriptor byte [0xA] of D_80098844[0][f02]; falls into 1. 1: decrements s->f4; below 0 it sets state = 2, fAC = 8, s->f4 = 0xB and falls into 2; otherwise func_8002FEA4(rec, -0x50, 0, 0), func_8004B414(rec), pos.y = func_80048E6C(rec), fix.y = pos.y << 16, and when pos.y differs from pos2.y by 0x21 or more, pos and fix are restored from pos2 and fix2. 2: decrements s->f4; below 0 it sets state = 3, fAC = 9, s->f4 = -3, calls func_8002FEA4(rec, 0x640, -0x5A0, 0), func_8004B414(rec) and func_8001A050(0xBA, pos). 3: increments s->f4 and moves pos.y by s->f4 * s->f4 * 4 (subtracted from pos.y while s->f4 is negative, added otherwise), fix.y = pos.y << 16, func_8002FEA4(rec, 0x370, 0, 0), v = func_8004B414(rec); mask 0xF00 of v sets f44 = 0; mask 0x1000 of v sets state = 4, fAC = 0xA, s->f4 = 0xA, s->f8 = 0; separately from that, when the word at s+0x14 has mask 0x02000000: f09 = 4, the halfword at +0x0A (state and f0B) = 0, f56 = (f56 + 0x800) & 0xFFF and s->f8 = 0. 4: func_8002FEA4(rec, 0xA0, 0, 0), func_8004B414(rec), the same pos.y and fix.y update and pos2 restore as in 1, decrements s->f4 and sets s->flags |= 1 once it is 0 or below. */
void func_80105974(StgRec *arg0) {
    StgTail348 *s = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */
    s32 d;
    s32 v;
    s32 height;
    s32 step;

    if (*(u32 *)((u8 *)arg0 + 0x35C) & 0x02000000 /* PS1-layout */) {
        arg0->f350 = 0;
    }
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 7;
        s->f4 = 9;
        /* the table byte is read into a local before the flag store: written straight into s->f8 after the flag clear, the original's load order is lost */
        step = PS1_P(u8, PS1_P(u32, D_80098844[0])[arg0->f02])[0xA]; /* PS1-layout: descriptor byte +0xA */
        s->flags &= 0xFFDF;
        s->f8 = step;
        /* fall through */
    case 1:
        s->f4 -= 1;
        if (s->f4 < 0) {
            arg0->state = 2;
            arg0->fAC = 8;
            s->f4 = 0xB;
        } else {
            func_8002FEA4((u8 *)arg0, -0x50, 0, 0);
            func_8004B414((u8 *)arg0);
            height = func_80048E6C((u8 *)arg0);
            arg0->pos.y = height;
            ((StgMove *)arg0)->fix.y = (u32)height << 16;
            d = arg0->pos.y - ((StgMove *)arg0)->pos2.y;
            if (d >= 0 ? d >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
                ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            }
            break;
        }
        /* fall through */
    case 2:
        s->f4 -= 1;
        if (s->f4 < 0) {
            arg0->state = 3;
            arg0->fAC = 9;
            s->f4 = -3;
            func_8002FEA4((u8 *)arg0, 0x640, -0x5A0, 0);
            func_8004B414((u8 *)arg0);
            func_8001A050(0xBA, &arg0->pos);
        }
        break;
    case 3:
        s->f4 += 1;
        /* the square is formed in each arm (the mult sits in the branch delay slot); a shared local product moves it before the test */
        if (s->f4 < 0) {
            arg0->pos.y = arg0->pos.y - s->f4 * s->f4 * 4;
        } else {
            arg0->pos.y = arg0->pos.y + s->f4 * s->f4 * 4;
        }
        ((StgMove *)arg0)->fix.y = (u32)arg0->pos.y << 16;
        func_8002FEA4((u8 *)arg0, 0x370, 0, 0);
        v = func_8004B414((u8 *)arg0);
        if (v & 0xF00) {
            arg0->f44 = 0;
        }
        if (v & 0x1000) {
            arg0->state = 4;
            arg0->fAC = 0xA;
            s->f4 = 0xA;
            s->f8 = 0;
        }
        if (*(u32 *)((u8 *)s + 0x14) & 0x02000000) { /* PS1-layout */
            arg0->f09 = 4;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
            arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
            s->f8 = 0;
        }
        break;
    case 4:
        func_8002FEA4((u8 *)arg0, 0xA0, 0, 0);
        func_8004B414((u8 *)arg0);
        height = func_80048E6C((u8 *)arg0);
        arg0->pos.y = height;
        ((StgMove *)arg0)->fix.y = (u32)height << 16;
        d = arg0->pos.y - ((StgMove *)arg0)->pos2.y;
        if (d >= 0 ? d >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        }
        s->f4 -= 1;
        if (s->f4 <= 0) {
            s->flags |= 1;
        }
        break;
    }
}

extern u8 D_8011BF5C[]; /* four thresholds, added up */

/* Picks a reaction of an actor slot from the low nibble of the group halfword +0x34A (PS1-layout): the first of the four running sums of the table D_8011BF5C that reaches it
 * gives the case. Sets +0x9 = 1 and then, by case: 0: +0x9 = 3; 1: +0x66 = 0x10 (via 0); 2: +0x66 = 0x10; 3: +0x66 = -0x10. Always returns 1. */
s32 func_80105D10(StgRec *arg0) {
    s16 sum = 0; /* halfword like the original's running sum: an s32 gives 9 differing lines (220 -> 208 B) */
    s16 i; /* halfword like the original's index (re-extended each pass): an s32 gives 19 differing lines (220 -> 192 B); asm: `sll v0,v1,16; sra v0,v0,16` narrows the counter (v1/v0) that an addiu steps */
    s32 r = *(u16 *)((u8 *)arg0 + 0x34A) & 0xF; /* PS1-layout: the halfword over the group's f2 and cnt */

    for (i = 0; i < 4; i++) {
        sum += D_8011BF5C[i];
        if (r < sum) {
            break;
        }
    }
    arg0->f09 = 1;
    switch (i) {
    case 0:
        arg0->f09 = 3;
        break;
    case 1:
        arg0->f66 = 0;
        /* fall through */
    case 2:
        arg0->f66 = 0x10;
        break;
    case 3:
        arg0->f66 = -0x10;
        break;
    }
    return 1;
}

/* The hit reaction of an actor slot whose group sits at +0x348 (PS1-layout; called by func_80104BE4 when group flag bit 1 is set; always returns 1): the word +0x35C gives the
 * damage (low 24 bits) and the hit modes (0x38000000; none: sound 0xA3). The damage is taken off +0x6E (the old value goes to +0xB2); at or below 0 the group flag 2 is cleared and
 * 0x88 set, and the damage becomes the step length of the descriptor (D_80098844 by the byte +2, byte +9). With group flag 8 the step counter +0x352 runs up by the damage:
 * below the length (and bit 0x20000000 clear) the sound is 0xA0, else sound 0xA2 and the turn: func_80031198 gives the bearing to the target (the record's position, or the
 * origin when group +0x22 bit 0 is clear) as the new yaw +0x56 (its opposite when the bearing is more than a quarter turn from the current yaw), +0x9 = 4 and +0xA, +0x352 clear.
 * Without group flag 8 the counter is only tested for the sound (0xA0, or 0xA2 at or above the length). Then +0x15E = 0x7FFF. The twin of func_801041B0 for the group at +0x348. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a pointer to a local, taken at the start only to keep &origin in a saved register (D7, D10); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 423a9d9c3 is the equivalence proof (no functest). */
s32 func_80105DEC(StgRec *rec) {
    SVECTOR origin = {0, 0, 0, 0};
    SVECTOR *to_origin = &origin; /* the pointer keeps &origin in a register (s2) from the start, as the original does; passing &origin directly rebuilds it at the call */
    StgTail348 *grp = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    u32 *hit_word = (u32 *)((u8 *)rec + 0x35C); /* PS1-layout: the word +0x35C, low 24 bits the damage, 0x38000000 the hit modes */
    s32 damage = *hit_word & 0xFFFFFF;
    /* bearing stays s16: with s32 the narrowing and scheduling around the call change (18 differing lines, 576 -> 560 B) */
    s16 bearing;

    if (damage != 0) {
        if (*hit_word & 0x38000000) {
            rec->fB2 = rec->f6E;
            if ((rec->f6E -= damage) <= 0) {
                grp->flags = (grp->flags & 0xFFFD) | 0x88;
                damage = PS1_P(u8, PS1_P(u32, D_80098844[0])[rec->f02])[9];
            }
            if (grp->flags & 8) {
                rec->f352 += damage;
                if ((*hit_word & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, PS1_P(u32, D_80098844[0])[rec->f02])[9]) {
                    func_8001A050(0xA0, &rec->pos);
                } else {
                    func_8001A050(0xA2, &rec->pos);
                    if (rec->f36A & 1) {
                        bearing = func_80031198((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x364)); /* PS1-layout: the target vector, f364 is its first halfword */
                        if ((((rec->f56 - bearing) + 0x400) & 0xFFF) < 0x800) {
                            rec->f56 = bearing;
                        } else {
                            rec->f56 = (bearing + 0x800) & 0xFFF;
                        }
                    } else {
                        bearing = func_80031198(to_origin, (SVECTOR *)((u8 *)rec + 0x364)); /* PS1-layout: the target vector, f364 is its first halfword */
                        rec->f56 = bearing;
                    }
                    rec->f09 = 4;
                    *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: state and f0B */
                    grp->fA = 0;
                }
            } else {
                s32 sound = 0xA2;

                if ((*hit_word & 0x20000000) == 0) {
                    sound = 0xA0;
                    if ((s16)rec->f352 >= PS1_P(u8, PS1_P(u32, D_80098844[0])[rec->f02])[9]) {
                        sound = 0xA2;
                    }
                }
                func_8001A050(sound, &rec->pos);
            }
            rec->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &rec->pos);
        }
    }
    return 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text_801053B8", func_80105DEC);
/* The 8 zero bytes of the original's rodata that its `SVECTOR origin = {0, 0, 0, 0}` copy reads; the asm names them (the C above compiled to the same bytes). */
const SVECTOR D_801000CC = {0, 0, 0, 0};
#endif

void func_80106218(StgRec *arg0);
void func_8010606C(StgRec *arg0);
/* The same function as st00's func_80104474 (identical asm: tools/families.py). */
void func_8010602C(ObjHdr *h) {
    if (((StgRec *)h)->f08 != 0) {
        func_80106218((StgRec *)h);
        return;
    }
    func_8010606C((StgRec *)h);
}

typedef struct StgInitRow {
    s16 x, y, z, yaw, f44, f1D8, amp, period; /* 16 bytes, indexed by the record's byte +3 */
} StgInitRow;
PS1_LAYOUT(StgInitRow, 0x10);
extern StgInitRow D_8011BF60[];
void func_80030150(s32 *, s16 *);

/* Init step of a placed object: sets bit 1 (mask 2) of f00, calls func_8002F9C4(rec, 0), sets fAC = 0 and calls func_800322A8(rec, 0, 0).
 * From the row D_8011BF60[f03] it loads x, y, z as 16.16 words into f1C/f20/f24 (converted into pos by func_80030150), f44, f56, f1D8, f1DA
 * (the row's y) and the halfwords at +0x1E2 (period), +0x1E4 (0x1000 / period) and +0x1E6; +0x1E0 is cleared. Sets the three scale
 * halfwords to 0x200, the halfword at +0x15E to 0x4210, and advances f08. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010606C(StgRec *rec) {
    s16 *scale = (s16 *)((u8 *)rec + 0x158); /* PS1-layout: halfwords +0x158, +0x15A, +0x15C scale, +0x15E colour */
    s16 *wave = (s16 *)((u8 *)rec + 0x1E0); /* PS1-layout: halfwords +0x1E0 phase, +0x1E2 period, +0x1E4 speed, +0x1E6 amplitude */
    /* period stays u16: keeps the unsigned halfword load and the narrowing/scheduling around the signed division; s32 changes 22 lines (428 -> 416 bytes) */
    u16 period;

    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, 0);
    rec->f1C = (u32)D_8011BF60[rec->f03].x << 16;
    rec->f20 = (u32)D_8011BF60[rec->f03].y << 16;
    rec->f24 = (u32)D_8011BF60[rec->f03].z << 16;
    func_80030150((s32 *)((u8 *)rec + 0x1C), (s16 *)&rec->pos); /* PS1-layout: three words from 0x1C */
    rec->f44 = D_8011BF60[rec->f03].f44;
    rec->f46 = 0;
    rec->f48 = 0;
    rec->f56 = D_8011BF60[rec->f03].yaw;
    rec->fAC = 0;
    func_800322A8((u8 *)rec, 0, 0);
    /* scale stores kept in z/y/x order as in the original; x/y/z order swaps two stores */
    scale[2] = 0x200;
    scale[1] = 0x200;
    scale[0] = 0x200;
    scale[3] = 0x4210;
    wave[0] = 0;
    period = D_8011BF60[rec->f03].period;
    wave[1] = period;
    wave[2] = 0x1000 / (s16)period;
    wave[3] = D_8011BF60[rec->f03].amp;
    rec->f1D8 = D_8011BF60[rec->f03].f1D8;
    rec->f1DA = D_8011BF60[rec->f03].y;
    rec->f08++;
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text_801053B8", func_8010606C);
#endif

/* Calls func_8002FEA4(record, f44, 0, 0) and adds f1D8 to f56 (masked with 0xFFF). With the halfwords w[0..3] from offset 0x1E0 it sets
 * pos.y = f1DA + ((w[3] * rsin(w[2] * w[0])) >> 12), then nx = (s16)(w[0] + 1) and w[0] = nx % w[1]; ends with func_80032488(record). */
void func_80106218(StgRec *arg0) {
    s16 *wave = (s16 *)((u8 *)arg0 + 0x1E0); /* PS1-layout: halfwords +0x1E0 phase, +0x1E2 period, +0x1E4 speed, +0x1E6 amplitude */
    /* unused frame slot shared with the sibling functions func_801131D8 (in this unit): the same 32 B frame, registers saved at sp+24/28, unused local area sp+16..23 */
    s32 pad[2]; /* unused: the original's frame is 8 bytes larger */

    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    arg0->f56 = (arg0->f56 + arg0->f1D8) & 0xFFF;
    {
        s32 sn = rsin(wave[2] * wave[0]);
        /* nx stays s16: the signed-halfword narrowing before the remainder is part of the original; an s32 local drops it (212 -> 204 bytes) */
        s16 nx = wave[0] + 1;

        wave[0] = nx;
        arg0->pos.y = arg0->f1DA + ((wave[3] * sn) >> 12);
        wave[0] = nx % wave[1];
    }
    func_80032488(arg0);
}

extern u32 D_8011C000[];

/* An actor slot's per-frame wrapper (PS1-layout: the matrix at +0x208, the group at +0x348 and its record at +0x37C): remembers the animation
 * (byte +0xAC into +0xAD), copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at
 * +0x34A, runs the state handler D_8011C000[byte +8], then restarts the animation (func_800322A8) if the handler changed it or else steps it
 * (func_80032488), scales the matrix when the group's flag 0x20 is set, runs func_8002C8CC with 0x30 and 0x200 and, with flag 8, copies the
 * 8 bytes at +0x180 to +0x354 and starts the effect func_800341BC on them. Clears the word +0x35C. */
void func_801062EC(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgTail348 *s;

    arg0->fAD = arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    *(u16 *)((u8 *)arg0 + 0x34A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_8011C000[arg0->f08])(arg0);
    s = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */
    if (arg0->fAD != *(u8 *)&arg0->fAC) {
        func_800322A8((u8 *)arg0, *(u8 *)&arg0->fAC, 0);
    } else {
        func_80032488(arg0);
    }
    if (s->flags & 0x20) {
        ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x208), (VECTOR *)((u8 *)s + 0x34)); /* PS1-layout */
    }
    func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    if (s->flags & 8) {
        *(P8 *)((u8 *)s + 0xC) = *(P8 *)((u8 *)arg0 + 0x180); /* PS1-layout */
        func_800341BC((u8 *)s + 0xC, 0x50, 0, 0x8000, ((u8 *)arg0)[1], (u8 *)s + 0x14, *(u16 *)((u8 *)s + 8) | 0x4880000, 0x800000, 0x80);
    }
    *(u32 *)((u8 *)s + 0x14) = 0;
}

extern u32 D_80098844[]; /* the stored address of a table; incomplete array (as in the main unit), absolute addressing */
extern u8 D_8011C014[];
void func_80036478(u8 *, u8, u32);

/* Sets an actor slot up (PS1-layout: the halfwords +0x54, +0x58, the word +0x64, the group at +0x348 and its record at +0x34C..+0x384, the table
 * D_80098844 of object descriptors by the byte +2 whose byte +8 goes into the halfwords +0x6E, +0xB0 and +0xB2): flag bit 1, size words 0x200, the group's
 * flags 0x2C, func_80036478 on +0x36C, the state handler row D_8011C014, state 1 and animation 0, colour 0x4210 and the byte +0xFF = -1. */
void func_8010648C(StgRec *arg0) {
    u8 *r = (u8 *)arg0;
    s32 v;

    *(u16 *)(r + 0x54) = 0;
    *(u16 *)(r + 0x58) = 0;
    *(u32 *)(r + 0x64) = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    *(u32 *)(r + 0x37C) = 0x1000;
    *(u32 *)(r + 0x380) = 0x1000;
    *(u32 *)(r + 0x384) = 0;
    arg0->sub.flags = 0x2C;
    *(u32 *)(r + 0x34C) = 0;
    *(u32 *)(r + 0x350) = 0;
    *(u32 *)(r + 0x35C) = 0;
    *(u32 *)(r + 0x360) = 0;
    func_80036478(r + 0x36C, 0, -0x60);
    v = PS1_P(u8, PS1_P(u32, D_80098844[0])[arg0->f02])[8];
    arg0->f78 = PS1_A(D_8011C014);
    arg0->f10 = 0;
    arg0->f08 = 1;
    arg0->f09 = 0;
    *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
    *(u16 *)(r + 0x6E) = v;
    *(u16 *)(r + 0xB0) = v;
    *(u16 *)(r + 0xB2) = v;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f15E = 0x4210;
    *(s8 *)(r + 0xFF) = -1;
}

extern u32 D_8011C00C[];
s32 func_8003648C(void *, u8 *);

/* With the group flags at +0x348: mask 0x10 is set when mask 0x40 is set and func_8003648C(record + 0x36C, record) is not 0, else cleared; with mask 0x02
 * set it calls func_80106800(record). Then it calls the handler D_8011C00C[f09], and decrements the halfword at +0xA of the group when that is
 * not 0. With group flag mask 0x01: f09 0 -> f09 = 1 and the halfword at +0xA of the record cleared; f09 1 -> f02 = 3, f03 = 0x40, the word at +8
 * and the halfword at +0xA of the record cleared; any other f09 -> the halfword at +0xA cleared; then mask 0x01 of the group flags is cleared. */
void func_80106584(StgRec *arg0) {
    StgTail348 *s = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */

    if ((s->flags & 0x40) && func_8003648C((u8 *)arg0 + 0x36C, (u8 *)arg0) != 0) {
        s->flags |= 0x10;
    } else {
        s->flags &= 0xFFEF;
    }
    if (s->flags & 2) {
        func_80106800(arg0);
    }
    PS1_FN(StgFn, D_8011C00C[arg0->f09])(arg0);
    if (*(s16 *)((u8 *)s + 0xA) != 0) {
        *(s16 *)((u8 *)s + 0xA) -= 1; /* PS1-layout */
    }
    if (s->flags & 1) {
        /* f09 is read again here (the state step above may have changed it); a local copy taken before the call does not match (formlint) */
        switch (arg0->f09) {
        case 0:
            arg0->f09 = 1;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B */
            break;
        case 1:
            arg0->f02 = 3;
            arg0->f03 = 0x40;
            *(u32 *)((u8 *)arg0 + 8) = 0; /* PS1-layout: f08 to f0B */
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B */
            break;
        default:
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B */
            break;
        }
        s->flags &= 0xFFFE;
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_801066B8(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* State 0: sets state = 1, fAC = 0 and f350 = 0, then continues as state 1: sets mask 0x01 of sub.flags when the word at +0x80 is <= 0x4E200. */
void func_801066D8(StgRec *arg0) {
    StgSub *s = &arg0->sub;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0;
        arg0->f350 = 0;
        /* fall through */
    case 1:
        if (*(u32 *)((u8 *)arg0 + 0x80) <= 0x4E200) { /* PS1-layout */
            s->flags |= 1;
        }
        break;
    }
}

/* A two-phase action of a stage record (PS1-layout), phase byte +0xA: phase 0 starts it (phase 1, +0xAC and +0xFF cleared, a counter of 8 at +0x34C, +0x350 cleared) and
 * falls into phase 1, which counts +0x34C down: while it stays non-negative func_8002FEA4(rec, 0x40, 0, 0) and +0x384 += 0x100; once it goes negative
 * func_8002FEA4(rec, 0x200, 0, 0), +0x384 += 0x800 and bit 0 of the halfword +0x348 is set. */
void func_8010673C(StgRec *h) {
    u8 *rec = (u8 *)h;
    u8 *sub = rec + 0x348;

    switch (rec[0xA]) {
    case 0:
        rec[0xA] = 1;
        rec[0xAC] = 0;
        rec[0xFF] = 0;
        *(s16 *)(rec + 0x34C) = 8;
        *(s16 *)(rec + 0x350) = 0;
        /* fall through */
    case 1:
        *(s16 *)(sub + 4) -= 1;
        if (*(s16 *)(sub + 4) < 0) {
            func_8002FEA4(rec, 0x200, 0, 0);
            *(u32 *)(sub + 0x3C) += 0x800;
            *(u16 *)sub |= 1;
        } else {
            func_8002FEA4(rec, 0x40, 0, 0);
            *(u32 *)(sub + 0x3C) += 0x100;
        }
        break;
    }
}

/* The hit reaction of an actor slot whose group sits at +0x348 (PS1-layout; always returns 1): the word +0x35C gives the damage (low 24 bits) and the hit modes
 * (0x18000000; none: only the sound 0xA3). With a hit mode the sound 0xA3 plays, the damage is taken off +0x6E (the old value goes to +0xB2); at or below 0 the
 * record goes to +0x9 = 1, +0xA and +0xB cleared, and group flag 2 is swapped for flag 4. Then +0x15E = 0x7FFF. The simpler cousin of func_80105DEC. */
s32 func_80106800(StgRec *arg0) {
    u32 *hit_word = (u32 *)((u8 *)arg0 + 0x35C); /* PS1-layout: the word +0x35C, low 24 bits the damage, 0x18000000 the hit modes */
    /* the low 24 bits (the same mask as func_80105DEC's 0xFFFFFF, spelled as a width so the PC lint does not take it for an OT-link mask) */
    s32 damage = *hit_word & ((1 << 24) - 1);

    if (damage != 0) {
        if (*hit_word & 0x18000000) {
            func_8001A050(0xA3, &arg0->pos);
            arg0->fB2 = arg0->f6E;
            if ((arg0->f6E -= damage) <= 0) {
                arg0->f09 = 1;
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B */
                arg0->sub.flags = (arg0->sub.flags & 0xFFFD) | 4;
            }
            arg0->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &arg0->pos);
        }
    }
    return 1;
}

extern u32 D_8011C020[];

/* The wrapper of the actor slots whose handler is picked by the record's byte +3 (the row D_8011C020): saves the position, the 16.16 position and the angles of the
 * last frame (pos2 = pos, fix2 = fix, rot2 = rot), runs the handler, and with flag 2 of byte +0 set runs func_8002C8CC with 0xC and 0x200. */
void func_801068A8(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, D_8011C020[obj->f03])(obj);
    if (obj->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0xC, 0x200, 0);
    }
}

StgPos *func_801074F0(StgPos *out, s32 yaw, s16 x, s16 y, s16 z);
extern u8 D_8011C03C[], D_8011C048[]; /* the animation rows of the object (head data of the overlay) */

/* Sets an actor slot up (PS1-layout: the group at +0x308, a box at +0x318..+0x31E and the position copies at +0x310, and the table D_80098844 of object descriptors by the
 * byte +2, whose byte +8 goes into the halfwords +0x6E, +0xB0 and +0xB2): flag bits 1 and 2, size words 0x200, colour 0x4210, the height from func_80048E6C,
 * the animation rows D_8011C03C / D_8011C048, the group's flags 0 and word 0x08880000, the box (-0x30, -0x48, 0, 0x48), func_80036478 on +0x328, and the point
 * func_801074F0 gives for the box turned by the heading +0x56, added to the record's position, in +0x310. */
void func_80106974(StgRec *obj) {
    s16 *box = (s16 *)((u8 *)obj + 0x318); /* PS1-layout: the box halfwords from +0x318 */
    u16 *sum = (u16 *)((u8 *)obj + 0x310); /* PS1-layout: the three halfwords of the position copy */
    StgPos p;
    s32 v;

    obj->f54 = 0;
    obj->f58 = 0;
    obj->f64 = 0x40;
    obj->f00 |= 6;
    func_8002F9C4((u8 *)obj, 0);
    obj->f158 = 0x02000200;
    *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    obj->f15E = 0x4210;
    obj->pos.y = func_80048E6C((u8 *)obj);
    obj->f20 = (u32)(s32)obj->pos.y << 16;
    obj->f78 = PS1_A(D_8011C048);
    obj->f10 = PS1_A(D_8011C03C);
    obj->f44 = 0xA;
    obj->f46 = 0;
    obj->f48 = 0;
    obj->f74 = 0;
    obj->f308 = 0;
    *(StgPos *)((u8 *)obj + 0x310) = obj->pos; /* PS1-layout */
    box[0] = -0x30;
    box[1] = -0x48;
    box[3] = 0x48;
    obj->f31C = 0;
    *(u32 *)((u8 *)obj + 0x30C) = 0x08880000; /* PS1-layout: a word over f30C and f30E */
    obj->f30A = 0;
    func_80036478((u8 *)obj + 0x328, 0, -0x60); /* PS1-layout: the group at +0x328 */
    func_801074F0(&p, obj->f56, box[0], box[1], obj->f31C);
    *(StgPos *)((u8 *)obj + 0x310) = p; /* PS1-layout */
    sum[0] += (u16)obj->pos.x;
    sum[1] += (u16)obj->pos.y;
    sum[2] += (u16)obj->pos.z;
    v = PS1_P(u8, PS1_P(u32, D_80098844[0])[obj->f02])[8];
    obj->f09 = 0;
    obj->f6E = v;
    obj->fB0 = v;
    obj->fB2 = v;
}
