/* The XA player (docs/pc-port/cd-layer.md, "CD layer", "XA"): one stream of an XA file played through the CD layer, the decoder, the CdMix
 * volumes and an SDL3 audio stream. The listen of M6 exit test 4.
 *
 *     pc_xaplay (--listen | --dummy) --cue FILE --lba N --count N --file F --channel C [--volume 0..255] [--expect-bytes N]
 *
 * --listen opens the default audio device (the speakers); --dummy uses SDL's dummy audio driver (no sound; what `make pc-test` runs on the
 * synthetic image). One of the two is required, so no run plays by accident. The drive reads `count` sectors from `lba` (Setmode 0xC8,
 * Setfilter, Setloc, ReadS, as the game does); the decoder's output, after CdMix(volume, 0, volume, 0), goes to an
 * SDL_AudioStream (S16, 2 channels, the stream's source rate: SDL converts to the device's), and the model is moved one sector at a time
 * while the stream holds less than about a quarter of a second of audio, so the stream plays at its own speed. --expect-bytes: the
 * number of bytes put into the SDL stream must equal N (exit 1 otherwise). A watchdog (src/pc/cd/xa_pace.c) fails the run when nothing
 * advances for 10 s (no sector delivered, no audio taken by the device); a stream may be as long as it likes. The final drain of the
 * queue has its own 10 s stall limit, and a drain that stalls or a failed queue query is a FAIL (exit 1). Prints a summary line `pc-xaplay: PASS (...)` / `FAIL (...)`;
 * exit 0 / 1 / 2 (usage, the image or the audio device cannot be opened). */
#include "psyq/libcd.h"

#include "cd_drive.h"
#include "cd_image.h"
#include "runtime.h"
#include "xa.h"
#include "xa_pace.h"

#include <SDL3/SDL.h>

#include <stdint.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    SDL_AudioStream *stream;
    u32 rate;
    uint64_t bytes_put;
    int failed;
} Player;

#define STALL_MS 10000u

static uint64_t pace_now(void *user) {
    (void)user;
    return SDL_GetTicks();
}

static void pace_delay(void *user, u32 ms) {
    (void)user;
    SDL_Delay(ms);
}

static int pace_queued(void *user) {
    return SDL_GetAudioStreamQueued(((Player *)user)->stream);    /* -1 on an error */
}

static u32 pace_sectors(void *user) {
    PcCdStats st;

    (void)user;
    pc_cd_get_stats(&st);
    return st.sectors_read;
}

static void pace_advance(void *user, u32 ticks) {
    (void)user;
    pc_cd_advance(ticks);
}

static int pace_failed(void *user) {
    return ((Player *)user)->failed;
}

static void on_fatal(const char *message) {
    fprintf(stderr, "ps1: %s\n", message);
    printf("pc-xaplay: FAIL (fatal: %s)\n", message);
    exit(1);
}

static int usage(const char *why) {
    fprintf(stderr, "pc-xaplay: %s\n", why);
    fprintf(stderr, "usage: pc_xaplay (--listen | --dummy) --cue FILE --lba N --count N --file F --channel C [--volume 0..255] "
                    "[--expect-bytes N]\n");
    printf("pc-xaplay: FAIL (usage: %s)\n", why);
    return 2;
}

/* the decoder's output after the volume matrix: stereo frames at the stream's rate. A change of rate (another stream's coding) moves the
 * SDL stream's source format; SDL converts it to the device's rate (the hardware's own 37800/18900 -> 44100 Hz resampler is a later item). */
static void on_out(const s16 *stereo, u32 frames, u32 rate, void *user) {
    Player *p = (Player *)user;

    if (rate != p->rate) {
        SDL_AudioSpec src;

        SDL_zero(src);
        src.format = SDL_AUDIO_S16;
        src.channels = 2;
        src.freq = (int)rate;
        if (!SDL_SetAudioStreamFormat(p->stream, &src, NULL)) {
            fprintf(stderr, "pc-xaplay: SDL_SetAudioStreamFormat: %s\n", SDL_GetError());
            p->failed = 1;
        }
        p->rate = rate;
    }
    if (!SDL_PutAudioStreamData(p->stream, stereo, (int)(frames * 4u))) {
        fprintf(stderr, "pc-xaplay: SDL_PutAudioStreamData: %s\n", SDL_GetError());
        p->failed = 1;
    }
    p->bytes_put += (uint64_t)frames * 4u;
}

int main(int argc, char **argv) {
    const char *cue = NULL;
    int listen = 0, dummy = 0, volume = 0x80, have_expect = 0;
    long lba = -1, count = -1, file = -1, channel = -1;
    unsigned long long expect = 0;
    static PcXaSink sink;
    Player player;
    CdlATV vol;
    SDL_AudioSpec spec;
    u8 res[8], pos[4], fc[2], mode = 0xC8;
    PcCdStats st;
    u32 before;
    char err[PC_CD_ERR_SIZE];
    int i;
    PcXaPaceOps ops;
    PcXaPaceResult pace;
    const char *phase;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--listen") == 0) {
            listen = 1;
        } else if (strcmp(argv[i], "--dummy") == 0) {
            dummy = 1;
        } else if (strcmp(argv[i], "--cue") == 0 && i + 1 < argc) {
            cue = argv[++i];
        } else if (strcmp(argv[i], "--lba") == 0 && i + 1 < argc) {
            lba = strtol(argv[++i], NULL, 0);
        } else if (strcmp(argv[i], "--count") == 0 && i + 1 < argc) {
            count = strtol(argv[++i], NULL, 0);
        } else if (strcmp(argv[i], "--file") == 0 && i + 1 < argc) {
            file = strtol(argv[++i], NULL, 0);
        } else if (strcmp(argv[i], "--channel") == 0 && i + 1 < argc) {
            channel = strtol(argv[++i], NULL, 0);
        } else if (strcmp(argv[i], "--volume") == 0 && i + 1 < argc) {
            volume = (int)strtol(argv[++i], NULL, 0);
        } else if (strcmp(argv[i], "--expect-bytes") == 0 && i + 1 < argc) {
            expect = strtoull(argv[++i], NULL, 0);
            have_expect = 1;
        } else {
            return usage("unknown or incomplete argument");
        }
    }
    if (listen == dummy) {
        return usage("exactly one of --listen and --dummy is required");
    }
    if (cue == NULL || lba < 0 || count <= 0 || file < 0 || file > 255 || channel < 0 || channel > 255 || volume < 0 || volume > 255) {
        return usage("--cue, --lba, --count, --file and --channel are required (volume 0..255)");
    }
    ps1_set_fatal_hook(on_fatal);
    if (dummy && !SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy")) {
        printf("pc-xaplay: FAIL (cannot select the dummy audio driver: %s)\n", SDL_GetError());
        return 2;
    }
    if (!SDL_Init(SDL_INIT_AUDIO)) {
        printf("pc-xaplay: FAIL (SDL_Init: %s)\n", SDL_GetError());
        return 2;
    }
    if (pc_cd_open_image(cue, err, sizeof(err)) != 0) {
        printf("pc-xaplay: FAIL (cannot open the image: %s)\n", err);
        return 2;
    }
    SDL_zero(spec);
    spec.format = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq = 37800;
    memset(&player, 0, sizeof(player));
    player.rate = 37800;
    player.stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (player.stream == NULL) {
        printf("pc-xaplay: FAIL (cannot open the audio device: %s)\n", SDL_GetError());
        return 2;
    }
    if (!SDL_ResumeAudioStreamDevice(player.stream)) {
        printf("pc-xaplay: FAIL (cannot start the audio device: %s)\n", SDL_GetError());
        return 2;
    }

    /* the game's own order: init, the volumes (its stereo setting: val0 = val2 = volume, val1 = val3 = 0), the XA mode and filter, the seek, the read */
    if (CdInit() != 1) {
        printf("pc-xaplay: FAIL (CdInit)\n");
        return 1;
    }
    vol.val0 = vol.val2 = (u8)volume;
    vol.val1 = vol.val3 = 0;
    CdMix(&vol);
    pc_xa_sink_init(&sink, NULL, on_out, &player);
    pc_xa_sink_install(&sink);
    fc[0] = (u8)file;
    fc[1] = (u8)channel;
    CdIntToPos((s32)lba, pos);
    if (CdControlB(PC_CD_CMD_SETMODE, &mode, res) != 1 || CdControlB(PC_CD_CMD_SETFILTER, fc, res) != 1 ||
        CdControlB(PC_CD_CMD_SETLOC, pos, res) != 1) {
        printf("pc-xaplay: FAIL (a setup command was refused)\n");
        return 1;
    }
    pc_cd_get_stats(&st);
    before = st.sectors_read;
    if (CdControlB(PC_CD_CMD_READS, NULL, res) != 1) {
        printf("pc-xaplay: FAIL (ReadS was refused)\n");
        return 1;
    }

    /* pace by the queue: while less than ~0.25 s of the stream's audio is waiting, let the drive deliver one more sector (60 ticks at double
     * speed); otherwise wait for the device to take some. A progress watchdog, not a total time limit. */
    ops.now_ms = pace_now;
    ops.delay_ms = pace_delay;
    ops.queued = pace_queued;
    ops.sectors_read = pace_sectors;
    ops.advance = pace_advance;
    ops.failed = pace_failed;
    ops.user = &player;
    phase = "reading";
    pace = pc_xa_pace_read(&ops, before + (u32)count, (int)(player.rate / 4u * 4u), STALL_MS);
    if (pace == PC_XA_PACE_FAILED && !player.failed) {
        fprintf(stderr, "pc-xaplay: SDL_GetAudioStreamQueued: %s\n", SDL_GetError());
    }
    if (pace == PC_XA_PACE_DONE) {
        while (CdSync(1, res) == 0) {
        }
        while (CdControl(PC_CD_CMD_PAUSE, NULL, res) == 0) {
        }
        (void)CdSync(0, res);
        if (!SDL_FlushAudioStream(player.stream)) {
            fprintf(stderr, "pc-xaplay: SDL_FlushAudioStream: %s\n", SDL_GetError());
            player.failed = 1;
        }
        /* let the device play what is left, with a bounded wait of its own */
        phase = "draining";
        pace = pc_xa_pace_drain(&ops, STALL_MS);
        if (pace == PC_XA_PACE_FAILED) {
            fprintf(stderr, "pc-xaplay: SDL_GetAudioStreamQueued: %s\n", SDL_GetError());
        }
    }
    SDL_DestroyAudioStream(player.stream);
    SDL_Quit();

    if (pace == PC_XA_PACE_STALLED) {
        printf("pc-xaplay: FAIL (stalled while %s: no progress for %u s)\n", phase, STALL_MS / 1000u);
        return 1;
    }
    if (pace == PC_XA_PACE_FAILED && !player.failed) {
        printf("pc-xaplay: FAIL (the audio queue query failed while %s)\n", phase);
        return 1;
    }
    if (player.failed) {
        printf("pc-xaplay: FAIL (SDL reported an error)\n");
        return 1;
    }
    if (have_expect && player.bytes_put != expect) {
        printf("pc-xaplay: FAIL (%llu bytes queued, expected %llu)\n", (unsigned long long)player.bytes_put, expect);
        return 1;
    }
    printf("pc-xaplay: PASS (%u sectors decoded, %llu frames, %llu bytes queued as S16 stereo at %u Hz, driver %s)\n",
           (unsigned)sink.sectors, (unsigned long long)sink.frames, (unsigned long long)player.bytes_put, (unsigned)player.rate,
           dummy ? "dummy" : "default");
    return 0;
}
