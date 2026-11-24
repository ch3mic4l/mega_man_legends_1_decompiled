#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "scene.h"
#include "actorhelpers.h"
extern u8 D_80122060[];
extern u8 D_80122074[];
extern u8 D_80121AA8[];
void Actor_pose_build_yxz(u8 *arg0);
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
void St17_step_cursor_effect_group(u8 *arg0);
void func_8010534C(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Stg_fx_spawn_kind5_at_pos(void *arg0);
void func_800319F4(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80100704(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011AEA4[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void func_80100760(StgRec *arg0);
void func_80100768(StgRec *arg0);
void func_80100770(StgRec *arg0);
extern u32 D_8011AEE4[];
void func_8010093C(ObjHdr *arg0);
void func_80101D04(StgRec89 *arg0, s32 arg1);
extern u32 D_8011AF14[];
void Stg_spark_class_run(ObjHdr *arg0);
extern u32 D_8011B028[];
void func_80102FD8(ObjHdr *arg0);
void Stg_particle_start(StgRec *arg0);
void func_8010532C(StgRec *arg0);
extern u32 D_8011B0AC[];
void func_8010534C(StgRec *arg0);
void Stg_particle_emitter_run(ObjHdr *h);
extern u32 D_8011B4FC[];
void St17_effect_rows_run(ObjHdr *arg0);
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
void func_8010919C(void *arg0, StgInitA *arg1, s32 arg2);
void func_801091C4(void *arg0, StgInitB *arg1, s32 arg2);
/* A message-script record (PS1-layout): two halfwords at the start, then the script cursors that func_8010919C / func_801091C4 set up. */
typedef struct {
    s16 f00;        /* 0x00 */
    s16 f02;        /* 0x02 */
    u8 pad4[0x10];
} StgMsgCur;
PS1_LAYOUT(StgMsgCur, 0x14);
/* Sequencer on f09, driven by the scene record (scene_rec: its f09 and f10 are tested) and the cursor record (cursor). A = func_8010919C(rec, cursor, n), B = func_801091C4(rec, cursor, n); step = f09++.
 * 0: fA4 == 0xE: fAD = 0xFF, cursor f02 = 0xE, step.
 * 1: fAD = 0xFF; scene f09 == 0, scene f10: 0x14 B(1); 0x28 B(0xB); 0x5F B(0); 0x78 A(1) B(0xA); 0x8C B(1); 0x96 B(0xA); 0xC8 B(1); 0xDC A(3) B(2) step.
 * 2: scene f09 == 1, f10 == 1: fAC = 0xA, f02 = 0, A(2), B(6), step.
 * 3: fA7 == -1: cursor f00 counts up to 0x1E, then f00 = 0 and step.
 * 4: fAC = 0xB, f02 = 0, A(0), B(0xB), step.
 * 5: scene f09 == 2, f10: 10 A(8) B(4); 25 B(0xB); 48 B(4). Scene f09 == 4, f10 == 1: fAC = 0xC, f02 = 0, A(2), B(0xC), step.
 * 6: fAD = 0xFF; f00 counts up to 0xA, then A(4), f00 = 0, step.
 * 7: scene f09 == 4, f10: 0x19 B(1); 0x37 B(0xC); 0x55 A(2) B(5); 0x7D B(0xC); 0xC3 B(1). Scene f09 == 5, f10 == 1: fAC = 0xD, f02 = 0, A(5), B(7), step.
 * 8: fA4 == 0xE: fAD = 0xFF, f02 = 0xE, A(7), B(0xD), step.
 * 9: fAD = 0xFF; scene f10: 0x32 A(5) B(7); 0x3C B(0xD); 0x64 B(7); 0x78 A(7) B(0xD) step.
 * 10: fA4 == 0x20: fAD = 0xFF, f02 = 0x20, step.
 * 11: fAD = 0xFF; scene f10 0xAA: A(5) B(7); 0xC8: A(7) B(0xD) step.
 * 12: scene f10 == 0xF3: A(5), B(8). */
void St17_step_multi_phase_scene_actor(StgRec *obj, void *scene, void *cur) {
    StgRec *scene_rec = (StgRec *)scene; /* main's scene record, read through the record view */
    StgMsgCur *cursor = (StgMsgCur *)cur;
    /* unused frame slot shared with the sibling functions func_80106EE4, func_80107330, func_801074B8 (in this unit): the same 48 B frame, registers saved at sp+32/36/40, unused local area sp+16..31, sp+44..47 */
    s32 pad[4]; /* unused, matching only: the original frame is 0x10 bytes larger */
    s32 temp; /* the counter as compared; cnt below is its narrow copy that is stored back +1 (the plain single local compiles differently) */
    s16 cnt;

    switch (obj->f09) {
    case 0:
        if (obj->fA4 == 0xE) {
            obj->fAD = 0xFF;
            cursor->f02 = 0xE;
            goto step;
        }
        break;
    case 1:
        obj->fAD = 0xFF;
        if (scene_rec->f09 == 0) {
            switch (scene_rec->f10) {
            case 0x14:
                func_801091C4(obj, (StgInitB *)cursor, 1);
                break;
            case 0x28:
                func_801091C4(obj, (StgInitB *)cursor, 0xB);
                break;
            case 0x5F:
                func_801091C4(obj, (StgInitB *)cursor, 0);
                break;
            case 0x78:
                func_8010919C(obj, (StgInitA *)cursor, 1);
                func_801091C4(obj, (StgInitB *)cursor, 0xA);
                break;
            case 0x8C:
                func_801091C4(obj, (StgInitB *)cursor, 1);
                break;
            case 0x96:
                func_801091C4(obj, (StgInitB *)cursor, 0xA);
                break;
            case 0xC8:
                func_801091C4(obj, (StgInitB *)cursor, 1);
                break;
            case 0xDC:
                func_8010919C(obj, (StgInitA *)cursor, 3);
                func_801091C4(obj, (StgInitB *)cursor, 2);
                goto step;
            }
        }
        break;
    case 2:
        if (scene_rec->f09 == 1 && scene_rec->f10 == 1) {
            obj->fAC = 0xA;
            cursor->f02 = 0;
            func_8010919C(obj, (StgInitA *)cursor, 2);
            func_801091C4(obj, (StgInitB *)cursor, 6);
            goto step;
        }
        break;
    case 3:
        if (obj->fA7 == -1) {
            temp = cursor->f00;
            cnt = temp;
            if (temp < 0x1E) {
                goto store_cnt;
            }
            cursor->f00 = 0;
            goto step;
        }
        break;
    case 4:
        obj->fAC = 0xB;
        cursor->f02 = 0;
        func_8010919C(obj, (StgInitA *)cursor, 0);
        func_801091C4(obj, (StgInitB *)cursor, 0xB);
        goto step;
    case 5:
        if (scene_rec->f09 == 2) {
            switch (scene_rec->f10) {
            case 10:
                func_8010919C(obj, (StgInitA *)cursor, 8);
                func_801091C4(obj, (StgInitB *)cursor, 4);
                break;
            case 25:
                func_801091C4(obj, (StgInitB *)cursor, 0xB);
                break;
            case 48:
                func_801091C4(obj, (StgInitB *)cursor, 4);
                break;
            }
        } else if (scene_rec->f09 == 4) {
            if (scene_rec->f10 == 1) {
                obj->fAC = 0xC;
                cursor->f02 = 0;
                func_8010919C(obj, (StgInitA *)cursor, 2);
                func_801091C4(obj, (StgInitB *)cursor, 0xC);
                goto step;
            }
        }
        break;
    case 6:
        obj->fAD = 0xFF;
        temp = cursor->f00;
        cnt = temp;
        if (temp < 0xA) {
store_cnt:
            cursor->f00 = cnt + 1;
            break;
        }
        func_8010919C(obj, (StgInitA *)cursor, 4);
        cursor->f00 = 0;
        goto step;
    case 7:
        if (scene_rec->f09 == 4) {
            switch (scene_rec->f10) {
            case 0x19:
                func_801091C4(obj, (StgInitB *)cursor, 1);
                break;
            case 0x37:
                func_801091C4(obj, (StgInitB *)cursor, 0xC);
                break;
            case 0x55:
                func_8010919C(obj, (StgInitA *)cursor, 2);
                func_801091C4(obj, (StgInitB *)cursor, 5);
                break;
            case 0x7D:
                func_801091C4(obj, (StgInitB *)cursor, 0xC);
                break;
            case 0xC3:
                func_801091C4(obj, (StgInitB *)cursor, 1);
                break;
            }
        } else if (scene_rec->f09 == 5) {
            if (scene_rec->f10 == 1) {
                obj->fAC = 0xD;
                cursor->f02 = 0;
                func_8010919C(obj, (StgInitA *)cursor, 5);
                func_801091C4(obj, (StgInitB *)cursor, 7);
                goto step;
            }
        }
        break;
    case 8:
        if (obj->fA4 == 0xE) {
            obj->fAD = 0xFF;
            cursor->f02 = 0xE;
            /* the same two calls as case 9 / 0x78 and case 11 / 0xC8, repeated per arm: a goto into one of them changes the call setup */
            func_8010919C(obj, (StgInitA *)cursor, 7);
            func_801091C4(obj, (StgInitB *)cursor, 0xD);
            goto step;
        }
        break;
    case 9:
        obj->fAD = 0xFF;
        switch (scene_rec->f10) {
        case 0x32:
            func_8010919C(obj, (StgInitA *)cursor, 5);
            func_801091C4(obj, (StgInitB *)cursor, 7);
            break;
        case 0x3C:
            func_801091C4(obj, (StgInitB *)cursor, 0xD);
            break;
        case 0x64:
            func_801091C4(obj, (StgInitB *)cursor, 7);
            break;
        case 0x78:
            func_8010919C(obj, (StgInitA *)cursor, 7);
            func_801091C4(obj, (StgInitB *)cursor, 0xD);
            goto step;
        }
        break;
    case 10:
        if (obj->fA4 == 0x20) {
            obj->fAD = 0xFF;
            cursor->f02 = 0x20;
            goto step;
        }
        break;
    case 11:
        obj->fAD = 0xFF;
        if (scene_rec->f10 == 0xAA) {
            func_8010919C(obj, (StgInitA *)cursor, 5);
            func_801091C4(obj, (StgInitB *)cursor, 7);
        } else if (scene_rec->f10 == 0xC8) {
            func_8010919C(obj, (StgInitA *)cursor, 7);
            func_801091C4(obj, (StgInitB *)cursor, 0xD);
step:
            obj->f09++;
        }
        break;
    case 12:
        if (scene_rec->f10 == 0xF3) {
            func_8010919C(obj, (StgInitA *)cursor, 5);
            func_801091C4(obj, (StgInitB *)cursor, 8);
        }
        break;
    }
}

extern u32 D_8011B954[];
/* Resets the first script cursor: fE = 0, fC = 0, fD = -1, f04 = D_8011B954[script_index]. */
void func_8010919C(void *unused_owner, StgInitA *cursor, s32 script_index) {
    cursor->fE = 0;
    cursor->fC = 0;
    cursor->fD = -1;
    cursor->f04 = D_8011B954[script_index];
}

extern u32 D_8011B978[];
/* Resets the second script cursor: f11 = 0, fF = 0, f10 = -1, f08 = D_8011B978[script_index]. */
void func_801091C4(void *unused_owner, StgInitB *cursor, s32 script_index) {
    cursor->f11 = 0;
    cursor->fF = 0;
    cursor->f10 = -1;
    cursor->f08 = D_8011B978[script_index];
}

/* Two message-script cursors of one record (PS1-layout): a script pointer, its byte index, the byte shown last. */
typedef struct {
    u8 pad0[0x4];
    u32 f04;        /* 0x04 */
    u32 f08;        /* 0x08 */
    u8 fC;          /* 0x0C */
    s8 fD;          /* 0x0D */
    s8 fE;          /* 0x0E */
    u8 fF;          /* 0x0F */
    s8 f10;         /* 0x10 */
    s8 f11;         /* 0x11 */
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x14);
/* Steps the two byte scripts (f04 indexed by fE, f08 indexed by f11): the next byte 0x7E holds the index, 0x7F wraps it to 0, anything else advances it.
 * The byte at the index goes to fC (fF); when it differs from fD (f10), func_8002D320(rec f88, 0x110010 (0x130012), func_8002D404(byte, 0x2A, 0x40, 6)) is called. fD (f10) then takes the byte. */
void Stg_step_model_row_script_pair_2A_40_a(StgRec *obj, void *cur) {
    StgScriptCur *cursor = (StgScriptCur *)cur;
    s8 idx; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */
    s8 idx2; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */

    idx = cursor->fE;
    /* `cursor->f04` is read 3 times: cached in a local it gives 8 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, cursor->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, cursor->f04)[idx + 1] == 0x7F) {
            cursor->fE = 0;
        } else {
            cursor->fE = idx + 1;
        }
    }
    cursor->fC = PS1_P(u8, cursor->f04)[cursor->fE];
    if ((s8)cursor->fC != cursor->fD) {
        func_8002D320(obj->f88, 0x110010, func_8002D404((s8)cursor->fC, 0x2A, 0x40, 6));
    }
    cursor->fD = cursor->fC;
    idx2 = cursor->f11;
    /* `cursor->f08` is read 3 times: cached in a local it gives 7 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, cursor->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, cursor->f08)[idx2 + 1] == 0x7F) {
            cursor->f11 = 0;
        } else {
            cursor->f11 = idx2 + 1;
        }
    }
    cursor->fF = PS1_P(u8, cursor->f08)[cursor->f11];
    if ((s8)cursor->fF != cursor->f10) {
        func_8002D320(obj->f88, 0x130012, func_8002D404((s8)cursor->fF, 0x2A, 0x40, 6));
    }
    cursor->f10 = cursor->fF;
}
