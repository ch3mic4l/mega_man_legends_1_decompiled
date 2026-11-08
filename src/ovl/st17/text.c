#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "memmap.h"
#include "ovl/stgrect.h"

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

extern u8 D_800B5320;
extern u8 D_8011A82C[];
extern u8 D_8011A9CC[];
extern u8 D_8011AA18[];
extern u8 D_8011AAD8[];
extern u8 D_8011AB44[];
extern u8 D_8011ABB4[];

/* Install six stage table addresses in scratchpad 0x58..0x6C and clear D_800B5320.
 * The tables retain their address names because their contents are not identified. */
void func_8010052C(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(&D_8011A82C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(&D_8011A9CC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(&D_8011AA18);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(&D_8011AAD8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(&D_8011AB44);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(&D_8011ABB4);
    D_800B5320 = 0;
}

void func_80100704(void);
extern u32 D_8011ABB8[], D_8011AD1C[], D_8011AD44[], D_8011AE74[];
extern u8 D_8011AD54[], D_8011ADF4[];
extern s8 D_800B55FE[];
extern s8 D_800C1B61[];
extern s8 D_800C356D[];
void func_80022FD4(u32 *tab);
void func_8002EA50(u8 *, s32);
void func_800371A0(u8 *, u8 *);
void func_8005DC10(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st17's copy of the family in the st0f..st1e overlays; the form is the one in st1e:Stg_entry_setup without the x byte pointer): the entry's
 * rectangle (include/ovl/stgrect.h) goes to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, after func_80022FD4 on the entry's list;
 * D_800B55FE is set to 1; then the spawn list (func_8002EA50), the block and record (func_800371A0), func_8005DC10(0) and the controller's next step func_80100704 follow.
 * FUNCTIONAL: this C was MATCHING with the table word's address taken early, before the 0x48 store, only to steer the schedule (F354
 * early pointer, refused 2026-11-03); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 245716bba is the
 * equivalence proof. */
#ifdef NON_MATCHING
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;

    func_80022FD4(PS1_P(u32, D_8011ABB8[D_800C1B61[0]]));
    off = D_800C1B61[0] * 8;
    w = STAGE_RECT_W(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    off = STAGE_RECT_WORD(off);
    D_800B55FE[0] = 1;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    extra = &D_8011AD44[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    func_8002EA50(PS1_P(u8, D_8011AD1C[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    func_800371A0((u8 *)&D_8011ADF4[D_8011AE74[entry] * 8], &D_8011AD54[entry * 40]);
    func_8005DC10(0);
    func_80100704();
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", Stg_entry_setup);
#endif

/* Empty handler; no state changes or calls. */
void func_80100704(void) {}

extern s8 D_800C1B62[];
extern u32 D_8011AEA4[];
extern u8 D_800989F8[];
/* Dispatch the stage controller through D_8011AEA4 using the two entry bytes,
 * passing D_800989F8 as the controller record. The table roles are not identified. */
void func_8010070C(void) {
    PS1_FN(StgFn, PS1_P(u32, D_8011AEA4[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

/* Empty handler; the argument is unused. */
void func_80100760(StgRec *unused_0) {}

/* Empty handler; the argument is unused. */
void func_80100768(StgRec *unused_0) {}

/* Empty handler; the argument is unused. */
void func_80100770(StgRec *unused_0) {}

s32 Sce_flag_test(u32 n);
void func_8001DDE4(s32 arg0);

/* Advance the controller f04 sequence: call func_8001DDE4 for entries 0x34..0x37,
 * waiting for scene flags 0x605..0x607 between entries. Their roles are not identified. */
void func_80100778(StgRec *obj) {
    switch (obj->f04) {
    case 0:
        func_8001DDE4(0x34);
        obj->f04++;
        break;
    case 1:
        if (Sce_flag_test(0x605) != 0) {
            func_8001DDE4(0x35);
            obj->f04++;
        }
        break;
    case 2:
        if (Sce_flag_test(0x606) != 0) {
            func_8001DDE4(0x36);
            obj->f04++;
        }
        break;
    case 3:
        if (Sce_flag_test(0x607) != 0) {
            func_8001DDE4(0x37);
            obj->f04++;
        }
        break;
    case 4:
        break;
    }
}

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

/* Copies pos to pos2, f1C/f20/f24/f28 to f34/f38/+0x3C/f40, rot to rot2 and fAC to fAD. When f08 == 0:
 * f00 |= 2, func_8002F9C4(hdr, 0), f158/f15C/f15E = 0x02000200/0x200/0x4210, f78 = fAC = 0, fAD = 0xFF,
 * f08++. Then calls func_800322A8(hdr, fAC, 0) when fAC differs from fAD, else func_80032488(hdr). */
#ifdef NON_MATCHING
void func_80100828(ObjHdr *hdr) {
    u8 cur;

    ((StgMove *)hdr)->pos2 = ((StgMove *)hdr)->pos;
    ((StgRec *)hdr)->f34 = (u32)((StgRec *)hdr)->f1C;
    *(u32 *)&((StgRec *)hdr)->f38 = ((StgRec *)hdr)->f20;
    *(u32 *)((u8 *)hdr + 0x3C) /* PS1-layout */ = ((StgRec *)hdr)->f24;
    ((StgRec *)hdr)->f40 = ((StgRec *)hdr)->f28;
    ((StgMove *)hdr)->rot2 = ((StgMove *)hdr)->rot;
    ((StgRec *)hdr)->fAD = (u8)((StgRec *)hdr)->fAC;
    if (((StgRec *)hdr)->f08 == 0) {
        ((StgRec *)hdr)->f00 |= 2;
        func_8002F9C4((u8 *)hdr, 0);
        ((StgRec *)hdr)->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)hdr + 0x15C) = 0x200; /* PS1-layout */
        ((StgRec *)hdr)->f15E = 0x4210;
        ((StgRec *)hdr)->f78 = 0;
        ((StgRec *)hdr)->fAC = 0;
        ((StgRec *)hdr)->fAD = 0xFF;
        ((StgRec *)hdr)->f08++;
    }
    cur = (u8)((StgRec *)hdr)->fAC;
    if (cur != ((StgRec *)hdr)->fAD) {
        func_800322A8((u8 *)hdr, cur, 0);
        return;
    }
    func_80032488(hdr);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100828);
#endif

extern u32 D_8011AEE4[];

/* Runs the state handler of a stage record: calls the function that the table D_8011AEE4 holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_8010093C(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011AEE4[obj->f09])(obj);
}

void func_80032488(void *rec);

/* Initialize the object on state == 0, move its position according to f0C,
 * save its transform and advance its animation. The object kind is unknown. */
#ifdef NON_MATCHING
void func_80100978(StgRec *obj) {
    if (obj->state == 0) {
        obj->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)obj + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E */
        obj->f00 |= 2;
        func_8002F9C4((u8 *)obj, 0);
        func_800322A8((u8 *)obj, obj->f03, 0);
        obj->state++;
    }
    switch (obj->f0C) {
    case 1:
        obj->pos.x++;
        break;
    case 2:
        obj->pos.z -= 6;
        break;
    case 3:
        obj->pos.z += 2;
        break;
    }
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    func_80032488(obj);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100978);
#endif

#include "psyq/libc.h"

void func_80051B68(u8 *, s32, s32, u32);
extern u32 D_8011AEE8[];

typedef void St17Hdl(StgRec *, u8 *);

/* Per-frame step of a stage object with a mode handler: copies the position, fixed-point position and rotation to their second copies,
 * stores a random halfword in f32E (the first halfword after the 0x328 group's header), runs the mode handler D_8011AEE8[f08] on the
 * object and its 0x328 group, starts the animation (func_800322A8, from fAC and f0C) when the byte fAC differs from fAD, else steps it
 * (func_80032488), queues the collision test (func_80051B68, kind 1) and remembers fAC in fAD. fAC is read as an unsigned byte, as the
 * original does. What the object is on screen was not seen. */
void func_80100ACC(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    u16 *grp; /* the 0x328 group: its first halfword f328 is the handler's second argument, grp[3] is f32E */
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    grp = (u16 *)((u8 *)obj + 0x328); /* PS1-layout: the group starts at f328 */
    grp[3] = rand();
    PS1_FN(St17Hdl, D_8011AEE8[obj->f08])(obj, (u8 *)grp /* PS1-layout: the 0x328 group */);
    if ((u8)obj->fAC != obj->fAD) {
        func_800322A8((u8 *)obj, (u8)obj->fAC, obj->f0C);
    } else {
        func_80032488(obj);
    }
    func_80051B68((u8 *)obj, 1, -1, 0);
    obj->fAD = obj->fAC;
}

void func_8002F9EC(u8 *rec, u8 *key);
u8 *Stg_row_table_alloc(StgRec *arg0, s8 arg1, u8 *arg2);

/* Set-up of a stage object and its three-entry block blk (entries 8 bytes apart): flags 0x42, the 0x200 size words and
 * colour, then for entry i the halfwords x, y, 0x200 at +0xC, 0, y - 200, (i - 1) * 400 - 200 at +0x24 and two cleared words
 * at +0x3C; entry 0's x moves 0x100 left and entry 1's 0x100 right before Stg_row_table_alloc builds from +0xC. Counts byte +8. */
#ifdef NON_MATCHING
void func_80100BD0(StgRec *rec, u8 *blk) {
    u8 *p;
    s8 i; /* stays s8: the asm sign-extends it each pass; s32 changes 26 lines and shrinks the function from 284 to 248 B */

    rec->f00 |= 0x42;
    func_8002F9EC((u8 *)rec, NULL);
    rec->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)rec + 0x15C) = 0x42100200; /* PS1-layout */
    rec->f78 = 0;
    *(u16 *)(blk + 4) = 1; /* PS1-layout */
    i = 0;
    do {
        p = blk + i * 8;
        *(s16 *)(p + 0xC) = rec->pos.x; /* PS1-layout */
        *(s16 *)(p + 0xE) = rec->pos.y; /* PS1-layout */
        *(s16 *)(p + 0x10) = 0x200; /* PS1-layout */
        *(s16 *)(p + 0x24) = 0; /* PS1-layout */
        /* pos.y read again (the asm reloads it after the stores): caching it in a local changes 18 lines, 284 -> 280 B */
        *(s16 *)(p + 0x26) = rec->pos.y - 200; /* PS1-layout */
        *(s16 *)(p + 0x28) = (i - 1) * 400 - 200; /* PS1-layout */
        *(s32 *)(p + 0x3C) = *(s32 *)(p + 0x40) = 0; /* PS1-layout */
        i++;
    } while (i < 3);
    *(s16 *)(blk + 0xC) -= 0x100; /* PS1-layout */
    *(s16 *)(blk + 0x14) += 0x100; /* PS1-layout */
    Stg_row_table_alloc(arg0, 0, arg1 + 0xC); /* PS1-layout */
    arg0->f08++;
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text", func_80100BD0);
#endif

void func_80100D2C(StgRec *arg0, u8 *arg1);
void func_80100E5C(StgRec *rec, u8 *obj);

/* Update the supplied object and sub-record through func_80100D2C, then
 * func_80100E5C. The sub-record role is not yet identified. */
void func_80100CEC(StgRec *obj, u8 *record_bytes) {
    func_80100D2C(obj, record_bytes);
    func_80100E5C(obj, record_bytes);
}

#include "distbyte.h"
extern s16 D_800C1B6C;
extern u32 D_800C1C84[];

/* Inspect three sub-record hit words and use the last qualifying word.
 * If enabled and the scene permits it, reduce D_800C1B6C and play the hit sound;
 * otherwise use sound 0xA3. The owning object is not identified. */
void func_80100D2C(StgRec *obj, u8 *record_bytes) {
    u16 cur;
    u8 *p;
    u32 v;
    u32 found;
    s8 i; /* narrow index: the asm sign-extends it each pass */

    i = 0;
    found = 0;
    do {
        p = record_bytes + i * 8; /* entry pointer kept in a local: the one-expression form adds the operands in the other order */
        v = *(u32 *)(p + 0x3C); /* PS1-layout */
        if ((v & 0x00FFFFFF) && (v & 0x1C000000)) {
            found = v;
        }
        i++;
    } while (i < 3);
    if ((s16)found != 0) {
        if (*(u16 *)(record_bytes + 4) & 1) { /* PS1-layout */
            if (*(u16 *)D_800C1C84 == 0) { /* PS1-layout */
                func_800398F8(0x1E, 0x400, 0x2800, (s16 *)&((StgMove *)obj)->pos);
                cur = D_800C1B6C;
                cur -= found;
                D_800C1B6C = cur;
                if ((s16)cur <= 0) {
                    D_800C1B6C = 0;
                    *(u16 *)(record_bytes + 4) &= 0xFFFE; /* PS1-layout */
                }
                func_8001A050(0xA0, &((StgMove *)obj)->pos);
            }
        } else {
            func_8001A050(0xA3, &((StgMove *)obj)->pos);
        }
    }
}

s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

/* Runs after func_80100D2C: for each of the three 8-byte hit entries at +0x3C, calls func_800341BC with the entry's
 * +0x24 slot (arg f01 of rec) and then clears the hit word. */
void func_80100E5C(StgRec *rec, u8 *obj) {
    s8 i; /* narrow index: the asm sign-extends it each pass */
    s32 off;

    for (i = 0; i < 3; i++) {
        off = i * 8;
        func_800341BC(obj + (off + 0x24), 0x140, 0, 0, rec->f01, obj + (off + 0x3C), 0x02000000, 0, 0x80); /* PS1-layout */
        *(u32 *)(obj + off + 0x3C) = 0; /* PS1-layout */
    }
}
