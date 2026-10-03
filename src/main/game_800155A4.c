#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"

/* The slot header the four object loops below share (flag bit 0 = live, mask bit 0 = enabled). */
typedef struct {
    s8 flag;
    u8 pad1;
    u8 kind;
    u8 pad3;
    u8 sub;
    u8 pad5;
    u8 mask;
} ObjHdr;
PS1_LAYOUT(ObjHdr, 7);
/* Handler types. Every dispatch table below holds PS1 code addresses: it is a u32[] (the PS1 layout, 4-byte entries) and
 * the selected entry is called through PS1_FN. Native dispatch (a function-address table behind pc_ps1_fn) is risk R4. */
typedef void ObjCall(ObjHdr *);
typedef s32 ObjCallR(ObjHdr *); /* handlers that return a value (the call is not merged with a void one) */
typedef void StateCall(s8 *);

/* Partial overlays of the actor record (PS1-layout: offsets in the comments, total size unknown) and of the spawn
 * record it is initialised from. */
typedef struct { s16 x, y, z, w; } Pos16;
typedef struct { s32 x, y, z, w; } Pos32;
typedef struct {
    u8 pad0[8];
    u8 kind;        /* 0x08 */
    u8 pad9[0xB];
    Pos16 pos;      /* 0x14 */
    Pos32 fix;      /* 0x1C */
    Pos16 pos2;     /* 0x2C: x, y, z */
    Pos32 fix2;     /* 0x34: x, y, z */
    u8 pad44[0x10];
    Pos16 rot;      /* 0x54 */
    u16 pad5C;
    s16 rot2y;      /* 0x5E */
    u8 pad60[0x14];
    u8 flagA;       /* 0x74 */
    u8 flagB;       /* 0x75 */
    u8 pad76[0x3B2];
    Pos32 savedFix; /* 0x428 */
    Pos16 savedPos; /* 0x438 */
    Pos16 savedRot; /* 0x440 */
} ActorRec;

typedef struct {
    u8 pad0[8];
    u16 x, y, z;    /* 0x08 */
    u8 padE[4];
    u16 rot;        /* 0x12 */
    u8 clear14;     /* 0x14 */
} SpawnRec;

extern ActorRec D_800B51B0;
extern SpawnRec D_800C3558;
void func_80015EE8(ActorRec *, SpawnRec *, s32);
void func_80016D64(void);
void func_80038648(void);
void func_8001F3C8(void);
extern s8 D_800C1B10;
extern u16 D_800C1B1A, D_800C0C26, D_80098910;
extern s16 D_80098A70, D_80098AA8;
void func_80053A30(void);
void func_80063BA8(void);
void func_80063EF0(void);
void func_800665E8(void);
void func_8001B33C(void);
void func_80017C30(s32);
void func_8001DCD0(s32);
void func_80013420(void);
void func_80012F78(void (*)(void));
void Cd_enqueue_2(s32, s32, s32);
extern u32 D_80082114[];
void func_80031AA4(void);
void func_80016BC0(void);
void func_80016BF4(void);
extern s16 D_80098A72;
extern u8 D_80098788;
extern u32 D_80098820, D_800989D0, D_800988F8, D_800988F0, D_80098924, D_800988E4;
extern u8 D_8009F108[], D_800C3580[], D_800BFB20[], D_800A2D08[], D_800BF118[], D_8009CF88[], D_800A3B40[];
extern u32 D_80089820[], D_80089858[];
extern u32 D_800C1B1C[];
extern s8 D_800C1B89, D_800C1B8A;
extern s16 D_800C3560, D_800C3562, D_800C3564, D_800C356A;
extern s8 D_800C356C, D_800C356D, D_800C356E, D_800C356F;
extern u8 D_800C3570;
void func_80012E98();
s32 func_800665FC(s32);
void func_80015DB4(void);
void func_8001B314(void);

void func_800155A4(void) {
    s8 *state = &D_800C1B10;

    *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
    *(s32 *)state = 0; /* the state byte is the low byte of a word */
    while (1) {
        PS1_FN(StateCall, D_80082114[*state])(state);
        func_80031AA4();
        func_80016BC0();
        func_80016BF4();
        func_80012E98(1);
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_80015634);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_80015734);

void func_80015840(u8 *arg0) {
    SpawnRec *spawn = &D_800C3558;

    switch ((s8)arg0[1]) {
    case 0:
        if (D_800C356D == 0) {
            arg0[0x51] = D_800C356F;
            arg0[0x52] = arg0[0x53];
            func_80015EE8(&D_800B51B0, spawn, 1);
        }
        func_80016D64();
        /* fallthrough */
    case 1:
        func_80038648();
        func_8001F3C8();
        spawn->clear14 = 0;
        arg0[0] = 3;
        arg0[1] = 0;
        break;
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_800158F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_80015DB4);

void func_80015EE8(ActorRec *a, SpawnRec *b, s32 arg2) {
    a->pos.x = a->pos2.x = b->x;
    a->pos.y = a->pos2.y = b->y;
    a->pos.z = a->pos2.z = b->z;
    a->fix.x = a->fix2.x = (s32)(s16)b->x * 65536;
    a->fix.y = a->fix2.y = (s32)(s16)b->y * 65536;
    a->fix.z = a->fix2.z = (s32)(s16)b->z * 65536;
    a->rot.y = a->rot2y = b->rot;
    if (arg2 != 0) {
        a->flagB = 0;
        a->flagA = 0;
    }
    if (a->kind == 3) {
        a->savedPos = a->pos;
        a->savedFix = a->fix;
        a->savedRot = a->rot;
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_80015FE8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_80016160);

void func_80016434(s32 arg0) {
    if (arg0 == 2) {
        D_800C356C = 3;
        D_800C356E = 0x18;
        D_800C3562 = -1;
        D_800C3570 = 0xFF;
        D_800C1B89 = 0x1B;
        D_800C356F = 0;
        D_800C3560 = 0;
        D_800C3564 = 0;
        D_800C356A = 0;
        D_800C356D = 0;
        D_800C1B8A = 1;
    }
}

void func_800164B4(u8 *arg0) {
    switch ((s8)arg0[1]) {
    case 0:
        arg0[1] += func_800665FC(1);
        break;
    case 1:
        arg0[0] = 3;
        arg0[1] = 2;
        break;
    }
    func_80015DB4();
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_80016528);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_8001663C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_80016798);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_800169AC);

void func_80016BC0(void) {
    u32 v = D_800C1B1C[0] + 1;

    D_800C1B1C[0] = v;
    if (v > 0xA4CB7F) {
        D_800C1B1C[0] = 0xA4CB7F;
    }
}

void func_80016BF4(void) {
    if (D_800C1B10 >= 3 && D_800C1B10 != 6 && D_80098910 == 0) {
        if ((D_800C0C26 & 9) == 9) {
            s16 held = D_800C1B1A;

            D_800C1B1A++;
            if (held >= 0x3D) {
                *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
                func_80053A30();
                func_80063BA8();
                func_80063EF0();
                func_800665E8();
                func_8001B314();
                func_8001B33C();
                Cd_enqueue_2(0, 1, 0);
                D_80098A70 = 0;
                func_80017C30(8);
                func_8001DCD0(0x1FE);
                D_80098AA8 = 1;
                func_80012F78(func_80013420);
            }
        } else {
            D_800C1B1A = 0;
        }
    }
}

void func_80016D0C(u8 *arg0) {
    if (D_80098A72 == 0) {
        arg0[1]++;
    }
}

void func_80016D38(u8 *arg0) {
    if (D_80098A72 == 0) {
        arg0[1]++;
    }
}

void func_80016D64(void) {
    while (D_80098788 != 0) {
        func_80012E98(1);
    }
    func_8001B314();
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_80016DAC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_80016E90);

void func_80016FD4(void) {
    /* PS1-layout: D_8009F108 is 16 slots of 0x3C0 bytes, an ObjHdr at +0; the cursor D_80098820 holds a slot's address */
    for (D_80098820 = PS1_A(D_8009F108); D_80098820 < PS1_A(D_8009F108) + 0x3C00; D_80098820 += 0x3C0) {
        ObjHdr *r = PS1_P(ObjHdr, D_80098820);

        if (r->flag & r->mask & 1) {
            PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[r->kind])[r->sub])(r);
        }
    }
}

void func_80017094(void) {
    /* PS1-layout: D_800C3580 is 4 slots of 0x5A4 bytes, an ObjHdr at +0; the cursor D_800989D0 holds a slot's address */
    for (D_800989D0 = PS1_A(D_800C3580); D_800989D0 < PS1_A(D_800C3580) + 0x1690; D_800989D0 += 0x5A4) {
        ObjHdr *r = PS1_P(ObjHdr, D_800989D0);

        if (r->flag & r->mask & 1) {
            PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[r->kind])[r->sub])(r);
        }
    }
}

void func_80017154(void) {
    /* PS1-layout: D_800BFB20 is 16 slots of 0x10C bytes, an ObjHdr at +0; the cursor D_800988F8 holds a slot's address */
    for (D_800988F8 = PS1_A(D_800BFB20); D_800988F8 < PS1_A(D_800BFB20) + 0x10C0; D_800988F8 += 0x10C) {
        ObjHdr *r = PS1_P(ObjHdr, D_800988F8);

        if (r->flag & r->mask & 1) {
            PS1_FN(ObjCall, D_80089820[r->kind])(r);
        }
    }
}

void func_80017210(void) {
    /* PS1-layout: D_8009CF88 is 32 slots of 0x10C bytes (up to D_8009F108), an ObjHdr at +0; the cursor D_800988F8
     * holds a slot's address */
    D_800988F8 = PS1_A(D_8009CF88);
    if (D_800988F8 < PS1_A(D_8009CF88) + 0x2180) {
        do {
            ObjHdr *r = PS1_P(ObjHdr, D_800988F8);

            if (r->flag & r->mask & 1) {
                u8 k = r->kind;

                if (k < 0x80) {
                    PS1_FN(ObjCallR, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[k])(r);
                } else {
                    PS1_FN(ObjCall, D_80089820[k])(r);
                }
            }
            D_800988F8 += 0x10C;
        } while (D_800988F8 < PS1_A(D_8009F108));
    }
}

void func_800172F4(void) {
    /* PS1-layout: D_800A3B40 is 64 slots of 0x48 bytes, an ObjHdr at +0; the cursor D_800988E4 holds a slot's address */
    for (D_800988E4 = PS1_A(D_800A3B40); D_800988E4 < PS1_A(D_800A3B40) + 0x1200; D_800988E4 += 0x48) {
        ObjHdr *r = PS1_P(ObjHdr, D_800988E4);

        if (r->flag & r->mask & 1) {
            if (r->kind < 0x80) {
                PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)))[r->kind])(r);
            }
        }
    }
}

void func_800173B4(void) {
    /* PS1-layout: D_800A3B40 is 64 slots of 0x48 bytes, an ObjHdr at +0; the cursor D_800988E4 holds a slot's address */
    for (D_800988E4 = PS1_A(D_800A3B40); D_800988E4 < PS1_A(D_800A3B40) + 0x1200; D_800988E4 += 0x48) {
        ObjHdr *r = PS1_P(ObjHdr, D_800988E4);

        if (r->flag & r->mask & 1) {
            if (r->kind >= 0x80) {
                PS1_FN(ObjCall, D_80089858[r->kind])(r);
            }
        }
    }
}

void func_80017478(void) {
    /* PS1-layout: D_800A2D08 is 16 slots of 0x24 bytes, an ObjHdr at +0; the cursor D_800988F0 holds a slot's address */
    for (D_800988F0 = PS1_A(D_800A2D08); D_800988F0 < PS1_A(D_800A2D08) + 0x240; D_800988F0 += 0x24) {
        ObjHdr *r = PS1_P(ObjHdr, D_800988F0);

        if (r->flag & r->mask & 1) {
            PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)))[r->kind])(r);
        }
    }
}

void func_80017528(void) {
    /* PS1-layout: D_800BF118 is 32 slots of 0x50 bytes, an ObjHdr at +0; the cursor D_80098924 holds a slot's address */
    for (D_80098924 = PS1_A(D_800BF118); D_80098924 < PS1_A(D_800BF118) + 0xA00; D_80098924 += 0x50) {
        ObjHdr *r = PS1_P(ObjHdr, D_80098924);

        if (r->flag & r->mask & 1) {
            PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[r->kind])(r);
        }
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_800175D8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_800175FC);
