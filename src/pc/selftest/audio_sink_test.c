/* The sound output's sink (src/pc/sdl/audio.c, pc_audio_install; docs/pc-port/clock-and-pad.md, "Sound output (D9 S7)", the S5 adapter): the
 * frames the S6 clock asks for are mixed by the software SPU, CD input reaches the SPU's CD FIFO at the sink's CD volume, and the
 * sequencer ticks once per vblank after the render of that vblank's interval. Synthetic: one hand-made ADPCM block, constant CD
 * frames and a public-format SEQ of volume controls; no device (the test ring, drained by the test). */
#include "selftest_cases.h"

#include "psyq/libsnd.h"
#include "../psyq/libsnd_seq.h"
#include "audio.h"
#include "cd_drive.h"
#include "cd_model.h"
#include "clock.h"
#include "runtime.h"
#include "snd.h"
#include "sound_clock.h"
#include "spu.h"
#include "xa.h"

#include <stdint.h>
#include <string.h>

static SelftestCheckFn chk;
#define CHECK(cond) chk((cond) != 0, #cond, __FILE__, __LINE__)

#define VB_FRAMES 735u                  /* frames a vblank: 150 ticks x 49 / 10 */
#define VOICE_VBLANKS 8u
#define VOICE_ADDR 0x1000u              /* SPU byte address of the test block */
#define SEQ_AT 0x150000u                /* ps1ram offset of the test SEQ (as seqtest) */
#define SEQ_STEPS 6                     /* delta-1 events after the first */

/* a fresh clock on a vblank boundary, the sound side restarted (as audio_out_test.c) */
static void fresh_clock(void) {
    pc_clock_reset();
    pc_clock_advance(pc_clock_ticks_to_vblank());
    pc_clock_reset();
    pc_sound_reset();
}

/* One looping block (header: shift 0, filter 0; flags loop start + repeat + end), non-zero nibbles; voice 0 keyed at full
 * volume and pitch 1000h with a fast attack; main volume 3FFFh. The same call before the sink run and before the direct run. */
static void voice_setup(void) {
    static const u8 block[PC_SPU_BLOCK_BYTES] = {
        0x00, PC_SPU_FLAG_START | PC_SPU_FLAG_REPEAT | PC_SPU_FLAG_END,
        0x71, 0x23, 0xF5, 0x4A, 0x96, 0x0C, 0x3E, 0xD8, 0x12, 0x7F, 0x80, 0x65, 0xB4, 0x2C,
    };
    PcSpuVoice p;

    pc_snd_reset();
    pc_spu_reset();
    CHECK(pc_spu_write(VOICE_ADDR, block, sizeof(block)) == 0);
    memset(&p, 0, sizeof(p));
    p.set = PC_SPU_SET_ALL;
    p.vol_l = 0x3FFF;
    p.vol_r = 0x3FFF;
    p.pitch = 0x1000;
    p.adsr1 = 0x030F;
    p.adsr2 = 0;
    p.start = VOICE_ADDR;
    p.repeat = VOICE_ADDR;
    CHECK(pc_spu_voice_set(0, &p) == 0);
    pc_spu_main_volume(0x3FFF, 0x3FFF);
    pc_spu_key_on(1u);
}

/* A keyed voice through the clock and the sink, drained each vblank, against pc_spu_render run directly: bit-exact, not
 * silent, N x 735 x 4 bytes. */
static void test_voice(int card) {
    static s16 got[VOICE_VBLANKS * (VB_FRAMES + 1u) * 2u], want[VOICE_VBLANKS * VB_FRAMES * 2u];
    PcAudioOut *out = pc_audio_test_open_ring();
    u32 i, n = 0, bad = 0, nonzero = 0;

    CHECK(out != NULL);
    if (out == NULL) {
        return;
    }
    voice_setup();
    fresh_clock();
    pc_audio_install(out);
    for (i = 0; i < VOICE_VBLANKS; i++) {
        u32 k;

        if (card && i == VOICE_VBLANKS / 2) {
            /* A five-slot scan must not drop, repeat or fade any sample. */
            for (int slot = 0; slot < 5; slot++) {
                pc_audio_card_delay(out, 1);
                pc_audio_set_unpaced(out, 1);
                pc_clock_advance(72u * PC_CLOCK_VBLANK_TICKS);
                pc_audio_card_delay(out, 0);
                pc_audio_set_unpaced(out, 0);
            }
            CHECK(pc_audio_stats(out).frames_in == (uint64_t)i * VB_FRAMES);
        }
        pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
        k = pc_audio_test_drain(out, got + 2u * n, VB_FRAMES + 1u);
        if (k != VB_FRAMES) {
            bad++;
        }
        n += k;
    }
    CHECK(bad == 0);
    CHECK(n * 4u == VOICE_VBLANKS * VB_FRAMES * 4u);
    CHECK(pc_audio_stats(out).frames_in == (uint64_t)VOICE_VBLANKS * VB_FRAMES && pc_audio_stats(out).dropped == 0u);
    CHECK(pc_audio_close(out, 0) == 0);

    voice_setup();
    pc_spu_render(want, VOICE_VBLANKS * VB_FRAMES);
    for (i = 0; i < VOICE_VBLANKS * VB_FRAMES * 2u; i++) {
        nonzero += want[i] != 0;
    }
    CHECK(nonzero > VOICE_VBLANKS * VB_FRAMES);  /* most samples of both channels */
    CHECK(memcmp(got, want, sizeof(want)) == 0);
    pc_snd_reset();
    pc_spu_reset();
}

/* No voice keyed, main volume set: all zero. 20 vblanks undrained overfill the ring (4410 frames): every frame put is drained,
 * dropped or still queued. */
static void test_silence(void) {
    static s16 lr[PC_AUDIO_QUEUE_CAP_FRAMES * 2u];
    PcAudioOut *out = pc_audio_test_open_ring();
    PcAudioStats st;
    u32 i, n, bad = 0;

    CHECK(out != NULL);
    if (out == NULL) {
        return;
    }
    pc_snd_reset();
    pc_spu_reset();
    pc_spu_main_volume(0x3FFF, 0x3FFF);
    fresh_clock();
    pc_audio_install(out);
    for (i = 0; i < 20; i++) {
        pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
    }
    st = pc_audio_stats(out);
    CHECK(st.frames_in == 20u * VB_FRAMES);
    CHECK(st.dropped > 0u && st.queued_bytes == PC_AUDIO_QUEUE_CAP_FRAMES * 4u);
    CHECK(st.frames_in == st.frames_device + st.dropped + st.queued_bytes / 4u);
    memset(lr, 0x5A, sizeof(lr));
    n = pc_audio_test_drain(out, lr, PC_AUDIO_QUEUE_CAP_FRAMES);
    CHECK(n == PC_AUDIO_QUEUE_CAP_FRAMES);
    for (i = 0; i < n * 2u; i++) {
        bad += lr[i] != 0;
    }
    CHECK(bad == 0);
    st = pc_audio_stats(out);
    CHECK(st.frames_device == n && st.queued_bytes == 0u);
    CHECK(st.frames_in == st.frames_device + st.dropped + st.queued_bytes / 4u);
    CHECK(pc_audio_close(out, 0) == 0);
    pc_spu_reset();
}

/* the frames of lr[0..n) that are not (l, r) */
static u32 count_not(const s16 *lr, u32 n, s16 l, s16 r) {
    u32 i, bad = 0;

    for (i = 0; i < n; i++) {
        bad += lr[2u * i] != l || lr[2u * i + 1u] != r;
    }
    return bad;
}

/* CD input through pc_sound_cd_input at the SPU's CD volume (D9 S8): muted after the reset (0); SsSetSerialVol(0, 7Fh, 40h) sets
 * it to (7FFEh, 4080h) (x * 7FFEh / 7Fh, D9 S19: 64 * 32766 / 127 = 16512), so CD (1000, -1000) plays as (999, -504) before the main
 * volume 3FFFh (level 7FFEh) and (998, -504) after it, worked out by hand from psx-spx's ">> 15" products (an arithmetic shift:
 * -16512000 >> 15 = -504, -504 * 32766 >> 15 = -504). Then a full FIFO (PC_SPU_CD_FIFO_FRAMES): the refused frames are counted in cd_dropped. */
static void test_cd(void) {
    static s16 cd[(PC_SPU_CD_FIFO_FRAMES + 100u) * 2u], lr[VB_FRAMES * 2u];
    PcAudioOut *out = pc_audio_test_open_ring();
    u32 i;

    CHECK(out != NULL);
    if (out == NULL) {
        return;
    }
    for (i = 0; i < PC_SPU_CD_FIFO_FRAMES + 100u; i++) {
        cd[2u * i] = 1000;
        cd[2u * i + 1u] = -1000;
    }
    pc_snd_reset();
    pc_spu_reset();
    pc_spu_main_volume(0x3FFF, 0x3FFF);
    fresh_clock();
    pc_audio_install(out);

    /* the reset volume (0): the frames are taken and play silent */
    pc_sound_cd_input(cd, VB_FRAMES);
    CHECK(pc_spu_cd_queued() == VB_FRAMES);
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
    CHECK(pc_audio_test_drain(out, lr, VB_FRAMES) == VB_FRAMES);
    CHECK(pc_spu_cd_queued() == 0u);
    CHECK(count_not(lr, VB_FRAMES, 0, 0) == 0u);

    /* the set volume */
    SsSetSerialVol(0, 0x7F, 0x40);
    {
        int16_t vol[2];

        pc_spu_cd_volume(vol);
        CHECK(vol[0] == 0x7FFE && vol[1] == 16512);
    }
    pc_sound_cd_input(cd, VB_FRAMES);
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
    CHECK(pc_audio_test_drain(out, lr, VB_FRAMES) == VB_FRAMES);
    CHECK(count_not(lr, VB_FRAMES, 998, -504) == 0u);
    CHECK(pc_audio_stats(out).cd_dropped == 0u);

    /* a full FIFO: PC_SPU_CD_FIFO_FRAMES + 100 offered, PC_SPU_CD_FIFO_FRAMES taken; then 50 more, all refused; one vblank plays 735 of them */
    pc_sound_cd_input(cd, PC_SPU_CD_FIFO_FRAMES + 100u);
    CHECK(pc_spu_cd_queued() == PC_SPU_CD_FIFO_FRAMES);
    CHECK(pc_audio_stats(out).cd_dropped == 100u);
    pc_sound_cd_input(cd, 50u);
    CHECK(pc_audio_stats(out).cd_dropped == 150u);
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
    CHECK(pc_audio_test_drain(out, lr, VB_FRAMES) == VB_FRAMES);
    CHECK(count_not(lr, VB_FRAMES, 998, -504) == 0u);
    CHECK(pc_spu_cd_queued() == PC_SPU_CD_FIFO_FRAMES - VB_FRAMES);
    CHECK(pc_audio_close(out, 0) == 0);
    pc_spu_reset();
}

/* The sequencer's own tick count, as its observer sees it at each event, against the clock's: every event's sound_tick equals
 * pc_sound_seq_ticks(), and the frames put by then are sound_tick x 735 (the tick comes after the render of its interval;
 * the swapped order would show (sound_tick - 1) x 735). */
static PcAudioOut *seq_out;
static u32 seq_events, seq_last_tick, seq_bad_count, seq_bad_order;

static void seq_observe(int access, int sequence, u32 sound_tick, u8 status, u8 a, u8 b) {
    (void)access;
    (void)sequence;
    (void)status;
    (void)a;
    (void)b;
    seq_events++;
    seq_last_tick = sound_tick;
    if ((uint64_t)sound_tick != pc_sound_seq_ticks()) {
        seq_bad_count++;
    }
    if (pc_audio_stats(seq_out).frames_in != (uint64_t)sound_tick * VB_FRAMES) {
        seq_bad_order++;
    }
}

static void test_seq_tick(void) {
    /* control 7 on channel 0 at delta 0, then running status at delta 1, end of track at delta 1. Resolution 60 and tempo
     * 1,000,000 us make delta 1 one sound tick: the first two events come on tick 1, then one a tick, the end on tick
     * SEQ_STEPS + 1. */
    static u8 events[4 + 3 * SEQ_STEPS + 4];
    static s16 lr[VB_FRAMES * 2u];
    u8 *p = ps1ram + SEQ_AT, *e = events;
    u32 i, bad_ticks = 0, bad_last = 0;
    int j;

    *e++ = 0; *e++ = 0xB0; *e++ = 7; *e++ = 64;
    for (j = 0; j < SEQ_STEPS; j++) {
        *e++ = 1; *e++ = 7; *e++ = 64;
    }
    *e++ = 1; *e++ = 0xFF; *e++ = 0x2F; *e++ = 0;
    /* PS1-layout: SEQ magic +0, version +4, resolution +8, tempo +10, meter +13/+14, events +15 (as seqtest). */
    memcpy(p, "pQES", 4);
    p[4] = 0; p[5] = 0; p[6] = 0; p[7] = 1;
    p[8] = 0; p[9] = 60;
    p[10] = 0x0F; p[11] = 0x42; p[12] = 0x40;  /* 1,000,000 */
    p[13] = 4; p[14] = 2;
    memcpy(p + 15, events, sizeof(events));

    seq_out = pc_audio_test_open_ring();
    CHECK(seq_out != NULL);
    if (seq_out == NULL) {
        return;
    }
    seq_events = seq_last_tick = seq_bad_count = seq_bad_order = 0;
    pc_snd_reset();
    pc_spu_reset();
    SsSetTableSize(NULL, 4, 4);
    pc_snd_seq_observe(seq_observe);
    CHECK(SsSeqOpen(SEQ_AT, 0) == 0);
    SsSeqPlay(0, 1, 1);
    fresh_clock();
    pc_audio_install(seq_out);
    for (i = 1; i <= SEQ_STEPS + 3u; i++) {
        pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
        (void)pc_audio_test_drain(seq_out, lr, VB_FRAMES);
        if (pc_sound_seq_ticks() != i) {
            bad_ticks++;
        }
        if (seq_last_tick != (i <= SEQ_STEPS + 1u ? i : SEQ_STEPS + 1u)) {
            bad_last++;
        }
    }
    CHECK(bad_ticks == 0);
    CHECK(bad_last == 0);
    CHECK(seq_events == SEQ_STEPS + 2u);
    CHECK(seq_bad_count == 0);
    CHECK(seq_bad_order == 0);
    CHECK(pc_audio_close(seq_out, 0) == 0);
    seq_out = NULL;
    pc_snd_reset();
    pc_spu_reset();
}

/* D9 S15, the XA sink pc_game installs (pc_audio_install_xa): a synthetic XA sector, given to the sink the drive now holds as the
 * drive gives it (pc_cd_get_xa_sink), reaches cd_input through psx-spx's zigzag conversion. Four sectors, one per rate and
 * channel mode: file 1, channel 1, submode audio + real-time + form 2, coding 01h / 00h / 05h / 04h (stereo or mono, 37,800 or
 * 18,900 Hz, 4-bit); every unit header 02h (range 2, filter 0), so each decoded sample is t x 1024 (psx-spx: "t SHL shift",
 * shift = 12 - 2, no filter term) for the nibble t: frame k's left t = ((7k + 5(k >> 3)) AND 15) - 8, right
 * t = ((11k + 3(k >> 2) + 6) AND 15) - 8 (mono: the left formula over the 4032 samples). CdMix 80h,0,80h,0 passes the 44,100 Hz
 * frames unchanged; the CD volume register at 7FFFh (set directly: SsSetSerialVol's 7Fh gives 7FFEh since D9 S19) and the main
 * volume 3FFFh (level 7FFEh) scale them by
 * psx-spx's ">> 15" products. The expected values come from the separate reading tools/pc/xa_zigzag_ref.py sink (its own
 * table, the same formulas): the frames made, the drops at the CD queue (none since m7-sndxadrop1: it holds two sectors), frames 1000..1007 of the three vblanks
 * drained (2205 frames) and an FNV-1a 32 over those 2205 frames (each value as a little-endian u16). */
#define XA_RAW_BYTES 2352u
#define XA_DRAIN (3u * VB_FRAMES)

typedef struct {
    u8 coding;
    u32 frames;          /* decoded, per channel */
    u32 cd_in;
    u32 cd_dropped;
    s16 mid[8][2];       /* drained frames 1000..1007 */
    u32 fnv;
} XaCase;

static const XaCase xa_cases[4] = {
    {0x01, 2016u, 2352u, 0u,
     {{4054, -1544}, {-4580, -4843}, {-4650, -4929}, {1047, 5190}, {-6288, 548}, {-5144, -3021}, {6128, -7454}, {817, -2131}},
     0x9B592A6Cu},
    {0x00, 4032u, 4704u, 0u,
     {{4054, 4054}, {-4580, -4580}, {-4650, -4650}, {1047, 1047}, {-6288, -6288}, {-5144, -5144}, {6128, 6128}, {817, 817}},
     0x208A6A99u},
    {0x05, 2016u, 4704u, 0u,
     {{-3413, 7057}, {-3083, 4378}, {-7143, 3856}, {-6515, 3722}, {-398, -531}, {-281, -946}, {3078, -2804}, {8323, -7406}},
     0x6CA340FBu},
    {0x04, 4032u, 9408u, 0u,
     {{-3413, -3413}, {-3083, -3083}, {-7143, -7143}, {-6515, -6515}, {-398, -398}, {-281, -281}, {3078, 3078}, {8323, 8323}},
     0x91BD4631u},
};

static int xa_t_left(u32 k) {
    return (int)((7u * k + 5u * (k >> 3)) & 15u) - 8;
}

static int xa_t_right(u32 k) {
    return (int)((11u * k + 3u * (k >> 2) + 6u) & 15u) - 8;
}

/* psx-spx decode_sector: group g's data byte 16 + blk + j x 4 holds unit 2blk (low nibble) and 2blk + 1 (high nibble), sample j;
 * stereo units are left/right of frames 112g + 28blk + j, mono units are samples 224g + 28 x unit + j */
static void xa_build(u8 *raw, u8 coding) {
    u32 g;
    u32 blk;
    u32 j;

    memset(raw, 0, XA_RAW_BYTES);
    /* PS1-layout: the raw sector's subheader, bytes 16..19 and their copy 20..23 (psx-spx, "CDROM Sector Encoding") */
    raw[16] = raw[20] = 1;       /* file */
    raw[17] = raw[21] = 1;       /* channel */
    raw[18] = raw[22] = 0x64;    /* submode: real-time 40h, form 2 20h, audio 04h */
    raw[19] = raw[23] = coding;
    for (g = 0; g < PC_XA_GROUPS; g++) {
        u8 *grp = raw + 24u + g * PC_XA_GROUP_BYTES;

        memset(grp, 0x02, 16u);
        for (blk = 0; blk < 4u; blk++) {
            for (j = 0; j < 28u; j++) {
                int lo;
                int hi;

                if (coding & 0x01u) {
                    lo = xa_t_left(112u * g + 28u * blk + j);
                    hi = xa_t_right(112u * g + 28u * blk + j);
                } else {
                    lo = xa_t_left(224u * g + 28u * (2u * blk) + j);
                    hi = xa_t_left(224u * g + 28u * (2u * blk + 1u) + j);
                }
                grp[16u + blk + j * 4u] = (u8)(((unsigned)lo & 15u) | (((unsigned)hi & 15u) << 4));
            }
        }
    }
}

static u32 xa_fnv(const s16 *v, u32 n) {
    u32 h = 0x811C9DC5u;
    u32 i;

    for (i = 0; i < n; i++) {
        u16 u = (u16)v[i];

        h = (h ^ (u & 0xFFu)) * 0x01000193u;
        h = (h ^ (u >> 8)) * 0x01000193u;
    }
    return h;
}

static void test_xa_case(const XaCase *xc) {
    static u8 raw[XA_RAW_BYTES];
    static s16 lr[XA_DRAIN * 2u];
    static const CdlATV unity = {0x80, 0, 0x80, 0};
    static const CdlATV off = {0, 0, 0, 0};
    PcAudioOut *out = pc_audio_test_open_ring();
    PcCdXaSink fn = NULL;
    void *user = NULL;
    PcCdXaSector sector;
    PcAudioStats st;
    u32 queued = xc->cd_in - xc->cd_dropped;
    u32 k;
    int mid_ok = 1;

    CHECK(out != NULL);
    if (out == NULL) {
        return;
    }
    xa_build(raw, xc->coding);
    sector.lba = 100;
    sector.file = 1;
    sector.channel = 1;
    sector.submode = 0x64;
    sector.coding = xc->coding;
    sector.raw = raw;

    pc_snd_reset();
    pc_spu_reset();
    pc_spu_main_volume(0x3FFF, 0x3FFF);
    (void)pc_spu_cd_input(NULL, 0, 0x7FFF, 0x7FFF);
    pc_cd_drive_set_mix(&unity);
    fresh_clock();
    pc_audio_install(out);
    pc_cd_get_xa_sink(&fn, &user);
    CHECK(fn == NULL && user == NULL);    /* before: the drive's default sink */
    pc_audio_install_xa(out);
    pc_cd_get_xa_sink(&fn, &user);
    CHECK(fn == pc_xa_sink_sector && user != NULL);
    if (fn == NULL) {
        (void)pc_audio_close(out, 0);
        return;
    }
    fn(&sector, user);
    st = pc_audio_stats(out);
    CHECK(st.xa_sectors == 1u && st.xa_reserved == 0u && st.xa_frames == xc->frames);
    CHECK(st.cd_in == xc->cd_in && st.cd_dropped == xc->cd_dropped);
    CHECK(pc_spu_cd_queued() == queued);

    pc_clock_advance(3u * PC_CLOCK_VBLANK_TICKS);
    CHECK(pc_audio_test_drain(out, lr, XA_DRAIN) == XA_DRAIN);
    for (k = 0; k < 8u; k++) {
        if (lr[(1000u + k) * 2u] != xc->mid[k][0] || lr[(1000u + k) * 2u + 1u] != xc->mid[k][1]) {
            mid_ok = 0;
        }
    }
    CHECK(mid_ok);
    CHECK(xa_fnv(lr, XA_DRAIN * 2u) == xc->fnv);
    CHECK(pc_spu_cd_queued() == queued - XA_DRAIN);

    /* the close puts the drive's default sink back */
    CHECK(pc_audio_close(out, 0) == 0);
    pc_cd_get_xa_sink(&fn, &user);
    CHECK(fn == NULL && user == NULL);
    pc_cd_drive_set_mix(&off);
    pc_spu_reset();
}

/* m7-sndxadrop1: the slowest XA stream through the sink. The game-over route plays 18,900 Hz mono XA (coding 04h) on one channel
 * of 32 at double speed: one sector every 32 x PC_CD_SECTOR_TICKS_2X = 1,920 ticks, each 9,408 frames at 44,100 Hz, which
 * is 1,920 ticks of sound (49/10 frames a tick). The sink hands a sector's frames over when it is delivered, so the queue must
 * take a whole sector on top of what is left of the one before; the 4,096-frame queue refused 5,312 of each (308,096 frames on
 * that route). Stream: 8 sectors at that spacing, each one accepted whole, the queue empty again exactly when the next falls
 * due (the audio plays at its own rate), 9,408 frames rendered per interval, the first 2,205 as xa_cases[3]'s, nothing
 * dropped. Bound: two sectors at one instant fit (2 x 9,408 = PC_SPU_CD_FIFO_FRAMES), a third is refused whole and counted. */
#define XA_SLOW_SECTORS 8u
#define XA_SLOW_FRAMES 9408u
#define XA_SLOW_TICKS (32u * PC_CD_SECTOR_TICKS_2X)

static void test_xa_slow_stream(void) {
    static u8 raw[XA_RAW_BYTES];
    static s16 lr[XA_SLOW_FRAMES * 2u];
    static const CdlATV unity = {0x80, 0, 0x80, 0};
    static const CdlATV off = {0, 0, 0, 0};
    PcAudioOut *out = pc_audio_test_open_ring();
    PcCdXaSink fn = NULL;
    void *user = NULL;
    PcCdXaSector sector;
    PcAudioStats st;
    u32 i;
    int whole = 1, emptied = 1, rendered = 1;

    CHECK(XA_SLOW_TICKS * PC_SOUND_FRAMES_NUM == XA_SLOW_FRAMES * PC_SOUND_FRAMES_DEN);
    CHECK(2u * XA_SLOW_FRAMES == PC_SPU_CD_FIFO_FRAMES);
    CHECK(out != NULL);
    if (out == NULL) {
        return;
    }
    xa_build(raw, 0x04);
    sector.lba = 100;
    sector.file = 1;
    sector.channel = 1;
    sector.submode = 0x64;
    sector.coding = 0x04;
    sector.raw = raw;
    pc_snd_reset();
    pc_spu_reset();
    pc_spu_main_volume(0x3FFF, 0x3FFF);
    (void)pc_spu_cd_input(NULL, 0, 0x7FFF, 0x7FFF);
    pc_cd_drive_set_mix(&unity);
    fresh_clock();
    pc_audio_install(out);
    pc_audio_install_xa(out);
    pc_cd_get_xa_sink(&fn, &user);
    CHECK(fn == pc_xa_sink_sector && user != NULL);
    if (fn == NULL) {
        (void)pc_audio_close(out, 0);
        return;
    }
    for (i = 0; i < XA_SLOW_SECTORS; i++) {
        if (pc_spu_cd_queued() != 0u) {
            emptied = 0;
        }
        fn(&sector, user);
        if (pc_spu_cd_queued() != XA_SLOW_FRAMES) {
            whole = 0;
        }
        pc_clock_advance(XA_SLOW_TICKS);
        if (pc_audio_test_drain(out, lr, XA_SLOW_FRAMES) != XA_SLOW_FRAMES) {
            rendered = 0;
        }
        if (i == 0) {
            CHECK(xa_fnv(lr, XA_DRAIN * 2u) == xa_cases[3].fnv);
        }
    }
    CHECK(whole);
    CHECK(emptied);
    CHECK(rendered);
    CHECK(pc_spu_cd_queued() == 0u);
    st = pc_audio_stats(out);
    CHECK(st.xa_sectors == XA_SLOW_SECTORS && st.xa_frames == XA_SLOW_SECTORS * 4032u);
    CHECK(st.cd_in == XA_SLOW_SECTORS * XA_SLOW_FRAMES && st.cd_dropped == 0u);

    /* the bound: two at one instant fit, a third is refused whole */
    fn(&sector, user);
    fn(&sector, user);
    CHECK(pc_spu_cd_queued() == PC_SPU_CD_FIFO_FRAMES);
    CHECK(pc_audio_stats(out).cd_dropped == 0u);
    fn(&sector, user);
    CHECK(pc_spu_cd_queued() == PC_SPU_CD_FIFO_FRAMES);
    CHECK(pc_audio_stats(out).cd_dropped == XA_SLOW_FRAMES);

    CHECK(pc_audio_close(out, 0) == 0);
    pc_cd_drive_set_mix(&off);
    pc_spu_reset();
}

static void test_xa(void) {
    PcCdXaSink fn = NULL;
    void *user = NULL;
    u32 i;

    for (i = 0; i < 4u; i++) {
        test_xa_case(&xa_cases[i]);
    }
    pc_audio_install_xa(NULL);    /* no output: nothing installed */
    pc_cd_get_xa_sink(&fn, &user);
    CHECK(fn == NULL);
}

/* D9 S17, the device side's rate control (docs/pc-port/clock-and-pad.md, "Output timing (D9 S17)"), through pc_audio_test_pull: no device, no
 * clock. One timeline in device frames: the game puts a vblank of 735 frames every `period` device frames (735 at full speed,
 * 918.75 when every vblank is 25 % late), the device pulls 1,024 at a time, the puts that are due before each pull first. The
 * game's frames are one constant stereo value, which the resampler gives back exactly at any ratio: every device frame of a
 * played stretch is that value, so a frame that is not is a gap or a fade. */
#define DRC_L 12000
#define DRC_R (-12000)
#define DRC_PULL 1024u

typedef struct DrcRun {
    PcAudioOut *out;
    double t_put;               /* device time of the next put */
    double t_pull;              /* device frames pulled */
    uint64_t other;             /* device frames that were neither the value nor silence */
    uint64_t not_value;         /* device frames that were not the value (silence included) */
    u32 rmin, rmax;             /* pc_audio_stats().ratio_ppm after each pull, over the run */
    double rsum;                /* and its sum, for the mean */
    double qsum;                /* the frames on the ring after each pull, summed, for the mean */
    u32 nr;
} DrcRun;

static s16 drc_vb[2u * VB_FRAMES];
static s16 drc_buf[2u * DRC_PULL];

static void drc_begin(DrcRun *r, PcAudioOut *out) {
    u32 i;

    memset(r, 0, sizeof(*r));
    r->out = out;
    for (i = 0; i < VB_FRAMES; i++) {
        drc_vb[2u * i] = DRC_L;
        drc_vb[2u * i + 1u] = DRC_R;
    }
}

/* `seconds` of device time with a vblank every `period` device frames (period 0: the game puts nothing) */
static void drc_run(DrcRun *r, double period, double seconds) {
    double end = r->t_pull + seconds * 44100.0;
    u32 i, short_pulls = 0;

    r->rmin = 0xFFFFFFFFu;
    r->rmax = 0;
    r->rsum = 0.0;
    r->qsum = 0.0;
    r->nr = 0;
    r->other = r->not_value = 0;
    if (period <= 0.0) {
        r->t_put = end;
    }
    while (r->t_pull < end) {
        PcAudioStats s;

        while (period > 0.0 && r->t_put <= r->t_pull) {
            pc_audio_put(r->out, drc_vb, VB_FRAMES);
            r->t_put += period;
        }
        short_pulls += pc_audio_test_pull(r->out, drc_buf, DRC_PULL) != DRC_PULL;
        for (i = 0; i < DRC_PULL; i++) {
            int value = drc_buf[2u * i] == DRC_L && drc_buf[2u * i + 1u] == DRC_R;
            int silent = drc_buf[2u * i] == 0 && drc_buf[2u * i + 1u] == 0;

            r->not_value += !value;
            r->other += !value && !silent;
        }
        r->t_pull += DRC_PULL;
        s = pc_audio_stats(r->out);
        r->rmin = s.ratio_ppm < r->rmin ? s.ratio_ppm : r->rmin;
        r->rmax = s.ratio_ppm > r->rmax ? s.ratio_ppm : r->rmax;
        r->rsum += s.ratio_ppm;
        r->qsum += s.queued_bytes / 4u;
        r->nr++;
    }
    CHECK(short_pulls == 0u); /* the device always gets what it asks for */
    if (period <= 0.0) {
        r->t_put = r->t_pull; /* the game comes back now */
    }
}

/* the prefill: silence until the ring holds target + 2 vblanks, then a fade in to the exact value; the counters */
static void test_drc_prefill(void) {
    PcAudioOut *out = pc_audio_test_open_drc(0);
    PcAudioStats s;
    u32 i, fade_ok = 1;

    CHECK(out != NULL);
    if (out == NULL) {
        return;
    }
    drc_begin(&(DrcRun){0}, out);
    s = pc_audio_stats(out);
    CHECK(s.target_frames == PC_AUDIO_TARGET_FRAMES && s.target_frames == 2940u);
    CHECK(pc_audio_test_drain(out, drc_buf, 1) == 0u); /* pull is this output's one consumer */
    CHECK(pc_audio_test_pull(out, drc_buf, DRC_PULL) == DRC_PULL);
    for (i = 0; i < 2u * DRC_PULL && drc_buf[i] == 0; i++) {
    }
    CHECK(i == 2u * DRC_PULL);
    for (i = 0; i < 5; i++) {
        pc_audio_put(out, drc_vb, VB_FRAMES); /* 3,675: the target and one vblank, one vblank short of the prefill */
    }
    CHECK(pc_audio_test_pull(out, drc_buf, DRC_PULL) == DRC_PULL);
    for (i = 0; i < 2u * DRC_PULL && drc_buf[i] == 0; i++) {
    }
    CHECK(i == 2u * DRC_PULL);
    s = pc_audio_stats(out);
    CHECK(s.play_frames == 0u && s.silent_frames == 0u && s.stalls == 0u && s.underruns == 0u && s.frames_device == 0u);
    pc_audio_put(out, drc_vb, VB_FRAMES); /* 4,410: the prefill */
    CHECK(pc_audio_test_pull(out, drc_buf, DRC_PULL) == DRC_PULL);
    CHECK(drc_buf[0] == 0 && drc_buf[1] == 0); /* the fade starts at 0 */
    for (i = 1; i < 256u; i++) {
        fade_ok &= drc_buf[2u * i] >= drc_buf[2u * i - 2u] && drc_buf[2u * i] <= DRC_L;
        fade_ok &= drc_buf[2u * i + 1u] <= drc_buf[2u * i - 1u] && drc_buf[2u * i + 1u] >= DRC_R;
    }
    CHECK(fade_ok);
    CHECK(drc_buf[2u * 128u] > DRC_L / 4 && drc_buf[2u * 128u] < DRC_L * 3 / 4); /* a ramp, not a step */
    for (i = 256u; i < DRC_PULL && drc_buf[2u * i] == DRC_L && drc_buf[2u * i + 1u] == DRC_R; i++) {
    }
    CHECK(i == DRC_PULL);
    s = pc_audio_stats(out);
    /* the first block: fill 4,410 = target x 1.5, so r = 1 + 0.05 x 0.5; the later blocks of the pull see the fill fall */
    CHECK(s.play_frames == DRC_PULL && s.ratio_max_ppm == 1025000u && s.ratio_min_ppm >= 1000000u && s.ratio_ppm < 1025000u);
    CHECK(s.frames_device >= 1024u && s.frames_device <= 1050u && s.frames_in == 6u * VB_FRAMES);
    CHECK(s.frames_in == s.frames_device + s.queued_bytes / 4u + s.dropped);
    CHECK(pc_audio_close(out, 0) == 0);
    /* --audio-latency's range: the target is clamped to 882..7,938 frames, the cap is 4 x it */
    out = pc_audio_test_open_drc(100);
    CHECK(out != NULL && pc_audio_stats(out).target_frames == 882u);
    CHECK(pc_audio_close(out, 0) == 0);
    out = pc_audio_test_open_drc(100000);
    CHECK(out != NULL && pc_audio_stats(out).target_frames == 7938u);
    CHECK(pc_audio_close(out, 0) == 0);
}

/* the interpolator is the 4-point cubic (Catmull-Rom): across a step from 4000 to 8000 it rings, under 4000 before the step and
 * over 8000 after it, at a read position between frames (the start's ratio is 1.025); a linear interpolator never leaves 4000..8000 */
static void test_drc_cubic(void) {
    PcAudioOut *out = pc_audio_test_open_drc(0);
    u32 i, k;
    s16 lo = 32767, hi = -32768;
    u32 unequal = 0;

    CHECK(out != NULL);
    if (out == NULL) {
        return;
    }
    for (k = 0; k < 9u; k++) {
        for (i = 0; i < VB_FRAMES; i++) {
            drc_vb[2u * i] = drc_vb[2u * i + 1u] = k < 4u ? 4000 : 8000; /* the step at input frame 2,940 */
        }
        pc_audio_put(out, drc_vb, VB_FRAMES);
    }
    for (k = 0; k < 4u; k++) {
        CHECK(pc_audio_test_pull(out, drc_buf, DRC_PULL) == DRC_PULL);
        for (i = k == 0 ? 256u : 0u; i < DRC_PULL; i++) { /* past the fade in */
            lo = drc_buf[2u * i] < lo ? drc_buf[2u * i] : lo;
            hi = drc_buf[2u * i] > hi ? drc_buf[2u * i] : hi;
            unequal += drc_buf[2u * i] != drc_buf[2u * i + 1u];
        }
    }
    CHECK(unequal == 0u);
    CHECK(lo < 4000 && lo > 3000 && hi > 8000 && hi < 9000);
    CHECK(pc_audio_stats(out).underruns == 0u);
    CHECK(pc_audio_close(out, 0) == 0);
}

/* the step response: full speed, then every vblank 25 % late for 10 s, then full speed again; then faster than the bound */
static void test_drc_step(void) {
    PcAudioOut *out = pc_audio_test_open_drc(0);
    PcAudioStats s;
    DrcRun r;

    CHECK(out != NULL);
    if (out == NULL) {
        return;
    }
    drc_begin(&r, out);
    drc_run(&r, VB_FRAMES, 3.0); /* the start: the prefill and the fade in */
    drc_run(&r, VB_FRAMES, 20.0);
    s = pc_audio_stats(out);
    CHECK(r.not_value == 0u && s.underruns == 0u && s.stalls == 0u && s.dropped == 0u);
    CHECK(r.rmin >= 995000u && r.rmax <= 1005000u); /* full speed: within +-0.5 % */
    CHECK(s.fill_mean_frames >= 2940u && s.fill_mean_frames <= 4410u);
    CHECK(s.steady_min_ppm >= 995000u && s.steady_max_ppm <= 1005000u && s.steady_min_ppm > 0u); /* 10..23 s */
    CHECK(s.ratio_mean_ppm >= 999000u && s.ratio_mean_ppm <= 1001000u);
    drc_run(&r, VB_FRAMES * 1.25, 3.0); /* every vblank 25 % late: the first 3 s */
    s = pc_audio_stats(out);
    CHECK(r.not_value == 0u && s.underruns == 0u && s.stalls == 0u); /* no gap: the audio slows instead */
    CHECK(r.rmin >= 600000u && r.rmax <= 1005000u);
    drc_run(&r, VB_FRAMES * 1.25, 7.0); /* the last 7 s: settled on the game's speed, 1 / 1.25 */
    s = pc_audio_stats(out);
    CHECK(r.not_value == 0u && s.underruns == 0u && s.stalls == 0u);
    CHECK(r.rmin >= 780000u && r.rmax <= 820000u);
    drc_run(&r, VB_FRAMES * 1.25, 2.0);
    CHECK(r.rsum / r.nr >= 795000.0 && r.rsum / r.nr <= 805000.0 && r.rmin >= 790000u && r.rmax <= 810000u);
    CHECK(r.qsum / r.nr >= 2940.0 && r.qsum / r.nr <= 4410.0); /* the integrator brought the trough back to the target */
    drc_run(&r, VB_FRAMES, 10.0); /* full speed again: the refill drains, nothing dropped */
    s = pc_audio_stats(out);
    CHECK(r.not_value == 0u && s.underruns == 0u && s.stalls == 0u && s.dropped == 0u);
    CHECK(r.rmax <= 1050000u && s.fill_max_frames < 4u * 2940u);
    drc_run(&r, VB_FRAMES, 5.0);
    CHECK(r.rmin >= 995000u && r.rmax <= 1005000u);
    drc_run(&r, VB_FRAMES / 1.03, 10.0); /* the game 3 % fast (a slow device clock): the control speeds up */
    drc_run(&r, VB_FRAMES / 1.03, 3.0);
    s = pc_audio_stats(out);
    CHECK(r.not_value == 0u && s.dropped == 0u && r.rmin >= 1020000u && r.rmax <= 1040000u);
    CHECK(r.qsum / r.nr >= 2940.0 && r.qsum / r.nr <= 4410.0);
    drc_run(&r, VB_FRAMES / 1.2, 10.0); /* 20 % fast, past the bound 1.05: the cap drops the newest */
    s = pc_audio_stats(out);
    CHECK(s.dropped > 0u && r.rmax == 1050000u && s.ratio_max_ppm == 1050000u && s.fill_max_frames <= 4u * 2940u);
    CHECK(r.not_value == 0u && s.underruns == 0u && s.stalls == 0u);
    CHECK(s.frames_in == s.frames_device + s.queued_bytes / 4u + s.dropped);
    CHECK(s.ratio_min_ppm >= 600000u && s.offband_frames > 0u && s.offband_frames < s.play_frames);
    CHECK(pc_audio_close(out, 0) == 0);
}

/* The device can drain while the game runs fast. Check the actual sample
 * ramp, including calls split in the middle of the outgoing tail. */
static void test_unpaced_tail(void) {
    PcAudioOut *out = pc_audio_test_open_ring();
    s16 samples[2 * VB_FRAMES], output[2 * VB_FRAMES];
    u32 i;

    CHECK(out != NULL);
    if (!out) return;
    for (i = 0; i < 2 * VB_FRAMES; i++) samples[i] = 2560;
    pc_audio_put(out, samples, VB_FRAMES);
    pc_audio_set_unpaced(out, 1);
    CHECK(pc_audio_test_drain(out, output, VB_FRAMES) == VB_FRAMES);
    pc_audio_put(out, samples, 100);
    pc_audio_set_unpaced(out, 1);
    pc_audio_put(out, samples + 200, VB_FRAMES - 100);
    CHECK(pc_audio_test_drain(out, output, VB_FRAMES) == VB_FRAMES);
    for (i = 0; i < VB_FRAMES; i++) CHECK(output[2 * i] == (i < 256 ? 2560 - 10 * (int)i : 0));
    pc_audio_set_unpaced(out, 0);
    pc_audio_put(out, samples, VB_FRAMES);
    CHECK(pc_audio_test_drain(out, output, VB_FRAMES) == VB_FRAMES);
    for (i = 0; i < VB_FRAMES; i++) CHECK(output[2 * i + 1] == (i < 256 ? 10 * (int)i : 2560));
    pc_audio_close(out, 0);
}

/* Identical device clocks with or without a burst of virtual vblanks. */
static void test_unpaced(u32 burst) {
    PcAudioOut *normal = pc_audio_test_open_drc(0);
    PcAudioOut *fast = pc_audio_test_open_drc(0);
    PcAudioOut *old = pc_audio_test_open_drc(0);
    PcAudioOut *runs[] = {normal, fast, old};
    s16 samples[2 * VB_FRAMES], output[2 * VB_FRAMES];
    u32 i, j;
    int caught = 0;

    CHECK(normal && fast && old);
    if (normal && fast && old) {
        for (i = 0; i < 2 * VB_FRAMES; i++) samples[i] = 8000;
        for (i = 0; i < 600; i++) {
            for (j = 0; j < 3; j++) {
                pc_audio_put(runs[j], samples, VB_FRAMES);
                pc_audio_test_pull(runs[j], output, VB_FRAMES);
            }
        }
        pc_audio_set_unpaced(fast, 1);
        for (i = 0; i < burst; i++) {
            pc_audio_put(fast, samples, VB_FRAMES);
            pc_audio_put(old, samples, VB_FRAMES); /* old producer, no device pulls */
            CHECK(pc_audio_stats(fast).queued_bytes == pc_audio_stats(normal).queued_bytes);
        }
        pc_audio_set_unpaced(fast, 0);
        CHECK(pc_audio_stats(fast).skipped == burst * VB_FRAMES);
        for (i = 0; i < 120; i++) {
            PcAudioStats a, b, c;
            for (j = 0; j < 3; j++) {
                pc_audio_put(runs[j], samples, VB_FRAMES);
                pc_audio_test_pull(runs[j], output, VB_FRAMES);
            }
            a = pc_audio_stats(normal);
            b = pc_audio_stats(fast);
            c = pc_audio_stats(old);
            CHECK(a.queued_bytes == b.queued_bytes && a.ratio_ppm == b.ratio_ppm && a.dropped == b.dropped);
            if (i && c.dropped && c.queued_bytes > a.queued_bytes && c.ratio_ppm > a.ratio_ppm) caught = 1;
        }
        CHECK(caught);
    }
    for (j = 0; j < 3; j++) pc_audio_close(runs[j], 0);
}

/* A skip ends in silence here. No trace of the loud scene may return with the refill. */
static void test_skip_refill(void) {
    u32 wait, i;

    for (wait = 0; wait <= 8; wait += 8) {
        PcAudioOut *out = pc_audio_test_open_drc(0);
        int stale = 0;

        CHECK(out != NULL);
        if (!out) return;
        drc_begin(&(DrcRun){0}, out);
        for (i = 0; i < 6; i++) pc_audio_put(out, drc_vb, VB_FRAMES);
        CHECK(pc_audio_test_pull(out, drc_buf, DRC_PULL) == DRC_PULL);
        CHECK(drc_buf[2 * DRC_PULL - 2] == DRC_L);
        pc_audio_set_muted(out, 1);
        pc_audio_put(out, drc_vb, VB_FRAMES);
        for (i = 0; i < wait; i++) pc_audio_test_pull(out, drc_buf, DRC_PULL);
        pc_audio_set_muted(out, 0);
        memset(drc_vb, 0, sizeof(drc_vb));
        for (i = 0; i < 6; i++) pc_audio_put(out, drc_vb, VB_FRAMES);
        CHECK(pc_audio_test_pull(out, drc_buf, DRC_PULL) == DRC_PULL);
        if (!wait) {
            CHECK(drc_buf[0] == DRC_L && drc_buf[256] == DRC_L / 2);
        }
        for (i = wait ? 0 : 512; i < 2 * DRC_PULL; i++) {
            if (drc_buf[i] != 0) stale = 1;
        }
        CHECK(stale == 0);
        CHECK(pc_audio_stats(out).underruns == 0);
        CHECK(pc_audio_close(out, 0) == 0);
    }
}

/* A long stall, ramped stop and restart, then an underrun without the watermark. */
static void test_drc_stall(void) {
    PcAudioOut *out = pc_audio_test_open_drc(0);
    PcAudioStats s;
    DrcRun r;
    u32 i, k, fade_ok = 1, start;

    CHECK(out != NULL);
    if (out == NULL) {
        return;
    }
    drc_begin(&r, out);
    drc_run(&r, VB_FRAMES, 5.0);
    /* the game stops: pull until the fade out is over */
    for (k = 0, start = 0xFFFFFFFFu; k < 40u && start == 0xFFFFFFFFu; k++) {
        CHECK(pc_audio_test_pull(out, drc_buf, DRC_PULL) == DRC_PULL);
        for (i = 0; i < DRC_PULL; i++) {
            if (drc_buf[2u * i] != DRC_L) {
                start = i;
                break;
            }
        }
    }
    CHECK(start != 0xFFFFFFFFu && start + 256u <= DRC_PULL);
    if (start != 0xFFFFFFFFu && start + 256u <= DRC_PULL) {
        CHECK(drc_buf[2u * start] < DRC_L && drc_buf[2u * start] > DRC_L - DRC_L / 64); /* the first step is 1/256 of the value */
        for (i = start + 1u; i < start + 256u; i++) {
            fade_ok &= drc_buf[2u * i] <= drc_buf[2u * i - 2u] && drc_buf[2u * i] >= 0;
            fade_ok &= drc_buf[2u * i + 1u] >= drc_buf[2u * i - 1u] && drc_buf[2u * i + 1u] <= 0;
        }
        CHECK(fade_ok);
        for (i = start + 256u; i < DRC_PULL && drc_buf[2u * i] == 0 && drc_buf[2u * i + 1u] == 0; i++) {
        }
        CHECK(i == DRC_PULL);
    }
    s = pc_audio_stats(out);
    CHECK(s.stalls == 1u && s.underruns == 0u && s.silent_frames > 0u);
    drc_run(&r, 0.0, 2.0); /* 2 s more of the stall: silence, counted */
    s = pc_audio_stats(out);
    CHECK(r.other == 0u && r.not_value == r.nr * DRC_PULL && s.stalls == 1u && s.silent_frames >= 88200u);
    drc_run(&r, VB_FRAMES, 3.0); /* the game is back: one fade in, then the value */
    s = pc_audio_stats(out);
    CHECK(s.stalls == 1u && s.underruns == 0u && r.other <= 256u && r.not_value < 4800u); /* the prefill's silence and the fade */
    drc_run(&r, VB_FRAMES, 2.0);
    CHECK(r.not_value == 0u);
    drc_run(&r, VB_FRAMES * 2.5, 10.0); /* 40 % speed, under the bound 0.5: slowed audio with ramped silences */
    s = pc_audio_stats(out);
    CHECK(s.stalls > 1u && s.underruns == 0u && s.ratio_min_ppm == 500000u);
    CHECK(pc_audio_close(out, 0) == 0);

    /* the underrun counter: without the watermark the ring runs dry while playing; counted, then faded like a stall */
    out = pc_audio_test_open_drc(0);
    CHECK(out != NULL);
    if (out == NULL) {
        return;
    }
    pc_audio_test_set_watermark(out, 0);
    drc_begin(&r, out);
    drc_run(&r, VB_FRAMES, 2.0);
    drc_run(&r, 0.0, 1.0);
    s = pc_audio_stats(out);
    CHECK(s.underruns == 1u && s.stalls == 1u && s.queued_bytes == 0u);
    CHECK(pc_audio_close(out, 0) == 0);
}

void selftest_audio_sink(SelftestCheckFn check) {
    chk = check;
    test_voice(0);
    test_voice(1);
    test_silence();
    test_cd();
    test_xa();
    test_xa_slow_stream();
    test_seq_tick();
    test_drc_prefill();
    test_drc_cubic();
    test_drc_step();
    test_unpaced_tail();
    test_unpaced(60);
    test_unpaced(135);
    test_unpaced(600);
    test_drc_stall();
    test_skip_refill();
}
