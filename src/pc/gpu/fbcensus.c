/* The framebuffer census: see fbcensus.h. Written from psx-spx (the GP0/GP1 word layouts) only; no game knowledge. */
#include "fbcensus.h"

#include "gpu_soft.h"
#include "ps1ptr.h"
#include "../path.h"

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef _WIN32
#include "outpath.h"
#endif

#if defined(__GLIBC__)
#include <execinfo.h>
static const char callers_mode[] = "backtrace";
#else
static const char callers_mode[] = "none";      /* no call chains: the tool reports each direct command as unnamed */
#endif

extern u8 g_arena_end[];

typedef struct {
    u16 x, y, w, h;     /* w == 0: no rectangle */
} Rect;

enum { C_TEX, C_TEXPAGE, C_CLUT, C_COPY, C_READ, C_UPLOAD, C_COUNT };
static const char *const class_name[C_COUNT] = {"TEX", "TEXPAGE", "CLUT", "COPY", "READ", "UPLOAD"};

/* what a case's area overlapped; the first that matches in this order */
enum { T_NONE, T_DISPLAY, T_DISPLAY_LAST, T_DRAWN, T_DRAWN_LAST, T_COUNT };
static const char *const target_name[T_COUNT] = {"none", "display", "display-last", "drawn", "drawn-last"};

typedef struct {
    /* the key */
    u8 cls, cmd, direct, target;
    u16 tpage, clut;
    Rect src, dst, hit;                 /* dst: a copy's destination only; hit: the picture rectangle that was overlapped */
    u32 page;                           /* an ordering-table packet's arena offset >> 12; 0xFFFFFFFF for a direct command */
    u32 ncallers;
    uintptr_t caller[FBCENSUS_CALLERS];
    /* the figures */
    u32 used;
    u32 off;                            /* the first packet's arena offset */
    u32 count, first_frame, last_frame, first_pass, last_pass;
    s32 stage;
} Row;

#define SLOTS (FBCENSUS_MAX_ROWS * 2u)
#define MAX_AREAS 16
#define MAX_SEEN 32

typedef struct {
    Rect r;
    u32 first_frame, last_frame;
} Seen;

static struct {
    int active;
    FbCensusContext ctx;
    Row *rows;                          /* SLOTS entries, open addressing */
    u32 nrows, dropped;
    u32 frame;
    u32 disp_x, disp_y, last_x, last_y; /* GP1(05h): now and before the last change */
    int have_last;
    Rect drawn[2][MAX_AREAS];           /* [0] this frame, [1] the last */
    u32 ndrawn[2];
    u32 area_over;                      /* drawn areas past MAX_AREAS in one frame: not kept (the tool reports it) */
    Seen displays[MAX_SEEN], areas[MAX_SEEN];
    u32 ndisplays, nareas, seen_over;
    u32 in_packet;                      /* words of the current ordering-table packet still to come */
    u32 packet_off;
    u32 commands, textured, uploads, copies, reads, fills;
    u8 stages[32];                      /* bit n: stage n was current at a GP1(05h) */
    int stage_unknown;
} c;

/* Where fbcensus_begin_dir's table goes. Apart from `c`, which every fbcensus_begin clears. */
static struct {
    int armed;              /* a table is to be written at exit */
    int dirfd;              /* the folder, opened when the census began: the table is made and renamed relative to it (-1 on Windows) */
    char dir[1024];         /* the folder as it was given (Windows' paths; the messages) */
    char leg[FBCENSUS_NAME_MAX + 1];
    char file[FBCENSUS_NAME_MAX + 16], tmp[FBCENSUS_NAME_MAX + 24];       /* <leg>.fbcensus.tsv and <leg>.fbcensus.tsv.tmp */
} out;

static int overlap(Rect a, Rect b) {
    return a.w != 0 && b.w != 0 && a.x < (u32)b.x + b.w && b.x < (u32)a.x + a.w && a.y < (u32)b.y + b.h && b.y < (u32)a.y + a.h;
}

static Rect rect(u32 x, u32 y, u32 w, u32 h) {
    Rect r;

    /* clipped to VRAM: a box past the right or bottom edge is cut there (the wrap is not followed; the tool's note says so) */
    if (x >= GPU_SOFT_VRAM_W || y >= GPU_SOFT_VRAM_H) {
        memset(&r, 0, sizeof(r));
        return r;
    }
    r.x = (u16)x;
    r.y = (u16)y;
    r.w = (u16)(x + w > GPU_SOFT_VRAM_W ? GPU_SOFT_VRAM_W - x : w);
    r.h = (u16)(y + h > GPU_SOFT_VRAM_H ? GPU_SOFT_VRAM_H - y : h);
    return r;
}

static int same(Rect a, Rect b) {
    return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

static void see(Seen *list, u32 *n, Rect r) {
    u32 i;

    if (r.w == 0) {
        return;
    }
    for (i = 0; i < *n; i++) {
        if (same(list[i].r, r)) {
            list[i].last_frame = c.frame;
            return;
        }
    }
    if (*n == MAX_SEEN) {
        c.seen_over++;
        return;
    }
    list[*n].r = r;
    list[*n].first_frame = list[*n].last_frame = c.frame;
    (*n)++;
}

static Rect display_rect(u32 x, u32 y) {
    static const u16 widths[4] = {256, 320, 512, 640};
    GpuSoftDisplay d;

    gpu_soft_display(&d);
    return rect(x, y, (d.mode & 0x40u) != 0 ? 368u : widths[d.mode & 3u], (d.mode & 0x24u) == 0x24u ? 480u : 240u);
}

/* `listed`: the area also goes to the summary list of the table's head (a drawing area or a fill; a copy's destination does not: the
 * copy is a row of its own, and a scrolling texture would fill the list with thousands of strips) */
static void add_drawn(Rect r, int listed) {
    u32 i;

    if (r.w == 0) {
        return;
    }
    for (i = 0; i < c.ndrawn[0]; i++) {
        if (same(c.drawn[0][i], r)) {
            return;
        }
    }
    if (listed) {
        see(c.areas, &c.nareas, r);
    }
    if (c.ndrawn[0] == MAX_AREAS) {
        c.area_over++;
        return;
    }
    c.drawn[0][c.ndrawn[0]++] = r;
}

/* the drawing area of GP0(E3h)/(E4h), both corners inside */
static Rect draw_area(void) {
    GpuSoftEnv e;
    u32 x1, y1, x2, y2;

    gpu_soft_env(&e);
    x1 = e.e[2] & 0x3FFu;
    y1 = (e.e[2] >> 10) & 0x1FFu;
    x2 = e.e[3] & 0x3FFu;
    y2 = (e.e[3] >> 10) & 0x1FFu;
    if (x2 < x1 || y2 < y1) {
        return rect(GPU_SOFT_VRAM_W, 0, 0, 0);
    }
    return rect(x1, y1, x2 - x1 + 1u, y2 - y1 + 1u);
}

/* which part of the picture `r` overlaps: the kind and the rectangle */
static u8 target_of(Rect r, Rect *hit) {
    u32 i;
    Rect d = display_rect(c.disp_x, c.disp_y);

    if (overlap(r, d)) {
        *hit = d;
        return T_DISPLAY;
    }
    if (c.have_last) {
        d = display_rect(c.last_x, c.last_y);
        if (overlap(r, d)) {
            *hit = d;
            return T_DISPLAY_LAST;
        }
    }
    for (i = 0; i < c.ndrawn[0]; i++) {
        if (overlap(r, c.drawn[0][i])) {
            *hit = c.drawn[0][i];
            return T_DRAWN;
        }
    }
    for (i = 0; i < c.ndrawn[1]; i++) {
        if (overlap(r, c.drawn[1][i])) {
            *hit = c.drawn[1][i];
            return T_DRAWN_LAST;
        }
    }
    memset(hit, 0, sizeof(*hit));
    return T_NONE;
}

static u32 hash_row(const Row *k) {
    const u8 *p = (const u8 *)k;
    size_t n = offsetof(Row, used);
    u32 h = 2166136261u;
    size_t i;

    for (i = 0; i < n; i++) {
        h = (h ^ p[i]) * 16777619u;
    }
    return h;
}

static void record(u8 cls, u8 cmd, Rect src, Rect dst, u16 tpage, u16 clut, u8 target, Rect hit) {
    Row k;
    Row *e;
    u32 h, n;
    u32 pass = c.ctx.pass != NULL ? c.ctx.pass() : 0;

    memset(&k, 0, sizeof(k));       /* the key is compared as bytes: padding and unused callers are zero */
    k.cls = cls;
    k.cmd = cmd;
    k.direct = c.in_packet == 0;
    k.target = target;
    k.tpage = tpage;
    k.clut = clut;
    k.src = src;
    k.dst = dst;
    k.hit = hit;
    k.page = 0xFFFFFFFFu;
    if (!k.direct) {
        /* a page-only overlap is the wide class: one row per page and target, wherever its packets lie */
        k.page = cls == C_TEXPAGE ? 0 : c.packet_off >> 12;
    } else {
#if defined(__GLIBC__)
        void *bt[FBCENSUS_CALLERS + 4];
        int got = backtrace(bt, FBCENSUS_CALLERS + 4);
        int i;

        /* the first frames are this file's and gpu_soft's own; the tool drops what it does not name as game code */
        for (i = 0; i < got && k.ncallers < FBCENSUS_CALLERS; i++) {
            k.caller[k.ncallers++] = (uintptr_t)bt[i];
        }
#endif
    }
    h = hash_row(&k) & (SLOTS - 1u);
    for (n = 0; n < SLOTS; n++, h = (h + 1u) & (SLOTS - 1u)) {
        e = &c.rows[h];
        if (!e->used) {
            if (c.nrows == FBCENSUS_MAX_ROWS) {
                c.dropped++;
                return;
            }
            memcpy(e, &k, sizeof(k));
            e->used = 1;
            e->off = k.direct ? 0xFFFFFFFFu : c.packet_off;
            e->first_frame = c.frame;
            e->first_pass = pass;
            e->stage = c.ctx.stage != NULL ? c.ctx.stage() : -1;
            c.nrows++;
            break;
        }
        if (memcmp(e, &k, offsetof(Row, used)) == 0) {
            break;
        }
    }
    if (n == SLOTS) {
        c.dropped++;
        return;
    }
    e->count++;
    e->last_frame = c.frame;
    e->last_pass = pass;
}

/* a textured primitive: `tpage` its texture page word, `clut` its palette word, the U/V box u0..u1, v0..v1 */
static void textured(u8 cmd, u32 tpage, u32 clut, u32 u0, u32 v0, u32 u1, u32 v1) {
    GpuSoftEnv e;
    u32 depth = (tpage >> 7) & 3u;
    u32 shift = depth == 0 ? 2u : depth == 1 ? 1u : 0u;     /* texels per VRAM word: 4, 2, 1 */
    u32 bx = (tpage & 0xFu) * 64u, by = ((tpage >> 4) & 1u) * 256u;
    Rect page = rect(bx, by, 256u >> shift, 256), box, hit, none;
    u8 t;

    memset(&none, 0, sizeof(none));
    c.textured++;
    gpu_soft_env(&e);
    if ((e.e[1] & 0xFFFFFu) != 0) {
        box = page;                 /* a texture window moves the texels inside the page: the whole page stands for them */
    } else {
        box = rect(bx + (u0 >> shift), by + v0, (u1 >> shift) - (u0 >> shift) + 1u, v1 - v0 + 1u);
    }
    t = target_of(box, &hit);
    if (t != T_NONE) {
        record(C_TEX, cmd, box, none, (u16)(tpage & 0x1FFu), 0, t, hit);
    } else {
        t = target_of(page, &hit);
        if (t != T_NONE) {
            record(C_TEXPAGE, cmd, page, none, (u16)(tpage & 0x1FFu), 0, t, hit);
        }
    }
    if (depth < 2) {
        Rect pal = rect((clut & 0x3Fu) * 16u, (clut >> 6) & 0x1FFu, depth == 0 ? 16u : 256u, 1);

        t = target_of(pal, &hit);
        if (t != T_NONE) {
            record(C_CLUT, cmd, pal, none, (u16)(tpage & 0x1FFu), (u16)(clut & 0x7FFFu), t, hit);
        }
    }
}

static u32 copy_w(u32 size_word) {
    return (((size_word & 0xFFFFu) - 1u) & 0x3FFu) + 1u;
}

static u32 copy_h(u32 size_word) {
    return (((size_word >> 16) - 1u) & 0x1FFu) + 1u;
}

static void command(const u32 *w, u32 n) {
    u8 cmd = (u8)(w[0] >> 24);
    Rect none, hit, hit2;
    u8 t;

    memset(&none, 0, sizeof(none));
    c.commands++;
    switch (cmd >> 5) {
    case 0:
        if (cmd == 0x02 && n >= 3) {
            c.fills++;
            /* psx-spx: the fill's x and width are rounded to 16 pixels */
            add_drawn(rect(w[1] & 0x3F0u, (w[1] >> 16) & 0x1FFu, ((w[2] & 0x3FFu) + 0xFu) & ~0xFu, (w[2] >> 16) & 0x1FFu), 1);
        }
        break;
    case 1:
        if ((cmd & 0x04u) != 0) {
            u32 stride = (cmd & 0x10u) != 0 ? 3u : 2u, verts = (cmd & 0x08u) != 0 ? 4u : 3u, k;
            u32 u0 = 255, v0 = 255, u1 = 0, v1 = 0;

            if (n < 2u + stride * (verts - 1u) + 1u) {
                break;
            }
            for (k = 0; k < verts; k++) {
                u32 uv = w[2u + stride * k];
                u32 u = uv & 0xFFu, v = (uv >> 8) & 0xFFu;

                u0 = u < u0 ? u : u0;
                u1 = u > u1 ? u : u1;
                v0 = v < v0 ? v : v0;
                v1 = v > v1 ? v : v1;
            }
            textured(cmd, w[2u + stride] >> 16, w[2] >> 16, u0, v0, u1, v1);
        }
        add_drawn(draw_area(), 1);
        break;
    case 2:
        add_drawn(draw_area(), 1);
        break;
    case 3:
        if ((cmd & 0x04u) != 0 && n >= 3) {
            static const u8 sizes[4] = {0, 1, 8, 16};
            u32 size = (cmd >> 3) & 3u;
            u32 rw = size != 0 ? sizes[size] : n >= 4 ? w[3] & 0x3FFu : 0;
            u32 rh = size != 0 ? sizes[size] : n >= 4 ? (w[3] >> 16) & 0x1FFu : 0;
            u32 u = w[2] & 0xFFu, v = (w[2] >> 8) & 0xFFu;
            GpuSoftEnv e;

            gpu_soft_env(&e);
            if (rw != 0 && rh != 0) {
                /* U and V wrap at 256 inside the page: a box that would cross is cut at 255 */
                textured(cmd, e.e[0] & 0x1FFu, w[2] >> 16, u, v, u + rw - 1u > 255u ? 255u : u + rw - 1u, v + rh - 1u > 255u ? 255u : v + rh - 1u);
            }
        }
        add_drawn(draw_area(), 1);
        break;
    case 4:
        if (n >= 4) {
            Rect src = rect(w[1] & 0x3FFu, (w[1] >> 16) & 0x1FFu, copy_w(w[3]), copy_h(w[3]));
            Rect dst = rect(w[2] & 0x3FFu, (w[2] >> 16) & 0x1FFu, copy_w(w[3]), copy_h(w[3]));

            c.copies++;
            t = target_of(src, &hit);
            if (t == T_NONE) {
                t = target_of(dst, &hit2);
                hit = hit2;
            }
            record(C_COPY, cmd, src, dst, 0, 0, t, hit);
            add_drawn(dst, 0);
        }
        break;
    case 5:
        if (n >= 3) {
            Rect r = rect(w[1] & 0x3FFu, (w[1] >> 16) & 0x1FFu, copy_w(w[2]), copy_h(w[2]));

            c.uploads++;
            t = target_of(r, &hit);
            if (t != T_NONE) {
                record(C_UPLOAD, cmd, r, none, 0, 0, t, hit);
            }
        }
        break;
    case 6:
        if (n >= 3) {
            Rect r = rect(w[1] & 0x3FFu, (w[1] >> 16) & 0x1FFu, copy_w(w[2]), copy_h(w[2]));

            c.reads++;
            t = target_of(r, &hit);
            record(C_READ, cmd, r, none, 0, 0, t, hit);
        }
        break;
    default:
        break;
    }
}

static void observe(int kind, const u32 *words, u32 count, void *user) {
    (void)user;
    switch (kind) {
    case GPU_SOFT_TAP_OT_PACKET:
        c.in_packet = count;
        c.packet_off = (const u8 *)words >= g_arena && (const u8 *)words < g_arena_end ? (u32)((const u8 *)words - g_arena) : 0xFFFFFFFEu;
        break;
    case GPU_SOFT_TAP_GP0_CMD:
        command(words, count);
        c.in_packet = c.in_packet > count ? c.in_packet - count : 0;
        break;
    case GPU_SOFT_TAP_GP0_DATA:
        c.in_packet = c.in_packet > count ? c.in_packet - count : 0;
        break;
    case GPU_SOFT_TAP_GP1:
        if (((words[0] >> 24) & 0x3Fu) == 0x05u) {
            u32 x = words[0] & 0x3FFu, y = (words[0] >> 10) & 0x1FFu;
            s32 stage = c.ctx.stage != NULL ? c.ctx.stage() : -1;

            if (x != c.disp_x || y != c.disp_y) {
                c.last_x = c.disp_x;
                c.last_y = c.disp_y;
                c.have_last = 1;
                c.disp_x = x;
                c.disp_y = y;
            }
            c.frame++;
            see(c.displays, &c.ndisplays, display_rect(x, y));
            memcpy(c.drawn[1], c.drawn[0], sizeof(c.drawn[0]));
            c.ndrawn[1] = c.ndrawn[0];
            c.ndrawn[0] = 0;
            if (stage >= 0 && stage < 256) {
                c.stages[stage >> 3] |= (u8)(1u << (stage & 7));
            } else {
                c.stage_unknown = 1;
            }
        }
        break;
    case GPU_SOFT_TAP_RESET:
        c.ndrawn[0] = c.ndrawn[1] = 0;
        c.disp_x = c.disp_y = 0;
        c.have_last = 0;
        c.in_packet = 0;
        break;
    default:
        break;
    }
}

int fbcensus_begin(const FbCensusContext *ctx, char *err, size_t err_size) {
    Row *rows = c.rows;

    if (c.active) {
        snprintf(err, err_size, "a framebuffer census is already live");
        return -1;
    }
    if (rows == NULL) {
        rows = malloc(SLOTS * sizeof(Row));
        if (rows == NULL) {
            snprintf(err, err_size, "no memory for the framebuffer census");
            return -1;
        }
    }
    memset(&c, 0, sizeof(c));
    memset(rows, 0, SLOTS * sizeof(Row));
    c.rows = rows;
    if (ctx != NULL) {
        c.ctx = *ctx;
    }
    c.active = 1;
    gpu_soft_set_observer(observe, NULL);
    return 0;
}

int fbcensus_active(void) {
    return c.active;
}

void fbcensus_end(void) {
    if (c.active) {
        gpu_soft_set_observer(NULL, NULL);
        c.active = 0;
    }
}

u32 fbcensus_rows(void) {
    return c.nrows;
}

u32 fbcensus_dropped(void) {
    return c.dropped;
}

static void put_rect(FILE *f, Rect r) {
    if (r.w == 0) {
        fprintf(f, "\t-");
    } else {
        fprintf(f, "\t%u,%u,%u,%u", (unsigned)r.x, (unsigned)r.y, (unsigned)r.w, (unsigned)r.h);
    }
}

static void put_seen(FILE *f, const char *what, const Seen *list, u32 n) {
    u32 i;

    for (i = 0; i < n; i++) {
        fprintf(f, "# %s %u,%u,%u,%u frames=%u..%u\n", what, (unsigned)list[i].r.x, (unsigned)list[i].r.y, (unsigned)list[i].r.w,
                (unsigned)list[i].r.h, (unsigned)list[i].first_frame, (unsigned)list[i].last_frame);
    }
}

int fbcensus_write(FILE *f, const char *leg) {
    u32 i, k, written = 0;
    int first = 1;

    fprintf(f, "# fbcensus 1 leg=%s frames=%u commands=%u textured=%u uploads=%u copies=%u reads=%u fills=%u rows=%u dropped=%u "
            "area_over=%u seen_over=%u stage_unknown=%d callers=%s stages=", leg != NULL && *leg != '\0' ? leg : "run", (unsigned)c.frame,
            (unsigned)c.commands, (unsigned)c.textured, (unsigned)c.uploads, (unsigned)c.copies, (unsigned)c.reads, (unsigned)c.fills,
            (unsigned)c.nrows, (unsigned)c.dropped, (unsigned)c.area_over, (unsigned)c.seen_over, c.stage_unknown, callers_mode);
    for (i = 0; i < 256; i++) {
        if ((c.stages[i >> 3] >> (i & 7)) & 1u) {
            fprintf(f, "%s%u", first ? "" : ",", (unsigned)i);
            first = 0;
        }
    }
    fprintf(f, "%s\n", first ? "-" : "");
    put_seen(f, "display", c.displays, c.ndisplays);
    put_seen(f, "area", c.areas, c.nareas);
    fprintf(f, "class\tcmd\tvia\tsrc\tdst\ttpage\tclut\ttarget\thit\tcount\tfirst_frame\tlast_frame\tfirst_pass\tlast_pass\tstage\tpacket\tcallers\n");
    for (i = 0; c.rows != NULL && i < SLOTS; i++) {
        const Row *e = &c.rows[i];

        if (!e->used) {
            continue;
        }
        fprintf(f, "%s\t%02X\t%s", class_name[e->cls], (unsigned)e->cmd, e->direct ? "direct" : "ot");
        put_rect(f, e->src);
        put_rect(f, e->dst);
        fprintf(f, "\t%03X\t%04X\t%s", (unsigned)e->tpage, (unsigned)e->clut, target_name[e->target]);
        put_rect(f, e->hit);
        fprintf(f, "\t%u\t%u\t%u\t%u\t%u\t%d\t", (unsigned)e->count, (unsigned)e->first_frame, (unsigned)e->last_frame,
                (unsigned)e->first_pass, (unsigned)e->last_pass, (int)e->stage);
        if (e->direct) {
            fprintf(f, "-\t");
        } else {
            fprintf(f, "%08X\t", (unsigned)e->off);
        }
        if (e->ncallers == 0) {
            fprintf(f, "-");
        }
        for (k = 0; k < e->ncallers; k++) {
            fprintf(f, "%s%llx", k != 0 ? "," : "", (unsigned long long)e->caller[k]);
        }
        fprintf(f, "\n");
        written++;
    }
    fprintf(f, "# end rows=%u\n", (unsigned)written);
    return ferror(f) || written != c.nrows ? -1 : 0;
}

/* 1 for a name Windows gives to a device whatever follows its first dot (NUL.txt is the device) */
static int device_name(const char *name) {
    static const char *const fixed[] = {"CON", "PRN", "AUX", "NUL"};
    size_t stem = strcspn(name, "."), i, k;

    while (stem != 0 && name[stem - 1] == ' ') {
        stem--;
    }
    for (i = 0; i < sizeof(fixed) / sizeof(fixed[0]); i++) {
        for (k = 0; k < 3 && (name[k] & ~0x20) == fixed[i][k]; k++) {
        }
        if (stem == 3 && k == 3) {
            return 1;
        }
    }
    return stem == 4 && name[3] >= '1' && name[3] <= '9' &&
           (((name[0] & ~0x20) == 'C' && (name[1] & ~0x20) == 'O' && (name[2] & ~0x20) == 'M') ||
            ((name[0] & ~0x20) == 'L' && (name[1] & ~0x20) == 'P' && (name[2] & ~0x20) == 'T'));
}

int fbcensus_leg_name(const char *leg, int windows, char *name, size_t size, char *err, size_t err_size) {
    const char *base = "run", *why = NULL, *p;
    size_t len;

    if (leg != NULL && *leg != '\0') {
        const char *sep = pc_path_last_separator(leg, windows);

        base = pc_path_basename(leg, sep);
        if (windows && sep == NULL && pc_path_drive(base)) {
            base += 2;          /* C:leg.press */
        }
    }
    len = strlen(base);
    if (len > 6 && strcmp(base + len - 6, ".press") == 0) {
        len -= 6;
    }
    if (len == 0) {
        why = "it has no file name";
    } else if ((len == 1 && base[0] == '.') || (len == 2 && base[0] == '.' && base[1] == '.')) {
        why = "its name is `.` or `..`";
    } else if (len > FBCENSUS_NAME_MAX || len >= size) {
        why = "its name is too long";
    }
    for (p = base; why == NULL && p < base + len; p++) {
        if (*p == '/' || *p == '\\' || *p == ':' || (unsigned char)*p < 0x20 || *p == 0x7F) {
            why = "its name holds path syntax (`/`, `\\`, `:`) or a control character";
        }
    }
    if (why == NULL) {
        memcpy(name, base, len);
        name[len] = '\0';
        if (!windows || !device_name(name)) {
            return 0;
        }
        why = "its name is a device's";
    }
    if (size != 0) {
        name[0] = '\0';
    }
    snprintf(err, err_size, "the framebuffer census cannot name its table after the press file: %s", why);
    return -1;
}

/* The three steps of the writer, each on names inside the folder only. POSIX: relative to the folder's descriptor, so a folder
 * renamed or replaced by a link after the start changes nothing. Windows has no such calls: the project's checked paths
 * (pc_win_open refuses a reparse point; outpath.c's rules for a destination). */

/* 0 when the table's final name is free or a plain file with a single link (the only thing the rename may replace) */
static int final_plain(char *why, size_t size) {
#ifdef _WIN32
    char path[sizeof(out.dir) + sizeof(out.file) + 2];
    PcOutState state;

    if (pc_out_join(path, sizeof(path), out.dir, out.file) != 0) {
        snprintf(why, size, "path too long");
        return -1;
    }
    return pc_out_final_state(path, &state, why, size);
#else
    struct stat st;

    if (fstatat(out.dirfd, out.file, &st, AT_SYMLINK_NOFOLLOW) != 0) {
        if (errno == ENOENT) {
            return 0;
        }
        snprintf(why, size, "cannot examine %s (%s)", out.file, strerror(errno));
        return -1;
    }
    if (!S_ISREG(st.st_mode) || st.st_nlink != 1) {
        snprintf(why, size, "%s exists and is not a plain file with a single link", out.file);
        return -1;
    }
    return 0;
#endif
}

/* The temporary file: created here or not at all (an existing name of any kind, a link included, is left as it is) */
static int tmp_create(void) {
#ifdef _WIN32
    char path[sizeof(out.dir) + sizeof(out.tmp) + 2];

    if (pc_out_join(path, sizeof(path), out.dir, out.tmp) != 0) {
        errno = ENAMETOOLONG;
        return -1;
    }
    return pc_win_open(path, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0644);
#else
    return openat(out.dirfd, out.tmp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0644);
#endif
}

/* publish != 0: the temporary file takes the final name; else it is removed (only ever the file tmp_create made) */
static int tmp_finish(int publish) {
#ifdef _WIN32
    char tmp[sizeof(out.dir) + sizeof(out.tmp) + 2], path[sizeof(out.dir) + sizeof(out.file) + 2];

    if (pc_out_join(tmp, sizeof(tmp), out.dir, out.tmp) != 0 || pc_out_join(path, sizeof(path), out.dir, out.file) != 0) {
        return -1;
    }
    return publish ? rename(tmp, path) : unlink(tmp);
#else
    return publish ? renameat(out.dirfd, out.tmp, out.dirfd, out.file) : unlinkat(out.dirfd, out.tmp, 0);
#endif
}

static void write_at_exit(void) {
    FILE *f;
    int bad, fd;
    char why[768];

    if (!out.armed) {
        return;
    }
    out.armed = 0;
    fbcensus_end();
    bad = final_plain(why, sizeof(why));
    if (!bad) {
        fd = tmp_create();
        f = fd >= 0 ? fdopen(fd, "w") : NULL;
        if (fd < 0) {
            snprintf(why, sizeof(why), "cannot create the temporary file %s (%s); when it exists, another run is writing this table or "
                     "left it: it is not touched", out.tmp, strerror(errno));
        } else if (f == NULL) {
            snprintf(why, sizeof(why), "cannot write %s (%s)", out.tmp, strerror(errno));
            close(fd);
        } else {
            bad = fbcensus_write(f, out.leg);
            bad = (fflush(f) != 0) || bad;
            bad = (fclose(f) != 0) || bad;
            if (bad) {
                snprintf(why, sizeof(why), "the write of %s failed", out.tmp);
            } else if (final_plain(why, sizeof(why)) == 0) {
                if (tmp_finish(1) == 0) {
                    return;
                }
                snprintf(why, sizeof(why), "cannot rename %s to %s (%s)", out.tmp, out.file, strerror(errno));
            }
        }
        if (fd >= 0) {
            tmp_finish(0);      /* ours: tmp_create made it just now */
        }
    }
    fprintf(stderr, "pc_game: fbcensus: no table %s in %s: %s\n", out.file, out.dir, why);
}

/* fbcensus_begin_dir once the table has its name */
static int begin_named(const char *dir, const char *name, const FbCensusContext *ctx, char *err, size_t err_size) {
    static int registered;
    struct stat st;
    int dirfd = -1;

    if (dir == NULL || *dir == '\0' || strlen(dir) >= sizeof(out.dir)) {
        snprintf(err, err_size, "the framebuffer census needs a folder (a path of at most %u characters)", (unsigned)sizeof(out.dir) - 1u);
        return -1;
    }
#ifndef _WIN32
    dirfd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dirfd < 0 || fstat(dirfd, &st) != 0) {
#else
    if (stat(dir, &st) != 0 || !S_ISDIR(st.st_mode)) {
#endif
        snprintf(err, err_size, "the framebuffer census cannot open its folder (%s): %.200s", strerror(errno), dir);
        if (dirfd >= 0) {
            close(dirfd);
        }
        return -1;
    }
    if (fbcensus_begin(ctx, err, err_size) != 0) {
        if (dirfd >= 0) {
            close(dirfd);
        }
        return -1;
    }
    if (!registered) {
        if (atexit(write_at_exit) != 0) {
            fbcensus_end();
            if (dirfd >= 0) {
                close(dirfd);
            }
            snprintf(err, err_size, "the framebuffer census could not register its writer");
            return -1;
        }
        registered = 1;
    }
    if (out.armed && out.dirfd >= 0) {
        close(out.dirfd);       /* an earlier census that was ended by hand: this one's table replaces its plan */
    }
    out.dirfd = dirfd;
    snprintf(out.dir, sizeof(out.dir), "%s", dir);
    snprintf(out.leg, sizeof(out.leg), "%s", name);
    snprintf(out.file, sizeof(out.file), "%s.fbcensus.tsv", name);
    snprintf(out.tmp, sizeof(out.tmp), "%s.tmp", out.file);
    out.armed = 1;
    return 0;
}

int fbcensus_begin_dir(const char *dir, const char *leg, const FbCensusContext *ctx, char *err, size_t err_size) {
    char name[FBCENSUS_NAME_MAX + 1];       /* the bound out.leg, out.file and out.tmp are sized for */

    if (fbcensus_leg_name(leg, PC_WINDOWS_PATHS, name, sizeof(name), err, err_size) != 0) {
        return -1;
    }
    return begin_named(dir, name, ctx, err, err_size);
}
