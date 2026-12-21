/* DATA-OK: test fixture, not game data (scratchpad offsets and synthetic values only). */
/* Fixture of the card-screen tests (Card_choose_card.c, Card_load_slots.c, Card_format_step.c, ...; Group C of the card design, docs/pc-card.md "T8"): an image of
 * `ps1ram` windows (the bytes the screen functions and the callees they run for real read and write), the accessors the models use, and the models of the two
 * helpers every screen calls first, written from their asm in the asm's load/store order: Moji_work_stop_all (clears the five text slots) and Moji_start_slot_message
 * (starts a text; its own test is Moji_start_slot_message.c), and Cd_enqueue_2(0, 1, 0). The callees run for real in the call under test (production C); the models
 * only predict what they leave behind. The windows are registered per test; every byte of every window is compared after the call, so a collateral store of
 * the function under test or of a callee shows. */
#ifndef SCREENFIX_H
#define SCREENFIX_H

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "functest.h"

#include <stdio.h>
#include <string.h>

#define SF_MAXWIN 24
#define SF_BUF 0x6000u

typedef struct {
    u32 n, used;
    u32 lo[SF_MAXWIN], len[SF_MAXWIN], at[SF_MAXWIN];
    u8 buf[SF_BUF];
} SfImg;

/* a flawed model may leave the windows (a difference, not a test error): with sf_quiet set an access outside every window reads 0 and writes nothing */
static int sf_quiet;
static u32 sf_oob; /* the accesses outside the windows, the halfword/word accesses at a misaligned address (an address error on the R3000: byte accesses are unrestricted) and, in mojiprim.h, pointer values that are not KSEG0/KSEG1: a run that has any is not a valid run */
static void sf_align(u32 off, u32 mask) {
    if ((off & mask) != 0) {
        sf_oob++;
    }
}
static u32 sf_state = 0x66764u;
static u32 sf_rng(void) {
    sf_state ^= sf_state << 13;
    sf_state ^= sf_state >> 17;
    sf_state ^= sf_state << 5;
    return sf_state;
}

static void sf_reset(SfImg *m) {
    m->n = 0;
    m->used = 0;
}
static void sf_add(SfImg *m, u32 lo, u32 len) {
    FT_CHECK(m->n < SF_MAXWIN && m->used + len <= SF_BUF);
    m->lo[m->n] = lo;
    m->len[m->n] = len;
    m->at[m->n] = m->used;
    m->used += len;
    m->n++;
}
static u8 *sf_p(SfImg *m, u32 off) {
    u32 w;

    for (w = 0; w < m->n; w++) {
        if (off >= m->lo[w] && off < m->lo[w] + m->len[w]) {
            return m->buf + m->at[w] + (off - m->lo[w]);
        }
    }
    return NULL;
}
static u8 sf_ld8(SfImg *m, u32 off) {
    u8 *p = sf_p(m, off);

    if (p == NULL) {
        sf_oob++;
    }
    if (p == NULL && !sf_quiet) {
        fprintf(stderr, "screenfix: load outside the windows: 0x%X\n", off);
        FT_CHECK(0);
    }
    return p ? *p : 0;
}
static u16 sf_ld16(SfImg *m, u32 off) {
    sf_align(off, 1u);
    return (u16)(sf_ld8(m, off) | (sf_ld8(m, off + 1) << 8));
}
static u32 sf_ld32(SfImg *m, u32 off) {
    sf_align(off, 3u);
    return (u32)sf_ld16(m, off) | ((u32)sf_ld16(m, off + 2) << 16);
}
static void sf_st8(SfImg *m, u32 off, u8 v) {
    u8 *p = sf_p(m, off);

    if (p == NULL) {
        sf_oob++;
    }
    if (p == NULL && !sf_quiet) {
        fprintf(stderr, "screenfix: store outside the windows: 0x%X\n", off);
        FT_CHECK(0);
    }
    if (p) {
        *p = v;
    }
}
static void sf_st16(SfImg *m, u32 off, u16 v) {
    sf_align(off, 1u);
    sf_st8(m, off, (u8)v);
    sf_st8(m, off + 1, (u8)(v >> 8));
}
static void sf_st32(SfImg *m, u32 off, u32 v) {
    sf_align(off, 3u);
    sf_st16(m, off, (u16)v);
    sf_st16(m, off + 2, (u16)(v >> 16));
}
static void sf_random(SfImg *m) {
    u32 i;

    for (i = 0; i < m->used; i++) {
        m->buf[i] = (u8)sf_rng();
    }
}
static void sf_to_ram(SfImg *m) {
    u32 w;

    for (w = 0; w < m->n; w++) {
        memcpy(ps1ram + m->lo[w], m->buf + m->at[w], m->len[w]);
    }
}
/* ALL of ps1ram AND the whole scratchpad against the expectation (finding 2 of the T8 r1 review, finding 1 of the T8f r1 review, both findings of the T8f r2 review):
 * `sf_shadow` / `sf_shadow_sp` are the pre-images of the whole 2 MiB and of the 8 KiB of `g_scratch`, taken by sf_snapshot() once the test's own setup is done
 * (sf_snapshot_scratch() takes the scratchpad alone, for a test that gives it new contents per case).
 * Three separate things: DETECTION is sf_find() (RAM against the shadow, the scratchpad against its shadow: 0 equal, else the first differing offset + 1, RAM first,
 * the scratchpad as PS1_RAM_SIZE + offset + 1) and nothing else; RESTORATION is sf_restore() (RAM and the scratchpad back to the shadow); sf_diff() is the oracle the
 * tests call: it overlays the expected windows on the shadow, runs sf_find(), restores after a difference (so one finding does not cascade into the next case) and,
 * on a successful comparison, runs the controls THROUGH sf_find() itself: one stray byte of RAM (0x1EFFFF, outside every window of every test) and one of the
 * scratchpad (0x1FFF) are flipped in turn, sf_find() must return exactly that byte's offset + 1 (the position of the injected byte, not just "a difference"), and the
 * byte is put back. A comparison that no longer looks at the byte stops the test. */
#define SF_STRAY 0x001EFFFFu
#define SF_SP_STRAY 0x1FFFu
static u8 sf_shadow[PS1_RAM_SIZE];
static u8 sf_shadow_sp[PS1_SCRATCH_SIZE];
static int sf_have_shadow;
static void sf_snapshot_scratch(void) {
    memcpy(sf_shadow_sp, g_scratch, PS1_SCRATCH_SIZE);
}
static void sf_snapshot(void) {
    memcpy(sf_shadow, ps1ram, PS1_RAM_SIZE);
    sf_snapshot_scratch();
    sf_have_shadow = 1;
}
/* the scratchpad against a pre-image: 0 equal, else the first differing offset + 1 (the literal rows keep their own pre-image per call and use this) */
static u32 sf_sp_find(const u8 *pre) {
    u32 i;

    if (memcmp(g_scratch, pre, PS1_SCRATCH_SIZE) != 0) {
        for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
            if (g_scratch[i] != pre[i]) {
                return i + 1;
            }
        }
    }
    return 0;
}
/* the detection: RAM and the scratchpad against the shadows */
static u32 sf_find(void) {
    u32 i;

    if (memcmp(ps1ram, sf_shadow, PS1_RAM_SIZE) != 0) {
        for (i = 0; i < PS1_RAM_SIZE; i++) {
            if (ps1ram[i] != sf_shadow[i]) {
                return i + 1;
            }
        }
    }
    i = sf_sp_find(sf_shadow_sp);
    return i ? PS1_RAM_SIZE + i : 0;
}
static void sf_restore(void) {
    memcpy(ps1ram, sf_shadow, PS1_RAM_SIZE);
    memcpy(g_scratch, sf_shadow_sp, PS1_SCRATCH_SIZE);
}
static u32 sf_diff(SfImg *want) {
    u32 w, d;

    FT_CHECK(sf_have_shadow);
    for (w = 0; w < want->n; w++) {
        memcpy(sf_shadow + want->lo[w], want->buf + want->at[w], want->len[w]);
    }
    d = sf_find();
    if (d != 0) {
        sf_restore();
        return d;
    }
    ps1ram[SF_STRAY] ^= 0x01u;
    d = sf_find();
    ps1ram[SF_STRAY] ^= 0x01u;
    FT_CHECK(d == SF_STRAY + 1u);
    g_scratch[SF_SP_STRAY] ^= 0x01u;
    d = sf_find();
    g_scratch[SF_SP_STRAY] ^= 0x01u;
    FT_CHECK(d == PS1_RAM_SIZE + SF_SP_STRAY + 1u);
    return 0;
}
/* two images of the same windows: 0 equal, else the offset of the first difference + 1 */
static __attribute__((unused)) u32 sf_diff_img(SfImg *a, SfImg *b) {
    u32 w, i;

    for (w = 0; w < a->n; w++) {
        for (i = 0; i < a->len[w]; i++) {
            if (a->buf[a->at[w] + i] != b->buf[b->at[w] + i]) {
                return a->lo[w] + i + 1;
            }
        }
    }
    return 0;
}

/* ---- the offsets every screen test shares ---- */
#define SF_REC 0x000BB6B8u /* Moji_work: the five 0xC4-byte text slots */
#define SF_RECLEN 0xC4u
#define SF_REC4 0x000BB9C8u
#define SF_H_BBA8A 0x000BBA8Au
#define SF_Q 0x000A3A40u /* Cd_request_queue */
#define SF_TAILW 0x000989A4u
#define SF_FLAGS 0x00098A58u /* D_80098A58, the text slots' flag word */
#define SF_CHOSEN 0x00098A48u /* Card_selected_port */
#define SF_BLOCK 0x00098824u /* Frame_skip_scene_draw */
#define SF_WORK 0x00098910u /* the screens' work block */

/* the windows of the text helpers: the five slots, the CD queue and its tail word, D_80098A58/Card_selected_port and Frame_skip_scene_draw with neighbours */
static __attribute__((unused)) void sf_add_text_windows(SfImg *m) {
    sf_add(m, SF_REC - 0x20u, 5u * SF_RECLEN + 0x40u);
    sf_add(m, SF_Q, 0x100u);
    sf_add(m, 0x00098990u, 0x20u);
    sf_add(m, 0x00098A40u, 0x30u);
    sf_add(m, 0x00098810u, 0x30u);
}
/* a queue without kind-2 records of arg8 1 (the removal scan of Cd_enqueue_2 has nothing to remove until a call of its own adds one), tail 1..5 records in */
static __attribute__((unused)) void sf_queue_random(SfImg *m) {
    u32 i, k;

    for (i = 0; i < 0x100u; i += 16) {
        k = sf_rng() % 8u;
        if (k == 2) {
            k = 6;
        }
        sf_st32(m, SF_Q + i, k);
    }
    sf_st32(m, SF_TAILW, PS1_KSEG0_BASE + SF_Q + (1u + sf_rng() % 5u) * 0x10u);
}

/* Cd_enqueue_2(0, 1, 0): records past the first of kind 2 and arg8 1 are removed (later ones move up, the tail moves back), then {2, 0, 1, 0} at the tail */
static void sf_enq(SfImg *m) {
    u32 t, p, d, end;

    for (p = SF_Q + 0x10u; p < sf_ld32(m, SF_TAILW) - PS1_KSEG0_BASE; p += 0x10u) {
        if (sf_ld32(m, p) == 2 && sf_ld32(m, p + 8) == 1) {
            end = sf_ld32(m, SF_TAILW) - PS1_KSEG0_BASE;
            for (d = p; d + 0x10u < end; d += 0x10u) {
                sf_st32(m, d, sf_ld32(m, d + 0x10));
                sf_st32(m, d + 4, sf_ld32(m, d + 0x14));
                sf_st32(m, d + 8, sf_ld32(m, d + 0x18));
                sf_st32(m, d + 12, sf_ld32(m, d + 0x1C));
            }
            sf_st32(m, SF_TAILW, sf_ld32(m, SF_TAILW) - 0x10u);
        }
    }
    t = sf_ld32(m, SF_TAILW);
    sf_st32(m, t - PS1_KSEG0_BASE, 2);
    sf_st32(m, t - PS1_KSEG0_BASE + 4, 0);
    sf_st32(m, t - PS1_KSEG0_BASE + 8, 1);
    sf_st32(m, t - PS1_KSEG0_BASE + 12, 0);
    sf_st32(m, SF_TAILW, t + 0x10u);
}

/* the asm of Moji_work_stop_all (read from the matching build's object): for the five records in order: the flags word is loaded, then 0 stored to it, then the
 * halfword 0xFF to +0xC2; the OR of the old flags is tested with 0x40000 after the loop (one Cd_enqueue_2(0, 1, 0)), then D_80098A58 := 0. */
static __attribute__((unused)) void sf_53A30(SfImg *m) {
    u32 i, acc = 0, f, r;

    for (i = 0; i < 5; i++) {
        r = SF_REC + i * SF_RECLEN;
        f = sf_ld32(m, r);
        sf_st32(m, r, 0);
        sf_st16(m, r + 0xC2, 0xFF);
        acc |= f;
    }
    if ((acc & 0x40000u) != 0) {
        sf_enq(m);
    }
    sf_st32(m, SF_FLAGS, 0);
}

/* the asm of Moji_start_slot_message for entry -1 (the text itself, no table), in the asm's order (see Moji_start_slot_message.c); returns the result */
static __attribute__((unused)) s32 sf_start_text(SfImg *m, s32 slot, u32 text) {
    u32 r = SF_REC + (u32)slot * SF_RECLEN, colour, w6c, v;

    if ((sf_ld32(m, SF_FLAGS) & 0x400000u) != 0) {
        return 0;
    }
    if (sf_ld32(m, SF_BLOCK) != 0) {
        return 0;
    }
    if ((sf_ld32(m, r) & 0x40000u) != 0) {
        sf_enq(m);
    }
    if (slot != 4) {
        if ((sf_ld32(m, SF_REC4) & 0x40000u) != 0) {
            sf_enq(m);
        }
        sf_st32(m, SF_REC4, 0);
        sf_st16(m, SF_H_BBA8A, 0xFF);
    }
    sf_st32(m, r, 0x80000000u);
    sf_st8(m, r + 0x3F, 1);
    sf_st8(m, r + 0x3E, 0);
    colour = sf_ld8(m, r + 0x3E);
    sf_st16(m, r + 0xC2, 0xFF);
    sf_st16(m, r + 4, 0);
    sf_st16(m, r + 8, 0);
    sf_st16(m, r + 0xA, 0);
    sf_st16(m, r + 0xC, 0);
    sf_st16(m, r + 0xE, 0);
    sf_st8(m, r + 0x3C, (u8)colour);
    sf_st32(m, r + 0x48, text);
    sf_st32(m, r + 0x6C, text);
    sf_st32(m, r + 0x44, 0);
    colour = sf_ld8(m, r + 0x3E);
    w6c = sf_ld32(m, r + 0x6C);
    sf_st8(m, r + 0x3A, 2);
    sf_st8(m, r + 0x3D, 3);
    sf_st8(m, r + 0x71, 0);
    sf_st8(m, r + 0x72, 0);
    sf_st8(m, r + 0x73, 0);
    sf_st8(m, r + 0x7D, 0);
    sf_st8(m, r + 0x7E, 0);
    sf_st8(m, r + 0x7F, 0);
    sf_st8(m, r + 0x3B, 0);
    sf_st8(m, r + 0x78, 0x80);
    sf_st8(m, r + 0x70, (u8)colour);
    v = sf_ld32(m, SF_FLAGS);
    sf_st16(m, r + 0xC0, 0);
    sf_st16(m, r + 0xBE, 0);
    sf_st16(m, r + 0x38, 0);
    sf_st16(m, r + 0xBC, 0);
    sf_st32(m, r + 0x14, w6c);
    v |= 0x80000000u;
    v |= (u32)((s32)0x08000000 >> slot);
    sf_st32(m, SF_FLAGS, v);
    return 1;
}

#endif
