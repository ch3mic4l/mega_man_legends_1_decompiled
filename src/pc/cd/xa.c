/* The XA-ADPCM decoder (docs/pc-port/cd-layer.md, "CD layer", "XA"), from psx-spx alone: "CDROM XA Subheader, File, Channel, Interleave"
 * (the coding-info byte), "CDROM XA Audio ADPCM Compression" (the sound groups, the header bytes, the data words,
 * decode_sector / decode_28_nibbles, the filter tables, "Old/Older Values") and "CDROM Controller" (the CD volume registers
 * ATV0..ATV3). No other implementation was read. Where psx-spx is silent the choice is marked [A] and listed in the doc. */
#include "xa.h"

#include "sound_clock.h"

#include <string.h>

#define RAW_OFF_SUBHEADER 16    /* file, channel, submode, coding (psx-spx, "CDROM Sector Encoding") */
#define RAW_OFF_DATA 24         /* psx-spx decode_sector: "src=src+12+4+8 ;skip sync,header,subheader" */

/* psx-spx, "Pos/neg Tables": XA-ADPCM has only four filters (0..3) */
static const s32 pos_table[4] = {0, 60, 115, 98};
static const s32 neg_table[4] = {0, 0, -52, -55};

static s32 clamp16(s32 v) {
    return v < -0x8000 ? -0x8000 : (v > 0x7FFF ? 0x7FFF : v);
}

/* Arithmetic shift right: gcc's >> on a negative int is one; spelled out so the intent (and the floor) is not an accident. */
static s32 asr(s32 v, int n) {
    return v >= 0 ? (v >> n) : ~(~v >> n);
}

/* psx-spx "XA-ADPCM Header Bytes": bits 0-3 shift (0..12; "13..15=Reserved/Same as 9"), bits 4-5 filter. */
static void unit_params(u8 header, int *range, int *filter) {
    int r = header & 0x0F;

    *range = r > 12 ? 9 : r;
    *filter = (header >> 4) & 3;
}

/* decode_28_nibbles / its 8-bit twin, for one sound unit: 28 samples with the unit's header, from `get(j)` the signed raw
 * values; writes dst[j * stride]. psx-spx: "The 4bit (or 8bit) samples are expanded to 16bit by left-shifting them by 12 (or 8),
 * that 16bit value is then right-shifted by the selected 'shift' amount"; `s = (t SHL shift) + ((old*f0 + older*f1+32)/64)`,
 * `s = MinMax(s,-8000h,+7FFFh)`, `older=old, old=s`. [A] the "/64" is a floor (arithmetic shift): the +32 is a rounding term and
 * psx-spx does not say what a negative sum does. */
static void unit_samples(u8 header, int bits, const s32 *raw28, s32 *old, s32 *older, s16 *dst, int stride) {
    int range, filter, j;
    s32 f0, f1;

    unit_params(header, &range, &filter);
    f0 = pos_table[filter];
    f1 = neg_table[filter];
    for (j = 0; j < 28; j++) {
        s32 expanded = raw28[j] * (bits == 4 ? 4096 : 256);    /* t SHL 12 (or 8), without a shift of a negative number */
        s32 s = asr(expanded, range) + asr(*old * f0 + *older * f1 + 32, 6);

        s = clamp16(s);
        dst[j * stride] = (s16)s;
        *older = *old;
        *old = s;
    }
}

static s32 signed4(u32 v) {
    return v >= 8 ? (s32)v - 16 : (s32)v;
}

static s32 signed8(u32 v) {
    return v >= 128 ? (s32)v - 256 : (s32)v;
}

void pc_xa_stream_reset(PcXaStream *st) {
    memset(st, 0, sizeof(*st));
}

/* psx-spx, "4th Subheader byte - Codinginfo": bits 0-1 mono/stereo (0, 1; 2-3 reserved), bit 2 sample rate (0 = 37800 Hz,
 * 1 = 18900 Hz; the table writes the field "2-2" yet lists 2-3 as reserved: [A] bits 2-3 are one field), bits 4-5 bits per sample
 * (0 = 4, 1 = 8; 2-3 reserved), bit 6 emphasis. [A] emphasis is not applied: psx-spx says "The exact XA-Emphasis formula is
 * unknown" and no known game uses it. */
static int coding_info(u8 coding, int *channels, u32 *rate, int *bits) {
    u32 ms = coding & 3u, rt = (coding >> 2) & 3u, bp = (coding >> 4) & 3u;

    if (ms > 1 || rt > 1 || bp > 1) {
        return -1;
    }
    *channels = ms == 0 ? 1 : 2;
    *rate = rt == 0 ? 37800u : 18900u;
    *bits = bp == 0 ? 4 : 8;
    return 0;
}

int pc_xa_decode_sector(PcXaStream *st, const u8 *raw, s16 *out, PcXaInfo *info) {
    const u8 *sub = raw + RAW_OFF_SUBHEADER;
    u8 coding = sub[3];
    int channels, bits, g, stereo;
    u32 rate;

    if (coding_info(coding, &channels, &rate, &bits) != 0) {
        return -1;
    }
    if (!st->have_identity || st->file != sub[0] || st->channel != sub[1] || st->coding != coding) {
        memset(st->hist, 0, sizeof(st->hist));
        st->have_identity = 1;
        st->file = sub[0];
        st->channel = sub[1];
        st->coding = coding;
    }
    stereo = channels == 2;
    for (g = 0; g < PC_XA_GROUPS; g++) {
        const u8 *src = raw + RAW_OFF_DATA + g * PC_XA_GROUP_BYTES;
        /* one group yields 112 (8-bit) or 224 (4-bit) samples in all: per channel 56 or 112 for stereo */
        s16 *dst = out + g * (bits == 4 ? 224 : 112);
        int blk, nib, j;

        if (bits == 4) {
            /* psx-spx decode_sector: for blk = 0..3, stereo decodes the LO nibbles (left) then the HI nibbles (right); mono the
             * first 28 samples (LO) then the next 28 (HI). The header byte of the unit is src[4 + blk*2 + nibble]; its data is
             * nibble `nibble` of the byte src[16 + blk + j*4]. */
            for (blk = 0; blk < 4; blk++) {
                for (nib = 0; nib < 2; nib++) {
                    s32 raw28[28];
                    int ch = stereo ? nib : 0;

                    for (j = 0; j < 28; j++) {
                        raw28[j] = signed4((src[16 + blk + j * 4] >> (nib * 4)) & 0x0Fu);
                    }
                    if (stereo) {
                        /* left and right of the same time position share an output frame: frame blk*28+j */
                        unit_samples(src[4 + blk * 2 + nib], 4, raw28, &st->hist[ch][0], &st->hist[ch][1],
                                     dst + (blk * 28) * 2 + nib, 2);
                    } else {
                        unit_samples(src[4 + blk * 2 + nib], 4, raw28, &st->hist[0][0], &st->hist[0][1],
                                     dst + (blk * 2 + nib) * 28, 1);
                    }
                }
            }
        } else {
            /* psx-spx, "XA-ADPCM Data Words": for 8bit, byte k of each data word is block k+1 (Mono) or, for stereo, the
             * left (k even) or right (k odd) of block k/2+1; the headers are src[4 + k]; 4 units a group (psx-spx marks
             * 08h..0Bh "unknown/unused for 8bit ADPCM") */
            for (blk = 0; blk < 4; blk++) {
                s32 raw28[28];
                int ch = stereo ? (blk & 1) : 0;

                for (j = 0; j < 28; j++) {
                    raw28[j] = signed8(src[16 + blk + j * 4]);
                }
                if (stereo) {
                    unit_samples(src[4 + blk], 8, raw28, &st->hist[ch][0], &st->hist[ch][1], dst + (blk >> 1) * 28 * 2 + ch, 2);
                } else {
                    unit_samples(src[4 + blk], 8, raw28, &st->hist[0][0], &st->hist[0][1], dst + blk * 28, 1);
                }
            }
        }
    }
    info->channels = channels;
    info->rate = rate;
    info->frames = (u32)(PC_XA_GROUPS * (bits == 4 ? 224 : 112)) / (u32)channels;
    return 0;
}

/* psx-spx, ATV0..ATV3 "Volume Level (00h..FFh) (00h=Off, FFh=Max/Double, 80h=Default/Normal)": the left output is the left input
 * through ATV0 plus the right input through ATV3, the right output the right input through ATV2 plus the left through ATV1;
 * each product is divided by 80h. [A] the division is a floor (arithmetic shift by 7), the sum is clamped to 16 bits: psx-spx
 * says the hardware saturates "up to double volume" and not beyond, which is not modelled. */
void pc_xa_mix(const CdlATV *vol, const s16 *in, int channels, u32 frames, s16 *out) {
    s32 l_to_l = vol->val0, l_to_r = vol->val1, r_to_r = vol->val2, r_to_l = vol->val3;
    u32 i;

    for (i = 0; i < frames; i++) {
        s32 l = in[i * (u32)channels];
        s32 r = channels == 2 ? in[i * 2 + 1] : l;    /* mono feeds both inputs */

        out[i * 2] = (s16)clamp16(asr(l * l_to_l + r * r_to_l, 7));
        out[i * 2 + 1] = (s16)clamp16(asr(r * r_to_r + l * l_to_r, 7));
    }
}

void pc_xa_sink_init(PcXaSink *s, PcXaRawFn raw, PcXaOutFn out, void *user) {
    memset(s, 0, sizeof(*s));
    s->raw = raw;
    s->out = out;
    s->user = user;
}

void pc_xa_sink_sector(const PcCdXaSector *sector, void *user) {
    PcXaSink *s = (PcXaSink *)user;
    PcXaInfo info;
    int was = s->stream.have_identity;
    PcXaStream before = s->stream;

    if (pc_xa_decode_sector(&s->stream, sector->raw, s->pcm, &info) != 0) {
        s->reserved++;
        return;
    }
    if (was && (before.file != s->stream.file || before.channel != s->stream.channel || before.coding != s->stream.coding)) {
        s->resets++;
    }
    s->sectors++;
    s->frames += info.frames;
    if (s->raw != NULL) {
        s->raw(s->pcm, info.channels, info.frames, info.rate, s->user);
    }
    if (s->out != NULL) {
        CdlATV vol;

        pc_cd_get_mix(&vol);
        pc_xa_mix(&vol, s->pcm, info.channels, info.frames, s->stereo);
        s->out(s->stereo, info.frames, info.rate, s->user);
    }
}

void pc_xa_sink_install(PcXaSink *s) {
    (void)pc_cd_set_xa_sink(pc_xa_sink_sector, s);
}

void pc_xa_sink_remove(void) {
    (void)pc_cd_set_xa_sink(NULL, NULL);
}

/* ---- XA into the sound clock (xa.h, "XA into the sound clock") ---- */

/* psx-spx, CDROM format chapter, "25-point Zigzag Interpolation": Table1..Table7, Index 1..29 (zigzag[X - 1][i - 1]); written
 * from the document's table, one row here per column there. */
static const s16 zigzag[PC_XA_ZIGZAG_PHASES][PC_XA_ZIGZAG_TAPS] = {
    {0, 0, 0, 0, 0, -0x0002, 0x000A, -0x0022, 0x0041, -0x0054, 0x0034, 0x0009, -0x010A, 0x0400, -0x0A78, 0x234C, 0x6794,
     -0x1780, 0x0BCD, -0x0623, 0x0350, -0x016D, 0x006B, 0x000A, -0x0010, 0x0011, -0x0008, 0x0003, -0x0001},
    {0, 0, 0, -0x0002, 0, 0x0003, -0x0013, 0x003C, -0x004B, 0x00A2, -0x00E3, 0x0132, -0x0043, -0x0267, 0x0C9D, 0x74BB,
     -0x11B4, 0x09B8, -0x05BF, 0x0372, -0x01A8, 0x00A6, -0x001B, 0x0005, 0x0006, -0x0008, 0x0003, -0x0001, 0},
    {0, 0, -0x0001, 0x0003, -0x0002, -0x0005, 0x001F, -0x004A, 0x00B3, -0x0192, 0x02B1, -0x039E, 0x04F8, -0x05A6, 0x7939,
     -0x05A6, 0x04F8, -0x039E, 0x02B1, -0x0192, 0x00B3, -0x004A, 0x001F, -0x0005, -0x0002, 0x0003, -0x0001, 0, 0},
    {0, -0x0001, 0x0003, -0x0008, 0x0006, 0x0005, -0x001B, 0x00A6, -0x01A8, 0x0372, -0x05BF, 0x09B8, -0x11B4, 0x74BB, 0x0C9D,
     -0x0267, -0x0043, 0x0132, -0x00E3, 0x00A2, -0x004B, 0x003C, -0x0013, 0x0003, 0, -0x0002, 0, 0, 0},
    {-0x0001, 0x0003, -0x0008, 0x0011, -0x0010, 0x000A, 0x006B, -0x016D, 0x0350, -0x0623, 0x0BCD, -0x1780, 0x6794, 0x234C,
     -0x0A78, 0x0400, -0x010A, 0x0009, 0x0034, -0x0054, 0x0041, -0x0022, 0x000A, -0x0001, 0, 0x0001, 0, 0, 0},
    {0x0002, -0x0008, 0x0010, -0x0023, 0x002B, 0x001A, -0x00EB, 0x027B, -0x0548, 0x0AFA, -0x16FA, 0x53E0, 0x3C07, -0x1249,
     0x080E, -0x0347, 0x015B, -0x0044, -0x0017, 0x0046, -0x0023, 0x0011, -0x0005, 0, 0, 0, 0, 0, 0},
    {-0x0005, 0x0011, -0x0023, 0x0046, -0x0017, -0x0044, 0x015B, -0x0347, 0x080E, -0x1249, 0x3C07, 0x53E0, -0x16FA, 0x0AFA,
     -0x0548, 0x027B, -0x00EB, 0x001A, 0x002B, -0x0023, 0x0010, -0x0008, 0x0002, 0, 0, 0, 0, 0, 0},
};

void pc_xa_resampler_reset(PcXaResampler *r) {
    memset(r->ring, 0, sizeof(r->ring));
    r->p = 0;
    r->sixstep = 6;
    r->in = 0;
    r->out = 0;
    r->n = 0;
}

/* ZigZagInterpolate(p, TableX) on one ring */
static s16 zigzag_interpolate(const s16 *ring, u32 p, const s16 *table) {
    s32 sum = 0;
    u32 i;

    for (i = 1; i <= PC_XA_ZIGZAG_TAPS; i++) {
        sum += asr((s32)ring[(p - i) & (PC_XA_ZIGZAG_RING - 1u)] * table[i - 1u], 15);
    }
    return (s16)clamp16(sum);
}

/* Output37800Hz for one frame (left, right); emits when the buffer fills */
static void output_37800(PcXaResampler *r, s16 l, s16 rt, PcXaEmitFn emit, void *user) {
    u32 j;

    r->ring[0][r->p & (PC_XA_ZIGZAG_RING - 1u)] = l;
    r->ring[1][r->p & (PC_XA_ZIGZAG_RING - 1u)] = rt;
    r->p++;
    if (--r->sixstep != 0) {
        return;
    }
    r->sixstep = 6;
    for (j = 0; j < PC_XA_ZIGZAG_PHASES; j++) {
        r->buf[r->n * 2u] = zigzag_interpolate(r->ring[0], r->p, zigzag[j]);
        r->buf[r->n * 2u + 1u] = zigzag_interpolate(r->ring[1], r->p, zigzag[j]);
        r->out++;
        if (++r->n == PC_XA_RESAMPLE_CHUNK) {
            emit(r->buf, r->n, user);
            r->n = 0;
        }
    }
}

u32 pc_xa_resample(PcXaResampler *r, const s16 *in, int channels, u32 frames, u32 rate, PcXaEmitFn emit, void *user) {
    uint64_t before = r->out;
    u32 repeat = rate == 37800u ? 1u : rate == 18900u ? 2u : 0u;
    u32 k;

    if (repeat == 0 || (channels != 1 && channels != 2) || frames == 0) {
        return 0;
    }
    r->n = 0;
    for (k = 0; k < frames; k++) {
        s16 l = in[k * (u32)channels];
        s16 rt = channels == 2 ? in[k * 2u + 1u] : l;    /* mono into both rings */
        u32 t;

        for (t = 0; t < repeat; t++) {
            output_37800(r, l, rt, emit, user);
        }
    }
    if (r->n > 0) {
        emit(r->buf, r->n, user);
        r->n = 0;
    }
    r->in += frames;
    return (u32)(r->out - before);
}

/* CdMix at 44,100 Hz, in place (pc_xa_mix reads each frame before it writes it), then the sound sink */
static void emit_to_sound(s16 *lr, u32 frames, void *user) {
    CdlATV vol;

    (void)user;
    pc_cd_get_mix(&vol);
    pc_xa_mix(&vol, lr, 2, frames, lr);
    pc_sound_cd_input(lr, frames);
}

void pc_xa_to_sound(const s16 *samples, int channels, u32 frames, u32 rate, void *user) {
    pc_xa_resample((PcXaResampler *)user, samples, channels, frames, rate, emit_to_sound, NULL);
}
