/* The SPU ADSR envelope (docs/pc-port/software-spu-d9.md, "Software SPU (D9)"; D9 step S4), from psx-spx alone: "SPU Volume and ADSR
 * Generator" (the ADSR1/ADSR2 bit fields, "Sustain Level: Level=(N+1)*800h", the envelope operation pseudocode, "Exponential
 * Increase is a fake", the all-ones rate that never steps, "release ends at 0"), "Voice Flags" (KON "initializes ADSR Volume
 * to zero", KOFF "Start Release") and "Flag Bits" (code 1 "Force Release and set ADSR Level to Zero"). No other
 * implementation was read. Where psx-spx is silent the choice is marked [A] and listed in the doc. Integer only and
 * deterministic. */
#include "adsr.h"

/* One phase's rate as psx-spx's pseudocode takes it: the mode, the direction, the shift (0..1Fh) and the step (0..3). */
typedef struct EnvRate {
    int exp;
    int dec;
    int shift;
    int step;
} EnvRate;
NATIVE_ONLY(EnvRate);

#define ENV_COUNTER_STEP 0x8000u            /* the counter bit that makes the level step */
#define ENV_EXP_KNEE 0x6000                 /* "IF exponential AND increase AND AdsrLevel>6000h" */

/* ADSR1 bits 3-0: "Sustain Level ... Level=(N+1)*800h" (N=15 gives 8000h, above the top: decay ends at once) */
static s32 env_sustain_level(u16 adsr1) {
    return ((s32)(adsr1 & 0xF) + 1) * 0x800;
}

/* The phase's rate from the two words. Decay and release are "fixed Exponential" / "Decrease" with "Step fixed -8", which
 * psx-spx's pseudocode gives from a step value of 0 (NOT (7 - 0) = -8). */
static EnvRate env_rate(int phase, u16 adsr1, u16 adsr2) {
    EnvRate r;

    switch (phase) {
    case PC_SPU_PHASE_ATTACK:
        r.exp = (adsr1 >> 15) & 1;
        r.dec = 0;
        r.shift = (adsr1 >> 10) & 0x1F;
        r.step = (adsr1 >> 8) & 3;
        break;
    case PC_SPU_PHASE_DECAY:
        r.exp = 1;
        r.dec = 1;
        r.shift = (adsr1 >> 4) & 0xF;
        r.step = 0;
        break;
    case PC_SPU_PHASE_SUSTAIN:
        r.exp = (adsr2 >> 15) & 1;
        r.dec = (adsr2 >> 14) & 1;
        r.shift = (adsr2 >> 8) & 0x1F;
        r.step = (adsr2 >> 6) & 3;
        break;
    default:                        /* release */
        r.exp = (adsr2 >> 5) & 1;
        r.dec = 1;
        r.shift = adsr2 & 0x1F;
        r.step = 0;
        break;
    }
    return r;
}

/* "Using a step value of all-ones causes the volume to never step ... i.e. 0x7f, or 0x1f for decay/release": the 7-bit rate
 * (shift and step) of attack and sustain all ones, or [A] the release shift all ones (decay's 4-bit shift never gets there). */
static int env_never_steps(int phase, const EnvRate *r) {
    if (phase == PC_SPU_PHASE_RELEASE || phase == PC_SPU_PHASE_DECAY) {
        return r->shift == 0x1F;
    }
    return (r->step | ((u32)r->shift << 2)) == 0x7F;
}

/* floor(x / 8000h) for any x: [A] the exponential decrease rounds down (toward minus infinity), so a slow release still
 * reaches zero ("release ends at 0"); a division that truncates toward zero would stop at a small level for good. */
static s32 env_floor_div_8000(s32 x) {
    return x >= 0 ? x / 0x8000 : -((-x + 0x7FFF) / 0x8000);
}

/* psx-spx's envelope operation for one tick at the current level. [A] The step and the counter increment are worked out
 * afresh on every tick from the level, and [A] bit 15 of the counter is cleared when the level steps (the increments are
 * powers of two, so the counter then lands on zero). */
static void env_step(PcSpuEnv *e, int phase, const EnvRate *r) {
    s32 step = 7 - r->step;
    u32 inc;

    if (env_never_steps(phase, r)) {
        return;                     /* the increment stays 0: "never step, and additionally never saturate" */
    }
    if (r->dec) {
        step = -step - 1;           /* "IF Decreasing XOR PhaseNegative THEN AdsrStep=NOT AdsrStep" (no negative phase here) */
    }
    step *= (s32)1 << (r->shift < 11 ? 11 - r->shift : 0);
    inc = ENV_COUNTER_STEP >> (r->shift > 11 ? r->shift - 11 : 0);
    if (r->exp && !r->dec && e->level > ENV_EXP_KNEE) {
        if (r->shift < 10) {
            step /= 4;
        } else if (r->shift >= 11) {
            inc /= 4;
        } else {
            step /= 2;
            inc /= 2;
        }
    } else if (r->exp && r->dec) {
        step = env_floor_div_8000(step * e->level);
    }
    if (inc < 1) {
        inc = 1;                    /* "CounterIncrement=MAX(CounterIncrement,1)" */
    }
    e->counter += inc;
    if ((e->counter & ENV_COUNTER_STEP) == 0) {
        return;
    }
    e->counter &= ENV_COUNTER_STEP - 1;
    e->level += step;
    if (e->level > PC_SPU_ENV_MAX) {
        e->level = PC_SPU_ENV_MAX;
    }
    if (e->level < 0) {
        e->level = 0;
    }
}

static void env_enter(PcSpuEnv *e, int phase) {
    e->phase = phase;
    e->counter = 0;                 /* [A] each phase starts its counter from zero */
}

void pc_spu_env_key_on(PcSpuEnv *e) {
    e->level = 0;
    env_enter(e, PC_SPU_PHASE_ATTACK);
}

/* [A] Key off in release or off changes nothing (the release is not restarted) */
void pc_spu_env_key_off(PcSpuEnv *e) {
    if (e->phase == PC_SPU_PHASE_ATTACK || e->phase == PC_SPU_PHASE_DECAY || e->phase == PC_SPU_PHASE_SUSTAIN) {
        env_enter(e, PC_SPU_PHASE_RELEASE);
    }
}

/* The level is zero, so the next tick ends the release whatever its rate (even the one that never steps). */
void pc_spu_env_end_mute(PcSpuEnv *e) {
    e->level = 0;
    env_enter(e, PC_SPU_PHASE_RELEASE);
}

/* Each tick applies one phase's step before checking its transition. Even with a sustain threshold of 8000h, the
 * SCPH-7001 R-Q3 probe sees the attack peak and then one decay step (7FFFh to 3FFFh). */
void pc_spu_env_tick(PcSpuEnv *e, u16 adsr1, u16 adsr2) {
    EnvRate r;

    if (e->phase == PC_SPU_PHASE_OFF) {
        return;
    }
    r = env_rate(e->phase, adsr1, adsr2);
    env_step(e, e->phase, &r);
    if (e->phase == PC_SPU_PHASE_ATTACK && e->level == PC_SPU_ENV_MAX) {
        env_enter(e, PC_SPU_PHASE_DECAY);
    } else if (e->phase == PC_SPU_PHASE_DECAY && e->level <= env_sustain_level(adsr1)) {
        env_enter(e, PC_SPU_PHASE_SUSTAIN);
    }
    if (e->phase == PC_SPU_PHASE_RELEASE && e->level == 0) {
        env_enter(e, PC_SPU_PHASE_OFF);
    }
}
