#include "common.h"
#include "nearobj.h"
#include "psyq/libgte.h"
#include "ps1ptr.h"
#include "ps1ops.h"
#include "plwork.h"
#include "psyq/libc.h"

typedef void ObjFn(u8 *rec);
s32 Effect_radial_check_gate(u8 *rec);
void Sound_queue_command(u16 id, s32 word_a, s32 word_b);

extern u32 Effect_scale_phase_handlers[]; /* per record byte, PS1 code address of its handler */

/* Dispatches effect kind 0x88 by the phase byte at +8.
 * Effect_step_main_pool selects this entry in Effect_kind_handlers. Effect_scale_phase_handlers leads to
 * the scale-effect setup, timed update, draw and release handlers. */
void Effect_88_dispatch(u8 *effect) {
    PS1_FN(ObjFn, Effect_scale_phase_handlers[effect[8]])(effect); /* PS1-layout: the byte 8 of the record */
}

/* Initializes the effect record from its kind and mode bytes.
 * Sets motion, color, matrix and scale, with optional spray or child spawns;
 * advances state and emits the distance-gated sound when appropriate. */
#ifdef NON_MATCHING
#include "stgpos.h"
/* FUNCTIONAL: initializes the scale effect or its special spray variant. 71 differing lines (score 3948), 868 / 848 B: gcc
 * cross-jumps the identical tails of cases 4/5/6 and of the 0x80 arm, which the original keeps apart, and the child position
 * goes through an eight-byte stack temporary (parent and child records may overlap; docs/hard/hard-m7-cgen1g.md).
 * Equivalence test: src/pc/functest/Effect_scale_start.c. */
void Effect_scale_spray_init(u8 *rec);
void StgFx_spray(void *pos, u32 count, u32 odds, u32 row);
void func_8002F9C4(u8 *rec, u8 *mode);
u8 *func_80031618(void);
void Camera_set_shake_offset(s32 power);
s32 Map_ground_height(s16 *pos);
s32 Math_distance_3s16(s16 *a, s16 *b);
s32 func_8001A050(s32 id, StgPos *pos);
extern s16 D_800B51C4[];
/* PS1-layout: 0x48-byte effect records, state bytes +0..C, matrix +18,
 * position +38, scale +3E, colour +40 and velocity halfwords +44/+46. */
void Effect_scale_start(u8 *rec) {
    s32 mode, entry;
    /* PS1-layout: effect record: state bytes +0..C; matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46; radial base +1C..21, angles +28, counters +38. */
    if (rec[3] == 0xFF) {
        /* PS1-layout: effect record: state bytes +0..C; matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46; radial base +1C..21, angles +28, counters +38. */
        rec[0] = 3;
        *(u32 *)(rec + 0x18) = 0x2C808080;
        rec[8] = 3;
        *(u32 *)(rec + 0x1C) = *(u32 *)(rec + 0x38);
        *(u16 *)(rec + 0x20) = *(u16 *)(rec + 0x3C);
        Effect_scale_spray_init(rec);
        StgFx_spray(rec + 0x38, 3, 0x40404040, 1);
        return;
    }
    /* PS1-layout: effect record: state bytes +0..C; matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46; radial base +1C..21, angles +28, counters +38. */
    if (rec[3] == 0xFE) { rec[0xC] = 0; rec[3] = 0xC2; }
    else rec[0xC] = 1;
    rec[0] |= 2;
    mode = rec[3] & 15;
    {
        s16 *vel = (s16 *)(rec + 0x44); /* PS1-layout: effect velocity halfword +0x44, acceleration +0x46. */
        switch (mode) {
        case 0:
        default:
            vel[0] = 55;
            vel[1] = -5;
            *(u32 *)(rec + 0x40) = 0x02808080; /* PS1-layout: effect color word +0x40. */
            break;
        case 1:
            vel[0] = 55;
            vel[1] = -5;
            *(u32 *)(rec + 0x40) = 0x02808080; /* PS1-layout: effect color word +0x40. */
            break;
        case 2:
            vel[0] = 70;
            vel[1] = -5;
            *(u32 *)(rec + 0x40) = 0x02808080; /* PS1-layout: effect color word +0x40. */
            break;
        case 4:
            vel[0] = 140;
            vel[1] = -5;
            *(u32 *)(rec + 0x40) = 0x02808080; /* PS1-layout: effect color word +0x40. */
            break;
        case 5:
            vel[0] = 174;
            vel[1] = -6;
            *(u32 *)(rec + 0x40) = 0x02808080; /* PS1-layout: effect color word +0x40. */
            break;
        case 6:
            vel[0] = 280;
            vel[1] = 0;
            *(u32 *)(rec + 0x40) = 0x02808080; /* PS1-layout: effect color word +0x40. */
            break;
        }
    }
    rec[0xA] = 0;
    *(s16 *)(rec + 0x3E) = 0;
    /* PS1-layout: the matrix at +0x18 set to the identity as words, then its diagonal set to the scale (+0x3E, just cleared). */
    ((u32 *)(rec + 0x18))[0] = 0x1000;
    ((u32 *)(rec + 0x18))[1] = 0;
    ((u32 *)(rec + 0x18))[2] = 0x1000;
    ((u32 *)(rec + 0x18))[3] = 0;
    ((u32 *)(rec + 0x18))[4] = 0x1000;
    ((u32 *)(rec + 0x18))[5] = 0;
    ((u32 *)(rec + 0x18))[6] = 0;
    ((u32 *)(rec + 0x18))[7] = 0;
    *(s16 *)(rec + 0x18) = *(s16 *)(rec + 0x20) = *(s16 *)(rec + 0x28) = 0;
    if (rec[3] & 0x80) {
        entry = 0;
        func_8002F9C4(rec, (u8 *)&entry);
    } else if (rec[3] & 0x20) { /* PS1-layout: kind byte +3 */
        entry = 2;
        func_8002F9C4(rec, (u8 *)&entry);
        Camera_set_shake_offset(30);
        {
            u8 *child = func_80031618();
            u32 position[2]; /* both source words are read before either store: the records may overlap */
            if (child != 0) {
                child[0] = 5; child[2] = 0x80; child[3] = 5;
                memcpy(position, rec + 0x38, 8); /* PS1-layout: parent position +0x38 */
                memcpy(child + 0x38, position, 8); /* PS1-layout: child position +0x38 */
            }
        }
        {
            u8 *child = func_80031618();
            u32 position[2]; /* both source words are read before either store: the records may overlap */
            if (child != 0) {
                child[0] = 5; child[2] = 0x80; child[3] = 6;
                memcpy(position, rec + 0x38, 8); /* PS1-layout: parent position +0x38 */
                memcpy(child + 0x38, position, 8); /* PS1-layout: child position +0x38 */
            }
        }
    } else {
        switch (rec[3] & 15) { /* PS1-layout: kind byte +3 */
        case 4:
            entry = 4;
            break;
        case 5:
            entry = 5;
            break;
        case 6:
            entry = 6;
            break;
        default:
            /* PS1-layout: position +0x38, y +0x3A; modular difference as on the PS1 (no signed overflow). */
            if ((s32)((u32)Map_ground_height((s16 *)(rec + 0x38)) - (u32)*(s16 *)(rec + 0x3A)) < 30)
                entry = 0;
            else
                entry = 1;
            break;
        }
        func_8002F9C4(rec, (u8 *)&entry);
    }
    /* PS1-layout: effect record: state bytes +0..C; matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46; radial base +1C..21, angles +28, counters +38. */
    rec[0xB] = 0;
    rec[8]++;
    Math_distance_3s16((s16 *)(rec + 0x38), D_800B51C4);
    if ((s8)rec[0xC] != 0) func_8001A050(0xA1, (StgPos *)(rec + 0x38));
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80047318", Effect_scale_start);
#endif

extern u32 Effect_scale_substate_handlers[]; /* per record byte, PS1 code address of its handler */
extern u8 D_800986D8[];

/* Runs the scale effect's substate from byte +9. Queues its positioned
 * shape at half the stored scale, selecting the flag and depth from the
 * effect's mode byte. */
void Effect_scale_draw_step(u8 *effect) {
    PS1_FN(ObjFn, Effect_scale_substate_handlers[effect[9]])(effect); /* PS1-layout */
    if (effect[3] & 0x40) { /* PS1-layout */
        func_800341BC(effect + 0x38 /* PS1-layout */, *(s16 *)(effect + 0x3E) /* PS1-layout */ / 2, 0, 0xA000, effect[1] /* PS1-layout */, D_800986D8, 0x10000008, 0, 0x80); /* PS1-layout */
    } else if (effect[3] == 6) { /* PS1-layout */
        func_800341BC(effect + 0x38 /* PS1-layout */, *(s16 *)(effect + 0x3E) /* PS1-layout */ / 2, 0, 0xC000, effect[1] /* PS1-layout */, D_800986D8, 0x30000000, 0, 0x80); /* PS1-layout */
    } else {
        func_800341BC(effect + 0x38 /* PS1-layout */, *(s16 *)(effect + 0x3E) /* PS1-layout */ / 2, 0, 0xC000, effect[1] /* PS1-layout */, D_800986D8, 0x10000008, 0, 0x80); /* PS1-layout */
    }
}

/* Steps the effect record dispatched by Effect_scale_draw_step through Effect_scale_substate_handlers.
 * Updates scale/velocity, grey colour and state bytes, rebuilds its matrix
 * and calls RotMatrixY. Effect kind unknown. */
/* Scale/fade effect with a rotation matrix and paired speed/acceleration. */
typedef struct {
    s16 speed, accel;
} ScaleMotion;
PS1_LAYOUT(ScaleMotion, 4);
typedef struct ScaleFadeRecord {
    u8 pad0[3], mode;
    u8 pad4[4], state, pad9, fade, angle;
    u8 padC[0xC];
    MATRIX mat;
    u8 pad38[6];
    s16 scale;
    u32 colour;
    ScaleMotion motion;
} ScaleFadeRecord;
PS1_LAYOUT(ScaleFadeRecord, 0x48);
/* FAKEMATCH(ps1-split, edited body): the matrix reset is word stores over halfword pairs through PS1_SET_HALF_PAIR_WORD, the last over m[2][2] and the MATRIX padding at +0x12 through PS1_SET_MATRIX_PAD_WORD (R1, user 2026-11-19; as St17_transform_18_model_points); functest Effect_scale_step_fade */
void Effect_scale_step_fade(ScaleFadeRecord *fx) {
    ScaleMotion *motion = &fx->motion;
    s32 mode = fx->mode & 0xF;
    s32 grey;
    u32 colour;

    switch (mode) {
    default:
    case 0:
    case 3:
        motion->speed = (u16)motion->speed + (u16)motion->accel;
        fx->scale = (u16)fx->scale + (u16)motion->speed;
        if (motion->speed <= 0) {
            if (fx->scale < 100) {
                fx->scale = 0;
                fx->state++;
            }
            motion->accel = 0;
            motion->speed = -10;
            if (fx->scale >= 0x100) {
                grey = 0x80;
            } else {
                grey = fx->scale - 100;
            }
        } else {
            grey = 0x80;
        }
        colour = (u32)grey;
        fx->colour = 0x02000000 | colour | (colour << 8) | (colour << 16);
        break;
    case 1:
        motion->speed = (u16)motion->speed + (u16)motion->accel;
        fx->scale = (u16)fx->scale + (u16)motion->speed;
        if (fx->scale < 0) {
            fx->scale = 0;
            fx->state++;
        }
        if (motion->speed <= 0 && fx->scale < 0x100) {
            grey = fx->scale >> 1;
        } else {
            grey = 0x80;
        }
        colour = (u32)grey;
        fx->colour = 0x02000000 | colour | (colour << 8) | (colour << 16);
        break;
    case 2:
        motion->speed = (u16)motion->speed + (u16)motion->accel;
        fx->scale = (u16)fx->scale + (u16)motion->speed;
        if (motion->speed <= 0) {
            fx->scale = 0;
            fx->state++;
        }
        if (fx->scale >= 0x10F) {
            fx->fade += 14;
            grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
        } else {
            grey = 0x80;
        }
        colour = (u32)grey;
        fx->colour = 0x02000000 | colour | (colour << 8) | (colour << 16);
        break;
    case 4:
        motion->speed = (u16)motion->speed + (u16)motion->accel;
        fx->scale = (u16)fx->scale + (u16)motion->speed;
        if (motion->speed <= 0) {
            if (fx->scale < 100) {
                fx->scale = 0;
                fx->state++;
            }
            motion->accel = 0;
            motion->speed = -20;
            if (fx->scale > 0x400) {
                grey = 0x80;
            } else {
                grey = fx->scale >> 3;
            }
        } else {
            grey = 0x80;
        }
        colour = (u32)grey;
        fx->colour = 0x02000000 | colour | (colour << 8) | (colour << 16);
        break;
    case 5:
        motion->speed = (u16)motion->speed + (u16)motion->accel;
        fx->scale = (u16)fx->scale + (u16)motion->speed;
        if (motion->speed < 0x82)
            fx->fade++;
        if (fx->fade >= 8) {
            fx->fade = 8;
            fx->state++;
        }
        grey = (8 - fx->fade) * 16;
        colour = (u32)grey;
        fx->colour = 0x02000000 | colour | (colour << 8) | (colour << 16);
        break;
    case 6:
        motion->speed = (u16)motion->speed + (u16)motion->accel;
        fx->scale = (u16)fx->scale + (u16)motion->speed;
        if (fx->scale > 0x800) {
            fx->fade += 10;
            grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
        } else {
            grey = 0x80;
        }
        colour = (u32)grey;
        fx->colour = 0x02000000 | colour | (colour << 8) | (colour << 16);
        if (grey == 0) {
            fx->scale = 0;
            fx->state++;
        }
        break;
    }
    PS1_SET_HALF_PAIR_WORD(fx->mat.m[0][0], fx->mat.m[0][1], 0x1000);
    PS1_SET_HALF_PAIR_WORD(fx->mat.m[1][1], fx->mat.m[1][2], 0x1000);
    PS1_SET_MATRIX_PAD_WORD(fx->mat, 0x1000);
    PS1_SET_HALF_PAIR_WORD(fx->mat.m[0][2], fx->mat.m[1][0], 0);
    PS1_SET_HALF_PAIR_WORD(fx->mat.m[2][0], fx->mat.m[2][1], 0);
    fx->mat.t[0] = 0;
    fx->mat.t[1] = 0;
    fx->mat.t[2] = 0;
    fx->mat.m[0][0] = fx->mat.m[1][1] = fx->mat.m[2][2] = fx->scale;
    fx->angle++;
    RotMatrixY((s32)fx->angle * 128, &fx->mat);
}

/* Entry 1 of Effect_scale_substate_handlers, the scale effect's per-state handlers (index +9, called by Effect_scale_draw_step): an empty state. */
void Effect_scale_noop_substate_1(void) {
}

/* Entry 2 of Effect_scale_substate_handlers: an empty state like entry 1. */
void Effect_scale_noop_substate_2(void) {
}

void func_80031988(u8 *rec);

/* Releases effect kind 0x88 during phase 2.
 * Returns its 0x48-byte record to the pool. */
void Effect_scale_release(u8 *effect) {
    func_80031988(effect);
}

/* The distance between two points of three halfwords each: SquareRoot0 of the sum of the squared differences. */
s32 Math_distance_3s16(s16 *a, s16 *b) {
    s32 dx = a[0] - b[0];
    s32 dy = a[1] - b[1];
    s32 dz = a[2] - b[2];

    return SquareRoot0(dx * dx + dy * dy + dz * dz);
}

void Effect_scale_spray_step(u8 *rec);

/* Phase 3 of the scale effect. Advances the spray variant's row timer
 * and releases its record when the timing table ends. */
void Effect_scale_spray_phase(u8 *effect) {
    Effect_scale_spray_step(effect);
}

extern u8 D_8008A6CC[], Effect_scale_spray_row_ticks[], D_8008A6CE[], D_8008A6CF[]; /* not $gp in the asm: [] */
extern u32 D_8008A6C8[];

/* Initializes the scale effect's spray variant from row 0 of D_8008A6C8.
 * Sets the row index, countdown, word at +0x14, bytes +0x22 and +0x23
 * and halfword +0x24 before the caller emits the spray. */
void Effect_scale_spray_init(u8 *effect) {
    /* PS1-layout: row +0x09, countdown +0x0A, word +0x14, bytes +0x22 and +0x23, halfword +0x24. */
    effect[9] = 0;
    effect[0xA] = Effect_scale_spray_row_ticks[0];
    *(u32 *)(effect + 0x14) = D_8008A6C8[0];
    effect[0x22] = D_8008A6CE[0];
    effect[0x23] = D_8008A6CF[0];
    *(u16 *)(effect + 0x24) = D_8008A6CC[0];
}

/* Counts down the spray phase and loads the next 8-byte row when due.
 * A zero row duration frees the effect record. The row index stays in u8
 * to retain the asm mask (s32 or u32 removes it, 14 differing lines, 196 to 192 B). */
void Effect_scale_spray_step(u8 *effect) {
    u8 step;

    /* PS1-layout: the record's count +0xA, row +9, word +0x14, bytes +0x22, +0x23, halfword +0x24 */
    /* codegen: `step * 8` is written out at each use; one `s32 i = step * 8` local sends the table reads through $a1 and adds a move (10 differing lines, same 196 B) */
    effect[0xA]--;
    if (effect[0xA] == 0) {
        step = effect[9] + 1; /* PS1-layout */
        effect[9] = step; /* PS1-layout */
        effect[0xA] = Effect_scale_spray_row_ticks[step * 8]; /* PS1-layout */
        if (effect[0xA] == 0) { /* PS1-layout */
            func_80031988(effect);
            return;
        }
        *(u32 *)(effect + 0x14) = *(u32 *)((u8 *)D_8008A6C8 + step * 8); /* PS1-layout */
        effect[0x22] = D_8008A6CE[step * 8]; /* PS1-layout */
        effect[0x23] = D_8008A6CF[step * 8]; /* PS1-layout */
        *(u16 *)(effect + 0x24) = D_8008A6CC[step * 8]; /* PS1-layout */
    }
}

extern u32 Effect_radial_handlers[]; /* per record byte, PS1 code address of its handler */

/* Dispatches effect kind 0x89 by the phase byte at +8.
 * The three entries in Effect_radial_handlers initialize, draw and release the
 * eight-arm radial effect. */
void Effect_radial_dispatch(u8 *effect) {
    PS1_FN(ObjFn, Effect_radial_handlers[effect[8]])(effect); /* PS1-layout: the byte 8 of the record */
}

/* Eight yaw angles (12-bit) and the slot number of each, at byte 0x28 of the record. */
typedef struct {
    u16 yaw[8];
    u16 slot[8];
} YawSlots;
PS1_LAYOUT(YawSlots, 0x20);

/* After the effect gate opens, initializes eight radial arm slots.
 * Randomizes each yaw to the side of the player selected by byte +3,
 * requests sound 0x8D and advances to Effect_draw_radial_lines. */
void Effect_radial_init(u8 *effect) {
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    YawSlots *arms = (YawSlots *)(effect + 0x28); /* PS1-layout */
    u8 arm; /* NEEDED: the asm shows the width: andi 0xFF after each increment (u32/s32 gives 216 B) */

    /* NEEDED (u8): the asm masks the call's result with andi 0xFF before the test */
    if (!(u8)Effect_radial_check_gate(effect)) {
        effect[6] |= 0x20; /* PS1-layout */
        for (arm = 0; arm < 8; arm++) {
            arms->slot[arm] = arm;
            if (effect[3] != 0) { /* PS1-layout */
                arms->yaw[arm] = ((u16)player->rot.y + 0x80 + (rand() & 0xFF)) & 0xFFF; /* NEEDED (& 0xFF): the asm masks rand()'s low byte; without it 236 B */
            } else {
                arms->yaw[arm] = (player->rot.y + (-0x100 + (rand() & 0xFF))) & 0xFFF; /* NEEDED (& 0xFF): same as the branch above */
            }
        }
        Sound_queue_command(0x8D, 0, 0);
        effect[8] = 1; /* PS1-layout */
    }
}

u32 *Effect_take_line_primitive(void);
extern s16 D_800B55B0[], D_800B55B2[], D_800B55B4[], D_800B55C8[], D_800B55CA[], D_800B55CC[];
typedef struct { u16 angle[8], counter[8]; } RadialArmState;
PS1_LAYOUT(RadialArmState, 0x20);
/* Updates eight radial arms during effect step 1, using the player attachment and heading.
 * Once the effect gate accepts the record, draws randomized line segments through the
 * primitive allocator and requests sound 0x8D. */
void Effect_draw_radial_lines(u8 *rec) {
    u8 arm; /* NEEDED: the asm masks both indices with `andi 0xff` (arm in s5, segment) at each loop test and index. */
    u8 segment; /* the same `andi 0xff` before each `slti`/index. */
    u16 radial_step; /* function scope: the asm spills it to sp+0x20 (`sh`/`lhu`), below the arm pointer's sp+0x28. */
    RadialArmState *arms = (RadialArmState *)(rec + 0x28); /* PS1-layout: angle/counter state. */
    if ((u8)Effect_radial_check_gate(rec)) return;
    /* PS1-layout: base position at +1C, selected from the player attachment. */
    if (rec[3]) {
        /* PS1-layout: effect record: state bytes +0..C; matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46; radial base +1C..21, angles +28, counters +38. */
        *(u16 *)(rec + 0x1C) = D_800B55B0[0];
        *(u16 *)(rec + 0x1E) = D_800B55B2[0];
        *(u16 *)(rec + 0x20) = D_800B55B4[0];
    } else {
        /* PS1-layout: effect record: state bytes +0..C; matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46; radial base +1C..21, angles +28, counters +38. */
        *(u16 *)(rec + 0x1C) = D_800B55C8[0];
        *(u16 *)(rec + 0x1E) = D_800B55CA[0];
        *(u16 *)(rec + 0x20) = D_800B55CC[0];
    }
    for (arm = 0; arm < 8; arm++) {
        u8 previous_segment_drawn = 0;
        u16 radius = 5; /* The asm masks radius to 16 bits before every trig product. */
        s32 phase = 0;
        u16 amplitude;
        radial_step = (rand() & 7) | 16;
        amplitude = (rand() & 63) + 40;
        arms->counter[arm]++;
        if ((s16)arms->counter[arm] >= 8) arms->counter[arm] = 0;
        /* PS1-layout: effect record: state bytes +0..C; matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46; radial base +1C..21, angles +28, counters +38. */
        /* The asm calls rand() before it loads rot.y: written inline (either operand order) it builds 924-932 B (185/205).
         * NEEDED (& 255): the asm's `andi 0xff` of rand(); without it 924 B (6 lines) / 1 line. */
        if (rec[3]) {
            s32 jitter = rand() & 255;
            arms->angle[arm] = (((PL_WORK *)D_800B51B0)->rot.y + 0x80 + jitter) & 0xFFF;
        } else {
            s32 jitter = rand() & 255; /* NEEDED (& 255): the same `andi 0xff`; without it 1 line. */
            arms->angle[arm] = (((PL_WORK *)D_800B51B0)->rot.y - 0x100 + jitter) & 0xFFF;
        }
        for (segment = 0; segment < (s16)arms->counter[arm] * 2; segment++) {
            SVECTOR start, end;
            /* PS1-layout: effect record: state bytes +0..C; matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46; radial base +1C..21, angles +28, counters +38. */
            start.vx = *(u16 *)(rec + 0x1C) + (rsin(arms->angle[arm]) * radius >> 12);
            start.vz = *(u16 *)(rec + 0x20) + (rcos(arms->angle[arm]) * radius >> 12);
            /* NEEDED ((u16) wraps on vy): the asm truncates before the store; without them 6 lines / 932 B. */
            start.vy = (u16)(*(u16 *)(rec + 0x1E) - ((rsin(phase) * amplitude >> 12) - 16));
            radius += radial_step;
            phase = (segment + 1) * 64;
            end.vx = *(u16 *)(rec + 0x1C) + (rsin(arms->angle[arm]) * radius >> 12);
            end.vz = *(u16 *)(rec + 0x20) + (rcos(arms->angle[arm]) * radius >> 12);
            /* NEEDED ((u16)): as start.vy; without it 10 lines / 932 B. */
            end.vy = (u16)(*(u16 *)(rec + 0x1E) - ((rsin(phase) * amplitude >> 12) - 16));
            if (rand() & 1) {
                u32 *packet = Effect_take_line_primitive();
                packet[0] = ((u32)(s32)start.vy << 16) + (u32)(s32)start.vx;
                packet[1] = 0x52104080;
                packet[2] = ((u32)(s32)end.vy << 16) + (u32)(s32)end.vx;
                packet[3] = previous_segment_drawn ? 0x104080 : 0x10101;
                packet[4] = ((u32)(s32)start.vz << 16) + (u32)(s32)end.vz;
                packet[6] = 0xE1000020;
                previous_segment_drawn = 1;
            } else previous_segment_drawn = 0;
        }
    }
    Sound_queue_command(0x8D, 0, 0);
}

/* Ends the radial effect after the gate sends it to phase 2.
 * Requests sound 0x8F and releases the record to the effect pool. */
void Effect_radial_release(u8 *effect) {
    Sound_queue_command(0x8F, 0, 0);
    effect[0] = 0; /* PS1-layout: clear the effect kind at +0 before release. */
    func_80031988(effect);
}

extern u8 D_800B51B9[];
extern u16 D_800B52CC[], D_800B52D8[], D_800B52DA[]; /* unsized: addressed with lui, outside the gp window */

/* Tests whether the radial setup or draw should be skipped this frame.
 * Lets it run when the selected mask overlaps but its opposite is clear.
 * Losing the selected mask or player state 3 sends the record to release. */
s32 Effect_radial_check_gate(u8 *effect) {
    u32 active_bits;

    if (D_800B51B9[0] == 3) {
        if (effect[3] != 0) { /* PS1-layout: record bytes +3 and +8 */
            active_bits = D_800B52CC[0];
            if ((D_800B52DA[0] & active_bits) != 0) {
                if ((D_800B52D8[0] & active_bits) != 0) {
                    return 1;
                }
                goto zero; /* a shared `return 0` after the set-up path; adjacent `return 1` / `return 0` fold into an sltu */
            }
        } else {
            active_bits = D_800B52CC[0];
            if ((D_800B52D8[0] & active_bits) != 0) {
                if ((D_800B52DA[0] & active_bits) != 0) {
                    return 1;
                }
                goto zero;
            }
        }
    }
    effect[8] = 2; /* PS1-layout */
    return 1;
zero:
    return 0;
}

extern u32 Effect_8A_handlers[]; /* per record byte, PS1 code address of its handler */

/* Runs the current phase of effect kind 0x8A.
 * Effect_step_main_pool selects this dispatcher from Effect_kind_handlers by kind.
 * Byte 8 then selects initialization, row timing or release. */
void Effect_8A_dispatch(u8 *effect) {
    PS1_FN(ObjFn, Effect_8A_handlers[effect[8]])(effect); /* PS1-layout: the byte 8 of the record */
}

extern u16 D_8008A730[], D_8008A732[], D_8008A748[], D_8008A74A[]; /* halfword pairs of 6-byte rows, indexed by the record's byte +0xD */
extern u8 Effect_8A_row_ticks_0[], Effect_8A_row_ticks_1[]; /* the byte at +4 of the same rows: how many ticks the row lasts (0x80 ends the list) */

/* Sets up effect 0x8A and loads the first timed row.
 * The variant byte picks the row list. The first row supplies a duration
 * and a pair of packet bytes before Effect_8A_step_rows takes over. */
void Effect_8A_init_rows(u8 *effect) {
    /* PS1-layout: the record's bytes +0, +3, +8, +0xB..+0xE, +0x22, +0x23, the halfword +0x24 and the words +0x14, +0x18 */
    *(u16 *)&effect[0x24] = 0x20;
    *(s8 *)&effect[0xC] = -0x80;
    *(u32 *)&effect[0x14] = 0x3D48002C;
    *(u32 *)&effect[0x18] = 0x2EC06060;
    effect[0xD] = 0;
    effect[0] |= 0x22;
    if (effect[3] != 0) {
        effect[0xE] = Effect_8A_row_ticks_1[0]; /* PS1-layout */
        effect[0x22] = D_8008A748[(s8)effect[0xD] * 3]; /* PS1-layout */
        effect[0x23] = D_8008A74A[(s8)effect[0xD] * 3]; /* PS1-layout */
    } else {
        effect[0xE] = Effect_8A_row_ticks_0[0]; /* PS1-layout */
        effect[0x22] = D_8008A730[(s8)effect[0xD] * 3]; /* PS1-layout */
        effect[0x23] = D_8008A732[(s8)effect[0xD] * 3]; /* PS1-layout */
    }
    effect[8] = 1; /* PS1-layout */
    effect[0xB] = 0; /* PS1-layout */
}

/* Counts down the current row, then advances to the next row of the
 * selected variant and applies its two packet bytes. The alternate list
 * also expands the halfword at +0x24. Duration 0x80 advances to release. */
void Effect_8A_step_rows(u8 *effect) {
    /* PS1-layout: the record's bytes +3, +8, +0xD, +0xE, +0x22, +0x23 and the halfword +0x24 */
    s8 row_ticks = effect[0xE] - 1; /* a signed byte: as s32 the function is 312 B against 320 (10 differing lines) */

    effect[0xE] = row_ticks; /* PS1-layout */
    if (row_ticks == 0) {
        if (effect[3] != 0) { /* PS1-layout */
            *(u16 *)&effect[0x24] += 8; /* PS1-layout */
            effect[0xD]++; /* PS1-layout */
            effect[0xE] = Effect_8A_row_ticks_1[(s8)effect[0xD] * 6]; /* PS1-layout */
            effect[0x22] = D_8008A748[(s8)effect[0xD] * 3]; /* PS1-layout */
            effect[0x23] = D_8008A74A[(s8)effect[0xD] * 3]; /* PS1-layout */
        } else {
            effect[0xD]++; /* PS1-layout */
            effect[0xE] = Effect_8A_row_ticks_0[(s8)effect[0xD] * 6]; /* PS1-layout */
            effect[0x22] = D_8008A730[(s8)effect[0xD] * 3]; /* PS1-layout */
            effect[0x23] = D_8008A732[(s8)effect[0xD] * 3]; /* PS1-layout */
        }
    }
    if (effect[0xE] == 0x80) { /* PS1-layout */
        effect[8] = 2; /* PS1-layout */
    }
}

/* Releases effect 0x8A after the row list ends.
 * func_80031988 returns its slot to the 0x48-byte effect pool. */
void Effect_8A_release(u8 *effect) {
    func_80031988(effect);
}
