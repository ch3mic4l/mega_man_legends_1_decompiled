/* A synthetic stage-trigger scene in `ps1ram` and the scratchpad, shared by the tests of Map_trigger_lookup and Stage_trigger_test (no game data): the grid
 * (scratchpad 0x40/0x41 the origin bytes, 0x44/0x46 the size halfwords, 0x48 the tile table address, 0x4C the cell record table address), the 16 x 16
 * tile table, the 12-byte cell records (position, flags, the word at +8 whose low 24 bits address a chain block, the chain block's words at +4 and +8
 * addressing the two box lists), the 0x10-byte box entries (x0 x1 z0 z1 relative to the record's position, the part list address at +8, the count at
 * +0xC; a zero at +8 ends a list) and the 8-byte parts (y0 y1 type param), and the box-test table Map_box_tests (PS1 code addresses). The layout is the
 * one the asm of Map_trigger_lookup reads (Map_trigger_lookup.s of the matching build's split); only the walks of the two tests read it back. */
#ifndef TRIGSCENE_H
#define TRIGSCENE_H

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <string.h>

#define TS_TILE 0x00150000u  /* the tile table: s16 per cell */
#define TS_CELLS 0x00151000u /* the cell records, 12 bytes each, indexed by the tile */
#define TS_CHAIN 0x00152000u /* the chain blocks, 0x20 bytes per record */
#define TS_LISTS 0x00153000u /* the box lists: 0x80 bytes per (record, which) */
#define TS_PARTS 0x00155000u /* the part arrays: 0x20 bytes per box */
#define TS_VEC 0x00157000u   /* the three words Map_trigger_lookup's second argument addresses */
#define TS_AREA 0x00150000u
#define TS_AREA_LEN 0x8000u

#define TS_W 16
#define TS_H 16
#define TS_MAXREC 4  /* records 1..4 (tile 0 is "nothing", a negative tile is a height) */
#define TS_MAXBOX 3
#define TS_MAXPART 4 /* parts per box: the sub-part list takes the first `cnt` of them */

typedef struct {
    u16 y0, y1, type, param;
} TsPart;

typedef struct {
    u16 x0, x1, z0, z1;
    int cnt; /* the sub-part count at +0xC: 1..TS_MAXPART */
    TsPart part[TS_MAXPART];
} TsBox;

typedef struct {
    int nbox;
    TsBox box[TS_MAXBOX];
} TsList;

typedef struct {
    u16 org[3];
    u16 flags; /* +6: the low 12 bits choose the list (nonzero: the chain's word at +4, zero: the one at +8) */
    u8 hi;     /* the top byte of the word at +8, which the asm masks off */
    TsList l4, l8;
} TsRec;

typedef struct {
    u8 orgx, orgz;
    s16 tile[TS_W * TS_H];
    TsRec rec[TS_MAXREC + 1]; /* [0] unused */
    u32 table[8];             /* Map_box_tests: the box tests by (type & 0xF0) >> 4 */
} TsScene;

extern u32 Map_box_tests[8];

static void ts_put32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static void ts_put16(u32 off, u32 v) {
    u16 h = (u16)v;
    memcpy(ps1ram + off, &h, 2);
}

static u32 ts_list_off(int r, int which) {
    return TS_LISTS + 0x80u * (u32)(r * 2 + which);
}
static u32 ts_part_off(int r, int which, int b) {
    return TS_PARTS + 0x20u * (u32)((r * 2 + which) * TS_MAXBOX + b);
}

static void ts_write_list(const TsList *l, u32 lo, int r, int which) {
    int b, j;

    for (b = 0; b < l->nbox; b++) {
        const TsBox *x = &l->box[b];
        u32 e = lo + 0x10u * (u32)b, p = ts_part_off(r, which, b);

        ts_put16(e + 0, x->x0);
        ts_put16(e + 2, x->x1);
        ts_put16(e + 4, x->z0);
        ts_put16(e + 6, x->z1);
        ts_put32(e + 8, PS1_KSEG0_BASE + p);
        ts_put32(e + 0xC, (u32)x->cnt);
        for (j = 0; j < TS_MAXPART; j++) {
            ts_put16(p + 8u * (u32)j + 0, x->part[j].y0);
            ts_put16(p + 8u * (u32)j + 2, x->part[j].y1);
            ts_put16(p + 8u * (u32)j + 4, x->part[j].type);
            ts_put16(p + 8u * (u32)j + 6, x->part[j].param);
        }
    }
    ts_put32(lo + 0x10u * (u32)l->nbox + 8, 0); /* the end of the list */
}

/* writes the scene; the scratchpad bytes it sets are 0x40, 0x41, 0x44, 0x46, 0x48..0x4B, 0x4C..0x4F */
static void ts_write(const TsScene *s) {
    int r, i;

    memset(ps1ram + TS_AREA, 0, TS_AREA_LEN);
    for (i = 0; i < TS_W * TS_H; i++)
        ts_put16(TS_TILE + 2u * (u32)i, (u16)s->tile[i]);
    for (r = 1; r <= TS_MAXREC; r++) {
        const TsRec *c = &s->rec[r];
        u32 e = TS_CELLS + 12u * (u32)r, ch = TS_CHAIN + 0x20u * (u32)r;

        ts_put16(e + 0, c->org[0]);
        ts_put16(e + 2, c->org[1]);
        ts_put16(e + 4, c->org[2]);
        ts_put16(e + 6, c->flags);
        ts_put32(e + 8, ((u32)c->hi << 24) | ch);
        ts_put32(ch + 4, PS1_KSEG0_BASE + ts_list_off(r, 0));
        ts_put32(ch + 8, PS1_KSEG0_BASE + ts_list_off(r, 1));
        ts_write_list(&c->l4, ts_list_off(r, 0), r, 0);
        ts_write_list(&c->l8, ts_list_off(r, 1), r, 1);
    }
    g_scratch[0x40] = s->orgx;
    g_scratch[0x41] = s->orgz;
    {
        u16 w = TS_W, h = TS_H;
        u32 t = PS1_KSEG0_BASE + TS_TILE, c = PS1_KSEG0_BASE + TS_CELLS;

        memcpy(g_scratch + 0x44, &w, 2);
        memcpy(g_scratch + 0x46, &h, 2);
        memcpy(g_scratch + 0x48, &t, 4);
        memcpy(g_scratch + 0x4C, &c, 4);
    }
    for (i = 0; i < 8; i++)
        Map_box_tests[i] = s->table[i];
}

#endif
