/* DATA-OK: test fixtures, not game data. The hex literals are table addresses, record offsets, masks and expected words derived by hand from the asm. */
/* Equivalence test of the MATCHING `Nearobj_append_pair` (src/main/nearobj_table.c): the two-record variant of Nearobj_append_single. It appends two records to the near-object
 * table Nearobj_table (12 bytes each, the count Nearobj_count, at most 0x40) and marks objects. The asm is Nearobj_append_pair.s of the matching build's split. With A the first
 * source (a0), B the second (a2), f the record (the eighth argument, stack +0x1C), n the count:
 *
 *   - n >= 0x3F: return 0, nothing is stored; else
 *   - the 8 bytes at A (any alignment) are loaded as two words BEFORE any store and stored to entry n (12 n + Nearobj_table), then the halfword at entry +6 =
 *     (b >> 2 logical) | c | d (low 16 bits), the word at +8 = (e << 24) | (f & 0x7FFFFF) | h, and Nearobj_entry_value[n] = g; then the 8 bytes at B are loaded AFTER those
 *     stores and stored to entry n + 1 in the same way, the halfword at +6 = (b2 >> 2) | c | d and the same link word, Nearobj_entry_value[n + 1] = g;
 *   - a3 = the word at f + 4 (loaded AFTER those stores), mask = Nearobj_slot_mask, the count is loaded again and stored n + 2, bits = a3 & mask (no byte is cleared), the
 *     word at f + 4 is stored bits | i (after the count store), the delay slot of the branch on bits == 0: it is stored in both cases; bits == 0: return 1;
 *   - otherwise for k = 0..23 (bits shifted left by one after each): when bits > 0x7FFFFFFF the three signed halfwords at A and the three at B (loaded AGAIN, a store
 *     of an earlier iteration or the stores above may have changed them) give the midpoints (sum >> 1, arithmetic, low 16 bits) stored to a stack slot, then the pointer
 *     Nearobj_slot_records[k] is loaded and the 8 bytes of the slot (the fourth halfword is whatever the stack held: PS1_RESIDUE makes the C store 0 on the host, the model 0) are stored at pointer + 0xBC;
 *     return 1.
 *
 * What the memory is: the COMPLETE RAM (`ps1ram`) and the complete scratchpad as one image (fullmem.h: `fm_save`/`fm_load`), a non-uniform pattern everywhere (fm_pattern)
 * with the fixtures installed in six windows (the count and mask words with 0x10 bytes before and 0x20 after them, the table, the Nearobj_entry_value words, the 24 object pointers,
 * and an area of 0x2000 bytes at 0x150000 for the sources, the record and the objects); the model and the C run on the same start snapshot, which is put back whole before
 * each run and between the cases, and the results are compared byte for byte over all RAM and the scratchpad.
 *
 * Two independent expectations: (1) the literal rows `rows` (arguments, the initial words and the complete expected changes: every byte of RAM and of the scratchpad not listed
 * stays as it was; written from the description above, not from the C), run as: model == literal image == C on the complete image and the return value. The rows
 * include the overlaps that fix the order of loads and stores: B on entry n (loaded after its stores), A on entry n + 1 (loaded before them, read again in the loop),
 * the record's +4 word on the new link word and on the count (the later store wins), an object's +0xBC store on A, on B and on the count word (the next iteration reads
 * the changed halfwords); (2) `model()`, the asm with its registers over `ps1ram` (every load sees the stores before it); on random scenes (seeded) the C and the model
 * must agree on the image, and for the scenes without an overlap a construction from the description above (`construct`) is the literal too. Counters assert that the
 * random scenes reach every path (count >= 0x3F, an empty mask, each of the 24 objects, A or B changed between the reads, B changed by the entry stores before it is
 * loaded, the +4 word changed between the stores and the load, the count and the +4 word overwritten by a later store). The collateral-store controls apply a stray
 * store to both results of every row (they stay equal, the literal image must reject them): six inside the windows and fm_far_controls' two far from them (RAM +0x1F0010,
 * scratchpad +0x1F00); and three model-only controls (a model that loads the +4 word before the
 * entry stores, one that loads B before them, one that reads the halfwords once before the loop) must make the literal rows fail. Hand mutations of the C under test
 * that this test fails are listed in the commit.
 * What no scene can show: the object pointers are valid RAM addresses (the asm reads a pointer for every set bit; the bits whose pointer is garbage are not reachable
 * by the game), A and B are halfword aligned (the asm's lh would fault otherwise; the 8-byte copies would take any alignment), a record address that is not word aligned
 * (the asm's lw would fault), the fourth halfword of the stack slot (stack residue in the asm). Domain of the `f & 0x7FFFFF` check: `f` is a main-RAM address
 * (KSEG0/KSEG1) in every row and scene, and no row or scene puts one in the scratchpad: for such an `f` bit 23 is never set, so a mask widened to 0xFFFFFF is equivalent HERE
 * (the production mask 0x7FFFFF is the asm's). */
#include "functest.h"
#include "fullmem.h"

#include "nearobj.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

typedef unsigned long long U64;

#define COUNT_P 0x000988E0u /* Nearobj_count */
#define MASK_P 0x00098798u  /* Nearobj_slot_mask */
#define TAB_P 0x000A2F48u   /* Nearobj_table: 64 entries of 12 bytes */
#define GT_P 0x000A32E0u    /* Nearobj_entry_value: 64 words */
#define PTRS_P 0x000BE478u  /* Nearobj_slot_records: 24 object addresses */
#define AREA_P 0x00150000u
#define SRC_P 0x00150100u
#define SRC2_P 0x00150140u
#define F_P 0x00150200u
#define DST(k) (0x001504BCu + 0x10u * (u32)(k)) /* the default object k: the pointer is 0x80150400 + 0x10 k, the store goes +0xBC */
#define SGN (1u << 31) /* KSEG0 base: the address is set by the sign bit, no literal 0x80... in this file */
#define LOW24 ((1u << 24) - 1u)
#define K(x) (SGN + (x))

enum { S_COUNT, S_MASK, S_TAB, S_GT, S_PTRS, S_AREA, NSEG };
static const struct {
    u32 base, len;
} seg[NSEG] = {
    {COUNT_P - 0x10u, 0x30u}, {MASK_P - 0x10u, 0x30u}, {TAB_P, 0x300u}, {GT_P, 0x100u}, {PTRS_P, 0x70u}, {AREA_P, 0x2000u},
};
typedef FmImg Img;

/* the bytes of `len` at the physical address `phys` of the image (a range outside RAM is a bug of the test) */
static u8 *ip(Img *m, u32 phys, u32 len) {
    if (phys > PS1_RAM_SIZE || len > PS1_RAM_SIZE - phys) {
        fprintf(stderr, "Nearobj_append_pair test: 0x%X..+%u is outside RAM\n", phys, len);
        functest_check(0, "address inside RAM", __FILE__, __LINE__);
        return m->ram;
    }
    return m->ram + phys;
}
static void take(Img *m) {
    fm_save(m);
}
static void put(const Img *m) {
    fm_load(m);
}
static u32 img32(Img *m, u32 phys) {
    u32 v;

    memcpy(&v, ip(m, phys, 4), 4);
    return v;
}
static void set(Img *m, u32 phys, u32 len, U64 v) {
    u32 k;
    u8 *p = ip(m, phys, len);

    for (k = 0; k < len; k++)
        p[k] = (u8)(v >> (8 * k));
}
/* a description of the first differing byte of RAM or the scratchpad, or NULL */
static const char *same(const Img *a, const Img *b) {
    static char buf[96];
    u32 k;

    if (fm_equal(a, b))
        return NULL;
    for (k = 0; k < PS1_RAM_SIZE; k++)
        if (a->ram[k] != b->ram[k]) {
            snprintf(buf, sizeof(buf), "RAM byte 0x%X (0x%02X vs 0x%02X)", k, a->ram[k], b->ram[k]);
            return buf;
        }
    for (k = 0; k < PS1_SCRATCH_SIZE; k++)
        if (a->scr[k] != b->scr[k]) {
            snprintf(buf, sizeof(buf), "scratchpad byte 0x%X (0x%02X vs 0x%02X)", k, a->scr[k], b->scr[k]);
            return buf;
        }
    return NULL;
}

/* ps1ram helpers for the model (a PS1 address of any kind: KSEG0, KSEG1 or physical) */
static u8 *at(u32 a) {
    return ps1ram + (a & 0x1FFFFFu);
}
static u32 ld32(u32 a) {
    u32 v;

    memcpy(&v, at(a), 4);
    return v;
}
static void st32(u32 a, u32 v) {
    memcpy(at(a), &v, 4);
}
static void st16(u32 a, u32 v) {
    u16 h = (u16)v;

    memcpy(at(a), &h, 2);
}

static u32 ld16s(u32 a) { /* lh: the sign-extended halfword */
    u16 h;

    memcpy(&h, at(a), 2);
    return (u32)(s32)(s16)h;
}

typedef struct {
    unsigned a_changed, b_changed, b_after_store, f4_after_store, count_overwritten, f4_overwritten, copies, per_k[24], ge3f, empty;
} Stat;
static Stat stat;
/* control: 0 the asm; 1 the +4 word is loaded before the entry stores; 2 B is loaded before the entry n stores; 3 the halfwords are read once before the loop */
static int model_broken;

/* the asm with its registers: a0..a3 the first four arguments, sp10..sp28 the seven stack words (c, d, e, f, g, h, i) */
static s32 model(u32 a0, u32 a1, u32 a2, u32 a3, u32 sp10, u32 sp14, u32 sp18, u32 sp1c, u32 sp20, u32 sp24, u32 sp28) {
    u32 t0, t1, t2, t3, t4, t5, t6, t7, t8, t9, s0, s1, v0, v1, w0, w1, x0, x1, f4_early, b_first[2], cnt_new, f4_new, ha[3], hb[3];
    int k, j;

    t2 = a0;
    t4 = a1;
    t3 = a2;
    t8 = sp10;
    t9 = sp14;
    t6 = sp18;
    t5 = sp1c;
    s0 = sp20;
    t7 = sp24;
    s1 = sp28;
    t1 = ld32(COUNT_P);
    if (t1 >= 0x3Fu) {
        stat.ge3f++;
        return 0;
    }
    f4_early = ld32(t5 + 4);
    b_first[0] = ld32(t3);
    b_first[1] = ld32(t3 + 4);
    for (j = 0; j < 3; j++) {
        ha[j] = ld16s(t2 + 2u * (u32)j);
        hb[j] = ld16s(t3 + 2u * (u32)j);
    }
    t0 = TAB_P + t1 * 12u;
    w0 = ld32(t2);
    w1 = ld32(t2 + 4);
    x0 = model_broken == 2 ? b_first[0] : 0;
    x1 = model_broken == 2 ? b_first[1] : 0;
    st32(t0, w0);
    st32(t0 + 4, w1);
    v1 = (t6 << 24) | (t5 & 0x7FFFFFu) | t7;
    v0 = (t4 >> 2) | t8 | t9;
    st16(t0 + 6, v0);
    st32(t0 + 8, v1);
    st32(GT_P + t1 * 4u, s0);
    t1 += 1;
    t0 = TAB_P + t1 * 12u;
    w0 = ld32(t3);
    w1 = ld32(t3 + 4);
    stat.b_after_store += w0 != b_first[0] || w1 != b_first[1];
    if (model_broken == 2) {
        w0 = x0;
        w1 = x1;
    }
    st32(t0, w0);
    st32(t0 + 4, w1);
    v0 = (a3 >> 2) | t8 | t9;
    st16(t0 + 6, v0);
    st32(t0 + 8, v1);
    st32(GT_P + t1 * 4u, s0);
    a3 = model_broken == 1 ? f4_early : ld32(t5 + 4);
    stat.f4_after_store += a3 != f4_early;
    v1 = ld32(MASK_P);
    v0 = ld32(COUNT_P);
    t0 = a3 & v1;
    v0 += 2;
    cnt_new = v0;
    st32(COUNT_P, v0);
    v0 = t0 | s1;
    f4_new = v0;
    st32(t5 + 4, v0);
    if (t0 == 0) {
        stat.empty++;
        stat.count_overwritten += ld32(COUNT_P) != cnt_new;
        stat.f4_overwritten += ld32(t5 + 4) != f4_new;
        return 1;
    }
    for (k = 0; k < 0x18; k++, t0 <<= 1) {
        if (t0 > 0x7FFFFFFFu) {
            u32 mid[3];

            for (j = 0; j < 3; j++) {
                u32 xa = ld16s(t2 + 2u * (u32)j), xb = ld16s(t3 + 2u * (u32)j);

                stat.a_changed += xa != ha[j];
                stat.b_changed += xb != hb[j];
                if (model_broken == 3) {
                    xa = ha[j];
                    xb = hb[j];
                }
                mid[j] = (u32)((s32)(xa + xb) >> 1) & 0xFFFFu;
            }
            v0 = ld32(PTRS_P + 4u * (u32)k);
            st32(v0 + 0xBC, mid[0] | (mid[1] << 16));
            st32(v0 + 0xC0, mid[2]); /* the fourth halfword 0 */
            stat.copies++;
            stat.per_k[k]++;
        }
    }
    stat.count_overwritten += ld32(COUNT_P) != cnt_new;
    stat.f4_overwritten += ld32(t5 + 4) != f4_new;
    return 1;
}

/* ---- the literal rows ---- */
typedef struct {
    u32 addr, len;
    U64 val;
} Pt; /* `len` bytes of `val` (little endian) at the physical address */

typedef struct {
    const char *name;
    u32 count, mask, f4; /* Nearobj_count, Nearobj_slot_mask and the word at f + 4 before the call */
    u32 a, b, a2, b2, c, d, e, f, g, h, i; /* the eleven arguments (a, a2 and f PS1 addresses) */
    s32 ret;
    u32 copies; /* bit k: object k's default store place DST(k) gets `cw` (8 bytes) */
    U64 cw;
    Pt init[6]; /* applied after the base image */
    Pt want[16]; /* the changes the asm makes besides the copies, in this order; len 0 ends the list */
} Row;

/* the default sources: A = (0x10, 0x20, 0x30 | 0xBBAA) at SRC_P, B = (0x30, 0x40, -16 | 0xDDCC) at SRC2_P; the midpoints are (0x20, 0x30, 0x10) and the fourth halfword 0 */
#define WA 0xBBAA003000200010ULL
#define WB 0xDDCCFFF000400030ULL
#define MID 0x0000001000300020ULL
#define LINK 0x07950200u /* (7 << 24) | (0x80150200 & 0x7FFFFF) | 0x800000 */
#define ENT(n, w8, fl, lk) {TAB_P + 12u * (n), 8, w8}, {TAB_P + 12u * (n) + 6u, 2, fl}, {TAB_P + 12u * (n) + 8u, 4, lk}
#define ENT2(n, lk) ENT(n, WA, 0x2008, lk), ENT((n) + 1u, WB, 0x2010, lk)
#define GTP(n, v) {GT_P + 4u * (n), 4, v}
#define GT2(n) GTP(n, 0x02000000u), GTP((n) + 1u, 0x02000000u)
#define CNT(v) {COUNT_P, 4, v}
#define F4(v) {F_P + 4u, 4, v}
#define AR(a_, a2_, f_, i_) a_, 0x20, a2_, 0x40, 0, 0x2000, 7, f_, 0x02000000u, 0x800000u, i_
#define DEFA(i_) AR(K(SRC_P), K(SRC2_P), K(F_P), i_)
#define ALL 0xFFFFFFFFu

static const Row rows[] = {
    {"basic", 5, ALL, 0, DEFA(0), 1, 0, 0, {{0}}, {ENT2(5, LINK), GT2(5), CNT(7), F4(0)}},
    {"count 0x3F: nothing", 0x3F, ALL, ALL, DEFA(0), 0, 0, 0, {{0}}, {{0}}},
    {"count 0x3E: the last two entries", 0x3E, ALL, 0, DEFA(0), 1, 0, 0, {{0}}, {ENT2(62, LINK), GT2(62), CNT(0x40), F4(0)}},
    {"count 0x40: nothing", 0x40, ALL, ALL, DEFA(0), 0, 0, 0, {{0}}, {{0}}},
    {"count 0x41: nothing", 0x41, ALL, ALL, DEFA(0), 0, 0, 0, {{0}}, {{0}}},
    {"count 0xFFFFFFFF: nothing", ALL, ALL, ALL, DEFA(0), 0, 0, 0, {{0}}, {{0}}},
    {"only the low byte: the loop copies nothing", 2, ALL, 0xFF, DEFA(0x100), 1, 0, 0, {{0}}, {ENT2(2, LINK), GT2(2), CNT(4), F4(0x1FF)}},
    {"mask 0: no bits", 4, 0, ALL, DEFA(0x21), 1, 0, 0, {{0}}, {ENT2(4, LINK), GT2(4), CNT(6), F4(0x21)}},
    {"top bit: object 0", 5, ALL, SGN, DEFA(0), 1, 0x1, MID, {{0}}, {ENT2(5, LINK), GT2(5), CNT(7), F4(SGN)}},
    {"every object", 6, ALL, 0xFFFFFF00u, DEFA(0), 1, LOW24, MID, {{0}}, {ENT2(6, LINK), GT2(6), CNT(8), F4(0xFFFFFF00u)}},
    {"mask picks the bits", 7, 0x0F0F0F0Fu, ALL, DEFA(0), 1, 0xF0F0F0u, MID, {{0}}, {ENT2(7, LINK), GT2(7), CNT(9), F4(0x0F0F0F0Fu)}},
    {"pattern: the low byte is not cleared", 8, ALL, 0xA5A5A5A5u, DEFA(0x42), 1, 0xA5A5A5u, MID, {{0}},
     {ENT2(8, LINK), GT2(8), CNT(10), F4(0xA5A5A5E7u)}},
    {"midpoints of negative halfwords", 9, ALL, SGN, DEFA(0), 1, 0x1, 0x0000FFFE0000FFFCULL,
     {{SRC_P, 8, 0xBBAAFFFF0001FFFDULL}, {SRC2_P, 8, 0xDDCCFFFE0000FFFCULL}},
     {ENT(9, 0xBBAAFFFF0001FFFDULL, 0x2008, LINK), ENT(10, 0xDDCCFFFE0000FFFCULL, 0x2010, LINK), GT2(9), CNT(11), F4(SGN)}},
    {"midpoints at the 16-bit extremes", 10, ALL, SGN, DEFA(0), 1, 0x1, 0x0000800080007FFFULL,
     {{SRC_P, 8, 0xBBAA800080007FFFULL}, {SRC2_P, 8, 0xDDCC800180007FFFULL}},
     {ENT(10, 0xBBAA800080007FFFULL, 0x2008, LINK), ENT(11, 0xDDCC800180007FFFULL, 0x2010, LINK), GT2(10), CNT(12), F4(SGN)}},
    {"flags: b >> 2, c, d (low 16 bits)", 11, ALL, 0, K(SRC_P), 0xFFFF, K(SRC2_P), 0x10000, 0x10000, 0x8000, 7, K(F_P), 0x02000000u, 0x800000u, 0, 1, 0, 0, {{0}},
     {ENT(11, WA, 0xBFFF, LINK), ENT(12, WB, 0xC000, LINK), GT2(11), CNT(13), F4(0)}},
    {"link: e << 24, f & 0x7FFFFF (KSEG1), h", 12, ALL, 0, K(SRC_P), 0x20, K(SRC2_P), 0x40, 0, 0x2000, 0x1FF, 0xA0150200u, 0x02000000u, 0x12, 0, 1, 0, 0, {{0}},
     {ENT(12, WA, 0x2008, 0xFF150212u), ENT(13, WB, 0x2010, 0xFF150212u), GT2(12), CNT(14), F4(0)}},
    {"g into Nearobj_entry_value", 0x20, ALL, 0, K(SRC_P), 0x20, K(SRC2_P), 0x40, 0, 0x2000, 7, K(F_P), 0xDEADBEEFu, 0x800000u, 0, 1, 0, 0, {{0}},
     {ENT2(0x20, LINK), GTP(0x20, 0xDEADBEEFu), GTP(0x21, 0xDEADBEEFu), CNT(0x22), F4(0)}},
    /* overlaps */
    {"B on the entry n: loaded after its stores", 2, ALL, SGN, AR(K(SRC_P), K(TAB_P + 24), K(F_P), 0), 1, 0x1, 0x0000003000200010ULL, {{0}},
     {ENT(2, WA, 0x2008, LINK), ENT(3, 0x2008003000200010ULL, 0x2010, LINK), GT2(2), CNT(4), F4(SGN)}},
    {"A on the entry n + 1: loaded before its stores, read again in the loop", 2, ALL, SGN, AR(K(TAB_P + 36), K(SRC2_P), K(F_P), 0), 1, 0x1,
     0x0000FFF000400030ULL, {{TAB_P + 36, 8, 0x1817161514131211ULL}},
     {ENT(2, 0x1817161514131211ULL, 0x2008, LINK), ENT(3, WB, 0x2010, LINK), GT2(2), CNT(4), F4(SGN)}},
    {"+4 word on the new link word", 0, 0xFFu << 24, 0, AR(K(SRC_P), K(SRC2_P), K(TAB_P + 4), 0x11), 1, 0xE0, MID, {{0}},
     {ENT(0, WA, 0x2008, 0x078A2F4Cu), ENT(1, WB, 0x2010, 0x078A2F4Cu), {TAB_P + 8, 4, 0x07000011u}, GT2(0), CNT(2)}},
    {"+4 word on the count: the later store wins", 5, ALL, 0, AR(K(SRC_P), K(SRC2_P), K(COUNT_P - 4), 0x100), 1, 0, 0, {{0}},
     {ENT2(5, 0x078988DCu), GT2(5), CNT(0x105)}},
    {"object store onto A: the next iteration reads the change", 3, ALL, 0xC0000000u, DEFA(0), 1, 0, 0, {{PTRS_P, 4, K(SRC_P - 0xBC)}},
     {ENT2(3, LINK), GT2(3), CNT(5), F4(0xC0000000u), {SRC_P, 8, MID}, {DST(1), 8, 0x0000000000380028ULL}}},
    {"object store onto B: the next iteration reads the change", 4, ALL, 0xC0000000u, DEFA(0), 1, 0, 0, {{PTRS_P, 4, K(SRC2_P - 0xBC)}},
     {ENT2(4, LINK), GT2(4), CNT(6), F4(0xC0000000u), {SRC2_P, 8, MID}, {DST(1), 8, 0x0000002000280018ULL}}},
    {"object store onto the count word", 13, ALL, SGN, DEFA(0), 1, 0, 0, {{PTRS_P, 4, K(COUNT_P - 0xBC)}},
     {ENT2(13, LINK), GT2(13), F4(SGN), {COUNT_P, 8, MID}}},
};
#define NROWS ((int)(sizeof(rows) / sizeof(rows[0])))

static unsigned fails;
static int quiet; /* the model-only controls' reports are expected */
#define REPORT(...) do { if (!quiet) fprintf(stderr, __VA_ARGS__); } while (0)

static Img pattern; /* the whole-memory pattern every start image is built on */

static void base_image(Img *m, const Row *r) {
    static const u8 srca[8] = {0x10, 0x00, 0x20, 0x00, 0x30, 0x00, 0xAA, 0xBB};
    static const u8 srcb[8] = {0x30, 0x00, 0x40, 0x00, 0xF0, 0xFF, 0xCC, 0xDD};
    u32 k;

    fm_copy(m, &pattern);
    for (k = 0; k < 24; k++)
        set(m, PTRS_P + 4u * k, 4, K(0x150400u + 0x10u * k));
    memcpy(ip(m, SRC_P, 8), srca, 8);
    memcpy(ip(m, SRC2_P, 8), srcb, 8);
    set(m, (r->f & 0x1FFFFFu) + 4u, 4, r->f4);
    set(m, COUNT_P, 4, r->count);
    set(m, MASK_P, 4, r->mask);
    for (k = 0; k < 6 && r->init[k].len != 0; k++)
        set(m, r->init[k].addr, r->init[k].len, r->init[k].val);
}

static unsigned far_run, far_ok; /* the far-store controls of the random scenes */
static unsigned ctl_run, ctl_ok; /* the stray-store controls run / rejected (six in the windows and the two far ones per row) */

/* the stray-store control: both results get the same byte flipped at six places in the windows and (fm_far_controls) far from them in RAM and the scratchpad; they still
 * equal each other and the literal image must reject them */
static int collateral_ok(const Img *want, const Img *cs, const Img *ms) {
    static const u32 pos[6] = {COUNT_P - 8u, MASK_P + 0x18u, TAB_P + 12u * 40u + 3u, GT_P + 0x90u, PTRS_P + 0x68u, AREA_P + 0x1800u};
    static Img cm, cc;
    int p, ok = 1;

    for (p = 0; p < 6; p++) {
        cm = *ms;
        cc = *cs;
        *ip(&cm, pos[p], 1) ^= 0x5A;
        *ip(&cc, pos[p], 1) ^= 0x5A;
        ctl_run++;
        if (same(&cm, &cc) != NULL || same(&cm, want) == NULL || same(&cc, want) == NULL)
            ok = 0;
        else
            ctl_ok++;
    }
    cm = *ms;
    cc = *cs;
    ctl_ok += (unsigned)fm_far_controls(want, &cc, &cm, &ctl_run);
    return ok;
}

static void run_row(const Row *r) {
    static Img start, ms, cs, want;
    s32 rm, rc;
    u32 k;
    const char *d;

    base_image(&start, r);
    put(&start);
    rm = model(r->a, r->b, r->a2, r->b2, r->c, r->d, r->e, r->f, r->g, r->h, r->i);
    take(&ms);
    put(&start);
    rc = Nearobj_append_pair(PS1_P(u8, r->a), (s32)r->b, PS1_P(u8, r->a2), (s32)r->b2, (s32)r->c, (s32)r->d, (s32)r->e, PS1_P(u8, r->f), (s32)r->g, (s32)r->h, (s32)r->i);
    take(&cs);
    if (rm != rc || rm != r->ret) {
        REPORT("Nearobj_append_pair %s: return model %d, C %d, literal %d\n", r->name, rm, rc, r->ret);
        fails++;
    }
    if ((d = same(&cs, &ms)) != NULL) {
        REPORT("Nearobj_append_pair %s: C differs from the model: %s\n", r->name, d);
        fails++;
    }
    want = start;
    for (k = 0; k < 24; k++)
        if ((r->copies >> k) & 1u)
            set(&want, DST(k), 8, r->cw);
    for (k = 0; k < 16 && r->want[k].len != 0; k++)
        set(&want, r->want[k].addr, r->want[k].len, r->want[k].val);
    if ((d = same(&cs, &want)) != NULL) {
        REPORT("Nearobj_append_pair %s: C differs from the literal image: %s\n", r->name, d);
        if (!quiet)
            (void)fm_cmp(r->name, "the C", &want, &cs);
        fails++;
    }
    if ((d = same(&ms, &want)) != NULL) {
        REPORT("Nearobj_append_pair %s: model differs from the literal image: %s\n", r->name, d);
        fails++;
    }
    if (same(&cs, &ms) == NULL && !collateral_ok(&want, &cs, &ms)) {
        REPORT("Nearobj_append_pair %s: the collateral-store control was not rejected\n", r->name);
        fails++;
    }
}

/* ---- seeded random scenes ---- */
static u32 rng_state = 0x4306Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static u32 rnd(u32 lo, u32 hi) {
    return lo + rng() % (hi - lo + 1u);
}
/* a word biased to the values the function branches on */
static u32 word_bias(void) {
    static const u32 pick[] = {0u, ALL, SGN, 0xFFFFFF00u, 0xFFu, 0x80u, 0x7Fu, 0x100u, (SGN | 0x100u), 0xFFFFFF80u};

    switch (rng() % 6u) {
    case 0:
        return pick[rng() % 10u];
    case 1:
        return rng();
    case 2:
        return rng() & rng();
    case 3:
        return rng() | rng();
    case 4:
        return rng() | rng() | rng();
    default:
        return (rng() | rng()) & ~0xFFu;
    }
}
/* t kept inside the window s with room for 8 bytes, even */
static u32 fit(u32 t, int s) {
    u32 lo = seg[s].base, hi = seg[s].base + seg[s].len - 8u;

    if ((int)t < (int)lo)
        return lo;
    return (t > hi ? hi : t) & ~1u;
}

typedef struct {
    u32 count, mask, f4, a, a2, f, b, b2, c, d, e, g, h, i;
    int clean;
} Sc;

static unsigned kinds[16];

static void gen(Img *m, Sc *sc) {
    u32 k, n, j;
    int overlap = (rng() % 100u) < 45u;
    u32 cr = rng() % 100u;

    fm_copy(m, &pattern);
    for (n = 0; n < NSEG; n++)
        for (k = 0; k < seg[n].len; k++)
            m->ram[seg[n].base + k] = (u8)rng();
    for (k = 0; k < 24; k++)
        set(m, PTRS_P + 4u * k, 4, K(0x150400u + 0x10u * (rng() % 4u == 0 ? rnd(0, 23) : k)));
    sc->count = cr < 62 ? rnd(0, 0x3D) : cr < 70 ? rnd(0x3E, 0x3F) : cr < 85 ? rnd(0x40, 0x41) : cr < 90 ? rng() | 0x40u : rnd(0, 0x3E);
    sc->mask = rng() % 3u == 0 ? ALL : word_bias();
    sc->f4 = overlap ? (rng() | rng() | SGN) & (rng() % 2u ? ALL : ~0xFFu) : word_bias();
    sc->a = K(SRC_P + 2u * rnd(0, 4));
    sc->a2 = K(SRC2_P + 2u * rnd(0, 4));
    sc->f = K(F_P + 4u * rnd(0, 15));
    sc->b = rng() % 3u == 0 ? rng() : rnd(0, 0x40) * 4u;
    sc->b2 = rng() % 3u == 0 ? rng() : rnd(0, 0x40) * 4u;
    sc->c = rng() % 2u ? 0 : rng() & 0xF0F0u;
    sc->d = rng() % 2u ? rnd(0, 1) * 0x2000u : rng();
    sc->e = rng() % 4u == 0 ? rng() : rnd(0, 0xFF);
    sc->g = rng();
    sc->h = rng() % 3u == 0 ? 0x800000u : rng() & (SGN | 0xFF00FFu);
    sc->i = rng() % 2u ? 0 : word_bias() & 0xFFFFu;
    sc->clean = 1;
    n = sc->count < 0x3F ? sc->count : rnd(0, 0x3E);
    if (overlap) {
        u32 pick = rng() % 12u;

        sc->clean = 0;
        kinds[pick]++;
        switch (pick) {
        case 0: /* A on entry n, entry n + 1 or near them */
            sc->a = K(fit(TAB_P + 12u * n + (u32)rnd(0, 14) * 2u - 6u, S_TAB));
            break;
        case 1: /* B on entry n or near it (loaded after its stores) */
            sc->a2 = K(fit(TAB_P + 12u * n + (u32)rnd(0, 14) * 2u - 6u, S_TAB));
            break;
        case 2: /* A or B on Nearobj_entry_value[n] / [n + 1] */
            if (rng() % 2u)
                sc->a = K(fit(GT_P + 4u * n + (u32)rnd(0, 4) * 2u - 4u, S_GT));
            else
                sc->a2 = K(fit(GT_P + 4u * n + (u32)rnd(0, 4) * 2u - 4u, S_GT));
            break;
        case 3: /* A or B on the count or the mask */
        {
            u32 base = rng() % 2u ? COUNT_P : MASK_P;
            u32 at_ = K(fit(base + (u32)rnd(0, 6) * 2u - 8u, base == COUNT_P ? S_COUNT : S_MASK));

            if (rng() % 2u)
                sc->a = at_;
            else
                sc->a2 = at_;
        } break;
        case 4: /* the +4 word on a word of entry n or n + 1 */
            sc->f = K(fit(TAB_P + 12u * n + 4u * rnd(0, 6), S_TAB) - 4u);
            break;
        case 5: /* the +4 word on Nearobj_entry_value[n] / [n + 1] */
            sc->f = K(fit(GT_P + 4u * n + 4u * rnd(0, 1), S_GT) - 4u);
            break;
        case 6: /* the +4 word on the count or the mask */
            sc->f = rng() % 2u ? K(COUNT_P - 4u) : K(MASK_P - 4u);
            break;
        case 7: /* A or B on the +4 word, or the record's words */
            sc->f = K(F_P + 4u * rnd(1, 15));
            if (rng() % 2u)
                sc->a = K((sc->f & 0x1FFFFFu) + 4u + (u32)rnd(0, 3) * 2u - 4u);
            else
                sc->a2 = K((sc->f & 0x1FFFFFu) + 4u + (u32)rnd(0, 3) * 2u - 4u);
            break;
        case 8: /* objects' stores on A or B */
            for (j = 0; j < 3; j++)
                set(m, PTRS_P + 4u * rnd(0, 23), 4,
                    K(fit(((rng() % 2u ? sc->a : sc->a2) & 0x1FFFFFu) + (u32)rnd(0, 14) - 7u, S_AREA) - 0xBCu + rng() % 2u));
            break;
        case 9: /* objects' stores on the +4 word */
            for (j = 0; j < 3; j++)
                set(m, PTRS_P + 4u * rnd(0, 23), 4, K(fit((sc->f & 0x1FFFFFu) + 4u + (u32)rnd(0, 14) - 7u, S_AREA) - 0xBCu + rng() % 2u));
            break;
        case 10: /* objects' stores on the count, the mask, the new entries and their Nearobj_entry_value words */
            for (j = 0; j < 3; j++) {
                u32 t, r = rng() % 4u;

                if (r == 0)
                    t = fit(COUNT_P + (u32)rnd(0, 10) - 7u, S_COUNT);
                else if (r == 1)
                    t = fit(MASK_P + (u32)rnd(0, 10) - 7u, S_MASK);
                else if (r == 2)
                    t = fit(TAB_P + 12u * n + (u32)rnd(0, 30) - 7u, S_TAB);
                else
                    t = fit(GT_P + 4u * n + (u32)rnd(0, 14) - 7u, S_GT);
                set(m, PTRS_P + 4u * rnd(0, 23), 4, K(t - 0xBCu + rng() % 2u));
            }
            break;
        default: /* A and B at a changing place and the +4 word on it */
            sc->f = K(F_P + 4u * rnd(1, 15));
            sc->a = K((sc->f & 0x1FFFFFu) + 4u);
            sc->a2 = K((sc->f & 0x1FFFFFu) + 8u);
            break;
        }
    }
    set(m, (sc->f & 0x1FFFFFu) + 4u, 4, sc->f4);
    set(m, COUNT_P, 4, sc->count);
    set(m, MASK_P, 4, sc->mask);
    /* a record word the +4 store reaches must be word aligned on the PS1: f is, by construction */
}

/* the construction from the description (clean scenes: nothing overlaps) */
static s32 construct(const Img *st, const Sc *sc, Img *want) {
    static Img tmp;
    u8 sa[8], sb[8];
    u32 n = sc->count, bits, k, entry, j, mid[3];

    *want = *st;
    if (n >= 0x3Fu)
        return 0;
    tmp = *st;
    memcpy(sa, ip(&tmp, sc->a & 0x1FFFFFu, 8), 8);
    memcpy(sb, ip(&tmp, sc->a2 & 0x1FFFFFu, 8), 8);
    entry = TAB_P + 12u * n;
    memcpy(ip(want, entry, 6), sa, 6);
    set(want, entry + 6u, 2, ((sc->b >> 2) | sc->c | sc->d) & 0xFFFFu);
    set(want, entry + 8u, 4, (sc->e << 24) | (sc->f & 0x7FFFFFu) | sc->h);
    set(want, GT_P + 4u * n, 4, sc->g);
    memcpy(ip(want, entry + 12u, 6), sb, 6);
    set(want, entry + 18u, 2, ((sc->b2 >> 2) | sc->c | sc->d) & 0xFFFFu);
    set(want, entry + 20u, 4, (sc->e << 24) | (sc->f & 0x7FFFFFu) | sc->h);
    set(want, GT_P + 4u * n + 4u, 4, sc->g);
    set(want, COUNT_P, 4, n + 2u);
    bits = sc->f4 & sc->mask;
    set(want, (sc->f & 0x1FFFFFu) + 4u, 4, bits | sc->i);
    for (j = 0; j < 3; j++) {
        s32 xa = (s16)(sa[2 * j] | ((u32)sa[2 * j + 1] << 8)), xb = (s16)(sb[2 * j] | ((u32)sb[2 * j + 1] << 8));

        mid[j] = (u32)((xa + xb) >> 1) & 0xFFFFu;
    }
    for (k = 0; k < 24; k++)
        if ((bits << k) >> 31) {
            u32 o = (img32(&tmp, PTRS_P + 4u * k) & 0x1FFFFFu) + 0xBCu;

            set(want, o, 4, mid[0] | (mid[1] << 16));
            set(want, o + 4u, 4, mid[2]);
        }
    return 1;
}

void functest_Nearobj_append_pair(void) {
    static Img saved, start, ms, cs, want;
    static Sc sc;
    int i, k, ctl_i;
    unsigned cleans = 0, ovl = 0, before;
    const Row *ctl[3] = {NULL, NULL, NULL};
    s32 rm, rc;

    fm_save(&saved);
    fm_pattern();
    fm_save(&pattern);
    FT_CHECK(PS1_A(ps1ram + COUNT_P) == K(COUNT_P));
    for (i = 0; i < NROWS; i++) {
        run_row(&rows[i]);
        if (strstr(rows[i].name, "+4 word on the new link word") != NULL)
            ctl[0] = &rows[i];
        if (strstr(rows[i].name, "B on the entry n") != NULL)
            ctl[1] = &rows[i];
        if (strstr(rows[i].name, "object store onto A") != NULL)
            ctl[2] = &rows[i];
    }
    /* the model-only controls: a model that loads the +4 word, or B, before the entry stores, or reads the halfwords once before the loop, must be reported by
     * the literal rows built for it */
    for (ctl_i = 0; ctl_i < 3; ctl_i++) {
        FT_CHECK(ctl[ctl_i] != NULL);
        before = fails;
        model_broken = ctl_i + 1;
        quiet = 1;
        run_row(ctl[ctl_i]);
        quiet = 0;
        model_broken = 0;
        FT_CHECK(fails > before);
        fails = before;
    }

    FT_CHECK(ctl_run == 8u * (unsigned)NROWS && ctl_ok == ctl_run);
    memset(&stat, 0, sizeof(stat));
    for (k = 0; k < 30000; k++) {
        gen(&start, &sc);
        put(&start);
        rm = model(sc.a, sc.b, sc.a2, sc.b2, sc.c, sc.d, sc.e, sc.f, sc.g, sc.h, sc.i);
        take(&ms);
        put(&start);
        rc = Nearobj_append_pair(PS1_P(u8, sc.a), (s32)sc.b, PS1_P(u8, sc.a2), (s32)sc.b2, (s32)sc.c, (s32)sc.d, (s32)sc.e, PS1_P(u8, sc.f), (s32)sc.g, (s32)sc.h,
                           (s32)sc.i);
        take(&cs);
        if (rm != rc) {
            fprintf(stderr, "Nearobj_append_pair random case %d: return model %d, C %d\n", k, rm, rc);
            fails++;
        }
        if (same(&cs, &ms) != NULL) {
            fprintf(stderr, "Nearobj_append_pair random case %d: C differs from the model: %s (a 0x%X a2 0x%X f 0x%X count 0x%X)\n", k, same(&cs, &ms), sc.a, sc.a2, sc.f,
                    sc.count);
            fails++;
        }
        if (sc.clean) {
            cleans++;
            rm = construct(&start, &sc, &want);
            if (rc != rm || same(&cs, &want) != NULL || same(&ms, &want) != NULL) {
                fprintf(stderr, "Nearobj_append_pair random case %d: differs from the construction (%s)\n", k, same(&cs, &want) ? same(&cs, &want) : "return");
                fails++;
            } else if (k % 100 == 0) {
                static Img fc, fm_;

                fc = cs;
                fm_ = ms;
                far_ok += (unsigned)fm_far_controls(&want, &fc, &fm_, &far_run);
            }
        } else
            ovl++;
    }
    printf("Nearobj_append_pair: %u clean, %u overlap scenes; ge3f %u, empty %u, copies %u, a_changed %u, b_changed %u, b_after_store %u, f4_after_store %u, count_overwritten %u, "
           "f4_overwritten %u\n",
           cleans, ovl, stat.ge3f, stat.empty, stat.copies, stat.a_changed, stat.b_changed, stat.b_after_store, stat.f4_after_store, stat.count_overwritten,
           stat.f4_overwritten);
    FT_CHECK(stat.ge3f > 3000 && stat.empty > 1000);
    FT_CHECK(stat.a_changed > 100 && stat.b_changed > 100 && stat.b_after_store > 100 && stat.f4_after_store > 100 && stat.count_overwritten > 100 &&
             stat.f4_overwritten > 100);
    for (k = 0; k < 24; k++)
        FT_CHECK(stat.per_k[k] > 2000);
    for (k = 0; k < 12; k++)
        FT_CHECK(kinds[k] > 300);
    FT_CHECK(far_run >= 300 && far_ok == far_run);
    FT_CHECK(fails == 0);
    printf("Nearobj_append_pair: %u stray-store controls of the rows and %u far-store controls of the scenes, all rejected\n", ctl_run, far_run);
    fm_load(&saved);
}
