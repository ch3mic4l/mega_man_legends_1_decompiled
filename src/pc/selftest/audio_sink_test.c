/* The sound output's sink (src/pc/sdl/audio.c, pc_audio_install; docs/pc-port.md, "Sound output (D9 S7)", the S5 adapter): the
 * frames the S6 clock asks for are mixed by the software SPU, CD input reaches the SPU's CD FIFO at the sink's CD volume, and the
 * sequencer ticks once per vblank after the render of that vblank's interval. Synthetic: one hand-made ADPCM block, constant CD
 * frames and a public-format SEQ of volume controls; no device (the test ring, drained by the test). */
#include "selftest_cases.h"

#include "psyq/libsnd.h"
#include "../psyq/libsnd_seq.h"
#include "audio.h"
#include "cd_drive.h"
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
static void test_voice(void) {
    static s16 got[VOICE_VBLANKS * VB_FRAMES * 2u], want[VOICE_VBLANKS * VB_FRAMES * 2u];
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
 * it to (7FFFh, 4080h) (x * 7FFFh / 7Fh: 64 * 32767 / 127 = 16512), so CD (1000, -1000) plays as (999, -504) before the main
 * volume 3FFFh (level 7FFEh) and (998, -504) after it, worked out by hand from psx-spx's ">> 15" products (an arithmetic shift:
 * -16512000 >> 15 = -504, -504 * 32766 >> 15 = -504). Then the FIFO's 4096 frames: the refused frames are counted in cd_dropped. */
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
        CHECK(vol[0] == 0x7FFF && vol[1] == 16512);
    }
    pc_sound_cd_input(cd, VB_FRAMES);
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
    CHECK(pc_audio_test_drain(out, lr, VB_FRAMES) == VB_FRAMES);
    CHECK(count_not(lr, VB_FRAMES, 998, -504) == 0u);
    CHECK(pc_audio_stats(out).cd_dropped == 0u);

    /* a full FIFO: 4196 offered, 4096 taken; then 50 more, all refused; one vblank plays 735 of them */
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
 * drive gives it (pc_cd_get_xa_sink), reaches cd_input. The sector: file 1, channel 1, submode audio + real-time + form 2, coding
 * 01h (stereo, 37,800 Hz, 4-bit); every sound group's unit headers 0 (range 0, filter 0) and every data byte 11h, so every decoded
 * sample is 1 x 4096 (psx-spx: "t SHL 12", no filter term), 2016 frames. CdMix 80h,0,80h,0 passes it unchanged; the resampler
 * makes floor(2016 x 7 / 6) = 2352 frames, the first between the start's 0 and 4096 (f = 6/7: 3511), the rest 4096. At the CD
 * volume of SsSetSerialVol(0, 7Fh, 7Fh) (7FFFh) and the main volume 3FFFh (level 7FFEh), worked by hand from psx-spx's ">> 15"
 * products: 4096 plays as 4094 (4096 x 32767 >> 15 = 4095, x 32766 >> 15 = 4094) and 3511 as 3509. */
#define XA_RAW_BYTES 2352u
#define XA_SECTOR_FRAMES 2016u
#define XA_OUT_FRAMES 2352u

static void test_xa(void) {
    static u8 raw[XA_RAW_BYTES];
    static s16 lr[3u * VB_FRAMES * 2u];
    static const CdlATV unity = {0x80, 0, 0x80, 0};
    static const CdlATV off = {0, 0, 0, 0};
    PcAudioOut *out = pc_audio_test_open_ring();
    PcCdXaSink fn = NULL;
    void *user = NULL;
    PcCdXaSector sector;
    PcAudioStats st;
    u32 g;

    CHECK(out != NULL);
    if (out == NULL) {
        return;
    }
    memset(raw, 0, sizeof(raw));
    raw[16] = raw[20] = 1;       /* file */
    raw[17] = raw[21] = 1;       /* channel */
    raw[18] = raw[22] = 0x64;    /* submode: real-time 40h, form 2 20h, audio 04h */
    raw[19] = raw[23] = 0x01;    /* coding: stereo, 37,800 Hz, 4-bit */
    for (g = 0; g < PC_XA_GROUPS; g++) {
        memset(raw + 24u + g * PC_XA_GROUP_BYTES + 16u, 0x11, PC_XA_GROUP_BYTES - 16u);
    }
    sector.lba = 100;
    sector.file = 1;
    sector.channel = 1;
    sector.submode = 0x64;
    sector.coding = 0x01;
    sector.raw = raw;

    pc_snd_reset();
    pc_spu_reset();
    pc_spu_main_volume(0x3FFF, 0x3FFF);
    SsSetSerialVol(0, 0x7F, 0x7F);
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
    CHECK(st.xa_sectors == 1u && st.xa_reserved == 0u && st.xa_frames == XA_SECTOR_FRAMES);
    CHECK(st.cd_in == XA_OUT_FRAMES && st.cd_dropped == 0u);
    CHECK(pc_spu_cd_queued() == XA_OUT_FRAMES);

    /* three vblanks play 2205 of them: the first frame 3509, the rest 4094, both sides */
    pc_clock_advance(3u * PC_CLOCK_VBLANK_TICKS);
    CHECK(pc_audio_test_drain(out, lr, 3u * VB_FRAMES) == 3u * VB_FRAMES);
    CHECK(lr[0] == 3509 && lr[1] == 3509);
    CHECK(count_not(lr + 2, 3u * VB_FRAMES - 1u, 4094, 4094) == 0u);
    CHECK(pc_spu_cd_queued() == XA_OUT_FRAMES - 3u * VB_FRAMES);

    /* the close puts the drive's default sink back */
    CHECK(pc_audio_close(out, 0) == 0);
    pc_cd_get_xa_sink(&fn, &user);
    CHECK(fn == NULL && user == NULL);
    pc_audio_install_xa(NULL);    /* no output: nothing installed */
    pc_cd_get_xa_sink(&fn, &user);
    CHECK(fn == NULL);
    pc_cd_drive_set_mix(&off);
    pc_spu_reset();
}

void selftest_audio_sink(SelftestCheckFn check) {
    chk = check;
    test_voice();
    test_silence();
    test_cd();
    test_xa();
    test_seq_tick();
}
