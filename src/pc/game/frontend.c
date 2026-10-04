/* The window and the frame dumps of pc_game (frontend.h). */
#include "frontend.h"

#include "clock.h"
#include "display.h"
#include "framedump.h"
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

int pc_frontend_add_moment(PcFrontendOptions *o, const char *moment, const char *file, char *err, size_t err_size) {
    PcMoment m;
    char why[160];

    if (pc_moment_parse(moment, &m, why, sizeof(why)) != 0) {
        snprintf(err, err_size, "--dump-at: %s", why);
        return -1;
    }
    if (*file == 0) {
        set_err(err, err_size, "--dump-at: no file name");
        return -1;
    }
    if (o->ndumps >= PC_FRONTEND_MAX_DUMPS) {
        set_err(err, err_size, "--dump-at: more than 64 dumps");
        return -1;
    }
    o->dump_is_moment[o->ndumps] = 1;
    o->dump_moment[o->ndumps] = m;
    o->dump_moment_text[o->ndumps] = moment;
    o->dump_vblank[o->ndumps] = 0;
    o->dump_file[o->ndumps] = file;
    o->ndumps++;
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
        snprintf(out, n, "--dump-at %s", o->dump_moment_text[i]);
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

/* once per top of the game's frame loop, from the hooks: the dumps at a game moment. The display area is read as it is now: the loop top
 * is after the previous pass's DrawSync(0), so the draw that pass started has finished, and before this pass's wait. */
static void on_pass(const PcPassEvent *ev) {
    PcFrontend *f = active;
    PcDisplayArea area;
    GpuSoftDisplay disp;
    char err[256];
    int i;

    for (i = 0; i < f->o.ndumps; i++) {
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

        if (pc_video_pump(f->video)) {
            printf("pc_game: window closed\n");
            fflush(stdout);
            shutdown_video();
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
                fprintf(stderr, "pc_game: --dump-at %s: the run ended at pass %u\n", f->o.dump_moment_text[i], pc_hooks_frames_completed());
            } else {
                fprintf(stderr, "pc_game: --dump-frame %u: the run ended at vblank %u\n", f->o.dump_vblank[i], pc_clock_vblanks());
            }
            missed++;
        }
    }
    return missed;
}
