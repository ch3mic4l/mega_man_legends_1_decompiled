#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "nearobj.h"
#include "scene.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "psyq/libc.h"

void func_80051BAC(u8 *rec);
extern u32 D_800D9014[];

/* Calls the handler at D_800D9014[f08] with the record, then func_80051BAC(rec). */
void func_800D8804(StgRec *arg0) {
    PS1_FN(StgFn, D_800D9014[arg0->f08])(arg0);
    func_80051BAC((u8 *)arg0);
}

s32 func_8001A050(s32 id, StgPos *pos);
void func_8002F9C4(u8 *, u8 *);
extern u8 D_800D9008[];
void func_800D8F08(StgRec *rec, s32 mode);
void Stg_near_obj_register(StgRec *obj);

typedef struct { s32 a, b, c, d; } Shl02P16; /* four words copied as one unit */
PS1_LAYOUT(Shl02P16, 16);

/* Spawn set-up of a record: rotation from f66 (f03 bit 6 set) or func_80039B80 (after Nearobj_mask_clear), y angle f64 & 0xFFF, plus rand
 * jitter whose range depends on f03 bit 6 and the byte PL_WORK+0x508. Builds the matrix at +0x8C and turns (0, 0, -0x1000) into the
 * velocity words f44/f46/f48 (scale chosen by f03 bit 6 and the byte PL_WORK+0x507). Sets pos from the high halfwords of the words at
 * +0x1C, stores 0x02808080 in fB4, sets f0B from func_80037634, advances f08, calls func_800D8F08(r, 0), registers the record with the
 * near-object list and plays sound 0x120 at pos. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a store order (the table address last) that only fixes the register allocation (D10); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 423a9d9c3 is the equivalence proof (no functest). */
void func_800D8854(StgRec *r) {
    SVECTOR rot;
    VECTOR vec;
    MATRIX *mtx;
    s32 x;
    s32 y;
    s32 z;

    /* matching form: this store order (the table address last) fixes the register allocation of the first lines */
    r->f00 |= 6;
    r->f06 |= 0x20;
    r->fC4 = 0;
    *(s32 *)((u8 *)r + 0xC8) = 0; /* PS1-layout */
    r->f78 = PS1_A(D_800D9008);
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
        switch (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x508) /* PS1-layout */) {
        case 0:
            rot.vx += ((rand() & 3) - 2) * 2;
            rot.vy += ((rand() & 3) - 2) * 2;
            break;
        case 1:
            rot.vx += ((rand() & 7) - 4) * 2;
            rot.vy += ((rand() & 7) - 4) * 2;
            break;
        case 2: /* kept apart from default: the range check of the jump table needs the case */
        default:
            rot.vx += ((rand() & 0xF) - 8) * 2;
            rot.vy += ((rand() & 0xF) - 8) * 2;
            break;
        }
    }
    mtx = (MATRIX *)((u8 *)r + 0x8C); /* PS1-layout */
    RotMatrixYXZ(&rot, mtx);
    /* matching form: the scale vector is stored y, z, x; the natural x, y, z order gives 3 differing lines */
    vec.vy = 0x1000;
    vec.vz = 0x1000;
    vec.vx = 0x1000;
    ScaleMatrix(mtx, &vec);
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = -0x1000;
    ApplyMatrix(mtx, &rot, &vec);
    if (!(r->f03 & 0x40) && *(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x507) /* PS1-layout */ >= 3) {
        r->f44 = (u32)(vec.vx * 0xF) >> 1;
        r->f46 = (u32)(vec.vy * 0xF) >> 1;
        r->f48 = (u32)(vec.vz * 0xF) >> 1;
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
    *(Shl02P16 *)((u8 *)r + 0x34) = *(Shl02P16 *)((u8 *)r + 0x1C); /* PS1-layout: the four words 0x1C..0x28 saved at 0x34..0x40 */
    *(StgPos *)((u8 *)r + 0x2C) = r->pos; /* PS1-layout: the copy of the position at +0x2C */
    r->fB4 = 0x02808080;
    func_8002F9C4((u8 *)r, NULL);
    r->f0B = func_80037634(D_800B51B0, 2);
    r->f08++;
    func_800D8F08(r, 0);
    Stg_near_obj_register(r);
    func_8001A050(0x120, &r->pos);
}
#else
INCLUDE_ASM("asm/us/ovl/shl_02/nonmatchings/text", func_800D8854);
#endif

void func_800318D8(u8 *arg0);
/* When func_80037694(r, 0) is nonzero or the halfword f7C is nonzero: func_800318D8(r) if f03 &
 * 0x40 else func_80031930(r), then func_800D8F08(r, 1) and return. Otherwise saves f1C, f20,
 * f24, f28 and pos into the words at +0x34, +0x38, +0x3C, +0x40 and the copy at +0x2C; if the
 * byte f0B (post-decremented) was nonzero, adds f44/f46/f48 << 8 to f1C/f20/f24, stores their
 * high halfwords into pos and the copies at +0xAC, fAE, fB0, and calls Stg_near_obj_register(r);
 * if f0B was 0, calls func_800318D8 (f03 & 0x40) or func_80031930 and returns. */
void func_800D8C4C(StgRec *r) {
    u16 x;
    u16 y;
    u16 z;

    if ((func_80037694((u8 *)r, 0) != 0) || (r->f7C != 0)) {
        if (r->f03 & 0x40) {
            func_800318D8((u8 *)r);
        } else {
            func_80031930((u8 *)r);
        }
        func_800D8F08(r, 1);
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

u8 *func_80031618(void);
/* Spawns the effect record kind 1 / 0x85 for a shot (mode 0 from its set-up, 1 from its step): the position (+0x14) goes to +0x1C of the new record and the
 * velocity (+0x44, +0x46, +0x48) to +0x30. The shot kinds 0x40..0x42 (byte +3) give the new record's byte +3 as mode + 0x10, the others mode; its word +0x40 is
 * the shot's yaw (+0x64) turned a quarter turn (+0x400 for 0x40 and the others, -0x400 for 0x41; & 0xFFF), or 0xFFFF for the kind 0x42 (st05's Stg_shot_fx_spawn). */
void func_800D8F08(StgRec *rec, s32 mode) {
    StgFx *fx;
    s32 kind;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0x85;
        fx->f1C = rec->pos.x;
        fx->f1E = rec->pos.y;
        fx->f20 = rec->pos.z;
        *(u16 *)((u8 *)fx + 0x30) = rec->f44; /* PS1-layout: halfwords at +0x30, +0x32, +0x34 */
        *(u16 *)((u8 *)fx + 0x32) = rec->f46; /* PS1-layout */
        *(u16 *)((u8 *)fx + 0x34) = rec->f48; /* PS1-layout */
        /* matching form: the yaw and the byte +3 are stored in every arm of the chain (a switch on f03, or one default store overwritten by the kinds
         * 0x41/0x42 with a single f03 >= 0x40 && f03 <= 0x42 test for the +0x10, changes the size: 280 B / 248 B against 256). The yaw rec->f64 is
         * read again in each arm: caching it in a local changes 36 lines and grows the function from 256 to 264 bytes. */
        kind = rec->f03;
        if (kind == 0x40) {
            /* matching form: rec->f64 is read again in each arm; a local cached before the chain changes 36 lines and grows the function from 256 to 264 bytes */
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
