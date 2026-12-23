/* Watching against skipping (tools/pc/skip_compare.py): linked into a private copy of pc_game. SKIP_TRIAL=STAGE:MODE:SKIP:SEEN names the scene;
 * from its first pass on this file holds the pad: a reader that closes each waiting box and takes the first answer of each question, and with
 * SKIP=1 the Start press and the hold of Skip cutscene before that. SEEN=0 clears the scene's seen flag first, SEEN=1 sets it, in both runs;
 * Game_scene_skip_allowed stays as the game has it (1 from New Game on). SKIP=2 holds too short and lets go. It prints one END line: the state
 * when the player walks again, and the music SETTLE passes later; SKIP_PICTURE=FILE keeps the last picture as a PPM.
 * SKIP_TRIAL=idle:off|boot|play instead leaves the route's own pad alone, turns the option on from the start or from the first walk, and prints
 * at the exit how often the prompt came up, which main states and scenes the route saw, and for each scene in which the pad moved the player
 * (pc_skip_player_plays) STAGE/MODE:passes of it@the first of them/the scene's passes. */
#include "clock.h"
#include "common.h"
#include "mojislot.h"
#include "pad.h"
#include "runtime.h"
#include "../../src/pc/features/skip/skip.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct PcVideo PcVideo;
extern u8 D_800C4C48[], Game_work[], Player_work[], Stage_request[], Cd_sector_ring[], Sce_flag[];
extern u8 Sound_sequence_slots[], Sound_player_slots[], Sound_sequence_level[];
extern MojiSlot Moji_work[];
extern s8 Game_scene_skip_allowed;
s32 Sce_flag_test(u32);
void Sce_flag_clear(u32);
void Sce_flag_set(u32);
extern void __real_pc_hook_frame(void);
extern void pc_video_set_unpaced(PcVideo *, int);
extern void __real_pc_skip_start(const PcSkipHost *);
extern int __real_pc_video_present(PcVideo *, const u8 *, u32, u32, char *, size_t);
extern void pc_jev_state_text(char *, size_t);
extern void Save_image_build(void);
void __wrap_pc_hook_frame(void);
int __wrap_pc_input_ok_held(void);
u16 __wrap_pc_input_ok_bits(void);
int __wrap_pc_video_present(PcVideo *, const u8 *, u32, u32, char *, size_t);

enum { SETTLE = 120, LIMIT = 20000 };
static unsigned stage, mode, skip, seen, was_seen, was_allowed, pass, began, began_vblank, skipped, settle, settle_vblank, picture;
static int running, voice, choice, stages, last_stage, pictures, plays, plays_began;
static double t_began, t_skipped, t_settle;
static u16 held;
static char state[40000];

static double now(void) {
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

static unsigned hash(const u8 *p, size_t n) {
    unsigned h = 2166136261u;

    while (n--) h = (h ^ *p++) * 16777619u;
    return h;
}

/* 0: no window waits; 1: a box; 2: a question */
static int waiting(void) {
    int i, k, r = 0;

    for (i = 0; i < 5; i++) {
        if (Moji_work[i].flags >> 31) {
            u8 op = MOJI_SCRIPT_CMD(&Moji_work[i])->op;

            if ((Moji_work[i].flags & 0x800) != 0) return 2;
            for (k = 0; k < pc_skip_wait_count; k++) {
                if (pc_skip_waits[k].op != op) continue;
                if (pc_skip_waits[k].press) return 2;
                r = 1;
            }
        }
    }
    return r;
}

/* Skip cutscene is on from the tested scene only: the route's own Start presses before it must do what they did when it was recorded. */
static PcSkipHost host;
static int idle, prompts, first_prompt;         /* idle: 1 on from the start, 2 from the first walk */
static u8 saw_state[16], saw_scene[256];
static struct { unsigned stage, mode, passes, plays, first; } round_of;  /* the scene that runs in a whole route */
static char rounds[4000];

static void count_prompt(int up) {
    if (up && prompts++ == 0) first_prompt = (int)pass;
    host.prompt(up);
}

static void turn_on(void) {
    PcSkipHost counted = host;

    counted.prompt = count_prompt;
    __real_pc_skip_start(&counted);
}

static void count_round(int scene) {
    size_t n = strlen(rounds);

    if (round_of.passes != 0 && (scene < 0 || (unsigned)scene != round_of.mode)) {
        if (round_of.plays != 0) {
            snprintf(rounds + n, sizeof(rounds) - n, "%02x/%02x:%u@%u/%u,", round_of.stage, round_of.mode, round_of.plays, round_of.first, round_of.passes);
        }
        memset(&round_of, 0, sizeof(round_of));
    }
    if (scene < 0) return;
    if (round_of.passes++ == 0) {
        round_of.stage = Game_work[0x50];
        round_of.mode = (unsigned)scene;
    }
    if (pc_skip_player_plays() && round_of.plays++ == 0) round_of.first = round_of.passes;
}

static void idle_end(void) {
    int i;

    count_round(-1);

    printf("\nIDLE prompts=%d first=%d states=", prompts, first_prompt);
    for (i = 0; i < 16; i++) if (saw_state[i]) printf("%d,", i);
    printf(" scenes=");
    for (i = 0; i < 256; i++) if (saw_scene[i]) printf("%02x,", i);
    printf(" plays=%s\n", rounds);
    fflush(stdout);
}

void __wrap_pc_skip_start(const PcSkipHost *h) {
    const char *trial = getenv("SKIP_TRIAL");

    host = *h;
    if (trial != NULL && strcmp(trial, "idle:boot") == 0) turn_on();
}

/* Questions are answered in turn with the first, second and third choice, in both runs: a menu that asks again until one of them ends it. */
static u16 source(void) {
    static unsigned wait, question, asking;
    unsigned t = pc_clock_vblanks() - began_vblank;

    if (skip == 2 && t < 180 && waiting() != 2) return held = t >= 30 && t < 34 ? PC_PAD_START : t >= 60 ? PC_PAD_CROSS : 0;
    if (skip == 1 && !skipped && waiting() != 2) {
        t %= 400;
        return held = t >= 30 && t < 34 ? PC_PAD_START : t >= 60 && t < 300 ? PC_PAD_CROSS : 0;
    }
    if (waiting() == 0) {
        wait = 0;
        asking = 0;
        return held = 0;
    }
    if (waiting() == 2) {
        if (!asking) {
            asking = 1;
            wait = 0;
            question++;
        }
        if (++wait <= (question - 1) % 3 * 12) return held = wait % 12 >= 6 && wait % 12 < 10 ? PC_PAD_DOWN : 0;
        return held = wait % 40 >= 36 ? PC_PAD_CROSS : 0;
    }
    return held = ++wait % 40 >= 36 ? PC_PAD_CROSS : 0;
}

int __wrap_pc_input_ok_held(void) {
    return (held & PC_PAD_CROSS) != 0; /* the dummy window has no focus */
}

u16 __wrap_pc_input_ok_bits(void) {
    return held & PC_PAD_CROSS;
}

static u8 last_rgb[640 * 480 * 3];
static u32 last_w, last_h;

int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t size) {
    if (pc_skip_state().show == PC_SKIP_SKIPPING) {
        size_t i, n = (size_t)w * h * 3;

        for (i = 0; i < n && rgb[i] == 0; i++) {}
        pictures += i < n;
    }
    if (!skip) pc_video_set_unpaced(v, 1); /* watching for real would take as long as the scene */
    picture = hash(rgb, (size_t)w * h * 3);
    if ((size_t)w * h * 3 <= sizeof(last_rgb)) {
        memcpy(last_rgb, rgb, (size_t)w * h * 3);
        last_w = w;
        last_h = h;
    }
    return __real_pc_video_present(v, rgb, w, h, err, size);
}

/* The state in one line, with the save the game would write now: building it uses the sector ring, so the RAM is put back afterwards. */
static void take_state(void) {
    static u8 ram[PS1_RAM_SIZE];
    char text[32768];
    int i, n;

    pc_jev_state_text(text, sizeof(text));
    n = snprintf(state, sizeof(state), "pass=%u %s playtime=%u zenny=%u request=%u flagbits=", pass, text, hash(Game_work + 12, 4),
                 hash(Game_work + 28, 4), hash(Stage_request, 0x1A));
    for (i = 0; i < 256; i++) n += snprintf(state + n, sizeof(state) - n, "%02x", Sce_flag[i]);
    memcpy(ram, ps1ram, sizeof(ram));
    memset(Cd_sector_ring, 0, 0x1E00);
    Save_image_build();
    memset(Cd_sector_ring + 0x180, 0, 4);           /* the play time */
    snprintf(state + n, sizeof(state) - n, " save=%u items=%u", hash(Cd_sector_ring + 0x128, 0x1E00 - 0x128),
             hash(Cd_sector_ring + 0x200, 0x180));
    memcpy(ps1ram, ram, sizeof(ram));
}

static void end(void) {
    const char *path = getenv("SKIP_PICTURE");
    FILE *f = path != NULL && last_w != 0 ? fopen(path, "wb") : NULL;
    int i;

    if (f != NULL) {
        fprintf(f, "P6\n%u %u\n255\n", last_w, last_h);
        fwrite(last_rgb, 3, (size_t)last_w * last_h, f);
        fclose(f);
    }

    printf("\nEND %s music=", state);
    for (i = 0; i < 5; i++) printf("%02x,", Sound_sequence_slots[i * 8]);
    for (i = 0; i < 4; i++) printf("%02x/%02x/%02x%02x,", Sound_player_slots[i * 8 + 2], Sound_player_slots[i * 8 + 4], Sound_player_slots[i * 8 + 7],
                                   Sound_player_slots[i * 8 + 6]);
    printf("%02x%02x\n", Sound_sequence_level[1], Sound_sequence_level[0]);
    printf("INFO began=%u wasseen=%u allowed=%u passes=%u wall=%.2f skipped=%u skipwall=%.2f settle=%.2f settlevblanks=%u voice=%d choice=%d stages=%d pictures=%d picture=%u plays=%d playsbegan=%d\n",
           began, was_seen, was_allowed, settle - began, t_settle - t_began, skipped, skipped ? t_settle - t_skipped : 0.0, now() - t_settle,
           pc_clock_vblanks() - settle_vblank, voice, choice, stages, pictures, picture, plays, plays_began);
    fflush(stdout);
    exit(0);
}

void __wrap_pc_hook_frame(void) {
    int scene = D_800C4C48[0] ? D_800C4C48[1] : -1, i;

    pass++;
    if (pass == 1 && strncmp(getenv("SKIP_TRIAL"), "idle:", 5) == 0) {
        idle = strcmp(getenv("SKIP_TRIAL"), "idle:off") == 0 ? 3 : strcmp(getenv("SKIP_TRIAL"), "idle:boot") == 0 ? 1 : 2;
        atexit(idle_end);
    }
    if (idle != 0) {
        saw_state[Game_work[0] & 15] = 1;
        if (scene >= 0) saw_scene[scene] = 1;
        count_round(scene);
        if (idle == 2 && scene < 0 && Game_work[0] == 3 && (Player_work[0] & Player_work[6] & 1)) {
            idle = 1;
            turn_on();
        }
        __real_pc_hook_frame();
        return;
    }
    if (pass == 1 && sscanf(getenv("SKIP_TRIAL"), "%x:%x:%u:%u", &stage, &mode, &skip, &seen) != 4) _Exit(2);
    if (!running && scene == (int)mode && Game_work[0x50] == stage && Game_work[0] == 3) {
        running = 1;
        began = pass;
        began_vblank = pc_clock_vblanks();
        last_stage = Game_work[0x50];
        t_began = now();
        was_seen = Sce_flag_test(0x380 + mode) != 0;
        was_allowed = (unsigned)Game_scene_skip_allowed;
        (seen ? Sce_flag_set : Sce_flag_clear)(0x380 + mode);
        (void)pc_pad_set_source(source);
        if (skip) __real_pc_skip_start(&host);
    }
    if (running) {
        static unsigned last = ~0u;
        int play = pc_skip_player_plays();
        unsigned at = (unsigned)play << 31 | (unsigned)(scene & 0x7FFF) << 16 | (unsigned)waiting() << 12 | (unsigned)(Game_work[0] & 15) << 8 |
                      (unsigned)(Game_work[1] & 15) << 4 | (Player_work[0] & Player_work[6] & 1);

        if (at != last) {
            last = at;
            printf("AT pass=%u stage=%02x scene=%d wait=%d state=%d,%d free=%d plays=%d skip=%d\n", pass, Game_work[0x50], scene, waiting(), Game_work[0],
                   Game_work[1], Player_work[0] & Player_work[6] & 1, play, (int)pc_skip_state().show);
        }
        if (play && plays++ == 0) plays_began = (int)(pass - began);
        for (i = 0; i < 5; i++) voice |= Moji_work[i].flags >> 31 && (Moji_work[i].flags & 0x40000);
        choice |= waiting() == 2;
        if (Game_work[0x50] != last_stage) {
            last_stage = Game_work[0x50];
            stages++;
        }
        if (!skipped && pc_skip_state().show == PC_SKIP_SKIPPING) {
            skipped = pass;
            t_skipped = now();
        }
        if (scene >= 0) {
            settle = 0;
        } else if (settle != 0) {
            if (pass - settle >= SETTLE) end();
        } else if (Game_work[0] == 3 && Game_work[1] == 2 && (Player_work[0] & Player_work[6] & 1)) {
            settle = pass;
            settle_vblank = pc_clock_vblanks();
            t_settle = now();
            take_state();
        }
        if (pass - began > LIMIT) {
            printf("\nTIMEOUT stage=%02x scene=%d state=%d,%d waiting=%d\n", Game_work[0x50], scene, Game_work[0], Game_work[1], waiting());
            fflush(stdout);
            _Exit(5);
        }
    }
    __real_pc_hook_frame();
}
