#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include "actorhelpers.h"

extern u16 D_800B52CC;
extern u16 D_800B52EC;
s32 func_8004324C(s8 *arg0);

extern u32 D_800D90EC[];

/* Runs the state handler of a stage record: calls the function that the table D_800D90EC holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_800D8804(StgRec *obj) {
    PS1_FN(StgFn, D_800D90EC[obj->f08])(obj);
}

void func_8002F9C4(u8 *, u8 *);
s32 func_8001A050(s32 arg0, StgPos *arg1);
void func_800D8D74(StgRec *);
extern s32 D_800D908C[];
extern u8 D_800D9080[];

/* Init handler (f08 == 0): registers the record, aims it along the player's facing scaled by D_800D908C[f0F], and seeds its position from
 * the player's sound position f3C8 one step ahead, then steps to the next state. */
void func_800D8840(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    MATRIX *mtx;
    SVECTOR ang;
    StgPos tmp;
    VECTOR scl;
    s32 hx;
    s32 hy;
    s32 hz;

    arg0->f78 = PS1_A(D_800D9080);
    arg0->f00 |= 6;
    arg0->f06 |= 0x20;
    *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout */
    arg0->fC0 = 0;
    arg0->fC4 = 0;
    *(u32 *)((u8 *)arg0 + 0xC8) = 0; /* PS1-layout */
    Nearobj_mask_clear(arg0->f0D);
    arg0->f0F = *((u8 *)pl + 0x558); /* PS1-layout */
    mtx = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    ang.vx = func_80039B80();
    ang.vz = 0;
    ang.vy = pl->rot.y & 0xFFF;
    RotMatrixYXZ(&ang, mtx);
    scl.vz = D_800D908C[(s8)arg0->f0F];
    scl.vy = scl.vz;
    scl.vx = scl.vz;
    ScaleMatrix(mtx, &scl);
    ang.vx = 0;
    ang.vy = 0;
    ang.vz = -0x1000;
    ApplyMatrix(mtx, &ang, &scl);
    arg0->f44 = (u32)(scl.vx * 5) >> 1;
    arg0->f46 = (u32)(scl.vy * 5) >> 1;
    arg0->f48 = (u32)(scl.vz * 5) >> 1;
    tmp = pl->f3C8;
    ((StgMove *)arg0)->fix.x = (s32)((u32)(s32)tmp.x << 16) + (s32)((u32)(s32)arg0->f44 << 10);
    ((StgMove *)arg0)->fix.y = (s32)((u32)(s32)tmp.y << 16) + (s32)((u32)(s32)arg0->f46 << 10);
    ((StgMove *)arg0)->fix.z = (s32)((u32)(s32)tmp.z << 16) + (s32)((u32)(s32)arg0->f48 << 10);
    hx = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout: the upper halves of the 16.16 words */
    hy = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    hz = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    ((StgMove *)arg0)->pos.x = hx;
    *(u16 *)((u8 *)arg0 + 0xAC) = hx; /* PS1-layout: fAC/fAD as one halfword */
    ((StgMove *)arg0)->pos.y = hy;
    arg0->fAE = hy;
    ((StgMove *)arg0)->pos.z = hz;
    arg0->fB0 = hz;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->fB4 = 0x02808080;
    func_8002F9C4((u8 *)arg0, 0);
    func_800D8D74(arg0);
    func_8001A050(0x134, &arg0->pos);
    arg0->f08++;
}

s32 func_800D8E8C(StgRec *);

s32 func_800D8D28(void);

/* When func_800D8D28() is nonzero (low byte): func_8001A050(0x135, &pos) and func_80031930(rec).
 * Otherwise sets fB4 = 0x02808080, then when fC4 & 0x0C000000 fB4 = 0x02E0E0E0 and byte +0x44C
 * of the player work |= 3, else when func_800D8E8C(rec) is nonzero that byte |= 1; then on the
 * halfword at player +0x55A: 0 does the same func_8001A050/func_80031930 pair, else it counts
 * down unless 0x7FFF, builds the matrix at +0x8C (RotMatrixYXZ of func_80039B80() and the
 * player's rot.y, ScaleMatrix by D_800D908C[f0F]), applies it to (0, 0, -0x1000) for f44/f46/f48
 * = (5 * result) >> 1 per axis, sets fix = (the player's f3C8 position << 16) + (f44/f46/f48 << 10) and pos = the
 * upper halves of fix (also stored at +0xAC..+0xB0), copies fix/pos to fix2/pos2 and calls func_800D8D74(rec). */
void func_800D8A88(StgRec *arg0) {
    MATRIX *mtx;
    u8 *sub;
    SVECTOR ang;
    StgPos tmp;
    VECTOR scl;
    u16 h;
    u16 hx;
    s16 *timer;
    u8 *flagp;

    sub = (u8 *)arg0 + 0x88; /* PS1-layout */
    if ((func_800D8D28() & 0xFF) != 0) {
        func_8001A050(0x135, &arg0->pos);
        func_80031930((u8 *)arg0);
    } else {
        arg0->fB4 = 0x02808080;
        if (arg0->fC4 & 0x0C000000) {
            arg0->fB4 = 0x02E0E0E0;
            flagp = D_800B51B0 + 0x44C; /* PS1-layout */ /* address in a register shared by the load and the store, as in the other arm */
            *flagp |= 3; /* PS1-layout */
        } else if (func_800D8E8C(arg0) & 0xFF) {
            flagp = D_800B51B0 + 0x44C; /* PS1-layout */
            *flagp |= 1; /* PS1-layout */
        }
        timer = (s16 *)(D_800B51B0 + 0x55A); /* PS1-layout */ /* the address is kept in a register across the load and the store; reading it directly reloads it */
        if (*timer == 0) { /* PS1-layout */
            func_8001A050(0x135, &arg0->pos);
            func_80031930((u8 *)arg0);
        } else {
            if (*timer != 0x7FFF) { /* PS1-layout */
                *timer -= 1; /* PS1-layout */
            }
            mtx = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
            ang.vx = func_80039B80();
            ang.vz = 0;
            ang.vy = (u16)((PL_WORK *)D_800B51B0)->rot.y & 0xFFF;
            RotMatrixYXZ(&ang, mtx);
            scl.vz = D_800D908C[(s8)arg0->f0F];
            scl.vy = scl.vz;
            scl.vx = scl.vz;
            ScaleMatrix(mtx, &scl);
            ang.vx = 0;
            ang.vy = 0;
            ang.vz = -0x1000;
            ApplyMatrix(mtx, &ang, &scl);
            arg0->f44 = (s16)((u32)(scl.vx * 5) >> 1);
            arg0->f46 = (s16)((u32)(scl.vy * 5) >> 1);
            arg0->f48 = (s16)((u32)(scl.vz * 5) >> 1);
            tmp = ((PL_WORK *)D_800B51B0)->f3C8;
            ((StgMove *)arg0)->fix.x = (s32)((u32)(s32)tmp.x << 16) + (s32)((u32)(s32)arg0->f44 << 10);
            hx = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */ /* read early (before the fix.y store) to match the original load order and register */
            ((StgMove *)arg0)->fix.y = (s32)((u32)(s32)tmp.y << 16) + (s32)((u32)(s32)arg0->f46 << 10);
            ((StgMove *)arg0)->fix.z = (s32)((u32)(s32)tmp.z << 16) + (s32)((u32)(s32)arg0->f48 << 10);
            ((StgMove *)arg0)->pos.x = hx;
            *(u16 *)(sub + 0x24) = hx; /* PS1-layout */
            h = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
            ((StgMove *)arg0)->pos.y = h;
            *(u16 *)(sub + 0x26) = h; /* PS1-layout */
            h = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
            ((StgMove *)arg0)->pos.z = h;
            *(u16 *)(sub + 0x28) = h; /* PS1-layout */
            ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
            ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
            func_800D8D74(arg0);
        }
    }
}

/* Returns 0 when the flag halfwords 0x52CC and 0x52EC share a bit and func_8004324C returns nonzero for the player record; otherwise 1. */
s32 func_800D8D28(void) {
    if (D_800B52CC & D_800B52EC) {
        if (func_8004324C((s8 *)D_800B51B0) != 0) {
            return 0;
        }
    }
    return 1;
}


extern s32 D_800D90AC[];

/* PS1-layout: the four words at 0xBC of the record, the sub-blocks func_800341BC works on (offsets from the record start). */
typedef struct {
    u8 pad0[0xBC];
    u32 fBC;        /* 0xBC */
    u32 fC0;        /* 0xC0 */
    u32 fC4;        /* 0xC4 */
    u32 fC8;        /* 0xC8 */
} StgSubWords;
STATIC_ASSERT(sizeof(StgSubWords) == 0xCC, stgsubwords_size);

/* pos = (fix + (f44/f46/f48 << 10)) >> 16 per axis; calls func_800341BC with it and
 * D_800D90AC[f0F] twice (output block +0xC4 with 0x02000001, then +0xBC with 0x28000001 and
 * 0x4000); then zeroes the four words at +0xBC..+0xC8. */
void func_800D8D74(StgRec *arg0) {
    StgPos pos;
    StgMove *mv = (StgMove *)arg0;
    StgSubWords *w = (StgSubWords *)arg0;

    pos.x = (s16) ((s32)((u32)mv->fix.x + ((u32)(s32)arg0->f44 << 10)) >> 16);
    pos.y = (s16) ((s32)((u32)mv->fix.y + ((u32)(s32)arg0->f46 << 10)) >> 16);
    pos.z = (s16) ((s32)((u32)mv->fix.z + ((u32)(s32)arg0->f48 << 10)) >> 16);
    func_800341BC((u8 *)&pos, D_800D90AC[(s8)arg0->f0F], 0, 0, arg0->f01, (u8 *)w + 0xC4 /* PS1-layout */, 0x02000001, 0, 0x80);
    func_800341BC((u8 *)&pos, D_800D90AC[(s8)arg0->f0F], 0, 0x4000, arg0->f01, (u8 *)w + 0xBC /* PS1-layout */, 0x28000001, 0, 0x80);
    w->fBC = 0;
    w->fC0 = 0;
    w->fC4 = 0;
    w->fC8 = 0;
}

extern u8 D_8009CF88[];
extern s32 D_800D90CC[];

/* Returns 1 when some live record of the 32-entry table at D_8009CF88 lies within 2000 units of the player on every axis and within
 * ~1000 units in all, and its direction from the player is within the half-angle D_800D90CC[f0F] of the player's facing (rot.y); else 0. */
s32 func_800D8E8C(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgPos ppos;
    StgPos prot;
    StgPos opos;
    VECTOR d;   /* the deltas, stored to the stack by the original but never read back from it (kept for the match: without it the frame shrinks and the three stores vanish) */
    u32 n;
    s32 half;
    StgRec *r;
    s32 dx, dy, dz;
    s32 ry;
    u32 ang;
    u32 hi;

    ppos = pl->pos;
    prot = pl->rot;
    half = D_800D90CC[(s8)arg0->f0F];
    for (n = 0; n < 0x20; n++) {
        r = (StgRec *)(D_8009CF88 + n * 0x10C); /* PS1-layout */
        if ((s8)r->f00 != 0) {
            opos = r->pos;
            dx = ppos.x - opos.x;
            d.vx = dx;
            if ((u32)(dx + 0x7D0) < 0xFA1) {
                dy = ppos.y - opos.y;
                d.vy = dy;
                if ((u32)(dy + 0x7D0) < 0xFA1) {
                    dz = ppos.z - opos.z;
                    d.vz = dz;
                    if ((u32)(dz + 0x7D0) < 0xFA1) {
                        if ((u32)(dx * dx + dy * dy + dz * dz) <= 999999) {
                            ang = ratan2(dx, dz) & 0xFFF;
                            ry = prot.y;
                            hi = (ry + half) & 0xFFF;
                            /* the lower bound (ry - half) & 0xFFF is recomputed where it is needed: the original evaluates it lazily on each path */
                            if (hi < (u32)ry || (u32)ry < ((ry - half) & 0xFFF)) {
                                /* the window wraps around 0x1000 */
                                if (ang < hi || ((ry - half) & 0xFFF) < ang) {
                                    return 1;
                                }
                            } else {
                                if (ang < hi && ((ry - half) & 0xFFF) < ang) {
                                    return 1;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return 0;
}
