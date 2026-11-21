#include "poseangles.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "ps1ops.h"
#include "gte.h"
#include "psyq/libgte.h"
#include "psyq/libetc.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "playerpos.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "nearobj.h"

/* The word of a table of PS1 addresses (u32 each) at a fixed address, indexed by animation number (C1: read as a u32, followed with PS1_P). */
#define ANIM_ENTRY(table, n) (*(u32 *)MEMMAP_PTR((table) + (n) * 4))

/* The part of an actor record (PS1-layout) that Actor_anim_start writes and reads: the same fields as ActAnimSel at the first animation's offsets. */
typedef struct {
    u8 pad0[0x94];
    u32 anim;  /* PS1 address of the chosen animation's entry table */
    u32 entry; /* PS1 address of the chosen entry (8 bytes each) */
    u8 pad9C[0xA4 - 0x9C];
    u32 first; /* the entry's first word */
    u8 padA8[0xAC - 0xA8];
    u8 id;     /* the animation number, as passed */
    u8 padAD[0x170 - 0xAD];
    s8 alt0, alt1; /* select the second table of the animation ranges 4-5 and 6-7 */
} ActAnimSel1;
PS1_LAYOUT(ActAnimSel1, 0x174);

void Actor_pose_build(void *);
void Actor_anim_decode_frames(void *);

/* ORDER: Actor_anim_start must stay before Actor_anim_select in this file (their switch jump tables' .rodata order follows the function order);
 * any reorder needs a passing linked `make check`. */
/* Starts animation `anim_id` (entry `entry_idx`) of an actor record: the table is chosen as in Actor_anim_select; the entry table, the entry, the number
 * and the entry's first word are stored in the record, then the pose is rebuilt (Actor_anim_decode_frames) and its bone matrices built (Actor_pose_build). Like Actor_anim_select
 * (ANIM_TABLE_*): tools/diff.py shows only relocation lines (symbols vs numbers), make check the identical bytes. */
void Actor_anim_start(void *rec, u32 anim_id, s32 entry_idx) {
    ActAnimSel1 *r = rec;
    u32 anim;
    u32 entry;

    switch (anim_id >> 4) {
    case 0:
    case 1:
    case 2:
    case 3:
        anim = ANIM_ENTRY(ANIM_TABLE_0, anim_id);
        break;
    case 4:
    case 5:
        if (r->alt0 != 0) {
            anim = ANIM_ENTRY(ANIM_TABLE_4B, anim_id);
        } else {
            anim = ANIM_ENTRY(ANIM_TABLE_4A, anim_id);
        }
        break;
    case 6:
    case 7:
        if (r->alt1 != 0) {
            anim = ANIM_ENTRY(ANIM_TABLE_6B, anim_id);
        } else {
            anim = ANIM_ENTRY(ANIM_TABLE_6A, anim_id);
        }
        break;
    case 8:
    default:
        anim = ANIM_ENTRY(ANIM_TABLE_8, anim_id);
        break;
    }
    entry = anim + entry_idx * 8;
    r->anim = anim;
    r->entry = entry;
    r->id = anim_id;
    /* As in Actor_anim_select, the original reads low RAM for entry zero. */
    r->first = *PS1_P_LOW(u32, entry);
    Actor_anim_decode_frames(r);
    Actor_pose_build(r);
}

/* The part of an actor record (PS1-layout) that Actor_anim_select writes (the animation tables' addresses are u32: C1) and reads. */
typedef struct {
    u8 pad0[0xF8];
    u32 anim;  /* PS1 address of the chosen animation's entry table */
    u32 entry; /* PS1 address of the chosen entry (8 bytes each) */
    u32 first; /* the entry's first word */
    u8 id;     /* the animation number, as passed */
    u8 pad105[0x170 - 0x105];
    s8 alt0, alt1; /* select the second table of the animation ranges 4-5 and 6-7 */
} ActAnimSel;
PS1_LAYOUT(ActAnimSel, 0x174);

/* Starts animation `anim_id` (entry `entry_idx`) of an actor record: the animation number's high nibble picks one of the tables (0-3, 4-5 and 6-7
 * with a record flag choosing between two tables each, else the last), and the entry table, the entry, the number and the entry's first
 * word are stored in the record. `unused` is not used. The tables lie outside main's image, so the original addresses them by number
 * (ANIM_TABLE_*, include/memmap.h; gas then builds `addu at,index,at`, not `addu at,at,index`): tools/diff.py shows 13 lines for the
 * symbols splat gave them (relocation only; the instruction words are the same), the linked bytes are identical (make check). */
void Actor_anim_select(void *rec, s32 unused, u32 anim_id, s32 entry_idx) {
    ActAnimSel *r = rec;
    u32 anim;
    u32 entry;

    switch (anim_id >> 4) {
    case 0:
    case 1:
    case 2:
    case 3:
        anim = ANIM_ENTRY(ANIM_TABLE_0, anim_id);
        break;
    case 4:
    case 5:
        if (r->alt0 != 0) {
            anim = ANIM_ENTRY(ANIM_TABLE_4B, anim_id);
        } else {
            anim = ANIM_ENTRY(ANIM_TABLE_4A, anim_id);
        }
        break;
    case 6:
    case 7:
        if (r->alt1 != 0) {
            anim = ANIM_ENTRY(ANIM_TABLE_6B, anim_id);
        } else {
            anim = ANIM_ENTRY(ANIM_TABLE_6A, anim_id);
        }
        break;
    case 8:
    default:
        anim = ANIM_ENTRY(ANIM_TABLE_8, anim_id);
        break;
    }
    entry = anim + entry_idx * 8;
    r->anim = anim;
    r->entry = entry;
    r->id = anim_id;
    /* The original unconditionally reads the entry, including address zero
     * during Cardon's front-door scene (animation 0x80). That is low RAM. */
    r->first = *PS1_P_LOW(u32, entry);
}

typedef struct { u32 w[5]; } B20; /* the 20-byte rotation part of a MATRIX, copied as five words */
void func_80033A28(u8 *rec);
void func_8003346C(u8 *rec);

/* Selects animation `anim_id` of the record and its entry `entry_idx` (8-byte steps), caches their addresses and reloads the pose. */
void func_800322A8(u8 *rec, s32 anim_id, s32 entry_idx) {
    u32 anim;
    u32 entry;

    anim = PS1_P(u32, *(u32 *)(rec + 0x90))[anim_id]; /* PS1-layout */
    entry_idx = entry_idx * 8;
    rec[0xAC] = anim_id;
    *(u32 *)(rec + 0x94) = anim;
    entry = anim + entry_idx;
    *(u32 *)(rec + 0x98) = entry;
    *(u32 *)(rec + 0xA4) = *PS1_P(u32, entry);
    func_80033A28(rec);
    func_8003346C(rec);
}

/* The twin of func_800322A8 without the second reload (func_8003346C): selects animation `anim_id` of the record and its entry `entry_idx` (8-byte steps), caches their addresses and reloads the pose. */
void func_80032304(u8 *rec, s32 anim_id, s32 entry_idx) {
    u32 anim;
    u32 entry;

    anim = PS1_P(u32, *(u32 *)(rec + 0x90))[anim_id]; /* PS1-layout */
    entry_idx = entry_idx * 8;
    rec[0xAC] = anim_id;
    *(u32 *)(rec + 0x94) = anim;
    entry = anim + entry_idx;
    *(u32 *)(rec + 0x98) = entry;
    *(u32 *)(rec + 0xA4) = *PS1_P(u32, entry);
    func_80033A28(rec);
}

/* Animation tick of an actor record (PS1-layout; the twin of func_80032488): counts the delay byte +0xA5 down; at 0 reads the control byte (+3) of the entry at +0x98:
 * -1 restarts the delay from the entry's byte +1, another negative value jumps to entry (b & 0x7F) of the animation at +0x94, otherwise the entry 8 bytes on; the
 * entry's first word becomes +0xA4. Then reloads the pose (Actor_anim_decode_frames) and builds its bone matrices (Actor_pose_build). Its caller passes a second argument (`unused`), which is not read; it is declared so the definition and the caller's prototype are one type.
 * The shape of the locals (`scratch = delay; scratch = scratch == 0`, `word_ptr`, `int entry`, the unused pad; named from the permuter's n, op, new_var) is the permuter's result (a second run found the zero-score form). */
void func_8003234C(u8 *rec, u8 unused) {
    s32 entry = *(u32 *)(rec + 0x98);
    s8 delay; /* a signed byte (as s32: 12 differing lines, 168 B against 176) */
    s32 control;
    s32 scratch;
    u32 next;
    u8 *word_ptr;
    /* unused frame slot shared with the sibling functions func_80032488, Moji_cmd_84_wait_stop, Moji_cmd_87_wait_color (in this unit): the same 32 B frame, registers saved at sp+24/28, unused local area sp+16..23 */
    u8 pad[8];

    delay = rec[0xA5] - 1;
    rec[0xA5] = delay;
    scratch = delay;
    scratch = scratch == 0;
    if (scratch) {
        control = *(s8 *)PS1_P(u8, entry + 3);
        scratch = control;
        word_ptr = rec + 0xA4;
        if (control < 0) {
            if (control == -1) {
                rec[0xA5] = *PS1_P(u8, entry + 1);
            } else {
                entry = *(u32 *)(rec + 0x94) + (scratch & 0x7F) * 8;
                *(u32 *)(rec + 0x98) = entry;
                *(u32 *)word_ptr = *PS1_P(u32, entry);
            }
        } else {
            next = *(u32 *)(rec + 0x98);
            *(u32 *)(rec + 0x98) = next + 8;
            *(u32 *)(rec + 0xA4) = *PS1_P(u32, next + 8);
        }
    }
    Actor_anim_decode_frames(rec);
    Actor_pose_build(rec);
}

/* One 8-byte entry of an animation's table (PS1-layout): the word that is copied to the record's +0x100 (its byte 1 is the frames to hold,
 * byte 3 the control byte: >= 0 steps to the next entry, -1 repeats the hold, other negative values jump to entry (b3 & 0x7F)). */
typedef union {
    u32 w;
    struct {
        u8 b0, b1, b2;
        s8 b3;
    } b;
} AnimEntry;
PS1_LAYOUT(AnimEntry, 4);
typedef struct {
    u32 w0, w4;
} AnimEntryPair;
PS1_LAYOUT(AnimEntryPair, 8);

/* The part of an actor record (PS1-layout) that func_800323FC reads and writes; +0x100 is a word and also the bytes (phase, hold count). */
typedef struct {
    u8 pad0[0xF8];
    u32 anim;
    u32 entry;
    union {
        u32 w;
        struct {
            u8 b0;
        s8 hold;
        } b;
    } cur;
    u8 pad104[2];
    s16 h106;
} ActAnimStep;
PS1_LAYOUT(ActAnimStep, 0x108);

/* Steps the animation's hold count (cur.b.hold) down by one and, at zero, moves to the next entry (control byte >= 0), reloads the hold
 * count (-1), or jumps to entry (control & 0x7F) of the animation (other negative values); the new entry's first word becomes the
 * record's +0x100. `val` is stored in +0x106 (the incoming `ctl` is unused). Same logic as func_80032488, for the record's second set of animation fields (+0xF8..+0x106).
 * MATCHING (m7-farmperm3: a farm permuter hit, reduced to two locals). Two things matter, both measured: a copy of the entry word (first) is taken before the hold
 * test, and the original u32 (ent) is then reused for the test's result; with a local of its own for the result the registers of the entry pointer, the control byte
 * and its copy come out rotated (7 differing lines). The copy is followed (PS1_P) only inside the test: the entry word of a finished animation need not be an address. */
void func_800323FC(void *rec, s32 val, s32 ctl) {
    ActAnimStep *r = rec;
    AnimEntry *e;
    u32 first;
    u32 ent;
    /* unused frame slot shared with the sibling functions func_80012988, Sce_flag_test, Stage_copy_halfwords (in this unit): the same 8 B frame, registers saved at sp+none, unused local area sp+0..7 */
    u8 pad[8];

    ent = r->entry;
    r->h106 = val;
    r->cur.b.hold--;
    first = ent;
    ent = r->cur.b.hold == 0;
    if (ent) {
        e = PS1_P(AnimEntry, first); /* only here: the address is followed only when the hold count reaches 0 (a stale entry word must not be translated before) */
        ctl = e->b.b3;
        val = ctl;
        if (ctl < 0) {
            if (ctl == -1) {
                r->cur.b.hold = e->b.b1;
            } else {
                r->entry = r->anim + (val & 0x7F) * 8;
                r->cur.w = PS1_P(AnimEntry, r->entry)->w;
            }
        } else {
            r->entry += 8;
            r->cur.w = PS1_P(AnimEntry, r->entry)->w;
        }
    }
}

/* Animation tick of an actor record (PS1-layout; twin of func_8003234C): counts the delay byte (+0xA5) down; at 0 reads the
 * control byte (+3) of the entry at +0x98: -1 restarts the delay from entry byte +1, another negative value jumps to entry
 * (b & 0x7F) of the animation at +0x94, otherwise the next entry. The entry's first word becomes +0xA4. Then calls
 * func_80033A28 (pose reload) and func_8003346C. Called every frame by the stage overlays. */
void func_80032488(void *arg) {
    u8 *rec = arg;
    /* PS1-layout: rec +0x94 animation, +0x98 entry, +0xA4 pose word, +0xA5 delay */
    s32 entry = *(u32 *)(rec + 0x98);
    s8 delay; /* a signed byte (as s32: 12 differing lines, 168 B against 176) */
    s32 control;
    s32 flag;
    u32 next_entry;
    u8 *pose_word;
    /* unused frame slot shared with the sibling functions func_8003234C, Moji_cmd_84_wait_stop, Moji_cmd_87_wait_color (in this unit): the same 32 B frame, registers saved at sp+24/28 */
    u8 pad[8];

    /* PS1-layout: rec +0x94 animation, +0x98 entry, +0xA4 pose word, +0xA5 delay */
    delay = rec[0xA5] - 1;
    rec[0xA5] = delay;
    flag = delay;
    flag = flag == 0;
    if (flag) {
        control = *(s8 *)PS1_P(u8, entry + 3);
        flag = control;
        /* PS1-layout: rec +0x94 animation, +0x98 entry, +0xA4 pose word, +0xA5 delay */
        pose_word = rec + 0xA4;
        if (control < 0) {
            if (control == -1) {
                /* PS1-layout: rec +0x94 animation, +0x98 entry, +0xA4 pose word, +0xA5 delay */
                rec[0xA5] = *PS1_P(u8, entry + 1);
            } else {
                /* PS1-layout: rec +0x94 animation, +0x98 entry, +0xA4 pose word, +0xA5 delay */
                entry = *(u32 *)(rec + 0x94) + (flag & 0x7F) * 8;
                *(u32 *)(rec + 0x98) = entry;
                *(u32 *)pose_word = *PS1_P(u32, entry);
            }
        } else {
            /* PS1-layout: rec +0x94 animation, +0x98 entry, +0xA4 pose word, +0xA5 delay */
            next_entry = *(u32 *)(rec + 0x98);
            *(u32 *)(rec + 0x98) = next_entry + 8;
            *(u32 *)(rec + 0xA4) = *PS1_P(u32, next_entry + 8);
        }
    }
    func_80033A28(rec);
    func_8003346C(rec);
}

/* The twin of func_8003234C and func_80032488 that reloads only the pose (func_80033A28): counts the delay byte +0xA5 down; at 0 reads the control byte (+3)
 * of the entry at +0x98: -1 restarts the delay from the entry's byte +1, another negative value jumps to entry (b & 0x7F) of the animation at +0x94, otherwise
 * the entry 8 bytes on; the entry's first word becomes +0xA4. */
void func_80032538(void *rec) {
    u8 *r = rec;
    s32 entry = *(u32 *)(r + 0x98);
    s8 delay; /* kept as written: local `delay`: s8 -> s32 changes 11 lines (156 -> 148 B) */
    s32 control;
    s32 scratch;
    u32 next;
    u8 *word_ptr;
    /* unused frame slot shared with the sibling functions Load_screen_end_step1, Load_screen_end_step, func_80019C20 (in this unit): the same 32 B frame, registers saved at sp+24, unused local area sp+16..23, sp+28..31 */
    u8 pad[8];

    delay = r[0xA5] - 1;
    r[0xA5] = delay;
    scratch = delay;
    scratch = scratch == 0;
    if (scratch) {
        control = *(s8 *)PS1_P(u8, entry + 3);
        scratch = control;
        word_ptr = r + 0xA4;
        if (control < 0) {
            if (control == -1) {
                r[0xA5] = *PS1_P(u8, entry + 1);
            } else {
                entry = *(u32 *)(r + 0x94) + (scratch & 0x7F) * 8;
                *(u32 *)(r + 0x98) = entry;
                *(u32 *)word_ptr = *PS1_P(u32, entry);
            }
        } else {
            next = *(u32 *)(r + 0x98);
            *(u32 *)(r + 0x98) = next + 8;
            *(u32 *)(r + 0xA4) = *PS1_P(u32, next + 8);
        }
    }
    func_80033A28(r);
}

/* The pose code (Actor_pose_build and its callees): the matrix being built at scratchpad 0xC0 (a MATRIX, translation at +0x14), the two frames' vectors
 * at 0x120 and 0x1A0, the shift byte at 0x74. */
#define POSE_MAT ((MATRIX *)MEMMAP_PTR(SCRATCHPAD(0xC0)))
#define POSE_VEC(off) ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(off)))
#define POSE_SHIFT (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)))

extern u32 D_800DD600[]; /* the PS1 address of the table of 8-byte bone vectors */
void Actor_pose_stack_reset(void);
void Actor_pose_stack_push(MATRIX *m);
void Actor_pose_stack_pop(MATRIX *m);
void Actor_bone_pose_build(u8 *rec, s32 bone, SVECTOR *rot, SVECTOR *pos);

/* Builds the pose of an actor record: the matrices of its fifteen bones, stored in the record (Actor_bone_pose_build writes each bone's matrix at +0x1C8 and
 * its point at +0x3A8; nothing is drawn here). The root matrix starts from the record's position (+0x14..+0x18, scaled by the shift byte at
 * scratchpad 0x74) and its turn (+0x56 less +0x116) and is kept at +0x1A8. The bones' rotations come from the two frames Actor_anim_decode_frames unpacked
 * at scratchpad 0x120 and 0x1A0, their offsets from the bone-vector table whose address is the word D_800DD600; Actor_bone_pose_build chains them bone by
 * bone with the matrix stack (Actor_pose_stack_push pushes the matrix at scratchpad 0xC0, Actor_pose_stack_pop pops it). Bones 8..14 always take the first frame;
 * the mode halfword +0x106 (0..3) picks the frame for bones 0..1, 2..4 and 5..7 (0 all first, 3 all second). Bone 1 also turns by five times the
 * halfword +0xB4, and the point -0x96 up from bone 1 is stored at +0x420. Callers: Actor_anim_start, the tick func_8003234C and Actor_frame_update; which
 * bone is which body part is not read here. */

#define POSE_BONE(off) PS1_P(SVECTOR, bone_table + (off))

void Actor_pose_build(void *rec) {
    u8 *r = rec;
    SVECTOR *root_pos;
    SVECTOR rot;
    VECTOR point;
    u32 bone_table;
    SVECTOR *frame_b0, *frame_b2, *frame_b5;

    Actor_pose_stack_reset();
    POSE_MAT->t[0] = *(s16 *)(r + 0x14) << POSE_SHIFT; /* PS1-layout */
    POSE_MAT->t[1] = *(s16 *)(r + 0x16) << POSE_SHIFT;
    POSE_MAT->t[2] = *(s16 *)(r + 0x18) << POSE_SHIFT;
    rot.vx = 0;
    rot.vy = *(u16 *)(r + 0x56) - *(u16 *)(r + 0x116); /* PS1-layout */
    rot.vz = 0;
    RotMatrix(&rot, POSE_MAT);
    *(MATRIX *)(r + 0x1A8) = *POSE_MAT;
    root_pos = POSE_VEC(0x120);
    bone_table = D_800DD600[0];
    Actor_pose_stack_push(POSE_MAT);
    Actor_bone_pose_build(r, 0, POSE_VEC(0x128), root_pos);
    Actor_bone_pose_build(r, 8, POSE_VEC(0x168), POSE_BONE(0x40));
    Actor_pose_stack_push(POSE_MAT);
    Actor_bone_pose_build(r, 9, POSE_VEC(0x170), POSE_BONE(0x48));
    Actor_bone_pose_build(r, 10, POSE_VEC(0x178), POSE_BONE(0x50));
    Actor_bone_pose_build(r, 11, POSE_VEC(0x180), POSE_BONE(0x58));
    Actor_pose_stack_pop(POSE_MAT);
    Actor_bone_pose_build(r, 12, POSE_VEC(0x188), POSE_BONE(0x60));
    Actor_bone_pose_build(r, 13, POSE_VEC(0x190), POSE_BONE(0x68));
    Actor_bone_pose_build(r, 14, POSE_VEC(0x198), POSE_BONE(0x70));
    Actor_pose_stack_pop(POSE_MAT);
    switch (*(u16 *)(r + 0x106)) {
    case 0:
    default:
        frame_b0 = POSE_VEC(0x120);
        frame_b2 = POSE_VEC(0x120);
        frame_b5 = POSE_VEC(0x120);
        break;
    case 1:
        frame_b0 = POSE_VEC(0x1A0);
        frame_b2 = POSE_VEC(0x1A0);
        frame_b5 = POSE_VEC(0x120);
        break;
    case 2:
        frame_b0 = POSE_VEC(0x1A0);
        frame_b2 = POSE_VEC(0x120);
        frame_b5 = POSE_VEC(0x1A0);
        break;
    case 3:
        frame_b0 = POSE_VEC(0x1A0);
        frame_b2 = POSE_VEC(0x1A0);
        frame_b5 = POSE_VEC(0x1A0);
        break;
    }
    /* PS1-layout: the frames' 8-byte vectors (bones 0..1 at +8 and +0x10, 2..4 at +0x18..+0x28, 5..7 at +0x30..+0x40), the record's turn +0xB4 and point +0x420..+0x424 */
    Actor_bone_pose_build(r, 0, (SVECTOR *)((u8 *)frame_b0 + 8), root_pos);
    Actor_pose_stack_push(POSE_MAT);
    rot = frame_b0[2];
    rot.vy += *(s16 *)(r + 0xB4) * 5;
    Actor_bone_pose_build(r, 1, &rot, POSE_BONE(8));
    rot.vx = 0;
    rot.vy = -0x96;
    rot.vz = 0;
    ApplyMatrix(POSE_MAT, &rot, &point);
    *(s16 *)(r + 0x420) = POSE_MAT->t[0] + point.vx;
    *(s16 *)(r + 0x422) = POSE_MAT->t[1] + point.vy;
    *(s16 *)(r + 0x424) = POSE_MAT->t[2] + point.vz;
    Actor_pose_stack_pop(POSE_MAT);
    Actor_pose_stack_push(POSE_MAT);
    Actor_bone_pose_build(r, 2, (SVECTOR *)((u8 *)frame_b2 + 0x18), POSE_BONE(0x10));
    Actor_bone_pose_build(r, 3, (SVECTOR *)((u8 *)frame_b2 + 0x20), POSE_BONE(0x18));
    Actor_bone_pose_build(r, 4, (SVECTOR *)((u8 *)frame_b2 + 0x28), POSE_BONE(0x20));
    Actor_pose_stack_pop(POSE_MAT);
    Actor_pose_stack_push(POSE_MAT);
    Actor_bone_pose_build(r, 5, (SVECTOR *)((u8 *)frame_b5 + 0x30), POSE_BONE(0x28));
    Actor_bone_pose_build(r, 6, (SVECTOR *)((u8 *)frame_b5 + 0x38), POSE_BONE(0x30));
    Actor_bone_pose_build(r, 7, (SVECTOR *)((u8 *)frame_b5 + 0x40), POSE_BONE(0x38));
    Actor_pose_stack_pop(POSE_MAT);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: the native test compares two independent packed-frame models.
 * Explicit vectors improve 522 to 474 lines off, 2008/1996 B; the assembly's
 * in-place unpacking and register allocation still differ. */
void func_80017684(s32 *src, s32 *dst, s32 count);

/* Selects a frame-list slot by animation number and the record's bank flags. */
/* PS1-layout */
static inline u32 Pose_slot(u8 *r, u32 num_off) {
    u8 sel = r[num_off];
    u32 base;
    u32 idx;
    switch ((s8)sel >> 4) {
    case 0:
    case 1:
    case 2:
    case 3:
        base = POSE_TABLE_0;
        idx = sel;
        break;
    case 4:
    case 5:
        base = (r[0x170] != 0) ? POSE_TABLE_4B : POSE_TABLE_4A;
        idx = sel - 0x40;
        break;
    case 6:
    case 7:
        base = (r[0x171] != 0) ? POSE_TABLE_6B : POSE_TABLE_6A;
        idx = sel - 0x60;
        break;
    default:
        base = POSE_TABLE_8;
        idx = sel - 0x80;
        break;
    }
    return base + idx * 4;
}

/* The frame list of slot `slot` (the PS1 address of a word holding the list's address): its entry number is the byte the word at r + ent_off
 * points to, and the frame is the address stored at list + 4 * entry. */
static inline s32 *Pose_frame(u8 *r, u32 slot, u32 ent_off) {
    u32 frames = *PS1_P(u32, slot);
    /* The animation entry is unconditionally followed, including zero. */
    u32 f = *PS1_P_LOW(u8, *(u32 *)(r + ent_off));

    /* The frame list and selected packed frame are unconditional follows too. */
    return PS1_P_LOW(s32, *PS1_P_LOW(u32, frames + f * 4));
}

/* The 12-bit little-endian field k of a packed byte stream. */
static inline u32 Pose_field(const u32 *s, u32 k) {
    u32 bit = k * 12;
    u32 word = bit >> 5;
    u32 shift = bit & 31;
    u32 value = s[word] >> shift;

    if (shift > 20)
        value |= s[word + 1] << (32 - shift);
    return value & 0xFFF;
}

/* PS1_LAYOUT: each decoded vector occupies eight bytes; the pad is preserved. */
typedef struct PoseVector8 {
    u16 x, y, z, pad;
} PoseVector8;
PS1_LAYOUT(PoseVector8, 8);

/* Copies both selected frames, then decodes 12-bit fields into scratchpad
 * vectors while preserving their pads. Root coordinates are signed. The last
 * first-frame component retains the original in-place overwrite quirk. */
void Actor_anim_decode_frames(void *rec) {
    u8 *r = rec;
    u32 slot1 = Pose_slot(r, 0xAC);
    u32 slot2 = Pose_slot(r, 0x104);
    s32 *f1 = Pose_frame(r, slot1, 0x98);
    s32 *f2 = Pose_frame(r, slot2, 0xFC);
    PoseVector8 *out1;
    PoseVector8 *out2;

    func_80017684(f1, MEMMAP_PTR(SCRATCHPAD(0x164)), 0x12);
    func_80017684(f2, MEMMAP_PTR(SCRATCHPAD(0x1D0)), 0xC);
    out1 = MEMMAP_PTR(SCRATCHPAD(0x120));
    out1[0].x = Pose_field((u32 *)f1, 0);
    out1[0].y = Pose_field((u32 *)f1, 1);
    out1[0].z = Pose_field((u32 *)f1, 2);
    out1[1].x = Pose_field((u32 *)f1, 3);
    out1[1].y = Pose_field((u32 *)f1, 4);
    out1[1].z = Pose_field((u32 *)f1, 5);
    out1[2].x = Pose_field((u32 *)f1, 6);
    out1[2].y = Pose_field((u32 *)f1, 7);
    out1[2].z = Pose_field((u32 *)f1, 8);
    out1[3].x = Pose_field((u32 *)f1, 9);
    out1[3].y = Pose_field((u32 *)f1, 10);
    out1[3].z = Pose_field((u32 *)f1, 11);
    out1[4].x = Pose_field((u32 *)f1, 12);
    out1[4].y = 0;
    out1[4].z = 0;
    out1[5].x = 0;
    out1[5].y = Pose_field((u32 *)f1, 13);
    out1[5].z = Pose_field((u32 *)f1, 14);
    out1[6].x = Pose_field((u32 *)f1, 15);
    out1[6].y = Pose_field((u32 *)f1, 16);
    out1[6].z = Pose_field((u32 *)f1, 17);
    out1[7].x = Pose_field((u32 *)f1, 18);
    out1[7].y = 0;
    out1[7].z = 0;
    out1[8].x = 0;
    out1[8].y = Pose_field((u32 *)f1, 19);
    out1[8].z = Pose_field((u32 *)f1, 20);
    out1[9].x = Pose_field((u32 *)f1, 21);
    out1[9].y = Pose_field((u32 *)f1, 22);
    out1[9].z = Pose_field((u32 *)f1, 23);
    out1[10].x = Pose_field((u32 *)f1, 24);
    out1[10].y = Pose_field((u32 *)f1, 25);
    out1[10].z = Pose_field((u32 *)f1, 26);
    out1[11].x = Pose_field((u32 *)f1, 27);
    out1[11].y = 0;
    out1[11].z = 0;
    out1[12].x = Pose_field((u32 *)f1, 28);
    out1[12].y = Pose_field((u32 *)f1, 29);
    out1[12].z = Pose_field((u32 *)f1, 30);
    out1[13].x = Pose_field((u32 *)f1, 31);
    out1[13].y = Pose_field((u32 *)f1, 32);
    out1[13].z = Pose_field((u32 *)f1, 33);
    out1[14].x = Pose_field((u32 *)f1, 34);
    out1[14].y = 0;
    out1[14].z = 0;
    out1[15].x = Pose_field((u32 *)f1, 35);
    out1[15].y = Pose_field((u32 *)f1, 36);
    out1[15].z = ((u8 *)f1)[0x38] << 4; /* PS1-layout: packed stream byte 0x38. */
    out2 = MEMMAP_PTR(SCRATCHPAD(0x1A0));
    out2[0].x = Pose_field((u32 *)f2, 0);
    out2[0].y = Pose_field((u32 *)f2, 1);
    out2[0].z = Pose_field((u32 *)f2, 2);
    out2[1].x = Pose_field((u32 *)f2, 3);
    out2[1].y = Pose_field((u32 *)f2, 4);
    out2[1].z = Pose_field((u32 *)f2, 5);
    out2[2].x = Pose_field((u32 *)f2, 6);
    out2[2].y = Pose_field((u32 *)f2, 7);
    out2[2].z = Pose_field((u32 *)f2, 8);
    out2[3].x = Pose_field((u32 *)f2, 9);
    out2[3].y = Pose_field((u32 *)f2, 10);
    out2[3].z = Pose_field((u32 *)f2, 11);
    out2[4].x = Pose_field((u32 *)f2, 12);
    out2[4].y = 0;
    out2[4].z = 0;
    out2[5].x = 0;
    out2[5].y = Pose_field((u32 *)f2, 13);
    out2[5].z = Pose_field((u32 *)f2, 14);
    out2[6].x = Pose_field((u32 *)f2, 15);
    out2[6].y = Pose_field((u32 *)f2, 16);
    out2[6].z = Pose_field((u32 *)f2, 17);
    out2[7].x = Pose_field((u32 *)f2, 18);
    out2[7].y = 0;
    out2[7].z = 0;
    out2[8].x = 0;
    out2[8].y = Pose_field((u32 *)f2, 19);
    out2[8].z = Pose_field((u32 *)f2, 20);
    out1[0].x = (s16)(out1[0].x << 4) >> 4;
    out1[0].y = (s16)(out1[0].y << 4) >> 4;
    out1[0].z = (s16)(out1[0].z << 4) >> 4;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/actor_anim", Actor_anim_decode_frames);
#endif

extern s32 Actor_pose_scale; /* a scale (the unit of the pose matrices' 4.12 numbers, in shift-byte steps) */

/* Builds one bone's pose from rotation and position using the scratchpad matrix and shift.
 * Writes its matrix scaled by Actor_pose_scale and a point weighted toward the actor's position.
 * Actor_pose_build supplies bone indices 0..14. */
/* PS1-layout */
void Actor_bone_pose_build(u8 *actor, s32 bone_index, SVECTOR *rotation, SVECTOR *position) {
    VECTOR offset;
    VECTOR scale;
    /* Unused sp+0x30..0x37, shared with original pose-decoding sibling Actor_anim_decode_frames:
     * its 0xC8-byte frame has no local access/address in sp+0x10..0x9F;
     * saves begin at sp+0xA0, and its two calls pass only three arguments. */
    SVECTOR frame_pad;
    SVECTOR scaled_pos;
    MATRIX rotation_matrix;
    u8 *point_base;
    s32 matrix_offset;
    s32 uniform_scale;

    /* Shift counts use their low five bits; additions below wrap at one word. */
    scaled_pos.vx = PS1_SLLV((u32)(position->vx), POSE_SHIFT);
    scaled_pos.vy = PS1_SLLV((u32)(position->vy), POSE_SHIFT);
    scaled_pos.vz = PS1_SLLV((u32)(position->vz), POSE_SHIFT);
    ApplyMatrix(POSE_MAT, &scaled_pos, &offset);
    RotMatrix(rotation, &rotation_matrix);
    MulMatrix(POSE_MAT, &rotation_matrix);
    /* PS1-layout: position +0x14..0x18; eight-byte bone points +0x3A8; matrices +0x1C8. */
    point_base = actor + bone_index * 8;
    POSE_MAT->t[0] = (s32)((u32)POSE_MAT->t[0] + (u32)offset.vx);
    POSE_MAT->t[1] = (s32)((u32)POSE_MAT->t[1] + (u32)offset.vy);
    POSE_MAT->t[2] = (s32)((u32)POSE_MAT->t[2] + (u32)offset.vz);
    matrix_offset = (u32)bone_index << 5;
    scaled_pos.vx = PS1_SLLV((u32)(*(s16 *)(actor + 0x14)), POSE_SHIFT);
    scaled_pos.vy = PS1_SLLV((u32)(*(s16 *)(actor + 0x16)), POSE_SHIFT);
    scaled_pos.vz = PS1_SLLV((u32)(*(s16 *)(actor + 0x18)), POSE_SHIFT);
    *(s16 *)(point_base + 0x3A8) = (s32)((u32)POSE_MAT->t[0] + (u32)(scaled_pos.vx * 7) + 4) >> 3;
    *(s16 *)(point_base + 0x3AA) = (s32)((u32)POSE_MAT->t[1] + (u32)(scaled_pos.vy * 7) + 4) >> 3;
    *(s16 *)(point_base + 0x3AC) = (s32)((u32)POSE_MAT->t[2] + (u32)(scaled_pos.vz * 7) + 4) >> 3;
    *(MATRIX *)(actor + (matrix_offset + 0x1C8)) = *POSE_MAT;
    uniform_scale = PS1_SLLV((u32)Actor_pose_scale, POSE_SHIFT);
    scale.vx = uniform_scale;
    scale.vy = uniform_scale;
    scale.vz = uniform_scale;
    ScaleMatrix((MATRIX *)(actor + (matrix_offset + 0x1C8)), &scale);
}


extern u8 D_800BC728[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u32 Actor_pose_stack_top; /* the PS1 address of D_800BC728, read by asm in 3 functions: u32, not `u8 *`, so it keeps its 4 bytes on the PC */

/* Starts an empty matrix stack for Actor_pose_build and Actor_joint_pose_build.
 * The top address starts at D_800BC728 and grows down as matrices are saved. */
void Actor_pose_stack_reset(void) {
    Actor_pose_stack_top = PS1_A(D_800BC728);
}

/* Saves a parent matrix before descending to child bones. Moves the pose
 * stack top down one matrix and copies the supplied matrix there. */
void Actor_pose_stack_push(MATRIX *matrix) {
    u32 top = Actor_pose_stack_top;

    Actor_pose_stack_top = top - 0x20;
    *PS1_P(MATRIX, top - 0x20) = *matrix;
}

/* Restores a saved parent matrix before processing another bone branch.
 * Copies the matrix at the pose stack top and advances the top past it. */
void Actor_pose_stack_pop(MATRIX *matrix) {
    *matrix = *PS1_P(MATRIX, Actor_pose_stack_top);
    Actor_pose_stack_top += 0x20;
}

void Actor_joint_pose_build(u8 *rec, MATRIX *m);

/* Builds the rotation matrix of the yaw word at +0x56 of the record and hands it on. */
void func_8003346C(u8 *rec) {
    SVECTOR yaw;
    MATRIX rot_matrix;

    yaw.vx = 0;
    yaw.vy = *(u16 *)(rec + 0x56); /* PS1-layout */
    yaw.vz = 0;
    RotMatrix(&yaw, &rot_matrix);
    Actor_joint_pose_build(rec, &rot_matrix);
}

/* Like func_8003346C but from the record's three angle halfwords at +0x54 (rotated in Y, X, Z order). */
void func_800334C4(u8 *rec) {
    MATRIX rot_matrix;

    RotMatrixYXZ((SVECTOR *)(rec + 0x54), &rot_matrix);
    Actor_joint_pose_build(rec, &rot_matrix);
}

typedef struct { u8 r, g, b, pad; } AnimRgb;
/* The part of an actor record (PS1-layout) whose colour table func_80033500 clears: a lead entry at +0x540 and 24 more. */
typedef struct {
    u8 pad0[6];
    u8 flags;
    u8 pad7[0x540 - 7];
    AnimRgb lead;
    AnimRgb tab[24];
} ActAnimColor;
PS1_LAYOUT(ActAnimColor, 0x5A4);

/* Sets the 25 three-byte colours at +0x540 (the lead entry and the 24 after it) of an actor record to 0x20 each and sets flag 0x40 in the record's byte +6.
 * The arguments of its callers are not read yet (st1a func_8011C620 passes the record it was handed). */
void func_80033500(ActAnimColor *rec) {
    s32 i;

    rec->lead.r = rec->lead.g = rec->lead.b = 0x20;
    for (i = 0; i < 24; i++) {
        rec->tab[i].r = rec->tab[i].g = rec->tab[i].b = 0x20;
    }
    rec->flags |= 0x40;
}

/* The part of an actor record (PS1-layout) whose colour table func_8003354C clears: a lead entry at +0x388 and 13 more. */
typedef struct {
    u8 pad0[6];
    u8 flags;
    u8 pad7[0x388 - 7];
    AnimRgb lead;
    AnimRgb tab[13];
} ActAnimColor2;
PS1_LAYOUT(ActAnimColor2, 0x3C0);

/* The short form of func_80033500: sets the 14 byte triples at +0x388 (the lead triple and the 13 after it, four bytes apart) of an actor record to 0x20 each and
 * sets flag 0x40 in the record's byte +6. By the reading of Actor_joint_pose_build these are the per-axis scale factors (/ 32, so 0x20 = unity) of the root matrix and of
 * the joints of a flag-0x40 record: the call resets them to unity and turns the flag on. `actor` is the record, handed as a byte pointer by the set-up code of five overlays
 * (st09, st0e, st13, st14, st1d), where it is the first thing the set-up does. */
void func_8003354C(u8 *actor) {
    ActAnimColor2 *rec = (ActAnimColor2 *)actor; /* PS1-layout: the callers hand the record as a byte pointer */
    s32 joint;

    rec->lead.r = rec->lead.g = rec->lead.b = 0x20;
    for (joint = 0; joint < 13; joint++) {
        rec->tab[joint].r = rec->tab[joint].g = rec->tab[joint].b = 0x20;
    }
    rec->flags |= 0x40;
}

/* Builds the pose of a jointed record from its root matrix m (func_8003346C turns the record by its yaw, func_800334C4 by its three angles; st1d's
 * objects in text_8010A570.c pass a joint matrix of another record). The record's byte +1 picks, through func_8002FE74, where the joint matrices go
 * (+0x240 for class 0x40, else +0x1E8, 0x20 bytes each); m is kept at +0x160 and joint 0's matrix is m times the rotation of the scratchpad vector
 * 0x128. The signed byte +0xF9 is the joint count; joint i's entry is the four bytes at +0xF8 + 4 * i (byte 1 the parent, -1 for none, which leaves
 * the joint untouched; byte 2 an index: 0 copies joint 0's matrix, else the matrix is the parent's times the rotation of the scratchpad vector 0x128 +
 * 8 * index). The halfwords +0x158..+0x15C are a scale (shifted by the scratchpad byte 0x74): with flag 0x40 of byte +6 the root matrix and each
 * joint's are scaled by it times a byte triple / 32 (the lead triple at +0x388, or +0x540 for class 0x40, then one per joint four bytes apart), else
 * by the scale itself. The positions are halfword triples at +0x180 + 8 * joint: joint 0's is the scratchpad vector 0x120 (multiplied by 8 in place)
 * turned by the root matrix plus the record's position (+0x14..+0x18, shifted); a joint with a parent and an index takes the parent's plus the vector
 * `index` of the offset table (its address the word +0x9C) turned by the parent's matrix, one with index 0 joint 0's. What the joints are (which
 * actors use this form) is not read here. */
#define SHIFT (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)))
void Actor_joint_pose_build(u8 *rec, MATRIX *m) {
    s16 scale[3];
    MATRIX rot;
    VECTOR vec;
    u32 offset_table;
    MATRIX *joint;
    MATRIX *dst;
    u8 *scale_bytes;
    s32 count;
    u32 i;
    u8 *frame;
    u8 *pos, *entry;
    s32 parent, vec_index;

    joint = (MATRIX *)(rec + (func_8002FE74(rec[1]) == 0x40 ? 0x240 : 0x1E8));
    frame = MEMMAP_PTR(SCRATCHPAD(0x120));
    offset_table = *(u32 *)(rec + 0x9C); /* PS1-layout */
    *(MATRIX *)(rec + 0x160) = *m;
    scale[0] = *(s16 *)(rec + 0x158) << SHIFT; /* PS1-layout */
    scale[1] = *(s16 *)(rec + 0x15A) << SHIFT;
    scale[2] = *(s16 *)(rec + 0x15C) << SHIFT;
    RotMatrix(MEMMAP_PTR(SCRATCHPAD(0x128)), &rot);
    MulMatrix0(m, &rot, joint);
    /* the count and the parent are signed bytes, as the asm loads them (lb; without the casts lbu: 1 differing line each) */
    count = (s8)rec[0xF9]; /* PS1-layout */
    for (i = 1; i < (u32)count; i++) {
        /* PS1-layout: the joint entries from +0xFC (four bytes: +1 the parent, +2 the index) */
        dst = &joint[i];
        entry = rec + 0xF8 + i * 4;
        /* -1 is no parent (a signed byte: lb) */
        parent = (s8)entry[1]; /* PS1-layout */
        vec_index = entry[2];
        if (parent < 0) {
            continue;
        }
        if (vec_index != 0) {
            RotMatrix((SVECTOR *)(frame + 8 + vec_index * 8), &rot); /* PS1-layout: the scratchpad vectors from 0x128 */
            MulMatrix0(&joint[parent], &rot, dst);
        } else {
            *(B20 *)dst = *(B20 *)joint;
        }
    }
    if (rec[6] & 0x40) {
        /* PS1-layout: the scale halfwords +0x158..+0x15C times the lead byte triple (+0x388 or +0x540) */
        scale_bytes = rec + (func_8002FE74(rec[1]) == 0x40 ? 0x540 : 0x388);
        vec.vx = (s32)((u32)(*(s16 *)(rec + 0x158) * scale_bytes[0]) << SHIFT) >> 5;
        vec.vy = (s32)((u32)(*(s16 *)(rec + 0x15A) * scale_bytes[1]) << SHIFT) >> 5;
        vec.vz = (s32)((u32)(*(s16 *)(rec + 0x15C) * scale_bytes[2]) << SHIFT) >> 5;
        ScaleMatrix((MATRIX *)(rec + 0x160), &vec);
        for (i = 0; i < (u32)count; i++) {
            /* PS1-layout: the scale halfwords +0x158..+0x15C, the joint's byte triple (four bytes a joint, after the lead entry) */
            vec.vx = (s32)((u32)(*(s16 *)(rec + 0x158) * scale_bytes[i * 4 + 4]) << SHIFT) >> 5;
            vec.vy = (s32)((u32)(*(s16 *)(rec + 0x15A) * scale_bytes[i * 4 + 5]) << SHIFT) >> 5;
            vec.vz = (s32)((u32)(*(s16 *)(rec + 0x15C) * scale_bytes[i * 4 + 6]) << SHIFT) >> 5;
            ScaleMatrix(&joint[i], &vec);
        }
    } else {
        vec.vx = scale[0];
        vec.vy = scale[1];
        vec.vz = scale[2];
        ScaleMatrix((MATRIX *)(rec + 0x160), &vec);
        for (i = 0; i < (u32)count; i++) {
            ScaleMatrix(&joint[i], &vec);
        }
    }
    ((u16 *)frame)[0] <<= 3;
    ((u16 *)frame)[1] <<= 3;
    ((u16 *)frame)[2] <<= 3;
    ApplyMatrix((MATRIX *)(rec + 0x160), (SVECTOR *)frame, &vec); /* PS1-layout */
    *(s16 *)(rec + 0x180) = vec.vx + (*(s16 *)(rec + 0x14) << SHIFT);
    *(s16 *)(rec + 0x182) = vec.vy + (*(s16 *)(rec + 0x16) << SHIFT);
    *(s16 *)(rec + 0x184) = vec.vz + (*(s16 *)(rec + 0x18) << SHIFT);
    for (i = 1; i < (u32)count; i++) {
        /* PS1-layout: the joint entries from +0xFC (four bytes), the joint positions from +0x180 (eight bytes) */
        entry = rec + 0xF8 + i * 4;
        pos = rec + i * 8;
        /* -1 is no parent (a signed byte: lb) */
        parent = (s8)entry[1]; /* PS1-layout */
        vec_index = entry[2];
        if (parent < 0) {
            continue;
        }
        if (vec_index != 0) {
            /* PS1-layout: the joint's position (+0x180 + 8 * joint) from its parent's */
            ApplyMatrix(&joint[parent], PS1_P(SVECTOR, offset_table) + vec_index, &vec);
            *(u16 *)(pos + 0x180) = *(u16 *)(rec + ((u32)parent << 3) + 0x180) + vec.vx;
            *(u16 *)(pos + 0x182) = *(u16 *)(rec + ((u32)parent << 3) + 0x182) + vec.vy;
            *(u16 *)(pos + 0x184) = *(u16 *)(rec + ((u32)parent << 3) + 0x184) + vec.vz;
        } else {
            /* PS1-layout: joint 0's position halfwords */
            *(u16 *)(pos + 0x180) = *(u16 *)(rec + 0x180);
            *(u16 *)(pos + 0x182) = *(u16 *)(rec + 0x182);
            *(u16 *)(pos + 0x184) = *(u16 *)(rec + 0x184);
        }
    }
}
#undef SHIFT

void func_80017684(s32 *src, s32 *dst, s32 count);

/* Decode the packed pose selected by the animation record. Copy the frame to scratchpad 0x180,
 * unpack 75 little-endian 12-bit fields into 25 vectors at scratchpad 0x120 and sign-extend the root.
 * Each output vector retains its unused pad halfword. */
void func_80033A28(u8 *rec) {
    /* PS1-layout: byte offsets into the record and the packed frame words */
    u32 *anim_frame_tables = PS1_P(u32, *(u32 *)(rec + 0xA0)); /* PS1-layout */
    u32 *frame_addresses = PS1_P(u32, anim_frame_tables[rec[0xAC]]);
    u16 *pose_out;
    u32 *packed_words;
    SVECTOR *root;
    s32 groups_left;

    /* PS1-layout: byte offsets into the record and the packed frame words */
    func_80017684(PS1_P(s32, frame_addresses[*PS1_P(u8, *(u32 *)(rec + 0x98))]), MEMMAP_PTR(SCRATCHPAD(0x180)), 0x20);
    pose_out = MEMMAP_PTR(SCRATCHPAD(0x120));
    packed_words = MEMMAP_PTR(SCRATCHPAD(0x180));
    /* Each group uses nine packed words for eight vectors. The bit pattern repeats every three words. */
    for (groups_left = 3; groups_left != 0; groups_left--) {
        /* PS1-layout: byte offsets into the record and the packed frame words */
        *pose_out++ = *packed_words & 0xFFF;
        *pose_out++ = (*packed_words & 0xFFF000) >> 12;
        *pose_out = ((*packed_words & 0xFF000000) >> 24) | ((packed_words[1] & 0xF) << 8);
        packed_words++;
        pose_out += 2;
        *pose_out++ = (*packed_words & 0xFFF0) >> 4;
        *pose_out++ = (*packed_words & 0xFFF0000) >> 16;
        *pose_out = ((*packed_words & 0xF0000000) >> 28) | (((u8 *)packed_words)[4] << 4);
        packed_words++;
        pose_out += 2;
        *pose_out++ = (*packed_words & 0xFFF00) >> 8;
        *pose_out = (*packed_words & 0xFFF00000) >> 20;
        packed_words++;
        pose_out++;
        *pose_out = *packed_words & 0xFFF;
        pose_out += 2;
        *pose_out++ = (*packed_words & 0xFFF000) >> 12;
        *pose_out = ((*packed_words & 0xFF000000) >> 24) | ((packed_words[1] & 0xF) << 8);
        packed_words++;
        pose_out++;
        *pose_out = (*packed_words & 0xFFF0) >> 4;
        pose_out += 2;
        *pose_out++ = (*packed_words & 0xFFF0000) >> 16;
        *pose_out = ((*packed_words & 0xF0000000) >> 28) | (((u8 *)packed_words)[4] << 4);
        packed_words++;
        pose_out++;
        *pose_out = (*packed_words & 0xFFF00) >> 8;
        pose_out += 2;
        *pose_out = (*packed_words & 0xFFF00000) >> 20;
        packed_words++;
        pose_out++;
        *pose_out++ = *packed_words & 0xFFF;
        *pose_out = (*packed_words & 0xFFF000) >> 12;
        pose_out += 2;
        *pose_out = ((*packed_words & 0xFF000000) >> 24) | ((packed_words[1] & 0xF) << 8);
        packed_words++;
        pose_out++;
        *pose_out++ = (*packed_words & 0xFFF0) >> 4;
        *pose_out = (*packed_words & 0xFFF0000) >> 16;
        pose_out += 2;
        *pose_out = ((*packed_words & 0xF0000000) >> 28) | (((u8 *)packed_words)[4] << 4);
        packed_words++;
        pose_out++;
        *pose_out++ = (*packed_words & 0xFFF00) >> 8;
        *pose_out = (*packed_words & 0xFFF00000) >> 20;
        packed_words++;
        pose_out += 2;
    }
    /* the 25th vector */
    /* PS1-layout: byte offsets into the record and the packed frame words */
    *pose_out = *packed_words & 0xFFF;
    pose_out++;
    *pose_out = (*packed_words << 8) >> 20;
    pose_out[1] = ((u8 *)packed_words)[3] | ((packed_words[1] & 0xF) << 8);
    root = MEMMAP_PTR(SCRATCHPAD(0x120));
    /* the root vector's fields are 12-bit signed: sign-extend them; NEEDED: (u16) reads (alt: s16 reads, 3 differing lines, same size) */
    root->vx = (s32)((u32)(u16)root->vx << 20) >> 20;
    root->vy = (s32)((u32)(u16)root->vy << 20) >> 20;
    root->vz = (s32)((u32)(u16)root->vz << 20) >> 20;
}

typedef struct {
    u32 w[8];
} Words32; /* aligned 32-byte copy unit: a whole MATRIX rotation part and translation */

/* Composes a pose: copies `src` to the scratch matrix POSE_MAT, moves its translation by `offs` rotated by it, then turns it by the rotation `rot` (RotMatrix, MulMatrix) and copies the result to `dst`. */
void func_80033D80(MATRIX *src, MATRIX *dst, SVECTOR *rot, SVECTOR *offs) {
    VECTOR moved;
    MATRIX rotm;

    *(Words32 *)POSE_MAT = *(Words32 *)src;
    ApplyMatrix(POSE_MAT, offs, &moved);
    POSE_MAT->t[0] += moved.vx;
    POSE_MAT->t[1] += moved.vy;
    POSE_MAT->t[2] += moved.vz;
    RotMatrix(rot, &rotm);
    MulMatrix(POSE_MAT, &rotm);
    *(Words32 *)dst = *(Words32 *)POSE_MAT;
}

extern s32 D_800988E0[], D_80098798[]; /* [] keeps lui addressing (outside the gp window) */

/* Clears the near-object state: the record count D_800988E0 (func_8003450C's), the slot mask D_80098798 set to 0xFF (the 24 top bits that
 * select near objects all clear: every slot free), the ids (byte +6) of the four 0x14-byte entries of the list D_8009A300, its count D_80098560 and the two
 * words after it.
 * MATCHING (m7-swfix17; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared externs, the form docs/compiler.md
 * ("Extern redeclaration") prescribes for objects reached by absolute address; it was kept FUNCTIONAL only for that declaration. */
void Nearobj_state_clear(void) {
    D_800988E0[0] = 0;
    D_80098798[0] = 0xFF;
    D_8009A306[0] = 0;
    D_8009A31A[0] = 0;
    D_8009A32E[0] = 0;
    D_8009A342[0] = 0;
    D_80098560 = 0;
    Nearobj_selected_id = 0;
    Nearobj_switch_cooldown = 0;
}

#ifdef NON_MATCHING
/* The original's scratch globals (main's bss): the matrix D_8009857C, the vectors D_800985FC and D_80098604 (halfwords), D_8009860C, D_8009861C, D_8009863C and
 * D_8009864C (words), laid out as the asm uses them. The matching form (single-member structs, one gp-relative symbol per member: the code is the original's except
 * the registers, 40 lines of register numbering, permuter best 180) is in docs/hard-ptrorder.md. */
extern MATRIX D_8009857C;
extern SVECTOR D_800985FC;
extern SVECTOR D_80098604;
extern VECTOR D_8009860C;
extern VECTOR D_8009861C;
extern VECTOR D_8009863C;
extern VECTOR D_8009864C;

/* Steers the direction dir towards cur: with (dir . cur) << 4 at or above b the result is dir itself. Else the frame (cur x (dir x cur), dir x cur, cur) (the columns
 * of the matrix) turns the two vectors (a, 0, b >> 16) and (-a, 0, b >> 16) to world axes, and the one that lies nearer to dir (the larger dot product; the second one
 * on a tie) is normalised into *out. Returns out. The dot products wrap in 32 bits, as the asm's. */
SVECTOR *func_80033F04(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b) {
    u32 dot1;
    u32 dot2;
    s16 hi;

    if ((s32)(((u32)(dir->vx * cur->vx) + (u32)(dir->vy * cur->vy) + (u32)(dir->vz * cur->vz)) << 4) >= b) {
        *out = *dir;
        return out;
    }
    D_8009857C.m[0][2] = cur->vx;
    D_8009857C.m[1][2] = cur->vy;
    D_8009857C.m[2][2] = cur->vz;
    D_8009860C.vx = dir->vx;
    D_8009860C.vy = dir->vy;
    D_8009860C.vz = dir->vz;
    D_8009861C.vx = cur->vx;
    D_8009861C.vy = cur->vy;
    D_8009861C.vz = cur->vz;
    OuterProduct12(&D_8009860C, &D_8009861C, &D_8009863C);
    OuterProduct12(&D_8009861C, &D_8009863C, &D_8009864C);
    hi = (u32)b >> 16;
    D_800985FC.vx = a;
    D_800985FC.vy = 0;
    D_800985FC.vz = hi;
    D_80098604.vx = -(u32)a;
    D_80098604.vy = 0;
    D_80098604.vz = hi;
    D_8009857C.m[0][1] = D_8009863C.vx;
    D_8009857C.m[1][1] = D_8009863C.vy;
    D_8009857C.m[2][1] = D_8009863C.vz;
    D_8009857C.m[0][0] = D_8009864C.vx;
    D_8009857C.m[1][0] = D_8009864C.vy;
    D_8009857C.m[2][0] = D_8009864C.vz;
    ApplyMatrix(&D_8009857C, &D_800985FC, &D_8009860C);
    dot1 = (u32)dir->vx * (u32)D_8009860C.vx + (u32)dir->vy * (u32)D_8009860C.vy + (u32)dir->vz * (u32)D_8009860C.vz;
    ApplyMatrix(&D_8009857C, &D_80098604, &D_8009861C);
    dot2 = (u32)dir->vx * (u32)D_8009861C.vx + (u32)dir->vy * (u32)D_8009861C.vy + (u32)dir->vz * (u32)D_8009861C.vz;
    VectorNormalS((s32)dot2 < (s32)dot1 ? &D_8009860C : &D_8009861C, &D_800985FC);
    *out = D_800985FC;
    return out;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/actor_anim", func_80033F04);
#endif
