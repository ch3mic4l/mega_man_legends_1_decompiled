#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "memmap.h"
#include "nearobj.h"
#include "stgturn.h"
#include "scene.h"
#include "actorhelpers.h"
extern u8 D_80122060[];
extern u8 D_80122074[];
extern u8 D_80121AA8[];
void func_800334C4(u8 *arg0);
void func_8010B7A4(u8 *arg0);
void func_8010534C(StgRec *);
void func_80105388(StgRec *);
void func_8010526C(StgRec *);
void func_8011058C(void *arg0);
void func_800319F4(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80100704(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011AEA4[];
extern u8 D_800989F8[];
void func_8010070C(void);
void func_80100760(StgRec *arg0);
void func_80100768(StgRec *arg0);
void func_80100770(StgRec *arg0);
extern u32 D_8011AEE4[];
void func_8010093C(ObjHdr *arg0);
void func_8002FEA4(u8 *, s32, s32, s32);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
void func_8002F9EC(u8 *, u8 *);
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *rec);

/* State handler. Copies pos, fix, rot to pos2, fix2, rot2 and fAC to fAD, then switches on f08.
 * 0: f00 |= 2, func_8002F9EC(rec, NULL), f158/f15C/f15E = 0x02000200/0x200/0x4210, f78 = 0, f44 = 0, f48 = 0xC0, func_800322A8(rec, 1, 0x2E), f08++.
 * 2: func_8002FEA4(rec, f44, 0, f48), then as 1: func_80032488(rec).
 * 3: if f0C < 0x40, f58 += 3 and f0C++; if f0D < 0x3C, f44 -= 8, f48 += 0x10 and f0D++; func_8002FEA4(rec, f44, 0, f48); then as 4: func_80032538(rec), func_800334C4(rec).
 * Always ends with func_80051B68(rec, 1, -1, 0). */
#ifdef NON_MATCHING
void func_80101130(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgMove *r = (StgMove *)obj;

    r->pos2 = r->pos;
    r->fix2 = r->fix;
    r->rot2 = r->rot;
    obj->fAD = obj->fAC;
    switch (obj->f08) {
    case 0:
        obj->f00 |= 2;
        func_8002F9EC((u8 *)obj, NULL);
        obj->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: the word over f15C and f15E, then f15E is stored on top; both stores stay for the match, one final word store changes the code */
        obj->f15E = 0x4210;
        obj->f78 = 0;
        obj->f44 = 0;
        obj->f48 = 0xC0;
        func_800322A8((u8 *)obj, 1, 0x2E);
        obj->f08++;
        break;
    case 2:
        func_8002FEA4((u8 *)obj, obj->f44, 0, obj->f48);
        /* fallthrough */
    case 1:
        func_80032488(obj);
        break;
    case 3:
        if (obj->f0C < 0x40) {
            obj->f58 += 3;
            obj->f0C++;
        }
        if (obj->f0D < 0x3C) {
            obj->f44 -= 8;
            obj->f48 += 0x10;
            obj->f0D++;
        }
        func_8002FEA4((u8 *)obj, obj->f44, 0, obj->f48);
        /* fallthrough */
    case 4:
        func_80032538(obj);
        func_800334C4((u8 *)obj);
        break;
    }
    func_80051B68((u8 *)obj, 1, -1, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101130", func_80101130);
#endif

void func_80053158(u8 *rec, u8 *o);
extern u32 D_800C4C6C[];

/* State handler. Copies pos, fix, rot to pos2, fix2, rot2, then switches on f08.
 * 0: f00 |= 2, func_8002F9EC(rec, NULL), f158/f15C/f15E = 0x02000200/0x200/0x4210, f78, f44, f46, f48, f0C, f0D = 0, func_800322A8(rec, 0, 0), f08++, return.
 * 1: pos.x -= 5, fix x, y, z = pos x, y, z << 16, func_80053158(D_800C4C6C[2], rec), then as 2: func_80032488(rec). */
#ifdef NON_MATCHING
void func_8010130C(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgMove *r = (StgMove *)obj;

    r->pos2 = r->pos;
    r->fix2 = r->fix;
    r->rot2 = r->rot;
    switch (obj->f08) {
    case 0:
        obj->f00 |= 2;
        func_8002F9EC((u8 *)obj, NULL);
        obj->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: the word over f15C and f15E, then f15E is stored on top; both stores stay for the match, one final word store changes the code */
        obj->f15E = 0x4210;
        obj->f78 = 0;
        obj->f44 = 0;
        obj->f46 = 0;
        obj->f48 = 0;
        obj->f0C = 0;
        obj->f0D = 0;
        func_800322A8((u8 *)obj, 0, 0);
        obj->f08++;
        return;
    case 1:
        r->pos.x -= 5;
        r->fix.x = (u32)(u16)r->pos.x << 16;
        r->fix.y = (u32)(s32)r->pos.y << 16;
        r->fix.z = (u32)(s32)r->pos.z << 16;
        func_80053158(PS1_P(u8, D_800C4C6C[2]), (u8 *)obj);
        /* fallthrough */
    case 2:
        func_80032488(obj);
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101130", func_8010130C);
#endif

extern u32 D_8011AEF0[];

/* Calls D_8011AEF0[f09](rec), then copies pos, fix, rot to pos2, fix2, rot2 and calls func_80032538(rec), func_800334C4(rec). */
void func_8010147C(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgMove *r = (StgMove *)obj;

    PS1_FN(StgFn, D_8011AEF0[obj->f09])(obj);
    r->pos2 = r->pos;
    r->fix2 = r->fix;
    r->rot2 = r->rot;
    func_80032538(obj);
    func_800334C4((u8 *)obj);
}

void func_80101990(StgRec *arg0);
extern u8 D_800C4C50;

/* Init: f00 |= 2. By D_800C4C50: 0: f58 = 0x20; 5: mode 1 and func_80101990(rec); 7: mode 2 and func_80101990(rec); 0xA: mode 3 and f58 = 0x40.
 * Then pos = (0, -0x1F40, 0), f09 = mode + 1, func_8002F9EC(rec, rec + 3), f158/f15C/f15E = 0x02000200/0x200/0x4210, func_800322A8(rec, 0, 0). */
#ifdef NON_MATCHING
void func_80101534(StgRec *arg0) {
    s32 mode = 0;

    arg0->f00 |= 2;
    switch (D_800C4C50) {
    case 0:
        arg0->f58 = 0x20;
        break;
    case 5:
        mode = 1;
        func_80101990(arg0);
        break;
    case 7:
        mode = 2;
        func_80101990(arg0);
        break;
    case 0xA:
        mode = 3;
        arg0->f58 = 0x40;
        break;
    }
    arg0->pos.y = -0x1F40;
    arg0->pos.x = 0;
    arg0->pos.z = 0;
    arg0->f09 = mode + 1;
    func_8002F9EC((u8 *)arg0, (u8 *)arg0 + 0x3 /* PS1-layout */);
    arg0->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    func_800322A8((u8 *)arg0, 0, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101130", func_80101534);
#endif

extern s32 D_800C4C58;
extern s16 D_800BBCF8[];

/* A phase handler of an st17 flyby object (one of D_8011AEF0, run by func_8010147C for phase f09): bobs pos.y by the table D_800BBCF8 indexed by the
 * low 6 bits of the scratchpad halfword at +2 (shifted right by 10); while f0C is nonzero it also turns the roll angle f58 down by the table entry indexed by the low 6 bits of the sequence
 * counter D_800C4C58. Argument: the object record. No return value. */
void func_80101630(StgRec *obj) {
    obj->pos.y += D_800BBCF8[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0x3F] >> 10;
    if (obj->f0C != 0) {
        obj->f58 -= D_800BBCF8[D_800C4C58 & 0x3F] >> 10;
    }
}

extern u16 D_8011AF0C[];

/* On D_800C4C58: 0x28, 0x46, 0xA: f0C++; 0x5A, 0x3C, 0x19: f0C = 0. Then with t = the halfword at scratchpad +2: pos.y += D_800BBCF8[t & 0x3F] >> 10, and if f0C != 0, f58 += D_8011AF0C[t & 3]. */
void func_801016B4(StgRec *obj) {
    u16 scratch_phase;

    switch (D_800C4C58) {
    case 0x28:
    case 0x46:
    case 0xA:
        obj->f0C = obj->f0C + 1;
        break;
    case 0x5A:
    case 0x3C:
    case 0x19:
        obj->f0C = 0;
        break;
    }
    scratch_phase = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
    obj->pos.y += D_800BBCF8[scratch_phase & 0x3F] >> 10;
    if (obj->f0C != 0) {
        obj->f58 += D_8011AF0C[scratch_phase & 3];
    }
}

/* By D_800C4C58: below 0x18, f58 -= 4; below 0x38, f58 += 6 and pos.x += 0xA; else pos.x += 0x14. */
void func_801017A0(StgRec *obj) {
    if (D_800C4C58 < 0x18) {
        obj->f58 -= 4;
        return;
    }
    if (D_800C4C58 < 0x38) {
        obj->f58 += 6;
        obj->pos.x += 0xA;
        return;
    }
    obj->pos.x += 0x14;
}

/* By D_800C4C58: below 0x64, pos.x += 0x10; below 0x7C, f58 -= 4 and pos.x += 8; else pos.z -= 0x30. */
void func_80101808(StgRec *obj) {
    if (D_800C4C58 < 0x64) {
        obj->pos.x += 0x10;
        return;
    }
    if (D_800C4C58 < 0x7C) {
        obj->f58 -= 4;
        obj->pos.x += 8;
        return;
    }
    obj->pos.z -= 0x30;
}

/* If state == 0: pos = (0, -0x7D0, -0x4B0), f54 = f56 = f58 = 0, state++. Then pos.z -= 0x20. */
void func_80101870(StgRec *obj) {
    if (obj->state == 0) {
        obj->pos.y = -0x7D0;
        obj->pos.x = 0;
        obj->pos.z = -0x4B0;
        obj->f54 = 0;
        obj->f56 = 0;
        obj->f58 = 0;
        obj->state++;
    }
    obj->pos.z -= 0x20;
}

/* A phase handler of an st17 flyby object (one of D_8011AEF0, run by func_8010147C for phase f09): in state 0 puts the object at pos (0, -0x1F40, -0x1B58) and advances state.
 * Then by the sequence counter D_800C4C58: below 0x6E bobs pos.y by the table D_800BBCF8 (indexed by the scratchpad halfword at +2); below 0x86 adds 3 to the roll f58; below 0xA6
 * subtracts 6 from f58 and 0xA from pos.x; afterwards subtracts 0x19 from pos.x. Argument: the object record. No return value. */
void func_801018BC(StgRec *obj) {
    if (obj->state == 0) {
        obj->pos.y = -0x1F40;
        obj->pos.x = 0;
        obj->pos.z = -0x1B58;
        obj->state++;
    }
    if (D_800C4C58 < 0x6E) {
        obj->pos.y += D_800BBCF8[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0x3F] >> 10;
        return;
    }
    if (D_800C4C58 < 0x86) {
        obj->f58 += 3;
        return;
    }
    if (D_800C4C58 < 0xA6) {
        obj->f58 -= 6;
        obj->pos.x -= 0xA;
        return;
    }
    obj->pos.x -= 0x19;
}

/* Calls func_80031618() 0x18 times; each non-NULL result gets kind = 1, f2 = 0x1A, f3 = 1, f0C = obj f01, f0D = the loop index. */
void func_80101990(StgRec *obj) {
    StgFx *fx;
    u32 i;

    i = 0;
    do {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 0x1A;
            fx->f3 = 1;
            fx->f0C = obj->f01;
            fx->f0D = i;
        }
        i++;
    } while (i < 0x18);
}

u8 *func_80031418(void);
void func_80031824(u8 *arg0);
/* Stg_rowtab_create: takes a free object record (func_80031418; returns NULL when there is none) and sets it up as a table of rows. owner is the stage record
 * creating it (its byte +1 is copied to +0x8A of the new record); count_arg is the row count (1..6: 0 or more than 6 frees the record again with func_80031824 and
 * returns NULL); first_word is the starting value of the first word of the entries. The new record gets state 1, the type bytes 0x12 and 2, the constants
 * 3, 0x3F, 0x2E808080 at +0x88, +0x89, +0x98 and, from table = record + 0x88, two arrays indexed by the row: the tag bytes, contiguous at table + 4 + row (all 7), and the
 * entry groups, 0x80 bytes apart from table + 0x14 + 0x80 * row, each of eight entries 0x10 apart. In every entry the first word is first_word + 8 * row and the bytes +4..+7
 * are cleared; the bytes +8..+15 are not written here. Returns the new record. Its callers and the reader of the table are not
 * identified yet, so the name says only what it builds. */
#ifdef NON_MATCHING
u8 *Stg_rowtab_create(StgRec *owner, s8 count_arg, s32 first_word) {
    u8 *rec;
    u8 *table;
    u8 *row_ptr;
    u8 *entry;
    u32 row_count;
    u8 owner_byte1;
    s32 row_idx;
    u32 entry_idx;

    rec = func_80031418();
    row_count = (u8)count_arg;
    if (rec == NULL) {
        return NULL;
    }
    if (row_count == 0 || row_count >= 7) {
        func_80031824(rec);
        return NULL;
    }
    rec[0] = 1; /* PS1-layout: this record is not a StgRec; from +0x88 the tag bytes (+4, one per row) and the entry groups (+0x14, 0x80 bytes per row) are two separate arrays */
    rec[2] = 0x12;
    rec[3] = 2;
    rec[0x88] = 3; /* PS1-layout */
    rec[4] = 0;
    *(u32 *)(rec + 0xC) = 0; /* PS1-layout */
    *(u32 *)(rec + 0x10) = 0; /* PS1-layout */
    rec[0x89] = 0x3F; /* PS1-layout */
    rec[6] |= 0x20;
    /* device: carry temp across a store, refused 2026-11-02 */
    owner_byte1 = owner->f01;
    table = rec + 0x88; /* PS1-layout */
    rec[0x8B] = count_arg; /* PS1-layout */
    rec[0x93] = 0; /* PS1-layout */
    *(u32 *)(rec + 0x98) = 0x2E808080; /* PS1-layout */
    *(u32 *)(rec + 0x94) = 0; /* PS1-layout */
    rec[0x8A] = owner_byte1; /* PS1-layout */
    row_idx = 0;
    if (row_count != 0) {
        do {
            *(&table[row_idx & 0xFF] + 4) = 7; /* PS1-layout; codegen: the index added to the base first gives the target's addu operand order */
            entry_idx = 0;
            row_ptr = table + (((row_idx & 0xFF) << 7) + 0x14); /* PS1-layout */
            do {
                entry = row_ptr + ((entry_idx & 0xFF) << 4); /* PS1-layout */
                entry_idx += 1;
                *(s32 *)entry = first_word; /* PS1-layout */
                entry[4] = 0;
                entry[5] = 0;
                *(s16 *)(entry + 6) = 0;
            } while ((entry_idx & 0xFF) < 8);
            row_idx += 1;
            first_word += 8;
        } while ((row_idx & 0xFF) < row_count);
    }
    return rec;
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101130", Stg_rowtab_create);
#endif

/* Allocates a record with func_80031418 (NULL when none) and, for kind 0, 1 or 3, fills it in: the table at +0x88 gets its
 * constants by kind and, for each row, eight 16-byte entries whose first word is entry_val (+8 per row). Any other kind frees the
 * record with func_80031824 and returns NULL. Otherwise returns the record. */
u8 *Stg_row_table_alloc(StgRec *actor, s8 kind, u8 *entry_val) {
    u8 *rec;
    u8 *table;
    u8 *row;
    u8 *entry;
    u8 row_idx; /* narrow counters: the asm masks both with andi 0xff at each use */
    u8 entry_idx;

    rec = func_80031418();
    if (rec == NULL) {
        return NULL;
    }
    table = rec + 0x88; /* PS1-layout */
    rec[0] = 1; /* PS1-layout */
    rec[2] = 0x12; /* PS1-layout */
    rec[4] = 0; /* PS1-layout */
    rec[3] = kind; /* PS1-layout */
    *(u32 *)(rec + 0xC) = 0; /* PS1-layout */
    switch (kind) {
    case 0:
        rec[0x88] = 0; /* PS1-layout */
        rec[0x8B] = 3; /* PS1-layout */
        rec[0x93] = 1; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E808080; /* PS1-layout */
        break;
    case 1:
        rec[0x88] = 1; /* PS1-layout */
        rec[0x8B] = 6; /* PS1-layout */
        rec[0x93] = 1; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E404040; /* PS1-layout */
        break;
    case 3:
        rec[0x88] = 4; /* PS1-layout */
        rec[0x8B] = 6; /* PS1-layout */
        rec[0x93] = 2; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E404040; /* PS1-layout */
        break;
    default:
        func_80031824(rec);
        return NULL;
    }
    table[1] = 0x3F; /* PS1-layout */
    table[2] = actor->f01; /* PS1-layout */
    row_idx = 0;
    *(u32 *)(table + 0xC) = 0; /* PS1-layout */
    if (table[3] != 0) { /* PS1-layout */
        do {
            *(table + row_idx + 4) = 7; /* PS1-layout; NEEDED form: table[row_idx + 4] swaps the addu operands (1 line off) */
            entry_idx = 0;
            row = table + ((row_idx << 7) + 0x14); /* PS1-layout */
            do {
                entry = row + (entry_idx << 4); /* PS1-layout */
                entry_idx += 1;
                *(s32 *)entry = PS1_A(entry_val);
                entry[4] = 0; /* PS1-layout */
                entry[5] = 0; /* PS1-layout */
                *(s16 *)(entry + 6) = 0; /* PS1-layout */
            } while (entry_idx < 8);
            row_idx += 1;
            entry_val += 8;
        } while (row_idx < table[3]); /* PS1-layout */
    }
    return rec;
}

/* Stores value & 0x3F in the byte at +0x89. */
void func_80101D04(StgRec89 *obj, s32 value) {
    obj->f89 = value & 0x3F;
}

extern u32 D_8011AF14[];
/* Calls D_8011AF14[f03](rec, rec + 0x88). */
void func_80101D10(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    PS1_FN(StgFn2, D_8011AF14[obj->f03])(obj, (s32 *)((u8 *)obj + 0x88) /* PS1-layout: the row block past f88 */);
}

extern u16 D_800C1B6E;
extern s16 D_800C1B6C;
void func_801022BC(u8 *arg0, s32 arg1, s32 arg2);
/* With m = (s16)D_800C1B6E, count = 3 if D_800C1B6C <= m / 4, 2 if <= m / 2, 1 if <= m / 4 * 3, else 0. For each i below count: n = (the byte at sub_words + 4 + i) >> 3, func_801022BC(sub_words, i, j) for j below n, then that byte is incremented if it is below 0x40. */
void func_80101D4C(StgRec *unused_0, s32 *sub_words) {
    s32 m;
    s32 q;
    u8 i; /* matching: byte-sized i, j and n, separately from count (widening i/j changes 45 listing lines and the size, widening n four); asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 j; /* asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 n;
    u8 count; /* narrow like the original's byte counter: a u32 count swaps s3/s4 and the temp register of q * 3 */

    m = (s16)D_800C1B6E;
    q = m / 4;
    if (q >= D_800C1B6C) {
        count = 3;
    } else if (m / 2 >= D_800C1B6C) {
        count = 2;
    } else {
        count = (q * 3) >= D_800C1B6C;
    }
    i = 0;
    if (count != 0) {
        do {
            n = *((u8 *)sub_words + i + 4) >> 3; /* PS1-layout */
            for (j = 0; j < n; j++) {
                func_801022BC((u8 *)sub_words, i, j);
            }
            if (*((u8 *)sub_words + i + 4) < 0x40) { /* PS1-layout */
                *((u8 *)sub_words + i + 4) += 1; /* PS1-layout */
            }
            i++;
        } while ((u32)i < count); /* unsigned compare of the narrow count (sltu) */
    }
}
