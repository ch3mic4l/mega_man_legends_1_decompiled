#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "gte.h"
#include "psyq/libgte.h"
#include "psyq/libetc.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "playerpos.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"

/* The word of a table of PS1 addresses (u32 each) at a fixed address, indexed by animation number (C1: read as a u32, followed with PS1_P). */
#define ANIM_ENTRY(table, n) (*(u32 *)MEMMAP_PTR((table) + (n) * 4))

/* The part of an actor record (PS1-layout) that func_800320B8 writes and reads: the same fields as ActAnimSel at the first animation's offsets. */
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

void func_800325D4(void *);
void func_800329D4(void *);

/* ORDER: func_800320B8 must stay before func_800321C8 in this file (their switch jump tables' .rodata order follows the function order);
 * any reorder needs a passing linked `make check`. */
/* Starts animation arg1 (entry arg2) of an actor record: the table is chosen as in func_800321C8; the entry table, the entry, the number
 * and the entry's first word are stored in the record, then the pose is rebuilt (func_800329D4) and drawn (func_800325D4). Like func_800321C8
 * (ANIM_TABLE_*): tools/diff.py shows only relocation lines (symbols vs numbers), make check the identical bytes. */
void func_800320B8(void *rec, u32 arg1, s32 arg2) {
    ActAnimSel1 *r = rec;
    u32 anim;
    u32 entry;

    switch (arg1 >> 4) {
    case 0:
    case 1:
    case 2:
    case 3:
        anim = ANIM_ENTRY(ANIM_TABLE_0, arg1);
        break;
    case 4:
    case 5:
        if (r->alt0 != 0) {
            anim = ANIM_ENTRY(ANIM_TABLE_4B, arg1);
        } else {
            anim = ANIM_ENTRY(ANIM_TABLE_4A, arg1);
        }
        break;
    case 6:
    case 7:
        if (r->alt1 != 0) {
            anim = ANIM_ENTRY(ANIM_TABLE_6B, arg1);
        } else {
            anim = ANIM_ENTRY(ANIM_TABLE_6A, arg1);
        }
        break;
    case 8:
    default:
        anim = ANIM_ENTRY(ANIM_TABLE_8, arg1);
        break;
    }
    entry = anim + arg2 * 8;
    r->anim = anim;
    r->entry = entry;
    r->id = arg1;
    r->first = *PS1_P(u32, entry);
    func_800329D4(r);
    func_800325D4(r);
}

/* The part of an actor record (PS1-layout) that func_800321C8 writes (the animation tables' addresses are u32: C1) and reads. */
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

/* Starts animation arg2 (entry arg3) of an actor record: the animation number's high nibble picks one of the tables (0-3, 4-5 and 6-7
 * with a record flag choosing between two tables each, else the last), and the entry table, the entry, the number and the entry's first
 * word are stored in the record. arg1 is not used. The tables lie outside main's image, so the original addresses them by number
 * (ANIM_TABLE_*, include/memmap.h; gas then builds `addu at,index,at`, not `addu at,at,index`): tools/diff.py shows 13 lines for the
 * symbols splat gave them (relocation only; the instruction words are the same), the linked bytes are identical (make check). */
void func_800321C8(void *rec, s32 arg1, u32 arg2, s32 arg3) {
    ActAnimSel *r = rec;
    u32 anim;
    u32 entry;

    switch (arg2 >> 4) {
    case 0:
    case 1:
    case 2:
    case 3:
        anim = ANIM_ENTRY(ANIM_TABLE_0, arg2);
        break;
    case 4:
    case 5:
        if (r->alt0 != 0) {
            anim = ANIM_ENTRY(ANIM_TABLE_4B, arg2);
        } else {
            anim = ANIM_ENTRY(ANIM_TABLE_4A, arg2);
        }
        break;
    case 6:
    case 7:
        if (r->alt1 != 0) {
            anim = ANIM_ENTRY(ANIM_TABLE_6B, arg2);
        } else {
            anim = ANIM_ENTRY(ANIM_TABLE_6A, arg2);
        }
        break;
    case 8:
    default:
        anim = ANIM_ENTRY(ANIM_TABLE_8, arg2);
        break;
    }
    entry = anim + arg3 * 8;
    r->anim = anim;
    r->entry = entry;
    r->id = arg2;
    r->first = *PS1_P(u32, entry);
}

typedef struct { u32 w[5]; } B20; /* the 20-byte rotation part of a MATRIX, copied as five words */
void func_80033A28(u8 *arg0);
void func_8003346C(u8 *arg0);

/* Selects animation arg1 of the record and its entry arg2 (8-byte steps), caches their addresses and reloads the pose. */
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2) {
    u32 anim;
    u32 entry;

    anim = PS1_P(u32, *(u32 *)(arg0 + 0x90))[arg1]; /* PS1-layout */
    arg2 = arg2 * 8;
    arg0[0xAC] = arg1;
    *(u32 *)(arg0 + 0x94) = anim;
    entry = anim + arg2;
    *(u32 *)(arg0 + 0x98) = entry;
    *(u32 *)(arg0 + 0xA4) = *PS1_P(u32, entry);
    func_80033A28(arg0);
    func_8003346C(arg0);
}

/* The twin of func_800322A8 without the second reload (func_8003346C): selects animation arg1 of the record and its entry arg2 (8-byte steps), caches their addresses and reloads the pose. */
void func_80032304(u8 *arg0, s32 arg1, s32 arg2) {
    u32 anim;
    u32 entry;

    anim = PS1_P(u32, *(u32 *)(arg0 + 0x90))[arg1]; /* PS1-layout */
    arg2 = arg2 * 8;
    arg0[0xAC] = arg1;
    *(u32 *)(arg0 + 0x94) = anim;
    entry = anim + arg2;
    *(u32 *)(arg0 + 0x98) = entry;
    *(u32 *)(arg0 + 0xA4) = *PS1_P(u32, entry);
    func_80033A28(arg0);
}

/* Animation tick of an actor record (PS1-layout; the twin of func_80032488): counts the delay byte +0xA5 down; at 0 reads the control byte (+3) of the entry at +0x98:
 * -1 restarts the delay from the entry's byte +1, another negative value jumps to entry (b & 0x7F) of the animation at +0x94, otherwise the entry 8 bytes on; the
 * entry's first word becomes +0xA4. Then reloads the pose (func_800329D4) and draws it (func_800325D4). Its caller passes a second argument (arg1), which is not read; it is declared so the definition and the caller's prototype are one type.
 * The shape of the locals (`op = n; op = op == 0`, `new_var`, `int entry`, the unused pad) is the permuter's result (a second run found the zero-score form). */
void func_8003234C(u8 *arg0, u8 arg1) {
    s32 entry = *(u32 *)(arg0 + 0x98);
    s8 n;
    s32 idx;
    s32 op;
    u32 next;
    u8 *new_var;
    u8 pad[8];

    n = arg0[0xA5] - 1;
    arg0[0xA5] = n;
    op = n;
    op = op == 0;
    if (op) {
        idx = *(s8 *)PS1_P(u8, entry + 3);
        op = idx;
        new_var = arg0 + 0xA4;
        if (idx < 0) {
            if (idx == -1) {
                arg0[0xA5] = *PS1_P(u8, entry + 1);
            } else {
                entry = *(u32 *)(arg0 + 0x94) + (op & 0x7F) * 8;
                *(u32 *)(arg0 + 0x98) = entry;
                *(u32 *)new_var = *PS1_P(u32, entry);
            }
        } else {
            next = *(u32 *)(arg0 + 0x98);
            *(u32 *)(arg0 + 0x98) = next + 8;
            *(u32 *)(arg0 + 0xA4) = *PS1_P(u32, next + 8);
        }
    }
    func_800329D4(arg0);
    func_800325D4(arg0);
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

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by pc_functest (func_800323FC); the stage-rung RAM compare (M7) is pending. Not
 * matched (best 7 differing lines, the register numbers of the entry pointer, the control byte and its copy are rotated; the permuter ran 30
 * minutes, then 20 more from its best, and found only forms that read an uninitialised variable). The original keeps the control byte in
 * a2 and a copy of it in a1 for the index mask.
 * Steps the animation's hold count (cur.b.hold) down by one and, at zero, moves to the next entry (control byte >= 0), reloads the hold
 * count (-1), or jumps to entry (control & 0x7F) of the animation (other negative values); the new entry's first word becomes the
 * record's +0x100. arg1 is stored in +0x106. Same logic as func_80032488, for the record's second set of animation fields (+0xF8..+0x106). */
void func_800323FC(void *rec, s32 arg1, s32 arg2) {
    ActAnimStep *r = rec;
    AnimEntry *e;
    u32 ent;
    u8 pad[8];

    ent = r->entry; /* the u32 is loaded first, as in the asm; followed (PS1_P) only below */
    r->h106 = arg1;
    r->cur.b.hold--;
    if (r->cur.b.hold == 0) {
        e = PS1_P(AnimEntry, ent); /* only here: the asm reads the entry address only when the hold count reaches 0 */
        arg2 = e->b.b3;
        arg1 = arg2;
        if (arg2 < 0) {
            if (arg2 == -1) {
                r->cur.b.hold = e->b.b1;
            } else {
                r->entry = r->anim + (arg1 & 0x7F) * 8;
                r->cur.w = PS1_P(AnimEntry, r->entry)->w;
            }
        } else {
            r->entry += 8;
            r->cur.w = PS1_P(AnimEntry, r->entry)->w;
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800323FC);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matching stopped at 18 differing lines (the original's frame is 8 bytes larger and the control byte lives in two registers; not
 * understood). */
/* Animation tick: counts the record's delay (byte +0xA5) down; at 0 reads the current entry's control byte (+3): negative with the low 7 bits
 * selecting another entry (jump) or -1 (restart this entry's delay from its byte +1), otherwise the next entry (8 bytes on). Then reloads the pose. */
void func_80032488(void *rec) {
    u8 *arg0 = rec;
    u8 *entry = PS1_P(u8, *(u32 *)(arg0 + 0x98)); /* PS1-layout */
    s32 op;
    u32 next;

    arg0[0xA5] -= 1;
    if (arg0[0xA5] == 0) {
        op = (s8)entry[3];
        if (op < 0) {
            if (op == -1) {
                arg0[0xA5] = entry[1];
            } else {
                next = *(u32 *)(arg0 + 0x94) + (op & 0x7F) * 8;
                *(u32 *)(arg0 + 0x98) = next;
                *(u32 *)(arg0 + 0xA4) = *PS1_P(u32, next);
            }
        } else {
            entry = PS1_P(u8, *(u32 *)(arg0 + 0x98));
            *(u32 *)(arg0 + 0x98) = PS1_A(entry) + 8;
            *(u32 *)(arg0 + 0xA4) = *(u32 *)(entry + 8);
        }
    }
    func_80033A28(arg0);
    func_8003346C(arg0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80032488);
#endif

/* The twin of func_8003234C and func_80032488 that reloads only the pose (func_80033A28): counts the delay byte +0xA5 down; at 0 reads the control byte (+3)
 * of the entry at +0x98: -1 restarts the delay from the entry's byte +1, another negative value jumps to entry (b & 0x7F) of the animation at +0x94, otherwise
 * the entry 8 bytes on; the entry's first word becomes +0xA4. */
void func_80032538(void *rec) {
    u8 *arg0 = rec;
    s32 entry = *(u32 *)(arg0 + 0x98);
    s8 n;
    s32 idx;
    s32 op;
    u32 next;
    u8 *new_var;
    u8 pad[8];

    n = arg0[0xA5] - 1;
    arg0[0xA5] = n;
    op = n;
    op = op == 0;
    if (op) {
        idx = *(s8 *)PS1_P(u8, entry + 3);
        op = idx;
        new_var = arg0 + 0xA4;
        if (idx < 0) {
            if (idx == -1) {
                arg0[0xA5] = *PS1_P(u8, entry + 1);
            } else {
                entry = *(u32 *)(arg0 + 0x94) + (op & 0x7F) * 8;
                *(u32 *)(arg0 + 0x98) = entry;
                *(u32 *)new_var = *PS1_P(u32, entry);
            }
        } else {
            next = *(u32 *)(arg0 + 0x98);
            *(u32 *)(arg0 + 0x98) = next + 8;
            *(u32 *)(arg0 + 0xA4) = *PS1_P(u32, next + 8);
        }
    }
    func_80033A28(arg0);
}

/* The pose code (func_800325D4 and its callees): the matrix being built at scratchpad 0xC0 (a MATRIX, translation at +0x14), the two frames' vectors
 * at 0x120 and 0x1A0, the shift byte at 0x74. */
#define POSE_MAT ((MATRIX *)MEMMAP_PTR(SCRATCHPAD(0xC0)))
#define POSE_VEC(off) ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(off)))
#define POSE_SHIFT (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)))

void func_800333A0(void);
void func_800333B4(MATRIX *m);
void func_8003340C(MATRIX *m);
void func_800331A0(u8 *rec, s32 bone, SVECTOR *rot, SVECTOR *pos);

#ifdef NON_MATCHING
/* FUNCTIONAL: no match found (best: 9 differing lines, two of them the symbol-versus-number form of the bone-table pointer, the rest the order of
 * the scratchpad address loads against the first call's argument setup); equivalence checked against the asm by hand, by make nonmatching-check and
 * by the native test src/pc/functest/func_800325D4.c. */

/* Poses an actor record: the bones' rotations (the two frames func_800329D4 unpacked at scratchpad 0x120 and 0x1A0, picked by the mode at +0x106)
 * and the table of bone vectors go through func_800331A0, bone by bone, with the matrix stack (func_800333B4 pushes the matrix at scratchpad 0xC0,
 * func_8003340C pops it); the record keeps the root matrix (+0x1A8) and the rotated point (-0x96 up) plus the root position (+0x420). */

#define POSE_BONE(off) PS1_P(SVECTOR, bones + (off))

void func_800325D4(void *rec) {
    u8 *r = rec;
    SVECTOR *a;
    SVECTOR rot;
    VECTOR v;
    u32 bones;
    SVECTOR *p0, *p3, *p4;

    func_800333A0();
    POSE_MAT->t[0] = *(s16 *)(r + 0x14) << POSE_SHIFT; /* PS1-layout */
    POSE_MAT->t[1] = *(s16 *)(r + 0x16) << POSE_SHIFT;
    POSE_MAT->t[2] = *(s16 *)(r + 0x18) << POSE_SHIFT;
    rot.vx = 0;
    rot.vz = 0;
    rot.vy = *(u16 *)(r + 0x56) - *(u16 *)(r + 0x116);
    a = POSE_VEC(0x120);
    RotMatrix(&rot, POSE_MAT);
    *(MATRIX *)(r + 0x1A8) = *POSE_MAT;
    bones = *(u32 *)MEMMAP_PTR(POSE_BONES_PTR);
    func_800333B4(POSE_MAT);
    func_800331A0(r, 0, POSE_VEC(0x128), a);
    func_800331A0(r, 8, POSE_VEC(0x168), POSE_BONE(0x40));
    func_800333B4(POSE_MAT);
    func_800331A0(r, 9, POSE_VEC(0x170), POSE_BONE(0x48));
    func_800331A0(r, 10, POSE_VEC(0x178), POSE_BONE(0x50));
    func_800331A0(r, 11, POSE_VEC(0x180), POSE_BONE(0x58));
    func_8003340C(POSE_MAT);
    func_800331A0(r, 12, POSE_VEC(0x188), POSE_BONE(0x60));
    func_800331A0(r, 13, POSE_VEC(0x190), POSE_BONE(0x68));
    func_800331A0(r, 14, POSE_VEC(0x198), POSE_BONE(0x70));
    func_8003340C(POSE_MAT);
    switch (*(u16 *)(r + 0x106)) {
    case 0:
    default:
        p0 = POSE_VEC(0x120);
        p3 = POSE_VEC(0x120);
        p4 = POSE_VEC(0x120);
        break;
    case 1:
        p0 = POSE_VEC(0x1A0);
        p3 = POSE_VEC(0x1A0);
        p4 = POSE_VEC(0x120);
        break;
    case 2:
        p0 = POSE_VEC(0x1A0);
        p3 = POSE_VEC(0x120);
        p4 = POSE_VEC(0x1A0);
        break;
    case 3:
        p0 = POSE_VEC(0x1A0);
        p3 = POSE_VEC(0x1A0);
        p4 = POSE_VEC(0x1A0);
        break;
    }
    func_800331A0(r, 0, (SVECTOR *)((u8 *)p0 + 8), a);
    func_800333B4(POSE_MAT);
    rot = p0[2];
    rot.vy += *(s16 *)(r + 0xB4) * 5;
    func_800331A0(r, 1, &rot, POSE_BONE(8));
    rot.vx = 0;
    rot.vy = -0x96;
    rot.vz = 0;
    ApplyMatrix(POSE_MAT, &rot, &v);
    *(s16 *)(r + 0x420) = POSE_MAT->t[0] + v.vx;
    *(s16 *)(r + 0x422) = POSE_MAT->t[1] + v.vy;
    *(s16 *)(r + 0x424) = POSE_MAT->t[2] + v.vz;
    func_8003340C(POSE_MAT);
    func_800333B4(POSE_MAT);
    func_800331A0(r, 2, (SVECTOR *)((u8 *)p3 + 0x18), POSE_BONE(0x10));
    func_800331A0(r, 3, (SVECTOR *)((u8 *)p3 + 0x20), POSE_BONE(0x18));
    func_800331A0(r, 4, (SVECTOR *)((u8 *)p3 + 0x28), POSE_BONE(0x20));
    func_8003340C(POSE_MAT);
    func_800333B4(POSE_MAT);
    func_800331A0(r, 5, (SVECTOR *)((u8 *)p4 + 0x30), POSE_BONE(0x28));
    func_800331A0(r, 6, (SVECTOR *)((u8 *)p4 + 0x38), POSE_BONE(0x30));
    func_800331A0(r, 7, (SVECTOR *)((u8 *)p4 + 0x40), POSE_BONE(0x38));
    func_8003340C(POSE_MAT);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800325D4);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the original asm by an R3000 interpreter on random records and frames (scratchpad 0x100-0x220, every
 * byte compared), by make nonmatching-check and by the native test src/pc/functest/func_800329D4.c. No match attempted beyond the m2c
 * output: the original is 330 straight-line instructions that unpack in place (docs/hard.md). */
void func_80017684(s32 *src, s32 *dst, s32 count);

/* The packed frame animation `sel` (a byte of the record at `num_off`) shows at the record's frame index byte (the byte at the PS1 address
 * the record holds at `ent_off`): the table is chosen as in func_800320B8 (the number's high nibble, two record flags), the table's word
 * (sel minus the range's first number) is the frame list, the list's word the frame's address. The record is read at raw byte offsets. */
/* PS1-layout */
static s32 *Pose_frame(u8 *r, u32 num_off, u32 ent_off) {
    u8 sel = r[num_off];
    u32 base;
    u32 idx;
    u32 frames;
    u32 f;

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
    frames = *(u32 *)MEMMAP_PTR(base + idx * 4);
    f = *PS1_P(u8, *(u32 *)(r + ent_off));
    return PS1_P(s32, *PS1_P(u32, frames + f * 4));
}

/* The 12-bit little-endian field k of a packed byte stream. */
static u32 Pose_field(const u8 *s, u32 k) {
    u32 bit = k * 12;

    return ((s[bit >> 3] | (s[(bit >> 3) + 1] << 8)) >> (bit & 7)) & 0xFFF;
}

/* Vector i of the table at `out` (three halfwords and a pad halfword, 8 bytes): code 0 stores three fields of the stream, 1 only the first
 * (the other two cleared), 2 the last two (the first cleared). Returns the next field number. */
#define POSE_CODE(i, c) ((u32)(c) << (2 * (i)))
static u32 Pose_vectors(u16 *out, const u8 *s, u32 k, u32 codes, s32 n) {
    s32 i;

    for (i = 0; i < n; i++, out += 4) {
        u32 code = (codes >> (2 * i)) & 3;

        out[0] = (code == 2) ? 0 : Pose_field(s, k++);
        if (code == 1) {
            out[1] = 0;
            out[2] = 0;
        } else {
            out[1] = Pose_field(s, k++);
            out[2] = Pose_field(s, k++);
        }
    }
    return k;
}

/* Unpacks the two animation frames the record selects (the animation numbers at +0xAC and +0x104, the frame indexes at the bytes its +0x98 and
 * +0xFC point to): each frame's packed words are copied to the scratchpad (0x12 words to 0x164, 0xC words to 0x1D0) and unpacked in place, as
 * 12-bit fields, into vectors of three halfwords (8 bytes each) with some of the halfwords cleared: 15 vectors and two halfwords at 0x120
 * from the first frame (the first three, the root's, sign-extended; the halfword at 0x19C gets the next field with its low nibble missing: the
 * original has already overwritten it), 9 vectors at 0x1A0 from the second. The pad halfwords keep what the copies left. The packed words are
 * read here from the frame's own address, not from the scratchpad copy the original unpacks in place: the results are the same. */
void func_800329D4(void *rec) {
    u8 *r = rec;
    s32 *f1 = Pose_frame(r, 0xAC, 0x98);
    s32 *f2 = Pose_frame(r, 0x104, 0xFC);
    u16 *out1 = MEMMAP_PTR(SCRATCHPAD(0x120));
    u16 *out2 = MEMMAP_PTR(SCRATCHPAD(0x1A0));
    u32 k;

    func_80017684(f1, MEMMAP_PTR(SCRATCHPAD(0x164)), 0x12);
    func_80017684(f2, MEMMAP_PTR(SCRATCHPAD(0x1D0)), 0xC);
    k = Pose_vectors(out1, (u8 *)f1, 0,
                     POSE_CODE(4, 1) | POSE_CODE(5, 2) | POSE_CODE(7, 1) | POSE_CODE(8, 2) | POSE_CODE(11, 1) | POSE_CODE(14, 1), 15);
    out1[0x78 / 2] = Pose_field((u8 *)f1, k++);
    out1[0x7A / 2] = Pose_field((u8 *)f1, k++);
    out1[0x7C / 2] = ((u8 *)f1)[0x38] << 4;
    Pose_vectors(out2, (u8 *)f2, 0, POSE_CODE(4, 1) | POSE_CODE(5, 2) | POSE_CODE(7, 1) | POSE_CODE(8, 2), 9);
    out1[0] = (s16)(out1[0] << 4) >> 4;
    out1[1] = (s16)(out1[1] << 4) >> 4;
    out1[2] = (s16)(out1[2] << 4) >> 4;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800329D4);
#endif

extern s32 D_80097CFC; /* a scale (the unit of the pose matrices' 4.12 numbers, in shift-byte steps) */

/* One bone of the pose: its position (arg3, a vector of 16-bit fields, scaled by the shift byte) is moved by the matrix at scratchpad 0xC0 and
 * added to its translation, the matrix is turned by the rotation arg2 (the two matrices multiplied), and the record gets the bone's matrix
 * (+0x1C8, scaled), the point (+0x3A8, eight bytes a bone) from the translation and the record's own position (+0x14..0x18) weighted 7:1. The record is walked by raw byte strides (arg1 * 8, arg1 << 5). */
/* PS1-layout */
void func_800331A0(u8 *arg0, s32 arg1, SVECTOR *arg2, SVECTOR *arg3) {
    VECTOR t;
    VECTOR scale;
    SVECTOR q; /* not used; it takes the 8 bytes of frame the original has between the scale and the point */
    SVECTOR p;
    MATRIX m;
    u8 *o;
    s32 b;

    p.vx = arg3->vx << POSE_SHIFT;
    p.vy = arg3->vy << POSE_SHIFT;
    p.vz = arg3->vz << POSE_SHIFT;
    ApplyMatrix(POSE_MAT, &p, &t);
    RotMatrix(arg2, &m);
    MulMatrix(POSE_MAT, &m);
    o = arg0 + arg1 * 8;
    POSE_MAT->t[0] += t.vx;
    POSE_MAT->t[1] += t.vy;
    POSE_MAT->t[2] += t.vz;
    b = arg1 << 5;
    p.vx = *(s16 *)(arg0 + 0x14) << POSE_SHIFT;
    p.vy = *(s16 *)(arg0 + 0x16) << POSE_SHIFT;
    p.vz = *(s16 *)(arg0 + 0x18) << POSE_SHIFT;
    *(s16 *)(o + 0x3A8) = (POSE_MAT->t[0] + p.vx * 7 + 4) >> 3;
    *(s16 *)(o + 0x3AA) = (POSE_MAT->t[1] + p.vy * 7 + 4) >> 3;
    *(s16 *)(o + 0x3AC) = (POSE_MAT->t[2] + p.vz * 7 + 4) >> 3;
    *(MATRIX *)(arg0 + (b + 0x1C8)) = *POSE_MAT;
    scale.vx = D_80097CFC << POSE_SHIFT;
    scale.vy = scale.vx;
    scale.vz = scale.vx;
    ScaleMatrix((MATRIX *)(arg0 + (b + 0x1C8)), &scale);
}

extern u8 D_800BC728[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u32 D_80098A80; /* the PS1 address of D_800BC728, read by asm in 3 functions: u32, not `u8 *`, so it keeps its 4 bytes on the PC */

void func_800333A0(void) {
    D_80098A80 = PS1_A(D_800BC728);
}

/* The matrix stack: D_80098A80 is the PS1 address of its top, it grows downwards in 0x20-byte matrices. Push stores a matrix, pop restores it. */
void func_800333B4(MATRIX *m) {
    u32 top = D_80098A80;

    D_80098A80 = top - 0x20;
    *PS1_P(MATRIX, top - 0x20) = *m;
}

void func_8003340C(MATRIX *m) {
    *m = *PS1_P(MATRIX, D_80098A80);
    D_80098A80 += 0x20;
}

void func_80033598(u8 *arg0, MATRIX *m);

/* Builds the rotation matrix of the yaw word at +0x56 of the record and hands it on. */
void func_8003346C(u8 *arg0) {
    SVECTOR r;
    MATRIX m;

    r.vx = 0;
    r.vy = *(u16 *)(arg0 + 0x56); /* PS1-layout */
    r.vz = 0;
    RotMatrix(&r, &m);
    func_80033598(arg0, &m);
}

void func_800334C4(u8 *arg0) {
    MATRIX m;

    RotMatrixYXZ((SVECTOR *)(arg0 + 0x54), &m);
    func_80033598(arg0, &m);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033500);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003354C);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
s32 func_8002FE74(u32 arg0);

/* Builds the pose of a jointed record from the root matrix m (the record's byte +1 picks, through func_8002FE74, the joint matrices at +0x1E8, or
 * at +0x240 for class 0x40). The root is copied to +0x160 and its angles (halfwords +0x158..+0x15C, shifted by the scratchpad byte 0x74) turned into
 * the first joint matrix (m times that rotation). The byte +0xF9 is the joint count n; the joint entries are the four-byte records from +0xFC (byte +1 the
 * parent, -1 for none, byte +2 the angle index: 0 copies the first joint's rotation, else the rotation of the scratchpad angle SVECTOR 0x128 + 8 * index
 * is multiplied by the parent's matrix). Flag 0x40 of byte +6 scales every matrix by a per-joint byte triple (a table at +0x388, or +0x540 for class 0x40,
 * times the angle halfwords, scaled), else all by the angle halfwords. The joint positions (halfword triples from +0x180) are the root's
 * (scratchpad vector 0x120 times 8 rotated by the root matrix, plus the halfwords +0x14..+0x18) and, per joint, the parent's plus the offset
 * the parent's matrix gives the SVECTOR at index of the table whose address is the word at +0x9C (the root's when the index is 0). */
#define SHIFT (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)))
void func_80033598(u8 *rec, MATRIX *m) {
    s16 scale[3];
    MATRIX tmp;
    VECTOR vec;
    u32 tab;
    MATRIX *joint;
    MATRIX *dst;
    u8 *scl;
    s32 n;
    u32 i;
    u8 *sp120 = MEMMAP_PTR(SCRATCHPAD(0x120));
    u8 *pp, *ent;
    s32 par, ix;

    joint = (MATRIX *)(rec + (func_8002FE74(rec[1]) == 0x40 ? 0x240 : 0x1E8));
    tab = *(u32 *)(rec + 0x9C);
    *(MATRIX *)(rec + 0x160) = *m;
    scale[0] = *(s16 *)(rec + 0x158) << SHIFT; /* PS1-layout */
    scale[1] = *(s16 *)(rec + 0x15A) << SHIFT;
    scale[2] = *(s16 *)(rec + 0x15C) << SHIFT;
    RotMatrix(MEMMAP_PTR(SCRATCHPAD(0x128)), &tmp);
    MulMatrix0(m, &tmp, joint);
    n = (s8)rec[0xF9];
    for (i = 1; i < (u32)n; i++) {
        dst = joint + i;
        ent = rec + 0xF8 + i * 4;
        par = (s8)ent[1];
        ix = ent[2];
        if (par < 0) {
            continue;
        }
        if (ix != 0) {
            RotMatrix((SVECTOR *)(sp120 + 8 + ix * 8), &tmp);
            MulMatrix0(&joint[par], &tmp, dst);
        } else {
            *(B20 *)dst = *(B20 *)joint;
        }
    }
    if (rec[6] & 0x40) {
        scl = rec + (func_8002FE74(rec[1]) == 0x40 ? 0x540 : 0x388);
        vec.vx = (s32)(*(s16 *)(rec + 0x158) * scl[0] << SHIFT) >> 5;
        vec.vy = (s32)(*(s16 *)(rec + 0x15A) * scl[1] << SHIFT) >> 5;
        vec.vz = (s32)(*(s16 *)(rec + 0x15C) * scl[2] << SHIFT) >> 5;
        ScaleMatrix((MATRIX *)(rec + 0x160), &vec);
        for (i = 0, dst = joint; i < (u32)n; i++, dst++, scl += 4) {
            vec.vx = (s32)(*(s16 *)(rec + 0x158) * scl[4] << SHIFT) >> 5;
            vec.vy = (s32)(*(s16 *)(rec + 0x15A) * scl[5] << SHIFT) >> 5;
            vec.vz = (s32)(*(s16 *)(rec + 0x15C) * scl[6] << SHIFT) >> 5;
            ScaleMatrix(dst, &vec);
        }
    } else {
        vec.vx = scale[0];
        vec.vy = scale[1];
        vec.vz = scale[2];
        ScaleMatrix((MATRIX *)(rec + 0x160), &vec);
        for (i = 0, dst = joint; i < (u32)n; i++, dst++) {
            ScaleMatrix(dst, &vec);
        }
    }
    ((u16 *)sp120)[0] <<= 3;
    ((u16 *)sp120)[2] <<= 3;
    ((u16 *)sp120)[1] <<= 3;
    ApplyMatrix((MATRIX *)(rec + 0x160), (SVECTOR *)sp120, &vec);
    *(s16 *)(rec + 0x180) = vec.vx + (*(s16 *)(rec + 0x14) << SHIFT);
    *(s16 *)(rec + 0x182) = vec.vy + (*(s16 *)(rec + 0x16) << SHIFT);
    *(s16 *)(rec + 0x184) = vec.vz + (*(s16 *)(rec + 0x18) << SHIFT);
    for (i = 1; i < (u32)n; i++) {
        pp = rec + i * 8;
        ent = rec + 0xF8 + i * 4;
        par = (s8)ent[1];
        ix = ent[2];
        if (par < 0) {
            continue;
        }
        if (ix != 0) {
            ApplyMatrix(&joint[par], PS1_P(SVECTOR, tab) + ix, &vec);
            *(u16 *)(pp + 0x180) = *(u16 *)(rec + par * 8 + 0x180) + vec.vx;
            *(u16 *)(pp + 0x182) = *(u16 *)(rec + par * 8 + 0x182) + vec.vy;
            *(u16 *)(pp + 0x184) = *(u16 *)(rec + par * 8 + 0x184) + vec.vz;
        } else {
            *(u16 *)(pp + 0x180) = *(u16 *)(rec + 0x180);
            *(u16 *)(pp + 0x182) = *(u16 *)(rec + 0x182);
            *(u16 *)(pp + 0x184) = *(u16 *)(rec + 0x184);
        }
    }
}
#undef SHIFT
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033598);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_80033A28.c (pc_functest); the title-rung RAM compare (M7) is pending. */
void func_80017684(s32 *src, s32 *dst, s32 count);

/* Unpacks the animation frame the record selects (the table of tables at +0xA0 indexed by its byte +0xAC, then the entry its byte at +0x98's
 * target picks: 0x20 words, copied to scratchpad 0x180) into 25 vectors of three halfwords and a skipped pad halfword at scratchpad 0x120:
 * the frame is a stream of 75 little-endian 12-bit fields; the first vector (the root) is then sign-extended. */
void func_80033A28(u8 *arg0) {
    u32 *tab = PS1_P(u32, *(u32 *)(arg0 + 0xA0)); /* PS1-layout */
    u32 *frames = PS1_P(u32, tab[arg0[0xAC]]);
    u8 *in = MEMMAP_PTR(SCRATCHPAD(0x180));
    u16 *out = MEMMAP_PTR(SCRATCHPAD(0x120));
    s32 k;

    func_80017684(PS1_P(s32, frames[*PS1_P(u8, *(u32 *)(arg0 + 0x98))]), (s32 *)in, 0x20);
    for (k = 0; k < 75; k++) {
        u32 bit = k * 12;
        u32 v = (in[bit >> 3] | (in[(bit >> 3) + 1] << 8)) >> (bit & 7);

        out[(k / 3) * 4 + k % 3] = v & 0xFFF;
    }
    out[0] = (s16)(out[0] << 4) >> 4;
    out[1] = (s16)(out[1] << 4) >> 4;
    out[2] = (s16)(out[2] << 4) >> 4;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033A28);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033D80);

extern s32 D_80098560, D_80098564, D_80098568;
extern s32 D_800988E0[], D_80098798[]; /* [] for the NON_MATCHING link (outside the gp window) */
extern u8 D_8009A306[], D_8009A31A[], D_8009A32E[], D_8009A342[]; /* the first bytes of four 0x14-byte entries */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matches byte for byte with the []-declared externs; kept FUNCTIONAL (unsized externs for scalars). */
void func_80033EBC(void) {
    D_800988E0[0] = 0;
    D_80098798[0] = 0xFF;
    D_8009A306[0] = 0;
    D_8009A31A[0] = 0;
    D_8009A32E[0] = 0;
    D_8009A342[0] = 0;
    D_80098560 = 0;
    D_80098564 = 0;
    D_80098568 = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033EBC);
#endif

#ifdef NON_MATCHING
/* The original's scratch globals (main's bss): the matrix D_8009857C, the vectors D_800985FC and D_80098604 (halfwords), D_8009860C, D_8009861C, D_8009863C and
 * D_8009864C (words), laid out as the asm uses them. The matching form (single-member structs, one gp-relative symbol per member: the code is the original's except
 * the registers, 40 lines of register numbering, permuter best 180) is in docs/hard.md. */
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033F04);
#endif

/* A record of the near-object table (PS1-layout, 12 bytes): the position, the flags (class in bits 13..15; bits 10..9 join it with the next
 * record) and the link word (object id in the top byte, the object's address, KUSEG-masked, in the low 23 bits). */
typedef struct {
    s16 x, y, z;
    u16 flags;
    u32 link;
} NearRec;
PS1_LAYOUT(NearRec, 12);
extern NearRec D_800A2F48[]; /* the table func_8003450C pairs up (D_800A2F4E is its first flags halfword) */
extern u32 D_800A32E0[];     /* per record: the word the caller passes as its seventh argument */
extern u32 D_800BE478[];     /* 24 stored addresses of objects (C1) */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the pc_functest test of this function (model and literal rows over one memory image); the
 * title-rung RAM compare (M7) is pending. Match attempt (30 minutes of permuter included): see docs/hard.md. */
/* Appends a record to the near-object table D_800A2F48 (the count D_800988E0, at most 0x40; returns 0 and changes nothing at 0x40): the 8 bytes at
 * `a` (loaded as two words before any store), the flags halfword (b >> 2) | c | d, the link word (e << 24) | (the PS1 address f & 0x7FFFFF) | h and
 * the word g in D_800A32E0[n]. The word at f + 4, read after those stores, is ANDed with the mask D_80098798, loses its low byte when bit 7 is set,
 * and is stored with i ORed in (after the count's increment); then for each of the 24 top bits that are set (bit 31 - k) the 8 bytes at `a`, read again,
 * are stored at the object D_800BE478[k] + 0xBC. Returns 1. The loads and stores keep the asm's order (the record's +4 word, the source and the object
 * pointers may lie on the stores before them). */
s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    u32 n = D_800988E0[0];
    NearRec *r;
    u32 w[2];
    u32 bits;
    u32 k;

    if (n >= 0x40) {
        return 0;
    }
    r = &D_800A2F48[n];
    memcpy(&w[0], a, 4);
    memcpy(&w[1], a + 4, 4);
    PS1_ORDER();
    memcpy(r, &w[0], 4);
    memcpy((u8 *)r + 4, &w[1], 4);
    r->flags = ((u32)b >> 2) | c | d;
    r->link = ((u32)e << 24) | (PS1_A(f) & 0x7FFFFF) | h;
    D_800A32E0[n] = g;
    PS1_ORDER();
    bits = *(u32 *)(f + 4) & D_80098798[0];
    D_800988E0[0] = D_800988E0[0] + 1;
    PS1_ORDER();
    if (bits & 0x80) {
        bits &= ~0xFFu;
    }
    *(u32 *)(f + 4) = bits | i;
    PS1_ORDER();
    if (bits == 0) {
        return 1;
    }
    for (k = 0; k < 0x18; k++, bits <<= 1) {
        if (bits > 0x7FFFFFFF) {
            u8 *obj = PS1_P(u8, D_800BE478[k]);

            memcpy(&w[0], a, 4);
            memcpy(&w[1], a + 4, 4);
            PS1_ORDER();
            memcpy(obj + 0xBC, &w[0], 4);
            memcpy(obj + 0xC0, &w[1], 4);
            PS1_ORDER();
        }
    }
    return 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800341BC);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the pc_functest test of this function (model and literal rows over one memory image); no match at -G32
 * (docs/hard.md: at -G0 the same C is 14 differing lines, register allocation only). */
/* The two-record variant of func_800341BC: appends two records to the near-object table D_800A2F48 (the count D_800988E0; returns 0 and changes nothing
 * from 0x3F on): the 8 bytes at `a` and then at `a2` (each loaded as two words after the stores before it), the flags halfwords (b >> 2) | c | d and
 * (b2 >> 2) | c | d, the one link word (e << 24) | (the PS1 address f & 0x7FFFFF) | h, and g in D_800A32E0[n] and [n + 1]. The word at f + 4, read after
 * those stores, is ANDed with the mask D_80098798 and stored with i ORed in (after the count's increment by 2); then for each of the 24 top bits that
 * are set (bit 31 - k) the midpoint of the three halfwords at a and a2 (each sum >> 1, arithmetic; read again every time) is stored as the first 6 of
 * 8 bytes at the object D_800BE478[k] + 0xBC. The asm copies the 8 bytes of a stack slot whose fourth halfword it never writes (what the callee before
 * left there): here 0. Returns 1. The loads and stores keep the asm's order (the record's +4 word, the sources and the object pointers may lie on
 * the stores before them). */
s32 func_8003430C(u8 *a, s32 b, u8 *a2, s32 b2, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    u32 n = D_800988E0[0];
    NearRec *r;
    u32 link;
    u32 bits;
    u32 k;
    u32 w[2];
    s16 m[4];

    if (n >= 0x3F) {
        return 0;
    }
    r = &D_800A2F48[n];
    memcpy(&w[0], a, 4);
    memcpy(&w[1], a + 4, 4);
    PS1_ORDER();
    memcpy(r, &w[0], 4);
    memcpy((u8 *)r + 4, &w[1], 4);
    link = ((u32)e << 24) | (PS1_A(f) & 0x7FFFFF) | h;
    r->flags = ((u32)b >> 2) | c | d;
    r->link = link;
    D_800A32E0[n] = g;
    PS1_ORDER();
    n++;
    r = &D_800A2F48[n];
    memcpy(&w[0], a2, 4);
    memcpy(&w[1], a2 + 4, 4);
    PS1_ORDER();
    memcpy(r, &w[0], 4);
    memcpy((u8 *)r + 4, &w[1], 4);
    r->flags = ((u32)b2 >> 2) | c | d;
    r->link = link;
    D_800A32E0[n] = g;
    PS1_ORDER();
    bits = *(u32 *)(f + 4) & D_80098798[0];
    D_800988E0[0] = D_800988E0[0] + 2;
    PS1_ORDER();
    *(u32 *)(f + 4) = bits | i;
    PS1_ORDER();
    if (bits == 0) {
        return 1;
    }
    m[3] = 0;
    for (k = 0; k < 0x18; k++, bits <<= 1) {
        if (bits > 0x7FFFFFFF) {
            u8 *obj = PS1_P(u8, D_800BE478[k]);

            m[0] = (*(s16 *)a + *(s16 *)a2) >> 1;
            m[1] = (*(s16 *)(a + 2) + *(s16 *)(a2 + 2)) >> 1;
            m[2] = (*(s16 *)(a + 4) + *(s16 *)(a2 + 4)) >> 1;
            memcpy(obj + 0xBC, m, 8);
            PS1_ORDER();
        }
    }
    return 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003430C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern s32 D_80097D08;
extern u8 D_800A2F4E[], D_80097D00[]; /* D_800A2F4E: the 12-byte records of the pairing below (PS1-layout) */
extern s32 D_800D9BE4[], D_800D9BF4[], D_800D9BF8[];
void func_80034EB8(void);
u32 func_800358F0(u8 *arg0); /* the PS1 address of an object, 0 for none */
void func_800346AC(u32 *pi, u32 *pj, s16 *keep); /* keep: the 4 halfwords of func_800346AC's stack slots +8..+0xE, see there */

/* Runs func_80034EB8 and func_800358F0 (its result goes to D_80097D08), then, when D_800988E0 (the record count, cleared here) is 2 or more,
 * pairs every record i with every later j: when the table D_80097D00 lets the class (halfword +0 >> 13) of i, shifted by the class of j,
 * set bit 7 and the high bytes of the words at +2 differ, calls func_800346AC with the two indices (it may move them). The frame counts
 * of the two passes (VSync(1) differences) go to D_800D9BF4 and D_800D9BF8. The loop calls func_800346AC at one stack depth with no other call in between, so
 * the asm's call leaves its A1 slots (+8..+0xE of its frame, written only when the first record is merged) for the next call: keep carries them through the
 * loop; at the start of a pass they hold whatever the earlier callees at that depth (VSync, func_80034EB8, func_800358F0) left, taken as 0 here. */
void func_8003450C(void) {
    u32 i, j;
    u32 n;
    s16 keep[4];

    D_800D9BE4[0] = VSync(1);
    func_80034EB8();
    D_80097D08 = func_800358F0(D_800B51B0);
    n = D_800988E0[0];
    D_800988E0[0] = 0;
    if (n < 2) {
        return;
    }
    D_800D9BF4[0] = (VSync(1) - D_800D9BE4[0]) & 0xFFFF;
    keep[0] = keep[1] = keep[2] = keep[3] = 0;
    for (i = 0; i < n - 1; i++) {
        for (j = i + 1; j < n; j++) {
            u32 ci = *(u16 *)(D_800A2F4E + i * 12) >> 13; /* PS1-layout */
            u32 cj = *(u16 *)(D_800A2F4E + j * 12) >> 13;

            if (((D_80097D00[ci] << cj) & 0x80) != 0
                && (*(u32 *)(D_800A2F4E + 2 + i * 12) >> 24) != (*(u32 *)(D_800A2F4E + 2 + j * 12) >> 24)) {
                func_800346AC(&i, &j, keep);
            }
        }
    }
    D_800D9BF8[0] = (VSync(1) - D_800D9BE4[0]) & 0xFFFF;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003450C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the pc_functest test of this function (model and literal rows over one memory image); no match was
 * found (docs/hard.md). The two records i = *pi and j = *pj of D_800A2F48 (the second record of a pair is the next one when the flag halfword's bits 10..9
 * are set) are two spheres whose radius is the flag halfword's low 9 bits times 4. When the boxes of the first points do not overlap by the three unsigned
 * compares, each merged record's index is advanced and the function returns. Otherwise the segments (the record and, when merged, the next one) are walked in
 * eighths: t1 (steps of 8 >> bitsA, or 9 for no merge) along the first, t3 (steps of 8 >> bitsB) along the second, the interpolated centres' distance
 * (each component / 8, truncating) against the interpolated radius (/ 8); the first sample with radius^2 >= distance^2 (32-bit wrapping sums, signed compare)
 * ORs the other record's top byte into the word at the object address of the record (low 23 bits of its link word), adds the other's low halfword unless
 * bit (7 - class of the other) of the third byte of the own object's G word is set, and, when the link has bit 0x800000, stores at +8, +0xA, +0xC the second
 * record's centre difference (merged) or the interpolated centre (halfwords) and at +0xE 0 / 1; then the same for the first record. The interpolated centre of
 * the second half uses the weights (t4, t3) of the SECOND record's walk for the first record's two points too, as the asm does. The first record's second point
 * (A1) lives in stack slots +8..+0xE that the asm writes only when that record is merged and never clears: when it is not merged the slots keep what the
 * previous call at the same stack depth left (func_8003450C's loop makes no other call between two calls), and that is read in the centre when the second
 * record is merged and t3 is not 0. `keep` stands for those slots (x, y, z, w; owned by the caller for the length of one pass of its loop): loaded into A1 at
 * entry, written where the asm writes the slots (the merged branch, not on the separated return and not by a miss), so a call without a merge sees the last
 * merged one's endpoint. Its value at the first call of a pass is stack residue of the earlier callees (not reproducible: it depends on the stack use of
 * VSync, func_80034EB8, func_800358F0): the caller passes 0. The second record's slots (+0x18..) are never read with a nonzero weight when it is not merged. */
typedef struct {
    s16 x, y, z, w;
} NearPt;

void func_800346AC(u32 *pi, u32 *pj, s16 *keep) {
    NearPt a0, a1, b0, b1;
    u32 fa, fb, ma, mb, lim, link, gi, gj, word, cls;
    s32 sa, sb, reach, stepA, stepB, t1, t3, t4, t5, dx, dy, dz, r;
    u8 *obj;

    a1.x = keep[0];
    a1.y = keep[1];
    a1.z = keep[2];
    a1.w = keep[3];
    b1.x = b1.y = b1.z = b1.w = 0;
    a0 = *(NearPt *)&D_800A2F48[*pi];
    b0 = *(NearPt *)&D_800A2F48[*pj];
    fa = (u16)a0.w;
    fb = (u16)b0.w;
    sa = fa & 0x1FF;
    sb = fb & 0x1FF;
    reach = (sa + sb) * 4;
    lim = (u32)reach * 2;
    ma = (fa & 0x600) >> 9;
    mb = (fb & 0x600) >> 9;
    a0.w = sa * 4;
    b0.w = sb * 4;
    if (lim < (u32)(a0.x - b0.x + reach) || lim < (u32)(a0.y - b0.y + reach) || lim < (u32)(a0.z - b0.z + reach)) {
        if (ma != 0) {
            *pi += 1;
        }
        if (mb != 0) {
            *pj += 1;
        }
        return;
    }
    stepA = 9;
    if (ma != 0) {
        a1.x = D_800A2F48[*pi + 1].x;
        a1.y = D_800A2F48[*pi + 1].y;
        a1.z = D_800A2F48[*pi + 1].z;
        a1.w = (D_800A2F48[*pi + 1].flags & 0x1FF) * 4;
        keep[0] = a1.x;
        keep[1] = a1.y;
        keep[2] = a1.z;
        keep[3] = a1.w;
        stepA = 8 >> ma;
        *pi += 1;
    }
    stepB = 9;
    if (mb != 0) {
        b1.x = D_800A2F48[*pj + 1].x;
        b1.y = D_800A2F48[*pj + 1].y;
        b1.z = D_800A2F48[*pj + 1].z;
        b1.w = (D_800A2F48[*pj + 1].flags & 0x1FF) * 4;
        stepB = 8 >> mb;
        *pj += 1;
    }
    for (t1 = 0; t1 < 9; t1 += stepA) {
        t5 = 8 - t1;
        t4 = 8;
        for (t3 = 0; t3 < 9; t3 += stepB, t4 -= stepB) {
            dx = (a0.x * t5 + a1.x * t1 - (b0.x * t4 + b1.x * t3)) / 8;
            dy = (a0.y * t5 + a1.y * t1 - (b0.y * t4 + b1.y * t3)) / 8;
            dz = (a0.z * t5 + a1.z * t1 - (b0.z * t4 + b1.z * t3)) / 8;
            r = (a0.w * t5 + a1.w * t1 + b0.w * t4 + b1.w * t3) / 8;
            if ((s32)((u32)r * (u32)r) < (s32)((u32)dx * (u32)dx + (u32)dy * (u32)dy + (u32)dz * (u32)dz)) {
                continue;
            }
            link = D_800A2F48[*pi].link;
            gj = D_800A32E0[*pj];
            gi = D_800A32E0[*pi];
            obj = PS1_P(u8, (link & 0x7FFFFF) + PS1_KSEG0_BASE);
            memcpy(&word, obj, 4);
            word |= (gj >> 24) << 24;
            cls = D_800A2F48[*pj].flags >> 13;
            if ((s32)((gi & 0xFF0000) << (cls + 8)) >= 0) {
                word += gj & 0xFFFF;
            }
            PS1_ORDER();
            memcpy(obj, &word, 4);
            PS1_ORDER();
            if ((link & 0x800000) != 0) {
                s16 h[4];

                if (mb != 0) {
                    h[0] = b0.x - b1.x;
                    h[1] = b0.y - b1.y;
                    h[2] = b0.z - b1.z;
                    h[3] = 0;
                } else {
                    h[0] = (b0.x * t4 + b1.x * t3) / 8;
                    h[1] = (b0.y * t4 + b1.y * t3) / 8;
                    h[2] = (b0.z * t4 + b1.z * t3) / 8;
                    h[3] = 1;
                }
                memcpy(obj + 8, h, 8);
            }
            PS1_ORDER();
            link = D_800A2F48[*pj].link;
            gi = D_800A32E0[*pi];
            gj = D_800A32E0[*pj];
            obj = PS1_P(u8, (link & 0x7FFFFF) + PS1_KSEG0_BASE);
            memcpy(&word, obj, 4);
            word |= (gi >> 24) << 24;
            cls = D_800A2F48[*pi].flags >> 13;
            if ((s32)((gj & 0xFF0000) << (cls + 8)) >= 0) {
                word += gi & 0xFFFF;
            }
            PS1_ORDER();
            memcpy(obj, &word, 4);
            PS1_ORDER();
            if ((link & 0x800000) != 0) {
                s16 h[4];

                if (ma != 0) {
                    h[0] = a0.x - a1.x;
                    h[1] = a0.y - a1.y;
                    h[2] = a0.z - a1.z;
                    h[3] = 0;
                } else {
                    h[0] = (a0.x * t4 + a1.x * t3) / 8;
                    h[1] = (a0.y * t4 + a1.y * t3) / 8;
                    h[2] = (a0.z * t4 + a1.z * t3) / 8;
                    h[3] = 1;
                }
                memcpy(obj + 8, h, 8);
            }
            return;
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800346AC);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. A
 * handwritten asm function (GTE), no C form was tried to match. */
extern s16 D_8008994C[];     /* per mode (6 halfwords): depth limit, then x min / max and y min / max of the window */
extern s8 D_800B5320[], D_800B56E8[]; /* [] for the NON_MATCHING link (outside the gp window) */
extern u8 D_80097D02, D_80097D03;
void func_80035508(void);

#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
#define ABS(x) ((x) < 0 ? -(x) : (x))

/* For the player record (D_800B51B0; the loop's own test stops it after one record, as the original's does) it projects the record's position
 * (+0x14) and, over the D_800988E0 near records (joined pairs, bits 10..9 of the flag halfword, are replaced by their midpoint), keeps the two
 * records whose projection lies closest to the screen's centre column (0xA0): the first with the depth under 0x500 inside the small window
 * (x 0x83..0xBD, y 1..0xEF), the second inside the window D_8008994C for the mode (D_800B56E8 while D_800B5320 is 8) -- both deeper than the
 * player plus 0x32 and not skipped by their link record's bit 7, and the class bit from D_80097D02 / D_80097D03. Then func_80035724 is told
 * about each choice (or none) under the record's flag bits 5 and 4. The call gets the last tested point, not the kept one (as in the original). */
void func_80034EB8(void) {
    u8 *rec = D_800B51B0;
    u8 *fl = D_800B51B0 + 0x174;
    u32 n;
    s32 mode = 0;
    s32 zbase, zcur, bestA, bestB, a3, s2;
    u32 j, cls;
    u32 sxy;
    SVECTOR cur, keepA, keepB;

    func_80035508();
    n = D_800988E0[0]; /* after the call, as the asm: it zeroes the two words at +0xBC / +0xC0 of the marked objects (the counter can be one) */
    if (D_800B5320[0] == 8) {
        mode = D_800B56E8[0];
    }
    do {
        if (rec[0] & 1) {
            u32 *m = SPAD(0x08);

            bestA = 0x7FFFFFFF;
            bestB = 0x7FFFFFFF;
            s2 = -1;
            a3 = -1;
            gte_ctc2(0, m[0]);
            gte_ctc2(1, m[1]);
            gte_ctc2(2, m[2]);
            gte_ctc2(3, m[3]);
            gte_ctc2(4, m[4]);
            gte_ctc2(5, m[5]);
            gte_ctc2(6, m[6]);
            gte_ctc2(7, m[7]);
            if (fl != D_800B51B0 + 0x174) {
                cls = D_80097D03;
            } else {
                cls = D_80097D02;
            }
            gte_lwc2(0, rec, 0x14);
            gte_lwc2(1, rec, 0x18);
            gte_ld_wait();
            gte_rtps();
            zbase = ((s32)gte_mfc2(19) >> 2) + 0x32;
            j = 0;
            if (n != 0) {
                do {
                    if (((cls << (D_800A2F48[j].flags >> 13)) & 0x80) != 0) { /* the flag halfword is unsigned */
                        if ((D_800A2F48[j].flags & 0x600) != 0) {
                            cur.vx = (D_800A2F48[j].x + D_800A2F48[j + 1].x) >> 1;
                            cur.vy = (D_800A2F48[j].y + D_800A2F48[j + 1].y) >> 1;
                            cur.vz = (D_800A2F48[j].z + D_800A2F48[j + 1].z) >> 1;
                            j++;
                        } else {
                            cur = *(SVECTOR *)&D_800A2F48[j];
                        }
                        if ((*(u32 *)(PS1_P(u8, (D_800A2F48[j].link & 0x7FFFFF) + PS1_KSEG0_BASE) + 4) & 0x80) == 0) {
                            gte_lwc2(0, &cur, 0);
                            gte_lwc2(1, &cur, 4);
                            gte_ld_wait();
                            gte_rtps();
                            zcur = (s32)gte_mfc2(19) >> 2;
                            gte_swc2(14, &sxy, 0);
                            if (zbase < zcur) {
                                s32 sx = (s16)sxy, sy = (s16)(sxy >> 16);

                                if (zcur < 0x500) {
                                    if ((u16)(sx - 0x83) < 0x3B && (u16)(sy - 1) < 0xEF) {
                                        if (ABS(0xA0 - sx) < ABS(0xA0 - bestA)) {
                                            a3 = j;
                                            bestA = sx;
                                            keepA = cur;
                                        }
                                    }
                                }
                                if (zcur < D_8008994C[mode * 6] && D_8008994C[mode * 6 + 1] < sx && sx < D_8008994C[mode * 6 + 2]
                                    && D_8008994C[mode * 6 + 3] < sy && sy < D_8008994C[mode * 6 + 4]) {
                                    if (ABS(0xA0 - sx) < ABS(0xA0 - bestB)) {
                                        s2 = j;
                                        bestB = sx;
                                        keepB = cur;
                                    }
                                }
                            }
                        }
                    }
                    j++;
                } while (j < n);
            }
            if (a3 >= 0) {
                if (fl[0] & 0x20) {
                    func_80035724(&cur, 1, rec, a3, 0);
                }
            } else if (fl[0] & 0x20) {
                func_80035724(&cur, 0, rec, -1, 0);
            }
            if (s2 >= 0) {
                if (fl[0] & 0x10) {
                    func_80035724(&cur, 1, rec, s2, 1);
                }
            } else if (fl[0] & 0x10) {
                func_80035724(&cur, 0, rec, -1, 1);
            }
        }
        rec += 0x5F4;
        fl += 0x5F4;
    } while (fl == D_800B51B0 + 0x174);
}

#undef SPAD
#undef ABS
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80034EB8);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003545C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800354E0);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. A
 * handwritten asm function (GTE), no C form was tried to match. */
/* Loads the GTE rotation matrix and control registers 0-7 from the eight scratchpad words at 0x08..0x24, then for each of the
 * 24 objects whose bit (31 - n of D_80098798, low byte ignored) is set transforms the vertex at object+0xBC with RTPS and clears the
 * two words at +0xBC and +0xC0. The original also leaves SZ3 / 4 and SXY2 in two dead stack slots; not kept. */
void func_80035508(void) {
    u32 *sp = MEMMAP_PTR(SCRATCHPAD(8));
    u32 bits;
    s32 i;

    gte_ctc2(0, sp[0]);
    gte_ctc2(1, sp[1]);
    gte_ctc2(2, sp[2]);
    gte_ctc2(3, sp[3]);
    gte_ctc2(4, sp[4]);
    gte_ctc2(5, sp[5]);
    gte_ctc2(6, sp[6]);
    gte_ctc2(7, sp[7]);
    bits = D_80098798[0] & ~0xFFu;
    if (bits == 0) {
        return;
    }
    for (i = 0; i < 0x18; i++, bits <<= 1) {
        if (bits > 0x7FFFFFFF) {
            u8 *obj = PS1_P(u8, D_800BE478[i]);

            gte_lwc2(0, obj, 0xBC);
            gte_lwc2(1, obj, 0xC0);
            gte_ld_wait();
            gte_rtps();
            *(s32 *)(obj + 0xBC) = 0; /* PS1-layout */
            *(s32 *)(obj + 0xC0) = 0;
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80035508);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800355F0);

#ifdef NON_MATCHING
/* FUNCTIONAL: the best straight form compiles to 432 bytes against the original's 452 with 15 differing lines (`diff.py --nonmatching`): gcc cross-jumps the common tail of the two
 * `side` arms (the lhu/sh copies of the position and the hit-slot address), the original keeps both arms whole and shares only the hit-slot test; a 32 minute permuter run found
 * nothing nearer. Test `src/pc/functest/func_80035724.c`.
 *
 * Starts the effect record of one hit of the actor `rec` (the caller func_80035508 passes the two sides, 0 and 1, of the hit found for `index`, -1 for none): the record comes from
 * func_80031598 (0 when the pool is full: nothing is done). Its byte +3 is cleared; for `index` >= 0 the animation lookup func_8003545C(fx, row address) gives the signed byte +0xD,
 * and +3 becomes 0x80 when that is not negative. Byte +0 is 1. By the side (the signed index idx is the byte +0x170 of the actor for side 1, +0x171 for side 0): byte +2 is the byte
 * D_80089A8B[idx * 12], the three halfwords +0x14/+0x16/+0x18 the actor's position halfwords (+0x3C8.. for side 1, +0x3E0.. for side 0) and the hit counter, the halfword at
 * actor + idx * 8 + 0x4FA, goes down by one unless it is 0x7FFF or idx is 4, 7, 0xC or 0xD. Last the side into the halfword +0x1A, the actor's byte +1 into +0xC, the three position
 * halfwords as the high halves of the words +0x1C/+0x20/+0x24 and the actor's halfword +0x56 into +0x64. The records are reached by byte offsets (PS1-layout). */
extern u32 D_800A2F50[]; /* 12-byte rows: the first word's low 23 bits are an address argument of func_8003545C */
extern u8 D_80089A8B[]; /* the 12-byte rows of D_80089A84, byte +7 */

void func_80035724(SVECTOR *vec, s32 found, u8 *rec, s32 index, s32 side) {
    u8 *fx = func_80031598();
    s32 idx;
    s32 hp;
    s8 r;
    u8 *slot;
    s32 sp10[4]; /* unused: the original's frame has these 16 bytes */

    if (fx != NULL) {
        fx[3] = 0;
        if (index >= 0) {
            r = func_8003545C(fx, D_800A2F50[index * 3] & 0x7FFFFF);
            fx[0xD] = r;
            if (r >= 0) {
                fx[3] = 0x80;
            }
        }
        fx[0] = 1;
        if (side != 0) {
            idx = *(s8 *)(rec + 0x170);
            fx[2] = D_80089A8B[idx * 12];
            *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3C8);
            *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
            *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
            slot = rec + idx * 8;
        } else {
            idx = *(s8 *)(rec + 0x171);
            fx[2] = D_80089A8B[idx * 12];
            *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3E0);
            *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
            *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
            slot = rec + idx * 8;
        }
        hp = *(s16 *)(slot + 0x4FA);
        if (hp != 0x7FFF && idx != 4 && idx != 7 && (u32)(idx - 0xC) >= 2) {
            *(s16 *)(slot + 0x4FA) = hp - 1;
        }
        *(s16 *)(fx + 0x1A) = side;
        fx[0xC] = rec[1];
        *(s32 *)(fx + 0x1C) = (s32)((u32)*(s16 *)(fx + 0x14) << 16);
        *(s32 *)(fx + 0x20) = (s32)((u32)*(s16 *)(fx + 0x16) << 16);
        *(s32 *)(fx + 0x24) = (s32)((u32)*(s16 *)(fx + 0x18) << 16);
        *(u16 *)(fx + 0x64) = *(u16 *)(rec + 0x56);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80035724);
#endif

void func_800358E8(void) {
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern s32 D_800988E0[], D_80098564, D_80098568;
extern u8 D_80097D00[], D_8009A300[];
s32 func_80036D40(u8 *blk);
void func_80036C50(u32 id, u32 addr);
u8 *func_80036294(u8 id); /* the object of a near-object id (host pointer on the PC), 0 for none */

/* Picks the record of the near-object table closest to the actor's position (the SVECTOR at pl +0x14): first runs func_80036D40 on the four
 * 0x14-byte blocks at D_8009A300, then walks the D_800988E0 records whose class passes the mask (bit 7 of D_80097D00[2 + (pl[1] != 0)] shifted by
 * the class) and whose object (the word at +4 of its address, bit 7 clear) and id (< 0x80) are usable. A record whose flags have bits 9 or 10
 * takes its position as the mean of itself and the next record and consumes the next one. Only records within 2000 on every axis and 4,000,000
 * in squared distance count; one whose object word has none of the bits of (pl[1] + 1) set goes to func_80036C50 at once, the others compete
 * for the nearest. Counts down D_80098568; the nearest record (id < 0x80) is then handed to func_80036294 when the countdown is zero (restarting
 * it at 0x18 when the id differs from D_80098564) or when it is the same id as D_80098564. Returns the address of func_80036294's object for that id (the original passes it on in v0), else 0. */
u32 func_800358F0(u8 *pl) {
    u32 i, n;
    s32 best;
    u32 bestd;
    u32 mask;
    u32 s5;
    SVECTOR pos, loc;
    u8 *p;
    s32 k, id;
    u32 link, a3, d2;
    s32 dx, dy, dz;

    p = D_8009A300;
    for (k = 0; k < 4; k++, p += 0x14) {
        func_80036D40(p);
    }
    bestd = 0x3D0900;
    s5 = pl[1];
    n = D_800988E0[0];
    best = -1;
    mask = s5 != 0 ? D_80097D00[3] : D_80097D00[2];
    pos = *(SVECTOR *)(pl + 0x14); /* PS1-layout */
    for (i = 0; i < n; i++) {
        if (((mask << (D_800A2F48[i].flags >> 13)) & 0x80) == 0) {
            continue;
        }
        link = D_800A2F48[i].link;
        a3 = *(u32 *)(PS1_P(u8, (link & 0x7FFFFF) + PS1_KSEG0_BASE) + 4);
        id = link >> 24;
        if ((a3 & 0x80) != 0 || id >= 0x80) {
            continue;
        }
        if ((D_800A2F48[i].flags & 0x600) != 0) {
            loc.vx = (D_800A2F48[i].x + D_800A2F48[i + 1].x) >> 1;
            loc.vy = (D_800A2F48[i].y + D_800A2F48[i + 1].y) >> 1;
            loc.vz = (D_800A2F48[i].z + D_800A2F48[i + 1].z) >> 1;
            i++;
        } else {
            loc = *(SVECTOR *)&D_800A2F48[i];
        }
        dx = pos.vx - loc.vx;
        dy = pos.vy - loc.vy;
        dz = pos.vz - loc.vz;
        if ((u32)(dx + 0x7D0) > 0xFA0 || (u32)(dy + 0x7D0) > 0xFA0 || (u32)(dz + 0x7D0) > 0xFA0) {
            continue;
        }
        d2 = dx * dx + dy * dy + dz * dz;
        if (d2 > 0x3D0900) {
            continue;
        }
        if ((a3 & (s5 + 1)) == 0) {
            func_80036C50(D_800A2F48[i].link >> 24, D_800A2F48[i].link & 0x7FFFFF);
            continue;
        }
        if (d2 < bestd) {
            best = i;
            bestd = d2;
        }
    }
    if (D_80098568 != 0) {
        D_80098568--;
    }
    if (best < 0) {
        return 0;
    }
    id = D_800A2F48[best].link >> 24;
    if (id >= 0x80) {
        return 0;
    }
    if (D_80098568 == 0) {
        if (id != D_80098564) {
            D_80098568 = 0x18;
            D_80098564 = id;
        }
    } else if (id != D_80098564) {
        return 0;
    }
    p = func_80036294(id);
    return p != 0 ? PS1_A(p) : 0; /* the original's a0 is the id here, so it is passed on */
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800358F0);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80035C90);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u8 D_8009F108[], D_800C3580[], D_8009CF88[]; /* pools of 16 records of 0x3C0, 4 of 0x5A4 and 32 of 0x10C; Player_work (PS1-layout) */

/* The squared distance (in half units) from the point (px, pz) to each live record of one pool, stored at +0x80 + 4 * player: -1 past
 * 0x10000000, else shifted left by 2. */
static void Near_pool(u8 *rec, s32 count, s32 stride, s32 px, s32 pz, s32 slot) {
    s32 i;

    for (i = 0; i < count; i++, rec += stride) {
        u32 d;
        s32 dx, dz;

        if ((rec[0] | 1) == 0) { /* always false: the original ors the flag byte with 1 */
            continue;
        }
        dx = (*(s16 *)(rec + 0x14) - px) >> 1; /* PS1-layout */
        dz = (*(s16 *)(rec + 0x18) - pz) >> 1;
        d = dx * dx + dz * dz;
        if (d > 0x10000000) {
            *(s32 *)(rec + 0x80 + slot) = -1;
        } else {
            *(s32 *)(rec + 0x80 + slot) = d << 2;
        }
    }
}

/* For both players, the distance of every record of the three pools to the player's position (the halfwords at +0x14 and +0x18 of its
 * record in Player_work, 0x5F4 apart): see Near_pool. */
void func_8003606C(void) {
    s32 p;

    for (p = 0; p < 2; p++) {
        u8 *pl = D_800B51B0 + p * 0x5F4;
        s32 px = *(s16 *)(pl + 0x14);
        s32 pz = *(s16 *)(pl + 0x18);

        Near_pool(D_8009F108, 16, 0x3C0, px, pz, p * 4);
        Near_pool(D_800C3580, 4, 0x5A4, px, pz, p * 4);
        Near_pool(D_8009CF88, 32, 0x10C, px, pz, p * 4);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003606C);
#endif

extern u8 D_8009F108[], D_800C3580[], D_8009CF88[], D_800A3B40[], D_800A2D08[], D_800BF118[], D_800BFB20[];

/* The object of a near-object id: the class func_8002FE74 gives the id selects the pool and the id's low bits the slot (the stride is the pool's
 * record size); 0 for an id of no pool. Classes: 0x00 Player_work (0x5F4), 0x10 D_800BFB20 (0x10C), 0x20 D_8009F108 (0x3C0), 0x40 D_800C3580 (0x5A4),
 * 0x60 D_8009CF88 (0x10C), 0x80 D_800A3B40 (0x48), 0xC0 D_800A2D08 (0x24), 0xE0 D_800BF118 (0x50). */
u8 *func_80036294(u8 id) {
    switch (func_8002FE74(id)) {
    case 0:
        return D_800B51B0 + (id & 0xF) * 0x5F4;
    case 0x10:
        return D_800BFB20 + (id & 0xF) * 0x10C;
    case 0x20:
        return D_8009F108 + (id & 0x1F) * 0x3C0;
    case 0x40:
        return D_800C3580 + (id & 0x1F) * 0x5A4;
    case 0x60:
        return D_8009CF88 + (id & 0x1F) * 0x10C;
    case 0x80:
        return D_800A3B40 + (id & 0x3F) * 0x48;
    case 0xC0:
        return D_800A2D08 + (id & 0x1F) * 0x24;
    case 0xE0:
        return D_800BF118 + (id & 0x1F) * 0x50;
    }
    return 0;
}

void func_80036470(u8 *arg0) {
    arg0[7] = 0;
}

/* PS1-layout: byte fields at 6, 7 and 0xF of an unidentified record */
void func_80036478(u8 *arg0, u8 arg1, u32 arg2) {
    arg0[6] = arg1;
    arg0[0xF] = arg2 >> 4;
    arg0[7] = 0;
}

s32 func_800364B0(u8 *, u8 *, s32);

/* PS1-layout: func_800364B0 on the same two arguments and the halfword +0x56 of the second (an actor record) */
s32 func_8003648C(void *arg0, u8 *arg1) {
    return func_800364B0(arg0, arg1, *(s16 *)(arg1 + 0x56));
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_800364B0.c (pc_functest). The C is the asm's code in its order; 1,228 bytes of asm, a match attempt
 * (157 differing lines) was not pursued: the size rule of the task puts it FUNCTIONAL-first. */
extern u8 D_800899AC[]; /* 4-byte rows per record kind: +0 the first timer, +1 the reload, +2 the activity limit >> 20 (the asm addresses the three bytes as symbols of their own) */
extern u8 D_80097D0C[]; /* the three vector words func_80049C54 takes */
s32 func_80030628(u8 *obj, u8 *pl, SVECTOR *a, VECTOR *b, s16 c);
SVECTOR *func_80033F04(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b);
s16 func_8005EBD4(void);
void func_8005D4C0(void);
void func_8001A008(s16 arg0, s32 arg1, s32 arg2);

#define BX(i) (*(s16 *)(blk + (i)))
#define OBJ_POS(i) (*(s16 *)(obj + 0x14 + (i)))
#define KIND_ROW(i) (D_800899AC[blk[6] * 4 + (i)])

/* One 0x10-byte chase record of the family of func_80036D40 (PS1-layout: +0..+4 position, +6 kind, +7 state, +8..+0xC velocity, +0xE timer, +0xF a signed
 * height step in 16ths) following the actor record obj (word +0x80 below the kind's limit, else the state is cleared and 0 returned). State 0: func_80030628
 * (obj, the player work D_800B51B0, a zero vector, the sign-extended arg2) with bit 4 of its result set returns 0; otherwise the record starts at obj's position
 * (y plus 16 times the signed +0xF) in state 1 with the velocity player position - record position and the first timer of the kind's row. State 1: the vector
 * to the player position (an axis delta beyond +-0x6782 clears the state) is normalised, func_80033F04 steers the velocity (0x165, 0xFF069DA), the position moves by
 * 25/1024 of it, func_80049C54 checks the move (twice, the second time at the half step; a failure clears the state), the timer counts down (zero clears the state);
 * with the position within 100 of the player's on every axis the record goes to state 2 (the kind's reload as timer; sound 0x9C when scratchpad 0x75 is 2) and the
 * result is func_8005EBD4() < 1, else 0 with the state kept. State 2: func_8005EBD4() above 0 clears timer and state; otherwise func_8005D4C0() and func_80030628
 * with a vector of nines: bit 4 set counts the timer down (zero clears the state, else 1 is returned), bit 4 clear reloads the timer and returns 1. */
s32 func_800364B0(u8 *blk, u8 *obj, s32 arg2) {
    SVECTOR sp18, sp20, sp28;
    VECTOR sp30;
    s32 st;

    if (!(*(u32 *)(obj + 0x80) < ((u32)KIND_ROW(2) << 20))) {
        blk[7] = 0;
        return 0;
    }
    st = blk[7];
    if (st == 1) {
        sp28 = *(SVECTOR *)D_800B51C4; /* PS1-layout: the player's x, y, z and the pad halfword, copied as two words */
        sp30.vx = sp28.vx - BX(0);
        if ((u32)(sp30.vx + 0x687E) > 0xD0FC) {
            goto clear;
        }
        sp30.vy = sp28.vy - BX(2);
        if ((u32)(sp30.vy + 0x687E) > 0xD0FC) {
            goto clear;
        }
        sp30.vz = sp28.vz - BX(4);
        if ((u32)(sp30.vz + 0x687E) > 0xD0FC) {
            goto clear;
        }
        VectorNormalS(&sp30, &sp20);
        func_80033F04(&sp18, &sp20, (SVECTOR *)(blk + 8), 0x165, 0xFF069DA);
        BX(8) = sp18.vx;
        BX(0xA) = sp18.vy;
        BX(0xC) = sp18.vz;
        sp20.vx = BX(0);
        sp20.vy = BX(2);
        sp20.vz = BX(4);
        sp18.vx = sp18.vx * 25 >> 10;
        sp18.vy = sp18.vy * 25 >> 10;
        sp18.vz = sp18.vz * 25 >> 10;
        BX(0) = (u16)sp20.vx + sp18.vx;
        BX(2) = (u16)sp20.vy + sp18.vy;
        BX(4) = (u16)sp20.vz + sp18.vz;
        if (func_80049C54((u8 *)blk, (u8 *)blk, (s32 *)D_80097D0C, 0xFFFF) != 0) {
            goto clear;
        }
        sp20.vx = (u16)sp20.vx + (sp18.vx >> 1);
        sp20.vy = (u16)sp20.vy + (sp18.vy >> 1);
        sp20.vz = (u16)sp20.vz + (sp18.vz >> 1);
        if (func_80049C54((u8 *)&sp20, (u8 *)&sp20, (s32 *)D_80097D0C, 0xFFFF) != 0) {
            goto clear;
        }
        blk[0xE]--;
        if (blk[0xE] == 0) {
            goto clear;
        }
        if ((u16)(BX(0) - sp28.vx + 0x64) >= 0xC8) {
            return 0;
        }
        if ((u16)(BX(2) - sp28.vy + 0x64) >= 0xC8) {
            return 0;
        }
        if ((u16)(BX(4) - sp28.vz + 0x64) >= 0xC8) {
            return 0;
        }
        if (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x75)) == 2) {
            func_8001A008(0x9C, 0, 0);
        }
        blk[7] = 2;
        blk[0xE] = KIND_ROW(1);
        return func_8005EBD4() < 1;
    }
    if (st == 2) {
        if (func_8005EBD4() > 0) {
            blk[0xE] = 0;
            blk[7] = 0;
            return 0;
        }
        func_8005D4C0();
        sp18.vz = 9;
        sp18.vy = 9;
        sp18.vx = 9;
        if (func_80030628(obj, D_800B51B0, &sp18, &sp30, (s16)arg2) & 0x10) {
            blk[0xE]--;
            if (blk[0xE] == 0) {
                goto clear;
            }
            return 1;
        }
        blk[0xE] = KIND_ROW(1);
        return 1;
    }
    sp18.vz = 0;
    sp18.vy = 0;
    sp18.vx = 0;
    if (func_80030628(obj, D_800B51B0, &sp18, &sp30, (s16)arg2) & 0x10) {
        return 0;
    }
    blk[7] = 1;
    BX(0) = *(u16 *)(obj + 0x14);
    BX(2) = *(u16 *)(obj + 0x16) + ((s8)blk[0xF] << 4);
    BX(4) = *(u16 *)(obj + 0x18);
    BX(8) = D_800B51C4[0] - BX(0);
    BX(0xA) = D_800B51C6[0] - BX(2);
    BX(0xC) = D_800B51C8[0] - BX(4);
    blk[0xE] = KIND_ROW(0);
    return 0;
clear:
    blk[7] = 0;
    return 0;
}

#undef BX
#undef OBJ_POS
#undef KIND_ROW
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800364B0);
#endif

extern u16 D_800BC81C[]; /* the fog start distance; [] for the NON_MATCHING link (outside the gp window) */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matches byte for byte with the []-declared externs; kept FUNCTIONAL (unsized externs for scalars). */
void func_8003697C(void) {
    *(s8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0xE00;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0xE00;
    SetFogNear(D_800BC81C[0], 0x180);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003697C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. Same
 * shape as func_8003697C (unsized extern for a scalar: not a MATCHING form). */
/* The second fog set-up (like func_8003697C, with the view's fog flag set and the limits 0x680): the fog starts at twice the stored distance, or at
 * the distance itself when the doubled value (a 32-bit result of the zero-extended halfword, not wrapped) reaches 0x3333. */
void func_800369C0(void) {
    u32 dist = D_800BC81C[0];
    u32 start;

    *(s8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 1;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0x680;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0x680;
    start = dist * 2;
    if (start >= 0x3333) {
        start = dist;
    }
    SetFogNear(start, 0x180);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800369C0);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. Same
 * shape as func_800369C0 (unsized extern for a scalar: not a MATCHING form). */
/* The third fog set-up (like func_800369C0, with the scratchpad byte 0x74 set to 2 and the limits 0x300): the fog starts at four times
 * the stored distance, or at the distance itself when the quadrupled value (a 32-bit result of the zero-extended halfword, not wrapped)
 * reaches 0x3333. */
void func_80036A1C(void) {
    u32 dist = D_800BC81C[0];
    u32 start;

    *(s8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 2;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0x300;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0x300;
    start = dist * 4;
    if (start >= 0x3333) {
        start = dist;
    }
    SetFogNear(start, 0x180);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036A1C);
#endif

void func_80036A78(s16 arg0) {
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = arg0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036A88);

extern u8 D_8009A370[], D_8009A371[], D_8009A372[]; /* not $gp in the asm: [] */
extern u16 D_8009A374[];

/* Four halfwords copied from the bytes D_8009A370..72 and the halfword D_8009A374 (PS1-layout prefix of the record). */
typedef struct {
    s16 w0;
    s16 w2;
    s16 w4;
    u16 w6;
} CopyRec;
PS1_LAYOUT(CopyRec, 8);

void func_80036B00(CopyRec *arg0) {
    arg0->w0 = D_8009A370[0];
    arg0->w2 = D_8009A371[0];
    arg0->w4 = D_8009A372[0];
    arg0->w6 = D_8009A374[0];
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036B40);

extern u8 D_8009A310[]; /* the word +0x10 of the first 0x14-byte entry */

/* Adds an entry to the near-object list D_8009A300 (four 0x14-byte entries; the byte +6 is the id, 0 = free): nothing happens if the id is in one of
 * the four already or the count D_80098560 is 4 or more. The first free entry gets the id (byte +6) and the address word (+0x10), has its flag byte
 * (+0xF) toggled and raises the count. */
void func_80036C50(u32 id, u32 addr) {
    u8 *b = D_8009A306;
    u8 *p;
    s8 *f;
    s32 off;
    u32 i;
    s8 one; /* a local: with a literal 1 cc1 loads the constant after the loop pointers instead of before them */

    if (b[0] == (id & 0xFF) || D_8009A31A[0] == (id & 0xFF) || D_8009A32E[0] == (id & 0xFF) || D_8009A342[0] == (id & 0xFF)) {
        return;
    }
    if ((u32)D_80098560 >= 4) {
        return;
    }
    i = 0;
    one = 1;
    f = (s8 *)b + 9;
    p = b;
    off = 0;
    for (; i < 4; i++) {
        if (p[0] == 0) {
            p[0] = id;
            *(u32 *)(D_8009A310 + off) = addr;
            if (f[0] != 0) {
                f[0] = 0;
            } else {
                f[0] = one;
            }
            D_80098560++;
            return;
        }
        f += 0x14;
        p += 0x14;
        off += 0x14;
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern s32 D_800A39F0[], D_800A39F4[], D_800A39F8[], D_800B5206[]; /* D_800B5206: a halfword (the [] link) */
extern u8 D_80097D18[];
s32 func_8003081C(SVECTOR *a, SVECTOR *b, SVECTOR *c, s16 d);
SVECTOR *func_80033F04(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b);

#define BX(i) (*(s16 *)(blk + (i)))
#define OBJ_POS(i) (*(s16 *)(obj + 0x14 + (i)))

/* One 0x14-byte chase record (PS1-layout: +0..+4 position, +6 object id, +7 state, +8..+0xC velocity, +0xE timer, +0xF flag, +0x10 the address
 * of a flagged word) of the near-object list at D_8009A300. Id 0 is an empty slot. An object func_80036294 names that is inactive (byte +0) frees
 * the slot; one whose word +0x80 is above 0x2EFFFFF frees it too, resetting the state. State 0: when func_8003081C reports bit 1 for the
 * object's position seen from the scratch camera vectors and the object is flagged (+6 bit 7) or has a +1 byte of 0x60 or more, the record starts
 * at the player's position (x, y - 0x64, z; the player record D_800B51B0 +0x14) in state 1 with a velocity toward the object (timer 0x32) or,
 * with the flag byte +0xF clear, straight up (timer 0xF). State 1: the vector to the object (an axis delta beyond +-0x6782 frees the slot) is
 * normalised, func_80033F04 steers the velocity (0x424, 0xF746EA4), the position moves by 25/1024 of it, func_80049C54 checks the move (twice,
 * the second time at the half step); a failure or an exhausted timer frees the slot; when the position is within 100 of the object on all axes
 * the slot is freed and bit 0 of the word at +4 of the stored address is set. Returns 1 only in that last case. */
s32 func_80036D40(u8 *blk) {
    u8 *obj, *pl;
    s32 id;
    SVECTOR sp18, sp20, sp28;
    VECTOR sp30;

    id = blk[6];
    if (id == 0) {
        return 0;
    }
    obj = func_80036294(id);
    if (*(s8 *)obj == 0) {
        goto free_id;
    }
    pl = D_800B51B0;
    if (*(u32 *)(obj + 0x80) > 0x2EFFFFF) {
        goto free_all;
    }
    if (blk[7] != 1) {
        sp18.vz = 9;
        sp18.vy = 9;
        sp18.vx = 9;
        sp20.vx = D_800A39F0[0];
        sp20.vy = D_800A39F4[0];
        sp20.vz = D_800A39F8[0];
        if ((func_8003081C(&sp20, (SVECTOR *)(obj + 0x14), &sp18, *(s16 *)D_800B5206) & 2) == 0) {
            return 0;
        }
        if ((obj[6] & 0x80) == 0 && obj[1] < 0x60) {
            return 0;
        }
        blk[7] = 1;
        BX(0) = *(u16 *)(pl + 0x14);
        BX(2) = *(u16 *)(pl + 0x16) - 0x64;
        BX(4) = *(u16 *)(pl + 0x18);
        if (*(s8 *)(blk + 0xF) != 0) {
            BX(8) = OBJ_POS(0) - BX(0);
            BX(0xA) = OBJ_POS(2) - BX(2);
            blk[0xE] = 0x32;
            BX(0xC) = OBJ_POS(4) - BX(4);
        } else {
            BX(0xA) = -0x1000;
            BX(8) = 0;
            BX(0xC) = 0;
            blk[0xE] = 0xF;
        }
        return 0;
    }
    sp28 = *(SVECTOR *)(obj + 0x14); /* PS1-layout */
    sp30.vx = sp28.vx - BX(0);
    if ((u32)(sp30.vx + 0x687E) > 0xD0FC) {
        goto free_all;
    }
    sp30.vy = sp28.vy - BX(2);
    if ((u32)(sp30.vy + 0x687E) > 0xD0FC) {
        goto free_all;
    }
    sp30.vz = sp28.vz - BX(4);
    if ((u32)(sp30.vz + 0x687E) > 0xD0FC) {
        goto free_all;
    }
    VectorNormalS(&sp30, &sp20);
    func_80033F04(&sp18, &sp20, (SVECTOR *)(blk + 8), 0x424, 0xF746EA4);
    BX(8) = sp18.vx;
    BX(0xA) = sp18.vy;
    BX(0xC) = sp18.vz;
    sp20.vx = BX(0);
    sp20.vy = BX(2);
    sp20.vz = BX(4);
    sp18.vx = sp18.vx * 25 >> 10;
    sp18.vy = sp18.vy * 25 >> 10;
    sp18.vz = sp18.vz * 25 >> 10;
    BX(0) = (u16)sp20.vx + sp18.vx;
    BX(2) = (u16)sp20.vy + sp18.vy;
    BX(4) = (u16)sp20.vz + sp18.vz;
    if (func_80049C54((u8 *)blk, (u8 *)blk, (s32 *)D_80097D18, 0xFFFF) != 0) {
        goto free_all;
    }
    sp20.vx = (u16)sp20.vx + (sp18.vx >> 1);
    sp20.vy = (u16)sp20.vy + (sp18.vy >> 1);
    sp20.vz = (u16)sp20.vz + (sp18.vz >> 1);
    if (func_80049C54((u8 *)&sp20, (u8 *)&sp20, (s32 *)D_80097D18, 0xFFFF) != 0) {
        goto free_all;
    }
    blk[0xE]--;
    if (blk[0xE] == 0) {
        goto free_all;
    }
    if ((u16)(BX(0) - sp28.vx + 0x64) < 0xC8 && (u16)(BX(2) - sp28.vy + 0x64) < 0xC8) {
        if ((u16)(BX(4) - sp28.vz + 0x64) < 0xC8) {
            u32 *w = PS1_P(u32, PS1_KSEG0_BASE + *(u32 *)(blk + 0x10)); /* func_80036C50 stored the address masked with 0x7FFFFF */
            s32 cnt;
            u32 flags;

            blk[7] = 0;
            blk[6] = 0;
            cnt = D_80098560;
            flags = w[1]; /* both loads come before the counter's store (w + 4 can be the counter) */
            PS1_ORDER();  /* the host compiler would move the load of w[1] below the store: it takes w for no alias of the named counter */
            D_80098560 = cnt - 1;
            PS1_ORDER();
            w[1] = flags | 1;
            return 1;
        }
    }
    return 0;
free_all:
    blk[7] = 0;
free_id:
    blk[6] = 0;
    D_80098560--;
    return 0;
}

#undef BX
#undef OBJ_POS
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036D40);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u8 D_800BADB0[], D_800BC7F8[], D_8009A350[], D_800C0DC0[]; /* destinations (PS1-layout) */
void func_800176DC(void *src, void *dst, s32 blocks);

typedef struct {
    u32 w[10];
} Blk28; /* 0x28 bytes, copied whole */
PS1_LAYOUT(Blk28, 0x28);

/* Installs a scene's environment: copies 8 blocks of 32 bytes from src to D_800BADB0, the 0x28-byte record p to D_800BC7F8 (and from there
 * to D_8009A350) and to D_800C0DC0, sets the far colour from p's bytes +0x20..+0x22 and the fog start from its halfword +0x24 (projection
 * distance 0x180), and puts byte +0x23 at scratchpad 0x78. */
void func_800371A0(u8 *src, u8 *p) {
    func_800176DC(src, D_800BADB0, 8);
    *(Blk28 *)D_800BC7F8 = *(Blk28 *)p;
    *(Blk28 *)D_8009A350 = *(Blk28 *)D_800BC7F8;
    SetFarColor(p[0x20], p[0x21], p[0x22]);
    SetFogNear(*(u16 *)(p + 0x24), 0x180); /* PS1-layout */
    *(Blk28 *)D_800C0DC0 = *(Blk28 *)p;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x78)) = p[0x23];
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800371A0);
#endif

#ifdef NON_MATCHING
extern u8 D_800BFB20[], D_8009856C[], D_800899E0[]; /* [] for the NON_MATCHING link (outside the gp window) */
extern s8 D_800B56D8[], D_800B56A7[]; /* D_800B5320 is declared above */

/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_80037440.c (pc_functest). Not matched: the nearest build (14 differing lines of 61, 240 against 244
 * bytes) needs the bytes D_8009856C.. declared both as four gp-relative words (the zeroing) and as a byte array (the counting), which one declaration cannot say; the permuter
 * did not close the rest (the `a` in a0 and the table base kept in a register).
 * Is there room for another actor of the current mode D_800B5320: counts the live slots (flag byte +0, bit 0) of the 16 slots of 0x10C bytes at D_800BFB20 per class (byte
 * +2 minus 0x80; a class below 0x10, a negative one included, increments that byte of D_8009856C, which is zeroed first), picks a = the signed byte D_800B56D8 for mode 6 else the
 * signed byte D_800B56A7[mode * 8], at most 3, and answers whether the count of the mode is below the byte D_800899E0[a * 16 + mode]. */
s32 func_80037440(void) {
    s32 i;
    s32 id;
    s32 a;
    s32 mode;
    u8 *p = D_800BFB20;

    for (i = 0; i < 16; i++) {
        D_8009856C[i] = 0;
    }
    mode = D_800B5320[0];
    for (i = 0; i < 16; i++, p += 0x10C) {
        if (p[0] & 1) {
            id = p[2] - 0x80;
            if (id < 0x10) {
                D_8009856C[id]++;
            }
        }
    }
    if (mode == 6) {
        a = D_800B56D8[0];
    } else {
        a = D_800B56A7[mode * 8];
    }
    if (a >= 4) {
        a = 3;
    }
    return D_8009856C[mode] < D_800899E0[a * 16 + mode];
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80037440);
#endif
