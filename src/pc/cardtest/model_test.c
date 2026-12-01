/* pc_cardtest, part 2: the memory card's operation model and the BIOS-call HLE (M7 task 19, T3; docs/pc-card.md, "Memory card", "T3:
 * operation model and HLE"). No game data. Every expected return and event set is written out here from the table of the doc (psx-spx
 * and the T1 captures), not read from the model. Each row runs twice, once from a start where all 8 events are busy and once from a
 * start where all 8 are ready (the B-set rule: a ready flag the call resets goes busy, one it does not touch stays ready), and checks the
 * clock did not move (the instant rule). The game's own call patterns are driven by a test-only client written against the BIOS calls. */
#include <setjmp.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "psyq/libapi.h"
#include "psyq/libcard.h"
#include "psyq/libetc.h"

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

static Rec rec[4096];
static int nrec;
static s32 ev[8];                /* handle of event i: i < 4 software class, spec order IOE, ERROR, NEW, TIMEOUT; 4 + i hardware */

static void log_rec(int kind, uint32_t cls, uint32_t spec) {
    CHECK(nrec < 4096);
    if (nrec < 4096) {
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

static int all_equal(const uint8_t *p, uint8_t v, size_t n) {
    size_t i;

    for (i = 0; i < n; i++) {
        if (p[i] != v) {
            return 0;
        }
    }
    return 1;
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
    void (*pre)(void);           /* optional: after the start vector is set, before the call (a snapshot) */
    void (*post)(int ret);       /* optional: after the checks and the drain (what the call must have left alone) */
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
    if (r->pre != NULL) {
        r->pre();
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
    if (r->post != NULL) {
        r->post(ret);
    }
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
static void s_init_once(void) {
    base();
    CHECK_EQ(InitCARD(1), 0);               /* the second call is the row's */
    nrec = 0;
}
static void s_slot2_only(void) {
    with_cards(0, 1);                       /* slot 1 empty, slot 2 present, neither seen yet */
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

static void pre_sec_pattern(void) {
    memset(sec, 0xA5, sizeof(sec));
}
static void p_write_after_newcard(int ret) {      /* the waived write went through and, alone of all calls, cleared the flag */
    (void)ret;
    CHECK(pc_card_model()->slot[0].changed == 0);
    CHECK(pc_card_model()->slot[0].generation == 1);
    CHECK(memcmp(img0 + 5 * 128, sec, 128) == 0);
}
static void p_write_flag_kept(int ret) {          /* the refused one wrote nothing and left the flag up */
    (void)ret;
    CHECK(pc_card_model()->slot[0].changed == 1);
    CHECK(pc_card_model()->slot[0].generation == 0);
    CHECK(memcmp(img0 + 5 * 128, sec, 128) != 0);
}

static void test_driver_rows(void) {
    static const Row rows[] = {
        {"InitCARD", s_none, c_initcard, 0, 0, 0, 0, 0, NULL, NULL},
        {"InitCARD, repeated", s_init_once, c_initcard, 1, 0, 0, 0, 0, NULL, NULL},
        {"StartCARD", s_none, c_startcard, 1, 0, 0, 0, 0, NULL, NULL},
        {"_bu_init, slot 2 empty", s_ready_1, c_buinit, 0, 1, 1, 0, 8, NULL, NULL},
        {"_bu_init, both", s_ready_2, c_buinit, 0, 1, 1, 0, 1, NULL, NULL},
        {"_bu_init, slot 1 empty, slot 2 present", s_slot2_only, c_buinit, 0, 1, 1, 0, 1, NULL, NULL},
        {"_card_info", s_ready_1, c_info0, 1, 0, 1, 1, 1, NULL, NULL},
        {"_card_info, empty slot", s_ready_1, c_info1, 1, 0, 1, 8, 8, NULL, NULL},
        {"_card_info, unformatted", s_unfmt, c_info0, 1, 0, 1, 4, 4, NULL, NULL},
        {"_card_info, change flag set", s_fresh_1, c_info0, 1, 0, 1, 4, 4, NULL, NULL},
        {"_card_info, _new_card first", s_newcard, c_info0, 1, 0, 1, 1, 1, NULL, NULL},
        {"_card_load", s_ready_1, c_load0, 1, 0, 1, 1, 1, NULL, NULL},
        {"_card_load, empty slot", s_ready_1, c_load1, 1, 0, 1, 8, 0, NULL, NULL},
        {"_card_load, unformatted", s_unfmt, c_load0, 1, 0, 1, 4, 4, NULL, NULL},
        {"_card_load, change flag set", s_fresh_1, c_load0, 1, 0, 1, 4, 4, NULL, NULL},
        {"_card_load, flag set, _new_card first", s_newcard, c_load0, 1, 0, 1, 4, 1 | 4, NULL, NULL},
        {"_card_write", s_ready_1, c_write0, 1, 0, 1, 0, 1, NULL, NULL},
        {"_card_write, change flag set", s_fresh_1, c_write0, 1, 0, 1, 0, 4, pre_sec_pattern, p_write_flag_kept},
        {"_card_write, change flag set, _new_card first", s_newcard, c_write0, 1, 0, 1, 0, 1, pre_sec_pattern, p_write_after_newcard},
        {"_card_write, empty slot", s_ready_1, c_write1, 1, 0, 1, 0, 8, NULL, NULL},
        {"_card_write, sector 0x401", s_ready_1, c_write_bad, 0, 0, 0, 0, 0, NULL, NULL},
        {"_card_clear", s_ready_1, c_clear0, 1, 0, 1, 0, 1, NULL, NULL},
        {"_card_clear, change flag set", s_fresh_1, c_clear0, 1, 0, 1, 0, 1, NULL, NULL},
        {"_new_card", s_ready_1, c_newcard, 0, 0, 0, 0, 0, NULL, NULL},
    };

    run_rows(rows, sizeof(rows) / sizeof(rows[0]));
}

/* ---- the file calls ---------------------------------------------------------------------------------------------------------------- */

static void s_pop(void) {                    /* one 1-block file, "A", with a known first block */
    uint32_t first;
    int i;

    ready_cards(1, 0);
    CHECK_EQ(mcd_create(img0, "A", 1, &first), MCD_OK);
    CHECK_EQ(first, 1);
    for (i = 0; i < 0x2000; i++) {
        img0[8192 + i] = (uint8_t)(i * 5 + 3);                  /* known, non-zero file content */
    }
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
static uint8_t big[0x2000];
static DIRENTRY de;

/* the fixtures of the transfers the model refuses: a file of one block (0x2000 bytes) open as descriptor 2, the position moved by a first
 * transfer, a probe buffer of a known pattern, a snapshot of the image and the generation count before the call */
static uint8_t probe[0x2100];
static uint8_t snap[MCD_SIZE];
static uint32_t gen_before;
static uint32_t pos_before;

static void pre_snapshot(void) {
    memcpy(snap, img0, MCD_SIZE);
    memset(probe, 0xC3, sizeof(probe));
    gen_before = pc_card_model()->slot[0].generation;
    pos_before = pc_card_model()->fd[2].pos;
}
static void s_pop_pos_r(uint32_t pos) {
    s_pop_open_r();
    CHECK_EQ(read(2, probe, (s32)pos), (s32)pos);
    nrec = 0;
}
static void s_pop_pos_w(uint32_t pos) {
    s_pop_open_w();
    memset(probe, 0x5A, sizeof(probe));
    CHECK_EQ(write(2, probe, (s32)pos), (s32)pos);
    nrec = 0;
}
static void s_pos_end_r(void) { s_pop_pos_r(0x2000); }
static void s_pos_near_r(void) { s_pop_pos_r(0x1F80); }
static void s_pos_start_r(void) { s_pop_pos_r(0x80); }
static void s_pos_end_w(void) { s_pop_pos_w(0x2000); }
static void s_pos_near_w(void) { s_pop_pos_w(0x1F80); }
static void s_pos_start_w(void) { s_pop_pos_w(0x80); }

static int c_read_probe_256(void) { return read(2, probe, 256); }
static int c_read_probe_0x2080(void) { return read(2, probe, 0x2080); }
static int c_write_probe_256(void) { return write(2, probe, 256); }
static int c_write_probe_0x2080(void) { return write(2, probe, 0x2080); }

/* a refused transfer: the image, the generation count, the descriptor's position and the buffer are as the snapshot left them (checked
 * directly, before any follow-up transfer) */
static void check_untouched(void) {
    CHECK(memcmp(snap, img0, MCD_SIZE) == 0);
    CHECK_EQ(pc_card_model()->slot[0].generation, gen_before);
    CHECK_EQ(pc_card_model()->fd[2].pos, pos_before);
    CHECK(all_equal(probe, 0xC3, sizeof(probe)));
}
/* ... and the position did not move: from the position the refused call started at, the next transfer sees the bytes it should */
static void post_read_still_refused(int ret) {
    CHECK_EQ(ret, -1);
    check_untouched();
    CHECK_EQ(read(2, probe, 128), -1);
}
static void post_read_pos_near(int ret) {                  /* position 0x1F80 */
    CHECK_EQ(ret, -1);
    check_untouched();
    CHECK_EQ(read(2, probe, 128), 128);
    CHECK(memcmp(probe, img0 + 8192 + 0x1F80, 128) == 0);
}
static void post_read_pos_start(int ret) {                 /* position 0x80 */
    CHECK_EQ(ret, -1);
    check_untouched();
    CHECK_EQ(read(2, probe, 128), 128);
    CHECK(memcmp(probe, img0 + 8192 + 0x80, 128) == 0);
}
static void post_write_still_refused(int ret) {
    CHECK_EQ(ret, -1);
    check_untouched();
    CHECK_EQ(write(2, probe, 128), -1);
}
static void post_write_pos_near(int ret) {
    CHECK_EQ(ret, -1);
    check_untouched();
    CHECK_EQ(write(2, probe, 128), 128);                   /* it lands at 0x1F80: the last 128 bytes of the block */
    CHECK(all_equal(img0 + 8192 + 0x1F80, 0xC3, 128));
}
static void post_write_pos_start(int ret) {
    CHECK_EQ(ret, -1);
    check_untouched();
    CHECK_EQ(write(2, probe, 128), 128);
    CHECK(all_equal(img0 + 8192 + 0x80, 0xC3, 128));
}

static void s_search_started(void) {            /* "A" only, the search started and on it */
    s_pop();
    CHECK(firstfile("bu00:*", &de) == &de);
    nrec = 0;
}

static void s_search2(void) {                    /* "A" and "B", the search started and on "A" */
    uint32_t first;

    ready_cards(1, 0);
    CHECK_EQ(mcd_create(img0, "A", 1, &first), MCD_OK);
    CHECK_EQ(mcd_create(img0, "B", 1, &first), MCD_OK);
    CHECK(firstfile("bu00:*", &de) == &de);
    CHECK_EQ(strcmp(de.name, "A"), 0);
    nrec = 0;
}
static void s_search_card_out(void) {
    s_search2();
    pc_card_attach(0, NULL);
    nrec = 0;
}
static void s_table_full(void) {                  /* descriptors 2..15 in use */
    int fd;

    s_pop();
    for (fd = 2; fd < 16; fd++) {
        CHECK_EQ(open("bu00:A", 1), fd);
    }
    nrec = 0;
}
static void s_card_full(void) {                   /* 15 one-block files: no free block */
    uint32_t first;
    int i;

    ready_cards(1, 0);
    for (i = 0; i < 15; i++) {
        char name[8];

        snprintf(name, sizeof(name), "F%d", i);
        CHECK_EQ(mcd_create(img0, name, 1, &first), MCD_OK);
    }
}

static int c_open_new(void) { return open("bu00:B", 0x00010200); }
static int c_open_exist(void) { return open("bu00:A", 1); }
static int c_open_miss(void) { return open("bu00:Z", 1); }
static int c_open_empty(void) { return open("bu10:A", 1); }
static int c_open_unknown_dev(void) { return open("bu01:A", 1); }
static int c_create_dup(void) { return open("bu00:A", 0x00010200); }
static int c_create_full(void) { return open("bu00:ONE", 0x00010200); }
static int c_close2(void) { return close(2); }
static int c_close_bad(void) { return close(9); }
static int c_read128(void) { return read(2, big, 128); }
static int c_read_end(void) { return read(2, probe, 128); }
static int c_read_bad(void) { return read(9, big, 128); }
static int c_write128(void) { return write(2, big, 128); }
static int c_write_end(void) { return write(2, probe, 128); }
static int c_write_bad_fd(void) { return write(9, big, 128); }
static int c_format0(void) { return format("bu00:"); }
static int c_format1(void) { return format("bu10:"); }
static int c_format_unknown_dev(void) { return format("bu01:") == 0; }
static int c_first(void) { return firstfile("bu00:*", &de) == &de; }
static int c_first_none(void) { return firstfile("bu00:Z*", &de) == NULL; }
static int c_first_empty(void) { return firstfile("bu10:*", &de) == NULL; }
static int c_first_unformatted(void) { return firstfile("bu00:*", &de) == NULL; }
static int c_first_unknown_dev(void) { return firstfile("bu01:*", &de) == NULL; }
static int c_next(void) { return nextfile(&de) == NULL; }          /* the search is over, or none was started: nothing */
static int c_next_found(void) { return nextfile(&de) == &de && strcmp(de.name, "B") == 0; }

static void test_file_rows(void) {
    static const Row rows[] = {
        {"open, create", s_ready_1, c_open_new, 2, 1, 1, 0, 1, NULL, NULL},
        {"open, existing", s_pop, c_open_exist, 2, 1, 1, 0, 1, NULL, NULL},
        {"open, no such file", s_pop, c_open_miss, -1, 1, 1, 0, 1, NULL, NULL},
        {"open, empty slot", s_ready_1, c_open_empty, -1, 1, 1, 0, 8, NULL, NULL},
        {"open, not a card device", s_pop, c_open_unknown_dev, -1, 0, 0, 0, 0, NULL, NULL},
        {"open, descriptor table full", s_table_full, c_open_exist, -1, 1, 1, 0, 1, NULL, NULL},
        {"create, existing name", s_pop, c_create_dup, -1, 1, 1, 0, 1, NULL, NULL},
        {"create, card full", s_card_full, c_create_full, -1, 1, 1, 0, 1, NULL, NULL},
        {"close", s_pop_open_r, c_close2, 2, 1, 0, 0, 0, NULL, NULL},
        {"close, bad descriptor", s_pop, c_close_bad, -1, 0, 0, 0, 0, NULL, NULL},
        {"read", s_pop_open_r, c_read128, 128, 1, 1, 0, 1, NULL, NULL},
        {"read, at the end", s_pos_end_r, c_read_end, -1, 1, 0, 0, 0, pre_snapshot, post_read_still_refused},
        {"read, crossing the end", s_pos_near_r, c_read_probe_256, -1, 1, 0, 0, 0, pre_snapshot, post_read_pos_near},
        {"read, longer than the file", s_pos_start_r, c_read_probe_0x2080, -1, 1, 0, 0, 0, pre_snapshot, post_read_pos_start},
        {"read, bad descriptor", s_pop, c_read_bad, -1, 0, 0, 0, 0, NULL, NULL},
        {"write", s_pop_open_w, c_write128, 128, 1, 1, 0, 1, NULL, NULL},
        {"write, at the end", s_pos_end_w, c_write_end, -1, 1, 0, 0, 0, pre_snapshot, post_write_still_refused},
        {"write, crossing the end", s_pos_near_w, c_write_probe_256, -1, 1, 0, 0, 0, pre_snapshot, post_write_pos_near},
        {"write, longer than the file", s_pos_start_w, c_write_probe_0x2080, -1, 1, 0, 0, 0, pre_snapshot, post_write_pos_start},
        {"write, bad descriptor", s_pop, c_write_bad_fd, -1, 0, 0, 0, 0, NULL, NULL},
        {"format", s_pop, c_format0, 1, 1, 1, 0, 1, NULL, NULL},
        {"format, empty slot", s_ready_1, c_format1, 1, 1, 1, 0, 8, NULL, NULL},
        {"format, not a card device", s_pop, c_format_unknown_dev, 1, 0, 0, 0, 0, NULL, NULL},
        {"firstfile, found", s_pop, c_first, 1, 1, 1, 0, 1, NULL, NULL},
        {"firstfile, none", s_pop, c_first_none, 1, 1, 1, 0, 1, NULL, NULL},
        {"firstfile, empty slot", s_ready_1, c_first_empty, 1, 1, 1, 0, 8, NULL, NULL},
        {"firstfile, unformatted card", s_unfmt, c_first_unformatted, 1, 1, 1, 0, 1, NULL, NULL},
        {"firstfile, not a card device", s_pop, c_first_unknown_dev, 1, 0, 0, 0, 0, NULL, NULL},
        {"nextfile, the next file", s_search2, c_next_found, 1, 1, 0, 0, 0, NULL, NULL},
        {"nextfile, the search is over", s_search_started, c_next, 1, 1, 0, 0, 0, NULL, NULL},
        {"nextfile, no search started", s_pop, c_next, 1, 1, 0, 0, 0, NULL, NULL},
        {"nextfile, card taken out", s_search_card_out, c_next, 1, 1, 0, 0, 0, NULL, NULL},
    };

    run_rows(rows, sizeof(rows) / sizeof(rows[0]));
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

    /* [M, T5 replay] ... but once a _card_write of sector 0 has completed, a header without 'MC' no longer gives NEW: a formatted card whose frame 0
     * was rewritten as FF FF + zeros answers IOE (present, steps 61-64); the same card written at another sector keeps its structural test, an
     * all-zero image written at sector 0 flips from NEW to IOE, a write the change flag refused counts for nothing, and a swap resets it */
    ready_cards(1, 0);
    memset(img0, 0, MCD_SIZE);
    memset(sec, 0, sizeof(sec));
    _card_write(0, 7, sec);
    drain();
    _card_info(0);
    CHECK_EQ(drain(), SW(4) | HW(4));
    _new_card();
    _card_write(0, 0, sec);
    CHECK_EQ(drain(), HW(1));
    _card_info(0);
    CHECK_EQ(drain(), SW(1) | HW(1));
    _card_load(0);                               /* the load keeps the structural test (no measurement after a header write) */
    CHECK_EQ(drain(), SW(4) | HW(4));
    pc_card_attach(0, img0);
    _card_info(0);
    CHECK_EQ(drain(), SW(4) | HW(4));
    pc_card_attach(0, img0);
    _card_write(0, 0, sec);                      /* the flag is set, no waiver: refused, HW NEW only */
    CHECK_EQ(drain(), HW(4));
    CHECK_EQ(pc_card_model()->slot[0].frame0_written, 0);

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

/* T6 r2: the change flag and a pending `_new_card` under the file calls (the nfb/nfc/nfe/nfp/nfr captures, docs/pc-card.md "T6: images across"):
 * with the flag set and nothing pending the first successful `firstfile` / `open` of an existing file drops it; with the flag set and a `_new_card`
 * pending those two calls are refused (0 / -1, the ordinary events, the pending `_new_card` stays); everything else follows the ordinary rule. */
static void s_flag_card(void) {                  /* a card the BIOS has not seen: flag set, no `_bu_init`, one file "A" */
    uint32_t first;

    with_cards(1, 0);
    CHECK_EQ(mcd_create(img0, "A", 1, &first), MCD_OK);
    CHECK_EQ(pc_card_model()->slot[0].changed, 1);
    CHECK_EQ(pc_card_model()->pending, 0);
}

static void test_flag_and_pending(void) {
    unsigned ordinary, refused;
    int fd;

    /* nothing pending: a found firstfile drops the flag, the events are the ordinary ones */
    s_flag_card();
    nrec = 0;
    drain();
    CHECK(firstfile("bu00:*", &de) == &de);
    CHECK_EQ(pc_card_model()->slot[0].changed, 0);
    ordinary = drain();
    CHECK(ordinary != 0);

    /* nothing pending: a successful open of an existing file drops it */
    s_flag_card();
    CHECK_EQ(open("bu00:A", 1), 2);
    CHECK_EQ(pc_card_model()->slot[0].changed, 0);

    /* misses, nextfile, the descriptor calls, a create and a format drop nothing [A: not measured] */
    s_flag_card();
    CHECK(firstfile("bu00:Z*", &de) == NULL);
    CHECK_EQ(open("bu00:Z", 1), -1);
    CHECK_EQ(pc_card_model()->slot[0].changed, 1);
    CHECK_EQ(open("bu00:B", 0x00010200), 2);
    CHECK_EQ(write(2, probe, 0x80), 0x80);
    CHECK_EQ(close(2), 2);
    CHECK_EQ(format("bu00:"), 1);
    CHECK_EQ(pc_card_model()->slot[0].changed, 1);

    /* flag set, `_new_card` pending: firstfile is refused with the ordinary events and no search starts; it uses the waiver up and the flag stays,
     * so the two `_card_info` calls after it answer NEW and NEW [M: nfcd, drained and settled] */
    s_flag_card();
    _new_card();
    nrec = 0;
    drain();
    memset(&de, 0x5A, sizeof de);
    CHECK(firstfile("bu00:*", &de) == NULL);
    CHECK_EQ(de.name[0], 0x5A);                  /* the buffer is as the caller left it */
    CHECK_EQ(pc_card_model()->slot[0].changed, 1);
    CHECK_EQ(pc_card_model()->pending, 0);
    refused = drain();
    CHECK_EQ(refused, ordinary);
    CHECK(nextfile(&de) == NULL);                /* no search was started */
    CHECK_EQ(_card_info(0), 1);
    CHECK_EQ(drain(), 0x44u);                    /* NEW, SW and HW */
    CHECK_EQ(_card_info(0), 1);
    CHECK_EQ(drain(), 0x44u);

    /* the same for open of an existing file [M: nfed]: -1, no descriptor taken (the next open gets the first one), the waiver used up */
    s_flag_card();
    _new_card();
    drain();
    CHECK_EQ(open("bu00:A", 1), -1);
    CHECK_EQ(pc_card_model()->slot[0].changed, 1);
    CHECK_EQ(pc_card_model()->pending, 0);
    drain();
    CHECK_EQ(_card_info(0), 1);
    CHECK_EQ(drain(), 0x44u);
    CHECK_EQ(_card_info(0), 1);
    CHECK_EQ(drain(), 0x44u);
    CHECK_EQ(open("bu00:A", 1), 2);              /* nothing pending now: it succeeds, takes the first descriptor and drops the flag */
    CHECK_EQ(pc_card_model()->slot[0].changed, 0);

    /* the control: no file call, the waiver is still there, so the first answer is IOE and the second NEW */
    s_flag_card();
    _new_card();
    drain();
    CHECK_EQ(_card_info(0), 1);
    CHECK_EQ(drain(), 0x11u);
    CHECK_EQ(_card_info(0), 1);
    CHECK_EQ(drain(), 0x44u);

    /* a create is not refused (not measured): it takes the pending call and leaves the flag up */
    s_flag_card();
    _new_card();
    fd = open("bu00:B", 0x00010200);
    CHECK_EQ(fd, 2);
    CHECK_EQ(pc_card_model()->pending, 0);
    CHECK_EQ(pc_card_model()->slot[0].changed, 1);

    /* flag clear, `_new_card` pending: the open of an existing file goes through [M: newfile trial 4] and takes the pending call; firstfile
     * follows the ordinary rule too [A] */
    ready_cards(1, 0);
    {
        uint32_t first;

        CHECK_EQ(mcd_create(img0, "A", 1, &first), MCD_OK);
    }
    _new_card();
    CHECK_EQ(open("bu00:A", 1), 2);
    CHECK_EQ(pc_card_model()->pending, 0);
    CHECK_EQ(pc_card_model()->slot[0].changed, 0);
    _new_card();
    CHECK(firstfile("bu00:*", &de) == &de);
    CHECK_EQ(pc_card_model()->pending, 0);

    /* an empty slot: the ordinary refusal of the absent card, the change flag does not exist */
    with_cards(0, 0);
    _new_card();
    CHECK(firstfile("bu00:*", &de) == NULL);
    CHECK_EQ(open("bu00:A", 1), -1);
}

static void test_aliases(void) {
    CHECK_EQ(strcmp(XSTR(open), "psyq_open"), 0);
    CHECK_EQ(strcmp(XSTR(read), "psyq_read"), 0);
    CHECK_EQ(strcmp(XSTR(write), "psyq_write"), 0);
    CHECK_EQ(strcmp(XSTR(close), "psyq_close"), 0);
    CHECK((void *)open == (void *)psyq_open && (void *)read == (void *)psyq_read && (void *)write == (void *)psyq_write &&
          (void *)close == (void *)psyq_close);
}

/* ---- the game's own call sequences, from a client written against the BIOS calls ----------------------------------------------------- */

/* The card layer of the game (docs/pc-card.md, "Memory card"; design note 1.1, 1.3, 3.2) as test-only C, call by call from the asm of
 * Card_init (boot), Card_wait_sw_event / Card_wait_hw_event (the waits), Card_flush_sw_events / Card_flush_hw_events (the flushes), Card_ready_check (ready),
 * Card_probe (present?), Card_free_blocks (free blocks), Card_file_write (save), Card_file_read (load) and Card_format (format). The waits test
 * their four events in a fixed order and return on the first hit (a hit consumes it), bounded here so a wait that cannot end is a failure and
 * not a hang; the flushes are one TestEvent per event. Every card call goes through a wrapper that checks the clock did not move: the only
 * time that passes is the game's own VSync calls. Nothing drains the events between helpers, so what one helper leaves ready is what the
 * next one finds. */

#define TICKED(ret, name, params, args)                                                                      \
    static ret t_##name params {                                                                             \
        uint64_t t = pc_clock_now();                                                                         \
        ret r = name args;                                                                                   \
        CHECK(pc_clock_now() == t);                                                                          \
        return r;                                                                                            \
    }

TICKED(s32, _card_info, (s32 chan), (chan))
TICKED(s32, _card_load, (s32 chan), (chan))
TICKED(s32, _card_clear, (s32 chan), (chan))
TICKED(s32, open, (const char *n, u32 f), (n, f))
TICKED(s32, read, (s32 fd, void *b, s32 n), (fd, b, n))
TICKED(s32, write, (s32 fd, void *b, s32 n), (fd, b, n))
TICKED(s32, close, (s32 fd), (fd))
TICKED(s32, format, (const char *d), (d))
TICKED(DIRENTRY *, firstfile, (const char *p, DIRENTRY *e), (p, e))
TICKED(DIRENTRY *, nextfile, (DIRENTRY *e), (e))

/* event indices (ev[]): software IOE 0, ERROR 1, NEW 2, TIMEOUT 3; hardware the same + 4 */
static int g_wait(const int order[4]) {
    int polls, k;

    for (polls = 0; polls < 1000; polls++) {
        for (k = 0; k < 4; k++) {
            if (TestEvent(ev[order[k]])) {
                return k;
            }
        }
    }
    CHECK(!"a wait that nothing ends");
    return -1;
}

static int g_wait_sw(void) {                     /* Card_wait_sw_event: IOE, TIMEOUT, NEW, ERROR -> 0, 1, 2, 3 */
    static const int order[4] = {0, 3, 2, 1};

    return g_wait(order);
}

static int g_wait_hw(void) {                     /* Card_wait_hw_event: IOE, TIMEOUT, ERROR, NEW -> 0, 1, 2, 3 */
    static const int order[4] = {4, 7, 5, 6};

    return g_wait(order);
}

static void g_flush(int base_idx) {              /* Card_flush_sw_events / Card_flush_hw_events: IOE, TIMEOUT, ERROR, NEW within a class */
    static const int off[4] = {0, 3, 1, 2};
    int i;

    for (i = 0; i < 4; i++) {
        TestEvent(ev[base_idx + off[i]]);
    }
}
static void g_flush_sw(void) { g_flush(0); }     /* Card_flush_sw_events */
static void g_flush_hw(void) { g_flush(4); }     /* Card_flush_hw_events */

/* Card_init: the boot function's card part (the events are opened by base()); the calls return 0 / 1 and the clock stays */
static void g_boot(void) {
    uint64_t t = pc_clock_now();

    CHECK_EQ(InitCARD(1), 0);
    StartCARD();
    _bu_init();
    CHECK(pc_clock_now() == t);
}

static u32 vblank_gap72;                         /* vblanks between ready's VSync(0) and VSync(72) returning, from the last ready */

/* Card_ready_check(slot): 0 ready, 1 no card, 3 error/unformatted-after-clear, 4 card changed */
static int g_ready(int slot) {
    int chan = slot << 4, r, restarts;
    u32 vb0;

    VSync(0);
    vb0 = pc_clock_vblanks();
    for (restarts = 0; restarts < 4; restarts++) {
        g_flush_sw();
        t__card_info(chan);                      /* the return is not read */
        r = g_wait_sw();
        if (r == 3) {
            return 3;
        }
        if (r == 1) {
            return 1;
        }
        if (r == 2) {                            /* NEW: HW flush, _card_clear (return read), HW wait, then the load: no second _card_info */
            g_flush_hw();
            if (t__card_clear(chan) != 1) {
                continue;
            }
            if (g_wait_hw() != 0) {
                return 3;
            }
        }
        g_flush_sw();
        t__card_load(chan);                      /* the return is not read */
        VSync(0x48);
        vblank_gap72 = pc_clock_vblanks() - vb0;
        r = g_wait_sw();
        return r == 2 ? 4 : (r != 0 ? 3 : 0);
    }
    CHECK(!"ready restarted for ever");
    return -2;
}

/* Card_probe(slot): _card_info then the SW wait, no flush before it: TIMEOUT 0, NEW 1, IOE 1, ERROR -1 */
static int g_present(int slot) {
    int r;

    t__card_info(slot << 4);
    r = g_wait_sw();
    return r == 1 ? 0 : (r == 2 ? 1 : (r == 0 ? 1 : -1));
}

/* Card_free_blocks(slot): blocks left, from the size word of every entry the directory walk returns */
static int g_free_blocks(int slot) {
    DIRENTRY buf;
    s32 left = 0x1E000;

    CHECK_EQ(offsetof(DIRENTRY, size), 0x18);
    if (t_firstfile(slot ? "bu10:*" : "bu00:*", &buf) == &buf) {
        left -= buf.size;
        while (t_nextfile(&buf) == &buf) {
            left -= buf.size;
        }
    }
    return left >> 13;
}

static const char *const prefix[2] = {"bu00:", "bu10:"};
static void save_name(char *path, size_t n, int slot, int idx) {
    snprintf(path, n, "%sBASLUS-00603-DASH%02d", prefix[slot], idx);        /* the prefix from the table Card_device_prefixes + one of the five names */
}

/* Card_file_write(slot, name, buf, n): 0, -1, 2 card full, or ready's code */
static int g_save(int slot, int idx, void *buf, int n) {
    char path[40];
    int r, fd;
    u32 blocks, left;

    r = g_ready(slot);
    if (r != 0) {
        return r;
    }
    blocks = (u32)(n + 0x1FFF) >> 13;
    left = (u32)g_free_blocks(slot);
    save_name(path, sizeof(path), slot, idx);
    fd = t_open(path, 2);
    if (fd == -1) {
        fd = t_open(path, (blocks << 16) | 0x200);
        if (fd == -1) {
            return left < blocks ? 2 : -1;
        }
        if (t_close(fd) == -1) {
            return -1;
        }
        fd = t_open(path, 2);
        if (fd == -1) {
            return -1;
        }
    }
    if (t_write(fd, buf, n) == -1) {
        return -1;                               /* a failed write bypasses the close */
    }
    t_close(fd);
    return 0;
}

/* Card_file_read(slot, name, buf, n): 0, -1, 2 (missing and no room), 3, or ready's code */
static int g_load(int slot, int idx, void *buf, int n) {
    char path[40];
    int r, fd;
    u32 blocks, left;

    r = g_ready(slot);
    if (r != 0) {
        return r;
    }
    blocks = (u32)(n + 0x1FFF) >> 13;
    left = (u32)g_free_blocks(slot);
    save_name(path, sizeof(path), slot, idx);
    fd = t_open(path, 1);
    if (fd == -1) {
        return left < blocks ? 2 : -1;
    }
    if (t_read(fd, buf, n) == -1) {
        return 3;                                /* a failed read bypasses the close */
    }
    t_close(fd);
    return 0;
}

/* Card_format(slot): -1 for no card, else format and ready again: 0 unless that says no card */
static int g_format(int slot) {
    if (g_ready(slot) == 1) {
        return -1;
    }
    t_format(prefix[slot]);                      /* the return is ignored */
    return g_ready(slot) == 1 ? -1 : 0;
}

/* the file the game made, found by the test's own reading of the directory */
static const uint8_t *file_bytes(const uint8_t *img, int slot, int idx, McdEntry *e) {
    char path[40];

    save_name(path, sizeof(path), slot, idx);
    if (mcd_find(img, path + 5, e) != MCD_OK) {
        return NULL;
    }
    return img + (size_t)e->block * 8192;
}

static void fill_pattern(uint8_t *p, int n, int seed) {
    int i;

    for (i = 0; i < n; i++) {
        p[i] = (uint8_t)(i * 7 + (i >> 8) + seed);
    }
}

/* boot with the cards as attached, the way the game runs it: the BIOS sees them (the change flags are cleared), the events _bu_init left
 * ready stay ready */
static void game_boot(int slot0, int slot1) {
    with_cards(slot0, slot1);
    g_boot();
}

static void test_game_ready(void) {
    /* ready, a card the BIOS has seen: flush, _card_info -> IOE, wait 0, flush, _card_load, VSync(72), wait 0. What is left is the load's HW IOE
     * (the wait took the SW one) and the ready ended 72 vblanks after it began */
    game_boot(1, 0);
    nrec = 0;
    CHECK_EQ(g_ready(0), 0);
    CHECK(vblank_gap72 >= 72);
    CHECK_EQ(count_kind(2), 8);                  /* two card calls: _card_info, _card_load, four internal resets each */
    CHECK_EQ(count_kind(1), 0);
    CHECK_EQ(drain(), HW(1));

    /* slot 2 is empty: _card_info -> TIMEOUT in both classes, the wait takes the SW one (1) and ready ends without a load */
    CHECK_EQ(g_ready(1), 1);
    CHECK_EQ(drain(), HW(8));

    /* the boot left HW TIMEOUT ready (slot 2 empty): the first ready of a formatted slot 1 does not care, _card_info resets it */
    game_boot(1, 0);
    CHECK_EQ(drain(), HW(8));
    game_boot(1, 0);
    CHECK_EQ(g_ready(0), 0);
    CHECK_EQ(drain(), HW(1));

    /* the NEW branch exactly: a card swapped in after the boot (the change flag set). Flush SW, _card_info -> NEW both classes, wait 2, HW flush,
     * _card_clear (returns 1), HW wait 0, SW flush, _card_load, VSync(72), SW wait 0. Three card calls, no second _card_info: 12 internal
     * resets and no vector call; sector 63 holds the 128 bytes at RAM address 0, the flag is down */
    game_boot(1, 0);
    drain();
    memset(ps1ram, 0x3C, 128);
    pc_card_attach(0, img0);                     /* a swap: the change flag is set again */
    CHECK_EQ(pc_card_model()->slot[0].changed, 1);
    nrec = 0;
    CHECK_EQ(g_ready(0), 0);
    CHECK(vblank_gap72 >= 72);
    CHECK_EQ(count_kind(2), 12);
    CHECK_EQ(count_kind(1), 0);
    CHECK_EQ(pc_card_model()->slot[0].changed, 0);
    CHECK(memcmp(img0 + 63 * 128, ps1ram, 128) == 0);
    CHECK_EQ(drain(), HW(1));
    memset(ps1ram, 0, 128);
    nrec = 0;
    CHECK_EQ(g_ready(0), 0);                     /* the next ready is the plain one: two calls */
    CHECK_EQ(count_kind(2), 8);

    /* an unformatted card takes the NEW branch and the load says NEW again: 4 (card changed); the format flow then formats it and the second
     * ready is 0; no card (slot 2): -1 without a format call (no vector traffic) */
    game_boot(1, 0);
    memset(img0, 0, MCD_SIZE);
    CHECK_EQ(g_ready(0), 4);
    CHECK_EQ(mcd_formatted(img0), 0);
    CHECK_EQ(g_format(0), 0);
    CHECK_EQ(mcd_formatted(img0), 1);
    CHECK(firstfile("bu00:*", &de) == NULL);
    nrec = 0;
    CHECK_EQ(g_format(1), -1);
    CHECK_EQ(count_kind(1), 0);

    /* present?: no flush before its _card_info, so a stale software event of an earlier call is visible: a TIMEOUT left by slot 2's info is
     * still ready after the check of slot 1 (whose IOE comes first in the wait's order) */
    game_boot(1, 0);
    drain();
    CHECK_EQ(g_present(0), 1);
    CHECK_EQ(g_present(1), 0);
    t__card_info(0x10);                          /* SW TIMEOUT, HW TIMEOUT ready, nobody waits */
    CHECK_EQ(g_present(0), 1);                   /* IOE before TIMEOUT: the check says present ... */
    CHECK_EQ(drain(), SW(8) | HW(1));            /* ... and the stale TIMEOUT stays */
}

static void test_game_save_load(void) {
    static uint8_t save[5][0x1F00], got[0x1F00];
    McdEntry e;
    const uint8_t *f;
    int i, free0;
    static uint8_t other[0x180 * 5];

    for (i = 0; i < 5; i++) {
        fill_pattern(save[i], 0x1F00, 11 * i + 1);
    }

    /* save the first slot: ready, free blocks (15), open for write -> -1, create 1 block, close, open for write, write 0x1F00, close */
    game_boot(1, 1);
    CHECK_EQ(g_free_blocks(0), 15);
    CHECK_EQ(g_save(0, 0, save[0], 0x1F00), 0);
    f = file_bytes(img0, 0, 0, &e);
    CHECK(f != NULL);
    CHECK_EQ(e.size, 0x2000);
    CHECK(f != NULL && memcmp(f, save[0], 0x1F00) == 0);
    CHECK_EQ(g_free_blocks(0), 14);
    CHECK_EQ(g_free_blocks(1), 15);              /* the other card is another card */
    CHECK_EQ(drain(), HW(1));                    /* the last call of a save is the write's close: the HW IOE of the write is what is left */

    /* load it back: the same 0x1F00 bytes, and nothing beyond them touched */
    memset(got, 0xEE, sizeof(got));
    CHECK_EQ(g_load(0, 0, got, 0x1F00), 0);
    CHECK(memcmp(got, save[0], 0x1F00) == 0);
    /* another name is not there: -1 while there is room */
    CHECK_EQ(g_load(0, 3, got, 0x1F00), -1);
    /* saving over the file: the first open (write) finds it, no create */
    CHECK_EQ(g_save(0, 0, save[1], 0x1F00), 0);
    f = file_bytes(img0, 0, 0, &e);
    CHECK(f != NULL && memcmp(f, save[1], 0x1F00) == 0);
    CHECK_EQ(g_free_blocks(0), 14);

    /* all five names, on both cards */
    for (i = 0; i < 5; i++) {
        CHECK_EQ(g_save(0, i, save[i], 0x1F00), 0);
        CHECK_EQ(g_save(1, i, save[4 - i], 0x1F00), 0);
    }
    CHECK_EQ(g_free_blocks(0), 10);
    CHECK_EQ(g_free_blocks(1), 10);
    for (i = 0; i < 5; i++) {
        memset(got, 0, sizeof(got));
        CHECK_EQ(g_load(0, i, got, 0x1F00), 0);
        CHECK(memcmp(got, save[i], 0x1F00) == 0);
        memset(got, 0, sizeof(got));
        CHECK_EQ(g_load(1, i, got, 0x1F00), 0);
        CHECK(memcmp(got, save[4 - i], 0x1F00) == 0);
    }

    /* a card with no free block: save of a new name -> 2, load of a missing name -> 2 */
    game_boot(1, 0);
    for (i = 0; i < 15; i++) {
        char name[12];
        uint32_t first;

        snprintf(name, sizeof(name), "X%d", i);
        CHECK_EQ(mcd_create(img0, name, 1, &first), MCD_OK);
    }
    CHECK_EQ(g_free_blocks(0), 0);
    CHECK_EQ(g_save(0, 0, save[0], 0x1F00), 2);
    CHECK_EQ(g_load(0, 0, got, 0x1F00), 2);

    /* list x5: the list handler runs the full load helper for each of the five names with 0x180 bytes: five ready sequences (five VSync(72)),
     * five free-block walks, open, read 0x180, close. Saved: 0, 1, 3; the others are missing with room left: -1. The event state is carried
     * through all five (nothing is drained), and what is left at the end is the last call's HW IOE */
    game_boot(1, 0);
    for (i = 0; i < 5; i += 1) {
        if (i != 2 && i != 4) {
            CHECK_EQ(g_save(0, i, save[i], 0x1F00), 0);
        }
    }
    {
        static const int want[5] = {0, 0, -1, 0, -1};
        u32 vb = pc_clock_vblanks();

        memset(other, 0, sizeof(other));
        nrec = 0;
        for (i = 0; i < 5; i++) {
            CHECK_EQ(g_load(0, i, other + 0x180 * i, 0x180), want[i]);
            CHECK(vblank_gap72 >= 72);
        }
        CHECK(pc_clock_vblanks() - vb >= 5 * 72);
        for (i = 0; i < 5; i++) {
            if (want[i] == 0) {
                CHECK(memcmp(other + 0x180 * i, save[i], 0x180) == 0);
            } else {
                CHECK(all_equal(other + 0x180 * i, 0, 0x180));
            }
        }
        CHECK_EQ(drain(), HW(1));
    }
    free0 = g_free_blocks(0);
    CHECK_EQ(free0, 12);
}

static void test_game_format(void) {
    uint32_t first;
    McdEntry e;

    /* format: ready, format("bu00:") (return ignored), ready again. Everything is gone, the card answers 0 */
    game_boot(1, 0);
    CHECK_EQ(mcd_create(img0, "KEEP", 2, &first), MCD_OK);
    CHECK_EQ(g_format(0), 0);
    CHECK(mcd_find(img0, "KEEP", &e) != MCD_OK);
    CHECK_EQ(g_free_blocks(0), 15);
    CHECK_EQ(g_ready(0), 0);
    CHECK_EQ(drain(), HW(1));
}

/* ---- loud failures: the [A] cases that stop the program, caught through the fatal hook -------------------------------------------------- */

static jmp_buf fatal_jb;
static char fatal_msg[320];
static int fatal_armed;

static void on_fatal(const char *msg) {
    if (fatal_armed) {
        snprintf(fatal_msg, sizeof(fatal_msg), "%s", msg);
        longjmp(fatal_jb, 1);
    }
}

#define EXPECT_FATAL(stmt, needle)                                                                           \
    do {                                                                                                     \
        Ps1FatalHook old_ = ps1_set_fatal_hook(on_fatal);                                                    \
        fatal_armed = 1;                                                                                     \
        fatal_msg[0] = 0;                                                                                    \
        if (setjmp(fatal_jb) == 0) {                                                                         \
            stmt;                                                                                            \
            fatal_armed = 0;                                                                                 \
            CHECK(!"the call did not stop");                                                                 \
        } else {                                                                                             \
            fatal_armed = 0;                                                                                 \
            CHECK(strstr(fatal_msg, needle) != NULL);                                                        \
        }                                                                                                    \
        ps1_set_fatal_hook(old_);                                                                            \
    } while (0)

static void test_loud_failures(void) {
    ready_cards(1, 0);
    EXPECT_FATAL(_card_write(0, 0x400, sec), "0x400");
    ready_cards(1, 0);
    EXPECT_FATAL(_card_write(0, 5, NULL), "NULL buffer");
    ready_cards(1, 0);
    EXPECT_FATAL(_card_info(0x20), "channel 0x20");
    ready_cards(1, 0);
    EXPECT_FATAL(open("bu00:A", 0x8000u | 1u), "asynchronous");
    EXPECT_FATAL(pc_card_attach(2, NULL), "slot 2");
}

void card_model_tests(int *checks_out, int *failures_out) {
    test_driver_rows();
    test_file_rows();
    test_t1_corrections();
    test_reset_order();
    test_descriptors();
    test_iterator();
    test_flag_and_pending();
    test_file_contents();
    test_aliases();
    test_game_ready();
    test_game_save_load();
    test_game_format();
    test_loud_failures();
    *checks_out += checks;
    *failures_out += failures;
}
