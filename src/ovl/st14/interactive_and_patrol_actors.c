/* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm; the 1,024-literal limit is passed only because the file is long and commented. */
#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "ovl/stgactorinit.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "stgturn.h"
#include "stgmove.h"
#include "playerpos.h"
#include "plwork.h"
#include "gte.h"
#include "actorhelpers.h"
#include "psyq/libc.h"
#include "objhdr.h"
#include "mojislot.h"
#include "psyq/libgpu.h"
#include "bearing.h"
#include "ovl/st0e_decls.h"
#include "stage_id.h"
s32 Chase_step_toward_player(void *, u8 *);
void Stg_actor_reaction_turn_quarter(StgRec *h);
void St14_boss_enter_state_1(StgRec *rec);
void Pool_defer_classC0_free(u8 *rec);
void Pool_defer_class60_free(u8 *rec);
void Pool_defer_class20_free(u8 *rec);
void Pool_release_small_effect(u8 *rec);
void Pool_defer_classE0_free(u8 *rec);
extern u8 St14_pool_20_handler_rows[];
extern u8 St14_pool_40_handler_rows[];
extern u8 St14_pool_60_handlers[];
extern u8 St14_stage_effect_kind_handlers[];
extern u8 St14_pool_C0_handlers[];
extern u8 St14_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St14_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Stg_area_start_transition_0_on_flag_7B0_1(StgRec *rec);
void Stg_area_start_transition_0_on_flag_7B0_2(StgRec *rec);
extern u32 St14_scene_25_phases[];
void Stg_dispatch_f04(StgRec *obj);
void St14_idle_scene_25_cue_01(StgHdlRec *h);
extern u32 St14_scene_1B_phases[];
void Stg_dispatch_f04_b(StgRec *obj);
void St14_idle_scene_1B_cue_01(StgHdlRec *h);
void St14_cue_02_step_linked_actor_phases_3_4(StgHdlRec *h);
extern u32 St14_watch_handlers[];
void St14_dispatch_watch(ObjHdr *hdr);
extern u32 St14_spinning_object_handlers[];
void St14_dispatch_spinning_object(ObjHdr *hdr);
extern u32 St14_entry_and_switch_subtypes[];
void Stg_dispatch_subtype(ObjHdr *h);
extern u32 St14_entry_object_states[];
void St14_dispatch_entry_object(StgFx *hdr);
void St14_defer_classE0_free_23C4(StgRec *rec);
extern u32 St14_burst_object_states[];
void St14_dispatch_burst_object(StgFx *hdr);
extern u32 St14_held_burst_phases[];
void Stg_dispatch_held_burst_phase(StgRec *obj);
void St14_defer_classE0_free_2EC4(StgRec *rec);
void St14_dispatch_burst_object_b(StgFx *hdr);
void St14_idle_entry_and_switch_subtype_3(StgFx *unused);
extern u32 St14_player_contact_phases[];
void Stg_player_contact_state_run(StgFx *h);
void St14_idle_player_contact_phase_2(StgRec *unused);
void Stg_player_contact_release(StgFx *h);
void St14_idle_entry_and_switch_subtype_5(StgFx *unused);
void St14_defer_classE0_free_37E8(u8 *rec);
void St14_idle_hit_switch_phase_0(StgRec *unused);
void Stg_obj_child_release(u8 *rec);
void Stg_obj_squash_init(StgRec *rec);
extern u32 St14_sprite_fx_handlers[];
void St14_dispatch_sprite_fx(ObjHdr *hdr);
void Stg_sprite_fx_fade_shrink(StgRec *h);
extern u32 St14_growing_fading_effect_states[];
void St14_dispatch_growing_fading_effect(ObjHdr *hdr);
void St14_defer_record_48_free_583C(StgRec *rec);
extern u32 St14_spark_states[];
void St14_dispatch_sparks(ObjHdr *hdr);
void St14_defer_record_48_free_5D08(StgRec *rec);
void St14_defer_record_3C0_free_6418(u8 *record_bytes);
void Player_post_request(s32, s32, s32, s32);
void Actor_work_clear(u8 *);
void Stg_interactive_object_setup(StgRec *);
s32 Stg_interactive_object_available(StgRec *);
s32 Stg_interactive_object_facing_test(StgRec *rec);

/* The Stg_interactive_object_state family (same asm, tools/families.py --extent; m7-extfam4 r1): also st00, st09, st0e, st13, st1a and st1d.
 * st14's copy, with its own callees and handler table.
 * The state handler of an interactive stage object (PS1-layout: the group flags are the halfword at +0x308), state byte +8. */
void Stg_interactive_object_state(StgRec *obj, s32 *unused) /* the handler table passes a second argument */ {
    PL_WORK *pl; /* assigned after st, see below */
    StgEffect308 *grp = (StgEffect308 *)((u8 *)obj + 0x308); /* PS1-layout: group flags and effect vector */

    s32 st = obj->f08; /* read before pl is set: with the initialiser or switch (obj->f08) the player address is loaded first (frame order) */

    pl = (PL_WORK *)Player_work;
    switch (st) {
    case 0:
        Stg_interactive_object_setup(obj);
        obj->f08 = obj->f08 + 1;
        /* fallthrough */
    case 1:
        if (Stg_interactive_object_available(obj) & 0xFF) {
            Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        } else {
            Actor_anim_select_yaw_pose((u8 *)obj, 2, 0x10);
            grp->f308 = grp->f308 | 2;
        }
        obj->f08 = obj->f08 + 1;
        /* fallthrough */
    case 2:
        if (pl->f184 != PS1_A(obj)) {
            break;
        }
        if (Stg_interactive_object_facing_test(obj) & 0xFF) { /* a byte answer: without the mask, 28 differing lines, 1076 B (tools/formlint.py) */
            obj->f08 = obj->f08 + 1;
        } else {
            pl->f184 = 0;
        }
        break;
    case 3:
        if (Actor_end_check((u8 *)pl) != 0) {
            u8 next; /* the incremented state is read first and stored last, as the original orders the three byte updates; a byte local too: an s32 changes 11 listing lines (which flag loads/stores surround the increment, which register carries the delayed state store) */

            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            Pool_apply_flags(0x3FE, 1);
            next = obj->f08 + 1;
            obj->f00 = obj->f00 | 1;
            obj->f06 = obj->f06 | 1;
            obj->f08 = next;
        }
        break;
    case 4:
        obj->f08 = obj->f08 + 1;
        break;
    case 5:
        if (!(grp->f308 & 2)) {
            Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
            Sound_queue_command_at(0x103, &obj->pos);
        } else {
            obj->f08 = obj->f08 + 1;
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 7:
        if (Stg_interactive_object_available(obj) & 0xFF) {
            s8 v = obj->f0D; /* matching form: a signed byte copy; an s32 local changes 36 listing lines and shrinks the function from 1080 to 1072 bytes */

            if (v == 0) {
                Player_post_request(PS1_A(&obj->pos), 2, 0, (s8)obj->f0E);
            } else if (v == 1) {
                Player_post_request(PS1_A(&obj->pos), 2, 0, 0);
            } else if (v & 0x80) {
                s32 n = ((u32)(v & 0x7F) << 8) | obj->f0E;

                s32 scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */

                Moji_start_row_message(2, 1, scaled / 10, 0);
                Sce_flag_set((s8)obj->f0C + 0x400);
            } else if ((s8)obj->f0E == -1) {
                Moji_start_row_message(2, 2, 0, 0);
            } else {
                s32 c = obj->f0C;

                if (c == 0x40 || c == 0x42) {
                    Player_post_request(PS1_A(&obj->pos), 2, 0, 0xC);
                } else {
                    Moji_start_row_message(2, 0, obj->f0E, 0);
                }
                Sce_flag_set((s8)obj->f0C + 0x400);
                pl->f448 = 0x35;
            }
        } else {
            Moji_start_row_message(2, 2, 0, 0);
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 8:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        if (!(grp->f308 & 2)) {
            Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
            Sound_queue_command_at(0x104, &obj->pos);
        } else {
            obj->f08 = obj->f08 + 1;
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 6:
    case 9:
        if (obj->fA7 < 0) {
            obj->f08 = obj->f08 + 1;
        }
        Actor_anim_tick_b(obj);
        break;
    case 10:
        Pool_apply_flags(0x3FE, 2);
        Actor_work_clear((u8 *)pl);
        pl->f184 = 0;
        pl->f00 = pl->f00 | 2;
        grp->f308 = grp->f308 & 0xFFFD;
        obj->f08 = 1;
        break;
    }
    Hit_queue_test((u8 *)obj, 1, 0, 0);
    Nearobj_append_single((u8 *)&obj->pos, 0x28, 0, 0x8000, obj->f01, (u8 *)&grp->f320, 0x04000000, 0, 0x80);
    STG_SET_HALF_PAIR(grp->f320.vx, grp->f320.vy, 0, 0);
}

extern u32 St14_interactive_object_handlers[];

/* State handler of a stage object (StgFn2; the second argument is not used): copies fAC to fAD, sets f15E to 0x4210; unless
 * f08 is 0 it sets bit 1 of the group word f308 from Chase_step_toward_player on +0x328; runs St14_interactive_object_handlers[f08]; state 0 calls
 * Hit_queue_test (1, -1, 0x01000000), the others fire Nearobj_append_single from the group at +0x308 (radius from +0x16, colour word
 * +0x04); steps the animation when fAC is unchanged; the group word +0x18 is cleared every frame.
 * Slot 1 of the interactive object's two-entry table St14_actor_slot_handlers (its slot 0 is this overlay's own handler, not st00's Stg_interactive_object_state): its per-frame run through the five-entry f08 table. */
void Stg_interactive_object_run(StgRec *obj, s32 *unused) { /* a StgFn2 handler: the second argument is not used */
    u8 *grp;

    obj->prev_anim_id = obj->anim_id;
    grp = (u8 *)obj + 0x308; /* PS1-layout: the group at 0x308 */
    obj->f15E = 0x4210;
    if (obj->f08 != 0) {
        if (Chase_step_toward_player((u8 *)obj + 0x328, (u8 *)obj) != 0) { /* PS1-layout */
            obj->f308 = obj->f308 | 1;
        } else {
            obj->f308 = obj->f308 & 0xFFFE;
        }
    }
    PS1_FN(StgFn, St14_interactive_object_handlers[obj->f08])(obj);
    if (obj->f08 == 0) {
        Hit_queue_test((u8 *)obj, 1, -1, 0x01000000);
    } else {
        Nearobj_append_single(grp + 8 /* PS1-layout */, *(s16 *)(grp + 0x16) /* PS1-layout */, 0, 0x8000, obj->f01, grp + 0x18 /* PS1-layout */, *(s32 *)(grp + 4) /* PS1-layout */, 0, 0);
    }
    if (obj->prev_anim_id == (u8)obj->anim_id) { /* fAC is signed; the original compares it as unsigned (lbu) */
        Actor_anim_tick_b(obj);
    }
    *(u32 *)(grp + 0x18) = 0; /* PS1-layout: the word +0x320 */
}

extern u32 D_8008CE74;
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);

/* A timed step handler on f09, the state byte its countdown: 0 calls Stg_interactive_object_setup and animation 0; 1 waits until Player_work f184 holds this
 * record and Stg_interactive_object_facing_test answers nonzero in its low byte (else clears f184); 3 starts text slot 4, animation 1 and sound 0x103, then 4 clears
 * f184 and sets the countdown to 1; 5 counts it down and at 0 sets f08 = 1, f09 = 0, the countdown 0x2D and f30C/f30E = 2/0x48C. Family
 * F164: st00 Stg_interactive_object_talk, st09 Stg_interactive_object_talk, st0e Stg_interactive_object_talk, st13 Stg_interactive_object_talk, st14 Stg_interactive_object_talk, st1a Stg_interactive_object_talk, st1d Stg_interactive_object_talk.
 * Slot 0 of the interactive object's f08 table St14_interactive_object_handlers: waits to be the player's selection, then shows text slot 4. */
void Stg_interactive_object_talk(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgArea308 *group = (StgArea308 *)((u8 *)rec + 0x308); /* PS1-layout: D7 R1, the asm forms this address at the top (addiu a0,s0,0x308 in the delay slot before the switch) and stores the f30C/f30E pair through it in case 5, with no call between */

    switch (rec->f09) {
    case 0:
        Stg_interactive_object_setup(rec);
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        rec->f09 = rec->f09 + 1;
        break;
    case 1:
        if (pl->f184 == PS1_A(rec)) {
            if (Stg_interactive_object_facing_test(rec) & 0xFF) { /* the mask is the original's (andi 0xFF on the s32 answer): without it 11 lines differ, 348 B vs 352 B */
                rec->f09 = rec->f09 + 1;
            } else {
                pl->f184 = 0;
            }
        }
        break;
    case 2:
        rec->f09 = rec->f09 + 1;
        break;
    case 3:
        Moji_start_slot_message(4, D_8008CE74, -1);
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        Sound_queue_command_at(0x103, &rec->pos);
        rec->f09 = rec->f09 + 1;
        /* fallthrough */
    case 4:
        pl->f184 = 0;
        rec->state = 1;
        rec->f09 = rec->f09 + 1;
        break;
    case 5:
        rec->state = rec->state - 1;
        if (rec->state == 0) { /* reread of the stored state: caching it in a u8 local gives 8 differing lines, 352 -> 348 B (formlint) */
            rec->f08 = 1;
            rec->f09 = 0;
            rec->state = 0x2D;
            PS1_SET_HALF_PAIR(group->f30C, group->f30E, 2, 0x48C);
        }
        break;
    }
}

void Stg_interactive_object_take_damage(StgRec *);

/* Switch on f09: case 0 sets f09 = 1 and falls into case 1, which decrements the byte at +0xA
 * (state) and, when it reaches 0, sets f08 = 3 and f09 = 0. Other values do nothing.
 * Stg_interactive_object_take_damage(rec) is called afterwards in every case.
 * Slot 1 of the interactive object's f08 table St14_interactive_object_handlers: ticks its countdown and steps on when it runs out; damage through func_80107488. */
void Stg_interactive_object_countdown(StgRec *rec) {
    u8 step = rec->f09;
    u8 left;

    switch (step) {
    case 0:
        rec->f09 = step + 1;
    case 1:
        left = rec->state - 1; /* the countdown byte (state) */
        rec->state = left;
        if (left == 0) {
            rec->f08 = 3;
            rec->f09 = 0;
        }
        break;
    }
    Stg_interactive_object_take_damage(rec);
}

s32 Stg_interactive_object_spawn_ahead(StgRec *rec);

/* Switch on f09, with the halfword at +0x308 as flags. Case 0: f09++ when mask 0x0001 of the
 * flags is set. Cases 1, 3, 5: when Stg_interactive_object_spawn_ahead(r) returns nonzero in its low byte, state =
 * 4 and f09++. Cases 2, 4, 6: state-- and f09++ when state is then 0. Case 7: f08 = 1, f09 =
 * 0, state = 0x1E. Stg_interactive_object_take_damage(r) is called afterwards in every case.
 * Slot 3 of the interactive object's f08 table St14_interactive_object_handlers: once group flag 1 of +0x308 is set it tries a spawn (Stg_interactive_object_spawn_ahead) on each update; damage through Stg_interactive_object_take_damage. */
void Stg_interactive_object_spawn_three(StgRec *r) {
    u8 left;
    u16 *flags = &r->f308;

    switch (r->f09) {
    case 0:
        if (*flags & 1) {
            r->f09 = (u8) (r->f09 + 1);
        }
        break;
    case 1:
    case 3:
    case 5:
        if (Stg_interactive_object_spawn_ahead(r) & 0xFF) {
            r->state = 4;
            r->f09 = (u8) (r->f09 + 1);
        }
        break;
    case 2:
    case 4:
    case 6:
        left = r->state - 1;
        r->state = left;
        if (!(left & 0xFF)) {
            r->f09 = (u8) (r->f09 + 1);
        }
        break;
    case 7:
        r->f08 = 1;
        r->f09 = 0;
        r->state = 0x1E;
        break;
    default:
        break;
    }
    Stg_interactive_object_take_damage(r);
}

/* fx = Pool_take_small_effect(); when it is non-NULL: fx->kind = 5, f2 = 0x80, f3 = 0, f38 = the StgPos
 * at +0x310 of the record, then Stage_pickup_drop_first(rec, &rec->pos) and Pool_defer_class20_free(rec).
 * Nothing happens when fx is NULL.
 * Slot 4 of the interactive object's f08 table St14_interactive_object_handlers; Stg_interactive_object_take_damage selects it when f6E <= 0 after a hit. */
void Stg_interactive_object_destroy(StgRec *rec) {
    StgFx *fx = (StgFx *)Pool_take_small_effect();

    if (fx != 0) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0;
        fx->pos = *(StgPos *)((u8 *)rec + 0x310); /* PS1-layout */
        Stage_pickup_drop_first(rec, &rec->pos);
        Pool_defer_class20_free((u8 *)rec);
    }
}

/* Calls Pool_defer_class20_free(h). */
void St14_defer_record_3C0_free_8B04(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    Pool_defer_class20_free(record_bytes);
}

/* Readiness test of a stage record: 1 when scene flag 0x400 + f0C is still clear and the
 * signed byte f0E is set (not -1), else 0. Callers test only the low byte. Written as an
 * early return: a single `return a && b` form turns into gcc's store-flag tail. */
s32 Stg_interactive_object_available(StgRec *obj) {
    if (Sce_flag_test(obj->f0C + 0x400) != 0 || (s8)obj->f0E == -1) {
        return 0;
    }
    return 1;
}

s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);
/* Copies the StgPos at +0x180 of rec into the StgPos at +0xC4 of rec and the player's pos
 * into the player's fC4. With sp20 = {2, 9, 4}, calls Actor_probe_target_direction(rec, Player_work, sp20,
 * sp10); returns 0 when mask 0x10 of its result is set, 1 otherwise. */
s32 Stg_interactive_object_facing_test(StgRec *rec) {
    s32 probe_result[4];
    s16 probe_args[3];

    *(StgPos *)((u8 *)rec + 0xC4) = *(StgPos *)((u8 *)rec + 0x180); /* PS1-layout */
    ((PL_WORK *)Player_work)->fC4 = ((PL_WORK *)Player_work)->pos;
    probe_args[0] = 2;
    probe_args[1] = 9;
    probe_args[2] = 4;
    if (Actor_probe_target_direction((u8 *)rec, Player_work, probe_args, probe_result) & 0x10) {
        return 0;
    }
    return 1;
}

/* Takes the word at f320 (vx and vy together); dmg is its low 24 bits. When dmg != 0 and mask
 * 0x38000000 of the word is set (any bit): fB2 = f6E, f6E -= dmg, f30A = 0xA, and when f6E <=
 * 0, f08 = 4 and f09 = 0; then f15E = 0x7FFF (inside the outer test, after the inner one).
 * Called each frame by Stg_interactive_object_countdown and by slot 3 of the interactive object's f08 table St14_interactive_object_handlers; at f6E <= 0 it selects slot 4. */
void Stg_interactive_object_take_damage(StgRec *rec) {
    u32 damage;
    u32 hit_word;

    hit_word = *(u32 *)&rec->f320; /* vx and vy as one word */
    damage = hit_word & (0x1000000 - 1); /* low 24 bits: the damage amount */
    if ((damage != 0) && (hit_word & 0x38000000)) {
        rec->fB2 = rec->f6E;
        rec->f6E -= damage;
        rec->f30A = 0xA;
        if (rec->f6E <= 0) {
            rec->f08 = 4;
            rec->f09 = 0;
        }
        rec->f15E = 0x7FFF;
    }
}

/* Writes a StgPos to *dst and returns dst. x = (s16)px, z = pz; when (s16)pz < 0: z and x are
 * negated and 0x800 is added to the angle. Builds a local matrix (0x1000 in words 0, 2 and 4,
 * zeros in 1 and 5 to 7, word 3 = 0), calls RotMatrixY(angle, mtx), then ApplyMatrixSV(mtx, {x,
 * py, -z}, out) and stores out at dst.
 * Stg_interactive_object_setup turns its box corner by the heading f56 with it. */
void *Stg_turn_offset_by_heading(void *dst, s32 angle, s16 pz, s16 py, s32 px) {
    StgPos in;
    StgPos out;
    s32 mtx[8];
    s16 pz_abs;
    s16 px_adj;
    s32 ang;

    ang = angle;
    pz_abs = pz;
    px_adj = px;
    if (pz < 0) {
        pz_abs = -pz;
        px_adj = -px;
        ang += 0x800;
    }
    mtx[0] = 0x1000;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY(ang, (MATRIX *)mtx);
    in.x = px_adj;
    in.y = py;
    in.z = -pz_abs;
    ApplyMatrixSV((MATRIX *)mtx, (SVECTOR *)&in, (SVECTOR *)&out);
    *(StgPos *)dst = out;
    return dst;
}

/* Takes a record from Pool_take_class60_actor and, when there is one, sets it up as kind 6 (flag 3) at
 * rec's position raised by 0x3C (fix = pos << 16), with f64 = rec's f56, f9C = 0x20 and
 * fA0 = 0x10. rec's pos and fix are then restored from pos2/fix2 before
 * Sound_queue_command_at(0xB2, &rec->pos). Returns 1 when a record was taken, else 0.
 * Called by slot 3 of the interactive object's f08 table once per spawn; returns whether a record was taken. */
s32 Stg_interactive_object_spawn_ahead(StgRec *rec) {
    StgRec *spawned;
    StgMove *rec_move;
    StgMove *spawned_move;

    spawned = (StgRec *)Pool_take_class60_actor();
    if (spawned != NULL) {
        spawned_move = (StgMove *)spawned;
        rec_move = (StgMove *)rec;
        spawned->f00 = 3;
        spawned->f02 = 6;
        spawned->f03 = 0;
        Actor_move_by_heading((u8 *)rec, 0x6E, 0, 0);
        rec_move->pos.y -= 0x3C;
        spawned_move->pos = rec_move->pos;
        spawned_move->fix.x = (s32)((u32)spawned_move->pos.x << 0x10);
        spawned_move->fix.y = (s32)((u32)spawned_move->pos.y << 0x10);
        spawned_move->fix.z = (s32)((u32)spawned_move->pos.z << 0x10);
        spawned->f64 = rec->f56;
        spawned->f9C = 0x20;
        spawned->fA0 = 0x10;
        rec_move->pos = rec_move->pos2;
        rec_move->fix = rec_move->fix2;
        Sound_queue_command_at(0xB2, &rec_move->pos);
    }
    return spawned != NULL;
}

extern u32 St14_variant_actor_states[];
typedef void StgU8Fn(u8 *); /* St14_variant_actor_states holds St14_defer_record_3C0_free_9AEC, which takes the record as u8 * */

/* Saves the record's pos, fix and rot into pos2, fix2 and rot2, then runs the St14_variant_actor_states
 * handler for f08. When f03 == 2 and f08 != 0 it also plays sounds 0x190/0x191 (Sound_queue_command_at)
 * from the bytes at +0x64/+0x67, and it clears the word at +0x350 at the end. */
void Stg_actor_variant_run(ObjHdr *hdr) {
    u8 *h = (u8 *)hdr; /* PS1-layout */
    StgRec *rec = (StgRec *)h; /* PS1-layout */
    StgMove *m = (StgMove *)h; /* PS1-layout */
    u8 *tail;
    u8 *cnt;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    rec->f15E = 0x4210;
    rec->f1DA = rand();
    tail = h + 0x348; /* PS1-layout */
    cnt = h + 0x64; /* PS1-layout: the signed latch at +0x67 lies past StgBytes64 */
    /* NEEDED: caching the three rec->f08 reads changes 27 lines (472 -> 464 B). */
    if (rec->f03 == 2 && rec->f08 != 0) {
        rec->f00 |= 2;
    }
    PS1_FN(StgU8Fn, St14_variant_actor_states[rec->f08])((u8 *)rec);
    if (rec->f03 == 2) {
        if (rec->f08 != 0) {
            if (*(s8 *)(cnt + 3) /* PS1-layout */ != 0) {
                if (((StgBytes64 *)cnt)->red == 0) {
                    Sound_queue_command_at(0x190, &rec->pos);
                    *(s8 *)(cnt + 3) /* PS1-layout */ = 0;
                }
            }
            if (*(s8 *)(cnt + 3) /* PS1-layout */ == 0) {
                if (((StgBytes64 *)cnt)->red > 0) {
                    Sound_queue_command_at(0x191, &rec->pos);
                    *(s8 *)(cnt + 3) /* PS1-layout */ = 1;
                }
            }
            if ((s16)rec->f15E & 0x8000) {
                if (((StgBytes64 *)cnt)->blue == 0) {
                    rec->f00 &= 0xFD;
                }
            }
        }
        if (rec->f03 == 2 && getaddr(tail + 8) /* PS1-layout: the low 24 bits of the word at 0x350, read as a P_TAG address field (the 0xFFFFFF mask) */) {
            rec->f15E = 0x7FFF;
        }
    }
    *(u32 *)(tail + 8) /* PS1-layout */ = 0;
}

extern u8 St14_variant_actor_ground_probe_vector[];
void Stg_actor_variant_step(u8 *);
void Actor_reset_13_joint_scales(u8 *);
/* Sets the actor type, life and variant fields from the descriptor table.
 * Initializes the motion block, starts its animation and enters its first tick. */
/* FAKEMATCH(D7, edited body): holds the hit member address across Actor_anim_select_yaw_pose for the damage store (D7, 2026-10-26). The descriptor byte 0xB store is written ahead of the f1DC..fCA stores (Carry Q1, user 2026-11-11: the asm loads it first, and that load through the descriptor table cannot move above the may-alias byte stores through actor). */
void Stg_actor_variant_init(u8 *obj) {
    StgRec *actor = (StgRec *)obj; /* PS1-layout: the table is called with u8 * */
    StgVariantHit *hit;
    s32 type_life;

    Actor_reset_13_joint_scales((u8 *)actor);
    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, 0);
    actor->scale_xy = 0x01000100;
    STG_SET_SCALEZ_COLOUR(actor, 0x100, 0); /* f15E is stored again below: the original stores the word, then the colour */
    actor->f78 = (s32)PS1_A(St14_variant_actor_ground_probe_vector);
    STG_SET_BYTE_QUAD(((StgVariantRec *)actor)->colour_r, ((StgVariantRec *)actor)->colour_g,
                      ((StgVariantRec *)actor)->colour_b, ((StgVariantRec *)actor)->sound_latch, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(actor->f70, actor->f71, actor->f72, actor->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(actor->f74, actor->f75, actor->f76, actor->f77, 0, 0, 0, 0);
    actor->f386 = 0;
    actor->f73 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xA];
    ((StgVariantRec *)actor)->descriptor_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB]; /* Carry Q1 (user 2026-11-11): stored ahead of the f1DC..fCA stores, as the asm loads it first */
    actor->f1DC = 0;
    actor->f1D8 = 0;
    actor->f1DD = 0x1E;
    ((StgVariantRec *)actor)->sound_latch = 0;
    actor->fCA = 0;
    Chase_init((u8 *)actor + 0x368, 5, -0x60); /* PS1-layout */
    type_life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
    hit = &((StgVariantRec *)actor)->hit;
    actor->f6E = type_life;
    actor->fB0 = type_life;
    actor->fB2 = type_life;
    actor->f08 = 1;
    if (actor->f03 == 0) {
        actor->vel_x = 0x50;
        actor->f09 = 0;
        actor->state = 0;
        actor->f0F = 0;
        actor->anim_id = 1;
        actor->f385 = 0x78;
        actor->f384 = 0;
    } else {
        actor->f08 = 3;
        actor->vel_x = 0x1E0;
        actor->anim_id = 0;
        actor->f385 = 0x78;
        actor->f384 = 0;
    }
    actor->f15E = 0x4210;
    actor->accel_y = 0x30;
    Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0); /* (u8) kept: fAC is s8, the plain form loads it with lb where the original has lbu (1 differing line) */
    hit->damage = 0;
    Stg_actor_variant_step((u8 *)actor);
}

extern u32 St14_actor_variant_state_handlers[];
void Stg_actor_ground_follow(StgRec *rec);

/* The hit-mask bytes at +0xC4 of the record as these handlers hold them through one pointer (PS1-layout, offsets from the record start in the
 * comments): f6 is StgRec fCA (flag bits 0x01..0x80), f7 is fCB (the hit countdown cleared when the 0x80 flag is set), f4 is fC8
 * (the descriptor flags halfword, OR-ed into the packet mode). Readers: Stg_actor_variant_step (f4, f6, f7) and Stg_actor_close_end (f6, f7).
 * Same layout as st13's St13GrpC4 (and st09's St09GrpC4 on the m7-subrec1 branch). */
typedef struct {
    u8 pad0[0x4];
    u16 descriptor_flags;         /* 0xC8 (StgRec fC8, the descriptor flags; Stg_actor_approach_chase and Stg_actor_close_face_player set it by name) */
    u8 action_flags;          /* 0xCA (StgRec fCA) */
    u8 f7;          /* 0xCB (StgRec fCB) */
} St14GrpC4;
PS1_LAYOUT(St14GrpC4, 8);
/* Per-frame handler. Clears fCA mask 0x08 and sets it when Chase_step_toward_player(record_bytes + 0x368, record_bytes)
 * is nonzero; counts f1DD and the halfword f1D8 down when nonzero. dmg = the word at +0x350 &
 * 0x00FFFFFF. With dmg != 0: f1DC++ when f09 == 1, fB2 = f6E, f6E -= dmg, f1D8 += dmg; if f6E
 * <= 0, f09 = 7 and fCA &= 0xFD; otherwise f15E = 0x7FFF and one of two reactions. When (fCA
 * mask 0x10 is clear and f1D8 >= descriptor byte 9 of D_80098844[f02]) or word mask 0x20000000
 * is set, then when f09 != 5 sound 0xA2, f09 = 6, a Bearing_turn_quadrant turn and state 0 or 1;
 * when that test is false, sound 0xA0 and f1DC/f1DD handling that can set f09 = 5 or 6. With
 * dmg == 0, f09 not 2, 3, 4, 5 or 8 and fCA mask 0x10 clear: decrements the signed byte at
 * +0x386 when nonzero, then with fCA mask 0x08 set and f09 != 1 picks f09 (0, 3 or 4) and
 * state (0, 5 or 6) from Bearing_in_opposed_windows_vec, f80 (0x80000, 0x1E847) and that byte (f09 = 1 and
 * state = 0 for a nonzero Bearing_in_opposed_windows_vec result with f80 above 0x80000), and afterwards, when f09 == 0,
 * state == 6 and fAC != 1, sets fAC = 1 and calls Actor_anim_select_yaw_pose(record_bytes, 1, 0); with the mask clear
 * and f09 == 0, state == 6 it resets f44 (0x50), state, f0F, bytes +0x384/+0x385 and fCA &= 0x7E. Then in every path:
 * calls St14_actor_variant_state_handlers[f09](record_bytes);
 * sound 0x159 when mask 0x04 of fA6 is set, else 0x15A when mask 0x08 is set; Stg_actor_ground_follow
 * unless f09 is 5, 6 or 7; Nearobj_append_single for the sub-record at +0x348 (last argument 0x80 only
 * when f03 == 2 and f00 mask 0x02 is clear, else 0; when f03 == 2, mask 0x8000 of (s16)f15E is
 * set and byte +0x66 is 0, f00 mask 0x02 is cleared first), and twice more with positions offset by
 * ApplyMatrix when fCA mask 0x02 is set; Shadow_queue_actor(record_bytes, 0xA0, 0x200, 0) when f03 != 2 and
 * f00 mask 0x02 is set.
 * Slot 1 of the actor variant's state table (St14_variant_actor_states), after Stg_actor_variant_init: the per-frame step. */
void Stg_actor_variant_step(u8 *record_bytes) {
    u32 dmg;
    u32 v;
    u32 fl;
    SVECTOR in;
    VECTOR out;
    u8 *sub = record_bytes + 0x348; /* PS1-layout */
    St14GrpC4 *c4 = (St14GrpC4 *)(record_bytes + 0xC4); /* PS1-layout */
    u8 *p1D8 = record_bytes + 0x1D8; /* PS1-layout */
    StgBytes64 *p64 = (StgBytes64 *)(record_bytes + 0x64); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;

    ((StgRec *)record_bytes)->fCA &= 0xF7;
    if (Chase_step_toward_player(record_bytes + 0x368 /* PS1-layout */, record_bytes) != 0) {
        ((StgRec *)record_bytes)->fCA |= 8;
    }
    if (((StgRec *)record_bytes)->f1DD != 0) {
        ((StgRec *)record_bytes)->f1DD--;
    }
    if (*(u16 *)&((StgRec *)record_bytes)->f1D8 != 0) { /* PS1-layout: f1D8 is read as unsigned (lhu) here and below */
        *(u16 *)&((StgRec *)record_bytes)->f1D8 -= 1;
    }
    dmg = ((StgVariantRec *)record_bytes)->hit.damage & 0x00FFFFFF; /* the low 24 bits of the word are the damage taken (not an OT link) */
    if (dmg != 0) {
        if (((StgRec *)record_bytes)->f09 == 1) {
            ((StgRec *)record_bytes)->f1DC++;
        }
        ((StgRec *)record_bytes)->fB2 = ((StgRec *)record_bytes)->f6E; /* the old value first: with a local copy cc1 loads f6E once and the loads differ */
        ((StgRec *)record_bytes)->f6E -= dmg;
        *(u16 *)&((StgRec *)record_bytes)->f1D8 += dmg;
        if (((StgRec *)record_bytes)->f6E <= 0) {
            ((StgRec *)record_bytes)->f09 = 7;
            ((StgRec *)record_bytes)->fCA &= 0xFD;
        } else {
            ((StgRec *)record_bytes)->f15E = 0x7FFF;
            if ((!(((StgRec *)record_bytes)->fCA & 0x10) && *(u16 *)&((StgRec *)record_bytes)->f1D8 >= PS1_P(u8, PS1_P(u32, D_80098844)[((StgRec *)record_bytes)->f02])[9]) || (((StgVariantRec *)record_bytes)->hit.damage & 0x20000000)) {
                if (((StgRec *)record_bytes)->f09 != 5) {
                    Sound_queue_command_at(0xA2, &((StgRec *)record_bytes)->pos);
                    c4->action_flags = (c4->action_flags | 0x10) & 0xDF;
                    *(s16 *)p1D8 = 0;
                    p1D8[4] = 0; /* PS1-layout */
                    p1D8[5] = 0x1E; /* PS1-layout: f1DD */
                    ((StgRec *)record_bytes)->f09 = 6;
                    v = Bearing_turn_quadrant(&((StgRec *)record_bytes)->pos, sub + 0x10, ((StgRec *)record_bytes)->f56, 0); /* PS1-layout */
                    ((StgRec *)record_bytes)->vel_x = 0xC0;
                    ((StgRec *)record_bytes)->vel_y = -0xC0;
                    c4->action_flags &= 0xFD;
                    ((StgRec *)record_bytes)->f56 = (v + 0x800) & 0xFFF;
                    if (!(v & 0xFFFF0000)) {
                        ((StgRec *)record_bytes)->state = 0;
                        ((StgRec *)record_bytes)->anim_id = 8;
                        Actor_anim_select_yaw_pose(record_bytes, 8, 0);
                    } else {
                        ((StgRec *)record_bytes)->state = 1;
                        ((StgRec *)record_bytes)->anim_id = 0xA;
                        Actor_anim_select_yaw_pose(record_bytes, 0xA, 0);
                    }
                }
            } else {
                Sound_queue_command_at(0xA0, &((StgRec *)record_bytes)->pos);
                if (((StgRec *)record_bytes)->f1DD != 0) {
                    if (((StgRec *)record_bytes)->f1DC == 2 && ((StgRec *)record_bytes)->f09 != 5) {
                        ((StgRec *)record_bytes)->f09 = 5;
                        ((StgRec *)record_bytes)->state = 0;
                        ((StgRec *)record_bytes)->anim_id = 6;
                        Actor_anim_select_yaw_pose(record_bytes, 6, 0);
                        ((StgRec *)record_bytes)->fCA |= 0x40;
                    }
                } else {
                    ((StgRec *)record_bytes)->f1DD = 0x1E;
                    ((StgRec *)record_bytes)->f1DC = 0;
                    if (Bearing_in_opposed_windows_vec((VECTOR *)(record_bytes + 0x1C) /* PS1-layout */, ((StgRec *)record_bytes)->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) == 0 && ((StgRec *)record_bytes)->f09 != 8) {
                        ((StgRec *)record_bytes)->f09 = 6;
                        ((StgRec *)record_bytes)->state = 4;
                        Bearing_step_yaw((SVECTOR *)&((StgRec *)record_bytes)->pos, (SVECTOR *)&pl->pos, ((StgRec *)record_bytes)->f56, ((StgRec *)record_bytes)->f382);
                        ((StgRec *)record_bytes)->anim_id = 0xD;
                        Actor_anim_select_yaw_pose(record_bytes, 0xD, 0);
                    }
                }
            }
        }
    } else {
        /* one != per state: a range test ((u32)(f09 - 2) >= 2U) drops the zero-extension of f09 the original has before the compare with 8 */
        if (((StgRec *)record_bytes)->f09 != 2 && ((StgRec *)record_bytes)->f09 != 3 && ((StgRec *)record_bytes)->f09 != 4 && ((StgRec *)record_bytes)->f09 != 5 && !(((StgRec *)record_bytes)->fCA & 0x10) && ((StgRec *)record_bytes)->f09 != 8) {
            if (((StgRec *)record_bytes)->f386 != 0) {
                ((StgRec *)record_bytes)->f386 -= 1;
            }
            if (((StgRec *)record_bytes)->fCA & 8) {
                if (((StgRec *)record_bytes)->f09 != 1) {
                    if (Bearing_in_opposed_windows_vec((VECTOR *)(record_bytes + 0x1C) /* PS1-layout */, ((StgRec *)record_bytes)->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) != 0) {
                        if ((u32)((StgRec *)record_bytes)->f80 > 0x80000U) {
                            ((StgRec *)record_bytes)->f09 = 1;
                            ((StgRec *)record_bytes)->state = 0;
                        } else if ((u32)((StgRec *)record_bytes)->f80 <= 0x1E847U && ((StgRec *)record_bytes)->f386 == 0) {
                            if (((StgRec *)record_bytes)->f03 != 2) {
                                ((StgRec *)record_bytes)->f09 = 3;
                                ((StgRec *)record_bytes)->state = 0;
                            } else {
                                ((StgRec *)record_bytes)->f09 = 3;
                                ((StgRec *)record_bytes)->state = 5;
                                p64->blue = 0;
                                p64->green = 0;
                                p64->red = 0;
                            }
                            *(s16 *)(sub + 0x3A) = 0x80; /* PS1-layout */
                        } else {
                            ((StgRec *)record_bytes)->f09 = 0;
                            ((StgRec *)record_bytes)->state = 6;
                            if (!(c4->action_flags & 0x80)) {
                                c4->f7 = 0;
                                c4->action_flags |= 0x80;
                            }
                            *(s16 *)(sub + 0x3A) = 0x10; /* PS1-layout */
                            if (((StgRec *)record_bytes)->f03 != 2 && !(c4->action_flags & 1)) {
                                ((StgRec *)record_bytes)->f09 = 4;
                                ((StgRec *)record_bytes)->anim_id = 5;
                                c4->action_flags = (c4->action_flags | 3) & 0x7F;
                                Actor_anim_select_yaw_pose(record_bytes, *(u8 *)&((StgRec *)record_bytes)->anim_id, 0);
                            }
                        }
                    } else {
                        ((StgRec *)record_bytes)->f09 = 0;
                        ((StgRec *)record_bytes)->state = 6;
                        if (!(((StgRec *)record_bytes)->fCA & 0x80)) {
                            ((StgRec *)record_bytes)->fCB = 0;
                            ((StgRec *)record_bytes)->fCA |= 0x80;
                        }
                        ((StgRec *)record_bytes)->f382 = 0x10;
                        if ((u32)((StgRec *)record_bytes)->f80 <= 0x1E847U && ((StgRec *)record_bytes)->f386 == 0) {
                            if (((StgRec *)record_bytes)->f03 != 2) {
                                ((StgRec *)record_bytes)->f09 = 3;
                                ((StgRec *)record_bytes)->state = 0;
                            } else {
                                ((StgRec *)record_bytes)->f09 = 3;
                                ((StgRec *)record_bytes)->state = 5;
                                p64->blue = 0;
                                p64->green = 0;
                                p64->red = 0;
                            }
                            c4->action_flags &= 0x7F;
                            *(s16 *)(sub + 0x3A) = 0x80; /* PS1-layout */
                        }
                    }
                }
                if (((StgRec *)record_bytes)->f09 == 0 && ((StgRec *)record_bytes)->state == 6 && *(u8 *)&((StgRec *)record_bytes)->anim_id != 1) {
                    ((StgRec *)record_bytes)->anim_id = 1;
                    Actor_anim_select_yaw_pose(record_bytes, 1, 0);
                }
            } else if (((StgRec *)record_bytes)->f09 == 0) {
                if (((StgRec *)record_bytes)->state == 6) { /* nested: f09 == 0 && state == 6 together would be one word compare */
                    ((StgRec *)record_bytes)->vel_x = 0x50;
                    ((StgRec *)record_bytes)->state = 0;
                    ((StgRec *)record_bytes)->f0F = 0;
                    ((StgRec *)record_bytes)->f385 = 0x78;
                    ((StgRec *)record_bytes)->f384 = 0;
                    ((StgRec *)record_bytes)->fCA &= 0x7E;
                }
            }
        }
    }
    PS1_FN(StgFn, St14_actor_variant_state_handlers[((StgRec *)record_bytes)->f09])((StgRec *)record_bytes);
    fl = *(u8 *)&((StgRec *)record_bytes)->fA6;
    if (fl & 4) {
        Sound_queue_command_at(0x159, &((StgRec *)record_bytes)->pos);
    } else if (fl & 8) {
        Sound_queue_command_at(0x15A, &((StgRec *)record_bytes)->pos);
    }
    if (((StgRec *)record_bytes)->f09 != 5 && ((StgRec *)record_bytes)->f09 != 6 && ((StgRec *)record_bytes)->f09 != 7) {
        Stg_actor_ground_follow((StgRec *)record_bytes);
    }
    /* nested, with the same copy and call in each arm: f03 == 2 && !(f00 & 2) together would be one word compare */
    if (((StgRec *)record_bytes)->f03 == 2) {
        if (((s16)((StgRec *)record_bytes)->f15E & 0x8000) && p64->blue == 0) {
            ((StgRec *)record_bytes)->f00 &= 0xFD;
        }
        if (!(((StgRec *)record_bytes)->f00 & 2)) {
            *(SVECTOR *)sub = ((StgRec *)record_bytes)->f180[0];
            Nearobj_append_single(sub, 0x50, 0, 0x8000, ((StgRec *)record_bytes)->f01, sub + 8 /* PS1-layout */, (s8)((StgRec *)record_bytes)->f73 | 0x4080000, 0x800000, 0x80);
        } else {
            *(SVECTOR *)sub = ((StgRec *)record_bytes)->f180[0];
            Nearobj_append_single(sub, 0x50, 0, 0x8000, ((StgRec *)record_bytes)->f01, sub + 8 /* PS1-layout */, (s8)((StgRec *)record_bytes)->f73 | 0x4080000, 0x800000, 0);
        }
    } else {
        *(SVECTOR *)sub = ((StgRec *)record_bytes)->f180[0];
        Nearobj_append_single(sub, 0x50, 0, 0x8000, ((StgRec *)record_bytes)->f01, sub + 8 /* PS1-layout */, (s8)((StgRec *)record_bytes)->f73 | 0x4080000, 0x800000, 0);
    }
    if (c4->action_flags & 2) {
        in.vx = 0;
        in.vy = 0x4D0;
        in.vz = -0x20;
        ApplyMatrix((MATRIX *)(record_bytes + 0x228) /* PS1-layout */, &in, &out);
        ((StgVariantHit *)sub)->position.x = *(u16 *)&((StgRec *)record_bytes)->f180[2].vx + out.vx;
        ((StgVariantHit *)sub)->position.y = *(u16 *)&((StgRec *)record_bytes)->f180[2].vy + out.vy;
        ((StgVariantHit *)sub)->position.z = *(u16 *)&((StgRec *)record_bytes)->f180[2].vz + out.vz;
        Nearobj_append_single(sub, 0x28, 0, 0x8000, ((StgRec *)record_bytes)->f01, sub + 0x18 /* PS1-layout */, c4->descriptor_flags | 0x5080000, 0, 0x80);
        ApplyMatrix((MATRIX *)(record_bytes + 0x268) /* PS1-layout */, &in, &out);
        ((StgVariantHit *)sub)->position.x = *(u16 *)&((StgRec *)record_bytes)->f180[4].vx + out.vx;
        ((StgVariantHit *)sub)->position.y = *(u16 *)&((StgRec *)record_bytes)->f180[4].vy + out.vy;
        ((StgVariantHit *)sub)->position.z = *(u16 *)&((StgRec *)record_bytes)->f180[4].vz + out.vz;
        Nearobj_append_single(sub, 0x28, 0, 0x8000, ((StgRec *)record_bytes)->f01, sub + 0x18 /* PS1-layout */, c4->descriptor_flags | 0x5080000, 0, 0x80);
    }
    if (((StgRec *)record_bytes)->f03 != 2 && (((StgRec *)record_bytes)->f00 & 2)) {
        Shadow_queue_actor(record_bytes, 0xA0, 0x200, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St14_defer_record_3C0_free_9AEC(u8 *rec) {
    Pool_defer_class20_free(rec);
}

extern s8 Game_stage[];
void Actor_anim_tick_b(void *rec);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
/* When f80 <= 0x80000 (unsigned) or the halfword Game_stage == STAGE_AREA(STAGE_SUB_CITY, 2): f08 = 1, f09 = 5, state
 * = 0, fAC = 6, Actor_anim_select_yaw_pose(rec, 6, 0), fCA |= 0x40; otherwise Actor_anim_tick_b(rec). Then,
 * in both cases, when f03 == 2: the halfword f15E = -0x8000 and bytes +0x64 to +0x66 = 0. */
void Stg_actor_variant_wait_player_near(u8 *record_bytes) {
    StgRec *rec = (StgRec *)record_bytes; /* PS1-layout: St14_variant_actor_states is called with u8 *, as St14_defer_record_3C0_free_9AEC takes it */
    StgBytes64 *colour_bytes;

    colour_bytes = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
    if (((u32)rec->f80 <= 0x80000U) || (PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) /* one lhu over the stage and the area */ == STAGE_AREA(STAGE_SUB_CITY, 2))) {
        rec->f08 = 1;
        rec->f09 = 5;
        rec->state = 0;
        rec->anim_id = 6;
        Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
        rec->fCA |= 0x40;
    } else {
        Actor_anim_tick_b(rec);
    }
    if (rec->f03 == 2) {
        *(s16 *)&rec->f15E = -0x8000;
        colour_bytes->blue = 0;
        colour_bytes->green = 0;
        colour_bytes->red = 0;
    }
}

extern u32 St14_patrol_states[];

/* Colour-fade step of a stage object: runs the state handler St14_patrol_states[state]; while f03 is 2 it packs the three 5-bit colour
 * channels kept in the bytes at +0x64..+0x66 into the colour halfword f15E (red | green << 5 | blue << 10), lowers the first
 * two channels by 4 each frame and, once the first drops below zero, zeroes both and sets bit 0x8000 of f15E; with that bit
 * set the third channel counts down by one to zero. The object's kind is not shown by the code. */
void Stg_actor_patrol_step(StgRec *obj) {
    StgBytes64 *chan = (StgBytes64 *)((u8 *)obj + 0x64); /* PS1-layout: the three colour bytes at 0x64..0x66 */
    s32 red, green, blue;

    PS1_FN(StgFn, St14_patrol_states[obj->state])(obj);
    if (obj->f03 == 2) {
        red = chan->red & 0x1F;
        green = chan->green & 0x1F;
        blue = chan->blue & 0x1F;
        obj->f15E = red | ((u32)green << 5) | ((u32)blue << 10);
        chan->red -= 4;
        chan->green -= 4;
        if (chan->red < 0) {
            chan->red = 0;
            chan->green = 0;
            obj->f15E |= 0x8000;
        }
        if ((s16)obj->f15E & 0x8000) {
            chan->blue--;
            if (chan->blue < 0) {
                chan->blue = 0;
            }
        }
    }
}

void Stg_actor_patrol_turn_back(StgRec *h);
/* When fC4 mask 0xF00 is set: f380 = (f56 + 0x800) & 0xFFF, state = 5, fAC = 0xE when f56 >
 * f380 else 0xD, Actor_anim_select_yaw_pose(rec, fAC, 0), Stg_actor_patrol_turn_back(rec) and return. Otherwise
 * Actor_move_by_heading(rec, f44, 0, 0); then when f385 != 0 it is decremented. When f385 == 0 and
 * fA6 == 1 (other fA6: nothing): unless f1DA mask 0x01 is set, byte +0x384++ when (s8)f0F == 0
 * and, if that byte is then not 1, f385 = 0x78, f0F = 0 and return; otherwise state = 3, f0D =
 * -0x80, f0E = 0, f0F = 3, the StgPos at +0x378 = pos, f385 = 0xA, byte +0x384 = 0, f380 =
 * f56. */
void Stg_actor_patrol_walk(StgRec *rec) {
    s8 timer;
    s32 grp;

    if (rec->fC4 & 0xF00) {
        rec->f380 = (rec->f56 + 0x800) & 0xFFF;
        rec->state = 5;
        if (rec->f56 > rec->f380) {
            rec->anim_id = 0xE;
        } else {
            rec->anim_id = 0xD;
        }
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        Stg_actor_patrol_turn_back((StgRec *)rec);
        return;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    timer = rec->f385;
    if (timer == 0) {
        grp = rec->fA6;
        if (grp == 1) {
            if (!(rec->f1DA & 1)) {
                if (*(s8 *)&rec->f0F == 0) {
                    rec->f384 += 1;
                }
                if (rec->f384 != grp) {
                    rec->f385 = 0x78;
                    rec->f0F = 0;
                    return;
                }
            }
            rec->state = 3;
            rec->f0D = -0x80;
            rec->f0E = 0;
            rec->f0F = 3;
            *(StgPos *)((u8 *)rec + 0x378) = rec->pos; /* PS1-layout */
            rec->f385 = 0xA;
            rec->f384 = 0;
            rec->f380 = rec->f56;
        }
    } else {
        rec->f385 = timer - 1;
    }
}

/* When (s8)f0E == 0, f56 steps down by 0x40 unless it already equals (f380 - 0x400) & 0xFFF;
 * when f0E is nonzero it steps up by 0x40 unless it equals (f380 + 0x400) & 0xFFF. In the
 * equal cases state = 2 and f385 = 5 instead. In every case f56 is then reduced to its low 12
 * bits. */
void Stg_actor_reaction_turn_quarter(StgRec *h) {
    u8 *raw = (u8 *)h;
    StgRec *r;
    s16 next; /* s16 kept: an s32 gives 17 differing lines, 136 -> 116 B (formlint) */

    r = (StgRec *)raw;
    if ((s8) r->f0E == 0) {
        if (r->f56 == ((r->f380 - 0x400) & 0xFFF)) { /* r->f380 read twice: one cached local gives 5 differing lines (formlint) */
            goto arrived;
        }
        next = r->f56 - 0x40;
        goto store;
    }
    if (r->f56 != ((r->f380 + 0x400) & 0xFFF)) {
        goto store_up;
    }
arrived:
    r->state = 2;
    r->f385 = 5;
    goto masked;
store_up:
    next = r->f56 + 0x40;
store:
    r->f56 = next;
masked:
    r->f56 = (u16) r->f56 & 0xFFF;
}

/* f385 -= 1 (byte); when the byte is 0 afterwards: f44 = 0x50, f385 = 0x78, state = 0, fAC =
 * 1, fCA &= 0xFE, Actor_anim_select_yaw_pose(rec, 1, 0). */
void Stg_actor_patrol_resume_walk(StgRec *rec) {
    s32 timer;

    timer = *(u8 *)&rec->f385 - 1;
    *(u8 *)&rec->f385 = timer;
    /* low-byte zero test kept: a direct byte test emits andi 0xFF instead of the original sll 24, and a full-width test would lose the wraparound */
    if (((u32)timer << 0x18) == 0) {
        rec->vel_x = 0x50;
        *(u8 *)&rec->f385 = 0x78;
        rec->state = 0;
        rec->anim_id = 1;
        rec->fCA = rec->fCA & 0xFE;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
    }
}

/* state = 1, f385 = 0xA. When mask 0x01 of the halfword f1DA is set: f0E = 0 and fAC = 0xD;
 * otherwise f0E = 1 and fAC = 0xE. Then Actor_anim_select_yaw_pose(rec, fAC, 0). */
/* State 3 of the foe's patrol table (slot 3 of St14_patrol_states). */
void Stg_actor_patrol_look_start(StgRec *rec) {
    rec->state = 1;
    rec->f385 = 0xA;
    if ((u16)rec->f1DA & 1) {
        rec->f0E = 0;
        rec->anim_id = 0xD;
    } else {
        rec->f0E = 1;
        rec->anim_id = 0xE;
    }
    Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
}

/* Slot 4 of the patrol actor's state table St14_patrol_states (after Stg_actor_patrol_look_start, which sets f385 = 0xA):
 * When f385 == 0: state = 1; otherwise f385 is decremented. */
void Stg_actor_patrol_wait_timer(StgRec *rec) {
    if (rec->f385 == 0) {
        rec->state = 1;
        return;
    }
    rec->f385--;
}

/* When f56 equals f380: f44 = 0x50, state = 0, f0F = 0, byte +0x384 = 0, fAC = 1, fCA &= 0xFE,
 * Actor_anim_select_yaw_pose(h, 1, 0). Otherwise f56 moves by 0x80 (+ when f380 >= f56, - otherwise). In
 * both cases f56 is then reduced to its low 12 bits. */
void Stg_actor_patrol_turn_back(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    StgRec *r = (StgRec *)record_bytes;
    /* kept s16: widening changes the code (the function shrinks by 8 bytes) */
    s16 heading = r->f56;
    s32 target = r->f380;

    if (heading == target) {
        r->vel_x = 0x50;
        r->state = 0;
        r->f0F = 0;
        r->f384 = 0;
        r->anim_id = 1;
        r->fCA = r->fCA & 0xFE;
        Actor_anim_select_yaw_pose(record_bytes, 1, 0);
    } else {
        if (target >= heading) { /* the store sits in each arm: a shared temporary takes another register */
            r->f56 = heading + 0x80;
        } else {
            r->f56 = heading - 0x80;
        }
    }
    r->f56 = (u16)r->f56 & 0xFFF;
}

/* Turns f56 toward the player position Player_work_pos (Bearing_step_yaw, with f382) and moves by f44 (Actor_move_by_heading). When f03 is 2, f09 is 0 and
 * the state is 6 (the word at +0x08 masked 0xFFFF00) it does so for up to 0xB4 calls, counting in fCB, then clears the counter and the
 * state, sets f09 to 1 and clears mask 0x80 of fCA. Called by Stg_actor_update_fade. Family F301: st09 Stg_chase_player_timed, st0e Stg_chase_player_timed,
 * st14 Stg_chase_player_timed, st1d Stg_chase_player_timed_b and func_8010E278.
 * Slot 2 of st14's mode table (as st0e's Stg_chase_player_timed): the copy of Stg_chase_player_timed. */
/* FAKEMATCH(ps1-split, D7, edited body): the mode test reads f08..f0B as one word through PS1_GET_BYTE_QUAD_WORD (a cast word read over byte fields, refused 2026-11-03; R1, user 2026-11-19); the tail pointer is formed at the top and read after the calls on the last path (D7, refused 2026-11-02); functest st14_Stg_chase_player_timed */
void Stg_chase_player_timed(StgRec *rec) {
    StgTail348 *tail = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout: D7 R1, the asm forms this address at the top (addiu a1,s0,0x348)
                                                           * and reads f382 through it (lh a3,0x3A(a1)) on the last path, with no call between */

    if (rec->f03 == 2 && (PS1_GET_BYTE_QUAD_WORD(rec->f08, rec->f09, rec->state, rec->f0B) & 0xFFFF00) == 0x60000) {
        if (rec->fCB < 0xB4U) {
            rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, PLAYER_POS_SVECTOR(), rec->f56, rec->f382)) & 0xFFF;
            Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, 0, 0);
            rec->fCB++;
            return;
        }
        rec->fCB = 0;
        rec->f09 = 1;
        rec->state = 0;
        rec->fCA &= 0x7F;
        return;
    }
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, PLAYER_POS_SVECTOR(), rec->f56, tail->u38.h.f382)) & 0xFFF;
    Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, 0, 0);
}

extern u32 St14_approach_states[];
/* The copy of st0e/st13 Stg_state_tint_step.
 * An object-loop step: runs the record's per-state handler St14_approach_states[state], then, for a record with f03 == 2, steps its tint: while the countdown f387 is
 * zero it packs the three 5-bit channels in the bytes +0x64, +0x65, +0x66 into the halfword f15E with the top bit set, raises the +0x66 channel by one and,
 * once that reaches 0x10, clears the top bit, pins it at 0x10 and raises the other two by four (until the +0x64 one is 0x10); while f387 is non-zero it
 * counts it down and resets the tint to the bare top bit with the three channels cleared. What f15E colours is not read.
 * The same function as st13's Stg_state_tint_step (identical asm: tools/families.py). */
void Stg_state_tint_step(StgRec *obj) {
    StgBytes64 *ramp;
    s8 hold; /* s32: 10 differing lines, 272 -> 268 B */
    s32 tint;
    u8 n; /* u32 or s32: 17 differing lines */

    PS1_FN(StgFn, St14_approach_states[obj->state])(obj);
    /* PS1-layout: ramp is the three colour bytes at +0x64, +0x65, +0x66 of the record */
    ramp = (StgBytes64 *)((u8 *)obj + 0x64);
    if (obj->f03 == 2) {
        hold = *(s8 *)&obj->f387;
        if (hold == 0) {
            /* PS1-layout: the three 5-bit channels are read into narrow locals first (the original loads all three bytes before the masks);
             * as u32/s32: b0 12, b1 13, b2 4 differing lines; with the masks inline instead of locals: 13 to 16 lines. */
            u8 b0 = ramp->red & 0x1F;
            u8 b1 = ramp->green & 0x1F;
            u8 b2 = ramp->blue & 0x1F; /* u8: see above */
            obj->f15E = (b0 | (b1 << 5)) | ((u32)b2 << 10);
            /* PS1-layout: the +0x66 channel steps up */
            n = ramp->blue + 1;
            ramp->blue = n;
            tint = obj->f15E | (-0x8000);
            obj->f15E = tint;
            /* PS1-layout: the ramp bytes again */
            if (ramp->blue >= 0x10) {
                obj->f15E = tint & 0x7FFF;
                ramp->blue = 0x10;
                /* PS1-layout: channels +0x64, +0x65 */
                if (ramp->red != 0x10) {
                    ramp->red = ramp->red + 4;
                    ramp->green = ramp->green + 4;
                }
            }
        } else {
            obj->f387 = hold - 1;
            *(s16 *)&obj->f15E = -0x8000;
            /* PS1-layout: the three channels cleared */
            ramp->blue = 0;
            ramp->green = 0;
            ramp->red = 0;
        }
    }
}

/* State 0 of the foe's approach table (slot 0 of St14_approach_states).
 * fAC = 0, Actor_anim_select_yaw_pose(rec, 0, 0), f385 = 0xA, f1DE = 0x5A, state = 1, f387 = 1. */
void Stg_actor_approach_start(StgRec *rec) {
    rec->anim_id = 0;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f385 = 0xA;
    rec->f1DE = 0x5A;
    rec->state = 1;
    rec->f387 = 1;
}

/* f387 = 1. When f385 != 0: f385--, f56 = (f56 + Bearing_step_yaw(&pos, the player's pos, f56,
 * 0x80)) & 0xFFF and return. Otherwise fAC = 2, Actor_anim_select_yaw_pose(rec, 2, 0); when f03 == 2: f387
 * = 7 and bytes +0x64 to +0x66 = 0; then f44 = 0x1E0, state = 2, f382 = 0x10. */
void Stg_actor_approach_aim(StgRec *rec) {
    s8 t;

    rec->f387 = 1;
    t = rec->f385;
    if (t != 0) {
        rec->f385 = --t;
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, rec->f56, 0x80)) & 0xFFF;
        return;
    }
    rec->anim_id = 2;
    Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
    if (rec->f03 == 2) {
        StgBytes64 *fade = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */

        rec->f387 = 7;
        fade->red = 0;
        fade->green = 0;
        fade->blue = 0;
    }
    rec->vel_x = 0x1E0;
    rec->state = 2;
    rec->f382 = 0x10;
}

extern u8 Player_work_fix[]; /* Player_work + 0x1C (PL_WORK fix), a symbol of its own in the original */
extern s16 D_800B5206[];
void Stg_actor_approach_give_up(StgRec *rec);
extern u32 D_80098844;
void Stg_actor_update_fade(StgRec *);
/* When Bearing_in_opposed_windows_vec(&f1C, f56, 0x400, Player_work_fix, D_800B5206[0], 0x400) == 0 or f1DE == 0: if
 * f03 == 2 and f1DE == 0: f09 = 5, state = 0, fAC = 6, Actor_anim_select_yaw_pose(rec, 6, 0), fCA |= 0x40
 * and return; else state = 3, f385 = 0x14, fCB = 0, fCA |= 0x80, Stg_actor_approach_give_up(rec) and
 * return. Otherwise f1DE--; when f80 <= 0x1387F (unsigned): fAC = 4, f09 = 2, fCA |= 2,
 * Actor_anim_select_yaw_pose(rec, fAC, 0), Sound_queue_command_at(0x15B, &pos), the halfword +0xC8 = byte 0xC of
 * the descriptor D_80098844[f02], Stg_actor_update_fade(rec) and return; else Stg_chase_player_timed(rec). */
void Stg_actor_approach_chase(StgRec *rec) {
    /* NEEDED: rec->f1DE is read twice; cached in a local it is 26 differing lines */
    if ((Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x400, (VECTOR *)Player_work_fix, D_800B5206[0], 0x400) == 0) || (rec->f1DE == 0)) {
        if ((rec->f03 == 2) && (rec->f1DE == 0)) {
            rec->f09 = 5;
            rec->state = 0;
            rec->anim_id = 6;
            Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
            rec->fCA |= 0x40;
            return;
        }
        rec->state = 3;
        rec->f385 = 0x14;
        rec->fCB = 0;
        rec->fCA |= 0x80;
        Stg_actor_approach_give_up(rec);
        return;
    }
    rec->f1DE--;
    if ((u32)rec->f80 <= 0x1387F) {
        rec->anim_id = 4;
        rec->f09 = 2;
        rec->fCA |= 2;
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        Sound_queue_command_at(0x15B, &rec->pos);
        rec->fC8 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xC]; /* PS1-layout: descriptor byte +0xC */
        Stg_actor_update_fade(rec);
        return;
    }
    Stg_chase_player_timed(rec);
}

/* When fC4 mask 0xF00 is set: f44 = 0x50, state = 5, f09 = 0, f380 = (f56 + 0x800) & 0xFFF,
 * fAC = 0xE when f380 < f56 else 0xD, Actor_anim_select_yaw_pose(rec, fAC, 0), Stg_actor_patrol_turn_back(rec) and
 * return. Otherwise with f385 != 0: Actor_move_by_heading(rec, f44, 0, 0) and f385--; with f385 == 0
 * and fA6 != 1: Actor_move_by_heading(rec, f44, 0, 0) only; with f385 == 0 and fA6 == 1: f09 = 0 and
 * f44 = 0x50. */
void Stg_actor_approach_give_up(StgRec *rec) {
    if (rec->fC4 & 0xF00) {
        rec->vel_x = 0x50;
        rec->state = 5;
        rec->f09 = 0;
        rec->f380 = (rec->f56 + 0x800) & 0xFFF; /* NEEDED: rec->f56 is read twice; cached in a local it is 11 differing lines, 244 -> 248 B */
        if (rec->f380 < rec->f56) {
            rec->anim_id = 0xE;
        } else {
            rec->anim_id = 0xD;
        }
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        Stg_actor_patrol_turn_back((void *)rec); /* void *: the copies in other overlays declare this callee with a StgRec * or a u8 * parameter */
        return;
    }
    if (rec->f385 != 0) {
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        rec->f385 = rec->f385 - 1;
        return;
    }
    if (rec->fA6 != 1) {
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        return;
    }
    rec->f09 = 0;
    rec->vel_x = 0x50;
}

/* When f385 != 0 it is decremented; otherwise f09 = 0 and f44 = 0x50. */
void Stg_actor_approach_return_after_wait(StgRec *rec) {
    if (rec->f385 != 0) {
        rec->f385--;
        return;
    }
    rec->f09 = 0;
    rec->vel_x = 0x50;
}

/* Per-frame update: runs Stg_chase_player_timed while fA6 == 0 (f382 = 0x20). In f03 state 2
 * it packs the bytes +0x64..+0x66 into the 5:5:5 colour f15E and steps the
 * fade (bit 15 set until +0x66 reaches 0x10). On fA7 == -1, state 2 sets
 * f09 = 8 and state 0; others reset f09/f44, +0x382/+0x386 and fCA/fCB. */
void Stg_actor_update_fade(StgRec *rec) {
    StgBytes64 *fade = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
    u8 *group = (u8 *)rec + 0x348; /* PS1-layout: typed as StgTail348 the +0x3E byte store goes through rec (1 differing line, MJS 261205-215924-13e0d7) */
    St14GrpC4 *flags = (St14GrpC4 *)((u8 *)rec + 0xC4); /* PS1-layout */
    u32 tint;

    if (rec->fA6 == 0) {
        rec->f382 = 0x20;
        Stg_chase_player_timed(rec);
    }
    if (rec->f03 == 2) { /* f03 reread below, not cached: a local is 5 differing lines (formlint) */
        rec->f15E = (fade->red & 0x1F) | ((fade->green & 0x1F) << 5) | ((fade->blue & 0x1F) << 10); /* f0 reread below, not cached: a local is 35 differing lines, 340 -> 348 B (formlint) */
        fade->blue++;
        tint = rec->f15E | (-0x8000);
        rec->f15E = tint;
        if (fade->blue >= 0x10) {
            rec->f15E = tint & 0x7FFF;
            fade->blue = 0x10;
            if (fade->red != 0x10) {
                fade->red += 4;
                fade->green += 4;
            }
        }
    }
    if (rec->fA7 == -1) {
        if (rec->f03 != 2) {
            flags->action_flags &= 0xFD;
            rec->vel_x = 0x50;
            rec->f09 = 0;
            *(s16 *)(group + 0x3A) = 0x10; /* PS1-layout */
            group[0x3E] = 0x3C; /* PS1-layout */
            flags->action_flags |= 0x80;
            flags->f7 = 0;
        } else {
            rec->f09 = 8;
            rec->state = 0;
        }
    }
}

extern u32 St14_close_range_states[];

/* Runs the state handler of a stage record: calls the function that the table St14_close_range_states holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state(StgRec *obj) {
    PS1_FN(StgFn, St14_close_range_states[obj->state])(obj);
}

/* State 0 of the foe's close-range mode (slot 0 of St14_close_range_states).
 * step = Bearing_step_yaw(&pos, the player's pos, f56, f382); f56 = (f56 + step) & 0xFFF; when
 * (s16)step == 0: fAC = 3, fCA |= 2, Actor_anim_select_yaw_pose(rec, fAC, 0), state = 1 and the halfword
 * +0xC8 = byte 0xB of the descriptor D_80098844[f02]. */
void Stg_actor_close_face_player(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 step;
    s32 model;

    step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->f382);
    rec->f56 = (rec->f56 + step) & 0xFFF;
    if ((s16)step == 0) {
        rec->anim_id = 3;
        rec->fCA = rec->fCA | 2;
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id /* unsigned reload (lbu) of the s8 field, kept for the match */, 0);
        /* the descriptor byte is read before the state store, kept for the match */
        model = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xB]; /* PS1-layout: model byte at descriptor +0xB */
        rec->state = 1;
        rec->fC8 = model;
    }
}

/* State 1 of the foe's close-range mode: when the animation event fA6 is 2, state = 2 (the ramp-up).
 * The Stg_actor_close_wait_event family: six copies in st09, st0e, st13, st14 and st1d (two foes) (tools/families.py --extent). */
void Stg_actor_close_wait_event(StgRec *rec) {
    if (rec->fA6 == 2) {
        rec->state = 2;
    }
}

/* State 2 of the foe's close-range mode: f395 += 8 each frame; when the animation event fA6 is 1, state = 3 (the ramp-down).
 * The Stg_actor_close_ramp_up family: six copies in st09, st0e, st13, st14 and st1d (two foes) (tools/families.py --extent). */
void Stg_actor_close_ramp_up(StgRec *rec) {
    rec->f395 += 8;
    if (rec->fA6 == 1) {
        rec->state = 3;
    }
}

/* State 3 of the foe's close-range mode: f395 -= 8 each frame; once f395 is below 0x21, state = 4 (Stg_actor_close_end) and fCA mask 2 cleared.
 * The Stg_actor_close_ramp_down family: six copies in st09, st0e, st13, st14 and st1d (two foes) (tools/families.py --extent). */
void Stg_actor_close_ramp_down(StgRec *rec) {
    rec->f395 -= 8;
    if (rec->f395 < 0x21) {
        rec->state = 4;
        rec->fCA &= 0xFD;
    }
}

/* State 4 of the foe's close-range mode (slot 4 of St14_close_range_states).
 * Only when the signed byte fA7 == -1: byte +0x386 = 0x3C; f09 = 0 and state = 6 when f03 !=
 * 2, else f09 = 8 and state = 0; when mask 0x80 of byte +0xCA is set, byte +0xCB = 0 and +0xCA
 * is OR-ed with 0x80 again; the halfword at +0x382 = 0x10; fAC = 1; Actor_anim_select_yaw_pose(rec, 1, 0). */
void Stg_actor_close_end(StgRec *rec) {
    StgTail348 *grp = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    St14GrpC4 *flags = (St14GrpC4 *)((u8 *)rec + 0xC4); /* PS1-layout */

    if (rec->fA7 == -1) {
        rec->f386 = 0x3C;
        if (rec->f03 != 2) {
            rec->f09 = 0;
            rec->state = 6;
        } else {
            rec->f09 = 8;
            rec->state = 0;
        }
        if (flags->action_flags & 0x80) {
            flags->f7 = 0;
            flags->action_flags = flags->action_flags | 0x80;
        }
        grp->u38.h.f382 = 0x10;
        rec->anim_id = 1;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
    }
}

/* One colour-fade step of the stage actor (the Stg_actor_* family): starts animation 5 (fAC, Actor_anim_select_yaw_pose) and sets state 6,
 * packs the 5-bit channels +0x64..+0x66 into f15E with bit 15 set and counts +0x66 up; at 0x10 bit 15 is cleared and +0x64/+0x65
 * rise by 4 until +0x64 is 0x10. What f15E colours is not read. Same asm in st09/st0e/st13/st14 and twice in st1d (docs/naming.md). */
void Stg_actor_fade_step(StgRec *rec) {
    StgBytes64 *fade = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
    u32 tint;

    rec->anim_id = 5;
    Actor_anim_select_yaw_pose((u8 *)rec, 5, 0);
    rec->state = 6;
    rec->f15E = (fade->red & 0x1F) | ((fade->green & 0x1F) << 5) | ((fade->blue & 0x1F) << 10); /* f0 reread below, not cached: a local is 33 differing lines, 200 -> 208 B (formlint) */
    fade->blue++;
    tint = rec->f15E | (-0x8000);
    rec->f15E = tint;
    if (fade->blue >= 0x10) {
        rec->f15E = tint & 0x7FFF;
        fade->blue = 0x10;
        if (fade->red != 0x10) {
            fade->red += 4;
            fade->green += 4;
        }
    }
}

/* Stg_actor_face_player_fade: turns the heading f56 toward the player
 * (Bearing_step_yaw, limit f382), resets state to 0 once fA7 == -1, then
 * runs the Stg_actor_fade_step fade on the bytes +0x64..+0x66 into f15E.
 * The actor identity is unknown. */
void Stg_actor_face_player_fade(StgRec *rec) {
    StgBytes64 *fade = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
    s32 turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->f382);
    u32 tint;

    rec->f56 = (rec->f56 + turn) & 0xFFF; /* f56 is read after the call */
    if (rec->fA7 == -1) {
        rec->state = 0;
    }
    rec->f15E = (fade->red & 0x1F) | ((fade->green & 0x1F) << 5) | ((fade->blue & 0x1F) << 10); /* f0 reread below, not cached: a local is 30 differing lines, 236 -> 244 B (formlint) */
    fade->blue++;
    tint = rec->f15E | (-0x8000);
    rec->f15E = tint;
    if (fade->blue >= 0x10) {
        rec->f15E = tint & 0x7FFF;
        fade->blue = 0x10;
        if (fade->red != 0x10) {
            fade->red += 4;
            fade->green += 4;
        }
    }
}

/* f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, f382)) & 0xFFF. When the signed byte fA7
 * == -1: f09 = 1, state = 0. When f03 == 2: f15E = the low 5 bits (mask 0x1F) of bytes +0x64,
 * +0x65 and +0x66 packed at shifts 0, 5 and 10; bytes +0x64 and +0x65 -= 4, and when the
 * signed byte +0x64 is then negative both are set to 0 and f15E |= 0x8000; when mask 0x8000 of
 * (s16)f15E is set, byte +0x66 -= 1, set to 0 if that is negative as a signed byte. */
void Stg_actor_face_player_fadeout(StgRec *r) {
    u8 *c0;
    u8 *c1;
    u8 *c2;
    u32 v;
    s32 a, b, c;

    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->f382)) & 0xFFF;
    if (r->fA7 == -1) {
        r->f09 = 1;
        r->state = 0;
    }
    if (r->f03 == 2) {
        c0 = (u8 *)&r->f64;
        c1 = c0 + 1;
        c2 = (u8 *)&r->f66;
        a = *c0 & 0x1F;
        b = *c1 & 0x1F;
        c = *c2 & 0x1F;
        r->f15E = a | ((u32)b << 5) | ((u32)c << 10);
        *c0 -= 4;
        *c1 -= 4;
        if ((s8)*c0 < 0) {
            *c0 = 0;
            *c1 = 0;
            r->f15E |= 0x8000;
        }
        if ((s16)r->f15E & 0x8000) {
            v = *c2 - 1;
            *c2 = v;
            if ((s8)v < 0) {
                *c2 = 0;
            }
        }
    }
}

extern u32 St14_actor_hop_handlers[];

/* Calls St14_actor_hop_handlers[state](rec). When f03 == 2: if byte +0x66 == 0, the halfword f15E = -0x8000
 * and bytes +0x66, +0x65, +0x64 = 0; otherwise f15E = the low 5 bits of bytes +0x64, +0x65,
 * +0x66 packed at shifts 0, 5 and 10, then bytes +0x64 and +0x65 -= 4 (both 0 and f15E |= 0x8000
 * when the signed byte +0x64 goes negative), and byte +0x66 -= 1 (floored at 0) when mask 0x8000
 * of (s16)f15E is set. Then Actor_anim_tick_b(rec); the word at +0xC4 = Contact_move_actor(rec); val_y =
 * Record_height_probe(rec). When mask 0x40 of byte +0xCA is clear: if val_y minus the halfword at
 * +0x2E is >= 0x10, then when f09 != 5: f09 = 5, state = 0, fAC = 6, Actor_anim_select_yaw_pose(rec, 6, 0);
 * otherwise (difference < 0x10) when f09 == 5 and state != 2: state = 2, fAC = 7,
 * Actor_anim_select_yaw_pose(rec, 7, 0), f74 = 0; and in that otherwise-branch always pos.y = val_y and f20 =
 * val_y << 16. */
void Stg_actor_hop_step(StgRec *rec) {
    s32 val_y;
    StgHitC4 *blk;
    s8 b66;
    u8 b66_next;

    blk = (StgHitC4 *)((u8 *)rec + 0xC4); /* PS1-layout: the hit group at 0xC4 (the result word, then the flags byte at +6) */
    PS1_FN(StgFn, St14_actor_hop_handlers[rec->state])(rec);
    if (rec->f03 == 2) {
        b66 = *(s8 *)((u8 *)rec + 0x66); /* PS1-layout: byte 0x66 (the low byte of f66) */
        if (b66 == 0) {
            *(s16 *)((u8 *)rec + 0x15E) = -0x8000; /* PS1-layout */
            /* matching form: the +0x66, +0x65, +0x64 bytes are cleared in this order (forward order changes six lines) */
            *((u8 *)rec + 0x66) = 0; /* PS1-layout */
            *((u8 *)rec + 0x65) = 0; /* PS1-layout */
            *((u8 *)rec + 0x64) = 0; /* PS1-layout */
        } else {
            rec->f15E = (u16)((*((u8 *)rec + 0x64) & 0x1F) | (((u32)*((u8 *)rec + 0x65) & 0x1F) << 5) | (((u32)b66 & 0x1F) << 0xA)); /* PS1-layout */
            *((u8 *)rec + 0x64) = (u8)(*((u8 *)rec + 0x64) - 4); /* PS1-layout */
            *((u8 *)rec + 0x65) = (u8)(*((u8 *)rec + 0x65) - 4); /* PS1-layout */
            if (*(s8 *)((u8 *)rec + 0x64) < 0) { /* PS1-layout */
                *((u8 *)rec + 0x64) = 0; /* PS1-layout */
                *((u8 *)rec + 0x65) = 0; /* PS1-layout */
                rec->f15E = (u16)(rec->f15E | 0x8000);
            }
            if ((s16)rec->f15E & 0x8000) {
                b66_next = (u8)*((u8 *)rec + 0x66) - 1; /* PS1-layout */
                *((u8 *)rec + 0x66) = b66_next; /* PS1-layout */
                if ((s8)b66_next < 0) {
                    *((u8 *)rec + 0x66) = 0; /* PS1-layout */
                }
            }
        }
    }
    Actor_anim_tick_b(rec);
    blk->contact_result = Contact_move_actor((u8 *)rec);
    val_y = Record_height_probe((u8 *)rec);
    if (!(blk->hit_mask.b.flags & 0x40)) {
        if ((val_y - ((StgMove *)rec)->pos2.y) >= 0x10) {
            if (rec->f09 != 5) {
                rec->f09 = 5;
                rec->state = 0;
                rec->anim_id = 6;
                Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
            }
        } else {
            if (rec->f09 == 5) {
                if (rec->state != 2) {
                    rec->state = 2;
                    rec->anim_id = 7;
                    Actor_anim_select_yaw_pose((u8 *)rec, 7, 0);
                    rec->f74 = 0;
                }
            }
            rec->pos.y = val_y;
            rec->f20 = (s32)((u32)val_y << 0x10);
        }
    }
}

/* When fA6 == 1: f46 = -0x200, state = 1, f74 = 1, Sound_queue_command_at(0x15F, &pos). */
void Stg_actor_hop_start(StgRec *rec) {
    if (rec->fA6 == 1) {
        rec->vel_y = -0x200;
        rec->state = 1;
        rec->f74 = 1;
        Sound_queue_command_at(0x15F, &rec->pos);
    }
}

/* State 1 of the hop mode, the airborne step (table slot 1, between Stg_actor_hop_start and Stg_actor_hop_end): moves by f44 and the
 * vertical speed f46 (Actor_move_by_heading), then adds the gravity f4E to f46. Once f46 is 0 or more (past the top of the arc;
 * negative Y is up), turns f56 toward the player (Player_work_pos) with nominal step 0x10 (Bearing_step_yaw) when f1DC is 2, and clears
 * bit 0x40 of fCA. Six copies: st09, st0e, st13, st14 and st1d's two foes (tools/families.py --extent). */
void Stg_actor_hop_airborne(StgRec *rec) {
    s16 vel_y; /* s16 kept: s32 gives 7 differing lines, 156 -> 148 B */

    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, 0); /* rec->vel_y read twice: one cached local gives 27 differing lines, 156 -> 164 B */
    vel_y = rec->vel_y + rec->accel_y;
    rec->vel_y = vel_y;
    if (vel_y >= 0) {
        if (rec->f1DC == 2) {
            rec->f56 = ((u16)rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x10)) & 0xFFF;
        }
        rec->fCA &= 0xBF;
    }
}

/* Only when the signed byte fA7 == -1: fAC = 1, Actor_anim_select_yaw_pose(rec, 1, 0), f44 = 0x50, f09 =
 * 0, state = 0, f0F = 0, f385 = 0x78, byte +0x384 = 0, fCA &= 0xFC. */
void Stg_actor_hop_end(StgRec *rec) {
    if (rec->fA7 == -1) {
        rec->anim_id = 1;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->vel_x = 0x50;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0F = 0;
        rec->f385 = 0x78;
        rec->f384 = 0;
        rec->fCA &= 0xFC;
    }
}

/* The Stg_actor_knockback_step family (same asm, tools/families.py --extent; m7-extfam1 r1): also st09, st13, st1d. */
/* Per-frame step of a drifting object with a tint ramp: ramps the colour bytes at +0x64..+0x66 into f15E (f03 == 2),
 * moves along f56 in states 0/1, waits for the animation in states 2..4 (4 also turns toward the player), then
 * bounces (fC4) and, on a floor hit with mask 0x300000 == 0x100000, plays animation 9 or 0xB and enters state 2.
 * The same function as st0e's Stg_actor_knockback_step (identical asm: tools/families.py). */
void Stg_actor_knockback_step(StgRec *rec) {
    StgTail348B *p348;
    StgHitC4 *p0C4;
    u8 *chan;
    s32 col;
    u8 r, g, b; /* narrow locals: widening them changes 4 to 13 lines (r 12, g 13, b 4) of the load/shift scheduling */
    s32 v;

    p348 = (StgTail348B *)((u8 *)rec + 0x348); /* PS1-layout */
    p0C4 = (StgHitC4 *)((u8 *)rec + 0xC4); /* PS1-layout */
    if (rec->f03 == 2) {
        chan = (u8 *)rec + 0x64; /* PS1-layout: three colour channel bytes */
        r = chan[0] & 0x1F; /* PS1-layout */
        g = chan[1] & 0x1F; /* PS1-layout */
        b = chan[2] & 0x1F; /* PS1-layout */
        rec->f15E = r | ((u32)g << 5) | ((u32)b << 10);
        chan[2]++; /* PS1-layout */
        col = rec->f15E | ~0x7FFF;
        rec->f15E = col;
        if ((s8)chan[2] >= 0x10) { /* PS1-layout */
            rec->f15E = col & 0x7FFF;
            chan[2] = 0x10; /* PS1-layout */
            if ((s8)chan[0] != 0x10) { /* PS1-layout */
                chan[0] += 4; /* PS1-layout */
                chan[1] += 4; /* PS1-layout */
            }
        }
    }
    switch (rec->state) {
    case 0:
        Position_add_rotated_offset((s16 *)&((StgMove *)rec)->pos, (s32 *)&((StgMove *)rec)->fix, (rec->f56 + 0x800) & 0xFFF, rec->vel_x, rec->vel_y, 0);
        rec->vel_y += rec->accel_y;
        break;
    case 1:
        Position_add_rotated_offset((s16 *)&((StgMove *)rec)->pos, (s32 *)&((StgMove *)rec)->fix, rec->f56 & 0xFFF, rec->vel_x, rec->vel_y, 0);
        rec->vel_y += rec->accel_y;
        break;
    case 2:
        if (rec->fA7 == -1) {
            rec->anim_id = 0xC;
            Actor_anim_select_yaw_pose((u8 *)rec, 0xC, 0);
            rec->state = 3;
        }
        break;
    case 3:
    case 4:
        if (rec->fA7 == -1) {
            if (rec->f03 == 2 && (p0C4->hit_mask.b.flags & 0x10)) {
                rec->f09 = 8;
                rec->state = 0; /* Complete duplicated arms are allowed by the 2026-11-02 stagerule1 ruling. */
            } else {
                rec->anim_id = 1;
                Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
                rec->f09 = 0;
                rec->state = 0;
            }
            rec->vel_x = 0x50;
            rec->f0F = 0;
            p348->countdown = 0x78;
            p348->patrol_count = 0;
            p0C4->hit_mask.b.flags = 0;
            rec->f395 = 0x20;
        }
        if (rec->state == 4) {
            rec->f56 = rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x80);
            rec->f56 &= 0xFFF;
        }
        break;
    }
    Actor_anim_tick_b((u8 *)rec);
    p0C4->contact_result = Contact_move_actor((u8 *)rec); /* fC4 through the p0C4 pointer, as the original does */
    v = Record_height_probe((u8 *)rec);
    if ((p0C4->hit_mask.w & 0x300000) == 0x100000 && v == rec->pos.y) {
        /* Complete animation arms: allowed by the 2026-11-02 stagerule1 ruling. */
        if (rec->state == 0) {
            rec->anim_id = 9;
            Actor_anim_select_yaw_pose((u8 *)rec, 9, 0);
        } else {
            rec->anim_id = 0xB;
            Actor_anim_select_yaw_pose((u8 *)rec, 0xB, 0);
        }
        rec->state = 2;
        p0C4->hit_mask.b.flags |= 0x20;
    }
}

/* fx = Pool_take_small_effect(); when it is non-NULL: header flag = 5, header kind = 0x80, fx f3 =
 * 0x40, the 8 bytes at fx f38 = the 8 bytes at f180[0], Stage_pickup_drop_first(rec, &f180[0]). Always
 * afterwards, f08 = 2 and f00 &= 0xFD (clears mask 0x02). */
void Stg_actor_defeat_release(StgRec *rec) {
    StgFx *effect;

    effect = (StgFx *)Pool_take_small_effect();
    if (effect != NULL) {
        ((ObjHdr *)effect)->flag = 5;
        ((ObjHdr *)effect)->kind = 0x80;
        effect->f3 = 0x40;
        *(Bytes8 *)&effect->pos = *(Bytes8 *)&rec->f180[0];
        Stage_pickup_drop_first(rec, &rec->f180[0]);
    }
    rec->f08 = 2;
    rec->f00 &= 0xFD;
}

extern u32 St14_actor_reaction_handlers[];

/* Colour-fade step of a stage object (as Stg_actor_patrol_step): runs St14_actor_reaction_handlers[state]; while the byte f387 is non-zero it only
 * counts f387 down and sets the colour halfword f15E to 0x4210, otherwise it runs the same fade of the three 5-bit colour
 * channels at +0x64..+0x66 into f15E. The object's kind is not shown by the code. */
void Stg_actor_reaction_step(StgRec *obj) {
    StgBytes64 *chan;
    s32 red, green, blue;
    s8 hold; /* an s8 local: as an s32, 10 differing lines, size 256 -> 252 B (formlint) */

    PS1_FN(StgFn, St14_actor_reaction_handlers[obj->state])(obj);
    hold = *(s8 *)&obj->f387;
    if (hold == 0) {
        /* PS1-layout: c[0..2] are the record's bytes 0x64..0x66 (colour channels) */
        chan = (StgBytes64 *)((u8 *)obj + 0x64); /* PS1-layout */
        red = chan->red & 0x1F;
        green = chan->green & 0x1F;
        blue = chan->blue & 0x1F;
        obj->f15E = red | ((u32)green << 5) | ((u32)blue << 10);
        chan->red -= 4;
        chan->green -= 4;
        if (chan->red < 0) {
            chan->red = 0;
            chan->green = 0;
            obj->f15E |= 0x8000;
        }
        if ((s16)obj->f15E & 0x8000) {
            chan->blue -= 1;
            if (chan->blue < 0) {
                chan->blue = 0;
            }
        }
    } else {
        obj->f387 = hold - 1;
        obj->f15E = 0x4210;
    }
}

/* Chooses animation D/E from the hit flag, saves the heading and enters state 1.
 * Sets the reaction flag and starts all three tint channels at 0x10. */
/* FAKEMATCH(D7): the +0x348 reaction pointer is formed before Actor_anim_select_yaw_pose and used once after it (D7, refused 2026-11-02; R2 is for real members only, 2026-11-11) */
void Stg_actor_reaction_begin(StgRec *actor) {
    u8 *tint;
    u8 *reaction;

    reaction = (u8 *)actor + 0x348; /* PS1-layout */
    tint = (u8 *)actor + 0x64; /* PS1-layout */
    if (*(u16 *)&actor->f1DA & 1) {
        actor->anim_id = 0xD;
        Actor_anim_select_yaw_pose((u8 *)actor, 0xD, 0);
        actor->f0E = 0;
        *(u16 *)&actor->f380 = *(u16 *)&actor->f56;
    } else {
        actor->anim_id = 0xE;
        Actor_anim_select_yaw_pose((u8 *)actor, 0xE, 0);
        actor->f0E = 1;
        *(u16 *)&actor->f380 = *(u16 *)&actor->f56;
    }
    actor->state = 1;
    reaction[0x3F] = 1; /* PS1-layout */
    tint[0] = 0x10; /* PS1-layout */
    tint[1] = 0x10; /* PS1-layout */
    tint[2] = 0x10; /* PS1-layout */
}

/* Stg_actor_reaction_turn_quarter(h); then byte +0x387 = 1 and bytes +0x64, +0x65, +0x66 = 0x10. */
void Stg_actor_reaction_turn_hold_tint(StgRec *h) {
    StgVariantRec *record_bytes = (StgVariantRec *)h; /* PS1-layout: variant colour channels */

    Stg_actor_reaction_turn_quarter(h);
    h->f387 = 1;
    record_bytes->colour_r = 0x10;
    record_bytes->colour_g = 0x10;
    record_bytes->colour_b = 0x10;
}

/* fAC = 2, Actor_anim_select_yaw_pose(rec, 2, 0), state = 3, f44 = 0x1E0, f382 = 0x10, f387 = 0xF, bytes
 * +0x64, +0x65, +0x66 = 0x10. */
void Stg_actor_reaction_run_start(StgRec *rec) {
    StgBytes64 *fade;

    rec->anim_id = 2;
    Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
    rec->state = 3;
    rec->vel_x = 0x1E0;
    rec->f382 = 0x10;
    rec->f387 = 0xF;
    fade = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
    fade->red = 0x10;
    fade->green = 0x10;
    fade->blue = 0x10;
}

/* When fC4 mask 0xF00 is set or (u32)f80 > 0x200000: f380 = (f56 + 0x800) & 0xFFF, fAC = 0xE
 * when f380 < f56 else 0xD, Actor_anim_select_yaw_pose(rec, fAC, 0), state = 4, f380 stored again through
 * the real heading member, and return. Otherwise only Actor_move_by_heading(rec, f44, 0, 0). */
/* FAKEMATCH(D7, ps1-split, edited body): the +0x348 base survives animation for one store (D7, 2026-11-02). PS1_SET_HALF_VIA stores at +0x38 on PS1 and to f380 on PC (R1, 2026-11-19). */
void Stg_actor_reaction_run(StgRec *rec) {
    StgSub *sub = &rec->sub;
    if ((rec->fC4 & 0xF00) || (u32)rec->f80 > 0x200000U) {
        rec->f380 = (rec->f56 + 0x800) & 0xFFF;
        if (rec->f380 < rec->f56) {
            rec->anim_id = 0xE;
        } else {
            rec->anim_id = 0xD;
        }
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        rec->state = 4;
        PS1_SET_HALF_VIA(sub, 0x38, rec->f380, (rec->f56 + 0x800) & 0xFFF);
        return;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
}

/* When f56 equals f380: f44 = 0x50, f09 = 0, state = 0, f0F = 0, byte +0x384 = 0, fAC = 1, fCA
 * &= 0xFE, Actor_anim_select_yaw_pose(rec, 1, 0). Otherwise f56 -= 0x80 when f380 < f56, else f56 += 0x80.
 * In both cases f56 is then reduced to its low 12 bits. */
void Stg_actor_reaction_turn_back(StgRec *rec) {
    /* kept s16: an s32 local changes twelve instructions and shrinks the function by 8 bytes */
    s16 cur;

    cur = rec->f56;

    if (cur == rec->f380) {
        rec->vel_x = 0x50;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0F = 0;
        rec->f384 = 0;
        rec->anim_id = 1;
        rec->fCA = rec->fCA & 0xFE;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
    } else {
        rec->f56 = (rec->f380 < cur) ? cur - 0x80 : cur + 0x80;
    }
    rec->f56 = (u16)rec->f56 & 0xFFF;
}

/* Update collision flags and read the ground height after the mode handler.
 * A ground surface at least 0x10 below pos2.y starts the hop (mode 5, animation 6);
 * Y increases downward. Otherwise place the actor at the ground height and
 * update its fixed-point vertical position. */
void Stg_actor_ground_follow(StgRec *rec) {
    s32 ground_y;

    Actor_anim_tick_b(rec);
    rec->fC4 = Contact_move_actor((u8 *)rec);
    ground_y = Record_height_probe((u8 *)rec);
    if (ground_y - ((StgMove *)rec)->pos2.y >= 0x10) {
        rec->f09 = 5;
        rec->state = 0;
        rec->anim_id = 6;
        Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
        return;
    }
    rec->pos.y = ground_y;
    rec->f20 = (u32)ground_y << 16;
}

extern u32 St14_chase_actor_states[];

/* The per-frame step of the record whose state table starts Stg_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St14_chase_actor_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St14_chase_actor_states[obj->f08])(obj);
}

extern u8 St14_actor_ground_probe_vector[];

/* State 0 initializes the actor's scale, motion, model and chase state.
 * Install St14_actor_ground_probe_vector and set both life and gauge to 16 times the type's life byte.
 * Clear the chase result, ground flags, hit and heading lanes before reading the type flags,
 * since the descriptor can overlap those stores. Start the animation and enter state 1. */
void Stg_actor_init(StgRec *actor) {
    StgActorInitView *view = (StgActorInitView *)actor;
    StgHitLanes cleared = {0, 0, 0};
    u32 type_flags;
    u8 *descriptor;
    u32 life;
    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */

    scale->x = 0x200;
    scale->y = 0x200;
    scale->z = 0x200;
    scale->colour = 0x4210;
    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->vel_z = 0;
    actor->vel_y = 0;
    actor->vel_x = 0;
    actor->f50 = 0;
    actor->accel_y = 0;
    actor->accel_x = 0;
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, 0);
    Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
    actor->f78 = PS1_A(St14_actor_ground_probe_vector);
    /* NEEDED: actor->f02 is read again for the second lookup below; one local of its type gives 18 differing lines, size 300 -> 292 B (formlint) */
    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
    life = descriptor[8]; /* PS1-layout: the type record's life byte */
    actor->f74 = 0;
    actor->fB0 = life << 4;
    actor->f6E = life << 4;
    actor->fB2 = 0;
    view->chase_result = 0;
    view->ground_flags = 0;
    view->hit = cleared;
    view->heading = cleared;
    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
    type_flags = descriptor[0xB] | 0x01000000; /* PS1-layout: the type record's flag byte */
    actor->f37C = 0x100;
    actor->f37E = 0x40;
    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    actor->f08 = 1;
    actor->f09 = 0;
    actor->state = 0;
    actor->f0B = 0;
}

extern u32 St14_chase_actor_modes[];
void Stg_take_hit_stun_threshold(StgRec *r);
void Stg_actor_queue_near_record(StgRec *r);
void Stg_ground_check_flags(StgRec *r);

/* Mode slot 1 of the actor (st14 St14_chase_actor_states; slot 0 Stg_actor_init): the per-frame update. Saves pos/fix/rot to pos2/fix2/rot2, sets
 * f15E to 0x4210 and keeps fAC and f74, runs Stg_take_hit_stun_threshold and, unless f08 is 2, stores the Chase_step_toward_player chase result
 * at +0x358 and runs the f09 state St14_chase_actor_modes[f09], then steps the animation, checks the ground (Stg_ground_check_flags) and queues
 * the shadow (Shadow_queue_actor, 0x78) when f00 bit 1 is set. */
void Stg_actor_update(StgRec *rec) {
    StgMove *mv = (StgMove *)rec; /* PS1-layout */
    StgChase348 *tail = (StgChase348 *)((u8 *)rec + 0x348); /* PS1-layout; D7 ruling: a typed sub-record, two field uses (chase, hit) */

    mv->pos2 = mv->pos;
    mv->fix2 = mv->fix;
    mv->rot2 = mv->rot;
    rec->f15E = 0x4210;
    rec->prev_anim_id = rec->anim_id;
    rec->f75 = rec->f74; /* the byte after f74, copied */
    Stg_take_hit_stun_threshold(rec);
    if (rec->f08 != 2) {
        tail->hit = Chase_step_toward_player(tail->chase, (u8 *)rec);
        PS1_FN(StgFn, St14_chase_actor_modes[rec->f09])(rec);
        if ((u8)rec->anim_id != rec->prev_anim_id) {
            Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        } else {
            Actor_anim_tick_b(rec);
        }
        Stg_ground_check_flags(rec);
        Stg_actor_queue_near_record(rec);
        if (rec->f00 & 2) {
            Shadow_queue_actor((u8 *)rec, 0x78, 0x200, 0);
        }
    }
}

/* The record seen up to its halfword counter at 0x386 (PS1-layout: StgRec has only a pad byte there). A struct member access keeps the store order
 * of the original; a plain u16 cast at +0x386 hoists the store. */
typedef struct {
    u8 pad0[0x386];
    u16 flinch_damage;       /* 0x386 */
} StgRec386;
PS1_LAYOUT(StgRec386, 0x388);
void Stage_pickup_drop_first(void *, void *);
void Stg_actor_hit_hop_start(void *arg);
/* Hit test on the hit word at +0x368: ignored in f09 6 and 8 (sound 0xA3). Stunned (f09 7) it takes the damage from
 * f6E and is defeated at 0 (an effect, Stage_pickup_drop_first, f08 2) or recovers past a threshold (f09 8); otherwise the hits add
 * up in fB2 and past 16 * byte 9 of its hit entry (or on mask 0x20000000) it is stunned (f09 6). Also in st09, st1a. */
void Stg_take_hit_stun_threshold(StgRec *r) {
    s32 dmg;
    u32 st;
    s32 hit;
    s32 lim;
    s16 t; /* s16 kept: widening to s32 gives 15 differing lines, 560 -> 544 B (formlint) */
    StgFx *fx;

    if (r->fB2 != 0) {
        r->fB2 = r->fB2 - 1;
    }
    dmg = *(u32 *)((u8 *)r + 0x368) & 16777215; /* PS1-layout: the word over f368 and f36A */
    if (dmg == 0) {
        return;
    }
    st = r->f09;
    hit = st == 6; /* the flag form, not st == 6 || st == 8: that one compiles to two branches */
    if (st == 8) {
        hit = 1;
    }
    if (hit) {
        Sound_queue_command_at(0xA3, &r->pos);
        return;
    }
    lim = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[9];
    if (st == 7) {
        r->f6E = (u16)r->f6E - dmg;
        Sound_queue_command_at(0xA0, &r->pos);
        r->f15E = 0x7FFF;
        if (r->f6E <= 0) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0;
                fx->pos = r->pos;
            }
            Stage_pickup_drop_first(r, &r->pos);
            r->f08 = 2;
            r->f09 = 0;
            r->state = 0;
            return;
        }
        t = ((StgRec386 *)r)->flinch_damage + dmg; /* PS1-layout */
        ((StgRec386 *)r)->flinch_damage = t; /* PS1-layout */
        if ((*(u32 *)((u8 *)r + 0x368) & 0x20000000) /* PS1-layout */ || (t >= lim * 16)) {
            r->anim_id = 5;
            Stg_actor_hit_hop_start(r);
            r->f09 = 8;
            r->state = 0;
            return;
        }
    } else {
        t = (u16)r->fB2 + dmg;
        r->fB2 = t;
        if ((*(u32 *)((u8 *)r + 0x368) & 0x20000000) /* PS1-layout */ || (t >= lim * 16)) {
            r->anim_id = 3;
            r->fB2 = 0;
            ((StgRec386 *)r)->flinch_damage = 0; /* PS1-layout */
            STG_SET_HALF_PAIR_WORD(r->f378, r->f37A, PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xB] | 0x01000000); /* the word over f378 and f37A */
            Stg_actor_hit_hop_start(r);
            r->f09 = 6;
            r->state = 0;
            return;
        }
        Sound_queue_command_at(0xA3, &r->pos);
    }
}

void Stg_actor_airborne_move(StgRec *);
/* Sound_queue_command_at(0x197, &pos); v = Bearing_turn_quadrant(&pos, arg + 0x370, f56, 0); f56 = (v + 0x800)
 * & 0xFFF when the upper halfword of v is nonzero, else (s16)v. Then f44 = 0x80, f46 = -0x280,
 * f4E = 0x40 and Stg_actor_airborne_move(rec). */
void Stg_actor_hit_hop_start(void *arg) {
    StgRec *rec = (StgRec *)arg;
    StgPos *at;
    s32 v;

    at = &rec->pos;
    Sound_queue_command_at(0x197, at);
    v = Bearing_turn_quadrant(at, (u8 *)rec + 0x370 /* PS1-layout */, rec->f56, 0);
    if (v & 0xFFFF0000) {
        rec->f56 = (v + 0x800) & 0xFFF;
    } else {
        rec->f56 = v;
    }
    rec->vel_x = 0x80;
    rec->vel_y = -0x280;
    rec->accel_y = 0x40;
    Stg_actor_airborne_move(rec);
}


/* NEEDED: composing f378 and f37A from two halfword reads changes 8 linked lines (136 to 148 B). */
/* Queues the actor in the near-object table, once a frame from Stg_actor_update when f08 != 2: clears the word
 * at +0x368, copies pos to the StgPos at +0x360 and raises its y by 0x50 (negative Y is up), then appends it with
 * Nearobj_append_single(+0x360, 0x50, 0, 0x8000, f01, +0x368, the word f378 | 0x04080000, 0x800000, 0), which writes
 * nothing when the table already holds 64 entries. The same function as the st09 and st1a copies (identical asm). */
void Stg_actor_queue_near_record(StgRec *actor) {
    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0); /* the word at +0x368: f368, f36A and f36B */
    *(StgPos *)((u8 *)actor + 0x360) /* PS1-layout */ = ((StgMove *)actor)->pos;
    actor->f362 = actor->f362 - 0x50;
    Nearobj_append_single((u8 *)actor + 0x360 /* PS1-layout */, 0x50, 0, 0x8000, actor->f01, (u8 *)actor + 0x368 /* PS1-layout */, *(u32 *)&actor->f378 | 0x04080000, 0x800000, 0);
}

s32 Contact_move_actor(u8 *rec);

/* Clears the word at +0x35C and sets its bit 0 when Contact_move_actor returns a value with a bit in 0xF00. When f74 is 0: v = Record_height_probe(r); if v
 * differs from the halfword at +0x2E and the byte at +0x75 is 0, copies pos2 and fix2 back to pos and fix and sets bit 2 (mask 4) of the word at
 * +0x35C; if v equals it, sets pos.y = v and fix.y = v << 16. Then (still inside the f74 == 0 case) sets bit 1 (mask 2) of that word.
 * The copy of Stg_ground_check_flags (st09, st1a). */
/* FAKEMATCH(ps1-split, D7, edited body): the flag word over f35C/f35E and over the tail's f14/f16 and the high half of f2C through PS1_SET_HALF_PAIR / PS1_OR_HALF_PAIR_WORD / PS1_GET_WORD_HI_S16 (R1, user 2026-11-19); the tail pointer taken before Contact_move_actor and used after it (D7, refused 2026-11-02). Functest st14_Stg_ground_check_flags. */
void Stg_ground_check_flags(StgRec *r) {
    StgSubTail *tail;
    s32 v;

    STG_SET_HALF_PAIR(r->f35C, r->f35E, 0, 0);
    tail = (StgSubTail *)((u8 *)r + 0x348); /* PS1-layout: the record tail from +0x348 */
    if (Contact_move_actor((u8 *)r) & 0xF00) {
        PS1_OR_HALF_PAIR_WORD(r->f35C, r->f35E, 1);
    }
    if ((s8)r->f74 == 0) {
        v = Record_height_probe((u8 *)r);
        if (v != PS1_GET_WORD_HI_S16(r->f2C)) {
            if ((s8)r->f75 == 0) {
                ((StgMove *)r)->pos = ((StgMove *)r)->pos2; /* PS1-layout */
                ((StgMove *)r)->fix = ((StgMove *)r)->fix2; /* PS1-layout */
                PS1_OR_HALF_PAIR_WORD(r->f35C, r->f35E, 4);
            }
        } else {
            ((StgMove *)r)->pos.y = v; /* PS1-layout */
            ((StgMove *)r)->fix.y = (s32)((u32)v << 0x10); /* PS1-layout */
        }
        PS1_OR_HALF_PAIR_WORD(tail->f14, tail->f16, 2);
    }
}

/* When the word at +0x358 != 0: fAC = 1, f44 = 0x20, f46 = 0, f4E = 0, f09 = 3, state = 0. */
void Stg_actor_try_start_chase(StgRec *rec) {
    if (*(u32 *)((u8 *)rec + 0x358) /* PS1-layout */ != 0) {
        rec->anim_id = 1;
        rec->vel_x = 0x20;
        rec->vel_y = 0;
        rec->accel_y = 0;
        rec->f09 = 3;
        rec->state = 0;
    }
}

void Stg_actor_start_walk(StgRec *rec);

/* f37C -= 1 (halfword); when it is then 0, Stg_actor_start_walk(rec) and return; otherwise
 * Stg_actor_try_start_chase(rec). */
void Stg_actor_idle_wait(StgRec *rec) {
    u16 remaining;

    remaining = rec->f37C - 1;
    rec->f37C = remaining;
    if (!(remaining & 0xFFFF)) {
        Stg_actor_start_walk(rec);
        return;
    }
    Stg_actor_try_start_chase(rec);
}

void Stg_actor_start_turn_around(StgRec *rec);
void Stg_actor_enter_idle(StgRec *rec);
/* When mask 0x05 (either bit) of the word at +0x35C is set: Stg_actor_start_turn_around(rec) and return.
 * Otherwise f37E -= 1 (halfword); when it is then 0, Stg_actor_enter_idle(rec) and return; else
 * Actor_move_by_heading(rec, f44, f46, f48), then Stg_actor_try_start_chase(rec). */
void Stg_actor_walk_step(StgRec *rec) {
    u16 remaining;

    if (((StgTail348 *)((u8 *)rec + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 5) {
        Stg_actor_start_turn_around(rec);
        return;
    }
    remaining = (u16) rec->f37E - 1;
    rec->f37E = remaining;
    if (remaining == 0) {
        Stg_actor_enter_idle(rec);
        return;
    }
    Actor_move_by_heading((u8 *)rec, (s32) rec->vel_x, (s32) rec->vel_y, (s32) rec->vel_z);
    Stg_actor_try_start_chase(rec);
}

/* cur = f56, goal = the halfword at +0x384. When they are equal: Stg_actor_start_walk(rec) and
 * return. Otherwise f56 = cur + 0x10 when goal >= cur, else cur - 0x10; f56 &= 0xFFF;
 * Stg_actor_try_start_chase(rec). */
void Stg_actor_turn_to_heading(StgRec *rec) {
    /* kept s16: widening changes the code (the function shrinks by 4 bytes) */
    s16 cur;
    s32 goal;

    cur = rec->f56;
    goal = *(s16 *)((u8 *)rec + 0x384); /* PS1-layout */
    if (cur == goal) {
        Stg_actor_start_walk(rec);
        return;
    }
    if (goal >= cur) {
        rec->f56 = cur + 0x10;
    } else {
        rec->f56 = cur - 0x10;
    }
    rec->f56 = (u16)rec->f56 & 0xFFF;
    Stg_actor_try_start_chase(rec);
}

/* pl = Player_work. When mask 0x05 of the word at +0x35C is set:
 * Stg_actor_start_turn_around(rec) and return. Otherwise f56 = (f56 + Bearing_step_yaw(&pos, &pl->pos, f56,
 * 0x40)) & 0xFFF, Actor_move_by_heading(rec, f44, f46, f48), and when Bearing_in_opposed_windows_vec(&+0x1C, f56,
 * 0x400, &pl->fix, D_800B5206[0], 0x800) != 0 and (u32)f80 <= 0xF4240: f380 = 0x10, fAC = 2,
 * f09 = 4, state = 0. */
void Stg_actor_chase_until_dash_range(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (((StgTail348 *)((u8 *)rec + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 5) {
        Stg_actor_start_turn_around(rec);
        return;
    }
    rec->f56 = ((u16)rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x40)) & 0xFFF;
    Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
    if ((Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x400, (VECTOR *)&pl->fix, D_800B5206[0], 0x800) != 0) && ((u32)rec->f80 <= 0xF4240U)) {
        rec->f380 = 0x10;
        rec->anim_id = 2;
        rec->f09 = 4;
        rec->state = 0;
    }
}

extern u32 St14_dash_states[];

/* Runs the state handler of a stage record: calls the function that the table St14_dash_states holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_b(StgRec *obj) {
    PS1_FN(StgFn, St14_dash_states[obj->state])(obj);
}

/* f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, 0x40)) & 0xFFF; Sound_queue_command_at(0x196, &pos)
 * when byte +0xA4 is 0 or 4. f380 -= 1 (halfword); when it reaches 0: f380 = 0x3C, f44 =
 * 0x200, f46 = 0, f4E = 0, state += 1, and the word at +0x378 = byte 0xA of the descriptor
 * D_80098844[f02] | 0x01000000. */
void Stg_actor_dash_windup(StgRec *rec) {
    s32 play;
    u16 left; /* u16 kept: widening to u32/s32 gives 1 differing line (formlint) */
    u32 b_a4;
    u32 st;
    u32 val;

    rec->f56 = ((u16)rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x40)) & 0xFFF;
    b_a4 = rec->fA4;
    play = b_a4 == 0;
    if (b_a4 == 4) {
        play = 1;
    }
    if (play != 0) {
        Sound_queue_command_at(0x196, (StgPos *)&rec->pos);
    }
    left = rec->f380 - 1;
    rec->f380 = left;
    if (!(left & 0xFFFF)) {
        rec->f380 = 0x3C;
        rec->vel_x = 0x200;
        rec->vel_y = 0;
        rec->accel_y = 0;
        st = rec->state;
        val = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xA];
        rec->state = st + 1;
        STG_SET_HALF_PAIR_WORD(rec->f378, rec->f37A, val | 0x01000000);
    }
}

#include "distbyte.h"
/* NEEDED: direct f380 accesses change 3 linked lines (312 B). Using STG_SET_HALF_PAIR_WORD
 * for the word at +0x378 changes 9 linked lines (312 to 304 B). */
/* advance = 0. When mask 0x01 of the word at +0x35C is set: advance = 1, and when mask 0x80 of
 * f06 is set, Camera_set_shake_from_distance(0x1E, 0x3E8, 0x1388, the position at +0x14). Sound_queue_command_at(0x196,
 * &pos) when byte +0xA4 is 0 or 4. advance = 1 when mask 0x04 of the word at +0x35C is set, and
 * when the halfword at +0x380 (counted down by 1) reaches 0. When advance: fAC = 0, the halfword
 * +0x380 = 0x30, the word at +0x378 = byte 0xB of the descriptor D_80098844[f02] | 0x01000000,
 * state += 1 and return. Otherwise Actor_move_by_heading(rec, f44, f46, f48). */
void Stg_actor_dash_until_blocked(StgRec *rec) {
    s32 play;
    s32 advance;
    u16 remaining; /* NEEDED: widening to u32 or s32 changes 1 line (312 -> 312 B). */
    u32 b_a4;
    u32 state;
    u32 descriptor_byte;
    u8 *tail;

    advance = 0;
    tail = (u8 *)rec + 0x348; /* PS1-layout */
    if (((StgTail348 *)((u8 *)rec + 0x348))->hit_flags & 1) { /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */
        advance = 1;
        if (rec->f06 & 0x80) {
            Camera_set_shake_from_distance(0x1E, 0x3E8, 0x1388, (s16 *)&rec->pos); /* the position at +0x14 */
        }
    }
    b_a4 = rec->fA4;
    play = b_a4 == 0;
    if (b_a4 == 4) {
        play = 1;
    }
    if (play != 0) {
        Sound_queue_command_at(0x196, (StgPos *)&rec->pos);
    }
    if (((StgTail348 *)tail)->hit_flags & 4) {
        advance = 1;
    }
    remaining = *(s16 *)(tail + 0x38) - 1; /* PS1-layout */
    *(s16 *)(tail + 0x38) = remaining; /* PS1-layout */
    if (!(remaining & 0xFFFF)) {
        advance = 1;
    }
    if (advance != 0) {
        rec->anim_id = 0;
        descriptor_byte = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xB];
        *(s16 *)(tail + 0x38) = 0x30; /* PS1-layout */
        *(u32 *)(tail + 0x30) = descriptor_byte | 0x01000000; /* PS1-layout */
        state = rec->state;
        rec->state = state + 1;
        return;
    }
    Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
}

void Stg_actor_start_back_off(StgRec *rec);

/* f380 -= 1 (halfword); when it reaches 0, Stg_actor_start_back_off(rec). */
void Stg_actor_dash_recover_wait(StgRec *rec) {
    u16 temp;

    temp = rec->f380 - 1;
    rec->f380 = temp;
    if (!(temp & 0xFFFF)) {
        Stg_actor_start_back_off((StgRec *)rec);
    }
}

/* pl = Player_work. When mask 0x05 of the word at +0x35C is set: f44 = 0. f382 -=
 * 1 (halfword); when it reaches 0, Stg_actor_start_walk(rec) and return. Otherwise f56 = (f56 +
 * Bearing_step_yaw(&pos, &pl->pos, f56, 0x80)) & 0xFFF and Actor_move_by_heading(rec, f44, f46, f48). */
void Stg_actor_back_off_facing_player(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    u16 left; /* left stays u16 (the asm's width): u32 changes 8 differing lines, size 160 -> 156 B (formlint NEEDED) */

    if (((StgTail348 *)((u8 *)rec + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 5) {
        rec->vel_x = 0;
    }
    left = rec->f382 - 1;
    rec->f382 = left;
    if (left == 0) {
        Stg_actor_start_walk(rec);
        return;
    }
    rec->f56 = ((u16)rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x80)) & 0xFFF;
    Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
}

void Stg_actor_hit_hop_launch(StgRec *);
void Stg_actor_hit_hop_land(StgRec *);

/* Calls Stg_actor_hit_hop_launch(rec) when state == 0, else Stg_actor_hit_hop_land(rec). */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state(StgRec *rec) {
    if (rec->state == 0) {
        Stg_actor_hit_hop_launch(rec);
    } else {
        Stg_actor_hit_hop_land(rec);
    }
}

void Stg_actor_hop_wall_stop(StgRec *rec);
/* Applies the hop launch impulse (upward f46), then advances the actor. */
/* FAKEMATCH(F1, edited body): the single-statement loop keeps the state load after the acceleration store (2026-11-18). */
void Stg_actor_hit_hop_launch(StgRec *rec) {
    Stg_actor_hop_wall_stop(rec);
    if ((s8)rec->f74 == 0) {
        if (rec->f09 == 6) {
            rec->vel_x = 0x40;
            rec->vel_y = -0xe0;
        } else {
            rec->vel_x = 0x40;
            rec->vel_y = -0xa0;
        }
        rec->accel_y = 0x20;
        do {
            rec->state++;
        } while (0);
    }
    Stg_actor_airborne_move(rec);
}

/* Stg_actor_hop_wall_stop(rec). When the signed byte f74 == 0: if f09 == 6, fAC = 4, f09 = 7, state = 0
 * and return; otherwise Stg_actor_start_turn_around(rec) and return. When f74 != 0: Stg_actor_airborne_move(rec). */
void Stg_actor_hit_hop_land(StgRec *rec) {
    Stg_actor_hop_wall_stop(rec);
    if ((s8) rec->f74 == 0) {
        if (rec->f09 == 6) {
            rec->anim_id = 4;
            rec->f09 = 7;
            rec->state = 0;
            return;
        }
        Stg_actor_start_turn_around(rec);
        return;
    }
    Stg_actor_airborne_move(rec);
}

/* When mask 0x01 of the word at +0x35C is set: f44 = 0 and f48 = 0. */
void Stg_actor_hop_wall_stop(StgRec *rec) {
    if (((StgTail348 *)((u8 *)rec + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 1) {
        rec->vel_x = 0;
        rec->vel_z = 0;
    }
}


/* f74 = 1; Actor_move_by_heading(rec, f44, f46, f48); f46 = (u16)f46 + (u16)f4E. */
void Stg_actor_airborne_move(StgRec *rec) {
    rec->f74 = 1;
    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
    rec->vel_y = (u16) rec->vel_y + (u16) rec->accel_y;
}

/* The chase actor state table selects this empty callback.
 * St14_chase_actor_modes word 7. */
void Stg_idle_chase_actor_7(StgRec *unused) {}

/* f37C = 0x100, fAC = 0, f09 = 0, state = 0. */
void Stg_actor_enter_idle(StgRec *rec) {
    rec->f37C = 0x100;
    rec->anim_id = 0;
    rec->f09 = 0;
    rec->state = 0;
}

/* fAC = 1, f44 = 0x18, f46 = 0, f4E = 0, f37E = 0x40, f09 = 1, state = 0. */
void Stg_actor_start_walk(StgRec *rec) {
    rec->anim_id = 1;
    rec->vel_x = 0x18;
    rec->vel_y = 0;
    rec->accel_y = 0;
    rec->f37E = 0x40;
    rec->f09 = 1;
    rec->state = 0;
}

/* fAC = 1 when (u8)fAC != 1; f09 = 2, state = 0; the halfword at +0x384 = (f56 + 0x800) &
 * 0xFFF. */
void Stg_actor_start_turn_around(StgRec *rec) {
    if ((u8) rec->anim_id != 1) {
        rec->anim_id = 1;
    }
    rec->f09 = 2;
    rec->state = 0;
    *(s16 *)((u8 *)rec + 0x384) = ((u16) rec->f56 + 0x800) & 0xFFF; /* PS1-layout */
}

/* fAC = 2, f44 = -0x80, f382 = 0xC, f46 = 0, f4E = 0, f09 = 5, state = 0. */
void Stg_actor_start_back_off(StgRec *rec) {
    rec->anim_id = 2;
    rec->vel_x = -0x80;
    rec->f382 = 0xC;
    rec->vel_y = 0;
    rec->accel_y = 0;
    rec->f09 = 5;
    rec->state = 0;
}

/* State 2 of the actor's table (slot 0 Stg_actor_init, slot 1 its step): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_actor_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

s32 St14_queue_near_object_joint(StgRec *r);
extern u32 gStgSnapshotHandlers[];

/* Group work at +0x328 of the Lake Ruins actor slot. */
typedef struct {
    u16 f00;
    u16 f02;
    u16 flags;
    u16 random;
    s16 probe_countdown;
    u8 reserved0A[4];
    s16 timer;
    u8 reserved10[8];
    u32 transient;
} St14UpdateGroup;
PS1_LAYOUT(St14UpdateGroup, 0x1C);
STATIC_ASSERT(STG_OFF(St14UpdateGroup, flags) == 4, st14_update_flags_off);
STATIC_ASSERT(STG_OFF(St14UpdateGroup, random) == 6, st14_update_random_off);
STATIC_ASSERT(STG_OFF(St14UpdateGroup, probe_countdown) == 8, st14_update_probe_countdown_off);
STATIC_ASSERT(STG_OFF(St14UpdateGroup, timer) == 0xE, st14_update_timer_off);
STATIC_ASSERT(STG_OFF(St14UpdateGroup, transient) == 0x18, st14_update_transient_off);

/* Saves the animation and transform before dispatching the current state, and refreshes brightness and random.
 * A changed animation selects its first frame; otherwise mask 0x10 selects animation advance.
 * Mask 0x08 after animation runs the additional state update. */
void Stg_snapshot_anim_step(ObjHdr *hdr) {
    u8 *h = (u8 *)hdr; /* PS1-layout */
    StgRec *rec = (StgRec *)h; /* PS1-layout */
    StgMove *m = (StgMove *)h; /* PS1-layout */
    St14UpdateGroup *group = (St14UpdateGroup *)((u8 *)rec + 0x328); /* PS1-layout */

    rec->prev_anim_id = rec->anim_id;
    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    rec->f15E = 0x4210;
    group->random = rand();
    PS1_FN(StgFn, gStgSnapshotHandlers[rec->f08])(rec);
    /* NEEDED: byte comparison and animation argument; plain variants differ
     * by 16 / 6 lines and grow 312 to 320 B (stageasm51 form audit). */
    if (rec->prev_anim_id != (u8)rec->anim_id) {
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
    } else if (group->flags & 0x10) {
        Actor_anim_tick_b(rec);
    } else {
        Actor_anim_select_yaw_pose((u8 *)rec, rec->prev_anim_id, rec->fA4);
    }
    if (group->flags & 8) {
        St14_queue_near_object_joint(rec);
    }
}

void Table_lookup_entry_stage(u8 *, u8 *);
void Chase_init(u8 *, u8, u32);
extern u8 St14_lake_group_actor_ground_probe_vector[];

/* The group at 0x350 of the record (PS1-layout, 0x18 bytes seen): StgRec f350, f352, a word at +4 (StgRec f354.x/.y, which
 * Stg_init_lake_group_actor clears as one word) and, at +0x16, f366. */
typedef struct {
    s16 f00;
    u16 f02;
    u32 f04;
    u8 pad08[0xE];
    s16 f16;
} StgGrp350;
PS1_LAYOUT(StgGrp350, 0x18);

/* Initializes the model and group work, taking the group size and life from the kind descriptor.
 * Starts animation 1 and forward motion with the attachment links cleared. */
void Stg_init_lake_group_actor(StgRec *actor) {
    StgGrp350 *group = (StgGrp350 *)((u8 *)actor + 0x350); /* PS1-layout */
    s32 life;

    actor->f0F = 1;
    actor->rot_x = 0;
    actor->rot_z = 0;
    STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0);
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, &actor->f03);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0); /* f15E is set again below */
    actor->f32C = 0x5A;
    STG_SET_HALF_PAIR(actor->f330, actor->f332, 0, 0);
    STG_SET_HALF_PAIR(actor->f334, actor->f336, 0, 0);
    /* NEEDED: the descriptor bytes read rec->f02 again at each use (a cached local: 22 differing lines) */
    Chase_init((u8 *)group, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF] /* PS1-layout: descriptor byte +0xF */, -0x60);
    actor->f340 = 0;
    actor->f344 = 0;
    group->f04 = 0;
    group->f16 = 0;
    life = (u32)PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] /* PS1-layout: descriptor byte +8 */ << 4;
    actor->f78 = PS1_A(St14_lake_group_actor_ground_probe_vector);
    actor->f08 = 1;
    actor->f09 = 1;
    STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
    actor->f6E = life;
    actor->fB0 = life;
    actor->fB2 = life;
    Actor_anim_select_yaw_pose((u8 *)actor, 1, 0);
    actor->f15E = 0x4210;
    actor->vel_x = 0x180;
    actor->vel_z = 0;
    actor->vel_y = 0;
    STG_SET_HALF_PAIR(actor->accel_x, actor->accel_y, 0, 0);
    STG_SET_HALF_PAIR(actor->f50, actor->f52, 0, 0);
}

void St14_spawn_crossing_fx(StgRec *, s32);
void St14_select_group_motion_state(StgRec *);
s32 St14_lake_group_apply_hit_damage(StgRec *);
extern u32 St14_lake_group_motion_phases[];

/* Advance Lake Ruins group movement, apply damage when enabled and trigger effects
 * at the four X crossings. When the phase completes, select the next motion. */
void St14_step_lake_group_motion(StgRec *actor) {
    St14UpdateGroup *group = (St14UpdateGroup *)((u8 *)actor + 0x328); /* PS1-layout */
    s32 old_x;
    s32 crossing;

    if (Chase_step_toward_player((u8 *)actor + 0x350 /* PS1-layout */, (u8 *)actor) != 0) {
        actor->f32C = actor->f32C | 0x20;
    } else {
        actor->f32C = actor->f32C & 0xFFDF;
    }
    if (group->flags & 2) {
        St14_lake_group_apply_hit_damage(actor);
    }
    PS1_FN(StgFn, St14_lake_group_motion_phases[actor->f09])(actor);
    old_x = ((StgMove *)actor)->pos2.x;
    crossing = 0;
    /* NEEDED (formlint): pos.x read in each of the four tests; cached, 15 differing lines, size 412 -> 400 B. */
    if (old_x < -0x500) {
        crossing = actor->pos.x >= -0x500;
    }
    if (old_x >= -0x2FF && actor->pos.x < -0x2FF) {
        crossing = 2;
    }
    if (((StgMove *)actor)->pos2.x >= 0x101 && actor->pos.x < 0x101) {
        crossing = 3;
    }
    if (((StgMove *)actor)->pos2.x < -0x100 && actor->pos.x >= -0x100) {
        crossing = 4;
    }
    if (crossing != 0) {
        St14_spawn_crossing_fx(actor, crossing - 1);
    }
    if (group->flags & 1) {
        St14_select_group_motion_state(actor);
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        group->flags = group->flags & 0xFFFE;
    }
    if (group->timer != 0) {
        group->timer = group->timer - 1;
    }
    group->transient = 0;
}

void Stg_fx_spawn_kind5_at_point(StgPos *);

/* Snapshot state 2 starts animation 4 and accelerates the actor downward
 * (positive Y through Offset_rotate_y). At y >= -1 it spawns effects at
 * model points 0, 1, 7 and 8, requests the pickup drop and releases the actor. */
void Stg_step_lake_group_actor_fall(StgRec *actor) {
    switch (actor->f0B) {
    case 0:
        actor->vel_x = 0;
        actor->vel_y = 0;
        actor->vel_z = 0;
        actor->anim_id = 4;
        actor->f0B = actor->f0B + 1;
        break;
    case 1:
        actor->vel_y = actor->vel_y + 0x40;
        Actor_move_by_heading((u8 *)actor, 0, actor->vel_y, 0);
        if (actor->pos.y >= -1) {
            Stg_fx_spawn_kind5_at_point((StgPos *)actor->f180); /* SVECTOR and StgPos are both four halfwords */
            Stg_fx_spawn_kind5_at_point((StgPos *)&actor->f180[1]);
            Stg_fx_spawn_kind5_at_point((StgPos *)&actor->f180[7]);
            Stg_fx_spawn_kind5_at_point((StgPos *)&actor->f180[8]);
            Stage_pickup_drop_first(actor, actor->f180);
            Pool_defer_class20_free((u8 *)actor);
        }
        break;
    }
}

/* Snapshot state 3 selects animation 0. The runner applies a changed selection. */
void St14_reset_lake_group_animation(StgRec *actor) {
    actor->anim_id = 0;
}

s32 St14_probe_player_and_turn_heading(StgRec *, s32, s32);

/* Turn toward the player while the 30-tick probe runs. Report the contact gate
 * and alignment to St14_select_group_motion_state when the phase completes. */
void St14_step_lake_group_turn_probe(StgRec *actor) {
    s32 probe_result;
    u16 ticks_left; /* NEEDED (formlint): widening changes one instruction in the zero test. */
    u32 flags;
    St14UpdateGroup *group = (St14UpdateGroup *)((u8 *)actor + 0x328) /* PS1-layout */;

    probe_result = St14_probe_player_and_turn_heading(actor, 2, 8);
    switch (actor->f0B) {
    case 0:
        group->probe_countdown = 0x1E;
        actor->anim_id = 0;
        actor->f0B = 1;
        return;
    case 1:
        ticks_left = group->probe_countdown - 1;
        group->probe_countdown = ticks_left;
        if (((u32) ticks_left << 0x10) == 0) {
            actor->f0B = 2;
            return;
        }
        return;
    case 2:
        flags = group->flags;
        if (flags & 0x20) {
            group->flags = flags | 0x80;
            if (probe_result & 2) {
                group->flags = flags | 0x180;
            }
        }
        group->flags |= 1;
        break;
    }
}
