/* The confined PNG output of a display area (framedump.h). */
#include "framedump.h"
#include "../path.h"

#include "outpath.h"
#include "png.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void set_err(char *err, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static void set_err(char *err, size_t n, const char *fmt, ...) {
    va_list ap;

    if (err != NULL && n != 0) {
        va_start(ap, fmt);
        vsnprintf(err, n, fmt, ap);
        va_end(ap);
    }
}

/* Resolves and validates one destination without creating, opening, truncating or removing anything. */
static int check_one(PcFrameTarget *t, const char *root, const char *file, char *err, size_t err_size) {
    char normal[PATH_MAX];
    const char *slash = pc_path_last_separator(file, PC_WINDOWS_PATHS);
    const char *base = pc_path_basename(file, slash);
    char dir[PATH_MAX], real_dir[PATH_MAX];

    if (*base == 0 || strcmp(base, ".") == 0 || strcmp(base, "..") == 0) {
        set_err(err, err_size, "not a file name: %s", file);
        return -1;
    }
    if (strlen(base) > NAME_MAX) {
        set_err(err, err_size, "the file name is too long: %s", file);
        return -1;
    }
    if (pc_out_name_reserved(base)) {
        set_err(err, err_size, "names starting with \"%s\" are the temporary files' (pick another name): %s", PC_OUT_TMP_PREFIX, file);
        return -1;
    }
    if (slash == NULL) {
        snprintf(dir, sizeof(dir), ".");
    } else if (pc_path_drive_root(file, slash, PC_WINDOWS_PATHS)) {
        snprintf(dir, sizeof(dir), "%.3s", file);
    } else if (slash == file) {
        snprintf(dir, sizeof(dir), "/");
    } else if ((size_t)(slash - file) >= sizeof(dir)) {
        set_err(err, err_size, "path too long: %s", file);
        return -1;
    } else {
        memcpy(dir, file, (size_t)(slash - file));
        dir[slash - file] = 0;
    }
    if (pc_out_confine_dir(root, dir, normal, sizeof(normal), err, err_size) != 0) {
        return -1;
    }
    if (strlen(root) >= sizeof(t->root) || strlen(normal) >= sizeof(t->dir) ||
        pc_out_join(t->path, sizeof(t->path), normal, base) != 0) {
        set_err(err, err_size, "path too long: %s", file);
        return -1;
    }
    if (realpath(normal, real_dir) == NULL || pc_out_join(t->real, sizeof(t->real), real_dir, base) != 0) {
        set_err(err, err_size, "cannot resolve the directory: %s", file);
        return -1;
    }
    strcpy(t->root, root);
    strcpy(t->dir, normal);
    return pc_out_final_state(t->path, &t->state, err, err_size);
}

/* a file made, and removed again, in the target's directory: an unwritable one is a setup error now. The file is our own (O_EXCL, a
 * unique name), so removing it can touch nothing else. */
static int probe_dir(const PcFrameTarget *t, char *err, size_t err_size) {
    char tmp[PATH_MAX + 16];
    int fd = pc_out_tmp_create(t->dir, tmp, sizeof(tmp), err, err_size);

    if (fd < 0) {
        return -1;
    }
    close(fd);
    if (unlink(tmp) != 0) {
        set_err(err, err_size, "cannot remove the probe file (%s): %s", strerror(errno), tmp);
        return -1;
    }
    return 0;
}

int pc_frametargets_check(PcFrameTarget *t, int n, const char *root, const char *const *files, const PcOutName *avoid, int navoid,
                          int *which, char *err, size_t err_size) {
    int i, j;

    for (i = 0; i < n; i++) {
        *which = i;
        if (check_one(&t[i], root, files[i], err, err_size) != 0) {
            return -1;
        }
        if (pc_out_name_listed(t[i].path, t[i].real, avoid, navoid)) {
            set_err(err, err_size, "the destination is one of the files the RAM hash output writes (a result or its temporary file), another output of the run, or a memory card's file (image, temporary file or lock): %s", t[i].path);
            return -1;
        }
        for (j = 0; j < i; j++) {
            if (strcmp(t[i].path, t[j].path) == 0 || strcmp(t[i].real, t[j].real) == 0) {
                set_err(err, err_size, "the destination is the one of dump %d as well: %s", j + 1, t[i].path);
                return -1;
            }
        }
    }
    return 0;
}

int pc_frametargets_open(PcFrameTarget *t, int n, const char *root, const char *const *files, const PcOutName *avoid, int navoid,
                         int *which, char *err, size_t err_size) {
    int i;

    /* every destination is looked at and compared first (nothing is created yet); only then are the directories tried */
    if (pc_frametargets_check(t, n, root, files, avoid, navoid, which, err, err_size) != 0) {
        return -1;
    }
    for (i = 0; i < n; i++) {
        *which = i;
        if (probe_dir(&t[i], err, err_size) != 0) {
            return -1;
        }
    }
    return 0;
}

int pc_frametarget_open(PcFrameTarget *t, const char *root, const char *file, char *err, size_t err_size) {
    int which;

    return pc_frametargets_open(t, 1, root, &file, NULL, 0, &which, err, err_size);
}

/* Publishes a file through the target: the checks of pc_frametarget_write, `fill` writing the body into the temporary file. */
static int publish(PcFrameTarget *t, PcFrameFill fill, void *user, char *err, size_t err_size) {
    char normal[PATH_MAX], tmp[PATH_MAX + 16];
    struct stat st;
    FILE *f;
    int fd, ok;
#ifdef _WIN32
    unsigned long long volume = 0, index = 0;
#endif

    /* the directory and the destination are looked at again: a link put in since the start is refused */
    if (pc_out_confine_dir(t->root, t->dir, normal, sizeof(normal), err, err_size) != 0 ||
        pc_out_final_unchanged(t->path, &t->state, err, err_size) != 0) {
        return -1;
    }
    fd = pc_out_tmp_create(t->dir, tmp, sizeof(tmp), err, err_size);
    if (fd < 0) {
        return -1;
    }
    f = fdopen(fd, "wb");
    if (f == NULL) {
        set_err(err, err_size, "cannot write (%s): %s", strerror(errno), tmp);
        close(fd);
        unlink(tmp);
        return -1;
    }
    ok = fill(f, user, err, err_size) == 0 && fflush(f) == 0 && ferror(f) == 0 && fsync(fd) == 0 && fstat(fd, &st) == 0;
#ifdef _WIN32
    if (ok && pc_win_identity(NULL, fd, &volume, &index) != 0) ok = 0;
#endif
    if (fclose(f) != 0) {
        ok = 0;
    }
    if (!ok) {
        if (err != NULL && err_size != 0 && err[0] == 0) {
            set_err(err, err_size, "writing the temporary file failed: %s", tmp);
        }
        unlink(tmp);
        return -1;
    }
    /* and once more just before the rename, the only step that touches the destination */
    if (pc_out_final_unchanged(t->path, &t->state, err, err_size) != 0) {
        unlink(tmp);
        return -1;
    }
    if (rename(tmp, t->path) != 0) {
        set_err(err, err_size, "cannot rename the temporary file to its destination (%s): %s -> %s", strerror(errno), tmp, t->path);
        unlink(tmp);
        return -1;
    }
    t->state.exists = 1;
#ifdef _WIN32
    t->state.dev = volume;
    t->state.ino = index;
#else
    t->state.dev = (unsigned long long)st.st_dev;
    t->state.ino = (unsigned long long)st.st_ino;
#endif
    return 0;
}

typedef struct {
    const u8 *rgb;
    const PcDisplayArea *area;
} PngJob;

static int fill_png(FILE *f, void *user, char *err, size_t err_size) {
    const PngJob *j = user;

    (void)err;
    (void)err_size;
    return pc_png_write_rgb(f, j->rgb, j->area->w, j->area->h);
}

int pc_frametarget_write(PcFrameTarget *t, const u16 *vram, const PcDisplayArea *a, char *err, size_t err_size) {
    static u8 rgb[PC_DISPLAY_RGB_MAX];
    size_t n = pc_display_rgb(vram, a, rgb, sizeof(rgb));
    PngJob job = {rgb, a};

    if (n == 0 || a->w == 0 || a->h == 0) {
        set_err(err, err_size, "the display area %ux%u does not fit the picture buffer", a->w, a->h);
        return -1;
    }
    if (err != NULL && err_size != 0) {
        err[0] = 0;
    }
    return publish(t, fill_png, &job, err, err_size);
}

int pc_frametarget_write_with(PcFrameTarget *t, PcFrameFill fill, void *user, char *err, size_t err_size) {
    if (err != NULL && err_size != 0) {
        err[0] = 0;
    }
    return publish(t, fill, user, err, err_size);
}
