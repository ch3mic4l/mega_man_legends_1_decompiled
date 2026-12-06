/* st1d (ST1D.BIN): STAGE_SUB_CITY, the game's save label "Sub-City" (docs/stages.md). */
#include "nearobj.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrect.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "stgmove.h"
#include "actoranim.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "psyq/libgpu.h"
#include "ovl/st1d_decls.h"

/* Stores the addresses of St1d_pool_20_handler_rows, St1d_pool_40_handler_rows, Subcity_pool_60_handlers, Subcity_stage_effect_kind_handlers, Subcity_pool_C0_handlers,
 * St1d_pool_E0_handlers as words at scratchpad offsets 0x58, 0x5C, 0x60, 0x64, 0x68, 0x6C; D_800B5320 =
 * 0. */
void Stg_install_object_tables(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(&St1d_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(&St1d_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(&Subcity_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(&Subcity_stage_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(&Subcity_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(&St1d_pool_E0_handlers);
    D_800B5320 = 0;
}

void Stg_clear_entry_word(void);
extern u32 Subcity_entry_backdrop_layers[], Subcity_entry_spawn_lists[], St1d_entry_scratchpad50_words[], Subcity_entry_environment_block_indices[];
extern u8 Subcity_entry_environment_records[], Subcity_environment_blocks[];
extern s8 D_800B55FE[];
extern s8 D_800C1B61[];
extern s8 D_800C356D[];
void Backdrop_load_layers(u32 *tab);
void func_8002EA50(u8 *, s32);
void Scene_apply_environment(u8 *, u8 *);
void Map_overlay_select_stage_row(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st1d's copy of the family in the st0f..st1e overlays; the form is the one in st1e:Stg_entry_setup without the x byte pointer): the entry's
 * rectangle (include/ovl/stgrect.h) goes to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, after Backdrop_load_layers on the entry's list;
 * D_800B55FE is set to 1; then the spawn list (func_8002EA50), the block and record (Scene_apply_environment), Map_overlay_select_stage_row(0) and the controller's next step Stg_clear_entry_word follow. */
/* FUNCTIONAL: STAGE_RECT_* accesses the game table at 0x80164004 through a memmap
 * constant (M27). STAGE_RECT_WORD also reads its byte storage through a u32 cast (P5). */
#ifdef NON_MATCHING
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;

    Backdrop_load_layers(PS1_P(u32, Subcity_entry_backdrop_layers[D_800C1B61[0]]));
    off = D_800C1B61[0] * 8;
    w = STAGE_RECT_W(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    off = STAGE_RECT_WORD(off);
    D_800B55FE[0] = 1;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    extra = &St1d_entry_scratchpad50_words[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    func_8002EA50(PS1_P(u8, Subcity_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&Subcity_environment_blocks[Subcity_entry_environment_block_indices[entry] * 8], &Subcity_entry_environment_records[entry * 40]);
    Map_overlay_select_stage_row(0);
    Stg_clear_entry_word();
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", Stg_entry_setup);
#endif

/* D_800989FC = 0. */
/* Clears the shared entry word D_800989FC after entry setup. */
void Stg_clear_entry_word(void) {
    D_800989FC = 0;
}

/* Calls StgFn D_800989F8 handed to the function whose address is word (s8)D_800C1B61 of the
 * table at St1d_area_handler_rows[D_800C1B62[0]].
 * Stg_area_handler_run without its scene-flag-0x1FF first table: the row is always D_800C1B62[0]. */
void Stg_area_row_handler_run(void) {
    PS1_FN(StgFn, PS1_P(u32, St1d_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

/* PS1-layout: the byte at +4 is a state (0: wait for flag 0x66 and step to 1, 1: wait for flag 0x616 and end at 0xFF) */
void Subcity_area_0_enable_slot_0_until_flag_616(StgRec *h) {
    switch (h->f04) {
    case 0:
        if (Sce_flag_test(0x66U) == 0) {
            Scene_update_paired_slot_flags(0, 1, 0);
            h->f04 = h->f04 + 1;
        } else {
            h->f04 = 0xFF;
        }
        break;
    case 1:
        if (Sce_flag_test(0x616U) != 0) {
            Scene_update_paired_slot_flags(0, 0, 0);
            h->f04 = 0xFF;
        }
        break;
    }
}

/* PS1-layout: the byte at +4 is a state (0: wait for flag 0x67 and step to 1, 1: wait for flag 0x617 and end at 0xFF) */
void Subcity_area_1_enable_slot_0_until_flag_617(StgRec *h) {
    switch (h->f04) {
    case 0:
        if (Sce_flag_test(0x67U) == 0) {
            Scene_update_paired_slot_flags(0, 1, 0);
            h->f04 = h->f04 + 1;
        } else {
            h->f04 = 0xFF;
        }
        break;
    case 1:
        if (Sce_flag_test(0x617U) != 0) {
            Scene_update_paired_slot_flags(0, 0, 0);
            h->f04 = 0xFF;
        }
        break;
    }
}

/* PS1-layout: the byte at +4 is a state (0: wait for flag 0x68 and step to 1, 1: wait for flag 0x618 and end at 0xFF) */
void Subcity_area_2_enable_slot_0_until_flag_618(StgRec *h) {
    switch (h->f04) {
    case 0:
        if (Sce_flag_test(0x68U) == 0) {
            Scene_update_paired_slot_flags(0, 1, 0);
            h->f04 = h->f04 + 1;
        } else {
            h->f04 = 0xFF;
        }
        break;
    case 1:
        if (Sce_flag_test(0x618U) != 0) {
            Scene_update_paired_slot_flags(0, 0, 0);
            h->f04 = 0xFF;
        }
        break;
    }
}

/* The area table selects this empty callback.
 * St1d_shared_area_scene_handlers word 3. */
void Subcity_step_area_03_idle(StgRec *unused) {}

/* The area table selects this empty callback.
 * St1d_shared_area_scene_handlers word 4. */
void Subcity_step_area_04_idle(StgRec *unused) {}

/* The area table selects this empty callback.
 * St1d_shared_area_scene_handlers word 5. */
void Subcity_step_area_05_idle(StgRec *unused) {}

/* PS1-layout: a random halfword at +0x432 (beyond StgRec's end). */
void St1d_actor_and_child_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    rec->f15E = 0x4210;
    *(s16 *)&((u8 *)rec)[0x432] = rand(); /* PS1-layout: the unnamed bytes at 0x432 (pad3B4) */
    PS1_FN(StgFn, St1d_actor_and_child_handlers[rec->f08])(rec);
}

void Hud_row_take(u8 *, s32, s32, s32, s32);
extern u32 D_8009884C;

/* Sets up a stage actor and its child: scale, state 1, the life (f6E, fB0, fB2) from byte 8 of its kind descriptor << 6 plus byte 8
 * of descriptor 0x48 of D_80098844 << 7, its St1dFx3E0 effect fields, a class-0x59 child (Pool_take_class20_actor) placed at its position
 * and turn, and a HUD row (Hud_row_take). */
void St1d_init_actor_and_child(StgRec *actor) {
    s32 life;
    u32 kinds; /* D_8009884C, the kind descriptor table, read once for both lookups */
    StgRec *child;

    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->f00 |= 2;
    func_8002F9C4((u8 *)actor, NULL);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0); /* f15E is set again below */
    actor->f08 = 1;
    actor->anim_id = 0;
    func_800322A8((u8 *)actor, 0, 0);
    actor->f15E = 0x4210;
    actor->f78 = 0;
    kinds = D_8009884C;
    /* f02 is read again for the +0x73 lookup below: caching it in one local changes 16 lines and shrinks the function from 512 to 500 bytes */
    life = ((u32)PS1_P(u8, PS1_P(u32, kinds)[actor->f02])[8] << 6) + ((u32)PS1_P(u8, PS1_P(u32, D_80098844)[0x48])[8] << 7); /* PS1-layout: descriptor bytes */
    actor->f6E = life;
    actor->fB0 = life;
    actor->fB2 = life;
    actor->f73 = PS1_P(u8, PS1_P(u32, kinds)[actor->f02])[0xA]; /* f02 is read again here: caching it in a local changes 16 lines and shrinks the function from 512 to 500 bytes */ /* PS1-layout: descriptor byte 0xA */
    actor->f0C |= 2;
    actor->f0D = -1;
    actor->f0E = actor->f0D; /* f0E takes f0D's value: 0xFF */
    actor->st1dFx.f42E = 0x3C;
    actor->st1dFx.f5A = 0xFF;
    actor->st1dFx.f5C = 7;
    actor->vel_x = 0xC;
    actor->st1dFx.f42C = 0;
    actor->st1dFx.f5B = 0;
    actor->st1dFx.f422 = 0;
    actor->st1dFx.f58 = 0;
    actor->st1dFx.f42A = 0xA00;
    actor->st1dFx.f58 = 0;
    actor->f64 = 0;
    child = (StgRec *)Pool_take_class20_actor();
    if (child != NULL) {
        actor->st1dFx.f59 = child->f01;
        child->f00 = 1;
        child->f02 = 0x59;
        child->f03 = 0;
        child->f04 = 0;
        child->f05 = 0;
        child->f56 = actor->f56;
        child->f0C = actor->f01;
        child->f0D = 0;
        child->f0E = 0;
        child->f0F = 0;
        child->pos = actor->pos;
        child->f1C = (u32)(s32)child->pos.x << 16;
        child->f20 = (u32)(s32)child->pos.y << 16;
        child->f24 = (u32)(s32)child->pos.z << 16;
    }
    Hud_row_take((u8 *)actor, 0, 0, 0x51, 0x2C580048);
    actor->st1dFx.eff18.word = 0;
    actor->st1dFx.eff20.word = 0;
    actor->st1dFx.eff28.word = 0;
    actor->st1dFx.eff30.word = 0;
}

extern u32 Subcity_damage_phase_handlers[];

/* Applies damage and dispatches the state handler, then updates the linked object and effects. */
/* FAKEMATCH(ps1-split, edited body): the eight bytes at +0x54 (rot_x, f56, rot_z, f5A) copy to the linked object as one unaligned block (lwl/lwr/swl/swr) through PS1_COPY_BYTES8_HALVES; a cast eight-byte view was refused ([P4]/[P5]), ruling OF1-Q1 (b), user 2026-12-02. Functest: st1d_St1d_step_damage_dispatch. */
void St1d_step_damage_dispatch(StgRec *rec) {
    St1dFx3E0 *fx = &rec->st1dFx;
    s32 damage;
    u16 health; /* NEEDED (formlint): local health: u16 -> u32: 1 differing line; u16 -> s32: 1 differing line. */
    s32 accumulated;
    StgPos *sound_pos;
    s32 sound_id;
    StgRec *linked;

    if (!(rec->f0C & 2)) {
        damage = (s32)fx->eff20.word;
        if ((s16)damage != 0) {
            rec->fB2 = rec->f6E; /* NEEDED (formlint): reread rec->f6E x2 cached in a new local of the field's own type: 3 differing lines. */
            health = (u32)rec->f6E - (u32)damage;
            rec->f6E = health;
            if ((s16)health < 0) {
                fx->f5B = 2;
                rec->state = 0;
                fx->f42C = 0x3C;
            } else {
                accumulated = (u32)fx->f434 + (u32)damage;
                fx->f434 = accumulated;
                if ((u16)accumulated >= (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9]) {
                    sound_id = 0xA2;
                    sound_pos = &rec->pos;
                    fx->f434 = 0;
                    rec->f0C |= 0x40;
                } else {
                    sound_id = 0xA0;
                    sound_pos = &rec->pos;
                }
                func_8001A050(sound_id, sound_pos);
            }
            rec->f15E = 0x7FFF;
        } else {
            if (fx->eff18.word & 0x00FFFFFF) { /* PS1-layout */
                func_8001A050(0xA3, &rec->pos);
            }
            if (fx->eff28.word & 0x00FFFFFF) { /* PS1-layout */
                func_8001A050(0xA3, &rec->pos);
            }
            if (fx->eff30.word & 0x00FFFFFF) { /* PS1-layout */
                func_8001A050(0xA3, &rec->pos);
            }
        }
    } else if ((s8)rec->f0F != 0) {
        rec->f15E = 0x7FFF;
        rec->f0F = rec->f0F - 1;
    } else {
        if (fx->eff20.word & 0x00FFFFFF) {
            func_8001A050(0xA3, &rec->pos);
        }
        if (fx->eff18.word & 0x00FFFFFF) {
            func_8001A050(0xA3, &rec->pos);
        }
        if (fx->eff28.word & 0x00FFFFFF) {
            func_8001A050(0xA3, &rec->pos);
        }
        if (fx->eff30.word & 0x00FFFFFF) {
            func_8001A050(0xA3, &rec->pos);
        }
    }
    if ((fx->f5B != 2) && (rec->f0C & 0x40)) {
        fx->f5B = 1;
    }
    PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
    if (fx->f5B != 2) {
        linked = (StgRec *)func_80036294(fx->f59);
        PS1_COPY_BYTES8_HALVES(linked->rot_x, linked->f56, linked->rot_z, linked->f5A, rec->rot_x, rec->f56, rec->rot_z, rec->f5A);
        linked->pos = rec->pos;
        fx->pos[0] = rec->f180[0].vx;
        fx->pos[1] = rec->f180[0].vy + 0x28;
        fx->pos[2] = rec->f180[0].vz;
        fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
        fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
        fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
        Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, (s8)rec->f73 | 0x04080000, 0, 0x80);
        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
        fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
        fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
        fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
        Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, (s8)rec->f73 | 0x04080000, 0, 0x80);
        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
        fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
        fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
        fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
        Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, (s8)rec->f73 | 0x04080000, 0, 0x80);
        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
        fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
        fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
        fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
        Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, (s8)rec->f73 | 0x04080000, 0, 0);
        if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
            func_8001A050(0x1C3, &rec->pos);
        }
    }
    func_80032488(rec);
    fx->eff18.word = 0;
    fx->eff20.word = 0;
    fx->eff28.word = 0;
    fx->eff30.word = 0;
}

/* Calls Pool_defer_class40_free(h). */
void St1d_defer_class40_free_0E38(StgRec *h) {
    u8 *rec = (u8 *)h;
    Pool_defer_class40_free(rec);
}
extern u32 St1d_path_population_state_handlers[];

extern u8 D_8009F108[]; /* 16 slots of 0x3C0 bytes (pool_alloc.c) */

/* Counts the used slots of the pool D_8009F108 (byte +0 nonzero) whose byte +2 is 0x37 (c37) or 3 (c3); sub = h + 0x3E0.
 * When the halfword sub + 0x4E is 0x3C: f0C |= mask 0x01, calls St1d_path_population_state_handlers[state](h) and returns. Otherwise calls
 * Subcity_path_motion_handlers[f09](h), sets byte sub + 0x5C to 9 when f0D < 0, else to 8 when (s8)f0E < 0, and adds 1 to the halfword
 * sub + 0x4E when c37 + c3 < byte sub + 0x5C. */
/* Step the route until the 60-tick population gate opens. The counts cover
 * active pool types 0x37 and 3, with a cap selected from the current link bytes. */
void Stg_path_step_population_gate(StgRec *record) {
    u8 *path = (u8 *)record + 0x3E0; /* PS1-layout */
    s8 type37_count = 0; /* s8 counters and index, as in Stg_path_spawn_linked_actor: the asm sign-extends each with an sll/sra 0x18 pair (widening either count or the slot index shrinks 392 -> 384/384/364 B) */
    s8 type3_count = 0;
    s8 slot = 0;

    do {
        /* off is a local so that each pool access forms its own sym(reg) address, as in Stg_path_spawn_linked_actor */
        s32 slot_offset = slot * 0x3C0;
        if (*(s8 *)&D_8009F108[slot_offset] != 0) {
            s32 actor_type = D_8009F108[slot_offset + 2];
            if (actor_type == 0x37) {
                type37_count++;
            }
            if (actor_type == 3) {
                type3_count++;
            }
        }
        slot++;
    } while (slot < 16);
    if (*(s16 *)(path + 0x4E) == 0x3C) { /* PS1-layout */
        record->f0C |= 1;
        PS1_FN(StgFn, St1d_path_population_state_handlers[record->state])(record);
        return;
    }
    PS1_FN(StgFn, Subcity_path_motion_handlers[record->f09])(record);
    if (record->f0D < 0) {
        path[0x5C] = 9; /* PS1-layout */
    } else if ((s8)record->f0E < 0) {
        path[0x5C] = 8; /* PS1-layout */
    }
    if (type37_count + type3_count < path[0x5C]) { /* PS1-layout */
        *(u16 *)(path + 0x4E) = *(u16 *)(path + 0x4E) + 1; /* PS1-layout */
    }
}

/* Calls St1d_path_anim_handlers[f0B](rec). */
void Stg_dispatch_f0B_handler(StgRec *rec) {
    PS1_FN(StgFn, St1d_path_anim_handlers[rec->f0B])(rec);
}

extern u8 Subcity_path_row_kinds[];

/* PS1-layout: per-frame step of the same kind of stage object as Stg_path_step_by_angle, walking the table rows by position (+0x14/+0x18 against the row's halfwords
 * at Subcity_path_row_x and Subcity_path_row_z) instead of by angle. It moves the object by func_8002FEA4 (offset +0x44 times 16), restarts animation 0 when the frame counter at
 * +0x42C reaches 0x140 (counting from 0x100 to 0x140 otherwise), and, by the direction halfword at +0x64, takes the row's kind (byte 0, mode 0 or 1): once the
 * position has reached the row's, Stg_path_load_row_and_target loads the next row and the row index (+0x438), the byte at +9, the angle at +0x428 and the animation (1 or 4)
 * are set, while the flag at +0x52 of the group may instead flip the direction or move the row index to a fixed row. */
/* Move along the current route row and advance at its X or Z target.
 * The row kind and direction determine the next row, yaw and animation. */
void Stg_path_step_by_position(StgRec *record) {
    St1dFx3E0 *path;
    StgRec *animated_actor;
    s32 row_kind;
    s16 anim_frame; /* matching form: a halfword; a word local changes the code and shrinks the function from 2280 to 2272 bytes */

    path = &record->st1dFx;
    if (record->f0C & 1) {
        return;
    }
    animated_actor = (StgRec *)func_80036294(path->f59);
    func_8002FEA4((u8 *)record, (u32)(s32)record->vel_x << 4, 0, 0);
    anim_frame = path->f42C;
    if (anim_frame == 0x140) {
        path->f42C = 0;
        animated_actor->anim_id = 0;
        func_800322A8((u8 *)animated_actor, 0, 0);
    } else if ((u16)(anim_frame - 0x100) < 0x40) {
        path->f42C = anim_frame + 1;
    }
    if (record->f64 == 0) {
        row_kind = Subcity_path_row_kinds[path->f58 * 10];
        if (row_kind == 2) {
            if (record->pos.z < *(s16 *)&Subcity_path_row_z[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
                return;
            }
            if (path->f432 & 1) {
                path->f58 = 0x8;
                Stg_path_load_row_and_target((u8 *)record);
                path->f58 = path->f58 + 1;
                record->f64 = 1;
                record->f09 = record->f09 + 1;
                path->f428 = 0x400;
                animated_actor->anim_id = 4;
                func_800322A8((u8 *)animated_actor, 4, 0);
            } else {
                Stg_path_load_row_and_target((u8 *)record);
                path->f58 = path->f58 + 1;
                record->f09 = record->f09 + 1;
                path->f428 = 0xC00;
                animated_actor->anim_id = 1;
                func_800322A8((u8 *)animated_actor, 1, 0);
            }
        } else if (row_kind == 0) {
            if (record->pos.x < *(s16 *)&Subcity_path_row_x[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
                return;
            }
            Stg_path_load_row_and_target((u8 *)record);
            path->f58 = path->f58 + 1;
            record->f09 = record->f09 + 1;
            path->f428 = 0;
            animated_actor->anim_id = 1;
            func_800322A8((u8 *)animated_actor, 1, 0);
        } else if (row_kind == 3) {
            if (record->pos.z > *(s16 *)&Subcity_path_row_z[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
                return;
            }
            Stg_path_load_row_and_target((u8 *)record);
            path->f58 = path->f58 + 1;
            record->f09 = record->f09 + 1;
            path->f428 = 0x400;
            animated_actor->anim_id = 1;
            func_800322A8((u8 *)animated_actor, 1, 0);
        } else if (row_kind == 1 && record->pos.x <= *(s16 *)&Subcity_path_row_x[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
            if (path->f432 & 1) {
                path->f58 = 0xD;
                return;
            }
            Stg_path_load_row_and_target((u8 *)record);
            path->f58 = path->f58 + 1;
            record->f09 = record->f09 + 1;
            path->f428 = 0x800;
            animated_actor->anim_id = 1;
            func_800322A8((u8 *)animated_actor, 1, 0);
        } else {
            /* the table byte is read again: the tests above join here from several paths */
            row_kind = Subcity_path_row_kinds[path->f58 * 10];
            if (row_kind == 7) {
                if (record->pos.x > *(s16 *)&Subcity_path_row_x[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
                    return;
                }
                Stg_path_load_row_and_target((u8 *)record);
                path->f58 = path->f58 - 1;
                record->f09 = record->f09 + 1;
                path->f428 = 0x800;
                animated_actor->anim_id = 1;
                func_800322A8((u8 *)animated_actor, 1, 0);
            } else if (row_kind == 4) {
                if (record->pos.z < *(s16 *)&Subcity_path_row_z[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
                    return;
                }
                Stg_path_load_row_and_target((u8 *)record);
                path->f58 = path->f58 - 1;
                record->f09 = record->f09 + 1;
                path->f428 = 0xC00;
                animated_actor->anim_id = 1;
                func_800322A8((u8 *)animated_actor, 1, 0);
            } else if (row_kind == 6) {
                if (record->pos.x < *(s16 *)&Subcity_path_row_x[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
                    return;
                }
                if (path->f432 & 1) {
                    Stg_path_load_row_and_target((u8 *)record);
                    path->f58 = path->f58 - 1;
                    record->f09 = record->f09 + 1;
                    path->f428 = 0;
                    animated_actor->anim_id = 1;
                    func_800322A8((u8 *)animated_actor, 1, 0);
                } else {
                    path->f58 = 0x2;
                    return;
                }
            } else if (row_kind == 5) {
                if (record->pos.z > *(s16 *)&Subcity_path_row_z[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
                    return;
                }
                if (path->f432 & 1) {
                    path->f58 = 0x7;
                    Stg_path_load_row_and_target((u8 *)record);
                    path->f58 = path->f58 - 1;
                    record->f64 = 1;
                    record->f09 = record->f09 + 1;
                    path->f428 = 0xC00;
                    animated_actor->anim_id = 4;
                    func_800322A8((u8 *)animated_actor, 4, 0);
                } else {
                    Stg_path_load_row_and_target((u8 *)record);
                    path->f58 = path->f58 - 1;
                    record->f09 = record->f09 + 1;
                    path->f428 = 0x400;
                    animated_actor->anim_id = 1;
                    func_800322A8((u8 *)animated_actor, 1, 0);
                }
            }
        }
    } else {
        path->f426 = -0xF;
        row_kind = Subcity_path_row_kinds[path->f58 * 10];
        if (row_kind == 1) {
            if (record->pos.z > *(s16 *)&Subcity_path_row_z[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
                return;
            }
            if (path->f432 & 1) {
                path->f58 = 0xF;
                Stg_path_load_row_and_target((u8 *)record);
                path->f58 = path->f58 - 1;
                record->f64 = 0;
                record->f09 = record->f09 + 1;
                path->f428 = 0x400;
                animated_actor->anim_id = 1;
                func_800322A8((u8 *)animated_actor, 1, 0);
            } else {
                Stg_path_load_row_and_target((u8 *)record);
                path->f58 = path->f58 - 1;
                record->f09 = record->f09 + 1;
                path->f428 = 0xC00;
                animated_actor->anim_id = 4;
                func_800322A8((u8 *)animated_actor, 4, 0);
            }
        } else if (row_kind == 3) {
            if (record->pos.x < *(s16 *)&Subcity_path_row_x[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
                return;
            }
            Stg_path_load_row_and_target((u8 *)record);
            path->f58 = path->f58 - 1;
            record->f09 = record->f09 + 1;
            path->f428 = 0x800;
            animated_actor->anim_id = 4;
            func_800322A8((u8 *)animated_actor, 4, 0);
        } else if (row_kind == 0) {
            if (record->pos.z < *(s16 *)&Subcity_path_row_z[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
                return;
            }
            Stg_path_load_row_and_target((u8 *)record);
            path->f58 = path->f58 - 1;
            record->f09 = record->f09 + 1;
            path->f428 = 0x400;
            animated_actor->anim_id = 4;
            func_800322A8((u8 *)animated_actor, 4, 0);
        } else if (row_kind == 2) {
            if (record->pos.x > *(s16 *)&Subcity_path_row_x[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
                return;
            }
            if (path->f432 & 1) {
                Stg_path_load_row_and_target((u8 *)record);
                path->f58 = path->f58 - 1;
                record->f09 = record->f09 + 1;
                path->f428 = 0;
                animated_actor->anim_id = 4;
                func_800322A8((u8 *)animated_actor, 4, 0);
            } else {
                path->f58 = 0xA;
                return;
            }
        } else if (row_kind == 4) {
            if (record->pos.x > *(s16 *)&Subcity_path_row_x[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
                return;
            }
            Stg_path_load_row_and_target((u8 *)record);
            path->f58 = path->f58 + 1;
            record->f09 = record->f09 + 1;
            path->f428 = 0;
            animated_actor->anim_id = 4;
            func_800322A8((u8 *)animated_actor, 4, 0);
        } else if (row_kind == 7) {
            if (record->pos.z > *(s16 *)&Subcity_path_row_z[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
                return;
            }
            Stg_path_load_row_and_target((u8 *)record);
            path->f58 = path->f58 + 1;
            record->f09 = record->f09 + 1;
            path->f428 = 0xC00;
            animated_actor->anim_id = 4;
            func_800322A8((u8 *)animated_actor, 4, 0);
        } else if (row_kind == 5) {
            if (record->pos.x < *(s16 *)&Subcity_path_row_x[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
                return;
            }
            if (path->f432 & 1) {
                Stg_path_load_row_and_target((u8 *)record);
                path->f58 = path->f58 + 1;
                record->f09 = record->f09 + 1;
                path->f428 = 0x800;
                animated_actor->anim_id = 4;
                func_800322A8((u8 *)animated_actor, 4, 0);
            } else {
                path->f58 = 0x5;
                return;
            }
        } else if (row_kind == 6) {
            if (record->pos.z < *(s16 *)&Subcity_path_row_z[path->f58 * 10]) { /* PS1-layout: a halfword of a 10-byte row of the byte table */
                return;
            }
            if (path->f432 & 1) {
                path->f58 = 0x0;
                Stg_path_load_row_and_target((u8 *)record);
                path->f58 = path->f58 + 1;
                record->f64 = 0;
                record->f09 = record->f09 + 1;
                path->f428 = 0xC00;
                animated_actor->anim_id = 1;
                func_800322A8((u8 *)animated_actor, 1, 0);
            } else {
                Stg_path_load_row_and_target((u8 *)record);
                path->f58 = path->f58 + 1;
                record->f09 = record->f09 + 1;
                path->f428 = 0x400;
                animated_actor->anim_id = 4;
                func_800322A8((u8 *)animated_actor, 4, 0);
            }
        }
    }
}
/* PS1-layout: per-frame step of a stage object that steps through the rows of a table (rows of 10 bytes at Subcity_path_row_kinds, the row index is the byte at +0x438) while the
 * angle at +0x428 turns by the rate at +0x426 (always +-4, by the direction halfword at +0x64). The frame counter at +0x42C starts the animation change of the
 * object found by func_80036294 at frames 0x40 and 0x100. The row's kind (byte 0) decides, for the angle reached, whether the object moves on to the next
 * row (Stg_path_load_row_position, then the row index, the heading at +0x56 and the byte at +9 change) or goes on turning (St1d_path_step_arc). */
/* Turn at the current route row and advance when its yaw target allows it.
 * The linked actor changes animation at the turn timing marks. */
void Stg_path_step_by_angle(StgRec *record) {
    u8 *bytes = (u8 *)record; /* PS1-layout: the record is untyped here */
    St1dFx3E0 *path;
    u8 *animated_actor;
    s32 row_kind;

    path = &record->st1dFx;
    if (bytes[0xC] & 1) { /* PS1-layout */
        return;
    }
    animated_actor = func_80036294(bytes[0x439]); /* PS1-layout */
    /* the store is written in each arm: a shared store of one selected value compiles to a skipped load of the constant */
    if (*(s16 *)&bytes[0x64] == 0) { /* PS1-layout */
        record->st1dFx.f426 = 4;
    } else {
        record->st1dFx.f426 = -4;
    }
    path->f428 = (path->f428 + path->f426) & 0xFFF;
    path->f42C = path->f42C + 1;
    if (path->f42C == 0x40) {
        if (*(s16 *)&bytes[0x64] == 0) { /* PS1-layout */
            animated_actor[0xAC] = 2; /* PS1-layout */
        } else {
            animated_actor[0xAC] = 5; /* PS1-layout */
        }
        func_800322A8(animated_actor, animated_actor[0xAC], 0); /* PS1-layout */
    } else if (path->f42C == 0x100) {
        if (*(s16 *)&bytes[0x64] == 0) { /* PS1-layout */
            animated_actor[0xAC] = 3; /* PS1-layout */
        } else {
            animated_actor[0xAC] = 6; /* PS1-layout */
        }
        func_800322A8(animated_actor, animated_actor[0xAC], 0); /* PS1-layout */
    }
    if (*(s16 *)&bytes[0x64] == 0) { /* PS1-layout */
        row_kind = Subcity_path_row_kinds[path->f58 * 10];
        if (row_kind == 2) {
            if (path->f428 >= 0xC00) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = path->f58 + 1;
            *(s16 *)&bytes[0x56] = 0xC00; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        } else if (row_kind == 0) {
            if (path->f428 < 0x400) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = path->f58 + 1;
            *(s16 *)&bytes[0x56] = 0; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        } else if (row_kind == 3) {
            if (path->f428 < 0x800) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = path->f58 + 1;
            *(s16 *)&bytes[0x56] = 0x400; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        } else if (row_kind == 1) {
            if (path->f428 <= 0xC00) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = 0;
            *(s16 *)&bytes[0x56] = 0x800; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        } else if (row_kind == 7) {
            if (path->f428 <= 0xC00) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = path->f58 - 1;
            *(s16 *)&bytes[0x56] = 0x800; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        } else if (row_kind == 4) {
            if (path->f428 >= 0xC00) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = path->f58 - 1;
            *(s16 *)&bytes[0x56] = 0xC00; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        } else if (row_kind == 6) {
            if (path->f428 <= 0x400) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = 0xF;
            *(s16 *)&bytes[0x56] = 0; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        } else if (row_kind == 5) {
            if (path->f428 <= 0x800) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = path->f58 - 1;
            *(s16 *)&bytes[0x56] = 0x400; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        }
    } else {
        row_kind = Subcity_path_row_kinds[path->f58 * 10];
        if (row_kind == 1) {
            if (path->f428 >= 0x800) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = path->f58 - 1;
            *(s16 *)&bytes[0x56] = 0xC00; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        } else if (row_kind == 3) {
            if (path->f428 >= 0x400) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = path->f58 - 1;
            *(s16 *)&bytes[0x56] = 0x800; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        } else if (row_kind == 0) {
            if (path->f428 <= 0x400) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = path->f58 - 1;
            *(s16 *)&bytes[0x56] = 0x400; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        } else if (row_kind == 2) {
            if (path->f428 >= 0xC00) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = 7;
            *(s16 *)&bytes[0x56] = 0; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        } else if (row_kind == 4) {
            if (path->f428 >= 0xC00) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = path->f58 + 1;
            *(s16 *)&bytes[0x56] = 0; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        } else if (row_kind == 7) {
            if (path->f428 >= 0x800) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = path->f58 + 1;
            *(s16 *)&bytes[0x56] = 0xC00; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        } else if (row_kind == 5) {
            if (path->f428 >= 0x400) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = 8;
            *(s16 *)&bytes[0x56] = 0x800; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        } else if (row_kind == 6) {
            if (path->f428 <= 0x400) {
                St1d_path_step_arc(bytes);
                return;
            }
            Stg_path_load_row_position(bytes);
            path->f58 = path->f58 + 1;
            *(s16 *)&bytes[0x56] = 0x400; /* PS1-layout */
            bytes[9] = bytes[9] - 1; /* PS1-layout */
        }
    }
}

/* Entry step for the object-waiting step St1d_path_wait_link_fa7_then_advance. Neither f0D nor f0E names an object: fAC = 5 (func_800322A8) and the id byte at +0x43A = 0xFF.
 * Otherwise animation 0; the id (f0E when positive, else f0D) goes to the id byte st1dFx.f5A (+0x43A) and the named object gets mask 0x08
 * (f0E case also mask 0x04 on the f0D object) in its flag byte at +0xE. Then the byte at +0xA is incremented. */
/* FAKEMATCH(D7, edited body): &rec->st1dFx is formed at entry and held across func_800322A8 for one store of its f5A on each path (D7, refused 2026-10-29 review; R1/R2 2026-11-11 name one use) */
void St1d_path_start_link_wait(StgRec *rec) {
    St1dFx3E0 *fx = &rec->st1dFx;
    StgRec *other;

    if ((rec->f0D < 0) && ((s8)rec->f0E < 0)) {
        rec->anim_id = 5;
        fx->f5A = 0xFF;
        func_800322A8((u8 *)rec, (u8)rec->anim_id, 0);
    } else {
        rec->anim_id = 0;
        func_800322A8((u8 *)rec, 0, 0);
        if ((s8)rec->f0E > 0) {
            fx->f5A = rec->f0E;
            other = (StgRec *)func_80036294((s8)rec->f0E);
            other->f0E |= 8;
            other = (StgRec *)func_80036294(rec->f0D);
            other->f0E |= 4;
        } else {
            fx->f5A = rec->f0D;
            other = (StgRec *)func_80036294(rec->f0D);
            other->f0E |= 8;
        }
    }
    rec->state += 1;
}

/* A step of an st1d stage record (rec): the byte at +0x43A names the object the step is waiting on. Without one (0xFF) the record's own touch flags
 * (fA6 bit 2: func_8001A050 sound 0x1C4 at its position; bit 1: clears bit 1 of f0C) are handled and, once fA7 is -1, it starts animation 6
 * (func_800322A8) and advances its state. With one that is also the object bytes f0E / f0D name, the same flags are handled on that object
 * (func_80036294 looks it up) and, once its fA7 is -1, the record advances and the object gets bit 4 set and bit 3 cleared in its flag byte at +0xE.
 * With any other object the state just advances. What the object is is not read yet. */
void St1d_path_wait_link_fa7_then_advance(StgRec *rec) {
    StgRec *target;
    u32 id;

    id = ((u8 *)rec)[0x43A]; /* PS1-layout: past the end of StgRec */
    if (id == 0xFF) {
        if (rec->fA6 & 4) {
            func_8001A050(0x1C4, &rec->pos);
        }
        if (rec->fA6 & 1) {
            rec->f0C = rec->f0C & 0xFD;
        }
        if (rec->fA7 == -1) {
            rec->anim_id = 6;
            rec->state = rec->state + 1;
            func_800322A8((u8 *)rec, 6, 0);
        }
    } else if (((s8)rec->f0E == id) || (rec->f0D == id)) {
        target = (StgRec *)func_80036294(id);
        if (target->fA6 & 4) {
            func_8001A050(0x1C4, &target->pos);
        }
        if (target->fA6 & 1) {
            target->f0E = target->f0E & 0xFD;
        }
        if (target->fA7 == -1) {
            rec->state = rec->state + 1;
            target->f0E = (target->f0E & 0xF7) | 0x10;
        }
    } else {
        rec->state = rec->state + 1;
    }
}

/* id = byte +0x43A. When id == 0xFF, or (s8)f0E == id, or f0D == id: v = this record's fA7 (id
 * == 0xFF) or fA7 of func_80036294(id) (otherwise), and state++ when v == -1. In the other
 * case the halfword +0x430 = 0x3C, state++ and return (so the cfg->f430 = 0 at the end is
 * skipped). Then, when state == 3 (after that increment): over the 16 entries of D_8009F108
 * (stride 0x3C0) whose first byte is nonzero, c37 counts those with byte 2 == 0x37 and c3
 * those with byte 2 == 3. When c3 + c37 < cfg->f5C (cfg = block at +0x3E0): id = cfg->f5A
 * (func_80036294(id) is called, result unused, when id != 0xFF) and one record o =
 * Pool_take_class20_actor() is made (the spawn is skipped when it is NULL). Kind A (f02 = 0x37, f03 = 1,
 * f0C = 0, y offset 0xC0) is used when c3 == c37 and cfg->f432 & 1 is set, or when c37 < c3;
 * kind B (f02 = 3, f03 = 0x41, f0C = 0x10, y offset 0x100) when c3 == c37 and that mask is
 * clear, or when c37 > c3. In both kinds f00 = 1, f04, f05, f0D, f0E, f0F = 0, f56 = (angle +
 * 0x800) & 0xFFF and pos = x, y + offset, z, taken from the near-object entry
 * func_80036294(id) (halfwords +0x56, +0x1B8, +0x1BA, +0x1BC) when id != 0xFF, else from this
 * record's f56 and halfwords +0x1E0, +0x1E2, +0x1E4; f1C/f20/f24 = pos x/y/z << 16. cfg->f430 =
 * 0 ends every path except the early return above. */
/* Check the current link before allocating a new actor near the chosen anchor.
 * The active pool counts and path flag select the actor type. */
void Stg_path_spawn_linked_actor(StgRec *record) {
    s8 type37_count = 0; /* matching form: byte counters; widening either one shrinks the function from 1228 to 1220 bytes */
    s8 type3_count = 0;
    s8 slot;
    s32 link_status; /* the id's A7 byte */
    St1dFx3E0 *path = &record->st1dFx;
    s32 link_id = *((u8 *)record + 0x43A); /* PS1-layout */
    StgRec *spawned_actor;
    u8 *anchor;

    if ((link_id == 0xFF) || ((s8)record->f0E == link_id) || (record->f0D == link_id)) {
        /* the id test is repeated: the plain chain puts the not-ours arm before the A7 check */
        if (link_id == 0xFF) {
            link_status = record->fA7;
        } else {
            link_status = ((StgRec *)func_80036294(link_id))->fA7;
        }
        if (link_status == -1) {
            record->state++;
        }
    } else {
        record->st1dFx.f430 = 0x3C;
        record->state++;
        return;
    }
    if (record->state == 3) {
        slot = 0;
        do {
            /* off is a local so that each pool access forms its own sym(reg) address, as in the original (no hoisted base) */
            s32 slot_offset = slot * 0x3C0;
            if (*(s8 *)&D_8009F108[slot_offset] != 0) {
                u32 actor_type = D_8009F108[slot_offset + 2];
                if (actor_type == 0x37) {
                    type37_count++;
                }
                if (actor_type == 3) {
                    type3_count++;
                }
            }
            slot++;
        } while (slot < 16); /* narrow s8 index: the loop test is on the sign-extended byte */
        if (type3_count + type37_count < path->f5C) {
            link_id = path->f5A;
            if (link_id != 0xFF) {
                func_80036294(link_id);
            }
            /* The four spawn arms are kept apart on purpose: a shared body (or a condition merging the equal-count and fewer-0x37 cases) compiles to a different layout. */
            if (type3_count == type37_count) {
                if (path->f432 & 1) {
                    spawned_actor = (StgRec *)Pool_take_class20_actor();
                    if (spawned_actor == 0) {
                        goto spawn_done;
                    }
                    spawned_actor->f00 = 1;
                    spawned_actor->f02 = 0x37;
                    spawned_actor->f03 = 1;
                    spawned_actor->f04 = 0;
                    spawned_actor->f05 = 0;
                    spawned_actor->f0C = 0;
                    spawned_actor->f0D = 0;
                    spawned_actor->f0E = 0;
                    spawned_actor->f0F = 0;
                    link_id = path->f5A;
                    if (link_id != 0xFF) {
                        anchor = func_80036294(link_id);
                        spawned_actor->f56 = (*(u16 *)(anchor + 0x56) + 0x800) & 0xFFF; /* PS1-layout: near-object entry */
                        spawned_actor->pos.x = *(u16 *)(anchor + 0x1B8); /* PS1-layout: near-object entry */
                        spawned_actor->pos.y = *(u16 *)(anchor + 0x1BA) + 0xC0; /* PS1-layout: near-object entry */
                        spawned_actor->pos.z = *(u16 *)(anchor + 0x1BC); /* PS1-layout: near-object entry */
                    } else {
                        spawned_actor->f56 = (*(u16 *)&record->f56 + 0x800) & 0xFFF;
                        spawned_actor->pos.x = *(u16 *)((u8 *)record + 0x1E0); /* PS1-layout */
                        spawned_actor->pos.y = *(u16 *)((u8 *)record + 0x1E2) + 0xC0; /* PS1-layout */
                        spawned_actor->pos.z = *(u16 *)((u8 *)record + 0x1E4); /* PS1-layout */
                    }
                } else {
                    spawned_actor = (StgRec *)Pool_take_class20_actor();
                    if (spawned_actor == 0) {
                        goto spawn_done;
                    }
                    spawned_actor->f00 = 1;
                    spawned_actor->f02 = 3;
                    spawned_actor->f03 = 0x41;
                    spawned_actor->f04 = 0;
                    spawned_actor->f05 = 0;
                    spawned_actor->f0C = 0x10;
                    spawned_actor->f0D = 0;
                    spawned_actor->f0E = 0;
                    spawned_actor->f0F = 0;
                    link_id = path->f5A;
                    if (link_id != 0xFF) {
                        anchor = func_80036294(link_id);
                        spawned_actor->f56 = (*(u16 *)(anchor + 0x56) + 0x800) & 0xFFF; /* PS1-layout: near-object entry */
                        spawned_actor->pos.x = *(u16 *)(anchor + 0x1B8); /* PS1-layout: near-object entry */
                        spawned_actor->pos.y = *(u16 *)(anchor + 0x1BA) + 0x100; /* PS1-layout: near-object entry */
                        spawned_actor->pos.z = *(u16 *)(anchor + 0x1BC); /* PS1-layout: near-object entry */
                    } else {
                        spawned_actor->f56 = (*(u16 *)&record->f56 + 0x800) & 0xFFF;
                        spawned_actor->pos.x = *(u16 *)((u8 *)record + 0x1E0); /* PS1-layout */
                        spawned_actor->pos.y = *(u16 *)((u8 *)record + 0x1E2) + 0x100; /* PS1-layout */
                        spawned_actor->pos.z = *(u16 *)((u8 *)record + 0x1E4); /* PS1-layout */
                    }
                }
            } else if (type37_count < type3_count) {
                spawned_actor = (StgRec *)Pool_take_class20_actor();
                if (spawned_actor == 0) {
                    goto spawn_done;
                }
                spawned_actor->f00 = 1;
                spawned_actor->f02 = 0x37;
                spawned_actor->f03 = 1;
                spawned_actor->f04 = 0;
                spawned_actor->f05 = 0;
                spawned_actor->f0C = 0;
                spawned_actor->f0D = 0;
                spawned_actor->f0E = 0;
                spawned_actor->f0F = 0;
                link_id = path->f5A;
                if (link_id != 0xFF) {
                    anchor = func_80036294(link_id);
                    spawned_actor->f56 = (*(u16 *)(anchor + 0x56) + 0x800) & 0xFFF; /* PS1-layout: near-object entry */
                    spawned_actor->pos.x = *(u16 *)(anchor + 0x1B8); /* PS1-layout: near-object entry */
                    spawned_actor->pos.y = *(u16 *)(anchor + 0x1BA) + 0xC0; /* PS1-layout: near-object entry */
                    spawned_actor->pos.z = *(u16 *)(anchor + 0x1BC); /* PS1-layout: near-object entry */
                } else {
                    spawned_actor->f56 = (*(u16 *)&record->f56 + 0x800) & 0xFFF;
                    spawned_actor->pos.x = *(u16 *)((u8 *)record + 0x1E0); /* PS1-layout */
                    spawned_actor->pos.y = *(u16 *)((u8 *)record + 0x1E2) + 0xC0; /* PS1-layout */
                    spawned_actor->pos.z = *(u16 *)((u8 *)record + 0x1E4); /* PS1-layout */
                }
            } else {
                spawned_actor = (StgRec *)Pool_take_class20_actor();
                if (spawned_actor == 0) {
                    goto spawn_done;
                }
                spawned_actor->f00 = 1;
                spawned_actor->f02 = 3;
                spawned_actor->f03 = 0x41;
                spawned_actor->f04 = 0;
                spawned_actor->f05 = 0;
                spawned_actor->f0C = 0x10;
                spawned_actor->f0D = 0;
                spawned_actor->f0E = 0;
                spawned_actor->f0F = 0;
                link_id = path->f5A;
                if (link_id != 0xFF) {
                    anchor = func_80036294(link_id);
                    spawned_actor->f56 = (*(u16 *)(anchor + 0x56) + 0x800) & 0xFFF; /* PS1-layout: near-object entry */
                    spawned_actor->pos.x = *(u16 *)(anchor + 0x1B8); /* PS1-layout: near-object entry */
                    spawned_actor->pos.y = *(u16 *)(anchor + 0x1BA) + 0x100; /* PS1-layout: near-object entry */
                    spawned_actor->pos.z = *(u16 *)(anchor + 0x1BC); /* PS1-layout: near-object entry */
                } else {
                    spawned_actor->f56 = (*(u16 *)&record->f56 + 0x800) & 0xFFF;
                    spawned_actor->pos.x = *(u16 *)((u8 *)record + 0x1E0); /* PS1-layout */
                    spawned_actor->pos.y = *(u16 *)((u8 *)record + 0x1E2) + 0x100; /* PS1-layout */
                    spawned_actor->pos.z = *(u16 *)((u8 *)record + 0x1E4); /* PS1-layout */
                }
            }
            spawned_actor->f1C = (u32)(s32)spawned_actor->pos.x << 16;
            spawned_actor->f20 = (u32)(s32)spawned_actor->pos.y << 16;
            spawned_actor->f24 = (u32)(s32)spawned_actor->pos.z << 16;
        }
    }
spawn_done:
    path->f430 = 0;
}
/* Waits for the halfword at +0x430 to count up to 0x3C. Then, if the byte at +0x43A is 0xFF, sets fAC to 7, calls func_800322A8(rec, 7, 0)
 * and sets bit 1 of f0C; otherwise, if that byte equals f0E or f0D, looks that record up (func_80036294) and clears bit 4 and sets bits 1
 * and 5 of its byte +0xE. Then it clears the counter and adds 1 to the state (+0xA). */
/* FAKEMATCH(D7, edited body): early subrecord pointer used once for the shared timer reset, reachable via either call or with no call (ruling 2026-11-02; R2 scope 2026-11-11). */
void Stg_link_wait_step(StgRec *rec) {
    u8 *rec_b = (u8 *)rec;
    s16 timer; /* Widening the signed timer changes 13 assembly lines and shrinks the function from 216 to 212 B. */
    u8 *target_obj;
    s32 target;
    St1dFx3E0 *sub_rec = &rec->st1dFx;

    timer = rec->st1dFx.f430;
    if (timer >= 0x3C) {
        target = rec->st1dFx.f5A;
        if (target == 0xFF) {
            rec->anim_id = 7;
            func_800322A8(rec_b, 7, 0);
            rec->f0C |= 2;
        } else if ((s8)rec->f0E == target || rec->f0D == target) {
            target_obj = func_80036294(target);
            target_obj[0xE] = (target_obj[0xE] & 0xEF) | 0x22; /* PS1-layout: +0xE of the u8 * that func_80036294 returns: no record type */
        }
        sub_rec->f430 = 0;
        rec->state++;
        return;
    }
    rec->st1dFx.f430 = timer + 1;
}

/* Step handler of a stage object that is linked to one other object by a byte at record +0x43A (0xFF: no link). Without a
 * link: when bit 8 of fA6 is set it plays sound 0x1C5 (func_8001A050) at the object's position and, once fA7 is -1, clears the
 * byte at +0x0A and the halfword at +0x42E, sets fAC to 1, clears bit 0 of f0C and calls func_800322A8(rec, 1, 0). With a link
 * that is the object's own f0D/f0E (as a signed byte) it does the same for the linked object: plays the sound at that
 * object's position, and when its byte +0xA7 is -1 clears its bit 0x20 of +0xE and then does the unlinking above, clearing
 * bit 4 of the partner's +0xE where f0E is the link. A link that is neither (a stale one) clears bit 4 of +0xE of the object f0D names (when f0D > 0), the byte +0x0A and the
 * halfword at +0x42E and sets bit 0x40 of f0C and clears bit 0. What the link and the +0xA7 byte mean has not been read, so the
 * function keeps its func_ name. */
/* Wait for the record or its linked actor to reach the release state.
 * Clear the link state and update the affected actor flags, including stale links. */
void Stg_path_step_clear_link(StgRec *record) {
    u8 *bytes = (u8 *)record;
    u8 *linked_actor; /* the object the link byte names */

    /* PS1-layout: record +0x43A (pad3B4), +0x0A byte, +0x42E halfword: unnamed */
    if (bytes[0x43A] == 0xFF) {
        if (record->fA6 & 8) {
            func_8001A050(0x1C5, &record->pos);
        }
        if (record->fA7 == -1) {
            bytes[0xA] = 0; /* PS1-layout */
            *(s16 *)&bytes[0x42E] = 0; /* PS1-layout */
            record->anim_id = 1;
            record->f0C = record->f0C & 0xFE;
            func_800322A8(bytes, 1, 0);
        }
    } else if (((s8)record->f0E == bytes[0x43A]) || (record->f0D == bytes[0x43A])) { /* PS1-layout */
        linked_actor = func_80036294(bytes[0x43A]); /* PS1-layout */
        if (linked_actor[0xA6] & 8) { /* PS1-layout: func_80036294 returns a u8 *: no record type */
            func_8001A050(0x1C5, (StgPos *)(linked_actor + 0x14)); /* PS1-layout */
        }
        if ((s8)linked_actor[0xA7] == -1) { /* PS1-layout */
            linked_actor[0xE] = linked_actor[0xE] & 0xDF; /* PS1-layout */
            bytes[0xA] = 0; /* PS1-layout */
            *(s16 *)&bytes[0x42E] = 0; /* PS1-layout */
            record->anim_id = 1;
            record->f0C = record->f0C & 0xFE;
            func_800322A8(bytes, 1, 0);
            if ((s8)record->f0E == bytes[0x43A]) { /* PS1-layout */
                linked_actor = func_80036294(record->f0D);
                linked_actor[0xE] = linked_actor[0xE] & 0xFB; /* PS1-layout */
            }
        }
    } else {
        if (record->f0D > 0) {
            linked_actor = func_80036294(record->f0D);
            linked_actor[0xE] = linked_actor[0xE] & 0xFB; /* PS1-layout */
        }
        bytes[0xA] = 0; /* PS1-layout */
        *(s16 *)&bytes[0x42E] = 0; /* PS1-layout */
        record->f0C = ((u8)record->f0C & 0xFE) | 0x40;
    }
}

/* When byte +0x43A == 0xFF: fAC = 7, f0C |= 2, func_800322A8(h, 7, 0), f0B = 3. Otherwise: fAC
 * = 2, func_800322A8(h, 2, 0), and when (s8)f0E or (s8)(u8)f0D equals that byte, byte 0x0E of
 * func_80036294(byte) = 0x42. In both cases f0B = f0B + 1 last. */
void St1d_path_start_anim_by_link_byte(StgRec *h) {
    u8 *raw = (u8 *)h;
    u8 temp; /* kept u8: u32 or s32 gives 2 differing lines */

    if (raw[0x43A] == 0xFF) { /* PS1-layout: record +0x43A: the unnamed bytes at 0x43A (pad3B4) */
        h->anim_id = 7;
        h->f0C |= 2;
        func_800322A8(raw, 7, 0);
        h->f0B = 3;
    } else {
        h->anim_id = 2;
        func_800322A8(raw, 2, 0);
        temp = raw[0x43A]; /* PS1-layout: record +0x43A: the unnamed bytes at 0x43A (pad3B4) */
        if (((s8)h->f0E == temp) || ((s8)(u8)h->f0D == temp)) {
            func_80036294(temp)[0x0E] = 0x42;
        }
    }
    h->f0B = h->f0B + 1;
}

/* On the fA7 completion marker, checks a linked record and selects
 * animation 3, changes motion values and advances f0B. Sound 0x1C5 follows
 * mask 0x08 in each checked record; the actor identities are unknown. */
void St1d_path_wait_link_fa7_then_anim_3(StgRec *rec) {
    u8 *linked_record;
    s32 completion_marker;

    if (rec->fA6 & 8) {
        func_8001A050(0x1C5, &rec->pos);
    }
    completion_marker = rec->fA7;
    if (completion_marker == -1) {
        rec->f0C = rec->f0C & 0xFE;
        if ((s8)rec->f0E == rec->st1dFx.f5A || rec->f0D == rec->st1dFx.f5A) {
            linked_record = func_80036294(rec->st1dFx.f5A);
            if (linked_record[0xA6] & 8) { /* PS1-layout */
                func_8001A050(0x1C5, (StgPos *)(linked_record + 0x14)); /* PS1-layout */
            }
            if ((s8)linked_record[0xA7] == completion_marker) { /* PS1-layout */
                rec->anim_id = 3;
                func_800322A8((u8 *)rec, 3, 0);
                rec->st1dFx.f430 = 0;
                /* The unsigned halfword loads (lhu) match. Removing either cast gives
                 * one differing instruction in the 400-byte function. */
                rec->vel_x = (u16)rec->vel_x * 2;
                rec->st1dFx.f426 = (u16)rec->st1dFx.f426 * 2;
                linked_record[0xE] = linked_record[0xE] & 0xBF; /* PS1-layout */
                rec->f0B++;
                rec->f0C |= 0x80;
                if ((s8)rec->f0E == rec->st1dFx.f5A) {
                    linked_record = func_80036294(rec->f0D);
                    linked_record[0xE] = linked_record[0xE] & 0xFB; /* PS1-layout */
                }
            }
        } else {
            rec->anim_id = 3;
            func_800322A8((u8 *)rec, 3, 0);
            rec->st1dFx.f430 = 0;
            /* The unsigned halfword loads (lhu) match. Removing either cast gives
             * one differing instruction in the 400-byte function. */
            rec->vel_x = (u16)rec->vel_x * 2;
            rec->st1dFx.f426 = (u16)rec->st1dFx.f426 * 2;
            rec->f0B++;
            rec->f0C |= 0x80;
        }
    }
}

/* PS1-layout: the halfword at +0x430 counts frames up to 0x5A, then the byte at +0xAC is set to 4; before that the handler at
 * Subcity_path_motion_handlers[byte +9] runs on the record. */
void St1d_path_step_90_frames_then_anim_4(StgRec *h) {
    if (h->st1dFx.f430 >= 0x5A) {
        h->anim_id = 4;
        func_800322A8((u8 *)h, 4, 0);
        h->f0B = h->f0B + 1;
        return;
    }
    PS1_FN(StgFn, Subcity_path_motion_handlers[h->f09])((StgRec *)(u8 *)h);
    h->st1dFx.f430 = h->st1dFx.f430 + 1;
}

/* Only when the signed byte at +0xA7 == -1: fAC = 1, func_800322A8(h, 1, 0), f44 = 0xC, state
 * = 0, f0B = 0, byte +0x43B = 0, halfword +0x42E = 0, f0C &= 0x3F, and the signed halfword at
 * +0x426 is halved (rounded toward zero). */
void St1d_path_wait_fa7_then_reset(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    u32 stored_value;
    u32 shifted_halfword;

    /* PS1-layout: bytes at +0x0A, +0x0B, +0x0C, +0xAC, +0x42E, +0x43B and +0xA7 (signed), a halfword at +0x44 and +0x426 (halved, rounded toward zero) */
    if ((s8)record_bytes[0xA7] == -1) {
        h->anim_id = 1;
        func_800322A8(record_bytes, 1, 0);
        h->vel_x = 0xC;
        stored_value = (u16)h->st1dFx.f426; /* The unsigned halfword load matches; a signed load differs by 1 instruction. */
        h->state = 0;
        h->f0B = 0;
        record_bytes[0x43B] = 0; /* PS1-layout: record +0x43B: the unnamed bytes at 0x43B (pad3B4) */
        *(s16 *)&record_bytes[0x42E] = 0; /* PS1-layout: record +0x42E: the unnamed bytes at 0x42E (pad3B4) */
        shifted_halfword = (u32)stored_value << 0x10;
        h->f0C &= 0x3F;
        h->st1dFx.f426 = (((s32)shifted_halfword >> 0x10) + (s32)(shifted_halfword >> 0x1F)) >> 1;
    }
}

/* When fA7 == -1: fAC = 2, func_800322A8(rec, 2, 0), f0B = 1. */
void St1d_path_wait_fa7_then_anim_2(StgRec *rec) {
    if (rec->fA7 == -1) {
        rec->anim_id = 2;
        func_800322A8((u8 *)rec, 2, 0);
        rec->f0B = 1;
    }
}

/* PS1-layout: the group at 0x3E0 as St1d_step_burst_then_fade uses it: the start position of the effect at +0x38, the frame counter at +0x4C and the flag byte at +0x52. */
typedef struct {
    u8 pad00[0x38];
    StgPos f38;     /* 0x38 */
    u8 pad40[0xC];
    s16 f4C;        /* 0x4C */
    u8 pad4E[0x4];
    u8 f52;         /* 0x52 */
    u8 pad53;
} St1dFxGrp;
PS1_LAYOUT(St1dFxGrp, 0x54);

void Hud_row_remove_object(void *);
extern s16 Fade_timer;

/* PS1-layout: 10-byte rows of Subcity_linked_actor_effect_point_offsets (8 of them, picked by the low three bits of the flag at +0x432): a vector index, a byte and the 8-byte position the effect starts at. */
typedef struct {
    u8 idx;     /* 0x00 */
    u8 pad1;
    StgPos pos; /* 0x02 */
} St1dFxRow;
PS1_LAYOUT(St1dFxRow, 0x0A);
extern St1dFxRow Subcity_linked_actor_effect_point_offsets[8];

/* State 0 counts the +0x42C timer down and every 4th frame spawns fx kind 5 at point f180[Subcity_linked_actor_effect_point_offsets[+0x432 & 7].idx] plus the row
 * offset. Then Hud_row_remove_object, a screen-fade request Fade_start_task(0xE), a wait for the fade timer Fade_timer and mask 0x02 of f00
 * cleared, fade request 6, a second wait and f08 = 2. Entry 2 of Subcity_damage_phase_handlers. */
#ifdef NON_MATCHING
void St1d_step_burst_then_fade(StgRec *rec) {
    St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
    u32 row_index;
    s32 point_index;
    StgFx *fx;
    SVECTOR *point;

    switch (rec->state) {
    case 0:
        if (sub->f4C != 0) {
            if ((sub->f4C & 3) == 0) {
                row_index = sub->f52 & 7;
                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 0x40;
                    fx->f0D = sub->f52 & 3;
                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
                    fx->f38.x = point->vx + sub->f38.x;
                    fx->f38.y = point->vy + sub->f38.y;
                    fx->f38.z = point->vz + sub->f38.z;
                }
            }
        } else {
            rec->state = rec->state + 1;
        }
        sub->f4C = (u16)sub->f4C - 1;
        break;
    case 1:
        Hud_row_remove_object(rec);
        Fade_start_task(0xE);
        rec->state = rec->state + 1;
        break;
    case 2:
        if (Fade_timer == 0) {
            rec->state = rec->state + 1;
            rec->f00 = rec->f00 & 0xFD;
        }
        break;
    case 3:
        Fade_start_task(6);
        rec->state = rec->state + 1;
        break;
    case 4:
        if (Fade_timer == 0) {
            rec->f08 = 2;
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", St1d_step_burst_then_fade);
#endif

/* PS1-layout: a table of 10-byte rows indexed by the byte at +0x438; the halfwords at +0x14, +0x18, +0x420 and +0x424 are set from
 * the rows, and the words at +0x1C and +0x20 from the halfwords at +0x14 and +0x16 (shifted up by 16). */
void Stg_path_load_row_and_target(u8 *rec) {
    *(u16 *)&rec[0x14] = *(u16 *)&Subcity_path_row_x[rec[0x438] * 10]; /* PS1-layout: rec is a u8 * parameter: the record is untyped here */
    *(u16 *)&rec[0x18] = *(u16 *)&Subcity_path_row_z[rec[0x438] * 10]; /* PS1-layout: rec is a u8 * parameter: the record is untyped here */
    *(u32 *)&rec[0x20] = (u32)*(s16 *)&rec[0x16] << 0x10; /* PS1-layout: rec is a u8 * parameter: the record is untyped here */
    *(u32 *)&rec[0x1C] = (u32)*(s16 *)&rec[0x14] << 0x10; /* PS1-layout: rec is a u8 * parameter: the record is untyped here */
    *(s16 *)&rec[0x420] = *(u16 *)&rec[0x14] + *(u16 *)&St1d_path_target_x_offsets[rec[0x438] * 10]; /* PS1-layout: rec is a u8 * parameter: the record is untyped here */
    *(s16 *)&rec[0x424] = *(u16 *)&rec[0x18] + *(u16 *)&St1d_path_target_z_offsets[rec[0x438] * 10]; /* PS1-layout: rec is a u8 * parameter: the record is untyped here */
}

/* PS1-layout: the halfword at +0x56 advances by +0x426 (masked to 12 bits); the halfwords at +0x14 and +0x18 are +0x420 and +0x424
 * moved by the sine and cosine of the angle at +0x428 scaled by +0x42A, and the words at +0x1C, +0x20 and +0x24 are the halfwords
 * at +0x14, +0x16 and +0x18 shifted up by 16. */
void St1d_path_step_arc(u8 *record_bytes) {
    StgRec *rec = (StgRec *)record_bytes;
    s32 x_product;
    s32 z_product;

    *(u16 *)&record_bytes[0x56] = (*(u16 *)&record_bytes[0x56] + rec->st1dFx.f426) & 0xFFF; /* PS1-layout: raw access through the byte parameter */
    x_product = *(s16 *)&record_bytes[0x42A] * rsin(rec->st1dFx.f428); /* PS1-layout: raw access through the byte parameter */
    *(s16 *)&record_bytes[0x14] = *(u16 *)&record_bytes[0x420] + (x_product >> 0xC); /* PS1-layout: raw access through the byte parameter */
    z_product = *(s16 *)&record_bytes[0x42A] * rcos(rec->st1dFx.f428); /* PS1-layout: raw access through the byte parameter */
    *(u32 *)&record_bytes[0x1C] = (u32)*(s16 *)&record_bytes[0x14] << 0x10; /* PS1-layout: raw access through the byte parameter */
    *(s16 *)&record_bytes[0x18] = *(u16 *)&record_bytes[0x424] + (z_product >> 0xC); /* PS1-layout: raw access through the byte parameter */
    *(u32 *)&record_bytes[0x20] = (u32)*(s16 *)&record_bytes[0x16] << 0x10; /* PS1-layout: raw access through the byte parameter */
    *(u32 *)&record_bytes[0x24] = (u32)*(s16 *)&record_bytes[0x18] << 0x10; /* PS1-layout: raw access through the byte parameter */
}

/* With k = byte +0x438: halfword +0x14 = halfword at Subcity_path_row_x + k * 10, halfword +0x18 =
 * halfword at Subcity_path_row_z + k * 10, word +0x1C = (s16)(+0x14) << 16, word +0x24 = (s16)(+0x18)
 * << 16. */
void Stg_path_load_row_position(u8 *rec) {
    *(u16 *)&rec[0x14] = *(u16 *)&Subcity_path_row_x[rec[0x438] * 10]; /* PS1-layout: rec is a u8 * parameter: the record is untyped here */
    *(u16 *)&rec[0x18] = *(u16 *)&Subcity_path_row_z[rec[0x438] * 10]; /* PS1-layout: rec is a u8 * parameter: the record is untyped here */
    *(u32 *)&rec[0x1C] = (u32)*(s16 *)&rec[0x14] << 0x10; /* PS1-layout: rec is a u8 * parameter: the record is untyped here */
    *(u32 *)&rec[0x24] = (u32)*(s16 *)&rec[0x18] << 0x10; /* PS1-layout: rec is a u8 * parameter: the record is untyped here */
}

/* The linked-object actor's per-frame entry (the one-word kind table st1d Subcity_pool_20_kind_02_subhandlers): saves the motion block, runs its mode
 * handler (St1d_obj_links_handlers[f08]: Stg_obj_init_links, Stg_obj_links_step_head_track, ...), steps or restarts its animation
 * (Actor_anim_step_pose / Actor_anim_select_no_yaw_pose) and draws it (Actor_pose_build_yaw). Then moves each of its two linked records to the point
 * Subcity_child_side_offsets[i] turned by its heading, and queues func_800341BC above f180[0] when f00 mask 0x02 and group flag 0x04 are set. */
void Stg_obj_links_update(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    St1dRec328 *sub;
    u8 *child;

    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    obj->f32A = rand();
    PS1_FN(StgFn, St1d_obj_links_handlers[obj->f08])(obj);
    sub = (St1dRec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    if (obj->prev_anim_id != *(u8 *)&obj->anim_id) {
        Actor_anim_select_no_yaw_pose((u8 *)obj, *(u8 *)&obj->anim_id, 0);
    } else {
        Actor_anim_step_pose(obj);
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x13A)) = sub->f3C;
    Actor_pose_build_yaw((u8 *)obj);
    if (obj->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
    }
    for (sub->f4C = 0; sub->f4C < 2; sub->f4C++) { /* the index lives in the record, as the asm tests memory each time */
        Subcity_child_step_saved_position = ((StgMove *)obj)->pos;
        Subcity_child_step_saved_fixed_position = ((StgMove *)obj)->fix;
        obj->f64 = obj->f56;
        ((StgMove *)obj)->pos = *(StgPos *)&obj->f180[2];
        ((StgMove *)obj)->fix.x = (u32)(s32)((StgMove *)obj)->pos.x << 16;
        ((StgMove *)obj)->fix.y = (u32)(s32)((StgMove *)obj)->pos.y << 16;
        ((StgMove *)obj)->fix.z = (u32)(s32)((StgMove *)obj)->pos.z << 16;
        obj->f56 = (sub->f3C + obj->f56) & 0xFFF;
        func_8002FEA4((u8 *)obj, 0, -0x200, Subcity_child_side_offsets[sub->f4C]);
        /* the child is looked up again for each store: one shared pointer compiles to a different, shorter sequence */
        child = PS1_P(u8, sub->f44[sub->f4C]);
        *(u16 *)(child + 0x1C) = ((StgMove *)obj)->pos.x; /* PS1-layout */
        child = PS1_P(u8, sub->f44[sub->f4C]);
        *(u16 *)(child + 0x1E) = ((StgMove *)obj)->pos.y; /* PS1-layout */
        child = PS1_P(u8, sub->f44[sub->f4C]);
        *(u16 *)(child + 0x20) = ((StgMove *)obj)->pos.z; /* PS1-layout */
        ((StgMove *)obj)->pos = Subcity_child_step_saved_position;
        ((StgMove *)obj)->fix = Subcity_child_step_saved_fixed_position;
        obj->f56 = obj->f64;
    }
    if ((obj->f00 & 2) && (sub->flags & 4)) {
        sub->pos = *(StgPos *)&obj->f180[0];
        sub->pos.y += 0x1E;
        func_800341BC((u8 *)&sub->pos, 0x50, 0, 0x8000, obj->f01, (u8 *)sub + 0x14 /* PS1-layout */, sub->f08 | 0x4880000, 0x800000, 0);
    }
    sub->f14 = 0;
}

/* The two record addresses at 0x368 of this object's record (PS1-layout: the bytes of StgRec's f368..f36E; the third address is f370). */
typedef struct {
    u32 link_a; /* 0x368 */
    u32 link_b; /* 0x36C */
} St1dLinks;
PS1_LAYOUT(St1dLinks, 8);

/* First-mode handler of a stage record: func_8002F9C4, the scale, colour and group constants, Chase_init on +0x34C with byte 0xF of
 * its kind row (D_80098844[f02]), and three records found by func_80036294 (by f0D, then by the first one's bytes +0xD and +0xE) stored
 * at +0x368, +0x36C and f370. f6E/fB0/fB2 = the row's byte 8 * 0x10, f78 = St1d_linked_object_ground_probe_vector, mode 1, animation 0. The records are not known. */
void Stg_obj_init_links(StgRec *obj) {
    s32 scale;
    u8 *link_a;
    St1dLinks *links = (St1dLinks *)((u8 *)obj + 0x368); /* PS1-layout */

    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0); /* f15E is set again below */
    obj->f328 = 0x26;
    STG_SET_HALF_PAIR(obj->f32C, obj->f32E, 0, 0);
    STG_SET_HALF_PAIR(obj->f330, obj->f332, 0, 0);
    obj->f33C = 0;
    obj->f340 = 0;
    Chase_init((u8 *)obj + 0x34C, PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[0xF], -0x60); /* PS1-layout: a byte of an entry of the D_80098844 table: no record type */
    obj->f35C = 0;
    obj->f35E = 0;
    obj->f364 = 0;
    obj->f360 = 4;
    link_a = func_80036294(obj->f0D);
    links->link_a = PS1_A(link_a);
    links->link_b = PS1_A(func_80036294((s8)link_a[0xD])); /* PS1-layout */
    obj->f370 = PS1_A(func_80036294((s8)PS1_P(u8, links->link_a)[0xE])); /* PS1-layout */
    scale = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[8] * 0x10;
    obj->f78 = PS1_A(St1d_linked_object_ground_probe_vector);
    obj->f10 = 0;
    obj->f08 = 1;
    obj->f09 = 0;
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    obj->f6E = scale;
    obj->fB0 = scale;
    obj->fB2 = scale;
    func_800322A8((u8 *)obj, 0, 0);
    obj->f15E = 0x4210;
}
