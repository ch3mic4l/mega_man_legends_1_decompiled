/* Skip cutscene: the hold, the two ways to skip and what the game sees of the pad meanwhile (skip.h). Everything happens once a pass, at the
 * start of Pads_update: the game's records are as the last pass left them and the pad has not been read yet. */
#include "skip.h"

#include "clock.h"
#include "hooks.h"
#include "mojislot.h"
#include "pad.h"
#include "padstate.h"
#include "plwork.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

extern u8 D_800C4C48[];             /* Scene_work: +0 a scene runs, +1 its mode, +4..+7 its steps */
extern u8 Game_work[];              /* +0 the main state: 3 = play */
extern s8 Game_stage;
extern s8 Game_scene_skip_allowed;
extern MojiSlot Moji_work[];
extern u8 Pad_state_port1[];        /* a PadState */
s32 Sce_flag_test(u32 flag);

#define WINDOWS 5
#define WINDOW_SHOWN (1u << 31)
enum { NO_MODE = 0xFF, TITLE_MODE = 0x47, DEMO_MODE = 0x0A };   /* the title screen and its demo: Start belongs to the title there */
enum { MASH = PC_PAD_CROSS | PC_PAD_TRIANGLE }; /* closes text boxes; cuts voiced lines */

typedef enum {
    IDLE,
    PROMPT,
    OWN,        /* the scene's own skip: asked for, then left to finish */
    FAST,
    ANSWER      /* a skip stands still while the player answers a question */
} Phase;

static struct {
    PcSkipHost host;
    PcHookFn next;              /* the handler that had the hook before */
    int on;
    Phase phase, resume;
    u16 raw;                    /* the buttons the host held in the last pass */
    u16 hidden;                 /* buttons kept from the game until they are let go */
    u16 hidden_ok;              /* the same for what the inputs bound to OK press; another input's press of such a button is the game's */
    u16 ok_bits;                /* what the inputs bound to OK pressed in the last pass */
    u16 gave;                   /* buttons put into the game's buffer in the last pass */
    /* the hold */
    int ok_free;                /* OK has been up since the prompt came: an older press does not count */
    int holding;
    u32 since;                  /* the vblank the hold began */
    u32 idle;                   /* the vblank the wait without a hold began; taps of OK do not restart it */
    float progress;
    /* the skip */
    u8 stage, mode;
    u32 began, moved;           /* vblanks: this phase began; something last moved on */
    u32 mark;                   /* what "something" was then */
    int question;               /* it stands still at a question, not for a round the player plays */
    int asked, taken;           /* own skip: Start was given in the last pass; the scene took it */
    int allowed_set;            /* Game_scene_skip_allowed is ours until the next pass */
    u32 passes, vblanks;        /* for the log */
    double seconds, clock_from;
} s;

static double now_seconds(void) {
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

int pc_skip_asks(void) {
    int i, k;

    for (i = 0; i < WINDOWS; i++) {
        if (!(Moji_work[i].flags & WINDOW_SHOWN)) continue;
        for (k = 0; k < pc_skip_wait_count; k++) {
            if (pc_skip_waits[k].press && pc_skip_waits[k].op == MOJI_SCRIPT_CMD(&Moji_work[i])->op) return 1;
        }
    }
    return 0;
}

static int text_shown(void) {
    int i;

    for (i = 0; i < WINDOWS; i++) {
        if (Moji_work[i].flags & WINDOW_SHOWN) return 1;
    }
    return 0;
}

/* the player's record is active and takes requests: they walk again */
static int player_free(void) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;

    return ((const u8 *)pl)[0] & ((const u8 *)pl)[6] & 1; /* PS1-layout */
}

int pc_skip_player_plays(void) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;

    /* Player_step_input gives the pad to the record unless 0x40 or 0x20 is set; with 0x80 (Actor_action_step) and in a scripted pose (kind 3)
     * nothing acts on it */
    return D_800C4C48[0] != 0 && player_free() && pl->kind == 1 && !(pl->fBD & (0x80 | 0x40 | 0x20));
}

static u32 scene_steps(void) {
    u32 steps;

    memcpy(&steps, D_800C4C48 + 4, sizeof(steps));
    return steps;
}

/* Changes whenever the scene, its script or a text window moves on. The script's frame counters are left out: they run in a hang too. */
static u32 progress_mark(void) {
    u32 mark = scene_steps() * 31u + D_800C4C48[8] * 257u + D_800C4C48[9];
    int i;

    for (i = 0; i < WINDOWS; i++) mark = mark * 31u + (Moji_work[i].flags & WINDOW_SHOWN ? (u32)Moji_work[i].w6C : 0u);
    return mark;
}

/* A seen flag only selects the tested viewing. It says nothing about the safety of a handler's Start path. */
static int own_skip(void) {
    int i;

    for (i = 0; i < pc_skip_own_scene_count; i++) {
        const PcSkipScene *scene = &pc_skip_own_scenes[i];

        if (scene->stage == s.stage && scene->mode == s.mode) return !scene->seen_only || Sce_flag_test(0x380 + s.mode) != 0;
    }
    return 0;
}

/* A shop runs as a scene, but there is nothing to skip: Start and OK stay the game's. */
static int in_shop(void) {
    int i;

    for (i = 0; i < pc_skip_shop_count; i++) {
        if (pc_skip_shops[i].stage == (u8)Game_stage && pc_skip_shops[i].mode == D_800C4C48[1]) return 1;
    }
    return 0;
}

static void enter(Phase phase) {
    int was_fast = s.phase == FAST;

    if (s.phase == PROMPT) s.host.prompt(0);
    if (s.phase == OWN || s.phase == FAST) s.seconds += now_seconds() - s.clock_from;
    s.phase = phase;
    s.began = s.moved = pc_clock_vblanks();
    s.mark = progress_mark();
    s.asked = s.taken = 0;
    s.clock_from = now_seconds();
    if (phase == PROMPT) s.host.prompt(1);
    if (was_fast != (phase == FAST)) s.host.unseen(phase == FAST);
}

static void finish(const char *how) {
    enter(IDLE);
    fprintf(stderr, "pc_game: skip: stage %02X scene %02X %s: %u passes, %.1f s of the game in %.2f s\n", s.stage, s.mode, how, s.passes,
            (double)s.vblanks / 60.0, s.seconds);
}

/* A new press of Start shows the prompt; OK held long enough begins the skip. */
static void watch_prompt(u16 raw, u16 pressed, int scene, int asking, int ok, u16 ok_bits) {
    u32 now = pc_clock_vblanks();

    if (s.phase == IDLE) {
        if (!scene || asking || !(pressed & PC_PAD_START)) return;
        enter(PROMPT);
        s.hidden |= PC_PAD_START;
        s.hidden_ok |= ok_bits;
        s.idle = now;
        s.holding = 0;
        s.ok_free = !ok;
        s.progress = 0.0f;
        return;
    }
    if (!scene || asking) {
        enter(IDLE);
        return;
    }
    s.hidden_ok |= ok_bits;
    s.hidden |= raw & PC_PAD_START;
    if (pressed & PC_PAD_START) s.idle = now;
    if (!ok) {
        if (s.holding && now - s.since >= PC_SKIP_TAP) s.idle = now;
        s.ok_free = 1;
        s.holding = 0;
        s.progress = 0.0f;
        if (now - s.idle >= PC_SKIP_IDLE) enter(IDLE);
        return;
    }
    if (!s.ok_free) {
        s.idle = now;
        return;
    }
    if (!s.holding) {
        s.holding = 1;
        s.since = now;
    }
    s.progress = (float)(now - s.since) / PC_SKIP_HOLD;
    if (now - s.since < PC_SKIP_HOLD) return;
    s.progress = 1.0f;
    s.stage = (u8)Game_stage;
    s.mode = D_800C4C48[1];
    s.passes = s.vblanks = 0;
    s.seconds = 0.0;
    enter(own_skip() ? OWN : FAST);
}

/* One pass of the scene's own skip: a Start press every other pass until the scene moves to another step. Returns the buttons to give. */
static u16 step_own(u32 now) {
    if (s.asked && scene_steps() != s.mark) s.taken = 1;
    if (now - s.began >= (s.taken ? PC_SKIP_OWN_END : PC_SKIP_OWN_WAIT)) {
        enter(FAST);
        return 0;
    }
    if (s.taken) return 0;
    s.asked = !s.asked;
    if (!s.asked) return 0;
    s.mark = scene_steps();
    if (Game_scene_skip_allowed == 0 && Sce_flag_test(0x380 + s.mode) == 0) {   /* the game takes Start by either */
        Game_scene_skip_allowed = 1;
        s.allowed_set = 1;
    }
    return PC_PAD_START;
}

static u16 step_fast(u32 now, int *stop) {
    PadState *pad = (PadState *)Pad_state_port1;
    u32 mark = progress_mark();

    if (mark != s.mark) {
        s.mark = mark;
        s.moved = now;
    }
    if (now - s.moved >= PC_SKIP_STALL || now - s.began >= PC_SKIP_LIMIT) {
        *stop = 1;
        return 0;
    }
    /* In the raid, cutting the dialogue short can end the scene before slot 3 sets flag 61E.
     * Keep the script's timing here. The clock still runs unpaced. */
    if (s.stage == 0x05 && s.mode == 0x0C) return 0;
    /* held, but never newly pressed: the game's own record says they were down before, so they can confirm nothing */
    pad->now |= MASH;
    return MASH;
}

static u16 step_skip(int asking, u32 passed) {
    const char *how = (s.phase == ANSWER ? s.resume : s.phase) == OWN ? "skipped by its own skip" : "run fast";
    u32 now = pc_clock_vblanks();
    int running = D_800C4C48[0] != 0 && D_800C4C48[1] == s.mode;
    int stop = 0;
    u16 give;

    if (s.phase == ANSWER) {
        if (!running) finish(s.question ? "ended at a question" : how);
        else if (Game_work[0] >= 4) finish("stopped at a menu");
        else if (!asking && ((const PL_WORK *)Player_work)->kind != 2) enter(s.resume);     /* 2: they died in the round, game over comes */
        return 0;
    }
    s.passes++;
    s.vblanks += passed;
    if (asking) {
        s.question = pc_skip_asks();
        s.resume = s.phase;
        enter(ANSWER);
        return 0;
    }
    /* the last text of a scene may outlive it by a few passes; once the player can walk it is theirs */
    if (!running && (s.phase == OWN || Game_work[0] != 3 || D_800C4C48[0] != 0 || !text_shown() || player_free())) {
        finish(how);
        return 0;
    }
    if (Game_work[0] >= 4) {    /* START, support, save, map and game over screens belong to the player */
        finish("stopped at a menu");
        return 0;
    }
    give = s.phase == OWN ? step_own(now) : step_fast(now, &stop);
    if (stop) finish("GAVE UP, the scene waits for something");
    return give;
}

static void on_pads_update(void) {
    static u32 last;
    PadState *pad = (PadState *)Pad_state_port1;
    u32 now = pc_clock_vblanks(), passed = now - last;
    u16 raw, pressed, buffer, still, ok_bits, give = 0;
    int asking, scene, ok;

    if (s.next != NULL) s.next();   /* the Options pages are in there: pc_skip_set may be called */
    last = now;
    if (s.allowed_set) {
        s.allowed_set = 0;
        Game_scene_skip_allowed = 0;
    }
    if (!s.on && (s.hidden | s.hidden_ok | s.gave) == 0) return;
    raw = pc_pad_mask();        /* the game's buffer follows it at the next vblank; until then it holds what we wrote */
    buffer = (u16)~pad->raw;
    if (passed == 0) buffer &= ~s.gave;
    pressed = raw & ~s.raw;
    still = buffer | (raw & s.raw);
    s.raw = raw;
    ok_bits = s.host.ok_bits();
    ok_bits |= s.ok_bits & buffer & ~raw;       /* let go, but the game has not read that yet */
    s.ok_bits = ok_bits;
    s.hidden &= still;
    s.hidden_ok &= still & ok_bits;
    ok = s.host.ok_held();      /* every pass, so that no old press waits for the next prompt */
    asking = pc_skip_asks() || pc_skip_player_plays();
    /* St00_step_scene_01 owns Start, including the fade out. Leave the original pad edge intact. */
    scene = D_800C4C48[0] != 0 && D_800C4C48[1] != NO_MODE && D_800C4C48[1] != TITLE_MODE && D_800C4C48[1] != DEMO_MODE &&
            Game_work[0] == 3 && !in_shop() && !(Game_stage == 0 && D_800C4C48[1] == 1);
    if (s.on && (s.phase == IDLE || s.phase == PROMPT)) watch_prompt(raw, pressed, scene, asking, ok, ok_bits);
    if (s.phase != IDLE && s.phase != PROMPT) {
        s.hidden |= s.phase == ANSWER ? raw & PC_PAD_START : raw;   /* Start would set off the scene's own skip at once */
        give = step_skip(asking, passed);
    }
    if (pad->id != PC_PAD_STATUS_NONE && (s.hidden | s.hidden_ok | give | s.gave) != 0) {
        pad->raw = (u16)~((buffer & ~(s.hidden | s.hidden_ok)) | give);
    }
    s.gave = give;
}

void pc_skip_set(int on) {
    if (on && !s.on) s.raw = pc_pad_mask();     /* a button already down is no new press */
    s.on = on;
    if (!on && s.phase != IDLE) enter(IDLE);
}

void pc_skip_start(const PcSkipHost *host) {
    memset(&s, 0, sizeof(s));
    s.host = *host;
    pc_skip_set(1);
    s.next = pc_hooks_set_pads_update(on_pads_update);
}

PcSkipState pc_skip_state(void) {
    PcSkipState state = {PC_SKIP_HIDDEN, 0.0f, 0};

    if (s.phase == PROMPT) {
        state.show = PC_SKIP_SHOWN;
        state.progress = s.progress;
    } else if (s.phase == OWN || s.phase == FAST) {
        state.show = PC_SKIP_SKIPPING;
        state.progress = 1.0f;
        state.unseen = s.phase == FAST;
    }
    return state;
}
