#include "common.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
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
extern u32 St17_timed_model_animation_phases[];
void St17_dispatch_timed_model_animation_phase(ObjHdr *hdr);
void Stg_particle_start(StgRec *obj);
void St17_defer_record_48_free_532C(StgRec *rec);
extern u32 St17_particle_states[];
void Stg_particle_emitter_run(ObjHdr *h);
u8 *Pool_take_class40_actor(void);
void Pool_defer_class40_free(u8 *rec);

/* The 9-row work record installed at +0x88 by St17_alloc_kind_effect. */
typedef struct {
    u8 mode;
    u8 pad01[2];
    u8 age[9];
    u8 pad0C[6];
    u16 tick;
    u8 pad14[4];
    u8 rows[9][0x80]; /* Eight 0x10-byte entries per row. */
} St17EffectRowCounters;
PS1_LAYOUT(St17EffectRowCounters, 0x498);
STATIC_ASSERT(STG_OFF(St17EffectRowCounters, tick) == 0x12, st17_effect_rows_tick_off);

/* Makes a pool object (Pool_take_class40_actor) of the given kind (0..3; any other frees it again and returns 0): sets its header, the colour word f9C
 * and the mode bytes of the sub-record at +0x88, then fills that sub-record's rows (row count at sub f02, 9 for every kind) of 8 entries
 * of 16 bytes: each entry's word is an address in the table base. Kind 0 gives every row its own offset into base, the other kinds give row i
 * base + i * 8. Returns the object's PS1 address. */
s32 St17_alloc_kind_effect(StgRec *record, s32 kind, void *base) {
    StgRec *obj;
    StgRec *sub;
    u8 i; /* stays u8 (the asm masks it with andi 0xFF at each use): u32 or s32 changes 106-108 lines, 748 -> 712 B */
    u8 j; /* stays u8 (the asm masks it with andi 0xFF before each use, e.g. at 0x80105BB4 and 0x80105C90): u32 or s32 changes 105 lines, 748 -> 724 B */
    StgSpark *e;
    s8 type = kind; /* a narrow copy of kind: the original keeps it in its own register (s2); an s32 changes 61 lines, 748 -> 716 B */

    obj = (StgRec *)Pool_take_class40_actor();
    if (obj == NULL) {
        return 0;
    }
    obj->f00 = 1;
    obj->f02 = 3;
    obj->f04 = 0;
    obj->f03 = type;
    STG_SET_BYTE_QUAD(obj->f0C, obj->f0D, obj->f0E, obj->f0F, 0, 0, 0, 0);
    obj->f10 = 0;
    obj->f06 |= 0x20;
    sub = (StgRec *)((u8 *)obj + 0x88); /* PS1-layout */
    switch (type) {
    case 0:
        obj->f9C = 0x2E404040;
        sub->f00 = 0;
        sub->f0E = 1;
        sub->f02 = 9;
        break;
    case 1:
        obj->f9C = 0x2E404040;
        sub->f00 = 3;
        sub->f0E = 1;
        sub->f02 = 9;
        break;
    case 2:
        sub->f00 = 4;
        sub->f0E = 2;
        obj->f9C = 0x2E808080;
        sub->f02 = 9;
        break;
    case 3:
        /* store order kept for the match: f9C first, as in cases 0 and 1, changes 4 lines */
        sub->f00 = 5;
        obj->f9C = 0x2E808080;
        sub->f0E = 3;
        sub->f02 = 9;
        break;
    default:
        Pool_defer_class40_free((u8 *)obj);
        return 0;
    }
    STG_SET_BYTE_PAIR(sub->f0C, sub->f0D, 0xff, 0x3);
    sub->f01 = record->f01; /* store order kept for the match: storing f12 first changes 14 lines */
    ((St17EffectRowCounters *)sub)->tick = 0;
    if (type == 0) {
        /* sub->f02 is read again at every test (the asm reloads it): a cached local changes 39 lines, 748 -> 732 B */
        for (i = 0; i < sub->f02; i++) {
            ((u8 *)sub + i)[3] = 7; /* PS1-layout */
            for (j = 0; j < 8; j++) {
                e = (StgSpark *)((u8 *)sub + 0x18 + i * 0x80 + j * 0x10); /* PS1-layout */
                switch (i) {
                case 0:
                    e->src = PS1_A(base) + 0x10;
                    break;
                case 3:
                    e->src = PS1_A(base) + 0x70;
                    break;
                case 6:
                    e->src = PS1_A(base) + 0x78;
                    break;
                case 1:
                    e->src = PS1_A(base);
                    break;
                case 4:
                    e->src = PS1_A(base) + 0x50;
                    break;
                case 7:
                    e->src = PS1_A(base) + 0x60;
                    break;
                case 2:
                    e->src = PS1_A(base) + 8;
                    break;
                case 5:
                    e->src = PS1_A(base) + 0x58;
                    break;
                case 8:
                    e->src = PS1_A(base) + 0x68;
                    break;
                }
                e->phase = 0;
                e->step = 0;
                *(u16 *)((u8 *)e + 6) = 0; /* PS1-layout: life, stored unsigned here (the field is s16) */
            }
        }
    } else {
        for (i = 0; i < sub->f02; i++) {
            ((u8 *)sub + i)[3] = 7; /* PS1-layout */
            for (j = 0; j < 8; j++) {
                e = (StgSpark *)((u8 *)sub + 0x18 + i * 0x80 + j * 0x10); /* PS1-layout */
                e->src = PS1_A(base);
                e->phase = 0;
                e->step = 0;
                *(u16 *)((u8 *)e + 6) = 0; /* PS1-layout: life, stored unsigned here (the field is s16) */
            }
            base = (u8 *)base + 8; /* PS1-layout: the next row of the table */
        }
    }
    return PS1_A(obj);
}

/* Stores the low 10 bits of value (value & 0x3FF) as the halfword at +0x94 of the record. Nothing in st17 calls it or
 * lists it, and the record type behind +0x94 is not identified, so the address name stays. */
void func_80105CF8(StgRec *rec, s32 value) {
    *(s16 *)((u8 *)rec + 0x94) = value & 0x3FF; /* PS1-layout */
}

extern u32 St17_effect_row_kinds[];
/* Calls the function whose address is St17_effect_row_kinds[f03] with the record and a pointer to the sub-
 * record at +0x88. */
void St17_effect_rows_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    PS1_FN(StgFn2, St17_effect_row_kinds[obj->f03])(obj, (s32 *)((u8 *)obj + 0x88) /* PS1-layout: the sub-record that starts at f88 */);
}

void St17_step_and_draw_effect_entry(StgRec *groups, s32 group_index, s32 entry_index);

/* Updates the effect rows selected by the actor's low three flag bits.
 * The age of each enabled row determines how many entries it updates. */
void St17_step_selected_effect_rows(StgRec *actor, s32 *group_words) {
    St17EffectRowCounters *groups = (St17EffectRowCounters *)group_words;
    u8 row; /* NEEDED: asm andi 0xff at 80105E78. u32 changes 50 lines (360 B), s32 changes 57 (384 B). */
    u8 entry; /* NEEDED: asm andi 0xff at 80105E44. u32 changes 24 lines, s32 changes 25 (both 388 B). */
    u8 enabled; /* NEEDED: u32 or s32 changes 8 lines and shrinks 392 to 388 B. */
    /* NEEDED (formlint plain variants): local active_entries: u8 -> u32: 5 differing lines, size 392 -> 388 B.
     * local active_entries: u8 -> s32: 6 differing lines, size 392 -> 388 B.
     */
    u8 active_entries;

    enabled = 0;
    for (row = 0; row < 9; row++) {
        switch (row % 3) {
        case 0:
            enabled = actor->f0C & 1; /* NEEDED: caching f0C changes 34 lines. */
            groups->mode = 0;
            break;
        case 1:
            enabled = (actor->f0C >> 1) & 1;
            groups->mode = 1;
            break;
        case 2:
            enabled = (actor->f0C >> 2) & 1;
            groups->mode = 2;
            break;
        }
        if (enabled != 0) {
            active_entries = groups->age[row] >> 3;
            for (entry = 0; entry < active_entries; entry++) {
                St17_step_and_draw_effect_entry((StgRec *)groups, row, entry);
            }
            if (groups->age[row] < 0x40) {
                groups->age[row] = groups->age[row] + 1;
            }
        }
    }
    groups->tick = groups->tick + 1;
}

/* Loops i over 0..8 on the record in sub_words (unused_0 is not used): n = byte (rec + 3 + i) >> 3; calls
 * St17_step_and_draw_effect_entry(rec, i, j) for j in 0..n-1; then adds 1 to that byte if it is below 0x40. After
 * the loop adds 1 to the halfword at rec + 0x12. */
void St17_step_kind_1_effect_rows(StgRec *unused_0, s32 *sub_words) {
    StgRec *rec;
    s32 i;
    s32 j;
    u32 cnt;
    u32 lim; /* matching: lim is a separate copy of cnt (using cnt changes five lines and the size) and i, j are masked with & 0xFF throughout (removing the masks changes 33 lines and the size) */
    u32 v;

    rec = (StgRec *)sub_words;
    i = 0;
    do {
        cnt = *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */ >> 3;
        j = 0;
        if (cnt != 0) {
            lim = cnt;
            do {
                St17_step_and_draw_effect_entry(rec, i & 0xFF, j & 0xFF);
                j += 1;
            } while ((u32)(j & 0xFF) < lim);
        }
        v = *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */;
        if (v < 0x40) {
            *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */ = v + 1;
        }
        i += 1;
    } while ((u32)(i & 0xFF) < 9);
    ((St17EffectRowCounters *)rec)->tick = ((St17EffectRowCounters *)rec)->tick + 1;
}

/* Loops i over 0..8 on the record in sub_words (unused_0 is not used): n = byte (rec + 3 + i) >> 3; calls
 * St17_step_and_draw_effect_entry(rec, i, j) for j in 0..n-1; then adds 1 to that byte if it is below 0x40. After
 * the loop adds 1 to the halfword at rec + 0x12 (same body as St17_step_kind_1_effect_rows). */
void St17_step_kind_2_effect_rows(StgRec *unused_0, s32 *sub_words) {
    StgRec *rec;
    s32 i;
    s32 j;
    u32 cnt;
    u32 lim; /* matching: lim is a separate copy of cnt (using cnt changes five lines and the size) and i, j are masked with & 0xFF throughout (removing the masks changes 33 lines and the size) */
    u32 v;

    rec = (StgRec *)sub_words;
    i = 0;
    do {
        cnt = *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */ >> 3;
        j = 0;
        if (cnt != 0) {
            lim = cnt;
            do {
                St17_step_and_draw_effect_entry(rec, i & 0xFF, j & 0xFF);
                j += 1;
            } while ((u32)(j & 0xFF) < lim);
        }
        v = *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */;
        if (v < 0x40) {
            *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */ = v + 1;
        }
        i += 1;
    } while ((u32)(i & 0xFF) < 9);
    ((St17EffectRowCounters *)rec)->tick = ((St17EffectRowCounters *)rec)->tick + 1;
}


/* As St17_step_kind_1_effect_rows but with i over 0..6: n = byte (rec + 3 + i) >> 3; calls St17_step_and_draw_effect_entry(rec,
 * i, j) for j in 0..n-1; adds 1 to that byte if it is below 0x40; after the loop adds 1 to the
 * halfword at rec + 0x12. */
void St17_step_kind_3_effect_rows(StgRec *unused_0, s32 *sub_words) {
    StgRec *rec;
    s32 i;
    s32 j;
    u32 cnt;
    u32 lim;
    u32 v;

    rec = (StgRec *)sub_words;
    i = 0;
    do {
        cnt = *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */ >> 3;
        j = 0;
        if (cnt != 0) {
            lim = cnt;
            do {
                St17_step_and_draw_effect_entry(rec, i & 0xFF, j & 0xFF);
                j += 1;
            } while ((u32)(j & 0xFF) < lim);
        }
        v = *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */;
        if (v < 0x40) {
            *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */ = v + 1;
        }
        i += 1;
    } while ((u32)(i & 0xFF) < 7);
    ((St17EffectRowCounters *)rec)->tick = ((St17EffectRowCounters *)rec)->tick + 1;
}

extern u32 St17_glow_spark_motion_handlers[];
extern u32 St17_glow_spark_packet_writers[];

typedef void StgFnSub(void *, s32);

/* With i = group_index & 0xFF, the entry is at groups + i * 0x80 + 0x18 + (entry_index & 0xFF) * 0x10. Calls the
 * function at St17_glow_spark_motion_handlers[signed byte at +0 of groups] with (groups, entry); then, when (halfword at
 * +0xC of groups >> i) & 1 is nonzero, calls the function at St17_glow_spark_packet_writers[signed byte at +0xE] with
 * (entry, word at +0x14). */
void St17_step_and_draw_effect_entry(StgRec *groups, s32 group_index, s32 entry_index) {
    s32 i;
    u8 *sub;

    /* NEEDED (formlint plain variants): mask & 0xFF removed: 1 differing lines.
     */
    i = group_index & 0xFF;
    sub = (u8 *)groups + (((u32)i << 7) + 0x18) + ((entry_index & 0xFF) << 4); /* PS1-layout */
    PS1_FN(StgFn2, St17_glow_spark_motion_handlers[*(s8 *)groups])(groups, (s32 *)sub);
    if ((*(u16 *)((u8 *)groups + 0xC) /* PS1-layout */ >> i) & 1) {
        PS1_FN(StgFnSub, St17_glow_spark_packet_writers[*(s8 *)((u8 *)groups + 0xE) /* PS1-layout */])(sub, *(s32 *)((u8 *)groups + 0x14) /* PS1-layout */);
    }
}

/* Starts the mode-zero glow spark at its source position. The live spark grows
 * by three and fades by one each tick. It drifts down (+Y) while life is at
 * least 0x35 and advances along Z. Expiry restarts the spark. */
void St17_step_slow_growing_glow_spark(StgRec *unused, s32 *spark_words) {
    u32 random;
    /* NEEDED (formlint plain variants): local phase: u8 -> u32: 1 differing lines. local phase: u8
     * -> s32: 1 differing lines.
     */
    u8 phase;
    u16 *drift_y;
    u16 *drift_z;
    StgSpark *spark;

    random = rand();
    spark = (StgSpark *)spark_words;
    phase = spark->phase;
    if (phase == 0) {
        spark->phase = phase + 1;
        spark->life = 0x40 - (random & 7);
        spark->step = 0;
        spark->radius = 0x100 - ((random >> 2) & 7);
        /* NEEDED: caching spark->src changes 6 lines and shrinks 256 -> 252 B. */
        spark->x = PS1_P(StgPos, spark->src)->x;
        spark->y = PS1_P(StgPos, spark->src)->y;
        spark->z = PS1_P(StgPos, spark->src)->z;
        return;
    }
    drift_y = (u16 *)&spark->y;
    drift_z = (u16 *)&spark->z;
    spark->step++;
    spark->life--;
    spark->radius = spark->radius + 3;
    if (spark->life >= 0x35) {
        /* NEEDED: widening the intermediate Y sum changes 3 lines (256 B). */
        *drift_y = (u16)(*drift_y + 8) + ((random >> 4) & 3);
    }
    /* NEEDED: widening the intermediate Z sum changes 7 lines (256 B). */
    *drift_z = (u16)(*drift_z + 0x10) + ((random >> 6) & 7);
    if (spark->life == 0) {
        spark->phase = 0;
    }
}

/* Spark step on the StgSpark in spark_bytes (arg0 not used), r = rand(). When phase is 0: phase++, life
 * = 0x40 - (r & 7), step = 0, f8 = 0x100 - ((r >> 2) & 7), and fA, fC, fE = x, y, z of the
 * StgPos at src; returns. Otherwise: life--, step++, f8 += 3, fA -= 0xC + (r & 7), fC -= 0xC +
 * (((s16)r >> 2) & 7), fE += 0x10 + (((s16)r >> 4) & 7); phase is cleared when life reaches 0. */
void St17_step_glow_spark_rise_neg_x(StgRec *unused, s32 *spark_bytes) {
    u32 r;
    s16 life; /* the decremented life is held across the step increment, as in the original */

    r = rand();
    if (((StgSpark *)spark_bytes)->phase == 0) {
        ((StgSpark *)spark_bytes)->phase++;
        ((StgSpark *)spark_bytes)->life = 0x40 - (r & 7);
        ((StgSpark *)spark_bytes)->step = 0;
        ((StgSpark *)spark_bytes)->radius = 0x100 - ((r >> 2) & 7);
        ((StgSpark *)spark_bytes)->x = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->x;
        ((StgSpark *)spark_bytes)->y = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->y;
        ((StgSpark *)spark_bytes)->z = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->z;
        return;
    }
    life = (u16)((StgSpark *)spark_bytes)->life - 1;
    ((StgSpark *)spark_bytes)->step = ((StgSpark *)spark_bytes)->step + 1;
    ((StgSpark *)spark_bytes)->life = life;
    ((StgSpark *)spark_bytes)->radius = (u16)((StgSpark *)spark_bytes)->radius + 3;
    ((StgSpark *)spark_bytes)->x = (u16)((StgSpark *)spark_bytes)->x - 0xC - (r & 7);
    ((StgSpark *)spark_bytes)->y = (u16)((StgSpark *)spark_bytes)->y - 0xC - (((s16)r >> 2) & 7);
    ((StgSpark *)spark_bytes)->z = (u16)((StgSpark *)spark_bytes)->z + 0x10 + (((s16)r >> 4) & 7);
    if (((StgSpark *)spark_bytes)->life == 0) {
        ((StgSpark *)spark_bytes)->phase = 0;
    }
}

/* Spark step on the StgSpark in spark_bytes (arg0 not used), r = rand(). When phase is 0: phase++, life
 * = 0x40 - (r & 7), step = 0, f8 = 0x100 - ((r >> 2) & 7), and fA, fC, fE = x, y, z of the
 * StgPos at src; returns. Otherwise: life--, step++, f8 += 3, fA += 0xC + (r & 7), fC -= 0xC +
 * (((s16)r >> 2) & 7), fE += 0x10 + (((s16)r >> 4) & 7); phase is cleared when life reaches 0
 * (like St17_step_glow_spark_rise_neg_x, but X increases instead of decreasing; Y decreases in both). */
void St17_step_glow_spark_rise_pos_x(StgRec *unused, s32 *spark_bytes) {
    u32 r;
    s16 life; /* the decremented life is held across the step increment, as in the original */

    r = rand();
    if (((StgSpark *)spark_bytes)->phase == 0) {
        ((StgSpark *)spark_bytes)->phase++;
        ((StgSpark *)spark_bytes)->life = 0x40 - (r & 7);
        ((StgSpark *)spark_bytes)->step = 0;
        ((StgSpark *)spark_bytes)->radius = 0x100 - ((r >> 2) & 7);
        ((StgSpark *)spark_bytes)->x = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->x;
        ((StgSpark *)spark_bytes)->y = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->y;
        ((StgSpark *)spark_bytes)->z = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->z;
        return;
    }
    life = (u16)((StgSpark *)spark_bytes)->life - 1;
    ((StgSpark *)spark_bytes)->step = ((StgSpark *)spark_bytes)->step + 1;
    ((StgSpark *)spark_bytes)->life = life;
    ((StgSpark *)spark_bytes)->radius = (u16)((StgSpark *)spark_bytes)->radius + 3;
    ((StgSpark *)spark_bytes)->x = (u16)((StgSpark *)spark_bytes)->x + 0xC + (r & 7);
    ((StgSpark *)spark_bytes)->y = (u16)((StgSpark *)spark_bytes)->y - 0xC - (((s16)r >> 2) & 7);
    ((StgSpark *)spark_bytes)->z = (u16)((StgSpark *)spark_bytes)->z + 0x10 + (((s16)r >> 4) & 7);
    if (((StgSpark *)spark_bytes)->life == 0) {
        ((StgSpark *)spark_bytes)->phase = 0;
    }
}

/* Seeds the mode-3 glow spark near its source with random offsets and life.
 * Each live tick grows and drifts the spark until expiry restarts it. */
void St17_step_drifting_glow_spark(StgRec *unused, s32 *spark_bytes) {
    s32 random;

    random = rand();
    if (((StgSpark *)spark_bytes)->phase == 0) {
        ((StgSpark *)spark_bytes)->phase++;
        ((StgSpark *)spark_bytes)->life = 0x40 - (random & 7);
        ((StgSpark *)spark_bytes)->radius = 0x12C - (((s16)random >> 2) & 0x1F);
        ((StgSpark *)spark_bytes)->step = 0;
        ((StgSpark *)spark_bytes)->x = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->x + (((s16)random >> 4) & 0xF);
        ((StgSpark *)spark_bytes)->y = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->y - (((s16)random >> 6) & 0x1F);
        ((StgSpark *)spark_bytes)->z = PS1_P(StgPos, ((StgSpark *)spark_bytes)->src)->z + (((s16)random >> 8) & 0x1F);
        return;
    }
    ((StgSpark *)spark_bytes)->step = ((StgSpark *)spark_bytes)->step + 1;
    ((StgSpark *)spark_bytes)->life--;
    ((StgSpark *)spark_bytes)->radius = (u16)((StgSpark *)spark_bytes)->radius + 3;
    ((StgSpark *)spark_bytes)->x = (u16)((StgSpark *)spark_bytes)->x + 0xA + (((s16)random >> 2) & 7);
    ((StgSpark *)spark_bytes)->y = (u16)((StgSpark *)spark_bytes)->y - 0xA - (((s16)random >> 4) & 7);
    ((StgSpark *)spark_bytes)->z = (u16)((StgSpark *)spark_bytes)->z + 0x2A + (((s16)random >> 6) & 0xF);
    if (((StgSpark *)spark_bytes)->life == 0) {
        ((StgSpark *)spark_bytes)->phase = 0;
    }
}

/* Seeds the mode-4 glow spark at its source X, then grows and drifts it along Y and Z.
 * An expired spark restarts until group tick 0xB5, then enters the hidden phase. */
void St17_step_retiring_glow_spark(StgRec *owner, s32 *spark_words) {
    s16 random16;
    /* NEEDED (formlint plain variants): local phase: u8 -> u32: 5 differing lines, size 328 -> 324
     * B. local phase: u8 -> s32: 5 differing lines, size 328 -> 324 B.
     */
    u8 phase;
    StgSpark *spark;

    random16 = rand(); /* the asm sign-extends the random value to 16 bits (sll/sra 16) before taking bit fields */
    spark = (StgSpark *)spark_words;
    phase = spark->phase;
    if (phase == 0) {
        spark->phase = phase + 1;
        spark->life = 0x40 - (random16 & 7);
        spark->step = 0;
        spark->radius = 0xC8 - ((random16 >> 2) & 0x1F);
        /* NEEDED: caching spark->src changes 10 lines and shrinks 328 -> 320 B. */
        spark->x = PS1_P(StgPos, spark->src)->x;
        spark->y = PS1_P(StgPos, spark->src)->y - ((random16 >> 6) & 0x1F);
        spark->z = PS1_P(StgPos, spark->src)->z - ((random16 >> 8) & 0x1F);
        return;
    }
    if (phase == 1) {
        u16 *drift_y = (u16 *)&spark->y;
        u16 *drift_z = (u16 *)&spark->z;

        spark->step = spark->step + 2;
        spark->life--;
        spark->radius = spark->radius + 2;
        /* NEEDED: signed Y access changes 29 lines (328 B); signed Z changes 25 lines (328 -> 332 B). */
        *drift_y = (u16)(*drift_y - 2) - ((random16 >> 4) & 7);
        *drift_z = (u16)(*drift_z + 0x18) + ((random16 >> 6) & 0xF);
        if (spark->life == 0) {
            if ((s16)((St17EffectRowCounters *)owner)->tick >= 0xB5) {
                spark->phase = 2;
                return;
            }
            spark->phase = 0;
        }
    }
}

/* Steps the mode-5 glow spark. It starts at its source position, grows by four
 * and fades by two per live tick as it rises (-Y) and advances along Z.
 * Expiry restarts it. */
void St17_step_fast_growing_glow_spark(StgRec *unused, s32 *spark_words) {
    u32 random;

    random = rand();
    if (((StgSpark *)spark_words)->phase == 0) {
        ((StgSpark *)spark_words)->phase++;
        ((StgSpark *)spark_words)->life = 0x40 - (random & 7);
        ((StgSpark *)spark_words)->step = 0;
        ((StgSpark *)spark_words)->radius = 0x50 - ((random >> 2) & 0x1F);
        ((StgSpark *)spark_words)->x = PS1_P(StgPos, ((StgSpark *)spark_words)->src)->x;
        ((StgSpark *)spark_words)->y = PS1_P(StgPos, ((StgSpark *)spark_words)->src)->y;
        ((StgSpark *)spark_words)->z = PS1_P(StgPos, ((StgSpark *)spark_words)->src)->z;
        return;
    }
    ((StgSpark *)spark_words)->step = ((StgSpark *)spark_words)->step + 2;
    ((StgSpark *)spark_words)->life--;
    ((StgSpark *)spark_words)->radius = (u16)((StgSpark *)spark_words)->radius + 4;
    ((StgSpark *)spark_words)->y = (u16)((StgSpark *)spark_words)->y - 2 - ((random >> 4) & 7);
    ((StgSpark *)spark_words)->z = (u16)((StgSpark *)spark_words)->z + 0x18;
    if (((StgSpark *)spark_words)->life == 0) {
        ((StgSpark *)spark_words)->phase = 0;
    }
}

u32 *Effect_take_sprite_primitive(void);
/* Fills a sprite packet from Effect_take_sprite_primitive for a spark: word 1 is the color minus step * 0x10101,
 * word 2 the position (fA low, fC high), words 4 and 6 fE and f8, the rest constants. */
void Stg_spark_write_sprite_packet_B524(void *entry, s32 color) {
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

extern u8 St17_glow_spark_texture_u[];

/* A 16-byte effect entry (PS1-layout: only the fields seen). The st17 view only: st02's StgGlowEnt is
 * an unrelated 8-byte record. f04 and f08 stay unnamed (meaning not proven). */
typedef struct {
    u8 pad00[0x4];
    u8 f04;         /* 0x04: the early writer draws only while it is below 2 */
    u8 rgb_decay;   /* 0x05: subtracted from each of R, G and B */
    s16 texture_phase; /* 0x06: >> 2 indexes St17_glow_spark_texture_u */
    u16 f08;        /* 0x08: packet word 6 */
    u16 x;          /* 0x0A: packet XY word, low half */
    s16 y;          /* 0x0C: packet XY word, high half */
    s16 z;          /* 0x0E: packet word 4 */
} StgGlowEnt;
PS1_LAYOUT(StgGlowEnt, 0x10);

/* Fills a glow packet from Effect_take_sprite_primitive(): colour faded by rgb_decay, x | y << 16, z, f08,
 * and four words built from id = St17_glow_spark_texture_u[texture_phase >> 2]. */
void Stg_spark_write_aged_sprite_packet_B524_slot1(void *h, s32 color) {
    StgGlowEnt *glow = (StgGlowEnt *)h;
    u32 id;
    u32 *packet;

    id = St17_glow_spark_texture_u[glow->texture_phase >> 2];
    packet = Effect_take_sprite_primitive();
    packet[1] = color - glow->rgb_decay * 0x10101;
    packet[2] = glow->x | ((u32)glow->y << 16);
    packet[4] = glow->z;
    /* Independent packet fields may be stored in this order (11-01 ruling). */
    packet[3] = id | 0x3D480000;
    packet[5] = (id + 0x1F) | 0x4E0000;
    packet[7] = id | 0x1F00;
    packet[9] = (id + 0x1F) | 0x1F00;
    packet[6] = glow->f08;
    packet[8] = 8;
}

/* Slot 2 of the packet writer table St17_glow_spark_packet_writers: the Stg_spark_write_aged_sprite_packet_B524_slot1 sprite packet (colour aged by rgb_decay, id from St17_glow_spark_texture_u),
 * only while the phase byte f04 < 2 (unsigned). The Stg_spark_write_aged_sprite_packet_early shape, with word 5's constant
 * 0x4E0000 (the ungated writers' value) instead of that family's 0x2E0000. */
void St17_spark_write_aged_sprite_packet_early(void *h, s32 color) {
    StgGlowEnt *glow = (StgGlowEnt *)h;
    u32 id;
    u32 *packet;

    if (glow->f04 < 2U) {
        id = St17_glow_spark_texture_u[glow->texture_phase >> 2];
        packet = Effect_take_sprite_primitive();
        packet[1] = color - glow->rgb_decay * 0x10101;
        packet[2] = glow->x | ((u32)glow->y << 16);
        packet[4] = glow->z;
        /* Independent packet fields may be stored in this order (11-01 ruling). */
        packet[3] = id | 0x3D480000;
        packet[5] = (id + 0x1F) | 0x4E0000;
        packet[7] = id | 0x1F00;
        packet[9] = (id + 0x1F) | 0x1F00;
        packet[6] = glow->f08;
        packet[8] = 8;
    }
}

/* The same packet as Stg_spark_write_aged_sprite_packet_B524_slot1 (an identical second entry in its table). */
void Stg_spark_write_aged_sprite_packet_B524_slot3(void *h, s32 color) {
    StgGlowEnt *glow = (StgGlowEnt *)h;
    u32 id;
    u32 *packet;

    id = St17_glow_spark_texture_u[glow->texture_phase >> 2];
    packet = Effect_take_sprite_primitive();
    packet[1] = color - glow->rgb_decay * 0x10101;
    packet[2] = glow->x | ((u32)glow->y << 16);
    packet[4] = glow->z;
    /* Independent packet fields may be stored in this order (11-01 ruling). */
    packet[3] = id | 0x3D480000;
    packet[5] = (id + 0x1F) | 0x4E0000;
    packet[7] = id | 0x1F00;
    packet[9] = (id + 0x1F) | 0x1F00;
    packet[6] = glow->f08;
    packet[8] = 8;
}
