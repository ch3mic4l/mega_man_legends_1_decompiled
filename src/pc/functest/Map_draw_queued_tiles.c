/* DATA-OK: synthetic GTE matrices, translations, queue words, record table and fog bytes; no game data. */
/* Equivalence test of `Map_draw_queued_tiles` (src/main/game_800203A8.c; FAKEMATCH(ps1-split) since m7-fp8promo1, FUNCTIONAL before), the drain of the deferred tile queue, modelled on its
 * asm (Map_draw_queued_tiles.s, 0x17C B). n = Map_tile_queue_count[0] is read once; for each queue word w = Map_tile_queue[i] (read fresh each pass): the
 * point (vx = (w >> 24) * 512 - 0x7F00, vz = ((w >> 16) & 0xFF) * 512 - 0x7F00, vy = -((w & 0x1F00) >> 1)) goes through
 * mvmva(sf 1, RT, V0, TR); the record is the node word of the HD2 record (w >> 2) & 0x1F (STAGE_HD2; A_TABLE + ((w << 1) & 0xF8)) when bit 7 of w is set, else STAGE_STG; MAC1..3
 * are kept; scratchpad 0x138 = Fog_depth_factors[((z < 0 ? z + 0x1FF : z) >> 9) & 0x1F] << 16 (z = MAC3); TR = scratchpad 0x1C;
 * Tile_draw_subdivided(rec[+0x18] + 8, &point, w & 0xFFFF); TR = scratchpad 0x30 (which the next pass's mvmva uses).
 * The model runs the GTE commands itself (independently of the C body) and records the whole register file expected at each call.
 * The callee double (FUNCTEST_DOUBLES "real") checks each call's order and arguments, the GTE registers and the fog word at the call,
 * then rewrites scratchpad 0x30, the next queue word and Map_tile_queue_count and leaves TR garbage: the C must read 0x30 and the queue after the
 * call, keep its own n and restore TR. Cases: n = 0, 1, 2, 7 and 128, both record routes, negative and positive depths (the
 * rounding toward zero), every fog index. The whole RAM and scratchpad image is compared after every case, with the far-store controls.
 * The asm leaves the SVECTOR pad unwritten, and so does the C on the PS1 (PS1_RESIDUE, FP8F-Q3); on the host that macro stores 0, which the
 * model's point carries and the callee double checks at every call (pos->pad). Hand mutant killed: `z / 0x200` as `z >> 9` in the C. */
#include "fullmem.h"
#include "ps1ptr.h"
#include "gte.h"
#include "psyq/libgte.h"

void Map_draw_queued_tiles(void);
void __real_Map_draw_queued_tiles(void);
void __real_Tile_draw_subdivided(u8 *src, SVECTOR *pos, u32 flags);
void pc_gte_get_regs(u32 *);
void pc_gte_set_regs(const u32 *);

#define A_N 0x9886Cu
#define A_QUEUE 0xBBE50u
#define A_FOGTAB 0xC0DC0u
#define A_TABLE 0x139F04u
#define A_STG 0x194000u
#define A_RECS 0x150000u /* 32 table records of 0x40 bytes */
#define A_DATA 0x160000u /* 33 tile data blocks of 0x100 bytes (the last one the STG's) */
#define MAXQ 128

static FmImg saved, want, got, control;
static u32 saved_regs[64], start_regs[64], final_regs[64], call_regs[MAXQ][64], actual[64];
static u32 q_first[MAXQ], q_later[MAXQ], call_fog[MAXQ], call_src[MAXQ], tr30[MAXQ][3];
static SVECTOR call_pos[MAXQ];
static unsigned n_q, calls, active, bad, neg_seen, pos_seen, route_seen[2], fog_seen;

static u32 rng_state = 0x221E0u;

static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void w32(u8 *p, u32 a, u32 v) {
    memcpy(p + a, &v, 4);
}

static u32 r32(const u8 *p, u32 a) {
    u32 v;
    memcpy(&v, p + a, 4);
    return v;
}

/* the queue word the C reads on pass k: the original for pass 0, the one the previous call wrote for the later ones */
static u32 word_at(unsigned k) {
    return k == 0 ? q_first[0] : q_later[k];
}

void Tile_draw_subdivided(u8 *src, SVECTOR *pos, u32 flags) {
    unsigned k = calls, j;

    if (!active) {
        __real_Tile_draw_subdivided(src, pos, flags);
        return;
    }
    calls++;
    if (k >= n_q) {
        bad++;
        return;
    }
    bad += src != ps1ram + call_src[k];
    bad += pos->vx != call_pos[k].vx || pos->vy != call_pos[k].vy || pos->vz != call_pos[k].vz || pos->pad != 0;
    bad += flags != (word_at(k) & 0xFFFFu);
    bad += r32(g_scratch, 0x138) != call_fog[k];
    pc_gte_get_regs(actual);
    bad += memcmp(actual, call_regs[k], sizeof(actual)) != 0;
    /* side effects the C must see after the call (or must not depend on) */
    for (j = 0; j < 3; j++) {
        w32(g_scratch, 0x30 + j * 4, tr30[k][j]);
        pc_gte_ctc2(5 + j, 0x5A5A0000u + j);
    }
    if (k + 1 < n_q)
        w32(ps1ram, A_QUEUE + (k + 1) * 4, q_later[k + 1]);
    w32(ps1ram, A_N, n_q + 9);
}

/* the asm's sequence for n_q words; fills the per-call expectations and the final image / registers */
static void model(void) {
    unsigned k, j;
    u32 w, rec, p;
    s32 z;

    pc_gte_set_regs(start_regs);
    for (k = 0; k < n_q; k++) {
        w = word_at(k);
        call_pos[k].vx = (s16)(((w >> 24) << 9) - 0x7F00u);
        call_pos[k].vz = (s16)((((w >> 16) & 0xFFu) << 9) - 0x7F00u);
        call_pos[k].vy = (s16)(0u - ((w & 0x1F00u) >> 1));
        call_pos[k].pad = 0;
        pc_gte_mtc2(0, (u16)call_pos[k].vx | ((u32)(u16)call_pos[k].vy << 16));
        pc_gte_mtc2(1, (u16)call_pos[k].vz);
        pc_gte_cmd(0x480012);
        route_seen[(w >> 7) & 1]++;
        rec = (w & 0x80u) ? r32(ps1ram, A_TABLE + ((w << 1) & 0xF8u)) : PS1_KSEG0_BASE | A_STG;
        p = r32(ps1ram, (rec & 0x1FFFFFu) + 0x18);
        call_src[k] = (p & 0x1FFFFFu) + 8;
        z = (s32)pc_gte_mfc2(27);
        if (z < 0)
            neg_seen += (z & 0x1FF) != 0;
        else
            pos_seen++;
        call_fog[k] = (u32)ps1ram[A_FOGTAB + (((z < 0 ? z + 0x1FF : z) >> 9) & 0x1F)] << 16;
        fog_seen |= 1u << (((z < 0 ? z + 0x1FF : z) >> 9) & 0x1F);
        for (j = 0; j < 3; j++)
            pc_gte_ctc2(5 + j, r32(g_scratch, 0x1C + j * 4));
        pc_gte_get_regs(call_regs[k]);
        for (j = 0; j < 3; j++)
            pc_gte_ctc2(5 + j, tr30[k][j]);
    }
    pc_gte_get_regs(final_regs);
    fm_save(&want);
    if (n_q > 0) {
        w32(want.scr, 0x138, call_fog[n_q - 1]);
        for (j = 0; j < 3; j++)
            w32(want.scr, 0x30 + j * 4, tr30[n_q - 1][j]);
        for (k = 1; k < n_q; k++)
            w32(want.ram, A_QUEUE + k * 4, q_later[k]);
        w32(want.ram, A_N, n_q + 9);
    }
}

static s32 srnd(u32 span) {
    return (s32)(rng() % (2 * span + 1)) - (s32)span;
}

/* one case of n words: fresh GTE state, translations, queue; the model, then the C; returns 1 when all matched */
static int run_case(unsigned n) {
    unsigned k, j;

    n_q = n;
    memset(start_regs, 0, sizeof(start_regs));
    pc_gte_set_regs(start_regs);
    for (j = 0; j < 5; j++)
        pc_gte_ctc2(j, (u32)(u16)srnd(0xC00) | ((u32)(u16)srnd(0xC00) << 16));
    for (j = 0; j < 3; j++) {
        pc_gte_ctc2(5 + j, (u32)srnd(0x8000));
        w32(g_scratch, 0x1C + j * 4, (u32)srnd(0x8000));
        w32(g_scratch, 0x30 + j * 4, (u32)srnd(0x8000));
    }
    pc_gte_get_regs(start_regs);
    for (k = 0; k < n; k++) {
        q_first[k] = rng();
        q_later[k] = rng();
        for (j = 0; j < 3; j++)
            tr30[k][j] = (u32)srnd(0x8000);
        w32(ps1ram, A_QUEUE + k * 4, q_first[k]);
    }
    if (n > 1) /* both routes on the first two words */
        q_first[0] |= 0x80u, w32(ps1ram, A_QUEUE, q_first[0]), q_later[1] &= ~0x80u;
    w32(ps1ram, A_N, n);
    model();
    pc_gte_set_regs(start_regs);
    calls = 0;
    bad = 0;
    active = 1;
    __real_Map_draw_queued_tiles();
    active = 0;
    fm_save(&got);
    pc_gte_get_regs(actual);
    return bad == 0 && calls == n && fm_equal(&want, &got) && memcmp(actual, final_regs, sizeof(actual)) == 0;
}

void functest_Map_draw_queued_tiles(void) {
    static const unsigned counts[] = {0, 1, 2, 7, MAXQ};
    unsigned c, k, j;

    fm_save(&saved);
    pc_gte_get_regs(saved_regs);
    fm_pattern();
    for (k = 0; k < 32; k++)
        ps1ram[A_FOGTAB + k] = (u8)(k * 7 + 3);
    for (k = 0; k < 32; k++) { /* table slot k (byte offset k * 8) -> record k -> data block k */
        w32(ps1ram, A_TABLE + k * 8, PS1_KSEG0_BASE | (A_RECS + k * 0x40));
        w32(ps1ram, A_RECS + k * 0x40 + 0x18, PS1_KSEG0_BASE | (A_DATA + k * 0x100));
    }
    w32(ps1ram, A_STG + 0x18, PS1_KSEG0_BASE | (A_DATA + 32 * 0x100));
    for (c = 0; c < 40; c++)
        FT_CHECK(run_case(counts[c % 5]));
    FT_CHECK(route_seen[0] > 0 && route_seen[1] > 0 && neg_seen > 0 && pos_seen > 0 && fog_seen == 0xFFFFFFFFu);
    /* n = 0: no call, no store (whole image), registers as the case set them */
    FT_CHECK(run_case(0));
    FT_CHECK(calls == 0 && memcmp(actual, start_regs, sizeof(actual)) == 0);
    /* a one-word case with a negative depth that is not a multiple of 512: a floor division would pick the next lower fog byte */
    for (c = 0; c < 200; c++) {
        FT_CHECK(run_case(1));
        if ((s32)call_regs[0][27] < 0 && (call_regs[0][27] & 0x1FF) != 0)
            break;
    }
    FT_CHECK(c < 200);
    j = ((u32)((s32)call_regs[0][27] >> 9)) & 0x1F; /* the floor index */
    FT_CHECK(call_fog[0] != (u32)ps1ram[A_FOGTAB + j] << 16);
    /* the far-store controls of the last whole-image compare */
    fm_copy(&control, &got);
    {
        unsigned runs = 0;
        FT_CHECK(fm_far_controls(&want, &got, &control, &runs) == 2 && runs == 2);
    }
    FT_CHECK(fm_cmp("Map_draw_queued_tiles", "C", &want, &got) == 0);
    fm_load(&saved);
    pc_gte_set_regs(saved_regs);
}
