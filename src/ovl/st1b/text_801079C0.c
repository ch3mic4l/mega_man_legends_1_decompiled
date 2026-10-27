#include "common.h"
#include "movecheck.h"
#include "ovl/stgrec.h"
#include "ovl/stgsteer.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "ovl/st1b_decls.h"

/* The per-frame step of a walking stage object (the same handler in six overlays; the object is unknown). It sends the object to state 6 when bit 0x20000000
 * of its flag word (sub->fC) is set and to state 4 when the hit check says so; otherwise it stores the distance to the player (sub->dist) and runs the sub-state f09:
 * 0 draws a random countdown (sub->countdown) and falls into 1, which walks (speed f44 = 0x80 and animation 2 within 300 units of the player, else 0x40 and animation 1),
 * moves the record and reads the hit mask; when the target point sub->target is farther than the byte f0D times 128 it takes sub-state 0xA with a countdown of
 * f0D * 4, else it steers by the heading step f66 and counts the countdown down, at 0 it draws a short new one (1..32) and goes to 2; 2 waits for the animation to
 * end (fA7 < 0), stops it and goes to 3, which counts the countdown down to 0 and returns to 0; 10 turns toward sub->target and goes to 11 when the turn is done; 11 and 15
 * keep walking while the countdown runs; 20 turns toward the heading sub->heading and goes to 1. */
void func_801079C0(StgRec *obj) {
    StgSteerSub *sub = (StgSteerSub *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 turn;
    u32 hit;
    s8 limit;
    s16 n;

    if (sub->fC & 0x20000000) {
        func_8001E3F0(2);
        obj->f08 = 6;
        obj->f09 = 0;
        return;
    }
    if (func_801084A0(obj) != 0) {
        obj->f08 = 4;
        obj->f09 = 0;
        return;
    }
    sub->dist = func_80030254(D_800B51B0, obj);
    switch (obj->f09) {
    case 0:
        sub->countdown = rand() & 0xFF;
        obj->f09 += 1;
        /* fallthrough */
    case 1:
        if (!(func_80108654(obj) & 0xFF)) {
            return;
        }
        if (sub->dist < 0x12C) {
            obj->f44 = 0x80;
            if ((u8)obj->fAC != 2) {
                func_800322A8((u8 *)obj, 2, 0);
            }
        } else {
            obj->f44 = 0x40;
            if ((u8)obj->fAC != 1) {
                func_800322A8((u8 *)obj, 1, 0);
            }
        }
        func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
        hit = func_8004B414((u8 *)obj);
        func_80108558(obj, hit);
        limit = obj->f0D;
        if (limit != 0 && limit < (func_800302E4((u8 *)&obj->pos, (u8 *)&sub->target) >> 7)) {
            obj->f44 = 0x80;
            if ((u8)obj->fAC != 2) {
                func_800322A8((u8 *)obj, 2, 0);
            }
            sub->countdown = (s32)((u32)(u8)obj->f0D << 0x18) >> 0x16; /* the signed byte times 4 as shifts; the plain (s8)obj->f0D * 4 changes the code (36 listing lines, the function size) */
            obj->f09 = 0xA;
        } else {
            func_80108424(obj, hit);
            obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
            func_801085E4(obj, hit);
            if (obj->f46 == 0) {
                if (sub->countdown == 0) {
                    obj->f09 += 1;
                    sub->countdown = (rand() & 0x1F) + 1;
                    return;
                }
                sub->countdown = sub->countdown - 1;
            }
        }
        break;
    case 2:
        if (obj->fA7 < 0) {
            func_800322A8((u8 *)obj, 0, 0);
            obj->f44 = 0;
            obj->f46 = 0;
            obj->f09 += 1;
        }
    case 3:
        sub->countdown = sub->countdown - 1;
        if (sub->countdown == 0) {
            obj->f09 = 0;
        }
        break;
    case 10:
        turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&sub->target, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        if ((s16)turn == 0) {
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 11:
        if (!(func_80108654(obj) & 0xFF)) {
            break;
        }
    case 15:
        func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
        func_80108558(obj, func_8004B414((u8 *)obj));
        sub->countdown = sub->countdown - 1;
        if (sub->countdown == 0) {
            obj->f09 = 0;
        }
        break;
    case 20:
        n = func_80031D5C(sub->heading, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + n) & 0xFFF;
        if (n == 0) {
            obj->f09 = 1;
        }
        break;
    }
}

void func_80107D1C(StgRec *arg0) {
    u32 temp_v0;
    u32 temp_v1;

    temp_v0 = func_80030254(D_800B51B0, arg0);
    temp_v1 = arg0->f09;
    *(u32 *)((u8 *)arg0 + 0x350) = temp_v0; /* PS1-layout */
    switch (temp_v1) {
    case 0:
        if (temp_v0 < 0x12C) {
            func_800322A8((u8 *)arg0, 4, 0);
            arg0->f0B = 0;
            arg0->f09 = arg0->f09 + 1;
        }
        return;
    case 1:
        if (arg0->fA7 < 0) {
            func_800322A8((u8 *)arg0, 0, 0);
            arg0->f08 = 1;
            arg0->f09 = 0;
            arg0->f0B = 0;
        }
        break;
    }
}

void func_80107DCC(StgRec *arg0) {
    s16 turn = 0; /* the asm adds a register that is always 0 to f56 and tests it; an s32 local changes 31 lines and shrinks the function from 472 to 460 B */
    u32 st = arg0->f09; /* read before the Player_work address so cc1 schedules the load first */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (st) {
    case 0:
        if ((u8)arg0->fAC != 3) { /* unsigned byte load (lbu) */
            func_800322A8((u8 *)arg0, 0, 0);
            arg0->f0B = 0;
            arg0->f09++;
        }
        /* fallthrough */
    case 1:
        arg0->f56 = (arg0->f56 + turn) & 0xFFF;
        if (turn == 0 && func_8003A13C() == 0) {
            func_80053A08(0, arg0->f0C);
            arg0->f09++;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            /* f0C is read again here, not cached with the case 1 read: caching it in a local changes 53 differing lines */
            if (*Game_stage == 0x12 && arg0->f0C == 0 && !(D_80098A58 & 0xFF)) {
                arg0->f09 = 0x14;
            } else {
                arg0->f09++;
            }
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            if ((u8)arg0->fAC != 3) {
                arg0->f08 = 1;
                arg0->f09 = 0;
            }
        }
        break;
    case 20:
        arg0->f00 &= 0xFD;
        arg0->f09++;
        break;
    case 3:
    case 21:
        Camera_move_end_scene_restore();
        arg0->f09++;
        break;
    case 22:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            func_8001DA8C(0x238);
            pl->f00 |= 2;
            func_80031824((u8 *)arg0);
        }
        break;
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
        break;
    }
}

void func_80107FA4(StgRec *arg0) {
    arg0->f08 = 1;
    arg0->f09 = 0;
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801079C0", func_80107FB4);

void func_80042314(u8 *);
extern s16 D_80098A72;

void func_801081E0(StgRec *arg0) {
    PL_WORK *pl;
    StgTail348 *sub;
    u8 step;
    u8 n;
    u16 y;

    step = arg0->f09;
    sub = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */
    pl = (PL_WORK *)D_800B51B0;
    switch (step) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            *(u32 *)((u8 *)pl + 0xC) = 0; /* PS1-layout */
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 1:
        pl->f448 = 0x30;
        arg0->f09 = arg0->f09 + 1;
        /* fallthrough */
    case 2:
        if (D_80098A72 == 0) {
            func_80063BC8((s32)PS1_A(&arg0->pos), 2, 0, 5);
            arg0->f44 = 0x200;
            arg0->f56 = 0xA8C;
            arg0->f00 |= 2;
            sub->f4 = 0xB4; /* PS1-layout */
            arg0->pos = pl->pos;
            ((StgMove *)arg0)->pos2 = arg0->pos;
            *(StgPos *)((u8 *)sub + 0x24) = ((StgMove *)arg0)->pos2; /* PS1-layout */
            ((StgMove *)arg0)->fix = pl->fix;
            ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
            /* codegen: the step counter is read and bumped before the height is read, and both stores come after, as in the original */
            n = arg0->f09 + 1;
            y = arg0->pos.y;
            arg0->pos.y = y - 0x32;
            arg0->f09 = n;
        }
        break;
    case 3:
        sub->f4 = sub->f4 - 1;
        if (sub->f4 == 0) {
            arg0->f09 = arg0->f09 + 1;
        }
        /* fallthrough */
    case 4:
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        func_80108558(arg0, func_8004B414((u8 *)arg0));
        if (D_800987B0[0] == 0) {
            func_80042314((u8 *)pl);
            pl->f00 |= 2;
            func_8001DA8C(0x239);
            arg0->f08 = 1;
            arg0->f09 = 0;
        }
        break;
    }
}

void func_80108424(StgRec *arg0, u32 arg1) {
    s32 temp_v0;
    s32 var_v1;

    var_v1 = (u16)arg0->f66;
    if (arg1 == 0) {
        var_v1 = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        if (arg1 & 0x500) {
            var_v1 = 0x10;
        }
        if (arg1 & 0xA00) {
            temp_v0 = (s16)var_v1;
            var_v1 = -temp_v0;
        }
    }
    arg0->f66 = var_v1;
}

extern s32 D_80113E84[4];

s32 func_801084A0(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *sel;

    sel = PS1_P(StgRec, D_800B5334);
    if (D_800B5334 == PS1_A(arg0)) {
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        D_800B5334 = 0;
        /* codegen: the target point is read through plain halfword views (not the struct member), so the loads stay after the store to D_800B5334 as in the original */
        D_80113E84[0] = *(s16 *)((u8 *)sel + 0x180); /* PS1-layout */
        D_80113E84[1] = *(s16 *)((u8 *)sel + 0x182) - 0x20; /* PS1-layout */
        D_80113E84[2] = *(s16 *)((u8 *)sel + 0x184); /* PS1-layout */
        Camera_move_start_scene_hold(D_80113E84, 0x100, func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&sel->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

void func_80108558(StgRec *arg0, u32 arg1) {
    s32 h = func_80048E6C((u8 *)arg0);
    u16 d;
    s16 y;

    if (!(arg1 & 0x1000)) {
        d = arg0->f46 + 4;
        y = arg0->pos.y + d;
        arg0->pos.y = y;
        arg0->f46 = d;
        if (y > (s16) h) {
            goto reset;
        }
    } else {
reset:
        arg0->pos.y = h;
        arg0->f46 = 0;
    }
    arg0->f20 = arg0->pos.y * 0x10000;
}

void func_801085E4(StgRec *arg0, s32 arg1) {
    u16 n;
    s32 r;

    if (arg1 != 0) {
        n = arg0->sub.flags + 1;
        arg0->sub.flags = n;
        if ((u32)n >= 0x3D) {
            arg0->sub.flags = 0;
            r = (rand() & 0x3F) + 0x7D0;
            arg0->f09 = 0x14;
            *(s16 *)((u8 *)arg0 + 0x34A) = (s16)(((u16)arg0->f56 + r) & 0xFFF); /* PS1-layout */
        }
    }
}

s32 func_80108654(StgRec *r) {
    s32 sp10[4];
    s16 sp20[3];
    u8 n;

    if (*(u32 *)((u8 *)r + 0x350) /* PS1-layout */ < 0x64) {
        *(StgPos *)((u8 *)r + 0xC4) = *(StgPos *)((u8 *)r + 0x180); /* PS1-layout */
        D_800B5274 = *(StgPos *)D_800B51C4;
        sp20[0] = 2;
        sp20[1] = 9;
        sp20[2] = 4;
        if (!(func_80030418((u8 *)r, D_800B51B0, sp20, sp10) & 0x10)) {
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            *(StgWords4 *)((u8 *)r + 0x1C) = *(StgWords4 *)((u8 *)r + 0x34); /* PS1-layout: a 16-byte block move, four words */
            if (*(u8 *)((u8 *)r + 0xAC) != 0) { /* PS1-layout */
                func_800322A8((u8 *)r, 0, 0);
                r->f0B = 0;
            } else {
                n = r->f0B + 1;
                r->f0B = n;
                if (n >= 0x3D) {
                    func_800322A8((u8 *)r, 1, 0);
                    r->f09 = 0x14;
                    *(s16 *)((u8 *)r + 0x34A) = (r->f56 + 0x800) & 0xFFF; /* PS1-layout */
                }
            }
            return 0;
        }
        return 1;
    }
    return 1;
}

void func_801087C4(StgRec *arg0) {
    D_80113E98 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_80113E94), 0x2A, 0x33, 6));
}

void func_80108820(StgRec *arg0) {
    D_80113EA0 = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_80113E9C), 0x2A, 0x33, 6));
}

/* The same function as st07's func_801031F0 (identical asm: tools/families.py). */
void func_8010887C(void *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 dur;
    /* s16 kept: widening `cnt` to s32 gives 13 differing lines (296 -> 288 B) (formlint) */
    s16 cnt;

    dur = PS1_P(s16, D_80113E94)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_80113E94; /* read-modify-write through the global's address, as the original does (plain `D_80113E94 += ...` is cached) */

            *pos += dur * 4;
            func_801087C4(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_80113E98; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_80113E94)[1]) { /* PS1-layout: duration halfword */
                D_80113E94 += 4;
                func_801087C4(arg0);
            }
        }
    }
    dur = PS1_P(s16, D_80113E9C)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_80113E9C; /* read-modify-write through the global's address, as the original does (plain `D_80113E9C += ...` is cached) */

            *pos += dur * 4;
            func_80108820(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_80113EA0; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_80113E9C)[1]) { /* PS1-layout: duration halfword */
                D_80113E9C += 4;
                func_80108820(arg0);
            }
        }
    }
}

void func_801089A4(void *arg0) {
    SceneEnt *e;
    u8 *scene;

    scene = D_800C4C48;
    e = PS1_P(SceneEnt, D_80113EA4);
    if ((*(u8 *)&e->f0 != 0xFF) && (e->f0 == *(u16 *)(D_800C4C48 + 8)) && ((s32)e->f2 == D_800C4C64)) { /* PS1-layout */
        D_80113E94 = D_8010E864[e->f4];
        func_801087C4((StgRec *)arg0);
        D_80113EA4 += 6;
    }
    e = PS1_P(SceneEnt, D_80113EA8);
    if ((*(u8 *)&e->f0 != 0xFF) && (e->f0 == *(u16 *)&scene[8]) && ((s32)e->f2 == *(s32 *)&scene[0x1C])) { /* PS1-layout */
        D_80113E9C = D_8010E870[e->f4];
        func_80108820((StgRec *)arg0);
        D_80113EA8 += 6;
    }
    func_8010887C(arg0);
}

extern u8 D_800C4C49;
extern u8 D_8010E87C[];
extern u8 D_8010E89C[];
extern u8 D_8010E8C0[];
extern u8 D_8010E8CC[];

void func_80108AEC(StgRec *arg0) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    if (D_800C4C49 == 0x48) {
        D_80113EA4 = PS1_A(D_8010E87C);
        D_80113EA8 = PS1_A(D_8010E89C);
    } else {
        D_80113EA4 = PS1_A(D_8010E8C0);
        D_80113EA8 = PS1_A(D_8010E8CC);
    }
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and the halfword after it */
    arg0->f08 += 1;
}

void func_80108B9C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x10, 0);
        arg0->state++;
    }
}

void func_80108BE8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x11, 0);
        arg0->state++;
    }
}

void func_80108C34(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x12, 0);
        arg0->state++;
    }
}

void func_80108C80(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x13, 0);
        arg0->state++;
    }
}

void func_80108CCC(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E8E0[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
        func_80032488(arg0);
    }
    func_801089A4(arg0);
}

void func_80108D3C(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80108AEC((StgRec *)h);
    }
    func_80108CCC((StgRec *)h);
    func_8002C8CC((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

void func_80108D94(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8010E8FC[arg0->f08])(arg0);
    func_8002D320(arg0->f88, 0x110010, func_8002D404(0, 0x33, 0x37, 5));
    func_8002D320(arg0->f88, 0x130012, func_8002D404(0, 0x33, 0x37, 5));
}

void func_80108E2C(StgRec *arg0) {
    *(u16 *)&arg0->f4E0[0] = 2; /* PS1-layout */
    arg0->f10 = PS1_A(D_8010E8F0);
    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f44 = 0;
    arg0->f48 = 0;
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f78 = 0;
    arg0->f09 = 0;
    arg0->f00 |= 2;
    *(u16 *)&arg0->f4E0[10] = (u16)arg0->f56; /* PS1-layout */
    func_8002F9C4((u8 *)arg0, 0);
    *(u32 *)&arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout */
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = arg0->f08 + 1;
}

void func_80108EDC(StgRec *arg0) {
    StgMove *m;
    u8 temp_a1;
    u16 *t;

    arg0->fAD = ((u8 *)arg0)[0xAC]; /* PS1-layout */
    m = (StgMove *)arg0;
    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    t = (u16 *)&arg0->f4E0;
    if (*t & 2) {
        func_801093EC((s32)PS1_A(arg0));
    }
    PS1_FN(StgFn, D_8010E908[arg0->f09])(arg0);
    temp_a1 = ((u8 *)arg0)[0xAC]; /* PS1-layout */
    if (arg0->fAD != temp_a1) {
        func_800322A8((u8 *)arg0, (s32)temp_a1, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x32, 0x2AB, 0);
    }
    if (!(*t & 4)) {
        func_80051B68((u8 *)arg0, 1, -1, 0);
    }
}

void func_80109028(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_8003187C(arg0);
}

void func_80109048(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E910[arg0->state])(arg0);
}

void func_80109084(StgRec *arg0) {
    u8 idx;
    u8 st;
    u8 val;

    arg0->fAC = 0;
    idx = rand() & 0xF;
    st = arg0->state + 1;
    val = D_8010E91C[idx];
    *(s16 *)&arg0->f4E0[8] = (s16)val; /* PS1-layout */
    arg0->state = st;
}

void func_801090D0(StgRec *arg0) {
    u16 temp_v0;

    temp_v0 = *(u16 *)&arg0->f4E0[8] /* PS1-layout */ - 1;
    *(u16 *)&arg0->f4E0[8] = temp_v0; /* PS1-layout */
    if (((u32)temp_v0 << 0x10) == 0) {
        arg0->fAC = 9;
        arg0->state = arg0->state + 1;
    }
}

void func_80109104(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

void func_80109120(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E92C[arg0->f4E0[3]])(arg0);
}

void func_8010915C(StgRec *arg0) {
    StgTabRec *t = (StgTabRec *)arg0->f4E0;
    s32 var_v0;
    u8 temp_v0;

    temp_v0 = arg0->fAC;
    arg0->fAC = 0U;
    arg0->f4E0[3] = (u8)(arg0->f4E0[3] + 1);
    t->f04 = (s16)(u16)arg0->f56;
    arg0->f4E0[2] = temp_v0;
    if (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) {
        var_v0 = -func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800);
    } else {
        var_v0 = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800);
    }
    var_v0 = (s32)((u32)var_v0 >> 3);
    t->f06 = (s16)var_v0;
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_80109228(StgRec *arg0) {
    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56,
                                                     *(s16 *)&arg0->f4E0[6] /* PS1-layout */)) & 0xFFF);
    if (D_80098A58 & 0x200000) {
        arg0->fAC = 9;
        arg0->f4E0[3] = (u8)(arg0->f4E0[3] + 1);
    }
    if (D_800987B0[0] == 0) {
        arg0->f4E0[3] = 3U;
        arg0->fAC = 0;
        *(u16 *)&arg0->f4E0[0] = (u16)(*(u16 *)&arg0->f4E0[0] & 0xFFFB); /* PS1-layout */
    }
}

void func_801092C8(StgRec *arg0) {
    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, ((StgTabRec *)arg0->f4E0)->f06)) & 0xFFF);
    if (arg0->fA7 < 0) {
        arg0->fAC = 0;
        arg0->f4E0[3] = (u8)(arg0->f4E0[3] - 1);
    }
    if (D_800987B0[0] == 0) {
        arg0->f4E0[3] = 3;
        arg0->fAC = 0;
        *(u16 *)arg0->f4E0 = (u16)(*(u16 *)arg0->f4E0 & 0xFFFB);
    }
}

void func_80109358(StgRec *arg0) {
    s16 temp_v0;
    u8 temp_a0;
    u16 flags;
    u16 pos;

    temp_v0 = func_80031D5C(*(s16 *)&arg0->f4E0[4] /* PS1-layout */, arg0->f56, *(s16 *)&arg0->f4E0[6] /* PS1-layout */);
    if ((((u32)temp_v0 << 0x10) == 0) || (func_8001DA58(0x4EU) != 0)) {
        temp_a0 = arg0->f4E0[2];
        flags = *(u16 *)&arg0->f4E0[0]; /* PS1-layout */
        arg0->f09 = 1;
        arg0->fAC = temp_a0;
        *(u16 *)&arg0->f4E0[0] = flags | 2; /* PS1-layout */
        return;
    }
    pos = arg0->f56;
    arg0->f56 = (s16)((pos + temp_v0) & 0xFFF);
}

void func_801093EC(s32 arg0) {
    StgRec *obj;

    obj = PS1_P(StgRec, D_800B5334);
    if (D_800B5334 == arg0) {
        obj->f09 = 1;
        obj->f4E0[3] = 0;
        *(u16 *)&obj->f4E0[0] = (u16)((*(u16 *)&obj->f4E0[0] | 4) & 0xFFFD); /* PS1-layout */
    }
}

void func_80109420(StgRec *arg0) {
    D_80113EB0 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_80113EAC), 0x33, 0x37, 5));
}

void func_8010947C(StgRec *arg0) {
    D_80113EB8 = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_80113EB4), 0x33, 0x37, 5));
}

/* The same function as st07's func_801031F0 (identical asm: tools/families.py). */
void func_801094D8(StgRec *arg0) {
    s32 dur;
    /* s16 kept: widening `cnt` to s32 gives 13 differing lines (296 -> 288 B) (formlint) */
    s16 cnt;

    dur = PS1_P(s16, D_80113EAC)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_80113EAC; /* read-modify-write through the global's address, as the original does (plain `D_80113EAC += ...` is cached) */

            *pos += dur * 4;
            func_80109420(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_80113EB0; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_80113EAC)[1]) { /* PS1-layout: duration halfword */
                D_80113EAC += 4;
                func_80109420(arg0);
            }
        }
    }
    dur = PS1_P(s16, D_80113EB4)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_80113EB4; /* read-modify-write through the global's address, as the original does (plain `D_80113EB4 += ...` is cached) */

            *pos += dur * 4;
            func_8010947C(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_80113EB8; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_80113EB4)[1]) { /* PS1-layout: duration halfword */
                D_80113EB4 += 4;
                func_8010947C(arg0);
            }
        }
    }
}

void func_80109600(StgRec *arg0) {
    SceneEnt *e;
    u8 *scene;

    scene = D_800C4C48;
    e = PS1_P(SceneEnt, D_80113EBC);
    if ((*(u8 *)&e->f0 != 0xFF) && (e->f0 == *(u16 *)(D_800C4C48 + 8)) && ((s32)e->f2 == D_800C4C64)) { /* PS1-layout */
        D_80113EAC = D_8010E990[e->f4];
        func_80109420(arg0);
        D_80113EBC += 6;
    }
    e = PS1_P(SceneEnt, D_80113EC0);
    if ((*(u8 *)&e->f0 != 0xFF) && (e->f0 == *(u16 *)&scene[8]) && ((s32)e->f2 == *(s32 *)&scene[0x1C])) { /* PS1-layout */
        D_80113EB4 = D_8010E9A0[e->f4];
        func_8010947C(arg0);
        D_80113EC0 += 6;
    }
    func_801094D8(arg0);
}

extern u8 D_8010E9B0[];
extern u8 D_8010E9D0[];
extern u8 D_8010EA14[];
extern u8 D_8010EA28[];
void func_80109748(StgRec *arg0) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    if (D_800C4C49 == 0x48) {
        D_80113EBC = PS1_A(D_8010E9B0);
        D_80113EC0 = PS1_A(D_8010E9D0);
    } else {
        D_80113EBC = PS1_A(D_8010EA14);
        D_80113EC0 = PS1_A(D_8010EA28);
    }
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and the halfword after it; matching: one word store for the brightness (separate halfword stores change eight listing lines and add 4 bytes) */
    arg0->f08 += 1;
}

void func_801097F8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

void func_80109844(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state++;
    }
    func_8002FEA4((u8 *)arg0, 0x3D, 0, 0);
}

void func_801098A4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->state++;
    }
}

void func_801098F0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 4, 0);
        arg0->state++;
    }
}

void func_8010993C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->state++;
    }
}
