#include "common.h"
#include "actorhelpers.h"
#include "cdqueue.h"
#include "gamehelpers.h"
#include "support.h"
#include "taskrec.h"
#include "memmap.h"
#include "objhdr.h"
#include "plwork.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
#include "scene.h"
#include "sndseq.h"
#include "stgreq_ids.h"
#include "islandmap.h"
#include "stage_id.h"

/* Handler types (ObjCall: objhdr.h). Every dispatch table below holds PS1 code addresses: it is a u32[] (the PS1 layout, 4-byte entries) and
 * the selected entry is called through PS1_FN. Native dispatch (a function-address table behind pc_ps1_fn) is risk R4. */

/* Partial overlays of the actor record (PS1-layout: offsets in the comments, total size unknown) and of the spawn
 * record it is initialised from. */
typedef struct { s16 x, y, z, w; } Pos16;
typedef struct { s32 x, y, z, w; } Pos32;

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
typedef struct GameRec {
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
typedef void StateCall(GameRec *);

extern SpawnRec D_800C3558;
void func_80015EE8(PL_WORK *, SpawnRec *, s32);
void func_80016D64(void);
void func_80038648(void);
extern GameRec D_800C1B10;
extern u16 D_800C1B1A, D_800C0C26, D_80098910;
extern s16 D_80098A70[];
void func_80063BA8(void);
void func_800665E8(void);
void func_80013420(void);
void func_80012F78(void (*)(void));
void Cd_enqueue_2(s32, s32, s32);
extern u32 D_80082114[];
void func_80031AA4(void);
void func_80016BC0(void);
void func_80016BF4(void);
extern s16 D_80098A72[];
extern u8 D_80098788;
extern u32 D_80098820, D_800989D0, D_800988F8, D_800988F0, D_80098924, D_800988E4;
extern u8 D_8009F108[], D_800C3580[], D_800BFB20[], D_800A2D08[], D_800BF118[], D_8009CF88[], D_800A3B40[];
extern u32 D_80089820[], D_80089858[];
extern u32 D_800C1B1C[];
extern s16 D_800C3560, D_800C3562, D_800C3564, D_800C356A;
extern s8 D_800C356C[];
extern s8 D_800C356D[];
extern u8 D_800C3570;
void func_80012E98();
s32 func_800665FC(s32);
void func_80015DB4(void);
void func_8001B314(void);
void func_80016D0C(u8 *arg0);
extern u16 D_800C0C2A;

/* The main loop: sets scratchpad byte 1 to 2 and zeroes the first word of D_800C1B10 (the state and
 * step bytes), then forever calls the handler D_80082114[state] with the record, followed by
 * func_80031AA4, func_80016BC0, func_80016BF4 and func_80012E98(1). */
void func_800155A4(void) {
    GameRec *state = &D_800C1B10;

    *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
    *(s32 *)state = 0; /* the state byte is the low byte of a word */
    while (1) {
        PS1_FN(StateCall, D_80082114[state->state])(state);
        func_80031AA4();
        func_80016BC0();
        func_80016BF4();
        func_80012E98(1);
    }
}

void func_8002E7A8(s32);
void func_800664BC(void);
void func_80065AA8(void);
void Player_stage_reset(s32);
void func_8001D8C0(s32);
void func_8003B278(s32);
void func_8005DBB4(s32);
void func_80067E6C(s32);
void func_80019FB4(void);
void func_8006471C(void);

/* Takes mode = mask 0x01 of the byte at +0x82; zeroes the words at +4 and +8, sets the halfwords at
 * +0x68, +0x6A and +0x6C to -1, clears the bytes at +0x81 and +0x83 and D_800C356C[0]; calls
 * func_8002E7A8(1), then func_800664BC() when mode is 0 or func_80065AA8() otherwise; calls
 * Player_stage_reset, func_8001D8C0, func_8003B278, func_8005DBB4 and func_80067E6C with mode, then
 * func_80063BA8 and func_80019FB4; sets state 1, step 0, clears the 16 words of tbl (+0x174), calls
 * func_8006471C and func_8001DA8C with 0x1FE, 0x38A and 0x3C7. */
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
    D_800C356C[0] = 0;
    func_8002E7A8(1);
    if (mode == 0) {
        func_800664BC();
    } else {
        func_80065AA8();
    }
    Player_stage_reset(mode);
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

/* By the step byte: step 0 calls func_8001DA8C(0x527) and, when mask 0x01 of the byte at +0x82 is
 * clear and the signed byte at +0x5B is 0, func_8001DA8C with 0x510, 0x522, 0x446 and 0x448; step 1
 * calls func_80016D64(). Then, whatever the step, when the spawn record D_800C3558's byte +0x15 is 0,
 * copies its bytes +0x16 and +0x17 to +0x50 and +0x51, copies +0x53 to +0x52 and calls
 * func_80015EE8(player, spawn, 1). Ends with Stage_main_step(), state 2, step 1, and clears mask
 * 0x01 of the byte at +0x82. */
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
        func_80015EE8((PL_WORK *)D_800B51B0, spawn, 1);
    }
    Stage_main_step();
    rec->state = 2;
    rec->sub = 1;
    rec->b82 &= 0xFE;
}

/* By the step byte: step 0, when D_800C356D[0] is 0, copies D_800C356F to byte +0x51 and byte +0x53
 * to +0x52 and calls func_80015EE8(player, spawn D_800C3558, 1); then (either case) calls
 * func_80016D64() and falls through to step 1: func_80038648(), func_8001F3C8(), clears the spawn's
 * byte +0x14, sets state 3, step 0. Other steps do nothing. */
void func_80015840(GameRec *rec) {
    SpawnRec *spawn = &D_800C3558;

    switch (rec->sub) {
    case 0:
        if (D_800C356D[0] == 0) {
            rec->b51 = D_800C356F;
            rec->b52 = rec->b53;
            func_80015EE8((PL_WORK *)D_800B51B0, spawn, 1);
        }
        func_80016D64();
        /* fallthrough */
    case 1:
        func_80038648();
        func_8001F3C8();
        spawn->clear14 = 0;
        rec->state = 3;
        rec->sub = 0;
        break;
    }
}

typedef struct { s32 w[4]; } Blk16;
extern Blk16 D_800A39F0, D_800A3A00; /* the camera block and its snapshot */
extern s32 D_800A39F4, D_800A39F8; /* words 1 and 2 of D_800A39F0, written by their own names here */
extern s32 D_80098004;
extern s32 D_80098A58[];
extern u8 D_800C0C24, D_800C4C48;
void func_8001D990(void);
void func_80063C30(void);
void func_80019C20(void);
void func_80019D18(void);
void Camera_translate(s16 *v);
void Pool_free_or_shift(s32 pools, s16 *offset);
void func_8003B140(void);
void func_80063F28(s32 arg0);
void func_8002EE90(s32 a, s32 b);
void func_80016D38(u8 *arg0);

/* Main state 3 (D_80082114[3]), the play state, on the state record (the Game_work record: state byte +0, step byte +1, the map and spawn bytes at
 * +0x50..+0x53, the request byte +0x81, the pause lock +0x83): runs the shared per-frame calls, then by step: 0 waits for the fade, starts the spawn's first sound and
 * snapshots the camera block D_800A39F0 into D_800A3A00; 1 and 4 wait for the fade; 2 is play itself: while a spawn is pending (D_800C3558
 * byte +0x14) it moves the camera by the spawn's offset from the player (-1) or steps on, otherwise it reads the pad (D_800C0C2A) for the menu
 * (state 4, or 7 / 8 with the pause lock clear), then maps the request byte +0x81 to state 5 or 6; 3 starts the spawn's second sound; 5 steps the
 * pending counter; 6 waits for it to reach 3 and returns to state 1 or 2; 7 goes to state 9. The state change writes the whole word at +0. */
void Game_play_state(GameRec *rec) {
    SpawnRec *spawn = &D_800C3558;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s16 vec[3];

    func_8001D990();
    func_80063C30();
    switch (rec->sub) {
    case 0:
        if (D_80098A72[0] != 0) {
            break;
        }
        if (spawn->b18 == 0xFF) {
            rec->sub += 2;
        } else {
            func_80017C30(spawn->b18);
            rec->sub += 1;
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
                if (D_800C4C48 == 0) {
                    vec[1] = 0;
                    vec[0] = spawn->x - pl->pos.x;
                    vec[2] = spawn->z - pl->pos.z;
                    D_800A39F0.w[0] += vec[0];
                    D_800A39F4 += vec[1];
                    D_800A39F8 += vec[2];
                    Camera_translate(vec);
                    func_8002EE90(0x200, 0x80);
                    Pool_free_or_shift(0x1FE, vec);
                } else {
                    Pool_free_or_shift(0x1FE, NULL);
                }
                rec->b51 = spawn->b17;
                rec->b52 = rec->b53;
                func_80015EE8(pl, spawn, 0);
                func_8001F3C8();
                spawn->clear14 = 0;
            } else {
                rec->sub += 1;
                pl->fBD |= 0x40; /* PS1-layout: the byte at +0xBD */
            }
        } else if (D_800C4C48 == 0 && D_80098A72[0] == 0 && (D_80098A58[0] & 0x0F000000) == 0 && *(s16 *)((u8 *)pl + 0x6E) /* PS1-layout */ >= 0 &&
                   (s8)pl->fBD == 0 && pl->kind == 1) {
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
        /* the request byte is read for each test, as the asm loads it (one local for the three reads: 35 differing lines, 1,224 B against 1,220) */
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
            rec->sub += 2;
            break;
        }
        if (spawn->b19 < 0x10) {
            rec->sub += 1;
        } else {
            pl->f110 = 0; /* PS1-layout: the bytes at +0x110 and +0x111 */
            pl->f111 = 0;
            pl->f06 |= 3;
            rec->sub += 2;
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
        rec->sub += 1;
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
            Moji_work_stop_all();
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
void Player_records_update(void);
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
PS1_LAYOUT(FrameBuf, 0x84);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. Not
 * attempted as MATCHING: it is the 24-call frame sequence of func_800137D4's kind and the ordering-table link math is scheduled as
 * there. */
/* The per-frame update of the main game state: the fixed sequence of the actor, camera, sound and effect steps, bracketed by the stack switch
 * pair func_800175D8 / func_800175FC (the middle two being the pool steps), then links the big ordering table of the current buffer (the one
 * scratchpad byte 0 selects) behind slot 4 of the buffer's small table, as func_800137D4 does for the title scene. */
void func_80015DB4(void) {
    u8 *ot;
    FrameBuf *db;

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
    Player_records_update();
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
    db = PS1_P(FrameBuf, D_80098934[0]);
    /* PS1-layout: each buffer has 4096 ordering-table words. */
    addPrims(&db->ot4, &((u32 (*)[0x1000])D_800A4D40)[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))][0xFFF], ot);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_80015DB4);
#endif

/* Copies the spawn record's x, y, z to the player's pos and pos2, and s16(x, y, z) * 65536 to its
 * fix and fix2; the spawn's rot goes to rot.y and rot2.y. When clear is nonzero clears the player's
 * f75 and f74. When the player's kind is 3, copies pos, fix and rot to savedPos, savedFix and
 * savedRot. */
void func_80015EE8(PL_WORK *pl, SpawnRec *spawn, s32 clear) {
    pl->pos.x = pl->pos2.x = spawn->x;
    pl->pos.y = pl->pos2.y = spawn->y; /* y and z are read again for fix: a cached local is 11 differing lines (formlint) */
    pl->pos.z = pl->pos2.z = spawn->z;
    pl->fix.x = pl->fix2.x = (s32)(s16)spawn->x * 65536;
    pl->fix.y = pl->fix2.y = (s32)(s16)spawn->y * 65536;
    pl->fix.z = pl->fix2.z = (s32)(s16)spawn->z * 65536;
    pl->rot.y = pl->rot2.y = spawn->rot;
    if (clear != 0) {
        pl->f75 = 0;
        pl->f74 = 0;
    }
    if (pl->kind == 3) {
        pl->savedPos = pl->pos;
        pl->savedFix = pl->fix;
        pl->savedRot = pl->rot;
    }
}

void func_80016434(s32 arg0);
extern u16 Game_stage;
extern s32 D_80098810;
extern s32 D_80098864; /* the scene number (game.c); a scalar in this -G0 file */

/* Main state 4 (D_80082114[4]; the play path's START press in the first corridor reaches it): a five-step handler on the state record, step in the signed byte +1. 0 waits for the
 * scratchpad byte 0 (the display buffer in use) to be non-zero, sets D_80098810 and the scene word D_80098864 to 1, runs Moji_work_stop_all and func_80063EF0, keys off the voices 0x10, 0x16 and 0x17 (func_8001B2F0),
 * starts the fade 0 and steps on; 1 clears D_80098810, runs func_8005EBE4, queues Cd_enqueue_2(0, 1, 0) and steps on; 2 adds func_8005EC34's answer to the step; 3 sets D_80098810 to 1,
 * clears D_80098864, runs func_8001F5E4 and steps on; 4 waits for the CD, clears D_80098810, runs Map_view_close_sounds on the player, clears bit 0x40 of the player's flag byte +0xBD, restarts the
 * fade (Moji_work_stop_all, func_80063F28(-1)) and returns to state 3, step 1. What the screen shows is not known, so the name stays. MATCHING at -G0 (the globals are reached by lui/sw). */
void func_80015FE8(GameRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->sub) {
    case 0:
        if (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) != 0) {
            D_80098810 = 1;
            D_80098864 = 1;
            Moji_work_stop_all();
            func_80063EF0();
            func_8001B2F0(0x10);
            func_8001B2F0(0x16);
            func_8001B2F0(0x17);
            func_80017C30(0);
            rec->sub = (u8)rec->sub + 1;
        }
        break;
    case 1:
        D_80098810 = 0;
        func_8005EBE4();
        Cd_enqueue_2(0, 1, 0);
        rec->sub = (u8)rec->sub + 1;
        break;
    case 2:
        rec->sub += func_8005EC34();
        break;
    case 3:
        D_80098810 = 1;
        D_80098864 = 0;
        func_8001F5E4();
        rec->sub = (u8)rec->sub + 1;
        break;
    case 4:
        if (Cd_is_busy() == 0) {
            D_80098810 = 0;
            Map_view_close_sounds((u8 *)pl);
            pl->fBD &= 0xBF;
            Moji_work_stop_all();
            func_80063F28(-1);
            rec->state = 3;
            rec->sub = 1;
        }
        break;
    }
}

/* Main state 5, the SUPPORT screen (the request byte +0x81 = 1 sends Game_play_state here; nine stage-overlay functions write the 1; that they are the support car's terminal is a hypothesis, untraced). Step 0 sets
 * bit 0x40 of the player's flag byte +0xBD, and once the CD is quiet loads file 0xCF (the stage words 0x603, 0xB13 and 0x61B) or 0xCE, plays 0x17 / 0x10 and runs the
 * frame; 1 runs the frame until D_80098810 is set; 2 waits for D_80098788, closes the windows and queues the same file again (Cd_enqueue_6); 3 waits for the CD and starts the
 * overlay (Support_init, func_8003A744); 4 waits for D_80098A72 and plays 1; 4 and 5 run the overlay's frame (func_801D816C): a positive answer is the destination
 * (file 0x17, func_80016434, sounds 0x10 and 0x15) and steps on, a negative one goes back to step 2; 6 waits for D_80098788 and queues file 0x17; 7 waits for the CD
 * and returns to state 3 (step 1, or step 6 when D_800C356C is set). */
void Support_screen_state(GameRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 dest;
    s32 file;

    switch (rec->sub) {
    case 0:
        pl->fBD |= 0x40;
        if (D_80098788 == 0) {
            if (Game_stage == STAGE_AREA(STAGE_CARDON_FOREST, 6) || Game_stage == STAGE_AREA(STAGE_CLOZER_RUINS, 11) || Game_stage == STAGE_AREA(STAGE_CARDON_FOREST_FLUTTER, 6)) {
                file = 0xCF;
            } else {
                file = 0xCE;
            }
            Cd_enqueue_7_file(file);
            func_80017C30(0x17);
            func_8001D854(0x10);
            rec->sub = (u8)rec->sub + 1;
        }
        func_80015DB4();
        break;
    case 1:
        if (D_80098810 == 0) {
            func_80015DB4();
            break;
        }
        rec->sub = (u8)rec->sub + 1;
        break;
    case 2:
        if (D_80098788 == 0) {
            func_8001B33C();
            func_8001B314();
            Moji_work_stop_all();
            func_80063EF0();
            file = 0xCF;
            if (Game_stage != STAGE_AREA(STAGE_CARDON_FOREST, 6) && Game_stage != STAGE_AREA(STAGE_CLOZER_RUINS, 11)) {
                file = 0xCE;
                if (Game_stage == STAGE_AREA(STAGE_CARDON_FOREST_FLUTTER, 6)) {
                    file = 0xCF;
                }
            }
            Cd_enqueue_6(file);
            rec->sub = (u8)rec->sub + 1;
        }
        break;
    case 3:
        if (Cd_is_busy() == 0) {
#ifdef VERSION_PC
            PC_HOOK(support_init);
#else
            Support_init();
#endif
            func_8003A744();
            rec->sub = (u8)rec->sub + 1;
        }
        break;
    case 4:
        if (D_80098A72[0] == 0) {
            func_80017C30(1);
            rec->sub = (u8)rec->sub + 1;
            /* fall through */
    case 5:
#ifdef VERSION_PC
            dest = PC_HOOK(support_frame);
#else
            dest = func_801D816C();
#endif
            if (dest != 0) {
                if (dest > 0) {
                    Cd_enqueue_7_file(0x17);
                    func_80016434(dest);
                    func_8001D854(0x10);
                    func_80017C30(0x15);
                    rec->sub = (u8)rec->sub + 1;
                } else {
                    rec->sub = 2;
                }
            }
        }
        break;
    case 6:
        if (D_80098788 == 0) {
            Moji_work_stop_all();
            func_80063F28(-1);
            Cd_enqueue_6(0x17);
            rec->sub = (u8)rec->sub + 1;
        }
        break;
    case 7:
        if (D_80098A72[0] == 0 && Cd_is_busy() == 0) {
            pl->fBD &= 0xBF;
            func_80038648();
            if (D_800C356C[0] == 0) {
                func_80017C30(1);
                rec->state = 3;
                rec->sub = 1;
                func_80019D18();
            } else {
                rec->state = 3;
                rec->sub = 6;
            }
        }
        break;
    }
}

/* When mode is 2: sets D_800C356C[0] = 3, D_800C356E = 0x18, D_800C3562 = -1, D_800C3570 = 0xFF,
 * D_800C1B89[0] = 0x1B, D_800C1B8A[0] = 1, and clears D_800C356F, D_800C3560, D_800C3564, D_800C356A
 * and D_800C356D[0]. Other values do nothing. */
void func_80016434(s32 mode) {
    if (mode == 2) {
        D_800C356C[0] = 3;
        D_800C356E = 0x18;
        D_800C3562 = -1;
        D_800C3570 = 0xFF;
        D_800C1B89[0] = 0x1B;
        D_800C356F = 0;
        D_800C3560 = 0;
        D_800C3564 = 0;
        D_800C356A = 0;
        D_800C356D[0] = 0;
        D_800C1B8A[0] = 1;
    }
}

/* By the step byte: step 0 adds func_800665FC(1)'s result to the step; step 1 sets state 3, step 2.
 * Then, for every step, calls func_80015DB4(). */
void func_800164B4(GameRec *rec) {
    switch (rec->sub) {
    case 0:
        rec->sub += func_800665FC(1);
        break;
    case 1:
        rec->state = 3;
        rec->sub = 2;
        break;
    }
    func_80015DB4();
}

/* Main state 7 (D_80082114[7]; the play path's SELECT press in the first corridor reaches it): a two-step handler on the state record, step in the signed byte +1, the sibling of func_80015FE8.
 * 0 runs Map_view_reset, sets bit 0x40 of the player's flag byte +0xBD, runs Moji_work_stop_all and func_80063EF0, starts the fade 0, keys off the voices 0x10, 0x16 and 0x17 (func_8001B2F0) and steps on; 1 runs Map_view_update and, when
 * the pad word D_800C0C2A has bit 0 or bit 12, runs Map_view_close_sounds on the player, clears bit 0x40 of the flag byte, restarts the fade (Moji_work_stop_all, func_80063F28(-1)) and returns to state 3,
 * step 1. What the screen shows is not known (the two pad bits close it), so the name stays. */
void func_80016528(GameRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->sub) {
    case 0:
        Map_view_reset();
        pl->fBD |= 0x40;
        Moji_work_stop_all();
        func_80063EF0();
        func_80017C30(0);
        func_8001B2F0(0x10);
        func_8001B2F0(0x16);
        func_8001B2F0(0x17);
        rec->sub = (u8)rec->sub + 1;
        break;
    case 1:
        Map_view_update();
        if ((D_800C0C2A & 1) || (D_800C0C2A & 0x1000)) {
            Map_view_close_sounds((u8 *)pl);
            pl->fBD &= 0xBF;
            Moji_work_stop_all();
            func_80063F28(-1);
            rec->state = 3;
            rec->sub = 1;
        }
        break;
    }
}

/* Main-loop state 8 (D_80082114[8]): a full-screen menu entered with SELECT in play when the map flag D_80098004 is 0 (Game_play_state; state 7 shows the map
 * otherwise). Steps by rec->sub: 0 freezes the player (PL_WORK fBD bit 0x40), clears the effects and queues the screen's CD file (0x21, or 0x23 when the
 * byte b52 is 9 or more); 1 waits for the CD and resets the menu state (Island_map_reset); 2 runs the menu until it is left (Island_map_step returns nonzero),
 * then unfreezes the player; 3 queues CD file 0x15; 4 waits for it and goes back to state 3, step 1 (play). What the menu offers is for the two asm
 * callees to say. Reached by the --state-at poke of docs/hard.md (state 8). */
void func_8001663C(GameRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->sub) {
    case 0:
        pl->fBD |= 0x40;
        Moji_work_stop_all();
        func_80063EF0();
        func_80017C30(0);
        func_8001B2F0(0x10);
        func_8001B2F0(0x16);
        func_8001B2F0(0x17);
        Cd_enqueue_6(((s8)rec->b52 < 9) ? 0x21 : 0x23);
        rec->sub = (u8)rec->sub + 1;
        break;
    case 1:
        if (Cd_is_busy() == 0) {
            Island_map_reset();
            rec->sub = (u8)rec->sub + 1;
        }
        break;
    case 2:
        if (Island_map_step() != 0) {
            pl->fBD &= 0xBF;
            Moji_work_stop_all();
            func_80063F28(-1);
            rec->sub = (u8)rec->sub + 1;
        }
        break;
    case 3:
        Cd_enqueue_6(0x15);
        rec->sub = (u8)rec->sub + 1;
        break;
    case 4:
        if (Cd_is_busy() == 0) {
            Map_view_close_sounds((u8 *)pl);
            rec->state = 3;
            rec->sub = 1;
        }
        break;
    }
}

/* A per-frame step of an actor record (PS1-layout; step byte +1, the halfwords +6 and +8 a timer): 0 starts the scratchpad byte 1 at 4, loads the file 0x19 (Cd_enqueue_7_file), sets +8 = 0x78 and steps on;
 * 1 runs func_80016E90 and counts +8 down by 2 to 0, then steps on once D_80098A72 and D_80098788 are 0 (as 5, after Game_over_draw); 2 restarts the CD (scratchpad byte 1 = 2, D_80098A70 = 0,
 * Moji_work_stop_all, func_80063BA8, func_80063EF0, Cd_enqueue_2, func_8001B33C, func_8001B314, Cd_enqueue_6(0x19), Cd_wait_idle), sets +6 = 0x96, steps on and plays 0x41; 3 runs Game_over_draw and
 * func_80016D0C; 4 steps on and plays 0x10 / 0xA when the pad word D_800C0C2A has bit 8 or func_8001A0A8(0) answers 0; 6 starts the stage change (func_8001DCD0(0x1FE), D_80098AA8 = 1,
 * func_80012F78(func_80013420)). Every other step byte does nothing. */
void func_80016798(GameRec *game) {
    u8 *rec = (u8 *)game; /* PS1-layout: the step byte +1 and the halfwords +6 and +8 (the timers) of the game record */

    switch (*(s8 *)(rec + 1)) {
    case 0:
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 4;
        func_80015DB4();
        Cd_enqueue_7_file(0x19);
        func_80017C30(0xB);
        *(u16 *)(rec + 8) = 0x78;
        rec[1]++;
        break;
    case 1:
        func_80015DB4();
        func_80016E90();
        *(u16 *)(rec + 8) -= 2;
        if (*(s16 *)(rec + 8) < 0) {
            *(u16 *)(rec + 8) = 0;
        }
        goto wait;
    case 2:
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
        D_80098A70[0] = 0;
        Moji_work_stop_all();
        func_80063BA8();
        func_80063EF0();
        Cd_enqueue_2(0, 1, 0);
        func_8001B33C();
        func_8001B314();
        Cd_enqueue_6(0x19);
        Cd_wait_idle();
        *(u16 *)(rec + 6) = 0x96;
        rec[1]++;
#ifdef VERSION_PC
        PC_HOOK(sound_request, 0x41);
#else
        ((void (*)())func_8001A008)(0x41); /* the original passes a0 alone: an unprototyped call keeps its instruction stream */
#endif
        func_80017C30(2);
        break;
    case 3:
        Game_over_draw();
        func_80016D0C(rec);
        break;
    case 4:
        Game_over_draw();
        if ((D_800C0C2A & 8) || func_8001A0A8(0) == 0) {
            rec[1]++;
            func_8001D854(0x10);
            func_80017C30(0xA);
        }
        break;
    case 5:
        Game_over_draw();
wait:
        if (D_80098A72[0] == 0 && D_80098788 == 0) {
            rec[1]++;
        }
        break;
    case 6:
        func_8001DCD0(0x1FE);
        D_80098AA8.state_sub = 1;
        func_80012F78(func_80013420);
        break;
    }
}

/* The twin of func_80016798 (main state 10 as that one is state 9): the same eight steps, but step 0 plays func_80017C30(0xF) instead of 0xB. */
void func_800169AC(GameRec *game) {
    u8 *rec = (u8 *)game; /* PS1-layout: the step byte +1 and the halfwords +6 and +8 (the timers) of the game record */

    switch (*(s8 *)(rec + 1)) {
    case 0:
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 4;
        func_80015DB4();
        Cd_enqueue_7_file(0x19);
        func_80017C30(0xF);
        *(u16 *)(rec + 8) = 0x78; /* PS1-layout */
        rec[1]++; /* PS1-layout */
        break;
    case 1:
        func_80015DB4();
        func_80016E90();
        *(u16 *)(rec + 8) -= 2; /* PS1-layout */
        if (*(s16 *)(rec + 8) < 0) { /* PS1-layout */
            *(u16 *)(rec + 8) = 0; /* PS1-layout */
        }
        goto wait;
    case 2:
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
        D_80098A70[0] = 0;
        Moji_work_stop_all();
        func_80063BA8();
        func_80063EF0();
        Cd_enqueue_2(0, 1, 0);
        func_8001B33C();
        func_8001B314();
        Cd_enqueue_6(0x19);
        Cd_wait_idle();
        *(u16 *)(rec + 6) = 0x96; /* PS1-layout */
        rec[1]++; /* PS1-layout */
#ifdef VERSION_PC
        PC_HOOK(sound_request, 0x41);
#else
        ((void (*)())func_8001A008)(0x41); /* the original passes a0 alone: an unprototyped call keeps its instruction stream */
#endif
        func_80017C30(2);
        break;
    case 3:
        Game_over_draw();
        func_80016D0C(rec);
        break;
    case 4:
        Game_over_draw();
        if ((D_800C0C2A & 8) || func_8001A0A8(0) == 0) {
            rec[1]++; /* PS1-layout */
            func_8001D854(0x10);
            func_80017C30(0xA);
        }
        break;
    case 5:
        Game_over_draw();
wait:
        if (D_80098A72[0] == 0 && D_80098788 == 0) {
            rec[1]++; /* PS1-layout */
        }
        break;
    case 6:
        func_8001DCD0(0x1FE);
        D_80098AA8.state_sub = 1;
        func_80012F78(func_80013420);
        break;
    }
}

/* Adds 1 to the word D_800C1B1C[0] and stores 0xA4CB7F instead when the new value is above it
 * (unsigned compare). */
void func_80016BC0(void) {
    u32 v = D_800C1B1C[0] + 1;

    D_800C1B1C[0] = v;
    if (v > 0xA4CB7F) {
        D_800C1B1C[0] = 0xA4CB7F;
    }
}

/* When the state byte is 3 or more (signed), not 6, and D_80098910 is 0: if (D_800C0C26 & 9) == 9
 * (both masks 0x01 and 0x08 set), adds 1 to the halfword D_800C1B1A and, when its old value
 * (compared as s16) was 0x3D or more, sets scratchpad byte 1 to 2, runs Moji_work_stop_all,
 * func_80063BA8, func_80063EF0, func_800665E8, func_8001B314 and func_8001B33C, Cd_enqueue_2(0, 1,
 * 0), clears D_80098A70[0], calls func_80017C30(8) and func_8001DCD0(0x1FE), sets
 * D_80098AA8.state_sub = 1 and calls func_80012F78(func_80013420); when the masks are not both set,
 * clears D_800C1B1A. */
void func_80016BF4(void) {
    s32 state = D_800C1B10.state;

    if (state >= 3 && state != 6 && D_80098910 == 0) {
        if ((D_800C0C26 & 9) == 9) {
            /* the count compared as a halfword: as an s32 local, 10 differing lines, size 280 -> 272 B (formlint) */
            s16 held = D_800C1B1A;

            D_800C1B1A++;
            if (held >= 0x3D) {
                *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
                Moji_work_stop_all();
                func_80063BA8();
                func_80063EF0();
                func_800665E8();
                func_8001B314();
                func_8001B33C();
                Cd_enqueue_2(0, 1, 0);
                D_80098A70[0] = 0;
                func_80017C30(8);
                func_8001DCD0(0x1FE);
                D_80098AA8.state_sub = 1;
                func_80012F78(func_80013420);
            }
        } else {
            D_800C1B1A = 0;
        }
    }
}

/* Adds 1 to byte +1 of rec when D_80098A72[0] is 0. */
void func_80016D0C(u8 *rec) {
    if (D_80098A72[0] == 0) {
        rec[1]++; /* PS1-layout */
    }
}

/* Adds 1 to byte +1 of rec when D_80098A72[0] is 0 (the same body as func_80016D0C). */
void func_80016D38(u8 *rec) {
    if (D_80098A72[0] == 0) {
        rec[1]++; /* PS1-layout */
    }
}

/* Calls func_80012E98(1) in a loop while D_80098788 is nonzero, then calls func_8001B314(). */
void func_80016D64(void) {
    while (D_80098788 != 0) {
        func_80012E98(1);
    }
    func_8001B314();
}

typedef struct {
    u8 pad0[0x78];
    u32 ot2; /* 0x78: the third ordering-table entry of the buffer's eight-entry table */
} QuadDB;
PS1_LAYOUT(QuadDB, 0x7C); /* the view's extent (up to the entry used), not the size of the display buffer */

/* Draws the GAME OVER lettering: one gray-modulated (0x80) textured quad over x 0x20..0x11F, y 0x38..0xB8 (256 x 128 texels, texture
 * page (0x140, 0x100), CLUT (0, 0x1F0)), linked into the third entry of the current display buffer's small ordering table. Takes the next 0x28
 * bytes of the primitive buffer through the scratchpad cursor (+0x70). Called every frame by steps 3, 4 and 5 of the actor record handler
 * (func_80016798), the game-over scene. Evidence for the name: on the PC build with this function made a no-op the frame stays black where
 * the red GAME OVER lettering was (2026-10-12). Matched with the permuter: the `quad_fill` and `quad_link` copies of the quad pointer and
 * the `disp_buf_slot` temporary are codegen scaffolding that reproduce the original's register copies. */
void Game_over_draw(void) {
    u32 *disp_buf_slot;
    u32 prim_addr = *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    POLY_FT4 *quad = PS1_P(POLY_FT4, prim_addr);
    POLY_FT4 *quad_fill;
    POLY_FT4 *quad_link;
    QuadDB *disp_buf;

    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = prim_addr + 0x28;
    setlen(quad, 9);
    setcode(quad, 0x2C);
    quad->tpage = GetTPage(0, 0, 0x140, (short)0x100);
    quad->clut = GetClut(0, 0x1F0);
    quad_fill = quad;
    quad_fill->x0 = 0x20;
    quad_fill->y0 = 0x38;
    quad_fill->y1 = 0x38;
    quad_fill->x1 = 0x11F;
    quad_fill->x2 = 0x20;
    quad_fill->u0 = 0, quad_fill->v0 = 0, quad_fill->u1 = 0xFF, quad_fill->v1 = 0, quad_fill->u2 = 0, quad_fill->v2 = 0x80, quad_fill->u3 = 0xFF, quad_fill->v3 = 0x80;
    disp_buf_slot = &D_80098934[0];
    quad_fill->r0 = 0x80;
    quad_fill->g0 = 0x80;
    quad_fill->b0 = 0x80;
    quad_link = quad_fill;
    quad_link->y2 = 0xB8;
    quad_fill->x3 = 0x11F;
    quad_fill->y3 = 0xB8;
    disp_buf = PS1_P(QuadDB, *disp_buf_slot);
    AddPrim(&disp_buf->ot2, quad_fill);
}

typedef struct {
    u8 pad0[0x74];
    u32 ot1; /* 0x74: the second ordering-table entry of the buffer's eight-entry table */
} BarDB;
PS1_LAYOUT(BarDB, 0x78); /* the view's extent (up to the entry used), not the size of the display buffer */

extern u16 D_800C1B18; /* Game_work + 8: half the gap between the bars (0 = shut); the top bar ends at 0x78 - this, the bottom one starts at this + 0x77 */

/* Draws two black bars across the screen, one down from the top edge and one up from the bottom edge, into the current frame's
 * ordering table. It takes no argument and returns nothing; proposed name: Screen_curtain_draw.
 *
 * Both bars are flat black quads, 0x140 (the screen width) wide. The top bar covers y = 0 .. 0x78 - D_800C1B18 and the bottom bar
 * y = D_800C1B18 + 0x77 .. 0xF0, so the gap between them is 2 * D_800C1B18 - 1 lines high and centred on the screen's middle: a
 * value of 0 shuts the screen, 0x78 leaves it almost fully open. D_800C1B18 is the +8 halfword of the record that Game_work (0x800C1B10)
 * is dispatched as, so it is the timer of the state-9 handler func_80016798: its step 0 sets it to 0x78 (open), and its step 1, this
 * function's caller, subtracts 2 from it each frame, clamped at 0 (so each bar advances 2 lines and the whole gap closes by 4 per
 * frame). Any other use of the halfword is not traced and stays unknown.
 *
 * The two quads are taken from the primitive buffer at the cursor word of the scratchpad (offset 0x70, a PS1 address), 0x28 bytes
 * apart whatever their size; the cursor is moved on past both. Each is linked into entry 1 (offset 0x74) of the display buffer
 * named by D_80098934, ahead of what that entry held. Called each frame from step 1 of func_80016798's record handler (the step
 * that also counts its timer +8 down by 2), after func_80015DB4.
 *
 * FUNCTIONAL: equivalence checked by the pc_functest (src/pc/functest/func_80016E90.c) against the asm. Not matched: 52 differing
 * lines after the time box, all scheduling (the compiler reads D_80098934 early into a spare register where the original loads
 * it last and fills the call's delay slot with the entry offset; the stores of the corner halfwords come in another order);
 * see docs/hard-ptrorder.md. */
#ifdef NON_MATCHING
void func_80016E90(void) {
    u32 prim_addr = *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)); /* a PS1 address, advanced as it is: the second packet ends at the last byte of RAM at the most */
    POLY_F4 *bar = PS1_P(POLY_F4, prim_addr);
    BarDB *disp_buf;

    setlen(bar, 5);
    setcode(bar, 0x28);
    bar->x0 = 0;
    bar->y0 = 0;
    bar->x1 = 0x140;
    bar->y1 = 0;
    bar->x2 = 0;
    bar->x3 = 0x140;
    bar->y2 = 0x78 - D_800C1B18;
    setRGB0(bar, 0, 0, 0);
    setSemiTrans(bar, 0);
    bar->y3 = 0x78 - D_800C1B18;
    disp_buf = PS1_P(BarDB, D_80098934[0]);
    AddPrim(&disp_buf->ot1, bar);
    bar = PS1_P(POLY_F4, prim_addr + 0x28); /* the packets are 0x28 bytes apart whatever their size */

    setlen(bar, 5);
    setcode(bar, 0x28);
    bar->x0 = 0;
    bar->x1 = 0x140;
    bar->y0 = D_800C1B18 + 0x77;
    setSemiTrans(bar, 0);
    bar->x2 = 0;
    bar->y2 = 0xF0;
    bar->x3 = 0x140;
    bar->y3 = 0xF0;
    setRGB0(bar, 0, 0, 0);
    bar->y1 = D_800C1B18 + 0x77;
    disp_buf = PS1_P(BarDB, D_80098934[0]);
    AddPrim(&disp_buf->ot1, bar);

    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = prim_addr + 0x50;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800155A4", func_80016E90);
#endif

/* Walks the 16 slots (0x3C0 bytes each) of D_8009F108 with the cursor D_80098820; for a slot where
 * mask 0x01 is set in both its flag and mask bytes, calls handler [sub] of the table [kind] of the
 * table whose address is the scratchpad word at +0x58, with the slot. */
void func_80016FD4(void) {
    /* PS1-layout: D_8009F108 is 16 slots of 0x3C0 bytes, an ObjHdr at +0; the cursor D_80098820 holds a slot's address */
    for (D_80098820 = PS1_A(D_8009F108); D_80098820 < PS1_A(D_8009F108) + 0x3C00; D_80098820 += 0x3C0) {
        ObjHdr *r = PS1_P(ObjHdr, D_80098820);

        if (r->flag & r->mask & 1) {
            PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[r->kind])[r->sub])(r);
        }
    }
}

/* Walks the 4 slots (0x5A4 bytes each) of D_800C3580 with the cursor D_800989D0; for a slot where
 * mask 0x01 is set in both its flag and mask bytes, calls handler [sub] of the table [kind] of the
 * table whose address is the scratchpad word at +0x5C, with the slot. */
void func_80017094(void) {
    /* PS1-layout: D_800C3580 is 4 slots of 0x5A4 bytes, an ObjHdr at +0; the cursor D_800989D0 holds a slot's address */
    for (D_800989D0 = PS1_A(D_800C3580); D_800989D0 < PS1_A(D_800C3580) + 0x1690; D_800989D0 += 0x5A4) {
        ObjHdr *r = PS1_P(ObjHdr, D_800989D0);

        if (r->flag & r->mask & 1) {
            PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[r->kind])[r->sub])(r);
        }
    }
}

/* Walks the 16 slots (0x10C bytes each) of D_800BFB20 with the cursor D_800988F8; for a slot where
 * mask 0x01 is set in both its flag and mask bytes, calls D_80089820[kind] with the slot. */
void func_80017154(void) {
    /* PS1-layout: D_800BFB20 is 16 slots of 0x10C bytes, an ObjHdr at +0; the cursor D_800988F8 holds a slot's address */
    for (D_800988F8 = PS1_A(D_800BFB20); D_800988F8 < PS1_A(D_800BFB20) + 0x10C0; D_800988F8 += 0x10C) {
        ObjHdr *r = PS1_P(ObjHdr, D_800988F8);

        if (r->flag & r->mask & 1) {
            PS1_FN(ObjCall, D_80089820[r->kind])(r);
        }
    }
}

/* Walks the 32 slots (0x10C bytes each) of D_8009CF88 up to D_8009F108 with the cursor D_800988F8;
 * for a slot where mask 0x01 is set in both its flag and mask bytes, calls entry [kind] of the table
 * whose address is the scratchpad word at +0x60 when kind is below 0x80, else D_80089820[kind], with
 * the slot. */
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

/* Walks the 64 slots (0x48 bytes each) of D_800A3B40 with the cursor D_800988E4; for a slot where
 * mask 0x01 is set in both its flag and mask bytes and kind is below 0x80, calls entry [kind] of the
 * table whose address is the scratchpad word at +0x64, with the slot. */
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

/* Walks the 64 slots (0x48 bytes each) of D_800A3B40 with the cursor D_800988E4; for a slot where
 * mask 0x01 is set in both its flag and mask bytes and kind is 0x80 or more, calls D_80089858[kind]
 * with the slot. */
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

/* Walks the 16 slots (0x24 bytes each) of D_800A2D08 with the cursor D_800988F0; for a slot where
 * mask 0x01 is set in both its flag and mask bytes, calls entry [kind] of the table whose address is
 * the scratchpad word at +0x68, with the slot. */
void func_80017478(void) {
    /* PS1-layout: D_800A2D08 is 16 slots of 0x24 bytes, an ObjHdr at +0; the cursor D_800988F0 holds a slot's address */
    for (D_800988F0 = PS1_A(D_800A2D08); D_800988F0 < PS1_A(D_800A2D08) + 0x240; D_800988F0 += 0x24) {
        ObjHdr *r = PS1_P(ObjHdr, D_800988F0);

        if (r->flag & r->mask & 1) {
            PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)))[r->kind])(r);
        }
    }
}

/* Walks the 32 slots (0x50 bytes each) of D_800BF118 with the cursor D_80098924; for a slot where
 * mask 0x01 is set in both its flag and mask bytes, calls entry [kind] of the table whose address is
 * the scratchpad word at +0x6C, with the slot. */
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
