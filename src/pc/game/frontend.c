/* The window and the frame dumps of pc_game (frontend.h). */
#include "frontend.h"

#include "clock.h"
#include "display.h"
#include "framedump.h"
#include "gpu_soft.h"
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

/* once per counted vblank, from the clock */
static void on_vblank(u32 vblank) {
    PcFrontend *f = active;
    PcDisplayArea area;
    char err[256];
    int i;

    pc_display_area(&area);
    for (i = 0; i < f->o.ndumps; i++) {
        if (!f->done[i] && f->o.dump_vblank[i] == vblank) {
            f->done[i] = 1;
            if (pc_frametarget_write(&f->target[i], gpu_soft_vram(), &area, err, sizeof(err)) != 0) {
                ps1_fatal("--dump-frame %u: %s", vblank, err);
            }
            printf("pc_game: dumped vblank %u (%ux%u%s) to %s\n", vblank, area.w, area.h, area.depth24 ? ", 24-bit" : "", f->target[i].path);
            fflush(stdout);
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
        snprintf(err, err_size, "--dump-frame %u: %s", o->dump_vblank[which], why);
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
            snprintf(err, err_size, "--dump-frame %u: %s", o->dump_vblank[which], why);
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
    return f;
}

int pc_frontend_missed_dumps(const PcFrontend *f) {
    int i, missed = 0;

    if (f == NULL) {
        return 0;
    }
    for (i = 0; i < f->o.ndumps; i++) {
        if (!f->done[i]) {
            fprintf(stderr, "pc_game: --dump-frame %u: the run ended at vblank %u\n", f->o.dump_vblank[i], pc_clock_vblanks());
            missed++;
        }
    }
    return missed;
}
