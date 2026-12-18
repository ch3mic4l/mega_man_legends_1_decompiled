/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, record fields and sizes derived by hand from the asm. */
/* Test of the FUNCTIONAL `Cd_state_read_chunks` (src/main/game_80017618.c), the loader's chunk dispatcher, against a model of its asm (Cd_state_read_chunks.s of the matching
 * build's split, transcribed below in its own order, not taken from the C):
 *
 *   - Cd_state (`sltiu 5`: 5 and above do nothing) 0..2 fall through: 0 pauses the drive when Cd_drive_paused is 0 and counts on; 1 returns while it is 0, else
 *     Cd_set_mode(0xA0) and counts on; 2 counts the delay Cd_state_ticks down (returns) or opens the request's file (the word +4 of the record Cd_cur_request points at),
 *     clears D_800988D0, Cd_ring_read_slot and Cd_state_ticks and counts on; 3 counts Cd_state_ticks up (0x96: error bit 2, return) and consumes the ring while the slot's flag is
 *     1; 4 finishes the request;
 *   - the consumer: the sub-state Cd_chunk_substate (`sltiu 10`, others only step the ring) 0 reads the record header (type -1: Cd_state 4 and return, the flag left
 *     set), stores the type, the byte and sector counts and per type the parameters, sets the sub-state to type + 1 (types 4, 9, 10: the image goes out at once,
 *     sub-state 0); 1, 8, 9 copy data (0x800 bytes by Memory_copy_blocks32, the rest byte by byte, 8 and 9 only when their flag byte is set); 2 and 4 send one 32 x 32
 *     block per sector by LoadImage; 6 is the sound bank (header copy by Memory_copy_words and SsVabOpenHeadSticky, then SsVabTransBodyPartly until it answers the
 *     bank's own id, SsVabTransCompleted(1) after each); every sector clears its flag and steps Cd_ring_read_slot (10 wraps to 0).
 *
 * The four CD routines, Sound_stop_used_slots and the five library calls are recorded (ft_hook_ldr, wraps.c), with Cd_state, the sub-state and the ring index at the
 * call and the rectangle LoadImage is given; the copy routines run for real in both runs. The model's and the C's whole RAM and call logs must agree, on
 * literal rows (their results written out here by hand) and on random scenes from every Cd_state, sub-state and record type. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void Cd_state_read_chunks(void);
void Memory_copy_words(s32 *src, s32 *dst, s32 count);
void Memory_copy_blocks16(void *src, void *dst, s32 count);
void Memory_copy_blocks32(void *src, void *dst, s32 blocks);

#define D7A8 0x0987A8u   /* Cd_ring_read_slot: the ring slot being consumed */
#define D828 0x098828u   /* Cd_state_ticks: the delay / timeout counter */
#define D868 0x098868u   /* Cd_image_marked_pages: the image pages marked */
#define D8D0 0x0988D0u
#define D958 0x098958u
#define D964 0x098964u
#define ERRF 0x09896Cu   /* Cd_error_flags */
#define STATE 0x0989C4u  /* Cd_state */
#define SUB 0x0989C8u    /* Cd_chunk_substate */
#define TYPE 0x098A54u   /* Cd_chunk_type */
#define CUR 0x098A84u    /* Cd_cur_request */
#define SEQS 0x098AD0u   /* the four 8-byte sequence slots */
#define FLAGS 0x098B38u  /* Cd_ring_flags */
#define RECT_ 0x09BE48u  /* Cd_image_rect */
#define IMG 0x0AD168u    /* D_800AD168 */
#define RING 0x0B5DB0u   /* Cd_sector_ring */
#define SND 0x0C1CC8u    /* the five 8-byte bank slots */
#define W 0x0C5604u      /* the work block Cd_chunk_work */
#define SEQA 0x13B000u   /* SEQ_AREA */
#define VABA 0x14B000u   /* VAB_AREA */
#define DST 0x1A0000u    /* the plain copies' target window */
#define REQ 0x1A8000u    /* the request record */
#define K0 PS1_KSEG0_BASE

typedef struct {
    int kind;
    long long a, b, c;
    u32 state, sub, slot;
    u8 rect[8];
} Ev;

#define NEV 48
static Ev ev[NEV];
static u32 nev;
static u32 trans_mask; /* bit k: the k-th SsVabTransBodyPartly answers the bank's id */
static u32 ntrans;
static s16 open_ret;
static u8 *keep, *img_model;
static Ev ev_model[NEV];
static u32 nev_model;

static u32 r32(u32 o) {
    u32 v;
    memcpy(&v, ps1ram + (o & PS1_RAM_MASK), 4);
    return v;
}
static u32 r16(u32 o) {
    u16 v;
    memcpy(&v, ps1ram + (o & PS1_RAM_MASK), 2);
    return v;
}
static u32 r8(u32 o) {
    return ps1ram[o & PS1_RAM_MASK];
}
static void w32(u32 o, u32 v) {
    memcpy(ps1ram + (o & PS1_RAM_MASK), &v, 4);
}
static void w16(u32 o, u32 v) {
    u16 h = (u16)v;
    memcpy(ps1ram + (o & PS1_RAM_MASK), &h, 2);
}
static void w8(u32 o, u32 v) {
    ps1ram[o & PS1_RAM_MASK] = (u8)v;
}
static u8 *host(u32 a) {
    return ps1ram + (a & PS1_RAM_MASK);
}

/* one call: the C's come through the hook (host pointers), the model's straight here (RAM offsets) */
static long long note(int kind, long long a, long long b, long long c) {
    long long ret = 0;

    if (nev < NEV) {
        Ev *e = &ev[nev];

        memset(e, 0, sizeof(*e));
        e->kind = kind;
        e->a = a;
        e->b = b;
        e->c = c;
        e->state = r32(STATE);
        e->sub = r32(SUB);
        e->slot = r32(D7A8);
        if (kind == FTL_LOADIMAGE) {
            memcpy(e->rect, ps1ram + RECT_, 8);
        }
    }
    nev++;
    if (kind == FTL_VABOPEN) {
        ret = open_ret;
    } else if (kind == FTL_VABTRANS) {
        ret = ((trans_mask >> (ntrans & 31)) & 1) ? c : (s16)(c ^ 0x55);
        ntrans++;
    }
    return ret;
}
static long long off_of(long long p) {
    return (long long)((u8 *)(intptr_t)p - ps1ram);
}
static long long hook(int kind, long long a, long long b, long long c) {
    if (kind == FTL_LOADIMAGE) {
        a = off_of(a);
        b = off_of(b);
    } else if (kind == FTL_VABOPEN || kind == FTL_VABTRANS) {
        a = off_of(a);
    }
    return note(kind, a, b, c);
}

static u32 page_row(u32 y) {
    u32 v1 = y & 0x100;

    return y + (v1 >> 4) - 0xF0 - v1;
}

/* the model: the asm's branches and stores, RAM offsets for addresses */
static void model(void) {
    u32 st = r32(STATE), v, slot, rec, type, x, k, a2, n;

    if (st >= 5) {
        return;
    }
    switch (st) {
    case 0:
        if (r8(D964) == 0) {
            note(FTL_PAUSE, 0, 0, 0);
        }
        w32(STATE, r32(STATE) + 1);
        /* fall through */
    case 1:
        if (r8(D964) == 0) {
            return;
        }
        note(FTL_MODE, 0xA0, 0, 0);
        w32(STATE, r32(STATE) + 1);
        /* fall through */
    case 2:
        v = r32(D828);
        if (v != 0) {
            w32(D828, v - 1);
            return;
        }
        note(FTL_OPEN, (s32)r32(r32(CUR) + 4), 0, 0);
        v = r32(STATE);
        w8(D8D0, 0);
        w32(D7A8, 0);
        w32(D828, 0);
        w32(STATE, v + 1);
        /* fall through */
    case 3:
        v = r32(D828) + 1;
        w32(D828, v);
        if (v == 0x96) {
            w8(ERRF, r8(ERRF) | 2);
            return;
        }
        if (r8(FLAGS + r32(D7A8)) != 1) {
            return;
        }
        do {
            slot = r32(D7A8);
            rec = RING + (slot << 11);
            switch (r32(SUB)) {
            case 0:
                type = r32(rec);
                w32(TYPE, type);
                if (type == 0xFFFFFFFFu) {
                    w32(STATE, 4);
                    return;
                }
                w32(W, r32(rec + 4));
                w32(W + 4, r32(rec + 8));
                switch (type) {
                case 0:
                    v = r32(W + 4);
                    w32(W + 8, r32(rec + 0xC));
                    w32(W + 4, v - 1);
                    break;
                case 1:
                    for (k = 0; k < 8; k++) {
                        w32(W + 8 + k * 4, r32(rec + 0xC + k * 4));
                    }
                    w32(W + 0x34, 0);
                    w32(W + 0x30, 0);
                    if (r32(rec + 0xC) != 0xFFFFFFFFu) {
                        x = r32(rec + 0xC);
                        if (x < 0x140) {
                            n = ((r32(rec + 0x18) * r32(rec + 0x14)) >> 4) << 1;
                            Memory_copy_blocks16(host(rec + 0x100), host(IMG + ((x + (page_row(r32(rec + 0x10)) << 8)) << 1)), (s32)n);
                            w32(D868, r32(D868) | (1u << (page_row(r32(rec + 0x10)) & 31)));
                        } else {
                            w16(RECT_, x);
                            w16(RECT_ + 2, r32(rec + 0x10));
                            w16(RECT_ + 4, r32(rec + 0x14));
                            w16(RECT_ + 6, r32(rec + 0x18));
                            note(FTL_LOADIMAGE, RECT_, rec + 0x100, 0);
                        }
                    }
                    w16(RECT_ + 4, 0x20);
                    w16(RECT_ + 6, 0x20);
                    w32(W + 4, r32(W + 4) - 1);
                    break;
                case 3:
                    for (k = 0; k < 4; k++) {
                        w32(W + 8 + k * 4, r32(rec + 0xC + k * 4));
                    }
                    w32(W + 0x34, 0);
                    w32(W + 0x30, 0);
                    w16(RECT_ + 4, 0x20);
                    w16(RECT_ + 6, 0x20);
                    break;
                case 4:
                case 9:
                case 10:
                    x = r32(rec + 0xC);
                    if (x < 0x100) {
                        n = ((r32(rec + 0x18) * r32(rec + 0x14)) >> 4) << 1;
                        Memory_copy_blocks16(host(rec + 0x100), host(IMG + ((x + (page_row(r32(rec + 0x10)) << 8)) << 1)), (s32)n);
                        w32(D868, r32(D868) | (1u << (page_row(r32(rec + 0x10)) & 31)));
                    } else {
                        w16(RECT_, x);
                        w16(RECT_ + 2, r32(rec + 0x10));
                        if (r32(TYPE) != 10) {
                            w16(RECT_ + 4, r32(rec + 0x14));
                            w16(RECT_ + 6, r32(rec + 0x18));
                        } else {
                            w16(RECT_ + 4, 0x40);
                            w16(RECT_ + 6, (r32(rec + 0x14) * r32(rec + 0x18)) >> 6);
                        }
                        note(FTL_LOADIMAGE, RECT_, rec + 0x100, 0);
                    }
                    w32(SUB, 0);
                    goto next;
                case 5:
                    for (k = 0; k < 4; k++) {
                        w32(W + 8 + k * 4, r32(rec + 0xC + k * 4));
                    }
                    w8(W + 0x1C, 1);
                    w32(W + 0x18, r32(rec + 0xC) * 0x1820 + VABA + K0);
                    if (r32(rec + 0xC) == 4) {
                        if (r8(SND + 0x22) == r32(rec + 0x10)) {
                            w8(W + 0x1C, 0);
                        }
                        if (r32(D958) & 0x800) {
                            w8(W + 0x1C, 1);
                            note(FTL_B33C, 0, 0, 0);
                        }
                    }
                    if (r8(W + 0x1C) == 1) {
                        w8(SND + r32(rec + 0xC) * 8 + 2, r32(rec + 0x10));
                        w32(SND + r32(rec + 0xC) * 8 + 4, r32(rec + 0x14));
                        v = (u32)(s16)r16(SND + r32(rec + 0xC) * 8);
                        if (v != 0xFFFFFFFFu) {
                            note(FTL_VABCLOSE, (s16)v, 0, 0);
                        }
                    }
                    w32(W + 4, r32(W + 4) - 1);
                    break;
                case 7:
                    v = r32(rec + 0x14) + SEQA + K0;
                    w32(SEQS + 4 + r32(rec + 0xC) * 8, v);
                    w32(W + 0x10, v);
                    w8(W + 0x14, 0);
                    if (r8(SEQS + r32(rec + 0xC) * 8) != r32(rec + 0x10)) {
                        w8(SEQS + r32(rec + 0xC) * 8, r32(rec + 0x10));
                        w8(W + 0x14, 1);
                    }
                    break;
                case 8:
                    v = r32(rec + 0x18) + SEQA + K0;
                    w32(SEQS + 4 + r32(rec + 0xC) * 8, v);
                    w32(W + 0x14, v);
                    w8(W + 0x18, 0);
                    if (r8(SEQS + r32(rec + 0xC) * 8) != r32(rec + 0x10)) {
                        w8(SEQS + r32(rec + 0xC) * 8, r32(rec + 0x10));
                        w8(SEQS + 1 + r32(rec + 0xC) * 8, r32(rec + 0x14));
                        w8(W + 0x18, 1);
                    }
                    break;
                default:
                    break;
                }
                w32(SUB, r32(TYPE) + 1);
                break;
            case 1:
                if (r32(W) >= 0x800) {
                    Memory_copy_blocks32(host(rec), host(r32(W + 8)), 0x40);
                    w32(W, r32(W) - 0x800);
                    w32(W + 8, r32(W + 8) + 0x800);
                } else {
                    a2 = r32(W + 8);
                    if (r32(W) != 0) {
                        do {
                            w8(a2++, r8(rec++));
                            v = r32(W) - 1;
                            w32(W, v);
                        } while (v != 0);
                    }
                }
                v = r32(W + 4) - 1;
                w32(W + 4, v);
                if (v == 0) {
                    w32(SUB, 0);
                }
                break;
            case 2:
            case 4:
                if (r32(SUB) == 2) {
                    w16(RECT_, r32(W + 0x18) + (r32(W + 0x30) << 5));
                    w16(RECT_ + 2, r32(W + 0x1C) + (r32(W + 0x34) << 5));
                } else {
                    w16(RECT_, r32(W + 8) + (r32(W + 0x30) << 5));
                    w16(RECT_ + 2, r32(W + 0xC) + (r32(W + 0x34) << 5));
                }
                note(FTL_LOADIMAGE, RECT_, rec, 0);
                v = r32(W + 0x30) + 1;
                w32(W + 0x30, v);
                if (v == (r32(SUB) == 2 ? r32(W + 0x20) >> 5 : r32(W + 0x10))) {
                    w32(W + 0x30, 0);
                    v = r32(W + 0x34) + 1;
                    w32(W + 0x34, v);
                    if (v == (r32(SUB) == 2 ? r32(W + 0x24) >> 5 : r32(W + 0x14))) {
                        w32(SUB, 0);
                    }
                }
                break;
            case 6:
                if (r8(W + 0x1C) == 0) {
                    v = r32(W + 4) - 1;
                    w32(W + 4, v);
                    if (v == 0) {
                        w32(SUB, 0);
                    }
                } else if ((s32)r32(W + 0x14) >= 0x800) {
                    Memory_copy_blocks32(host(rec), host(r32(W + 0x18)), 0x40);
                    w32(W + 0x18, r32(W + 0x18) + 0x800);
                    w32(W + 0x14, r32(W + 0x14) - 0x800);
                } else if (r32(W + 0x14) != 0) {
                    Memory_copy_words((s32 *)host(rec), (s32 *)host(r32(W + 0x18)), (s32)r32(W + 0x14) / 4);
                    w32(W + 0x14, 0);
                    k = r32(W + 8);
                    v = (u32)note(FTL_VABOPEN, k * 0x1820 + VABA, (s16)k, (s32)r32(W + 0x10));
                    w16(SND + k * 8, v);
                } else {
                    k = r32(W + 8);
                    v = (u32)note(FTL_VABTRANS, rec, 0x800, (s16)r16(SND + k * 8));
                    if ((s16)v == (s16)r16(SND + k * 8)) {
                        w32(SUB, 0);
                    }
                    note(FTL_VABDONE, 1, 0, 0);
                }
                break;
            case 8:
            case 9:
                n = r32(SUB) == 8 ? W + 0x10 : W + 0x14; /* the target word; its flag byte follows it */
                if (r32(W) >= 0x800) {
                    if (r8(n + 4) != 0) {
                        Memory_copy_blocks32(host(rec), host(r32(n)), 0x40);
                    }
                    w32(W, r32(W) - 0x800);
                    w32(n, r32(n) + 0x800);
                } else {
                    if (r8(n + 4) != 0) {
                        a2 = r32(n);
                        if (r32(W) != 0) {
                            do {
                                w8(a2++, r8(rec++));
                                v = r32(W) - 1;
                                w32(W, v);
                            } while (v != 0);
                        }
                    }
                    w32(SUB, 0);
                }
                break;
            default:
                break;
            }
        next:
            w8(FLAGS + r32(D7A8), 0);
            v = r32(D7A8) + 1;
            w32(D7A8, v);
            if (v == 10) {
                w32(D7A8, 0);
            }
        } while (r8(FLAGS + r32(D7A8)) == 1);
        return;
    case 4:
        note(FTL_FINISH, 0, 0, 0);
        return;
    }
}

static u32 rng = 0x1BB4C;
static u32 rnd(u32 n) {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return n ? rng % n : rng;
}

/* runs the model and the C from the same RAM; both must leave the same RAM and the same calls */
static u32 cases, ncmp;
static int run_both(const char *what) {
    u32 k;
    int same;

    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    nev = 0;
    ntrans = 0;
    model();
    nev_model = nev;
    memcpy(ev_model, ev, sizeof(ev));
    memcpy(img_model, ps1ram, PS1_RAM_SIZE);
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    nev = 0;
    ntrans = 0;
    Cd_state_read_chunks();
    same = nev == nev_model && memcmp(ps1ram, img_model, PS1_RAM_SIZE) == 0;
    for (k = 0; same && k < nev && k < NEV; k++) {
        same = memcmp(&ev[k], &ev_model[k], sizeof(Ev)) == 0;
    }
    if (!same) {
        u32 o;

        fprintf(stderr, "%s: C and model differ (calls %u vs %u)", what, nev, nev_model);
        for (o = 0; o < PS1_RAM_SIZE; o++) {
            if (ps1ram[o] != img_model[o]) {
                fprintf(stderr, ", first RAM byte 0x%06X: C %02X model %02X", o, ps1ram[o], img_model[o]);
                break;
            }
        }
        for (k = 0; k < nev && k < nev_model && k < NEV; k++) {
            if (memcmp(&ev[k], &ev_model[k], sizeof(Ev)) != 0) {
                fprintf(stderr, ", call %u: kind %d/%d a %llx/%llx b %llx/%llx c %llx/%llx", k, ev[k].kind, ev_model[k].kind, ev[k].a, ev_model[k].a, ev[k].b,
                        ev_model[k].b, ev[k].c, ev_model[k].c);
                break;
            }
        }
        fprintf(stderr, "\n");
    }
    FT_CHECK(same);
    cases++;
    ncmp++;
    return same;
}

/* a record header in ring slot `s`: type, bytes, sectors, up to eight parameters */
static void header(u32 s, u32 type, u32 bytes, u32 secs, const u32 *p, u32 np) {
    u32 k;

    w32(RING + s * 0x800, type);
    w32(RING + s * 0x800 + 4, bytes);
    w32(RING + s * 0x800 + 8, secs);
    for (k = 0; k < np; k++) {
        w32(RING + s * 0x800 + 0xC + k * 4, p[k]);
    }
}
static void fill_ring(void) {
    u32 k;

    for (k = 0; k < 10 * 0x800; k++) {
        ps1ram[RING + k] = (u8)rnd(0);
    }
}
static void base_state(void) {
    u32 k;

    for (k = D7A8; k < FLAGS + 0x10; k += 4) {
        w32(k, rnd(0));
    }
    for (k = 0; k < 0x38; k += 4) {
        w32(W + k, rnd(0));
    }
    for (k = 0; k < 0x28; k++) {
        w8(SND + k, rnd(0));
    }
    if (rnd(4) == 0) {
        w16(SND + rnd(5) * 8, 0xFFFF); /* a closed bank slot (v == -1): the sound bank record then skips SsVabClose (m7-finalaudit1) */
    }
    w32(CUR, REQ + K0);
    w32(REQ + 4, rnd(0));
    memset(ps1ram + FLAGS, 0, 10);
    w32(STATE, 3);
    w32(SUB, 0);
    w32(D828, 0);
    w32(D7A8, 0);
}

/* the parameters of a random header of `type` in slot `s` (every address inside its window, every count that a do-while copy takes at least 1) */
static void random_header(u32 s, u32 type) {
    u32 p[8], k;
    u32 bytes = (rnd(3) == 0 ? 0x800 * (1 + rnd(2)) : 0) + rnd(0x40);
    u32 secs = 1 + rnd(3);

    for (k = 0; k < 8; k++) {
        p[k] = rnd(0);
    }
    switch (type) {
    case 0: /* a target of any byte, but a word one when a whole chunk follows (the asm's copier moves words; a stray byte target is an address error) */
        p[0] = DST + K0 + (bytes >= 0x800 ? 4 * rnd(0x100) : rnd(0x400));
        break;
    case 1:
    case 4:
    case 9:
    case 10:
        /* a page column copied by Memory_copy_blocks16 (below 0x140 / 0x100) is even: its target is word-copied, an odd column an address error */
        p[0] = rnd(4) == 0 ? (type == 1 && rnd(2) ? 0xFFFFFFFFu : 0x100 + rnd(0x300)) : 2 * rnd(type == 1 ? 0xA0 : 0x80);
        if (type == 1 && p[0] < 0x140) {
            p[0] &= ~1u; /* type 1 word-copies up to 0x140: 0x100 + rnd(0x300) may be odd there (pc-san misaligned store, m7-finalaudit1) */
        }
        p[1] = (rnd(2) ? 0xF0 : 0x1E0) + rnd(16); /* page rows 0..15 */
        p[2] = 4 + rnd(13);
        p[3] = 4 + rnd(13);
        if (rnd(2)) { /* the image's size in pixels (w[8], w[9]): one to three blocks each way */
            p[6] = 0x20 * (1 + rnd(3)) + rnd(0x20);
            p[7] = 0x20 * (1 + rnd(3)) + rnd(0x20);
        }
        break;
    case 3:
        p[2] = 1 + rnd(3);
        p[3] = 1 + rnd(3);
        break;
    case 5:
        p[0] = rnd(5);
        p[1] = rnd(4) == 0 ? r8(SND + 0x22) : rnd(0x100);
        p[3] = rnd(3) == 0 ? 0 : (rnd(2) ? 0x800 * (1 + rnd(2)) : 0) + 4 * (1 + rnd(0x40));
        break;
    case 7:
    case 8:
        p[0] = rnd(4);
        p[1] = rnd(4) == 0 ? r8(SEQS + p[0] * 8) : rnd(0x100);
        p[2] = type == 7 ? (bytes >= 0x800 ? 4 * rnd(0x400) : rnd(0x1000)) : rnd(0x100); /* the target offsets: word ones before a whole chunk, as type 0 */
        p[3] = bytes >= 0x800 ? 4 * rnd(0x400) : rnd(0x1000);
        break;
    default:
        break;
    }
    header(s, type, bytes, secs, p, 8);
}

/* a random sub-state with work-block words that keep every target in its window */
static void random_sub(void) {
    u32 sub = rnd(3) ? 0 : rnd(12);

    w32(SUB, sub);
    w32(W, (rnd(3) == 0 ? 0x800 * (1 + rnd(2)) : 0) + rnd(0x40));
    w32(W + 4, 1 + rnd(3));
    switch (sub) {
    case 1: /* as random_header's type 0: a word target before a whole chunk */
        w32(W + 8, DST + K0 + (r32(W) >= 0x800 ? 4 * rnd(0x100) : rnd(0x400)));
        break;
    case 2:
        w32(W + 0x20, 0x20 * (1 + rnd(3)) + rnd(0x20));
        w32(W + 0x24, 0x20 * (1 + rnd(3)) + rnd(0x20));
        w32(W + 0x30, rnd(3));
        w32(W + 0x34, rnd(3));
        break;
    case 4:
        w32(W + 0x10, 1 + rnd(3));
        w32(W + 0x14, 1 + rnd(3));
        w32(W + 0x30, rnd(3));
        w32(W + 0x34, rnd(3));
        break;
    case 6:
        w32(W + 8, rnd(5));
        w32(W + 0x14, rnd(3) == 0 ? 0 : (rnd(2) ? 0x800 * (1 + rnd(2)) : 0) + 4 * (1 + rnd(0x40)));
        w32(W + 0x18, VABA + K0 + r32(W + 8) * 0x1820);
        w8(W + 0x1C, rnd(3) != 0);
        break;
    case 8:
        w32(W + 0x10, SEQA + K0 + (r32(W) >= 0x800 ? 4 * rnd(0x400) : rnd(0x1000))); /* a word target before a whole chunk, as case 1 */
        w8(W + 0x14, rnd(3) != 0);
        break;
    case 9:
        w32(W + 0x14, SEQA + K0 + (r32(W) >= 0x800 ? 4 * rnd(0x400) : rnd(0x1000)));
        w8(W + 0x18, rnd(3) != 0);
        break;
    default:
        break;
    }
}

static const u32 types[] = {0xFFFFFFFFu, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0x12345678};

void functest_Cd_state_read_chunks(void) {
    static u32 cnt_state[6], cnt_sub[12], cnt_type[14], cnt_calls;
    u32 i, j, k, s, n;

    keep = malloc(PS1_RAM_SIZE);
    img_model = malloc(PS1_RAM_SIZE);
    {
        u8 *orig = malloc(PS1_RAM_SIZE);

        memcpy(orig, ps1ram, PS1_RAM_SIZE);
        ft_hook_ldr = hook;

        /* literal row 1: a type-0 header in slot 8 (0x803 bytes, three sectors with the header itself, to DST + 0x10), a full data sector in 9 and three bytes of slot 0 */
        fill_ring();
        base_state();
        w32(D7A8, 8);
        {
            const u32 p[1] = {DST + K0 + 0x10};

            header(8, 0, 0x803, 3, p, 1);
        }
        ps1ram[FLAGS + 8] = ps1ram[FLAGS + 9] = ps1ram[FLAGS + 0] = 1;
        run_both("row 1");
        FT_CHECK(nev == 0);
        FT_CHECK(memcmp(ps1ram + DST + 0x10, ps1ram + RING + 9 * 0x800, 0x800) == 0);
        FT_CHECK(memcmp(ps1ram + DST + 0x810, ps1ram + RING, 3) == 0);
        FT_CHECK(r32(W) == 0 && r32(W + 4) == 0 && r32(W + 8) == DST + K0 + 0x810);
        FT_CHECK(r32(SUB) == 0 && r32(TYPE) == 0 && r32(D7A8) == 1 && r32(D828) == 1);
        FT_CHECK(ps1ram[FLAGS + 8] == 0 && ps1ram[FLAGS + 9] == 0 && ps1ram[FLAGS + 0] == 0);

        /* literal row 2: from state 0 with the drive ready: Cd_set_mode(0xA0), the file of the request, then an empty ring */
        base_state();
        w32(STATE, 0);
        w8(D964, 1);
        w32(REQ + 4, 0x2A);
        w32(D7A8, 5);
        w8(D8D0, 7);
        run_both("row 2");
        FT_CHECK(nev == 2 && ev[0].kind == FTL_MODE && ev[0].a == 0xA0 && ev[0].state == 1 && ev[1].kind == FTL_OPEN && ev[1].a == 0x2A && ev[1].state == 2);
        FT_CHECK(r32(STATE) == 3 && r32(D828) == 1 && r32(D7A8) == 0 && r8(D8D0) == 0);

        /* literal row 3: a type-10 image at x 0x200 (LoadImage, width 0x40, height 9 * 0x30 >> 6 = 6), then the end record */
        fill_ring();
        base_state();
        {
            const u32 p[4] = {0x200, 0x1F4, 9, 0x30};

            header(0, 10, 0, 1, p, 4);
        }
        w32(RING + 0x800, 0xFFFFFFFFu);
        ps1ram[FLAGS + 0] = ps1ram[FLAGS + 1] = 1;
        run_both("row 3");
        FT_CHECK(nev == 1 && ev[0].kind == FTL_LOADIMAGE && ev[0].a == RECT_ && ev[0].b == RING + 0x100);
        FT_CHECK(r16(RECT_) == 0x200 && r16(RECT_ + 2) == 0x1F4 && r16(RECT_ + 4) == 0x40 && r16(RECT_ + 6) == 6);
        FT_CHECK(r32(STATE) == 4 && r32(SUB) == 0 && r32(TYPE) == 0xFFFFFFFFu && r32(D7A8) == 1 && ps1ram[FLAGS] == 0 && ps1ram[FLAGS + 1] == 1);

        /* literal row 4: the timeout (0x95 + 1) sets error bit 2 and consumes nothing */
        base_state();
        w32(D828, 0x95);
        w8(ERRF, 0x41);
        ps1ram[FLAGS + 0] = 1;
        run_both("row 4");
        FT_CHECK(nev == 0 && r8(ERRF) == 0x43 && r32(D828) == 0x96 && ps1ram[FLAGS] == 1);

        /* random scenes */
        for (i = 0; i < 4000; i++) {
            fill_ring();
            base_state();
            w32(STATE, rnd(4) ? 3 : rnd(7));
            w8(D964, rnd(2));
            w32(D828, rnd(3) ? 0 : (rnd(2) ? 0x95 : rnd(4)));
            w32(D958, rnd(0));
            trans_mask = rnd(0);
            open_ret = (s16)rnd(0);
            random_sub();
            s = rnd(10);
            w32(D7A8, s);
            n = rnd(11);
            for (k = 0; k < 10; k++) {
                u32 t = types[rnd(sizeof(types) / sizeof(types[0]))];

                if (t == 0xFFFFFFFFu && rnd(3)) {
                    t = 0; /* fewer end records */
                }
                random_header(k, t);
                ps1ram[FLAGS + k] = 0;
            }
            for (k = 0; k < n; k++) {
                ps1ram[FLAGS + (s + k) % 10] = 1;
            }
            if (n < 10 && rnd(4) == 0) {
                ps1ram[FLAGS + (s + n) % 10] = 2; /* a flag other than 1 stops the walk too */
            }
            cnt_state[r32(STATE) < 5 ? r32(STATE) : 5]++;
            cnt_sub[r32(SUB) < 11 ? r32(SUB) : 11] += n != 0;
            for (k = 0; k < n; k++) {
                u32 t = r32(RING + ((s + k) % 10) * 0x800);

                for (j = 0; j < sizeof(types) / sizeof(types[0]); j++) {
                    cnt_type[j] += types[j] == t;
                }
            }
            if (!run_both("scene")) {
                break;
            }
            cnt_calls += nev;
        }
        ft_hook_ldr = NULL;
        memcpy(ps1ram, orig, PS1_RAM_SIZE);
        free(orig);
    }
    for (k = 0; k < 5; k++) {
        FT_CHECK(cnt_state[k] > 20);
    }
    for (k = 0; k < 10; k++) {
        if (k != 3 && k != 5 && k != 7) {
            FT_CHECK(cnt_sub[k] > 20);
        }
    }
    for (k = 0; k < sizeof(types) / sizeof(types[0]); k++) {
        FT_CHECK(cnt_type[k] > 100);
    }
    FT_CHECK(cases > 4000 && cnt_calls > 2000);
    free(keep);
    free(img_model);
}
