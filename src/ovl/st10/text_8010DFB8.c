#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "objhdr.h"
#include "mojislot.h"
extern s8 Game_stage[];
void func_8001EC0C(void);
void func_8001F070(void);
void Stg_leash_obj_hover(StgRec *);
extern u8 D_80110054[];
extern u8 D_80110084[];
void func_8001DF10(void *);
extern u8 D_8011005C[];
void func_80031988(u8 *arg0);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_8010A518(void *arg0);
void func_80031824(u8 *arg0);
extern u8 D_8010F048[];
extern u8 D_8010F1D4[];
extern u8 D_8010F1F0[];
extern u8 D_8010F2AC[];
extern u8 D_8010F2EC[];
extern u8 D_8010F2F0[];
void func_801002EC(void);
void func_80100838(TitleCtl *h);
void func_80100840(TitleCtl *h);
void func_80100894(TitleCtl *h);
void func_801008E8(TitleCtl *h);
void func_8010093C(TitleCtl *h);
extern u8 D_80110064[];
void func_80100944(TitleCtl *h);
extern u8 D_8011008C[];
void func_80100990(TitleCtl *h);
extern u8 D_8011006C[];
void func_801009DC(TitleCtl *h);
void func_80100A28(TitleCtl *h);
extern u8 D_80110074[];
void func_80100A44(TitleCtl *h);
extern u8 D_8011007C[];
void func_80100A90(TitleCtl *h);
s32 Stg_flag_1FF_set_areas_2_3(TitleCtl *h);
s32 Stg_flag_1FF_set_areas_4_5(TitleCtl *h);
extern u32 D_80110138[];
void func_80100BD4(StgRec *arg0);
void func_80100E38(StgHdlRec *arg0);
void func_80100E60(StgHdlRec *arg0);
void func_80101178(StgHdlRec *arg0);
void Stg_actor_shadow_release(u8 *arg0);
extern u32 D_80114424[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 D_80114454[];
void Stg_idle_run(StgRec *arg0);
extern u8 D_80114464[][16];
s32 func_80104C00(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 D_801144A4[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 D_80114510[][16];
extern u8 D_801144D0[];
s32 Stg_near_walk_anim(u8);
extern u8 D_80114530[];
void Stg_near_mode1_pick(StgRec *arg0);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *arg0);
void Stg_near_mode1_wait(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *arg0);
void Stg_near_mode1_leg_end_turn(StgRec *arg0);
void Stg_near_mode1_action_start(StgRec *arg0);
void Stg_near_mode1_action_wait(StgRec *arg0);
void Stg_near_mode1_turn_home(StgRec *arg0);
void Stg_near_mode1_blocked_wait(StgRec *arg0);
void Stg_near_mode1_anim_wait(StgRec *arg0);
extern u32 D_80114540[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 D_8011456C[][16];
extern u8 D_8011455C[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 D_8011459C[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 D_80114608[];
void Stg_near_mode4_run(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 D_80114618[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 D_80114624[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 D_8011463C[];
void Stg_near_mode7_run(StgRec *arg0);
u32 func_8003A13C(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 D_80114650[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
s32 func_80104C00(s32 arg0);
extern u8 D_801143A8[];
extern u32 D_8011465C[];
void func_80104D48(ObjHdr *arg0);
void func_80105068(StgRec *arg0);
void func_80105C84(u8 *arg0, u8 arg1);
void func_80105CA4(u8 *arg0, u8 arg1);
extern u32 D_80114684[];
void Stg_npc_rise_away_run(ObjHdr *arg0);
void func_801065FC(u8 *arg0);
void func_80107B88(u8 *arg0);
void Stg_leash_obj_wander(StgRec *arg0);
void Stg_leash_obj_release(StgRec *arg0);
void Stg_leash_obj_pick_wander(StgRec *arg0);
void func_80108C48(StgRec *arg0);
void func_8010924C(StgRec *arg0);
extern u32 D_8011489C[];
void func_80109A6C(ObjHdr *arg0);
void func_8010A2C8(StgRec *arg0);
void func_8010A2D0(StgRec *arg0);
void func_8010A2F4(StgRec *arg0);
void func_8010A324(StgRec *arg0);
void func_8010A32C(StgRec *arg0);
void func_8010A380(StgRec *arg0);
void func_8010A3A0(StgRec *arg0);
extern u32 D_801148C0[];
void Stg_sprite_drop_run(ObjHdr *arg0);
void func_8010AB98(StgRec *arg0, StgFx *arg1);
void func_8010ABD8(StgRec *arg0, StgFx *arg1);
extern u32 D_801148E8[];
void func_8010B760(ObjHdr *arg0);
void func_8010BD78(StgRec *arg0);
void func_8010BD80(StgRec *arg0);
extern u32 D_80114920[];
void func_8010C05C(StgRec *arg0);
void Stg_flag_681_set(u8 arg0, u8 arg1);
extern u32 D_8011494C[];
void Stg_award_a_run(ObjHdr *arg0);
void func_80031A4C(u8 *);
void Stg_award_a_end(StgRec *arg0);
extern u32 D_80114964[];
void Stg_award_a_state_run(StgRec *arg0);
void Stg_award_b_end(StgRec *arg0);
s32 func_80042238(u8 *);
void func_80042314(u8 *);
extern u32 D_80114A10[];
extern u32 D_80114A50[];

/* Switch on f09 (pl is Player_work).
 * Case 0: when func_80042238(pl) is nonzero: pl->kind = 3, pl->f09 = 0, the word at pl+0xC = 0, f09++.
 * Case 1: pl->f448 = 0x34, state = 0, f09++.
 * Case 2: when state is 0x11 or more: state = 0, f00 &= 0xFD, f09++; otherwise state++.
 * Case 3: when pl->fA7 is negative: func_8005C150(2, 0, D_80114A50[f03], 0); when f03 is 0: f00 |= 2 and f38 = (pl pos.x, pos.y - 0xC8, pos.z); then f09++.
 * Case 4: when D_80098A58 has mask 0x08000000: when f03 is 0, the 8 words at 0x18 are set (words 0, 2, 4 = 0x1000, the other five 0) and ScaleMatrix(m, (0x400, 0x400, 0x400)), RotMatrixZ(0, m), RotMatrixY(state << 4, m), RotMatrixX(0, m) follow; then, whether or not f03 was 0, state += 0xA. Otherwise (mask clear): when f03 is 0, pl->f448 = 0x35 and f09++, otherwise f09 = 0xA; f00 &= 0xFD.
 * Case 5: when pl->fA7 is negative: f09 = 0xA.
 * Case 10: func_8001DA8C(D_80114A10[f03]); func_80042314(pl); pl->f184 = 0; pl->f00 |= 2; func_80031A4C(obj). */
void func_8010DFB8(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    VECTOR sc;
    u32 *m;

    switch (obj->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            *(u32 *)((u8 *)pl + 0xC) = 0 /* PS1-layout */;
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 1:
        pl->f448 = 0x34;
        obj->state = 0;
        obj->f09 = obj->f09 + 1;
        break;
    case 2:
        if (obj->state >= 0x11U) {
            /* f09 and f00 are read into locals first so the loads come in the original's order (f09, then f00) */
            u8 n = obj->f09 + 1;
            u8 fl = obj->f00;
            obj->state = 0;
            obj->f00 = fl & 0xFD;
            obj->f09 = n;
        } else {
            obj->state = obj->state + 1;
        }
        break;
    case 3:
        if (pl->fA7 < 0) {
            func_8005C150(2, 0, D_80114A50[obj->f03], 0);
            if (obj->f03 == 0) {
                obj->f00 |= 2;
                obj->f38.x = pl->pos.x;
                obj->f38.y = pl->pos.y - 0xC8;
                obj->f38.z = pl->pos.z;
            }
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 4:
        if (D_80098A58 & 0x08000000) {
            if (obj->f03 == 0) {
                m = (u32 *)((u8 *)obj + 0x18) /* PS1-layout */;
                /* the matrix is cleared as eight words in this order (0, 2, 4, 1, 3, 5, 6, 7): typed MATRIX halfword stores change 24 listing lines and shrink the function by 16 bytes */
                m[0] = 0x1000;
                m[2] = 0x1000;
                m[4] = 0x1000;
                m[1] = 0;
                m[3] = 0;
                m[5] = 0;
                m[6] = 0;
                m[7] = 0;
                sc.vz = 0x400;
                sc.vy = 0x400;
                sc.vx = 0x400;
                ScaleMatrix((MATRIX *)m, &sc);
                RotMatrixZ(0, (MATRIX *)m);
                RotMatrixY((u32)obj->state << 4, (MATRIX *)m);
                RotMatrixX(0, (MATRIX *)m);
            }
            obj->state = obj->state + 0xA;
        } else {
            if (obj->f03 == 0) {
                pl->f448 = 0x35;
                obj->f09 = obj->f09 + 1;
            } else {
                obj->f09 = 0xA;
            }
            obj->f00 &= 0xFD;
        }
        break;
    case 5:
        if (pl->fA7 < 0) {
            obj->f09 = 0xA;
        }
        break;
    case 10:
        func_8001DA8C(D_80114A10[obj->f03]);
        func_80042314((u8 *)pl);
        pl->f184 = 0;
        pl->f00 |= 2;
        func_80031A4C((u8 *)obj);
        break;
    }
}

/* f22 = (halfword at scratchpad 0x2 << 3) & 0x60. */
void func_8010E248(StgFx *fx) {
    u32 t = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
    t = t << 3;
    fx->f22 = t & 0x60;
}

extern u32 D_80114A60[];
extern u32 D_80114A70[];

/* Calls D_80114A60[f03](obj) when f0D is 0, otherwise D_80114A70[f03](obj). */
void func_8010E264(ObjHdr *obj) {
    if (((StgRec *)obj)->f0D == 0) {
        PS1_FN(StgFn, D_80114A60[((StgRec *)obj)->f03])((StgRec *)obj);
    } else {
        PS1_FN(StgFn, D_80114A70[((StgRec *)obj)->f03])((StgRec *)obj);
    }
}

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))
/* Step of a short-lived spark effect record (called by the pool dispatcher func_800172F4 once a frame): every 4th count of its age (f09 below 7) it takes a free record
 * (func_80031618) and copies its position words, colour (f0C) and owner bytes into it as a kind-3 trail record living 8 frames (f0E) with the fixed colour words
 * 0x3D48004E / 0x2E404040, a start brightness of 0x20 and a size of 1 or 2; the age advances by 0 or 1 a frame, and at 7 the record frees itself (func_80031988).
 * The same function as st05's func_8012CC84 (identical asm: tools/families.py). */
void func_8010E2D0(StgRec *rec) {
    StgFx *child;
    u32 age = FX(rec)->f09; /* frames the record has lived (f09) */

    if (age < 7) {
        if ((age & 3) == 0) {
            child = (StgFx *)func_80031618();
            if (child != NULL) {
                child->kind = 3;
                child->f2 = FX(rec)->f2;
                child->f3 = FX(rec)->f3;
                child->f0C = FX(rec)->f0C;
                child->f0D = 1;
                child->f0E = 8;
                child->f20 = FX(rec)->f20;
                child->f1C = FX(rec)->f1C;
                child->f1E = FX(rec)->f1E;
                child->f14 = 0x3D48004E;
                child->f18 = 0x2E404040;
                child->f22 = 0x20;
                child->f23 = 0;
                child->f24 = (rand() & 1) + 1;
            }
        }
        FX(rec)->f09 += rand() & 1;
    } else {
        func_80031988((u8 *)rec);
    }
}

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))
/* A third spark step with a life count (f0E, a signed byte of frames left; an odd/even count picks the drift): while it is above 0, every 3rd count the brightness f22 (below 0x80) rises by 0x20;
 * the position words f1C and f20 each drift by a random 0 or 1, f1E falls by 1 or 2 (the count's parity) plus a random 0 or 1, and on an even count the size f24 grows by 1; the word f18 steps by -0x20202
 * and the count falls by 1. At 0 or below the record frees itself (func_80031988).
 * The same function as st05's func_8012CD7C (identical asm: tools/families.py). */
void func_8010E3C8(StgRec *rec) {
    s8 life = FX(rec)->f0E; /* signed byte local: an s32 gives 300 B (9 differing lines) instead of 316 B */

    if (life > 0) {
        if (life % 3 == 0 && FX(rec)->f22 < 0x80) {
            FX(rec)->f22 += 0x20;
        }
        FX(rec)->f1C += rand() & 1;
        FX(rec)->f20 += rand() & 1;
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f1E -= 2 + (rand() & 1);
        } else {
            FX(rec)->f1E -= 1 + (rand() & 1);
        }
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f24 += 1;
        }
        FX(rec)->f18 += 0xFFFDFDFE;
        FX(rec)->f0E--;
    } else {
        func_80031988((u8 *)rec);
    }
}

/* The same step with a longer life (age below 0x30, a trail record every 16th count): the new kind-3 record lives 0x10 frames, its position is the parent's plus a random
 * 0..3 on each axis, its size is 2 or 3, and the age advances by 0..3 a frame.
 * The same function as st05's func_8012CEB8 (identical asm: tools/families.py). */
void func_8010E504(StgRec *rec) {
    StgFx *child;
    s32 r;
    u32 age = FX(rec)->f09; /* frames the record has lived (f09) */

    if (age < 0x30) {
        if ((age & 0xF) == 0) {
            child = (StgFx *)func_80031618();
            if (child != NULL) {
                child->kind = 3;
                child->f2 = FX(rec)->f2;
                child->f3 = FX(rec)->f3;
                child->f0C = FX(rec)->f0C;
                child->f0D = 1;
                child->f0E = 0x10;
                child->f20 = FX(rec)->f20 + (rand() & 3);
                child->f1C = FX(rec)->f1C + (rand() & 3);
                r = rand();
                child->f1E = FX(rec)->f1E + (r & 3);
                child->f14 = 0x3D48004E;
                child->f18 = 0x2E404040;
                child->f22 = 0x20;
                child->f23 = 0;
                child->f24 = (rand() & 1) + 2;
            }
        }
        FX(rec)->f09 += rand() & 3;
    } else {
        func_80031988((u8 *)rec);
    }
}

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))
/* Step of a kind-3 trail record: f0E is its remaining life in frames. While it is above 0, every frame the position words f1C and f20 drift by a random 0 or 1 and f1E falls by
 * 1 or 2 plus a random 0 or 1 (2 on even lives, 1 on odd); on every 6th life (life % 6 == 0) the brightness f22 first grows by 0x20 while it is below 0x80; the size f24 grows on
 * even lives, the colour word f18 goes darker by 0x20202 and the life counts down. At 0 the record frees itself (func_80031988).
 * The same function as st05's func_8012CFDC (identical asm: tools/families.py). */
void func_8010E628(StgRec *rec) {
    s8 life = FX(rec)->f0E; /* signed byte: the sign test and the `% 6` narrow to a byte in the original (s32 gives 304 B) */

    if (life > 0) {
        if (life % 6 == 0 && FX(rec)->f22 < 0x80) {
            FX(rec)->f22 += 0x20;
        }
        FX(rec)->f1C += rand() & 1;
        FX(rec)->f20 += rand() & 1;
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f1E += -2 - (rand() & 1);
        } else {
            FX(rec)->f1E += -1 - (rand() & 1);
        }
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f24 += 1;
        }
        FX(rec)->f18 += -0x20202;
        FX(rec)->f0E--;
    } else {
        func_80031988((u8 *)rec);
    }
}

/* Type 2 emitter of the puff effect, a continuous one: it runs only while f0F is 1 and never frees itself. When (f09 & 7) == 0 it starts a
 * type-2 particle (life 0x31..0x40, position spread back by 0..0x7F on X and Z, size 0xDC..0x11B, f0F copied); f09 advances by 0..3 a frame.
 * Same asm as st05's func_8012D11C. */
void Stg_puff_emit_continuous(StgRec *rec) {
    StgFx *emitter = (StgFx *)rec;
    StgFx *child;

    if (emitter->f0F == 1) {
        if (!(emitter->f09 & 7)) {
            child = (StgFx *)func_80031618();
            if (child != NULL) {
                child->kind = 3;
                child->f2 = emitter->f2;
                child->f3 = emitter->f3;
                child->f0C = emitter->f0C; /* f0C copied before the f0D store: store order kept for the match */
                child->f0D = 1;
                child->f0E = 0x40 - (rand() & 0xF);
                child->f0F = emitter->f0F;
                child->f1C = emitter->f1C - (rand() & 0x7F);
                child->f20 = emitter->f20 - (rand() & 0x7F);
                child->f1E = emitter->f1E; /* f1E before f14/f18: store order kept for the match */
                child->f14 = 0x3D48004E;
                child->f18 = 0x2E404040;
                child->f22 = 0x20;
                child->f23 = 0;
                child->f24 = (rand() & 0x3F) + 0xDC;
            }
        }
        emitter->f09 += rand() & 3;
    }
}

/* The record Stg_puff_particle_fast steps (a rising puff particle, st0b func_8011408C; PS1-layout, 0x26 bytes seen): a life counter at 0xE, a word at 0x18 and four halfwords at 0x1C..0x24. */
typedef struct {
    u8 pad00[0x0E];
    s8 life;    /* 0x0E */
    u8 pad0F[0x09];
    s32 f18;    /* 0x18 */
    u16 f1C;    /* 0x1C */
    u16 f1E;    /* 0x1E */
    u16 f20;    /* 0x20 */
    u8 pad22[2];
    u16 f24;    /* 0x24 */
} Stg114Debris;
PS1_LAYOUT(Stg114Debris, 0x28);
/* Type 2 particle of the puff effect, a fast riser: while its life is above 0, f1C and f20 drift back by 0..7 and f1E falls by 0xA..0x11 a frame
 * (it rises: negative Y is up); the size f24 grows by 2, the colour word f18 steps by 0xFFFEFEFF and the life counts down. At 0 the record frees
 * itself (func_80031988). Same asm as st05's func_8012D244. */
void Stg_puff_particle_fast(StgRec *rec) {
    Stg114Debris *puff = (Stg114Debris *)rec; /* PS1-layout */

    if (puff->life > 0) {
        puff->f1C = puff->f1C - (rand() & 7);
        puff->f20 = puff->f20 - (rand() & 7);
        puff->f1E = (u16)(puff->f1E - 0xA) - (rand() & 7); /* the narrow cast of the first step keeps cc1 from folding 0xA into the random term */
        puff->life--;
        puff->f24 += 2;
        puff->f18 += 0xFFFEFEFF;
        return;
    }
    func_80031988((u8 *)rec);
}

/* Type 3 emitter of the puff effect, a burst: while its age f09 is below 7, when (f09 & 3) == 0 it starts a type-3 particle (life its own f0E less
 * 0..0xF, rise speed f0F copied, position spread back by 0..0x3F on X and Z, size 0xA0..0xBF); the age advances by 0 or 1 a frame, and at 7 the
 * record frees itself (func_80031988). Same asm as st05's func_8012D2F4. */
void Stg_puff_emit_burst(StgRec *rec) {
    StgFx *child; /* every use of rec is cast: a StgFx * local copy of it lands in s2 (308 B, 17 differing lines) */

    if (((StgFx *)rec)->f09 < 7U) {
        if (!(((StgFx *)rec)->f09 & 3)) {
            child = (StgFx *)func_80031618();
            if (child != NULL) {
                child->kind = 3;
                child->f2 = ((StgFx *)rec)->f2;
                child->f3 = ((StgFx *)rec)->f3;
                child->f0C = ((StgFx *)rec)->f0C; /* f0C copied before the f0D store: store order kept for the match */
                child->f0D = 1;
                child->f0E = ((StgFx *)rec)->f0E - (rand() & 0xF);
                child->f0F = ((StgFx *)rec)->f0F;
                child->f1C = ((StgFx *)rec)->f1C - (rand() & 0x3F);
                child->f20 = ((StgFx *)rec)->f20 - (rand() & 0x3F);
                child->f1E = ((StgFx *)rec)->f1E;
                child->f14 = 0x3D48004E;
                child->f18 = 0x2E404040;
                child->f22 = 0x20;
                child->f23 = 0;
                child->f24 = (rand() & 0x1F) + 0xA0;
            }
        }
        ((StgFx *)rec)->f09 += rand() & 1;
        return;
    }
    func_80031988((u8 *)rec);
}

/* Type 3 particle of the puff effect: while its life f0E is above 0, f1C and f20 drift back by 0..3 and f1E falls by the rise speed f0F plus
 * 0..3 (it rises: negative Y is up); the size f24 grows by 2, f18 steps by 0xFFFEFEFF and the life counts down. At 0 it frees itself
 * (func_80031988). Same asm as st05's func_8012D420. */
void Stg_puff_particle_burst(StgRec *rec) {
    if (*(s8 *)&((StgFx *)rec)->f0E > 0) {
        ((StgFx *)rec)->f1C = ((StgFx *)rec)->f1C - (rand() & 3);
        ((StgFx *)rec)->f20 = ((StgFx *)rec)->f20 - (rand() & 3);
        ((StgFx *)rec)->f1E = ((StgFx *)rec)->f1E - (((StgFx *)rec)->f0F + (rand() & 3));
        ((StgFx *)rec)->f0E--;
        ((StgFx *)rec)->f24 += 2;
        ((StgFx *)rec)->f18 += 0xFFFEFEFF;
        return;
    }
    func_80031988((u8 *)rec);
}

extern u32 D_80114A80[];

/* Runs the state handler of a stage record: calls the function that the table D_80114A80 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010EB28(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80114A80[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st10/nonmatchings/text_8010DFB8", D_801002D0);

INCLUDE_RODATA("asm/us/ovl/st10/nonmatchings/text_8010DFB8", D_801002D4);
