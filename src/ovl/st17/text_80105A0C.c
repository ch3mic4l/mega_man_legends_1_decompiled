#include "common.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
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
void func_80101D04(StgRec89 *arg0, s32 arg1);
extern u32 D_8011AF14[];
void func_80101D10(ObjHdr *arg0);
extern u32 D_8011B028[];
void func_80102FD8(ObjHdr *arg0);
void func_801052F8(StgRec *arg0);
void func_8010532C(StgRec *arg0);
extern u32 D_8011B0AC[];
void func_8010534C(StgRec *arg0);
void func_801054D0(ObjHdr *h);
u8 *func_80031498(void);
void func_8003187C(u8 *arg0);

/* Makes a pool object (func_80031498) of the given kind (0..3; any other frees it again and returns 0): sets its header, the colour word f9C
 * and the mode bytes of the sub-record at +0x88, then fills that sub-record's rows (row count at sub f02, 9 for every kind) of 8 entries
 * of 16 bytes: each entry's word is an address in the table base. Kind 0 gives every row its own offset into base, the other kinds give row i
 * base + i * 8. Returns the object's PS1 address. */
s32 func_80105A0C(StgRec *arg0, s32 kind, void *base) {
    StgRec *obj;
    StgRec *sub;
    u8 i; /* stays u8 (the asm masks it with andi 0xFF at each use): u32 or s32 changes 106-108 lines, 748 -> 712 B */
    u8 j; /* stays u8 (the asm masks it with andi 0xFF before each use, e.g. at 0x80105BB4 and 0x80105C90): u32 or s32 changes 105 lines, 748 -> 724 B */
    u8 *e;
    s8 type = kind; /* a narrow copy of kind: the original keeps it in its own register (s2); an s32 changes 61 lines, 748 -> 716 B */

    obj = (StgRec *)func_80031498();
    if (obj == NULL) {
        return 0;
    }
    obj->f00 = 1;
    obj->f02 = 3;
    obj->f04 = 0;
    obj->f03 = type;
    *(u32 *)((u8 *)obj + 0xC) = 0; /* PS1-layout */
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
        func_8003187C((u8 *)obj);
        return 0;
    }
    *(u16 *)((u8 *)sub + 0xC) = 0x3FF; /* PS1-layout */
    sub->f01 = arg0->f01; /* store order kept for the match: storing f12 first changes 14 lines */
    *(u16 *)((u8 *)sub + 0x12) = 0; /* PS1-layout */
    if (type == 0) {
        /* sub->f02 is read again at every test (the asm reloads it): a cached local changes 39 lines, 748 -> 732 B */
        for (i = 0; i < sub->f02; i++) {
            ((u8 *)sub + i)[3] = 7; /* PS1-layout */
            for (j = 0; j < 8; j++) {
                e = (u8 *)sub + 0x18 + i * 0x80 + j * 0x10; /* PS1-layout */
                switch (i) {
                case 0:
                    *(u32 *)e = PS1_A(base) + 0x10;
                    break;
                case 3:
                    *(u32 *)e = PS1_A(base) + 0x70;
                    break;
                case 6:
                    *(u32 *)e = PS1_A(base) + 0x78;
                    break;
                case 1:
                    *(u32 *)e = PS1_A(base);
                    break;
                case 4:
                    *(u32 *)e = PS1_A(base) + 0x50;
                    break;
                case 7:
                    *(u32 *)e = PS1_A(base) + 0x60;
                    break;
                case 2:
                    *(u32 *)e = PS1_A(base) + 8;
                    break;
                case 5:
                    *(u32 *)e = PS1_A(base) + 0x58;
                    break;
                case 8:
                    *(u32 *)e = PS1_A(base) + 0x68;
                    break;
                }
                e[4] = 0; /* PS1-layout */
                e[5] = 0; /* PS1-layout */
                *(u16 *)(e + 6) = 0; /* PS1-layout */
            }
        }
    } else {
        for (i = 0; i < sub->f02; i++) {
            ((u8 *)sub + i)[3] = 7; /* PS1-layout */
            for (j = 0; j < 8; j++) {
                e = (u8 *)sub + 0x18 + i * 0x80 + j * 0x10; /* PS1-layout */
                *(u32 *)e = PS1_A(base);
                e[4] = 0; /* PS1-layout */
                e[5] = 0; /* PS1-layout */
                *(u16 *)(e + 6) = 0; /* PS1-layout */
            }
            base = (u8 *)base + 8; /* PS1-layout: the next row of the table */
        }
    }
    return PS1_A(obj);
}

/* Stores arg1 & 0x3FF as the halfword at +0x94 of the record. */
void func_80105CF8(StgRec *arg0, s32 arg1) {
    *(s16 *)((u8 *)arg0 + 0x94) = (s16)(arg1 & 0x3FF); /* PS1-layout */
}

extern u32 D_8011B4FC[];
/* Calls the function whose address is D_8011B4FC[f03] with the record and a pointer to the sub-
 * record at +0x88. */
void func_80105D04(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn2, D_8011B4FC[arg0->f03])(arg0, (s32 *)((u8 *)arg0 + 0x88) /* PS1-layout: the sub-record that starts at f88 */);
}

void func_80106120(StgRec *arg0, s32 arg1, s32 arg2);

/* Loops i over 0..8 (u8 counters). Selects by i % 3: reads mask 0x01, 0x02 or 0x04 of the byte
 * at +0xC of arg0 and sets f00 of the record in arg1 to 0, 1 or 2. When that mask is set: n =
 * byte (arg1 + 3 + i) >> 3, calls func_80106120(rec, i, k) for k in 0..n-1, then adds 1 to the
 * byte at arg1 + 3 + i if it is below 0x40. After the loop adds 1 to the halfword at arg1 +
 * 0x12. */
void func_80105D40(StgRec *arg0, s32 *arg) {
    StgRec *arg1 = (StgRec *)arg; /* the table passes the record as s32 * */
    u8 i; /* u8 index and counters: the asm masks them with andi 0xFF after every step */
    u8 k;
    u8 bit;
    u8 n;
    u8 *e;

    bit = 0;
    for (i = 0; i < 9; i++) {
        /* the bit is read before the mode byte is stored: the asm loads 0xC first */
        switch (i % 3) {
        case 0:
            bit = *(u8 *)((u8 *)arg0 + 0xC) /* PS1-layout */ & 1;
            arg1->f00 = 0;
            break;
        case 1:
            bit = (*(u8 *)((u8 *)arg0 + 0xC) /* PS1-layout */ >> 1) & 1;
            arg1->f00 = 1;
            break;
        case 2:
            bit = (*(u8 *)((u8 *)arg0 + 0xC) /* PS1-layout */ >> 2) & 1;
            arg1->f00 = 2;
            break;
        }
        if (bit != 0) {
            n = ((u8 *)arg1 + i)[3] /* PS1-layout */ >> 3;
            for (k = 0; k < n; k++) {
                func_80106120(arg1, i, k);
            }
            e = (u8 *)arg1 + i /* PS1-layout */;
            if (e[3] /* PS1-layout */ < 0x40) {
                e[3] /* PS1-layout */ = e[3] /* PS1-layout */ + 1;
            }
        }
    }
    *(u16 *)((u8 *)arg1 + 0x12) /* PS1-layout */ = *(u16 *)((u8 *)arg1 + 0x12) /* PS1-layout */ + 1;
}

/* Loops i over 0..8 on the record in arg1 (arg0 is not used): n = byte (rec + 3 + i) >> 3; calls
 * func_80106120(rec, i, j) for j in 0..n-1; then adds 1 to that byte if it is below 0x40. After
 * the loop adds 1 to the halfword at rec + 0x12. */
void func_80105EC8(StgRec *arg0, s32 *arg1) {
    StgRec *rec;
    s32 i;
    s32 j;
    u32 cnt;
    u32 lim; /* matching: lim is a separate copy of cnt (using cnt changes five lines and the size) and i, j are masked with & 0xFF throughout (removing the masks changes 33 lines and the size) */
    u8 v;

    rec = (StgRec *)arg1;
    i = 0;
    do {
        cnt = *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */ >> 3;
        j = 0;
        if (cnt != 0) {
            lim = cnt;
            do {
                func_80106120(rec, i & 0xFF, j & 0xFF);
                j += 1;
            } while ((u32)(j & 0xFF) < lim);
        }
        v = *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */;
        if (v < 0x40) {
            *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */ = v + 1;
        }
        i += 1;
    } while ((u32)(i & 0xFF) < 9);
    *(u16 *)((u8 *)rec + 0x12) /* PS1-layout */ = (u16)(*(u16 *)((u8 *)rec + 0x12) /* PS1-layout */ + 1);
}

/* Loops i over 0..8 on the record in arg1 (arg0 is not used): n = byte (rec + 3 + i) >> 3; calls
 * func_80106120(rec, i, j) for j in 0..n-1; then adds 1 to that byte if it is below 0x40. After
 * the loop adds 1 to the halfword at rec + 0x12 (same body as func_80105EC8). */
void func_80105F90(StgRec *arg0, s32 *arg1) {
    StgRec *rec;
    s32 i;
    s32 j;
    u32 cnt;
    u32 lim; /* matching: lim is a separate copy of cnt (using cnt changes five lines and the size) and i, j are masked with & 0xFF throughout (removing the masks changes 33 lines and the size) */
    u8 v;

    rec = (StgRec *)arg1;
    i = 0;
    do {
        cnt = *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */ >> 3;
        j = 0;
        if (cnt != 0) {
            lim = cnt;
            do {
                func_80106120(rec, i & 0xFF, j & 0xFF);
                j += 1;
            } while ((u32)(j & 0xFF) < lim);
        }
        v = *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */;
        if (v < 0x40) {
            *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */ = v + 1;
        }
        i += 1;
    } while ((u32)(i & 0xFF) < 9);
    *(u16 *)((u8 *)rec + 0x12) /* PS1-layout */ = (u16)(*(u16 *)((u8 *)rec + 0x12) /* PS1-layout */ + 1);
}


/* As func_80105EC8 but with i over 0..6: n = byte (rec + 3 + i) >> 3; calls func_80106120(rec,
 * i, j) for j in 0..n-1; adds 1 to that byte if it is below 0x40; after the loop adds 1 to the
 * halfword at rec + 0x12. */
void func_80106058(StgRec *arg0, s32 *arg1) {
    StgRec *rec;
    s32 i;
    s32 j;
    u32 cnt;
    u32 lim;
    u8 v;

    rec = (StgRec *)arg1;
    i = 0;
    do {
        cnt = *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */ >> 3;
        j = 0;
        if (cnt != 0) {
            lim = cnt;
            do {
                func_80106120(rec, i & 0xFF, j & 0xFF);
                j += 1;
            } while ((u32)(j & 0xFF) < lim);
        }
        v = *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */;
        if (v < 0x40) {
            *((u8 *)rec + (i & 0xFF) + 3) /* PS1-layout */ = v + 1;
        }
        i += 1;
    } while ((u32)(i & 0xFF) < 7);
    *(u16 *)((u8 *)rec + 0x12) /* PS1-layout */ = (u16)(*(u16 *)((u8 *)rec + 0x12) + 1);
}

extern u32 D_8011B50C[];
extern u32 D_8011B524[];

typedef void StgFnSub(void *, s32);

/* With i = arg1 & 0xFF, the entry is at arg0 + i * 0x80 + 0x18 + (arg2 & 0xFF) * 0x10. Calls the
 * function at D_8011B50C[signed byte at +0 of arg0] with (arg0, entry); then, when (halfword at
 * +0xC of arg0 >> i) & 1 is nonzero, calls the function at D_8011B524[signed byte at +0xE] with
 * (entry, word at +0x14). */
void func_80106120(StgRec *arg0, s32 arg1, s32 arg2) {
    s32 i;
    u8 *sub;

    i = arg1 & 0xFF;
    sub = (u8 *)arg0 + (((u32)i << 7) + 0x18) + ((arg2 & 0xFF) << 4); /* PS1-layout */
    PS1_FN(StgFn2, D_8011B50C[*(s8 *)arg0])(arg0, (s32 *)sub);
    if ((*(u16 *)((u8 *)arg0 + 0xC) /* PS1-layout */ >> i) & 1) {
        PS1_FN(StgFnSub, D_8011B524[*(s8 *)((u8 *)arg0 + 0xE) /* PS1-layout */])(sub, *(s32 *)((u8 *)arg0 + 0x14) /* PS1-layout */);
    }
}

/* Spark step on the 0x10-byte entry in arg1 (arg0 not used), r = rand(). When the byte at +4 is
 * 0, sets it to 1, halfword +6 = 0x40 - (r & 7), byte +5 = 0, halfword +8 = 0x100 - ((r >> 2) &
 * 7), and copies the three halfwords at the address in the word at +0 to +0xA, +0xC, +0xE;
 * returns. Otherwise: byte +5 += 1, signed halfword +6 -= 1, halfword +8 += 3; if the signed
 * halfword +6 is >= 0x35, halfword +0xC += 8 + ((r >> 4) & 3); halfword +0xE += 0x10 + ((r >> 6)
 * & 7); when the signed halfword +6 is 0 the byte at +4 is cleared. */
void func_801061CC(StgRec *arg0, s32 *arg1) {
    u32 temp_a0;
    u8 temp_v1;
    u8 *r;

    temp_a0 = rand();
    r = (u8 *)arg1;
    temp_v1 = *(u8 *)(r + 0x4) /* PS1-layout */;
    if (temp_v1 == 0) {
        *(u8 *)(r + 0x4) /* PS1-layout */ = temp_v1 + 1;
        *(u16 *)(r + 0x6) /* PS1-layout */ = 0x40 - (temp_a0 & 7);
        *(u8 *)(r + 0x5) /* PS1-layout */ = 0;
        *(u16 *)(r + 0x8) /* PS1-layout */ = 0x100 - ((temp_a0 >> 2) & 7);
        *(u16 *)(r + 0xA) /* PS1-layout */ = PS1_P(u16, *(u32 *)r)[0];
        *(u16 *)(r + 0xC) /* PS1-layout */ = PS1_P(u16, *(u32 *)r)[1];
        *(u16 *)(r + 0xE) /* PS1-layout */ = PS1_P(u16, *(u32 *)r)[2];
        return;
    }
    *(u8 *)(r + 0x5) /* PS1-layout */ = *(u8 *)(r + 0x5) /* PS1-layout */ + 1;
    *(s16 *)(r + 0x6) /* PS1-layout */ = *(s16 *)(r + 0x6) /* PS1-layout */ - 1;
    *(u16 *)(r + 0x8) /* PS1-layout */ = *(u16 *)(r + 0x8) /* PS1-layout */ + 3;
    if (*(s16 *)(r + 0x6) /* PS1-layout */ >= 0x35) {
        *(u16 *)(r + 0xC) /* PS1-layout */ = (u16)(*(u16 *)(r + 0xC) /* PS1-layout */ + 8) + ((temp_a0 >> 4) & 3);
    }
    *(u16 *)(r + 0xE) /* PS1-layout */ = (u16)(*(u16 *)(r + 0xE) /* PS1-layout */ + 0x10) + ((temp_a0 >> 6) & 7);
    if (*(s16 *)(r + 0x6) /* PS1-layout */ == 0) {
        *(u8 *)(r + 0x4) /* PS1-layout */ = 0;
    }
}

/* Spark step on the StgSpark in arg1 (arg0 not used), r = rand(). When phase is 0: phase++, life
 * = 0x40 - (r & 7), step = 0, f8 = 0x100 - ((r >> 2) & 7), and fA, fC, fE = x, y, z of the
 * StgPos at src; returns. Otherwise: life--, step++, f8 += 3, fA -= 0xC + (r & 7), fC -= 0xC +
 * (((s16)r >> 2) & 7), fE += 0x10 + (((s16)r >> 4) & 7); phase is cleared when life reaches 0. */
void func_801062CC(StgRec *unused, s32 *arg1) {
    u32 r;
    s16 life; /* the decremented life is held across the step increment, as in the original */

    r = rand();
    if (((StgSpark *)arg1)->phase == 0) {
        ((StgSpark *)arg1)->phase++;
        ((StgSpark *)arg1)->life = 0x40 - (r & 7);
        ((StgSpark *)arg1)->step = 0;
        ((StgSpark *)arg1)->f8 = 0x100 - ((r >> 2) & 7);
        ((StgSpark *)arg1)->fA = PS1_P(StgPos, ((StgSpark *)arg1)->src)->x;
        ((StgSpark *)arg1)->fC = PS1_P(StgPos, ((StgSpark *)arg1)->src)->y;
        ((StgSpark *)arg1)->fE = PS1_P(StgPos, ((StgSpark *)arg1)->src)->z;
        return;
    }
    life = (u16)((StgSpark *)arg1)->life - 1;
    ((StgSpark *)arg1)->step = ((StgSpark *)arg1)->step + 1;
    ((StgSpark *)arg1)->life = life;
    ((StgSpark *)arg1)->f8 = (u16)((StgSpark *)arg1)->f8 + 3;
    ((StgSpark *)arg1)->fA = (u16)((StgSpark *)arg1)->fA - 0xC - (r & 7);
    ((StgSpark *)arg1)->fC = (u16)((StgSpark *)arg1)->fC - 0xC - (((s16)r >> 2) & 7);
    ((StgSpark *)arg1)->fE = (u16)((StgSpark *)arg1)->fE + 0x10 + (((s16)r >> 4) & 7);
    if (((StgSpark *)arg1)->life == 0) {
        ((StgSpark *)arg1)->phase = 0;
    }
}

/* Spark step on the StgSpark in arg1 (arg0 not used), r = rand(). When phase is 0: phase++, life
 * = 0x40 - (r & 7), step = 0, f8 = 0x100 - ((r >> 2) & 7), and fA, fC, fE = x, y, z of the
 * StgPos at src; returns. Otherwise: life--, step++, f8 += 3, fA += 0xC + (r & 7), fC -= 0xC +
 * (((s16)r >> 2) & 7), fE += 0x10 + (((s16)r >> 4) & 7); phase is cleared when life reaches 0
 * (like func_801062CC, but fA moves up instead of down). */
void func_801063D8(StgRec *unused, s32 *arg1) {
    u32 r;
    s16 life; /* the decremented life is held across the step increment, as in the original */

    r = rand();
    if (((StgSpark *)arg1)->phase == 0) {
        ((StgSpark *)arg1)->phase++;
        ((StgSpark *)arg1)->life = 0x40 - (r & 7);
        ((StgSpark *)arg1)->step = 0;
        ((StgSpark *)arg1)->f8 = 0x100 - ((r >> 2) & 7);
        ((StgSpark *)arg1)->fA = PS1_P(StgPos, ((StgSpark *)arg1)->src)->x;
        ((StgSpark *)arg1)->fC = PS1_P(StgPos, ((StgSpark *)arg1)->src)->y;
        ((StgSpark *)arg1)->fE = PS1_P(StgPos, ((StgSpark *)arg1)->src)->z;
        return;
    }
    life = (u16)((StgSpark *)arg1)->life - 1;
    ((StgSpark *)arg1)->step = ((StgSpark *)arg1)->step + 1;
    ((StgSpark *)arg1)->life = life;
    ((StgSpark *)arg1)->f8 = (u16)((StgSpark *)arg1)->f8 + 3;
    ((StgSpark *)arg1)->fA = (u16)((StgSpark *)arg1)->fA + 0xC + (r & 7);
    ((StgSpark *)arg1)->fC = (u16)((StgSpark *)arg1)->fC - 0xC - (((s16)r >> 2) & 7);
    ((StgSpark *)arg1)->fE = (u16)((StgSpark *)arg1)->fE + 0x10 + (((s16)r >> 4) & 7);
    if (((StgSpark *)arg1)->life == 0) {
        ((StgSpark *)arg1)->phase = 0;
    }
}

/* The step of a spark of the scatter effect (the siblings func_801061CC and func_80102368; the first parameter, the owner, is not used). Phase 0 starts it: life 0x40 - (rand & 7),
 * size 0x12C minus a random 0..0x1F, and a position near its source (x + 0..0xF, y - 0..0x1F, z + 0..0x1F, from the bits of rand); later calls count the step byte up, the life down, grow
 * the size by 3 and drift the position (x + 0xA.., y - 0xA.., z + 0x2A..) until the life reaches 0, which sets the phase back to 0. */
void func_801064E4(StgRec *unused, s32 *arg1) {
    s32 r;
    s16 life; /* the decremented life is held across the step increment, as in the original */

    r = rand();
    if (((StgSpark *)arg1)->phase == 0) {
        ((StgSpark *)arg1)->phase++;
        ((StgSpark *)arg1)->life = 0x40 - (r & 7);
        ((StgSpark *)arg1)->f8 = 0x12C - (((s16)r >> 2) & 0x1F);
        ((StgSpark *)arg1)->step = 0;
        ((StgSpark *)arg1)->fA = PS1_P(StgPos, ((StgSpark *)arg1)->src)->x + (((s16)r >> 4) & 0xF);
        ((StgSpark *)arg1)->fC = PS1_P(StgPos, ((StgSpark *)arg1)->src)->y - (((s16)r >> 6) & 0x1F);
        ((StgSpark *)arg1)->fE = PS1_P(StgPos, ((StgSpark *)arg1)->src)->z + (((s16)r >> 8) & 0x1F);
        return;
    }
    life = (u16)((StgSpark *)arg1)->life - 1;
    ((StgSpark *)arg1)->step = ((StgSpark *)arg1)->step + 1;
    ((StgSpark *)arg1)->life = life;
    ((StgSpark *)arg1)->f8 = (u16)((StgSpark *)arg1)->f8 + 3;
    ((StgSpark *)arg1)->fA = (u16)((StgSpark *)arg1)->fA + 0xA + (((s16)r >> 2) & 7);
    ((StgSpark *)arg1)->fC = (u16)((StgSpark *)arg1)->fC - 0xA - (((s16)r >> 4) & 7);
    ((StgSpark *)arg1)->fE = (u16)((StgSpark *)arg1)->fE + 0x2A + (((s16)r >> 6) & 0xF);
    if (((StgSpark *)arg1)->life == 0) {
        ((StgSpark *)arg1)->phase = 0;
    }
}

/* Spark step on the 0x10-byte entry in arg1, with t = rand() taken as an s16. When the byte at
 * +4 is 0, sets it to 1, halfword +6 = 0x40 - (t & 7), byte +5 = 0, halfword +8 = 0xC8 - ((t >>
 * 2) & 0x1F), halfword +0xA = the first halfword at the address in the word at +0, +0xC = the
 * second minus ((t >> 6) & 0x1F), +0xE = the third minus ((t >> 8) & 0x1F); returns. When it is
 * 1, byte +5 += 2, halfword +6 -= 1, halfword +8 += 2, halfword +0xC = (+0xC - 2) - ((t >> 4) &
 * 7), halfword +0xE = (+0xE + 0x18) + ((t >> 6) & 0xF); if the signed halfword +6 is then 0, the
 * byte at +4 becomes 2 (and it returns) when the signed halfword at +0x12 of arg0 is >= 0xB5,
 * else 0. Other values of the byte at +4 do nothing. */
void func_80106618(StgRec *arg0, s32 *arg1) {
    s16 temp_a0;
    u8 temp_v1;
    u8 *r;

    temp_a0 = rand(); /* the asm sign-extends the random value to 16 bits (sll/sra 16) before taking bit fields */
    r = (u8 *)arg1;
    temp_v1 = *(u8 *)(r + 0x4) /* PS1-layout */;
    if (temp_v1 == 0) {
        *(u8 *)(r + 0x4) /* PS1-layout */ = temp_v1 + 1;
        *(u16 *)(r + 0x6) /* PS1-layout */ = 0x40 - (temp_a0 & 7);
        *(u8 *)(r + 0x5) /* PS1-layout */ = 0;
        *(u16 *)(r + 0x8) /* PS1-layout */ = 0xC8 - ((temp_a0 >> 2) & 0x1F);
        *(u16 *)(r + 0xA) /* PS1-layout */ = PS1_P(u16, *(u32 *)r)[0]; /* PS1-layout: the source position, three halfwords */
        *(u16 *)(r + 0xC) /* PS1-layout */ = PS1_P(u16, *(u32 *)r)[1] /* PS1-layout */ - ((temp_a0 >> 6) & 0x1F);
        *(u16 *)(r + 0xE) /* PS1-layout */ = PS1_P(u16, *(u32 *)r)[2] /* PS1-layout */ - ((temp_a0 >> 8) & 0x1F);
        return;
    }
    if (temp_v1 == 1) {
        /* read and decremented before the byte at 0x5 is stored: the original loads 0x6 first */
        u16 age = *(u16 *)(r + 0x6) /* PS1-layout */ - 1;

        *(u8 *)(r + 0x5) /* PS1-layout */ = *(u8 *)(r + 0x5) /* PS1-layout */ + 2;
        *(u16 *)(r + 0x6) /* PS1-layout */ = age;
        *(u16 *)(r + 0x8) /* PS1-layout */ = *(u16 *)(r + 0x8) /* PS1-layout */ + 2;
        /* The (u16) casts narrow the difference before the next operation and the halfword store, as the original does: without the two casts 32 listing lines and the size change. */
        *(u16 *)(r + 0xC) /* PS1-layout */ = (u16)(*(u16 *)(r + 0xC) /* PS1-layout */ - 2) - ((temp_a0 >> 4) & 7);
        *(u16 *)(r + 0xE) /* PS1-layout */ = (u16)(*(u16 *)(r + 0xE) /* PS1-layout */ + 0x18) + ((temp_a0 >> 6) & 0xF);
        if (*(s16 *)(r + 0x6) /* PS1-layout */ == 0) {
            if (*(s16 *)((u8 *)arg0 + 0x12) /* PS1-layout */ >= 0xB5) {
                *(u8 *)(r + 0x4) /* PS1-layout */ = 2;
                return;
            }
            *(u8 *)(r + 0x4) /* PS1-layout */ = 0;
        }
    }
}

/* The step of a spark (st17): the first call (phase 0) seeds it from the random word (life 0x40 minus 0..7, a start value for f8
 * and a step of 0) and copies the position of its source object; each later call ages it (life--, step += 2), grows f8 by 4,
 * lets fC drift down by 2 plus a random 0..7 and fE up by 0x18, and resets the phase to 0 when the life runs out. spark: the
 * 0x10-byte spark entry (StgSpark view). unused: the owner record, not read. */
void func_80106760(StgRec *unused, s32 *spark) {
    u32 r;
    s16 life; /* the decremented life is held across the step increment, as in func_801064E4 */

    r = rand();
    if (((StgSpark *)spark)->phase == 0) {
        ((StgSpark *)spark)->phase++;
        ((StgSpark *)spark)->life = 0x40 - (r & 7);
        ((StgSpark *)spark)->step = 0;
        ((StgSpark *)spark)->f8 = 0x50 - ((r >> 2) & 0x1F);
        ((StgSpark *)spark)->fA = PS1_P(StgPos, ((StgSpark *)spark)->src)->x;
        ((StgSpark *)spark)->fC = PS1_P(StgPos, ((StgSpark *)spark)->src)->y;
        ((StgSpark *)spark)->fE = PS1_P(StgPos, ((StgSpark *)spark)->src)->z;
        return;
    }
    life = (u16)((StgSpark *)spark)->life - 1;
    ((StgSpark *)spark)->step = ((StgSpark *)spark)->step + 2;
    ((StgSpark *)spark)->life = life;
    ((StgSpark *)spark)->f8 = (u16)((StgSpark *)spark)->f8 + 4;
    ((StgSpark *)spark)->fC = (u16)((StgSpark *)spark)->fC - 2 - ((r >> 4) & 7);
    ((StgSpark *)spark)->fE = (u16)((StgSpark *)spark)->fE + 0x18;
    if (((StgSpark *)spark)->life == 0) {
        ((StgSpark *)spark)->phase = 0;
    }
}

u32 *func_8002D464(void);
/* Fills a GPU packet for a spark particle: allocates it with func_8002D464 and writes word 1 = color - step * 0x10101, words
 * 2, 4 and 6 from fA/fC, fE and f8 of the spark and fixed words for the rest. The primitive type is not identified. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80106848(void *h, s32 color) {
    StgSpark *p = (StgSpark *)h; /* the table passes the spark entry */
    u32 *packet;
    s32 drift;

    packet = (u32 *)func_8002D464(); /* PS1-layout: the allocated packet's word slots 1..9 */
    packet[1] = color - p->step * 0x10101;
    packet[2] = (u16)p->fA | ((u32)(s32)p->fC << 16);
    drift = p->fE; /* codegen: the halfword is loaded here, ahead of the stores, to reproduce the instruction scheduling */
    packet[7] = 0x1F40;
    packet[3] = 0x3D480040;
    packet[5] = 0x4E005F;
    packet[9] = 0x1F5F;
    packet[4] = drift;
    packet[6] = (u16)p->f8; /* codegen: stored before the constant 8 to reproduce the instruction scheduling */
    packet[8] = 8;
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80105A0C", func_80106848);
#endif

extern u8 D_8011B534[];

/* A 16-byte effect entry (PS1-layout: only the fields seen). */
typedef struct {
    u8 pad00[0x4];
    u8 f04;         /* 0x04 */
    u8 f05;         /* 0x05 */
    s16 f06;        /* 0x06 */
    u16 f08;        /* 0x08 */
    u16 f0A;        /* 0x0A */
    s16 f0C;        /* 0x0C */
    s16 f0E;        /* 0x0E */
} StgGlowEnt;
PS1_LAYOUT(StgGlowEnt, 0x10);

/* Builds a packet from func_8002D464(), with id = D_8011B534[f06 >> 2]. As words it writes p[1]
 * = arg1 - (f05 * 0x10101), p[2] = f0A | (f0C << 16), p[3] = id | 0x3D480000, p[4] = f0E, p[5] =
 * (id + 0x1F) | 0x4E0000, p[6] = f08, p[7] = id | 0x1F00, p[8] = 8, p[9] = (id + 0x1F) | 0x1F00,
 * from the 16-byte entry in arg0. */
void func_801068EC(void *h, s32 arg1) {
    StgGlowEnt *arg0 = (StgGlowEnt *)h;
    u32 id;
    u32 e; /* the early load of f0E (and the store order below) is what the compiler needs to schedule as the original */
    u32 *p;

    id = D_8011B534[arg0->f06 >> 2];
    p = func_8002D464();
    p[1] = arg1 - arg0->f05 * 0x10101;
    p[2] = arg0->f0A | ((u32)arg0->f0C << 16);
    e = arg0->f0E;
    p[3] = id | 0x3D480000;
    p[5] = (id + 0x1F) | 0x4E0000;
    p[7] = id | 0x1F00;
    p[9] = (id + 0x1F) | 0x1F00;
    p[4] = e;
    p[6] = arg0->f08;
    p[8] = 8;
}

/* Same packet as func_801068EC (word writes p[1]..p[9] from the entry in arg0, via
 * func_8002D464() and D_8011B534[f06 >> 2]), but only when f04 < 2 (unsigned); otherwise does
 * nothing. */
void func_801069BC(void *h, s32 arg1) {
    StgGlowEnt *arg0 = (StgGlowEnt *)h;
    u32 id;
    u32 e;
    u32 *p;
    u32 w;

    if (arg0->f04 < 2U) {
        id = D_8011B534[arg0->f06 >> 2];
        p = func_8002D464();
        p[1] = arg1 - arg0->f05 * 0x10101;
        p[2] = arg0->f0A | ((u32)arg0->f0C << 16);
        e = arg0->f0E;
        p[3] = id | 0x3D480000;
        p[5] = (id + 0x1F) | 0x4E0000;
        p[7] = id | 0x1F00;
        p[9] = (id + 0x1F) | 0x1F00;
        p[4] = e;
        w = arg0->f08;
        p[8] = 8;
        p[6] = w;
    }
}

/* Builds a packet from func_8002D464(), with id = D_8011B534[f06 >> 2]. As words it writes p[1]
 * = arg1 - (f05 * 0x10101), p[2] = f0A | (f0C << 16), p[3] = id | 0x3D480000, p[4] = f0E, p[5] =
 * (id + 0x1F) | 0x4E0000, p[6] = f08, p[7] = id | 0x1F00, p[8] = 8, p[9] = (id + 0x1F) | 0x1F00
 * (same body as func_801068EC). */
void func_80106AA0(void *h, s32 arg1) {
    StgGlowEnt *arg0 = (StgGlowEnt *)h;
    u32 id;
    u32 e;
    u32 *p;
    u32 w;

    id = D_8011B534[arg0->f06 >> 2];
    p = func_8002D464();
    p[1] = arg1 - arg0->f05 * 0x10101;
    p[2] = arg0->f0A | ((u32)arg0->f0C << 16);
    e = arg0->f0E;
    p[3] = id | 0x3D480000;
    p[5] = (id + 0x1F) | 0x4E0000;
    p[7] = id | 0x1F00;
    p[9] = (id + 0x1F) | 0x1F00;
    p[4] = e;
    w = arg0->f08;
    p[8] = 8;
    p[6] = w;
}
