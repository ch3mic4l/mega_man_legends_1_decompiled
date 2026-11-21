/* DATA-OK: code, not data. The hex literals are record field offsets, masks and flag values; the unit passed the hygiene check's 1024-literal limit as more of its
 * functions became C. */
#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "memmap.h"
#include "psyq/libc.h"
#include "scene.h"
#include "actorhelpers.h"
#include "ovl/stganim.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "sndseq.h"
#include "mojislot.h"
#include "movecheck.h"
#include "stage_id.h"
extern u8 D_80122060[];
extern u8 D_80122074[];
extern u8 D_80121AA8[];
void func_800334C4(u8 *arg0);
void func_8010B7A4(u8 *arg0);
void func_8010534C(StgRec *);
void func_80105388(StgRec *);
void func_8010526C(StgRec *);
void func_8011058C(void *arg0);
void func_800319F4(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80100704(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011AEA4[];
extern u8 D_800989F8[];
void func_8010070C(void);
void func_80100760(StgRec *arg0);
void func_80100768(StgRec *arg0);
void func_80100770(StgRec *arg0);
extern u32 D_8011AEE4[];
void func_8010093C(ObjHdr *arg0);
void func_80101D04(StgRec89 *arg0, s32 arg1);
extern u32 D_8011AF14[];
void func_80101D10(ObjHdr *arg0);
extern u32 D_8011B028[];
void func_80102FD8(ObjHdr *arg0);
void func_801052F8(StgRec *arg0);
void func_8010532C(StgRec *arg0);
extern u32 D_8011B0AC[];
void func_8010534C(StgRec *arg0);
void func_801054D0(ObjHdr *h);
extern u32 D_8011B4FC[];
void func_80105D04(ObjHdr *arg0);
extern u32 D_8011B5A4[];
void func_80106E94(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B5B4[];
void func_80106EBC(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B5F8[];
void func_801072E0(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B600[];
void func_80107308(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B774[];
void func_80107EA8(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B780[];
void func_80107ED0(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B7F4[];
void func_8010832C(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B804[];
void func_80108354(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B954[];
void func_8010919C(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B978[];
void func_801091C4(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011BA68[];
void func_8010971C(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011BA90[];
void func_80109744(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011BCD4[];
void func_8010A4F4(ObjHdr *arg0);
extern u32 D_8011BD08[];
void func_8010AB3C(StgRec *arg0);
extern u32 D_8011BD1C[];
void func_8010B0F4(StgRec *arg0);
void func_8010BEF0(StgRec *arg0);
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *, s32, s32);
s32 func_80105A0C(StgRec *, s32, void *);
extern u8 D_800C4C48[];
extern SVECTOR D_8011BDC8[7];
/* The scene record (D_800C4C48) as func_8010C36C uses it (PS1-layout, partial): SceneRec's counter word f10 and, at +0xA0, the
 * address of the record func_80105A0C makes for this object. */
typedef struct {
    SceneRec head;
    u8 pad28[0x78];
    u32 fA0; /* C1: a PS1 address, followed with PS1_P */
} St17SceneLink;
PS1_LAYOUT(St17SceneLink, 0xA4);
extern StgPos D_80122B08[7];

/* Per-frame step of a stage object (ObjCall handler): saves pos/fix/rot to pos2/fix2/rot2 and runs state f08: 0 initialises it
 * and keeps the record func_80105A0C makes in the scene word fA0 (mask 0x20 set in its f06); 3 sets f58; 4 steps f58 by mask 0x08
 * of the scene counter f10 and, at f10 == 0x5A, sets the f44..f50 speeds; 5 integrates them into pos. Then the 7 points D_80122B08
 * get pos plus D_8011BDC8 rotated by rot. The object kind is not known, so the name stays. */
void func_8010C36C(ObjHdr *h) {
    StgRec *record = (StgRec *)h;
    MATRIX rot_matrix;
    SVECTOR rotated;
    SVECTOR *src;
    s32 i;
    StgRec *linked;
    St17SceneLink *scene = (St17SceneLink *)D_800C4C48;

    ((StgMove *)record)->pos2 = ((StgMove *)record)->pos;
    ((StgMove *)record)->fix2 = ((StgMove *)record)->fix;
    ((StgMove *)record)->rot2 = ((StgMove *)record)->rot;
    switch (record->f08) {
    case 0:
        record->f00 |= 2;
        func_8002F9C4((u8 *)record, 0);
        record->f158 = 0x02000200;
        STG_SET_SCALEZ_COLOUR(record, 0x200, 0); /* then f15E is stored on top: one final 0x42100200 word changes the code */
        record->f15E = 0x4210;
        record->f78 = 0;
        record->f44 = 0;
        record->f46 = 0;
        record->f48 = 0;
        record->f0C = 0;
        record->f0D = 0;
        func_800322A8((u8 *)record, 9, 0);
        record->f08 = record->f08 + 1;
        scene->fA0 = func_80105A0C(record, 3, D_80122B08);
        linked = PS1_P(StgRec, scene->fA0);
        linked->f06 |= 0x20;
        break;
    case 1:
        func_80032488(record);
        break;
    case 3:
        record->f58 = 0x28;
        func_80032538(record);
        func_800334C4((u8 *)record);
        record->f08 = record->f08 + 1;
        break;
    case 4:
        /* NEEDED (formlint plain variants): reread scene->head.f10 x2 cached in a new local of the field's own type: 16 differing
         * lines, size 820 -> 816 B.
         */
        if (scene->head.f10 & 8) {
            record->f58 = record->f58 + 0xA;
        } else {
            record->f58 = record->f58 - 0xA;
        }
        if (scene->head.f10 == 0x5A) {
            record->f44 = -0x14;
            record->f46 = 0x40;
            record->f4E = 4;
            record->f48 = -0x140;
            record->f50 = -4;
            record->f08 = record->f08 + 1;
        }
        func_80032538(record);
        func_800334C4((u8 *)record);
        break;
    case 5:
        /* NEEDED (formlint plain variants): reread record->f48 x2 cached in a new local of the
         * field's own type: 11 differing lines.
         */
        record->f48 = record->f48 + record->f50;
        record->f58 = record->f58 + (record->f48 >> 4);
        record->pos.x = record->pos.x + record->f44;
        /* NEEDED (formlint plain variants): reread record->f46 x2 cached in a new local of the
         * field's own type: 20 differing lines.
         */
        record->f46 = record->f46 + record->f4E;
        record->pos.y = record->pos.y + (record->f46 >> 4);
        record->pos.z = record->pos.z + 0xF;
        ((StgMove *)record)->fix.x = (s32)((u32)(s32)record->pos.x << 0x10);
        ((StgMove *)record)->fix.y = (s32)((u32)(s32)record->pos.y << 0x10);
        ((StgMove *)record)->fix.z = (s32)((u32)(s32)record->pos.z << 0x10);
        func_80032538(record);
        func_800334C4((u8 *)record);
        break;
    }
    src = D_8011BDC8;
    for (i = 0; i < 7; i++) {
        RotMatrixYXZ((SVECTOR *)((u8 *)record + 0x54) /* PS1-layout */, &rot_matrix);
        ApplyMatrixSV(&rot_matrix, src, &rotated);
        D_80122B08[i].x = record->pos.x + rotated.vx;
        D_80122B08[i].y = record->pos.y + rotated.vy;
        D_80122B08[i].z = record->pos.z + rotated.vz;
        src++;
    }
}

extern u32 D_8011BE00[];

/* Calls D_8011BE00[f03] with obj and the address obj + 0x3C0. */
void func_8010C6A0(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    PS1_FN(StgFn2, D_8011BE00[obj->f03])(obj, (s32 *)((u8 *)obj + 0x3C0) /* PS1-layout */);
}

void func_8002F9EC(u8 *, u8 *);

/* Object handler: copies the motion block to its previous values, initialises on the first call, eases the vertical offset f48 towards 0 (or sets it to a lead depending on the height) and adds it to pos.z. */
void func_8010C6DC(StgRec *obj, s32 *unused_1) {
    s32 level;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->fAD = *(u8 *)&obj->fAC;
    if (obj->f08 == 0) {
        obj->f00 |= 0x42;
        func_8002F9EC((u8 *)obj, (u8 *)0);
        obj->f158 = 0x0C000C00;
        STG_SET_SCALEZ_COLOUR(obj, 0xC00, 0); /* then f15E is stored on top: one final 0x42100C00 word changes the code */
        obj->f15E = 0x4210;
        obj->f78 = 0;
        obj->fAC = 0;
        obj->fAD = 0xFF;
        obj->f48 = 0;
        obj->f09 = 0;
        obj->f08 = obj->f08 + 1;
    }
    level = obj->f0C;
    if (level < 5) {
        if (((StgMove *)obj)->pos.z > level * 0x540 + 0x1E00) {
            obj->f48 = -((5 - level) * 4);
        } else if (obj->f48 < 0) {
            obj->f48 = obj->f48 + 8;
            if (obj->f48 > 0) {
                obj->f48 = 0;
            }
        }
    }
    ((StgMove *)obj)->pos.z = ((StgMove *)obj)->pos.z + obj->f48;
    ((StgMove *)obj)->fix.z = (s32)((u32)(s32)((StgMove *)obj)->pos.z << 0x10);
    if (*(u8 *)&obj->fAC != obj->fAD) {
        func_800322A8((u8 *)obj, *(u8 *)&obj->fAC, 0);
    } else {
        func_80032488(obj);
    }
}

/* PS1-layout: twelve brightness-bearing vectors at record offset 0x180. */
typedef struct {
    u8 pad0[0x180];
    SVECTOR vectors[12];
} StgBrightness12;
PS1_LAYOUT(StgBrightness12, 0x1E0);

void func_8010EBC0(StgRec *, u8 *, s32, s32);
extern u32 D_8011BE08[];

/* The head of the record behind the sub_words argument, as these handlers use it (PS1-layout, partial): flags at 0x14, the random halfword refreshed every frame at 0x16, the step counter at 0x18. */
typedef struct {
    u8 pad00[0x14];
    u16 flags;      /* 0x14 */
    s16 f16;        /* 0x16 */
    s16 step;       /* 0x18 */
} StgSubWords;
PS1_LAYOUT(StgSubWords, 0x1A);

/* Copies pos, fix and rot to pos2, fix2 and rot2 and fAD = fAC, stores rand() in the halfword at
 * sub_words + 0x16, calls func_8010EBC0(obj, sub_words, 0xC, 0x4210) and D_8011BE08[f08](obj, sub_words). Then
 * calls func_800322A8(obj, fAC, 0) when fAC differs from fAD, else func_80032488(obj), and
 * finally increments the halfword at sub_words + 0x142. */
void func_8010C880(StgRec *obj, s32 *sub_words) {
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->fAD = *(u8 *)&obj->fAC;
    ((StgSubWords *)sub_words)->f16 = rand();
    func_8010EBC0(obj, (u8 *)sub_words, 0xC, 0x4210);
    PS1_FN(StgFn2, D_8011BE08[obj->f08])(obj, (s32 *)sub_words);
    if (*(u8 *)&obj->fAC != obj->fAD) {
        func_800322A8((u8 *)obj, *(u8 *)&obj->fAC, 0);
    } else {
        func_80032488(obj);
    }
    *(u16 *)((u8 *)sub_words + 0x142) = *(u16 *)((u8 *)sub_words + 0x142) + 1; /* PS1-layout */
}

/* The buffer the function fills (PS1-layout): a flag halfword at 0x14, a counter byte at 0x1F, 16 points (a StgPos each) from 0x20 and twelve
 * 8-byte link entries from 0xD0. */
typedef struct {
    u8 pad0[0x14];
    u16 f14;
    u8 pad16[9];
    u8 f1F;
    StgPos pts[16];
    u8 padA0[0x30];
    StgEnt8 links[12];
    u8 f130[12]; /* per-point flags at +0x130..0x13B */
    u8 pad13C[3];
    u8 f13F;
    u8 f140;
    u8 f141;
    u16 f142;
} StgPoints;
PS1_LAYOUT(StgPoints, 0x144);
/* StgPoints and what follows it in the same object (PS1-layout): a word at 0x144 and a 0x10-byte sub-buffer at 0x148. */
typedef struct {
    StgPoints pts;
    u32 f144;
    u8 sub[0x10];
} StgPointsExt;
PS1_LAYOUT(StgPointsExt, 0x158);

void func_80036478(u8 *, u8, u32);
u8 *Stg_row_table_alloc(StgRec *, s8, u8 *);
extern u32 D_8009884C;
/* A table of 16 offsets (x, y, z and a fourth halfword, 8 bytes each) from the record's position. */
typedef struct {
    u16 x, y, z;
    s16 w;
} StgOfs;
PS1_LAYOUT(StgOfs, 8);
extern StgOfs D_8011BE40[];

/* Init state of a stage object with a point block: scale, flags, twelve halfwords of the block (and their copies) from bytes of
 * the D_8009884C entry for f02, four of them summed into fB0/fB2/f6E, 16 points D_8011BE40 + pos, two linked records (func_80105A0C,
 * Stg_row_table_alloc), cleared counters; f08 = 1. The object kind is not known, so the name stays. */
void func_8010C994(StgRec *rec, s32 *block) {
    StgPointsExt *buf = (StgPointsExt *)block;
    s16 i; /* a signed halfword: the asm sign-extends it with an sll/sra pair by 0x10 on each use (an s32 index changes the code and the size) */
    u8 *ent;
    s32 sum;

    rec->f00 |= 0x42;
    func_8002F9EC((u8 *)rec, (u8 *)0);
    rec->f158 = 0x0C000C00;
    STG_SET_SCALEZ_COLOUR(rec, 0xC00, 0);
    ent = PS1_P(u8, *PS1_P(u32, D_8009884C + rec->f02 * 4)); /* PS1-layout: entry of the table */
    i = 0;
    do {
        /* the store is written in every arm: the address is formed per arm and the tail is merged */
        switch (i) {
        case 9:
            *(u16 *)((u8 *)buf + 0xA0 + i * 2) /* PS1-layout */ = (u32)ent[8] << 4; /* PS1-layout */
            break;
        case 0:
        case 10:
            *(u16 *)((u8 *)buf + 0xA0 + i * 2) /* PS1-layout */ = (u32)ent[0xA] << 4; /* PS1-layout */
            break;
        case 1:
        case 11:
            *(u16 *)((u8 *)buf + 0xA0 + i * 2) /* PS1-layout */ = (u32)ent[0xB] << 4; /* PS1-layout */
            break;
        case 2:
            *(u16 *)((u8 *)buf + 0xA0 + i * 2) /* PS1-layout */ = (u32)ent[0xC] << 4; /* PS1-layout */
            break;
        default:
            *(u16 *)((u8 *)buf + 0xA0 + i * 2) /* PS1-layout */ = (u32)ent[0xD] << 4; /* PS1-layout */
            break;
        }
        *(u16 *)((u8 *)buf + 0xB8 + i * 2) /* PS1-layout */ = *(u16 *)((u8 *)buf + 0xA0 + i * 2); /* PS1-layout */
        buf->pts.links[i].f4 = 0;
        buf->pts.links[i].f0 = 0;
        buf->pts.f130[i] = 0xFF;
        i++;
    } while (i < 0xC);
    sum = *(u16 *)((u8 *)buf + 0xBC) + (*(u16 *)((u8 *)buf + 0xBA) + (*(u16 *)((u8 *)buf + 0xCA) + *(u16 *)((u8 *)buf + 0xB8))); /* PS1-layout */
    rec->fB0 = sum;
    rec->fB2 = sum;
    rec->f6E = sum;
    func_8010EBC0(rec, (u8 *)buf, 0xC, 0x4210);
    for (i = 0; i < 0x10; i++) {
        StgPos *pt = (StgPos *)((u8 *)buf + (i * 8 + 0x20)); /* PS1-layout */

        pt->x = D_8011BE40[i].x + rec->pos.x;
        pt->y = D_8011BE40[i].y + rec->pos.y;
        pt->z = D_8011BE40[i].z + rec->pos.z;
    }
    *(u8 *)((u8 *)buf + 0x1E) /* PS1-layout */ = ent[9]; /* PS1-layout */
    *(s32 *)((u8 *)buf + 0xC) /* PS1-layout */ = func_80105A0C(rec, 0, (u8 *)buf + 0x20); /* PS1-layout */
    *(s32 *)((u8 *)buf + 0x10) /* PS1-layout */ = PS1_A(Stg_row_table_alloc(rec, 1, (u8 *)buf + 0x38)); /* PS1-layout */
    buf->pts.f14 = 2;
    *(s16 *)((u8 *)buf + 0x18) /* PS1-layout */ = 0;
    *(s16 *)((u8 *)buf + 0x1A) /* PS1-layout */ = 0;
    *(s32 *)((u8 *)buf + 0x4) /* PS1-layout */ = 0;
    *(s32 *)((u8 *)buf + 0x8) /* PS1-layout */ = 0;
    buf->pts.f1F = 0;
    *(u8 *)((u8 *)buf + 0x13C) /* PS1-layout */ = 0;
    *(u8 *)((u8 *)buf + 0x13D) /* PS1-layout */ = 0;
    *(u8 *)((u8 *)buf + 0x13E) /* PS1-layout */ = 0;
    buf->pts.f13F = 0;
    buf->pts.f141 = 0;
    buf->pts.f140 = 0;
    buf->pts.f142 = 0;
    buf->f144 = 0;
    func_80036478(buf->sub, 0, 0);
    rec->fAD = 0xFF;
    rec->f0C = 0;
    rec->f48 = 0;
    rec->f46 = 0;
    rec->f44 = 0;
    rec->f50 = 0;
    rec->f4E = 0;
    rec->f4C = 0;
    rec->f78 = 0;
    rec->fAC = 0;
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
}


void St17_step_point_timers(ObjHdr *, s32 *);
void Stg_update_attachment_spawns(StgRec *, StgPoints *);
void func_8010E514(StgRec *, StgPoints *);
void func_8010E660(StgRec *, StgPoints *);
typedef void StgFnTail(StgRec *, StgSubTail *);
extern u32 D_8011BE14[11];

/* Per frame: calls St17_step_point_timers when the halfword f14 at +0x14 of the buffer has mask 0x02 set,
 * then Stg_update_attachment_spawns(obj, points) and D_8011BE14[f09](obj, h). When mask 0x01 of f14 is set, f09 is
 * replaced by a transition (f09 0 gives 9; 3 and 5 give 7, or 2 with mask 0x40; 1 and 6 give 8, or
 * 4 with mask 0x40; 2 and 4 give 9, or 10 with mask 0x40; 7 gives 1 on mask 0x10 or 2 on mask 0x20
 * unless mask 0x40, which gives 2; 8 gives 3 on mask 0x08 or 4 on mask 0x20 unless mask 0x40, which
 * gives 4; 9 gives 10 on mask 0x40, else 5 on mask 0x08, else 6 on mask 0x10; 10 sets f08 = 2 and
 * f09 = 0), then state = 0 and f14 &= 0xFFC6. After that, whether or not mask 0x01 was set, it
 * calls func_8010E514 when mask 0x02 is set, always calls func_8010E660, and sets the byte f1F to
 * (f1F + 2) & 0x1F. */
void func_8010CC54(StgRec *obj, s32 *h) {
    StgPoints *points = (StgPoints *)h;
    u32 v; /* the shared store of the default or the 0x40 variant: if/else arms per case move the cases around */

    if (points->f14 & 2) {
        St17_step_point_timers((ObjHdr *)obj, h);
    }
    Stg_update_attachment_spawns(obj, points);
    PS1_FN(StgFnTail, D_8011BE14[obj->f09])(obj, (StgSubTail *)h);
    if (points->f14 & 1) {
        /* obj->f09 is read again here (after the call): caching it in a local changes 44 lines (564 -> 568 bytes) */
        switch (obj->f09) {
        case 0:
            obj->f09 = 9;
            break;
        case 3:
        case 5:
            v = 7;
            if (points->f14 & 0x40) {
                v = 2;
            }
            obj->f09 = v;
            break;
        case 1:
        case 6:
            v = 8;
            if (points->f14 & 0x40) {
                v = 4;
            }
            obj->f09 = v;
            break;
        case 2:
        case 4:
            v = 9;
            if (points->f14 & 0x40) {
                v = 10;
            }
            obj->f09 = v;
            break;
        case 7:
            if (!(points->f14 & 0x40)) {
                if (points->f14 & 0x10) {
                    obj->f09 = 1;
                } else if (points->f14 & 0x20) {
                    obj->f09 = 2;
                }
            } else {
                obj->f09 = 2;
            }
            break;
        case 8:
            if (!(points->f14 & 0x40)) {
                if (points->f14 & 8) {
                    obj->f09 = 3;
                } else if (points->f14 & 0x20) {
                    obj->f09 = 4;
                }
            } else {
                obj->f09 = 4;
            }
            break;
        case 9:
            if (points->f14 & 0x40) {
                obj->f09 = 10;
            } else if (points->f14 & 8) {
                obj->f09 = 5;
            } else if (points->f14 & 0x10) {
                obj->f09 = 6;
            }
            break;
        case 10:
            obj->f08 = 2;
            obj->f09 = 0;
            break;
        }
        obj->state = 0;
        points->f14 = points->f14 & 0xFFC6;
    }
    if (points->f14 & 2) {
        func_8010E514(obj, points);
    }
    func_8010E660(obj, points);
    points->f1F = (points->f1F + 2) & 0x1F;
}

/* Switch on f09. Case 0 zeroes the sub f18, f4C, f4E and f50, f09++ and falls into case 1, which
 * counts the halfword sub f18 up while it is below 0x1FC and sets steps on it (0 gives f4C = f4E =
 * -1; 0x10 gives f4C = f4E = 0 and f0C = 1; 0x30 gives f4E = 1; 0x40 gives f4E = 0; 0x88 gives f50
 * = -1); at 0x1FC it zeroes sub f18, f4C, f4E and f50 and does f09++. Always then adds f4C, f4E and
 * f50 to f44, f46 and f48, those to pos.x, pos.y and pos.z; when the sub f14 has mask 0x04 set it
 * sets pos to (-0x1000, -0x400, 0x400) and clears that mask. Last, f1C, f20 and f24 get pos.x,
 * pos.y and pos.z << 16. */
void func_8010CE88(StgRec *obj, s32 *h) {
    StgSubTail *sub = (StgSubTail *)h;
    s16 counter;
    u8 step;

    step = obj->f09;
    switch (step) {
    case 0:
        sub->f18 = 0;
        obj->f4C = 0;
        obj->f4E = 0;
        obj->f50 = 0;
        obj->f09 += 1;
        /* fallthrough */
    case 1:
        counter = sub->f18;
        if (counter < 0x1FC) {
            switch (counter) {
            case 0x0:
                obj->f4C = -1;
                obj->f4E = -1;
                break;
            case 0x10:
                obj->f4C = 0;
                obj->f4E = 0;
                obj->f0C = 1;
                break;
            case 0x30:
                obj->f4E = 1;
                break;
            case 0x40:
                obj->f4E = 0;
                break;
            case 0x88:
                obj->f50 = -1;
                break;
            }
            sub->f18 = (u16) sub->f18 + 1;
        } else {
            sub->f18 = 0;
            obj->f4C = 0;
            obj->f4E = 0;
            obj->f50 = 0;
            obj->f09 += 1;
        }
        break;
    }
    /* NEEDED (formlint plain variants): reread obj->f44 x2 cached in a new local of the field's own
     * type: 8 differing lines, size 452 -> 448 B.
     */
    obj->f44 = (u16) obj->f44 + (u16) obj->f4C;
    /* NEEDED (formlint plain variants): reread obj->f46 x2 cached in a new local of the field's own
     * type: 14 differing lines, size 452 -> 448 B.
     */
    obj->f46 = (u16) obj->f46 + (u16) obj->f4E;
    /* NEEDED (formlint plain variants): reread obj->f48 x2 cached in a new local of the field's own
     * type: 15 differing lines, size 452 -> 448 B.
     */
    obj->f48 = (u16) obj->f48 + (u16) obj->f50;
    obj->pos.x = (u16) obj->pos.x + (u16) obj->f44;
    obj->pos.y = (u16) obj->pos.y + (u16) obj->f46;
    obj->pos.z = (u16) obj->pos.z + (u16) obj->f48;
    if ((u16) sub->f14 & 4) {
        obj->pos.x = -0x1000;
        obj->pos.y = -0x400;
        obj->pos.z = 0x400;
        sub->f14 = (u16) sub->f14 & 0xFFFB;
    }
    obj->f1C = (u32)obj->pos.x << 0x10;
    obj->f20 = (u32)obj->pos.y << 0x10;
    obj->f24 = (u32)obj->pos.z << 0x10;
}

void func_8010E7F8(StgRec *arg0, s32 *arg1);
void func_8010E924(StgRec *arg0, StgSubTail *arg1);

/* The +0x308 sub-record of the stage record as this handler sees it (PS1-layout: offsets from 0x308 in the comments; the 0x140 byte is StgRec's 0x448). */
typedef struct {
    u8 pad0[0x14];
    s16 f14;        /* 0x14 (StgRec f31C) */
    u8 pad16[0x2];
    s16 f18;        /* 0x18 (StgRec f320) */
    u8 pad1A[0x126];
    u8 f140;        /* 0x140 (StgRec 0x448) */
    u8 pad141[0x3];
} StgSub308;
PS1_LAYOUT(StgSub308, 0x144);

/* Switch on state. Case 0 zeroes sub f18, f4C, f4E and f50 and does state++. Case 1 counts sub f18
 * up to 0xD0 (f50 = -1 at 0, 0 at 0x10, 1 at 0xC0), then zeroes it, sets mask 0x04 in sub f14 and
 * zeroes f4C, f4E and f50. Case 2 counts it up to 0x1F0 (f50 = 1 at 0, 0 at 0x10; f4E = 1 at 0x100,
 * 0 at 0x110; f4E = f50 = -1 at 0x1E0), then zeroes it, ORs sub f14 with 5, zeroes f4C, f4E and f50
 * and sets mask 0x01 in the byte at sub + 0x140. Always then adds f4C, f4E, f50 to f44, f46, f48
 * and those to pos. When sub f14 has mask 0x04 set, pos is set to (0, -0x1A00, -0x600) with state++
 * if state is 1, else to (0, -0xC00, 0x1800), and the mask is cleared. Last f1C, f20 and f24 get
 * pos.x, pos.y and pos.z << 16. */
void func_8010D04C(StgRec *obj, StgSubTail *h) {
    StgSub308 *sub = (StgSub308 *)h;
    s16 counter;

    switch (obj->state) {
    case 0:
        sub->f18 = 0;
        obj->f4C = 0;
        obj->f4E = 0;
        obj->f50 = 0;
        obj->state += 1;
        break;
    case 1:
        counter = sub->f18;
        if (counter < 0xD0) {
            switch (counter) {
            case 0x0:
                obj->f50 = -1;
                break;
            case 0x10:
                obj->f50 = 0;
                break;
            case 0xC0:
                obj->f50 = 1;
                break;
            }
            sub->f18 = (u16) sub->f18 + 1;
        } else {
            sub->f18 = 0;
            sub->f14 = (u16) sub->f14 | 4;
            obj->f4C = 0;
            obj->f4E = 0;
            obj->f50 = 0;
        }
        break;
    case 2:
        counter = sub->f18;
        if (counter < 0x1F0) {
            switch (counter) {
            case 0x0:
                obj->f50 = 1;
                break;
            case 0x10:
                obj->f50 = 0;
                break;
            case 0x100:
                obj->f4E = 1;
                break;
            case 0x110:
                obj->f4E = 0;
                break;
            case 0x1E0:
                obj->f4E = -1;
                obj->f50 = -1;
                break;
            }
            sub->f18 = (u16) sub->f18 + 1;
        } else {
            sub->f18 = 0;
            sub->f14 = (u16) sub->f14 | 5;
            obj->f4C = 0;
            obj->f4E = 0;
            obj->f50 = 0;
            sub->f140 |= 1;
        }
        break;
    }
    /* NEEDED (formlint plain variants): reread obj->f44 x2 cached in a new local of the field's own
     * type: 9 differing lines, size 640 -> 636 B.
     */
    obj->f44 = (u16) obj->f44 + (u16) obj->f4C;
    /* NEEDED (formlint plain variants): reread obj->f46 x2 cached in a new local of the field's own
     * type: 15 differing lines, size 640 -> 636 B.
     */
    obj->f46 = (u16) obj->f46 + (u16) obj->f4E;
    /* NEEDED (formlint plain variants): reread obj->f48 x2 cached in a new local of the field's own
     * type: 16 differing lines, size 640 -> 636 B.
     */
    obj->f48 = (u16) obj->f48 + (u16) obj->f50;
    obj->pos.x = (u16) obj->pos.x + (u16) obj->f44;
    obj->pos.y = (u16) obj->pos.y + (u16) obj->f46;
    obj->pos.z = (u16) obj->pos.z + (u16) obj->f48;
    if ((u16) sub->f14 & 4) {
        if (obj->state == 1) {
            obj->pos.y = -0x1A00;
            obj->pos.x = 0;
            obj->pos.z = -0x600;
            obj->state += 1;
        } else {
            obj->pos.y = -0xC00;
            obj->pos.x = 0;
            obj->pos.z = 0x1800;
        }
        sub->f14 = (u16) sub->f14 & 0xFFFB;
    }
    obj->f1C = (u32)obj->pos.x << 0x10;
    obj->f20 = (u32)obj->pos.y << 0x10;
    obj->f24 = (u32)obj->pos.z << 0x10;
}

/* When state is 0, zeroes sub f18, f4C, f4E and f50 and does state++. Counts sub f18 up while it is
 * below 0x2F8 and sets steps on it (0 gives f4C = 0 and f4E = -1; 0x74 gives f4C = 1 if f09 is 1,
 * else -1; 0x16C gives f4E = 1; 0x17C sets mask 0x04 in sub f14; 0x10 and 0x18C give f4E = 0; 0x274
 * gives f4C = -1 if f09 is 1, else 1; 0x84 and 0x284 give f4C = 0; 0x2E8 gives f4E = -1); at 0x2F8
 * it zeroes sub f18, ORs sub f14 with 5 and zeroes f4C and f4E. Always then adds f4C, f4E, f50 to
 * f44, f46, f48 and those to pos. When sub f14 has mask 0x04 set, pos.x and pos.y become 0 and
 * -0x1A00 with state++ if state is 1, else pos.x = 0x1000 if f09 is 1 (else -0x1000) and pos.y =
 * -0x340, and the mask is cleared. Last f1C, f20 and f24 get pos.x, pos.y and pos.z << 16. */
void func_8010D2CC(StgRec *obj, StgSubTail *sub) {
    s16 counter;
    s16 accel_x; /* the narrow -1/1 value: widening it to s32 changes four lines */

    if (obj->state == 0) {
        sub->f18 = 0;
        obj->f4C = 0;
        obj->f4E = 0;
        obj->f50 = 0;
        obj->state += 1;
    }
    counter = sub->f18;
    if (counter < 0x2F8) {
        switch (counter) {
        case 0x0:
            obj->f4C = 0;
            obj->f4E = -1;
            break;
        case 0x74:
            accel_x = -1;
            /* NEEDED (formlint plain variants): reread obj->f09 x3 cached in a new local of the
             * field's own type: 13 differing lines, size 616 -> 608 B.
             */
            if (obj->f09 == 1) {
                accel_x = 1;
            }
            obj->f4C = accel_x;
            break;
        case 0x16C:
            obj->f4E = 1;
            break;
        case 0x17C:
            sub->f14 = sub->f14 | 4;
            break;
        case 0x10:
        case 0x18C:
            obj->f4E = 0;
            break;
        case 0x274:
            accel_x = 1;
            if (obj->f09 == 1) {
                accel_x = -1;
            }
            obj->f4C = accel_x;
            break;
        case 0x84:
        case 0x284:
            obj->f4C = 0;
            break;
        case 0x2E8:
            obj->f4E = -1;
            break;
        }
        sub->f18 = sub->f18 + 1;
    } else {
        sub->f18 = 0;
        sub->f14 = sub->f14 | 5;
        obj->f4C = 0;
        obj->f4E = 0;
    }
    /* NEEDED (formlint plain variants): reread obj->f44 x2 cached in a new local of the field's own
     * type: 9 differing lines, size 616 -> 612 B.
     */
    obj->f44 = obj->f44 + obj->f4C;
    /* NEEDED (formlint plain variants): reread obj->f46 x2 cached in a new local of the field's own
     * type: 15 differing lines, size 616 -> 612 B.
     */
    obj->f46 = obj->f46 + obj->f4E;
    /* NEEDED (formlint plain variants): reread obj->f48 x2 cached in a new local of the field's own
     * type: 16 differing lines, size 616 -> 612 B.
     */
    obj->f48 = obj->f48 + obj->f50;
    obj->pos.x = obj->pos.x + obj->f44;
    obj->pos.y = obj->pos.y + obj->f46;
    /* NEEDED (formlint plain variants): reread obj->pos.z x2 cached in a new local of the field's
     * own type: 23 differing lines, size 616 -> 612 B.
     */
    obj->pos.z = obj->pos.z + obj->f48;
    if (sub->f14 & 4) {
        if (obj->state == 1) {
            obj->pos.x = 0;
            obj->pos.y = -0x1A00;
            obj->state += 1;
        } else {
            s16 reset_x = -0x1000;
            if (obj->f09 == 1) {
                reset_x = 0x1000;
            }
            obj->pos.x = reset_x;
            obj->pos.y = -0x340;
        }
        sub->f14 = sub->f14 & 0xFFFB;
    }
    obj->f1C = (u32)obj->pos.x << 0x10;
    obj->f20 = (u32)obj->pos.y << 0x10;
    obj->f24 = (u32)obj->pos.z << 0x10;
}

/* When state is 0, zeroes sub f18, f4C, f4E and f50 and does state++. Calls func_8010E7F8(obj,
 * sub) when f09 is 2 or 4, else func_8010E924(obj, sub). Then adds f4C, f4E, f50 to f44, f46,
 * f48 and those to pos. When sub f14 has mask 0x04 set, switches on f09 (5 gives pos (-0x1000,
 * -0x340, 0x600); 6 gives (0x1000, -0x340, 0x600); 2 and 4 give (0, -0xC00, 0x1800)) and clears
 * that mask. Last f1C, f20 and f24 get pos.x, pos.y and pos.z << 16. */
void func_8010D534(StgRec *obj, StgSubTail *sub) {
    u8 step;
    /* NEEDED (formlint plain variants): local reset_step: u8 -> u32: 1 differing lines.
     */
    u8 reset_step;

    if (obj->state == 0) {
        sub->f18 = 0;
        obj->f4C = 0;
        obj->f4E = 0;
        obj->f50 = 0;
        obj->state += 1;
    }
    step = obj->f09;
    if ((step == 2) || (step == 4)) {
        func_8010E7F8(obj, (s32 *) sub);
    } else {
        func_8010E924(obj, sub);
    }
    /* NEEDED (formlint plain variants): reread obj->f44 x2 cached in a new local of the field's own
     * type: 14 differing lines, size 440 -> 436 B.
     */
    obj->f44 = (u16) obj->f44 + (u16) obj->f4C;
    /* NEEDED (formlint plain variants): reread obj->f46 x2 cached in a new local of the field's own
     * type: 20 differing lines, size 440 -> 436 B.
     */
    obj->f46 = (u16) obj->f46 + (u16) obj->f4E;
    /* NEEDED (formlint plain variants): reread obj->f48 x2 cached in a new local of the field's own
     * type: 21 differing lines, size 440 -> 436 B.
     */
    obj->f48 = (u16) obj->f48 + (u16) obj->f50;
    obj->pos.x = (u16) obj->pos.x + (u16) obj->f44;
    obj->pos.y = (u16) obj->pos.y + (u16) obj->f46;
    obj->pos.z = (u16) obj->pos.z + (u16) obj->f48;
    if ((u16) sub->f14 & 4) {
        reset_step = obj->f09;
        switch (reset_step) {
        case 5:
            obj->pos.x = -0x1000;
            obj->pos.y = -0x340;
            obj->pos.z = 0x600;
            break;
        case 6:
            obj->pos.x = 0x1000;
            obj->pos.y = -0x340;
            obj->pos.z = 0x600;
            break;
        case 4:
        case 2:
            obj->pos.y = -0xC00;
            obj->pos.x = 0;
            obj->pos.z = 0x1800;
            break;
        }
        sub->f14 = (u16) sub->f14 & 0xFFFB;
    }
    obj->f1C = (u32)obj->pos.x << 0x10;
    obj->f20 = (u32)obj->pos.y << 0x10;
    obj->f24 = (u32)obj->pos.z << 0x10;
}

/* The part of the second record the function reads (PS1-layout): a flag halfword at 0x14, a halfword with a 3-bit field at 0x16, a timer
 * halfword at 0x18, a base halfword at 0x1C, three byte counters at 0x13C..0x13E, a flag byte at 0x140 and a word at 0x144. */
typedef struct {
    u8 pad0[0x14];
    u16 f14;        /* 0x14 */
    u16 f16;        /* 0x16 */
    s16 f18;        /* 0x18 */
    u16 pad1A;
    u16 f1C;        /* 0x1C */
    u8 pad1E[0x11E];
    u8 f13C;        /* 0x13C */
    u8 f13D;        /* 0x13D */
    u8 f13E;        /* 0x13E */
    u8 pad13F;
    u8 f140;        /* 0x140 */
    u8 pad141[3];
    s32 f144;       /* 0x144 */
} StgCounters;
PS1_LAYOUT(StgCounters, 0x148);
void func_8010ECD4(StgRec *arg0, StgCounters *arg1);
void func_8010EE0C(StgRec *arg0, StgRec *arg1, s32 arg2);
void func_8010EFC8(StgRec *arg0, StgRec *arg1, s32 arg2);

extern s16 D_800BBCF8[];

/* Works on the counter buffer at sub. When state is 0, clears the word at +0x144, increments the
 * byte at +0x13C if f09 is 7, else the byte at +0x13D, saves pos.y in +0x1C and clears +0x18; with
 * mask 0x40 set in the halfword at +0x14 it ORs that with 1 and returns, else state++. While the
 * halfword at +0x18 is below 0xC0 it picks sel from it (0x14 and 0x74 give 0, 0x28 and 0x88 give 1,
 * 0x3C and 0x9C give 2) and increments it; otherwise it zeroes it and calls func_8010ECD4(obj,
 * sub). Calls func_8010EE0C(obj, sub, sel) when sel was set. When +0x18 equals 0xC0, sets mask
 * 0x04 in the byte at +0x140 if it is clear and the word at +0x144 is nonzero. With mask 0x40 set
 * in +0x14 and (+0x18 & 0x3F) zero, zeroes +0x18 and sets mask 0x01 in +0x14. Last pos.y = (+0x1C)
 * + (D_800BBCF8[+0x18 & 0x3F] * 0x400 >> 16) and f20 = pos.y << 16. */
void func_8010D6EC(StgRec *obj, StgSubTail *sub) {
    StgCounters *ctr = (StgCounters *)sub; /* PS1-layout: the table passes the record as StgSubTail; this function views it as the counter record */
    s32 sel = -1;
    s32 y;
    s32 flags;

    if (obj->state == 0) {
        ctr->f144 = 0;
        if (obj->f09 == 7) {
            ctr->f13C += 1;
        } else {
            ctr->f13D += 1;
        }
        ctr->f1C = obj->pos.y;
        ctr->f18 = 0;
        flags = ctr->f14;
        if (flags & 0x40) {
            ctr->f14 = flags | 1;
            return;
        }
        obj->state += 1;
    }
    if (ctr->f18 < 0xC0) {
        switch (ctr->f18) {
        case 0x74:
        case 0x14:
            sel = 0;
            break;
        case 0x88:
        case 0x28:
            sel = 1;
            break;
        case 0x3C:
        case 0x9C:
            sel = 2;
            break;
        }
        ctr->f18 = ctr->f18 + 1;
    } else {
        ctr->f18 = 0;
        func_8010ECD4(obj, ctr);
    }
    if (sel != -1) {
        func_8010EE0C(obj, (StgRec *)ctr, sel);
    }
    if (ctr->f18 == 0xC0) {
        if (!(ctr->f140 & 4) && (ctr->f144 != 0)) {
            ctr->f140 |= 4;
        }
    }
    if ((ctr->f14 & 0x40) && !(ctr->f18 & 0x3F)) {
        ctr->f18 = 0;
        ctr->f14 |= 1;
    }
    y = ctr->f1C + (D_800BBCF8[ctr->f18 & 0x3F] * 0x400 >> 16); /* matching form: a plain >> 6 of the table entry compiles to lhu, sll 16, sra 22; the original loads it with lh, sra 6 */
    obj->pos.y = y;
    obj->f20 = (u32)y << 0x10;
}

/* Sibling of func_8010D6EC on the same counter record, a 0xC0-step ramp: at state 0 saves pos.y in +0x1C, clears +0x18 and bumps
 * the byte +0x13E (mask 0x40 of +0x14 set: ORs 1 into it and returns). Then +0x18 counts up; below 0xC0 each multiple of 24
 * calls func_8010EFC8 with its index, at 0x100 it restarts and calls func_8010ECD4. pos.y = +0x1C + a table wave. */
/* Advances the 0x100-step counter ramp, dispatches its 24-step selections and updates pos.y.
 * The owning object and the wave table remain unidentified, so the offset names stay. */
void func_8010D908(StgRec *obj, StgSubTail *sub) {
    StgCounters *ctr = (StgCounters *)sub; /* PS1-layout: the table passes the record as StgSubTail; this function views it as the counter record */
    s32 selection = -1;
    s32 y;
    s32 flags;
    u16 base_y; /* narrow: the stores to +0x18 and +0x1C come after the loads of +0x16 and +0x14; widening it to u32 or s32 changes 1 line */

    if (obj->state == 0) {
        /* Carry Q2 (2026-11-11): obj and ctr may alias; read obj->pos.y before
         * ctr->f13E changes. No temp-free store order matches (ctstudy1 S2). */
        base_y = obj->pos.y;
        ctr->f13E += 1;
        flags = ctr->f14;
        ctr->f18 = 0;
        ctr->f1C = base_y;
        if (flags & 0x40) {
            ctr->f14 = flags | 1;
            return;
        }
        obj->state += 1;
    }
    if (ctr->f18 < 0x100) {
        if (ctr->f18 < 0xC0 && ctr->f18 % 24 == 0) {
            selection = ctr->f18 / 24;
        }
        ctr->f18 = ctr->f18 + 1;
    } else {
        ctr->f18 = 0;
        func_8010ECD4(obj, ctr);
    }
    if (selection != -1) {
        func_8010EFC8(obj, (StgRec *)ctr, selection);
    }
    if ((ctr->f14 & 0x40) && !(ctr->f18 & 0x3F)) {
        ctr->f18 = 0;
        ctr->f14 |= 1;
    }
    y = ctr->f1C + (D_800BBCF8[ctr->f18 & 0x3F] * 0x400 >> 16); /* matching form: as in func_8010D6EC (lh, sra 6) */
    obj->pos.y = y;
    obj->f20 = (u32)y << 0x10;
}

/* The effect-owner record: the two effect records it spawned (by address, at +4 and +8) and the sway counters (PS1-layout, 0x144 bytes viewed). */
typedef struct {
    u8 pad0[0x4];
    u32 f04;        /* 0x04, address of a StgRec */
    u32 f08;        /* 0x08, address of a StgRec */
    u8 padC[0x8];
    u16 f14;        /* 0x14 */
    u8 pad16[0x2];
    s16 f18;        /* 0x18 */
    u16 f1A;        /* 0x1A */
    u16 f1C;        /* 0x1C */
    u8 pad1E[0x122];
    u8 f140;        /* 0x140 */
    u8 pad141[0x3];
} StgFxHold;
void func_8010EA58(StgRec *arg0, s32 *arg1);

extern u16 D_8011BEC8[3]; /* the three offsets 0x8011BEC8/CA/CC as one table: three scalar externs let cc1 hoist the loads above the pos stores (12 lines differ, 8 bytes shorter) */

/* The two effect records a caller keeps by address at +4 and +8 (PS1-layout, 0xC bytes viewed). */
typedef struct {
    u8 pad0[0x4];
    u32 f04;
    u32 f08;
} StgFxPair;
void func_8010F0D8(StgRec *arg0, StgFxPair *arg1);

void func_800318D8(u8 *);

/* Switch on state. Case 0 zeroes the halfwords f18 and f1A and f4E and f50 of the record, state++
 * and falls into case 1, which calls func_8010EA58. Case 2 ORs the byte f140 with 0x40, calls
 * func_8010F0D8 and does state++. Case 3 waits until the record held at the word f04 or the one at
 * f08 is non-NULL with f0C nonzero, then sets f18 = 0 and state++. Case 4 counts f18 up to 0x5A (at
 * f18 == 0 it ORs 0x80 into f0C of each non-NULL held record and zeroes the words f04 and f08),
 * then sets state = 2. When state >= 2 afterwards, pos.y = f1C + (D_800BBCF8[f1A & 0x3F] * 0x400 >>
 * 16) and f20 = pos.y << 16; each non-NULL held record gets pos.y = pos.y + D_8011BEC8[1]; f1A++
 * and, when (f14 & 0x100) is set and (f1A & 0x3F) == 0, func_800318D8 is called on each non-NULL
 * held record and f14 is ORed with 1. */
void func_8010DA94(StgRec *obj, StgSubTail *sub) {
    StgFxHold *fx = (StgFxHold *)sub; /* PS1-layout: the table passes the record as StgSubTail; this function views it as the effect owner */
    StgRec *e;
    StgRec *e1;
    StgRec *e2;
    StgRec *e3;
    StgRec *e4;
    s32 y;

    switch (obj->state) {
    case 0:
        fx->f18 = 0;
        fx->f1A = 0;
        obj->f4E = 0;
        obj->f50 = 0;
        obj->state += 1;
        /* fallthrough */
    case 1:
        func_8010EA58(obj, (s32 *)fx);
        break;
    case 2:
        fx->f140 |= 0x40;
        func_8010F0D8(obj, (StgFxPair *)fx);
        obj->state = obj->state + 1;
        break;
    case 3:
        e1 = PS1_P(StgRec, fx->f04);
        if ((e1 != NULL && e1->f0C != 0) || ((e2 = PS1_P(StgRec, fx->f08)) != NULL && e2->f0C != 0)) {
            fx->f18 = 0;
            obj->state = obj->state + 1;
        }
        break;
    case 4:
        if (fx->f18 < 0x5A) {
            if (fx->f18 == 0) {
                e3 = PS1_P(StgRec, fx->f04);
                if (e3 != NULL) {
                    e3->f0C = e3->f0C | 0x80;
                    fx->f04 = 0;
                }
                e4 = PS1_P(StgRec, fx->f08);
                if (e4 != NULL) {
                    e4->f0C = e4->f0C | 0x80;
                    fx->f08 = 0;
                }
            }
            fx->f18 = fx->f18 + 1;
        } else {
            obj->state = 2;
        }
        break;
    }
    if (obj->state >= 2) {
        y = fx->f1C + (D_800BBCF8[fx->f1A & 0x3F] * 0x400 >> 16); /* matching form: a plain >> 6 of the table entry compiles to lhu, sll 16, sra 22; the original loads it with lh, sra 6 */
        obj->pos.y = y;
        obj->f20 = (u32)y << 16;
        e = PS1_P(StgRec, fx->f04);
        if (e != NULL) {
            e->pos.y = obj->pos.y + D_8011BEC8[1]; /* pos.y is reread, not cached in a local: caching it changes 11 lines and shrinks the function from 636 to 628 bytes */
        }
        e = PS1_P(StgRec, fx->f08);
        if (e != NULL) {
            e->pos.y = obj->pos.y + D_8011BEC8[1]; /* pos.y is reread, as above */
        }
        fx->f1A = fx->f1A + 1;
        if ((fx->f14 & 0x100) && (fx->f1A & 0x3F) == 0) {
            e = PS1_P(StgRec, fx->f04);
            if (e != NULL) {
                func_800318D8((u8 *)e);
            }
            e = PS1_P(StgRec, fx->f08);
            if (e != NULL) {
                func_800318D8((u8 *)e);
            }
            fx->f14 = fx->f14 | 1;
        }
    }
}

/* The per-frame countdown of the twelve slots of the point buffer: the slot's link word (low 24 bits: the amount, bits 0x18000000: armed) takes its
 * timer down, and a timer that runs out clears the slot, sets a flag bit in the record at +0xC/+0x10 and starts the effect for the point. */
/* The per-frame countdown of the twelve slots of the point buffer: the slot's link word (low 24 bits: the amount, bits 0x18000000: armed) takes its
 * timer down, and a timer that runs out clears the slot, sets a flag bit in the record at +0xC/+0x10 and starts the effect for the point. */
/* Subtract armed link amounts from the point timers.
 * Slots 0 and 10, and 1 and 11, share timers and are applied together.
 * On expiry, clear the point slot, flag its linked record and emit the point effect. */
void St17_step_point_timers(ObjHdr *header, s32 *buffer) {
    /* the record and the buffer as locals cast from the parameters (the handler form): with typed parameters the allocator swaps obj and pt (16 lines) */
    StgRec *actor = (StgRec *)header;
    StgPoints *points = (StgPoints *)buffer;
    StgPos *point;
    s16 slot; /* stays s16: the asm sign-extends the index after the increment (sll/sra 16 before the loop comparison at 0x8010DF18/0x8010DF1C); an s32 index also changes 116 lines and shrinks the function from 1108 to 1080 bytes */
    s32 amount_for_0; /* the amount of slots 0 and 10, 1 and 11, 9: three pending decrements, applied after the loop */
    s32 amount_for_1;
    s32 amount_for_9;
    u32 link;
    u32 amount;
    u8 *linked_record;
    u8 flags; /* stays u8: an s32 or u32 copy changes 10 lines and shrinks the function from 1108 to 1100 bytes */

    point = points->pts;
    slot = 0;
    amount_for_9 = 0;
    amount_for_0 = 0;
    amount_for_1 = 0;
    do {
        link = points->links[slot].f0;
        amount = link & 0x00FFFFFF; /* the 24-bit amount, not an OT address: written 0x00FFFFFF for the pc-check otmask lint */
        if (amount != 0) {
            point = &points->pts[slot];
            if (points->f130[slot] == 0xFF && (link & 0x18000000)) {
                switch (slot) {
                case 9:
                    amount_for_9 = amount;
                    break;
                case 0:
                case 10:
                    amount_for_0 = amount;
                    break;
                case 1:
                case 11:
                    amount_for_1 = amount;
                    break;
                default:
                    *(u16 *)((u8 *)points + 0xA0 + slot * 2) -= amount; /* PS1-layout */
                    if ((s16)*(u16 *)((u8 *)points + 0xA0 + slot * 2) <= 0) { /* PS1-layout */
                        *(u16 *)((u8 *)points + 0xA0 + slot * 2) = 0; /* PS1-layout */
                        points->f130[slot] = 0;
                        switch (slot) {
                        case 2:
                            linked_record = PS1_P(u8, *(u32 *)((u8 *)points + 0xC)); /* PS1-layout */
                            linked_record[0xC] |= 1; /* PS1-layout */
                            break;
                        case 3:
                            linked_record = PS1_P(u8, *(u32 *)((u8 *)points + 0x10)); /* PS1-layout */
                            linked_record[0xC] |= 1; /* PS1-layout */
                            break;
                        case 4:
                            linked_record = PS1_P(u8, *(u32 *)((u8 *)points + 0x10)); /* PS1-layout */
                            linked_record[0xC] |= 2; /* PS1-layout */
                            break;
                        case 5:
                            linked_record = PS1_P(u8, *(u32 *)((u8 *)points + 0x10)); /* PS1-layout */
                            linked_record[0xC] |= 4; /* PS1-layout */
                            break;
                        case 6:
                            linked_record = PS1_P(u8, *(u32 *)((u8 *)points + 0x10)); /* PS1-layout */
                            linked_record[0xD] |= 1; /* PS1-layout */
                            break;
                        case 7:
                            linked_record = PS1_P(u8, *(u32 *)((u8 *)points + 0x10)); /* PS1-layout */
                            linked_record[0xD] |= 2; /* PS1-layout */
                            break;
                        case 8:
                            linked_record = PS1_P(u8, *(u32 *)((u8 *)points + 0x10)); /* PS1-layout */
                            linked_record[0xD] |= 4; /* PS1-layout */
                            break;
                        }
                    }
                    func_8001A050(0xA0, point);
                    func_8010EBC0(actor, (u8 *)points, slot, 0x7FFF);
                    break;
                }
            } else {
                func_8001A050(0x9B, point);
            }
        }
        slot++;
    } while (slot < 0xC);
    if (amount_for_0 != 0) {
        *(u16 *)((u8 *)points + 0xA0) -= amount_for_0; /* PS1-layout */
        if ((s16)*(u16 *)((u8 *)points + 0xA0) <= 0) { /* PS1-layout */
            linked_record = PS1_P(u8, *(u32 *)((u8 *)points + 0xC)); /* PS1-layout */
            *(u16 *)((u8 *)points + 0xA0) = 0; /* PS1-layout */
            *((u8 *)points + 0x13A) = 0; /* PS1-layout */
            points->f130[0] = 0;
            linked_record[0xC] |= 2; /* PS1-layout */
        }
        *(u16 *)((u8 *)points + 0xB4) = *(u16 *)((u8 *)points + 0xA0); /* PS1-layout */
        func_8001A050(0xA0, (StgPos *)((u8 *)points + 0x70)); /* PS1-layout */
        func_8010EBC0(actor, (u8 *)points, 0, 0x7FFF);
    }
    if (amount_for_1 != 0) {
        *(u16 *)((u8 *)points + 0xA2) -= amount_for_1; /* PS1-layout */
        if ((s16)*(u16 *)((u8 *)points + 0xA2) <= 0) { /* PS1-layout */
            linked_record = PS1_P(u8, *(u32 *)((u8 *)points + 0xC)); /* PS1-layout */
            *(u16 *)((u8 *)points + 0xA2) = 0; /* PS1-layout */
            *((u8 *)points + 0x13B) = 0; /* PS1-layout */
            points->f130[1] = 0;
            linked_record[0xC] |= 4; /* PS1-layout */
        }
        *(u16 *)((u8 *)points + 0xB6) = *(u16 *)((u8 *)points + 0xA2); /* PS1-layout */
        func_8001A050(0xA0, (StgPos *)((u8 *)points + 0x78)); /* PS1-layout */
        func_8010EBC0(actor, (u8 *)points, 1, 0x7FFF);
    }
    if (amount_for_9 != 0) {
        if (points->f14 & 0x80) {
            *(u16 *)((u8 *)points + 0xB2) -= amount_for_9; /* PS1-layout */
            if ((s16)*(u16 *)((u8 *)points + 0xB2) <= 0) { /* PS1-layout */
                *(u16 *)((u8 *)points + 0xB2) = 0; /* PS1-layout */
                *((u8 *)points + 0x139) = 0; /* PS1-layout */
                points->f141 |= 0x70;
                points->f14 |= 0x100;
            }
            func_8010EBC0(actor, (u8 *)points, 9, 0x7FFF);
            func_8001A050(0xA0, (StgPos *)((u8 *)points + 0x68)); /* PS1-layout */
        } else {
            func_8001A050(0x9B, point);
        }
    }
    actor->fB2 = actor->f6E;
    actor->f6E = *(u16 *)((u8 *)points + 0xA4) + (*(u16 *)((u8 *)points + 0xA2) + (*(u16 *)((u8 *)points + 0xB2) + *(u16 *)((u8 *)points + 0xA0))); /* PS1-layout */
    flags = points->f141;
    if ((flags & 1) && !(flags & 2) && actor->fB2 != actor->f6E) {
        points->f140 |= 2;
        points->f141 |= 4;
    }
    if (!(points->f14 & 0x40) && (*(u32 *)((u8 *)points + 0x130) & 0x00FFFFFF) == 0x10101) { /* PS1-layout: the flags 0x130..0x132 as one word; 0x00FFFFFF for the otmask lint */
        points->f141 |= 0xF;
        points->f14 |= 0x40;
    }
}

/* StgRec seen as 4-byte slots from +0xF8 (PS1-layout): byte 3 of slot i + 1 is the flag of point i. */
typedef struct {
    u8 pad0[0xF8];
    s8 slot[11][4];
} StgRecF8;
PS1_LAYOUT(StgRecF8, 0x124);

/* Loops point_index over 0 to 9. When f130[point_index] is 0 it allocates an entry with func_80031618 and, if that is
 * non-NULL, sets its kind to 1 and byte +4 to 0, then switches on point_index (2, 0, 1 and 9 set f2 = 0x14,
 * f3 = 1, 2, 3 and 4 respectively, f0E = 0 and the word at +0x44 to the address of points->pts[point_index]; any
 * other point_index sets kind = 5, f2 = 0x80, f3 = 0x41, copies points->pts[point_index] to f38, sets f0D = 1, sets slot[point_index +
 * 1][3] of the record to -1 and calls func_8001A050(0xA1, &points->pts[point_index])); f130[point_index] = 1 is set whether or
 * not the allocation succeeded. Else when f130[point_index] is 1 and point_index is 0, 1 or 2 it counts active_count. After the
 * loop, when active_count == 3 and mask 0x10 of f141 is clear it ORs f140 with 0x10, else when active_count == 1 and mask
 * 0x08 of f141 is clear it ORs f140 with 8. Then, when f142 has mask 0x01, each f130[point_index] for point_index = 3
 * to 8 that is not 0xFF is incremented; when it reaches 0xFF it sets slot[point_index + 1][3] of the record
 * to 0, copies the halfword at +0xB8 + point_index * 2 to +0xA0 + point_index * 2 and clears one mask in byte 0xC (point_index =
 * 3, 4, 5: ~1, ~2, ~4) or byte 0xD (point_index = 6, 7, 8: ~1, ~2, ~4) of the record whose address is the
 * word at +0x10. */
/* Update records spawned at the ten attachment points before state dispatch.
 * Track the primary spawns for the parent's flags and clear expired
 * secondary spawns from the linked slots. */
void Stg_update_attachment_spawns(StgRec *actor, StgPoints *points) {
    StgFx *spawn;
    s16 point_index; /* stays s16: the asm sign-extends it after each increment (sll/sra 16 at 0x8010E30C/0x8010E310 and 0x8010E4D0/0x8010E4D4); an s32 index also changes 114 lines and shrinks the function from 944 to 860 bytes */
    s16 active_count; /* stays s16: the asm sign-extends the count after its increment (sll/sra 16 at 0x8010E320/0x8010E324); an s32 count also changes 22 lines (944 -> 928 bytes) */

    active_count = 0;
    for (point_index = 0; point_index < 10; point_index++) {
        if (points->f130[point_index] == 0) {
            spawn = (StgFx *)func_80031618();
            if (spawn != NULL) {
                spawn->kind = 1;
                *((u8 *)spawn + 4) = 0; /* PS1-layout: StgFx pad4 */
                /* the cases in the asm's order (2, 0, 1, 9) and their f2/f3 stores in its order */
                switch (point_index) {
                case 2:
                    spawn->f2 = 0x14;
                    spawn->f3 = 1;
                    spawn->f0E = 0;
                    *(u32 *)((u8 *)spawn + 0x44) = PS1_A(&points->pts[2]); /* PS1-layout: StgFx pad44 */
                    break;
                case 0:
                    spawn->f2 = 0x14;
                    spawn->f3 = 2;
                    spawn->f0E = 0;
                    *(u32 *)((u8 *)spawn + 0x44) = PS1_A(&points->pts[0]); /* PS1-layout: StgFx pad44 */
                    break;
                case 1:
                    spawn->f3 = 3;
                    spawn->f2 = 0x14;
                    spawn->f0E = 0;
                    *(u32 *)((u8 *)spawn + 0x44) = PS1_A(&points->pts[1]); /* PS1-layout: StgFx pad44 */
                    break;
                case 9:
                    spawn->f3 = 4;
                    spawn->f2 = 0x14;
                    spawn->f0E = 0;
                    *(u32 *)((u8 *)spawn + 0x44) = PS1_A(&points->pts[9]); /* PS1-layout: StgFx pad44 */
                    break;
                default:
                    spawn->kind = 5;
                    spawn->f2 = 0x80;
                    spawn->f3 = 0x41;
                    spawn->f38 = points->pts[point_index];
                    spawn->f0D = 1;
                    ((StgRecF8 *)actor)->slot[point_index + 1][3] = -1; /* PS1-layout */
                    func_8001A050(0xA1, &points->pts[point_index]);
                    break;
                }
            }
            points->f130[point_index] = 1;
        } else if (points->f130[point_index] == 1) {
            if (point_index == 2 || point_index == 0 || point_index == 1) {
                active_count++;
            }
        }
    }
    /* f141 is read in each test: one cached read changes 20 lines (944 -> 928 bytes) */
    if (active_count == 3 && !(points->f141 & 0x10)) {
        points->f140 |= 0x10;
    } else if (active_count == 1 && !(points->f141 & 8)) {
        points->f140 |= 8;
    }
    if (points->f142 & 1) {
        /* a while loop with the increment at the end of the body (the form the original has) */
        point_index = 3;
        while (point_index < 9) {
            if (points->f130[point_index] != 0xFF) {
                points->f130[point_index]++;
                if (points->f130[point_index] == 0xFF) {
                    ((StgRecF8 *)actor)->slot[point_index + 1][3] = 0; /* PS1-layout */
                    *(u16 *)((u8 *)points + 0xA0 + point_index * 2) = *(u16 *)((u8 *)points + 0xB8 + point_index * 2); /* PS1-layout */
                    /* the flag bytes are s8: through u8 the masks narrow to andi 0xFE/0xFD/0xFB instead of the hoisted -2/-3/-5 */
                    switch (point_index) {
                    case 3:
                        PS1_P(s8, *(u32 *)((u8 *)points + 0x10))[0xC] &= ~1; /* PS1-layout */
                        break;
                    case 4:
                        PS1_P(s8, *(u32 *)((u8 *)points + 0x10))[0xC] &= ~2; /* PS1-layout */
                        break;
                    case 5:
                        PS1_P(s8, *(u32 *)((u8 *)points + 0x10))[0xC] &= ~4; /* PS1-layout */
                        break;
                    case 6:
                        PS1_P(s8, *(u32 *)((u8 *)points + 0x10))[0xD] &= ~1; /* PS1-layout */
                        break;
                    case 7:
                        PS1_P(s8, *(u32 *)((u8 *)points + 0x10))[0xD] &= ~2; /* PS1-layout */
                        break;
                    case 8:
                        PS1_P(s8, *(u32 *)((u8 *)points + 0x10))[0xD] &= ~4; /* PS1-layout */
                        break;
                    }
                }
            }
            point_index++;
        }
    }
}

void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);


/* For each of 16 points, pts[i] = D_8011BE40[i] xyz plus the record's pos xyz, and for the first 12
 * sets links[i].f0 = 0. Then for the first 12 calls func_800341BC on pts[i] with D_8011BE40[i].w,
 * the record's f01 and links[i] (constants 0, 0x8000, 0x04880000, 0, 0x80), and finally
 * func_80051B68(rec, 1, -1, 0). */
void func_8010E514(StgRec *obj, StgPoints *points) {
    s16 i; /* narrow: the asm re-extends the counter with an sll/sra pair by 0x10 on each use */

    for (i = 0; i < 0x10; i++) {
        StgPos *pt = (StgPos *)((u8 *)points + (i * 8 + 0x20)); /* PS1-layout */

        pt->x = D_8011BE40[i].x + obj->pos.x;
        pt->y = D_8011BE40[i].y + obj->pos.y;
        pt->z = D_8011BE40[i].z + obj->pos.z;
        if (i < 0xC) {
            points->links[i].f0 = 0;
        }
    }
    for (i = 0; i < 0xC; i++) {
        func_800341BC((u8 *)&points->pts[i], D_8011BE40[i].w, 0, 0x8000, obj->f01, (u8 *)&points->links[i], 0x04880000, 0, 0x80);
    }
    func_80051B68((u8 *)obj, 1, -1, 0);
}

void Cd_enqueue_2(s32, s32, s32);
void func_80053AA4(s32);
extern u32 D_80098A58;
extern s8 D_8011BED0[];

/* Switch on f0B. Case 0 sets f0B = 3 and returns when f141 is 0x7F; otherwise it scans f13F from 0
 * to 6 and sets f0B = 1 at the first index with its mask set in f140 and clear in f141. Case 1,
 * when the mask 0x800000 of D_80098A58 is clear, calls func_80053A08(4, D_8011BED0[f13F]), sets the
 * mask 1 << f13F in f141 and f0B = 2; otherwise, when that mask is already set in f141, it calls
 * func_80053AA4(4) and Cd_enqueue_2(0, 1, 0) and sets f0B = 0. Case 2 sets f0B = 0 when the mask
 * 0x800000 of D_80098A58 is clear. */
void func_8010E660(StgRec *obj, StgPoints *points) {
    switch (obj->f0B) {
    case 0:
        if (points->f141 == 0x7F) {
            obj->f0B = 3;
            return;
        }
        for (points->f13F = 0; points->f13F < 7; points->f13F++) {
            if (((points->f140 >> points->f13F) & 1) && !((points->f141 >> points->f13F) & 1)) {
                obj->f0B = 1;
                return;
            }
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x800000)) {
            func_80053A08(4, D_8011BED0[points->f13F]);
            points->f141 |= 1U << points->f13F;
            obj->f0B = 2;
        } else if ((points->f141 >> points->f13F) & 1) {
            func_80053AA4(4);
            Cd_enqueue_2(0, 1, 0);
            obj->f0B = 0;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x800000)) {
            obj->f0B = 0;
        }
        break;
    }
}

/* Steps the halfword counter at +0x18 of sub_words. While it is below 0x1BC (signed), a switch on it sets
 * f50, f4C, f4E (0 gives f50 = 1; 0xAC gives f4C = 1 when f09 is 2, else -1; 0xBC gives f4C = 0;
 * 0x120 gives f4E = f50 = -1; 0x130 gives f4E = 0 and then, like 0x10, f50 = 0; 0x1AC gives f4C = -1
 * when f09 is 2, else 1, and f4E = 1) and the counter is incremented. From 0x1BC on it is set to 0,
 * the halfword at +0x14 is ORed with 5 and f4C, f4E, f50 are zeroed. */
void func_8010E7F8(StgRec *obj, s32 *sub_words) {
    s16 t = *(s16 *)((u8 *)sub_words + 0x18); /* PS1-layout */
    s16 v;

    if (t < 0x1BC) {
        switch (t) {
        case 0x0:
            obj->f50 = 1;
            break;
        case 0xAC:
            v = -1;
            /* NEEDED (formlint plain variants): reread obj->f09 x2 cached in a new local of the
             * field's own type: 25 differing lines, size 300 -> 296 B.
             */
            if (obj->f09 == 2) {
                v = 1;
            }
            obj->f4C = v;
            break;
        case 0xBC:
            obj->f4C = 0;
            break;
        case 0x120:
            obj->f4E = -1;
            obj->f50 = -1;
            break;
        case 0x130:
            obj->f4E = 0;
            /* fallthrough */
        case 0x10:
            obj->f50 = 0;
            break;
        case 0x1AC:
            v = 1;
            if (obj->f09 == 2) {
                v = -1;
            }
            obj->f4C = v;
            obj->f4E = 1;
            break;
        }
        *(u16 *)((u8 *)sub_words + 0x18) = *(u16 *)((u8 *)sub_words + 0x18) + 1; /* PS1-layout */
        return;
    }
    *(s16 *)((u8 *)sub_words + 0x18) = 0; /* PS1-layout */
    *(u16 *)((u8 *)sub_words + 0x14) = *(u16 *)((u8 *)sub_words + 0x14) | 5; /* PS1-layout */
    obj->f4C = 0;
    obj->f4E = 0;
    obj->f50 = 0;
}

/* Steps the halfword f18 of sub. While it is below 0x1BC (signed), a switch on it sets f4C, f4E,
 * f50 (0 gives f4C = 1 when f09 is 6, else -1, and f4E = 1; 0x10 zeroes f4C and f4E; 0x8C sets f4E
 * = f50 = -1; 0x9C zeroes f4E and f50; 0x100 gives f4C = -1 when f09 is 6, else 1; 0x110 zeroes
 * f4C; 0x1AC sets f50 = 1) and f18 is incremented. From 0x1BC on f18 is set to 0, f14 is ORed with
 * 5 and f4C, f4E, f50 are zeroed. */
void func_8010E924(StgRec *obj, StgSubTail *sub) {
    s16 step = sub->f18;

    if (step < 0x1BC) {
        switch (step) {
        case 0:
            /* NEEDED (formlint plain variants): reread obj->f09 x2 cached in a new local of the
             * field's own type: 36 differing lines, size 308 -> 312 B.
             */
            obj->f4C = obj->f09 == 6 ? 1 : -1;
            obj->f4E = 1;
            break;
        case 0x10:
            obj->f4C = 0;
            obj->f4E = 0;
            break;
        case 0x8C:
            obj->f4E = -1;
            obj->f50 = -1;
            break;
        case 0x9C:
            obj->f4E = 0;
            obj->f50 = 0;
            break;
        case 0x100:
            obj->f4C = obj->f09 == 6 ? -1 : 1;
            break;
        case 0x110:
            obj->f4C = 0;
            break;
        case 0x1AC:
            obj->f50 = 1;
            break;
        }
        sub->f18 = (u16)sub->f18 + 1;
        return;
    }
    sub->f18 = 0;
    sub->f14 = (u16)sub->f14 | 5;
    obj->f4C = 0;
    obj->f4E = 0;
    obj->f50 = 0;
}

/* Steps the halfword at +0x18 of sub_words. While it is below 0xB0 (signed), a switch on it sets f4E and
 * f50 (0 ORs the byte at +0x140 with 0x20 and sets both to 1; 0x10 zeroes both; 0x30 zeroes f50;
 * 0x20 sets f50 = -1; 0xA0 sets f4E = -1) and the counter is incremented; otherwise it is set to 0,
 * the halfword at +0x14 is ORed with 0x84, f4E and f50 are zeroed and state++. In both cases f46 +=
 * f4E, f48 += f50, pos.y += f46, pos.z += f48; when the halfword at +0x14 has mask 4 it sets pos.x
 * = 0, the halfword at +0x1C = -0x200, pos.y = -0x200, pos.z = 0x1A00 and clears that mask. Finally
 * f20 = pos.y << 16 and f24 = pos.z << 16. */
void func_8010EA58(StgRec *obj, s32 *sub_words) {
    s16 t = *(s16 *)((u8 *)sub_words + 0x18); /* PS1-layout */

    if (t < 0xB0) {
        switch (t) {
        case 0x0:
            *(u8 *)((u8 *)sub_words + 0x140) = *(u8 *)((u8 *)sub_words + 0x140) | 0x20; /* PS1-layout */
            obj->f4E = 1;
            obj->f50 = 1;
            break;
        case 0x10:
            obj->f4E = 0;
            obj->f50 = 0;
            break;
        case 0x30:
            obj->f50 = 0;
            break;
        case 0x20:
            obj->f50 = -1;
            break;
        case 0xA0:
            obj->f4E = -1;
            break;
        }
        *(s16 *)((u8 *)sub_words + 0x18) = (u16)*(s16 *)((u8 *)sub_words + 0x18) + 1; /* PS1-layout */
    } else {
        *(s16 *)((u8 *)sub_words + 0x18) = 0; /* PS1-layout */
        *(u16 *)((u8 *)sub_words + 0x14) = *(u16 *)((u8 *)sub_words + 0x14) | 0x84; /* PS1-layout */
        obj->f4E = 0;
        obj->f50 = 0;
        obj->state = obj->state + 1;
    }
    /* NEEDED (formlint plain variants): reread obj->f46 x2 cached in a new local of the field's own
     * type: 9 differing lines, size 360 -> 356 B.
     */
    obj->f46 = (u16)obj->f46 + (u16)obj->f4E;
    /* NEEDED (formlint plain variants): reread obj->f48 x2 cached in a new local of the field's own
     * type: 15 differing lines, size 360 -> 356 B.
     */
    obj->f48 = (u16)obj->f48 + (u16)obj->f50;
    obj->pos.y = (u16)obj->pos.y + (u16)obj->f46;
    obj->pos.z = (u16)obj->pos.z + (u16)obj->f48;
    if (*(u16 *)((u8 *)sub_words + 0x14) & 4) { /* PS1-layout */
        obj->pos.x = 0;
        *(s16 *)((u8 *)sub_words + 0x1C) = -0x200; /* PS1-layout */
        obj->pos.y = -0x200;
        obj->pos.z = 0x1A00;
        *(u16 *)((u8 *)sub_words + 0x14) = *(u16 *)((u8 *)sub_words + 0x14) & 0xFFFB; /* PS1-layout */
    }
    obj->f20 = (u32)(s32)obj->pos.y << 0x10;
    obj->f24 = (u32)(s32)obj->pos.z << 0x10;
}

/* With kind = (s16)kind_value, sets the pad halfword of the 12 vectors at record offset 0x180. Kind 0xC
 * loops i over 0 to 11: when f6E > 0 and 0 < i < 4 and the halfword at sub_bytes + 0x9E + i * 2 is <= 0,
 * the pad is b + 0x4210 for b = sub_bytes[0x1F] below 0x10, else 0x422F - b; every other pad is set to
 * brightness. Kind 9 sets all twelve pads to brightness. Any other kind sets only the pad of vectors[kind + 1]
 * to brightness. */
void func_8010EBC0(StgRec *obj, u8 *sub_bytes, s32 kind_value, s32 brightness) {
    s16 kind = kind_value; /* narrow: the asm sign-extends the parameter once (widening it changes 6 lines and shrinks the function from 276 to 268 bytes) */
    s16 i; /* narrow: the asm re-extends the loop counter each pass (widening it changes 51 lines and shrinks the function from 276 to 216 bytes) */
    s32 b;

    if (kind == 0xC) {
        for (i = 0; i < 0xC; i++) {
            if ((obj->f6E > 0) && (i < 4)) {
                if (i > 0) {
                    /* the original forms this address as (sub_bytes + 0x9E) - (-(i * 2)): the plain sum puts the operands of the addu the other way round */
                    if (*(s16 *)((sub_bytes + 0x9E) - (-(i * 2))) <= 0) { /* PS1-layout */
                        b = sub_bytes[0x1F]; /* PS1-layout */
                        if (b < 0x10U) {
                            ((StgBrightness12 *)obj)->vectors[i].pad = b + 0x4210;
                        } else {
                            ((StgBrightness12 *)obj)->vectors[i].pad = 0x422F - b;
                        }
                        continue;
                    }
                    /* the same store sits in both arms: one shared store compiles differently (index kept in a register) */
                    ((StgBrightness12 *)obj)->vectors[i].pad = brightness;
                    continue;
                }
            }
            ((StgBrightness12 *)obj)->vectors[i].pad = brightness;
        }
    } else if (kind == 9) {
        for (i = 0; i < 0xC; i++) {
            ((StgBrightness12 *)obj)->vectors[i].pad = brightness;
        }
    } else {
        ((StgBrightness12 *)obj)->vectors[kind + 1].pad = brightness;
    }
}

/* With bits = (f16 >> 5) & 7, switches on the byte f09 and ORs the halfword f14 with 0x21, 0x11 or
 * 9. Mode 7 compares f13D <= f13E (0x21 when bits is 0, else 0x11; in the other arm 0x21 when bits
 * is nonzero, else 0x11). Mode 8 compares f13C <= f13E (0x21 when bits is 0, else 9; in the other
 * arm 9 when bits is 0, else 0x21). Mode 9 compares f13C <= f13D (9 when bits is nonzero, else
 * 0x11; in the other arm 9 when bits is 0, else 0x11). */
void func_8010ECD4(StgRec *obj, StgCounters *counters) {
    /* the counter comparisons are written as "a <= b" (the not-less arm first): that is the load and branch order of the original */
    u8 mode = obj->f09;
    s32 bits = (counters->f16 >> 5) & 7;

    switch (mode) {
    case 7:
        /* NEEDED (formlint plain variants): reread counters->f13D x2 cached in a new local of the
         * field's own type: 14 differing lines, size 312 -> 308 B. reread counters->f13E x2 cached
         * in a new local of the field's own type: 12 differing lines, size 312 -> 308 B.
         */
        if (counters->f13D <= counters->f13E) {
            if (bits == 0) {
                counters->f14 |= 0x21;
            } else {
                counters->f14 |= 0x11;
            }
        } else {
            if (bits != 0) {
                counters->f14 |= 0x21;
            } else {
                counters->f14 |= 0x11;
            }
        }
        break;
    case 8:
        /* NEEDED (formlint plain variants): reread counters->f13C x2 cached in a new local of the
         * field's own type: 17 differing lines, size 312 -> 308 B.
         */
        if (counters->f13C <= counters->f13E) {
            if (bits == 0) {
                counters->f14 |= 0x21;
            } else {
                counters->f14 |= 9;
            }
        } else {
            if (bits == 0) {
                counters->f14 |= 9;
            } else {
                counters->f14 |= 0x21;
            }
        }
        break;
    case 9:
        if (counters->f13C <= counters->f13D) {
            if (bits != 0) {
                counters->f14 |= 9;
            } else {
                counters->f14 |= 0x11;
            }
        } else {
            if (bits == 0) {
                counters->f14 |= 9;
            } else {
                counters->f14 |= 0x11;
            }
        }
        break;
    }
}

/* With idx = index + 3 when f09 is 8, else index + 6, does nothing unless the byte at source + 0x130 +
 * idx is 0xFF. Then allocates o with func_80031518 and, if non-NULL, sets o f00 = 1, f02 = 7, f04 =
 * 0, f03 = source pos.y & 1, f0C = 0 when f09 is 8 else 1, f0E = 1, f0D = ((s16)pos.y >> 4) % 3, f0F
 * = the byte at source + 0x1E, pos = the StgPos at source + 0x20 + idx * 8, and f1C, f20, f24 = pos x,
 * y, z << 16. It allocates an entry with func_80031618 and, if non-NULL, sets kind = 1, f2 = 0x14,
 * byte +4 = 0, f3 = 0 and f1C, f1E, f20 = o pos x, y, z; then it calls func_8001A050(0x1A2,
 * &o->pos) and adds 1 to the word at source + 0x144 (these two run whenever o was allocated). */
void func_8010EE0C(StgRec *obj, StgRec *source, s32 index) {
    s32 idx;
    s16 t;
    StgRec *o;
    StgFx *fx;

    if (obj->f09 == 8) {
        idx = index + 3;
    } else {
        idx = index + 6;
    }
    if (((u8 *)source + idx)[0x130] == 0xFF) { /* PS1-layout */
        o = (StgRec *)func_80031518();
        if (o != NULL) {
            o->f00 = 1;
            o->f02 = 7;
            o->f04 = 0;
            /* NEEDED (formlint plain variants): reread source->pos.y x2 cached in a new local of
             * the field's own type: 22 differing lines, size 444 -> 440 B.
             */
            o->f03 = source->pos.y & 1;
            if (obj->f09 == 8) {
                o->f0C = 0;
            } else {
                o->f0C = 1;
            }
            t = (s16)source->pos.y >> 4;
            o->f0E = 1;
            o->f0D = t % 3;
            o->f0F = *((u8 *)source + 0x1E); /* PS1-layout */
            o->pos = *(StgPos *)((u8 *)source + 0x20 + idx * 8); /* PS1-layout */
            o->f1C = (u32)o->pos.x << 0x10;
            o->f20 = (u32)o->pos.y << 0x10;
            o->f24 = (u32)o->pos.z << 0x10;
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0x14;
                *((u8 *)fx + 4) = 0; /* PS1-layout: StgFx pad4 */
                fx->f3 = 0;
                fx->f1C = o->pos.x;
                fx->f1E = o->pos.y;
                fx->f20 = o->pos.z;
            }
            func_8001A050(0x1A2, &o->pos);
            *(s32 *)((u8 *)source + 0x144) += 1; /* PS1-layout */
        }
    }
}

extern u8 D_800B5558[];
extern u16 D_8011BEC0;
extern u16 D_8011BEC2;
extern u16 D_8011BEC4;

/* Allocates o with func_80031518 and, if non-NULL, sets f00 = 1, f02 = 7, f03 = 2, f0C = index, f0D
 * = ((u16)source pos.y >> 2) & 1, f0E = 1, f0F = the byte at source + 0x1E, fCC = the address of
 * D_800B5558, pos.x = obj pos.x + D_8011BEC0 + (s16)(index % 4) * 0xC8, pos.y = obj pos.y +
 * D_8011BEC2, pos.z = obj pos.z + D_8011BEC4, and calls func_8001A050(0x1A1, &o->pos). */
void func_8010EFC8(StgRec *obj, StgRec *source, s32 index) {
    StgRec *o = (StgRec *)func_80031518();

    if (o != NULL) {
        o->f00 = 1;
        o->f02 = 7;
        o->f03 = 2;
        o->f0C = index;
        o->f0D = (s8)(((u16)source->pos.y >> 2) & 1);
        o->f0E = 1;
        o->f0F = *(u8 *)((u8 *)source + 0x1E); /* PS1-layout */
        o->fCC = (s32)PS1_A(D_800B5558);
        o->pos.x = obj->pos.x + D_8011BEC0 + ((s16)(index - ((index / 4) * 4)) * 0xC8);
        o->pos.y = obj->pos.y + D_8011BEC2;
        o->pos.z = obj->pos.z + D_8011BEC4;
        func_8001A050(0x1A1, &o->pos);
    }
}
PS1_LAYOUT(StgFxPair, 0xC);

/* Zeroes the words f04 and f08 of fx_pair, then allocates two records with func_80031518, the first
 * stored in f04 and the second in f08 (each only when non-NULL). Each gets f00 = 1, f02 = 2, f04 =
 * 0, f03 = 0, f0D = 0, pos = obj pos plus D_8011BEC8[0..2] (the first with x minus D_8011BEC8[0],
 * the second with x plus it) and f1C, f20, f24 = pos x, y, z << 16. */
void func_8010F0D8(StgRec *obj, StgFxPair *fx_pair) {
    StgRec *o;

    fx_pair->f04 = 0;
    fx_pair->f08 = 0;
    o = (StgRec *)func_80031518();
    if (o != NULL) {
        fx_pair->f04 = PS1_A(o);
        o->f00 = 1;
        o->f02 = 2;
        o->f04 = 0;
        o->f03 = 0;
        o->f0D = 0;
        o->pos.x = obj->pos.x - D_8011BEC8[0];
        o->pos.y = obj->pos.y + D_8011BEC8[1];
        o->pos.z = obj->pos.z + D_8011BEC8[2];
        o->f1C = (u32)(s32)o->pos.x << 16;
        o->f20 = (u32)(s32)o->pos.y << 16;
        o->f24 = (u32)(s32)o->pos.z << 16;
    }
    o = (StgRec *)func_80031518();
    if (o != NULL) {
        fx_pair->f08 = PS1_A(o);
        o->f00 = 1;
        o->f02 = 2;
        o->f04 = 0;
        o->f03 = 0;
        o->f0D = 0;
        o->pos.x = obj->pos.x + D_8011BEC8[0];
        o->pos.y = obj->pos.y + D_8011BEC8[1];
        o->pos.z = obj->pos.z + D_8011BEC8[2];
        o->f1C = (u32)(s32)o->pos.x << 16;
        o->f20 = (u32)(s32)o->pos.y << 16;
        o->f24 = (u32)(s32)o->pos.z << 16;
    }
}

/* Saves pos, fix, rot into pos2, fix2, rot2. When f08 is 0 it ORs f00 with 2, calls
 * func_8002F9EC(rec, 0), sets f158 = 0x0C000C00, the word at +0x15C = 0xC00 and then f15E = 0x4210,
 * f78 = 0, calls func_800322A8(rec, 0, 0), does f08++ and returns. Otherwise it does, when f09 is
 * 1, pos.z -= 0x18 and fix.x = pos.x << 16, and in either case then calls func_80032488(rec). */
void func_8010F23C(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgMove *m = (StgMove *)obj;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    if (obj->f08 == 0) {
        obj->f00 |= 2;
        func_8002F9EC((u8 *)obj, (u8 *)0);
        obj->f158 = 0x0C000C00;
        STG_SET_SCALEZ_COLOUR(obj, 0xC00, 0);
        obj->f15E = 0x4210;
        obj->f78 = 0;
        func_800322A8((u8 *)obj, 0, 0);
        obj->f08 = obj->f08 + 1;
        return;
    }
    if (obj->f09 == 1) {
        m->pos.z = m->pos.z - 0x18;
        m->fix.x = (s32)((u32)(s32)m->pos.x << 0x10);
    }
    func_80032488(h);
}

extern u32 D_8011BED8[];
void func_8010F600(StgRec *arg0, u8 *arg1);

/* Per-frame step of a stage object (an outer ObjCall handler; the kind of object is not shown by the code): saves the previous
 * position, fixed-point position and rotation (pos2, fix2, rot2), runs the state handler D_8011BED8[f08] (with the block at
 * +0x400), then calls func_8010F600 for the object and that block. */
void func_8010F35C(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u8 *blk;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    blk = (u8 *)obj + 0x400; /* PS1-layout */
    PS1_FN(StgFn2, D_8011BED8[obj->f08])(obj, (s32 *)blk);
    func_8010F600(obj, blk);
}

/* Init state handler (table D_8011BED8): ORs f00 with 2, calls func_8002F9EC(obj, 0), sets the scale (f158 0x0C000C00, z 0xC00),
 * colour 0x4210 and clears f78, f0C, f44, f48; stores func_80105A0C(obj, 1, block + 2) in block[0] and func_80105A0C(obj, 1,
 * block + 0x14) in block[1], calls func_800322A8(obj, 0, 0) and advances f08. The object kind is not known, so the name stays. */
void func_8010F41C(StgRec *obj, s32 *block) {
    obj->f00 |= 2;
    func_8002F9EC((u8 *)obj, (u8 *)0);
    obj->f158 = 0x0C000C00;
    STG_SET_SCALEZ_COLOUR(obj, 0xC00, 0);
    obj->f15E = 0x4210;
    obj->f78 = 0;
    obj->f0C = 0;
    obj->f44 = 0;
    obj->f48 = 0;
    block[0] = func_80105A0C(obj, 1, block + 2);
    block[1] = func_80105A0C(obj, 1, block + 0x14);
    func_800322A8((u8 *)obj, 0, 0);
    obj->f08++;
}

extern u8 D_800C4C51;

/* Calls func_80032488 on the record, then f08++ when D_800C4C51 is 1. */
void func_8010F4D4(StgRec *obj, s32 *unused_1) {
    func_80032488(obj);
    if (D_800C4C51 == 1) {
        obj->f08 = (u8) (obj->f08 + 1);
    }
}

/* When D_800C4C51 is 1 or 3, it increments f54 and f0C if f0C < 0x78 (s8), then adds 8 to pos.y and
 * sets f20 = pos.y << 16. Otherwise, when D_800C4C51 is 4, it sets f0C = 0 and does f08++. Either
 * way it then calls func_80032538 and func_800334C4 on the record. */
void func_8010F520(StgRec *obj, s32 *unused_1) {
    s16 pos_y;

    if (D_800C4C51 == 1 || D_800C4C51 == 3) {
        if (obj->f0C < 0x78) {
            obj->f54 = (s16) (obj->f54 + 1);
            obj->f0C = (s8) (obj->f0C + 1);
        }
        pos_y = obj->pos.y + 8;
        obj->pos.y = pos_y;
        obj->f20 = (u32) pos_y << 0x10;
    } else if (D_800C4C51 == 4) {
        obj->f0C = 0;
        obj->f08 = (u8) (obj->f08 + 1);
    }
    func_80032538(obj);
    func_800334C4((u8 *) obj);
}

/* Calls func_80032538 and func_800334C4 on the record. */
void func_8010F5D0(StgRec *h, s32 *unused_1) {
    u8 *record_bytes = (u8 *)h;
    func_80032538(record_bytes);
    func_800334C4(record_bytes);
}

extern StgPos32 D_801003B0;
extern u8 D_8011BEE8[];

/* Builds an identity matrix with zero translation, rotates it with RotMatrixYXZ by the SVECTOR at
 * record +0x54 and scales it by D_801003B0 with ScaleMatrix. Then for i = 0 to 0x11 it applies the
 * matrix (ApplyMatrixSV) to the SVECTOR at D_8011BEE8 + i * 8, stores the result at record_bytes + i * 8 +
 * 8 and adds the record's position (pos, +0x14) to its three halfwords. */
/* FAKEMATCH(ps1-split, edited body): the identity matrix goes in as five word stores, the last over m[2][2] and the MATRIX padding at +0x12 through PS1_SET_MATRIX_PAD_WORD on the whole MATRIX (a store into MATRIX padding, refused 2026-11-10; R1, user 2026-11-19); functest st17_func_8010F600 */
void func_8010F600(StgRec *obj, u8 *record_bytes) {
    MATRIX matrix;
    StgPos32 scale;
    /* NEEDED (formlint plain variants): local i: s8 -> s32: 27 differing lines, size 292 -> 296 B.
     */
    s8 i; /* the asm sign-extends the counter after each step (`sll s0,s1,24` / `sra`): a byte counter */
    s32 offset;
    SVECTOR *vec;

    scale = D_801003B0;
    PS1_SET_HALF_PAIR_WORD(matrix.m[0][0], matrix.m[0][1], 0x1000);
    PS1_SET_HALF_PAIR_WORD(matrix.m[0][2], matrix.m[1][0], 0);
    PS1_SET_HALF_PAIR_WORD(matrix.m[1][1], matrix.m[1][2], 0x1000);
    PS1_SET_HALF_PAIR_WORD(matrix.m[2][0], matrix.m[2][1], 0);
    PS1_SET_MATRIX_PAD_WORD(matrix, 0x1000);
    matrix.t[0] = 0;
    matrix.t[1] = 0;
    matrix.t[2] = 0;
    RotMatrixYXZ((SVECTOR *)((u8 *)obj + 0x54) /* PS1-layout */, &matrix);
    ScaleMatrix(&matrix, (VECTOR *)&scale);
    i = 0;
    do {
        offset = (s32)((u32)i << 0x18) >> 0x15;
        ApplyMatrixSV(&matrix, (SVECTOR *)(D_8011BEE8 + offset), (SVECTOR *)(record_bytes + (offset + 8))); /* PS1-layout */
        vec = (SVECTOR *)(record_bytes + offset); /* PS1-layout: v[1] is the vector just written */
        vec[1].vx = vec[1].vx + obj->pos.x;
        vec[1].vy = vec[1].vy + obj->pos.y;
        i = i + 1;
        vec[1].vz = vec[1].vz + obj->pos.z;
    } while (i < 0x12);
}

extern u32 D_8011BF78[];

/* Calls the handler D_8011BF78[f09] with the record, then saves pos, fix, rot into pos2, fix2, rot2
 * and calls func_80032538 and func_800334C4 on it. */
void func_8010F724(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    PS1_FN(StgFn, D_8011BF78[obj->f09])(obj);
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    func_80032538(obj);
    func_800334C4((u8 *)obj);
}

typedef struct {
    StgPos p[3];
} StgPos3;
PS1_LAYOUT(StgPos3, 0x18);
extern StgPos3 D_801003C0;
extern u8 D_800C4C50;

/* ORs f00 with 2 and switches on D_800C4C50 to pick mode 0, 1 or 2 (0 also sets f56 = -0x30, f58 =
 * 0x40, f0C = 0; 9 gives mode 1; 0xA gives mode 2 and f58 = 0x30). Sets pos from the mode's entry
 * of the three StgPos copied from D_801003C0 and f09 = mode + 1, calls func_8002F9EC(rec, rec + 3),
 * sets f158 = 0x0C000C00, the word at +0x15C = 0xC00 and then f15E = 0x4210, and calls
 * func_800322A8(rec, 0, 0). */
void func_8010F7DC(StgRec *obj) {
    StgPos3 tbl;
    s32 mode;

    tbl = D_801003C0;
    obj->f00 |= 2;
    mode = 0;
    switch (D_800C4C50) {
    case 0:
        obj->f56 = -0x30;
        obj->f58 = 0x40;
        obj->f0C = 0;
        break;
    case 9:
        mode = 1;
        break;
    case 0xA:
        mode = 2;
        obj->f58 = 0x30;
        break;
    }
    obj->pos.x = tbl.p[mode].x;
    obj->pos.y = tbl.p[mode].y;
    obj->pos.z = tbl.p[mode].z;
    obj->f09 = mode + 1;
    func_8002F9EC((u8 *)obj, (u8 *)obj + 3); /* PS1-layout */
    obj->f158 = 0x0C000C00;
    STG_SET_SCALEZ_COLOUR(obj, 0xC00, 0); /* then f15E is stored on top: one final 0x42100C00 word changes ten lines */
    obj->f15E = 0x4210;
    func_800322A8((u8 *)obj, 0, 0);
}

extern s32 D_800C4C58;

/* When the signed byte f0C is 1, sets the halfword at +0x14 to itself plus 0x6E minus ((D_800C4C58
 * - 0x186) / 20) * 0xF and returns; when it is 2, adds 8 to the halfword at +0x14 and subtracts 1
 * from the halfword at +0x58. */
void func_8010F944(StgRec *h) {
    s8 mode;
    s32 pos;

    mode = (s8) ((u8 *)h)[0xC]; /* PS1-layout */
    if (mode == 1) {
        pos = *(u16 *)((u8 *)h + 0x14) + 0x6E; /* PS1-layout */
        pos = pos - (((D_800C4C58 - 0x186) / 20) * 0xF);
        *(u16 *)((u8 *)h + 0x14) = (u16) pos; /* PS1-layout */
        return;
    }
    if (mode == 2) {
        *(u16 *)((u8 *)h + 0x14) = (u16) (*(u16 *)((u8 *)h + 0x14) + 8); /* PS1-layout */
        *(u16 *)((u8 *)h + 0x58) = (u16) (*(u16 *)((u8 *)h + 0x58) - 1); /* PS1-layout */
    }
}

/* When D_800C4C58 < 0x30 (signed), adds 2 to f58 and 5 to pos.x; otherwise adds 0x18 to pos.x. */
void func_8010F9C8(StgRec *obj) {
    if (D_800C4C58 < 0x30) {
        *(u16 *)&obj->f58 = (u16) (*(u16 *)&obj->f58 + 2);
        *(u16 *)&((StgMove *)obj)->pos.x = (u16) (*(u16 *)&((StgMove *)obj)->pos.x + 5);
        return;
    }
    *(u16 *)&((StgMove *)obj)->pos.x = (u16) (*(u16 *)&((StgMove *)obj)->pos.x + 0x18);
}

/* By D_800C4C58 (signed). Below 0x64 adds 0x28 to pos.x. Below 0x8C subtracts 2 from f58 and adds
 * 0xC to pos.x. Otherwise adds ((s16)D_800BBCF8[(halfword at scratchpad 0x2) & 0x3F]) >> 11 to
 * pos.y. */
void func_8010FA14(StgRec *obj) {
    if (D_800C4C58 < 0x64) {
        *(u16 *)&((StgMove *)obj)->pos.x = (u16) (*(u16 *)&((StgMove *)obj)->pos.x + 0x28);
        return;
    }
    if (D_800C4C58 < 0x8C) {
        *(u16 *)&obj->f58 = (u16) (*(u16 *)&obj->f58 - 2);
        *(u16 *)&((StgMove *)obj)->pos.x = (u16) (*(u16 *)&((StgMove *)obj)->pos.x + 0xC);
        return;
    }
    *(u16 *)&((StgMove *)obj)->pos.y = (u16) (*(u16 *)&((StgMove *)obj)->pos.y + (((s32) ((u32) (u16) D_800BBCF8[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0x3F] << 0x10)) >> 0x1B));
}

/* When state is 0, sets f58 = 0, pos.x = 0, pos.y = -0xBB8, pos.z = 0 and state++. Then always
 * subtracts 0x30 from pos.z. */
void func_8010FAA0(StgRec *obj) {
    if (obj->state == 0) {
        obj->f58 = 0;
        ((StgMove *)obj)->pos.x = 0;
        ((StgMove *)obj)->pos.y = -0xBB8;
        ((StgMove *)obj)->pos.z = 0;
        obj->state = (u8) (obj->state + 1);
    }
    *(u16 *)&((StgMove *)obj)->pos.z = (u16) (*(u16 *)&((StgMove *)obj)->pos.z - 0x30);
}

extern u32 D_8011C0E0[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C0E0 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010FAE0(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011C0E0[obj->f08])(obj);
}

extern u8 D_8011BF9C[];
extern u8 D_8011BF8E[];
extern u8 D_8011BF90[];
extern u8 D_8011BF8C[];
extern u8 D_8011BFAC[];
void func_80110434(StgRec *);
extern u8 D_8011BFA8[];
extern u32 D_8011C0C0[];
/* The same function as st06's func_8011B5F0 (identical asm: tools/families.py). */
void func_8010FB1C(StgRec *obj) {
    SVECTOR sv;
    VECTOR dir;
    VECTOR out;
    s32 tv;
    s32 m; /* the sign-extended copy of tv, a separate s32 local: an s16 local gets another register */
    /* unused frame slot shared with the sibling functions st0b:func_8010E8DC, st10:func_80109AA8, st17:func_8010FB1C (in other stage overlays): the same 104 B frame, registers saved at sp+88/92/96/100, unused local area sp+36..39 */
    s32 pad[8]; /* unused: the original frame is 0x20 bytes larger */

    *(u32 *)((u8 *)obj + 0xBC) = 0; /* PS1-layout */
    obj->fC0 = 0;
    obj->fC4 = 0;
    *(u32 *)((u8 *)obj + 0xC8) = 0; /* PS1-layout */
    obj->f00 |= 6;
    obj->f78 = PS1_A(D_8011BF9C) + obj->f03 * 0x2C;
    sv.vx = 0;
    sv.vy = 0;
    sv.vz = -0x1000;
    ApplyMatrix((MATRIX *)((u8 *)obj + 0x8C) /* PS1-layout */, &sv, &out);
    VectorNormal(&out, &dir);
    sv.vx = dir.vx;
    sv.vy = dir.vy;
    sv.vz = dir.vz;
    PS1_RESIDUE(sv.pad); /* the copy below takes all eight bytes: the original leaves the fourth halfword as stack residue */
    *(SVECTOR *)((u8 *)obj + 0xCC) = sv; /* PS1-layout */
    tv = *(u16 *)(D_8011BF8E + obj->f03 * 0x2C);
    obj->f6E = tv;
    m = (s16)tv; /* kept as written: cast `(s16)` removed changes 13 lines (936 -> 932 B) */
    obj->f44 = (sv.vx * m) >> 4; /* kept as written: reread `sv.vx` x2 cached in a local changes 21 lines (936 -> 932 B) */
    obj->f46 = (sv.vy * m) >> 4; /* kept as written: reread `sv.vy` x2 cached in a local: 26 differing lines */
    obj->f48 = (sv.vz * m) >> 4; /* kept as written: reread `sv.vz` x2 cached in a local: 29 differing lines */
    m = *(s16 *)(D_8011BF90 + obj->f03 * 0x2C);
    obj->f4C = (sv.vx * m) >> 4;
    obj->f4E = (sv.vy * m) >> 4;
    obj->f50 = (sv.vz * m) >> 4;
    obj->f02 = D_8011BF8C[obj->f03 * 0x2C];
    func_8002F9C4((u8 *)obj, PS1_P(u8, PS1_A(D_8011BF9C) - 0xF + obj->f03 * 0x2C)); /* PS1-layout: D_8011BF9C - 0xF is D_8011BF8C + 1, byte +1 of the 0x2C-byte descriptor rows that start at D_8011BF8C */
    *(u16 *)((u8 *)obj + 0xAC) = obj->pos.x; /* PS1-layout */
    obj->fAE = obj->pos.y;
    obj->fB0 = obj->pos.z;
    obj->f1C = (u32)(s32)obj->pos.x << 0x10; /* store order kept for the match (the halfword copies first) */
    obj->f02 = 0;
    obj->f20 = (u32)(s32)obj->pos.y << 0x10;
    obj->f24 = (u32)(s32)obj->pos.z << 0x10;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    /* each slot is copied from the one before it, not all from obj->pos: that changes 12 lines */
    *(StgPos *)((u8 *)obj + 0xD4) = obj->pos; /* PS1-layout */
    *(StgPos *)((u8 *)obj + 0xDC) = *(StgPos *)((u8 *)obj + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)obj + 0xE4) = *(StgPos *)((u8 *)obj + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)obj + 0xEC) = *(StgPos *)((u8 *)obj + 0xE4); /* PS1-layout */
    obj->fB4 = 0x808080;
    obj->f08 = obj->f08 + 1;
    obj->f0B = D_8011BFAC[obj->f03 * 0x2C];
    func_80110434(obj);
    PS1_FN(StgFn, D_8011C0C0[D_8011BFA8[obj->f03 * 0x2C]])(obj);
}
void func_801105F8(u8 *);
void func_801104DC(StgRec *);
extern u8 D_8011BF92[];
extern u8 D_8011BF94[];
extern u8 D_8011BF98[];
extern u8 D_8011BFAE[];
extern u8 D_8011BFB0[];
extern u32 D_8011C0C8[];
extern u32 D_8011C0D0[];

/* The same body as st19 func_80109304 (a homing projectile's per-frame step; see there). */
void func_8010FEC4(StgRec *proj) {
    SVECTOR heading;
    SVECTOR dir;
    s32 to_target[3];
    s32 hit;
    s32 speed;
    s32 speed_max;
    s32 turn_a;
    s32 turn_b;
    u32 hx;
    u32 hy;
    u32 hz;

    hit = func_80037694((u8 *)proj, D_8011BFAE[proj->f03 * 0x2C]);
    if (hit != 0) {
        if (hit != 0x7FFF) {
            goto done;
        }
        if (proj->fC4 & *(u32 *)(D_8011BFB0 + proj->f03 * 0x2C)) {
            PS1_FN(StgFn, D_8011C0D0[D_8011BFA8[proj->f03 * 0x2C]])(proj);
            func_800318D8((u8 *)proj);
        }
    }
    ((StgMove *)proj)->fix2 = ((StgMove *)proj)->fix;
    ((StgMove *)proj)->pos2 = ((StgMove *)proj)->pos;
    *(StgPos *)((u8 *)proj + 0xEC) = *(StgPos *)((u8 *)proj + 0xE4); /* PS1-layout */
    *(StgPos *)((u8 *)proj + 0xE4) = *(StgPos *)((u8 *)proj + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)proj + 0xDC) = *(StgPos *)((u8 *)proj + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)proj + 0xD4) = proj->pos; /* PS1-layout */
    if (proj->f0B-- != 0) {
        to_target[0] = PS1_P(StgPos, proj->fB8)->x - proj->pos.x; /* fB8 read 3 times: one cached local gives 31 differing lines, 1144 -> 1128 B (formlint) */
        to_target[1] = PS1_P(StgPos, proj->fB8)->y - proj->pos.y;
        to_target[2] = PS1_P(StgPos, proj->fB8)->z - proj->pos.z;
        if ((u32)(to_target[0] + 0x687E) > 0xD0FC || (u32)(to_target[1] + 0x687E) > 0xD0FC || (u32)(to_target[2] + 0x687E) > 0xD0FC) {
            to_target[0] >>= 2;
            to_target[1] >>= 2;
            to_target[2] >>= 2;
        }
        PS1_RESIDUE(dir.pad); /* VectorNormalS writes vx/vy/vz only; Math_steer_direction may copy the whole vector */
        VectorNormalS((VECTOR *)to_target, &dir);
        turn_a = *(s32 *)(D_8011BF94 + proj->f03 * 0x2C);
        turn_b = *(s32 *)(D_8011BF98 + proj->f03 * 0x2C);
        Math_steer_direction(&heading, &dir, (SVECTOR *)((u8 *)proj + 0xCC), turn_a, turn_b); /* PS1-layout */
        *(SVECTOR *)((u8 *)proj + 0xCC) = heading; /* PS1-layout */
        speed = proj->f6E; /* f6E read again below: one cached local gives 18 differing lines, 1144 -> 1140 B (formlint) */
        proj->f44 = (heading.vx * speed) >> 4;
        proj->f46 = (heading.vy * speed) >> 4;
        proj->f48 = (heading.vz * speed) >> 4;
        speed = proj->f6E + *(s16 *)(D_8011BF90 + proj->f03 * 0x2C);
        speed_max = *(u16 *)(D_8011BF92 + proj->f03 * 0x2C);
        if (speed >= speed_max) {
            proj->f6E = speed_max;
        } else {
            proj->f6E = speed;
        }
        func_801104DC(proj);
        proj->f1C += (u32)(s32)proj->f44 << 8;
        proj->f20 += (u32)(s32)proj->f46 << 8;
        proj->f24 += (u32)(s32)proj->f48 << 8;
        hx = *(u16 *)((u8 *)proj + 0x1E); /* PS1-layout: the high halfword of the word at +0x1C */
        hy = *(u16 *)((u8 *)proj + 0x22); /* PS1-layout */
        hz = *(u16 *)((u8 *)proj + 0x26); /* PS1-layout */
        proj->pos.x = hx;
        *(u16 *)((u8 *)proj + 0xAC) = hx; /* PS1-layout */
        proj->pos.y = hy;
        proj->fAE = hy;
        proj->pos.z = hz;
        proj->fB0 = hz;
    } else {
done:
        PS1_FN(StgFn, D_8011C0D0[D_8011BFA8[proj->f03 * 0x2C]])(proj);
        func_800318D8((u8 *)proj);
        return;
    }
    func_80110434(proj);
    func_801105F8((u8 *)proj);
    PS1_FN(StgFn, D_8011C0C8[D_8011BFA8[proj->f03 * 0x2C]])(proj);
}

/* Empty handler; the argument is unused. */
void func_8011033C(StgRec *unused_0) {}

/* Calls func_8001A050(0x144, &pos). */
void func_80110344(StgRec *obj) {
    func_8001A050(0x144, &obj->pos);
}

/* Sets f0C = 0xA and calls func_8001A050(0x141, &pos). */
void func_80110368(StgRec *obj) {
    obj->f0C = 0xA;
    func_8001A050(0x141, &obj->pos);
}

/* Empty handler; the argument is unused. */
void func_80110398(StgRec *unused_0) {}

/* When f0C is nonzero: calls func_8001A050(0x142, &pos) if f0C is 1, then decrements f0C. */
void func_801103A0(StgRec *obj) {
    if (obj->f0C != 0) {
        if (obj->f0C == 1) {
            func_8001A050(0x142, &obj->pos);
        }
        obj->f0C--;
    }
}

/* Calls func_8011058C on the record. */
void func_801103F4(StgRec *obj) {
    func_8011058C(obj);
}

/* Calls func_8011058C on the record. */
void func_80110414(StgRec *obj) {
    func_8011058C(obj);
}

extern u8 D_8011BFAB[];
extern u8 D_8011BFAD[];

/* Calls func_800341BC on +0x14 with D_8011BFAB[f03 * 0x2C], 0, 0x8000, f01, +0xC4 and
 * D_8011BFAD[f03 * 0x2C] | 0x040A0000, 0, 0x80, then sets fC4 = 0. */
void func_80110434(StgRec *r) {
    func_800341BC((u8 *)r + 0x14 /* PS1-layout */, D_8011BFAB[r->f03 * 0x2C], 0, 0x8000, r->f01, (u8 *)r + 0xC4 /* PS1-layout */, D_8011BFAD[r->f03 * 0x2C] | 0x040A0000, 0, 0x80);
    r->fC4 = 0;
}

/* Builds an SVECTOR from the halfwords f44, f46, f48: vx = ratan2(f46, SquareRoot0(f44 * f44 + f48
 * * f48)), vy = ratan2(f44, f48) + 0x800, vz = 0. Calls RotMatrixYXZ with it into the matrix at
 * +0x8C, then ScaleMatrix by (0x200, 0x200, 0x200). */
void func_801104DC(StgRec *obj) {
    SVECTOR rotation;
    VECTOR scale;
    MATRIX *matrix;
    s16 velocity_z;
    s16 velocity_x;

    velocity_x = obj->f44;
    velocity_z = obj->f48;
    rotation.vx = ratan2(obj->f46, SquareRoot0((velocity_x * velocity_x) + (velocity_z * velocity_z)));
    matrix = (MATRIX *)((u8 *)obj + 0x8C); /* PS1-layout */
    rotation.vy = ratan2(velocity_x, velocity_z) + 0x800;
    rotation.vz = 0;
    scale.vz = 0x200;
    scale.vy = 0x200;
    scale.vx = 0x200;
    RotMatrixYXZ(&rotation, matrix);
    ScaleMatrix(matrix, &scale);
}

u8 *func_80031618(void);
/* Allocates a record with func_80031618; when non-NULL sets its kind = 5, f2 = 0x80, f3 = 0x42 and
 * f38 x, y, z to motion_bytes's pos x, y, z. */
void func_8011058C(void *motion_bytes) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0x42;
        fx->f38.x = ((StgMove *)motion_bytes)->pos.x;
        fx->f38.y = ((StgMove *)motion_bytes)->pos.y;
        fx->f38.z = ((StgMove *)motion_bytes)->pos.z;
    }
}

u32 *func_8002D464(void);
typedef struct { u8 u, v; } St17TexUV;
PS1_LAYOUT(St17TexUV, 2);
extern St17TexUV D_8011C0D8[];
typedef struct { u8 pad[0xD4]; struct { u32 xy0, xy1; } quad[4]; } St17QuadRec; /* PS1-layout, partial */
PS1_LAYOUT(St17QuadRec, 0xF4);
/* Fills four textured-quad packets: the screen words come from the record's four quads at 0xD4,
 * the texture corners from the overlay's u/v table (a 0x1F-texel square per quad). */
void func_801105F8(u8 *rec) {
    u32 *packet;
    St17QuadRec *obj = (St17QuadRec *)rec;
    s32 count;
    u32 u;
    u32 v;

    for (count = 0; count < 4; count++) {
        u = D_8011C0D8[count].u;
        v = D_8011C0D8[count].v;
        packet = (u32 *)func_8002D464();
        packet[1] = 0x2E808080;
        packet[2] = obj->quad[count].xy0;
        packet[4] = obj->quad[count].xy1;
        packet[3] = 0x3D480000 | (v << 8) | u;
        packet[5] = 0x2E0000 | (v << 8) | (u + 0x1F);
        packet[7] = ((v + 0x1F) << 8) | u;
        packet[9] = ((v + 0x1F) << 8) | (u + 0x1F);
        packet[6] = 0x14;
    }
}

extern u32 D_8011C104[];
/* Saves pos, fix, rot into pos2, fix2, rot2, then calls the handler D_8011C104[f08] with the
 * record. */
void func_801106D8(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, D_8011C104[obj->f08])(obj);
}

extern u8 D_8011C0EC[12];
extern u8 D_8011C0ED[11];
extern u8 D_8011C0F8[12];
extern u8 D_8011C0F9[11];
/* Sets up the effect record that st05's func_801204C4 steps from its table st05's D_80131CDC (state 0): bits 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of D_8011C0EC (flag 8 clear) / D_8011C0F8 with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect func_800341BC on +0xBC and sets the state f08 to 2 when func_80049C24 returns nonzero, else to the next one.
 * The same function as st05's func_80120560 (identical asm: tools/families.py). */
void func_80110774(StgRec *obj) {
    u32 flags;

    obj->f00 |= 0x22;
    *(u16 *)((u8 *)obj + 0x9A) = 0; /* PS1-layout */
    /* `obj->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    flags = obj->f0F;
    if (!(flags & 1)) {
        *((u8 *)obj + 0x96) = 0x40; /* PS1-layout */
        *((u8 *)obj + 0x97) = 0x80; /* PS1-layout */
        if (!(obj->f0F & 0x10)) {
            obj->f8C = 0x2C808080;
        } else {
            obj->f8C = 0x2C6060C0;
        }
        obj->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            *((u8 *)obj + 0x96) = D_8011C0EC[0]; /* PS1-layout */
            *((u8 *)obj + 0x97) = D_8011C0ED[0]; /* PS1-layout */
        } else {
            *((u8 *)obj + 0x96) = D_8011C0F8[0]; /* PS1-layout */
            *((u8 *)obj + 0x97) = D_8011C0F9[0]; /* PS1-layout */
        }
        obj->f8C = 0x2C808080;
        obj->f88 = 0x3D48000E;
    }
    *(u16 *)((u8 *)obj + 0x90) = obj->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0x92) = obj->pos.y; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0x94) = obj->pos.z; /* PS1-layout */
    if (!(obj->f0F & 2)) {
        *(u16 *)((u8 *)obj + 0x98) = 0x20; /* PS1-layout */
        if (!(obj->f0F & 0x10)) {
            obj->f0E = 4;
        } else {
            obj->f0E = 0x20;
        }
    } else {
        *(u16 *)((u8 *)obj + 0x98) = 0x10; /* PS1-layout */
        obj->f0E = 8;
    }
    if (!(obj->f0F & 0x20)) {
        obj->f0B = 0xF0;
    } else {
        obj->f0B = 0x4B;
    }
    obj->f10 = 0;
    obj->f78 = 0;
    *(u32 *)((u8 *)obj + 0xBC) /* PS1-layout */ = 0;
    func_800341BC((u8 *)&obj->pos, *(u16 *)((u8 *)obj + 0x98) /* PS1-layout */, 0, 0xA000, obj->f01, (u8 *)obj + 0xBC /* PS1-layout */,
                  *(s8 *)&obj->f0E | 0x08000000, 0, 0x80);
    if (func_80049C24((u8 *)obj) != 0) {
        obj->f08 = 2;
    } else {
        obj->f08 = obj->f08 + 1;
    }
}

void func_8002CA10(void *, s32, s32, s32);
void func_80030150(s32 *fix, s16 *pos);
void func_80037738(s32 a, s32 b);
extern u8 D_8011C0ED[]; /* element 1 of D_8011C0EC (the pairs are read at idx and idx + 1) */
extern u8 D_8011C0F9[]; /* element 1 of D_8011C0F8 */

/* Per-frame step of a timed record: counts its timer f0B down and animates it (by mask 0x01 of f0F,
 * from the D_8011C0EC / D_8011C0F8 tables with func_8002CA10). It moves while f0B is nonzero and pos.y is
 * negative, else ends (func_800318D8). Unless +0xBC has mask 0x02000000 it calls func_800341BC and
 * func_80049C24, then func_80037738 when f0F lacks mask 0x04. */
void func_80110938(StgRec *r) {
    s32 idx;
    s32 hit;
    /* Widening `left`: u8 -> u32: formlint 19 differing lines, size 616 -> 608 B. */
    /* Widening `left`: u8 -> s32: formlint 18 differing lines, size 616 -> 612 B. */
    u8 left;
    u32 flags;

    flags = r->f0F;
    left = r->f0B - 1;
    r->f0B = left;
    if (!(flags & 1)) {
        *(u16 *)((u8 *)r + 0x9A) = (*(u16 *)((u8 *)r + 0x9A) + 8) & 0x3F; /* PS1-layout */
    } else {
        idx = (0xF0 - left) % 6;
        if (!(flags & 8)) {
            *(u8 *)((u8 *)r + 0x96) = D_8011C0EC[idx * 2]; /* PS1-layout */
            *(u8 *)((u8 *)r + 0x97) = D_8011C0ED[idx * 2]; /* PS1-layout */
        } else {
            *(u8 *)((u8 *)r + 0x96) = D_8011C0F8[idx * 2]; /* PS1-layout */
            *(u8 *)((u8 *)r + 0x97) = D_8011C0F9[idx * 2]; /* PS1-layout */
        }
        r->f8C = 0x2C808080;
        func_8002CA10(&r->pos, 0x30, 0x200, 0);
    }
    if (r->f0B != 0 && r->pos.y < 0) {
        r->f44 += r->f4C;
        r->f46 += r->f4E;
        r->f48 += r->f50;
        r->f1C += (u32)(s32)r->f44 << 8;
        r->f20 += (u32)(s32)r->f46 << 8;
        r->f24 += (u32)(s32)r->f48 << 8;
        func_80030150(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values); /* PS1-layout */
        *(u16 *)&r->f90 = r->pos.x;
        *((u16 *)&r->f90 + 1) = r->pos.y;
        *(u16 *)&r->f94 = r->pos.z;
    } else {
        r->f00 = 0;
        func_800318D8((u8 *)r);
    }
    if (*(u32 *)((u8 *)r + 0xBC) & 0x02000000) { /* PS1-layout */
        *(u32 *)((u8 *)r + 0xBC) = 0; /* PS1-layout */
        r->f08 += 1;
        return;
    }
    func_800341BC((u8 *)&r->pos, *(u16 *)&r->f98, 0, 0xA000, r->f01, (u8 *)r + 0xBC, *(s8 *)&r->f0E | 0x08000000, 0, 0x80); /* PS1-layout */
    *(u32 *)((u8 *)r + 0xBC) = 0; /* PS1-layout */
    hit = func_80049C24((u8 *)r);
    if (hit != 0) {
        r->f08 += 1;
    }
    if (!(r->f0F & 4)) {
        func_80037738(hit, 0x28);
    }
}

void func_80110C0C(StgRec *arg0, StgFx *arg1);
void func_80110C4C(StgRec *arg0, StgFx *arg1);

/* Allocates a record with func_80031618; when it is non-NULL calls func_80110C0C(rec, fx) if the
 * mask 0x01 of f0F is set, else func_80110C4C(rec, fx). Sets f00 = 0 in every case, then calls
 * func_800318D8 on the record. */
void func_80110BA0(StgRec *obj) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        /* f00 = 0 is stored in each arm (a shared store after the if compiles differently) */
        if (obj->f0F & 1) {
            func_80110C0C(obj, fx);
            obj->f00 = 0;
        } else {
            func_80110C4C(obj, fx);
            obj->f00 = 0;
        }
    } else {
        obj->f00 = 0;
    }
    func_800318D8((u8 *)obj);
}

/* Sets fx's kind = 7, f2 = 0x80, f3 = 0x42 and f38 = obj's pos. */
void func_80110C0C(StgRec *obj, StgFx *fx) {
    fx->kind = 7;
    fx->f2 = 0x80;
    fx->f3 = 0x42;
    fx->f38 = obj->pos;
}

/* Sets fx's kind = 3, f2 = 0x83, f3 = 0, f1C = obj's pos.x, f1E = -1 and f20 = obj's pos.z. */
void func_80110C4C(StgRec *obj, StgFx *fx) {
    fx->kind = 3;
    fx->f2 = 0x83;
    fx->f3 = 0;
    fx->f1C = obj->pos.x;
    fx->f1E = -1;
    fx->f20 = obj->pos.z;
}

extern u32 D_8011C128[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C128 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80110C7C(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011C128[obj->f08])(obj);
}

/* Sets f08 = 1, f0B = 0x18, the bytes at +0x96 and +0x97 to 0x60 and 0x20, the halfword at +0x98 to
 * 8, ORs f00 with 2, f88 = 0x3D48002E and f8C = 0x2E40E040. Clears f09, state, f0C, f0E, f0F, fCC
 * and f9C; sets pos to the halfwords at +0x1E, +0x22, +0x26 and copies it to the halfwords at
 * +0x90, +0x92, +0x94; sets fix2 = fix and pos2 = pos; calls func_8001A050(0xF0, &pos). */
void func_80110CB8(StgRec *obj) {
    s32 x;
    s32 y;
    s32 z;

    obj->f08 = 1;
    obj->f0B = 0x18;
    *(u8 *)((u8 *)obj + 0x96) = 0x60; /* PS1-layout */
    *(u8 *)((u8 *)obj + 0x97) = 0x20; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0x98) = 8; /* PS1-layout */
    obj->f00 |= 2;
    obj->f88 = 0x3D48002E;
    obj->f8C = 0x2E40E040;
    x = *(u16 *)((u8 *)obj + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)obj + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)obj + 0x26); /* PS1-layout */
    obj->f09 = 0;
    obj->state = 0;
    obj->f0C = 0;
    obj->f0E = 0;
    obj->f0F = 0;
    obj->fCC = 0;
    obj->pos.x = x;
    *(u16 *)((u8 *)obj + 0x90) = x; /* PS1-layout */
    obj->pos.y = y;
    *(u16 *)((u8 *)obj + 0x92) = y; /* PS1-layout */
    obj->pos.z = z;
    *(u16 *)((u8 *)obj + 0x94) = z; /* PS1-layout */
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    obj->f9C = 0;
    func_8001A050(0xF0, &obj->pos);
}

StgPos *func_8011134C(StgPos *arg0, StgRec *arg1);
void func_801114E4(StgRec *, u16, u8);
/* Increments fCC and copies pos x, y, z to the halfwords at +0x90, +0x92, +0x94. When f0B is 0:
 * sets f0C = 1, does f08++, stores the StgPos from func_8011134C(rec) at +0xA4, calls
 * func_8001A050(0xF1, &pos) and returns; otherwise calls func_801114E4(rec, pos.z, f0B). */
void func_80110DAC(StgRec *obj) {
    StgPos out;
    /* NEEDED (formlint plain variants): local pos_z: u16 -> u32: 7 differing lines, size 172 -> 176
     * B. local pos_z: u16 -> s32: 7 differing lines, size 172 -> 176 B.
     */
    u16 pos_z;

    obj->fCC = obj->fCC + 1;
    ((StgPos *)((u8 *)obj + 0x90))->x = obj->pos.x; /* PS1-layout */
    ((StgPos *)((u8 *)obj + 0x90))->y = obj->pos.y; /* PS1-layout */
    pos_z = obj->pos.z;
    ((StgPos *)((u8 *)obj + 0x90))->z = pos_z; /* PS1-layout */
    if (obj->f0B == 0) {
        obj->f0C = 1;
        obj->f08 = (u8)(obj->f08 + 1);
        func_8011134C(&out, obj);
        *(StgPos *)((u8 *)obj + 0xA4) = out; /* PS1-layout */
        func_8001A050(0xF1, &obj->pos);
        return;
    }
    func_801114E4(obj, pos_z, obj->f0B);
}

extern s32 D_8011C110[];
extern s32 D_8011C11C[];
void Stg_row_prims_emit(u8 *obj);

/* The record up to the end of the trail of the last six positions at 0xD4 (PS1-layout view over a StgRec; the newest entry is hist[0]). */
typedef struct {
    u8 pad0[0xD4];
    StgPos hist[6]; /* 0xD4 */
} StgTrail;
PS1_LAYOUT(StgTrail, 0x104);

/* Calls func_80049C24 on the record; a nonzero hit also calls func_80037738(hit, D_8011C11C[f0D]).
 * When hit is nonzero or the mask 0x02000000 of f9C is set: f0B = 0x18, fCC = 0, f08++,
 * func_8001A050(0xF2, &pos) and return. Otherwise saves fix and pos to fix2 and pos2. When the
 * signed byte f0C is >= 0, copies pos to the halfwords at +0x90..+0x94 and fills all six trail
 * entries at 0xD4 with pos, then returns. Else decrements f0B: at 0 calls func_800318D8; else calls
 * Math_steer_direction(&dir, func_8011134C's result, the vector at +0xA4, 0x32, 0x0FFFB10B), stores dir at
 * +0xA4, sets f44, f46, f48 to (dir.vx * 0x19) >> 2, (dir.vy * 0x19) >> 2, (dir.vz * 0x19) >> 2,
 * adds those << 8 to f1C, f20, f24, calls func_80030150(&f1C, &pos) and Stg_row_prims_emit, shifts
 * the trail down one entry with pos in the first and copies pos to +0x90..+0x94. After that (also
 * when f0B reached 0), when the mask 0x01 of f00 is set it calls func_800341BC on &pos (0xC0, 0,
 * 0xA000, f01, +0x9C, D_8011C110[f0D] | 0x49000000, 0, 0x80); finally f9C = 0. */
void func_80110E58(StgRec *r) {
    SVECTOR dir;
    StgPos from;
    StgTrail *tr;
    s32 hit;
    u8 left; /* matching form: a byte countdown copy; an s32 local changes 12 listing lines and shrinks the function from 1088 to 1084 bytes */

    hit = func_80049C24((u8 *)r);
    if (hit != 0) {
        func_80037738(hit, D_8011C11C[r->f0D]);
    }
    if (hit != 0 || (r->f9C & 0x02000000)) {
        r->f0B = 0x18;
        r->fCC = 0;
        r->f08 = r->f08 + 1;
        func_8001A050(0xF2, &r->pos);
        return;
    }
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    tr = (StgTrail *)r; /* PS1-layout */
    if (r->f0C >= 0) {
        *(u16 *)&r->f90 = r->pos.x;
        *((u16 *)&r->f90 + 1) = r->pos.y;
        *(u16 *)&r->f94 = r->pos.z;
        tr->hist[0] = r->pos;
        tr->hist[1] = tr->hist[0];
        tr->hist[2] = tr->hist[1];
        tr->hist[3] = tr->hist[2];
        tr->hist[4] = tr->hist[3];
        tr->hist[5] = tr->hist[4];
        return;
    }
    left = r->f0B - 1;
    r->f0B = left;
    if (left == 0) {
        func_800318D8((u8 *)r);
    } else {
        func_8011134C(&from, r);
        Math_steer_direction(&dir, (SVECTOR *)&from, (SVECTOR *)((u8 *)r + 0xA4) /* PS1-layout */, 0x32, 0x0FFFB10B);
        *(SVECTOR *)((u8 *)r + 0xA4) = dir; /* PS1-layout */
        r->f44 = (dir.vx * 0x19) >> 2;
        r->f46 = (dir.vy * 0x19) >> 2;
        r->f48 = (dir.vz * 0x19) >> 2;
        r->f1C += (u32)(s32)r->f44 << 8;
        r->f20 += (u32)(s32)r->f46 << 8;
        r->f24 += (u32)(s32)r->f48 << 8;
        func_80030150(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values); /* PS1-layout */
        Stg_row_prims_emit((u8 *)r);
        tr->hist[5] = tr->hist[4];
        tr->hist[4] = tr->hist[3];
        tr->hist[3] = tr->hist[2];
        tr->hist[2] = tr->hist[1];
        tr->hist[1] = tr->hist[0];
        tr->hist[0] = r->pos;
        *(u16 *)&r->f90 = r->pos.x;
        *((u16 *)&r->f90 + 1) = r->pos.y;
        *(u16 *)&r->f94 = r->pos.z;
    }
    if (r->f00 & 1) {
        func_800341BC((u8 *)&r->pos, 0xC0, 0, 0xA000, r->f01, (u8 *)r + 0x9C /* PS1-layout */, D_8011C110[r->f0D] | 0x49000000, 0, 0x80);
    }
    r->f9C = 0;
}


void func_80111780(u8 *);
/* A fade-out step of an actor's colour word (the 0x2E polygon code over three bytes): while the counter fCC is below 4 the colour fades by 0x10
 * (red and blue) and 0x38 (green) per step; then the colour is reset and bit 1 of the flags cleared. The byte at 0x0B then picks func_800318D8
 * (0) or the next handler.
 * The same function as st0a's func_80110878 (identical asm: tools/families.py). */
void func_80111298(StgRec *obj) {
    u8 c; /* NEEDED: a byte (as a word 176 B against 180, 4 lines differ) */
    s32 g;

    if ((u32)obj->fCC < 4) {
        c = 0x40 - obj->fCC * 0x10;
        g = 0xE0 - obj->fCC * 0x38;
        obj->f8C = 0x2E000000 | ((u32)c << 16) | ((g & 0xFF) << 8) | c;
    } else {
        obj->f8C = 0x2E000000;
        obj->f00 &= 0xFD;
    }
    obj->fCC = obj->fCC + 1;
    if (obj->f0B == 0) {
        func_800318D8((u8 *)obj);
    } else {
        func_80111780((u8 *)obj);
    }
}

/* Takes the player position minus obj's pos per axis as a VECTOR; when any axis is below -0x687E
 * or above 0x687E, shifts all three right by 2. Then VectorNormalS into a local SVECTOR, copies its
 * first four halfwords to *out_pos and returns out_pos. */
StgPos *func_8011134C(StgPos *out_pos, StgRec *obj) {
    SVECTOR dir;
    VECTOR d;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    d.vx = pl->pos.x - obj->pos.x;
    d.vy = pl->pos.y - obj->pos.y;
    d.vz = pl->pos.z - obj->pos.z;
    /* NEEDED (formlint plain variants): reread d.vx x2 cached in a new local of the field's own
     * type: 6 differing lines, size 224 -> 212 B. reread d.vy x2 cached in a new local of the
     * field's own type: 15 differing lines, size 224 -> 212 B.
     */
    if ((u32)(d.vx + 0x687E) > 0xD0FC || (u32)(d.vy + 0x687E) > 0xD0FC || (u32)(d.vz + 0x687E) > 0xD0FC) {
        d.vx >>= 2;
        d.vy >>= 2;
        d.vz >>= 2;
    }
    /* VectorNormalS writes vx, vy, vz only: the fourth halfword copied below is original stack residue */
    PS1_RESIDUE(dir.pad);
    VectorNormalS(&d, &dir);
    *out_pos = *(StgPos *)&dir;
    return out_pos;
}

/* Stg_row_prims_emit: fills six packets taken from func_8002D464 (the game's packet allocator), one per index k = 0..5, with fixed words (+0x04 0x2E80C080,
 * +0x0C 0x3D482080, +0x14 0x2E209F, +0x1C 0x3F80, +0x24 0x3F9F, +0x20 0), the two words at obj + 0xD4 + 8*k and +0xD8 + 8*k copied to +0x08 and +0x10, and
 * the word 0xC0 - 0x18*k at +0x18, so the six packets sit 0x18 apart. What the packet kind and its fields are is not known (the layout looks like a textured quad). */
void Stg_row_prims_emit(u8 *obj) {
    u32 *packet;
    s32 count;
    u32 index;
    u32 entry;

    count = 0;
    do {
        packet = func_8002D464();
        index = count & 0xFF;
        packet[1] = 0x2E80C080;
        /* codegen: the entry address is formed as a PS1 address (scaled index first), a pointer add puts the base first */
        entry = index * 8 + PS1_A(obj); /* PS1-layout: six two-word entries from record offset 0xD4, stride 8 */
        packet[2] = *PS1_P(u32, entry + 0xD4);
        packet[4] = *PS1_P(u32, entry + 0xD8);
        packet[3] = 0x3D482080;
        packet[5] = 0x2E209F;
        packet[7] = 0x3F80;
        packet[9] = 0x3F9F;
        packet[6] = 0xC0 - index * 0x18;
        packet[8] = 0;
        count += 1;
    } while ((u32)(count & 0xFF) < 6U);
}

/* The ring rows: start time, radius, start angle and rise per entry. */
typedef struct {
    s16 start;  /* 0x0 */
    s16 radius; /* 0x2 */
    u16 angle;  /* 0x4 */
    s16 rise;   /* 0x6 */
} StgRingRow;
PS1_LAYOUT(StgRingRow, 8);
extern StgRingRow D_8011C138[];

#ifdef NON_MATCHING
/* Emit packets for the active rows of the expanding ring. */
void func_801114E4(StgRec *r, u16 unused_z, u8 unused_count) {
    u32 *packet;
    u8 i;
    s16 t;
    s16 d;
    u32 delta;
    s32 angle;
    s32 rise;
    s32 radial;
    s32 red, green, blue;
    SVECTOR v;

    for (i = 0; i < 24; i++) {
        t = r->fCC;
        if (D_8011C138[i].start < t && t < D_8011C138[i].start + 16) {
            packet = func_8002D464();
            /* PS1 word arithmetic: unsigned (modular) delta, products and differences, converted to the signed word afterward. */
            delta = (u32)r->fCC - (u16)D_8011C138[i].start;
            t = (s16)delta;
            d = (s16)delta;
            angle = ((u16)D_8011C138[i].angle + d * 24) & 0xFFF;
            rise = (s32)((u32)D_8011C138[i].rise - delta * (u32)(D_8011C138[i].rise / 16));
            radial = (s32)((u32)D_8011C138[i].radius - delta * (u32)(D_8011C138[i].radius / 16));
            if (d < 8) {
                red = (d + 1) * 12;
                green = (d + 1) * 28;
                blue = red;
            } else {
                red = 0x60;
                green = 0xE0;
                blue = 0x60;
            }
            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
            v.vy = (u16)r->pos.y + (u32)rise;
            packet[1] = ((blue & 0xFF) << 16) | 0x2E000000 | ((green & 0xFF) << 8) | (red & 0xFF);
            packet[2] = ((u32)(s32)v.vy << 16) + v.vx;
            packet[3] = 0x3D482040;
            packet[4] = v.vz;
            packet[5] = 0x2E205F;
            packet[6] = 0x40;
            packet[7] = 0x3F40;
            packet[8] = 0;
            packet[9] = 0x3F5F;
        }
        if (t == D_8011C138[i].start + 16) {
            u16 width;
            r->f0B--;
            memcpy(&width, (u8 *)r + 0x98 /* PS1-layout */, sizeof(width));
            width += 8;
            memcpy((u8 *)r + 0x98 /* PS1-layout */, &width, sizeof(width));
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", func_801114E4);
#endif


#ifdef NON_MATCHING
/* Emit and fade the active rows of the packet ring. */
void func_80111780(u8 *obj) {
    StgRec *r = (StgRec *)obj;
    u8 i;
    for (i = 0; i < 24; i++) {
        if ((u32)r->fCC < (u32)(D_8011C138[i].start + 16)) {
            u32 *packet = func_8002D464();
            u32 elapsed = r->fCC;
            s32 base = D_8011C138[i].start;
            s32 red, green, blue;
            s32 height, radial;
            s16 angle;
            SVECTOR v;
            s32 unused[2]; /* Original sibling: func_801144B4 (same file) leaves sp+0x10..0x27 unused, covering this
                            * function's sp+0x18..0x1F above v. */
            if (elapsed < (u32)base) {
                red = 0x60;
                green = 0xe0;
                blue = 0x60;
                angle = D_8011C138[i].angle;
                height = (D_8011C138[i].rise / 16) * elapsed;
                radial = (D_8011C138[i].radius / 16) * elapsed;
            } else {
                u32 delta = elapsed - base;
                s16 d = delta;
                red = 0x60 - d * 6;
                green = -0x20 - d * 14;
                blue = red;
                angle = D_8011C138[i].angle;
                height = base * (D_8011C138[i].rise / 16);
                radial = base * (D_8011C138[i].radius / 16);
                height += delta * (D_8011C138[i].rise / 32);
                radial += delta * (D_8011C138[i].radius / 32);
            }
            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
            v.vy = r->pos.y + height;
            packet[1] = ((blue & 0xff) << 16) | ((green & 0xff) << 8) | 0x2e000000 | (red & 0xff);
            packet[2] = ((u32)(u16)v.vy << 16) + v.vx;
            packet[7] = 0x3f40;
            packet[9] = 0x3f5f;
            packet[3] = 0x3d482040;
            packet[5] = 0x2e205f;
            packet[6] = 0x30;
            packet[8] = 0;
            packet[4] = v.vz;
        }
        if (r->fCC == D_8011C138[i].start + 16)
            r->f0B--;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", func_80111780);
#endif


extern u32 D_8011C1F8[];

/* Calls the handler D_8011C1F8[f08] with the record and the address of the record plus 0xD0. */
void func_80111A7C(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    PS1_FN(StgFn2, D_8011C1F8[obj->f08])(obj, (s32 *)((u8 *)obj + 0xD0) /* PS1-layout */);
}

INCLUDE_RODATA("asm/us/ovl/st17/nonmatchings/text_8010C36C", D_801003B0);

INCLUDE_RODATA("asm/us/ovl/st17/nonmatchings/text_8010C36C", D_801003C0);

extern u8 D_8011C210[];
extern u8 D_8011C211[];
extern u8 D_8011C21C[];
extern u8 D_8011C21D[];

/* The effect slot func_80111AB8 clears and fills (PS1-layout): bytes 0 and 1, halfwords at 4 and 6, a halfword at 0xA, one at 0xC and a byte at 0xE. */
typedef struct {
    u8 f0;
    u8 f1;
    u8 pad2[2];
    s16 f4;
    s16 f6;
    u8 pad8[2];
    s16 fA;
    s16 fC;
    s8 fE;
} StgSlotAB;
PS1_LAYOUT(StgSlotAB, 0x10);
#ifndef VERSION_PC /* checked on the PS1 build, as in ovl/stgrec.h: the PC build cannot take this form of offsetof as a constant */
STATIC_ASSERT(STG_OFF(StgSlotAB, fA) == 0xA, offset_StgSlotAB_fA);
STATIC_ASSERT(STG_OFF(StgSlotAB, fC) == 0xC, offset_StgSlotAB_fC);
STATIC_ASSERT(STG_OFF(StgSlotAB, fE) == 0xE, offset_StgSlotAB_fE);
#endif

#ifdef NON_MATCHING
/* Starts one effect: marks the record, copies its position block, clears the slot and seeds it and the record's velocity from one rand()
 * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
void func_80111AB8(StgRec *rec, s32 *slot_raw) {
    StgSlotAB *slot = (StgSlotAB *)slot_raw;
    u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

    rec->f00 |= 2;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    slot->f0 = 0;
    slot->f1 = 0;
    slot->f4 = 0;
    slot->f6 = 0;
    r = rand();
    switch (rec->f03) {
    case 0:
    case 1:
        if (rec->f0C == 0) {
            slot->fA = rec->pos.x - ((r & 0xF) + 0x1900);
            rec->f44 = -0x50 - (s32)((r >> 2) & 3);
        } else {
            slot->fA = rec->pos.x + ((r & 0xF) + 0x1900);
            rec->f44 = ((r >> 2) & 3) + 0x50;
        }
        rec->f46 = 0;
        rec->f48 = 0;
        rec->f88 = 0x3D08000E;
        rec->f8C = 0x2C808080;
        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
        break;
    case 2:
        switch (rec->f0C) {
        case 0:
        case 7:
            rec->f4C = -0x20 - (s32)(r & 0xF);
            break;
        case 1:
        case 6:
            rec->f4C = -0x10 - (s32)(r & 7);
            break;
        case 2:
        case 5:
            rec->f4C = (r & 7) + 0x10;
            break;
        case 3:
        case 4:
            rec->f4C = (r & 0xF) + 0x20;
            break;
        }
        if (!(rec->f0C & 1)) {
            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
            rec->f50 = -0x10;
        } else {
            rec->f4E = ((r >> 3) & 0xF) + 0x20;
            rec->f50 = -0x10;
        }
        slot->fE = (r >> 6) & 0xF;
        rec->f88 = 0x3C48000E;
        rec->f8C = 0x2C808080;
        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
        break;
    }
    slot->fC = (s8)rec->f0F + rec->f0D * 2;
    *(u16 *)&rec->f98 = 0x40;
    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
    rec->fC4 = 0;
    rec->fC0 = 0;
    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    *(u16 *)&rec->f90 = rec->pos.x;
    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
    *(u16 *)&rec->f94 = rec->pos.z;
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", func_80111AB8);
#endif

extern u32 D_8011C204[];
void func_80112748(StgRec *, u8 *);

/* The drift record St17_step_target_drift gets as its second argument (PS1-layout: the 0x16-byte head of a pool record, through dz). */
typedef struct {
    u8 f0;          /* 0x00, bit 0: finished */
    u8 f1;          /* 0x01, a frame counter */
    u16 f2;         /* 0x02 */
    s16 f4;         /* 0x04, the step counter */
    u8 pad6[0x8];
    u8 fE;          /* 0x0E */
    u8 padF;
    u16 dx;         /* 0x10, the offset to the target (from the record fCC) */
    u16 dy;         /* 0x12 */
    u16 dz;         /* 0x14 */
} StgDrift;
PS1_LAYOUT(StgDrift, 0x16);

typedef void StgFnFx(StgRec *, StgDrift *);

/* Copies pos, fix and rot into pos2, fix2 and rot2, stores rand() as a halfword at sub_words + 2, calls
 * the handler D_8011C204[f03] with (obj, sub_words), sets f1C, f20 and f24 to pos.x, pos.y and pos.z
 * shifted left by 0x10, copies pos.x, pos.y and pos.z to the halfwords f90, +0x92 and f94, and
 * calls func_80112748(obj, sub_words). When the byte at sub_words has the mask 0x01 set afterwards, it
 * clears that mask and sets f08 = 2 and f09 = 0. */
void func_80111D54(StgRec *obj, s32 *sub_words) {
    s32 flags;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    ((StgDrift *)sub_words)->f2 = rand();
    PS1_FN(StgFnFx, D_8011C204[obj->f03])(obj, (StgDrift *)sub_words);
    obj->f1C = (u32)(s32)obj->pos.x << 0x10; /* pos.x is re-read for the halfword copy below; a local changes 20 lines, 300 -> 296 B */
    obj->f20 = (u32)(s32)obj->pos.y << 0x10; /* pos.y is re-read for the halfword copy below; a local changes 20 lines, 300 -> 296 B */
    obj->f24 = (u32)obj->pos.z << 0x10; /* pos.z is re-read for the halfword copy below; a local changes 21 lines, 300 -> 296 B */
    *(u16 *)&obj->f90 = obj->pos.x;
    *(u16 *)((u8 *)obj + 0x92) = obj->pos.y; /* PS1-layout */
    *(u16 *)&obj->f94 = obj->pos.z;
    func_80112748(obj, (u8 *)sub_words);
    flags = *(u8 *)sub_words; /* PS1-layout */
    if (flags & 1) {
        *(u8 *)sub_words = flags & 0xFE; /* PS1-layout */
        obj->f08 = 2;
        obj->f09 = 0;
    }
}


/* Switch on f09 (the second argument is unused). Case 0: calls func_80031618(); when it returns
 * non-NULL, sets bytes 0, 2, 3 and 0xD of that record to 5, 0x80, 0x41 and 0, and copies pos to its
 * StgPos at +0x38; f09++ in either case and returns. Case 1: calls func_800318D8(arg0). */
void func_80111E80(StgRec *r, s32 *unused) {
    u8 *c;

    switch (r->f09) {
    case 0:
        c = func_80031618();
        if (c != NULL) {
            c[0] = 5;
            c[2] = 0x80;
            c[3] = 0x41;
            *(StgPos *)(c + 0x38) /* PS1-layout */ = ((StgMove *)r)->pos;
            c[0xD] = 0;
        }
        r->f09 = r->f09 + 1;
        return;
    case 1:
        func_800318D8((u8 *)r);
        return;
    }
}


/* Adds the halfwords at +0x44, +0x46 and +0x48 to those at +0x14, +0x16 and +0x18, then sets the
 * bytes at +0x96 and +0x97 to D_8011C210[i] and D_8011C211[i] with i = ((t % 6) & 0xFF) * 2 and t =
 * byte 1 of fx >> 1, and increments byte 1 of fx. */
void func_80111F2C(StgRec *obj, StgDrift *drift_slot) {
    StgFx *fx = (StgFx *)drift_slot; /* the table's record viewed as an effect slot */
    u16 *pos = (u16 *)((u8 *)obj + 0x14); /* PS1-layout */
    u16 *ang = (u16 *)((u8 *)obj + 0x44); /* PS1-layout */
    u32 t;
    s32 frame_offset;

    pos[0] = (pos[0] + ang[0]);
    pos[1] = (pos[1] + ang[1]);
    pos[2] = (pos[2] + ang[2]);
    t = (u8)fx->pad1 >> 1;
    frame_offset = ((t - (t / 6) * 6) & 0xFF) * 2;
    *((u8 *)obj + 0x96) /* PS1-layout */ = D_8011C210[frame_offset];
    *((u8 *)obj + 0x97) /* PS1-layout */ = D_8011C211[frame_offset];
    fx->pad1 = (fx->pad1 + 1);
}

/* Switch on f09, read first. Case 0: stores (rand() & 7) * 0x84 + 0x3A0 (negated when f0C is 1) as
 * a halfword at fx + 8 and does f09++. Case 1: when f0C is 0, f09++ if pos.x is below that
 * halfword; otherwise f09++ if pos.x is above it. Case 2: while the halfword at fx + 4 is below
 * 0x10, adds 1 to f44 (subtracts 1 when f0C is nonzero), adds 1 to f46 and increments that counter;
 * once it is 0x10 or more, f09++. After the switch, always adds f44, f46 and f48 to pos.x, pos.y
 * and pos.z, sets the bytes +0x96 and +0x97 from D_8011C210 and D_8011C211 at ((t % 6) & 0xFF) * 2
 * with t = byte 1 of fx >> 1, and increments byte 1 of fx. */
void func_80111FCC(StgRec *obj, StgDrift *drift_slot) {
    StgFx *fx = (StgFx *)drift_slot; /* the table's record viewed as an effect slot */
    s32 random_distance;
    s32 frame_offset;
    u32 t;
    /* NEEDED: widening `state` from u8 to u32 gives 26 differing lines, size 512 -> 500 B, to s32 gives 20 differing lines, size 512 -> 524 B (formlint). */
    u8 state = obj->f09;

    switch (state) {
    case 0:
        random_distance = ((rand() & 7) * 0x84) + 0x3A0;
        *(s16 *)((u8 *)fx + 0x8) /* PS1-layout */ = random_distance;
        if (obj->f0C == 1) {
            *(s16 *)((u8 *)fx + 0x8) /* PS1-layout */ = -random_distance;
        }
        obj->f09 = obj->f09 + 1;
        break;
    case 1:
        /* the store of state + 1 is written in both arms (a shared compare result compiles differently); state is the f09 read before the switch */
        if (obj->f0C == 0) {
            if (((StgMove *)obj)->pos.x < *(s16 *)((u8 *)fx + 0x8) /* PS1-layout */) {
                obj->f09 = state + 1;
            }
        } else if (((StgMove *)obj)->pos.x > *(s16 *)((u8 *)fx + 0x8) /* PS1-layout */) {
            obj->f09 = state + 1;
        }
        break;
    case 2:
        if (*(s16 *)((u8 *)fx + 0x4) /* PS1-layout */ < 0x10) {
            if (obj->f0C == 0) {
                obj->f44 = obj->f44 + 1;
            } else {
                obj->f44 = obj->f44 - 1;
            }
            /* NEEDED: caching `obj->f46` in a local gives 22 differing lines (formlint). */
            obj->f46 = obj->f46 + 1;
            *(s16 *)((u8 *)fx + 0x4) /* PS1-layout */ = *(s16 *)((u8 *)fx + 0x4) /* PS1-layout */ + 1;
        } else {
            obj->f09 = state + 1;
        }
        break;
    }
    ((StgMove *)obj)->pos.x = ((StgMove *)obj)->pos.x + obj->f44;
    ((StgMove *)obj)->pos.y = ((StgMove *)obj)->pos.y + obj->f46;
    ((StgMove *)obj)->pos.z = ((StgMove *)obj)->pos.z + obj->f48;
    t = (u8)fx->pad1 >> 1;
    /* the remainder is written out and byte-masked: (t % 6) * 2 changes one line and the function size */
    frame_offset = ((t - (t / 6) * 6) & 0xFF) * 2;
    *((u8 *)obj + 0x96) /* PS1-layout */ = D_8011C210[frame_offset];
    *((u8 *)obj + 0x97) /* PS1-layout */ = D_8011C211[frame_offset];
    fx->pad1 = (fx->pad1 + 1);
}


#define ABS(x) ((x) < 0 ? -(x) : (x)) /* evaluates its operand twice, as the original does: the abs() builtin changes 8 lines in case 2 and 22 in case 3 */
/* The drift toward the target point at fCC: case 0 eases the speed f4C..f50 out over 16 steps, case 1 bobs the y speed for 64 steps,
 * case 2 heads for the target at 1/64 of the offset until one axis is within 0x400, case 3 closes in (1/16 or 1/32) until all three are
 * within 0x28 or 0x100 steps pass, then sets the finished bit. The jitter bits of f2 are added to x and y, and the colour pair comes from
 * the table at D_8011C21C (the first entry while in case 0). */
/* Step the drift effect toward the target linked through fCC.
 * Ease the old velocity, bob vertically, then approach at two speeds.
 * Set the finished bit on arrival or timeout and update the colour pair. */
void St17_step_target_drift(StgRec *actor, StgDrift *drift) {
    s32 axis_offset;
    s32 scaled_offset; /* the shifted offset, taken before the sign test: (d >> 6) + 4 written in each arm changes 46 lines */
    s32 colour_index;

    /* fCC is read again for each axis: one pointer local changes 53 lines (1404 -> 1396 B) */
    drift->dx = *(u16 *)PS1_P(u8, actor->fCC) /* PS1-layout */ - ((StgMove *)actor)->pos.x;
    drift->dy = *(u16 *)(PS1_P(u8, actor->fCC) + 2) /* PS1-layout */ - ((StgMove *)actor)->pos.y;
    drift->dz = *(u16 *)(PS1_P(u8, actor->fCC) + 4) /* PS1-layout */ - ((StgMove *)actor)->pos.z;
    switch (actor->f09) {
    case 0:
        if (drift->f4 < 0x10) {
            actor->f44 = (actor->f4C / 16) * (0x10 - drift->f4);
            actor->f46 = (actor->f4E / 16) * (0x10 - drift->f4);
            actor->f48 = (actor->f50 / 16) * (0x10 - drift->f4);
            drift->f4 = drift->f4 + 1;
        } else {
            drift->f4 = 0;
            actor->f44 = 0;
            actor->f46 = 0;
            actor->f48 = 0;
            actor->f4C = 0;
            actor->f4E = 0;
            actor->f50 = 0;
            actor->f09 = actor->f09 + 1;
        }
        break;
    case 1:
        if (drift->f4 < 0x40) {
            switch (drift->f4 >> 2) {
            case 6:
                actor->f4E = -1;
                break;
            case 2:
            case 10:
                actor->f4E = 0;
                break;
            case 0:
            case 14:
                actor->f4E = 1;
                break;
            }
            drift->f4 = drift->f4 + 1;
            actor->f46 = actor->f46 + actor->f4E;
        } else {
            drift->f4 = 0;
            actor->f44 = 0;
            actor->f46 = 0;
            actor->f48 = 0;
            actor->f4C = 0;
            actor->f4E = 0;
            actor->f50 = 0;
            actor->f09 = actor->f09 + 1;
        }
        break;
    case 2:
        axis_offset = (s16)drift->dx; /* the u16 field read as s16 (lhu, sll, sra): an s16 field or no cast changes 20-30 lines; a local for the offset 37-42 */
        scaled_offset = axis_offset >> 6;
        actor->f44 = (axis_offset > 0) ? scaled_offset + 4 : scaled_offset - 4;
        axis_offset = (s16)drift->dy; /* the u16 field read as s16 (lhu, sll, sra): an s16 field or no cast changes 20-30 lines; a local for the offset 37-42 */
        scaled_offset = axis_offset >> 6;
        actor->f46 = (axis_offset > 0) ? scaled_offset + 4 : scaled_offset - 4;
        axis_offset = (s16)drift->dz; /* the u16 field read as s16 (lhu, sll, sra): an s16 field or no cast changes 20-30 lines; a local for the offset 37-42 */
        scaled_offset = axis_offset >> 6;
        actor->f48 = (axis_offset > 0) ? scaled_offset + 4 : scaled_offset - 4;
        if (ABS((s16)drift->dx) < 0x400 || ABS((s16)drift->dy) < 0x400 || ABS((s16)drift->dz) < 0x400) {
            drift->f4 = 0;
            actor->f09 = actor->f09 + 1;
        }
        break;
    case 3:
        if (drift->fE == 0) {
            axis_offset = (s16)drift->dx; /* as above: without the cast 20-24 lines */
            scaled_offset = axis_offset >> 4;
            actor->f44 = (axis_offset > 0) ? scaled_offset + 0xC : scaled_offset - 0xC;
            axis_offset = (s16)drift->dy; /* as above: without the cast 20-24 lines */
            scaled_offset = axis_offset >> 4;
            actor->f46 = (axis_offset > 0) ? scaled_offset + 0xC : scaled_offset - 0xC;
            axis_offset = (s16)drift->dz; /* as above: without the cast 20-24 lines */
            scaled_offset = axis_offset >> 4;
            actor->f48 = (axis_offset > 0) ? scaled_offset + 0xC : scaled_offset - 0xC;
        } else {
            axis_offset = (s16)drift->dx; /* as above: without the cast 20-24 lines */
            scaled_offset = axis_offset >> 5;
            actor->f44 = (axis_offset > 0) ? scaled_offset + 8 : scaled_offset - 8;
            axis_offset = (s16)drift->dy; /* as above: without the cast 20-24 lines */
            scaled_offset = axis_offset >> 5;
            actor->f46 = (axis_offset > 0) ? scaled_offset + 8 : scaled_offset - 8;
            axis_offset = (s16)drift->dz; /* as above: without the cast 20-24 lines */
            scaled_offset = axis_offset >> 5;
            actor->f48 = (axis_offset > 0) ? scaled_offset + 8 : scaled_offset - 8;
        }
        if (drift->f4 < 0x100) {
            drift->f4 = drift->f4 + 1;
        } else {
            drift->f4 = 0;
            drift->f0 = drift->f0 | 1;
        }
        if (ABS((s16)drift->dx) < 0x28 && ABS((s16)drift->dy) < 0x28 && ABS((s16)drift->dz) < 0x28) {
            drift->f4 = 0;
            drift->f0 = drift->f0 | 1;
        }
        break;
    }
    /* x, y, z in this order: the order x, z, y keeps a1 busy in the tail and moves drift to a3 (77 lines) */
    ((StgMove *)actor)->pos.x += (actor->f44 + ((drift->f2 >> 2) & 3));
    ((StgMove *)actor)->pos.y += (actor->f46 + ((drift->f2 >> 4) & 3));
    ((StgMove *)actor)->pos.z += actor->f48;
    if (actor->f09 == 0) {
        *((u8 *)actor + 0x96) /* PS1-layout */ = D_8011C21C[0];
        *((u8 *)actor + 0x97) /* PS1-layout */ = D_8011C21D[0];
        return;
    }
    colour_index = drift->f1 & 0x1E;
    *((u8 *)actor + 0x96) /* PS1-layout */ = D_8011C21C[colour_index];
    *((u8 *)actor + 0x97) /* PS1-layout */ = D_8011C21D[colour_index];
    drift->f1 = drift->f1 + 1;
}

/* When the word at +0xBC has any of the mask 0x0A000000 set, sets the mask 0x01 of byte 0 of sub_bytes. Otherwise: when f03 is 0 or 1
 * and either f0C is 0 with pos.x below the halfword at sub_bytes + 0xA or f0C is 1 with pos.x above it, sets that mask too; then, whether
 * or not it did, calls func_800341BC(&pos, 0x40, 0, 0x8000, f01, rec + 0xBC, (halfword at sub_bytes + 0xC) | 0x04000000, 0, (f0E != 0) << 7).
 * In both cases it then clears the word at +0xBC, and sets the mask 0x01 of byte 0 of sub_bytes when func_80049C24(obj) is nonzero. */
void func_80112748(StgRec *obj, u8 *sub_bytes) {
    u8 *effect_word_bytes;
    s32 shape_flag; /* computed up front, as the original does, as a local so cc1 keeps the sltu/sll pair */
    s8 side;
    s32 kind;

    if (*(u32 *)((u8 *)obj + 0xBC) & 0x0A000000) { /* PS1-layout: a word over fBC and fBE */
        sub_bytes[0] = sub_bytes[0] | 1; /* PS1-layout */
    } else {
        shape_flag = (u32)(*(s8 *)&obj->f0E != 0) << 7;
        kind = obj->f03;
        if (kind >= 0) { /* nested, not `>= 0 && < 2`: cc1 would fold the range test into one unsigned compare */
            if (kind < 2) {
                side = obj->f0C;
                /* NEEDED (formlint plain variants): reread obj->pos.x x2 cached in a new local of
                 * the field's own type: 15 differing lines.
                 */
                if ((side == 0 && obj->pos.x < *(s16 *)(sub_bytes + 0xA)) /* PS1-layout */
                    || (side == 1 && obj->pos.x > *(s16 *)(sub_bytes + 0xA))) { /* PS1-layout */
                    sub_bytes[0] = sub_bytes[0] | 1; /* PS1-layout */
                }
            }
        }
        effect_word_bytes = (u8 *)obj + 0xBC; /* PS1-layout */
        func_800341BC((u8 *)&obj->pos, 0x40, 0, 0x8000, obj->f01, effect_word_bytes, *(s16 *)(sub_bytes + 0xC) | 0x04000000, 0, shape_flag); /* PS1-layout */
    }
    *(u32 *)((u8 *)obj + 0xBC) = 0; /* PS1-layout */
    if (func_80049C24((u8 *)obj) != 0) {
        sub_bytes[0] = sub_bytes[0] | 1; /* PS1-layout */
    }
}

void func_80051BAC(u8 *rec);
extern u32 D_8011C248[];

/* Per-frame step of a stage record: runs its state handler by f08, then func_80051BAC queues it (flag byte mask 3) and clears +0x7C.
 * Calls the handler D_8011C248[f08] with the record, then func_80051BAC on it. */
void Stg_dispatch_and_queue_contact(ObjHdr *h) {
    PS1_FN(StgFn, D_8011C248[((StgRec *)h)->f08])((StgRec *)h);
    func_80051BAC((u8 *)h);
}

extern s8 D_800B56B7[], D_800B56B8[];
extern u8 D_8011C23C[];
void Stg_shot_fx_spawn(StgRec *rec, s32 mode);
void Stg_near_obj_register(StgRec *obj);

typedef struct { s32 a, b, c, d; } St17P16; /* four words copied as one unit */
PS1_LAYOUT(St17P16, 16);

/* Set-up step of a record: builds a rotation (vx from f66 when bit 6 of f03 is set, else from func_80039B80; vy from f64) plus random
 * jitter whose range depends on f03 bit 6 and D_800B56B8[0], builds the matrix at +0x8C (RotMatrixYXZ, ScaleMatrix), turns the vector (0,
 * 0, -0x1000) with it (ApplyMatrix) into the velocity words f44/f46/f48 (scaled by 0xF/2 when bit 6 of f03 is clear and D_800B56B7[0] >= 3,
 * else by 0x19/4), copies the high halfwords of the fixed-point words into pos, sets fB4 = 0x02808080, calls func_8002F9C4, sets f0B with
 * func_80037634, advances f08, calls Stg_near_obj_register and func_8001A050(0x120, &pos). */
void Stg_shot_init(StgRec *r) {
    SVECTOR rot;
    VECTOR vec;
    MATRIX *mtx;
    s32 x;
    s32 y;
    s32 z;

    r->f00 |= 6;
    r->f06 |= 0x20;
    r->fC4 = 0;
    *(s32 *)((u8 *)r + 0xC8) = 0; /* PS1-layout */
    r->f78 = PS1_A(D_8011C23C);
    if (r->f03 & 0x40) {
        rot.vx = r->f66;
    } else {
        Nearobj_mask_clear(r->f0D);
        rot.vx = func_80039B80();
    }
    rot.vy = r->f64 & 0xFFF;
    rot.vz = 0;
    if (r->f03 & 0x40) {
        rot.vx += ((rand() & 7) - 4) * 2;
        rot.vy += ((rand() & 7) - 4) * 2;
    } else {
        switch (D_800B56B8[0]) {
        case 0:
            rot.vx += ((rand() & 3) - 2) * 2;
            rot.vy += ((rand() & 3) - 2) * 2;
            break;
        case 1:
            rot.vx += ((rand() & 7) - 4) * 2;
            rot.vy += ((rand() & 7) - 4) * 2;
            break;
        case 2:
        default:
            rot.vx += ((rand() & 0xF) - 8) * 2;
            rot.vy += ((rand() & 0xF) - 8) * 2;
            break;
        }
    }
    mtx = (MATRIX *)((u8 *)r + 0x8C); /* PS1-layout */
    RotMatrixYXZ(&rot, mtx);
    vec.vy = 0x1000;
    vec.vz = 0x1000;
    vec.vx = 0x1000;
    ScaleMatrix(mtx, &vec);
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = -0x1000;
    ApplyMatrix(mtx, &rot, &vec);
    if (!(r->f03 & 0x40) && D_800B56B7[0] >= 3) {
        r->f44 = (u32)(vec.vx * 0xF) >> 1; /* each vec word read in both arms: a local changes 14 lines, 1032 -> 1012 B (formlint) */
        r->f46 = (u32)(vec.vy * 0xF) >> 1; /* a local: 24 lines, 1004 B */
        r->f48 = (u32)(vec.vz * 0xF) >> 1; /* a local: 22 lines, 1008 B */
    } else {
        r->f44 = (u32)(vec.vx * 0x19) >> 2;
        r->f46 = (u32)(vec.vy * 0x19) >> 2;
        r->f48 = (u32)(vec.vz * 0x19) >> 2;
    }
    r->f4C = 0;
    r->f4E = 0;
    r->f50 = 0;
    r->f7C = 0;
    if (r->f03 & 0x40) {
        r->f1C += r->f44 * 0x1C0;
        r->f20 += r->f46 * 0x1C0;
        r->f24 += r->f48 * 0x1C0;
    }
    x = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
    y = *(u16 *)((u8 *)r + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)r + 0x26); /* PS1-layout */
    r->pos.x = x;
    *(u16 *)((u8 *)r + 0xAC) = x; /* PS1-layout: fAC/fAD as one halfword */
    r->pos.y = y;
    r->fAE = y;
    r->pos.z = z;
    r->fB0 = z;
    *(St17P16 *)((u8 *)r + 0x34) = *(St17P16 *)((u8 *)r + 0x1C); /* PS1-layout: the four words 0x1C..0x28 saved at 0x34..0x40 */
    *(StgPos *)((u8 *)r + 0x2C) = r->pos; /* PS1-layout: the copy of the position at +0x2C */
    r->fB4 = 0x02808080;
    r->f02 = 0x82;
    func_8002F9C4((u8 *)r, NULL);
    r->f02 = 0x2E;
    r->f0B = func_80037634(D_800B51B0, 2);
    r->f08++;
    Stg_shot_fx_spawn(r, 0);
    Stg_near_obj_register(r);
    func_8001A050(0x120, &r->pos);
}

/* Per-frame step of an aimed shot (shl_02's Shl_update_aimed_shot is the same code).
 * When func_80037694(r, 0) is nonzero or f7C is nonzero: calls func_800318D8(r) if f03 has the mask
 * 0x40, else func_80031930(r), then Stg_shot_fx_spawn(r, 1), and returns. Otherwise copies f1C to f34,
 * f20 and f24 to the words at +0x38 and +0x3C, f28 to f40 and pos to the StgPos at +0x2C, then
 * post-decrements f0B. When its old value was nonzero, adds f44, f46 and f48 (sign-extended,
 * shifted left by 8) to f1C, f20 and f24, copies their high halfwords to pos.x, pos.y and pos.z and
 * to fAC, fAE and fB0, and calls Stg_near_obj_register(r). When it was 0, calls func_800318D8(r) if
 * f03 has the mask 0x40, else func_80031930(r), and returns. */
void Stg_update_aimed_shot(StgRec *r) {
    u32 x;
    u32 y;
    u32 z;

    if ((func_80037694((u8 *)r, 0) != 0) || (r->f7C != 0)) {
        if (r->f03 & 0x40) {
            func_800318D8((u8 *)r);
        } else {
            func_80031930((u8 *)r);
        }
        Stg_shot_fx_spawn(r, 1);
        return;
    }
    r->f34 = r->f1C;
    *(u32 *)((u8 *)r + 0x38) = r->f20; /* PS1-layout: the words at +0x38 and +0x3C */
    *(u32 *)((u8 *)r + 0x3C) = r->f24; /* PS1-layout */
    r->f40 = r->f28;
    *(StgPos *)((u8 *)r + 0x2C) = r->pos; /* PS1-layout: the copy of the position at +0x2C */
    if (r->f0B-- != 0) {
        r->f1C += (u32)(s32)r->f44 << 8;
        r->f20 += (u32)(s32)r->f46 << 8;
        r->f24 += (u32)(s32)r->f48 << 8;
        x = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
        y = *(u16 *)((u8 *)r + 0x22); /* PS1-layout */
        z = *(u16 *)((u8 *)r + 0x26); /* PS1-layout */
        r->pos.x = x;
        *(u16 *)((u8 *)r + 0xAC) = x; /* PS1-layout: fAC/fAD as one halfword */
        r->pos.y = y;
        r->fAE = y;
        r->pos.z = z;
        r->fB0 = z;
    } else {
        if (r->f03 & 0x40) {
            func_800318D8((u8 *)r);
            return;
        }
        func_80031930((u8 *)r);
        return;
    }
    Stg_near_obj_register(r);
}

extern s8 D_800B5321;
/* Stg_near_obj_register: registers the stage record (obj) in the near-object table with func_8003430C. The first position is the record's own (+0x14) doubled
 * minus its copy at +0x2C (a vector on the stack, the second is the position +0x14), both with extent 0x20; the flag is 0xA000 with the constant tag
 * 0x08000005 when bit 6 of the byte +3 is set, otherwise 0x6000 when the signed byte +0xC is not 0 and 0x4000 when it is, and the tag is the player's table
 * value (func_800375D4(Player_work, 2), 0x1000 when D_800B5321 is 0) | 0x08000000. The other arguments are 0x200, the record's byte +1, its area +0xC4, 0 and
 * 0x80. Called directly by other functions of the overlay. */
void Stg_near_obj_register(StgRec *obj) {
    s16 rel_pos[4]; /* func_8003430C copies 8 bytes from its first argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 player_val;

    PS1_RESIDUE(rel_pos[3]);
    player_val = func_800375D4(D_800B51B0, 2);
    rel_pos[0] = obj->pos.x * 2 - *(u16 *)((u8 *)obj + 0x2C); /* PS1-layout: the copy of the position at +0x2C */
    rel_pos[1] = obj->pos.y * 2 - *(u16 *)((u8 *)obj + 0x2E); /* PS1-layout */
    rel_pos[2] = obj->pos.z * 2 - *(u16 *)((u8 *)obj + 0x30); /* PS1-layout */
    if (D_800B5321 == 0) {
        player_val = 0x1000;
    }
    if (obj->f03 & 0x40) {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0xA000, obj->f01, (u8 *)obj + 0xC4, 0x08000005, 0, 0x80);
    } else if (obj->f0C != 0) {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4, player_val | 0x08000000, 0, 0x80);
    } else {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4, player_val | 0x08000000, 0, 0x80);
    }
}

/* Spawns the effect record kind 1 / 0x85 for a shot (called by the shot's set-up st05's Stg_shot_init with mode 0 and by its step with 1): the position (+0x14) goes to +0x1C of the new record and the
 * velocity (+0x44, +0x46, +0x48) to +0x30. The shot kinds 0x40..0x42 (byte +3) give the new record's byte +3 as mode + 0x10, the others mode; its word +0x40 is the shot's
 * yaw (+0x64) turned a quarter turn (+0x400 for 0x40 and the others, -0x400 for 0x41; & 0xFFF), or 0xFFFF for the kind 0x42.
 * The same function as st05's Stg_shot_fx_spawn (identical asm: tools/families.py). */
void Stg_shot_fx_spawn(StgRec *rec, s32 mode) {
    u32 kind; /* the kind byte f03, read once */
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0x85;
        fx->f1C = *(u16 *)&rec->pos.x;
        fx->f1E = *(u16 *)&rec->pos.y;
        fx->f20 = *(u16 *)&rec->pos.z;
        *(u16 *)((u8 *)fx + 0x30) = rec->f44; /* PS1-layout: halfwords at +0x30, +0x32, +0x34 */
        *(u16 *)((u8 *)fx + 0x32) = rec->f46; /* PS1-layout */
        *(u16 *)((u8 *)fx + 0x34) = rec->f48; /* PS1-layout */
        /* matching form: the yaw and the byte +3 are stored in every arm of the chain. Tried and not matching: the default stores first and the kinds 0x41/0x42 overwriting
         * the yaw, then one `f03 >= 0x40 && f03 <= 0x42` test for the +0x10 (248 B against 256); a switch on f03 (280 B). */
        kind = rec->f03;
        if (kind == 0x40) {
            /* `rec->f64` is read 3 times: cached in a local it gives 36 differing lines (256 -> 264 B) (formlint) */
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x41) {
            fx->f40 = (rec->f64 - 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x42) {
            fx->f40 = 0xFFFF;
            fx->f3 = mode + 0x10;
        } else {
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode;
        }
    }
}

extern u32 D_8011C250[];

/* Calls the handler D_8011C250[f3] with the record. */
void func_80113088(ObjHdr *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, D_8011C250[fx->f3])(fx);
}

extern u8 D_8011C264[12]; /* 6 pairs of bytes; D_8011C265 is the second byte of the first pair */
extern u8 D_8011C265[11];

/* Effect handler: initialises the record on its first call, then for 12 frames steps f22/f23 through a 6-pair table and moves/fades it; afterwards calls func_80031988. */
void func_801130C4(StgFx *fx) {
    s32 v;
    s8 m; /* narrow like the original's table index: an s32 m changes nine listing lines */

    if (fx->f08 == 0) {
        fx->f14 = 0x3D48000E;
        fx->f18 = 0x2E808080;
        fx->kind |= 2;
        /* these two table reads are overwritten by the first step below but stay for the match: deleting them changes 26 lines */
        fx->f22 = D_8011C264[0];
        fx->f23 = D_8011C265[0];
        fx->f24 = 0x60;
        fx->f0C = 0;
        fx->f0D = 0;
        fx->f08++;
    }
    if ((s8)fx->f0C < 0xC) {
        v = (s8)fx->f0C >> 1;
        m = v % 6;
        fx->f0D = m;
        fx->f22 = D_8011C264[m * 2];
        fx->f23 = D_8011C265[(s8)fx->f0D * 2];
        /* the u16 views of f1E and f20 are matching forms (unsigned halfword operand) */
        fx->f1E = ((u16)fx->f1E - 6) - (rand() & 7);
        fx->f20 = (u16)fx->f20 + 0xC + (rand() & 7);
        fx->f0C++;
        fx->f24 += 2;
        fx->f18 += 0xFFF7F7F8;
        return;
    }
    func_80031988((u8 *)fx);
}

/* Effect handler like func_8011338C: every fifth frame spawns a record at the position stored at +0x44, jittered by one
 * rand() word (x and z get a signed 9-bit offset, y is raised by 0x400 less a byte); after 41 frames calls func_80031988. */
void func_80113234(StgFx *self) {
    StgFx *fx;
    StgPos *p;
    u32 rnd;
    s16 rnd16;
    s16 dx; /* s16 like the StgPos coordinates they offset (as s32: 7 differing lines) */
    s16 dz;

    if ((s8)self->f0E % 5 == 0) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x41;
            fx->f0D = 2;
            fx->f38 = *PS1_P(StgPos, *(u32 *)((u8 *)self + 0x44) /* PS1-layout */);
            p = &fx->f38;
            rnd = rand();
            rnd16 = rnd;
            dx = (rnd16 >> 2) & 0x1FF;
            if (!(rnd & 1)) {
                dx = -dx;
            }
            dz = (rnd16 >> 6) & 0x1FF;
            if (!((rnd16 >> 4) & 1)) {
                dz = -dz;
            }
            p->x += dx;
            p->y += 0x400 - ((rnd16 >> 8) & 0xFF);
            p->z += dz;
        }
    }
    self->f0E++;
    if ((s8)self->f0E == 0x29) {
        func_80031988((u8 *)self);
    }
}

/* Effect handler: when the byte f0E (as s8) is a multiple of 5, calls func_80031618(); when it
 * returns non-NULL, sets that record's kind = 5, f2 = 0x80, f3 = 0x41, f0D = 2, copies to its f38
 * the StgPos at the address held in the word at +0x44, and adds to f38.x, .y and .z three offsets
 * built from one rand() word (mask 0x01 selects the form of x, 0x10 that of y, 0x100 that of z).
 * Always then does f0E++ and, when (s8)f0E is 0x29, calls func_80031988(obj). */
void func_8011338C(StgFx *obj) {
    StgFx *fx;
    StgPos *p;
    u32 r;
    s16 r2; /* narrow copy of the random word for the bit tests: a second register in the original; with r itself they share one */
    s32 dx;
    s32 dy;
    s32 dz;

    if ((s8)obj->f0E % 5 == 0) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x41;
            fx->f0D = 2;
            fx->f38 = *PS1_P(StgPos, *(u32 *)((u8 *)obj + 0x44) /* PS1-layout */);
            p = &fx->f38; /* set before rand(): the original keeps it in a register across the call */
            r = rand();
            r2 = r;
            if (r & 1) {
                dx = ((r >> 2) & 0xFF) | 0xFD00;
            } else {
                dx = -0x300 - (r << 0x15 >> 0x17);
            }
            if ((r2 >> 4) & 1) {
                dy = 0x180 - ((r2 >> 6) & 0xFF);
            } else {
                dy = ((r2 >> 6) & 0xFF) - 0x180;
            }
            if ((r2 >> 8) & 1) {
                dz = 0x100 - ((r2 >> 10) & 0xFF);
            } else {
                dz = (r2 >> 10) | 0xFF00;
            }
            p->x += dx;
            p->y += dy; /* y before z */
            p->z += dz;
        }
    }
    obj->f0E++;
    if ((s8)obj->f0E == 0x29) {
        func_80031988((u8 *)obj);
    }
}

/* Effect handler: every fifth frame spawns a spark at the position stored at +0x44, jittered by random amounts; after 41 frames calls func_80031988. */
void func_80113528(StgFx *obj) {
    StgFx *fx;
    StgPos *p;
    u32 r;
    s16 r2; /* narrow copy of the random word for the three bit tests: a second register in the original; with r itself they share one */
    s32 dx;
    s32 dy;
    s32 dz;

    if ((s8)obj->f0E % 5 == 0) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x41;
            fx->f0D = 2;
            fx->f38 = *PS1_P(StgPos, *(u32 *)((u8 *)obj + 0x44) /* PS1-layout */);
            p = &fx->f38; /* set before rand(): the original keeps it in a register across the call */
            r = rand();
            r2 = r;
            if (r & 1) {
                dx = 0x300 - ((r >> 2) & 0xFF);
            } else {
                dx = (r << 0x15 >> 0x17) + 0x300;
            }
            if ((r2 >> 4) & 1) {
                dy = 0x180 - ((r2 >> 6) & 0xFF);
            } else {
                dy = ((r2 >> 6) & 0xFF) - 0x180;
            }
            if ((r2 >> 8) & 1) {
                dz = 0x100 - ((r2 >> 10) & 0xFF);
            } else {
                dz = (r2 >> 10) | 0xFF00;
            }
            p->x += dx;
            p->y += dy; /* y before z */
            p->z += dz;
        }
    }
    obj->f0E++;
    if ((s8)obj->f0E == 0x29) {
        func_80031988((u8 *)obj);
    }
}

/* Twin of func_80113234: every fifth frame spawns a record at the position stored at +0x44, jittered by one rand() word
 * (x and y get a signed 9-bit offset, z is lowered by 0x280 less a byte); after 51 frames calls func_80031988. */
void func_801136C4(StgFx *self) {
    StgFx *fx;
    StgPos *p;
    u32 rnd;
    s16 rnd16;
    s16 dx; /* s16 like the StgPos coordinates they offset (as s32: 19 differing lines) */
    s16 dy;

    if ((s8)self->f0E % 5 == 0) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x41;
            fx->f0D = 2;
            fx->f38 = *PS1_P(StgPos, *(u32 *)((u8 *)self + 0x44) /* PS1-layout */);
            p = &fx->f38;
            rnd = rand();
            rnd16 = rnd;
            dx = (rnd16 >> 2) & 0x1FF;
            if (!(rnd & 1)) {
                dx = -dx;
            }
            dy = (rnd16 >> 6) & 0x1FF;
            if (!((rnd16 >> 4) & 1)) {
                dy = -dy;
            }
            p->x += dx;
            p->y += dy;
            p->z += ((rnd16 >> 8) & 0xFF) - 0x280;
        }
    }
    self->f0E++;
    if ((s8)self->f0E == 0x33) {
        func_80031988((u8 *)self);
    }
}

extern u32 D_8011C288[];

/* Calls the handler D_8011C288[f3] with the record. */
void func_8011381C(ObjHdr *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, D_8011C288[fx->f3])(fx);
}

extern u32 D_8011C290[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C290 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80113858(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011C290[obj->f08])(obj);
}

extern u8 D_8011C270[];
extern u8 D_8011C271[];
/* One slot's x/z offset (D_8011C2A4, indexed by f0D - 1), turned by the slot's matrix. */
typedef struct {
    u16 x;
    u16 z;
} St17FxOffset;
PS1_LAYOUT(St17FxOffset, 4);
extern St17FxOffset D_8011C2A4[];

/* Effect init (state 1): sets the effect's state and draw fields, takes f22/f23 from D_8011C270 by f0F, then places it on
 * slot f0D of the entry func_80036294(f0C): the slot's {x, z} offset from D_8011C2A4, turned by the slot's matrix
 * (ApplyMatrix) and added to the slot's position, goes to f1C/f1E/f20; f28 = f0D * 10 + 0xA0 (the countdown). */
void func_80113894(StgRec *rec)
{
    StgFx *fx = (StgFx *)rec;
    u8 *obj;
    SVECTOR in;
    StgPos pos;
    VECTOR out;
    MATRIX mtx;

    fx->f08 = 1;
    fx->f0E = 2;
    fx->f0F = 0;
    fx->f09 = 0;
    fx->f0A = 0;
    fx->f0B = 0;
    fx->f18 = 0x2E404040;
    fx->f14 = 0x3D080029;
    fx->f06 |= 0x20;
    fx->f22 = D_8011C270[fx->f0F * 2]; /* NEEDED: f0F reread for both bytes; one u8 local costs 12 lines, 476 -> 472 B (formlint) */
    fx->f23 = D_8011C271[fx->f0F * 2];
    fx->f24 = 0x30;
    obj = func_80036294((s8)fx->f0C);
    mtx = *(MATRIX *)(obj + (s8)fx->f0D * 0x20 + 0x1E8); /* PS1-layout */
    in.vx = D_8011C2A4[(s8)fx->f0D - 1].x;
    in.vy = 0;
    in.vz = D_8011C2A4[(s8)fx->f0D - 1].z;
    ApplyMatrix(&mtx, &in, &out);
    pos = *(StgPos *)(obj + (s8)fx->f0D * 8 + 0x180); /* PS1-layout */
    out.vx += pos.x;
    out.vy += pos.y;
    out.vz += pos.z;
    fx->f1C = out.vx;
    fx->f1E = out.vy;
    fx->f20 = out.vz;
    fx->f28 = (s8)fx->f0D * 10 + 0xA0;
}

/* Decrements f28; when it reaches 0, sets f08 = 2 and f28 = 4. */
void func_80113A70(StgRec *obj) {
    u32 timer;

    timer = obj->f28 - 1;
    obj->f28 = timer;
    if (timer == 0) {
        obj->f08 = 2;
        obj->f28 = 4;
    }
}

void func_80114250(u8);

/* Calls func_80114250 with the byte f28, decrements f28, and when it reaches 0 sets f08 = 3 and ORs
 * f00 with 2. */
void func_80113A9C(StgRec *obj) {
    s32 timer;

    /* NEEDED (formlint plain variants): reread obj->f28 x2 cached in a new local of the field's own
     * type: 18 differing lines.
     */
    func_80114250((u8)obj->f28);
    timer = (s32)obj->f28 - 1;
    obj->f28 = timer;
    if (timer == 0) {
        obj->f08 = 3;
        obj->f00 = (u8)(obj->f00 | 2);
    }
}

/* Decrements f0E. When it reaches 0: f0E = 2, f0F++, sets the bytes +0x22 and +0x23 to
 * D_8011C270[(s8)f0F * 2] and D_8011C271[(s8)f0F * 2], sets the word at +0x18 to 0x2E808080 only
 * when (s8)f0F is 2, and sets the word at +0x14 to 0x3D480009. Always adds 1 to the halfword f24,
 * and sets f08 = 4 when (s8)f0F is 0xB. */
void func_80113AF4(StgRec *obj) {
    u8 timer;
    u8 phase;

    timer = obj->f0E - 1;
    obj->f0E = timer;
    if (((u32)timer << 0x18) == 0) {
        obj->f0E = 2;
        phase = obj->f0F + 1;
        obj->f0F = phase;
        *((u8 *)obj + 0x22) = D_8011C270[((s32)((u32)phase << 0x18)) >> 0x17]; /* PS1-layout */
        *((u8 *)obj + 0x23) = D_8011C271[(s8)obj->f0F * 2]; /* PS1-layout */
        if ((s8)obj->f0F == 2) {
            *(u32 *)&obj->pos.z = 0x2E808080;
        }
        *(u32 *)&obj->pos = 0x3D480009;
    }
    *(u16 *)&obj->f24 = (u16)(*(u16 *)&obj->f24 + 1);
    if ((s8)obj->f0F == 0xB) {
        obj->f08 = 4;
    }
}

/* Decrements f0E; when it reaches 0, calls func_80031988(obj). */
void func_80113BA4(StgRec *obj) {
    u8 timer;

    timer = obj->f0E - 1;
    obj->f0E = timer;
    if (((u32)timer << 0x18) == 0) {
        func_80031988((u8 *)obj);
    }
}

extern u32 D_8011C2B0[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C2B0 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80113BE0(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011C2B0[obj->f08])(obj);
}

/* Sets f08 = 1, f18 = 0x2EC0C0C0, f14 = 0x3D08002E, f0E = 0x10, f22 = 0xE0, f09, f0A and f0F = 0,
 * f23 = 0x60, f0B = f0D, then f0D = (s8)f0D * 6 + 8. */
void func_80113C1C(StgRec *rec) {
    StgFx *fx = (StgFx *)rec;

    fx->f08 = 1;
    fx->f18 = 0x2EC0C0C0;
    fx->f14 = 0x3D08002E;
    fx->f0E = 0x10;
    fx->f22 = 0xE0;
    fx->f09 = 0;
    fx->f0A = 0;
    fx->f0F = 0;
    fx->f23 = 0x60;
    fx->f0B = fx->f0D;
    fx->f0D = (s8)fx->f0D * 6 + 8;
}

/* A 2-byte entry of the table at 0x28 of the record (PS1-layout, 12 entries). */
typedef struct {
    u8 a;           /* 0x00 */
    u8 b;           /* 0x01 */
} Stg113C84Slot;
PS1_LAYOUT(Stg113C84Slot, 2);

/* Decrements f0D; only when it reaches 0: sets f08 = 2 and ORs kind with 2. When D_800C4C50 is not
 * 7 it takes ang = ((rand() & 0xF) + 0x10) << 6, h = ((rand() & 7) + 0xD) << 7, dy = rsin(h) * 0x4B
 * >> 8, a radius of rcos(h) * 0x4B >> 8 and f24 = 0x32; otherwise ang = (rand() & 0x1F) << 6, h =
 * ((rand() & 7) + 0xC) << 7, scale 0x19 with >> 6 and f24 = 0x64. Then with t = func_80036294(f0C):
 * f1C = t.pos.x + (rcos(ang) * radius >> 0xC), f20 = t.pos.z + (rsin(ang) * radius >> 0xC), f1E =
 * t.pos.y + dy; fills the 12 two-byte entries at +0x28 with (rand() & 0x1F, (rand() & 7) + 0xC);
 * then, when f0B has the mask 0x01, calls func_8001A008(0xA4, 0, 0) if rand() & 1 is nonzero, else
 * (0xA5, 0, 0); when it lacks that mask, calls func_8001A008(0xA4, 0, 0) if (rand() & 0xF) is 0. */
void func_80113C84(StgRec *rec) {
    StgFx *fx = (StgFx *)rec;
    StgMove *t;
    Stg113C84Slot *slot;
    u32 i;
    s32 ang;
    u32 dy;
    u8 cnt;
    u32 h; /* one variable for the angle and then the horizontal radius, built in steps: a single expression takes the value through v0 first */

    slot = (Stg113C84Slot *)((u8 *)fx + 0x28); /* PS1-layout */
    cnt = fx->f0D - 1;
    fx->f0D = cnt;
    if (((u32)cnt << 0x18) == 0) { /* the original tests the shifted byte (sll 24), not a masked compare */
        fx->f08 = 2;
        fx->kind |= 2;
        /* the redundant scene condition is kept: its plain equivalent D_800C4C50 != 7 changes eight lines */
        if ((D_800C4C50 == 5) || (D_800C4C50 != 7)) {
            ang = (u32)((rand() & 0xF) + 0x10) << 6;
            h = rand() & 7;
            h += 0xD;
            h <<= 7;
            dy = (u32)(rsin(h) * 0x4B) >> 8;
            h = (u32)(rcos(h) * 0x4B) >> 8;
            fx->f24 = 0x32;
        } else {
            ang = (u32)(rand() & 0x1F) << 6;
            h = rand() & 7;
            h += 0xC;
            h <<= 7;
            dy = (u32)(rsin(h) * 0x19) >> 6;
            h = (u32)(rcos(h) * 0x19) >> 6;
            fx->f24 = 0x64;
        }
        t = (StgMove *)func_80036294(*(s8 *)&fx->f0C);
        fx->f1C = *(u16 *)&t->pos.x + (rcos(ang) * (s16)h >> 0xC);
        fx->f20 = *(u16 *)&t->pos.z + (rsin(ang) * (s16)h >> 0xC);
        fx->f1E = *(u16 *)&t->pos.y + dy;
        for (i = 0; i < 0xC; i++) {
            slot[i].a = rand() & 0x1F;
            slot[i].b = (rand() & 7) + 0xC;
        }
        if (fx->f0B & 1) {
            if (rand() & 1) {
                func_8001A008(0xA4, 0, 0);
            } else {
                func_8001A008(0xA5, 0, 0);
            }
        } else if (!(rand() & 0xF)) {
            func_8001A008(0xA4, 0, 0);
        }
    }
}

void func_80114060(StgFx *, s32, s32);

/* Adds rcos(0) * 0xA >> 0xC to the halfword f1C and rsin(0) * 0xA >> 0xC to f20, increments f0D and
 * f0F, adds 8 to f24, decrements f0E, and with n = (s8)f0E sets f18 = 0x2E000000 + n * 0xC0000 + n
 * * 0xC00 + n * 0xC and calls func_80114060(fx, f18, n * 0xC). When (s8)f0E is then 0, sets f08 =
 * 3 and clears the mask 0x02 of kind. */
void func_80113EC8(StgRec *rec) {
    StgFx *fx = (StgFx *)rec;
    s32 dy;
    s32 step;
    s32 life;
    s32 n;
    s32 m;
    s32 color;

    fx->f1C = (u16)fx->f1C + (rcos(0) * 0xA >> 0xC);
    dy = rsin(0) * 0xA >> 0xC;
    step = fx->f0D;
    step = step + 1;
    life = (u8)fx->f0F; /* the original loads f0F zero-extended (lbu), as func_80113FBC */
    life = life + 1;
    fx->f20 = (u16)fx->f20 + dy;
    fx->f0E = fx->f0E - 1;
    n = (s8)fx->f0E; /* the original sign-extends the counter (sll/sra 24) before scaling; without the cast it differs by 3 lines and the function shrinks from 244 to 240 bytes */
    m = n * 0xC;
    /* term order kept: other orders of the same sum put the constant on a different term or swap the shifts (2 to 17 differing lines) */
    color = 0x2E000000 + (n * 0xC0000) + (n * 0xC00) + m;
    fx->f18 = color;
    fx->f0D = step;
    fx->f0F = life;
    fx->f24 = (u16)fx->f24 + 8;
    func_80114060(fx, color, m);
    if ((s8)fx->f0E == 0) {
        fx->f08 = 3;
        fx->kind &= 0xFD;
    }
}

/* Adds rcos(0) * 0xA >> 0xC to the halfword f1C and rsin(0) * 0xA >> 0xC to f20, increments f0D and
 * decrements f0F (read as u8), calls func_80114060(fx, f0D, f0F) with the new values, and calls
 * func_80031988(fx) when f0F is then 0. */
void func_80113FBC(StgRec *rec) {
    StgFx *fx = (StgFx *)rec;
    s32 dy;
    s32 step;
    s32 life;

    fx->f1C = (u16)fx->f1C + (rcos(0) * 0xA >> 0xC);
    /* dy is evaluated here: inlining it moves the rsin call after the counter loads, changes 31 listing lines and grows the function from 164 to 188 bytes */
    dy = rsin(0) * 0xA >> 0xC;
    /* load and add kept as separate statements: folding either into one expression changes 4 lines of the schedule */
    step = fx->f0D;
    step = step + 1;
    life = (u8)fx->f0F; /* the original loads f0F zero-extended (lbu); without the cast it differs by 1 line */
    life = life - 1;
    fx->f20 = (u16)fx->f20 + dy;
    fx->f0D = step;
    fx->f0F = life;
    func_80114060(fx, step, life);
    if (fx->f0F == 0) {
        func_80031988((u8 *)fx);
    }
}


/* Emits 12 flat quads (one primitive each) around the effect's centre: the angle pairs of the table at +0x28 pick a point on a sphere of
 * radius 0x64 + 2 * f0D, the colour is f0F * 6 in all three bytes, and the texture word depends on the scene byte D_800C4C50 (7: +0x82, else +0x50).
 * FUNCTIONAL: 472 B against the 496 B of the original; the original holds a zero in a spare register (ORed into the two uv/clut words)
 * and spills the table pointer. The scene test is a switch (case 5 shares the default arm), as the asm compares 5, then 7. */
#ifdef NON_MATCHING
void func_80114060(StgFx *fx, s32 a1, s32 a2) {
    u8 *ang;
    u32 *packet;
    StgPos pos;
    u32 i;
    u32 c;
    s32 radius;
    s32 sy;
    s16 h;
    u32 a;
    u32 b;

    PS1_RESIDUE(pos.w); /* never written: the primitive copies the whole word */
    ang = (u8 *)fx + 0x28; /* PS1-layout: the 12 angle pairs of the record */
    c = (u8)(fx->f0F * 6);
    radius = (s8)fx->f0D * 2 + 0x64;
    i = 0;
    do {
        a = ang[(i & 0xFF) * 2 + 1] << 7;
        sy = rsin(a) * radius >> 12;
        h = rcos(a) * radius >> 12;
        b = ang[(i & 0xFF) * 2] << 7;
        pos.x = fx->f1C + (rcos(b) * h >> 12);
        pos.z = fx->f20 + (rsin(b) * h >> 12);
        pos.y = fx->f1E + sy;
        packet = func_8002D464();
        packet[1] = (c << 16) | (c << 8 | 0x2E000000) | c;
        packet[3] = 0x3D480040;
        packet[5] = 0x4E005F;
        packet[7] = 0x1F40;
        packet[9] = 0x1F5F;
        packet[2] = *(u32 *)&pos.x;     /* PS1-layout: x, y */
        packet[4] = *(u32 *)&pos.z;     /* PS1-layout: z, w */
        switch (D_800C4C50) {
        case 5:
        default:
            packet[6] = (s8)fx->f0D + 0x50;
            break;
        case 7:
            packet[6] = (s8)fx->f0D + 0x82;
            break;
        }
        i++;
        packet[8] = 0;
    } while ((i & 0xFF) < 0xC);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", func_80114060);
#endif

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];

/* A full-screen tile (TILE, 0x10 bytes) of grey level shade << 5, and the draw-mode word (DR_MODE) at +0x28, both linked
 * into the display buffer's ordering-table head (0x74) with addPrim. Argument: shade, the grey level in steps of 32
 * (grey = shade << 5, stored in all three colour bytes). Scratchpad word 0x70 is the primitive pointer: it is advanced by 0x28
 * for the two primitives. No return value. The caller's purpose is not read here, so the name stays func_. */
void func_80114250(u8 shade) {
    TILE *tile;
    DR_MODE *dm;
    StgDB *db;
    u8 *base;
    s32 grey;

    grey = shade << 5;
    tile = PS1_P(TILE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    setlen(tile, 3);
    tile->code = 0x60;
    tile->w = 0x140;
    tile->y0 = 0;
    tile->x0 = 0;
    tile->h = 0xF0;
    tile->b0 = tile->g0 = tile->r0 = grey; /* chained: setRGB0(tile, grey, grey, grey) is 12 differing lines */
    tile->code |= 2;
    base = PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    dm = (DR_MODE *)(base + 0x28); /* PS1-layout */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(dm);
    SetDrawMode(dm, 0, 0, 0x2F, 0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x28;
    db = PS1_P(StgDB, D_80098934[0]);
    addPrim(&db->ot, tile);
    addPrim(&db->ot, dm);
}

extern u32 D_8011C588[];

/* The animation record's per-frame step: its state table holds Stg_anim_start (0) and Stg_anim_update (1).
 * Runs the state handler of a stage record: calls the function that the table D_8011C588 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_anim_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011C588[obj->f08])(obj);
}

extern u32 D_8011C478[]; /* the animation script addresses */
extern u8 D_800AD168[]; /* main's image-word table */
s32 Stg_anim_advance(StgAnim *a);

/* Sets script and entry to D_8011C478[script_id] (byte +3), entry_ticks to the byte at +2 of that
 * entry, ticks_shown to 0 and cur_image to the address D_800AD168 + 2 * (byte +0 + (byte +1 << 8))
 * of the script's first entry. Calls func_800319F4(h) when Stg_anim_advance returns nonzero; always
 * sets f08 = 1. */
void Stg_anim_start(StgRec *h) {
    ((StgAnim *)h)->script = ((StgAnim *)h)->entry = D_8011C478[((StgAnim *)h)->script_id];
    ((StgAnim *)h)->entry_ticks = PS1_P(StgAnimCmd, ((StgAnim *)h)->entry)->dur;
    ((StgAnim *)h)->ticks_shown = 0;
    ((StgAnim *)h)->cur_image = PS1_A(D_800AD168) + (PS1_P(StgAnimCmd, ((StgAnim *)h)->script)->lo + ((u32)PS1_P(StgAnimCmd, ((StgAnim *)h)->script)->hi << 8)) * 2;
    if (Stg_anim_advance((StgAnim *)h) != 0) {
        func_800319F4((u8 *)h);
    }
    ((StgAnim *)h)->f08 = 1;
}

void Stg_anim_palette_step(StgAnim *);
/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * Increments f0D; when f0C < f0D (both signed), calls Stg_anim_advance and, when it returns nonzero,
 * func_800319F4. Always then calls Stg_anim_palette_step. */
void Stg_anim_update(StgRec *obj) {
    obj->f0D++;
    if (obj->f0C < obj->f0D) {
        if (Stg_anim_advance((StgAnim *)obj)) {
            func_800319F4((u8 *)obj);
        }
    }
    Stg_anim_palette_step((StgAnim *)obj);
}

extern u16 D_8011C4E4[];
extern u16 D_8011C4E6[];
extern u16 D_8011C4E8[];

/* Per-frame step of an animation slot (called by Stg_anim_update): the script number (byte +3) selects a row of three halfwords in D_8011C4E4: the index of the first
 * halfword of the slot's area in main's image-word table D_800AD168, the number of halfwords, and a blend flag. With the flag set every halfword of the image at the address
 * in +0x14 is blended toward the one at the address in +0x18: each 5-bit channel moves by ticks_shown of entry_ticks, and the result is stored with bit 15 set. With the flag clear
 * the halfwords at the address in +0x14 are copied into the area in blocks of 32 bytes (func_800176DC), only when the tick ticks_shown is 0. */
void Stg_anim_palette_step(StgAnim *a) {
    /* unused frame slot shared with the sibling Stg_anim_palette_step functions (st00 text_80118B1C.c and the others): the same 48 B frame,
     * ra saved at sp+40 and nothing else live in it, so the original frame is 0x10 bytes larger than the live locals need (kept for the match) */
    s32 pad[4];
    s32 base = D_8011C4E4[a->script_id * 3];
    s32 fade = D_8011C4E8[a->script_id * 3];
    s32 n = D_8011C4E6[a->script_id * 3];
    if (fade != 0) {
        s32 i;
        for (i = 0; i < n; i++) {
            s32 t = a->ticks_shown; /* read in the loop, as in the st00 sibling */
            s32 p = PS1_P(u16, a->prev_image)[i];
            s32 q = PS1_P(u16, a->cur_image)[i];
            s32 r = p & 0x1F;
            s32 g = (p & 0x3E0) >> 5;
            s32 bl = (p & 0x7C00) >> 10;
            s32 d = a->entry_ticks;
            r += (((q & 0x1F) - r) * t) / d;
            g += (((((q & 0x3E0) >> 5)) - g) * t) / d;
            bl += (((((q & 0x7C00) >> 10)) - bl) * t) / d;
            /* shifted as u32 (the interpolated channel can go negative, and a signed << of that is UB); the (s32) on the green term keeps the ~0x7FFF OR signed, as in st00 */
            *(u16 *)(D_800AD168 + (base + i) * 2) = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)bl << 10);
        }
        return;
    }
    if (a->ticks_shown == 0) {
        func_800176DC(PS1_P(u8, a->prev_image), D_800AD168 + base * 2, n / 16);
    }
}

/* Moves the animation record to its next command (called by Stg_anim_update); -1 when the list has ended.
 * Saves cur_image to prev_image and reads the signed control byte at +3 of the entry. When it is -1
 * and entry_ticks equals ticks_shown, returns -1 at once; when it is below -1, sets entry to script
 * + (ctl & 0x7F) * 4; when it is >= 0, advances entry by 4; when it is -1 with the ticks unequal,
 * entry is left as is. Then reloads from entry: entry_ticks = byte +2, ticks_shown = 0, cur_image =
 * D_800AD168 + 2 * (byte +0 + (byte +1 << 8)); returns 0. */
s32 Stg_anim_advance(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    return 0;
}

extern s8 Game_stage;
extern u32 D_8011C590[];
/* With base = 5 when Game_stage is not 2, else 0: five times (i = 0..4) calls Pool_take_classC0_object(); when
 * it returns non-NULL sets f2 = 6, kind = 1, f3 = i, f0D = 0, f0C = 0, f0F = 1 and f1C =
 * func_8003AC24(D_8011C590[i + base]), and copies the mask 0x20 of f06 from obj into the new
 * record's f06 only when obj's f06 has it. After the loop calls func_800319F4(obj). */
void func_8011475C(StgRec *obj) {
    StgFxNode *fx;
    s32 i;
    s32 base;
    u32 key;

    base = -(Game_stage != STAGE_OPENING_FLIGHT) & 5;
    for (i = 0; i < 5; i++) {
        fx = (StgFxNode *)Pool_take_classC0_object();
        if (fx != NULL) {
            fx->f2 = 6;
            fx->kind = 1;
            fx->f3 = i;
            fx->f0D = 0;
            fx->f0C = 0;
            fx->f0F = 1;
            key = D_8011C590[i + base];
            fx->f1C = func_8003AC24(key);
            if (obj->f06 & 0x20) {
                fx->f06 |= 0x20;
            }
        }
    }
    func_800319F4((u8 *)obj);
}

s32 *func_8002DC84(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
u8 *func_8002DD1C(u8 *arg0, u32 arg1, s32 arg2);
void func_8002DE04(s32 (*arg0)[2], s32 arg1, s32 *arg2);
/* Calls func_8002DC84(packet_info, f1C, 0, 4) and func_8002DD1C(uvs, packet_info[2], 0), increments the byte f0C
 * and with t = (f0C & 0x18) * 8 stores t + 6, t + 1, t + 0x3D and t + 0x3F into the bytes 0, 2, 4
 * and 6 of uvs, then calls func_8002DE04 on the address packet_info[2], 0 and uvs. */
void func_80114854(StgRec *obj) {
    u8 uvs[8];
    s32 packet_info[4];
    u8 timer;
    s32 u_offset;

    func_8002DC84(packet_info, obj->f1C, 0, 4);
    func_8002DD1C(uvs, packet_info[2], 0);
    timer = (u8)obj->f0C + 1;
    obj->f0C = timer;
    u_offset = (timer & 0x18) * 8;
    uvs[0] = u_offset + 6;
    uvs[2] = u_offset + 1;
    uvs[4] = u_offset + 0x3D;
    uvs[6] = u_offset + 0x3F;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)packet_info[2]), 0, (s32 *)uvs);
}

extern u8 D_8011C5B8[];
extern u8 D_8011C5B9[];

/* Calls func_8002DC84(packet_info, f1C, 0, 4) and func_8002DD1C(uvs, packet_info[2], 0), increments the byte
 * f0C; when (s8)f0C equals D_8011C5B9[f0D * 2], increments f0D, clears f0C and sets f0D = 0 if it
 * reached 0xE. With t = D_8011C5B8[f0D * 2] * 0x30 stores t + 1, t + 0x2E, t + 1 and t + 0x2E into
 * the bytes 0, 2, 4 and 6 of uvs, then calls func_8002DE04 on the address packet_info[2], 0 and uvs. */
void func_801148E0(StgRec *obj) {
    u8 uvs[8];
    s32 packet_info[4];
    u8 timer;
    s32 u_offset;

    func_8002DC84(packet_info, obj->f1C, 0, 4);
    func_8002DD1C(uvs, packet_info[2], 0);
    timer = (u8)obj->f0C + 1;
    obj->f0C = timer;
    if ((s8)timer == D_8011C5B9[obj->f0D * 2]) {
        obj->f0D = obj->f0D + 1;
        obj->f0C = 0;
        if (obj->f0D == 0xE) {
            obj->f0D = 0;
        }
    }
    u_offset = D_8011C5B8[obj->f0D * 2] * 0x30;
    uvs[0] = u_offset + 1;
    uvs[2] = u_offset + 0x2E;
    uvs[4] = u_offset + 1;
    uvs[6] = u_offset + 0x2E;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)packet_info[2]), 0, (s32 *)uvs);
}

extern u8 D_8011C5D5[];

/* Like func_801148E0 with the last argument of func_8002DC84 = 5, the compare against
 * D_8011C5D5[f0D * 2] and the f0D wrap at 5. With t = D_8011C5B8[f0D * 2] * 0x30 stores t + 0x2E, t
 * + 0x2E, t + 1 and t + 1 into the bytes 0, 2, 4 and 6 of uvs, then calls func_8002DE04 on the
 * address packet_info[2], 0 and uvs. */
void func_801149C0(StgRec *obj) {
    u8 uvs[8];
    s32 packet_info[4];
    u8 timer;
    s32 u_offset;

    func_8002DC84(packet_info, obj->f1C, 0, 5);
    func_8002DD1C(uvs, packet_info[2], 0);
    timer = (u8)obj->f0C + 1;
    obj->f0C = timer;
    if ((s8)timer == D_8011C5D5[obj->f0D * 2]) {
        obj->f0D = obj->f0D + 1;
        obj->f0C = 0;
        if (obj->f0D == 5) {
            obj->f0D = 0;
        }
    }
    u_offset = D_8011C5B8[obj->f0D * 2] * 0x30;
    uvs[0] = u_offset + 0x2E;
    uvs[2] = u_offset + 0x2E;
    uvs[4] = u_offset + 1;
    uvs[6] = u_offset + 1;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)packet_info[2]), 0, (s32 *)uvs);
}

extern u8 D_8011C5E1[];

/* Like func_801148E0 with the last argument of func_8002DC84 = 6, the compare against
 * D_8011C5E1[f0D * 2] and the f0D wrap at 9. With t = D_8011C5B8[f0D * 2] * 0x30 (kept in a byte)
 * stores t, t + 0x2F, t and t + 0x2F into the bytes 0, 2, 4 and 6 of uvs, then calls func_8002DE04
 * on the address packet_info[2], 0 and uvs. */
void func_80114AA0(StgRec *obj) {
    u8 uvs[8];
    s32 packet_info[4];
    u8 timer;
    /* NEEDED (formlint plain variants): local u_offset: u8 -> u32: 6 differing lines, size 224 ->
     * 220 B. local u_offset: u8 -> s32: 6 differing lines, size 224 -> 220 B.
     */
    u8 u_offset;

    func_8002DC84(packet_info, obj->f1C, 0, 6);
    func_8002DD1C(uvs, packet_info[2], 0);
    timer = (u8)obj->f0C + 1;
    obj->f0C = timer;
    if ((s8)timer == D_8011C5E1[obj->f0D * 2]) {
        obj->f0D = obj->f0D + 1;
        obj->f0C = 0;
        if (obj->f0D == 9) {
            obj->f0D = 0;
        }
    }
    u_offset = D_8011C5B8[obj->f0D * 2] * 0x30;
    uvs[0] = u_offset;
    uvs[2] = u_offset + 0x2F;
    uvs[4] = u_offset;
    uvs[6] = u_offset + 0x2F;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)packet_info[2]), 0, (s32 *)uvs);
}

extern u8 D_8011C5F4[24];  /* 12 pairs of bytes: a cell number 0..35 and a duration in frames */
extern u8 D_8011C5F5[23];  /* PS1-layout: the same table from its first duration (the symbol the original reads them through); the match needs this separate symbol */

/* Object handler: steps through the table of (cell, duration) pairs, then draws two rectangles of the 6-column cell grid (40 pixel pitch) selected by the current cell. */
void func_80114B80(StgRec *obj) {
    s32 packet_info[4];
    u8 uvs[8];
    u8 timer;
    /* NEEDED (formlint plain variants): local cell: u8 -> u32: 12 differing lines, size 432 -> 424
     * B. local cell: u8 -> s32: 16 differing lines, size 432 -> 424 B.
     */
    u8 cell;
    s32 x;
    s32 y;

    timer = (u8)obj->f0C + 1;
    obj->f0C = timer;
    if ((s8)timer == D_8011C5F5[obj->f0D * 2]) {
        obj->f0D = obj->f0D + 1;
        obj->f0C = 0;
        if (obj->f0D == 0xC) {
            obj->f0D = 0;
        }
    }
    cell = D_8011C5F4[obj->f0D * 2];
    x = cell % 6 * 0x28;
    y = cell / 6 * 0x28;
    func_8002DC84(packet_info, obj->f1C, 0, 7);
    func_8002DD1C(uvs, packet_info[2], 0);
    uvs[0] = x + 0x23;
    uvs[2] = x + 0x26;
    uvs[4] = x + 4;
    uvs[6] = x + 1;
    uvs[1] = y + 0x54;
    uvs[3] = y + 0x67;
    uvs[5] = y + 0x54;
    uvs[7] = y + 0x67;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)packet_info[2]), 0, (s32 *)uvs);
    func_8002DD1C(uvs, packet_info[2], 1);
    uvs[0] = x + 0x20;
    uvs[2] = x + 0x23;
    uvs[4] = x + 7;
    uvs[6] = x + 4;
    uvs[1] = y + 0x41;
    uvs[3] = y + 0x54;
    uvs[5] = y + 0x41;
    uvs[7] = y + 0x54;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)packet_info[2]), 1, (s32 *)uvs);
}

/* Empty handler; no state changes or calls. */
void func_80114D30(void) {}

void func_8011475C(StgRec *arg0);
extern u32 D_8011C60C[];

/* When the signed byte at +0x0F is 0, calls func_8011475C(h) and returns; otherwise calls the
 * handler D_8011C60C[f03] with h. */
void func_80114D38(ObjHdr *h) {
    if (*(s8 *)((u8 *)h + 0x0F) /* PS1-layout */ == 0) {
        func_8011475C((StgRec *)h);
        return;
    }
    PS1_FN(StgFn, D_8011C60C[((StgRec *)h)->f03])((StgRec *)h);
}

extern u32 D_8011C620[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C620 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80114D94(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011C620[obj->f08])(obj);
}

extern s32 D_800989FC;
extern u32 D_800C1C84[];
extern u32 D_8011C630[];

/* When f09 is 0: returns if D_800C4C48[0] is nonzero; otherwise clears the halfword at D_800C1C84,
 * ORs f06 with 0x20 and switches on the byte D_800989FC: 1, 2, 3 set f03 = 0, 1, 2; any other value
 * sets f08 = 3 and returns. Then sets f1C = 0, state = 0, f0B = 0 and increments f09. Whenever it
 * gets to the end (also when f09 was not 0) calls the handler D_8011C630[f03] with obj. */
void func_80114DD0(StgRec *obj) {
    if (obj->f09 == 0) {
        if (D_800C4C48[0] != 0) {
            return;
        }
        *(s16 *)D_800C1C84 = 0;
        obj->f06 = (u8) (obj->f06 | 0x20);
        switch (*(u8 *)&D_800989FC) {
        case 1:
            obj->f03 = 0;
            break;
        case 2:
            obj->f03 = 1;
            break;
        case 3:
            obj->f03 = 2;
            break;
        default:
            obj->f08 = 3;
            return;
        }
        obj->f1C = 0;
        obj->state = 0;
        obj->f0B = 0;
        obj->f09 = (u8) (obj->f09 + 1);
    }
    PS1_FN(StgFn, D_8011C630[obj->f03])(obj);
}

extern u32 D_8011C63C[];

/* Calls the handler D_8011C63C[f3] with the record. */
void func_80114EC4(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, D_8011C63C[fx->f3])(fx);
}

void func_8001B2F0(s16 arg0);
void Actor_action_flags_reset(u8 *);
extern s8 D_800C1B10;
extern s8 D_800C1B11;

/* Switch on f09. Case 0: calls Actor_action_flags_reset on the player, sets the player's f449 = 1 and its byte
 * +0x175 = 0, calls func_8001D854(0x10); when D_80098A58 has the mask 0x08000000 also calls
 * func_80053AA4(0) and Cd_enqueue_2(0, 1, 0); then func_80053A08(0, 0x10) and f09++. Case 1: when
 * D_80098A58 lacks the mask 0x08000000: calls func_8001A008(0x182, 0, 0) and func_8001B2F0(0x10),
 * sets the bytes D_800C1B10 = 0xA and D_800C1B11 = 0, f08 = 3, f09 = 0, state = 0, f0B = 0. */
void func_80114F00(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->f09) {
    case 0:
        Actor_action_flags_reset((u8 *)pl);
        pl->f449 = 1;
        *((u8 *)pl + 0x175) = 0; /* PS1-layout */
        func_8001D854(0x10);
        if (D_80098A58 & 0x08000000) {
            func_80053AA4(0);
            Cd_enqueue_2(0, 1, 0);
        }
        func_80053A08(0, 0x10);
        obj->f09 = obj->f09 + 1;
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001A008(0x182, 0, 0);
            func_8001B2F0(0x10);
            D_800C1B10 = 0xA;
            D_800C1B11 = 0;
            obj->f08 = 3;
            obj->f09 = 0;
            obj->state = 0;
            obj->f0B = 0;
        }
        return;
    }
}

/* Hands the record `rec` back to the 0x24-byte actor pool at D_800A2D08: one call of func_800319F4, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80115014(StgRec *rec) {
    func_800319F4((u8 *)rec);
}

s32 func_80042238(u8 *);
void Stg_spawn_linked_records(StgRec *);
extern u32 D_80122B48;
extern u16 D_800C0F96[];

/* Switch on state, acting on the player D_800B51B0. Case 0: calls Stg_spawn_linked_records(obj), sets the
 * player's pos, fix and rot to fixed values (pos.y -0x5C1, pos.z -0x100, rot.y 0x800, the rest 0
 * except fix.y 0xFA3F0000 and fix.z -0x1000000), ORs f00 with 3 and fBD with 0x40, copies pos, fix
 * and rot to pos2, fix2 and rot2, sets f76 = 1, f74 = 0, fC0 = D_80122B48 and state++. Case 1: when
 * func_80042238 on the player is nonzero, sets the player's kind = 3 and f09 = 0 and state++.
 * Case 2: the player's f09++ and state++. Case 3: sets D_800C0F96[0] = 0, the player's fBD to (fBD &
 * 0xBF) | 0x20, f08 = 1, f09 = 0, state = 0, f0B = 0. */
void func_80115034(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->state) {
    case 0:
        Stg_spawn_linked_records(obj);
        pl->pos.y = -0x5C1;
        pl->pos.z = -0x100;
        pl->fix.y = 0xFA3F0000;
        pl->fix.z = -0x1000000;
        pl->pos.x = 0;
        pl->fix.x = 0;
        pl->rot.z = 0;
        pl->rot.x = 0;
        pl->rot.y = 0x800;
        pl->f00 |= 3;
        pl->fBD |= 0x40;
        pl->pos2 = pl->pos;
        pl->fix2 = pl->fix;
        pl->rot2 = pl->rot;
        pl->f76 = 1;
        pl->f74 = 0;
        pl->fC0 = D_80122B48;
        obj->state += 1;
        break;
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            obj->state += 1;
        }
        break;
    case 2:
        pl->f09 += 1;
        obj->state += 1;
        break;
    case 3:
        D_800C0F96[0] = 0;
        pl->fBD = (pl->fBD & 0xBF) | 0x20;
        obj->f08 = 1;
        obj->f09 = 0;
        obj->state = 0;
        obj->f0B = 0;
        break;
    }
}

/* Puts the player at a fixed spot: calls Stg_spawn_linked_records, sets the player's pos, fixed pos and rot (rot.y 0x800) and bits 0-1 of f00, copies
 * them to pos2/fix2/rot2, sets f76 = 1, f74 = 0 and fC0 = D_80122B48. Resets the record to f08 = 1 with f09, state and f0B cleared.
 * Keeps func_: no C caller (reached through data) and its twin func_801153D0 shares the body, so which entry it serves is unknown. */
void func_80115274(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    Stg_spawn_linked_records(rec);
    pl->pos.x = 0;
    pl->pos.y = -0x5C1;
    pl->pos.z = -0x100;
    pl->fix.x = 0;
    pl->fix.y = 0xFA3F0000;
    pl->fix.z = -0x1000000;
    pl->rot.x = pl->rot.z = 0;
    pl->rot.y = 0x800;
    pl->f00 |= 3;
    pl->pos2 = pl->pos;
    pl->fix2 = pl->fix;
    pl->rot2 = pl->rot;
    pl->f76 = 1;
    pl->f74 = 0;
    pl->fC0 = D_80122B48;
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
}

/* Puts the player at a fixed spot: calls Stg_spawn_linked_records, sets the player's pos, fixed pos and rot (rot.y 0x800) and bits 0-1 of f00, copies
 * them to pos2/fix2/rot2, sets f76 = 1, f74 = 0 and fC0 = D_80122B48. Resets the record to f08 = 1 with f09, state and f0B cleared.
 * Keeps func_ for the same reason as its twin func_80115274. */
void func_801153D0(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    Stg_spawn_linked_records(rec);
    pl->pos.x = 0;
    pl->pos.y = -0x5C1;
    pl->pos.z = -0x100;
    pl->fix.x = 0;
    pl->fix.y = 0xFA3F0000;
    pl->fix.z = -0x1000000;
    pl->rot.x = pl->rot.z = 0;
    pl->rot.y = 0x800;
    pl->f00 |= 3;
    pl->pos2 = pl->pos;
    pl->fix2 = pl->fix;
    pl->rot2 = pl->rot;
    pl->f76 = 1;
    pl->f74 = 0;
    pl->fC0 = D_80122B48;
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
}
