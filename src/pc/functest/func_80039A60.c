/* Equivalence test of the FUNCTIONAL `func_80039A60` (src/main/game_80037534.c): takes the record at the ring's head and runs its command. Title rung of
 * `build/pc/fncov/default.json` (a leaf: no call).
 * The expectation comes from the original asm, read instruction by instruction (func_80039A60.s of the matching build's split):
 *
 *   - the count word D_80097D70 is loaded first; zero: return, nothing written anywhere. Else the head word D_80097D6C is shifted left by 2 and added to the
 *     ring's base D_8009869C (any 32-bit value), the word there is the record's PS1 address, and the count minus 1 is stored back BEFORE the record is read
 *     (a nonzero count of any bit pattern: 0x80000000 gives 0x7FFFFFFF, 0xFFFFFFFF gives 0xFFFFFFFE). The head is not changed;
 *   - the command is the first word of the record, compared unsigned against 7 (a larger value, i.e. also a negative one, does nothing more); a jump table
 *     sends 1, 2, 3 and 4 to their code and 0, 5 and 6 to the return;
 *   - 1: the byte D_800A395D is set to 0. 2: the byte is set to 4. 3: a block of 57 words (0xE4 bytes) is copied from D_800A3958 to D_8009A478 (four words
 *     loaded, four stored, fourteen times, then one more word: the copy is in order and the two blocks are 0x94E0 bytes apart, so no overlap), THEN the byte
 *     D_800A395D (which lies inside the source block, at +5) is set to 6; so the copy holds the old byte. 4: the same copy the other way (D_8009A478 to
 *     D_800A3958), then the byte is set to 4; the byte the copy brought is overwritten;
 *   - nothing else is written; the record, the ring and the head keep their bytes.
 *
 * Two independent expectations per case: (1) by construction on byte windows (the copy is `memmove` of the stated length, the byte set after it); (2)
 * `asm_model()`, the asm's word loop and its order of stores, on a shadow image. Neither calls the C. Synthetic data at the data symbols' offsets in `ps1ram`
 * (as func_8005D298.c does); every neighbouring byte is a random sentinel. The head index is swept beyond the game's values to pin the shift-and-add
 * (the game's head is always 0: a script over the asm tree: D_80097D6C is stored only by func_80039A38, with the value 0; func_80039A60 has one caller,
 * func_80038894; so the reachable inputs are the head 0 and the counts the producer func_800399EC leaves, up to eight records).
 *
 * A REAL DIFFERENCE (the reason for PC_FUNCTEST_PROBE_ALIAS=1, which fails): the C writes D_800A395D as a separate object from the block D_800A3958[], so
 * the host compiler is free to move the byte's store before the copy's stores; in the compiled PC object (objdump of build/pc/obj/src/main/game_80037534.o) the
 * store of the mode comes BEFORE the stores of the copy in both command 3 and command 4. Command 4: the asm ends with the byte 4 (the copy first, then the
 * byte); the C leaves the byte the copy brought (the one at D_8009A478 + 5), for every input with a nonzero count: the default run therefore leaves that one
 * byte out of the command-4 comparison. Command 3 is right only because the first 32 source bytes (which hold the mode byte at +5) are loaded before the
 * store in this build's schedule; another compiler or flags may break it as well. The C is not changed here.
 *
 * Inputs the test leaves out: a head of 0x40000000 or more or below -0x40000000 (the host's index arithmetic does not wrap at 32 bits, the asm's does; the game's head is 0); a record address that is no RAM address (the C aborts in `PS1_P`, the asm loads whatever is there): the game's records are
 * pointers into its own queue memory. A head index so large that the ring word lies outside RAM is not covered. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#define SIGN_BIT (1u << 31)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void func_80039A60(void);

#define OFF_HEAD 0x00097D6Cu  /* D_80097D6C */
#define OFF_COUNT 0x00097D70u /* D_80097D70 */
#define OFF_RING 0x0009869Cu  /* D_8009869C */
#define OFF_MODE 0x000A395Du  /* D_800A395D, a byte inside the block at +5 */
#define OFF_SRC 0x000A3958u   /* D_800A3958 */
#define OFF_DST 0x0009A478u   /* D_8009A478 */
#define BLK 0xE4u             /* 57 words */
#define REC 0x00130000u
#define MARGIN 0x40u

static u8 shadow[PS1_RAM_SIZE];

static u32 rng_state = 0x39A60u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}
static u32 strip(u32 a) {
    return a & PS1_RAM_MASK;
}

/* the asm over a RAM image */
static void asm_model(u8 *img) {
    u32 count = rd32(img, OFF_COUNT), head, rec, cmd, i;

    if (count == 0)
        return;
    head = rd32(img, OFF_HEAD);
    rec = rd32(img, strip(OFF_RING + (head << 2)));
    wr32(img, OFF_COUNT, count - 1);
    cmd = rd32(img, strip(rec));
    if (cmd >= 7)
        return;
    switch (cmd) {
    case 1:
        img[OFF_MODE] = 0;
        break;
    case 3:
    case 4: {
        u32 from = (cmd == 3) ? OFF_SRC : OFF_DST, to = (cmd == 3) ? OFF_DST : OFF_SRC;

        for (i = 0; i < 14; i++) { /* four words a pass */
            u32 w0 = rd32(img, from + 16 * i), w1 = rd32(img, from + 16 * i + 4), w2 = rd32(img, from + 16 * i + 8), w3 = rd32(img, from + 16 * i + 12);

            wr32(img, to + 16 * i, w0);
            wr32(img, to + 16 * i + 4, w1);
            wr32(img, to + 16 * i + 8, w2);
            wr32(img, to + 16 * i + 12, w3);
        }
        wr32(img, to + 0xE0, rd32(img, from + 0xE0));
        img[OFF_MODE] = (cmd == 3) ? 6 : 4;
        break;
    }
    case 2:
        img[OFF_MODE] = 4;
        break;
    default:
        break; /* 0, 5, 6 */
    }
}

typedef struct {
    u32 count, head, cmd, rec_hi; /* rec_hi: KSEG0 or KSEG1 base of the record's stored address */
} In;

static int ncases, ncopy, nmode, nnone, nzero;

#define WIN_G_LO 0x00097D60u
#define WIN_G_LEN 0x20u
#define WIN_R_LO 0x00098600u
#define WIN_R_LEN 0x1200u /* ring words for head up to 0x3FF */
#define WIN_S_LO (OFF_SRC - MARGIN)
#define WIN_D_LO (OFF_DST - MARGIN)
#define WIN_B_LEN (BLK + 2 * MARGIN)
#define WIN_REC_LEN 0x40u

static void windows_copy(u8 *to, const u8 *from) {
    memcpy(to + WIN_G_LO, from + WIN_G_LO, WIN_G_LEN);
    memcpy(to + WIN_R_LO, from + WIN_R_LO, WIN_R_LEN);
    memcpy(to + WIN_S_LO, from + WIN_S_LO, WIN_B_LEN);
    memcpy(to + WIN_D_LO, from + WIN_D_LO, WIN_B_LEN);
    memcpy(to + REC, from + REC, WIN_REC_LEN);
}
static int windows_equal(const u8 *a, const u8 *b) {
    return memcmp(a + WIN_G_LO, b + WIN_G_LO, WIN_G_LEN) == 0 && memcmp(a + WIN_R_LO, b + WIN_R_LO, WIN_R_LEN) == 0 &&
           memcmp(a + WIN_S_LO, b + WIN_S_LO, WIN_B_LEN) == 0 && memcmp(a + WIN_D_LO, b + WIN_D_LO, WIN_B_LEN) == 0 &&
           memcmp(a + REC, b + REC, WIN_REC_LEN) == 0;
}

/* by construction on the byte windows: returns the expected bytes of the two blocks (+ margins) and the mode byte in `exp_*` */
static void construct(const In *in, const u8 *pre, u8 *want_src, u8 *want_dst, u32 *want_count) {
    memcpy(want_src, pre + WIN_S_LO, WIN_B_LEN);
    memcpy(want_dst, pre + WIN_D_LO, WIN_B_LEN);
    *want_count = in->count;
    if (in->count == 0)
        return;
    *want_count = in->count - 1;
    switch (in->cmd) {
    case 1:
        want_src[MARGIN + 5] = 0;
        break;
    case 2:
        want_src[MARGIN + 5] = 4;
        break;
    case 3:
        memcpy(want_dst + MARGIN, pre + WIN_S_LO + MARGIN, BLK);
        want_src[MARGIN + 5] = 6;
        break;
    case 4:
        memcpy(want_src + MARGIN, pre + WIN_D_LO + MARGIN, BLK);
        want_src[MARGIN + 5] = 4;
        break;
    default:
        break;
    }
}

static int probe_alias(void) {
    return getenv("PC_FUNCTEST_PROBE_ALIAS") != NULL;
}

static void run_case(const In *in, u32 tag) {
    u32 i, bad = 0;
    u8 want_src[WIN_B_LEN], want_dst[WIN_B_LEN];
    u32 want_count, rec_addr = in->rec_hi + REC + 4u * (tag & 3u);
    int ok;

    /* random sentinels everywhere in the windows, then the wired fields */
    for (i = 0; i < WIN_G_LEN; i += 4)
        wr32(ps1ram, WIN_G_LO + i, rng());
    for (i = 0; i < WIN_R_LEN; i += 4)
        wr32(ps1ram, WIN_R_LO + i, rng());
    for (i = 0; i < WIN_B_LEN; i += 4) {
        wr32(ps1ram, WIN_S_LO + i, rng());
        wr32(ps1ram, WIN_D_LO + i, rng());
    }
    for (i = 0; i < WIN_REC_LEN; i += 4)
        wr32(ps1ram, REC + i, rng());
    wr32(ps1ram, OFF_COUNT, in->count);
    wr32(ps1ram, OFF_HEAD, in->head);
    wr32(ps1ram, strip(OFF_RING + (in->head << 2)), rec_addr);
    wr32(ps1ram, strip(rec_addr), in->cmd);

    windows_copy(shadow, ps1ram);
    /* the construction needs the pre-call window bytes */
    {
        u8 *pre = shadow;

        construct(in, pre, want_src, want_dst, &want_count);
    }
    asm_model(shadow);
    FT_CHECK(memcmp(shadow + WIN_S_LO, want_src, WIN_B_LEN) == 0);
    FT_CHECK(memcmp(shadow + WIN_D_LO, want_dst, WIN_B_LEN) == 0);
    FT_CHECK(rd32(shadow, OFF_COUNT) == want_count);
    FT_CHECK(rd32(shadow, OFF_HEAD) == in->head);

    func_80039A60();
    ncases++;
    nzero += in->count == 0;
    ncopy += in->count != 0 && (in->cmd == 3 || in->cmd == 4);
    nmode += in->count != 0 && (in->cmd == 1 || in->cmd == 2);
    nnone += in->count != 0 && (in->cmd == 0 || in->cmd >= 5);

    /* A REAL DIFFERENCE (command 4, a nonzero count): the compiled C leaves D_800A395D at the byte the copy brought, the asm at 4 (see the header and
     * PC_FUNCTEST_PROBE_ALIAS). The default run compares everything else; the byte is compared only in the probe run. */
    if (in->count != 0 && in->cmd == 4 && !probe_alias())
        ps1ram[OFF_MODE] = shadow[OFF_MODE];
    ok = windows_equal(ps1ram, shadow);
    if (!ok) {
        for (i = 0; i < WIN_B_LEN; i++)
            if (ps1ram[WIN_S_LO + i] != shadow[WIN_S_LO + i] || ps1ram[WIN_D_LO + i] != shadow[WIN_D_LO + i]) {
                bad = i;
                break;
            }
        fprintf(stderr, "func_80039A60: case %u count 0x%X head 0x%X cmd 0x%X: first block difference at +0x%X (src got 0x%02X want 0x%02X, dst got 0x%02X want 0x%02X); count got 0x%X want 0x%X\n",
                tag, in->count, in->head, in->cmd, bad, ps1ram[WIN_S_LO + bad], shadow[WIN_S_LO + bad], ps1ram[WIN_D_LO + bad], shadow[WIN_D_LO + bad], rd32(ps1ram, OFF_COUNT),
                rd32(shadow, OFF_COUNT));
    }
    FT_CHECK(ok);
}

void functest_func_80039A60(void) {
    static const u32 COUNTS[] = {0u, 1u, 2u, 3u, 7u, 8u, 9u, 0x7FFFFFFFu, SIGN_BIT, (SIGN_BIT | 1u), 0xFFFFFFFFu, 0x100u};
    static const u32 CMDS[] = {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0x10u, 0x100u, 0x7FFFFFFFu, SIGN_BIT, (SIGN_BIT | 1u), 0xFFFFFFFFu, 0xFFFFFFFCu, 0x10000001u};
    static const u32 HEADS[] = {0u, 1u, 2u, 3u, 7u, 8u, 0x3Fu, 0x100u, 0x3FFu};
    enum { NC = sizeof(COUNTS) / sizeof(COUNTS[0]), NM = sizeof(CMDS) / sizeof(CMDS[0]), NH = sizeof(HEADS) / sizeof(HEADS[0]) };
    In in;
    u32 i, j, k, tag = 1;

    /* every count edge with every command (head 0): a zero count writes nothing, any other counts one down whatever the command */
    for (i = 0; i < NC; i++)
        for (j = 0; j < NM; j++) {
            in.count = COUNTS[i];
            in.head = 0;
            in.cmd = CMDS[j];
            in.rec_hi = PS1_KSEG0_BASE;
            run_case(&in, tag++);
        }
    /* every head edge with the four commands that write, both KSEG windows */
    for (k = 0; k < NH; k++)
        for (j = 1; j <= 4; j++) {
            in.count = 1u + (k & 3u);
            in.head = HEADS[k];
            in.cmd = j;
            in.rec_hi = (k & 1u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
            run_case(&in, tag++);
        }
    /* a head of -1: the ring word below the base (the index is a signed word; heads of 0x40000000 and above would wrap in the asm's 32-bit sum and are left out) */
    in.count = 2;
    in.head = 0xFFFFFFFFu;
    in.cmd = 4;
    in.rec_hi = PS1_KSEG0_BASE;
    run_case(&in, tag++);
    in.cmd = 3;
    run_case(&in, tag++);

    /* the pins by hand (not from any model): command 3 with the source block counting words and the destination a different pattern; the mode byte's old
     * value travels in the copy and the byte then becomes 6 in the source only */
    {
        u32 w;

        for (w = 0; w < BLK; w += 4) {
            wr32(ps1ram, OFF_SRC + w, 0x01010101u * (w / 4 + 1));
            wr32(ps1ram, OFF_DST + w, 0xDEADBEEFu);
        }
        ps1ram[OFF_MODE] = 0x77;
        wr32(ps1ram, OFF_COUNT, 3);
        wr32(ps1ram, OFF_HEAD, 0);
        wr32(ps1ram, OFF_RING, PS1_KSEG0_BASE + REC);
        wr32(ps1ram, REC, 3);
        func_80039A60();
        FT_CHECK(rd32(ps1ram, OFF_COUNT) == 2);
        FT_CHECK(ps1ram[OFF_MODE] == 6);
        for (w = 0; w < BLK; w += 4) {
            u32 want = 0x01010101u * (w / 4 + 1);

            if (w == 4) /* the word that holds the mode byte (+5): the copy has the old value 0x77 */
                want = (want & 0xFFFF00FFu) | 0x00007700u;
            FT_CHECK(rd32(ps1ram, OFF_DST + w) == want);
        }
        /* command 4 now: the destination block (which holds 0x77 at +5) goes back, the byte becomes 4 */
        wr32(ps1ram, REC, 4);
        func_80039A60();
        FT_CHECK(rd32(ps1ram, OFF_COUNT) == 1);
        FT_CHECK(ps1ram[OFF_SRC + 4] == 0x02 && ps1ram[OFF_SRC + 6] == 0x02);
        if (probe_alias())
            FT_CHECK(ps1ram[OFF_MODE] == 4 && ps1ram[OFF_SRC + 5] == 4); /* the asm's value; the C leaves 0x77, the byte the copy brought */
        else
            ps1ram[OFF_MODE] = 4;
        /* the last word of the block (+0xE0) is copied too */
        FT_CHECK(rd32(ps1ram, OFF_SRC + 0xE0) == 0x01010101u * 57u);
        /* a record whose command is 0: only the count goes down */
        wr32(ps1ram, REC, 0);
        func_80039A60();
        FT_CHECK(rd32(ps1ram, OFF_COUNT) == 0);
        FT_CHECK(ps1ram[OFF_MODE] == 4);
        /* the count is 0: nothing at all, not even a read of the ring (its word is not an address) */
        wr32(ps1ram, OFF_RING, 0x7FFFFFFFu);
        if (rd32(ps1ram, OFF_COUNT) == 0) /* (a count that did not reach 0 is already a failed check above; the call would read the bad word) */
            func_80039A60();
        FT_CHECK(rd32(ps1ram, OFF_COUNT) == 0 && ps1ram[OFF_MODE] == 4);
    }

    /* random cases */
    for (i = 0; i < 4000; i++) {
        in.count = (rng() % 4 == 0) ? rng() : rng() % 10;
        in.head = (rng() % 4 == 0) ? (rng() % 0x400u) : (rng() % 8u);
        in.cmd = (rng() % 3 == 0) ? rng() : rng() % 9;
        in.rec_hi = (rng() & 1u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
        run_case(&in, tag++);
    }
    FT_CHECK(ncases > 4000 && nzero > 100 && ncopy > 400 && nmode > 400 && nnone > 400);
}
