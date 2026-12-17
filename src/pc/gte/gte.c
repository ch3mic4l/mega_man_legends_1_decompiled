/* The GTE: register file, register-access quirks and every command psx-spx documents (docs/pc-port.md, "GTE").
 *
 * Source: psx-spx only, the chapters "Geometry Transformation Engine (GTE)": GTE Overview (command encoding), GTE
 * Registers, GTE Saturation (FLAG), GTE Opcode Summary, GTE Coordinate Calculation Commands (RTPS, RTPT, NCLIP, AVSZ3,
 * AVSZ4), GTE General Purpose Calculation Commands (MVMVA, SQR, OP), GTE Color Calculation Commands (NCS .. DPCT, GPF,
 * GPL), GTE Division Inaccuracy. Where psx-spx is silent the choice is marked [M] (measured on PCSX-Redux by `make pc-gte`, M6 task 8 part 2,
 * from its vectors only) or [A] (an assumption the vectors confirmed); both are listed in docs/pc-port.md. No other
 * implementation's source was read.
 *
 * Arithmetic rules (the [M] items were measured against PCSX-Redux by tools/pc/redux_gte.py, docs/pc-port.md "GTE", "Measured
 * against PCSX-Redux"):
 *  - MAC0..MAC3 are signed 32-bit registers (psx-spx, "GTE Registers": "1,31,0"; "the 32bit MACn values divided by
 *    16"). IRn and the colour FIFO are taken from that signed 32-bit value.
 *  - [M] Every addition of an accumulator is a step of its own: the 44-bit overflow check (psx-spx: "MAC1..3 result larger
 *    than 43 bits", FLAG bits 30..25) is made after each addition (the translation, then each product) and the running value
 *    wraps to 44 bits; the final shift ("SAR") and the cut to 32 bits come last.
 *  - [M] SZ3 (RTPS/RTPT) is the 44-bit MAC3 total SAR 12, and SX2, SY2, IR0 and OTZ are the full MAC0 total SAR 16 / 12, not
 *    the stored 32-bit MAC0 (FLAG 16/15 is the check of that total against 32 bits; MAC0 itself stores the low 32 bits).
 *  - "x / 10000h" and "MAC / 16" in psx-spx are arithmetic shifts (measured: floor, not truncation).
 * One instance (`pc_gte`), no timing: a command takes effect at once. */
#include <stdint.h>
#include <string.h>

#include "gte_state.h"

PcGte pc_gte;

#define DATA pc_gte.data
#define CTRL pc_gte.ctrl

/* ---- R2 precise vertex table (outside ps1ram) ---------------------------------------------------------------- */

#define PC_GTE_VERTEX_BUCKETS 8192u
#define PC_GTE_VERTEX_WAYS 4u
#define PC_GTE_VERTEX_CAPACITY (PC_GTE_VERTEX_BUCKETS * PC_GTE_VERTEX_WAYS)

typedef struct {
    uintptr_t addr;
    double x, y, depth;
    uint32_t sz;
    double hx, hy, hz;
    int hw_valid;
    const void *motion_object;
    const void *motion_source;
    uint32_t gen;
    uint8_t valid;
} PcGteVertexSlot;

typedef struct {
    double x, y;
    uint32_t sz;
    double hx, hy, hz;
    int hw_valid;
    int valid;
} PcGteProjected;

static PcGteVertexSlot vertex_table[PC_GTE_VERTEX_CAPACITY];
static PcGteProjected projected[3];   /* parallel to SXY0..SXY2 */
static uint32_t vertex_gen = 1;
static int vertex_enabled = 1;
static double vertex_jitter_x, vertex_jitter_y;
static PcGteVertexStats vertex_stats;

static int vertex_gen_live(uint32_t gen) { return vertex_gen - gen <= 1u; }

static uint32_t vertex_bucket(uintptr_t addr)
{
    uint64_t x = (uint64_t)addr >> 2;

    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    x *= 0xc4ceb9fe1a85ec53ULL;
    x ^= x >> 33;
    return (uint32_t)(x & (PC_GTE_VERTEX_BUCKETS - 1u));
}

static PcGteVertexSlot *vertex_find(uintptr_t addr)
{
    PcGteVertexSlot *slots = &vertex_table[vertex_bucket(addr) * PC_GTE_VERTEX_WAYS];

    for (unsigned i = 0; i < PC_GTE_VERTEX_WAYS; i++) {
        if (slots[i].valid && slots[i].addr == addr && vertex_gen_live(slots[i].gen))
            return &slots[i];
    }
    return NULL;
}

static void vertex_insert(uintptr_t addr, double x, double y, double depth, uint32_t sz, double hx, double hy, double hz,
                          int hw_valid, const void *motion_object, const void *motion_source)
{
    PcGteVertexSlot *slots = &vertex_table[vertex_bucket(addr) * PC_GTE_VERTEX_WAYS];
    PcGteVertexSlot *dst = NULL;
    unsigned victim = 0;

    for (unsigned i = 0; i < PC_GTE_VERTEX_WAYS; i++) {
        if (slots[i].valid && slots[i].addr == addr) {
            if (vertex_gen_live(slots[i].gen))
                vertex_stats.overwrites++;
            dst = &slots[i];
            break;
        }
        if (dst == NULL && (!slots[i].valid || !vertex_gen_live(slots[i].gen)))
            dst = &slots[i];
    }
    if (dst == NULL) {
        /* all ways hold live entries: replace the oldest generation (round-robin on ties) */
        victim = 0;
        for (unsigned i = 1; i < PC_GTE_VERTEX_WAYS; i++) {
            if (slots[i].gen < slots[victim].gen)
                victim = i;
        }
        if (slots[victim].gen == slots[(victim + 1u) % PC_GTE_VERTEX_WAYS].gen)
            victim = (unsigned)(vertex_stats.evictions % PC_GTE_VERTEX_WAYS);
        vertex_stats.evictions++;
        dst = &slots[victim];
    }
    dst->addr = addr;
    dst->x = x;
    dst->y = y;
    dst->depth = depth;
    dst->sz = sz;
    dst->hx = hx;
    dst->hy = hy;
    dst->hz = hz;
    dst->hw_valid = hw_valid != 0;
    dst->motion_object = motion_object;
    dst->motion_source = motion_source;
    dst->gen = vertex_gen;
    dst->valid = 1;
}

static void vertex_store_projected(void *addr, double x, double y, uint32_t sz, double hx, double hy, double hz,
                                   int hw_valid)
{
    if (addr == NULL || !vertex_enabled)
        return;
    if (sz > 0xFFFFu)
        sz = 0xFFFFu;
    vertex_insert((uintptr_t)addr, x, y, (double)sz / 65535.0, sz, hx, hy, hz, hw_valid, NULL, NULL);
    vertex_stats.records++;
}

static void projected_push(double x, double y, uint32_t sz, double hx, double hy, double hz)
{
    projected[0] = projected[1];
    projected[1] = projected[2];
    projected[2].x = x;
    projected[2].y = y;
    projected[2].sz = sz;
    projected[2].hx = hx;
    projected[2].hy = hy;
    projected[2].hz = hz;
    projected[2].hw_valid = 1;
    projected[2].valid = 1;
}

static void projected_clear(void)
{
    memset(projected, 0, sizeof(projected));
}

uint32_t pc_gte_vertex_capacity(void) { return PC_GTE_VERTEX_CAPACITY; }

void pc_gte_vertex_reset(void)
{
    memset(vertex_table, 0, sizeof(vertex_table));
    projected_clear();
    vertex_gen = 1;
    vertex_jitter_x = vertex_jitter_y = 0.0;
    vertex_stats.resets++;
}

void pc_gte_vertex_begin_frame(void)
{
    vertex_stats.frames++;
    vertex_gen++;
    if (vertex_gen == 0) {
        memset(vertex_table, 0, sizeof(vertex_table));
        vertex_gen = 1;
    }
}

void pc_gte_vertex_stats(PcGteVertexStats *out)
{
    uint32_t live = 0;

    if (out == NULL)
        return;
    for (uint32_t i = 0; i < PC_GTE_VERTEX_CAPACITY; i++) {
        if (vertex_table[i].valid && vertex_gen_live(vertex_table[i].gen))
            live++;
    }
    *out = vertex_stats;
    out->live = live;
    out->capacity = PC_GTE_VERTEX_CAPACITY;
}

void pc_gte_vertex_stats_reset(void) { memset(&vertex_stats, 0, sizeof(vertex_stats)); }

void pc_gte_vertex_set_enabled(int enabled) { vertex_enabled = enabled != 0; }
int pc_gte_vertex_enabled(void) { return vertex_enabled; }

void pc_gte_vertex_set_jitter(double jx, double jy)
{
    vertex_jitter_x = jx;
    vertex_jitter_y = jy;
}

void pc_gte_vertex_get_jitter(double *jx, double *jy)
{
    if (jx != NULL) *jx = vertex_jitter_x;
    if (jy != NULL) *jy = vertex_jitter_y;
}

static int vertex_lookup_common(const void *addr, PcGteVertexPos *out, int apply_jitter, int count_stats)
{
    PcGteVertexSlot *slot;

    if (out != NULL)
        memset(out, 0, sizeof(*out));
    if (count_stats)
        vertex_stats.lookups++;
    if (!vertex_enabled || addr == NULL || (slot = vertex_find((uintptr_t)addr)) == NULL) {
        if (count_stats)
            vertex_stats.misses++;
        return 0;
    }
    if (out != NULL) {
        out->valid = 1;
        out->x = slot->x + (apply_jitter ? vertex_jitter_x : 0.0);
        out->y = slot->y + (apply_jitter ? vertex_jitter_y : 0.0);
        out->depth = slot->depth;
        out->sz = slot->sz;
        out->hx = slot->hx;
        out->hy = slot->hy;
        out->hz = slot->hz;
        out->hw_valid = slot->hw_valid;
        out->motion_object = slot->motion_object;
        out->motion_source = slot->motion_source;
    }
    if (count_stats)
        vertex_stats.hits++;
    return 1;
}

int pc_gte_vertex_lookup(const void *addr, PcGteVertexPos *out)
{
    return vertex_lookup_common(addr, out, 1, 1);
}

int pc_gte_vertex_lookup_raw(const void *addr, PcGteVertexPos *out)
{
    return vertex_lookup_common(addr, out, 0, 1);
}

int pc_gte_vertex_current(unsigned slot, PcGteVertexPos *out)
{
    if (out != NULL)
        memset(out, 0, sizeof(*out));
    if (slot > 2u || !vertex_enabled || !projected[slot].valid)
        return 0;
    if (out != NULL) {
        out->valid = 1;
        out->x = projected[slot].x;
        out->y = projected[slot].y;
        out->sz = projected[slot].sz;
        out->depth = (double)projected[slot].sz / 65535.0;
        out->hx = projected[slot].hx;
        out->hy = projected[slot].hy;
        out->hz = projected[slot].hz;
        out->hw_valid = projected[slot].hw_valid;
    }
    return 1;
}

/* ---- GTE data/control register numbers ----------------------------------------------------------------------- */
enum {
    R_VXY0 = 0, R_VZ0 = 1, R_VZ1 = 3, R_VZ2 = 5, R_RGBC = 6, R_OTZ = 7, R_IR0 = 8, R_IR1 = 9, R_IR2 = 10, R_IR3 = 11,
    R_SXY0 = 12, R_SXY1 = 13, R_SXY2 = 14, R_SXYP = 15,
    R_SZ0 = 16, R_SZ1 = 17, R_SZ2 = 18, R_SZ3 = 19, R_RGB0 = 20, R_RGB1 = 21, R_RGB2 = 22, R_RES1 = 23,
    R_MAC0 = 24, R_MAC1 = 25, R_IRGB = 28, R_ORGB = 29, R_LZCS = 30, R_LZCR = 31
};
/* control register numbers (cop2r32 + n) */
enum {
    C_RT = 0, C_TR = 5, C_LLM = 8, C_BK = 13, C_LCM = 16, C_FC = 21, C_OFX = 24, C_OFY = 25, C_H = 26, C_DQA = 27,
    C_DQB = 28, C_ZSF3 = 29, C_ZSF4 = 30, C_FLAG = 31
};

/* FLAG bits (psx-spx, "GTE Saturation") */
#define SIGN_BIT (1u << 31)
#define FLAG_ERROR_MASK 0x7F87E000u     /* bits 30..23 and 18..13: any of them sets bit 31 */
#define FLAG_WRITE_MASK 0x7FFFF000u     /* bits 30..12 are read/write; bits 0..11 always zero */
#define FLAG_IR0 (1u << 12)
#define FLAG_SY2 (1u << 13)
#define FLAG_SX2 (1u << 14)
#define FLAG_MAC0_NEG (1u << 15)
#define FLAG_MAC0_POS (1u << 16)
#define FLAG_DIV (1u << 17)
#define FLAG_SZ3_OTZ (1u << 18)

/* ---- the running command ------------------------------------------------------------------------------------ */

static uint32_t flag;           /* FLAG as the running command builds it */
static unsigned sf_shift;       /* 12 when sf = 1 (the "SAR (sf*12)"), else 0 */
static unsigned lm_bit;         /* the command's lm bit */

static int16_t lo16(uint32_t w) { return (int16_t)(uint16_t)(w & 0xFFFFu); }
static int16_t hi16(uint32_t w) { return (int16_t)(uint16_t)(w >> 16); }
static uint32_t sext16(uint32_t w) { return (uint32_t)(int32_t)lo16(w); }

/* the 44-bit accumulator: wrap a value to 44 signed bits */
static int64_t wrap44(int64_t v) { return (int64_t)((uint64_t)v << 20) >> 20; }

/* check a 44-bit total of MACi (i = 1..3): bits 30..28 positive, 27..25 negative */
static void check_mac(int i, int64_t total)
{
    if (total > (int64_t)0x7FFFFFFFFFF)
        flag |= 1u << (31 - i);
    else if (total < -(int64_t)0x80000000000)
        flag |= 1u << (28 - i);
}

/* one addition step of an accumulator: the 44-bit check after the step, then the value wraps to 44 bits */
static int64_t acc44(int i, int64_t v)
{
    check_mac(i, v);
    return wrap44(v);
}

/* check a MAC0 total against 32 bits */
static void check_mac0(int64_t total)
{
    if (total > INT32_MAX)
        flag |= FLAG_MAC0_POS;
    else if (total < INT32_MIN)
        flag |= FLAG_MAC0_NEG;
}

static int64_t clamp64(int64_t v, int64_t lo, int64_t hi) { return v < lo ? lo : (v > hi ? hi : v); }

/* IRi (i = 1..3) saturation: -8000h..7FFFh, or 0..7FFFh with lm; FLAG bits 24..22 */
static int64_t ir_sat(int i, int64_t v, unsigned lm)
{
    int64_t lo = lm ? 0 : -0x8000;
    if (v < lo || v > 0x7FFF)
        flag |= 1u << (25 - i);
    return clamp64(v, lo, 0x7FFF);
}

static int64_t trunc32(int64_t v) { return (int32_t)(uint32_t)(uint64_t)v; }

/* MAC0 from a total: the 32-bit check (FLAG 16/15); returns the total itself (MAC0 stores its low 32 bits, but SX2, SY2, IR0 and
 * OTZ come from the full value: measured on PCSX-Redux, docs/pc-port.md "Measured against PCSX-Redux") */
static int64_t mac0_of(int64_t total)
{
    check_mac0(total);
    return total;
}

/* a total (before the shift) -> the signed 32-bit value MACi receives (no flags) */
static int64_t shifted(int64_t total) { return trunc32(wrap44(total) >> sf_shift); }

/* the same with the 44-bit check */
static int64_t shift_mac(int i, int64_t total)
{
    check_mac(i, total);
    return shifted(total);
}

static void store_mac(int i, int64_t v) { DATA[R_MAC0 + i] = (uint32_t)(uint64_t)v; }
static void store_ir(int i, int64_t v) { DATA[R_IR0 + i] = (uint32_t)(int32_t)ir_sat(i, v, lm_bit); }

/* MACi and IRi from a total; returns the shifted value */
static int64_t mac_ir(int i, int64_t total)
{
    int64_t v = shift_mac(i, total);
    store_mac(i, v);
    store_ir(i, v);
    return v;
}

/* the colour FIFO: value / 16 saturated to 0..FFh per channel, FLAG bits 21 (R), 20 (G), 19 (B); CODE from RGBC */
static void push_color(const int64_t v[3])
{
    uint32_t c[3];
    for (int ch = 0; ch < 3; ch++) {
        int64_t q = v[ch] >> 4;
        if (q < 0 || q > 0xFF)
            flag |= 1u << (21 - ch);
        c[ch] = (uint32_t)clamp64(q, 0, 0xFF);
    }
    DATA[R_RGB0] = DATA[R_RGB1];
    DATA[R_RGB1] = DATA[R_RGB2];
    DATA[R_RGB2] = (DATA[R_RGBC] & (0xFFu << 24)) | (c[2] << 16) | (c[1] << 8) | c[0];
}

/* ---- registers ----------------------------------------------------------------------------------------------- */

static int ir_val(int i) { return (int16_t)DATA[R_IR0 + i]; }          /* IRi, i = 0..3 */
static int32_t ctrl_s32(int n) { return (int32_t)CTRL[n]; }

/* matrix element (row r, column c) of the matrix at control register `base`: nine s16, two per register, row-major */
static int mat_elem(unsigned base, unsigned r, unsigned c)
{
    unsigned k = r * 3 + c;
    uint32_t w = CTRL[base + k / 2];
    return (k & 1) ? hi16(w) : lo16(w);
}

static uint32_t orgb(void)
{
    uint32_t out = 0;
    for (int i = 0; i < 3; i++) {
        int32_t q = ir_val(1 + i) >> 7;
        out |= (uint32_t)clamp64(q, 0, 0x1F) << (5 * i);
    }
    return out;
}

/* the leading-bit count of a LZCS value (1..32) */
static uint32_t lzcr_of(uint32_t s)
{
    uint32_t v = (s & SIGN_BIT) ? ~s : s;
    uint32_t n = 0;
    while (n < 32 && !(v & SIGN_BIT)) {
        v <<= 1;
        n++;
    }
    return n;
}

static uint32_t flag_canonical(uint32_t v)
{
    v &= FLAG_WRITE_MASK;
    return (v & FLAG_ERROR_MASK) ? v | SIGN_BIT : v;
}

void pc_gte_reset(void)
{
    memset(&pc_gte, 0, sizeof pc_gte);
    projected_clear();
    pc_gte_vertex_reset();
}

uint32_t pc_gte_mfc2(uint32_t n)
{
    switch (n & 31u) {
    case R_SXYP: return DATA[R_SXY2];
    case R_IRGB:
    case R_ORGB: return orgb();
    default: return DATA[n & 31u];       /* LZCR is a stored register (see mtc2) */
    }
}

void pc_gte_mtc2(uint32_t n, uint32_t v)
{
    n &= 31u;
    switch (n) {
    case R_VZ0: case R_VZ1: case R_VZ2:          /* VZ0..VZ2: 16-bit, read back sign-extended */
    case R_IR0: case R_IR1: case R_IR2: case R_IR3:
        DATA[n] = sext16(v);
        break;
    case R_OTZ:                                 /* writable (measured on PCSX-Redux; psx-spx marks it "R"), unsigned 16-bit */
    case R_SZ0: case R_SZ1: case R_SZ2: case R_SZ3:             /* unsigned 16-bit */
        DATA[n] = v & 0xFFFFu;
        break;
    case R_LZCS:                                /* LZCR is computed when LZCS is written (it is 0 until then: measured) */
        DATA[R_LZCS] = v;
        DATA[R_LZCR] = lzcr_of(v);
        break;
    case R_SXYP:                                /* move-on-write */
        DATA[R_SXY0] = DATA[R_SXY1];
        DATA[R_SXY1] = DATA[R_SXY2];
        DATA[R_SXY2] = v;
        projected[0] = projected[1];
        projected[1] = projected[2];
        projected[2].valid = 0;
        break;
    case R_SXY0:
    case R_SXY1:
    case R_SXY2:
        DATA[n] = v;
        projected[n - R_SXY0].valid = 0;
        break;
    case R_IRGB:                                /* 5:5:5 -> IR1..IR3 (x 80h), no saturation, no flags */
        for (int i = 0; i < 3; i++)
            DATA[R_IR1 + i] = ((v >> (5 * i)) & 0x1Fu) * 0x80u;
        break;
    case R_ORGB: case R_LZCR:                   /* read-only: the write is ignored */
        break;
    default:                                    /* 32-bit registers and packed pairs */
        DATA[n] = v;
        break;
    }
}

uint32_t pc_gte_cfc2(uint32_t n) { return CTRL[n & 31u]; }

void pc_gte_ctc2(uint32_t n, uint32_t v)
{
    n &= 31u;
    switch (n) {
    case 4: case 12: case 20:                   /* RT33, L33, LB3 */
    case C_H: case C_DQA: case C_ZSF3: case C_ZSF4:
        CTRL[n] = sext16(v);                    /* H is read back sign-extended (psx-spx: the "bug") */
        break;
    case C_FLAG:
        CTRL[n] = flag_canonical(v);
        break;
    default:
        CTRL[n] = v;
        break;
    }
}

void pc_gte_lwc2(uint32_t n, const void *addr)
{
    const unsigned char *b = addr;
    uint32_t value = (uint32_t)b[0] | (uint32_t)b[1] << 8;

    /* psx-spx, "GTE Registers": VZ0..VZ2, IR0..IR3, OTZ and SZ0..SZ3
     * take only the low halfword. On the host the upper half can be unwritten. */
    switch (n & 31u) {
    case R_VZ0: case R_VZ1: case R_VZ2:
    case R_IR0: case R_IR1: case R_IR2: case R_IR3:
    case R_OTZ: case R_SZ0: case R_SZ1: case R_SZ2: case R_SZ3:
        break;
    default:
        value |= (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
        break;
    }
    pc_gte_mtc2(n, value);
}

void pc_gte_swc2(uint32_t n, void *addr)
{
    uint32_t v = pc_gte_mfc2(n);
    uint8_t b[4] = {(uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24)};
    memcpy(addr, b, 4);

    n &= 31u;
    if (n == R_SXY0 || n == R_SXY1 || n == R_SXY2 || n == R_SXYP) {
        unsigned slot = n == R_SXY0 ? 0u : n == R_SXY1 ? 1u : 2u;

        if (projected[slot].valid)
            vertex_store_projected(addr, projected[slot].x, projected[slot].y, projected[slot].sz, projected[slot].hx,
                                   projected[slot].hy, projected[slot].hz, projected[slot].hw_valid);
        else
            vertex_stats.record_skips++;
    }
}

void pc_gte_get_regs(uint32_t out[64])
{
    for (uint32_t n = 0; n < 32; n++) {
        out[n] = pc_gte_mfc2(n);
        out[32 + n] = pc_gte_cfc2(n);
    }
}

void pc_gte_set_regs(const uint32_t in[64])
{
    for (uint32_t n = 0; n < 32; n++) {
        if (n != R_SXYP && n != R_IRGB && n != R_ORGB && n != R_LZCR)
            pc_gte_mtc2(n, in[n]);
        pc_gte_ctc2(n, in[32 + n]);
    }
    /* IRGB's write is a side effect on IR1..3 that set_regs skips; the IR registers were set above */
}

/* ---- the division (psx-spx, "GTE Division Inaccuracy") ------------------------------------------------------- */

static uint8_t unr_table[257];
static int unr_ready;

const uint8_t *pc_gte_unr_table(void)
{
    if (!unr_ready) {
        for (int i = 0; i <= 0x100; i++) {
            int v = (0x40000 / (i + 0x100) + 1) / 2 - 0x101;
            unr_table[i] = (uint8_t)(v < 0 ? 0 : v);
        }
        unr_ready = 1;
    }
    return unr_table;
}

uint32_t pc_gte_divide(uint32_t h, uint32_t sz3, int *overflow)
{
    const uint8_t *unr = pc_gte_unr_table();
    if (h >= sz3 * 2) {                         /* also SZ3 = 0 */
        *overflow = 1;
        return 0x1FFFF;
    }
    *overflow = 0;
    unsigned z = (unsigned)__builtin_clz(sz3) - 16u;    /* leading zeroes of a 16-bit value, 0..15 (SZ3 > 0 here) */
    uint64_t n = (uint64_t)h << z;
    uint32_t d = sz3 << z;                      /* 8000h..FFFFh */
    uint32_t u = unr[(d - 0x7FC0u) >> 7] + 0x101u;
    d = (0x2000080u - d * u) >> 8;
    d = (0x0000080u + d * u) >> 8;
    n = (n * d + 0x8000u) >> 16;
    return n > 0x1FFFF ? 0x1FFFF : (uint32_t)n;
}

/* ---- command building blocks --------------------------------------------------------------------------------- */

/* the matrix element selected by mx (psx-spx, MVMVA: 3 = the "garbage matrix") */
static int sel_matrix(unsigned mx, unsigned r, unsigned c)
{
    static const unsigned base[3] = {C_RT, C_LLM, C_LCM};
    if (mx < 3)
        return mat_elem(base[mx], r, c);
    {
        int red = (int)(DATA[R_RGBC] & 0xFFu) * 0x10;
        if (r == 0)
            return c == 0 ? -red : (c == 1 ? red : ir_val(0));
        return r == 1 ? mat_elem(C_RT, 0, 2) : mat_elem(C_RT, 1, 1);
    }
}

/* MVMVA's operands: matrix mx, vector v (3 = IR1..IR3), translation cv (0 TR, 1 BK, 2 FC "bugged", 3 none).
 * out[] = the shifted MAC values; MAC1..3 and IR1..3 are written. */
static void mvmva_core(unsigned mx, unsigned v, unsigned cv, int64_t out[3])
{
    int64_t vec[3];
    if (v < 3) {
        vec[0] = lo16(DATA[2 * v]);
        vec[1] = hi16(DATA[2 * v]);
        vec[2] = (int16_t)DATA[2 * v + 1];
    } else {
        vec[0] = ir_val(1);
        vec[1] = ir_val(2);
        vec[2] = ir_val(3);
    }
    for (unsigned r = 0; r < 3; r++) {
        int64_t p[3], t = 0;
        for (unsigned c = 0; c < 3; c++)
            p[c] = (int64_t)sel_matrix(mx, r, c) * vec[c];
        if (cv < 3)
            t = (int64_t)ctrl_s32((int)((cv == 0 ? C_TR : (cv == 1 ? C_BK : C_FC)) + r)) * 4096;
        int64_t sum = acc44((int)r + 1, t);
        if (cv == 2) {
            /* psx-spx: the far colour is not added correctly: the result is only the last two products, but "some bits in
             * the FLAG register seem to be adjusted as if the full operation would have been executed". [M] Measured as
             * two sums: FC * 1000h + the first product (its MAC overflow flags, and the IR saturation flag of that sum
             * shifted, always checked as lm = 0; the value is dropped), then the last two products as MAC and IR as usual. */
            int64_t s1 = acc44((int)r + 1, sum + p[0]);
            (void)ir_sat((int)r + 1, shifted(s1), 0);        /* flag only */
            int64_t s2 = acc44((int)r + 1, p[1]);
            s2 = acc44((int)r + 1, s2 + p[2]);
            out[r] = mac_ir((int)r + 1, s2);
        } else {
            for (unsigned c = 0; c < 3; c++)
                sum = acc44((int)r + 1, sum + p[c]);
            out[r] = mac_ir((int)r + 1, sum);
        }
    }
}

/* "MAC + (FC - MAC) * IR0" on the unshifted accumulators (psx-spx, "Details on MAC+(FC-MAC)*IR0"): the temporary
 * IR = ((FC << 12) - MAC) SAR (sf*12) is saturated as lm = 0 */
static void interpolate(int64_t mac[3])
{
    for (int i = 0; i < 3; i++) {
        int64_t diff = (int64_t)ctrl_s32(C_FC + i) * 4096 - mac[i];
        int64_t ir = ir_sat(i + 1, shift_mac(i + 1, diff), 0);
        mac[i] = acc44(i + 1, ir * ir_val(0) + mac[i]);
    }
}

/* the common tail: shift the three accumulators, MACn, colour FIFO, IRn */
static void finish_color(const int64_t mac[3])
{
    int64_t v[3];
    for (int i = 0; i < 3; i++) {
        v[i] = shift_mac(i + 1, mac[i]);
        store_mac(i + 1, v[i]);
    }
    push_color(v);
    for (int i = 0; i < 3; i++)
        store_ir(i + 1, v[i]);
}

static void rgb_times_ir(int64_t mac[3])        /* [R*IR1, G*IR2, B*IR3] SHL 4 */
{
    uint32_t rgbc = DATA[R_RGBC];
    for (int i = 0; i < 3; i++)
        mac[i] = (int64_t)((rgbc >> (8 * i)) & 0xFFu) * ir_val(1 + i) * 16;
}

/* ---- the commands -------------------------------------------------------------------------------------------- */

static void push_sz(uint32_t sz)
{
    DATA[R_SZ0] = DATA[R_SZ1];
    DATA[R_SZ1] = DATA[R_SZ2];
    DATA[R_SZ2] = DATA[R_SZ3];
    DATA[R_SZ3] = sz;
}

/* RTPS for vertex vi (0..2); `last`: the vertex that also does the depth cue */
static void rtps_vertex(unsigned vi, int last)
{
    int64_t vec[3] = {lo16(DATA[2 * vi]), hi16(DATA[2 * vi]), (int16_t)DATA[2 * vi + 1]};
    int64_t m[3], t44[3];
    for (unsigned r = 0; r < 3; r++) {
        int64_t total = acc44((int)r + 1, (int64_t)ctrl_s32((int)(C_TR + r)) * 4096);
        for (unsigned c = 0; c < 3; c++)
            total = acc44((int)r + 1, total + (int64_t)mat_elem(C_RT, r, c) * vec[c]);
        m[r] = shift_mac((int)r + 1, total);
        store_mac((int)r + 1, m[r]);
        t44[r] = wrap44(total);
    }
    store_ir(1, m[0]);
    store_ir(2, m[1]);
    /* IR3: stored with the lm range, but FLAG.22 is checked as if lm = 0, on "MAC3 SAR 12" when sf = 0 */
    int64_t z = t44[2] >> 12;
    if (z < -0x8000 || z > 0x7FFF)
        flag |= 1u << 22;
    DATA[R_IR1 + 2] = (uint32_t)(int32_t)clamp64(m[2], lm_bit ? 0 : -0x8000, 0x7FFF);
    /* SZ3 = MAC3 SAR ((1-sf)*12), 0..FFFFh (FLAG.18) */
    if (z < 0 || z > 0xFFFF)
        flag |= FLAG_SZ3_OTZ;
    push_sz((uint32_t)clamp64(z, 0, 0xFFFF));

    int ovf;
    int64_t n = pc_gte_divide(CTRL[C_H] & 0xFFFFu, DATA[R_SZ3], &ovf);
    if (ovf)
        flag |= FLAG_DIV;
    int64_t sx_acc = n * ir_val(1) + ctrl_s32(C_OFX);
    int64_t mac0 = mac0_of(sx_acc);
    int64_t sx = clamp64(mac0 >> 16, -0x400, 0x3FF);
    if (sx != mac0 >> 16)
        flag |= FLAG_SX2;
    int64_t sy_acc = n * ir_val(2) + ctrl_s32(C_OFY);
    mac0 = mac0_of(sy_acc);
    int64_t sy = clamp64(mac0 >> 16, -0x400, 0x3FF);
    if (sy != mac0 >> 16)
        flag |= FLAG_SY2;
    DATA[R_SXY0] = DATA[R_SXY1];
    DATA[R_SXY1] = DATA[R_SXY2];
    DATA[R_SXY2] = ((uint32_t)sy << 16) | ((uint32_t)sx & 0xFFFFu);
    {
        double h = (double)(CTRL[C_H] & 0xFFFFu);
        double ofx = (double)ctrl_s32(C_OFX) / 65536.0;
        double ofy = (double)ctrl_s32(C_OFY) / 65536.0;
        double cam_z = (double)z;
        double ir1 = (double)ir_val(1);
        double ir2 = (double)ir_val(2);
        double hz = cam_z / 65535.0;
        double hx = (h * ir1 + ofx * cam_z) / 65535.0;
        double hy = (h * ir2 + ofy * cam_z) / 65535.0;

        projected_push((double)sx_acc / 65536.0, (double)sy_acc / 65536.0, DATA[R_SZ3], hx, hy, hz);
    }
    if (!last)                                  /* RTPT: the depth cue (MAC0, IR0 and their flags) is the last vertex's only [M] */
        return;
    mac0 = mac0_of(n * (int16_t)CTRL[C_DQA] + ctrl_s32(C_DQB));
    int64_t ir0 = clamp64(mac0 >> 12, 0, 0x1000);
    if (ir0 != mac0 >> 12)
        flag |= FLAG_IR0;
    DATA[R_MAC0] = (uint32_t)mac0;
    DATA[R_IR0] = (uint32_t)(int32_t)ir0;
}

static void cmd_nclip(void)
{
    int64_t sx0 = lo16(DATA[R_SXY0]), sy0 = hi16(DATA[R_SXY0]);
    int64_t sx1 = lo16(DATA[R_SXY1]), sy1 = hi16(DATA[R_SXY1]);
    int64_t sx2 = lo16(DATA[R_SXY2]), sy2 = hi16(DATA[R_SXY2]);
    int64_t t = sx0 * sy1 + sx1 * sy2 + sx2 * sy0 - sx0 * sy2 - sx1 * sy0 - sx2 * sy1;
    DATA[R_MAC0] = (uint32_t)mac0_of(t);
}

static void cmd_avsz(int four)
{
    int64_t sum = (int64_t)(DATA[R_SZ1] & 0xFFFFu) + (DATA[R_SZ2] & 0xFFFFu) + (DATA[R_SZ3] & 0xFFFFu);
    int64_t zsf = (int16_t)CTRL[four ? C_ZSF4 : C_ZSF3];
    if (four)
        sum += DATA[R_SZ0] & 0xFFFFu;
    int64_t mac0 = mac0_of(zsf * sum);
    DATA[R_MAC0] = (uint32_t)mac0;
    int64_t otz = mac0 >> 12;
    if (otz < 0 || otz > 0xFFFF)
        flag |= FLAG_SZ3_OTZ;
    DATA[R_OTZ] = (uint32_t)clamp64(otz, 0, 0xFFFF);
}

static void fill_projected_pos(PcGteVertexPos *out, double x, double y, uint32_t sz, double hx, double hy, double hz)
{
    out->valid = 1;
    out->x = x;
    out->y = y;
    out->sz = sz;
    out->depth = (double)sz / 65535.0;
    out->hx = hx;
    out->hy = hy;
    out->hz = hz;
    out->hw_valid = 1;
}

static void project_camera_raw(int64_t cx, int64_t cy, int64_t cz, PcGteVertexPos *out)
{
    int64_t szc = cz < 0 ? 0 : cz > 0xFFFF ? 0xFFFF : cz;
    uint32_t sz = (uint32_t)szc;
    int64_t ir1 = clamp64(cx, -0x8000, 0x7FFF);
    int64_t ir2 = clamp64(cy, -0x8000, 0x7FFF);
    int ovf;
    int64_t n = pc_gte_divide((uint32_t)(CTRL[C_H] & 0xFFFFu), sz, &ovf);
    int64_t sx_acc = n * ir1 + ctrl_s32(C_OFX);
    int64_t sy_acc = n * ir2 + ctrl_s32(C_OFY);
    double h = (double)(CTRL[C_H] & 0xFFFFu);
    double ofx = (double)ctrl_s32(C_OFX) / 65536.0;
    double ofy = (double)ctrl_s32(C_OFY) / 65536.0;
    double hz = (double)cz / 65535.0;
    double hx = (h * (double)ir1 + ofx * (double)cz) / 65535.0;
    double hy = (h * (double)ir2 + ofy * (double)cz) / 65535.0;

    (void)ovf;
    fill_projected_pos(out, (double)sx_acc / 65536.0, (double)sy_acc / 65536.0, sz, hx, hy, hz);
}

int pc_gte_vertex_project(int16_t vx, int16_t vy, int16_t vz, PcGteVertexPos *out)
{
    int64_t vec[3] = {vx, vy, vz};
    int64_t m[3], t44[3];
    int64_t z;

    if (out == NULL)
        return 0;
    memset(out, 0, sizeof(*out));
    for (unsigned r = 0; r < 3u; r++) {
        int64_t total = (int64_t)ctrl_s32((int)(C_TR + r)) * 4096;
        for (unsigned c = 0; c < 3u; c++)
            total = wrap44(total + (int64_t)mat_elem(C_RT, r, c) * vec[c]);
        t44[r] = total;
        m[r] = (int64_t)(int32_t)(uint32_t)(total >> 12);
    }
    z = t44[2] >> 12;
    project_camera_raw(clamp64(m[0], -0x8000, 0x7FFF), clamp64(m[1], -0x8000, 0x7FFF), z, out);
    return 1;
}

int pc_gte_vertex_project_camera(int32_t cx, int32_t cy, int32_t cz, PcGteVertexPos *out)
{
    if (out == NULL)
        return 0;
    memset(out, 0, sizeof(*out));
    project_camera_raw(cx, cy, cz, out);
    return 1;
}

int pc_gte_vertex_record(void *addr, double x, double y, uint32_t sz)
{
    if (addr == NULL || !vertex_enabled)
        return 0;
    vertex_store_projected(addr, x, y, sz, 0.0, 0.0, 0.0, 0);
    return 1;
}

int pc_gte_vertex_set_motion_key(void *addr, const void *object_record, const void *vertex_source)
{
    PcGteVertexSlot *slot;

    if (!vertex_enabled || addr == NULL)
        return 0;
    slot = vertex_find((uintptr_t)addr);
    if (slot == NULL)
        return 0;
    slot->motion_object = object_record;
    slot->motion_source = vertex_source;
    return 1;
}

int pc_gte_vertex_copy(void *dst, const void *src)
{
    PcGteVertexSlot *slot;

    vertex_stats.copies++;
    if (!vertex_enabled || dst == NULL || src == NULL)
        return 0;
    slot = vertex_find((uintptr_t)src);
    if (slot == NULL)
        return 0;
    vertex_insert((uintptr_t)dst, slot->x, slot->y, slot->depth, slot->sz, slot->hx, slot->hy, slot->hz, slot->hw_valid,
                  slot->motion_object, slot->motion_source);
    vertex_stats.copy_hits++;
    return 1;
}

int pc_gte_vertex_derive2(void *dst, const void *a, double ca, const void *b, double cb, const void *depth_src)
{
    PcGteVertexSlot *sa, *sb, *sd;

    vertex_stats.derives++;
    if (!vertex_enabled || dst == NULL || a == NULL || b == NULL)
        return 0;
    sa = vertex_find((uintptr_t)a);
    sb = vertex_find((uintptr_t)b);
    if (sa == NULL || sb == NULL)
        return 0;
    sd = depth_src != NULL ? vertex_find((uintptr_t)depth_src) : NULL;
    if (sd == NULL)
        sd = sa;
    {
        int hw = sa->hw_valid && sb->hw_valid && sd->hw_valid;
        double hx = hw ? ca * sa->hx + cb * sb->hx : 0.0;
        double hy = hw ? ca * sa->hy + cb * sb->hy : 0.0;
        double hz = hw ? sd->hz : 0.0;

        vertex_insert((uintptr_t)dst, ca * sa->x + cb * sb->x, ca * sa->y + cb * sb->y, sd->depth, sd->sz, hx, hy, hz, hw,
                      sa->motion_object, sa->motion_source);
    }
    vertex_stats.derive_hits++;
    return 1;
}


static void cmd_op(void)
{
    int64_t d1 = mat_elem(C_RT, 0, 0), d2 = mat_elem(C_RT, 1, 1), d3 = mat_elem(C_RT, 2, 2);
    int64_t i1 = ir_val(1), i2 = ir_val(2), i3 = ir_val(3);
    mac_ir(1, i3 * d2 - i2 * d3);
    mac_ir(2, i1 * d3 - i3 * d1);
    mac_ir(3, i2 * d1 - i1 * d2);
}

static void cmd_sqr(void)
{
    int64_t i1 = ir_val(1), i2 = ir_val(2), i3 = ir_val(3);
    mac_ir(1, i1 * i1);
    mac_ir(2, i2 * i2);
    mac_ir(3, i3 * i3);
}

/* NCS NCT NCCS NCCT NCDS NCDT: mode 0 = NCS (colour of the lit vector), 1 = NCCS (times RGBC), 2 = NCDS (+ depth cue) */
static void lit_vertex(unsigned vi, int mode)
{
    int64_t m[3];
    mvmva_core(1, vi, 3, m);                    /* (LLM * Vi) SAR (sf*12) */
    mvmva_core(2, 3, 1, m);                     /* (BK * 1000h + LCM * IR) SAR (sf*12) */
    if (mode == 0) {
        push_color(m);
        return;
    }
    rgb_times_ir(m);
    if (mode == 2)
        interpolate(m);
    finish_color(m);
}

/* CC (mode 1) and CDP (mode 2): the same without the light matrix step */
static void color_only(int mode)
{
    int64_t m[3];
    mvmva_core(2, 3, 1, m);
    rgb_times_ir(m);
    if (mode == 2)
        interpolate(m);
    finish_color(m);
}

/* DCPL (0), DPCS (1), DPCT (2, from the colour FIFO), INTPL (3) */
static void depth_cue(int kind, int from_fifo)
{
    int64_t m[3];
    uint32_t rgb = from_fifo ? DATA[R_RGB0] : DATA[R_RGBC];
    for (int i = 0; i < 3; i++) {
        int64_t c = (rgb >> (8 * i)) & 0xFFu;
        m[i] = kind == 0 ? c * ir_val(1 + i) * 16 : (kind == 3 ? (int64_t)ir_val(1 + i) * 4096 : c * 65536);
    }
    interpolate(m);
    finish_color(m);
}

static void cmd_gp(int with_base)
{
    int64_t m[3];
    for (int i = 0; i < 3; i++) {
        int64_t base = with_base ? (int64_t)(int32_t)DATA[R_MAC1 + i] * (1 << sf_shift) : 0;
        m[i] = acc44(i + 1, (int64_t)ir_val(1 + i) * ir_val(0) + base);
    }
    finish_color(m);
}

PcGteCmd pc_gte_decode(uint32_t word)
{
    PcGteCmd c;
    c.op = word & 0x3Fu;
    c.sf = (word >> 19) & 1u;
    c.mx = (word >> 17) & 3u;
    c.v = (word >> 15) & 3u;
    c.cv = (word >> 13) & 3u;
    c.lm = (word >> 10) & 1u;
    return c;
}

static uint32_t rtpt_count;     /* pc_gte_rtpt_count: never reset */

uint32_t pc_gte_rtpt_count(void) { return rtpt_count; }

void pc_gte_cmd(uint32_t word)
{
    PcGteCmd c = pc_gte_decode(word);
    int64_t scratch[3];
    switch (c.op) {
    case 0x01: case 0x06: case 0x0C: case 0x10: case 0x11: case 0x12: case 0x13: case 0x14: case 0x16: case 0x1B:
    case 0x1C: case 0x1E: case 0x20: case 0x28: case 0x29: case 0x2A: case 0x2D: case 0x2E: case 0x30: case 0x3D:
    case 0x3E: case 0x3F:
        break;
    default:
        return;                                 /* psx-spx: "N/A", 00h only "modifies similar registers than RTPS": nothing changes (Redux: no register changes, but an exception) */
    }
    flag = 0;                                   /* "all bits are automatically reset at the begin of a new GTE command" */
    sf_shift = c.sf ? 12 : 0;
    lm_bit = c.lm;
    switch (c.op) {
    case 0x01: rtps_vertex(0, 1); break;
    case 0x30: rtpt_count++; rtps_vertex(0, 0); rtps_vertex(1, 0); rtps_vertex(2, 1); break;
    case 0x06: cmd_nclip(); break;
    case 0x0C: cmd_op(); break;
    case 0x10: depth_cue(1, 0); break;                                  /* DPCS */
    case 0x11: depth_cue(3, 0); break;                                  /* INTPL */
    case 0x12: mvmva_core(c.mx, c.v, c.cv, scratch); break;
    case 0x13: lit_vertex(0, 2); break;                                 /* NCDS */
    case 0x14: color_only(2); break;                                    /* CDP */
    case 0x16: lit_vertex(0, 2); lit_vertex(1, 2); lit_vertex(2, 2); break;     /* NCDT */
    case 0x1B: lit_vertex(0, 1); break;                                 /* NCCS */
    case 0x1C: color_only(1); break;                                    /* CC */
    case 0x1E: lit_vertex(0, 0); break;                                 /* NCS */
    case 0x20: lit_vertex(0, 0); lit_vertex(1, 0); lit_vertex(2, 0); break;     /* NCT */
    case 0x28: cmd_sqr(); break;
    case 0x29: depth_cue(0, 0); break;                                  /* DCPL */
    case 0x2A: depth_cue(2, 1); depth_cue(2, 1); depth_cue(2, 1); break;        /* DPCT */
    case 0x2D: cmd_avsz(0); break;
    case 0x2E: cmd_avsz(1); break;
    case 0x3D: cmd_gp(0); break;                                        /* GPF */
    case 0x3E: cmd_gp(1); break;                                        /* GPL */
    case 0x3F: lit_vertex(0, 1); lit_vertex(1, 1); lit_vertex(2, 1); break;     /* NCCT */
    }
    CTRL[C_FLAG] = flag_canonical(flag);
}
