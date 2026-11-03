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

/* d = func_80030254(player, rec); the word at +0x350 = d. Switch on f09.
 0: if d < 0x12C: func_800322A8(rec, 4, 0), f0B = 0, f09++.
 1: if fA7 < 0: func_800322A8(rec, 0, 0), f08 = 1, f09 = 0, f0B = 0. */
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

/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st12_func_80105DA0.c, which also runs st12 func_80105DA0, st03 func_8010F060 and st10 func_80109074, the same asm). The best plain form is 32 bytes short and
 * 50 differing lines (440 B against 472 B): the asm keeps a register that is always 0 in s2, adds it to f56 and tests it (a constant parked in a local, which the lane rules do not accept as MATCHING);
 * farm permuter 15 min x 8 cores: 121,985 iterations, best score 520, nothing at 0 (docs/hard-m7-walkstops1.md).
 *
 * A stage-intro step on the record's state byte f09: state 0 (unless fAC is 3) calls func_800322A8 on the record, clears f0B and steps the state; states 0 and 1 then mask f56 to 12 bits and, once func_8003A13C is 0, call func_80053A08(0, f0C) and step; 2 waits for the
 * flag 0x08000000 and, in stage 0x12 with f0C and the low byte of D_80098A58 clear, jumps to state 20, else steps; 4 and 22 wait for func_8003A13C and give the player back (fBD bit 0x40 cleared, f00 bit 2 set; 22
 * also plays sound 0x238 and frees the record); 20 clears f00 bit 2; 3 and 21 run Camera_move_end_scene_restore; the other states do nothing. */
#ifdef NON_MATCHING
void func_80107DCC(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->f09) {
    case 0:
        if ((u8)rec->fAC != 3) { /* unsigned byte load (lbu) */
            func_800322A8((u8 *)rec, 0, 0);
            rec->f0B = 0;
            rec->f09++;
        }
        /* fallthrough */
    case 1:
        rec->f56 &= 0xFFF;
        if (func_8003A13C() == 0) {
            func_80053A08(0, rec->f0C); /* f0C is read again here and in state 2, each time from the record: a local copy changes the code (56 lines) */
            rec->f09++;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (Game_stage[0] == 0x12 && rec->f0C == 0 && !(D_80098A58 & 0xFF)) {
                rec->f09 = 0x14;
            } else {
                rec->f09++;
            }
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            if ((u8)rec->fAC != 3) {
                rec->f08 = 1;
                rec->f09 = 0;
            }
        }
        break;
    case 20:
        rec->f00 &= 0xFD;
        rec->f09++;
        break;
    case 3:
    case 21:
        Camera_move_end_scene_restore();
        rec->f09++;
        break;
    case 22:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            func_8001DA8C(0x238);
            pl->f00 |= 2;
            func_80031824((u8 *)rec);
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
#else
INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801079C0", func_80107DCC);
#endif


/* f08 = 1, f09 = 0. */
void func_80107FA4(StgRec *arg0) {
    arg0->f08 = 1;
    arg0->f09 = 0;
}

/* Actor state machine (state 0: init, then 1): while the sub-record flag 0x2000000 is set it snaps the position back and stops;
 * else it moves by f44, slows f44 by the decay at sub+0x1C, snaps the position back when it is over 0x1000 from the target,
 * and resets to state 0 when fA7 < 0. Calls func_8002FEA4, func_8004B414, func_8004AC8C, func_800302E4, func_80108558.
 * The same function as st10's func_8010925C (identical asm: tools/families.py). */
void func_80107FB4(StgRec *rec) {
    StgSteerSub *sub = (StgSteerSub *)((u8 *)rec + 0x348); /* PS1-layout */
    u32 contact;
    /* NEEDED s16: the fields are s16 (lh); as s32 speed/decel cost 16 and 19 differing lines (556 -> 552 B) */
    s16 speed;
    s16 decel;

    switch (rec->f09) {
    case 0:
        rec->f56 = D_800B5206[0];
        rec->f44 = rec->f46 = 0x200;
        sub->f1C = 0x18;
        rec->f368 = 0;
        rec->f366 = 0;
        func_800322A8((u8 *)rec, 4, 0);
        rec->f0B = 0;
        rec->f09 += 1;
        /* fallthrough */
    case 1:
        if (sub->fC & 0x2000000) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            if ((u8)rec->fAC != 0) {
                func_800322A8((u8 *)rec, 0, 0);
                rec->f0B = 0;
            }
            break;
        }
        func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
        contact = func_8004B414((u8 *)rec);
        if (contact != 0) {
            func_8004AC8C((SVECTOR *)((u8 *)rec + 0x44) /* PS1-layout */, contact);
        }
        speed = rec->f44;
        decel = sub->f1C;
        if ((speed >= 0 ? speed : -speed) <= (decel >= 0 ? decel : -decel)) {
            sub->f1C = 0;
            rec->f44 = 0;
        } else {
            rec->f44 = speed >= 0 ? speed - decel : speed + decel;
        }
        if (func_800302E4((u8 *)&rec->pos, (u8 *)&sub->target) > 0x1000) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        func_80108558(rec, contact);
        if (rec->fA7 < 0) {
            func_800322A8((u8 *)rec, 0, 0);
            rec->f44 = rec->f46 = rec->f48 = 0;
            rec->f08 = 1;
            rec->f09 = 0;
            rec->f0B = 0;
        }
        break;
    }
}

void func_80042314(u8 *);
extern s16 D_80098A72;

/* Switch on f09; the player is D_800B51B0.
 0: if func_80042238(player) != 0: player kind = 3, player f09 = 0, the player word at +0xC = 0, f09++.
 1: player f448 = 0x30, f09++, then continues into 2.
 2: if D_80098A72 == 0: func_80063BC8(rec pos, 2, 0, 5); f44 = 0x200; f56 = 0xA8C; f00 |= 2; the halfword at +0x34C = 0xB4; pos = player pos; pos2 = pos; the 6 bytes at +0x36C = pos2; fix = player fix; fix2 = fix; pos.y -= 0x32; f09++.
 3: the halfword at +0x34C -= 1; if it is 0: f09++; continues into 4.
 4: func_8002FEA4(rec, f44, 0, 0); func_80108558(rec, func_8004B414(rec)); if D_800987B0[0] == 0: func_80042314(player), player f00 |= 2, func_8001DA8C(0x239), f08 = 1, f09 = 0. */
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

/* v = f66. If arg1 == 0: v = (((rand() * the scratchpad halfword at +0x2) & 0xF) - 8) * 4. Otherwise: if arg1 mask 0x500 is set, v = 0x10; if arg1 mask 0xA00 is set, v = -(s16)v. f66 = v. */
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

/* If D_800B5334 == rec address (sel = the record it points to): player f00 &= 0xFD, player fBD |= 0x40, D_800B5334 = 0; D_80113E84 = { halfword at sel +0x180, halfword at sel +0x182 - 0x20, halfword at sel +0x184 }; Camera_move_start_scene_hold(D_80113E84, 0x100, func_80031198(player pos, sel pos) + 0x800, D_800A396C); returns 1. Otherwise returns 0. */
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

/* h = func_80048E6C(rec). If arg1 mask 0x1000 is clear: f46 += 4, pos.y += f46; if pos.y > h, goes to the reset. Otherwise (mask set, or pos.y > h): pos.y = h, f46 = 0. Then f20 = pos.y << 16. */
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

/* If arg1 != 0: the halfword at +0x348 += 1; if it is >= 0x3D: it = 0, f09 = 0x14, the halfword at +0x34A = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF. */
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

/* If the word at +0x350 < 0x64: the 6 bytes at +0xC4 = the 6 bytes at +0x180; D_800B5274 = the 6 bytes at D_800B51C4; sp20 = {2, 9, 4}. If func_80030418(rec, player, sp20, sp10) mask 0x10 is clear: pos = pos2; the 16 bytes at +0x1C = the 16 bytes at +0x34; if the byte at +0xAC != 0: func_800322A8(rec, 0, 0), f0B = 0; else f0B++ and, if f0B >= 0x3D: func_800322A8(rec, 1, 0), f09 = 0x14, the halfword at +0x34A = (f56 + 0x800) & 0xFFF. Returns 0 in that case, otherwise 1 (also when the word at +0x350 >= 0x64). */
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

/* D_80113E98 = 0; func_8002D320(f88, 0x110010, func_8002D404(the byte at the address in D_80113E94, 0x2A, 0x33, 6)). */
void func_801087C4(StgRec *arg0) {
    D_80113E98 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_80113E94), 0x2A, 0x33, 6));
}

/* D_80113EA0 = 0; func_8002D320(f88, 0x130012, func_8002D404(the byte at the address in D_80113E9C, 0x2A, 0x33, 6)). */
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

/* Two 6-byte entry lists, read through the addresses in D_80113EA4 and D_80113EA8; scene = D_800C4C48. For the entry e at D_80113EA4: if its first byte != 0xFF, its halfword f0 == the scene halfword at +8 and its f2 == D_800C4C64: D_80113E94 = D_8010E864[e f4], func_801087C4(rec), D_80113EA4 += 6. For the entry at D_80113EA8: the same test against the scene halfword at +8 and the scene word at +0x1C: D_80113E9C = D_8010E870[e f4], func_80108820(rec), D_80113EA8 += 6. Then func_8010887C(arg0). */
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

/* f00 |= 2, func_8002F9C4(rec, 0). If D_800C4C49 == 0x48: D_80113EA4 = address of D_8010E87C, D_80113EA8 = address of D_8010E89C; otherwise D_8010E8C0 and D_8010E8CC. f158 = 0x02000200, the word at +0x15C = 0x42100200, f08++. */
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

/* If state == 0: func_800322A8(rec, 0x10, 0), state++. */
void func_80108B9C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x10, 0);
        arg0->state++;
    }
}

/* If state == 0: func_800322A8(rec, 0x11, 0), state++. */
void func_80108BE8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x11, 0);
        arg0->state++;
    }
}

/* If state == 0: func_800322A8(rec, 0x12, 0), state++. */
void func_80108C34(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x12, 0);
        arg0->state++;
    }
}

/* If state == 0: func_800322A8(rec, 0x13, 0), state++. */
void func_80108C80(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x13, 0);
        arg0->state++;
    }
}

/* Calls D_8010E8E0[f09](rec). If f0D == 0: func_80030150(rec +0x1C, rec pos), func_80032488(rec). Then func_801089A4(rec). */
void func_80108CCC(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E8E0[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values); /* PS1-layout: three words from 0x1C */
        func_80032488(arg0);
    }
    func_801089A4(arg0);
}

/* If f08 == 0: func_80108AEC(rec). Then func_80108CCC(rec), func_8002C8CC(rec, 0x32, 0x2AB, 0). */
void func_80108D3C(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80108AEC((StgRec *)h);
    }
    func_80108CCC((StgRec *)h);
    func_8002C8CC((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

/* Calls D_8010E8FC[f08](rec); then func_8002D320(f88, 0x110010, func_8002D404(0, 0x33, 0x37, 5)) and func_8002D320(f88, 0x130012, func_8002D404(0, 0x33, 0x37, 5)). */
void func_80108D94(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8010E8FC[arg0->f08])(arg0);
    func_8002D320(arg0->f88, 0x110010, func_8002D404(0, 0x33, 0x37, 5));
    func_8002D320(arg0->f88, 0x130012, func_8002D404(0, 0x33, 0x37, 5));
}

/* Init: the halfword at +0x4E0 = 2; f10 = address of D_8010E8F0; f54, f58, f44, f48, f6E, fB0, fB2, f78, f09 = 0; f00 |= 2; the halfword at +0x4EA = f56; func_8002F9C4(rec, 0); f158 = 0x02000200; the word at +0x15C = 0x42100200; func_800322A8(rec, 0, 0); f08++. */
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

/* fAD = the byte at +0xAC. Copies pos, fix and rot to pos2, fix2 and rot2. If the halfword at +0x4E0 has mask 0x02: func_801093EC(rec). Calls D_8010E908[f09](rec). Then if fAD != the byte at +0xAC: func_800322A8(rec, the byte at +0xAC, 0); else func_80032488(rec). If f00 mask 0x02 is set: func_8002C8CC(rec, 0x32, 0x2AB, 0). If the halfword at +0x4E0 has mask 0x04 clear: func_80051B68(rec, 1, -1, 0). */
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

/* Hands the record `rec` back to the 0x5A4-byte actor pool at D_800C3580: one call of func_8003187C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80109028(StgRec *rec) {
    func_8003187C((u8 *)rec);
}

/* Runs the state handler of a stage record: calls the function that the table D_8010E910 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80109048(StgRec *obj) {
    PS1_FN(StgFn, D_8010E910[obj->state])(obj);
}

/* fAC = 0; the halfword at +0x4E8 = D_8010E91C[rand() & 0xF]; state++. */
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

/* The halfword at +0x4E8 -= 1; if it is 0: fAC = 9, state++. */
void func_801090D0(StgRec *arg0) {
    u16 temp_v0;

    temp_v0 = *(u16 *)&arg0->f4E0[8] /* PS1-layout */ - 1;
    *(u16 *)&arg0->f4E0[8] = temp_v0; /* PS1-layout */
    if (((u32)temp_v0 << 0x10) == 0) {
        arg0->fAC = 9;
        arg0->state = arg0->state + 1;
    }
}

/* If fA7 < 0: state = 0. */
void func_80109104(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

/* Calls D_8010E92C[the byte at +0x4E3](rec). */
void func_80109120(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E92C[arg0->f4E0[3]])(arg0);
}

/* The byte at +0x4E2 = fAC; fAC = 0; the byte at +0x4E3++; the halfword at +0x4E4 = f56; the halfword at +0x4E6 = |func_80031BEC(rec pos, D_800B51C4, f56, 0x800)| >> 3; func_80063BC8(rec pos, 0, 0, f0C). */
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

/* f56 = (f56 + func_80031BEC(rec pos, D_800B51C4, f56, the halfword at +0x4E6)) & 0xFFF. If D_80098A58 mask 0x200000 is set: fAC = 9, the byte at +0x4E3++. If D_800987B0[0] == 0: the byte at +0x4E3 = 3, fAC = 0, the halfword at +0x4E0 &= 0xFFFB. */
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

/* f56 = (f56 + func_80031BEC(rec pos, D_800B51C4, f56, the halfword at +0x4E6)) & 0xFFF. If fA7 < 0: fAC = 0, the byte at +0x4E3 -= 1. If D_800987B0[0] == 0: the byte at +0x4E3 = 3, fAC = 0, the halfword at +0x4E0 &= 0xFFFB. */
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

/* d = func_80031D5C(the halfword at +0x4E4, f56, the halfword at +0x4E6). If (d << 16) == 0 or Sce_flag_test(0x4E) != 0: f09 = 1, fAC = the byte at +0x4E2, the halfword at +0x4E0 |= 2, return. Else f56 = (f56 + d) & 0xFFF. */
void func_80109358(StgRec *arg0) {
    s32 temp_v0;
    u32 temp_a0;
    u32 flags;
    /* u16 kept: widening `pos` to u32/s32 gives 1 differing line (formlint) */
    u16 pos;

    temp_v0 = func_80031D5C(*(s16 *)&arg0->f4E0[4] /* PS1-layout */, arg0->f56, *(s16 *)&arg0->f4E0[6] /* PS1-layout */);
    if ((((u32)temp_v0 << 0x10) == 0) || (Sce_flag_test(0x4EU) != 0)) {
        temp_a0 = arg0->f4E0[2];
        flags = *(u16 *)&arg0->f4E0[0]; /* PS1-layout */
        arg0->f09 = 1;
        arg0->fAC = temp_a0;
        *(u16 *)&arg0->f4E0[0] = flags | 2; /* PS1-layout */
        return;
    }
    pos = arg0->f56;
    arg0->f56 = ((pos + temp_v0) & 0xFFF);
}

/* If D_800B5334 == arg0: obj = the record at D_800B5334; obj f09 = 1, the byte at +0x4E3 = 0, the halfword at +0x4E0 = (it | 4) & 0xFFFD. */
void func_801093EC(s32 arg0) {
    StgRec *obj;

    obj = PS1_P(StgRec, D_800B5334);
    if (D_800B5334 == arg0) {
        obj->f09 = 1;
        obj->f4E0[3] = 0;
        *(u16 *)&obj->f4E0[0] = (u16)((*(u16 *)&obj->f4E0[0] | 4) & 0xFFFD); /* PS1-layout */
    }
}

/* D_80113EB0 = 0; func_8002D320(f88, 0x110010, func_8002D404(the byte at the address in D_80113EAC, 0x33, 0x37, 5)). */
void func_80109420(StgRec *arg0) {
    D_80113EB0 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_80113EAC), 0x33, 0x37, 5));
}

/* D_80113EB8 = 0; func_8002D320(f88, 0x130012, func_8002D404(the byte at the address in D_80113EB4, 0x33, 0x37, 5)). */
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

/* Two 6-byte entry lists, read through the addresses in D_80113EBC and D_80113EC0. For each: if the entry byte at +0 != 0xFF, its halfword at +0 == the halfword at +8 of D_800C4C48 and its halfword at +2 == D_800C4C64 (the word at +0x1C): D_80113EAC (list 1) or D_80113EB4 (list 2) = D_8010E990[f4] or D_8010E9A0[f4]; calls func_80109420(rec) (list 1) or func_8010947C(rec) (list 2); the list address += 6. Then func_801094D8(rec). */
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
/* f00 |= 2; func_8002F9C4(rec, 0). If D_800C4C49 == 0x48: D_80113EBC = address of D_8010E9B0, D_80113EC0 = address of D_8010E9D0; else D_80113EBC = address of D_8010EA14, D_80113EC0 = address of D_8010EA28. f158 = 0x02000200; the word at +0x15C = 0x42100200; f08++. */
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

/* If state == 0: func_800322A8(rec, 1, 0), state++. */
void func_801097F8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

/* If state == 0: func_800322A8(rec, 2, 0), state++. Then func_8002FEA4(rec, 0x3D, 0, 0). */
void func_80109844(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state++;
    }
    func_8002FEA4((u8 *)arg0, 0x3D, 0, 0);
}

/* If state == 0: func_800322A8(rec, 3, 0), state++. */
void func_801098A4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->state++;
    }
}

/* If state == 0: func_800322A8(rec, 4, 0), state++. */
void func_801098F0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 4, 0);
        arg0->state++;
    }
}

/* If state == 0: func_800322A8(rec, 5, 0), state++. */
void func_8010993C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->state++;
    }
}
