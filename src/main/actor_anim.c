#include "version.h"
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

/* The part of an actor record (PS1-layout) that Actor_anim_start writes and reads: the same fields as ActAnimSel at the first animation's offsets;
 * also the view of the twin ticks Actor_anim_step_primary and func_80032488. */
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
void Actor_anim_unpack_pose(u8 *rec);
void Actor_pose_build_yaw(u8 *rec);

/* Selects animation `anim_id` of the record and its entry `entry_idx` (8-byte steps), caches their addresses and reloads the pose. */
void func_800322A8(u8 *rec, s32 anim_id, s32 entry_idx) {
    u32 anim;
    u32 entry;

    anim = PS1_P(u32, *(u32 *)(rec + 0x90))[anim_id]; /* PS1-layout */
    entry_idx = entry_idx * 8;
    ((ActAnimSel1 *)rec)->id = anim_id;
    ((ActAnimSel1 *)rec)->anim = anim;
    entry = anim + entry_idx;
    ((ActAnimSel1 *)rec)->entry = entry;
    ((ActAnimSel1 *)rec)->first = *PS1_P(u32, entry);
    Actor_anim_unpack_pose(rec);
    Actor_pose_build_yaw(rec);
}

/* The twin of func_800322A8 without the second reload (Actor_pose_build_yaw): selects animation `anim_id` of the record and its entry `entry_idx` (8-byte steps), caches their addresses and reloads the pose. */
void Actor_anim_select_no_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx) {
    u32 anim;
    u32 entry;

    anim = PS1_P(u32, *(u32 *)(rec + 0x90))[anim_id]; /* PS1-layout */
    entry_idx = entry_idx * 8;
    ((ActAnimSel1 *)rec)->id = anim_id;
    ((ActAnimSel1 *)rec)->anim = anim;
    entry = anim + entry_idx;
    ((ActAnimSel1 *)rec)->entry = entry;
    ((ActAnimSel1 *)rec)->first = *PS1_P(u32, entry);
    Actor_anim_unpack_pose(rec);
}

/* Step the primary animation when its key stays the same. When the hold
 * expires, the entry control byte selects repeat, jump, or advance.
 * Decode the resulting pose and rebuild the bone matrices. */
void Actor_anim_step_primary(u8 *actor, u8 unused) {
    s32 entry_address = ((ActAnimSel1 *)actor)->entry;
    s8 delay; /* a signed byte (as s32: 12 differing lines, 168 B against 176) */
    s32 control;
    s32 entry_test;
    u32 previous_entry;
    u8 *pose_word;
    /* Unused frame slot shared by sibling func_80032488. Both leave sp+16..23 untouched in their 32-byte frames. */
    u8 pad[8];

    delay = actor[0xA5] - 1; /* PS1-layout */
    actor[0xA5] = delay; /* PS1-layout */
    entry_test = delay;
    entry_test = entry_test == 0;
    if (entry_test) {
        control = *(s8 *)PS1_P(u8, entry_address + 3);
        entry_test = control;
        pose_word = (u8 *)&((ActAnimSel1 *)actor)->first;
        if (control < 0) {
            if (control == -1) {
                actor[0xA5] = *PS1_P(u8, entry_address + 1); /* PS1-layout */
            } else {
                entry_address = ((ActAnimSel1 *)actor)->anim + (entry_test & 0x7F) * 8;
                ((ActAnimSel1 *)actor)->entry = entry_address;
                *(u32 *)pose_word = *PS1_P(u32, entry_address);
            }
        } else {
            previous_entry = ((ActAnimSel1 *)actor)->entry;
            ((ActAnimSel1 *)actor)->entry = previous_entry + 8;
            ((ActAnimSel1 *)actor)->first = *PS1_P(u32, previous_entry + 8);
        }
    }
    Actor_anim_decode_frames(actor);
    Actor_pose_build(actor);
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

/* The part of an actor record (PS1-layout) that Actor_anim_step_secondary reads and writes; +0x100 is a word and also the bytes (phase, hold count). */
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

/* Ticks the secondary animation after Actor_mode_step keeps its key.
 * Saves the supplied low mode bits at +0x106; the incoming key is unused.
 * At zero hold, advances, reloads the delay or branches by entry byte +3.
 * m7-farmperm3: saves the entry before reusing its local for
 * the zero test (separate test local: 7 differing lines). A finished
 * animation can leave a nonaddress entry word; translate only at zero. */
/* Without the pad: 3 differing lines, 136 B against 140 (m7-devsweep6). */
/* FAKEMATCH(frame-pad): the unused pad[8] gives the original's 8 B leaf frame (sp+0..7 unused); no function of this file has that frame (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Actor_anim_step_secondary(void *record, s32 mode_or_control, s32 control) {
    ActAnimStep *actor = record;
    AnimEntry *entry;
    u32 entry_addr;
    u32 entry_or_expired;
    /* unused: sizes the original's 8 B leaf frame (the frame-pad device above) */
    u8 pad[8];

    entry_or_expired = actor->entry;
    actor->h106 = mode_or_control;
    actor->cur.b.hold--;
    entry_addr = entry_or_expired;
    entry_or_expired = actor->cur.b.hold == 0;
    if (entry_or_expired) {
        entry = PS1_P(AnimEntry, entry_addr); /* only here: the address is followed only when the hold count reaches 0 (a stale entry word must not be translated before) */
        control = entry->b.b3;
        mode_or_control = control;
        if (control < 0) {
            if (control == -1) {
                actor->cur.b.hold = entry->b.b1;
            } else {
                actor->entry = actor->anim + (mode_or_control & 0x7F) * 8;
                actor->cur.w = PS1_P(AnimEntry, actor->entry)->w;
            }
        } else {
            actor->entry += 8;
            actor->cur.w = PS1_P(AnimEntry, actor->entry)->w;
        }
    }
}

/* Animation tick of an actor record (PS1-layout; twin of Actor_anim_step_primary): counts the delay byte (+0xA5) down; at 0 reads the
 * control byte (+3) of the entry at +0x98: -1 restarts the delay from entry byte +1, another negative value jumps to entry
 * (b & 0x7F) of the animation at +0x94, otherwise the next entry. The entry's first word becomes +0xA4. Then calls
 * Actor_anim_unpack_pose (pose reload) and Actor_pose_build_yaw. Called every frame by the stage overlays. */
void func_80032488(void *arg) {
    u8 *rec = arg;
    s32 entry = ((ActAnimSel1 *)rec)->entry;
    s8 delay; /* a signed byte (as s32: 12 differing lines, 168 B against 176) */
    s32 control;
    s32 flag;
    u32 next_entry;
    u8 *pose_word;
    /* unused frame slot shared with the sibling functions Actor_anim_step_primary, Moji_cmd_84_wait_stop, Moji_cmd_87_wait_color (in this unit): the same 32 B frame, registers saved at sp+24/28 */
    u8 pad[8];

    delay = rec[0xA5] - 1; /* PS1-layout: the delay, byte 1 of the pose word (first) */
    rec[0xA5] = delay;
    flag = delay;
    flag = flag == 0;
    if (flag) {
        control = *(s8 *)PS1_P(u8, entry + 3);
        flag = control;
        pose_word = (u8 *)&((ActAnimSel1 *)rec)->first;
        if (control < 0) {
            if (control == -1) {
                rec[0xA5] = *PS1_P(u8, entry + 1); /* PS1-layout */
            } else {
                entry = ((ActAnimSel1 *)rec)->anim + (flag & 0x7F) * 8;
                ((ActAnimSel1 *)rec)->entry = entry;
                *(u32 *)pose_word = *PS1_P(u32, entry);
            }
        } else {
            next_entry = ((ActAnimSel1 *)rec)->entry;
            ((ActAnimSel1 *)rec)->entry = next_entry + 8;
            ((ActAnimSel1 *)rec)->first = *PS1_P(u32, next_entry + 8);
        }
    }
    Actor_anim_unpack_pose(rec);
    Actor_pose_build_yaw(rec);
}

/* The twin of Actor_anim_step_primary and func_80032488 that reloads only the pose (Actor_anim_unpack_pose): counts the delay byte +0xA5 down; at 0 reads the control byte (+3)
 * of the entry at +0x98: -1 restarts the delay from the entry's byte +1, another negative value jumps to entry (b & 0x7F) of the animation at +0x94, otherwise
 * the entry 8 bytes on; the entry's first word becomes +0xA4. */
/* FAKEMATCH(frame-pad): the unused pad[8] gives the original's 32 B frame (ra at sp+24, sp+16..23 and sp+28..31 unused); no function of this file has that frame (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Actor_anim_step_pose(void *rec) {
    u8 *r = rec;
    s32 entry = *(u32 *)(r + 0x98);
    s8 delay; /* kept as written: local `delay`: s8 -> s32 changes 11 lines (156 -> 148 B) */
    s32 control;
    s32 scratch;
    u32 next;
    u8 *word_ptr;
    /* unused: sizes the original's 32 B frame (the frame-pad device above; the same frame in Load_screen_end_step1, Load_screen_end_step and
     * Music_request_area_sequence_change, all in other files) */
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
    Actor_anim_unpack_pose(r);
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
 * halfword +0xB4, and the point -0x96 up from bone 1 is stored at +0x420. Callers: Actor_anim_start, the tick Actor_anim_step_primary and Actor_frame_update; which
 * bone is which body part is not read here. */

#define POSE_BONE(off) PS1_P(SVECTOR, bone_table + (off))

/* The part of an actor record (PS1-layout) that the pose builders read: the position halfwords (lh: Actor_pose_build,
 * Actor_bone_pose_build and Actor_joint_pose_build) and the heading halfword (lhu: Actor_pose_build and Actor_pose_build_yaw). */
typedef struct {
    u8 pad0[0x14];
    s16 x, y, z; /* position */
    u8 pad1A[0x56 - 0x1A];
    u16 yaw;     /* heading */
} ActPoseRec;
PS1_LAYOUT(ActPoseRec, 0x58);

void Actor_pose_build(void *rec) {
    u8 *r = rec;
    SVECTOR *root_pos;
    SVECTOR rot;
    VECTOR point;
    u32 bone_table;
    SVECTOR *frame_b0, *frame_b2, *frame_b5;

    Actor_pose_stack_reset();
    POSE_MAT->t[0] = ((ActPoseRec *)r)->x << POSE_SHIFT;
    POSE_MAT->t[1] = ((ActPoseRec *)r)->y << POSE_SHIFT;
    POSE_MAT->t[2] = ((ActPoseRec *)r)->z << POSE_SHIFT;
    rot.vx = 0;
    rot.vy = ((ActPoseRec *)r)->yaw - *(u16 *)(r + 0x116); /* PS1-layout: +0x116 has this one reader */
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

void Memory_copy_words(s32 *src, s32 *dst, s32 count);

/* PS1-layout: the frame list of slot `slot` (the PS1 address of a word holding the list's address): its entry number is the byte the word at r + ent_off
 * points to, and the frame is the address stored at list + 4 * entry. */
static inline s32 *Pose_frame(u8 *r, u32 slot, u32 ent_off) {
    u32 frames = *PS1_P(u32, slot);
    /* The animation entry is unconditionally followed, including zero. */
    u32 f = *PS1_P_LOW(u8, *(u32 *)(r + ent_off));

    /* The frame list and selected packed frame are unconditional follows too. */
    return PS1_P_LOW(s32, *PS1_P_LOW(u32, frames + f * 4));
}

/* Read the bits of a 12-bit component that fit in this word. At shifts 24 and 28 the rest comes from the next word. */
static inline u16 Pose_word_field(u32 word, u32 shift) {
    return (word & (0xFFFu << shift)) >> shift;
}

/* Actor_anim_start, Actor_anim_step_primary and Actor_frame_update call this to rebuild both poses.
 * It copies the packed frames to scratchpad, decodes their 12-bit coordinates and sign-extends the first pose’s three root coordinates.
 * The first pose overwrites part of its packed input before the final component reads it. */
void Actor_anim_decode_frames(void *record) {
    u8 *actor = record;
    s32 *primary_frame, *secondary_frame;
    u32 primary_index, secondary_index;
    u32 primary_bank, secondary_bank;
    u32 *packed;
    u16 *out, *root;

    /* The selectors (ActAnimSel1's id at +0xAC, ActAnimSel's at +0x104) use signed bank nibbles. Both ninth jump-table entries share the default. */
    primary_index = ((ActAnimSel1 *)actor)->id;
    /* Unsigned bank selection differs by 26 lines and shortens the function by four bytes. */
    switch ((s8)primary_index >> 4) {
    case 0:
    case 1:
    case 2:
    case 3:
        primary_bank = POSE_TABLE_0;
        break;
    case 4:
    case 5:
        primary_bank = POSE_TABLE_4A;
        if (((ActAnimSel1 *)actor)->alt0) /* alternate animation bank flag */
            primary_bank = POSE_TABLE_4B;
        primary_index -= 0x40;
        break;
    case 6:
    case 7:
        primary_bank = POSE_TABLE_6A;
        if (((ActAnimSel1 *)actor)->alt1) /* alternate animation bank flag */
            primary_bank = POSE_TABLE_6B;
        primary_index -= 0x60;
        break;
    case 8:
    default:
        primary_bank = POSE_TABLE_8;
        primary_index -= 0x80;
        break;
    }
    secondary_index = ((ActAnimSel *)actor)->id; /* second frame selector */
    /* Unsigned bank selection here differs by 14 lines and shortens the function by four bytes. */
    switch ((s8)secondary_index >> 4) {
    case 0:
    case 1:
    case 2:
    case 3:
        secondary_bank = POSE_TABLE_0;
        break;
    case 4:
    case 5:
        secondary_bank = POSE_TABLE_4A;
        if (((ActAnimSel *)actor)->alt0) /* alternate animation bank flag */
            secondary_bank = POSE_TABLE_4B;
        secondary_index -= 0x40;
        break;
    case 6:
    case 7:
        secondary_bank = POSE_TABLE_6A;
        if (((ActAnimSel *)actor)->alt1) /* alternate animation bank flag */
            secondary_bank = POSE_TABLE_6B;
        secondary_index -= 0x60;
        break;
    case 8:
    default:
        secondary_bank = POSE_TABLE_8;
        secondary_index -= 0x80;
        break;
    }

    /* Each bank holds four-byte addresses indexed by a signed byte. Dropping the primary conversion differs by two lines and four bytes. */
    primary_frame = Pose_frame(actor, primary_bank + (s8)primary_index * 4, 0x98);
    Memory_copy_words(primary_frame, MEMMAP_PTR(SCRATCHPAD(0x164)), 0x12);
    /* The secondary bank uses the same signed index. Dropping this conversion also differs by two lines and four bytes. */
    secondary_frame = Pose_frame(actor, secondary_bank + (s8)secondary_index * 4, 0xFC);
    Memory_copy_words(secondary_frame, MEMMAP_PTR(SCRATCHPAD(0x1D0)), 0xC);

    /* PS1-layout: write x, y and z while preserving each fourth halfword. */
    packed = MEMMAP_PTR(SCRATCHPAD(0x164));
    out = MEMMAP_PTR(SCRATCHPAD(0x120));
    *out++ = *packed & 0xFFF;
    *out++ = Pose_word_field(*packed, 12);
    *out = Pose_word_field(*packed, 24) | ((packed[1] & 0xF) << 8);
    packed++;
    out += 2;
    *out++ = Pose_word_field(*packed, 4);
    *out++ = Pose_word_field(*packed, 16);
    *out = Pose_word_field(*packed, 28) | (((u8 *)packed)[4] << 4); /* PS1-layout: the split field ends in the next packed byte. */
    packed++;
    out += 2;
    *out++ = Pose_word_field(*packed, 8);
    *out++ = Pose_word_field(*packed, 20);
    packed++;
    *out = *packed & 0xFFF;
    out += 2;
    *out++ = Pose_word_field(*packed, 12);
    *out++ = Pose_word_field(*packed, 24) | ((packed[1] & 0xF) << 8);
    packed++;
    *out = Pose_word_field(*packed, 4);
    out += 2;
    *out++ = Pose_word_field(*packed, 16);
    *out++ = 0;
    *out = 0;
    out += 2;
    *out++ = 0;
    *out++ = Pose_word_field(*packed, 28) | (((u8 *)packed)[4] << 4); /* PS1-layout: the split field ends in the next packed byte. */
    packed++;
    *out = Pose_word_field(*packed, 8);
    out += 2;
    *out++ = Pose_word_field(*packed, 20);
    packed++;
    *out++ = *packed & 0xFFF;
    *out = Pose_word_field(*packed, 12);
    out += 2;
    *out++ = Pose_word_field(*packed, 24) | ((packed[1] & 0xF) << 8);
    packed++;
    *out++ = 0;
    *out = 0;
    out += 2;
    *out++ = 0;
    *out++ = Pose_word_field(*packed, 4);
    *out = Pose_word_field(*packed, 16);
    out += 2;
    *out++ = Pose_word_field(*packed, 28) | (((u8 *)packed)[4] << 4); /* PS1-layout: the split field ends in the next packed byte. */
    packed++;
    *out++ = Pose_word_field(*packed, 8);
    *out = Pose_word_field(*packed, 20);
    packed++;
    out += 2;
    *out++ = *packed & 0xFFF;
    *out++ = Pose_word_field(*packed, 12);
    *out = Pose_word_field(*packed, 24) | ((packed[1] & 0xF) << 8);
    packed++;
    out += 2;
    *out++ = Pose_word_field(*packed, 4);
    *out++ = 0;
    *out = 0;
    out += 2;
    *out++ = Pose_word_field(*packed, 16);
    *out++ = Pose_word_field(*packed, 28) | (((u8 *)packed)[4] << 4); /* PS1-layout: the split field ends in the next packed byte. */
    packed++;
    *out = Pose_word_field(*packed, 8);
    out += 2;
    *out++ = Pose_word_field(*packed, 20);
    packed++;
    *out++ = *packed & 0xFFF;
    *out = Pose_word_field(*packed, 12);
    out += 2;
    *out++ = Pose_word_field(*packed, 24) | ((packed[1] & 0xF) << 8);
    packed++;
    *out++ = 0;
    *out = 0;
    out += 2;
    *out++ = Pose_word_field(*packed, 4);
    *out++ = Pose_word_field(*packed, 16);
    *out++ = Pose_word_field(*packed, 28) | (((u8 *)packed)[4] << 4); /* PS1-layout: the split field ends in the next packed byte. */

    packed = MEMMAP_PTR(SCRATCHPAD(0x1D0));
    out = MEMMAP_PTR(SCRATCHPAD(0x1A0));
    *out++ = *packed & 0xFFF;
    *out++ = Pose_word_field(*packed, 12);
    *out = Pose_word_field(*packed, 24) | ((packed[1] & 0xF) << 8);
    packed++;
    out += 2;
    *out++ = Pose_word_field(*packed, 4);
    *out++ = Pose_word_field(*packed, 16);
    *out = Pose_word_field(*packed, 28) | (((u8 *)packed)[4] << 4); /* PS1-layout: the split field ends in the next packed byte. */
    packed++;
    out += 2;
    *out++ = Pose_word_field(*packed, 8);
    *out++ = Pose_word_field(*packed, 20);
    packed++;
    *out = *packed & 0xFFF;
    out += 2;
    *out++ = Pose_word_field(*packed, 12);
    *out++ = Pose_word_field(*packed, 24) | ((packed[1] & 0xF) << 8);
    packed++;
    *out = Pose_word_field(*packed, 4);
    out += 2;
    *out++ = Pose_word_field(*packed, 16);
    *out++ = 0;
    *out = 0;
    out += 2;
    *out++ = 0;
    *out++ = Pose_word_field(*packed, 28) | (((u8 *)packed)[4] << 4); /* PS1-layout: the split field ends in the next packed byte. */
    packed++;
    *out = Pose_word_field(*packed, 8);
    out += 2;
    *out++ = Pose_word_field(*packed, 20);
    packed++;
    *out++ = *packed & 0xFFF;
    *out = Pose_word_field(*packed, 12);
    out += 2;
    *out++ = Pose_word_field(*packed, 24) | ((packed[1] & 0xF) << 8);
    packed++;
    *out++ = 0;
    *out = 0;
    out += 2;
    *out++ = 0;
    *out++ = Pose_word_field(*packed, 4);
    *out++ = Pose_word_field(*packed, 16);

    root = MEMMAP_PTR(SCRATCHPAD(0x120));
    root[0] = (s32)((u32)root[0] << 20) >> 20;
    root[1] = (s32)((u32)root[1] << 20) >> 20;
    root[2] = (s32)((u32)root[2] << 20) >> 20;
}

extern s32 Actor_pose_scale; /* a scale (the unit of the pose matrices' 4.12 numbers, in shift-byte steps) */

/* Builds one bone's pose from rotation and position using the scratchpad matrix and shift.
 * Writes its matrix scaled by Actor_pose_scale and a point weighted toward the actor's position.
 * Actor_pose_build supplies bone indices 0..14. */
/* PS1-layout */
void Actor_bone_pose_build(u8 *actor, s32 bone_index, SVECTOR *rotation, SVECTOR *position) {
    VECTOR offset;
    VECTOR scale;
    /* Unused sp+0x30..0x37, shared with original pose-decoding sibling Actor_anim_decode_frames:
     * its frame 0xC8 has no local access/address in sp+0x10..0x9F;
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
    /* PS1-layout: eight-byte bone points +0x3A8; matrices +0x1C8. */
    point_base = actor + bone_index * 8;
    POSE_MAT->t[0] = (s32)((u32)POSE_MAT->t[0] + (u32)offset.vx);
    POSE_MAT->t[1] = (s32)((u32)POSE_MAT->t[1] + (u32)offset.vy);
    POSE_MAT->t[2] = (s32)((u32)POSE_MAT->t[2] + (u32)offset.vz);
    matrix_offset = (u32)bone_index << 5;
    scaled_pos.vx = PS1_SLLV((u32)(((ActPoseRec *)actor)->x), POSE_SHIFT);
    scaled_pos.vy = PS1_SLLV((u32)(((ActPoseRec *)actor)->y), POSE_SHIFT);
    scaled_pos.vz = PS1_SLLV((u32)(((ActPoseRec *)actor)->z), POSE_SHIFT);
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


extern u8 Actor_pose_stack_base[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u32 Actor_pose_stack_top; /* the PS1 address of Actor_pose_stack_base, read by asm in 3 functions: u32, not `u8 *`, so it keeps its 4 bytes on the PC */

/* Starts an empty matrix stack for Actor_pose_build and Actor_joint_pose_build.
 * The top address starts at Actor_pose_stack_base and grows down as matrices are saved. */
void Actor_pose_stack_reset(void) {
    Actor_pose_stack_top = PS1_A(Actor_pose_stack_base);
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
void Actor_pose_build_yaw(u8 *rec) {
    SVECTOR yaw;
    MATRIX rot_matrix;

    yaw.vx = 0;
    yaw.vy = ((ActPoseRec *)rec)->yaw;
    yaw.vz = 0;
    PC_HOOK(pose_matrix_init, &rot_matrix);
    RotMatrix(&yaw, &rot_matrix);
    Actor_joint_pose_build(rec, &rot_matrix);
}

/* Like Actor_pose_build_yaw (yaw only) but from all three angle halfwords at +0x54 of the record, rotated in Y, X, Z order
 * (RotMatrixYXZ); Actor_joint_pose_build then poses the joints with that matrix. The stage actors call it after each anim step. */
void Actor_pose_build_yxz(u8 *rec) {
    MATRIX rot_matrix;

    PC_HOOK(pose_matrix_init, &rot_matrix);
    RotMatrixYXZ((SVECTOR *)(rec + 0x54), &rot_matrix);
    Actor_joint_pose_build(rec, &rot_matrix);
}

typedef struct { u8 r, g, b, pad; } AnimRgb;
/* Actor scale view (PS1-layout) with a root triple at +0x540 and 24 joint triples. */
typedef struct {
    u8 pad0[6];
    u8 flags;
    u8 pad7[0x540 - 7];
    AnimRgb lead;
    AnimRgb tab[24];
} ActAnimColor;
PS1_LAYOUT(ActAnimColor, 0x5A4);

/* Reset the root and 24 joint scale triples to unity (0x20) and enable
 * the per-axis factors with flag 0x40. Actor_joint_pose_build selects
 * this +0x540 table for class 0x40. */
void Actor_reset_24_joint_scales(ActAnimColor *scales) {
    s32 joint;

    scales->lead.r = scales->lead.g = scales->lead.b = 0x20;
    for (joint = 0; joint < 24; joint++) {
        scales->tab[joint].r = scales->tab[joint].g = scales->tab[joint].b = 0x20;
    }
    scales->flags |= 0x40;
}

/* Actor scale view (PS1-layout) with a root triple at +0x388 and 13 joint triples. */
typedef struct {
    u8 pad0[6];
    u8 flags;
    u8 pad7[0x388 - 7];
    AnimRgb lead;
    AnimRgb tab[13];
} ActAnimColor2;
PS1_LAYOUT(ActAnimColor2, 0x3C0);

/* Reset the root and 13 joint scale triples at +0x388 to unity (0x20).
 * Set flag 0x40 so Actor_joint_pose_build applies the per-axis factors.
 * Actor setup in st09, st0e, st13, st14 and st1d passes the record base. */
void Actor_reset_13_joint_scales(u8 *actor) {
    ActAnimColor2 *scales = (ActAnimColor2 *)actor; /* PS1-layout: the callers hand the record as a byte pointer */
    s32 joint;

    scales->lead.r = scales->lead.g = scales->lead.b = 0x20;
    for (joint = 0; joint < 13; joint++) {
        scales->tab[joint].r = scales->tab[joint].g = scales->tab[joint].b = 0x20;
    }
    scales->flags |= 0x40;
}

/* Builds the pose of a jointed record from its root matrix m (Actor_pose_build_yaw turns the record by its yaw, Actor_pose_build_yxz by its three angles; st1d's
 * objects in text_8010A570.c pass a joint matrix of another record). The record's byte +1 picks, through Pool_class_of_id, where the joint matrices go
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

    joint = (MATRIX *)(rec + (Pool_class_of_id(rec[1]) == 0x40 ? 0x240 : 0x1E8)); /* PS1-layout */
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
        scale_bytes = rec + (Pool_class_of_id(rec[1]) == 0x40 ? 0x540 : 0x388);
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
    *(s16 *)(rec + 0x180) = vec.vx + (((ActPoseRec *)rec)->x << SHIFT);
    *(s16 *)(rec + 0x182) = vec.vy + (((ActPoseRec *)rec)->y << SHIFT);
    *(s16 *)(rec + 0x184) = vec.vz + (((ActPoseRec *)rec)->z << SHIFT);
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

/* Copy the selected packed frame to scratchpad +0x180 and decode its 25
 * vectors at +0x120, preserving the pads. Output stays behind unread input.
 * Actor_joint_pose_build scales the signed root translation at +0x120 by eight
 * and reads rotations from +0x128 onward. */
void Actor_anim_unpack_pose(u8 *actor) {
    /* PS1-layout: byte offsets into the record and the packed frame words */
    u32 *anim_frame_tables = PS1_P(u32, *(u32 *)(actor + 0xA0)); /* PS1-layout */
    u32 *frame_addresses = PS1_P(u32, anim_frame_tables[((ActAnimSel1 *)actor)->id]);
    u16 *pose_out;
    u32 *packed_words;
    SVECTOR *root;
    s32 groups_left;

    /* PS1-layout: byte offsets into the record and the packed frame words */
    Memory_copy_words(PS1_P(s32, frame_addresses[*PS1_P(u8, ((ActAnimSel1 *)actor)->entry)]), MEMMAP_PTR(SCRATCHPAD(0x180)), 0x20);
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

/* Composes a pose: copies `src` to the scratch matrix POSE_MAT, moves its translation by `offs` rotated by it, then turns it by the rotation `rot` (RotMatrix, MulMatrix) and copies the result to `dst`. */
void Actor_pose_compose(MATRIX *src, MATRIX *dst, SVECTOR *rot, SVECTOR *offs) {
    VECTOR moved;
    MATRIX rotm;

    *POSE_MAT = *src;
    ApplyMatrix(POSE_MAT, offs, &moved);
    POSE_MAT->t[0] += moved.vx;
    POSE_MAT->t[1] += moved.vy;
    POSE_MAT->t[2] += moved.vz;
    RotMatrix(rot, &rotm);
    MulMatrix(POSE_MAT, &rotm);
    *dst = *POSE_MAT;
}

extern s32 Nearobj_count[], Nearobj_slot_mask[]; /* [] keeps lui addressing (outside the gp window) */

/* Clears the near-object state: the record count Nearobj_count (Nearobj_collide_pairs's), the slot mask Nearobj_slot_mask set to 0xFF (the 24 top bits that
 * select near objects all clear: every slot free), the ids (byte +6) of the four 0x14-byte entries of the list Nearobj_list, its count Nearobj_list_count and the two
 * words after it.
 * MATCHING (m7-swfix17; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared externs, the form docs/compiler.md
 * ("Extern redeclaration") prescribes for objects reached by absolute address; it was kept FUNCTIONAL only for that declaration. */
void Nearobj_state_clear(void) {
    Nearobj_count[0] = 0;
    Nearobj_slot_mask[0] = 0xFF;
    Nearobj_list_id0[0] = 0;
    Nearobj_list_id1[0] = 0;
    Nearobj_list_id2[0] = 0;
    Nearobj_list_id3[0] = 0;
    Nearobj_list_count = 0;
    Nearobj_selected_id = 0;
    Nearobj_switch_cooldown = 0;
}

/* The original's scratch storage: this file's part of main's .sbss (0x8009857C up to 0x8009865C), as file statics in address order (gcc 2.x emits them
 * in declaration order; config/splat.us.main.yaml links this file's .sbss there, inside the bss markers). Only Math_steer_direction reads
 * them: the frame matrix (columns Q, P, cur), the two candidate directions, two work vectors, and the axes P = dir x cur and Q = cur x P.
 * The four D_ fillers are read by nothing in this build (ruling SBSS-Q1 (a), user 2026-12-06): they keep the later objects at their
 * original addresses (docs/hard/hard-m7-sbss857c.md). On PC the function uses the objects in ps1ram at the same addresses instead (see its PC_HOOK). */
static MATRIX Steer_frame;
static s32 D_8009859C[8]; /* no reader in this build; holds the original .sbss layout (SBSS-Q1 (a)) */
static s32 D_800985BC[8]; /* no reader in this build; holds the original .sbss layout (SBSS-Q1 (a)) */
static s32 D_800985DC[8]; /* no reader in this build; holds the original .sbss layout (SBSS-Q1 (a)) */
static SVECTOR Steer_candidate1;
static SVECTOR Steer_candidate2;
static VECTOR Steer_work1;
static VECTOR Steer_work2;
static s32 D_8009862C[4]; /* no reader in this build; holds the original .sbss layout (SBSS-Q1 (a)) */
static VECTOR Steer_axis_p;
static VECTOR Steer_axis_q;

/* Steers the direction dir towards cur: with (dir . cur) << 4 at or above b the result is dir itself. Else the frame (cur x (dir x cur), dir x cur, cur) (the columns
 * of the matrix) turns the two vectors (a, 0, b >> 16) and (-a, 0, b >> 16) to world axes, and the one that lies nearer to dir (the larger dot product; the second one
 * on a tie) is normalised into *out. Returns out. The dot products wrap in 32 bits, as the asm's. */
SVECTOR *Math_steer_direction(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b) {
    u32 dot1;
    u32 dot2;
    s16 hi; /* s16 NEEDED: the asm stores the high half of b as a halfword; s32 gives 39 differing lines, 696 -> 704 B (formlint) */

#ifdef VERSION_PC
    /* PC: the seven objects are used at their original addresses: the hook returns ps1ram's copy of this file's .sbss window (from 0x8009857C), and
     * the names stand for the objects in it at their PS1 offsets, so a dir, cur or out lying across two of them aliases them as on the PS1 (the
     * native statics above stay unused on PC; src/pc/functest/Math_steer_direction.c runs every placement on that window). */
    u8 *const steer_sbss = PC_HOOK(steer_scratch);
#define Steer_frame (*(MATRIX *)(steer_sbss + 0x00))      /* PS1-layout: 0x8009857C */
#define Steer_candidate1 (*(SVECTOR *)(steer_sbss + 0x80)) /* PS1-layout: 0x800985FC */
#define Steer_candidate2 (*(SVECTOR *)(steer_sbss + 0x88)) /* PS1-layout: 0x80098604 */
#define Steer_work1 (*(VECTOR *)(steer_sbss + 0x90))       /* PS1-layout: 0x8009860C */
#define Steer_work2 (*(VECTOR *)(steer_sbss + 0xA0))       /* PS1-layout: 0x8009861C */
#define Steer_axis_p (*(VECTOR *)(steer_sbss + 0xC0))      /* PS1-layout: 0x8009863C */
#define Steer_axis_q (*(VECTOR *)(steer_sbss + 0xD0))      /* PS1-layout: 0x8009864C */
#endif
    /* cur->vx, vy and vz are read again at each use, as the asm loads them (a store into the scratch objects may change a cur that lies on
     * them): NEEDED: caching each in a local gives 43 / 56 / 65 differing lines, 696 -> 688 / 676 / 676 B (formlint) */
    if ((s32)(((u32)(dir->vx * cur->vx) + (u32)(dir->vy * cur->vy) + (u32)(dir->vz * cur->vz)) << 4) >= b) {
        *out = *dir;
    } else {
        Steer_frame.m[0][2] = cur->vx;
        Steer_frame.m[1][2] = cur->vy;
        Steer_frame.m[2][2] = cur->vz;
        Steer_work1.vx = dir->vx;
        Steer_work1.vy = dir->vy;
        Steer_work1.vz = dir->vz;
        Steer_work2.vx = cur->vx;
        Steer_work2.vy = cur->vy;
        Steer_work2.vz = cur->vz;
        OuterProduct12(&Steer_work1, &Steer_work2, &Steer_axis_p);
        OuterProduct12(&Steer_work2, &Steer_axis_p, &Steer_axis_q);
        hi = (u32)b >> 16;
        Steer_candidate1.vx = a;
        Steer_candidate2.vx = -(u32)a;
        Steer_candidate2.vy = 0;
        Steer_candidate1.vy = 0;
        Steer_candidate2.vz = hi;
        Steer_candidate1.vz = hi;
        Steer_frame.m[0][1] = Steer_axis_p.vx;
        Steer_frame.m[1][1] = Steer_axis_p.vy;
        Steer_frame.m[2][1] = Steer_axis_p.vz;
        Steer_frame.m[0][0] = Steer_axis_q.vx;
        Steer_frame.m[1][0] = Steer_axis_q.vy;
        Steer_frame.m[2][0] = Steer_axis_q.vz;
        ApplyMatrix(&Steer_frame, &Steer_candidate1, &Steer_work1);
        dot1 = (u32)dir->vx * (u32)Steer_work1.vx + (u32)dir->vy * (u32)Steer_work1.vy + (u32)dir->vz * (u32)Steer_work1.vz;
        ApplyMatrix(&Steer_frame, &Steer_candidate2, &Steer_work2);
        dot2 = (u32)dir->vx * (u32)Steer_work2.vx + (u32)dir->vy * (u32)Steer_work2.vy + (u32)dir->vz * (u32)Steer_work2.vz;
        if ((s32)dot2 < (s32)dot1) {
            VectorNormalS(&Steer_work1, &Steer_candidate1);
        } else {
            VectorNormalS(&Steer_work2, &Steer_candidate1);
        }
        *out = Steer_candidate1;
    }
    return out;
}
