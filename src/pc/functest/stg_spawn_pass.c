/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL stage spawn pass: `Stg_spawn_pass` (was `func_80108B70`) of the st13 overlay (src/ovl/st13/objects_and_actors.c; the C symbol of the PC build is st13__Stg_spawn_pass),
 * `Stg_spawn_pass` of st14 (st14__Stg_spawn_pass), `Stg_spawn_pass_class21` of st09 (st09__Stg_spawn_pass_class21) and `Stg_spawn_pass` of st1d (st1d__Stg_spawn_pass; class byte 0x34 where st13 and st14 have 0x2F) and `Stg_spawn_pass` of st09 (st09__Stg_spawn_pass, the same body as st13's with the tables D_8011E7C4 / D_8011E904), `Stg_spawn_pass` of st0e (st0e__Stg_spawn_pass, tables D_801109D4 / St0e_spawn_pass_offsets) and `Stg_spawn_pass` of st1a (st1a__Stg_spawn_pass, D_80133458 / D_80133598; class 0x2F both). st13, st14, st1d, st09's Stg_spawn_pass, st0e's and st1a's have
 * the same asm under masking of the relocations (one C body); **st09 does not** (the review of m7-sweep72 found it): its objects get the class 0x21, the object index k (0 or 1) as f03 and the whole byte kind[k] as f0C
 * (the turn, a signed byte), and its table is indexed by the byte offset 4 * f03 + 8 * (s8)f0C (0x801198A8..0x801198C4, 0x801198EC..0x80119954), not by 4 * (turn) alone; the pass around that is the same
 * (its running count is in $fp, so its frame is 8 bytes smaller). One test calls all seven with each unit's own data symbols (the stage table and the offset table) and class byte; the `st9` flag of the unit
 * selects st09's stores in the model and in the literal scene. st1d's asm (936 bytes) differs from st13's only in its class byte and a dead first store of the rows word (sp50 = the word at
 * D_80114FD4, the first entry's, where st13 stores 1; a found entry always overwrites it and a miss returns before it is read). The asm of st13 (Stg_spawn_pass.s of the matching build's split), step by step:
 *   - sp50 = 1 and the found flag a2 = 0; if the first byte of the stage table T is 0xFF, jump to the found test; else t0 = lb Game_stage[0], and for each entry (8 bytes: stage byte,
 *     entry byte, a word at +4) until its stage byte is 0xFF: when lb Game_stage[0] == lbu entry[0] and lb Game_stage[1] == lbu entry[1], sp50 = the word at +4 (the list of spawn rows), a2 = 1, stop;
 *   - a2 == 0: return. Else sp40 = lbu D_800C1B8E (the count); the window of the scratchpad: x0 = lbu 0x1F800040, y0 = lbu 0x1F800041, x1 = lbu 0x1F800042, y1 = lbu 0x1F800043; if not (y0 < y1) return;
 *   - y from y0 while y < y1, x from x0 while x < x1 (signed compares, the first test hoisted): cell = lh at (lw 0x1F800048) + 2 * ((y - y0) * lhu 0x1F800044 + (x - x0)) [the word and the
 *     halfword are read again for every tile]; cell <= 0: next tile. Else off = 12 * cell, sp48 = the first word of the node (the word at D_8015C008 + off, an address), and, from the row s5 = sp50
 *     (a do-while: the first row is never tested for the end), while the word at s5 + 0 is not 0 afterwards: a row whose word at +4 equals sp48 makes two objects (s3 = 0, 1):
 *   - s1 = Pool_take_classE0_object(); 0: next. Else s1[0] = 5, s1[2] = the class byte (0x2F; st1d: 0x34), s1[3] = lbu(row + 0xE + s3) >> 4, Table_lookup_entry_stage(s1, s1 + 3) [the byte store is in the delay slot of the call: before it], s1[0xD] = the count (the low
 *     byte of sp40), s1[0xC] = lbu(row + 0xE + s3) & 0xF; an 8-byte copy of the tile record (D_8015C000 + off) to the stack (dead); sh s1[0x38] = D_80117C84-table[4 * (s8 s1[0xC])] + lhu D_8015C000[off] + lhu row[8];
 *     sh s1[0x3C] = lhu D_8015C004[off] + lhu row[0xC] + table[4 * (s8 s1[0xC]) + 2]; sh s1[0x3A] = lhu D_8015C002[off] + lhu row[0xA]; the words 0x1000, 0, 0x1000, 0, 0x1000 at s1 + 0x18..0x28;
 *     RotMatrixY(s8 s1[0xC] << 10, s1 + 0x18); sw s1[0x44] = cell; sw s1[0x2C] = the word D_8015C008[off]; sw s1[0x30] = Stage_hed_find_node(the word at row + 0);
 *   - after the two objects: sp40 += 1 and D_800C1B8E = lbu D_800C1B8E + 1 (a byte store), whatever the number of objects made. Row step 0x10.
 * Nothing else is written but the stack. All four callees go through recording hooks (wraps.h) that log each call with its arguments in one ordered trace: Pool_take_classE0_object (ALLOC, its result) and
 * Table_lookup_entry_stage (F9C4, both pointers) and RotMatrixY (ROTY, the angle and the matrix pointer) run **for real** behind their hooks (Pool_take_classE0_object: the first free record of the pool Pool_classE0_records and its in-use
 * word Pool_classE0_in_use; Table_lookup_entry_stage: the entry lookup in the table at 0x8016C000, whose fixture has one entry for each f03 value 0..15 so that a hit stores the entry's word at record + 0x88; RotMatrixY, the
 * library routine); Stage_hed_find_node is a double (LOOKUP: it logs its key and returns key * 0x101 + 0x7000 + the number of calls so far). The order per object comes from the asm (st13: jal Pool_take_classE0_object,
 * jal Table_lookup_entry_stage, jal RotMatrixY at 0x80108E40, jal Stage_hed_find_node at 0x80108E64): ALLOC(0) alone, or ALLOC(r), F9C4(r, r + 3), ROTY((s8) r[0xC] << 10, r + 0x18), LOOKUP(key) with its result in r[0x30].
 *
 * Expectations. (1) `lits`: literal rows (a hand-made scene each, the expected object fields written as numbers from the description above, and the exact 24-call trace of the two-row scene), and a
 * pool-full scene (in-use word all ones): six ALLOC(0) calls and nothing else, the count byte still bumped, no other byte changed. (2) `model()`: the asm above on a register copy over the same image, calling
 * the same hooks; the C's final 2 MiB image and scratchpad and its whole call trace must equal the model's, and every trace must have the asm's shape above (each unit: 40 or more objects made and 40 or more
 * failed allocations over its cases). (3) Model-only controls (each must differ from the asm model on at least three cases): the x bound inclusive, the nibbles of the kind byte swapped, the count byte not bumped, the local count not bumped, the tile index row-major
 * transposed, the z position from the tile's y, the key compared with the row's head word, one object instead of two, the end test before the first row, a tile index 0 spawning too, the node word of
 * the tile replaced by the tile index, the turn table scaled by 2 bytes, Stage_hed_find_node called before RotMatrixY (the call order
 * only: it must differ, by the trace, on both units); and, for st09 (each must differ on at least three cases): its objects encoded as st13's (the shared form of the first version of the C),
 * the table indexed by the turn alone, f0C the low nibble of the kind byte, the class 0x2F. Hand mutants of the C under test that this test fails are listed in the report of m7-sweep72-r1. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "psyq/libgte.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st13__Stg_spawn_pass(void);
void st14__Stg_spawn_pass(void);
void st09__Stg_spawn_pass_class21(void);
void st1d__Stg_spawn_pass(void);
void st09__Stg_spawn_pass(void);
void st0e__Stg_spawn_pass(void);
void st1a__Stg_spawn_pass(void);
u8 *Pool_take_classE0_object(void);
s32 Stage_hed_find_node(s32 key);
void Table_lookup_entry_stage(u8 *, u8 *);

#define A(off) (PS1_KSEG0_BASE + (off))
#define O_STAGE 0x000C1B60u /* Game_stage (the stage byte, then the entry byte) */
#define O_CNT 0x000C1B8Eu   /* D_800C1B8E */
#define O_USED 0x000989CCu  /* Pool_classE0_in_use, the in-use word of the pool */
#define O_POOL 0x000BF118u  /* Pool_classE0_records: 32 records of 0x50 bytes */
#define O_IDX 0x0015C000u   /* D_8015C000: the 12-byte tile records */
#define O_NODE 0x00170000u  /* the nodes (0x10 bytes each; the first word is the key) */
#define O_ROWS 0x00171000u  /* the spawn row lists (0x100 bytes each) */
#define O_TILES 0x00172000u /* the s16 map of tile indexes */
#define O_ENT 0x0016C000u   /* the entry table of Table_lookup_entry_stage: ENTRY_TABLE_STAGE */
#define HD(n) (PS1_KSEG0_BASE | (n)) /* a row's head word (a key, not read as an address) */
#define NCELL 6
#define NODES 4

typedef struct {
    const char *name;
    u32 map; /* the stage table (D_80117B44 / St14_spawn_maps / St09_class21_spawn_maps / Subcity_spawn_maps) */
    u32 ofs; /* the offset table (D_80117C84 / St14_spawn_turn_offsets / St09_class21_spawn_offsets / Subcity_spawn_turn_offsets) */
    u32 cls; /* the class byte the objects get (+2) */
    int st9; /* st09's encoding: f03 = the object index, f0C = the whole kind byte, the table at 4 * f03 + 8 * (s8)f0C */
} Unit;

static const Unit units[7] = {
    {"st13 Stg_spawn_pass", 0x00117B44u, 0x00117C84u, 0x2F, 0},
    {"st14 Stg_spawn_pass", 0x00115878u, 0x001159B8u, 0x2F, 0},
    {"st09 Stg_spawn_pass_class21", 0x0011E55Cu, 0x0011E5ACu, 0x21, 1},
    {"st1d Stg_spawn_pass", 0x00114FD0u, 0x00114FF0u, 0x34, 0},
    {"st09 Stg_spawn_pass", 0x0011E7C4u, 0x0011E904u, 0x2F, 0},
    {"st0e Stg_spawn_pass", 0x001109D4u, 0x00110B14u, 0x2F, 0},
    {"st1a Stg_spawn_pass", 0x00133458u, 0x00133598u, 0x2F, 0},
};

/* the function of a unit, called by its PC symbol (no pointer, so the coverage census sees each call; none is wrapped in the test build) */
static void sp_call(const Unit *u) {
    switch ((int)(u - units)) {
    case 0: st13__Stg_spawn_pass(); break;
    case 1: st14__Stg_spawn_pass(); break;
    case 2: st09__Stg_spawn_pass_class21(); break;
    case 3: st1d__Stg_spawn_pass(); break;
    case 4: st09__Stg_spawn_pass(); break;
    case 5: st0e__Stg_spawn_pass(); break;
    case 6: st1a__Stg_spawn_pass(); break;
    default: FT_CHECK(0); break;
    }
}

static u32 sp_rd8(u32 off) { return ps1ram[off]; }
static u32 sp_rd16(u32 off) { return (u32)ps1ram[off] | ((u32)ps1ram[off + 1] << 8); }
static u32 sp_rd32(u32 off) { u32 v; memcpy(&v, ps1ram + off, 4); return v; }
static void sp_wr8(u32 off, u32 v) { ps1ram[off] = (u8)v; }
static void sp_wr16(u32 off, u32 v) { ps1ram[off] = (u8)v; ps1ram[off + 1] = (u8)(v >> 8); }
static void sp_wr32(u32 off, u32 v) { memcpy(ps1ram + off, &v, 4); }
static u32 sp_ps(u32 addr) { return addr & 0x1FFFFFu; } /* a PS1 RAM address as an offset */

/* the ordered call trace: every call of the four callees, in order, with its arguments (record pointers as offsets into the image) */
enum { EV_ALLOC = 1, EV_F9C4, EV_ROTY, EV_LOOKUP, EV_OTHER };
typedef struct {
    u32 kind, a, b;
} Ev;
#define MAXTR 1024
static Ev tr[MAXTR], tr_c[MAXTR];
static int tr_n, n_trc;
static void tr_add(u32 kind, u32 a, u32 b) {
    if (tr_n < MAXTR) {
        tr[tr_n].kind = kind;
        tr[tr_n].a = a;
        tr[tr_n].b = b;
    }
    tr_n++;
}
static u32 tr_off(const void *p) { return p == NULL ? 0u : (u32)((const u8 *)p - ps1ram); }

u8 *__real_Pool_take_classE0_object(void);
void __real_Table_lookup_entry_stage(u8 *, u8 *);
MATRIX *__real_RotMatrixY(s32 r, MATRIX *m);

/* Pool_take_classE0_object (the pool allocator) runs for real: the record (or 0) it returns is logged */
static u8 *rec_alloc(void) {
    u8 *p = __real_Pool_take_classE0_object();

    tr_add(EV_ALLOC, tr_off(p), 0);
    return p;
}
/* Table_lookup_entry_stage (the entry lookup) runs for real through the generic hook; any other generic callee is logged as a foreign call (a failure) */
static long long rec_gen(int kind, long long a, long long b, long long c) {
    (void)c;
    if (kind == FTG_F9C4) {
        u8 *pa = (u8 *)(intptr_t)a, *pb = (u8 *)(intptr_t)b;

        tr_add(EV_F9C4, tr_off(pa), tr_off(pb));
        __real_Table_lookup_entry_stage(pa, pb);
    } else {
        tr_add(EV_OTHER, (u32)kind, 0);
    }
    return 0;
}
/* RotMatrixY, the library routine, runs for real */
static MATRIX *rec_roty(s32 r, MATRIX *m) {
    tr_add(EV_ROTY, (u32)r, tr_off(m));
    return __real_RotMatrixY(r, m);
}

/* the double of Stage_hed_find_node */
#define MAXLOG 64
static s32 lk_keys[MAXLOG];
static int lk_n;
static s32 sp_lookup(s32 key) {
    s32 r = (s32)((u32)key * 0x101u + 0x7000u + (u32)lk_n);

    if (lk_n < MAXLOG)
        lk_keys[lk_n] = key;
    lk_n++;
    tr_add(EV_LOOKUP, (u32)key, (u32)r);
    return r;
}

/* the shape of a trace, from the asm: per object either ALLOC(0) alone, or ALLOC(r), F9C4(r, r + 3), RotMatrixY((s8 r[0xC]) << 10, r + 0x18), Stage_hed_find_node(key) whose
 * result is the word at r + 0x30 (r[0xC] and r + 0x30 read from the final image `img`, which nothing writes after); counts the failed and the made objects */
static int tr_shape(const char *name, const char *what, const Ev *t, int n, const u8 *img, unsigned *fails, unsigned *made) {
    int i = 0;

    if (n > MAXTR) {
        fprintf(stderr, "%s (%s): %d calls overflow the trace\n", name, what, n);
        return 0;
    }
    while (i < n) {
        u32 r = t[i].a, w;

        if (t[i].kind != EV_ALLOC)
            goto bad;
        if (r == 0) {
            (*fails)++;
            i++;
            continue;
        }
        if (i + 3 >= n)
            goto bad;
        memcpy(&w, img + r + 0x30, 4);
        if (t[i + 1].kind != EV_F9C4 || t[i + 1].a != r || t[i + 1].b != r + 3 || t[i + 2].kind != EV_ROTY || t[i + 2].a != ((u32)(s32)(s8)img[r + 0xC] << 10) ||
            t[i + 2].b != r + 0x18 || t[i + 3].kind != EV_LOOKUP || t[i + 3].b != w)
            goto bad;
        (*made)++;
        i += 4;
    }
    return 1;
bad:
    fprintf(stderr, "%s (%s): call %d of the trace (kind %u, %08X %08X) breaks the asm's order\n", name, what, i, i < n ? t[i].kind : 0u, i < n ? t[i].a : 0u, i < n ? t[i].b : 0u);
    return 0;
}

static u8 *snap, *img_c, *img_m;
static u8 snap_scr[PS1_SCRATCH_SIZE], scr_c[PS1_SCRATCH_SIZE], scr_m[PS1_SCRATCH_SIZE];
static s32 keys_c[MAXLOG];
static int n_c;

/* the asm on a register copy over the image; flaw 0 is the asm, 1.. the model-only controls */
static void sp_model(const Unit *u, unsigned flaw) {
    s32 sp_cnt, sp_y0, sp_y, sp_y1, sp_x0, sp_x1, sp_key;
    u32 sp50 = 1, found = 0, a0, a1, v0, v1, t0, s2, s4, s5, s7;
    s32 x, s6, k, nobj, continue_rows;

    v1 = sp_rd8(u->map);
    if (v1 != 0xFFu) {
        t0 = (u32)(s32)(s8)sp_rd8(O_STAGE);
        a0 = u->map;
        a1 = 0;
        v0 = sp_rd8(a0);
        for (;;) {
            if ((s32)t0 == (s32)v0) {
                v1 = (u32)(s32)(s8)sp_rd8(O_STAGE + 1);
                v0 = sp_rd8(u->map + 1 + a1);
                if ((s32)v1 == (s32)v0) {
                    a1 = sp_rd32(u->map + 4 + a1);
                    found = 1;
                    sp50 = a1;
                    break;
                }
            }
            a0 += 8;
            v0 = sp_rd8(a0);
            a1 += 8;
            if (v0 == 0xFFu)
                break;
        }
    }
    if (found == 0)
        return;
    sp_cnt = (s32)sp_rd8(O_CNT);
    sp_y0 = g_scratch[0x41];
    sp_y1 = g_scratch[0x43];
    sp_y = sp_y0;
    sp_x0 = g_scratch[0x40];
    sp_x1 = g_scratch[0x42];
    if (!(sp_y0 < sp_y1))
        return;
    do {
        x = sp_x0;
        if (x < sp_x1 + (flaw == 1 ? 1 : 0)) {
            do {
                u32 width = (u32)g_scratch[0x44] | ((u32)g_scratch[0x45] << 8), base;
                u32 idx;

                memcpy(&base, g_scratch + 0x48, 4);
                idx = (flaw == 5) ? (u32)((x - sp_x0) * (s32)width + (sp_y - sp_y0)) : (u32)((sp_y - sp_y0) * (s32)width + (x - sp_x0));
                s6 = (s16)sp_rd16(sp_ps(base + 2u * idx));
                if (s6 > 0 || (flaw == 10 && s6 == 0)) {
                    s4 = (u32)s6 * 12u;
                    s5 = sp50;
                    sp_key = (s32)sp_rd32(sp_ps(sp_rd32(sp_ps(A(O_IDX + 8u) + s4))));
                    if (flaw == 11)
                        sp_key = (s32)(u32)s6;
                    if (flaw == 9 && sp_rd32(sp_ps(s5)) == 0)
                        continue_rows = 0;
                    else
                        continue_rows = 1;
                    while (continue_rows) {
                        if ((flaw == 7 ? sp_rd32(sp_ps(s5)) : sp_rd32(sp_ps(s5 + 4))) == (u32)sp_key) {
                            s2 = s5;
                            nobj = (flaw == 8) ? 1 : 2;
                            for (k = 0; k < nobj; k++) {
                                u32 s1p = (u32)(uintptr_t)Pool_take_classE0_object();
                                u32 s1, s0, kind, a2, v1b, v0b, turn, f03v, f0cv, toff;
                                int nine = u->st9 && flaw != 13;

                                if (s1p == 0)
                                    continue;
                                s1 = (u32)(s1p - (u32)(uintptr_t)ps1ram); /* the offset of the record */
                                s0 = s2 + (u32)k;
                                kind = sp_rd8(sp_ps(s0 + 0xE));
                                sp_wr8(s1 + 0, 5);
                                sp_wr8(s1 + 2, flaw == 16 ? 0x2Fu : u->cls);
                                if (nine) {
                                    f03v = (u32)k;
                                    f0cv = (flaw == 15) ? (kind & 0xF) : kind;
                                } else {
                                    f03v = (flaw == 2) ? (kind & 0xF) : (kind >> 4);
                                    f0cv = (flaw == 2) ? (kind >> 4) : (kind & 0xF);
                                }
                                sp_wr8(s1 + 3, f03v);
                                Table_lookup_entry_stage(ps1ram + s1, ps1ram + s1 + 3);
                                sp_wr8(s1 + 0xD, (u32)sp_cnt);
                                sp_wr8(s1 + 0xC, f0cv);
                                turn = (u32)(s32)(s8)sp_rd8(s1 + 0xC);
                                /* the byte offset into the table: st09 4 * f03 + 8 * turn (f03 read back), the others 4 * turn */
                                toff = nine ? ((flaw == 14) ? 4u * turn : 4u * sp_rd8(s1 + 3) + 8u * turn) : (flaw == 12 ? 2u * turn : 4u * turn);
                                s7 = s4 + A(O_IDX);
                                a2 = sp_rd16(sp_ps(s7)) + sp_rd16(sp_ps(s2 + 8));
                                v0b = sp_rd16(u->ofs + toff);
                                sp_wr16(s1 + 0x38, v0b + a2);
                                v1b = sp_rd16(sp_ps(A(O_IDX + 4u) + s4)) + sp_rd16(sp_ps(s2 + 0xC));
                                if (flaw == 6)
                                    v1b = sp_rd16(sp_ps(A(O_IDX + 2u) + s4)) + sp_rd16(sp_ps(s2 + 0xC));
                                v0b = sp_rd16(u->ofs + 2u + toff);
                                sp_wr16(s1 + 0x3C, v0b + v1b);
                                v1b = sp_rd16(sp_ps(A(O_IDX + 2u) + s4)) + sp_rd16(sp_ps(s2 + 0xA));
                                sp_wr32(s1 + 0x18, 0x1000);
                                sp_wr32(s1 + 0x1C, 0);
                                sp_wr32(s1 + 0x20, 0x1000);
                                sp_wr32(s1 + 0x24, 0);
                                sp_wr32(s1 + 0x28, 0x1000);
                                sp_wr16(s1 + 0x3A, v1b);
                                if (flaw == 17) /* the lookup before RotMatrixY: the same image, only the trace differs */
                                    sp_wr32(s1 + 0x30, (u32)Stage_hed_find_node(sp_rd32(sp_ps(s2))));
                                RotMatrixY((s32)(turn << 10), (MATRIX *)(ps1ram + s1 + 0x18));
                                sp_wr32(s1 + 0x44, (u32)s6);
                                sp_wr32(s1 + 0x2C, sp_rd32(sp_ps(A(O_IDX + 8u) + s4)));
                                if (flaw != 17)
                                    sp_wr32(s1 + 0x30, (u32)Stage_hed_find_node(sp_rd32(sp_ps(s2))));
                            }
                            if (flaw != 4)
                                sp_cnt += 1;
                            if (flaw != 3)
                                sp_wr8(O_CNT, sp_rd8(O_CNT) + 1);
                        }
                        s5 += 0x10;
                        continue_rows = sp_rd32(sp_ps(s5)) != 0;
                    }
                }
                x++;
            } while (x < sp_x1 + (flaw == 1 ? 1 : 0));
        }
        sp_y++;
    } while (sp_y < sp_y1);
}

#define NFLAW 17 /* 1..12 on the st13 unit, 13..16 on st09, 17 (call order only) on both */

/* the pattern image the cases start from */
static u8 pat_ram[PS1_RAM_SIZE];

typedef struct {
    u32 s;
} Rng;
static u32 rn(Rng *r) {
    r->s = r->s * 1664525u + 1013904223u;
    return r->s >> 8;
}

static const u32 KEYS[NODES] = {0x12340001u, 0x23450002u, 0x34560003u, 0x45670004u};

/* the pool and the tables every case shares: byte 1 of each record is 0x10 (the class Table_lookup_entry looks up), the entry table has an entry for each f03 value */
static void sp_common(const Unit *u) {
    u32 k;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < PS1_SCRATCH_SIZE; k++)
        g_scratch[k] = (u8)(k * 29u + 3u);
    for (k = 0; k < 32; k++)
        sp_wr8(O_POOL + 0x50u * k + 1, 0x10);
    /* two sets of entries: the unit's own class first (index k for f03 = k, word 0x80100010 + 0x100 * k), then the other of 0x2F / 0x21 (word + 0x1000), so that a store of the wrong class still
     * finds an entry (else the lookup faults) and shows in the record's +0x88 */
    sp_wr32(O_ENT, 32);
    for (k = 0; k < 32; k++) {
        u32 set = k / 16, f = k % 16;

        sp_wr8(O_ENT + 4u + 16u * k, 0x10);
        sp_wr8(O_ENT + 5u + 16u * k, set == 0 ? u->cls : (u->cls == 0x2F ? 0x21u : 0x2Fu));
        sp_wr8(O_ENT + 6u + 16u * k, f);
        sp_wr8(O_ENT + 7u + 16u * k, 0);
        sp_wr32(O_ENT + 8u + 16u * k, A(0x00100010u + 0x100u * f + 0x1000u * set));
        sp_wr32(O_ENT + 12u + 16u * k, A(0x00110000u));
        sp_wr32(O_ENT + 16u + 16u * k, 0);
    }
}

/* a random case */
static void sp_gen(const Unit *u, unsigned seed) {
    Rng r = {seed * 2654435761u + 12345u};
    u32 k, i, ne, hit, nrows, base_off;
    static const u32 used_pick[5] = {0u, 0xFFFFFFFFu, 0xFFFFFFFEu, 0xFFFFFFFCu, 0x7FFFFFFFu};
    unsigned w, x0, y0, x1, y1;

    sp_common(u);
    if (u->st9) /* st09 reads the table at 4 * f03 + 8 * (s8)f0C from the table's start: -1024..+1020, filled before the stage table is written */
        for (k = 0; k < 0x400; k++)
            sp_wr16(u->ofs - 0x400u + 2u * k, rn(&r));
    sp_wr8(O_STAGE, rn(&r) % 0x15u);
    sp_wr8(O_STAGE + 1, rn(&r) % 6u);
    ne = rn(&r) % 4u;
    hit = (rn(&r) % 4u) ? rn(&r) % (ne ? ne : 1) : 99u; /* the entry made to match, else none by design */
    for (i = 0; i < ne; i++) {
        u32 st = rn(&r) % 0x15u, en = rn(&r) % 6u;

        if (i == hit) {
            st = sp_rd8(O_STAGE);
            en = sp_rd8(O_STAGE + 1);
        } else if ((rn(&r) & 3u) == 0) {
            st = sp_rd8(O_STAGE); /* the stage alone matches */
        }
        sp_wr8(u->map + 8u * i, st);
        sp_wr8(u->map + 8u * i + 1, en);
        sp_wr32(u->map + 8u * i + 4, A(O_ROWS + 0x100u * i));
    }
    sp_wr8(u->map + 8u * ne, 0xFF);
    sp_wr8(u->map + 8u * ne + 1, rn(&r));
    sp_wr32(u->map + 8u * ne + 4, A(O_ROWS + 0x100u * ne));
    for (i = 0; i <= ne; i++) { /* the row list of each entry (also the terminator's: a wrong stop shows) */
        nrows = 1 + rn(&r) % 4u;
        for (k = 0; k < nrows; k++) {
            u32 at = O_ROWS + 0x100u * i + 0x10u * k;
            u32 key = (rn(&r) % 6u) ? KEYS[rn(&r) % NODES] : rn(&r);

            sp_wr32(at, (rn(&r) % 9u == 0 && k == 0) ? 0u : (PS1_KSEG0_BASE | (rn(&r) & 0x1FFFFFu) | 1u));
            sp_wr32(at + 4, key);
            sp_wr16(at + 8, rn(&r));
            sp_wr16(at + 0xA, rn(&r));
            sp_wr16(at + 0xC, rn(&r));
            sp_wr8(at + 0xE, rn(&r));
            sp_wr8(at + 0xF, rn(&r));
            if (k > 0)
                sp_wr32(at, PS1_KSEG0_BASE | (rn(&r) & 0x1FFFFFu) | 1u);
        }
        sp_wr32(O_ROWS + 0x100u * i + 0x10u * nrows, 0);
    }
    for (k = 0; k < NODES; k++)
        sp_wr32(O_NODE + 0x10u * k, KEYS[k]);
    for (k = 0; k <= NCELL; k++) {
        sp_wr16(O_IDX + 12u * k, rn(&r));
        sp_wr16(O_IDX + 12u * k + 2, rn(&r));
        sp_wr16(O_IDX + 12u * k + 4, rn(&r));
        sp_wr16(O_IDX + 12u * k + 6, rn(&r));
        sp_wr32(O_IDX + 12u * k + 8, A(O_NODE + 0x10u * (rn(&r) % NODES)));
    }
    if (!u->st9)
        for (k = 0; k < 32; k++)
            sp_wr16(u->ofs + 2u * k, rn(&r));
    x0 = rn(&r) % 4u;
    y0 = rn(&r) % 4u;
    x1 = (rn(&r) % 8u) ? x0 + rn(&r) % 4u : rn(&r) % 4u;
    y1 = (rn(&r) % 8u) ? y0 + rn(&r) % 4u : rn(&r) % 4u;
    w = 1 + rn(&r) % 6u;
    base_off = 2u * (rn(&r) % 8u);
    g_scratch[0x40] = x0;
    g_scratch[0x41] = y0;
    g_scratch[0x42] = x1;
    g_scratch[0x43] = y1;
    g_scratch[0x44] = w;
    g_scratch[0x45] = 0;
    {
        u32 mp = A(O_TILES + base_off);

        memcpy(g_scratch + 0x48, &mp, 4);
    }
    for (k = 0; k < 80; k++) {
        s32 c = (rn(&r) % 4u) ? (s32)(1 + rn(&r) % NCELL) : (s32)(rn(&r) % 3u) - 2;

        sp_wr16(O_TILES + base_off + 2u * k, (u32)c);
    }
    k = rn(&r) % 7u;
    sp_wr32(O_USED, k < 5 ? used_pick[k] : (k == 5 ? (rn(&r) << 8) | rn(&r) : 0u));
    sp_wr8(O_CNT, (rn(&r) % 5u == 0) ? 0xFEu + (rn(&r) & 1u) : rn(&r));
}

static unsigned cnt_fail, cnt_made; /* the objects of a unit's cases whose allocation failed / that were made */

static int sp_same_run(const Unit *u, const char *what, unsigned seen[NFLAW + 1], int census) {
    unsigned f_lo = u->st9 ? 13 : 1, f_hi = u->st9 ? 16 : 12;
    s32 keys_m[MAXLOG];
    static Ev tr_m[MAXTR];
    int n_m, n_trm, ok = 1;
    unsigned f;

    memcpy(snap, ps1ram, PS1_RAM_SIZE);
    memcpy(snap_scr, g_scratch, PS1_SCRATCH_SIZE);
    lk_n = 0;
    tr_n = 0;
    sp_call(u);
    memcpy(img_c, ps1ram, PS1_RAM_SIZE);
    memcpy(scr_c, g_scratch, PS1_SCRATCH_SIZE);
    n_c = lk_n;
    memcpy(keys_c, lk_keys, sizeof keys_c);
    n_trc = tr_n;
    memcpy(tr_c, tr, sizeof tr_c);
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    memcpy(g_scratch, snap_scr, PS1_SCRATCH_SIZE);
    lk_n = 0;
    tr_n = 0;
    sp_model(u, 0);
    memcpy(img_m, ps1ram, PS1_RAM_SIZE);
    memcpy(scr_m, g_scratch, PS1_SCRATCH_SIZE);
    n_m = lk_n;
    memcpy(keys_m, lk_keys, sizeof keys_m);
    n_trm = tr_n;
    memcpy(tr_m, tr, sizeof tr_m);
    if (memcmp(img_c, img_m, PS1_RAM_SIZE) != 0 || memcmp(scr_c, scr_m, PS1_SCRATCH_SIZE) != 0 || n_c != n_m || memcmp(keys_c, keys_m, sizeof keys_m) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (img_c[k] != img_m[k])
                break;
        fprintf(stderr, "%s (%s): the C and the asm model differ (first image byte 0x%X, %d vs %d calls of the lookup)\n", u->name, what, (unsigned)k, n_c, n_m);
        ok = 0;
    }
    /* the ordered call trace: the C's must equal the asm model's call for call, and have the asm's shape */
    if (n_trc != n_trm || n_trc > MAXTR || memcmp(tr_c, tr_m, sizeof(Ev) * (size_t)(n_trc < MAXTR ? n_trc : MAXTR)) != 0) {
        int k;

        for (k = 0; k < n_trc && k < n_trm && k < MAXTR; k++)
            if (memcmp(&tr_c[k], &tr_m[k], sizeof(Ev)) != 0)
                break;
        fprintf(stderr, "%s (%s): the call traces of the C and the asm model differ (call %d; %d vs %d calls)\n", u->name, what, k, n_trc, n_trm);
        ok = 0;
    }
    if (!tr_shape(u->name, what, tr_c, n_trc, img_c, &cnt_fail, &cnt_made))
        ok = 0;
    if (census) {
        for (f = f_lo; f <= f_hi + 1; f++) {
            unsigned ff = f > f_hi ? 17 : f;

            memcpy(ps1ram, snap, PS1_RAM_SIZE);
            memcpy(g_scratch, snap_scr, PS1_SCRATCH_SIZE);
            lk_n = 0;
            tr_n = 0;
            sp_model(u, ff);
            if (memcmp(ps1ram, img_m, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, scr_m, PS1_SCRATCH_SIZE) != 0 || lk_n != n_m || memcmp(lk_keys, keys_m, sizeof keys_m) != 0 ||
                tr_n != n_trm || memcmp(tr, tr_m, sizeof(Ev) * (size_t)(tr_n < MAXTR ? tr_n : MAXTR)) != 0)
                seen[ff]++;
        }
    }
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    memcpy(g_scratch, snap_scr, PS1_SCRATCH_SIZE);
    return ok;
}

/* the literal scene: see the header; every number below is worked out by hand from the description there */
static u32 lit_pos_x(unsigned turn, u32 tile, u32 dx) { return (0x100u + 0x10u * turn + tile + dx) & 0xFFFFu; }
static u32 lit_pos_z(unsigned turn, u32 tile, u32 dz) { return (0x200u + 0x10u * turn + tile + dz) & 0xFFFFu; }
/* st09: the halfword at byte b of its table (b may be negative) is 0x1000 + b, and an object reads b = 4 * f03 + 8 * (s8)f0C (x) and b + 2 (z) */
static int lit9_b(unsigned f03, unsigned kind) { return 4 * (int)f03 + 8 * (int)(s8)kind; }
static u32 lit9_x(unsigned f03, unsigned kind, u32 tile, u32 dx) { return (u32)(0x1000 + lit9_b(f03, kind) + (int)tile + (int)dx) & 0xFFFFu; }
static u32 lit9_z(unsigned f03, unsigned kind, u32 tile, u32 dz) { return (u32)(0x1002 + lit9_b(f03, kind) + (int)tile + (int)dz) & 0xFFFFu; }

typedef struct {
    unsigned f03, turn;
    u32 tile_x, tile_y, tile_z, dx, dy, dz, cell, node, head;
} LitObj;

static int sp_lits(const Unit *u) {
    static const LitObj obj[6] = {
        {3, 2, 0x100, 0x200, 0x300, 0x10, 0x20, 0x30, 2, O_NODE + 0x10, HD(0xAAAAu)},
        {4, 15, 0x100, 0x200, 0x300, 0x10, 0x20, 0x30, 2, O_NODE + 0x10, HD(0xAAAAu)},
        {0, 0, 0x100, 0x200, 0x300, 0xFFF0, 0, 0, 2, O_NODE + 0x10, HD(0xCCCCu)},
        {1, 0, 0x100, 0x200, 0x300, 0xFFF0, 0, 0, 2, O_NODE + 0x10, HD(0xCCCCu)},
        {0, 1, 0x1000, 0x2000, 0x3000, 1, 2, 3, 3, O_NODE + 0x20, HD(0xBBBBu)},
        {10, 5, 0x1000, 0x2000, 0x3000, 1, 2, 3, 3, O_NODE + 0x20, HD(0xBBBBu)},
    };
    /* st09 (the same order: row A's two objects, row C's, row B's): f03 is k, `turn` is the whole kind byte of the row (signed: 0xF3 is -13, 0xFE is -2, 0x7F is 127) */
    static const LitObj obj9[6] = {
        {0, 0x03, 0x100, 0x200, 0x300, 0x10, 0x20, 0x30, 2, O_NODE + 0x10, HD(0xAAAAu)},
        {1, 0xF3, 0x100, 0x200, 0x300, 0x10, 0x20, 0x30, 2, O_NODE + 0x10, HD(0xAAAAu)},
        {0, 0x00, 0x100, 0x200, 0x300, 0xFFF0, 0, 0, 2, O_NODE + 0x10, HD(0xCCCCu)},
        {1, 0xFE, 0x100, 0x200, 0x300, 0xFFF0, 0, 0, 2, O_NODE + 0x10, HD(0xCCCCu)},
        {0, 0x05, 0x1000, 0x2000, 0x3000, 1, 2, 3, 3, O_NODE + 0x20, HD(0xBBBBu)},
        {1, 0x7F, 0x1000, 0x2000, 0x3000, 1, 2, 3, 3, O_NODE + 0x20, HD(0xBBBBu)},
    };
    const LitObj *lo = u->st9 ? obj9 : obj;
    static const u32 want_f0D[6] = {5, 5, 6, 6, 7, 7};
    int ok = 1;
    unsigned i, k;
    u32 at, keyn = 0, kind_lo;

    sp_common(u);
    if (u->st9) /* the table around its start, 0x1000 + the byte offset (the stage table is written over its own bytes below: no kind byte reaches it) */
        for (k = 0; k < 0x400; k++)
            sp_wr16(u->ofs - 0x400u + 2u * k, (u32)(0x1000 - 0x400 + 2 * (int)k));
    sp_wr8(O_STAGE, 3);
    sp_wr8(O_STAGE + 1, 1);
    /* three table entries and the terminator: a stage that differs, an entry point that differs, the right one */
    sp_wr8(u->map + 0, 2); sp_wr8(u->map + 1, 1); sp_wr32(u->map + 4, A(O_ROWS));
    sp_wr8(u->map + 8, 3); sp_wr8(u->map + 9, 0); sp_wr32(u->map + 12, A(O_ROWS));
    sp_wr8(u->map + 16, 3); sp_wr8(u->map + 17, 1); sp_wr32(u->map + 20, A(O_ROWS + 0x100));
    sp_wr8(u->map + 24, 0xFF);
    /* the decoy list: a row that would spawn on the tile 2's key, if it were read */
    sp_wr32(O_ROWS, HD(0x0099u)); sp_wr32(O_ROWS + 4, KEYS[1]); sp_wr16(O_ROWS + 8, 0); sp_wr16(O_ROWS + 10, 0); sp_wr16(O_ROWS + 12, 0); sp_wr8(O_ROWS + 14, 0x77); sp_wr8(O_ROWS + 15, 0x77);
    sp_wr32(O_ROWS + 0x10, 0);
    for (k = 0; k < NODES; k++)
        sp_wr32(O_NODE + 0x10u * k, KEYS[k]);
    at = O_ROWS + 0x100;
    sp_wr32(at, HD(0xAAAAu)); sp_wr32(at + 4, KEYS[1]); sp_wr16(at + 8, 0x10); sp_wr16(at + 10, 0x20); sp_wr16(at + 12, 0x30); sp_wr8(at + 14, u->st9 ? 0x03 : 0x32); sp_wr8(at + 15, u->st9 ? 0xF3 : 0x4F);
    at += 0x10;
    sp_wr32(at, HD(0xBBBBu)); sp_wr32(at + 4, KEYS[2]); sp_wr16(at + 8, 1); sp_wr16(at + 10, 2); sp_wr16(at + 12, 3); sp_wr8(at + 14, u->st9 ? 0x05 : 0x01); sp_wr8(at + 15, u->st9 ? 0x7F : 0xA5);
    at += 0x10;
    sp_wr32(at, HD(0xCCCCu)); sp_wr32(at + 4, KEYS[1]); sp_wr16(at + 8, 0xFFF0); sp_wr16(at + 10, 0); sp_wr16(at + 12, 0); sp_wr8(at + 14, u->st9 ? 0x00 : 0x00); sp_wr8(at + 15, u->st9 ? 0xFE : 0x10);
    sp_wr32(at + 0x10, 0);
    /* the tile records 2 and 3 */
    sp_wr16(O_IDX + 24, 0x100); sp_wr16(O_IDX + 26, 0x200); sp_wr16(O_IDX + 28, 0x300); sp_wr32(O_IDX + 32, A(O_NODE + 0x10));
    sp_wr16(O_IDX + 36, 0x1000); sp_wr16(O_IDX + 38, 0x2000); sp_wr16(O_IDX + 40, 0x3000); sp_wr32(O_IDX + 44, A(O_NODE + 0x20));
    /* the turn table: x = 0x100 + 0x10 n, z = 0x200 + 0x10 n */
    if (!u->st9)
        for (k = 0; k < 16; k++) {
            sp_wr16(u->ofs + 4u * k, 0x100u + 0x10u * k);
            sp_wr16(u->ofs + 4u * k + 2, 0x200u + 0x10u * k);
        }
    /* the window (2,1)-(4,3), width 5: indexes 0 -> tile 2, 1 -> 0, 5 -> -1, 6 -> 3 */
    g_scratch[0x40] = 2; g_scratch[0x41] = 1; g_scratch[0x42] = 4; g_scratch[0x43] = 3; g_scratch[0x44] = 5; g_scratch[0x45] = 0;
    {
        u32 mp = A(O_TILES);

        memcpy(g_scratch + 0x48, &mp, 4);
    }
    for (k = 0; k < 8; k++)
        sp_wr16(O_TILES + 2u * k, 0);
    sp_wr16(O_TILES + 0, 2);
    sp_wr16(O_TILES + 2, 0);
    sp_wr16(O_TILES + 10, 0xFFFF);
    sp_wr16(O_TILES + 12, 3);
    sp_wr32(O_USED, 0);
    sp_wr8(O_CNT, 5);
    memcpy(snap, ps1ram, PS1_RAM_SIZE);
    memcpy(snap_scr, g_scratch, PS1_SCRATCH_SIZE);
    lk_n = 0;
    tr_n = 0;
    sp_call(u);
    /* the whole call trace, by hand from the asm: per object Pool_take_classE0_object, Table_lookup_entry_stage(rec, rec + 3), RotMatrixY(turn << 10, rec + 0x18), Stage_hed_find_node(the row's head) */
    if (tr_n != 24) {
        fprintf(stderr, "%s: literal: %d calls of the four callees (want 24)\n", u->name, tr_n);
        ok = 0;
    } else {
        for (i = 0; i < 24; i++) {
            u32 rec = O_POOL + 0x50u * (i / 4), head = lo[i / 4].head, turn = (u32)(u->st9 ? (s32)(s8)lo[i / 4].turn : (s32)lo[i / 4].turn) << 10;
            static const u32 kinds[4] = {EV_ALLOC, EV_F9C4, EV_ROTY, EV_LOOKUP};
            u32 wa = (i % 4 == 0) ? rec : (i % 4 == 1) ? rec : (i % 4 == 2) ? turn : head;
            u32 wb = (i % 4 == 0) ? 0 : (i % 4 == 1) ? rec + 3 : (i % 4 == 2) ? rec + 0x18 : (u32)(head * 0x101u + 0x7000u + i / 4);

            if (tr[i].kind != kinds[i % 4] || tr[i].a != wa || tr[i].b != wb) {
                fprintf(stderr, "%s: literal: call %u is kind %u (%08X, %08X), want kind %u (%08X, %08X)\n", u->name, i, tr[i].kind, tr[i].a, tr[i].b, kinds[i % 4], wa, wb);
                ok = 0;
                break;
            }
        }
    }
    for (i = 0; i < 6; i++) {
        u32 rec = O_POOL + 0x50u * i;
        u32 head = lo[i].head;
        u32 px, pz;

        (void)keyn;
        kind_lo = 0;
        (void)kind_lo;
        if (!(sp_rd8(rec) == 5 && sp_rd8(rec + 1) == 0x10 && sp_rd8(rec + 2) == u->cls && sp_rd8(rec + 3) == lo[i].f03 && sp_rd8(rec + 6) == 3 && sp_rd8(rec + 0xC) == lo[i].turn &&
              sp_rd8(rec + 0xD) == want_f0D[i])) {
            fprintf(stderr, "%s: literal object %u: header bytes %02X %02X %02X %02X +6 %02X +C %02X +D %02X\n", u->name, i, sp_rd8(rec), sp_rd8(rec + 1), sp_rd8(rec + 2), sp_rd8(rec + 3), sp_rd8(rec + 6),
                    sp_rd8(rec + 0xC), sp_rd8(rec + 0xD));
            ok = 0;
        }
        px = u->st9 ? lit9_x(lo[i].f03, lo[i].turn, lo[i].tile_x, lo[i].dx) : lit_pos_x(lo[i].turn, lo[i].tile_x, lo[i].dx);
        pz = u->st9 ? lit9_z(lo[i].f03, lo[i].turn, lo[i].tile_z, lo[i].dz) : lit_pos_z(lo[i].turn, lo[i].tile_z, lo[i].dz);
        if (sp_rd16(rec + 0x38) != px || sp_rd16(rec + 0x3A) != ((lo[i].tile_y + lo[i].dy) & 0xFFFFu) || sp_rd16(rec + 0x3C) != pz) {
            fprintf(stderr, "%s: literal object %u: position %04X %04X %04X, want %04X %04X %04X\n", u->name, i, sp_rd16(rec + 0x38), sp_rd16(rec + 0x3A), sp_rd16(rec + 0x3C), px,
                    (lo[i].tile_y + lo[i].dy) & 0xFFFFu, pz);
            ok = 0;
        }
        if (sp_rd32(rec + 0x44) != lo[i].cell || sp_rd32(rec + 0x2C) != A(lo[i].node) || sp_rd32(rec + 0x30) != (u32)(head * 0x101u + 0x7000u + i)) {
            fprintf(stderr, "%s: literal object %u: cell %u node %08X lookup %08X\n", u->name, i, sp_rd32(rec + 0x44), sp_rd32(rec + 0x2C), sp_rd32(rec + 0x30));
            ok = 0;
        }
        {
            MATRIX ref;
            s16 *rw = (s16 *)&ref;

            /* the matrix: the identity (the five words the asm stores) turned about Y by the turn * 0x400, here by the library routine itself on a private copy (the sine table is whatever the image
             * holds: the synthetic one, so no fixed numbers) */
            memset(&ref, 0, sizeof ref);
            rw[0] = 0x1000;
            rw[4] = 0x1000;
            rw[8] = 0x1000;
            __real_RotMatrixY((s32)((u32)(u->st9 ? (s32)(s8)lo[i].turn : (s32)lo[i].turn) << 10), &ref); /* the unhooked routine: no trace entry */
            if (memcmp(&ref, ps1ram + rec + 0x18, 18) != 0) {
                fprintf(stderr, "%s: literal object %u: the matrix is not the identity turned by %d * 0x400\n", u->name, i, u->st9 ? (int)(s8)lo[i].turn : (int)lo[i].turn);
                ok = 0;
            }
        }
    }
    /* the entry hit of the last object: its word at +0x88 (the entry for its f03: 0x80100010 + 0x100 * f03) */
    if (sp_rd32(O_POOL + 0x50 * 5 + 0x88) != A(0x00100010u + 0x100u * lo[5].f03)) {
        fprintf(stderr, "%s: literal: the entry word at +0x88 of the last object is %08X\n", u->name, sp_rd32(O_POOL + 0x50 * 5 + 0x88));
        ok = 0;
    }
    if (sp_rd8(O_CNT) != 8 || sp_rd32(O_USED) != 0xFC000000u || lk_n != 6) {
        fprintf(stderr, "%s: literal: counter %u (want 8), in-use word %08X (want FC000000), %d lookups (want 6)\n", u->name, sp_rd8(O_CNT), sp_rd32(O_USED), lk_n);
        ok = 0;
    }
    /* nothing else of the image changed: outside the pool (6 records and the word past them), the in-use word and the counter */
    for (k = 0; k < PS1_RAM_SIZE; k++) {
        if ((k >= O_POOL && k < O_POOL + 6 * 0x50 + 0x90) || (k >= O_USED && k < O_USED + 4) || k == O_CNT)
            continue;
        if (ps1ram[k] != snap[k]) {
            fprintf(stderr, "%s: literal: a store outside the pool at 0x%X\n", u->name, k);
            ok = 0;
            break;
        }
    }
    /* the allocation-failure path: the same scene with every pool record in use; each of the six objects is one Pool_take_classE0_object call that returns 0 and nothing else, the
     * counter still bumps by 3 (once per matching row) and no other byte changes */
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    memcpy(g_scratch, snap_scr, PS1_SCRATCH_SIZE);
    sp_wr32(O_USED, 0xFFFFFFFFu);
    memcpy(img_m, ps1ram, PS1_RAM_SIZE);
    lk_n = 0;
    tr_n = 0;
    sp_call(u);
    if (tr_n != 6) {
        fprintf(stderr, "%s: literal, pool full: %d calls of the four callees (want 6 failed allocations)\n", u->name, tr_n);
        ok = 0;
    } else {
        for (i = 0; i < 6; i++)
            if (tr[i].kind != EV_ALLOC || tr[i].a != 0 || tr[i].b != 0) {
                fprintf(stderr, "%s: literal, pool full: call %u is kind %u (%08X), want a failed allocation\n", u->name, i, tr[i].kind, tr[i].a);
                ok = 0;
                break;
            }
    }
    if (sp_rd8(O_CNT) != 8 || sp_rd32(O_USED) != 0xFFFFFFFFu || lk_n != 0) {
        fprintf(stderr, "%s: literal, pool full: counter %u (want 8), in-use word %08X, %d lookups (want 0)\n", u->name, sp_rd8(O_CNT), sp_rd32(O_USED), lk_n);
        ok = 0;
    }
    for (k = 0; k < PS1_RAM_SIZE; k++)
        if (k != O_CNT && ps1ram[k] != img_m[k]) {
            fprintf(stderr, "%s: literal, pool full: a store at 0x%X\n", u->name, k);
            ok = 0;
            break;
        }
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    memcpy(g_scratch, snap_scr, PS1_SCRATCH_SIZE);
    return ok;
}

#define NCASE 240

void functest_stg_spawn_pass(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;
    int u;

    FT_CHECK(old_ram != NULL);
    snap = malloc(PS1_RAM_SIZE);
    img_c = malloc(PS1_RAM_SIZE);
    img_m = malloc(PS1_RAM_SIZE);
    FT_CHECK(snap != NULL && img_c != NULL && img_m != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    ft_hook_Stage_hed_find_node = sp_lookup;
    ft_hook_Pool_take_classE0_object = rec_alloc;
    ft_gen_hook = rec_gen;
    ft_hook_RotMatrixY = rec_roty;

    for (u = 0; u < 7; u++) {
        char what[32];

        FT_CHECK(sp_lits(&units[u]));
        /* the literal scene also against the model */
        cnt_fail = cnt_made = 0;
        for (i = 0; i < NCASE; i++) {
            sp_gen(&units[u], (unsigned)u * 100000u + i);
            snprintf(what, sizeof what, "case %u", i);
            FT_CHECK(sp_same_run(&units[u], what, seen, u == 0 || units[u].st9));
        }
        fprintf(stderr, "stg_spawn_pass: %s: %u objects made, %u failed allocations\n", units[u].name, cnt_made, cnt_fail);
        FT_CHECK(cnt_made >= 40 && cnt_fail >= 40); /* both paths of every unit traced many times (70..152 each, seeded) */
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "stg_spawn_pass: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    ft_hook_Stage_hed_find_node = NULL;
    ft_hook_Pool_take_classE0_object = NULL;
    ft_gen_hook = NULL;
    ft_hook_RotMatrixY = NULL;
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
    free(snap);
    free(img_c);
    free(img_m);
}
