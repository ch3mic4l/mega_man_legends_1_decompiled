/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and sound ids derived by hand from the asm. */
/* Test of the MATCHING `Player_resume_sounds` (src/main/game_8005ECE0.c), the return-to-play sound requests of states 4, 7 and 8. The expectation is read from the
 * original's asm (one `lw` of the word +8, masked with 0xFFFF00 and compared with 0x40300), not taken from the C:
 *
 *   - cue 0x8C: Sound_queue_command(0x8C, 0, 0) is queued exactly when the byte +9 is 3 and the byte +0xA is 4; the bytes +8 and +0xB (outside the mask) never matter.
 *     Each byte is varied alone over all 256 values with the other at its match, and both together over a grid, so a test of one byte only, of the wrong byte or
 *     of the wrong value fails;
 *   - then, when the bits 0xC0 of +0x174 are exactly 0x40 and +0x178 is 2, one Sound_queue_command_at at the record's +0x3C8 by the mode +0x170: 4 -> 0x123, 7 -> 0x12B,
 *     0xC -> 0x134, 0xD -> 0x136; any other mode, +0x178, or bits 0xC0 gives none.
 * Both callees are the recording doubles (the generic hook for Sound_queue_command, ft_hook_Sound_queue_command_at); the record is not written. */
#include "functest.h"
#include "wraps.h"

#include "actorhelpers.h"
#include "common.h"
#include "gamehelpers.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <string.h>

#define REC 0x00140000u /* the player record under test (PS1-layout, 0x5F4 bytes) */
#define RECLEN 0x5F4u
#define JUNK 0xA5

static u32 n8c, nother, nsnd;
static s16 snd_id;
static void *snd_pos;

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_A008 && a == 0x8C && b == 0 && c == 0) {
        n8c++;
    } else {
        nother++;
    }
    return 0;
}

static void snd(s16 id, void *pos) {
    nsnd++;
    snd_id = id;
    snd_pos = pos;
}

/* one call on a fresh record: bytes +8..+0xB, the mode +0x170, the bits +0x174 and +0x178 */
static void run(u8 b8, u8 b9, u8 bA, u8 bB, u8 mode, u8 bits, u8 f178) {
    u8 *rec = ps1ram + REC;

    memset(rec, JUNK, RECLEN);
    /* PS1-layout: byte stores at the record offsets 0x08, 0x09, 0x0A, 0x0B, 0x170, 0x174 and 0x178 */
    rec[8] = b8;
    rec[9] = b9;
    rec[0xA] = bA;
    rec[0xB] = bB;
    rec[0x170] = mode;
    rec[0x174] = bits;
    rec[0x178] = f178;
    n8c = nother = nsnd = 0;
    snd_id = 0;
    snd_pos = NULL;
    Player_resume_sounds(rec);
    FT_CHECK(nother == 0);
}

void functest_Player_resume_sounds(void) {
    static u8 keep[RECLEN];
    static const u8 edge[] = {0, 1, 2, 3, 4, 5, 0x7F, 0x80, 0x83, 0x84, 0xFF};
    static const struct {
        u8 mode;
        s16 id;
    } modes[] = {{4, 0x123}, {7, 0x12B}, {0xC, 0x134}, {0xD, 0x136}};
    u32 v, i, j;

    memcpy(keep, ps1ram + REC, RECLEN);
    ft_gen_hook = gen;
    ft_hook_Sound_queue_command_at = snd;

    /* cue 0x8C: the match, with the bytes outside the mask at any value */
    for (i = 0; i < sizeof(edge); i++) {
        for (j = 0; j < sizeof(edge); j++) {
            run(edge[i], 3, 4, edge[j], 0, 0, 0);
            FT_CHECK(n8c == 1 && nsnd == 0);
        }
    }
    /* +9 alone varied (+0xA at 4), then +0xA alone (+9 at 3): queued only at 3 / 4 */
    for (v = 0; v < 256; v++) {
        run(0, (u8)v, 4, 0, 0, 0, 0);
        FT_CHECK(n8c == (v == 3 ? 1u : 0u));
        run(0, 3, (u8)v, 0, 0, 0, 0);
        FT_CHECK(n8c == (v == 4 ? 1u : 0u));
    }
    /* both varied together: queued only at (3, 4); the swapped pair and the bytes +8 / +0xB holding 3 / 4 do not */
    for (i = 0; i < sizeof(edge); i++) {
        for (j = 0; j < sizeof(edge); j++) {
            run(3, edge[i], edge[j], 4, 0, 0, 0);
            FT_CHECK(n8c == ((edge[i] == 3 && edge[j] == 4) ? 1u : 0u));
        }
    }
    run(0, 4, 3, 0, 0, 0, 0);
    FT_CHECK(n8c == 0);

    /* the position sound: bits 0xC0 == 0x40 and +0x178 == 2, by the mode; together with the cue and without it */
    for (i = 0; i < sizeof(modes) / sizeof(modes[0]); i++) {
        run(0, 3, 4, 0, modes[i].mode, 0x40, 2);
        FT_CHECK(n8c == 1 && nsnd == 1 && snd_id == modes[i].id && snd_pos == (void *)(ps1ram + REC + 0x3C8));
        run(0, 0, 0, 0, modes[i].mode, 0x7F, 2); /* the low bits of +0x174 do not matter */
        FT_CHECK(n8c == 0 && nsnd == 1 && snd_id == modes[i].id);
        run(0, 0, 0, 0, modes[i].mode, 0x40, 3);
        FT_CHECK(nsnd == 0);
        run(0, 0, 0, 0, modes[i].mode, 0x80, 2);
        FT_CHECK(nsnd == 0);
        run(0, 0, 0, 0, modes[i].mode, 0xC0, 2);
        FT_CHECK(nsnd == 0);
        run(0, 0, 0, 0, modes[i].mode, 0x00, 2);
        FT_CHECK(nsnd == 0);
    }
    for (v = 0; v < 256; v++) { /* every other mode: none */
        if (v != 4 && v != 7 && v != 0xC && v != 0xD) {
            run(0, 0, 0, 0, (u8)v, 0x40, 2);
            FT_CHECK(nsnd == 0);
        }
    }
    /* the record is only read */
    run(0, 3, 4, 0, 4, 0x40, 2);
    for (v = 0; v < RECLEN; v++) {
        if (v < 8 || (v > 0xB && v != 0x170 && v != 0x174 && v != 0x178)) {
            FT_CHECK(ps1ram[REC + v] == JUNK);
        }
    }

    ft_gen_hook = NULL;
    ft_hook_Sound_queue_command_at = NULL;
    memcpy(ps1ram + REC, keep, RECLEN);
}
