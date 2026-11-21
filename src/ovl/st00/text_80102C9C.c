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
#include "ovl/st00_handlers.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "bearing.h"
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
/* The state handler of an actor slot whose group sits at +0x328 (PS1-layout; the sibling of func_80102FC0 with the state handler row D_8011BEA8): the group word +0x33C bit 25 clears
 * +8 of the group. Phase 0 sets +0xAC = 2, +0x64 = 0, the counter (group +4) to 5 and group +8 to the byte +0xA of the descriptor (D_80098844 by the byte +2, then the halfword +6
 * of the group) and falls into phase 1: the counter counts down; at or above 0 the handler ends, below it the state is 2 and the counter 5 and phase 2 counts it down (above 0: ends),
 * then state 3, the sound 0xB4 at the position and the counter = the signed byte +0xD (group flag 0x20 cleared) or 0x2D. Phase 3 (counter below 4: state 4 and +0x64 = 0x100) falls into phase 4:
 * the counter counts down; below 0 the state is 5, +0xAC + 1, the counter 0xA and group +8 0 and phase 5 runs; at or above 0, the word +0x33C bit 25 sets byte +9 = 6 and the halfword +0xA = 0 and
 * ends, else +0x56 turns by func_80031BEC's angle toward the player (D_800B51C4, limit +0x64, kept in group +0x44), the record moves (func_8002FEA4 0x300), func_8004B414's result goes to
 * group +0x48 (before the height call), the height (func_80048E6C) goes to +0x16 and +0x20 (<< 16); a height more than 0x20 from +0x2E sets byte +9 = 8, the halfword +0xA = 0, flag 0x40
 * of +3, restores the motion block from its second copy and the counter -1; group +0x48 bits 0xF00 set the counter -1. Phase 5 frees the record's slot when flag 0x20 of +3 is set (func_80031824),
 * counts the counter down and, below 0, sets group +0x34 = 0x1E and group flag 1. */
void func_80102C9C(StgRec *rec) {
    u8 *s = (u8 *)rec + 0x328; /* PS1-layout */
    s32 turn;
    s32 h;
    s32 y;

    if (rec->f33C & 0x02000000) {
        rec->f330 = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 2;
        rec->f64 = 0;
        *(s16 *)(s + 4) = 5;
        /* PS1-layout: s16 at s + 0x6 and s + 0x8 */
        *(s16 *)(s + 8) = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[*(s16 *)(s + 6) * 16 + 0xA];
    case 1:
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) >= 0) {
            break;
        }
        rec->state = 2;
        *(s16 *)(s + 4) = 5;
    case 2:
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) > 0) {
            break;
        }
        rec->state = 3;
        func_8001A050(0xB4, &rec->pos);
        if (*(u16 *)s & 0x20) {
            *(s16 *)(s + 4) = rec->f0D; /* PS1-layout */
            *(u16 *)s &= 0xFFDF;
        } else {
            *(s16 *)(s + 4) = 0x2D;
        }
        break;
    case 3:
        if (*(s16 *)(s + 4) < 4) {
            rec->state = 4;
            rec->f64 = 0x100;
        }
    case 4:
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) < 0) {
            rec->state = 5;
            rec->fAC = rec->fAC + 1;
            *(s16 *)(s + 4) = 0xA;
            *(s16 *)(s + 8) = 0;
            if (rec->f03 & 0x20) {
                func_80031824((u8 *)rec);
            }
            *(u16 *)(s + 4) -= 1; /* PS1-layout: the group at +0x328 */
            if ((s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
                *(s16 *)(s + 0x34) = 0x1E; /* PS1-layout */
                *(u16 *)s |= 1;
            }
            break;
        }
        if (*(u32 *)(s + 0x14) & 0x02000000) { /* PS1-layout: the group's flag word, +0x33C of the record, read through the group here */
            rec->f09 = 6;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            break;
        }
        turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, rec->f56, rec->f64);
        *(s16 *)(s + 0x44) = turn;
        rec->f56 = (rec->f56 + turn) & 0xFFF;
        func_8002FEA4((u8 *)rec, 0x300, 0, 0);
        *(s32 *)(s + 0x48) = func_8004B414((u8 *)rec); /* PS1-layout */
        h = func_80048E6C((u8 *)rec);
        rec->pos.y = h;
        ((StgMove *)rec)->fix.y = (u32)h << 16;
        y = rec->pos.y;
        if (y - ((StgMove *)rec)->pos2.y >= 0 ? y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) {
            rec->f09 = 8;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->f03 |= 0x40;
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            *(s16 *)(s + 4) = -1;
        }
        if (*(s32 *)(s + 0x48) & 0xF00) {
            *(s16 *)(s + 4) = -1;
        }
        break;
    case 5:
        if (rec->f03 & 0x20) {
            func_80031824((u8 *)rec);
        }
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) < 0) {
            *(s16 *)(s + 0x34) = 0x1E;
            *(u16 *)s |= 1;
        }
        break;
    }
}

void func_80104078(StgRec *);
s32 func_8004B414(u8 *);

/* The move by `turn` and the height block of func_80102FC0 (written out in each phase that moves). */
#define MOVE_GROUND(turn) \
    func_8002FEA4((u8 *)obj, (turn), 0, 0); \
    func_8004B414((u8 *)obj); \
    y = func_80048E6C((u8 *)obj); \
    obj->pos.y = y; \
    ((StgMove *)obj)->fix.y = (u32)y << 16; \
    if (obj->pos.y - ((StgMove *)obj)->pos2.y >= 0 ? obj->pos.y - ((StgMove *)obj)->pos2.y >= 0x21 : ((StgMove *)obj)->pos2.y - obj->pos.y >= 0x21) { \
        ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2; \
        ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2; \
    }

/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the group's +0x4 is a counter): phase 0 plays sound 0xB1, sets +0xAC = 0x15, the counter to 0xD
 * and +0x8 to 0, falls into phase 1: the counter counts down; while it stays >= 0 the record is moved by func_8002FEA4 (-0x70) and the height is taken; below 0 the state is 2
 * and the counter 0 (group +0x6 nonzero) or 0x10, and phase 2 counts it down, at or below 0 state 3, +0xAC + 1, counter 0xB and func_80104078. Phase 3 counts down: while
 * >= 0 the move is by -counter * 32 and the height is taken; below 0 state 4 and counter 6. Phase 4 counts down: while >= 0 the move is by 0xE0 and the height is taken; below 0
 * the group flag 1 is set and +0x34 = the byte +0xC of the descriptor (D_80098844 by the byte +2, then the halfword +6 of the group). The height block (func_8004B414, func_80048E6C
 * into +0x16 and +0x20 = height << 16; a height more than 0x20 from +0x2E restores the motion block from its second copy) follows each move.
 * MATCHING (m7-swfix16; was FUNCTIONAL): the jump table, the blocker the FUNCTIONAL comment recorded, is this object's .rodata since m7-ovljtbl. Each moving
 * phase has the move and height block written out (MOVE_GROUND: cc1 joins the copies of phases 1 and 3 and shares only the compare's tail with phase 4's),
 * with the counter's negative test first and the move in the else. Measured in place with tools/diff.py func_80102FC0 --unit st00/text_80102C9C: the
 * FUNCTIONAL form (one block after the switch reached by goto), 100 differing lines, 564 vs 652 B; the block in each phase, 80 lines, 648 B; with the
 * negative test first, the counter's reset as an if/else and the height in a local of its own, MATCH. Equivalence test (kept): src/pc/functest/st00_func_80102FC0.c. */
void func_80102FC0(StgRec *obj) {
    u8 *grp = (u8 *)obj + 0x328; /* PS1-layout */
    s32 desc_val;
    s32 y;

    /* PS1-layout: the group at +0x328: +0 the flags, +4 the counter, +6 the descriptor row, +8 a halfword cleared at the start, +0x34 the height */
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 0x15;
        *(s16 *)(grp + 4) = 0xD; /* PS1-layout */
        *(s16 *)(grp + 8) = 0; /* PS1-layout */
        func_8001A050(0xB1, &obj->pos);
    case 1:
        *(u16 *)(grp + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(grp + 4) < 0) { /* PS1-layout */
            obj->state = 2;
            if (*(s16 *)(grp + 6) != 0) { /* PS1-layout */
                *(s16 *)(grp + 4) = 0; /* PS1-layout */
            } else {
                *(s16 *)(grp + 4) = 0x10; /* PS1-layout */
            }
        } else {
            MOVE_GROUND(-0x70);
            break;
        }
    case 2:
        *(u16 *)(grp + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(grp + 4) > 0) { /* PS1-layout */
            break;
        }
        obj->state = 3;
        obj->fAC = obj->fAC + 1;
        *(s16 *)(grp + 4) = 0xB; /* PS1-layout */
        func_80104078(obj);
        break;
    case 3:
        *(u16 *)(grp + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(grp + 4) < 0) { /* PS1-layout */
            obj->state = 4;
            *(s16 *)(grp + 4) = 6; /* PS1-layout */
        } else {
            MOVE_GROUND(-(s32)(s16)*(u16 *)(grp + 4) * 32); /* PS1-layout */
            break;
        }
    case 4:
        *(u16 *)(grp + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(grp + 4) < 0) { /* PS1-layout */
            desc_val = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[*(s16 *)(grp + 6) * 16 + 0xC]; /* PS1-layout */
            *(u16 *)grp |= 1;
            *(s16 *)(grp + 0x34) = desc_val; /* PS1-layout */
        } else {
            MOVE_GROUND(0xE0);
        }
        break;
    }
}
#undef MOVE_GROUND

/* A bouncing stage object (group at +0x328): phase 0 aims the speeds +0x44 / +0x48 along the turn +0x56 and
 * arms a 0x73-frame counter; phase 1 moves it under gravity once the counter is below 0x64 and bounces the
 * speeds off func_8004B414's wall hits (0x100/0x200 x, 0x400/0x800 z, sound 0xDE); when the counter runs
 * out, or on group flag bit 25, phase 2 waits two frames and retires it (flags 0x41). */
void Stg_bounce_update(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 hit;
    s32 hit_x;
    s32 hit_z;
    s32 count;
    s32 y_before;

    if (grp->f14 & 0x02000000) {
        grp->f08 = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 4;
        rec->f44 = (u32)-rsin(rec->f56) >> 7;
        rec->f46 = 0x20;
        rec->f4E = 0x10;
        rec->f48 = (u32)-rcos(rec->f56) >> 7;
        grp->f04 = 0x73;
        grp->f08 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[grp->f06 * 16 + 0xA];
        grp->f00 &= 0xFFF7;
    case 1:
        if (rec->fA6 == 1) {
            func_8001A050(0xB5, &rec->pos);
        }
        grp->f04 -= 1;
        count = grp->f04;
        if (count < 0 || (grp->f14 & 0x02000000)) {
            grp->f08 = 0;
            rec->state = 2;
            grp->f04 = 2;
            goto phase2;
        }
        if (rec->f6E <= 0) {
            grp->f00 |= 1;
            break;
        }
        if (count < 0x64) {
            y_before = rec->pos.y;
            rec->f1C = (s32)((u32)rec->f1C + ((u32)rec->f44 << 16)); /* unsigned word arithmetic: the speeds are signed and the position may wrap */
            if (y_before != func_80048E6C((u8 *)rec)) {
                rec->f20 = rec->f20 + ((u32)rec->f46 << 16);
                rec->f46 = (u16)rec->f46 + rec->f4E;
            } else {
                rec->f46 = 0x20;
            }
            rec->f24 = rec->f24 + ((u32)rec->f48 << 16);
            func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* the callee reads fix[0..2] and writes pos[0..2] */
        }
        hit = func_8004B414((u8 *)rec);
        grp->f48 = hit;
        if (hit == 0) {
            break;
        }
        if (hit & 0xF00) {
            func_8001A050(0xDE, &rec->pos);
        }
        hit_x = grp->f48; /* one lw for the 0x100/0x200 tests, reread for 0x400/0x800 */
        if (hit_x & 0x100) {
            rec->f44 = -(rec->f44 < 0 ? -rec->f44 : rec->f44);
        } else if (hit_x & 0x200) {
            rec->f44 = rec->f44 < 0 ? -rec->f44 : rec->f44;
        }
        hit_z = grp->f48;
        if (hit_z & 0x400) {
            rec->f48 = -(rec->f48 < 0 ? -rec->f48 : rec->f48);
        } else if (hit_z & 0x800) {
            rec->f48 = rec->f48 < 0 ? -rec->f48 : rec->f48;
        }
        break;
    case 2:
    phase2:
        grp->f04 -= 1;
        if (grp->f04 < 0) {
            rec->f6E = 0;
            grp->f38 = 0;
            grp->f00 |= 0x41;
        }
        break;
    }
}

/* A state handler of an actor slot of the first stage whose group sits at +0x328 (PS1-layout; the state byte +0xA; the group's +0x4 is a counter, +0x0 its flags; the sibling of
 * func_8010388C). Phase 0 sets the animation +0xAC = 6, the counter to 10 and the group's +0x8 to 0, and falls into phase 1: the counter counts down; while it is still >= 0, +0x46 =
 * 10 - counter, below 0 the state becomes 2. Phase 2 moves the record by (0, +0x46 * 128, 0) (func_8002FEA4) and, when func_8004B414's result has bit 0x1000 and the counter is negative,
 * sets the group flag 1. Reached on the play path with SQUARE+UP held (the st00-SQUARE variant). What the actor is stays unknown, so the name stays. */
void func_80103554(StgRec *rec) {
    u8 *grp = (u8 *)rec + 0x328;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 6;
        *(s16 *)(grp + 4) = 0xA;
        *(s16 *)(grp + 8) = 0;
    case 1:
        *(u16 *)(grp + 4) -= 1;
        if ((s16)*(u16 *)(grp + 4) < 0) {
            rec->state = 2;
        } else {
            rec->f46 = 0xA - *(s16 *)(grp + 4);
        }
    case 2:
        func_8002FEA4((u8 *)rec, 0, rec->f46 * 128, 0);
        if (func_8004B414((u8 *)rec) & 0x1000) {
            if (*(s16 *)(grp + 4) < 0) {
                *(u16 *)grp |= 1;
            }
        }
        break;
    }
}

extern u8 D_8011BEE0[];
extern u8 D_8011BEE1[]; /* the asm reaches the second byte of the table through its own symbol */

/* A state handler of an actor slot of the first stage whose group sits at +0x328 (PS1-layout; the state byte +0xA, the group's +0x0 flags, +0x4 counter), the twin of func_8010388C with
 * the step table D_8011BEE0 (byte 0 the first counter, byte +0xB + 1 the delta). Phase 0 sets +0xAC = 7, +0x44 = -0x10 and the counter to the table's first byte, clears group flag 8 (and 4
 * when +0x6E is not positive) and falls into phase 1, which goes to 2 when the counter is negative. Phase 2 counts it down, sets +0x46 = (table byte - counter) * 8 and moves the record by
 * (+0x44 * 16, +0x46 * 16, 0) (func_8002FEA4); func_8004B414's result goes to the group's +0x48: 0 ends the step, bits 0xF00 clear +0x44, bit 0x1000 plays sound 0xDE and steps +0xB by 2:
 * below 0xA the phase goes back to 1 (+0xAC + 1, +0x44 = -0x10, counter = the next table byte, group flag 8), else group flag 1 when +0x6E is not positive or phase 3 (+0xAC = 0x11,
 * counter 0x12). Phase 3 counts down (group flags 9 when it goes negative) and turns +0x56 by func_80031BEC's angle toward the player. Reached on the play path with TRIANGLE held after
 * UP (the st00-TRIANGLE variant). What the actor is stays unknown, so the name stays. */
void func_80103654(StgRec *rec) {
    u8 *grp = (u8 *)rec + 0x328;
    s32 step;
    s32 hit;
    s32 count;
    s32 flags;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 7;
        rec->f44 = -0x10;
        *(s16 *)(grp + 4) = D_8011BEE0[0];
        flags = *(u16 *)grp;
        *(s16 *)(grp + 8) = 0;
        *(u16 *)grp = flags & 0xFFF7;
        if (*(s16 *)((u8 *)rec + 0x6E) <= 0) {
            *(u16 *)grp = flags & 0xFFF3;
        }
    case 1:
        if (*(s16 *)(grp + 4) < 0) {
            rec->state = 2;
        }
    case 2:
        count = *(u16 *)(grp + 4) - 1;
        *(s16 *)(grp + 4) = count;
        step = D_8011BEE1[rec->f0B] - count;
        rec->f46 = step * 8;
        func_8002FEA4((u8 *)rec, rec->f44 * 16, rec->f46 * 16, 0);
        hit = func_8004B414((u8 *)rec);
        *(s32 *)(grp + 0x48) = hit;
        if (hit == 0) {
            return;
        }
        if (hit & 0xF00) {
            rec->f44 = 0;
        }
        if (*(s32 *)(grp + 0x48) & 0x1000) {
            func_8001A050(0xDE, &rec->pos);
            rec->f0B += 2;
            if (rec->f0B < 0xA) {
                rec->state = 1;
                rec->f44 = -0x10;
                rec->fAC += 1;
                *(s16 *)(grp + 4) = D_8011BEE0[rec->f0B];
                *(u16 *)grp |= 8;
            } else if (*(s16 *)((u8 *)rec + 0x6E) <= 0) {
                *(u16 *)grp |= 1;
            } else {
                rec->state = 3;
                rec->fAC = 0x11;
                *(s16 *)(grp + 4) = 0x12;
            }
        }
        break;
    case 3:
        *(u16 *)(grp + 4) -= 1;
        if ((s16)*(u16 *)(grp + 4) < 0) {
            *(u16 *)grp |= 9;
            return;
        }
        *(s16 *)(grp + 0x44) = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, 0x80);
        rec->f56 = (rec->f56 + *(s16 *)(grp + 0x44)) & 0xFFF;
        break;
    }
}

extern u8 D_8011BEEC[];
extern u8 D_8011BEF8[];
s32 func_8004B414(u8 *);

/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the byte +0xA is the phase, 0 and 1 fall into 2). Phase 0 sets the animation 0xC and, with
 * record flag bit 6 of +3, the step table D_8011BEF8 (group +0x3C holds its PS1 address, +0x2 = 7, +0x4 its first byte, +0x8 the descriptor byte +0xB; +0x44 = 8)
 * or else D_8011BEEC (+0x44 = 0x10); group flag 4 clears when +0x6E is not positive. Phase 1 goes to 2 when the counter +0x4 is negative. Phase 2 counts +0x4 down,
 * sets +0x46 and moves the record (func_8002FEA4) by the table byte +0xB+1 less the counter; func_8004B414's result goes to +0x48: 0x1000 plays sound 0xDE and
 * steps +0xB by 2: below 0xA back to phase 1 with the next table byte as the counter, else flag 1 (when +0x6E is not positive) or phase 3 (animation 0x11, counter 0x12).
 * Phase 3 counts +0x4 down (flags 9 when it goes negative), else turns +0x56 by func_80031BEC's angle toward the player. */
/* Address name retained: step mover; owning actor identity unproven. */
void func_8010388C(StgRec *rec) {
    u8 *group = (u8 *)rec + 0x328; /* PS1-layout */
    s32 movement;
    s32 probe;
    s32 countdown;
    u8 *steps;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 0xC;
        *(s16 *)(group + 8) = 0; /* PS1-layout: group record offset */
        *(u16 *)group &= 0xFFF7;
        if (rec->f03 & 0x40) {
            rec->f44 = 8;
            steps = D_8011BEF8;
            *(u32 *)(group + 0x3C) = PS1_A(steps); /* PS1-layout: group record offset */
            /* Carry Q1 (user 2026-11-11): steps may alias group. The asm reads *steps
             * before group+2; a later byte load cannot move above that store. */
            *(u16 *)(group + 4) = *steps; /* PS1-layout: group counter at +4 */
            *(s16 *)(group + 2) = 7; /* PS1-layout: group record offset */
            /* PS1-layout: s16 at group + 0x6 and group + 0x8 */
            *(s16 *)(group + 8) = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[*(s16 *)(group + 6) * 16 + 0xB]; /* PS1-layout: group record offset */
        } else {
            rec->f44 = 0x10;
            *(u32 *)(group + 0x3C) = PS1_A(D_8011BEEC); /* PS1-layout: group record offset */
            *(u16 *)(group + 4) = D_8011BEEC[0]; /* PS1-layout: group record offset */
        }
        if (*(s16 *)((u8 *)rec + 0x6E) <= 0) { /* PS1-layout */
            *(u16 *)group &= 0xFFFB;
        }
    case 1:
        if (*(s16 *)(group + 4) < 0) { /* PS1-layout: group record offset */
            rec->state = 2;
        }
    case 2:
        countdown = *(u16 *)(group + 4) - 1; /* PS1-layout: group record offset */
        *(s16 *)(group + 4) = countdown; /* PS1-layout: group record offset */
        movement = PS1_P(u8, *(u32 *)(group + 0x3C))[rec->f0B + 1] - countdown; /* PS1-layout */
        rec->f46 = movement * 8;
        func_8002FEA4((u8 *)rec, rec->f44 * 16, rec->f46 * 16, 0);
        probe = func_8004B414((u8 *)rec);
        *(s32 *)(group + 0x48) = probe; /* PS1-layout: group record offset */
        if (probe == 0) {
            return;
        }
        if (probe & 0xF00) {
            rec->f44 = 0;
        }
        if (*(s32 *)(group + 0x48) & 0x1000) { /* PS1-layout: group record offset */
            func_8001A050(0xDE, &rec->pos);
            rec->f0B += 2;
            if (rec->f0B < 0xA) {
                rec->state = 1;
                rec->fAC += 1;
                if (rec->f03 & 0x40) {
                    rec->f44 = 8;
                } else {
                    rec->f44 = 0x10;
                }
                /* PS1-layout: s16 at group + 0x4, word at group + 0x3C */
                *(s16 *)(group + 4) = PS1_P(u8, *(u32 *)(group + 0x3C))[rec->f0B]; /* PS1-layout: group record offset */
                *(u16 *)group |= 8;
            } else if (*(s16 *)((u8 *)rec + 0x6E) <= 0) { /* PS1-layout */
                *(u16 *)group |= 1;
            } else {
                rec->state = 3;
                rec->fAC = 0x11;
                *(s16 *)(group + 4) = 0x12; /* PS1-layout: group record offset */
            }
        }
        break;
    case 3:
        *(u16 *)(group + 4) -= 1; /* PS1-layout: group record offset */
        /* NEEDED: signed countdown test; without (s16), 22 listing lines differ, 716 -> 680 B. */
        if ((s16)*(u16 *)(group + 4) < 0) { /* PS1-layout: group record offset */
            *(u16 *)group |= 9;
            return;
        }
        *(s16 *)(group + 0x44) = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, 0x80); /* PS1-layout */
        rec->f56 = (rec->f56 + *(s16 *)(group + 0x44)) & 0xFFF; /* PS1-layout */
        break;
    }
}

extern s16 D_800B5206[];
s32 func_80031198(SVECTOR *, SVECTOR *);

/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout, as func_8010388C's): +0x36E = the heading from the player (D_800B51C4) to the record less the player's yaw. Phase 0 sets
 * +0xAC = 1, the group's +0x4 = 0x5A and +0x8 = 0 and falls into phase 1. Phase 1 leaves with +0x9 = 3 (and +0xA, +0xB = 0) when +0x80 is above 0x480000 and group flag 0x10
 * is set; else it turns +0x56 by func_80031BEC's angle (limit 0x20, kept in the group's +0x44), moves the record (func_8002FEA4), takes func_8004B414's result into +0x48
 * (sound 0xB0 when +0xA6 is 1) and the height +0x16 from func_80048E6C. A height more than 0x20 from +0x2E restores the motion block from its second copy, and it or a +0x48
 * with bits 0xF00 sends the record to +0x9 = 1, +0xA = 0, +0xE = 4. Otherwise group flag 1 is cleared (with +0x36 = 0 and +0x80 <= 0x11FFF, +0x9 = 0xA) or, unless
 * flag 0x10 is set, set; with +0x34 = 0, +0x80 <= 0x11FFFF, a turn |+0x44| < 0x10 and (+0x46 + 0x400) & 0xFFF < 0x800 the record goes to +0x9 = 4. */
void func_80103B58(StgRec *rec) {
    u8 *s = (u8 *)rec + 0x328; /* PS1-layout */
    s32 step;
    s32 h;
    s32 y;
    u32 f;

    STG_SET_BYTE_PAIR_HALF(rec->f36E, rec->f36F, func_80031198((SVECTOR *)D_800B51C4, (SVECTOR *)&rec->pos) - *(u16 *)D_800B5206); /* the heading halfword over f36E and f36F */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 1;
        *(s16 *)((u8 *)rec + 0x32C) = 0x5A; /* PS1-layout */
        *(s16 *)((u8 *)rec + 0x330) = 0; /* PS1-layout */
    case 1:
        if (*(u32 *)((u8 *)rec + 0x80) > 0x480000 && (*(u16 *)s & 0x10)) { /* PS1-layout */
            rec->f09 = 3;
            ((StgStateHw *)rec)->state_f0B = 0;
            return;
        }
        step = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, 0x20);
        *(s16 *)(s + 0x44) = step;
        rec->f56 = (rec->f56 + step) & 0xFFF;
        func_8002FEA4((u8 *)rec, 0x34, 0, 0);
        *(s32 *)(s + 0x48) = func_8004B414((u8 *)rec); /* PS1-layout */
        if (rec->fA6 == 1) {
            func_8001A050(0xB0, &rec->pos);
        }
        h = func_80048E6C((u8 *)rec);
        rec->pos.y = h;
        ((StgMove *)rec)->fix.y = (u32)h << 16;
        y = rec->pos.y;
        if (y - ((StgMove *)rec)->pos2.y >= 0 ? y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            goto restart;
        }
        if (*(s32 *)(s + 0x48) & 0xF00) {
restart:
            rec->f09 = 1;
            ((StgStateHw *)rec)->state_f0B = 0;
            rec->f0E = 4;
            return;
        }
        if (*(s16 *)(s + 0x36) == 0 && *(u32 *)((u8 *)rec + 0x80) <= 0x11FFF) { /* PS1-layout */
            rec->f09 = 0xA;
            ((StgStateHw *)rec)->state_f0B = 0;
            *(u16 *)s = *(u16 *)s & 0xFFFE;
            return;
        }
        if (*(s16 *)(s + 0x34) == 0 && *(u32 *)((u8 *)rec + 0x80) <= 0x11FFFF) { /* PS1-layout */
            s32 t = *(s16 *)(s + 0x44); /* PS1-layout */

            if (t >= 0 ? t < 0x10 : -t < 0x10) {
                if (((*(s16 *)(s + 0x46) + 0x400) & 0xFFF) < 0x800) {
                    rec->f09 = 4;
                    ((StgStateHw *)rec)->state_f0B = 0;
                    return;
                }
            }
        }
        f = *(u16 *)s;
        if (!(f & 0x10)) {
            *(u16 *)s = f | 1;
        }
        break;
    }
}

/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the twin of func_80103B58's tail): phase 0 sets +0xAC = 4, the group's +0x4 = 0x2D and +0x8 =
 * the descriptor byte +0xA of D_80098844 (by the byte +2, then the group's halfword +6) and falls into phase 1, which plays sound 0xB5 when +0xA6 is 1, counts the group's
 * +0x4 down (at or below 0: +0x36 = 0x2D and flag 1), turns +0x56 by func_80031BEC's angle (limit 0x20, kept in +0x44), moves the record, takes func_8004B414's result into
 * +0x48 and the height +0x16 from func_80048E6C; a height more than 0x20 from +0x2E restores the motion block from its second copy. */
void func_80103DFC(StgRec *rec) {
    u8 *s = (u8 *)rec + 0x328; /* PS1-layout */
    s32 step;
    s32 h;
    s32 y;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 4;
        *(s16 *)((u8 *)rec + 0x32C) = 0x2D; /* PS1-layout */
        /* PS1-layout: s16 at rec + 0x32E and rec + 0x330 */
        *(s16 *)((u8 *)rec + 0x330) = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[*(s16 *)((u8 *)rec + 0x32E) * 16 + 0xA];
    case 1:
        if (rec->fA6 == 1) {
            func_8001A050(0xB5, &rec->pos);
        }
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) <= 0) {
            *(s16 *)(s + 0x36) = 0x2D;
            *(u16 *)s |= 1;
        }
        step = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, 0x20);
        *(s16 *)(s + 0x44) = step;
        rec->f56 = (rec->f56 + step) & 0xFFF;
        func_8002FEA4((u8 *)rec, 0x34, 0, 0);
        *(s32 *)(s + 0x48) = func_8004B414((u8 *)rec); /* PS1-layout */
        h = func_80048E6C((u8 *)rec);
        rec->pos.y = h;
        ((StgMove *)rec)->fix.y = (u32)h << 16;
        y = rec->pos.y;
        if (y - ((StgMove *)rec)->pos2.y >= 0 ? y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        break;
    }
}

extern u8 D_8011BF04[];

/* The turn pick of an actor slot (group at +0x328): the low nibble of the group halfword +0x32A is looked up in the running sum of the four byte limits D_8011BF04 (6, 4, 4, 2);
 * the index of the first sum it does not exceed (4 if none) sets the heading step +0x66 (0, +0x10, -0x10 for 0, 1, 2) with f09 = 2, or f09 = 0 for 3 and 4; clears +0xA. Returns 1. */
s32 Stg_turn_pick_weighted(StgRec *rec) {
    s16 sum = 0; /* a halfword: the asm sign-extends the sum after each add (shift-left / shift-right-arithmetic by 16); formlint: s32 gives 9 differing lines, 204 -> 192 B */
    s16 i = 0; /* a halfword, the same sign-extensions after each step and before each index (formlint: s32 gives 18 differing lines, 204 -> 176 B) */
    s32 nib = rec->f32A & 0xF;

    for (; i < 4; i++) {
        sum += D_8011BF04[i];
        if (nib < sum) {
            break;
        }
    }
    rec->f09 = 2;
    ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
    switch (i) {
    case 0:
        rec->f66 = 0;
        break;
    case 1:
        rec->f66 = 0x10;
        break;
    case 2:
        rec->f66 = -0x10;
        break;
    default:
        rec->f09 = 0;
        break;
    }
    return 1;
}

u8 *func_80031518(void);

/* Starts the effect of an actor slot (PS1-layout): an actor of func_80031518 (its PS1 address goes to +0x374; none: nothing more) is marked live (byte +0 = 1) and, by the group
 * halfword +6 (+0x32E): 0: byte +2 = 6, +3 = 0, the height word +0x20 = the record's less 0x3C0000, +0x9C = 0x20, +0xA0 = 0x10 and sound 0xB2; else byte +2 = 9, +3 = 3 and the height
 * less 0x500000. The effect gets the record's words +0x1C and +0x24 and the yaw +0x56 (at +0x64), func_80030150 on its +0x1C / +0x14 and func_8002FFC4 (yaw, 0x6E0). */
void func_80104078(StgRec *rec) {
    u8 *s = (u8 *)rec + 0x328; /* PS1-layout */
    u8 *o = func_80031518();

    STG_SET_HALF_PAIR_WORD(rec->f374, rec->f376, PS1_A(o));
    if (o != 0) {
        PS1_P(u8, *(u32 *)((u8 *)rec + 0x374))[0] = 1; /* PS1-layout */
        if (*(s16 *)((u8 *)rec + 0x32E) == 0) { /* PS1-layout */
            PS1_P(u8, *(u32 *)((u8 *)rec + 0x374))[2] = 6; /* PS1-layout */
            PS1_P(u8, *(u32 *)((u8 *)rec + 0x374))[3] = 0; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)rec + 0x374)) + 0x20) = *(s32 *)((u8 *)rec + 0x20) + 0xFFC40000; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)rec + 0x374)) + 0x9C) = 0x20; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)rec + 0x374)) + 0xA0) = 0x10; /* PS1-layout */
            func_8001A050(0xB2, &rec->pos);
        } else {
            PS1_P(u8, *(u32 *)((u8 *)rec + 0x374))[2] = 9; /* PS1-layout */
            PS1_P(u8, *(u32 *)((u8 *)rec + 0x374))[3] = 3; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)rec + 0x374)) + 0x20) = *(s32 *)((u8 *)rec + 0x20) + 0xFFB00000; /* PS1-layout */
        }
        *(s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x1C) = *(s32 *)((u8 *)rec + 0x1C); /* PS1-layout */
        *(s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x24) = *(s32 *)((u8 *)rec + 0x24); /* PS1-layout */
        *(u16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x64) = rec->f56; /* PS1-layout */
        func_80030150(((StgMotionArr *)PS1_P(u8, ((StgGrp328 *)s)->f4C))->fix.values, ((StgMotionArr *)PS1_P(u8, ((StgGrp328 *)s)->f4C))->pos.values); /* PS1-layout */
        func_8002FFC4((s16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x14), (s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x1C), /* PS1-layout */
                      *(s16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x64), 0x6E0, 0, 0);
    }
}

extern StgPos D_8011BF08;
s32 func_80031198(SVECTOR *, SVECTOR *);

/* The animation step of an actor slot whose group sits at +0x328 (PS1-layout; called by func_80102600 when group flag bit 1 is set; always returns 1): the group
 * word +0x14 gives the tick (low 24 bits) and the mode bits (0x38000000; none: sound 0xA3). The tick is taken off +0x6E (the old value goes to +0xB2); at or below
 * 0 the group flag 2 is cleared and 0x48 set and the tick becomes the step length of the descriptor (D_80098844 by the byte +2, the halfword group +6, byte +9).
 * With group flag 8 the step counter +0xA runs up by the tick: below the length (and bit 0x20000000 clear) the sound is 0xA0 (the first descriptor sets the
 * animation 6), else, unless the animation is 5, sound 0xA2 and the turn: func_80031198 gives the angle to the target (the position, or D_8011BF08 when group
 * flag +0x22 bit 0 is clear) into +0x44, the animation becomes 7 or 8 by which side the angle lies and +0x56 the angle (or its opposite), +0xA and +0x332 clear.
 * Without group flag 8 the counter is only tested for the sound (0xA0, or 0xA2 unless the animation is 5). Then +0x15E = 0x7FFF and record flag bit 6 of +3 clears. */
s32 func_801041B0(StgRec *rec) {
    u8 *s = (u8 *)rec + 0x328; /* PS1-layout */
    u32 w = *(u32 *)(s + 0x14);
    s32 a = w & PSX_TAG_ADDR_MASK;
    u32 sum;
    s32 id;

    if (a != 0) {
        if (w & 0x38000000) {
            *(u16 *)((u8 *)rec + 0xB2) = *(u16 *)((u8 *)rec + 0x6E); /* PS1-layout */
            *(u16 *)((u8 *)rec + 0x6E) -= a; /* PS1-layout */
            if ((s16)*(u16 *)((u8 *)rec + 0x6E) <= 0) { /* PS1-layout */
                *(u16 *)s = (*(u16 *)s & 0xFFFD) | 0x48;
                a = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[*(s16 *)(s + 6) * 16 + 9]; /* PS1-layout */
            }
            if (*(u16 *)s & 8) {
                sum = *(u16 *)(s + 0xA) + a;
                *(u16 *)(s + 0xA) = sum;
                if (!(*(u32 *)(s + 0x14) & 0x20000000)
                    && (s16)sum < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[*(s16 *)(s + 6) * 16 + 9]) { /* PS1-layout */
                    if (*(s16 *)(s + 6) == 0) {
                        if (rec->f09 != 6) {
                            ((StgStateHw *)rec)->state_f0B = 0;
                        }
                        rec->f09 = 6;
                    }
                    goto call_a0;
                }
                if (rec->f09 == 5) {
                    goto call_a0;
                }
                func_8001A050(0xA2, &rec->pos);
                if (*(u16 *)(s + 0x22) & 1) {
                    /* PS1-layout: s16 at s + 0x44, SVECTOR at s + 0x1C */
                    *(s16 *)(s + 0x44) = func_80031198((SVECTOR *)&rec->pos, (SVECTOR *)(s + 0x1C));
                    if ((((rec->f56 - *(s16 *)(s + 0x44)) + 0x400) & 0xFFF) < 0x800) { /* PS1-layout */
                        rec->f09 = 7;
                        rec->f56 = *(u16 *)(s + 0x44); /* PS1-layout */
                    } else {
                        rec->f09 = 8;
                        rec->f56 = (*(u16 *)(s + 0x44) + 0x800) & 0xFFF; /* PS1-layout */
                    }
                } else {
                    *(s16 *)(s + 0x44) = func_80031198((SVECTOR *)&D_8011BF08, (SVECTOR *)(s + 0x1C));
                    if ((((*(s16 *)(s + 0x44) - rec->f56) + 0x400) & 0xFFF) < 0x800) { /* PS1-layout */
                        rec->f09 = 8;
                        rec->f56 = *(u16 *)(s + 0x44); /* PS1-layout */
                    } else {
                        rec->f09 = 7;
                        rec->f56 = (*(u16 *)(s + 0x44) + 0x800) & 0xFFF; /* PS1-layout */
                    }
                }
                ((StgStateHw *)rec)->state_f0B = 0;
                *(u16 *)(s + 0xA) = 0;
            } else {
                if ((*(u32 *)(s + 0x14) & 0x20000000)
                    /* PS1-layout: s16 at s + 0x6 and s + 0xA */
                    || (id = 0xA0, !(*(s16 *)(s + 0xA) < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[*(s16 *)(s + 6) * 16 + 9]))) {
                    id = 0xA2;
                    if (rec->f09 == 5) {
call_a0:
                        id = 0xA0;
                    }
                }
                func_8001A050(id, &rec->pos);
            }
            rec->f15E = 0x7FFF;
            rec->f03 &= 0xBF;
        } else {
            func_8001A050(0xA3, &rec->pos);
        }
    }
    return 1;
}

void func_801044B4(StgRec *obj);
void func_80104808(StgRec *rec);

/* Calls func_80104808(rec) when f08 is non-zero, else func_801044B4(rec). */
void func_80104474(ObjHdr *h) {
    if (((StgRec *)h)->f08 != 0) {
        func_80104808((StgRec *)h);
        return;
    }
    func_801044B4((StgRec *)h);
}

/* Phase 0 of an st00 actor (called by func_80104474 while f08 is 0): resets the three scale halfwords (StgScale, +0x158..+0x15C) to 0x200,
 * sets f15E and f56 and clears fAC, starts animation fAC through func_800322A8 and moves on to phase 1 (f08++). Argument: the actor record. No return value. */
void func_801044B4(StgRec *obj) {
    StgScale *scale = (StgScale *)((u8 *)obj + 0x158); /* PS1-layout */

    func_8002F9C4((u8 *)obj, 0);
    scale->z = 0x200;
    scale->y = 0x200;
    scale->x = 0x200;
    obj->f15E = 0x4210;
    obj->fAC = 0;
    obj->f56 = 0xC00;
    func_800322A8((u8 *)obj, *(u8 *)&obj->fAC, 0); /* lbu: fAC is s8 */
    obj->f08++;
}

/* Empty D_8011BF24 handler; the record is unused. */
void func_80104524(StgRec *rec) { /* a D_8011BF24 handler (called through StgFn) that does nothing */

}

/* Sets the halfword at offset 0xC (over f0C/f0D) to 0x1F4 and increments state. */
void func_8010452C(StgRec *rec) {
    *(s16 *)((u8 *)rec + 0xC) = 0x1F4; /* PS1-layout: halfword over f0C/f0D */
    rec->state++;
}

StgFx *func_801185BC(u32, s16, s16, s16, u8);
extern u32 D_80122450;
extern u32 D_80122454;

/* Decrements the halfword at offset 0xC; when it reaches 0 it is set to 0x80, the results of func_801185BC(record, +-0x14A, 0xA, 0x244, 0)
 * are stored (as addresses) in D_80122450 and D_80122454, and state is incremented. Every call adds 0xFFFCF8B0 to f20. */
void func_80104544(StgRec *rec) {
    s32 t;

    t = *(u16 *)((u8 *)rec + 0xC) - 1; /* PS1-layout: halfword over f0C/f0D */
    STG_SET_BYTE_PAIR_HALF(rec->f0C, rec->f0D, t);
    if ((s16)t == 0) {
        STG_SET_BYTE_PAIR(rec->f0C, rec->f0D, 0x80, 0);
        D_80122450 = PS1_A(func_801185BC(PS1_A(rec), 0x14A, 0xA, 0x244, 0));
        D_80122454 = PS1_A(func_801185BC(PS1_A(rec), -0x14A, 0xA, 0x244, 0));
        rec->state++;
    }
    rec->f20 += 0xFFFCF8B0;
}

/* Decrements the halfword at offset 0xC. At 0x1C the records at D_80122450 and D_80122454 get f08 = 2 and the results of
 * func_801185BC(record, +-0x14A, 0xA, 0x244, 1) replace them; at 4 it calls func_801185BC(record, +-0x14A, 0xA, 0x208, 2) twice; at 0 the records
 * at D_80122450 and D_80122454 get f08 = 2 and state is incremented. Every call adds 0xFFFEF8B0 to f20 and 3 to f56. */
void func_801045EC(StgRec *rec) {
    s32 t;

    t = *(u16 *)((u8 *)rec + 0xC) - 1; /* PS1-layout: halfword over f0C/f0D */
    STG_SET_BYTE_PAIR_HALF(rec->f0C, rec->f0D, t);
    if ((s16)t == 0x1C) {
        PS1_P(StgRec, D_80122450)->f08 = 2;
        PS1_P(StgRec, D_80122454)->f08 = 2;
        D_80122450 = PS1_A(func_801185BC(PS1_A(rec), 0x14A, 0xA, 0x244, 1));
        D_80122454 = PS1_A(func_801185BC(PS1_A(rec), -0x14A, 0xA, 0x244, 1));
    }
    if (*(s16 *)((u8 *)rec + 0xC) == 4) { /* PS1-layout */
        func_801185BC(PS1_A(rec), 0x14A, 0xA, 0x208, 2);
        func_801185BC(PS1_A(rec), -0x14A, 0xA, 0x208, 2);
    }
    if (*(s16 *)((u8 *)rec + 0xC) == 0) { /* PS1-layout */
        PS1_P(StgRec, D_80122450)->f08 = 2;
        PS1_P(StgRec, D_80122454)->f08 = 2;
        rec->state++;
    }
    rec->f20 += 0xFFFEF8B0;
    rec->f56 += 3;
}

/* Adds 0xC to f56, then calls func_8002FEA4(record, 0x900, -0xFA, 0). */
void func_80104730(StgRec *rec) {
    rec->f56 = rec->f56 + 0xC;
    func_8002FEA4((u8 *)rec, 0x900, -0xFA, 0);
}

/* Calls func_80030150(the address of +0x1C, the address of +0x14). */
void func_80104764(StgRec *rec) {
    /* the callee reads three words from +0x1C and writes three halfwords from +0x14 */
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
}

extern u32 D_8011BF10[], D_800C4C6C[]; /* D_800C4C6C: main's table of actor addresses */
void func_80053158(u8 *, u8 *);
/* Per-frame wrapper of an st00 actor record (installed through the object table; the caller is not visible in C): copies the fixed-point position
 * and the rotation of the record to their previous-frame copies (fix2, rot2), runs the state handler D_8011BF10[state], then calls func_80053158 with the
 * first entry of main's actor address table D_800C4C6C and the record. Argument: the actor record. No return value. */
void func_8010478C(StgRec *obj) {
    StgMove *m = (StgMove *)obj;

    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    /* codegen: m->rot and m->rot2 are re-read for each word; a cached local pointer costs 36 bytes and a different load order */
    ((u32 *)&m->rot2)[0] = ((u32 *)&m->rot)[0]; /* PS1-layout: the 8-byte block as two aligned words (a StgPos copy would be lwl/lwr) */
    ((u32 *)&m->rot2)[1] = ((u32 *)&m->rot)[1];
    PS1_FN(StgFn, D_8011BF10[obj->state])(obj);
    func_80053158(PS1_P(u8, D_800C4C6C[0]), (u8 *)obj);
}

extern u32 D_8011BF24[];
/* Object step: runs the phase handler D_8011BF24[f09] on obj, the motion update func_80030150, then steps the animation (func_80032488). */
void func_80104808(StgRec *rec) {
    PS1_FN(StgFn, D_8011BF24[rec->f09])(rec);
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    func_80032488(rec);
}

extern u32 D_8011BF2C[];

/* The same wrapper as func_801062EC for the actor slots whose record has no matrix (state handler row D_8011BF2C): after the handler, func_8002C8CC
 * runs only with flag bit 2 of the record, and the effect func_800341BC (0x30, no last argument) only with record flag bit 1 and group flag 4. */
void func_80104864(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgTail348 *s;

    rec->fAD = rec->fAC;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt, rand());
    PS1_FN(StgFn, D_8011BF2C[rec->f08])(rec);
    s = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    if (rec->fAD != *(u8 *)&rec->fAC) {
        func_800322A8((u8 *)rec, *(u8 *)&rec->fAC, 0);
    } else {
        func_80032488(rec);
    }
    if (rec->f00 & 2) {
        func_8002C8CC((u8 *)rec, 0x30, 0x200, 0);
    }
    if ((rec->f00 & 1) && (s->flags & 4)) {
        *(P8 *)((u8 *)s + 0xC) = *(P8 *)((u8 *)rec + 0x180); /* PS1-layout */
        /* PS1-layout: s + 0xC, s + 0x14, u16 at s + 0x8 */
        func_800341BC((u8 *)s + 0xC, 0x30, 0, 0x8000, ((u8 *)rec)[1], (u8 *)s + 0x14, *(u16 *)((u8 *)s + 8) | 0x4880000, 0x800000, 0);
    }
    *(u32 *)((u8 *)s + 0x14) = 0;
}

extern u8 D_8011BF50[];
s32 func_80048E6C(u8 *);
extern u32 D_80098844; /* one word: the per-kind table's address (scalar, user ruling 2026-11-10 question 29) */
void func_80036478(u8 *, u8, u32);
typedef struct { u32 w0, w4; } Stg00Fx; /* the 8 bytes func_800341BC reads and ORs at the object address it is handed (st09 Stg09Obj) */
PS1_LAYOUT(Stg00Fx, 8);

/* Sets an actor slot up from its kind descriptor (D_80098844[f02]): motion, effect state, hit points (byte +8) and colour (byte +0xF
 * for func_80036478 on +0x36C). The halfword pos.w moves to +0x37C and +0x37E = 4. By f03: 0 grounds the record; 1 with its scene flag
 * (+0x37C) clear hides it (f09 = 4, state 0xFF, flag bit 1 off, group flags +0x40 set and 2, 4 off); 1 with the flag set and any other
 * value ground it. */
void Stg_kind_actor_init(StgRec *actor) {
    s32 hit_points;
    Stg00Fx *effect;

    actor->f54 = 0;
    actor->f58 = 0;
    STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0);
    actor->f00 |= 2;
    func_8002F9C4((u8 *)actor, NULL);
    actor->f158 = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    actor->sub.flags = 0xE;
    STG_SET_HALF_PAIR(actor->sub.f4, actor->sub.f6, 0, 0);
    STG_SET_HALF_PAIR(actor->f350, actor->f352, 0, 0);
    effect = (Stg00Fx *)((u8 *)actor + 0x35C); /* PS1-layout: the effect object at +0x35C (both words cleared), handed to func_800341BC elsewhere */
    effect->w0 = 0;
    effect->w4 = 0;
    func_80036478((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
    actor->f37E = 4;
    actor->f37C = actor->pos.w;
    actor->pos.w = 0;
    /* Read the current kind again after the effect initializer can change it. */
    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
    actor->f78 = PS1_A(D_8011BF50);
    actor->f10 = 0;
    actor->f6E = hit_points;
    actor->fB0 = hit_points;
    actor->fB2 = hit_points;
    switch (actor->f03) {
    case 0:
        actor->pos.y = func_80048E6C((u8 *)actor);
        actor->f20 = (u32)(s32)actor->pos.y << 16;
        actor->f08 = 1;
        actor->f09 = 0;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        func_800322A8((u8 *)actor, 0, 0);
        break;
    case 1:
        if (Sce_flag_test((u16)actor->f37C) == 0) {
            actor->f08 = 1;
            actor->f09 = 4;
            actor->state = 0xFF;
            actor->f0B = 0;
            actor->f00 &= 0xFD;
            func_800322A8((u8 *)actor, 0, 0);
            actor->sub.flags = (actor->sub.flags | 0x40) & 0xFFF9;
            break;
        }
        /* fall through */
    default:
        actor->pos.y = func_80048E6C((u8 *)actor);
        actor->f20 = (u32)(s32)actor->pos.y << 16;
        actor->f08 = 1;
        actor->f09 = 1;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        func_800322A8((u8 *)actor, 0, 0);
        actor->f66 = 0;
        break;
    }
    actor->f15E = 0x4210;
}

extern u32 D_8011BF38[];
s32 func_8003648C(void *, u8 *);
void func_80047148(void *, void *);

/* Per-frame update; s is the group at +0x348. When s->flags has mask 0x20: func_8003648C(the address of +0x36C, rec) non-zero sets mask 0x10 of s->flags, zero clears it. Mask 2: Stg_slot_hit_reaction(rec). Then calls D_8011BF38[f09](rec). Mask 1: switch on f09: 4 and 5 set f09 = 3; 3 with mask 0x10 set sets f09 = 2; 3 without it and any other value call Stg_react_pick_weighted(rec); then the halfword over state and f0B = 0 and mask 1 is cleared. Whatever the flags, the halfword at s+0xA, when non-zero, is decremented. Mask 0x80: decrements the halfword at s+0x36; below 0, func_80031618() gives fx and, when non-null, kind = 5, f2 = 0x80, f3 = 0x41, f38 = pos; then, whether or not fx is null, func_80031824(rec), func_80047148(rec, rec+0x180) and func_8001A050(0xA1, rec+0x180). */
void func_80104BE4(StgRec *rec) {
    StgTail348 *s = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    StgFx *fx;

    if (s->flags & 0x20) {
        if (func_8003648C((u8 *)rec + 0x36C, (u8 *)rec) != 0) { /* PS1-layout */
            s->flags |= 0x10;
        } else {
            s->flags &= 0xFFEF;
        }
    }
    if (s->flags & 2) {
        Stg_slot_hit_reaction(rec);
    }
    PS1_FN(StgFn, D_8011BF38[rec->f09])(rec); /* reread, not cached in a local: a local is 33 differing lines (formlint) */
    if (s->flags & 1) {
        switch (rec->f09) {
        case 4:
            rec->f09 = 3;
            break;
        case 5:
            rec->f09 = 3;
            break;
        case 3:
            if (s->flags & 0x10) {
                rec->f09 = 2;
                break;
            }
            /* fall through */
        default:
            Stg_react_pick_weighted(rec);
            break;
        }
        ((StgStateHw *)rec)->state_f0B = 0;
        s->flags &= 0xFFFE;
    }
    if (*(s16 *)((u8 *)s + 0xA) != 0) {
        *(s16 *)((u8 *)s + 0xA) -= 1; /* PS1-layout */
    }
    if (s->flags & 0x80) {
        *(u16 *)((u8 *)s + 0x36) -= 1; /* PS1-layout */
        if (*(s16 *)((u8 *)s + 0x36) < 0) {
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x41;
                fx->f38 = rec->pos;
            }
            func_80031824((u8 *)rec);
            func_80047148(rec, (u8 *)rec + 0x180); /* PS1-layout */
            func_8001A050(0xA1, (StgPos *)((u8 *)rec + 0x180)); /* PS1-layout */
        }
    }
}

/* State 2 of the kind actor's table (slot 0 Stg_kind_actor_init): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void Stg_kind_actor_release(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* State 0 of the kind actor's f09 table (st00 D_8011BF38; the update calls it each frame). Waits: sets animation 0, the group
 * counter +0x4 = 0x3C and f350 = 0, clears group flag 0x20, then counts +0x4 down and sets group flag 1 (state done; the update
 * picks the next state) once it is below 0. */
void Stg_kind_actor_wait(StgRec *rec) {
    StgSub *sub = &rec->sub;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 0;
        sub->f4 = 0x3C;
        rec->f350 = 0;
        sub->flags &= 0xFFDF;
        /* fallthrough */
    case 1:
        sub->f4--;
        if (sub->f4 < 0) {
            sub->flags |= 1;
        }
        break;
    }
}

/* Switch on state. 0: state = 1, fAC = 1, f44 = 0x30, f4C = 4, sub.f4 = 0x32, the halfword at +0x34E = 0x19, f350 = 0 and clears mask 0x20 of sub.flags; falls into 1. 1: decrements sub.f6; below 0 it is reset to 0x19 and f44 to 0x30. f56 = (f56 + f66) & 0xFFF. func_8002FEA4(rec, f44, 0, 0), f44 += f4C, hit = func_8004B414(rec), pos.y = func_80048E6C(rec), f20 = pos.y << 16. Mask 0xF00 of hit turns f56 by 0x800 and restores pos and fix from pos2 and fix2. With d = pos.y - pos2.y: d at or above 0x21 restores pos and fix, sets f09 = 4, clears the halfword at +0x0A and returns; otherwise pos2.y - pos.y at or above 0x21 turns f56 by 0x800 and restores pos and fix. Then decrements sub.f4 and sets mask 1 of sub.flags once it is below 0. */
void func_80104E64(StgRec *rec) {
    StgSub *sub = &rec->sub;
    s32 hit;
    s32 h;
    s32 d;
    s32 y;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 1;
        rec->f44 = 0x30;
        rec->f4C = 4;
        sub->f4 = 0x32;
        *(s16 *)((u8 *)rec + 0x34E) = 0x19; /* PS1-layout */
        rec->f350 = 0;
        sub->flags &= 0xFFDF;
        /* fallthrough */
    case 1:
        sub->f6--;
        if (sub->f6 < 0) {
            sub->f6 = 0x19;
            rec->f44 = 0x30;
        }
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
        rec->f44 += rec->f4C;
        hit = func_8004B414((u8 *)rec);
        h = func_80048E6C((u8 *)rec);
        rec->pos.y = h;
        rec->f20 = (u32)(s32)h << 16;
        if (hit & 0xF00) {
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        y = rec->pos.y;
        d = y - ((StgMove *)rec)->pos2.y;
        if (d >= 0x21) {
        ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
        ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 4;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            return;
        }
        if (d >= 0 ? d >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) { /* |d| > 0x20; the first test above already took the positive side */
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        sub->f4--;
        if (sub->f4 < 0) {
            sub->flags |= 1;
        }
        break;
    }
}

/* A state handler of an actor slot whose group sits at +0x348 (the twin of func_80104E64, which turns by a fixed step: this one chases the player; byte +0xA is the phase, 0 falls into 1).
 * Phase 0 sets +0xAC = 2, the heading step +0x44 = 0x100 (+0x4C = 0x10 added to it each frame), the group's +0x4 = 0xC and +0x8 = 0. Phase 1 counts +0x4 down (below 0: +0x44 = 0x100 and
 * +0x4 = 0xC again), turns +0x56 by func_80031BEC's angle toward the player (limit 0x30), moves the record by the byte +0xA6 (func_8002FEA4) and takes the height +0x16 from
 * func_80048E6C. func_8004B414 with bits 0xF00 turns the record round (+0x56 += 0x800) and restores the motion block from its second copy. A height more than 0x20 above +0x2E
 * restores it again and sends the record to +0x9 = 4 (+0xA, +0xB = 0, animation +0xAC = +0xAD); more than 0x20 below it turns the record round. Then, with +0x80 at most 0x1E847 and the
 * player inside the two windows of func_80031DCC (0x40 around +0x56, 0x400 around the player's yaw), the record goes to +0x9 = 5 (the same way); else, unless group flag 0x10 is set,
 * group flag 1 is set and 0x20 cleared. */
void func_801050E8(StgRec *rec) {
    StgSub *sub = &rec->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 step;
    s32 hit;
    s32 h;
    s32 d;
    s32 y;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 2;
        rec->f44 = 0x100;
        rec->f4C = 0x10;
        sub->f4 = 0xC;
        rec->f350 = 0;
        /* fallthrough */
    case 1:
        sub->f4--;
        if (sub->f4 < 0) {
            rec->f44 = 0x100;
            sub->f4 = 0xC;
        }
        step = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x30);
        rec->f56 = (rec->f56 + step) & 0xFFF;
        func_8002FEA4((u8 *)rec, (u8)rec->fA6, 0, 0); /* lbu: the byte unsigned (fA6 is s8) */
        rec->f44 += rec->f4C;
        hit = func_8004B414((u8 *)rec);
        h = func_80048E6C((u8 *)rec);
        rec->pos.y = h;
        rec->f20 = (u32)(s32)h << 16;
        if (hit & 0xF00) {
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        y = rec->pos.y;
        d = y - ((StgMove *)rec)->pos2.y;
        if (d >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 4;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->fAC = rec->fAD;
            break;
        }
        if (d >= 0 ? d >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) { /* |d| > 0x20; the first test above already took the positive side */
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        if ((u32)rec->f80 <= 0x1E847 && func_80031DCC((VECTOR *)&((StgMove *)rec)->fix, rec->f56, 0x40, (VECTOR *)&pl->fix, pl->rot.y, 0x400) != 0) {
            rec->f09 = 5;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->fAC = rec->fAD;
        } else if (!(sub->flags & 0x10)) {
            sub->flags = (sub->flags | 1) & 0xFFDF;
        }
        break;
    }
}
