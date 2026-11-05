#include "common.h"
#include "ps1ptr.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"
#include "psyq/libgte.h"
#include "psyq/libc.h"
#include "actorhelpers.h"
#include "stgqueue.h"
#include "plwork.h"
#include "nearobj.h"

extern s8 D_800B56E4;
extern u8 Shl08_impact_variants[];
extern u32 Shl08_state_handlers[];

void func_80051BAC(u8 *rec);

/* Runs the shell state selected by f08, then queues its contact target and clears f7C.
 * Called by the shell overlay entry table; the state table is local to this shell.
 * Proposed Stg_dispatch_and_queue_contact; family copies outside this pool. */
void func_800D8804(StgRec *rec) {
    PS1_FN(StgFn, Shl08_state_handlers[rec->f08])(rec);
    func_80051BAC((u8 *)rec);
}

void func_8002F9C4(u8 *arg0, u8 *arg1);
void Shl08_register_collision(StgRec *rec);
extern u8 D_800D90CC[0x1C];

/* Initializes an aimed shot with random spread, a matrix and four saved trail positions.
 * Uses the player lifetime, registers collision and queues the firing sound.
 * Missing target coordinates clear homing mode and its near-object mask; runs as state 0. */
void Shl08_initialize_homing_shot(StgRec *rec) {
    SVECTOR transform_input;
    VECTOR direction;
    MATRIX *matrix;
    s32 pitch;

    rec->f78 = PS1_A(D_800D90CC);
    rec->fC4 = 0;
    *(u32 *)((u8 *)rec + 0xC8) = 0; /* PS1-layout */
    rec->f00 |= 6;
    rec->f06 |= 0x20;
    pitch = func_80039B80();
    transform_input.vx = pitch + ((rand() & 7) - 4) * 2;
    matrix = (MATRIX *)((u8 *)rec + 0x8C); /* PS1-layout */
    transform_input.vy = ((u16)rec->f64 & 0xFFF) + ((rand() & 7) - 4) * 2;
    transform_input.vz = 0;
    RotMatrixYXZ(&transform_input, matrix);
    transform_input.vx = 0;
    transform_input.vy = 0;
    transform_input.vz = -0x1000;
    ApplyMatrix(matrix, &transform_input, &direction);
    rec->f44 = direction.vx;
    rec->f46 = direction.vy;
    rec->f48 = direction.vz;
    direction.vy = 0x200;
    direction.vz = 0x200;
    direction.vx = 0x200;
    ScaleMatrix(matrix, &direction);
    rec->f4C = 0;
    rec->f4E = 0;
    rec->f50 = 0;
    rec->f7C = 0;
    rec->pos.x = *(u16 *)((u8 *)rec + 0x1E); /* PS1-layout: the upper half of the 16.16 x */
    *(u16 *)((u8 *)rec + 0xAC) = rec->pos.x; /* PS1-layout: fAC is a signed byte, the copy is a halfword */
    rec->pos.y = *(u16 *)((u8 *)rec + 0x22); /* PS1-layout */
    rec->fAE = rec->pos.y;
    rec->pos.z = *(u16 *)((u8 *)rec + 0x26); /* PS1-layout */
    rec->fB0 = rec->pos.z;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    *(StgPos *)((u8 *)rec + 0xD4) = rec->pos; /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xDC) = *(StgPos *)((u8 *)rec + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xE4) = *(StgPos *)((u8 *)rec + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xEC) = *(StgPos *)((u8 *)rec + 0xE4); /* PS1-layout */
    rec->fB4 = 0x808080;
    func_8002F9C4((u8 *)rec, 0);
    if (rec->f03 >= 0x80 && (*(u32 *)((u8 *)rec + 0xBC) /* PS1-layout */ | (u32)rec->fC0) == 0) {
        Nearobj_mask_clear(rec->f0D);
        rec->f03 = 0;
    }
    rec->f0B = func_80037634(D_800B51B0, 8);
    rec->f08 = rec->f08 + 1;
    Shl08_register_collision(rec);
    func_8001A050(0x12D, &rec->pos);
}

void Shl08_spawn_impact(ShlSrc *src);
void Shl08_draw_trail(StgRec *rec);
extern s8 D_800B56E6;
extern u16 Shl08_speed_scales[];

/* Updates shot history, steering toward stored target coordinates while homing is active.
 * Advances by the selected speed, registers collision and draws its saved-position trail.
 * Contact emits an impact and continues the step; expiration releases the shot. */
void Shl08_update_homing_shot(StgRec *rec) {
    VECTOR target_delta;
    SVECTOR target_direction;
    SVECTOR steered_direction;
    u8 *display;
    s32 speed_scale;
    u16 x, y, z; /* each loaded halfword is held for both of its stores: re-reading pos.x costs an extra load */

    if (func_80037694((u8 *)rec, 0x20) != 0 || rec->f7C != 0) {
        func_80031930((u8 *)rec);
        if (rec->f03 >= 0x80) {
            Nearobj_mask_clear(rec->f0D);
        }
        Shl08_spawn_impact((ShlSrc *)rec);
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    /* each slot is copied from the one before it */
    *(StgPos *)((u8 *)rec + 0xEC) = *(StgPos *)((u8 *)rec + 0xE4); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xE4) = *(StgPos *)((u8 *)rec + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xDC) = *(StgPos *)((u8 *)rec + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xD4) = rec->pos; /* PS1-layout */
    display = (u8 *)rec + 0x88; /* PS1-layout */
    if (rec->f0B-- != 0) {
        if (rec->f03 >= 0x80) {
            if ((*(u32 *)((u8 *)rec + 0xBC) /* PS1-layout */ | (u32)rec->fC0) != 0) {
                target_delta.vx = rec->fBC - rec->pos.x;
                target_delta.vy = rec->fBE - rec->pos.y;
                target_delta.vz = (s16)rec->fC0 - rec->pos.z;
                if ((u32)(target_delta.vx + 0x687E) > 0xD0FC || (u32)(target_delta.vy + 0x687E) > 0xD0FC || (u32)(target_delta.vz + 0x687E) > 0xD0FC) {
                    target_delta.vx = target_delta.vx >> 2;
                    target_delta.vy = target_delta.vy >> 2;
                    target_delta.vz = target_delta.vz >> 2;
                }
                VectorNormalS(&target_delta, &target_direction);
                PS1_RESIDUE(target_direction.pad); /* VectorNormalS leaves the halfword after the three coordinates alone: stack residue on the PS1, which func_80033F04 copies on; zero on the host */
                func_80033F04(&steered_direction, &target_direction, (SVECTOR *)((u8 *)rec + 0x44) /* PS1-layout */, 0x424, 0x0F746EA4);
                *(SVECTOR *)((u8 *)rec + 0x44) = steered_direction; /* PS1-layout */
            } else {
                Nearobj_mask_clear(rec->f0D);
                rec->f03 = 0;
            }
        }
        speed_scale = Shl08_speed_scales[D_800B56E6];
        rec->f1C = rec->f1C + rec->f44 * speed_scale * 0x10;
        x = *(u16 *)((u8 *)rec + 0x1E); /* PS1-layout: the upper half of the 16.16 x */
        rec->f20 = rec->f20 + rec->f46 * speed_scale * 0x10;
        rec->pos.x = x;
        rec->f24 = rec->f24 + rec->f48 * speed_scale * 0x10;
        *(u16 *)(display + 0x24) = x; /* PS1-layout */
        y = *(u16 *)((u8 *)rec + 0x22); /* PS1-layout */
        rec->pos.y = y;
        *(u16 *)(display + 0x26) = y; /* PS1-layout */
        z = *(u16 *)((u8 *)rec + 0x26); /* PS1-layout */
        rec->pos.z = z;
        *(u16 *)(display + 0x28) = z; /* PS1-layout */
    } else {
        func_80031930((u8 *)rec);
        if (rec->f03 >= 0x80) {
            Nearobj_mask_clear(rec->f0D);
        }
        return;
    }
    Shl08_register_collision(rec);
    Shl08_draw_trail(rec);
}

/* Registers current and previous shot positions with extent 0x30.
 * The player's slot-8 value supplies the contact tag; f0C selects mask 0x6000 or 0x4000.
 * Called at initialization and after each live flight step. */
void Shl08_register_collision(StgRec *rec) {
    s16 previous_pos[4]; /* func_8003430C copies 8 bytes from its third argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 contact_value;

    PS1_RESIDUE(previous_pos[3]);
    contact_value = func_800375D4(D_800B51B0, 8);
    previous_pos[0] = *(u16 *)((u8 *)rec + 0x2C); /* PS1-layout: the copy of the position at +0x2C */
    previous_pos[1] = *(u16 *)((u8 *)rec + 0x2E); /* PS1-layout */
    previous_pos[2] = *(u16 *)((u8 *)rec + 0x30); /* PS1-layout */
    if (rec->f0C != 0) { /* matching: the large func_8003430C call is written in both arms (one call with a local `s32 flag`, assigned from `rec->f0C` just before it, changes 21 listing lines and shrinks the function from 212 to 180 bytes) */
        func_8003430C((u8 *)rec + 0x14 /* PS1-layout */, 0x30, (u8 *)previous_pos, 0x30, 0x200, 0x6000, rec->f01, (u8 *)rec + 0xC4 /* PS1-layout */, contact_value | 0x88000000, 0, 0x80);
    } else {
        func_8003430C((u8 *)rec + 0x14 /* PS1-layout */, 0x30, (u8 *)previous_pos, 0x30, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xC4 /* PS1-layout */, contact_value | 0x88000000, 0, 0x80);
    }
}

/* Allocates an impact effect at the source position after shot contact.
 * Shl08_impact_variants selects the effect variant using D_800B56E4. */
void Shl08_spawn_impact(ShlSrc *src) {
    StgFx *fx;
    u8 variant;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        variant = Shl08_impact_variants[D_800B56E4];
        fx->f0E = 1;
        fx->f0D = variant;
        fx->f38.x = src->h14;
        fx->f38.y = src->h16;
        fx->f38.z = src->h18;
    }
}

/* A 0x20-byte slot of the line buffer func_8002D4B8 hands out: a shaded 3D line (LINE_G2 code 0x52) from one position to the next, the two z
 * values packed in one word and a texture-page word (PS1-layout, 0x20 bytes). */
typedef struct {
    u32 xy0;        /* 0x00, the x and y halfwords of the first position */
    u32 rgb0;       /* 0x04, colour | code 0x52 */
    u32 xy1;        /* 0x08 */
    u32 rgb1;       /* 0x0C */
    u32 z;          /* 0x10, (z0 << 16) | z1 */
    u32 f14;        /* 0x14 */
    u32 tpage;      /* 0x18, 0xE1000020 */
    u32 f1C;        /* 0x1C */
} ShlTrailLine;
PS1_LAYOUT(ShlTrailLine, 0x20);

u32 *func_8002D4B8(void);
extern u32 Shl08_trail_colours[5]; /* the trail colours, brightest first */

/* Queues four shaded 3D lines from the shot through its four saved positions.
 * Uses Shl08_trail_colours for fading colours; unavailable line-buffer slots are skipped.
 * Called after each live flight step. */
void Shl08_draw_trail(StgRec *rec) {
    ShlTrailLine *line;
    u8 *segment;
    s32 segment_index;

    line = (ShlTrailLine *)func_8002D4B8();
    if (line != NULL) {
        line->xy0 = *(u32 *)&rec->pos;
        line->rgb0 = Shl08_trail_colours[1] | 0x52000000;
        line->xy1 = *(u32 *)((u8 *)rec + 0xD4); /* PS1-layout: the x and y of the first saved position */
        line->rgb1 = Shl08_trail_colours[0];
        line->z = ((u32)(s32)rec->pos.z << 16) | *(u16 *)((u8 *)rec + 0xD8); /* PS1-layout */
        line->tpage = 0xE1000020; /* stored after z: written before it, the constant's store moves ahead of z's loads and takes another register (13 lines per block) */
    }
    for (segment_index = 0; segment_index < 3; segment_index++) {
        line = (ShlTrailLine *)func_8002D4B8();
        if (line != NULL) {
            segment = (u8 *)rec + segment_index * 8; /* PS1-layout: segment segment_index runs between the saved positions at +0xD4 + segment_index * 8 and the next one */
            line->xy0 = *(u32 *)(segment + 0xD4); /* PS1-layout */
            line->rgb0 = Shl08_trail_colours[segment_index + 2] | 0x52000000;
            line->xy1 = *(u32 *)(segment + 0xDC); /* PS1-layout */
            line->rgb1 = Shl08_trail_colours[segment_index + 1];
            line->z = ((u32)*(s16 *)(segment + 0xD8) << 16) | *(u16 *)(segment + 0xE0); /* PS1-layout */
            line->tpage = 0xE1000020; /* stored after z, as above */
        }
    }
}
