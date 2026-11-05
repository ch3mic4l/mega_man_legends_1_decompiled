#include "common.h"
#include "scene.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "actoranim.h"
#include "ovl/stgrect.h"

#include "ps1ptr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"

void func_8001DDE4(s32 arg0);

extern u32 Stg_vertex5_script_12;
extern s16 Stg_vertex5_ticks_12;

extern u32 Stg_vertex5_script_10;
extern s16 Stg_vertex5_ticks_10;

extern u32 Stg_vertex6_script_12;
extern s16 Stg_vertex6_ticks_12;
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
extern u32 Stg_vertex6_script_10;
extern s16 Stg_vertex6_ticks_10;

void func_801019CC(StgRec *);
void func_80101B60(StgRec *);

void func_80101644(StgRec *);
void func_80101918(StgRec *);

void func_80100AE8(StgRec *);
void func_801010FC(StgRec *);

void func_800322A8(u8 *, s32, s32);
void func_8002F9C4(u8 *, u8 *);

void func_80031988(u8 *arg0);

#include "memmap.h"
#include "stgmove.h"
#include "plwork.h"

extern s8 D_800B5320;
extern s32 D_80101DF0;
extern s32 D_80101E1C;
extern s32 D_80101E38;
extern s32 D_80101E3C;
extern s32 D_80101E78;
extern s32 D_80101EA8;

/* Stores the addresses of D_80101DF0, D_80101E1C, D_80101E38, D_80101E3C, D_80101E78 and
 * D_80101EA8 as words at scratchpad offsets 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C, then clears
 * D_800B5320. */
/* Proposed Stg_install_object_tables: installs six table addresses at
 * scratchpad 0x58..0x6C and clears D_800B5320. Stage_main_step calls it
 * through D_80089714[0x18] each frame; main is outside this pool. */
void func_80100004(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(&D_80101DF0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(&D_80101E1C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(&D_80101E38);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(&D_80101E3C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(&D_80101E78);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(&D_80101EA8);
    D_800B5320 = 0;
}

void func_801001D8(void);
extern u32 D_80101F18[], D_80101F9C[], D_80101FC0[], D_801020C4[];
extern u8 D_80101FCC[], D_80102044[];
extern s8 D_800B55FE[];
extern s8 D_800C1B61[];
extern s8 D_800C356D[];
void func_80022FD4(u32 *tab);
void func_8002EA50(u8 *, s32);
void func_800371A0(u8 *, u8 *);
void func_8005DC10(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st18's copy of the family in the st0f..st1e overlays; the form is the one in st1e:Stg_entry_setup without the x byte pointer): the entry's
 * rectangle (include/ovl/stgrect.h) goes to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, after func_80022FD4 on the entry's list;
 * D_800B55FE is cleared; then the spawn list (func_8002EA50), the block and record (func_800371A0), func_8005DC10(0) and the controller's next step func_801001D8 follow.
 * FUNCTIONAL: this C was MATCHING with the table word's address taken early, before the 0x48 store, only to steer the schedule (F354
 * early pointer, refused 2026-11-03); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit cf9cbcda5 is the
 * equivalence proof. */
#ifdef NON_MATCHING
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;

    func_80022FD4(PS1_P(u32, D_80101F18[D_800C1B61[0]]));
    off = D_800C1B61[0] * 8;
    w = STAGE_RECT_W(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    off = STAGE_RECT_WORD(off);
    D_800B55FE[0] = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    /* device: early table pointer (F354), refused 2026-11-03 */
    extra = &D_80101FC0[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    func_8002EA50(PS1_P(u8, D_80101F9C[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    func_800371A0((u8 *)&D_80102044[D_801020C4[entry] * 8], &D_80101FCC[entry * 40]);
    func_8005DC10(0);
    func_801001D8();
}
#else
INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", Stg_entry_setup);
#endif

extern u32 D_800989FC;
/* Clears the word D_800989FC. */
void func_801001D8(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern u32 D_801020E8[];
extern u8 D_800989F8[];
/* Calls the handler at index (s8)D_800C1B61 of the table addressed by D_801020E8[D_800C1B62[0]],
 * passing the record at D_800989F8. */
/* Proposed Stg_dispatch_entry: selects the stage/entry table by D_800C1B62/D_800C1B61 and dispatches
 * D_800989F8. Other overlay copies defer the family rename.
 */
void func_801001E8(void) {
    PS1_FN(StgFn, PS1_P(u32, D_801020E8[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

/* When f04 is 0, calls func_8001DDE4(0x30) and adds 1 to f04. */
/* Starts transition mode 0x30 once through func_8001DDE4, then advances f04. */
void Stg_begin_transition_30(StgRec *r) {
    if (r->f04 == 0) {
        func_8001DDE4(0x30);
        r->f04 += 1;
    }
}

/* Empty: the body does nothing. */
void func_80100288(StgRec *r) {}

/* Empty: the body does nothing. */
void func_80100290(StgRec *r) {}

void func_801004C8(StgRec *);

/* Init. Clears f0E and f0D, sets mask 0x22 in f00, stores rand() & 3 in f0F, writes the words
 * 0x3CC00028 over pos.x and 0x2C808080 over pos.z, stores the halfwords 0x20 at +0x24 and 0 at
 * +0x26, clears f38.z, adds 1 to f08 and calls func_801004C8. */
void func_80100298(StgRec *r) {
    s32 rnd;

    r->f0E = 0;
    r->f0D = 0;
    r->f00 |= 0x22;
    rnd = rand();
    *(u32 *)&r->pos.x = 0x3CC00028; /* PS1-layout */
    r->f0F = rnd & 3;
    *(u32 *)&r->pos.z = 0x2C808080; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x24) = 0x20; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x26) = 0; /* PS1-layout */
    r->f38.z = 0;
    r->f08 += 1;
    func_801004C8(r);
}

/* Step of a rising stage object: in state 0 counts f0D up (state 1 at 0x10), turns f38.z by 128 and places f2C/f34 at the
 * parent's (f28) x/z plus (0, 0, f40 + 8000 * sin(f0D * 64)) turned by the heading f38.w; in state 1 counts f0D up (f08 + 1 at
 * 0x20); in both states lowers f30 by 2621440 (40 units of 16.16) through a double, as the original does. */
void func_80100318(StgRec *r) {
    s32 rot[8]; /* a MATRIX written as words: identity, translation 0 */
    VECTOR v;
    VECTOR out;

    switch (r->state) {
    case 0:
        r->f0D++;
        if (r->f0D == 0x10) {
            r->state++;
        }
        r->f38.z = (s32)((double)r->f38.z + 128.0);
        v.vz = r->f40 + rsin((u32)(s32)r->f0D << 6) * 8000;
        v.vx = v.vy = 0; /* one chained assignment: vy is stored before vx, as in the original (v.vx = 0; v.vy = 0; changes 4 words) */
        /* the first word goes through a u32 view: the original orders it as a plain (non-array) store after the f38.w load;
         * a plain rot[0] = 0x1000 changes 12 lines */
        *(u32 *)&rot[0] = 0x1000;
        rot[1] = 0;
        rot[2] = 0x1000;
        rot[3] = 0;
        rot[4] = 0x1000;
        rot[5] = 0;
        rot[6] = 0;
        rot[7] = 0;
        RotMatrixY(r->f38.w, (MATRIX *)rot);
        ApplyMatrixLV((MATRIX *)rot, &v, &out);
        /* f28 is read again for each line (the original loads it twice): one cached parent changes 9 lines, 432 -> 428 bytes */
        r->f2C = out.vx + ((u32)(s32)PS1_P(StgFx, r->f28)->f1C << 16);
        r->f34 = out.vz + ((u32)(s32)PS1_P(StgFx, r->f28)->f20 << 16);
        /* the f30 step is written in each case (cc1 merges the tails): one shared step after the switch changes 6 lines and
         * shrinks the function from 432 to 428 bytes */
        r->f30 = (s32)((double)(s32)r->f30 - 2621440.0);
        break;
    case 1:
        r->f0D++;
        if (r->f0D == 0x20) {
            r->f08++;
        }
        r->f30 = (s32)((double)(s32)r->f30 - 2621440.0);
        break;
    }
}

extern u32 D_80102128[]; /* a table of handler addresses (StgFn), indexed by f09 */
extern u32 D_80102164[]; /* a table of byte-pair tables, indexed by f0F */
extern u8 D_80102174[]; /* the frame count of each table, indexed by f0F */

extern u32 D_80102178[]; /* a table of handler addresses (StgFn), indexed by f08 */
extern u32 D_80102184[]; /* a table of handler addresses (StgFn), indexed by f08 */

/* A StgFx handler (D_80102128 / D_80102178 / D_80102184 slots call it as a StgRec one). Every access casts h itself: a StgFx *arg0 = (StgFx *)h local
 * gets its own register (an extra s1 and a 8-byte larger frame, 18 differing lines). */
void func_801004C8(StgRec *h) {
    s32 x, y, w; /* s32 temporaries: an s16 copy folds to lhu where the original has lh */
    u8 *pair;

    PS1_FN(StgFn, D_80102128[((StgFx *)h)->f09])(h);
    x = ((StgMove *)h)->pos2.y; /* PS1-layout */
    y = ((StgMove *)h)->pos2.w; /* PS1-layout */
    w = *(s16 *)((u8 *)h + 0x36); /* PS1-layout */
    ((StgFx *)h)->f1C = x;
    ((StgFx *)h)->f1E = y;
    ((StgFx *)h)->f20 = w;
    ((StgFx *)h)->f26 = (s32)((u32)(u16)((StgFx *)h)->f38.z << 0x10) >> 0x18;
    ((StgFx *)h)->f0E = ((StgFx *)h)->f0E + 1;
    /* f0F is read again below, not cached in a local: caching it changes 14 lines and shrinks the function from 232 to 224 bytes */
    if ((s8)((StgFx *)h)->f0E >= D_80102174[((StgFx *)h)->f0F]) {
        ((StgFx *)h)->f0E = 0;
    }
    pair = PS1_P(u8, D_80102164[((StgFx *)h)->f0F]);
    ((StgFx *)h)->f22 = pair[(s8)((StgFx *)h)->f0E * 2];
    ((StgFx *)h)->f23 = pair[(s8)((StgFx *)h)->f0E * 2 + 1];
}

/* Calls func_80031988 with the record. */
void func_801005B0(StgRec *h) {
    u8 *p = (u8 *)h;
    func_80031988(p);
}

/* Sets f0D to 5 and adds 1 to f08. */
/* Starts a five-tick emission countdown in f0D and advances f08.
 * The following handler func_801005E8 reloads this countdown. */
/* Proposed StgFx_begin_emission_5. Skipped (lint needs a body edit): the original emission cast or
 * narrow local/shift needs an executable edit.
 */
void func_801005D0(StgRec *r) {
    r->f0D = 5;
    r->f08 = (u8) (r->f08 + 1);
}



/* Decrements the byte f0D. When it reaches 0 it calls func_80031618, and if that returns a
 * record sets in it f00 = 1, f02 = 0xE, f0C = 1, f28 = this record's address, f03 copied from
 * this record, mask 0x20 in f06, the halfword at +0x3E = rand() & 0xFFF, f40 = (s16 at this f28)
 * << 16 and f30 = (halfword at this +0x1E) << 16. Then, whether or not a record came back, sets
 * f0D to 5. */
/* Active emitter state: counts f0D down and allocates a type-0x0E child
 * every five ticks when the pool has room, inheriting variant, parent and
 * radial position. Reloads five even when allocation fails. The original
 * signed-promotion shift is retained under this naming-only brief. */
/* Proposed StgFx_emit_every_5. Skipped (lint needs a body edit): the original emission cast or
 * narrow local/shift needs an executable edit.
 */
void func_801005E8(StgRec *r) {
    StgRec *child;
    u8 src03;
    u8 f0D;

    f0D = r->f0D - 1;
    r->f0D = f0D;
    if ((f0D << 24) == 0) {
        child = (StgRec *)func_80031618();
        if (child != NULL) {
            child->f00 = 1;
            child->f02 = 0xE;
            src03 = r->f03;
            child->f0C = 1;
            child->f28 = PS1_A(r);
            child->f03 = src03;
            child->f06 = child->f06 | 0x20;
            *(u16 *)((u8 *)child + 0x3E) = rand() & 0xFFF; /* PS1-layout */
            child->f40 = (s32)((u32)*(s16 *)&r->f28 << 16);
            child->f30 = (s32)((u32)((s16 *)&r->f1C)[1] << 16); /* PS1-layout */
        }
        r->f0D = 5;
    }
}

/* Calls func_80031988 with the record. */
void func_801006A0(StgRec *h) {
    u8 *p = (u8 *)h;
    func_80031988(p);
}

/* Calls the handler at index f08 of D_80102178 when f0C is 0, otherwise of D_80102184, with the
 * record. */
void func_801006C0(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    StgFn *fn;

    if (r->f0C == 0) {
        fn = PS1_FN(StgFn, D_80102178[r->f08]);
    } else {
        fn = PS1_FN(StgFn, D_80102184[r->f08]);
    }
    fn(r);
}

/* Spawns an effect record of kind 1 / type 0xE (func_80031618; returns NULL when the pool is full, else the record): its position halfwords f1C/f1E/f20 are the three
 * halfwords at pos, f0C is 0, f3 is variant (picks the sub-handler), f06 gets bit 0x20 and the low halfword of f28 is radius (meaning unknown).
 * Arguments: pointer to an x/y/z halfword triple, a parameter, a variant byte. Returns the new record or NULL. */
/* Spawns a kind 1/type 0x0E effect at pos, with radius and sub-handler variant.
 * Returns NULL on pool exhaustion. Its emission handler uses the saved radius
 * to place child effects about the parent. */

StgFx *StgFx_spawn_type_0E(u16 *pos, s16 radius, s8 variant) {
    u32 pos_z;
    StgFx *fx = (StgFx *)func_80031618();

    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0xE;
        fx->f1C = pos[0];
        fx->f1E = pos[1];
        pos_z = pos[2]; /* read early: the target loads it after the f1E store */
        fx->f0C = 0;
        fx->f3 = variant;
        fx->f06 |= 0x20;
        *(s16 *)&fx->f28 = radius; /* PS1-layout: the low halfword */
        fx->f20 = pos_z;
        return fx;
    }
    return NULL;
}

/* Clears Stg_vertex5_ticks_10, then calls func_8002D320(f88, 0x110010, func_8002D404(byte at the address
 * in Stg_vertex5_script_10, 0x2A, 0x33, 6)). */
/* Proposed Stg_apply_slot5_vertex_pair_10: clears the first script tick counter and applies its
 * current byte to model vertex pair 0x110010. Other overlay copies defer the family rename.
 */
void func_801007C0(StgRec *r) {
    Stg_vertex5_ticks_10 = 0;
    func_8002D320(r->f88, 0x110010, func_8002D404(*PS1_P(u8, Stg_vertex5_script_10), 0x2A, 0x33, 6));
}

/* Clears Stg_vertex5_ticks_12, then calls func_8002D320(f88, 0x130012, func_8002D404(byte at the address
 * in Stg_vertex5_script_12, 0x2A, 0x33, 6)). */
/* Proposed Stg_apply_slot5_vertex_pair_12: clears the second script tick counter and applies its
 * current byte to model vertex pair 0x130012. Other overlay copies defer the family rename.
 */
void func_8010081C(StgRec *r) {
    Stg_vertex5_ticks_12 = 0;
    func_8002D320(r->f88, 0x130012, func_8002D404(*PS1_P(u8, Stg_vertex5_script_12), 0x2A, 0x33, 6));
}

/* Steps two cursors (Stg_vertex5_script_10 with counter Stg_vertex5_ticks_10 calling func_801007C0, and Stg_vertex5_script_12
 * with counter Stg_vertex5_ticks_12 calling func_8010081C). For each, reads the signed halfword at +2 of
 * the 4-byte entry it points to. If it is nonzero and negative, adds dur * 4 to the cursor and
 * calls the function. If positive, adds 1 to the counter and, when the counter equals that
 * halfword, adds 4 to the cursor and calls the function. */
/* Proposed Stg_step_slot5_vertex_scripts: steps each four-byte vertex-script cursor by its signed
 * duration, with zero hold and negative relative jumps. Other overlay copies defer the family rename.
 */
void func_80100878(StgRec *r) {
    s16 dur;
    s16 cnt; /* NEEDED: s32 changes 13 lines, 296 -> 288 B. */

    dur = PS1_P(s16, Stg_vertex5_script_10)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &Stg_vertex5_script_10; /* read-modify-write through the global's address, as the original does (plain `Stg_vertex5_script_10 += ...` is cached) */

            *pos += dur * 4;
            func_801007C0(r); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &Stg_vertex5_ticks_10; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, Stg_vertex5_script_10)[1]) { /* PS1-layout: duration halfword */
                Stg_vertex5_script_10 += 4;
                func_801007C0(r);
            }
        }
    }
    dur = PS1_P(s16, Stg_vertex5_script_12)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &Stg_vertex5_script_12; /* read-modify-write through the global's address, as the original does (plain `Stg_vertex5_script_12 += ...` is cached) */

            *pos += dur * 4;
            func_8010081C(r); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &Stg_vertex5_ticks_12; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, Stg_vertex5_script_12)[1]) { /* PS1-layout: duration halfword */
                Stg_vertex5_script_12 += 4;
                func_8010081C(r);
            }
        }
    }
}

void func_80100878(StgRec *arg0);
extern u8 D_800C4C48[];
extern s32 D_800C4C64;
extern s32 D_80102348[];
extern s32 D_80102378[];
extern u32 Stg_vertex5_schedule_10;
extern u32 Stg_vertex5_schedule_12;

/* For each of two 6-byte entry lists (cursors Stg_vertex5_schedule_10 and Stg_vertex5_schedule_12), when the entry's first
 * byte is not 0xFF and its first halfword equals the halfword at +8 of D_800C4C48 and its second
 * halfword equals D_800C4C64 (first list) or the word at +0x1C of D_800C4C48 (second list),
 * stores D_80102348[e[2]] in Stg_vertex5_script_10 and calls func_801007C0 (second list, D_80102378 into
 * Stg_vertex5_script_12 and func_8010081C) and adds 6 to the cursor. Always ends with func_80100878. */
/* Proposed Stg_trigger_slot5_vertex_scripts: matches two six-byte schedule entries against scene
 * state/counters, selects scripts and runs their timed step. Other overlay copies defer the family
 * rename.
 */
void func_801009A0(StgRec *r) {
    u16 *e;
    u8 *scene;

    e = PS1_P(u16, Stg_vertex5_schedule_10); /* PS1-layout: 6-byte entries, a byte 0xFF ends the list */
    scene = D_800C4C48;
    if (((u8 *)e)[0] != 0xFF && e[0] == *(u16 *)(D_800C4C48 + 8) && e[1] == D_800C4C64) { /* PS1-layout */
        Stg_vertex5_script_10 = D_80102348[e[2]];
        func_801007C0(r);
        Stg_vertex5_schedule_10 += 6;
    }
    e = PS1_P(u16, Stg_vertex5_schedule_12);
    if (((u8 *)e)[0] != 0xFF && e[0] == *(u16 *)&scene[8] && e[1] == *(s32 *)&scene[0x1C]) {
        Stg_vertex5_script_12 = D_80102378[e[2]];
        func_8010081C(r);
        Stg_vertex5_schedule_12 += 6;
    }
    func_80100878(r);
}

extern u8 D_801023C8[];
extern u8 D_80102418[];

/* Init handler: clears the stage record's scratch state (func_8002F9C4), sets the flag words at +0x158 and +0x15C, points the two
 * schedule cursors at their tables, sets the 24 brightness halfwords to 0x4210 and steps to the next state (f08). */
/* Proposed Stg_init_vertex_schedule_and_brightness: initializes the slot-5 schedule cursors and fills
 * 24 brightness halfwords with 0x4210. Retained for FUNCTIONAL; fixture st18_func_80100AE8.c.
 */
#ifdef NON_MATCHING
void func_80100AE8(StgRec *r) {
    s32 i;

    func_8002F9C4((u8 *)r, NULL);
    r->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x200; /* PS1-layout: one word over f15C and f15E */
    Stg_vertex5_schedule_10 = PS1_A(D_801023C8);
    Stg_vertex5_schedule_12 = PS1_A(D_80102418);
    {
        /* The fill brightness (0x4210: 16,16,16 in 5:5:5); the asm holds it in its own register ahead of the loop
         * (11-01 named-constant ruling, as st15 func_80101DF8). Not const: const folds it into the loop and breaks the match. */
        u32 bright = 0x4210;
        for (i = 0x17; i >= 0; i--) {
            *(u16 *)((u8 *)r + 0x186 + i * 8) = bright; /* PS1-layout */
        }
    }
    *(u16 *)((u8 *)r + 0xE) = 0; /* PS1-layout: a halfword over f0E and f0F */
    r->f08++;
}
#else
INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80100AE8);
#endif

/* When state is 0, calls func_800322A8(rec, 0x10, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_10: selects animation 0x10 through func_800322A8 once at state zero,
 * then advances state. Other overlay copies defer the family rename.
 */
void func_80100B74(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0x10, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 0x11, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_11: selects animation 0x11 through func_800322A8 once at state zero,
 * then advances state. Other overlay copies defer the family rename.
 */
void func_80100BC0(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0x11, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 0x12, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_12: selects animation 0x12 through func_800322A8 once at state zero,
 * then advances state. Other overlay copies defer the family rename.
 */
void func_80100C0C(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0x12, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 0x13, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_13: selects animation 0x13 through func_800322A8 once at state zero,
 * then advances state. Other overlay copies defer the family rename.
 */
void func_80100C58(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0x13, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 0x14, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_14: selects animation 0x14 through func_800322A8 once at state zero,
 * then advances state. Other overlay copies defer the family rename.
 */
void func_80100CA4(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0x14, 0);
        r->state++;
    }
}

/* State 0 calls func_800322A8(rec, 0x1B, 0) and adds 1 to state. State 1, when the byte at the
 * address in f98 is 0x35, calls func_800322A8(rec, 0x15, 0) and adds 1 to state. Other states do
 * nothing. */
/* Starts animation 0x1B once, waits for its current entry byte to reach 0x35,
 * then selects animation 0x15 and advances state. Called as a phase handler. */
void Stg_chain_animation_1B_15(StgRec *r) {
    s32 state;

    state = r->state;
    if (state != 1) {
        if (state < 2) {
            if (state == 0) {
                func_800322A8((u8 *)r, 0x1B, 0);
                r->state++;
            }
        }
    } else if (*PS1_P(u8, r->f98) == 0x35) {
        func_800322A8((u8 *)r, 0x15, 0);
        r->state++;
    }
}

void func_80030150(s32 *arg0, s16 *arg1);

/* When state is 0, rounds the fixed-point position (words from +0x1C) into the halfword pos with
 * func_80030150, calls func_800322A8(rec, 0x16, 0) and adds 1 to state. */
/* On phase entry, rounds the fixed-point position into pos, selects animation
 * 0x16 through func_800322A8 and advances state. */
void Stg_start_animation_16(StgRec *rec) {
    if (rec->state == 0) {
        func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
        func_800322A8((u8 *)rec, 0x16, 0);
        rec->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 0x17, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_17: selects animation 0x17 through func_800322A8 once at state zero,
 * then advances state. Other overlay copies defer the family rename.
 */
void func_80100DCC(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0x17, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 0x18, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_18: selects animation 0x18 through func_800322A8 once at state zero,
 * then advances state. Other overlay copies defer the family rename.
 */
void func_80100E18(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0x18, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 0x19, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_19: selects animation 0x19 through func_800322A8 once at state zero,
 * then advances state. Other overlay copies defer the family rename.
 */
void func_80100E64(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0x19, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 0x1a, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_1A: selects animation 0x1A through func_800322A8 once at state zero,
 * then advances state. Other overlay copies defer the family rename.
 */
void func_80100EB0(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0x1a, 0);
        r->state++;
    }
}


/* Switch on state. Case 0 calls func_800322A8(rec, 0x10, 0), sets f0C = 0x14, f56 = 0x5DC, fix.x
 * = 0xFEB60000 and f24 = 0xFE520000, and adds 1 to state. Case 1 decrements f0C and at 0 sets it
 * to 0x1C and adds 1 to state. Case 2 decrements f0C and at 0 adds 1 to state, and adds 0x14 to
 * f56 on every pass. After the switch always calls func_8002FEA4(rec, 0x50, 0, 0). */
void func_80100EFC(StgRec *r) {
    u8 count;

    switch (r->state) {
    case 0:
        func_800322A8((u8 *)r, 0x10, 0);
        r->f0C = 0x14;
        r->f56 = 0x5DC;
        ((StgMove *)r)->fix.x = 0xFEB60000;
        r->f24 = 0xFE520000;
        r->state += 1;
        break;
    case 1:
        count = r->f0C - 1;
        r->f0C = count;
        if (((u32)count << 0x18) == 0) {
            r->f0C = 0x1C;
            r->state += 1;
        }
        break;
    case 2:
        count = r->f0C - 1;
        r->f0C = count;
        if (((u32)count << 0x18) == 0) {
            r->state += 1;
        }
        r->f56 = (s16) (r->f56 + 0x14);
        break;
    }
    func_8002FEA4((u8 *)r, 0x50, 0, 0);
}

/* Switch on state. Case 0 calls func_800322A8(rec, 2, 0), sets f0C = 0x14, fix.x = 0xFE5C0000,
 * f56 = 0 and f24 = 0xFF3D0000, and adds 1 to state. Case 1 decrements f0C and at 0 sets it to
 * 0x1C and adds 1 to state. Case 2 subtracts 0x14 from f56. After the switch always calls
 * func_8002FEA4(rec, 0x50, 0, 0). */
void func_80101014(StgRec *r) {
    u8 count;

    switch (r->state) {
    case 0:
        func_800322A8((u8 *)r, 2, 0);
        r->f0C = 0x14;
        ((StgMove *)r)->fix.x = 0xFE5C0000;
        r->f56 = 0;
        r->f24 = 0xFF3D0000;
        r->state += 1;
        break;
    case 1:
        count = r->f0C - 1;
        r->f0C = count;
        if (((u32)count << 0x18) == 0) {
            r->f0C = 0x1C;
            r->state += 1;
        }
        break;
    case 2:
        r->f56 = (s16) (r->f56 - 0x14);
        break;
    }
    func_8002FEA4((u8 *)r, 0x50, 0, 0);
}

void func_80032488(void *rec);
void func_801009A0(StgRec *);
extern u32 D_800C4C78;
extern u16 D_8010214C[];
extern u16 D_8010219E[];
extern u16 D_801021C8[];
extern u32 D_801024A8[];

/* Calls the handler at index f09 of D_801024A8, then when f0D is 0 rounds the position with
 * func_80030150 and calls func_80032488. Calls func_801009A0. Then by f09, using the byte at the
 * address in f98 as an index, stores a halfword table value at +0x0C of the record D_800C4C78
 * points to. Case 1 uses D_8010214C when the byte is at least 0x22, case 2 uses D_801021C8 when
 * it is below 5, case 5 uses D_8010219E when fAC is 0x15 and the byte is at least 0x1B. Finally,
 * when the signed byte at +0x14B is not -1, steps f0E up or down between 0 and 0xF (f0F selects
 * the direction and flips at the ends) and stores f0E * 0x421 + 0x4210 as the halfword at
 * +0x226. */
/* Paired control bytes written together by the stage's state tables. */
typedef struct {
    u8 pad0[0x0C];
    union {
        struct { s8 f0C, f0D; } bytes;
        u16 value;
    } state;
} St18StatePair;
PS1_LAYOUT(St18StatePair, 0x0E);
STATIC_ASSERT(STG_OFF(St18StatePair, state) == 0x0C, st18statepair_state);

/* Runs the f09 phase and scene-triggered vertex scripts each frame, ticking
 * the animation when f0D is zero. Frame-indexed tables update the linked
 * actor state; f0E/f0F pulse brightness when the display flag allows it.
 * The object identity is unknown, so its address name remains. */
void func_801010FC(StgRec *rec) {
    u32 brightened;
    u32 dimmed;
    s32 phase;
    u32 frame_phase1;
    u32 frame_phase2;
    u32 frame_phase5;
    StgRec *linked_actor;

    PS1_FN(StgFn, D_801024A8[rec->f09])(rec);
    if (rec->f0D == 0) {
        func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C, three halfwords at 0x14 */
        func_80032488(rec);
    }
    func_801009A0(rec);
    phase = rec->f09;
    linked_actor = PS1_P(StgRec, D_800C4C78);
    /* Caching linked_actor->f98: formlint 29 differing lines, size 476 -> 468 B. */
    switch (phase) {                              /* irregular */
    case 1:
        frame_phase1 = *PS1_P(u8, rec->f98);
        if (frame_phase1 >= 0x22U) {
            ((St18StatePair *)linked_actor)->state.value = D_8010214C[frame_phase1];
        }
        break;
    case 2:
        frame_phase2 = *PS1_P(u8, rec->f98);
        if (frame_phase2 < 5U) {
            ((St18StatePair *)linked_actor)->state.value = D_801021C8[frame_phase2];
        }
        break;
    case 5:
        if ((u8) rec->fAC == 0x15) {
            frame_phase5 = *PS1_P(u8, rec->f98);
            if (frame_phase5 >= 0x1BU) {
                ((St18StatePair *)linked_actor)->state.value = D_8010219E[frame_phase5];
            }
        }
        break;
    }
    if ((s8) rec->pad115[0x36] != -1) {
        if ((s8) rec->f0F == 0) {
            brightened = rec->f0E + 1;
            rec->f0E = brightened;
            if ((s8) brightened == 0xF) {
                rec->f0F = 1;
            }
        } else {
            dimmed = rec->f0E - 1;
            rec->f0E = dimmed;
            if (((u32)dimmed << 0x18) == 0) {
                rec->f0F = 0;
            }
        }
        *(s16 *)&rec->pad1E0[0x46] = (rec->f0E * 0x421) + 0x4210;
    }
}

/* An object-loop handler (D_80101E1C[5][0], slot 0x5C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801012D8(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80100AE8((StgRec *)h);
    }
    func_801010FC((StgRec *)h);
}

/* Clears Stg_vertex6_ticks_10, then calls func_8002D320(f88, 0x110010, func_8002D404(byte at the address
 * in Stg_vertex6_script_10, 0x33, 0x37, 5)). */
/* Proposed Stg_apply_slot6_vertex_pair_10: clears the first script tick counter and applies its
 * current byte to model vertex pair 0x110010. Other overlay copies defer the family rename.
 */
void func_8010131C(StgRec *r) {
    Stg_vertex6_ticks_10 = 0;
    func_8002D320(r->f88, 0x110010, func_8002D404(*PS1_P(u8, Stg_vertex6_script_10), 0x33, 0x37, 5));
}

/* Clears Stg_vertex6_ticks_12, then calls func_8002D320(f88, 0x130012, func_8002D404(byte at the address
 * in Stg_vertex6_script_12, 0x33, 0x37, 5)). */
/* Proposed Stg_apply_slot6_vertex_pair_12: clears the second script tick counter and applies its
 * current byte to model vertex pair 0x130012. Other overlay copies defer the family rename.
 */
void func_80101378(StgRec *r) {
    Stg_vertex6_ticks_12 = 0;
    func_8002D320(r->f88, 0x130012, func_8002D404(*PS1_P(u8, Stg_vertex6_script_12), 0x33, 0x37, 5));
}

/* Steps two cursors (Stg_vertex6_script_10 with counter Stg_vertex6_ticks_10 calling func_8010131C, and Stg_vertex6_script_12
 * with counter Stg_vertex6_ticks_12 calling func_80101378). For each, reads the signed halfword at +2 of
 * the 4-byte entry it points to. If it is nonzero and negative, adds dur * 4 to the cursor and
 * calls the function. If positive, adds 1 to the counter and, when the counter equals that
 * halfword, adds 4 to the cursor and calls the function. */
/* Proposed Stg_step_slot6_vertex_scripts: steps each four-byte vertex-script cursor by its signed
 * duration, with zero hold and negative relative jumps. Other overlay copies defer the family rename.
 */
void func_801013D4(StgRec *r) {
    s16 dur;
    s16 cnt; /* NEEDED: s32 changes 13 lines, 296 -> 288 B. */

    dur = PS1_P(s16, Stg_vertex6_script_10)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &Stg_vertex6_script_10; /* read-modify-write through the global's address, as the original does (plain `Stg_vertex6_script_10 += ...` is cached) */

            *pos += dur * 4;
            func_8010131C(r); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &Stg_vertex6_ticks_10; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, Stg_vertex6_script_10)[1]) { /* PS1-layout: duration halfword */
                Stg_vertex6_script_10 += 4;
                func_8010131C(r);
            }
        }
    }
    dur = PS1_P(s16, Stg_vertex6_script_12)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &Stg_vertex6_script_12; /* read-modify-write through the global's address, as the original does (plain `Stg_vertex6_script_12 += ...` is cached) */

            *pos += dur * 4;
            func_80101378(r); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &Stg_vertex6_ticks_12; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, Stg_vertex6_script_12)[1]) { /* PS1-layout: duration halfword */
                Stg_vertex6_script_12 += 4;
                func_80101378(r);
            }
        }
    }
}

void func_801013D4(StgRec *arg0);
extern s32 D_80102618[];
extern s32 D_8010264C[];
extern u32 Stg_vertex6_schedule_10;
extern u32 Stg_vertex6_schedule_12;

/* For each of two 6-byte entry lists (cursors Stg_vertex6_schedule_10 and Stg_vertex6_schedule_12), when the entry's first
 * byte is not 0xFF and its first halfword equals the halfword at +8 of D_800C4C48 and its second
 * halfword equals D_800C4C64 (first list) or the word at +0x1C of D_800C4C48 (second list),
 * stores D_80102618[e[2]] in Stg_vertex6_script_10 and calls func_8010131C (second list, D_8010264C into
 * Stg_vertex6_script_12 and func_80101378) and adds 6 to the cursor. Always ends with func_801013D4. */
/* Proposed Stg_trigger_slot6_vertex_scripts: matches two six-byte schedule entries against scene
 * state/counters, selects scripts and runs their timed step. Other overlay copies defer the family
 * rename.
 */
void func_801014FC(StgRec *r) {
    u16 *e;
    u8 *scene;

    e = PS1_P(u16, Stg_vertex6_schedule_10); /* PS1-layout: 6-byte entries, a byte 0xFF ends the list */
    scene = D_800C4C48;
    if (((u8 *)e)[0] != 0xFF && e[0] == *(u16 *)(D_800C4C48 + 8) && e[1] == D_800C4C64) { /* PS1-layout */
        Stg_vertex6_script_10 = D_80102618[e[2]];
        func_8010131C(r);
        Stg_vertex6_schedule_10 += 6;
    }
    e = PS1_P(u16, Stg_vertex6_schedule_12);
    if (((u8 *)e)[0] != 0xFF && e[0] == *(u16 *)&scene[8] && e[1] == *(s32 *)&scene[0x1C]) {
        Stg_vertex6_script_12 = D_8010264C[e[2]];
        func_80101378(r);
        Stg_vertex6_schedule_12 += 6;
    }
    func_801013D4(r);
}

extern u8 D_80102688[], D_801026DC[];

/* Init handler: clears the stage record's scratch state (func_8002F9C4), sets the two flag words at +0x158 and +0x15C, points the stage's two schedule cursors (Stg_vertex6_schedule_10 and Stg_vertex6_schedule_12) at their first entries and steps to the next state (f08). */
#ifdef NON_MATCHING
void func_80101644(StgRec *rec) {
    func_8002F9C4((u8 *)rec, NULL);
    *(u32 *)((u8 *)rec + 0x158) = 0x02000200; /* PS1-layout */
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)rec + 0x15C) = 0x42100200; /* PS1-layout */
    Stg_vertex6_schedule_10 = PS1_A(D_80102688);
    Stg_vertex6_schedule_12 = PS1_A(D_801026DC);
    rec->f08++;
}
#else
INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80101644);
#endif

/* When state is 0, calls func_800322A8(rec, 1, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_1: selects animation 0x1 through func_800322A8 once at state zero, then
 * advances state. Other overlay copies defer the family rename.
 */
void func_801016B8(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 1, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 2, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_2: selects animation 0x2 through func_800322A8 once at state zero, then
 * advances state. Other overlay copies defer the family rename.
 */
void func_80101704(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 2, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 3, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_3: selects animation 0x3 through func_800322A8 once at state zero, then
 * advances state. Other overlay copies defer the family rename.
 */
void func_80101750(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 3, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 4, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_4: selects animation 0x4 through func_800322A8 once at state zero, then
 * advances state. Other overlay copies defer the family rename.
 */
void func_8010179C(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 4, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 5, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_5: selects animation 0x5 through func_800322A8 once at state zero, then
 * advances state. Other overlay copies defer the family rename.
 */
void func_801017E8(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 5, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 6, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_6: selects animation 0x6 through func_800322A8 once at state zero, then
 * advances state. Other overlay copies defer the family rename.
 */
void func_80101834(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 6, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 7, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_7: selects animation 0x7 through func_800322A8 once at state zero, then
 * advances state. Other overlay copies defer the family rename.
 */
void func_80101880(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 7, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 8, 0) and adds 1 to state. */
/* Proposed Stg_start_animation_8: selects animation 0x8 through func_800322A8 once at state zero, then
 * advances state. Other overlay copies defer the family rename.
 */
void func_801018CC(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 8, 0);
        r->state++;
    }
}

extern u32 D_801027C8[]; /* a table of handler addresses (StgFn), indexed by f09 */
/* Proposed Stg_step_scheduled_animation: dispatches f09, rounds and ticks animation when f0D is zero,
 * then runs the scene-triggered vertex scripts. Other overlay copies defer the family rename.
 */
void func_80101918(StgRec *rec) {
    PS1_FN(StgFn, D_801027C8[rec->f09])(rec);
    if (rec->f0D == 0) {
        func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
        func_80032488(rec);
    }
    func_801014FC(rec);
}

/* An object-loop handler (D_80101E1C[6][0], slot 0x5C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80101988(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80101644((StgRec *)h);
    }
    func_80101918((StgRec *)h);
}

/* Calls func_8002F9C4(rec, 0), sets f158 = 0x02000200, the word over f15C and f15E = 0x42100200
 * and f20 = 0xFE700000, calls func_800322A8(rec, 0, 0) and adds 1 to f08. */
#ifdef NON_MATCHING
void func_801019CC(StgRec *r) {
    func_8002F9C4((u8 *)r, 0);
    r->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E, one store */
    r->f20 = 0xFE700000;
    func_800322A8((u8 *)r, 0, 0);
    r->f08 += 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_801019CC);
#endif

/* Empty: the body does nothing. */
void func_80101A38(StgRec *r) {}

/* Switch on state (read once as a byte). Case 0 adds 1 to state, builds a halfword triple from
 * the halfwords at +0x1E and +0x26 (middle entry 0) and calls StgFx_spawn_type_0E(position, 0x1F4, 0).
 * Case 1 adds 0xFFFF0000 to f20, case 2 adds 0xFFFE0000. */
void func_80101A40(StgRec *r) {
    s16 position[4];
    s32 x;
    s32 z;
    u8 state_byte; /* narrow byte local: a u32/s32 local changes 14 lines and shrinks the function from 164 to 156 bytes (the state is read once, state_byte + 1 is stored back) */
    s32 state;

    state_byte = r->state;
    state = state_byte;
    switch (state) {
    case 0:
        r->state = state_byte + 1;
        x = *(s16 *)((u8 *)r + 0x1E); /* PS1-layout; an s32 temp makes the load sign-extending (lh), the direct s16 copy gives lhu */
        position[1] = 0;
        position[0] = x;
        z = *(s16 *)((u8 *)r + 0x26); /* PS1-layout */
        position[2] = z;
        StgFx_spawn_type_0E((u16 *)position, 0x1F4, 0);
        break;
    case 1:
        r->f20 += 0xFFFF0000;
        break;
    case 2:
        r->f20 += 0xFFFE0000;
        break;
    }
}

s32 rsin(s32);
/* When state is 0, clears f0C and adds 1 to state and returns. Otherwise increments the byte f0C
 * and sets f20 = rsin(f0C as a signed byte, scaled by 64) * 0x140 + 0xFC180000. */
/* Proposed Stg_step_sine_height: initializes the phase counter, then writes fixed-point height from a
 * signed-byte sine phase. Other overlay copies defer the family rename.
 */
void func_80101AE4(StgRec *r) {
    u8 phase; /* NEEDED: u32/s32 changes 2 lines, 124 -> 128 B. */

    if (r->state == 0) {
        r->f0C = 0;
        r->state = (u8)(r->state + 1);
        return;
    }
    phase = (u8)(r->f0C + 1);
    r->f0C = phase;
    r->f20 = (u32)((u32)(rsin((s32)((u32)phase << 0x18) >> 0x12) * 0x140) + 0xFC180000);
}

void func_800334C4(StgRec *);
extern u32 D_801027E8[]; /* a table of handler addresses (StgFn), indexed by f09 */
/* Runs the f09 phase, rounds fixed-point position and updates the object
 * transform through func_80032538/func_800334C4. The object kind is unknown,
 * so its address name remains. */
void func_80101B60(StgRec *rec) {
    PS1_FN(StgFn, D_801027E8[rec->f09])(rec);
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
    func_80032538(rec);
    func_800334C4(rec);
}

/* An object-loop handler (D_80101DF0[10][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80101BC4(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_801019CC((StgRec *)h);
    }
    func_80101B60((StgRec *)h);
}

/* When f08 is 0, sets mask 0x04 in f00, calls func_8002F9C4(obj, NULL), clears the halfword at
 * +0x0C and adds 1 to f08. Every call then sets f40 = f0E * 0x10101, writes the words 0x1000, 0,
 * 0x1000, 0, 0x1000, 0, 0, 0 at +0x18..+0x34, writes the same eight words into a local matrix,
 * calls RotMatrix on the vector (0, 0x800, halfword at +0x0C) into it and calls MulMatrix with
 * the matrix at +0x18 and the local one. */
/* Proposed Stg_build_object_matrix: initializes object flags, writes monochrome intensity, and builds
 * the object matrix from halfword rotation. Retained for main ObjCall caller.
 */
void func_80101C08(ObjHdr *obj) {
    s32 mat[8];
    s16 sv[4];

    if (((StgRec *)obj)->f08 == 0) {
        ((StgRec *)obj)->f00 |= 4;
        func_8002F9C4((u8 *)obj, NULL);
        *(u16 *)&((StgRec *)obj)->f0C = 0; /* PS1-layout */
        ((StgRec *)obj)->f08 = ((StgRec *)obj)->f08 + 1;
    }
    ((StgRec *)obj)->f40 = ((StgRec *)obj)->f0E * 0x10101;
    sv[0] = 0;
    sv[1] = 0x800;
    sv[2] = *(u16 *)&((StgRec *)obj)->f0C; /* PS1-layout */
    *(s32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout: the matrix at 0x18 */
    *(s32 *)((u8 *)obj + 0x1C) = 0;
    *(s32 *)((u8 *)obj + 0x20) = 0x1000;
    *(s32 *)((u8 *)obj + 0x24) = 0;
    *(s32 *)((u8 *)obj + 0x28) = 0x1000;
    *(s32 *)((u8 *)obj + 0x2C) = 0;
    *(s32 *)((u8 *)obj + 0x30) = 0;
    *(s32 *)((u8 *)obj + 0x34) = 0;
    mat[0] = 0x1000;
    mat[1] = 0;
    mat[2] = 0x1000;
    mat[3] = 0;
    mat[4] = 0x1000;
    mat[5] = 0;
    mat[6] = 0;
    mat[7] = 0;
    RotMatrix((SVECTOR *)sv, (MATRIX *)mat);
    MulMatrix((MATRIX *)((u8 *)obj + 0x18), (MATRIX *)mat);
}


s32 *func_8002DC84(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8002DE04(s32 (*arg0)[2], s32 arg1, s32 *arg2);
void func_800319F4(u8 *arg0);
extern s32 D_801027F4[][2];

typedef struct { u8 pad0[0xC]; u8 tick; u8 step; u8 padE[0xE]; s32 key; } StgStepRec; /* PS1-layout, partial: the first 0x20 bytes */
PS1_LAYOUT(StgStepRec, 0x20);

/* Steps a stage record's 4x4 counter: tick counts 0..3, then step advances; at step 4 the record is
 * released (func_800319F4). Otherwise it looks up step's table entry and passes it, with the word-2
 * address of the func_8002DC84 buffer built from the record's key, to func_8002DE04.
 * The (s8) casts on tick/step are needed: without them the compares and the table index change
 * (5, 4 and 1 differing lines; 172 -> 168 B). */
void func_80101CE8(ObjHdr *h) {
    StgStepRec *rec = (StgStepRec *)h;
    s32 words[4];
    u8 slot[8]; /* unused here; shared frame slot of the sibling handlers st1e func_80103B84, st17 func_80114B80, st02 func_8010652C (they fill it); without it the frame is 0x28, not 0x30: 6 lines off */

    rec->tick++;
    if ((s8)rec->tick == 4) {
        rec->tick = 0;
        rec->step++;
        if ((s8)rec->step == 4) {
            func_800319F4((u8 *)rec);
            return;
        }
    }
    func_8002DC84(words, rec->key, 0, 5);
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)words[2]), 0, D_801027F4[(s8)rec->step]);
}

u8 *func_800316BC(void); /* main: the next free slot of the 16-slot pool of 0x24 bytes */
s32 func_8003AC24(s32 arg0);

typedef struct { u8 kind; u8 pad1; u8 f2; u8 pad3[0x9]; s8 f0C; s8 f0D; u8 pad0E[0xE]; s32 f1C; } StgPoolSlotB; /* PS1-layout, partial: the pool slot's first 0x20 bytes */
PS1_LAYOUT(StgPoolSlotB, 0x20);

/* Calls func_800316BC; when it returns a slot, sets kind = 1, f2 = 0xB, f0D = 0, f0C = 0 and f1C
 * = func_8003AC24(0xC0000). */
/* Proposed Stg_spawn_type_0B: allocates a 0x24-byte pool slot of type 0x0B and initializes its key
 * through func_8003AC24(0xC0000). Retained for main func_8006888C and shared include/memmap.h /
 * pc_hooks.h.
 */
void func_80101D94(void) {
    StgPoolSlotB *slot;

    slot = (StgPoolSlotB *)func_800316BC();
    if (slot != NULL) {
        slot->kind = 1;
        slot->f2 = 0xB;
        slot->f0D = 0;
        slot->f0C = 0;
        slot->f1C = func_8003AC24(0xC0000);
    }
}
