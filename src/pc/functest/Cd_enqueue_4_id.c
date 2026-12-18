/* Equivalence test of `Cd_enqueue_4_id` (src/main/game_80017618.c; MATCHING since m7-incview1, kept by m7-incview1fix r1 as the targeted
 * check of the promoted writer: the CdRequest fields, the three CdChunkRange words and the tail advance), modelled on its asm
 * (Cd_enqueue_4_id.s, 0xBC B),
 * in the asm's order of accesses:
 *
 *   1. node = Cd_request_tail; sel = (id >> 28) & 3; idx = (id << 4) >> 20; rec = id & 0xFFFF;
 *   2. Cd_current_chunk_range = id; node[0] = 4;
 *   3. node[1] = ((u32 *)Cd_chunk_file_tables[sel])[idx];
 *   4. recs = ((u32 *)Cd_chunk_record_tables[sel])[idx]; node[2] = recs[rec * 2]; node[3] = recs[rec * 2 + 1] | (id & 0x40000000)
 *      (the second record word is loaded after the store of node[2]);
 *   5. cur = Cd_cur_request, loaded after the store of node[3]: D_800989BC = cur[2]; Cd_request_tail = node + 4; D_800989C0 = cur[3].
 *
 * The model runs on a copy of the whole PS1 RAM image, the C on the real one; the two images must be byte-identical after every case.
 * Cases: random ids (every sel, the flag bit 30 and the unused bit 31 both ways, idx and rec over their full ranges), the tail and the
 * current request anywhere in Cd_request_queue, cur == node (the cur words read are the freshly written node[2] / node[3]) and a
 * record array that starts at node itself (node[2] / node[3] read back node[0] / node[1] just written). All 16 entries of both tables
 * are filled with distinct valid arrays, so a lost `& 3` or a wrong index reads a decoy instead of faulting. Negative control: a model
 * without the flag OR must differ on a case with bit 30 set. Hand mutant killed: the `| flag` dropped from node[3] in the C. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void __real_Cd_enqueue_4_id(u32 id);

#define A_TAIL 0x989A4u
#define A_CUR 0x98A84u
#define A_QUEUE 0xA3A40u /* 16 records of 16 bytes */
#define A_F9C 0x88F9Cu
#define A_EF8 0x88EF8u
#define A_B8 0x989B8u
#define A_BC 0x989BCu
#define A_C0 0x989C0u
#define A_IDX 0xC0000u /* 16 arrays of 0x1000 index words */
#define A_PTR 0x100000u /* 16 arrays of 0x1000 record-array addresses */
#define A_REC 0x140000u /* record arrays: base below 0x180000, up to 0x10000 records of 8 bytes, so every read stays below 0x200000 */

static u8 model[PS1_RAM_SIZE];
static u8 saved[PS1_RAM_SIZE];

static u32 rng_state = 0xC4E4u;
static int model_oob; /* a model access outside the 2 MiB image: a fixture bug (the C would read past ps1ram) */

static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd(const u8 *m, u32 a) {
    u32 v;

    if ((a & 0x1FFFFFFFu) > PS1_RAM_SIZE - 4)
        model_oob = 1;
    memcpy(&v, m + (a & 0x1FFFFFu), 4);
    return v;
}

static void wr(u8 *m, u32 a, u32 v) {
    if ((a & 0x1FFFFFFFu) > PS1_RAM_SIZE - 4)
        model_oob = 1;
    memcpy(m + (a & 0x1FFFFFu), &v, 4);
}

static void model_enqueue(u8 *m, u32 id, int with_flag) {
    u32 node = rd(m, A_TAIL);
    u32 sel = (id >> 28) & 3;
    u32 idx = (id << 4) >> 20;
    u32 rec = id & 0xFFFF;
    u32 recs, cur;

    wr(m, A_B8, id);
    wr(m, node, 4);
    wr(m, node + 4, rd(m, rd(m, A_F9C + sel * 4) + idx * 4));
    recs = rd(m, rd(m, A_EF8 + sel * 4) + idx * 4);
    wr(m, node + 8, rd(m, recs + rec * 8));
    wr(m, node + 12, rd(m, recs + rec * 8 + 4) | (with_flag ? (id & 0x40000000u) : 0));
    cur = rd(m, A_CUR);
    wr(m, A_BC, rd(m, cur + 8));
    wr(m, A_TAIL, node + 16);
    wr(m, A_C0, rd(m, cur + 12));
}

/* fill the tables and the arrays they lead to with random contents (valid addresses everywhere a lost mask could look) */
static void fill_fixture(void) {
    u32 k, i;

    for (i = A_IDX; i < PS1_RAM_SIZE; i += 4)
        wr(ps1ram, i, rng());
    for (k = 0; k < 16; k++) {
        wr(ps1ram, A_F9C + k * 4, PS1_KSEG0_BASE | (A_IDX + k * 0x4000u));
        wr(ps1ram, A_EF8 + k * 4, PS1_KSEG0_BASE | (A_PTR + k * 0x4000u));
    }
    for (i = 0; i < 0x10000u; i++) /* every record-array address: base 8-aligned in A_REC..A_REC+0x40000 (+ 0x7FFFC at most: below 0x200000) */
        wr(ps1ram, A_PTR + i * 4, PS1_KSEG0_BASE | (A_REC + (rng() & 0x3FFF8u)));
    for (i = 0; i < 16 * 4; i++)
        wr(ps1ram, A_QUEUE + i * 4, rng());
    wr(ps1ram, A_B8, rng());
    wr(ps1ram, A_BC, rng());
    wr(ps1ram, A_C0, rng());
}

static u32 queue_entry(u32 j) {
    return PS1_KSEG0_BASE | (A_QUEUE + (j & 15) * 16);
}

/* one case: id, tail and cur set, model on a copy, C on ps1ram, whole image compared */
static int run_case(u32 id, u32 tail, u32 cur) {
    wr(ps1ram, A_TAIL, tail);
    wr(ps1ram, A_CUR, cur);
    memcpy(model, ps1ram, sizeof(model));
    model_enqueue(model, id, 1);
    __real_Cd_enqueue_4_id(id);
    return memcmp(model, ps1ram, sizeof(model)) == 0;
}

void functest_Cd_enqueue_4_id(void) {
    u32 c, id, tail, sel, idx;
    int bad = 0;

    memcpy(saved, ps1ram, sizeof(saved));
    fill_fixture();
    for (c = 0; c < 160; c++) {
        id = rng();
        if (c < 8) /* every sel with the flag both ways */
            id = (id & 0x8FFFFFFFu) | ((c & 3) << 28) | ((c & 4) ? 0x40000000u : 0);
        if (c == 8)
            id = 0xFFFFFFFFu; /* idx 0xFFF, rec 0xFFFF */
        if (c == 9)
            id = 0x00000000u;
        tail = queue_entry(rng() & 15);
        bad += !run_case(id, tail, (c % 5 == 0) ? tail : queue_entry(rng()));
    }
    FT_CHECK(bad == 0);
    /* a record array that starts at the node itself: node[2] / node[3] read back node[0] (4) / node[1] */
    for (c = 0; c < 8; c++) {
        id = (rng() & 0xC0000000u) | (c & 3) << 28 | (rng() & 0x0FFF0000u); /* rec 0 */
        tail = queue_entry(rng() & 15);
        sel = (id >> 28) & 3;
        idx = (id << 4) >> 20;
        wr(ps1ram, A_PTR + sel * 0x4000u + idx * 4, tail);
        FT_CHECK(run_case(id, tail, (c & 1) ? tail : queue_entry(rng())));
        FT_CHECK(rd(ps1ram, tail + 8) == 4);
        FT_CHECK(rd(ps1ram, tail + 12) == (rd(ps1ram, tail + 4) | (id & 0x40000000u)));
        FT_CHECK(rd(ps1ram, A_TAIL) == tail + 16);
    }
    /* negative control: a model without the flag differs on a flagged id */
    id = 0x5ABC1234u; /* sel 1, idx 0xABC, rec 0x1234, bit 30 set */
    tail = rd(ps1ram, A_PTR + 1 * 0x4000u + 0xABCu * 4) + 0x1234u * 8 + 4; /* the second record word: bit 30 clear */
    wr(ps1ram, tail, rd(ps1ram, tail) & ~0x40000000u);
    wr(ps1ram, A_TAIL, queue_entry(3));
    wr(ps1ram, A_CUR, queue_entry(9));
    memcpy(model, ps1ram, sizeof(model));
    model_enqueue(model, id, 0);
    __real_Cd_enqueue_4_id(id);
    FT_CHECK(memcmp(model, ps1ram, sizeof(model)) != 0);
    FT_CHECK(model_oob == 0);
    memcpy(ps1ram, saved, sizeof(saved));
}
