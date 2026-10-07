/* pc_cardtest: the memory-card image core (src/pc/card/mcd.c), part 1 (M7 task 19, T2; docs/pc-card.md, "Memory card", "T2: image core").
 * No game data, no SDL3. Every expected value is derived by hand from psx-spx's layout (the frames' bytes written out below, each checksum
 * worked out in the comment) or from the T1 measurements; the second reading of the rules is tools/pc/mcd_ref.py, and
 *
 *     pc_cardtest --replay IMAGE OPS OUT
 *
 * plays an operation file (the format of mcd_ref.py's docstring) on an image and writes the result lines the reference writes
 * (tests/test_mcd_ref.py compares them); `pc_cardtest --libcard-replay IN OUT [--mutant NAME]` is the C side of `make pc-libcard` (replay.c), and
 * `pc_cardtest --card-image read IMG1|- IMG2|- SPEC... | write OUT1 OUT2 SPEC...` the C side of `make pc-card-image` (image.c).
 * Without arguments it runs the self tests and prints one line, `pc-cardtest: PASS (...)`. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mcd.h"

static int checks, failures;

void card_model_tests(int *checks_out, int *failures_out);   /* model_test.c: part 2, the operation model and the BIOS-call HLE */
void card_host_tests(int *checks_out, int *failures_out);    /* host_test.c: part 3, the host side (files, lock, write-back, kill -9) */
int card_replay(const char *in_path, const char *out_path, const char *mutant_name);   /* replay.c: `make pc-libcard`'s C side */
int card_image(int argc, char **argv);                                                  /* image.c: `make pc-card-image`'s C side */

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
        unsigned long long va_ = (unsigned long long)(a), vb_ = (unsigned long long)(b);                     \
        checks++;                                                                                            \
        if (va_ != vb_) {                                                                                    \
            failures++;                                                                                      \
            fprintf(stderr, "pc-cardtest: FAIL %s:%d: %s = 0x%llx, expected %s = 0x%llx\n", __FILE__, __LINE__, #a, va_, #b, vb_); \
        }                                                                                                    \
    } while (0)

static uint8_t img[MCD_SIZE];
static uint8_t snap[MCD_SIZE];

static uint8_t *fr(uint32_t n) {
    return img + (size_t)n * MCD_FRAME;
}

/* a frame from its leading bytes, zero padded, byte 127 = `sum` (the sum is worked out by hand at every call) */
static void expect_frame(uint32_t n, const uint8_t *lead, size_t nlead, uint8_t sum, const char *what) {
    uint8_t want[MCD_FRAME];
    memset(want, 0, sizeof want);
    memcpy(want, lead, nlead);
    want[127] = sum;
    checks++;
    if (memcmp(fr(n), want, MCD_FRAME) != 0) {
        failures++;
        fprintf(stderr, "pc-cardtest: FAIL frame %u (%s) differs from its expected bytes\n", n, what);
    }
}

static int all_bytes(const uint8_t *p, size_t n, uint8_t v) {
    size_t i;
    for (i = 0; i < n; i++)
        if (p[i] != v)
            return 0;
    return 1;
}

/* the data of a write: byte i = (seed * 31 + i * 7 + (i >> 8)) & 255 (the operation files' formula) */
static void pattern(uint8_t *p, uint32_t seed, uint32_t n) {
    uint32_t i;
    for (i = 0; i < n; i++)
        p[i] = (uint8_t)(seed * 31 + i * 7 + (i >> 8));
}

static uint32_t crc32_of(const uint8_t *p, size_t n) {
    uint32_t c = 0xFFFFFFFFu;
    size_t i;
    int b;
    for (i = 0; i < n; i++) {
        c ^= p[i];
        for (b = 0; b < 8; b++)
            c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

/* mark the directory frame of block k as deleted (states 0xA1/0xA2/0xA3 by position in the chain) and fix its sum: a delete as psx-spx
 * names the states, for the fragmented-space tests (the core has no delete: the game never calls it) */
static void delete_frame(uint32_t k, uint8_t state) {
    uint8_t *f = fr(k);
    f[0] = state;
    f[127] = mcd_xor(f, 127);
}

static void bad_sum(uint32_t k) {
    fr(k)[127] ^= 0x55;
}

/* ---- the tests ------------------------------------------------------------------------------------------------------------------- */

static void test_checksum_and_size(void) {
    static const uint8_t a[3] = {1, 2, 3};
    static const uint8_t mc[2] = {0x4D, 0x43};
    uint8_t ff[128];
    memset(ff, 0xFF, sizeof ff);
    CHECK_EQ(mcd_xor(a, 0), 0);
    CHECK_EQ(mcd_xor(a, 3), 0);            /* 1 ^ 2 ^ 3 */
    CHECK_EQ(mcd_xor(a, 2), 3);
    CHECK_EQ(mcd_xor(mc, 2), 0x0E);        /* "MC": psx-spx's "usually 0Eh" */
    CHECK_EQ(mcd_xor(ff, 127), 0xFF);      /* an odd number of 0xFF */
    CHECK_EQ(mcd_xor(ff, 128), 0x00);
    CHECK(mcd_size_ok(131072));
    CHECK(!mcd_size_ok(0));
    CHECK(!mcd_size_ok(131071));
    CHECK(!mcd_size_ok(131073));
    CHECK(!mcd_size_ok(131072 * 2));
    CHECK_EQ(MCD_SIZE, 0x20000);
    CHECK_EQ(MCD_BLOCK * 16, MCD_SIZE);
    CHECK_EQ(MCD_FRAME * 64, MCD_BLOCK);
}

static void test_format(void) {
    static const uint8_t header[2] = {'M', 'C'};
    static const uint8_t freedir[10] = {0xA0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFF};
    static const uint8_t nobroken[10] = {0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF};
    uint32_t k;
    memset(img, 0x5A, sizeof img);
    mcd_format(img);
    expect_frame(0, header, 2, 0x0E, "header: MC, 0x4D ^ 0x43");
    for (k = 1; k <= 15; k++)
        expect_frame(k, freedir, sizeof freedir, 0xA0, "free directory frame: 0xA0 ^ 0xFF ^ 0xFF");
    for (k = 16; k <= 35; k++)
        expect_frame(k, nobroken, sizeof nobroken, 0x00, "empty broken-sector frame: 4 * 0xFF ^ 2 * 0xFF");
    /* everything after frame 35 is as it was: the replacement frames, the unused frames, the write test, every data block */
    CHECK(all_bytes(img + 36 * MCD_FRAME, MCD_SIZE - 36 * MCD_FRAME, 0x5A));
    CHECK(mcd_formatted(img));
    CHECK(mcd_dir_frame_ok(img, 1) && mcd_dir_frame_ok(img, 15));
    CHECK(!mcd_dir_frame_ok(img, 0));                           /* frame 0 and 16 are not directory frames: the function takes 1..15 */
    CHECK(!mcd_dir_frame_ok(img, 16));
    CHECK_EQ(mcd_free_blocks(img), 15);
    /* formatting is idempotent */
    memcpy(snap, img, sizeof img);
    mcd_format(img);
    CHECK(memcmp(snap, img, sizeof img) == 0);
}

static void test_fresh(void) {
    static const uint8_t header[2] = {'M', 'C'};
    uint32_t k;
    memset(img, 0xC3, sizeof img);
    mcd_make_fresh(img);
    expect_frame(0, header, 2, 0x0E, "header");
    CHECK(all_bytes(fr(36), 27 * MCD_FRAME, 0x00));        /* frames 36-62: zero (not 0xFF) */
    CHECK(memcmp(fr(63), fr(0), MCD_FRAME) == 0);           /* the write-test frame is frame 0 */
    CHECK(all_bytes(img + MCD_BLOCK, MCD_SIZE - MCD_BLOCK, 0x00));
    for (k = 1; k <= 15; k++)
        CHECK(mcd_dir_frame_ok(img, k));
    CHECK_EQ(mcd_free_blocks(img), 15);
    CHECK(mcd_formatted(img));
}

static void test_unformatted(void) {
    McdEntry e;
    McdIter it;
    uint32_t fb = 99;
    memset(img, 0, sizeof img);
    CHECK(!mcd_formatted(img));
    CHECK_EQ(mcd_find(img, "X", &e), MCD_E_UNFORMATTED);
    CHECK_EQ(mcd_first(img, "*", &it, &e), MCD_E_UNFORMATTED);
    CHECK_EQ(mcd_create(img, "X", 1, &fb), MCD_E_UNFORMATTED);
    CHECK_EQ(fb, 99);
    CHECK(all_bytes(img, MCD_SIZE, 0));                    /* nothing was written */
    /* an "M" alone is not a header; "MC" is, whatever follows and whatever the sum (measured: a bad header sum is not checked) */
    img[0] = 'M';
    CHECK(!mcd_formatted(img));
    img[1] = 'C';
    CHECK(mcd_formatted(img));
    /* every directory frame is all zero: its sum is right (0 ^ 0) and its state 0 is neither in use nor free, so no block is free */
    CHECK_EQ(mcd_free_blocks(img), 0);
    CHECK_EQ(mcd_create(img, "X", 1, &fb), MCD_E_FULL);
    CHECK(all_bytes(img + 2, MCD_SIZE - 2, 0));
}

static void create_ok(const char *name, uint32_t blocks, uint32_t want_first) {
    uint32_t fb = 0;
    CHECK_EQ(mcd_create(img, name, blocks, &fb), MCD_OK);
    CHECK_EQ(fb, want_first);
}

static void test_create_chains(void) {
    static const uint8_t f1[] = {0x51, 0, 0, 0, 0x00, 0x20, 0, 0, 0xFF, 0xFF, 'A'};
    static const uint8_t f2[] = {0x51, 0, 0, 0, 0x00, 0x60, 0, 0, 0x02, 0x00, 'B', 'B'};
    static const uint8_t f3[] = {0x52, 0, 0, 0, 0, 0, 0, 0, 0x03, 0x00};
    static const uint8_t f4[] = {0x53, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFF};
    static const uint8_t f5[] = {0x51, 0, 0, 0, 0x00, 0x40, 0, 0, 0x05, 0x00, 'C', 'C'};
    uint8_t blocks[MCD_DATA_BLOCKS];
    uint32_t n;
    McdEntry e;
    memset(img, 0xC3, sizeof img);
    mcd_format(img);
    memcpy(snap, img, sizeof img);
    create_ok("A", 1, 1);
    /* 0x51 ^ 0x20 ^ 0xFF ^ 0xFF ^ 'A'(0x41) = 0x30 */
    expect_frame(1, f1, sizeof f1, 0x30, "A: one block");
    create_ok("BB", 3, 2);
    /* blocks 2,3,4: 0x51 ^ 0x60 ^ 0x02 ^ 'B' ^ 'B' = 0x33; 0x52 ^ 0x03 = 0x51; 0x53 ^ 0xFF ^ 0xFF = 0x53 */
    expect_frame(2, f2, sizeof f2, 0x33, "BB first");
    expect_frame(3, f3, sizeof f3, 0x51, "BB middle");
    expect_frame(4, f4, sizeof f4, 0x53, "BB last");
    create_ok("CC", 2, 5);
    /* blocks 5,6: 0x51 ^ 0x40 ^ 0x05 ^ 'C' ^ 'C' = 0x14; the last 0x53 */
    expect_frame(5, f5, sizeof f5, 0x14, "CC first");
    expect_frame(6, f4, sizeof f4, 0x53, "CC last");
    /* only the six frames changed: frames 1-6; the data blocks keep their 0xC3 (create does not clear) */
    CHECK(memcmp(img, snap, MCD_FRAME) == 0);
    CHECK(memcmp(img + 7 * MCD_FRAME, snap + 7 * MCD_FRAME, MCD_SIZE - 7 * MCD_FRAME) == 0);
    CHECK_EQ(mcd_free_blocks(img), 9);
    CHECK_EQ(mcd_chain(img, 1, blocks, &n), MCD_OK);
    CHECK(n == 1 && blocks[0] == 1);
    CHECK_EQ(mcd_chain(img, 2, blocks, &n), MCD_OK);
    CHECK(n == 3 && blocks[0] == 2 && blocks[1] == 3 && blocks[2] == 4);
    CHECK_EQ(mcd_chain(img, 5, blocks, &n), MCD_OK);
    CHECK(n == 2 && blocks[0] == 5 && blocks[1] == 6);
    CHECK_EQ(mcd_chain(img, 3, blocks, &n), MCD_E_CHAIN);      /* a middle block is not the start of a file */
    CHECK_EQ(mcd_chain(img, 7, blocks, &n), MCD_E_CHAIN);      /* nor is a free one */
    CHECK_EQ(mcd_chain(img, 0, blocks, &n), MCD_E_ARG);
    CHECK_EQ(mcd_chain(img, 16, blocks, &n), MCD_E_ARG);
    CHECK_EQ(mcd_find(img, "BB", &e), MCD_OK);
    CHECK(e.block == 2 && e.size == 0x6000 && strcmp(e.name, "BB") == 0);
    CHECK_EQ(mcd_find(img, "B", &e), MCD_E_NOTFOUND);
    CHECK_EQ(mcd_find(img, "BBB", &e), MCD_E_NOTFOUND);
}

static void test_create_refusals(void) {
    uint32_t fb = 77;
    memset(img, 0, sizeof img);
    mcd_make_fresh(img);
    create_ok("A", 1, 1);
    memcpy(snap, img, sizeof img);
    CHECK_EQ(mcd_create(img, "A", 1, &fb), MCD_E_EXISTS);
    CHECK_EQ(mcd_create(img, "A", 3, &fb), MCD_E_EXISTS);
    CHECK_EQ(mcd_create(img, "NEW", 0, &fb), MCD_E_ARG);
    CHECK_EQ(mcd_create(img, "NEW", 16, &fb), MCD_E_ARG);
    CHECK_EQ(mcd_create(img, "NEW", 15, &fb), MCD_E_FULL);     /* 14 free */
    CHECK_EQ(mcd_create(img, "", 1, &fb), MCD_E_NAME);
    CHECK_EQ(mcd_create(img, "123456789012345678901", 1, &fb), MCD_E_NAME);   /* 21 characters */
    CHECK_EQ(mcd_create(img, NULL, 1, &fb), MCD_E_ARG);
    CHECK_EQ(mcd_create(img, "NEW", 1, NULL), MCD_E_ARG);
    CHECK_EQ(fb, 77);
    CHECK(memcmp(snap, img, sizeof img) == 0);                 /* none of the refusals touched the image */
    /* 20 characters is the longest name */
    CHECK_EQ(mcd_create(img, "12345678901234567890", 1, &fb), MCD_OK);
    CHECK_EQ(fb, 2);
    {
        McdEntry e;
        CHECK_EQ(mcd_find(img, "12345678901234567890", &e), MCD_OK);
        CHECK(strlen(e.name) == 20);
    }
    /* 14 blocks left: exactly 13 more fit */
    CHECK_EQ(mcd_create(img, "BIG", 13, &fb), MCD_OK);
    CHECK_EQ(fb, 3);
    CHECK_EQ(mcd_free_blocks(img), 0);
    CHECK_EQ(mcd_create(img, "ONE", 1, &fb), MCD_E_FULL);
    CHECK_EQ(mcd_create(img, "A", 1, &fb), MCD_E_EXISTS);      /* the name check comes before the free-block check */
}

static void test_full_card(void) {
    char name[8];
    uint32_t k, fb;
    McdEntry e;
    McdIter it;
    int seen = 0;
    memset(img, 0, sizeof img);
    mcd_make_fresh(img);
    for (k = 1; k <= 15; k++) {
        sprintf(name, "F%02u", k);
        CHECK_EQ(mcd_create(img, name, 1, &fb), MCD_OK);
        CHECK_EQ(fb, k);
    }
    CHECK_EQ(mcd_free_blocks(img), 0);
    CHECK_EQ(mcd_create(img, "X", 1, &fb), MCD_E_FULL);
    for (k = mcd_first(img, "*", &it, &e); k == MCD_OK; k = mcd_next(img, &it, &e)) {
        seen++;
        CHECK_EQ(e.block, (unsigned)seen);
    }
    CHECK_EQ(seen, 15);
}

static void test_fragmented_space(void) {
    uint8_t blocks[MCD_DATA_BLOCKS];
    uint32_t n, fb;
    memset(img, 0, sizeof img);
    mcd_make_fresh(img);
    create_ok("A", 1, 1);
    create_ok("BB", 3, 2);
    create_ok("CC", 2, 5);
    /* delete BB (blocks 2, 3, 4): the states psx-spx gives a deleted file, 0xA1 first, 0xA2 middle, 0xA3 last */
    delete_frame(2, 0xA1);
    delete_frame(3, 0xA2);
    delete_frame(4, 0xA3);
    CHECK_EQ(mcd_free_blocks(img), 12);                         /* 2,3,4 and 7..15 */
    {
        McdEntry e;
        CHECK_EQ(mcd_find(img, "BB", &e), MCD_E_NOTFOUND);       /* a deleted file is not listed */
    }
    /* two blocks take the lowest free ones, 2 and 3; block 4 stays free: a hole */
    create_ok("DD", 2, 2);
    CHECK_EQ(mcd_chain(img, 2, blocks, &n), MCD_OK);
    CHECK(n == 2 && blocks[0] == 2 && blocks[1] == 3);
    CHECK_EQ(fr(2)[0], 0x51);
    CHECK_EQ(fr(3)[0], 0x53);
    /* four blocks: the hole 4, then 7, 8, 9 (ascending, not contiguous) */
    create_ok("EE", 4, 4);
    CHECK_EQ(mcd_chain(img, 4, blocks, &n), MCD_OK);
    CHECK(n == 4 && blocks[0] == 4 && blocks[1] == 7 && blocks[2] == 8 && blocks[3] == 9);
    CHECK_EQ(fr(4)[0], 0x51);
    CHECK_EQ(fr(4)[8], 6);                                      /* next = block 7 - 1 */
    CHECK_EQ(fr(7)[0], 0x52);
    CHECK_EQ(fr(8)[8], 8);
    CHECK_EQ(fr(9)[0], 0x53);
    CHECK_EQ(mcd_free_blocks(img), 6);                          /* 10..15 */
    /* a file across the hole: 4 * 8192 bytes written in chain order and read back; each block holds its own 8192 bytes */
    {
        static uint8_t src[4 * MCD_BLOCK], back[4 * MCD_BLOCK];
        uint32_t i;
        pattern(src, 3, sizeof src);
        CHECK_EQ(mcd_file_write(img, 4, 0, src, sizeof src), MCD_OK);
        CHECK_EQ(mcd_file_read(img, 4, 0, back, sizeof back), MCD_OK);
        CHECK(memcmp(src, back, sizeof src) == 0);
        for (i = 0; i < 4; i++)
            CHECK(memcmp(img + (size_t)blocks[i] * MCD_BLOCK, src + (size_t)i * MCD_BLOCK, MCD_BLOCK) == 0);
        CHECK(all_bytes(img + 5 * MCD_BLOCK, 2 * MCD_BLOCK, 0x00));     /* blocks 5 and 6 (CC) untouched */
    }
    (void)fb;
}

static void test_file_io(void) {
    static uint8_t src[2 * MCD_BLOCK], back[2 * MCD_BLOCK];
    uint32_t fb, i;
    uint32_t crc;
    memset(img, 0, sizeof img);
    mcd_make_fresh(img);
    for (i = MCD_BLOCK; i < MCD_SIZE; i++)
        img[i] = 0xC3;
    create_ok("ONE", 1, 1);
    create_ok("TWO", 2, 2);
    /* the game's save: 0x1F00 bytes into a one-block file: frames 0..61 of the block change, frames 62-63 keep what they had */
    pattern(src, 5, 0x1F00);
    CHECK_EQ(mcd_file_write(img, 1, 0, src, 0x1F00), MCD_OK);
    CHECK(memcmp(img + MCD_BLOCK, src, 0x1F00) == 0);
    CHECK(all_bytes(img + MCD_BLOCK + 0x1F00, 0x100, 0xC3));
    memset(back, 0xA5, sizeof back);
    CHECK_EQ(mcd_file_read(img, 1, 0, back, 0x1F00), MCD_OK);
    CHECK(memcmp(back, src, 0x1F00) == 0);
    CHECK(all_bytes(back + 0x1F00, 0x100, 0xA5));              /* a read touches only what it reads */
    /* the game's list read: 0x180 bytes */
    memset(back, 0xA5, sizeof back);
    CHECK_EQ(mcd_file_read(img, 1, 0, back, 0x180), MCD_OK);
    CHECK(memcmp(back, src, 0x180) == 0);
    /* a whole file, and one byte at its last position */
    CHECK_EQ(mcd_file_read(img, 1, 0, back, MCD_BLOCK), MCD_OK);
    CHECK_EQ(mcd_file_read(img, 1, MCD_BLOCK - 1, back, 1), MCD_OK);
    /* the end of the file: a start at or after it is refused; a start inside that runs past it is refused too (the deviation) */
    memcpy(snap, img, sizeof img);
    memset(back, 0xA5, sizeof back);
    CHECK_EQ(mcd_file_read(img, 1, MCD_BLOCK, back, 1), MCD_E_PASTEND);
    CHECK_EQ(mcd_file_read(img, 1, MCD_BLOCK + 5, back, 1), MCD_E_PASTEND);
    CHECK_EQ(mcd_file_read(img, 1, 0xFFFFFFFFu, back, 1), MCD_E_PASTEND);
    CHECK_EQ(mcd_file_read(img, 1, 0, back, MCD_BLOCK + 1), MCD_E_OVERRUN);
    CHECK_EQ(mcd_file_read(img, 1, MCD_BLOCK - 1, back, 2), MCD_E_OVERRUN);
    CHECK_EQ(mcd_file_read(img, 1, 0, back, 0x4000), MCD_E_OVERRUN);     /* T1: 0x4000 bytes from a one-block file */
    CHECK_EQ(mcd_file_read(img, 1, 0, back, 0xFFFFFFFFu), MCD_E_OVERRUN);
    CHECK(all_bytes(back, sizeof back, 0xA5));
    CHECK_EQ(mcd_file_write(img, 1, MCD_BLOCK, src, 1), MCD_E_PASTEND);
    CHECK_EQ(mcd_file_write(img, 1, 0, src, 0x4000), MCD_E_OVERRUN);     /* T1: it destroyed block 0; here nothing happens */
    CHECK_EQ(mcd_file_write(img, 1, 4, src, MCD_BLOCK), MCD_E_OVERRUN);
    CHECK(memcmp(snap, img, sizeof img) == 0);
    /* zero length: inside the file it is fine, at the end it is "starts at the end" */
    CHECK_EQ(mcd_file_read(img, 1, 0, back, 0), MCD_OK);
    CHECK_EQ(mcd_file_write(img, 1, MCD_BLOCK - 1, src, 0), MCD_OK);
    CHECK_EQ(mcd_file_read(img, 1, MCD_BLOCK, back, 0), MCD_E_PASTEND);
    CHECK_EQ(mcd_file_read(img, 1, 0, NULL, 1), MCD_E_ARG);
    CHECK_EQ(mcd_file_write(img, 1, 0, NULL, 1), MCD_E_ARG);
    /* a two-block file: an access across the block boundary at an unaligned position */
    pattern(src, 9, sizeof src);
    CHECK_EQ(mcd_file_write(img, 2, MCD_BLOCK - 100, src, 300), MCD_OK);
    CHECK(memcmp(img + 2 * MCD_BLOCK + MCD_BLOCK - 100, src, 100) == 0);
    CHECK(memcmp(img + 3 * MCD_BLOCK, src + 100, 200) == 0);
    memset(back, 0, sizeof back);
    CHECK_EQ(mcd_file_read(img, 2, MCD_BLOCK - 100, back, 300), MCD_OK);
    CHECK(memcmp(back, src, 300) == 0);
    CHECK_EQ(mcd_file_write(img, 2, 0, src, 2 * MCD_BLOCK), MCD_OK);
    CHECK_EQ(mcd_file_read(img, 2, 2 * MCD_BLOCK - 1, back, 1), MCD_OK);
    CHECK_EQ(mcd_file_read(img, 2, 2 * MCD_BLOCK, back, 1), MCD_E_PASTEND);
    CHECK_EQ(mcd_file_read(img, 2, 5, back, 2 * MCD_BLOCK - 4), MCD_E_OVERRUN);
    /* the directory is untouched by any of it */
    crc = crc32_of(img, 16 * MCD_FRAME);
    CHECK_EQ(mcd_file_write(img, 2, 7, src, 99), MCD_OK);
    CHECK_EQ(crc32_of(img, 16 * MCD_FRAME), crc);
    /* a file that is not there */
    CHECK_EQ(mcd_file_read(img, 3, 0, back, 1), MCD_E_CHAIN);        /* the last block of TWO */
    CHECK_EQ(mcd_file_read(img, 9, 0, back, 1), MCD_E_CHAIN);        /* a free block */
    CHECK_EQ(mcd_file_read(img, 0, 0, back, 1), MCD_E_ARG);
    CHECK_EQ(mcd_file_write(img, 16, 0, src, 1), MCD_E_ARG);
    (void)fb;
}

static void test_size_field_limits_the_file(void) {
    static uint8_t buf[2 * MCD_BLOCK];
    uint32_t fb;
    memset(img, 0, sizeof img);
    mcd_make_fresh(img);
    create_ok("TWO", 2, 1);
    /* the directory says one block (8192) for a two-block chain: the file ends at the smaller */
    fr(1)[4] = 0x00;
    fr(1)[5] = 0x20;
    fr(1)[127] = mcd_xor(fr(1), 127);
    CHECK_EQ(mcd_file_read(img, 1, 0, buf, MCD_BLOCK), MCD_OK);
    CHECK_EQ(mcd_file_read(img, 1, 0, buf, MCD_BLOCK + 1), MCD_E_OVERRUN);
    CHECK_EQ(mcd_file_read(img, 1, MCD_BLOCK, buf, 1), MCD_E_PASTEND);
    /* and a size that is larger than the chain: the chain ends it */
    fr(1)[4] = 0x00;
    fr(1)[5] = 0x60;
    fr(1)[127] = mcd_xor(fr(1), 127);
    CHECK_EQ(mcd_file_read(img, 1, 0, buf, 2 * MCD_BLOCK), MCD_OK);
    CHECK_EQ(mcd_file_read(img, 1, 2 * MCD_BLOCK - 1, buf, 2), MCD_E_OVERRUN);
    CHECK_EQ(mcd_file_read(img, 1, 2 * MCD_BLOCK, buf, 1), MCD_E_PASTEND);
    /* size zero: nothing can be read */
    fr(1)[4] = fr(1)[5] = 0;
    fr(1)[127] = mcd_xor(fr(1), 127);
    CHECK_EQ(mcd_file_read(img, 1, 0, buf, 1), MCD_E_PASTEND);
    (void)fb;
}

static void test_chain_refusals(void) {
    uint8_t blocks[MCD_DATA_BLOCKS];
    uint32_t n;
    memset(img, 0, sizeof img);
    mcd_make_fresh(img);
    create_ok("THREE", 3, 1);                                   /* blocks 1, 2, 3 */
    CHECK_EQ(mcd_chain(img, 1, blocks, &n), MCD_OK);
    /* a bad sum in the middle frame */
    bad_sum(2);
    CHECK_EQ(mcd_chain(img, 1, blocks, &n), MCD_E_CHAIN);
    bad_sum(2);
    CHECK_EQ(mcd_chain(img, 1, blocks, &n), MCD_OK);
    /* the first frame with a bad sum */
    bad_sum(1);
    CHECK_EQ(mcd_chain(img, 1, blocks, &n), MCD_E_CHAIN);
    bad_sum(1);
    /* a loop: the middle frame points back at block 1 (next = 0) */
    fr(2)[8] = 0;
    fr(2)[127] = mcd_xor(fr(2), 127);
    CHECK_EQ(mcd_chain(img, 1, blocks, &n), MCD_E_CHAIN);
    /* a pointer past the card: next = 15 (block 16) and 0xFFFE */
    fr(2)[8] = 15;
    fr(2)[127] = mcd_xor(fr(2), 127);
    CHECK_EQ(mcd_chain(img, 1, blocks, &n), MCD_E_CHAIN);
    fr(2)[8] = 0xFE;
    fr(2)[9] = 0xFF;
    fr(2)[127] = mcd_xor(fr(2), 127);
    CHECK_EQ(mcd_chain(img, 1, blocks, &n), MCD_E_CHAIN);
    /* restore; then a last block (0x53) that points on, and a middle block (0x52) that ends */
    fr(2)[8] = 2;
    fr(2)[9] = 0;
    fr(2)[127] = mcd_xor(fr(2), 127);
    CHECK_EQ(mcd_chain(img, 1, blocks, &n), MCD_OK);
    fr(3)[8] = 0;
    fr(3)[9] = 0;
    fr(3)[127] = mcd_xor(fr(3), 127);
    CHECK_EQ(mcd_chain(img, 1, blocks, &n), MCD_E_CHAIN);
    fr(3)[8] = fr(3)[9] = 0xFF;
    fr(3)[127] = mcd_xor(fr(3), 127);
    fr(2)[8] = fr(2)[9] = 0xFF;
    fr(2)[127] = mcd_xor(fr(2), 127);
    CHECK_EQ(mcd_chain(img, 1, blocks, &n), MCD_E_CHAIN);       /* 0x51 with no next, then... no: block 2 is 0x52 and ends */
    /* a continuation in the wrong state: block 2 as 0x51 */
    fr(2)[8] = 2;
    fr(2)[9] = 0;
    fr(2)[0] = 0x51;
    fr(2)[127] = mcd_xor(fr(2), 127);
    CHECK_EQ(mcd_chain(img, 1, blocks, &n), MCD_E_CHAIN);
}

static void test_bad_sums_and_free_blocks(void) {
    McdEntry e;
    McdIter it;
    uint32_t fb;
    memset(img, 0, sizeof img);
    mcd_make_fresh(img);
    create_ok("DASH00", 1, 1);
    create_ok("OTHER", 3, 2);
    create_ok("DASH02", 1, 5);
    /* a header with a wrong sum is used as it is */
    img[127] ^= 0x55;
    CHECK(mcd_formatted(img));
    CHECK_EQ(mcd_find(img, "OTHER", &e), MCD_OK);
    img[127] ^= 0x55;
    /* DASH00's frame with a wrong sum: not listed, not found, its block is free for create */
    bad_sum(1);
    CHECK_EQ(mcd_find(img, "DASH00", &e), MCD_E_NOTFOUND);
    CHECK_EQ(mcd_first(img, "*", &it, &e), MCD_OK);
    CHECK(strcmp(e.name, "OTHER") == 0);
    CHECK_EQ(mcd_next(img, &it, &e), MCD_OK);
    CHECK(strcmp(e.name, "DASH02") == 0);
    CHECK_EQ(mcd_next(img, &it, &e), MCD_E_NOMORE);
    CHECK_EQ(mcd_free_blocks(img), 10 + 1);                     /* 6..15 and the bad frame */
    CHECK_EQ(mcd_create(img, "DASH01", 1, &fb), MCD_OK);
    CHECK_EQ(fb, 1);                                            /* measured: the new file went into block 1 */
    CHECK(mcd_dir_frame_ok(img, 1));
    CHECK_EQ(mcd_find(img, "DASH01", &e), MCD_OK);
    /* a continuation frame with a wrong sum is free too (the chain of its file is broken, the file is still listed) */
    bad_sum(3);
    CHECK_EQ(mcd_find(img, "OTHER", &e), MCD_OK);
    CHECK_EQ(mcd_free_blocks(img), 10 + 1);
}

static void match_row(const char *pattern, const char *name, int want) {
    checks++;
    if (mcd_match(pattern, name) != want) {
        failures++;
        fprintf(stderr, "pc-cardtest: FAIL match(\"%s\", \"%s\") = %d, expected %d\n", pattern, name, !want, want);
    }
}

static void test_wildcards(void) {
    match_row("*", "ANYTHING", 1);
    match_row("*", "", 1);
    match_row("ABC", "ABC", 1);
    match_row("ABC", "ABD", 0);
    match_row("ABC", "ABCD", 0);
    match_row("ABCD", "ABC", 0);
    match_row("", "", 1);
    match_row("", "A", 0);
    match_row("A", "", 0);
    match_row("A?C", "ABC", 1);
    match_row("A?C", "ABBC", 0);
    match_row("A?C", "ABD", 0);
    match_row("A?", "AB", 1);
    match_row("A?", "ABC", 0);                                  /* one character, then the name must end */
    match_row("?", "A", 1);
    match_row("?", "AB", 0);
    match_row("??", "AB", 1);
    /* psx-spx: "If '?' matches the ending 00h byte of a name, then any further characters in the search expression are ignored
     * (eg. 'FILE?.DAT' would match to 'FILE2.DAT', but accidently also to 'FILE')." */
    match_row("FILE?.DAT", "FILE2.DAT", 1);
    match_row("FILE?.DAT", "FILE", 1);
    match_row("FILE?.DAT", "FILE2.XXX", 0);
    match_row("FILE?.DAT", "FIL", 0);                           /* the 'E' faces the terminator: only a '?' may */
    match_row("FILE?.DAT", "FILE2", 0);                         /* '.' faces the terminator */
    match_row("A?", "A", 1);                                    /* '?' at the terminator, pattern ends */
    match_row("A?C", "A", 1);                                   /* ... and the C is ignored */
    match_row("A?C", "AC", 0);                                  /* the '?' takes the C, the pattern's C then faces the terminator */
    match_row("?", "", 1);
    match_row("A?", "", 0);
    match_row("??", "A", 1);
    match_row("A??", "A", 1);
    match_row("A?B", "AXB", 1);
    match_row("A?B", "AXC", 0);
    match_row("AB*", "ABXYZ", 1);
    match_row("AB*", "AB", 1);
    match_row("AB*", "A", 0);
    match_row("AB*", "AC", 0);
    match_row("*B", "AB", 1);                                   /* psx-spx: '*' ignores ALL following characters, the B too */
    match_row("A*Z", "AQQ", 1);
    match_row("A*Z", "B", 0);
    match_row("?*", "", 1);                                     /* the '?' took the terminator, the '*' is ignored with the rest */
    match_row("?*", "A", 1);
    match_row("*?", "", 1);
}

static void test_search_and_direntry(void) {
    McdEntry e;
    McdIter it;
    uint32_t fb;
    uint8_t de[0x28];
    int n;
    memset(img, 0, sizeof img);
    mcd_make_fresh(img);
    /* the populated card of T1: DASH00 (1 block), OTHER (3), DASH02 (1), a deleted GONE (1) */
    create_ok("BASLUS-00603-DASH00", 1, 1);
    create_ok("BESLES-00001OTHER", 3, 2);
    create_ok("BASLUS-00603-DASH02", 1, 5);
    create_ok("BESLES-00001GONE", 1, 6);
    delete_frame(6, 0xA1);
    /* the five patterns of the capture and what it returned for each: 3, 2, 1, 2, 1, 0, 0 files */
    struct {
        const char *pattern;
        int count;
    } rows[] = {{"*", 3}, {"BASLUS*", 2}, {"BESLES*", 1}, {"BASLUS-00603-DASH0?", 2}, {"BESLES-00001OTHER", 1},
                {"BESLES-00001GONE", 0}, {"NOSUCH-FILE", 0}};
    size_t r;
    for (r = 0; r < sizeof rows / sizeof rows[0]; r++) {
        McdResult res;
        n = 0;
        for (res = mcd_first(img, rows[r].pattern, &it, &e); res == MCD_OK; res = mcd_next(img, &it, &e))
            n++;
        CHECK_EQ(res, MCD_E_NOMORE);
        CHECK_EQ(n, rows[r].count);
        CHECK_EQ(mcd_next(img, &it, &e), MCD_E_NOMORE);          /* a finished search stays finished */
    }
    /* order: the directory's */
    CHECK_EQ(mcd_first(img, "*", &it, &e), MCD_OK);
    CHECK(strcmp(e.name, "BASLUS-00603-DASH00") == 0 && e.block == 1 && e.size == 8192);
    CHECK_EQ(mcd_next(img, &it, &e), MCD_OK);
    CHECK(strcmp(e.name, "BESLES-00001OTHER") == 0 && e.block == 2 && e.size == 24576);
    CHECK_EQ(mcd_next(img, &it, &e), MCD_OK);
    CHECK(strcmp(e.name, "BASLUS-00603-DASH02") == 0 && e.block == 5);
    /* DIRENTRY of OTHER: name at +0 (zero padded to 20 bytes), 0x50 at +0x14, size at +0x18, first sector 64 * 2 at +0x20 */
    CHECK_EQ(mcd_find(img, "BESLES-00001OTHER", &e), MCD_OK);
    memset(de, 0xA5, sizeof de);
    mcd_direntry(de, &e);
    CHECK(memcmp(de, "BESLES-00001OTHER\0\0\0", 20) == 0);
    CHECK(de[0x14] == 0x50 && de[0x15] == 0 && de[0x16] == 0 && de[0x17] == 0);
    CHECK(de[0x18] == 0x00 && de[0x19] == 0x60 && de[0x1A] == 0 && de[0x1B] == 0);
    CHECK(all_bytes(de + 0x1C, 4, 0xA5));                       /* +0x1C is not written */
    CHECK(de[0x20] == 0x80 && de[0x21] == 0 && de[0x22] == 0 && de[0x23] == 0);   /* 64 * 2 = 128 */
    CHECK(all_bytes(de + 0x24, 4, 0xA5));                       /* +0x24 is not written */
    CHECK_EQ(mcd_find(img, "BASLUS-00603-DASH02", &e), MCD_OK);
    mcd_direntry(de, &e);
    CHECK(de[0x20] == 0x40 && de[0x21] == 0x01);                /* 64 * 5 = 320 = 0x140 */
    /* a pattern longer than the limit is refused, and a finished-or-never-started iterator has nothing */
    {
        char longpat[40];
        memset(longpat, 'A', sizeof longpat);
        longpat[33] = 0;
        CHECK_EQ(mcd_first(img, longpat, &it, &e), MCD_E_NAME);
        longpat[32] = 0;
        CHECK_EQ(mcd_first(img, longpat, &it, &e), MCD_E_NOMORE);
    }
    {
        McdIter blank;
        memset(&blank, 0, sizeof blank);
        CHECK_EQ(mcd_next(img, &blank, &e), MCD_E_NOMORE);
    }
    /* a name of 20 characters fills the DIRENTRY name field without a terminator */
    CHECK_EQ(mcd_create(img, "12345678901234567890", 1, &fb), MCD_OK);
    CHECK_EQ(mcd_find(img, "12345678901234567890", &e), MCD_OK);
    memset(de, 0xA5, sizeof de);
    mcd_direntry(de, &e);
    CHECK(memcmp(de, "12345678901234567890", 20) == 0);
}

/* '?' facing a name's terminator ends the match (psx-spx's documented bug), through the search: 'FILE?.DAT' lists FILE, FILE2.DAT and not
 * FILE2.XXX or FIL; directory order is block order */
static void test_wildcard_terminator_search(void) {
    McdEntry e;
    McdIter it;
    McdResult res;
    static const char *const want[] = {"FILE", "FILE2.DAT"};
    uint32_t n = 0;
    memset(img, 0, sizeof img);
    mcd_make_fresh(img);
    create_ok("FILE", 1, 1);
    create_ok("FILE2.DAT", 1, 2);
    create_ok("FILE2.XXX", 1, 3);
    create_ok("FIL", 1, 4);
    for (res = mcd_first(img, "FILE?.DAT", &it, &e); res == MCD_OK; res = mcd_next(img, &it, &e)) {
        CHECK(n < 2 && strcmp(e.name, want[n < 2 ? n : 0]) == 0);
        n++;
    }
    CHECK_EQ(res, MCD_E_NOMORE);
    CHECK_EQ(n, 2);
    /* 'FIL?' reaches FIL (the '?' faces the terminator) and FILE (the '?' takes the E); 'FILE?' reaches FILE (terminator) and FILE2.DAT no */
    n = 0;
    for (res = mcd_first(img, "FIL?", &it, &e); res == MCD_OK; res = mcd_next(img, &it, &e))
        n++;
    CHECK_EQ(n, 2);
    n = 0;
    for (res = mcd_first(img, "FILE?", &it, &e); res == MCD_OK; res = mcd_next(img, &it, &e))
        n++;
    CHECK_EQ(n, 1);
}

/* The checksum covers bytes 0..126 (psx-spx: "all above bytes XORed"): byte 126 counts. A valid directory frame whose byte 126 is 0x5A:
 * 0x51 ^ 0x20 (size 0x2000: 00 20 00 00) ^ 0xFF ^ 0xFF (next) ^ "EDGE" (0x45 ^ 0x44 ^ 0x47 ^ 0x45 = 0x03) = 0x72, ^ 0x5A = 0x28. With byte
 * 126 = 0x5B the same stored sum 0x28 is wrong (the right one is 0x29). A sum over bytes 0..125 would give 0x72 for the first frame. */
static void test_checksum_boundary(void) {
    McdEntry e;
    uint8_t blocks[MCD_DATA_BLOCKS];
    uint32_t n;
    memset(img, 0, sizeof img);
    mcd_format(img);
    memset(fr(1), 0, MCD_FRAME);
    fr(1)[0] = 0x51;
    fr(1)[5] = 0x20;
    fr(1)[8] = 0xFF;
    fr(1)[9] = 0xFF;
    memcpy(fr(1) + 10, "EDGE", 4);
    fr(1)[126] = 0x5A;
    fr(1)[127] = 0x28;
    CHECK_EQ(mcd_xor(fr(1), 126), 0x72);                        /* bytes 0..125 */
    CHECK_EQ(mcd_xor(fr(1), 127), 0x28);                        /* bytes 0..126 */
    CHECK(mcd_dir_frame_ok(img, 1));
    CHECK_EQ(mcd_find(img, "EDGE", &e), MCD_OK);
    CHECK(e.block == 1 && e.size == 0x2000);
    CHECK_EQ(mcd_chain(img, 1, blocks, &n), MCD_OK);
    CHECK_EQ(mcd_free_blocks(img), 14);
    fr(1)[126] = 0x5B;                                          /* the stored sum 0x28 is now wrong: the right one is 0x29 */
    CHECK_EQ(mcd_xor(fr(1), 127), 0x29);
    CHECK(!mcd_dir_frame_ok(img, 1));
    CHECK_EQ(mcd_find(img, "EDGE", &e), MCD_E_NOTFOUND);
    CHECK_EQ(mcd_chain(img, 1, blocks, &n), MCD_E_CHAIN);
    CHECK_EQ(mcd_free_blocks(img), 15);                         /* a bad sum is free */
    fr(1)[127] = 0x29;                                          /* the right sum makes it valid again */
    CHECK(mcd_dir_frame_ok(img, 1));
    CHECK_EQ(mcd_find(img, "EDGE", &e), MCD_OK);
}

/* Images as loaded (a host file the game never formatted, or damaged): the operations see them before anything initialises them.
 * "zero": all 0x00; "formula": byte i = (7 i + (i >> 8) + 1) & 255; "mc-formula": "MC" then byte i = (13 i + (i >> 9)) & 255 (the same
 * images as tests/test_mcd_ref.py). Directory frames of these images, worked out from the formulas: zero: all 15 have the right sum and
 * state 0 (neither free nor a file: no free block); formula: frame 0 starts 01 08, not "MC"; 8 frames with a wrong sum (free), the
 * other seven state 0x..81/03/83/05/85/07/87, not 0x51 and not free; mc-formula: frames 1, 2, 3, 8, 9, 10, 11 have the right sum and a state
 * that is not 0x51 or free, frames 4-7 and 12-15 a wrong sum (free): 8 free blocks, the lowest is 4. */
static void load_image(int kind) {
    uint32_t i;
    for (i = 0; i < MCD_SIZE; i++) {
        if (kind == 0)
            img[i] = 0;
        else if (kind == 1)
            img[i] = (uint8_t)(i * 7 + (i >> 8) + 1);
        else
            img[i] = i < 2 ? (uint8_t)("MC"[i]) : (uint8_t)(i * 13 + (i >> 9));
    }
}

static void test_loaded_images(void) {
    McdEntry e;
    McdIter it;
    uint32_t fb = 99, k;
    uint8_t blocks[MCD_DATA_BLOCKS];
    uint32_t n;
    /* zero */
    load_image(0);
    CHECK(!mcd_formatted(img));
    CHECK_EQ(mcd_find(img, "A", &e), MCD_E_UNFORMATTED);
    CHECK_EQ(mcd_first(img, "*", &it, &e), MCD_E_UNFORMATTED);
    CHECK_EQ(mcd_create(img, "LOADED", 1, &fb), MCD_E_UNFORMATTED);
    CHECK_EQ(mcd_free_blocks(img), 0);
    /* formula: not "MC", so unformatted too, but 8 of its directory frames have a wrong sum */
    load_image(1);
    CHECK(!mcd_formatted(img));
    CHECK_EQ(mcd_find(img, "A", &e), MCD_E_UNFORMATTED);
    CHECK_EQ(mcd_create(img, "LOADED", 1, &fb), MCD_E_UNFORMATTED);
    CHECK_EQ(mcd_free_blocks(img), 8);
    /* mc-formula: formatted ("MC"; the header sum is not checked), nothing listed, 8 free blocks, create takes the lowest, block 4 */
    load_image(2);
    CHECK(mcd_formatted(img));
    CHECK_EQ(mcd_find(img, "A", &e), MCD_E_NOTFOUND);
    CHECK_EQ(mcd_first(img, "*", &it, &e), MCD_E_NOMORE);
    CHECK_EQ(mcd_free_blocks(img), 8);
    CHECK_EQ(mcd_chain(img, 1, blocks, &n), MCD_E_CHAIN);       /* a right sum, state 0xA79A8D80 */
    memcpy(snap, img, sizeof img);
    CHECK_EQ(mcd_create(img, "LOADED", 1, &fb), MCD_OK);
    CHECK_EQ(fb, 4);
    CHECK(mcd_dir_frame_ok(img, 4));
    CHECK_EQ(mcd_find(img, "LOADED", &e), MCD_OK);
    CHECK_EQ(mcd_free_blocks(img), 7);
    CHECK(memcmp(img, snap, 4 * MCD_FRAME) == 0 && memcmp(img + 5 * MCD_FRAME, snap + 5 * MCD_FRAME, MCD_SIZE - 5 * MCD_FRAME) == 0);
    /* format of each loaded image: frames 0-35 are the hand-built ones, every byte after frame 35 is the loaded image's (a hash of the
     * whole image is what the reference comparison checks too) */
    for (k = 0; k < 3; k++) {
        static const uint8_t header[2] = {'M', 'C'};
        uint32_t f;
        load_image((int)k);
        memcpy(snap, img, sizeof img);
        mcd_format(img);
        expect_frame(0, header, 2, 0x0E, "loaded: header");
        for (f = 1; f <= 15; f++)
            CHECK(mcd_dir_frame_ok(img, f) && fr(f)[0] == 0xA0 && fr(f)[8] == 0xFF && fr(f)[9] == 0xFF);
        for (f = 16; f <= 35; f++)
            CHECK(fr(f)[0] == 0xFF && fr(f)[3] == 0xFF && fr(f)[8] == 0xFF && fr(f)[9] == 0xFF && fr(f)[127] == 0);
        CHECK(memcmp(img + 36 * MCD_FRAME, snap + 36 * MCD_FRAME, MCD_SIZE - 36 * MCD_FRAME) == 0);
        CHECK(mcd_formatted(img));
        CHECK_EQ(mcd_free_blocks(img), 15);
    }
}

static void test_sectors(void) {
    uint8_t buf[MCD_FRAME], back[MCD_FRAME];
    uint32_t s;
    memset(img, 0, sizeof img);
    mcd_make_fresh(img);
    pattern(buf, 11, MCD_FRAME);
    memcpy(snap, img, sizeof img);
    CHECK_EQ(mcd_sector_write(img, 0, buf), MCD_OK);            /* no checksum is recomputed: the header is whatever was written */
    CHECK(memcmp(img, buf, MCD_FRAME) == 0);
    CHECK(memcmp(img + MCD_FRAME, snap + MCD_FRAME, MCD_SIZE - MCD_FRAME) == 0);
    CHECK(!mcd_formatted(img));
    CHECK_EQ(mcd_sector_write(img, 1023, buf), MCD_OK);
    CHECK(memcmp(img + 1023 * MCD_FRAME, buf, MCD_FRAME) == 0);
    CHECK_EQ(mcd_sector_write(img, 1024, buf), MCD_E_ARG);
    CHECK_EQ(mcd_sector_write(img, 0xFFFFFFFFu, buf), MCD_E_ARG);
    CHECK_EQ(mcd_sector_read(img, 1024, back), MCD_E_ARG);
    CHECK_EQ(mcd_sector_read(img, 1023, back), MCD_OK);
    CHECK(memcmp(back, buf, MCD_FRAME) == 0);
    for (s = 0; s < 1024; s++) {
        CHECK_EQ(mcd_sector_read(img, s, back), MCD_OK);
        if (s != 0 && s != 1023)
            CHECK(memcmp(back, snap + (size_t)s * MCD_FRAME, MCD_FRAME) == 0);
    }
    /* the sector of a file's frame is 64 * block + frame: a sector write into block 3 frame 2 lands at byte 3 * 8192 + 2 * 128 */
    pattern(buf, 4, MCD_FRAME);
    CHECK_EQ(mcd_sector_write(img, 64 * 3 + 2, buf), MCD_OK);
    CHECK(memcmp(img + 3 * MCD_BLOCK + 2 * MCD_FRAME, buf, MCD_FRAME) == 0);
    CHECK_EQ(mcd_sector_read(NULL, 0, back), MCD_E_ARG);
    CHECK_EQ(mcd_sector_read(img, 0, NULL), MCD_E_ARG);
}

/* ---- the replay player ------------------------------------------------------------------------------------------------------------ */

static const char *const CODE_NAMES[] = {"OK",      "NOMORE", "UNFORMATTED", "NOTFOUND", "EXISTS", "FULL",
                                         "NAME",    "ARG",    "PASTEND",     "OVERRUN",  "CHAIN"};

static McdIter search;

#define MAX_LINE 500

/* the operation file's rules (mcd_ref.py's docstring), checked for the whole file before the first operation runs: the player's
 * messages are the reference's, so the tests can hold both to the same text */
static int parse_number(const char *s, uint32_t *out) {
    unsigned long long v = 0;
    const char *p = s;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        p = s + 2;
        if (!*p)
            return 0;
        for (; *p; p++) {
            int d = *p >= '0' && *p <= '9' ? *p - '0' : *p >= 'a' && *p <= 'f' ? *p - 'a' + 10 : *p >= 'A' && *p <= 'F' ? *p - 'A' + 10 : -1;
            if (d < 0)
                return 0;
            v = v * 16 + (unsigned)d;
            if (v > 0xFFFFFFFFull)
                return -1;
        }
    } else if (s[0] == '0' && !s[1]) {
        v = 0;
    } else {
        if (*p < '1' || *p > '9')
            return 0;
        for (; *p; p++) {
            if (*p < '0' || *p > '9')
                return 0;
            v = v * 10 + (unsigned)(*p - '0');
            if (v > 0xFFFFFFFFull)
                return -1;
        }
    }
    *out = (uint32_t)v;
    return 1;
}

static uint32_t num(const char *s) {
    uint32_t v = 0;
    parse_number(s, &v);                /* the first pass accepted it */
    return v;
}

static int hex_digit(int c) {
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

static const struct {
    const char *op;
    const char *kinds;                  /* n number, s word, h hex bytes */
} SIGNATURE[] = {{"format", ""},  {"fresh", ""},  {"find", "s"},  {"first", "s"},   {"next", ""},      {"create", "sn"}, {"chain", "n"},
                 {"free", ""},    {"match", "ss"}, {"read", "nnn"}, {"write", "nnnn"}, {"rsec", "n"},    {"wsec", "nn"},   {"poke", "nh"},
                 {"dirw", "nnnnsn"}};

/* validates one operation (tok[0] = the operation, tok[1..nt-1] its arguments); 0 = fine, else a message in `why` */
static int check_operation(char **tok, int nt, char *why, size_t why_size) {
    size_t i, nkinds = 0;
    int found = -1, a;
    uint32_t n[6];
    for (i = 0; i < sizeof SIGNATURE / sizeof SIGNATURE[0]; i++)
        if (!strcmp(tok[0], SIGNATURE[i].op))
            found = (int)i;
    if (found < 0) {
        snprintf(why, why_size, "unknown operation '%.40s'", tok[0]);
        return -1;
    }
    nkinds = strlen(SIGNATURE[found].kinds);
    if ((size_t)(nt - 1) != nkinds) {
        snprintf(why, why_size, "%s takes %u argument%s, got %d", tok[0], (unsigned)nkinds, nkinds == 1 ? "" : "s", nt - 1);
        return -1;
    }
    memset(n, 0, sizeof n);
    for (a = 0; a < (int)nkinds; a++) {
        const char *t = tok[a + 1];
        char kind = SIGNATURE[found].kinds[a];
        if (kind == 'n') {
            int r = parse_number(t, &n[a]);
            if (r == 0) {
                snprintf(why, why_size, "bad number '%.40s'", t);
                return -1;
            }
            if (r < 0) {
                snprintf(why, why_size, "number '%.40s' is past 0xFFFFFFFF", t);
                return -1;
            }
        } else if (kind == 'h') {
            size_t len = strlen(t), k;
            int ok = len >= 2 && len % 2 == 0;
            for (k = 0; ok && k < len; k++)
                ok = hex_digit((unsigned char)t[k]) >= 0;
            if (!ok) {
                snprintf(why, why_size, "bad hex bytes '%.40s'", t);
                return -1;
            }
        }
    }
    if ((!strcmp(tok[0], "read") || !strcmp(tok[0], "write")) && n[2] > MCD_SIZE) {
        snprintf(why, why_size, "%s length %u is more than %u", tok[0], n[2], (unsigned)MCD_SIZE);
        return -1;
    }
    if (!strcmp(tok[0], "poke") && (uint64_t)n[0] + strlen(tok[2]) / 2 > MCD_SIZE) {
        snprintf(why, why_size, "poke past the image");
        return -1;
    }
    if (!strcmp(tok[0], "dirw")) {
        if (n[0] < 1 || n[0] > MCD_DATA_BLOCKS) {
            snprintf(why, why_size, "dirw frame %u is not 1..%u", n[0], (unsigned)MCD_DATA_BLOCKS);
            return -1;
        }
        if (n[3] > 0xFFFF) {
            snprintf(why, why_size, "dirw next %u is past 0xFFFF", n[3]);
            return -1;
        }
        if (strlen(tok[5]) > 20) {
            snprintf(why, why_size, "dirw name is longer than 20 characters");
            return -1;
        }
        if (n[5] > 255) {
            snprintf(why, why_size, "dirw sum %u is past 255", n[5]);
            return -1;
        }
    }
    return 0;
}

/* reads the next line of `f` into `line` (NUL terminated, no line ending): 1 a line, 0 end of file, -1 too long or a bad character
 * (`why` says which) */
static int read_line(FILE *f, char *line, size_t line_size, char *why, size_t why_size) {
    size_t len = 0;
    int c, got = 0;
    for (;;) {
        c = fgetc(f);
        if (c == EOF)
            break;
        got = 1;
        if (c == '\n')
            break;
        if (len >= line_size - 1) {
            snprintf(why, why_size, "line too long");
            return -1;
        }
        line[len++] = (char)c;
    }
    if (!got)
        return 0;
    if (len && line[len - 1] == '\r')
        len--;
    line[len] = 0;
    if (len > MAX_LINE) {
        snprintf(why, why_size, "line too long");
        return -1;
    }
    for (c = 0; (size_t)c < len; c++) {
        unsigned char ch = (unsigned char)line[c];
        if (ch != '\t' && (ch < 0x20 || ch > 0x7E)) {
            snprintf(why, why_size, "bad character 0x%02x", ch);
            return -1;
        }
    }
    return 1;
}

/* splits `line` (comment removed) into tokens: the count, or -1 with more than `max` */
static int tokenize(char *line, char **tok, int max) {
    char *hash = strchr(line, '#'), *p = line;
    int nt = 0;
    if (hash)
        *hash = 0;
    while (nt < max && (tok[nt] = strtok(nt ? NULL : p, " \t\r\n")) != NULL)
        nt++;
    return nt;
}

/* the first pass: every line of the file is checked before anything runs */
static int validate_file(FILE *ops) {
    char line[MAX_LINE + 8], why[160], *tok[MAX_LINE];
    unsigned long lineno = 0;
    int r, nt;
    while ((r = read_line(ops, line, sizeof line, why, sizeof why)) != 0) {
        lineno++;
        if (r < 0) {
            fprintf(stderr, "pc-cardtest: setup error: line %lu: %s\n", lineno, why);
            return -1;
        }
        nt = tokenize(line, tok, MAX_LINE);
        if (nt == 0)
            continue;
        if (check_operation(tok, nt, why, sizeof why) != 0) {
            fprintf(stderr, "pc-cardtest: setup error: line %lu: %s\n", lineno, why);
            return -1;
        }
    }
    return 0;
}

static void print_entry(FILE *out, const McdEntry *e) {
    uint8_t de[0x28];
    int i;
    memset(de, 0xA5, sizeof de);
    mcd_direntry(de, e);
    fprintf(out, " name=%s size=%u block=%u de=", e->name, e->size, e->block);
    for (i = 0; i < 0x28; i++)
        fprintf(out, "%02x", de[i]);
}

static int replay(const char *image_path, const char *ops_path, const char *out_path) {
    FILE *f, *ops, *out;
    char line[MAX_LINE + 8], why[160];
    unsigned long idx = 0;
    uint8_t *data;
    static uint8_t buf[MCD_SIZE + 16];
    f = fopen(image_path, "rb");
    if (!f) {
        fprintf(stderr, "pc-cardtest: setup error: cannot open %s\n", image_path);
        return 2;
    }
    if (fread(img, 1, MCD_SIZE, f) != MCD_SIZE || fgetc(f) != EOF) {
        fprintf(stderr, "pc-cardtest: setup error: %s is not %u bytes\n", image_path, MCD_SIZE);
        fclose(f);
        return 2;
    }
    fclose(f);
    ops = fopen(ops_path, "rb");
    if (!ops) {
        fprintf(stderr, "pc-cardtest: setup error: cannot open %s\n", ops_path);
        return 2;
    }
    if (validate_file(ops) != 0) {      /* nothing runs and no output file is made for a malformed operation file */
        fclose(ops);
        return 2;
    }
    rewind(ops);
    out = fopen(out_path, "w");
    if (!out) {
        fprintf(stderr, "pc-cardtest: setup error: cannot open %s\n", out_path);
        fclose(ops);
        return 2;
    }
    data = buf;
    memset(&search, 0, sizeof search);
    while (read_line(ops, line, sizeof line, why, sizeof why) > 0) {
        char *tok[MAX_LINE];
        const char *op;
        McdResult res = MCD_OK;
        McdEntry e;
        int have_entry = 0;
        char extra[256];
        extra[0] = 0;
        if (tokenize(line, tok, MAX_LINE) == 0)
            continue;
        op = tok[0];
        if (!strcmp(op, "format")) {
            mcd_format(img);
        } else if (!strcmp(op, "fresh")) {
            mcd_make_fresh(img);
        } else if (!strcmp(op, "find")) {
            res = mcd_find(img, tok[1], &e);
            have_entry = res == MCD_OK;
        } else if (!strcmp(op, "first")) {
            res = mcd_first(img, tok[1], &search, &e);
            have_entry = res == MCD_OK;
        } else if (!strcmp(op, "next")) {
            res = mcd_next(img, &search, &e);
            have_entry = res == MCD_OK;
        } else if (!strcmp(op, "create")) {
            uint32_t fb = 0;
            res = mcd_create(img, tok[1], num(tok[2]), &fb);
            if (res == MCD_OK)
                sprintf(extra, " block=%u", fb);
        } else if (!strcmp(op, "chain")) {
            uint8_t blocks[MCD_DATA_BLOCKS];
            uint32_t n, i;
            res = mcd_chain(img, num(tok[1]), blocks, &n);
            if (res == MCD_OK) {
                char *q = extra + sprintf(extra, " blocks=");
                for (i = 0; i < n; i++)
                    q += sprintf(q, i ? ",%u" : "%u", blocks[i]);
            }
        } else if (!strcmp(op, "free")) {
            sprintf(extra, " free=%u", mcd_free_blocks(img));
        } else if (!strcmp(op, "match")) {
            sprintf(extra, " match=%d", mcd_match(tok[1], tok[2]));
        } else if (!strcmp(op, "read")) {
            uint32_t len = num(tok[3]);          /* the first pass checked it: at most MCD_SIZE */
            memset(data, 0xA5, len);
            res = mcd_file_read(img, num(tok[1]), num(tok[2]), data, len);
            if (res == MCD_OK)
                sprintf(extra, " crc=%08x", crc32_of(data, len));
        } else if (!strcmp(op, "write")) {
            uint32_t len = num(tok[3]);
            pattern(data, num(tok[4]), len);
            res = mcd_file_write(img, num(tok[1]), num(tok[2]), data, len);
        } else if (!strcmp(op, "rsec")) {
            uint8_t s[MCD_FRAME];
            memset(s, 0xA5, sizeof s);
            res = mcd_sector_read(img, num(tok[1]), s);
            if (res == MCD_OK)
                sprintf(extra, " crc=%08x", crc32_of(s, MCD_FRAME));
        } else if (!strcmp(op, "wsec")) {
            uint8_t s[MCD_FRAME];
            pattern(s, num(tok[2]), MCD_FRAME);
            res = mcd_sector_write(img, num(tok[1]), s);
        } else if (!strcmp(op, "poke")) {
            uint32_t off = num(tok[1]), i;
            const char *h = tok[2];
            for (i = 0; h[2 * i] && h[2 * i + 1]; i++) {
                char two[3] = {h[2 * i], h[2 * i + 1], 0};
                img[off + i] = (uint8_t)strtoul(two, NULL, 16);
            }
        } else if (!strcmp(op, "dirw")) {
            uint32_t k = num(tok[1]);
            uint8_t *fp = fr(k);
            memset(fp, 0, MCD_FRAME);
            fp[0] = (uint8_t)num(tok[2]);
            fp[1] = (uint8_t)(num(tok[2]) >> 8);
            fp[2] = (uint8_t)(num(tok[2]) >> 16);
            fp[3] = (uint8_t)(num(tok[2]) >> 24);
            fp[4] = (uint8_t)num(tok[3]);
            fp[5] = (uint8_t)(num(tok[3]) >> 8);
            fp[6] = (uint8_t)(num(tok[3]) >> 16);
            fp[7] = (uint8_t)(num(tok[3]) >> 24);
            fp[8] = (uint8_t)num(tok[4]);
            fp[9] = (uint8_t)(num(tok[4]) >> 8);
            if (strcmp(tok[5], "-") != 0)
                memcpy(fp + 10, tok[5], strlen(tok[5]));
            fp[127] = (uint8_t)num(tok[6]);
        }
        fprintf(out, "%lu %s %s%s", idx, op, CODE_NAMES[res], extra);
        if (have_entry)
            print_entry(out, &e);
        fprintf(out, " img=%08x\n", crc32_of(img, MCD_SIZE));
        idx++;
    }
    fclose(ops);
    if (fclose(out) != 0) {
        fprintf(stderr, "pc-cardtest: setup error: cannot write %s\n", out_path);
        return 2;
    }
    printf("pc-cardtest: replayed %lu operations\n", idx);
    return 0;
}

int main(int argc, char **argv) {
    int part1, part2;

    if (argc == 5 && strcmp(argv[1], "--replay") == 0)
        return replay(argv[2], argv[3], argv[4]);
    if (argc >= 3 && strcmp(argv[1], "--card-image") == 0)
        return card_image(argc - 2, argv + 2);
    if ((argc == 4 || argc == 6) && strcmp(argv[1], "--libcard-replay") == 0 && (argc == 4 || strcmp(argv[4], "--mutant") == 0))
        return card_replay(argv[2], argv[3], argc == 6 ? argv[5] : NULL);
    if (argc != 1) {
        fprintf(stderr, "usage: pc_cardtest [--replay IMAGE OPS OUT | --libcard-replay IN OUT [--mutant NAME] | --card-image read|write ...]\n");
        return 2;
    }
    test_checksum_and_size();
    test_format();
    test_fresh();
    test_unformatted();
    test_create_chains();
    test_create_refusals();
    test_full_card();
    test_fragmented_space();
    test_file_io();
    test_size_field_limits_the_file();
    test_chain_refusals();
    test_bad_sums_and_free_blocks();
    test_wildcards();
    test_search_and_direntry();
    test_wildcard_terminator_search();
    test_checksum_boundary();
    test_loaded_images();
    test_sectors();
    part1 = checks;
    card_model_tests(&checks, &failures);
    part2 = checks;
    card_host_tests(&checks, &failures);
    if (failures) {
        printf("pc-cardtest: FAIL (%d of %d checks)\n", failures, checks);
        return 1;
    }
    printf("pc-cardtest: PASS (%d checks: %d image core, %d operation model and HLE, %d host side)\n", checks, part1, part2 - part1,
           checks - part2);
    return 0;
}
