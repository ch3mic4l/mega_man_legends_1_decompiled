/* The 24 SPU voices (docs/pc-port/software-spu-d9.md, "Software SPU (D9)"), from psx-spx alone: "SPU Voice Registers" (SSA: "The start
 * address is copied to the current address upon Key On"; LSAX: the repeat address, latched from a Loop Start block and taken
 * "<after> playing the current ADPCM block" with Loop End), "Flag Bits" (codes 0..3), "SPU ADPCM Pitch" ("Pitch Counter",
 * "4-Point Gaussian Interpolation" and its table), "Voice Flags" (KON, KOFF, ENDX: "The bits get CLEARED when setting the
 * corresponding KEY ON bits") and "ENVX". No other implementation was read. Where psx-spx is silent the choice is marked [A]
 * and listed in the doc. The ADSR envelope is adsr.c's; a voice ticks it before the sample is weighted by it. Integer only and
 * deterministic: the same calls give the same samples on every host. */
#include "adsr.h"
#include "spu.h"

#include <string.h>

/* psx-spx "4-Point Gaussian Interpolation": the 512-entry table, its hex values written in decimal */
static const s32 gauss[512] = {
        -1,     -1,     -1,     -1,     -1,     -1,     -1,     -1,
        -1,     -1,     -1,     -1,     -1,     -1,     -1,     -1,
         0,      0,      0,      0,      0,      0,      0,      1,
         1,      1,      1,      2,      2,      2,      3,      3,
         3,      4,      4,      5,      5,      6,      7,      7,
         8,      9,      9,     10,     11,     12,     13,     14,
        15,     16,     17,     18,     19,     21,     22,     24,
        25,     27,     28,     30,     32,     33,     35,     37,
        39,     41,     44,     46,     48,     51,     53,     56,
        58,     61,     64,     67,     70,     73,     77,     80,
        84,     87,     91,     95,     99,    103,    107,    111,
       116,    120,    125,    130,    135,    140,    145,    150,
       156,    161,    167,    173,    179,    186,    192,    199,
       205,    212,    219,    227,    234,    242,    250,    257,
       266,    274,    283,    291,    300,    309,    319,    328,
       338,    348,    358,    369,    379,    390,    401,    412,
       424,    436,    448,    460,    473,    485,    498,    512,
       525,    539,    553,    567,    582,    597,    612,    627,
       643,    659,    675,    692,    708,    726,    743,    761,
       779,    797,    816,    835,    854,    874,    894,    914,
       935,    956,    977,    999,   1020,   1043,   1066,   1089,
      1112,   1136,   1160,   1184,   1209,   1234,   1260,   1286,
      1312,   1339,   1366,   1394,   1422,   1450,   1479,   1508,
      1537,   1567,   1598,   1628,   1660,   1691,   1723,   1756,
      1789,   1822,   1856,   1890,   1924,   1959,   1995,   2031,
      2067,   2104,   2141,   2179,   2217,   2256,   2295,   2334,
      2374,   2415,   2456,   2497,   2539,   2582,   2624,   2668,
      2712,   2756,   2801,   2846,   2892,   2938,   2985,   3032,
      3079,   3128,   3176,   3225,   3275,   3325,   3376,   3427,
      3479,   3531,   3584,   3637,   3691,   3745,   3799,   3855,
      3910,   3967,   4023,   4081,   4138,   4197,   4255,   4315,
      4374,   4435,   4495,   4557,   4619,   4681,   4744,   4807,
      4871,   4935,   5000,   5065,   5131,   5197,   5264,   5332,
      5399,   5468,   5536,   5606,   5676,   5746,   5817,   5888,
      5959,   6032,   6104,   6177,   6251,   6325,   6400,   6475,
      6550,   6626,   6702,   6779,   6856,   6934,   7012,   7091,
      7170,   7249,   7329,   7409,   7490,   7571,   7653,   7735,
      7817,   7900,   7983,   8066,   8150,   8234,   8319,   8404,
      8489,   8575,   8661,   8748,   8834,   8922,   9009,   9097,
      9185,   9273,   9362,   9451,   9541,   9630,   9720,   9811,
      9901,   9992,  10083,  10174,  10266,  10358,  10450,  10542,
     10635,  10727,  10820,  10913,  11007,  11100,  11194,  11288,
     11382,  11476,  11571,  11665,  11760,  11855,  11950,  12045,
     12140,  12236,  12331,  12427,  12522,  12618,  12714,  12809,
     12905,  13001,  13097,  13193,  13289,  13385,  13481,  13577,
     13673,  13769,  13865,  13961,  14056,  14152,  14248,  14343,
     14439,  14534,  14630,  14725,  14820,  14915,  15010,  15104,
     15199,  15293,  15387,  15481,  15575,  15669,  15762,  15855,
     15948,  16041,  16133,  16226,  16317,  16409,  16500,  16592,
     16682,  16773,  16863,  16953,  17042,  17131,  17220,  17308,
     17396,  17484,  17571,  17658,  17744,  17830,  17916,  18001,
     18086,  18170,  18254,  18337,  18420,  18502,  18584,  18665,
     18746,  18826,  18905,  18985,  19063,  19141,  19219,  19295,
     19372,  19447,  19522,  19597,  19671,  19744,  19816,  19888,
     19959,  20030,  20100,  20169,  20238,  20306,  20373,  20439,
     20505,  20570,  20634,  20698,  20760,  20822,  20884,  20944,
     21004,  21063,  21121,  21178,  21235,  21290,  21345,  21399,
     21452,  21505,  21556,  21607,  21657,  21706,  21754,  21801,
     21848,  21893,  21938,  21982,  22025,  22066,  22107,  22148,
     22187,  22225,  22262,  22299,  22334,  22369,  22402,  22435,
     22467,  22498,  22527,  22556,  22584,  22611,  22637,  22662,
     22686,  22709,  22731,  22752,  22772,  22791,  22809,  22826,
     22842,  22857,  22872,  22885,  22897,  22908,  22918,  22927,
     22935,  22942,  22948,  22953,  22957,  22960,  22962,  22963,
};

#define COUNTER_BLOCK ((u32)PC_SPU_BLOCK_SAMPLES << 12)    /* the counter value one block lasts */
#define HIST 3                                              /* the oldest, older and old samples before a block's 28 */

typedef struct SpuVoice {
    PcSpuVoice reg;         /* the programmed registers (reg.set unused) */
    u32 current;            /* the block being played */
    u32 repeat;             /* the repeat address register */
    u32 counter;            /* the pitch counter */
    u8 flags;               /* the current block's flag byte */
    int keyed;              /* 0 until the first key on after a reset: such a voice does not run */
    int send;               /* the reverb send latched at the last key on (EON bit and SPUCNT bit 7 then); 0 after a reset */
    int send_due;           /* keyed on since the last frame: the send is latched at the start of the next one */
    PcSpuEnv env;           /* the ADSR envelope (adsr.c) */
    int endx;
    s32 old, older;         /* the decoder's history (the last two decoded samples) */
    s16 buf[HIST + PC_SPU_BLOCK_SAMPLES];   /* the three samples before the block, then its 28 */
} SpuVoice;
NATIVE_ONLY(SpuVoice);

static SpuVoice voices[PC_SPU_VOICES];

static int voice_ok(int v) {
    return v >= 0 && v < PC_SPU_VOICES;
}

void pc_spu_reset(void) {
    pc_spu_ram_clear();
    memset(voices, 0, sizeof(voices));
    pc_spu_mix_reset();
}

/* Decode the block at vc->current into buf[3..30] (buf[0..2] already hold the samples before it) and, on its Loop Start flag,
 * latch the repeat address (psx-spx LSAX: it "copies the current address to the repeat addresss register"). */
static void voice_load_block(SpuVoice *vc) {
    u8 block[PC_SPU_BLOCK_BYTES];

    pc_spu_ram_block(vc->current, block);
    vc->flags = pc_spu_adpcm_decode(block, &vc->old, &vc->older, vc->buf + HIST);
    if (vc->flags & PC_SPU_FLAG_START) {
        vc->repeat = vc->current;
    }
}

/* psx-spx: out = (g[0FFh-i]*oldest SAR 15) + (g[1FFh-i]*older SAR 15) + (g[100h+i]*old SAR 15) + (g[i]*new SAR 15). Each
 * product is at most 22963 * 32768 in magnitude, inside 32 bits; the gcc >> of a negative int is arithmetic. The table's
 * four-entry sums are 7F7Fh..7F81h, so the sum stays inside 16 bits; the clamp is only a guard. */
static s16 voice_gauss(const SpuVoice *vc) {
    u32 n = vc->counter >> 12;
    u32 i = (vc->counter >> 4) & 0xFFu;
    const s16 *s = vc->buf + n;     /* s[0] oldest, s[1] older, s[2] old, s[3] new */
    s32 out;

    out = (gauss[0x0FF - i] * s[0]) >> 15;
    out += (gauss[0x1FF - i] * s[1]) >> 15;
    out += (gauss[0x100 + i] * s[2]) >> 15;
    out += (gauss[i] * s[3]) >> 15;
    return (s16)(out < -0x8000 ? -0x8000 : (out > 0x7FFF ? 0x7FFF : out));
}

/* Leave the current block: after a Loop End block set ENDX and go to the repeat address (code 1, Loop Repeat clear, also
 * "Force Release and set ADSR Level to Zero"); otherwise the next 16 bytes. [A] ENDX is set when the block is left, together
 * with the jump psx-spx places "<after> playing the current ADPCM block". */
static void voice_next_block(SpuVoice *vc) {
    if (vc->flags & PC_SPU_FLAG_END) {
        vc->endx = 1;
        vc->current = vc->repeat;
        if (!(vc->flags & PC_SPU_FLAG_REPEAT)) {
            pc_spu_env_end_mute(&vc->env);
        }
    } else {
        vc->current = (vc->current + PC_SPU_BLOCK_BYTES) & (PC_SPU_RAM_SIZE - 1);
    }
    memcpy(vc->buf, vc->buf + PC_SPU_BLOCK_SAMPLES, HIST * sizeof(vc->buf[0]));
    voice_load_block(vc);
}

s32 pc_spu_voice_step(int v, int16_t *out) {
    SpuVoice *vc;
    s16 sample;
    s32 env;
    u32 step;

    if (!voice_ok(v) || out == NULL) {
        if (out != NULL) {
            out[0] = out[1] = 0;
        }
        return 0;
    }
    vc = &voices[v];
    if (!vc->keyed) {
        out[0] = out[1] = 0;
        return 0;
    }
    pc_spu_env_tick(&vc->env, vc->reg.adsr1, vc->reg.adsr2);
    sample = voice_gauss(vc);
    env = vc->env.level;    /* the level this sample uses: a Loop End below may mute the envelope for the next one */
    out[0] = sample;
    out[1] = (int16_t)((sample * env) >> 15);

    /* psx-spx "Pitch Counter"; the pitch modulation (PMON) is not implemented in S3 */
    step = vc->reg.pitch > PC_SPU_PITCH_MAX - 1 ? PC_SPU_PITCH_MAX : vc->reg.pitch;
    vc->counter += step;
    if (vc->counter >= COUNTER_BLOCK) {     /* a step is at most 4 samples, a block 28: one block at a time */
        vc->counter -= COUNTER_BLOCK;
        voice_next_block(vc);
    }
    return env;
}

int pc_spu_voice_set(int v, const PcSpuVoice *p) {
    SpuVoice *vc;

    if (!voice_ok(v) || p == NULL) {
        return -1;
    }
    if (((p->set & PC_SPU_SET_START) && p->start >= PC_SPU_RAM_SIZE)
        || ((p->set & PC_SPU_SET_REPEAT) && p->repeat >= PC_SPU_RAM_SIZE)) {
        return -1;
    }
    vc = &voices[v];
    if (p->set & PC_SPU_SET_VOL) {
        vc->reg.vol_l = p->vol_l;
        vc->reg.vol_r = p->vol_r;
        pc_spu_mix_voice_volume(v, p->vol_l, p->vol_r);
    }
    if (p->set & PC_SPU_SET_PITCH) {
        vc->reg.pitch = p->pitch;
    }
    if (p->set & PC_SPU_SET_START) {
        vc->reg.start = p->start & ~(PC_SPU_ADDR_ALIGN - 1);
    }
    if (p->set & PC_SPU_SET_REPEAT) {
        vc->repeat = p->repeat & ~(PC_SPU_ADDR_ALIGN - 1);
        vc->reg.repeat = vc->repeat;
    }
    if (p->set & PC_SPU_SET_ADSR) {
        vc->reg.adsr1 = p->adsr1;
        vc->reg.adsr2 = p->adsr2;
    }
    return 0;
}

/* One bit per voice: the mask the observer sees. */
#define PC_SPU_VOICE_BITS ((1u << PC_SPU_VOICES) - 1u)

static PcSpuKeyObserver key_observer;

void pc_spu_observe_keys(PcSpuKeyObserver observer) {
    key_observer = observer;
}

/* Key on: the start address becomes the current address, the counter and the decoder's history start from zero, ENDX clears,
 * the envelope starts its attack from level 0 (psx-spx "KON": "Starts the ADSR Envelope, and automatically initializes ADSR
 * Volume to zero").
 * [A] the history samples (the decoder's and the interpolation's) restart at zero on every key on; psx-spx does not say. The
 * repeat address is kept until a Loop Start block replaces it.
 * [R] the reverb send is latched at the key on's sample (user ruling 2026-11-27; docs/sound-d9-reverb.md, "The reverb send:
 * key-on latch"): the key on marks the voice, and the voice's first frame after it (pc_spu_voice_latch_sends) takes its EON bit
 * and SPUCNT bit 7 as the registers then hold them, so a store between the key on and that frame (the same tick's EON write)
 * counts. The voice feeds the reverb unit while both were set, until its next key on. A key off leaves the latch; a later EON
 * or SPUCNT store changes it only at the next key on. Redux does this (m7-r4ref1: the send latched at the key-on sample replays
 * its whole R4a capture exactly); psx-spx's EON gives the routing only ("1=To Mixer and to Reverb") and is silent on when the
 * bit is read. */
void pc_spu_key_on(u32 mask) {
    int v;

    if (key_observer) {
        key_observer(1, mask & PC_SPU_VOICE_BITS);
    }
    for (v = 0; v < PC_SPU_VOICES; v++) {
        SpuVoice *vc = &voices[v];

        if (!(mask & (1u << v))) {
            continue;
        }
        vc->keyed = 1;
        vc->send_due = 1;
        vc->current = vc->reg.start;
        vc->counter = 0;
        vc->old = vc->older = 0;
        memset(vc->buf, 0, sizeof(vc->buf));
        vc->endx = 0;
        pc_spu_env_key_on(&vc->env);
        voice_load_block(vc);
    }
}

/* Key off: the envelope goes to its release (psx-spx "KOFF": "1=Start Release"); the voice keeps decoding. */
void pc_spu_key_off(u32 mask) {
    int v;

    if (key_observer) {
        key_observer(0, mask & PC_SPU_VOICE_BITS);
    }
    for (v = 0; v < PC_SPU_VOICES; v++) {
        if ((mask & (1u << v)) && voices[v].keyed) {
            pc_spu_env_key_off(&voices[v].env);
        }
    }
}

u32 pc_spu_voice_latch_sends(void) {
    PcSpuReverb rvb = pc_spu_reverb_get();
    int v;

    for (v = 0; v < PC_SPU_VOICES; v++) {
        SpuVoice *vc = &voices[v];

        if (vc->send_due) {
            vc->send = (rvb.on_mask >> v & 1u) != 0 && rvb.enable != 0;
            vc->send_due = 0;
        }
    }
    return pc_spu_voice_send_mask();
}

u32 pc_spu_voice_send_mask(void) {
    u32 m = 0;
    int v;

    for (v = 0; v < PC_SPU_VOICES; v++) {
        if (voices[v].send) {
            m |= 1u << v;
        }
    }
    return m;
}

int pc_spu_voice_regs(int v, PcSpuVoice *p) {
    if (!voice_ok(v) || p == NULL) {
        return -1;
    }
    *p = voices[v].reg;
    p->set = PC_SPU_SET_ALL;
    return 0;
}

PcSpuVoiceState pc_spu_voice_state(int v) {
    PcSpuVoiceState st;

    memset(&st, 0, sizeof(st));
    if (voice_ok(v)) {
        const SpuVoice *vc = &voices[v];

        st.envx = (u16)vc->env.level;
        st.phase = vc->env.phase;
        st.endx = vc->endx;
        st.current = vc->current;
        st.repeat = vc->repeat;
        st.counter = vc->counter;
    }
    return st;
}
