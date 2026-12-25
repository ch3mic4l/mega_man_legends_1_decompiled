#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "playerpos.h"
#include "actorhit.h"
#include "actorhelpers.h"
#include "psyq/libgte.h"
#include "memmap.h"
#include "gamehelpers.h"
#include "movecheck.h"
#include "plwork.h"

typedef void ObjFn(u8 *rec);

extern u32 StgFx_effect_handlers[]; /* kind 0x80 effect state handlers */

/* Dispatches the kind 0x80 effect using its state byte at +8. The three handlers initialize, step and release the record.
 * The stage object loop reaches this function through Effect_kind_handlers[0x80]. */
void StgFx_dispatch_effect(u8 *rec) {
    PS1_FN(ObjFn, StgFx_effect_handlers[((StgFx *)rec)->f08])(rec);
}

/* The fade effect's rate pair at +0x44 of StgInitRec. StgFx_init_effect picks both from its tables; Stage_fade_step adds `accel` to `speed`
 * and `speed` to the scale f3E every frame, through one pointer to the pair (the asm forms record + 0x44 once and reads both at 0 and 2). */
typedef struct {
    s16 speed; /* +0x44: what the scale f3E changes by every frame */
    s16 accel; /* +0x46: what `speed` changes by every frame */
} StgFxRate;
STATIC_ASSERT(sizeof(StgFxRate) == 4, stgfxrate_size);

typedef struct {
    u8 f00;
    u8 pool_id;
    u8 f02;
    u8 f03;
    u8 pad4[4];
    u8 state;
    u8 f09;
    u8 fade_progress;
    u8 turn_count;
    s8 f0C;
    s8 f0D;
    s8 f0E;
    s8 f0F;
    u8 pad10[0x8];
    s32 f18;
    s32 f1C;
    s32 f20;
    s32 f24;
    s32 f28;
    s32 f2C;
    s32 f30;
    s32 f34;
    StgPos pos;
    u32 colour;
    StgFxRate rate; /* +0x44 */
} StgInitRec; /* PS1-layout: the stage effect record StgFx_init_effect sets up (offsets as the field names) */
STATIC_ASSERT(sizeof(StgInitRec) == 0x48, stginitrec_size);
/* The matrix area +0x18..+0x37 as the eight adjacent words Stage_fade_step hands to PS1_CALL_MATRIX_WORDS. */
STATIC_ASSERT(STG_OFF(StgInitRec, f18) == 0x18 && STG_OFF(StgInitRec, f1C) == 0x1C && STG_OFF(StgInitRec, f20) == 0x20 &&
              STG_OFF(StgInitRec, f24) == 0x24 && STG_OFF(StgInitRec, f28) == 0x28 && STG_OFF(StgInitRec, f2C) == 0x2C &&
              STG_OFF(StgInitRec, f30) == 0x30 && STG_OFF(StgInitRec, f34) == 0x34, stginitrec_matrix_words);

extern u8 StgFx_init_speeds[]; /* two halfword tables (+0 and +2 of every four bytes), indexed by 16 * (f03 & 0xF) + 4 * f0D */
extern u8 StgFx_init_accels[];
extern u8 StgFx_entry_lookup_kinds[]; /* four stage entry lookup kinds indexed by f0E */
void Camera_set_shake_offset(s32 power);
void Table_lookup_entry_stage(u8 *rec, u8 *key);

/* Sets up a stage effect record (a StgInitRec, 0x48 bytes), the init handler of the dispatcher StgFx_dispatch_effect: kind 0xFE becomes 0xC2 (f0C 0,
 * else 1), flag 0x82 (0x2 without f0E) in byte 0, two halfwords picked from the tables StgFx_init_speeds/StgFx_init_accels by (f03 & 0xF) and f0D go to rate.speed and
 * rate.accel, f40 = 0x02808080, the scale words f18..f2C are reset. Then it picks a mode: 0 when f03 has bit 0x80, with bit 0x20 effect 0xA4 plus two
 * child records from Pool_take_small_effect (codes 5 and 6 at the position) and mode 2, else the low nibble itself when it is 4..6, otherwise 0 when the
 * ground height Map_ground_height gives at the position minus the record's y is less than 0x1E, else 1. Finally f02 = StgFx_entry_lookup_kinds[f0E] for the call Table_lookup_entry_stage(rec, &mode), then f02 = 0x80,
 * f0B = 0, f08 up by 1, and effect 0xA1 when f0C is set. */
void StgFx_init_effect(u8 *rec) {
    StgInitRec *fx = (StgInitRec *)rec;
    u32 mode;
    u32 kind;
    u32 flags;
    u32 fade_accel;
    StgInitRec *child;

    if (fx->f03 == 0xFE) {
        fx->f0C = 0;
        fx->f03 = 0xC2;
    } else {
        fx->f0C = 1;
    }
    if (fx->f0E != 0) {
        fx->f00 |= 0x82;
    } else {
        fx->f00 |= 2;
    }
    kind = fx->f03 & 0xF;
    mode = kind;
    /* f0D is read for each table (the original rereads it; a local for it gives 23 differing lines) */
    fx->rate.speed = *(u16 *)(StgFx_init_speeds + fx->f0D * 4 + kind * 16);
    fade_accel = *(u16 *)(StgFx_init_accels + fx->f0D * 4 + kind * 16);
    flags = fx->f03;
    fx->colour = 0x02808080;
    fx->fade_progress = 0;
    fx->pos.w = 0;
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
    fx->rate.accel = fade_accel;
    if (!(flags & 0x80)) {
        if (flags & 0x20) {
            Sound_queue_command_at(0xA4, &fx->pos);
            fx->f0C = 0;
            mode = 2;
            Camera_set_shake_offset(0x1E);
            child = (StgInitRec *)Pool_take_small_effect();
            if (child != NULL) {
                child->f00 = 5;
                child->f02 = 0x80;
                child->f03 = 5;
                child->pos = fx->pos;
            }
            child = (StgInitRec *)Pool_take_small_effect();
            if (child != NULL) {
                child->f00 = 0x45;
                child->f02 = 0x80;
                child->f03 = 6;
                child->pos = fx->pos;
            }
        } else {
            mode = flags & 0xF;
            if (mode >= 7) {
                goto check_dist;
            }
            if (mode < 4) {
check_dist:
                if (Map_ground_height(&fx->pos.x) - fx->pos.y < 0x1E) {
clear_state:
                    mode = 0;
                } else {
                    mode = 1;
                }
            }
        }
    } else {
        goto clear_state;
    }
    fx->f02 = StgFx_entry_lookup_kinds[fx->f0E];
    Table_lookup_entry_stage((u8 *)fx, (u8 *)&mode);
    fx->f02 = 0x80;
    fx->turn_count = 0;
    fx->state++;
    if (fx->f0C != 0) {
        Sound_queue_command_at(0xA1, &fx->pos);
    }
}

extern u32 StgFx_state_handlers[]; /* per f09 of the record: PS1 code address of its handler */
extern u8 D_80097DDC[];  /* a byte per f0D */
extern u32 D_800B5338[]; /* a word of flags and a count (the top byte, the low 24 bits) */
extern s8 D_800B5224[];  /* a flag byte (outside the gp window) */
extern u8 D_800986C0[];  /* the area Nearobj_append_single links the new near-object record to */

#ifdef NON_MATCHING
/* FUNCTIONAL: native test src/pc/functest/StgFx_step_effect.c.
 * The record is read through a cast at each use (a typed copy of `rec` costs a second register), the x and y differences go through `px`, the radius is halved
 * and squared in place. Still differing: the first D_800B5338 update (the target reads and writes it by symbol, which this file's -G32 gives only a scalar:
 * FP5-Q4) and one register of the halving (m7-stgfxshape1: 7 lines at the exact 592 B, score 235; was 37 lines, 576 B). */
/* The per-step handler of the stage effect record (the one StgFx_init_effect sets up): runs the record's own handler StgFx_state_handlers[+9], then, by the kind +0xE and
 * the flags +3 (read after the handler), starts a near-object effect at the record's position +0x38 with Nearobj_append_single (the half of the halfword +0x3E as
 * its radius argument, the byte +1, the area D_800986C0, the colour word from the byte table D_80097DDC[+0xD]: the shape 0xA000 for flag 0x40, 0x4000 for kind
 * 1, 0xC000 otherwise, and for the kind-0 flags value 6 with +0xF zero the fixed word 0x31000000 instead of the table's), or, for the flags value 6 with +0xF
 * nonzero, only when the player (Player_work_pos..C8) is within half the halfword +0x3E of the position (the squared distance, unsigned) and D_800B5224 is zero: sets
 * bit 28 of D_800B5338 (the bits it had in the top byte stay), adds 0x20 (0x30 for +0xF == 2, 0x40 for 3) to its low 24 bits and ORs bit 24 in. */
void StgFx_step_effect(u8 *rec) {
    s32 color_or_increment; /* the colour byte from the table, then the count's increment */
    s32 dx, dy, dz, radius, px;
    u32 sum; /* the squared distance */

    PS1_FN(ObjFn, StgFx_state_handlers[((StgInitRec *)rec)->f09])(rec);
    color_or_increment = D_80097DDC[((StgInitRec *)rec)->f0D];
    switch (((StgInitRec *)rec)->f0E) {
    case 0:
        if (((StgInitRec *)rec)->f03 & 0x40) {
            Nearobj_append_single(rec + 0x38 /* PS1-layout: position within the effect record */, ((StgInitRec *)rec)->pos.w / 2, 0, 0xA000, ((StgInitRec *)rec)->pool_id, D_800986C0, color_or_increment | 0x10000000, 0, 0x80);
        } else if (((StgInitRec *)rec)->f03 == 6) {
            if (((StgInitRec *)rec)->f0F != 0) {
                px = Player_work_pos[0];
                dx = ((StgInitRec *)rec)->pos.x;
                dx = px - dx;
                px = D_800B51C6[0];
                px = px - ((StgInitRec *)rec)->pos.y;
                dy = px;
                dz = D_800B51C8[0] - ((StgInitRec *)rec)->pos.z;
                sum = dx * dx + dy * dy + dz * dz;
                radius = ((StgInitRec *)rec)->pos.w;
                radius /= 2;
                radius *= radius;
                if ((u32)radius >= sum && D_800B5224[0] == 0) {
                    D_800B5338[0] |= 0x10000000;
                    switch (((StgInitRec *)rec)->f0F) {
                    case 1:
                    default:
                        color_or_increment = 0x20;
                        break;
                    case 3:
                        color_or_increment = 0x40;
                        break;
                    case 2:
                        color_or_increment = 0x30;
                    }
                    D_800B5338[0] = (D_800B5338[0] & ~0x00FFFFFFu) | ((D_800B5338[0] & 0x00FFFFFFu) + color_or_increment) | 0x01000000;
                }
            } else {
                Nearobj_append_single(rec + 0x38 /* PS1-layout: position within the effect record */, ((StgInitRec *)rec)->pos.w / 2, 0, 0xC000, ((StgInitRec *)rec)->pool_id, D_800986C0, 0x31000000, 0, 0x80);
            }
        } else {
            Nearobj_append_single(rec + 0x38 /* PS1-layout: position within the effect record */, ((StgInitRec *)rec)->pos.w / 2, 0, 0xC000, ((StgInitRec *)rec)->pool_id, D_800986C0, color_or_increment | 0x10000000, 0, 0x80);
        }
        break;
    case 1:
        Nearobj_append_single(rec + 0x38 /* PS1-layout: position within the effect record */, ((StgInitRec *)rec)->pos.w / 2, 0, 0x4000, ((StgInitRec *)rec)->pool_id, D_800986C0, color_or_increment | 0x10000000, 0, 0x80);
        break;
    case 2:
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/stage_fx", StgFx_step_effect);
#endif

extern s16 Stage_fade_end_scale[]; /* 8-byte entries per f0D, the first of three tables 0x20 bytes apart: the limit of the default kind */
extern u16 Stage_fade_rebound_speed[];  /* the value rate.speed restarts at (the default kind) */
extern s16 Stage_fade_scale_bound[];  /* the upper bound of f3E for the fade (the default kind) */
extern s16 Stage_fade_scale_bound_kind1[];  /* kind 1: the bound of f3E */
extern s16 Stage_fade_scale_bound_kind2[];  /* kind 2: the bound of f3E */
extern u8 Stage_fade_level_step_kind2[];   /* kind 2: the step added to f0A */

/* The fade colour word from a level: the grey `level` in all three bytes under the code 2 (a negative level is 0 where the kind clamps it first). */
static inline u32 Stg_fx_color(s32 level) {
    u32 colour = ((u32)level << 8) | 0x02000000;

    return level | colour | ((u32)level << 16);
}

/* The per-frame step of the stage fade-effect record (kind f03 & 0xF: 0 (3 and 8 up too), 1, 2, 4, 5 or 6): the speed rate.speed grows by rate.accel, the scale f3E by the speed; each
 * kind then derives a grey level from them (the level is the fade, f40 the colour word) or ends the effect (f3E zero, the stage byte f08 up one), and all
 * but the end rebuild the scale matrix at +0x18 (diagonal f3E, no translation) and turn it about Y by 128 * the counter f0B. A zero divisor of the default kind is the
 * original's `break 7` trap; not run (-1 only traps with the dividend 0x80000000, `break 6`, which the 16-bit operands shifted by 7 cannot reach). What matched: the asm's
 * case order (the default first, the end block in kind 2), the rate pair through the one pointer `rate`, the limit and the level in one variable for all kinds (kind 5's is
 * its countdown times 16), each kind's default level in an else branch, the colour word inline, the matrix end in the body (m7-lane6big8, m7-fablepass7, m7-fablepass7fix1,
 * m7-fp7fixa1). PS1-exact ([P21], single-body form, TAIL-Q1b; ZERODIFF-Q1 (a), user 2026-12-16; was FUNCTIONAL): functest src/pc/functest/Stage_fade_step.c. It is neither MATCHING nor FAKEMATCH for its interface, not for its accesses: StgFx_step_effect calls it
 * through ObjFn, void(u8 *), so it takes the record as `u8 *rec` and converts it, a hand cast that a marked ps1-split body may not hold (devicelint D17), and a
 * `StgInitRec *` parameter instead is an incompatible call through ObjFn ([P5]; the m7-fp7fixa1 review, m7-fp7fixa1fix1). The accesses are in the forms ruling FP7FIX-Q1 (a)
 * (user 2026-12-03) names: the matrix area +0x18..+0x37 is declared as eight words (StgFx_init_effect resets them as words); the original stores the scale as three
 * halfwords on its diagonal (PS1_SET_WORD_HALF) and hands the area to RotMatrixY as a MATRIX (PS1_CALL_MATRIX_WORDS). With the typed parameter in place of the conversion
 * line these statements linked byte-identical (`aa729b7779`, `tools/diff.py Stage_fade_step`: MATCH). */
/* PS1EXACT(P4/P5 D17): the measured exact C: the `u8 *` parameter of the ObjFn interface converted to the record by a hand cast beside the ps1-split macros */
void Stage_fade_step(u8 *rec) {
    StgInitRec *fx = (StgInitRec *)rec;
    StgFxRate *rate = &fx->rate; /* the asm keeps the pair's address in its own register through every kind */
    s32 level; /* one variable for every kind's level (the asm keeps it in one register throughout) */
    u32 turn;  /* the counter f0B before this frame's step */
    u32 scale; /* the scale f3E, for the matrix diagonal */

    switch (fx->f03 & 0xF) {
    case 0:
    default:
    {
        rate->speed += rate->accel;
        fx->pos.w += rate->speed;
        level = 0x80;
        if (rate->speed <= 0) {
            level = Stage_fade_end_scale[fx->f0D * 4]; /* first the limit */
            if (fx->pos.w < level) {
                goto effect_end;
            }
            rate->accel = 0;
            rate->speed = Stage_fade_rebound_speed[fx->f0D * 4];
            if (fx->pos.w <= Stage_fade_scale_bound[fx->f0D * 4]) {
                level = (s32)((u32)(fx->pos.w - level) << 7) / fx->pos.w;
            } else {
                level = 0x80;
            }
        }
        if (level < 0) {
            level = 0;
        }
        fx->colour = Stg_fx_color(level);
        break;
    }
    case 1:
    {
        rate->speed += rate->accel;
        fx->pos.w += rate->speed;
        if (fx->pos.w <= 0) {
            goto effect_end;
        }
        level = Stage_fade_scale_bound_kind1[fx->f0D * 4]; /* first the bound */
        if (rate->speed <= 0 && fx->pos.w <= level) {
            level = 0x60 - (s32)((u32)(level - fx->pos.w) << 7) / level;
        } else {
            level = 0x80;
        }
        if (level >= 0x100) {
            level = 0xFF;
        }
        if (level < 0) {
            level = 0;
        }
        fx->colour = Stg_fx_color(level);
        break;
    }
    case 2:
    {
        rate->speed += rate->accel;
        fx->pos.w += rate->speed;
        if (rate->speed <= 0) {
        effect_end: /* the shared end of the kinds that finish: no colour, no matrix */
            fx->pos.w = 0;
            fx->state++;
            return;
        }
        if (Stage_fade_scale_bound_kind2[fx->f0D * 4] < fx->pos.w) {
            fx->fade_progress += Stage_fade_level_step_kind2[fx->f0D * 8];
            level = fx->fade_progress <= 0x80 ? 0x80 - fx->fade_progress : 0;
        } else {
            level = 0x80;
        }
        fx->colour = Stg_fx_color(level);
        break;
    }
    case 4:
    {
        rate->speed += rate->accel;
        fx->pos.w += rate->speed;
        if (rate->speed <= 0) {
            if (fx->pos.w < 0x64) {
                fx->pos.w = 0;
                fx->state++;
            }
            rate->accel = 0;
            rate->speed = -0x14;
            if (fx->pos.w > 0x400) {
                level = 0x80;
            } else {
                level = fx->pos.w >> 3;
            }
        } else {
            level = 0x80;
        }
        fx->colour = Stg_fx_color(level);
        break;
    }
    case 5:
        rate->speed += rate->accel;
        fx->pos.w += rate->speed;
        if (rate->speed < 0x82) {
            fx->fade_progress++;
        }
        if (fx->fade_progress >= 8) {
            fx->fade_progress = 8;
            fx->state++;
        }
        level = (8 - fx->fade_progress) << 4;
        fx->colour = Stg_fx_color(level);
        break;
    case 6:
    {
        rate->speed += rate->accel;
        fx->pos.w += rate->speed;
        if (fx->pos.w > 0x800) {
            fx->fade_progress += 0xA;
            level = fx->fade_progress <= 0x80 ? 0x80 - fx->fade_progress : 0;
        } else {
            level = 0x80;
        }
        fx->colour = Stg_fx_color(level);
        if (level == 0) {
            fx->pos.w = 0;
            fx->state++;
        }
        break;
    }
    }
    /* the end every kind shares but the reset: the scale matrix (0x1000 on the diagonal, then the scale over its low halfwords; no translation) turned about Y */
    turn = fx->turn_count;
    fx->f18 = 0x1000;
    fx->f20 = 0x1000;
    fx->f28 = 0x1000;
    scale = (u16)fx->pos.w; /* read unsigned (the asm's lhu); only its low halfword is stored below */
    fx->f1C = 0;
    fx->f24 = 0;
    fx->f2C = 0;
    fx->f30 = 0;
    fx->f34 = 0;
    fx->turn_count = turn + 1;
    PS1_SET_WORD_HALF(fx->f28, 0, scale); /* m[2][2]; the three diagonal words are stored to here (one sh each) and named again in the call's word list, never read back */
    PS1_SET_WORD_HALF(fx->f20, 0, scale); /* m[1][1] */
    PS1_SET_WORD_HALF(fx->f18, 0, scale); /* m[0][0] */
    PS1_CALL_MATRIX_WORDS(RotMatrixY, (s32)((u8)(turn + 1) << 7), fx->f18, fx->f1C, fx->f20, fx->f24, fx->f28, fx->f2C, fx->f30, fx->f34);
}

/* Row 1 of StgFx_state_handlers, the stage effect record's per-state handlers (index +9): an empty state.
 * The dispatcher passes the record through ObjFn; nothing is read. */
void StgFx_idle_effect_substate_1(void) {
}

/* Row 2 of StgFx_state_handlers, the same handler table: an empty state like row 1. */
void StgFx_idle_effect_substate_2(void) {
}

void Pool_release_small_effect(u8 *rec);

/* Handler that frees its record (Pool_release_small_effect returns it to its 0x48-byte pool). */
void StgFx_finish_effect(u8 *rec) {
    Pool_release_small_effect(rec);
}

extern u32 StgFx_growing_model_handlers[]; /* per f08 of the record: PS1 code address of its handler */
extern u32 StgFx_animated_sprite_handlers[]; /* kind 0x82 animated sprite state handlers */

/* Runs the growing-model effect handler for the state in byte 8. State 0 sets up its model and timer,
 * state 1 grows and dims it, state 2 releases the slot, and states 3 and 4 are empty.
 * Kind 0x81 reaches this dispatcher through the outer entry at 0x80089A5C. */
void StgFx_dispatch_growing_model(ObjHdr *slot) {
    u8 *effect = (u8 *)slot;

    PS1_FN(ObjFn, StgFx_growing_model_handlers[((StgFx *)effect)->f08])(effect);
}

/* Initializes the growing-model effect with packed color 0x02808080 and an unfiltered stage-bank lookup.
 * Follows the owner pointer at +0x14 and its block pointer at +0x70, then copies the block's +0x10
 * word into +0x44. Moves to the growth state and starts a 16-frame countdown. */
void StgFx_init_growing_model(u8 *effect) {
    StgFx *fx = (StgFx *)effect;
    u8 *owner;
    u32 block_addr, block_word;

    fx->flag |= 2;
    Table_lookup_entry_stage(effect, 0);
    fx->f40 = 0x02808080;
    owner = PS1_P(u8, fx->f14);
    /* PS1-layout: the owner's block pointer, the block word and its copy at +0x44. */
    block_addr = *(u32 *)(owner + 0x70);
    block_word = *(u32 *)(PS1_P(u8, block_addr) + 0x10);
    fx->f08++;
    fx->f0B = 0x10;
    *(u32 *)(effect + 0x44) = block_word;
}

/* Grows the effect matrix by 0x1115 (4.12) per axis and subtracts 0x080808 from its packed color.
 * Advances to the release handler when the timer byte at +0xB reaches zero. */
void StgFx_step_growing_model(u8 *effect) {
    StgFx *fx = (StgFx *)effect;
    VECTOR growth;

    fx->f0B--;
    if (fx->f0B == 0) {
        fx->f08++;
    }
    growth.vz = 0x1115;
    growth.vy = 0x1115;
    growth.vx = 0x1115;
    ScaleMatrix((MATRIX *)(effect + 0x18), &growth); /* PS1-layout */
    *(u32 *)(effect + 0x40) += 0xFFF7F7F8; /* PS1-layout */
}

/* Clears the growing-model effect's flag byte and returns the record to its pool. */
void StgFx_finish_growing_model(u8 *effect) {
    *effect = 0;
    Pool_release_small_effect(effect);
}

/* Empty handler for growing-model state 3. */
void StgFx_idle_growing_model_3(u8 *unused) {
}

/* Empty handler for growing-model state 4. */
void StgFx_idle_growing_model_4(u8 *unused) {
}

/* Runs the kind 0x82 sprite's handler indexed by byte +8. State 0 initializes the texture and timing.
 * State 1 animates the texture and radius, then frees the record. */
void StgFx_dispatch_animated_sprite(ObjHdr *slot) {
    u8 *rec = (u8 *)slot;

    PS1_FN(ObjFn, StgFx_animated_sprite_handlers[((StgFx *)rec)->f08])(rec);
}

/* StgFx_animated_sprite_uvs: the six (U, V) byte pairs of the kind 0x82 animation, one per frame (0x8008A234..0x8008A23F, the hold bytes follow at
 * 0x8008A240). Unsized, so the asm's lui/%lo addressing stays (main is -G32: a sized 12-byte extern would go through $gp). */
extern u8 StgFx_animated_sprite_uvs[][2];
extern u8 StgFx_animated_sprite_frame_holds[], StgFx_animated_sprite_radii[]; /* the first bytes of the effect defaults the asm reads by lui/lbu */

/* Starts the kind 0x82 billboard animation. Sets the first texture coordinates, radius and hold,
 * picks a random angle, zeroes the elapsed and frame counters and advances the state.
 * A nonzero byte at +0xC also plays sound 0x9B at the sprite's position. */
void StgFx_init_animated_sprite(u8 *rec) {
    StgFx *fx = (StgFx *)rec;

    /* PS1-layout: the unsigned color at +0x18 and radius at +0x24 overlap signed StgFx fields. */
    fx->f14 = 0x3D48002E;
    *(u32 *)(rec + 0x18) = 0x2E808080;
    fx->flag |= 0x22;
    fx->f22 = StgFx_animated_sprite_uvs[0][0];
    fx->f23 = StgFx_animated_sprite_uvs[0][1];
    *(u16 *)(rec + 0x24) = StgFx_animated_sprite_radii[0];
    fx->f26 = rand() & 0x3F;
    fx->f0B = StgFx_animated_sprite_frame_holds[0];
    fx->f0A = 0;
    fx->f09 = 0;
    fx->f08++;
    if (*(s8 *)(rec + 0xC) != 0) { /* PS1-layout: the sound flag */
        Sound_queue_command_at(0x9B, (StgPos *)(rec + 0x1C)); /* PS1-layout */
    }
}

/* The per-frame step of the stage effect StgFx_init_animated_sprite starts (184 bytes): elapsed byte +9 counts up and hold byte +0xB counts down; at zero byte +0xA counts up and, below 6, the next entry of the
 * defaults is loaded (StgFx_animated_sprite_frame_holds[n] to +0xB, the pair StgFx_animated_sprite_uvs[n] to +0x22/+0x23, StgFx_animated_sprite_radii[byte +9] to the halfword +0x24), else Pool_release_small_effect frees the record (the asm leaves a0 as it was: the record). */
void StgFx_step_animated_sprite(u8 *rec) {
    StgFx *fx = (StgFx *)rec;
    u32 frame_index;
    /* unused frame slot shared with the sibling functions StgFx_step_scaled_sprite (in this file): the same 32 B frame, registers saved at sp+24, unused local area sp+16..23, sp+28..31 */
    SVECTOR pad; /* unused: the original's frame has these 8 bytes (0x20, not 0x18) */
    u32 elapsed;
    u32 hold;

    elapsed = fx->f09;
    hold = fx->f0B;
    elapsed++;
    hold--;
    fx->f0B = hold;
    fx->f09 = elapsed;
    if ((u8)hold == 0) {
        /* kept as written: cast `(u8)` removed: 3 differing lines */
        frame_index = (u8)(rec[0xA] + 1); /* PS1-layout */
        rec[0xA] = rec[0xA] + 1;
        if (frame_index >= 6) {
            Pool_release_small_effect(rec);
        } else {
            fx->f0B = StgFx_animated_sprite_frame_holds[frame_index];
            fx->f22 = StgFx_animated_sprite_uvs[frame_index][0];
            fx->f23 = StgFx_animated_sprite_uvs[frame_index][1];
            *(u16 *)(rec + 0x24) = StgFx_animated_sprite_radii[fx->f09]; /* PS1-layout: unsigned radius */
        }
    }
}

extern u32 StgFx_sprite_handlers[]; /* per f08 of the record: PS1 code address of its handler */

/* Dispatcher of the effect record that StgFx_init_sprite sets up: calls StgFx_sprite_handlers[state] (byte 8 of `rec`) with the record as a StgFx. Five entries,
 * the states in order: 0 StgFx_init_sprite (set-up), 1 StgFx_step_sprite_phase_1, 2 StgFx_step_sprite_phase_2, 3 StgFx_step_sprite_phase_3 (three phases that each count byte 0xB down
 * and step the state), 4 StgFx_countdown_free (counts down once more, then ends and frees the record). */
void StgFx_dispatch_sprite(ObjHdr *slot) {
    StgFx *effect = (StgFx *)slot;

    PS1_FN(StgFxFn, StgFx_sprite_handlers[effect->f08])(effect);
}

/* MATCHING (m7-swfix20; was FUNCTIONAL, 38 differing lines in place, 216 vs 200 B): the three bytes are rows of four (the data has 3,3,3,3 /
 * 4,4,4,4 / 8,8,8,4), declared as arrays: as scalars cc1 hoists their loads above the store of f24 (a scalar and a struct field never alias in
 * its rules), the original loads after it. Then the case 0 / default block first (it gives the asm's case tree, 1 then below 2, 2, 3, and its
 * shared tails), f14 before f18, kind before f06. Equivalence test src/pc/functest/StgFx_init_sprite.c (kept).
 * Sets up a sprite for the billboard renderer. Fills the texture and color words, sets mask 0x02 in kind
 * and mask 0x20 in f06, and sets the texture origin to (0x20, 0). Variant f3 selects a radius, a normalized
 * variant, and the f0B countdown from StgFx_sprite_phase_holds/E8/EC (E8 for 1, EC for 2, E4 otherwise). Clears f0A and advances f08. */
extern u8 StgFx_sprite_phase_holds[4], StgFx_sprite_phase_holds_1[4], StgFx_sprite_phase_holds_2[4]; /* rows of four bytes, read at [0] */

void StgFx_init_sprite(StgFx *fx) {
    fx->f14 = 0x3D48002E;
    fx->f18 = 0x2E404040;
    fx->f22 = 0x20;
    fx->f23 = 0;
    fx->flag |= 2;
    fx->mask |= 0x20;
    switch (fx->f3) {
    case 0:
    default:
        fx->f24 = 0xD;
        fx->f0B = StgFx_sprite_phase_holds[0];
        PS1_ORDER(); /* the PC build keeps the original's order: the byte read before the store of f3 */
        fx->f3 = 0;
        break;
    case 1:
        fx->f24 = 0x20;
        fx->f0B = StgFx_sprite_phase_holds_1[0];
        PS1_ORDER();
        fx->f3 = 1;
        break;
    case 2:
        fx->f24 = 0x40;
        fx->f0B = StgFx_sprite_phase_holds_2[0];
        PS1_ORDER();
        fx->f3 = 2;
        break;
    case 3:
        fx->f24 = 0x80;
        fx->f0B = StgFx_sprite_phase_holds[0];
        PS1_ORDER();
        fx->f3 = 0;
        break;
    }
    fx->f0A = 0;
    fx->f08++;
}

extern u8 StgFx_phase1_timer_reloads[]; /* f0B reload per f3, a byte every 4 */

/* Phase 1 of the effect set up by StgFx_init_sprite, state 1 of the dispatcher StgFx_dispatch_sprite (`fx` is the effect record, f3 its variant 0, 1 or 2).
 * Each frame the packed color word f18 has 0x40404 subtracted (added for variant 2) and the halfwords f1E and f24
 * move (f1E -1 and f24 +1 for variant 0, f24 -1 for 1, f1E -5 and f24 +6 for 2). The countdown byte f0B (set by StgFx_init_sprite from
 * StgFx_sprite_phase_holds/E8/EC) runs out in f0B frames; then f0B is reloaded from StgFx_phase1_timer_reloads[4 * f3], the state f08 goes up by 1 and f22 becomes 0x40.
 * The billboard renderer `Model_draw_billboard` receives the record at +0x14 and reads f1E as Y, f24 as radius and f18 as the primitive color. */
void StgFx_step_sprite_phase_1(StgFx *fx) {
    switch (fx->f3) {
    case 0:
        fx->f1E--;
        fx->f24++;
        fx->f18 += 0xFFFBFBFC;
        break;
    case 1:
        fx->f24--;
        fx->f18 += 0xFFFBFBFC;
        break;
    case 2:
    default:
        fx->f1E -= 5;
        fx->f24 += 6;
        fx->f18 += 0x40404;
        break;
    }
    if (--fx->f0B == 0) {
        fx->f0B = StgFx_phase1_timer_reloads[fx->f3 * 4];
        fx->f08++;
        fx->f22 = 0x40;
    }
}

extern u8 StgFx_phase2_timer_reloads[]; /* f0B reload per f3, a byte every 4 */

/* Billboard sprite state 2. Dim the color and move the height and radius
 * according to the variant. Variant 2 now shrinks as its Y coordinate falls.
 * At timeout, load the next hold from column 2 of the four-byte timing row,
 * select texture u = 0x60 and advance to state 3. */
void StgFx_step_sprite_phase_2(StgFx *fx) {
    switch (fx->f3) {
    case 0:
        fx->f1E--;
        fx->f24++;
        fx->f18 += 0xFFFBFBFC;
        break;
    case 1:
        fx->f24--;
        fx->f18 += 0xFFFBFBFC;
        break;
    case 2:
    default:
        fx->f1E -= 5;
        fx->f24 -= 2;
        fx->f18 += 0xFFFBFBFC;
        break;
    }
    if (--fx->f0B == 0) {
        fx->f0B = StgFx_phase2_timer_reloads[fx->f3 * 4];
        fx->f08++;
        fx->f22 = 0x60;
    }
}

extern u8 StgFx_phase3_timer_reloads[]; /* f0B reload per f3, a byte every 4 */

/* Billboard sprite state 3. Continue dimming and adjusting the radius.
 * Decrease variant 0's Y coordinate by two each frame.
 * At timeout, select texture u = 0x80 and load column 3 of the timing row.
 * The next state holds that frame until StgFx_countdown_free releases it. */
void StgFx_step_sprite_phase_3(StgFx *fx) {
    switch (fx->f3) {
    case 0:
        fx->f1E -= 2;
        fx->f24++;
        fx->f18 += 0xFFFBFBFC;
        break;
    case 1:
        fx->f24--;
        fx->f18 += 0xFFFBFBFC;
        break;
    case 2:
    default:
        fx->f1E -= 5;
        fx->f24 -= 2;
        fx->f18 += 0xFFFBFBFC;
        break;
    }
    if (--fx->f0B == 0) {
        fx->f0B = StgFx_phase3_timer_reloads[fx->f3 * 4];
        fx->f08++;
        fx->f22 = 0x80;
    }
}

/* Counts the byte at +0xB down; at 0 the record is ended (kind byte cleared) and freed with Pool_release_small_effect. */
void StgFx_countdown_free(StgFx *fx) {
    if (--fx->f0B == 0) {
        fx->flag = 0;
        Pool_release_small_effect((u8 *)fx);
    }
}

extern u32 StgFx_scaled_sprite_handlers[]; /* per f08 of the record: PS1 code address of its handler */

/* Dispatch the scaled sprite by its state byte. State 0 initializes it;
 * state 1 advances its texture frames and frees it at the end. */
void StgFx_dispatch_scaled_sprite(ObjHdr *slot) {
    StgFx *effect = (StgFx *)slot;

    PS1_FN(StgFxFn, StgFx_scaled_sprite_handlers[effect->f08])(effect);
}

/* StgFx_scaled_sprite_uvs: the six (U, V) byte pairs of the kind 0x84 animation, one per frame (0x8008A26C..0x8008A277, the hold bytes follow at
 * 0x8008A278). Unsized, so the asm's lui/%lo addressing stays (main is -G32: a sized 12-byte extern would go through $gp). */
extern u8 StgFx_scaled_sprite_uvs[][2];
extern u8 StgFx_scaled_sprite_frame_holds[], StgFx_scaled_sprite_radii[]; /* the first bytes of the effect defaults the asm reads by lui/lbu */

/* State 0 of the effect record that StgFx_scaled_sprite_handlers dispatches (StgFx_dispatch_scaled_sprite), the twin of StgFx_init_animated_sprite: fills the record with the defaults (the words +0x14 and +0x18, the
 * bits 0x22 of the flags, +0x22 and +0x23 from the pair StgFx_scaled_sprite_uvs[0]), sets +0xC to 0xC when the byte +3 is 0, the signed +0x24 = StgFx_scaled_sprite_radii * (signed +0xC) >> 4, +0x26 = rand() & 0x3F,
 * the counter +0xB = StgFx_scaled_sprite_frame_holds, clears +0xA and +9 and moves on to the next state (+8 + 1). */
void StgFx_init_scaled_sprite(StgFx *fx) {
    fx->f14 = 0x3D48002E;
    fx->f18 = 0x2E208080;
    fx->flag |= 0x22;
    fx->f22 = StgFx_scaled_sprite_uvs[0][0];
    fx->f23 = StgFx_scaled_sprite_uvs[0][1];
    if (fx->f3 == 0) {
        fx->f0C = 0xC;
    }
    fx->f24 = (StgFx_scaled_sprite_radii[0] * (s8)fx->f0C) >> 4;
    fx->f26 = rand() & 0x3F;
    fx->f0B = StgFx_scaled_sprite_frame_holds[0];
    fx->f0A = 0;
    fx->f09 = 0;
    fx->f08++;
}

/* Age the scaled sprite and count down the current texture frame's hold.
 * On expiry, advance the frame and reload its texture coordinates and hold.
 * Scale the radius by the age table and free the record after frame 5. */
void StgFx_step_scaled_sprite(StgFx *fx) {
    u32 step;
    /* unused frame slot shared with the sibling functions StgFx_step_animated_sprite (in this file): the same 32 B frame, registers saved at sp+24, unused local area sp+16..23, sp+28..31 */
    s32 pad[2]; /* never used; it makes the 8 bytes of frame the original has */

    fx->f09++;
    if (--fx->f0B == 0) {
        fx->f0A++;
        step = fx->f0A;
        if (step >= 6) {
            Pool_release_small_effect((u8 *)fx);
        } else {
            fx->f0B = StgFx_scaled_sprite_frame_holds[step];
            fx->f22 = StgFx_scaled_sprite_uvs[step][0];
            fx->f23 = StgFx_scaled_sprite_uvs[step][1];
            fx->f24 = (StgFx_scaled_sprite_radii[fx->f09] * (s8)fx->f0C) >> 4;
        }
    }
}

extern u32 StgFx_shot_effect_handlers[]; /* per f08 of the record: PS1 code address of its handler */

/* Dispatcher for the shot effect (kind 0x85, set by Stg_shot_fx_spawn): calls StgFx_shot_effect_handlers[state] (byte 8 of `rec`). Eight entries: StgFx_init_shot_effect, StgFx_prepare_shot_effect, StgFx_launch_shot_effect,
 * StgFx_move_shot_effect, StgFx_free_shot_effect (frees the record), StgFx_begin_shot_sprite, StgFx_advance_shot_sprite, StgFx_finish_shot_sprite. */
void StgFx_dispatch_shot_effect(ObjHdr *slot) {
    u8 *rec = (u8 *)slot;

    PS1_FN(ObjFn, StgFx_shot_effect_handlers[((StgFx *)rec)->f08])(rec);
}

/* One 12-byte row of the shot defaults, indexed by the variant at +3.
 * Fields are named for the record offsets they fill. */
typedef struct {
    u32 w14;
    s32 w18;
    u8 b22;
    u8 b23;
    u8 b24;
    u8 b08;
} StgFxDef;
PS1_LAYOUT(StgFxDef, 12);
extern StgFxDef StgFx_shot_setup_rows[]; /* 12-byte rows; the asm reads the fields by lui/lw from the label, so no $gp */

/* State 0 of the effect made by Stg_shot_fx_spawn. Loads the variant's
 * render bytes and next state from StgFx_shot_setup_rows and clears the step counter.
 * Variants with the 0x10 offset use the same rows with a larger radius. */
void StgFx_init_shot_effect(u8 *effect_bytes) {
    StgFx *fx = (StgFx *)effect_bytes;
    u32 row; /* an unsigned int, not a u8: the asm keeps the loaded byte in the register unmasked */
    u32 lowered;

    /* Caching f3 as a byte gives 26 differing lines and 192 B in place of 196 B. */
    row = fx->f3;
    fx->flag |= 0x22;
    if (row >= 0x10) {
        fx->f24 = 0x40;
        lowered = fx->f3 - 0x10;
        row = lowered & 0xFF; /* Removing the mask gives 19 differing lines, 196 -> 192 B. */
        fx->f3 = lowered;
    } else {
        fx->f24 = StgFx_shot_setup_rows[row].b24;
    }
    fx->f14 = StgFx_shot_setup_rows[row].w14;
    fx->f18 = StgFx_shot_setup_rows[row].w18;
    fx->f22 = StgFx_shot_setup_rows[row].b22;
    fx->f23 = StgFx_shot_setup_rows[row].b23;
    fx->f0A = 0;
    fx->f08 = StgFx_shot_setup_rows[row].b08;
}

/* The effect record of StgFx_shot_effect_handlers as its states 1..7 see it (PS1-layout, 0x48 bytes): the position halfwords at 0x1C..0x20, the animation halves at 0x24..0x2C and the
 * velocity halves at 0x30..0x34; +0x40 is a word that state 1 compares with 0xFFFF (which frees the record) and state 2 takes as the angle for rsin/rcos (kept as f40: its wider role is unread).
 * The named fields are the ones these handlers establish: state (+8) is the dispatch index into StgFx_shot_effect_handlers, steps_left (+0xA) the movement steps remaining in state 3 (set to 0x10 in state 2,
 * counted down there), and acc_x/acc_y/acc_z (+0x28/+0x2A/+0x2C) the acceleration added to the velocity halves each step in state 3 (cleared and set to 5 for y in state 2). */
typedef struct {
    u8 f00;
    u8 pool_id;
    u8 pad2[0x6];
    u8 state;
    u8 f09;
    u8 steps_left;
    u8 pad0B[0x9];
    u32 f14;
    u32 rgbc;
    u16 x;
    u16 y;
    u16 z;
    u8 tex_u;
    u8 tex_v;
    u16 radius;
    u16 f26;
    u16 acc_x;
    u16 acc_y;
    u16 acc_z;
    u16 pad2E;
    s16 vx;
    s16 vy;
    s16 vz;
    u8 pad36[0xA];
    u32 angle;
    u8 pad44[0x4];
} StgFxMv;
PS1_LAYOUT(StgFxMv, 0x48);

extern u8 StgFx_shot_sprite_u[]; /* two halfword tables (+0 and +2 of every four bytes), indexed by 4 * (state - 5): the bytes for +0x22 and +0x23 of states 5..8 */
extern u8 StgFx_shot_sprite_v[];

/* Releases records with the 0xFFFF angle sentinel. Otherwise picks the texture origin (0xA0, 0x40)
 * and advances to the launch state. At radius 0x40 or above, it backs up by the inherited velocity
 * divided by 256. It halves the radius after the position update. */
void StgFx_prepare_shot_effect(u8 *rec) {
    StgFxMv *fx = (StgFxMv *)rec;

    if (fx->angle == 0xFFFF) {
        Pool_release_small_effect(rec);
    } else {
        fx->tex_u = 0xA0;
        fx->tex_v = 0x40;
        fx->state++;
        /* Read f24 again for the halving store. Caching it changes 11 lines (200 to 188 B). */
        if (fx->radius >= 0x40) {
            fx->x -= fx->vx / 256;
            fx->y -= fx->vy / 256;
            fx->z -= fx->vz / 256;
        }
        fx->radius >>= 1;
    }
}

/* State 2 of the effect record: +0x26 = rand() & 0x3F, +0xA = 0x10, state 3; the velocity is -sin / 512 (+0x30), (rand() & 3) - 0x14 (+0x32) and -cos / 512 (+0x34) of the angle
 * word +0x40, the animation halves +0x28 and +0x2C are cleared and +0x2A = 5. */
void StgFx_launch_shot_effect(u8 *rec) {
    StgFxMv *fx = (StgFxMv *)rec;

    fx->f26 = rand() & 0x3F;
    fx->steps_left = 0x10;
    fx->state++;
    fx->vx = (u32)(-rsin(fx->angle)) >> 9;
    fx->vy = (rand() & 3) - 0x14;
    fx->vz = (u32)(-rcos(fx->angle)) >> 9;
    fx->acc_z = 0;
    fx->acc_x = 0;
    fx->acc_y = 5;
}

/* State 3 of the effect record: moves it for 0x10 steps (the counter +0xA) while Map_probe_move_blocked finds no obstacle on the way (it is handed the position +0x1C twice, no vector and the
 * byte +1): sets the two words +0x14 = 0x3D48002E and +0x18 from the counter (n << 3 | n << 11 | n << 19 | 0x2E000000), adds the acceleration halves +0x28..+0x2C to the velocity +0x30..+0x34
 * and the velocity to the position, +0x26 += 8. When the counter ran out or the probe hit something, moves to state 4. */
void StgFx_move_shot_effect(u8 *rec) {
    StgFxMv *fx = (StgFxMv *)rec;
    int green_and_code; /* the green channel and command byte are kept in their own int: the plain one-expression forms schedule the shifts differently (permuter) */
    u32 steps_left;

    if (Map_probe_move_blocked(&rec[0x1C] /* PS1-layout: the position */, &rec[0x1C] /* PS1-layout */, NULL, fx->pool_id) == 0) {
        fx->f14 = 0x3D48002E;
        steps_left = fx->steps_left;
        fx->rgbc = ((steps_left << 3) | (green_and_code = (steps_left << 11) | 0x2E000000)) | (steps_left << 19);
        if (fx->steps_left-- != 0) {
            fx->vx += fx->acc_x;
            fx->x += fx->vx;
            fx->vy += fx->acc_y;
            fx->y += fx->vy;
            fx->vz += fx->acc_z;
            fx->z += fx->vz;
            fx->f26 += 8;
            return;
        }
    }
    fx->state++;
}

/* Releases the shot effect record in state 4, after movement or the sprite sequence. */
void StgFx_free_shot_effect(u8 *rec) {
    Pool_release_small_effect(rec);
}

/* State 5 begins the alternate shot sprite sequence selected by row 1 of StgFx_shot_setup_rows.
 * Loads the first texture origin, enters state 6 and plays sound 0x121 at the effect position. */
void StgFx_begin_shot_sprite(u8 *record) {
    StgFxMv *effect = (StgFxMv *)record;

    /* Codegen in states 5–7: using * 4 shortens each function by 8 B. The shift keeps the subtract as a separate addiu. */
    /* NEEDED: caching effect->state for both origin loads changes 10 lines (108 -> 100 B). */
    effect->tex_u = *(u16 *)(StgFx_shot_sprite_u + (effect->state - 5 << 2));
    effect->tex_v = *(u16 *)(StgFx_shot_sprite_v + (effect->state - 5 << 2));
    effect->state++;
    Sound_queue_command_at(0x121, (StgPos *)&record[0x1C]); /* PS1-layout: the position at +0x1C */
}

/* State 6 loads the middle texture origin and advances to state 7. */
void StgFx_advance_shot_sprite(u8 *record) {
    StgFxMv *effect = (StgFxMv *)record;

    /* NEEDED: caching effect->state for both origin loads changes 11 lines (72 -> 68 B). */
    effect->tex_u = *(u16 *)(StgFx_shot_sprite_u + (effect->state - 5 << 2));
    effect->tex_v = *(u16 *)(StgFx_shot_sprite_v + (effect->state - 5 << 2));
    effect->state++;
}

/* State 7 loads the final texture origin and enters state 4 to release the effect. */
void StgFx_finish_shot_sprite(u8 *record) {
    StgFxMv *effect = (StgFxMv *)record;

    /* NEEDED: caching effect->state for both origin loads changes 5 lines (76 -> 64 B). */
    effect->tex_u = *(u16 *)(StgFx_shot_sprite_u + (effect->state - 5 << 2));
    effect->tex_v = *(u16 *)(StgFx_shot_sprite_v + (effect->state - 5 << 2));
    effect->state = 4;
}

extern u32 StgFx_spray_handlers[]; /* per record byte, PS1 code address of its handler */

/* Kind 0x86 enters here from the main effect pool. The state byte at +8
 * selects one of eight spray handlers for setup, movement, countdown,
 * release or a hop that ends with sound 0xCF and releases the record. */
void StgFx_dispatch_spray(ObjHdr *slot) {
    u8 *effect = (u8 *)slot;

    PS1_FN(ObjFn, StgFx_spray_handlers[((StgFx *)effect)->f08])(effect);
}

void StgFx_spray_tumble(u8 *rec);
void StgFx_spray_test_reach(u8 *rec);

/* A handler step: sets bit 1 of the record's first byte at random (one in two), registers the record in the stage bank (Table_lookup_entry_stage), steps its state byte (+8), plays the sound 0x9B at the
 * position at +0x38 and runs the two record handlers StgFx_spray_tumble and StgFx_spray_test_reach. */
void StgFx_spray_start(u8 *rec) {
    StgFx *fx = (StgFx *)rec;

    if (rand() & 1) {
        fx->flag |= 2;
    }
    Table_lookup_entry_stage(rec, rec + 3); /* PS1-layout */
    fx->f08++;
    Sound_queue_command_at(0x9B, (StgPos *)(rec + 0x38)); /* PS1-layout */
    StgFx_spray_tumble(rec);
    StgFx_spray_test_reach(rec);
}

/* A spray particle (kind 5): the 0x48-byte pool slot (Pool_take_small_effect) as StgFx_spray fills it (PS1-layout). The pickup drops of kind 0x87
 * that Stage_pickup_spray fills have the same layout (state +8, type +0xA, countdown +0xB, angles +0xC/+0xE, speeds, position and size), so the
 * Stage_pickup_* handlers read them through it too; their byte +9 is the animation frame (Stage_pickup_update), left raw. */
typedef struct {
    s16 x, y, z;
    u16 scale; /* 0x3E: the size StgFx_spray_tumble shrinks; the position copy writes it first */
} StgFxSprayAt;
PS1_LAYOUT(StgFxSprayAt, 8);
typedef struct {
    u8 kind;        /* 0x00 */
    u8 pool_id;     /* 0x01 */
    u8 f02;         /* 0x02 */
    u8 f03;         /* 0x03 */
    u8 pad04[4];
    u8 state;       /* 0x08 */
    u8 variant;     /* 0x09: which of the five entries (0..4) */
    u8 type;        /* 0x0A */
    u8 timer;       /* 0x0B */
    u16 angle;      /* 0x0C */
    u16 angle_x;    /* 0x0E */
    u8 pad10[0x1C];
    u16 vel[3];     /* 0x2C */
    u16 accel[3];   /* 0x32 */
    StgFxSprayAt at; /* 0x38 */
    u32 colour;     /* 0x40 */
    u32 entry;      /* 0x44: PS1 address of StgFx_spray_variant_entry_0 .. StgFx_spray_variant_entry_4 */
} StgFxSpray;
PS1_LAYOUT(StgFxSpray, 0x48);

extern u8 StgFx_spray_contact_bounds[]; /* not $gp in the asm: size over 32 or unsized */

/* The move step of a stage effect record (the twin of Stage_pickup_move, handler 1 of the dispatcher above): the acceleration halfwords (+0x32, +0x34, +0x36) are added to the speeds (+0x2C, +0x2E, +0x30), which are added to the
 * position (+0x38, +0x3A, +0x3C); StgFx_spray_tumble runs, and Contact_move_effect moves the old position to the new one against the stage (the table StgFx_spray_contact_bounds, 0xC bytes per entry of the kind in +0xA). On a hit the
 * position is the answer of the collision; on mask 0x1000 it halves the scale and vertical speed. When half the vertical speed is below 2, it sets countdown 1, resets the matrix and advances state; Contact_reflect_speed turns the speed by the answer;
 * StgFx_spray_test_reach closes. */
void StgFx_spray_move(u8 *rec) {
    StgFxSpray *spray = (StgFxSpray *)rec;
    StgPos next_pos;
    StgPos previous_pos;
    s32 collision;
    u32 settled_scale;

    previous_pos = *(StgPos *)(rec + 0x38); /* PS1-layout: the record's own f38 (StgPos) */
    *(u16 *)(rec + 0x38) += (spray->vel[0] += spray->accel[0]); /* PS1-layout: an unsigned update of the s16 at.x */
    *(u16 *)(rec + 0x3A) += (spray->vel[1] += spray->accel[1]); /* PS1-layout: an unsigned update of the s16 at.y */
    *(u16 *)(rec + 0x3C) += (spray->vel[2] += spray->accel[2]); /* PS1-layout: an unsigned update of the s16 at.z */
    next_pos = *(StgPos *)(rec + 0x38); /* PS1-layout: the record's own f38 (StgPos), a whole copy */
    StgFx_spray_tumble(rec);
    collision = Contact_move_effect(&next_pos, &previous_pos, 1, spray->type * 0xC + StgFx_spray_contact_bounds); /* PS1-layout: StgFx_spray_contact_bounds holds 0xC-byte rows */
    if (collision != 0) {
        *(u16 *)(rec + 0x38) = next_pos.x; /* PS1-layout: an unsigned store to the s16 at.x */
        *(u16 *)(rec + 0x3A) = next_pos.y; /* PS1-layout: an unsigned store to the s16 at.y */
        *(u16 *)(rec + 0x3C) = next_pos.z; /* PS1-layout: an unsigned store to the s16 at.z */
        if (collision & 0x1000) {
            spray->at.scale = (s32)((u32)spray->at.scale << 16) >> 17;
            if (((s32)((u32)spray->vel[1] << 16) >> 17) < 2) {
                spray->timer = 1;
                settled_scale = spray->at.scale;
                spray->vel[1] = 0;
                *(u16 *)(rec + 0x26) = 0; /* PS1-layout: the matrix block +0x18..+0x28 (padding in StgFxSpray) */
                *(u16 *)(rec + 0x24) = 0; /* PS1-layout: matrix block */
                *(u16 *)(rec + 0x22) = 0; /* PS1-layout: matrix block */
                *(u16 *)(rec + 0x1E) = 0; /* PS1-layout: matrix block */
                *(u16 *)(rec + 0x1C) = 0; /* PS1-layout: matrix block */
                *(u16 *)(rec + 0x1A) = 0; /* PS1-layout: matrix block */
                spray->state++;
                *(u16 *)(rec + 0x28) = settled_scale; /* PS1-layout: matrix block */
                *(u16 *)(rec + 0x20) = settled_scale; /* PS1-layout: matrix block */
                *(u16 *)(rec + 0x18) = settled_scale; /* PS1-layout: matrix block */
                RotMatrixY(*(s16 *)(rec + 0xC) /* PS1-layout: a signed read of the u16 angle */, (MATRIX *)(rec + 0x18)); /* PS1-layout: the matrix at +0x18 */
            }
            spray->vel[1] = (s32)((u32)spray->vel[1] << 16) >> 17;
        }
        Contact_reflect_speed((SVECTOR *)(rec + 0x2C), collision); /* PS1-layout: an owner extent, the SVECTOR (8 bytes) over vel[3] and accel[0] */
    }
    StgFx_spray_test_reach(rec);
}

/* Counts the byte at +0xB of the record down by one; when it reaches zero the byte at +8 goes up by 2 (PS1-layout). */
void StgFx_countdown_skip(u8 *rec) {
    StgFx *fx = (StgFx *)rec;
    u32 count;

    count = fx->f0B - 1;
    fx->f0B = count;
    if (!(count & 0xFF)) {
        fx->f08 = fx->f08 + 2;
    }
}

/* Counts the byte at +0xB down by one; when it reaches zero the byte at +8 (the state) goes up by 1. Same as StgFx_countdown_skip with a step of 1 instead of 2. */
void StgFx_countdown_next(u8 *rec) {
    StgFx *fx = (StgFx *)rec;

    fx->f0B--;
    if (fx->f0B == 0) {
        fx->f08++;
    }
}

/* Releases the kind 0x86 spray in state 4 when its countdown ends. */
void StgFx_spray_release(u8 *rec) {
    Pool_release_small_effect(rec);
}

/* Sets the record's halfwords at +0x2E = -0x28 and +0x34 = 5 and moves to the next state (byte +8 up by 1). Stage_pickup_take_hop does the same. */
void StgFx_spray_start_hop(u8 *rec) {
    *(s16 *)(rec + 0x2E) = -0x28; /* PS1-layout: a signed store to the u16 vel[1] */
    *(s16 *)(rec + 0x34) = 5; /* PS1-layout: a signed store to the halfword at +0x34 */
    ((StgFx *)rec)->f08++;
}

extern u16 StgFx_spray_scales[]; /* extent unknown; incomplete array preserves absolute addressing */

/* State 6 of the dispatcher StgFx_dispatch_spray (PS1-layout): clears the halfwords +0x1A..+0x26 of the record's matrix block, sets +0x18 and +0x28 to half of the signed halfword at +0x3E and +0x20 to the halfword itself, builds
 * the Y rotation 0x180 into the matrix at +0x18, then adds the halfword +0x34 to +0x2E and that sum to +0x3A, takes StgFx_spray_scales[byte +0xA] >> 3 off +0x3E and steps the state (byte +8) once +0x2E is not negative. */
void StgFx_spray_hop(u8 *rec) {
    StgFxSpray *spray = (StgFxSpray *)rec;
    s32 half_scale;

    /* PS1-layout: the matrix block +0x18..+0x28 (padding in StgFxSpray), the signed reads of +0x2E and +0x3E and the unsigned update of the s16 at.y (+0x3A) stay raw */
    *(s16 *)(rec + 0x26) = 0;
    *(s16 *)(rec + 0x24) = 0;
    *(s16 *)(rec + 0x22) = 0;
    *(s16 *)(rec + 0x1E) = 0;
    *(s16 *)(rec + 0x1C) = 0;
    *(s16 *)(rec + 0x1A) = 0;
    half_scale = *(s16 *)(rec + 0x3E) >> 1;
    *(s16 *)(rec + 0x28) = half_scale;
    *(s16 *)(rec + 0x18) = half_scale;
    *(u16 *)(rec + 0x20) = spray->at.scale;
    RotMatrixY(0x180, (MATRIX *)(rec + 0x18));
    spray->vel[1] += spray->accel[1];
    *(u16 *)(rec + 0x3A) += spray->vel[1];
    spray->at.scale -= StgFx_spray_scales[spray->type] >> 3;
    if (*(s16 *)(rec + 0x2E) >= 0) {
        spray->state++;
    }
}

/* Plays sound 0xCF at the record's own position (+0x38, a StgPos) with Sound_queue_command_at, then frees the record (Pool_release_small_effect). */
void StgFx_spray_finish(u8 *rec) {
    Sound_queue_command_at(0xCF, (StgPos *)(rec + 0x38)); /* PS1-layout: the record's own f38 (StgPos) */
    Pool_release_small_effect(rec);
}

/* The turn matrix of an effect record, the same as Stage_pickup_tumble (which has the same body) for the record this state handler belongs to: the matrix at +0x18 is copied to the stack, a random turn is added to the halfwords
 * +0xE (0x80 + rand() & 0x7F) and +0xC (0x40 + rand() & 0x3F) of the record, RotMatrix builds the rotation (x = +0xE, y = +0xC, z = 0) in the copy, ScaleMatrix scales it by the halfword +0x3E on all three axes,
 * and the copy goes back. */
void StgFx_spray_tumble(u8 *rec) {
    SVECTOR angles;
    MATRIX rotation;
    VECTOR scale;
    s32 random_bits;
    s32 uniform_scale;
    s32 turn_x;
    u8 *angle_x;
    int yaw_step; /* codegen: the constant 0x40 in an int local, as in Stage_pickup_tumble */

    rotation = *(MATRIX *)(rec + 0x18); /* PS1-layout: the matrix at +0x18 */
    random_bits = rand();
    turn_x = ((StgFxSpray *)rec)->angle_x + 0x80;
    angle_x = rec + 0xE; /* PS1-layout: the record's own fE, the halfword the next two lines work on */
    *(u16 *)angle_x = turn_x + (random_bits & 0x7F);
    angles.vx = *(u16 *)angle_x;
    yaw_step = 0x40;
    ((StgFxSpray *)rec)->angle = ((StgFxSpray *)rec)->angle + yaw_step + (random_bits & 0x3F);
    angles.vy = ((StgFxSpray *)rec)->angle;
    angles.vz = 0;
    RotMatrix(&angles, &rotation);
    uniform_scale = *(s16 *)(rec + 0x3E); /* PS1-layout: the record's own f3E */
    scale.vz = uniform_scale;
    scale.vy = uniform_scale;
    scale.vx = uniform_scale;
    ScaleMatrix(&rotation, &scale);
    *(MATRIX *)(rec + 0x18) = rotation; /* PS1-layout: the matrix at +0x18 */
}

extern u16 StgFx_spray_reaches[]; /* per entry: the reach of the pick-up box */
extern s16 Player_work2_pos_x[], Player_work2_pos_y[], Player_work2_pos_z[]; /* the second target's position (x, y, z): PL_WORK.pos (+0x14) of the second player record (Player_work + 0x5F4); extent unknown, [] keeps lui addressing */

/* Pick-up test of an effect record: with the reach r = StgFx_spray_reaches[byte +0xA], sets the state byte +8 to 5 when the player (Player_work.pos) is inside the record's box (the position at +0x38/+0x3A/+0x3C),
 * then again for the second target Player_work2_pos_x/y/z. Inside: as unsigned words, (x - rec.x) + r + 0x32 and (z - rec.z) + r + 0x32 do not exceed 2r + 0x64 and (y - rec.y) + r does not exceed 2r + 0x96. */
void StgFx_spray_test_reach(u8 *rec) {
    StgFxSpray *spray = (StgFxSpray *)rec;
    s32 reach = StgFx_spray_reaches[spray->type];

    if ((u32)(((PL_WORK *)Player_work)->pos.x - spray->at.x + reach + 0x32) <= (u32)(reach * 2 + 0x64)
        && (u32)(((PL_WORK *)Player_work)->pos.z - spray->at.z + reach + 0x32) <= (u32)(reach * 2 + 0x64)
        && (u32)(((PL_WORK *)Player_work)->pos.y - spray->at.y + reach) <= (u32)(reach * 2 + 0x96)) {
        spray->state = 5;
    }
    if ((u32)(Player_work2_pos_x[0] - spray->at.x + reach + 0x32) <= (u32)(reach * 2 + 0x64)
        && (u32)(Player_work2_pos_z[0] - spray->at.z + reach + 0x32) <= (u32)(reach * 2 + 0x64)
        && (u32)(Player_work2_pos_y[0] - spray->at.y + reach) <= (u32)(reach * 2 + 0x96)) {
        spray->state = 5;
    }
}

extern u16 StgFx_spray_angle_steps[]; /* angle step per count (4096 / count) */
extern u8 StgFx_spray_type_rows[][16]; /* rows of 16 bytes: record types picked by rand() & 0xF */
extern s16 StgFx_spray_horizontal_speeds[]; /* per type: the horizontal speed */
extern u16 StgFx_spray_vertical_speeds[]; /* per type: the vertical speed */
extern u32 StgFx_spray_variant_entry_0[]; /* the five entries picked by the odds bytes */
extern u32 StgFx_spray_variant_entry_1[];
extern u32 StgFx_spray_variant_entry_2[];
extern u32 StgFx_spray_variant_entry_3[];
extern u32 StgFx_spray_variant_entry_4[];

/* Sprays `count` (max 16) StgFx records from the pool (Pool_take_small_effect) round `pos`: angle steps from StgFx_spray_angle_steps, the type from row `row`
 * (max 5) of StgFx_spray_type_rows, speeds from rcos/rsin times StgFx_spray_horizontal_speeds[type], a random colour. Each odds byte (top first) is the chance of one of
 * the five entries StgFx_spray_variant_entry_0..StgFx_spray_variant_entry_4 at +0x44. Effect_scale_start calls it with count 3, odds 0x40404040, row 1.
 * Test: src/pc/functest/StgFx_spray.c. */
/* FAKEMATCH(param-copy, edited body): full-width parameter copies set the prologue save order; refused in MATCHING by [M14], admitted by user 2026-12-03 OF5-Q1 (b) */
void StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
    void *from = pos;
    u32 n = count;
    u32 step;
    u32 angle;
    u32 i;
    StgFxSpray *rec;
    u32 roll;
    u32 pick;
    u32 odds_sum;
    u32 type;

    if (n > 0x10) {
        n = 0x10;
    }
    if (row > 5) {
        row = 5;
    }
    step = StgFx_spray_angle_steps[n];
    angle = rand() & 0xFFF;
    for (i = 0; i < n; i++, angle += step) {
        rec = (StgFxSpray *)Pool_take_small_effect();
        if (rec == NULL) {
            continue;
        }
        rec->kind = 5;
        rec->f03 = 0;
        rec->f02 = 0x86;
        pick = rand() & 0xFF; /* a roll out of 256, against the odds bytes' running sum */
        odds_sum = odds >> 24;
        if (pick < odds_sum) {
            rec->entry = PS1_A(StgFx_spray_variant_entry_0);
            rec->variant = 0;
        } else if (pick < (odds_sum += (odds >> 16) & 0xFF)) {
            rec->entry = PS1_A(StgFx_spray_variant_entry_1);
            rec->variant = 1;
        } else if (pick < (odds_sum += (odds >> 8) & 0xFF)) {
            rec->entry = PS1_A(StgFx_spray_variant_entry_2);
            rec->variant = 2;
        } else if (pick < (odds_sum += odds & 0xFF)) {
            rec->entry = PS1_A(StgFx_spray_variant_entry_3);
            rec->variant = 3;
        } else {
            rec->f03 = 1;
            rec->entry = PS1_A(StgFx_spray_variant_entry_4);
            rec->variant = 4;
        }
        memcpy(&rec->at, from, 8);
        roll = rand();
        type = StgFx_spray_type_rows[row][roll & 0xF];
        rec->type = type;
        rec->at.scale = StgFx_spray_scales[type];
        rec->angle = roll & 0xFFF;
        rec->angle_x = roll >> 4;
        rec->vel[0] = (rcos(angle) * (StgFx_spray_horizontal_speeds[type] + (roll & 3))) >> 12;
        rec->vel[1] = StgFx_spray_vertical_speeds[type] + (roll & 3);
        rec->vel[2] = (rsin(angle) * (StgFx_spray_horizontal_speeds[type] + (roll & 3))) >> 12;
        rec->accel[0] = 0;
        rec->accel[2] = 0;
        rec->accel[1] = 5;
        switch (rand() & 3) {
        case 0:
            rec->colour = 0x606060;
            break;
        case 1:
            rec->colour = 0x8080;
            break;
        case 2:
            rec->colour = 0x20;
            break;
        case 3:
            rec->colour = 0x200000;
            break;
        }
    }
}

/* Returns the pool class of the actor record's id byte (+1): Pool_class_of_id's class (0 or 0x10 for an id below 0x20, else the top three bits,
 * 0xA0 folded into 0x80), the value Nearobj_lookup_id switches on to find the record's pool. No caller found in the asm (main or overlays); the local keeps its
 * old name. */
/* Equivalence test: src/pc/functest/Actor_get_id_class.c. */
/* FAKEMATCH(D12, edited body): identical return arms preserve the result copy in the epilogue (F2, 2026-11-18). */
s32 Actor_get_id_class(u8 *record) {
    s32 anim_class = Pool_class_of_id(record[1]); /* PS1-layout: the class/id byte +1. */

    if (anim_class >= 0) {
        return anim_class;
    } else {
        return anim_class;
    }
}

/* The identical twin of Actor_get_id_class (no caller found either): the pool class of the record's id byte (+1). */
/* Equivalence test: src/pc/functest/Actor_get_id_class.c. */
/* FAKEMATCH(D12, edited body): identical return arms preserve the result copy in the epilogue (F2, 2026-11-18). */
s32 Actor_get_id_class_b(u8 *record) {
    s32 anim_class = Pool_class_of_id(record[1]); /* PS1-layout: the class/id byte +1. */

    if (anim_class >= 0) {
        return anim_class;
    } else {
        return anim_class;
    }
}

extern u32 Stage_pickup_handlers[]; /* per record byte 8: PS1 code address of its handler (eight entries) */
extern u32 StgFx_cached_spray_phase;   /* compared with the scratchpad halfword at +2 */
extern u16 Stage_pickup_frame_uv0[]; /* four halfword tables of 4 entries, 8 bytes apart (one frame of the animation each): the halfwords of the packet's words +0x0C, +0x14, +0x1C, +0x24 */
extern u16 Stage_pickup_frame_uv1[];
extern u16 Stage_pickup_frame_uv2[];
extern u16 Stage_pickup_frame_uv3[];
extern u8 Stage_pickup_sprite_radii[]; /* per pickup type: radius consumed by the effect queue renderer */
void StgFx_refill_spray_entries(void);
u32 *Effect_take_sprite_primitive(void);

/* Dispatcher of one more kind of stage effect record (one of the 11 dispatchers listed at StgFx_dispatch_effect): calls the handler of the record's state (byte 8, Stage_pickup_handlers, eight entries), after StgFx_refill_spray_entries when
 * StgFx_cached_spray_phase differs from the scratchpad halfword at +2. Then, for a record with byte +3 set and flag 2, in the states 0..4, steps the animation frame (byte +9, 0..3) and puts one textured
 * quad (code 0x2C) into the packet Effect_take_sprite_primitive returns: the record's position words +0x38 / +0x3C, the four texture words from the frame tables Stage_pickup_frame_uv0.. and the word of the type (+0xA). */
void Stage_pickup_update(u8 *rec) {
    u32 uv0, uv1, uv2, uv3;
    s32 frame;
    u32 *packet;

    if (StgFx_cached_spray_phase != *(u16 *)MEMMAP_PTR(SCRATCHPAD(2))) {
        StgFx_refill_spray_entries();
    }
    PS1_FN(ObjFn, Stage_pickup_handlers[((StgFxSpray *)rec)->state])(rec);
    if (((StgFxSpray *)rec)->f03 != 0 && (((StgFxSpray *)rec)->kind & 2) && ((StgFxSpray *)rec)->state < 5) {
        rec[9]++;
        if (rec[9] >= 4) {
            rec[9] = 0;
        }
        frame = rec[9] * 4;
        uv0 = Stage_pickup_frame_uv0[frame];
        uv1 = Stage_pickup_frame_uv1[frame];
        uv2 = Stage_pickup_frame_uv2[frame];
        uv3 = Stage_pickup_frame_uv3[frame];
        PC_HOOK(key_part, 0);
        packet = Effect_take_sprite_primitive();
        packet[1] = 0x2C808080;
        packet[2] = *(u32 *)(rec + 0x38); /* PS1-layout: the record's position words, at.x and at.y read as one word */
        packet[4] = *(u32 *)(rec + 0x3C); /* PS1-layout: at.z and at.scale read as one word */
        packet[3] = uv0 | 0x3D080000;
        packet[5] = uv1 | 0xE0000;
        packet[7] = uv2;
        packet[9] = uv3;
        packet[6] = Stage_pickup_sprite_radii[((StgFxSpray *)rec)->type];
        packet[8] = 0;
    }
}

void Stage_pickup_tumble(u8 *rec);
void Stage_pickup_spin(u8 *rec);
void Stage_effect_pickup_test(u8 *rec);

/* The first step of a stage effect record (136 bytes): sets bit 1 of the flag byte, takes the stage-bank entry for the byte +3 (Table_lookup_entry_stage), counts the state byte +8 up,
 * starts the effect 0x9B at the record's own position (+0x38, a StgPos), then runs Stage_pickup_tumble (byte +3 not 0) or Stage_pickup_spin and Stage_effect_pickup_test, and sets the byte +0xB to 0xFF. */
void Stage_pickup_start(u8 *rec) {
    rec[0] |= 2;
    Table_lookup_entry_stage(rec, rec + 3);
    rec[8]++;
    Sound_queue_command_at(0x9B, (StgPos *)(rec + 0x38)); /* PS1-layout: the record's own f38 (StgPos) */
    if (rec[3] != 0) {
        Stage_pickup_tumble(rec);
    } else {
        Stage_pickup_spin(rec);
    }
    Stage_effect_pickup_test(rec);
    rec[0xB] = 0xFF;
}

extern u8 Stage_pickup_contact_rows[]; /* not $gp in the asm: size over 32 or unsized */

/* The move step of a stage effect record (524 bytes; st00-SQUARE): the velocities (halfwords +0x32, +0x34, +0x36) are added to the speeds (+0x2C, +0x2E, +0x30), which are added to the position (+0x38, +0x3A, +0x3C);
 * Stage_pickup_tumble (byte +3 not 0) or Stage_pickup_spin runs, and Contact_move_effect moves the old position to the new one against the stage (the table Stage_pickup_contact_rows, 0x30 bytes per kind and 0xC per entry). On a hit the position is the
 * answer of the collision; when the answer has bit 0x1000, or the countdown byte +0xB reaches 0, the vertical speed is halved, and below 2 the record restarts (countdown 0x96, matrix reset as Stage_pickup_spin, state byte +8 up);
 * Contact_reflect_speed turns the speed by the answer; Stage_effect_pickup_test closes. */
void Stage_pickup_move(u8 *rec) {
    StgPos dst;
    StgPos src;
    s32 hit;
    u32 scale;

    src = *(StgPos *)(rec + 0x38); /* PS1-layout: the record's own f38 (StgPos) */
    *(u16 *)(rec + 0x38) += (*(u16 *)(rec + 0x2C) += *(u16 *)(rec + 0x32));
    *(u16 *)(rec + 0x3A) += (*(u16 *)(rec + 0x2E) += *(u16 *)(rec + 0x34));
    *(u16 *)(rec + 0x3C) += (*(u16 *)(rec + 0x30) += *(u16 *)(rec + 0x36));
    dst = *(StgPos *)(rec + 0x38);
    if (rec[3] != 0) {
        Stage_pickup_tumble(rec);
    } else {
        Stage_pickup_spin(rec);
    }
    hit = Contact_move_effect(&dst, &src, 1, rec[3] * 0x30 + Stage_pickup_contact_rows + rec[0xA] * 0xC); /* PS1-layout: Stage_pickup_contact_rows is rows of 0x30 bytes per kind, 0xC per entry */
    if (hit != 0) {
        *(u16 *)(rec + 0x38) = dst.x;
        *(u16 *)(rec + 0x3A) = dst.y;
        *(u16 *)(rec + 0x3C) = dst.z;
        if ((hit & 0x1000) || --rec[0xB] == 0) {
            if (((s32)((u32)*(u16 *)(rec + 0x2E) << 16) >> 17) < 2) { /* PS1-layout */
                rec[0xB] = 0x96;
                PC_HOOK(drop_rest, rec);
                scale = *(u16 *)(rec + 0x3E);
                *(u16 *)(rec + 0x2E) = 0;
                *(u16 *)(rec + 0x26) = 0;
                *(u16 *)(rec + 0x24) = 0;
                *(u16 *)(rec + 0x22) = 0;
                *(u16 *)(rec + 0x1E) = 0;
                *(u16 *)(rec + 0x1C) = 0;
                *(u16 *)(rec + 0x1A) = 0;
                rec[8]++;
                *(u16 *)(rec + 0x28) = scale;
                *(u16 *)(rec + 0x20) = scale;
                *(u16 *)(rec + 0x18) = scale;
                RotMatrixY(*(s16 *)(rec + 0xC), (MATRIX *)(rec + 0x18)); /* PS1-layout: the matrix at +0x18 */
            }
            *(u16 *)(rec + 0x2E) = (s32)((u32)*(u16 *)(rec + 0x2E) << 16) >> 17; /* PS1-layout */
        }
        Contact_reflect_speed((SVECTOR *)(rec + 0x2C), hit); /* PS1-layout: speed vector at +0x2C */
    }
    Stage_effect_pickup_test(rec);
}

s32 Map_probe_floor(u8 *pos, s32 *vec, s32 dy, u32 cls); /* collide_moji_hud.c, asm */
extern u8 Stage_pickup_floor_clearances[]; /* the halfword at +0xA of the table entry: not $gp in the asm */

/* A stage effect record's step with a falling height (400 bytes; st00-SQUARE): the countdown byte +0xB counts down and, at 0, the state byte +8 goes up and the countdown restarts at 0x1E + (rand() & 7); Map_probe_floor probes the
 * floor under the record's position (+0x38) from the height speed +0x2E, and when the height +0x3A is above the floor less the entry's halfword at +0xA and 1, the speed grows by +0x34 and is added to the height; then
 * Contact_move_effect moves the old position (copied before to the stack) to the new one against the stage, Stage_effect_pickup_test closes and, for the kind 0, Stage_pickup_spin turns the matrix. */
void Stage_pickup_wait(u8 *rec) {
    StgFxSpray *spray = (StgFxSpray *)rec;
    StgPos old;
    s32 floor;
    s32 lim;
    s32 room; /* the height left between the floor (less the entry's limit) and the record's height */
    s32 speed;

    PC_HOOK(drop_wait, rec);
    spray->timer--;
    if (spray->timer == 0) {
        spray->state++;
        spray->timer = (rand() & 7) + 0x1E;
        PC_HOOK(drop_drawn, rec);
    }
    floor = Map_probe_floor(rec + 0x38 /* PS1-layout: the owner's position pointer */, (s32 *)(spray->f03 * 0x30 + Stage_pickup_contact_rows + spray->type * 0xC), *(s16 *)(rec + 0x2E) /* PS1-layout: a signed read of the u16 vel[1] */, 0xFFFF); /* PS1-layout: 0x30/0xC-byte table rows */
    lim = *(s16 *)(Stage_pickup_floor_clearances + spray->type * 0xC + spray->f03 * 0x30) + 1; /* PS1-layout: the halfword +0xA of a 0xC-byte table entry */
    room = floor - lim;
    old = *(StgPos *)(rec + 0x38); /* PS1-layout: the record's own f38 (StgPos), a whole copy */
    if (room > spray->at.y) {
        speed = spray->vel[1] + spray->accel[1];
        *(s16 *)(rec + 0x2E) = speed; /* PS1-layout: a signed store to the u16 vel[1] */
        spray->at.y = *(u16 *)(rec + 0x3A) + speed; /* PS1-layout: an unsigned read of the s16 at.y */
    }
    Contact_move_effect((StgPos *)(rec + 0x38), &old, 1, spray->f03 * 0x30 + Stage_pickup_contact_rows + spray->type * 0xC); /* PS1-layout: the owner's position pointer, 0x30/0xC-byte table rows */
    Stage_effect_pickup_test(rec);
    if (spray->f03 == 0) {
        Stage_pickup_spin(rec);
    }
}

/* The twin of Stage_pickup_wait (388 bytes; st00-SQUARE): the countdown byte +0xB counts down with bit 1 of the flag byte flipped each step (the record blinks) and, at 0, the state byte +8 goes up (no restart, no rand());
 * the fall, the collision move and the closing calls are the same. */
void Stage_pickup_blink(u8 *rec) {
    StgFxSpray *spray = (StgFxSpray *)rec;
    StgPos old;
    s32 floor;
    s32 lim;
    s32 room; /* the height left between the floor (less the entry's limit) and the record's height */
    s32 speed;
    u8 count; /* a byte: the asm wraps it at 8 bits (formlint: a wider local differs in 12 lines) */

    PC_HOOK(drop_blink, rec);
    count = spray->timer - 1;
    spray->kind ^= 2;
    spray->timer = count;
    if (count == 0) {
        spray->state++;
    }
    floor = Map_probe_floor(rec + 0x38 /* PS1-layout: the owner's position pointer */, (s32 *)(spray->f03 * 0x30 + Stage_pickup_contact_rows + spray->type * 0xC), *(s16 *)(rec + 0x2E) /* PS1-layout: a signed read of the u16 vel[1] */, 0xFFFF); /* PS1-layout: 0x30/0xC-byte table rows */
    lim = *(s16 *)(Stage_pickup_floor_clearances + spray->type * 0xC + spray->f03 * 0x30) + 1; /* PS1-layout: the halfword +0xA of a 0xC-byte table entry */
    room = floor - lim;
    old = *(StgPos *)(rec + 0x38); /* PS1-layout: the record's own f38 (StgPos), a whole copy */
    if (room > spray->at.y) {
        speed = spray->vel[1] + spray->accel[1];
        *(s16 *)(rec + 0x2E) = speed; /* PS1-layout: a signed store to the u16 vel[1] */
        spray->at.y = *(u16 *)(rec + 0x3A) + speed; /* PS1-layout: an unsigned read of the s16 at.y */
    }
    Contact_move_effect((StgPos *)(rec + 0x38), &old, 1, spray->f03 * 0x30 + Stage_pickup_contact_rows + spray->type * 0xC); /* PS1-layout: the owner's position pointer, 0x30/0xC-byte table rows */
    Stage_effect_pickup_test(rec);
    if (spray->f03 == 0) {
        Stage_pickup_spin(rec);
    }
}

/* Handler that frees its record (Pool_release_small_effect). */
void Stage_pickup_free(u8 *rec) {
    Pool_release_small_effect(rec);
}

/* Sets the record's halfwords at +0x2E = -0x28 and +0x34 = 5 and moves to the next state (byte +8 up by 1). StgFx_spray_start_hop does the same. */
void Stage_pickup_take_hop(u8 *rec) {
    *(s16 *)(rec + 0x2E) = -0x28;
    *(s16 *)(rec + 0x34) = 5;
    ((StgFx *)rec)->f08++;
}

extern u16 Stage_pickup_base_scales[]; /* per type: the halfword +0x3E */

/* The rising phase of a hopping effect record (the state after Stage_pickup_take_hop, which set the vertical speed +0x2E = -0x28 and the gravity +0x34 = 5): the
 * record's matrix at +0x18 is rebuilt each frame, scaled by the size halfword +0x3E (half of it on two axes, all of it on the third) and turned 0x180 about
 * Y; the height +0x3A moves by the speed, the speed grows by the gravity, the size shrinks by Stage_pickup_base_scales[type] / 8 (type = byte +0xA); once the speed is
 * no longer negative (the top of the arc) the state byte +8 goes up. Which effect it is is not known. Reached by the variant START-SQUP-HOLD. */
void Stage_pickup_take_rise(u8 *rec) {
    StgFxSpray *spray = (StgFxSpray *)rec;
    s32 half_size;
    s32 vspeed;

    /* PS1-layout: the matrix at +0x18 (nine halfwords, +0x18..+0x28; padding in StgFxSpray), the signed accesses of the u16 vel[1] (+0x2E), the signed read of the u16 at.scale (+0x3E) and the unsigned update of the s16 at.y (+0x3A) stay raw */
    *(s16 *)(rec + 0x26) = 0;
    *(s16 *)(rec + 0x24) = 0;
    *(s16 *)(rec + 0x22) = 0;
    *(s16 *)(rec + 0x1E) = 0;
    *(s16 *)(rec + 0x1C) = 0;
    *(s16 *)(rec + 0x1A) = 0;
    half_size = (s16)*(u16 *)(rec + 0x3E) >> 1;
    *(s16 *)(rec + 0x28) = half_size;
    *(s16 *)(rec + 0x18) = half_size;
    *(u16 *)(rec + 0x20) = spray->at.scale;
    RotMatrixY(0x180, (MATRIX *)(rec + 0x18));
    vspeed = spray->vel[1] + spray->accel[1];
    *(s16 *)(rec + 0x2E) = vspeed;
    *(u16 *)(rec + 0x3A) = *(u16 *)(rec + 0x3A) + vspeed;
    spray->at.scale = spray->at.scale - (Stage_pickup_base_scales[spray->type] >> 3);
    if (*(s16 *)(rec + 0x2E) >= 0) {
        spray->state++;
    }
}

/* Starts the effect 0x9D (0x9E when the byte at +3 is not 0) at the record's own position (+0x38, a StgPos) with Sound_queue_command_at, then frees the record (Pool_release_small_effect). */
void Stage_pickup_take_end(u8 *rec) {
    s32 id = 0x9D;

    if (((StgFxSpray *)rec)->f03 != 0) {
        id = 0x9E;
    }
    Sound_queue_command_at(id, (StgPos *)(rec + 0x38)); /* PS1-layout: the record's own f38 (StgPos) */
    Pool_release_small_effect(rec);
}

/* The turn matrix of a stage effect record, the arm of Stage_pickup_start / Stage_pickup_move for the byte +3 not 0 (the other arm is Stage_pickup_spin): the matrix at +0x18 is copied to the stack, a random turn is added to the halfwords
 * +0xE (0x80 + rand() & 0x7F) and +0xC (0x40 + rand() & 0x3F) of the record, RotMatrix builds the rotation (x = +0xE, y = +0xC, z = 0) in the copy, ScaleMatrix scales it by the halfword +0x3E on all three axes,
 * and the copy goes back. */
void Stage_pickup_tumble(u8 *rec) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    s32 r;
    s32 scale_v;
    s32 turn_x;
    u8 *angle_x;
    int ystep; /* codegen: the constant 0x40 in an int local (the plain constant differs by 7 lines, score 140; permuter 8 min) */

    mat = *(MATRIX *)(rec + 0x18); /* PS1-layout: the matrix at +0x18 */
    r = rand();
    turn_x = ((StgFxSpray *)rec)->angle_x + 0x80;
    angle_x = rec + 0xE; /* PS1-layout: the record's own fE, the halfword the next three lines work on */
    *(u16 *)angle_x = turn_x;
    *(u16 *)angle_x = *(u16 *)angle_x + (r & 0x7F);
    rot.vx = *(u16 *)angle_x;
    ystep = 0x40;
    ((StgFxSpray *)rec)->angle = ((StgFxSpray *)rec)->angle + ystep + (r & 0x3F);
    rot.vy = ((StgFxSpray *)rec)->angle;
    rot.vz = 0;
    RotMatrix(&rot, &mat);
    scale_v = *(s16 *)(rec + 0x3E); /* PS1-layout: the record's own f3E */
    scale.vz = scale_v;
    scale.vy = scale_v;
    scale.vx = scale_v;
    ScaleMatrix(&mat, &scale);
    *(MATRIX *)(rec + 0x18) = mat; /* PS1-layout: the matrix at +0x18 */
}

/* The turn matrix of a stage effect record (104 bytes), what Stage_pickup_start runs when the byte +3 is zero (the other arm is Stage_pickup_tumble): the 3x3 matrix at +0x18 is the scale matrix (the halfword +0x3E on the diagonal, zero elsewhere),
 * rotated about Y by the halfword +0xC, which then grows by 0x100. */
void Stage_pickup_spin(u8 *rec) {
    u32 scale = ((StgFxSpray *)rec)->at.scale;

    *(u16 *)(rec + 0x26) = 0;
    *(u16 *)(rec + 0x24) = 0;
    *(u16 *)(rec + 0x22) = 0;
    *(u16 *)(rec + 0x1E) = 0;
    *(u16 *)(rec + 0x1C) = 0;
    *(u16 *)(rec + 0x1A) = 0;
    *(u16 *)(rec + 0x28) = scale;
    *(u16 *)(rec + 0x20) = scale;
    *(u16 *)(rec + 0x18) = scale;
    RotMatrixY(*(s16 *)(rec + 0xC) /* PS1-layout: a signed read of the u16 angle */, (MATRIX *)(rec + 0x18)); /* PS1-layout: the matrix at +0x18 */
    ((StgFxSpray *)rec)->angle += 0x100;
}

extern u16 Pickup_reach[];   /* rows of four halfwords per kind f03, entry f0A: the reach of the record's trigger box (flat: the entry is not bounded to 4) */
extern u16 Pickup_amounts[]; /* rows of eight halfwords per mode byte Game_stage_mode: [0..3] the amount Game_zenny_add takes (kind 0) */
extern u16 Pickup_life_amounts[];     /* the same rows from their halfword 4: the first argument of Player_change_life (other kinds) */
extern s8 Game_stage_mode[];  /* the row of the two tables above (outside the gp window: [] keeps lui addressing) */

#ifdef NON_MATCHING
/* FUNCTIONAL (m7-retry41mfix): builds byte-identical, but the indexes reach past the linked objects (bound-overrun, user 2026-11-01): the
 * mode byte Game_stage_mode (signed) times 8 leaves Pickup_amounts (four halfwords; mode 1 reads 0x8008A688) and the fixture's mode -2 reads
 * before Pickup_life_amounts; the entry f0A is not bounded (kind 1 entry 4 reads 0x80097EFC, inside the angle-step table Stage_pickup_spray_angle_steps). No linked
 * object covers those reads, so the flat tables are not an honest extent (m7-retry41m r1 review, finding 1).
 * So that indexed form builds for the PS1 only (the PS1-exact arm below, [P21] two-arm form; ZERODIFF-Q1 (a), user 2026-12-16), and this PC body reads the halfwords the original
 * reads, at each table's address + 2 * index in the RAM image (inside main RAM for every kind, entry and mode byte: defined C; not a clamp).
 * The assembly-derived fixture is src/pc/functest/Stage_effect_pickup_test.c (rows -128 to 127, kinds and entries past the tables). */
/* The pick-up test of a stage effect record (296 bytes): with the reach r = the halfword of Pickup_reach for the kind f03 and the entry f0A, the player (Player_work_pos/C6/C8) is
 * inside the record's box (+0x38 StgPos) when, as unsigned words, (x - rec.x) + r + 0x32 and (z - rec.z) + r + 0x32 do not exceed 2r + 0x64 and (y - rec.y) + r does not exceed 2r + 0x96.
 * Then the state byte f08 is 5 and the kind 0 takes the amount Pickup_amounts[row Game_stage_mode * 8 + f0A] with Game_zenny_add (mode 0, selector 0), any other kind the amount of Pickup_life_amounts
 * with Player_change_life. */
/* PS1-layout: the halfword at table + 2 * i through the RAM image, for any index i (the extent past the linked tables is unproven). */
#define PICKUP_HALF(table, i) (*PS1_P(u16, PS1_A(table) + (u32)((s32)(i) * 2)))
void Stage_effect_pickup_test(u8 *rec) {
    StgPos *pos = (StgPos *)(rec + 0x38); /* PS1-layout: the record's own f38 */
    s32 kind = rec[3]; /* PS1-layout: the kind byte f03; four halfwords a kind */
    s32 entry = rec[0xA]; /* PS1-layout: the entry byte f0A */
    s32 dx = Player_work_pos[0] - pos->x;
    u32 reach = PICKUP_HALF(Pickup_reach, kind * 4 + entry);
    u32 rise;

    if ((u32)(dx + reach + 0x32) > (u32)(reach * 2 + 0x64)) {
        return;
    }
    if ((u32)(reach * 2 + 0x64) < (u32)(D_800B51C8[0] - pos->z + reach + 0x32)) {
        return;
    }
    rise = (u32)(D_800B51C6[0] - pos->y + reach);
    if (reach * 2 + 0x96 < rise) {
        return;
    }
    rec[8] = 5; /* PS1-layout: the state byte f08 */
    if (rec[3] == 0) { /* PS1-layout: the kind byte f03 */
        Game_zenny_add(PICKUP_HALF(Pickup_amounts, Game_stage_mode[0] * 8 + entry), 0, 0);
    } else {
        Player_change_life(PICKUP_HALF(Pickup_life_amounts, Game_stage_mode[0] * 8 + entry), 0);
    }
}
#undef PICKUP_HALF
#else
/* PS1EXACT(P5 bound-overrun): indexes Pickup_reach by the unbounded entry f0A and Pickup_amounts / Pickup_life_amounts by the signed mode byte Game_stage_mode, as the original */
void Stage_effect_pickup_test(u8 *rec) {
    u16 *table = Pickup_reach;
    StgPos *pos = (StgPos *)(rec + 0x38); /* PS1-layout: the record's own f38 */
    u16 *kind_row = table + rec[3] * 4; /* PS1-layout: the kind byte f03; four halfwords a kind */
    s32 entry = rec[0xA]; /* PS1-layout: the entry byte f0A */
    s32 dx = Player_work_pos[0] - pos->x;
    u32 reach = kind_row[entry];
    u16 *amounts;
    u32 rise;

    if ((u32)(dx + reach + 0x32) > (u32)(reach * 2 + 0x64)) {
        return;
    }
    if ((u32)(reach * 2 + 0x64) < (u32)(D_800B51C8[0] - pos->z + reach + 0x32)) {
        return;
    }
    rise = (u32)(D_800B51C6[0] - pos->y + reach);
    if (reach * 2 + 0x96 < rise) {
        return;
    }
    rec[8] = 5;
    if (rec[3] == 0) {
        amounts = Pickup_amounts + Game_stage_mode[0] * 8;
        Game_zenny_add(amounts[entry], 0, 0);
    } else {
        amounts = Pickup_life_amounts + Game_stage_mode[0] * 8;
        Player_change_life(amounts[entry], 0);
    }
}
#endif


extern u8 Stage_pickup_spray_type_rows[][16]; /* rows of 16 bytes: effect types (0..4 are real, more means none) picked by rand() & 0xF */
extern u16 Stage_pickup_spray_angle_steps[]; /* angle step per count (4096 / count) */
extern s16 Stage_pickup_spray_horizontal_speeds[]; /* per type: the horizontal speed */
extern u16 Stage_pickup_spray_vertical_speeds[]; /* per type: the vertical speed */
extern u32 Stage_pickup_spray_entries[]; /* 0x14-byte entries (five words) per type (the first spray) */
extern u32 Stage_pickup_spray_second_entry[]; /* the entry of the second spray */
void Pool_release_small_effect(u8 *rec);

/* Scatters two bursts of pickup drops around pos. The first word of the caller's selected row packs two byte pairs (count, type row), one pair for each burst.
 * Each count caps at 16. The first burst starts at a random angle, and the second starts a half turn past the first burst's end angle.
 * Each step can allocate a kind 0x87 record, using class byte 0 for the first burst and 1 for the second. A pick above type 4 returns the slot to the pool.
 * The step angle sets horizontal velocity. The type and random roll set the rotation, speed and size. */
void Stage_pickup_spray(void *pos, u32 spec) {
    u32 count;
    u32 step;
    u32 angle;
    u32 drop_index;
    u32 count_a = spec & 0xFF; /* & 0xFF NEEDED: without it 25 differing lines, 1028 -> 1024 B (formlint) */
    u32 row_a = (spec >> 8) & 0xFF; /* & 0xFF NEEDED: without it 21 differing lines, 1028 -> 1024 B (formlint) */
    u32 count_b = (spec >> 16) & 0xFF; /* & 0xFF NEEDED: without it 33 differing lines, 1028 -> 1024 B (formlint) */
    u32 row_b = spec >> 24;
    u8 *rec;
    u32 type_roll;
    u32 type;

    if (count_a > 0x10) {
        count = 0x10;
    } else {
        count = count_a;
    }
    step = Stage_pickup_spray_angle_steps[count];
    angle = rand() & 0xFFF;
    for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
        rec = Pool_take_small_effect();
        if (rec == NULL) {
            continue;
        }
        rec[0] = 0x15;
        rec[3] = 0;
        rec[2] = 0x87;
        rand();
        rec[9] = 0;
        memcpy(rec + 0x38, pos, 8); /* PS1-layout: the owner's 8-byte at (x, y, z, scale) as one memcpy destination */
        *(u16 *)(rec + 0x3A) -= 0x14;
        type_roll = rand();
        type = Stage_pickup_spray_type_rows[row_a][type_roll & 0xF];
        if (type >= 5) {
            Pool_release_small_effect(rec);
            continue;
        }
        rec[0xA] = type;
        *(u32 *)(rec + 0x44) = PS1_A(Stage_pickup_spray_entries + type * 5); /* PS1-layout: the entries of Stage_pickup_spray_entries are 0x14 bytes (five words) apart */
        ((StgFxSpray *)rec)->at.scale = Stage_pickup_base_scales[type];
        /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
        *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
        *(u16 *)(rec + 0xE) = type_roll >> 4;
        *(u16 *)(rec + 0x2C) = (rcos(angle) * (Stage_pickup_spray_horizontal_speeds[type] + (type_roll & 3))) >> 12;
        *(u16 *)(rec + 0x2E) = Stage_pickup_spray_vertical_speeds[type] + (type_roll & 3);
        ((StgFxSpray *)rec)->vel[2] = (rsin(angle) * (Stage_pickup_spray_horizontal_speeds[type] + (type_roll & 3))) >> 12;
        *(u16 *)(rec + 0x34) = 5;
        *(u16 *)(rec + 0x32) = 0;
        *(u16 *)(rec + 0x36) = 0;
        *(u32 *)(rec + 0x40) = 0x02808080;
        *(u16 *)(rec + 0x26) = 0;
        *(u16 *)(rec + 0x24) = 0;
        *(u16 *)(rec + 0x22) = 0;
        *(u16 *)(rec + 0x1E) = 0;
        *(u16 *)(rec + 0x1C) = 0;
        *(u16 *)(rec + 0x1A) = 0;
        *(u16 *)(rec + 0x18) = *(u16 *)(rec + 0x20) = *(u16 *)(rec + 0x28) = *(u16 *)(rec + 0x3E); /* PS1-layout: one +0x3E load stored to +0x28, +0x20, +0x18 */
    }
    if (count_b > 0x10) {
        count = 0x10;
    } else {
        count = count_b;
    }
    step = Stage_pickup_spray_angle_steps[count];
    angle = (angle + 0x800) & 0xFFF;
    for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
        rec = Pool_take_small_effect();
        if (rec == NULL) {
            continue;
        }
        rec[0] = 0x19;
        rec[3] = 1;
        rec[2] = 0x87;
        rand();
        ((StgFxSpray *)rec)->entry = PS1_A(Stage_pickup_spray_second_entry);
        rec[9] = 0;
        memcpy(rec + 0x38, pos, 8); /* PS1-layout: the owner's 8-byte at (x, y, z, scale) as one memcpy destination */
        type_roll = rand();
        type = Stage_pickup_spray_type_rows[row_b][type_roll & 0xF];
        if (type >= 5) {
            Pool_release_small_effect(rec);
            continue;
        }
        rec[0xA] = type;
        ((StgFxSpray *)rec)->at.scale = Stage_pickup_base_scales[type];
        /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
        *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
        *(u16 *)(rec + 0xE) = type_roll >> 4;
        *(u16 *)(rec + 0x2C) = (rcos(angle) * (Stage_pickup_spray_horizontal_speeds[type] + (type_roll & 3))) >> 12;
        *(u16 *)(rec + 0x2E) = Stage_pickup_spray_vertical_speeds[type] + (type_roll & 3);
        ((StgFxSpray *)rec)->vel[2] = (rsin(angle) * (Stage_pickup_spray_horizontal_speeds[type] + (type_roll & 3))) >> 12;
        *(u16 *)(rec + 0x32) = 0;
        *(u16 *)(rec + 0x36) = 0;
        ((StgFxSpray *)rec)->accel[1] = 5;
        *(u32 *)(rec + 0x40) = 0x02202020;
    }
}

extern u32 StgFx_spray_phase_words[]; /* four tables of 32 words, 0x80 bytes apart */
extern u32 D_8008A578[]; /* six words */

/* One entry of Stage_pickup_spray_entries (five words) from one table of 32 words: word j is word (phase + 10 * j) & 31.
 * Inlined four times by StgFx_refill_spray_entries; the 0x28-byte frame the original keeps there with nothing in it is
 * what cc1 2.7.2 leaves of the four inlined bodies (no other form gives it). */
static inline void StgFx_fill_spray_entry(u32 *entry, u32 *table, u32 phase) {
    entry[0] = table[phase & 0x1F];
    entry[1] = table[(phase + 10) & 0x1F];
    entry[2] = table[(phase + 20) & 0x1F];
    entry[3] = table[(phase + 30) & 0x1F];
    entry[4] = table[(phase + 40) & 0x1F];
}

/* Refills the per-type tables of the stage effects from the phase (the scratchpad halfword at +2, which it also remembers in StgFx_cached_spray_phase): word j of the entry of type k (Stage_pickup_spray_entries, 0x14
 * bytes per type, types 0..3) is word (phase + 10 * j) & 31 of the k-th table of 32 words (StgFx_spray_phase_words); then the six entries of Stage_pickup_spray_second_entry (four words each) repeat the six words of
 * D_8008A578, each four times (the asm loads the source word again before every store; the six source words and the 24 stores do not overlap). One entry pointer walks both tables. */
void StgFx_refill_spray_entries(void) {
    u32 phase = *(u16 *)MEMMAP_PTR(SCRATCHPAD(2));
    u32 *entry;
    u32 i;

    StgFx_cached_spray_phase = phase;
    entry = Stage_pickup_spray_entries;
    StgFx_fill_spray_entry(entry, StgFx_spray_phase_words, phase);
    entry += 5;
    StgFx_fill_spray_entry(entry, StgFx_spray_phase_words + 0x20, phase);
    entry += 5;
    StgFx_fill_spray_entry(entry, StgFx_spray_phase_words + 0x40, phase);
    entry += 5;
    StgFx_fill_spray_entry(entry, StgFx_spray_phase_words + 0x60, phase);
    entry = Stage_pickup_spray_second_entry;
    for (i = 0; i < 6; i++) {
        entry[0] = D_8008A578[i];
        entry[1] = D_8008A578[i];
        entry[2] = D_8008A578[i];
        entry[3] = D_8008A578[i];
        entry += 4;
    }
}

/* one word holding the per-kind table's address (memcard_save.c sets it); addressed absolutely in this file (absolute_externs, D1 amendment 2026-11-10, twenty-second) */
extern u32 D_80098844;
/* each holds the stored address of one of three more tables of rows (memcard_save.c sets them, declared there as one-word arrays); unsized here so that they are not $gp-relative */
extern u32 Stage_class_40_kind_table[];
extern u32 Stage_class_60_kind_table[];
extern u32 Stage_class_E0_kind_table[];
void Stage_pickup_spray(void *pos, u32 spec);

/* Selects a pickup drop list by animation class and entry byte.
 * Passes the first row's packed burst descriptor to Stage_pickup_spray.
 * Other animation classes drop nothing. */
void Stage_pickup_drop_first(void *record, void *position) {
    u8 *record_bytes = record;
    u32 table_address;
    u32 entry_offset;
    u32 rows_address;

    switch ((u32)Pool_class_of_id(((ObjHdr *)record_bytes)->pool_id)) {
    case 0x40:
        entry_offset = ((ObjHdr *)record_bytes)->kind * 4;
        table_address = Stage_class_40_kind_table[0];
        break;
    case 0x20:
        entry_offset = ((ObjHdr *)record_bytes)->kind * 4;
        table_address = D_80098844;
        break;
    case 0x60:
        entry_offset = ((ObjHdr *)record_bytes)->kind * 4;
        table_address = Stage_class_60_kind_table[0];
        break;
    case 0xE0:
        entry_offset = ((ObjHdr *)record_bytes)->kind * 4;
        table_address = Stage_class_E0_kind_table[0];
        break;
    default:
        return;
    }
    rows_address = *PS1_P(u32, entry_offset + table_address); /* PS1-layout: the entry's word, a PS1 address (4-byte entries) */
    Stage_pickup_spray(position, *PS1_P(u32, rows_address));
}


/* Looks up the pickup drop list as Stage_pickup_drop_first does, then chooses a
 * 16-byte row by row_index. Its first word describes the burst passed
 * to Stage_pickup_spray. */
void Stage_pickup_drop_row(void *record, void *position, s32 row_index) {
    u8 *record_bytes = record;
    u32 address;
    u32 entry_offset;
    u32 rows_address;

    switch ((u32)Pool_class_of_id(((ObjHdr *)record_bytes)->pool_id)) {
    case 0x40:
        entry_offset = ((ObjHdr *)record_bytes)->kind * 4; /* the table holds 4-byte entries (the PS1 address of a list of rows) */
        address = Stage_class_40_kind_table[0];
        break;
    case 0x20:
        entry_offset = ((ObjHdr *)record_bytes)->kind * 4;
        address = D_80098844;
        break;
    case 0x60:
        entry_offset = ((ObjHdr *)record_bytes)->kind * 4;
        address = Stage_class_60_kind_table[0];
        break;
    case 0xE0:
        entry_offset = ((ObjHdr *)record_bytes)->kind * 4;
        address = Stage_class_E0_kind_table[0];
        break;
    default:
        return;
    }
    rows_address = *PS1_P(u32, entry_offset + address); /* PS1-layout: the entry's word, a PS1 address */
    address = rows_address + row_index * 16; /* PS1-layout: the list holds 16-byte rows; the row's first word follows */
    Stage_pickup_spray(position, *PS1_P(u32, address));
}
