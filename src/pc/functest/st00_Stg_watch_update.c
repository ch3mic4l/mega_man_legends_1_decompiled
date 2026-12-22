/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, pool addresses, flag numbers, pad words and expected images derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_watch_update` of the st00 overlay (src/ovl/st00/stage_entry_and_intro_cues.c; the C symbol of the PC build is st00__Stg_watch_update) and of `func_80105088` of
 * st13 (src/ovl/st13/text_80104F90.c, st13__Stg_watch_update; the same asm under masking of the relocations, its data 0x9850 below st00's) and of `func_801109A4` of st1d (src/ovl/st1d/text_801108AC.c,
 * st1d__Stg_watch_update; the same asm, its data 0x7E14 below st00's) and of `func_801179AC` of st09 (src/ovl/st09/text_801178B4.c, st09__Stg_watch_update; the same asm, its data 0x3B0C below st00's) and of `func_8010918C` of st0e (st0e__Stg_watch_update, 0x11814 below), `func_801012CC` of st14 (st14__Stg_watch_update, 0xC28C below) and `func_80124158` of st1a (st1a__Stg_watch_update, 0x17270 *above*: g_shift wraps in 32 bits): run_unit runs the whole test once for each, g_shift being the difference; the text below names st00's addresses): the per-frame watch of a stage record. The asm is Stg_watch_update.s of the matching build's split (1,216 bytes). What it does, from the asm:
 *
 *   - the record R (the argument): the word +0x14 is the address E of a list of 12-byte entries, the halfword -1 at +0 of an entry ends it; the signed byte +0x1C is R's key.
 *     Each entry has the halfword +2 (its key), the signed bytes +4 and +5 (x, z), the bytes +6 and +7 (w, h) and the word +8 (the address of 24-byte target records, whose
 *     word +0x14 is a flag number). A list whose first halfword is -1 does nothing but the final copies;
 *   - an entry whose key (signed halfword) equals R's key (the signed byte): branch A, when the byte St00_watch_first_spawn_id is not 0xFF: for each pair of the array at St00_watch_spawn_pairs (a signed
 *     slot byte, a code byte; the list ends at the code 0xFF, read after every pair) the class of the code (Pool_class_of_id) names a pad word and its copy (0x20: Pool_class20_in_use /
 *     D_801224E0, 0x40: Pool_class40_in_use / D_801224DC, 0x60: Pool_class60_in_use / D_801224E4, 0xE0: Pool_classE0_in_use / D_801224E8; any other class skips the pair); when ((cur ^ prev) & prev) has
 *     the bit PS1_KSEG0_BASE >> (code & 0x1F), Sce_flag_set sets the flag at +0x14 of the entry's target record `slot` (the entry's own target address);
 *   - any other entry, when the player's cell is inside its box ((s16 Player_work_pos >> 9) - x below w and (s16 D_800B51C8 >> 9) - z below h, both unsigned): branch B: unless R's key
 *     is -1 or St00_watch_first_spawn_id is 0xFF, for each pair of a class, the object o = Nearobj_lookup_id(code) (read before the pad words): with the edge above, the same flag as in A; else o's
 *     byte +8 = 2 and its handler (a code address read from the scratchpad tables 0x58 / 0x5C by o's byte +2 and then +4 for the classes 0x20 / 0x40, from 0x60 / 0x6C by +2
 *     for 0x60 / 0xE0) is called with o; then R's word +0x18 = E (as stored) and R's byte +8 = 2;
 *   - each entry is followed by the next (E + 12); at the end the four pad words are copied to their copies (read after the loop).
 *
 * Expectations. (1) The literal rows `lits`: the complete image (the record, the entry list, three target areas, the flag array, the pad copies and the pair array, the four
 * pad words, the player's halfwords, the scratchpad, the handler tables and the first 16 bytes of every pool slot of the four classes) = the initial image with only the changes
 * listed by hand (patches; the flag bytes are ORed, so no sentinel is assumed), plus the list of the handler calls (handler, object address, the object's state byte seen) derived
 * by hand: the object addresses are pool base + slot * stride (D_8009F108 + 0x3C0 * slot, Pool_class40_records + 0x5A4 * slot, Pool_class60_records + 0x10C * slot, Pool_classE0_records + 0x50 * slot), the
 * flag numbers are 0x100 + 0x20 * area + 3 * (slot + 7) and are below 0x500 (Sce_flag_set has its own test; below 0x500 it sets exactly one bit). (2) `model()`, the asm in its
 * own order (registers as variables, the asm's labels as gotos, loads and stores where the asm has them, the real callees Pool_class_of_id, Nearobj_lookup_id, Sce_flag_set and the
 * handlers through the scratchpad tables), run on the initial image, then the image rebuilt and the C run: model == literal == C on the whole image and on the call log. The
 * collateral-store control (`fi_control`) and the model-only controls (`g_wrong` 1..18, each rejected by the rows and the first sweep cases). (3) Seeded random cases with the
 * paths counted; eight native handlers (the table entries select them), each logs its call, the object it got and its state byte, and a case lets the handlers write up to three
 * values (pokes: the pair array, the pad words and their copies, the list, R's key, the player, a flag number, an object's kind) at chosen call numbers, which the asm reads
 * after the call. */
#include "functest.h"

#include "fullimg.h"

#include "common.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "nearobj.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "r4.h"

#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

void st00__Stg_watch_update(StgRec *rec);
void st13__Stg_watch_update(StgRec *rec);
void st1d__Stg_watch_update(StgRec *rec);
void st09__Stg_watch_update(StgRec *rec);
void st0e__Stg_watch_update(StgRec *rec);
void st14__Stg_watch_update(StgRec *rec);
void st1a__Stg_watch_update(StgRec *rec);
s32 Pool_class_of_id(u32 id);
void Sce_flag_set(u32 n);

#define NA 3     /* target areas */
#define NH 8     /* handlers */
#define LOGN 64

#define REC_OFF 0x001F0000u
#define REC_LEN 0x40u
#define LST_OFF 0x001F1000u /* the entry list: five entries at most */
#define LST_LEN 0x40u
#define TGA_OFF(n) (0x001F2000u + 0x200u * (n)) /* target area n: a window of 0x180 bytes whose record 0 is at +0xB0 */
#define TGA_LEN 0x180u
#define TGA_BASE 0xB0u
#define FLG_OFF 0x000BE378u
#define FLG_LEN 0xA0u
#define PAD_OFF (0x001224D0u - g_shift) /* the pad copies (0xC..0x1B) and the pair array (0x1C..) */
#define PAD_LEN 0x50u
#define PL_OFF 0x000B51C4u
#define PL_LEN 0x10u
#define SP_LEN 0x80u
#define TB_OFF 0x001F4000u /* the handler tables: table t at +0x50 * t, its sub-tables at +0x10 + 0x10 * kind */
#define TB_LEN 0x100u

#define CODE_ARR (0x001224ECu - g_shift) /* St00_watch_spawn_pairs: slot of pair j at +2j, its code at +1+2j */

static const u32 curoff[4] = {0x000987E8u, 0x00098B20u, 0x000987CCu, 0x000989CCu};   /* classes 0x20, 0x40, 0x60, 0xE0 */
static u32 g_shift;                /* the unit's data lies g_shift below st00's (st13: 0x9850): every address the function reads is st00's minus it */
typedef void UnitFn(StgRec *);
static UnitFn *g_unit_fn;     /* the unit's function */
static const char *g_unit;
static u32 prevoff[4]; /* set per unit by set_unit */
static const u32 spoff[4] = {0x58u, 0x5Cu, 0x60u, 0x6Cu};
static const u32 poolbase[4] = {0x0009F108u, 0x000C3580u, 0x0009CF88u, 0x000BF118u};
static const u32 poolstride[4] = {0x3C0u, 0x5A4u, 0x10Cu, 0x50u};

typedef struct {
    u8 rec[REC_LEN];
    u8 lst[LST_LEN];
    u8 tga[NA][TGA_LEN];
    u8 flg[FLG_LEN];
    u8 pad[PAD_LEN];
    u8 cur[16];
    u8 pl[PL_LEN];
    u8 sp[SP_LEN];
    u8 tb[TB_LEN];
    u8 obj[4][32][16];
} Img;
#define IO(field, i) ((u32)offsetof(Img, field) + (i))

typedef struct {
    s16 id, key;
    s8 x, z;
    u8 w, h;
    u8 area, al;
} Ent;

typedef struct {
    u8 at, w, type;
    u32 off, val;
} Poke;

typedef struct {
    u8 nent;
    Ent ent[4];
    u8 al_list;
    s8 rkey;
    u8 rf08;
    s16 px, pz;
    u8 npair;
    u8 slot[8], code[8];
    u32 cur[4], prev[4];
    u16 fnum[NA][15];
    u8 okind[4][32], osub[4][32];
    u8 hm[4][4][4];
    u8 al_tab; /* bit n: the scratchpad pointer n is KSEG1; bits 4..7: the table 0 / 1 / 2 / 3 top-level words are KSEG1 */
    Poke pk[3];
} Case;

typedef struct {
    u32 h, obj, state;
} Call;

/* ---- the handlers ---- */
static Call g_log[LOGN];
static u32 g_ncall;
static Poke g_pk[3];
static u32 h_calls[NH];
static u32 poke_hit[10];

static void wrn(u32 off, u32 w, u32 v) {
    u8 *p = ps1ram + off;

    if (w == 1)
        *p = (u8)v;
    else if (w == 2)
        memcpy(p, &(u16){(u16)v}, 2);
    else
        memcpy(p, &v, 4);
}
static void handler(u32 k, void *obj) {
    u32 n = ++g_ncall, i;

    if (n <= LOGN) {
        g_log[n - 1].h = k;
        g_log[n - 1].obj = ps1_from_host(obj);
        /* PS1-layout: the handler's object, its state byte +8 */
        g_log[n - 1].state = ((u8 *)obj)[8];
    }
    h_calls[k]++;
    for (i = 0; i < 3; i++)
        if (g_pk[i].at == n) {
            wrn(g_pk[i].off, g_pk[i].w, g_pk[i].val);
            poke_hit[g_pk[i].type]++;
        }
}
static void h0(ObjHdr *r) { handler(0, r); }
static void h1(ObjHdr *r) { handler(1, r); }
static void h2(ObjHdr *r) { handler(2, r); }
static void h3(ObjHdr *r) { handler(3, r); }
static void h4(ObjHdr *r) { handler(4, r); }
static void h5(ObjHdr *r) { handler(5, r); }
static void h6(ObjHdr *r) { handler(6, r); }
static void h7(ObjHdr *r) { handler(7, r); }

#define HADDR(n) (PS1_KSEG0_BASE + 0x11000u + 0x100u * (n))
static const Ps1FnEntry r4_e[] = {
    {HADDR(0), (void (*)(void))h0}, {HADDR(1), (void (*)(void))h1}, {HADDR(2), (void (*)(void))h2}, {HADDR(3), (void (*)(void))h3},
    {HADDR(4), (void (*)(void))h4}, {HADDR(5), (void (*)(void))h5}, {HADDR(6), (void (*)(void))h6}, {HADDR(7), (void (*)(void))h7},
};
static const char *const r4_n[] = {"h0", "h1", "h2", "h3", "h4", "h5", "h6", "h7"};
static const Ps1FnTable r4_t = {r4_e, r4_n, NH, NULL, 0};

/* ---- helpers ---- */
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u8 sentinel(u32 k) { return (u8)(0xA5u ^ (k * 0x2Fu) ^ (k >> 8)); }
static void fill(u8 *p, u32 len, u32 tag) {
    u32 k;

    for (k = 0; k < len; k++)
        p[k] = sentinel(tag * 0x1000u + k);
}

static u32 rng_state = 0x111810u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static s32 rnd(s32 lo, s32 hi) { return lo + (s32)(rng() % (u32)(hi - lo + 1)); }

static u32 aliased(u32 off, int k1) { return off | (k1 ? PS1_KSEG1_BASE : PS1_KSEG0_BASE); }

/* the initial state of a case */
static void setup(const Case *c) {
    u32 i, a, ci, k, s;
    u8 *r;

    fill(ps1ram + REC_OFF, REC_LEN, 1);
    r = ps1ram + REC_OFF;
    /* PS1-layout: the stage record image: list word +0x14, key byte +0x1C, state byte +8 */
    wr32(r + 0x14, aliased(LST_OFF, c->al_list));
    r[0x1C] = (u8)c->rkey;
    r[8] = c->rf08;
    fill(ps1ram + LST_OFF, LST_LEN, 2);
    for (i = 0; i < c->nent; i++) {
        u8 *e = ps1ram + LST_OFF + 12 * i;

        /* PS1-layout: a 12-byte StgWatch entry image: id +0, key +2, box x/z/w/h +4..+7, target word +8 */
        memcpy(e + 0, &c->ent[i].id, 2);
        memcpy(e + 2, &c->ent[i].key, 2);
        e[4] = (u8)c->ent[i].x;
        e[5] = (u8)c->ent[i].z;
        e[6] = c->ent[i].w;
        e[7] = c->ent[i].h;
        wr32(e + 8, aliased(TGA_OFF(c->ent[i].area) + TGA_BASE, c->ent[i].al));
    }
    memcpy(ps1ram + LST_OFF + 12 * c->nent, &(s16){-1}, 2);
    for (a = 0; a < NA; a++) {
        fill(ps1ram + TGA_OFF(a), TGA_LEN, 3 + a);
        for (i = 0; i < 15; i++)
            wr32(ps1ram + TGA_OFF(a) + TGA_BASE + 24 * i - 24 * 7 + 0x14, c->fnum[a][i]);
    }
    fill(ps1ram + FLG_OFF, FLG_LEN, 6);
    fill(ps1ram + PAD_OFF, PAD_LEN, 7);
    for (ci = 0; ci < 4; ci++) {
        wr32(ps1ram + curoff[ci], c->cur[ci]);
        wr32(ps1ram + prevoff[ci], c->prev[ci]);
    }
    for (i = 0; i < c->npair; i++) {
        ps1ram[CODE_ARR + 2 * i] = c->slot[i];
        ps1ram[CODE_ARR + 1 + 2 * i] = c->code[i];
    }
    ps1ram[CODE_ARR + 1 + 2 * c->npair] = 0xFF;
    fill(ps1ram + PL_OFF, PL_LEN, 8);
    memcpy(ps1ram + PL_OFF, &c->px, 2);
    memcpy(ps1ram + PL_OFF + 4, &c->pz, 2);
    fill(g_scratch, SP_LEN, 9);
    fill(ps1ram + TB_OFF, TB_LEN, 10);
    for (k = 0; k < 4; k++) {
        u32 top = TB_OFF + 0x50 * k;

        wr32(g_scratch + spoff[k], aliased(top, (c->al_tab >> k) & 1));
        for (i = 0; i < 4; i++) {
            if (k < 2) {
                u32 sub = top + 0x10 + 0x10 * i;

                wr32(ps1ram + top + 4 * i, aliased(sub, (c->al_tab >> (4 + k)) & 1));
                for (s = 0; s < 4; s++)
                    wr32(ps1ram + sub + 4 * s, HADDR(c->hm[k][i][s]));
            } else {
                wr32(ps1ram + top + 4 * i, HADDR(c->hm[k][i][0]));
            }
        }
    }
    for (ci = 0; ci < 4; ci++)
        for (s = 0; s < 32; s++) {
            u8 *o = ps1ram + poolbase[ci] + s * poolstride[ci];

            fill(o, 16, 0x20 + ci * 32 + s);
            /* PS1-layout: the pool object image: kind +2, sub +4, state +8 */
            o[2] = c->okind[ci][s];
            o[4] = c->osub[ci][s];
            o[8] = 0x7E;
        }
    memcpy(g_pk, c->pk, sizeof(g_pk));
    g_ncall = 0;
    memset(g_log, 0, sizeof(g_log));
}
static void snap(Img *im) {
    u32 a, ci, s;

    memcpy(im->rec, ps1ram + REC_OFF, REC_LEN);
    memcpy(im->lst, ps1ram + LST_OFF, LST_LEN);
    for (a = 0; a < NA; a++)
        memcpy(im->tga[a], ps1ram + TGA_OFF(a), TGA_LEN);
    memcpy(im->flg, ps1ram + FLG_OFF, FLG_LEN);
    memcpy(im->pad, ps1ram + PAD_OFF, PAD_LEN);
    for (ci = 0; ci < 4; ci++)
        memcpy(im->cur + 4 * ci, ps1ram + curoff[ci], 4);
    memcpy(im->pl, ps1ram + PL_OFF, PL_LEN);
    memcpy(im->sp, g_scratch, SP_LEN);
    memcpy(im->tb, ps1ram + TB_OFF, TB_LEN);
    for (ci = 0; ci < 4; ci++)
        for (s = 0; s < 32; s++)
            memcpy(im->obj[ci][s], ps1ram + poolbase[ci] + s * poolstride[ci], 16);
}
static void put(const Img *im) {
    u32 a, ci, s;

    memcpy(ps1ram + REC_OFF, im->rec, REC_LEN);
    memcpy(ps1ram + LST_OFF, im->lst, LST_LEN);
    for (a = 0; a < NA; a++)
        memcpy(ps1ram + TGA_OFF(a), im->tga[a], TGA_LEN);
    memcpy(ps1ram + FLG_OFF, im->flg, FLG_LEN);
    memcpy(ps1ram + PAD_OFF, im->pad, PAD_LEN);
    for (ci = 0; ci < 4; ci++)
        memcpy(ps1ram + curoff[ci], im->cur + 4 * ci, 4);
    memcpy(ps1ram + PL_OFF, im->pl, PL_LEN);
    memcpy(g_scratch, im->sp, SP_LEN);
    memcpy(ps1ram + TB_OFF, im->tb, TB_LEN);
    for (ci = 0; ci < 4; ci++)
        for (s = 0; s < 32; s++)
            memcpy(ps1ram + poolbase[ci] + s * poolstride[ci], im->obj[ci][s], 16);
}

/* ---- the path counters (the model's) ---- */
typedef struct {
    u32 n, empty, branch_a, b_in, b_out_x, b_out_z, b_key_m1, b_ff, a_ff, edge_a[4], notify_b[4], handler[4], skip, w1, multi, neg_slot, neg_pos, key_ff, alias, early_end;
    u32 hh[NH];
} Cnt;
static Cnt cnt;
static int g_count;
static int g_wrong; /* the model-only control: 0 = the faithful model */

/* ---- the asm, transcribed ---- */
static u8 L8(u32 a) { return *(u8 *)ps1_to_host(a); }
static u32 L16u(u32 a) { u16 v; memcpy(&v, ps1_to_host(a), 2); return v; }
static u32 L32(u32 a) { u32 v; memcpy(&v, ps1_to_host(a), 4); return v; }
static void S8(u32 a, u8 v) { *(u8 *)ps1_to_host(a) = v; }
static void S32(u32 a, u32 v) { memcpy(ps1_to_host(a), &v, 4); }
static u32 SX8(u32 a) { return (u32)(s32)(s8)L8(a); }
static u32 SX16(u32 a) { return (u32)(s32)(s16)L16u(a); }

/* Sce_flag_set; a wrong model (g_wrong) may fetch a flag number from outside the target windows: those it does not set (the real function would write to the
 * flag array at n >> 3, anywhere), the faithful model always calls it (the cases keep every flag number below 0x500) */
static void m_setflag(u32 n) {
    if (g_wrong != 0 && n >= 0x500)
        return;
    Sce_flag_set(n);
}

static void callh(u32 code, u32 obj) {
    ((ObjCall *)pc_ps1_fn(code))((ObjHdr *)ps1_to_host(obj));
}

static void model(u32 fp) {
    u32 s0, s1 = 0, s2, s3, s4, s5, s6, s7, v0, v1, a0, a1, a2, first_s2 = 0, first_s1 = 0, early = 0, stale[4];
    int ci = 0, have_early = 0;

    stale[0] = L32((PS1_KSEG0_BASE + 0x987E8));
    stale[1] = L32((PS1_KSEG0_BASE + 0x98B20));
    stale[2] = L32((PS1_KSEG0_BASE + 0x987CC));
    stale[3] = L32((PS1_KSEG0_BASE + 0x989CC));
    s4 = L32(fp + 0x14);
    v1 = SX16(s4);
    s7 = fp + 0x14;
    if (v1 == 0xFFFFFFFFu) {
        if (g_count) cnt.empty++;
        goto fin;
    }
    s6 = 0xFF;
    s3 = PS1_KSEG0_BASE;
    s5 = 2;
    s2 = s4 + 8;
    first_s2 = s2;
loop:
    v0 = L8(s7 + 8);
    v1 = SX16(s2 - 6);
    a2 = v0 << 24;
    v0 = (u32)((s32)a2 >> 24);
    if (g_wrong == 7)
        v0 = a2 >> 24;
    if (v1 == v0)
        goto brA;
    v0 = L16u((PS1_KSEG0_BASE + 0xB51C4));
    a0 = g_wrong == 18 ? L8(s2 - 4) : SX8(s2 - 4);
    v1 = L16u((PS1_KSEG0_BASE + 0xB51C8));
    v0 = (u32)((s32)(v0 << 16) >> 25);
    if (g_wrong == 2)
        v0 = L16u((PS1_KSEG0_BASE + 0xB51C4)) >> 9;
    a1 = v0 - a0;
    v1 = (u32)((s32)(v1 << 16) >> 25);
    a0 = SX8(s2 - 3);
    v0 = L8(s2 - 2);
    v0 = a1 < v0;
    v1 = v1 - a0;
    if (!v0) {
        if (g_count) cnt.b_out_x++;
        goto next;
    }
    v0 = L8(s2 - (g_wrong == 10 ? 2 : 1));
    v0 = v1 < v0;
    if (g_wrong == 16)
        v0 = 1;
    if (!v0) {
        if (g_count) cnt.b_out_z++;
        goto next;
    }
    v1 = (u32)((s32)a2 >> 24);
    v0 = 0xFFFFFFFFu;
    if (g_count) cnt.b_in++;
    if (v1 == v0) {
        if (g_count) cnt.b_key_m1++;
        goto setw;
    }
    v0 = L8((PS1_KSEG0_BASE + 0x1224EDu - g_shift));
    s1 = (PS1_KSEG0_BASE + 0x1224ECu - g_shift);
    if (v0 == s6) {
        if (g_count) cnt.b_ff++;
        goto setw;
    }
    first_s1 = s1;
    s0 = s1 + 1;
bloop:
    a0 = L8(s0);
    v0 = (u32)Pool_class_of_id(a0);
    v1 = v0;
    if (g_wrong == 17 && v1 != 0x20 && v1 != 0x40 && v1 != 0x60 && v1 != 0xE0) {
        s0 += 1;
        goto bafter;
    }
    if (v1 == 0x40)
        goto b40;
    if (v1 == 0x20)
        goto b20;
    if (v1 == 0x60)
        goto b60;
    if (v1 == 0xE0)
        goto be0;
    s0 += 2;
    if (g_count) cnt.skip++;
    goto bafter;
b20:
    a0 = L8(s0);
    v0 = ps1_from_host(Nearobj_lookup_id((u8)a0));
    v1 = L32((PS1_KSEG0_BASE + 0x987E8));
    a0 = L32((PS1_KSEG0_BASE + 0x1224E0u - g_shift));
    a1 = L8(s0);
    v1 = v1 ^ a0;
    v1 = v1 & a0;
    a1 = a1 & 0x1F;
    a0 = v0;
    v0 = s3 >> a1;
    v0 = v1 & v0;
    ci = 0;
    if (v0)
        goto bnotify;
    v1 = L8(a0 + 2);
    if (g_wrong != 11)
        S8(a0 + 8, (u8)s5);
    v0 = L32(SCRATCHPAD(0x58));
    v1 <<= 2;
    v1 += v0;
    v0 = L8(a0 + 4);
    v1 = L32(v1);
    v0 <<= 2;
    if (g_wrong == 9) {
        v0 = L8(a0 + 2) << 2;
        v1 = L32(L32(SCRATCHPAD(0x58)) + (L8(a0 + 4) << 2));
    }
    goto bcall;
b40:
    a0 = L8(s0);
    v0 = ps1_from_host(Nearobj_lookup_id((u8)a0));
    v1 = L32(g_wrong == 13 ? (PS1_KSEG0_BASE + 0x987CC) : (PS1_KSEG0_BASE + 0x98B20));
    a0 = L32((PS1_KSEG0_BASE + 0x1224DCu - g_shift));
    a1 = L8(s0);
    v1 = v1 ^ a0;
    v1 = v1 & a0;
    a1 = a1 & 0x1F;
    a0 = v0;
    v0 = s3 >> a1;
    v0 = v1 & v0;
    ci = 1;
    if (v0)
        goto bnotify;
    v1 = L8(a0 + 2);
    if (g_wrong != 11)
        S8(a0 + 8, (u8)s5);
    v0 = L32(SCRATCHPAD(0x5C));
    v1 <<= 2;
    v1 += v0;
    v0 = L8(a0 + 4);
    v1 = L32(v1);
    v0 <<= 2;
    goto bcall;
b60:
    a0 = L8(s0);
    v0 = ps1_from_host(Nearobj_lookup_id((u8)a0));
    v1 = L32((PS1_KSEG0_BASE + 0x987CC));
    a0 = L32((PS1_KSEG0_BASE + 0x1224E4u - g_shift));
    a1 = L8(s0);
    v1 = v1 ^ a0;
    v1 = v1 & a0;
    a1 = a1 & 0x1F;
    a0 = v0;
    v0 = s3 >> a1;
    v0 = v1 & v0;
    ci = 2;
    if (v0)
        goto bnotify;
    v0 = L8(a0 + 2);
    S8(a0 + 8, (u8)s5);
    v1 = L32(g_wrong == 12 ? SCRATCHPAD(0x6C) : SCRATCHPAD(0x60));
    v0 <<= 2;
    goto bcall;
be0:
    a0 = L8(s0);
    v0 = ps1_from_host(Nearobj_lookup_id((u8)a0));
    v1 = L32((PS1_KSEG0_BASE + 0x989CC));
    a0 = L32((PS1_KSEG0_BASE + 0x1224E8u - g_shift));
    a1 = L8(s0);
    v1 = v1 ^ a0;
    v1 = v1 & a0;
    a1 = a1 & 0x1F;
    a0 = v0;
    v0 = s3 >> a1;
    v0 = v1 & v0;
    ci = 3;
    if (!v0) {
        v0 = L8(a0 + 2);
        S8(a0 + 8, (u8)s5);
        v1 = L32(g_wrong == 12 ? SCRATCHPAD(0x60) : SCRATCHPAD(0x6C));
        v0 <<= 2;
        goto bcall;
    }
bnotify:
    if (g_count) cnt.notify_b[ci]++;
    v0 = g_wrong == 1 ? L8(s1) : SX8(s1);
    v1 = (v0 << 1) + v0;
    v0 = L32(g_wrong == 14 ? first_s2 : s2);
    v1 <<= 3;
    v1 += v0;
    a0 = L32(v1 + 0x14);
    s0 += 2;
    m_setflag(a0);
    goto bafter;
bcall:
    if (g_count) cnt.handler[ci]++;
    v0 = v0 + v1;
    v0 = L32(v0);
    s0 += 2;
    early = L8(s0);
    have_early = 1;
    callh(v0, a0);
bafter:
    v0 = L8(s0);
    if (g_wrong == 6 && have_early)
        v0 = early;
    have_early = 0;
    if (g_wrong != 0 && s0 >= (PS1_KSEG0_BASE + 0x122500)) /* a wrong model may lose the end of the pair array: it ends at the window's end */
        v0 = s6;
    s1 += 2;
    if (v0 != s6)
        goto bloop;
setw:
    S32(s7 + 4, g_wrong == 8 ? s2 : s4);
    if (g_count) cnt.w1++;
    if (g_wrong != 3)
        S8(fp + 8, (u8)s5);
    goto next;
brA:
    if (g_count) cnt.branch_a++;
    v0 = L8((PS1_KSEG0_BASE + 0x1224EDu - g_shift));
    s1 = (PS1_KSEG0_BASE + 0x1224ECu - g_shift);
    first_s1 = s1;
    if (v0 == s6) {
        if (g_count) cnt.a_ff++;
        goto next;
    }
    s0 = s1 + 1;
aloop:
    a0 = L8(s0);
    v0 = (u32)Pool_class_of_id(a0);
    v1 = v0;
    if (v1 == 0x40)
        goto a40;
    if (v1 == 0x20)
        goto a20;
    if (v1 == 0x60)
        goto a60;
    if (v1 == 0xE0)
        goto ae0;
    s0 += 2;
    if (g_count) cnt.skip++;
    goto ac38;
a20:
    v0 = L32((PS1_KSEG0_BASE + 0x987E8));
    v1 = L32((PS1_KSEG0_BASE + 0x1224E0u - g_shift));
    ci = 0;
    goto abec;
a40:
    v0 = L32((PS1_KSEG0_BASE + 0x98B20));
    v1 = L32((PS1_KSEG0_BASE + 0x1224DCu - g_shift));
    ci = 1;
    goto abec;
a60:
    v0 = L32((PS1_KSEG0_BASE + 0x987CC));
    v1 = L32((PS1_KSEG0_BASE + 0x1224E4u - g_shift));
    ci = 2;
    goto abec;
ae0:
    v0 = L32((PS1_KSEG0_BASE + 0x989CC));
    v1 = L32((PS1_KSEG0_BASE + 0x1224E8u - g_shift));
    ci = 3;
abec:
    a0 = L8(s0);
    v0 = v0 ^ v1;
    v1 = g_wrong == 4 ? (v0 & (v0 ^ v1)) : (v0 & v1);
    a1 = a0 & 0x1F;
    v0 = s3 >> a1;
    v0 = v1 & v0;
    if (!v0)
        goto ac34;
    if (g_count) cnt.edge_a[ci]++;
    v0 = g_wrong == 15 ? SX8(first_s1) : SX8(s1);
    v1 = (v0 << 1) + v0;
    v0 = L32(s2);
    v1 <<= 3;
    v1 += v0;
    a0 = L32(v1 + 0x14);
    m_setflag(a0);
ac34:
    s0 += 2;
ac38:
    v0 = L8(s0);
    if (g_wrong != 0 && s0 >= (PS1_KSEG0_BASE + 0x122500))
        v0 = s6;
    s1 += 2;
    if (v0 != s6)
        goto aloop;
next:
    s4 += 0xC;
    v1 = SX16(s4);
    s2 += 0xC;
    if (v1 != 0xFFFFFFFFu)
        goto loop;
fin:
    v0 = L32((PS1_KSEG0_BASE + 0x987E8));
    v1 = L32((PS1_KSEG0_BASE + 0x98B20));
    a0 = L32((PS1_KSEG0_BASE + 0x987CC));
    a1 = L32((PS1_KSEG0_BASE + 0x989CC));
    if (g_wrong == 5) {
        v0 = stale[0];
        v1 = stale[1];
        a0 = stale[2];
        a1 = stale[3];
    }
    S32((PS1_KSEG0_BASE + 0x1224E0u - g_shift), v0);
    S32((PS1_KSEG0_BASE + 0x1224DCu - g_shift), v1);
    S32((PS1_KSEG0_BASE + 0x1224E4u - g_shift), a0);
    S32((PS1_KSEG0_BASE + 0x1224E8u - g_shift), a1);
}

/* ---- the literal rows ---- */
typedef struct {
    u32 off, len, val;
    int op; /* 0 set, 1 or */
} Patch;
#define SET8(o, v) {(o), 1, (v), 0}
#define SET16(o, v) {(o), 2, (v), 0}
#define SET32(o, v) {(o), 4, (v), 0}
#define OR8(o, v) {(o), 1, (v), 1}

typedef struct {
    const char *name;
    Case c;
    Patch p[24];
    u32 np;
    Call calls[8];
    u32 ncalls;
} Lit;

static void apply_patches(Img *want, const Lit *l) {
    u32 i, k;

    for (i = 0; i < l->np; i++) {
        u8 *p = (u8 *)want + l->p[i].off;

        if (l->p[i].op == 1) {
            *p |= (u8)l->p[i].val;
        } else {
            for (k = 0; k < l->p[i].len; k++)
                p[k] = (u8)(l->p[i].val >> (8 * k));
        }
    }
}

static unsigned fx_fail;

/* run one case: model, then the C; compare them with each other, with the literal image `want` and with the literal calls */
static void run_case(const Case *c, const char *what, const Lit *lit, Img *out_c, Img *out_m, Img *out_want) {
    static Img init, m, cc, want;
    Call lm[LOGN], lc[LOGN];
    u32 nm, nc;
    int bad = 0;

    setup(c);
    snap(&init);
    model(PS1_KSEG0_BASE + REC_OFF);
    snap(&m);
    memcpy(lm, g_log, sizeof(lm));
    nm = g_ncall;
    setup(c);
    g_unit_fn((StgRec *)(ps1ram + REC_OFF));
    snap(&cc);
    memcpy(lc, g_log, sizeof(lc));
    nc = g_ncall;
    if (fi_differs((const u8 *)&m, (const u8 *)&cc, sizeof(Img))) {
        fi_cmp(what, "the C against the model", (const u8 *)&m, (const u8 *)&cc, 0, sizeof(Img));
        bad = 1;
    }
    if (nm != nc || memcmp(lm, lc, sizeof(lm)) != 0) {
        fprintf(stderr, "%s: the handler calls differ: model %u, C %u\n", what, nm, nc);
        bad = 1;
    }
    if (lit) {
        want = init;
        apply_patches(&want, lit);
        if (fi_cmp(what, "the model", (const u8 *)&want, (const u8 *)&m, 0, sizeof(Img)))
            bad = 1;
        if (fi_cmp(what, "the C", (const u8 *)&want, (const u8 *)&cc, 0, sizeof(Img)))
            bad = 1;
        if (nm != lit->ncalls || nc != lit->ncalls || (lit->ncalls && memcmp(lm, lit->calls, lit->ncalls * sizeof(Call)) != 0) ||
            (lit->ncalls && memcmp(lc, lit->calls, lit->ncalls * sizeof(Call)) != 0)) {
            fprintf(stderr, "%s: the handler calls differ from the literal calls (model %u, C %u, literal %u)\n", what, nm, nc, lit->ncalls);
            bad = 1;
        }
    }
    if (out_c) *out_c = cc;
    if (out_m) *out_m = m;
    if (out_want) *out_want = want;
    if (bad)
        fx_fail++;
}

/* a quiet case: everything equal, no edge, the box around the player */
static void base_case(Case *c) {
    u32 a, i, ci, s, k;

    memset(c, 0, sizeof(*c));
    c->rkey = 5;
    c->rf08 = 0x33;
    c->px = 0x0600;
    c->pz = 0x0A00;
    for (ci = 0; ci < 4; ci++)
        c->cur[ci] = c->prev[ci] = 0xA5A5A500u + ci;
    for (a = 0; a < NA; a++)
        for (i = 0; i < 15; i++)
            c->fnum[a][i] = (u16)(0x100 + 0x20 * a + 3 * i);
    for (ci = 0; ci < 4; ci++)
        for (s = 0; s < 32; s++)
            c->okind[ci][s] = c->osub[ci][s] = 3;
    for (k = 0; k < 4; k++)
        for (i = 0; i < 4; i++)
            for (s = 0; s < 4; s++)
                c->hm[k][i][s] = (u8)((k * 3 + i * 5 + s * 2 + 1) & 7);
    c->ent[0] = (Ent){.id = 1, .key = 7, .x = 1, .z = 2, .w = 3, .h = 4, .area = 0, .al = 0};
    c->nent = 1;
}

/* the patches common to all rows: the pad copies = the pad words at the end */
static void copies(Lit *l) {
    u32 ci;

    for (ci = 0; ci < 4; ci++) {
        Patch p = SET32(IO(pad, prevoff[ci] - PAD_OFF), l->c.cur[ci]);

        l->p[l->np++] = p;
    }
}

static Lit lits[16];
static u32 nlits;

static Lit *newrow(const char *nm) {
    Lit *l = &lits[nlits++];

    memset(l, 0, sizeof(*l));
    l->name = nm;
    return l;
}
#define NEWROW(nm) newrow(nm)

static void build_rows(void) {
    Lit *l;
    Case *c;

    nlits = 0;

    l = NEWROW("empty list");
    c = &l->c;
    base_case(c);
    c->nent = 0;
    c->cur[0] = 0x11111111u;
    c->cur[1] = 0x22222222u;
    c->cur[2] = 0x33333333u;
    c->cur[3] = 0x44444444u;
    copies(l);

    /* A: key equal, the edge of the class 0x20 code 0x25 (bit 0x04000000: prev has it, cur not); slot 2 of area 0: flag 0x11B = byte 0x23 bit 0x10 */
    l = NEWROW("A edge 0x20");
    c = &l->c;
    base_case(c);
    c->ent[0].key = 5;
    c->npair = 1;
    c->slot[0] = 2;
    c->code[0] = 0x25;
    c->cur[0] = 0x00000001u;
    c->prev[0] = 0x04000001u;
    l->p[l->np++] = (Patch)OR8(IO(flg, 0x23), 0x10);
    copies(l);

    /* A: no edge when the bit rises (prev 0, cur set): only the copies */
    l = NEWROW("A rising bit");
    c = &l->c;
    base_case(c);
    c->ent[0].key = 5;
    c->npair = 1;
    c->slot[0] = 2;
    c->code[0] = 0x25;
    c->cur[0] = 0x04000000u;
    c->prev[0] = 0;
    copies(l);

    /* A: classes 0x80 / 0 skipped, 0x60 edge with slot -2 of area 1 (flag 0x12F: byte 0x25 bit 0x01), 0xE0 without edge, 0xE0 edge (code 0xFE: bit 2) with slot -1 (flag 0x132:
     * byte 0x26 bit 0x20) */
    l = NEWROW("A classes");
    c = &l->c;
    base_case(c);
    c->ent[0].key = 5;
    c->ent[0].area = 1;
    c->npair = 6;
    c->slot[0] = 0;
    c->code[0] = 0x85;
    c->slot[1] = 0xFE;
    c->code[1] = 0x7F;
    c->slot[2] = 3;
    c->code[2] = 0xE5;
    c->slot[3] = 1;
    c->code[3] = 0xA3;
    c->slot[4] = 2;
    c->code[4] = 0x05;
    c->slot[5] = 0xFF;
    c->code[5] = 0xFE;
    c->cur[2] = 0;
    c->prev[2] = 1;
    c->cur[3] = 0x04000000u;
    c->prev[3] = 0x04000002u;
    l->p[l->np++] = (Patch)OR8(IO(flg, 0x25), 0x01);
    l->p[l->np++] = (Patch)OR8(IO(flg, 0x26), 0x20);
    copies(l);

    /* A: the first code 0xFF: nothing even with an edge ready */
    l = NEWROW("A empty pairs");
    c = &l->c;
    base_case(c);
    c->ent[0].key = 5;
    c->npair = 0;
    c->cur[0] = 0;
    c->prev[0] = 0x04000000u;
    copies(l);

    /* B in range (dx = 3 - 1 = 2 < 3, dz = 5 - 2 = 3 < 4): class 0x20 code 0x25 without edge: the object of slot 5 of the pool 0x9F108 ((PS1_KSEG0_BASE + 0xA03C8), kind 1, sub 2): the handler 5 of
     * table A; class 0x40 code 0x45: pool 0xC3580 slot 5 ((PS1_KSEG0_BASE + 0xC51B4), kind 0, sub 3): the handler 3 of table B; then R's +0x18 = E and +8 = 2 */
    l = NEWROW("B handlers 0x20 0x40");
    c = &l->c;
    base_case(c);
    c->npair = 2;
    c->slot[0] = 1;
    c->code[0] = 0x25;
    c->slot[1] = 0;
    c->code[1] = 0x45;
    c->cur[0] = 0x04000000u;
    c->prev[0] = 0;
    c->okind[0][5] = 1;
    c->osub[0][5] = 2;
    c->hm[0][1][2] = 5;
    c->okind[1][5] = 0;
    c->osub[1][5] = 3;
    c->hm[1][0][3] = 3;
    l->p[l->np++] = (Patch)SET8(IO(obj[0][5], 8), 2);
    l->p[l->np++] = (Patch)SET8(IO(obj[1][5], 8), 2);
    l->p[l->np++] = (Patch)SET32(IO(rec, 0x18), (PS1_KSEG0_BASE + 0x1F1000));
    l->p[l->np++] = (Patch)SET8(IO(rec, 8), 2);
    copies(l);
    l->calls[0] = (Call){5, (PS1_KSEG0_BASE + 0xA03C8), 2};
    l->calls[1] = (Call){3, (PS1_KSEG0_BASE + 0xC51B4), 2};
    l->ncalls = 2;

    /* B in range: class 0x40 code 0x4A with the edge (bit 0x00200000 in prev 0x40) notifies slot 2 of area 0 (flag 0x11B: byte 0x23 bit 0x10) and leaves its object alone; class 0x60
     * code 0x62 without edge calls the handler 6 of table C for kind 2 on pool 0x9CF88 slot 2 ((PS1_KSEG0_BASE + 0x9D1A0)); class 0xE0 code 0xE3 with the edge (bit 0x10000000 in prev 0xE0) notifies
     * slot 1 (flag 0x118: byte 0x23 bit 0x80) */
    l = NEWROW("B notify and 0x60");
    c = &l->c;
    base_case(c);
    c->npair = 3;
    c->slot[0] = 2;
    c->code[0] = 0x4A;
    c->slot[1] = 0;
    c->code[1] = 0x62;
    c->slot[2] = 1;
    c->code[2] = 0xE3;
    c->cur[1] = 0;
    c->prev[1] = 0x00200000u;
    c->cur[3] = 0;
    c->prev[3] = 0x10000000u;
    c->okind[2][2] = 2;
    c->hm[2][2][0] = 6;
    l->p[l->np++] = (Patch)OR8(IO(flg, 0x23), 0x10 | 0x80);
    l->p[l->np++] = (Patch)SET8(IO(obj[2][2], 8), 2);
    l->p[l->np++] = (Patch)SET32(IO(rec, 0x18), (PS1_KSEG0_BASE + 0x1F1000));
    l->p[l->np++] = (Patch)SET8(IO(rec, 8), 2);
    copies(l);
    l->calls[0] = (Call){6, (PS1_KSEG0_BASE + 0x9D1A0), 2};
    l->ncalls = 1;

    /* B: dx = 5 - 1 = 4 is not below w = 3: nothing but the copies */
    l = NEWROW("B out of range x");
    c = &l->c;
    base_case(c);
    c->px = 0x0A00;
    c->npair = 1;
    c->slot[0] = 1;
    c->code[0] = 0x25;
    c->cur[0] = 0x04000000u;
    copies(l);

    /* B: dz = 7 - 2 = 5 is not below h = 4 (dx is) */
    l = NEWROW("B out of range z");
    c = &l->c;
    base_case(c);
    c->pz = 0x0E00;
    c->npair = 1;
    c->slot[0] = 1;
    c->code[0] = 0x25;
    c->cur[0] = 0x04000000u;
    copies(l);

    /* B with negative cells: the player at (-512, -1024) is the cell (-1, -2); the box x = -2, z = -3 gives dx = 1 < 3, dz = 1 < 4; class 0xE0 code 0xFE without edge: pool 0xBF118
     * slot 0x1E ((PS1_KSEG0_BASE + 0xBFA78)), kind 3: the handler 7 of table E */
    l = NEWROW("B negative cells");
    c = &l->c;
    base_case(c);
    c->px = (s16)0xFE00;
    c->pz = (s16)0xFC00;
    c->ent[0].x = -2;
    c->ent[0].z = -3;
    c->npair = 1;
    c->slot[0] = 0;
    c->code[0] = 0xFE;
    c->okind[3][0x1E] = 3;
    c->hm[3][3][0] = 7;
    l->p[l->np++] = (Patch)SET8(IO(obj[3][0x1E], 8), 2);
    l->p[l->np++] = (Patch)SET32(IO(rec, 0x18), (PS1_KSEG0_BASE + 0x1F1000));
    l->p[l->np++] = (Patch)SET8(IO(rec, 8), 2);
    copies(l);
    l->calls[0] = (Call){7, (PS1_KSEG0_BASE + 0xBFA78), 2};
    l->ncalls = 1;

    /* B in range with R's key -1: no pairs are read, but +0x18 and +8 are set; the same with the first code 0xFF */
    l = NEWROW("B key -1");
    c = &l->c;
    base_case(c);
    c->rkey = -1;
    c->npair = 1;
    c->slot[0] = 1;
    c->code[0] = 0x25;
    c->cur[0] = 0x04000000u;
    l->p[l->np++] = (Patch)SET32(IO(rec, 0x18), (PS1_KSEG0_BASE + 0x1F1000));
    l->p[l->np++] = (Patch)SET8(IO(rec, 8), 2);
    copies(l);

    l = NEWROW("B first code 0xFF");
    c = &l->c;
    base_case(c);
    c->npair = 0;
    l->p[l->np++] = (Patch)SET32(IO(rec, 0x18), (PS1_KSEG0_BASE + 0x1F1000));
    l->p[l->np++] = (Patch)SET8(IO(rec, 8), 2);
    copies(l);

    /* two entries: the first has R's key (branch A: the edge of code 0x25 sets flag 0x11B of its area 0: byte 0x23 bit 0x10), the second is in range (branch B: the same edge notifies
     * through its own area 2: flag 0x15B: byte 0x2B bit 0x10); +0x18 = E + 12 */
    l = NEWROW("two entries");
    c = &l->c;
    base_case(c);
    c->nent = 2;
    c->ent[0].key = 5;
    c->ent[1] = (Ent){.id = 2, .key = 7, .x = 1, .z = 2, .w = 3, .h = 4, .area = 2, .al = 0};
    c->npair = 1;
    c->slot[0] = 2;
    c->code[0] = 0x25;
    c->cur[0] = 0;
    c->prev[0] = 0x04000000u;
    l->p[l->np++] = (Patch)OR8(IO(flg, 0x23), 0x10);
    l->p[l->np++] = (Patch)OR8(IO(flg, 0x2B), 0x10);
    l->p[l->np++] = (Patch)SET32(IO(rec, 0x18), (PS1_KSEG0_BASE + 0x1F100C));
    l->p[l->np++] = (Patch)SET8(IO(rec, 8), 2);
    copies(l);

    /* the handler of the first pair (call 1) writes 0xFF over the second code (0x1224EF) and the pad word Pool_class20_in_use := 0xCAFEF00D: the loop ends after one pair and the copy of the
     * class 0x20 is that word */
    l = NEWROW("handler pokes");
    c = &l->c;
    base_case(c);
    c->npair = 2;
    c->slot[0] = 1;
    c->code[0] = 0x25;
    c->slot[1] = 2;
    c->code[1] = 0x27;
    c->cur[0] = 0x04000000u;
    c->prev[0] = 0;
    c->okind[0][5] = 1;
    c->osub[0][5] = 2;
    c->hm[0][1][2] = 5;
    c->pk[0] = (Poke){.at = 1, .w = 1, .type = 0, .off = 0x1224EFu - g_shift, .val = 0xFF};
    c->pk[1] = (Poke){.at = 1, .w = 4, .type = 2, .off = 0x987E8u, .val = 0xCAFEF00Du};
    l->p[l->np++] = (Patch)SET8(IO(obj[0][5], 8), 2);
    l->p[l->np++] = (Patch)SET8(IO(pad, 0x1F), 0xFF);
    l->p[l->np++] = (Patch)SET32(IO(cur, 0), 0xCAFEF00Du);
    l->p[l->np++] = (Patch)SET32(IO(rec, 0x18), (PS1_KSEG0_BASE + 0x1F1000));
    l->p[l->np++] = (Patch)SET8(IO(rec, 8), 2);
    copies(l);
    l->p[l->np - 4] = (Patch)SET32(IO(pad, prevoff[0] - PAD_OFF), 0xCAFEF00Du);
    l->calls[0] = (Call){5, (PS1_KSEG0_BASE + 0xA03C8), 2};
    l->ncalls = 1;

    /* the KSEG1 forms: the list address, the targets word, the scratchpad pointers and the top-level table words; +0x18 = 0xA01F1000 */
    l = NEWROW("KSEG1 aliases");
    c = &l->c;
    base_case(c);
    c->al_list = 1;
    c->ent[0].al = 1;
    c->al_tab = 0xFF;
    c->npair = 2;
    c->slot[0] = 1;
    c->code[0] = 0x25;
    c->slot[1] = 0xFD;
    c->code[1] = 0x60;
    c->cur[0] = 0x04000000u;
    c->prev[0] = 0;
    c->cur[2] = 0;
    c->prev[2] = 0;
    c->okind[0][5] = 1;
    c->osub[0][5] = 2;
    c->hm[0][1][2] = 4;
    c->okind[2][0] = 0;
    c->hm[2][0][0] = 1;
    l->p[l->np++] = (Patch)SET8(IO(obj[0][5], 8), 2);
    l->p[l->np++] = (Patch)SET8(IO(obj[2][0], 8), 2);
    l->p[l->np++] = (Patch)SET32(IO(rec, 0x18), 0xA01F1000u);
    l->p[l->np++] = (Patch)SET8(IO(rec, 8), 2);
    copies(l);
    l->calls[0] = (Call){4, (PS1_KSEG0_BASE + 0xA03C8), 2};
    l->calls[1] = (Call){1, (PS1_KSEG0_BASE + 0x9CF88), 2};
    l->ncalls = 2;
}

static void run_rows(void) {
    u32 i;

    for (i = 0; i < nlits; i++) {
        char what[64];

        snprintf(what, sizeof(what), "row %u (%s)", i, lits[i].name);
        run_case(&lits[i].c, what, &lits[i], NULL, NULL, NULL);
    }
}

/* ---- the seeded cases ---- */
static void gen_poke(Case *c, Poke *p) {
    u32 t = rng() % 10, ci = rng() % 4, j;

    memset(p, 0, sizeof(*p));
    p->at = (u8)rnd(1, 3);
    p->type = (u8)t;
    p->w = 4;
    switch (t) {
    case 0:
        if (c->npair == 0) { p->at = 0; return; }
        j = rng() % c->npair;
        p->off = 0x1224EDu - g_shift + 2 * j;
        p->w = 1;
        p->val = (rng() % 5 < 3) ? 0xFF : (u32)((rng() & 1) ? rnd(0x20, 0x3F) : rnd(0xE0, 0xFE));
        break;
    case 1:
        if (c->npair == 0) { p->at = 0; return; }
        j = rng() % c->npair;
        p->off = 0x1224ECu - g_shift + 2 * j;
        p->w = 1;
        p->val = (u8)rnd(-7, 7);
        break;
    case 2:
        p->off = curoff[ci];
        p->val = rng();
        break;
    case 3:
        p->off = prevoff[ci];
        p->val = rng();
        break;
    case 4:
        if (c->nent == 0) { p->at = 0; return; }
        p->off = LST_OFF + 12 * (rng() % c->nent);
        p->w = 2;
        p->val = 0xFFFF;
        break;
    case 5:
        if (c->nent == 0) { p->at = 0; return; }
        p->off = LST_OFF + 12 * (rng() % c->nent) + 2;
        p->w = 2;
        p->val = (u32)(u16)rnd(-3, 5);
        break;
    case 6:
        p->off = REC_OFF + 0x1C;
        p->w = 1;
        p->val = (u8)rnd(-3, 5);
        break;
    case 7:
        p->off = PL_OFF + ((rng() & 1) ? 4u : 0u);
        p->w = 2;
        p->val = (u32)(u16)(rnd(-4, 6) * 512 + rnd(0, 511));
        break;
    case 8:
        j = rng() % NA;
        p->off = TGA_OFF(j) + TGA_BASE + 24 * (u32)rnd(-7, 7) + 0x14;
        p->val = (u32)rnd(0, 0x4FF);
        break;
    default:
        ci = rng() % 4;
        j = rng() % 32;
        p->off = poolbase[ci] + j * poolstride[ci] + ((rng() & 1) ? 2u : 4u);
        p->w = 1;
        p->val = (u32)rnd(0, 3);
        break;
    }
}

static u8 pick_code(void) {
    u32 r = rng() % 100;

    if (r < 60)
        return (u8)((0x20u * (1 + rng() % 3)) | (rng() & 0x1F));
    if (r < 75)
        return (u8)(0xE0u | (rng() % 0x1F));
    if (r < 85)
        return (u8)(rng() % 0x20);
    return (u8)(0x80u + rng() % 0x60);
}

static void gen_case(Case *c) {
    u32 i, a, ci, s, k, aim;
    static const s8 rk[] = {-1, 0, 1, 2, 3, -2, 127, -128, 5};

    base_case(c);
    c->nent = (rng() % 8 == 0) ? 0 : (u8)(1 + rng() % 4);
    c->rkey = rk[rng() % 9];
    c->rf08 = (u8)rng();
    c->al_list = (u8)(rng() & 1);
    c->al_tab = (u8)rng();
    for (i = 0; i < c->nent; i++) {
        Ent *e = &c->ent[i];
        u32 r = rng() % 6;

        e->id = (s16)rnd(0, 0x7FFF);
        e->key = (r < 3) ? (s16)c->rkey : (r == 3) ? (s16)(u8)c->rkey : (s16)rnd(-3, 5);
        e->x = (s8)rnd(-4, 3);
        e->z = (s8)rnd(-4, 3);
        e->w = (u8)rnd(0, 5);
        e->h = (u8)rnd(0, 5);
        e->area = (u8)(rng() % NA);
        e->al = (u8)(rng() & 1);
    }
    aim = c->nent ? rng() % c->nent : 0;
    if (c->nent && rng() % 10 < 6) {
        const Ent *e = &c->ent[aim];

        c->px = (s16)((e->x + rnd(-1, e->w ? e->w : 1)) * 512 + rnd(0, 511));
        c->pz = (s16)((e->z + rnd(-1, e->h ? e->h : 1)) * 512 + rnd(0, 511));
    } else {
        c->px = (s16)(rnd(-5, 6) * 512 + rnd(0, 511));
        c->pz = (s16)(rnd(-5, 6) * 512 + rnd(0, 511));
    }
    c->npair = (rng() % 8 == 0) ? 0 : (u8)(1 + rng() % 8);
    for (i = 0; i < c->npair; i++) {
        c->slot[i] = (u8)rnd(-7, 7);
        c->code[i] = pick_code();
    }
    for (ci = 0; ci < 4; ci++) {
        u32 r = rng() % 8;

        c->cur[ci] = rng();
        c->prev[ci] = (r < 4) ? rng() : (r == 4) ? c->cur[ci] : (r == 5) ? ~c->cur[ci] : (rng() & rng());
    }
    for (a = 0; a < NA; a++)
        for (i = 0; i < 15; i++)
            c->fnum[a][i] = (u16)rnd(0, 0x4FF);
    for (ci = 0; ci < 4; ci++)
        for (s = 0; s < 32; s++) {
            c->okind[ci][s] = (u8)(rng() & 3);
            c->osub[ci][s] = (u8)(rng() & 3);
        }
    for (k = 0; k < 4; k++)
        for (i = 0; i < 4; i++)
            for (s = 0; s < 4; s++)
                c->hm[k][i][s] = (u8)(rng() & 7);
    for (i = 0; i < 3; i++)
        if (rng() % 5 < 2)
            gen_poke(c, &c->pk[i]);
}

static void count_case(const Case *c) {
    u32 i;

    cnt.n++;
    if (c->rkey == -1)
        cnt.key_ff++;
    if (c->al_list || c->al_tab)
        cnt.alias++;
    for (i = 0; i < c->npair; i++)
        if ((s8)c->slot[i] < 0)
            cnt.neg_slot++;
    if (c->px < 0 || c->pz < 0)
        cnt.neg_pos++;
    if (c->nent > 1)
        cnt.multi++;
}

/* the model-only controls: each wrong model must be rejected by the rows or the first sweep cases */
static void model_controls(void) {
    int w, saved, nul;
    u32 i;
    Case c;
    u32 seed = rng_state;

    fflush(stderr);
    saved = dup(2);
    nul = open("/dev/null", O_WRONLY);
    if (saved >= 0 && nul >= 0)
        dup2(nul, 2);

    for (w = 1; w <= 18; w++) {
        unsigned before = fx_fail;

        g_wrong = w;
        run_rows();
        rng_state = 0x5EED00u + (u32)w;
        for (i = 0; i < 600 && fx_fail == before; i++) {
            gen_case(&c);
            run_case(&c, "control", NULL, NULL, NULL, NULL);
        }
        g_wrong = 0;
        if (saved >= 0 && nul >= 0) {
            fflush(stderr);
            dup2(saved, 2);
        }
        if (fx_fail == before)
            fprintf(stderr, "%s: the wrong model %d is not rejected by any row or sweep case\n", g_unit, w);
        FT_CHECK(fx_fail > before);
        fx_fail = before;
        if (saved >= 0 && nul >= 0)
            dup2(nul, 2);
    }
    rng_state = seed;
    if (saved >= 0 && nul >= 0) {
        fflush(stderr);
        dup2(saved, 2);
    }
    if (saved >= 0)
        close(saved);
    if (nul >= 0)
        close(nul);
}

/* One unit: st00's Stg_watch_update (g_shift 0) or st13's Stg_watch_update (the same asm, its data 0x9850 lower). */
static void run_unit(const char *unit, UnitFn *fn, u32 shift) {
    static const u32 prev0[4] = {0x001224E0u, 0x001224DCu, 0x001224E4u, 0x001224E8u};
    static Img c_img, m_img, want;
    u32 i;
    unsigned fails0;

    g_unit = unit;
    g_unit_fn = fn;
    g_shift = shift;
    for (i = 0; i < 4; i++)
        prevoff[i] = prev0[i] - shift;
    rng_state = 0x111810u + shift;
    build_rows();
    fx_fail = 0;
    run_rows();
    FT_CHECK(fx_fail == 0);

    /* the collateral-store control on a row with a handler, a flag and the copies */
    run_case(&lits[5].c, "control row", &lits[5], &c_img, &m_img, &want);
    FT_CHECK(fi_control((const u8 *)&want, (const u8 *)&c_img, (const u8 *)&m_img, sizeof(Img)));
    FT_CHECK(fx_fail == 0);

    model_controls();
    memset(&cnt, 0, sizeof(cnt));
    memset(h_calls, 0, sizeof(h_calls));
    memset(poke_hit, 0, sizeof(poke_hit));
    fails0 = fx_fail;
    g_count = 1;
    for (i = 0; i < 50000; i++) {
        Case c;

        gen_case(&c);
        count_case(&c);
        run_case(&c, "seeded", NULL, NULL, NULL, NULL);
    }
    g_count = 0;
    FT_CHECK(fx_fail == fails0);
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr,
                "%s: n %u empty %u A %u Aff %u Bin %u Bx %u Bz %u Bm1 %u Bff %u edgeA %u %u %u %u notifyB %u %u %u %u handler %u %u %u %u skip %u w1 %u multi %u negslot %u negpos %u keyff %u alias %u\n",
                g_unit, cnt.n, cnt.empty, cnt.branch_a, cnt.a_ff, cnt.b_in, cnt.b_out_x, cnt.b_out_z, cnt.b_key_m1, cnt.b_ff, cnt.edge_a[0], cnt.edge_a[1], cnt.edge_a[2], cnt.edge_a[3], cnt.notify_b[0],
                cnt.notify_b[1], cnt.notify_b[2], cnt.notify_b[3], cnt.handler[0], cnt.handler[1], cnt.handler[2], cnt.handler[3], cnt.skip, cnt.w1, cnt.multi, cnt.neg_slot, cnt.neg_pos,
                cnt.key_ff, cnt.alias);
        fprintf(stderr, "%s: handlers %u %u %u %u %u %u %u %u pokes %u %u %u %u %u %u %u %u %u %u\n", g_unit, h_calls[0], h_calls[1], h_calls[2], h_calls[3], h_calls[4], h_calls[5],
                h_calls[6], h_calls[7], poke_hit[0], poke_hit[1], poke_hit[2], poke_hit[3], poke_hit[4], poke_hit[5], poke_hit[6], poke_hit[7], poke_hit[8], poke_hit[9]);
    }
    FT_CHECK(cnt.empty > 150 && cnt.branch_a > 150 && cnt.a_ff > 150 && cnt.b_in > 150 && cnt.b_out_x > 150 && cnt.b_out_z > 150 && cnt.b_key_m1 > 150 && cnt.b_ff > 150);
    for (i = 0; i < 4; i++)
        FT_CHECK(cnt.edge_a[i] > 150 && cnt.notify_b[i] > 150 && cnt.handler[i] > 150);
    FT_CHECK(cnt.skip > 150 && cnt.w1 > 150 && cnt.multi > 150 && cnt.neg_slot > 150 && cnt.neg_pos > 150 && cnt.key_ff > 150 && cnt.alias > 150);
    for (i = 0; i < NH; i++)
        FT_CHECK(h_calls[i] > 150);
    for (i = 0; i < 10; i++)
        FT_CHECK(poke_hit[i] > 150);
}

void functest_st00_Stg_watch_update(void) {
    static Img saved;

    pc_r4_install(&r4_t);
    snap(&saved);
    run_unit("st00 Stg_watch_update", st00__Stg_watch_update, 0);
    put(&saved);
    run_unit("st13 Stg_watch_update", st13__Stg_watch_update, 0x9850u);
    put(&saved);
    run_unit("st1d Stg_watch_update", st1d__Stg_watch_update, 0x7E14u);
    put(&saved);
    run_unit("st09 Stg_watch_update", st09__Stg_watch_update, 0x3B0Cu);
    put(&saved);
    run_unit("st0e Stg_watch_update", st0e__Stg_watch_update, 0x11814u);
    put(&saved);
    run_unit("st14 Stg_watch_update", st14__Stg_watch_update, 0xC28Cu);
    put(&saved);
    run_unit("st1a Stg_watch_update", st1a__Stg_watch_update, 0u - 0x17270u); /* its data lies 0x17270 above st00's: the shift wraps */
    put(&saved);
    pc_r4_install(NULL);
}
