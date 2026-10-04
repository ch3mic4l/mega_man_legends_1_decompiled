/* The confined PNG output of a display area (framedump.h). */
#include "framedump.h"

#include "outpath.h"
#include "png.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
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

int pc_frametarget_open(PcFrameTarget *t, const char *root, const char *file, char *err, size_t err_size) {
    char dir[PATH_MAX], normal[PATH_MAX];
    const char *slash = strrchr(file, '/'), *base = slash != NULL ? slash + 1 : file;
    struct stat st;
    FILE *probe;

    if (*base == 0 || strcmp(base, ".") == 0 || strcmp(base, "..") == 0) {
        set_err(err, err_size, "%s: not a file name", file);
        return -1;
    }
    if (strlen(base) + strlen(".tmp") > NAME_MAX) {
        set_err(err, err_size, "%s: the file name is too long", file);
        return -1;
    }
    if (slash == NULL) {
        snprintf(dir, sizeof(dir), ".");
    } else if (slash == file) {
        snprintf(dir, sizeof(dir), "/");
    } else if ((size_t)(slash - file) >= sizeof(dir)) {
        set_err(err, err_size, "%s: path too long", file);
        return -1;
    } else {
        memcpy(dir, file, (size_t)(slash - file));
        dir[slash - file] = 0;
    }
    if (pc_out_confine_dir(root, dir, normal, sizeof(normal), err, err_size) != 0) {
        return -1;
    }
    if (pc_out_join(t->path, sizeof(t->path), normal, base) != 0 || snprintf(t->tmp, sizeof(t->tmp), "%s.tmp", t->path) >= (int)sizeof(t->tmp)) {
        set_err(err, err_size, "%s: path too long", file);
        return -1;
    }
    if (lstat(t->path, &st) == 0) {
        if (!S_ISREG(st.st_mode)) {
            set_err(err, err_size, "%s exists and is not a plain file", t->path);
            return -1;
        }
    } else if (errno != ENOENT) {
        set_err(err, err_size, "cannot examine %s (%s)", t->path, strerror(errno));
        return -1;
    }
    probe = pc_out_open(t->tmp, err, err_size);
    if (probe == NULL) {
        return -1;
    }
    fclose(probe);
    if (unlink(t->tmp) != 0) {
        set_err(err, err_size, "cannot remove the probe file %s (%s)", t->tmp, strerror(errno));
        return -1;
    }
    return 0;
}

int pc_frametarget_write(const PcFrameTarget *t, const u16 *vram, const PcDisplayArea *a, char *err, size_t err_size) {
    static u8 rgb[PC_DISPLAY_RGB_MAX];
    size_t n = pc_display_rgb(vram, a, rgb, sizeof(rgb));
    FILE *f;
    int ok;

    if (n == 0 || a->w == 0 || a->h == 0) {
        set_err(err, err_size, "the display area %ux%u does not fit the picture buffer", a->w, a->h);
        return -1;
    }
    f = pc_out_open(t->tmp, err, err_size);
    if (f == NULL) {
        return -1;
    }
    ok = pc_png_write_rgb(f, rgb, a->w, a->h) == 0 && fflush(f) == 0 && ferror(f) == 0 && fsync(fileno(f)) == 0;
    if (fclose(f) != 0) {
        ok = 0;
    }
    if (!ok) {
        set_err(err, err_size, "writing %s failed", t->tmp);
        unlink(t->tmp);
        return -1;
    }
    if (rename(t->tmp, t->path) != 0) {
        set_err(err, err_size, "cannot rename %s to %s", t->tmp, t->path);
        unlink(t->tmp);
        return -1;
    }
    return 0;
}
