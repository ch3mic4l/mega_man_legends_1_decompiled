/* Equivalence test of the FUNCTIONAL `Sound_mixer_step` (src/main/game_80017618.c): the sound mixer, run once a frame. Its own-unit callees run for
 * real: Sound_step_mix_fade (the fade step, MATCHING) and Cd_enqueue_2 (C; its record is checked in the CD request queue). Its thirteen library
 * calls go to the recording hook of wraps.c (ft_hook_sndmix, FUNCTEST_FIXED_WRAPS), which logs each call in order with its arguments and
 * the word D_80098958 at the time of the call.
 * The expectation comes from the original asm (Sound_mixer_step.s and Sound_step_mix_fade.s of the matching build's split), read instruction by
 * instruction; C = Sound_control (the control record), B = the byte D_80098788 (the fade request bits), W = the word D_80098958:
 *
 *   - four fades, each `Sound_step_mix_fade(mode, &halfword)` (mode bit 0 steps the u16 down by the byte Sound_fade_step, else bit 1 up; clamped at
 *     (s16) <= 0 to 0 and >= 0x7F to 0x7F; 0 returned at a clamp or with no bit set). B is re-read from memory before each step: bits 0..1
 *     drive C+0xC (a 0 result clears them: B &= 0xFC), bits 2..3 C+0x10 (&= 0xF3), bits 4..5 C+0x12 (&= 0xCF); then W |= 0x400 and bits 6..7
 *     of the B read before it drive C+0xE: a 0 result re-reads B, calls Cd_enqueue_2(0, 1, 0) when bit 6 is set, and clears bits 6..7;
 *   - SsSetMVol(m, m): m = (s16)C+4 * (s16)C+0xC, divided by 127 (the multiply by 0x81020409: rounding toward zero), taken as s16;
 *   - when the u16 at C+2 has bit 15 clear: SsSetSerialVol(0, s, s) with s from C+6 and C+0xE the same way; then the four bytes C+0x14..0x17
 *     are 7F 7F 7F 7F when the signed byte Game_sound_mono is nonzero, else 7F 00 7F 00, and CdMix(C+0x14);
 *   - SsSetMono() when Game_sound_mono is nonzero, else SsSetStereo();
 *   - the four 8-byte slots at Sound_player_slots: a slot whose halfword +0 (lh) is -1, or whose signed byte +2 is -1, is skipped; else v from C+0xA
 *     and C+0x12 (the third fade's value after its step) as above, and func_80070634(acc, v, v) for mode 0, func_80070694(acc, byte +4 (lbu),
 *     v, v) otherwise;
 *   - W &= ~0x400; when the signed bytes C+0x18 and C+0x19 differ, func_80070974(0) and SsSetReservedVoice(C+0x18, lbu); C+0x19 = C+0x18;
 *   - the reverb, by the byte C+0x1A: 0 with the word C+0x1C different from C+0x20: SsUtSetReverbType(byte 0 of the record C+0x1C points to),
 *     SsUtReverbOn(), C+0x1B = 0x1E, C+0x1A += 1; 0 with them equal: nothing. 1: C+0x1B -= 1 (u8); at 0: when the record's byte 0 is nonzero,
 *     SsUtSetReverbDepth(byte 2, byte 2) and SsSetRVol(byte 1, byte 1); then C+0x1A = 0 and C+0x20 = C+0x1C. Any other value: nothing.
 *
 * Two independent expectations per case, neither calling the C: (1) `mx_by_construction()`, written from the description above with plain C
 * division; (2) `mx_asm_model()`, the asm's branches in order with its multiply-high division. Synthetic data in `ps1ram`: every byte of the
 * windows around the globals random (so a neighbour written by mistake is seen), the fields each case sets, the CD queue with one queued
 * record and the tail behind it. Every byte of the windows must be as predicted, the call log must be the predicted one (order, arguments,
 * W at the call), and CdMix must get the record's own address. Negative controls: a run whose prediction is perturbed (one log argument,
 * one RAM byte) must be reported as different, so the comparison is not vacuous. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Sound_mixer_step(void);

#define CTL 0x000AD140u   /* Sound_control */
#define BITS 0x00098788u  /* D_80098788 */
#define WORD 0x00098958u  /* D_80098958 */
#define STEP 0x00098840u  /* Sound_fade_step */
#define MONO 0x000C1B68u  /* Game_sound_mono */
#define SLOTS 0x00098AF8u /* Sound_player_slots, four 8-byte slots */
#define QUEUE 0x000A3A40u /* Cd_request_queue, 16 x 16 bytes */
#define TAIL 0x000989A4u  /* Cd_request_tail */
#define REVS 0x00123000u  /* the reverb records of the test (three bytes each, 8 apart) */

static const struct {
    u32 off, len;
} win[] = {{CTL - 0x10u, 0x50u}, {BITS - 8u, 0x10u}, {WORD - 8u, 0x10u}, {STEP - 8u, 0x10u}, {MONO - 8u, 0x10u},
           {SLOTS - 8u, 0x30u}, {QUEUE, 0x100u}, {TAIL - 4u, 0x0Cu}, {REVS - 8u, 0x30u}};
#define NWIN (sizeof(win) / sizeof(win[0]))
#define IMG_LEN 0x1FCu /* the sum of the windows' lengths */

typedef struct {
    u8 b[IMG_LEN];
} Img;

typedef struct {
    int kind;
    s32 a, b, c, d;
    u32 word; /* D_80098958 at the call */
} Call;

typedef struct {
    Call log[24];
    int n;
} Log;

static Img before, want_c, want_m;
static Log got, log_c, log_m;

/* the byte of `img` that holds PS1 RAM offset `off` (inside one of the windows) */
static u8 *mx_at(Img *img, u32 off) {
    u32 i, base = 0;

    for (i = 0; i < NWIN; i++) {
        if (off - win[i].off < win[i].len) {
            return &img->b[base + off - win[i].off];
        }
        base += win[i].len;
    }
    ps1_fatal("Sound_mixer_step test: offset 0x%06X is outside the windows", (unsigned)off);
}

static u32 rng_state = 0x1AEF0u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u8 mx_rd8(Img *m, u32 o) { return *mx_at(m, o); }
static u16 mx_rd16(Img *m, u32 o) { return (u16)(mx_rd8(m, o) | mx_rd8(m, o + 1) << 8); }
static u32 mx_rd32(Img *m, u32 o) { return (u32)mx_rd16(m, o) | (u32)mx_rd16(m, o + 2) << 16; }
static void mx_wr8(Img *m, u32 o, u32 v) { *mx_at(m, o) = (u8)v; }
static void mx_wr16(Img *m, u32 o, u32 v) { mx_wr8(m, o, v); mx_wr8(m, o + 1, v >> 8); }
static void mx_wr32(Img *m, u32 o, u32 v) { mx_wr16(m, o, v); mx_wr16(m, o + 2, v >> 16); }

static void mx_note(Log *l, Img *m, int kind, s32 a, s32 b, s32 c, s32 d) {
    if (l->n < 24) {
        Call *e = &l->log[l->n];

        e->kind = kind;
        e->a = a;
        e->b = b;
        e->c = c;
        e->d = d;
        e->word = mx_rd32(m, WORD);
    }
    l->n++;
}

/* ---- (1) by construction ---- */

static int fade_c(Img *m, int mode, u32 off) {
    s32 v = mx_rd16(m, off);
    u32 step = mx_rd8(m, STEP);

    if ((mode & 3) == 0) {
        return 0;
    }
    if (mode & 1) {
        v = (s16)(v - step);
        if (v <= 0) {
            mx_wr16(m, off, 0);
            return 0;
        }
    } else {
        v = (s16)(v + step);
        if (v >= 0x7F) {
            mx_wr16(m, off, 0x7F);
            return 0;
        }
    }
    mx_wr16(m, off, (u32)v);
    return 1;
}

static s16 scaled(Img *m, u32 level, u32 fade) {
    return (s16)((s16)mx_rd16(m, CTL + level) * (s16)mx_rd16(m, CTL + fade) / 127);
}

static void enqueue_2(Img *m) {
    u32 tail = mx_rd32(m, TAIL) & 0x1FFFFFu;

    mx_wr32(m, tail + 0, 2);
    mx_wr32(m, tail + 4, 0);
    mx_wr32(m, tail + 8, 1);
    mx_wr32(m, tail + 0xC, 0);
    mx_wr32(m, TAIL, mx_rd32(m, TAIL) + 0x10);
}

static void mx_by_construction(Img *m, Log *l) {
    static const u32 fade_of[4] = {0xC, 0x10, 0x12, 0xE};
    int k, mono;
    u8 b;

    l->n = 0;
    for (k = 0; k < 3; k++) {
        if (!fade_c(m, (mx_rd8(m, BITS) >> (2 * k)) & 3, CTL + fade_of[k])) {
            mx_wr8(m, BITS, mx_rd8(m, BITS) & ~(3u << (2 * k)));
        }
    }
    b = mx_rd8(m, BITS);
    mx_wr32(m, WORD, mx_rd32(m, WORD) | 0x400);
    if (!fade_c(m, b >> 6, CTL + fade_of[3])) {
        if (mx_rd8(m, BITS) & 0x40) {
            enqueue_2(m);
        }
        mx_wr8(m, BITS, mx_rd8(m, BITS) & 0x3F);
    }
    mx_note(l, m, FTS_MVOL, scaled(m, 4, 0xC), scaled(m, 4, 0xC), 0, 0);
    mono = (s8)mx_rd8(m, MONO) != 0;
    if (!(mx_rd16(m, CTL + 2) & 0x8000)) {
        mx_note(l, m, FTS_SERIALVOL, 0, scaled(m, 6, 0xE), scaled(m, 6, 0xE), 0);
        mx_wr8(m, CTL + 0x14, 0x7F);
        mx_wr8(m, CTL + 0x15, mono ? 0x7F : 0);
        mx_wr8(m, CTL + 0x16, 0x7F);
        mx_wr8(m, CTL + 0x17, mono ? 0x7F : 0);
        mx_note(l, m, FTS_CDMIX, 0x7F, mono ? 0x7F : 0, 0x7F, mono ? 0x7F : 0);
    }
    mx_note(l, m, mono ? FTS_MONO : FTS_STEREO, 0, 0, 0, 0);
    for (k = 0; k < 4; k++) {
        u32 s = SLOTS + 8u * k;
        s16 acc = (s16)mx_rd16(m, s);
        s8 mode = (s8)mx_rd8(m, s + 2);
        s16 v = scaled(m, 0xA, 0x12);

        if (acc == -1 || mode == -1) {
            continue;
        }
        if (mode == 0) {
            mx_note(l, m, FTS_70634, acc, v, v, 0);
        } else {
            mx_note(l, m, FTS_70694, acc, mx_rd8(m, s + 4), v, v);
        }
    }
    mx_wr32(m, WORD, mx_rd32(m, WORD) & ~0x400u);
    if (mx_rd8(m, CTL + 0x18) != mx_rd8(m, CTL + 0x19)) {
        mx_note(l, m, FTS_70974, 0, 0, 0, 0);
        mx_note(l, m, FTS_RESERVED, mx_rd8(m, CTL + 0x18), 0, 0, 0);
    }
    mx_wr8(m, CTL + 0x19, mx_rd8(m, CTL + 0x18));
    {
        u32 want = mx_rd32(m, CTL + 0x1C), rec = want & 0x1FFFFFu;

        if (mx_rd8(m, CTL + 0x1A) == 0 && want != mx_rd32(m, CTL + 0x20)) {
            mx_note(l, m, FTS_RVTYPE, mx_rd8(m, rec), 0, 0, 0);
            mx_note(l, m, FTS_RVON, 0, 0, 0, 0);
            mx_wr8(m, CTL + 0x1B, 0x1E);
            mx_wr8(m, CTL + 0x1A, 1);
        } else if (mx_rd8(m, CTL + 0x1A) == 1) {
            mx_wr8(m, CTL + 0x1B, mx_rd8(m, CTL + 0x1B) - 1);
            if (mx_rd8(m, CTL + 0x1B) == 0) {
                if (mx_rd8(m, rec) != 0) {
                    mx_note(l, m, FTS_RVDEPTH, mx_rd8(m, rec + 2), mx_rd8(m, rec + 2), 0, 0);
                    mx_note(l, m, FTS_RVOL, mx_rd8(m, rec + 1), mx_rd8(m, rec + 1), 0, 0);
                }
                mx_wr8(m, CTL + 0x1A, 0);
                mx_wr32(m, CTL + 0x20, want);
            }
        }
    }
}

/* ---- (2) the asm, branch by branch ---- */

/* Sound_step_mix_fade: a0 = mode, a1 = the halfword */
static s32 asm_fade(Img *m, u32 a0, u32 a1) {
    s32 v0 = 0, v1;

    if ((a0 & 3) == 0) {
        return 0;
    }
    v0 = 1;
    if (a0 & 1) {
        v1 = (u16)(mx_rd16(m, a1) - mx_rd8(m, STEP));
        mx_wr16(m, a1, (u32)v1);
        if ((s16)v1 > 0) {
            return v0;
        }
        mx_wr16(m, a1, 0);
        return 0;
    }
    v1 = (u16)(mx_rd16(m, a1) + mx_rd8(m, STEP));
    mx_wr16(m, a1, (u32)v1);
    if ((s16)v1 < 0x7F) {
        return v0;
    }
    mx_wr16(m, a1, 0x7F);
    return 0;
}

/* lh, lh, mult, mflo; mult by 0x81020409, mfhi; (hi + lo) >> 6, minus lo >> 31; sll/sra 16 */
static s32 asm_div(Img *m, u32 o1, u32 o2) {
    s32 lo = (s32)((u32)(s32)(s16)mx_rd16(m, CTL + o1) * (u32)(s32)(s16)mx_rd16(m, CTL + o2));
    s32 hi = (s32)(((long long)lo * (long long)(s32)0x81020409u) >> 32);
    s32 r = (s32)((u32)((hi + lo) >> 6) - (u32)(lo >> 31));

    return (s16)r;
}

static void mx_asm_model(Img *m, Log *l) {
    s32 a0, v0, v1, s0, s2;
    u32 s3, s0p;

    l->n = 0;
    if (asm_fade(m, mx_rd8(m, BITS) & 3, CTL + 0xC) == 0) {
        mx_wr8(m, BITS, mx_rd8(m, BITS) & 0xFC);
    }
    if (asm_fade(m, (mx_rd8(m, BITS) & 0xC) >> 2, CTL + 0x10) == 0) {
        mx_wr8(m, BITS, mx_rd8(m, BITS) & 0xF3);
    }
    if (asm_fade(m, (mx_rd8(m, BITS) & 0x30) >> 4, CTL + 0x12) == 0) {
        mx_wr8(m, BITS, mx_rd8(m, BITS) & 0xCF);
    }
    a0 = mx_rd8(m, BITS);
    mx_wr32(m, WORD, mx_rd32(m, WORD) | 0x400);
    if (asm_fade(m, (u32)a0 >> 6, CTL + 0xE) == 0) {
        if (mx_rd8(m, BITS) & 0x40) {
            enqueue_2(m);
        }
        mx_wr8(m, BITS, mx_rd8(m, BITS) & 0x3F);
    }
    a0 = asm_div(m, 4, 0xC);
    mx_note(l, m, FTS_MVOL, a0, a0, 0, 0);
    if ((mx_rd16(m, CTL + 2) & 0x8000) == 0) {
        s32 a1 = asm_div(m, 6, 0xE);

        mx_note(l, m, FTS_SERIALVOL, 0, a1, a1, 0);
        v0 = 0x7F;
        if ((s8)mx_rd8(m, MONO) != 0) {
            mx_wr8(m, CTL + 0x14, (u32)v0);
            mx_wr8(m, CTL + 0x15, (u32)v0);
            mx_wr8(m, CTL + 0x16, (u32)v0);
            mx_wr8(m, CTL + 0x17, (u32)v0);
        } else {
            mx_wr8(m, CTL + 0x14, (u32)v0);
            mx_wr8(m, CTL + 0x15, 0);
            mx_wr8(m, CTL + 0x16, (u32)v0);
            mx_wr8(m, CTL + 0x17, 0);
        }
        mx_note(l, m, FTS_CDMIX, mx_rd8(m, CTL + 0x14), mx_rd8(m, CTL + 0x15), mx_rd8(m, CTL + 0x16), mx_rd8(m, CTL + 0x17));
    }
    if ((s8)mx_rd8(m, MONO) != 0) {
        mx_note(l, m, FTS_MONO, 0, 0, 0, 0);
    } else {
        mx_note(l, m, FTS_STEREO, 0, 0, 0, 0);
    }
    s3 = SLOTS;
    s0p = SLOTS + 4u;
    for (s2 = 0; s2 < 4; s2++, s3 += 8, s0p += 8) {
        s32 acc = (s16)mx_rd16(m, s3), mode;

        if (acc == -1) {
            continue;
        }
        mode = (s8)mx_rd8(m, s0p - 2);
        if (mode == -1) {
            continue;
        }
        v0 = asm_div(m, 0xA, 0x12);
        if (mode == 0) {
            mx_note(l, m, FTS_70634, acc, v0, v0, 0);
        } else {
            mx_note(l, m, FTS_70694, acc, mx_rd8(m, s0p), v0, v0);
        }
    }
    mx_wr32(m, WORD, mx_rd32(m, WORD) & (u32)-0x401);
    if ((s8)mx_rd8(m, CTL + 0x18) != (s8)mx_rd8(m, CTL + 0x19)) {
        mx_note(l, m, FTS_70974, 0, 0, 0, 0);
        mx_note(l, m, FTS_RESERVED, mx_rd8(m, CTL + 0x18), 0, 0, 0);
    }
    v0 = mx_rd8(m, CTL + 0x18);
    v1 = mx_rd8(m, CTL + 0x1A);
    s0 = (s32)mx_rd32(m, CTL + 0x1C);
    mx_wr8(m, CTL + 0x19, (u32)v0);
    if (v1 == 0) {
        if ((u32)s0 == mx_rd32(m, CTL + 0x20)) {
            return;
        }
        mx_note(l, m, FTS_RVTYPE, mx_rd8(m, (u32)s0 & 0x1FFFFFu), 0, 0, 0);
        mx_note(l, m, FTS_RVON, 0, 0, 0, 0);
        v0 = mx_rd8(m, CTL + 0x1A);
        mx_wr8(m, CTL + 0x1B, 0x1E);
        mx_wr8(m, CTL + 0x1A, (u32)v0 + 1);
        return;
    }
    if (v1 != 1) {
        return;
    }
    v0 = mx_rd8(m, CTL + 0x1B) - 1;
    mx_wr8(m, CTL + 0x1B, (u32)v0);
    if ((v0 & 0xFF) != 0) {
        return;
    }
    if (mx_rd8(m, (u32)s0 & 0x1FFFFFu) != 0) {
        a0 = mx_rd8(m, ((u32)s0 & 0x1FFFFFu) + 2);
        mx_note(l, m, FTS_RVDEPTH, a0, a0, 0, 0);
        a0 = mx_rd8(m, ((u32)s0 & 0x1FFFFFu) + 1);
        mx_note(l, m, FTS_RVOL, a0, a0, 0, 0);
    }
    mx_wr8(m, CTL + 0x1A, 0);
    mx_wr32(m, CTL + 0x20, (u32)s0);
}

/* ---- the run ---- */

static void mx_hook(int kind, s32 a, s32 b, s32 c, s32 d) {
    if (got.n < 24) {
        Call *e = &got.log[got.n];

        e->kind = kind;
        e->a = a;
        e->b = b;
        e->c = c;
        e->d = d;
        e->word = (u32)ps1ram[WORD] | (u32)ps1ram[WORD + 1] << 8 | (u32)ps1ram[WORD + 2] << 16 | (u32)ps1ram[WORD + 3] << 24;
    }
    got.n++;
    if (kind == FTS_CDMIX && ft_sndmix_atv != PS1_KSEG0_BASE + CTL + 0x14u) {
        got.n += 100; /* a wrong record address: the log can no longer match */
    }
}

static void to_ram(const Img *img) {
    u32 i, base = 0;

    for (i = 0; i < NWIN; i++) {
        memcpy(ps1ram + win[i].off, img->b + base, win[i].len);
        base += win[i].len;
    }
}

static void from_ram(Img *img) {
    u32 i, base = 0;

    for (i = 0; i < NWIN; i++) {
        memcpy(img->b + base, ps1ram + win[i].off, win[i].len);
        base += win[i].len;
    }
}

static int same_log(const Log *x, const Log *y) {
    int i;

    if (x->n != y->n || x->n > 24) {
        return 0;
    }
    for (i = 0; i < x->n; i++) {
        const Call *p = &x->log[i], *q = &y->log[i];

        if (p->kind != q->kind || p->a != q->a || p->b != q->b || p->c != q->c || p->d != q->d || p->word != q->word) {
            return 0;
        }
    }
    return 1;
}

static int mx_same(const Img *ram, const Log *l, const Img *img_w, const Log *log_w) {
    return memcmp(ram, img_w, sizeof(Img)) == 0 && same_log(l, log_w);
}

static int ncases, nenq, nserial, nmono, n634, n694, nres, nrvtype, nrvdone, nrvdepth, nrvwait, nclamp;
static Img after;

/* one frame: the case's fields are already in `before` */
static void mx_run(void) {
    int i, ok;

    want_c = before;
    want_m = before;
    mx_by_construction(&want_c, &log_c);
    mx_asm_model(&want_m, &log_m);
    FT_CHECK(mx_same(&want_c, &log_c, &want_m, &log_m));

    to_ram(&before);
    got.n = 0;
    ft_hook_sndmix = mx_hook;
    Sound_mixer_step();
    ft_hook_sndmix = NULL;
    from_ram(&after);
    ok = mx_same(&after, &got, &want_m, &log_m);
    if (!ok) {
        fprintf(stderr, "Sound_mixer_step: case %d: bits 0x%02X step %u: %d calls (want %d)%s\n", ncases, before.b[0x50 + 8], *mx_at(&before, STEP), got.n, log_m.n,
                memcmp(&after, &want_m, sizeof(Img)) ? ", RAM differs" : "");
        for (i = 0; i < got.n && i < 24; i++) {
            fprintf(stderr, "  got  %d: %d (%d, %d, %d, %d) W 0x%08X\n", i, got.log[i].kind, (int)got.log[i].a, (int)got.log[i].b, (int)got.log[i].c,
                    (int)got.log[i].d, got.log[i].word);
        }
        for (i = 0; i < log_m.n && i < 24; i++) {
            fprintf(stderr, "  want %d: %d (%d, %d, %d, %d) W 0x%08X\n", i, log_m.log[i].kind, (int)log_m.log[i].a, (int)log_m.log[i].b,
                    (int)log_m.log[i].c, (int)log_m.log[i].d, log_m.log[i].word);
        }
    }
    FT_CHECK(ok);
    ncases++;
    for (i = 0; i < log_m.n; i++) {
        switch (log_m.log[i].kind) {
        case FTS_SERIALVOL: nserial++; break;
        case FTS_MONO: nmono++; break;
        case FTS_70634: n634++; break;
        case FTS_70694: n694++; break;
        case FTS_RESERVED: nres++; break;
        case FTS_RVTYPE: nrvtype++; break;
        case FTS_RVDEPTH: nrvdepth++; break;
        }
    }
    if (mx_rd32(&want_m, TAIL) != mx_rd32(&before, TAIL)) {
        nenq++;
    }
    if (mx_rd8(&before, CTL + 0x1A) == 1 && mx_rd8(&want_m, CTL + 0x1A) == 0) {
        nrvdone++;
    }
    if (mx_rd8(&before, CTL + 0x1A) == 1 && mx_rd8(&want_m, CTL + 0x1A) == 1) {
        nrvwait++;
    }
    if ((mx_rd16(&want_m, CTL + 0xC) == 0 || mx_rd16(&want_m, CTL + 0xC) == 0x7F) && (mx_rd8(&before, BITS) & 3)) {
        nclamp++;
    }
}

/* a fresh random frame: `fades` and `levels` choose small game-like values or any 16 bits */
static void mx_fill(int game_like) {
    u32 i, rev;

    for (i = 0; i < IMG_LEN; i++) {
        before.b[i] = (u8)rng();
    }
    for (i = 0; i < 4; i++) {
        u32 fade = game_like ? rng() % 0x90u : rng() & 0xFFFFu;
        u32 level = game_like ? rng() % 0x90u : rng() & 0xFFFFu;

        mx_wr16(&before, CTL + 0xC + 2 * i, fade);
        mx_wr16(&before, CTL + 4 + 2 * i, level);
    }
    if (game_like) {
        mx_wr8(&before, STEP, rng() % 0x10u);
    }
    if (rng() & 1) {
        mx_wr16(&before, CTL + 2, mx_rd16(&before, CTL + 2) & 0x7FFF);
    }
    mx_wr8(&before, MONO, (rng() & 1) ? 0 : (u8)rng());
    for (i = 0; i < 4; i++) {
        u32 r = rng();

        if ((r & 3) == 0) {
            mx_wr16(&before, SLOTS + 8 * i, 0xFFFF);
        } else if ((r & 3) == 1) {
            mx_wr16(&before, SLOTS + 8 * i, r >> 16);
        } else {
            mx_wr16(&before, SLOTS + 8 * i, (r >> 16) & 0xF);
        }
        r = rng();
        mx_wr8(&before, SLOTS + 8 * i + 2, (r & 3) == 0 ? 0xFF : (r & 3) == 1 ? 0 : (r >> 8));
        if (rng() & 1) {
            mx_wr8(&before, SLOTS + 8 * i + 4, rng() | 0x80);
        }
    }
    if (rng() & 1) {
        mx_wr8(&before, CTL + 0x19, mx_rd8(&before, CTL + 0x18));
    }
    /* the reverb records: three at REVS, REVS + 8, REVS + 0x10; byte 0 zero sometimes */
    for (i = 0; i < 3; i++) {
        if ((rng() & 3) == 0) {
            mx_wr8(&before, REVS + 8 * i, 0);
        }
    }
    rev = PS1_KSEG0_BASE + REVS + 8u * (rng() % 3u);
    mx_wr32(&before, CTL + 0x1C, rev);
    mx_wr32(&before, CTL + 0x20, (rng() & 1) ? rev : PS1_KSEG0_BASE + REVS + 8u * (rng() % 3u));
    {
        u32 r = rng() % 8u;

        mx_wr8(&before, CTL + 0x1A, r < 3 ? 0 : r < 6 ? 1 : (u8)rng());
    }
    if (rng() & 1) {
        mx_wr8(&before, CTL + 0x1B, 1 + (rng() & 1));
    }
    /* the CD queue: the head record, one queued kind-3 record, the tail at record 2 */
    mx_wr32(&before, QUEUE + 0x10, 3);
    mx_wr32(&before, TAIL, PS1_KSEG0_BASE + QUEUE + 0x20u);
}

static void negative_controls(void) {
    Img img;
    Log l;

    mx_fill(1);
    mx_wr8(&before, BITS, 0);
    mx_run();
    img = want_m;
    l = log_m;
    l.log[0].a ^= 1;
    FT_CHECK(!mx_same(&after, &got, &img, &l));
    l = log_m;
    img.b[3] ^= 0x10;
    FT_CHECK(!mx_same(&after, &got, &img, &l));
    img = want_m;
    l.n++;
    FT_CHECK(!mx_same(&after, &got, &img, &l));
    FT_CHECK(mx_same(&after, &got, &want_m, &log_m));
}

void functest_Sound_mixer_step(void) {
    static Img saved;
    u32 i, k;

    {
        u32 n = 0;

        for (i = 0; i < NWIN; i++) {
            n += win[i].len;
        }
        FT_CHECK(n == IMG_LEN);
    }
    from_ram(&saved);
    ncases = nenq = nserial = nmono = n634 = n694 = nres = nrvtype = nrvdone = nrvdepth = nrvwait = nclamp = 0;
    negative_controls();
    /* every fade request pair with the halfwords next to both clamps, steps 0, 1 and 0x80 */
    for (i = 0; i < 256; i++) {
        for (k = 0; k < 6; k++) {
            static const u16 FADE[6] = {0, 1, 0x7E, 0x7F, 0x80, 0xFFFF};
            static const u8 STP[6] = {1, 0, 0x80, 2, 0xFF, 1};
            u32 j;

            mx_fill(1);
            mx_wr8(&before, BITS, i);
            mx_wr8(&before, STEP, STP[k]);
            for (j = 0; j < 4; j++) {
                mx_wr16(&before, CTL + 0xC + 2 * j, FADE[(k + j) % 6]);
            }
            mx_run();
        }
    }
    /* the reverb walk: type change, the countdown frames, completion with and without a type */
    for (i = 0; i < 40; i++) {
        mx_fill(1);
        mx_wr8(&before, CTL + 0x1A, 0);
        mx_wr32(&before, CTL + 0x1C, PS1_KSEG0_BASE + REVS + 8u * (i % 3u));
        mx_wr32(&before, CTL + 0x20, PS1_KSEG0_BASE + REVS + 8u * ((i + 1 + i / 3) % 3u));
        for (k = 0; k < 0x20; k++) {
            mx_run();
            before = after;
            mx_wr32(&before, TAIL, PS1_KSEG0_BASE + QUEUE + 0x20u);
        }
    }
    /* the reverb word as a KUSEG address (m7-families10): a primitive written through an ordering-table slot past the table (Shadow_draw_queued_quad with a
     * forged camera) leaves a masked link (the low 21 bits of an address, here 0x001D8190) in Sound_reverb_preset_address, and the PS1 reads the record through
     * KUSEG, which aliases the RAM; the word is compared and copied unchanged, so the model holds the record at REVS + k */
    for (i = 0; i < 40; i++) {
        mx_fill(1);
        mx_wr8(&before, CTL + 0x1A, i & 1);
        mx_wr8(&before, CTL + 0x1B, 1);
        mx_wr32(&before, CTL + 0x1C, REVS + 8u * (i % 3u) + ((i & 4) ? PS1_KSEG1_BASE : 0));
        mx_wr32(&before, CTL + 0x20, (i & 2) ? mx_rd32(&before, CTL + 0x1C) : PS1_KSEG0_BASE + REVS);
        mx_run();
    }
    for (i = 0; i < 60000; i++) {
        mx_fill(i & 1);
        mx_run();
    }
    FT_CHECK(ncases > 60000);
    FT_CHECK(nenq > 100 && nserial > 1000 && nmono > 1000 && n634 > 1000 && n694 > 1000 && nres > 1000);
    FT_CHECK(nrvtype > 100 && nrvdone > 100 && nrvdepth > 50 && nrvwait > 100 && nclamp > 100);
    printf("Sound_mixer_step: %d frames, %d CD requests, %d serial, %d mono, %d+%d voice calls, %d reserved, %d reverb types, %d done (%d with depth), %d waits\n",
           ncases, nenq, nserial, nmono, n634, n694, nres, nrvtype, nrvdone, nrvdepth, nrvwait);
    to_ram(&saved);
}
