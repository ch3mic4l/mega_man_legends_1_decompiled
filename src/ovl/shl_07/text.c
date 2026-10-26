#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "psyq/libgte.h"
#include "psyq/libc.h"
#include "actorhelpers.h"
#include "nearobj.h"
#include "plwork.h"
#include "stgqueue.h"

extern u32 D_800D8C28[];

void func_800D8804(StgRec *arg0) {
    PS1_FN(StgFn, D_800D8C28[arg0->f08])(arg0);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with unused locals that shape the frame (D5) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_800D8840(StgRec *arg0) {
    s32 pad[6]; /* unused: the original's frame is 0x18 bytes larger than the C needs */
    Nearobj_mask_clear(arg0->f0D);
    arg0->f0B = 0;
    arg0->f08 = arg0->f08 + 1;
    func_8001A050(0x12B, &arg0->pos);
}
#else
INCLUDE_ASM("asm/us/ovl/shl_07/nonmatchings/text", func_800D8840);
#endif

extern u8 D_80089ADA;
extern u8 D_8008A310[];
extern u8 D_800A3B40[];
extern s8 D_800B56E0;
extern s16 D_800D8C30[];
void func_8004B5CC(StgPos *dst, StgPos *src, s32 arg2, u8 *arg3);

void func_800D888C(StgRec *arg0) {
    StgPos near;
    StgPos dir;
    StgPos old;
    StgPos cur;
    VECTOR vec;
    PL_WORK *obj;
    StgFx *fx;
    s32 r;
    s32 speed;
    u32 i; /* unsigned: the loop test is sltiu */
    s16 timer;

    arg0->f0B++;
    obj = (PL_WORK *)func_80036294(arg0->f0C);
    near = obj->pos;
    r = func_80037634(D_800B51B0, 7);
    speed = D_800D8C30[D_800B56E0];
    for (i = 0; i < 0x40; i++) {
        fx = (StgFx *)(D_800A3B40 + i * 0x48); /* PS1-layout */
        if (*(s8 *)&fx->kind != 0 /* lb: kind is read signed here */ && fx->f2 == 0x87 && fx->f08 < 5) {
            dir = fx->f38;
            vec.vx = near.x - dir.x;
            if ((u32)(r * 2) < (u32)(vec.vx + r)) {
                continue;
            }
            vec.vy = near.y - dir.y;
            if ((u32)(r * 2) < (u32)(vec.vy + r)) {
                continue;
            }
            vec.vz = near.z - dir.z;
            if ((u32)(r * 2) < (u32)(vec.vz + r)) {
                continue;
            }
            if ((u32)(vec.vx * vec.vx + vec.vy * vec.vy + vec.vz * vec.vz) < (u32)(r * r)) {
                VectorNormalS(&vec, (SVECTOR *)&dir);
                old = fx->f38;
                if (speed > 0) {
                    fx->f38.x = fx->f38.x + ((dir.x * speed) >> 12);
                    fx->f38.z = fx->f38.z + ((dir.z * speed) >> 12);
                    cur = fx->f38;
                    func_8004B5CC(&cur, &old, 1, D_8008A310 + fx->f0A * 0xC);
                    fx->f38.x = cur.x;
                    fx->f38.y = cur.y;
                    fx->f38.z = cur.z;
                } else {
                    fx->f38.x = near.x - ((dir.x * ((rand() & 0x1F) - 0x10)) >> 12);
                    fx->f38.y = near.y - 0x8C;
                    fx->f38.z = near.z - ((dir.z * ((rand() & 0x1F) - 0x10)) >> 12);
                    break;
                }
            }
        }
    }
    if (obj->f170 == 7) {
        timer = *(s16 *)((u8 *)obj + 0x532); /* PS1-layout */
        if (timer == 0) {
            func_8001A008(0x12C, 0, 0);
        } else {
            if (timer != 0x7FFF) {
                *(s16 *)((u8 *)obj + 0x532) = timer - 1; /* PS1-layout */
            }
            if (*((u8 *)obj + 0x100) > D_80089ADA) { /* PS1-layout */
                func_8001A008(0x12C, 0, 0);
            } else {
                return;
            }
        }
    }
    func_80031930((u8 *)arg0);
}

void func_800D8C20(void) {}
