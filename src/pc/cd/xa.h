#ifndef PC_XA_H
#define PC_XA_H

#include "cd_drive.h"

#include <stdint.h>

/* The XA-ADPCM decoder and its sink adapter (docs/pc-port/cd-layer.md, "CD layer", "XA"). Written from psx-spx ("CDROM XA Subheader, File,
 * Channel, Interleave" and "CDROM XA Audio ADPCM Compression"); tools/pc/xa_ref.py is the independent second reading the exit test
 * (`make pc-xa`) compares it with, sample for sample. Nothing here knows about SDL: it turns the drive's XA sectors into PCM and
 * hands the PCM to callbacks. */

#define PC_XA_GROUPS 18                            /* psx-spx: "Each sector consists of 12h 128-byte portions" */
#define PC_XA_GROUP_BYTES 128
#define PC_XA_MAX_SAMPLES (PC_XA_GROUPS * 8 * 28)  /* the most one sector holds: 4-bit mono, 8 units of 28 per group */

/* The state of one stream: the old/older history of each channel (left/right for stereo, [0] for mono). [A] (psx-spx leaves the
 * values "usually that from the previous part ... or whatever" at the start): zero at the first sector, carried across sound groups
 * and sectors, zeroed again when the stream's identity (file, channel, coding byte) differs from the previous sector's. */
typedef struct {
    int have_identity;
    u8 file, channel, coding;
    s32 hist[2][2];    /* [channel][0] = old, [1] = older */
} PcXaStream;

typedef struct {
    int channels;    /* 1 or 2 */
    u32 rate;        /* 37800 or 18900 */
    u32 frames;      /* per channel */
} PcXaInfo;

void pc_xa_stream_reset(PcXaStream *st);

/* Decodes one raw 2352-byte audio sector (the subheader, then 18 sound groups of 128 bytes) into `out` (at least
 * PC_XA_MAX_SAMPLES values): mono one sample per frame, stereo left and right alternating. The coding byte is the sector's own.
 * 0, or -1 when it holds a reserved value (the sector is skipped and the state left alone [A]; `info` is not written). */
int pc_xa_decode_sector(PcXaStream *st, const u8 *raw, s16 *out, PcXaInfo *info);

/* The CD volume matrix (psx-spx, "CDROM Controller", ATV0..ATV3: L->L, L->R, R->R, R->L, 0x80 = normal, 0xFF = double). [A] the
 * fields of CdlATV are in that register order: val0 = ATV0, val1 = ATV1, val2 = ATV2, val3 = ATV3 (the game's stereo setting
 * is val0 = val2 = volume, val1 = val3 = 0, psx-spx's own example "80h,0,80h,0"). A mono stream feeds both CD inputs. Writes
 * `frames` stereo frames (left, right) to `out`. */
void pc_xa_mix(const CdlATV *vol, const s16 *in, int channels, u32 frames, s16 *out);

/* ---- the adapter for pc_cd_set_xa_sink ---- */

/* The decoder's output, before the volume matrix: native layout (`channels` 1 or 2), `frames` per channel. */
typedef void (*PcXaRawFn)(const s16 *samples, int channels, u32 frames, u32 rate, void *user);
/* After pc_xa_mix with the volumes CdMix last stored: stereo frames. */
typedef void (*PcXaOutFn)(const s16 *stereo, u32 frames, u32 rate, void *user);

typedef struct {
    PcXaStream stream;
    PcXaRawFn raw;    /* either may be NULL */
    PcXaOutFn out;
    void *user;
    u32 sectors;      /* decoded */
    u32 reserved;     /* skipped: reserved coding byte */
    uint64_t frames;       /* decoded, per channel */
    u32 resets;       /* history zeroed by a change of identity (the first sector's is not counted) */
    s16 pcm[PC_XA_MAX_SAMPLES];
    s16 stereo[PC_XA_MAX_SAMPLES * 2];
} PcXaSink;

void pc_xa_sink_init(PcXaSink *s, PcXaRawFn raw, PcXaOutFn out, void *user);
/* The drive's sink function (what pc_cd_set_xa_sink takes), `user` is the PcXaSink. */
void pc_xa_sink_sector(const PcCdXaSector *sector, void *user);
/* pc_cd_set_xa_sink(pc_xa_sink_sector, s). */
void pc_xa_sink_install(PcXaSink *s);
/* pc_cd_set_xa_sink(NULL, NULL): the drive's default sink again. */
void pc_xa_sink_remove(void);

/* ---- XA into the sound clock (D9 S6; docs/pc-port/clock-and-pad.md, "Sound clock (D9 S6)") ---- */

/* The hardware's XA conversion to 44,100 Hz, from psx-spx, CDROM format chapter, "25-point Zigzag Interpolation":
 *   Output37800Hz(sample): ringbuf[p AND 1Fh]=sample, p=p+1, sixstep=sixstep-1; if sixstep=0: sixstep=6 and output
 *   ZigZagInterpolate(p,Table1) .. ZigZagInterpolate(p,Table7) (seven 44,100 Hz samples per six 37,800 Hz ones);
 *   ZigZagInterpolate(p,TableX): sum of (ringbuf[(p-i) AND 1Fh]*TableX[i])/8000h for i=1..29, MinMax(-8000h,+7FFFh).
 * Where psx-spx is silent (docs/pc-port/clock-and-pad.md, "Sound clock (D9 S6)", "XA into the sink"):
 * [A] one ring per output side (left, right); a mono sample goes into both rings, so mono gives left = right.
 * [A] 18,900 Hz: each input sample goes through Output37800Hz twice (psx-spx: "lower-pitch zigzag ... spread across about
 *     fifty 44100Hz samples"; it gives no 18,900 Hz table), so 6 input frames make 14 output frames.
 * [A] "/8000h" is a floor (an arithmetic shift by 15), per term, as the ADPCM "/64" in the decoder above.
 * [A] start-up (reset): rings zero, p = 0, sixstep = 6 (psx-spx: the counter is "uninitialized random" on power-up).
 *     Nothing is cleared at a rate change, a channel-mode change, a new file/channel or a seek: the rings, p and sixstep carry.
 * The output count after n frames at 37,800 Hz from a reset is floor(n / 6) * 7 (at 18,900 Hz floor(2n / 6) * 7), whatever
 * the burst sizes; a sector (2016 or 4032 frames per side) is a multiple of six. */
#define PC_XA_ZIGZAG_RING 32u
#define PC_XA_ZIGZAG_TAPS 29u
#define PC_XA_ZIGZAG_PHASES 7u
#define PC_XA_RESAMPLE_CHUNK 1024u   /* output frames per emit call, at most */

typedef struct {
    s16 ring[2][PC_XA_ZIGZAG_RING];  /* ringbuf, left and right */
    u32 p;                           /* the ring position (p AND 1Fh is the next slot) */
    u32 sixstep;                     /* 1..6 */
    uint64_t in;                     /* input frames taken (any rate) */
    uint64_t out;                    /* output frames made */
    u32 n;                           /* frames in buf not yet emitted (only inside pc_xa_resample) */
    s16 buf[PC_XA_RESAMPLE_CHUNK * 2];
} PcXaResampler;

/* `lr` is the resampler's own buffer: the callback may change it in place (pc_xa_to_sound applies CdMix there). */
typedef void (*PcXaEmitFn)(s16 *lr, u32 frames, void *user);

void pc_xa_resampler_reset(PcXaResampler *r);
/* Takes `frames` frames of `channels` (1 or 2) samples at `rate` (37,800 or 18,900; any other rate or channel count is
 * dropped, returns 0), in the decoder's native layout, and emits the 44,100 Hz stereo frames they complete, in pieces of at
 * most PC_XA_RESAMPLE_CHUNK. Returns the number of frames emitted. */
u32 pc_xa_resample(PcXaResampler *r, const s16 *in, int channels, u32 frames, u32 rate, PcXaEmitFn emit, void *user);
/* A PcXaRawFn (pc_xa_sink_init's `raw`: the decoder's output, before the volume matrix) with `user` = a PcXaResampler:
 * resamples, then applies pc_xa_mix with the volumes CdMix last stored to each 44,100 Hz piece, and hands it to
 * pc_sound_cd_input. [A] the volume matrix after the conversion: psx-spx resamples "the 37800Hz XA-ADPCM output" and gives
 * ATV0..ATV3 as the CD's output volumes (CD-DA, 44,100 Hz, goes through them too); it does not state the order. */
void pc_xa_to_sound(const s16 *samples, int channels, u32 frames, u32 rate, void *user);

#endif /* PC_XA_H */
