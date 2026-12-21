/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and masks derived by hand from the asm. */
/* Equivalence test of `St03_step_idle` (FUNCTIONAL until m7-dualland1, MATCHING since) of the st03 overlay (src/ovl/st03/forest_dialog_lead.c; the C symbol of the PC build is st03__St03_step_idle; m7-card-t9m).
 * The asm (St03_step_idle.s of the matching build's split), step by step, with R the record in a0:
 *   - v0 = lbu R+0x0A [the state byte]; if v0 != 0 return (the `bnez` skips the two stores);
 *   - in the delay slot of that `bnez`, v0 = v0 + 1 (always executed, so on the taken path it is 1); then sb v0, R+0x0A (the byte becomes 1) and sb zero, R+0xAC.
 * Nothing else is read or written: no call, no global, no scratchpad. So: with the state byte 0 the byte becomes 1 and the byte at +0xAC becomes 0; with any other state byte the whole
 * 2 MiB of `ps1ram` and the scratchpad are unchanged.
 *
 * Fixtures: a 0x100-byte record at O_REC full of sentinel bytes (never 0 at +0x0A or +0xAC unless the case sets them), the 2 MiB image and the scratchpad filled with a pattern. The function
 * under test is the real compiled C. Cases: **every state byte 0..255** with three values of the byte at +0xAC (0x00, 0x5C, 0xFF); the record at two places (O_REC, and O_REC + 4: both word-aligned;
 * a `StgRec *` at an odd address is undefined behaviour that the sanitizer build rejects (the asm's byte accesses would not care, but the C type does)); each expected image is built by hand from the description above (a copy of the start image with the two bytes changed when the state byte is 0, else the
 * start image), not by calling the C. A literal row table (predetermined state/+0xAC pairs with the two bytes written by hand) is checked against the same expectation.
 *
 * Controls: (a) the model is run on the same cases by an independent register-level transcription of the asm (`model()`); the C, the model and the by-hand image must agree; (b) flawed
 * models that each must be told apart from the real one by at least one case: the byte set to 2, the byte left unchanged, +0xAC left alone, +0xAC set to 1, the stores done when the byte is
 * not 0, the byte at +0xAB or +0xAD cleared instead, the byte at +0x0B set instead; (c) stray stores (a RAM byte, a scratchpad byte, a byte of the record next to the two) applied after a
 * run must each be rejected by the image check, and the undone image accepted. Hand mutations of the C under test that this test fails are listed in the commit that added it. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void st03__St03_step_idle(StgRec *rec);

#define O_REC 0x00124000u /* the record: the state byte at +0x0A, the byte at +0xAC */
#define REC_LEN 0x100u
#define O_STATE 0x0Au
#define O_F_AC 0xACu

static u8 keep_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static u8 want_ram[PS1_RAM_SIZE];

/* the asm on a register copy: returns the new values of the two bytes through the pointers, 1 when it stores */
static int model(u8 state, u8 *new_state, u8 *new_ac) {
    u32 v0 = state; /* lbu v0, 0xA(a0) */
    u32 delay;

    delay = v0 + 1; /* the bnez delay slot: addiu v0, v0, 1, executed on both paths */
    if (v0 != 0)
        return 0;
    *new_state = (u8)delay; /* sb v0, 0xA(a0) */
    *new_ac = 0;            /* sb zero, 0xAC(a0) */
    return 1;
}

typedef struct {
    const char *name;
    u8 state, ac;
    int stores;     /* 1: the two bytes change */
    u8 new_state, new_ac;
} Row;

/* written by hand from the description in the header, not from the model */
static const Row rows[] = {
    {"state 0, ac 0", 0x00, 0x00, 1, 0x01, 0x00},
    {"state 0, ac 0x5C", 0x00, 0x5C, 1, 0x01, 0x00},
    {"state 0, ac 0xFF", 0x00, 0xFF, 1, 0x01, 0x00},
    {"state 1, ac 0x5C", 0x01, 0x5C, 0, 0x01, 0x5C},
    {"state 2, ac 0xFF", 0x02, 0xFF, 0, 0x02, 0xFF},
    {"state 0x80, ac 0", 0x80, 0x00, 0, 0x80, 0x00},
    {"state 0xFF, ac 0x5C", 0xFF, 0x5C, 0, 0xFF, 0x5C},
};

static void fill_images(void) {
    u32 k;

    for (k = 0; k < PS1_RAM_SIZE; k++)
        ps1ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (k = 0; k < PS1_SCRATCH_SIZE; k++)
        g_scratch[k] = (u8)(k * 29u + 3u);
}

/* sets the record: sentinels everywhere (the bytes at +0x0A and +0xAC excepted), then the case's two bytes */
static void setup(u32 base, u8 state, u8 ac) {
    u32 k;

    fill_images();
    for (k = 0; k < REC_LEN; k++)
        ps1ram[base + k] = (u8)(0xA5u ^ (k * 7u) ^ 0x10u);
    ps1ram[base + O_STATE] = state;
    ps1ram[base + O_F_AC] = ac;
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(want_ram, ps1ram, PS1_RAM_SIZE);
}

/* the images after the call equal the expectation built by hand: the start image with the two bytes changed (when state is 0), the scratchpad as it was */
static int image_ok(void) {
    return memcmp(ps1ram, want_ram, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, keep_scr, PS1_SCRATCH_SIZE) == 0;
}

static void report(const char *what, u32 base, u8 state, u8 ac) {
    u32 k;

    fprintf(stderr, "st03 St03_step_idle(%s) base 0x%X state 0x%02X ac 0x%02X: image differs\n", what, (unsigned)base, state, ac);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        if (ps1ram[k] != want_ram[k]) {
            fprintf(stderr, "  ram byte 0x%X: got 0x%02X want 0x%02X\n", (unsigned)k, ps1ram[k], want_ram[k]);
            break;
        }
}

static int run_case(const char *what, u32 base, u8 state, u8 ac, int stores, u8 new_state, u8 new_ac) {
    int ok;
    u8 ms = state, mac = ac;
    int mst = model(state, &ms, &mac);

    setup(base, state, ac);
    if (stores) {
        want_ram[base + O_STATE] = new_state;
        want_ram[base + O_F_AC] = new_ac;
    }
    st03__St03_step_idle((StgRec *)(ps1ram + base));
    ok = image_ok() && mst == stores && (!stores || (ms == new_state && mac == new_ac));
    if (!ok)
        report(what, base, state, ac);
    FT_CHECK(ok);
    return ok;
}

/* a flawed model: which of the seven faults it has; returns the (state, ac) bytes it would leave at the two offsets and whether it touched anything else (the by-hand image stays the judge) */
enum { F_SET2, F_NOSTATE, F_NOAC, F_AC1, F_ALWAYS, F_AB, F_AD, F_0B, F_COUNT };

static void flawed(int f, u8 state, u8 ac, u8 *os, u8 *oac, u8 *oab, u8 *oad, u8 *o0b) {
    *os = state;
    *oac = ac;
    if (f == F_ALWAYS || state == 0) {
        switch (f) {
        case F_SET2: *os = 2; *oac = 0; break;
        case F_NOSTATE: *oac = 0; break;
        case F_NOAC: *os = 1; break;
        case F_AC1: *os = 1; *oac = 1; break;
        case F_ALWAYS: *os = 1; *oac = 0; break;
        case F_AB: *os = 1; *oab = 0; break;
        case F_AD: *os = 1; *oad = 0; break;
        case F_0B: *o0b = 1; *oac = 0; break;
        default: break;
        }
    }
}

void functest_st03_St03_step_idle(void) {
    static u8 entry_ram[PS1_RAM_SIZE], entry_scr[PS1_SCRATCH_SIZE];
    static const u8 acs[3] = {0x00, 0x5C, 0xFF};
    static const u32 bases[2] = {O_REC, O_REC + 4u};
    u32 r, b, a, s, f;
    int detected[F_COUNT] = {0};

    memcpy(entry_ram, ps1ram, sizeof entry_ram);
    memcpy(entry_scr, g_scratch, sizeof entry_scr);

    for (r = 0; r < sizeof rows / sizeof rows[0]; r++)
        run_case(rows[r].name, O_REC, rows[r].state, rows[r].ac, rows[r].stores, rows[r].new_state, rows[r].new_ac);

    for (b = 0; b < 2; b++)
        for (a = 0; a < 3; a++)
            for (s = 0; s < 256; s++) {
                int stores = s == 0;
                run_case("every state byte", bases[b], (u8)s, acs[a], stores, 1, 0);
                if (stores) {
                    /* the flawed models: each must differ from the real result (the by-hand image) in at least one of these cases */
                    for (f = 0; f < F_COUNT; f++) {
                        u8 os, oac, oab, oad, o0b;
                        u32 base = bases[b];
                        u8 hab, had, h0b;
                        setup(base, (u8)s, acs[a]);
                        hab = ps1ram[base + 0xAB];
                        had = ps1ram[base + 0xAD];
                        h0b = ps1ram[base + 0x0B];
                        oab = hab;
                        oad = had;
                        o0b = h0b;
                        flawed((int)f, (u8)s, acs[a], &os, &oac, &oab, &oad, &o0b);
                        if (os != 1 || oac != 0 || oab != hab || oad != had || o0b != h0b)
                            detected[f] = 1;
                    }
                } else {
                    /* a state byte other than 0: F_ALWAYS stores anyway and differs from the untouched image */
                    u8 os, oac, oab, oad, o0b;
                    u32 base = bases[b];
                    setup(base, (u8)s, acs[a]);
                    oab = ps1ram[base + 0xAB];
                    oad = ps1ram[base + 0xAD];
                    o0b = ps1ram[base + 0x0B];
                    flawed(F_ALWAYS, (u8)s, acs[a], &os, &oac, &oab, &oad, &o0b);
                    if (os != (u8)s || oac != acs[a])
                        detected[F_ALWAYS] = 1;
                }
            }
    for (f = 0; f < F_COUNT; f++) {
        if (!detected[f])
            fprintf(stderr, "st03 St03_step_idle: flawed model %u not told apart from the real one\n", (unsigned)f);
        FT_CHECK(detected[f]);
    }

    /* (c) stray stores after a run are rejected by the image check, the undone image accepted */
    setup(O_REC, 0, 0x5C);
    want_ram[O_REC + O_STATE] = 1;
    want_ram[O_REC + O_F_AC] = 0;
    st03__St03_step_idle((StgRec *)(ps1ram + O_REC));
    FT_CHECK(image_ok());
    ps1ram[O_REC + 0xAB] ^= 1;
    FT_CHECK(!image_ok());
    ps1ram[O_REC + 0xAB] ^= 1;
    ps1ram[O_REC + 0xAD] ^= 1;
    FT_CHECK(!image_ok());
    ps1ram[O_REC + 0xAD] ^= 1;
    ps1ram[O_REC + 0x0B] ^= 1;
    FT_CHECK(!image_ok());
    ps1ram[O_REC + 0x0B] ^= 1;
    ps1ram[PS1_RAM_SIZE - 1] ^= 1;
    FT_CHECK(!image_ok());
    ps1ram[PS1_RAM_SIZE - 1] ^= 1;
    g_scratch[0x10] ^= 1;
    FT_CHECK(!image_ok());
    g_scratch[0x10] ^= 1;
    FT_CHECK(image_ok());
    memcpy(ps1ram, entry_ram, sizeof entry_ram);
    memcpy(g_scratch, entry_scr, sizeof entry_scr);
}
