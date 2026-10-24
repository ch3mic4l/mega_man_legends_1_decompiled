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
void func_8010093C(StgRec *arg0);
void func_80101D04(StgRec89 *arg0, s32 arg1);
extern u32 D_8011AF14[];
void func_80101D10(StgRec *arg0);
extern u32 D_8011B028[];
void func_80102FD8(StgRec *arg0);
void func_801052F8(StgRec *arg0);
void func_8010532C(u8 *arg0);
extern u32 D_8011B0AC[];
void func_8010534C(StgRec *arg0);
void func_801054D0(ObjHdr *h);
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80105A0C", func_80105A0C);

void func_80105CF8(StgRec *arg0, s32 arg1) {
    *(s16 *)((u8 *)arg0 + 0x94) = (s16)(arg1 & 0x3FF); /* PS1-layout */
}

extern u32 D_8011B4FC[];
void func_80105D04(StgRec *arg0) {
    PS1_FN(StgFn2, D_8011B4FC[arg0->f03])(arg0, (s32 *)((u8 *)arg0 + 0x88) /* PS1-layout: the sub-record that starts at f88 */);
}

void func_80106120(StgRec *arg0, s32 arg1, s32 arg2);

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

void func_80106760(StgRec *unused, s32 *arg1) {
    u32 r;

    r = rand();
    if (((StgSpark *)arg1)->phase == 0) {
        ((StgSpark *)arg1)->phase++;
        ((StgSpark *)arg1)->life = 0x40 - (r & 7);
        ((StgSpark *)arg1)->step = 0;
        ((StgSpark *)arg1)->f8 = 0x50 - ((r >> 2) & 0x1F);
        ((StgSpark *)arg1)->fA = PS1_P(StgPos, ((StgSpark *)arg1)->src)->x;
        ((StgSpark *)arg1)->fC = PS1_P(StgPos, ((StgSpark *)arg1)->src)->y;
        ((StgSpark *)arg1)->fE = PS1_P(StgPos, ((StgSpark *)arg1)->src)->z;
        return;
    }
    ((StgSpark *)arg1)->step = ((StgSpark *)arg1)->step + 2;
    ((StgSpark *)arg1)->life = (u16)((StgSpark *)arg1)->life - 1;
    ((StgSpark *)arg1)->f8 = (u16)((StgSpark *)arg1)->f8 + 4;
    ((StgSpark *)arg1)->fC = (u16)((StgSpark *)arg1)->fC - 2 - ((r >> 4) & 7);
    ((StgSpark *)arg1)->fE = (u16)((StgSpark *)arg1)->fE + 0x18;
    if (((StgSpark *)arg1)->life == 0) {
        ((StgSpark *)arg1)->phase = 0;
    }
}

u32 *func_8002D464(void);
void func_80106848(void *h, s32 arg1) {
    StgSpark *p = (StgSpark *)h; /* the table passes the spark entry */
    u32 *packet;
    s32 drift;

    packet = (u32 *)func_8002D464(); /* PS1-layout: the allocated packet's word slots 1..9 */
    packet[1] = arg1 - p->step * 0x10101;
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
