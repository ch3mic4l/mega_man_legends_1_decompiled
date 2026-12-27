/* The window and the frame dumps of pc_game (frontend.h). */
#include "frontend.h"
/* The menu feature owns the title and play state checks. */
#include "../features/start_menu_save.h"
#include "../features/input/bind.h"
#include "padstate.h"

#include "../features/aim/aim.h"
#include "../features/aim/crosshair.h"
#include "../features/skip/skip.h"
#include "../features/input/input.h"
#include "../features/fast_loading.h"
#include "../features/timer_display.h"
#include "../features/render_scale.h"   /* on this line: the lines below are named in docs/design-2.0/renderer-plan.md */
#include "cd_drive.h"
#include "clock.h"
#include "display.h"
#include "framedump.h"
#include "gpucap.h"
#include "gpu_select.h"
#include "gpu_soft.h"
#include "vk/vk_clock.h"
#include "hooks.h"
#include "../features/options/option_table.h"
#include "../features/interp/frame_rate.h"
#include "../features/options/options_screen.h"
#include "loading.h"
#include "pad.h"
#include "plwork.h"
#include "runtime.h"
#include "video.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include <time.h>

struct PcFrontend {
    PcFrontendOptions o;
    PcFrameTarget target[PC_FRONTEND_MAX_DUMPS + 1];
    unsigned char done[PC_FRONTEND_MAX_DUMPS];
    PcVideo *video;
    FILE *perf;
    u32 perf_rows;
    PcAudioOut *audio;
    uint64_t last_present, last_cpu;
    int fullscreen;          /* the window, as last seen */
    int unseen, blank;                                   /* the picture is black; for this many vblanks more */
};

/* After a run unseen both frame buffers hold old pictures: two passes of the game draw them again. A pass that loads takes longer, and a
 * loading screen draws over the picture before it, so besides this least time gpu_select_picture_old is asked for each picture. */
#define UNSEEN_BLANK 6

static PcFrontend *active;

/* the game's words a moment's dump line carries: main's data, placed in ps1ram by syms.ld */
extern s8 Game_stage;
extern u32 D_80098934[];                /* the current display buffer (a GameDB address) */

/* the game's font tables, for the overlay layer; read only */
extern const u8 Moji_glyph_advances[], Moji_window_colours[], Moji_window_gradients[];
extern const u16 Moji_colour_cluts[];

static void set_err(char *err, size_t n, const char *what) {
    if (err != NULL && n != 0) {
        snprintf(err, n, "%s", what);
    }
}

void pc_frontend_options_init(PcFrontendOptions *o) {
    memset(o, 0, sizeof(*o));
}

/* digits only, 1 .. 2^31 - 1 (the --frames rule) */
static int parse_count(const char *s, unsigned *out) {
    unsigned long long v = 0;

    if (*s == 0) {
        return -1;
    }
    for (; *s != 0; s++) {
        if (*s < '0' || *s > '9') {
            return -1;
        }
        v = v * 10 + (unsigned)(*s - '0');
        if (v > 0x7FFFFFFFull) {
            return -1;
        }
    }
    if (v < 1) {
        return -1;
    }
    *out = (unsigned)v;
    return 0;
}

int pc_frontend_add_dump(PcFrontendOptions *o, const char *n, const char *file, char *err, size_t err_size) {
    unsigned v;

    if (parse_count(n, &v) != 0) {
        set_err(err, err_size, "--dump-frame: the vblank is not a count of at least 1");
        return -1;
    }
    if (*file == 0) {
        set_err(err, err_size, "--dump-frame: no file name");
        return -1;
    }
    if (o->ndumps >= PC_FRONTEND_MAX_DUMPS) {
        set_err(err, err_size, "--dump-frame: more than 64 dumps");
        return -1;
    }
    o->dump_vblank[o->ndumps] = v;
    o->dump_file[o->ndumps] = file;
    o->ndumps++;
    return 0;
}

/* `option` is the name the messages carry: "--dump-at" or "--dump-gpu-at" */
static int add_moment(PcFrontendOptions *o, const char *option, const char *moment, const char *file, char *err, size_t err_size) {
    PcMoment m;
    char why[160];

    if (pc_moment_parse(moment, &m, why, sizeof(why)) != 0) {
        snprintf(err, err_size, "%s: %s", option, why);
        return -1;
    }
    if (*file == 0) {
        snprintf(err, err_size, "%s: no file name", option);
        return -1;
    }
    if (o->ndumps >= PC_FRONTEND_MAX_DUMPS) {
        snprintf(err, err_size, "%s: more than 64 dumps", option);
        return -1;
    }
    o->dump_is_moment[o->ndumps] = 1;
    o->dump_gpu[o->ndumps] = 0;
    o->dump_moment[o->ndumps] = m;
    o->dump_moment_text[o->ndumps] = moment;
    o->dump_vblank[o->ndumps] = 0;
    o->dump_file[o->ndumps] = file;
    o->ndumps++;
    return 0;
}

int pc_frontend_add_moment(PcFrontendOptions *o, const char *moment, const char *file, char *err, size_t err_size) {
    return add_moment(o, "--dump-at", moment, file, err, err_size);
}

int pc_frontend_add_gpu_moment(PcFrontendOptions *o, const char *moment, const char *file, char *err, size_t err_size) {
    int i;

    for (i = 0; i < o->ndumps; i++) {
        if (o->dump_gpu[i]) {
            set_err(err, err_size, "--dump-gpu-at: only one capture a run");
            return -1;
        }
    }
    if (add_moment(o, "--dump-gpu-at", moment, file, err, err_size) != 0) {
        return -1;
    }
    o->dump_gpu[o->ndumps - 1] = 1;
    return 0;
}

int pc_frontend_set_gpu_lead(PcFrontendOptions *o, const char *n, char *err, size_t err_size) {
    unsigned v;

    if (parse_count(n, &v) != 0 || v > PC_FRONTEND_GPU_LEAD_MAX) {
        set_err(err, err_size, "--gpu-lead is not a count in 1..64");
        return -1;
    }
    o->gpu_lead = v;
    return 0;
}

int pc_frontend_set_scale(PcFrontendOptions *o, const char *n, char *err, size_t err_size) {
    unsigned v;

    if (parse_count(n, &v) != 0 || v > 8) {
        set_err(err, err_size, "--scale is not a count in 1..8");
        return -1;
    }
    o->scale = (int)v;
    return 0;
}

int pc_frontend_add_late(PcFrontendOptions *o, const char *text, char *err, size_t err_size) {
    char part[3][16];
    unsigned v[3];
    const char *p = text;
    int k;

    if (o->nlate >= PC_FRONTEND_MAX_LATE) {
        set_err(err, err_size, "--test-late: at most 4");
        return -1;
    }
    for (k = 0; k < 3; k++) {
        size_t n = strcspn(p, ":");

        if (n == 0 || n >= sizeof(part[k]) || (k < 2 ? p[n] != ':' : p[n] != 0)) {
            set_err(err, err_size, "--test-late is not FIRST:COUNT:US");
            return -1;
        }
        memcpy(part[k], p, n);
        part[k][n] = 0;
        if (parse_count(part[k], &v[k]) != 0) {
            set_err(err, err_size, "--test-late is not FIRST:COUNT:US (each a count of at least 1)");
            return -1;
        }
        p += n + (k < 2);
    }
    if (v[2] > 10000000u) {
        set_err(err, err_size, "--test-late: US is at most 10000000");
        return -1;
    }
    o->late_first[o->nlate] = v[0];
    o->late_count[o->nlate] = v[1];
    o->late_us[o->nlate] = v[2];
    o->nlate++;
    return 0;
}

int pc_frontend_wanted(const PcFrontendOptions *o) {
    return o->window || o->ndumps > 0 || o->perf_file != NULL;
}

/* The start-up text's font, straight from the open disc image (the drive model is not touched). Without it there is no text. */
static void start_loading_text(void) {
    static u8 file[PC_LOADING_FONT_SIZE];
    u8 raw[PC_CD_SECTOR_SIZE];
    char err[PC_CD_ERR_SIZE] = "not the font file";
    int i;

    if (pc_cd_image() == NULL) {
        return;
    }
    for (i = 0; i < PC_LOADING_FONT_SECTORS; i++) {
        if (pc_cd_image_read(pc_cd_image(), PC_LOADING_FONT_LBA + i, raw, err, sizeof(err)) != 0) {
            break;
        }
        memcpy(file + i * 0x800, raw + PC_CD_OFF_DATA, 0x800);
    }
    if (i < PC_LOADING_FONT_SECTORS || pc_loading_start(file, sizeof(file)) != 0) {
        fprintf(stderr, "pc_game: no Loading text: %s\n", err);
    }
}

static void shutdown_video(void) {
    if (active != NULL && active->perf != NULL) {
        int failed = fclose(active->perf) != 0;
        active->perf = NULL;
        if (failed) {
            fprintf(stderr, "pc_game: --perf-log: close failed\n");
            _Exit(1);
        }
    }
    if (active != NULL && active->video != NULL) {
        pc_video_close(active->video);
        active->video = NULL;
    }
}

static uint64_t stamp(clockid_t clock) {
    struct timespec t;
    if (clock_gettime(clock, &t) != 0) {
        ps1_fatal("--perf-log: clock_gettime failed");
    }
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}

void pc_frontend_audio(PcFrontend *f, PcAudioOut *audio) {
    if (f != NULL) {
        f->audio = audio;
    }
}

void pc_frontend_unseen(PcFrontend *f, int on) {
    if (f != NULL) {
        f->unseen = on;
        f->blank = on ? 0 : UNSEEN_BLANK;
        gpu_select_set_unseen(on);
        pc_audio_set_muted(f->audio, on);
        if (f->video != NULL) {
            pc_video_set_unpaced(f->video, on);
        }
    }
}

/* CPU between observers includes game logic, software GPU and sound mixing; SDL's presentation and sleep are separate. */
static void perf_row(PcFrontend *f, u32 vblank, uint64_t cpu, uint64_t draw_begin) {
    PcVideoTiming t = {stamp(CLOCK_MONOTONIC), 0, 0, 0};
    PcAudioStats a = pc_audio_stats(f->audio);
    VkClock k;
    uint64_t end_cpu = stamp(CLOCK_THREAD_CPUTIME_ID);
    if (f->video != NULL) {
        t = pc_video_timing(f->video);
        t.draw_ns += draw_begin; /* conversion + event pump measured before pc_video_present */
    }
    vkclock_take(&k);
    if (fprintf(f->perf, "%u,%u,%d,%u,%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64
                ",%u,%d,%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%u"
                ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64
                ",%u,%u,%u,%u,%u,%u\n",
                vblank, pc_hooks_frames_completed(), (int)Game_stage, *PS1_P(const u32, PS1_STAGE_WINDOW),
                f->last_present ? t.present_ns - f->last_present : 0,
                f->last_cpu ? cpu - f->last_cpu : 0, f->last_cpu ? end_cpu - f->last_cpu : 0,
                t.draw_ns, t.wait_ns, a.queued_bytes / 4u, a.device, a.underruns, a.stalls, a.dropped, t.reanchors,
                k.draw_wait_ns, k.draw_card_ns, k.copy_card_ns, k.read_card_ns, k.blit_card_ns, k.show_wait_ns, k.show_card_ns, k.submit_ns,
                k.acquire_ns, k.handover_ns, k.submits, k.copies, k.reads, k.lost, k.window_w, k.window_h) < 0) {
        ps1_fatal("--perf-log: write failed");
    }
    f->last_present = t.present_ns;
    f->last_cpu = stamp(CLOCK_THREAD_CPUTIME_ID);
    if (++f->perf_rows == 216000u) {
        int failed = fclose(f->perf) != 0;
        f->perf = NULL;
        if (failed) ps1_fatal("--perf-log: close failed");
        fprintf(stderr, "pc_game: --perf-log: 216000-row limit reached; logging stopped\n");
    }
}

/* "--dump-frame N" / "--dump-at MOMENT" for the messages of dump i */
static void dump_label(const PcFrontendOptions *o, int i, char *out, size_t n) {
    if (o->dump_is_moment[i]) {
        snprintf(out, n, "%s %s", o->dump_gpu[i] ? "--dump-gpu-at" : "--dump-at", o->dump_moment_text[i]);
    } else {
        snprintf(out, n, "--dump-frame %u", o->dump_vblank[i]);
    }
}

/* --exit-after-dumps: the run ends once every picture asked for is written */
static void exit_if_dumps_done(const PcFrontend *f) {
    int i;

    if (!f->o.exit_after_dumps) {
        return;
    }
    for (i = 0; i < f->o.ndumps; i++) {
        if (!f->done[i]) {
            return;
        }
    }
    printf("pc_game: dumps done\n");
    fflush(stdout);
    exit(0);
}

/* the moment `lead` passes before `m`: "pass:P" -> "pass:P-lead", "cd:N+K" -> "cd:N+(K-lead)"; 0 and *out, or -1 when the count does not
 * exceed the lead (the start would be before the first top, or before the CD event) */
static int lead_moment(const PcMoment *m, unsigned lead, PcMoment *out) {
    *out = *m;
    if (m->after_cd) {
        if (m->since <= lead) {
            return -1;
        }
        out->since = m->since - lead;
    } else {
        if (m->pass <= lead) {
            return -1;
        }
        out->pass = m->pass - lead;
    }
    return 0;
}

static unsigned gpu_lead_of(const PcFrontendOptions *o) {
    return o->gpu_lead != 0 ? o->gpu_lead : PC_FRONTEND_GPU_LEAD;
}

static int fill_capture(FILE *f, void *user, char *err, size_t err_size) {
    return gpucap_write(f, (const char *)user, err, err_size);
}

/* a --dump-gpu-at: the capture starts `lead` tops before the moment (VRAM and GPU state snapshot) and is written at the moment */
static void on_pass_gpu(PcFrontend *f, int i, const PcPassEvent *ev) {
    PcMoment start;
    char err[256], name[96];
    const char *text = f->o.dump_moment_text[i];

    if (f->done[i]) {
        return;
    }
    if (!gpucap_active() && lead_moment(&f->o.dump_moment[i], gpu_lead_of(&f->o), &start) == 0 && pc_moment_met(&start, ev)) {
        if (gpucap_begin(err, sizeof(err)) != 0) {
            ps1_fatal("--dump-gpu-at %s: %s", text, err);
        }
        printf("pc_game: GPU capture of moment %s started at pass %u (cd=%u since=%u vblank=%u)\n", text, ev->pass, ev->cd, ev->since,
               pc_clock_vblanks());
        fflush(stdout);
    }
    if (gpucap_active() && pc_moment_met(&f->o.dump_moment[i], ev)) {
        GpuSoftDisplay disp;
        u32 hash = gpu_select_vram_hash();

        f->done[i] = 1;
        gpucap_end();
        gpu_soft_display(&disp);
        snprintf(name, sizeof(name), "gpucap-%s", text);
        if (pc_frametarget_write_with(&f->target[i], fill_capture, name, err, sizeof(err)) != 0) {
            ps1_fatal("--dump-gpu-at %s: %s", text, err);
        }
        printf("pc_game: captured GPU input up to moment %s to %s: %u words, %u primitives, pass=%u cd=%u since=%u vblank=%u "
               "vram_hash=0x%08x sx=%u sy=%u mode=%u\n",
               text, f->target[i].path, gpucap_event_words(), gpucap_primitives(), ev->pass, ev->cd, ev->since, pc_clock_vblanks(),
               (unsigned)hash, (unsigned)disp.start_x, (unsigned)disp.start_y, (unsigned)disp.mode);
        fflush(stdout);
        exit_if_dumps_done(f);
    }
}

/* F11 and the desktop change the window too: the row follows. A window that has not yet done what the row asked is no such change. */
static void follow_fullscreen(PcFrontend *f) {
    int now = pc_video_fullscreen(f->video);

    if (now != f->fullscreen) {
        f->fullscreen = now;
        pc_option_set(PC_OPT_DISPLAY, now);
    }
}

static void close_window(void) {
    printf("pc_game: window closed\n");
    fflush(stdout);
    /* atexit closes audio before video and flushes the card. */
    exit(0);
}

static void pump_window(PcFrontend *f) {
    if (pc_video_pump(f->video)) close_window();
    if (!f->o.automated && pc_option(PC_OPT_PAUSE_BACKGROUND) && pc_video_background(f->video)) {
        char err[256];
        pc_audio_pause(f->audio, 1);
        int result = pc_video_wait_focus(f->video, err, sizeof(err));
        if (result > 0) close_window();
        if (result < 0) ps1_fatal("background redraw: %s", err);
        pc_audio_pause(f->audio, 0);
    }
    follow_fullscreen(f);
}

/* once per top of the game's frame loop, from the hooks: the dumps at a game moment. The display area is read as it is now: the loop top
 * is after the previous pass's DrawSync(0), so the draw that pass started has finished, and before this pass's wait. */
static void on_pass(const PcPassEvent *ev) {
    PcFrontend *f = active;
    PcDisplayArea area;
    GpuSoftDisplay disp;
    char err[256];
    int i;

    for (i = 0; i < f->o.ndumps; i++) {
        if (f->o.dump_gpu[i]) {
            on_pass_gpu(f, i, ev);
            continue;
        }
        if (f->o.dump_is_moment[i] && !f->done[i] && pc_moment_met(&f->o.dump_moment[i], ev)) {
            f->done[i] = 1;
            pc_display_area(&area);
            gpu_soft_display(&disp);
            if (pc_frametarget_write(&f->target[i], gpu_select_vram(), &area, err, sizeof(err)) != 0) {
                ps1_fatal("--dump-at %s: %s", f->o.dump_moment_text[i], err);
            }
            printf("pc_game: dumped moment %s (%ux%u%s) to %s: pass=%u cd=%u since=%u vblank=%u stage=%d window=0x%08x "
                   "buf=%u counter=%u db=0x%08x off=%u sx=%u sy=%u mode=%u\n",
                   f->o.dump_moment_text[i], area.w, area.h, area.depth24 ? ", 24-bit" : "", f->target[i].path, ev->pass, ev->cd,
                   ev->since, pc_clock_vblanks(), (int)Game_stage, *PS1_P(const u32, PS1_STAGE_WINDOW),
                   (unsigned)*(volatile u8 *)MEMMAP_PTR(SCRATCHPAD(0)), (unsigned)*(volatile u16 *)MEMMAP_PTR(SCRATCHPAD(2)),
                   (unsigned)D_80098934[0], (unsigned)disp.display_off, (unsigned)disp.start_x, (unsigned)disp.start_y,
                   (unsigned)disp.mode);
            fflush(stdout);
            exit_if_dumps_done(f);
        }
    }
}

/* --- what is drawn over the picture (overlay.h, "the layers of a picture") --- */

static const PcOverlay *test_card(void) {
    PcOverlay *card = pc_overlay_layer_begin(PC_OVERLAY_LAYER_TEST_CARD);

    pc_overlay_test_card(card, card->font);
    return card;
}

static const PcOverlay *play_timer(void) {
    PcOverlay *timer;

    if (!pc_timer_visible()) return NULL;
    timer = pc_overlay_layer_begin(PC_OVERLAY_LAYER_TIMER);
    pc_timer_display(timer);
    return timer;
}

/* The displayed page can be one pass behind the page being drawn. */
static PcDisplayArea shown_area;

/* He is in an action that lasts and lets no new shot start, or on his way out of one: the mark would point where nothing can go. The game
 * reads the pad for him in all of these. Short actions without a shot (a turn, a leap, a push off a wall, landing) keep the mark: it would blink.
 * docs/pc-port.md, "Crosshair", has every action. */
static int no_shot_for_long(void) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;

    if (pl->kind != 1) return 1;    /* 1: Actor_action_step runs his action; 2: out of life, before main state 9; 3: a scene poses him */
    if (pl->f170 == 0 && pl->f171 == 0) return 1; /* no weapon in this area (Stage_enter_selected_area, a town): the button kicks */
    switch (pl->f09) {
    case 0x03:                      /* Actor_action_steer_forward: skates for as long as the button is held */
    case 0x0B:                      /* Actor_action_slide_from_hit */
    case 0x0C:                      /* Actor_action_reel_from_hit: thrown on his back, also by the hit that kills him */
    case 0x0D:                      /* Actor_action_step_ledge: hangs there until a button is pressed */
    case 0x0F:                      /* Actor_action_hold_saved_pose, then 0x0C */
    case 0x10:                      /* Actor_action_hold_for_scene */
    case 0x11: case 0x12: case 0x13: case 0x14: /* Actor_action_start_anim_33 to _36: poses of the award scenes */
        return 1;
    case 0x08:                      /* Actor_action_jump_land: also where 0x0C sends him to get up, in these two animations */
        return PLW_U8(0xAC) == 0x25 || PLW_U8(0xAC) == 0x29;
    default:
        return 0;
    }
}

/* The mark of a pass belongs on the picture of that pass, and Game_run_frame_loop turns to the picture of the pass before only after its wait:
 * while it waits at the top of a pass, the page the pass will draw on still shows what was drawn two passes ago. So the marks go to the window
 * one pass late: here, before pc_crosshair_capture takes the new one. */
static PcOverlay sight[2];

static void drop_sight(void) {
    pc_crosshair_clear();
    sight[0].count = sight[1].count = 0;
}

void pc_frontend_sight_pass(void) {
    PcAimCrosshair aim;

    pc_aim_crosshair(&aim);
    if (!aim.shown || no_shot_for_long()) {
        drop_sight();
        return;
    }
    for (unsigned page = 0; page < 2; page++) {
        pc_overlay_clear(&sight[page], NULL);
        pc_crosshair_draw(&sight[page], page);
    }
}

static const PcOverlay *crosshair_layer(void) {
    static PcOverlay between;
    const PcDisplayArea *area = &shown_area;

    if (!pc_aim_on() || pc_options_screen_up() || pc_options_screen_overlay() != NULL ||
        pc_skip_state().show != PC_SKIP_HIDDEN || !pc_input_mouse_captured() || no_shot_for_long()) {
        drop_sight();
        return NULL;
    }
    if (area->blank || area->depth24 || area->w != 320 || area->h != 240 ||
        area->x != 0 || (area->y != 0 && area->y != 256)) return NULL;
    if (pc_frame_rate_sight(&between)) return &between;     /* 60 FPS: a picture before the game's own flip */
    return &sight[area->y / 256];
}

static const PcOverlay *quit_layer(void);
static void start_overlay(const PcFrontend *f) {
    pc_overlay_layers_font(&(PcOverlayGameFont){NULL, Moji_glyph_advances, Moji_colour_cluts, Moji_window_colours, Moji_window_gradients}, gpu_select_vram);
    pc_overlay_layer_set(PC_OVERLAY_LAYER_TIMER, play_timer);
    pc_overlay_layer_set(PC_OVERLAY_LAYER_QUIT, quit_layer);
    pc_overlay_layer_set(PC_OVERLAY_LAYER_CROSSHAIR, crosshair_layer);
    if (f->o.overlay_test_card) pc_overlay_layer_set(PC_OVERLAY_LAYER_TEST_CARD, test_card);
}

/* --- the display rows of the option table --- */

static void on_display(int before, int now) {
    char why[256];

    (void)before;
    if (pc_video_fullscreen(active->video) != now && pc_video_set_fullscreen(active->video, now, why, sizeof(why)) != 0) {
        fprintf(stderr, "pc_game: %s\n", why);
    }
}

static void on_picture(int before, int now) {
    (void)before;
    (void)now;
    pc_video_set_picture(active->video, (PcUserFit)pc_option(PC_OPT_SCALING), (PcUserFilter)pc_option(PC_OPT_FILTER));
}

static void start_display_options(PcFrontend *f) {
    f->fullscreen = pc_video_fullscreen(f->video);
    pc_option_on_change(PC_OPT_DISPLAY, on_display);
    pc_option_on_change(PC_OPT_SCALING, on_picture);
    pc_option_on_change(PC_OPT_FILTER, on_picture);
    on_picture(0, 0); /* --option may have said otherwise than the config the window was opened with */
}

/* --dump-shown: the window's pixels as a binary PPM */
typedef struct {
    const u8 *rgba;
    u32 w, h;
} Shown;
NATIVE_ONLY(Shown);

static int fill_shown(FILE *out, void *user, char *err, size_t err_size) {
    const Shown *s = user;
    u32 i;

    fprintf(out, "P6\n%u %u\n255\n", (unsigned)s->w, (unsigned)s->h);
    for (i = 0; i < s->w * s->h; i++) {
        fwrite(s->rgba + (size_t)i * 4, 1, 3, out);
    }
    if (ferror(out)) {
        set_err(err, err_size, "the picture could not be written");
        return -1;
    }
    return 0;
}

/* after the present of `vblank`: the --dump-frame destinations of that vblank get the window as it was just shown */
static void dump_shown(PcFrontend *f, u32 vblank) {
    char err[256];
    int i;

    for (i = 0; i < f->o.ndumps; i++) {
        if (!f->o.dump_is_moment[i] && !f->done[i] && f->o.dump_vblank[i] == vblank) {
            Shown s = {NULL, 0, 0};

            f->done[i] = 1;
            s.rgba = pc_video_shown(f->video, &s.w, &s.h);
            if (s.rgba == NULL) {
                ps1_fatal("--dump-shown: the window's picture of vblank %u was not shown through Vulkan", vblank);
            }
            if (pc_frametarget_write_with(&f->target[i], fill_shown, &s, err, sizeof(err)) != 0) {
                ps1_fatal("--dump-frame %u: %s", vblank, err);
            }
            printf("pc_game: dumped the window of vblank %u (%ux%u, scale %u) to %s\n", vblank, (unsigned)s.w, (unsigned)s.h,
                   (unsigned)pc_video_direct(f->video), f->target[i].path);
            fflush(stdout);
        }
    }
}

void pc_frontend_headless_vblank(u32 vblank) {
    PcDisplayArea area;

    pc_display_area(&area);
    pc_frame_rate_shown(pc_frame_rate_present(vblank, &area, 0), NULL, 0, 0);
}

static void menu_input(PcFrontend *f, const u8 *rgb, u32 w, u32 h, const PcVideoArea *source);
/* once per counted vblank, from the clock */
static void on_vblank(u32 vblank) {
    PcFrontend *f = active;
    PcDisplayArea area;
    char err[256];
    int i;
    uint64_t cpu = f->perf ? stamp(CLOCK_THREAD_CPUTIME_ID) : 0, draw_begin = 0;

    if (f->video != NULL && pc_render_scale_direct()) {
        u32 w, h;

        pc_video_picture_size(f->video, &w, &h);
        pc_render_scale_window(w, h);
    }
    pc_render_scale_frame(vblank);      /* the frame edge: a change of the renderer's scale is made before anything reads the picture */
    pc_display_area(&area);
    for (i = 0; i < f->o.ndumps && !pc_render_scale_dump_shown(); i++) {
        if (!f->o.dump_is_moment[i] && !f->done[i] && f->o.dump_vblank[i] == vblank) {
            f->done[i] = 1;
            if (pc_frametarget_write(&f->target[i], gpu_select_vram(), &area, err, sizeof(err)) != 0) {
                ps1_fatal("--dump-frame %u: %s", vblank, err);
            }
            printf("pc_game: dumped vblank %u (%ux%u%s) to %s\n", vblank, area.w, area.h, area.depth24 ? ", 24-bit" : "", f->target[i].path);
            fflush(stdout);
            exit_if_dumps_done(f);
        }
    }
    static int show_loading = -1;       /* tests: the pictures fast loading leaves out, too */
    if (show_loading < 0) show_loading = getenv("MML_SHOW_LOADING") != NULL;
    int unpaced = f->video != NULL && pc_fast_loading_skip() && !show_loading;
    pc_audio_set_unpaced(f->audio, unpaced);
    if (f->video != NULL) pc_frame_rate_window(pc_video_on_vulkan(f->video));
    if (unpaced) {
        pc_frame_rate_missed(vblank);
        pump_window(f);
        (void)pc_video_escape(f->video);
    } else if (f->video != NULL) {
        static u8 rgb[PC_DISPLAY_RGB_MAX];
        if (f->unseen || f->blank > 0 || gpu_select_picture_old()) {     /* a skip runs: black, whatever the frame buffers hold */
            f->blank -= f->blank > 0;
            area.blank = 1;
        }
        u32 step = pc_frame_rate_present(vblank, &area, pc_loading_showing());     /* 60 FPS: which picture; at 30 the area stays the display's */
        uint64_t begin = f->perf ? stamp(CLOCK_MONOTONIC) : 0;
        size_t n = pc_display_rgb(area.blank ? NULL : gpu_select_vram(), &area, rgb, sizeof(rgb)); /* black: nothing is read back */

        if (f->o.nlate > 0) {
            uint64_t late = 0;

            for (i = 0; i < f->o.nlate; i++) {
                if (vblank >= f->o.late_first[i] && vblank - f->o.late_first[i] < f->o.late_count[i]) {
                    late += (uint64_t)f->o.late_us[i] * 1000u;
                }
            }
            pc_video_set_late(f->video, late);
        }
        pump_window(f);
        u32 w = area.w, h = area.h;
        int game_picture = n != 0 && !area.depth24 && !area.blank && pc_render_scale_direct();

        if (n != 0 && pc_loading_draw(rgb, &w, &h, vblank)) {
            game_picture = 0;       /* the start-up text is a picture of ours, from memory */
        }
        const PcVideoArea at = {area.x, area.y, step};
        shown_area = area;
        if (n && !area.blank) menu_input(f, rgb, w, h, game_picture ? &at : NULL);
        else (void)pc_video_escape(f->video);
        /* Each present consumes its area, including those inside menu_input. */
        if (game_picture) pc_video_set_area(f->video, &at);
        pc_overlay_layers_hold(area.blank);
        pc_video_set_overlay(f->video, pc_overlay_compose());
        draw_begin = f->perf ? stamp(CLOCK_MONOTONIC) - begin : 0;
        if (n == 0 || pc_video_present(f->video, rgb, w, h, err, sizeof(err)) != 0) {
            ps1_fatal("the window: %s", n == 0 ? "the display area does not fit the picture buffer" : err);
        }
        if (game_picture) {
            pc_render_scale_shown(pc_video_direct(f->video));
        }
        {
            u32 sw = 0, sh = 0;
            const u8 *rgba = pc_render_scale_dump_shown() ? pc_video_shown(f->video, &sw, &sh) : NULL;

            pc_frame_rate_shown(pc_video_between(f->video), rgba, sw, sh);
        }
        if (pc_render_scale_dump_shown()) {
            dump_shown(f, vblank);
        }
    } else {
        pc_frontend_headless_vblank(vblank);
    }
    if (f->perf) {
        perf_row(f, vblank, cpu, draw_begin);
    }
}

int pc_frontend_check(const PcFrontendOptions *o, const char *root, const PcOutName *avoid, int navoid, char *err, size_t err_size) {
    PcFrameTarget *t;
    char why[256];
    int which = 0, r;

    const char *files[PC_FRONTEND_MAX_DUMPS + 1];
    int count = o->ndumps + (o->perf_file != NULL);

    if (count == 0) {
        return 0;
    }
    for (which = 0; which < o->ndumps; which++) {
        PcMoment start;

        if (o->dump_gpu[which] && lead_moment(&o->dump_moment[which], gpu_lead_of(o), &start) != 0) {
            snprintf(err, err_size,
                     "--dump-gpu-at %s: the moment's count must exceed --gpu-lead %u (the capture starts that many tops before it)",
                     o->dump_moment_text[which], gpu_lead_of(o));
            return -1;
        }
    }
    which = 0;
    t = calloc((size_t)count, sizeof(*t));
    if (t == NULL) {
        set_err(err, err_size, "out of memory");
        return -1;
    }
    memcpy(files, o->dump_file, (size_t)o->ndumps * sizeof(files[0]));
    files[o->ndumps] = o->perf_file;
    r = pc_frametargets_check(t, count, root, files, avoid, navoid, &which, why, sizeof(why));
    if (r != 0) {
        char label[96];

        if (which == o->ndumps) snprintf(label, sizeof(label), "--perf-log");
        else dump_label(o, which, label, sizeof(label));
        snprintf(err, err_size, "%s: %s", label, why);
    }
    free(t);
    return r;
}

PcFrontend *pc_frontend_start(const PcFrontendOptions *o, const char *root, const PcOutName *avoid, int navoid, char *err,
                              size_t err_size) {
    PcFrontend *f = calloc(1, sizeof(*f));

    if (f == NULL) {
        set_err(err, err_size, "out of memory");
        return NULL;
    }
    f->o = *o;
    if (o->ndumps > 0 || o->perf_file != NULL) {
        char why[256];
        int which = 0;
        const char *files[PC_FRONTEND_MAX_DUMPS + 1];
        int count = o->ndumps + (o->perf_file != NULL);
        memcpy(files, o->dump_file, (size_t)o->ndumps * sizeof(files[0]));
        files[o->ndumps] = o->perf_file;

        if (pc_frametargets_open(f->target, count, root, files, avoid, navoid, &which, why, sizeof(why)) != 0) {
            char label[96];

            if (which == o->ndumps) snprintf(label, sizeof(label), "--perf-log");
            else dump_label(o, which, label, sizeof(label));
            snprintf(err, err_size, "%s: %s", label, why);
            free(f);
            return NULL;
        }
    }
    if (pc_render_scale_dump_shown() && !o->window) {
        snprintf(err, err_size, "--dump-shown needs --window");
        free(f);
        return NULL;
    }
    if (pc_render_scale_unpaced() && !(o->window && pc_render_scale_dump_shown())) {
        snprintf(err, err_size, "--unpaced needs --window and --dump-shown");
        free(f);
        return NULL;
    }
    if (o->window) {
        char why[256];

        pc_video_prefer_vulkan(pc_render_scale_direct());   /* the Vulkan renderer's picture stays on the graphics device */
        pc_video_keep_shown(pc_render_scale_dump_shown());
        if (getenv("MML_SCALE_KEYS") != NULL) {             /* developer keys: F9 and F10, one scale down and up */
            pc_video_scale_keys(pc_render_scale_step);
        }
        f->video = pc_video_open_player(o->scale != 0 ? o->scale : 2, !pc_render_scale_unpaced(), o->player_config, o->fullscreen, why, sizeof(why));
        if (f->video == NULL) {
            snprintf(err, err_size, "--window: %s", why);
            free(f);
            return NULL;
        }
        start_loading_text();
        if (pc_render_scale_dump_shown()) {
            /* the test window has no player: its pad is the press script's mask, as in a headless run (the SDL source would
             * answer every vblank with "nothing held" and the script's presses would never reach the game) */
            pc_pad_set_source(NULL);
        }
    }
    gpu_select_reset();
    gpu_select_install();
    if (o->perf_file != NULL) {
        f->perf = pc_out_open(f->target[o->ndumps].path, err, err_size);
        if (f->perf == NULL) {
            pc_video_close(f->video);
            free(f);
            return NULL;
        }
        setvbuf(f->perf, NULL, _IOFBF, 65536);
        fputs("vblank,pass,stage,window,interval_ns,game_cpu_ns,thread_cpu_ns,render_present_ns,wait_ns,queued_frames,device,underruns,stalls,dropped,reanchors"
              ",draw_wait_ns,draw_card_ns,copy_card_ns,read_card_ns,blit_card_ns,show_wait_ns,show_card_ns,submit_ns,acquire_ns,handover_ns,submits,copies,reads,lost,window_w,window_h\n", f->perf);
        if (f->video != NULL) pc_video_measure(f->video);
    }
    active = f;
    if (f->video != NULL) {
        start_display_options(f);
        start_overlay(f);
    }
    atexit(shutdown_video);
    pc_clock_set_vblank_observer(on_vblank);
    pc_hooks_set_pass_observer(on_pass);
    return f;
}

int pc_frontend_missed_dumps(const PcFrontend *f) {
    int i, missed = 0;

    if (f == NULL) {
        return 0;
    }
    for (i = 0; i < f->o.ndumps; i++) {
        if (!f->done[i]) {
            if (f->o.dump_is_moment[i]) {
                fprintf(stderr, "pc_game: %s %s: the run ended at pass %u\n", f->o.dump_gpu[i] ? "--dump-gpu-at" : "--dump-at",
                        f->o.dump_moment_text[i], pc_hooks_frames_completed());
            } else {
                fprintf(stderr, "pc_game: --dump-frame %u: the run ended at vblank %u\n", f->o.dump_vblank[i], pc_clock_vblanks());
            }
            missed++;
        }
    }
    return missed;
}

static int asking, yes;

int pc_frontend_quit_open(void) {
    return asking;
}
static u16 menu_button;
static PcHookFn next_sample;
extern u8 Pad_state_port1[];

static void menu_sample(void) {
    PadState *pad = (PadState *)Pad_state_port1;
    if (next_sample) next_sample();
    /* beside what is held: a button left out for one pass would be a new press in the next */
    if (menu_button && menu_button == pc_menu_escape_button())
        pad->raw &= (u16)~menu_button;
    menu_button = 0;
}

void pc_frontend_menu_install(void) {
    next_sample = pc_hooks_set_pads_update(menu_sample);
}

static PcOverlayPlace centre(int x, int y) {
    return (PcOverlayPlace){PC_OVERLAY_CENTRE, x * PC_OVERLAY_GAME_PIXEL, y * PC_OVERLAY_GAME_PIXEL};
}

static const PcOverlay *quit_layer(void) {
    const PcOverlayColor white = {255, 255, 255, 255};
    if (!asking && !pc_menu_title_quit()) return NULL;
    PcOverlay *o = pc_overlay_layer_begin(PC_OVERLAY_LAYER_QUIT);
    if (!asking) {
        pc_overlay_window(o, centre(0, 103), 0.68f, 0.09f);
        pc_overlay_text(o, centre(0, 103), PC_OVERLAY_GAME_TEXT, white, "Select   Quit game");
        return o;
    }
    pc_overlay_box(o, centre(0, 0), 1.14f, 0.44f, 0, (PcOverlayColor){0, 0, 0, 220});
    pc_overlay_window(o, centre(0, 0), 1.14f, 0.44f);
    pc_overlay_text(o, centre(0, -36), PC_OVERLAY_GAME_TEXT, white, "Quit the game?");
    pc_overlay_text(o, centre(0, -12), PC_OVERLAY_GAME_TEXT, white, "Progress since the last save");
    pc_overlay_text(o, centre(0, 2), PC_OVERLAY_GAME_TEXT, white, "will be lost.");
    pc_overlay_text(o, centre(-44, 30), PC_OVERLAY_GAME_TEXT, white, yes ? "No" : "> No");
    pc_overlay_text(o, centre(44, 30), PC_OVERLAY_GAME_TEXT, white, yes ? "> Yes" : "Yes");
    return o;
}

/* Hold this picture and the entire game, including the title's idle
 * countdown. Sample physical buttons here because the game clock is held. */
static void menu_input(PcFrontend *f, const u8 *rgb, u32 w, u32 h, const PcVideoArea *source) {
    static int select_down;
    int escape = pc_video_escape(f->video);
    int title = pc_menu_title_quit();
    int select = title && (pc_video_buttons(f->video) & PC_PAD_SELECT);
    int request = pc_quit_requested() || (title && (escape || (select && !select_down)));
    select_down = select;
    if (!request) {
        if (escape) menu_button = pc_menu_escape_button();
        return;
    }
    menu_button = 0;
    asking = 1;
    yes = 0;
    u16 last = pc_video_buttons(f->video);
    for (;;) {
        char err[256];
        if (source) pc_video_set_area(f->video, source);
        pc_video_set_overlay(f->video, quit_layer());
        if (pc_video_present(f->video, rgb, w, h, err, sizeof(err)))
            ps1_fatal("the window: %s", err);
        pump_window(f);
        u16 held = pc_video_question_buttons(f->video);
        u16 edge = held & ~last;
        last = held;
        if (pc_video_escape(f->video) || (edge & PC_PAD_TRIANGLE)) break;
        if (edge & PC_PAD_CROSS) {
            if (yes) close_window();
            break;
        }
        if (edge & (PC_PAD_LEFT | PC_PAD_UP)) yes = 0;
        else if (edge & (PC_PAD_RIGHT | PC_PAD_DOWN)) yes = 1;
    }
    asking = 0;
    pc_bind_let_go();
}
