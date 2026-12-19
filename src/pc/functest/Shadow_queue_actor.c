/* Equivalence test of the FAKEMATCH `Shadow_queue_actor` (src/main/game_8002C794.c): queues one 12-byte record at Shadow_queue[n] (n = the word Shadow_queue_count, below 0x40)
 * for the drawing pass, like Shadow_queue_actor_unclamped but the height is the probe's result floored by the actor's. The expectation comes from the original asm
 * (Shadow_queue_actor.s of the matching build's split), read instruction by instruction, A the actor record (a byte pointer), Q = Shadow_queue + n * 12, in this order:
 *
 *   - n = the word at Shadow_queue_count (loaded at entry); n >= 0x40 (unsigned): nothing else is touched;
 *   - halfword Q+0 = the halfword A+0x14; h = (the signed byte A+0x76 is nonzero) ? the signed halfword A+0x16 : max(probe(A), that halfword) (the asm reads the halfword
 *     after the probe call; the probe only writes the scratchpad and the stack);
 *   - halfword Q+2 = h; the halfword A+0x18 read, halfword Q+4 stored;
 *   - **the halfword A+0x56 is read before the store of Q+8** (arg1 | arg3 << 14), then the count is **read again**, then halfword Q+6 = (A+0x56 & 0xFFF) | ((arg2 >> 6) << 12)
 *     is stored, **the halfword A+0x16 is read after that and before the count's store**, then Shadow_queue_count = (the re-read count) + 1, then Q+0xA = h - (that A+0x16 read, unsigned);
 *   - so the three accesses that can overlap the record or the count (an actor inside the queue; an actor whose +0x16 is the count word's low half) see the values the
 *     asm saw, not the ones stored before them (the pre-fix C stored +8 first and read +0x56 afterwards, and read +0x16 after the count's store).
 *
 * The expected record is written by construction from that list, the whole queue area and the count compared. The cases: an ordinary actor; an actor inside the queue
 * record (A+0x56 is Q+8); an actor whose +0x16 is the count word Shadow_queue_count; a count of 0x40 (nothing stored); and seven non-full-queue cases with +0x76 == 0 that hook
 * Record_height_probe (via ft_hook_Record_height_probe) to verify the actor argument, call count, and signed height clamp for probe results below, equal to, and above both a positive
 * and a negative signed actor height. Data is synthetic, in `ps1ram`. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
s32 Record_height_probe(u8 *arg0);
_Static_assert(FT_SAME_TYPE(*ft_hook_Record_height_probe, Record_height_probe), "height probe hook type");

static s32 probe_ret;
static int probe_calls;
static u8 *probe_arg;

static s32 h_probe(u8 *rec) {
    probe_calls++;
    probe_arg = rec;
    return probe_ret;
}

#define QUEUE 0x000ACE00u /* Shadow_queue: 0x40 records of 12 bytes */
#define QCOUNT 0x000987D8u /* Shadow_queue_count */
#define QLEN 0x340u
#define ACT 0x000C8000u    /* an ordinary actor */
#define ACTLEN 0x100u

static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}

static void fill_queue(u32 seed) {
    u32 k;
    for (k = 0; k < QLEN; k++)
        ps1ram[QUEUE + k] = (u8)(((k + seed) * 3u + 0x11u) | 1u);
}

/* one call; `act` the actor's offset in ps1ram, `n` the count, the expectation `want` is the queue area, the count, and the probe call count after */
static void check_call(const char *what, u32 act, u32 n, s32 a1, s32 a2, s32 a3, const u8 *want_q, u32 want_cnt, int want_calls) {
    int ok;
    u32 k;

    probe_calls = 0;
    probe_arg = NULL;
    put32(ps1ram + QCOUNT, n);
    Shadow_queue_actor(ps1ram + act, a1, a2, a3);
    ok = memcmp(ps1ram + QUEUE, want_q, QLEN) == 0 && get32(ps1ram + QCOUNT) == want_cnt &&
         probe_calls == want_calls && (want_calls == 0 || probe_arg == ps1ram + act);
    if (!ok) {
        fprintf(stderr, "Shadow_queue_actor(%s): count 0x%X want 0x%X, probe_calls %d want %d, arg_ok %d\n",
                what, (unsigned)get32(ps1ram + QCOUNT), (unsigned)want_cnt, probe_calls, want_calls,
                want_calls == 0 || probe_arg == ps1ram + act);
        for (k = 0; k < QLEN; k++)
            if (ps1ram[QUEUE + k] != want_q[k]) {
                fprintf(stderr, "  queue byte 0x%X: got 0x%02X want 0x%02X\n", (unsigned)k, ps1ram[QUEUE + k], want_q[k]);
                break;
            }
    }
    FT_CHECK(ok);
}

void functest_Shadow_queue_actor(void) {
    u8 want[QLEN];
    u8 *a = ps1ram + ACT;
    u32 n, q;
    s32 a1 = 0x123, a2 = 0x1C0, a3 = 5;
    u32 f8 = (u32)a1 | ((u32)a3 << 14);
    FtProbeRec *old_probe = ft_hook_Record_height_probe;

    ft_hook_Record_height_probe = h_probe;

    /* 1. an ordinary actor: +0x14 = 0x1111, +0x16 = -5, +0x18 = 0x3333, +0x56 = 0xABCD, +0x76 = 1 */
    n = 7;
    q = n * 12;
    memset(a, 0x5A, ACTLEN);
    /* PS1-layout: actor position at +0x14, +0x16, +0x18, angle at +0x56 and flag at +0x76 */
    put16(a + 0x14, 0x1111);
    put16(a + 0x16, 0xFFFB);
    put16(a + 0x18, 0x3333);
    put16(a + 0x56, 0xABCD);
    a[0x76] = 1;
    fill_queue(1);
    memcpy(want, ps1ram + QUEUE, QLEN);
    put16(want + q + 0, 0x1111);
    put16(want + q + 2, 0xFFFB);
    put16(want + q + 4, 0x3333);
    put16(want + q + 8, f8);
    put16(want + q + 6, (0xABCD & 0xFFF) | ((u32)(a2 >> 6) << 12));
    put16(want + q + 0xA, 0); /* h - the halfword = -5 - (-5 as unsigned) */
    check_call("ordinary actor", ACT, n, a1, a2, a3, want, n + 1, 0);

    /* 2. the actor lies in the queue: A + 0x56 is the halfword Q+8 (n = 10, Q = QUEUE + 120), whose old value 0x1234 the asm reads before it stores +8 */
    n = 10;
    q = n * 12;
    {
        u32 act = QUEUE + q + 8 - 0x56;
        u8 *p = ps1ram + act;

        fill_queue(2);
        /* PS1-layout: actor position at +0x14, +0x16, +0x18 and flag at +0x76 */
        put16(p + 0x14, 0x2222);
        put16(p + 0x16, 0x0007);
        put16(p + 0x18, 0x4444);
        p[0x76] = 1;
        put16(ps1ram + QUEUE + q + 8, 0x1234);
        memcpy(want, ps1ram + QUEUE, QLEN);
        put16(want + q + 0, 0x2222);
        put16(want + q + 2, 7);
        put16(want + q + 4, 0x4444);
        put16(want + q + 8, f8);
        put16(want + q + 6, (0x1234 & 0xFFF) | ((u32)(a2 >> 6) << 12)); /* the OLD +0x56 */
        put16(want + q + 0xA, 0);
        check_call("actor inside the queue (A+0x56 is Q+8)", act, n, a1, a2, a3, want, n + 1, 0);
    }

    /* 3. the actor's +0x16 is the count word (A = &Shadow_queue_count - 0x16): the asm reads it before the count's store, the count's old low half n = 10;
     * +0x14 is the halfword below it, +0x18 the count's high half (0); +0x56 and +0x76 are further bytes of the area (+0x76 set) */
    n = 10;
    q = n * 12;
    {
        u32 act = QCOUNT - 0x16;

        fill_queue(3);
        put16(ps1ram + act + 0x14, 0x5555);
        put16(ps1ram + act + 0x56, 0x6666);
        ps1ram[act + 0x76] = 1;
        memcpy(want, ps1ram + QUEUE, QLEN);
        put16(want + q + 0, 0x5555);
        put16(want + q + 2, n); /* h = the signed halfword +0x16 = the count's low half */
        put16(want + q + 4, 0); /* +0x18: the count's high half */
        put16(want + q + 8, f8);
        put16(want + q + 6, (0x6666 & 0xFFF) | ((u32)(a2 >> 6) << 12));
        put16(want + q + 0xA, 0); /* h - the +0x16 read BEFORE the count's store (n): 0; read after it (n + 1) it would be 0xFFFF */
        check_call("actor's +0x16 is the count word", act, n, a1, a2, a3, want, n + 1, 0);
        ps1ram[act + 0x76] = 0;
        put16(ps1ram + act + 0x14, 0);
        put16(ps1ram + act + 0x56, 0);
    }

    /* 4. a full queue: nothing is touched, the probe is not run */
    fill_queue(4);
    memcpy(want, ps1ram + QUEUE, QLEN);
    memset(a, 0, ACTLEN); /* +0x76 = 0, but the count 0x40 returns before it matters */
    check_call("full queue", ACT, 0x40, a1, a2, a3, want, 0x40, 0);

    /* 5..11. non-full queue with +0x76 == 0: probe runs once with actor, height is max(probe, (s16)+0x16) */
    {
        static const struct {
            const char *name;
            u32 n;
            s16 actor_h;
            s32 probe_h;
            s16 want_h;
        } probe_cases[] = {
            {"probe below positive height (clamped)", 12,  20,  -10,  20},
            {"probe equal to positive height",        13,  20,   20,  20},
            {"probe above positive height",           14,  20,   55,  55},
            {"probe below negative height (clamped)", 15, -50, -120, -50},
            {"probe equal to negative height",        16, -50,  -50, -50},
            {"probe above negative height (neg)",     17, -50,  -10, -10},
            {"probe above negative height (pos)",     18, -50,   30,  30},
        };
        size_t i;

        for (i = 0; i < sizeof(probe_cases) / sizeof(probe_cases[0]); i++) {
            u16 h16 = (u16)probe_cases[i].actor_h;
            u16 wh = (u16)probe_cases[i].want_h;

            n = probe_cases[i].n;
            q = n * 12;
            memset(a, 0x5A, ACTLEN);
            /* PS1-layout: actor fields +0x14, +0x16, +0x18, +0x56 and flag +0x76 */
            put16(a + 0x14, 0x1234u + (u32)i); /* PS1-layout */
            put16(a + 0x16, h16); /* PS1-layout */
            put16(a + 0x18, 0x4321u + (u32)i); /* PS1-layout */
            put16(a + 0x56, 0x9ABCu + (u32)i); /* PS1-layout */
            a[0x76] = 0; /* PS1-layout */
            probe_ret = probe_cases[i].probe_h;
            fill_queue(5u + (u32)i);
            memcpy(want, ps1ram + QUEUE, QLEN);
            put16(want + q + 0, 0x1234u + (u32)i);
            put16(want + q + 2, wh);
            put16(want + q + 4, 0x4321u + (u32)i);
            put16(want + q + 6, ((0x9ABCu + (u32)i) & 0xFFF) | ((u32)(a2 >> 6) << 12));
            put16(want + q + 8, f8);
            put16(want + q + 0xA, (u16)(wh - h16));
            check_call(probe_cases[i].name, ACT, n, a1, a2, a3, want, n + 1, 1);
        }
    }

    ft_hook_Record_height_probe = old_probe;
    memset(ps1ram + QUEUE, 0, QLEN);
    put32(ps1ram + QCOUNT, 0);
    memset(a, 0, ACTLEN);
}
