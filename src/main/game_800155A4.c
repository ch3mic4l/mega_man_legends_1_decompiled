#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"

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
    s8 clear14;     /* 0x14 */
    s8 flag15;      /* 0x15, zero = take the player's values */
    u8 b16;         /* 0x16 */
    u8 b17;         /* 0x17 */
    u8 b18;         /* 0x18, a sound id (0xFF = none) */
    u8 b19;         /* 0x19, a sound id (0xFF = none, 0x10.. also arm the player) */
} SpawnRec;

/* The state record at D_800C1B10 (Game_work, 0x210 bytes; PS1-layout) as far as func_80015634 and func_80015734 use it. */
typedef struct {
    s8 state;       /* 0x00, indexes the handler table */
    s8 sub;         /* 0x01 */
    u8 pad2[2];
    u32 w4;         /* 0x04 */
    u32 w8;         /* 0x08 */
    u8 padC[0x44];
    u8 b50;         /* 0x50 */
    u8 b51;         /* 0x51 */
    u8 b52;         /* 0x52 */
    u8 b53;         /* 0x53 */
    u8 pad54[7];
    s8 b5B;         /* 0x5B */
    u8 pad5C[0xC];
    s16 s68;        /* 0x68 */
    s16 s6A;        /* 0x6A */
    s16 s6C;        /* 0x6C */
    u8 pad6E[0x13];
    u8 b81;         /* 0x81 */
    u8 b82;         /* 0x82, bit 0 = second mode */
    u8 b83;         /* 0x83 */
    u8 pad84[0x174 - 0x84];
    u32 tbl[16];    /* 0x174 */
    u8 pad1B4[0x210 - 0x1B4];
} GameRec;
PS1_LAYOUT(GameRec, 0x210);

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

void func_8002E7A8(s32);
void func_800664BC(void);
void func_80065AA8(void);
void func_8003BE40(s32);
void func_8001D8C0(s32);
void func_8003B278(s32);
void func_8005DBB4(s32);
void func_80067E6C(s32);
void func_80019FB4(void);
void func_8006471C(void);
void func_8001DA8C(s32);

void func_80015634(GameRec *rec) {
    s32 mode;
    s32 i;

    mode = rec->b82 & 1;
    rec->w4 = 0;
    rec->w8 = 0;
    rec->s68 = -1;
    rec->s6A = -1;
    rec->s6C = -1;
    rec->b81 = 0;
    rec->b83 = 0;
    D_800C356C = 0;
    func_8002E7A8(1);
    if (mode == 0) {
        func_800664BC();
    } else {
        func_80065AA8();
    }
    func_8003BE40(mode);
    func_8001D8C0(mode);
    func_8003B278(mode);
    func_8005DBB4(mode);
    func_80067E6C(mode);
    func_80063BA8();
    func_80019FB4();
    rec->state = 1;
    rec->sub = 0;
    for (i = 0xF; i >= 0; i--) {
        rec->tbl[i] = 0;
    }
    func_8006471C();
    func_8001DA8C(0x1FE);
    func_8001DA8C(0x38A);
    func_8001DA8C(0x3C7);
}

void func_8001F23C(void);

void func_80015734(GameRec *rec) {
    SpawnRec *spawn = &D_800C3558;

    switch (rec->sub) {
    case 0:
        func_8001DA8C(0x527);
        if (!(rec->b82 & 1) && rec->b5B == 0) {
            func_8001DA8C(0x510);
            func_8001DA8C(0x522);
            func_8001DA8C(0x446);
            func_8001DA8C(0x448);
        }
        break;
    case 1:
        func_80016D64();
        break;
    }
    if (spawn->flag15 == 0) {
        rec->b50 = spawn->b16;
        rec->b51 = spawn->b17;
        rec->b52 = rec->b53;
        func_80015EE8(&D_800B51B0, spawn, 1);
    }
    func_8001F23C();
    rec->state = 2;
    rec->sub = 1;
    rec->b82 &= 0xFE;
}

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

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
typedef struct { s32 w[4]; } Blk16;
extern Blk16 D_800A39F0, D_800A3A00; /* the camera block and its snapshot */
extern s32 D_800A39F4, D_800A39F8; /* words 1 and 2 of D_800A39F0, written by their own names here */
extern s32 D_80098004, D_80098A58;
extern u16 D_800C0C2A;
extern u8 D_800C0C24, D_800C4C48;
void func_8001D990(void);
void func_80063C30(void);
void func_80019C20(void);
void func_80019D18(void);
void func_80039D38(s16 *v);
void func_8002F420(s32 id, s16 *v);
void func_8003B140(void);
void func_80063F28(s32 arg0);
void func_8002EE90(s32 a, s32 b);
void func_80016D0C(u8 *arg0);
void func_80016D38(u8 *arg0);

/* The in-game state object (the Game_work record: state byte +0, step byte +1, the map and spawn bytes at +0x50..+0x53, the request byte +0x81, the
 * pause lock +0x83), kind 2's neighbour: runs the shared per-frame calls, then by step: 0 waits for the fade, starts the spawn's first sound and
 * snapshots the camera block D_800A39F0 into D_800A3A00; 1 and 4 wait for the fade; 2 is the play state: while a spawn is pending (D_800C3558
 * byte +0x14) it moves the camera by the spawn's offset from the player (-1) or steps on, otherwise it reads the pad (D_800C0C2A) for the menu
 * (state 4, or 7 / 8 with the pause lock clear), then maps the request byte +0x81 to state 5 or 6; 3 starts the spawn's second sound; 5 steps the
 * pending counter; 6 waits for it to reach 3 and returns to state 1 or 2; 7 goes to state 9. The state change writes the whole word at +0. */
void func_800158F0(GameRec *rec) {
    SpawnRec *spawn = &D_800C3558;
    ActorRec *pl = &D_800B51B0;
    s16 vec[3];

    func_8001D990();
    func_80063C30();
    switch (rec->sub) {
    case 0:
        if (D_80098A72 != 0) {
            break;
        }
        if (spawn->b18 == 0xFF) {
            rec->sub = (u8)rec->sub + 2;
        } else {
            func_80017C30(spawn->b18);
            rec->sub = (u8)rec->sub + 1;
        }
        func_80015DB4();
        D_800A3A00 = D_800A39F0;
        func_80019D18();
        break;
    case 1:
        func_80015DB4();
        func_80016D0C((u8 *)rec);
        break;
    case 2:
        if (spawn->clear14 != 0) {
            if (spawn->clear14 == -1) {
                s16 *arg;

                if (D_800C4C48 == 0) {
                    vec[1] = 0;
                    vec[0] = spawn->x - (u16)pl->pos.x;
                    vec[2] = spawn->z - (u16)pl->pos.z;
                    D_800A39F0.w[0] += vec[0];
                    D_800A39F4 += vec[1];
                    D_800A39F8 += vec[2];
                    func_80039D38(vec);
                    func_8002EE90(0x200, 0x80);
                    arg = vec;
                } else {
                    arg = NULL;
                }
                func_8002F420(0x1FE, arg);
                rec->b51 = spawn->b17;
                rec->b52 = rec->b53;
                func_80015EE8(pl, spawn, 0);
                func_8001F3C8();
                spawn->clear14 = 0;
            } else {
                rec->sub = (u8)rec->sub + 1;
                pl->pad76[0x47] |= 0x40; /* PS1-layout: the byte at +0xBD */
            }
        } else if (D_800C4C48 == 0 && D_80098A72 == 0 && (D_80098A58 & 0x0F000000) == 0 && *(s16 *)((u8 *)pl + 0x6E) >= 0 &&
                   (s8)pl->pad76[0x47] == 0 && pl->kind == 1) {
            if ((D_800C0C2A & 8) || D_800C0C24 == 0xFF) {
                *(u32 *)rec = 4; /* PS1-layout: state 4, step 0 */
                break;
            }
            if ((D_800C0C2A & 1) && rec->b83 == 0) {
                if (D_80098004 != 0) {
                    *(u32 *)rec = 7;
                    break;
                }
                if ((s8)rec->b50 >= 3 && (s8)rec->b50 != 0x1A) {
                    *(u32 *)rec = 8;
                    break;
                }
            }
        }
        func_80015DB4();
        if ((s8)rec->b81 != 0) {
            if ((s8)rec->b81 == 1) {
                *(u32 *)rec = 5;
            }
            if ((s8)rec->b81 == 2) {
                *(u32 *)rec = 6;
            }
            rec->b81 = 0;
        }
        break;
    case 3:
        func_80015DB4();
        func_80019C20();
        if (spawn->b19 == 0xFF) {
            rec->sub = (u8)rec->sub + 2;
            break;
        }
        if (spawn->b19 < 0x10) {
            rec->sub = (u8)rec->sub + 1;
        } else {
            pl->pad76[0x9A] = 0; /* PS1-layout: the bytes at +0x110 and +0x111 */
            pl->pad76[0x9B] = 0;
            pl->pad0[6] |= 3;
            rec->sub = (u8)rec->sub + 2;
        }
        func_80017C30(spawn->b19);
        break;
    case 4:
        func_80015DB4();
        func_80016D38((u8 *)rec);
        break;
    case 5:
        func_80015DB4();
        spawn->clear14++;
        rec->sub = (u8)rec->sub + 1;
        break;
    case 6:
        if (spawn->clear14 == 3) {
            if ((s8)rec->b50 != spawn->b16) {
                rec->state = 1;
                rec->sub = 1;
            } else {
                rec->state = 2;
                rec->sub = 0;
            }
            func_8003B140();
            func_80053A30();
            func_80063F28(-1);
            func_80063BA8();
        } else {
            func_80015DB4();
        }
        break;
    case 7:
        func_80015DB4();
        rec->state = 9;
        rec->sub = 0;
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_800158F0);
#endif

void func_800175D8(void);
void func_800679B8(void);
void func_80017478(void);
void func_8003C07C(void);
void func_8003606C(void);
void func_8005C2B8(void);
void func_80017094(void);
void func_80016FD4(void);
void func_80017210(void);
void func_800172F4(void);
void func_80017528(void);
void func_80051BE4(void);
void func_8003C2D8(void);
void func_80017154(void);
void func_800173B4(void);
void func_80038894(void);
void func_8003450C(void);
void func_80037F60(void);
void func_8005DCB4(void);
void func_800238B4(void);
void func_80023144(void);
void func_80027678(void);
void func_800175FC(void);
void func_80028DE0(void);
extern u32 D_800A4D40[]; /* the big ordering tables, 0x4000 bytes each, one per buffer */
extern u32 D_80098934[]; /* address of the current display buffer (its ordering table slots start at +0x70) */

/* The display buffer's head: the ordering-table slots at +0x70.., slot 4 is at +0x80. */
typedef struct {
    u8 pad0[0x80];
    P_TAG ot4;
} FrameBuf;

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. Not
 * attempted as MATCHING: it is the 24-call frame sequence of func_800137D4's kind and the ordering-table link math is scheduled as
 * there. */
/* The per-frame update of the main game state: the fixed sequence of the actor, camera, sound and effect steps, bracketed by the stack switch
 * pair func_800175D8 / func_800175FC (the middle two being the pool steps), then links the big ordering table of the current buffer (the one
 * scratchpad byte 0 selects) behind slot 4 of the buffer's small table, as func_800137D4 does for the title scene. */
void func_80015DB4(void) {
    u8 *ot;

    func_800175D8();
    func_800679B8();
    func_80017478();
    func_8003C07C();
    func_8003606C();
    func_8005C2B8();
    func_80017094();
    func_80016FD4();
    func_80017210();
    func_800172F4();
    func_80017528();
    func_80051BE4();
    func_8003C2D8();
    func_80017154();
    func_800173B4();
    func_80038894();
    func_8003450C();
    func_80037F60();
    func_8005DCB4();
    func_800238B4();
    func_80023144();
    func_80027678();
    func_800175FC();
    func_80028DE0();
    ot = (u8 *)D_800A4D40 + (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) << 14); /* PS1-layout: 0x4000 bytes per buffer */
    addPrims(&PS1_P(FrameBuf, D_80098934[0])->ot4, ot + 0x3FFC, ot);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_80015DB4);
#endif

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

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. The
 * original saves the stack pointer in D_80098B44 and switches to the scratchpad stack (0x1F800400); C cannot say that, so the native build
 * stays on its own stack. Its partner func_800175FC restores it; both are empty here. */
void func_800175D8(void) {
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_800175D8);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. See
 * func_800175D8: the stack switch is not done natively. */
void func_800175FC(void) {
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_800175FC);
#endif
