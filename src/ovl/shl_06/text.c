#include "common.h"
#include "ps1ptr.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "nearobj.h"
#include "stgqueue.h"
#include "psyq/libc.h"

void func_80051BAC(u8 *rec);
extern u32 D_800D90CC[];

/* Calls the handler whose address is D_800D90CC[f08] with the record, then func_80051BAC(rec). */
void func_800D8804(StgHdlRec *arg0) {
    PS1_FN(StgHdlFn, D_800D90CC[arg0->f08])(arg0);
    func_80051BAC((u8 *)arg0);
}

/* The effect record func_800D8DD8 copies (PS1-layout: offsets in the comments; StgPos and StgPos32 as the stage records have them). */
typedef struct {
    u8 f00;         /* 0x00 */
    u8 pad1;
    u8 f02;         /* 0x02 */
    u8 pad3[0x9];
    u8 f0C;         /* 0x0C */
    u8 pad0D[0x7];
    StgPos pos;     /* 0x14 */
    StgPos32 fix;   /* 0x1C */
    u8 pad2C[0x38];
    u16 f64;        /* 0x64 */
} Shl06Rec;

void func_800D8DD8(Shl06Rec *arg0, Shl06Rec *arg1);
void func_800D8E44(StgRec *r, s32 ang, s32 spread);

/* The spawn of the shot: clears its near-object mask, aims the record at the player's heading, then spawns two to six copies with a
 * random spread (two more per level of D_800B56D8, up to 2), each a copy of this record with its own aim, and queues the fire sound. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with unused locals that shape the frame (D5) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_800D8854(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    s32 pad[2]; /* matching: unused frame local, the original's aim sits 8 bytes above the argument area */
    s16 ang[0x1C]; /* matching: the aim is kept in a stack array (an s32 scalar local in place of the array changes 56 lines, grows the function from 536 to 540 bytes and shrinks the frame from 0x60 to 0x30; an s16 scalar also gives the 0x30 frame) */
    u8 *n;

    Nearobj_mask_clear(r->f0D);
    ang[0] = func_80039B80();
    func_800D8E44(r, ang[0], r->f64);
    /* matching: in every spawn the offset is added to the aim before the random part; the grouping aim + (rand + offset) folds the offset into the aim and reorders the argument setup (23 differing lines) */
    n = func_80031598();
    if (n != NULL) {
        func_800D8DD8((Shl06Rec *)r, (Shl06Rec *)n);
        func_800D8E44((StgRec *)n, ang[0], (r->f64 + 0x80) + (rand() & 0x1F));
    }
    n = func_80031598();
    if (n != NULL) {
        func_800D8DD8((Shl06Rec *)r, (Shl06Rec *)n);
        func_800D8E44((StgRec *)n, ang[0], (r->f64 - 0x80) + (rand() & 0x1F));
    }
    if (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x528) > 0) { /* PS1-layout: the player's signed level byte +0x528 */
        n = func_80031598();
        if (n != NULL) {
            func_800D8DD8((Shl06Rec *)r, (Shl06Rec *)n);
            func_800D8E44((StgRec *)n, ang[0], (r->f64 + 0x100) + (rand() & 0x1F));
        }
        n = func_80031598();
        if (n != NULL) {
            func_800D8DD8((Shl06Rec *)r, (Shl06Rec *)n);
            func_800D8E44((StgRec *)n, ang[0], (r->f64 - 0x100) + (rand() & 0x1F));
        }
        if (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x528) >= 2) { /* PS1-layout */
            n = func_80031598();
            if (n != NULL) {
                func_800D8DD8((Shl06Rec *)r, (Shl06Rec *)n);
                func_800D8E44((StgRec *)n, ang[0], (r->f64 + 0x180) + (rand() & 0x1F));
            }
            n = func_80031598();
            if (n != NULL) {
                func_800D8DD8((Shl06Rec *)r, (Shl06Rec *)n);
                func_800D8E44((StgRec *)n, ang[0], (r->f64 - 0x180) + (rand() & 0x1F));
            }
        }
    }
    func_8001A050(0x12A, &r->pos);
}
#else
INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", func_800D8854);
#endif

/* The pulse table of the projectile's glow: six rows of two words whose low bytes go to +0x96/+0x97 of the record (D_800D90A0 is the
 * second column of the same table: both arrays cover the six rows the index r->f09 < 6 selects). */
extern s32 D_800D909C[12];
extern s32 D_800D90A0[11];
void func_800D8C2C(StgRec *arg0);
void func_800D8D28(StgRec *obj);

/* The flight step of the shot: on a hit or when its +0x7C counter is set it spawns the burst and frees itself; otherwise it keeps the
 * previous position, applies the acceleration, ages out after 0x5A steps, moves by the velocity, copies the new position to the +0x90
 * block, emits its near-object entry and cycles the glow colour through the six-row table. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a byte pointer reaching into a field (devicelint D8; the record has no field for the byte, the typed form is not available); kept as the PC body. Its byte identity at commit 19093f9e0 is the equivalence proof (no functest). */
void func_800D8A6C(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    StgMove *m = (StgMove *)r;
    StgPos *p90 = (StgPos *)((u8 *)r + 0x90); /* PS1-layout */
    s32 x;
    s32 y;
    s32 z;
    s32 pad[8]; /* matching: unused frame local, the original's frame is 0x38 bytes (0x18 without it) */

    if ((func_80037694((u8 *)r, 0x20) != 0) || (r->f7C != 0)) {
        func_800D8C2C(r);
        func_80031930((u8 *)r);
        return;
    }
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    r->f7C = 0;
    r->f44 += r->f4C;
    r->f46 += r->f4E;
    r->f48 += r->f50;
    if (r->f0B++ >= 0x5A) {
        func_80031930((u8 *)r);
        return;
    }
    r->f1C += (u32)(s32)r->f44 << 8;
    r->f20 += (u32)(s32)r->f46 << 8;
    r->f24 += (u32)(s32)r->f48 << 8;
    x = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
    y = *(u16 *)((u8 *)r + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)r + 0x26); /* PS1-layout */
    r->f8C = 0x2C808080;
    r->pos.x = x;
    p90->x = x;
    r->pos.y = y;
    p90->y = y;
    r->pos.z = z;
    p90->z = z;
    func_800D8D28(r);
    r->f09++;
    if (r->f09 >= 6) {
        r->f09 = 0;
    }
    /* matching: the two bytes of p90->w are stored one at a time through its address (a word cached in a local changes 21 listing lines and grows the function from 448 to 464 bytes) */
    ((u8 *)&p90->w)[0] = D_800D909C[r->f09 * 2]; /* PS1-layout */
    ((u8 *)&p90->w)[1] = D_800D90A0[r->f09 * 2]; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", func_800D8A6C);
#endif

extern s8 D_800B56D4;

/* If func_80031618() returns a record fx: kind = 5, f2 = 0x80, f3 = 2, f0D = D_800B56D4 capped at
 * 2 (a value >= 3 becomes 2), f0E = 1, f38 = the position of arg0. */
void func_800D8C2C(StgRec *arg0) {
    StgFx *fx;
    s32 var_v1;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        var_v1 = D_800B56D4;
        if (var_v1 >= 3) {
            var_v1 = 2;
        }
        fx->f0D = var_v1;
        fx->f0E = 1;
        fx->f38 = arg0->pos;
    }
}

void func_800D8CB8(StgRec *r, MATRIX *m) {}

/* The copy of shl_03's func_800D8CF4 (identical code): spawns an effect record when the allocator has a free one. */
void func_800D8CC0(ShlSrc *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0x83;
        fx->f3 = 1;
        fx->f1C = arg0->h14;
        fx->f1E = arg0->h16;
        fx->f20 = arg0->h18;
    }
}

/* t = func_800375D4(D_800B51B0, 6). Calls func_8003430C(rec + 0x14, 0x20, rec + 0x2C, 0x20,
 * 0x200, flag, f01, rec + 0xC4, t | 0x88000000, 0, 0x80), where flag is 0x6000 if the signed byte
 * f0C is nonzero, else 0x4000. */
void func_800D8D28(StgRec *obj) {
    s32 t = func_800375D4(D_800B51B0, 6);

    if (obj->f0C != 0) { /* matching: the large func_8003430C call is written in both arms (one call with a local `s32 flag`, assigned `obj->f0C != 0 ? 0x6000 : 0x4000` just before it, changes 21 listing lines and shrinks the function from 176 to 148 bytes) */
        func_8003430C((u8 *)obj + 0x14 /* PS1-layout */, 0x20, (u8 *)obj + 0x2C /* PS1-layout */, 0x20, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, t | 0x88000000, 0, 0x80);
    } else {
        func_8003430C((u8 *)obj + 0x14 /* PS1-layout */, 0x20, (u8 *)obj + 0x2C /* PS1-layout */, 0x20, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, t | 0x88000000, 0, 0x80);
    }
}

/* Copies from arg0 to arg1: f02, f0C, pos, fix and f64; also sets arg1 f00 = 1. */
void func_800D8DD8(Shl06Rec *arg0, Shl06Rec *arg1) {
    arg1->f00 = 1;
    arg1->f02 = arg0->f02;
    arg1->f0C = arg0->f0C;
    arg1->pos = arg0->pos;
    arg1->fix = arg0->fix;
    arg1->f64 = arg0->f64;
}

extern s32 D_800D9090[3]; /* the 12 bytes before D_800D909C */

/* Throws the record off: its heading is ang minus a random 0x10..0x1F, tilted by spread (& 0xFFF); the unit vector -0x1000 on z, turned by it, is scaled
 * by the player's value (func_80037634, slot 6) plus a random 0..0x1F into the speeds f44/f46/f48 (>> 4) and copied to 0xA4. The position and the display
 * position at 0x90 are refreshed from the high halves of the fixed-point position at 0x1C; the fixed-point words and the position copy are then copied
 * whole (fix2 = fix keeps the fractional halves, pos2 = pos); the size bytes at 0x96/0x97 come from the first bytes of D_800D909C/D_800D90A0, 0x18 is
 * stored at 0x98, and the record goes on to func_800D8CB8 and func_800D8D28 (state 0 or not selects the pos word 0x4208 or 0x6208). */
void func_800D8E44(StgRec *r, s32 ang, s32 spread) {
    SVECTOR vel;
    SVECTOR rot;
    VECTOR out;
    MATRIX mat;
    s32 speed;
    s32 k;
    StgMove *m = (StgMove *)r;
    StgPosUV *p90 = (StgPosUV *)((u8 *)r + 0x90); /* PS1-layout */
    s32 x;
    s32 y;
    s32 z;

    r->f78 = PS1_A(D_800D9090);
    r->fC4 = 0;
    *(s32 *)((u8 *)r + 0xC8) = 0; /* PS1-layout */
    r->f00 |= 2;
    r->f06 |= 0x20;
    k = (rand() & 0xF) + 0x10; /* matching: a local for the offset (written inline, cc1 folds the 0x10 into the angle: 8 lines differ) */
    rot.vx = ang - k;
    rot.vy = spread & 0xFFF;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &mat);
    vel.vx = 0;
    vel.vy = 0;
    vel.vz = -0x1000;
    ApplyMatrix(&mat, &vel, &out);
    vel.vx = out.vx;
    vel.vy = out.vy;
    vel.vz = out.vz;
    PS1_RESIDUE(vel.pad); /* the copy to +0xA4 below takes all 8 bytes */
    speed = func_80037634((u8 *)D_800B51B0, 6);
    speed += rand() & 0x1F;
    r->f44 = (u32)(vel.vx * speed) >> 4;
    r->f46 = (u32)(vel.vy * speed) >> 4;
    r->f48 = (u32)(vel.vz * speed) >> 4;
    *(StgPos *)((u8 *)r + 0xA4) = *(StgPos *)&vel; /* PS1-layout */
    x = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
    y = *(u16 *)((u8 *)r + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)r + 0x26); /* PS1-layout */
    r->f4C = 0;
    r->f4E = 0x200;
    r->f50 = 0;
    r->f88 = 0x3D48000E;
    r->f8C = 0x2C808080;
    r->pos.x = x;
    p90->x = x;
    r->pos.y = y;
    p90->y = y;
    r->pos.z = z;
    p90->z = z;
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    /* the size bytes of the display position, then the halfword at 0x98 and the state byte */
    p90->u = D_800D909C[0];
    p90->v = D_800D90A0[0];
    *(u16 *)((u8 *)r + 0x98) = 0x18; /* PS1-layout */
    r->f0B = 0;
    func_800D8CB8(r, &mat);
    r->f09 = 0;
    r->f08++;
    /* matching: the stores are written in both arms (one shared store of a local `w` hoists the 0x4208 load above the branch and bases the stores on a0) */
    if (r->state != 0) {
        r->pos.w = 0x6208;
        m->pos2.w = 0x6208;
    } else {
        r->pos.w = 0x4208;
        m->pos2.w = 0x4208;
    }
    func_800D8D28(r);
}
