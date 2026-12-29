/* The SPU mixer (docs/pc-port/software-spu-d9.md, "Software SPU (D9)", step S5), from psx-spx alone: "SPU Volume and ADSR Generator" (the
 * VOLL/VOLR and MVOLL/MVOLR registers, "Sweep Volume Mode", "Envelope Operation depending on Shift/Step/Mode/Direction",
 * VOLXL/VOLXR and MVOLXL/MVOLXR), "SPU Control and Status Register" (AVOLL/AVOLR, the CD volume) and "SPU Internal State
 * Machine from SPU RAM Timing" (the voice order). No other implementation was read. Where psx-spx is silent the choice is
 * marked [A] and listed in the doc. Integer only and deterministic.
 *
 * Not modelled: the SPUCNT enable and mute bits, the capture buffers, noise, pitch modulation, external audio (BVOL). The
 * reverb unit is reverb.c (S14; docs/sound-d9-reverb.md). */
#include "spu.h"

#include <string.h>

#define S16_MIN (-0x8000)
#define S16_MAX 0x7FFF

/* One volume channel: the register as written, its current level (VOLX) and the sweep's step counter. */
typedef struct MixVol {
    u16 reg;
    s32 level;
    u32 counter;
} MixVol;
NATIVE_ONLY(MixVol);

typedef struct MixState {
    MixVol voice[PC_SPU_VOICES][2];         /* [v][0] left, [v][1] right */
    MixVol main[2];
    int16_t cd_vol[2];                      /* AVOLL/AVOLR */
    int16_t cd_fifo[PC_SPU_CD_FIFO_FRAMES][2];
    u32 cd_head;                            /* the next frame to play */
    u32 cd_count;                           /* frames queued */
} MixState;
NATIVE_ONLY(MixState);

static MixState mix;
static PcSpuMixInject *mix_inject;         /* the replay hook (pc_spu_mix_inject); NULL in the game */

static s32 clamp16(s32 x) {
    return x < S16_MIN ? S16_MIN : x > S16_MAX ? S16_MAX : x;
}

static s32 max_s32(s32 a, s32 b) {
    return a > b ? a : b;
}

/* psx-spx "Envelope Operation depending on Shift/Step/Mode/Direction", line by line:
 *   AdsrStep = 7 - StepValue; IF Decreasing XOR PhaseNegative THEN AdsrStep = NOT AdsrStep
 *   AdsrStep = AdsrStep SHL Max(0,11-ShiftValue); CounterIncrement = 8000h SHR Max(0,ShiftValue-11)
 *   exponential increase above 6000h: the step /4 (shift < 10), the increment /4 (shift >= 11), else both /2
 *   exponential decrease: AdsrStep = AdsrStep*AdsrLevel/8000h
 *   unless the rate is all ones: CounterIncrement = MAX(CounterIncrement, 1)
 *   Counter += CounterIncrement; no step unless bit 15 of the counter is set; then the level steps and saturates:
 *   increasing -8000h..+7FFFh, decreasing with phase negative -8000h..0, decreasing otherwise at least 0.
 * The shift of a negative step is a multiplication (no left shift of a negative int); "/" truncates toward zero as the
 * pseudo-code's division is read. [A] after a step the counter starts again from 0 (psx-spx does not say how it wraps;
 * every increment is a power of two dividing 8000h, so this equals subtracting 8000h). */
s32 pc_spu_sweep_tick(const PcSpuSweepRate *r, s32 level, u32 *counter) {
    s32 step;
    u32 inc;
    int shift = r->shift & 0x1F;

    step = 7 - (r->step & 3);
    if ((r->decrease != 0) ^ (r->negative != 0)) {
        step = ~step;
    }
    step *= (s32)1 << max_s32(0, 11 - shift);
    inc = 0x8000u >> max_s32(0, shift - 11);
    if (r->exponential && !r->decrease && level > 0x6000) {
        if (shift < 10) {
            step /= 4;
        } else if (shift >= 11) {
            inc /= 4;
        } else {
            step /= 2;
            inc /= 2;
        }
    } else if (r->exponential && r->decrease) {
        step = step * level / 0x8000;
    }
    if (!r->all_ones && inc < 1) {
        inc = 1;
    }
    *counter += inc;
    if ((*counter & 0x8000u) == 0) {
        return level;
    }
    *counter = 0;
    level += step;
    if (!r->decrease) {
        level = clamp16(level);
    } else if (r->negative) {
        level = level < S16_MIN ? S16_MIN : level > 0 ? 0 : level;
    } else {
        level = max_s32(level, 0);
    }
    return level;
}

/* A register write. psx-spx: in the direct mode the "setting isn't applied until the next 44.1kHz cycle" (vol_tick does it);
 * a sweep "starts at the current volume". [A] the sweep counter restarts from 0 on every write. */
static void vol_write(MixVol *c, u16 reg) {
    c->reg = reg;
    c->counter = 0;
}

/* One 44,100 Hz clock of a channel: the direct level (the register's 15 bits shifted left by one, psx-spx "Volume Left/Right
 * (when Bit15=0)": -4000h..+3FFFh = volume -8000h..+7FFEh) or one sweep step. */
static void vol_tick(MixVol *c) {
    PcSpuSweepRate r;

    if (!(c->reg & PC_SPU_VOL_SWEEP)) {
        c->level = (s32)(int16_t)(u16)(c->reg << 1);
        return;
    }
    r.exponential = (c->reg & PC_SPU_VOL_EXP) != 0;
    r.decrease = (c->reg & PC_SPU_VOL_DEC) != 0;
    r.negative = (c->reg & PC_SPU_VOL_NEG) != 0;
    r.shift = (u8)((c->reg >> 2) & 0x1F);
    r.step = (u8)(c->reg & 3);
    r.all_ones = (c->reg & 0x7F) == 0x7F;
    c->level = pc_spu_sweep_tick(&r, c->level, &c->counter);
}

/* [A] sample times level, arithmetic shift right by 15 (psx-spx writes the volume products as ">> 15"), clamped: only
 * -8000h times -8000h leaves 16 bits. */
static s32 scale(s32 sample, s32 level) {
    return clamp16((sample * level) >> 15);
}

void pc_spu_mix_reset(void) {
    memset(&mix, 0, sizeof(mix));
    pc_spu_reverb_reset();
}

void pc_spu_mix_voice_volume(int v, u16 vol_l, u16 vol_r) {
    if (v < 0 || v >= PC_SPU_VOICES) {
        return;
    }
    vol_write(&mix.voice[v][0], vol_l);
    vol_write(&mix.voice[v][1], vol_r);
}

void pc_spu_main_volume(u16 vol_l, u16 vol_r) {
    vol_write(&mix.main[0], vol_l);
    vol_write(&mix.main[1], vol_r);
}

void pc_spu_volume_level(int ch, int16_t *lr) {
    const MixVol *c;

    if (lr == NULL) {
        return;
    }
    if (ch >= 0 && ch < PC_SPU_VOICES) {
        c = mix.voice[ch];
    } else if (ch == PC_SPU_MAIN) {
        c = mix.main;
    } else {
        lr[0] = lr[1] = 0;
        return;
    }
    lr[0] = (int16_t)c[0].level;
    lr[1] = (int16_t)c[1].level;
}

unsigned pc_spu_cd_input(const int16_t *lr, unsigned frames, int16_t vol_l, int16_t vol_r) {
    unsigned n;

    mix.cd_vol[0] = vol_l;
    mix.cd_vol[1] = vol_r;
    if (lr == NULL) {
        return 0;
    }
    for (n = 0; n < frames && mix.cd_count < PC_SPU_CD_FIFO_FRAMES; n++) {
        u32 at = (mix.cd_head + mix.cd_count) % PC_SPU_CD_FIFO_FRAMES;

        mix.cd_fifo[at][0] = lr[2 * n];
        mix.cd_fifo[at][1] = lr[2 * n + 1];
        mix.cd_count++;
    }
    return n;
}

unsigned pc_spu_cd_queued(void) {
    return mix.cd_count;
}

void pc_spu_cd_volume(int16_t *lr) {
    lr[0] = mix.cd_vol[0];
    lr[1] = mix.cd_vol[1];
}

/* One output frame. psx-spx "SPU Internal State Machine" runs voice 1, the CD input, the captures, reverb, then voices 2..24;
 * the sum below takes them in that order (the sum is exact, so the order shows only in which voice steps first).
 * Each voice's raw sample is scaled once by its effective level: psx-spx "ENVX" gives the volume as (ENVX*VOLX) >> 15 (both
 * at most 15 bits and a sign, so the product fits 32 bits), which then multiplies the sample.
 * [A] where the mix saturates is not in psx-spx: each voice's product and the CD's are clamped to 16 bits, the sum of the
 * voices and the CD is kept in 32 bits and clamped once, then scaled by the main volume and clamped. The volumes clock once
 * per frame before their level is used (as the envelope does in voice.c). */
static void render_frame(int16_t *out) {
    s32 sum[2] = { 0, 0 };
    s32 rev_in[2] = { 0, 0 };
    u32 eon = pc_spu_voice_latch_sends();  /* [R] the sends latched at each key on's sample (voice.c), not the live EON */
    int16_t cd[2] = { 0, 0 };
    int v;
    int c;

    if (mix.cd_count != 0) {
        cd[0] = mix.cd_fifo[mix.cd_head][0];
        cd[1] = mix.cd_fifo[mix.cd_head][1];
        mix.cd_head = (mix.cd_head + 1) % PC_SPU_CD_FIFO_FRAMES;
        mix.cd_count--;
    }
    for (v = 0; v < PC_SPU_VOICES; v++) {
        int16_t o[2];
        s32 env = pc_spu_voice_step(v, o);

        for (c = 0; c < 2; c++) {
            s32 part;

            vol_tick(&mix.voice[v][c]);
            part = mix_inject != NULL ? mix_inject->parts[v][c] : scale(o[0], (env * mix.voice[v][c].level) >> 15);
            sum[c] += part;
            if (eon & (1u << v)) {
                rev_in[c] += part;
            }
        }
        if (v == 0) {
            for (c = 0; c < 2; c++) {
                sum[c] += scale(cd[c], mix.cd_vol[c]);
            }
        }
    }
    /* [A] the unit takes this frame's sending voices (the key-on latch above), their sum clamped to 16 bits, each after its
     * voice volume; psx-spx lists the reverb step after voice 1 and the CD in the frame, which shows only as a one-frame shift
     * of when a voice reaches it.
     * The CD input is not fed in: the game asks only for CD mix (SsSetSerialAttr(0, 0, 1)), never CD reverb. */
    if (mix_inject != NULL) {
        mix_inject->wet[0] = mix_inject->wet[1] = 0;
    }
    if (pc_spu_reverb_active()) {
        s32 wet[2];

        pc_spu_reverb_frame(clamp16(rev_in[0]), clamp16(rev_in[1]), wet);
        sum[0] += wet[0];
        sum[1] += wet[1];
        if (mix_inject != NULL) {
            mix_inject->wet[0] = wet[0];
            mix_inject->wet[1] = wet[1];
        }
    }
    for (c = 0; c < 2; c++) {
        vol_tick(&mix.main[c]);
        out[c] = (int16_t)scale(clamp16(sum[c]), mix.main[c].level);
    }
}

void pc_spu_mix_inject(PcSpuMixInject *inject) {
    mix_inject = inject;
}

void pc_spu_render(int16_t *out, unsigned frames) {
    unsigned f;

    if (out == NULL) {
        return;
    }
    for (f = 0; f < frames; f++) {
        render_frame(out + 2 * f);
    }
}
