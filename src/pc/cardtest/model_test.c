/* pc_cardtest, part 2: the memory card's operation model and the BIOS-call HLE (M7 task 19, T3; docs/pc-port.md, "Memory card", "T3:
 * operation model and HLE"). No game data. Every expected return and event set is written out here from the table of the doc (psx-spx
 * and the T1 captures), not read from the model. Each row runs twice, once from a start where all 8 events are busy and once from a
 * start where all 8 are ready (the B-set rule: a ready flag the call resets goes busy, one it does not touch stays ready), and checks the
 * clock did not move (the instant rule). The game's own call patterns are driven by a test-only client written against the BIOS calls. */
#include <stdio.h>
#include <string.h>

#include "psyq/libapi.h"
#include "psyq/libcard.h"

#include "clock.h"
#include "kernel.h"
#include "pc_card.h"
#include "runtime.h"

static int checks, failures;

#define CHECK(cond)                                                                                          \
    do {                                                                                                     \
        checks++;                                                                                            \
        if (!(cond)) {                                                                                       \
            failures++;                                                                                      \
            fprintf(stderr, "pc-cardtest: FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                     \
        }                                                                                                    \
    } while (0)

#define CHECK_EQ(a, b)                                                                                       \
    do {                                                                                                     \
        long long va_ = (long long)(a), vb_ = (long long)(b);                                                \
        checks++;                                                                                            \
        if (va_ != vb_) {                                                                                    \
            failures++;                                                                                      \
            fprintf(stderr, "pc-cardtest: FAIL %s:%d: %s = 0x%llx, expected %s = 0x%llx\n", __FILE__, __LINE__, #a, \
                    (unsigned long long)va_, #b, (unsigned long long)vb_);                                  \
        }                                                                                                    \
    } while (0)

/* ---- the fixture -------------------------------------------------------------------------------------------------------------------- */

#define SW(x) ((unsigned)(x))
#define HW(x) ((unsigned)(x) << 4)
#define ALL 0xFFu

typedef struct {
    int kind;                    /* 0 delivery, 1 reset through the vector, 2 internal reset */
    uint32_t cls, spec;
} Rec;

static Rec rec[256];
static int nrec;
static s32 ev[8];                /* handle of event i: i < 4 software class, spec order IOE, ERROR, NEW, TIMEOUT; 4 + i hardware */

static void log_rec(int kind, uint32_t cls, uint32_t spec) {
    CHECK(nrec < 256);
    if (nrec < 256) {
        rec[nrec].kind = kind;
        rec[nrec].cls = cls;
        rec[nrec].spec = spec;
        nrec++;
    }
}

static void s_deliver(uint32_t cls, uint32_t spec) {
    log_rec(0, cls, spec);
    DeliverEvent(cls, spec);
}

static void s_vector(uint32_t cls, uint32_t spec) {
    log_rec(1, cls, spec);
    UnDeliverEvent(cls, spec);
}

static void s_internal(uint32_t cls, uint32_t spec) {
    log_rec(2, cls, spec);
    pc_kernel_undeliver_internal(cls, spec);
}

static const CardSink rec_sink = {s_deliver, s_vector, s_internal};
static const uint32_t spec_of[4] = {0x0004, 0x8000, 0x2000, 0x0100};     /* IOE, ERROR, NEW, TIMEOUT: the CM_EV_* bit order */

static uint8_t img0[MCD_SIZE], img1[MCD_SIZE];

/* a fresh program: kernel, clock, card model with the recording sink, the game's 8 events opened and enabled (flag mode), both slots empty */
static void base(void) {
    unsigned i;

    pc_kernel_init();
    pc_clock_reset();
    pc_card_reset();
    pc_card_set_sink(&rec_sink);
    for (i = 0; i < 8; i++) {
        ev[i] = OpenEvent(i < 4 ? 0xF4000001u : 0xF0000011u, spec_of[i & 3], 0x2000, NULL);
        EnableEvent(ev[i]);
    }
    nrec = 0;
}

static void with_cards(int slot0, int slot1) {
    base();
    if (slot0) {
        mcd_make_fresh(img0);
        pc_card_attach(0, img0);
    }
    if (slot1) {
        mcd_make_fresh(img1);
        pc_card_attach(1, img1);
    }
}

/* the card has been seen by the BIOS: _bu_init cleared the change flags; the events it delivered are taken */
static unsigned drain(void);
static void ready_cards(int slot0, int slot1) {
    with_cards(slot0, slot1);
    _bu_init();
    drain();
    nrec = 0;
}

/* the ready events, SW(x) | HW(x) with x the CM_EV_* bits; taking them makes them busy */
static unsigned drain(void) {
    unsigned i, m = 0;

    for (i = 0; i < 8; i++) {
        if (TestEvent(ev[i])) {
            m |= 1u << i;
        }
    }
    return m;
}

static void set_ready(unsigned mask) {
    unsigned i;

    drain();
    for (i = 0; i < 8; i++) {
        if (mask & (1u << i)) {
            DeliverEvent(i < 4 ? 0xF4000001u : 0xF0000011u, spec_of[i & 3]);
        }
    }
    nrec = 0;
}

static int count_kind(int kind) {
    int i, n = 0;

    for (i = 0; i < nrec; i++) {
        n += rec[i].kind == kind;
    }
    return n;
}

static unsigned delivered(uint32_t cls) {
    int i;
    unsigned m = 0, b;

    for (i = 0; i < nrec; i++) {
        if (rec[i].kind != 0 || rec[i].cls != cls) {
            continue;
        }
        for (b = 0; b < 4; b++) {
            if (rec[i].spec == spec_of[b]) {
                m |= 1u << b;
            }
        }
    }
    return m;
}

/* a row: what a call returns and its end vector as the table gives it; sw_b / hw_b: the B set (the four software resets through the vector,
 * the four hardware resets internally); sw_r / hw_r: the delivered specs */
typedef struct {
    const char *name;
    void (*setup)(void);
    int (*call)(void);
    int ret;
    int sw_b, hw_b;
    unsigned sw_r, hw_r;
} Row;

static void run_row(const Row *r, int stale) {
    uint64_t t0;
    unsigned want, got;
    int ret;

    r->setup();
    if (stale) {
        set_ready(ALL);
    } else {
        drain();
        nrec = 0;
    }
    t0 = pc_clock_now();
    ret = r->call();
    if (ret != r->ret || pc_clock_now() != t0 || count_kind(1) != (r->sw_b ? 4 : 0) || count_kind(2) != (r->hw_b ? 4 : 0) ||
        delivered(0xF4000001u) != r->sw_r || delivered(0xF0000011u) != r->hw_r) {
        failures++;
        fprintf(stderr, "pc-cardtest: FAIL row %s (%s): ret %d want %d, clock %s, vector %d, internal %d, delivered sw %x hw %x want %x %x\n",
                r->name, stale ? "stale" : "clean", ret, r->ret, pc_clock_now() == t0 ? "same" : "MOVED", count_kind(1), count_kind(2),
                delivered(0xF4000001u), delivered(0xF0000011u), r->sw_r, r->hw_r);
    }
    checks++;
    want = SW(r->sw_r) | HW(r->hw_r);
    if (stale) {
        want |= ALL & ~(r->sw_b ? 0x0Fu : 0u) & ~(r->hw_b ? 0xF0u : 0u);
    }
    got = drain();
    if (got != want) {
        failures++;
        fprintf(stderr, "pc-cardtest: FAIL row %s (%s): ready events 0x%02x, expected 0x%02x\n", r->name, stale ? "stale" : "clean", got, want);
    }
    checks++;
}

static void run_rows(const Row *rows, size_t n) {
    size_t i;

    for (i = 0; i < n; i++) {
        run_row(&rows[i], 0);
        run_row(&rows[i], 1);
    }
}

/* the vector's order: the software class, IOE, ERROR, NEW, TIMEOUT, then the hardware class the same way */
static void check_reset_order(unsigned start) {
    unsigned b;

    CHECK_EQ(nrec - (int)start >= 8, 1);
    for (b = 0; b < 4; b++) {
        CHECK_EQ(rec[start + b].kind, 1);
        CHECK_EQ(rec[start + b].cls, 0xF4000001u);
        CHECK_EQ(rec[start + b].spec, spec_of[b]);
        CHECK_EQ(rec[start + 4 + b].kind, 2);
        CHECK_EQ(rec[start + 4 + b].cls, 0xF0000011u);
        CHECK_EQ(rec[start + 4 + b].spec, spec_of[b]);
    }
}

/* ---- the 2.2 table, one row per call and case --------------------------------------------------------------------------------------- */

static uint8_t sec[128];

static void s_none(void) {
    base();
}
static void s_ready_1(void) {
    ready_cards(1, 0);
}
static void s_ready_2(void) {
    ready_cards(1, 1);
}
static void s_fresh_1(void) {
    with_cards(1, 0);                       /* attached, not yet seen: the change flag is set */
}
static void s_newcard(void) {
    with_cards(1, 0);
    _new_card();
    nrec = 0;
}
static void s_unfmt(void) {
    ready_cards(1, 0);
    memset(img0, 0, MCD_SIZE);
}

static int c_initcard(void) { return InitCARD(1); }
static int c_startcard(void) { return StartCARD(); }
static int c_buinit(void) { return _bu_init(); }
static int c_info0(void) { return _card_info(0); }
static int c_info1(void) { return _card_info(0x10); }
static int c_load0(void) { return _card_load(0); }
static int c_load1(void) { return _card_load(0x10); }
static int c_write0(void) { return _card_write(0, 5, sec); }
static int c_write_bad(void) { return _card_write(0, 0x401, sec); }
static int c_write1(void) { return _card_write(0x10, 5, sec); }
static int c_clear0(void) { return _card_clear(0); }
static int c_newcard(void) { _new_card(); return 0; }

static void test_driver_rows(void) {
    static const Row rows[] = {
        {"InitCARD", s_none, c_initcard, 0, 0, 0, 0, 0},
        {"StartCARD", s_none, c_startcard, 1, 0, 0, 0, 0},
        {"_bu_init, slot 2 empty", s_ready_1, c_buinit, 0, 1, 1, 0, 8},
        {"_bu_init, both", s_ready_2, c_buinit, 0, 1, 1, 0, 1},
        {"_card_info", s_ready_1, c_info0, 1, 0, 1, 1, 1},
        {"_card_info, empty slot", s_ready_1, c_info1, 1, 0, 1, 8, 8},
        {"_card_info, unformatted", s_unfmt, c_info0, 1, 0, 1, 4, 4},
        {"_card_info, change flag set", s_fresh_1, c_info0, 1, 0, 1, 4, 4},
        {"_card_info, _new_card first", s_newcard, c_info0, 1, 0, 1, 1, 1},
        {"_card_load", s_ready_1, c_load0, 1, 0, 1, 1, 1},
        {"_card_load, empty slot", s_ready_1, c_load1, 1, 0, 1, 8, 0},
        {"_card_load, unformatted", s_unfmt, c_load0, 1, 0, 1, 4, 4},
        {"_card_load, change flag set", s_fresh_1, c_load0, 1, 0, 1, 4, 4},
        {"_card_load, flag set, _new_card first", s_newcard, c_load0, 1, 0, 1, 4, 1 | 4},
        {"_card_write", s_ready_1, c_write0, 1, 0, 1, 0, 1},
        {"_card_write, change flag set", s_fresh_1, c_write0, 1, 0, 1, 0, 4},
        {"_card_write, empty slot", s_ready_1, c_write1, 1, 0, 1, 0, 8},
        {"_card_write, sector 0x401", s_ready_1, c_write_bad, 0, 0, 0, 0, 0},
        {"_card_clear", s_ready_1, c_clear0, 1, 0, 1, 0, 1},
        {"_card_clear, change flag set", s_fresh_1, c_clear0, 1, 0, 1, 0, 1},
        {"_new_card", s_ready_1, c_newcard, 0, 0, 0, 0, 0},
    };

    run_rows(rows, sizeof(rows) / sizeof(rows[0]));
}

/* ---- the file calls ---------------------------------------------------------------------------------------------------------------- */

static void s_pop(void) {                    /* one 1-block file, "A", with a known first block */
    uint32_t first;

    ready_cards(1, 0);
    CHECK_EQ(mcd_create(img0, "A", 1, &first), MCD_OK);
    CHECK_EQ(first, 1);
}
static void s_pop_open_r(void) {             /* the same with A open for reading as 2 */
    s_pop();
    CHECK_EQ(open("bu00:A", 1), 2);
    nrec = 0;
}
static void s_pop_open_w(void) {
    s_pop();
    CHECK_EQ(open("bu00:A", 2), 2);
    nrec = 0;
}
static void s_pop_end(void) {                /* read to the end of the file's block: the next read is past it */
    static uint8_t buf[0x2000];

    s_pop_open_r();
    CHECK_EQ(read(2, buf, 0x2000), 0x2000);
    nrec = 0;
}

static uint8_t big[0x2000];
static DIRENTRY de;

static int c_open_new(void) { return open("bu00:B", 0x00010200); }
static int c_open_exist(void) { return open("bu00:A", 1); }
static int c_open_miss(void) { return open("bu00:Z", 1); }
static int c_open_empty(void) { return open("bu10:A", 1); }
static int c_create_dup(void) { return open("bu00:A", 0x00010200); }
static int c_close2(void) { return close(2); }
static int c_close_bad(void) { return close(9); }
static int c_read128(void) { return read(2, big, 128); }
static int c_read_end(void) { return read(2, big, 128); }
static int c_read_bad(void) { return read(9, big, 128); }
static int c_write128(void) { return write(2, big, 128); }
static int c_write_bad_fd(void) { return write(9, big, 128); }
static int c_format0(void) { return format("bu00:"); }
static int c_format1(void) { return format("bu10:"); }
static int c_first(void) { return firstfile("bu00:*", &de) == &de; }
static int c_first_none(void) { return firstfile("bu00:Z*", &de) == NULL; }
static int c_first_empty(void) { return firstfile("bu10:*", &de) == NULL; }
static int c_next(void) { return nextfile(&de) == NULL; }          /* one file only: the search ends */

static void test_file_rows(void) {
    static const Row rows[] = {
        {"open, create", s_ready_1, c_open_new, 2, 1, 1, 0, 1},
        {"open, existing", s_pop, c_open_exist, 2, 1, 1, 0, 1},
        {"open, no such file", s_pop, c_open_miss, -1, 1, 1, 0, 1},
        {"open, empty slot", s_ready_1, c_open_empty, -1, 1, 1, 0, 8},
        {"create, existing name", s_pop, c_create_dup, -1, 1, 1, 0, 1},
        {"close", s_pop_open_r, c_close2, 2, 1, 0, 0, 0},
        {"close, bad descriptor", s_pop, c_close_bad, -1, 0, 0, 0, 0},
        {"read", s_pop_open_r, c_read128, 128, 1, 1, 0, 1},
        {"read, past the end", s_pop_end, c_read_end, -1, 1, 0, 0, 0},
        {"read, bad descriptor", s_pop, c_read_bad, -1, 0, 0, 0, 0},
        {"write", s_pop_open_w, c_write128, 128, 1, 1, 0, 1},
        {"write, bad descriptor", s_pop, c_write_bad_fd, -1, 0, 0, 0, 0},
        {"format", s_pop, c_format0, 1, 1, 1, 0, 1},
        {"format, empty slot", s_ready_1, c_format1, 1, 1, 1, 0, 8},
        {"firstfile, found", s_pop, c_first, 1, 1, 1, 0, 1},
        {"firstfile, none", s_pop, c_first_none, 1, 1, 1, 0, 1},
        {"firstfile, empty slot", s_ready_1, c_first_empty, 1, 1, 1, 0, 8},
        {"nextfile, the search ends", s_pop, c_next, 1, 1, 0, 0, 0},
    };
    size_t i;

    /* nextfile needs a search started first; the row does it in its setup, so the table's entry above is run by hand below */
    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        if (rows[i].call == c_next) {
            continue;
        }
        run_row(&rows[i], 0);
        run_row(&rows[i], 1);
    }
}

static void s_search_started(void) {
    s_pop();
    CHECK(firstfile("bu00:*", &de) == &de);
    nrec = 0;
}

static void test_nextfile_rows(void) {
    static const Row rows[] = {
        {"nextfile, the search ends", s_search_started, c_next, 1, 1, 0, 0, 0},
    };

    run_rows(rows, 1);
}

static int all_equal(const uint8_t *p, uint8_t v, size_t n) {
    size_t i;

    for (i = 0; i < n; i++) {
        if (p[i] != v) {
            return 0;
        }
    }
    return 1;
}

/* ---- the T1 corrections, one by one ----------------------------------------------------------------------------------------------- */

static void test_t1_corrections(void) {
    uint32_t first;
    static uint8_t frame0[128];

    /* _new_card returns nothing and is consumed by the next card call of any kind: _card_info takes it, a second _card_info is NEW again */
    with_cards(1, 0);
    _new_card();
    _card_info(0);
    CHECK_EQ(drain(), SW(1) | HW(1));
    _card_info(0);
    CHECK_EQ(drain(), SW(4) | HW(4));

    /* the change flag is cleared only by a _card_write that follows _new_card: _card_info with a waiver does not clear it ... */
    with_cards(1, 0);
    _new_card();
    _card_info(0);
    drain();
    _card_info(0);
    CHECK_EQ(drain(), SW(4) | HW(4));
    /* ... a write without a waiver does not (HW NEW, nothing written), a write after _new_card does */
    memset(sec, 0xA5, sizeof(sec));
    _card_write(0, 5, sec);
    CHECK_EQ(drain(), HW(4));
    CHECK(memcmp(img0 + 5 * 128, sec, 128) != 0);
    _card_clear(0);
    CHECK_EQ(drain(), HW(1));
    _card_info(0);
    CHECK_EQ(drain(), SW(1) | HW(1));
    _card_write(0, 5, sec);
    CHECK_EQ(drain(), HW(1));
    CHECK(memcmp(img0 + 5 * 128, sec, 128) == 0);

    /* _card_clear is _new_card + _card_write(chan, 63, address 0): sector 63 holds the 128 bytes at the start of ps1ram */
    with_cards(1, 0);
    memset(ps1ram, 0x3C, 128);
    _card_clear(0);
    drain();
    CHECK(memcmp(img0 + 63 * 128, ps1ram, 128) == 0);
    memset(ps1ram, 0, 128);

    /* an unformatted card gives NEW (not ERROR), for info and load */
    ready_cards(1, 0);
    memset(img0, 0, MCD_SIZE);
    _card_info(0);
    CHECK_EQ(drain(), SW(4) | HW(4));
    _card_load(0);
    CHECK_EQ(drain(), SW(4) | HW(4));

    /* a bad header sum is not checked: frame 0 'MC' with a wrong checksum is still IOE; _card_load makes no checksum check either */
    ready_cards(1, 0);
    img0[127] ^= 0x55;
    _card_info(0);
    CHECK_EQ(drain(), SW(1) | HW(1));
    _card_load(0);
    CHECK_EQ(drain(), SW(1) | HW(1));
    memset(frame0, 0, sizeof(frame0));

    /* close and nextfile leave the hardware flags alone: a stale ready HW TIMEOUT is still ready after them */
    s_pop_open_r();
    set_ready(HW(8));
    close(2);
    CHECK_EQ(drain(), HW(8));
    s_search_started();
    set_ready(HW(8));
    nextfile(&de);
    CHECK_EQ(drain(), HW(8));
    /* a hardware operation resets it: a stale HW TIMEOUT is gone after a read, open, firstfile, format, _card_info and _card_load */
    s_pop_open_r();
    set_ready(HW(8));
    read(2, big, 128);
    CHECK_EQ(drain(), HW(1));
    set_ready(HW(8));
    firstfile("bu00:*", &de);
    CHECK_EQ(drain(), HW(1));
    set_ready(HW(8));
    _card_info(0);
    CHECK_EQ(drain(), SW(1) | HW(1));
    set_ready(HW(8));
    _card_load(0);
    CHECK_EQ(drain(), SW(1) | HW(1));
    set_ready(HW(8));
    format("bu00:");
    CHECK_EQ(drain(), HW(1));

    /* format writes frames 0..35 and nothing else, and returns 1: the data blocks of a populated card keep what they held */
    ready_cards(1, 0);
    CHECK_EQ(mcd_create(img0, "KEEP", 2, &first), MCD_OK);
    memset(img0 + 1 * 8192, 0x77, 8192);
    memset(img0 + 40 * 128, 0x66, 128);                       /* inside the data area? block 0 is the header: frames 0..63 */
    memset(img0 + 36 * 128, 0x44, 128);                       /* frame 36: not one the format writes */
    CHECK_EQ(format("bu00:"), 1);
    drain();
    CHECK(all_equal(img0 + 8192, 0x77, 8192) == 1);
    CHECK_EQ(img0[36 * 128], 0x44);
    CHECK_EQ(img0[40 * 128], 0x66);
    CHECK(firstfile("bu00:*", &de) == NULL);                  /* the directory is empty again */
    CHECK_EQ(img0[0], 'M');

    /* the invalid-descriptor calls return -1 and touch nothing: no event, no reset, the clock where it was */
    s_pop_open_r();
    set_ready(HW(8) | SW(2));
    {
        uint64_t t0 = pc_clock_now();

        CHECK_EQ(read(5, big, 128), -1);
        CHECK_EQ(write(5, big, 128), -1);
        CHECK_EQ(close(5), -1);
        CHECK_EQ(read(0, big, 128), -1);
        CHECK_EQ(read(-1, big, 128), -1);
        CHECK_EQ(read(16, big, 128), -1);
        CHECK_EQ(nrec, 0);
        CHECK(pc_clock_now() == t0);
        CHECK_EQ(drain(), HW(8) | SW(2));
    }
}

/* ---- the reset order, descriptors, the iterator -------------------------------------------------------------------------------------- */

static void test_reset_order(void) {
    /* a file call: the software resets through the vector in the order IOE, ERROR, NEW, TIMEOUT, then the hardware ones, then the delivery */
    s_pop();
    nrec = 0;
    open("bu00:A", 1);
    check_reset_order(0);
    CHECK_EQ(nrec, 9);
    CHECK_EQ(rec[8].kind, 0);
    CHECK_EQ(rec[8].cls, 0xF0000011u);
    CHECK_EQ(rec[8].spec, 0x0004u);
    /* _bu_init the same, with a different last delivery; the asynchronous card calls make no vector call at all */
    ready_cards(1, 1);
    nrec = 0;
    _bu_init();
    check_reset_order(0);
    nrec = 0;
    _card_info(0);
    CHECK_EQ(count_kind(1), 0);
    CHECK_EQ(nrec, 6);                         /* four internal resets and the two IOE deliveries */
}

static void test_descriptors(void) {
    uint32_t first;
    int i, fd;

    /* measured: the first open gets 2; two open get 2 and 3; after closing 2 the next gets 2, then 4 */
    ready_cards(1, 0);
    CHECK_EQ(mcd_create(img0, "A", 1, &first), MCD_OK);
    CHECK_EQ(mcd_create(img0, "B", 1, &first), MCD_OK);
    CHECK_EQ(open("bu00:A", 1), 2);
    CHECK_EQ(open("bu00:B", 1), 3);
    CHECK_EQ(close(2), 2);
    CHECK_EQ(open("bu00:A", 1), 2);
    CHECK_EQ(open("bu00:B", 1), 4);
    CHECK_EQ(close(3), 3);
    CHECK_EQ(close(3), -1);                      /* already closed */
    CHECK_EQ(open("bu00:A", 1), 3);
    /* the position is per descriptor: two reads of the same file from two descriptors both start at 0 */
    memset(big, 0, sizeof(big));
    for (i = 0; i < 128; i++) {
        img0[8192 + i] = (uint8_t)(i * 3 + 1);
    }
    CHECK_EQ(read(2, big, 128), 128);
    CHECK(memcmp(big, img0 + 8192, 128) == 0);
    CHECK_EQ(read(3, big + 128, 128), 128);
    CHECK(memcmp(big + 128, img0 + 8192, 128) == 0);
    CHECK_EQ(read(2, big, 128), 128);            /* the position advanced: this is bytes 128..255 */
    CHECK(memcmp(big, img0 + 8192 + 128, 128) == 0);

    /* a full table (descriptors 2..15) answers -1 and the call still delivers like any open */
    ready_cards(1, 0);
    CHECK_EQ(mcd_create(img0, "A", 1, &first), MCD_OK);
    for (fd = 2; fd < 16; fd++) {
        CHECK_EQ(open("bu00:A", 1), fd);
    }
    CHECK_EQ(open("bu00:A", 1), -1);
    CHECK_EQ(close(15), 15);
    CHECK_EQ(open("bu00:A", 1), 15);

    /* an empty slot's descriptors are gone when the card is taken out */
    pc_card_attach(0, NULL);
    CHECK_EQ(read(2, big, 128), -1);
    CHECK_EQ(open("bu00:A", 1), -1);
}

static void test_iterator(void) {
    uint32_t first;
    int n;
    static const char *const names[5] = {"A1", "A2", "B1", "A3", "A4"};
    int i;

    ready_cards(1, 0);
    for (i = 0; i < 5; i++) {
        CHECK_EQ(mcd_create(img0, names[i], 1, &first), MCD_OK);
    }
    CHECK(firstfile("bu00:*", &de) == &de);
    n = 1;
    CHECK_EQ(strcmp(de.name, "A1"), 0);
    CHECK_EQ(de.attr, 0x50);
    CHECK_EQ(de.size, 0x2000);
    CHECK_EQ(de.head, 64 * 1);
    while (nextfile(&de) != NULL) {
        n++;
    }
    CHECK_EQ(n, 5);
    CHECK(nextfile(&de) == NULL);                /* the search stays ended */
    /* a pattern: A* finds four, in directory order; a failed nextfile leaves the buffer as it was */
    CHECK(firstfile("bu00:A*", &de) == &de);
    n = 1;
    while (nextfile(&de) != NULL) {
        CHECK_EQ(de.name[0], 'A');
        n++;
    }
    CHECK_EQ(n, 4);
    CHECK_EQ(strcmp(de.name, "A4"), 0);
    /* firstfile restarts the one search; a card taken out ends it */
    CHECK(firstfile("bu00:*", &de) == &de);
    pc_card_attach(0, NULL);
    CHECK(nextfile(&de) == NULL);
    CHECK(firstfile("bu00:*", &de) == NULL);
}

/* ---- file contents through the calls, and the two slots ------------------------------------------------------------------------- */

static void test_file_contents(void) {
    static uint8_t out[0x2000], in[0x2000];
    int i, fd;

    for (i = 0; i < 0x2000; i++) {
        out[i] = (uint8_t)(i * 7 + (i >> 8));
    }
    ready_cards(1, 1);
    CHECK_EQ(open("bu00:SAVE", 0x00020200), 2);                 /* create, 2 blocks */
    CHECK_EQ(write(2, out, 0x2000), 0x2000);
    CHECK_EQ(write(2, out, 0x2000), 0x2000);                    /* the second block */
    CHECK_EQ(write(2, out, 128), -1);                           /* past the file's end */
    CHECK_EQ(close(2), 2);
    CHECK_EQ(open("bu00:SAVE", 1), 2);
    memset(in, 0, sizeof(in));
    CHECK_EQ(read(2, in, 0x2000), 0x2000);
    CHECK(memcmp(in, out, 0x2000) == 0);
    CHECK_EQ(read(2, in, 0x2000), 0x2000);
    CHECK(memcmp(in, out, 0x2000) == 0);
    CHECK_EQ(read(2, in, 128), -1);
    CHECK_EQ(close(2), 2);
    CHECK(firstfile("bu00:SAVE", &de) == &de);
    CHECK_EQ(de.size, 0x4000);
    /* slot 2 is another card: it has no such file, and a create there does not show in slot 1 */
    CHECK(firstfile("bu10:SAVE", &de) == NULL);
    CHECK_EQ(open("bu10:SAVE", 0x00010200), 2);
    CHECK_EQ(close(2), 2);
    CHECK(firstfile("bu10:SAVE", &de) == &de);
    CHECK_EQ(de.size, 0x2000);
    CHECK(firstfile("bu00:SAVE", &de) == &de);
    CHECK_EQ(de.size, 0x4000);
    /* the images changed: the generation counts it */
    CHECK(pc_card_model()->slot[0].generation > 0 && pc_card_model()->slot[1].generation > 0);
    /* a full card refuses a create with -1 */
    ready_cards(1, 0);
    for (i = 0; i < 15; i++) {
        char name[24];

        snprintf(name, sizeof(name), "bu00:F%d", i);
        fd = open(name, 0x00010200);
        CHECK_EQ(fd >= 2, 1);
        CHECK_EQ(close(fd), fd);
    }
    CHECK_EQ(open("bu00:ONE", 0x00010200), -1);
}

/* ---- the alias names ---------------------------------------------------------------------------------------------------------------- */

#define XSTR(x) STR(x)
#define STR(x) #x

static void test_aliases(void) {
    CHECK_EQ(strcmp(XSTR(open), "psyq_open"), 0);
    CHECK_EQ(strcmp(XSTR(read), "psyq_read"), 0);
    CHECK_EQ(strcmp(XSTR(write), "psyq_write"), 0);
    CHECK_EQ(strcmp(XSTR(close), "psyq_close"), 0);
    CHECK((void *)open == (void *)psyq_open && (void *)read == (void *)psyq_read && (void *)write == (void *)psyq_write &&
          (void *)close == (void *)psyq_close);
}

/* ---- the game's own call patterns, from a client written against the BIOS calls ------------------------------------------------------- */

/* The polling waits the game has (docs/pc-port.md, "Memory card"): TestEvent over the events in a fixed order, the first hit wins, bounded
 * here so a wait that cannot end is a failure and not a hang. Software: IOE, TIMEOUT, NEW, ERROR. Hardware: IOE, TIMEOUT, ERROR, NEW. Returns
 * the CM_EV_* bit of the event, 0 when nothing came. The polls never move the clock, and the model does not need them to. */
static unsigned wait_class(int hw, const unsigned *order) {
    int polls, k;

    for (polls = 0; polls < 1000; polls++) {
        for (k = 0; k < 4; k++) {
            unsigned bit = order[k];
            unsigned idx = (hw ? 4u : 0u) + (bit == 1 ? 0u : bit == 2 ? 1u : bit == 4 ? 2u : 3u);

            if (TestEvent(ev[idx])) {
                return bit;
            }
        }
    }
    return 0;
}

static unsigned wait_sw(void) {
    static const unsigned order[4] = {1, 8, 4, 2};      /* IOE, TIMEOUT, NEW, ERROR */

    return wait_class(0, order);
}

static unsigned wait_hw(void) {
    static const unsigned order[4] = {1, 8, 2, 4};      /* IOE, TIMEOUT, ERROR, NEW */

    return wait_class(1, order);
}

/* the game's check of a slot: the card is there and formatted (IOE), absent (TIMEOUT), new or unformatted (NEW) */
static unsigned slot_state(int chan) {
    _card_info(chan);
    return wait_sw();
}

static void test_game_patterns(void) {
    static uint8_t save[0x2000], got[0x2000];
    uint64_t t0;
    int i, fd, n;

    for (i = 0; i < 0x2000; i++) {
        save[i] = (uint8_t)(i ^ (i >> 5));
    }

    /* ready: the card driver's set-up as the game does it, then both slots */
    with_cards(1, 0);
    t0 = pc_clock_now();
    CHECK_EQ(InitCARD(1), 0);
    CHECK_EQ(StartCARD(), 1);
    CHECK_EQ(_bu_init(), 0);
    CHECK_EQ(wait_hw(), 8);                                      /* slot 2 empty: the HW TIMEOUT ends _bu_init */
    drain();
    CHECK_EQ(slot_state(0x00), 1);                               /* a card the BIOS has seen: IOE */
    CHECK_EQ(slot_state(0x10), 8);                               /* nothing in slot 2: TIMEOUT */
    drain();                                                     /* the HW events of the two checks are not waited on */
    _card_load(0);
    CHECK_EQ(wait_sw(), 1);
    drain();
    CHECK(pc_clock_now() == t0);

    /* the NEW branch: a card that was never seen. info -> NEW; _card_clear, wait on the hardware event; info again -> IOE */
    with_cards(1, 0);
    CHECK_EQ(InitCARD(1), 0);
    CHECK_EQ(StartCARD(), 1);
    CHECK_EQ(slot_state(0x00), 4);                               /* NEW: no _bu_init yet, the flag is up */
    drain();
    CHECK_EQ(_card_clear(0), 1);
    CHECK_EQ(wait_hw(), 1);
    drain();
    CHECK_EQ(slot_state(0x00), 1);
    drain();

    /* an unformatted card takes the same branch, then formats */
    ready_cards(1, 0);
    memset(img0, 0, MCD_SIZE);
    CHECK_EQ(slot_state(0x00), 4);
    drain();
    CHECK_EQ(format("bu00:"), 1);
    CHECK_EQ(wait_hw(), 1);
    drain();
    CHECK_EQ(slot_state(0x00), 1);
    drain();

    /* save: look for the file, create it, write, close; load: open, read, close */
    CHECK(firstfile("bu00:BASLUS-00603MML*", &de) == NULL);
    CHECK_EQ(wait_hw(), 1);
    drain();
    fd = open("bu00:BASLUS-00603MML00", 0x00010200);
    CHECK_EQ(fd, 2);
    CHECK_EQ(wait_hw(), 1);
    drain();
    CHECK_EQ(write(fd, save, 0x2000), 0x2000);
    CHECK_EQ(wait_hw(), 1);
    drain();
    CHECK_EQ(close(fd), fd);
    drain();
    fd = open("bu00:BASLUS-00603MML00", 1);
    CHECK_EQ(fd, 2);
    drain();
    memset(got, 0, sizeof(got));
    CHECK_EQ(read(fd, got, 0x2000), 0x2000);
    CHECK_EQ(wait_hw(), 1);
    drain();
    CHECK(memcmp(got, save, 0x2000) == 0);
    CHECK_EQ(close(fd), fd);
    drain();

    /* list x5: five saves, the game's directory listing finds them all, in order */
    for (i = 1; i < 5; i++) {
        char name[32];

        snprintf(name, sizeof(name), "bu00:BASLUS-00603MML%02d", i);
        fd = open(name, 0x00010200);
        CHECK_EQ(fd >= 2, 1);
        CHECK_EQ(close(fd), fd);
    }
    drain();
    CHECK(firstfile("bu00:BASLUS-00603MML*", &de) == &de);
    n = 1;
    CHECK_EQ(strcmp(de.name, "BASLUS-00603MML00"), 0);
    while (nextfile(&de) != NULL) {
        char want[32];

        snprintf(want, sizeof(want), "BASLUS-00603MML%02d", n);
        CHECK_EQ(strcmp(de.name, want), 0);
        n++;
    }
    CHECK_EQ(n, 5);
    drain();

    /* format: everything is gone, and the card still answers IOE */
    CHECK_EQ(format("bu00:"), 1);
    CHECK_EQ(wait_hw(), 1);
    drain();
    CHECK(firstfile("bu00:*", &de) == NULL);
    drain();
    CHECK_EQ(slot_state(0x00), 1);
    drain();
}

/* ---- loud failures: the [A] cases that stop the program are checked by the self test in a child, not here ---------------------------- */

void card_model_tests(int *checks_out, int *failures_out) {
    test_driver_rows();
    test_file_rows();
    test_nextfile_rows();
    test_t1_corrections();
    test_reset_order();
    test_descriptors();
    test_iterator();
    test_file_contents();
    test_aliases();
    test_game_patterns();
    *checks_out += checks;
    *failures_out += failures;
}
