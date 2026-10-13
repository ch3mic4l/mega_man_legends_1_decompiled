#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libc.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "playerpos.h"
#include "actorhit.h"
#include "psyq/libgte.h"

typedef void ObjFn(u8 *rec);

extern u32 D_8008A208[]; /* per record byte, PS1 code address of its handler */

void func_80043F34(u8 *rec) {
    PS1_FN(ObjFn, D_8008A208[rec[8]])(rec); /* PS1-layout: PS1-layout: byte 8 of the record */
}

typedef struct {
    u8 f00;
    u8 f01;
    u8 f02;
    u8 f03;
    u8 pad4[4];
    u8 f08;
    u8 f09;
    u8 f0A;
    u8 f0B;
    s8 f0C;
    s8 f0D;
    s8 f0E;
    s8 f0F;
    u8 pad10[0x8];
    s32 f18;
    s32 f1C;
    s32 f20;
    s32 f24;
    s32 f28;
    s32 f2C;
    s32 f30;
    s32 f34;
    StgPos f38;
    u32 f40;
    s16 f44;
    s16 f46;
} StgInitRec; /* PS1-layout: the stage effect record func_80043F70 sets up (offsets as the field names) */
STATIC_ASSERT(sizeof(StgInitRec) == 0x48, stginitrec_size);

extern u8 D_8008A138[]; /* two halfword tables (+0 and +2 of every four bytes), indexed by 16 * (f03 & 0xF) + 4 * f0D */
extern u8 D_8008A13A[];
extern u8 D_80097DE0[]; /* f02 per f0E */
void func_800398E0(s32 arg0);
void func_8002F9C4(u8 *rec, u8 *arg1);
u8 *func_80031618(void);

/* Sets up a stage effect record (a StgInitRec, 0x48 bytes), the init handler of the dispatcher func_80043F34: kind 0xFE becomes 0xC2 (f0C 0,
 * else 1), flag 0x82 (0x2 without f0E) in byte 0, two halfwords picked from the tables D_8008A138/D_8008A13A by (f03 & 0xF) and f0D go to f44 and
 * f46, f40 = 0x02808080, the scale words f18..f2C are reset. Then it picks a mode: 0 when f03 has bit 0x80, with bit 0x20 effect 0xA4 plus two
 * child records from func_80031618 (codes 5 and 6 at the position) and mode 2, else the low nibble itself when it is 4..6, otherwise 0 when the
 * ground height func_8004920C gives at the position minus the record's y is less than 0x1E, else 1. Finally f02 = D_80097DE0[f0E] for the call func_8002F9C4(rec, &mode), then f02 = 0x80,
 * f0B = 0, f08 up by 1, and effect 0xA1 when f0C is set. */
void func_80043F70(u8 *rec) {
    StgInitRec *r = (StgInitRec *)rec;
    u32 mode;
    u32 nibble;
    s32 nibble_copy; /* the masked flags kept in a second local (changes cc1's register numbering, as the original's code needs) */
    u8 flags;
    u16 table_b;
    u8 *child;

    if (r->f03 == 0xFE) {
        r->f0C = 0;
        r->f03 = 0xC2;
    } else {
        r->f0C = 1;
    }
    if (r->f0E != 0) {
        r->f00 |= 0x82;
    } else {
        r->f00 |= 2;
    }
    nibble = r->f03 & 0xF;
    mode = nibble;
    r->f44 = *(u16 *)(D_8008A138 + r->f0D * 4 + nibble * 16);
    table_b = *(u16 *)(D_8008A13A + r->f0D * 4 + nibble * 16);
    flags = r->f03;
    r->f40 = 0x02808080;
    r->f0A = 0;
    *(s16 *)((u8 *)r + 0x3E) = 0; /* PS1-layout */
    r->f18 = 0x1000;
    r->f1C = 0;
    r->f20 = 0x1000;
    r->f24 = 0;
    r->f28 = 0x1000;
    r->f2C = 0;
    r->f30 = 0;
    r->f34 = 0;
    *(s16 *)&r->f28 = 0;
    *(s16 *)&r->f20 = 0;
    *(s16 *)&r->f18 = 0;
    r->f46 = table_b;
    if (!(flags & 0x80)) {
        nibble = nibble_copy = flags & 0xF;
        if (flags & 0x20) {
            func_8001A050(0xA4, &r->f38);
            r->f0C = 0;
            mode = 2;
            func_800398E0(0x1E);
            child = func_80031618();
            if (child != NULL) {
                child[0] = 5;
                child[2] = 0x80;
                child[3] = 5;
                *(StgPos *)(child + 0x38) = r->f38; /* PS1-layout */
            }
            child = func_80031618();
            if (child != NULL) {
                child[0] = 0x45;
                child[2] = 0x80;
                child[3] = 6;
                *(StgPos *)(child + 0x38) = r->f38; /* PS1-layout */
            }
        } else {
            mode = nibble;
            if (nibble >= 7) {
                goto check_dist;
            }
            if (nibble < 4) {
check_dist:
                if (func_8004920C((s16 *)((u8 *)r + 0x38) /* PS1-layout */) - r->f38.y < 0x1E) {
clear_state:
                    mode = 0;
                } else {
                    mode = 1;
                }
            }
        }
    } else {
        goto clear_state;
    }
    r->f02 = D_80097DE0[r->f0E];
    func_8002F9C4((u8 *)r, (u8 *)&mode);
    r->f02 = 0x80;
    r->f0B = 0;
    r->f08++;
    if (r->f0C != 0) {
        func_8001A050(0xA1, &r->f38);
    }
}

extern u32 D_8008A214[]; /* per f09 of the record: PS1 code address of its handler */
extern u8 D_80097DDC[];  /* a byte per f0D */
extern u32 D_800B5338[]; /* a word of flags and a count (the top byte, the low 24 bits) */
extern s8 D_800B5224[];  /* a flag byte (outside the gp window) */
extern u8 D_800986C0[];  /* the area func_800341BC links the new near-object record to */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the pc_functest test of this function (src/pc/functest/func_800441CC.c); the title-rung RAM compare (M7)
 * is pending. Match attempt (about 2 hours, permuter 20 min): see docs/hard.md. */
/* The per-step handler of the stage effect record (the one func_80043F70 sets up): runs the record's own handler D_8008A214[+9], then, by the kind +0xE and
 * the flags +3 (read after the handler), starts a near-object effect at the record's position +0x38 with func_800341BC (the half of the halfword +0x3E as
 * its radius argument, the byte +1, the area D_800986C0, the colour word from the byte table D_80097DDC[+0xD]: the shape 0xA000 for flag 0x40, 0x4000 for kind
 * 1, 0xC000 otherwise, and for the kind-0 flags value 6 with +0xF zero the fixed word 0x31000000 instead of the table's), or, for the flags value 6 with +0xF
 * nonzero, only when the player (D_800B51C4..C8) is within half the halfword +0x3E of the position (the squared distance, unsigned) and D_800B5224 is zero: sets
 * bit 28 of D_800B5338 (the bits it had in the top byte stay), adds 0x20 (0x30 for +0xF == 2, 0x40 for 3) to its low 24 bits and ORs bit 24 in. */
void func_800441CC(u8 *rec) {
    StgInitRec *r = (StgInitRec *)rec;
    s32 v;
    s32 a3;
    s32 dx, dy, dz, lim;

    PS1_FN(ObjFn, D_8008A214[r->f09])(rec);
    v = D_80097DDC[r->f0D];
    switch (r->f0E) {
    case 0:
        if (r->f03 & 0x40) {
            a3 = 0xA000;
        } else if (r->f03 == 6) {
            if (r->f0F == 0) {
                func_800341BC((u8 *)&r->f38, r->f38.w / 2, 0, 0xC000, r->f01, D_800986C0, 0x31000000, 0, 0x80);
                return;
            }
            dx = D_800B51C4[0] - r->f38.x;
            dy = D_800B51C6[0] - r->f38.y;
            dz = D_800B51C8[0] - r->f38.z;
            lim = r->f38.w / 2;
            if ((u32)(lim * lim) >= (u32)(dx * dx + dy * dy + dz * dz) && D_800B5224[0] == 0) {
                D_800B5338[0] |= 0x10000000;
                switch (r->f0F) {
                case 2:
                    v = 0x30;
                    break;
                case 3:
                    v = 0x40;
                    break;
                default:
                    v = 0x20;
                    break;
                }
                D_800B5338[0] = (D_800B5338[0] & ~0x00FFFFFFu) | ((D_800B5338[0] & 0x00FFFFFFu) + v) | 0x01000000;
            }
            return;
        } else {
            a3 = 0xC000;
        }
        break;
    case 1:
        a3 = 0x4000;
        break;
    default:
        return;
    }
    func_800341BC((u8 *)&r->f38, r->f38.w / 2, 0, a3, r->f01, D_800986C0, v | 0x10000000, 0, 0x80);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800441CC);
#endif

extern s16 D_8008A1A8[]; /* 8-byte entries per f0D, the first of three tables 0x20 bytes apart: the limit of the default kind */
extern u16 D_8008A1AA[];  /* the value f44 restarts at (the default kind) */
extern s16 D_8008A1AC[];  /* the upper bound of f3E for the fade (the default kind) */
extern s16 D_8008A1C8[];  /* kind 1: the bound of f3E */
extern s16 D_8008A1E8[];  /* kind 2: the bound of f3E */
extern u8 D_8008A1EA[];   /* kind 2: the step added to f0A */

#ifdef NON_MATCHING
/* The end every kind shares but the reset: the scale matrix at +0x18 (diagonal f3E, no translation) turned about Y by 128 * the counter f0B. */
static void Stg_fx_matrix(StgInitRec *r) {
    u8 n = r->f0B;
    u16 w;

    r->f18 = 0x1000;
    r->f20 = 0x1000;
    r->f28 = 0x1000;
    w = (u16)r->f38.w;
    r->f1C = 0;
    r->f24 = 0;
    r->f2C = 0;
    r->f30 = 0;
    r->f34 = 0;
    r->f0B = n + 1;
    *(u16 *)&r->f28 = w;
    *(u16 *)&r->f20 = w;
    *(u16 *)&r->f18 = w;
    RotMatrixY((s32)((u8)(n + 1) << 7), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
}

/* The fade colour word from a level: the grey a2 in all three bytes under the code 2 (a negative level is 0 where the kind clamps it first). */
static void Stg_fx_color(StgInitRec *r, s32 a2) {
    r->f40 = (u32)a2 | ((u32)a2 << 8) | 0x02000000 | ((u32)a2 << 16);
}

/* The per-frame step of the stage fade-effect record (kind f03 & 0xF: 0 (3 and 8 up too), 1, 2, 4, 5 or 6): the counter f44 grows by f46, f3E by f44; each
 * kind then derives a grey level a2 from them (the level is the fade, f40 the colour word) or ends the effect (f3E zero, the stage byte f08 up one), and all
 * but the end turn the scale matrix (Stg_fx_matrix). A zero divisor of the default kind is the original's `break 7` trap; not run (-1 only traps with the dividend
 * 0x80000000, `break 6`, which the 16-bit operands shifted by 7 cannot reach). FUNCTIONAL: test src/pc/functest/func_8004441C.c. */
void func_8004441C(u8 *rec) {
    StgInitRec *r = (StgInitRec *)rec;
    s32 a2, lim, v;
    s32 i = r->f0D * 4; /* halfword index of the 8-byte table entry */

    switch (r->f03 & 0xF) {
    case 1:
        r->f44 = (u16)r->f44 + (u16)r->f46;
        r->f38.w = (u16)r->f38.w + (u16)r->f44;
        if (r->f38.w <= 0) {
            goto effect_end;
        }
        lim = D_8008A1C8[i];
        if (r->f44 > 0 || lim < r->f38.w) {
            a2 = 0x80;
        } else {
            a2 = 0x60 - (s32)((u32)(lim - r->f38.w) << 7) / lim;
        }
        if (a2 >= 0x100) {
            a2 = 0xFF;
        }
        if (a2 < 0) {
            a2 = 0;
        }
        Stg_fx_color(r, a2);
        break;
    case 2:
        r->f44 = (u16)r->f44 + (u16)r->f46;
        r->f38.w = (u16)r->f38.w + (u16)r->f44;
        if (r->f44 <= 0) {
            goto effect_end;
        }
        a2 = 0x80;
        if (D_8008A1E8[i] < r->f38.w) {
            r->f0A += D_8008A1EA[i * 2];
            a2 = r->f0A <= 0x80 ? 0x80 - r->f0A : 0;
        }
        Stg_fx_color(r, a2);
        break;
    case 4:
        r->f44 = (u16)r->f44 + (u16)r->f46;
        r->f38.w = (u16)r->f38.w + (u16)r->f44;
        a2 = 0x80;
        if (r->f44 <= 0) {
            v = -0x14;
            if (r->f38.w < 0x64) {
                r->f38.w = 0;
                r->f08++;
            }
            r->f46 = 0;
            r->f44 = v;
            a2 = r->f38.w <= 0x400 ? r->f38.w >> 3 : 0x80;
        }
        Stg_fx_color(r, a2);
        break;
    case 5:
        r->f44 = (u16)r->f44 + (u16)r->f46;
        r->f38.w = (u16)r->f38.w + (u16)r->f44;
        if (r->f44 < 0x82) {
            r->f0A++;
        }
        if (r->f0A >= 8) {
            r->f0A = 8;
            r->f08++;
        }
        v = 8 - r->f0A;
        r->f40 = ((u32)v << 4) | ((u32)v << 12) | 0x02000000 | ((u32)v << 20);
        break;
    case 6:
        r->f44 = (u16)r->f44 + (u16)r->f46;
        r->f38.w = (u16)r->f38.w + (u16)r->f44;
        a2 = 0x80;
        if (r->f38.w > 0x800) {
            r->f0A += 0xA;
            a2 = r->f0A <= 0x80 ? 0x80 - r->f0A : 0;
        }
        Stg_fx_color(r, a2);
        if (a2 == 0) {
            r->f38.w = 0;
            r->f08++;
        }
        break;
    default:
        r->f44 = (u16)r->f44 + (u16)r->f46;
        r->f38.w = (u16)r->f38.w + (u16)r->f44;
        a2 = 0x80;
        if (r->f44 <= 0) {
            lim = D_8008A1A8[i];
            if (r->f38.w < lim) {
                goto effect_end;
            }
            r->f46 = 0;
            r->f44 = D_8008A1AA[i];
            if (D_8008A1AC[i] < r->f38.w) {
                a2 = 0x80;
            } else {
                a2 = (s32)((u32)(r->f38.w - lim) << 7) / r->f38.w;
            }
        }
        if (a2 < 0) {
            a2 = 0;
        }
        Stg_fx_color(r, a2);
        break;
    }
    Stg_fx_matrix(r);
    return;
effect_end: /* the shared end of the kinds that finish: no colour, no matrix */
    r->f38.w = 0;
    r->f08++;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004441C);
#endif

void func_8004492C(void) {
}

void func_80044934(void) {
}

void func_80031988(u8 *rec);

/* Handler that frees its record (func_80031988 returns it to its 0x48-byte pool). */
void func_8004493C(u8 *rec) {
    func_80031988(rec);
}

extern u32 D_8008A220[]; /* per f08 of the record: PS1 code address of its handler */
extern u32 D_8008A250[]; /* the same for the second table */

void func_8004495C(u8 *rec) {
    PS1_FN(ObjFn, D_8008A220[rec[8]])(rec); /* PS1-layout: byte 8 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044998);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044A00);

/* Handler that ends its record: clears its first byte and frees it (func_80031988). */
void func_80044A80(u8 *rec) {
    *rec = 0;
    func_80031988(rec);
}

/* Does nothing (an empty handler slot). */
void func_80044AA0(u8 *rec) {
}

/* Does nothing (an empty handler slot). */
void func_80044AA8(u8 *rec) {
}

/* Calls the handler for the record's kind: byte 8 of the record indexes the table D_8008A250 of PS1 code addresses (one dispatcher per state of the object; compare func_80043F34). */
void func_80044AB0(u8 *rec) {
    PS1_FN(ObjFn, D_8008A250[rec[8]])(rec); /* PS1-layout: byte 8 of the record */
}

extern u8 D_8008A234[], D_8008A235[], D_8008A240[], D_8008A248[]; /* the first bytes of the effect defaults the asm reads by lui/lbu */

/* Initialises a stage effect record (180 bytes): the words +0x14 = 0x3D48002E and +0x18 = 0x2E808080, flag 0x22 in byte 0, the default bytes D_8008A234/35 to +0x22/+0x23, D_8008A248 to
 * the halfword +0x24, rand() & 0x3F to the halfword +0x26, D_8008A240 to +0xB, bytes +9 and +0xA cleared, byte +8 incremented; when the signed byte +0xC is set, the queue write 0x9B
 * on the position at +0x1C. */
void func_80044AEC(u8 *rec) {
    *(u32 *)(rec + 0x14) = 0x3D48002E;
    *(u32 *)(rec + 0x18) = 0x2E808080;
    rec[0] |= 0x22;
    rec[0x22] = D_8008A234[0];
    rec[0x23] = D_8008A235[0];
    *(u16 *)(rec + 0x24) = D_8008A248[0];
    *(u16 *)(rec + 0x26) = rand() & 0x3F;
    rec[0xB] = D_8008A240[0];
    rec[0xA] = 0;
    rec[9] = 0;
    rec[8]++;
    if (*(s8 *)(rec + 0xC) != 0) {
        func_8001A050(0x9B, (StgPos *)(rec + 0x1C)); /* PS1-layout */
    }
}

/* The per-frame step of the stage effect func_80044AEC starts (184 bytes): byte +9 counts up, byte +0xB counts down; at zero byte +0xA counts up and, below 6, the next entry of the
 * defaults is loaded (D_8008A240[n] to +0xB, the pair D_8008A234/35[2n] to +0x22/+0x23, D_8008A248[byte +9] to the halfword +0x24), else func_80031988 frees the record (the asm leaves a0 as it was: the record). */
void func_80044BA0(u8 *rec) {
    u32 n;
    SVECTOR pad; /* unused: the original's frame has these 8 bytes (0x20, not 0x18) */
    u32 a;
    u32 b;

    a = rec[9];
    b = rec[0xB];
    a++;
    b--;
    rec[0xB] = b;
    rec[9] = a;
    if ((u8)b == 0) {
        n = (u8)(rec[0xA] + 1);
        rec[0xA] = rec[0xA] + 1;
        if (n >= 6) {
            func_80031988(rec);
        } else {
            rec[0xB] = D_8008A240[n];
            rec[0x22] = D_8008A234[n * 2];
            rec[0x23] = D_8008A235[n * 2];
            *(u16 *)(rec + 0x24) = D_8008A248[rec[9]];
        }
    }
}

extern u32 D_8008A258[]; /* per f08 of the record: PS1 code address of its handler */

void func_80044C58(u8 *rec) {
    PS1_FN(StgFxFn, D_8008A258[rec[8]])((StgFx *)rec); /* PS1-layout: byte 8 of the record; the handlers take a StgFx */
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check, and by pc_functest (func_80044C94); the boot-rung RAM
 * compare (M7) is pending. Not matched: the asm tests f3 against 1, then below 2, 2 and 3 in that order (the other jump forms the compiler produces for
 * the same cases differ by 30+ lines after hand forms and about one minute of the permuter, stopped by hand, best score 1505).
 * Sets up an effect record (a StgFx; f14 gets the same word func_80117740 writes, f18 another): f06 |= 0x20, kind |= 2, f22 = 0x20, f23 = 0, and
 * by f3 (0, 1, 2, 3, other) the f24 halfword (0xD, 0x20, 0x40, 0x80, 0xD), f3 (0, 1, 2, 0, 0) and f0B from one of the three bytes D_80097DE4/E8/EC
 * (E8 for 1, EC for 2, E4 otherwise); then f0A = 0 and f08 steps. */
extern u8 D_80097DE4, D_80097DE8, D_80097DEC;

void func_80044C94(StgFx *fx) {
    u8 v;

    fx->f18 = 0x2E404040;
    fx->f22 = 0x20;
    fx->f14 = 0x3D48002E;
    fx->f23 = 0;
    fx->f06 |= 0x20;
    fx->kind |= 2;
    /* the data byte is read before the store of f3 (as the asm: the record can lie on D_80097DE4 / E8 / EC) */
    switch (fx->f3) {
    case 1:
        fx->f24 = 0x20;
        v = D_80097DE8;
        PS1_ORDER();
        fx->f3 = 1;
        fx->f0B = v;
        break;
    case 2:
        fx->f24 = 0x40;
        v = D_80097DEC;
        PS1_ORDER();
        fx->f3 = 2;
        fx->f0B = v;
        break;
    case 3:
        fx->f24 = 0x80;
        v = D_80097DE4;
        PS1_ORDER();
        fx->f3 = 0;
        fx->f0B = v;
        break;
    default:
        fx->f24 = 0xD;
        v = D_80097DE4;
        PS1_ORDER();
        fx->f3 = 0;
        fx->f0B = v;
        break;
    }
    fx->f0A = 0;
    fx->f08++;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044C94);
#endif

extern u8 D_80097DE5[]; /* f0B reload per f3, a byte every 4 */

void func_80044D5C(StgFx *fx) {
    switch (fx->f3) {
    case 0:
        fx->f1E--;
        fx->f24++;
        fx->f18 += 0xFFFBFBFC;
        break;
    case 1:
        fx->f24--;
        fx->f18 += 0xFFFBFBFC;
        break;
    case 2:
    default:
        fx->f1E -= 5;
        fx->f24 += 6;
        fx->f18 += 0x40404;
        break;
    }
    if (--fx->f0B == 0) {
        fx->f0B = D_80097DE5[fx->f3 * 4];
        fx->f08++;
        fx->f22 = 0x40;
    }
}

extern u8 D_80097DE6[]; /* f0B reload per f3, a byte every 4 */

void func_80044E50(StgFx *fx) {
    switch (fx->f3) {
    case 0:
        fx->f1E--;
        fx->f24++;
        fx->f18 += 0xFFFBFBFC;
        break;
    case 1:
        fx->f24--;
        fx->f18 += 0xFFFBFBFC;
        break;
    case 2:
    default:
        fx->f1E -= 5;
        fx->f24 -= 2;
        fx->f18 += 0xFFFBFBFC;
        break;
    }
    if (--fx->f0B == 0) {
        fx->f0B = D_80097DE6[fx->f3 * 4];
        fx->f08++;
        fx->f22 = 0x60;
    }
}

extern u8 D_80097DE7[]; /* f0B reload per f3, a byte every 4 */

void func_80044F44(StgFx *fx) {
    switch (fx->f3) {
    case 0:
        fx->f1E -= 2;
        fx->f24++;
        fx->f18 += 0xFFFBFBFC;
        break;
    case 1:
        fx->f24--;
        fx->f18 += 0xFFFBFBFC;
        break;
    case 2:
    default:
        fx->f1E -= 5;
        fx->f24 -= 2;
        fx->f18 += 0xFFFBFBFC;
        break;
    }
    if (--fx->f0B == 0) {
        fx->f0B = D_80097DE7[fx->f3 * 4];
        fx->f08++;
        fx->f22 = 0x80;
    }
}

/* Counts the byte at +0xB down; at 0 the record is ended (kind byte cleared) and freed with func_80031988. */
void func_80045038(StgFx *fx) {
    if (--fx->f0B == 0) {
        fx->kind = 0;
        func_80031988((u8 *)fx);
    }
}

extern u32 D_8008A288[]; /* per f08 of the record: PS1 code address of its handler */

void func_80045074(u8 *rec) {
    PS1_FN(ObjFn, D_8008A288[rec[8]])(rec); /* PS1-layout: byte 8 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800450B0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045170);

extern u32 D_8008A290[]; /* per f08 of the record: PS1 code address of its handler */

void func_80045238(u8 *rec) {
    PS1_FN(ObjFn, D_8008A290[rec[8]])(rec); /* PS1-layout: byte 8 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045274);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045338);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045400);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004548C);

/* Handler that frees its record (func_80031988). */
void func_8004557C(u8 *rec) {
    func_80031988(rec);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004559C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045608);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045650);

extern u32 D_8008A358[]; /* per record byte, PS1 code address of its handler */

void func_8004569C(u8 *rec) {
    PS1_FN(ObjFn, D_8008A358[rec[8]])(rec); /* PS1-layout: PS1-layout: byte 8 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800456D8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045750);

/* Counts the byte at +0xB of the record down by one; when it reaches zero the byte at +8 goes up by 2 (PS1-layout). */
void func_80045918(u8 *rec) {
    u8 count;

    count = rec[0xB] - 1;
    rec[0xB] = count;
    if (!(count & 0xFF)) {
        rec[8] = (u8)(rec[8] + 2);
    }
}

/* Counts the byte at +0xB down by one; when it reaches zero the byte at +8 (the state) goes up by 1. Same as func_80045918 with a step of 1 instead of 2. */
void func_8004594C(u8 *rec) {
    rec[0xB]--;
    if (rec[0xB] == 0) {
        rec[8]++;
    }
}

/* Handler that frees its record (func_80031988). */
void func_80045980(u8 *rec) {
    func_80031988(rec);
}

/* Sets the record's halfwords at +0x2E = -0x28 and +0x34 = 5 and moves to the next state (byte +8 up by 1). func_8004676C does the same. */
void func_800459A0(u8 *rec) {
    *(s16 *)(rec + 0x2E) = -0x28;
    *(s16 *)(rec + 0x34) = 5;
    rec[8]++;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800459C0);

/* Starts the effect 0xCF at the record's own position (+0x38, a StgPos) with func_8001A050, then frees the record (func_80031988). */
void func_80045A7C(u8 *rec) {
    func_8001A050(0xCF, (StgPos *)(rec + 0x38)); /* PS1-layout: the record's own f38 (StgPos) */
    func_80031988(rec);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045AB4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045BC8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045CE8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045FE4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046008);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004602C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800461A4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004622C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046438);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800465C8);

/* Handler that frees its record (func_80031988). */
void func_8004674C(u8 *rec) {
    func_80031988(rec);
}

/* Sets the record's halfwords at +0x2E = -0x28 and +0x34 = 5 and moves to the next state (byte +8 up by 1). func_800459A0 does the same. */
void func_8004676C(u8 *rec) {
    *(s16 *)(rec + 0x2E) = -0x28;
    *(s16 *)(rec + 0x34) = 5;
    rec[8]++;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004678C);

/* Starts the effect 0x9D (0x9E when the byte at +3 is not 0) at the record's own position (+0x38, a StgPos) with func_8001A050, then frees the record (func_80031988). */
void func_80046848(u8 *rec) {
    s16 id = 0x9D;

    if (rec[3] != 0) {
        id = 0x9E;
    }
    func_8001A050(id, (StgPos *)(rec + 0x38)); /* PS1-layout: the record's own f38 (StgPos) */
    func_80031988(rec);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046890);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800469A4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046A0C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046B34);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046F38);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80047148);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80047228);
