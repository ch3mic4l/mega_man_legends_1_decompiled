/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and masks derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_fx_spawn_radial_burst` of the st0e overlay (src/ovl/st0e/switches_and_objects.c; the C symbol of the PC build is st0e__Stg_fx_spawn_radial_burst): the ring of sparks.
 * The expectation comes from the original asm, read instruction by instruction (Stg_fx_spawn_radial_burst.s of the matching build's split, 520 bytes). Arguments: a0 kind (s7), a1 idx (s4), a2 count (s6),
 * a3 pos (s5, three halfwords).
 *   - s2 = rand() & 0xFFF (the angle); t0 = 0x1000 / count (signed division, the asm traps when count is 0 or for the overflow case), kept in the frame; s3 = 0; when count <= 0 the loop does not run;
 *   - the pass: s0 = Pool_take_small_effect() (the 64-record pool of 0x48 bytes at Pool_class80_records, the in-use bits Pool_class80_in_use[0..1]); when it is 0 the pass jumps to the end (the angle step below, no store, no extra rand);
 *     else byte 0 = 1, byte 2 = 0x11, byte 3 = kind, byte 0xC = idx, word 0x18 = 0x2E808080, halfwords 0x1C / 0x1E / 0x20 = pos[0..2];
 *     kind 0: s1 = St0e_spark_burst_kind_0_rows + idx * 0x10, word 0x14 = lw 8(s1), byte 0x22 = lbu 0xC(s1), byte 0x23 = lbu 0xD(s1);
 *     else: s1 = St0e_spark_burst_nonzero_kind_rows + idx * 0x14, words 0x34 / 0x38 / 0x3C = lw 8 / 0xC / 0x10 (s1);
 *     then halfword 0x28 = (rsin(angle) * lh 0(s1)) >> 12 (arithmetic, of the low 32 bits), halfword 0x2C = (rcos(angle) * lh 0(s1)) >> 12, halfword 0x2A = lhu 2(s1), 0x2E = lhu 4(s1), 0x24 = lhu 6(s1);
 *   - the end of the pass: s3++, angle += t0 + (rand() & 0x3F); the loop goes on while s3 < count.
 * The allocator (Pool_take_small_effect, asm read too) takes the first clear bit, bank 0 bit 31 first, sets it and stores 0 at halfword 2, words 4, 8, 0xC and 0x10, then byte 6 = 3.
 *
 * Expectations. (1) By construction (neither the C nor the model): the number of records taken is min(count, free slots) for count >= 1 (none below), they are the first free slots in order, the bits
 * of exactly those are set, and for each taken record the constants, the position copies and the row copies of the table are exact; the pool's other bytes keep their pattern. (2) `model()`: the asm
 * on a shadow of the image, the real rsin / rcos, a second generator seeded alike, the draws in the asm's order; after the call the whole of ps1ram, the scratchpad and the next 8 draws of the
 * generator (pins the number of draws) must equal the model's. Model-only controls (each must differ from the asm model on at least three cases): the kind test inverted, the 0x10-byte stride used
 * for the other table, sin and cos swapped, the step 0x1000 / (count + 1), the rand drawn only for a pass with a record, kind and idx stored swapped, the speed read unsigned, the shift 11, pos[0]
 * and pos[2] swapped, +0x24 from the row's +4, +0x34 from the row's +0xC, the first angle masked to 11 bits (rand & 0x7FF), the step's random part & 0x7F.
 * (3) By construction, byte by byte, the record's +0x26..+0x47 around f28 / f2C / f38 (check_bytes). (4) count 0 (zero_case): the asm traps after one draw, the
 * PC build stops through PC_HOOK(break_trap) with `break 0, 7`, no store. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "kernel.h"
#include "psyq/libgte.h"

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0e__Stg_fx_spawn_radial_burst(s32 kind, s32 idx, s32 count, void *pos);

#define POOL_OFF 0x000A3B40u /* Pool_class80_records: 64 records of 0x48 bytes */
#define BITS_OFF 0x00098838u /* Pool_class80_in_use: two in-use words */
#define TA_OFF 0x00110B3Cu   /* St0e_spark_burst_kind_0_rows: rows of 0x10 */
#define TB_OFF 0x00110BDCu   /* St0e_spark_burst_nonzero_kind_rows: rows of 0x14 */
#define POS_OFF 0x001F0000u
#define REC 0x48u
#define NREC 64u
#define NIDX 10 /* rows 0..9 of the 0x10-byte table end at 0x110BDC, where the other begins */
#define TAIL 8
#define NFLAW 13

static u8 keep_ram[PS1_RAM_SIZE], pat_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u16 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void wr16(u8 *p, u16 v) { memcpy(p, &v, 2); }

/* the asm of Pool_take_small_effect on the image `img` (the whole of ps1ram); returns the record's offset in the image or 0 */
static u32 asm_alloc(u8 *img) {
    u32 bank, i;

    for (bank = 0; bank < 2; bank++)
        for (i = 0; i < 32; i++) {
            u32 w = rd32(img + BITS_OFF + bank * 4);

            if ((int)(w << i) >= 0) {
                u32 off = POOL_OFF + (i + (bank << 5)) * REC;

                wr32(img + BITS_OFF + bank * 4, w | ((1u << 31) >> i));
                wr16(img + off + 2, 0);
                wr32(img + off + 4, 0);
                wr32(img + off + 0xC, 0);
                wr32(img + off + 8, 0);
                img[off + 6] = 3;
                wr32(img + off + 0x10, 0);
                return off;
            }
        }
    return 0;
}

/* the asm on the image; flaw 0 is the asm, 1.. the model-only controls */
static void sp_model(u8 *img, s32 kind, s32 idx, s32 count, const u8 *pos, unsigned flaw) {
    s32 angle = (s32)((u32)psyq_rand() & (flaw == 12 ? 0x7FFu : 0xFFFu));
    s32 step = 0x1000 / (flaw == 4 ? count + 1 : count);
    s32 i;

    for (i = 0; i < count; i++) {
        u32 off = asm_alloc(img);

        if (off != 0) {
            u8 *e = img + off;
            int use_b = flaw == 1 ? kind == 0 : kind != 0;
            u32 stride_a = flaw == 2 ? 0x14u : 0x10u, stride_b = flaw == 2 ? 0x10u : 0x14u;
            const u8 *row = use_b ? img + TB_OFF + (u32)idx * stride_b : img + TA_OFF + (u32)idx * stride_a;
            s32 sn, cs, sp;

            /* PS1-layout: the effect record's bytes 0, 2, 3, 0xC, words 0x14, 0x18, 0x34, 0x38, 0x3C, halfwords 0x1C..0x20, 0x24, 0x28..0x2E, bytes 0x22, 0x23, and the table row's +2..+0x10 */
            e[0] = 1;
            e[2] = 0x11;
            e[3] = (u8)(flaw == 6 ? idx : kind);
            e[0xC] = (u8)(flaw == 6 ? kind : idx);
            wr32(e + 0x18, 0x2E808080u);
            wr16(e + 0x1C, rd16(pos + (flaw == 9 ? 4 : 0)));
            wr16(e + 0x1E, rd16(pos + 2));
            wr16(e + 0x20, rd16(pos + (flaw == 9 ? 0 : 4)));
            if (use_b) {
                /* PS1-layout: the record's words +0x34, +0x38, +0x3C from the row's +8, +0xC, +0x10 */
                wr32(e + 0x34, rd32(row + (flaw == 11 ? 0xC : 8)));
                wr32(e + 0x38, rd32(row + 0xC));
                wr32(e + 0x3C, rd32(row + 0x10));
            } else {
                /* PS1-layout: the record's word +0x14, bytes +0x22, +0x23 from the row's +8, +0xC, +0xD */
                wr32(e + 0x14, rd32(row + 8));
                e[0x22] = row[0xC];
                e[0x23] = row[0xD];
            }
            sp = flaw == 7 ? (s32)rd16(row) : (s32)(s16)rd16(row);
            sn = rsin(angle);
            cs = rcos(angle);
            if (flaw == 3) {
                s32 t = sn;

                sn = cs;
                cs = t;
            }
            /* PS1-layout: the speeds +0x28, +0x2C, the row halfwords +2, +4, +6 to +0x2A, +0x2E, +0x24 */
            wr16(e + 0x28, (u16)((sn * sp) >> (flaw == 8 ? 11 : 12)));
            wr16(e + 0x2C, (u16)((cs * sp) >> (flaw == 8 ? 11 : 12)));
            wr16(e + 0x2A, rd16(row + 2));
            wr16(e + 0x2E, rd16(row + 4));
            wr16(e + 0x24, rd16(row + (flaw == 10 ? 4 : 6)));
        }
        if (flaw != 5 || off != 0)
            angle += step + (s32)((u32)psyq_rand() & (flaw == 13 ? 0x7Fu : 0x3Fu));
    }
}

/* the model's image and the next TAIL draws of the generator, from the given seed */
static void model_run(u8 *img, int tail[TAIL], u32 seed, s32 kind, s32 idx, s32 count, const u8 *pos, unsigned flaw) {
    unsigned k;

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    psyq_srand(seed);
    sp_model(img, kind, idx, count, pos, flaw);
    for (k = 0; k < TAIL; k++)
        tail[k] = psyq_rand();
}

static void fill_pat(u32 seed) {
    u32 k, s = seed * 2654435761u + 12345u;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < 0xA0 + NIDX * 0x14 + 0x20; k++) { /* the tables */
        s = s * 1664525u + 1013904223u;
        ps1ram[TA_OFF + k] = (u8)(s >> 16);
    }
}

/* by construction, byte by byte around f28 / f2C (+0x26..+0x2F) and f38 (+0x30..+0x47) of one taken record `e` (`pre`: its bytes before the call, `row`: its table row).
 * Kept: +0x26/+0x27 and +0x30..+0x33 (no store), +0x34..+0x3F for kind 0, +0x40..+0x47 always; +0x2A/+0x2B and +0x2E/+0x2F are the row's bytes +2/+3 and +4/+5
 * (the high halves of the words f28 / f2C); kind != 0: +0x38..+0x3F are the row's bytes +0xC..+0x13 in order (f38.x, .y, .z, .w low byte first). Returns the bad bytes. */
static u32 check_bytes(const u8 *e, const u8 *pre, const u8 *row, s32 kind) {
    u32 k, bad = 0;

    /* PS1-layout: the record's bytes +0x26..+0x47, the row's bytes +2..+5 and +0xC..+0x13 */
    bad += e[0x26] != pre[0x26];
    bad += e[0x27] != pre[0x27];
    bad += e[0x2A] != row[2];
    bad += e[0x2B] != row[3];
    bad += e[0x2E] != row[4];
    bad += e[0x2F] != row[5];
    for (k = 0x30; k < 0x34; k++)
        bad += e[k] != pre[k];
    for (k = 0x34; k < 0x40; k++)
        bad += kind != 0 ? (k >= 0x38 && e[k] != row[0xC + (k - 0x38)]) : e[k] != pre[k];
    for (k = 0x40; k < REC; k++)
        bad += e[k] != pre[k];
    return bad;
}

static int run_case(const char *what, u32 seed, s32 kind, s32 idx, s32 count, u32 b0, u32 b1, const u16 posv[3], unsigned seen[NFLAW + 1]) {
    static u8 alt_ram[PS1_RAM_SIZE];
    u32 k, free_slots = 0, taken = 0;
    int tail_model[TAIL], tail_got[TAIL], tail_alt[TAIL], ok = 1;
    unsigned f;

    fill_pat(seed);
    wr32(ps1ram + BITS_OFF, b0);
    wr32(ps1ram + BITS_OFF + 4, b1);
    for (k = 0; k < 3; k++)
        wr16(ps1ram + POS_OFF + 2 * k, posv[k]);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < 64; k++)
        if (!(((k < 32 ? b0 : b1) >> (31 - (k & 31))) & 1))
            free_slots++;

    model_run(exp_ram, tail_model, seed, kind, idx, count, keep_ram + POS_OFF, 0);

    psyq_srand(seed);
    st0e__Stg_fx_spawn_radial_burst(kind, idx, count, ps1ram + POS_OFF);
    for (k = 0; k < TAIL; k++)
        tail_got[k] = psyq_rand();

    if (memcmp(tail_got, tail_model, sizeof tail_got) != 0) {
        fprintf(stderr, "st0e Stg_fx_spawn_radial_burst (%s, seed %u): the generator's state after the call differs (next draw 0x%X, want 0x%X)\n", what, seed, (unsigned)tail_got[0], (unsigned)tail_model[0]);
        ok = 0;
    }
    if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != exp_ram[k]) {
                fprintf(stderr, "st0e Stg_fx_spawn_radial_burst (%s, seed %u, kind %d idx %d count %d): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, kind, idx, count, k, ps1ram[k], exp_ram[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st0e Stg_fx_spawn_radial_burst (%s): a scratchpad store\n", what);
        ok = 0;
    }

    /* (1) by construction, on the C's result */
    if (count >= 1) {
        u32 want = count < (s32)free_slots ? (u32)count : free_slots, nb = 0;
        u32 want0 = b0, want1 = b1;

        for (k = 0; k < 64 && taken < want; k++) {
            u32 w = k < 32 ? b0 : b1;

            if (!((w >> (31 - (k & 31))) & 1)) {
                const u8 *e = ps1ram + POOL_OFF + k * REC;
                const u8 *row = kind != 0 ? ps1ram + TB_OFF + (u32)idx * 0x14u : ps1ram + TA_OFF + (u32)idx * 0x10u;

                if (k < 32)
                    want0 |= (1u << 31) >> k;
                else
                    want1 |= (1u << 31) >> (k - 32);
                /* PS1-layout: the record's bytes and words as in the model above, the row's +2..+0x10 */
                if (e[0] != 1 || e[2] != 0x11 || e[3] != (u8)kind || e[0xC] != (u8)idx || rd32(e + 0x18) != 0x2E808080u || rd16(e + 0x1C) != posv[0] || rd16(e + 0x1E) != posv[1] ||
                    rd16(e + 0x20) != posv[2] || rd16(e + 0x2A) != rd16(row + 2) || rd16(e + 0x2E) != rd16(row + 4) || rd16(e + 0x24) != rd16(row + 6) || e[6] != 3)
                    nb++;
                if (kind != 0 ? (rd32(e + 0x34) != rd32(row + 8) || rd32(e + 0x38) != rd32(row + 0xC) || rd32(e + 0x3C) != rd32(row + 0x10))
                              : (rd32(e + 0x14) != rd32(row + 8) || e[0x22] != row[0xC] || e[0x23] != row[0xD]))
                    nb++;
                nb += check_bytes(e, keep_ram + POOL_OFF + k * REC, row, kind);
                taken++;
            }
        }
        if (taken != want || nb != 0 || rd32(ps1ram + BITS_OFF) != want0 || rd32(ps1ram + BITS_OFF + 4) != want1) {
            fprintf(stderr, "st0e Stg_fx_spawn_radial_burst (%s, seed %u): by construction: taken %u want %u, %u bad record(s), bits %08X %08X want %08X %08X\n", what, seed, taken, want, nb,
                    rd32(ps1ram + BITS_OFF), rd32(ps1ram + BITS_OFF + 4), want0, want1);
            ok = 0;
        }
    }

    if (seen && count >= 1)
        for (f = 1; f <= NFLAW; f++) {
            model_run(alt_ram, tail_alt, seed, kind, idx, count, keep_ram + POS_OFF, f);
            if (memcmp(alt_ram, exp_ram, PS1_RAM_SIZE) != 0 || memcmp(tail_alt, tail_model, sizeof tail_alt) != 0)
                seen[f]++;
        }
    return ok;
}

static jmp_buf zero_jb;
static char zero_msg[320];
static void zero_on_fatal(const char *msg) {
    snprintf(zero_msg, sizeof zero_msg, "%s", msg);
    longjmp(zero_jb, 1);
}

/* count 0: the asm draws the first angle (one rand()), then its `div` by zero traps (`break 7`) before any record or store. The PC build stops through ps1_fatal
 * (PC_HOOK(break_trap)); the test catches the stop with the fatal hook and checks: it stopped, the message names `break 0, 7`, exactly one draw was taken (the next
 * draw is the seed's second), ps1ram and the scratchpad are unchanged, and the hook is restored. */
static __attribute__((noinline)) int call_zero(s32 kind, s32 idx, int *hook_restored) {
    Ps1FatalHook old = ps1_set_fatal_hook(zero_on_fatal);
    volatile int stopped = 0;

    if (setjmp(zero_jb) == 0)
        st0e__Stg_fx_spawn_radial_burst(kind, idx, 0, ps1ram + POS_OFF);
    else
        stopped = 1;
    ps1_set_fatal_hook(old);
    *hook_restored = ps1_fatal_hook() == old;
    return stopped;
}

static int zero_case(u32 seed, s32 kind, s32 idx, u32 b0, u32 b1) {
    int stopped, restored, second, got;
    int ok = 1;

    fill_pat(seed);
    wr32(ps1ram + BITS_OFF, b0);
    wr32(ps1ram + BITS_OFF + 4, b1);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    psyq_srand(seed);
    (void)psyq_rand();
    second = psyq_rand();

    zero_msg[0] = 0;
    psyq_srand(seed);
    stopped = call_zero(kind, idx, &restored);
    got = psyq_rand();

    if (!stopped || strstr(zero_msg, "break 0, 7") == NULL) {
        fprintf(stderr, "st0e Stg_fx_spawn_radial_burst (count 0, seed %u): stopped %d, message \"%s\" (want a stop naming break 0, 7)\n", seed, stopped, zero_msg);
        ok = 0;
    }
    if (got != second) {
        fprintf(stderr, "st0e Stg_fx_spawn_radial_burst (count 0, seed %u): the next draw is 0x%X, want 0x%X (one draw before the trap)\n", seed, (unsigned)got, (unsigned)second);
        ok = 0;
    }
    if (memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, keep_scr, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st0e Stg_fx_spawn_radial_burst (count 0, seed %u): a store before the trap\n", seed);
        ok = 0;
    }
    if (!restored)
        ok = 0;
    return ok;
}

void functest_st0e_Stg_fx_spawn_radial_burst(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x3C6EF372u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < 1500; i++) {
        static const u16 posv0[3] = {0x1234, 0x8001, 0xFFFE};
        u16 posv[3];
        s32 kind, idx, count;
        u32 b0, b1, seed;
        char name[32];

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        seed = NEXT();
        kind = (NEXT() & 1u) ? 0 : (s32)(1u + NEXT() % 255u);
        idx = (s32)(NEXT() % NIDX);
        count = (s32)(1u + NEXT() % 12u);
        if (NEXT() % 40u == 0)
            count = -(s32)(1u + NEXT() % 4u); /* no pass, one rand() drawn */
        else if (NEXT() % 16u == 0)
            count = (s32)(24u + NEXT() % 20u); /* more than the pool can give */
        switch (NEXT() % 4u) {
        case 0: b0 = b1 = 0; break;
        case 1: b0 = b1 = 0xFFFFFFFFu; b1 = 0xFFFFFFFEu ^ (NEXT() & 0xFu); break;
        case 2: b0 = NEXT(); b1 = NEXT(); break;
        default: b0 = 0xFFFFFFFFu ^ (NEXT() & 0xFFu); b1 = NEXT() & 0xFFFF0000u; break;
        }
        for (k = 0; k < 3; k++)
            posv[k] = (u16)NEXT();
        if (i == 0)
            memcpy(posv, posv0, sizeof posv);
#undef NEXT
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, seed, kind, idx, count, b0, b1, posv, seen));
    }
    for (i = 0; i < 8; i++) /* count 0 with free and full pools, both kinds */
        FT_CHECK(zero_case(0x51ED270Bu + i * 7919u, (i & 1) ? 0 : (s32)(1 + i), (s32)(i % NIDX), (i & 2) ? 0xFFFFFFFFu : 0, (i & 4) ? 0xFFFFFFFFu : 0));
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st0e Stg_fx_spawn_radial_burst: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
