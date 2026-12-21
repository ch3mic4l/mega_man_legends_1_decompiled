/* DATA-OK: test fixtures, not game data. The hex literals are table addresses, record offsets, masks and expected words derived by hand from the asm. */
/* Equivalence test of the MATCHING `Nearobj_append_single` (src/main/nearobj_table.c): appends one record to the near-object table Nearobj_table (12 bytes each, the count
 * Nearobj_count, at most 0x40) and marks objects. The asm is Nearobj_append_single.s of the matching build's split. With A the source (a0), f the record (the sixth argument,
 * stack +0x14), n the count:
 *
 *   - n >= 0x40: return 0, nothing is stored; else
 *   - the 8 bytes at A (any alignment) are loaded as two words BEFORE any store and stored to entry n (12 n + Nearobj_table), then the halfword at entry +6 =
 *     (b >> 2 logical) | c | d (low 16 bits), the word at +8 = (e << 24) | (f & 0x7FFFFF) | h, and Nearobj_entry_value[n] = g (the seventh argument);
 *   - a3 = the word at f + 4 (loaded AFTER those stores), mask = Nearobj_slot_mask, the count is loaded again and stored n + 1, bits = a3 & mask, when bit 7 of bits is
 *     set the low byte is cleared; the word at f + 4 is stored bits | i (after the count store), the delay slot of the branch on bits == 0: it is stored in both
 *     cases; bits == 0: return 1;
 *   - otherwise for k = 0..23 (bits shifted left by one after each): when bits > 0x7FFFFFFF the pointer Nearobj_slot_records[k] is loaded, then the 8 bytes at A are
 *     loaded AGAIN (a store of an earlier iteration, or the stores above, may have changed them) and stored at pointer + 0xBC; return 1.
 *
 * What the memory is: the test works on one image of six windows of `ps1ram` (the count and mask words with 0x10 bytes before and 0x20 after them, the table, the
 * Nearobj_entry_value words, the 24 object pointers, and an area of 0x2000 bytes at 0x150000 for the source, the record and the objects); `take`/`put` copy it, the model
 * and the C run on the same start snapshot.
 *
 * Two independent expectations: (1) the literal rows `rows` (arguments, the initial words and the complete expected changes: every byte of every window not listed
 * stays as it was; written from the description above, not from the C), run as: model == literal image == C on the complete image and the return value. The rows
 * include the overlaps that fix the order of loads and stores: the source on the new entry (the 8 bytes loaded first, loaded again in the loop after the entry's
 * own stores), on the Nearobj_entry_value word and on the count word (changed before the loop), the record's +4 word on the new entry's link word, on a word of the entry,
 * on Nearobj_entry_value[n], on the count (the later store wins) and on the mask, the source on the record's +4 word (stored before the loop), an object's +0xBC store on the
 * source (the next iteration reads the changed bytes), on the record's +4 word, on the count word and on the object pointers (the next pointer is read after the
 * store); (2) `model()`, the asm with its registers over `ps1ram` (every load sees the stores before it); on random scenes (seeded) the C and the model must agree on
 * the image, and for the scenes without an overlap a construction from the description above (`construct`) is the literal too. Counters assert that the random
 * scenes reach every path (count >= 0x40, the low byte cleared, an empty mask, each of the 24 objects, a source changed between the reads, the +4 word changed
 * between the stores and the load, the count and the +4 word overwritten by a later store). The collateral-store control applies a stray store to both results of
 * every row (they stay equal, the literal image must reject them) and the model-only control (a model that loads the +4 word before the entry stores) must make
 * the literal rows fail. Hand mutations of the C under test that this test fails are listed in the commit.
 * What no scene can show: the object pointers are valid RAM addresses (the asm reads a pointer for every set bit; the bits whose pointer is garbage are not
 * reachable by the game), a record address that is not word aligned (the asm's lw would fault), and a pointer into the pointer table other than the one row.
 * Domain of the `f & 0x7FFFFF` check: `f` is a main-RAM address (KSEG0/KSEG1) in every row and scene, and the six windows hold no scratchpad. For such an `f`
 * bit 23 is never set (the +4 word is dereferenced, and an address with bit 23 set is outside RAM), so a mask widened to 0xFFFFFF is equivalent HERE and this test
 * does not catch it. A scratchpad `f` (0x1F800000 + off, supported by `ps1ram`) would show the difference (link 0x01000100 against 0x01800100 for
 * `f` = SCRATCHPAD(0x100), e = 1, h = 0); no such fixture exists, and the production mask 0x7FFFFF is the asm's. */
#include "functest.h"

#include "common.h"
#include "nearobj.h"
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
#define IMG_LEN (0x30u + 0x30u + 0x300u + 0x100u + 0x70u + 0x2000u)

typedef struct {
    u8 b[IMG_LEN];
} Img;

/* the bytes of `len` at the physical address `phys` of the image (a range that is not inside one window is a bug of the test) */
static u8 *ip(Img *m, u32 phys, u32 len) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        if (phys >= seg[s].base && phys + len <= seg[s].base + seg[s].len)
            return m->b + off + (phys - seg[s].base);
        off += seg[s].len;
    }
    fprintf(stderr, "Nearobj_append_single test: 0x%X..+%u is outside the windows\n", phys, len);
    functest_check(0, "address inside the windows", __FILE__, __LINE__);
    return m->b;
}
static void take(Img *m) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        memcpy(m->b + off, ps1ram + seg[s].base, seg[s].len);
        off += seg[s].len;
    }
}
static void put(const Img *m) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        memcpy(ps1ram + seg[s].base, m->b + off, seg[s].len);
        off += seg[s].len;
    }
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
/* a window description of the first differing byte, or NULL */
static const char *same(const Img *a, const Img *b) {
    static char buf[96];
    u32 s, k, off = 0;

    for (s = 0; s < NSEG; s++) {
        for (k = 0; k < seg[s].len; k++)
            if (a->b[off + k] != b->b[off + k]) {
                snprintf(buf, sizeof(buf), "byte 0x%X (0x%02X vs 0x%02X)", seg[s].base + k, a->b[off + k], b->b[off + k]);
                return buf;
            }
        off += seg[s].len;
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

typedef struct {
    unsigned a_changed, f4_after_store, count_overwritten, f4_overwritten, copies, per_k[24], ge40, bit7, empty;
} Stat;
static Stat stat;
static int model_broken; /* control: the model loads the +4 word before the entry stores */

/* the asm with its registers: a0..a3 the first four arguments, sp10..sp20 the five stack words (e, f, g, h, i) */
static s32 model(u32 a0, u32 a1, u32 a2, u32 a3, u32 sp10, u32 sp14, u32 sp18, u32 sp1c, u32 sp20) {
    u32 t0, t1, t2, t3, t4, t5, t6, t7, t8, v0, v1, w0, w1, f4_early, a_first[2], cnt_new, f4_new;
    int k;

    t3 = a0;
    t1 = a1;
    t0 = ld32(COUNT_P);
    t5 = sp10;
    t4 = sp14;
    t7 = sp18;
    t6 = sp1c;
    t8 = sp20;
    t2 = a2;
    if (t0 >= 0x40) {
        stat.ge40++;
        return 0;
    }
    f4_early = ld32(t4 + 4);
    v1 = TAB_P + t0 * 12u;
    w0 = ld32(t3);
    w1 = ld32(t3 + 4);
    a_first[0] = w0;
    a_first[1] = w1;
    st32(v1, w0);
    st32(v1 + 4, w1);
    v0 = (t1 >> 2) | t2 | a3;
    st16(v1 + 6, v0);
    v0 = (t5 << 24) | (t4 & 0x7FFFFFu) | t6;
    st32(v1 + 8, v0);
    st32(GT_P + t0 * 4u, t7);
    a3 = model_broken ? f4_early : ld32(t4 + 4);
    stat.f4_after_store += a3 != f4_early;
    v1 = ld32(MASK_P);
    v0 = ld32(COUNT_P);
    t0 = a3 & v1;
    v0 += 1;
    cnt_new = v0;
    st32(COUNT_P, v0);
    if (t0 & 0x80u) {
        t0 &= 0xFFFFFF00u;
        stat.bit7++;
    }
    v0 = t0 | t8;
    f4_new = v0;
    st32(t4 + 4, v0);
    if (t0 == 0) {
        stat.empty++;
        stat.count_overwritten += ld32(COUNT_P) != cnt_new;
        stat.f4_overwritten += ld32(t4 + 4) != f4_new;
        return 1;
    }
    for (k = 0; k < 0x18; k++, t0 <<= 1) {
        if (t0 > 0x7FFFFFFFu) {
            v0 = ld32(PTRS_P + 4u * (u32)k);
            v1 = ld32(t3);
            w1 = ld32(t3 + 4);
            stat.a_changed += v1 != a_first[0] || w1 != a_first[1];
            st32(v0 + 0xBC, v1);
            st32(v0 + 0xC0, w1);
            stat.copies++;
            stat.per_k[k]++;
        }
    }
    stat.count_overwritten += ld32(COUNT_P) != cnt_new;
    stat.f4_overwritten += ld32(t4 + 4) != f4_new;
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
    u32 a, f, b, c, d, e, g, h, i; /* the nine arguments (a and f PS1 addresses) */
    s32 ret;
    u32 copies; /* bit k: object k's default store place DST(k) gets `cw` (8 bytes) */
    U64 cw;
    Pt init[6]; /* applied after the base image */
    Pt want[12]; /* the changes the asm makes besides the copies, in this order; len 0 ends the list */
} Row;

#define W 0x8877665544332211ULL /* the default source: 11 22 33 44 55 66 77 88 | 99 AA BB CC */
#define ENT(n, w8, fl, lk) {TAB_P + 12u * (n), 8, w8}, {TAB_P + 12u * (n) + 6u, 2, fl}, {TAB_P + 12u * (n) + 8u, 4, lk}
#define GTP(n, v) {GT_P + 4u * (n), 4, v}
#define CNT(v) {COUNT_P, 4, v}
#define F4(v) {F_P + 4u, 4, v}
#define AR(a_, f_, i_) a_, f_, 0x20, 0, 0x2000, 7, 0x02000000u, 0x800000u, i_
#define DEFA(i_) AR(K(SRC_P), K(F_P), i_)
#define ALL 0xFFFFFFFFu

static const Row rows[] = {
    {"basic", 5, ALL, 0, DEFA(0), 1, 0, 0, {{0}}, {ENT(5, W, 0x2008, 0x07950200u), GTP(5, 0x02000000u), CNT(6), F4(0)}},
    {"count 0x40: nothing", 0x40, ALL, ALL, DEFA(0), 0, 0, 0, {{0}}, {{0}}},
    {"count 0x41: nothing", 0x41, ALL, ALL, DEFA(0), 0, 0, 0, {{0}}, {{0}}},
    {"count 0xFFFFFFFF: nothing", ALL, ALL, ALL, DEFA(0), 0, 0, 0, {{0}}, {{0}}},
    {"count 0x3F: the last entry", 0x3F, ALL, 0, DEFA(0), 1, 0, 0, {{0}}, {ENT(63, W, 0x2008, 0x07950200u), GTP(63, 0x02000000u), CNT(0x40), F4(0)}},
    {"bit 7: low byte cleared, i ORed", 0, ALL, 0xFF, DEFA(0x55), 1, 0, 0, {{0}}, {ENT(0, W, 0x2008, 0x07950200u), GTP(0, 0x02000000u), CNT(1), F4(0x55)}},
    {"bit 7 and bit 8", 1, ALL, 0x180, DEFA(0x0F), 1, 0x800000u, W, {{0}}, {ENT(1, W, 0x2008, 0x07950200u), GTP(1, 0x02000000u), CNT(2), F4(0x10F)}},
    {"only the low byte, bit 7 clear: the loop copies nothing", 2, ALL, 0x7F, DEFA(0x100), 1, 0, 0, {{0}},
     {ENT(2, W, 0x2008, 0x07950200u), GTP(2, 0x02000000u), CNT(3), F4(0x17F)}},
    {"bit 7 alone: cleared, no loop", 3, ALL, 0x80, DEFA(0), 1, 0, 0, {{0}}, {ENT(3, W, 0x2008, 0x07950200u), GTP(3, 0x02000000u), CNT(4), F4(0)}},
    {"mask 0: no bits", 4, 0, ALL, DEFA(0x21), 1, 0, 0, {{0}}, {ENT(4, W, 0x2008, 0x07950200u), GTP(4, 0x02000000u), CNT(5), F4(0x21)}},
    {"top bit: object 0", 5, ALL, SGN, DEFA(0), 1, 0x1, W, {{0}}, {ENT(5, W, 0x2008, 0x07950200u), GTP(5, 0x02000000u), CNT(6), F4(SGN)}},
    {"every object", 6, ALL, 0xFFFFFF00u, DEFA(0), 1, LOW24, W, {{0}},
     {ENT(6, W, 0x2008, 0x07950200u), GTP(6, 0x02000000u), CNT(7), F4(0xFFFFFF00u)}},
    {"mask picks the bits", 7, 0x0F0F0F0Fu, ALL, DEFA(0), 1, 0xF0F0F0u, W, {{0}},
     {ENT(7, W, 0x2008, 0x07950200u), GTP(7, 0x02000000u), CNT(8), F4(0x0F0F0F0Fu)}},
    {"pattern with bit 7: cleared", 8, ALL, 0xA5A5A5A5u, DEFA(0x42), 1, 0xA5A5A5u, W, {{0}},
     {ENT(8, W, 0x2008, 0x07950200u), GTP(8, 0x02000000u), CNT(9), F4(0xA5A5A542u)}},
    {"source at +1", 9, ALL, SGN, AR(K(SRC_P + 1), K(F_P), 0), 1, 0x1, 0x9988776655443322ULL, {{0}},
     {ENT(9, 0x9988776655443322ULL, 0x2008, 0x07950200u), GTP(9, 0x02000000u), CNT(10), F4(SGN)}},
    {"source at +2", 15, ALL, SGN, AR(K(SRC_P + 2), K(F_P), 0), 1, 0x1, 0xAA99887766554433ULL, {{0}},
     {ENT(15, 0xAA99887766554433ULL, 0x2008, 0x07950200u), GTP(15, 0x02000000u), CNT(16), F4(SGN)}},
    {"source at +3, two objects", 10, ALL, 0xC0000000u, AR(K(SRC_P + 3), K(F_P), 0), 1, 0x3, 0xBBAA998877665544ULL, {{0}},
     {ENT(10, 0xBBAA998877665544ULL, 0x2008, 0x07950200u), GTP(10, 0x02000000u), CNT(11), F4(0xC0000000u)}},
    {"flags: b >> 2, c, d (low 16 bits)", 11, ALL, 0, K(SRC_P), K(F_P), 0xFFFF, 0x10000, 0x8000, 7, 0x02000000u, 0x800000u, 0, 1, 0, 0, {{0}},
     {ENT(11, W, 0xBFFF, 0x07950200u), GTP(11, 0x02000000u), CNT(12), F4(0)}},
    {"link: e << 24, f & 0x7FFFFF (KSEG1), h", 12, ALL, 0, K(SRC_P), 0xA0150200u, 0x20, 0, 0x2000, 0x1FF, 0x02000000u, 0x12, 0, 1, 0, 0, {{0}},
     {ENT(12, W, 0x2008, 0xFF150212u), GTP(12, 0x02000000u), CNT(13), F4(0)}},
    {"g into Nearobj_entry_value", 0x20, ALL, 0, K(SRC_P), K(F_P), 0x20, 0, 0x2000, 7, 0xDEADBEEFu, 0x800000u, 0, 1, 0, 0, {{0}},
     {ENT(0x20, W, 0x2008, 0x07950200u), GTP(0x20, 0xDEADBEEFu), CNT(0x21), F4(0)}},
    /* overlaps */
    {"source on the new entry: re-read in the loop", 2, ALL, SGN, AR(K(TAB_P + 24), K(F_P), 0), 1, 0x1, 0x2008060504030201ULL,
     {{TAB_P + 24, 8, 0x0807060504030201ULL}, {TAB_P + 32, 4, 0x0C0B0A09u}},
     {ENT(2, 0x0807060504030201ULL, 0x2008, 0x07950200u), GTP(2, 0x02000000u), CNT(3), F4(SGN)}},
    {"source at entry + 4: re-read sees flags and link", 3, ALL, SGN, AR(K(TAB_P + 40), K(F_P), 0), 1, 0x1, 0x0795020020081A19ULL,
     {{TAB_P + 36, 8, 0x1817161514131211ULL}, {TAB_P + 44, 4, 0x1C1B1A19u}},
     {ENT(3, 0x1C1B1A1918171615ULL, 0x2008, 0x07950200u), GTP(3, 0x02000000u), CNT(4), F4(SGN)}},
    {"+4 word on the new link word", 0, (0xFFu << 24), 0, K(SRC_P), K(TAB_P + 4), 0x20, 0, 0x2000, 1, 0x02000000u, 0x800000u, 0x11, 1, 0x80, W, {{0}},
     {ENT(0, W, 0x2008, 0x01000011u), GTP(0, 0x02000000u), CNT(1)}},
    {"+4 word on Nearobj_entry_value[n]", 4, ALL, 0, K(SRC_P), K(GT_P + 12), 0x20, 0, 0x2000, 7, 0xC0000080u, 0x800000u, 3, 1, 0x3, W, {{0}},
     {ENT(4, W, 0x2008, 0x078A32ECu), GTP(4, 0xC0000003u), CNT(5)}},
    {"+4 word on the count: the later store wins", 5, ALL, 0, K(SRC_P), K(COUNT_P - 4), 0x20, 0, 0x2000, 7, 0x02000000u, 0x800000u, 0x100, 1, 0, 0, {{0}},
     {ENT(5, W, 0x2008, 0x078988DCu), GTP(5, 0x02000000u), CNT(0x105)}},
    {"+4 word on the mask", 6, 0xFFFF0080u, 0, K(SRC_P), K(MASK_P - 4), 0x20, 0, 0x2000, 7, 0x02000000u, 0x800000u, 0x21, 1, 0xFFFF, W, {{0}},
     {ENT(6, W, 0x2008, 0x07898794u), GTP(6, 0x02000000u), CNT(7), {MASK_P, 4, 0xFFFF0021u}}},
    {"source on the +4 word", 9, ALL, (SGN | 0x100u), AR(K(F_P + 4), K(F_P), 3), 1, 0x800001u, 0xCAFEBABE80000103ULL, {{F_P + 8, 4, 0xCAFEBABEu}},
     {ENT(9, 0xCAFEBABE80000100ULL, 0x2008, 0x07950200u), GTP(9, 0x02000000u), CNT(10), F4((SGN | 0x103u))}},
    {"object store onto the next pointers", 10, ALL, 0xE0000000u, AR(K(SRC_P), K(F_P), 0), 1, 0, 0,
     {{PTRS_P, 4, K(PTRS_P + 4 - 0xBC)}, {SRC_P, 8, 0x8015090080150800ULL}},
     {ENT(10, 0x8015090080150800ULL, 0x2008, 0x07950200u), GTP(10, 0x02000000u), CNT(11), F4(0xE0000000u), {PTRS_P + 4, 8, 0x8015090080150800ULL},
      {0x1508BCu, 8, 0x8015090080150800ULL}, {0x1509BCu, 8, 0x8015090080150800ULL}}},
    {"object store onto the source: the next copy reads the change", 11, ALL, 0xC0000000u, AR(K(SRC_P), K(F_P), 0), 1, 0x2, 0x8877665588776655ULL,
     {{PTRS_P, 4, K(SRC_P - 4 - 0xBC)}},
     {ENT(11, W, 0x2008, 0x07950200u), GTP(11, 0x02000000u), CNT(12), F4(0xC0000000u), {SRC_P - 4, 8, W}}},
    {"object store onto the +4 word", 12, ALL, SGN, AR(K(SRC_P), K(F_P), 7), 1, 0, 0, {{PTRS_P, 4, K(F_P + 4 - 0xBC)}},
     {ENT(12, W, 0x2008, 0x07950200u), GTP(12, 0x02000000u), CNT(13), {F_P + 4, 8, W}}},
    {"object store onto the count", 13, ALL, SGN, AR(K(SRC_P), K(F_P), 0), 1, 0, 0, {{PTRS_P, 4, K(COUNT_P - 0xBC)}},
     {ENT(13, W, 0x2008, 0x07950200u), GTP(13, 0x02000000u), F4(SGN), {COUNT_P, 8, W}}},
    {"source on Nearobj_entry_value[n]", 4, ALL, SGN, AR(K(GT_P + 16), K(F_P), 0), 1, 0x1, 0x2468ACE002000000ULL,
     {{GT_P + 16, 4, 0x13579BDFu}, {GT_P + 20, 4, 0x2468ACE0u}},
     {ENT(4, 0x2468ACE013579BDFULL, 0x2008, 0x07950200u), GTP(4, 0x02000000u), CNT(5), F4(SGN)}},
    {"source on the count word", 14, ALL, SGN, AR(K(COUNT_P - 2), K(F_P), 0), 1, 0x1, 0xA5A50000000FA5A5ULL, {{0}},
     {ENT(14, 0xA5A50000000EA5A5ULL, 0x2008, 0x07950200u), GTP(14, 0x02000000u), CNT(15), F4(SGN)}},
    {"+4 word on a word of the new entry", 6, ALL, 0, K(SRC_P), K(TAB_P + 72), 0x20, 0, 0x2000, 7, 0x02000000u, 0x800000u, 8, 1, 0x661004u, W, {{0}},
     {{TAB_P + 72, 8, 0x2008665D44332211ULL}, {TAB_P + 80, 4, 0x078A2F90u}, GTP(6, 0x02000000u), CNT(7)}},
};
#define NROWS ((int)(sizeof(rows) / sizeof(rows[0])))

static unsigned fails;
static int quiet; /* the model-only control's reports are expected */
#define REPORT(...) do { if (!quiet) fprintf(stderr, __VA_ARGS__); } while (0)

static void base_image(Img *m, const Row *r) {
    static const u8 srcb[12] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC};
    u32 k;

    memset(m->b, 0xA5, IMG_LEN);
    for (k = 0; k < 24; k++)
        set(m, PTRS_P + 4u * k, 4, K(0x150400u + 0x10u * k));
    memcpy(ip(m, SRC_P, 12), srcb, 12);
    set(m, (r->f & 0x1FFFFFu) + 4u, 4, r->f4);
    set(m, COUNT_P, 4, r->count);
    set(m, MASK_P, 4, r->mask);
    for (k = 0; k < 6 && r->init[k].len != 0; k++)
        set(m, r->init[k].addr, r->init[k].len, r->init[k].val);
}

/* the stray-store control: both results get the same byte flipped at six places; they still equal each other and the literal image must reject them */
static int collateral_ok(const Img *want, const Img *cs, const Img *ms) {
    static const u32 pos[6] = {COUNT_P - 8u, MASK_P + 0x18u, TAB_P + 12u * 40u + 3u, GT_P + 0x90u, PTRS_P + 0x68u, AREA_P + 0x1800u};
    static Img cm, cc;
    int p, ok = 1;

    for (p = 0; p < 6; p++) {
        cm = *ms;
        cc = *cs;
        *ip(&cm, pos[p], 1) ^= 0x5A;
        *ip(&cc, pos[p], 1) ^= 0x5A;
        if (same(&cm, &cc) != NULL || same(&cm, want) == NULL || same(&cc, want) == NULL)
            ok = 0;
    }
    return ok;
}

static void run_row(const Row *r) {
    static Img start, ms, cs, want;
    s32 rm, rc;
    u32 k;
    const char *d;

    base_image(&start, r);
    put(&start);
    rm = model(r->a, r->b, r->c, r->d, r->e, r->f, r->g, r->h, r->i);
    take(&ms);
    put(&start);
    rc = Nearobj_append_single(PS1_P(u8, r->a), (s32)r->b, (s32)r->c, (s32)r->d, (s32)r->e, PS1_P(u8, r->f), (s32)r->g, (s32)r->h, (s32)r->i);
    take(&cs);
    if (rm != rc || rm != r->ret) {
        REPORT("Nearobj_append_single %s: return model %d, C %d, literal %d\n", r->name, rm, rc, r->ret);
        fails++;
    }
    if ((d = same(&cs, &ms)) != NULL) {
        REPORT("Nearobj_append_single %s: C differs from the model: %s\n", r->name, d);
        fails++;
    }
    want = start;
    for (k = 0; k < 24; k++)
        if ((r->copies >> k) & 1u)
            set(&want, DST(k), 8, r->cw);
    for (k = 0; k < 12 && r->want[k].len != 0; k++)
        set(&want, r->want[k].addr, r->want[k].len, r->want[k].val);
    if ((d = same(&cs, &want)) != NULL) {
        REPORT("Nearobj_append_single %s: C differs from the literal image: %s\n", r->name, d);
        fails++;
    }
    if ((d = same(&ms, &want)) != NULL) {
        REPORT("Nearobj_append_single %s: model differs from the literal image: %s\n", r->name, d);
        fails++;
    }
    if (same(&cs, &ms) == NULL && !collateral_ok(&want, &cs, &ms)) {
        REPORT("Nearobj_append_single %s: the collateral-store control was not rejected\n", r->name);
        fails++;
    }
}

/* ---- seeded random scenes ---- */
static u32 rng_state = 0x341BCu;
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
/* t kept inside the window s with room for 8 bytes */
static u32 fit(u32 t, int s) {
    u32 lo = seg[s].base, hi = seg[s].base + seg[s].len - 8u;

    if ((int)t < (int)lo)
        return lo;
    return t > hi ? hi : t;
}

typedef struct {
    u32 count, mask, f4, a, f, b, c, d, e, g, h, i;
    int clean;
} Sc;

static unsigned kinds[16];

static void gen(Img *m, Sc *sc) {
    u32 k, n, j;
    int overlap = (rng() % 100u) < 40u;
    u32 cr = rng() % 100u;

    for (k = 0; k < IMG_LEN; k++)
        m->b[k] = (u8)rng();
    for (k = 0; k < 24; k++)
        set(m, PTRS_P + 4u * k, 4, K(0x150400u + 0x10u * (rng() % 4u == 0 ? rnd(0, 23) : k)));
    sc->count = cr < 62 ? rnd(0, 0x3E) : cr < 70 ? 0x3F : cr < 85 ? rnd(0x40, 0x41) : cr < 90 ? rng() | 0x40u : rnd(0, 0x3F);
    sc->mask = rng() % 3u == 0 ? ALL : word_bias();
    sc->f4 = overlap ? (rng() | rng() | SGN) & (rng() % 2u ? ALL : ~0xFFu) : word_bias();
    sc->a = K(SRC_P + rnd(0, 8));
    sc->f = K(F_P + 4u * rnd(0, 15));
    sc->b = rng() % 3u == 0 ? rng() : rnd(0, 0x40) * 4u;
    sc->c = rng() % 2u ? 0 : rng() & 0xF0F0u;
    sc->d = rng() % 2u ? rnd(0, 1) * 0x2000u : rng();
    sc->e = rng() % 4u == 0 ? rng() : rnd(0, 0xFF);
    sc->g = rng();
    sc->h = rng() % 3u == 0 ? 0x800000u : rng() & (SGN | 0xFF00FFu);
    sc->i = rng() % 2u ? 0 : word_bias() & 0xFFFFu;
    sc->clean = 1;
    n = sc->count < 0x40 ? sc->count : rnd(0, 0x3F);
    if (overlap) {
        u32 pick = rng() % 12u;

        sc->clean = 0;
        kinds[pick]++;
        switch (pick) {
        case 0: /* the source on the new entry or near it */
            sc->a = K(fit(TAB_P + 12u * n + (u32)rnd(0, 14) - 3u, S_TAB));
            break;
        case 1: /* the source on Nearobj_entry_value[n] */
            sc->a = K(fit(GT_P + 4u * n + (u32)rnd(0, 6) - 3u, S_GT));
            break;
        case 2: /* the source on the count */
            sc->a = K(fit(COUNT_P + (u32)rnd(0, 12) - 8u, S_COUNT));
            break;
        case 3: /* the source on the mask */
            sc->a = K(fit(MASK_P + (u32)rnd(0, 12) - 8u, S_MASK));
            break;
        case 4: /* the +4 word on a word of the new entry */
            sc->f = K(fit(TAB_P + 12u * n + 4u * rnd(0, 3), S_TAB) - 4u);
            break;
        case 5: /* the +4 word on Nearobj_entry_value[n] */
            sc->f = K(fit(GT_P + 4u * n, S_GT) - 4u);
            break;
        case 6: /* the +4 word on the count or the mask */
            sc->f = rng() % 2u ? K(COUNT_P - 4u) : K(MASK_P - 4u);
            break;
        case 7: /* the source on the +4 word, or the record's words */
            sc->a = K(F_P + 4u * rnd(0, 15) + (u32)rnd(0, 6) - 3u);
            sc->f = K(F_P + 4u * rnd(1, 15));
            break;
        case 8: /* objects' stores on the source */
            for (j = 0; j < 3; j++)
                set(m, PTRS_P + 4u * rnd(0, 23), 4, K(fit((sc->a & 0x1FFFFFu) + (u32)rnd(0, 14) - 7u, S_AREA) - 0xBCu));
            break;
        case 9: /* objects' stores on the +4 word */
            for (j = 0; j < 3; j++)
                set(m, PTRS_P + 4u * rnd(0, 23), 4, K(fit((sc->f & 0x1FFFFFu) + 4u + (u32)rnd(0, 14) - 7u, S_AREA) - 0xBCu));
            break;
        case 10: /* objects' stores on the count, the mask, the new entry and its Nearobj_entry_value word */
            for (j = 0; j < 3; j++) {
                u32 t, r = rng() % 4u;

                if (r == 0)
                    t = fit(COUNT_P + (u32)rnd(0, 10) - 7u, S_COUNT);
                else if (r == 1)
                    t = fit(MASK_P + (u32)rnd(0, 10) - 7u, S_MASK);
                else if (r == 2)
                    t = fit(TAB_P + 12u * n + (u32)rnd(0, 18) - 7u, S_TAB);
                else
                    t = fit(GT_P + 4u * n + (u32)rnd(0, 10) - 7u, S_GT);
                set(m, PTRS_P + 4u * rnd(0, 23), 4, K(t - 0xBCu));
            }
            break;
        default: /* the source at a changing place and the +4 word on it */
            sc->f = K(F_P + 4u * rnd(1, 15));
            sc->a = K((sc->f & 0x1FFFFFu) + 4u);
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
    u8 src[8];
    u32 n = sc->count, bits, k, entry;

    *want = *st;
    if (n >= 0x40)
        return 0;
    tmp = *st;
    memcpy(src, ip(&tmp, sc->a & 0x1FFFFFu, 8), 8);
    entry = TAB_P + 12u * n;
    memcpy(ip(want, entry, 6), src, 6);
    set(want, entry + 6u, 2, ((sc->b >> 2) | sc->c | sc->d) & 0xFFFFu);
    set(want, entry + 8u, 4, (sc->e << 24) | (sc->f & 0x7FFFFFu) | sc->h);
    set(want, GT_P + 4u * n, 4, sc->g);
    set(want, COUNT_P, 4, n + 1u);
    bits = sc->f4 & sc->mask;
    if (bits & 0x80u)
        bits &= 0xFFFFFF00u;
    set(want, (sc->f & 0x1FFFFFu) + 4u, 4, bits | sc->i);
    for (k = 0; k < 24; k++)
        if ((bits << k) >> 31)
            memcpy(ip(want, (img32(&tmp, PTRS_P + 4u * k) & 0x1FFFFFu) + 0xBCu, 8), src, 8);
    return 1;
}

void functest_Nearobj_append_single(void) {
    static Img start, ms, cs, want;
    static Sc sc;
    int i, k;
    unsigned cleans = 0, ovl = 0, before;
    const Row *ctl = NULL;
    s32 rm, rc;

    FT_CHECK(PS1_A(ps1ram + COUNT_P) == K(COUNT_P));
    for (i = 0; i < NROWS; i++) {
        run_row(&rows[i]);
        if (strstr(rows[i].name, "+4 word on the new link word") != NULL)
            ctl = &rows[i];
    }
    FT_CHECK(ctl != NULL);
    /* the model-only control: a model that loads the +4 word before the entry stores must be reported by the literal rows */
    before = fails;
    model_broken = 1;
    quiet = 1;
    run_row(ctl);
    quiet = 0;
    model_broken = 0;
    FT_CHECK(fails > before);
    fails = before;

    memset(&stat, 0, sizeof(stat));
    for (k = 0; k < 30000; k++) {
        gen(&start, &sc);
        put(&start);
        rm = model(sc.a, sc.b, sc.c, sc.d, sc.e, sc.f, sc.g, sc.h, sc.i);
        take(&ms);
        put(&start);
        rc = Nearobj_append_single(PS1_P(u8, sc.a), (s32)sc.b, (s32)sc.c, (s32)sc.d, (s32)sc.e, PS1_P(u8, sc.f), (s32)sc.g, (s32)sc.h, (s32)sc.i);
        take(&cs);
        if (rm != rc) {
            fprintf(stderr, "Nearobj_append_single random case %d: return model %d, C %d\n", k, rm, rc);
            fails++;
        }
        if (same(&cs, &ms) != NULL) {
            fprintf(stderr, "Nearobj_append_single random case %d: C differs from the model: %s (a 0x%X f 0x%X count 0x%X)\n", k, same(&cs, &ms), sc.a, sc.f, sc.count);
            fails++;
        }
        if (sc.clean) {
            cleans++;
            rm = construct(&start, &sc, &want);
            if (rc != rm || same(&cs, &want) != NULL || same(&ms, &want) != NULL) {
                fprintf(stderr, "Nearobj_append_single random case %d: differs from the construction (%s)\n", k, same(&cs, &want) ? same(&cs, &want) : "return");
                fails++;
            }
        } else
            ovl++;
    }
    printf("Nearobj_append_single: %u clean, %u overlap scenes; ge40 %u, bit7 %u, empty %u, copies %u, a_changed %u, f4_after_store %u, count_overwritten %u, f4_overwritten %u\n",
           cleans, ovl, stat.ge40, stat.bit7, stat.empty, stat.copies, stat.a_changed, stat.f4_after_store, stat.count_overwritten, stat.f4_overwritten);
    FT_CHECK(stat.ge40 > 3000 && stat.bit7 > 3000 && stat.empty > 1500);
    FT_CHECK(stat.a_changed > 150 && stat.f4_after_store > 150 && stat.count_overwritten > 100 && stat.f4_overwritten > 150);
    for (k = 0; k < 24; k++)
        FT_CHECK(stat.per_k[k] > 2000);
    for (k = 0; k < 12; k++)
        FT_CHECK(kinds[k] > 300);
    FT_CHECK(fails == 0);
}
