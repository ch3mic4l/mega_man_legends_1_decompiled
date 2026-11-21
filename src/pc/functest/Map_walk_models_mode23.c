/* DATA-OK: synthetic records, addresses and boundary depths, not game data.
 * Independent model of Map_walk_models_mode23.s. A 64-word bitmap selects 2048
 * twelve-byte records, most-significant bit first, except record zero.
 * Each nonempty bitmap word is cleared before any callback. The two vector
 * words go to scratchpad 0x140/144 and MVMVA(sf=1, RT, V0, TR, lm=0).
 * Signed MAC3 >> (scale & 31) selects model words at 0x18/1C/20;
 * a zero pad halfword selects the second bank, twelve bytes later.
 * The selected word's bit 31 chooses one of two typed callbacks, with its
 * low 24 bits and the shifted depth as arguments. The model indexes bits
 * directly and uses rendtest's closed-form GTE, never the production entry.
 * Compare the complete RAM, scratchpad and GTE images, and every call's
 * arguments, cleared bitmap and vector/GTE inputs. The callbacks overwrite
 * the current bitmap word to distinguish the asm's cached scan word.
 */
#include "rendtest.h"
#include "r4.h"

#ifndef MODEL_WALK_TARGET
#define MODEL_WALK_TARGET Map_walk_models_mode23
#define MODEL_WALK_TEST functest_Map_walk_models_mode23
#endif
void MODEL_WALK_TARGET(void *block, s32 mode);

#define BITMAP 0x150000u
#define RECORDS 0x151000u
#define MODELS 0x158000u
#define TABLE 0x89890u
#define NREC 2048u
#define NWORD 64u

typedef struct {
    u32 data, which, group, vector[2], bits[NWORD], gte[64];
    s32 depth;
} Call;
static Call calls[NREC];
static u32 ncalls, next_call;
static u8 saved_ram[PS1_RAM_SIZE], wanted_ram[PS1_RAM_SIZE];
static u8 saved_sp[PS1_SCRATCH_SIZE], wanted_sp[PS1_SCRATCH_SIZE];
static u32 saved_gte[64], wanted_gte[64];
static u32 seed = 0x267AC001u;

static u32 random_word(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed;
}
static u32 rd(const u8 *p, u32 at) {
    u32 v;
    memcpy(&v, p + at, 4);
    return v;
}
static void wr(u8 *p, u32 at, u32 v) {
    memcpy(p + at, &v, 4);
}
static s32 sar(s32 v, u32 count) {
    int64_t divisor = (int64_t)1 << (count & 31);
    return (s32)(v < 0 ? -((-(int64_t)v + divisor - 1) / divisor) : v / divisor);
}

static void callback(u8 *data, s32 depth, u32 which) {
    Call *c;
    u32 gte[64];
    FT_CHECK(next_call < ncalls);
    if (next_call >= ncalls) return;
    c = &calls[next_call++];
    FT_CHECK(data == ps1ram + c->data);
    FT_CHECK(depth == c->depth);
    FT_CHECK(which == c->which);
    FT_CHECK(memcmp(ps1ram + BITMAP, c->bits, sizeof(c->bits)) == 0);
    FT_CHECK(memcmp(g_scratch + 0x140, c->vector, sizeof(c->vector)) == 0);
    pc_gte_get_regs(gte);
    FT_CHECK(memcmp(gte, c->gte, sizeof(gte)) == 0);
    wr(ps1ram, BITMAP + c->group * 4, 0xFFFFFFFFu);
}
static void first(u8 *data, s32 depth) { callback(data, depth, 0); }
static void second(u8 *data, s32 depth) { callback(data, depth, 1); }
static void unused(u8 *data, s32 depth) { (void)data; (void)depth; FT_CHECK(0); }
static const Ps1FnEntry entries[] = {
    {(PS1_KSEG0_BASE | 0x026700u), (void (*)(void))first},
    {(PS1_KSEG0_BASE | 0x026704u), (void (*)(void))second},
    {(PS1_KSEG0_BASE | 0x026708u), (void (*)(void))unused},
};
static const char *const names[] = {"first", "second", "unused"};
static const Ps1FnTable table = {entries, names, 3, NULL, 0};

static void model(void) {
    RtSpec spec;
    u32 index, group, initial[NWORD];
    memcpy(wanted_ram, ps1ram, sizeof(wanted_ram));
    memcpy(wanted_sp, g_scratch, sizeof(wanted_sp));
    pc_gte_get_regs(wanted_gte);
    rt_sp_load(&spec, wanted_gte);
    for (group = 0; group < NWORD; group++) initial[group] = rd(ps1ram, BITMAP + group * 4);
    initial[0] &= 0x7FFFFFFFu;
    wr(wanted_ram, BITMAP, initial[0]);
    ncalls = 0;
    for (index = 0; index < NREC; index++) {
        u32 bit = 31u - index % 32u;
        u32 v0, v1, model, slot, packed;
        Call *c;
        group = index / 32u;
        if (index % 32u == 0) wr(wanted_ram, BITMAP + group * 4, 0);
        if (((initial[group] >> bit) & 1u) == 0) continue;
        v0 = rd(wanted_ram, RECORDS + index * 12);
        v1 = rd(wanted_ram, RECORDS + index * 12 + 4);
        wr(wanted_sp, 0x140, v0);
        wr(wanted_sp, 0x144, v1);
        rt_sp_v(&spec, 0, v0, v1);
        rt_sp_mvmva(&spec);
        FT_CHECK(spec.m.ok);
        c = &calls[ncalls++];
        c->depth = sar(spec.m.mac[3], wanted_sp[0x74]);
        model = rd(wanted_ram, RECORDS + index * 12 + 8) & PSX_TAG_ADDR_MASK;
        slot = 0x18u + 4u * (c->depth >= 0xAF1) + 4u * (c->depth >= 0x1C21);
        if ((v1 >> 16) == 0) slot += 12;
        packed = rd(wanted_ram, model + slot);
        c->data = packed % 0x1000000u;
        c->which = packed / PS1_KSEG0_BASE;
        c->group = group;
        c->vector[0] = v0;
        c->vector[1] = v1;
        memcpy(c->bits, wanted_ram + BITMAP, sizeof(c->bits));
        rt_sp_regs(&spec, c->gte);
        wr(wanted_ram, BITMAP + group * 4, 0xFFFFFFFFu);
    }
    if (ncalls) rt_sp_regs(&spec, wanted_gte);
}

/* kind: 0 empty; 1 record-zero only; 2 every record; 3 one selected
 * record; 4 seeded sparse words. Literal rows use identity RT and TR.z. */
static void run(u32 kind, u32 selected, s32 z, u32 scale, u32 pad, u32 mode, s32 translation) {
    u32 i, before_gte[64], got_gte[64];
    u8 before_sp[PS1_SCRATCH_SIZE];
    static u8 before_ram[PS1_RAM_SIZE];
    memset(ps1ram + BITMAP - 16, 0x97, NWORD * 4 + 32);
    memset(g_scratch, 0xA5, PS1_SCRATCH_SIZE);
    wr(g_scratch, 0x4C, PS1_KSEG0_BASE | RECORDS);
    g_scratch[0x74] = (u8)scale;
    for (i = 0; i < NWORD; i++) {
        u32 bits = kind == 2 ? 0xFFFFFFFFu : 0;
        if (kind == 4) {
            u32 first = random_word();
            u32 second = random_word();
            bits = first & second;
        }
        if ((kind == 1 || kind == 3) && i == selected / 32u) bits = 1u << (31u - selected % 32u);
        wr(ps1ram, BITMAP + i * 4, bits);
    }
    for (i = 0; i < NREC; i++) {
        wr(ps1ram, RECORDS + i * 12, (i & 0x7Fu) | ((i % 61u) << 16));
        wr(ps1ram, RECORDS + i * 12 + 4, (pad << 16) | (u16)z);
        wr(ps1ram, RECORDS + i * 12 + 8, 0xA5000000u | (MODELS + (i % 4u) * 0x40u));
    }
    for (i = 0; i < 4u * 6u; i++) {
        u32 bank = i / 6u, slot = i % 6u;
        wr(ps1ram, MODELS + bank * 0x40u + 0x18u + slot * 4u,
           ((bank + slot) % 2u) * PS1_KSEG0_BASE | 0x6A000000u | (0x159000u + i * 16u));
    }
    for (i = 0; i < 4u * 4u; i++) wr(ps1ram, TABLE + i * 4u, PS1_FN_ADDR(unused));
    wr(ps1ram, TABLE + mode * 16u, PS1_FN_ADDR(first));
    wr(ps1ram, TABLE + mode * 16u + 4, PS1_FN_ADDR(second));
    memset(before_gte, 0, sizeof(before_gte));
    before_gte[32] = 0x1000;
    before_gte[34] = 0x1000;
    before_gte[36] = 0x1000;
    before_gte[39] = (u32)translation;
    pc_gte_set_regs(before_gte);
    memcpy(before_ram, ps1ram, sizeof(before_ram));
    memcpy(before_sp, g_scratch, sizeof(before_sp));
    model();
    if (kind == 0 || kind == 1) FT_CHECK(ncalls == 0);
    if (kind == 2) FT_CHECK(ncalls == NREC - 1);
    if (kind == 3) {
        FT_CHECK(ncalls == 1);
        FT_CHECK(calls[0].depth == sar(z + translation, scale));
    }
    memcpy(ps1ram, before_ram, sizeof(before_ram));
    memcpy(g_scratch, before_sp, sizeof(before_sp));
    pc_gte_set_regs(before_gte);
    next_call = 0;
    MODEL_WALK_TARGET(ps1ram + BITMAP, (s32)mode);
    FT_CHECK(next_call == ncalls);
    FT_CHECK(memcmp(ps1ram, wanted_ram, sizeof(wanted_ram)) == 0);
    FT_CHECK(memcmp(g_scratch, wanted_sp, sizeof(wanted_sp)) == 0);
    pc_gte_get_regs(got_gte);
    FT_CHECK(memcmp(got_gte, wanted_gte, sizeof(got_gte)) == 0);
}

void MODEL_WALK_TEST(void) {
    static const s32 depths[] = {-1, 0, 0xAF0, 0xAF1, 0xAF2, 0x1C20, 0x1C21, 0x1C22};
    static const u32 indices[] = {1, 31, 32, 33, 1023, 1024, 2047};
    static const u32 shifts[] = {0, 1, 31, 32, 33, 255};
    u32 d, j, s, p;
    memcpy(saved_ram, ps1ram, sizeof(saved_ram));
    memcpy(saved_sp, g_scratch, sizeof(saved_sp));
    pc_gte_get_regs(saved_gte);
    pc_r4_install(&table);
    run(0, 0, 0, 0, 0, 0, 0);
    run(1, 0, 0, 0, 0, 1, 0);
    run(2, 0, 0xAF1, 0, 1, 3, 0);
    for (d = 0; d < sizeof(depths) / sizeof(depths[0]); d++)
        for (j = 0; j < sizeof(indices) / sizeof(indices[0]); j++)
            for (s = 0; s < sizeof(shifts) / sizeof(shifts[0]); s++)
                for (p = 0; p < 2; p++) run(3, indices[j], depths[d], shifts[s], p, (d + j) % 4, 0);
    for (j = 0; j < 100; j++) {
        s32 z = (s32)(random_word() % 16000u) - 8000;
        u32 scale = random_word() % 40u;
        u32 pad = random_word() % 2u;
        u32 mode = random_word() % 4u;
        s32 translation = (s32)(random_word() % 201u) - 100;
        run(4, 0, z, scale, pad, mode, translation);
    }
    memcpy(ps1ram, saved_ram, sizeof(saved_ram));
    memcpy(g_scratch, saved_sp, sizeof(saved_sp));
    pc_gte_set_regs(saved_gte);
    pc_r4_install(NULL);
}
