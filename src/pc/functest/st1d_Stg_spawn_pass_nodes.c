/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_spawn_pass_nodes` of the st1d overlay (src/ovl/st1d/text_801108AC.c; the C symbol of the PC build is st1d__Stg_spawn_pass_nodes): the spawn pass of the stage
 * object Subcity_step_spawn_nodes_or_facing_tint (a variant of Stg_spawn_pass's, which stg_spawn_pass.c tests). The asm (Stg_spawn_pass_nodes.s of the matching build's split), step by step:
 *   - sp38 = sp40 = 0 (the done flags of the two groups), s5 = 0 and the found flag a2 = 0; the table T = Subcity_node_spawn_maps has 8-byte entries (stage byte, entry byte, a word at +4), ended by a first byte of
 *     0xFF: when lb Game_stage[0] == lbu entry[0] and lb Game_stage[1] == lbu entry[1], s5 = the word at +4 (the list of spawn rows) and a2 = 1; the first hit stops the walk;
 *   - a2 == 0: return. Else the window of the scratchpad is read (x0 = lbu 0x1F800040, y0 = 0x41, x1 = 0x42, y1 = 0x43), then Sce_flag_clear(0x5F) is called (a real function of main: it clears a scenario
 *     flag); if not (y0 < y1) return;
 *   - y from y0 while y < y1, x from x0 while x < x1 (signed compares): cell = lh at (lw 0x1F800048) + 2 * ((y - y0) * lhu 0x1F800044 + (x - x0)); cell <= 0: next tile. Else off = 12 * cell,
 *     Subcity_spawn_node_key = the first word of the tile's node (the word at D_8015C008 + off is the node's address);
 *   - group 0 (when sp38 == 0, i.e. no object of group 0 yet): a row word w0 = the word at s5 + 0; when w0 == Subcity_spawn_node_key or the word at s5 + 4 == Subcity_spawn_node_key, s7 = (w0 == Subcity_spawn_node_key) and for s3 = 0, 2
 *     (the row pointer p = s5, s5 + 0x20): when (s7 & 0xFF): Subcity_spawn_node_key = the word at p + 0 and the word D_8015C008[off] = Stage_hed_find_node(the word at p + 4); then p0 = Pool_take_classE0_object(); 0: next object.
 *     Else sp38 = 1, p0[0] = 5, p0[2] = 0x35, p0[3] = (s3 == 0 ? 0 : 2), p0[0xD] = lbu(p + 0xF), Table_lookup_entry_stage(p0, p0 + 0xD) [the byte store is in the delay slot of the call: before it], the words
 *     0x1000, 0, 0x1000, 0, 0x1000 at p0 + 0x18..0x28, p0[0xC] = lbu(p + 0xE), sh p0[0x38] = lhu D_8015C000[off] + lhu p[8], sh p0[0x3C] = lhu D_8015C004[off] + lhu p[0xC], sh p0[0x3A] = lhu D_8015C002[off]
 *     (the row's +0xA is not used), RotMatrixY(lb p0[0xC] << 10, p0 + 0x18), sw p0[0x44] = cell, sw p0[0x2C] = the word D_8015C008[off] (after the update above), sw p0[0x30] = Stage_hed_find_node(the word at p + 0);
 *   - group 1 (when sp40 == 0): the same with the rows one place on (s5 + 0x10, the pointer p = s5 + 0x10, s5 + 0x30; s3 = 1, 3, so p0[3] = (s3 == 1 ? 0 : 2)), the key compared is Subcity_spawn_node_key **read again**
 *     (group 0 may have retargeted it), the done flag is sp40. Nothing else is written but the stack.
 * The callees run for real (Pool_take_classE0_object: the first free record of the pool Pool_classE0_records and its in-use word Pool_classE0_in_use; Table_lookup_entry_stage: the entry lookup in the table at 0x8016C000, whose fixture has one
 * entry for each f03 value so that a hit stores the entry's word at record + 0x88, f03 or the byte at +0xD deciding which; RotMatrixY, the library routine; Sce_flag_clear) except Stage_hed_find_node, a
 * recording double (the hook of wraps.h): it logs its key and returns the address of node (key + number of calls so far) % 4, so the order and the keys show and the result is a valid node address.
 *
 * Expectations. (1) `lits`: a literal scene (the expected object fields written as numbers from the description above). (2) `model()`: the asm above on a register copy over the same image, calling the
 * same real callees directly and the same double; the C's final 2 MiB image and scratchpad, and its log of the double's keys, must equal the model's. (3) Model-only controls (each must differ from the
 * asm model on at least three cases, see FLAWS below). Hand mutants of the C under test that this test fails are listed in the report of m7-sweep74-r1. */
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

void st1d__Stg_spawn_pass_nodes(void);
u8 *Pool_take_classE0_object(void);
s32 Stage_hed_find_node(s32 key);
void Table_lookup_entry_stage(u8 *, u8 *);
void Sce_flag_clear(u32 n);

#define A(off) (PS1_KSEG0_BASE + (off))
#define O_STAGE 0x000C1B60u /* Game_stage (the stage byte, then the entry byte) */
#define O_KEY 0x0011A758u   /* Subcity_spawn_node_key */
#define O_MAP 0x00115220u   /* Subcity_node_spawn_maps: the stage table */
#define O_USED 0x000989CCu  /* Pool_classE0_in_use, the in-use word of the pool */
#define O_POOL 0x000BF118u  /* Pool_classE0_records: 32 records of 0x50 bytes */
#define O_IDX 0x0015C000u   /* D_8015C000: the 12-byte tile records */
#define O_NODE 0x00170000u  /* the nodes (0x10 bytes each; the first word is the key) */
#define O_ROWS 0x00171000u  /* the spawn row lists (0x100 bytes each) */
#define O_TILES 0x00172000u /* the s16 map of tile indexes */
#define O_ENT 0x0016C000u   /* the entry table of Table_lookup_entry_stage: ENTRY_TABLE_STAGE */
#define O_SCE 0x000BE378u   /* Sce_flag: Sce_flag_clear clears a bit of it */
#define NCELL 6
#define NODES 4
#define MAXLOG 64

static u32 d78_rd8(u32 off) { return ps1ram[off]; }
static u32 d78_rd16(u32 off) { return (u32)ps1ram[off] | ((u32)ps1ram[off + 1] << 8); }
static u32 d78_rd32(u32 off) { u32 v; memcpy(&v, ps1ram + off, 4); return v; }
static void d78_wr8(u32 off, u32 v) { ps1ram[off] = (u8)v; }
static void d78_wr16(u32 off, u32 v) { ps1ram[off] = (u8)v; ps1ram[off + 1] = (u8)(v >> 8); }
static void d78_wr32(u32 off, u32 v) { memcpy(ps1ram + off, &v, 4); }
static u32 ps(u32 addr) { return addr & 0x1FFFFFu; } /* a PS1 RAM address as an offset */

/* the double of Stage_hed_find_node */
static s32 lk_keys[MAXLOG];
static int lk_n;
static s32 sp_lookup(s32 key) {
    s32 r = (s32)A(O_NODE + 0x10u * (((u32)key + (u32)lk_n) % NODES));

    if (lk_n < MAXLOG)
        lk_keys[lk_n] = key;
    lk_n++;
    return r;
}

static u8 *snap, *img_c, *img_m;
static u8 snap_scr[PS1_SCRATCH_SIZE], scr_c[PS1_SCRATCH_SIZE], scr_m[PS1_SCRATCH_SIZE];
static u8 pat_ram[PS1_RAM_SIZE];

/* the flaws of the model-only controls (flaw 0 is the asm) */
enum {
    F_NONE,
    F_XINCL,       /* the x bound inclusive */
    F_KEY0,        /* group 1 compares with the key as read before group 0 (not Subcity_spawn_node_key read again) */
    F_F03SWAP,     /* f03 = 2 for the first object and 0 for the second */
    F_YFROMROW,    /* the y position adds the row's +0xA */
    F_KINDSWAP,    /* f0C and f0D from the swapped kind bytes */
    F_MATCHKEY,    /* the retarget when the row's key word matched instead of the head word */
    F_NODONE,      /* the done flags never set */
    F_DONEALWAYS,  /* the done flag set even when the allocation fails */
    F_ONEOBJ,      /* one object per group */
    F_G1ROW0,      /* group 1 reads the rows of group 0 */
    F_NORETARGET,  /* no retarget */
    F_ENTRYF03,    /* Table_lookup_entry_stage gets the address of f03 instead of f0D */
    F_NOCLEAR,     /* Sce_flag_clear not called */
    F_ZFROMY,      /* the z position from the tile's y */
    F_CELLOFF,     /* f44 gets off, not the tile index */
    F_CELLZERO,    /* a tile index 0 spawns too */
    F_NODE0,       /* f2C is the tile's node as read before the groups (not after the retarget) */
    F_TRANSPOSE,   /* the tile index row-major transposed */
    F_NLAST
};
#define NFLAW (F_NLAST - 1)

/* the asm on a register copy over the image */
static void d78_model(unsigned flaw) {
    u32 s5 = 0, e, found = 0;
    u8 d[2] = {0, 0};
    s32 x0, y0, x1, y1, x, y;

    for (e = O_MAP; d78_rd8(e) != 0xFFu; e += 8) {
        if ((s32)(s8)d78_rd8(O_STAGE) == (s32)d78_rd8(e) && (s32)(s8)d78_rd8(O_STAGE + 1) == (s32)d78_rd8(e + 1)) {
            s5 = d78_rd32(e + 4);
            found = 1;
            break;
        }
    }
    if (!found)
        return;
    x0 = g_scratch[0x40];
    y0 = g_scratch[0x41];
    x1 = g_scratch[0x42];
    y1 = g_scratch[0x43];
    if (flaw != F_NOCLEAR)
        Sce_flag_clear(0x5F);
    if (!(y0 < y1))
        return;
    for (y = y0; y < y1; y++) {
        for (x = x0; x < x1 + (flaw == F_XINCL ? 1 : 0); x++) {
            u32 width = (u32)g_scratch[0x44] | ((u32)g_scratch[0x45] << 8), base, idx, off, key0, node0, grp;
            s32 cell;

            memcpy(&base, g_scratch + 0x48, 4);
            idx = (flaw == F_TRANSPOSE) ? (u32)((x - x0) * (s32)width + (y - y0)) : (u32)((y - y0) * (s32)width + (x - x0));
            cell = (s16)d78_rd16(ps(base + 2u * idx));
            if (cell < 0 || (cell == 0 && flaw != F_CELLZERO))
                continue;
            off = (u32)cell * 12u;
            node0 = d78_rd32(ps(A(O_IDX + 8u) + off));
            key0 = d78_rd32(ps(node0));
            d78_wr32(O_KEY, key0);
            for (grp = 0; grp < 2; grp++) {
                u32 row = s5 + (flaw == F_G1ROW0 ? 0u : 0x10u * grp), w0, key, s7, p;
                int j, nobj = (flaw == F_ONEOBJ) ? 1 : 2;

                if (d[grp] != 0 && flaw != F_NODONE)
                    continue;
                w0 = d78_rd32(ps(row));
                key = (grp == 1 && flaw != F_KEY0) ? d78_rd32(O_KEY) : (grp == 1 ? key0 : d78_rd32(O_KEY));
                if (w0 != key && d78_rd32(ps(row + 4)) != key)
                    continue;
                s7 = (flaw == F_MATCHKEY) ? (d78_rd32(ps(row + 4)) == key) : (w0 == key);
                for (j = 0, p = row; j < nobj; j++, p += 0x20) {
                    u32 o, rec;

                    if ((s7 & 0xFFu) && flaw != F_NORETARGET) {
                        d78_wr32(O_KEY, d78_rd32(ps(p)));
                        d78_wr32(ps(A(O_IDX + 8u) + off), (u32)Stage_hed_find_node((s32)d78_rd32(ps(p + 4))));
                    }
                    if (flaw == F_DONEALWAYS)
                        d[grp] = 1;
                    o = (u32)(uintptr_t)Pool_take_classE0_object();
                    if (o == 0)
                        continue;
                    rec = (u32)(o - (u32)(uintptr_t)ps1ram);
                    d[grp] = 1;
                    d78_wr8(rec + 0, 5);
                    d78_wr8(rec + 2, 0x35);
                    d78_wr8(rec + 3, (flaw == F_F03SWAP) ? (j == 0 ? 2u : 0u) : (j == 0 ? 0u : 2u));
                    d78_wr8(rec + 0xD, d78_rd8(ps(p + (flaw == F_KINDSWAP ? 0xEu : 0xFu))));
                    Table_lookup_entry_stage(ps1ram + rec, ps1ram + rec + (flaw == F_ENTRYF03 ? 3u : 0xDu));
                    d78_wr32(rec + 0x18, 0x1000);
                    d78_wr32(rec + 0x1C, 0);
                    d78_wr32(rec + 0x20, 0x1000);
                    d78_wr32(rec + 0x24, 0);
                    d78_wr32(rec + 0x28, 0x1000);
                    d78_wr8(rec + 0xC, d78_rd8(ps(p + (flaw == F_KINDSWAP ? 0xFu : 0xEu))));
                    d78_wr16(rec + 0x38, d78_rd16(ps(A(O_IDX) + off)) + d78_rd16(ps(p + 8)));
                    d78_wr16(rec + 0x3C, (flaw == F_ZFROMY ? d78_rd16(ps(A(O_IDX + 2u) + off)) : d78_rd16(ps(A(O_IDX + 4u) + off))) + d78_rd16(ps(p + 0xC)));
                    d78_wr16(rec + 0x3A, d78_rd16(ps(A(O_IDX + 2u) + off)) + (flaw == F_YFROMROW ? d78_rd16(ps(p + 0xA)) : 0u));
                    RotMatrixY((s32)((u32)(s32)(s8)d78_rd8(rec + 0xC) << 10), (MATRIX *)(ps1ram + rec + 0x18));
                    d78_wr32(rec + 0x44, flaw == F_CELLOFF ? off : (u32)cell);
                    d78_wr32(rec + 0x2C, flaw == F_NODE0 ? node0 : d78_rd32(ps(A(O_IDX + 8u) + off)));
                    d78_wr32(rec + 0x30, (u32)Stage_hed_find_node((s32)d78_rd32(ps(p))));
                }
            }
        }
    }
}

typedef struct {
    u32 s;
} Rng;
static u32 rn(Rng *r) {
    r->s = r->s * 1664525u + 1013904223u;
    return r->s >> 8;
}

static const u32 KEYS[NODES] = {0x12340001u, 0x23450002u, 0x34560003u, 0x45670004u};

/* the pool and the tables every case shares: byte 1 of each record is 0x10 (the class Table_lookup_entry looks up), the entry table has an entry for each byte value (class 0x10, record byte 2 = 0x35,
 * byte 2 of the entry = the value), so that the byte looked up (f0D for o + 0xD; f03 for o + 3) shows in the record's +0x88 as the entry's word 0x100010 + 0x10 * value; the scenario flags are all set so that Sce_flag_clear(0x5F) shows */
static void common(void) {
    u32 k;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < PS1_SCRATCH_SIZE; k++)
        g_scratch[k] = (u8)(k * 29u + 3u);
    for (k = 0; k < 32; k++)
        d78_wr8(O_POOL + 0x50u * k + 1, 0x10);
    for (k = 0; k < 64; k++)
        d78_wr8(O_SCE + k, 0xFF);
    d78_wr32(O_ENT, 256);
    for (k = 0; k < 256; k++) {
        d78_wr8(O_ENT + 4u + 16u * k, 0x10);
        d78_wr8(O_ENT + 5u + 16u * k, 0x35);
        d78_wr8(O_ENT + 6u + 16u * k, k);
        d78_wr8(O_ENT + 7u + 16u * k, 0);
        d78_wr32(O_ENT + 8u + 16u * k, A(0x00100010u + 0x10u * k));
        d78_wr32(O_ENT + 12u + 16u * k, A(0x00110000u));
        d78_wr32(O_ENT + 16u + 16u * k, 0);
    }
}

/* a random case */
static void d78_gen(unsigned seed) {
    Rng r = {seed * 2654435761u + 12345u};
    u32 k, i, ne, hit;
    static const u32 used_pick[5] = {0u, 0xFFFFFFFFu, 0xFFFFFFFEu, 0xFFFFFFFCu, 0x7FFFFFFFu};
    unsigned w, x0, y0, x1, y1, base_off;

    common();
    d78_wr8(O_STAGE, rn(&r) % 0x15u);
    d78_wr8(O_STAGE + 1, rn(&r) % 6u);
    ne = rn(&r) % 4u;
    hit = (rn(&r) % 5u) ? rn(&r) % (ne ? ne : 1) : 99u;
    for (i = 0; i < ne; i++) {
        u32 st = rn(&r) % 0x15u, en = rn(&r) % 6u;

        if (i == hit) {
            st = d78_rd8(O_STAGE);
            en = d78_rd8(O_STAGE + 1);
        } else if ((rn(&r) & 3u) == 0) {
            st = d78_rd8(O_STAGE);
        }
        d78_wr8(O_MAP + 8u * i, st);
        d78_wr8(O_MAP + 8u * i + 1, en);
        d78_wr32(O_MAP + 8u * i + 4, A(O_ROWS + 0x100u * i));
    }
    d78_wr8(O_MAP + 8u * ne, 0xFF);
    d78_wr8(O_MAP + 8u * ne + 1, rn(&r));
    d78_wr32(O_MAP + 8u * ne + 4, A(O_ROWS + 0x100u * ne));
    for (i = 0; i <= ne; i++) { /* the four rows of each entry's list (also the terminator's: a wrong stop shows) */
        for (k = 0; k < 4; k++) {
            u32 at = O_ROWS + 0x100u * i + 0x10u * k;
            u32 head = (rn(&r) % 3u) ? KEYS[rn(&r) % NODES] : (rn(&r) & 0x1FFFFFu) | 1u;
            u32 key = (rn(&r) % 3u) ? KEYS[rn(&r) % NODES] : rn(&r);

            d78_wr32(at, head);
            d78_wr32(at + 4, key);
            d78_wr16(at + 8, rn(&r));
            d78_wr16(at + 0xA, rn(&r));
            d78_wr16(at + 0xC, rn(&r));
            d78_wr8(at + 0xE, rn(&r));
            d78_wr8(at + 0xF, rn(&r));
        }
    }
    for (k = 0; k < NODES; k++)
        d78_wr32(O_NODE + 0x10u * k, KEYS[k]);
    for (k = 0; k <= NCELL; k++) {
        d78_wr16(O_IDX + 12u * k, rn(&r));
        d78_wr16(O_IDX + 12u * k + 2, rn(&r));
        d78_wr16(O_IDX + 12u * k + 4, rn(&r));
        d78_wr16(O_IDX + 12u * k + 6, rn(&r));
        d78_wr32(O_IDX + 12u * k + 8, A(O_NODE + 0x10u * (rn(&r) % NODES)));
    }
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

        d78_wr16(O_TILES + base_off + 2u * k, (u32)c);
    }
    k = rn(&r) % 7u;
    d78_wr32(O_USED, k < 5 ? used_pick[k] : (k == 5 ? (rn(&r) << 8) | rn(&r) : 0u));
}

static int d78_same_run(const char *what, unsigned seen[NFLAW + 1], int census) {
    s32 keys_m[MAXLOG], keys_c[MAXLOG];
    int n_m, n_c, ok = 1;
    unsigned f;

    memcpy(snap, ps1ram, PS1_RAM_SIZE);
    memcpy(snap_scr, g_scratch, PS1_SCRATCH_SIZE);
    lk_n = 0;
    st1d__Stg_spawn_pass_nodes();
    memcpy(img_c, ps1ram, PS1_RAM_SIZE);
    memcpy(scr_c, g_scratch, PS1_SCRATCH_SIZE);
    n_c = lk_n;
    memcpy(keys_c, lk_keys, sizeof keys_c);
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    memcpy(g_scratch, snap_scr, PS1_SCRATCH_SIZE);
    lk_n = 0;
    d78_model(F_NONE);
    memcpy(img_m, ps1ram, PS1_RAM_SIZE);
    memcpy(scr_m, g_scratch, PS1_SCRATCH_SIZE);
    n_m = lk_n;
    memcpy(keys_m, lk_keys, sizeof keys_m);
    if (memcmp(img_c, img_m, PS1_RAM_SIZE) != 0 || memcmp(scr_c, scr_m, PS1_SCRATCH_SIZE) != 0 || n_c != n_m || memcmp(keys_c, keys_m, sizeof keys_c) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (img_c[k] != img_m[k])
                break;
        fprintf(stderr, "st1d Stg_spawn_pass_nodes (%s): the C and the asm model differ (first image byte 0x%X, %d vs %d calls of the lookup)\n", what, (unsigned)k, n_c, n_m);
        ok = 0;
    }
    if (census) {
        for (f = 1; f <= NFLAW; f++) {
            memcpy(ps1ram, snap, PS1_RAM_SIZE);
            memcpy(g_scratch, snap_scr, PS1_SCRATCH_SIZE);
            lk_n = 0;
            d78_model(f);
            if (memcmp(ps1ram, img_m, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, scr_m, PS1_SCRATCH_SIZE) != 0 || lk_n != n_m || memcmp(lk_keys, keys_m, sizeof keys_m) != 0)
                seen[f]++;
        }
    }
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    memcpy(g_scratch, snap_scr, PS1_SCRATCH_SIZE);
    return ok;
}

/* the literal scene. Stage 3, entry 1; the table has a stage that differs, an entry point that differs, the right entry. The right list has four rows:
 *   R0 head 0xA0A0 key KEYS[1] dx 0x10 dz 0x30 kind 0x03 0x11      R1 head KEYS[1] key KEYS[2] dx 1 dz 3 kind 0xF3 0x22
 *   R2 head 0xC2C2 key 0       dx 0x20 dz 0x40 kind 0x05 0x33      R3 head 0xD3D3 key KEYS[3] dx 2 dz 4 kind 0x7F 0x44
 * Window (2,1)-(4,3), width 5: the tile map has index 0 -> cell 2 (node 1 = KEYS[1]), 1 -> 0 (skipped), 5 -> -1 (skipped), 6 -> cell 3 (node 2 = KEYS[2]).
 * Tile (2,1): key KEYS[1]. Group 0: R0.key matches (head does not: no retarget) -> objects from R0 (f03 0) and R2 (f03 2); done. Group 1: R1.head == KEYS[1]: the retarget runs for both
 * objects: object R1 (f03 0): Subcity_spawn_node_key = R1.head, node = lookup(R1.key = KEYS[2]); object R3 (f03 2): Subcity_spawn_node_key = R3.head, node = lookup(R3.key); the final lookup of each object takes its row's head.
 * Tile (3,2) = index 6 (cell 3): both groups done: nothing. The double's order of calls: 0: R0.head (f30 of object 0), 1: R2.head, 2: R1.key, 3: R1.head, 4: R3.key, 5: R3.head. */
static int lits(void) {
    int ok = 1;
    u32 k, at, rec, rows = O_ROWS + 0x100;
    u32 heads[4], keys[4];
    u32 node_after = 0;
    s32 want_nodes[6];

    common();
    d78_wr8(O_STAGE, 3);
    d78_wr8(O_STAGE + 1, 1);
    d78_wr8(O_MAP + 0, 2); d78_wr8(O_MAP + 1, 1); d78_wr32(O_MAP + 4, A(O_ROWS));
    d78_wr8(O_MAP + 8, 3); d78_wr8(O_MAP + 9, 0); d78_wr32(O_MAP + 12, A(O_ROWS));
    d78_wr8(O_MAP + 16, 3); d78_wr8(O_MAP + 17, 1); d78_wr32(O_MAP + 20, A(rows));
    d78_wr8(O_MAP + 24, 0xFF);
    /* the decoy list: rows that would spawn if it were read */
    for (k = 0; k < 4; k++) {
        d78_wr32(O_ROWS + 0x10 * k, KEYS[1]);
        d78_wr32(O_ROWS + 0x10 * k + 4, KEYS[1]);
        d78_wr8(O_ROWS + 0x10 * k + 0xE, 0x77);
        d78_wr8(O_ROWS + 0x10 * k + 0xF, 0x77);
    }
    for (k = 0; k < NODES; k++)
        d78_wr32(O_NODE + 0x10u * k, KEYS[k]);
    heads[0] = 0xA0A0u; keys[0] = KEYS[1];
    heads[1] = KEYS[1]; keys[1] = KEYS[2];
    heads[2] = 0xC2C2u; keys[2] = 0;
    heads[3] = 0xD3D3u; keys[3] = KEYS[3];
    for (k = 0; k < 4; k++) {
        at = rows + 0x10 * k;
        d78_wr32(at, heads[k]);
        d78_wr32(at + 4, keys[k]);
    }
    d78_wr16(rows + 8, 0x10); d78_wr16(rows + 10, 0x20); d78_wr16(rows + 12, 0x30); d78_wr8(rows + 14, 0x03); d78_wr8(rows + 15, 0x11);
    d78_wr16(rows + 0x18, 1); d78_wr16(rows + 0x1A, 2); d78_wr16(rows + 0x1C, 3); d78_wr8(rows + 0x1E, 0xF3); d78_wr8(rows + 0x1F, 0x22);
    d78_wr16(rows + 0x28, 0x20); d78_wr16(rows + 0x2A, 0x21); d78_wr16(rows + 0x2C, 0x40); d78_wr8(rows + 0x2E, 0x05); d78_wr8(rows + 0x2F, 0x33);
    d78_wr16(rows + 0x38, 2); d78_wr16(rows + 0x3A, 3); d78_wr16(rows + 0x3C, 4); d78_wr8(rows + 0x3E, 0x7F); d78_wr8(rows + 0x3F, 0x44);
    /* the tile records 2 and 3 */
    d78_wr16(O_IDX + 24, 0x100); d78_wr16(O_IDX + 26, 0x200); d78_wr16(O_IDX + 28, 0x300); d78_wr32(O_IDX + 32, A(O_NODE + 0x10));
    d78_wr16(O_IDX + 36, 0x1000); d78_wr16(O_IDX + 38, 0x2000); d78_wr16(O_IDX + 40, 0x3000); d78_wr32(O_IDX + 44, A(O_NODE + 0x20));
    g_scratch[0x40] = 2; g_scratch[0x41] = 1; g_scratch[0x42] = 4; g_scratch[0x43] = 3; g_scratch[0x44] = 5; g_scratch[0x45] = 0;
    {
        u32 mp = A(O_TILES);

        memcpy(g_scratch + 0x48, &mp, 4);
    }
    for (k = 0; k < 8; k++)
        d78_wr16(O_TILES + 2u * k, 0);
    d78_wr16(O_TILES + 0, 2);
    d78_wr16(O_TILES + 10, 0xFFFF);
    d78_wr16(O_TILES + 12, 3);
    d78_wr32(O_USED, 0);
    memcpy(snap, ps1ram, PS1_RAM_SIZE);
    lk_n = 0;
    st1d__Stg_spawn_pass_nodes();
    /* the double's results, by its formula: call n with key kk returns node (kk + n) % 4 */
    want_nodes[0] = (s32)A(O_NODE + 0x10u * ((heads[0] + 0) % NODES));
    want_nodes[1] = (s32)A(O_NODE + 0x10u * ((heads[2] + 1) % NODES));
    want_nodes[2] = (s32)A(O_NODE + 0x10u * ((keys[1] + 2) % NODES));
    want_nodes[3] = (s32)A(O_NODE + 0x10u * ((heads[1] + 3) % NODES));
    want_nodes[4] = (s32)A(O_NODE + 0x10u * ((keys[3] + 4) % NODES));
    want_nodes[5] = (s32)A(O_NODE + 0x10u * ((heads[3] + 5) % NODES));
    node_after = (u32)want_nodes[4];
    {
        /* object i: the row it comes from, its f03, the node it holds at +0x2C (the tile record's node word when it was made) and its +0x30 */
        static const unsigned f03_of[4] = {0, 2, 0, 2};
        u32 node_at[4], dx[4] = {0x10, 0x20, 1, 2}, dz[4] = {0x30, 0x40, 3, 4}, k0[4] = {0x03, 0x05, 0xF3, 0x7F}, k1[4] = {0x11, 0x33, 0x22, 0x44};
        int i;

        node_at[0] = A(O_NODE + 0x10);
        node_at[1] = A(O_NODE + 0x10);
        node_at[2] = (u32)want_nodes[2];
        node_at[3] = (u32)want_nodes[4];
        for (i = 0; i < 4; i++) {
            rec = O_POOL + 0x50u * i;
            if (!(d78_rd8(rec) == 5 && d78_rd8(rec + 1) == 0x10 && d78_rd8(rec + 2) == 0x35 && d78_rd8(rec + 3) == f03_of[i] && d78_rd8(rec + 0xC) == k0[i] && d78_rd8(rec + 0xD) == k1[i])) {
                fprintf(stderr, "st1d Stg_spawn_pass_nodes: literal object %d: header bytes %02X %02X %02X %02X +C %02X +D %02X\n", i, d78_rd8(rec), d78_rd8(rec + 1), d78_rd8(rec + 2), d78_rd8(rec + 3), d78_rd8(rec + 0xC), d78_rd8(rec + 0xD));
                ok = 0;
            }
            if (d78_rd16(rec + 0x38) != ((0x100u + dx[i]) & 0xFFFFu) || d78_rd16(rec + 0x3A) != 0x200u || d78_rd16(rec + 0x3C) != ((0x300u + dz[i]) & 0xFFFFu)) {
                fprintf(stderr, "st1d Stg_spawn_pass_nodes: literal object %d: position %04X %04X %04X\n", i, d78_rd16(rec + 0x38), d78_rd16(rec + 0x3A), d78_rd16(rec + 0x3C));
                ok = 0;
            }
            if (d78_rd32(rec + 0x44) != 2 || d78_rd32(rec + 0x2C) != node_at[i] || d78_rd32(rec + 0x30) != (u32)want_nodes[i < 2 ? i : (i == 2 ? 3 : 5)]) {
                fprintf(stderr, "st1d Stg_spawn_pass_nodes: literal object %d: cell %u node %08X lookup %08X\n", i, d78_rd32(rec + 0x44), d78_rd32(rec + 0x2C), d78_rd32(rec + 0x30));
                ok = 0;
            }
            /* the entry hit: the word at +0x88 is the entry for the byte at +0xD (f0D = k1), its f03 not looked at; +0x88 lies past the 0x50-byte record, in the next one (whose position the next object
             * then writes): only the last object's word is intact */
            if (i == 3 && d78_rd32(rec + 0x88) != A(0x00100010u + 0x10u * k1[i])) {
                fprintf(stderr, "st1d Stg_spawn_pass_nodes: literal object %d: the entry word at +0x88 is %08X\n", i, d78_rd32(rec + 0x88));
                ok = 0;
            }
            {
                MATRIX ref;
                s16 *rw = (s16 *)&ref;

                memset(&ref, 0, sizeof ref);
                rw[0] = 0x1000;
                rw[4] = 0x1000;
                rw[8] = 0x1000;
                RotMatrixY((s32)((u32)(s32)(s8)k0[i] << 10), &ref);
                if (memcmp(&ref, ps1ram + rec + 0x18, 18) != 0) {
                    fprintf(stderr, "st1d Stg_spawn_pass_nodes: literal object %d: the matrix is not the identity turned by the kind byte * 0x400\n", i);
                    ok = 0;
                }
            }
        }
    }
    /* the tile record 2's node word at the end: the retarget of R3 (lookup 4), and Subcity_spawn_node_key = R3.head, then tile (3,2) set it to its node's key (KEYS[2]) */
    if (d78_rd32(O_IDX + 32) != node_after || d78_rd32(O_KEY) != KEYS[2] || lk_n != 6) {
        fprintf(stderr, "st1d Stg_spawn_pass_nodes: literal: node word %08X (want %08X), Subcity_spawn_node_key %08X, %d lookups (want 6)\n", d78_rd32(O_IDX + 32), node_after, d78_rd32(O_KEY), lk_n);
        ok = 0;
    }
    if (d78_rd32(O_USED) != 0xF0000000u) {
        fprintf(stderr, "st1d Stg_spawn_pass_nodes: literal: in-use word %08X (want F0000000)\n", d78_rd32(O_USED));
        ok = 0;
    }
    /* Sce_flag_clear(0x5F) cleared one scenario bit, and nothing else outside the pool, the in-use word, the key word, the tile record 2's node word and the scenario flags changed */
    {
        int cleared = 0;

        for (k = 0; k < 64; k++)
            if (ps1ram[O_SCE + k] != 0xFF)
                cleared++;
        if (cleared != 1) {
            fprintf(stderr, "st1d Stg_spawn_pass_nodes: literal: %d scenario bytes changed (want 1)\n", cleared);
            ok = 0;
        }
    }
    for (k = 0; k < PS1_RAM_SIZE; k++) {
        if ((k >= O_POOL && k < O_POOL + 4 * 0x50 + 0x90) || (k >= O_USED && k < O_USED + 4) || (k >= O_KEY && k < O_KEY + 4) || (k >= O_IDX + 32 && k < O_IDX + 36) || (k >= O_SCE && k < O_SCE + 64))
            continue;
        if (ps1ram[k] != snap[k]) {
            fprintf(stderr, "st1d Stg_spawn_pass_nodes: literal: a store outside the pool at 0x%X\n", k);
            ok = 0;
            break;
        }
    }
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    return ok;
}

#define NCASE 400

void functest_st1d_Stg_spawn_pass_nodes(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;
    char what[32];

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

    FT_CHECK(lits());
    for (i = 0; i < NCASE; i++) {
        d78_gen(7000u + i);
        snprintf(what, sizeof what, "case %u", i);
        FT_CHECK(d78_same_run(what, seen, 1));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st1d_Stg_spawn_pass_nodes: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    ft_hook_Stage_hed_find_node = NULL;
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
    free(snap);
    free(img_c);
    free(img_m);
}
