#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "psyq/libc.h"
#include "scene.h"
#include "actorhelpers.h"
extern u8 St17_scene_06_cue_3_spawn_record[];
extern u8 St17_scene_06_cue_2_spawn_record[];
extern u8 St17_scene_03_cue_3_spawn_record[];
void Actor_pose_build_yxz(u8 *rec);
void St17_step_cursor_effect_group(u8 *record_bytes);
void St17_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Stg_fx_spawn_kind5_at_pos(void *motion_bytes);
void Pool_defer_classC0_free(u8 *rec);
void Pool_release_small_effect(u8 *rec);
void St17_finish_entry_setup_idle(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St17_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void St17_step_air_battle_area_00_idle(StgRec *unused_0);
void St17_step_air_battle_area_01_idle(StgRec *unused_0);
void St17_step_air_battle_area_02_idle(StgRec *unused_0);
extern u32 St17_axis_motion_phases[];
void St17_dispatch_axis_motion_phase(ObjHdr *hdr);
void Stg_set_f89_low6(StgRec89 *obj, s32 value);
extern u32 St17_spark_group_kinds[];
void Stg_spark_class_run(ObjHdr *h);
void Stg_spark_entry_step_and_draw(u8 *groups_bytes, s32 group_index, s32 entry_index);
/* Update six groups from the low three masks of object bytes +0x0C and +0x0D.
 * Advance active groups through Stg_spark_entry_step_and_draw; clear eight entries when a group turns off.
 * The groups retain their table and offset names because their purpose is unknown. */
void Stg_spark_groups_step_six(StgRec *rec, s32 *tab) { /* the table's type; the bytes are read through byte views */
    u8 *record_bytes = (u8 *)rec;
    u8 *group_bytes = (u8 *)tab;
    u8 i; /* matching: byte-sized i, j and n, like Stg_spark_groups_step_six_always; asm: `andi v0,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 j; /* asm: `andi v0,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 n;
    u8 on; /* matching: byte-sized flag; widening it to u32 or s32 changes 5 lines of the listing and shrinks the function from 452 to 448 bytes */
    u8 *e;

    on = 0;
    for (i = 0; i < 6; i++) {
        group_bytes[0] = (i < 3) ? 1 : 2; /* PS1-layout */
        switch (i) {
        case 0:
            on = record_bytes[0xC] & 1; /* PS1-layout */
            break;
        case 1:
            on = (record_bytes[0xC] >> 1) & 1; /* PS1-layout */
            break;
        case 2:
            on = (record_bytes[0xC] >> 2) & 1; /* PS1-layout */
            break;
        case 3:
            on = record_bytes[0xD] & 1; /* PS1-layout */
            break;
        case 4:
            on = (record_bytes[0xD] >> 1) & 1; /* PS1-layout */
            break;
        case 5:
            on = (record_bytes[0xD] >> 2) & 1; /* PS1-layout */
            break;
        }
        if (on) {
            n = (group_bytes + i)[4] >> 3; /* PS1-layout */
            for (j = 0; j < n; j++) {
                Stg_spark_entry_step_and_draw(group_bytes, i, j);
            }
            if ((group_bytes + i)[4] < 0x40) { /* PS1-layout */
                (group_bytes + i)[4]++;
            }
        } else if ((group_bytes + i)[4] >= 8) { /* PS1-layout */
            (group_bytes + i)[4] = 7;
            for (j = 0; j < 8; j++) {
                e = group_bytes + (((u32)i << 7) + 0x14) + ((u32)j << 4); /* PS1-layout */
                ((StgSpark *)e)->phase = 0;
                ((StgSpark *)e)->step = 0;
                *(u16 *)(e + 6) = 0; /* PS1-layout */
            }
        }
    }
}

/* Update the sub-record groups selected by masks of object byte +0x0C.
 * Advance active groups through Stg_spark_entry_step_and_draw; clear eight entries when a group turns off.
 * The group count is sub-record byte +3; the group purpose is unknown. */
void Stg_spark_groups_step(StgRec *obj, s32 *sub_words) { /* the table's type; the bytes are read through byte views */
    u8 i; /* matching: byte-sized i, j and n, like Stg_spark_groups_step_six_always; asm: `andi v1,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 j; /* asm: `andi v1,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 n;
    u8 on; /* matching: byte-sized flag; widening it to u32 or s32 changes 31 lines of the listing and shrinks the function from 444 to 440 bytes */
    u8 *e;

    on = 0;
    for (i = 0; i < ((u8 *)sub_words)[3]; i++) { /* PS1-layout */
        switch (i) {
        case 0:
            on = ((u8 *)obj)[0xC] & 1; /* PS1-layout */
            break;
        case 1:
            on = (((u8 *)obj)[0xC] >> 1) & 1; /* PS1-layout */
            break;
        case 2:
            on = (((u8 *)obj)[0xC] >> 2) & 1; /* PS1-layout */
            break;
        case 3:
            on = (((u8 *)obj)[0xC] >> 3) & 1; /* PS1-layout */
            break;
        case 4:
            on = (((u8 *)obj)[0xC] >> 4) & 1; /* PS1-layout */
            break;
        case 5:
            on = (((u8 *)obj)[0xC] >> 5) & 1; /* PS1-layout */
            break;
        }
        if (on) {
            n = (((u8 *)sub_words) + i)[4] >> 3; /* PS1-layout */
            for (j = 0; j < n; j++) {
                Stg_spark_entry_step_and_draw(((u8 *)sub_words), i, j);
            }
            if ((((u8 *)sub_words) + i)[4] < 0x40) { /* PS1-layout */
                (((u8 *)sub_words) + i)[4]++;
            }
        } else if ((((u8 *)sub_words) + i)[4] >= 8) { /* PS1-layout */
            (((u8 *)sub_words) + i)[4] = 7;
            for (j = 0; j < 8; j++) {
                e = ((u8 *)sub_words) + (((u32)i << 7) + 0x14) + ((u32)j << 4); /* PS1-layout */
                ((StgSpark *)e)->phase = 0;
                ((StgSpark *)e)->step = 0;
                *(u16 *)(e + 6) = 0; /* PS1-layout */
            }
        }
    }
}

/* Advance all six sub-record groups through Stg_spark_entry_step_and_draw, saturating their
 * counters at 0x40, then increment table word 3. The group purpose is unknown. */
void Stg_spark_groups_step_six_always(StgRec *unused_0, s32 *sub_words) { /* the table's type; the bytes are read through byte views */
    u8 i; /* matching: byte-sized i, j and n (widening i/j changes 39 listing lines and the size, widening n five); asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 j; /* asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 n;

    for (i = 0; i < 6; i++) {
        n = ((u8 *)sub_words + i)[4] >> 3; /* PS1-layout */
        for (j = 0; j < n; j++) {
            Stg_spark_entry_step_and_draw((u8 *)sub_words, i, j);
        }
        if (((u8 *)sub_words + i)[4] < 0x40) { /* PS1-layout */
            ((u8 *)sub_words + i)[4]++;
        }
    }
    sub_words[3]++;
}

typedef void StgTextFnA(u8 *, u8 *);
typedef void StgTextFnB(u8 *, s32);
extern u32 St17_spark_motion_handlers[];
extern u32 St17_spark_packet_writers[];

/* Calls St17_spark_motion_handlers[groups_bytes byte 0](groups_bytes, entry), entry = groups_bytes + 0x14 + (group_index & 0xFF) * 0x80 + (entry_index & 0xFF) * 0x10. If groups_bytes byte 1 has the mask (1 << (group_index & 0xFF)) set, also calls St17_spark_packet_writers[groups_bytes byte +0xB](entry, word at groups_bytes + 0x10). */
void Stg_spark_entry_step_and_draw(u8 *groups_bytes, s32 group_index, s32 entry_index) {
    s32 group;
    u8 *entry;

    /* NEEDED (formlint plain variants): mask & 0xFF removed: 1 differing lines.
     */
    group = group_index & 0xFF;
    entry = groups_bytes + (((u32)group << 7) + 0x14) + ((entry_index & 0xFF) << 4); /* PS1-layout */
    PS1_FN(StgTextFnA, St17_spark_motion_handlers[*(s8 *)groups_bytes])(groups_bytes, entry);
    if ((groups_bytes[1] >> group) & 1) { /* PS1-layout: fields of the enclosing record */
        /* PS1-layout: views of the enclosing records at 0x10 / 0xB */
        PS1_FN(StgTextFnB, St17_spark_packet_writers[*(s8 *)(groups_bytes + 0xB)])(entry, *(s32 *)(groups_bytes + 0x10)); /* PS1-layout */ /* PS1-layout: fields of the enclosing record */
    }
}

/* Spark update (spark_bytes = spark entry, one rand() per call). Phase 0: phase++, life = 0x40 - (r & 7), f8 = 0x40 - 0..7, step = 0, fA, fC, fE = source pos x, y, z, with x and z each lowered by 0..0x1F.
 * Otherwise: step += 2, life--, f8 += 2, fC -= 8 + (r & 7), fE += 0x10 + 0..7; life 0 sets phase back to 0. */
void Stg_spark_step_rise_drift_z(u8 *unused_0, u8 *spark_bytes) {
    s32 r;
    s32 t;

    r = rand();
    if (((StgSpark *)spark_bytes)->phase == 0) {
        ((StgSpark *)spark_bytes)->phase++;
        t = (s32)((u32)r << 0x10);
        ((StgSpark *)spark_bytes)->life = 0x40 - (r & 7);
        ((StgSpark *)spark_bytes)->radius = 0x40 - ((t >> 0x12) & 7);
        ((StgSpark *)spark_bytes)->step = 0;
        ((StgSpark *)spark_bytes)->x = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->x - ((t >> 0x14) & 0x1F);
        ((StgSpark *)spark_bytes)->y = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->y;
        ((StgSpark *)spark_bytes)->z = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->z - ((t >> 0x16) & 0x1F);
        return;
    }
    ((StgSpark *)spark_bytes)->step += 2;
    ((StgSpark *)spark_bytes)->life--;
    ((StgSpark *)spark_bytes)->radius += 2;
    ((StgSpark *)spark_bytes)->y = ((StgSpark *)spark_bytes)->y - (8 + (r & 7));
    ((StgSpark *)spark_bytes)->z = ((StgSpark *)spark_bytes)->z + 0x10 + (((u32)r >> 2) & 7);
    if (((StgSpark *)spark_bytes)->life == 0) {
        ((StgSpark *)spark_bytes)->phase = 0;
    }
}

/* Spark update (spark_bytes = spark entry, one rand() per call). Phase 0: phase++, life = 0x40 - (r & 7), f8 = 0xC4 - 0..7, step = 0, fA, fC, fE = source pos x, y, z, with x and z each lowered by 0..0x3F.
 * Otherwise: step++, life--, f8 += 3, fA -= 0xC + (r & 7), fC -= 0xC + 0..7, fE += 0x10 + 0..7; life 0 sets phase back to 0. */
void Stg_spark_step_rise_drift_neg_x_z(u8 *unused_0, u8 *spark_bytes) {
    s32 r;

    r = rand();
    if (((StgSpark *)spark_bytes)->phase == 0) {
        ((StgSpark *)spark_bytes)->phase++;
        ((StgSpark *)spark_bytes)->life = 0x40 - (r & 7);
        ((StgSpark *)spark_bytes)->radius = 0xC4 - (((s16)r >> 1) & 7);
        ((StgSpark *)spark_bytes)->step = 0;
        ((StgSpark *)spark_bytes)->x = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->x - (((s16)r >> 2) & 0x3F);
        ((StgSpark *)spark_bytes)->y = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->y;
        ((StgSpark *)spark_bytes)->z = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->z - (((s16)r >> 4) & 0x3F);
        return;
    }
    ((StgSpark *)spark_bytes)->step += 1;
    ((StgSpark *)spark_bytes)->life -= 1;
    ((StgSpark *)spark_bytes)->life = ((StgSpark *)spark_bytes)->life; /* the original reloads and stores life again here; without this the lhu/lbu of life and step swap order */
    ((StgSpark *)spark_bytes)->radius += 3;
    ((StgSpark *)spark_bytes)->x -= 0xC + (r & 7);
    ((StgSpark *)spark_bytes)->y -= 0xC + (((s16)r >> 2) & 7);
    ((StgSpark *)spark_bytes)->z += 0x10 + (((s16)r >> 4) & 7);
    if (((StgSpark *)spark_bytes)->life == 0) {
        ((StgSpark *)spark_bytes)->phase = 0;
    }
}

/* The step of a spark of the scatter effect (sibling of Stg_spark_step_rise_drift_z and St17_step_drifting_glow_spark; the first parameter, the owner, is not used). Phase 0 starts it: life 0x40 - (rand & 7),
 * size 0xC4 minus a random 0..7, and a position near its source (x + 0..0x3F, y, z - 0..0x3F, from the bits of rand); later calls count the step byte up, the life down, grow
 * the size by 3 and drift the position (x + 0xC.., y - 0xC.., z + 0x10..) until the life reaches 0, which sets the phase back to 0. */
void Stg_spark_step_rise_drift_x_z(u8 *unused_0, u8 *spark_bytes) {
    s32 r;
    s16 life; /* the decremented life is held across the step increment, as in the original; an s32 local changes 1 line */

    r = rand();
    if (((StgSpark *)spark_bytes)->phase == 0) {
        ((StgSpark *)spark_bytes)->phase++;
        ((StgSpark *)spark_bytes)->life = 0x40 - (r & 7);
        ((StgSpark *)spark_bytes)->radius = 0xC4 - (((s16)r >> 2) & 7);
        ((StgSpark *)spark_bytes)->step = 0;
        ((StgSpark *)spark_bytes)->x = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->x + (((s16)r >> 4) & 0x3F);
        ((StgSpark *)spark_bytes)->y = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->y;
        ((StgSpark *)spark_bytes)->z = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->z - (((s16)r >> 6) & 0x3F);
        return;
    }
    ((StgSpark *)spark_bytes)->step += 1;
    life = ((StgSpark *)spark_bytes)->life;
    life -= 1;
    ((StgSpark *)spark_bytes)->life = life;
    ((StgSpark *)spark_bytes)->radius += 3;
    ((StgSpark *)spark_bytes)->x += 0xC + (r & 7);
    ((StgSpark *)spark_bytes)->y -= 0xC + (((s16)r >> 2) & 7);
    ((StgSpark *)spark_bytes)->z += 0x10 + (((s16)r >> 4) & 7);
    if (((StgSpark *)spark_bytes)->life == 0) {
        ((StgSpark *)spark_bytes)->phase = 0;
    }
}

/* Spark update (spark_bytes = spark entry, one rand() per call); the same phase 0 as Stg_spark_step_rise_drift_z (life = 0x40 - (r & 7), f8 = 0x40 - 0..7, x and z lowered by 0..0x1F).
 * Otherwise: step += 2, life--, f8 += 2, fC -= 8 + (r & 7), fE unchanged; life 0 sets phase back to 0. */
void Stg_spark_step_rise(u8 *unused_0, u8 *spark_bytes) {
    /* codegen: the spark pointer is re-formed at each access and the decrement goes through a u16 local, which keeps it in the parameter register */
    u32 r;
    s32 r16;

    r = rand();
    if (((StgSpark *)spark_bytes)->phase == 0) {
        ((StgSpark *)spark_bytes)->phase = ((StgSpark *)spark_bytes)->phase + 1;
        ((StgSpark *)spark_bytes)->life = 0x40 - (r & 7);
        r16 = r << 16;
        ((StgSpark *)spark_bytes)->radius = 0x40 - ((r16 >> 18) & 7);
        ((StgSpark *)spark_bytes)->step = 0;
        ((StgSpark *)spark_bytes)->x = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->x - ((r16 >> 20) & 0x1F);
        ((StgSpark *)spark_bytes)->y = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->y;
        ((StgSpark *)spark_bytes)->z = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->z - ((r16 >> 22) & 0x1F);
        return;
    }
    ((StgSpark *)spark_bytes)->step = ((StgSpark *)spark_bytes)->step + 2;
    ((StgSpark *)spark_bytes)->life = ((StgSpark *)spark_bytes)->life - 1;
    ((StgSpark *)spark_bytes)->radius = ((StgSpark *)spark_bytes)->radius + 2;
    ((StgSpark *)spark_bytes)->y = (((StgSpark *)spark_bytes)->y - 8) - (r & 7);
    if (((StgSpark *)spark_bytes)->life == 0) {
        ((StgSpark *)spark_bytes)->phase = 0;
    }
}

/* Spark update (spark = spark entry, one rand() per call). Phase 0: phase++, life = 0x40 - (r & 3), f8 = 7 - 0..1, step = 0, fA, fC, fE = source pos x, y, z, each lowered by 0..3.
 * Phase 1: step++, life--, fC--; when life reaches 0, phase = 2 if the word at obj + 0xC is >= 0x12D, else 0. */
void Stg_spark_step_slow_rise(u8 *a, u8 *h) {
    StgRec *obj = (StgRec *)a;
    StgSpark *spark = (StgSpark *)h;
    s32 r;
    s32 t;

    r = rand();
    if (spark->phase == 0) {
        spark->phase++;
        spark->life = 0x40 - (r & 3);
        t = (s32)((u32)r << 0x10);
        spark->radius = 7 - ((t >> 0x12) & 1);
        spark->step = 0;
        /* NEEDED (formlint plain variants): reread spark->src x3 cached in a new local of the
         * field's own type: 13 differing lines, size 288 -> 280 B.
         */
        spark->x = PS1_P(StgPos, spark->src)->x - ((t >> 0x14) & 3);
        spark->y = PS1_P(StgPos, spark->src)->y - ((t >> 0x16) & 3);
        spark->z = PS1_P(StgPos, spark->src)->z - ((t >> 0x18) & 3);
    } else if (spark->phase == 1) {
        spark->step++;
        spark->life = spark->life - 1; /* written out: `life--` keeps the value in a register instead of reloading it for the test */
        spark->y = spark->y - 1;
        if (spark->life == 0) {
            if (*(s32 *)((u8 *)obj + 0xC) /* PS1-layout */ >= 0x12D) {
                spark->phase = 2;
            } else {
                spark->phase = 0;
            }
        }
    }
}

u32 *Effect_take_sprite_primitive(void);
/* Fills a sprite packet from Effect_take_sprite_primitive for a spark: word 1 is the color minus step * 0x10101,
 * word 2 the position (fA low, fC high), words 4 and 6 fE and f8, the rest constants. */
void Stg_spark_write_sprite_packet_AF38(u8 *entry, s32 color) {
    StgSpark *spark = (StgSpark *)entry; /* the table passes the spark entry */
    u32 *packet;

    packet = (u32 *)Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
    packet[1] = color - spark->step * 0x10101;
    packet[2] = (u16)spark->x | ((u32)(s32)spark->y << 16);
    packet[4] = spark->z;
    packet[7] = 0x1F40;
    packet[3] = 0x3D480040;
    packet[5] = 0x4E005F;
    packet[9] = 0x1F5F;
    packet[6] = (u16)spark->radius; /* zero-extended: the plain s16 read would sign-extend */
    packet[8] = 8;
}

extern u8 St17_aged_spark_texture_u[];

/* Fills a spark packet from Effect_take_sprite_primitive(): colour faded by step, fA | fC << 16, fE, f8,
 * and four words built from id = St17_aged_spark_texture_u[life >> 2] (word 5 tagged 0x4E0000). */
void Stg_spark_write_aged_sprite_packet_AF38(u8 *h, s32 color) {
    StgSpark *spark = (StgSpark *)h; /* the table passes the spark entry */
    u32 id;
    u32 *packet;

    id = St17_aged_spark_texture_u[spark->life >> 2];
    packet = (u32 *)Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
    packet[1] = color - spark->step * 0x10101;
    packet[2] = (u16)spark->x | ((u32)(s32)spark->y << 16);
    packet[4] = spark->z;
    /* Independent packet fields may be stored in this order (11-01 ruling). */
    packet[3] = id | 0x3D480000;
    packet[5] = (id + 0x1F) | 0x4E0000;
    packet[7] = id | 0x1F00;
    packet[9] = (id + 0x1F) | 0x1F00;
    packet[6] = (u16)spark->radius; /* zero-extended: the plain s16 read would sign-extend */
    packet[8] = 8;
}

/* As Stg_spark_write_aged_sprite_packet_AF38 (word 5 = (id + 0x1F) | 0x2E0000), but only while phase < 2. */
/* Address name retained: spark packet; primitive identity unproven. */
void Stg_spark_write_aged_sprite_packet_early(u8 *entry, s32 color) {
    StgSpark *spark = (StgSpark *)entry; /* the table passes the spark entry */
    u32 table_value;
    u32 *packet;

    if (spark->phase < 2) {
        table_value = St17_aged_spark_texture_u[spark->life >> 2];
        packet = (u32 *)Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
        packet[1] = color - spark->step * 0x10101;
        /* NEEDED: fA is unsigned in the packed low half; without (u16), one listing line differs. */
        packet[2] = (u16)spark->x | ((u32)(s32)spark->y << 16);
        /* Carry Q1 (user 2026-11-11): spark may alias packet. The asm loads fE before
         * packet[3/5/7/9]; a later may-alias load cannot move above those stores. */
        packet[4] = spark->z;
        packet[3] = table_value | 0x3D480000;
        packet[5] = (table_value + 0x1F) | 0x2E0000;
        packet[7] = table_value | 0x1F00;
        packet[9] = (table_value + 0x1F) | 0x1F00;
        /* Carry Q1 also covers f8 before packet[8]. NEEDED: the asm lhu
         * zero-extends f8; without (u16), one listing line differs. */
        packet[6] = (u16)spark->radius;
        packet[8] = 8;
    }
}

void Table_lookup_entry_stage(u8 *, u8 *);
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
extern u8 D_800C4C48[];

/* The scene byte at +7 advances the actor through its scripted roll steps.
 * The last step reloads the model and continues the roll. */
void St17_step_scene_cued_actor_roll(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    u8 *scene; /* the scene record, set once at the top and held in its own register (11-02 rule) */
    /* NEEDED (formlint plain variants): local clip: u8 -> u32: 1 differing lines. local clip: u8 -> s32:
     * 1 differing lines.
     */
    u8 clip;

    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    scene = D_800C4C48;
    actor->prev_anim_id = actor->anim_id;
    switch (actor->f08) {
    case 0:
        actor->f03 = 1;
        actor->f00 |= 2;
        Table_lookup_entry_stage((u8 *)actor, &actor->f03);
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
        actor->f15E = 0x4210;
        actor->prev_anim_id = 0xFF;
        actor->f78 = 0;
        actor->anim_id = 0;
        actor->rot_z = -0x13F;
        actor->f08 += 1;
        break;
    case 1:
        if (scene[7] == 1) { /* PS1-layout: scene byte +7 */
            actor->f08 += 1;
        }
        break;
    case 2:
        actor->rot_z += 0x3F;
        if (scene[7] == 2) { /* PS1-layout: scene byte +7 */
            actor->f08 += 1;
        }
        break;
    case 3:
        actor->rot_z = 0x1F4;
        if (scene[7] == 3) { /* PS1-layout: scene byte +7 */
            actor->f08 += 1;
        }
        break;
    case 4:
        actor->rot_z -= 0xAB;
        if (scene[7] == 4) { /* PS1-layout: scene byte +7 */
            actor->f08 += 1;
        }
        break;
    case 5:
        actor->f03 = 0;
        Table_lookup_entry_stage((u8 *)actor, &actor->f03);
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
        actor->f15E = 0x4210;
        actor->f78 = 0;
        actor->anim_id = 0;
        actor->prev_anim_id = 0xFF;
        actor->f08 += 1;
    /* fall through */
    case 6:
        actor->rot_z -= 0xAB;
        break;
    }
    clip = actor->anim_id;
    if (clip != actor->prev_anim_id) {
        Actor_anim_select_no_yaw_pose((u8 *)actor, clip, 0);
    } else {
        Actor_anim_step_pose(actor);
    }
    Actor_pose_build_yxz((u8 *)actor);
}
