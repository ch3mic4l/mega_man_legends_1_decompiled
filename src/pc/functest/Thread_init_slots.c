/* Equivalence test of the FUNCTIONAL `Thread_init_slots` (src/main/game.c): initialises the four thread slots of the game's scheduler, copies the nine thread
 * routine words and makes slot 0 the running one. Boot rung of `build/pc/fncov/default.json` (a leaf: no call). `pc_threadtest` runs it as part of the
 * kernel HLE; this is its own equivalence test.
 * The expectation comes from the original asm, read instruction by instruction (Thread_init_slots.s of the matching build's split):
 *
 *   - the word at kernel address 0x110 (the base of the BIOS's TCB table; the asm reads it as a word load from that address through the zero-based address space) is loaded first, and the word at +0x78 of
 *     that table is kept: it is the gp every slot gets. Each of the four passes loads the word at 0x110 AGAIN (before its own stores);
 *   - slot i (i = 0..3) is 0x80 bytes from 0x801F8100: its halfword at +0 is cleared; +0x10 gets the stack 0x801FEC00 + 0x400 i; +0x44 gets the gp; +0xC gets
 *     the table base + 0xC0 (i + 1), i.e. slot i uses the TCB of entry i + 1 and the address keeps whatever form the table word had (KSEG0 or KSEG1); then
 *     that word is read back and the word at +0x94 of the TCB it names gets 0x40000404; the byte at +0x70 of the slot is cleared;
 *   - the nine words at Thread_routine_defaults are copied to 0x801F8000.. in order; the word at 0x801F8300 becomes 0x801F8100 (slot 0 is the running one);
 *   - nothing else is written (not the slots' other bytes, not the TCBs' other words).
 *
 * Two independent expectations per call: (1) by construction, field by field from the table base, the gp word and the routine words; every other byte of every window keeps its
 * sentinel; (2) `asm_model()`, the asm's loads and stores in order on a shadow image (also alone for the cases where the TCB table overlaps the slots,
 * so a TCB store hits a slot field). Neither calls the C. Synthetic data in `ps1ram`: the kernel word at 0x110, a TCB table, the routine words at
 * Thread_routine_defaults's offset. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#define SIGN_BIT (1u << 31)

#include <stdio.h>
#include <string.h>

void Thread_init_slots(void);

#define KVAR_TCB 0x110u
#define SLOTS 0x001F8100u   /* 0x801F8100 */
#define ROUTINES 0x001F8000u
#define CURRENT 0x001F8300u
#define SRC 0x00080870u /* Thread_routine_defaults */
#define SR_VALUE 0x40000404u

enum { NWIN = 4 };
static struct {
    u32 lo, len;
} win[NWIN] = {
    {0x000000F0u, 0x40u},      /* around the kernel word 0x110 */
    {0x001F7FF0u, 0x330u},     /* the routines, the four slots, the running-slot word */
    {0x00080860u, 0x40u},      /* the nine source words */
    {0u, 0x400u},              /* the TCB table: lo set per case */
};

static u8 shadow[PS1_RAM_SIZE];
static u8 want[PS1_RAM_SIZE];

static u32 rng_state = 0x12BC4u;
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
static void wr16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}
static u32 strip(u32 a) {
    return a & PS1_RAM_MASK;
}

static void asm_model(u8 *img) {
    u32 tcbs = rd32(img, KVAR_TCB);
    u32 gp = rd32(img, strip(tcbs) + 0x78);
    u32 stack = (PS1_KSEG0_BASE + 0x1FEC00u), a2 = 0xC0u, slot = SLOTS, i;

    for (i = 0; i < 4; i++) {
        u32 v0;
        wr16(img, slot + 0, 0);
        v0 = rd32(img, KVAR_TCB); /* loaded again in every pass */
        wr32(img, slot + 0x10, stack);
        stack += 0x400u;
        wr32(img, slot + 0x44, gp);
        v0 += a2;
        wr32(img, slot + 0xC, v0);
        v0 = rd32(img, slot + 0xC);
        a2 += 0xC0u;
        wr32(img, strip(v0) + 0x94, SR_VALUE);
        img[slot + 0x70] = 0;
        slot += 0x80u;
    }
    for (i = 0; i < 9; i++)
        wr32(img, ROUTINES + i * 4u, rd32(img, SRC + i * 4u));
    wr32(img, CURRENT, (PS1_KSEG0_BASE + 0x1F8100u));
}

static void construct(u8 *img, u32 tcbs, u32 gp, const u32 routines[9]) {
    u32 i;
    for (i = 0; i < 4; i++) {
        u32 s = SLOTS + i * 0x80u;
        wr16(img, s, 0);
        wr32(img, s + 0x10, (PS1_KSEG0_BASE + 0x1FEC00u) + 0x400u * i);
        wr32(img, s + 0x44, gp);
        wr32(img, s + 0xC, tcbs + 0xC0u * (i + 1));
        wr32(img, strip(tcbs) + 0xC0u * (i + 1) + 0x94u, SR_VALUE);
        img[s + 0x70] = 0;
    }
    for (i = 0; i < 9; i++)
        wr32(img, ROUTINES + i * 4u, routines[i]);
    wr32(img, CURRENT, (PS1_KSEG0_BASE + 0x1F8100u));
}

static void copy_windows(u8 *dst, const u8 *src) {
    u32 k;
    for (k = 0; k < NWIN; k++)
        memcpy(dst + win[k].lo, src + win[k].lo, win[k].len);
}

static int differ_at(const u8 *a, const u8 *b, u32 *off) {
    u32 k, i;
    for (k = 0; k < NWIN; k++)
        for (i = 0; i < win[k].len; i++)
            if (a[win[k].lo + i] != b[win[k].lo + i]) {
                *off = win[k].lo + i;
                return 1;
            }
    return 0;
}

/* `tcb_lo`: the table base as an offset in RAM (4-aligned), `form`: the high bits the word holds (KSEG0 or KSEG1) */
static void run_case(u32 tcb_lo, u32 form, u32 gp, const u32 routines[9], u32 tag, int by_construction) {
    u32 tcbs = form + tcb_lo, i, bad = 0;

    win[3].lo = tcb_lo;
    for (i = 0; i < NWIN; i++) {
        u32 j;
        for (j = 0; j < win[i].len; j++)
            ps1ram[win[i].lo + j] = (u8)(((j * 0x35 + i * 0x13 + tag * 0x2B) & 0x7F) | 0x80);
    }
    wr32(ps1ram, KVAR_TCB, tcbs);
    wr32(ps1ram, tcb_lo + 0x78, gp);
    for (i = 0; i < 9; i++)
        wr32(ps1ram, SRC + i * 4u, routines[i]);
    copy_windows(shadow, ps1ram);
    copy_windows(want, ps1ram);
    asm_model(shadow);
    if (by_construction) {
        construct(want, tcbs, gp, routines);
        if (differ_at(shadow, want, &bad))
            fprintf(stderr, "Thread_init_slots: case %u: model vs construction at 0x%X: model 0x%02X construction 0x%02X\n", tag, bad, shadow[bad], want[bad]);
        FT_CHECK(!differ_at(shadow, want, &bad));
    } else {
        copy_windows(want, shadow);
    }

    Thread_init_slots();

    if (differ_at(ps1ram, want, &bad)) {
        fprintf(stderr, "Thread_init_slots: case %u (table 0x%X): 0x%X: got 0x%02X want 0x%02X\n", tag, tcbs, bad, ps1ram[bad], want[bad]);
        FT_CHECK(0);
    } else {
        FT_CHECK(1);
    }
}

void functest_Thread_init_slots(void) {
    static const u32 GP[] = {0u, 1u, SIGN_BIT, 0xFFFFFFFFu, (PS1_KSEG0_BASE + 0x97864u), 0x12345678u};
    static const u32 TABLES[] = {0x00100000u, 0x00101234u, 0x001F0000u, 0x00080900u, 0x00000400u, 0x0010C0C0u};
    u32 routines[9], tag = 1, i, j, k;

    for (i = 0; i < 9; i++)
        routines[i] = (PS1_KSEG0_BASE + 0xA0000u) + i * 0x11111u;

    /* every table position, gp edge and form: KSEG0 and KSEG1 words */
    for (i = 0; i < sizeof(TABLES) / sizeof(TABLES[0]); i++)
        for (j = 0; j < sizeof(GP) / sizeof(GP[0]); j++)
            for (k = 0; k < 2; k++)
                run_case(TABLES[i], k ? PS1_KSEG1_BASE : PS1_KSEG0_BASE, GP[j], routines, tag++, 1);

    /* the nine routine words told apart: a distinct pattern, then edge words in each position */
    for (i = 0; i < 9; i++) {
        for (j = 0; j < 9; j++)
            routines[j] = (j == i) ? 0xFFFFFFFFu : 0x01010101u * (j + 1);
        run_case(0x00100000u, PS1_KSEG0_BASE, (PS1_KSEG0_BASE + 0x97864u), routines, tag++, 1);
        for (j = 0; j < 9; j++)
            routines[j] = (j == i) ? 0u : 0xA5A5A5A5u ^ (j * 0x01000193u);
        run_case(0x00100000u, PS1_KSEG0_BASE, 0u, routines, tag++, 1);
    }

    /* random */
    for (i = 0; i < 300; i++) {
        for (j = 0; j < 9; j++)
            routines[j] = rng();
        run_case(0x00100000u + 4u * (rng() % 0x1000u), (i & 1u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE, rng(), routines, tag++, 1);
    }

    /* the TCB table overlapping the slots (model only): the store of an entry's status word lands on slot fields written before or after it */
    for (i = 0; i < 24; i++) {
        for (j = 0; j < 9; j++)
            routines[j] = rng();
        /* entry e = i % 4 + 1 has its +0x94 word at table + 0xC0 e + 0x94; aim it at slot (i / 4)'s field (i / 4 % 6 chooses one of six offsets) */
        {
            static const u32 FIELD[6] = {0x0u, 0xCu, 0x10u, 0x44u, 0x70u, 0x40u};
            u32 e = i % 4 + 1;
            u32 target = SLOTS + (i / 4) % 4 * 0x80u + FIELD[(i / 4) % 6];
            u32 tcb_lo = target - 0xC0u * e - 0x94u;
            if (tcb_lo & 3u)
                tcb_lo &= ~3u;
            run_case(tcb_lo, PS1_KSEG0_BASE, rng(), routines, tag++, 0);
        }
    }
}
