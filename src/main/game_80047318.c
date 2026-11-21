#include "common.h"
#include "nearobj.h"
#include "psyq/libgte.h"
#include "ps1ptr.h"
#include "plwork.h"
#include "psyq/libc.h"

typedef void ObjFn(u8 *rec);
s32 func_800482A8(u8 *rec);
void func_8001A008(u16 id, s32 word_a, s32 word_b);

extern u32 D_8008A708[]; /* per record byte, PS1 code address of its handler */

/* Calls the handler for the record's state: byte 8 of the record indexes the table D_8008A708 of PS1 code addresses. Three dispatchers have this
 * shape (this one, func_80047D9C with D_8008A724, func_80048354 with D_8008A76C), and the three addresses are entries 8 to 10 of the 11-word table at
 * 0x80089A58 that also lists the dispatchers of game_80043F34.c; what reads that table is not identified, so whether the three serve one object
 * type is unknown. */
void func_80047318(u8 *rec) {
    PS1_FN(ObjFn, D_8008A708[rec[8]])(rec); /* PS1-layout: the byte 8 of the record */
}

/* Effect_start_scale (proposed). Initializes the effect record from its kind and mode bytes.
 * Sets motion, color, matrix and scale, with optional spray or child spawns;
 * advances state and emits the distance-gated sound when appropriate. */
#ifdef NON_MATCHING
#include "stgpos.h"
/* FUNCTIONAL: initializes the scale effect or its special spray variant. 71 differing lines (score 3948), 868 / 848 B: gcc
 * cross-jumps the identical tails of cases 4/5/6 and of the 0x80 arm, which the original keeps apart, and the child position
 * goes through an eight-byte stack temporary (parent and child records may overlap; docs/hard-m7-cgen1g.md).
 * Equivalence test: src/pc/functest/func_80047354.c. */
void func_80047C84(u8 *rec);
void StgFx_spray(void *pos, u32 count, u32 odds, u32 row);
void func_8002F9C4(u8 *rec, u8 *mode);
u8 *func_80031618(void);
void func_800398E0(s32 power);
s32 func_8004920C(s16 *pos);
s32 Math_distance_3s16(s16 *a, s16 *b);
s32 func_8001A050(s32 id, StgPos *pos);
extern s16 D_800B51C4[];
/* PS1-layout: 0x48-byte effect records, state bytes +0..C, matrix +18,
 * position +38, scale +3E, colour +40 and velocity halfwords +44/+46. */
void func_80047354(u8 *rec) {
    s32 mode, entry;
    /* PS1-layout: effect record: state bytes +0..C; matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46; radial base +1C..21, angles +28, counters +38. */
    if (rec[3] == 0xFF) {
        /* PS1-layout: effect record: state bytes +0..C; matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46; radial base +1C..21, angles +28, counters +38. */
        rec[0] = 3;
        *(u32 *)(rec + 0x18) = 0x2C808080;
        rec[8] = 3;
        *(u32 *)(rec + 0x1C) = *(u32 *)(rec + 0x38);
        *(u16 *)(rec + 0x20) = *(u16 *)(rec + 0x3C);
        func_80047C84(rec);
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
        func_800398E0(30);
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
            if ((s32)((u32)func_8004920C((s16 *)(rec + 0x38)) - (u32)*(s16 *)(rec + 0x3A)) < 30)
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_80047318", func_80047354);
#endif

extern u32 D_8008A718[]; /* per record byte, PS1 code address of its handler */
extern u8 D_800986D8[];

/* The draw step of a stage effect record (252 bytes): the handler for the state in byte 9 (table D_8008A718 of PS1 code addresses) runs, then func_800341BC appends one near-object record at the position +0x38
 * with half the scale +0x3E, the kind in byte 1 and the shape D_800986D8; the flag word 0x10000008 is 0x30000000 for the type 6, and the fourth argument is 0xA000 instead of 0xC000 when bit 0x40 of byte 3 is set. */
void func_800476A4(u8 *rec) {
    PS1_FN(ObjFn, D_8008A718[rec[9]])(rec); /* PS1-layout */
    if (rec[3] & 0x40) { /* PS1-layout */
        func_800341BC(rec + 0x38 /* PS1-layout */, *(s16 *)(rec + 0x3E) /* PS1-layout */ / 2, 0, 0xA000, rec[1] /* PS1-layout */, D_800986D8, 0x10000008, 0, 0x80); /* PS1-layout */
    } else if (rec[3] == 6) { /* PS1-layout */
        func_800341BC(rec + 0x38 /* PS1-layout */, *(s16 *)(rec + 0x3E) /* PS1-layout */ / 2, 0, 0xC000, rec[1] /* PS1-layout */, D_800986D8, 0x30000000, 0, 0x80); /* PS1-layout */
    } else {
        func_800341BC(rec + 0x38 /* PS1-layout */, *(s16 *)(rec + 0x3E) /* PS1-layout */ / 2, 0, 0xC000, rec[1] /* PS1-layout */, D_800986D8, 0x10000008, 0, 0x80); /* PS1-layout */
    }
}

/* Steps the effect record dispatched by func_800476A4 through D_8008A718.
 * Updates scale/velocity, grey colour and state bytes, rebuilds its matrix
 * and calls RotMatrixY. Effect kind unknown. Proposed: Effect_step_scale_fade. */
#ifdef NON_MATCHING
/* FUNCTIONAL: 88 differing lines, 1064/1064 bytes (score 3270).
 * Per-case motion/colour stores and the typed effect fields follow the asm;
 * matrix setup and register allocation still differ. */
/* Scale/fade effect with a rotation matrix and paired speed/acceleration. */
typedef struct {
    s16 speed, accel;
} ScaleMotion;
PS1_LAYOUT(ScaleMotion, 4);
typedef struct {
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
void func_800477A0(u8 *rec) {
    ScaleFadeRecord *fx = (ScaleFadeRecord *)rec;
    ScaleMotion *motion = &fx->motion;
    s32 mode = fx->mode & 0xF;
    s32 grey;
    u32 colour;
    u32 *matrix;

    switch (mode) {
    default:
    case 0:
    case 3:
        grey = 0x80;
        motion->speed = (u16)motion->speed + (u16)motion->accel;
        fx->scale = (u16)fx->scale + (u16)motion->speed;
        if (motion->speed <= 0) {
            if (fx->scale < 100) {
                fx->scale = 0;
                fx->state++;
            }
            motion->accel = 0;
            motion->speed = -10;
            if (fx->scale < 0x100)
                grey = fx->scale - 100;
        }
        colour = (u32)grey;
        fx->colour = 0x02000000 | colour | (colour << 8) | (colour << 16);
        break;
    case 1:
        grey = 0x80;
        motion->speed = (u16)motion->speed + (u16)motion->accel;
        fx->scale = (u16)fx->scale + (u16)motion->speed;
        if (fx->scale < 0) {
            fx->scale = 0;
            fx->state++;
        }
        if (motion->speed <= 0 && fx->scale < 0x100)
            grey = fx->scale >> 1;
        colour = (u32)grey;
        fx->colour = 0x02000000 | colour | (colour << 8) | (colour << 16);
        break;
    case 2:
        grey = 0x80;
        motion->speed = (u16)motion->speed + (u16)motion->accel;
        fx->scale = (u16)fx->scale + (u16)motion->speed;
        if (motion->speed <= 0) {
            fx->scale = 0;
            fx->state++;
        }
        if (fx->scale >= 0x10F) {
            fx->fade += 14;
            grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
        }
        colour = (u32)grey;
        fx->colour = 0x02000000 | colour | (colour << 8) | (colour << 16);
        break;
    case 4:
        grey = 0x80;
        motion->speed = (u16)motion->speed + (u16)motion->accel;
        fx->scale = (u16)fx->scale + (u16)motion->speed;
        if (motion->speed <= 0) {
            if (fx->scale < 100) {
                fx->scale = 0;
                fx->state++;
            }
            motion->accel = 0;
            motion->speed = -20;
            if (fx->scale <= 0x400)
                grey = fx->scale >> 3;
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
        grey = 0x80;
        motion->speed = (u16)motion->speed + (u16)motion->accel;
        fx->scale = (u16)fx->scale + (u16)motion->speed;
        if (fx->scale > 0x800) {
            fx->fade += 10;
            grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
        }
        colour = (u32)grey;
        fx->colour = 0x02000000 | colour | (colour << 8) | (colour << 16);
        if (grey == 0) {
            fx->scale = 0;
            fx->state++;
        }
        break;
    }
    /* Packed clears include matrix padding; typing the first diagonal too gives 157 lines off. */
    matrix = (u32 *)(rec + 0x18); /* PS1-layout */
    matrix[0] = matrix[2] = matrix[4] = 0x1000;
    matrix[1] = matrix[3] = matrix[5] = matrix[6] = matrix[7] = 0;
    *(u16 *)(rec + 0x18) = fx->scale; /* PS1-layout */
    fx->mat.m[1][1] = fx->scale;
    fx->mat.m[2][2] = fx->scale;
    fx->angle++;
    RotMatrixY((s32)fx->angle * 128, &fx->mat);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80047318", func_800477A0);
#endif

/* Does nothing (an empty handler slot). */
void func_80047BC8(void) {
}

/* Does nothing (an empty handler slot). */
void func_80047BD0(void) {
}

void func_80031988(u8 *rec);

/* Handler that frees its record: calls func_80031988 (returns the record to its 0x48-byte pool). */
void func_80047BD8(u8 *rec) {
    func_80031988(rec);
}

/* The distance between two points of three halfwords each: SquareRoot0 of the sum of the squared differences. */
s32 Math_distance_3s16(s16 *a, s16 *b) {
    s32 dx = a[0] - b[0];
    s32 dy = a[1] - b[1];
    s32 dz = a[2] - b[2];

    return SquareRoot0(dx * dx + dy * dy + dz * dz);
}

void func_80047CD8(u8 *rec);

/* Handler that only forwards its record to func_80047CD8 (asm). */
void func_80047C64(u8 *rec) {
    func_80047CD8(rec);
}

extern u8 D_8008A6CC[], D_8008A6CD[], D_8008A6CE[], D_8008A6CF[]; /* not $gp in the asm: [] */
extern u32 D_8008A6C8[];

/* Sets a record's start state: byte 9 = 0, and from the five initial values at D_8008A6C8..D_8008A6CF: the word at +0x14, bytes +0xA, +0x22, +0x23
 * and the halfword at +0x24 (the one from the byte D_8008A6CC). What the values mean is not known. */
void func_80047C84(u8 *rec) {
    rec[9] = 0;
    rec[0xA] = D_8008A6CD[0];
    *(u32 *)(rec + 0x14) = D_8008A6C8[0];
    rec[0x22] = D_8008A6CE[0];
    rec[0x23] = D_8008A6CF[0];
    *(u16 *)(rec + 0x24) = D_8008A6CC[0];
}

/* Steps a record through the 8-byte table at D_8008A6C8 (PS1-layout): counts byte +0xA down, and when it reaches 0 steps byte +9 on and reloads the record from that row; a row whose count byte
 * D_8008A6CD is 0 ends the record (func_80031988). Rows have the same layout func_80047C84 reads for row 0. `step` is a u8: as a u32 or s32 it drops the mask and the function is 192 B instead of 196 B. */
void func_80047CD8(u8 *rec) {
    u8 step;

    /* PS1-layout: the record's count +0xA, row +9, word +0x14, bytes +0x22, +0x23, halfword +0x24 */
    /* codegen: `step * 8` is written out at each use; one `s32 i = step * 8` local sends the table reads through $a1 and adds a move (10 differing lines, same 196 B) */
    rec[0xA]--;
    if (rec[0xA] == 0) {
        step = rec[9] + 1; /* PS1-layout */
        rec[9] = step; /* PS1-layout */
        rec[0xA] = D_8008A6CD[step * 8]; /* PS1-layout */
        if (rec[0xA] == 0) { /* PS1-layout */
            func_80031988(rec);
            return;
        }
        *(u32 *)(rec + 0x14) = *(u32 *)((u8 *)D_8008A6C8 + step * 8); /* PS1-layout */
        rec[0x22] = D_8008A6CE[step * 8]; /* PS1-layout */
        rec[0x23] = D_8008A6CF[step * 8]; /* PS1-layout */
        *(u16 *)(rec + 0x24) = D_8008A6CC[step * 8]; /* PS1-layout */
    }
}

extern u32 D_8008A724[]; /* per record byte, PS1 code address of its handler */

/* Calls D_8008A724[byte 8 of the record]; same shape as func_80047318 (entry 9 of the table at 0x80089A58), relationship to it unknown. */
void func_80047D9C(u8 *rec) {
    PS1_FN(ObjFn, D_8008A724[rec[8]])(rec); /* PS1-layout: the byte 8 of the record */
}

/* Eight yaw angles (12-bit) and the slot number of each, at byte 0x28 of the record. */
typedef struct {
    u16 yaw[8];
    u16 slot[8];
} YawSlots;
PS1_LAYOUT(YawSlots, 0x20);

/* Once the step test func_800482A8 is false: sets record flag 0x20, fills eight slots with their index and a yaw near
 * the player's (random: +0x80..+0x17F of it if byte 3 is set, else -0x100..-1), requests sound 0x8D, sets state byte 8 to 1. */
void func_80047DD8(u8 *rec) {
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    YawSlots *ys = (YawSlots *)(rec + 0x28); /* PS1-layout */
    u8 i; /* NEEDED: the asm shows the width: andi 0xFF after each increment (u32/s32 gives 216 B) */

    /* NEEDED (u8): the asm masks the call's result with andi 0xFF before the test */
    if (!(u8)func_800482A8(rec)) {
        rec[6] |= 0x20; /* PS1-layout */
        for (i = 0; i < 8; i++) {
            ys->slot[i] = i;
            if (rec[3] != 0) { /* PS1-layout */
                ys->yaw[i] = ((u16)player->rot.y + 0x80 + (rand() & 0xFF)) & 0xFFF; /* NEEDED (& 0xFF): the asm masks rand()'s low byte; without it 236 B */
            } else {
                ys->yaw[i] = (player->rot.y + (-0x100 + (rand() & 0xFF))) & 0xFFF; /* NEEDED (& 0xFF): same as the branch above */
            }
        }
        func_8001A008(0x8D, 0, 0);
        rec[8] = 1; /* PS1-layout */
    }
}

u32 *func_8002D4B8(void);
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
    if ((u8)func_800482A8(rec)) return;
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
                u32 *packet = func_8002D4B8();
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
    func_8001A008(0x8D, 0, 0);
}

/* Handler that ends its record: calls func_8001A008(0x8F, 0, 0), clears the record's first byte and frees it with func_80031988. */
void func_80048268(u8 *rec) {
    func_8001A008(0x8F, 0, 0);
    rec[0] = 0;
    func_80031988(rec);
}

extern u8 D_800B51B9[];
extern u16 D_800B52CC[], D_800B52D8[], D_800B52DA[]; /* unsized: addressed with lui, outside the gp window */

/* A handler step: with D_800B51B9 equal to 3 it tests the mask D_800B52CC against D_800B52DA and D_800B52D8 (the order depends on rec byte 3) and
 * returns 1 when it overlaps both, 0 when it overlaps the first but not the second; in every other case (D_800B51B9 not 3, or no overlap with the first)
 * it sets rec byte 8 to 2 and returns 1. The meaning of the three halfwords is not read yet. */
s32 func_800482A8(u8 *rec) {
    u32 mask;

    if (D_800B51B9[0] == 3) {
        if (rec[3] != 0) { /* PS1-layout: record bytes +3 and +8 */
            mask = D_800B52CC[0];
            if ((D_800B52DA[0] & mask) != 0) {
                if ((D_800B52D8[0] & mask) != 0) {
                    return 1;
                }
                goto zero; /* a shared `return 0` after the set-up path; adjacent `return 1` / `return 0` fold into an sltu */
            }
        } else {
            mask = D_800B52CC[0];
            if ((D_800B52D8[0] & mask) != 0) {
                if ((D_800B52DA[0] & mask) != 0) {
                    return 1;
                }
                goto zero;
            }
        }
    }
    rec[8] = 2; /* PS1-layout */
    return 1;
zero:
    return 0;
}

extern u32 D_8008A76C[]; /* per record byte, PS1 code address of its handler */

/* Calls D_8008A76C[byte 8 of the record]; same shape as func_80047318 (entry 10 of the table at 0x80089A58), relationship to it unknown. */
void func_80048354(u8 *rec) {
    PS1_FN(ObjFn, D_8008A76C[rec[8]])(rec); /* PS1-layout: the byte 8 of the record */
}

extern u16 D_8008A730[], D_8008A732[], D_8008A748[], D_8008A74A[]; /* halfword pairs of 6-byte rows, indexed by the record's byte +0xD */
extern u8 D_8008A734[], D_8008A74C[]; /* the byte at +4 of the same rows: how many ticks the row lasts (0x80 ends the list) */

/* Starts the row list of a record: the row index (byte +0xD) is 0, the record's first byte gets bits 0x22, +0x24 = 0x20, +0xC = -0x80 and the words +0x14 / +0x18 are fixed colour-like
 * constants (0x3D48002C, 0x2EC06060); the first row (the table at D_8008A748 when byte +3 is set, else D_8008A730) gives the tick count (+0xE) and two bytes (+0x22, +0x23). Sets state 1
 * (byte +8) and clears +0xB. What the record is was not read. Its step is func_80048484. */
void func_80048390(u8 *rec) {
    /* PS1-layout: the record's bytes +0, +3, +8, +0xB..+0xE, +0x22, +0x23, the halfword +0x24 and the words +0x14, +0x18 */
    *(u16 *)&rec[0x24] = 0x20;
    *(s8 *)&rec[0xC] = -0x80;
    *(u32 *)&rec[0x14] = 0x3D48002C;
    *(u32 *)&rec[0x18] = 0x2EC06060;
    rec[0xD] = 0;
    rec[0] |= 0x22;
    if (rec[3] != 0) {
        rec[0xE] = D_8008A74C[0]; /* PS1-layout */
        rec[0x22] = D_8008A748[(s8)rec[0xD] * 3]; /* PS1-layout */
        rec[0x23] = D_8008A74A[(s8)rec[0xD] * 3]; /* PS1-layout */
    } else {
        rec[0xE] = D_8008A734[0]; /* PS1-layout */
        rec[0x22] = D_8008A730[(s8)rec[0xD] * 3]; /* PS1-layout */
        rec[0x23] = D_8008A732[(s8)rec[0xD] * 3]; /* PS1-layout */
    }
    rec[8] = 1; /* PS1-layout */
    rec[0xB] = 0; /* PS1-layout */
}

/* The step of func_80048390's record: counts byte +0xE down; at zero it moves to the next row (byte +0xD, a signed index; with byte +3 set also +0x24 += 8) and takes the row's tick count and two
 * bytes (+0x22, +0x23) from the table pair that byte +3 selects. A tick count of 0x80 puts the record in state 2 (byte +8). */
void func_80048484(u8 *rec) {
    /* PS1-layout: the record's bytes +3, +8, +0xD, +0xE, +0x22, +0x23 and the halfword +0x24 */
    s8 n = rec[0xE] - 1; /* a signed byte: as s32 the function is 312 B against 320 (10 differing lines) */

    rec[0xE] = n; /* PS1-layout */
    if (n == 0) {
        if (rec[3] != 0) { /* PS1-layout */
            *(u16 *)&rec[0x24] += 8; /* PS1-layout */
            rec[0xD]++; /* PS1-layout */
            rec[0xE] = D_8008A74C[(s8)rec[0xD] * 6]; /* PS1-layout */
            rec[0x22] = D_8008A748[(s8)rec[0xD] * 3]; /* PS1-layout */
            rec[0x23] = D_8008A74A[(s8)rec[0xD] * 3]; /* PS1-layout */
        } else {
            rec[0xD]++; /* PS1-layout */
            rec[0xE] = D_8008A734[(s8)rec[0xD] * 6]; /* PS1-layout */
            rec[0x22] = D_8008A730[(s8)rec[0xD] * 3]; /* PS1-layout */
            rec[0x23] = D_8008A732[(s8)rec[0xD] * 3]; /* PS1-layout */
        }
    }
    if (rec[0xE] == 0x80) { /* PS1-layout */
        rec[8] = 2; /* PS1-layout */
    }
}

/* Handler that frees its record: calls func_80031988. */
void func_800485C4(u8 *rec) {
    func_80031988(rec);
}
