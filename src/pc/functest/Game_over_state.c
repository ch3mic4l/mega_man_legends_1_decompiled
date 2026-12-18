/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and record fields derived by hand from the asm. */
/* Test of the MATCHING `Game_over_state` (src/main/game_800155A4.c), its step 2 (the CD restart that ends with the sound request 0x41), and of the steps that do nothing. The expectation is
 * read from the original's asm (Game_over_state.s of the matching build's split), not taken from the C:
 *
 *   - the step byte is read with `lb` and compared as unsigned with 7 (`sltiu`): 7 and above, and every negative byte, leave the function at once, nothing called, nothing stored;
 *   - step 2, in order: the scratchpad byte 1 := 2 and the halfword Fade_overlay_enable := 0 (both before the first call), then Moji_work_stop_all, Player_clear_request, Screen_fx_clear_slots, Cd_enqueue_2(0, 1, 0),
 *     Sound_stop_used_slots, Sound_key_off_voices_15_to_23, Cd_enqueue_6(0x19), Cd_wait_idle, then the halfword +6 := 0x96 and the step byte +1 += 1 (both done when the sound call starts: the `sb` is in its delay
 *     slot), the sound request Sound_queue_command with the command 0x41, and Fade_start_task(2); the record's other bytes are not touched.
 *
 * The original passes only a0 to Sound_queue_command (a1 and a2 are whatever the registers held after Cd_wait_idle); the consumer of command 0x41 (kind 1, Sound_command_start_sep) reads the queued word +4 only
 * for being nonzero and the word +8 never, so the PC build passes 0 and 0 (PC_HOOK(sound_request), include/pc_hooks.h, src/pc/runtime/hooks.c). The test runs the PRODUCTION Sound_queue_command (the generic hook forwards to it) and
 * checks the queued 20-byte record: byte 0 = 0 (a plain request), halfword +2 = 0x41, words +4 and +8 = 0, the other bytes as they were (the area is filled with 0xA5 first, so a word that was
 * not stored shows), and the queue's write pointer Sound_queue_tail moved on by 0x14; with the pointer at the full sentinel Effect_sprite_queue the request is dropped (the area and the pointer stay). The
 * other callees are the generic hook's recording doubles. The record check is itself checked against four flawed records (a nonzero word +4, a nonzero word +8, the command 0x42, a
 * misplaced command): each must be rejected. */
#include "functest.h"
#include "wraps.h"

#include "actorhelpers.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <string.h>

#define REC 0x00140000u   /* the actor record under test */
#define RECLEN 0x20u
#define QPTR 0x00098938u  /* Sound_queue_tail: the sound queue's write pointer (a PS1 address) */
#define QBASE 0x000BE4F8u /* Sound_command_queue: the first 0x14-byte record */
#define QSENT 0x000BE6D8u /* Effect_sprite_queue: the sentinel, 24 records on */
#define QLEN (QSENT - QBASE)
#define D70 0x00098A70u   /* Fade_overlay_enable */
#define JUNK 0xA5

typedef struct {
    int kind;
    long long a, b, c;
    u8 sp1;
    u16 d70;
    u8 step;
    u16 off6;
} Ev;

static Ev ev[16];
static u32 nev;

static u16 get16(u32 off) {
    u16 v;
    memcpy(&v, ps1ram + off, 2);
    return v;
}
static u32 get32(u32 off) {
    u32 v;
    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void put32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}

static long long gen(int kind, long long a, long long b, long long c) {
    if (nev < 16) {
        Ev *e = &ev[nev];

        e->kind = kind;
        e->a = a;
        e->b = b;
        e->c = c;
        e->sp1 = g_scratch[1];
        e->d70 = get16(D70);
        e->step = ps1ram[REC + 1];
        e->off6 = get16(REC + 6);
    }
    nev++;
    if (kind == FTG_A008) {
        __real_Sound_queue_command((u16)a, (s32)b, (s32)c); /* the production queue write */
    }
    return 0;
}

/* a 0x14-byte queue record as a plain 0x41 request leaves it, on an area that was filled with JUNK */
static int record_ok(const u8 *q) {
    u32 i;

    /* PS1-layout: the queue record's command bytes +0..+3 */
    if (q[0] != 0 || q[2] != 0x41 || q[3] != 0) {
        return 0;
    }
    for (i = 4; i < 12; i++) {
        if (q[i] != 0) {
            return 0;
        }
    }
    if (q[1] != JUNK) { /* PS1-layout */
        return 0;
    }
    for (i = 12; i < 0x14; i++) {
        if (q[i] != JUNK) {
            return 0;
        }
    }
    return 1;
}

static void check_the_check(void) {
    u8 q[0x14];
    u32 i;

    memset(q, JUNK, sizeof(q));
    memset(q + 4, 0, 8);
    q[0] = 0;
    q[2] = 0x41;
    q[3] = 0;
    FT_CHECK(record_ok(q));
    q[4] = 1; /* a nonzero word +4 */
    FT_CHECK(!record_ok(q));
    q[4] = 0;
    q[9] = 0x80; /* a nonzero word +8 */
    FT_CHECK(!record_ok(q));
    q[9] = 0;
    q[2] = 0x42; /* another command */
    FT_CHECK(!record_ok(q));
    q[2] = 0;
    q[3] = 0x41; /* the command in the wrong byte */
    FT_CHECK(!record_ok(q));
    for (i = 0; i < 0x14; i++) { /* the right record with any one byte changed */
        u8 r[0x14];

        memset(r, JUNK, sizeof(r));
        memset(r + 4, 0, 8);
        r[0] = 0;
        r[2] = 0x41;
        r[3] = 0;
        r[i] ^= 1;
        FT_CHECK(!record_ok(r));
    }
}

static const struct {
    int kind;
    long long a, b, c;
} want[] = {
    {FTG_53A30, 0, 0, 0}, {FTG_63BA8, 0, 0, 0}, {FTG_63EF0, 0, 0, 0}, {FTG_ENQ2, 0, 1, 0}, {FTG_B33C, 0, 0, 0},
    {FTG_B314, 0, 0, 0},  {FTG_ENQ6, 0x19, 0, 0}, {FTG_IDLE, 0, 0, 0}, {FTG_A008, 0x41, 0, 0}, {FTG_17C30, 2, 0, 0},
};
#define NWANT ((u32)(sizeof(want) / sizeof(want[0])))

static void fresh(u32 qoff) {
    memset(ps1ram + REC, JUNK, RECLEN);
    memset(ps1ram + QBASE, JUNK, QLEN);
    put32(QPTR, PS1_KSEG0_BASE + qoff);
    ps1ram[D70] = 0x34;
    ps1ram[D70 + 1] = 0x12;
    g_scratch[1] = 0x77;
    nev = 0;
}

void functest_Game_over_state(void) {
    static u8 keep_rec[RECLEN], keep_q[QLEN];
    u8 keep_ptr[4], keep_d70[2], keep_sp;
    static const u32 slots[] = {0, 1, 5, 11, 23};
    static const u8 idle_steps[] = {7, 8, 0x7F, 0x80, 0xFF, 0xFE};
    u32 i, k;

    memcpy(keep_rec, ps1ram + REC, RECLEN);
    memcpy(keep_q, ps1ram + QBASE, QLEN);
    memcpy(keep_ptr, ps1ram + QPTR, 4);
    memcpy(keep_d70, ps1ram + D70, 2);
    keep_sp = g_scratch[1];
    ft_gen_hook = gen;

    check_the_check();

    for (i = 0; i < sizeof(slots) / sizeof(slots[0]); i++) {
        u32 qoff = QBASE + slots[i] * 0x14;
        u8 before_q[QLEN];

        fresh(qoff);
        ps1ram[REC + 1] = 2;
        memcpy(before_q, ps1ram + QBASE, QLEN);
        Game_over_state((struct GameRec *)(ps1ram + REC));
        FT_CHECK(nev == NWANT);
        for (k = 0; k < NWANT && k < nev; k++) {
            FT_CHECK(ev[k].kind == want[k].kind);
            FT_CHECK(ev[k].a == want[k].a && ev[k].b == want[k].b && ev[k].c == want[k].c);
            FT_CHECK(ev[k].sp1 == 2 && ev[k].d70 == 0); /* both stores come before the first call */
            if (k < 8) { /* up to the wait: the step byte and +6 not yet touched */
                FT_CHECK(ev[k].step == 2 && ev[k].off6 == 0xA5A5);
            } else { /* the sound call and what follows: +6 and the step byte are done */
                FT_CHECK(ev[k].step == 3 && ev[k].off6 == 0x96);
            }
        }
        FT_CHECK(ps1ram[REC + 1] == 3 && get16(REC + 6) == 0x96);
        FT_CHECK(g_scratch[1] == 2 && get16(D70) == 0);
        for (k = 0; k < RECLEN; k++) {
            if (k != 1 && k != 6 && k != 7) {
                FT_CHECK(ps1ram[REC + k] == JUNK);
            }
        }
        /* the queue: record `slot` is the request; every other byte of the area as it was; the pointer is one record on */
        FT_CHECK(record_ok(ps1ram + qoff));
        FT_CHECK(get32(QPTR) == PS1_KSEG0_BASE + qoff + 0x14);
        FT_CHECK(memcmp(ps1ram + QBASE, before_q, qoff - QBASE) == 0);
        FT_CHECK(memcmp(ps1ram + qoff + 0x14, before_q + (qoff - QBASE) + 0x14, QLEN - (qoff - QBASE) - 0x14) == 0);
    }

    /* the queue full: the production request is dropped, everything else of the step as before */
    fresh(QSENT);
    ps1ram[REC + 1] = 2;
    Game_over_state((struct GameRec *)(ps1ram + REC));
    FT_CHECK(nev == NWANT && ev[8].kind == FTG_A008 && ev[8].b == 0 && ev[8].c == 0);
    FT_CHECK(get32(QPTR) == PS1_KSEG0_BASE + QSENT);
    for (k = 0; k < QLEN; k++) {
        FT_CHECK(ps1ram[QBASE + k] == JUNK);
    }
    FT_CHECK(ps1ram[REC + 1] == 3 && get16(REC + 6) == 0x96);

    /* the step bytes that do nothing: no call, no store */
    for (i = 0; i < sizeof(idle_steps); i++) {
        u8 before_rec[RECLEN];
        u8 before_q[QLEN];

        fresh(QBASE);
        ps1ram[REC + 1] = idle_steps[i];
        memcpy(before_rec, ps1ram + REC, RECLEN);
        memcpy(before_q, ps1ram + QBASE, QLEN);
        Game_over_state((struct GameRec *)(ps1ram + REC));
        FT_CHECK(nev == 0);
        FT_CHECK(memcmp(ps1ram + REC, before_rec, RECLEN) == 0);
        FT_CHECK(memcmp(ps1ram + QBASE, before_q, QLEN) == 0);
        FT_CHECK(get32(QPTR) == PS1_KSEG0_BASE + QBASE);
        FT_CHECK(g_scratch[1] == 0x77 && get16(D70) == 0x1234);
    }

    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, keep_rec, RECLEN);
    memcpy(ps1ram + QBASE, keep_q, QLEN);
    memcpy(ps1ram + QPTR, keep_ptr, 4);
    memcpy(ps1ram + D70, keep_d70, 2);
    g_scratch[1] = keep_sp;
}
