/* The class census: see classcensus.h. Written from psx-spx (the GP0 word layouts and the three settings) only; it shares no
 * rule with the renderer switch (gpu_select.c), whose comparison its tables choose the scenes for. */
#include "classcensus.h"

#include "fbcensus.h"
#include "gpu_soft.h"
#include "../path.h"

#include <stdlib.h>
#include <string.h>

/* CLASSCENSUS_NO_WRITER: as FBCENSUS_NO_WRITER (fbcensus.c): the Windows build opens, links and removes nothing. */
#if defined(_WIN32) && !defined(CLASSCENSUS_NO_WRITER)
#define CLASSCENSUS_NO_WRITER 1
#endif
#ifndef CLASSCENSUS_NO_WRITER
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

static const char *const names[CC_COUNT] = {
    "polygon", "rectangle", "fill", "upload", "line", "polyline", "copy", "read", "dither-polygon", "dither-line",
    "window-polygon", "window-rectangle", "semi-0", "semi-1", "semi-2", "semi-3", "mask-set", "mask-check", "button-cell",
    "line-inside",
};

typedef struct {
    u32 count, first_pass, last_pass, first_frame, first_cmd;
} Kind;

static struct {
    int active;
    u32 (*pass)(void);
    u32 heard;          /* GP0 commands the tap got */
    u32 frames;         /* GP1(05h) words the tap got */
    GpuSoftStats at_begin, at_end;
    Kind kind[CC_COUNT];
} c;

const char *classcensus_name(int kind) {
    return kind >= 0 && kind < CC_COUNT ? names[kind] : NULL;
}

u32 classcensus_kinds(u32 word0, u32 tpage_word, const u32 *env) {
    u32 cmd = word0 >> 24;
    u32 group = cmd >> 5;
    u32 draw_mode = env[0], window = env[1] & 0xFFFFFu, mask = env[5] & 3u;
    u32 kinds = 0;
    u32 textured, semi, mode;

    if (cmd == 0x02) {
        return 1u << CC_FILL;
    }
    if (group < 1 || group > 6) {
        return 0;
    }
    if (group == 4 || group == 5 || group == 6) {
        kinds |= 1u << (group == 4 ? CC_COPY : group == 5 ? CC_UPLOAD : CC_READ);
        if (group != 6) {
            kinds |= (mask & 1u) ? 1u << CC_MASK_SET : 0u;
            kinds |= (mask & 2u) ? 1u << CC_MASK_CHECK : 0u;
        }
        return kinds;
    }
    textured = group != 2 && (cmd & 0x04u) != 0;
    semi = (cmd & 0x02u) != 0;
    mode = (draw_mode >> 5) & 3u;
    if (group == 1) {
        kinds |= 1u << CC_POLYGON;
        if ((draw_mode & 0x200u) != 0 && ((cmd & 0x10u) != 0 || (textured && (cmd & 0x01u) == 0))) {
            kinds |= 1u << CC_DITHER_POLYGON;
        }
        if (textured) {
            mode = (tpage_word >> 21) & 3u;         /* its own texture page: bits 5-6 of the upper half */
            kinds |= window != 0 ? 1u << CC_WINDOW_POLYGON : 0u;
        }
    } else if (group == 2) {
        kinds |= 1u << ((cmd & 0x08u) ? CC_POLYLINE : CC_LINE);
        kinds |= (draw_mode & 0x200u) ? 1u << CC_DITHER_LINE : 0u;
    } else {
        kinds |= 1u << CC_RECTANGLE;
        kinds |= textured && window != 0 ? 1u << CC_WINDOW_RECTANGLE : 0u;
    }
    kinds |= semi ? 1u << (CC_SEMI_0 + mode) : 0u;
    kinds |= (mask & 1u) ? 1u << CC_MASK_SET : 0u;
    kinds |= (mask & 2u) ? 1u << CC_MASK_CHECK : 0u;
    return kinds;
}

static void tap(int what, const u32 *words, u32 count, void *user) {
    GpuSoftEnv env;
    u32 cmd, kinds, pass, tpage = 0;
    int k;

    (void)user;
    if (what == GPU_SOFT_TAP_GP1) {
        c.frames += count == 1 && ((words[0] >> 24) & 0x3Fu) == 0x05;
        return;
    }
    if (what != GPU_SOFT_TAP_GP0_CMD || count == 0) {
        return;
    }
    c.heard++;
    cmd = words[0] >> 24;
    if ((cmd >> 5) == 1 && (cmd & 0x04u) != 0) {    /* a textured polygon: the page is in the second vertex's U/V word */
        u32 at = 4u + ((cmd >> 4) & 1u);

        tpage = at < count ? words[at] : 0;
    }
    gpu_soft_env(&env);
    kinds = classcensus_kinds(words[0], tpage, env.e) | (classcensus_button_cell(words, count, env.e) ? 1u << CC_BUTTON_CELL : 0u) |
            (classcensus_line_inside(words, count, env.e) ? 1u << CC_LINE_INSIDE : 0u);
    if (kinds == 0) {
        return;
    }
    pass = c.pass != NULL ? c.pass() : 0;
    for (k = 0; k < CC_COUNT; k++) {
        if (kinds & (1u << k)) {
            Kind *r = &c.kind[k];

            if (r->count++ == 0) {
                r->first_pass = pass;
                r->first_frame = c.frames;
                r->first_cmd = cmd;
            }
            r->last_pass = pass;
        }
    }
}

int classcensus_begin(u32 (*pass)(void), char *err, size_t err_size) {
    if (c.active) {
        snprintf(err, err_size, "a class census is already running");
        return -1;
    }
    memset(&c, 0, sizeof(c));
    c.pass = pass;
    gpu_soft_stats(&c.at_begin);
    c.active = 1;
    gpu_soft_set_tap(tap, NULL);
    return 0;
}

int classcensus_active(void) {
    return c.active;
}

void classcensus_end(void) {
    if (c.active) {
        gpu_soft_set_tap(NULL, NULL);
        gpu_soft_stats(&c.at_end);
        c.active = 0;
    }
}

int classcensus_write(FILE *f, const char *leg) {
    const GpuSoftStats *a = &c.at_begin, *b = &c.at_end;
    GpuSoftStats now;
    int k;

    if (c.active) {
        gpu_soft_stats(&now);
        b = &now;
    }
    fprintf(f, "# classcensus 2 leg=%s passes=%u heard=%u gpu=%u frames=%u gpu_polygons=%u gpu_lines=%u gpu_rects=%u gpu_fills=%u "
            "gpu_transfers=%u run=%s\n", leg != NULL && *leg != '\0' ? leg : "run", c.pass != NULL ? c.pass() : 0, c.heard,
            b->commands - a->commands, c.frames, b->polygons - a->polygons, b->lines - a->lines, b->rects - a->rects,
            b->fills - a->fills, b->transfers - a->transfers, fbcensus_run_mark());
    for (k = 0; k < CC_COUNT; k++) {
        const Kind *r = &c.kind[k];

        if (r->count != 0) {
            fprintf(f, "%s %u %u %u %u %02X\n", names[k], r->count, r->first_pass, r->last_pass, r->first_frame, r->first_cmd);
        } else {
            fprintf(f, "%s 0 - - - -\n", names[k]);
        }
    }
    fprintf(f, "# end rows=%d\n", CC_COUNT);
    return ferror(f) ? -1 : 0;
}

int classcensus_button_cell(const u32 *words, u32 count, const u32 *env) {
    u32 cmd = words[0] >> 24;
    u32 size = (cmd >> 3) & 3u;
    u32 u, v, w, h;

    if ((cmd >> 5) != 3 || (cmd & 0x04u) == 0 || count < (size == 0 ? 4u : 3u)) {
        return 0;
    }
    if ((env[0] & 0x1Fu) != 0x1Fu) {            /* the page at VRAM x 960 (15 * 64), y 256 */
        return 0;
    }
    u = words[2] & 0xFFu;
    v = (words[2] >> 8) & 0xFFu;
    w = size == 0 ? words[3] & 0x3FFu : size == 1 ? 1u : size == 2 ? 8u : 16u;
    h = size == 0 ? (words[3] >> 16) & 0x1FFu : w;
    /* the eight cells: texel columns 0-95, rows 48-59 */
    return w != 0 && h != 0 && u < 96u && v < 60u && v + h > 48u;
}

/* 11 signed bits */
static s32 s11(u32 v) {
    return (s32)(v & 0x7FFu) - (s32)((v & 0x400u) << 1);
}

/* a vertex coordinate with the drawing offset: the sum wrapped to 11 signed bits */
static s32 sum11(s32 a, s32 b) {
    return s11((u32)(a + b));
}

int classcensus_line_inside(const u32 *words, u32 count, const u32 *env) {
    u32 cmd = words[0] >> 24;
    u32 shaded = (cmd >> 4) & 1u, poly = (cmd >> 3) & 1u;
    s32 off_x = s11(env[4]), off_y = s11(env[4] >> 11);
    s32 ax1 = (s32)(env[2] & 0x3FFu), ay1 = (s32)((env[2] >> 10) & 0x3FFu);
    s32 ax2 = (s32)(env[3] & 0x3FFu), ay2 = (s32)((env[3] >> 10) & 0x3FFu);
    s32 px = 0, py = 0;
    u32 i = 1, have = 0;

    if ((cmd >> 5) != 2) {
        return 0;
    }
    while (i < count) {
        s32 x, y;

        /* a polyline ends at the word 5xxx5xxxh where its next vertex would begin (the colour's place in a shaded one) */
        if (poly && have >= 2 && (words[i] & 0xF000F000u) == 0x50005000u) {
            break;
        }
        if (shaded && have != 0) {      /* the colour of this vertex; the first one's is in the command word */
            if (++i >= count) {
                break;
            }
        }
        x = s11(words[i]);
        y = s11(words[i] >> 16);
        i++;
        if (have != 0) {
            s32 dx = x > px ? x - px : px - x, dy = y > py ? y - py : py - y;
            s32 x0 = sum11(px, off_x), y0 = sum11(py, off_y), x1 = sum11(x, off_x), y1 = sum11(y, off_y);
            s32 lo_x = x0 < x1 ? x0 : x1, hi_x = x0 < x1 ? x1 : x0, lo_y = y0 < y1 ? y0 : y1, hi_y = y0 < y1 ? y1 : y0;

            if (dx <= 1023 && dy <= 511 && hi_x >= ax1 && lo_x <= ax2 && hi_y >= ay1 && lo_y <= ay2) {
                return 1;
            }
        }
        px = x;
        py = y;
        have++;
        if (!poly && have == 2) {
            break;
        }
    }
    return 0;
}

#ifdef CLASSCENSUS_NO_WRITER

int classcensus_begin_dir(const char *dir, const char *leg, u32 (*pass)(void), char *err, size_t err_size) {
    (void)leg;
    (void)pass;
    (void)err;
    (void)err_size;
    if (dir != NULL && *dir != '\0') {
        fprintf(stderr, "pc_game: classcensus: the class census is not in the Windows build\n");
    }
    return 0;
}

#else

static struct {
    int armed, dirfd;
    char dir[512];
    char leg[FBCENSUS_NAME_MAX + 1];
    char file[FBCENSUS_NAME_MAX + 32];
    char tmp[FBCENSUS_NAME_MAX + 40];
} out = {0, -1, "", "", "", ""};

static void write_at_exit(void) {
    char why[768];
    FILE *f;
    int fd, bad;

    if (!out.armed) {
        return;
    }
    out.armed = 0;
    classcensus_end();
    /* created here or not at all: an existing name of any kind, a link included, is left as it is */
    fd = openat(out.dirfd, out.tmp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0644);
    if (fd < 0) {
        snprintf(why, sizeof(why), "cannot create the temporary file %s (%s); when it exists, another run is writing this table or "
                 "left it: it is not touched", out.tmp, strerror(errno));
    } else {
        f = fdopen(fd, "w");
        if (f == NULL) {
            snprintf(why, sizeof(why), "cannot write %s (%s)", out.tmp, strerror(errno));
            close(fd);
        } else {
            bad = classcensus_write(f, out.leg);
            bad = (fflush(f) != 0) || bad;
            bad = (fclose(f) != 0) || bad;
            if (bad) {
                snprintf(why, sizeof(why), "the write of %s failed", out.tmp);
            } else if (linkat(out.dirfd, out.tmp, out.dirfd, out.file, 0) != 0) {  /* a second name: fails when the name is taken */
                snprintf(why, sizeof(why), "%s cannot take its name (%s); a table of that name is left as it is", out.file,
                         strerror(errno));
            } else {
                (void)unlinkat(out.dirfd, out.tmp, 0);
                return;
            }
        }
        (void)unlinkat(out.dirfd, out.tmp, 0);      /* ours: created just now */
    }
    fprintf(stderr, "pc_game: classcensus: no table %s in %s: %s\n", out.file, out.dir, why);
}

int classcensus_begin_dir(const char *dir, const char *leg, u32 (*pass)(void), char *err, size_t err_size) {
    static int registered;
    char name[FBCENSUS_NAME_MAX + 1];
    int dirfd;

    if (dir == NULL || *dir == '\0') {
        return 0;
    }
    if (strlen(dir) >= sizeof(out.dir)) {
        snprintf(err, err_size, "the class census needs a folder (a path of at most %u characters)", (unsigned)sizeof(out.dir) - 1u);
        return -1;
    }
    if (fbcensus_leg_name(leg, PC_WINDOWS_PATHS, name, sizeof(name), err, err_size) != 0) {
        return -1;
    }
    dirfd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dirfd < 0) {
        snprintf(err, err_size, "the class census cannot open its folder (%s): %.200s", strerror(errno), dir);
        return -1;
    }
    if (classcensus_begin(pass, err, err_size) != 0) {
        close(dirfd);
        return -1;
    }
    if (!registered) {
        if (atexit(write_at_exit) != 0) {
            classcensus_end();
            close(dirfd);
            snprintf(err, err_size, "the class census could not register its writer");
            return -1;
        }
        registered = 1;
    }
    if (out.dirfd >= 0) {
        close(out.dirfd);
    }
    out.dirfd = dirfd;
    snprintf(out.dir, sizeof(out.dir), "%s", dir);
    snprintf(out.leg, sizeof(out.leg), "%s", name);
    snprintf(out.file, sizeof(out.file), "%s.classcensus.txt", name);
    snprintf(out.tmp, sizeof(out.tmp), "%s.tmp", out.file);
    out.armed = 1;
    return 0;
}

#endif /* CLASSCENSUS_NO_WRITER */
