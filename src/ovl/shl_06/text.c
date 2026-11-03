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
void func_800D8804(StgHdlRec *rec) {
    PS1_FN(StgHdlFn, D_800D90CC[rec->f08])(rec);
    func_80051BAC((u8 *)rec);
}

/* The effect record func_800D8DD8 copies (PS1-layout: offsets in the comments; StgPos and StgPos32 as the stage records have them). */
typedef struct Shl06Rec {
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
PS1_LAYOUT(Shl06Rec, 0x68);

void func_800D8DD8(Shl06Rec *src, Shl06Rec *dst);
void func_800D8E44(StgRec *r, s32 ang, s32 spread);

/* Aims the shot, then allocates two to six copies with random spread.
 * The player level enables each extra pair; failed allocations consume
 * no random draw. Queues the firing sound after all launch attempts. */
#ifdef NON_MATCHING
/* FUNCTIONAL: scalar aim and sequenced random draws change the PS1 schedule. */
void func_800D8854(StgHdlRec *header) {
    StgRec *shot = (StgRec *)header;
    s16 aim;
    s32 spread;
    u8 *child;

    Nearobj_mask_clear(shot->f0D);
    aim = func_80039B80();
    func_800D8E44(shot, aim, shot->f64);
    child = func_80031598();
    if (child != NULL) {
        func_800D8DD8((Shl06Rec *)shot, (Shl06Rec *)child);
        spread = (rand() & 0x1F) + 0x80;
        func_800D8E44((StgRec *)child, aim, shot->f64 + spread);
    }
    child = func_80031598();
    if (child != NULL) {
        func_800D8DD8((Shl06Rec *)shot, (Shl06Rec *)child);
        spread = (rand() & 0x1F) - 0x80;
        func_800D8E44((StgRec *)child, aim, shot->f64 + spread);
    }
    if (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x528) > 0) { /* PS1-layout: the player's signed level byte +0x528 */
        child = func_80031598();
        if (child != NULL) {
            func_800D8DD8((Shl06Rec *)shot, (Shl06Rec *)child);
            spread = (rand() & 0x1F) + 0x100;
            func_800D8E44((StgRec *)child, aim, shot->f64 + spread);
        }
        child = func_80031598();
        if (child != NULL) {
            func_800D8DD8((Shl06Rec *)shot, (Shl06Rec *)child);
            spread = (rand() & 0x1F) - 0x100;
            func_800D8E44((StgRec *)child, aim, shot->f64 + spread);
        }
        if (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x528) >= 2) { /* PS1-layout */
            child = func_80031598();
            if (child != NULL) {
                func_800D8DD8((Shl06Rec *)shot, (Shl06Rec *)child);
                spread = (rand() & 0x1F) + 0x180;
                func_800D8E44((StgRec *)child, aim, shot->f64 + spread);
            }
            child = func_80031598();
            if (child != NULL) {
                func_800D8DD8((Shl06Rec *)shot, (Shl06Rec *)child);
                spread = (rand() & 0x1F) - 0x180;
                func_800D8E44((StgRec *)child, aim, shot->f64 + spread);
            }
        }
    }
    func_8001A050(0x12A, &shot->pos);
}
#else
INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", func_800D8854);
#endif

/* Six {u, v} pairs, the size bytes of the shot's display position at 0x90 (one pair per value of f09, which cycles 0..5). */
typedef struct {
    s32 u;
    s32 v;
} Shl06ShotSize;
PS1_LAYOUT(Shl06ShotSize, 0x08);
extern Shl06ShotSize D_800D909C[6];
void func_800D8C2C(StgRec *rec);
void func_800D8D28(StgRec *obj);

/* Updates shot motion and history, then cycles its six glow colours.
 * Contact spawns a burst and frees the shot; reaching its lifetime limit
 * also frees it. Live shots update their collision entry after moving. */
void Shl06_update_shot(StgHdlRec *header) {
    /* Unused slot sp+0x10..0x2F shared with the original shot-update
     * sibling shl_03:Shl03_update_shot (saved registers start at sp+0x30). */
    s32 shared_frame_slot[8];
    StgRec *shot = (StgRec *)header;
    u32 x, y, z;

    if (func_80037694((u8 *)shot, 0x20) != 0 || shot->f7C != 0) {
        func_800D8C2C(shot);
        func_80031930((u8 *)shot);
        return;
    }
    ((StgMove *)shot)->fix2 = ((StgMove *)shot)->fix;
    ((StgMove *)shot)->pos2 = ((StgMove *)shot)->pos;
    shot->f7C = 0;
    shot->f44 = (u16)shot->f44 + (u16)shot->f4C;
    shot->f46 = (u16)shot->f46 + (u16)shot->f4E;
    shot->f48 = (u16)shot->f48 + (u16)shot->f50;
    if (shot->f0B++ >= 0x5A) {
        func_80031930((u8 *)shot);
        return;
    }
    /* NEEDED: caching the f1C reread changes 21 lines (448 B baseline). */
    shot->f1C = (u32)shot->f1C + ((u32)(s32)shot->f44 << 8);
    shot->f20 += (u32)(s32)shot->f46 << 8;
    shot->f24 += (u32)(s32)shot->f48 << 8;
    shot->f8C = 0x2C808080;
    x = (u32)shot->f1C >> 16;
    y = shot->f20 >> 16;
    z = shot->f24 >> 16;
    shot->pos.x = x;
    ((StgPosUV *)((u8 *)shot + 0x90))->x = x; /* PS1-layout */
    shot->pos.y = y;
    ((StgPosUV *)((u8 *)shot + 0x90))->y = y; /* PS1-layout */
    shot->pos.z = z;
    ((StgPosUV *)((u8 *)shot + 0x90))->z = z; /* PS1-layout */
    func_800D8D28(shot);
    shot->f09++;
    if (shot->f09 >= 6) {
        shot->f09 = 0;
    }
    ((u8 *)shot)[0x96] = D_800D909C[shot->f09].u; /* PS1-layout */
    ((u8 *)shot)[0x97] = D_800D909C[shot->f09].v; /* PS1-layout */
}

extern s8 D_800B56D4;

/* If func_80031618() returns a record fx: kind = 5, f2 = 0x80, f3 = 2, f0D = D_800B56D4 capped at
 * 2 (a value >= 3 becomes 2), f0E = 1, f38 = the position of rec. */
void func_800D8C2C(StgRec *rec) {
    StgFx *fx;
    s32 capped;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        capped = D_800B56D4;
        if (capped >= 3) {
            capped = 2;
        }
        fx->f0D = capped;
        fx->f0E = 1;
        fx->f38 = rec->pos;
    }
}

/* Empty: the body does nothing. */
void func_800D8CB8(StgRec *r, MATRIX *m) {}

/* The copy of shl_03's func_800D8CF4 (identical code): spawns an effect record when the allocator has a free one. */
void func_800D8CC0(ShlSrc *src) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0x83;
        fx->f3 = 1;
        fx->f1C = src->h14;
        fx->f1E = src->h16;
        fx->f20 = src->h18;
    }
}

/* player_val = func_800375D4(D_800B51B0, 6). Calls func_8003430C(rec + 0x14, 0x20, rec + 0x2C, 0x20,
 * 0x200, flag, f01, rec + 0xC4, player_val | 0x88000000, 0, 0x80), where flag is 0x6000 if the signed byte
 * f0C is nonzero, else 0x4000. */
void func_800D8D28(StgRec *obj) {
    s32 player_val = func_800375D4(D_800B51B0, 6);

    if (obj->f0C != 0) { /* matching: the large func_8003430C call is written in both arms (one call with a local `s32 flag`, assigned `obj->f0C != 0 ? 0x6000 : 0x4000` just before it, changes 21 listing lines and shrinks the function from 176 to 148 bytes) */
        func_8003430C((u8 *)obj + 0x14 /* PS1-layout */, 0x20, (u8 *)obj + 0x2C /* PS1-layout */, 0x20, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, player_val | 0x88000000, 0, 0x80);
    } else {
        func_8003430C((u8 *)obj + 0x14 /* PS1-layout */, 0x20, (u8 *)obj + 0x2C /* PS1-layout */, 0x20, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, player_val | 0x88000000, 0, 0x80);
    }
}

/* Copies from src to dst: f02, f0C, pos, fix and f64; also sets dst f00 = 1. */
void func_800D8DD8(Shl06Rec *src, Shl06Rec *dst) {
    dst->f00 = 1;
    dst->f02 = src->f02;
    dst->f0C = src->f0C;
    dst->pos = src->pos;
    dst->fix = src->fix;
    dst->f64 = src->f64;
}

extern s32 D_800D9090[3]; /* the 12 bytes before D_800D909C */

/* Throws the record off: its heading is ang minus a random 0x10..0x1F, tilted by spread (& 0xFFF); the unit vector -0x1000 on z, turned by it, is scaled
 * by the player's value (func_80037634, slot 6) plus a random 0..0x1F into the speeds f44/f46/f48 (>> 4) and copied to 0xA4. The position and the display
 * position at 0x90 are refreshed from the high halves of the fixed-point position at 0x1C; the fixed-point words and the position copy are then copied
 * whole (fix2 = fix keeps the fractional halves, pos2 = pos); the size bytes at 0x96/0x97 come from the first pair of D_800D909C (u, v), 0x18 is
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
    p90->u = D_800D909C[0].u;
    p90->v = D_800D909C[0].v;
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
