/* DATA-OK: test fixtures, not game data. The hex literals are ps1ram offsets of the pools and the players (docs/key-facts.md), record offsets, kinds and field values of the rows. */
/* Test of the MATCHING `Stage_spawn_entry_list` (src/main/game_8002E3D0.c): walks a spawn list of 0x14-byte entries (until a flag byte of -1) and fills a record per
 * entry. From the original asm (Stage_spawn_entry_list.s of the matching build's split): the kind byte at +1 picks the record by a compare tree: 0x00 the player's
 * record (only when `place` is not 0; the byte at +3 picks Player_work's first record or the one 0x5F4 bytes on, and sets bit 31 - that byte of Pool_player_in_use),
 * 0x20 / 0x40 / 0x60 / 0x80 / 0xC0 / 0xE0 the first free slot of a pool (Pool_take_class20_actor, Pool_take_class40_actor, Pool_take_class60_actor, Pool_take_small_effect, Pool_take_classC0_object,
 * Pool_take_classE0_object); a kind-0x60 entry whose byte +2 is 0x11 is skipped while the byte at D_800C1B88 is 0 or the halfword in bits 8..23 of its word is not the
 * stage halfword at 0x800C1B60. The head (every record): byte +0 the flag, halfwords +2 / +4 the entry's +2 / +4, word +0xC the entry's word +8 (a player's
 * also word +8 cleared). The pose (players and kinds 0x20 / 0x40 / 0x60): the position as 16.16 words at +0x1C / +0x34, +0x20 / +0x38, +0x24 / +0x3C, the
 * entry's 8-byte vector at +0x2C and +0x14, the halfwords +0x54 / +0x58 / +0x5C / +0x60 cleared, the entry's byte +7 times 16 at +0x56 and +0x5E. Kinds 0x80
 * and 0xE0: the vector at +0x38, its x, y, z as halfwords at +0x1C / +0x1E / +0x20; kind 0xC0: the vector at +0x14. Any other kind is skipped.
 *
 * Expectations by construction (the C is never called to derive them): every pool empty, so each kind's record is its pool's first slot, and the second
 * entry of a kind its second slot. The fields the allocators clear themselves are not compared, only the ones named above; the bytes around them in the
 * records (filled with 0xA5 before) must stay. NOT covered: a full pool (the allocators' 0), Pool_take_small_effect's second bank. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Stage_spawn_entry_list(u8 *list, s32 place);

#define LIST 0x001F0000u /* the spawn list, 0x14 bytes an entry */
#define PL0 0x000B51B0u  /* Player_work, the first record */
#define PL1 0x000B57A4u  /* the second, 0x5F4 bytes on */
#define PLACED 0x0009888Cu
#define STAGE 0x000C1B60u /* the stage halfword */
#define STAGEW 0x000C1B88u

/* the six pools: kind, the first slot, the slot size, the in-use word */
static const struct {
    u32 kind, base, size, word;
} POOL[] = {{0x20, 0x0009F108u, 0x3C0, 0x000987E8u}, {0x40, 0x000C3580u, 0x5A4, 0x00098B20u}, {0x60, 0x0009CF88u, 0x10C, 0x000987CCu},
            {0x80, 0x000A3B40u, 0x48, 0x00098838u},  {0xC0, 0x000A2D08u, 0x24, 0x000987ECu},  {0xE0, 0x000BF118u, 0x50, 0x000989CCu}};
#define NPOOL (sizeof(POOL) / sizeof(POOL[0]))

typedef struct {
    u8 flag, kind, sel, who;
    u16 h4;
    u8 b7;
    u32 w8;
    s16 x, y, z;
} Ent;

/* the list: two players, every pool kind (0x20 twice), a kind-0x60 entry of selector 0x11 that is skipped, a kind with no pool */
static const Ent LST[] = {
    {0x03, 0x00, 0x07, 1, 0x1234, 5, 0xCAFEBABEu, 100, -200, 300}, {0x04, 0x00, 0x08, 0, 0x2345, 6, 0x01020304u, -1, 2, -3},
    {0x05, 0x20, 0x09, 0, 0x3456, 7, 0x11223344u, 0x10, 0x20, 0x30}, {0x06, 0x20, 0x0A, 0, 0x4567, 8, 0x55667788u, -0x40, 0x50, -0x60},
    {0x07, 0x40, 0x0B, 0, 0x5678, 9, 0x99AABBCCu, 7, 8, 9},          {0x08, 0x60, 0x11, 0, 0x6789, 1, 0xDDEEFF00u, 1, 1, 1},
    {0x09, 0x60, 0x0C, 0, 0x789A, 2, 0x0BADF00Du, -7, -8, -9},       {0x0A, 0x80, 0x0D, 0, 0x89AB, 3, 0x13579BDFu, 0x111, 0x222, 0x333},
    {0x0B, 0xC0, 0x0E, 0, 0x9ABC, 4, 0x2468ACE0u, -0x111, 0x7FFF, -0x8000}, {0x0C, 0xE0, 0x0F, 0, 0xABCD, 0xF, 0xFEDCBA98u, 0x44, -0x55, 0x66},
    {0x0D, 0x30, 0x10, 0, 0xBCDE, 1, 0x12345678u, 1, 2, 3},
};
#define NLST (sizeof(LST) / sizeof(LST[0]))

static void w8(u8 *b, u32 o, u32 v) {
    b[o] = (u8)v;
}
static void w16(u8 *b, u32 o, u32 v) {
    u16 h = (u16)v;
    memcpy(b + o, &h, 2);
}
static void w32(u8 *b, u32 o, u32 v) {
    memcpy(b + o, &v, 4);
}

/* PS1-layout: the entry's fields at +0, +1, +2, +3, +4, +7, +8 and the vector at +0xC (pad +0x12 left 0) */
static void put_ent(u8 *e, const Ent *s) {
    memset(e, 0, 0x14);
    w8(e, 0, s->flag);
    w8(e, 1, s->kind);
    w8(e, 2, s->sel);
    w8(e, 3, s->who);
    w16(e, 4, s->h4);
    w8(e, 7, s->b7);
    w32(e, 8, s->w8);
    w16(e, 0xC, (u16)s->x);
    w16(e, 0xE, (u16)s->y);
    w16(e, 0x10, (u16)s->z);
}

/* PS1-layout: the head of a record: +0 flag, +2 the entry's halfword +2, +4 its +4, +0xC its word +8 */
static void head(u8 *r, const Ent *s) {
    w8(r, 0, s->flag);
    w16(r, 2, (u32)s->sel | ((u32)s->who << 8));
    w16(r, 4, s->h4);
    w32(r, 0xC, s->w8);
}

/* PS1-layout: the pose: 16.16 words +0x1C..+0x24 and +0x34..+0x3C, the vector at +0x14 and +0x2C, halfwords +0x54..+0x60 */
static void pose(u8 *r, const Ent *s) {
    u8 v[8] = {0};

    /* PS1-layout: the vector, then the record's +0x1C..+0x24, +0x34..+0x3C, +0x2C, +0x14, +0x54..+0x60 */
    w16(v, 0, (u16)s->x);
    w16(v, 2, (u16)s->y);
    w16(v, 4, (u16)s->z);
    w32(r, 0x1C, (u32)s->x << 16);
    w32(r, 0x34, (u32)s->x << 16);
    w32(r, 0x20, (u32)s->y << 16);
    w32(r, 0x38, (u32)s->y << 16);
    w32(r, 0x24, (u32)s->z << 16);
    w32(r, 0x3C, (u32)s->z << 16);
    memcpy(r + 0x2C, v, 8);
    memcpy(r + 0x14, v, 8);
    w16(r, 0x54, 0);
    w16(r, 0x58, 0);
    w16(r, 0x5C, 0);
    w16(r, 0x60, 0);
    w16(r, 0x56, (u32)s->b7 << 4);
    w16(r, 0x5E, (u32)s->b7 << 4);
}

/* the bytes a record's fill writes (the rest of the record is compared as 0xA5 or the allocator's clears) */
static u8 mask_of(u32 kind, u32 o) {
    if (o < 6 || (o >= 0xC && o < 0x10))
        return o != 1; /* the head: +0, +2..+5, +0xC..+0xF */
    if (kind == 0x80 || kind == 0xE0)
        return (o >= 0x38 && o < 0x40) || (o >= 0x1C && o < 0x22);
    if (kind == 0xC0)
        return o >= 0x14 && o < 0x1C;
    return (o >= 0x14 && o < 0x40) || (o >= 0x54 && o < 0x62) || (kind == 0 && o >= 8 && o < 0xC);
}

static void expect(u8 *r, u32 kind, const Ent *s) {
    head(r, s);
    if (kind == 0) {
        w32(r, 8, 0);
        pose(r, s);
    } else if (kind == 0x80 || kind == 0xE0) {
        u8 v[8] = {0};

        w16(v, 0, (u16)s->x);
        w16(v, 2, (u16)s->y);
        w16(v, 4, (u16)s->z);
        memcpy(r + 0x38, v, 8); /* PS1-layout: +0x38 the vector, +0x1C..+0x20 its halfwords */
        w16(r, 0x1C, (u16)s->x);
        w16(r, 0x1E, (u16)s->y);
        w16(r, 0x20, (u16)s->z);
    } else if (kind == 0xC0) {
        u8 v[8] = {0};

        w16(v, 0, (u16)s->x);
        w16(v, 2, (u16)s->y);
        w16(v, 4, (u16)s->z);
        memcpy(r + 0x14, v, 8); /* PS1-layout: the vector at +0x14 */
    } else {
        pose(r, s);
    }
}

/* compares the bytes a fill writes, 0..0x62 of the record (the smallest pool's slot, 0x24 bytes, only to its size); 0 when equal */
static int cmp_rec(const char *what, u32 off, u32 size, u32 kind, const u8 *want) {
    u32 o, n = size < 0x62 ? size : 0x62;

    for (o = 0; o < n; o++)
        if (mask_of(kind, o) && ps1ram[off + o] != want[o]) {
            fprintf(stderr, "%s: record 0x%X kind 0x%X byte +0x%X is 0x%02X, want 0x%02X\n", what, off, kind, o, ps1ram[off + o], want[o]);
            return 1;
        }
    return 0;
}

static void row(const char *what, s32 place) {
    u8 want[0x62];
    u32 i, k, slot[NPOOL] = {0}, placed;

    for (k = 0; k < NPOOL; k++) {
        w32(ps1ram, POOL[k].word, 0);
        memset(ps1ram + POOL[k].base, 0xA5, POOL[k].size * 2);
    }
    w32(ps1ram, 0x0009883Cu, 0); /* Pool_take_small_effect's second bank */
    memset(ps1ram + PL0, 0xA5, 0x5F4 * 2);
    w32(ps1ram, PLACED, 0x00000001u);
    w16(ps1ram, STAGE, 0x0123);
    w32(ps1ram, STAGEW, 0x00456701u); /* byte 1, halfword 0x4567: not the stage, so selector 0x11 of kind 0x60 is skipped */
    for (i = 0; i < NLST; i++)
        put_ent(ps1ram + LIST + 0x14 * i, &LST[i]);
    memset(ps1ram + LIST + 0x14 * NLST, 0, 0x14);
    ps1ram[LIST + 0x14 * NLST] = 0xFF; /* the terminator's flag byte */

    Stage_spawn_entry_list(ps1ram + LIST, place);

    placed = 0x00000001u;
    for (i = 0; i < NLST; i++) {
        const Ent *s = &LST[i];
        u32 off, size;

        if (s->kind == 0) {
            off = s->who ? PL1 : PL0;
            size = 0x5F4;
            if (!place) {
                memset(want, 0xA5, sizeof(want));
                FT_CHECK(cmp_rec(what, off, size, 0, want) == 0); /* not placed: the record is untouched */
                continue;
            }
            placed |= (1u << 31) >> s->who;
        } else {
            for (k = 0; k < NPOOL && POOL[k].kind != s->kind; k++)
                ;
            if (k == NPOOL || (s->kind == 0x60 && s->sel == 0x11))
                continue; /* no pool, or the skipped entry */
            off = POOL[k].base + POOL[k].size * slot[k]++;
            size = POOL[k].size;
        }
        memset(want, 0xA5, sizeof(want));
        expect(want, s->kind, s);
        FT_CHECK(cmp_rec(what, off, size, s->kind, want) == 0);
    }
    {
        u32 w;

        memcpy(&w, ps1ram + PLACED, 4);
        FT_CHECK(w == placed); /* the placed players' bits, bit 0 kept */
    }
    /* the in-use words: one slot of each pool, two of kind 0x20's, none for the skipped entry */
    for (k = 0; k < NPOOL; k++) {
        u32 w;

        memcpy(&w, ps1ram + POOL[k].word, 4);
        FT_CHECK(w == (slot[k] == 2 ? 3u << 30 : slot[k] == 1 ? 1u << 31 : 0)); /* the first slots, bit 31 down */
    }
    FT_CHECK(slot[2] == 1); /* kind 0x60: the second entry only */
}

void functest_Stage_spawn_entry_list(void) {
    row("placed", 1);
    row("not placed", 0);
}
