/* DATA-OK: test fixture, not game data (offsets and synthetic values only). */
/* Whole-RAM expected images of the card-screen tests (Moji_start_slot_message.c, Card_choose_card.c, Card_load_slots.c, Card_slot_save_load.c; Group C of the card design, docs/pc-card.md
 * "T8"): an expected image of all 2 MiB of `ps1ram` built from the PRE-IMAGE (the bytes the row set up, snapshotted before the call) plus EXPLICIT deltas written
 * by the row from the original asm and from formulas, never from the C or the model under test. Every byte not named by a delta is expected to be as it was, so a
 * store anywhere (the work block, the text records, the buffers, the card output, a byte at 0x1EFFFF) shows. The same image judges the C and the model.
 *
 * `ri_mask(lo, len, why)` removes a range from the comparison; a row must state why (the only users: the HLE's own kernel/event state in the card tests, which a row
 * cannot know by hand and which the C-against-model comparison of `cf_obs_diff` covers) and the masked range is counted so a test can bound it.
 * `ri_control` is the comparison's own control: a stray byte store outside every delta, at the last byte of RAM and next to each delta range, must be rejected. */
#ifndef RAMIMG_H
#define RAMIMG_H

#include <stdio.h>
#include <string.h>

#include "common.h"
#include "memmap.h"
#include "runtime.h"

#define RI_MAXMASK 16

static u8 ri_pre[PS1_RAM_SIZE], ri_exp[PS1_RAM_SIZE], ri_tmp[PS1_RAM_SIZE];
static u32 ri_nmask, ri_mlo[RI_MAXMASK], ri_mlen[RI_MAXMASK];
#define RI_MAXDELTA 4096
static u32 ri_ndelta, ri_dlo[RI_MAXDELTA], ri_dlen[RI_MAXDELTA];

/* the pre-image is the current ps1ram */
static inline void ri_begin(void) {
    memcpy(ri_pre, ps1ram, PS1_RAM_SIZE);
    memcpy(ri_exp, ps1ram, PS1_RAM_SIZE);
    ri_nmask = 0;
    ri_ndelta = 0;
}
/* the pre-image given (a copy the test took when the row's world was complete) */
static inline void ri_begin_from(const u8 *pre) {
    memcpy(ri_pre, pre, PS1_RAM_SIZE);
    memcpy(ri_exp, pre, PS1_RAM_SIZE);
    ri_nmask = 0;
    ri_ndelta = 0;
}
static inline void ri_mask(u32 lo, u32 len, const char *why) {
    (void)why;
    if (ri_nmask < RI_MAXMASK) {
        ri_mlo[ri_nmask] = lo;
        ri_mlen[ri_nmask] = len;
        ri_nmask++;
    }
}
static inline void ri_note(u32 off, u32 len) {
    if (ri_ndelta > 0 && off == ri_dlo[ri_ndelta - 1] + ri_dlen[ri_ndelta - 1]) { /* adjacent to the last: one range */
        ri_dlen[ri_ndelta - 1] += len;
        return;
    }
    if (ri_ndelta < RI_MAXDELTA) {
        ri_dlo[ri_ndelta] = off;
        ri_dlen[ri_ndelta] = len;
        ri_ndelta++;
    }
}
static inline void ri_set8(u32 off, u8 v) {
    ri_exp[off] = v;
    ri_note(off, 1);
}
static inline void ri_set16(u32 off, u16 v) {
    ri_exp[off] = (u8)v;
    ri_exp[off + 1] = (u8)(v >> 8);
    ri_note(off, 2);
}
static inline void ri_set32(u32 off, u32 v) {
    ri_set16(off, (u16)v);
    ri_set16(off + 2, (u16)(v >> 16));
}
static inline void ri_fill(u32 off, u32 len, u8 v) {
    memset(ri_exp + off, v, len);
    ri_note(off, len);
}
static inline void ri_copy(u32 off, const u8 *src, u32 len) {
    memcpy(ri_exp + off, src, len);
    ri_note(off, len);
}
static inline u8 ri_get8(u32 off) {
    return ri_exp[off];
}
static inline u32 ri_get32(u32 off) {
    return (u32)ri_exp[off] | ((u32)ri_exp[off + 1] << 8) | ((u32)ri_exp[off + 2] << 16) | ((u32)ri_exp[off + 3] << 24);
}
static inline int ri_masked(u32 off) {
    u32 k;

    for (k = 0; k < ri_nmask; k++) {
        if (off >= ri_mlo[k] && off < ri_mlo[k] + ri_mlen[k]) {
            return 1;
        }
    }
    return 0;
}
/* `got` (all of RAM) against the expected image: 0 equal, else the offset of the first difference + 1 */
static inline u32 ri_diff(const u8 *got) {
    u32 i;

    if (ri_nmask == 0) {
        if (memcmp(got, ri_exp, PS1_RAM_SIZE) == 0) {
            return 0;
        }
    }
    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (got[i] != ri_exp[i] && !ri_masked(i)) {
            return i + 1;
        }
    }
    return 0;
}
/* the comparison reports (to stderr, offsets only) and returns 0 equal, else the failing offset + 1 */
static inline u32 ri_report(const char *what, const u8 *got) {
    u32 d = ri_diff(got);

    if (d != 0) {
        fprintf(stderr, "%s: differs from the literal image at ps1ram offset 0x%X: 0x%02X, want 0x%02X\n", what, d - 1, got[d - 1], ri_exp[d - 1]);
    }
    return d;
}
/* the control: with `got` equal to the expected image, a stray store (xor 0x5A) at the last byte of RAM, at 0x1EFFFF and 0x1EFFFF - 0x1000, just below and just above every
 * delta range and one in the first byte of RAM must each be rejected by ri_diff; returns the number NOT rejected (0 = the comparison is sound) */
static inline u32 ri_control(const u8 *got) {
    u32 k, bad = 0;
    static u32 spots[2 * RI_MAXDELTA + 8];
    u32 n = 0;

    memcpy(ri_tmp, got, PS1_RAM_SIZE);
    spots[n++] = PS1_RAM_SIZE - 1u;
    spots[n++] = 0x1EFFFFu - 0x1000u;
    spots[n++] = 0x1EFFFFu; /* the byte the callee stray-store controls write */
    spots[n++] = 0;
    for (k = 0; k < ri_ndelta; k++) {
        if (ri_dlo[k] > 0) {
            spots[n++] = ri_dlo[k] - 1;
        }
        if (ri_dlo[k] + ri_dlen[k] < PS1_RAM_SIZE) {
            spots[n++] = ri_dlo[k] + ri_dlen[k];
        }
    }
    for (k = 0; k < n; k++) {
        u32 s = spots[k];

        if (ri_masked(s)) {
            continue; /* a masked range is outside the comparison by declaration */
        }
        ri_tmp[s] ^= 0x5A;
        if (ri_diff(ri_tmp) == 0) {
            bad++;
        }
        ri_tmp[s] ^= 0x5A;
    }
    return bad;
}

/* a text slot record (the 0xC4 bytes of Moji_work + 0xC4 * slot) as Moji_start_slot_message leaves it for a text passed by address (entry -1: low byte 0xFF, colour 0), from
 * the asm of that function (Moji_start_slot_message.s, store by store); `text` is the text address, the three words +0x14, +0x48, +0x6C */
static inline void ri_started(u32 rec, u32 text) {
    static const struct {
        u8 off;
        u8 val;
    } T[] = {{0x00, 0}, {0x01, 0}, {0x02, 0}, {0x03, 0x80}, {0x04, 0}, {0x05, 0}, {0x08, 0}, {0x09, 0}, {0x0A, 0}, {0x0B, 0}, {0x0C, 0}, {0x0D, 0}, {0x0E, 0}, {0x0F, 0},
             {0x38, 0}, {0x39, 0}, {0x3A, 2}, {0x3B, 0}, {0x3C, 0}, {0x3D, 3}, {0x3E, 0}, {0x3F, 1}, {0x44, 0}, {0x45, 0}, {0x46, 0}, {0x47, 0},
             {0x70, 0}, {0x71, 0}, {0x72, 0}, {0x73, 0}, {0x78, 0x80}, {0x7D, 0}, {0x7E, 0}, {0x7F, 0}, {0xBC, 0}, {0xBD, 0}, {0xBE, 0}, {0xBF, 0}, {0xC0, 0}, {0xC1, 0},
             {0xC2, 0xFF}, {0xC3, 0}};
    u32 i;

    for (i = 0; i < sizeof(T) / sizeof(T[0]); i++) {
        ri_set8(rec + T[i].off, T[i].val);
    }
    ri_set32(rec + 0x14, text);
    ri_set32(rec + 0x48, text);
    ri_set32(rec + 0x6C, text);
}

#endif
