#include "common.h"
#include "ps1ptr.h"
#include "vararg.h"
#include "debugtext.h"
#include "objhdr.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "psyq/libetc.h"
#include "gte.h"
#include "playerpos.h"
#include "bearing.h"
#include "meshdraw.h"
#include "scene.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "actorhit.h"
#include "gamehelpers.h"
#include "cdqueue.h"
#include "stgreq_ids.h"
#include "stgmodel.h"

/* DATA-OK: code, not data. The hex literals here are field offsets, scratchpad addresses, masks and GTE register numbers; the unit passed the
 * hygiene check's 1024-literal limit as more of its functions became C. */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the boot-rung RAM compare (M7) is pending. */
/* Matching stopped at 23 differing lines (register assignment of bank/stage and a shared address of D_800C1B78, docs/hard.md). */
/* The part of Game_work (PS1-layout, 0x210 bytes) this routine touches. */
typedef struct {
    u8 pad0[0x50];
    u8 b50;
    u8 pad51[0x11];
    u16 s62;
    u8 b64;
    u8 b65;
    u8 pad66[0x10E];
    u32 tbl[16]; /* 0x174 */
    u8 pad1B4[0x5C];
} StepWork;
PS1_LAYOUT(StepWork, 0x210);

typedef void StepFn(void);
extern s8 Game_stage[]; /* one byte; incomplete array keeps absolute addressing */
extern u8 D_800C1B92[]; /* inside Game_work (+0x82) */
extern s16 D_800C1B78[]; /* the loaded sound-bank id */
extern s16 D_800C1B7A[]; /* the second id */
extern StepWork D_800C1B10; /* Game_work */
extern u16 D_800896D4[]; /* per stage */
extern u32 D_800893BC[]; /* per stage: PS1 address of an s16 array (bank id, then one id per entry point) */
extern u32 D_80089714[]; /* per stage: PS1 code address of the stage's step */
void func_8001F740(void);
void func_80019F94(u16 arg0);
void func_800177CC(void *first, void *last);
void func_8001D888(s32 arg0);
void func_8003A3B4(void);
void func_8003AD14(void);
void func_8001D928(s32 arg0);
void func_80017944(void);

/* The stage main step: run the stage's set-up, load its sound bank when it changed, call the stage's step, then count
 * the frame and clear the eight-word table in Game_work. */
s32 func_8001F23C(void) {
    s32 stage = Game_stage[0];
    s32 entry = D_800C1B61[0];
    s16 *bank;
    s32 id, snd, i;
    StepWork *w = &D_800C1B10;

    func_8001F740();
    func_80019F94(D_800896D4[stage]);
    bank = PS1_P(s16, D_800893BC[stage]);
    id = bank[0];
    if (D_800C1B78[0] != id) {
        D_800C1B78[0] = id;
        func_800177CC(MEMMAP_PTR(STAGE_CLEAR_FIRST), MEMMAP_PTR(STAGE_CLEAR_LAST));
        Cd_enqueue_6(id);
        snd = bank[entry + 1];
        D_800C1B7A[0] = snd;
        if (snd >= 0) {
            Cd_enqueue_6(snd);
        }
        func_8001D888(0);
        func_8003A3B4();
        func_8003AD14();
    }
    PS1_FN(StepFn, D_80089714[stage])();
    func_8001D928(D_800C1B92[0] & 1);
    w->s62++;
    if ((u32)(w->b50 - 5) >= 2 && (s8)w->b50 != 0xF) {
        w->b65 = 1;
        w->b64 = 1;
    }
    for (i = 7; i >= 0; i--) {
        w->tbl[i] = 0;
    }
    func_80017944();
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F23C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern s8 D_800C356C[]; /* beyond the gp window: an incomplete array only so the NON_MATCHING build links */
extern u8 D_800C4C48[];
extern u32 D_80089790[]; /* per stage: PS1 code address of the stage's step */
void func_8002EE90(s32 a, s32 b);
void func_80031AA4(void);
void func_8002CFA4(void);
void func_80051B40(void);
void func_80033EBC(void);
void func_800629E0(void);
void func_800179FC(void);

/* The stage main step of the second kind (as func_8001F23C, without the frame counters): unless D_800C356C is -1 it queues the stage's
 * second sound id (the entry's, when it is not negative and changed), runs func_8001F5E4, func_8001D888(0), func_8002EE90(0x3FE, 0x80) and
 * func_80031AA4, then calls the stage's step, tidies the player's flags (while no transition runs) and bytes +0x170/+0x171 from +0x172/+0x173
 * by the mode byte at +0x44E, runs the per-frame calls and returns 0. */
s32 func_8001F3C8(void) {
    s32 stage = Game_stage[0];
    s32 entry = D_800C1B61[0];
    u8 *p = D_800B51B0;
    s32 snd;

    func_8001F740();
    if (D_800C356C[0] != -1) {
        snd = PS1_P(s16, D_800893BC[stage])[entry + 1];
        if (snd >= 0 && D_800C1B7A[0] != snd) {
            Cd_enqueue_6(snd);
            D_800C1B7A[0] = snd;
        }
        func_8001F5E4();
        func_8001D888(0);
        func_8002EE90(0x3FE, 0x80);
        func_80031AA4();
    }
    PS1_FN(StepFn, D_80089790[stage])();
    if (D_800C4C48[0] == 0) {
        s32 skip = D_800C356C[0] == -1;

        *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 0;
        if (!skip) {
            *(s32 *)(p + 8) = 0; /* PS1-layout */
            p[0xBD] &= 0xBF;
        }
    }
    if ((s8)p[0x44E] >= 0) {
        if ((s8)p[0x44E] != 0) {
            p[0x170] = ((s8)p[0x44F] != 0) ? p[0x172] : 0;
            p[0x171] = p[0x173];
        } else {
            p[0x170] = 0;
            p[0x171] = 0;
        }
    }
    func_8002CFA4();
    func_80051B40();
    func_80033EBC();
    func_800629E0();
    func_800179FC();
    ((u8 *)&D_800C1B10)[0x7E] = 0; /* PS1-layout */
    func_8001DCD0(0x1FF);
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F3C8);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F580);

extern s8 D_800B531A[], D_800B5322[]; /* Player_work bytes (outside the gp window: []) */
extern u8 D_800B531B[];
extern s16 D_80089200[], D_80089204[], D_80089208[]; /* sound ids by a Player_work setting */
extern s16 D_800C1B80[], D_800C1B82[], D_800C1B84[];  /* the id last requested for each of the three */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_8001F5E4.c (pc_functest); the title-rung RAM compare (M7) is pending.
 * Matching stopped at 17 differing lines (212 vs 224 bytes); every object is outside the -G32 gp window, so the [] ruling applies
 * anyway. */
/* Keeps three sound ids in step with the player's settings (the bytes at D_800B531A, D_800B531B (halved) and D_800B5322, the last only
 * from 2 on): when the id the setting selects differs from the one last requested, remembers it and queues it with Cd_enqueue_6. */
void func_8001F5E4(void) {
    s32 id;

    id = D_80089200[D_800B531A[0]];
    if (D_800C1B80[0] != id) {
        D_800C1B80[0] = id;
        Cd_enqueue_6(id);
    }
    id = D_80089204[(s8)D_800B531B[0] >> 1];
    if (D_800C1B82[0] != id) {
        D_800C1B82[0] = id;
        Cd_enqueue_6(id);
    }
    if (D_800B5322[0] >= 2) {
        id = D_80089208[D_800B5322[0]];
        if (D_800C1B84[0] != id) {
            D_800C1B84[0] = id;
            Cd_enqueue_6(id);
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F5E4);
#endif

extern s16 D_800C1B78[]; /* the loaded sound-bank id */
extern s16 D_800C1B7A[]; /* the second id */
extern u32 D_800893BC[]; /* per stage: PS1 address of an s16 array (bank id, then one id per entry point) */

/* Queues the request's sound file: the bank id of the table D_800893BC[D_800C356E] when it is not the loaded one (D_800C1B78), else the entry's
 * id (+1 + D_800C356F) when it is not negative and not the second id loaded (D_800C1B7A). */
void func_8001F6C4(void) {
    s16 *tab = PS1_P(s16, D_800893BC[((u8 *)D_800C356E)[0]]); /* PS1-layout: unsigned view (lbu) of the signed request byte */
    s32 id = tab[0];
    s32 entry = ((u8 *)D_800C356F)[0]; /* PS1-layout: unsigned view of the entry byte */

    if (D_800C1B78[0] == id) {
        id = tab[entry + 1];
        if (id < 0 || D_800C1B7A[0] == id) {
            return;
        }
    }
    Cd_enqueue_7_file(id);
}

typedef void StageFn(void);
extern s8 Game_stage[]; /* one byte; incomplete array keeps absolute addressing */
extern u32 D_8008980C[]; /* per stage: PS1 code address of the stage's routine */
void func_8001F798(s32 stage);

void func_8001F740(void) {
    func_8001F798(Game_stage[0]);
    PS1_FN(StageFn, D_8008980C[Game_stage[0]])();
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_8001F798.c
 * (pc_functest: all 64 stages, signed counts, KSEG1, the smear, and copies onto the stage's own entry: the source, destination and count words
 * are re-read per element like the asm does). */
/* Matching stopped on the loop shape and an 8-byte frame (docs/hard.md). */
typedef struct {
    s32 count; /* halfwords to copy */
    u32 src;   /* PS1 address */
    u32 dst;   /* PS1 address */
} StageCopy;
PS1_LAYOUT(StageCopy, 12);
extern StageCopy D_80089248[]; /* per stage */

/* Copy the stage's list of halfwords from its source to its destination. */
void func_8001F798(s32 stage) {
    StageCopy *c = &D_80089248[stage];
    s32 i;

    /* like the asm, the source and destination words are loaded again for every element, before the halfword is read and stored; the count after */
    for (i = 0; i < c->count; i++) {
        u16 *src = PS1_P(u16, c->src);
        u16 *dst = PS1_P(u16, c->dst);

        dst[i] = src[i];
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F798);
#endif
/* ObjCall handlers (D_80089820 / D_80089858 entries); the argument is unused. */
void func_8001F820(ObjHdr *h) {
}

extern s8 D_800C1B62[]; /* inside Game_work (+0x52); unsized so it is not addressed through $gp */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_8001F828.c (pc_functest). The match attempt (45 min plus 12 min of the
 * permuter, docs/hard.md) stopped at 18 differing lines and 172 of 180 bytes: the original lays the 0x32 stores and the three arms (0x36, 0x34, 0x35,
 * the last shared by the negative values and by 6 and up) out in a different order. */
extern s16 D_800981BC, D_800981BE, D_800981C0, D_800981C2; /* four consecutive halfwords of the table the stage's object reads */
/* Picks the table values by the Game_work byte at +0x52 (signed): 0 stores 0x32 or, with scenario flag 0xC clear, 0x31 in the first halfword and
 * leaves the other three; 1 stores 0x32 and 0x36 in the three; 2..5 0x32 and 0x34; anything else (negative, 6 and up) 0x32 and 0x35. */
void func_8001F828(void) {
    s16 v;

    if (D_800C1B62[0] == 1) {
        D_800981BC = 0x32;
        v = 0x36;
    } else if (D_800C1B62[0] < 2) {
        if (D_800C1B62[0] == 0) {
            D_800981BC = func_8001DA58(0xC) != 0 ? 0x32 : 0x31;
            return;
        }
        D_800981BC = 0x32;
        v = 0x35;
    } else if (D_800C1B62[0] < 6) {
        D_800981BC = 0x32;
        v = 0x34;
    } else {
        D_800981BC = 0x32;
        v = 0x35;
    }
    D_800981C2 = v;
    D_800981C0 = v;
    D_800981BE = v;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F828);
#endif

INCLUDE_RODATA("asm/us/main/nonmatchings/game_8001F23C", D_800102B0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F8DC);

extern s16 D_800981E2;
void func_8001F9AC(void) {
    s16 v;

    if (func_8001DA58(0x204) != 0 && func_8001DA58(0x206) == 0) {
        v = 0x4F;
    } else if (func_8001DA58(0x212) != 0 && func_8001DA58(0x213) == 0) {
        v = 0x4E;
    } else if (func_8001DA58(0x200) != 0) {
        v = 0x4C;
    } else {
        switch (D_800C1B62[0]) {
        case 0:
            if (func_8001DA58(2) != 0 && func_8001DA58(1) == 0) {
                v = 0x4B;
            } else {
                v = 0x4A;
            }
            break;
        case 1:
            v = 0x4D;
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            v = 0x50;
            break;
        case 6:
        case 7:
            v = 0x51;
            break;
        case 11:
            v = 0x53;
            break;
        default:
            v = 0x52;
            break;
        }
    }
    D_800981E2 = v;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FA94);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. The
 * match attempt (and 5 min of the permuter) stopped at 6 differing lines: the value is kept in a0 where the original uses v0. */
extern s8 D_800C1B62[]; /* inside Game_work (+0x52); unsized so it is not addressed through $gp */
extern u16 D_80098208, D_8009820A, D_8009820C, D_8009820E; /* four consecutive halfwords, set to the same value */
/* Sets the four halfwords to 0x67 while the Game_work byte at +0x52 is 6, else to 0x66. */
void func_8001FB24(ObjHdr *h) {
    u16 v = D_800C1B62[0] == 6 ? 0x67 : 0x66;

    D_8009820E = v;
    D_8009820C = v;
    D_8009820A = v;
    D_80098208 = v;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FB24);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FB54);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FB8C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FBC4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FC50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FCA4);

extern s16 D_80098276;
extern s8 D_800C1B62[]; /* inside Game_work (+0x52); unsized so it is not addressed through $gp */
void func_8001FCE4(ObjHdr *h) {
    s16 var_v0;

    switch (D_800C1B62[0]) {
    case 0:
        var_v0 = 0x8E;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        var_v0 = 0x8F;
        break;
    case 6:
    case 7:
        var_v0 = 0x90;
        break;
    default:
        var_v0 = 0x91;
        break;
    }
    D_80098276 = var_v0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FD3C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FD90);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FDE4);

#ifdef NON_MATCHING
/* FUNCTIONAL: written from the asm (every load and store in its order, the labels as gotos); equivalence test: src/pc/functest/func_8001FE38.c. Not attempted for a
 * match (1,348 bytes, a jump-table switch twice: docs/hard.md). The debug-text formatter: unless the debug text is switched off (D_80098A58 bit 0x400000, D_80098824,
 * or D_800987D4 set and different from D_800987DC) and the buffer is not full (the cursor D_8009893C below D_800BEF88), it appends to the buffer a record of
 * four header bytes taken from arg0 (bit 8, the low byte, bits 9..16, bits 17..19), then fmt formatted, then a 0 byte. In the format: `%` [flag - + space 0]
 * [width digits or *] [l] then b c d i o s u x X (numbers through func_800207F8, which writes at the cursor and returns the length), `%%`, `$$` (a `$`) and `$A`..`$d`
 * (the letter +0x3E, so 0x7F..0x9A); any other `$` is dropped. */
extern s32 D_80098A58, D_80098824;
extern s8 D_800987D4, D_800987DC;
extern u32 D_8009893C;
extern s8 D_800BEF88[]; /* the end of the buffer: an incomplete array, only its address is used */
s32 func_800207F8(u32 flags, u32 value, u32 buf, s32 width);

/* append a byte at the cursor: the cursor is stored before the byte */
#define DBG_PUT(v)                                                                                                                                             \
    do {                                                                                                                                                       \
        u32 dp_ = D_8009893C;                                                                                                                                  \
        D_8009893C = dp_ + 1;                                                                                                                                  \
        PS1_ORDER();                                                                                                                                           \
        *PS1_P(u8, dp_) = (v);                                                                                                                                 \
        PS1_ORDER();                                                                                                                                           \
    } while (0)

void func_8001FE38(u32 arg0, const u8 *fmt, ...) {
    VaList ap;
    u32 flags, p, c, t, a0;
    s32 width, a1, r;
    const u8 *src;

    if ((D_80098A58 & 0x400000) != 0 || D_80098824 != 0) {
        return;
    }
    if (D_800987D4 != 0 && D_800987D4 != D_800987DC) {
        return;
    }
    p = D_8009893C;
    if (!(p < PS1_A(D_800BEF88))) {
        return;
    }
    D_8009893C = p + 1;
    PS1_ORDER();
    *PS1_P(u8, p) = (arg0 & 0x100) >> 8;
    PS1_ORDER();
    DBG_PUT(arg0);
    DBG_PUT(arg0 >> 9);
    DBG_PUT((arg0 >> 17) & 7);
    VA_START(ap, fmt);
    flags = 0;
    if (*fmt == 0) {
        goto done;
    }
loop:
    c = *fmt;
    if (c != '%') {
        goto not_pct;
    }
    t = fmt[1];
    fmt += 2;
    switch (t) {
    case '-':
        flags |= 1u << 31; /* left-justify */
        break;
    case '+':
        flags |= 0x2B0;
        break;
    case ' ':
        flags |= 0x200;
        break;
    case '0':
        flags |= 0x40000000u;
        break;
    case '%':
        DBG_PUT('%');
        goto next;
    default:
        fmt -= 1;
        break;
    }
    /* the width: digits, or * (the next argument), or none (-1, and the left-justify bit cleared) */
    c = *fmt;
    if (c - 0x30 < 0xA) {
        width = 0;
        do {
            t = fmt[0];
            a0 = fmt[1];
            fmt += 1;
            width = width * 10 - 0x30 + t;
        } while (a0 - 0x30 < 0xA);
    } else {
        width = -1;
        if (c == '*') {
            width = VA_S32(ap);
            fmt += 1;
        } else {
            flags &= 0x7FFFFFFF;
        }
    }
    c = *fmt;
    fmt += 1;
    if (c == 'l') {
        flags |= 0x10000000;
    } else {
        fmt -= 1;
    }
    c = *fmt;
    fmt += 1;
    switch (c) {
    case 'X':
    case 'x':
        flags &= 0xF7FFF00F;
        a1 = VA_S32(ap);
        a0 = flags | 0xF;
        goto number;
    case 'd':
    case 'i':
        flags |= 0x08000000;
        a1 = VA_S32(ap);
        if (a1 < 0) {
            flags &= 0xFFFFF00F;
            flags |= 0x2D0;
        }
        a0 = flags | 9;
        goto number;
    case 'u':
        a1 = VA_S32(ap);
        a0 = flags | 9;
        goto number;
    case 'o':
        flags &= 0xF7FFF00F;
        a1 = VA_S32(ap);
        a0 = flags | 7;
        goto number;
    case 'b':
        flags &= 0xF7FFF00F;
        a1 = VA_S32(ap);
        a0 = flags | 1;
        goto number;
    case 'c':
        p = D_8009893C;
        a1 = VA_S32(ap);
        D_8009893C = p + 1;
        PS1_ORDER();
        *PS1_P(u8, p) = (u8)a1;
        PS1_ORDER();
        goto reset;
    case 's':
        src = PS1_P(u8, VA_S32(ap));
        p = D_8009893C;
        goto s_first;
    default:
        fmt -= 1;
        goto reset;
    }
number:
    r = func_800207F8(a0, a1, D_8009893C, width);
    D_8009893C = D_8009893C + r;
    PS1_ORDER();
    goto reset;
s_more:
    t = width;
    width -= 1;
    if (t == 0) {
        goto s_end;
    }
    p = D_8009893C;
s_first:
    D_8009893C = p + 1;
    PS1_ORDER();
    c = *src;
    src += 1;
    *PS1_P(u8, p) = c;
    PS1_ORDER();
    if (c != 0) {
        goto s_more;
    }
s_end:
    a0 = width;
    D_8009893C = D_8009893C - 1;
    PS1_ORDER();
    width -= 1;
    if ((s32)a0 > 0) {
        do {
            a0 = width;
            p = D_8009893C;
            width -= 1;
            D_8009893C = p + 1;
            PS1_ORDER();
            *PS1_P(u8, p) = 0x20;
            PS1_ORDER();
        } while ((s32)a0 > 0);
    }
reset:
    flags = 0;
    goto next;
not_pct:
    if (c != '$') {
        DBG_PUT(c);
    } else {
        t = fmt[1];
        if (t == '$') {
            fmt += 1;
            DBG_PUT('$');
        } else if (t - 0x41 < 0x1C) {
            fmt += 1;
            DBG_PUT(t + 0x3E);
        }
    }
    fmt += 1;
next:
    if (*fmt != 0) {
        goto loop;
    }
done:
    DBG_PUT(0);
    VA_END(ap);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FE38);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the boot-rung RAM compare (M7) is pending. */
/* Matching: scalar models are unsupported (docs/hard.md, func_8002037C); needs object evidence or the D1 decision. */
extern s8 D_800987D4, D_800987DC;
extern s8 D_800BEAD8[]; /* beyond the gp window: an incomplete array only so the NON_MATCHING build links */
extern u32 D_8009893C; /* the address of D_800BEAD8 (PS1-layout word) */

void func_8002037C(void) {
    D_800BEAD8[0] = 0;
    D_8009893C = PS1_A(D_800BEAD8);
    D_800987D4 = 0;
    D_800987DC = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002037C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the boot-rung RAM compare (M7) is pending. Not
 * attempted for a match (decomp7 time box). The debug text: once a frame, draw the strings queued in the buffer at D_800BEAD8 (each a
 * record of x (2 bytes), y, colour, then text up to a 0 byte; D_8009893C is the end) as 8x8 SPRT_8 glyphs, then empty the queue. Control
 * codes: 7 toggles the cycling colour, 8/9 move x by -8/+0x20, 0xA is CR+LF, 0xB LF, 0xC/0xD are skipped, 0x20 is a space. The pad bits
 * step a cursor, D_800987DC, through 0..0x1E with auto-repeat. */
extern s32 D_80098A58, D_80098824;
extern u16 D_800C0D8E[], D_800C0D92[]; /* inside Game_work; [] for the NON_MATCHING link only (outside the gp window) */
extern s8 D_80097C40, D_80098340, D_80098344;
extern u8 D_80098348, D_8009834C;
extern u8 D_80089888[]; /* colours of the cycling palette (5) */
extern u16 D_80097C44[]; /* clut per colour */
extern u32 D_80098934[];
typedef struct {
    u8 pad0[0x70];
    u32 ot0; /* 0x70: the first ordering-table entry of the display buffer */
} TextDB;
PS1_LAYOUT(TextDB, 0x74); /* the view's extent (up to the entry used), not the size of the display buffer */

void func_800203A8(void) {
    u16 held, press;
    u8 *p;
    s32 x, x0, y, col0, col, c;
    SPRT_8 *spr;
    DR_MODE *mode;
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));

    if ((D_80098A58 & 0x400000) != 0 || D_80098824 != 0) {
        return;
    }
    held = D_800C0D8E[0];
    press = D_800C0D92[0];
    if (held & 1) {
        if (press & 0x10) {
            D_80097C40 = 0;
            D_800987DC++;
        } else if (held & 0x10) {
            if (D_80097C40 < 0x10) {
                D_80097C40++;
            } else {
                D_800987DC++;
            }
        } else if (press & 0x40) {
            D_80097C40 = 0;
            D_800987DC--;
        } else if (held & 0x40) {
            if (D_80097C40 < 0x10) {
                D_80097C40++;
            } else {
                D_800987DC--;
            }
        }
        if (D_800987DC >= 0x1F) {
            D_800987DC = 0;
        }
        if (D_800987DC < 0) {
            D_800987DC = 0x1E;
        }
    }
    if (D_8009893C == PS1_A(D_800BEAD8)) {
        return;
    }
    D_80098348++;
    if ((s8)D_80098348 == 10) {
        D_80098348 = 0;
        D_8009834C++;
        if ((s8)D_8009834C == 5) {
            D_8009834C = 0;
        }
    }
    p = (u8 *)D_800BEAD8;
    while (p < PS1_P(u8, D_8009893C)) {
        x = (p[0] << 8) | p[1];
        x0 = x;
        y = p[2];
        col0 = p[3];
        p += 4;
        for (;;) {
            c = *p;
            switch (c <= 0x20 ? c : -1) {
            case 0:
                D_80098340 = 0;
                p++;
                goto next_record;
            case 7:
                D_80098340 ^= 1;
                D_80098344 = D_8009834C;
                p++;
                continue;
            case 8:
                x -= 8;
                p++;
                continue;
            case 9:
                x += 0x20;
                p++;
                continue;
            case 0xA:
                x = x0;
                /* fall through */
            case 0xB:
                y += 8;
                p++;
                continue;
            case 0xC:
            case 0xD:
                p++;
                continue;
            case 0x20:
                x += 8;
                p++;
                continue;
            default:
                break;
            }
            if (D_80098340 == 0) {
                col = col0;
            } else {
                col = D_80089888[D_80098344];
                D_80098344++;
                if (D_80098344 == 5) {
                    D_80098344 = 0;
                }
            }
            if (c < 0x5F) {
                *p = c - 0x21;
            } else {
                *p = c - 0x5F;
                col += 8;
            }
            spr = PS1_P(SPRT_8, *prim_ptr);
            *prim_ptr = PS1_A(spr + 1);
            ((u8 *)spr)[3] = 3;
            spr->code = 0x74;
            spr->r0 = 0x80;
            spr->g0 = 0x80;
            spr->b0 = 0x80;
            spr->x0 = x;
            spr->y0 = y;
            spr->u0 = ((*p & 1) << 3) - 0x10;
            spr->v0 = (*p & 0xFE) << 2;
            spr->clut = D_80097C44[col & 0xFF];
            addPrim(&PS1_P(TextDB, D_80098934[0])->ot0, spr);
            x += 8;
            p++;
        }
    next_record:;
    }
    mode = PS1_P(DR_MODE, *prim_ptr);
    *prim_ptr = PS1_A(mode + 1);
    SetDrawMode(mode, 0, 0, 0x1F, NULL);
    addPrim(&PS1_P(TextDB, D_80098934[0])->ot0, mode);
    D_8009893C = PS1_A(D_800BEAD8);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800203A8);
#endif

/* The number formatter (the debug text's %d %x ...): writes value in base (flags & 0xF) + 1 at buf, least significant digit first into a 32-byte stack buffer
 * (so at most 32 digits and prefix: a longer number overruns the buffer, in the original too), then the prefix character (flags bits 4..11, flag 0x4000000 set) after the
 * digits, then copies them back to front: flag 0x8000000 takes the absolute value, 0x80000000 pads with spaces on the right, 0x40000000 with zeros on the left (the prefix
 * first), else with spaces on the left. Returns the width when it padded, else the number of characters written. */
extern u8 D_80097C64[]; /* the digit characters */

s32 func_800207F8(u32 flags, u32 value, u32 buf, s32 width) {
    u8 tmp[32];
    u8 *dst = PS1_P(u8, buf);
    s16 n;
    s16 pad;
    s16 save;
    u32 base;

    if (flags & 0x8000000) {
        if ((s32)value < 0) {
            value = ~value + 1;
        }
    }
    n = 0;
    base = (flags & 0xF) + 1;
    do {
        tmp[n++] = D_80097C64[value % base];
        value = value / base;
    } while (value != 0);
    if (flags & 0xFF0) {
        tmp[n++] = (flags & 0xFF0) >> 4;
        flags |= 0x4000000;
    }
    if (width - n > 0) {
        if ((s32)flags < 0) {
            save = n;
            if (n > 0) {
                do {
                    *dst++ = tmp[--n];
                } while (n > 0);
            }
            while (n++ < width - save) {
                *dst++ = ' ';
            }
            return width;
        }
        pad = width - n;
        if (flags & 0x40000000) {
            if (flags & 0x4000000) {
                *dst++ = tmp[--n];
            }
            save = pad;
            while (save-- > 0) {
                *dst++ = '0';
            }
        } else {
            save = pad;
            while (save-- > 0) {
                *dst++ = ' ';
            }
        }
        if (n > 0) {
            do {
                *dst++ = tmp[--n];
            } while (n > 0);
        }
        return width;
    }
    width = 0;
    if (n > 0) {
        do {
            *dst++ = tmp[--n];
            width++;
        } while (n > 0);
    }
    return width;
}

extern s32 D_80097C3C;

void func_80020A40(void) {
    D_80097C3C = 0;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. A
 * handwritten function: the original loads the three translation words into t4..t6 before its ctc2s and keeps the loop bounds in saved
 * registers in an order cc1 does not choose; the C builds to 364 bytes against 360 (24 differing lines). */
extern u32 D_8009886C;
void func_80021834(s32 x, s32 y, s32 tile, SVECTOR *pos);
void func_8001782C(s32 *src, s32 *dst);
void func_800221E0(void);

#define SP_U16(o) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U8(o) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U32(o) (*(u32 *)MEMMAP_PTR(SCRATCHPAD(o)))

/* The tile map's draw step for mode 1 (a handwritten function in the original), the short sibling of func_80020BB4: clears D_8009886C, loads the
 * GTE translation from the scratchpad words 0x30..0x38 and sends every nonzero tile of the map window (the origin bytes 0x40, 0x41 up to the
 * extent bytes 0x42, 0x43) to func_80021834 with its position; the tile is the halfword at row * width (0x44) + column in the map at the
 * scratchpad word 0x48. The work area STAGE_CLEAR_LOW_FIRST gets its bits cleared (func_8001782C) and func_800221E0 runs. */
void func_80020A4C(void) {
    s32 x, y, x0, x1, y0, y1;
    SVECTOR pos;

    D_8009886C = 0;
    gte_ctc2(5, SP_U32(0x30));
    gte_ctc2(6, SP_U32(0x34));
    gte_ctc2(7, SP_U32(0x38));
    pos.pad = 0x320;
    y0 = SP_U8(0x41);
    y1 = SP_U8(0x43);
    x0 = SP_U8(0x40);
    x1 = SP_U8(0x42);
    for (y = y0; y < y1; y++) {
        pos.vz = (y << 9) - 0x7F00;
        for (x = x0; x < x1; x++) {
            s32 tile;

            pos.vx = (x << 9) - 0x7F00;
            tile = *(PS1_P(s16, SP_U32(0x48)) + (y - SP_U8(0x41)) * SP_U16(0x44) + (x - SP_U8(0x40)));
            if (tile != 0) {
                func_80021834(x, y, tile, &pos);
            }
        }
    }
    func_8001782C(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST + 0x100));
    func_800221E0();
}

#undef SP_U16
#undef SP_U8
#undef SP_U32
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80020A4C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u32 D_8009886C;
extern s32 D_800A39A0[], D_800A39A8[];
extern u32 D_80097C78[], D_80097C84[]; /* two views of one word table (the second starts three entries in) */
extern s16 D_800A3A10[], D_800A3A12[];
void func_80021258(s32 x0, s32 x1, s32 y0, s32 y1);
void func_80021548(s32 x0, s32 x1, s32 y0, s32 y1);
void func_80021834(s32 x, s32 y, s32 tile, SVECTOR *pos);
void func_8001782C(s32 *src, s32 *dst);
void func_800221E0(void);

#define SP_S16(o) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U16(o) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U8(o) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U32(o) (*(u32 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define ABS(x) ((x) < 0 ? -(x) : (x))

/* The tile map's draw step, the sibling of func_80021548 (a handwritten function in the original): clears D_8009886C, loads the GTE
 * translation from the scratchpad words 0x30..0x38, copies the mode-table word for the scratchpad byte 0x74 (the second table while its flag
 * 0x78 bit 2 is set and the byte is below 3) to the halfword 0x76, and from the camera angles D_800A3A12 (yaw) and D_800A3A10 (pitch) works
 * out the visible window of the map: the centre from the view (+0x28, +0x2C) shifted by the yaw's sine and cosine scaled by the pitch's cosine,
 * a half-width from the same cosine, both clamped to the map's origin and extent bytes +0x40..+0x43 (scratchpad 0x100..0x106 get the skip window
 * from D_800A39A0 / D_800A39A8 and the pitch's sine over 352). The per-row steps (0x108, 0x10A) are the ratios of the yaw -/+ 0x100 sines
 * and cosines, and func_80021258 (yaw bit 10 of D_800A3A12 - 0x200 clear) or func_80021548 draws the map with them. Then every nonzero tile of
 * the skip window's rows and columns goes to func_80021834 with its screen position, the work area STAGE_CLEAR_LOW_FIRST gets its bits
 * cleared (func_8001782C) and func_800221E0 runs. */
void func_80020BB4(void) {
    s32 s, c, a, k, yaw, left, right, top, bottom, x, y;
    s32 w0, w1, r0, r1, q0, q1;
    SVECTOR pos;

    D_8009886C = 0;
    gte_ctc2(5, SP_U32(0x30));
    gte_ctc2(6, SP_U32(0x34));
    gte_ctc2(7, SP_U32(0x38));
    if ((SP_U8(0x78) & 4) && SP_U8(0x74) < 3) {
        k = D_80097C84[SP_U8(0x74)];
    } else {
        k = D_80097C78[SP_U8(0x74)];
    }
    SP_S16(0x76) = k;
    s = rsin(D_800A3A12[0]);
    c = rcos(D_800A3A12[0]);
    if (s == 0x1000) {
        s = 0xFFF;
    } else if (s == -0x1000) {
        s = -0xFFF;
    }
    if (c == 0x1000) {
        c = 0xFFF;
    } else if (c == -0x1000) {
        c = -0xFFF;
    }
    a = ABS(rcos(D_800A3A10[0])) * 2;
    left = (SP_S16(0x28) + (s * a) / 4096) / 512 + 0x40;
    top = (SP_S16(0x2C) + (c * a) / 4096) / 512 + 0x40;
    a = ABS(rcos(D_800A3A10[0])) / 256;
    w0 = left - a;
    if (w0 < SP_U8(0x40)) {
        w0 = SP_U8(0x40);
    }
    w1 = left + a;
    if (SP_U8(0x42) < w1) {
        w1 = SP_U8(0x42);
    }
    r0 = top - a;
    if (r0 < SP_U8(0x41)) {
        r0 = SP_U8(0x41);
    }
    r1 = top + a;
    if (SP_U8(0x43) < r1) {
        r1 = SP_U8(0x43);
    }
    k = ABS(rsin(D_800A3A10[0]) / 352);
    a = (D_800A39A0[0] + 0x100) / 512;
    SP_S16(0x100) = a - k + 0x3D;
    if (SP_S16(0x100) < SP_U8(0x40)) {
        SP_S16(0x100) = SP_U8(0x40);
    }
    SP_S16(0x104) = a + k + 0x43;
    if (SP_U8(0x42) < SP_S16(0x104)) {
        SP_S16(0x104) = SP_U8(0x42);
    }
    a = (D_800A39A8[0] + 0x100) / 512;
    SP_S16(0x102) = a - k + 0x3D;
    if (SP_S16(0x102) < SP_U8(0x41)) {
        SP_S16(0x102) = SP_U8(0x41);
    }
    SP_S16(0x106) = a + k + 0x43;
    if (SP_U8(0x43) < SP_S16(0x106)) {
        SP_S16(0x106) = SP_U8(0x43);
    }
    yaw = D_800A3A12[0];
    q0 = (yaw - 0x100) & 0xFFF;
    q1 = (yaw + 0x100) & 0xFFF;
    {
        s32 sa = rsin(q0) + 1, sb = rsin(q1) + 1, ca = rcos(q0) + 1, cb = rcos(q1) + 1;

        if (!((D_800A3A12[0] - 0x200) & 0x400)) {
            SP_S16(0x108) = (ca << 12) / -sa;
            SP_S16(0x10A) = (cb << 12) / -sb;
            func_80021258(w0, w1, r0, r1);
        } else {
            SP_S16(0x108) = (sa << 12) / -ca;
            SP_S16(0x10A) = (sb << 12) / -cb;
            func_80021548(w0, w1, r0, r1);
        }
    }
    w0 = SP_S16(0x100);
    w1 = SP_S16(0x104);
    r0 = SP_S16(0x102);
    r1 = SP_S16(0x106);
    pos.vy = 0; /* the original leaves this halfword of its stack vector unset */
    pos.pad = 0x258;
    for (y = r0; y < r1; y++) {
        pos.vz = (y << 9) - 0x7F00;
        for (x = w0; x < w1; x++) {
            s32 tile;

            pos.vx = (x << 9) - 0x7F00;
            tile = *(PS1_P(s16, SP_U32(0x48)) + (y - SP_U8(0x41)) * SP_U16(0x44) + (x - SP_U8(0x40)));
            if (tile != 0) {
                func_80021834(x, y, tile, &pos);
            }
        }
    }
    func_8001782C(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST + 0x100));
    func_800221E0();
}

#undef SP_S16
#undef SP_U16
#undef SP_U8
#undef SP_U32
#undef ABS
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80020BB4);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern s16 D_800A3A12[]; /* one halfword (outside the gp window) */
void func_80021258(s32 x0, s32 x1, s32 y0, s32 y1);
void func_80021834(s32 x, s32 y, s32 tile, SVECTOR *pos);

#define SP_S16(o) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U16(o) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U8(o) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U32(o) (*(u32 *)MEMMAP_PTR(SCRATCHPAD(o)))

/* The map's draw loop for the yaw quadrant func_80020BB4 selects with D_800A3A12 (the other quadrant is func_80021548): for each column x
 * of x0..x1 the visible rows y0..y1 are narrowed by the two row steps in scratchpad 0x108/0x10A (taken in the order the yaw's bit 11 picks)
 * and every nonzero tile outside the skip window 0x100..0x106 goes to func_80021834 with its screen position. */
void func_80021258(s32 x0, s32 x1, s32 y0, s32 y1) {
    s32 d3, d4, a, cy, x, y, p5, p6, lo, hi, inwin, ci, ro;
    SVECTOR pos;

    if ((D_800A3A12[0] - 0x200) & 0x800) {
        d4 = SP_S16(0x108);
        d3 = SP_S16(0x10A);
        a = (SP_S16(0x28) + 0x100) / 512 - x0 + 0x41;
    } else {
        d4 = SP_S16(0x10A);
        d3 = SP_S16(0x108);
        a = (SP_S16(0x28) + 0x100) / 512 - x0 + 0x3E;
    }
    cy = (SP_S16(0x2C) + 0x100) / 512;
    pos.pad = 0x190;
    pos.vy = 0; /* the original leaves this halfword of its stack vector unset */
    x = x0;
    if (x < x1) {
        p6 = a * d3;
        p5 = a * d4;
        do {
            lo = cy + p5 / 4096 + 0x3D;
            hi = cy + p6 / 4096 + 0x42;
            if (lo < y0) {
                lo = y0;
            } else if (y1 < lo) {
                lo = y1;
            }
            if (hi < y0) {
                hi = y0;
            } else if (y1 < hi) {
                hi = y1;
            }
            inwin = 0;
            if (!(x < SP_S16(0x100))) {
                inwin = x < SP_S16(0x104);
            }
            y = lo;
            pos.vx = (x << 9) - 0x7F00;
            ci = x - SP_U8(0x40);
            ro = (y - SP_U8(0x41)) * SP_U16(0x44);
            if (y < hi) {
                do {
                    if (inwin == 0 || y < SP_S16(0x102) || !(y < SP_S16(0x106))) {
                        s32 tile;

                        pos.vz = (y << 9) - 0x7F00;
                        tile = *(PS1_P(s16, SP_U32(0x48)) + ro + ci);
                        if (tile != 0) {
                            func_80021834(x, y, tile, &pos);
                        }
                    }
                    y++;
                    ci += SP_U16(0x44);
                } while (y < hi);
            }
            x++;
            p6 -= d3;
            p5 -= d4;
        } while (x < x1);
    }
}

#undef SP_S16
#undef SP_U16
#undef SP_U8
#undef SP_U32
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80021258);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern s16 D_800A3A12[]; /* one halfword (outside the gp window) */
/* Matching stopped at 5 differing lines (the original leaves a nop after the guard branch of the column loop and scales the row offset inside it). */
void func_80021834(s32 x, s32 y, s32 tile, SVECTOR *pos);

#define SP_S16(o) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U16(o) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U8(o) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(o)))

/* Draws the tile map's rows y0..y1-1, columns x0..x1: the scratchpad holds the map (PS1-layout: halfword table address at +0x48, origin
 * bytes +0x40/+0x41, row width +0x44), the view (+0x28, +0x2C), two per-row steps (+0x108, +0x10A, swapped when bit 11 of D_800A3A12 - 0x200 is
 * clear) and a skip window (rows +0x102..+0x106, columns +0x100..+0x104). Each row's column span is clamped to x0..x1 from the steps;
 * every nonzero tile outside the skip window goes to func_80021834 with its screen position (x << 9 and y << 9 minus 0x7F00, depth 0x190). */
void func_80021548(s32 x0, s32 x1, s32 y0, s32 y1) {
    s32 y, x, i;
    s32 stepA, stepB, accA, accB, mid, n;
    s32 skip;
    s32 row, tile, px;
    SVECTOR pos;

    if ((((s32)D_800A3A12[0] - 0x200) & 0x800) != 0) {
        stepA = SP_S16(0x108);
        stepB = SP_S16(0x10A);
        n = (SP_S16(0x2C) + 0x100) / 512 - y0 + 0x3E;
    } else {
        stepA = SP_S16(0x10A);
        stepB = SP_S16(0x108);
        n = (SP_S16(0x2C) + 0x100) / 512 - y0 + 0x41;
    }
    mid = (SP_S16(0x28) + 0x100) / 512;
    pos.pad = 0x190;
    y = y0;
    if (y < y1) {
        accB = n * stepB;
        accA = n * stepA;
        do {
            s32 lo = mid + accA / 4096 + 0x3D;
            s32 hi = mid + accB / 4096 + 0x42;

            if (lo < x0) {
                lo = x0;
            } else if (x1 < lo) {
                lo = x1;
            }
            if (hi < x0) {
                hi = x0;
            } else if (x1 < hi) {
                hi = x1;
            }
            skip = 0;
            if (!(y < SP_S16(0x102))) {
                skip = y < SP_S16(0x106);
            }
            x = lo;
            pos.vz = (y << 9) - 0x7F00;
            i = x - SP_U8(0x40);
            row = (y - SP_U8(0x41)) * SP_U16(0x44);
            if (x < hi) {
                px = (x << 9) - 0x7F00;
                do {
                    if (skip == 0 || x < SP_S16(0x100) || x >= SP_S16(0x104)) {
                        pos.vx = px;
                        tile = *(PS1_P(s16, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48))) + i + row);
                        if (tile != 0) {
                            func_80021834(x, y, tile, &pos);
                        }
                    }
                    px += 0x200;
                    x++;
                    i++;
                } while (x < hi);
            }
            y++;
            accB -= stepB;
            accA -= stepA;
        } while (y < y1);
    }
}

#undef SP_S16
#undef SP_U16
#undef SP_U8
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80021548);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u32 D_8009886C, D_800BBE50[]; /* the queue of packed points func_800221E0 drains */
extern u32 D_80139F04[];             /* a table of record addresses in the stage overlay window */
extern u8 D_800C0DC0[];
void func_8002196C(s32 x, s32 y, s32 tile);
void func_80021B14(u8 *arg0, SVECTOR *arg1, u32 arg2);

/* Marks or draws the grid cell (x, y) of tile `tile` at the world point pos, which has its height written first (a positive tile: the halfword
 * +2 of its 12-byte record at the table whose address is in scratchpad 0x4C; else minus half its bits 8..12). The point is rotated with the GTE;
 * its depth over 4 (clamped at 0), times 106 / 64, plus the halfword pad of pos is the reach: a point whose rotated x is outside +-reach is dropped, as is one
 * deeper than the halfword at scratchpad 0x76. A negative tile goes to func_8002196C; a positive one sets its bit (0x80000000 >> (tile & 0x1F)) in the
 * word (tile >> 5) of the bitmap at STAGE_CLEAR_LOW_FIRST, or of the one 0x100 bytes on when the depth is under the halfword at scratchpad 4. */
void func_80021834(s32 x, s32 y, s32 tile, SVECTOR *pos) {
    s32 mac[3];
    s32 t, v, reach;

    if (tile > 0) {
        pos->vy = *(u16 *)(PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile * 0xC + 2);
    } else {
        pos->vy = -((u32)(tile & 0x1F00) >> 1);
    }
    gte_lwc2(0, pos, 0);
    gte_lwc2(1, pos, 4);
    gte_ld_wait();
    gte_mvmva(1, 0, 0, 0, 0);
    gte_swc2(25, mac, 0);
    gte_swc2(26, mac, 4);
    gte_swc2(27, mac, 8);
    t = mac[2] >> 2;
    if (t < (s32) * (u16 *)MEMMAP_PTR(SCRATCHPAD(0x76))) {
        v = t * 8;
        if (t < 0) {
            t = 0;
            v = 0;
        }
        reach = (((v - t) * 15 + t) >> 6) + pos->pad;
        if (mac[0] >= -reach && reach >= mac[0]) {
            if (tile < 0) {
                func_8002196C(x, y, tile & 0xFFFF);
                return;
            }
            {
                u32 *bits = MEMMAP_PTR(mac[2] >= (s32) * (u16 *)MEMMAP_PTR(SCRATCHPAD(4)) ? STAGE_CLEAR_LOW_FIRST : STAGE_CLEAR_LOW_FIRST + 0x100);

                bits[tile >> 5] |= (1u << 31) >> (tile & 0x1F);
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80021834);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
/* A tile at the grid cell (x, y) with height tile bits 8..12 (a negative tile): its point is rotated, and by depth it is queued (under 0x401: the
 * packed word x << 24 | y << 16 | tile into D_800BBE50, up to 0x80 of them, for func_800221E0), or drawn now with func_80021B14 on the
 * record at the pointer +0x18 (0x401..0xAF0, the tile unmasked), +0x1C (0xAF1..0x1C20) or +0x20 (beyond), of the record table (bit 7 of the tile
 * selects D_80139F04's entry by (tile << 1) & 0xF8, else the STG chunk), with the fog word at scratchpad 0x138 from the byte table D_800C0DC0
 * and the translation of scratchpad 0x1C set (0x30 put back after). */
void func_8002196C(s32 x, s32 y, s32 tile) {
    SVECTOR v;
    s32 mac[3];
    u8 *tab;
    u32 p;
    s32 depth;
    u32 *tr1 = MEMMAP_PTR(SCRATCHPAD(0x1C));
    u32 *tr2 = MEMMAP_PTR(SCRATCHPAD(0x30));

    v.vx = (x << 9) - 0x7F00;
    v.vy = -((u32)(tile & 0x1F00) >> 1);
    v.vz = (y << 9) - 0x7F00;
    v.pad = 0;
    gte_lwc2(0, &v, 0);
    gte_lwc2(1, &v, 4);
    gte_ld_wait();
    gte_mvmva(1, 0, 0, 0, 0);
    if (tile & 0x80) {
        tab = PS1_P(u8, D_80139F04[((tile << 1) & 0xF8) >> 2]);
    } else {
        tab = MEMMAP_PTR(STAGE_STG);
    }
    gte_swc2(25, mac, 0);
    gte_swc2(26, mac, 4);
    gte_swc2(27, mac, 8);
    depth = mac[2];
    if (depth >= 0x1C21) {
        p = *(u32 *)(tab + 0x20);
        tile &= 0x7FFF;
    } else if (depth >= 0xAF1) {
        p = *(u32 *)(tab + 0x1C);
        tile &= 0x7FFF;
    } else if (depth < 0x401) {
        u32 n = D_8009886C;

        if (n < 0x80) {
            D_800BBE50[n] = (x << 24) | (y << 16) | (tile & 0xFFFF);
            D_8009886C = n + 1;
        }
        return;
    } else {
        p = *(u32 *)(tab + 0x18);
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x138)) = (u32)D_800C0DC0[((depth < 0 ? depth + 0x1FF : depth) >> 9) & 0x1F] << 16;
    gte_ctc2(5, tr1[0]);
    gte_ctc2(6, tr1[1]);
    gte_ctc2(7, tr1[2]);
    func_80021B14(PS1_P(u8, p) + 8, &v, tile & 0xFFFF);
    gte_ctc2(5, tr2[0]);
    gte_ctc2(6, tr2[1]);
    gte_ctc2(7, tr2[2]);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002196C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
#define SW(o) (*(u32 *)SPAD(o))
#define SB(w, k) ((s32)(s8)((w) >> (8 * (k))))

/* Draws the faces of one tile of a tile table at the world point pos (func_8002196C passes the entry + 8). The entry holds the colour/uv list in its first word
 * (shift count in bits 28.., the 24-bit address of 8-byte uv records) and the face list in its second (face count in bits 24.., the 24-bit address of 16-byte
 * records; a negative-flag tile takes the clut / tpage word from the word before the entry, else from the table at D_800BADB0 by flags bits 2..6, whose
 * second word goes to scratchpad 0x180). A face record is a flag word (bit 30 two-sided, 29 triangle else quad, 28 chained to the previous head primitive, the
 * low 26 bits its colour) and then eight signed bytes that give the four corners' x / z (shifted by the entry's shift plus the scale byte at scratchpad 0x74;
 * flags bit 0 turns them a quarter turn, bit 1 mirrors them about pos). The corners are at scratchpad 0x1A0 with y = pos y; RTPT (RTPS for the fourth) and
 * NCLIP: a face turned away is dropped unless it is two-sided (and a dropped head zeroes the chain head; in the subdivision variant a one-sided quad
 * turned away also ends the list). A kept one is a POLY_FT3 / POLY_FT4 of 0x28 bytes from
 * the write pointer at scratchpad 0x70, coloured by DPCS; its uv words come from the record's uv list (flags bit 7: as they are and kept in 0x180 / 0x184;
 * bit 15: moved by the page bits of s4 or of the byte at 0x187 minus the faces left; else the fixed 0x1F window) with the clut word of 0x13C (split into the clut
 * half at 0x1C0 and the page half, shifted up, at 0x1C4) and the fog word of 0x138; a head face goes into the OT at its deepest corner / 8 (or at 0x7D0 when scratchpad byte 0x78 bit 0 is set and pos y >= 0), a chained one right after the head.
 * The original keeps the head's address in a callee-saved register that the caller left as it was; here the head is a PS1 address in a local, a chained face
 * with no head is dropped (a host pointer cannot go into a 4-byte slot), and scratchpad 0x178 gets the OT slot's / head's PS1 address as in the original. The
 * scratchpad layout from its base 0x130: clut / page words at 0x1C0 / 0x1C4, the subdivision's uv words at 0x180 / 0x184, the screen positions at 0x150..0x15C. */
static void Tile_faces(u8 *arg0, SVECTOR *pos, u32 flags, s32 sub) {
    extern u32 D_800BADB0[];
    u32 w0 = *(u32 *)arg0;
    u32 w1 = *(u32 *)(arg0 + 4);
    u8 *rec = PS1_P(u8, (w1 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
    u8 *col = PS1_P(u8, (w0 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
    u32 n = w1 >> 24;
    s32 sh = (w0 >> 28) + *(u8 *)SPAD(0x74);
    s32 x, y, z;
    u32 s4 = 0;
    u32 *head = 0;
    SVECTOR *V = SPAD(0x1A0);

    if (flags & 0x80) {
        SW(0x13C) = *(u32 *)(arg0 - 4);
    } else {
        u32 k = ((flags << 1) & 0xF8) >> 2;

        s4 = D_800BADB0[k] & 0xFF;
        SW(0x13C) = (D_800BADB0[k] & 0xFFFF0000) | 0x1D;
        SW(0x180) = D_800BADB0[k + 1];
    }
    SW(0x1C0) = SW(0x13C) & 0xFFFF0000;
    SW(0x1C4) = SW(0x13C) << 16;
    x = pos->vx << *(u8 *)SPAD(0x74);
    y = pos->vy << *(u8 *)SPAD(0x74);
    z = pos->vz << *(u8 *)SPAD(0x74);
    while (n != 0) {
        u32 b4 = *(u32 *)(rec + 4);
        u32 b8 = *(u32 *)(rec + 8);
        u32 bc = *(u32 *)(rec + 0xC);
        u32 t2;
        u32 *p, *slot;
        u32 len;
        s32 mac0, maxz, zs[4], i;
        u32 ta, tb;

        n--;
        V[0].vy = V[1].vy = V[2].vy = V[3].vy = y;
        if (flags & 1) {
            V[0].vz = -(SB(b4, 0) << sh);
            V[0].vx = SB(b4, 2) << sh;
            V[1].vz = -(SB(b4, 3) << sh);
            V[1].vx = SB(b8, 1) << sh;
            V[2].vz = -(SB(b8, 2) << sh);
            V[2].vx = SB(bc, 0) << sh;
            V[3].vz = -(SB(bc, 1) << sh);
            V[3].vx = SB(bc, 3) << sh;
        } else {
            V[0].vx = SB(b4, 0) << sh;
            V[0].vz = SB(b4, 2) << sh;
            V[1].vx = SB(b4, 3) << sh;
            V[1].vz = SB(b8, 1) << sh;
            V[2].vx = SB(b8, 2) << sh;
            V[2].vz = SB(bc, 0) << sh;
            V[3].vx = SB(bc, 1) << sh;
            V[3].vz = SB(bc, 3) << sh;
        }
        for (i = 0; i < 4; i++) {
            if (flags & 2) {
                V[i].vx = x - V[i].vx;
                V[i].vz = z - V[i].vz;
            } else {
                V[i].vx = V[i].vx + x;
                V[i].vz = V[i].vz + z;
            }
        }
        gte_lwc2(0, V, 0);
        gte_lwc2(1, V, 4);
        gte_lwc2(2, V, 8);
        gte_lwc2(3, V, 12);
        gte_lwc2(4, V, 16);
        gte_lwc2(5, V, 20);
        gte_ld_wait();
        gte_rtpt();
        gte_ld_wait();
        gte_nclip();
        t2 = *(u32 *)rec;
        mac0 = gte_mfc2(24);
        if (mac0 <= 0 && !(t2 & 0x40000000)) {
            if (sub && !(t2 & 0x20000000)) {
                return; /* func_8002235C: a culled one-sided quad ends the whole list (func_80021B14 goes on) */
            }
            if (!(t2 & 0x10000000)) {
                head = 0;
            }
        } else if ((t2 & 0x10000000) && head == 0) {
            /* a chained face with no head: dropped */
        } else {
            p = PS1_P(u32, SW(0x70));
            gte_swc2(12, p, 8);
            gte_swc2(13, p, 0x10);
            gte_swc2(14, p, 0x18);
            if (sub) {
                gte_swc2(12, SPAD(0x150), 0);
                gte_swc2(13, SPAD(0x154), 0);
                gte_swc2(14, SPAD(0x158), 0);
            }
            if (t2 & 0x20000000) {
                len = 7;
                SW(0x144) = (t2 & 0x3FFFFFF) | 0x24000000;
                zs[0] = gte_mfc2(17);
                zs[1] = gte_mfc2(18);
                zs[2] = gte_mfc2(19);
                zs[3] = zs[2];
            } else {
                len = 9;
                gte_lwc2(0, V, 24);
                gte_lwc2(1, V, 28);
                gte_ld_wait();
                gte_rtps();
                SW(0x144) = (t2 & 0x3FFFFFF) | 0x2C000000;
                gte_swc2(14, p, 0x20);
                if (sub) {
                    gte_swc2(14, SPAD(0x15C), 0);
                }
                zs[0] = gte_mfc2(16);
                zs[1] = gte_mfc2(17);
                zs[2] = gte_mfc2(18);
                zs[3] = gte_mfc2(19);
            }
            gte_mtc2(6, SW(0x144));
            slot = 0;
            if (!(t2 & 0x10000000)) {
                u32 slotaddr;

                maxz = zs[0] < zs[1] ? zs[1] : zs[0];
                maxz = maxz < (zs[2] < zs[3] ? zs[3] : zs[2]) ? (zs[2] < zs[3] ? zs[3] : zs[2]) : maxz;
                if ((*(u8 *)SPAD(0x78) & 1) && y >= 0) {
                    slotaddr = SW(0x3C) + 0x1F40;
                } else {
                    slotaddr = SW(0x3C) + ((maxz >> 3) << 2);
                }
                SW(0x178) = slotaddr;
                slot = PS1_P(u32, slotaddr);
            } else {
                SW(0x178) = PS1_A(head);
            }
            gte_ld_wait();
            gte_dpcs();
            if (flags & 0x80) {
                ta = *(u32 *)col;
                tb = *(u32 *)(col + 4);
                SW(0x180) = ta;
                SW(0x184) = tb;
                if (sub) {
                    /* the subdividing draw takes the face from scratchpad, links it and moves the write pointer itself */
                    u32 *last = PS1_P(u32, func_80022A94());

                    if (!(t2 & 0x10000000)) {
                        head = last;
                    }
                    rec += 0x10;
                    col += 8;
                    continue;
                }
            } else {
                u32 sel, a4, hh, off;

                if (flags & 0x8000) {
                    ta = *(u32 *)col;
                    tb = *(u32 *)(col + 4);
                    sel = n < 4 ? s4 : *((u8 *)SPAD(0x180) + 7 - n);
                } else {
                    ta = 0x1F0000;
                    tb = 0x1F1F1F00;
                    sel = s4;
                }
                a4 = sel & 7;
                hh = sel >> 3;
                off = (a4 << 5) | (hh << 13) | (a4 << 21) | (hh << 29);
                ta += off;
                tb += off;
            }
            p[3] = (ta & 0xFFFF) | SW(0x1C0) | SW(0x138);
            p[5] = (ta >> 16) | SW(0x1C4);
            p[7] = tb & 0xFFFF;
            if (len == 9) {
                p[9] = tb >> 16;
            }
            if (t2 & 0x10000000) {
                setaddr(p, getaddr(head));
                setlen(p, getlen(head) | len);
                catPrim(head, p);
                setlen(head, len);
            } else {
                setlen(p, len);
                addPrim(slot, p);
                head = p;
            }
            gte_swc2(22, p, 4);
            SW(0x70) += 0x28;
        }
        rec += 0x10;
        col += 8;
    }
}
#undef SB
#undef SW
#undef SPAD

void func_80021B14(u8 *arg0, SVECTOR *pos, u32 flags) {
    Tile_faces(arg0, pos, flags, 0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80021B14);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u32 D_8009886C, D_800BBE50[], D_80139F04[]; /* D_80139F04: a table in the stage overlay window */
extern u8 D_800C0DC0[];
void func_8002235C(u8 *arg0, SVECTOR *arg1, u32 arg2);

/* For each of the D_8009886C packed words w of D_800BBE50 (x = bits 31..24, z = bits 23..16, y = bits 12..8, i.e. a point in the
 * stage's grid): rotates the point with the GTE matrix and its translation, picks a record (the table D_80139F04 when bit 7 is set, else the
 * STG chunk), takes the pointer at its +0x18 and calls func_8002235C on the record behind it (+8) and the point, with the
 * translation of scratchpad 0x1C set and the depth-scaled word at scratchpad 0x138 stored (the byte table D_800C0DC0 by depth / 0x200). The translation
 * of scratchpad 0x30 is put back after each call. */
void func_800221E0(void) {
    s32 n = D_8009886C;
    s32 i;
    u32 *tr1 = MEMMAP_PTR(SCRATCHPAD(0x1C));
    u32 *tr2 = MEMMAP_PTR(SCRATCHPAD(0x30));
    u32 *depth = MEMMAP_PTR(SCRATCHPAD(0x138));

    for (i = 0; (u32)i < (u32)n; i++) {
        u32 w = D_800BBE50[i];
        SVECTOR v;
        s32 out[3];
        u8 *rec;
        u32 p;
        s32 z;

        v.vx = ((w >> 24) << 9) - 0x7F00;
        v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
        v.vy = -((s32)(w & 0x1F00) >> 1);
        v.pad = 0;
        gte_lwc2(0, &v, 0);
        gte_lwc2(1, &v, 4);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        if (w & 0x80) {
            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
        } else {
            rec = MEMMAP_PTR(STAGE_STG);
        }
        p = *(u32 *)(rec + 0x18); /* PS1-layout */
        gte_swc2(25, out, 0);
        gte_swc2(26, out, 4);
        gte_swc2(27, out, 8);
        z = out[2];
        *depth = (u32)D_800C0DC0[(z / 0x200) & 0x1F] << 16;
        gte_ctc2(5, tr1[0]);
        gte_ctc2(6, tr1[1]);
        gte_ctc2(7, tr1[2]);
        func_8002235C(PS1_P(u8, p) + 8, &v, w & 0xFFFF);
        gte_ctc2(5, tr2[0]);
        gte_ctc2(6, tr2[1]);
        gte_ctc2(7, tr2[2]);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800221E0);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */

/* The same tile draw as func_80021B14 for a tile with the subdivision variant: the corners' screen xy are also kept in scratchpad 0x150..0x15C, and a face
 * with flags bit 7 is not drawn here but by func_80022A94 (from the scratchpad: the corners, the colour of 0x144 and the two uv words at 0x180 / 0x184), which links
 * its primitives and moves the write pointer itself and returns the one that heads the chain. (Called from func_800221E0 with the tile word as flags.) */
void func_8002235C(u8 *arg0, SVECTOR *pos, u32 flags) {
    Tile_faces(arg0, pos, flags, 1);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002235C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand; the native test src/pc/functest/func_80022A94.c (pc_functest: literal rows, the asm as a model, random scenes, controls). */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
#define SW(o) (*(u32 *)SPAD(o))

/* Proposed name `Tile_grid_draw` (the rename waits for the match: the INCLUDE_ASM side and the test harness key on `func_80022A94`).
 * The subdividing tile draw's second half (called by func_8002235C's face loop for a face with flags bit 7, after Tile_faces has put the face in scratchpad): splits the
 * quad (corners at 0x1A0, 8 bytes each, uv bytes at 0x180) into a 3 x 3 grid. The five new points are the midpoints M01, M02, M13, M23 and the centre C (halved sums
 * of the corners' halfwords, the uv bytes the same: C.u from M01 and M23 but C.v from M02 and M13, as the original does); two RTPTs project them (the screen words go to
 * 0x160 M01, 0x164 M02, 0x168 C, 0x16C M13, 0x170 M23, next to the corners' at 0x150..0x15C; the uv bytes to 0x188..0x191). Then four POLY_FT4 (0x28 bytes, the quads
 * of the index list at 0x1D0, four indices a quad into the nine points, colour word 0x144) and up to four POLY_FT3 (0x20 bytes, the triangle list at 0x1E0, three indices
 * each, colour word 0x140 = 0x144 without bit 27, drawn only when NCLIP says front) come off the write pointer at 0x70, the clut and tpage words from 0x1C0 / 0x1C4 / 0x138.
 * The primitives are chained one to the next; the chain's last (a triangle, else the fourth quad) takes the old link of the word at the address in 0x178 (a slot or the
 * head primitive Tile_faces chains behind), and that word then links the first quad. Returns the fourth quad's address (which heads a chained face). */
u32 func_80022A94(void) {
    SVECTOR *corner = SPAD(0x1A0);
    SVECTOR mid[3];
    u8 *uv_byte = SPAD(0x180);
    u16 *uv_pair = SPAD(0x180);
    u32 *screen_xy = SPAD(0x150);
    u8 *idx;
    u32 *prim, *first_quad, *last_prim, *link_word;
    u32 clut_fog, fourth_quad;

    SW(0x140) = SW(0x144) & 0xF7FFFFFF;
    mid[0].vx = (corner[0].vx + corner[1].vx) >> 1; /* M01 */
    mid[0].vy = (corner[0].vy + corner[1].vy) >> 1;
    mid[0].vz = (corner[0].vz + corner[1].vz) >> 1;
    mid[1].vx = (corner[0].vx + corner[2].vx) >> 1; /* M02 */
    mid[1].vy = (corner[0].vy + corner[2].vy) >> 1;
    mid[1].vz = (corner[0].vz + corner[2].vz) >> 1;
    mid[2].vx = (corner[3].vx + corner[1].vx) >> 1; /* M13 */
    mid[2].vy = (corner[3].vy + corner[1].vy) >> 1;
    mid[2].vz = (corner[3].vz + corner[1].vz) >> 1;
    gte_lwc2(0, &mid[0], 0);
    gte_lwc2(1, &mid[0], 4);
    gte_lwc2(2, &mid[1], 0);
    gte_lwc2(3, &mid[1], 4);
    gte_lwc2(4, &mid[2], 0);
    gte_lwc2(5, &mid[2], 4);
    gte_ld_wait();
    gte_rtpt();
    /* the second RTPT's three points: the centre, M23 and M13 again (mid[2] stays) */
    mid[0].vx = (mid[1].vx + mid[2].vx) >> 1;
    mid[0].vy = (mid[1].vy + mid[2].vy) >> 1;
    mid[0].vz = (mid[1].vz + mid[2].vz) >> 1;
    mid[1].vx = (corner[3].vx + corner[2].vx) >> 1;
    mid[1].vy = (corner[3].vy + corner[2].vy) >> 1;
    mid[1].vz = (corner[3].vz + corner[2].vz) >> 1;
    gte_swc2(12, &screen_xy[4], 0);
    gte_swc2(13, &screen_xy[5], 0);
    gte_swc2(14, &screen_xy[7], 0);
    gte_lwc2(0, &mid[0], 0);
    gte_lwc2(1, &mid[0], 4);
    gte_lwc2(2, &mid[1], 0);
    gte_lwc2(3, &mid[1], 4);
    gte_lwc2(4, &mid[2], 0);
    gte_lwc2(5, &mid[2], 4);
    gte_ld_wait();
    gte_rtpt();
    uv_byte[8] = (uv_byte[0] + uv_byte[2]) >> 1; /* M01 */
    uv_byte[9] = (uv_byte[1] + uv_byte[3]) >> 1;
    uv_byte[0xA] = (uv_byte[0] + uv_byte[4]) >> 1; /* M02 */
    uv_byte[0xB] = (uv_byte[1] + uv_byte[5]) >> 1;
    uv_byte[0xE] = (uv_byte[2] + uv_byte[6]) >> 1; /* M13 */
    uv_byte[0xF] = (uv_byte[3] + uv_byte[7]) >> 1;
    uv_byte[0x10] = (uv_byte[4] + uv_byte[6]) >> 1; /* M23 */
    uv_byte[0x11] = (uv_byte[5] + uv_byte[7]) >> 1;
    uv_byte[0xC] = (uv_byte[8] + uv_byte[0x10]) >> 1; /* C */
    uv_byte[0xD] = (uv_byte[0xB] + uv_byte[0xF]) >> 1;
    gte_swc2(12, &screen_xy[6], 0);
    gte_swc2(13, &screen_xy[8], 0);
    clut_fog = SW(0x1C0) | SW(0x138);
    first_quad = 0;
    for (idx = SPAD(0x1D0); idx < (u8 *)SPAD(0x1E0); idx += 4) { /* PS1-layout: four-byte index records of the scratchpad */
        fourth_quad = SW(0x70);
        prim = PS1_P(u32, fourth_quad);
        last_prim = prim;
        SW(0x70) += 0x28;
        if (first_quad == 0) {
            first_quad = prim;
        }
        catPrim(prim, prim + 10);
        setlen(prim, 9);
        prim[2] = screen_xy[idx[0]];
        prim[4] = screen_xy[idx[1]];
        prim[6] = screen_xy[idx[2]];
        prim[8] = screen_xy[idx[3]];
        prim[1] = SW(0x144);
        prim[3] = uv_pair[idx[0]] | clut_fog;
        prim[5] = uv_pair[idx[1]] | SW(0x1C4);
        prim[7] = uv_pair[idx[2]];
        prim[9] = uv_pair[idx[3]];
    }
    for (idx = SPAD(0x1E0); idx < (u8 *)SPAD(0x1EC); idx += 3) { /* PS1-layout: three-byte index records of the scratchpad */
        u32 sxy_a = screen_xy[idx[0]], sxy_b = screen_xy[idx[1]], sxy_c = screen_xy[idx[2]];

        gte_mtc2(12, sxy_a);
        gte_mtc2(14, sxy_c);
        gte_mtc2(13, sxy_b);
        gte_nclip();
        if ((s32)gte_mfc2(24) > 0) {
            prim = PS1_P(u32, SW(0x70));
            last_prim = prim;
            SW(0x70) += 0x20;
            catPrim(prim, prim + 8);
            setlen(prim, 7);
            prim[2] = sxy_a;
            prim[4] = sxy_b;
            prim[6] = sxy_c;
            prim[1] = SW(0x140);
            prim[3] = uv_pair[idx[0]] | clut_fog;
            prim[5] = uv_pair[idx[1]] | SW(0x1C4);
            prim[7] = uv_pair[idx[2]];
        }
    }
    link_word = PS1_P(u32, SW(0x178));
    setaddr(last_prim, getaddr(link_word));
    link_word = PS1_P(u32, SW(0x178));
    catPrim(link_word, first_quad);
    return fourth_quad;
}
#undef SW
#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80022A94);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/func_80022FD4.c (pc_functest: the guard bytes, the zeroed words, all eleven records' fields, the flag-byte branch, KSEG1 sources). */
/* Loads the title object's eleven 0x38-byte records from the halfword tables arg0 points to (a zero entry skips its record). */
extern s8 D_800C356C[]; /* beyond the gp window: incomplete arrays only so the NON_MATCHING build links */
extern u8 D_800C4C48[], D_800BBA90[];
extern s32 D_80098970[], D_80098A78[];

/* One of the eleven 0x38-byte records at D_800BBA90 (PS1-layout). */
typedef struct {
    u16 h0; /* the byte at +1 is its high half */
    u16 h2;
    s32 w4, w8, wC, w10, w14;
    u16 h18, h1A, h1C, h1E, h20, h22, h24, h26, h28, h2A, h2C, h2E, h30, h32;
    u32 p34;
} TitleRec;
PS1_LAYOUT(TitleRec, 0x38);

void func_80022FD4(u32 *arg0) {
    TitleRec *rec = (TitleRec *)D_800BBA90;
    s32 i;

    if (D_800C356C[0] == -1) {
        if (D_800C4C48[0] != 0) {
            return;
        }
    } else {
        D_80098970[0] = 0;
        D_80098A78[0] = 0;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x54)) = PS1_A(arg0);
    for (i = 0; i < 11; i++, rec++) {
        u16 *src = PS1_P(u16, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x54)))[i]);
        u16 h30;

        if (src == NULL) {
            continue;
        }
        rec->h0 = src[0];
        rec->h24 = src[1];
        rec->h26 = src[2];
        rec->h2A = src[3];
        rec->h28 = src[4];
        rec->h22 = 0;
        rec->h20 = src[5];
        rec->h1C = src[6];
        rec->h1E = src[7];
        rec->h2C = src[8];
        rec->h2E = src[9];
        h30 = src[10]; /* read before the store of p34, as the asm (the source can be the record: src + 0x14 is +0x34) */
        rec->p34 = PS1_A(src + 0x10);
        rec->h30 = h30;
        if ((rec->h0 >> 8) != 0) {
            rec->h18 = rec->h1C;
            rec->h1A = rec->h1E;
            rec->wC = rec->h1C | (rec->h1E << 16);
            rec->w4 = rec->w10 = (s16)rec->h1C << 16;
            rec->w8 = rec->w14 = (s16)rec->h1E << 16;
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80022FD4);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern s32 D_800A39F0[], D_800A3A00[], D_800D9BD8[]; /* D_800A39F0/D_800A3A00: two 16-byte blocks (words 0 and 2 used here) */
extern s32 D_80098824;
s32 SquareRoot0(s32 x);
s32 ratan2(s32 y, s32 x);
void func_8002366C(u8 *arg0);

/* The title screen's scrolling backgrounds, unless D_80098824 is set: times the frame (D_800D9BD8 = VSync(1)) and moves D_80098A78 by the speed
 * between the two position blocks (their x/z difference, its length by the library's square root plus one Newton step, times the sine of the
 * heading difference, over 24). Then, for each of the eleven 0x38-byte records of D_800BBA90: with bit 0 set it advances the scroll words at +4/+8
 * (from the record's own steps at +0x20/+0x22 when the byte at +1 is set, else from D_80098A78, D_80098970 and the camera halfwords) and wraps them
 * with func_8002366C; with bit 1 set it draws the 32x32 tiles covering the 320x240 screen (a DR_MODE and one SPRT per tile, 0x14 bytes each, the tile
 * index from the table at +0x34, rows of h24 columns, the first column and row from the scroll halfwords at +0xC/+0xE) and links the chain into
 * the display buffer's ordering-table slot given by the byte at +0x2F. */
void func_80023144(void) {
    TitleRec *rec = (TitleRec *)D_800BBA90;
    u32 *prim_ptr = MEMMAP_PTR(SCRATCHPAD(0x70));
    u8 *pp = PS1_P(u8, *prim_ptr);
    u32 *ot;
    s32 dx, dz, sq, dist, i;

    if (D_80098824 != 0) {
        return;
    }
    D_800D9BD8[0] = VSync(1);
    dx = D_800A39F0[0] - D_800A3A00[0];
    dz = D_800A39F0[2] - D_800A3A00[2];
    sq = dx * dx + dz * dz;
    dist = SquareRoot0(sq);
    if (dist != 0) {
        dist = (sq / dist + dist) >> 1;
    }
    D_80098970[0]++;
    D_80098A78[0] -= (dist * rsin(D_800A3A12[0] - ratan2(dx, dz))) / 24;
    for (i = 0; i < 11; i++, rec++) {
        s16 *hv = (s16 *)rec; /* PS1-layout: hv[6], hv[7] are the halves of the word at +0xC */

        if (((u8 *)rec)[0] & 1) {
            s32 w;

            *(u32 *)&rec->h18 = rec->wC;
            rec->w10 = rec->w4;
            rec->w14 = rec->w8;
            if ((rec->h0 >> 8) == 0) {
                s32 t = (s16)rec->h24;
                s32 a1 = *(s16 *)((u8 *)D_800A39F0 + 0x20); /* PS1-layout: the halfword before D_800A3A12 */
                s32 v;

                rec->w4 = ((((((s16)D_800A3A12[0] + (s16)rec->h1C + D_80098A78[0] / (t * t)) * 8 +
                              ((u32)((s16)rec->h20 * D_80098970[0]) >> 8)) &
                             0x7FFF)
                            << 5) *
                           t * 2);
                v = (a1 < 0x800 ? a1 : a1 - 0x1000) * 0xF0;
                w = v / 13 - *(s32 *)((u8 *)D_800A39F0 - 0x4C); /* PS1-layout: the word 0x800A39A4 */
                rec->w8 = ((s16)rec->h1E << 16) - (w << 11);
            } else {
                rec->w4 += (s16)rec->h20 << 8;
                rec->w8 += (s16)rec->h22 << 8;
            }
            func_8002366C((u8 *)rec);
        }
        if (((u8 *)rec)[0] & 2) {
            DR_MODE *mode = (DR_MODE *)pp;
            SPRT *spr;
            u32 *tbl;
            s32 cols = (s16)rec->h24, rows = (s16)rec->h26;
            s32 row, col0, col, x, y, x0;
            u32 clut = (u32)rec->h28 << 14;
            u32 code = (((u32)rec->h30 & 0xFF) << 25) | 0x64000000;
            u32 rgb = (u32)(rec->h2C | (rec->h2E << 16)) & PSX_TAG_ADDR_MASK;
            void *last;

            setlen(mode, 2);
            mode->code[0] = rec->h2A | ((rec->h30 >> 8) << 5) | 0xE1000000;
            mode->code[1] = 0;
            catPrim(mode, pp + sizeof(SPRT));
            pp += sizeof(SPRT);
            last = mode;
            row = (hv[7] < 0 ? hv[7] + 0x1F : hv[7]) >> 5;
            col0 = (hv[6] < 0 ? hv[6] + 0x1F : hv[6]) >> 5;
            y = -(s16)(hv[7] - (row << 5));
            while (y < 0xF0) {
                x0 = -(s16)(hv[6] - (((hv[6] < 0 ? hv[6] + 0x1F : hv[6]) >> 5) << 5));
                col = col0;
                x = x0;
                while (x < 0x140) {
                    spr = (SPRT *)pp;
                    tbl = PS1_P(u32, rec->p34);
                    spr->x0 = x;
                    spr->y0 = y;
                    *(u32 *)&spr->u0 = tbl[row * cols + col] + clut; /* PS1-layout: u0, v0 and clut as one word */
                    col++;
                    if (col >= cols) {
                        col = 0;
                    }
                    setlen(spr, 4);
                    catPrim(spr, pp + sizeof(SPRT));
                    x += 0x20;
                    setWH(spr, 0x20, 0x20);
                    *(u32 *)&spr->r0 = rgb | code; /* PS1-layout: r0, g0, b0 and code as one word */
                    last = spr;
                    pp += sizeof(SPRT);
                }
                row++;
                if (row >= rows) {
                    row = 0;
                }
                y += 0x20;
            }
            ot = &PS1_P(TextDB, D_80098934[0])->ot0;
            addPrims(&ot[(rec->h2E >> 8) & 0xFF], mode, last);
        }
    }
    *prim_ptr = PS1_A(pp);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80023144);
#endif

/* Wraps a scrolling background's two 32-bit coordinates (at +4 and +8) into [0, size << 21), the sizes being the halfwords at +0x24 and
 * +0x26 (the first is only wrapped while the byte at +1 is set), then copies the halfwords at +6 and +0xA to +0xC and +0xE. */
void func_8002366C(u8 *arg0) {
    s32 lim;
    s32 a, b;

    if (arg0[1] != 0) {
        lim = *(s16 *)(arg0 + 0x24) << 21; /* PS1-layout */
        while (*(s32 *)(arg0 + 4) >= lim) {
            *(s32 *)(arg0 + 4) -= lim;
        }
        while (*(s32 *)(arg0 + 4) < 0) {
            *(s32 *)(arg0 + 4) += lim;
        }
    }
    lim = *(s16 *)(arg0 + 0x26) << 21;
    while (*(s32 *)(arg0 + 8) >= lim) {
        *(s32 *)(arg0 + 8) -= lim;
    }
    while (*(s32 *)(arg0 + 8) < 0) {
        *(s32 *)(arg0 + 8) += lim;
    }
    a = *(s16 *)(arg0 + 6);
    b = *(s16 *)(arg0 + 0xA);
    *(s16 *)(arg0 + 0xC) = a;
    *(s16 *)(arg0 + 0xE) = b;
}

extern s32 D_80098824;
extern u16 D_800C0DE6[];
extern u8 D_80097C90[], D_800C0DC0[], D_800C4C48[];

#define SP_U16(o) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U32(o) (*(u32 *)MEMMAP_PTR(SCRATCHPAD(o)))

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by a test (src/pc/functest/func_80023728.c); the build keeps the asm. A handwritten function (GTE): the original loads
 * the matrix with t0/t4-t6 and a 0x28-byte frame, cc1 gives a different register use, a 0x20-byte frame and nops after every load (420 vs 396 bytes, 52 differing lines),
 * and the permuter cannot take GTE code (docs/hard.md). */
/* Proposed name Scene_view_draw (name source: behaviour; it renames when the function matches). Sets the scene's view up from a camera focus point (focus: x, y, z and a pad word),
 * a distance, a yaw and a pitch and runs the scene's model block; the SUPPORT screen runs it every frame (func_801D8524 hands it its live camera words). Unless D_80098824 is set it: copies the halfword
 * D_800C0DE6 to scratchpad byte 0x75 (the mode), aims the camera with func_80037FB4 (its four arguments are this function's), loads the GTE rotation matrix and
 * translation from the eight scratchpad words at 0x08..0x24, rotates the vector at D_800B51C4 (translation included) into scratchpad 0x1B8..0x1C0, sets 0x1BC to 0x1C0's
 * word + 0x172 and the word at 0x7C (0x02000000, or 0 while the record D_800C4C48 is running), copies a block of D_800C0DC0 to scratchpad 0x100 and of D_80097C90 to
 * 0x120, clears the words at 0x140 and 0x144 and runs the model block at SCENE_MODEL_BLOCK with the halfword at scratchpad 4 cleared (set to 1 afterwards). The first part
 * is func_800238B4's, without its timing. */
void func_80023728(s32 *focus, s32 dist, s32 yaw, s32 pitch) {
    u32 *words;
    u32 *block;
    SVECTOR pos;

    if (D_80098824 != 0) {
        return;
    }
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x75)) = D_800C0DE6[0];
    func_80037FB4(focus, dist, yaw, pitch);
    words = MEMMAP_PTR(SCRATCHPAD(8)); /* the camera's rotation and translation, eight words */
    gte_ctc2(0, words[0]);
    gte_ctc2(1, words[1]);
    gte_ctc2(2, words[2]);
    gte_ctc2(3, words[3]);
    gte_ctc2(4, words[4]);
    gte_ctc2(5, words[5]);
    gte_ctc2(6, words[6]);
    gte_ctc2(7, words[7]);
    pos.vx = *(u16 *)D_800B51C4; /* the player's position */
    pos.vy = *(u16 *)D_800B51C6;
    pos.vz = *(u16 *)D_800B51C8;
    gte_lwc2(0, &pos, 0);
    gte_lwc2(1, &pos, 4);
    gte_ld_wait();
    gte_mvmva(1, 0, 0, 0, 0);
    words = MEMMAP_PTR(SCRATCHPAD(0x1B8));
    gte_swc2(25, words, 0);
    gte_swc2(26, words, 4);
    gte_swc2(27, words, 8);
    if (D_800C4C48[0] != 0) {
        SP_U32(0x7C) = 0;
    } else {
        SP_U32(0x7C) = 0x2000000;
    }
    SP_U32(0x1BC) = SP_U32(0x1C0) + 0x172;
    func_800176DC(D_800C0DC0, MEMMAP_PTR(SCRATCHPAD(0x100)), 1);
    func_800176DC(D_80097C90, MEMMAP_PTR(SCRATCHPAD(0x120)), 1);
    SP_U16(4) = 0;
    block = MEMMAP_PTR(SCRATCHPAD(0x100));
    block[0x40 / 4] = 0;
    block[0x44 / 4] = 0;
    func_80024E94(MEMMAP_PTR(SCENE_MODEL_BLOCK), 0);
    SP_U16(4) = 1;
}

#undef SP_U16
#undef SP_U32
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80023728);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern s32 D_80098A08, D_800989AC;
extern u16 D_800C0DE6[]; /* halfwords outside the gp window ([] keeps lui addressing) */
extern u8 D_80097C90[], D_800C0DC0[], D_8009CF88[]; /* D_8009CF88: 32 slots of 0x10C bytes (PS1-layout) */
extern s32 D_800D9BE4[], D_800D9BE8[], D_800D9BEC[];
extern u8 D_800C4C48[];
void func_80020A4C(void);
void func_80020BB4(void);
void func_800272D0(s32 x, s32 y, s32 w, s32 h);
void func_80023C08(void);

#define LOAD_GTE_CTRL(m) \
    gte_ctc2(0, (m)[0]); \
    gte_ctc2(1, (m)[1]); \
    gte_ctc2(2, (m)[2]); \
    gte_ctc2(3, (m)[3]); \
    gte_ctc2(4, (m)[4]); \
    gte_ctc2(5, (m)[5]); \
    gte_ctc2(6, (m)[6]); \
    gte_ctc2(7, (m)[7])
#define SP_U8(o) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP_U32(o) (*(u32 *)MEMMAP_PTR(SCRATCHPAD(o)))

/* The frame's scene draw step, unless D_80098824 is set: loads the GTE rotation matrix and translation from the eight scratchpad words at 0x08..0x24
 * (a handwritten function in the original), clears D_80098A08 and D_800989AC, copies the byte D_800C0DE6 to scratchpad 0x75 (the mode), copies one
 * block of D_80097C90 to scratchpad 0x1D0 and runs func_80020A4C (mode 1) or func_80020BB4, timing it into D_800D9BE8. It then reloads the matrix,
 * projects the position at slot +0xAC of every live slot of the 32-slot pool D_8009CF88 (flag bit 0, byte +2 = 0x33, byte +3 = 0xFE) with RTPS and, when
 * its depth is positive, calls func_800272D0 with the screen x, y and the slot's bytes +0xA and +0xB doubled. Then it rotates the vector at
 * D_800B51C4 (translation included) into scratchpad 0x1B8..0x1C0, sets 0x1BC to 0x1C0's word + 0x172 and the word at 0x7C (0x02000000, or 0 while
 * the record D_800C4C48 is running), copies a block of D_800C0DC0 to scratchpad 0x100 and of D_80097C90 to 0x120 and runs func_80023C08, timing it
 * into D_800D9BEC. D_800D9BE4 holds the last reading. */
void func_800238B4(void) {
    u32 *m;
    u8 *p;
    s32 i;
    SVECTOR v;
    u32 sxy;
    u32 sz;

    if (D_80098824 != 0) {
        return;
    }
    m = MEMMAP_PTR(SCRATCHPAD(8));
    D_80098A08 = 0;
    D_800989AC = 0;
    SP_U8(0x75) = D_800C0DE6[0];
    LOAD_GTE_CTRL(m);
    func_800176DC(D_80097C90, MEMMAP_PTR(SCRATCHPAD(0x1D0)), 1);
    D_800D9BE4[0] = VSync(1);
    if (SP_U8(0x75) == 1) {
        func_80020A4C();
    } else {
        func_80020BB4();
    }
    D_800D9BE8[0] = (VSync(1) - D_800D9BE4[0]) & 0xFFFF;
    m = MEMMAP_PTR(SCRATCHPAD(8));
    LOAD_GTE_CTRL(m);
    p = D_8009CF88;
    for (i = 0; i < 0x20; i++, p += 0x10C) { /* PS1-layout */
        if (p[2] == 0x33 && (p[0] & 1) != 0 && p[3] == 0xFE) {
            v = *(SVECTOR *)(p + 0xAC);
            gte_lwc2(0, &v, 0);
            gte_lwc2(1, &v, 4);
            gte_ld_wait();
            gte_rtps();
            gte_swc2(14, &sxy, 0);
            gte_swc2(7, &sz, 0);
            if ((s32)sz > 0) {
                func_800272D0((s16)sxy, (s16)(sxy >> 16), p[0xA] << 1, p[0xB] << 1);
            }
        }
    }
    v.vx = *(u16 *)D_800B51C4;
    v.vy = *(u16 *)D_800B51C6;
    v.vz = *(u16 *)D_800B51C8;
    gte_lwc2(0, &v, 0);
    gte_lwc2(1, &v, 4);
    gte_ld_wait();
    gte_mvmva(1, 0, 0, 0, 0);
    m = MEMMAP_PTR(SCRATCHPAD(0x1B8));
    gte_swc2(25, m, 0);
    gte_swc2(26, m, 4);
    gte_swc2(27, m, 8);
    if (D_800C4C48[0] != 0) {
        SP_U32(0x7C) = 0;
    } else {
        SP_U32(0x7C) = 0x2000000;
    }
    SP_U32(0x1BC) = SP_U32(0x1C0) + 0x172;
    func_800176DC(D_800C0DC0, MEMMAP_PTR(SCRATCHPAD(0x100)), 1);
    func_800176DC(D_80097C90, MEMMAP_PTR(SCRATCHPAD(0x120)), 1);
    D_800D9BE4[0] = VSync(1);
    func_80023C08();
    D_800D9BEC[0] = (VSync(1) - D_800D9BE4[0]) & 0xFFFF;
}

#undef LOAD_GTE_CTRL
#undef SP_U8
#undef SP_U32
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800238B4);
#endif

void func_80024BAC(void *block, s32 mode);
void func_800267AC(void *block, s32 mode);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matching stopped at 33 differing lines (244 vs 232 bytes): cc1 merges the common call tails of modes 2 and 3 in the original, not in
 * this C. */
/* Resets the scratchpad halfword at +4 (to 0x400 in the default mode, else 0) and runs the per-mode set-up on the two 0x100-byte blocks that
 * start at STAGE_CLEAR_LOW_FIRST (contents not identified), the mode being the scratchpad byte at 0x75: 1 and the default use
 * func_80024BAC (the default takes the second block as mode 1 too), 2 and 3 use func_800267AC. */
void func_80023C08(void) {
    u8 mode = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x75));

    switch (mode) {
    case 1:
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(4)) = 0;
        func_80024BAC(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), 1);
        func_80024BAC(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST + 0x100), 1);
        break;
    case 2:
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(4)) = 0;
        func_800267AC(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), 2);
        func_800267AC(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST + 0x100), 2);
        break;
    case 3:
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(4)) = 0;
        func_800267AC(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), 3);
        func_800267AC(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST + 0x100), 3);
        break;
    default:
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(4)) = 0x400;
        func_80024BAC(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), 0);
        func_80024BAC(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST + 0x100), 1);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80023C08);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80023CF0);

void func_80023EA8(u8 *arg0);

/* A ModelFn (reached through D_80089890; depth is unused). A model block's draw (the same walk as func_80025874): the head word gives the
 * number of entries (bits 8..13, counted two per entry) and the word offset of the first one (bits 0..7, past the head and the three words that
 * follow it); copies those three words into the scratchpad words 0x1C8..0x1D0 and calls func_80023EA8 for each 8-byte entry (tested after the call). `i` is the head word first, then the entry counter. */
void func_80023E1C(u8 *arg0, s32 depth) {
    u32 i = *(u32 *)arg0;
    u32 n = (i & 0x3F00) >> 7;
    u32 off = (i & 0xFF) * 4;
    u8 *p;

    i = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C8)) = *(u32 *)(arg0 + 4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1CC)) = *(u32 *)(arg0 + 8);
    p = arg0 + (off + 4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1D0)) = *(u32 *)(arg0 + 0xC);
    do {
        func_80023EA8(p);
        i += 2;
        p += 8; /* PS1-layout: the 8-byte entries of the block's list */
    } while (i < n);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by pc_functest (src/pc/functest/func_80023EA8.c); the match is not attempted (1,988 B with the GTE and the scratchpad). */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
#define SW(o) (*(u32 *)SPAD(o))
#define SB(w, k) ((s32)(s8)((w) >> (8 * (k))))
#define UB(w, k) ((s32)(((w) >> (8 * (k))) & 0xFF))
#define SHL(v, n) ((s32)((u32)(v) << ((n) & 31)))

u32 func_8002466C(void);

/* The sibling of func_80025900 for one pair of words of a model block (a colour list word and a face list word, laid out as there) that keeps its screen test:
 * the same faces, transform, screen-edge test, depth and drawing step, but with no tint (and none of the back-face darkening), and with a back face handled
 * as func_80024F30 does: a face whose NCLIP is zero or negative is dropped unless bit 30 is set, and then its NCLIP is negated (zero stays zero) and it is
 * drawn like a front face. Per face: RTPT (RTPS for the fourth corner) at scratchpad 0x198, the corners' screen xy at 0x160 (dropped when no corner and neither
 * diagonal's midpoint is on the 320 x 240 screen), the depth that orders it (bit 31: the deepest corner, else the average of the deepest and the mean unless bit 27
 * gives the deepest - 0x10; a face not deeper than 0xC0 is dropped, bit 31 not), the DPCS colour with the fog byte from the table at scratchpad 0x100 (a head face
 * only), and then either one POLY_FT4 of 0x28 bytes, or, for a big or skewed one (bit 29 only near), the 3 x 3 split func_8002466C, linked into the ordering table
 * at depth / 8 (a chained face, bit 28, right after the previous head primitive; no head at all drops it: the asm would write through address 1, a chained face
 * first in an entry, which traps on the PS1). */
void func_80023EA8(u8 *arg0) {
    u32 w0 = *(u32 *)arg0;
    u32 w1 = *(u32 *)(arg0 + 4);
    u32 n = w1 >> 24;
    u8 *rec = PS1_P(u8, (w1 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
    u8 *col = PS1_P(u8, (w0 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
    u32 clutw = SW(0x1C8 + ((w0 >> 22) & 0x3C));
    s32 scale = *(u8 *)SPAD(0x74);
    s32 sh = (w0 >> 28) + scale;
    s32 fogsh = 9 + scale;
    s32 x = SHL(*(s16 *)SPAD(0x140), scale);
    s32 y = SHL(*(s16 *)SPAD(0x142), scale);
    s32 z = SHL(*(s16 *)SPAD(0x144), scale);
    u32 head = 1;
    SVECTOR *V = SPAD(0x198);
    s16 *sc = SPAD(0x160);

    SW(0x1FC) = n;
    SW(0x158) = clutw & 0xFFFF0000;
    SW(0x15C) = clutw << 16;
    while (n != 0) {
        u32 fl = *(u32 *)rec;
        u32 A = *(u32 *)(rec + 4);
        u32 B = *(u32 *)(rec + 8);
        u32 C = *(u32 *)(rec + 12);
        u32 u0, u1;
        u32 *p;
        s32 mac, zs[4], depth, near, far, i, minx, maxx, miny, maxy;

        n--;
        if ((fl & 0x10000000) && head < 2) { /* 1: nothing drawn yet (the original would write through address 1) */
            goto next;
        }
        V[0].vx = SHL(SB(A, 0), sh) + x;
        V[0].vy = y - SHL(UB(A, 1), sh);
        V[0].vz = SHL(SB(A, 2), sh) + z;
        V[1].vx = SHL(SB(A, 3), sh) + x;
        V[1].vz = SHL(SB(B, 1), sh) + z;
        V[2].vx = SHL(SB(B, 2), sh) + x;
        V[1].vy = y - SHL(UB(B, 0), sh);
        V[2].vy = y - SHL(UB(B, 3), sh);
        V[2].vz = SHL(SB(C, 0), sh) + z;
        gte_lwc2(0, V, 0);
        gte_lwc2(1, V, 4);
        gte_lwc2(2, V, 8);
        gte_lwc2(3, V, 12);
        gte_lwc2(4, V, 16);
        gte_lwc2(5, V, 20);
        gte_ld_wait();
        gte_rtpt();
        V[3].vx = SHL(SB(C, 1), sh) + x;
        V[3].vy = y - SHL(UB(C, 2), sh);
        V[3].vz = SHL(SB(C, 3), sh) + z;
        gte_ld_wait();
        gte_nclip();
        SW(0x14C) = fl;
        mac = gte_mfc2(24);
        if (mac <= 0) {
            if (!(fl & 0x40000000)) {
                goto cull;
            }
            mac = -mac;
        }
        p = PS1_P(u32, SW(0x70));
        gte_swc2(12, p, 8);
        gte_swc2(13, p, 0x10);
        gte_swc2(14, p, 0x18);
        gte_swc2(12, SPAD(0x160), 0);
        gte_swc2(13, SPAD(0x164), 0);
        gte_swc2(14, SPAD(0x168), 0);
        gte_lwc2(0, V, 24);
        gte_lwc2(1, V, 28);
        gte_ld_wait();
        gte_rtps();
        SW(0x154) = (fl & 0x2FFFFFF) | 0x2C000000;
        gte_swc2(14, p, 0x20);
        gte_swc2(14, SPAD(0x16C), 0);
        zs[0] = gte_mfc2(16);
        zs[1] = gte_mfc2(17);
        zs[2] = gte_mfc2(18);
        zs[3] = gte_mfc2(19);
        {
            s32 on = 0;

            for (i = 0; i < 4; i++) {
                if ((u16)sc[2 * i] < 0x140 && (u16)sc[2 * i + 1] < 0xF0) {
                    on = 1;
                }
            }
            if (!on) {
                if ((u32)((sc[0] + sc[6]) >> 1) < 0x140 && (u32)((sc[1] + sc[7]) >> 1) < 0xF0) {
                    on = 1;
                } else if ((u32)((sc[2] + sc[4]) >> 1) < 0x140 && (u32)((sc[3] + sc[5]) >> 1) < 0xF0) {
                    on = 1;
                }
            }
            if (!on) {
                goto cull;
            }
        }
        near = zs[0] < zs[1] ? zs[0] : zs[1];
        far = zs[0] < zs[1] ? zs[1] : zs[0];
        {
            s32 n2 = zs[2] < zs[3] ? zs[2] : zs[3];
            s32 f2 = zs[2] < zs[3] ? zs[3] : zs[2];

            if (n2 < near) {
                near = n2;
            }
            if (far < f2) {
                far = f2;
            }
        }
        depth = zs[0];
        if ((s32)fl < 0) {
            if (!(fl & 0x08000000)) {
                depth = far;
            }
        } else {
            if (far < 0xC1) {
                goto cull;
            }
            if (fl & 0x08000000) {
                depth = far - 0x10;
            } else {
                depth = (far + ((zs[0] + zs[1] + zs[2] + zs[3]) >> 2)) >> 1;
            }
        }
        if (!(fl & 0x10000000)) {
            gte_mtc2(6, SW(0x154));
            gte_ld_wait();
            gte_dpcs();
            SW(0x148) = (u32) * ((u8 *)SPAD(0x100) + ((depth >> fogsh) & 0x1F)) << 16;
            SW(0x154) = gte_mfc2(22);
        }
        if ((s32)fl < 0 && (fl & 0x08000000)) {
            depth = 0x3E80;
        }
        u0 = *(u32 *)col;
        u1 = *(u32 *)(col + 4);
        if ((fl & 0x20000000) && near >= 0x181) {
            goto draw;
        }
        if (mac < 0x201) {
            goto draw;
        }
        if (mac < 0x801 && (u32)(((sc[0] + sc[6] - sc[2] - sc[4]) >> 1) + 3) < 7 && (u32)(((sc[1] + sc[7] - sc[3] - sc[5]) >> 1) + 3) < 7) {
            goto draw;
        }
        /* the 3 x 3 split, linked into the OT slot of the depth or after the head primitive */
        if (fl & 0x10000000) {
            SW(0x13C) = head;
        } else {
            SW(0x13C) = SW(0x3C) + ((depth >> 3) << 2);
        }
        SW(0x188) = u0;
        SW(0x18C) = u1;
        {
            u32 last = func_8002466C();

            if (!(fl & 0x10000000)) {
                head = last;
            }
        }
        goto next;
    draw:
        p[5] = (u0 >> 16) | SW(0x15C);
        p[7] = u1 & 0xFFFF;
        p[9] = u1 >> 16;
        if (fl & 0x10000000) {
            u32 *hp = PS1_P(u32, head);

            setaddr(p, getaddr(hp));
            setlen(p, getlen(hp) | 9);
            catPrim(hp, p);
            setlen(hp, 9);
        } else {
            u32 *slot = PS1_P(u32, SW(0x3C)) + (depth >> 3);

            addPrimLen(slot, p, 9);
        }
        p[3] = (u0 & 0xFFFF) | SW(0x158) | SW(0x148);
        if (!(fl & 0x10000000)) {
            head = PS1_A(p);
        }
        p[1] = SW(0x154);
        SW(0x70) += 0x28;
        goto next;
    cull:
        if (!(fl & 0x10000000)) {
            head = 0;
        }
    next:
        rec += 0x10; /* PS1-layout: 16-byte face records */
        col += 8;    /* PS1-layout: 8-byte colour records */
    }
}
#undef SHL
#undef UB
#undef SB
#undef SW
#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80023EA8);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))

/* Splits the textured quad whose four corners (SVECTORs) are at scratchpad 0x198, 0x1A0, 0x1A8 and 0x1B0 (A, B, C, D; their screen positions are the
 * words 0..3 of the table at 0x160, their texture bytes (u, v) the halfwords 0..3 of the table at 0x188) into the 3 x 3 grid: projects the
 * midpoints AB, AC, DB (table entries 4, 5, 7), the centre (6) and DC (8) with RTPT, takes the texture coordinates of the midpoints by the same
 * averaging, and builds from the index lists in the scratchpad (four quads at 0x120, four triangles at 0x130) four POLY_FT4 and, for each triangle
 * that NCLIP finds front-facing, a POLY_FT3, from the write pointer at scratchpad 0x70, the colour words at 0x154 (0x150: the same with the quad
 * bit cleared), the clut word 0x158 | 0x148 and the tpage word 0x15C. The chain is linked in the ordering table slot whose address is at 0x13C. Returns
 * the address of the last quad (the first plus 0x78). The texture bytes of the last midpoint overwrite corner A's x (a shared scratchpad area). */
u32 func_8002466C(void) {
    s16 *c = SPAD(0x198);
    s16 sv[12]; /* V0 at 0, V1 at 4, V2 at 8 (halfword indices); slots 3, 7, 11 are never loaded */
    u8 *uvb = SPAD(0x188);
    u32 *xy = SPAD(0x160);
    u16 *uv = SPAD(0x188);
    u8 *ix;
    u32 *wp = SPAD(0x70);
    u32 clut, a, lastq = 0, last;
    s32 ax, ay, az, bx, by, bz, cx, cy, cz, dx, dy, dz;
    s32 mx, my, mz, nx, ny, nz;
    s32 u0, v0, u1, v1, u2, v2, u3, v3, k;
    s32 mac0;
    u32 *slot;

    sv[3] = sv[7] = sv[11] = 0; /* the original leaves the pad halves as they were on the stack */
    ax = c[0];
    ay = c[1];
    az = c[2];
    bx = c[4];
    by = c[5];
    bz = c[6];
    cx = c[8];
    cy = c[9];
    cz = c[10];
    dx = c[12];
    dy = c[13];
    dz = c[14];
    *(u32 *)SPAD(0x150) = *(u32 *)SPAD(0x154) & 0xF7FFFFFF;
    sv[0] = (ax + bx) >> 1;
    sv[1] = (ay + by) >> 1;
    sv[2] = (az + bz) >> 1;
    mx = (ax + cx) >> 1;
    my = (ay + cy) >> 1;
    mz = (az + cz) >> 1;
    nx = (dx + bx) >> 1;
    ny = (dy + by) >> 1;
    nz = (dz + bz) >> 1;
    sv[4] = mx;
    sv[5] = my;
    sv[6] = mz;
    sv[8] = nx;
    sv[9] = ny;
    sv[10] = nz;
    gte_lwc2(0, sv, 0);
    gte_lwc2(1, sv, 4);
    gte_lwc2(2, sv, 8);
    gte_lwc2(3, sv, 12);
    gte_lwc2(4, sv, 16);
    gte_lwc2(5, sv, 20);
    gte_ld_wait();
    gte_rtpt();
    sv[0] = (mx + nx) >> 1;
    sv[1] = (my + ny) >> 1;
    sv[2] = (mz + nz) >> 1;
    sv[4] = (dx + cx) >> 1;
    sv[5] = (dy + cy) >> 1;
    sv[6] = (dz + cz) >> 1;
    gte_swc2(12, SPAD(0x170), 0);
    gte_swc2(13, SPAD(0x174), 0);
    gte_swc2(14, SPAD(0x17C), 0);
    gte_lwc2(0, sv, 0);
    gte_lwc2(1, sv, 4);
    gte_lwc2(2, sv, 8);
    gte_lwc2(3, sv, 12);
    gte_lwc2(4, sv, 16);
    gte_lwc2(5, sv, 20);
    gte_ld_wait();
    gte_rtpt();
    u0 = uvb[0];
    v0 = uvb[1];
    u1 = uvb[2];
    v1 = uvb[3];
    u2 = uvb[4];
    u3 = uvb[6];
    uvb[8] = (u0 + u1) >> 1;
    uvb[9] = (v0 + v1) >> 1;
    uvb[10] = (u0 + u2) >> 1;
    uvb[14] = (u1 + u3) >> 1;
    v2 = uvb[5];
    v3 = uvb[7];
    uvb[11] = (v0 + v2) >> 1;
    uvb[15] = (v1 + v3) >> 1;
    uvb[16] = (u2 + u3) >> 1; /* 0x198: also the low byte of A.x */
    uvb[17] = (v2 + v3) >> 1;
    uvb[12] = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
    uvb[13] = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
    gte_swc2(12, SPAD(0x178), 0);
    gte_swc2(13, SPAD(0x180), 0);
    clut = *(u32 *)SPAD(0x158) | *(u32 *)SPAD(0x148);
    ix = SPAD(0x120);
    for (k = 0; k < 4; k++, ix += 4) {
        u32 *p;

        a = *wp;
        p = PS1_P(u32, a);
        *wp = a + 0x28;
        setlen(p, 9);
        catPrim(p, (u8 *)p + 0x28);
        p[2] = xy[ix[0]];
        p[4] = xy[ix[1]];
        p[6] = xy[ix[2]];
        p[8] = xy[ix[3]];
        p[1] = *(u32 *)SPAD(0x154);
        p[3] = uv[ix[0]] | clut;
        p[5] = uv[ix[1]] | *(u32 *)SPAD(0x15C);
        p[7] = uv[ix[2]];
        p[9] = uv[ix[3]];
        lastq = a;
    }
    last = lastq;
    ix = SPAD(0x130);
    for (k = 0; k < 4; k++, ix += 3) {
        u32 *p;

        gte_mtc2(12, xy[ix[0]]);
        gte_mtc2(14, xy[ix[2]]);
        gte_mtc2(13, xy[ix[1]]);
        gte_ld_wait();
        gte_nclip();
        gte_swc2(24, &mac0, 0);
        if (mac0 > 0) {
            a = *wp;
            p = PS1_P(u32, a);
            *wp = a + 0x20;
            setlen(p, 7);
            catPrim(p, (u8 *)p + 0x20);
            p[2] = xy[ix[0]];
            p[4] = xy[ix[1]];
            p[6] = xy[ix[2]];
            p[1] = *(u32 *)SPAD(0x150);
            p[3] = uv[ix[0]] | clut;
            p[5] = uv[ix[1]] | *(u32 *)SPAD(0x15C);
            p[7] = uv[ix[2]];
            last = a;
        }
    }
    slot = PS1_P(u32, *(u32 *)SPAD(0x13C));
    addPrims(slot, PS1_P(u32, lastq - 0x78), PS1_P(u32, last));
    return lastq;
}
#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002466C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand (the two bodies are identical apart from their names) and by
 * make nonmatching-check; the title-rung RAM compare (M7) is pending. */
/* The original has two byte-for-byte copies of the model walk: this one and func_800267AC. Both are the same C, so this one forwards. */
void func_80024BAC(void *block, s32 mode) {
    func_800267AC(block, mode);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80024BAC);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80024D4C);

void func_80024F30(u32 *block);

/* The scratchpad from 0x100: the words the block's first n words are copied to start 0xC8 in. */
typedef struct {
    u8 pad[0xC8];
    u32 w[1];
} ScratchWords;
PS1_LAYOUT(ScratchWords, 0xCC);

/* A ModelFn (reached through D_80089890; depth is unused). Runs a block of the form [header, n words, pairs...]: the header's low byte is
 * n and bits 8..13 (shifted right by 7, so twice the field) the pair-word count m. The n words go to the scratchpad words from 0x1C8;
 * then func_80024F30 is called on every second word of the rest, m / 2 times, rounded up to at least once. */
void func_80024E94(u8 *data, s32 depth) {
    u32 *block = (u32 *)data;
    u32 i, n, m;
    u32 *p;

    i = block[0];
    m = (i & 0x3F00) >> 7;
    n = i & 0xFF;
    for (i = 0; i < n; i++) {
        ((ScratchWords *)MEMMAP_PTR(SCRATCHPAD(0x100)))->w[i] = block[1 + i];
    }
    i = 0;
    p = block + 1 + n;
    do {
        func_80024F30(p);
        i += 2;
        p += 2;
    } while (i < m);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
#define SW(o) (*(u32 *)SPAD(o))
#define SB(w, k) ((s32)(s8)((w) >> (8 * (k))))
#define UB(w, k) ((s32)(((w) >> (8 * (k))) & 0xFF))

/* The sibling of func_80025900 for one pair of words of a model block (a colour list word and a face list word, laid out as there):
 * the same faces, the same transform and depth, but with no screen-edge test, with a back face (negative NCLIP, or zero) kept only
 * when bit 30 is set, and a different tail. A face goes straight to the drawing step only if it has bit 29 and either its nearest
 * depth is at least 0x181 or it also has bit 24 (bit 24 without bit 29 does not take the shortcut). Every other face goes through the
 * tint test and the size test (one POLY_FT4 of 0x28 bytes, or the 3 x 3 split func_8002466C), as in func_80025900. The drawing step
 * builds the primitive's tag from the slot it goes into (the slot's length byte or'ed with 9); a chained face (bit 28) is linked right
 * after the previous head primitive with length 9. In the non-chained direct-draw step only, a face with bit 24 draws no primitive: it
 * leaves the slot link and the primitive pointer alone and makes the slot the head. Reached by func_80024E94 once per pair. */
void func_80024F30(u32 *pair) {
    u32 w0 = pair[0];
    u32 w1 = pair[1];
    u32 n = w1 >> 24;
    u8 *rec = PS1_P(u8, (w1 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE); /* PS1-layout: 0x10-byte face records */
    u8 *col = PS1_P(u8, (w0 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE); /* PS1-layout: 8-byte uv records */
    u32 clutw = SW(0x1C8 + ((w0 >> 22) & 0x3C));
    s32 scale = *(u8 *)SPAD(0x74);
    s32 sh = (w0 >> 28) + scale;
    s32 fogsh = 9 + scale;
    s32 x = *(s16 *)SPAD(0x140) << scale;
    s32 y = *(s16 *)SPAD(0x142) << scale;
    s32 z = *(s16 *)SPAD(0x144) << scale;
    u32 head = 1;
    SVECTOR *V = SPAD(0x198);
    s16 *sc = SPAD(0x160);

    SW(0x1FC) = n;
    SW(0x158) = clutw & 0xFFFF0000;
    SW(0x15C) = clutw << 16;
    while (n != 0) {
        u32 fl = *(u32 *)rec;
        u32 A = *(u32 *)(rec + 4);
        u32 B = *(u32 *)(rec + 8);
        u32 C = *(u32 *)(rec + 12);
        u32 u0, u1;
        u32 *p;
        s32 mac, zs[4], depth, near, far, minx, maxx, miny, maxy;

        n--;
        /* head 0: the previous face was dropped; 1: nothing drawn yet (the original would write through address 1) */
        if ((fl & 0x10000000) && head < 2) {
            goto next;
        }
        V[0].vx = (SB(A, 0) << sh) + x;
        V[0].vy = y - (UB(A, 1) << sh);
        V[0].vz = (SB(A, 2) << sh) + z;
        V[1].vx = (SB(A, 3) << sh) + x;
        V[1].vz = (SB(B, 1) << sh) + z;
        V[2].vx = (SB(B, 2) << sh) + x;
        V[1].vy = y - (UB(B, 0) << sh);
        V[2].vy = y - (UB(B, 3) << sh);
        V[2].vz = (SB(C, 0) << sh) + z;
        gte_lwc2(0, V, 0);
        gte_lwc2(1, V, 4);
        gte_lwc2(2, V, 8);
        gte_lwc2(3, V, 12);
        gte_lwc2(4, V, 16);
        gte_lwc2(5, V, 20);
        gte_ld_wait();
        gte_rtpt();
        V[3].vx = (SB(C, 1) << sh) + x;
        V[3].vy = y - (UB(C, 2) << sh);
        V[3].vz = (SB(C, 3) << sh) + z;
        gte_ld_wait();
        gte_nclip();
        SW(0x14C) = fl;
        mac = gte_mfc2(24);
        if (mac <= 0) {
            if (!(fl & 0x40000000)) {
                goto cull;
            }
            mac = -mac;
        }
        p = PS1_P(u32, SW(0x70));
        gte_swc2(12, p, 8);
        gte_swc2(13, p, 0x10);
        gte_swc2(14, p, 0x18);
        gte_swc2(12, SPAD(0x160), 0);
        gte_swc2(13, SPAD(0x164), 0);
        gte_swc2(14, SPAD(0x168), 0);
        gte_lwc2(0, V, 24);
        gte_lwc2(1, V, 28);
        gte_ld_wait();
        gte_rtps();
        SW(0x154) = (fl & 0x2FFFFFF) | 0x2C000000;
        gte_swc2(14, p, 0x20);
        gte_swc2(14, SPAD(0x16C), 0);
        zs[0] = gte_mfc2(16);
        zs[1] = gte_mfc2(17);
        zs[2] = gte_mfc2(18);
        zs[3] = gte_mfc2(19);
        near = zs[0] < zs[1] ? zs[0] : zs[1];
        far = zs[0] < zs[1] ? zs[1] : zs[0];
        {
            s32 n2 = zs[2] < zs[3] ? zs[2] : zs[3];
            s32 f2 = zs[2] < zs[3] ? zs[3] : zs[2];

            if (n2 < near) {
                near = n2;
            }
            if (far < f2) {
                far = f2;
            }
        }
        depth = zs[0];
        if ((s32)fl < 0) {
            if (!(fl & 0x08000000)) {
                depth = far;
            }
        } else {
            if (far < 0xC1) {
                goto cull;
            }
            if (fl & 0x08000000) {
                depth = far - 0x10;
            } else {
                depth = (far + ((zs[0] + zs[1] + zs[2] + zs[3]) >> 2)) >> 1;
            }
        }
        if (!(fl & 0x10000000)) {
            gte_mtc2(6, SW(0x154));
            gte_ld_wait();
            gte_dpcs();
            SW(0x148) = (u32) * ((u8 *)SPAD(0x100) + ((depth >> fogsh) & 0x1F)) << 16;
            SW(0x154) = gte_mfc2(22);
        }
        if ((s32)fl < 0 && (fl & 0x08000000)) {
            depth = 0x3E80;
        }
        u0 = *(u32 *)col;
        u1 = *(u32 *)(col + 4);
        if ((fl & 0x20000000) && (near >= 0x181 || (fl & 0x01000000))) {
            goto draw;
        }
        if ((s32)fl > 0 && far < (s32)SW(0x1C0)) {
            minx = sc[0] < sc[2] ? sc[0] : sc[2];
            maxx = sc[0] < sc[2] ? sc[2] : sc[0];
            near = sc[4] < sc[6] ? sc[4] : sc[6];
            far = sc[4] < sc[6] ? sc[6] : sc[4];
            if (near < minx) {
                minx = near;
            }
            if (maxx < far) {
                maxx = far;
            }
            if (maxx >= 0x97 && minx < 0xAA) {
                miny = sc[1] < sc[3] ? sc[1] : sc[3];
                maxy = sc[1] < sc[3] ? sc[3] : sc[1];
                near = sc[5] < sc[7] ? sc[5] : sc[7];
                far = sc[5] < sc[7] ? sc[7] : sc[5];
                if (near < miny) {
                    miny = near;
                }
                if (maxy < far) {
                    maxy = far;
                }
                if (maxy >= 0x79 && miny < 0xA0) {
                    SW(0x154) |= SW(0x7C);
                }
            }
        }
        if (mac < 0x201) {
            goto draw;
        }
        if (mac < 0x801 && (u32)(((sc[0] + sc[6] - sc[2] - sc[4]) >> 1) + 3) < 7 && (u32)(((sc[1] + sc[7] - sc[3] - sc[5]) >> 1) + 3) < 7) {
            goto draw;
        }
        /* the 3 x 3 split, linked into the OT slot of the depth or after the head primitive */
        if (fl & 0x10000000) {
            SW(0x13C) = head;
        } else {
            SW(0x13C) = SW(0x3C) + ((depth >> 3) << 2);
        }
        SW(0x188) = u0;
        SW(0x18C) = u1;
        {
            u32 last = func_8002466C();

            if (!(fl & 0x10000000)) {
                head = last;
            }
        }
        goto next;
    draw:
        p[5] = (u0 >> 16) | SW(0x15C);
        p[7] = u1 & 0xFFFF;
        p[9] = u1 >> 16;
        if (fl & 0x10000000) {
            u32 *hp = PS1_P(u32, head);

            setaddr(p, getaddr(hp));
            setlen(p, 9);
            catPrim(hp, p);
        } else {
            u32 *slot = PS1_P(u32, SW(0x3C)) + (depth >> 3);

            setaddr(p, getaddr(slot));
            setlen(p, getlen(slot) | 9);
            if (fl & 0x01000000) { /* no primitive: the slot becomes the head */
                head = PS1_A(slot);
                goto next;
            }
            catPrim(slot, p);
            setlen(slot, 0);
        }
        p[3] = (u0 & 0xFFFF) | SW(0x158) | SW(0x148);
        if (!(fl & 0x10000000)) {
            head = PS1_A(p);
        }
        p[1] = SW(0x154);
        SW(0x70) += 0x28;
        goto next;
    cull:
        if (!(fl & 0x10000000)) {
            head = 0;
        }
    next:
        rec += 0x10;
        col += 8;
    }
}
#undef UB
#undef SB
#undef SW
#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80024F30);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80025748);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
void func_80025900(u8 *arg0);

/* A ModelFn (reached through D_80089890 entries 8, 9 and 11; depth is unused). Draws a model block: the head word gives the number of
 * entries (bits 8..13) and the word offset of the first one (bits 0..7, past the head and the three words that follow it); copies
 * those three words into the scratchpad words 0x1C8..0x1D0 and calls func_80025900 once for each 8-byte entry (the loop is tested
 * after the call: the first entry is drawn even when the count is zero). */
void func_80025874(u8 *arg0, s32 depth) {
    u32 head = *(u32 *)arg0; /* PS1-layout */
    u32 i = 0;
    u32 count = (head & 0x3F00) >> 7; /* two per entry */
    u8 *entry = arg0 + ((head & 0xFF) * 4 + 4);

    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C8)) = *(u32 *)(arg0 + 4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1CC)) = *(u32 *)(arg0 + 8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1D0)) = *(u32 *)(arg0 + 0xC);
    do {
        func_80025900(entry);
        i += 2;
        entry += 8;
    } while (i < count);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80025874);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
#define SW(o) (*(u32 *)SPAD(o))
#define SB(w, k) ((s32)(s8)((w) >> (8 * (k))))
#define UB(w, k) ((s32)(((w) >> (8 * (k))) & 0xFF))

/* Draws the quad faces of one 8-byte entry of the tile map (the entry as in func_80025874: a colour list word and a face list word, whose top bits are the
 * shift / the clut word index and the face count; the clut / tpage word comes from the table func_80025874 filled at scratchpad 0x1C8). The cell origin is the three
 * halfwords at scratchpad 0x140; a face is a flag word and 12 bytes of corner offsets (x / y / z bytes, y subtracted, shifted by the entry's shift plus the
 * scale byte of scratchpad 0x74) with two uv words from the colour list. Per face: RTPT (RTPS for the fourth corner) at scratchpad 0x198, NCLIP (zero drops it;
 * a negative one is the back face: kept only when its nearest depth is over the word at scratchpad 0x1C0, and then as a fixed dark colour; bit 30 makes either
 * facing count), the corners' screen xy at 0x160 (dropped when no corner and neither diagonal's midpoint is on the 320 x 240 screen), the depth that orders it (bit 31:
 * the deepest corner, else the average of the deepest and the mean unless bit 27 gives the deepest - 0x10; a face not deeper than 0xC0 is dropped, bit 31 not),
 * the DPCS colour with the fog byte from the table at scratchpad 0x100 (a head face only), a tint when a face with flags > 0 nearer than the word at 0x1C0 lies over the
 * screen centre, and then either one POLY_FT4 of 0x28 bytes, or, for a big or skewed one (bit 29 only near), the 3 x 3 split func_8002466C, linked into the
 * ordering table at depth / 8 (a chained face, bit 28, right after the previous head primitive; no head at all drops it). */
void func_80025900(u8 *arg0) {
    u32 w0 = *(u32 *)arg0;
    u32 w1 = *(u32 *)(arg0 + 4);
    u32 n = w1 >> 24;
    u8 *rec = PS1_P(u8, (w1 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
    u8 *col = PS1_P(u8, (w0 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
    u32 clutw = SW(0x1C8 + ((w0 >> 22) & 0x3C));
    s32 scale = *(u8 *)SPAD(0x74);
    s32 sh = (w0 >> 28) + scale;
    s32 fogsh = 9 + scale;
    s32 x = *(s16 *)SPAD(0x140) << scale;
    s32 y = *(s16 *)SPAD(0x142) << scale;
    s32 z = *(s16 *)SPAD(0x144) << scale;
    u32 head = 1;
    SVECTOR *V = SPAD(0x198);
    s16 *sc = SPAD(0x160);

    SW(0x1FC) = n;
    SW(0x158) = clutw & 0xFFFF0000;
    SW(0x15C) = clutw << 16;
    while (n != 0) {
        u32 fl = *(u32 *)rec;
        u32 A = *(u32 *)(rec + 4);
        u32 B = *(u32 *)(rec + 8);
        u32 C = *(u32 *)(rec + 12);
        u32 u0, u1;
        u32 *p;
        s32 mac, zs[4], depth, near, far, i, minx, maxx, miny, maxy;

        n--;
        if ((fl & 0x10000000) && head < 2) { /* 1: nothing drawn yet (the original would write through address 1) */
            goto next;
        }
        V[0].vx = (SB(A, 0) << sh) + x;
        V[0].vy = y - (UB(A, 1) << sh);
        V[0].vz = (SB(A, 2) << sh) + z;
        V[1].vx = (SB(A, 3) << sh) + x;
        V[1].vz = (SB(B, 1) << sh) + z;
        V[2].vx = (SB(B, 2) << sh) + x;
        V[1].vy = y - (UB(B, 0) << sh);
        V[2].vy = y - (UB(B, 3) << sh);
        V[2].vz = (SB(C, 0) << sh) + z;
        gte_lwc2(0, V, 0);
        gte_lwc2(1, V, 4);
        gte_lwc2(2, V, 8);
        gte_lwc2(3, V, 12);
        gte_lwc2(4, V, 16);
        gte_lwc2(5, V, 20);
        gte_ld_wait();
        gte_rtpt();
        V[3].vx = (SB(C, 1) << sh) + x;
        V[3].vy = y - (UB(C, 2) << sh);
        V[3].vz = (SB(C, 3) << sh) + z;
        gte_ld_wait();
        gte_nclip();
        SW(0x14C) = fl;
        mac = gte_mfc2(24);
        if (mac == 0) {
            goto cull;
        }
        if (mac < 0 && (fl & 0x40000000)) {
            mac = -mac;
        }
        p = PS1_P(u32, SW(0x70));
        gte_swc2(12, p, 8);
        gte_swc2(13, p, 0x10);
        gte_swc2(14, p, 0x18);
        gte_swc2(12, SPAD(0x160), 0);
        gte_swc2(13, SPAD(0x164), 0);
        gte_swc2(14, SPAD(0x168), 0);
        gte_lwc2(0, V, 24);
        gte_lwc2(1, V, 28);
        gte_ld_wait();
        gte_rtps();
        SW(0x154) = (fl & 0x2FFFFFF) | 0x2C000000;
        gte_swc2(14, p, 0x20);
        gte_swc2(14, SPAD(0x16C), 0);
        zs[0] = gte_mfc2(16);
        zs[1] = gte_mfc2(17);
        zs[2] = gte_mfc2(18);
        zs[3] = gte_mfc2(19);
        {
            s32 on = 0;

            for (i = 0; i < 4; i++) {
                if ((u16)sc[2 * i] < 0x140 && (u16)sc[2 * i + 1] < 0xF0) {
                    on = 1;
                }
            }
            if (!on) {
                if ((u32)((sc[0] + sc[6]) >> 1) < 0x140 && (u32)((sc[1] + sc[7]) >> 1) < 0xF0) {
                    on = 1;
                } else if ((u32)((sc[2] + sc[4]) >> 1) < 0x140 && (u32)((sc[3] + sc[5]) >> 1) < 0xF0) {
                    on = 1;
                }
            }
            if (!on) {
                goto cull;
            }
        }
        near = zs[0] < zs[1] ? zs[0] : zs[1];
        far = zs[0] < zs[1] ? zs[1] : zs[0];
        {
            s32 n2 = zs[2] < zs[3] ? zs[2] : zs[3];
            s32 f2 = zs[2] < zs[3] ? zs[3] : zs[2];

            if (n2 < near) {
                near = n2;
            }
            if (far < f2) {
                far = f2;
            }
        }
        depth = zs[0];
        if ((s32)fl < 0) {
            if (!(fl & 0x08000000)) {
                depth = far;
            }
        } else {
            if (far < 0xC1) {
                goto cull;
            }
            if (fl & 0x08000000) {
                depth = far - 0x10;
            } else {
                depth = (far + ((zs[0] + zs[1] + zs[2] + zs[3]) >> 2)) >> 1;
            }
        }
        if (!(fl & 0x10000000)) {
            gte_mtc2(6, SW(0x154));
            gte_ld_wait();
            gte_dpcs();
            SW(0x148) = (u32) * ((u8 *)SPAD(0x100) + ((depth >> fogsh) & 0x1F)) << 16;
            SW(0x154) = gte_mfc2(22);
        }
        if ((s32)fl < 0 && (fl & 0x08000000)) {
            depth = 0x3E80;
        }
        u0 = *(u32 *)col;
        u1 = *(u32 *)(col + 4);
        if (mac < 0) {
            if (!((s32)SW(0x1C0) < near) || (fl & 0x02000000)) {
                goto cull;
            }
            mac = -mac;
            if (!(fl & 0x40000000)) {
                SW(0x154) = 0x2C010101;
                depth = far;
                goto draw;
            }
        }
        if ((fl & 0x20000000) && near >= 0x181) {
            goto draw;
        }
        if ((s32)fl > 0 && far < (s32)SW(0x1C0)) {
            minx = sc[0] < sc[2] ? sc[0] : sc[2];
            maxx = sc[0] < sc[2] ? sc[2] : sc[0];
            near = sc[4] < sc[6] ? sc[4] : sc[6];
            far = sc[4] < sc[6] ? sc[6] : sc[4];
            if (near < minx) {
                minx = near;
            }
            if (maxx < far) {
                maxx = far;
            }
            if (maxx >= 0x97 && minx < 0xAA) {
                miny = sc[1] < sc[3] ? sc[1] : sc[3];
                maxy = sc[1] < sc[3] ? sc[3] : sc[1];
                near = sc[5] < sc[7] ? sc[5] : sc[7];
                far = sc[5] < sc[7] ? sc[7] : sc[5];
                if (near < miny) {
                    miny = near;
                }
                if (maxy < far) {
                    maxy = far;
                }
                if (maxy >= 0x79 && miny < 0xA0) {
                    SW(0x154) |= SW(0x7C);
                }
            }
        }
        if (mac < 0x201) {
            goto draw;
        }
        if (mac < 0x801 && (u32)(((sc[0] + sc[6] - sc[2] - sc[4]) >> 1) + 3) < 7 && (u32)(((sc[1] + sc[7] - sc[3] - sc[5]) >> 1) + 3) < 7) {
            goto draw;
        }
        /* the 3 x 3 split, linked into the OT slot of the depth or after the head primitive */
        if (fl & 0x10000000) {
            SW(0x13C) = head;
        } else {
            SW(0x13C) = SW(0x3C) + ((depth >> 3) << 2);
        }
        SW(0x188) = u0;
        SW(0x18C) = u1;
        {
            u32 last = func_8002466C();

            if (!(fl & 0x10000000)) {
                head = last;
            }
        }
        goto next;
    draw:
        p[5] = (u0 >> 16) | SW(0x15C);
        p[7] = u1 & 0xFFFF;
        p[9] = u1 >> 16;
        if (fl & 0x10000000) {
            u32 *hp = PS1_P(u32, head);

            setaddr(p, getaddr(hp));
            setlen(p, getlen(hp) | 9);
            catPrim(hp, p);
            setlen(hp, 9);
        } else {
            u32 *slot = PS1_P(u32, SW(0x3C)) + (depth >> 3);

            addPrimLen(slot, p, 9);
        }
        p[3] = (u0 & 0xFFFF) | SW(0x158) | SW(0x148);
        if (!(fl & 0x10000000)) {
            head = PS1_A(p);
        }
        p[1] = SW(0x154);
        SW(0x70) += 0x28;
        goto next;
    cull:
        if (!(fl & 0x10000000)) {
            head = 0;
        }
    next:
        rec += 0x10;
        col += 8;
    }
}
#undef UB
#undef SB
#undef SW
#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80025900);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002626C);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
/* The callback table: four code addresses per mode (the second pair is not reached by this function), chosen by bit 31 of the packed word. */
extern u32 D_80089890[];
typedef void ModelFn(u8 *data, s32 depth);

/* Walks the 64 groups of 32 twelve-byte records at the pointer in scratchpad word 0x4C; block is the 64-word occupancy bitmap, one bit per record
 * (bit 31 of the first word is cleared first, each non-empty word is cleared as it is visited). For every set bit the record's two words are
 * copied to scratchpad 0x140, rotated by the GTE (no translation), the z result scaled down by the byte at scratchpad 0x74 and compared with
 * 0x1C21 / 0xAF1 to pick one of three packed words of the record the third word names (+0x20, +0x1C, +0x18; +0xC more while the halfword at
 * scratchpad 0x146 is zero). Its bit 31 selects the callback of the mode, which gets the 24-bit data address and the scaled depth. */
void func_800267AC(void *block, s32 mode) {
    u32 *bits = block;
    u8 *rec = PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
    u8 *end = rec + 0x6000;
    u32 *vec = MEMMAP_PTR(SCRATCHPAD(0x140));
    u8 *scale = MEMMAP_PTR(SCRATCHPAD(0x74));
    u16 *pad = MEMMAP_PTR(SCRATCHPAD(0x146));

    bits[0] &= 0x7FFFFFFF;
    do {
        s32 word = bits[0];

        if (word != 0) {
            u8 *group_end = rec + 0x180;

            bits[0] = 0;
            do {
                if (word < 0) {
                    u32 *r = (u32 *)rec; /* PS1-layout */
                    u8 *model = PS1_P(u8, (r[2] & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
                    s32 out[3];
                    s32 depth;
                    u32 off;
                    u32 packed;

                    vec[0] = r[0];
                    vec[1] = r[1];
                    gte_lwc2(0, vec, 0);
                    gte_lwc2(1, vec, 4);
                    gte_ld_wait();
                    gte_mvmva(1, 0, 0, 0, 0);
                    gte_swc2(25, out, 0);
                    gte_swc2(26, out, 4);
                    gte_swc2(27, out, 8);
                    depth = out[2] >> (*scale & 31);
                    if (depth >= 0x1C21) {
                        off = 0x20;
                    } else if (depth >= 0xAF1) {
                        off = 0x1C;
                    } else {
                        off = 0x18;
                    }
                    if (*pad == 0) {
                        off += 0xC;
                    }
                    packed = *(u32 *)(model + off); /* PS1-layout */
                    PS1_FN(ModelFn, D_80089890[mode * 4 + (packed >> 31)])(
                        PS1_P(u8, (packed & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE), depth);
                }
                word <<= 1;
                rec += 0xC;
            } while (rec < group_end);
        } else {
            rec += 0x180;
        }
        bits++;
    } while (rec < end);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800267AC);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002694C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80026A78);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80026B04);

void func_800272C8(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800272D0);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u8 D_800B57A4[]; /* Player_work: the two players' records (PS1-layout) */
extern u32 D_8009BF88[], D_8009AE48[]; /* ordering tables, two buffers of 0x800 bytes each */
extern s32 D_800D9BE4[], D_800D9BE8[], D_800D9BEC[], D_800D9BF0[], D_800D9BF4[], D_800D9BF8[];
s32 func_80027F78(u8 *pl, u32 *ot);
void func_8002CB18(void);
void func_8002D50C(void);
void func_80029A38(void);
void func_80029B10(void);
void func_80029B94(void);

/* Unless D_80098824 is set: for each of the two players' records whose flag byte (+0) and mask byte (+6) both have bit 1 set, calls
 * func_80027F78 with the record and the ordering table of the current buffer (scratchpad byte 0 selects the 0x800-byte half of D_8009BF88 /
 * D_8009AE48) and, when it returns nonzero, func_8002786C with the same two. Then runs the five step routines func_80029A38, func_80029B10,
 * func_80029B94, func_8002CB18 and func_8002D50C, storing the frame counts each took (VSync(1) differences, low 16 bits) in D_800D9BF0, BF4,
 * BF8, BEC and BE8; D_800D9BE4 holds the last reading. */
void func_80027678(void) {
    if (D_80098824 != 0) {
        return;
    }
    if (((s8)D_800B51B0[0] & D_800B51B0[6] & 2) != 0) {
        u32 *ot = D_8009BF88 + (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) << 9);

        if (func_80027F78(D_800B51B0, ot) != 0) {
            func_8002786C(D_800B51B0, ot);
        }
    }
    if (((s8)D_800B57A4[0] & D_800B57A4[6] & 2) != 0) {
        u32 *ot = D_8009AE48 + (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) << 9);

        if (func_80027F78(D_800B57A4, ot) != 0) {
            func_8002786C(D_800B57A4, ot);
        }
    }
    D_800D9BE4[0] = VSync(1);
    func_80029A38();
    D_800D9BF0[0] = (VSync(1) - D_800D9BE4[0]) & 0xFFFF;
    D_800D9BE4[0] = VSync(1);
    func_80029B10();
    D_800D9BF4[0] = (VSync(1) - D_800D9BE4[0]) & 0xFFFF;
    D_800D9BE4[0] = VSync(1);
    func_80029B94();
    D_800D9BF8[0] = (VSync(1) - D_800D9BE4[0]) & 0xFFFF;
    D_800D9BE4[0] = VSync(1);
    func_8002CB18();
    D_800D9BEC[0] = (VSync(1) - D_800D9BE4[0]) & 0xFFFF;
    D_800D9BE4[0] = VSync(1);
    func_8002D50C();
    D_800D9BE8[0] = (VSync(1) - D_800D9BE4[0]) & 0xFFFF;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80027678);
#endif

#ifdef NON_MATCHING
/* Shared by the mesh drawing functions func_80027BE0 and func_80027D94 and their caller func_8002786C (FUNCTIONAL, below). */
extern s32 D_80098550; /* the ordering-table index bias (func_80027F78 sets it) */
PS1_LAYOUT(SVECTOR, 8);

#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: not matched (docs/hard.md): 202 differing lines, 1064 bytes against 884; the original is the Psy-Q inline matrix macros (a3-addressed word loads
 * through t4..t6), handwritten in the sense of the other GTE functions of this file. Equivalence test: src/pc/functest/func_8002786C.c. */
extern u32 D_800898EC[]; /* three rows of five primitive-buffer addresses */
extern u8 D_80089928[], D_80089938[]; /* three rows of five counts (the last byte a pad); the part indices, consumed in order across the rows */
PS1_LAYOUT(MATRIX, 32);

/* Draws the parts of one player record `pl` (its 32-byte matrices from +0x1C8, its short vectors from +0x3A8) into the ordering table `ot`. The row of the
 * three tables is 0 when the byte +0x171 is zero, else 1 when the signed byte +0x170 is nonzero, else 2. For each of the five groups k of the row, the word
 * at scratchpad 0xE8 is set to the primitive-buffer address D_800898EC[row * 5 + k]; then for each of the D_80089928[row * 5 + k] parts, taking the next
 * index i of D_80089938 (one counter across the groups): the matrix at scratchpad 0xC0 is the product of the matrix at scratchpad 0x08 (the parent) with
 * the part's matrix i, its translation the parent's translation plus the parent's rotation applied to the part's short vector i; both become the GTE's
 * rotation and translation, then func_80027BE0 and func_80027D94 get the primitive at the word 0xE8 (an address; the vertex table pointer is the word at
 * its +0xC), and the word advances by 0x10. */
void func_8002786C(u8 *pl, u32 *ot) {
    MATRIX *par = MEMMAP_PTR(SCRATCHPAD(0x08));
    MATRIX *out = MEMMAP_PTR(SCRATCHPAD(0xC0));
    u32 *cur = MEMMAP_PTR(SCRATCHPAD(0xE8));
    s32 row, k, i, n, j = 0;
    s32 v[3];

    if (pl[0x171] == 0) {
        row = 0;
    } else if ((s8)pl[0x170] != 0) {
        row = 1;
    } else {
        row = 2;
    }
    for (k = 0; k < 5; k++) {
        n = D_80089928[row * 5 + k];
        *cur = D_800898EC[row * 5 + k];
        for (i = 0; i < n; i++) {
            u32 *pw = (u32 *)par;
            u32 *ow = (u32 *)out;
            MATRIX *pm;
            SVECTOR *sv;
            s32 c;

            gte_ctc2(0, pw[0]);
            gte_ctc2(1, pw[1]);
            gte_ctc2(2, pw[2]);
            gte_ctc2(3, pw[3]);
            gte_ctc2(4, pw[4]);
            for (c = 0; c < 3; c++) {
                pm = (MATRIX *)(pl + 0x1C8) + D_80089938[j];
                gte_mtc2(9, (u16)pm->m[0][c]);
                gte_mtc2(10, (u16)pm->m[1][c]);
                gte_mtc2(11, (u16)pm->m[2][c]);
                gte_ld_wait();
                gte_mvmva(1, 0, 3, 3, 0);
                out->m[0][c] = gte_mfc2(9);
                out->m[1][c] = gte_mfc2(10);
                out->m[2][c] = gte_mfc2(11);
            }
            gte_ctc2(0, pw[0]);
            gte_ctc2(1, pw[1]);
            gte_ctc2(2, pw[2]);
            gte_ctc2(3, pw[3]);
            gte_ctc2(4, pw[4]);
            sv = (SVECTOR *)(pl + 0x3A8) + D_80089938[j];
            gte_lwc2(0, sv, 0);
            gte_lwc2(1, sv, 4);
            gte_ld_wait();
            gte_mvmva(1, 0, 0, 3, 0);
            gte_swc2(25, v, 0);
            gte_swc2(26, v, 4);
            gte_swc2(27, v, 8);
            out->t[0] = par->t[0] + v[0];
            out->t[1] = par->t[1] + v[1];
            out->t[2] = par->t[2] + v[2];
            gte_ctc2(0, ow[0]);
            gte_ctc2(1, ow[1]);
            gte_ctc2(2, ow[2]);
            gte_ctc2(3, ow[3]);
            gte_ctc2(4, ow[4]);
            gte_ctc2(5, ow[5]);
            gte_ctc2(6, ow[6]);
            gte_ctc2(7, ow[7]);
            j++;
            func_80027BE0(PS1_P(MeshHdr, *cur), ot, &PS1_P(MeshHdr, *cur)->verts);
            func_80027D94(PS1_P(MeshHdr, *cur), ot, &PS1_P(MeshHdr, *cur)->verts);
            *cur += 0x10;
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002786C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: not matched (the original keeps the loop's constants in t5..t9); equivalence test: src/pc/functest/func_80027BE0.c. */
/* the three vertices of an index word into the GTE and RTPT */
#define MESH_RTPT3(vt, w) \
    do { \
        SVECTOR *a_ = (vt) + ((w) & 0xFF); \
        SVECTOR *b_ = (vt) + (((w) >> 8) & 0xFF); \
        SVECTOR *c_ = (vt) + (((w) >> 16) & 0xFF); \
        gte_lwc2(0, a_, 0); \
        gte_lwc2(1, a_, 4); \
        gte_lwc2(2, b_, 0); \
        gte_lwc2(3, b_, 4); \
        gte_lwc2(4, c_, 0); \
        gte_lwc2(5, c_, 4); \
        gte_ld_wait(); \
        gte_rtpt(); \
    } while (0)

/* Projects and queues the mesh's Gouraud triangles for the current buffer: the vertex table is the word at *verts (an address of 0 reads low RAM on the
 * console, as the first record's RTPT does for an empty list: `| PS1_KSEG0_BASE` keeps that read translatable on the PC). Every record's three vertices go through
 * RTPT (the first record's before the count is looked at); a triangle whose NCLIP result is positive gets its three screen points stored, its second colour
 * word's bits 16 to 18 replaced by the fog word (scratchpad 0xE0), the average depth (AVSZ3) minus D_80098550 as the index into `ot`, the length 7 and the
 * old entry's word in the tag, becomes the entry, and its first colour word is the colour word at scratchpad 0xE4. */
void func_80027BE0(MeshHdr *mesh, u32 *ot, u32 *verts) {
    MeshTriRec *rec = PS1_P(MeshTriRec, mesh->tris | PS1_KSEG0_BASE);
    s32 n = mesh->ntri;
    s32 buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
    SVECTOR *vt = PS1_P(SVECTOR, *verts | PS1_KSEG0_BASE);
    MeshTri *p;
    u32 col;
    s32 t[2];

    MESH_RTPT3(vt, rec->idx);
    col = *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE4));
    if (n == 0) {
        return;
    }
    do {
        p = &rec->prim[buf];
        MESH_RTPT3(vt, rec->idx);
        gte_nclip();
        n--;
        gte_swc2(24, &t[0], 0);
        if (t[0] > 0) {
            gte_swc2(12, &p->xy0, 0);
            gte_swc2(13, &p->xy1, 0);
            gte_swc2(14, &p->xy2, 0);
            gte_avsz3();
            p->rgb1 = (p->rgb1 & 0xFFF8FFFF) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
            gte_swc2(7, &t[1], 0);
            p->tag = ot[t[1] - D_80098550] | (7u << PSX_TAG_LEN_SHIFT);
            PS1_ORDER(); /* the asm loads the bias again after the tag store: p can lie on D_80098550 in ps1ram, the host compiler must not reuse the first load */
            ot[t[1] - D_80098550] = PS1_A(p) & PSX_TAG_ADDR_MASK;
            p->rgb0 = col;
        }
        rec++;
    } while (n != 0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80027BE0);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: not matched (as func_80027BE0); equivalence test: src/pc/functest/func_80027D94.c. */
/* As func_80027BE0 for the mesh's Gouraud quads (the list at +8, the count at +1): the fourth vertex (byte 3 of the index word) goes through RTPS after the
 * first three, its screen point is stored too, the depth is AVSZ4 and the length 9; the first colour word is the colour word at scratchpad 0xE4 with 0x08000000
 * or'ed in (the quad code). */
void func_80027D94(MeshHdr *mesh, u32 *ot, u32 *verts) {
    MeshQuadRec *rec = PS1_P(MeshQuadRec, mesh->quads | PS1_KSEG0_BASE);
    s32 n = mesh->nquad;
    s32 buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
    SVECTOR *vt = PS1_P(SVECTOR, *verts | PS1_KSEG0_BASE);
    MeshQuad *p;
    SVECTOR *d_;
    u32 col;
    s32 t[2];

    MESH_RTPT3(vt, rec->idx);
    col = *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE4)) | 0x08000000u;
    if (n == 0) {
        return;
    }
    do {
        p = &rec->prim[buf];
        MESH_RTPT3(vt, rec->idx);
        gte_nclip();
        n--;
        gte_swc2(24, &t[0], 0);
        if (t[0] > 0) {
            gte_swc2(12, &p->xy0, 0);
            gte_swc2(13, &p->xy1, 0);
            gte_swc2(14, &p->xy2, 0);
            d_ = vt + (rec->idx >> 24);
            gte_lwc2(0, d_, 0);
            gte_lwc2(1, d_, 4);
            gte_ld_wait();
            gte_rtps();
            gte_swc2(14, &p->xy3, 0);
            gte_avsz4();
            p->rgb1 = (p->rgb1 & 0xFFF8FFFF) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
            gte_swc2(7, &t[1], 0);
            p->tag = ot[t[1] - D_80098550] | (9u << PSX_TAG_LEN_SHIFT);
            PS1_ORDER(); /* the asm loads the bias again after the tag store: p can lie on D_80098550 in ps1ram, the host compiler must not reuse the first load */
            ot[t[1] - D_80098550] = PS1_A(p) & PSX_TAG_ADDR_MASK;
            p->rgb0 = col;
        }
        rec++;
    } while (n != 0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80027D94);
#endif

#ifdef NON_MATCHING
extern s32 D_80098550, D_80098554;
extern s16 D_800BBCF8[]; /* the 64-entry sine table (game.c) */
extern u8 D_800C4C48[], D_800C0DC0[];
extern u32 D_800A4D40[]; /* the big ordering tables, 0x1000 words each (two buffers) */
s16 func_8005EBC4(void);

/* Projects the record's vertex (halfwords +0x3A8, +0x3AA, +0x3AC) with the rotation and translation words at scratchpad 0x08..0x24 (RTPS), takes z =
 * SZ3 / 4, sets the colour word at scratchpad 0xE4 (0x24808080; unless the byte D_800C4C48 is set, the two getters func_8005EBC4 / func_8005EBD4 may
 * replace it: not when both are below 0x5A and the scratchpad halfword +2 is odd, else a grey from the sine table by the halfword +2 & 0x1F when the
 * first is nonzero, the 0x02000000 bit when the second is) and runs it through DPCS; the fog word at 0xE0 is D_800C0DC0[(z / 128) & 0x1F] << 16.
 * When the scratchpad halfword +6 is below z the result is 0. Else hooks the small ordering table `ot` (0x200 words, linked ot[i] -> ot[i - 1]) into
 * the current buffer of the big table (scratchpad byte 0): for every second big slot from t1 = ((z - 0x100) & ~1) + 2 up to t2 = ((z + 0xFF) & ~1)
 * and one past it, ot[j - t0] takes the slot's link and the slot links to ot[j - t0 + 1] (the first slot to ot[t1 - t0 - 1], the last to the end of
 * `ot`), t0 = z - 0x100 stored in D_80098550; D_80098554 is cleared; the result is 1. Not matched (docs/hard.md): 174 differing lines, 896 bytes
 * against 932; the original is handwritten (named temporaries, the scratchpad base held across the whole body). */
s32 func_80027F78(u8 *pl, u32 *ot) {
    u16 v[4];
    u32 *m = MEMMAP_PTR(SCRATCHPAD(0x08));
    u32 *big;
    s32 z, t0, t1, t2, t6, j, r0, r1, c;

    v[0] = *(u16 *)(pl + 0x3A8);
    v[1] = *(u16 *)(pl + 0x3AA);
    v[2] = *(u16 *)(pl + 0x3AC);
    v[3] = 0;
    D_80098554 = 0;
    gte_ctc2(0, m[0]);
    gte_ctc2(1, m[1]);
    gte_ctc2(2, m[2]);
    gte_ctc2(3, m[3]);
    gte_ctc2(4, m[4]);
    gte_ctc2(5, m[5]);
    gte_ctc2(6, m[6]);
    gte_ctc2(7, m[7]);
    gte_lwc2(0, v, 0);
    gte_lwc2(1, v, 4);
    gte_ld_wait();
    gte_rtps();
    z = (s32)gte_mfc2(19) >> 2;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE4)) = 0x24808080;
    if (D_800C4C48[0] == 0) {
        r0 = func_8005EBC4();
        r1 = func_8005EBD4();
        if (!(r0 < 0x5A && r1 < 0x5A && (*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1))) {
            if (r0 != 0) {
                c = (D_800BBCF8[(*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 0x1F) * 2] >> 6) + 0xBF;
                *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE4)) = (c << 8) | 0x24000000 | c | (c << 16);
            }
            if (r1 != 0) {
                *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE4)) |= 0x02000000;
            }
        }
    }
    gte_lwc2(6, MEMMAP_PTR(SCRATCHPAD(0xE4)), 0);
    gte_ld_wait();
    gte_dpcs();
    gte_swc2(22, MEMMAP_PTR(SCRATCHPAD(0xE4)), 0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0)) = (u32)D_800C0DC0[(z / 128) & 0x1F] << 16;
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(6)) < z) {
        return 0;
    }
    t0 = z - 0x100;
    t1 = ((t0 >> 1) << 1) + 2;
    t2 = ((z + 0xFF) >> 1) << 1;
    t6 = t2 + 2;
    D_80098550 = t0;
    big = D_800A4D40 + (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) << 12);
    if (t1 >= 0) {
        setaddr(ot, getaddr(&big[t1 >> 1]));
        catPrim(&big[t1 >> 1], &ot[t1 - t0 - 1]);
    }
    for (j = t1; j < t2; j += 2) {
        if (j >= 0) {
            setaddr(&ot[j - t0], getaddr(&big[j >> 1]));
            catPrim(&big[j >> 1], &ot[j - t0 + 1]);
        }
    }
    if (t6 >= 0) {
        setaddr(&ot[t2 - t0], getaddr(&big[t6 >> 1]));
        catPrim(&big[t6 >> 1], &ot[0x1FF]);
    }
    return 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80027F78);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002831C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800289A0);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern s8 Game_stage[];
extern u8 D_800C3580[], D_8009F108[]; /* pools of 4 records of 0x5A4 bytes and of 16 of 0x3C0 (PS1-layout) */
extern s32 D_800D9BE4[], D_800D9BFC[], D_800D9C00[];
void func_8002831C(u8 *obj);

/* Steps the two record pools (the 4 of D_800C3580 from the last down, then the 16 of D_8009F108) unless D_80098824 is set: each record whose
 * byte +0 and +6 share bit 1 gets func_8002831C (stage 0x17) or func_80028F90; the frame counts the two passes took (VSync(1) differences,
 * low 16 bits) go to D_800D9BFC and D_800D9C00, D_800D9BE4 holds the last reading. */
void func_80028DE0(void) {
    s32 i;
    u8 *obj;

    if (D_80098824 != 0) {
        return;
    }
    D_800D9BE4[0] = VSync(1);
    for (i = 3; i >= 0; i--) {
        obj = D_800C3580 + i * 0x5A4;
        if ((obj[0] & obj[6] & 2) != 0) {
            if (Game_stage[0] == 0x17) {
                func_8002831C(obj);
            } else {
                func_80028F90(obj);
            }
        }
    }
    D_800D9BFC[0] = (VSync(1) - D_800D9BE4[0]) & 0xFFFF;
    D_800D9BE4[0] = VSync(1);
    for (i = 15; i >= 0; i--) {
        obj = D_8009F108 + i * 0x3C0;
        if ((obj[0] & obj[6] & 2) != 0) {
            if (Game_stage[0] == 0x17) {
                func_8002831C(obj);
            } else {
                func_80028F90(obj);
            }
        }
    }
    D_800D9C00[0] = (VSync(1) - D_800D9BE4[0]) & 0xFFFF;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80028DE0);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
/* The head of a model block (PS1-layout; the view's extent up to the vertex pointer, not the size of the block). */
typedef struct {
    u8 ntri, nquad, nvert, pad;
    u32 tri;  /* address of the ntri 12-byte triangle records */
    u32 quad; /* address of the nquad 12-byte quad records */
    u32 w;    /* the high half is or-ed into the first texture word of every primitive, the low half into the second */
    u32 vtx;  /* address of the nvert 8-byte vertices */
} ModelHead;
PS1_LAYOUT(ModelHead, 0x14);

extern u8 D_800C0DC0[]; /* a 32-entry byte table (outside the gp window) */
void func_80029608(ModelHead *arg0);

#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
/* The rotation from the 5 words at p (control registers 0..4). */
#define LOAD_ROT(p)             \
    gte_ctc2(0, (p)[0]);        \
    gte_ctc2(1, (p)[1]);        \
    gte_ctc2(2, (p)[2]);        \
    gte_ctc2(3, (p)[3]);        \
    gte_ctc2(4, (p)[4])
/* One column of the matrix at m (halfwords 3 apart per row) through the rotation, into the halfwords at d, d + 6 and d + 12. */
#define MUL_COL(m, d)                \
    gte_mtc2(9, (m)[0]);             \
    gte_mtc2(10, (m)[3]);            \
    gte_mtc2(11, (m)[6]);            \
    gte_ld_wait();                   \
    gte_mvmva(1, 0, 3, 3, 0);        \
    (d)[0] = gte_mfc2(9);        \
    (d)[3] = gte_mfc2(10);        \
    (d)[6] = gte_mfc2(11)
/* The colour word of the 5-bit-per-channel halfword c, run through DPCS (the far colour mixes in), into the scratchpad word 0xE4. */
#define SET_COLOR(c)                                                                                         \
    *(u32 *)SPAD(0xE4) = (((c) & 0x1F) << 3) | (((c) & 0x3E0) << 6) | (((c) & 0x7C00) << 9) | (((c) & 0x8000) << 10); \
    gte_lwc2(6, SPAD(0xE4), 0);      \
    gte_ld_wait();                   \
    gte_dpcs();                      \
    gte_swc2(22, SPAD(0xE4), 0)

/* Draws one jointed model record (PS1-layout, 0x5A4 or 0x3C0 bytes; byte +0 bit 6 = always draw, +1 = kind, +6 bit 7 = on screen, +0x14 the
 * position vector, +0x88 the address of a table of model block addresses (words +0x70 near, +0x74 mid, +0x78 far), +0x15E the base colour,
 * +0xF9 the joint count, +0xF8 / +0xFB the model block index and the skip flag of each joint (4 bytes apart), +0x180 each joint's offset vector
 * (8 bytes apart), +0x186 each joint's colour, +0x1E8 / +0x240 the joint matrices (0x20 apart, the kind-0x40 records use +0x240)): projects the
 * position (RTPS), sets bit 7 of byte +6 if its depth (SZ3 / 4) is inside the scratchpad's limit (halfword +6, 0x30 >> byte +0x74 near) and its
 * screen xy inside the window, picks the model block by depth (0x2BD, 0x709; the scratchpad flag +0x78 bit 3 lifts the middle one to far),
 * and for each joint turns its matrix and offset through the scratchpad matrix (+0x08) into the scratchpad matrix at 0xC0 (the translation words
 * 0xD4..0xDC) and hands the block to func_80029608. The depth-fade word 0xE0 comes from D_800C0DC0. */
void func_80028F90(u8 *obj) {
    u32 *m = SPAD(0x08);
    s32 sp[2];
    s32 z, cnt, i, d;
    u16 *src;
    s32 tv[3];
    s32 c;

    LOAD_ROT(m);
    m = SPAD(0x30);
    gte_ctc2(5, m[0]);
    gte_ctc2(6, m[1]);
    gte_ctc2(7, m[2]);
    gte_lwc2(0, obj + 0x14, 0);
    gte_lwc2(1, obj + 0x14, 4);
    gte_ld_wait();
    gte_rtps();
    gte_swc2(8, SPAD(0xEC), 0);
    gte_swc2(14, sp, 0);
    z = (s32)gte_mfc2(19) >> 2;
    obj[6] &= 0x7F;
    if (!((obj[0] & 0x40) && z < *(u16 *)SPAD(6))) {
        if (*(u16 *)SPAD(6) < z) {
            return;
        }
        if (z < (0x30 >> *(u8 *)SPAD(0x74))) {
            return;
        }
        if ((u16)((u16)sp[0] + 0x160) > 0x400) {
            return;
        }
        if ((u16)((u16)((u32)sp[0] >> 16) + 0x88) > 0x400) {
            return;
        }
    }
    obj[6] |= 0x80;
    *(u32 *)SPAD(0xE0) = D_800C0DC0[(z / 128) & 0x1F] << 16;
    if (z >= 0x709) {
        d = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x88)) + 0x78) + 0x14;
    } else if (z >= 0x2BD) {
        if (*(u8 *)SPAD(0x78) & 8) {
            d = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x88)) + 0x78) + 0x14;
        } else {
            d = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x88)) + 0x74) + 0x14;
        }
    } else {
        d = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x88)) + 0x70) + 0x14;
    }
    *(u32 *)SPAD(0xE8) = d;
    c = *(s16 *)(obj + 0x15E);
    cnt = *(s8 *)(obj + 0xF9);
    SET_COLOR(c);
    for (i = 0; i < cnt; i++) {
        if (*(s8 *)(obj + 0xFB + i * 4) >= 0) {
            u16 *out = SPAD(0xC0);

            m = SPAD(0x08);
            LOAD_ROT(m);
            if ((obj[1] & 0xE0) == 0x40) {
                src = (u16 *)(obj + 0x240 + i * 0x20);
            } else {
                src = (u16 *)(obj + 0x1E8 + i * 0x20);
            }
            MUL_COL(src, out);
            MUL_COL(src + 1, out + 1);
            MUL_COL(src + 2, out + 2);
            m = SPAD(0x08);
            LOAD_ROT(m);
            gte_lwc2(0, obj + 0x180 + i * 8, 0);
            gte_lwc2(1, obj + 0x180 + i * 8, 4);
            gte_ld_wait();
            gte_mvmva(1, 0, 0, 3, 0);
            gte_swc2(25, tv, 0);
            gte_swc2(26, tv, 4);
            gte_swc2(27, tv, 8);
            *(s32 *)SPAD(0xD4) = *(s32 *)SPAD(0x1C) + tv[0];
            *(s32 *)SPAD(0xD8) = *(s32 *)SPAD(0x20) + tv[1];
            *(s32 *)SPAD(0xDC) = *(s32 *)SPAD(0x24) + tv[2];
            m = SPAD(0xC0);
            LOAD_ROT(m);
            gte_ctc2(5, m[5]);
            gte_ctc2(6, m[6]);
            gte_ctc2(7, m[7]);
            if (c == 0) {
                s32 pc = *(s16 *)(obj + i * 8 + 0x186);

                SET_COLOR(pc);
            }
            func_80029608(PS1_P(ModelHead, *(u32 *)SPAD(0xE8)) + obj[0xF8 + i * 4]);
        }
    }
}

#undef SPAD
#undef LOAD_ROT
#undef MUL_COL
#undef SET_COLOR
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80028F90);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
/* Draws a model block: projects its vertices three at a time with the GTE (screen xy to scratchpad 0x100, z to the halfwords at 0x300), then
 * builds one textured triangle (POLY_FT3, code 0x24) per triangle record and one textured quad (POLY_FT4, code 0x2C) per quad record that
 * faces the camera (NCLIP > 0) in the primitive buffer at the pointer in scratchpad 0x70, and links it into the ordering table at the pointer in
 * scratchpad 0x3C at the slot of its average z (AVSZ3 / AVSZ4, halved). A record is three (four) halfword texture words, then the vertex
 * indices as four bytes; the colour word is scratchpad 0xE4, the scratchpad word 0xE0 is or-ed into the first texture word. */
void func_80029608(ModelHead *arg0) {
    u32 nvert = arg0->nvert;
    u32 w = arg0->w;
    u32 i, n;
    u32 *sxy = MEMMAP_PTR(SCRATCHPAD(0x100));
    u16 *sz = MEMMAP_PTR(SCRATCHPAD(0x300));
    u32 *prim_ptr = MEMMAP_PTR(SCRATCHPAD(0x70));
    u32 *ot = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C)));
    u32 color = *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE4));
    u8 *vtx = PS1_P(u8, arg0->vtx);
    u8 *rec;

    for (i = 0; i < nvert; i += 3) {
        s32 z[3];

        gte_lwc2(0, vtx, 0);
        gte_lwc2(1, vtx, 4);
        gte_lwc2(2, vtx, 8);
        gte_lwc2(3, vtx, 12);
        gte_lwc2(4, vtx, 16);
        gte_lwc2(5, vtx, 20);
        gte_ld_wait();
        gte_rtpt();
        gte_swc2(12, &sxy[i], 0);
        gte_swc2(13, &sxy[i], 4);
        gte_swc2(14, &sxy[i], 8);
        gte_swc2(17, z, 0);
        gte_swc2(18, z, 4);
        gte_swc2(19, z, 8);
        sz[i] = z[0];
        sz[i + 1] = z[1];
        sz[i + 2] = z[2];
        vtx += 0x18;
    }
    rec = PS1_P(u8, arg0->tri);
    for (n = arg0->ntri; n != 0; n--, rec += 0xC) {
        u32 idx = *(u32 *)(rec + 8); /* PS1-layout */
        u32 a = idx & 0xFF, b = (idx >> 8) & 0xFF, c = (idx >> 16) & 0xFF;
        s32 mac0, otz;
        POLY_FT3 *p;

        gte_mtc2(12, sxy[a]);
        gte_mtc2(14, sxy[c]);
        gte_mtc2(13, sxy[b]);
        gte_ld_wait();
        gte_nclip();
        gte_swc2(24, &mac0, 0);
        if (mac0 > 0) {
            p = PS1_P(POLY_FT3, *prim_ptr);
            *prim_ptr = PS1_A(p + 1);
            gte_swc2(12, p, 8);
            gte_swc2(13, p, 0x10);
            gte_swc2(14, p, 0x18);
            gte_mtc2(17, sz[a]);
            gte_mtc2(18, sz[b]);
            gte_mtc2(19, sz[c]);
            gte_ld_wait();
            gte_avsz3();
            gte_swc2(7, &otz, 0);
            addPrimLen(&ot[(u32)otz >> 1], p, 7);
            *(u32 *)&p->r0 = color | 0x24000000;
            *(u32 *)&p->u0 = (w & 0xFFFF0000) | *(u16 *)(rec + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
            *(u32 *)&p->u1 = (w << 16) | *(u16 *)(rec + 2) | 0x200000;
            *(u32 *)&p->u2 = *(u16 *)(rec + 4);
        }
    }
    rec = PS1_P(u8, arg0->quad);
    for (n = arg0->nquad; n != 0; n--, rec += 0xC) {
        u32 idx = *(u32 *)(rec + 8);
        u32 a = idx & 0xFF, b = (idx >> 8) & 0xFF, c = (idx >> 16) & 0xFF, d = idx >> 24;
        s32 mac0, otz;
        POLY_FT4 *p;

        gte_mtc2(12, sxy[a]);
        gte_mtc2(14, sxy[c]);
        gte_mtc2(13, sxy[b]);
        gte_ld_wait();
        gte_nclip();
        gte_swc2(24, &mac0, 0);
        if (mac0 > 0) {
            p = PS1_P(POLY_FT4, *prim_ptr);
            *prim_ptr = PS1_A(p + 1);
            gte_swc2(12, p, 8);
            gte_swc2(13, p, 0x10);
            gte_swc2(14, p, 0x18);
            *(u32 *)&p->x3 = sxy[d];
            gte_mtc2(16, sz[a]);
            gte_mtc2(17, sz[b]);
            gte_mtc2(18, sz[c]);
            gte_mtc2(19, sz[d]);
            gte_ld_wait();
            gte_avsz4();
            gte_swc2(7, &otz, 0);
            addPrimLen(&ot[(u32)otz >> 1], p, 9);
            *(u32 *)&p->r0 = color | 0x2C000000;
            *(u32 *)&p->u0 = (w & 0xFFFF0000) | *(u16 *)(rec + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
            *(u32 *)&p->u1 = (w << 16) | *(u16 *)(rec + 2) | 0x200000;
            *(u32 *)&p->u2 = *(u16 *)(rec + 4);
            *(u32 *)&p->u3 = *(u16 *)(rec + 6);
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80029608);
#endif

typedef void SlotFn(u8 *pos, s32 flags);
extern u32 D_800898D0[];      /* handler addresses, selected by bits 2..4 of the slot's flag byte */
extern u8 D_800BFB20[], D_8009CF88[]; /* two pools of 0x10C-byte slots (16 and 32), as bytes */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matching stopped at 37 differing lines (240 vs 216 bytes: cc1 does not hoist the handler-table address and slot-bit tests the way the
 * original does). */
/* Runs the handler of every live slot of the two pools D_800BFB20 (16 slots) and D_8009CF88 (32): the slot's flag byte (+0) and mask byte (+6)
 * both have bit 1 set. The handler gets the position block at +0x88 and the flag byte, as in func_80029B10. */
void func_80029A38(void) {
    u32 i;
    u8 *slot = D_800BFB20;

    for (i = 0; i < 0x10; i++, slot += 0x10C) { /* PS1-layout */
        s32 f = (s8)slot[0];

        if (f & slot[6] & 2) {
            PS1_FN(SlotFn, D_800898D0[(f & 0x1C) >> 2])(slot + 0x88, f);
        }
    }
    slot = D_8009CF88;
    for (i = 0; i < 0x20; i++, slot += 0x10C) { /* PS1-layout */
        s32 f = (s8)slot[0];

        if (f & slot[6] & 2) {
            PS1_FN(SlotFn, D_800898D0[(f & 0x1C) >> 2])(slot + 0x88, f);
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80029A38);
#endif

/* The head of a pool slot (PS1-layout, 0x48 bytes per slot in the pool at D_800A3B40). */
typedef struct {
    s8 flag;       /* 0x00 */
    u8 pad1[5];
    u8 mask;       /* 0x06 */
    u8 pad7[0xD];
    u8 pos[1];     /* 0x14: the position block */
} PoolSlot;
extern u8 D_800A3B40[];       /* the pool, as bytes */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matching stopped at 23 differing lines: cc1 strength-reduces the position pointer (slot+0x14) into its own register. */
/* Runs the handler of every live slot of the 64-slot pool at D_800A3B40: the slot's flag byte and its mask byte both have bit 1 set. The
 * handler gets the slot's position block and, still in a1, the flag byte. */
void func_80029B10(void) {
    u32 i;
    PoolSlot *slot = (PoolSlot *)D_800A3B40; /* 64 slots of 0x48 bytes, declared above as bytes */

    for (i = 0; i < 0x40; i++, slot = (PoolSlot *)((u8 *)slot + 0x48)) { /* PS1-layout */
        s32 f = slot->flag;

        if (f & slot->mask & 2) {
            PS1_FN(SlotFn, D_800898D0[(f & 0x1C) >> 2])(slot->pos, f);
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80029B10);
#endif

extern u8 D_800BF118[]; /* 32 slots of 0x50 bytes, declared above as bytes */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matching stopped at 23 differing lines: cc1 strength-reduces the position pointer (slot+0x14) into its own register. */
/* The same dispatch over the 32-slot pool at D_800BF118 (0x50 bytes per slot). */
void func_80029B94(void) {
    u32 i;
    PoolSlot *slot = (PoolSlot *)D_800BF118;

    for (i = 0; i < 0x20; i++, slot = (PoolSlot *)((u8 *)slot + 0x50)) { /* PS1-layout */
        s32 f = slot->flag;

        if (f & slot->mask & 2) {
            PS1_FN(SlotFn, D_800898D0[(f & 0x1C) >> 2])(slot->pos, f);
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80029B94);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern s16 D_800BAEB0[], D_800BBCF8[]; /* the 64-entry cosine and sine tables (game.c) */
extern u8 D_800C0DC0[];                /* a 32-entry byte table (outside the gp window) */

#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
#define LOAD_CTRL8(m) \
    gte_ctc2(0, (m)[0]); \
    gte_ctc2(1, (m)[1]); \
    gte_ctc2(2, (m)[2]); \
    gte_ctc2(3, (m)[3]); \
    gte_ctc2(4, (m)[4]); \
    gte_ctc2(5, (m)[5]); \
    gte_ctc2(6, (m)[6]); \
    gte_ctc2(7, (m)[7])

/* Draws a camera-facing billboard (a POLY_FT4 of 0x28 bytes taken from the scratchpad primitive pointer at 0x70) for the record rec: the vector
 * at +8 is rotated and translated with the camera matrix (scratchpad 0x08..0x1C) and translation (0x30), dropped when its depth is beyond the limit
 * (halfword at scratchpad 6, times 4) or under 0xC0. When the scale byte at scratchpad 0x74 is not 0 the vector is taken in units of 1 << that
 * scale (the translation then comes from 0x1C), the depth limit becomes 0xC0 >> scale and a negative scaled depth drops it too; the size at +0x10
 * is scaled likewise. The corners are the rotated point -+ the size (the second and third rotated by the angle index at +0x12 & 0x3F when flags
 * has bit 5), projected with an identity matrix. flags bit 3 links the primitive with the colour word at +4, else the colour is depth-cued through
 * DPCS and the byte table D_800C0DC0 gives the fog word at scratchpad 0xE0 (stored, not put in the primitive). Linked at depth / 8; the fourth
 * and third corners come from the first three by 2C - B and 2C - A. */
void func_80029C18(u8 *rec, s32 flags) {
    u32 id[8];
    s32 mac[3];
    u32 vw[6]; /* the three vertices as halfword triples, 8 bytes each */
    s16 *vh = (s16 *)vw;
    u32 sxy[3];
    u32 *p;
    u32 *slot;
    s32 size, shift, depth;
    u32 clut, w0;

    shift = *(u8 *)SPAD(0x74);
    vw[0] = vw[1] = vw[2] = vw[3] = vw[4] = vw[5] = 0; /* the original leaves the unused halves as they were on the stack */
    if (shift == 0) {
        gte_ctc2(0, ((u32 *)SPAD(8))[0]);
        gte_ctc2(1, ((u32 *)SPAD(8))[1]);
        gte_ctc2(2, ((u32 *)SPAD(8))[2]);
        gte_ctc2(3, ((u32 *)SPAD(8))[3]);
        gte_ctc2(4, ((u32 *)SPAD(8))[4]);
        gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
        gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
        gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
        gte_lwc2(0, rec, 8);
        gte_lwc2(1, rec, 12);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2(25, mac, 0);
        gte_swc2(26, mac, 4);
        gte_swc2(27, mac, 8);
        if ((s32)(*(u16 *)SPAD(6) << 2) < mac[2] || mac[2] < 0xC0) {
            return;
        }
        size = *(u16 *)(rec + 0x10);
    } else {
        gte_ctc2(0, ((u32 *)SPAD(8))[0]);
        gte_ctc2(1, ((u32 *)SPAD(8))[1]);
        gte_ctc2(2, ((u32 *)SPAD(8))[2]);
        gte_ctc2(3, ((u32 *)SPAD(8))[3]);
        gte_ctc2(4, ((u32 *)SPAD(8))[4]);
        gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
        gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
        gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
        gte_lwc2(0, rec, 8);
        gte_lwc2(1, rec, 12);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2(25, mac, 0);
        gte_swc2(26, mac, 4);
        gte_swc2(27, mac, 8);
        if ((s32)(*(u16 *)SPAD(6) << 2) < mac[2] || mac[2] < (0xC0 >> shift)) {
            return;
        }
        gte_ctc2(5, ((u32 *)SPAD(8))[5]);
        gte_ctc2(6, ((u32 *)SPAD(8))[6]);
        gte_ctc2(7, ((u32 *)SPAD(8))[7]);
        vh[0] = *(s16 *)(rec + 8) << shift;
        vh[1] = *(s16 *)(rec + 0xA) << shift;
        vh[2] = *(s16 *)(rec + 0xC) << shift;
        gte_lwc2(0, vw, 0);
        gte_lwc2(1, vw, 4);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2(25, mac, 0);
        gte_swc2(26, mac, 4);
        gte_swc2(27, mac, 8);
        if (mac[2] < 0) {
            return;
        }
        size = *(u16 *)(rec + 0x10) << *(u8 *)SPAD(0x74);
    }
    id[0] = 0x1000;
    id[1] = 0;
    id[2] = 0x1000;
    id[3] = 0;
    id[4] = 0x1000;
    id[5] = 0;
    id[6] = 0;
    id[7] = 0;
    LOAD_CTRL8(id);
    p = PS1_P(u32, *(u32 *)SPAD(0x70));
    *(u32 *)SPAD(0x70) += 0x28;
    depth = mac[2];
    if (flags & 0x20) {
        s32 i = *(u16 *)(rec + 0x12) & 0x3F;
        u32 sn = (u32)(D_800BBCF8[i] * size) >> 12;
        u32 cs = (u32)(D_800BAEB0[i] * size) >> 12;

        vh[0] = mac[0] - cs + sn;
        vh[1] = mac[1] - cs - sn;
        vh[4] = mac[0] + cs + sn;
        vh[5] = mac[1] - cs + sn;
    } else {
        vh[0] = mac[0] - size;
        vh[1] = mac[1] - size;
        vh[4] = mac[0] + size;
        vh[5] = mac[1] - size;
    }
    vh[8] = mac[0];
    vh[2] = depth;
    vh[6] = depth;
    vh[10] = depth;
    vh[9] = mac[1];
    gte_lwc2(0, vw, 0);
    gte_lwc2(1, vw, 4);
    gte_lwc2(2, vw, 8);
    gte_lwc2(3, vw, 12);
    gte_lwc2(4, vw, 16);
    gte_lwc2(5, vw, 20);
    gte_ld_wait();
    gte_rtpt();
    slot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + (depth >> 3);
    clut = *(u16 *)(rec + 0xE);
    w0 = *(u32 *)rec;
    if (flags & 8) {
        addPrimLen(slot, p, 9);
        p[1] = *(u32 *)(rec + 4) | 0x2C000000;
    } else {
        u32 rgb;

        *(u32 *)SPAD(0xE0) = (u32)D_800C0DC0[(depth / 0x200) & 0x1F] << 16;
        gte_lwc2(6, rec, 4);
        gte_ld_wait();
        gte_dpcs();
        addPrimLen(slot, p, 9);
        gte_swc2(22, &rgb, 0);
        p[1] = rgb;
    }
    p[3] = (w0 & 0xFFFF0000) | clut;
    p[7] = clut + 0x1F00;
    p[9] = clut + 0x1F1F;
    p[5] = (w0 << 16) | (clut + 0x1F);
    gte_swc2(12, &sxy[0], 0);
    gte_swc2(13, &sxy[1], 0);
    gte_swc2(14, &sxy[2], 0);
    gte_swc2(12, p, 8);
    gte_swc2(13, p, 0x10);
    p[6] = ((u32)(((s16)(sxy[2] >> 16) << 1) - (s16)(sxy[1] >> 16)) << 16) | (u16)(((s16)sxy[2] << 1) - (u16)sxy[1]);
    p[8] = ((u32)(((s16)(sxy[2] >> 16) << 1) - (s16)(sxy[0] >> 16)) << 16) | (u16)(((s16)sxy[2] << 1) - (u16)sxy[0]);
}
#undef SPAD
#undef LOAD_CTRL8
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80029C18);
#endif

void func_8002A158(void) {
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
#define SW(o) (*(u32 *)SPAD(o))

void func_8002A6E8(u8 *arg0, s32 arg1, s32 arg2);

/* Draws one placed model rec (+0 the address of its head, +4 a 3 x 3 halfword matrix, +0x24 its position, +0x2A a mesh index, +0x2C a colour) with
 * func_8002A6E8. The position is rotated into view (RTPS; its depth / 4 and screen xy decide): it is dropped when deeper than the halfword at scratchpad 6 or
 * nearer than 0x30 >> (the scale byte at 0x74), or when its screen x / y is more than 0x400 outside the -0x160 / -0x88 origin; flags bit 6 draws it
 * unchecked while it is nearer than the limit. The matrix and position are shifted up by the scale byte, the mesh chosen by depth (the head's words +0x70 /
 * +0x74 / +0x78 under 0x2BD / under 0x709 / beyond, plus 0x14, in scratchpad 0xE8), the fog word of scratchpad 0xE0 made from the table at D_800C0DC0 (none with
 * flags bit 3; bit 7 moves the table value's bits 2.. up four places), the camera matrix multiplied by the model's into scratchpad 0xC0 and the camera's
 * translation moved by the position into 0xD4, and these loaded as the GTE rotation and translation for the draw. flags bit 5 steps the mesh on by 20 bytes
 * per the index. */
void func_8002A160(u8 *rec, s32 flags) {
    extern u8 D_800C0DC0[];
    SVECTOR pos;
    s16 m[9];
    s16 *out = SPAD(0xC0);
    u32 sxy;
    s32 depth, limit, sc, i, mac[3];
    u8 *hdr;
    u32 mesh;

    gte_ctc2(0, ((u32 *)SPAD(8))[0]);
    gte_ctc2(1, ((u32 *)SPAD(8))[1]);
    gte_ctc2(2, ((u32 *)SPAD(8))[2]);
    gte_ctc2(3, ((u32 *)SPAD(8))[3]);
    gte_ctc2(4, ((u32 *)SPAD(8))[4]);
    gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
    gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
    gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
    gte_lwc2(0, rec, 0x24);
    gte_lwc2(1, rec, 0x28);
    gte_ld_wait();
    gte_rtps();
    sxy = gte_mfc2(14);
    depth = (s32)gte_mfc2(19) >> 2;
    limit = *(u16 *)SPAD(6);
    if (!((flags & 0x40) && depth < limit)) {
        if (limit < depth) {
            return;
        }
        if (depth < (0x30 >> *(u8 *)SPAD(0x74))) {
            return;
        }
        if ((u16)(sxy + 0x160) > 0x400) {
            return;
        }
        if ((u16)((sxy >> 16) + 0x88) > 0x400) {
            return;
        }
    }
    pos = *(SVECTOR *)(rec + 0x24);
    sc = *(u8 *)SPAD(0x74);
    for (i = 0; i < 9; i++) {
        m[i] = *(s16 *)(rec + 4 + i * 2);
    }
    if (sc != 0) {
        pos.vx <<= sc;
        pos.vy <<= sc;
        pos.vz <<= sc;
        for (i = 0; i < 9; i++) {
            m[i] <<= sc;
        }
    }
    hdr = PS1_P(u8, *(u32 *)rec);
    if (depth >= 0x709) {
        mesh = *(u32 *)(hdr + 0x78) + 0x14;
    } else if (depth >= 0x2BD) {
        mesh = *(u32 *)(hdr + 0x74) + 0x14;
    } else {
        mesh = *(u32 *)(hdr + 0x70) + 0x14;
    }
    SW(0xE8) = mesh;
    if (flags & 8) {
        SW(0xE0) = 0;
    } else if (flags & 0x80) {
        u32 a = D_800C0DC0[(depth / 128) & 0x1F];

        SW(0xE0) = (((a >> 2) << 6) + (a & 3)) << 16;
    } else {
        SW(0xE0) = D_800C0DC0[(depth / 128) & 0x1F] << 16;
    }
    gte_ctc2(0, ((u32 *)SPAD(8))[0]);
    gte_ctc2(1, ((u32 *)SPAD(8))[1]);
    gte_ctc2(2, ((u32 *)SPAD(8))[2]);
    gte_ctc2(3, ((u32 *)SPAD(8))[3]);
    gte_ctc2(4, ((u32 *)SPAD(8))[4]);
    for (i = 0; i < 3; i++) {
        gte_mtc2(9, (u16)m[i]);
        gte_mtc2(10, (u16)m[i + 3]);
        gte_mtc2(11, (u16)m[i + 6]);
        gte_ld_wait();
        gte_mvmva(1, 0, 3, 3, 0);
        out[i] = gte_mfc2(9);
        out[i + 3] = gte_mfc2(10);
        out[i + 6] = gte_mfc2(11);
    }
    gte_ctc2(0, ((u32 *)SPAD(8))[0]);
    gte_ctc2(1, ((u32 *)SPAD(8))[1]);
    gte_ctc2(2, ((u32 *)SPAD(8))[2]);
    gte_ctc2(3, ((u32 *)SPAD(8))[3]);
    gte_ctc2(4, ((u32 *)SPAD(8))[4]);
    gte_lwc2(0, &pos, 0);
    gte_lwc2(1, &pos, 4);
    gte_ld_wait();
    gte_mvmva(1, 0, 0, 3, 0);
    gte_swc2(25, mac, 0);
    gte_swc2(26, mac, 4);
    gte_swc2(27, mac, 8);
    SW(0xD4) = SW(0x1C) + mac[0];
    SW(0xD8) = SW(0x20) + mac[1];
    SW(0xDC) = SW(0x24) + mac[2];
    gte_ctc2(0, ((u32 *)SPAD(0xC0))[0]);
    gte_ctc2(1, ((u32 *)SPAD(0xC0))[1]);
    gte_ctc2(2, ((u32 *)SPAD(0xC0))[2]);
    gte_ctc2(3, ((u32 *)SPAD(0xC0))[3]);
    gte_ctc2(4, ((u32 *)SPAD(0xC0))[4]);
    gte_ctc2(5, ((u32 *)SPAD(0xC0))[5]);
    gte_ctc2(6, ((u32 *)SPAD(0xC0))[6]);
    gte_ctc2(7, ((u32 *)SPAD(0xC0))[7]);
    if (flags & 0x20) {
        func_8002A6E8(PS1_P(u8, SW(0xE8) + *(s16 *)(rec + 0x2A) * 20), *(u32 *)(rec + 0x2C) & 0x2FFFFFF, flags);
    } else {
        func_8002A6E8(PS1_P(u8, SW(0xE8)), *(u32 *)(rec + 0x2C) & 0x2FFFFFF, flags);
    }
}
#undef SW
#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002A160);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))

/* Draws a small mesh: arg0 is its head (byte +0 the triangle count, +1 the quad count, words +4 / +8 the triangle / quad arrays of 12-byte records, +0xC the
 * clut / tpage word, +0x10 the vertex table of 8-byte vertices). A record holds up to four uv halfwords (+0..+6) and the vertex indices after them (+8..). Each
 * face's vertices are copied to scratchpad 0x100, rotated (RTPT, the fourth of a quad by RTPS) and the face is dropped when it faces away (NCLIP, MAC0 <= 0)
 * unless arg2 bit 0x40 is set; a kept one is coloured by DPCS from arg1 (RGBC code 0x24 / 0x2C) and becomes a POLY_FT3 (0x20 bytes) or POLY_FT4 (0x28), linked
 * at its average depth / 2. arg2 bit 8 keeps the plain colour arg1; without it each face's colour is the one DPCS made (RGB2), which the next face then also
 * stores. The fog word at scratchpad 0xE0 is or-ed into the first uv word. */
void func_8002A6E8(u8 *arg0, s32 arg1, s32 arg2) {
    u32 n = arg0[0];
    u16 *uv = PS1_P(u16, *(u32 *)(arg0 + 4));
    u32 w = *(u32 *)(arg0 + 0xC);
    u8 *vtab = PS1_P(u8, *(u32 *)(arg0 + 0x10));
    SVECTOR *sv = SPAD(0x100);
    u32 col = arg1 | 0x24000000;
    u32 *slot;
    u32 *p;
    s32 mac0;
    s32 otz;
    s32 draw;

    gte_mtc2(6, col);
    while (n != 0) {
        u8 *idx = (u8 *)uv + 8;

        sv[0] = *(SVECTOR *)(vtab + idx[0] * 8); /* PS1-layout: 8-byte vertex records */
        sv[1] = *(SVECTOR *)(vtab + idx[1] * 8);
        sv[2] = *(SVECTOR *)(vtab + idx[2] * 8);
        gte_lwc2(0, sv, 0);
        gte_lwc2(1, sv, 4);
        gte_lwc2(2, sv, 8);
        gte_lwc2(3, sv, 12);
        gte_lwc2(4, sv, 16);
        gte_lwc2(5, sv, 20);
        gte_ld_wait();
        gte_rtpt();
        n--;
        draw = (arg2 & 0x40) != 0;
        if (!draw) {
            gte_ld_wait();
            gte_nclip();
            mac0 = gte_mfc2(24);
            draw = mac0 > 0;
        }
        if (draw) {
            gte_ld_wait();
            gte_dpcs();
            p = PS1_P(u32, *(u32 *)SPAD(0x70));
            *(u32 *)SPAD(0x70) += 0x20;
            gte_swc2(12, p, 8);
            gte_swc2(13, p, 0x10);
            gte_swc2(14, p, 0x18);
            gte_ld_wait();
            gte_avsz3();
            otz = gte_mfc2(7);
            slot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + (otz >> 1);
            addPrimLen(slot, p, 7);
            if (!(arg2 & 8)) {
                col = gte_mfc2(22);
            }
            p[1] = col;
            p[3] = (w & 0xFFFF0000) | uv[0] | *(u32 *)SPAD(0xE0);
            p[5] = (w << 16) | uv[1];
            p[7] = uv[2];
        }
        uv += 6;
    }

    n = arg0[1];
    uv = PS1_P(u16, *(u32 *)(arg0 + 8));
    col = arg1 | 0x2C000000;
    gte_mtc2(6, col);
    while (n != 0) {
        u8 *idx = (u8 *)uv + 8;

        sv[0] = *(SVECTOR *)(vtab + idx[0] * 8); /* PS1-layout: 8-byte vertex records */
        sv[1] = *(SVECTOR *)(vtab + idx[1] * 8);
        sv[2] = *(SVECTOR *)(vtab + idx[2] * 8);
        sv[3] = *(SVECTOR *)(vtab + idx[3] * 8);
        gte_lwc2(0, sv, 0);
        gte_lwc2(1, sv, 4);
        gte_lwc2(2, sv, 8);
        gte_lwc2(3, sv, 12);
        gte_lwc2(4, sv, 16);
        gte_lwc2(5, sv, 20);
        gte_ld_wait();
        gte_rtpt();
        n--;
        draw = (arg2 & 0x40) != 0;
        if (!draw) {
            gte_ld_wait();
            gte_nclip();
            mac0 = gte_mfc2(24);
            draw = mac0 > 0;
        }
        if (draw) {
            gte_ld_wait();
            gte_dpcs();
            p = PS1_P(u32, *(u32 *)SPAD(0x70));
            *(u32 *)SPAD(0x70) += 0x28;
            gte_swc2(12, p, 8);
            gte_swc2(13, p, 0x10);
            gte_swc2(14, p, 0x18);
            gte_lwc2(0, sv, 24);
            gte_lwc2(1, sv, 28);
            gte_ld_wait();
            gte_rtps();
            gte_swc2(14, p, 0x20);
            gte_ld_wait();
            gte_avsz4();
            otz = gte_mfc2(7);
            slot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + (otz >> 1);
            addPrimLen(slot, p, 9);
            if (!(arg2 & 8)) {
                col = gte_mfc2(22);
            }
            p[1] = col;
            p[3] = (w & 0xFFFF0000) | uv[0] | *(u32 *)SPAD(0xE0);
            p[5] = (w << 16) | uv[1];
            p[7] = uv[2];
            p[9] = uv[3];
        }
        uv += 6;
    }
}
#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002A6E8);
#endif

void func_8002AB68(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002AB70);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002AEE4);

#ifdef NON_MATCHING
typedef void StgListFn(u32 list, s32 w30, s32 w2C, s32 flags);

/* FUNCTIONAL: equivalence checked against the asm by a test (src/pc/functest/func_8002B2C8.c); the build keeps the asm. A handwritten function (GTE), the family of func_80023728: the original
 * loads the matrix through t0 and t4-t6 with no nop after a load, which cc1 cannot give from gte_ctc2 statements (docs/hard.md). */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
/* Proposed name Stg_model_draw_start (name source: behaviour). The model's point is rotated by the scene's camera (scratchpad words 0x08..0x24 in control registers 0..7) and its depth
 * (the sz3 / 4) picks the draw: out of range (above the halfword at scratchpad 6 or under 0x30) nothing happens; else the list pointer +0x70 / +0x74 / +0x78 (by the depth 0x2BD and 0x709) of the
 * record's table, + 0x14, goes to scratchpad 0xE8 and the fog word at 0xE0 is D_800C0DC0[(depth / 128) & 0x1F] << 16. The model's own rotation (rot, applied to the three columns with the scene's
 * matrix in the registers) is stored as halfwords at scratchpad 0xC0..0xD0, the point (rotated without translation) plus the scene's words 0x1C..0x24 as the translation at 0xD4..0xDC, those eight
 * words become the GTE matrix and func_8002B644 draws the list (skipping 0x14 bytes times the pad halfword when bit 0x20 of the flags is set). */
static void stg_model_draw(StgModelRec *rec, s32 flags, StgListFn *draw_list) {
    u32 *words;
    u16 *out;
    u16 *cols;
    u32 *tab;
    s32 depth;
    s32 mac[3];
    u32 list;
    s32 i;

    words = SPAD(8);
    gte_ctc2(0, words[0]);
    gte_ctc2(1, words[1]);
    gte_ctc2(2, words[2]);
    gte_ctc2(3, words[3]);
    gte_ctc2(4, words[4]);
    gte_ctc2(5, words[5]);
    gte_ctc2(6, words[6]);
    gte_ctc2(7, words[7]);
    gte_lwc2(0, &rec->pos, 0);
    gte_lwc2(1, &rec->pos, 4);
    gte_ld_wait();
    gte_rtps();
    depth = (s32)gte_mfc2(19) >> 2;
    if (*(u16 *)SPAD(6) < depth || depth < 0x30) {
        return;
    }
    tab = PS1_P(u32, rec->lists);
    if (depth >= 0x709) {
        list = tab[0x78 / 4] + 0x14;
    } else if (depth >= 0x2BD) {
        list = tab[0x74 / 4] + 0x14;
    } else {
        list = tab[0x70 / 4] + 0x14;
    }
    *(u32 *)SPAD(0xE8) = list;
    *(u32 *)SPAD(0xE0) = (u32)D_800C0DC0[(depth / 128) & 0x1F] << 16;
    gte_ctc2(0, words[0]);
    gte_ctc2(1, words[1]);
    gte_ctc2(2, words[2]);
    gte_ctc2(3, words[3]);
    gte_ctc2(4, words[4]);
    cols = (u16 *)&rec->rot;
    out = SPAD(0xC0);
    for (i = 0; i < 3; i++) { /* the three columns of the rotation: element (row, column) is halfword 3 * row + column */
        gte_mtc2(9, cols[i]);
        gte_mtc2(10, cols[i + 3]);
        gte_mtc2(11, cols[i + 6]);
        gte_ld_wait();
        gte_mvmva(1, 0, 3, 3, 0);
        out[i] = gte_mfc2(9);
        out[i + 3] = gte_mfc2(10);
        out[i + 6] = gte_mfc2(11);
    }
    gte_ctc2(0, words[0]);
    gte_ctc2(1, words[1]);
    gte_ctc2(2, words[2]);
    gte_ctc2(3, words[3]);
    gte_ctc2(4, words[4]);
    gte_lwc2(0, &rec->pos, 0);
    gte_lwc2(1, &rec->pos, 4);
    gte_ld_wait();
    gte_mvmva(1, 0, 0, 3, 0);
    gte_swc2(25, mac, 0);
    gte_swc2(26, mac, 4);
    gte_swc2(27, mac, 8);
    *(u32 *)SPAD(0xD4) = *(u32 *)SPAD(0x1C) + mac[0];
    *(u32 *)SPAD(0xD8) = *(u32 *)SPAD(0x20) + mac[1];
    *(u32 *)SPAD(0xDC) = *(u32 *)SPAD(0x24) + mac[2];
    words = SPAD(0xC0);
    gte_ctc2(0, words[0]);
    gte_ctc2(1, words[1]);
    gte_ctc2(2, words[2]);
    gte_ctc2(3, words[3]);
    gte_ctc2(4, words[4]);
    gte_ctc2(5, words[5]);
    gte_ctc2(6, words[6]);
    gte_ctc2(7, words[7]);
    list = *(u32 *)SPAD(0xE8);
    if (flags & 0x20) {
        list += rec->pos.pad * 0x14;
    }
    draw_list(list, rec->w30, rec->w2C, flags);
}

/* The model draw step whose list func_8002B644 draws (Gouraud); func_8002BD48 below is its twin for func_8002C0C4. */
void func_8002B2C8(StgModelRec *rec, s32 flags) {
    stg_model_draw(rec, flags, func_8002B644);
}
#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002B2C8);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by a test (src/pc/functest/func_8002B644.c); the build keeps the asm. A handwritten function (GTE), the family of func_8002A6E8 (the same head: counts, two record
 * lists, +0xC word, vertex table), called by func_8002B2C8 with the list pointer, the colour table (w30) and the shade word (w2C). */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
/* The Gouraud-shaded sibling of func_8002A6E8: draws a mesh into the ordering table at scratchpad 0x3C from the write pointer at scratchpad 0x70, one POLY_GT3 (0x28 bytes, tag length 9, code 0x34) per triangle
 * record and one POLY_GT4 (0x34 bytes, length 12, code 0x3C) per quad record; no face is culled (NCLIP runs, its result is not read). Each vertex's colour is the word w30[vertex index], each channel scaled
 * by a byte of w2C (bits 0..7, 8..15, 16..23) and shifted right by 7; the code byte of the first colour word is the top byte of w2C | 0x34, and of the quads the top byte of the last triangle's third
 * colour (0 when a triangle was drawn, as the colour has no top byte) or else of w2C, | 0x3C. The halfwords of the record go to +0xC (with the high half of the head's +0xC word, bits 5 and 6 cleared,
 * and the fog word at scratchpad 0xE0), +0x18 (with that word's low half in the top), +0x24 and, for a quad, +0x30. */
static u32 stg_shade(u32 c, u32 rs, u32 gs, u32 bs) {
    return (((c & 0xFF) * rs >> 7) & 0xFF) | ((((c & 0xFF00) * gs) >> 7) & 0xFF00) | ((((c & 0xFF0000) * bs) >> 7) & 0xFF0000);
}

void func_8002B644(u32 list, s32 w30, s32 w2C, s32 flags) {
    u8 *head = PS1_P(u8, list);
    u32 *ctab = PS1_P(u32, w30);
    u8 *vtab = PS1_P(u8, *(u32 *)(head + 0x10)); /* PS1-layout: 8-byte vertex records (SVECTOR), indexed by byte in the loops below */
    u32 w = *(u32 *)(head + 0xC) & ~0x60u;
    u32 rs = (u32)w2C & 0xFF;
    u32 gs = ((u32)w2C >> 8) & 0xFF;
    u32 bs = ((u32)w2C >> 16) & 0xFF;
    u32 n = head[0];
    u16 *rec = PS1_P(u16, *(u32 *)(head + 4));
    u32 last = (u32)w2C;
    u32 code = ((u32)w2C >> 24 << 24) | 0x34000000u;
    SVECTOR *sv = SPAD(0x100);
    u32 *slot;
    u32 *p;
    u8 *idx;

    gte_mtc2(6, code);
    while (n != 0) {
        idx = (u8 *)rec + 8; /* PS1-layout: the vertex indices at +8 of the 12-byte face record */
        sv[0] = *(SVECTOR *)(vtab + idx[0] * 8); /* PS1-layout: 8-byte vertex records */
        sv[1] = *(SVECTOR *)(vtab + idx[1] * 8);
        sv[2] = *(SVECTOR *)(vtab + idx[2] * 8);
        gte_lwc2(0, sv, 0);
        gte_lwc2(1, sv, 4);
        gte_lwc2(2, sv, 8);
        gte_lwc2(3, sv, 12);
        gte_lwc2(4, sv, 16);
        gte_lwc2(5, sv, 20);
        gte_ld_wait();
        gte_rtpt();
        gte_nclip();
        n--;
        p = PS1_P(u32, *(u32 *)SPAD(0x70));
        *(u32 *)SPAD(0x70) += 0x28;
        gte_swc2(12, p, 8);
        gte_swc2(13, p, 0x14);
        gte_swc2(14, p, 0x20);
        gte_ld_wait();
        gte_avsz3();
        slot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + (gte_mfc2(7) >> 1);
        addPrimLen(slot, p, 9);
        p[1] = code | stg_shade(ctab[idx[0]], rs, gs, bs);
        p[4] = stg_shade(ctab[idx[1]], rs, gs, bs);
        last = stg_shade(ctab[idx[2]], rs, gs, bs);
        p[7] = last;
        p[3] = (w & 0xFFFF0000u) | rec[0] | *(u32 *)SPAD(0xE0);
        p[6] = (w << 16) | rec[1];
        p[9] = rec[2];
        rec += 6;
    }

    n = head[1];
    rec = PS1_P(u16, *(u32 *)(head + 8));
    code = (last >> 24 << 24) | 0x3C000000u;
    gte_mtc2(6, code);
    while (n != 0) {
        idx = (u8 *)rec + 8; /* PS1-layout: the vertex indices at +8 of the 12-byte face record */
        sv[0] = *(SVECTOR *)(vtab + idx[0] * 8); /* PS1-layout: 8-byte vertex records */
        sv[1] = *(SVECTOR *)(vtab + idx[1] * 8);
        sv[2] = *(SVECTOR *)(vtab + idx[2] * 8);
        sv[3] = *(SVECTOR *)(vtab + idx[3] * 8);
        gte_lwc2(0, sv, 0);
        gte_lwc2(1, sv, 4);
        gte_lwc2(2, sv, 8);
        gte_lwc2(3, sv, 12);
        gte_lwc2(4, sv, 16);
        gte_lwc2(5, sv, 20);
        gte_ld_wait();
        gte_rtpt();
        gte_nclip();
        n--;
        p = PS1_P(u32, *(u32 *)SPAD(0x70));
        *(u32 *)SPAD(0x70) += 0x34;
        gte_swc2(12, p, 8);
        gte_swc2(13, p, 0x14);
        gte_swc2(14, p, 0x20);
        gte_lwc2(0, sv, 24);
        gte_lwc2(1, sv, 28);
        gte_ld_wait();
        gte_rtps();
        gte_swc2(14, p, 0x2C);
        gte_ld_wait();
        gte_avsz4();
        slot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + (gte_mfc2(7) >> 1);
        addPrimLen(slot, p, 12);
        p[1] = code | stg_shade(ctab[idx[0]], rs, gs, bs);
        p[4] = stg_shade(ctab[idx[1]], rs, gs, bs);
        p[7] = stg_shade(ctab[idx[2]], rs, gs, bs);
        p[10] = stg_shade(ctab[idx[3]], rs, gs, bs);
        p[3] = (w & 0xFFFF0000u) | rec[0] | *(u32 *)SPAD(0xE0);
        p[6] = (w << 16) | rec[1];
        p[9] = rec[2];
        p[12] = rec[3];
        rec += 6;
    }
}
#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002B644);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by a test (src/pc/functest/func_8002BD48.c); the build keeps the asm. The asm is word for word func_8002B2C8's (892 B, handwritten GTE) except
 * the callee: the list goes to func_8002C0C4 (asm). Proposed name Stg_model_draw_start2. */
void func_8002BD48(StgModelRec *rec, s32 flags) {
    stg_model_draw(rec, flags, func_8002C0C4);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002BD48);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by a test (src/pc/functest/func_8002C0C4.c); the build keeps the asm. The sibling of func_8002B644 for func_8002BD48 (the same head, vertex copies and GTE
 * sequence), flat in what it takes: the colour table w30 is read in order, three words per triangle record and four per quad record (not by vertex index), shaded by the same three scale bytes of w2C; the
 * codes are the constants 0x36000000 (triangles) and 0x3E000000 (quads); the head word at +0xC is not masked, and the word at +0x18 carries 0x200000; no face is culled. The fourth argument is never read. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
void func_8002C0C4(u32 list, s32 w30, s32 w2C, s32 flags) {
    u8 *head = PS1_P(u8, list);
    u32 *ctab = PS1_P(u32, w30);
    u8 *vtab = PS1_P(u8, *(u32 *)(head + 0x10)); /* PS1-layout: 8-byte vertex records, indexed by byte in the loops below */
    u32 w = *(u32 *)(head + 0xC); /* PS1-layout: the list header: counts at +0 (triangles) and +1 (quads), record pointers at +4 (triangles) and +8 (quads), the head word at +0xC, the vertex pointer at +0x10 */
    u32 rs = (u32)w2C & 0xFF;
    u32 gs = ((u32)w2C >> 8) & 0xFF;
    u32 bs = ((u32)w2C >> 16) & 0xFF;
    u32 n = head[0]; /* PS1-layout: the list header's triangle count (+0) */
    u16 *rec = PS1_P(u16, *(u32 *)(head + 4)); /* PS1-layout: the list header's triangle record pointer (+4) */
    SVECTOR *sv = SPAD(0x100);
    u32 *slot;
    u32 *p;
    u8 *idx;

    gte_mtc2(6, 0x36000000u);
    while (n != 0) {
        idx = (u8 *)rec + 8; /* PS1-layout: the vertex indices at +8 of the 12-byte face record */
        sv[0] = *(SVECTOR *)(vtab + idx[0] * 8); /* PS1-layout: 8-byte vertex records */
        sv[1] = *(SVECTOR *)(vtab + idx[1] * 8); /* PS1-layout: as the line above */
        sv[2] = *(SVECTOR *)(vtab + idx[2] * 8); /* PS1-layout: as the line above */
        gte_lwc2(0, sv, 0);
        gte_lwc2(1, sv, 4);
        gte_lwc2(2, sv, 8);
        gte_lwc2(3, sv, 12);
        gte_lwc2(4, sv, 16);
        gte_lwc2(5, sv, 20);
        gte_ld_wait();
        gte_rtpt();
        gte_nclip();
        n--;
        p = PS1_P(u32, *(u32 *)SPAD(0x70));
        *(u32 *)SPAD(0x70) += 0x28;
        gte_swc2(12, p, 8);
        gte_swc2(13, p, 0x14);
        gte_swc2(14, p, 0x20);
        gte_ld_wait();
        gte_avsz3();
        slot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + (gte_mfc2(7) >> 1);
        addPrimLen(slot, p, 9);
        p[1] = 0x36000000u | stg_shade(ctab[0], rs, gs, bs);
        p[4] = stg_shade(ctab[1], rs, gs, bs);
        p[7] = stg_shade(ctab[2], rs, gs, bs);
        p[3] = (w & 0xFFFF0000u) | rec[0] | *(u32 *)SPAD(0xE0);
        p[6] = (w << 16) | rec[1] | 0x200000u;
        p[9] = rec[2];
        ctab += 3;
        rec += 6;
    }

    n = head[1]; /* PS1-layout: the list header's quad count (+1) */
    rec = PS1_P(u16, *(u32 *)(head + 8)); /* PS1-layout: the list header's quad record pointer (+8) */
    gte_mtc2(6, 0x3E000000u);
    while (n != 0) {
        idx = (u8 *)rec + 8; /* PS1-layout: the vertex indices at +8 of the 12-byte face record */
        sv[0] = *(SVECTOR *)(vtab + idx[0] * 8); /* PS1-layout: 8-byte vertex records */
        sv[1] = *(SVECTOR *)(vtab + idx[1] * 8); /* PS1-layout: as the line above */
        sv[2] = *(SVECTOR *)(vtab + idx[2] * 8); /* PS1-layout: as the line above */
        sv[3] = *(SVECTOR *)(vtab + idx[3] * 8); /* PS1-layout: as the line above */
        gte_lwc2(0, sv, 0);
        gte_lwc2(1, sv, 4);
        gte_lwc2(2, sv, 8);
        gte_lwc2(3, sv, 12);
        gte_lwc2(4, sv, 16);
        gte_lwc2(5, sv, 20);
        gte_ld_wait();
        gte_rtpt();
        gte_nclip();
        n--;
        p = PS1_P(u32, *(u32 *)SPAD(0x70));
        *(u32 *)SPAD(0x70) += 0x34;
        gte_swc2(12, p, 8);
        gte_swc2(13, p, 0x14);
        gte_swc2(14, p, 0x20);
        gte_lwc2(0, sv, 24);
        gte_lwc2(1, sv, 28);
        gte_ld_wait();
        gte_rtps();
        gte_swc2(14, p, 0x2C);
        gte_ld_wait();
        gte_avsz4();
        slot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + (gte_mfc2(7) >> 1);
        addPrimLen(slot, p, 12);
        p[1] = 0x3E000000u | stg_shade(ctab[0], rs, gs, bs);
        p[4] = stg_shade(ctab[1], rs, gs, bs);
        p[7] = stg_shade(ctab[2], rs, gs, bs);
        p[10] = stg_shade(ctab[3], rs, gs, bs);
        p[3] = (w & 0xFFFF0000u) | rec[0] | *(u32 *)SPAD(0xE0);
        p[6] = (w << 16) | rec[1] | 0x200000u;
        p[9] = rec[2];
        p[12] = rec[3];
        ctab += 4;
        rec += 6;
    }
}
#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002C0C4);
#endif

/* A 12-byte queue record at D_800ACE00 (PS1-layout). */
typedef struct {
    u16 f0;   /* 0x00 */
    s16 f2;   /* 0x02 */
    u16 f4;   /* 0x04 */
    s16 f6;   /* 0x06: bits 0-11 and 12-15 hold two packed values */
    u16 f8;   /* 0x08: low 14 bits a value, top 2 bits the next f6 */
    s16 fA;   /* 0x0A */
} QueueRec;
extern QueueRec D_800ACE00[]; /* the queued records; the count is the word at D_800987D8 */
extern s32 D_800987D8[];      /* the queue's length; outside the gp window: [] */
void func_8002CBDC(QueueRec *rec, s32 a, s32 b, s32 c, s32 d);
#ifdef NON_MATCHING
s32 func_80048E6C(u8 *arg0);
extern s16 D_800ACE02[], D_800ACE04[], D_800ACE06[], D_800ACE08[], D_800ACE0A[]; /* the fields of D_800ACE00[n], as the asm names them */

/* Queues one record (up to 0x40; D_800987D8 is the count) for func_8002CB18, like func_8002C8CC but the height is the probe's result as it is (no floor
 * at the halfword +0x16) unless the byte +0x76 is set, then that halfword: arg0's halfword +0x14, the height, +0x18, arg1 with arg3 in bits 14.., the
 * low 12 bits of (+0x56 - +0x116) with arg2 / 64 above them, and the height's difference from +0x16. Not matched (docs/hard.md): 63 differing lines, 316
 * bytes against 312; the target keeps n and n * 12 live across the probe call. */
void func_8002C794(u8 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    u32 n = D_800987D8[0];
    s32 h, cnt;
    u32 w56, w116, w16;

    if (n < 0x40) {
        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(arg0 + 0x14);
        if (*(s8 *)(arg0 + 0x76) != 0) {
            h = *(s16 *)(arg0 + 0x16);
        } else {
            h = func_80048E6C(arg0);
        }
        D_800ACE02[n * 6] = h;
        D_800ACE04[n * 6] = *(u16 *)(arg0 + 0x18);
        /* the original's order of loads and stores (they can overlap when arg0 lies in the queue or on the count): +0x56 and +0x116 before the store
         * of +8, the count read before the store of +6, +0x16 read after it and before the count's store */
        w56 = *(u16 *)(arg0 + 0x56);
        w116 = *(u16 *)(arg0 + 0x116);
        D_800ACE08[n * 6] = arg1 | (arg3 << 14);
        cnt = D_800987D8[0];
        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | ((arg2 >> 6) << 12);
        w16 = *(u16 *)(arg0 + 0x16);
        D_800987D8[0] = cnt + 1;
        D_800ACE0A[n * 6] = h - w16;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002C794);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
s32 func_80048E6C(u8 *arg0);

/* Queues one record (up to 0x40 of them; D_800987D8 is the count) for func_8002CB18 to draw: from the actor arg0 its halfword +0x14, its height
 * (the halfword +0x16 when the byte +0x76 is set, else the higher of that and the height probe func_80048E6C finds), +0x18, the low 12 bits of +0x56 with
 * arg2 / 64 above them, arg1 with arg3 in bits 14.., and the height's difference from +0x16. */
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    u32 n = D_800987D8[0];

    if (n < 0x40) {
        QueueRec *q = &D_800ACE00[n];
        s32 h;
        u32 w56, w16, cnt;

        q->f0 = *(u16 *)(arg0 + 0x14);
        if (*(s8 *)(arg0 + 0x76) != 0) {
            h = *(s16 *)(arg0 + 0x16);
        } else {
            s32 floor = *(s16 *)(arg0 + 0x16);

            h = func_80048E6C(arg0);
            if (h < floor) {
                h = floor;
            }
        }
        q->f2 = h;
        q->f4 = *(u16 *)(arg0 + 0x18);
        /* the original's order of loads and stores (they can overlap when arg0 lies in the queue or on the count): +0x56 before the store of +8, the
         * count read again before the store of +6, +0x16 read after it and before the count's store (as func_8002C794) */
        w56 = *(u16 *)(arg0 + 0x56);
        q->f8 = arg1 | (arg3 << 14);
        cnt = D_800987D8[0];
        q->f6 = (w56 & 0xFFF) | ((arg2 >> 6) << 12);
        w16 = *(u16 *)(arg0 + 0x16);
        D_800987D8[0] = cnt + 1;
        q->fA = h - w16;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002C8CC);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by a test (src/pc/functest/func_8002CA10.c). Not matched at -G32 (docs/hard.md): the asm reads
 * the count word D_800987D8 by its full address three times, the [] extern the PC link needs makes cc1 share one address register. */
s32 func_80048EA4(u8 *pos, s32 *vec, s32 arg2, u32 arg3);

/* Queues one record (up to 0x40 of them; D_800987D8 is the count) for func_8002CB18 to draw, like func_8002C8CC but from a position instead of an actor:
 * pos is 8 bytes of halfwords (x +0, y +2, z +4, +6 the next f6 value). The height is what the height probe func_80048EA4 finds at that position (no vector, no offset,
 * the mask 0xFFFF); the record gets x, the height, z, flags8 with the halfword +6 in bits 14.., the low 12 bits of low12 with div64 / 64 above them, and the
 * height's difference from y. */
void func_8002CA10(u8 *pos, s32 flags8, s32 div64, s32 low12) {
    u32 n = D_800987D8[0];

    if (n < 0x40) {
        QueueRec *q = &D_800ACE00[n];
        s32 h;
        u32 w4, w6, cnt, w2;

        q->f0 = *(u16 *)pos;
        h = func_80048EA4(pos, 0, 0, 0xFFFF);
        q->f2 = h;
        /* the original's order of loads and stores (they can overlap when pos lies in the queue or on the count): +4 before the store of +6, the
         * count read again after the store of +8, +2 after that and before the count's store (as func_8002C8CC) */
        w4 = *(u16 *)(pos + 4);
        q->f6 = (low12 & 0xFFF) | ((div64 >> 6) << 12);
        q->f4 = w4;
        w6 = *(u16 *)(pos + 6);
        q->f8 = flags8 | (w6 << 14);
        cnt = D_800987D8[0];
        w2 = *(u16 *)(pos + 2);
        D_800987D8[0] = cnt + 1;
        q->fA = h - w2;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002CA10);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. Not
 * matched (the original walks the records by three separate pointers; one attempt, 38 differing lines); the [] scalar would keep it
 * FUNCTIONAL anyway. */
/* Drains the queue: unpacks each record and hands it to func_8002CBDC, then empties the queue. */
void func_8002CB18(void) {
    s32 i;
    s32 n = D_800987D8[0];
    QueueRec *rec = D_800ACE00;

    for (i = 0; i < n; i++, rec++) {
        s32 v = rec->f6;
        s32 w = rec->f8;

        rec->f6 = w >> 14;
        func_8002CBDC(rec, w & 0x3FFF, (v & 0xF000) >> 6, v & 0xFFF, rec->fA);
    }
    D_800987D8[0] = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002CB18);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))

/* Draws one queued record as a semi-transparent textured quad (POLY_FT4, code 0x2E, 0x28 bytes from the write pointer at scratchpad 0x70): the point
 * rec->f0/f2/f4 (shifted up by the scale byte at scratchpad 0x74) is projected with the camera matrix (0x08..0x10, translation 0x30) and dropped when
 * its depth / 4 is over the limit (the halfword at 6) or under 0x30; the pointer moves on in any case, and the record is not drawn at all when d is
 * 0x241 or more. d < 0x40 gives the full colour 0x808080, above it a fade (0x240 - d) / 4 in each channel. Three corners are the point offset by
 * radius a at the angles c - b and c + b (a quarter-circle fan: sine / cosine of the angle times a, shifted back by the scale) and the mirror image
 * of them through the point, the fourth the mirror of the first; they go through RTPT / RTPS with the translation of scratchpad 0x1C. The texture
 * is a fixed 0x3EF4 clut and 0x45 tpage with a window of 32 x 32 pixels whose position depends on whether f6 is set. Linked at the average depth / 2
 * (AVSZ4). */
void func_8002CBDC(QueueRec *rec, s32 a, s32 b, s32 c, s32 d) {
    s16 vh[16];
    s32 depth, shift, sa, sb, x, y, z;
    u32 *p;
    u32 *tr = SPAD(0x1C);
    u32 *slot;
    u8 *pb;

    vh[3] = vh[7] = vh[11] = vh[15] = 0; /* the original leaves the pad halves as they were on the stack */
    gte_ctc2(0, ((u32 *)SPAD(8))[0]);
    gte_ctc2(1, ((u32 *)SPAD(8))[1]);
    gte_ctc2(2, ((u32 *)SPAD(8))[2]);
    gte_ctc2(3, ((u32 *)SPAD(8))[3]);
    gte_ctc2(4, ((u32 *)SPAD(8))[4]);
    gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
    gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
    gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
    gte_lwc2(0, rec, 0);
    gte_lwc2(1, rec, 4);
    gte_ld_wait();
    gte_rtps();
    depth = (s32)gte_mfc2(19) >> 2;
    if ((s32) * (u16 *)SPAD(6) < depth || depth < 0x30) {
        return;
    }
    p = PS1_P(u32, *(u32 *)SPAD(0x70));
    *(u32 *)SPAD(0x70) += 0x28;
    if (d >= 0x241) {
        return;
    }
    if (d < 0x40) {
        p[1] = 0x2E808080;
    } else {
        s32 f = (0x240 - d) >> 2;

        p[1] = 0x2E000000 | (f << 16) | (f << 8) | f;
    }
    shift = *(u8 *)SPAD(0x74);
    sa = c - b;
    sb = c + b;
    x = (s16)rec->f0 << shift;
    y = (s16)rec->f2 << shift;
    z = (s16)rec->f4 << shift;
    vh[0] = ((rsin(sa) * a) >> (12 - shift)) + x;
    vh[1] = y;
    vh[2] = ((rcos(sa) * a) >> (12 - shift)) + z;
    vh[4] = ((rsin(sb) * a) >> (12 - shift)) + x;
    vh[5] = y;
    vh[6] = ((rcos(sb) * a) >> (12 - shift)) + z;
    vh[8] = x * 2 - vh[4];
    vh[9] = y * 2 - vh[5];
    vh[12] = x * 2 - vh[0];
    vh[13] = y * 2 - vh[1];
    vh[14] = z * 2 - vh[2];
    vh[10] = z * 2 - vh[6];
    gte_ctc2(5, tr[0]);
    gte_ctc2(6, tr[1]);
    gte_ctc2(7, tr[2]);
    gte_lwc2(0, vh, 0);
    gte_lwc2(1, vh, 4);
    gte_lwc2(2, vh, 8);
    gte_lwc2(3, vh, 12);
    gte_lwc2(4, vh, 16);
    gte_lwc2(5, vh, 20);
    gte_ld_wait();
    gte_rtpt();
    pb = (u8 *)p;
    *(u16 *)(pb + 0xE) = 0x3EF4;
    *(u16 *)(pb + 0x16) = 0x45;
    if (rec->f6 != 0) {
        pb[0xD] = 0xE0;
        pb[0x15] = 0xE0;
        pb[0xC] = 0xC0;
        pb[0x14] = 0xDF;
        pb[0x1C] = 0xC0;
        pb[0x1D] = 0xFF;
        pb[0x24] = 0xDF;
        pb[0x25] = 0xFF;
    } else {
        pb[0xC] = 0xE0;
        pb[0xD] = 0xE0;
        pb[0x14] = 0xFF;
        pb[0x15] = 0xE0;
        pb[0x1C] = 0xE0;
        pb[0x1D] = 0xFF;
        pb[0x24] = 0xFF;
        pb[0x25] = 0xFF;
    }
    gte_swc2(12, p, 8);
    gte_swc2(13, p, 0x10);
    gte_swc2(14, p, 0x18);
    gte_lwc2(0, vh, 24);
    gte_lwc2(1, vh, 28);
    gte_ld_wait();
    gte_rtps();
    gte_swc2(14, p, 0x20);
    gte_ld_wait();
    gte_avsz4();
    depth = gte_mfc2(7);
    slot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + (depth >> 1);
    addPrimLen(slot, p, 9);
}
#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002CBDC);
#endif

extern s32 D_800987D8[], D_800988FC[]; /* [] for the NON_MATCHING link (outside the gp window) */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matches byte for byte with the []-declared externs; kept FUNCTIONAL (unsized externs for scalars). */
void func_8002CFA4(void) {
    func_800177CC(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), MEMMAP_PTR(STAGE_CLEAR_LOW_LAST));
    D_800987D8[0] = 0;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x75)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x04)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0xE00;
    D_800988FC[0] = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0xE00;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002CFA4);
#endif

void func_8002D0D0(u8 *block, u32 offset);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/func_8002D004.c (pc_functest: the offset of every x below 700 and of edge and random 32-bit values, both blocks, the unused first argument varied).
 * Matching stopped at 30 differing lines: the original keeps the quotient remainder and the multiply-high word in a2/a3 as extra call
 * arguments (the callee overwrites both), which C cannot reproduce. */
/* Offsets the two shift blocks by arg1 and arg2: each value x is split into x / 6 (rows of 0x33 << 8) and x % 6 (columns of 0x2A). arg0 is unused. */
void func_8002D004(s32 arg0, u32 arg1, u32 arg2) {
    func_8002D0D0(MEMMAP_PTR(SHIFT_BLOCK_A), (arg1 / 6) * 0x3300 | (arg1 % 6) * 0x2A);
    func_8002D0D0(MEMMAP_PTR(SHIFT_BLOCK_B), (arg2 / 6) * 0x3300 | (arg2 % 6) * 0x2A);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D004);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/func_8002D0D0.c (pc_functest: both loops' word positions and strides, the header counts, the offset sum; the block's pointer B is read after the first loop, as in the asm, so a block lying inside array A (loop A's store on that word) is followed, and the arrays are translated only when their count is not 0; docs/pc-port.md, "FUNCTIONAL equivalence tests").
 * Matching stopped at 58-81 differing lines (the original is a frameless leaf with one temporary per value; 304-316 vs 348 bytes). */
/* Adds `offset` to the position words of two arrays of records, copying them from the pristine copies stored behind each array. The block is
 * { header word, pointer A, pointer B }: the header's low byte n1 counts the 0x44-byte records at A (each two groups of three words at +0xC,
 * +0x14, +0x1C, 0x20 bytes apart), the next byte n2 the 0x54-byte records at B (two groups of four words, +0x24 too, 0x28 bytes apart); the originals lie
 * n1 * 0x44 + n2 * 0x54 bytes after the array they belong to. */
void func_8002D0D0(u8 *block, u32 offset) {
    u32 hdr = ((u32 *)block)[0]; /* PS1-layout */
    u32 aw = ((u32 *)block)[1];
    u32 n1 = hdr & 0xFF;
    u32 n2 = (hdr >> 8) & 0xFF;
    u32 bw;
    u32 *pa, *pb, *sa, *sb;
    u32 i, j;
    s32 w, base;

    if (n1 != 0) {
        pa = PS1_P(u32, aw);
        sa = PS1_P(u32, aw + n1 * 0x44 + n2 * 0x54);
        base = 0;
        for (i = 0; i < n1; i++, base += 0x11) {
            w = base;
            for (j = 0; j < 2; j++, w += 8) {
                pa[w + 3] = sa[w + 3] + offset;
                pa[w + 5] = sa[w + 5] + offset;
                pa[w + 7] = sa[w + 7] + offset;
            }
        }
    }
    bw = ((u32 *)block)[2]; /* PS1-layout: read AFTER loop A, as the asm does (loop A's stores may land on this word) */
    if (n2 != 0) {
        pb = PS1_P(u32, bw);
        sb = PS1_P(u32, bw + n1 * 0x44 + n2 * 0x54);
        base = 0;
        for (i = 0; i < n2; i++, base += 0x15) {
            w = base;
            for (j = 0; j < 2; j++, w += 0xA) {
                pb[w + 3] = sb[w + 3] + offset;
                pb[w + 5] = sb[w + 5] + offset;
                pb[w + 7] = sb[w + 7] + offset;
                pb[w + 9] = sb[w + 9] + offset;
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D0D0);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_8002D22C.c
 * (pc_functest: synthetic tables, every index byte, the result against the asm's arithmetic).
 * Matching stopped at 2 differing lines: the original places the `& 0x3FC` of the third index after the row multiply (andi a0 after the
 * sll/addu of the row), gcc puts it right after the shift; a few reorderings and 8 minutes of the permuter did not move it. */
/* Finds a 12-byte entry of a model's packed table. arg0 is the model's address as a word (C1), arg1 packs four byte indices: the top byte picks
 * a word of the model at +0x70, which holds the address of a block of 0x14-byte rows; byte 1 picks the row and byte 2 a word in it (+0x18),
 * the address that word holds is the base of the entries, byte 0 picks the entry. Returns the entry's address. */
u8 *func_8002D22C(u32 arg0, u32 arg1) {
    u32 block = *PS1_P(u32, arg0 + (arg1 >> 24) * 4 + 0x70); /* PS1-layout: the word table at +0x70 */
    u32 entries = *PS1_P(u32, block + ((arg1 >> 8) & 0xFF) * 0x14 + ((arg1 >> 14) & 0x3FC) + 0x18); /* PS1-layout: row, then the word at +0x18 */
    return PS1_P(u8, entries + (arg1 & 0xFF) * 0xC);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D22C);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D27C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D2DC);

void func_8002D318(void) {
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/func_8002D320.c (pc_functest: record indices at their edges, counts, list layouts, the wrapping sum; all four list addresses are loaded before loop A, as in the asm, and a list is translated only when its count is not 0); the title-rung RAM compare (M7) is pending. Not
 * attempted for a match (stored addresses, translated at use). */
/* Blends two keyframes of a model's vertex animation. arg0 is the model's address as a word (the callers pass a record's word, C1): the
 * table whose address is stored at +0x70 of the model has 0x14-byte records; arg1 names two of them (low half: the target, high half: the
 * source). The target's count word (+0x14: byte 0 and byte 1 are the numbers of 12-byte entries of its two vertex lists, whose addresses
 * are at +0x18 and +0x1C) tells how many entries to rewrite: the first two words of each entry become the source's plus arg2. */
void func_8002D320(u32 arg0, u32 arg1, s32 arg2) {
    u8 *tab = PS1_P(u8, *(u32 *)(PS1_P(u8, arg0) + 0x70)); /* PS1-layout */
    u8 *dst = tab + (arg1 & 0xFFFF) * 0x14;
    u8 *src = tab + (arg1 >> 16) * 0x14;
    u32 counts = *(u32 *)(dst + 0x14);
    u32 na = (counts & 0xFF) * 3;
    u32 nb = ((counts >> 8) & 0xFF) * 3;
    u32 oaw = *(u32 *)(dst + 0x18); /* PS1-layout: all four list addresses are loaded before loop A, as in the asm (A's stores may land on them) */
    u32 iaw = *(u32 *)(src + 0x18);
    u32 obw = *(u32 *)(dst + 0x1C);
    u32 ibw = *(u32 *)(src + 0x1C);
    u32 i;
    s32 *out, *in;

    if (na != 0) {
        out = PS1_P(s32, oaw);
        in = PS1_P(s32, iaw);
        i = 0;
        do {
            i += 3;
            out[0] = in[0] + arg2;
            out[1] = in[1] + arg2;
            in += 3;
            out += 3;
        } while (i < na);
    }
    if (nb != 0) {
        out = PS1_P(s32, obw);
        in = PS1_P(s32, ibw);
        i = 0;
        do {
            i += 3;
            out[0] = in[0] + arg2;
            out[1] = in[1] + arg2;
            in += 3;
            out += 3;
        } while (i < nb);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D320);
#endif

/* Packs a mixed-radix split of arg0 by arg3 into a colour-like word: q = arg0 / arg3 scaled by arg2 goes to bytes 3 and 1, r = arg0 % arg3
 * scaled by arg1 to bytes 2 and 0. */
s32 func_8002D404(u32 arg0, s32 arg1, s32 arg2, u32 arg3) {
    u32 d = arg0 / arg3;
    s32 q = d * arg2;
    s32 r = (arg0 - d * arg3) * arg1;

    return (q << 24) | (r << 16) | (q << 8) | r;
}

extern u32 D_800BE6D8[]; /* the queued effect records (addresses; 256 entries) */

/* Takes the next 0x28-byte primitive (the cursor at scratchpad 0x70, a PS1 address) for an effect record, queues its address in D_800BE6D8 for func_8002D50C and returns
 * it; 0 when the queue (count D_800988FC) already holds 0x100. The queue is drawn and emptied by func_8002D50C. */
u32 *func_8002D464(void) {
    s32 n = D_800988FC[0];
    u32 *cursor;
    u32 prim;

    if ((u32)n < 0x100) {
        if (n >= 0) { /* codegen: always true here and both arms equal; the doubled read of the cursor is what makes the count's load and store use two lui (permuter 8 min) */
            cursor = MEMMAP_PTR(SCRATCHPAD(0x70));
            prim = *cursor;
        } else {
            cursor = MEMMAP_PTR(SCRATCHPAD(0x70));
            prim = *cursor;
        }
        D_800988FC[0] = n + 1;
        D_800BE6D8[n] = prim;
        *cursor = prim + 0x28;
        return PS1_P(u32, prim);
    }
    return PS1_P_LOW(u32, 0); /* the caller never tests it: on the PS1 it then writes low RAM */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D4B8);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern s32 D_800988FC[]; /* their count */
extern u8 D_800C0DC0[];

#define LOAD_GTE_CTRL(m) \
    gte_ctc2(0, (m)[0]); \
    gte_ctc2(1, (m)[1]); \
    gte_ctc2(2, (m)[2]); \
    gte_ctc2(3, (m)[3]); \
    gte_ctc2(4, (m)[4]); \
    gte_ctc2(5, (m)[5]); \
    gte_ctc2(6, (m)[6]); \
    gte_ctc2(7, (m)[7])

/* Draws the effect records queued in D_800BE6D8 (count in D_800988FC, reset to 0) as primitives built in place in the records themselves. The
 * identity matrix is stored at scratchpad 0x100 and the camera matrix and translation (scratchpad 0x08..0x24) loaded into the GTE. Per record:
 * type 1 (top three bits of byte 7): the position (words +8, +0x10) is rotated, dropped when its depth is beyond the limit (halfword at scratchpad 6,
 * times 4) or under 0xC0 or its projection is off the 0x400 x 0x400 window; otherwise the record becomes a POLY_FT4 whose corners come from
 * projecting the position -+ the radius (+0x18) with the identity matrix (so the radius is in screen units), linked at depth / 8 (tag length 9),
 * with the colour depth-cued through DPCS and the fog word at scratchpad 0xE0 or-ed into +0xC unless the flag word +0x20 has bit 3.
 * Any other type: the records' two vectors (+8/+0x10 and +0) are projected and the record becomes a line (tag length 4, linked at the mean depth / 16)
 * preceded by the two-word primitive at +0x14. */
void func_8002D50C(void) {
    u32 n = D_800988FC[0];
    u32 *id = MEMMAP_PTR(SCRATCHPAD(0x100));
    u32 *cam = MEMMAP_PTR(SCRATCHPAD(8));
    u16 *limit = MEMMAP_PTR(SCRATCHPAD(6));
    u32 *fog = MEMMAP_PTR(SCRATCHPAD(0xE0));
    u32 *ot = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C)));
    u32 i;

    id[0] = 0x1000;
    id[1] = 0;
    id[2] = 0x1000;
    id[3] = 0;
    id[4] = 0x1000;
    id[5] = 0;
    id[6] = 0;
    id[7] = 0;
    D_800988FC[0] = 0;
    LOAD_GTE_CTRL(cam);
    for (i = 0; i < n; i++) {
        u8 *rec = PS1_P(u8, D_800BE6D8[i]);
        u32 vw[6];
        s16 *vh = (s16 *)vw;
        s32 mac[3];
        u32 s0, s1;

        vw[2] = vw[3] = vw[4] = vw[5] = 0; /* the original leaves the unused halves as they were on the stack */
        if ((rec[7] >> 5) == 1) {
            s32 r, a0, a1, a3;
            u32 *slot;

            vw[0] = *(u32 *)(rec + 8); /* PS1-layout */
            vw[1] = *(u32 *)(rec + 0x10);
            gte_lwc2(0, vw, 0);
            gte_lwc2(1, vw, 4);
            gte_ld_wait();
            gte_mvmva(1, 0, 0, 0, 0);
            gte_swc2(25, mac, 0);
            gte_swc2(26, mac, 4);
            gte_swc2(27, mac, 8);
            if ((s32)(*limit << 2) < mac[2] || mac[2] < 0xC0) {
                continue;
            }
            gte_rtps();
            gte_swc2(14, &s0, 0);
            if ((u16)((s0 & 0xFFFF) + 0x160) > 0x400 || (u16)((s0 >> 16) + 0x88) > 0x400) {
                continue;
            }
            LOAD_GTE_CTRL(id);
            r = *(s32 *)(rec + 0x18);
            a0 = mac[0];
            a1 = mac[1];
            a3 = mac[2];
            vh[0] = a0 - r;
            vh[1] = a1 - r;
            vh[4] = a0 + r;
            vh[5] = a1 + r;
            vh[8] = a0;
            vh[9] = a1;
            vh[10] = a3;
            vh[6] = a3;
            vh[2] = a3;
            gte_lwc2(0, vw, 0);
            gte_lwc2(1, vw, 4);
            gte_lwc2(2, vw, 8);
            gte_lwc2(3, vw, 12);
            gte_lwc2(4, vw, 16);
            gte_lwc2(5, vw, 20);
            gte_ld_wait();
            gte_rtpt();
            slot = &ot[a3 >> 3];
            if ((*(u32 *)(rec + 0x20) & 8) != 0) {
                addPrimLen(slot, rec, 9);
            } else {
                u32 rgb;

                *fog = (u32)D_800C0DC0[(a3 / 0x200) & 0x1F] << 16;
                gte_lwc2(6, rec, 4);
                gte_ld_wait();
                gte_dpcs();
                addPrimLen(slot, rec, 9);
                gte_swc2(22, &rgb, 0);
                *(u32 *)(rec + 4) = rgb;
                *(u32 *)(rec + 0xC) |= *fog;
            }
            gte_swc2(12, rec, 8);
            gte_swc2(12, &s0, 0);
            gte_swc2(13, rec, 0x20);
            gte_swc2(13, &s1, 0);
            *(u32 *)(rec + 0x10) = ((s32)(s16)(s0 >> 16) << 16) | (u16)s1;
            *(u32 *)(rec + 0x18) = ((s32)(s16)(s1 >> 16) << 16) | (u16)s0;
            LOAD_GTE_CTRL(cam);
        } else {
            u32 *slot;

            vw[0] = *(u32 *)(rec + 8);
            vw[1] = *(u32 *)(rec + 0x10);
            vw[2] = *(u32 *)rec;
            vh[6] = (u16)vh[3];
            gte_lwc2(0, vw, 0);
            gte_lwc2(1, vw, 4);
            gte_lwc2(2, vw, 8);
            gte_lwc2(3, vw, 12);
            gte_lwc2(4, vw, 16);
            gte_lwc2(5, vw, 20);
            gte_ld_wait();
            gte_rtpt();
            setlen(rec + 0x14, 2);
            catPrim(rec + 0x14, rec);
            *(u32 *)(rec + 0x1C) = 0;
            gte_swc2(17, mac, 0);
            gte_swc2(18, mac, 4);
            gte_swc2(19, mac, 8);
            if ((s32)(*limit << 2) < mac[0] || mac[0] < 0xC0) {
                continue;
            }
            slot = &ot[(mac[0] + mac[1]) >> 4];
            addPrimsLen(slot, rec + 0x14, rec, 4);
            gte_swc2(12, rec, 8);
            gte_swc2(13, rec, 0x10);
        }
    }
}
#undef LOAD_GTE_CTRL
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D50C);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D9A0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002DC84);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002DD1C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002DD68);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002DDA0);

void func_8002DE04(s32 (*arg0)[2], s32 arg1, s32 *arg2) {
    arg0[arg1][0] = arg2[0];
    arg0[arg1][1] = arg2[1];
}

void func_8002DE20(s32 (*arg0)[4], s32 arg1, s32 *arg2) {
    arg0[arg1][0] = *arg2;
}

void func_8002DE34(s32 (*arg0)[4], s32 arg1, s32 *arg2) {
    arg0[arg1][1] = arg2[0];
    arg0[arg1][2] = arg2[1];
    arg0[arg1][3] = arg2[2];
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002DE5C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002DEEC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002E3D0);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_8002E7A8.c (pc_functest); the boot-rung RAM compare (M7) is pending. Not
 * attempted for a match (decomp7 time box). Empties the actor pools (the player pool only when arg0 is nonzero) and numbers their slots:
 * each slot's byte at +1 holds the pool's kind in the high bits and its index in the low ones. Their allocation counters and pending bits
 * are cleared too. */
extern u8 D_800BFB20[], D_8009F108[], D_800C3580[], D_8009CF88[], D_800A3B40[], D_800A2D08[], D_800BF118[], D_800BBA90[];
extern u32 D_80098A60, D_8009880C, D_80098B64, D_80098808, D_800988CC, D_80098818, D_80098A4C;
extern u32 D_800989F0, D_800987E8, D_80098B20, D_800987CC, D_8009883C, D_800987EC, D_800989CC;
extern s32 D_800988C8[], D_80098838[];

/* PS1-layout: the pools are records of `stride` bytes (the callers' sizes), byte +1 of each is the kind/index byte; the
 * pool objects are the PS1 RAM arrays above, so the byte arithmetic stays within one pool. */
static void Pool_reset(u8 *base, u32 size, u32 count, u32 stride, u32 kind) {
    u32 i;

    func_800177CC(base, base + size - 4);
    for (i = 0; i < count; i++) {
        base[1 + i * stride] = kind | i;
    }
}

void func_8002E7A8(s32 arg0) {
    if (arg0 != 0) {
        Pool_reset(D_800B51B0, 0xBE8, 2, 0x5F4, 0x00);
    }
    D_800989F0 = 0;
    D_80098A60 = 0;
    Pool_reset(D_800BFB20, 0x10C0, 0x10, 0x10C, 0x10);
    D_800987E8 = 0;
    D_8009880C = 0;
    Pool_reset(D_8009F108, 0x3C00, 0x10, 0x3C0, 0x20);
    D_80098B20 = 0;
    D_80098B64 = 0;
    Pool_reset(D_800C3580, 0x1690, 4, 0x5A4, 0x40);
    D_800987CC = 0;
    D_80098808 = 0;
    Pool_reset(D_8009CF88, 0x2180, 0x20, 0x10C, 0x60);
    D_80098838[0] = 0;
    D_8009883C = 0;
    D_800988C8[0] = 0;
    D_800988CC = 0;
    Pool_reset(D_800A3B40, 0x1200, 0x40, 0x48, 0x80);
    D_800987EC = 0;
    D_80098818 = 0;
    Pool_reset(D_800A2D08, 0x240, 0x10, 0x24, 0xC0);
    D_800989CC = 0;
    D_80098A4C = 0;
    Pool_reset(D_800BF118, 0xA00, 0x20, 0x50, 0xE0);
    func_800177CC(D_800BBA90, D_800BBA90 + 0x264);
    func_800177CC(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), MEMMAP_PTR(STAGE_CLEAR_LOW_LAST));
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002E7A8);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u8 D_800B57A4[]; /* Player_work: the two players' records (PS1-layout) */
extern u32 D_8009888C[]; /* bit 31 - n: the player n has been placed */
extern u8 D_800C1B88[]; /* a byte, and the word it starts (PS1-layout) */
extern s8 Game_stage[]; /* read here as a halfword */
u8 *func_80031418(void);
u8 *func_80031498(void);
u8 *func_80031518(void);
u8 *func_80031618(void);
u8 *func_800316BC(void);
u8 *func_80031734(void);

/* One 0x14-byte entry of a stage's spawn list: the first byte (-1 ends the list), the kind (0x00 a player, 0x20..0xE0 an object pool), a
 * halfword whose low byte is the entry's selector and high byte the player index, a halfword, a byte, a word and a position (x, y, z, pad). */
typedef struct {
    s8 flag;
    u8 type;
    u16 h2;
    u16 h4;
    u8 pad6;
    u8 b7;
    u32 w8;
    SVECTOR v;
} SpawnRec;
PS1_LAYOUT(SpawnRec, 0x14);

/* The common head of every spawned record: the flag byte, the two halfwords and the word. */
static void Spawn_head(u8 *s, SpawnRec *r) {
    s[0] = r->flag;
    *(u16 *)(s + 2) = r->h2; /* PS1-layout */
    *(u16 *)(s + 4) = r->h4;
    *(u32 *)(s + 0xC) = r->w8;
}

/* The fill of a pool-0x20/0x40/0x60 record and of a player's record: the position as 16.16 words (twice) and as the 8-byte vector
 * (twice, the second copy made from the first), the four counters cleared and the byte +7 scaled by 16 into both halves of the pair. */
static void Spawn_pose(u8 *s, SpawnRec *r) {
    *(s32 *)(s + 0x34) = r->v.vx << 16; /* PS1-layout */
    *(s32 *)(s + 0x1C) = r->v.vx << 16;
    *(s32 *)(s + 0x38) = r->v.vy << 16;
    *(s32 *)(s + 0x20) = r->v.vy << 16;
    *(s32 *)(s + 0x3C) = r->v.vz << 16;
    *(s32 *)(s + 0x24) = r->v.vz << 16;
    *(SVECTOR *)(s + 0x2C) = r->v;
    *(SVECTOR *)(s + 0x14) = *(SVECTOR *)(s + 0x2C);
    *(s16 *)(s + 0x5C) = 0;
    *(s16 *)(s + 0x54) = 0;
    *(s16 *)(s + 0x60) = 0;
    *(s16 *)(s + 0x58) = 0;
    *(s16 *)(s + 0x5E) = r->b7 << 4;
    *(s16 *)(s + 0x56) = r->b7 << 4;
}

/* Walks the spawn list `list` (entries until a flag byte of -1) and creates each entry's record: kind 0x00 (only when `place` is set) fills the
 * player's record (D_800B51B0, or D_800B57A4 for player index 1), clears its word +8 and sets the player's bit in D_8009888C; kinds 0x20, 0x40
 * and 0x60 take a record from their pool (kind 0x60 with selector 0x11 only while the word at D_800C1B88 names the current stage) and fill it
 * like a player's; kinds 0x80 and 0xE0 fill the position into +0x38 and the three halfwords +0x1C..+0x20; kind 0xC0 only the vector at +0x14;
 * any other kind is skipped. A full pool skips the entry. */
void func_8002EA50(u8 *list, s32 place) {
    SpawnRec *r = (SpawnRec *)list;
    u8 *s;
    u8 *pl;
    s32 kind;

    while (r->flag != -1) {
        s = 0;
        kind = 0;
        switch (r->type) {
        case 0x00:
            if (place != 0) {
                D_8009888C[0] |= (1u << 31) >> (r->h2 >> 8);
                pl = (r->h2 >> 8) == 0 ? D_800B51B0 : D_800B57A4;
                pl[0] = r->flag;
                *(u16 *)(pl + 2) = r->h2; /* PS1-layout */
                *(u16 *)(pl + 4) = r->h4;
                *(u32 *)(pl + 8) = 0;
                *(u32 *)(pl + 0xC) = r->w8;
                Spawn_pose(pl, r);
            }
            break;
        case 0x20:
            s = func_80031418();
            kind = 1;
            break;
        case 0x40:
            s = func_80031498();
            kind = 1;
            break;
        case 0x60:
            if ((r->h2 & 0xFF) == 0x11 && (D_800C1B88[0] == 0 || ((s32)(*(u32 *)D_800C1B88 << 8) >> 16) != *(s16 *)Game_stage)) {
                break;
            }
            s = func_80031518();
            kind = 1;
            break;
        case 0x80:
            s = func_80031618();
            kind = 2;
            break;
        case 0xC0:
            s = func_800316BC();
            kind = 3;
            break;
        case 0xE0:
            s = func_80031734();
            kind = 2;
            break;
        }
        if (s != 0) {
            Spawn_head(s, r);
            if (kind == 1) {
                Spawn_pose(s, r);
            } else if (kind == 2) {
                *(SVECTOR *)(s + 0x38) = r->v; /* PS1-layout */
                *(s16 *)(s + 0x1C) = r->v.vx;
                *(s16 *)(s + 0x1E) = r->v.vy;
                *(s16 *)(s + 0x20) = r->v.vz;
            } else {
                *(SVECTOR *)(s + 0x14) = r->v;
            }
        }
        r++;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002EA50);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/func_8002EE90.c (pc_functest: every pool block, the kill and the hand-over, the holders' reference clear, six windows of literal images, 41 mutations of this C caught); the title-rung RAM compare (M7) is pending. */
void func_8002F3A8(u8 *rec, s32 flags);
void func_80052528(s32 arg0); /* the address of the freed record, as its PS1 address (the callee compares it with the words stored in the records) */
void func_8003187C(u8 *rec);
void func_800318D8(u8 *rec);
void func_80031988(u8 *rec);
void func_800319F4(u8 *rec);
void func_80031A4C(u8 *rec);

/* One pool of `count` records of `stride` bytes at base (PS1-layout, each pool is its own RAM array): a record is live when bit 31 - n of the
 * pool's bit word is set; KILL runs on a live record when arg1 has bit 7, else func_8002F3A8 does (arg1 = the hold/release flags). */
#define POOL_STEP(base, count, stride, bits, KILL)                  \
    do {                                                            \
        u8 *rec = (base);                                           \
        u32 b = (bits);                                             \
        s32 i;                                                      \
        for (i = 0; i < (count); i++, rec += (stride)) {            \
            if ((s32)(b << i) < 0) {                           \
                if (arg1 & 0x80) {                                  \
                    KILL                                            \
                } else {                                            \
                    func_8002F3A8(rec, arg1);                       \
                }                                                   \
            }                                                       \
        }                                                           \
    } while (0)

/* Applies arg1 to the actor pools picked by the mask arg0 (bit 0 players, 1 the 16 of D_8009F108, 2 the 4 of D_800C3580, 3 D_800BFB20, 4 D_8009CF88
 * (whose records are also live while their byte 0 has bit 0 or 1 set), 5 and 6 the two 32-record halves of D_800A3B40 whose byte +2 is >= 0x80
 * or below, 7 D_800A2D08, 8 D_800BF118, 9 the title records D_800BBA90). With arg1 bit 7 the live records are removed, else they are handed to
 * func_8002F3A8; the title records instead get their two flag bits cleared (bit 7) or toggled / set by arg1 bits 0, 2 and 1, 3. */
void func_8002EE90(s32 arg0, s32 arg1) {
    if (arg0 & 1) {
        POOL_STEP(D_800B51B0, 2, 0x5F4, D_8009888C[0], {
            D_8009888C[0] &= ~((1u << 31) >> i);
            rec[0] = 0;
        });
    }
    if (arg0 & 2) {
        POOL_STEP(D_8009F108, 0x10, 0x3C0, D_800987E8, {
            func_80052528(PS1_A(rec));
            func_80031824(rec);
        });
    }
    if (arg0 & 4) {
        POOL_STEP(D_800C3580, 4, 0x5A4, D_80098B20, {
            func_80052528(PS1_A(rec));
            func_8003187C(rec);
        });
    }
    if (arg0 & 8) {
        POOL_STEP(D_800BFB20, 0x10, 0x10C, D_800989F0, {
            func_80052528(PS1_A(rec));
            func_80031930(rec);
        });
    }
    if (arg0 & 0x10) {
        u8 *rec = D_8009CF88;
        u32 b = D_800987CC;
        s32 i;

        for (i = 0; i < 0x20; i++, rec += 0x10C) {
            if (((s32)(b << i) < 0) || (rec[0] & 3)) {
                if (arg1 & 0x80) {
                    func_80052528(PS1_A(rec));
                    func_800318D8(rec);
                } else {
                    func_8002F3A8(rec, arg1);
                }
            }
        }
    }
    if (arg0 & 0x20) {
        u8 *rec = D_800A3B40;
        s32 g, i;

        for (g = 0; g < 2; g++) {
            u32 b = D_80098838[g]; /* one occupancy word per bank of 32 records */

            for (i = 0; i < 0x20; i++, rec += 0x48) {
                if (((s32)(b << i) < 0) && rec[2] >= 0x80) {
                    if (arg1 & 0x80) {
                        func_80031988(rec);
                    } else {
                        func_8002F3A8(rec, arg1);
                    }
                }
            }
        }
    }
    if (arg0 & 0x40) {
        u8 *rec = D_800A3B40;
        s32 g, i;

        for (g = 0; g < 2; g++) {
            u32 b = D_80098838[g];

            for (i = 0; i < 0x20; i++, rec += 0x48) {
                if (((s32)(b << i) < 0) && rec[2] < 0x80) {
                    if (arg1 & 0x80) {
                        func_80031988(rec);
                    } else {
                        func_8002F3A8(rec, arg1);
                    }
                }
            }
        }
    }
    if (arg0 & 0x80) {
        POOL_STEP(D_800A2D08, 0x10, 0x24, D_800987EC, { func_800319F4(rec); });
    }
    if (arg0 & 0x100) {
        POOL_STEP(D_800BF118, 0x20, 0x50, D_800989CC, {
            func_80052528(PS1_A(rec));
            func_80031A4C(rec);
        });
    }
    if (arg0 & 0x200) {
        u8 *rec = D_800BBA90;
        s32 i;

        for (i = 0; i < 0xB; i++, rec += 0x38) {
            if (rec[0] & 3) {
                if (arg1 & 0x80) {
                    rec[0] = 0;
                } else {
                    if (arg1 & 1) {
                        rec[0] ^= 1;
                    }
                    if (arg1 & 4) {
                        rec[0] ^= 2;
                    }
                    if (arg1 & 2) {
                        rec[0] |= 1;
                    }
                    if (arg1 & 8) {
                        rec[0] |= 2;
                    }
                }
            }
        }
    }
}
#undef POOL_STEP
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002EE90);
#endif

/* Applies the hold/release flags of func_8002EE90 to a live record's flag byte at +6: bit 0 of arg1 toggles its bit 0, bit 2 toggles its bit 1, then
 * bit 1 sets bit 0 and bit 3 sets bit 1 (in that order: a record can end with the bit a toggle just flipped set again). */
void func_8002F3A8(u8 *rec, s32 arg1) {
    if (arg1 & 1) {
        rec[6] ^= 1;
    }
    if (arg1 & 4) {
        rec[6] ^= 2;
    }
    if (arg1 & 2) {
        rec[6] |= 1;
    }
    if (arg1 & 8) {
        rec[6] |= 2;
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the boot-rung RAM compare (M7) is pending.
 * Not matched: the file declares the in-use words as scalars (gp-relative loads where the asm uses lui/lw), and the asm's loops over the 64
 * records keep the address of byte +6 in a register of their own (the built code is 24 bytes smaller). */
void func_8002F884(u8 *rec, s16 *v);
void func_8002F928(u8 *rec, s16 *v);
void func_8002F998(u8 *rec, s16 *v);
void func_8003187C(u8 *rec);
void func_800318D8(u8 *rec);
void func_80031988(u8 *rec);
void func_800319F4(u8 *rec);
void func_80031A4C(u8 *rec);
extern u8 D_8009F108[], D_800C3580[], D_800BFB20[], D_8009CF88[], D_800A3B40[], D_800A2D08[], D_800BF118[]; /* the pools, as bytes */
extern u32 D_800987E8, D_80098B20, D_800989F0, D_800987CC, D_800987EC, D_800989CC; /* each pool's in-use bits (bit 31 - n: slot n) */
extern s32 D_80098838[]; /* the 64-record pool's two in-use words */

/* Releases or services the in-use slots of the pools `id` selects: 0x2 D_8009F108, 0x4 D_800C3580, 0x8 D_800BFB20, 0x10 D_8009CF88, 0x20 the
 * 64 records of D_800A3B40 whose byte +2 is >= 0x80, 0x40 the same pool's records below 0x80, 0x80 D_800A2D08, 0x100 D_800BF118. A slot with
 * bit 5 of its byte +6 set gets the pool's handler with `v` (nothing when `v` is NULL), any other slot is passed to the pool's release
 * function. Each in-use word is read once, before its loop. */
void func_8002F420(s32 id, s16 *v) {
    s32 i;
    s32 j;
    u8 *rec;
    u32 bits;
    s32 *bank;

    if (id & 2) {
        rec = D_8009F108;
        bits = D_800987E8;
        for (i = 0; i < 0x10; i++, rec += 0x3C0) { /* PS1-layout */
            if ((s32)(bits << i) < 0) {
                if (rec[6] & 0x20) {
                    if (v != NULL) {
                        func_8002F884(rec, v);
                    }
                } else {
                    func_80031824(rec);
                }
            }
        }
    }
    if (id & 4) {
        rec = D_800C3580;
        bits = D_80098B20;
        for (i = 0; i < 4; i++, rec += 0x5A4) {
            if ((s32)(bits << i) < 0) {
                if (rec[6] & 0x20) {
                    if (v != NULL) {
                        func_8002F884(rec, v);
                    }
                } else {
                    func_8003187C(rec);
                }
            }
        }
    }
    if (id & 8) {
        rec = D_800BFB20;
        bits = D_800989F0;
        for (i = 0; i < 0x10; i++, rec += 0x10C) {
            if ((s32)(bits << i) < 0) {
                if (rec[6] & 0x20) {
                    if (v != NULL) {
                        func_8002F884(rec, v);
                    }
                } else {
                    func_80031930(rec);
                }
            }
        }
    }
    if (id & 0x10) {
        rec = D_8009CF88;
        bits = D_800987CC;
        for (i = 0; i < 0x20; i++, rec += 0x10C) {
            if ((s32)(bits << i) < 0) {
                if (rec[6] & 0x20) {
                    if (v != NULL) {
                        func_8002F884(rec, v);
                    }
                } else {
                    func_800318D8(rec);
                }
            }
        }
    }
    if (id & 0x20) {
        rec = D_800A3B40;
        bank = D_80098838;
        for (j = 0; j < 2; j++, bank++) {
            bits = *bank;
            for (i = 0; i < 0x20; i++, rec += 0x48) {
                if ((s32)(bits << i) < 0 && rec[2] >= 0x80) {
                    if (rec[6] & 0x20) {
                        if (v != NULL) {
                            func_8002F928(rec, v);
                        }
                    } else {
                        func_80031988(rec);
                    }
                }
            }
        }
    }
    if (id & 0x40) {
        rec = D_800A3B40;
        bank = D_80098838;
        for (j = 0; j < 2; j++, bank++) {
            bits = *bank;
            for (i = 0; i < 0x20; i++, rec += 0x48) {
                if ((s32)(bits << i) < 0 && rec[2] < 0x80) {
                    if (rec[6] & 0x20) {
                        if (v != NULL) {
                            func_8002F928(rec, v);
                        }
                    } else {
                        func_80031988(rec);
                    }
                }
            }
        }
    }
    if (id & 0x80) {
        rec = D_800A2D08;
        bits = D_800987EC;
        for (i = 0; i < 0x10; i++, rec += 0x24) {
            if ((s32)(bits << i) < 0) {
                if (rec[6] & 0x20) {
                    if (v != NULL) {
                        func_8002F998(rec, v);
                    }
                } else {
                    func_800319F4(rec);
                }
            }
        }
    }
    if (id & 0x100) {
        rec = D_800BF118;
        bits = D_800989CC;
        for (i = 0; i < 0x20; i++, rec += 0x50) {
            if ((s32)(bits << i) < 0) {
                if (rec[6] & 0x20) {
                    if (v != NULL) {
                        func_8002F928(rec, v);
                    }
                } else {
                    func_80031A4C(rec);
                }
            }
        }
    }
}

#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002F420);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002F884);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002F928);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002F998);

s32 func_8002FA38(u8 *rec, u32 table, u8 *key);

void func_8002F9C4(u8 *arg0, u8 *arg1) {
    func_8002FA38(arg0, ENTRY_TABLE_STAGE, arg1);
}

/* The entry lookup func_8002FA38 over the table at ENTRY_TABLE_ALT (the wrapper st05's func_8011ADB4 uses for a stage object whose byte +3 is 1). */
void func_8002F9EC(u8 *rec, u8 *key) {
    func_8002FA38(rec, ENTRY_TABLE_ALT, key);
}

/* The entry lookup func_8002FA38 over the table at ENTRY_TABLE_SUPPORT (the wrapper the SUPPORT screen's weapon list uses, one call for each of its forty records). */
void func_8002FA10(void *arg0, void *arg1) {
    func_8002FA38(arg0, ENTRY_TABLE_SUPPORT, arg1);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_8002FA38.c (pc_functest); the title-rung RAM compare (M7) is pending. */
void func_80017684(s32 *src, s32 *dst, s32 count);

typedef struct {
    u8 cls;
    u8 b1;
    u8 b2;
    u8 pad3;
    u32 p4; /* PS1 addresses */
    u32 p8;
    u32 pC;
} EntryRec;
PS1_LAYOUT(EntryRec, 16);

/* Looks the record rec up in the table at the PS1 address `table` (a count word, then 16-byte entries): the entry whose class byte is
 * the class func_8002FE74 gives for rec's byte +1 (0x60 becomes 0x10 when rec's byte +2 is 0x80 or more), whose byte +1 is rec's byte +2 and,
 * when key is not null, whose byte +2 is *key. A hit copies from the entry into rec: classes 0x20 and 0x40 copy 0x18 words from the entry's
 * +4 (+0x10) to rec +0xF8 and set rec +0x88 (the entry's +4), +0x90 (its +0xC), +0x9C (the word the entry's +8 points to) and +0xA0 (that
 * address + 4); 0x10 and 0x60 set +0x88; 0x80 and 0xE0 set +0x14; any other class only counts as found. Returns 1 for a hit; no hit
 * stores 0 to the trap address (the PS1 faults there) and returns 0. */
s32 func_8002FA38(u8 *rec, u32 table, u8 *key) {
    u32 *tbl = PS1_P(u32, table);
    s32 n = tbl[0];
    EntryRec *e = (EntryRec *)(tbl + 1);
    s32 cls = func_8002FE74(rec[1]);
    s32 i;

    if (cls == 0x60 && rec[2] >= 0x80) {
        cls = 0x10;
    }
    for (i = 0; i < n; i++, e++) {
        if (cls != e->cls || rec[2] != e->b1 || (key != 0 && *key != e->b2)) {
            continue;
        }
        switch (cls) {
        case 0x20:
        case 0x40:
            func_80017684(PS1_P(s32, e->p4 + 0x10), (s32 *)(rec + 0xF8), 0x18);
            *(u32 *)(rec + 0x9C) = *PS1_P(u32, e->p8); /* PS1-layout */
            *(u32 *)(rec + 0xA0) = e->p8 + 4;
            *(u32 *)(rec + 0x88) = e->p4;
            *(u32 *)(rec + 0x90) = e->pC;
            break;
        case 0x10:
        case 0x60:
            *(u32 *)(rec + 0x88) = e->p4;
            break;
        case 0x80:
        case 0xE0:
            *(u32 *)(rec + 0x14) = e->p4;
            break;
        }
        return 1;
    }
    *(s32 *)MEMMAP_PTR(ENTRY_NOT_FOUND_TRAP) = 0;
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002FA38);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by the native test src/pc/functest/func_8002FBF4.c (pc_functest). Not matched (docs/hard.md): the
 * file declares the in-use words as scalars (gp-relative loads where the asm uses lui/lw), and with the words as arrays the code is the original's except that in
 * the bank loop the record pointer and the slot counter swap their registers (9 differing lines, score 60). */
void func_80052528(s32 arg0);
void func_80031824(u8 *rec);
void func_8003187C(u8 *rec);
void func_80031930(u8 *rec);
void func_800318D8(u8 *rec);
void func_80031988(u8 *rec);
void func_80031A4C(u8 *rec);

/* Frees the live records of the actor pools whose pointer word (+0x88 in the four big pools, +0x14 in the two small ones) does not lie in the entry area
 * (above ENTRY_AREA_BELOW): the pools D_8009F108, D_800C3580, D_800BFB20, D_8009CF88 and D_800BF118 first call func_80052528 with the record's address, then
 * every one calls its pool's release function; the 64 records of D_800A3B40 (two banks of 32, the bank's in-use word D_80098838[bank]) are only released.
 * Each in-use word is read once, before its loop. */
void func_8002FBF4(void) {
    u8 *rec;
    u32 bits;
    s32 i;
    s32 j;

    rec = D_8009F108;
    bits = D_800987E8;
    for (i = 0; i < 0x10; i++, rec += 0x3C0) {
        j = ENTRY_AREA_BELOW;
        if ((s32)(bits << i) < 0 && *(u32 *)(rec + 0x88) <= j) { /* PS1-layout */
            func_80052528(PS1_A(rec));
            func_80031824(rec);
        }
    }
    rec = D_800C3580;
    bits = D_80098B20;
    for (i = 0; i < 4; i++, rec += 0x5A4) {
        if ((s32)(bits << i) < 0 && *(u32 *)(rec + 0x88) <= ENTRY_AREA_BELOW) { /* PS1-layout */
            func_80052528(PS1_A(rec));
            func_8003187C(rec);
        }
    }
    rec = D_800BFB20;
    bits = D_800989F0;
    for (i = 0; i < 0x10; i++, rec += 0x10C) {
        if ((s32)(bits << i) < 0 && *(u32 *)(rec + 0x88) <= ENTRY_AREA_BELOW) { /* PS1-layout */
            func_80052528(PS1_A(rec));
            func_80031930(rec);
        }
    }
    rec = D_8009CF88;
    bits = D_800987CC;
    for (i = 0; i < 0x20; i++, rec += 0x10C) {
        if ((s32)(bits << i) < 0 && *(u32 *)(rec + 0x88) <= ENTRY_AREA_BELOW) { /* PS1-layout */
            func_80052528(PS1_A(rec));
            func_800318D8(rec);
        }
    }
    rec = D_800A3B40;
    for (i = 0; i < 2; i++) {
        bits = D_80098838[i];
        for (j = 0; j < 0x20; j++, rec += 0x48) {
            if ((s32)(bits << j) < 0 && *(u32 *)(rec + 0x14) <= ENTRY_AREA_BELOW) { /* PS1-layout */
                func_80031988(rec);
            }
        }
    }
    rec = D_800BF118;
    bits = D_800989CC;
    for (i = 0; i < 0x20; i++, rec += 0x50) {
        if ((s32)(bits << i) < 0 && *(u32 *)(rec + 0x14) <= ENTRY_AREA_BELOW) { /* PS1-layout */
            func_80052528(PS1_A(rec));
            func_80031A4C(rec);
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002FBF4);
#endif

s32 func_8002FE74(u32 arg0) {
    s32 var_a0;

    if (arg0 < 0x20) {
        var_a0 = arg0 & 0x10;
    } else {
        var_a0 = arg0 & 0xE0;
        if (var_a0 == 0xA0) {
            var_a0 = 0x80;
        }
    }
    return var_a0;
}

s32 *func_80030058(s32 *out, s32 ang, s32 a2, s32 a3, s32 d);

/* Moves the actor record by a rotated offset: func_80030058 turns (x, y, z) by the angle at +0x56 into a 4-word vector (the fourth
 * word is a pad it still writes); the first three are added to the fixed-point position at +0x1C; func_80030150 then refreshes the
 * 16-bit position at +0x14 from it. */
void func_8002FEA4(u8 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 off[4]; /* a VECTOR: func_80030058 writes all four words */

    func_80030058(off, *(s16 *)(arg0 + 0x56), (s16)arg1, (s16)arg2, (s16)arg3); /* PS1-layout */
    *(s32 *)(arg0 + 0x1C) += off[0];
    *(s32 *)(arg0 + 0x20) += off[1];
    *(s32 *)(arg0 + 0x24) += off[2];
    func_80030150((s32 *)(arg0 + 0x1C), (s16 *)(arg0 + 0x14));
}

/* The player's step of a scripted move (the stage objects' cut-scene handlers call it with 0x50 or 0x200 and two zeros): like func_8002FEA4, but on the player's saved position. The offset (forward, up,
 * side) is turned by the heading in pl->rot.y by func_80030058 (arguments narrowed to halfwords), added to the saved fixed-point position (savedFix, +0x428) and that is rounded into the saved 16-bit
 * position (savedPos, +0x438) by func_80030150; the record's own position (+0x14) is not touched here. No result. What the saved position is for was not read (the name stays `func_`). */
void func_8002FF34(PL_WORK *pl, s32 forward, s32 up, s32 side) {
    s32 off[4]; /* a VECTOR: func_80030058 writes all four words */

    func_80030058(off, pl->rot.y, (s16)forward, (s16)up, (s16)side);
    pl->savedFix.x += off[0];
    pl->savedFix.y += off[1];
    pl->savedFix.z += off[2];
    func_80030150((s32 *)&pl->savedFix, (s16 *)&pl->savedPos); /* PS1-layout: word and halfword views over the whole saved records (the callee reads/writes three of each) */
}

/* Moves the fixed-point position (three words at fix) by the offset (a, b, c) turned by the angle ang (func_80030058) and refreshes the
 * 16-bit position at pos. */
void func_8002FFC4(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) {
    s32 off[4]; /* a VECTOR: func_80030058 writes all four words */

    func_80030058(off, ang, (s16)a, (s16)b, (s16)c);
    fix[0] += off[0];
    fix[1] += off[1];
    fix[2] += off[2];
    func_80030150(fix, pos);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matching stopped at 31 differing lines (s-register order of the arguments; the permuter reached 675 of 1277 in 5 min). */
/* Turns the offset (d, a3, -a2), each in 20.12 fixed point from a halfword, by the angle `ang` about Y into the four words at `out`
 * (func_8002FEA4's offset: the pad word is the fourth). The angle and offsets are narrowed to halfwords inside. A negative a2 flips a2 and d and adds half a turn (0x800) to the angle first. Returns out. */
s32 *func_80030058(s32 *out, s32 ang_in, s32 a2_in, s32 a3_in, s32 d) {
    s16 ang = ang_in; /* the offsets and the angle are halfwords: callers may pass wider values (st05:func_80119BE0 passes yaw + 0x80) */
    s16 a2 = a2_in;
    s16 a3 = a3_in;
    VECTOR v, r;
    MATRIX m;
    s32 *w = (s32 *)&m; /* PS1-layout: the identity, a word at a time */
    s32 z = a2;
    s32 x = d;

    if (a2 < 0) {
        z = -a2;
        x = -d;
        ang += 0x800;
    }
    w[0] = 0x1000;
    w[1] = 0;
    w[2] = 0x1000;
    w[3] = 0;
    w[4] = 0x1000;
    w[5] = 0;
    w[6] = 0;
    w[7] = 0;
    RotMatrixY(ang, &m);
    v.vx = (x << 16) >> 4;
    v.vy = (a3 << 16) >> 4;
    v.vz = -((z << 16) >> 4);
    ApplyMatrixLV(&m, &v, &r);
    *(VECTOR *)out = r;
    return out;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030058);
#endif

void func_80030150(s32 *arg0, s16 *arg1) {
    s32 v;

    v = arg0[0];
    arg1[0] = (v >> 16) + ((v >> 15) & 1);
    v = arg0[1];
    arg1[1] = (v >> 16) + ((v >> 15) & 1);
    v = arg0[2];
    arg1[2] = (v >> 16) + ((v >> 15) & 1);
}

/* Moves the point a by the rotation of (a - b): a = b + m * (a - b) (m's rotation part, the 32-bit vector form). */
void func_800301A8(MATRIX *m, VECTOR *a, VECTOR *b) {
    VECTOR d;
    VECTOR r;

    d.vx = a->vx - b->vx;
    d.vy = a->vy - b->vy;
    d.vz = a->vz - b->vz;
    ApplyMatrixLV(m, &d, &r);
    a->vx = b->vx + r.vx;
    a->vy = b->vy + r.vy;
    a->vz = b->vz + r.vz;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030254);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800302E4);

/* The distance in the horizontal plane (x and z, halfwords) between the points a and b: SquareRoot0 of the sum of the squares. */
s32 func_80030374(s16 *a, s16 *b) {
    VECTOR d;

    d.vx = b[0] - a[0];
    d.vz = b[2] - a[2];
    return SquareRoot0(d.vx * d.vx + d.vz * d.vz);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800303CC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030418);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030604);

void SetRotMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);
s32 RotTrans(SVECTOR *v0, VECTOR *v1, s32 *flag);

/* Where the player work pl lies seen from the actor record obj turned by arg4 (the angle is 0x800 - arg4): b := the offset rotated by that angle. The answer
 * has bits 0, 2, 4 for the signs of b's x, y, z and bits 1, 3, 5 when the magnitude of x, y, z scaled by 9 - a[axis] is below the next axis' (x: b.z, only
 * when b.z >= 0; y: |z|; z: |x|). */
s32 func_80030628(u8 *obj, u8 *pl, SVECTOR *a, VECTOR *b, s16 arg4) {
    MATRIX m;
    SVECTOR d;
    s32 flag;
    s32 r;
    s32 x;
    s32 dy;

    ((s32 *)&m)[1] = 0;
    ((s32 *)&m)[2] = 0x1000;
    ((s32 *)&m)[3] = 0;
    ((s32 *)&m)[4] = 0x1000;
    ((s32 *)&m)[5] = 0;
    ((s32 *)&m)[6] = 0;
    ((s32 *)&m)[7] = 0;
    d.vx = *(u16 *)(pl + 0x14) - *(u16 *)(obj + 0x14);
    dy = *(u16 *)(pl + 0x16) - *(u16 *)(obj + 0x16);
    ((s32 *)&m)[0] = 0x1000;
    d.vy = dy;
    d.vz = *(u16 *)(pl + 0x18) - *(u16 *)(obj + 0x18);
    RotMatrixY(0x800 - arg4, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTrans(&d, b, &flag);
    x = b->vx;
    r = (u32)x >> 31;
    if (b->vy < 0) {
        r |= 4;
    }
    if (b->vz < 0) {
        r |= 0x10;
    } else {
        s32 sh = 9 - a->vx;

        if (x >= 0 ? (x << sh) < b->vz : (-x << sh) < b->vz) {
            r |= 2;
        }
    }
    {
        s32 t, sh = 9 - a->vy;

        if (b->vy >= 0) {
            t = b->vy << sh;
        } else {
            t = -b->vy << sh;
        }
        if (b->vz >= 0 ? t < b->vz : t < -b->vz) {
            r |= 8;
        }
    }
    {
        s32 t, sh = 9 - a->vz;

        if (b->vz >= 0) {
            t = b->vz << sh;
        } else {
            t = -b->vz << sh;
        }
        if (b->vx >= 0 ? t < b->vx : t < -b->vx) {
            r |= 0x20;
        }
    }
    return r;
}

/* Where the point b lies seen from the point a turned by the angle (the twin of func_80030628 without the record layouts): b - a goes through the identity matrix
 * turned by RotMatrixY(0x800 - angle). Returns 0x10 when the turned z is negative, else 2 when |x| << (9 - c->vx) is below z, else 0. */
s32 func_8003081C(SVECTOR *a, SVECTOR *b, SVECTOR *c, s16 angle) {
    MATRIX m;
    SVECTOR d;
    VECTOR o;
    s32 flag;
    s32 r;
    s32 x;
    s32 sh;

    ((s32 *)&m)[1] = 0;
    ((s32 *)&m)[2] = 0x1000;
    ((s32 *)&m)[3] = 0;
    ((s32 *)&m)[4] = 0x1000;
    ((s32 *)&m)[5] = 0;
    ((s32 *)&m)[6] = 0;
    ((s32 *)&m)[7] = 0;
    d.vx = b->vx - a->vx;
    d.vy = b->vy - a->vy;
    d.vz = b->vz - a->vz;
    ((s32 *)&m)[0] = 0x1000;
    RotMatrixY(0x800 - angle, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTrans(&d, &o, &flag);
    r = 0;
    if (o.vz < 0) {
        r = 0x10;
    } else {
        sh = 9 - c->vx;
        x = o.vx;
        if (x >= 0 ? (x << sh) < o.vz : (-x << sh) < o.vz) {
            r |= 2;
        }
    }
    return r;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030934);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030968);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800309E0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030CB8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030CF0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030D30);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030EE8);

/* The bearing from the position `a` to `b`, each a VECTOR of 16.16 words (x +0, z +8), 0..0xFFF: func_80031198's twin on words (catan of dx / (dz >> 12), +0x800; the dz == 0 case
 * is 0xC00 for dx >= 0, else 0x400). */
s32 func_800310CC(VECTOR *a, VECTOR *b) {
    s32 dz = (b->vz - a->vz) >> 12;
    s32 dx = b->vx - a->vx;
    s32 result;

    if (dz > 0) {
        result = catan(dx / dz) + 0x800;
    } else if (dz < 0) {
        result = (0x1000 - catan(-dx / dz)) & 0xFFF;
    } else {
        result = (dx >= 0) ? 0xC00 : 0x400;
    }
    return result;
}

s32 func_80031198(SVECTOR *a, SVECTOR *b) {
    s32 dz = (b->vz - a->vz) << 4;
    s32 dx = (b->vx - a->vx) << 16;
    s32 result;

    if (dz > 0) {
        result = catan(dx / dz) + 0x800;
    } else if (dz < 0) {
        result = (0x1000 - catan(-dx / dz)) & 0xFFF;
    } else {
        result = (dx >= 0) ? 0xC00 : 0x400;
    }
    return result;
}

/* The bearing from the position `a` to `b` (an SVECTOR each: x +0, z +4), +0x800: ratan2(dx, dz) + 0x800 (0x1000 = a turn). */
s32 func_80031268(void *a, void *b) {
    SVECTOR *from = a;
    SVECTOR *to = b;

    return ratan2(to->vx - from->vx, to->vz - from->vz) + 0x800;
}

/* The elevation from `a` to `b`: (0x1000 - ratan2(horizontal distance, dy)) & 0xFFF, the distance SquareRoot0(dx * dx + dz * dz). */
s32 func_8003129C(void *a, void *b) {
    SVECTOR *from = a;
    SVECTOR *to = b;
    s32 dist = SquareRoot0((to->vx - from->vx) * (to->vx - from->vx) + (to->vz - from->vz) * (to->vz - from->vz));

    return (0x1000 - ratan2(dist, to->vy - from->vy)) & 0xFFF;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031324);
