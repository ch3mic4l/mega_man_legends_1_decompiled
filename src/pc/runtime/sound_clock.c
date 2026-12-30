/* The sound side of the virtual clock (docs/pc-port/clock-and-pad.md, "Sound clock (D9 S6)"; the contract is in sound_clock.h). */
#include "sound_clock.h"

#include "cd_drive.h"
#include "cd_model.h"

#include <stdint.h>
#include <string.h>

_Static_assert(PC_CD_TICKS_PER_SECOND * PC_SOUND_FRAMES_NUM == PC_SOUND_RATE * PC_SOUND_FRAMES_DEN,
               "49/10 frames per tick is 44,100 / 9,000");
_Static_assert(150u * PC_SOUND_FRAMES_NUM == PC_SOUND_VBLANK_FRAMES * PC_SOUND_FRAMES_DEN, "a vblank is 735 frames");

typedef struct {
    PcSoundSink sink;
    int have_sink;
    uint64_t tick;      /* the tick rendered up to */
    u32 rem;            /* tenths of a frame carried past it, 0..9 */
    uint64_t frames;    /* frames rendered since pc_sound_reset */
    uint64_t seen;      /* enabled vblanks seen */
    uint64_t covered;   /* of those, covered by a game callback run that has started */
    uint64_t ticked;    /* of those, given their seq_tick */
    /* PC_SOUND_SEQ_LATCH. Latches (suppressed vblanks) and covers are numbered from one sequence, so "this latch came before
     * that cover" is a comparison of two numbers at any nesting depth. */
    uint64_t gen;        /* the last number given to a latch or a cover */
    uint64_t cover_gen;  /* the number of the last cover (the run now going on, or the last one) */
    uint64_t held;       /* the number of the oldest latch not yet delivered, 0 = none */
    uint64_t last_latch; /* the number of the newest latch (meaningful while held != 0) */
    PcSoundSeqSuppressed mode;
    uint64_t seq_ticks; /* seq_tick calls since pc_sound_reset */
} SoundState;
NATIVE_ONLY(SoundState);

static SoundState s = {.mode = PC_SOUND_SEQ_SUPPRESSED_DEFAULT};

static void render(uint64_t n) {
    s.frames += n;
    if (n == 0 || !s.have_sink || s.sink.render == NULL) {
        return;
    }
    while (n > 0) {
        u32 part = n > 0xFFFFFFFFu ? 0xFFFFFFFFu : (u32)n;

        s.sink.render(s.sink.ctx, part);
        n -= part;
    }
}

void pc_sound_sync(void) {
    uint64_t now = pc_cd_now();
    uint64_t acc;

    if (now <= s.tick) {
        s.tick = now; /* the CD model's time never runs back; re-anchor if it ever does */
        return;
    }
    acc = (now - s.tick) * PC_SOUND_FRAMES_NUM + s.rem;
    s.tick = now;
    s.rem = (u32)(acc % PC_SOUND_FRAMES_DEN);
    render(acc / PC_SOUND_FRAMES_DEN);
}

void pc_sound_set_sink(const PcSoundSink *sink) {
    pc_sound_sync();
    if (sink != NULL) {
        s.sink = *sink;
        s.have_sink = 1;
    } else {
        s.have_sink = 0;
    }
}

void pc_sound_reset(void) {
    PcSoundSink sink = s.sink;
    int have_sink = s.have_sink;

    memset(&s, 0, sizeof(s));
    s.sink = sink;
    s.have_sink = have_sink;
    s.tick = pc_cd_now();
    s.mode = PC_SOUND_SEQ_SUPPRESSED_DEFAULT;
}

void pc_sound_cd_input(const s16 *lr, u32 nframes) {
    pc_sound_sync();
    if (s.have_sink && s.sink.cd_input != NULL && nframes > 0) {
        s.sink.cd_input(s.sink.ctx, lr, nframes);
    }
}

void pc_sound_vblank(int enabled) {
    if (enabled) {
        s.seen++;
    } else if (s.mode == PC_SOUND_SEQ_LATCH) {
        s.last_latch = ++s.gen;
        if (s.held == 0) {
            s.held = s.last_latch;
        }
    }
}

void pc_sound_vblank_cover(void) {
    s.covered = s.seen;
    s.cover_gen = ++s.gen;
}

static void (*tick_observer)(void);

void pc_sound_set_tick_observer(void (*observer)(void)) {
    tick_observer = observer;
}

static void seq_tick(void) {
    s.seq_ticks++;
    if (s.have_sink && s.sink.seq_tick != NULL) {
        if (tick_observer != NULL) {
            tick_observer();
        }
        s.sink.seq_tick(s.sink.ctx);
    }
}

/* The latch rule: a latched tick is delivered only by the post-hook of a run whose cover came after the latch was set
 * (held < cover_gen). A latch set during the run being completed (a suppressed vblank nested in its callback, after its
 * cover) stays pending for the next run's post-hook. Covers never nest (a vblank inside a callback gets none), so the latches
 * still pending at a post-hook are those before its cover, given one tick now (any more are lost), and those after it, kept
 * as one (the newest stands for them). */
void pc_sound_vblank_seq(void) {
    if (s.held != 0 && s.held < s.cover_gen) {
        s.held = s.last_latch > s.cover_gen ? s.last_latch : 0;
        seq_tick();
    }
    while (s.ticked < s.covered) {
        s.ticked++;
        seq_tick();
    }
}

void pc_sound_clock_reset(void) {
    s.seen = s.covered = s.ticked;
    s.held = s.last_latch = 0;
}

void pc_sound_set_seq_suppressed(PcSoundSeqSuppressed mode) {
    if (mode != s.mode) {
        s.held = s.last_latch = 0; /* a change drops every pending latch; LATCH set again keeps them */
    }
    s.mode = mode;
}

PcSoundSeqSuppressed pc_sound_seq_suppressed(void) {
    return s.mode;
}

uint64_t pc_sound_frames(void) {
    return s.frames;
}

uint64_t pc_sound_seq_ticks(void) {
    return s.seq_ticks;
}
