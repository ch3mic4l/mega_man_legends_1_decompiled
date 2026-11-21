#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "stage_id.h"
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_8010BCC8(StgRec *arg0);
void func_8001EC0C(void);
void func_8001F070(void);
void func_80031988(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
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
s32 Stg_turn_pick_weighted(StgRec *arg0);
void func_80105D20(StgRec *arg0);
void func_801063A4(StgRec *arg0);
u8 *func_80031618(void);
s32 func_8004B414(u8 *rec);
void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);
void func_80106424(StgRec *arg0);
extern u8 D_8011DF08[];
s32 func_80106C44(StgRec *arg0);
void func_80051B68(u8 *, s32, s32, u32);
extern u32 D_8011DF18[];
void func_801076FC(StgRec *arg0);
extern u32 D_8011DF34[];
void func_80107CDC(ObjHdr *h);
void func_80108098(StgRec *h);
void func_80063BC8(s32 a, s32 b, s32 c, s32 d);
extern s32 D_80098A58;
void Stg_step_husband_dialogue_cue(StgRec *arg0);
void func_80108C70(u8 *arg0);
extern u8 D_8011DFB8[];
s32 Stg_react_pick_weighted(StgRec *arg0);
extern u32 D_8011DFBC[];
typedef void StgFnV1(StgRec *, s32);
void func_80109ED4(ObjHdr *h);
s32 func_8003648C(void *arg0, u8 *arg1);
extern u32 D_8011DFC4[];
typedef void StgU8Fn(u8 *);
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
s32 func_80048E6C(u8 *rec);
extern u32 D_8011E07C[];
void func_8010CAB4(StgRec *arg0);
void func_8010CC98(StgRec *arg0);
void func_8010D2FC(u8 *arg0);
extern u32 D_8011E09C[];
void Stg_actor_run(ObjHdr *h);
extern u32 D_8011E0D8[];
void func_8010DED8(StgRec *arg0);
void func_8010E248(StgRec *);
void func_8010E2C8(StgRec *);
void func_8010E208(StgRec *arg0);
void func_8010E3B0(StgRec *arg0);
void func_8010E460(StgRec *arg0);
s32 Stg_enemy_hit_step(StgRec *);
extern u32 D_8011E110[];
void func_8010EA34(StgRec *arg0);
s8 func_8010FA68();
extern u32 D_8011E128[];
void func_8010EDD4(StgRec *arg0);
extern u32 D_8011E134[];
void Stg_ground_obj_mode5_run(StgRec *arg0);
void func_8003346C(u8 *arg0);
void func_80033A28(u8 *arg0);
extern u32 D_8011E154[];
void func_8010FBB8(ObjHdr *h);
void func_8005D6E8(u8 *);
s32 func_80112918(StgRec *);
void func_8001DA8C(u32 n);
extern u32 D_8011E168[];
extern s8 Game_stage;
void func_80110018(StgRec *arg0);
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
extern u16 D_8011E25C[];
s32 func_80031E60(VECTOR *a, s32 base1, s32 w1, VECTOR *b, s32 base2, s32 w2);
void func_8003187C(u8 *arg0);
/* State handler of an actor with two linked objects (the sub-record at +0x4E0 holds a frame countdown at +4 and the addresses of the linked objects at +0x34 and
 * +0x38). States 0 and 1 count 0x12 frames down and, every fourth frame, make an effect (kind 5) at the position of the next of the vectors at +0x180: the heading
 * is turned by an entry of D_8011E25C, func_8002FEA4 moves the actor to that vector, the moved position goes to the effect and the actor's position, motion and
 * heading are put back. State 2 counts 4 more frames and sets six byte slots (+0xFB + 4 * i, i = 6..11) to -1. State 3 calls func_8002FEA4 with the angle step f46 (which
 * grows by f4E) while the height sinks by 0x46; when func_8004B414 reports bit 12 it clears bit 1 of the flags, asks func_80031E60 for a turn result, sets byte +9 of
 * each linked object that is not flagged (1 or 2), clears their state halfwords, makes up to six effects (one per vector) and moves to state 4. State 4 waits until bit 0
 * of byte +0xE is set on both linked objects, then calls func_8005D6E8, func_8003187C and func_800318D8 (on the actor and on each linked object) and func_80047228. */
void func_80111650(StgRec *actor) {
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
                actor->f56 = (actor->f56 + D_8011E25C[actor->f0B]) & 0xFFF;
                actor->pos = *(StgPos *)&actor->f180[actor->f0B];
                func_8002FEA4((u8 *)actor, 0xB40, 0, 0);
                effect->f38 = actor->pos;
                actor->pos = saved_pos;
                ((StgMove *)actor)->fix = saved_fix;
                actor->f56 = (actor->f56 - D_8011E25C[actor->f0B]) & 0xFFF;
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

#include "distbyte.h"
extern s16 D_8011E268[3];


/* Sequence handler on the +0x4E0 sub-record (countdown in its f04). State 0 sets fAC = 0xB, count 0xD, sound 0xBF at the position. State 1: when the count runs out, f09 = 3 and the state halfword cleared on the two records at sub f34 and f38, count 0xA. State 2: then fAC + 1, count 0x14, sound 0xC0. State 3: at count 3 it creates three effect records (kind 5, f2 = 0x80, f3 = 0x42, positions from func_8002FEA4 with D_8011E268[i]), then func_800398F8(0x1E, 0x7D0, 0x1388) and sound 0xC1; at the end state 4 (count 0xA). State 4: then fAC + 1, count 0xF. State 5: when the count runs out, sub f00 |= 1. */
void func_80111B08(StgRec *r) {
    StgSeq4E0 *t;
    StgFx *fx;
    s32 i;

    t = (StgSeq4E0 *)((u8 *)r + 0x4E0); /* PS1-layout: sub-record behind the record */
    switch (r->state) {
    case 0:
        r->state = 1;
        r->fAC = 0xB;
        t->f04 = 0xD;
        t->f08 = 0;
        func_8001A050(0xBF, &r->pos);
        /* fallthrough */
    case 1:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        r->state = 2;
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
        r->state = 3;
        r->fAC = r->fAC + 1;
        t->f04 = 0x14;
        func_8001A050(0xC0, &r->pos);
        /* fallthrough */
    case 3:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 < 0) {
            r->state = 4;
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
                    func_8002FEA4((u8 *)r, D_8011E268[i], 0, 0);
                    fx->f38 = ((StgMove *)r)->pos;
                    ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
                    ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
                }
            }
            func_800398F8(0x1E, 0x7D0, 0x1388, (s16 *)&r->pos);
            func_8001A050(0xC1, &r->pos);
        }
        break;
    case 4:
    count_pause: /* case 4, also entered from case 3 once its countdown runs out */
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        r->state = 5;
        r->fAC = r->fAC + 1;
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

extern s16 D_8011E270[3];

/* Same sequence as func_80111B08 with three differences: the effect records also get f0D = 2, they use the table D_8011E270, and in state 5 the end action differs. When the count runs out there: f80 (as unsigned) <= 0xC7FFF gives f09 = 3, f0D = 0xD; otherwise f09 = 0xA, f0D = 8. Either way the state halfword is cleared and fAC is rewritten with the value read from fAD. */
void func_80111DC0(StgRec *r) {
    StgSeq4E0 *t;
    StgFx *fx;
    s32 i;
    s32 prev;

    t = (StgSeq4E0 *)((u8 *)r + 0x4E0); /* PS1-layout: sub-record behind the record */
    switch (r->state) {
    case 0:
        r->state = 1;
        r->fAC = 0xB;
        t->f04 = 0xD;
        t->f08 = 0;
        func_8001A050(0xBF, &r->pos);
        /* fallthrough */
    case 1:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        r->state = 2;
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
        r->state = 3;
        r->fAC = r->fAC + 1;
        t->f04 = 0x14;
        func_8001A050(0xC0, &r->pos);
        /* fallthrough */
    case 3:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 < 0) {
            r->state = 4;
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
                    func_8002FEA4((u8 *)r, D_8011E270[i], 0, 0);
                    fx->f38 = ((StgMove *)r)->pos;
                    ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
                    ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
                }
            }
            func_800398F8(0x1E, 0x7D0, 0x1388, (s16 *)&r->pos);
            func_8001A050(0xC1, &r->pos);
        }
        break;
    case 4:
    count_pause: /* case 4, also entered from case 3 once its countdown runs out */
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        r->state = 5;
        r->fAC = r->fAC + 1;
        t->f04 = 0xF;
        /* fallthrough */
    case 5:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 < 0) {
            if ((u32)r->f80 <= 0xC7FFF) {
                prev = r->fAD; /* read in each arm, as the original loads it before the stores */
                r->f09 = 3;
                r->f0D = 0xD;
            } else {
                prev = r->fAD;
                r->f09 = 0xA;
                r->f0D = 8;
            }
            ((StgStateHw *)r)->state_f0B = 0;
            r->fAC = prev;
        }
        break;
    }
}

s32 func_80031DCC(VECTOR *a, s32 base1, s32 w1, VECTOR *b, s32 base2, s32 w2);

/* The sub-record at 0x4E0 of the actors func_801120A8 and func_8011243C step (PS1-layout: only the fields seen): a flag halfword, a frame countdown, a halfword set
 * at the end, and the addresses of two linked objects (StgRec) and a halfword after them. */
typedef struct {
    u16 f00;        /* 0x00 */
    u8 pad02[0x2];
    u16 f04;        /* 0x04 */
    u16 f06;        /* 0x06 */
    s16 f08;        /* 0x08 */
    u8 pad0A[0x2A];
    u32 f34;        /* 0x34, address of an object (a StgRec) */
    u32 f38;        /* 0x38, address of an object (a StgRec) */
    u16 f3C;        /* 0x3C (the type is padded to 0x40) */
} StgSeqDoor;
PS1_LAYOUT(StgSeqDoor, 0x40);

/* Sequence handler on the +0x4E0 sub-record (countdown in its f04). State 0: fAC = 6, count 0x32, mask 4 cleared in sub f00, sound 0xC3. State 1: when the count runs out, state 2 (fAC + 1, count 0x14); otherwise func_80031DCC (record vs player position, range 0x100, with f56 and the player's rot.y) == 0 goes to state 4 (fAC = 9, count 0xB), and at count 8 the records at sub f34/f38 get f09 = 4 unless their f0E mask 1 is set, state halfword cleared, sound 0xC4. State 2: at count 0 with f0E mask 5 set on both records, state 3 (count 0xA, mask 4 cleared on both); the count steps down otherwise. State 3: same with mask 3, then state 4 (count 0xB, mask 2 cleared); with the count 0 but the masks not set, f0E |= 8 on both. State 4: when the count runs out, func_80031DCC with range 0x80 nonzero gives f09 = 2, otherwise f09 = 3, f0D = 2; state halfword cleared, sub f06 = 0x3C, sub f00 |= 4. */
void func_801120A8(StgRec *r) {
    StgSeqDoor *seq;
    PL_WORK *pl;

    seq = (StgSeqDoor *)((u8 *)r + 0x4E0); /* PS1-layout: sub-record behind the record */
    pl = (PL_WORK *)D_800B51B0;
    switch (r->state) {
    case 0:
        r->state = 1;
        r->fAC = 6;
        seq->f04 = 0x32;
        seq->f08 = 0;
        seq->f00 &= 0xFFFB;
        func_8001A050(0xC3, &r->pos);
    case 1:
        seq->f04 = seq->f04 - 1;
        if ((s16)seq->f04 < 0) {
            r->state = 2;
            r->fAC = r->fAC + 1;
            seq->f04 = 0x14;
            /* falls through: state 1 ends by running state 2's code */
        } else {
            if (func_80031DCC((VECTOR *)((u8 *)r + 0x1C) /* PS1-layout: the 16-byte view from +0x1C of the record */, r->f56, 0x100, (VECTOR *)((u8 *)pl + 0x1C) /* PS1-layout: the same view of the player */, pl->rot.y, 0x800) == 0) {
                r->state = 4;
                r->fAC = 9;
                seq->f04 = 0xB;
                break;
            }
            if ((s16)seq->f04 == 8) {
                StgRec *obj;

                obj = PS1_P(StgRec, seq->f34);
                if (!(obj->f0E & 1)) {
                    obj->f09 = 4;
                }
                obj = PS1_P(StgRec, seq->f38);
                if (!(obj->f0E & 1)) {
                    obj->f09 = 4;
                }
                ((StgStateHw *)PS1_P(StgRec, seq->f34))->state_f0B = 0;
                ((StgStateHw *)PS1_P(StgRec, seq->f38))->state_f0B = 0;
                func_8001A050(0xC4, &r->pos);
            }
            break;
        }
    case 2:
        if ((s16)seq->f04 != 0) { /* (s16): the original tests the countdown with lh; without the cast it is lhu (1 differing line) */
            goto count_down; /* the countdown step is shared by states 2 and 3 */
        }
        if ((PS1_P(StgRec, seq->f34)->f0E & 5) && (PS1_P(StgRec, seq->f38)->f0E & 5)) {
            r->state = 3;
            r->fAC = r->fAC + 1;
            seq->f04 = 0xA;
            *(s8 *)&PS1_P(StgRec, seq->f34)->f0E &= ~4; /* s8 view of the byte: with u8 the mask folds into andi 0xFB, the original loads -5 into a register */
            *(s8 *)&PS1_P(StgRec, seq->f38)->f0E &= ~4;
            /* falls through: state 2 ends by running state 3's code */
        } else {
            if ((s16)seq->f04 != 0) { /* tested again here, as the original does; (s16) for lh, the plain u16 test is 1 differing line */
                goto count_down;
            }
            break;
        }
    case 3:
        if ((s16)seq->f04 != 0) {
            goto count_down;
        }
        if ((PS1_P(StgRec, seq->f34)->f0E & 3) && (PS1_P(StgRec, seq->f38)->f0E & 3)) {
            r->state = 4;
            r->fAC = r->fAC + 1;
            seq->f04 = 0xB;
            *(s8 *)&PS1_P(StgRec, seq->f34)->f0E &= ~2; /* s8 view of the byte, as above (the original loads -3 into a register) */
            *(s8 *)&PS1_P(StgRec, seq->f38)->f0E &= ~2;
            /* falls through: state 3 ends by running state 4's code */
        } else {
            if ((s16)seq->f04 != 0) { /* tested again here, as the original does; (s16) for lh, the plain u16 test is 1 differing line */
count_down:
                seq->f04 = seq->f04 - 1;
                break;
            }
            PS1_P(StgRec, seq->f34)->f0E |= 8;
            PS1_P(StgRec, seq->f38)->f0E |= 8;
            break;
        }
    case 4:
        seq->f04 = seq->f04 - 1;
        if ((s16)seq->f04 < 0) {
            if (func_80031DCC((VECTOR *)((u8 *)r + 0x1C) /* PS1-layout: the 16-byte view from +0x1C of the record */, r->f56, 0x80, (VECTOR *)((u8 *)pl + 0x1C) /* PS1-layout: the same view of the player */, pl->rot.y, 0x800) != 0) {
                r->f09 = 2;
            } else {
                r->f09 = 3;
                r->f0D = 2;
            }
            ((StgStateHw *)r)->state_f0B = 0; /* the state byte and the byte after it cleared as one halfword */
            seq->f06 = 0x3C;
            seq->f00 |= 4;
        }
        break;
    }
}

/* Same sequence as func_801120A8 (states 0 to 3 identical). Only the end of state 4 differs: when the count runs out it sets f09 = 0xA, f0D = 8 without the proximity test, clears the state halfword, sub f06 = 0x3C, sub f3C = 0x78, sub f00 |= 4. */
void func_8011243C(StgRec *r) {
    StgSeqDoor *seq;
    PL_WORK *pl;

    seq = (StgSeqDoor *)((u8 *)r + 0x4E0); /* PS1-layout: sub-record behind the record */
    pl = (PL_WORK *)D_800B51B0;
    switch (r->state) {
    case 0:
        r->state = 1;
        r->fAC = 6;
        seq->f04 = 0x32;
        seq->f08 = 0;
        seq->f00 &= 0xFFFB;
        func_8001A050(0xC3, &r->pos);
    case 1:
        seq->f04 = seq->f04 - 1;
        if ((s16)seq->f04 < 0) {
            r->state = 2;
            r->fAC = r->fAC + 1;
            seq->f04 = 0x14;
            /* falls through: state 1 ends by running state 2's code */
        } else {
            if (func_80031DCC((VECTOR *)((u8 *)r + 0x1C) /* PS1-layout: the 16-byte view from +0x1C of the record */, r->f56, 0x100, (VECTOR *)((u8 *)pl + 0x1C) /* PS1-layout: the same view of the player */, pl->rot.y, 0x800) == 0) {
                r->state = 4;
                r->fAC = 9;
                seq->f04 = 0xB;
                break;
            }
            if ((s16)seq->f04 == 8) {
                StgRec *obj;

                obj = PS1_P(StgRec, seq->f34);
                if (!(obj->f0E & 1)) {
                    obj->f09 = 4;
                }
                obj = PS1_P(StgRec, seq->f38);
                if (!(obj->f0E & 1)) {
                    obj->f09 = 4;
                }
                ((StgStateHw *)PS1_P(StgRec, seq->f34))->state_f0B = 0;
                ((StgStateHw *)PS1_P(StgRec, seq->f38))->state_f0B = 0;
                func_8001A050(0xC4, &r->pos);
            }
            break;
        }
    case 2:
        if ((s16)seq->f04 != 0) { /* (s16): the original tests the countdown with lh; without the cast it is lhu (1 differing line) */
            goto count_down; /* the countdown step is shared by states 2 and 3 */
        }
        if ((PS1_P(StgRec, seq->f34)->f0E & 5) && (PS1_P(StgRec, seq->f38)->f0E & 5)) {
            r->state = 3;
            r->fAC = r->fAC + 1;
            seq->f04 = 0xA;
            *(s8 *)&PS1_P(StgRec, seq->f34)->f0E &= ~4; /* s8 view of the byte: with u8 the mask folds into andi 0xFB, the original loads -5 into a register */
            *(s8 *)&PS1_P(StgRec, seq->f38)->f0E &= ~4;
            /* falls through: state 2 ends by running state 3's code */
        } else {
            if ((s16)seq->f04 != 0) { /* tested again here, as the original does; (s16) for lh, the plain u16 test is 1 differing line */
                goto count_down;
            }
            break;
        }
    case 3:
        if ((s16)seq->f04 != 0) {
            goto count_down;
        }
        if ((PS1_P(StgRec, seq->f34)->f0E & 3) && (PS1_P(StgRec, seq->f38)->f0E & 3)) {
            r->state = 4;
            r->fAC = r->fAC + 1;
            seq->f04 = 0xB;
            *(s8 *)&PS1_P(StgRec, seq->f34)->f0E &= ~2; /* s8 view of the byte, as above (the original loads -3 into a register) */
            *(s8 *)&PS1_P(StgRec, seq->f38)->f0E &= ~2;
            /* falls through: state 3 ends by running state 4's code */
        } else {
            if ((s16)seq->f04 != 0) { /* tested again here, as the original does; (s16) for lh, the plain u16 test is 1 differing line */
count_down:
                seq->f04 = seq->f04 - 1;
                break;
            }
            PS1_P(StgRec, seq->f34)->f0E |= 8;
            PS1_P(StgRec, seq->f38)->f0E |= 8;
            break;
        }
    case 4:
        seq->f04 = seq->f04 - 1;
        if ((s16)seq->f04 < 0) {
            r->f09 = 0xA;
            r->f0D = 8;
            ((StgStateHw *)r)->state_f0B = 0; /* the state byte and the byte after it cleared as one halfword */
            seq->f06 = 0x3C;
            seq->f3C = 0x78;
            seq->f00 |= 4;
        }
        break;
    }
}

extern s16 D_8011E238[];
extern s16 D_8011E23A;
extern s16 D_8011E23C;
extern s16 D_8011E23E;
extern s16 D_8011E244[];
extern s16 D_8011E246;
extern s16 D_8011E248;
extern s16 D_8011E24A;
extern u8 D_8011E1C8[];
extern u8 D_8011E1F8[];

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

/* States 0 and 1 only. State 0: state = 1, fAC = 0, sub f08 = 0. State 1: tests the player's pos.x/pos.z against two rectangles (x, z, width, height as u16 at D_8011E238 and D_8011E244, unsigned offset compares). On a hit in either: f09 = 9, state = 1, fAC = 2, sub f04 = 0x20, mask 4 cleared in sub flags. First rectangle: f56 = 0, sub f3E = 3, sub f40 = rectangle address - 0x70. Second: pos.z += 0x200 (f24 rebuilt from it), f56 = 0x800, sub f3E = 1, sub f40 = rectangle address - 0x4C. */
void func_801127A4(StgRec *r) {
    PL_WORK *pl;
    u32 st = r->state; /* read before the player pointer is formed (matching: the plain switch (arg0->state) loads it after) */
    s16 *r1; /* the rectangle's address is formed in each test (matching: it is also the base of the table address stored below) */
    s16 *r2;
    s32 dx; /* both offsets are computed before the first test (matching order) */
    s32 dz;
    Stg4E0View *sub = (Stg4E0View *)((u8 *)r + 0x4E0); /* PS1-layout */

    pl = (PL_WORK *)D_800B51B0;
    switch (st) {
    case 0:
        r->state = 1;
        r->fAC = 0;
        sub->f08 = 0;
        /* fall through */
    case 1:
        r1 = D_8011E238;
        /* `pl->pos.x` is read 2 times: cached in a local it gives 65 differing lines (372 -> 388 B) (formlint) */
        dx = pl->pos.x - *r1;
        /* `pl->pos.z` is read 2 times: cached in a local it gives 69 differing lines (372 -> 388 B) (formlint) */
        dz = pl->pos.z - D_8011E23A;
        if ((u32)dx < (u32)D_8011E23C && (u32)dz < (u32)D_8011E23E) {
            r->f09 = 9;
            r->state = 1;
            r->fAC = 2;
            sub->f04 = 0x20;
            sub->flags &= 0xFFFB;
            r->f56 = 0;
            sub->f3E = 3;
            sub->f40 = PS1_A(r1) - 0x70 /* PS1-layout: the table D_8011E1C8, 0x70 bytes before the rectangle */;
            return;
        }
        r2 = D_8011E244;
        dx = pl->pos.x - *r2;
        dz = pl->pos.z - D_8011E246;
        if ((u32)dx < (u32)D_8011E248 && (u32)dz < (u32)D_8011E24A) {
            r->f09 = 9;
            r->state = 1;
            r->fAC = 2;
            r->pos.z += 0x200;
            r->f24 = (u32)(u16)r->pos.z << 0x10;
            sub->f04 = 0x20;
            sub->flags &= 0xFFFB;
            r->f56 = 0x800;
            sub->f3E = 1;
            sub->f40 = PS1_A(r2) - 0x4C /* PS1-layout: the table D_8011E1F8, 0x4C bytes before the rectangle */;
        }
        return;
    }
}


extern u32 D_8009884C;
s32 func_80042208(void);

#define HIT_TAB_BYTE9(rec) (PS1_P(u8, *PS1_P(u32, D_8009884C + (rec)->f02 * 4))[(rec)->f03 * 0x10 + 9]) /* PS1-layout: byte +9 of the 16-byte entry (f03) of the table (f02) */

/* Hit step on the sub-record at +0x4E0; dmg is the low 24 bits of its f14. With a bit of mask 0x18000000: fB2 = f6E,
 * f6E -= dmg; at f6E <= 0, f09 = 4 when Game_stage != STAGE_OPENING_RUIN, else f6E stays 0 or 1 by func_80042208. func_8001A050 (0xA0 or
 * 0xA2) on pos, by dmg and f0A against 4 * byte 9 of the hit table entry; f15E = 0x7FFF and byte 0xE of the objects at
 * f34 and f38 gets mask 0x20. Without those bits: func_8001A050 (0xA3). Returns 1. */
s32 func_80112918(StgRec *r) {
    StgSeq4E0 *t = (StgSeq4E0 *)((u8 *)r + 0x4E0); /* PS1-layout: sub-record behind the record */
    u32 w;
    s32 dmg;
    s32 nhp;
    s32 lim;
    s32 id;

    w = t->f14;
    dmg = w & 0x00FFFFFF; /* the damage in the low 24 bits (not an OT link) */
    if (dmg != 0) {
        if (w & 0x18000000) {
            r->fB2 = r->f6E;
            r->f6E -= dmg;
            nhp = r->f6E;
            if (nhp <= 0) {
                if (Game_stage != STAGE_OPENING_RUIN) {
                    r->f6E = 0;
                    t->f00 = (t->f00 & 0xFFFD) | 4;
                    dmg = HIT_TAB_BYTE9(r);
                    r->f09 = 4;
                    STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
                } else if (func_80042208() != 0) {
                    r->f6E = 0;
                    t->f00 &= 0xFFFD;
                } else {
                    r->f6E = 1;
                }
            }
            if (t->f00 & 4) {
                t->f0A += (dmg < 10) ? 10 : dmg;
                lim = HIT_TAB_BYTE9(r) * 4;
                if ((dmg < lim) && (t->f0A < lim)) {
                    func_8001A050(0xA0, &r->pos);
                } else {
                    func_8001A050(0xA2, &r->pos);
                    r->f09 = 4;
                    STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
                    t->f0A = 0;
                }
            } else {
                lim = HIT_TAB_BYTE9(r) * 4;
                id = 0xA2;
                if (dmg < lim) {
                    id = 0xA0;
                    if (t->f0A >= lim) {
                        id = 0xA2;
                    }
                }
                func_8001A050(id, &r->pos);
            }
            r->f15E = 0x7FFF;
            PS1_P(u8, t->f34)[0xE] |= 0x20; /* PS1-layout: byte +0xE of the linked object */
            PS1_P(u8, t->f38)[0xE] |= 0x20; /* PS1-layout */
        } else {
            func_8001A050(0xA3, &r->pos);
        }
    }
    return 1;
}

void func_80051BAC(u8 *);
extern u32 D_8011E2A8[];

/* Per-frame wrapper: calls the handler D_8011E2A8[f08] with the record; when f03 mask 1 is clear, f0F + 1, and in every case f0F = 0 when it is 6; copies the halfwords at +0x90/+0x92/+0x94 into an 8-byte source and, with f03 mask 1 clear, calls func_800341BC (mode 0x4000 when state != 0, otherwise 0x8000, 0x20, f01, the +0x9C area) and func_80051BAC; ends with func_8002C8CC(0x3C, 0x200, 0).
 * The throwable object's per-frame wrapper: runs its five-entry handler row D_8011CDD8 (slot 0 Stg_throwable_launch). */
void Stg_throwable_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u16 src[4]; /* the 8-byte position source func_800341BC reads: x, y, z and one unwritten halfword */

    PS1_FN(StgFn, D_8011E2A8[rec->f08])(rec);
    if (!(rec->f03 & 1)) {
        rec->f0F++;
    }
    if (*(s8 *)&rec->f0F == 6) {
        rec->f0F = 0;
    }
    src[0] = *(u16 *)((u8 *)rec + 0x90); /* PS1-layout */
    src[1] = *(u16 *)((u8 *)rec + 0x92); /* PS1-layout */
    src[2] = *(u16 *)((u8 *)rec + 0x94); /* PS1-layout */
    PS1_RESIDUE(src[3]);
    if (!(rec->f03 & 1)) {
        /* the call is repeated in each arm: one call with a shared mode local compiles differently */
        if (rec->state != 0) {
            func_800341BC((u8 *)src, 0x20, 0, 0x4000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, 0x08000000, 0, 0x80);
        } else {
            func_800341BC((u8 *)src, 0x20, 0, 0x8000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, 0x08000000, 0, 0x80);
        }
        func_80051BAC((u8 *)rec);
    }
    func_8002C8CC((u8 *)rec, 0x3C, 0x200, 0);
}

void func_80030150(s32 *, s16 *);
/* Six animation frames, each with a pair of texture coordinates. */
extern u16 D_8011E290[12];
extern u16 D_8011E292[];
extern u16 D_8011E278[12];
extern u16 D_8011E27A[];
s32 Stg_throwable_hit_bounce(StgRec *arg0);
/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (D_8011E290 with flag 0x80 of byte +3, else D_8011E278), and starts the motion: Stg_throwable_hit_bounce may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped.
 * The same function as st00's func_8010F47C (identical asm: tools/families.py).
 * Launch state of a throwable object (the handler row's state 0); its hits go to Stg_throwable_hit_bounce. */
void Stg_throwable_launch(StgRec *r) {
    /* unused frame slot shared with the sibling functions Stg_enemy_hit_step, func_8010FC88 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 unused_frame_words[4]; /* unused: the original's frame has these 16 bytes */

    r->f0B = 0;
    r->state = 0;
    r->f0C = 0;
    r->f0E = 0;
    r->f0F = 0;
    r->f7C = 0;
    r->f44 = (u32)(-rsin(r->f64) * r->f9C) >> 4;
    r->f46 = -r->fA0 << 8;
    r->f48 = (u32)(-rcos(r->f64) * r->f9C) >> 4;
    r->f4C = 0;
    r->f50 = 0;
    r->f9C = 0;
    r->f88 = 0x3D48000E;
    r->f4E = 0x200;
    r->f8C = 0x2C808080;
    func_80030150(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values); /* PS1-layout */
    *(s32 *)((u8 *)r + 0x34) = r->f1C - ((u32)r->f44 << 10); /* PS1-layout */
    STG_SET_HALF_PAIR_WORD(r->f38.x, r->f38.y, r->f20);
    STG_SET_HALF_PAIR_WORD(r->f38.z, r->f38.w, r->f24 - ((u32)r->f48 << 10));
    func_80030150(((StgMoveArr *)r)->fix2.values, ((StgMoveArr *)r)->pos2.values); /* PS1-layout */
    r->f78 = 0;
    if (r->f03 & 0x80) {
        /* kept as written: reread `r->f0F` x4 cached in a local changes 34 lines (504 -> 516 B) */
        *((u8 *)r + 0x96) = D_8011E290[*(s8 *)&r->f0F * 2]; /* PS1-layout */
        *((u8 *)r + 0x97) = D_8011E292[*(s8 *)&r->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)r + 0x96) = D_8011E278[*(s8 *)&r->f0F * 2]; /* PS1-layout */
        *((u8 *)r + 0x97) = D_8011E27A[*(s8 *)&r->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)r + 0x98) = 0x20; /* PS1-layout */
    r->f74 = 1;
    r->f00 |= 2;
    if ((s16)Stg_throwable_hit_bounce(r)) { /* kept as written: cast `(s16)` removed changes 2 lines (504 -> 500 B) */
        r->f08 = 3;
        r->f0D = 0;
    }
    *(u16 *)((u8 *)r + 0x90) = r->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x92) = r->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x94) = r->pos.z; /* PS1-layout */
    r->f0E &= 0xFB;
    r->f08++;
}

void Stg_integrate_clamped_velocity(StgRec *arg0);
void func_8011396C(StgRec *arg0, StgFx *arg1);
extern u16 D_8011E278[], D_8011E27A[], D_8011E290[], D_8011E292[];

/* Projectile-style handler reading the hit flags in f9C. Mask 0x20000000: velocity (f44/f46/f48) from the player's rot.y with rsin/rcos, f46 = -0x1000, state = 1. A hit (when mask 0x20000000 is clear: state != 0 with mask 0x1C000000, or state 0 with mask 0x1A000000; with or without that mask: f03 mask 1 clear and f7C != 0) clears f9C, asks func_80031618 for an effect record (func_8011396C only when it gets one), and in any case f00 = 0 and frees the record with func_800318D8. Otherwise (f7C is first set to 0 when f03 mask 1 is set; f9C is cleared in every case): pos and fix copied to pos2/fix2, f8C = 0x2C808080, bytes +0x96/+0x97 looked up by f0F (D_8011E278 pair, or the D_8011E290 pair when f03 mask 0x80 is set), Stg_integrate_clamped_velocity, func_80030150 on both position pairs; Stg_throwable_hit_bounce nonzero (as s16) gives f08 = 3, f0D = 0; then, separately, f0C >= 0x96 (as byte) gives the same, else f0C + 1; the position is stored to +0x90/+0x92/+0x94 (y - 0x10) and byte +0x76 cleared.
 * Slot 1 of the throwable's handler row D_8011E2A8: rests until a hit launches it along the player's heading. */
/* FAKEMATCH(ps1-split, frame-pad, edited body): this kind's halfwords at +0x90/+0x92/+0x94 and bytes at +0x96/+0x97 go into the s32 fields f90/f94 through PS1_SET_WORD_HALF / PS1_SET_WORD_BYTE (UB-class cast stores over other fields, refused 2026-11-04; R1, user 2026-11-19); unused_frame_words are the frame slots of the same-file siblings func_801012B4 / func_801037E4 (frame-pad); the second-column reads index each 12-entry table at frame * 2 + 1 (its real extent, m7-ps1split2fix r1); functest st09_Stg_throwable_idle */
void Stg_throwable_idle(StgRec *rec) {
    /* unused frame slot shared with the sibling functions func_801012B4, func_801037E4 (in this unit): the same 56 B frame, registers saved at
     * sp+40/44/48, unused local area sp+16..39, sp+52..55; cc1 leaves 16 B of that area for the `table[frame * 2 + 1]` reads below
     * (measured: 0x38 with this 8 B array, 0x48 with 24 B), this array the rest */
    s32 unused_frame_words[2]; /* unused: the rest of the original's unused frame area */
    u32 flags = rec->f9C;
    StgFx *fx;
    s16 *yaw; /* the player's heading, held in a pointer: the field read twice directly changes the code */

    if (flags & 0x20000000) {
        yaw = &((PL_WORK *)D_800B51B0)->rot.y;
        rec->f44 = (s32)((u32)-rsin(*yaw) << 5) >> 4;
        rec->f46 = -0x1000;
        rec->f48 = (s32)((u32)-rcos(*yaw) << 5) >> 4;
        rec->state = 1;
        rec->f9C = 0;
    } else if (rec->state != 0) {
        if (!(flags & 0x1C000000)) {
            goto cont;
        }
        goto hit;
    } else if (flags & 0x1A000000) {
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
                func_8011396C(rec, fx);
            }
            rec->f00 = 0;
            func_800318D8((u8 *)rec);
            return;
        }
    } else {
        rec->f7C = 0;
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f8C = 0x2C808080;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 36 lines (628 -> 636 B) */
        PS1_SET_WORD_BYTE(rec->f94, 2, D_8011E290[(s8)rec->f0F * 2]);
        PS1_SET_WORD_BYTE(rec->f94, 3, D_8011E290[(s8)rec->f0F * 2 + 1]);
    } else {
        PS1_SET_WORD_BYTE(rec->f94, 2, D_8011E278[(s8)rec->f0F * 2]);
        PS1_SET_WORD_BYTE(rec->f94, 3, D_8011E278[(s8)rec->f0F * 2 + 1]);
    }
    Stg_integrate_clamped_velocity(rec);
    func_80030150(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    if ((s16)Stg_throwable_hit_bounce(rec)) { /* kept as written: cast `(s16)` removed changes 6 lines (628 -> 624 B) */
        rec->f08 = 3;
        rec->f0D = 0;
    }
    if ((u8)rec->f0C >= 0x96) {
        rec->f08 = 3;
        rec->f0D = 0;
    } else {
        rec->f0C++;
    }
    /* kept as written: reread `rec->f90` x2 cached in a local changes 24 lines (628 -> 640 B) */
    PS1_SET_WORD_HALF(rec->f90, 0, rec->pos.x);
    PS1_SET_WORD_HALF(rec->f90, 1, rec->pos.y - 0x10);
    PS1_SET_WORD_HALF(rec->f94, 0, rec->pos.z);
    rec->f76 = 0;
}

/* Removal step: copies the halfwords at +0x1E/+0x22/+0x26 into pos and the +0x90/+0x92/+0x94 halfwords, f88 = 0x3D48000E, f8C = 0x2C808080, bytes +0x96/+0x97 looked up by f0F (D_8011E278 pair, or D_8011E290 pair when f03 mask 0x80 is set), halfword +0x98 = 0x20, asks func_80031618 for an effect record (func_8011396C only when it gets one), then in any case f00 = 0 and frees the record with func_800318D8.
 * Slot 2 of the throwable's handler row D_8011E2A8: ends the object with its break effect and frees the record. */
void Stg_throwable_break(StgRec *r) {
    /* unused frame slot shared with the sibling functions Stg_state_tint_step, func_8010EA34, Stg_throwable_launch (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 unused_frame_words[4]; /* unused: the original's frame has these 16 bytes */
    u32 x, y, z;
    u8 *fx;

    x = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)r + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)r + 0x26); /* PS1-layout */
    r->f88 = 0x3D48000E;
    r->f8C = 0x2C808080;
    r->pos.x = x;
    *(u16 *)((u8 *)r + 0x90) = x; /* PS1-layout */
    r->pos.y = y;
    *(u16 *)((u8 *)r + 0x92) = y; /* PS1-layout */
    r->pos.z = z;
    *(u16 *)((u8 *)r + 0x94) = z; /* PS1-layout */
    /* f0F is read again for each lookup: caching it in a local changes 44 lines and grows the function from 268 to 276 bytes */
    if (r->f03 & 0x80) {
        *((u8 *)r + 0x96) = D_8011E290[*(s8 *)&r->f0F * 2]; /* PS1-layout */
        *((u8 *)r + 0x97) = D_8011E292[*(s8 *)&r->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)r + 0x96) = D_8011E278[*(s8 *)&r->f0F * 2]; /* PS1-layout */
        *((u8 *)r + 0x97) = D_8011E27A[*(s8 *)&r->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)r + 0x98) = 0x20; /* PS1-layout */
    fx = func_80031618();
    if (fx != 0) {
        func_8011396C(r, (StgFx *)fx);
    }
    r->f00 = 0;
    func_800318D8((u8 *)r);
}

/* Kind 6 uses the 0x10C-byte projectile slots. The motion arrays and draw position are in the first 0x98 bytes. */
typedef struct {
    STG_REC_HEAD_PREFIX
    s8 frame;
    s32 f10;
    StgPosArr pos;
    StgPos32Arr fix;
    StgPosArr pos2;
    StgPos32Arr fix2;
    s16 f44, f46, f48, f4A, f4C, f4E, f50, f52;
    s16 f54, f56, f58, f5A, f5C, f5E, f60, f62, f64, f66;
    u8 pad68[6];
    s16 f6E;
    u8 f70, f71, f72, f73, f74, f75, f76, f77;
    s32 f78;
    s16 f7C;
    u8 pad7E[2];
    s32 f80;
    u8 pad84[4];
    s32 f88, f8C;
    StgPosUV draw_pos;
} St09ProjectileRec;

PS1_LAYOUT(St09ProjectileRec, 0x98);
STATIC_ASSERT(STG_OFF(St09ProjectileRec, frame) == 0x0F, st09_projectile_frame);
STATIC_ASSERT(STG_OFF(St09ProjectileRec, pos) == 0x14, st09_projectile_pos);
STATIC_ASSERT(STG_OFF(St09ProjectileRec, fix) == 0x1C, st09_projectile_fix);
STATIC_ASSERT(STG_OFF(St09ProjectileRec, pos2) == 0x2C, st09_projectile_pos2);
STATIC_ASSERT(STG_OFF(St09ProjectileRec, fix2) == 0x34, st09_projectile_fix2);
STATIC_ASSERT(STG_OFF(St09ProjectileRec, draw_pos) == 0x90, st09_projectile_draw_pos);

/* Responds to incoming hit flags, updates the projectile's motion and draw position, and flickers before timing out.
 * Slot 3 of the throwable's handler row D_8011E2A8 (st00's Stg_step_launched_object_blink_out). */
/* FAKEMATCH(D12, edited body): identical hit arms preserve the cross-jump order (refused 2026-11-02, F2 ruling 2026-11-18). */
void Stg_step_launched_object_blink_out(StgRec *r) {
    u32 f = r->f9C;
    StgFx *fx;
    s32 c; /* projectile age from f0D */
    s16 m; /* holds a state byte and later a small signed selector as a halfword: an s32 local changes the code and the size */
    s16 *yaw; /* the player's heading, held in a pointer: the field read twice directly changes the code */

    if (f & 0x20000000) {
        yaw = &((PL_WORK *)D_800B51B0)->rot.y;
        r->f44 = (s32)((u32)-rsin(*yaw) << 5) >> 4;
        r->f46 = -0x1000;
        r->f48 = (s32)((u32)-rcos(*yaw) << 5) >> 4;
        r->state = 1;
        r->f08 = 1;
        r->f4C = 0;
        r->f4E = 0x200;
        r->f50 = 0;
        r->f9C = 0;
    } else {
        m = r->state;
        if (m != 0) {
            if (f & 0x1C000000) {
                r->f9C = 0;
                goto hit;
            }
        } else if (f & 0x1A000000) {
            if (r->f0B) {
                r->f9C = 0;
                goto hit;
            } else {
                r->f9C = 0;
                goto hit;
            }
        }
    }
    r->f9C = 0;
    if (r->f44 != 0 || r->f46 != 0 || r->f48 != 0) {
        /* The initializer clears frame and Stg_throwable_run wraps it at six. */
        if (r->f03 & 0x80) {
            ((St09ProjectileRec *)r)->draw_pos.u = D_8011E290[((St09ProjectileRec *)r)->frame * 2];
            ((St09ProjectileRec *)r)->draw_pos.v = D_8011E290[((St09ProjectileRec *)r)->frame * 2 + 1];
        } else {
            ((St09ProjectileRec *)r)->draw_pos.u = D_8011E278[((St09ProjectileRec *)r)->frame * 2];
            ((St09ProjectileRec *)r)->draw_pos.v = D_8011E278[((St09ProjectileRec *)r)->frame * 2 + 1];
        }
    }
    ((St09ProjectileRec *)r)->fix2.point = ((St09ProjectileRec *)r)->fix.point;
    ((St09ProjectileRec *)r)->pos2.point = ((St09ProjectileRec *)r)->pos.point;
    Stg_integrate_clamped_velocity(r);
    func_80030150(((St09ProjectileRec *)r)->fix2.values, ((St09ProjectileRec *)r)->pos2.values);
    func_80030150(((St09ProjectileRec *)r)->fix.values, ((St09ProjectileRec *)r)->pos.values);
    Stg_throwable_hit_bounce(r);
    c = r->f0D;
    ((St09ProjectileRec *)r)->draw_pos.x = r->pos.x;
    ((St09ProjectileRec *)r)->draw_pos.z = r->pos.z;
    ((St09ProjectileRec *)r)->draw_pos.y = r->pos.y - 0x10;
    if (c < 0x1E) {
        m = c < 0xF ? 1 : -1;
        if (c & m) {
            if ((u8)r->f8C == 0xFF) {
                r->f8C = 0x2C808080;
            } else {
                r->f8C = 0x2CFFFFFF;
            }
        }
        r->f0D++;
        return;
    }
hit:
    fx = (StgFx *)func_80031618();
    if (fx != 0) {
        func_8011396C(r, fx);
    }
    r->f00 = 0;
    func_800318D8((u8 *)r);
}

/* Setup step: f88 = 0x3D48000E, f8C = 0x2C808080, f7C = 0, byte +0x76 = 0, func_80030150 on the fix/pos pair, the position stored to +0x90/+0x92/+0x94 (y - 0x10), pos and fix copied to pos2/fix2, bytes +0x96/+0x97 looked up by f0F (D_8011E278 pair, or the D_8011E290 pair when f03 mask 0x80 is set), halfword +0x98 = 0x20, f00 |= 2.
 * Slot 4 of the throwable's handler row D_8011E2A8: holds the object still, refreshing its sprite fields at its position. */
void Stg_throwable_draw_still(StgRec *r) {
    /* unused frame slot shared with the sibling functions Stg_state_tint_step, func_8010EA34, Stg_throwable_launch (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 unused_frame_words[4]; /* unused: the original's frame has these 16 bytes */

    r->f88 = 0x3D48000E;
    r->f8C = 0x2C808080;
    r->f7C = 0;
    *((u8 *)r + 0x76) = 0; /* PS1-layout */
    func_80030150(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    *(u16 *)((u8 *)r + 0x90) = r->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x92) = r->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x94) = r->pos.z; /* PS1-layout */
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    /* f0F is read again for each lookup: caching it in a local changes 31 lines and grows the function from 332 to 336 bytes */
    if (r->f03 & 0x80) {
        *((u8 *)r + 0x96) = D_8011E290[*(s8 *)&r->f0F * 2]; /* PS1-layout */
        *((u8 *)r + 0x97) = D_8011E292[*(s8 *)&r->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)r + 0x96) = D_8011E278[*(s8 *)&r->f0F * 2]; /* PS1-layout */
        *((u8 *)r + 0x97) = D_8011E27A[*(s8 *)&r->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)r + 0x98) = 0x20; /* PS1-layout */
    r->f00 |= 2;
}

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
void Stg_fill_position_effect_19(StgRec *, StgFx *);
/* Collision response; returns 1 when the record has come to rest. func_8004B414 gives the hit mask. With mask 0x1000: |f46| <= 0xA00 sets the return value 1 and zeroes f44/f46/f48/f4C/f4E/f50; otherwise f46 = |f46 * 0xA0| >> 8 and f44, f48 are halved. Then, when Game_stage == STAGE_LAKE_JYUN and pos.y == -1, func_80031930 on the record, sound 0x102, an effect record from func_80031618 gets the block at +0x88 (when it exists) and Stg_fill_position_effect_19 is called with it in any case; else sound 0xB3 and an effect record (when it gets one: kind 1, f2 = 0x83, f3 = 0) with the same block. Without mask 0x1000 the same effect record, when it gets one (sound 0xB3 unless the stage 0xB / pos.y == -1 case). Any hit ends with func_8004AC8C on the vector (three halfwords) at +0x44 with the hit mask.
 * The bounce hit test of a throwable object (called from Stg_throwable_launch and the flight states). */
s32 Stg_throwable_hit_bounce(StgRec *rec) {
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
            if (Game_stage == STAGE_LAKE_JYUN && rec->pos.y == -1) {
                func_80031930((u8 *)rec);
                func_8001A050(0x102, &rec->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
                Stg_fill_position_effect_19(rec, fx);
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
            if (!(Game_stage == STAGE_LAKE_JYUN && rec->pos.y == -1)) {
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

/* Fills an effect record: kind = 5, f2 = 0x80, f3 = 0x42 when the stage record's state is 0 and
 * 2 otherwise, and f38 = the stage record's pos. */
void func_8011396C(StgRec *r, StgFx *fx) {
    fx->kind = 5;
    fx->f2 = 0x80;
    if (r->state == 0) {
        fx->f3 = 0x42;
    } else {
        fx->f3 = 2;
    }
    fx->f38 = r->pos;
}

/* Fills an effect record as kind 1, variant 0x19 at the record's position (shl_05's Stg_fill_position_effect_19).
 * Fills an effect record: kind = 1, f2 = 0x19, f3 = 0, f38 = the record's pos. */
void Stg_fill_position_effect_19(StgRec *r, StgFx *fx) {
    fx->kind = 1;
    fx->f2 = 0x19;
    fx->f3 = 0;
    fx->f38 = r->pos;
}

extern u32 D_8011E2BC[];

/* Runs the state handler of a stage record: calls the function that the table D_8011E2BC holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80113A00(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011E2BC[obj->f08])(obj);
}

s32 func_80030254(u8 *, StgRec *);
s32 func_80049C24(u8 *);
/* Init step. f88 = 0x3D08000E, f8C = 0x2C808080, f10 = 0, f78 = 0, f00 |= 0x22; pos and the +0x90/+0x92/+0x94 halfwords from the upper halves of the words at +0x1C/+0x20/+0x24; pos2/fix2 copied; +0x96 = 0xE0, +0x97 = 0x20, +0x98 = 0x20, f0D = 0x14. Then switch on f03: 3 sets +0x98 = 0x30, f8C = 0x2C8080FF, f0D = 0x28 and falls into case 0: f08 = 1, f0B = 0x78, velocity f44 = -rsin(f64) * 9 >> 10, f46 = (player f3EA - pos.y) / ((func_80030254 distance + 0x24) / 36), f48 from rcos. Case 1: f08 = 2, f0B = 0x3C, f44 = 0x200, f56 = low half of f64. Case 2: f08 = 3, f0B = 0x3C, f44 = the byte f0C * 16 (sign-extended), f56 = low half of f64. Each case sets f09 = 0, state = 0, f0E = 0; func_80049C24 nonzero frees the record; f9C = 0; sound 0x1AF.
 * Slot 0 of the enemy shot's state table (by f08) D_8011E2BC. */
void Stg_enemy_shot_init(StgRec *r) {
    u16 x, y, z;
    s32 mode;
    PL_WORK *pl = (PL_WORK *)D_800B51B0; /* held in a register across the calls (matching form) */

    r->f88 = 0x3D08000E;
    r->f8C = 0x2C808080;
    r->f10 = 0;
    r->f78 = 0;
    r->f00 |= 0x22;
    /* the upper halves of the fix words 0x1C/0x20/0x24, read after the flag store (matching order) */
    x = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)r + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)r + 0x26); /* PS1-layout */
    r->pos.x = x;
    *(u16 *)((u8 *)r + 0x90) = x; /* PS1-layout */
    r->pos.y = y;
    *(u16 *)((u8 *)r + 0x92) = y; /* PS1-layout */
    r->pos.z = z;
    *(u16 *)((u8 *)r + 0x94) = z; /* PS1-layout */
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    mode = r->f03;
    *((u8 *)r + 0x96) = 0xE0; /* PS1-layout */
    *((u8 *)r + 0x97) = 0x20; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x98) = 0x20; /* PS1-layout */
    r->f0D = 0x14;
    *(u16 *)((u8 *)r + 0x9A) = 0; /* PS1-layout */
    switch (mode) {
    case 3:
        *(u16 *)((u8 *)r + 0x98) = 0x30; /* PS1-layout */
        r->f8C = 0x2C8080FF;
        r->f0D = 0x28;
        /* fallthrough */
    case 0:
        r->f08 = 1;
        r->f09 = 0;
        r->state = 0;
        r->f0B = 0x78;
        r->f0E = 0;
        r->f44 = (u32)(-rsin(r->f64) * 9) >> 10;
        r->f46 = (pl->f3EA - r->pos.y) / ((func_80030254((u8 *)r, (StgRec *)pl) + 0x24) / 36);
        r->f48 = (u32)(-rcos(r->f64) * 9) >> 10;
        r->f4C = 0;
        r->f4E = 0;
        r->f50 = 0;
        break;
    case 1:
        r->f08 = 2;
        r->f0B = 0x3C;
        r->f09 = 0;
        r->state = 0;
        r->f0E = 0;
        r->f44 = 0x200;
        r->f46 = 0;
        r->f48 = 0;
        r->f4C = 0;
        r->f4E = 0;
        r->f50 = 0;
        r->f54 = 0;
        r->f58 = 0;
        r->f56 = (u16)r->f64;
        break;
    case 2:
        r->f08 = 3;
        r->f0B = 0x3C;
        r->f09 = 0;
        r->state = 0;
        r->f0E = 0;
        r->f46 = 0;
        r->f48 = 0;
        r->f4C = 0;
        r->f4E = 0;
        r->f50 = 0;
        r->f54 = 0;
        r->f58 = 0;
        r->f44 = (s32)((u32)(u8)r->f0C << 24) >> 20;
        r->f56 = (u16)r->f64;
        break;
    }
    if (func_80049C24((u8 *)r) != 0) {
        func_800318D8((u8 *)r);
    }
    r->f9C = 0;
    func_8001A050(0x1AF, &r->pos);
}

extern u8 D_8011E2D0[];
extern u8 D_8011E2D1[];

/* The step of a moving object: keeps the previous fix and pos, counts f0B down and ends the object at 0
 * (func_800318D8); otherwise cycles the phase byte 0,2,4,6 (two lookup bytes at +0x96/+0x97, a counter at
 * +0x9A), moves by the velocity and runs func_80030150. Every second frame it drops a kind-1 effect at the
 * previous position. When func_80049C24 reports a hit or bit 25 of +0x9C is set it sets f08 = 4 and
 * +0x96/+0x97 = 0/0x40; otherwise, with bit 0 of f00, it adds a near-object entry (func_800341BC).
 * Slot 1 of the enemy shot's state table (by f08) D_8011E2BC. */
void Stg_enemy_shot_fly_aimed(StgRec *rec) {
    StgFx *trail; /* the trail effect (kind 1) dropped every second frame */
    s32 step; /* the next phase of the 0,2,4,6 cycle */

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B -= 1;
    if (rec->f0B == 0) {
        func_800318D8((u8 *)rec);
    } else {
        if (rec->state == 6) {
            step = 0;
        } else {
            step = rec->state + 2;
        }
        rec->state = step;
        *((u8 *)rec + 0x96) = D_8011E2D0[(u8)step]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_8011E2D1[rec->state]; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x9A) = (*(u16 *)((u8 *)rec + 0x9A) + 8) & 0x3F; /* PS1-layout */
        ((StgMove *)rec)->fix.x += (u32)(rec->f44 + rec->f4C) << 16;
        ((StgMove *)rec)->fix.y += (u32)(s32)rec->f46 << 16;
        ((StgMove *)rec)->fix.z += (u32)(rec->f48 + rec->f50) << 16;
        func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        if (*(s8 *)&rec->f0E == 0 || (--*(s8 *)&rec->f0E, *(s8 *)&rec->f0E == 0)) { /* NEEDED: `rec->f0E` is read again at each of its 3 uses, as the original does: a local for it changes 4 differing lines */
            trail = (StgFx *)func_80031618();
            if (trail != 0) {
                trail->kind = 1;
                trail->f2 = 0xF;
                trail->f3 = 4;
                trail->f0C = 0;
                trail->f1C = *(u16 *)((u8 *)rec + 0x90); /* PS1-layout */
                trail->f1E = *(u16 *)((u8 *)rec + 0x92); /* PS1-layout */
                trail->f20 = *(u16 *)((u8 *)rec + 0x94); /* PS1-layout */
                rec->f0E = 2;
            }
        }
        *(u16 *)((u8 *)rec + 0x90) = rec->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x94) = rec->pos.z; /* PS1-layout */
    }
    if (func_80049C24((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        *((u8 *)rec + 0x96) = 0; /* PS1-layout */
        *((u8 *)rec + 0x97) = 0x40; /* PS1-layout */
    } else if (rec->f00 & 1) {
        func_800341BC((u8 *)&rec->pos, *(u16 *)((u8 *)rec + 0x98) /* PS1-layout */ + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}

/* Per-frame handler: pos and fix copied to pos2/fix2, f0B - 1 (reaching 0 frees the record with func_800318D8). Otherwise the state steps by 2 (back to 0 from 6), bytes +0x96/+0x97 come from D_8011E2D0/D_8011E2D1 indexed by state, the halfword at +0x9A = (+8) & 0x3F, func_8002FEA4 is called with f44/f46/f48; when f0E is 0, or reaches 0 after its decrement, an effect record is asked for with func_80031618 (when it gets one: kind 1, f2 = 0xF, f3 = 4, f0C = 0, f1C/f1E/f20 = the previous +0x90/+0x92/+0x94, and f0E = 2); the position is stored to +0x90/+0x92/+0x94. Then, in every case (also after the record was freed), func_80049C24 nonzero or f9C mask 0x02000000 gives f08 = 4, +0x96 = 0, +0x97 = 0x40; otherwise, with f00 mask 1 set, func_800341BC is called (mode 0xA000). f9C = 0.
 * Slot 2 of the enemy shot's state table (by f08) D_8011E2BC. */
void Stg_enemy_shot_fly_kind1(StgRec *r) {
    StgFx *fx;
    u32 v;
    s32 n;

    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    r->f0B = r->f0B - 1; /* reread, not cached in a local: a local is 11 differing lines, 536 -> 528 B (formlint) */
    if (r->f0B == 0) {
        func_800318D8((u8 *)r);
    } else {
        v = r->state;
        /* Matching form: the else arm (assigning n = v + 2 first changes the registers). */
        if (v == 6) {
            n = 0;
        } else {
            n = v + 2;
        }
        r->state = n;
        *(u8 *)((u8 *)r + 0x96) /* PS1-layout */ = D_8011E2D0[r->state];
        /* Matching form: the 0x97 store comes before the 0x9A update. */
        *(u8 *)((u8 *)r + 0x97) /* PS1-layout */ = D_8011E2D1[r->state];
        *(u16 *)((u8 *)r + 0x9A) /* PS1-layout */ = (*(u16 *)((u8 *)r + 0x9A) /* PS1-layout */ + 8) & 0x3F;
        func_8002FEA4((u8 *)r, r->f44, r->f46, r->f48);
        if (*(s8 *)&r->f0E == 0 || (r->f0E = *(s8 *)&r->f0E - 1, *(s8 *)&r->f0E == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = *(u16 *)&r->f90;
                fx->f1E = *(u16 *)((u8 *)r + 0x92) /* PS1-layout */;
                fx->f20 = *(u16 *)&r->f94;
                r->f0E = 2;
            }
        }
        *(u16 *)&r->f90 = r->pos.x;
        *(u16 *)((u8 *)r + 0x92) /* PS1-layout */ = r->pos.y;
        *(u16 *)&r->f94 = r->pos.z;
    }
    if (func_80049C24((u8 *)r) != 0 || (r->f9C & 0x02000000)) {
        r->f08 = 4;
        *(u8 *)((u8 *)r + 0x96) /* PS1-layout */ = 0;
        *(u8 *)((u8 *)r + 0x97) /* PS1-layout */ = 0x40;
    } else if (r->f00 & 1) {
        func_800341BC((u8 *)&r->pos, *(u16 *)&r->f98 + 0x10, 0, 0xA000, r->f01, (u8 *)r + 0x9C /* PS1-layout */, r->f0D | 0x08000000, 0, 0x80);
    }
    r->f9C = 0;
}

/* Identical in body to Stg_enemy_shot_fly_kind1: Per-frame handler: pos and fix copied to pos2/fix2, f0B - 1 (reaching 0 frees the record with func_800318D8). Otherwise the state steps by 2 (back to 0 from 6), bytes +0x96/+0x97 come from D_8011E2D0/D_8011E2D1 indexed by state, the halfword at +0x9A = (+8) & 0x3F, func_8002FEA4 is called with f44/f46/f48; when f0E is 0, or reaches 0 after its decrement, an effect record is asked for with func_80031618 (when it gets one: kind 1, f2 = 0xF, f3 = 4, f0C = 0, f1C/f1E/f20 = the previous +0x90/+0x92/+0x94, and f0E = 2); the position is stored to +0x90/+0x92/+0x94. Then, in every case (also after the record was freed), func_80049C24 nonzero or f9C mask 0x02000000 gives f08 = 4, +0x96 = 0, +0x97 = 0x40; otherwise, with f00 mask 1 set, func_800341BC is called (mode 0xA000). f9C = 0.
 * Slot 3 of the enemy shot's state table (by f08) D_8011E2BC. */
void Stg_enemy_shot_fly_kind2(StgRec *r) {
    StgFx *fx;
    u32 v;
    s32 n;

    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    r->f0B = r->f0B - 1; /* reread, not cached in a local: a local is 11 differing lines, 536 -> 528 B (formlint) */
    if (r->f0B == 0) {
        func_800318D8((u8 *)r);
    } else {
        v = r->state;
        /* Matching form: the else arm (assigning n = v + 2 first changes the registers). */
        if (v == 6) {
            n = 0;
        } else {
            n = v + 2;
        }
        r->state = n;
        *(u8 *)((u8 *)r + 0x96) /* PS1-layout */ = D_8011E2D0[r->state];
        /* Matching form: the 0x97 store comes before the 0x9A update. */
        *(u8 *)((u8 *)r + 0x97) /* PS1-layout */ = D_8011E2D1[r->state];
        *(u16 *)((u8 *)r + 0x9A) /* PS1-layout */ = (*(u16 *)((u8 *)r + 0x9A) /* PS1-layout */ + 8) & 0x3F;
        func_8002FEA4((u8 *)r, r->f44, r->f46, r->f48);
        if (*(s8 *)&r->f0E == 0 || (r->f0E = *(s8 *)&r->f0E - 1, *(s8 *)&r->f0E == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = *(u16 *)&r->f90;
                fx->f1E = *(u16 *)((u8 *)r + 0x92) /* PS1-layout */;
                fx->f20 = *(u16 *)&r->f94;
                r->f0E = 2;
            }
        }
        *(u16 *)&r->f90 = r->pos.x;
        *(u16 *)((u8 *)r + 0x92) /* PS1-layout */ = r->pos.y;
        *(u16 *)&r->f94 = r->pos.z;
    }
    if (func_80049C24((u8 *)r) != 0 || (r->f9C & 0x02000000)) {
        r->f08 = 4;
        *(u8 *)((u8 *)r + 0x96) /* PS1-layout */ = 0;
        *(u8 *)((u8 *)r + 0x97) /* PS1-layout */ = 0x40;
    } else if (r->f00 & 1) {
        func_800341BC((u8 *)&r->pos, *(u16 *)&r->f98 + 0x10, 0, 0xA000, r->f01, (u8 *)r + 0x9C /* PS1-layout */, r->f0D | 0x08000000, 0, 0x80);
    }
    r->f9C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later.
 * Slot 4 of the enemy shot's state table (by f08) D_8011E2BC. */
void Stg_enemy_shot_release(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

extern u32 D_8011E2D8[];

/* ObjCallR handler (objhdr.h): no result. */
void func_801143B4(ObjHdr *h) {
    PS1_FN(StgFn, D_8011E2D8[((StgRec *)h)->f08])((StgRec *)h);
    *(u32 *)((u8 *)(StgRec *)h + 0xD0) = 0; /* PS1-layout */
}

void func_80036470(u8 *block);
void func_801144E8(StgRec *arg0);
extern u8 D_8011E2F8[];

/* Init step: fF0 = the address func_80036294(f0C) returns; f00 |= 2 unless f0E mask 1 is set; words +0x54, +0x58, +0x64, f70, +0x74 = 0; f88 copied from the word at +0x88 of the record at fF0; fB2 = f0D; fBC = 0x10; fC0, fC4, fD0 = 0; func_80036470 on the area at +0xE0; fF4, fF8 and the word at +0xFC = 0x1000; f6E = 0x400; f78 = the address of D_8011E2F8; f08 = 1, f09 = 0, the halfword at +0xA = 0; fB4 = 0x808080; then func_801144E8. */
void func_80114400(StgRec *r) {
    r->fF0 = PS1_A(func_80036294(r->f0C));
    if (!(r->f0E & 1)) {
        r->f00 |= 2;
    }
    STG_SET_HALF_PAIR(r->f54, r->f56, 0, 0);
    STG_SET_HALF_PAIR(r->f58, r->f5A, 0, 0);
    STG_SET_HALF_PAIR(r->f64, r->f66, 0, 0);
    STG_SET_BYTE_QUAD(r->f70, r->f71, r->f72, r->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(r->f74, r->f75, r->f76, r->f77, 0, 0, 0, 0);
    r->f88 = *(s32 *)(PS1_P(u8, r->fF0) + 0x88); /* PS1-layout */
    r->fB2 = r->f0D;
    r->fBC = 0x10;
    r->fC0 = 0;
    r->fC4 = 0;
    r->fD0 = 0;
    func_80036470((u8 *)r + 0xE0); /* PS1-layout */
    r->fF4 = 0x1000;
    r->fF8 = 0x1000;
    *(s32 *)((u8 *)r + 0xFC) = 0x1000; /* PS1-layout */
    r->f6E = 0x400;
    r->f78 = PS1_A(D_8011E2F8);
    r->f08 = 1;
    r->f09 = 0;
    STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
    r->fB4 = 0x808080;
    func_801144E8(r);
}


s32 func_801157F0(StgRec *arg0);
extern u32 D_8011E2E4[];
extern StgPos D_8011E988[1];
extern s16 D_8011E98A[1];
extern s16 D_8011E98C[1];
extern StgPos32 D_8011E990[1];
extern s32 D_8011E994;
extern s32 D_8011E998;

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

/* Per-frame step of the record: copies the position to pos2/fix2/rot2, picks the colour (white once when flag 0x20 of f0E is set) and a random value,
 * follows the parent's vector and matrix when f00 of the record has mask 2 and flag 0x10 of the tail halfword is set, runs the state handler D_8011E2E4[f09],
 * then rebuilds the matrix at 0x8C from rot (when flag 0x10 of the tail halfword is clear). Two guarded calls of func_8002FEA4 with argument 0x1800: one when mask 0x40 of the tail
 * halfword is set (followed by func_8002C8CC), the other when mask 1 of f00 of the record and mask 8 of the tail halfword are set (it also registers the near-object). */
void func_801144E8(StgRec *obj) {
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
        func_801157F0(obj);
    }
    PS1_FN(StgFn, D_8011E2E4[obj->f09])(obj);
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
        D_8011E988[0].x = ((StgMove *)obj)->rot.z;
        D_8011E98A[0] = ((StgMove *)obj)->rot.x;
        D_8011E98C[0] = ((StgMove *)obj)->rot.y;
        RotMatrix((SVECTOR *)D_8011E988, (MATRIX *)((u8 *)obj + 0x8C) /* PS1-layout: the matrix, translation included, from 0x8C */);
        D_8011E990[0].x = 0x200;
        D_8011E994 = 0x200;
        D_8011E998 = 0x200;
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x8C), (VECTOR *)D_8011E990); /* PS1-layout */
    }
    if (tail->f00 & 0x40) {
        D_8011E988[0] = ((StgMove *)obj)->pos;
        D_8011E990[0] = ((StgMove *)obj)->fix;
        func_8002FEA4((u8 *)obj, 0x1800, 0, 0);
        func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
        ((StgMove *)obj)->pos = D_8011E988[0];
        ((StgMove *)obj)->fix = D_8011E990[0];
    }
    if ((obj->f00 & 1) && (tail->f00 & 8)) {
        D_8011E988[0] = ((StgMove *)obj)->pos;
        D_8011E990[0] = ((StgMove *)obj)->fix;
        func_8002FEA4((u8 *)obj, 0x1800, 0, 0);
        tail->f0C = *(Bytes8 *)&((StgMove *)obj)->pos;
        ((StgMove *)obj)->pos = D_8011E988[0];
        ((StgMove *)obj)->fix = D_8011E990[0];
        func_8003430C((u8 *)tail + 0xC /* PS1-layout */, 0x50, (u8 *)&((StgMove *)obj)->pos, 0x40, 0x200, 0xA000, obj->f01, tail->f14, tail->f08 | 0x09880000, 0x800000, 0);
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_801149F0(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

/* Empty: the body does nothing. */
void func_80114A10(StgRec *r) {} /* called through D_8011E2E4 as StgFn; the parameter is unused */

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

s32 func_80031198(SVECTOR *a, SVECTOR *b);
/* State 0: saves the player's pos and fix, D_800B5206[0] = func_80031198 (player pos, pos), func_8002FEA4 (player, 0, 0,
 * 0x800, or -0x800 without f0E mask 0x40), f56 = func_80031198 (pos, player pos), f44/f48 = (player - pos) x/z / 32, then
 * restores the player; sub (+0xBC) f04 = 0x15. State 1: f04 counts down, f46 = (0x10 - f04) * 2, pos += (f44, f46, f48)
 * until func_8004B414 mask 0x3F00 or sub f14 mask 0x02000000. State 2: effect kind 7 at pos, f0E |= 1. */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st09_Stg_jump_toward_player_step.c). Same function as st00 Stg_jump_toward_player_step (docs/hard-m7-families13.md): the
 * C is the same size as the asm and differs in 3 lines (score 65), the order of two address set-ups before the first func_80031198 call
 * (docs/hard-m7-stageasm13.md, docs/hard-m7-cgen1g.md). */
extern StgPos D_8011E9A0;
extern StgPos32 D_8011E9A8;
extern u8 D_800B51CC[]; /* Player_work + 0x1C, see text_8010A13C.c */
extern s16 D_800B5206[];

void Stg_jump_toward_player_step(StgRec *rec) {
    StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
    SVECTOR *plpos;
    StgFx *mypos;
    u16 rot;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 t;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        D_8011E9A0 = pl->pos;
        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
        D_8011E9A8 = *(StgPos32 *)D_800B51CC; /* PS1-layout: Player_work + 0x1C */
        plpos = (SVECTOR *)&pl->pos;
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
        pl->pos = D_8011E9A0;
        pl->fix = D_8011E9A8;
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
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", Stg_jump_toward_player_step);
#endif

/* States 0 to 2 on the sub-record at +0xBC (countdown in its f04). State 0: f48 = 0, f54 = 0, f56 = f56 of the record at fF0, f58 = 0xC00, count 0x20, sub f00 = (f00 & 0xFFEF) | 0x40. State 1: the count is decremented first; while it is not negative f46 = (0x20 - count) * 2 and pos.y += f46 (f20 rebuilt from it); stays in state 1 until func_8004B414 returns a mask in 0x3F00 or sub f14 mask 0x02000000 is set, or the count runs out. State 2: an effect record is asked for (when it gets one: kind 7, f2 = 0x80, f3 = 0, f38 = pos), then in any case f00 mask 2 cleared, f0E |= 1, sub f00 = (f00 | 1) & 0xFFA1. */
void func_80114D5C(StgRec *r) {
    StgTail114D5C *tail = (StgTail114D5C *)((u8 *)r + 0xBC); /* PS1-layout */
    s32 t;
    StgFx *fx;

    switch (r->state) {
    case 0:
        r->state = 1;
        r->f48 = 0;
        r->f54 = 0;
        r->f56 = PS1_P(StgRec, r->fF0)->f56;
        r->f58 = 0xC00;
        tail->f04 = 0x20;
        tail->f08 = 0;
        tail->f00 = (tail->f00 & 0xFFEF) | 0x40;
    case 1:
        t = tail->f04 - 1;
        tail->f04 = t;
        if ((s16)t >= 0) {
            r->f46 = (0x20 - t) * 2;
            r->pos.y += r->f46;
            r->f20 = (u32)(s32)r->pos.y << 16;
            if ((func_8004B414((u8 *)r) & 0x3F00) == 0 && (tail->f14 & 0x02000000) == 0) {
                break;
            }
        }
        r->state = 2;
    case 2:
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 7;
            fx->f2 = 0x80;
            fx->f3 = 0;
            fx->f38 = r->pos;
        }
        r->f00 &= 0xFD;
        r->f0E |= 1;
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

/* Scale animation on the sub-record at +0xBC. State 0: timer 0xA, scale (vx, vy, vz) = 0x1000. State 1: while the timer is not negative vy += 0x199; then state 2, timer 0x1E, vy = 0x2000. State 2: waits out the timer, then state 3, timer 0xF. State 3: vy -= 0x111 each frame; when the timer is negative vy = 0x1000 and sub flags |= 1. Every call ends with ScaleMatrix on the matrix at +0x8C with that scale. */
void func_80114EE0(StgRec *r) {
    Stg114Scale *p = (Stg114Scale *)((u8 *)r + 0xBC); /* PS1-layout */

    switch (r->state) {
    case 0:
        r->state = 1;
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
        r->state = 2;
        p->timer = 0x1E;
        p->scale.vy = 0x2000;
        /* fall through */
    case 2:
        if ((s16)--p->timer >= 0) {
            break;
        }
        r->state = 3;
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
    ScaleMatrix((MATRIX *)((u8 *)r + 0x8C), &p->scale); /* PS1-layout */
}
