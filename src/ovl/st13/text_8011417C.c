#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "gte.h"
#include "objhdr.h"
#include "stgreq_ids.h"
#include "stage_id.h"
void func_8010D718(StgRec *arg0);
void func_80031988(u8 *arg0);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_80101B84(void *arg0);
void func_800319F4(u8 *arg0);
void func_80031824(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_8003187C(u8 *arg0);
extern u8 D_8011607C[];
extern u8 D_8011621C[];
extern u8 D_80116264[];
extern u8 D_801162B4[];
extern u8 D_80116304[];
extern u8 D_8011638C[];
void func_801002E8(void);
void func_801007D0(TitleCtl *);
void func_80100800(TitleCtl *);
void func_8001DF10(void *);
extern u8 D_80117294[];
void func_80100808(TitleCtl *);
void St13_clear_scene_flags_621_to_63A(void);
extern s32 D_8011729C;
void St13_start_entry_script_and_clear_scene_flags(TitleCtl *);
s32 Stg_flag_1FF_set(TitleCtl *);
void func_8001DCD0(u32 arg0);
extern u32 D_80117500[];
void func_80100B70(ObjHdr *arg0);
void func_80101174(StgRec *);
void func_801011FC(StgRec *);
void func_80101134(StgRec *arg0);
void func_8010127C(StgRec *);
void func_801012E8(StgRec *);
void func_8010123C(StgRec *arg0);
void func_8010160C(StgRec *);
void func_8010185C(StgRec *);
void func_801018E4(StgRec *);
void func_8010181C(StgRec *arg0);
extern u32 D_80117534[];
void func_80101938(StgRec *arg0);
void func_80101BD8(u8 *arg0);
void func_80101D1C(StgRec *arg0);
extern u32 D_80117540[];
void func_80101D3C(ObjHdr *arg0);
void func_80102D70(StgRec *arg0, StgFx *arg1);
void Stg_fill_position_effect_19(StgRec *arg0, StgFx *arg1);
extern u32 D_80117590[];
void func_80102E04(ObjHdr *arg0);
void Stg_enemy_shot_release(StgRec *arg0);
extern u32 D_801175AC[];
void func_801037B8(ObjHdr *arg0);
void func_80103DF4(StgRec *);
void func_80103E30(StgRec *);
void func_80103DB4(StgRec *arg0);
void func_801041CC(StgRec *);
void func_80104240(StgRec *);
void func_8010418C(StgRec *arg0);
void func_801043A8(StgRec *);
void func_80104470(StgRec *);
void func_80104368(StgRec *arg0);
void func_801045F8(StgRec *arg0);
extern u32 D_80117630[];
void func_80104618(ObjHdr *arg0);
void Stg_sprite_fx_fade_shrink(StgRec *arg0);
extern u32 D_80117660[];
void func_80104AF0(ObjHdr *arg0);
extern u32 D_80117664[];
void func_80104B2C(StgFx *arg0);
extern u32 D_80117670[];
void func_80104F54(ObjHdr *arg0);
extern u32 D_80117720[];
void func_801059E4(ObjHdr *arg0);
extern u32 D_80117740[];
void func_80105A20(StgFx *arg0);
void func_80105EF4(StgRec *arg0);
extern u32 D_80117764[];
void func_801068E4(StgFx *arg0);
extern u32 D_80117770[];
void func_801069B8(StgRec *arg0);
void func_801069F4(StgRec *arg0);
void func_80106DD4(StgFx *arg0);
void func_80106E10(StgFx *arg0);
extern u32 D_80117784[];
void Stg_player_contact_state_run(StgRec *arg0);
void func_8010710C(StgRec *arg0);
void Stg_player_contact_release(StgRec *arg0);
void func_80107134(StgFx *arg0);
void func_80107318(StgRec *);
void func_80107338(StgRec *);
void Stg_obj_child_release(u8 *arg0);
extern u32 D_80117838[];
void func_80107DA0(ObjHdr *arg0);
void func_80108824(StgRec *arg0);
extern u32 D_80118208[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 D_80118238[];
void Stg_idle_run(StgRec *arg0);
extern u8 D_80118248[][16];
s32 func_8010B7DC(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 D_80118288[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 D_801182F4[][16];
extern u8 D_801182B4[];
s32 Stg_near_walk_anim(u8);
extern u8 D_80118314[];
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
extern u32 D_80118324[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 D_80118350[][16];
extern u8 D_80118340[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 D_80118380[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 D_801183EC[];
void Stg_near_mode4_run(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 D_801183FC[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 D_80118408[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 D_80118420[];
void Stg_near_mode7_run(StgRec *arg0);
u32 func_8003A13C(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 D_80118434[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
s32 func_8010B7DC(s32 arg0);
extern u8 D_8011818C[];
void func_8010C400(StgRec *arg0);
void Stg_actor_variant_release(StgRec *arg0);
void func_8010D85C(StgRec *arg0);
void func_8010DEC0(StgRec *arg0);
extern u32 D_801184E4[];
void func_8010E048(StgRec *arg0);
void func_8010E12C(StgRec *arg0);
void func_8010E148(StgRec *arg0);
void func_8010E170(StgRec *arg0);
void func_8010E6E8(StgRec *arg0);
void func_8010ED4C(StgRec *arg0);
extern u32 D_80118570[];
void Stg_ground_obj_mode5_run(StgRec *arg0);
void func_801109F0(StgRec *arg0);
void func_80110FF4(StgRec *arg0);
void func_80111E70(StgRec *arg0);
extern u8 D_80118D42;
extern u8 D_80118D40;
extern s8 D_80118D41;
extern u32 D_801186E0[];
extern u32 D_80118D38;
void func_80113758(s32 arg0);
extern u8 D_80118D45;
extern u8 D_80118D43;
extern s8 D_80118D44;
extern u32 D_801186F0[];
extern u32 D_80118D3C;
void func_80113794(s32 arg0);
void func_801138B8(void);
void func_801139A8(StgHdlRec *arg0);
extern u32 D_801189D4[];
void Stg_anim_run(ObjHdr *arg0);
s32 Stg_anim_advance(StgAnim *a);
void Stg_anim_palette_step(StgAnim *);
void Stg_anim_update(StgRec *arg0);
s32 func_80042238(u8 *);
void func_801144F4(void);
extern u32 D_80118A98[];
void func_801142D4(StgRec *arg0);
void func_80042314(u8 *);
/* The same function as st1b's func_8010B9DC (identical asm: tools/families.py). */
/* Runs the player and actor sequence through func_801142D4 and waits
 * on D_80098A58 before picking a script from D_80118A98. Calls
 * func_80042314 for the player and clears event flag 0x60D at the end. */
void func_8011417C(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            *(u32 *)((u8 *)pl + 0xC) = 0; /* PS1-layout: a word store over f0C..f0F */
            rec->f09 += 1;
        }
        return;
    case 2:
        func_801144F4();
        rec->f09 += 1;
        return;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            rec->f0C = 2;
            rec->f0D = 0;
            rec->f0E = *PS1_P(u8, D_80118A98[rec->f0C]);
            rec->f09 += 1;
        }
        return;
    case 1:
    case 4:
        func_801142D4(rec);
        if (rec->f0D == 4) {
            rec->f09 += 1;
        }
        return;
    case 5:
        func_80042314((u8 *)pl);
        pl->f00 |= 2;
        func_8001DCD0(0x60DU);
        rec->f0C = 1;
        rec->f0D = 0;
        rec->f0E = *PS1_P(u8, D_80118A98[rec->f0C]);
        rec->f08 = 1;
        return;
    default:
        return;
    }
}

s32 *func_8002DC84(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
u8 *Table_copy_row8(u8 *arg0, u32 arg1, s32 arg2);
void func_8002DE04(s32 (*arg0)[2], s32 arg1, s32 *arg2);
extern u8 D_80118AE8[];
extern u8 D_801189E8[][8];

/* Reads the byte pair at D_80118A98[f0C] + f0D * 2 (the table holds the script address). If its
 * first byte is nonzero: func_8002DC84(vec, f20, 0, D_80118AE8[f03]) and f0E is decremented; when
 * (s8)f0E is then 0 the pair pointer moves on by 2 and f0D++, a first byte 0xFF there resets f0D
 * to 0 and the pointer to the script start, a first byte 0 returns, and f0E is reloaded from the
 * first byte of the script. Then Table_copy_row8(buf, vec[2], 0), the 8 bytes
 * D_801189E8[(s8)second byte of the pair] are copied to buf and func_8002DE04(vec[2], 0, buf)
 * is called. */
void func_801142D4(StgRec *rec) {
    u8 buf[8];
    s32 vec[4];
    u8 *pair;

    /* PS1-layout: pair walks a script of byte pairs (frame time, tile index): its start, its step by 2 and the pair's index byte pair[1] */
    pair = PS1_P(u8, D_80118A98[rec->f0C]) + rec->f0D * 2;
    if (*pair != 0) {
        func_8002DC84(vec, rec->f20, 0, D_80118AE8[rec->f03]);
        rec->f0E = rec->f0E - 1;
        if ((s8)rec->f0E == 0) { /* narrow test: the plain u8 compare masks with andi, the original shifts left 24 */
            pair += 2;
            rec->f0D = (u8)rec->f0D + 1;
            if (*pair == 0xFF) {
                rec->f0D = 0;
                pair = PS1_P(u8, D_80118A98[rec->f0C]);
            } else if (*pair == 0) {
                return;
            }
            rec->f0E = *PS1_P(u8, D_80118A98[rec->f0C]);
        }
        Table_copy_row8(buf, vec[2], 0);
        /* PS1-layout: pair[1] is the pair's tile index byte (+1, read as s8); it selects the 8-byte row of D_801189E8, copied byte by byte into buf[0..7] */
        buf[0] = D_801189E8[(s8)pair[1]][0];
        buf[1] = D_801189E8[(s8)pair[1]][1];
        buf[2] = D_801189E8[(s8)pair[1]][2];
        buf[3] = D_801189E8[(s8)pair[1]][3];
        buf[4] = D_801189E8[(s8)pair[1]][4];
        buf[5] = D_801189E8[(s8)pair[1]][5];
        buf[6] = D_801189E8[(s8)pair[1]][6];
        buf[7] = D_801189E8[(s8)pair[1]][7];
        func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)vec[2]), 0, (s32 *)buf);
    }
}

s32 func_8011459C(void);
s32 Sce_flag_test(u32 arg0);
void func_8001DA8C(u32 n);
extern s8 D_800C1B88;
/* If func_8011459C() (low byte) is nonzero: when Sce_flag_test(0x235) is 0, func_80063BC8(0, 2, 0,
 * 1), func_8001DA8C with 0x7E5, 0x7E6, 0x7E7, 0x235 and 0x212, D_800C1B88 = 0 and return; when
 * that flag is set, func_80063BC8(0, 2, 0, 2). If it is zero, func_80063BC8(0, 2, 0, 0x22). */
void func_801144F4(void) {
    /* `& 0xFF` kept: without it 4 differing lines (168 -> 164 B) (formlint) */
    if (func_8011459C() & 0xFF) {
        if (Sce_flag_test(0x235U) == 0) {
            func_80063BC8(0, 2, 0, 1);
            func_8001DA8C(0x7E5U);
            func_8001DA8C(0x7E6U);
            func_8001DA8C(0x7E7U);
            func_8001DA8C(0x235U);
            func_8001DA8C(0x212U);
            D_800C1B88 = 0;
            return;
        }
        func_80063BC8(0, 2, 0, 2);
    } else {
        func_80063BC8(0, 2, 0, 0x22);
    }
}

extern s8 Game_stage[];
s32 func_8003B2D4(s32 arg0, s32 arg1);
/* Returns 0 when Game_stage[0] == STAGE_CLOZER_RUINS, when Sce_flag_test(0x214) is nonzero, when
 * Sce_flag_test(0x52) is 0, when Sce_flag_test(0x522) is 0, or when func_8003B2D4(6, 0xFC) != 3;
 * otherwise returns func_8003B2D4(6, 0x120) == 3. */
s32 func_8011459C(void) {
    if (Game_stage[0] == STAGE_CLOZER_RUINS) {
        goto ret_zero;
    }
    if (Sce_flag_test(0x214U) != 0) {
        return 0;
    }
    if (Sce_flag_test(0x52U) == 0) {
        return 0;
    }
    if (Sce_flag_test(0x522U) == 0) {
        goto ret_zero;
    }
    if (func_8003B2D4(6, 0xFC) == 3) {
        goto ret_test;
    }
ret_zero:
    return 0;
ret_test:
    return func_8003B2D4(6, 0x120) == 3;
}

extern u32 D_80118C34[];

/* Runs the state handler of a stage record: calls the function that the table D_80118C34 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80114620(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80118C34[obj->f08])(obj);
}

s32 func_8003AC24(s32 arg0);
extern u8 D_80118AED;
extern u8 D_80118B27[];
extern u8 D_80118B61[];
extern u8 D_80118B9B[];
extern u8 D_80118BD5[];

/* Loads two HED nodes for this animation record, freeing it if either lookup fails.
 * On success resets five row counters, seeds their countdowns and advances the step.
 * The stage object kind is unknown. */
void func_8011465C(StgRec *rec) {
    u8 *record_bytes;
    s32 first_node;
    s32 second_node;

    record_bytes = (u8 *)rec; /* PS1-layout */
    first_node = func_8003AC24(0x130000);
    rec->f1C = first_node;
    if ((first_node == 0) || (second_node = func_8003AC24(0x130200), rec->f20 = second_node, (second_node == 0))) {
        func_800319F4((u8 *)rec);
        return;
    }
    /* PS1-layout: record offsets 0x08 and 0x0C..0x15. */
    record_bytes[0xD] = 0;
    record_bytes[0x10] = 0;
    record_bytes[0xF] = 0;
    record_bytes[0xE] = 0;
    record_bytes[0xC] = 0;
    record_bytes[0x11] = D_80118AED;
    record_bytes[0x12] = D_80118B27[record_bytes[0xD] * 2];
    record_bytes[0x13] = D_80118B61[record_bytes[0xE] * 2];
    record_bytes[0x14] = D_80118B9B[record_bytes[0xF] * 2];
    /* 2026-11-02 field-order ruling: neither moved statement reads a field the other writes. */
    record_bytes[0x15] = D_80118BD5[record_bytes[0x10] * 2]; /* PS1-layout: animation countdown byte +0x15 */
    record_bytes[0x8] = record_bytes[0x8] + 1;
}

typedef struct {
    u8 frame;
    u8 time;
} AnimStep;
PS1_LAYOUT(AnimStep, 2);
extern AnimStep D_80118AEC[][29];
extern u8 D_80118C10[][4];
extern u8 D_80118C24[];
extern u8 D_80118C2C[];

/* For i = 0 to 4 (byte i + 0x0C of the record is a step index, byte i + 0x11 a countdown):
 * decrements the countdown; when it reaches 0: the step index++ (reset to 0 when
 * D_80118AEC[i][index].frame == 0xFF), the countdown = that entry's time, func_8002DC84(vec, the
 * word at rec + D_80118C2C[i] * 4 + 0x1C, 0, 2), Table_copy_row8(buf, vec[2], D_80118C24[i]), the
 * bytes 0, 2, 4, 6 of buf = D_80118C10[i][0..3] + (frame << 6), func_8002DE04(vec[2],
 * D_80118C24[i], buf). */
void func_80114748(StgRec *rec) {
    u8 buf[8];
    s32 vec[4];
    s16 n; /* asm: `sll v0,s3,16; sra s1,v0,16` narrows the counter (s3/s1) that an addiu steps */
    s32 i;
    u8 *b;

    n = 0; /* narrow s16 counter n with a separate widened copy i, as the original keeps both registers */
    do {
        i = n;
        b = (u8 *)rec + i; /* PS1-layout */
        /* PS1-layout: b is the byte-strided animation state of sprite i: b[0xC] step index, b[0x11] frame countdown */
        b[0x11] = b[0x11] - 1;
        if (b[0x11] == 0) {
            b[0xC] = b[0xC] + 1; /* PS1-layout */
            if (D_80118AEC[i][b[0xC]].frame == 0xFF) { /* PS1-layout */
                b[0xC] = 0; /* PS1-layout */
            }
            b[0x11] = D_80118AEC[i][b[0xC]].time; /* PS1-layout */
            func_8002DC84(vec, *(s32 *)((u8 *)rec + D_80118C2C[i] * 4 + 0x1C) /* PS1-layout */, 0, 2);
            Table_copy_row8(buf, vec[2], D_80118C24[i]);
            buf[0] = D_80118C10[i][0] + ((u32)D_80118AEC[i][b[0xC]].frame << 6); /* PS1-layout */
            buf[2] = D_80118C10[i][1] + ((u32)D_80118AEC[i][b[0xC]].frame << 6); /* PS1-layout */
            buf[4] = D_80118C10[i][2] + ((u32)D_80118AEC[i][b[0xC]].frame << 6); /* PS1-layout */
            buf[6] = D_80118C10[i][3] + ((u32)D_80118AEC[i][b[0xC]].frame << 6); /* PS1-layout */
            func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)vec[2]), D_80118C24[i], (s32 *)buf);
        }
        n++;
    } while (n < 5);
}

extern u32 D_80118C3C[];

/* Runs the state handler of a stage record: calls the function that the table D_80118C3C holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80114960(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80118C3C[obj->f08])(obj);
}

/* Sets f08 = 1. */
void func_8011499C(StgRec *rec) {
    rec->f08 = 1;
}

/* If Sce_flag_test(0x60C) != 0: f08 = 2, f09 = 0. */
void func_801149A8(StgRec *rec) {
    if (Sce_flag_test(0x60CU) != 0) {
        rec->f08 = 2;
        rec->f09 = 0;
    }
}

void Player_change_life(s32 arg0, s32 arg1);
void func_8001A008(u16 arg0, s32 arg1, s32 arg2);
s32 Moji_start_slot_message(s32 slot, u32 text, s32 entry);
extern s32 D_8008CE04;
extern s32 D_8008CE3C;

/* Switch on f09 (pl = the player work D_800B51B0). 0: if func_80042238(pl) != 0: pl kind = 3, pl
 * f09 = 0, the word at pl + 0xC = 0, f09++. 1: pl f448 = 0x30, f09++. 2: if D_80098A58 mask
 * 0x08000000 is clear: pl f448 = 0x36, Moji_start_slot_message(0, D_8008CE04, -1), func_8001A008(0x13F, 0,
 * 0), f09++. 3: if pl fA7 < 0: Player_change_life(pl fB0, 0), f09++. 4: if the mask is clear:
 * Moji_start_slot_message(0, D_8008CE3C, -1), pl f448 = 0x35, f09++. 5: if the mask is clear and pl fA7 < 0:
 * f09++. 6: if func_8003A13C() == 0: func_80042314(pl), pl f184 = 0, pl f00 |= 2, f08 = 1, f09 =
 * 0, func_8001DCD0(0x60C). */
void func_801149E4(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            rec->f09++;
        }
        break;
    case 1:
        pl->f448 = 0x30;
        rec->f09++;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f448 = 0x36;
            Moji_start_slot_message(0, D_8008CE04, -1);
            func_8001A008(0x13F, 0, 0);
            rec->f09++;
        }
        break;
    case 3:
        if (pl->fA7 < 0) {
            Player_change_life(pl->fB0, 0);
            rec->f09++;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_slot_message(0, D_8008CE3C, -1);
            pl->f448 = 0x35;
            rec->f09++;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            rec->f09++;
        }
        break;
    case 6:
        if (func_8003A13C() == 0) {
            func_80042314((u8 *)D_800B51B0);
            pl->f184 = 0;
            pl->f00 |= 2;
            rec->f08 = 1;
            rec->f09 = 0;
            func_8001DCD0(0x60C);
        }
        break;
    }
}

extern u32 D_80118C48[];

/* Calls the handler whose address is D_80118C48[f08] with the record. */
void func_80114B8C(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn, D_80118C48[rec->f08])(rec);
}
u8 *func_80031498(void);
/* a table of three (x, z) halfword pairs */
typedef struct {
    u16 x;
    u16 z;
} HPair;
PS1_LAYOUT(HPair, 4);
extern HPair D_80118C54[3];
extern u32 D_80118D50[3];
extern u32 D_80118D54;
extern u32 D_80118D58;
void func_8001E460(s32 arg0, s32 arg1, s32 arg2);

/* Spawns and places three kind-0x11 boss actors while flag 0x53 is clear.
 * Keeps their addresses in D_80118D50 through D_80118D58 for the battle controller. */
void St13_spawn_boss_actor_trio(StgRec *stage) {
    u32 slot;

    if (Sce_flag_test(0x53) != 0) {
        stage->f08 = 2;
        return;
    }
    D_80118D50[0] = 0;
    D_80118D54 = 0;
    D_80118D58 = 0;
    for (slot = 0; slot < 3; slot++) {
        StgRec *actor = (StgRec *)func_80031498();

        if (actor != 0) {
            actor->f00 = 1;
            actor->f02 = 0x11;
            actor->f03 = slot;
            actor->f0C = 0;
            actor->f0D = 0;
            actor->pos.x = D_80118C54[slot].x;
            actor->pos.y = -1;
            actor->pos.z = D_80118C54[slot].z;
            actor->f1C = actor->pos.x * 65536;
            actor->f20 = actor->pos.y * 65536;
            actor->f24 = actor->pos.z * 65536;
            actor->f54 = 0;
            actor->f56 = 0;
            actor->f58 = 0;
            D_80118D50[slot] = PS1_A(actor);
        }
    }
    func_8001E460(0xC, 1, 3);
    stage->f08 = 1;
    stage->f09 = 0;
}

extern u32 D_80118C60[];

/* Calls the handler whose address is D_80118C60[f09] with the record. */
void func_80114CF0(StgRec *rec) {
    PS1_FN(StgFn, D_80118C60[rec->f09])(rec);
}
void func_8005D4D4(void);

extern u8 D_80098788;

/* Waits for the player's upper approach and control handoff before starting the boss introduction.
 * Saves the player's pose and requests message 0x14. */
void St13_start_boss_intro_at_upper_height(StgRec *controller) {
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    /* NEEDED: widening `px` from s16 to s32 gives 1 differing line (formlint). */
    s16 player_x;
    /* NEEDED: widening `pz` from s16 to s32 gives 1 differing line (formlint). */
    s16 player_z;

    if (((u16)player->pos.y > 0xFFD7U) && !(player->f06 & 0x40) && (D_80098788 == 0) && (func_80042238((u8 *)player) != 0)) {
        func_8001A008(0x32, 0, 0);
        func_8001DA8C(0x64BU);
        func_8005D4D4();
        player->kind = 3;
        player->f09 = 1;
        player->fBD |= 0x10;
        player_x = player->pos.x;
        player->savedPos.x = player_x;
        player->savedPos.y = player->pos.y;
        player_z = player->pos.z;
        player->savedPos.z = player_z;
        player->savedFix.x = (u32)(u16)player_x << 0x10;
        player->savedFix.y = (u32)(u16)player->pos.y << 0x10;
        player->savedFix.z = (u32)(u16)player_z << 0x10;
        player->f448 = 0;
        player->savedRot.x = player->rot.x;
        player->savedRot.y = player->rot.y;
        player->savedRot.z = player->rot.z;
        func_80053A08(0, 0x14);
        controller->f09++;
    }
}

void Hud_row_take(u8 *, s32, s32, s32, s32);
extern s32 D_80118C74;
extern s32 D_80118C78;
extern s32 D_80118C7C;

/* Releases player control after the intro and activates the three boss actors.
 * Assigns their HUD rows at Y positions 0, 0x14 and 0x28. */
void St13_activate_boss_actor_trio(StgRec *controller) {
    if (!(D_80098A58 & 0x08000000)) {
        func_80042314(D_800B51B0);
        ((PL_WORK *)D_800B51B0)->fBD &= 0xBF;
        PS1_P(StgRec, D_80118D50[0])->f0D = 1;
        PS1_P(StgRec, D_80118D54)->f0D = 1;
        PS1_P(StgRec, D_80118D58)->f0D = 1;
        Hud_row_take(PS1_P(u8, D_80118D50[0]), 0, 0, 0x51, D_80118C74);
        Hud_row_take(PS1_P(u8, D_80118D54), 0, 0x14, 0x51, D_80118C78);
        Hud_row_take(PS1_P(u8, D_80118D58), 0, 0x28, 0x51, D_80118C7C);
        controller->f09++;
    }
}
void func_8001D854(u8 arg0);
void func_8005D4E8(void);
void func_8005D7C0(void);

/* ORs the halfwords at +0x6E of the three records at D_80118D50[0..2]. If that value is 0 as a
 * halfword and D_80098788 == 0: func_8001D854(0x10), func_8001DCD0(0x64B), func_8001DA8C(0x53),
 * func_8005D4E8(), func_80053A08(0, 0x15), func_8001E460(0xC, 0, 3), func_8005D7C0(); f09++. */
void func_80114F98(StgRec *rec) {
    s32 merged;
    u32 acc;
    u32 i;
    u32 *cur;
    u32 w;

    acc = 0;
    i = 0;
    cur = D_80118D50;
    do {
        w = *cur;
        cur++;
        i++;
        merged = acc | *(u16 *)((u8 *)PS1_P(StgRec, w) + 0x6E) /* PS1-layout */;
        acc = merged;
    } while (i < 3U);
    if ((((u32)merged << 0x10) == 0) && (D_80098788 == 0)) {
        func_8001D854(0x10);
        func_8001DCD0(0x64B);
        func_8001DA8C(0x53);
        func_8005D4E8();
        func_80053A08(0, 0x15);
        func_8001E460(0xC, 0, 3);
        func_8005D7C0();
        rec->f09++;
    }
}

/* Waits for D_80098788 to clear, plays sound 0x31 and advances the boss sequence. */
void St13_cue_boss_completion_sound(StgRec *controller) {
    if (D_80098788 == 0) {
        func_8001A008(0x31, 0, 0);
        controller->f09++;
    }
}


/* Moves the boss controller to state 2 after the message flag clears. */
void St13_finish_boss_controller(StgRec *controller) {
    if (!(D_80098A58 & 0x08000000)) {
        controller->f08 = 2;
    }
}

/* Hands the record `rec` back to the 0x24-byte actor pool at D_800A2D08: one call of func_800319F4, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void func_801150D4(StgRec *rec) {
    func_800319F4((u8 *)rec);
}

void func_80017C30(u32 arg0);
extern s16 D_80098A72;
extern s16 D_800C3560[], D_800C3562[], D_800C3564[], D_800C356A[];
extern s8 D_800C356C;
extern s8 D_800C356D[], D_800C3570[], D_800C3571[];
extern u32 D_80118C80[];

/* Switch on f08. 0: if Sce_flag_test(D_80118C80[f03]) != 0: player fBD |= 0x40, f08++. 1: if
 * D_80098A58 mask 0x08000000 is clear: func_80017C30(0xA), func_8001D854(0x10), f08++. 2: if
 * D_80098A72 == 0 and D_80098788 == 0: D_800C356C = 2, D_800C356E = 0x16, D_800C356F = 2 if f03 ==
 * 0 else 0, D_800C3560, D_800C3562, D_800C3564, D_800C356A and D_800C356D = 0, D_800C3571 and
 * D_800C3570 = 0xFF, func_800319F4(rec). */
void func_801150F4(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u8 *flags;

    switch (rec->f08) {
    case 0:
        if (Sce_flag_test(D_80118C80[rec->f03]) != 0) {
            /* the flag byte through a pointer: cc1 shares its address between the load and the store; PL_WORK->fBD |= 0x40 forms it twice */
            flags = &((PL_WORK *)D_800B51B0)->fBD;
            *flags |= 0x40;
            rec->f08 = rec->f08 + 1;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80017C30(0xA);
            func_8001D854(0x10);
            rec->f08 = rec->f08 + 1;
        }
        break;
    case 2:
        if ((D_80098A72 == 0) && (D_80098788 == 0)) {
            D_800C356C = 2;
            D_800C356E = 0x16;
            D_800C356F = (rec->f03 == 0) * 2; /* stored here, not last: this order makes cc1 load f03 before the halfword stores */
            D_800C3560[0] = 0;
            D_800C3562[0] = 0;
            D_800C3564[0] = 0;
            D_800C356A[0] = 0;
            D_800C356D[0] = 0;
            *(u8 *)D_800C3571 = 0xFF; /* u8 store: an s8 store of 0xFF would load -1 */
            *(u8 *)D_800C3570 = 0xFF;
            func_800319F4((u8 *)rec);
        }
        break;
    }
}

u8 *func_800317AC(s32 arg0);
/* Calls func_800317AC(i) for i = 0x1F down to 0, stopping at the first nonzero result p, where
 * p[0] = 1 and p[2] = 0. Then, in every case, func_800319F4(hdr). */
void func_80115268(ObjHdr *hdr) {
    s32 i = 0x1F;
    u8 *p;

    do {
        p = func_800317AC(i);
        if (p != NULL) {
            p[0] = 1;
            p[2] = 0;
            break;
        }
    } while (--i >= 0);
    func_800319F4((u8 *)hdr);
}
