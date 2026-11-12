/* The window and the frame dumps of pc_game (frontend.h). */
#include "frontend.h"

#include "clock.h"
#include "display.h"
#include "framedump.h"
#include "gpucap.h"
#include "gpu_soft.h"
#include "hooks.h"
#include "runtime.h"
#include "video.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct PcFrontend {
    PcFrontendOptions o;
    PcFrameTarget target[PC_FRONTEND_MAX_DUMPS];
    unsigned char done[PC_FRONTEND_MAX_DUMPS];
    PcVideo *video;
};

static PcFrontend *active;

/* the game's words a moment's dump line carries: main's data, placed in ps1ram by syms.ld */
extern s8 Game_stage;
extern u32 D_80098934[];                /* the current display buffer (a GameDB address) */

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
    return o->window || o->ndumps > 0;
}

static void shutdown_video(void) {
    if (active != NULL && active->video != NULL) {
        pc_video_close(active->video);
        active->video = NULL;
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
        u32 hash = gpu_soft_vram_hash();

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
            if (pc_frametarget_write(&f->target[i], gpu_soft_vram(), &area, err, sizeof(err)) != 0) {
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

/* once per counted vblank, from the clock */
static void on_vblank(u32 vblank) {
    PcFrontend *f = active;
    PcDisplayArea area;
    char err[256];
    int i;

    pc_display_area(&area);
    for (i = 0; i < f->o.ndumps; i++) {
        if (!f->o.dump_is_moment[i] && !f->done[i] && f->o.dump_vblank[i] == vblank) {
            f->done[i] = 1;
            if (pc_frametarget_write(&f->target[i], gpu_soft_vram(), &area, err, sizeof(err)) != 0) {
                ps1_fatal("--dump-frame %u: %s", vblank, err);
            }
            printf("pc_game: dumped vblank %u (%ux%u%s) to %s\n", vblank, area.w, area.h, area.depth24 ? ", 24-bit" : "", f->target[i].path);
            fflush(stdout);
            exit_if_dumps_done(f);
        }
    }
    if (f->video != NULL) {
        static u8 rgb[PC_DISPLAY_RGB_MAX];
        size_t n = pc_display_rgb(gpu_soft_vram(), &area, rgb, sizeof(rgb));

        if (f->o.nlate > 0) {
            uint64_t late = 0;

            for (i = 0; i < f->o.nlate; i++) {
                if (vblank >= f->o.late_first[i] && vblank - f->o.late_first[i] < f->o.late_count[i]) {
                    late += (uint64_t)f->o.late_us[i] * 1000u;
                }
            }
            pc_video_set_late(f->video, late);
        }
        if (pc_video_pump(f->video)) {
            printf("pc_game: window closed\n");
            fflush(stdout);
            /* atexit closes audio before video: SDL_Quit would destroy its live stream here. */
            exit(0);
        }
        if (n == 0 || pc_video_present(f->video, rgb, area.w, area.h, err, sizeof(err)) != 0) {
            ps1_fatal("the window: %s", n == 0 ? "the display area does not fit the picture buffer" : err);
        }
    }
}

int pc_frontend_check(const PcFrontendOptions *o, const char *root, const PcOutName *avoid, int navoid, char *err, size_t err_size) {
    PcFrameTarget *t;
    char why[256];
    int which = 0, r;

    if (o->ndumps == 0) {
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
    t = calloc((size_t)o->ndumps, sizeof(*t));
    if (t == NULL) {
        set_err(err, err_size, "out of memory");
        return -1;
    }
    r = pc_frametargets_check(t, o->ndumps, root, o->dump_file, avoid, navoid, &which, why, sizeof(why));
    if (r != 0) {
        char label[96];

        dump_label(o, which, label, sizeof(label));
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
    if (o->ndumps > 0) {
        char why[256];
        int which = 0;

        if (pc_frametargets_open(f->target, o->ndumps, root, o->dump_file, avoid, navoid, &which, why, sizeof(why)) != 0) {
            char label[96];

            dump_label(o, which, label, sizeof(label));
            snprintf(err, err_size, "%s: %s", label, why);
            free(f);
            return NULL;
        }
    }
    if (o->window) {
        char why[256];

        f->video = pc_video_open(o->scale != 0 ? o->scale : 2, 1, why, sizeof(why));
        if (f->video == NULL) {
            snprintf(err, err_size, "--window: %s", why);
            free(f);
            return NULL;
        }
        if (o->fullscreen && pc_video_set_fullscreen(f->video, 1, why, sizeof(why)) != 0) {
            snprintf(err, err_size, "--fullscreen: %s", why);
            pc_video_close(f->video);
            free(f);
            return NULL;
        }
    }
    gpu_soft_reset();
    gpu_soft_install();
    active = f;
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
