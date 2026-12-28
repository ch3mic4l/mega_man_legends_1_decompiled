#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "movecheck.h"
#include "ovl/stganim.h"
#include "ovl/st1a_decls.h"
#include "ovl/stgsparkline.h"

u32 *Effect_take_sprite_primitive(void);

/* Switch on f09 (pl is the player record Player_work). Case 0: when Sce_flag_test(0x57) == 0:
 * f09++; otherwise f09 = 0xFF. Case 1: when the word D_800C1C84[0] has mask 0x20: clear it, f09++.
 * Case 2: when Actor_end_check(pl) != 0: pl->kind = 3, pl->f09 = 0, f09++. Case 3: pl->f09++, f09++.
 * Case 4: D_800C0F96[0] = 0, pl->fBD |= 0x20, f09++. Case 5: when (s8)f0E == 0x20:
 * Sound_queue_command(0x105, 0, 0); then f0E -= 1 (stored as s8) and, when it is 0: Sound_queue_command(0x185,
 * 0, 0), Stage_idx_swap_node(Map_cell_tile(St1a_intro_swap_tile_points), 0x10060400), the same with St1a_intro_swap_tile_points + 8 and
 * 0x10060500, f0F = 0, and f09 = 6 when the s16 pl->rot.y < 0x800, 8 when it is 0x800, else 7.
 * Case 6: with ang = (u16)pl->rot.y: when (ang & 0xFFF) >= 0x801: D_800C0F96[0] = 0, pl->fBD |=
 * 0x10, pl->savedPos = pl->pos, pl->savedFix = pl->fix, pl->savedRot = (0, 0x800, 0) for x, y, z,
 * f09 = 8; otherwise D_800C0F96[0] = pl->btn_turn_right. Case 7: the same as case 6 but the test is (ang &
 * 0xFFF) < 0x800, and the otherwise arm uses pl->btn_turn_left. Case 8: Sound_request_mix_fade(0x10), f09++, then
 * falls into case 9: D_800C0F96[0] = pl->btn_forward; when the s16 pl->pos.z >= 0x301: D_800C0F96[0] = 0,
 * f09++. Case 10: D_800C0F96[0] = 0; f0F++; when (s8)f0F == 0xF: f0E = 0x20,
 * Stage_idx_swap_node(Map_cell_tile(St1a_intro_swap_tile_points), 0x60400), the same with St1a_intro_swap_tile_points + 8 and 0x60500,
 * f09++. Case 11: when D_80098788 == 0: Sce_flag_set(0x57), f09 = 0xFF. */
/* Wait for the first Main Gate entry and take control of the player.
 * Open the gate, turn the player and walk them through before closing it.
 * Set the story flag after the entrance sequence finishes. */
void Stg_step_maingate_intro(StgFx *entry_effect) {
    StgRec *scene = (StgRec *)entry_effect;
    PL_WORK *player = (PL_WORK *)Player_work;
    s8 countdown;  /* narrow: the zero test then compiles to sll 24, not andi 0xFF as the plain scene->f0E form does */
    s32 yaw; /* signed int: a (u16 & 0xFFF) compare would be unsigned (sltiu), the original is signed (slti) */

    switch (scene->f09) {
    case 0:
        if (Sce_flag_test(0x57U) == 0) {
            scene->f09 = scene->f09 + 1;
            return;
        }
        scene->f09 = 0xFF;
        return;
    case 1:
        if (D_800C1C84[0] & 0x20) {
            D_800C1C84[0] &= ~0x20;
            scene->f09 = scene->f09 + 1;
            return;
        }
        return;
    case 2:
        if (Actor_end_check((u8 *)player) != 0) {
            player->kind = 3;
            player->f09 = 0;
            scene->f09 = scene->f09 + 1;
            return;
        }
        return;
    case 3:
        player->f09 = player->f09 + 1;
        scene->f09 = scene->f09 + 1;
        return;
    case 4:
        D_800C0F96[0] = 0;
        player->fBD |= 0x20;
        scene->f09 = scene->f09 + 1;
        return;
    case 5:
        if (*(s8 *)&scene->f0E == 0x20) {
            Sound_queue_command(0x105, 0, 0);
        }
        countdown = scene->f0E - 1;
        scene->f0E = countdown;
        if (countdown == 0) {
            Sound_queue_command(0x185, 0, 0);
            Stage_idx_swap_node(Map_cell_tile((s16 *)St1a_intro_swap_tile_points), 0x10060400);
            Stage_idx_swap_node(Map_cell_tile((s16 *)(St1a_intro_swap_tile_points + 8)), 0x10060500);
            scene->f0F = 0;
            /* `player->rot.y` is read 4 times: cached in a local it gives 97 differing lines (960 -> 952 B) (formlint) */
            if (player->rot.y < 0x800) {
                scene->f09 = 6;
            } else if (player->rot.y < 0x801) {
                scene->f09 = 8;
            } else {
                scene->f09 = 7;
            }
            return;
        }
        return;
    case 6:
        /* (u16) kept: without it 1 differing line (formlint) */
        yaw = (u16)player->rot.y;
        if ((yaw & 0xFFF) >= 0x801) {
            D_800C0F96[0] = 0;
            player->fBD |= 0x10;
            /* `player->pos` is read 2 times: cached in a local it gives 62 differing lines (960 -> 988 B) (formlint) */
            player->savedPos = player->pos;
            /* `player->fix` is read 2 times: cached in a local it gives 62 differing lines (960 -> 988 B) (formlint) */
            player->savedFix = player->fix;
            player->savedRot.y = 0x800;
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            scene->f09 = 8;
            return;
        }
        D_800C0F96[0] = player->btn_turn_right;
        return;
    case 7:
        /* (u16) kept: without it 1 differing line (formlint) */
        yaw = (u16)player->rot.y;
        if ((yaw & 0xFFF) < 0x800) {
            D_800C0F96[0] = 0;
            player->fBD |= 0x10;
            player->savedPos = player->pos;
            player->savedFix = player->fix;
            player->savedRot.y = 0x800;
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            scene->f09 = 8;
            return;
        }
        D_800C0F96[0] = player->btn_turn_left;
        return;
    case 8:
        Sound_request_mix_fade(0x10);
        scene->f09 = scene->f09 + 1;
        /* fallthrough */
    case 9:
        D_800C0F96[0] = player->btn_forward;
        if (player->pos.z >= 0x301) {
            D_800C0F96[0] = 0;
            scene->f09 = scene->f09 + 1;
        }
        return;
    case 10:
        D_800C0F96[0] = 0;
        /* `scene->f0F` is read 2 times: cached in a local it gives 20 differing lines (960 -> 964 B) (formlint) */
        scene->f0F = scene->f0F + 1;
        if ((s8)scene->f0F == 0xF) {
            scene->f0E = 0x20;
            Stage_idx_swap_node(Map_cell_tile((s16 *)St1a_intro_swap_tile_points), 0x60400);
            Stage_idx_swap_node(Map_cell_tile((s16 *)(St1a_intro_swap_tile_points + 8)), 0x60500);
            scene->f09 = scene->f09 + 1;
            return;
        }
        return;
    case 11:
        if (D_80098788 == 0) {
            Sce_flag_set(0x57U);
            scene->f09 = 0xFF;
            return;
        }
        return;
    default:
        return;
    }
}

/* The kind-0x37 record's word past the common fields (PS1-layout, the 0x50-byte class E0 slot; over StgRec's f44/f46):
 * the address of its partner record (the spawners link the pair both ways). The turn angle word at 0x48 stays a raw view. */
typedef struct {
    u8 pad0[0x44];
    u32 link;      /* 0x44, address of the partner record */
    u8 pad48[8];
} St1aKind37Rec;
PS1_LAYOUT(St1aKind37Rec, 0x50);

/* Copies f08 and f0E from the record whose address is the word at +0x44; then when f0E == 0, f00
 * &= 0xFD, otherwise f00 |= 2. */
void MainGate_step_kind_37_variant_1_follow_link(StgFx *h) {
    StgRec *rec = (StgRec *)h;
    u32 f0E_val;
    u32 f00_val;

    rec->f08 = PS1_P(StgRec, ((St1aKind37Rec *)h)->link)->f08;
    f0E_val = PS1_P(StgRec, ((St1aKind37Rec *)h)->link)->f0E;
    rec->f0E = f0E_val;
    if (f0E_val == 0) {
        f00_val = rec->f00 & 0xFD; /* kept as written (formlint: reread `rec->f00` x2 cached in a new local of the field's own type gives 8 differing lines, size 68 -> 56 B) */
    } else {
        f00_val = rec->f00 | 2;
    }
    rec->f00 = f00_val;
}

/* The word at +0x48 = (the word at +0x48 + 8) & 0xFFF. */
void MainGate_step_kind_37_variant_2_advance_angle(StgFx *h) {
    StgRec *record = (StgRec *)h;
    *(u32 *)((u8 *)record + 0x48) = (*(u32 *)((u8 *)record + 0x48) + 8) & 0xFFF; /* PS1-layout: a word over f48 and pad4A */
}

/* The word at +0x48 = the word at +0x48 of the record whose address is the word at +0x44. */
void MainGate_step_kind_37_variant_3_copy_link_angle(StgFx *h) {
    StgRec *record = (StgRec *)h;
    StgRec *p = PS1_P(StgRec, ((St1aKind37Rec *)h)->link);
    *(u32 *)((u8 *)record + 0x48) = *(u32 *)((u8 *)p + 0x48); /* PS1-layout: a word over f48 and the 2 bytes of pad4A after it */
}

/* The kind 37 variant table selects this empty callback.
 * St1a_kind_37_step_subtypes word 4, St1a_kind_37_step_subtypes word 5. */
void MainGate_step_kind_37_variant_4_5_idle(StgFx *unused) {}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1a_defer_classE0_free_7F1C(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

/* Sets the matrix at +0x18 to the identity (words 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0 at
 * +0x18..+0x34). When f03 is 2 or 3: ScaleMatrix with (0x600, 0x600, 0x600), then RotMatrixY(the
 * word at +0x48, m). Otherwise: ScaleMatrix with x = (s8)f0E << 7, y = z = 0x1000, then
 * RotMatrixY(0x800 when f0D != 0 else 0, m). */
void MainGate_set_effect_variant_matrix(void *record) {
    VECTOR sc;
    MATRIX *m1;
    MATRIX *m2;

    /* PS1-layout: the MATRIX at 0x18 of the record, set to a word-wise identity. The two arms each hold their own matrix pointer and their own
     * RotMatrixY call (one shared call or one pointer local compiles to other registers). */
    *(u32 *)((u8 *)record + 0x18) = 0x1000; /* PS1-layout */
    ((StgRec *)record)->f1C = 0;
    ((StgRec *)record)->f20 = 0x1000;
    ((StgRec *)record)->f24 = 0;
    ((StgRec *)record)->f28 = 0x1000;
    ((StgRec *)record)->f2C = 0;
    ((StgRec *)record)->f30 = 0;
    ((StgRec *)record)->f34 = 0;
    if ((u32)(((StgRec *)record)->f03 - 2) < 2U) {
        m1 = (MATRIX *)((u8 *)record + 0x18); /* PS1-layout */
        /* Matching form: the scale vector is stored z, y, x (x, y, z order swaps two stack-store offsets). */
        sc.vz = 0x600;
        sc.vy = 0x600;
        sc.vx = 0x600;
        sc.pad = 0;
        ScaleMatrix(m1, &sc);
        RotMatrixY(*(s32 *)((u8 *)record + 0x48) /* PS1-layout */, m1);
    } else {
        m2 = (MATRIX *)((u8 *)record + 0x18); /* PS1-layout */
        sc.vx = (u32)(s32)(s8)((StgRec *)record)->f0E << 7;
        sc.vy = 0x1000;
        sc.vz = 0x1000;
        sc.pad = 0;
        ScaleMatrix(m2, &sc);
        RotMatrixY((u32)(((StgRec *)record)->f0D != 0) << 0xB, m2);
    }
}

/* The common part of the kind-0x37 inits 0, 1, 4 and 5 (St1a_kind_37_init_subtypes; 2 and 3 set up inline): f00 |= 6, registers
 * the record in the stage bank (Table_lookup_entry_stage), colour f40 = 0x808080, f0E = 0x20, then f08 = 1 with f09, state and
 * f0B cleared. Same family as MainGate_init_kind_36_common. */
void MainGate_init_kind_37_common(StgRec *record) {
    record->f00 |= 6;
    Table_lookup_entry_stage((u8 *)record, NULL);
    record->f40 = 0x808080;
    record->f0E = 0x20;
    record->f08 = 1;
    record->f09 = 0;
    record->state = 0;
    record->f0B = 0;
}

/* fx = Pool_take_classE0_object(); when it is non-NULL: flag = 1, kind = 0x37, f03 = 1, f38 = (f38.x + 0x400
 * as s16, f38.y, f38.z) of rec; the word at +0x44 of the new record = the address of rec, and the
 * word at +0x44 of rec = the address of the new record. */
void MainGate_spawn_kind_37_variant_1_partner(StgRec *rec) {
    StgRec *new_rec;
    u32 z;

    new_rec = (StgRec *)Pool_take_classE0_object();
    if (new_rec != NULL) {
        ((ObjHdr *)new_rec)->flag = 1;
        ((ObjHdr *)new_rec)->kind = 0x37;
        new_rec->f03 = 1;
        new_rec->f38.x = (u16)rec->f38.x + 0x400;
        new_rec->f38.y = rec->f38.y;
        z = (u16)rec->f38.z; /* NEEDED: cast (u16) removed: 1 differing line (formlint). */
        ((St1aKind37Rec *)new_rec)->link = PS1_A(rec);
        new_rec->f38.z = z;
        ((St1aKind37Rec *)rec)->link = PS1_A(new_rec);
    }
}

/* fx = Pool_take_classE0_object(); when it is non-NULL: flag = 1, kind = 0x37, f03 = 3, f38 = (f38.x, f38.y,
 * f38.z) of rec; the word at +0x44 of the new record = the address of rec, and the word at +0x44
 * of rec = the address of the new record. */
void MainGate_spawn_kind_37_variant_3_partner(StgRec *rec) {
    StgRec *new_rec;
    u32 z;

    new_rec = (StgRec *)Pool_take_classE0_object();
    if (new_rec != NULL) {
        ((ObjHdr *)new_rec)->flag = 1;
        ((ObjHdr *)new_rec)->kind = 0x37;
        new_rec->f03 = 3;
        new_rec->f38.x = rec->f38.x;
        new_rec->f38.y = rec->f38.y;
        z = (u16)rec->f38.z; /* NEEDED: cast (u16) removed: 1 differing line (formlint). */
        ((St1aKind37Rec *)new_rec)->link = PS1_A(rec);
        new_rec->f38.z = z;
        ((St1aKind37Rec *)rec)->link = PS1_A(new_rec);
    }
}

/* Switch on f08. Case 0: f00 |= 6; Table_lookup_entry_stage(rec, &f03); f40 = 0x808080; f08++; falls into
 * case 1. Case 1: RotMatrixYXZ with a zero SVECTOR into the matrix at +0x18, then ScaleMatrix with
 * (0x1000, 0x1000, 0x1000). Other values do nothing. */
void MainGate_init_effect_matrix(ObjHdr *h) {
    SVECTOR rotation;
    VECTOR scale;
    MATRIX *matrix;
    StgRec *record = (StgRec *)h;

    switch (record->f08) {
    case 0:
        record->f00 |= 6;
        Table_lookup_entry_stage((u8 *)record, (u8 *)record + 3); /* PS1-layout: the address of f03 passed to Table_lookup_entry_stage as a byte pointer */
        record->f40 = 0x808080;
        record->f08 = record->f08 + 1;
        /* fallthrough */
    case 1:
        matrix = (MATRIX *)((u8 *)record + 0x18) /* PS1-layout */;
        rotation.vx = 0;
        rotation.vy = 0;
        rotation.vz = 0;
        RotMatrixYXZ(&rotation, matrix);
        scale.vx = 0x1000;
        scale.vy = 0x1000;
        scale.vz = 0x1000;
        ScaleMatrix(matrix, &scale);
        return;
    }
}

/* Dispatch the kind 0x3B actor's phase and apply its signed vertical step.
 * Update the step every fourth tick while the cue is active, then rebuild
 * the actor matrix with the shared scale and fixed yaw. */
void MainGate_step_kind_3B_vertical_actor(ObjHdr *obj) {
    StgRec *rec = (StgRec *)obj;
    VECTOR scale;
    /* NEEDED (formlint): step keeps the s8 type of f0C; an s32 local changes 11 lines. */
    s8 step;

    scale = D_8010069C;
    PS1_FN(StgFn, St1a_kind_3B_vertical_actor_states[rec->f08])(rec);
    step = rec->f0C;
    if (step == -1) {
        if ((rec->f0E & 3) == 0) {
            rec->f0D = rec->f0D + step; /* NEEDED: f0D read again below; caching it changes 17 lines (280 -> 268 B), formlint */
        }
        rec->f0E = rec->f0E + 1;
    }
    /* PS1-layout: kind 0x3B transform at +0x18 in the class E0 slot. */
    ((St1aTransform *)((u8 *)rec + 0x18))->words[0] = 0x1000;
    ((St1aTransform *)((u8 *)rec + 0x18))->words[2] = 0x1000;
    ((St1aTransform *)((u8 *)rec + 0x18))->words[4] = 0x1000;
    ((St1aTransform *)((u8 *)rec + 0x18))->words[1] = 0;
    ((St1aTransform *)((u8 *)rec + 0x18))->words[3] = 0;
    ((St1aTransform *)((u8 *)rec + 0x18))->words[5] = 0;
    ((St1aTransform *)((u8 *)rec + 0x18))->words[6] = 0;
    ((St1aTransform *)((u8 *)rec + 0x18))->words[7] = 0;
    rec->f38.y = (u16)rec->f38.y + (s8)rec->f0D;
    ScaleMatrix(&((St1aTransform *)((u8 *)rec + 0x18))->matrix, &scale);
    RotMatrixY(0x800, &((St1aTransform *)((u8 *)rec + 0x18))->matrix);
}

/* Loads the stage-bank entry for kind 0x29 and leaves kind 0x3B.
 * Sets the first Y step to 4. */
void MainGate_init_kind_3B_vertical_actor(StgRec *actor) {
    actor->f02 = 0x29;
    actor->f00 |= 6;
    Table_lookup_entry_stage((u8 *)actor, &actor->f03);
    actor->f02 = 0x3B;
    actor->f40 = 0x808080;
    actor->f0C = 0;
    actor->f0D = 4;
    actor->f0E = 0;
    actor->f0F = 0;
    actor->f09 = 0;
    actor->state = 0;
    actor->f08++;
}

/* Calls St1a_kind_3B_vertical_phases[f09](rec, D_800C4C48). */
void MainGate_run_kind_3B_vertical_phase(StgRec *record) {
    PS1_FN(StgFn2, St1a_kind_3B_vertical_phases[record->f09])(record, (s32 *)D_800C4C48);
}

/* Runs the opening motion phase of kind 0x3B. Starts a negative step at
 * tick 0x66, then clears the motion and advances the phase at tick 0x76. */
void MainGate_step_kind_3B_initial_vertical_motion(StgRec *actor, s32 *scene) {
    s8 timer;

    timer = actor->f0F;
    if (timer == 0x66) {
        actor->f0E = 0;
        actor->f0C = -1;
    } else if (timer == 0x76) {
        actor->f0C = 0;
        actor->f0D = 0;
        actor->state = 0;
        actor->f09 = actor->f09 + 1;
    }
    actor->f0F = (u8) actor->f0F + 1;
}

/* Starts the vertical step on cue 0x0F frame 0x258.
 * Clears the step on frame 0x268. */
void MainGate_step_cue_0F_vertical_motion(StgRec *actor, s32 *scene) {
    s32 state = actor->state;

    if (state != 1) {
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        if ((((StgRec *)scene)->f09 == 0xF) && (((StgRec *)scene)->f10 == 0x258)) {
            actor->f0E = 0;
            actor->f0C = -1;
            actor->f0D = 0;
            actor->state++;
        }
    } else {
        if (((StgRec *)scene)->f10 == 0x268) {
            actor->f0C = 0;
            actor->state++;
        }
    }
}

/* Runs the state handler of a stage record: calls the function that the table St1a_sprite_fx_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_sprite_fx(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1a_sprite_fx_handlers[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/effects", D_8010069C);

/* kind |= 2, then switch on f3. Case 0: f14 = 0x3D48000E, f22 = 0x40, f23 = 0x20, f24 = 0x30, f08
 * = 1, f18 = 0x2E808080, f0B = 3. Case 1: f24 = 1, f14 = 0x3D48000E, f08 = 2, f09 = 1, f22 = 0x40,
 * f23 = 0x20, the halfword over f0A and f0B = 0; then on (s8)f0C: 0 gives f18 = 0x2E000080 and f26
 * = 8, 1 gives 0x2E008000 and 0x800, 2 gives 0x2E008080 and 0x808, other values leave f18 and f26
 * alone. Case 2: f14 = 0x3D48000E, f22 = 0x40, f18 = 0x2E000080, f23 = 0x20, f08 = 3, f26 = 0x10,
 * the halfword over f0A and f0B = 0, f24 = 0x28, f09 = f3. Case 3: f14 = 0x3D48002E, f22 = 0xE0,
 * f23 = 0x60, f08 = 4, f09 = 0xC, the halfword over f0A and f0B = 0, f18 = 0x2E808080, f26 = 0;
 * with the byte tables {0x20, 0x20, 0x08} and {0x08, 0x08, 0x02} indexed by the old (s8)f0C: f24 =
 * first table entry, f0C = second table entry; kind |= 0x20. Case 4: f14 = 0x3D08000E, f22 = 0xE0,
 * f23 = 0x20, f08 = 3, f18 = 0x2E000080, f09 = 0, the halfword over f0A and f0B = 0, f26 = 0, f24
 * = 0x28, kind |= 0x20.
 * Slot 0 of the sprite effect's state table (by f08) St1a_sprite_fx_handlers. */
void Stg_sprite_fx_init(StgRec *rec) {
    StgFx *h = (StgFx *)rec;
    s32 c;

    h->flag |= 2;
    switch (h->f3) { /* f3 is read again in case 2 (f09 = f3): one cached local changes 12 lines */
    case 0:
        h->f14 = 0x3D48000E;
        h->f22 = 0x40;
        h->f23 = 0x20;
        h->f24 = 0x30;
        h->f08 = 1;
        h->f18 = 0x2E808080;
        h->f0B = 3;
        return;
    case 1:
        /* Matching form: the sign-extended f0C is read into an s32 local first, then f24 and f14 are stored (the store order is kept for the
         * match; reading it in the switch or after f14 schedules the load elsewhere). */
        c = *(s8 *)&h->f0C;
        h->f24 = 1;
        h->f14 = 0x3D48000E;
        h->f08 = 2;
        h->f09 = 1;
        h->f22 = 0x40;
        h->f23 = 0x20;
        STG_SET_BYTE_PAIR(h->f0A, h->f0B, 0, 0);
        switch (c) {
        case 0:
            h->f18 = 0x2E000080;
            h->f26 = 8;
            return;
        case 1:
            h->f18 = 0x2E008000;
            h->f26 = 0x800;
            return;
        case 2:
            h->f18 = 0x2E008080;
            h->f26 = 0x808;
            return;
        }
        break;
    case 2:
        /* Matching form: f22 is stored between f14 and f18 (the store order is kept for the match). */
        h->f14 = 0x3D48000E;
        h->f22 = 0x40;
        h->f18 = 0x2E000080;
        h->f23 = 0x20;
        h->f08 = 3;
        h->f26 = 0x10;
        STG_SET_BYTE_PAIR(h->f0A, h->f0B, 0, 0);
        h->f24 = 0x28;
        h->f09 = h->f3;
        return;
    case 3:
        h->f14 = 0x3D48002E;
        h->f22 = 0xE0;
        h->f23 = 0x60;
        h->f08 = 4;
        h->f09 = 0xC;
        STG_SET_BYTE_PAIR(h->f0A, h->f0B, 0, 0);
        h->f18 = 0x2E808080;
        h->f26 = 0;
        {
            /* the two lookup tables are initialised from .rodata at this point of the case, after the stores above */
            u8 a[3] = {0x20, 0x20, 0x08};
            u8 b[3] = {0x08, 0x08, 0x02};

            h->f24 = a[*(s8 *)&h->f0C];
            h->f0C = b[*(s8 *)&h->f0C];
            h->flag |= 0x20;
        }
        return;
    case 4:
        h->f14 = 0x3D08000E;
        h->f22 = 0xE0;
        h->f23 = 0x20;
        h->f08 = 3;
        h->f18 = 0x2E000080;
        h->f09 = 0;
        STG_SET_BYTE_PAIR(h->f0A, h->f0B, 0, 0);
        h->f26 = 0;
        h->f24 = 0x28;
        h->flag |= 0x20;
        return;
    }
}

/* f0B--; when f0B == 0: Pool_release_small_effect(rec) and return. Otherwise: the word at +0x18 += 0xFFDFDFE0
 * and the halfword at +0x24 += 8.
 * Slot 1 of the sprite effect's state table (by f08) St1a_sprite_fx_handlers. */
void Stg_sprite_fx_fade_grow(StgRec *record) {
    record->f0B--;
    if (record->f0B == 0) {
        Pool_release_small_effect((u8 *)record);
        return;
    }
    ((StgFx *)record)->f18 += 0xFFDFDFE0;
    ((StgRecPosHalves *)record)->f24_lo += 8; /* PS1-layout */
}

/* Switch on f09. When 0: f09 = 1 and, on (s8)f0C, 0 gives f18 = 0x2E000080 and f26 = 8, 1 gives
 * 0x2E008000 and 0x800, 2 gives 0x2E008080 and 0x808; then continues below. When 1: continues
 * below. Other values return. Below: when the s16 f24 >= 0x20: f09 = 2, f24 = 0, return; otherwise
 * f24 += 6 and f18 += f26.
 * Slot 2 of the sprite effect's state table (by f08) St1a_sprite_fx_handlers. */
void Stg_sprite_fx_brighten(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    s16 ramp_progress; /* matching: ramp_progress stays an s16 (an s32 local removes the original extra move and the eight-byte frame, changes twelve listing lines and shrinks the function from 228 to 216 bytes) */
    s32 mode;

    mode = fx->f09; /* s32 local: the original compares signed (slti), a u8 field gives sltiu */
    if (mode != 1) {
        if (mode >= 2) {
            return;
        }
        if (mode != 0) {
            return;
        }
        fx->f09 = 1;
        switch (*(s8 *)&fx->f0C) {
        case 0:
            fx->f18 = 0x2E000080;
            fx->f26 = 8;
            break;
        case 1:
            fx->f18 = 0x2E008000;
            fx->f26 = 0x800;
            break;
        case 2:
            fx->f18 = 0x2E008080;
            fx->f26 = 0x808;
            break;
        }
    }
    ramp_progress = fx->f24;
    if (ramp_progress >= 0x20) {
        fx->f09 = 2;
        fx->f24 = 0;
        return;
    }
    fx->f24 = ramp_progress + 6;
    fx->f18 += fx->f26;
}

/* When the s16 f24 <= 0: Pool_release_small_effect(rec) and return. Otherwise f24 -= 8 and f18 -= f26.
 * Slot 3 of the sprite effect's state table (by f08) St1a_sprite_fx_handlers. */
void Stg_sprite_fx_fade_shrink(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        Pool_release_small_effect((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* When f09 == 0: Pool_release_small_effect(rec) and return. Otherwise: the word at +0x18 += 0xFFF5F5F6, the
 * halfword at +0x24 += f0C (a signed byte), f09--.
 * Slot 4 of the sprite effect's state table (by f08) St1a_sprite_fx_handlers. */
void Stg_sprite_fx_fade_spread(StgRec *record) {
    if (record->f09 == 0) {
        Pool_release_small_effect((u8 *)record);
        return;
    }
    ((StgFx *)record)->f18 += 0xFFF5F5F6;
    ((StgRecPosHalves *)record)->f24_lo += record->f0C; /* PS1-layout */
    record->f09--;
}

/* Calls St1a_wandering_spark_subtypes[f3](fx). */
void Stg_dispatch_subtype_g(ObjHdr *h) {
    PS1_FN(StgFxFn, St1a_wandering_spark_subtypes[((StgFx *)h)->f3])(((StgFx *)h));
}

/* Runs the state handler of a stage record: calls the function that the table St1a_wandering_spark_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_wandering_spark(StgFx *hdr) {
    PS1_FN(StgFn, St1a_wandering_spark_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* PS1-layout: the effect record (the StgFx slot, 0x48 bytes) as the spark initialiser fills it in. */
typedef struct {
    u8 kind;         /* 0x00 */
    u8 link_high_byte;          /* 0x01 */
    u8 pad2[6];
    u8 handler_index;          /* 0x08 */
    u8 f09;          /* 0x09 */
    u8 f0A;          /* 0x0A */
    u8 f0B;          /* 0x0B */
    u8 pad0C;
    s8 phase_seed;          /* 0x0D */
    u8 pad0E[6];
    u32 f14;         /* 0x14 */
    u32 f18;         /* 0x18 */
    u16 pos_x;         /* 0x1C */
    u16 pos_y;         /* 0x1E */
    u16 pos_z;         /* 0x20 */
    u8 f22;          /* 0x22 */
    u8 f23;          /* 0x23 */
    u16 radius;         /* 0x24 */
    u8 pad26[6];
    u16 bob_phase;         /* 0x2C */
    s16 life_timer;         /* 0x2E */
    u32 hit_word;         /* 0x30 */
    u32 owner_slots;         /* 0x34 */
    u16 f38;         /* 0x38 */
    u16 base_y;         /* 0x3A */
    u16 f3C;         /* 0x3C */
    u8 pad3E[2];
    u8 shade;          /* 0x40 */
    u8 frame_index;          /* 0x41 */
    s16 wander_phase;         /* 0x42 */
    u8 pad44[4];
} StgFxSparkInit;
PS1_LAYOUT(StgFxSparkInit, 0x48);
/* Effect handler: resets a freshly made spark record (state 1, shade 0x80, random f41 0..3 picking the f22/f23
 * pair from the St1a_spark_frame_first table, f24 = 0x20), copies f1C/f1E/f20 to f38/f3A/f3C, and starts the 0x20-frame
 * motion via Nearobj_append_single. Same asm as st13's Stg_fx_spark_init (tools/families.py). */
void Stg_fx_spark_init(StgRec *h) {
    StgFxSparkInit *fx = (StgFxSparkInit *)h;
    u32 shade;

    fx->handler_index = 1;
    fx->shade = 0x80;
    fx->life_timer = 0x24;
    fx->f09 = 0;
    fx->f0A = 0;
    fx->f0B = 0;
    fx->bob_phase = 0;
    fx->kind = fx->kind | 2;
    fx->wander_phase = fx->phase_seed;
    fx->frame_index = rand() & 3;
    fx->hit_word = 0;
    fx->owner_slots = 0;
    fx->f38 = fx->pos_x;
    fx->base_y = fx->pos_y;
    fx->f3C = fx->pos_z;
    shade = fx->shade;
    fx->f14 = 0x3D08002E;
    fx->f18 = 0x2E000000 | ((u32)shade << 16) | ((u32)shade << 8) | shade;
    /* f41 is read again for f23 (not cached in a local): caching it changes 8 lines and shrinks the function from 308 to 300 bytes */
    fx->f22 = St1a_spark_frame_first[fx->frame_index * 2];
    fx->f23 = St1a_spark_frame_second[fx->frame_index * 2];
    fx->radius = 0x20;
    Nearobj_append_single((u8 *)fx + 0x1C /* PS1-layout */, 0x20, 0, 0xA000, fx->link_high_byte, (u8 *)fx + 0x30 /* PS1-layout */, 0x68000010, 0, 0x80);
}

/* PS1-layout: the effect record (the StgFx slot, 0x48 bytes) as this handler sees the part before 0x28 and the flags. */
typedef struct {
    u8 pad0;
    u8 link_high_byte;          /* 0x01 */
    u8 pad2[6];
    u8 handler_index;          /* 0x08 */
    u8 pad9[0xF];
    u32 f18;         /* 0x18 */
    u16 pos_x;         /* 0x1C */
    u16 pos_y;         /* 0x1E */
    u16 pos_z;         /* 0x20 */
    u8 f22;          /* 0x22 */
    u8 f23;          /* 0x23 */
    u16 radius;         /* 0x24 */
    u8 pad26[8];
    s16 life_timer;         /* 0x2E */
    u32 hit_word;         /* 0x30 */
    u8 pad34[0xC];
    u8 shade;          /* 0x40 */
    u8 pad41[3];
} StgFxSpark;
PS1_LAYOUT(StgFxSpark, 0x44);
/* PS1-layout: the part of the same record from 0x28 (angle, timers, the animation block at +8, the height base +0x12, the colour and frame bytes). */
typedef struct {
    s32 base_heading;          /* 0x28 */
    u16 bob_phase;          /* 0x2C */
    s16 life_timer;          /* 0x2E */
    s32 hit_word;          /* 0x30 */
    u8 padC[6];
    u16 base_y;         /* 0x3A */
    u8 pad14[4];
    u8 shade;          /* 0x40 */
    u8 frame_index;          /* 0x41 */
    u16 wander_phase;         /* 0x42 */
} StgFxSparkTail;
PS1_LAYOUT(StgFxSparkTail, 0x1C);
/* The same function as st13's Stg_spark_wander_step (identical asm: tools/families.py). */
/* Updates the effect shade, texture frame and oscillating position while
 * collision and flag checks allow. Clamps height through Map_probe_floor,
 * calls Nearobj_append_single and advances f08 on expiry or collision. */
void Stg_spark_wander_step(StgRec *h) {
    StgFxSpark *effect_record = (StgFxSpark *)h;
    StgFxSparkTail *tail = (StgFxSparkTail *)((u8 *)effect_record + 0x28 /* PS1-layout */);
    StgPos ground_probe; /* Map_probe_floor copies all eight bytes of the position; w is never written (stack residue on the PS1) */
    s32 heading;
    s32 scale_input;
    s32 shade;
    s16 ground_height; /* kept s16: s32 changes 4 lines (628 -> 624 bytes) */

    if (Map_probe_move_blocked((u8 *)effect_record + 0x1C /* PS1-layout */, (u8 *)effect_record + 0x1C /* PS1-layout */, St1a_spark_ground_probe_vector, effect_record->link_high_byte) == 0 && !(effect_record->hit_word & 0x02000000)) {
        scale_input = effect_record->life_timer;
        if (scale_input >= 6) {
            effect_record->shade = 0x80;
        } else {
            effect_record->shade = scale_input * 0x10;
        }
        shade = tail->shade;
        effect_record->f18 = 0x2E000000 | ((u32)shade << 16) | ((u32)shade << 8) | shade;
        tail->frame_index = tail->frame_index + 1;
        if (tail->frame_index >= 7) {
            tail->frame_index = 0;
        }
        effect_record->f22 = St1a_spark_frame_first[tail->frame_index * 2];
        effect_record->f23 = St1a_spark_frame_second[tail->frame_index * 2];
        effect_record->radius = effect_record->radius + 2;
        tail->wander_phase = tail->wander_phase + 1;
        heading = (tail->base_heading + ((s32)((u32)rsin((u32)(tail->wander_phase & 0x3F) << 6) << 8) >> 12)) & 0xFFF;
        effect_record->pos_x = effect_record->pos_x + ((rsin(heading) * 0x28) >> 12);
        effect_record->pos_z = effect_record->pos_z + ((rcos(heading) * 0x28) >> 12);
        tail->bob_phase = (tail->bob_phase + 0x20) & 0xFFF;
        effect_record->pos_y = tail->base_y + ((rsin(tail->bob_phase) * 0x50) >> 12);
        ground_probe.x = effect_record->pos_x;
        ground_probe.y = effect_record->pos_y;
        ground_probe.z = effect_record->pos_z;
        PS1_RESIDUE(ground_probe.w);
        ground_probe.y = Map_probe_floor((u8 *)&ground_probe, St1a_spark_ground_probe_vector, 0, effect_record->link_high_byte);
        ground_height = ground_probe.y;
        if (ground_height < (s16)effect_record->pos_y) {
            effect_record->pos_y = ground_height;
        }
        Nearobj_append_single((u8 *)effect_record + 0x1C /* PS1-layout */, effect_record->radius, 0, 0xA000, effect_record->link_high_byte, (u8 *)tail + 8 /* PS1-layout */, 0x68000010, 0, 0x80);
        tail->hit_word = 0;
        /* NEEDED: caching `tail->f6` in a local gives 6 differing lines, size 628 -> 620 B (formlint). */
        tail->life_timer = tail->life_timer - 1;
        if (tail->life_timer == 0) { /* kept as a reread: a cached local changes 6 lines (628 -> 620 bytes) */
            effect_record->handler_index = effect_record->handler_index + 1;
        }
    } else {
        effect_record->handler_index = effect_record->handler_index + 1;
    }
}

/* obj = Nearobj_lookup_id((s8)f0C); obj->f0C is decremented; Pool_release_small_effect(rec). */
void Stg_spark_release_from_emitter(StgRec *rec) {
    StgRec *obj = (StgRec *)Nearobj_lookup_id(*(s8 *)&rec->f0C);
    obj->f0C = obj->f0C - 1;
    Pool_release_small_effect((u8 *)rec);
}

/* Runs the state handler of a stage record: calls the function that the table St1a_spark_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_sparks(ObjHdr *hdr) {
    PS1_FN(StgFn, St1a_spark_states[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* Slot 0 of the spark effect's state table (St1a_spark_states[0]; slot 1 Stg_fx_sparks_update): f08 = 1, clears f09, state,
 * f0B and f0D..f0F, then seeds the four 8-byte sparks at +0x28 from rand(): byte 0 0..0x1F, byte 1 0..0xF, byte 2
 * (the lifetime) 1..0x40, byte 3 the f03 row's byte + 0..0x1F, byte 4 the row's halfword 2 (its low byte), halfword 6
 * the row's halfword 4 + 0..0x3F; the rows: D_80138D08 (halfwords D_80138D0A, D_80138D0C). The same function as
 * the st0e and st14 copies (identical asm). */
void Stg_fx_sparks_init(StgRec *fx) {
    u8 i; /* asm: `andi s0,s2,0xff` narrows the counter (s2) that an addiu steps */
    Ent8 *sparks;

    sparks = (Ent8 *)((u8 *)fx + 0x28); /* PS1-layout */
    fx->f08 = 1;
    fx->f09 = 0;
    fx->state = 0;
    fx->f0B = 0;
    fx->f0D = 0;
    fx->f0E = 0;
    fx->f0F = 0;
    for (i = 0; i < 4; i++) {
        sparks[i].b0 = (rand() & 0x1F);
        sparks[i].b1 = (rand() & 0xF);
        sparks[i].b2 = ((rand() & 0x3F) + 1);
        sparks[i].b3 = (D_80138D08[fx->f03 << 3] + (rand() & 0x1F));
        sparks[i].b4 = *(u16 *)(D_80138D0A + (fx->f03 << 3));
        sparks[i].h6 = (*(u16 *)(D_80138D0C + (fx->f03 << 3)) + (rand() & 0x3F));
    }
}

void Stg_fx_spark_line(StgSparkPt end, StgSparkPt start, u8 bright);
#ifdef NON_MATCHING
/* Updates four sparks relative to their owner, emits their line packets,
 * and reseeds expired sparks from the stage configuration and RNG. */
void Stg_fx_sparks_update(StgRec *effect) {
    Ent8 *ents = (Ent8 *)((u8 *)effect + 0x28); /* PS1-layout */
    StgRec *owner = (StgRec *)Nearobj_lookup_id((s8)effect->f0C);
    u8 i;
    for (i = 0; i < 4; i++) {
        if (ents[i].b2 == 0) {
            s32 angle = (s16)((u32)ents[i].b1 << 8);
            s32 yaw = ents[i].b0 << 7;
            s32 radial, height, brightness;
            SVECTOR p0, p1;
            radial = (rsin(angle) * ents[i].h6) >> 12;
            height = (rcos(angle) * ents[i].h6) >> 12;
            p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
            p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
            p0.vy = owner->f38.y + height;
            radial = (rsin(angle) * (ents[i].h6 + ents[i].b3)) >> 12;
            height = (rcos(angle) * (ents[i].h6 + ents[i].b3)) >> 12;
            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
            p1.vy = owner->f38.y + height;
            brightness = ents[i].h6 >= 24 ? 16 : ents[i].h6 - 8;
            {
                /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
                 * callee reads only each low half (StgSparkPt, include/ovl/stgsparkline.h). */
                StgSparkPt end = {(u16)p0.vx | ((u32)(u16)p0.vy << 16), p0.vz, 0};
                StgSparkPt start = {(u16)p1.vx | ((u32)(u16)p1.vy << 16), p1.vz, 0};
                Stg_fx_spark_line(end, start, brightness);
            }
            if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && ents[i].b4 != 2)
                ents[i].b4--;
            ents[i].h6 -= ents[i].b4;
            if (ents[i].h6 < 8) {
                ents[i].b0 = rand() & 0x1f;
                ents[i].b1 = rand() & 0x0f;
                ents[i].b2 = (rand() & 0x3f) + 1;
                ents[i].b3 = *PS1_P(u8, PS1_A(D_80138D08) + (u32)effect->f03 * 8) + (rand() & 0x1f);
                ents[i].b4 = *PS1_P(u16, PS1_A(D_80138D0A) + (u32)effect->f03 * 8);
                ents[i].h6 = *PS1_P(u16, PS1_A(D_80138D0C) + (u32)effect->f03 * 8) + (rand() & 0x3f);
            }
        } else {
            ents[i].b2--;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/effects", Stg_fx_sparks_update);
#endif


/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1a_defer_record_48_free_928C(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

/* Spark-line effect: queues one shaded 3D line in a slot of Effect_take_line_primitive's buffer, from start to end (each an x/y word and a
 * depth), each colour channel a random 6..13 times `bright`; called by Stg_fx_sparks_update for each live spark. */
void Stg_fx_spark_line(StgSparkPt end, StgSparkPt start, u8 bright) {
    StgSparkLine *line;
    u32 red, green, blue;

    red = ((rand() & 7) + 6) * bright;
    green = ((rand() & 7) + 6) * bright;
    blue = ((rand() & 7) + 6) * bright;
    line = (StgSparkLine *)Effect_take_line_primitive(); /* no NULL check, as in the asm */
    line->xy0 = start.xy;
    line->xy1 = end.xy;
    line->rgb0 = 0x52000000 | ((red & 0xFF) << 16) | ((green & 0xFF) << 8) | (blue & 0xFF);
    line->rgb1 = 0x10101;
    line->z = ((u32)start.z << 16) + (u16)end.z;
    line->tpage = 0xE1000020;
}


/* Calls St1a_sprite_effect_subtypes[f3](fx). */
void Stg_dispatch_subtype_h(ObjHdr *h) {
    PS1_FN(StgFxFn, St1a_sprite_effect_subtypes[((StgFx *)h)->f3])(((StgFx *)h));
}

/* Runs the state handler of a stage record: calls the function that the table St1a_offset_sprite_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_offset_sprite(StgFx *hdr) {
    PS1_FN(StgFn, St1a_offset_sprite_states[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* Initializes the sprite at the owner's f38 position plus the
 * selected offset. Starts frame 0 before entering the texture update. */
void MainGate_init_offset_sprite(StgRec *record) {
    StgFx *sprite = (StgFx *)record;
    StgRec *owner;

    sprite->f08 = 1;
    sprite->f09 = 0;
    sprite->f0A = 0;
    sprite->f0B = 0;
    sprite->f0E = 0;
    sprite->f0F = 0;
    sprite->flag |= 2;
    sprite->f0D -= 3;
    owner = (StgRec *)Nearobj_lookup_id(*(s8 *)&sprite->f0C);
    sprite->f1C = owner->f38.x + St1a_offset_sprite_x_offsets[*(s8 *)&sprite->f0D * 3];
    sprite->f1E = owner->f38.y + St1a_offset_sprite_y_offsets[*(s8 *)&sprite->f0D * 3];
    sprite->f20 = owner->f38.z + St1a_offset_sprite_z_offsets[*(s8 *)&sprite->f0D * 3];
    sprite->f22 = St1a_offset_sprite_frame_first[sprite->f0F * 2];
    sprite->f23 = St1a_offset_sprite_frame_second[sprite->f0F * 2]; /* stored before the constants: store order kept for the match */
    sprite->f18 = 0x2E808080; /* matching form: f18 is stored before f14 (swapping them changes six lines) */
    sprite->f14 = 0x3D080029;
    sprite->f24 = 0x10;
}

/* Shows each of the eight texture frames once,
 * then advances to the release state. */
void MainGate_step_offset_sprite_frames(StgRec *record) {
    StgFx *sprite = (StgFx *)record;
    sprite->f22 = St1a_offset_sprite_frame_first[sprite->f0F * 2];
    sprite->f23 = St1a_offset_sprite_frame_second[sprite->f0F * 2];
    sprite->f0F++;
    if (sprite->f0F >= 8) {
        sprite->f08 = 2;
    }
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1a_defer_record_48_free_95A0(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

/* Runs the state handler of a stage record: calls the function that the table St1a_timed_panel_effect_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_timed_panel_effect(StgFx *hdr) {
    PS1_FN(StgFn, St1a_timed_panel_effect_states[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* Fields used by the timed panel states St1a_timed_panel_effect_states in the 0x48-byte pool. */
typedef struct {
    u8 pad00[8];
    u8 f08;
    u8 f09;
    u8 state;
    u8 f0B;
    u8 pad0C;
    s8 f0D;
    u8 f0E;
    u8 f0F;
    u8 pad10[0xC];
    s16 x;
    s16 y;
    s16 z;
    u8 pad22[6];
    u16 timer;
} MainGateTimedPanels;
PS1_LAYOUT(MainGateTimedPanels, 0x2A);
STATIC_ASSERT(STG_OFF(MainGateTimedPanels, timer) == 0x28, maingate_panels_timer_off);

/* Sets the initial panel position and the variant-dependent wait time. */
void MainGate_init_timed_panel_effect(StgRec *record) {
    MainGateTimedPanels *panels = (MainGateTimedPanels *)record;

    panels->f08 = 1;
    panels->z = 0x188;
    panels->f09 = 0;
    panels->state = 0;
    panels->f0B = 0;
    panels->f0E = 0;
    panels->f0F = 0;
    panels->x = 0;
    panels->y = -0xD4;
    panels->timer = panels->f0D * 0xC + 0xF;
}

/* Starts the panel motion when the wait timer reaches zero. */
void MainGate_wait_for_panel_motion(StgRec *record) {
    MainGateTimedPanels *panels = (MainGateTimedPanels *)record;
    u32 ticks_left;

    ticks_left = panels->timer - 1;
    panels->timer = ticks_left;
    /* Preserve the original unsigned shift. A direct zero check emits andi in place of sll. */
    if ((ticks_left << 16) == 0) {
        panels->f08 = 2;
    }
}

/* Draws the panel row at its current cosine Y offset.
 * Advances to release after the motion has run through tick 0x80. */
void MainGate_step_panel_row_motion(StgRec *record) {
    MainGateTimedPanels *panels = (MainGateTimedPanels *)record;
    /* NEEDED (formlint): s16, not s32: as s32 the function is 124 B, not 132 (3 differing lines). */
    s16 motion_tick;

    panels->y = -0xC8 - ((rcos((s16)panels->timer * 0x10) * 0xC8) >> 0xC);
    St1a_draw_packet_row((StgFx *)record);
    motion_tick = panels->timer + 1;
    panels->timer = motion_tick;
    if (motion_tick >= 0x81) {
        panels->f08 = 3;
    }
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1a_defer_record_48_free_96F4(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

/* Draws nine adjacent textured panels, 50 units apart, at the record's current y coordinate.
 * The four texture corners come from the named rectangle (0x40..0x5F, 0..0x1F). */
/* FAKEMATCH(ps1-split, parked-const, edited body): each panel's point is copied into the primitive as two words (PS1_GET_HALF_PAIR_WORD) and its fourth halfword is never set (PS1_RESIDUE; R1/R2, user 2026-11-19); the four texture corners are constants parked in locals ahead of the loop (declared `const`, cc1 folds them: 35 lines; 2026-11-18 ruling). Promoted anew in m7-fablepass5fix1 with the bottom corner's unsigned shifts. Functest: st1a_St1a_draw_packet_row. */
void St1a_draw_packet_row(void *record) {
    StgFx *rec = record;
    u8 panelIndex; /* ASM andi at 80129758/801297D4 narrows the counter. */
    u32 *packet;
    StgPos point;
    /* NEEDED (formlint): named texture corners ahead of the loop ([M10]); as literal words in the loop the function is 204 B, not 252.
     * u8, not u32, for the left, right and bottom corners: each as u32 gives 26 differing lines (256 B); top is plain u32. */
    u8 texLeft = 0x40;
    u32 texTop = 0;
    u8 texRight = 0x5F; /* NEEDED (formlint): u8, not u32: 26 differing lines. */
    u8 texBottom = 0x1F; /* NEEDED (formlint): u8, not u32: 26 differing lines. */

    PS1_RESIDUE(point.w); /* never written: the primitive copies the whole word */
    for (panelIndex = 0; panelIndex < 9; panelIndex++) {
        point.x = panelIndex * 50 - 200;
        point.z = 512;
        point.y = rec->f1E;
        PC_HOOK(key_part, panelIndex);
        packet = Effect_take_sprite_primitive();
        /* Colour, then the texture corners with the CLUT and texture page words. */
        packet[1] = 0x2E202020;
        packet[3] = (0x3D48 << 16) | (texTop << 8) | texLeft;
        packet[5] = (0x2E << 16) | (texTop << 8) | texRight;
        packet[7] = ((u32)texBottom << 8) | texLeft;
        packet[9] = ((u32)texBottom << 8) | texRight;
        packet[2] = PS1_GET_HALF_PAIR_WORD(point.x, point.y);
        packet[4] = PS1_GET_HALF_PAIR_WORD(point.z, point.w);
        packet[6] = 0x40;
        packet[8] = 0;
    }
}

/* Runs the state handler of a stage record: calls the function that the table St1a_owner_sprite_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_owner_sprite(StgFx *hdr) {
    PS1_FN(StgFn, St1a_owner_sprite_states[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* Sets up the first texture frame and places the sprite
 * at an indexed offset from its owner. */
void MainGate_init_owner_sprite(StgRec *record) {
    StgFx *sprite = (StgFx *)record;
    StgRec *owner;

    sprite->f08 = 1;
    sprite->f09 = 0;
    sprite->f0A = 0;
    sprite->f0B = 0;
    sprite->flag |= 2;
    sprite->f0E = St1a_owner_sprite_scene_cues[*(s8 *)&sprite->f0D * 4];
    sprite->f0F = 0; /* stored after f0E: store order kept for the match */
    owner = (StgRec *)Nearobj_lookup_id(*(s8 *)&sprite->f0C);
    sprite->f1C = owner->pos.x + St1a_owner_sprite_x_offsets[*(s8 *)&sprite->f0D * 3];
    sprite->f1E = owner->pos.y + St1a_owner_sprite_y_offsets[*(s8 *)&sprite->f0D * 3];
    sprite->f20 = owner->pos.z + St1a_owner_sprite_z_offsets[*(s8 *)&sprite->f0D * 3];
    sprite->f22 = St1a_offset_sprite_frame_first[sprite->f0F * 2];
    sprite->f23 = St1a_offset_sprite_frame_second[sprite->f0F * 2];
    sprite->f18 = 0x2E808080; /* matching form: f18 is stored before f14 (swapping them changes six lines) */
    sprite->f14 = 0x3DC00029;
    sprite->f24 = St1a_owner_sprite_initial_f24[*(s8 *)&sprite->f0D * 2];
}

/* Cycles the owner sprite's eight texture frames.
 * When the scene cue changes, advances to the release state. */
void MainGate_loop_owner_sprite_frames(StgRec *record) {
    ((StgFx *)record)->f22 = St1a_offset_sprite_frame_first[((StgFx *)record)->f0F * 2];
    ((StgFx *)record)->f23 = St1a_offset_sprite_frame_second[((StgFx *)record)->f0F * 2];
    ((StgFx *)record)->f0F++;
    if (((StgFx *)record)->f0F >= 8) {
        ((StgFx *)record)->f0F = 0;
    }
    if (*(s8 *)&((StgFx *)record)->f0E != D_800C4C51) {
        ((StgFx *)record)->f08 = 2;
    }
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1a_defer_record_48_free_9A04(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

/* Runs the state handler of a stage record: calls the function that the table St1a_camera_offset_sprite_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_camera_offset_sprite(StgFx *hdr) {
    PS1_FN(StgFn, St1a_camera_offset_sprite_states[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* Nearobj_lookup_id((s8)f0C) is called and its result unused; f08 = 1; f09 and f0A = 0; f0B = 0x10;
 * f0E = 0; kind |= 2; f0F = rand() & 7; f14 = 0x3DC00029; f24 = 0x40; calls MainGate_place_camera_offset_sprite(rec). */
void MainGate_init_camera_offset_sprite(StgRec *h) {
    StgFx *fx = (StgFx *)h;

    Nearobj_lookup_id(*(s8 *)&fx->f0C);
    fx->f08 = 1;
    fx->f09 = 0;
    fx->f0A = 0;
    fx->f0B = 0x10;
    fx->f0E = 0;
    fx->flag |= 2;
    fx->f0F = rand() & 7;
    fx->f14 = 0x3DC00029;
    fx->f24 = 0x40;
    MainGate_place_camera_offset_sprite(fx);
}

/* obj = Nearobj_lookup_id(f0C); calls MainGate_place_camera_offset_sprite(rec); f0F++ and when it is >= 8: f0F = 0.
 * Then, separately: when mask 0x01 of obj's f00 is clear: Pool_release_small_effect(rec); and when obj's f38.y
 * != 0: f08 = 2. */
void MainGate_follow_owner_camera_offset_sprite(StgRec *h) {
    StgRec *obj;

    obj = (StgRec *)Nearobj_lookup_id(h->f0C);
    MainGate_place_camera_offset_sprite(h);
    ((StgFx *)h)->f0F++;
    if (((StgFx *)h)->f0F >= 8) {
        ((StgFx *)h)->f0F = 0;
    }
    if (!(obj->f00 & 1)) {
        Pool_release_small_effect((u8 *)h);
    }
    if (obj->f38.y != 0) {
        h->f08 = 2;
    }
}

/* Nearobj_lookup_id((s8)f0C) is called and its result unused; calls MainGate_place_camera_offset_sprite(rec); f0B -= 2; when
 * f0B == 0: Pool_release_small_effect(rec). */
void MainGate_count_down_camera_offset_sprite(StgRec *record) {
    Nearobj_lookup_id(*(s8 *)&record->f0C);
    MainGate_place_camera_offset_sprite(record);
    record->f0B -= 2;
    if (record->f0B == 0) {
        Pool_release_small_effect((u8 *)record);
    }
}

extern s32 Camera_position_block[];
/* Places the sprite near its owner with a camera-facing offset and a fixed
 * drop. Selects its texture frame and packs its current grayscale shade. */
void MainGate_place_camera_offset_sprite(void *record) {
    StgFx *sprite = record;
    StgRec *owner = (StgRec *)Nearobj_lookup_id((s8)sprite->f0C);
    StgPos camera;
    s32 angle;
    s32 axis_offset;
    u32 color;

    sprite->f1C = owner->f38.x;
    sprite->f1E = owner->f38.y;
    sprite->f20 = owner->f38.z;
    camera.x = Camera_position_block[0];
    camera.y = Camera_position_block[1]; /* Defined unused read: the original captures all three camera words before ratan2. */
    camera.z = Camera_position_block[2];
    angle = ratan2(camera.x - sprite->f1C, camera.z - sprite->f20) & 0xFFF;
    axis_offset = rsin(angle);
    sprite->f1C += (s32)((u32)axis_offset * 60) >> 12;
    sprite->f1E -= 230;
    axis_offset = rcos(angle);
    sprite->f20 += (s32)((u32)axis_offset * 60) >> 12;
    /* f0F is read once per table byte: the original loads it twice (two lb). */
    sprite->f22 = *PS1_P(u8, PS1_A(St1a_offset_sprite_frame_first) + sprite->f0F * 2);
    sprite->f23 = *PS1_P(u8, PS1_A(St1a_offset_sprite_frame_second) + sprite->f0F * 2);
    color = sprite->f0B << 3;
    sprite->f18 = 0x2E000000 | (color << 16) | (color << 8) | color;
}

/* Runs the state handler of a stage record: calls the function that the table St1a_owner_orbit_sprite_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_owner_orbit_sprite(StgFx *hdr) {
    PS1_FN(StgFn, St1a_owner_orbit_sprite_states[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* Nearobj_lookup_id((s8)f0C) is called and its result unused; f08 = 1; f09 and f0A = 0; f0B = 0x10;
 * kind |= 0x22; f0F = rand() & 1; calls Stg_place_owner_orbit_sprite(rec). */
void MainGate_init_owner_orbit_sprite(StgRec *h) {
    StgFx *fx = (StgFx *)h;

    Nearobj_lookup_id(*(s8 *)&fx->f0C);
    fx->f08 = 1;
    fx->f09 = 0;
    fx->f0A = 0;
    fx->f0B = 0x10;
    fx->flag |= 0x22;
    fx->f0F = rand() & 1;
    Stg_place_owner_orbit_sprite((u8 *)fx);
}

/* Same shape as MainGate_follow_owner_camera_offset_sprite but calls Stg_place_owner_orbit_sprite(rec) and wraps f0F to 0 when it is >= 3: obj
 * = Nearobj_lookup_id(f0C); Stg_place_owner_orbit_sprite(rec); f0F++; then, separately, Pool_release_small_effect(rec) when mask
 * 0x01 of obj's f00 is clear, and f08 = 2 when obj's f38.y != 0. */
void MainGate_step_owner_orbit_sprite(StgRec *h) {
    StgRec *obj;

    obj = (StgRec *)Nearobj_lookup_id(h->f0C);
    Stg_place_owner_orbit_sprite((u8 *)h);
    ((StgFx *)h)->f0F++;
    if (((StgFx *)h)->f0F >= 3) {
        ((StgFx *)h)->f0F = 0;
    }
    if (!(obj->f00 & 1)) {
        Pool_release_small_effect((u8 *)h);
    }
    if (obj->f38.y != 0) {
        h->f08 = 2;
    }
}

/* Nearobj_lookup_id((s8)f0C) is called and its result unused; calls Stg_place_owner_orbit_sprite(rec); f0B -= 2; when
 * f0B == 0: Pool_release_small_effect(rec). */
void MainGate_count_down_owner_orbit_sprite(StgRec *record) {
    Nearobj_lookup_id(*(s8 *)&record->f0C);
    Stg_place_owner_orbit_sprite((u8 *)record);
    record->f0B -= 2;
    if (record->f0B == 0) {
        Pool_release_small_effect((u8 *)record);
    }
}

extern u32 Scene_slot_actors[];
extern u32 St1a_orbit_sprite_default_f26[], St1a_orbit_sprite_scene_f26[];
#ifdef NON_MATCHING
PS1_LAYOUT(StgFx, 0x48);
extern u8 St1a_orbit_sprite_frame_first[], St1a_orbit_sprite_frame_second[];
extern s16 St1a_orbit_sprite_f24[], St1a_orbit_sprite_radii[], St1a_orbit_sprite_y_offsets[];
/* Places an orbit sprite relative to its owner and the active player.
 * Reads signed table selectors and sequences trig calls before table reloads.
 * Writes position, texture and shade, with scene-specific texture selection.
 * Runs while the owning effect updates its visible sprite. */
void Stg_place_owner_orbit_sprite(u8 *record) {
    StgFx *sprite = (StgFx *)record;
    StgRec *owner = (StgRec *)Nearobj_lookup_id((s8)sprite->f0C);
    StgRec *player;
    s32 angle;
    s32 offset;
    u32 shade;
    u16 scene;

    player = PS1_P(StgRec, Scene_slot_actors[0]);
    sprite->f1C = owner->f38.x;
    sprite->f1E = owner->f38.y;
    sprite->f20 = owner->f38.z;
    angle = ratan2(player->pos.x - sprite->f1C, player->pos.z - sprite->f20) & 0xFFF;
    offset = rsin(angle);
    offset = (s32)((u32)offset * (u32)(s32)*PS1_P(s16, PS1_A(St1a_orbit_sprite_radii) + (s8)sprite->f0E * 8)) >> 12;
    sprite->f1C += offset;
    sprite->f1E -= *PS1_P(u16, PS1_A(St1a_orbit_sprite_y_offsets) + (s8)sprite->f0E * 8);
    offset = rcos(angle);
    offset = (s32)((u32)offset * (u32)(s32)*PS1_P(s16, PS1_A(St1a_orbit_sprite_radii) + (s8)sprite->f0E * 8)) >> 12;
    sprite->f20 += offset;
    sprite->f22 = *PS1_P(u8, PS1_A(St1a_orbit_sprite_frame_first) + sprite->f0F * 2);
    sprite->f23 = *PS1_P(u8, PS1_A(St1a_orbit_sprite_frame_second) + sprite->f0F * 2);
    sprite->f24 = *PS1_P(s16, PS1_A(St1a_orbit_sprite_f24) + (s8)sprite->f0E * 8);
    shade = sprite->f0B * 6u;
    sprite->f18 = 0x2E000000u | shade | (shade << 8) | (shade << 16);
    sprite->f14 = 0x3DC0002E;
    sprite->f26 = *PS1_P(u32, PS1_A(St1a_orbit_sprite_default_f26) + (s8)sprite->f0D * 4);
    scene = *(u16 *)(D_800C4C48 + 8); /* PS1-layout: complete scene record halfword. */
    if ((u16)(scene - 0x1B00) <= 0x100 && (scene & 255) == 0) {
        sprite->f26 = *PS1_P(u32, PS1_A(St1a_orbit_sprite_scene_f26) + (s8)sprite->f0D * 4);
    }
}
#else
PS1_LAYOUT(StgFx, 0x48);
typedef struct {
    s16 size;   /* 0x00 */
    s16 radius; /* 0x02 */
    u16 height; /* 0x04 */
    s16 pad;    /* 0x06 */
} OrbitPlace;
typedef struct {
    u8 u, v;
} OrbitUV;
extern OrbitPlace St1a_orbit_sprite_f24[];
extern OrbitUV St1a_orbit_sprite_frame_first[];
typedef struct {
    u8 pad0[8];
    u16 id; /* 0x08 */
} SceneIdView;
/* PS1EXACT(M34 scene view): Read the two scene bytes as a single halfword member. */
void Stg_place_owner_orbit_sprite(u8 *record) {
    SceneIdView *scene = (SceneIdView *)D_800C4C48;
    StgFx *sprite = (StgFx *)record;
    StgRec *owner = (StgRec *)Nearobj_lookup_id((s8)sprite->f0C);
    StgRec *player = PS1_P(StgRec, Scene_slot_actors[0]);
    s32 angle;
    u32 shade;

    sprite->f1C = owner->f38.x;
    sprite->f1E = owner->f38.y;
    sprite->f20 = owner->f38.z;
    angle = ratan2(player->pos.x - sprite->f1C, player->pos.z - sprite->f20) & 0xFFF;
    sprite->f1C += (rsin(angle) * St1a_orbit_sprite_f24[(s8)sprite->f0E].radius) >> 12;
    sprite->f1E -= St1a_orbit_sprite_f24[(s8)sprite->f0E].height;
    sprite->f20 += (rcos(angle) * St1a_orbit_sprite_f24[(s8)sprite->f0E].radius) >> 12;
    sprite->f22 = St1a_orbit_sprite_frame_first[sprite->f0F].u;
    sprite->f23 = St1a_orbit_sprite_frame_first[sprite->f0F].v;
    sprite->f24 = St1a_orbit_sprite_f24[(s8)sprite->f0E].size;
    sprite->f26 = St1a_orbit_sprite_default_f26[(s8)sprite->f0D];
    shade = sprite->f0B * 6;
    sprite->f18 = 0x2E000000 | (shade << 16) | (shade << 8) | shade;
    sprite->f14 = 0x3DC0002E;
    if (scene->id == 0x1B00) {
        sprite->f26 = St1a_orbit_sprite_scene_f26[(s8)sprite->f0D];
    }
    if (scene->id == 0x1C00) {
        sprite->f26 = St1a_orbit_sprite_scene_f26[(s8)sprite->f0D];
    }
}
#endif

/* Calls St1a_indexed_near_effect_states[f08](rec). */
void St1a_dispatch_indexed_near_effect(ObjHdr *h) {
    PS1_FN(StgFn, St1a_indexed_near_effect_states[((StgRec *)h)->f08])(((StgRec *)h));
}

extern u8 St1a_indexed_near_texture_f44[];
extern u8 St1a_indexed_near_texture_f46[];

typedef struct {
    u8 kind;         /* 0x00 */
    u8 pad1[2];
    u8 f03;          /* 0x03 */
    u8 pad4[4];
    u8 f08;          /* 0x08 */
    u8 pad9;
    u8 f0A;          /* 0x0A */
    u8 f0B;          /* 0x0B */
    s8 f0C;          /* 0x0C */
    s8 colour_col;   /* 0x0D */
    s8 colour_row;   /* 0x0E */
    u8 pad0F[9];
    s32 f18;         /* 0x18 */
    s32 f1C;         /* 0x1C */
    s32 f20;         /* 0x20 */
    s32 f24;         /* 0x24 */
    s32 f28;         /* 0x28 */
    s32 f2C;         /* 0x2C */
    s32 f30;         /* 0x30 */
    s32 f34;         /* 0x34 */
    s16 pad38;
    s16 f3A;         /* 0x3A */
    u16 padB;
    s16 f3E;         /* 0x3E */
    u32 color;       /* 0x40 */
    u16 f44;         /* 0x44 */
    u16 f46;         /* 0x46 */
} StgFxA118;
PS1_LAYOUT(StgFxA118, 0x48);

/* Slot 0 (state 0) of the effect's state table St1a_indexed_near_effect_states, before MainGate_step_indexed_near_effect (slot 1): initialises a
   fresh effect record (colour 0x02808080, texture words from St1a_indexed_near_texture_f44/St1a_indexed_near_texture_f46
   by f03 and f0D; f18/f20/f28 are set to 0x1000
   but their low halfwords are cleared, so they end 0), then calls Table_lookup_entry_stage with a frame index (low nibble of f03 kept
   when 4..6, else 4 or 5; +2 when f0E is 0, so 6 becomes 8), advances f08 and plays sound 0xA1 if f0C is set. */
void MainGate_init_indexed_near_effect(StgRec *h) {
    StgFxA118 *fx = (StgFxA118 *)h;
    u32 t;

    fx->kind |= 2;
    /* f03 is read again below (not cached in a local): caching it changes 21 lines and shrinks the function from 344 to 336 bytes */
    t = fx->f03 & 0xF;
    /* f0D is read twice (not cached in a local): caching it changes 14 lines and shrinks the function from 344 to 332 bytes.
       The index is signed: f0D can be negative (-128 at the Main Gate boss, so 464 bytes before the table); a u32 index
       would read 4 GB past it on the PC (P-S6.2). */
    fx->f44 = *(u16 *)&St1a_indexed_near_texture_f44[(s32)t * 16 + fx->colour_col * 4];
    fx->f46 = *(u16 *)&St1a_indexed_near_texture_f46[(s32)t * 16 + fx->colour_col * 4];
    fx->color = 0x2808080;
    fx->f0A = 0;
    fx->f3E = 0;
    fx->f18 = 0x1000;
    fx->f1C = 0;
    fx->f20 = 0x1000;
    fx->f24 = 0;
    fx->f28 = 0x1000;
    fx->f2C = 0;
    fx->f30 = 0;
    fx->f34 = 0;
    *(s16 *)&fx->f28 = 0;
    *(s16 *)&fx->f20 = 0;
    *(s16 *)&fx->f18 = 0;
    if (fx->f03 & 0x80) {
        t = 4;
    } else {
        t = fx->f03 & 0xF;
        switch (t) {
        case 4:
        case 5:
        case 6:
            break;
        default:
            t = (~fx->f3A < 0x1E) ? 4 : 5;
            break;
        }
    }
    if (fx->colour_row == 0) {
        t += 2;
    }
    Table_lookup_entry_stage((u8 *)fx, (u8 *)&t);
    fx->f0B = 0;
    fx->f08++;
    if (fx->f0C != 0) {
        Sound_queue_command_at(0xA1, (StgPos *)((u8 *)fx + 0x38 /* PS1-layout */));
    }
}

extern u8 St1a_indexed_near_colours[8];
extern u32 St1a_indexed_near_effect_phases[];
extern u8 D_801397DC[];

/* Per-frame step of an effect object (kind not shown): runs the state handler St1a_indexed_near_effect_phases[f09], reads the colour from the byte
 * table St1a_indexed_near_colours (row f0E, column f0D; plus 0x20 when Game_stage_mode is below 2) and fires Nearobj_append_single from the position f38
 * (radius f38.w / 2, 0xA000, colour | 0x10000000). */
void MainGate_step_indexed_near_effect(StgRec *effect) {
    u32 color;
    u8 *color_table;

    PS1_FN(StgFn, St1a_indexed_near_effect_phases[effect->f09])(effect);
    if (Game_stage_mode[0] >= 2) {
        color_table = St1a_indexed_near_colours;
        color = (color_table + (s8)effect->f0E * 4)[effect->f0D]; /* f0E and f0D are read in both arms: cached in locals they give 7 and 11 differing lines (size 260 -> 252 and 264 B) */
    } else {
        color_table = St1a_indexed_near_colours;
        color = (color_table + (s8)effect->f0E * 4)[effect->f0D] + 0x20;
    }
    Nearobj_append_single((u8 *)effect + 0x38 /* PS1-layout */, effect->f38.w / 2, 0, 0xA000, effect->f01, D_801397DC, color | 0x10000000, 0, 0x80);
}

extern s16 St1a_scaled_fade_stop_sizes[];
extern u16 St1a_scaled_fade_size_steps[];
extern s16 St1a_scaled_fade_brightness_limits[];
extern s16 St1a_scaled_fade_mode1_limits[];
extern s16 St1a_scaled_fade_mode2_limits[];
extern u8 St1a_scaled_fade_mode2_steps[];

/* Scales and fades a record by its phase (f03 & 0xF): the size f3E grows by the speed f44 (itself sped by f46) against the limits of row f0D in
 * St1a_scaled_fade_stop_sizes/St1a_scaled_fade_mode1_limits/St1a_scaled_fade_mode2_limits; the brightness lands in the colour word f40, then the matrix at 0x18 becomes a scale by f3E turned by
 * the spin byte f0B. A size or phase that runs out clears f3E and moves the record to its next step (f08). */
/* Update the effect's scale and brightness from its phase and parameter row.
 * Rebuild the scaled matrix and spin it about Y on each active frame.
 * Advance to the next step when the phase reaches its limit. */
void Stg_step_scaled_fade_effect(StgRec *effect) {
    MATRIX *matrix;
    s32 brightness;
    s32 size_limit;
    s32 size;
    u32 fade_step; /* stays unsigned: an s32 changes 1 line */

    switch (effect->f03 & 0xF) { /* f03 read again below: caching it in a local changes 27 lines (848 -> 836 B) */
    case 0:
    default:
        effect->vel_x += effect->vel_y;
        effect->f38.w += effect->vel_x;
        if (effect->vel_x <= 0) {
            size_limit = St1a_scaled_fade_stop_sizes[effect->f0D * 4]; /* f0D read per use: caching it changes 80 lines (848 -> 804 B) */
            if (effect->f38.w < size_limit) {
                effect->f38.w = 0;
                effect->f08++;
                return;
            }
            effect->vel_y = 0;
            effect->vel_x = St1a_scaled_fade_size_steps[effect->f0D * 4];
            if (effect->f38.w <= St1a_scaled_fade_brightness_limits[effect->f0D * 4]) {
                brightness = (s32)((u32)(effect->f38.w - size_limit) << 7) / effect->f38.w;
            } else {
                brightness = 0x80;
            }
        } else {
            brightness = 0x80;
        }
        if (brightness < 0) {
            brightness = 0;
        }
        effect->f40 = (brightness | 0x2000000 | (u32)brightness << 8) | ((u32)brightness << 16);
        break;
    case 1:
        effect->vel_x += effect->vel_y;
        effect->f38.w += effect->vel_x;
        size = effect->f38.w;
        if (size <= 0) {
            effect->f38.w = 0;
            effect->f08++;
            return;
        }
        size_limit = St1a_scaled_fade_mode1_limits[effect->f0D * 4];
        if (effect->vel_x <= 0 && size_limit >= size) {
            brightness = 0x60 - (s32)((u32)(size_limit - size) << 7) / size_limit;
        } else {
            brightness = 0x80;
        }
        if (brightness >= 0x100) {
            brightness = 0xFF;
        }
        if (brightness < 0) {
            brightness = 0;
        }
        effect->f40 = (brightness | 0x2000000 | (u32)brightness << 8) | ((u32)brightness << 16);
        break;
    case 2:
        effect->vel_x += effect->vel_y;
        effect->f38.w += effect->vel_x;
        if (effect->vel_x <= 0) {
            effect->f38.w = 0;
            effect->f08++;
            return;
        }
        if (St1a_scaled_fade_mode2_limits[effect->f0D * 4] < effect->f38.w) {
            fade_step = effect->state += St1a_scaled_fade_mode2_steps[effect->f0D * 8];
            if (fade_step <= 0x80) {
                brightness = 0x80 - fade_step;
            } else {
                brightness = 0;
            }
        } else {
            brightness = 0x80;
        }
        effect->f40 = (brightness | 0x2000000 | (u32)brightness << 8) | ((u32)brightness << 16);
        break;
    case 3:
        effect->f38.w = effect->f0F * 2; /* f0F read twice: caching it changes 3 lines */
        if ((s8)effect->f0F == 0) {
            effect->f38.w = 0;
            effect->f08++;
            return;
        }
        brightness = (u8)effect->f0D; /* the byte unsigned (lbu): without the cast 1 line changes */
        effect->f40 = (brightness | 0x2000000 | (u32)brightness << 8) | ((u32)brightness << 16);
        break;
    }
    if (effect->f03 & 0x20) {
        effect->f38.y -= 0x28;
    }
    matrix = (MATRIX *)((u8 *)effect + 0x18); /* PS1-layout: the matrix at 0x18 */
    ((StgFxA118 *)effect)->f18 = 0x1000;
    ((StgFxA118 *)effect)->f20 = 0x1000;
    ((StgFxA118 *)effect)->f28 = 0x1000;
    ((StgFxA118 *)effect)->f1C = 0;
    ((StgFxA118 *)effect)->f24 = 0;
    matrix->t[0] = 0;
    matrix->t[1] = 0;
    matrix->t[2] = 0;
    matrix->m[0][0] = matrix->m[1][1] = matrix->m[2][2] = effect->f38.w;
    RotMatrixY((u32)++effect->f0B << 7, matrix);
}

/* The scaled fade mode table selects this empty callback.
 * St1a_indexed_near_effect_phases word 1. */
void MainGate_step_scaled_fade_mode_01_idle(StgRec *unused) {}

/* The scaled fade mode table selects this empty callback.
 * St1a_indexed_near_effect_phases word 2. */
void MainGate_step_scaled_fade_mode_02_idle(StgRec *unused) {}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1a_defer_record_48_free_A6D4(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

/* Runs the state handler of a stage record: calls the function that the table St1a_effect_texture_frame_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_effect_texture_frame(ObjHdr *hdr) {
    PS1_FN(StgFn, St1a_effect_texture_frame_states[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* Selects the first texture and frame delay by effect variant before
 * entering MainGate_advance_effect_texture_frame. */
void MainGate_init_effect_texture_frame(StgRec *record) {
    StgFx *effect = (StgFx *)record;

    effect->f24 = 0x20;
    *(s8 *)&effect->f0C = -0x80; /* signed store: the constant is -0x80, not 0x80 (f0C is declared u8) */
    effect->f14 = 0x3D48002C; /* f14 before f18 only to get the original register and store order */
    effect->f18 = 0x2EC06060;
    effect->f0D = 0;
    effect->flag |= 0x22;
    if (effect->f3 != 0) {
        effect->f0E = St1a_texture_growing_frame_ticks[0];
        /* Caching f0D changes 59 listing lines. */
        effect->f22 = St1a_texture_growing_frame_first[(s8)effect->f0D * 3];
        effect->f23 = St1a_texture_growing_frame_second[(s8)effect->f0D * 3];
    } else {
        effect->f0E = St1a_texture_zero_frame_ticks[0];
        effect->f22 = St1a_texture_zero_frame_first[(s8)effect->f0D * 3];
        effect->f23 = St1a_texture_zero_frame_second[(s8)effect->f0D * 3];
    }
    effect->f08 = 1;
    effect->f0B = 0;
}

/* Advances to the next effect texture after the timer expires.
 * A nonzero variant grows between frames. Timer 0x80 ends the effect. */
void MainGate_advance_effect_texture_frame(StgRec *record) {
    StgFx *effect = (StgFx *)record;
    u32 ticks;
    u8 frame; /* narrow copy of f0D kept for the match: the asm sign-extends the stepped index (a wider frame changes 12 lines); the timer test below is shifted for the same reason */

    ticks = effect->f0E - 1;
    effect->f0E = ticks;
    if (((u32)ticks << 0x18) == 0) {
        if (effect->f3 != 0) { /* the index step is written in each arm (as the asm has it) */
            effect->f24 += 8;
            frame = effect->f0D + 1;
            effect->f0D = frame;
            effect->f0E = St1a_texture_growing_frame_ticks[(s8)frame * 6];
            effect->f22 = St1a_texture_growing_frame_first[(s8)effect->f0D * 3];
            effect->f23 = St1a_texture_growing_frame_second[(s8)effect->f0D * 3];
        } else {
            frame = effect->f0D + 1;
            effect->f0D = frame;
            effect->f0E = St1a_texture_zero_frame_ticks[(s8)frame * 6];
            effect->f22 = St1a_texture_zero_frame_first[(s8)effect->f0D * 3];
            effect->f23 = St1a_texture_zero_frame_second[(s8)effect->f0D * 3];
        }
    }
    if (effect->f0E == 0x80) {
        effect->f08 = 2;
    }
}

/* Pool_release_small_effect(rec). */
void St1a_defer_record_48_free_A964(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    Pool_release_small_effect(record_bytes);
}

/* One spark of a burst: start values (4 halfwords), their per-step deltas (4), an index into the St1a_spark_quad_u/v UV table and a shade (PS1-layout, 0x14 bytes). */
typedef struct {
    s16 p[4];
    s16 d[4];
    u8 col;
    u8 shade;
    u8 pad12[2];
} St1aSpark;
/* The burst table has two words per kind (PS1-layout): the address of the sparks, then their count. */
extern u32 St1a_spark_quad_lists[];
extern s32 St1a_spark_quad_counts[];
extern u8 St1a_spark_quad_u[];
extern u8 St1a_spark_quad_v[];
extern u8 St1a_spark_quad_u_delta[];
extern u8 St1a_spark_quad_v_delta[];

/* Advances spark age and emits a shaded quad for each entry in the
 * effect's spark table. The position and size advance with age and
 * the UV coordinates are packed into the GPU packet. */
void MainGate_draw_spark_quads(ObjHdr *header) {
    StgFx *fx = (StgFx *)header;
    St1aSpark *spark;
    s32 spark_index;
    struct { /* the four stepped values live on the stack: the asm stores and reloads them around the call */
        u16 x; /* narrow: widening it to int changes 28 lines */
        s16 y; /* narrow: widening it changes 26 lines */
        s16 z; /* narrow: widening it changes 24 lines */
        s16 w; /* narrow: widening it changes 22 lines */
    } q;
    u32 *packet;
    s32 u; /* an int: the asm masks it with 0xFF below and a u8 would make that mask vanish */
    u8 v; /* a u8: the shift below is not preceded by a mask in the asm (widening it changes 4 lines) */
    s32 u2;
    s32 v2;
    u32 gs;
    u32 g2s;
    u32 rm;
    u32 r2m;
    u32 palette_index;

    switch (fx->f08) {
    case 0:
        fx->f28 = 0;
        fx->f08++;
        /* fallthrough */
    case 1:
        fx->f28++;
        spark = PS1_P(St1aSpark, St1a_spark_quad_lists[fx->f3 * 2]);
        for (spark_index = 0; spark_index < St1a_spark_quad_counts[fx->f3 * 2]; spark_index++, spark++) { /* f3 is reread for each test: caching it in a local changes 26 lines and shrinks the function from 604 to 600 bytes */
            q.x = (u32)(spark->p[0] + spark->d[0] * fx->f28) >> 4; /* f28 is reread for each product: caching it changes 19 lines and shrinks the function from 604 to 592 bytes */
            q.y = (u32)(spark->p[1] + spark->d[1] * fx->f28) >> 4;
            q.z = (u32)(spark->p[2] + spark->d[2] * fx->f28) >> 4;
            q.w = (u32)(spark->p[3] + spark->d[3] * fx->f28) >> 4;
            palette_index = spark->col;
            u = St1a_spark_quad_u[palette_index * 4];
            v = St1a_spark_quad_v[palette_index * 4];
            u2 = u + St1a_spark_quad_u_delta[palette_index * 4];
            v2 = v + St1a_spark_quad_v_delta[palette_index * 4];
            PC_HOOK(key_part, spark_index);
            packet = Effect_take_sprite_primitive();
            gs = (u32)v << 8;
            rm = u & 0xFF; /* the masks stay: the asm has an andi for each (removing this one changes 13 lines and shrinks the function from 604 to 600 bytes) */
            r2m = u2 & 0xFF; /* removing this mask changes 5 lines (604 to 600 bytes) */
            g2s = (u32)(v2 & 0xFF) << 8;
            packet[1] = 0x2C808080 - spark->shade * 0x80808;
            packet[2] = q.x | ((u32)q.y << 16);
            packet[4] = q.z; /* stored before packet[3] and packet[6] last: the order the schedule needs (the m2c order differs in 29 lines) */
            packet[3] = gs | rm | 0x3E400000;
            packet[5] = gs | r2m | 0x70000;
            packet[7] = g2s | rm;
            packet[8] = 0;
            packet[9] = g2s | r2m;
            packet[6] = q.w;
        }
        break;
    }
}

/* The signed weighted sum r + g * 0x100 + b * 0x10000 + code * 0x1000000 (mod 2^32). With r, g, b in 0..255 it is a GPU colour
 * word (channels in the low three bytes, primitive code on top); a negative channel borrows from the bytes above it, so
 * r = g = b = -1 with code 0x2E gives 0x2DFEFEFF, not 0x2EFFFFFF. */
static inline s32 Stg_rgb_code_sum(s32 r, s32 g, s32 b, s32 code) {
    return r + ((u32)g << 8) + ((u32)b << 16) + ((u32)code << 24);
}

/* Switch on f08. 0: sets bit 1 of kind, adds 1 to f08 and continues into 1. 1: subtracts 2 from f1C when f18 of the record whose address is
 * in f2C is nonzero; decrements f0D, and when its low byte is 0 sets f0D = 0 and adds 1 to f08; sets the word f18 to the weighted sum of the signed
 * byte f0D on all three channels with code 0x2E (Stg_rgb_code_sum), adds f0F to f24 and f28 to f1E. 2: calls Pool_release_small_effect(fx). */
void MainGate_step_fading_particle(StgFx *fx) {
    s32 shade;

    switch (fx->f08) {
    case 0:
        fx->flag |= 2;
        fx->f08++;
        /* fallthrough */
    case 1:
        if (PS1_P(StgFx, fx->f2C)->f18 != 0) {
            fx->f1C -= 2;
        }
        fx->f0D--;
        if (*(s8 *)&fx->f0D == 0 || fx->f08 == 2) {
            fx->f0D = 0;
            fx->f08++;
        }
        shade = *(s8 *)&fx->f0D;
        fx->f18 = Stg_rgb_code_sum(shade, shade, shade, 0x2E);
        fx->f24 += fx->f0F;
        fx->f1E += fx->f28;
        return;
    case 2:
        Pool_release_small_effect((u8 *)fx);
        return;
    }
}

/* The per-frame step of a particle emitter (st1a): its tick counter (+0x0B) counts to 8, then it makes one particle (class 1, kind 0x21) at the
 * emitter's position with a random 0..15 offset on x and z, a heading mirrored about 0x40 (0x40 - emitter heading + random 0..14), a random
 * size (0x20..0x80, steps of 0x20) and its own owner pointer (+0x2C), runs the particle step `MainGate_step_fading_particle` once for each of the emitter's
 * pending steps (+0x26), clears them and restarts the counter at a random 0..3. */
void MainGate_step_particle_emitter(StgFx *emitter) {
    StgFx *fx; /* the new particle */
    s32 i;

    emitter->f0B++; /* the emitter's tick counter */
    if (emitter->f0B == 8) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 0x21;
            fx->f3 = 1;
            fx->mask = emitter->mask;
            fx->f0C = 0;
            fx->f0D = (rand() & 7) * 2 - (u8)(emitter->f0D - 0x40); /* the emitter heading turned back a quarter (u8 angle) */
            fx->f1C = emitter->f1C + (rand() & 0xF);
            fx->f1E = emitter->f1E;
            fx->f20 = emitter->f20 + (rand() & 0xF);
            fx->f14 = 0x3D48004E;
            fx->f22 = ((rand() & 3) << 5) + 0x20;
            fx->f23 = 0;
            fx->f24 = (s8)emitter->f0E; /* sign-extended byte: without (s8), 2 differing lines (344 -> 336 B) */
            fx->f0F = emitter->f0F;
            fx->f28 = emitter->f28;
            fx->f2C = PS1_A(emitter);
            for (i = 0; i < (s32)emitter->f26; i++) {
                MainGate_step_fading_particle(fx);
            }
            emitter->f26 = 0;
            emitter->f0B = rand() & 3;
        }
    }
}

/* One texture rectangle of the table St1a_spinning_sprite_rects (index: the effect record's byte 0x0C): top-left u, v and the width and height. */
typedef struct {
    u8 u, v, w, h;
} StgUvRect;
PS1_LAYOUT(StgUvRect, 4);
extern StgUvRect St1a_spinning_sprite_rects[];

/* Mode 2 of MainGate_dispatch_particle_variant: a spinning textured sprite. Case 0 moves it (f1C += f28, f1E by the
 * f2C fall that f30 speeds up), turns it (f26 += 0x80) and builds a POLY_FT4 from the St1a_spinning_sprite_rects rectangle at (s8)f0C
 * into the D_80098934 ordering table; once f1E >= 0x111 or f1C >= 0x161 it has left the screen and f08 advances with no
 * primitive. Case 1 frees it (Pool_release_small_effect). */
void Stg_step_spinning_sprite(StgFx *fx) {
    POLY_FT4 *p;
    u32 *prim_ptr;
    u32 *ot;

    switch (fx->f08) {
    case 0:
        prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        p = PS1_P(POLY_FT4, *prim_ptr);
        fx->f1C = fx->f1C + fx->f28;
        fx->f2C = fx->f2C + fx->f30; /* f2C read back below: caching the sum in a local changes 6 lines */
        fx->f1E = fx->f1E + (fx->f2C >> 4);
        fx->f26 += 0x80;
        if ((fx->f1E >= 0x111) || (fx->f1C >= 0x161)) {
            fx->f08 += 1;
            return;
        }
        setlen(p, 9);
        setcode(p, 0x2C);
        p->x0 = fx->f1C + ((rcos(fx->f26) * St1a_spinning_sprite_rects[(s8)fx->f0C].w) >> 0xD);
        p->y0 = fx->f1E + ((rsin(fx->f26) * St1a_spinning_sprite_rects[(s8)fx->f0C].h) >> 0xD);
        p->x1 = fx->f1C + ((rcos(fx->f26 + 0x400) * St1a_spinning_sprite_rects[(s8)fx->f0C].w) >> 0xD);
        p->y1 = fx->f1E + ((rsin(fx->f26 + 0x400) * St1a_spinning_sprite_rects[(s8)fx->f0C].h) >> 0xD);
        p->x2 = fx->f1C + ((rcos(fx->f26 + 0xC00) * St1a_spinning_sprite_rects[(s8)fx->f0C].w) >> 0xD);
        p->y2 = fx->f1E + ((rsin(fx->f26 + 0xC00) * St1a_spinning_sprite_rects[(s8)fx->f0C].h) >> 0xD);
        p->x3 = fx->f1C + ((rcos(fx->f26 + 0x800) * St1a_spinning_sprite_rects[(s8)fx->f0C].w) >> 0xD);
        p->y3 = fx->f1E + ((rsin(fx->f26 + 0x800) * St1a_spinning_sprite_rects[(s8)fx->f0C].h) >> 0xD);
        p->u0 = St1a_spinning_sprite_rects[(s8)fx->f0C].u;
        p->v0 = St1a_spinning_sprite_rects[(s8)fx->f0C].v;
        p->u1 = p->u0 + St1a_spinning_sprite_rects[(s8)fx->f0C].w; /* u0 read back from the primitive (setUVWH order): caching it changes 43 lines, 1060 -> 1052 B */
        p->v1 = p->v0; /* v0 read back too: caching it changes 33 lines, 1060 -> 1056 B */
        p->u2 = p->u0;
        p->v2 = p->v0 + St1a_spinning_sprite_rects[(s8)fx->f0C].h;
        p->u3 = p->u0 + St1a_spinning_sprite_rects[(s8)fx->f0C].w;
        p->v3 = p->v0 + St1a_spinning_sprite_rects[(s8)fx->f0C].h;
        p->clut = 0x3E40;
        p->tpage = 7;
        p->r0 = 0x80;
        p->g0 = 0x80;
        p->b0 = 0x80;
        ot = &PS1_P(StgDB, D_80098934[0])->ot;
        addPrim(ot, p);
        *prim_ptr += 0x28;
        return;
    case 1:
        Pool_release_small_effect((u8 *)fx);
        return;
    }
}

/* Runs the emitter, fading particle or spinning particle handler according
 * to the variant byte. Releases an emitter at state 2. */
void MainGate_dispatch_particle_variant(ObjHdr *header) {
    StgFx *particle = (StgFx *)header;
    s32 kind;

    kind = particle->f3;
    switch (kind) {                              /* irregular */
    case 0:
        if (particle->f08 != 2) {
            MainGate_step_particle_emitter(particle);
            return;
        }
        Pool_release_small_effect((u8 *)particle);
        return;
    case 1:
        MainGate_step_fading_particle(particle);
        return;
    case 2:
        Stg_step_spinning_sprite(particle);
        return;
    }
}

/* Allocates the variant-0 emitter and advances it by warmup_steps ticks.
 * The title cue retains the emitter pointer when allocation succeeds. */
StgFx *MainGate_spawn_warmed_particle_emitter(u16 *position, s8 f24_start, s8 f24_step, s16 warmup_steps, s32 vertical_step, u8 flag_20, u8 f18_init) {
    StgFx *emitter;
    s32 step;

    emitter = (StgFx *)Pool_take_small_effect();
    if (emitter != NULL) {
        emitter->flag = 1;
        emitter->kind = 0x21;
        emitter->f3 = 0;
        emitter->f18 = f18_init;
        emitter->f0C = 0;
        emitter->f0D = 0;
        emitter->f0E = f24_start;
        emitter->f0F = f24_step;
        emitter->f1C = position[0];
        emitter->f1E = position[1];
        emitter->f20 = position[2];
        emitter->f26 = warmup_steps;
        if (flag_20 != 0) {
            emitter->mask = emitter->mask | 0x20;
        } else {
            emitter->mask = emitter->mask & 0xDF;
        }
        emitter->f28 = vertical_step;
        for (step = 0; step < warmup_steps; step++) {
            MainGate_step_particle_emitter(emitter);
        }
    }
    return emitter;
}

/* Creates a variant-2 particle at a screen position with an initial
 * velocity and acceleration. The step at 8012AE60 draws and spins it. */
StgFx *MainGate_spawn_spinning_particle(s16 pos_x, s16 pos_y, s8 texture_index, s16 x_step, s32 y_velocity, s32 y_acceleration) {
    StgFx *particle;

    particle = (StgFx *)Pool_take_small_effect();
    if (particle != NULL) {
        particle->flag = 1;
        particle->kind = 0x21;
        particle->f3 = 2;
        particle->f0C = texture_index;
        particle->f1C = pos_x;
        particle->f1E = pos_y;
        particle->f26 = 0;
        particle->f28 = x_step;
        /* Each signed narrowing changes five lines if dropped (188 to 180 B). */
        particle->f2C = (s16)y_velocity;
        particle->f30 = (s16)y_acceleration;
    }
    return particle;
}

/* Runs the state handler of a stage record: calls the function that the table St1a_anim_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_animation(ObjHdr *hdr) {
    PS1_FN(StgFn, St1a_anim_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* The words at +0x1C and +0x20 = St1a_anim_scripts[f03]; f0C = the byte at offset 2 of that entry; f0D =
 * 0; the word at +0x18 = the address D_800AD168 + (byte 0 + (byte 1 << 8)) * 2, with the bytes
 * taken from the entry at +0x1C. When Stg_anim_advance(rec) returns nonzero: Pool_defer_classC0_free(rec).
 * Finally f08 = 1 (always). */
void Stg_anim_start(StgRec *record) {
    u32 entry_address;
    s32 duration;
    s32 image_high;
    s32 image_low;
    u32 script;

    entry_address = St1a_anim_scripts[record->f03];
    record->f20 = entry_address;
    record->f1C = entry_address;
    duration = PS1_P(u8, record->f20)[2];
    record->f0D = 0;
    record->f0C = duration;
    script = record->f1C;
    image_high = PS1_P(u8, script)[1];
    image_low = PS1_P(u8, script)[0];
    ((StgAnim *)record)->cur_image = PS1_A(D_800AD168) + (((u32)image_low + ((u32)image_high << 8)) * 2);
    if (Stg_anim_advance((StgAnim *)record) != 0) {
        Pool_defer_classC0_free((u8 *)record);
    }
    record->f08 = 1;
}

/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * f0D++; when f0C < (s8)f0D: when Stg_anim_advance(rec) returns nonzero: Pool_defer_classC0_free(rec). Always
 * after that: Stg_anim_palette_step(rec). */
void Stg_anim_update(StgRec *record) {
    record->f0D++;
    if (record->f0C < (s8)record->f0D) {
        if (Stg_anim_advance((StgAnim *)record)) {
            Pool_defer_classC0_free((u8 *)record);
        }
    }
    Stg_anim_palette_step(record);
}

/* kind = f03; start = D_80139618[kind * 3] and count = D_8013961A[kind * 3] (halfwords). When
 * D_8013961C[kind * 3] != 0 and count != 0: for each i below count, a and b are halfword i of the
 * tables at the addresses in the words at +0x14 and +0x18; each 5-bit colour channel (masks 0x1F,
 * 0x3E0 and 0x7C00) is blended as a + (b - a) * f0D / f0C, and the halfword at D_800AD168 + (start
 * + i) * 2 is set to the channels repacked, ORed with ~0x7FFF. When D_8013961C[kind * 3] == 0:
 * only when f0D == 0, Memory_copy_blocks32(the table at the address in the word at +0x14, D_800AD168 +
 * start * 2, count / 16). */
/* FAKEMATCH(frame-pad): the unused frame local gives the original's 48 B frame (ra at sp+40, nothing else live in it); its frame siblings are in other overlays (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_anim_palette_step(StgRec *rec) {
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st08:Stg_anim_palette_step, st0b:Stg_anim_palette_step (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 unused_frame[6]; /* unused: the original frame is 0x18 larger (kept for the match) */
    s32 i;
    s32 idx;
    s32 start;
    s32 count;
    s32 t;
    s32 d;
    s32 a; /* s32 rather than u16: the (a & 0x3E0) >> 5 is an sra in the original, a u16 makes it an srl (kept for the match) */
    s32 b;
    s32 ra;
    s32 ga;
    s32 ba;
    s32 r;
    s32 g;
    s32 bl;
    s32 gs;
    s32 bs;
    s32 kind;

    kind = rec->f03;
    start = D_80139618[kind * 3];
    count = D_8013961A[kind * 3];
    if (D_8013961C[kind * 3] != 0) {
        if (count != 0) {
            i = 0; /* set inside the test: before it the move lands in the first branch's delay slot (kept for the match) */
            do {
                t = rec->f0D;
                a = PS1_P(u16, *(u32 *)&rec->pos.x)[i]; /* PS1-layout */
                b = PS1_P(u16, *(u32 *)&rec->pos.z)[i]; /* PS1-layout */
                ra = a & 0x1F;
                d = rec->f0C;
                ga = (a & 0x3E0) >> 5;
                ba = (a & 0x7C00) >> 10;
                r = ra + ((((b & 0x1F) - ra) * t) / d);
                g = ga + ((((b & 0x3E0) >> 5) - ga) * t) / d;
                bl = ba + ((((b & 0x7C00) >> 10) - ba) * t) / d;
                /* the shifted channels are held in locals: inline u32 shifts turn ~0x7FFF into an ori (kept for the match) */
                gs = (u32)g << 5;
                bs = (u32)bl << 10;
                idx = start + i;
                i++;
                *(u16 *)((idx * 2) + D_800AD168) = r | (gs | ~0x7FFF) | bs;
            } while (i < count);
        }
    } else {
        if (rec->f0D == 0) {
            Memory_copy_blocks32(PS1_P(u8, *(u32 *)&rec->pos.x), D_800AD168 + start * 2, count / 16); /* PS1-layout */
        }
    }
}

/* Moves the animation record to its next command (called by Stg_anim_update); -1 when the list has ended.
 * prev_image = cur_image; ctl is the s8 control byte of the current entry. When ctl >= 0: entry +=
 * 4. When ctl == -1: returns -1 if entry_ticks == ticks_shown, else the entry stays. For other
 * negative ctl: entry = script + (ctl & 0x7F) * 4. Then (unless it returned): entry_ticks = the
 * entry's dur, ticks_shown = 0, cur_image = D_800AD168 + (lo + (hi << 8)) * 2 of the entry, and it
 * returns 0. */
s32 Stg_anim_advance(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    return 0;
}

/* Runs the state handler of a stage record: calls the function that the table St1a_trigger_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_subtype_i(ObjHdr *hdr) {
    PS1_FN(StgFn, St1a_trigger_states[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* Calls St1a_trigger_subtypes[f3](fx). */
void Stg_dispatch_subtype_i(StgRec *h) {
    PS1_FN(StgFxFn, St1a_trigger_subtypes[((StgFx *)h)->f3])(((StgFx *)h));
}

/* Hands the record `rec` back to the 0x24-byte actor pool at Pool_classC0_records: one call of Pool_defer_classC0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1a_defer_record_24_free_B95C(StgRec *rec) {
    Pool_defer_classC0_free((u8 *)rec);
}
