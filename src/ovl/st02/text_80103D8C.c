#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "stgmove.h"
#include "actoranim.h"
#include "psyq/libc.h"
#include "scene.h"
#include "plwork.h"
#include "psyq/libgte.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
void func_80105250(StgRec *);
void func_80104F9C(StgRec *);
void func_80104F1C(StgRec *);
void func_801048C0(StgRec *);
void func_80104264(StgRec *);
void func_801042A0(StgRec *arg0);
void func_80104184(StgRec *);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80031988(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 D_801067A4[];
extern u8 D_80106844[];
extern u8 D_80106864[];
extern u8 D_80106868[];
extern u8 D_8010688C[];
extern u8 D_801068A8[];
void func_80100048(void);
void func_8001DA8C(u32 arg0);
extern u8 D_800989FC;
void func_80100204(void);
s32 Sce_flag_test(u32 arg0);
void func_8001DDE4(s32 arg0);
extern u8 D_80106C28[];
void func_80100238(void);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C3570;
extern u8 D_800C3571;
void func_801002C8(s8 arg0);
extern u32 D_8010A5D4;
extern s8 D_800BBB00;
extern s8 D_800BBAC8;
extern s8 D_800BBA90;
extern s8 D_8010A5E4;
extern s8 D_8010A5E8;
extern s8 D_8010A5EC;
extern s8 D_8010A5F0;
extern s8 D_8010A5F4;
void func_80100450(StgHdlRec *h);
void func_8010068C(void);
void func_80100828(StgHdlRec *arg0);
void func_80100830(StgHdlRec *h);
void func_8010086C(StgHdlRec *arg0);
void func_80100874(StgHdlRec *h);
void func_801008D8(StgHdlRec *h);
void func_80100914(StgHdlRec *h);
void func_80100950(StgRec *arg0);
extern s16 D_800BBAB0;
void func_80100970(StgHdlRec *h);
void func_801009D4(StgHdlRec *h);
void func_801009F4(StgHdlRec *h);
void func_80100E74(StgHdlRec *h);
extern s8 D_800BBB38;
extern s8 D_800BBC18;
void func_80100EA4(StgHdlRec *h);
StgFx *func_80105724(u32, s32, s32, s32, u8);
void func_80100EE4(StgHdlRec *h);
void func_80100F80(StgHdlRec *arg0);
extern s16 D_800BBC02;
void func_801010D4(StgHdlRec *h);
extern u16 D_800BBC00;
void func_80101240(StgHdlRec *h);
void func_801012A0(StgHdlRec *h);
void func_8002EE90(s32 a, s32 b);
u8 * func_80104448(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag);
void func_801012E8(StgHdlRec *h);
void func_801014BC(StgHdlRec *h);
extern s8 D_800BBC50;
extern s8 D_800BBC88;
void func_80101588(StgHdlRec *h);
extern s8 D_8010A5E0;
void func_80101800(StgHdlRec *h);
void func_8010189C(StgHdlRec *h);
void func_801019DC(StgHdlRec *h);
void func_80101C80(StgHdlRec *arg0);
void func_8002F9C4(u8 *arg0, u8 *arg1);
typedef void RegisterFn3(u8 *, u8 *, s32); /* func_8002F9C4 as func_80103F08 calls it, with a third argument */
void func_80101FD8(StgRec *arg0);
void func_80030150(s32 *, s16 *);
void func_800334C4(s32);
void func_80102040(StgRec *arg0);
void func_80102080(StgRec *r);
void func_801021D0(StgRec *arg0);
extern u32 D_801074C0[];
void func_801021D8(StgRec *arg0);
void func_80102244(StgRec *arg0);
void func_80102270(StgRec *arg0);
extern u32 D_801074CC[];
void func_80102278(StgRec *arg0);
void func_801022CC(StgRec *arg0);
void func_801022F0(StgRec *arg0);
void func_80102330(StgRec *arg0);
extern u32 D_801074D8[];
void func_80102338(StgRec *arg0);
void func_80102394(StgRec *arg0);
void func_801023C0(StgRec *arg0);
void func_801023F4(StgRec *arg0);
void func_80102450(StgRec *);
void func_80102514(StgRec *arg0);
void func_80105C28(StgRec *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80102538(StgRec *arg0);
void func_8010262C(StgRec *arg0);
void func_801026E0(StgRec *arg0);
extern u32 D_801074F4[];
void func_801026E8(StgRec *arg0);
s32 rsin(s32);
void func_801027A8(StgRec *arg0);
extern u32 D_80107504[];
void func_80102830(StgRec *arg0);
void func_80102914(StgRec *arg0);
void func_80102970(StgRec *h);
extern u32 D_80107520[];
void func_80102990(ObjHdr *h);
void func_80102DDC(StgRec *arg0);
void func_80102E1C(StgRec *arg0);
void func_80102EA4(StgRec *arg0);
void func_80102ED4(StgRec *r);
void func_80102F14(StgRec *arg0);
extern u32 D_801076FC[];
void func_80102F1C(StgRec *arg0);
void func_80102F58(StgRec *arg0);
void func_80102FA4(StgRec *arg0);
void func_80102FF0(StgRec *arg0);
void func_8010303C(StgRec *arg0);
void func_80103088(StgRec *arg0);
void func_801030D4(StgRec *arg0);
void func_80103120(StgRec *arg0);
void func_8010316C(StgRec *arg0);
void func_801031B8(StgRec *arg0);
void func_801031F8(StgRec *arg0);
void func_80103230(StgRec *arg0);
void func_80103274(StgRec *arg0);
extern u32 D_80107710[];
void func_8010327C(StgRec *arg0);
extern u32 D_80107720[];
void func_801032B8(StgRec *arg0);
void func_80102C44(StgRec *a);
void func_80103320(ObjHdr *h);
void func_80103360(ObjHdr *h);
void func_80103788(StgRec *arg0);
void func_801037D4(StgRec *arg0);
void func_80103818(StgRec *arg0);
void func_80103850(StgRec *arg0);
void func_8010388C(StgRec *);
void func_80103894(StgRec *arg0);
void func_801038E0(StgRec *arg0);
void func_80103934(StgRec *arg0);
void func_80103988(StgRec *arg0);
extern u32 D_80107994[];
void func_80103990(StgRec *arg0);
void func_801039CC(StgRec *arg0);
void func_80103A74(StgRec *arg0);
extern u32 D_801079A0[];
void func_80103A7C(StgRec *arg0);
void func_80103AB8(StgRec *arg0);
void func_80103B04(StgRec *arg0);
void func_80103B50(StgRec *arg0);
void func_80103B9C(StgRec *arg0);
void func_80103BE8(StgRec *h);
void func_80103C28(StgRec *arg0);
void func_80103C58(StgRec *arg0);
void func_80103C98(StgRec *arg0);
extern u32 D_801079AC[];
void func_80103CA0(StgRec *arg0);
extern u32 D_801079BC[];
void func_80103CDC(StgRec *arg0);
void func_80032488(void *rec);
void func_801035F4(StgRec *a);
void func_80103704(StgRec *h);
void func_80103D8C(StgRec *);
void func_80103D18(ObjHdr *h);
extern u32 D_800C4C7C; /* the address of a stage-object record (PS1_P) */
extern s16 D_801079E4[];
extern s16 D_80107A26[];
extern s16 D_80107A6C[];

/* Updates the record at D_800C4C7C from the source animation byte fAC and frame at f98.
 * Writes f58 and the f0C enable byte; the target subsystem is unknown. */
void func_80103D8C(StgRec *rec) {
    StgRec *target = PS1_P(StgRec, D_800C4C7C);
    u32 frame;
    s16 *samples; /* shared by case 3 and case 7: taking case 3's address through it keeps case 7's index and table in the original registers (plain form differs by 6 listing lines) */
    s32 sample; /* a signed local: the load is lh, and a direct -table[i] store compiles to lhu */

    target->f0C = 1;
    /* NEEDED: caching the f98 address changes 58 lines (380 -> 340 B); each arm reads the source frame. */
    switch ((u8)rec->fAC) {
    case 0:
        return;
    case 1:
        sample = D_801079E4[*PS1_P(u8, rec->f98)];
        target->f58 = -sample;
        return;
    case 2: /* the same body as case 1, kept as its own arm: merging the labels changes 56 listing lines */
        sample = D_801079E4[*PS1_P(u8, rec->f98)];
        target->f58 = -sample;
        return;
    case 3: /* as case 1 and 2, through the shared samples pointer */
        samples = &D_801079E4[*PS1_P(u8, rec->f98)];
        sample = *samples;
        target->f58 = -sample;
        return;
    case 4:
        sample = D_80107A26[*PS1_P(u8, rec->f98)];
        target->f58 = -sample;
        return;
    case 5:
        target->f58 = 0x13E;
        return;
    case 6:
        target->f58 = -0x3F;
        return;
    case 7:
        frame = *PS1_P(u8, rec->f98);
        samples = D_80107A6C;
        if (frame < 0x1F) {
            sample = samples[frame];
            target->f58 = -sample;
            return;
        }
        target->f0C = 0;
        target->f58 -= 0x11C;
        return;
    case 8:
        target->f58 = -0x13E;
        return;
    case 9:
        target->f58 = -0x13E;
        if (*PS1_P(u8, rec->f98) >= 0x12) {
            target->f0C = 0;
        }
        return;
    default:
        return;
    }
}

/* Registers the record (func_8002F9C4), sets f158 = 0x02000200 and the word at +0x15C = 0x42100200 and advances f08. */
#ifdef NON_MATCHING
void func_80103F08(StgRec *rec) {
    /* The original passes a third argument (a2 = 0) that func_8002F9C4 ignores. The PS1 build keeps that call for the match (through a three-parameter type);
     * the PC build makes the compatible two-argument call through the hook. */
#ifdef VERSION_PC
    PC_HOOK(stage_entry_register, rec);
#else
    PS1_FN(RegisterFn3, PS1_FN_ADDR(func_8002F9C4))((u8 *)rec, NULL, 0);
#endif
    rec->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)rec + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C (0x200) and f15E (0x4210) */
    rec->f08 += 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text_80103D8C", func_80103F08);
#endif

void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80030150(s32 *fix, s16 *pos);

/* First motion phase selected by D_80107AAC: starts sequence 1, waits 30 ticks,
 * then selects phase 1. Updates the sequence and converts fixed position to halfwords; object identity is unknown. */
void func_80103F5C(StgRec *rec) {
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 1, 0);
        rec->f0C = 0;
        rec->state++;
    } else {
        rec->f0C++;
        if (rec->f0C == 0x1E) {
            rec->f09 = 1;
            rec->state = 0;
        }
        func_80032488(rec);
    }
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
}

/* Second motion phase selected by D_80107AAC: starts sequence 2 and returns to phase 0
 * at frame 0x47. Updates the sequence and position; object identity is unknown. */
void func_80103FEC(StgRec *rec) {
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 2, 0);
        rec->state++;
    } else {
        func_80032488(rec);
        if (*PS1_P(u8, rec->f98) == 0x47) {
            rec->f09 = 0;
            rec->state = 0;
        }
    }
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
}

/* Motion phase selected by D_80107AAC: converts position, starts sequence 3 once,
 * then updates it through func_80032488. The object identity is unknown. */
void func_80104070(StgRec *rec) {
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from +0x1C, three halfwords at +0x14 */
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 3, 0);
        rec->f0C = 0;
        rec->state += 1;
        return;
    }
    func_80032488(rec);
}

extern u32 D_80107AAC[];

/* Dispatches the motion phase in f09 through D_80107AAC for func_80104114.
 * The table owner is not identified, so the function keeps its address name. */
void func_801040D8(StgRec *obj) {
    PS1_FN(StgFn, D_80107AAC[obj->f09])(obj);
}

void func_80103F08(StgRec *arg0);
/* Initializes the motion record through func_80103F08 on f08 == 0; otherwise
 * dispatches its f09 phase. Called by func_80104154; the object identity is unknown. */
void func_80104114(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80103F08((StgRec *)h);
        return;
    }
    func_801040D8((StgRec *)h);
}

void func_80104114(ObjHdr *h);

/* Runs func_80104114 only for subtype f03 == 0. The subtype gate alone does not
 * identify the object subsystem, so the address name is retained. */
void func_80104154(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f03 == 0) {
        func_80104114(h);
    }
}

/* Steps a child from func_801042A0: fades its grey intensity, changes size and y,
 * and ends it when the countdown expires or the parent enters state 2. The effect identity is unknown. */
void func_80104184(StgRec *rec) {
    StgRec *parent = PS1_P(StgRec, rec->f2C);
    s32 intensity;

    rec->f0D--;
    if (rec->f0D == 0 || parent->f08 == 2) {
        rec->f0D = 0;
        rec->f08++;
    }
    intensity = rec->f0D;
    *(s32 *)((u8 *)rec + 0x18) = intensity + ((u32)intensity << 8) + ((u32)intensity << 16) + 0x2E000000; /* PS1-layout */
    /* (s8) kept: without it 5 differing lines (140 -> 132 B) (formlint) */
    *(u16 *)((u8 *)rec + 0x24) += (s8)rec->f0F; /* PS1-layout: child size halfword */
    *(u16 *)((u8 *)rec + 0x1E) += rec->f28; /* PS1-layout: child y halfword */
}

/* Begins a child from func_801042A0 by setting mask 0x02 and advancing f08,
 * then runs its fade step. The effect identity is unknown. */
void func_80104210(StgRec *rec) {
    rec->f00 |= 2;
    rec->f08++;
    func_80104184(rec);
}

/* Hands the record `rec` back to the 0x48-byte record pool at D_800A3B40: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80104244(StgRec *rec) {
    func_80031988((u8 *)rec);
}

extern u32 D_80107AB8[];

/* Runs the state handler of a stage record: calls the function that the table D_80107AB8 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80104264(StgRec *obj) {
    PS1_FN(StgFn, D_80107AB8[obj->f08])(obj);
}

/* Every eighth tick allocates a child, copies emitter parameters and randomized x/z offsets,
 * then advances it by the saved step count. Called by func_801043E8 and func_80104448; effect identity is unknown. */
void func_801042A0(StgRec *emitter) {
    u8 *child;
    s32 step;
    s32 spread_z;

    if (++emitter->f0B == 8) {
        child = func_80031618();
        if (child != NULL) {
            child[0] = 1; /* PS1-layout: effect record field */
            child[3] = 1; /* PS1-layout: effect record field */
            child[6] = emitter->f06; /* PS1-layout: effect record field */
            child[0xC] = 0; /* PS1-layout: effect record field */
            child[0xD] = (rand() & 7) * 2 + 0x40; /* PS1-layout: effect record field */
            *(u16 *)(child + 0x1C) = *(u16 *)((u8 *)emitter + 0x1C) + (rand() & 0xF); /* PS1-layout: effect record field */
            *(u16 *)(child + 0x1E) = *(u16 *)((u8 *)emitter + 0x1E); /* PS1-layout: effect record field */
            spread_z = rand() & 0xF;
            *(u16 *)(child + 0x20) = *(u16 *)((u8 *)emitter + 0x20) + spread_z; /* PS1-layout: effect record field */
            *(u32 *)(child + 0x14) = 0x3D48004E; /* PS1-layout: effect record field */
            child[0x22] = (rand() & 3) * 0x20 + 0x20; /* PS1-layout: effect record field */
            child[0x23] = 0; /* PS1-layout: effect record field */
            /* (s8) kept: without it 2 differing lines (328 -> 320 B) (formlint) */
            *(u16 *)(child + 0x24) = (s8)emitter->f0E; /* PS1-layout: effect record field */
            child[0xF] = emitter->f0F; /* PS1-layout: effect record field */
            *(u32 *)(child + 0x28) = emitter->f28; /* PS1-layout: effect record field */
            *(u32 *)(child + 0x2C) = PS1_A(emitter); /* PS1-layout: effect record field */
            for (step = 0; step < *(u16 *)((u8 *)emitter + 0x26); step++) { /* PS1-layout: effect record field */
                func_80104264((StgRec *)child);
            }
            *(u16 *)((u8 *)emitter + 0x26) = 0; /* PS1-layout: effect record field */
            emitter->f0B = rand() & 3;
        }
    }
}

/* Object-loop slot 0x64: steps subtype-1 children, emits children for other live records,
 * or releases a state-2 emitter through func_80031988. The visible effect identity is unknown. */
void func_801043E8(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        func_80104264((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        func_801042A0((StgRec *)h);
        return;
    }
    func_80031988((u8 *)h);
}

u8 *func_80031618(void);
/* Allocates an emitter at pos, stores child initial size, growth and vertical step and mask 0x20,
 * then warms it up through func_801042A0. Returns NULL when full; scene-pair setup uses it, but effect identity is unknown. */
u8 *func_80104448(u16 *pos, u8 initial_size, u8 size_step, s16 warmup_ticks, u32 vertical_step, u8 draw_flag) {
    u8 *emitter = func_80031618();
    s32 tick;

    if (emitter != NULL) {
        emitter[0] = 1; /* PS1-layout: effect record field */
        emitter[2] = 0; /* PS1-layout: effect record field */
        emitter[3] = 0; /* PS1-layout: effect record field */
        emitter[0xC] = 0; /* PS1-layout: effect record field */
        emitter[0xE] = initial_size; /* PS1-layout: effect record field */
        emitter[0xF] = size_step; /* PS1-layout: effect record field */
        *(u16 *)(emitter + 0x1C) = pos[0]; /* PS1-layout */
        *(u16 *)(emitter + 0x1E) = pos[1]; /* PS1-layout: effect record field */
        *(u16 *)(emitter + 0x20) = pos[2]; /* PS1-layout: effect record field */
        *(u16 *)(emitter + 0x26) = warmup_ticks; /* PS1-layout: effect record field */
        if (draw_flag != 0) {
            emitter[6] |= 0x20; /* PS1-layout: effect record field */
        } else {
            emitter[6] &= 0xDF; /* PS1-layout: effect record field */
        }
        *(u32 *)(emitter + 0x28) = vertical_step; /* PS1-layout: effect record field */
        for (tick = 0; tick < warmup_ticks; tick++) {
            func_801042A0((StgRec *)emitter);
        }
    }
    return emitter;
}

/* A table of ten 8-byte entries (PS1-layout); the word stores below name the words by their own symbols, as the original references them. */
extern u8 D_8010A628[0x50];
extern u32 D_8010A62C;
extern u32 D_8010A630;
extern u32 D_8010A634;
extern u32 D_8010A638;
extern u32 D_8010A63C;
extern u32 D_8010A640;
extern u32 D_8010A644;
extern u32 D_8010A648;
extern u32 D_8010A64C;
extern u32 D_8010A650;
extern u32 D_8010A654;
extern u32 D_8010A658;
extern u32 D_8010A65C;
extern u32 D_8010A660;
extern u32 D_8010A664;

/* Initializes the ten glow entries at D_8010A628 and advances the record state.
 * Called once by func_80104870 before the glow drawing phase. */
void Stg_glow_init(StgRec *rec) {
    s32 offset;

    for (offset = 0x48; offset >= 0; offset -= 8) {
        D_8010A628[offset] = 0;
    }
    *(u32 *)D_8010A628 = 0x500201; /* PS1-layout */
    D_8010A62C = 0x20204028;
    D_8010A630 = 0x1E0101;
    D_8010A634 = 0x28283808;
    D_8010A638 = 0xFFEC0101;
    D_8010A63C = 0x10101004;
    D_8010A640 = 0xFFE20201;
    D_8010A644 = 0x38383808;
    D_8010A648 = 0xFFCE0101;
    D_8010A64C = 0x4040400A;
    D_8010A650 = 0xFF9C0201;
    D_8010A654 = 0x20203012;
    D_8010A658 = 0xFF7E0101;
    D_8010A65C = 0x1010101A;
    D_8010A660 = 0xFF6A0201;
    D_8010A664 = 0x28282824;
    rec->f08 += 1;
}

/* One of the ten 8-byte glow entries at D_8010A628 (PS1-layout). */
typedef struct {
    u8 on;
    u8 tile;
    s16 scale;
    u8 size;
    u8 r, g, b;
} StgGlowEnt;
void func_8010469C(StgRec *);

extern u32 D_80098934[];

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table entry at 0x78. */
typedef struct {
    u8 pad0[0x78];
    u32 ot;
} StgBurstDB;

/* Draws active D_8010A628 glow entries while f0D is set, using scaled record x/y,
 * entry colour/size/tile, SCRATCHPAD(0x70) primitives and the display-buffer ordering table.
 * Proposed name: Stg_glow_draw (FUNCTIONAL; fixture st02_func_8010469C). */
#ifdef NON_MATCHING
/* FUNCTIONAL: device-free best form, 7 lines off (468 B, the symbol is 468 B); the original loads the D_80098934 pointer and the prim tag before the clut/tpage stores, which only an early-read local reproduces (docs/hard-m7-stageasm19.md). Its equivalence test is functest st02_func_8010469C. */
void func_8010469C(StgRec *object) {
    StgFx *fx = (StgFx *)object;
    s32 i;
    StgGlowEnt *entry;
    u32 *prim_ptr;
    POLY_FT4 *quad;
    s32 x;
    s32 y;
    s32 scale;
    s32 center_x;
    s32 center_y;
    s32 u;
    u32 *ot;

    if (object->f0D != 0) {
        i = 0;
        entry = (StgGlowEnt *)D_8010A628; /* PS1-layout */
        do {
            if (entry->on != 0) {
                scale = entry->scale;
                center_x = ((fx->f1C - 0xA0) * scale) / 100 + 0xA0;
                center_y = (fx->f1E - 0x78) * scale / 100 + 0x78;
                prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
                quad = PS1_P(POLY_FT4, *prim_ptr);
                *prim_ptr = PS1_A(quad + 1);
                setlen(quad, 9);
                quad->code = 0x2E;
                quad->r0 = entry->r;
                quad->g0 = entry->g;
                quad->b0 = entry->b;
                x = center_x - entry->size;
                quad->x0 = quad->x2 = x;
                quad->x1 = quad->x3 = x + entry->size * 2;
                y = center_y - entry->size;
                quad->y0 = quad->y1 = y;
                quad->y2 = quad->y3 = y + entry->size * 2;
                u = (u32)entry->tile << 6;
                quad->u0 = quad->u2 = u + 0x40;
                quad->u1 = quad->u3 = u + 0x7F;
                quad->v0 = quad->v1 = 0xC0;
                quad->v2 = quad->v3 = 0xFF;
                quad->tpage = 0x3B;
                quad->clut = 0x7F48;
                ot = &PS1_P(StgBurstDB, D_80098934[0])->ot;
                addPrim(ot, quad);
            }
            entry++;
            i++;
        } while (i < 10);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text_80103D8C", func_8010469C);
#endif

void Stg_glow_init(StgRec *);

/* Object-loop handler for the glow: while f0D is set, initializes the table once,
 * then draws it through func_8010469C. Proposed name: Stg_glow_update; main calls this slot outside the pool. */
void func_80104870(ObjHdr *h) {
    if (((StgRec *)h)->f0D != 0) {
        if (((StgRec *)h)->f08 == 0) {
            Stg_glow_init((StgRec *)h);
        } else {
            func_8010469C((StgRec *)h);
        }
    }
}

/* Steps a detached kind-6 child: integrates radius and angle, rotates its offset by yaw,
 * and adds the parent position; releases a negative radius. Proposed name: Stg_fx_orbit_step (copies outside pool). */
void func_801048C0(StgRec *rec) {
    StgMove *motion = (StgMove *)rec;
    StgFx *fx = (StgFx *)rec;
    s32 yaw_matrix[8]; /* the MATRIX, built by word stores like func_80104FF8's */
    SVECTOR local_offset;
    SVECTOR world_offset;
    s32 radial_velocity;
    s32 sine_product;
    s32 yaw;
    s32 angular_step;

    radial_velocity = motion->fix2.y - 0x147A;
    rec->f34 += 0x8000;
    motion->fix2.y = radial_velocity;
    motion->pos2.y += radial_velocity >> 16;
    angular_step = motion->fix2.x >> 16;
    motion->pos2.x = (motion->pos2.x + angular_step) & 0xFFF;
    if (motion->pos2.y < 0) {
        func_80031988((u8 *)rec);
        return;
    }
    local_offset.vx = (rcos(motion->pos2.x) * motion->pos2.y) >> 12;
    sine_product = rsin(motion->pos2.x) * motion->pos2.y;
    local_offset.vz = 0;
    yaw_matrix[1] = 0;
    yaw_matrix[3] = 0;
    yaw_matrix[5] = 0;
    yaw_matrix[6] = 0;
    yaw_matrix[7] = 0;
    yaw_matrix[2] = 0x1000;
    yaw_matrix[4] = 0x1000;
    local_offset.vy = sine_product >> 12;
    yaw = motion->pos2.z;
    yaw_matrix[0] = 0x1000;
    RotMatrixY(yaw, (MATRIX *)yaw_matrix);
    ApplyMatrixSV((MATRIX *)yaw_matrix, &local_offset, &world_offset);
    /* the parent address is read again for each halfword: caching it local_offset a local changes 4 listing lines */
    fx->f1C = PS1_P(StgFx, rec->f28)->f1C + world_offset.vx;
    fx->f1E = PS1_P(StgFx, rec->f28)->f1E + world_offset.vy;
    fx->f20 = PS1_P(StgFx, rec->f28)->f20 + world_offset.vz;
}

/* Sets mask 0x02 on a detached kind-6 child once, then runs its orbit step.
 * Proposed name: Stg_fx_orbit_update; family copies outside the pool require coordinated naming. */
void func_80104A04(StgRec *rec) {
    if (rec->f08 == 0) {
        rec->f00 |= 2;
        rec->f08++;
    }
    func_801048C0(rec);
}

extern s8 Game_stage;

/* Initializes the kind-6 trail source: stage-selected texture, grey colour, frame and
 * motion accumulators. Called by func_80104CCC; proposed name: Stg_fx_trail_init (copies outside pool). */
void func_80104A4C(StgFx *fx) {
    fx->f0E = 0;
    fx->kind |= 2;
    if (Game_stage == 0x16) {
        fx->f14 = 0x3CC80027;
    } else {
        fx->f14 = 0x3C880026;
    }
    fx->f18 = 0x2E808080;
    *(u32 *)&fx->f38 = 0xA0000; /* PS1-layout: the word at 0x38 of the StgPos */
    fx->f26 = 0;
    fx->f34 = 0;
    *(u32 *)((u8 *)fx + 0x3C) = 0xFFFF0000; /* PS1-layout: the word at 0x3C, the second half of f38 */
    fx->f08++;
}

extern u8 D_80107AC4[];
extern u8 D_80107AC5[];

/* Follows the parent with a yaw-rotated offset, advances the four-frame texture and
 * emits a detached child every fourth call. Proposed name: Stg_fx_trail_step (copies outside pool). */
void func_80104AB8(StgFx *fx) {
    s32 yaw_mtx[8];
    SVECTOR local_offset;
    SVECTOR world_offset;
    StgRec *parent;
    u16 yaw; /* narrow: widening it to u32/s32 changes 7 lines and shrinks the function from 532 to 528 bytes (the yaw is read, passed as s16 and stored as a halfword) */
    s32 child_angle;
    s16 child_radius; /* narrow: an s32 local changes 4 lines (the second rand's mask and add are scheduled later) */

    parent = PS1_P(StgRec, fx->f28);
    yaw = parent->f56;
    local_offset.vx = *(u16 *)((u8 *)fx + 0x2C); /* PS1-layout */
    local_offset.vy = *(u16 *)((u8 *)fx + 0x2E); /* PS1-layout */
    yaw_mtx[0] = 0x1000;
    local_offset.vz = *(u16 *)((u8 *)fx + 0x30); /* PS1-layout */
    yaw_mtx[1] = 0;
    yaw_mtx[2] = 0x1000;
    yaw_mtx[3] = 0;
    yaw_mtx[4] = 0x1000;
    yaw_mtx[5] = 0;
    yaw_mtx[6] = 0;
    yaw_mtx[7] = 0;
    RotMatrixY((s16)yaw, (MATRIX *)yaw_mtx);
    ApplyMatrixSV((MATRIX *)yaw_mtx, &local_offset, &world_offset);
    fx->f1C = ((s32)parent->f1C >> 16) + (u16)world_offset.vx;
    fx->f1E = ((s32)parent->f20 >> 16) + (u16)world_offset.vy;
    fx->f20 = ((s32)parent->f24 >> 16) + (u16)world_offset.vz;
    if ((s32)fx->f34 <= 0x8FFFFF) {
        fx->f34 = fx->f34 + 0x170A3;
        *(s32 *)((u8 *)fx + 0x38) = *(s32 *)((u8 *)fx + 0x38) + 0x8000; /* PS1-layout */
        *(s32 *)((u8 *)fx + 0x3C) = *(s32 *)((u8 *)fx + 0x3C) - 0x147A; /* PS1-layout */
    }
    fx->f26 = (fx->f26 + 1) & 3; /* f26 is reread below (not cached local_offset a local): caching it changes 10 lines and shrinks the function from 532 to 524 bytes */
    fx->f24 = (s32)fx->f34 >> 16;
    fx->f22 = D_80107AC4[fx->f26 * 4];
    fx->f23 = D_80107AC5[fx->f26 * 4];
    fx->f0E++;
    if ((s8)fx->f0E == 4) {
        StgFx *child = (StgFx *)func_80031618();
        if (child != NULL) {
            child->kind = 1;
            child->f2 = 6;
            child->f3 = 0;
            child->f0C = 6;
            child->f0D = 1;
            child_angle = rand() & 0xFFF;
            child_radius = (rand() & 0x1F) + 0x64;
            child->f14 = 0x3C48002E;
            child->f24 = 0x12;
            child->f22 = 0x80;
            child->f18 = 0x2E202020;
            child->f23 = 0xA0;
            child->f28 = (s32)PS1_A(fx);
            *(u16 *)((u8 *)child + 0x2C) = child_angle; /* PS1-layout */
            *(u16 *)((u8 *)child + 0x2E) = child_radius; /* PS1-layout */
            *(u16 *)((u8 *)child + 0x30) = yaw; /* PS1-layout */
            *(s32 *)((u8 *)child + 0x34) = *(s32 *)((u8 *)fx + 0x38); /* PS1-layout */
            *(s32 *)((u8 *)child + 0x38) = *(s32 *)((u8 *)fx + 0x3C); /* PS1-layout */
        }
        fx->f0E = 0;
    }
}

/* For source records, initializes and steps the trail; for detached records, runs the orbit update.
 * Proposed name: Stg_fx_trail_update; copies outside the pool require coordinated naming. */
void func_80104CCC(StgRec *rec) {
    if (rec->f0D == 0) {
        if (rec->f08 == 0) {
            func_80104A4C((StgFx *)rec);
        }
        func_80104AB8((StgFx *)rec);
        return;
    }
    func_80104A04(rec);
}

/* Initializes stage-selected texture, grey colour and frame zero for func_80104EC8.
 * Proposed name: Stg_fx_parent_sprite_init (copies outside pool). */
void func_80104D30(StgFx *fx) {
    fx->kind |= 2;
    if (Game_stage == 0x16) {
        fx->f14 = 0x3CC80027;
    } else {
        fx->f14 = 0x3C880026;
    }
    fx->f18 = 0x2E808080;
    fx->f26 = 0;
    fx->f08++;
}

/* One frame of the 4-entry sprite table at D_80107AD4 (4 bytes each, PS1-layout), as func_80104D88 copies it into the effect: two bytes and a halfword. */
typedef struct {
    u8 f0;
    u8 f1;
    u16 f2;
} StgFxFrame;
PS1_LAYOUT(StgFxFrame, 4);
extern StgFxFrame D_80107AD4[4];

/* Places a kind-6 sprite at its parent plus a yaw-rotated offset, then advances the
 * four-frame D_80107AD4 texture cycle. Proposed name: Stg_fx_parent_sprite_step (copies outside pool). */
void func_80104D88(StgRec *rec) {
    s32 yaw_matrix[8]; /* the MATRIX, built by word stores: matching (see func_80104FF8) */
    SVECTOR local_offset;
    SVECTOR world_offset;
    StgMove *parent;
    s32 yaw;

    parent = PS1_P(StgMove, ((StgFx *)rec)->f28);
    yaw = *(u16 *)&parent->rot.y; /* read as a halfword (lhu) and narrowed again at the call */
    local_offset.vx = ((StgMove *)rec)->pos2.x;
    local_offset.vy = ((StgMove *)rec)->pos2.y;
    yaw_matrix[0] = 0x1000;
    local_offset.vz = ((StgMove *)rec)->pos2.z;
    yaw_matrix[1] = 0;
    yaw_matrix[2] = 0x1000;
    yaw_matrix[3] = 0;
    yaw_matrix[4] = 0x1000;
    yaw_matrix[5] = 0;
    yaw_matrix[6] = 0;
    yaw_matrix[7] = 0;
    RotMatrixY((s16)yaw, (MATRIX *)yaw_matrix);
    ApplyMatrixSV((MATRIX *)yaw_matrix, &local_offset, &world_offset);
    ((StgFx *)rec)->f1C = world_offset.vx + (parent->fix.x >> 16);
    ((StgFx *)rec)->f1E = world_offset.vy + (parent->fix.y >> 16);
    ((StgFx *)rec)->f20 = world_offset.vz + (parent->fix.z >> 16);
    ((StgFx *)rec)->f26++;
    if (((StgFx *)rec)->f26 == 4) {
        ((StgFx *)rec)->f26 = 0;
    }
    ((StgFx *)rec)->f22 = D_80107AD4[((StgFx *)rec)->f26].f0;
    ((StgFx *)rec)->f23 = D_80107AD4[((StgFx *)rec)->f26].f1;
    ((StgFx *)rec)->f24 = D_80107AD4[((StgFx *)rec)->f26].f2;
}


/* Initializes and steps the parent-relative kind-6 sprite only while f0D is zero.
 * Proposed name: Stg_fx_parent_sprite_update (copies outside pool). */
void func_80104EC8(StgRec *rec) {
    if (rec->f0D == 0) {
        if (rec->f08 == 0) {
            func_80104D30((StgFx *)rec);
        }
        func_80104D88(rec);
    }
}

extern s32 D_80107AE4[];

/* Advances a kind-6 child through D_80107AE4 colours, expands its size up to 0x120,
 * and releases it on frame 8. Proposed name: Stg_fx_expand_step (copies outside pool). */
void func_80104F1C(StgRec *rec) {
    s32 frame;

    ((StgFx *)rec)->f0F = ((StgFx *)rec)->f0F + 1;
    frame = ((StgFx *)rec)->f0F;
    if (frame == 8) {
        func_80031988((u8 *)rec);
    } else {
        ((StgFx *)rec)->f18 = D_80107AE4[frame];
        ((StgFx *)rec)->f24 = ((StgFx *)rec)->f24 + 0x10;
        if ((u16)((StgFx *)rec)->f24 >= 0x121) {
            ((StgFx *)rec)->f24 = 0x120;
        }
    }
}

/* Sets mask 0x02 once, then runs func_80104F1C on a kind-6 expanding child.
 * Proposed name: Stg_fx_expand_update; structurally equal orbit wrappers have different callees. */
void func_80104F9C(StgRec *rec) {
    if (rec->f08 == 0) {
        rec->f00 |= 2;
        rec->f08++;
    }
    func_80104F1C(rec);
}

/* Advances byte f08 for the kind-6 source handled by func_801051EC.
 * Its tiny body has unrelated family copies, so it keeps its address name. */
void func_80104FE4(u8 *record) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    record[8]++;
}

/* Spawns two kind-6 expanding children at a yaw-rotated parent-relative offset,
 * with stage-selected texture and different initial sizes. Proposed name: Stg_fx_expand_spawn_pair (copies outside pool). */
void func_80104FF8(StgRec *rec) {
    s32 yaw_matrix[8]; /* the MATRIX, built by word stores: matching (a typed MATRIX with equivalent component stores changes 16 listing lines and grows the function by 20 bytes) */
    SVECTOR local_offset;
    SVECTOR world_offset;
    StgMove *parent;
    StgFx *fx;
    s32 yaw;

    parent = PS1_P(StgMove, rec->f28);
    yaw = *(u16 *)&parent->rot.y; /* read as a halfword (lhu) and narrowed again at the call */
    local_offset.vx = ((StgMove *)rec)->pos2.x;
    local_offset.vy = ((StgMove *)rec)->pos2.y;
    yaw_matrix[0] = 0x1000;
    local_offset.vz = ((StgMove *)rec)->pos2.z;
    yaw_matrix[1] = 0;
    yaw_matrix[2] = 0x1000;
    yaw_matrix[3] = 0;
    yaw_matrix[4] = 0x1000;
    yaw_matrix[5] = 0;
    yaw_matrix[6] = 0;
    yaw_matrix[7] = 0;
    RotMatrixY((s16)yaw, (MATRIX *)yaw_matrix);
    ApplyMatrixSV((MATRIX *)yaw_matrix, &local_offset, &world_offset);
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 6;
        fx->f3 = 2;
        fx->f0C = 6;
        fx->f0D = 1;
        fx->f0E = 0;
        fx->f0F = 0;
        if (Game_stage == 0x16) {
            fx->f14 = 0x3CC80027;
        } else {
            fx->f14 = 0x3C880026;
        }
        fx->f24 = 0x90;
        fx->f22 = 0xA0;
        fx->f23 = 0x20;
        fx->f1C = world_offset.vx + (s16)(parent->fix.x >> 0x10);
        fx->f1E = world_offset.vy + (s16)(parent->fix.y >> 0x10);
        fx->f20 = world_offset.vz + (s16)(parent->fix.z >> 0x10);
        fx->f18 = 0x2E808080;
    }
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 6;
        fx->f3 = 2;
        fx->f0C = 6;
        fx->f0D = 1;
        fx->f0E = 1;
        fx->f0F = 0;
        if (Game_stage == 0x16) {
            fx->f14 = 0x3CC80027;
        } else {
            fx->f14 = 0x3C880026;
        }
        fx->f24 = 0x24;
        fx->f22 = 0xA0;
        fx->f23 = 0x20;
        fx->f1C = world_offset.vx + (s16)(parent->fix.x >> 0x10);
        fx->f1E = world_offset.vy + (s16)(parent->fix.y >> 0x10);
        fx->f20 = world_offset.vz + (s16)(parent->fix.z >> 0x10);
        fx->f18 = 0x2E808080;
    }
}

/* When f0D is 0: calls func_80104FE4(arg0) first if f08 is 0, then func_80104FF8(arg0) and
 * returns. Otherwise calls func_80104F9C(arg0). */
void func_801051EC(StgRec *rec) {
    if (rec->f0D == 0) {
        if (rec->f08 == 0) {
            func_80104FE4((u8 *)rec);
        }
        func_80104FF8(rec);
        return;
    }
    func_80104F9C(rec);
}

void func_80105250(StgRec *rec) {}

/* When f0D is 0 calls func_80105250(arg0), otherwise func_80104F9C(arg0). */
void func_80105258(StgRec *rec) {
    if (rec->f0D == 0) {
        func_80105250(rec);
        return;
    }
    func_80104F9C(rec);
}

extern u32 D_80107B04[];

/* When f08 == 2: func_80031988(h). Otherwise calls the handler D_80107B04[f03] with the record. */
void func_80105298(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 2) {
        func_80031988((u8 *)(StgRec *)h);
        return;
    }
    PS1_FN(StgFn, D_80107B04[((StgRec *)h)->f03])((StgRec *)h);
}

/* Allocates a node with func_80031618(); when non-NULL: kind = 1, f2 = 6, f3 = arg4, f0D = 0, f28
 * = arg0, the halfwords at +0x2C, +0x2E, +0x30 = arg1, arg2, arg3, and returns it. Returns NULL
 * when the allocation failed. */
StgFx *func_801052F4(s32 arg0, s16 arg1, s16 arg2, s16 arg3, u8 arg4) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 6;
        fx->f3 = arg4;
        fx->f0D = 0;
        fx->f28 = arg0;
        *(s16 *)((u8 *)fx + 0x2C) = arg1; /* PS1-layout */
        *(s16 *)((u8 *)fx + 0x2E) = arg2; /* PS1-layout */
        *(s16 *)((u8 *)fx + 0x30) = arg3; /* PS1-layout */
        return fx;
    }
    return NULL;
}

/* Effect handler: on its first pass (f08 == 0) sets f14 = 0x3D08002E, f22 = 0x40, f23 = 0, f24 = 0x40, kind |= 2, f1E = 0 and f26 = ((rand() & 0xF) + 0x30) << 8.
 * Every pass lowers f26 by 0x80; at 0 it frees the record with func_80031988 and returns, otherwise f18 = (f26 >> 8) * 0x10101 | 0x2E000000
 * (a grey that fades with f26), f1E--, f24 += 6. */
void func_80105380(StgFx *fx) {
    s16 timer; /* narrow on purpose: widening it changes 6 lines and shrinks the function from 228 to 220 bytes */

    if (fx->f08 == 0) {
        fx->f14 = 0x3D08002E;
        fx->f22 = 0x40;
        fx->f23 = 0;
        fx->f24 = 0x40;
        fx->kind |= 2;
        fx->f26 = (u32)((rand() & 0xF) + 0x30) << 8;
        fx->f1E = 0;
        fx->f08++;
    }
    timer = fx->f26;
    timer -= 0x80;
    if (timer == 0) {
        func_80031988((u8 *)fx);
        return;
    }
    fx->f18 = ((timer >> 8) * 0x10101) | 0x2E000000;
    fx->f26 = timer;
    fx->f1E--;
    fx->f24 += 6;
}

/* Effect handler like func_80105380: on its first pass (f08 == 0) sets f14 = 0x3D48004E, kind |= 2, f22 = ((rand() & 3) << 5) + 0x20, f23 = 0,
 * f24 = 0x10 and f26 = ((rand() & 0xF) + 0x20) << 8. Every pass f24 += 8 and f1E -= 8, and f26 is lowered by 0x80; at 0 it frees the record with
 * func_80031988, otherwise f18 = (f26 >> 8) * 0x10101 | 0x2E000000. */
void func_80105464(StgFx *fx) {
    s16 timer; /* narrow on purpose: widening it changes 14 lines and shrinks the function from 232 to 224 bytes */

    if (fx->f08 == 0) {
        fx->f14 = 0x3D48004E;
        fx->kind |= 2;
        fx->f22 = ((rand() & 3) << 5) + 0x20;
        fx->f23 = 0;
        fx->f24 = 0x10;
        fx->f26 = (u32)((rand() & 0xF) + 0x20) << 8;
        fx->f08++;
    }
    timer = fx->f26;
    timer -= 0x80;
    fx->f24 += 8;
    fx->f1E -= 8;
    if (timer == 0) {
        func_80031988((u8 *)fx);
        return;
    }
    fx->f26 = timer;
    fx->f18 = ((timer >> 8) * 0x10101) | 0x2E000000;
}

/* Effect handler: set-up (draw words, size 0xA0/0x64, kind bit 2) on its first pass, freed in state 2, otherwise placed at the parent
 * object's position (the high halves of the parent's fixed-point f1C/f20/f24) plus its offsets f2C/f30/f34. */
void func_8010554C(StgFx *fx) {
    StgRec *parent;

    if (fx->f08 == 0) {
        fx->f24 = 0x64;
        fx->f14 = 0x3C80000F; /* codegen: stored second, which gives the original order of the two constants' lui (found by the farm permuter; stored after f18: 3 differing lines) */
        fx->f23 = 0xA0;
        fx->f22 = 0;
        fx->f18 = 0x2E808080;
        fx->kind |= 2;
        fx->f08++;
    }
    if (fx->f08 == 2) {
        func_80031988((u8 *)fx);
        return;
    }
    parent = PS1_P(StgRec, fx->f28);
    fx->f1C = (parent->f1C >> 16) + fx->f2C;
    fx->f1E = ((s32)parent->f20 >> 16) + fx->f30;
    fx->f20 = ((s32)parent->f24 >> 16) + fx->f34;
}

/* One spark of the burst table at D_80107B14 (4 entries of 12 bytes, PS1-layout), as func_8010592C takes it: the shape byte, then the offset and the size. */
typedef struct {
    u8 tag;
    u8 pad1[3];
    u16 x;
    u16 y;
    u16 w;
    u16 h;
} StgBurst;
PS1_LAYOUT(StgBurst, 0xC);

void func_8010592C(StgBurst *);
extern StgBurst D_80107B14[4];

/* Effect handler: f1E--; when it is <= 0 the record is freed with func_80031988. Otherwise, for each of the 4 entries of the table D_80107B14, it
 * builds a copy with x = f1C + entry x and y = f1E + entry y (tag, w and h copied) and passes it to func_8010592C. */
void func_80105618(StgFx *fx) {
    StgBurst burst;
    StgBurst *t;
    s32 i;

    fx->f1E = fx->f1E - 1;
    if (fx->f1E <= 0) {
        func_80031988((u8 *)fx);
        return;
    }
    t = D_80107B14;
    i = 0;
    do {
        burst.tag = t->tag;
        burst.x = fx->f1C + t->x;
        burst.y = fx->f1E + t->y;
        burst.w = t->w;
        burst.h = t->h;
        func_8010592C(&burst);
        t++;
        i++;
    } while (i < 4);
}

extern u32 D_80107B44[];

/* Calls D_80107B44[f3](h), a function-pointer table indexed by f3. */
void func_801056E8(ObjHdr *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_80107B44[arg0->f3])(arg0);
}

/* Spawns a kind-7 effect of sub-kind arg4 at (arg1, arg2, arg3): relative to the parent at arg0 (a StgMove address), with a random spread of 0..127 on x and z and
 * rotated about its heading, or at the absolute position when there is no parent. Returns the effect or NULL when the pool is full. */
StgFx *func_80105724(u32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4) {
    s32 mtx[8]; /* the MATRIX, built by word stores: matching (see func_80104FF8) */
    SVECTOR in;
    SVECTOR out;
    StgMove *parent;
    StgFx *fx;
    s32 rot;
    /* matching form: the original's x, y, z parameters are halfwords (each one is copied into a second register at entry, as cc1 2.7.2 does for an s16
     * parameter), but the overlay declares them s32: these narrow copies, declared in this order, make the same registers; the plain form (the parameters
     * stored directly) puts the copies in v1/a0 and changes 22 lines */
    s16 x = arg1; /* narrow: an s32 copy changes 20 lines and shrinks the function from 352 to 340 bytes */
    s16 z = arg3; /* narrow: an s32 copy changes 21 lines and shrinks the function from 352 to 340 bytes */
    s16 y = arg2; /* narrow: an s32 copy swaps the s5/s6 registers of y and z (9 lines) */

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 7;
        fx->f3 = arg4;
        fx->f0C = 7;
        fx->f0D = 0;
        if (arg0 != 0) {
            parent = PS1_P(StgMove, arg0);
            in.vx = arg1 + (rand() & 0x7F);
            in.vy = arg2;
            in.vz = arg3 + (rand() & 0x7F);
            mtx[1] = 0;
            mtx[2] = 0x1000;
            mtx[3] = 0;
            mtx[4] = 0x1000;
            mtx[5] = 0;
            mtx[6] = 0;
            mtx[7] = 0;
            rot = parent->rot.y; /* read into a local before the last matrix store: keeps the original order of the load and the store */
            mtx[0] = 0x1000;
            RotMatrixY(rot, (MATRIX *)mtx);
            ApplyMatrixSV((MATRIX *)mtx, &in, &out);
            fx->f1C = out.vx + (parent->fix.x >> 16);
            fx->f1E = out.vy + (parent->fix.y >> 16);
            fx->f20 = out.vz + (parent->fix.z >> 16);
        } else {
            fx->f1C = x;
            fx->f1E = y;
            fx->f20 = z;
        }
        return fx;
    }
    return NULL;
}

/* Takes a record from func_80031618; when there is one: kind = 1, f2 = 7, f3 = 2, f06 |= 0x20, f0C = 7, f28 = arg0, f2C = arg1, f30 = arg2,
 * f34 = arg3. Returns the record (NULL when none was free). */
StgFx *func_80105884(s32 arg0, s16 arg1, s16 arg2, s16 arg3) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 7;
        fx->f3 = 2;
        fx->f06 |= 0x20;
        fx->f0C = 7;
        fx->f28 = arg0;
        fx->f2C = arg1;
        fx->f30 = arg2;
        fx->f34 = arg3;
    }
    return fx;
}
PS1_LAYOUT(StgBurstDB, 0x7C);

/* Draws one textured sprite quad (POLY_FT4, code 0x2E, grey 0x20, clut 0x3C48) from the scratchpad primitive pointer at SCRATCHPAD(0x70).
 * It is centred on the record's x/y, h wide and w high, with u taken from tag << 5, and is linked into the ordering table of
 * D_80098934[0]. */
void func_8010592C(StgBurst *burst) {
    u32 *prim_cursor = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    POLY_FT4 *prim = PS1_P(POLY_FT4, *prim_cursor);
    s32 x;
    s32 y;
    s32 u_base;
    u32 *ot;
    *prim_cursor = PS1_A(prim + 1);
    setlen(prim, 9);
    prim->code = 0x2E;
    /* The paired corners are chained stores (one computed value, no reload of burst between the two stores). */
    prim->r0 = prim->g0 = prim->b0 = 0x20;
    x = burst->x - ((s16)burst->h >> 1);
    prim->x0 = prim->x2 = x;
    prim->x1 = prim->x3 = burst->h + x;
    /* Caching burst->w in a local of its own type (s16) changes 61 lines and 284 -> 276 B; the field is read twice as the asm does. */
    y = burst->y - ((s16)burst->w >> 1);
    prim->y0 = prim->y1 = y;
    prim->y2 = prim->y3 = burst->w + y;
    u_base = (u32)burst->tag << 5;
    prim->u0 = prim->u2 = u_base + 0x20;
    prim->u1 = prim->u3 = u_base + 0x3F;
    prim->v0 = prim->v1 = 0;
    prim->v2 = prim->v3 = 0x1F;
    prim->clut = 0x3C48;
    prim->tpage = 0x2E;
    ot = &PS1_P(StgBurstDB, D_80098934[0])->ot;
    addPrim(ot, prim);
}

u8 *func_80031618(void);

/* Takes a record from func_80031618; when there is one: kind = 1, f2 = 7, f3 = 3, f0C = 7, f1C = x, f1E = y, f26 = f26v. */
void func_80105A48(s16 x, s16 y, s16 f26v) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 7;
        fx->f3 = 3;
        fx->f0C = 7;
        fx->f1C = x;
        fx->f1E = y;
        fx->f26 = f26v;
    }
}

void func_8002CA10(void *, s32, s32, s32);

/* Effect update: initializes yaw and downward velocity, builds a rotated half-scale
 * matrix, integrates its signed motion and angles, then follows the ground.
 * The effect kind and the meaning of its auxiliary initialization byte are unknown. */
#ifdef NON_MATCHING
/* FUNCTIONAL: unused frame locals remain D5. The new fixture checks 801 assertions
 * in a bounded, non-overflowing motion domain; removing the pads differs 27 lines. */
void func_80105AB8(ObjHdr *fx) {
    VECTOR scale;
    s32 padA[2]; /* unused frame local, see padB */
    MATRIX matrix;
    s32 padB[16]; /* unused frame locals: the original frame is 0x48 bytes larger than the locals it uses */
    u8 aux_byte;
    s32 angle_fixed; /* the new 16.16 angle, loaded and stored once as the original does */

    if (((StgFx *)fx)->f08 == 0) {
        ((StgFx *)fx)->kind |= 6;
        aux_byte = 0;
        func_8002F9C4((u8 *)fx, &aux_byte);
        *(s16 *)((u8 *)fx + 0xE) = 0x800; /* PS1-layout */
        *(s16 *)((u8 *)fx + 0x10) = 0; /* PS1-layout */
        *(s32 *)((u8 *)fx + 0x44) = -0x100000; /* PS1-layout */
        ((StgFx *)fx)->f08 = ((StgFx *)fx)->f08 + 1;
    }
    /* matching form: the matrix is initialised with word stores (halfword stores, padding included, change the code) */
    *(s32 *)&matrix = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)&matrix + 0x4) = 0; /* PS1-layout */
    *(s32 *)((u8 *)&matrix + 0x8) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)&matrix + 0xC) = 0; /* PS1-layout */
    *(s32 *)((u8 *)&matrix + 0x10) = 0x1000; /* PS1-layout */
    matrix.t[0] = 0;
    matrix.t[1] = 0;
    matrix.t[2] = 0;
    RotMatrixZ(*(s16 *)((u8 *)fx + 0x10), &matrix); /* PS1-layout */
    RotMatrixY(*(s16 *)((u8 *)fx + 0xE), &matrix); /* PS1-layout */
    /* matching form: the scale is stored z, y, x (x, y, z order changes the code) */
    scale.vz = 0x200;
    scale.vy = 0x200;
    scale.vx = 0x200;
    ScaleMatrix(&matrix, &scale);
    *(MATRIX *)((u8 *)fx + 0x18) = matrix; /* PS1-layout */
    angle_fixed = *(s32 *)((u8 *)fx + 0x44) + 0x53A0; /* PS1-layout */
    *(s32 *)((u8 *)fx + 0x44) = angle_fixed; /* PS1-layout */
    ((StgFx *)fx)->f38.x = ((StgFx *)fx)->f38.x - 0x17;
    ((StgFx *)fx)->f38.y = ((StgFx *)fx)->f38.y + (angle_fixed >> 16);
    ((StgFx *)fx)->f38.z = ((StgFx *)fx)->f38.z - 0x34;
    *(s16 *)((u8 *)fx + 0xE) = *(u16 *)((u8 *)fx + 0xE) + 0x40; /* PS1-layout */
    *(s16 *)((u8 *)fx + 0x10) = *(u16 *)((u8 *)fx + 0x10) - 0x28; /* PS1-layout */
    func_8002CA10(&((StgFx *)fx)->f38, 0x1F4, 0x200, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text_80103D8C", func_80105AB8);
#endif

u8 *func_80031734(void);

/* Takes a record from func_80031734; when there is one: kind = 1, f2 = 0xD. The offset (arg1, arg2, arg3) is rotated about Y by the angle f56 of
 * arg0 (RotMatrixY, ApplyMatrixSV) into the record's vector at f38, to which the high halves of arg0's fixed-point position are added; f40 = 0x808080. */
void func_80105C28(StgRec *rec, s32 arg1, s32 arg2, s32 arg3) {
    StgFx *fx;
    s32 mtx[8]; /* declared before in: the matrix sits below the vector in the frame */
    StgPos in;
    s32 ang;

    fx = (StgFx *)func_80031734();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0xD;
        in.x = arg1;
        in.y = arg2;
        in.z = arg3;
        mtx[1] = 0; /* mtx[0] is stored last, as in the original */
        mtx[2] = 0x1000;
        mtx[3] = 0;
        mtx[4] = 0x1000;
        mtx[5] = 0;
        mtx[6] = 0;
        mtx[7] = 0;
        ang = rec->f56; /* read into a local before the last matrix store: keeps the original order of the load and the store */
        mtx[0] = 0x1000;
        RotMatrixY(ang, (MATRIX *)mtx);
        ApplyMatrixSV((MATRIX *)mtx, (SVECTOR *)&in, (SVECTOR *)&fx->f38);
        fx->f38.x += ((StgMove *)rec)->fix.x >> 16;
        fx->f38.y += ((StgMove *)rec)->fix.y >> 16;
        fx->f38.z += ((StgMove *)rec)->fix.z >> 16;
        fx->f40 = 0x808080;
    }
}

extern u32 D_80107E1C[];

/* Runs the state handler of a stage record: calls the function that the table D_80107E1C holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80105D20(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80107E1C[obj->f08])(obj);
}

extern u32 D_80107D0C[];
extern u8 D_800AD168[]; /* main's image-word table */
s32 func_80106054(StgAnim *a);
void func_800319F4(u8 *);

/* entry = D_80107D0C[script_id]; script = entry; entry_ticks = the dur of the command at entry;
 * ticks_shown = 0; cur_image = D_800AD168 + (lo + (hi << 8)) * 2 for the command at script. When
 * func_80106054(h) is nonzero calls func_800319F4(h). Then always f08 = 1. */
void Stg_anim_start(StgRec *h) {
    StgAnimCmd *c;

    ((StgAnim *)h)->entry = D_80107D0C[((StgAnim *)h)->script_id];
    ((StgAnim *)h)->script = ((StgAnim *)h)->entry;
    ((StgAnim *)h)->entry_ticks = PS1_P(StgAnimCmd, ((StgAnim *)h)->entry)->dur;
    ((StgAnim *)h)->ticks_shown = 0;
    c = PS1_P(StgAnimCmd, ((StgAnim *)h)->script);
    ((StgAnim *)h)->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    if (func_80106054((StgAnim *)h) != 0) {
        func_800319F4((u8 *)h);
    }
    ((StgAnim *)h)->f08 = 1;
}

void func_80105E60(StgRec *);
/* f0D += 1; when f0C < (s8)f0D, calls func_800319F4(arg0) if func_80106054(arg0) is nonzero. Then
 * always calls func_80105E60(arg0). */
void func_80105DF8(StgRec *rec) {
    rec->f0D++;
    if (rec->f0C < (s8)rec->f0D) {
        if (func_80106054((StgAnim *)rec)) {
            func_800319F4((u8 *)rec);
        }
    }
    func_80105E60(rec);
}

extern u16 D_80107D78[], D_80107D7A[], D_80107D7C[]; /* a table of {u16 palette slot, u16 colour count, u16 fade flag}, 6 bytes per script */

/* The same palette step as the other overlays' Stg_anim_palette_step, on this overlay's table. */
/* The record is viewed through arg0 at each use: a StgAnim *a local copy compiles the argument register differently (12 differing lines). */
void func_80105E60(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st03:Stg_anim_palette_step, st05:Stg_anim_palette_step (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 pad[4]; /* unused locals: the original frame is larger */
    s32 base = D_80107D78[((StgAnim *)arg0)->script_id * 3];
    s32 fade = D_80107D7C[((StgAnim *)arg0)->script_id * 3];
    s32 n = D_80107D7A[((StgAnim *)arg0)->script_id * 3];
    if (fade != 0) {
        s32 i;
        for (i = 0; i < n; i++) {
            s32 t = ((StgAnim *)arg0)->ticks_shown;
            s32 p = PS1_P(u16, ((StgAnim *)arg0)->prev_image)[i];
            s32 q = PS1_P(u16, ((StgAnim *)arg0)->cur_image)[i];
            s32 r = p & 0x1F;
            s32 g = (p & 0x3E0) >> 5;
            s32 bl = (p & 0x7C00) >> 10;
            s32 d = ((StgAnim *)arg0)->entry_ticks;
            s32 gs;
            s32 bs;
            r += (((q & 0x1F) - r) * t) / d;
            g += (((((q & 0x3E0) >> 5)) - g) * t) / d;
            bl += (((((q & 0x7C00) >> 10)) - bl) * t) / d;
            /* the shifts go through s32 locals: a cast in the expression folds ~0x7FFF into an ori (7 differing lines), the plain signed shift is UB on the 64-bit build */
            gs = (u32)g << 5;
            bs = (u32)bl << 10;
            *(u16 *)(D_800AD168 + (base + i) * 2) = r | (gs | ~0x7FFF) | bs;
        }
        return;
    }
    if (((StgAnim *)arg0)->ticks_shown == 0) {
        func_800176DC(PS1_P(u8, ((StgAnim *)arg0)->prev_image), D_800AD168 + base * 2, n / 16);
    }
}

/* Animation step. prev_image = cur_image; reads the signed ctl byte of the command at entry. When
 * ctl is negative: for -1, returns -1 if entry_ticks == ticks_shown (otherwise falls through to
 * reload the same entry); for any other negative value entry = script + (ctl & 0x7F) * 4. When ctl
 * is not negative entry += 4. Then entry_ticks = dur of the (new) entry, ticks_shown = 0,
 * cur_image = D_800AD168 + (lo + (hi << 8)) * 2, and returns 0. */
s32 func_80106054(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + (c->hi << 8)) * 2;
    return 0;
}

extern u32 D_80107E24[];

/* base = 5 when Game_stage is not 2, else 0. For i = 0..4: allocates a node with func_800316BC();
 * when non-NULL: f2 = 6, kind = 1, f3 = i, f0D = 0, f0C = 0, f0F = 1, f1C =
 * func_8003AC24(D_80107E24[i + base]), and when mask 0x20 of arg0's f06 is set the node's f06 gets
 * mask 0x20 too. After the loop calls func_800319F4(arg0). */
void func_80106108(StgRec *rec) {
    StgFxNode *fx;
    s32 i;
    s32 base;
    u32 key;

    base = -(Game_stage != 2) & 5;
    for (i = 0; i < 5; i++) {
        fx = (StgFxNode *)func_800316BC();
        if (fx != NULL) {
            fx->f2 = 6;
            fx->kind = 1;
            fx->f3 = i;
            fx->f0D = 0;
            fx->f0C = 0;
            fx->f0F = 1;
            key = D_80107E24[i + base];
            fx->f1C = func_8003AC24(key);
            if (rec->f06 & 0x20) {
                fx->f06 |= 0x20;
            }
        }
    }
    func_800319F4((u8 *)rec);
}

s32 *func_8002DC84(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
u8 *func_8002DD1C(u8 *arg0, u32 arg1, s32 arg2);
void func_8002DE04(s32 (*arg0)[2], s32 arg1, s32 *arg2);

/* func_8002DC84(res, f1C, 0, 4); func_8002DD1C(buf, res[2], 0); f0C += 1; t = (f0C & 0x18) * 8;
 * the bytes buf[0], [2], [4], [6] = t + 6, t + 1, t + 0x3D, t + 0x3F; then func_8002DE04(the
 * address res[2], 0, buf). */
void func_80106200(StgRec *rec) {
    u8 buf[8];
    s32 res[4];
    u8 tick;
    s32 base;

    func_8002DC84(res, rec->f1C, 0, 4);
    func_8002DD1C(buf, res[2], 0);
    tick = (u8)rec->f0C + 1;
    rec->f0C = tick;
    base = (tick & 0x18) * 8;
    buf[0] = base + 6;
    buf[2] = base + 1;
    buf[4] = base + 0x3D;
    buf[6] = base + 0x3F;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)res[2]), 0, (s32 *)buf);
}

extern u8 D_80107E4C[];
extern u8 D_80107E4D[];

/* func_8002DC84(res, f1C, 0, 4); func_8002DD1C(buf, res[2], 0); f0C += 1; when (s8)f0C equals
 * D_80107E4D[f0D * 2]: f0D += 1, f0C = 0, and f0D wraps to 0 on reaching 0xE. t = D_80107E4C[f0D *
 * 2] * 0x30; the bytes buf[0], [2], [4], [6] = t + 1, t + 0x2E, t + 1, t + 0x2E; then
 * func_8002DE04(the address res[2], 0, buf). */
void func_8010628C(StgRec *rec) {
    u8 buf[8];
    s32 res[4];
    u8 tick;
    s32 base;

    func_8002DC84(res, rec->f1C, 0, 4);
    func_8002DD1C(buf, res[2], 0);
    tick = (u8)rec->f0C + 1;
    rec->f0C = tick;
    if ((s8)tick == D_80107E4D[rec->f0D * 2]) {
        rec->f0D = rec->f0D + 1;
        rec->f0C = 0;
        if (rec->f0D == 0xE) {
            rec->f0D = 0;
        }
    }
    base = D_80107E4C[rec->f0D * 2] * 0x30;
    buf[0] = base + 1;
    buf[2] = base + 0x2E;
    buf[4] = base + 1;
    buf[6] = base + 0x2E;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)res[2]), 0, (s32 *)buf);
}

extern u8 D_80107E69[];

/* func_8002DC84(res, f1C, 0, 5); func_8002DD1C(buf, res[2], 0); f0C += 1; when (s8)f0C equals
 * D_80107E69[f0D * 2]: f0D += 1, f0C = 0, and f0D wraps to 0 on reaching 5. t = D_80107E4C[f0D *
 * 2] * 0x30; the bytes buf[0], [2], [4], [6] = t + 0x2E, t + 0x2E, t + 1, t + 1; then
 * func_8002DE04(the address res[2], 0, buf). */
void func_8010636C(StgRec *rec) {
    u8 buf[8];
    s32 res[4];
    u8 tick;
    s32 base;

    func_8002DC84(res, rec->f1C, 0, 5);
    func_8002DD1C(buf, res[2], 0);
    tick = (u8)rec->f0C + 1;
    rec->f0C = tick;
    if ((s8)tick == D_80107E69[rec->f0D * 2]) {
        rec->f0D = rec->f0D + 1;
        rec->f0C = 0;
        if (rec->f0D == 5) {
            rec->f0D = 0;
        }
    }
    base = D_80107E4C[rec->f0D * 2] * 0x30;
    buf[0] = base + 0x2E;
    buf[2] = base + 0x2E;
    buf[4] = base + 1;
    buf[6] = base + 1;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)res[2]), 0, (s32 *)buf);
}

extern u8 D_80107E75[];

/* Texture animation of a stage object (the sibling of func_8010628C/func_8010636C for tile 6): counts f0C against the frame time
 * D_80107E75[2 * f0D] and steps the frame f0D (9 frames), then writes the frame's UV box (0x30 * D_80107E4C[2 * f0D], width 0x2F)
 * into the object's tile. */
void func_8010644C(StgRec *rec) {
    u8 buf[8];
    s32 res[4];
    u8 tick; /* Widening to s32/u32 changes one listing line, with unchanged size. */
    u8 base; /* narrow on purpose: widening it to s32/u32 changes 6 lines and shrinks the function from 224 to 220 bytes (the move/addiu pair before the tile stores goes; as st17:func_80114AA0) */

    func_8002DC84(res, rec->f1C, 0, 6);
    func_8002DD1C(buf, res[2], 0);
    tick = rec->f0C + 1;
    rec->f0C = tick;
    if ((s8)tick == D_80107E75[rec->f0D * 2]) {
        rec->f0D = rec->f0D + 1;
        rec->f0C = 0;
        if (rec->f0D == 9) {
            rec->f0D = 0;
        }
    }
    base = D_80107E4C[rec->f0D * 2] * 0x30;
    buf[0] = base;
    buf[2] = base + 0x2F;
    buf[4] = base;
    buf[6] = base + 0x2F;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)res[2]), 0, (s32 *)buf);
}

extern u8 D_80107E88[];
extern u8 D_80107E89[];

/* f0C += 1; when (s8)f0C equals D_80107E89[f0D * 2]: f0D += 1, f0C = 0, and f0D wraps to 0 on
 * reaching 0xC. With k = D_80107E88[f0D * 2]: s0 = (k % 6) * 0x28, s1 = (k / 6) * 0x28.
 * func_8002DC84(res, f1C, 0, 7); then for slot 0 and slot 1 in turn: func_8002DD1C(buf, res[2],
 * slot), sets the eight bytes of buf from s0 (even bytes) and s1 (odd bytes) plus constants, and
 * calls func_8002DE04(the address res[2], slot, buf). */
void func_8010652C(StgRec *rec) {
    s32 res[4];
    u8 buf[8];
    s32 tick;
    s32 bu;
    s32 bv;

    tick = (u8)rec->f0C + 1;
    rec->f0C = tick;
    if ((s8)tick == D_80107E89[rec->f0D * 2]) {
        rec->f0D = rec->f0D + 1;
        rec->f0C = 0;
        if (rec->f0D == 0xC) {
            rec->f0D = 0;
        }
    }
    bu = (D_80107E88[rec->f0D * 2] % 6) * 0x28;
    bv = (D_80107E88[rec->f0D * 2] / 6) * 0x28;
    func_8002DC84(res, rec->f1C, 0, 7);
    func_8002DD1C(buf, res[2], 0);
    buf[0] = bu + 0x23;
    buf[2] = bu + 0x26;
    buf[4] = bu + 4;
    buf[6] = bu + 1;
    buf[1] = bv + 0x54;
    buf[3] = bv + 0x67;
    buf[5] = bv + 0x54;
    buf[7] = bv + 0x67;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)res[2]), 0, (s32 *)buf);
    func_8002DD1C(buf, res[2], 1);
    buf[0] = bu + 0x20;
    buf[2] = bu + 0x23;
    buf[4] = bu + 7;
    buf[6] = bu + 4;
    buf[1] = bv + 0x41;
    buf[3] = bv + 0x54;
    buf[5] = bv + 0x41;
    buf[7] = bv + 0x54;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)res[2]), 1, (s32 *)buf);
}

void func_801066DC(void) {}

void func_80106108(StgRec *arg0);
extern u32 D_80107EA0[];

/* When the signed byte at +0xF is 0 calls func_80106108(h); otherwise calls D_80107EA0[f03](h), a
 * function-pointer table indexed by f03. */
void func_801066E4(ObjHdr *h) {
    if (*(s8 *)((u8 *)(StgRec *)h + 0xF) == 0) {
        func_80106108((StgRec *)h);
        return;
    }
    PS1_FN(StgFn, D_80107EA0[((StgRec *)h)->f03])((StgRec *)h);
}
