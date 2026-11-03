#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "playerpos.h"
#include "actoranim.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
#include "movecheck.h"
#include "stgreq_ids.h"
extern u16 Game_stage;
void func_8003346C(u8 *arg0);
void func_80033A28(u8 *arg0);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);
void func_80111EFC();
extern s32 D_800C4C58;
void func_8001DEE4(void);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 D_801171D0;
extern StgEnt8 D_801171D8[];
void func_8010E7B8(StgRec *);
void func_8010E7F4(StgRec *);
void func_8010E6D8(StgRec *);
s16 func_8010378C(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_801099CC(void *arg0);
void func_80031988(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
extern s8 D_800B5320[];
extern u8 D_80116514[];
extern u8 D_801166A4[];
extern u8 D_801166D4[];
extern u8 D_8011671C[];
extern u8 D_8011679C[];
extern u8 D_801167A0[];
void func_8010055C(void);
void func_80100780(void);
extern s8 D_800C1B61[];
extern u32 D_80116C20[];
extern u8 D_800989F8[];
void func_801007CC(void);
void func_80017C30(u32 a);
void func_8001D854(u8 a);
s32 Sce_flag_test(u32 a);
extern s16 D_80098A72;
extern u8 D_800B526D;
void func_80100820(StgRec *arg0);
void func_801008F0(StgRec *arg0);
void func_8010094C(StgRec *arg0);
void func_8001DF10(void *);
extern u8 D_801171A8[];
void func_80100954(StgRec *arg0);
extern u8 D_80117188[];
void func_801009A0(StgRec *arg0);
extern u8 D_801171B0[];
void func_801009EC(StgRec *arg0);
extern u8 D_80117190[];
void func_80100A38(StgRec *arg0);
extern u8 D_801171B8[];
void func_80100A84(StgRec *arg0);
void func_8001E20C(s32 arg0);
extern u8 D_80117198[];
void func_80100AD0(StgRec *arg0);
void func_8001DA8C(u32 arg0);
void func_80100C6C(StgRec *arg0);
extern u8 D_801171C0;
void func_80100CD0(StgRec *arg0);
void func_8001E20C(s32);
void func_80100D34(StgRec *arg0);
extern u8 D_801171C8[];
void func_80100DDC(StgRec *arg0);
extern u8 D_801171A0[];
void func_80100E28(StgRec *arg0);
extern u32 D_80117794[];
void func_80100E74(ObjHdr *arg0);
void func_8010122C(StgRec *arg0);
extern u32 D_801177C4[];
void func_8010124C(StgRec *arg0);
extern u8 D_801177D4[][16];
s32 func_8010373C(s32);
void func_80101288(StgRec *arg0);
s32 func_8010369C(s32);
void func_801012F8(StgRec *arg0);
void func_8010136C(StgRec *arg0);
void func_801013D4(StgRec *arg0);
extern u32 D_80117814[];
void func_801013F0(StgRec *arg0);
void func_8010142C(StgRec *arg0);
extern u8 D_80117880[][16];
extern u8 D_80117840[];
s32 func_8010374C(u8);
extern u8 D_801178A0[];
void func_80101484(StgRec *arg0);
u8 func_801037DC(StgRec *, s32, s32);
void func_801015E8(StgRec *arg0);
void func_801016CC(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_801016F4(StgRec *arg0);
void func_80101770(StgRec *arg0);
void func_801017EC(StgRec *arg0);
void func_80101850(StgRec *arg0);
void func_80101938(StgRec *arg0);
void func_801019F4(StgRec *arg0);
void func_80101A98(StgRec *arg0);
extern u32 D_801178B0[];
void func_80101ADC(StgRec *arg0);
void func_80101B18(StgRec *arg0);
extern u8 D_801178DC[][16];
extern u8 D_801178CC[];
void func_80101B4C(StgRec *arg0);
void func_80101FBC(StgRec *arg0);
void func_80101FE4(StgRec *arg0);
void func_8010208C(StgRec *arg0);
extern u32 D_8011790C[];
void func_80102118(StgRec *arg0);
void func_80102154(StgRec *arg0);
void func_80102578(StgRec *arg0);
void func_801025A0(StgRec *arg0);
void func_80102648(StgRec *arg0);
void func_801026AC(StgRec *arg0);
extern u32 D_80117978[];
void func_801026FC(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_80102738(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void func_80102824(StgRec *arg0);
void func_801028F8(StgRec *arg0);
u8 func_8010299C(StgRec *);
void func_80102A20(StgRec *arg0);
extern u32 D_80117988[];
void func_80102AE4(StgRec *arg0);
void func_80102B20(StgRec *arg0);
void func_80102C0C(StgRec *arg0);
void func_80102CE0(StgRec *arg0);
extern u32 D_80117994[];
void func_80102DA4(StgRec *arg0);
void func_80102DE0(StgRec *arg0);
void func_80102F34(StgRec *arg0);
void func_80102F84(StgRec *arg0);
extern u32 D_801179AC[];
void func_80102FE8(StgRec *arg0);
u32 func_8003A13C(void);
void func_80103184(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_8010320C(StgRec *arg0);
void func_801032C4(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_8010331C(StgRec *arg0);
extern u32 D_801179C0[];
void func_801033F0(StgRec *arg0);
void func_8010342C(StgRec *arg0);
void func_80103514(StgRec *arg0);
void func_80103594(StgRec *arg0);
extern u32 D_800B5334;
void func_80103634(StgRec *arg0);
s32 func_8010369C(s32 arg0);
s32 func_8010373C(s32 arg0);
s32 func_8010374C(u8 arg0);
extern u8 D_80117718[];
s16 func_8010378C(StgRec *arg0, s32 arg1);
void func_80104104(u8 *arg0);
void func_801044B4(u8 *arg0);
typedef struct {
    u8 pad0[0x16];
    s16 f16;
    u8 pad18[0x32C];
    u16 f344;
    u8 pad346[0x5];
    u8 f34B;
    u8 pad34C[0x1];
    u8 f34D;
    u8 pad34E[0x1];
    u8 f34F;
} St19Rec344;
PS1_LAYOUT(St19Rec344, 0x350);
void func_8010464C(St19Rec344 *arg0);
void func_80104E94(StgRec *arg0);
void func_80104F04(StgRec *arg0);
void func_800398F8();
s32 func_8004B414(u8 *);
void func_80104F34(StgRec *arg0);
void func_8010514C(StgRec *);
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
extern u32 D_80117AB4[];
void func_80105154(ObjHdr *h);
void func_800334C4(u8 *);
void func_801052E8(StgRec *arg0);
void func_801053B8(StgRec *arg0);
void func_80105E10(u8 *arg0);
s32 func_800302E4(u8 *, u8 *);
extern u8 D_80117AD8[];
extern u8 D_80117ADA[];
void func_801066C0(StgRec *arg0);
void func_80032304(u8 *, s32, s32);
void func_801067D0(StgRec *arg0);
void func_80106A8C(StgRec *arg0);
void func_80106AC0(StgRec *arg0);
s32 func_8001A050(s32, StgPos *);
void func_801070FC(StgRec *arg0);
void func_8010714C(StgRec *arg0);
void func_8005D6E8(u8 *);
void func_80107178(StgRec *arg0);
void func_801073C4(StgRec *arg0);
extern u32 D_80117BD4[];
void func_801073CC(ObjHdr *h);
void func_80107560(StgRec *arg0);
void func_801075B4(StgRec *arg0);
void func_80107630(StgRec *arg0);
extern u32 D_80117EBC[];
void func_801076E8(ObjHdr *arg0);
void func_80107DD4(StgRec *actor);
s32 func_80108CAC(StgPos, StgPos, s32, s32);
extern u32 D_80117E8C[];

/* The script state at the record's tail from +0x348 (PS1-layout, the bytes after StgSub): the table pointer at +0xC, the script cursor (a PS1 address) at +0x10,
 * a flag byte at +0x14, the timer at +0x16, the target halfwords at +0x1C..+0x20, a table entry address at +0x2C and its enable halfword at +0x30, a word at +0x34. */
typedef struct {
    u16 f00;
    u8 pad02[2];
    u16 f04;
    u8 pad06[6];
    u32 table;      /* 0x0C, address of a table of script addresses */
    u32 cur;        /* 0x10, script cursor (PS1 address) */
    u8 flags;       /* 0x14 */
    u8 pad15;
    s16 timer;      /* 0x16 */
    u8 pad18[4];
    s16 tx;         /* 0x1C */
    s16 ty;         /* 0x1E */
    s16 tz;         /* 0x20 */
    u8 pad22[0xA];
    u32 ent;        /* 0x2C */
    s16 on;         /* 0x30 */
    u8 pad32[2];
    u32 word34;     /* 0x34 */
} StgScr348;
PS1_LAYOUT(StgScr348, 0x38);

/* Fetch the next script byte: read the cursor, step it, read the byte. Inlined, so every fetch has its own pointer register (one shared pointer
 * variable takes a0 instead of the v0/v1 of the original). */
static inline u32 Scr_next(StgScr348 *sc) {
    u8 *q = PS1_P(u8, sc->cur);
    sc->cur = PS1_A(q + 1); /* PS1-layout: script byte stream */
    return *q;
}
#define SCR_NEXT(sc) Scr_next(sc)

/* Script interpreter over the group at +0x348. Each pass takes the opcode byte at the cursor and steps the cursor; an opcode with mask 0x80 clear
 * is also stored in f09. A switch then reads that opcode's operand bytes into fAC, f44, the timer, the target and entry words, plays sounds
 * 0x1AD and 0x1AE at the position (opcode 5), jumps by a signed byte (0x90) or through the table by rand() & 3 (0x91), sets or clears the
 * status word and flags mask 2 (0x92 to 0x94) or turns f56 by 0x800 (0x95). Opcode 3 skips 5 bytes and calls itself again when the player is
 * inside func_80108CAC's 0x64 box of the record. The loop ends when the next byte has mask 0x40: the cursor steps over it, f08 goes up by 1
 * and func_80107DD4 is called. */
void func_80107898(StgRec *arg0) {
    StgScr348 *sc = (StgScr348 *)((u8 *)arg0 + 0x348); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *q;
    u32 op;
    u32 v;

    for (;;) {
        {
            u8 *opp = PS1_P(u8, sc->cur);
            sc->cur = PS1_A(opp + 1); /* PS1-layout: script byte stream */
            op = *opp; /* not Scr_next: a u8 result is masked again and a u32 one is copied */
        }
        if (!(op & 0x80)) {
            arg0->f09 = op;
        }
        switch (op) {
        case 1:
            arg0->fAC = SCR_NEXT(sc);
            sc->timer = (u32)SCR_NEXT(sc) << 4;
            arg0->f09 = 1;
            break;
        case 2: {
            u8 a = *PS1_P(u8, sc->cur); /* matching form: a byte; a u32 local changes 169 listing lines and shrinks the function from 1340 to 1336 bytes */
            if (a != 3 || (u8)arg0->fAC == 0) {
                arg0->fAC = a;
            }
            q = PS1_P(u8, sc->cur);
            sc->cur = PS1_A(q + 2); /* PS1-layout: script byte stream */
            sc->ent = PS1_A(&D_80117E8C[q[1]]); /* PS1-layout: script byte stream */
            sc->on = 1;
            arg0->f09 = 2;
            sc->timer = 0;
            break;
        }
        case 3:
            if (func_80108CAC(pl->pos, arg0->pos, 0x64, 0x64) & 0xFF) {
                sc->cur += 5;
                func_80107898(arg0);
                return;
            }
            arg0->fAC = SCR_NEXT(sc);
            arg0->f44 = (s32)((u32)SCR_NEXT(sc) << 0x18) >> 0x14;
            sc->tx = sc->f00 + ((s32)((u32)SCR_NEXT(sc) << 0x18) >> 0x14);
            sc->ty = sc->f04 + ((s32)((u32)SCR_NEXT(sc) << 0x18) >> 0x14);
            arg0->f09 = 3;
            break;
        case 9:
            arg0->fAC = SCR_NEXT(sc);
            arg0->f44 = (s32)((u32)SCR_NEXT(sc) << 0x18) >> 0x14;
            sc->tx = pl->pos.x + ((s32)((u32)SCR_NEXT(sc) << 0x18) >> 0x14);
            sc->ty = pl->pos.z + ((s32)((u32)SCR_NEXT(sc) << 0x18) >> 0x14);
            arg0->f09 = 3;
            break;
        case 4:
            arg0->fAC = SCR_NEXT(sc);
            arg0->f44 = (s32)((u32)SCR_NEXT(sc) << 0x18) >> 0x14;
            sc->timer = (u32)SCR_NEXT(sc) << 3;
            arg0->f09 = 4;
            break;
        case 5:
            func_8001A050(0x1AD, &arg0->pos);
            func_8001A050(0x1AE, &arg0->pos);
            arg0->f09 = 5;
            arg0->state = 0;
            break;
        case 6:
            arg0->f09 = 6;
            arg0->state = 0;
            break;
        case 7:
            arg0->fAC = SCR_NEXT(sc);
            v = SCR_NEXT(sc); /* read before the f09 store, as the original orders them */
            arg0->f09 = 7;
            arg0->f64 = v;
            break;
        case 8:
            arg0->fAC = SCR_NEXT(sc);
            arg0->f44 = (s32)((u32)SCR_NEXT(sc) << 0x18) >> 0x14;
            sc->tx = (u32)SCR_NEXT(sc) << 3;
            sc->ty = rand() & 0x3F;
            sc->tz = rand() & 0x3F;
            sc->ent = PS1_A(&D_80117E8C[SCR_NEXT(sc)]);
            sc->on = 1;
            arg0->f09 = 8;
            arg0->state = 0;
            break;
        case 0x90: {
            u8 *rel = PS1_P(u8, sc->cur); /* a block-local pointer: the shared q takes the other register pair */
            sc->cur = PS1_A(rel + *(s8 *)rel);
            break;
        }
        case 0x92:
            sc->word34 = 0x04800001;
            sc->flags |= 2;
            break;
        case 0x93:
            sc->word34 = 0x05800001;
            sc->flags |= 2;
            break;
        case 0x94:
            sc->word34 = 0x04800000;
            sc->flags &= 0xFD;
            break;
        case 0x95:
            arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
            break;
        case 0x91:
            sc->cur = ((u32 *)PS1_P(u8, sc->table))[rand() & 3];
            break;
        default:
            break;
        }
        q = PS1_P(u8, sc->cur);
        if (*q & 0x40) {
            sc->cur = PS1_A(q + 1); /* PS1-layout: script byte stream */
            arg0->f08++;
            func_80107DD4(arg0);
            return;
        }
    }
}

/* The tail group at +0x348 as func_80107DD4 sees it (PS1-layout: the bytes after StgSub): the flag bytes at +0x14 and +0x15, the status word at +0x18, a
 * word at +0x34, the eight-byte vector copied from +0x180 at +0x38 and the word cleared at +0x40. */
typedef struct {
    u8 pad0[0x14];
    u8 flags;       /* 0x14 */
    u8 hasFx;       /* 0x15 */
    u8 pad16[2];
    u32 status;     /* 0x18 */
    u8 pad1C[0x18];
    u32 word34;     /* 0x34 */
    SVECTOR vec38;  /* 0x38 */
    u32 word40[2];  /* 0x40, 0x44: func_800341BC reads and writes both words through the address of the first */
} StgTail107DD4;
PS1_LAYOUT(StgTail107DD4, 0x48);

extern u32 D_80117ECC[];
extern u8 D_8011F494;
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
void func_8002C8CC(u8 *, s32, s32, s32);
u8 func_80108DB4(StgRec *);
void func_8010896C(StgRec *arg0);

/* Per-frame update of a stage record, run only while it is within 0x1F40 of the player: snapshot its position, run the state handler picked by
 * f09, advance the animation (restart it when the wanted clip fAC changed), then update the effect and store the status word at +0x360 (func_8004B414's result, OR'd with func_80108DB4's when D_8011F494 is set). */
void func_80107DD4(StgRec *actor) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgTail107DD4 *tail = (StgTail107DD4 *)((u8 *)actor + 0x348); /* PS1-layout */

    /* the asm tests only the low byte of the result (andi 0xFF) */
    if (func_80108CAC(pl->pos, actor->pos, 0x1F40, 0x1F40) & 0xFF) {
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        actor->f15E = 0x4210;
        PS1_FN(StgFn, D_80117ECC[actor->f09])(actor);
        func_8010896C(actor);
        if (actor->fAD != (u8)actor->fAC) {
            func_800322A8((u8 *)actor, (u8)actor->fAC, 0);
        } else {
            func_80032488(actor);
        }
        actor->fAD = actor->fAC;
        tail->vec38 = actor->f180[0];
        if (tail->hasFx) {
            func_800341BC((u8 *)&tail->vec38, 0x3C, 0, 0x8000, actor->f01, (u8 *)tail->word40, tail->word34, 0, 0);
        }
        if (!(tail->flags & 2)) {
            func_80051B68((u8 *)actor, 3, -1, 0);
        }
        tail->word40[0] = 0;
        tail->status = func_8004B414((u8 *)actor);
        if (D_8011F494 != 0) {
            tail->status |= func_80108DB4(actor);
        }
        if (actor->f00 & 2) {
            func_8002C8CC((u8 *)actor, 0x30, 0x200, 0);
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80108018(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* Sets f08 to 1. */
void func_80108038(StgRec *arg0) {
    arg0->f08 = 1;
}

/* Counts f35E down by 1 (16-bit); when it reaches 0 sets f08 to 1. */
void func_80108044(StgRec *arg0) {
    u16 temp_v0;

    temp_v0 = arg0->f35E - 1;
    arg0->f35E = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        arg0->f08 = 1;
    }
}

void func_80108D18(StgRec *arg0);

/* Adds 1 to f35E; when its old value was not 0, steps the sound script (func_80108D18) and sets f08 to 1 if fA7 is negative. */
void func_8010806C(StgRec *arg0) {
    u16 temp_v1; /* a u32/s32 local differs in 1 line */

    temp_v1 = arg0->f35E;
    arg0->f35E = temp_v1 + 1;
    if (temp_v1 != 0) {
        func_80108D18(arg0);
        if (arg0->fA7 < 0) {
            arg0->f08 = 1;
        }
    }
}

/* Turns f56 towards the target halfwords f364/f366 (rate 0x20, or 0xC8 when fAC is 2; func_80031BEC), puts pos.y on the ground height
 * (func_80048E6C), copies pos into f1C/f20/f24 and moves by f44 (func_8002FEA4). Sets f08 to 1 when pos is within 0x29 of f364 on x and of
 * f366 on z, or when the word at +0x360 is non-zero, or when the player is inside func_80108CAC's 0x64 box of the record. */
void func_801080C0(StgRec *arg0) {
    SVECTOR target;
    u8 *sub = (u8 *)arg0 + 0x348; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s16 turn_rate = 0x20; /* matching form: widening to s32 changes 2 listing lines (the narrowing of the limit argument) */
    s32 dx;
    s32 dz;
    s16 a; /* matching form: the halfword position copies; widening a changes 8 listing lines */
    s16 b; /* matching form: the halfword target copies; widening b changes 14 listing lines */

    if (*(u8 *)&arg0->fAC == 2) { /* the original loads fAC unsigned (lbu) */
        turn_rate = 0xC8;
    }
    target.vx = arg0->f364;
    target.vz = arg0->f366;
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, &target, arg0->f56, turn_rate)) & 0xFFF;
    arg0->pos.y = func_80048E6C((u8 *)arg0);
    arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    a = arg0->pos.x;
    b = arg0->f364;
    dx = a - b;
    if ((dx >= 0) ? (dx < 0x29) : ((b - a) < 0x29)) {
        a = arg0->pos.z;
        b = *(s16 *)(sub + 0x1E); /* PS1-layout */
        dz = a - b;
        if ((dz >= 0) ? (dz < 0x29) : ((b - a) < 0x29)) {
            arg0->f08 = 1;
        }
    }
    /* matching form: the test consumes the low byte of the result (& 0xFF); without the mask the function shrinks 432 to 428 B */
    if ((*(s32 *)(sub + 0x18) != 0) /* PS1-layout: a word over f360 and f362 */ || (func_80108CAC(pl->pos, arg0->pos, 0x64, 0x64) & 0xFF)) {
        arg0->f08 = 1;
    }
}

/* Puts pos.y on the ground height, copies pos into f1C/f20/f24 and moves by f44 (func_8002FEA4). Counts f35E down by 1 (16-bit). Sets
 * f08 to 1 when it reaches 0, or when the word at +0x360 is non-zero, or when the player is inside func_80108CAC's 0x64 box of the record. */
void func_80108270(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u16 n; /* matching form: a wider n changes one listing line (the 16-bit narrowing of the decrement) */

    arg0->pos.y = func_80048E6C((u8 *)arg0);
    arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    n = arg0->f35E - 1;
    arg0->f35E = n;
    if (!(n & 0xFFFF)) {
        arg0->f08 = 1;
    }
    /* matching form: the test consumes the low byte of the result (& 0xFF); without the mask the function shrinks 260 to 256 B */
    if ((*(s32 *)((u8 *)arg0 + 0x360) != 0) /* PS1-layout: a word over f360 and f362 */ || (func_80108CAC(pl->pos, arg0->pos, 0x64, 0x64) & 0xFF)) {
        arg0->f08 = 1;
    }
}

/* A four-step state machine on state. 0 turns f56 towards the player (func_80031BEC, limit 0x800), sets f46 -0x21C, f48 0x5A and fAC 5 and
 * decrements the byte at +0x35D when it is not 0. 1 lowers pos.y by 1. 2 moves with func_8002FEA4 (-0xA0, f46) and keeps pos.y below 0;
 * when pos.y has reached the ground height it also sets fAC 6, f46 and f48 to 0, pos.y to the ground, f35E to 0x14 and advances the state.
 * Every step except 0 refreshes f1C/f20/f24 from pos, and f46 grows by f48 in step 2. 3 puts pos.y on the ground, moves by -0x20 and sets
 * f08 to 1 if fA7 is negative. */
void func_80108374(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 temp_v0;

    switch (arg0->state) {
    case 0:
        temp_v0 = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800);
        arg0->f46 = -0x21C;
        arg0->f48 = 0x5A;
        arg0->fAC = 5;
        arg0->f56 = arg0->f56 + temp_v0;
        if (*(u8 *)((u8 *)arg0 + 0x35D) != 0) { /* PS1-layout */
            *(u8 *)((u8 *)arg0 + 0x35D) -= 1; /* PS1-layout */
        }
        arg0->state++;
        return;
    case 1:
        arg0->state++;
        arg0->pos.y = arg0->pos.y - 1;
        arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
        arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
        arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
        return;
    case 2:
        if (arg0->pos.y >= (s16)func_80048E6C((u8 *)arg0)) {
            arg0->fAC = 6;
            arg0->f48 = 0;
            arg0->f46 = 0;
            arg0->pos.y = func_80048E6C((u8 *)arg0);
            arg0->f35E = 0x14;
            arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
            arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
            arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
            arg0->state++;
        }
        func_8002FEA4((u8 *)arg0, -0xA0, arg0->f46, 0);
        if (arg0->pos.y >= 0) {
            arg0->pos.y = -1;
        }
        arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
        arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
        arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
        arg0->f46 = arg0->f46 + arg0->f48;
        return;
    case 3:
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
        arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
        arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
        func_8002FEA4((u8 *)arg0, -0x20, 0, 0);
        if (arg0->fA7 < 0) {
            arg0->f08 = 1;
        }
        return;
    }
}

/* Steps through state; the end of each call adds 1 to state and moves with func_8002FEA4 (f44, f46). State 0 sets fAC 9, f44 0x1E0, f46 0
 * and snaps pos.y to the ground height. 7 sets fAC 0xA, f44 0x1E0, f46 -0x120. 8, 12 and 13 set f46 to -0x40, -0xC0 and 0x170. 15 sets
 * f44 0xB0, pos.y -1, f46 0 and fAC 0xB. 26 sets f08 to 1 and snaps pos.y to the ground again. Other values only advance. */
void func_801085A4(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->fAC = 9;
        arg0->f44 = 0x1E0;
        arg0->f46 = 0;
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
        arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
        arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
        break;
    case 7:
        arg0->fAC = 0xA;
        arg0->f44 = 0x1E0;
        arg0->f46 = -0x120;
        break;
    case 8:
        arg0->f46 = -0x40;
        break;
    case 12:
        arg0->f46 = -0xC0;
        break;
    case 13:
        arg0->f46 = 0x170;
        break;
    case 15:
        arg0->f44 = 0xB0;
        arg0->pos.y = -1;
        arg0->f46 = 0;
        arg0->fAC = 0xB;
        arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
        arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
        arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
        break;
    case 26:
        arg0->f08 = 1;
        /* the ground snap repeats case 0's: written out in each arm, the original jumps to the shared tail */
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
        arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
        arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
        break;
    }
    arg0->state++;
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, 0);
}

/* Turns f56 towards the player position (func_80031BEC, rate f64) and sets f08 to 1 when the turn it returned is 0 in its low 16 bits. */
void func_801086F0(StgRec *arg0) {
    s32 temp_v0;

    temp_v0 = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->f64);
    arg0->f56 = (s16) (((u16)arg0->f56 + temp_v0) & 0xFFF);
    if (((u32)temp_v0 << 0x10) == 0) {
        arg0->f08 = 1;
    }
}

extern u8 D_80117C64[];
extern u8 D_80117C94[];
extern u8 D_80117CC4[];
extern u8 D_80117CC6[];

/* Chases the player position shifted by f366 (x) and f368 (z): turns f56 (rate 0x20, or 0xC8 when fAC is 2), puts pos.y on the ground, copies
 * pos into f1C/f20/f24, moves by f44 and steps the sound script. Sets f08 to 1 when the squared distance to the target is below f364 squared.
 * Otherwise, when pos is outside the func_80108CAC box around the StgPos at +0x348 (half-widths from the D_80117CC4 and D_80117CC6 rows at
 * f03 * 0x38), the words at +0x358 and +0x354 are pointed at tables D_80117C64 and D_80117C94 and f08 is set to 1. */
void func_80108750(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgPos target = pl->pos;
    s32 turn_rate = 0x20;
    s32 dx;
    s32 dz;
    s32 radius;

    target.x += arg0->f366;
    target.z += arg0->f368;
    if (*(u8 *)&arg0->fAC == 2) { /* the original loads fAC unsigned (lbu) */
        turn_rate = 0xC8;
    }
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&target, arg0->f56, turn_rate)) & 0xFFF;
    arg0->pos.y = func_80048E6C((u8 *)arg0);
    arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    func_80108D18(arg0);
    dx = arg0->pos.x - target.x;
    dz = arg0->pos.z - target.z;
    radius = arg0->f364;
    if (dx * dx + dz * dz < radius * radius) {
        arg0->f08 = 1;
        return;
    }
    /* f03 is reread for each use: caching it in a local changes 38 listing lines (540 -> 512 B); the & 0xFF mask is kept: without it 6 lines differ (540 -> 536 B) */
    if (!(func_80108CAC(arg0->pos, *(StgPos *)((u8 *)arg0 + 0x348), *(s16 *)(D_80117CC4 + arg0->f03 * 0x38), *(s16 *)(D_80117CC6 + arg0->f03 * 0x38)) & 0xFF)) { /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x358) = PS1_A(D_80117C64); /* PS1-layout */
        arg0->f08 = 1;
        *(u32 *)((u8 *)arg0 + 0x354) = PS1_A(D_80117C94 + arg0->f03 * 0x38); /* PS1-layout */
    }
}

extern u8 D_80117C54[];
extern u8 D_80117C74[];
extern u8 D_80117CA4[];
extern u8 D_80117CB4[];
extern u8 D_80117CC8[];
extern u8 D_80117CCA[];

/* With mask 0x08000000 set in the word at +0x388, points the words +0x358 at D_80117C74 and (when the byte +0x35D is below 2) +0x354 at
 * the D_80117CB4 row f03 * 0x38, sets f08 to 1 and returns. Otherwise it returns when f09 is 5 or 6. With mask 1 of the byte +0x35C clear, it
 * sets that mask, points +0x358 and +0x354 at D_80117C54 and the D_80117CA4 row, and sets f08 to 1 (the last three only when the byte +0x35D
 * is not 0), if the player is inside the func_80108CAC box around the StgPos at +0x348 and around pos and (fAC is not 0, or the player's f09 is
 * at least 7 or is 2 or 3). With the mask set, it clears it and repoints +0x354 at the D_80117C94 row when the player has left the +0x348 box. */
void func_8010896C(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgSubTail *sub = (StgSubTail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    u8 kind;

    if (*(u32 *)((u8 *)arg0 + 0x388) & 0x08000000) { /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x358) = PS1_A(D_80117C74); /* PS1-layout */
        if (*(u8 *)((u8 *)arg0 + 0x35D) < 2) { /* PS1-layout */
            *(u32 *)((u8 *)arg0 + 0x354) = PS1_A(D_80117CB4 + arg0->f03 * 0x38); /* PS1-layout */
        }
        arg0->f08 = 1;
        return;
    }
    kind = arg0->f09;
    /* two separate returns: `kind != 5 && kind != 6` folds into one (kind - 5) < 2 compare */
    if (kind == 5) {
        return;
    }
    if (kind == 6) {
        return;
    }
    if (!(*(u8 *)((u8 *)arg0 + 0x35C) & 1)) { /* PS1-layout */
        if ((func_80108CAC(pl->pos, *(StgPos *)((u8 *)arg0 + 0x348), *(s16 *)(D_80117CC4 + arg0->f03 * 0x38), *(s16 *)(D_80117CC6 + arg0->f03 * 0x38)) & 0xFF) /* PS1-layout */
            && (func_80108CAC(pl->pos, arg0->pos, *(s16 *)(D_80117CC8 + arg0->f03 * 0x38), *(s16 *)(D_80117CCA + arg0->f03 * 0x38)) & 0xFF)
            && (((u8)arg0->fAC != 0) || (pl->f09 >= 7) || ((u32)(pl->f09 - 2) < 2))) {
            *(u8 *)((u8 *)sub + 0x14) |= 1; /* PS1-layout */
            if (*(u8 *)((u8 *)sub + 0x15) != 0) { /* PS1-layout */
                u32 tab = PS1_A(D_80117CA4 + arg0->f03 * 0x38); /* computed before the 0x10 store, as the original orders the f03 load */
                *(u32 *)((u8 *)sub + 0x10) = PS1_A(D_80117C54); /* PS1-layout */
                *(u32 *)((u8 *)sub + 0xC) = tab; /* PS1-layout */
                arg0->f08 = 1;
            }
        }
    } else if (!(func_80108CAC(pl->pos, *(StgPos *)((u8 *)arg0 + 0x348), *(s16 *)(D_80117CC4 + arg0->f03 * 0x38), *(s16 *)(D_80117CC6 + arg0->f03 * 0x38)) & 0xFF)) { /* PS1-layout */
        *(u8 *)((u8 *)arg0 + 0x35C) &= 0xFE; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x354) = PS1_A(D_80117C94 + arg0->f03 * 0x38); /* PS1-layout */
    }
}

/* Box test on the ground plane: 1 when a lies within half-widths wx and wz of b on x and z (-w <= a - b < w, folded into one unsigned compare per axis), else 0. */
s32 func_80108CAC(StgPos a, StgPos b, s32 wx, s32 wz) {
    if ((u16)(wx + (a.x - b.x)) < (s16)wx * 2 && (u16)(wz + (a.z - b.z)) < (s16)wz * 2) {
        return 1;
    }
    return 0;
}

/* Steps a script of u16 pairs (sound id, frames): when the frame counter f378 runs out, starts the sound of the pair at the cursor (word f374/f376; id 0 is silent) at the record's position, loads the pair's frame count and steps the cursor on; a following 0xFFFF pair sends the cursor back by its next halfword times two words. */
void func_80108D18(StgRec *arg0) {
    u32 *cursor_word = (u32 *)((u8 *)arg0 + 0x374); /* PS1-layout: the cursor is the word over f374/f376 */
    u16 *script;
    u16 *cursor;
    u16 *next;
    u32 frames;

    arg0->f378--;
    if (arg0->f378 == 0) {
        script = PS1_P(u16, *cursor_word);
        if (script[0] != 0) {
            func_8001A050(script[0], &arg0->pos);
            script = PS1_P(u16, *cursor_word);
        }
        frames = script[1];
        cursor = PS1_P(u16, *cursor_word);
        next = cursor + 2;
        *cursor_word = PS1_A(next);
        arg0->f378 = frames;
        if (cursor[2] == 0xFFFF) {
            *cursor_word = PS1_A(next - cursor[3] * 2);
        }
    }
}

extern StgPos D_80117EF0;

/* Tests the box D_80117EF0 (func_80108CAC, half-widths 0xAA and 0xFA) against pos.x with pos2.z, and against pos2.x with pos.z. On a hit
 * in the first, pos.x and fix.x are restored from pos2 and fix2 and the result is 1; a hit in the second restores z the same
 * way and ORs 2 into the result. Returns the result (0 when neither hits). */
u8 func_80108DB4(StgRec *arg0) {
    StgPos p;
    s32 hit;

    hit = 0;
    p.x = ((StgMove *)arg0)->pos.x;
    p.z = ((StgMove *)arg0)->pos2.z;
    PS1_RESIDUE(p.y); /* the call copies all of p; y and w are stack residue on the PS1 */
    PS1_RESIDUE(p.w);
    /* the mask is needed: func_80108CAC is declared s32, the original tests only its low byte (without the mask 7 lines differ) */
    if (func_80108CAC(D_80117EF0, p, 0xAA, 0xFA) & 0xFF) {
        hit = 1;
        ((StgMove *)arg0)->pos.x = ((StgMove *)arg0)->pos2.x;
        ((StgMove *)arg0)->fix.x = ((StgMove *)arg0)->fix2.x;
    }
    p.x = ((StgMove *)arg0)->pos2.x;
    p.z = ((StgMove *)arg0)->pos.z;
    /* the mask is needed: without it 1 line differs and the function shrinks from 364 to 360 bytes */
    if (func_80108CAC(D_80117EF0, p, 0xAA, 0xFA) & 0xFF) {
        ((StgMove *)arg0)->pos.z = ((StgMove *)arg0)->pos2.z;
        ((StgMove *)arg0)->fix.z = ((StgMove *)arg0)->fix2.z;
        hit |= 2;
    }
    return hit; /* u8 return, as the caller's prototype: the low byte of hit */
}

extern u32 D_8011804C[];

/* Calls the handler that the table D_8011804C holds at the record's f08, with the record. */
void func_80108F20(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8011804C[arg0->f08])(arg0);
}

extern u8 D_80117EF8[];
extern u8 D_80117EFA[];
extern u8 D_80117EFC[];
extern u8 D_80117F08[];
extern u8 D_80117F14[];
extern u8 D_80117F18[];
extern u32 D_8011802C[];
void func_8002F9C4(u8 *, u8 *);
void func_80109874(StgRec *arg0);

/* Sets up a record from per-type tables of 0x2C-byte rows indexed by f03 (D_80117EF8 and the
 * arrays after it). Clears the words at +0xBC and +0xC8 and fC0 and fC4, ORs 6 into f00 and sets
 * f78 to the address of the D_80117F08 row. Rotates (0, 0, -0x1000) by the matrix at +0x8C
 * (ApplyMatrix, VectorNormal) and keeps the result at +0xCC. Two row values (the first is also
 * stored in f6E) scale that vector >> 4 into f44/f46/f48 and f4C/f4E/f50. Then calls
 * func_8002F9C4, copies pos to +0xAC and to the fixed-point words, copies fix and pos to fix2
 * and pos2, fills the trail slots at +0xD4..+0xEC (each from the one before), sets fB4 to
 * 0x808080, adds 1 to f08, loads f0B from a row byte, calls func_80109874 and then the handler
 * D_8011802C[D_80117F14 row byte](rec). */
void func_80108F5C(StgRec *arg0) {
    SVECTOR sv;
    VECTOR dir;
    VECTOR out;
    s32 tv;
    s32 m; /* the sign-extended copy of tv, a separate s32 local: an s16 local gets another register */
    /* unused frame slot shared with the sibling functions st06:func_8011B5F0, st0b:func_8010E8DC, st10:func_80109AA8 (in other stage overlays): the same 104 B frame, registers saved at sp+88/92/96/100, unused local area sp+36..39 */
    s32 pad[8]; /* unused: the original frame is 0x20 bytes larger */

    *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout */
    arg0->fC0 = 0;
    arg0->fC4 = 0;
    *(u32 *)((u8 *)arg0 + 0xC8) = 0; /* PS1-layout */
    arg0->f00 |= 6;
    arg0->f78 = PS1_A(D_80117F08) + arg0->f03 * 0x2C;
    sv.vx = 0;
    sv.vy = 0;
    sv.vz = -0x1000;
    ApplyMatrix((MATRIX *)((u8 *)arg0 + 0x8C) /* PS1-layout */, &sv, &out);
    VectorNormal(&out, &dir);
    sv.vx = dir.vx;
    sv.vy = dir.vy;
    sv.vz = dir.vz;
    *(SVECTOR *)((u8 *)arg0 + 0xCC) = sv; /* PS1-layout */
    tv = *(u16 *)(D_80117EFA + arg0->f03 * 0x2C);
    arg0->f6E = tv;
    m = (s16)tv; /* kept as written: cast `(s16)` removed changes 13 lines (936 -> 932 B) */
    arg0->f44 = (sv.vx * m) >> 4; /* kept as written: reread `sv.vx` x2 cached in a local changes 21 lines (936 -> 932 B) */
    arg0->f46 = (sv.vy * m) >> 4; /* kept as written: reread `sv.vy` x2 cached in a local: 26 differing lines */
    arg0->f48 = (sv.vz * m) >> 4; /* kept as written: reread `sv.vz` x2 cached in a local: 29 differing lines */
    m = *(s16 *)(D_80117EFC + arg0->f03 * 0x2C);
    arg0->f4C = (sv.vx * m) >> 4;
    arg0->f4E = (sv.vy * m) >> 4;
    arg0->f50 = (sv.vz * m) >> 4;
    arg0->f02 = D_80117EF8[arg0->f03 * 0x2C];
    func_8002F9C4((u8 *)arg0, PS1_P(u8, PS1_A(D_80117F08) - 0xF + arg0->f03 * 0x2C));
    *(u16 *)((u8 *)arg0 + 0xAC) = arg0->pos.x; /* PS1-layout */
    arg0->fAE = arg0->pos.y;
    arg0->fB0 = arg0->pos.z;
    arg0->f1C = (u32)(s32)arg0->pos.x << 0x10; /* store order kept for the match (the halfword copies first) */
    arg0->f02 = 0;
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    /* each slot is copied from the one before it, not all from arg0->pos: that changes 12 lines */
    *(StgPos *)((u8 *)arg0 + 0xD4) = arg0->pos; /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xDC) = *(StgPos *)((u8 *)arg0 + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xE4) = *(StgPos *)((u8 *)arg0 + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xEC) = *(StgPos *)((u8 *)arg0 + 0xE4); /* PS1-layout */
    arg0->fB4 = 0x808080;
    arg0->f08 = arg0->f08 + 1;
    arg0->f0B = D_80117F18[arg0->f03 * 0x2C];
    func_80109874(arg0);
    PS1_FN(StgFn, D_8011802C[D_80117F14[arg0->f03 * 0x2C]])(arg0);
}

void func_80109A38(u8 *);
void func_8010991C(StgRec *);
extern u8 D_80117EFE[];
extern u8 D_80117F00[];
extern u8 D_80117F04[];
extern u8 D_80117F1A[];
extern u8 D_80117F1C[];
extern u32 D_80118034[];
extern u32 D_8011803C[];

/* Per-frame step of a homing projectile (the 0x2C-byte table row is picked by f03): a hit test (func_80037694) with the row's argument; a hit other than 0x7FFF, or one
 * of 0x7FFF whose mask (row +0xC) overlaps fC4, ends it with the row's end handler (D_8011803C) and func_800318D8. Otherwise it shifts the four-entry position trail at
 * +0xD4, counts f0B down and, while that lasts, steers: the vector to the target (the position whose address is at fB8; shifted down by 2 when a component is large) is
 * normalised (VectorNormalS) and the heading at +0xCC is turned toward it by func_80033F04 with the row's two limits; the velocity f44..f48 is that heading times the speed f6E
 * (>> 4), the speed grows by the row's step up to its limit, the fixed position moves by the velocity (<< 8) and the halfword position is copied from it. Then the rotation and
 * the collision primitive are updated and the row's per-frame handler (D_80118034) runs. When f0B runs out it runs the end handler and frees the object. The projectile is
 * unidentified, so it keeps its address name. */
void func_80109304(StgRec *proj) {
    SVECTOR heading;
    SVECTOR dir;
    s32 to_target[3];
    s32 hit;
    s32 speed;
    s32 speed_max;
    s32 turn_a;
    s32 turn_b;
    u16 hx;
    u16 hy;
    u16 hz;

    hit = func_80037694((u8 *)proj, D_80117F1A[proj->f03 * 0x2C]);
    if (hit != 0) {
        if (hit != 0x7FFF) {
            goto done;
        }
        if (proj->fC4 & *(u32 *)(D_80117F1C + proj->f03 * 0x2C)) {
            PS1_FN(StgFn, D_8011803C[D_80117F14[proj->f03 * 0x2C]])(proj);
            func_800318D8((u8 *)proj);
        }
    }
    ((StgMove *)proj)->fix2 = ((StgMove *)proj)->fix;
    ((StgMove *)proj)->pos2 = ((StgMove *)proj)->pos;
    *(StgPos *)((u8 *)proj + 0xEC) = *(StgPos *)((u8 *)proj + 0xE4); /* PS1-layout */
    *(StgPos *)((u8 *)proj + 0xE4) = *(StgPos *)((u8 *)proj + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)proj + 0xDC) = *(StgPos *)((u8 *)proj + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)proj + 0xD4) = proj->pos; /* PS1-layout */
    if (proj->f0B-- != 0) {
        to_target[0] = PS1_P(StgPos, proj->fB8)->x - proj->pos.x;
        to_target[1] = PS1_P(StgPos, proj->fB8)->y - proj->pos.y;
        to_target[2] = PS1_P(StgPos, proj->fB8)->z - proj->pos.z;
        if ((u32)(to_target[0] + 0x687E) > 0xD0FC || (u32)(to_target[1] + 0x687E) > 0xD0FC || (u32)(to_target[2] + 0x687E) > 0xD0FC) {
            to_target[0] >>= 2;
            to_target[1] >>= 2;
            to_target[2] >>= 2;
        }
        PS1_RESIDUE(dir.pad); /* VectorNormalS writes vx/vy/vz only; func_80033F04 may copy the whole vector */
        VectorNormalS((VECTOR *)to_target, &dir);
        turn_a = *(s32 *)(D_80117F00 + proj->f03 * 0x2C);
        turn_b = *(s32 *)(D_80117F04 + proj->f03 * 0x2C);
        func_80033F04(&heading, &dir, (SVECTOR *)((u8 *)proj + 0xCC), turn_a, turn_b); /* PS1-layout */
        *(SVECTOR *)((u8 *)proj + 0xCC) = heading; /* PS1-layout */
        speed = proj->f6E;
        proj->f44 = (heading.vx * speed) >> 4;
        proj->f46 = (heading.vy * speed) >> 4;
        proj->f48 = (heading.vz * speed) >> 4;
        speed = proj->f6E + *(s16 *)(D_80117EFC + proj->f03 * 0x2C);
        speed_max = *(u16 *)(D_80117EFE + proj->f03 * 0x2C);
        if (speed >= speed_max) {
            proj->f6E = speed_max;
        } else {
            proj->f6E = speed;
        }
        func_8010991C(proj);
        proj->f1C += (u32)(s32)proj->f44 << 8;
        proj->f20 += (u32)(s32)proj->f46 << 8;
        proj->f24 += (u32)(s32)proj->f48 << 8;
        hx = *(u16 *)((u8 *)proj + 0x1E); /* PS1-layout: the high halfword of the word at +0x1C */
        hy = *(u16 *)((u8 *)proj + 0x22); /* PS1-layout */
        hz = *(u16 *)((u8 *)proj + 0x26); /* PS1-layout */
        proj->pos.x = hx;
        *(u16 *)((u8 *)proj + 0xAC) = hx; /* PS1-layout */
        proj->pos.y = hy;
        proj->fAE = hy;
        proj->pos.z = hz;
        proj->fB0 = hz;
    } else {
done:
        PS1_FN(StgFn, D_8011803C[D_80117F14[proj->f03 * 0x2C]])(proj);
        func_800318D8((u8 *)proj);
        return;
    }
    func_80109874(proj);
    func_80109A38((u8 *)proj);
    PS1_FN(StgFn, D_80118034[D_80117F14[proj->f03 * 0x2C]])(proj);
}

void func_8010977C(StgRec *arg0) {}

/* Plays sound 0x144 at the record's position (func_8001A050). */
void func_80109784(StgRec *arg0) {
    func_8001A050(0x144, &arg0->pos);
}

/* Sets f0C to 0xA and plays sound 0x141 at the record's position. */
void func_801097A8(StgRec *arg0) {
    arg0->f0C = 0xA;
    func_8001A050(0x141, &arg0->pos);
}

void func_801097D8(StgRec *arg0) {}

/* When f0C is not 0, plays sound 0x142 at the position if f0C is 1, then decrements f0C. */
void func_801097E0(StgRec *arg0) {
    if (arg0->f0C != 0) {
        if (arg0->f0C == 1) {
            func_8001A050(0x142, &arg0->pos);
        }
        arg0->f0C--;
    }
}

/* One-line wrapper for func_801099CC(rec). */
void func_80109834(StgRec *arg0) {
    func_801099CC(arg0);
}

/* One-line wrapper for func_801099CC(rec). */
void func_80109854(StgRec *arg0) {
    func_801099CC(arg0);
}

extern u8 D_80117F17[];
extern u8 D_80117F19[];

/* Registers the record through func_800341BC(pos, D_80117F17 row byte, 0, 0x8000, f01, the word
 * at +0xC4, D_80117F19 row byte ORed with 0x040A0000, 0, 0x80), then clears fC4. */
void func_80109874(StgRec *arg0) {
    func_800341BC((u8 *)&arg0->pos, D_80117F17[arg0->f03 * 0x2C], 0, 0x8000, arg0->f01, (u8 *)arg0 + 0xC4, /* PS1-layout */ D_80117F19[arg0->f03 * 0x2C] | 0x040A0000, 0, 0x80);
    arg0->fC4 = 0;
}

/* Builds the rotation of the matrix at +0x8C from the velocity (f44, f46, f48 as s16). The x
 * angle is ratan2(f46, SquareRoot0(f44^2 + f48^2)), the y angle ratan2(f44, f48) + 0x800 and
 * z is 0. RotMatrixYXZ fills the matrix, then ScaleMatrix with 0x200 on all three axes. */
void func_8010991C(StgRec *arg0) {
    SVECTOR sp10;
    VECTOR sp18;
    MATRIX *temp_s1;
    s16 temp_s0;
    s16 temp_s2;

    temp_s2 = arg0->f44;
    temp_s0 = arg0->f48;
    sp10.vx = ratan2(arg0->f46, SquareRoot0((temp_s2 * temp_s2) + (temp_s0 * temp_s0)));
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    sp10.vy = ratan2(temp_s2, temp_s0) + 0x800;
    sp10.vz = 0;
    sp18.vz = 0x200;
    sp18.vy = 0x200;
    sp18.vx = 0x200;
    RotMatrixYXZ(&sp10, temp_s1);
    ScaleMatrix(temp_s1, &sp18);
}

u8 *func_80031618(void);
/* Takes a record from func_80031618. When one comes back, sets its kind to 5, f2 to 0x80, f3 to
 * 0x42 and copies the position of this record into its f38. */
void func_801099CC(void *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0x42;
        fx->f38.x = ((StgMove *)arg0)->pos.x;
        fx->f38.y = ((StgMove *)arg0)->pos.y;
        fx->f38.z = ((StgMove *)arg0)->pos.z;
    }
}

u32 *func_8002D464(void);
extern u8 D_80118044[];

/* Four times: takes a packet buffer from func_8002D464 and fills words 1-9 from the two words at +0xD4/+0xD8 of
 * the record (stride 8 per row) and the byte pair at D_80118044 + 2 * row. What the packets are is not read. */
#ifdef NON_MATCHING
/* FUNCTIONAL: 8 lines off the asm, same size: only the s2/s3 allocation of the table index and the record
 * pointer differs (the 224 B family, docs/hard-m7-stagefam6.md). */
void func_80109A38(u8 *obj) {
    u32 *packet;
    s32 count;
    u32 idx;
    u32 u;
    u32 v;
    u32 entry;

    for (count = 0, idx = 0; count < 4; count++) {
        u = D_80118044[idx];
        v = D_80118044[idx + 1];
        idx += 2;
        packet = func_8002D464();
        packet[1] = 0x2E808080;
        entry = PS1_A(obj) + count * 8; /* PS1-layout: four two-word entries from record offset 0xD4, stride 8 */
        packet[2] = *PS1_P(u32, entry + 0xD4);
        packet[4] = *PS1_P(u32, entry + 0xD8);
        packet[3] = 0x3D480000 | (v << 8) | u;
        packet[5] = 0x2E0000 | (v << 8) | (u + 0x1F);
        packet[7] = ((v + 0x1F) << 8) | u;
        packet[9] = ((v + 0x1F) << 8) | (u + 0x1F);
        packet[6] = 0x14;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_80107898", func_80109A38);
#endif

extern u32 D_80118070[];
/* Copies pos, fix and rot into pos2, fix2 and rot2, then calls the handler D_80118070[f08]
 * with the record. */
void func_80109B18(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80118070[arg0->f08])(arg0);
}

extern u8 D_80118058[12];
extern u8 D_80118059[11];
extern u8 D_80118064[12];
extern u8 D_80118065[11];
/* Sets up the effect record that st05's func_801204C4 steps from its table st05's D_80131CDC (state 0): bits 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of D_80118058 (flag 8 clear) / D_80118064 with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect func_800341BC on +0xBC and sets the state f08 to 2 when func_80049C24 returns nonzero, else to the next one.
 * The same function as st05's func_80120560 (identical asm: tools/families.py). */
void func_80109BB4(StgRec *arg0) {
    u32 flags;

    arg0->f00 |= 0x22;
    *(u16 *)((u8 *)arg0 + 0x9A) = 0; /* PS1-layout */
    /* `arg0->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    flags = arg0->f0F;
    if (!(flags & 1)) {
        *((u8 *)arg0 + 0x96) = 0x40; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = 0x80; /* PS1-layout */
        if (!(arg0->f0F & 0x10)) {
            arg0->f8C = 0x2C808080;
        } else {
            arg0->f8C = 0x2C6060C0;
        }
        arg0->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            *((u8 *)arg0 + 0x96) = D_80118058[0]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_80118059[0]; /* PS1-layout */
        } else {
            *((u8 *)arg0 + 0x96) = D_80118064[0]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_80118065[0]; /* PS1-layout */
        }
        arg0->f8C = 0x2C808080;
        arg0->f88 = 0x3D48000E;
    }
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    if (!(arg0->f0F & 2)) {
        *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
        if (!(arg0->f0F & 0x10)) {
            arg0->f0E = 4;
        } else {
            arg0->f0E = 0x20;
        }
    } else {
        *(u16 *)((u8 *)arg0 + 0x98) = 0x10; /* PS1-layout */
        arg0->f0E = 8;
    }
    if (!(arg0->f0F & 0x20)) {
        arg0->f0B = 0xF0;
    } else {
        arg0->f0B = 0x4B;
    }
    arg0->f10 = 0;
    arg0->f78 = 0;
    *(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ = 0;
    func_800341BC((u8 *)&arg0->pos, *(u16 *)((u8 *)arg0 + 0x98) /* PS1-layout */, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xBC /* PS1-layout */,
                  *(s8 *)&arg0->f0E | 0x08000000, 0, 0x80);
    if (func_80049C24((u8 *)arg0) != 0) {
        arg0->f08 = 2;
    } else {
        arg0->f08 = arg0->f08 + 1;
    }
}

void func_8002CA10(void *, s32, s32, s32);
void func_80037738(s32 a, s32 b);
s32 func_80049C24(u8 *);
extern u8 D_80118059[11]; /* the odd bytes of D_80118058 */
extern u8 D_80118065[11]; /* the odd bytes of D_80118064 */

void func_80109D78(StgRec *arg0) {
    s32 temp_v0;
    u32 idx;
    u32 temp_a1;
    /* Widening `temp_v1`: u8 -> u32: formlint 19 differing lines, size 616 -> 608 B. */
    /* Widening `temp_v1`: u8 -> s32: formlint 18 differing lines, size 616 -> 612 B. */
    u8 temp_v1;

    temp_a1 = arg0->f0F;
    temp_v1 = arg0->f0B - 1;
    arg0->f0B = temp_v1;
    if (!(temp_a1 & 1)) {
        *(u16 *)((u8 *)arg0 + 0x9A) = (*(u16 *)((u8 *)arg0 + 0x9A) + 8) & 0x3F; /* PS1-layout */
    } else {
        idx = (0xF0 - temp_v1) % 6;
        if (!(temp_a1 & 8)) {
            *(u8 *)((u8 *)arg0 + 0x96) = D_80118058[idx * 2]; /* PS1-layout */
            *(u8 *)((u8 *)arg0 + 0x97) = D_80118059[idx * 2]; /* PS1-layout */
        } else {
            *(u8 *)((u8 *)arg0 + 0x96) = D_80118064[idx * 2]; /* PS1-layout */
            *(u8 *)((u8 *)arg0 + 0x97) = D_80118065[idx * 2]; /* PS1-layout */
        }
        arg0->f8C = 0x2C808080;
        func_8002CA10(&arg0->pos, 0x30, 0x200, 0);
    }
    if ((arg0->f0B != 0) && (arg0->pos.y < 0)) {
        /* Caching arg0->f44: formlint 17 differing lines. */
        arg0->f44 = arg0->f44 + arg0->f4C;
        /* Caching arg0->f46: formlint 16 differing lines. */
        arg0->f46 = arg0->f46 + arg0->f4E;
        /* Caching arg0->f48: formlint 21 differing lines. */
        arg0->f48 = arg0->f48 + arg0->f50;
        ((StgMove *)arg0)->fix.x += (u32)(s32)arg0->f44 << 8;
        ((StgMove *)arg0)->fix.y += (u32)(s32)arg0->f46 << 8;
        ((StgMove *)arg0)->fix.z += (u32)(s32)arg0->f48 << 8;
        func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values);
        *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    } else {
        arg0->f00 = 0;
        func_800318D8((u8 *)arg0);
    }
    if (*(u32 *)((u8 *)arg0 + 0xBC) & 0x02000000) { /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout */
        arg0->f08++;
        return;
    }
    func_800341BC((u8 *)&arg0->pos, *(u16 *)&arg0->f98, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xBC, /* PS1-layout */
                  *(s8 *)&arg0->f0E | 0x08000000, 0, 0x80);
    *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout */
    temp_v0 = func_80049C24((u8 *)arg0);
    if (temp_v0 != 0) {
        arg0->f08++;
    }
    if (!(arg0->f0F & 4)) {
        func_80037738(temp_v0, 0x28);
    }
}

void func_8010A04C(StgRec *arg0, StgFx *arg1);
void func_8010A08C(StgRec *arg0, StgFx *arg1);
/* Takes a record from func_80031618. When one comes back, calls func_8010A04C if f0F has mask 1
 * and func_8010A08C otherwise, and clears f00 either way. When none comes back only f00 is
 * cleared. Ends with func_800318D8 on this record in every case. */
void func_80109FE0(StgRec *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        /* f00 = 0 is stored in each arm (a shared store after the if compiles differently) */
        if (arg0->f0F & 1) {
            func_8010A04C(arg0, fx);
            arg0->f00 = 0;
        } else {
            func_8010A08C(arg0, fx);
            arg0->f00 = 0;
        }
    } else {
        arg0->f00 = 0;
    }
    func_800318D8((u8 *)arg0);
}

/* Fills the effect record fx with kind 7, f2 = 0x80, f3 = 0x42 and the position of this record
 * in its f38. */
void func_8010A04C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

/* Fills the effect record fx with kind 3, f2 = 0x83, f3 = 0, f1C = pos.x, f1E = -1 and
 * f20 = pos.z. */
void func_8010A08C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

extern u32 D_80118094[];

/* Runs the state handler of a stage record: calls the function that the table D_80118094 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010A0BC(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80118094[obj->f08])(obj);
}

/* Initializes a record. Sets f08 = 1, f0B = 0x18, the bytes at +0x96/+0x97 to 0x60/0x20, the
 * halfword at +0x98 to 8, ORs 2 into f00 and sets f88/f8C to constants. The high halfwords of
 * the words at +0x1E/+0x22/+0x26 become pos and the copy at +0x90..+0x94. Clears f09, state,
 * f0C, f0E, f0F, fCC and f9C, copies fix and pos to fix2 and pos2 and plays sound 0xF0. */
void func_8010A0F8(StgRec *arg0) {
    s32 x;
    s32 y;
    s32 z;

    arg0->f08 = 1;
    arg0->f0B = 0x18;
    *(u8 *)((u8 *)arg0 + 0x96) = 0x60; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0x97) = 0x20; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x98) = 8; /* PS1-layout */
    arg0->f00 |= 2;
    arg0->f88 = 0x3D48002E;
    arg0->f8C = 0x2E40E040;
    x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0C = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    arg0->fCC = 0;
    arg0->pos.x = x;
    *(u16 *)((u8 *)arg0 + 0x90) = x; /* PS1-layout */
    arg0->pos.y = y;
    *(u16 *)((u8 *)arg0 + 0x92) = y; /* PS1-layout */
    arg0->pos.z = z;
    *(u16 *)((u8 *)arg0 + 0x94) = z; /* PS1-layout */
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f9C = 0;
    func_8001A050(0xF0, &arg0->pos);
}

StgPos *func_8010A78C(StgPos *arg0, StgRec *arg1);
void func_8010A924(StgRec *, u16, u8);
/* Adds 1 to fCC and copies pos to the halfwords at +0x90..+0x94. When f0B is 0, sets f0C = 1,
 * adds 1 to f08, stores the direction func_8010A78C returns at +0xA4 and plays sound 0xF1.
 * Otherwise calls func_8010A924(rec, pos.z, f0B). */
void func_8010A1EC(StgRec *arg0) {
    StgPos out;
    u16 temp_a1;

    arg0->fCC = arg0->fCC + 1;
    ((StgPos *)((u8 *)arg0 + 0x90))->x = arg0->pos.x; /* PS1-layout */
    ((StgPos *)((u8 *)arg0 + 0x90))->y = arg0->pos.y; /* PS1-layout */
    temp_a1 = arg0->pos.z;
    ((StgPos *)((u8 *)arg0 + 0x90))->z = temp_a1; /* PS1-layout */
    if (arg0->f0B == 0) {
        arg0->f0C = 1;
        arg0->f08 = (u8)(arg0->f08 + 1);
        func_8010A78C(&out, arg0);
        *(StgPos *)((u8 *)arg0 + 0xA4) = out; /* PS1-layout */
        func_8001A050(0xF1, &arg0->pos);
        return;
    }
    func_8010A924(arg0, temp_a1, arg0->f0B);
}

extern u32 D_80118088[3];
void Stg_row_prims_emit(u8 *obj);
extern u32 D_8011807C[3];
/* The same function as st0a's func_80110438 (identical asm: tools/families.py). */
void func_8010A298(StgRec *arg0) {
    SVECTOR sp28;
    StgPos sp30;
    s32 ret;

    ret = func_80049C24((u8 *)arg0);
    if (ret != 0) {
        func_80037738(ret, D_80118088[arg0->f0D]);
    }
    if (ret != 0 || (arg0->f9C & 0x02000000)) {
        arg0->f0B = 0x18;
        arg0->fCC = 0;
        arg0->f08 = arg0->f08 + 1;
        func_8001A050(0xF2, &arg0->pos);
        return;
    }
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    if (arg0->f0C >= 0) {
        *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xD4) = arg0->pos; /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xDC) = *(StgPos *)((u8 *)arg0 + 0xD4); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xE4) = *(StgPos *)((u8 *)arg0 + 0xDC); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xEC) = *(StgPos *)((u8 *)arg0 + 0xE4); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xF4) = *(StgPos *)((u8 *)arg0 + 0xEC); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xFC) = *(StgPos *)((u8 *)arg0 + 0xF4); /* PS1-layout */
        return;
    }
    arg0->f0B = arg0->f0B - 1; /* reread, not cached in a local: a local is 14 differing lines, 1088 -> 1084 B (formlint) */
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        func_8010A78C(&sp30, arg0);
        func_80033F04(&sp28, (SVECTOR *)&sp30, (SVECTOR *)((u8 *)arg0 + 0xA4) /* PS1-layout */, 0x32, 0x0FFFB10B);
        *(StgPos *)((u8 *)arg0 + 0xA4) = *(StgPos *)&sp28; /* PS1-layout */
        arg0->f44 = (sp28.vx * 0x19) >> 2;
        arg0->f46 = (sp28.vy * 0x19) >> 2;
        arg0->f48 = (sp28.vz * 0x19) >> 2; /* stored before the position update */
        arg0->f1C = arg0->f1C + ((u32)(s32)arg0->f44 << 8);
        arg0->f20 = arg0->f20 + ((u32)(s32)arg0->f46 << 8);
        arg0->f24 = arg0->f24 + ((u32)(s32)arg0->f48 << 8);
        func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values);
        Stg_row_prims_emit((u8 *)arg0);
        *(StgPos *)((u8 *)arg0 + 0xFC) = *(StgPos *)((u8 *)arg0 + 0xF4); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xF4) = *(StgPos *)((u8 *)arg0 + 0xEC); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xEC) = *(StgPos *)((u8 *)arg0 + 0xE4); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xE4) = *(StgPos *)((u8 *)arg0 + 0xDC); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xDC) = *(StgPos *)((u8 *)arg0 + 0xD4); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xD4) = arg0->pos; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    }
    if (arg0->f00 & 1) {
        func_800341BC((u8 *)&arg0->pos, 0xC0, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C /* PS1-layout */, D_8011807C[arg0->f0D] | 0x49000000, 0, 0x80);
    }
    arg0->f9C = 0;
}

void func_8010ABC0(u8 *);
/* A fade-out step of an actor's colour word (the 0x2E polygon code over three bytes): while the counter fCC is below 4 the colour fades by 0x10
 * (red and blue) and 0x38 (green) per step; then the colour is reset and bit 1 of the flags cleared. The byte at 0x0B then picks func_800318D8
 * (0) or the next handler.
 * The same function as st0a's func_80110878 (identical asm: tools/families.py). */
void func_8010A6D8(StgRec *arg0) {
    u8 c; /* NEEDED: a byte (as a word 176 B against 180, 4 lines differ) */
    s32 g;

    if ((u32)arg0->fCC < 4) {
        c = 0x40 - arg0->fCC * 0x10;
        g = 0xE0 - arg0->fCC * 0x38;
        arg0->f8C = 0x2E000000 | ((u32)c << 16) | ((g & 0xFF) << 8) | c;
    } else {
        arg0->f8C = 0x2E000000;
        arg0->f00 &= 0xFD;
    }
    arg0->fCC = arg0->fCC + 1;
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        func_8010ABC0((u8 *)arg0);
    }
}

/* Sets d to the player's position minus the record's. When any component of d plus 0x687E is
 * above 0xD0FC as an unsigned value, all three are shifted right by 2. VectorNormalS then
 * gives the direction, which is stored in *out and returned. */
StgPos *func_8010A78C(StgPos *arg0, StgRec *arg1) {
    SVECTOR dir;
    VECTOR d;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    d.vx = pl->pos.x - arg1->pos.x;
    d.vy = pl->pos.y - arg1->pos.y;
    d.vz = pl->pos.z - arg1->pos.z;
    if ((u32)(d.vx + 0x687E) > 0xD0FC || (u32)(d.vy + 0x687E) > 0xD0FC || (u32)(d.vz + 0x687E) > 0xD0FC) {
        d.vx >>= 2;
        d.vy >>= 2;
        d.vz >>= 2;
    }
    /* VectorNormalS writes vx, vy, vz only: the fourth halfword copied below is original stack residue */
    PS1_RESIDUE(dir.pad);
    VectorNormalS(&d, &dir);
    *arg0 = *(StgPos *)&dir;
    return arg0;
}

/* Stg_row_prims_emit: fills six packets taken from func_8002D464 (the game's packet allocator), one per index k = 0..5, with fixed words (+0x04 0x2E80C080,
 * +0x0C 0x3D482080, +0x14 0x2E209F, +0x1C 0x3F80, +0x24 0x3F9F, +0x20 0), the two words at obj + 0xD4 + 8*k and +0xD8 + 8*k copied to +0x08 and +0x10, and
 * the word 0xC0 - 0x18*k at +0x18, so the six packets sit 0x18 apart. What the packet kind and its fields are is not known (the layout looks like a textured quad). */
void Stg_row_prims_emit(u8 *obj) {
    u32 *packet;
    s32 count;
    u32 index;
    u32 entry;

    count = 0;
    do {
        packet = (u32 *)func_8002D464();
        index = count & 0xFF;
        packet[1] = 0x2E80C080;
        /* codegen: the entry address is formed as a PS1 address (scaled index first), a pointer add puts the base first */
        entry = index * 8 + PS1_A(obj); /* PS1-layout: six two-word entries from record offset 0xD4, stride 8 */
        packet[2] = *PS1_P(u32, entry + 0xD4);
        packet[4] = *PS1_P(u32, entry + 0xD8);
        packet[3] = 0x3D482080;
        packet[5] = 0x2E209F;
        packet[7] = 0x3F80;
        packet[9] = 0x3F9F;
        packet[6] = 0xC0 - index * 0x18;
        packet[8] = 0;
        count += 1;
    } while ((u32)(count & 0xFF) < 6U);
}

#ifdef NON_MATCHING
extern s16 D_801180A4[];
/* Reads the 24 ring rows, emits packets inside their open time windows,
 * and retires rows at the upper boundary while widening the effect. */
void func_8010A924(StgRec *effect, u16 unused_z, u8 unused_count) {
    s32 row;
    (void)unused_z;
    (void)unused_count;
    for (row = 0; row < 24; row++) {
        s16 time = (s16)effect->fCC;
        s16 start = D_801180A4[row * 4];
        if (start < time && time < start + 16) {
            u32 *packet = func_8002D464();
            s32 delta = (u32)effect->fCC - (u16)D_801180A4[row * 4];
            s16 age = (s16)delta;
            s32 angle = ((u16)D_801180A4[row * 4 + 2] + age * 24) & 0xfff;
            s32 height = D_801180A4[row * 4 + 3];
            s32 radius = D_801180A4[row * 4 + 1];
            s32 rise = (u32)height - (u32)delta * (u32)(height / 16);
            s16 radial = (u32)radius - (u32)delta * (u32)(radius / 16);
            s32 red = age < 8 ? (age + 1) * 12 : 0x60;
            s32 green = age < 8 ? (age + 1) * 28 : 0xe0;
            s16 x = (u16)effect->pos.x + ((rsin(angle) * (s32)radial) >> 12);
            s16 z = (u16)effect->pos.z + ((rcos(angle) * (s32)radial) >> 12);
            s16 y = (u16)effect->pos.y + (u32)rise;
            packet[1] = 0x2e000000 | ((red & 0xff) << 16) | ((green & 0xff) << 8) | (red & 0xff);
            packet[2] = ((u32)(u16)y << 16) + (u32)(s32)x;
            packet[3] = 0x3d482040;
            packet[4] = (s32)z;
            packet[5] = 0x2e205f;
            packet[6] = 0x40;
            packet[7] = 0x3f40;
            packet[8] = 0;
            packet[9] = 0x3f5f;
            time = age;
        }
        if (time == (s32)D_801180A4[row * 4] + 16) {
            u16 width;
            effect->f0B--;
            memcpy(&width, (u8 *)effect + 0x98 /* PS1-layout */, sizeof(width));
            width += 8;
            memcpy((u8 *)effect + 0x98 /* PS1-layout */, &width, sizeof(width));
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_80107898", func_8010A924);
#endif

#ifdef NON_MATCHING
/* Emits ring packets with the row-dependent rise and fade, then decrements
 * the active-row count at each row's terminal time. */
void func_8010ABC0(u8 *record) {
    StgRec *effect = (StgRec *)record;
    s32 row;
    for (row = 0; row < 24; row++) {
        s32 start = D_801180A4[row * 4];
        if ((u32)effect->fCC < (u32)(start + 16)) {
            u32 *packet = func_8002D464();
            u32 elapsed = effect->fCC;
            s32 height_limit = D_801180A4[row * 4 + 3];
            s32 radius = D_801180A4[row * 4 + 1];
            s32 angle = (s16)D_801180A4[row * 4 + 2];
            s32 red, green;
            u32 height, radial;
            s16 x, y, z;
            start = D_801180A4[row * 4];
            if (elapsed < (u32)start) {
                red = 0x60;
                green = 0xe0;
                height = elapsed * (u32)(height_limit / 16);
                radial = elapsed * (u32)(radius / 16);
            } else {
                u32 delta = elapsed - (u32)start;
                s16 age = (s16)delta;
                red = 0x60 - age * 6;
                green = -0x20 - age * 14;
                height = (u32)start * (u32)(height_limit / 16) + delta * (u32)(height_limit / 32);
                radial = (u32)start * (u32)(radius / 16) + delta * (u32)(radius / 32);
            }
            x = (u16)effect->pos.x + ((rsin(angle) * (s32)(s16)radial) >> 12);
            z = (u16)effect->pos.z + ((rcos(angle) * (s32)(s16)radial) >> 12);
            y = (u16)effect->pos.y + height;
            packet[1] = 0x2e000000 | ((red & 0xff) << 16) | ((green & 0xff) << 8) | (red & 0xff);
            packet[2] = ((u32)(u16)y << 16) + (u32)(s32)x;
            packet[3] = 0x3d482040;
            packet[4] = (s32)z;
            packet[5] = 0x2e205f;
            packet[6] = 0x30;
            packet[7] = 0x3f40;
            packet[8] = 0;
            packet[9] = 0x3f5f;
        }
        if ((u32)effect->fCC == (u32)(D_801180A4[row * 4] + 16))
            effect->f0B--;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_80107898", func_8010ABC0);
#endif

extern u32 D_80118164[];

/* Calls the handler D_80118164[f3] with the record (f3 is the byte at +3 of the effect record). */
void func_8010AEBC(ObjHdr *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_80118164[arg0->f3])(arg0);
}

extern u32 D_8011816C[];
/* The state handlers of this table are declared on a bare record pointer (func_8010B320 takes u8 *). */
typedef void StgRawFn(u8 *);

/* Copies pos, fix and rot to pos2, fix2 and rot2 and calls the handler D_8011816C[f08]. Then
 * builds the matrix at +0x8C from rot (RotMatrixYXZ, ScaleMatrix with 0x200 on each axis) and
 * copies pos to +0xAC. If f00 has mask 1 calls func_80051B68(rec, 1, -1, 0x01000008), and if it
 * has mask 2 calls func_8002C8CC(rec, 0x104, 0x200, 1). */
void func_8010AEF8(StgFx *h) {
    s32 sp10[3];
    MATRIX *m;

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgRawFn, D_8011816C[((StgRec *)h)->f08])((u8 *)h);
    m = (MATRIX *)((u8 *)h + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)&((StgMove *)h)->rot, m);
    sp10[0] = 0x200;
    sp10[1] = 0x200;
    sp10[2] = 0x200;
    ScaleMatrix(m, (VECTOR *)sp10);
    *(StgPos *)((u8 *)h + 0xAC) = ((StgRec *)h)->pos; /* PS1-layout */
    if (((StgRec *)h)->f00 & 1) {
        func_80051B68((u8 *)h, 1, -1, 0x01000008);
    }
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x104, 0x200, 1);
    }
}

extern u8 D_80118214[];
extern u8 D_80118220[];
void func_8010B158(u8 *);
/* Setup. Copies pos to +0xAC, zeroes f54, f56, f58, the words at +0x44, +0x48, +0x64 and +0x74
 * and f70, sets f4C = 2, calls func_8002F9C4(rec, NULL), sets the byte at +0xEC to 1 and the
 * halfword at +0xEA to 0x140. Builds the matrix at +0x8C from the angles at +0x54 (RotMatrixYXZ,
 * ScaleMatrix 0x200 on each axis), sets f6E = 0x400, f78 = D_80118214, f10 = D_80118220,
 * f08 = 1, f09 = 0, fB4 = 0x808080, the byte at +0xEE to 0xF and +0xEF..+0xF2 to 0, then
 * calls func_8010B158. */
void func_8010B040(u8 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 sp10[3];

    *(StgPos *)((u8 *)arg0 + 0xAC) = arg0->pos; /* PS1-layout */
    arg0->f54 = 0;
    arg0->f56 = 0;
    arg0->f58 = 0;
    *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
    arg0->f70 = 0;
    *(u32 *)((u8 *)arg0 + 0x74) = 0; /* PS1-layout */
    arg0->f4C = 2;
    func_8002F9C4((u8 *)arg0, NULL);
    *(u8 *)((u8 *)arg0 + 0xEC) = 1; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0xEA) = 0x140; /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), (MATRIX *)((u8 *)arg0 + 0x8C)); /* PS1-layout */
    sp10[0] = 0x200;
    sp10[1] = 0x200;
    sp10[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C), (VECTOR *)sp10); /* PS1-layout */
    arg0->f6E = 0x400;
    arg0->f78 = (s32)PS1_A(D_80118214);
    arg0->f10 = (s32)PS1_A(D_80118220);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->fB4 = 0x808080;
    *(u8 *)((u8 *)arg0 + 0xEE) = 0xF; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xEF) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF0) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF1) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF2) = 0; /* PS1-layout */
    func_8010B158((u8 *)arg0);
}

s32 func_80042238(u8 *);
void func_8010BD8C(StgRec *);
extern u32 D_8011817C[];
extern u8 D_80118210[];

/* Per-frame step while f0C is 0. Calls func_8010BD8C and the handler D_8011817C[f09]. When fF0
 * is 0, the player's s16 at +0x6E is below half of the player's fB0 and D_80098A58 lacks mask
 * 0x08000000, plays func_80053A08(0, 0x15) and sets fF0 = 1. Next the sub-record flag f25 is
 * cleared if non-zero and the player's f71 is not negative. While the player's f71 is negative,
 * f25 is 0 and D_80098A58 lacks mask 0x08000000, plays func_80053A08(0, D_80118210[f26]), sets
 * f25 = 1 and adds 1 to f26 unless it is 2. When the player's f184 holds this record's address
 * it is cleared and, if D_80098A58 lacks mask 0x08000000, the player's fBD gets mask 0x40,
 * func_80042238 and func_80053A08(0, 0x13) run and f08 = 3, f09 = 0. */
void func_8010B158(u8 *h) {
    StgRec *arg0 = (StgRec *)h;
    StgSubCC *sub = (StgSubCC *)((u8 *)arg0 + 0xCC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 cnt;

    if (arg0->f0C == 0) {
        func_8010BD8C(arg0);
        PS1_FN(StgFn, D_8011817C[arg0->f09])(arg0);
        if ((u8)arg0->fF0 == 0 && *(s16 *)((u8 *)pl + 0x6E) /* PS1-layout */ < (s16)pl->fB0 / 2 && !(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x15);
            *(u8 *)&arg0->fF0 = 1;
        }
        if (sub->f25 != 0) {
            if (pl->f71 >= 0) {
                sub->f25 = 0;
            }
        }
        if (pl->f71 < 0) {
            if (sub->f25 == 0 && !(D_80098A58 & 0x08000000)) {
                func_80053A08(0, D_80118210[sub->f26]);
                cnt = sub->f26;
                sub->f25 = 1;
                if (cnt != 2) {
                    sub->f26 = cnt + 1;
                }
            }
        }
        if (pl->f184 == PS1_A(arg0)) {
            pl->f184 = 0;
            if (!(D_80098A58 & 0x08000000)) {
                pl->fBD |= 0x40;
                func_80042238((u8 *)pl);
                func_80053A08(0, 0x13);
                arg0->f08 = 3;
                arg0->f09 = 0;
            }
        }
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010B320(u8 *rec) {
    func_800318D8(rec);
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern u8 D_800C3571;
extern s8 D_800C356C;
extern s8 D_800C356D[];
extern u8 D_800C3570;
void func_80042314(u8 *);
/* The same function as st05's func_8012356C (identical asm: tools/families.py). */
void func_8010B340(u8 *h) {
    if (!(D_80098A58 & 0x08000000)) {
        if (((StgRec *)h)->f09 == 0) {
            func_80017C30(0xA);
            ((StgRec *)h)->f09 = ((StgRec *)h)->f09 + 1;
            return;
        }
        if (((StgRec *)h)->f09 == 1) {
            D_800C356C = 1;
            D_800C356E = 3;
            D_800C356F = 1;
            D_800C356D[0] = 0;
            D_800C3560 = -0xCA0;
            D_800C3562 = -1;
            D_800C3564 = 0x600;
            D_800C356A = 0xC00;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            D_800C1B89[0] = 3;
            D_800C1B8A[0] = 1;
            ((StgRec *)h)->f09 = ((StgRec *)h)->f09 + 1;
            return;
        }
        if ((D_800C356C == 2) && (D_80098A72 == 0)) {
            D_800C356C += 1;
            func_80042314(D_800B51B0);
        }
    }
}

s32 func_80031198(SVECTOR *a, SVECTOR *b);
extern u8 D_801181A0[];
/* Sets f56 to func_80031198 of pos and the point D_801181A0[idx] (8 bytes each, idx the byte at
 * +0xEC), masked with 0xFFF, and the byte at +9 to 1. The words at +0xDC and +0xE0 both get
 * func_800302E4 of the points idx - 1 and idx. */
void func_8010B474(StgRec *arg0) {
    s32 temp_a1;
    s32 temp_v0;

    arg0->f56 = func_80031198((SVECTOR *)((u8 *)arg0 + 0x14) /* PS1-layout */, (SVECTOR *)(D_801181A0 + *((u8 *)arg0 + 0xEC) * 8) /* PS1-layout */) & 0xFFF;
    *((u8 *)arg0 + 0x9) /* PS1-layout */ = 1;
    temp_a1 = *((u8 *)arg0 + 0xEC) * 8;
    temp_v0 = func_800302E4(D_801181A0 + temp_a1 - 8, D_801181A0 + temp_a1);
    *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */ = temp_v0;
    *(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ = temp_v0;
}

void func_8010BD20(StgMove *arg0);
/* Waypoint follower. When f44 differs from the halfword at +0xEA, adds f4C to f44. Then runs
 * func_8002FEA4(rec, f44, 0, 0) and func_8010BD20, copies the word at +0xDC to +0xE0 and sets
 * +0xDC from func_800302E4(pos, D_801181A0[idx]). When the old +0xE0 value is below the new
 * one, adds 1 to the byte at +0xEC. At 0xD it sets the byte at +9 to 3 and f4C to 0x200, plays
 * sound 0x180 and returns. Otherwise it sets the byte at +9 to 2, the halfword at +0xE4 to the
 * func_80031198 angle to the next point (& 0xFFF), the halfword at +0xE6 to the absolute
 * difference from f56 (& 0xFFF, replaced by 0x1000 minus it when 0x800 or more) and the halfword
 * at +0xE8 to half of that. */
void func_8010B4EC(StgRec *arg0) {
    s32 temp_v0_3;
    s16 temp_v1;
    s16 temp_v1_2;
    s32 temp_v0;
    s32 var_v1;
    u8 *temp_s1;
    u8 temp_v0_2;

    temp_v1 = arg0->f44;
    if (temp_v1 != *(s16 *)((u8 *)arg0 + 0xEA) /* PS1-layout */) {
        arg0->f44 = (s16) (temp_v1 + (u16) arg0->f4C);
    }
    func_8002FEA4((u8 *)arg0, (s32) arg0->f44, 0, 0);
    func_8010BD20((StgMove *) arg0);
    temp_s1 = (u8 *)arg0 + 0x14 /* PS1-layout */;
    *(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ = *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */;
    temp_v0 = func_800302E4(temp_s1, D_801181A0 + *((u8 *)arg0 + 0xEC) * 8 /* PS1-layout */);
    *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */ = temp_v0;
    if (*(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ < temp_v0) {
        temp_v0_2 = *((u8 *)arg0 + 0xEC) /* PS1-layout */ + 1;
        *((u8 *)arg0 + 0xEC) /* PS1-layout */ = temp_v0_2;
        if (temp_v0_2 == 0xD) {
            *((u8 *)arg0 + 0x9) /* PS1-layout */ = 3;
            arg0->f4C = 0x200;
            func_8001A050(0x180, (StgPos *) temp_s1);
            return;
        }
        *((u8 *)arg0 + 0x9) /* PS1-layout */ = 2;
        temp_v0_3 = func_80031198((SVECTOR *) temp_s1, (SVECTOR *) (D_801181A0 + *((u8 *)arg0 + 0xEC) * 8 /* PS1-layout */)) & 0xFFF;
        *(s16 *)((u8 *)arg0 + 0xE4) /* PS1-layout */ = temp_v0_3;
        var_v1 = arg0->f56 - temp_v0_3;
        temp_v1_2 = (s16) ((var_v1 < 0 ? -var_v1 : var_v1) & 0xFFF);
        *(s16 *)((u8 *)arg0 + 0xE6) /* PS1-layout */ = temp_v1_2;
        if (temp_v1_2 >= 0x800) {
            *(s16 *)((u8 *)arg0 + 0xE6) /* PS1-layout */ = (s16) (0x1000 - temp_v1_2);
        }
        *(s16 *)((u8 *)arg0 + 0xE8) /* PS1-layout */ = (s16) ((s16) (u16) *(s16 *)((u8 *)arg0 + 0xE6) /* PS1-layout */ / 2);
    }
}

#ifdef NON_MATCHING
/* The route block at 0xCC of the walker record (PS1-layout; offsets from 0xCC). */
typedef struct {
    u8 pad0[0x18];
    s16 heading; /* 0x18 (StgRec +0xE4) */
    s16 f1A;     /* 0x1A */
    s16 f1C;     /* 0x1C */
    u8 pad1E[0x2];
    u8 point;    /* 0x20, index into D_801181A0 (8 B each) */
} St19Route;
PS1_LAYOUT(St19Route, 0x22);

void func_8010B7F4(StgRec *obj);

/* Turns f56 by 0x14 per call toward the route heading (the shorter way round: a gap of 0x800 or more flips the direction); once it
 * passes or reaches the heading it snaps to it, sets f09 = 3 and calls func_8010B7F4. Then f44 -= f4C or += f4C (by f1A vs f1C),
 * func_8002FEA4, func_8010BD20 and the new heading from func_80031198 against route point D_801181A0[point]. */
void func_8010B64C(StgRec *rec) {
    St19Route *route = (St19Route *)((u8 *)rec + 0xCC); /* PS1-layout */
    s32 diff = rec->f56 - route->heading;

    if ((diff < 0 ? -diff : diff) >= 0x800) {
        if (route->heading < rec->f56) {
            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
            diff = rec->f56 - route->heading;
            if ((diff < 0 ? -diff : diff) < 0x800 && !(rec->f56 < route->heading)) {
                goto snap;
            }
        } else {
            rec->f56 = (rec->f56 - 0x14) & 0xFFF;
            diff = rec->f56 - route->heading;
            if ((diff < 0 ? -diff : diff) < 0x800 && !(route->heading < rec->f56)) {
                goto snap;
            }
        }
    } else if (route->heading < rec->f56) {
        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
        if (!(route->heading < rec->f56)) {
            goto snap;
        }
    } else {
        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
        if (!(rec->f56 < route->heading)) {
snap:
            rec->f56 = route->heading;
            rec->f09 = 3;
            func_8010B7F4(rec);
        }
    }
    if (route->f1C < route->f1A) {
        rec->f44 = rec->f44 - rec->f4C;
    } else {
        rec->f44 = rec->f44 + rec->f4C;
    }
    func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
    func_8010BD20((StgMove *)rec);
    route->heading = func_80031198((SVECTOR *)((u8 *)rec + 0x14) /* PS1-layout */, (SVECTOR *)(D_801181A0 + route->point * 8)) & 0xFFF;
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_80107898", func_8010B64C);
#endif
