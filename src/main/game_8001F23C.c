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

/* The parts of Game_work (PS1-layout, 0x210 bytes) this file's routines touch (Stage_main_step, func_8001F5E4). */
typedef struct {
    u8 pad0[0x50];
    u8 mode;    /* 0x50: Game_work's mode byte (Stage_main_step: modes 5, 6 and 0xF leave b64/b65 alone) */
    u8 pad51[0x11];
    u16 frames; /* 0x62: counted up once per Stage_main_step */
    u8 b64;
    u8 b65;
    u8 pad66[0x2];
    s16 sound_bank;    /* 0x68 */
    s16 sound_entry;   /* 0x6A */
    u8 pad6C[0x4];
    s16 sound_last[3]; /* 0x70: the sound id last queued for each of func_8001F5E4's three settings */
    u8 pad76[0xFE];
    u32 tbl[16]; /* 0x174 */
    u8 pad1B4[0x5C];
} StepWork;
PS1_LAYOUT(StepWork, 0x210);
extern StepWork D_800C1B10; /* Game_work */

typedef void StepFn(void);
extern s8 Game_stage[]; /* one byte; incomplete array keeps absolute addressing */
extern u8 D_800C1B92[]; /* inside Game_work (+0x82) */
extern s16 D_800C1B7A[]; /* Game_work's sound_entry (+0x6A) by its own symbol, as func_8001F3C8 reads it */
extern u16 D_800896D4[]; /* per stage */
extern u32 D_800893BC[]; /* per stage: PS1 address of an s16 array (bank id, then one id per entry point) */
extern u32 D_80089714[]; /* per stage: PS1 code address of the stage's step */
void func_8001F740(void);
void func_80019F94(u16 arg0);
void func_800177CC(void *first, void *last);
void func_8001D888(s32 arg0);
void Stage_idx_hed_init(void);
void func_8003AD14(void);
void func_8001D928(s32 arg0);
void func_80017944(void);

/* MATCHING (m7-swfix18; was FUNCTIONAL): the sound-bank ids are Game_work fields (sound_bank, sound_entry), the last bank is read before the
 * stage's bank table, the table address is read again for the entry's id, the stage variable is the clear loop's counter and the mode byte is
 * copied into the id variable (the last two from a permuter run). Measured in place (temporary edits, `tools/diff.py Stage_main_step`): the old C
 * 23 differing lines, 388 vs 396 B; the fields and the table read twice 15 lines, 400 vs 396 B; the last bank read first 4 lines (the loop
 * counter's register); the loop on the stage variable alone 15 lines (s0/s1 swapped; no declaration order of the five locals changes it);
 * both: MATCH. */
/* The stage main step: run the stage's set-up, load its sound bank when it changed, call the stage's step, then count
 * the frame and clear the eight-word table in Game_work. */
s32 Stage_main_step(void) {
    s32 stage = Game_stage[0];
    s32 entry = D_800C1B61[0];
    s32 id, snd, last;
    u8 mode; /* the mode byte, read once for both tests (as s32 or u32: 15 differing lines, formlint) */
    StepWork *w = &D_800C1B10;

    func_8001F740();
    func_80019F94(D_800896D4[stage]);
    last = D_800C1B10.sound_bank;
    id = PS1_P(s16, D_800893BC[stage])[0];
    if (last != id) {
        D_800C1B10.sound_bank = id;
        func_800177CC(MEMMAP_PTR(STAGE_CLEAR_FIRST), MEMMAP_PTR(STAGE_CLEAR_LAST));
        Cd_enqueue_6(id);
        snd = PS1_P(s16, D_800893BC[stage])[entry + 1];
        D_800C1B10.sound_entry = snd;
        if (snd >= 0) {
            Cd_enqueue_6(snd);
        }
        func_8001D888(0);
        Stage_idx_hed_init();
        func_8003AD14();
    }
    PS1_FN(StepFn, D_80089714[stage])();
    func_8001D928(D_800C1B92[0] & 1);
    w->frames++;
    mode = w->mode;
    id = mode;
    if ((u32)(id - 5) >= 2 && (s8)mode != 0xF) {
        w->b65 = 1;
        w->b64 = 1;
    }
    for (stage = 7; stage >= 0; stage--) {
        w->tbl[stage] = 0;
    }
    func_80017944();
    return 0;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern s8 D_800C356C[]; /* beyond the gp window: an incomplete array only so the NON_MATCHING build links */
extern u8 D_800C4C48[];
extern u32 D_80089790[]; /* per stage: PS1 code address of the stage's step */
void func_8002EE90(s32 a, s32 b);
void func_80031AA4(void);
void func_8002CFA4(void);
void Hit_queues_reset(void);
void Nearobj_state_clear(void);
void func_800629E0(void);
void func_800179FC(void);

/* The stage main step of the second kind (as Stage_main_step, without the frame counters): unless D_800C356C is -1 it queues the stage's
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
    Hit_queues_reset();
    Nearobj_state_clear();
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

/* MATCHING (m7-swfix18; was FUNCTIONAL): the three ids last requested are Game_work fields (StepWork.sound_last, +0x70/+0x72/+0x74), not
 * objects of their own: cc1 keeps the address of the first in a register (lui/addiu, its load and the store through it) and reaches the
 * other two by lui each time only when all three are members of the one Game_work record. As three []-declared objects (D_800C1B80/82/84)
 * the C was 19 differing lines, 212 vs 224 B (cc1 put all three addresses in a register). */
/* Keeps three sound ids in step with the player's settings (the bytes at D_800B531A, D_800B531B (halved) and D_800B5322, the last only
 * from 2 on): when the id the setting selects differs from the one last requested, remembers it and queues it with Cd_enqueue_6. */
void func_8001F5E4(void) {
    s32 id;

    id = D_80089200[D_800B531A[0]];
    if (D_800C1B10.sound_last[0] != id) {
        D_800C1B10.sound_last[0] = id;
        Cd_enqueue_6(id);
    }
    id = D_80089204[(s8)D_800B531B[0] >> 1]; /* the setting is a signed byte read as u8 (without the (s8): 11 differing lines, 224 -> 216 B) */
    if (D_800C1B10.sound_last[1] != id) {
        D_800C1B10.sound_last[1] = id;
        Cd_enqueue_6(id);
    }
    if (D_800B5322[0] >= 2) {
        id = D_80089208[D_800B5322[0]];
        if (D_800C1B10.sound_last[2] != id) {
            D_800C1B10.sound_last[2] = id;
            Cd_enqueue_6(id);
        }
    }
}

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
 * permuter, docs/hard-ptrorder.md) stopped at 18 differing lines and 172 of 180 bytes: the original lays the 0x32 stores and the three arms (0x36, 0x34, 0x35,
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

extern s16 D_800981D0, D_800981D2;

/* Sets the halfwords D_800981D0 and D_800981D2 by the stage number D_800C1B62 (what they select is not known): D_800981D0 is 0x3C, except 0x3D in stage 0 once flag 6 is set and flag 0x59 is not (D_800981D2 is left alone there);
 * D_800981D2 is 0x3F for stage 1, 0x40 for 2 and 3, 0x41 for 4 and 5, 0x43 for 11 and 0x42 for every other stage. */
void func_8001F8DC(void) {
    switch (D_800C1B62[0]) {
    case 0:
        if (func_8001DA58(6) != 0 && func_8001DA58(0x59) == 0) {
            D_800981D0 = 0x3D;
        } else {
            D_800981D0 = 0x3C;
        }
        break;
    case 1:
        D_800981D0 = 0x3C;
        D_800981D2 = 0x3F;
        break;
    case 2:
    case 3:
        D_800981D0 = 0x3C;
        D_800981D2 = 0x40;
        break;
    case 4:
    case 5:
        D_800981D0 = 0x3C;
        D_800981D2 = 0x41;
        break;
    case 11:
        D_800981D0 = 0x3C;
        D_800981D2 = 0x43;
        break;
    default:
        D_800981D0 = 0x3C;
        D_800981D2 = 0x42;
        break;
    }
}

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

extern s16 D_800981EE, D_800981F2; /* two halfwords of the stage's table */
/* Picks two table values by the Game_work byte at +0x52 (signed): 0 stores 0x59 in the first and, by scenario flag 0x630, 0x61 or 0x5F in the second; 1 stores 0x5A in the
 * first; 2..5 0x5B; anything else (negative, 6 and up) 0x5C. */
void func_8001FA94(void) {
    switch (D_800C1B62[0]) {
    case 0:
        D_800981EE = 0x59;
        if (func_8001DA58(0x630) != 0) {
            D_800981F2 = 0x61;
        } else {
            D_800981F2 = 0x5F;
        }
        break;
    case 1:
        D_800981EE = 0x5A;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
        D_800981EE = 0x5B;
        break;
    default:
        D_800981EE = 0x5C;
        break;
    }
}

extern s8 D_800C1B62[]; /* inside Game_work (+0x52); unsized so it is not addressed through $gp */
extern u16 D_80098208, D_8009820A, D_8009820C, D_8009820E; /* four consecutive halfwords, set to the same value */
/* MATCHING (m7-swfix19; was FUNCTIONAL, 6 lines off): each branch stores its own constant four times, and cc1 merges the two tails of stores
 * into one (the value in v0). One value local stored once (a ?:, if/else or a switch) keeps the value in a0 instead: 6 differing lines. */
/* Sets the four halfwords to 0x67 while the Game_work byte at +0x52 is 6, else to 0x66. */
void func_8001FB24(ObjHdr *h) {
    if (D_800C1B62[0] == 6) {
        D_8009820E = 0x67;
        D_8009820C = 0x67;
        D_8009820A = 0x67;
        D_80098208 = 0x67;
    } else {
        D_8009820E = 0x66;
        D_8009820C = 0x66;
        D_8009820A = 0x66;
        D_80098208 = 0x66;
    }
}

extern s16 D_80098212;
/* Sets D_80098212 from the Game_work byte at +0x52 (signed, also read by the neighbouring setters of this group; the argument is unused): 0..5 gives 0x69, 6 and 7 give 0x6A, anything else (negative, 8 and up) 0x6B. */
void func_8001FB54(ObjHdr *h) {
    s32 value;

    switch (D_800C1B62[0]) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        value = 0x69;
        break;
    case 6:
    case 7:
        value = 0x6A;
        break;
    default:
        value = 0x6B;
        break;
    }
    D_80098212 = value;
}

extern s16 D_80098236;
/* Sets D_80098236 from the Game_work byte at +0x52 (signed, also read by the neighbouring setters of this group; the argument is unused): 0 and 1 give 0x76, 2..5 give 0x77, anything else 0x78. */
void func_8001FB8C(ObjHdr *h) {
    s32 value;

    switch (D_800C1B62[0]) {
    case 0:
    case 1:
        value = 0x76;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
        value = 0x77;
        break;
    default:
        value = 0x78;
        break;
    }
    D_80098236 = value;
}

extern s16 D_8009823A, D_8009823E, D_80098240; /* three consecutive halfwords of the stage's table */
/* Sets three table halfwords by the Game_work byte at +0x52 (signed) and the scenario flags 0x1C and 0x1B. With the byte 5: flag 0x1C stores 0x7A, 0x7C and -1 in the
 * three; else flag 0x1B stores -1 in all three; else the last two get 0x7A. Any other byte stores 0x7B in the last two and leaves the first. */
void func_8001FBC4(void) {
    s32 table_value;

    if (D_800C1B62[0] == 5) {
        if (func_8001DA58(0x1C) != 0) {
            D_8009823A = 0x7A;
            D_8009823E = 0x7C;
            D_80098240 = -1;
            return;
        }
        if (func_8001DA58(0x1B) != 0) {
            D_80098240 = -1;
            D_8009823E = -1;
            D_8009823A = -1;
            return;
        }
        table_value = 0x7A;
    } else {
        table_value = 0x7B;
    }
    D_80098240 = table_value;
    D_8009823E = table_value;
}

extern s16 D_8009824C;
/* Sets D_8009824C from the Game_work byte at +0x52 (signed, also read by the neighbouring setters of this group; the argument is unused): 1..3 give 0x82 while scene flag 0x30 is clear and 0x81
 * once it is set, anything else 0x81. The flag's answer goes into the result variable first (`value`), as in func_80019AA4: with a separate temporary the value takes another register. */
void func_8001FC50(ObjHdr *unused) {
    s32 c = D_800C1B62[0];
    s32 value;

    /* The expanded tests keep the original branch shape: `c > 0` for the outer test gives 3 differing lines (80 B against 84), `c > 0 && c < 4` flattened gives 7 lines (76 B). */
    if (c != 0 && c >= 0) {
        if (c < 4) {
            value = func_8001DA58(0x30);
            if (value == 0) {
                value = 0x82;
            } else {
                value = 0x81;
            }
        } else {
            value = 0x81;
        }
    } else {
        value = 0x81;
    }
    D_8009824C = value;
}

extern s16 D_8009825A;
/* Sets D_8009825A from the Game_work byte at +0x52 (signed, also read by the neighbouring setters of this group; the argument is unused): 0..4 give 0x85, 5 gives 0x86, anything else 0x87. */
void func_8001FCA4(ObjHdr *h) {
    s32 value;

    switch (D_800C1B62[0]) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        value = 0x85;
        break;
    case 5:
        value = 0x86;
        break;
    default:
        value = 0x87;
        break;
    }
    D_8009825A = value;
}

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

extern s16 D_8009827C, D_8009827E;
/* Sets D_8009827C and D_8009827E from the Game_work byte at +0x52 (signed, also read by the neighbouring setters of this group; the argument is unused): the first is 0x93 for 1 and 0x94 otherwise; the second is 0x95 for 0 and 1, 0x96 for 2..4, 0x97 otherwise. */
void func_8001FD3C(ObjHdr *h) {
    s32 value;

    if (D_800C1B62[0] == 1) {
        D_8009827C = 0x93;
    } else {
        D_8009827C = 0x94;
    }
    switch (D_800C1B62[0]) {
    case 0:
    case 1:
        value = 0x95;
        break;
    case 2:
    case 3:
    case 4:
        value = 0x96;
        break;
    default:
        value = 0x97;
        break;
    }
    D_8009827E = value;
}

extern s16 D_8009828C, D_8009828E;
/* Sets D_8009828C and D_8009828E from the Game_work byte at +0x52 (signed, also read by the neighbouring setters of this group; the argument is unused): the first is 0x9D for 1 and 0x9E otherwise; the second is 0x9F for 0 and 1, 0xA0 for 2..4, 0xA1 otherwise. */
void func_8001FD90(ObjHdr *h) {
    s32 value;

    if (D_800C1B62[0] == 1) {
        D_8009828C = 0x9D;
    } else {
        D_8009828C = 0x9E;
    }
    switch (D_800C1B62[0]) {
    case 0:
    case 1:
        value = 0x9F;
        break;
    case 2:
    case 3:
    case 4:
        value = 0xA0;
        break;
    default:
        value = 0xA1;
        break;
    }
    D_8009828E = value;
}

extern s16 D_800982FA, D_800982FC, D_800982FE;
/* Sets D_800982FA, D_800982FC and D_800982FE from the Game_work byte at +0x52 (signed, also read by the neighbouring setters of this group; the argument is unused): 0..3 store 0xC3 in all three, 4 and 11 store 0xC4, any other value stores nothing. */
void func_8001FDE4(ObjHdr *h) {
    s32 value;

    switch (D_800C1B62[0]) {
    case 0:
    case 1:
    case 2:
    case 3:
        value = 0xC3;
        break;
    case 4:
    case 11:
        value = 0xC4;
        break;
    default:
        return;
    }
    D_800982FE = value;
    D_800982FC = value;
    D_800982FA = value;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: written from the asm (every load and store in its order, the labels as gotos); equivalence test: src/pc/functest/func_8001FE38.c. Not attempted for a
 * match (1,348 bytes, a jump-table switch twice: docs/hard-ptrorder.md). The debug-text formatter: unless the debug text is switched off (D_80098A58 bit 0x400000, D_80098824,
 * or D_800987D4 set and different from D_800987DC) and the buffer is not full (the cursor D_8009893C below D_800BEF88), it appends to the buffer a record of
 * four header bytes taken from arg0 (bit 8, the low byte, bits 9..16, bits 17..19), then fmt formatted, then a 0 byte. In the format: `%` [flag - + space 0]
 * [width digits or *] [l] then b c d i o s u x X (numbers through func_800207F8, which writes at the cursor and returns the length), `%%`, `$$` (a `$`) and `$A`..`$d`
 * (the letter +0x3E, so 0x7F..0x9A); any other `$` is dropped. */
extern s32 D_80098A58[];
extern s32 D_80098824[];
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

    if ((D_80098A58[0] & 0x400000) != 0 || D_80098824[0] != 0) {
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
