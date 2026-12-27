/* Watching against skipping (tools/pc/skip_compare.py): linked into a private copy of pc_game. SKIP_TRIAL=STAGE:MODE:SKIP:SEEN names the scene;
 * from its first pass on this file holds the pad: a reader that closes each waiting box and takes the first answer of each question, and with
 * SKIP=1 the Start press and the hold of Skip cutscene before that. SEEN=0 clears the scene's seen flag first, SEEN=1 sets it, in both runs;
 * Game_scene_skip_allowed stays as the game has it (1 from New Game on). SKIP=2 holds too short and lets go. It prints one END line: the state
 * when the player walks again, and the music SETTLE passes later; SKIP_PICTURE=FILE keeps the last picture as a PPM.
 * SKIP_TRIAL=idle:off|boot|play instead leaves the route's own pad alone, turns the option on from the start or from the first walk, and prints
 * at the exit how often the prompt came up, which main states and scenes the route saw, and for each scene in which the pad moved the player
 * (pc_skip_player_plays) STAGE/MODE:passes of it@the first of them/the scene's passes.
 *
 * What the drawing nobody sees may change (skip_compare.py --unseen):
 * SKIP_DRAW=1 keeps every drawing command drawn during a skip: the run the others are compared with.
 * SKIP_TRACE=FILE writes a line per pass from the scene's first on: `pass scene state show flag ram vram shown black pictures`, the hashes of the
 * game's memory, of the VRAM right of the frame buffers and of all pictures given to the window since the line before (0: none), 1 if they were
 * black, and those pictures one by one: `-` a black one, else its hash (`none`; `many` past PICTURES_KEPT).
 * SKIP_PLAY=N plays N passes more after the settle time, with buttons from a fixed seed. The counters that run on with the passes and move the
 * picture (free_counters) start the settle time from 0: a scene watched has more passes than the same scene skipped, which it may (SKIP-Q1b).
 * SKIP_ENDING=over|support|menu|reset|off|fail|quit makes the skip end that way 60 passes after its start, then lets the game run 600 passes
 * (fail: the Vulkan device is lost and the skip goes on, so the run ends as any other).
 * SKIP_ENDING_AT=N: N passes after its start instead of 60.
 * SKIP_LENS=1 draws the effect that samples the picture (Effect_draw_radial_mesh, a lens over it) in every pass from the scene's first on: in the
 * game it is in the last stage's fight only, never in a scene.
 * SKIP_WAIT=N answers the first waiting box N vblanks later: a scene watched that ends in the other display buffer (INFO lower=1: the game drew into
 * the lower one when the settle time began). A polygon close to the camera is torn in the lower one alone (docs/design-2.0/flicker.md, `wrap`).
 * SKIP_LATE=N watches the first N vblanks of the scene, then asks for the skip: one that begins in its middle.
 * INFO then also has: flag= the unseen flag at the end, flags= how often it was set, lithidden= pictures given out while it was set that
 * were not black, blacks= pictures given out black, blackreads= those of them
 * for which the renderer's VRAM was asked for, direct= pictures the window was told to take from the graphics device instead of the pixels it is
 * given (the Vulkan renderer's), blackdirect= those of them that are black or given out while the flag was on: it would show the VRAM, and for the time the flag was on: hidden= seconds, reads= and read= the Vulkan readbacks and their
 * seconds, uploads= and fills= the game's own (uploads: every transfer), gp0= seconds in the Vulkan GPU's commands, drawn=, submits= and syncs= its counters. lens= passes with the effect that samples the picture. */
#include "clock.h"
#include "common.h"
#include "mojislot.h"
#include "pad.h"
#include "padstate.h"
#include "display.h"
#include "gpu_select.h"
#include "gpu_soft.h"
#include "gpu_vk.h"
#include "hooks.h"
#include "runtime.h"
#include "vk_backend.h"
#include "../../src/pc/features/skip/skip.h"
#include "../../src/pc/sdl/video.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef unsigned long long u64;
extern u8 D_800C4C48[], Game_work[], Player_work[], Stage_request[], Cd_sector_ring[], Sce_flag[];
extern u8 Sound_sequence_slots[], Sound_player_slots[], Sound_sequence_level[];
extern MojiSlot Moji_work[];
extern s8 Game_scene_skip_allowed;
s32 Sce_flag_test(u32);
void Sce_flag_clear(u32);
void Sce_flag_set(u32);
extern void __real_pc_hook_frame(void);
extern void __real_pc_skip_start(const PcSkipHost *);
extern void __real_pc_video_set_area(PcVideo *, const PcVideoArea *);
void __wrap_pc_video_set_area(PcVideo *, const PcVideoArea *);
extern int __real_pc_video_present(PcVideo *, const u8 *, u32, u32, char *, size_t);
extern void pc_jev_state_text(char *, size_t);
extern void Save_image_build(void);
extern u8 Pool_class60_records[];
extern u16 Game_soft_reset_hold_frames;
extern u8 Pad_state_port1[];
extern void __real_gpu_select_set_unseen(int);
extern const u16 *__real_gpu_select_vram(void);
extern size_t __real_pc_display_rgb(const u16 *, const PcDisplayArea *, u8 *, size_t);
extern int __real_vkback_read(u32, u32, u32, u32, u16 *);
extern u32 __real_vkback_gp0(const u32 *, u32);
void __wrap_gpu_select_set_unseen(int);
const u16 *__wrap_gpu_select_vram(void);
size_t __wrap_pc_display_rgb(const u16 *, const PcDisplayArea *, u8 *, size_t);
int __wrap_vkback_read(u32, u32, u32, u32, u16 *);
u32 __wrap_vkback_gp0(const u32 *, u32);
void __wrap_pc_hook_frame(void);
extern void __real_Scene_draw_step(void);
void __wrap_Scene_draw_step(void);
extern void Effect_draw_radial_mesh(s32 x, s32 y, s32 w, s32 h);
extern s32 Frame_skip_scene_draw[];
extern s32 Moji_frame_counter, Backdrop_frame_count[], Backdrop_parallax_drift[];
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

/* ---- the drawing nobody sees: counters, the trace, forced endings ---- */
enum { PICTURES_KEPT = 8, PLAY_SEED = 20261223, ENDING_RUN = 600, FRAME_BUFFERS = 320, VRAM_W = 1024, VRAM_H = 512 };
static struct {
    int on, times, in_black;
    unsigned lit_hidden, blacks, black_reads, direct, black_direct, reads, drawn, submits, syncs, lens, uploads, fills;
    double since, hidden, read, gp0;
    u64 shown, each[PICTURES_KEPT];     /* each: 0 a black one */
    unsigned pictures;
    int lit;
} un;
static FILE *trace;
static unsigned play_passes, ended_at, late, ending_at = 60, lower, first_wait;
static const char *ending;

static void soft_counts(int sign) {        /* the software GPU reads every command, whoever draws */
    GpuSoftStats st;

    gpu_soft_stats(&st);
    un.uploads += (unsigned)sign * st.transfers;
    un.fills += (unsigned)sign * st.fills;
}

static void vk_counts(int sign) {
#ifdef MML_VK
    GpuVkStats st;

    if (gpu_select_mode() == GPU_SELECT_SOFT) return;
    gpu_vk_stats(&st);
    un.drawn += (unsigned)sign * st.drawn;
    un.submits += (unsigned)sign * st.submits;
    un.syncs += (unsigned)sign * st.tex_syncs;
#else
    (void)sign;
#endif
}

/* SKIP_DRAW: neither the switch nor a renderer hears of the skip, so no fault of theirs is in both runs; the window is black as long as in the other. */
void __wrap_gpu_select_set_unseen(int on) {
    static int was;

    if (getenv("SKIP_DRAW") == NULL) {
        __real_gpu_select_set_unseen(on);
    } else if (was && !on) {
        gpu_soft_frames_old();
    }
    was = on;
}

/* the skip's own word for it, whatever the renderer makes of it (shadow mode draws on) */
static void (*host_unseen)(int);

static void count_unseen(int on) {
    if (on && !un.on) {
        un.times++;
        un.since = now();
        soft_counts(-1);
        vk_counts(-1);
    } else if (!on && un.on) {
        un.hidden += now() - un.since;
        soft_counts(1);
        vk_counts(1);
    }
    un.on = on;
    host_unseen(on);
}

const u16 *__wrap_gpu_select_vram(void) {
    un.black_reads += un.in_black == 1;     /* the overlay of a black picture */
    un.in_black += un.in_black == 1;
    return __real_gpu_select_vram();
}

size_t __wrap_pc_display_rgb(const u16 *vram, const PcDisplayArea *a, u8 *rgb, size_t size) {
    if (a->blank) {
        un.blacks++;
        un.black_reads += vram != NULL;
        un.in_black = vram != NULL ? 2 : 1; /* 2: counted */
    }
    return __real_pc_display_rgb(vram, a, rgb, size);
}

void __wrap_pc_video_set_area(PcVideo *v, const PcVideoArea *a) {
    un.direct += a != NULL;
    un.black_direct += a != NULL && (un.on || un.in_black != 0);
    __real_pc_video_set_area(v, a);
}

int __wrap_vkback_read(u32 x, u32 y, u32 w, u32 h, u16 *out) {
    double t = now();
    int r = __real_vkback_read(x, y, w, h, out);

    if (un.on) {
        un.reads++;
        un.read += now() - t;
    }
    return r;
}

u32 __wrap_vkback_gp0(const u32 *words, u32 count) {
    double t = now();
    u32 r = __real_vkback_gp0(words, count);

    if (un.on) un.gp0 += now() - t;
    return r;
}

static u64 mix(u64 h, u64 v) {
    h = (h ^ v) * 0x9E3779B97F4A7C15ull;
    return h ^ h >> 29;
}

static u64 hash64(const void *p, size_t n) {
    const u8 *b = p;
    u64 h = n, v;

    for (; n >= 8; n -= 8, b += 8) {
        memcpy(&v, b, 8);
        h = mix(h, v);
    }
    return h;
}

/* the effect that samples the frame buffer it draws into is alive: Scene_draw_step's own test */
static int lens(void) {
    int i;

    for (i = 0; i < 0x20; i++) {
        const u8 *r = Pool_class60_records + i * 0x10C; /* PS1-layout */

        if (r[2] == 0x33 && (r[0] & 1) != 0 && r[3] == 0xFE) return 1;
    }
    return 0;
}

void __wrap_Scene_draw_step(void) {
    __real_Scene_draw_step();
    if (running && Frame_skip_scene_draw[0] == 0 && getenv("SKIP_LENS") != NULL) {
        Effect_draw_radial_mesh(160, 120, 0xA0, 0xA0);
        un.lens++;
    }
}

static void trace_pass(int scene) {
    u64 right = 1;
    const u16 *vram;
    int y;

    if (trace == NULL) return;
    vram = __real_gpu_select_vram();
    for (y = 0; y < VRAM_H; y++) right = mix(right, hash64(vram + y * VRAM_W + FRAME_BUFFERS, (VRAM_W - FRAME_BUFFERS) * 2));
    fprintf(trace, "%u %d %d,%d %d %d %016llx %016llx %016llx %d ", pass, scene, Game_work[0], Game_work[1], (int)pc_skip_state().show, un.on,
            hash64(ps1ram, PS1_RAM_SIZE), right, un.shown, un.shown != 0 && !un.lit);
    if (un.pictures == 0 || un.pictures > PICTURES_KEPT) {
        fprintf(trace, "%s\n", un.pictures == 0 ? "none" : "many");
    } else {
        unsigned i;

        for (i = 0; i < un.pictures; i++) {
            if (un.each[i] == 0) fprintf(trace, "-");
            else fprintf(trace, "%016llx", un.each[i]);
            fprintf(trace, i + 1 < un.pictures ? "," : "\n");
        }
    }
    un.pictures = 0;
    un.shown = 0;
    un.lit = 0;
}

static unsigned lower_buffer(void) {
    GpuSoftEnv env;

    gpu_soft_env(&env);
    return (env.e[4] >> 11 & 0x7FF) >= 256;         /* the drawing offset's y */
}

/* Counted in every pass and read for the picture alone: the blinking of the text layer, and the way of the clouds behind the city. */
static void free_counters(void) {
    if (play_passes != 0) Moji_frame_counter = Backdrop_frame_count[0] = Backdrop_parallax_drift[0] = 0;
}

/* The buttons of the time after: from the seed and the vblank alone, held 12 vblanks; no Start and no Select, which open screens. */
static u16 play_buttons(unsigned vblank) {
    static const u16 way[] = {0, PC_PAD_UP, PC_PAD_UP, PC_PAD_DOWN, PC_PAD_LEFT, PC_PAD_RIGHT, PC_PAD_UP | PC_PAD_LEFT, PC_PAD_UP | PC_PAD_RIGHT};
    static const u16 act[] = {0, 0, 0, PC_PAD_SQUARE, PC_PAD_SQUARE, PC_PAD_CROSS, PC_PAD_L1, PC_PAD_R1, PC_PAD_CIRCLE, PC_PAD_TRIANGLE};
    u64 r = mix(mix(PLAY_SEED, vblank / 12u), 1);

    return way[(r >> 32) % 8] | act[(r >> 40) % 10];
}

static PcHookFn skip_hook;

/* Start and Select as the game reads them, with the time they must be held nearly over: its own soft reset. The skip's hook has run. */
static void reset_buttons(void) {
    skip_hook();
    if (ended_at != 0 && pass - ended_at < 8) {
        PadState *pad = (PadState *)Pad_state_port1;

        pad->raw &= (u16)~(PC_PAD_START | PC_PAD_SELECT);
        Game_soft_reset_hold_frames = 0x3D;
    }
}

static void force_ending(void) {
    ended_at = pass;
    printf("ENDING %s forced at pass %u, flag %d\n", ending, pass, un.on);
    if (strcmp(ending, "quit") == 0) exit(0);
    if (strcmp(ending, "off") == 0) pc_skip_set(0);
    else if (strcmp(ending, "fail") == 0) vkback_inject_failure("the device was lost (test)");
    else if (strcmp(ending, "reset") != 0) {
        Game_work[0] = strcmp(ending, "over") == 0 ? 9 : strcmp(ending, "support") == 0 ? 5 : 4;
        Game_work[1] = 0;
    }
}

static void quit_line(void) {
    if (ended_at != 0 && strcmp(ending, "quit") == 0) printf("\nQUIT flag=%d\n", un.on);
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
/* Opening trials 3 (off) and 4 (on) give exactly the same single Start press. */
static unsigned start_pass, fade_pass, installed;
static int idle, prompts, first_prompt;         /* idle: 1 on from the start, 2 from the first walk */
static u8 saw_state[16], saw_scene[256];
static unsigned lens_in[257];                  /* passes with the lens effect, by scene (256: outside one) */
static struct { unsigned stage, mode, passes, plays, first; } round_of;  /* the scene that runs in a whole route */
static char rounds[4000];

static void count_prompt(int up) {
    if (up && prompts++ == 0) first_prompt = (int)pass;
    host.prompt(up);
}

static void start_skip(void) {
    PcSkipHost counted = host;

    host_unseen = host.unseen;
    counted.unseen = count_unseen;
    __real_pc_skip_start(&counted);
    if (ending != NULL && strcmp(ending, "reset") == 0) skip_hook = pc_hooks_set_pads_update(reset_buttons);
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
    printf(" plays=%s lens=", rounds);
    for (i = 0; i <= 256; i++) if (lens_in[i]) printf("%03x:%u,", i, lens_in[i]);
    printf("\n");
    fflush(stdout);
}

void __wrap_pc_skip_start(const PcSkipHost *h) {
    const char *trial = getenv("SKIP_TRIAL");

    host = *h;
    if (trial != NULL && strncmp(trial, "00:01:4:", 8) == 0) {
        installed++;
        turn_on();
    }
    if (trial != NULL && strcmp(trial, "idle:boot") == 0) turn_on();
}

/* Questions are answered in turn with the first, second and third choice, in both runs: a menu that asks again until one of them ends it. */
static u16 source(void) {
    static unsigned wait, question, asking;
    unsigned t = pc_clock_vblanks() - began_vblank;

    if (skip == 3 || skip == 4) {
        if (t >= 300 && !start_pass) start_pass = pass;
        return held = start_pass && pass < start_pass + 2 ? PC_PAD_START : 0;
    }
    if (play_passes != 0 && settle != 0 && pass - settle >= SETTLE) return held = play_buttons(pc_clock_vblanks() - settle_vblank);
    if (skip == 2 && t < 180 && waiting() != 2) return held = t >= 30 && t < 34 ? PC_PAD_START : t >= 60 ? PC_PAD_CROSS : 0;
    if (skip == 1 && !skipped && t >= late && waiting() != 2) {
        t = (t - late) % 400;
        return held = t >= 30 && t < 34 ? PC_PAD_START : t >= 60 && t < 300 ? PC_PAD_CROSS : 0;
    }
    if (waiting() == 0) {
        wait = 0;
        asking = 0;
        return held = 0;
    }
    if (first_wait != 0) {
        static unsigned since;

        if (since == 0) since = pc_clock_vblanks();
        if (pc_clock_vblanks() - since < first_wait) return held = 0;
        first_wait = 0;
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
    un.in_black = 0;
    if (trace != NULL || un.on) {
        size_t i, n = (size_t)w * h * 3;

        for (i = 0; i < n && rgb[i] == 0; i++) {}
        un.lit |= i < n;
        un.lit_hidden += un.on && i < n;
        un.shown = mix(un.shown + 1, hash64(rgb, n));
        if (un.pictures < PICTURES_KEPT) un.each[un.pictures] = i < n ? hash64(rgb, n) | 1 : 0;
        un.pictures++;
    }
    if (pc_skip_state().show == PC_SKIP_SKIPPING) {
        size_t i, n = (size_t)w * h * 3;

        for (i = 0; i < n && rgb[i] == 0; i++) {}
        pictures += i < n;
    }
    /* The startup picture precedes the first frame hook, which reads SKIP_TRIAL. */
    if (pass != 0 && !skip) pc_video_set_unpaced(v, 1); /* watching for real would take as long as the scene */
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
    printf("INFO start=%u fade=%u prompts=%d installed=%u ", start_pass, fade_pass, prompts, installed);
    printf("began=%u wasseen=%u allowed=%u passes=%u wall=%.2f skipped=%u skipwall=%.2f settle=%.2f settlevblanks=%u voice=%d choice=%d stages=%d pictures=%d picture=%u plays=%d playsbegan=%d"
           " flag=%d flags=%d lithidden=%u blacks=%u blackreads=%u direct=%u blackdirect=%u hidden=%.2f reads=%u read=%.2f gp0=%.2f drawn=%u submits=%u syncs=%u lens=%u uploads=%u fills=%u lower=%u mode=%d\n",
           began, was_seen, was_allowed, settle - began, t_settle - t_began, skipped, skipped ? t_settle - t_skipped : 0.0, now() - t_settle,
           pc_clock_vblanks() - settle_vblank, voice, choice, stages, pictures, picture, plays, plays_began,
           un.on, un.times, un.lit_hidden, un.blacks, un.black_reads, un.direct, un.black_direct, un.hidden, un.reads, un.read, un.gp0, un.drawn, un.submits, un.syncs, un.lens, un.uploads, un.fills, lower,
           (int)gpu_select_mode());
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
        lens_in[scene >= 0 ? scene & 0xFF : 256] += (unsigned)lens();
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
        ending = getenv("SKIP_ENDING");
        if (getenv("SKIP_ENDING_AT") != NULL) ending_at = (unsigned)strtoul(getenv("SKIP_ENDING_AT"), NULL, 10);
        late = getenv("SKIP_LATE") != NULL ? (unsigned)strtoul(getenv("SKIP_LATE"), NULL, 10) : 0;
        first_wait = getenv("SKIP_WAIT") != NULL ? (unsigned)strtoul(getenv("SKIP_WAIT"), NULL, 10) : 0;
        play_passes = getenv("SKIP_PLAY") != NULL ? (unsigned)strtoul(getenv("SKIP_PLAY"), NULL, 10) : 0;
        if (getenv("SKIP_TRACE") != NULL && (trace = fopen(getenv("SKIP_TRACE"), "w")) == NULL) _Exit(2);
        atexit(quit_line);
        if (skip == 1 || skip == 2) start_skip();
    }
    if (running) {
        static unsigned last = ~0u;
        int play = pc_skip_player_plays();
        if (!fade_pass && scene == 1 && D_800C4C48[4] == 7) fade_pass = pass;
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
        un.lens += (unsigned)lens();
        trace_pass(scene);
        if (ending != NULL && ended_at == 0 && un.on && pass - skipped >= ending_at) force_ending();
        if (ended_at != 0 && strcmp(ending, "fail") != 0) {
            if (settle == 0) {
                settle = pass;
                settle_vblank = pc_clock_vblanks();
                t_settle = now();
                take_state();
            }
            if (pass - ended_at >= ENDING_RUN) end();
        } else if (settle != 0 && pass - settle >= SETTLE) {    /* playing: a scene that begins now is part of it */
            if (pass - settle >= SETTLE + play_passes) end();
        } else if (scene >= 0) {
            settle = 0;
        } else if (settle == 0 && Game_work[0] == 3 && Game_work[1] == 2 && (Player_work[0] & Player_work[6] & 1)) {
            settle = pass;
            settle_vblank = pc_clock_vblanks();
            t_settle = now();
            take_state();
            lower = lower_buffer();
            free_counters();
        }
        if (pass - began > LIMIT) {
            printf("\nTIMEOUT stage=%02x scene=%d state=%d,%d waiting=%d\n", Game_work[0x50], scene, Game_work[0], Game_work[1], waiting());
            fflush(stdout);
            _Exit(5);
        }
    }
    __real_pc_hook_frame();
}
