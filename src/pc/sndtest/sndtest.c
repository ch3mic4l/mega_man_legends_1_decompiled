/* Test of the libsnd/libspu stubs (`make pc-test`, `make pc-san-test`; docs/pc-port/libsnd-libspu-stubs.md, "libsnd/libspu stubs"; M7 task m7-sound). No
 * SDL3, no game data: the VAB heads are built here from the public layout (src/pc/psyq/libsnd.c) and written to ps1ram; the numbers of
 * the counts are hand-derived (ceil(body / 0x800)) or the recorded numbers of the game's own banks (sizes and counts only, no bytes).
 * Prints one summary line; exit 0 if every check passed, 1 otherwise.
 *
 * `pc_sndtest --replay IN OUT` is the C side of tools/pc/libsnd_check.py: it feeds a recorded call sequence to the stubs and writes what
 * each returned. IN has one line per call, `call <seq> <fn> <a0> <a1> <a2> <a3>` (the registers as 8 hex digits), and a `head <addr>
 * <ps> <vs> <vagn> <vagsum8> <fsize>` line before each SsVabOpenHeadSticky call: a synthetic head with those numbers is written at
 * the address (a KSEG0 address in ps1ram) first. OUT gets `ret <seq> <value>` (a signed decimal) or `ret <seq> void` for a stub whose C
 * declaration has no result.
 *
 * `--replay IN OUT --bank DIR --trace FILE` replays a capture with the game's own bytes (S12, docs/sound-d9-plan.md): `load <addr>
 * <file> <off> <size>` lines copy a slice of DIR/<file> (the VAB heads, the bodies' pieces and the SEP, written there from local
 * extract/ by the checker) into ps1ram, `tick <n> <off> <on>` lines run one sequencer tick and one tick of SPU rendering where the
 * game's tick ran, and an `attr <voices> <addr> <pitch> <adsr1> <adsr2> <vl> <vr> [<start> [<want-pitch>]]` line fills the record the next
 * SpuSetKeyOnWithAttr gets (the recorded SE key). FILE gets the native key masks per tick (`tick`, `mismatch` when they differ from the recorded ones),
 * the keyed voices' registers (`voice`), the SE keys (`attr`), the sequences' start and end (`play`, `eos`) and a `summary` line. */
#ifdef _WIN32
#include "../win/child_test_win.h"
#endif
#include "psyq/libsnd.h"
#include "psyq/libspu.h"

#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "snd.h"
#include "spu.h"
#include "../psyq/libsnd_seq.h"

#include <errno.h>
#include <inttypes.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef _WIN32
int pc_sndtest_child(const char *name);
#endif

static int n_checks, n_failed;

void pc_sndtest_eq(int64_t got, int64_t want, const char *what, int line) {
    n_checks++;
    if (got != want) {
        n_failed++;
        fprintf(stderr, "sndtest.c:%d: FAILED: %s = %lld, want %lld\n", line, what, (long long)got, (long long)want);
    }
}

#define EQ(got, want) pc_sndtest_eq((int64_t)(got), (int64_t)(want), #got, __LINE__)

/* ---- synthetic VAB heads -------------------------------------------------------------------------------------------------- */

#define HEAD_BASE 0x00100000u          /* the heads go here in ps1ram (the offset, not an address) */
#define VAB_SLOT 0x10A20u              /* the largest head */
#define ALL_VOICES ((1u << 24) - 1)    /* the SPU's 24 voices, as a mask */

static void put16(u8 *p, u32 v) {
    p[0] = (u8)v;
    p[1] = (u8)(v >> 8);
}

static void put32(u8 *p, u32 v) {
    put16(p, v);
    put16(p + 2, v >> 16);
}

/* A head with `ps` programs and `vs` VAGs whose sizes (in units of 8 bytes) are `sizes8[0..vs-1]`; the file size is the head's plus
 * the body's unless `fsize` is nonzero. Returns the host pointer. Everything else in the head is a filler that is not zero, so that
 * a stub that read the wrong place would notice. */
static u8 *make_head(u32 slot, u32 ps, u32 vs, const u16 *sizes8, u32 fsize) {
    u8 *h = ps1ram + HEAD_BASE + slot * VAB_SLOT;
    u32 hsize = 0x20 + 0x800 + 0x200 * ps + 0x200, body = 0, i;

    memset(h, 0xA5, hsize);
    put32(h, 0x56414270u);
    put32(h + 4, 7);
    put32(h + 8, 0);
    for (i = 0; i < 256; i++) {
        u32 v = i >= 1 && i <= vs ? sizes8[i - 1] : 0;

        put16(h + hsize - 0x200 + 2 * i, v);
        body += 8 * v;
    }
    put32(h + 0x0C, fsize ? fsize : hsize + body);
    put16(h + 0x10, 0);
    put16(h + 0x12, ps);
    put16(h + 0x14, ps * 8);
    put16(h + 0x16, vs);
    return h;
}

/* the calls of a complete transfer through 0x800-byte steps, or -1 if it ends with a return that is not the id within `limit` */
static int transfer_calls(s16 id, int limit) {
    int n;

    for (n = 1; n <= limit; n++) {
        s16 r = SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, id);

        if (r != -2) {
            return r == id ? n : -1;
        }
    }
    return -1;
}

static void test_transfer_counts(void) {
    u16 s1[1] = {0x100};                    /* 0x800 bytes: one call exactly */
    u16 s2[1] = {0x101};                    /* 0x808: one unit (8 bytes) over */
    u16 s3[1] = {0x0FF};                    /* 0x7F8: one unit under */
    u16 s4[2] = {0x100, 0x100};             /* 0x1000: two calls exactly */
    u16 s5[3] = {0x80, 0x80, 1};            /* three VAGs, 0x808 in all: two calls */
    u16 s6[1] = {1};                        /* the smallest body: 8 bytes */
    u16 big[35];
    u16 big3[15];
    u32 i;
    u8 *h;

    pc_snd_reset();
    h = make_head(0, 1, 1, s1, 0);
    EQ(SsVabOpenHeadSticky(h, 0, 0x1010), 0);
    EQ(transfer_calls(0, 10), 1);
    h = make_head(0, 1, 1, s2, 0);
    EQ(SsVabOpenHeadSticky(h, 1, 0x1010), 1);
    EQ(transfer_calls(1, 10), 2);
    h = make_head(0, 1, 1, s3, 0);
    EQ(SsVabOpenHeadSticky(h, 2, 0x1010), 2);
    EQ(transfer_calls(2, 10), 1);
    h = make_head(0, 2, 2, s4, 0);
    EQ(SsVabOpenHeadSticky(h, 3, 0x1010), 3);
    EQ(transfer_calls(3, 10), 2);
    h = make_head(0, 3, 3, s5, 0);
    EQ(SsVabOpenHeadSticky(h, 4, 0x1010), 4);
    EQ(transfer_calls(4, 10), 2);
    h = make_head(0, 1, 1, s6, 0);
    EQ(SsVabOpenHeadSticky(h, 5, 0x1010), 5);
    EQ(transfer_calls(5, 10), 1);
    h = make_head(0, 1, 0, NULL, 0);        /* no VAG at all: complete at once */
    EQ(SsVabOpenHeadSticky(h, 6, 0x1010), 6);
    EQ(transfer_calls(6, 10), 1);

    /* the numbers of the game's own banks (sizes and counts only; the sizes are spread evenly): ps 6, 35 VAGs, 143,856 bytes ->
     * 71 calls, and ps 7, 15 VAGs, 337,104 bytes -> 165 calls */
    for (i = 0; i < 35; i++) {
        big[i] = (u16)(143856 / 8 / 35 + (i < 143856 / 8 % 35 ? 1 : 0));
    }
    h = make_head(0, 6, 35, big, 149520);
    EQ(SsVabOpenHeadSticky(h, 0, 0x1010), 0);
    EQ(transfer_calls(0, 200), 71);
    for (i = 0; i < 15; i++) {
        big3[i] = (u16)(337104 / 8 / 15 + (i < 337104 / 8 % 15 ? 1 : 0));
    }
    h = make_head(0, 7, 15, big3, 343280);
    EQ(SsVabOpenHeadSticky(h, 3, 0x1010), 3);
    EQ(transfer_calls(3, 200), 165);

    /* the call before the last returns -2, the last the id, and a call after it -1 */
    h = make_head(0, 1, 2, s4, 0);
    EQ(SsVabOpenHeadSticky(h, 7, 0x1010), 7);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 7), -2);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 7), 7);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 7), -1);
    EQ(pc_snd_vab_remaining(7), 0);
}

static void test_interleaved_ids(void) {
    u16 a[1] = {0x180};     /* 0xC00: 2 calls */
    u16 b[3] = {0x200, 0x200, 0x200};       /* 0x3000: 6 calls */
    u8 *ha, *hb;

    pc_snd_reset();
    ha = make_head(0, 1, 1, a, 0);
    hb = make_head(1, 1, 3, b, 0);
    EQ(SsVabOpenHeadSticky(ha, 0, 0x1010), 0);
    EQ(SsVabOpenHeadSticky(hb, 3, 0x2010), 3);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 3), -2);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 0), -2);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 3), -2);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 0), 0);        /* bank 0 finishes with its 2nd call, whatever bank 3 did between */
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 3), -2);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 3), -2);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 3), -2);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 3), 3);
    EQ(pc_snd_vab_open(0), 1);
    EQ(pc_snd_vab_open(3), 1);
    SsVabClose(0);
    EQ(pc_snd_vab_open(0), 0);
    EQ(pc_snd_vab_open(3), 1);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 0), -1);       /* a closed bank */
    /* a re-open starts the count again */
    EQ(SsVabOpenHeadSticky(ha, 0, 0x1010), 0);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 0), -2);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 0), 0);
}

static void test_other_sizes(void) {
    u16 a[1] = {0x400};     /* 0x2000 */
    u8 *h;

    pc_snd_reset();
    h = make_head(0, 1, 1, a, 0);
    EQ(SsVabOpenHeadSticky(h, 1, 0x1010), 1);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x1000, 1), -2);      /* [A] the bytes of a call count: 0x1000 twice is the body */
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x1000, 1), 1);
    EQ(SsVabOpenHeadSticky(h, 2, 0x1010), 2);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0, 2), -1);           /* [A] no bytes: refused, not an endless -2 */
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, -4, 2), -1);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 9), -1);       /* never opened */
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, -1), -1);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 16), -1);
}

static void test_rejects(void) {
    u16 a[1] = {0x100};
    u8 *h;

    pc_snd_reset();
    h = make_head(0, 1, 1, a, 0);
    EQ(SsVabOpenHeadSticky(h, 16, 0), -1);               /* an id out of range */
    EQ(SsVabOpenHeadSticky(h, -1, 0), -1);
    EQ(pc_snd_vab_open(16), 0);
    put32(h, 0x56414271u);                               /* not 'pBAV' */
    EQ(SsVabOpenHeadSticky(h, 0, 0), -1);
    EQ(pc_snd_vab_open(0), 0);
    h = make_head(0, 1, 1, a, 0);
    put16(h + 0x12, 0);                                  /* no program */
    EQ(SsVabOpenHeadSticky(h, 0, 0), -1);
    h = make_head(0, 1, 1, a, 0);
    put16(h + 0x12, 129);                                /* more than 128 programs */
    EQ(SsVabOpenHeadSticky(h, 0, 0), -1);
    h = make_head(0, 1, 1, a, 0);
    put16(h + 0x16, 256);                                /* more VAGs than the table has */
    EQ(SsVabOpenHeadSticky(h, 0, 0), -1);
    h = make_head(0, 1, 1, a, 0xC1F);                    /* a file one byte smaller than its head (0xC20) */
    EQ(SsVabOpenHeadSticky(h, 0, 0), -1);
    EQ(pc_snd_vab_open(0), 0);
    h = make_head(0, 1, 1, a, 0xC20);                    /* inconsistent file/table body: rejected */
    EQ(SsVabOpenHeadSticky(h, 0, 0), -1);
    h = make_head(0, 1, 1, a, 0);
    EQ(SsVabOpenHeadSticky(h, 0, 0), 0);
    h = make_head(0, 128, 1, a, 0);                      /* the largest head */
    EQ(SsVabOpenHeadSticky(h, 15, 0), 15);
    /* a failed open does not disturb a bank that is open */
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 0), 0);
    h = make_head(0, 1, 1, a, 0);
    put32(h, 0);
    EQ(SsVabOpenHeadSticky(h, 0, 0), -1);
    EQ(pc_snd_vab_open(0), 1);                           /* [A] the earlier open stays */
}

/* VAB processing leaves the head alone (Decision 3 option (a)). */
static void test_head_untouched(void) {
    u16 a[2] = {0x100, 0x100};
    u8 *h = make_head(0, 2, 2, a, 0);
    u8 copy[0x1220];
    u32 hsize = 0x20 + 0x800 + 0x400 + 0x200;

    pc_snd_reset();
    memcpy(copy, h, hsize);
    EQ(SsVabOpenHeadSticky(h, 0, 0x1010), 0);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 0), -2);
    EQ(SsVabTransBodyPartly(ps1ram + 0x8000, 0x800, 0), 0);
    SsVabClose(0);
    EQ(memcmp(copy, h, hsize), 0);
}

/* Independent sample reference: lay sample intervals down in order, then transfer a changing ring buffer.
 * No production span/address helper is used for expected values. All head/body bytes are synthetic. */
static void test_vab_ram(void) {
    const u16 lengths[] = {256, 128, 252};     /* 5,088 bytes, final logical part 992 -> 1,024 bytes */
    const u32 base = 0x28000, body = 5088, written = 5120;
    u8 expected[5184], actual[5184], *ring = ps1ram + 0x8000;
    u8 *h;
    u32 pos, sample, at = base;

    pc_snd_reset();
    pc_spu_reset();
    memset(expected, 0xCE, sizeof(expected));
    EQ(pc_spu_write(base, expected, sizeof(expected)), 0);
    h = make_head(0, 3, 3, lengths, 0);
    /* Three program records and three real tone records, with VAG numbers unlike their tone indices. */
    for (sample = 0; sample < 3; sample++) {
        h[0x20 + sample * 16] = 1;
        /* PS1-layout: tones start at +0x820, program stride 0x200, tone VAG number +0x16. */
        put16(h + 0x820 + sample * 0x200 + 0x16, 3 - sample);
    }
    EQ(SsVabOpenHeadSticky(h, 2, base), 2);
    for (sample = 1; sample <= 3; sample++) {
        EQ(SsUtGetVagAddr(2, sample), at);
        at += lengths[sample - 1] * 8;
    }
    EQ(at, base + body);
    EQ(SsUtGetVagAddr(2, 0), -1);
    EQ(SsUtGetVagAddr(2, -1), -1);
    EQ(SsUtGetVagAddr(2, 4), -1);
    EQ(SsUtGetVagAddr(-1, 1), -1);
    EQ(SsUtGetVagAddr(16, 1), -1);
    EQ(SsUtGetVagAddr(1, 1), -1);
    /* Overwrite the original table: the copied bank table must survive slot overlap/reuse. */
    memset(h + 0xE20, 0, 0x200);                       /* PS1-layout: three-program VAB size table */
    EQ(SsUtGetVagAddr(2, 3), base + 3072);
    for (pos = 0; pos < written; pos += 0x800) {
        u32 i, part = pos < 4096 ? 2048 : 1024;
        for (i = 0; i < 2048; i++) {
            ring[i] = (u8)(pos / 2048 * 73 + i * 17 + 9);
        }
        memcpy(expected + pos, ring, part);
        EQ(SsVabTransBodyPartly(ring, 2048, 2), pos < 4096 ? -2 : 2);
        EQ(SsVabTransCompleted(1), 1);
        memset(ring, 0xDD, 2048);       /* caller immediately reuses the ring */
    }
    EQ(pc_snd_record(PC_SND_SsVabTransBodyPartly)->calls, 3);
    EQ(pc_snd_vab_remaining(2), 0);
    EQ(pc_spu_read(base, actual, sizeof(actual)), 0);
    EQ(memcmp(actual, expected, sizeof(actual)), 0);    /* includes untouched 64 bytes beyond rounded tail */
    SsVabClose(2);
    EQ(SsUtGetVagAddr(2, 1), -1);
    EQ(pc_spu_read(base, actual, sizeof(actual)), 0);
    EQ(memcmp(actual, expected, sizeof(actual)), 0);
    h = make_head(0, 3, 3, lengths, 0);
    EQ(SsVabOpenHeadSticky(h, 2, base + 64), 2);        /* closed id reopens */
    EQ(SsUtGetVagAddr(2, 1), base + 64);
    EQ(SsVabTransBodyPartly(ring, 2048, 2), -2);
    EQ(SsVabOpenHeadSticky(h, 2, base), 2);             /* [A] open id replaced, progress reset */
    EQ(pc_snd_vab_remaining(2), body);
    EQ(SsUtGetVagAddr(2, 1), base);
}

/* D9 S14: SsUtReverbOn is the master enable and names no voice; a voice's EON bit follows the keyed tone's mode byte (VAB tone
 * byte +1, psx-spx: 4 = reverb, 0 = normal), set and cleared at key on. */
static void test_reverb_tone_mode(void) {
    const u16 lengths[] = {16, 16};
    u8 *h;
    int i;
    PcSpuReverb r;

    pc_snd_reset();
    pc_spu_reset();
    h = make_head(0, 1, 2, lengths, 0);
    h[0x20] = 2;                                        /* PS1-layout: program 0 has two tones */
    for (i = 0; i < 2; i++) {
        u8 *t = h + 0x820 + i * 32;                     /* PS1-layout: the tone records */

        memset(t, 0, 32);
        t[1] = i == 0 ? 4 : 0;                          /* PS1-layout: mode */
        t[2] = 0x7F;                                    /* PS1-layout: volume */
        t[4] = 60;                                      /* PS1-layout: centre note */
        t[7] = 127;                                     /* PS1-layout: key range 0..127 */
        put16(t + 0x16, (u32)i + 1);                    /* PS1-layout: VAG number */
    }
    EQ(SsVabOpenHeadSticky(h, 2, 0x20000), 2);
    EQ(pc_spu_reverb_get().enable, 0);
    SsUtReverbOn();
    r = pc_spu_reverb_get();
    EQ(r.enable, 1);
    EQ(r.on_mask, 0);
    EQ(SsUtKeyOnV(3, 2, 0, 0, 60, 0, 0x7F, 0x7F), 3);
    EQ(pc_spu_reverb_get().on_mask, 0);                 /* the registers and the EON bit are written at the tick (S19, r2_pair) */
    pc_snd_seq_tick();
    EQ(pc_spu_reverb_get().on_mask, 1u << 3);
    EQ(SsUtKeyOnV(5, 2, 0, 0, 60, 0, 0x7F, 0x7F), 5);
    pc_snd_seq_tick();
    EQ(pc_spu_reverb_get().on_mask, (1u << 3) | (1u << 5));
    EQ(SsUtKeyOnV(3, 2, 0, 1, 60, 0, 0x7F, 0x7F), 3);   /* a normal tone clears the voice's bit */
    pc_snd_seq_tick();
    EQ(pc_spu_reverb_get().on_mask, 1u << 5);
    SsVabClose(2);
}

/* D9 S20 item 1: the reverb calls' register stores, in order, against recording R1 (docs/sound-d9-reverb.md, "Redux recordings R1
 * and R3": the boot smoke logs every store to vLOUT/vROUT, mBASE and the 32 registers, the route run SPUCNT and EON on a change).
 * A trace entry is (port offset, value); a key on is KEY_ON with the mask. SPUCNT is compared on bit 7, the unit's bit. */
#define RVB_TRACE_MAX 128
#define RVB_KEY_ON 0xFFFFu
static u32 rvb_trace[RVB_TRACE_MAX][2];
static int rvb_trace_n;
static void rvb_trace_reg(u32 reg, u16 value) {
    if (rvb_trace_n < RVB_TRACE_MAX) {
        rvb_trace[rvb_trace_n][0] = reg;
        rvb_trace[rvb_trace_n][1] = reg == PC_SPU_REG_SPUCNT ? value & 0x80u : value;
    }
    rvb_trace_n++;
}
static void rvb_trace_key(int on, u32 mask) {
    if (on) {
        rvb_trace_reg(RVB_KEY_ON, (u16)mask);
    }
}
/* the trace equals want[0..n) (pairs), then starts over */
static void rvb_trace_expect(const u32 (*want)[2], int n) {
    int i;

    EQ(rvb_trace_n, n);
    for (i = 0; i < n && i < rvb_trace_n; i++) {
        EQ(rvb_trace[i][0], want[i][0]);
        EQ(rvb_trace[i][1], want[i][1]);
    }
    rvb_trace_n = 0;
}

static void test_reverb_registers_r1(void) {
    /* R1, the smoke's frame 1,521 (SsInit) */
    static const u32 init[][2] = {
        {PC_SPU_REG_VLOUT, 0}, {PC_SPU_REG_VROUT, 0}, {PC_SPU_REG_MBASE, 0xFFFE}, {PC_SPU_REG_VLOUT, 0}, {PC_SPU_REG_VROUT, 0}};
    /* R1, frames 9,821 (route) / 2,413 (smoke): SsUtSetReverbDepth(0x40, 0x40), then SsSetRVol(0x40, 0x40) */
    static const u32 depth[][2] = {{PC_SPU_REG_VLOUT, 0x4080}, {PC_SPU_REG_VROUT, 0x4080}};
    /* R1's Studio Small, as stored at 1F801DC0h.. by SsUtSetReverbType(2) (psx-spx's example values) */
    static const u16 studio_small[32] = {
        0x0033, 0x0025, 0x70F0, 0x4FA8, 0xBCE0, 0x4410, 0xC0F0, 0x9C00, 0x5280, 0x4EC0, 0x03E4, 0x031B, 0x03A4, 0x02AF, 0x0372, 0x0266,
        0x031C, 0x025D, 0x025C, 0x018E, 0x022F, 0x0135, 0x01D2, 0x00B7, 0x018F, 0x00B5, 0x00B4, 0x0080, 0x004C, 0x0026, 0x8000, 0x8000};
    u32 type0[35][2], type2[37][2];
    int i;
    s32 a[2], b[2];

    pc_snd_reset();
    pc_spu_reset();
    pc_spu_observe_reverb_regs(rvb_trace_reg);
    pc_spu_observe_keys(rvb_trace_key);
    rvb_trace_n = 0;

    SsInit();
    rvb_trace_expect(init, 5);
    EQ(pc_spu_reverb_active(), 1);                      /* mBASE written: the unit runs, on the 16-byte area */

    /* R1 frame 1,523, SsUtSetReverbType(0): bit 7 is clear, so SPUCNT is not written; vLOUT/vROUT 0, 32 zeros, mBASE FFFEh */
    type0[0][0] = PC_SPU_REG_VLOUT, type0[0][1] = 0;
    type0[1][0] = PC_SPU_REG_VROUT, type0[1][1] = 0;
    for (i = 0; i < 32; i++) {
        type0[2 + i][0] = PC_SPU_REG_REVERB + 2u * (u32)i, type0[2 + i][1] = 0;
    }
    type0[34][0] = PC_SPU_REG_MBASE, type0[34][1] = 0xFFFE;
    EQ(SsUtSetReverbType(0), 0);
    rvb_trace_expect((const u32 (*)[2])type0, 35);

    /* R1 frame 1,523, SsUtReverbOn: SPUCNT bit 7 set */
    SsUtReverbOn();
    {
        static const u32 on[][2] = {{PC_SPU_REG_SPUCNT, 0x80}};
        rvb_trace_expect(on, 1);
    }

    /* R1 frame 9,761 (route) / 2,353 (smoke), SsUtSetReverbType(2) with bit 7 set: SPUCNT bit 7 cleared, vLOUT/vROUT 0, the 32
     * registers, mBASE FC18h, bit 7 set again */
    type2[0][0] = PC_SPU_REG_SPUCNT, type2[0][1] = 0;
    type2[1][0] = PC_SPU_REG_VLOUT, type2[1][1] = 0;
    type2[2][0] = PC_SPU_REG_VROUT, type2[2][1] = 0;
    for (i = 0; i < 32; i++) {
        type2[3 + i][0] = PC_SPU_REG_REVERB + 2u * (u32)i, type2[3 + i][1] = studio_small[i];
    }
    type2[35][0] = PC_SPU_REG_MBASE, type2[35][1] = 0xFC18;
    type2[36][0] = PC_SPU_REG_SPUCNT, type2[36][1] = 0x80;
    EQ(SsUtSetReverbType(2), 2);
    rvb_trace_expect((const u32 (*)[2])type2, 37);

    SsUtSetReverbDepth(0x40, 0x40);
    rvb_trace_expect(depth, 2);
    SsSetRVol(0x40, 0x40);
    rvb_trace_expect(depth, 2);
    EQ(pc_spu_reverb_reg_read(PC_SPU_REG_VLOUT), 0x4080);
    EQ(pc_spu_reverb_reg_read(PC_SPU_REG_MBASE), 0xFC18);
    EQ(pc_spu_reverb_get().enable, 1);

    /* an unknown type writes nothing [A] */
    EQ(SsUtSetReverbType(10), 10);
    EQ(rvb_trace_n, 0);

    /* the EON store after the sequencer's key on (R1, the route): seqtest.c, reverb_eon_order */

    /* the register path programs the core as the shortcut does: type 2 through the library, mode 2 through pc_spu_reverb_set,
     * the same wet output for the same input */
    pc_spu_reset();
    rvb_trace_n = 0;
    SsInit();
    SsUtSetReverbType(0);
    SsUtReverbOn();
    SsUtSetReverbType(2);
    SsUtSetReverbDepth(0x40, 0x40);
    for (i = 0; i < 4096; i++) {
        pc_spu_reverb_frame(i % 97 == 0 ? 0x4000 : 0, i % 89 == 0 ? -0x3000 : 0, a);
        if (i == 4095) {
            b[0] = a[0], b[1] = a[1];
        }
    }
    {
        s32 last[2] = {b[0], b[1]};
        PcSpuReverb r;

        pc_spu_reset();
        memset(&r, 0, sizeof(r));
        r.mode = 2, r.vol_l = 0x4080, r.vol_r = 0x4080, r.enable = 1;
        pc_spu_reverb_set(&r);
        for (i = 0; i < 4096; i++) {
            pc_spu_reverb_frame(i % 97 == 0 ? 0x4000 : 0, i % 89 == 0 ? -0x3000 : 0, a);
        }
        EQ(a[0], last[0]);
        EQ(a[1], last[1]);
        EQ(last[0] != 0 || last[1] != 0, 1);
    }
    pc_spu_observe_reverb_regs(NULL);
    pc_spu_observe_keys(NULL);
}

static void test_vab_bounds(void) {
    const u16 tiny[] = {1};
    const u16 over[] = {9};
    u8 *h, *ring = ps1ram + 0x8000;
    u8 before[64], after[64];
    u32 head_size = 0xE20;

    pc_snd_reset();
    h = make_head(0, 2, 1, tiny, 0);
    EQ(SsVabOpenHeadSticky(h, 0, -1), -1);
    EQ(SsVabOpenHeadSticky(h, 0, PC_SPU_RAM_SIZE), -1);
    EQ(SsVabOpenHeadSticky(h, 0, PC_SPU_RAM_SIZE - 7), -1);
    /* PS1-layout: VAB file size +0x0C, length table at head_size-512, two bytes per entry. */
    put32(h + 12, 16);                                /* fixed header's stated size too small */
    EQ(SsVabOpenHeadSticky(h, 0, 0), -1);
    put32(h + 12, head_size - 1);                      /* full size table does not fit */
    EQ(SsVabOpenHeadSticky(h, 0, 0), -1);
    put32(h + 12, head_size + 16);                     /* table and logical body disagree */
    EQ(SsVabOpenHeadSticky(h, 0, 0), -1);
    put32(h + 12, head_size + 8);
    put16(h + head_size - 512, 1);                     /* entry 0 must be zero */
    EQ(SsVabOpenHeadSticky(h, 0, 0), -1);
    put16(h + head_size - 512, 0);
    put16(h + head_size - 508, 1);                     /* undeclared sample */
    EQ(SsVabOpenHeadSticky(h, 0, 0), -1);
    put16(h + head_size - 508, 0);
    EQ(SsVabOpenHeadSticky(h, 0, PC_SPU_RAM_SIZE - 8), -1); /* logical extent fits, DMA tail does not */
    EQ(pc_spu_read(PC_SPU_RAM_SIZE - 64, before, 64), 0);
    EQ(SsVabTransBodyPartly(ring, 64, 0), -1);
    EQ(pc_snd_vab_remaining(0), 0);
    EQ(pc_spu_read(PC_SPU_RAM_SIZE - 64, after, 64), 0);
    EQ(memcmp(before, after, 64), 0);
    /* Eight logical bytes round to 64 and fit exactly. A 72-byte body rounds to
     * 128: one 64-byte block over at the same base. Its failed reopen preserves
     * the tiny bank, which completes and writes all 64 supplied bytes. */
    EQ(SsVabOpenHeadSticky(h, 0, PC_SPU_RAM_SIZE - 64), 0);
    EQ(SsVabOpenHeadSticky(make_head(1, 2, 1, over, 0), 0, PC_SPU_RAM_SIZE - 64), -1);
    EQ(pc_snd_vab_remaining(0), 8);
    memset(ring, 0x6A, 64);
    EQ(SsVabTransBodyPartly(ring, 64, 0), 0);
    EQ(pc_snd_vab_remaining(0), 0);
    EQ(pc_spu_read(PC_SPU_RAM_SIZE - 64, after, 64), 0);
    EQ(memcmp(ring, after, 64), 0);
    EQ(SsVabOpenHeadSticky(h, 0, 0), 0);
    EQ(SsVabTransBodyPartly(ring, 8, 0), -1);           /* not enough supplied bytes for rounded span */
    EQ(SsVabTransBodyPartly(NULL, 64, 0), -1);
    EQ(SsVabTransBodyPartly(ps1ram + PS1_RAM_SIZE - 32, 64, 0), -1);
    EQ(pc_snd_vab_remaining(0), 8);
    EQ(SsVabTransBodyPartly(ring, 64, 0), 0);
    SsVabClose(-1);
    SsVabClose(16);
    EQ(pc_snd_vab_open(0), 1);
}

/* Seven measured body lengths, synthetic bytes/table: reproduce 634 submissions and 627 incomplete returns. */
static void test_seven_banks(void) {
    const u32 bodies[] = {143856, 337104, 143856, 337104, 72800, 59296, 197792};
    u32 bank, total = 0, incomplete = 0;
    u8 *ring = ps1ram + 0x8000;

    pc_snd_reset();
    memset(ring, 0x6A, 2048);
    for (bank = 0; bank < 7; bank++) {
        u16 lengths[] = {(u16)(bodies[bank] / 8)};
        u8 *h = make_head(0, 2, 1, lengths, 0);
        u32 left = bodies[bank], calls = 0, span = 0;
        u8 guard[64];
        EQ(SsVabOpenHeadSticky(h, 2, 0x2000), 2);
        while (left) {
            u32 logical = left > 2048 ? 2048 : left;
            span = 0;
            while (span < logical) span += 64;
            EQ(SsVabTransBodyPartly(ring, 2048, 2), left > 2048 ? -2 : 2);
            incomplete += left > 2048;
            left -= logical;
            calls++;
        }
        EQ(calls, (bodies[bank] + 2047) / 2048);
        if (bodies[bank] == 72800) {
            EQ(span, 1152);
            EQ(pc_spu_read(0x2000 + 72799, guard, 33), 0);
            EQ(guard[32], 0x6A);                       /* final 32 bytes beyond logical body copied */
        }
        total += calls;
    }
    EQ(total, 634);
    EQ(incomplete, 627);
}

static void test_simple_returns_and_records(void) {
    SpuVoiceAttrRecord attr = {.voice = 0x20000, .mask = 0x60093};

    pc_snd_reset();
    EQ(SsVabTransCompleted(1), 1);
    EQ(SsVabTransCompleted(0), 1);
    EQ(pc_snd_record(PC_SND_SsVabTransCompleted)->calls, 2);
    EQ(pc_snd_record(PC_SND_SsVabTransCompleted)->arg[0], 0);

    EQ(pc_snd_reserved_voices(), 0);
    EQ(SsSetReservedVoice(0x0F), 15);
    EQ(pc_snd_reserved_voices(), 15);
    EQ(SsSetReservedVoice(0x0F), 15);
    EQ(SsSetReservedVoice(0), 0);
    EQ(SsSetReservedVoice(24), 24);
    EQ(pc_snd_reserved_voices(), 24);
    EQ(pc_snd_record(PC_SND_SsSetReservedVoice)->calls, 4);

    EQ(SsUtSetReverbType(0), 0);
    EQ(SsUtSetReverbType(2), 2);
    EQ(SsUtKeyOffV(0x16), 0);
    EQ(SsUtKeyOffV(0x17), 0);
    EQ(SpuGetKeyStatus(0x20000), 0);
    EQ(SpuGetKeyStatus(1 << 20), 0);
    EQ(SsUtGetVagAddr(0, 8), -1);
    EQ(SsUtGetVagAddr(3, 9), -1);
    EQ(pc_snd_record(PC_SND_SsUtGetVagAddr)->arg[0], 3);
    EQ(pc_snd_record(PC_SND_SsUtGetVagAddr)->arg[1], 9);

    SsInit();
    SsSetTableSize(NULL, 4, 4);
    SsSetTickMode(1);
    SsSetSerialAttr(0, 0, 1);
    SsSetSerialVol(0, 0x7F, 0x7F);
    SpuSetEnv(NULL);
    SsStart();
    SsSetMVol(0x7F, 0x7F);
    SsSetStereo();
    SsUtReverbOn();
    SpuSetKey(0, ALL_VOICES);
    func_80070974(0);
    SpuSetKeyOnWithAttr(&attr);
    SsSetRVol(0x40, 0x40);
    SsUtSetReverbDepth(0x40, 0x41);
    SsVabClose(9);                                      /* a bank that was never open: ignored */

    EQ(pc_snd_record(PC_SND_SsInit)->calls, 1);
    EQ(pc_snd_record(PC_SND_SsSetTableSize)->arg[0], 4);
    EQ(pc_snd_record(PC_SND_SsSetTableSize)->arg[1], 4);
    EQ(pc_snd_record(PC_SND_SsSetTickMode)->arg[0], 1);
    EQ(pc_snd_record(PC_SND_SsSetSerialAttr)->arg[2], 1);
    EQ(pc_snd_record(PC_SND_SsSetSerialVol)->arg[1], 0x7F);
    EQ(pc_snd_record(PC_SND_SpuSetEnv)->calls, 1);
    EQ(pc_snd_record(PC_SND_SsStart)->calls, 1);
    EQ(pc_snd_record(PC_SND_SsSetMVol)->arg[1], 0x7F);
    EQ(pc_snd_record(PC_SND_SsSetStereo)->calls, 1);
    EQ(pc_snd_record(PC_SND_SsUtReverbOn)->calls, 1);
    EQ(pc_snd_record(PC_SND_SpuSetKey)->arg[1], (s32)ALL_VOICES);
    EQ(pc_snd_record(PC_SND_func_80070974)->calls, 1);
    EQ(pc_snd_record(PC_SND_SpuSetKeyOnWithAttr)->arg[0], 0x20000);
    EQ(pc_snd_record(PC_SND_SpuSetKeyOnWithAttr)->arg[1], 0x60093);
    EQ(pc_snd_record(PC_SND_SsSetRVol)->arg[0], 0x40);
    EQ(pc_snd_record(PC_SND_SsUtSetReverbDepth)->arg[1], 0x41);
    EQ(pc_snd_record(PC_SND_SsVabClose)->calls, 1);

    pc_snd_reset();
    EQ(pc_snd_record(PC_SND_SsInit)->calls, 0);
    EQ(pc_snd_reserved_voices(), 0);
}

/* ---- D9 S8: the libspu HLE drives the software SPU (src/pc/psyq/libspu.c) ---- */

#define SE_ADDR 0x1000u                /* a synthetic sample: one looping ADPCM block (shift 0, filter 0, nibbles 7) */
#define SE_ADDR2 0x2000u
#define SE_VOICE 17
#define SE_ADSR1 0x00FFu               /* fastest linear attack; decay shift Fh holds the peak through the first decay tick */
#define SE_ADSR2 0x1FC0u               /* sustain rate all ones (holds); release linear, shift 0 (fastest) */

static void se_setup(void) {
    u8 block[16];

    pc_snd_reset();
    pc_spu_reset();
    memset(block, 0x77, sizeof block);
    block[0] = 0x00;
    block[1] = 0x07;                   /* START | REPEAT | END: loops on itself */
    EQ(pc_spu_write(SE_ADDR, block, sizeof block), 0);
    EQ(pc_spu_write(SE_ADDR2, block, sizeof block), 0);
    SsSetMVol(0x7F, 0x7F);
}

static SpuVoiceAttrRecord se_record(u32 voices, u32 mask, u32 addr) {
    SpuVoiceAttrRecord a;

    memset(&a, 0, sizeof a);
    a.voice = voices;
    a.mask = mask;
    a.left = 0x3FFF;
    a.right = 0x2000;
    a.pitch = 0x1000;
    a.addr = addr;
    a.adsr1 = SE_ADSR1;
    a.adsr2 = SE_ADSR2;
    return a;
}

/* Render n frames; returns the largest |sample| seen. */
static int render_peak(unsigned n) {
    int16_t buf[2 * 64];
    int peak = 0;
    unsigned i;

    while (n > 0) {
        unsigned k = n > 64 ? 64 : n;
        pc_spu_render(buf, k);
        for (i = 0; i < 2 * k; i++) {
            int s = buf[i] < 0 ? -buf[i] : buf[i];
            if (s > peak) {
                peak = s;
            }
        }
        n -= k;
    }
    return peak;
}

/* The direct SE path (Sound_voice_start's record): the voice gets the address, pitch, volumes and ADSR, plays, and SpuSetKey(0)
 * releases it to silence. */
static void test_spu_se_path(void) {
    SpuVoiceAttrRecord a = se_record(1u << SE_VOICE, 0x60093, SE_ADDR);
    PcSpuVoiceState st;
    int16_t lr[2];

    se_setup();
    SpuSetKeyOnWithAttr(&a);
    st = pc_spu_voice_state(SE_VOICE);
    EQ(st.phase, PC_SPU_PHASE_ATTACK);
    EQ(st.current, SE_ADDR);
    EQ(SpuGetKeyStatus(1 << SE_VOICE), 3);   /* keyed on, ENVX still 0 (S19, R2 r2_ks: SpuSetKey(1) -> 3) */
    EQ(SpuGetKeyStatus(1 << (SE_VOICE + 1)), 0);
    EQ(render_peak(32) > 0, 1);
    EQ(SpuGetKeyStatus(1 << SE_VOICE), 1);   /* keyed on, ENVX above 0 */
    pc_spu_volume_level(SE_VOICE, lr); /* a direct volume takes effect at the next rendered frame */
    EQ(lr[0], 0x7FFE);                 /* the register 3FFFh, a direct volume: level = register << 1 (psx-spx) */
    EQ(lr[1], 0x4000);
    st = pc_spu_voice_state(SE_VOICE);
    EQ(st.phase, PC_SPU_PHASE_SUSTAIN); /* the fastest attack and a sustain level of max reach sustain within 32 ticks */
    EQ(st.envx, 0x7FFF);
    EQ(st.repeat, SE_ADDR);            /* the block's REPEAT|START flag set the loop address: the pitch reached the block */
    EQ(pc_spu_voice_state(SE_VOICE - 1).phase, PC_SPU_PHASE_OFF);  /* a voice outside attr->voice is not keyed */

    SpuSetKey(0, 1u << SE_VOICE);
    EQ(pc_spu_voice_state(SE_VOICE).phase, PC_SPU_PHASE_RELEASE);
    EQ(SpuGetKeyStatus(1 << SE_VOICE), 2);   /* releasing, ENVX above 0 (S19, R2 r2_ks: SpuSetKey(0) -> 2; mutant 2: 1) */
    EQ(render_peak(4) > 0, 1);         /* the release is still heard for its first ticks */
    (void)render_peak(16);
    st = pc_spu_voice_state(SE_VOICE);
    EQ(st.phase, PC_SPU_PHASE_OFF);
    EQ(st.envx, 0);
    EQ(render_peak(16), 0);
    EQ(SpuGetKeyStatus(1 << SE_VOICE), 0);
}

/* attr->mask selects the fields: a field it does not name keeps the last value (mutant 1: every field written). */
static void test_spu_field_mask(void) {
    SpuVoiceAttrRecord a = se_record(1u << SE_VOICE, 0x60093, SE_ADDR);
    SpuVoiceAttrRecord b = se_record(1u << SE_VOICE, SPU_ATTR_PITCH | SPU_ATTR_ADSR1 | SPU_ATTR_ADSR2, SE_ADDR2);
    int16_t lr[2], out[2];

    se_setup();
    SpuSetKeyOnWithAttr(&a);
    b.left = 0x1000;
    b.right = 0x1000;
    SpuSetKeyOnWithAttr(&b);           /* no address and no volume bits: the old start address and volumes stay */
    EQ(pc_spu_voice_state(SE_VOICE).current, SE_ADDR);
    pc_spu_render(out, 1);
    pc_spu_volume_level(SE_VOICE, lr);
    EQ(lr[0], 0x7FFE);
    EQ(lr[1], 0x4000);

    b.mask = SPU_ATTR_VOL_L | SPU_ATTR_ADDR;   /* one volume alone: the other stays as the library last wrote it [A] */
    SpuSetKeyOnWithAttr(&b);
    EQ(pc_spu_voice_state(SE_VOICE).current, SE_ADDR2);
    pc_spu_render(out, 1);
    pc_spu_volume_level(SE_VOICE, lr);
    EQ(lr[0], 0x2000);
    EQ(lr[1], 0x4000);

    /* two voices in one record: both programmed and keyed */
    a = se_record((1u << 3) | (1u << 20), 0x60093, SE_ADDR2);
    SpuSetKeyOnWithAttr(&a);
    EQ(pc_spu_voice_state(3).current, SE_ADDR2);
    EQ(pc_spu_voice_state(20).current, SE_ADDR2);
    EQ(pc_spu_voice_state(4).phase, PC_SPU_PHASE_OFF);
    EQ(pc_snd_spu_key_shadow(), (1u << 3) | (1u << 20) | (1u << SE_VOICE));
    EQ(SpuGetKeyStatus((1 << 3) | (1 << 4)), 3);   /* several voices: the lowest answers (keyed, ENVX 0) [M] (R2 r2_ks: 3h, 6h, 5h) */
    EQ(SpuGetKeyStatus((1 << 4) | (1 << 20)), 0);
    EQ(SpuGetKeyStatus(0), -1);        /* [M] (R2 r2_ks) */
    EQ(SpuGetKeyStatus(1 << 24), -1);  /* bits past voice 23 name no voice [A] */

    SpuSetKey(1, 1u << 5);             /* SPU_ON keys on without new registers */
    EQ(pc_spu_voice_state(5).phase, PC_SPU_PHASE_ATTACK);
    EQ(SpuGetKeyStatus(1 << 5), 3);
    SpuSetKey(2, 1u << 5);             /* [M] (R2 r2_ks) neither ON nor OFF: ignored */
    EQ(SpuGetKeyStatus(1 << 5), 3);
    EQ(pc_spu_voice_state(5).phase, PC_SPU_PHASE_ATTACK);
    SpuSetKey(0, ALL_VOICES);          /* Sound_key_off_voices_15_to_23's call shape (here all voices) */
    EQ(pc_snd_spu_key_shadow(), 0);
    EQ(pc_spu_voice_state(20).phase, PC_SPU_PHASE_RELEASE);
}

/* The pitch the record gives is the voice's step: at 0800h the counter moves half a sample per tick (psx-spx "Pitch Counter"),
 * so the 28-sample block lasts exactly 56 ticks. A later record changes the pitch only with its mask bit (mutant: pitch 1000h
 * always). */
static void test_spu_pitch(void) {
    SpuVoiceAttrRecord a = se_record(1u << SE_VOICE, 0x60093, SE_ADDR);
    SpuVoiceAttrRecord b;
    PcSpuVoiceState st;

    se_setup();
    a.pitch = 0x0800;
    SpuSetKeyOnWithAttr(&a);
    EQ(pc_spu_voice_state(SE_VOICE).counter, 0);
    (void)render_peak(10);
    EQ(pc_spu_voice_state(SE_VOICE).counter, 10u * 0x0800u);
    (void)render_peak(45);
    st = pc_spu_voice_state(SE_VOICE);
    EQ(st.counter, 55u * 0x0800u);     /* still inside the first block */
    EQ(st.endx, 0);
    (void)render_peak(1);
    st = pc_spu_voice_state(SE_VOICE);
    EQ(st.counter, 0);                 /* tick 56: the block (28 << 12) is left, its Loop End sets ENDX */
    EQ(st.endx, 1);
    EQ(st.current, SE_ADDR);

    b = se_record(1u << SE_VOICE, SPU_ATTR_PITCH, SE_ADDR);
    b.pitch = 0x0400;                  /* the pitch bit present: the new pitch, from a counter of 0 at the key on */
    SpuSetKeyOnWithAttr(&b);
    (void)render_peak(10);
    EQ(pc_spu_voice_state(SE_VOICE).counter, 10u * 0x0400u);

    b.mask = SPU_ATTR_ADDR;            /* the pitch bit absent: 0400h stays, the record's 0C00h is not written */
    b.pitch = 0x0C00;
    SpuSetKeyOnWithAttr(&b);
    (void)render_peak(10);
    EQ(pc_spu_voice_state(SE_VOICE).counter, 10u * 0x0400u);
}

/* SsUtKeyOffV: the SPU key off waits for the next sequencer tick, and the status with it [M] (S19, R2 r2_ks); SpuSetKeyOnWithAttr in
 * between keeps the new sound [A]; SpuSetKey(1) in between does not [M] (R2 r2_pair). The status reads the key written and ENVX. */
static void test_spu_key_status(void) {
    SpuVoiceAttrRecord a = se_record(1u << SE_VOICE, 0x60093, SE_ADDR);

    se_setup();
    EQ(SpuGetKeyStatus(1 << SE_VOICE), 0);   /* never keyed */
    SpuSetKeyOnWithAttr(&a);
    EQ(pc_spu_voice_state(SE_VOICE).envx, 0);
    EQ(SpuGetKeyStatus(1 << SE_VOICE), 3);   /* keyed on with the envelope still at 0: 3 (R2 r2_ks) */
    (void)render_peak(32);
    EQ(SpuGetKeyStatus(1 << SE_VOICE), 1);

    EQ(SsUtKeyOffV(SE_VOICE), 0);
    EQ(SpuGetKeyStatus(1 << SE_VOICE), 1);   /* the key off is not written yet (R2 r2_ks: 1 in the frame of the call) */
    EQ(pc_spu_voice_state(SE_VOICE).phase, PC_SPU_PHASE_SUSTAIN);  /* not yet at the SPU */
    pc_snd_seq_tick();
    EQ(pc_spu_voice_state(SE_VOICE).phase, PC_SPU_PHASE_RELEASE);
    EQ(SpuGetKeyStatus(1 << SE_VOICE), 2);   /* the release (R2 r2_ks: 2 after the tick) */

    SpuSetKeyOnWithAttr(&a);
    (void)render_peak(32);
    EQ(SsUtKeyOffV(SE_VOICE), 0);
    SpuSetKeyOnWithAttr(&a);           /* the same frame: the queued key off is dropped [A] */
    pc_snd_seq_tick();
    EQ(pc_spu_voice_state(SE_VOICE).phase, PC_SPU_PHASE_ATTACK);
    EQ(SpuGetKeyStatus(1 << SE_VOICE), 3);
    (void)render_peak(32);
    EQ(SsUtKeyOffV(SE_VOICE), 0);
    SpuSetKey(1, 1u << SE_VOICE);      /* SPU_ON in the same frame: written now, the queued key off stays [M] (R2 r2_pair) */
    EQ(pc_spu_voice_state(SE_VOICE).phase, PC_SPU_PHASE_ATTACK);
    EQ(SpuGetKeyStatus(1 << SE_VOICE), 3);
    (void)render_peak(4);
    pc_snd_seq_tick();
    EQ(pc_spu_voice_state(SE_VOICE).phase, PC_SPU_PHASE_RELEASE);
    EQ(SpuGetKeyStatus(1 << SE_VOICE), 2);
    EQ(pc_snd_spu_key_shadow(), 0);
    SpuSetKey(1, 1u << SE_VOICE);
    EQ(SsUtKeyOffV(24), 0);            /* no such voice: nothing */
    EQ(SsUtKeyOffV(-1), 0);
    pc_snd_seq_tick();
    EQ(pc_snd_spu_key_shadow(), 1u << SE_VOICE);

    /* The 4 plain recorded values (docs/pc-port.md, "SpuGetKeyStatus, a proposal"): the menu reads two voices before keying them
     * on (0, 0), one of them 0x20000; the stage load reads another voice (0) and then 0x20000, which nothing keyed off (1). Voices
     * other than 17 are synthetic; the per-phase call order follows Sound_voice_can_start (status, then the key on). */
    se_setup();
    {
        static const s32 want[4] = {0, 0, 0, 1};
        s32 got[4];
        SpuVoiceAttrRecord m1 = se_record(1u << 16, 0x60093, SE_ADDR);
        SpuVoiceAttrRecord m2 = se_record(1u << 17, 0x60093, SE_ADDR);
        SpuVoiceAttrRecord s1 = se_record(1u << 18, 0x60093, SE_ADDR);
        int i;

        EQ(SsUtKeyOffV(16), 0);
        got[0] = SpuGetKeyStatus(1 << 16);
        SpuSetKeyOnWithAttr(&m1);
        EQ(SsUtKeyOffV(16), 0);
        got[1] = SpuGetKeyStatus(1 << 17);
        SpuSetKeyOnWithAttr(&m2);
        pc_snd_seq_tick();
        (void)render_peak(32);         /* the frames between the menu and the stage load: voice 17's envelope rises */
        got[2] = SpuGetKeyStatus(1 << 18);
        SpuSetKeyOnWithAttr(&s1);
        got[3] = SpuGetKeyStatus(0x20000);
        for (i = 0; i < 4; i++) {
            EQ(got[i], want[i]);
        }
    }
}

/* The volume setters at the render: one exact case for the main volume (SsSetMVol) and the voice volume path; the CD volume
 * (SsSetSerialVol) is checked through the sink in pc_selftest (audio_sink_test.c, test_cd). */
static void test_spu_volumes(void) {
    static const int16_t cd[2] = {1000, 1000};
    int16_t lr[2], out[2];

    se_setup();
    SsSetSerialVol(0, 0x7F, 0x7F);
    pc_spu_cd_volume(lr);
    EQ(lr[0], 0x7FFE);                 /* 7Fh -> 7FFEh: v * 7FFEh / 7Fh (S19, R2 r2_vol) */
    EQ(lr[1], 0x7FFE);
    SsSetSerialVol(0, 0x200, 0x40);    /* above 7Fh: 7Fh (R2: 80h and FFh -> 7FFEh) */
    pc_spu_cd_volume(lr);
    EQ(lr[0], 0x7FFE);
    EQ(lr[1], 0x4080);
    SsSetSerialVol(0, -1, 0);          /* below 0: not clamped (R2: -1 -> FEFEh) */
    pc_spu_cd_volume(lr);
    EQ(lr[0], (int16_t)0xFEFE);
    EQ(lr[1], 0);
    SsSetSerialVol(0, 0x7F, 0x7F);
    SsSetSerialVol(1, 0x00, 0x00);     /* serial 1 (no CD input here): ignored */
    pc_spu_cd_volume(lr);
    EQ(lr[0], 0x7FFE);

    SsSetMVol(0x40, 0x40);
    pc_spu_render(out, 1);             /* the direct level applies from the next frame */
    pc_spu_volume_level(PC_SPU_MAIN, lr);
    EQ(lr[0], 16512);                  /* 40h * 7FFFh / 7Fh = 16512; the register holds it / 2 */
    EQ(lr[1], 16512);
    EQ(pc_spu_cd_input(cd, 1, 0x7FFF, 0x7FFF), 1);
    pc_spu_render(out, 1);
    EQ(out[0], 503);                   /* ((1000 * 7FFFh) >> 15 = 999) * 16512 >> 15 */
    EQ(out[1], 503);

    SsSetMVol(0, 0x7F);
    pc_spu_render(out, 1);
    pc_spu_volume_level(PC_SPU_MAIN, lr);
    EQ(lr[0], 0);
    EQ(lr[1], 0x7FFE);                 /* 7FFFh >> 1 = 3FFFh in the register, level 7FFEh */
    SsSetMVol(0x200, -5);              /* out of range: v * 81h in 15 bits, no clamp (S19, R2 r2_vol: 80h -> 4080h, -1 -> 7F7Fh) */
    pc_spu_render(out, 1);
    pc_spu_volume_level(PC_SPU_MAIN, lr);
    EQ(lr[0], 0x200 * 0x81 % 0x8000 * 2);          /* the register 0200h, level 0400h */
    EQ(lr[1], -5 * 0x81 * 2);                       /* the register 7D7Bh, a 15-bit -645 */

    /* SsSetRVol: v * 7FFFh / 7Fh in 16 bits, no clamp (S19, R2 r2_vol); SsUtSetReverbDepth writes the same pair (S20's core) */
    SsSetRVol(0x7F, 0x80);
    EQ(pc_spu_reverb_get().vol_l, 0x7FFF);
    EQ(pc_spu_reverb_get().vol_r, (int16_t)0x8101);
    SsSetRVol(0xFF, -1);
    EQ(pc_spu_reverb_get().vol_l, 0x0100);
    EQ(pc_spu_reverb_get().vol_r, (int16_t)0xFEFE);
    SsSetRVol(0x7FFF, 0x40);
    EQ(pc_spu_reverb_get().vol_l, 0);
    EQ(pc_spu_reverb_get().vol_r, 0x4080);
}

static void test_names(void) {
    int i;

    for (i = 0; i < PC_SND_COUNT; i++) {
        EQ(pc_snd_find(pc_snd_name((PcSndFn)i)), i);
    }
    EQ(PC_SND_COUNT, 37);
    EQ(pc_snd_find("SsUtKeyOnV"), PC_SND_SsUtKeyOnV);
    EQ(pc_snd_find("SsUtGetVagAddr"), PC_SND_SsUtGetVagAddr);
    EQ(pc_snd_find("SsSepOpen"), PC_SND_SsSepOpen);
    EQ(pc_snd_find("SsSeqOpen"), PC_SND_SsSeqOpen);
    EQ(pc_snd_find("SsSeqPlay"), PC_SND_SsSeqPlay);
    EQ(pc_snd_find("_SsSndPlay_8007013c"), PC_SND__SsSndPlay_8007013c);
    EQ(pc_snd_find("SsPlayBack"), -1);
    EQ(pc_snd_find(""), -1);
}


/* Public-format synthetic sequence tests live in seqtest.c. */
void pc_sndtest_sequences(void);

/* ---- loud failure: a head that is not in ps1ram ---------------------------------------------------------------------------- */

static jmp_buf fatal_jmp;
static char last_message[240];
static int expecting;

static void on_fatal(const char *message) {
    if (!expecting) {
        fprintf(stderr, "sndtest.c: unexpected ps1_fatal: %s\n", message);
        printf("pc-sndtest: FAIL (unexpected fatal: %s)\n", message);
        exit(1);
    }
    snprintf(last_message, sizeof(last_message), "%s", message);
    longjmp(fatal_jmp, 1);
}

static void test_head_outside_ram(void) {
    static u8 outside[0x1000];
    Ps1FatalHook old = ps1_set_fatal_hook(on_fatal);
    u8 *end_of_ram = ps1ram + PS1_RAM_SIZE - 0x10;       /* the 0x20-byte header does not fit */

    pc_snd_reset();
    memset(outside, 0, sizeof(outside));
    expecting = 1;
    if (setjmp(fatal_jmp) == 0) {
        SsVabOpenHeadSticky(outside, 0, 0);
        EQ(1, 0);                                        /* not reached */
    } else {
        EQ(strstr(last_message, "outside ps1ram") != NULL, 1);
    }
    if (setjmp(fatal_jmp) == 0) {
        SsVabOpenHeadSticky(end_of_ram, 0, 0);
        EQ(1, 0);
    } else {
        EQ(strstr(last_message, "outside ps1ram") != NULL, 1);
    }
    /* Fixed header fits, but program/tone/table extent crosses the end of ps1ram. */
    end_of_ram = ps1ram + PS1_RAM_SIZE - 32;
    /* PS1-layout: VAB form +0, file size +0x0C, program count +0x12, VAG count +0x16. */
    put32(end_of_ram, 0x56414270u);
    put32(end_of_ram + 12, 0x10000);
    put16(end_of_ram + 18, 3);
    put16(end_of_ram + 22, 1);
    if (setjmp(fatal_jmp) == 0) {
        SsVabOpenHeadSticky(end_of_ram, 0, 0);
        EQ(1, 0);
    } else {
        EQ(strstr(last_message, "outside ps1ram") != NULL, 1);
    }
    expecting = 0;
    ps1_set_fatal_hook(old);
}

/* ---- the replay -------------------------------------------------------------------------------------------------------------- */

/* API-return replay has no score bytes or clock. Supply explicit synthetic empty scores for opens, just as it
 * supplies synthetic VH metadata. This mode does not claim sequence-event or EOS timing comparison (S12). */
static int replay_score(u32 addr, int count, int is_sep) {
    u32 off=addr & 0x1FFFFFFFu, size;
    u8 *p;
    int i;
    if (count<1 || count>32) return 0;
    size=is_sep ? 6+17u*count : 19;
    if (off>=PS1_RAM_SIZE || size>PS1_RAM_SIZE-off ||
        (addr>=PS1_RAM_SIZE && addr-off!=PS1_KSEG0_BASE && addr-off!=PS1_KSEG1_BASE)) return 0;
    p=ps1ram+off;memset(p,0,size);memcpy(p,"pQES",4);
    if(is_sep) for(i=0;i<count;i++){
        /* PS1-layout: SEP record +6+i*17: id +0, resolution +2, tempo +4, meter +7/+8,
         * size +9, four-byte EOT +13. All omitted high bytes are zeroed above. */
        u8*r=p+6+i*17;r[1]=i;r[3]=48;r[4]=7;r[5]=0xA1;r[6]=0x20;r[7]=4;r[8]=2;r[12]=4;r[14]=255;r[15]=0x2F;
    } else {
        /* PS1-layout: SEQ version +4, resolution +8, tempo +10, meter +13/+14, four-byte EOT +15. */
        p[7]=1;p[9]=48;p[10]=7;p[11]=0xA1;p[12]=0x20;p[13]=4;p[14]=2;p[16]=255;p[17]=0x2F;
    }
    return 1;
}

/* The key masks the native side wrote (pc_spu_observe_keys): [1] inside a `tick` (the sequencer's own keys), [0] outside one (the
 * SE path's SpuSetKeyOnWithAttr, the game's SpuSetKey), so an SE key on never lands in the next tick's masks. */
static u32 replay_on[2], replay_off[2];
static int replay_in_tick;
/* the registers each voice the tick keys on holds at its key on (the tick writes the previous tick's keys first, D9 S18, so a
 * note released in the same tick no longer has a sequencer record by the tick's end) */
static PcSpuVoice replay_keyed[24];

static void replay_keys(int on, u32 mask) {
    int v;

    if (on) {
        replay_on[replay_in_tick] |= mask;
        for (v = 0; v < 24 && replay_in_tick; v++) {
            if (mask >> v & 1) {
                pc_spu_voice_regs(v, &replay_keyed[v]);
            }
        }
    } else {
        replay_off[replay_in_tick] |= mask;
    }
}

/* `load ADDR FILE OFF SIZE`: SIZE bytes from offset OFF of DIR/FILE into ps1ram at ADDR (KSEG0). FILE is a plain name. 0 or -1. */
static int replay_load(const char *dir, u32 addr, const char *file, unsigned long off, u32 size) {
    char path[1024];
    u32 at = addr & 0x1FFFFFFFu;
    FILE *f;
    int ok;

    if (!dir || strchr(file, '/') || strstr(file, "..") || at >= PS1_RAM_SIZE || size > PS1_RAM_SIZE - at ||
        (addr >= PS1_RAM_SIZE && addr - at != PS1_KSEG0_BASE && addr - at != PS1_KSEG1_BASE) ||
        snprintf(path, sizeof(path), "%s/%s", dir, file) >= (int)sizeof(path)) {
        return -1;
    }
    f = fopen(path, "rb");
    if (!f) {
        return -1;
    }
    ok = fseek(f, (long)off, SEEK_SET) == 0 && fread(ps1ram + at, 1, size, f) == size;
    fclose(f);
    return ok ? 0 : -1;
}

/* Which sequences play after a tick, as a bit per (access, sequence) pair: a change prints `play` or `eos` with the tick. */
#define PC_SND_REPLAY_ACCESSES 32
static u32 replay_playing[PC_SND_REPLAY_ACCESSES];
/* One more than the tick of each pair's first `eos` (0: none yet), for the `eos TICK ACC SEQ` expectations. */
static unsigned replay_eos_at[PC_SND_REPLAY_ACCESSES][32];
/* Each playing pair's CC99 loop rewinds so far (pc_snd_seq_rewind_count): a rise prints `rewind TICK ACC SEQ N` (D9 S21). */
static u32 replay_rewinds[PC_SND_REPLAY_ACCESSES][32];

static void replay_eos_scan(FILE *trace, unsigned tick) {
    s32 acc, seq, max = pc_snd_seq_table_max();

    for (acc = 0; acc < max && acc < PC_SND_REPLAY_ACCESSES; acc++) {
        for (seq = 0; seq < 32; seq++) {
            u32 bit = 1u << seq, now = pc_snd_seq_playing(acc, seq) ? bit : 0;

            if (now) {
                u32 n = pc_snd_seq_rewind_count(acc, seq);

                if (n > replay_rewinds[acc][seq]) {
                    fprintf(trace, "rewind %u %d %d %u\n", tick, (int)acc, (int)seq, (unsigned)n);
                }
                replay_rewinds[acc][seq] = n;    /* a new play counts from 0 again */
            }
            if (now != (replay_playing[acc] & bit)) {
                fprintf(trace, "%s %u %d %d\n", now ? "play" : "eos", tick, (int)acc, (int)seq);
                if (!now && !replay_eos_at[acc][seq]) {
                    replay_eos_at[acc][seq] = tick + 1;
                }
                replay_playing[acc] ^= bit;
            }
        }
    }
}

/* One `tick N OFF ON` line: the sequencer tick, then one tick of rendering (735 frames at 44,100 Hz), so the ADPCM end flags and the
 * envelopes end voices as they would on the SPU. The trace gets the native masks, `mismatch` when they differ from the recorded
 * ones, a `voice` line per keyed-on voice (its registers at the key on) and any change of the playing sequences. 1 on a mismatch. */
static int replay_tick(FILE *trace, unsigned tick, u32 want_off, u32 want_on) {
    static int16_t buf[2 * 735];
    int v, bad;

    replay_on[1] = replay_off[1] = 0;
    replay_in_tick = 1;
    pc_snd_seq_tick();
    replay_in_tick = 0;
    pc_spu_render(buf, 735);
    bad = replay_on[1] != want_on || replay_off[1] != want_off;
    if (bad || replay_on[1] || replay_off[1]) {
        fprintf(trace, "tick %u off %06x on %06x", tick, (unsigned)replay_off[1], (unsigned)replay_on[1]);
        if (bad) {
            fprintf(trace, " mismatch want off %06x on %06x", (unsigned)want_off, (unsigned)want_on);
        }
        fputc('\n', trace);
    }
    for (v = 0; v < 24; v++) {
        const PcSpuVoice *p = &replay_keyed[v];

        if (replay_on[1] >> v & 1) {
            fprintf(trace, "voice %u %d %x %u %04x %04x %u %u\n", tick, v, (unsigned)p->start, p->pitch, p->adsr1, p->adsr2,
                    p->vol_l, p->vol_r);
        }
    }
    replay_eos_scan(trace, tick);
    return bad;
}

/* replay(IN, OUT, DIR, TRACE): DIR (the --bank directory) or NULL; TRACE (--trace) or NULL. With DIR the scores and heads are the
 * bytes `load` lines copy in, not the synthetic ones. 0, 1 when a `tick`, `attr` or `eos` expectation differs (the trace names
 * each), 2 for a setup error. */
static int replay(const char *in_path, const char *out_path, const char *bank_dir, const char *trace_path) {
    FILE *in = fopen(in_path, "r"), *out = fopen(out_path, "wb"), *trace = trace_path ? fopen(trace_path, "wb") : NULL;
    char line[512];
    u8 *head = NULL;
    int n = 0, ticks = 0, tick_bad = 0, attrs = 0, attr_bad = 0, loaded = 0;
    u32 replay_head_size = 0;
    s32 last_vag_addr = 0;
    SpuVoiceAttrRecord next_attr = {0};
    int have_attr = 0;
    u32 want_attr_addr = 0, want_attr_start = 0, want_attr_pitch = 0;
    unsigned want_eos[64][3];
    int eos_wants = 0, eos_bad = 0;

    if (!in || !out || (trace_path && !trace)) {
        fprintf(stderr, "pc-sndtest: cannot open %s: %s\n", !in ? in_path : !out ? out_path : trace_path, strerror(errno));
        return 2;
    }
    pc_snd_reset();
    pc_spu_reset();
    memset(replay_playing, 0, sizeof(replay_playing));
    memset(replay_eos_at, 0, sizeof(replay_eos_at));
    memset(replay_rewinds, 0, sizeof(replay_rewinds));
    replay_on[0] = replay_off[0] = 0;
    pc_spu_observe_keys(replay_keys);
    while (fgets(line, sizeof(line), in)) {
        {
            unsigned addr, size, tick, want_off, want_on, mask, pitch, adsr1, adsr2, vl, vr, want_addr, start, wpitch;
            int nf;
            unsigned long off;
            char file[256];

            if (sscanf(line, "load %x %255s %lu %u", &addr, file, &off, &size) == 4) {
                if (replay_load(bank_dir, addr, file, off, size) != 0) {
                    fprintf(stderr, "pc-sndtest: cannot load %u bytes of %s at %08x (--bank %s)\n", size, file, addr,
                            bank_dir ? bank_dir : "missing");
                    return 2;
                }
                head = PS1_P(u8, addr);
                loaded++;
                continue;
            }
            /* `eos TICK ACC SEQ` (a trace's own eos line): the pair's first end must come at that tick; checked at the end. */
            if (sscanf(line, "eos %u %u %u", &tick, &mask, &want_addr) == 3) {
                if (!trace || eos_wants == 64 || mask >= PC_SND_REPLAY_ACCESSES || want_addr >= 32) {
                    fprintf(stderr, "pc-sndtest: bad eos line (needs --trace, at most 64): %s", line);
                    return 2;
                }
                want_eos[eos_wants][0] = tick;
                want_eos[eos_wants][1] = mask;
                want_eos[eos_wants][2] = want_addr;
                eos_wants++;
                continue;
            }
            if (sscanf(line, "tick %u %x %x", &tick, &want_off, &want_on) == 3) {
                if (!trace) {
                    fprintf(stderr, "pc-sndtest: a tick line needs --trace\n");
                    return 2;
                }
                tick_bad += replay_tick(trace, tick, want_off, want_on);
                ticks++;
                continue;
            }
            nf = sscanf(line, "attr %x %x %x %x %x %x %x %x %x", &mask, &want_addr, &pitch, &adsr1, &adsr2, &vl, &vr, &start,
                        &wpitch);
            if (nf >= 7 && nf <= 9) {
                /* The record SpuSetKeyOnWithAttr gets: the voice bits the library's key write showed, the game's one field mask, the
                 * address the native SsUtGetVagAddr last returned (the game passes that value on), the other fields as recorded.
                 * ADDR is the recorded SsUtGetVagAddr return; START (optional, bytes) the start register the recording saw the key
                 * on program, else ADDR rounded down to the register's unit. WANTPITCH (optional) the pitch register the
                 * recording saw, else PITCH. The capture has no copy of the game's record, so the checker passes the recorded
                 * register as both PITCH and WANTPITCH: the pitch check judges the native write path, the start check the address
                 * the native SsUtGetVagAddr gave. The programmed start and pitch must equal START and WANTPITCH. */
                memset(&next_attr, 0, sizeof(next_attr));
                next_attr.voice = mask;
                next_attr.mask = SPU_ATTR_VOL_L | SPU_ATTR_VOL_R | SPU_ATTR_PITCH | SPU_ATTR_ADDR | SPU_ATTR_ADSR1 | SPU_ATTR_ADSR2;
                next_attr.left = (s16)vl;
                next_attr.right = (s16)vr;
                next_attr.pitch = (u16)pitch;
                next_attr.addr = (u32)last_vag_addr;
                next_attr.adsr1 = (u16)adsr1;
                next_attr.adsr2 = (u16)adsr2;
                want_attr_addr = want_addr;
                want_attr_start = nf >= 8 ? start : want_addr & ~(PC_SPU_ADDR_ALIGN - 1u);
                want_attr_pitch = nf == 9 ? wpitch : pitch;
                have_attr = 1;
                continue;
            }
        }
        unsigned seq, a[4], hs, ps, vs, vagn, fsize;
        unsigned long long vagsum8;
        char fn[64];

        if (sscanf(line, "head %x %u %u %u %llu %u", &hs, &ps, &vs, &vagn, &vagsum8, &fsize) == 6) {
            u16 sizes[255];
            u32 i, total = (u32)(vagsum8 / 8), each = vagn ? total / vagn : 0, extra = vagn ? total % vagn : 0;

            if (vagn > 255 || ps == 0 || ps > 128 || (ps1_to_host(hs) < (void *)ps1ram)) {
                fprintf(stderr, "pc-sndtest: bad head line: %s", line);
                return 2;
            }
            for (i = 0; i < vagn; i++) {
                sizes[i] = (u16)(each + (i < extra ? 1 : 0));
            }
            head = ps1_to_host(hs);
            {
                u32 hsize = 0x20 + 0x800 + 0x200 * ps + 0x200, k;

                if ((uintptr_t)head < (uintptr_t)ps1ram ||
                    (uintptr_t)head - (uintptr_t)ps1ram > PS1_RAM_SIZE - hsize) {
                    fprintf(stderr, "pc-sndtest: replay head outside RAM\n");
                    return 2;
                }
                replay_head_size = hsize;
                memset(head, 0xA5, hsize);
                put32(head, 0x56414270u);
                put32(head + 0x0C, fsize);
                put16(head + 0x12, ps);
                put16(head + 0x14, 0);
                put16(head + 0x16, vs);
                for (k = 0; k < 256; k++) {
                    put16(head + hsize - 0x200 + 2 * k, k >= 1 && k <= vagn ? sizes[k - 1] : 0);
                }
            }
            continue;
        }
        {
            unsigned index, size;
            if (sscanf(line, "vag %u %u", &index, &size) == 2) {
                if (!head || !replay_head_size || index >= 256 || size > 65535) {
                    fprintf(stderr, "pc-sndtest: bad VAG size line\n");
                    return 2;
                }
                put16(head + replay_head_size - 512 + index * 2, size);
                continue;
            }
        }
        if (sscanf(line, "call %u %63s %x %x %x %x", &seq, fn, &a[0], &a[1], &a[2], &a[3]) != 6) {
            fprintf(stderr, "pc-sndtest: bad line: %s", line);
            return 2;
        }
        {
            s32 which = pc_snd_find(fn);
            int has = 1;
            s32 ret = 0;
            /* The recordings hold the record's address (arg 0), not its fields, and the library's own key writes ("from lib") are not
             * replayed: no voice is keyed here, so SpuGetKeyStatus answers 0 (acknowledged, config/pc_libsnd_acknowledged.yaml). The
             * key shadow is checked by the direct tests (test_spu_key_status). */
            SpuVoiceAttrRecord attr = {0};

            switch (which) {
            case PC_SND_SsSetReservedVoice: ret = SsSetReservedVoice((s8)a[0]); break;
            case PC_SND_SsUtSetReverbType: ret = SsUtSetReverbType((s16)a[0]); break;
            case PC_SND_SsUtKeyOffV: ret = SsUtKeyOffV((s16)a[0]); break;
            case PC_SND_SsVabOpenHeadSticky:
                ret = SsVabOpenHeadSticky(head ? PS1_P(u8, a[0]) : NULL, (s16)a[1], (s32)a[2]);
                break;
            case PC_SND_SsVabTransBodyPartly: ret = SsVabTransBodyPartly(PS1_P(u8, a[0]), (s32)a[1], (s16)a[2]); break;
            case PC_SND_SsVabTransCompleted: ret = SsVabTransCompleted((s32)a[0]); break;
            case PC_SND_SpuGetKeyStatus: ret = SpuGetKeyStatus((s32)a[0]); break;
            case PC_SND_SsUtGetVagAddr: ret = last_vag_addr = SsUtGetVagAddr((s16)a[0], (s16)a[1]); break;
            case PC_SND_SsSepOpen:
                if (!bank_dir) replay_score(a[0], (s16)a[2], 1);
                ret = SsSepOpen(a[0], (s16)a[1], (s16)a[2]);
                break;
            case PC_SND_SsIsEos: ret = SsIsEos((s16)a[0], (s16)a[1]); break;
            case PC_SND_SsSepPlay: SsSepPlay((s16)a[0], (s16)a[1], (s8)a[2], (s16)a[3]); has = 0; break;
            case PC_SND_SsSepClose: SsSepClose((s16)a[0]); has = 0; break;
            case PC_SND_SsSeqClose: SsSeqClose((s16)a[0]); has = 0; break;
            case PC_SND_SsSeqOpen:
                if (!bank_dir) replay_score(a[0], 1, 0);
                ret = SsSeqOpen(a[0], (s16)a[1]);
                break;
            case PC_SND_SsSeqPlay: SsSeqPlay((s16)a[0], (s8)a[1], (s16)a[2]); has = 0; break;
            case PC_SND_func_80070114: func_80070114((s32)a[0]); has = 0; break;
            case PC_SND__SsSndPlay_8007013c: _SsSndPlay_8007013c((s32)a[0], (s32)a[1]); has = 0; break;
            case PC_SND_SsSetMono: SsSetMono(); has = 0; break;
            case PC_SND_func_80070634: func_80070634((s32)a[0], (s32)a[1], (s32)a[2]); has = 0; break;
            case PC_SND_func_80070694: func_80070694((s32)a[0], (s32)a[1], (s32)a[2], (s32)a[3]); has = 0; break;
            case PC_SND_SsInit: SsInit(); has = 0; break;
            case PC_SND_SsSetTableSize: SsSetTableSize(NULL, (s16)a[1], (s16)a[2]); has = 0; break;
            case PC_SND_SsSetTickMode: SsSetTickMode((s32)a[0]); has = 0; break;
            case PC_SND_SsSetSerialAttr: SsSetSerialAttr((s32)a[0], (s32)a[1], (s32)a[2]); has = 0; break;
            case PC_SND_SsSetSerialVol: SsSetSerialVol((s32)a[0], (s32)a[1], (s32)a[2]); has = 0; break;
            case PC_SND_SpuSetEnv: SpuSetEnv(NULL); has = 0; break;
            case PC_SND_SsStart: SsStart(); has = 0; break;
            case PC_SND_SsSetMVol: SsSetMVol((s16)a[0], (s16)a[1]); has = 0; break;
            case PC_SND_SsSetStereo: SsSetStereo(); has = 0; break;
            case PC_SND_SsUtReverbOn: SsUtReverbOn(); has = 0; break;
            case PC_SND_SpuSetKey: SpuSetKey((s32)a[0], a[1]); has = 0; break;
            case PC_SND_func_80070974: func_80070974((s32)a[0]); has = 0; break;
            case PC_SND_SpuSetKeyOnWithAttr:
                if (have_attr) {
                    PcSpuVoiceState st;
                    PcSpuVoice reg = {0};
                    int v, bad;

                    replay_on[0] = 0;
                    SpuSetKeyOnWithAttr(&next_attr);
                    for (v = 0; v < 24 && !(next_attr.voice >> v & 1); v++) {
                    }
                    st = pc_spu_voice_state(v);
                    pc_spu_voice_regs(v, &reg);
                    bad = replay_on[0] != next_attr.voice || next_attr.addr != want_attr_addr || reg.start != want_attr_start ||
                          reg.pitch != want_attr_pitch;
                    if (trace) {
                        fprintf(trace, "attr %u on %06x addr %x start %x pitch %x adsr1 %04x adsr2 %04x vl %x vr %x current %x%s "
                                "want on %06x addr %x start %x pitch %x adsr1 %04x adsr2 %04x vl %x vr %x\n", seq,
                                (unsigned)replay_on[0], (unsigned)next_attr.addr, (unsigned)reg.start, reg.pitch, reg.adsr1,
                                reg.adsr2, reg.vol_l, reg.vol_r, (unsigned)st.current, bad ? " mismatch" : "",
                                (unsigned)next_attr.voice, want_attr_addr, want_attr_start, want_attr_pitch, next_attr.adsr1,
                                next_attr.adsr2, (u16)next_attr.left, (u16)next_attr.right);
                    }
                    attrs++;
                    attr_bad += bad;
                    have_attr = 0;
                } else {
                    SpuSetKeyOnWithAttr(&attr);
                }
                has = 0;
                break;
            case PC_SND_SsVabClose: SsVabClose((s16)a[0]); has = 0; break;
            case PC_SND_SsSetRVol: SsSetRVol((s16)a[0], (s16)a[1]); has = 0; break;
            case PC_SND_SsUtSetReverbDepth: SsUtSetReverbDepth((s16)a[0], (s16)a[1]); has = 0; break;
            default:
                fprintf(stderr, "pc-sndtest: not a sound call: %s\n", fn);
                return 2;
            }
            if (has) {
                fprintf(out, "ret %u %d\n", seq, (int)ret);
            } else {
                fprintf(out, "ret %u void\n", seq);
            }
            n++;
        }
    }
    fclose(in);
    pc_spu_observe_keys(NULL);
    if (trace) {
        int i;

        for (i = 0; i < eos_wants; i++) {
            unsigned got = replay_eos_at[want_eos[i][1]][want_eos[i][2]];
            int bad = got != want_eos[i][0] + 1;
            char at[16];

            snprintf(at, sizeof(at), got ? "%u" : "none", got - 1);
            fprintf(trace, "want eos %u %u %u native %s%s\n", want_eos[i][0], want_eos[i][1], want_eos[i][2], at,
                    bad ? " mismatch" : "");
            eos_bad += bad;
        }
        fprintf(trace, "summary calls %d loads %d ticks %d tick_mismatches %d attrs %d attr_mismatches %d eos_wants %d "
                "eos_mismatches %d\n", n, loaded, ticks, tick_bad, attrs, attr_bad, eos_wants, eos_bad);
    }
    if (fclose(out) != 0 || (trace && fclose(trace) != 0)) {
        fprintf(stderr, "pc-sndtest: cannot write %s\n", out_path);
        return 2;
    }
    printf("pc-sndtest: replayed %d calls", n);
    if (trace) {
        printf(", %d ticks (%d with other masks), %d SE key ons (%d differ), %d EOS expected (%d differ)", ticks, tick_bad, attrs,
               attr_bad, eos_wants, eos_bad);
    }
    printf("\n");
    return tick_bad || attr_bad || eos_bad ? 1 : 0;
}

/* Writes N bytes to DIR/NAME. 0 or -1. */
/* ---- the census (D9 S16) ---------------------------------------------------------------------------------------------------- */

/* `pc_sndtest --census JOIN DIR OUT` (`make pc-sndcensus`; docs/sound-d9-plan.md, S16): every VAB and SEP of the disc through the
 * native libsnd. JOIN is `tools/sound_census.py --join`: one `vab` line per bank occurrence (its archive, head and body extents, slot,
 * SPU base, programs, samples, tone records and those with an empty key range, which the library refuses), one `sep` line per
 * score occurrence (extent, physical and game-opened sequence counts, the joined bank) and one `seq` line per sequence (what one
 * play window must show: `eot` or `loop`,
 * the first rewind's hook, the end hook, the events and note ons dispatched by its end; each sequence of each score exactly once).
 * DIR holds the archives (extract/'s DAT directory, read only). No open reads past its slices: a bank's header must state exactly
 * its head and body extents, and a score must parse inside its extent, before the game's open call. Each bank is opened and
 * streamed in 0x800-byte parts as the game does; each sequence plays alone on a fresh
 * library for its linear length plus one loop: to EOT, or through the hook of its second rewind. OUT gets one line per item and the
 * totals (numbers and names only). 0 when every item gives what its line wants, 1 otherwise, 2 for a setup error. */
#define CENSUS_HEAD 0x00100000u        /* ps1ram offsets: the VH, the SEP and the padded body */
#define CENSUS_HEAD_MAX 0x10000u
#define CENSUS_SEP 0x00110000u
#define CENSUS_SEP_MAX 0x20000u
#define CENSUS_BODY 0x00140000u
#define CENSUS_BODY_MAX 0x000A0000u
#define CENSUS_PART 0x800u             /* the game's transfer part (SsVabTransBodyPartly(buffer, 0x800, id)) */
#define CENSUS_VABS 256
#define CENSUS_SEPS 128
#define CENSUS_SEQS 256

typedef struct {
    char archive[64], name[64];
    unsigned long head_off, body_off;
    u32 head, body, slot, base, programs, samples, tones, empty;
} CensusVab;
typedef struct {
    char archive[64], name[64], rule[8];
    unsigned long off;
    u32 size, count, open_count, vab;
} CensusSep;
typedef struct {
    char kind[8];
    u32 sep, n, resolution, tempo, ticks, events_linear, first, last, events, notes;
} CensusSeq;
NATIVE_ONLY(CensusVab);
NATIVE_ONLY(CensusSep);
NATIVE_ONLY(CensusSeq);

/* What the observers see of the one sequence playing: its channels' programs (to look its notes' tones up), note ons, the note ons
 * no tone of the bank covers, the matching tones (layers), the sequencer's voice key ons and whether its EOT was dispatched. */
static struct {
    int acc, seq, bank, samples, eot;
    u8 program[16];
    u32 notes, untoned, layers, key_ons;
} census_now;

static void census_event(int a, int s, u32 tick, u8 status, u8 x, u8 y) {
    PcSndTone tone;
    int i, layers = 0;

    (void)tick;
    if (a != census_now.acc || s != census_now.seq) {
        return;
    }
    if (status == 255 && x == 0x2F) {
        census_now.eot = 1;
    } else if (status >> 4 == 12) {
        census_now.program[status & 15] = x;
    } else if (status >> 4 == 9 && y) {
        census_now.notes++;
        for (i = 0; i < 16; i++) {
            layers += pc_snd_bank_tone(census_now.bank, census_now.program[status & 15], i, &tone) && x >= tone.low &&
                      x <= tone.high && tone.vag >= 1 && tone.vag <= census_now.samples;
        }
        census_now.layers += layers;
        census_now.untoned += !layers;
    }
}

static void census_keys(int on, u32 mask) {
    if (on && pc_snd_seq_in_tick()) {
        for (; mask; mask &= mask - 1) {
            census_now.key_ons++;
        }
    }
}

/* A fresh library with the game's set-up (Sound_init: SsSetTableSize(..., 4, 4); SsSetReservedVoice(15)). */
static void census_reset(void) {
    pc_snd_reset();
    pc_spu_reset();
    SsSetTableSize(NULL, 4, 4);
    SsSetReservedVoice(15);
    pc_spu_observe_keys(census_keys);
    memset(&census_now, 0, sizeof(census_now));
    census_now.acc = -1;
}

/* The extents bank V's loaded fixed header states (the library's: head 0xA20 + 0x200 per program, body its file size less the head)
 * into *head and *body (0 when the head slice is shorter than the 0x20-byte fixed header); 1 when they are exactly V's head and body
 * slices, or when the slice's fixed header is not a VAB's (the library refuses that form having read only those 0x20 bytes).
 * ps1ram keeps an earlier item's bytes past a slice (census_reset does not clear it), so a bank whose header states more than its
 * slices could otherwise open on them. */
static int census_vab_fits(const CensusVab *v, u32 *head, u32 *body) {
    const u8 *h = ps1ram + CENSUS_HEAD;
    u32 size;

    *head = *body = 0;
    if (v->head < 0x20) {
        return 0;
    }
    if (memcmp(h, "pBAV", 4) != 0) {                    /* the VAB form, +0 */
        return 1;
    }
    /* PS1-layout: VAB fixed header: the file size +0x0C (word), the program count +0x12 (halfword), little-endian. */
    size = h[0x0C] | (u32)h[0x0D] << 8 | (u32)h[0x0E] << 16 | (u32)h[0x0F] << 24;
    *head = 0xA20u + 0x200u * (h[0x12] | (u32)h[0x13] << 8);
    *body = size >= *head ? size - *head : 0;
    return *head == v->head && size >= *head && *body == v->body;
}

/* Open bank V and stream its body: 0 accepted and complete, 1 refused (an open or a part's return; *calls counts the parts),
 * 2 when DIR cannot supply its bytes, 3 when its header states other extents than its slices (census_vab_fits; not opened). */
static int census_bank(const char *dir, const CensusVab *v, int *calls) {
    u32 padded = (v->body + CENSUS_PART - 1) / CENSUS_PART * CENSUS_PART, done, head, body;
    s16 r = -2;

    *calls = 0;
    if (replay_load(dir, PS1_KSEG0_BASE + CENSUS_HEAD, v->archive, v->head_off, v->head) != 0 ||
        replay_load(dir, PS1_KSEG0_BASE + CENSUS_BODY, v->archive, v->body_off, padded) != 0) {
        return 2;
    }
    if (!census_vab_fits(v, &head, &body)) {
        return 3;
    }
    if (SsVabOpenHeadSticky(ps1ram + CENSUS_HEAD, (s16)v->slot, (s32)v->base) != (s16)v->slot) {
        return 1;
    }
    for (done = 0; r == -2 && done < padded; done += CENSUS_PART) {
        r = SsVabTransBodyPartly(ps1ram + CENSUS_BODY + done, CENSUS_PART, (s16)v->slot);
        SsVabTransCompleted(1);
        ++*calls;
    }
    return r == (s16)v->slot ? 0 : 1;
}

static u8 census_spu[CENSUS_BODY_MAX];

/* One `vab` line: the open, the part count, the tones the library resolves, the VAG addresses and SPU RAM against the body. */
static int census_vab(FILE *out, const char *dir, int index, const CensusVab *v, int *mismatch, u32 *totals) {
    PcSndTone tone;
    u32 tones = 0, bad_vag = 0, vags = 0, want_calls = (v->body + CENSUS_PART - 1) / CENSUS_PART, addr = v->base, g, head, body;
    int calls, r, p, t, spu_equal, bad;

    census_reset();
    r = census_bank(dir, v, &calls);
    if (r == 2) {
        return 2;
    }
    if (r == 3) {
        census_vab_fits(v, &head, &body);
        fprintf(out, "vab %d extents head %u/%u body %u/%u %s %s\n", index, (unsigned)v->head, (unsigned)head, (unsigned)v->body,
                (unsigned)body, v->archive, v->name);
        totals[1]++;
        (*mismatch)++;
        return 0;
    }
    if (r == 1) {
        fprintf(out, "vab %d rejected calls %d %s %s\n", index, calls, v->archive, v->name);
        totals[1]++;
        (*mismatch)++;
        return 0;
    }
    for (p = 0; p < 128; p++) {
        for (t = 0; t < 16; t++) {
            if (pc_snd_bank_tone((int)v->slot, p, t, &tone)) {
                tones++;
                bad_vag += tone.vag < 1 || tone.vag > v->samples;
            }
        }
    }
    for (g = 1; g <= v->samples; g++) {
        vags += SsUtGetVagAddr((s16)v->slot, (s16)g) == (s32)addr;
        /* PS1-layout: the VAG size table (halfwords, 8-byte units) closes the head. */
        addr += 8u * (ps1ram[CENSUS_HEAD + v->head - 0x200 + 2 * g] | ps1ram[CENSUS_HEAD + v->head - 0x200 + 2 * g + 1] << 8);
    }
    spu_equal = pc_spu_read(v->base, census_spu, v->body) == 0 && memcmp(census_spu, ps1ram + CENSUS_BODY, v->body) == 0;
    bad = (u32)calls != want_calls || tones + v->empty != v->tones || bad_vag || vags != v->samples ||
          SsUtGetVagAddr((s16)v->slot, (s16)(v->samples + 1)) != -1 || !spu_equal;
    fprintf(out, "vab %d %s calls %d/%u tones %u/%u empty %u bad_vag %u vags %u/%u spu %s %s %s\n", index, bad ? "MISMATCH" : "ok",
            calls, (unsigned)want_calls, (unsigned)tones, (unsigned)v->tones, (unsigned)v->empty, (unsigned)bad_vag, (unsigned)vags, (unsigned)v->samples,
            spu_equal ? "equal" : "differs", v->archive, v->name);
    *mismatch += bad;
    totals[0]++;
    totals[2] += tones;
    totals[3] += vags;
    return 0;
}

/* Load SEP S's bytes and open it with COUNT sequences on its bank: the access or -1 (refused); -2 when DIR cannot supply it. The
 * library's sized parser first checks the COUNT sequences inside S's own extent (SsSepOpen's bound is the rest of RAM, where an
 * earlier score's bytes stay); only a score that fits is opened through the game's call. */
static int census_sep_open(const char *dir, const CensusSep *s, u32 slot, u32 count) {
    s16 acc;

    if (replay_load(dir, PS1_KSEG0_BASE + CENSUS_SEP, s->archive, s->off, s->size) != 0) {
        return -2;
    }
    acc = pc_snd_seq_open_sized(PS1_KSEG0_BASE + CENSUS_SEP, s->size, (s16)slot, (s16)count, 1);
    if (acc < 0) {
        return -1;
    }
    SsSepClose(acc);
    return SsSepOpen(PS1_KSEG0_BASE + CENSUS_SEP, (s16)slot, (s16)count);
}

/* One `seq` line: the sequence alone on a fresh library, its bank streamed, the SEP opened with every physical sequence, then
 * SsSepPlay(acc, n, 1, 1) (the game's play of a non-repeating command) and one hook (a sequencer tick and 735 frames of SPU
 * rendering, as replay_tick) at a time until EOT, the hook of the second rewind, or two hooks past the line's end hook. */
static int census_seq(FILE *out, const char *dir, const CensusVab *v, const CensusSep *s, const CensusSeq *q, int *mismatch,
                      u32 *totals) {
    static int16_t buf[2 * 735];
    u32 first = 0, last = 0, h, rewinds = 0;
    int calls, acc, bad, playing = 1;
    const char *kind = "none";

    census_reset();
    if (census_bank(dir, v, &calls) == 2) {
        return 2;
    }
    acc = census_sep_open(dir, s, v->slot, s->count);
    if (acc == -2) {
        return 2;
    }
    census_now.acc = acc;
    census_now.seq = (int)q->n;
    census_now.bank = (int)v->slot;
    census_now.samples = (int)v->samples;
    pc_snd_seq_observe(census_event);
    if (acc >= 0) {
        SsSepPlay((s16)acc, (s16)q->n, 1, 1);
        for (h = 1; h <= q->last + 2 && playing; h++) {
            pc_snd_seq_tick();
            pc_spu_render(buf, 735);
            rewinds = pc_snd_seq_rewind_count(acc, (int)q->n);
            if (rewinds >= 1 && !first) {
                first = h;
            }
            if (rewinds >= 2 || !pc_snd_seq_playing(acc, (int)q->n)) {
                last = h;
                playing = 0;
            }
        }
        pc_snd_seq_flush();     /* the last hook's key ons reach the SPU (counted) as the next hook would write them (D9 S18) */
        kind = rewinds >= 2 ? "loop" : census_now.eot && !playing ? "eot" : "none";
    }
    bad = acc < 0 || strcmp(kind, q->kind) || first != q->first || last != q->last ||
          pc_snd_seq_event_count(acc, (int)q->n) != q->events || census_now.notes != q->notes ||
          (!strcmp(kind, "eot") && SsIsEos((s16)acc, (s16)q->n) != 0) || (!strcmp(kind, "loop") && SsIsEos((s16)acc, (s16)q->n) != 1);
    fprintf(out, "seq %u %u %s %s/%s first %u/%u end %u/%u events %u/%u notes %u/%u untoned %u layers %u key_ons %u %s\n",
            (unsigned)q->sep, (unsigned)q->n, bad ? "MISMATCH" : "ok", kind, q->kind, (unsigned)first, (unsigned)q->first,
            (unsigned)last, (unsigned)q->last, (unsigned)pc_snd_seq_event_count(acc, (int)q->n), (unsigned)q->events,
            (unsigned)census_now.notes, (unsigned)q->notes, (unsigned)census_now.untoned, (unsigned)census_now.layers,
            (unsigned)census_now.key_ons, s->name);
    *mismatch += bad;
    totals[0]++;
    totals[1] += !strcmp(kind, "eot");
    totals[2] += !strcmp(kind, "loop");
    totals[3] += pc_snd_seq_event_count(acc, (int)q->n);
    totals[4] += census_now.notes;
    totals[5] += census_now.untoned;
    totals[6] += census_now.layers;
    totals[7] += census_now.key_ons;
    totals[8] += last;
    pc_snd_seq_observe(NULL);
    return 0;
}

static int census_name_ok(const char *name) {
    return *name && !strchr(name, '/') && !strstr(name, "..");
}

static CensusVab census_vabs[CENSUS_VABS];
static CensusSep census_seps[CENSUS_SEPS];
static CensusSeq census_seqs[CENSUS_SEQS];

/* Parse JOIN; 0 or the line number of the first bad line (-1 an unreadable or empty file). */
static int census_parse(const char *path, int *nv, int *ns, int *nq) {
    FILE *f = fopen(path, "r");
    char line[512];
    int n = 0, i;

    *nv = *ns = *nq = 0;
    if (!f) {
        return -1;
    }
    while (fgets(line, sizeof(line), f)) {
        unsigned k;
        int end = 0;

        n++;
        if (n == 1) {
            if (strcmp(line, "sndcensus-join 1\n") != 0) {
                break;
            }
            continue;
        }
        if (!strncmp(line, "vab ", 4) && *nv < CENSUS_VABS) {
            CensusVab *v = &census_vabs[*nv];
            if (sscanf(line, "vab %u %63s %lu %u %lu %u %u %u %u %u %u %u %63s%n", &k, v->archive, &v->head_off, &v->head, &v->body_off,
                       &v->body, &v->slot, &v->base, &v->programs, &v->samples, &v->tones, &v->empty, v->name, &end) != 13 || line[end] != '\n' ||
                k != (unsigned)*nv || !census_name_ok(v->archive) || v->head > CENSUS_HEAD_MAX || v->body > CENSUS_BODY_MAX - CENSUS_PART ||
                v->slot >= 16 || v->samples >= 256) {
                break;
            }
            ++*nv;
        } else if (!strncmp(line, "sep ", 4) && *ns < CENSUS_SEPS) {
            CensusSep *s = &census_seps[*ns];
            if (sscanf(line, "sep %u %63s %lu %u %u %u %u %7s %63s%n", &k, s->archive, &s->off, &s->size, &s->count, &s->open_count,
                       &s->vab, s->rule, s->name, &end) != 9 || line[end] != '\n' ||
                k != (unsigned)*ns || !census_name_ok(s->archive) || s->size > CENSUS_SEP_MAX || s->vab >= (u32)*nv) {
                break;
            }
            ++*ns;
        } else if (!strncmp(line, "seq ", 4) && *nq < CENSUS_SEQS) {
            CensusSeq *q = &census_seqs[*nq];
            if (sscanf(line, "seq %u %u %u %u %u %u %7s %u %u %u %u%n", &q->sep, &q->n, &q->resolution, &q->tempo, &q->ticks,
                       &q->events_linear, q->kind, &q->first, &q->last, &q->events, &q->notes, &end) != 11 || line[end] != '\n' ||
                q->sep >= (u32)*ns || q->n >= census_seps[q->sep].count || q->last > 10000000u) {
                break;
            }
            ++*nq;
        } else {
            break;
        }
    }
    i = feof(f) && n > 0;
    fclose(f);
    return i ? 0 : n ? n : -1;
}

/* The census driver: the banks, then each score's opens (all its sequences, then the game's count after a close), then each
 * sequence's window. */
static int census(const char *join_path, const char *dir, const char *out_path) {
    FILE *out;
    int nv, ns, nq, i, j, bad_line, mismatch = 0, calls;
    u32 vt[4] = {0}, sep_ok = 0, game_ok = 0, qt[9] = {0}, counted = 0, n, times;

    bad_line = census_parse(join_path, &nv, &ns, &nq);
    for (i = 0; i < ns; i++) {
        counted += census_seps[i].count;
    }
    if (bad_line || counted != (u32)nq) {
        fprintf(stderr, "pc-sndcensus: %s: %s %d\n", join_path, bad_line < 0 ? "cannot read or empty" : "bad join list at line",
                bad_line > 0 ? bad_line : 0);
        return 2;
    }
    /* Every sequence of every score exactly once (at most CENSUS_SEQS x CENSUS_SEQS steps: counted == nq): a duplicate line, and
     * so a missing one, is a malformed list, not a sequence played twice. */
    for (i = 0; i < ns; i++) {
        for (n = 0; n < census_seps[i].count; n++) {
            for (j = 0, times = 0; j < nq; j++) {
                times += census_seqs[j].sep == (u32)i && census_seqs[j].n == n;
            }
            if (times != 1) {
                fprintf(stderr, "pc-sndcensus: %s: sequence %d %u listed %u times (each once)\n", join_path, i, (unsigned)n,
                        (unsigned)times);
                return 2;
            }
        }
    }
    out = fopen(out_path, "wb");
    if (!out) {
        fprintf(stderr, "pc-sndcensus: cannot open %s: %s\n", out_path, strerror(errno));
        return 2;
    }
    for (i = 0; i < nv; i++) {
        if (census_vab(out, dir, i, &census_vabs[i], &mismatch, vt) == 2) {
            goto setup;
        }
    }
    for (i = 0; i < ns; i++) {
        const CensusSep *s = &census_seps[i];
        const CensusVab *v = &census_vabs[s->vab];
        int acc, game = -1, bad;

        census_reset();
        if (census_bank(dir, v, &calls) == 2 || (acc = census_sep_open(dir, s, v->slot, s->count)) == -2) {
            goto setup;
        }
        if (acc >= 0) {
            SsSepClose((s16)acc);
            game = census_sep_open(dir, s, v->slot, s->open_count);
        }
        bad = acc != 0 || game != 0;
        fprintf(out, "sep %d %s open %d game_open %d sequences %u game_count %u bank %u %s %s %s\n", i, bad ? "MISMATCH" : "ok",
                acc, game, (unsigned)s->count, (unsigned)s->open_count, (unsigned)s->vab, s->rule, v->name, s->name);
        mismatch += bad;
        sep_ok += acc == 0;
        game_ok += game == 0;
    }
    for (i = 0; i < nq; i++) {
        const CensusSeq *q = &census_seqs[i];
        const CensusSep *s = &census_seps[q->sep];

        if (census_seq(out, dir, &census_vabs[s->vab], s, q, &mismatch, qt) == 2) {
            goto setup;
        }
    }
    fprintf(out, "census vabs %d accepted %u rejected %u tones %u vags %u seps %d accepted %u game_opens %u sequences %u eot %u "
            "loop %u events %u notes %u untoned %u layers %u key_ons %u hooks %u mismatches %d\n", nv, (unsigned)vt[0],
            (unsigned)vt[1], (unsigned)vt[2], (unsigned)vt[3], ns, (unsigned)sep_ok, (unsigned)game_ok, (unsigned)qt[0],
            (unsigned)qt[1], (unsigned)qt[2], (unsigned)qt[3], (unsigned)qt[4], (unsigned)qt[5], (unsigned)qt[6],
            (unsigned)qt[7], (unsigned)qt[8], mismatch);
    if (fclose(out) != 0) {
        fprintf(stderr, "pc-sndcensus: cannot write %s\n", out_path);
        return 2;
    }
    census_reset();
    pc_spu_observe_keys(NULL);
    printf("pc-sndcensus: %s (%u of %d VAB opens, %u of %d SEP opens (%u at the game's count), %u sequences: %u to EOT, %u loops "
           "rewound once and replayed; %d mismatches)\n", mismatch ? "FAIL" : "PASS", (unsigned)vt[0], nv, (unsigned)sep_ok, ns,
           (unsigned)game_ok, (unsigned)qt[0], (unsigned)qt[1], (unsigned)qt[2], mismatch);
    return mismatch ? 1 : 0;
setup:
    fclose(out);
    census_reset();
    pc_spu_observe_keys(NULL);
    fprintf(stderr, "pc-sndcensus: cannot read an archive slice from %s\n", dir);
    return 2;
}

static int syn_write(const char *dir, const char *name, const void *data, size_t n) {
    char path[1024];
    FILE *f;
    int ok;

    snprintf(path, sizeof(path), "%s/%s", dir, name);
    f = fopen(path, "wb");
    if (!f) {
        return -1;
    }
    ok = fwrite(data, 1, n, f) == n;
    return fclose(f) == 0 && ok ? 0 : -1;
}

/* Reads up to N-1 bytes of DIR/NAME as a string ("" when missing). */
static void syn_read(const char *dir, const char *name, char *buf, size_t n) {
    char path[1024];
    FILE *f;
    size_t got = 0;

    snprintf(path, sizeof(path), "%s/%s", dir, name);
    f = fopen(path, "rb");
    if (f) {
        got = fread(buf, 1, n - 1, f);
        fclose(f);
    }
    buf[got] = '\0';
}

/* Standalone runs use the managed root too. The normal and sanitized suite
 * runners supply an owned directory to cover termination as well as test exit. */
static int make_scratch(char *dir, size_t size, const char *name) {
    const char *root = getenv("MML_TMPDIR");
    const char *suffix = "";
    size_t len;
    size_t i;
    int n;

    if (!root || !*root) {
        root = getenv("HOME");
        if (!root || !*root) {
            errno = ENOENT;
            return -1;
        }
        suffix = "/.cache/mml-tmp";
    }
    n = snprintf(dir, size, "%s%s", root, suffix);
    if (n < 0 || (size_t)n >= size) {
        errno = ENAMETOOLONG;
        return -1;
    }
    len = (size_t)n;
    for (i = 1; ; i++) {
        char end = dir[i];
        if (end == '/' || end == '\0') {
            dir[i] = '\0';
            if (mkdir(dir, 0700) && errno != EEXIST) {
                return -1;
            }
            dir[i] = end;
            if (!end) {
                break;
            }
        }
    }
    n = snprintf(dir + len, size - len, "/%s.XXXXXX", name);
    if (n < 0 || (size_t)n >= size - len) {
        errno = ENAMETOOLONG;
        return -1;
    }
#ifdef _WIN32
    return _mktemp_s(dir, size) == 0 && mkdir(dir, 0700) == 0 ? 0 : -1;
#else
    return mkdtemp(dir) ? 0 : -1;
#endif
}

/* The S12 replay on a built-in bank and score: one program with one tone (VAG 1, 8 bytes) and a one-record SEP that keys on note 60
 * at delta 0, keys it off 2 ticks later and ends 2 ticks after that. Natively the note is dispatched in tick 1, its key off in tick
 * 2 and the end in tick 4, and each tick's keys reach the SPU at the start of the next (D9 S18, Rule T): voice 0 on in tick 2, off
 * in tick 3, and off again in tick 5, the voices the score keyed (rule K, docs/sound-d9-alloc.md). The script records that end mask,
 * records tick 3 without the key off and expects the end once in tick 4 and once in tick 5, so the trace must count one tick
 * mismatch and one EOS mismatch and the replay must return 1; the `ret` lines must keep the script's call order. */
static void test_replay_synthetic(void) {
    /* PS1-layout: VH as in seqtest.c with one program block (tones +0x820, VAG sizes +0xA20, head 0xC20); SEP record +6. */
    static const u8 events[] = {0, 0x90, 60, 127, 2, 60, 0, 2, 0xFF, 0x2F, 0};
    static u8 vh[0xC20];
    u8 sep[6 + 13 + sizeof(events)], *r = sep + 6, *t = vh + 0x820;
    static const char script[] =
        "load 80100000 vh 0 3104\n"
        "call 1 SsVabOpenHeadSticky 80100000 0 2000 0\n"
        "call 2 SsSetTableSize 0 4 4 0\n"
        "call 3 SsSetReservedVoice 3 0 0 0\n"
        "load 80150000 sep 0 30\n"
        "call 4 SsSepOpen 80150000 0 1 0\n"
        "call 5 SsIsEos 0 0 0 0\n"
        "call 6 SsSepPlay 0 0 1 1\n"
        "call 7 SsIsEos 0 0 0 0\n"
        "tick 1 0 0\n"
        "call 9 SsIsEos 0 0 0 0\n"
        "tick 2 0 1\n"
        "call 8 SsIsEos 0 0 0 0\n"
        "tick 3 0 0\n"
        "tick 4 0 0\n"
        "call 10 SsIsEos 0 0 0 0\n"
        "tick 5 1 0\n"
        "eos 4 0 0\n"
        "eos 5 0 0\n";
    static const char want_out[] = "ret 1 0\nret 2 void\nret 3 3\nret 4 0\nret 5 0\nret 6 void\nret 7 1\nret 9 1\nret 8 1\n"
                                   "ret 10 0\n";
    char dir[512], out[1024], trace[2048];
    size_t i;

    if (make_scratch(dir, sizeof(dir), "pc_sndtest")) {
        EQ(errno, 0);
        return;
    }
    memset(vh, 0, sizeof(vh));
    memcpy(vh, "pBAV", 4);
    put32(vh + 12, sizeof(vh) + 64);
    put16(vh + 18, 1);
    put16(vh + 22, 1);
    vh[24] = 127;
    vh[25] = 64;
    vh[0x20] = 1;
    vh[0x21] = 127;
    vh[0x24] = 64;
    t[2] = 127;
    t[3] = 64;
    t[4] = 60;
    t[7] = 127;
    t[12] = 2;
    t[13] = 12;
    put16(t + 22, 1);
    put16(vh + 0xA20 + 2, 8);
    memcpy(sep, "pQES\0\0", 6);
    memset(r, 0, 13);
    r[3] = 60;                                           /* resolution, big-endian */
    r[4] = 1000000 >> 16;                                /* tempo, 3 bytes big-endian */
    r[5] = 1000000 >> 8 & 0xFF;
    r[6] = 1000000 & 0xFF;
    r[7] = 4;
    r[8] = 2;
    r[12] = sizeof(events);                              /* size, 4 bytes big-endian */
    memcpy(r + 13, events, sizeof(events));
    EQ(sizeof(sep), 30);
    EQ(syn_write(dir, "vh", vh, sizeof(vh)), 0);
    EQ(syn_write(dir, "sep", sep, sizeof(sep)), 0);
    EQ(syn_write(dir, "in", script, sizeof(script) - 1), 0);
    {
        char in_path[1024], out_path[1024], trace_path[1024];

        snprintf(in_path, sizeof(in_path), "%s/in", dir);
        snprintf(out_path, sizeof(out_path), "%s/out", dir);
        snprintf(trace_path, sizeof(trace_path), "%s/trace", dir);
        EQ(replay(in_path, out_path, dir, trace_path), 1);
    }
    syn_read(dir, "out", out, sizeof(out));
    syn_read(dir, "trace", trace, sizeof(trace));
    EQ(strcmp(out, want_out), 0);                        /* call order kept, the IsEos values follow the ticks */
    EQ(strstr(trace, "tick 2 off 000000 on 000001\n") != NULL, 1);
    EQ(strstr(trace, "tick 3 off 000001 on 000000 mismatch want off 000000 on 000000\n") != NULL, 1);
    EQ(strstr(trace, "tick 5 off 000001 on 000000\n") != NULL, 1);   /* rule K: the end keys off the voices the score keyed */
    EQ(strstr(trace, "eos 4 0 0\n") != NULL, 1);
    EQ(strstr(trace, "want eos 4 0 0 native 4\n") != NULL, 1);
    EQ(strstr(trace, "want eos 5 0 0 native 4 mismatch\n") != NULL, 1);
    EQ(strstr(trace, "ticks 5 tick_mismatches 1 ") != NULL, 1);
    EQ(strstr(trace, "eos_wants 2 eos_mismatches 1\n") != NULL, 1);
    for (i = 0; i < 5; i++) {
        static const char *const names[] = {"vh", "sep", "in", "out", "trace"};
        char path[1024];

        snprintf(path, sizeof(path), "%s/%s", dir, names[i]);
        EQ(unlink(path), 0);
    }
    EQ(rmdir(dir), 0);
}

/* The census on a built-in archive `arc` (0x3000 bytes): a VH at 0 (one program, tone 0 for key 60 only, tone 1 with the empty key
 * range 1..0; VAG 1 of 16 bytes), its body at 0x1000 and at 0x1800 a SEP of three sequences at resolution 60 and tempo 1,000,000
 * (one score tick per hook): 0 keys 60 on and off and ends at tick 4 (EOT at hook 4, 3 events, 1 note); 1 opens an infinite loop
 * (CC99 20, CC6 127) before its note and closes it (CC99 30) at tick 4, so it rewinds at hook 4 and again at hook 8, each rewind's
 * zero-delta note on in the same hook (9 events, 3 notes); 2 opens the loop on channel 2 but sets the count on channel 0 (as
 * m_tw01b.sep sequence 1 does), so channel 0's CC99 30 does not rewind and it ends at hook 4, and its key 61 has no tone. The
 * numbers are hand-derived from the bytes; tests/test_sound_census.py derives the same windows from the same bytes in Python. */
static void test_census_synthetic(void) {
    static const u8 seq0[] = {0, 0x90, 60, 127, 2, 60, 0, 2, 0xFF, 0x2F, 0};
    static const u8 seq1[] = {0, 0xB0, 99, 20, 0, 6, 127, 0, 0x90, 60, 127, 2, 60, 0, 2, 0xB0, 99, 30, 0, 0xFF, 0x2F, 0};
    static const u8 seq2[] = {0, 0xB2, 99, 20, 0, 0xB0, 6, 127, 0, 0x90, 61, 127, 2, 0xB0, 99, 30, 2, 0xFF, 0x2F, 0};
    static const u8 *const seqs[] = {seq0, seq1, seq2};
    static const size_t lens[] = {sizeof(seq0), sizeof(seq1), sizeof(seq2)};
    static u8 arc[0x3000];
    static const char good[] =
        "sndcensus-join 1\n"
        "vab 0 arc 0 3104 4096 16 0 8192 1 1 2 1 syn.vab\n"
        "sep 0 arc 6144 98 3 1 0 stem syn.sep\n"
        "seq 0 0 60 1000000 4 3 eot 0 4 3 1\n"
        "seq 0 1 60 1000000 4 6 loop 4 8 9 3\n"
        "seq 0 2 60 1000000 4 5 eot 0 4 5 1\n";
    static const char two_seps[] =
        "sndcensus-join 1\n"
        "vab 0 arc 0 3104 4096 16 0 8192 1 1 2 1 syn.vab\n"
        "sep 0 arc 6144 98 3 1 0 stem syn.sep\n"
        "sep 1 arc 6144 98 3 1 0 stem syn2.sep\n"
        "seq 0 0 60 1000000 4 3 eot 0 4 3 1\n"
        "seq 0 1 60 1000000 4 6 loop 4 8 9 3\n"
        "seq 0 2 60 1000000 4 5 eot 0 4 5 1\n"
        "seq 1 0 60 1000000 4 3 eot 0 4 3 1\n"
        "seq 1 1 60 1000000 4 6 loop 4 8 9 3\n"
        "seq 1 2 60 1000000 4 5 eot 0 4 5 1\n";
    static const char *const want[] = {
        "vab 0 ok calls 1/1 tones 1/2 empty 1 bad_vag 0 vags 1/1 spu equal arc syn.vab\n",
        "sep 0 ok open 0 game_open 0 sequences 3 game_count 1 bank 0 stem syn.vab syn.sep\n",
        "seq 0 0 ok eot/eot first 0/0 end 4/4 events 3/3 notes 1/1 untoned 0 layers 1 key_ons 1 syn.sep\n",
        "seq 0 1 ok loop/loop first 4/4 end 8/8 events 9/9 notes 3/3 untoned 0 layers 3 key_ons 3 syn.sep\n",
        "seq 0 2 ok eot/eot first 0/0 end 4/4 events 5/5 notes 1/1 untoned 1 layers 0 key_ons 0 syn.sep\n",
        "census vabs 1 accepted 1 rejected 0 tones 1 vags 1 seps 1 accepted 1 game_opens 1 sequences 3 eot 2 loop 1 events 17 "
        "notes 5 untoned 1 layers 4 key_ons 4 hooks 16 mismatches 0\n"};
    char dir[512], join[1024], out[1024], text[4096], bad[1024];
    u8 *vh = arc, *t = arc + 0x820, *sep = arc + 0x1800, *r;
    size_t i;

    if (make_scratch(dir, sizeof(dir), "pc_sndcensus")) {
        EQ(errno, 0);
        return;
    }
    /* PS1-layout: VH as in test_replay_synthetic (head 0xC20) with two tone records; SEP records +6, 13-byte headers. */
    memset(arc, 0, sizeof(arc));
    memcpy(vh, "pBAV", 4);
    put32(vh + 12, 0xC20 + 16);
    put16(vh + 18, 1);
    put16(vh + 22, 1);
    vh[24] = 127;
    vh[25] = 64;
    vh[0x20] = 2;
    vh[0x21] = 127;
    vh[0x24] = 64;
    t[2] = 127;
    t[3] = 64;
    t[4] = 60;
    t[6] = 60;
    t[7] = 60;
    put16(t + 22, 1);
    t[32 + 4] = 60;
    t[32 + 6] = 1;                                       /* tone 1: key range 1..0, empty */
    put16(t + 32 + 22, 1);
    put16(vh + 0xA20 + 2, 2);                            /* VAG 1: 16 bytes */
    for (i = 0; i < 16; i++) {
        arc[0x1000 + i] = (u8)(i == 1 ? 3 : 0x11 * i);   /* one ADPCM block, end + repeat flags */
    }
    memcpy(sep, "pQES\0\0", 6);
    r = sep + 6;
    for (i = 0; i < 3; i++) {
        r[1] = (u8)i;
        r[3] = 60;
        r[4] = 1000000 >> 16;
        r[5] = 1000000 >> 8 & 0xFF;
        r[6] = 1000000 & 0xFF;
        r[7] = 4;
        r[8] = 2;
        r[12] = (u8)lens[i];
        memcpy(r + 13, seqs[i], lens[i]);
        r += 13 + lens[i];
    }
    EQ(r - sep, 98);
    EQ(syn_write(dir, "arc", arc, sizeof(arc)), 0);
    snprintf(join, sizeof(join), "%s/join", dir);
    snprintf(out, sizeof(out), "%s/out", dir);

    EQ(syn_write(dir, "join", good, sizeof(good) - 1), 0);          /* every item as its line wants */
    EQ(census(join, dir, out), 0);
    syn_read(dir, "out", text, sizeof(text));
    for (i = 0; i < sizeof(want) / sizeof(want[0]); i++) {
        EQ(strstr(text, want[i]) != NULL, 1);
    }
    /* Truncated slices after the valid run: RAM past each slice still holds that run's bytes, on which the game's open alone would
     * succeed (checked below); the census refuses each from its own extents. */
    snprintf(bad, sizeof(bad), "%.*s3072%s", (int)(strstr(good, "3104") - good), good, strstr(good, "3104") + 4);
    EQ(syn_write(dir, "join", bad, strlen(bad)), 0);                /* a head slice 0x20 short of the header's 0xC20 */
    EQ(census(join, dir, out), 1);
    syn_read(dir, "out", text, sizeof(text));
    EQ(strstr(text, "vab 0 extents head 3072/3104 body 16/16 arc syn.vab\n") != NULL, 1);
    EQ(strstr(text, "accepted 0 rejected 1 ") != NULL, 1);
    EQ(memcmp(ps1ram + CENSUS_HEAD, arc, 0xC20), 0);                /* the retained tail completes the head */
    EQ(SsVabOpenHeadSticky(ps1ram + CENSUS_HEAD, 0, 8192), 0);
    census_reset();
    snprintf(bad, sizeof(bad), "%.*s4096 8 %s", (int)(strstr(good, "4096 16 ") - good), good, strstr(good, "4096 16 ") + 8);
    EQ(syn_write(dir, "join", bad, strlen(bad)), 0);                /* a body slice of 8 bytes, the header's 16 */
    EQ(census(join, dir, out), 1);
    syn_read(dir, "out", text, sizeof(text));
    EQ(strstr(text, "vab 0 extents head 3104/3104 body 8/16 arc syn.vab\n") != NULL, 1);
    snprintf(bad, sizeof(bad), "%.*s97%s", (int)(strstr(good, "98") - good), good, strstr(good, "98") + 2);
    EQ(syn_write(dir, "join", bad, strlen(bad)), 0);                /* a SEP slice one byte short: sequence 2's EOT ends past it */
    EQ(census(join, dir, out), 1);
    syn_read(dir, "out", text, sizeof(text));
    EQ(strstr(text, "sep 0 MISMATCH open -1 game_open -1 ") != NULL, 1);
    EQ(strstr(text, "seps 1 accepted 0 game_opens 0 ") != NULL, 1);
    EQ(memcmp(ps1ram + CENSUS_SEP, sep, 98), 0);                    /* the retained byte completes the score */
    EQ(SsSepOpen(PS1_KSEG0_BASE + CENSUS_SEP, 0, 3), 0);
    census_reset();
    EQ(syn_write(dir, "join", two_seps, sizeof(two_seps) - 1), 0);  /* two scores, every sequence of each once */
    EQ(census(join, dir, out), 0);
    snprintf(bad, sizeof(bad), "%.*sseq 0 0 60 1000000 4 3 eot 0 4 3 1\n", (int)(strstr(good, "seq 0 2") - good), good);
    EQ(syn_write(dir, "join", bad, strlen(bad)), 0);                /* sequence 0 twice, 2 never: same line count, refused */
    EQ(census(join, dir, out), 2);
    snprintf(bad, sizeof(bad), "%.*sseq 1 0 60 1000000 4 3 eot 0 4 3 1\n%s", (int)(strstr(two_seps, "seq 0 2") - two_seps),
             two_seps, strstr(two_seps, "seq 1 0"));
    EQ(syn_write(dir, "join", bad, strlen(bad)), 0);                /* score 0 misses sequence 2, score 1 lists 0 twice */
    EQ(census(join, dir, out), 2);
    snprintf(bad, sizeof(bad), "%.*svab 1 arc 6144 3104 4096 16 1 8192 1 1 2 1 bad.vab\n%s", (int)(strstr(good, "sep 0") - good),
             good, strstr(good, "sep 0"));                                /* a head that is not a VAB: refused, counted */
    EQ(strncmp(bad, "sndcensus-join 1\nvab 0 ", 23), 0);
    EQ(syn_write(dir, "join", bad, strlen(bad)), 0);
    EQ(census(join, dir, out), 1);
    syn_read(dir, "out", text, sizeof(text));
    EQ(strstr(text, "vab 1 rejected calls 0 arc bad.vab\n") != NULL, 1);
    EQ(strstr(text, "accepted 1 rejected 1 ") != NULL, 1);
    snprintf(bad, sizeof(bad), "%.*s9 9 3\n%s", (int)(strstr(good, "8 9 3\n") - good), good,
             strstr(good, "seq 0 2"));                              /* a window that ends a hook later than the native one */
    EQ(syn_write(dir, "join", bad, strlen(bad)), 0);
    EQ(census(join, dir, out), 1);
    syn_read(dir, "out", text, sizeof(text));
    EQ(strstr(text, "seq 0 1 MISMATCH loop/loop first 4/4 end 8/9 ") != NULL, 1);
    EQ(strstr(text, "mismatches 1\n") != NULL, 1);
    snprintf(bad, sizeof(bad), "%.*s3 1 syn.vab\n%s", (int)(strstr(good, "2 1 syn.vab") - good), good,
             strstr(good, "sep 0"));                                /* a bank whose tone records the library does not resolve */
    EQ(syn_write(dir, "join", bad, strlen(bad)), 0);
    EQ(census(join, dir, out), 1);
    syn_read(dir, "out", text, sizeof(text));
    EQ(strstr(text, "vab 0 MISMATCH calls 1/1 tones 1/3 empty 1 ") != NULL, 1);
    {
        static const char *const broken[] = {
            "sndcensus-join 2\n",                                   /* another format */
            "sndcensus-join 1\nvab 0 ../arc 0 3104 4096 16 0 8192 1 1 2 1 syn.vab\n",   /* a name with a path */
            "sndcensus-join 1\nvab 0 nope 0 3104 4096 16 0 8192 1 1 2 1 syn.vab\n",     /* no such archive */
            "sndcensus-join 1\nvab 0 arc 0 3104 4096 16 0 8192 1 1 2 1 syn.vab\nsep 0 arc 6144 98 3 1 0 stem syn.sep\n",
            "",                                                     /* empty */
            "sndcensus-join 1\nvab 0 arc 0 3104 4096 16 0 8192 1 1 2 1 syn.vab junk\n",   /* more fields than the format */
        };
        for (i = 0; i < sizeof(broken) / sizeof(broken[0]); i++) {
            EQ(syn_write(dir, "join", broken[i], strlen(broken[i])), 0);
            EQ(census(join, dir, out), 2);                          /* the fourth: 3 sequences declared, none listed */
        }
    }
    for (i = 0; i < 3; i++) {
        static const char *const names[] = {"arc", "join", "out"};
        char path[1024];

        snprintf(path, sizeof(path), "%s/%s", dir, names[i]);
        EQ(unlink(path), 0);
    }
    EQ(rmdir(dir), 0);
}

int main(int argc, char *argv[]) {
#ifdef _WIN32
    if (argc == 3 && strcmp(argv[1], "--test-child") == 0) {
        pc_test_child_init();
        return pc_sndtest_child(argv[2]);
    }
#endif
    if (argc >= 4 && strcmp(argv[1], "--replay") == 0) {
        const char *bank = NULL, *trace = NULL;
        int i;

        for (i = 4; i + 1 < argc; i += 2) {
            if (strcmp(argv[i], "--bank") == 0) {
                bank = argv[i + 1];
            } else if (strcmp(argv[i], "--trace") == 0) {
                trace = argv[i + 1];
            } else {
                break;
            }
        }
        if (i == argc) {
            return replay(argv[2], argv[3], bank, trace);
        }
    }
    if (argc == 5 && strcmp(argv[1], "--census") == 0) {
        return census(argv[2], argv[3], argv[4]);
    }
    if (argc != 1) {
        fprintf(stderr, "usage: pc_sndtest [--replay IN OUT [--bank DIR] [--trace FILE] | --census JOIN DIR OUT]\n");
        return 2;
    }
    test_transfer_counts();
    test_interleaved_ids();
    test_other_sizes();
    test_rejects();
    test_head_untouched();
    test_vab_ram();
    test_reverb_tone_mode();
    test_reverb_registers_r1();
    test_vab_bounds();
    test_seven_banks();
    test_simple_returns_and_records();
    test_spu_se_path();
    test_spu_field_mask();
    test_spu_pitch();
    test_spu_key_status();
    test_spu_volumes();
    test_names();
    pc_sndtest_sequences();
    test_head_outside_ram();
    test_replay_synthetic();
    test_census_synthetic();
    if (n_failed) {
        printf("pc-sndtest: FAIL (%d of %d checks)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-sndtest: PASS (%d checks)\n", n_checks);
    return 0;
}
