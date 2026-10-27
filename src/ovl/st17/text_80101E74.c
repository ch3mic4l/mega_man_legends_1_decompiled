#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "psyq/libc.h"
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
void func_80101D04(StgRec89 *arg0, s32 arg1);
extern u32 D_8011AF14[];
void func_80101D10(ObjHdr *arg0);
void func_801022BC(u8 *arg0, s32 arg1, s32 arg2);
void func_80101E74(StgRec *rec, s32 *tab) { /* the table's type; the bytes are read through byte views */
    u8 *arg0 = (u8 *)rec;
    u8 *arg1 = (u8 *)tab;
    u8 i; /* matching: byte-sized i, j and n, like func_801021F4; asm: `andi v0,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 j; /* asm: `andi v0,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 n;
    u8 on; /* matching: byte-sized flag; widening it to u32 or s32 changes 5 lines of the listing and shrinks the function from 452 to 448 bytes */
    u8 *e;

    on = 0;
    for (i = 0; i < 6; i++) {
        arg1[0] = (i < 3) ? 1 : 2; /* PS1-layout */
        switch (i) {
        case 0:
            on = arg0[0xC] & 1; /* PS1-layout */
            break;
        case 1:
            on = (arg0[0xC] >> 1) & 1; /* PS1-layout */
            break;
        case 2:
            on = (arg0[0xC] >> 2) & 1; /* PS1-layout */
            break;
        case 3:
            on = arg0[0xD] & 1; /* PS1-layout */
            break;
        case 4:
            on = (arg0[0xD] >> 1) & 1; /* PS1-layout */
            break;
        case 5:
            on = (arg0[0xD] >> 2) & 1; /* PS1-layout */
            break;
        }
        if (on) {
            n = (arg1 + i)[4] >> 3; /* PS1-layout */
            for (j = 0; j < n; j++) {
                func_801022BC(arg1, i, j);
            }
            if ((arg1 + i)[4] < 0x40) { /* PS1-layout */
                (arg1 + i)[4]++;
            }
        } else if ((arg1 + i)[4] >= 8) { /* PS1-layout */
            (arg1 + i)[4] = 7;
            for (j = 0; j < 8; j++) {
                e = arg1 + (((u32)i << 7) + 0x14) + ((u32)j << 4); /* PS1-layout */
                e[4] = 0; /* PS1-layout */
                e[5] = 0; /* PS1-layout */
                *(u16 *)(e + 6) = 0; /* PS1-layout */
            }
        }
    }
}

void func_80102038(StgRec *arg0, s32 *arg1) { /* the table's type; the bytes are read through byte views */
    u8 i; /* matching: byte-sized i, j and n, like func_801021F4; asm: `andi v1,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 j; /* asm: `andi v1,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 n;
    u8 on; /* matching: byte-sized flag; widening it to u32 or s32 changes 31 lines of the listing and shrinks the function from 444 to 440 bytes */
    u8 *e;

    on = 0;
    for (i = 0; i < ((u8 *)arg1)[3]; i++) { /* PS1-layout */
        switch (i) {
        case 0:
            on = ((u8 *)arg0)[0xC] & 1; /* PS1-layout */
            break;
        case 1:
            on = (((u8 *)arg0)[0xC] >> 1) & 1; /* PS1-layout */
            break;
        case 2:
            on = (((u8 *)arg0)[0xC] >> 2) & 1; /* PS1-layout */
            break;
        case 3:
            on = (((u8 *)arg0)[0xC] >> 3) & 1; /* PS1-layout */
            break;
        case 4:
            on = (((u8 *)arg0)[0xC] >> 4) & 1; /* PS1-layout */
            break;
        case 5:
            on = (((u8 *)arg0)[0xC] >> 5) & 1; /* PS1-layout */
            break;
        }
        if (on) {
            n = (((u8 *)arg1) + i)[4] >> 3; /* PS1-layout */
            for (j = 0; j < n; j++) {
                func_801022BC(((u8 *)arg1), i, j);
            }
            if ((((u8 *)arg1) + i)[4] < 0x40) { /* PS1-layout */
                (((u8 *)arg1) + i)[4]++;
            }
        } else if ((((u8 *)arg1) + i)[4] >= 8) { /* PS1-layout */
            (((u8 *)arg1) + i)[4] = 7;
            for (j = 0; j < 8; j++) {
                e = ((u8 *)arg1) + (((u32)i << 7) + 0x14) + ((u32)j << 4); /* PS1-layout */
                e[4] = 0; /* PS1-layout */
                e[5] = 0; /* PS1-layout */
                *(u16 *)(e + 6) = 0; /* PS1-layout */
            }
        }
    }
}

void func_801021F4(StgRec *arg0, s32 *arg1) { /* the table's type; the bytes are read through byte views */
    u8 i; /* matching: byte-sized i, j and n (widening i/j changes 39 listing lines and the size, widening n five); asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 j; /* asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 n;

    for (i = 0; i < 6; i++) {
        n = ((u8 *)arg1 + i)[4] >> 3; /* PS1-layout */
        for (j = 0; j < n; j++) {
            func_801022BC((u8 *)arg1, i, j);
        }
        if (((u8 *)arg1 + i)[4] < 0x40) { /* PS1-layout */
            ((u8 *)arg1 + i)[4]++;
        }
    }
    arg1[3]++;
}

typedef void StgTextFnA(u8 *, u8 *);
typedef void StgTextFnB(u8 *, s32);
extern u32 D_8011AF24[];
extern u32 D_8011AF38[];

/* Calls D_8011AF24[arg0 byte 0](arg0, entry), entry = arg0 + 0x14 + (arg1 & 0xFF) * 0x80 + (arg2 & 0xFF) * 0x10. If arg0 byte 1 has the mask (1 << (arg1 & 0xFF)) set, also calls D_8011AF38[arg0 byte +0xB](entry, word at arg0 + 0x10). */
void func_801022BC(u8 *arg0, s32 arg1, s32 arg2) {
    s32 temp_s0;
    u8 *temp_s2;

    temp_s0 = arg1 & 0xFF;
    temp_s2 = arg0 + (((u32)temp_s0 << 7) + 0x14) + ((arg2 & 0xFF) << 4); /* PS1-layout */
    PS1_FN(StgTextFnA, D_8011AF24[*(s8 *)arg0])(arg0, temp_s2);
    if ((arg0[1] >> temp_s0) & 1) {
        PS1_FN(StgTextFnB, D_8011AF38[*(s8 *)(arg0 + 0xB)])(temp_s2, *(s32 *)(arg0 + 0x10)); /* PS1-layout */
    }
}

/* Spark update (arg1 = spark entry, one rand() per call). Phase 0: phase++, life = 0x40 - (r & 7), f8 = 0x40 - 0..7, step = 0, fA, fC, fE = source pos x, y, z, with x and z each lowered by 0..0x1F.
 * Otherwise: step += 2, life--, f8 += 2, fC -= 8 + (r & 7), fE += 0x10 + 0..7; life 0 sets phase back to 0. */
void func_80102368(u8 *arg0, u8 *arg1) {
    s32 r;
    s32 t;

    r = rand();
    if (((StgSpark *)arg1)->phase == 0) {
        ((StgSpark *)arg1)->phase++;
        t = (s32)((u32)r << 0x10);
        ((StgSpark *)arg1)->life = 0x40 - (r & 7);
        ((StgSpark *)arg1)->f8 = 0x40 - ((t >> 0x12) & 7);
        ((StgSpark *)arg1)->step = 0;
        ((StgSpark *)arg1)->fA = PS1_P(StgPos, ((StgSpark *)arg1)->src)->x - ((t >> 0x14) & 0x1F);
        ((StgSpark *)arg1)->fC = PS1_P(StgPos, ((StgSpark *)arg1)->src)->y;
        ((StgSpark *)arg1)->fE = PS1_P(StgPos, ((StgSpark *)arg1)->src)->z - ((t >> 0x16) & 0x1F);
        return;
    }
    ((StgSpark *)arg1)->step += 2;
    ((StgSpark *)arg1)->life--;
    ((StgSpark *)arg1)->f8 += 2;
    ((StgSpark *)arg1)->fC = ((StgSpark *)arg1)->fC - (8 + (r & 7));
    ((StgSpark *)arg1)->fE = ((StgSpark *)arg1)->fE + 0x10 + (((u32)r >> 2) & 7);
    if (((StgSpark *)arg1)->life == 0) {
        ((StgSpark *)arg1)->phase = 0;
    }
}

/* Spark update (arg1 = spark entry, one rand() per call). Phase 0: phase++, life = 0x40 - (r & 7), f8 = 0xC4 - 0..7, step = 0, fA, fC, fE = source pos x, y, z, with x and z each lowered by 0..0x3F.
 * Otherwise: step++, life--, f8 += 3, fA -= 0xC + (r & 7), fC -= 0xC + 0..7, fE += 0x10 + 0..7; life 0 sets phase back to 0. */
void func_80102470(u8 *arg0, u8 *arg1) {
    s32 r;

    r = rand();
    if (((StgSpark *)arg1)->phase == 0) {
        ((StgSpark *)arg1)->phase++;
        ((StgSpark *)arg1)->life = 0x40 - (r & 7);
        ((StgSpark *)arg1)->f8 = 0xC4 - (((s16)r >> 1) & 7);
        ((StgSpark *)arg1)->step = 0;
        ((StgSpark *)arg1)->fA = PS1_P(StgPos, ((StgSpark *)arg1)->src)->x - (((s16)r >> 2) & 0x3F);
        ((StgSpark *)arg1)->fC = PS1_P(StgPos, ((StgSpark *)arg1)->src)->y;
        ((StgSpark *)arg1)->fE = PS1_P(StgPos, ((StgSpark *)arg1)->src)->z - (((s16)r >> 4) & 0x3F);
        return;
    }
    ((StgSpark *)arg1)->step += 1;
    ((StgSpark *)arg1)->life -= 1;
    ((StgSpark *)arg1)->life = ((StgSpark *)arg1)->life; /* the original reloads and stores life again here; without this the lhu/lbu of life and step swap order */
    ((StgSpark *)arg1)->f8 += 3;
    ((StgSpark *)arg1)->fA -= 0xC + (r & 7);
    ((StgSpark *)arg1)->fC -= 0xC + (((s16)r >> 2) & 7);
    ((StgSpark *)arg1)->fE += 0x10 + (((s16)r >> 4) & 7);
    if (((StgSpark *)arg1)->life == 0) {
        ((StgSpark *)arg1)->phase = 0;
    }
}

/* The step of a spark of the scatter effect (sibling of func_80102368 and func_801064E4; the first parameter, the owner, is not used). Phase 0 starts it: life 0x40 - (rand & 7),
 * size 0xC4 minus a random 0..7, and a position near its source (x + 0..0x3F, y, z - 0..0x3F, from the bits of rand); later calls count the step byte up, the life down, grow
 * the size by 3 and drift the position (x + 0xC.., y - 0xC.., z + 0x10..) until the life reaches 0, which sets the phase back to 0. */
void func_80102598(u8 *arg0, u8 *arg1) {
    s32 r;
    s16 life; /* the decremented life is held across the step increment, as in the original; an s32 local changes 1 line */

    r = rand();
    if (((StgSpark *)arg1)->phase == 0) {
        ((StgSpark *)arg1)->phase++;
        ((StgSpark *)arg1)->life = 0x40 - (r & 7);
        ((StgSpark *)arg1)->f8 = 0xC4 - (((s16)r >> 2) & 7);
        ((StgSpark *)arg1)->step = 0;
        ((StgSpark *)arg1)->fA = PS1_P(StgPos, ((StgSpark *)arg1)->src)->x + (((s16)r >> 4) & 0x3F);
        ((StgSpark *)arg1)->fC = PS1_P(StgPos, ((StgSpark *)arg1)->src)->y;
        ((StgSpark *)arg1)->fE = PS1_P(StgPos, ((StgSpark *)arg1)->src)->z - (((s16)r >> 6) & 0x3F);
        return;
    }
    ((StgSpark *)arg1)->step += 1;
    life = ((StgSpark *)arg1)->life;
    life -= 1;
    ((StgSpark *)arg1)->life = life;
    ((StgSpark *)arg1)->f8 += 3;
    ((StgSpark *)arg1)->fA += 0xC + (r & 7);
    ((StgSpark *)arg1)->fC -= 0xC + (((s16)r >> 2) & 7);
    ((StgSpark *)arg1)->fE += 0x10 + (((s16)r >> 4) & 7);
    if (((StgSpark *)arg1)->life == 0) {
        ((StgSpark *)arg1)->phase = 0;
    }
}

/* Spark update (arg1 = spark entry, one rand() per call); the same phase 0 as func_80102368 (life = 0x40 - (r & 7), f8 = 0x40 - 0..7, x and z lowered by 0..0x1F).
 * Otherwise: step += 2, life--, f8 += 2, fC -= 8 + (r & 7), fE unchanged; life 0 sets phase back to 0. */
void func_801026C0(u8 *arg0, u8 *arg1) {
    /* codegen: the spark pointer is re-formed at each access and the decrement goes through a u16 local, which keeps it in the parameter register */
    u32 r;
    s32 r16;

    r = rand();
    if (((StgSpark *)arg1)->phase == 0) {
        ((StgSpark *)arg1)->phase = ((StgSpark *)arg1)->phase + 1;
        ((StgSpark *)arg1)->life = 0x40 - (r & 7);
        r16 = r << 16;
        ((StgSpark *)arg1)->f8 = 0x40 - ((r16 >> 18) & 7);
        ((StgSpark *)arg1)->step = 0;
        ((StgSpark *)arg1)->fA = PS1_P(StgPos, ((StgSpark *)arg1)->src)->x - ((r16 >> 20) & 0x1F);
        ((StgSpark *)arg1)->fC = PS1_P(StgPos, ((StgSpark *)arg1)->src)->y;
        ((StgSpark *)arg1)->fE = PS1_P(StgPos, ((StgSpark *)arg1)->src)->z - ((r16 >> 22) & 0x1F);
        return;
    }
    ((StgSpark *)arg1)->step = ((StgSpark *)arg1)->step + 2;
    ((StgSpark *)arg1)->life = ((StgSpark *)arg1)->life - 1;
    ((StgSpark *)arg1)->f8 = ((StgSpark *)arg1)->f8 + 2;
    ((StgSpark *)arg1)->fC = (((StgSpark *)arg1)->fC - 8) - (r & 7);
    if (((StgSpark *)arg1)->life == 0) {
        ((StgSpark *)arg1)->phase = 0;
    }
}

/* Spark update (arg1 = spark entry, one rand() per call). Phase 0: phase++, life = 0x40 - (r & 3), f8 = 7 - 0..1, step = 0, fA, fC, fE = source pos x, y, z, each lowered by 0..3.
 * Phase 1: step++, life--, fC--; when life reaches 0, phase = 2 if the word at arg0 + 0xC is >= 0x12D, else 0. */
void func_801027B0(u8 *a, u8 *h) {
    StgRec *arg0 = (StgRec *)a;
    StgSpark *arg1 = (StgSpark *)h;
    s32 r;
    s32 t;

    r = rand();
    if (arg1->phase == 0) {
        arg1->phase++;
        arg1->life = 0x40 - (r & 3);
        t = (s32)((u32)r << 0x10);
        arg1->f8 = 7 - ((t >> 0x12) & 1);
        arg1->step = 0;
        arg1->fA = PS1_P(StgPos, arg1->src)->x - ((t >> 0x14) & 3);
        arg1->fC = PS1_P(StgPos, arg1->src)->y - ((t >> 0x16) & 3);
        arg1->fE = PS1_P(StgPos, arg1->src)->z - ((t >> 0x18) & 3);
    } else if (arg1->phase == 1) {
        arg1->step++;
        arg1->life = arg1->life - 1; /* written out: `life--` keeps the value in a register instead of reloading it for the test */
        arg1->fC = arg1->fC - 1;
        if (arg1->life == 0) {
            if (*(s32 *)((u8 *)arg0 + 0xC) /* PS1-layout */ >= 0x12D) {
                arg1->phase = 2;
            } else {
                arg1->phase = 0;
            }
        }
    }
}

u32 *func_8002D464(void);
/* Fills a GPU packet for a spark particle: allocates it with func_8002D464 and writes word 1 = color - step * 0x10101, words
 * 2, 4 and 6 from fA/fC, fE and f8 of the spark and fixed words for the rest. The primitive type is not identified. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_801028D0(u8 *h, s32 color) {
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
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101E74", func_801028D0);
#endif

extern u8 D_8011AF44[];

/* Fills a packet from func_8002D464(): word 1 = arg1 - step * 0x10101, 2 = fA | fC << 16, 3 = id | 0x3D480000, 4 = fE, 5 = (id + 0x1F) | 0x4E0000, 6 = f8, 7 = id | 0x1F00, 8 = 8, 9 = (id + 0x1F) | 0x1F00; id = D_8011AF44[life >> 2]. */
void func_80102974(u8 *h, s32 arg1) {
    StgSpark *p = (StgSpark *)h; /* the table passes the spark entry */
    u32 id;
    u32 e;
    u32 *packet;
    u32 w;

    id = D_8011AF44[p->life >> 2];
    packet = (u32 *)func_8002D464(); /* PS1-layout: the allocated packet's word slots 1..9 */
    packet[1] = arg1 - p->step * 0x10101;
    packet[2] = (u16)p->fA | ((u32)(s32)p->fC << 16);
    e = p->fE;
    packet[3] = id | 0x3D480000;
    packet[5] = (id + 0x1F) | 0x4E0000;
    packet[7] = id | 0x1F00;
    packet[9] = (id + 0x1F) | 0x1F00;
    packet[4] = e;
    w = (u16)p->f8;
    packet[8] = 8;
    packet[6] = w;
}

/* As func_80102974 (word 5 = (id + 0x1F) | 0x2E0000), but only while phase < 2. */
void func_80102A44(u8 *h, s32 arg1) {
    StgSpark *p = (StgSpark *)h; /* the table passes the spark entry */
    u32 id;
    u32 e;
    u32 *packet;
    u32 w;

    if (p->phase < 2) {
        id = D_8011AF44[p->life >> 2];
        packet = (u32 *)func_8002D464(); /* PS1-layout: the allocated packet's word slots 1..9 */
        packet[1] = arg1 - p->step * 0x10101;
        packet[2] = (u16)p->fA | ((u32)(s32)p->fC << 16);
        e = p->fE;
        packet[3] = id | 0x3D480000;
        packet[5] = (id + 0x1F) | 0x2E0000;
        packet[7] = id | 0x1F00;
        packet[9] = (id + 0x1F) | 0x1F00;
        packet[4] = e;
        w = (u16)p->f8; /* codegen: the unsigned halfword read (lhu); without the cast one line of the listing differs, as in func_80102974 */
        packet[8] = 8;
        packet[6] = w;
    }
}

void func_8002F9C4(u8 *, u8 *);
void func_80032304(u8 *, s32, s32);
extern u8 D_800C4C48[];

/* State handler. Copies pos, fix, rot to pos2, fix2, rot2 and fAC to fAD, then switches on f08 (scene byte +7 is tested).
 * 0: f03 = 1, f00 |= 2, func_8002F9C4(rec, rec + 3), f158/f15C/f15E = 0x02000200/0x200/0x4210, fAD = 0xFF, f78 = 0, fAC = 0, f58 = -0x13F, f08++.
 * 1: scene byte +7 == 1: f08++. 2: f58 += 0x3F; byte == 2: f08++. 3: f58 = 0x1F4; byte == 3: f08++. 4: f58 -= 0xAB; byte == 4: f08++.
 * 5: f03 = 0, func_8002F9C4(rec, rec + 3), f158/f15C/f15E as in 0, f78 = 0, fAC = 0, fAD = 0xFF, f08++, then falls into 6: f58 -= 0xAB.
 * Finally if fAC != fAD, func_80032304(rec, fAC, 0), else func_80032538(rec); then func_800334C4(rec). */
void func_80102B28(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *sc;
    u8 a;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    sc = D_800C4C48;
    arg0->fAD = arg0->fAC;
    switch (arg0->f08) {
    case 0:
        arg0->f03 = 1;
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3); /* PS1-layout */
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: the word over f15C and f15E, then f15E is stored on top; both stores stay for the match, one final word store changes the code */
        arg0->f15E = 0x4210;
        arg0->fAD = 0xFF;
        arg0->f78 = 0;
        arg0->fAC = 0;
        arg0->f58 = -0x13F;
        arg0->f08 += 1;
        break;
    case 1:
        if (sc[7] == 1) { /* PS1-layout: scene byte +7 */
            arg0->f08 += 1;
        }
        break;
    case 2:
        arg0->f58 += 0x3F;
        if (sc[7] == 2) { /* PS1-layout: scene byte +7 */
            arg0->f08 += 1;
        }
        break;
    case 3:
        arg0->f58 = 0x1F4;
        if (sc[7] == 3) { /* PS1-layout: scene byte +7 */
            arg0->f08 += 1;
        }
        break;
    case 4:
        arg0->f58 -= 0xAB;
        if (sc[7] == 4) { /* PS1-layout: scene byte +7 */
            arg0->f08 += 1;
        }
        break;
    case 5:
        arg0->f03 = 0;
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3); /* PS1-layout */
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: the word over f15C and f15E, then f15E is stored on top; both stores stay for the match, one final word store changes the code */
        arg0->f15E = 0x4210;
        arg0->f78 = 0;
        arg0->fAC = 0;
        arg0->fAD = 0xFF;
        arg0->f08 += 1;
    /* fall through */
    case 6:
        arg0->f58 -= 0xAB;
        break;
    }
    a = arg0->fAC;
    if (a != arg0->fAD) {
        func_80032304((u8 *)arg0, a, 0);
    } else {
        func_80032538(arg0);
    }
    func_800334C4((u8 *)arg0);
}
