/* The sink switch (gpu_select.h; docs/design-2.0/renderer-plan.md, row V8, "The sink switch").
 *
 * In GPU_SELECT_SOFT, the default, each call below is one call of the software GPU and returns: nothing of this file's own state
 * is read or written on that path but the mode itself.
 *
 * ONE STATE. In every mode the software GPU gets every GP0 call, every GP1 word and every GPUREAD, whole and in the game's own
 * calls; in GPU_SELECT_VULKAN with its drawing off (gpu_soft_set_drawing). So the GPU's state between two commands (the drawing
 * environment with a textured polygon's own page, a transfer half sent or half read, the latch, the IRQ flag, the display state,
 * the counters) is the software GPU's at every word, kept by its own decoder, and this file holds no copy of it: where the
 * decoder below needs the environment or a transfer's place it asks the software GPU before the call and follows the call's
 * commands from there (env_step, the `up` of vk_feed). A change of mode therefore moves pixels only. What this file does hold is
 * pixels on their way: the data words of an upload that is not complete (up_words) and, in GPU_SELECT_VULKAN, the journal: the
 * input since the picture was last read back, which the software GPU draws over that picture if the Vulkan GPU fails.
 *
 * The command lengths are gpu_soft_gp0's (psx-spx). Coordinates are PS1 pixels: the Vulkan GPU runs at scale 1 here (plan row V9
 * brings the scale into play). */
#include "gpu_select.h"

#include <stdlib.h>
#include <string.h>

#include "gpu_classic.h"
#include "gpu_soft.h"
#include "vk/framelist.h"
#include "vk/vk_backend.h"

#define VW 1024u
#define VH 512u
#define VRAM_PIXELS (VW * VH)

/* the tolerance of renderer-plan.md, "Tolerance" (the TOL_* numbers of src/pc/gpuvk/vkcmp.c) */
#define TOL_GOURAUD_PERMILLE 15u
#define TOL_TEXTURED_PERMILLE 30u
#define TOL_SLACK_PIXELS 8u

/* what a GP0 code is judged as */
enum { KIND_NONE, KIND_EXACT, KIND_GOURAUD, KIND_TEXTURED };

/* where a command is counted: drawn as the PS1 does, or one of the gaps the plan's rows V4 to V6 close */
enum { SCOPE_IN, SCOPE_DITHER, SCOPE_WINDOW, SCOPE_LINES, SCOPE_COUNT };

static const char *const scope_name[SCOPE_COUNT] = {"", " under dithering (V4)", " under a texture window (V5)", " (lines: V6)"};

typedef struct {
    u32 commands;       /* seen */
    u32 compared;       /* calls of this class that were compared */
    u32 with_diff;
    u32 touched;        /* pixels the software GPU changed (the whole rectangle for a fill, an upload and a copy) */
    u32 differing;
    u32 far;            /* Gouraud classes: a differing pixel more than one 5-bit step away or with another mask bit */
    u32 step;           /* largest channel difference in 5-bit steps */
} Row;

typedef struct {
    u32 x, y, w, h;     /* inside VRAM, w and h > 0 */
} Box;

static struct {
    GpuSelectMode mode;
    int vk_started;
    int installed;          /* gpu_select_install was called */
    int reported;           /* the exit report is registered */
    u32 every;
    int comparing;          /* shadow mode: this frame is compared */
    int first_named;        /* the first difference was printed */
    u32 xfer_left;          /* shadow mode: data words the Vulkan GPU's own GP0(A0h) upload still waits for (0: it has none) */
    Box xfer_box;
    int up_live;            /* up_words holds the words [up_first, up_end) of the upload the software GPU waits in */
    u32 up_first, up_end;
    int mirror_fresh;       /* GPU_SELECT_VULKAN: `mirror` is the Vulkan VRAM as it is now */
    u32 j_used;             /* words of `journal` */
    int j_big;              /* a call did not fit the journal: the picture is read back right after it */
    int fl_on;              /* the frame lists are kept (vk/framelist.h; gpu_select_framelist) */
    u32 fl_every;           /* not 0: every fl_every-th list is drawn again at its flip and compared with the direct run */
    const u32 *fl_source;   /* the words of the ordering-table packet the call in hand came in, or NULL */
    u32 fl_flips;           /* flips met since the keeping began */
    int fl_have;            /* fl_begin holds the VRAM the current list began on */
    GpuSelectListCheck fl;
    GpuSelectPolygonFn watch_fn;    /* gpu_select_watch_polygons: NULL (the default), nobody is told */
    void *watch_user;
    const u32 *watch_source;        /* the words of the ordering-table packet the call in hand came in, or NULL (a libgpu call) */
    int watch_live;                 /* the call in hand is the game's input (not a frame list drawn again) */
    GpuSelectStats stats;
    Row rows[256][SCOPE_COUNT];
} s;

static u16 mirror[VRAM_PIXELS];         /* GPU_SELECT_VULKAN: the picture's copy of the Vulkan VRAM, as of the journal's start */
static u16 buf_a[VRAM_PIXELS];          /* readbacks */
static u16 buf_b[VRAM_PIXELS];          /* the software VRAM before a compared call */
static u32 up_store[2][VRAM_PIXELS / 2];
static u32 *up_words = up_store[0];     /* an upload's data words at their own place: word i holds the pixels 2i and 2i + 1 (the
                                         * second store: a frame list drawn again while an upload waits, gpu_select_framelist_check) */
static u16 fl_begin[VRAM_PIXELS];       /* the frame-list check: the VRAM when the current list began, and when it ended */
static u16 fl_end[VRAM_PIXELS];

/* The journal (GPU_SELECT_VULKAN): every GP0 call and GP1 word since `mirror` was last read back, in order, each behind a head
 * word (the count; JOURNAL_GP1 set for a GP1 word), and the software GPU's state at that moment. A full journal reads the picture
 * back and starts again, so it never loses input. */
#define JOURNAL_WORDS (1u << 22)
#define JOURNAL_GP1 (1u << 31)
static u32 journal[JOURNAL_WORDS];
static GpuSoftState journal_state;

static void install_sink(void);

/* ---- the decoder ---------------------------------------------------------------------------------------------------------- */

static s32 sext11(u32 v) {
    return (s32)((v & 0x7FFu) ^ 0x400u) - 0x400;
}

static u32 xfer_w(u32 size_word) {
    return (((size_word & 0xFFFFu) - 1u) & 0x3FFu) + 1u;
}

static u32 xfer_h(u32 size_word) {
    return (((size_word >> 16) - 1u) & 0x1FFu) + 1u;
}

/* the software GPU's drawing environment, now */
static void env_now(u32 *env) {
    GpuSoftEnv e;

    gpu_soft_env(&e);
    memcpy(env, e.e, sizeof(e.e));
}

/* `env` after the whole command at w[0], as gpu_soft.c changes it: GP0(E1h..E6h) (exec_env), and a textured polygon's own
 * texture-page attribute, the upper half of its second vertex's U/V word, into the draw mode's bits 0-8 and 11 (exec_polygon) */
static void env_step(u32 *env, const u32 *w) {
    u32 cmd = w[0] >> 24;

    if (cmd >= 0xE1 && cmd <= 0xE6) {
        env[cmd - 0xE1] = w[0];
    } else if ((cmd >> 5) == 1 && (cmd & 0x04u) != 0) {
        u32 tpage = w[4 + ((cmd >> 4) & 1u)] >> 16;

        env[0] = (env[0] & ~0x9FFu) | (tpage & 0x9FFu);
    }
}

/* the data words the upload `up` still waits for */
static u32 up_left(const GpuSoftXfer *up) {
    return up->active ? (up->w * up->h - up->idx + 1u) / 2u : 0u;
}

/* the words of the command at w[0], or 0 when it runs past `avail` */
static u32 command_words(const u32 *w, u32 avail) {
    u32 cmd = w[0] >> 24;
    u32 need;

    switch (cmd >> 5) {
    case 0:
        need = cmd == 0x02 ? 3u : 1u;
        break;
    case 1: {
        u32 nv = (cmd & 0x08u) ? 4u : 3u;
        u32 tex = (cmd >> 2) & 1u;
        u32 shaded = (cmd >> 4) & 1u;

        need = 1 + nv * (1 + tex) + (nv - 1) * shaded;
        break;
    }
    case 2:
        if (cmd & 0x08u) {
            u32 step = (cmd & 0x10u) ? 2u : 1u;
            u32 idx = step == 2 ? 4u : 3u;

            for (;;) {
                if (idx >= avail) {
                    return 0;
                }
                if ((w[idx] & 0xF000F000u) == 0x50005000u) {
                    break;
                }
                idx += step;
            }
            need = idx + 1;
        } else {
            need = (cmd & 0x10u) ? 4u : 3u;
        }
        break;
    case 3:
        need = 2 + ((cmd >> 2) & 1u) + (((cmd >> 3) & 3u) == 0 ? 1u : 0u);
        break;
    case 4:
        need = 4;
        break;
    case 5:
    case 6:
        need = 3;
        break;
    default:
        need = 1;
        break;
    }
    return need <= avail ? need : 0;
}

static int kind_of(u32 cmd) {
    switch (cmd >> 5) {
    case 0:
        return cmd == 0x02 ? KIND_EXACT : KIND_NONE;
    case 1:
        return (cmd & 0x04u) ? KIND_TEXTURED : (cmd & 0x10u) ? KIND_GOURAUD : KIND_EXACT;
    case 2:     /* lines: never in scope today */
    case 3:
    case 4:
    case 5:
        return KIND_EXACT;
    default:
        return KIND_NONE;
    }
}

/* The gap a drawing command falls into under the environment `env` (SCOPE_IN: none). This is the list of what the Vulkan GPU does
 * not yet draw as the PS1 does: when a plan row lands (V4 dithering, V5 the texture window, V6 lines) its case goes from here. */
static int scope_of(u32 cmd, const u32 *env) {
    u32 group = cmd >> 5;
    u32 textured = (group == 1 || group == 3) && (cmd & 0x04u) != 0;

    if (group == 2) {
        return SCOPE_LINES;
    }
    if (textured && (env[1] & 0xFFFFFu) != 0) {
        return SCOPE_WINDOW;
    }
    if (group == 1 && (env[0] & 0x200u) != 0 && ((cmd & 0x10u) != 0 || (textured && (cmd & 0x01u) == 0))) {
        return SCOPE_DITHER;
    }
    return SCOPE_IN;
}

static const char *class_name(u32 cmd) {
    static char text[96];
    u32 group = cmd >> 5;

    if (cmd == 0x02) {
        return "fill";
    }
    if (group == 4) {
        return "VRAM-to-VRAM copy";
    }
    if (group == 5) {
        return "upload";
    }
    if (group == 1) {
        snprintf(text, sizeof(text), "%s, %s%s%s", (cmd & 0x08u) ? "quad" : "triangle", (cmd & 0x10u) ? "Gouraud" : "flat",
                 (cmd & 0x04u) ? ((cmd & 0x01u) ? ", raw texture" : ", texture") : "", (cmd & 0x02u) ? ", semi-transparent" : "");
    } else if (group == 2) {
        snprintf(text, sizeof(text), "%s, %s%s", (cmd & 0x08u) ? "polyline" : "line", (cmd & 0x10u) ? "Gouraud" : "flat",
                 (cmd & 0x02u) ? ", semi-transparent" : "");
    } else if (group == 3) {
        snprintf(text, sizeof(text), "rectangle%s%s", (cmd & 0x04u) ? ((cmd & 0x01u) ? ", raw texture" : ", texture") : "",
                 (cmd & 0x02u) ? ", semi-transparent" : "");
    } else {
        snprintf(text, sizeof(text), "command");
    }
    return text;
}

/* A box that may be anything; `full` set when it cannot be said simply (a wrap at a VRAM edge). */
typedef struct {
    s32 x0, y0, x1, y1;     /* x1, y1 exclusive; empty when x0 >= x1 or y0 >= y1 */
    int full;
} Span;

static void span_add(Span *u, const Span *a) {
    if (a->full) {
        u->full = 1;
        return;
    }
    if (a->x0 >= a->x1 || a->y0 >= a->y1) {
        return;
    }
    if (u->x0 >= u->x1 || u->y0 >= u->y1) {
        u->x0 = a->x0;
        u->y0 = a->y0;
        u->x1 = a->x1;
        u->y1 = a->y1;
        return;
    }
    u->x0 = a->x0 < u->x0 ? a->x0 : u->x0;
    u->y0 = a->y0 < u->y0 ? a->y0 : u->y0;
    u->x1 = a->x1 > u->x1 ? a->x1 : u->x1;
    u->y1 = a->y1 > u->y1 ? a->y1 : u->y1;
}

/* a rectangle given by its VRAM corner and size, as fills, uploads and copies give it */
static Span span_rect(u32 x, u32 y, u32 w, u32 h) {
    Span a = {0, 0, 0, 0, 0};

    if (w == 0 || h == 0) {
        return a;
    }
    if (x + w > VW || y + h > VH) {
        a.full = 1;
        return a;
    }
    a.x0 = (s32)x;
    a.y0 = (s32)y;
    a.x1 = (s32)(x + w);
    a.y1 = (s32)(y + h);
    return a;
}

/* the pixels a polygon, rectangle or line can reach: its vertices' box, moved by the offset, cut to the drawing area */
static Span span_clip(s32 x0, s32 y0, s32 x1, s32 y1, const u32 *env) {
    Span a = {0, 0, 0, 0, 0};
    s32 ox = sext11(env[4]), oy = sext11(env[4] >> 11);
    s32 ax1 = (s32)(env[2] & 0x3FFu), ay1 = (s32)((env[2] >> 10) & 0x3FFu);
    s32 ax2 = (s32)(env[3] & 0x3FFu), ay2 = (s32)((env[3] >> 10) & 0x3FFu);

    x0 += ox;
    x1 += ox;
    y0 += oy;
    y1 += oy;
    x0 = x0 < ax1 ? ax1 : x0;
    y0 = y0 < ay1 ? ay1 : y0;
    x1 = x1 > ax2 ? ax2 : x1;
    y1 = y1 > ay2 ? ay2 : y1;
    y1 = y1 > (s32)VH - 1 ? (s32)VH - 1 : y1;
    if (x0 > x1 || y0 > y1) {
        return a;
    }
    a.x0 = x0;
    a.y0 = y0;
    a.x1 = x1 + 1;
    a.y1 = y1 + 1;
    return a;
}

/* the box of the drawing command at w[0] (`n` words) under `env`; empty for a command that draws nothing; an upload's is its
 * rectangle */
static Span command_span(const u32 *w, u32 n, const u32 *env) {
    Span a = {0, 0, 0, 0, 0};
    u32 cmd = w[0] >> 24;
    u32 i;

    switch (cmd >> 5) {
    case 0:
        if (cmd == 0x02) {
            a = span_rect(w[1] & 0x3F0u, (w[1] >> 16) & 0x1FFu, ((w[2] & 0x3FFu) + 0xFu) & ~0xFu, (w[2] >> 16) & 0x1FFu);
        }
        break;
    case 1:
    case 2: {
        u32 poly = (cmd >> 5) == 1;
        u32 shaded = (cmd >> 4) & 1u;
        u32 step = 1 + shaded + (poly ? (cmd >> 2) & 1u : 0u);
        s32 x0 = 0x7FFF, y0 = 0x7FFF, x1 = -0x7FFF, y1 = -0x7FFF;

        for (i = 1; i < n; i += step) {
            s32 x, y;

            if (!poly && (cmd & 0x08u) && i >= 3 && (w[i] & 0xF000F000u) == 0x50005000u) {
                break;      /* a polyline's terminator */
            }
            x = sext11(w[i]);
            y = sext11(w[i] >> 16);
            x0 = x < x0 ? x : x0;
            y0 = y < y0 ? y : y0;
            x1 = x > x1 ? x : x1;
            y1 = y > y1 ? y : y1;
        }
        if (x0 <= x1) {
            a = span_clip(x0, y0, x1, y1, env);
        }
        break;
    }
    case 3: {
        u32 size = (cmd >> 3) & 3u;
        s32 x = sext11(w[1]), y = sext11(w[1] >> 16);
        s32 rw, rh;

        if (size == 0) {
            u32 sw = w[2 + ((cmd >> 2) & 1u)];

            rw = (s32)(sw & 0x3FFu);
            rh = (s32)((sw >> 16) & 0x1FFu);
        } else {
            rw = rh = size == 1 ? 1 : size == 2 ? 8 : 16;
        }
        if (rw > 0 && rh > 0) {
            a = span_clip(x, y, x + rw - 1, y + rh - 1, env);
        }
        break;
    }
    case 4:
        a = span_rect(w[2] & 0x3FFu, (w[2] >> 16) & 0x1FFu, xfer_w(w[3]), xfer_h(w[3]));
        break;
    case 5:
        a = span_rect(w[1] & 0x3FFu, (w[1] >> 16) & 0x1FFu, xfer_w(w[2]), xfer_h(w[2]));
        break;
    default:
        break;
    }
    return a;
}

static int span_box(const Span *a, Box *out) {
    s32 x0 = a->x0 < 0 ? 0 : a->x0, y0 = a->y0 < 0 ? 0 : a->y0;
    s32 x1 = a->x1 > (s32)VW ? (s32)VW : a->x1, y1 = a->y1 > (s32)VH ? (s32)VH : a->y1;

    if (a->full) {
        out->x = out->y = 0;
        out->w = VW;
        out->h = VH;
        return 1;
    }
    if (x0 >= x1 || y0 >= y1) {
        return 0;
    }
    out->x = (u32)x0;
    out->y = (u32)y0;
    out->w = (u32)(x1 - x0);
    out->h = (u32)(y1 - y0);
    return 1;
}

/* ---- the Vulkan VRAM from here: reads and writes that may wrap, the copy --------------------------------------------------- */

/* the rectangle at (x, y), wrapping at the VRAM edges without carry, into or out of out[w * h] (w <= 1024, h <= 512) */
static int vk_rect(u32 x, u32 y, u32 w, u32 h, u16 *data, int write) {
    static u16 piece[VRAM_PIXELS];
    u32 xs[2], ws[2], ys[2], hs[2], nx, ny, i, j, row, dx, dy = 0;

    x &= VW - 1u;
    y &= VH - 1u;
    xs[0] = x;
    ws[0] = x + w > VW ? VW - x : w;
    xs[1] = 0;
    ws[1] = w - ws[0];
    nx = ws[1] != 0 ? 2u : 1u;
    ys[0] = y;
    hs[0] = y + h > VH ? VH - y : h;
    ys[1] = 0;
    hs[1] = h - hs[0];
    ny = hs[1] != 0 ? 2u : 1u;
    if (nx == 1 && ny == 1) {
        return write ? vkback_write(x, y, w, h, data) : vkback_read(x, y, w, h, data);
    }
    for (j = 0; j < ny; j++) {
        dx = 0;
        for (i = 0; i < nx; i++) {
            if (write) {
                for (row = 0; row < hs[j]; row++) {
                    memcpy(piece + row * ws[i], data + (dy + row) * w + dx, ws[i] * sizeof(u16));
                }
                if (!vkback_write(xs[i], ys[j], ws[i], hs[j], piece)) {
                    return 0;
                }
            } else {
                if (!vkback_read(xs[i], ys[j], ws[i], hs[j], piece)) {
                    return 0;
                }
                for (row = 0; row < hs[j]; row++) {
                    memcpy(data + (dy + row) * w + dx, piece + row * ws[i], ws[i] * sizeof(u16));
                }
            }
            dx += ws[i];
        }
        dy += hs[j];
    }
    return 1;
}

/* GP0(80h) on the Vulkan VRAM, as gpu_soft.c's exec_vram_copy does it: forward, row by row and pixel by pixel, each pixel read from
 * the VRAM as it is at that moment and written under the two mask settings. Where the two rectangles do not meet (the edges wrap)
 * that is the source read whole and then written; where they do, a pixel may be read after the copy has written it, so the whole
 * VRAM is read and the copy done in it. */
static void vk_copy(const u32 *w, const u32 *env) {
    static u16 old[VRAM_PIXELS];
    u32 sx = w[1] & 0x3FFu, sy = (w[1] >> 16) & 0x1FFu;
    u32 dx = w[2] & 0x3FFu, dy = (w[2] >> 16) & 0x1FFu;
    u32 cw = xfer_w(w[3]), ch = xfer_h(w[3]);
    u32 set = (env[5] & 1u) ? 0x8000u : 0u, check = (env[5] >> 1) & 1u;
    u32 fx = (dx - sx) & (VW - 1u), fy = (dy - sy) & (VH - 1u);
    u32 i, xx, yy;

    if ((fx < cw || VW - fx < cw) && (fy < ch || VH - fy < ch)) {
        if (!vkback_read(0, 0, VW, VH, old)) {
            return;
        }
        for (yy = 0; yy < ch; yy++) {
            for (xx = 0; xx < cw; xx++) {
                u16 px = old[((sy + yy) & (VH - 1u)) * VW + ((sx + xx) & (VW - 1u))];
                u16 *dst = &old[((dy + yy) & (VH - 1u)) * VW + ((dx + xx) & (VW - 1u))];

                if (!check || (*dst & 0x8000u) == 0) {
                    *dst = (u16)(px | set);
                }
            }
        }
        for (yy = 0; yy < ch; yy++) {
            for (xx = 0; xx < cw; xx++) {
                buf_a[yy * cw + xx] = old[((dy + yy) & (VH - 1u)) * VW + ((dx + xx) & (VW - 1u))];
            }
        }
        (void)vk_rect(dx, dy, cw, ch, buf_a, 1);
        return;
    }
    if (!vk_rect(sx, sy, cw, ch, buf_a, 0)) {
        return;
    }
    if (check) {
        if (!vk_rect(dx, dy, cw, ch, old, 0)) {
            return;
        }
        for (i = 0; i < cw * ch; i++) {
            buf_a[i] = (old[i] & 0x8000u) ? old[i] : (u16)(buf_a[i] | set);
        }
    } else if (set) {
        for (i = 0; i < cw * ch; i++) {
            buf_a[i] |= 0x8000u;
        }
    }
    (void)vk_rect(dx, dy, cw, ch, buf_a, 1);
}

/* ---- an upload's data on its way ------------------------------------------------------------------------------------------- */

static void up_keep(u32 at, const u32 *words, u32 n) {
    if (!s.up_live) {
        s.up_live = 1;
        s.up_first = at;
    }
    memcpy(up_words + at, words, n * sizeof(u32));
    s.up_end = at + n;
}

/* The pixels of `up` that up_words holds, up to pixel `end`, written as gpu_soft.c's put_copy_pixel writes them under the mask
 * word `e6`: into `onto` (a whole VRAM), or with NULL into the Vulkan VRAM. Writing a pixel twice changes nothing (the second time
 * it is either refused by its own mask bit or stores the same value), so it does not matter whether the target has some already. */
static void up_apply(const GpuSoftXfer *up, u32 end, u32 e6, u16 *onto) {
    u32 set = (e6 & 1u) ? 0x8000u : 0u, check = (e6 >> 1) & 1u;
    u32 first = s.up_first * 2u, i;

    if (!s.up_live || end > s.up_end * 2u) {
        end = s.up_live ? s.up_end * 2u : 0u;
    }
    end = end > up->w * up->h ? up->w * up->h : end;
    if (first >= end) {
        return;
    }
    if (onto == NULL && (check || first != 0 || end != up->w * up->h) && !vk_rect(up->x, up->y, up->w, up->h, buf_a, 0)) {
        return;
    }
    for (i = first; i < end; i++) {
        u16 px = (u16)(up_words[i / 2u] >> (16u * (i & 1u)));
        u16 *dst = onto != NULL ? &onto[((up->y + i / up->w) & (VH - 1u)) * VW + ((up->x + i % up->w) & (VW - 1u))] : &buf_a[i];

        if (!check || (*dst & 0x8000u) == 0) {
            *dst = (u16)(px | set);
        }
    }
    if (onto == NULL) {
        (void)vk_rect(up->x, up->y, up->w, up->h, buf_a, 1);
    }
}

/* GP1(00h) and GP1(01h) end the upload the software GPU waits in. Its own renderer has written every pixel as it came and keeps
 * them (gpu_soft.c: wr_feed; the two commands only clear the transfer), so before the word is passed on the pixels up_words holds
 * are written to the Vulkan VRAM, at the upload's own place and under the mask setting still in force (GP1(00h) clears it only
 * afterwards). Shadow mode too: the Vulkan GPU's own upload buffer is dropped by the same word. A write that fails is the
 * journal's to repair (fall_back): the data words and the GP1 word are in it. */
static void up_cancel(u32 word) {
    u32 cmd = (word >> 24) & 0x3Fu;
    GpuSoftXfer up;
    u32 env[6];

    if (s.mode == GPU_SELECT_SOFT || (cmd != 0x00 && cmd != 0x01) || !s.up_live) {
        return;
    }
    gpu_soft_xfers(&up, NULL);
    if (up.active) {
        env_now(env);
        up_apply(&up, up.idx, env[5], NULL);
        s.mirror_fresh = 0;
    }
    s.up_live = 0;
}

/* ---- the journal, and failure: back to the software GPU --------------------------------------------------------------------- */

/* `mirror` is the VRAM as of now: the journal starts here */
static void journal_start(void) {
    s.j_used = 0;
    s.j_big = 0;
    gpu_soft_state_get(&journal_state);
}

/* before the software GPU takes the input */
static void journal_add(u32 head, const u32 *words, u32 count) {
    if (count + 1u > JOURNAL_WORDS - s.j_used) {
        s.mirror_fresh = 0;
        (void)gpu_select_vram();        /* starts the journal again (or falls back) */
        if (s.mode != GPU_SELECT_VULKAN) {
            return;
        }
        if (count + 1u > JOURNAL_WORDS) {
            s.j_big = 1;
            return;
        }
    }
    journal[s.j_used++] = head | count;
    memcpy(journal + s.j_used, words, count * sizeof(u32));
    s.j_used += count;
}

/* The software GPU's VRAM becomes what its own renderer would hold: `mirror`, then the journal drawn over it from the state the
 * journal started in. Its state ends where it was (it has decoded all of this once already, without drawing), and its listeners
 * hear nothing twice. */
static void journal_replay(void) {
    GpuSoftState now;
    u32 i = 0;

    gpu_soft_state_get(&now);
    gpu_soft_write_vram(0, 0, VW, VH, mirror);
    gpu_soft_state_set(&journal_state);
    gpu_soft_set_quiet(1);
    gpu_soft_set_drawing(1);
    while (i < s.j_used) {
        u32 head = journal[i++], n = head & ~JOURNAL_GP1;

        if (head & JOURNAL_GP1) {
            gpu_soft_gp1(journal[i]);
        } else {
            (void)gpu_soft_gp0(journal + i, n);
        }
        i += n;
    }
    gpu_soft_set_quiet(0);
    gpu_soft_state_set(&now);
    s.j_used = 0;
}

static void stop_vulkan(void) {
    if (s.vk_started) {
        vkback_stop();
        s.vk_started = 0;
    }
}

/* the Vulkan GPU failed: one line, and the software GPU goes on: from the last picture that was read, with everything since drawn
 * by itself */
static void fall_back(void) {
    const char *why = vkback_error();

    fprintf(stderr, "pc_game: Vulkan stopped: %s; using the original renderer\n", why != NULL ? why : "unknown failure");
    if (s.mode == GPU_SELECT_VULKAN) {
        journal_replay();
    }
    s.mode = GPU_SELECT_SOFT;
    s.xfer_left = 0;
    s.up_live = 0;
    s.stats.fallbacks++;
    if (s.fl_on) {
        framelist_drop();
    }
    stop_vulkan();
    if (s.installed) {
        install_sink();
    }
}

static int failed(void) {
    if (s.mode != GPU_SELECT_SOFT && vkback_error() != NULL) {
        fall_back();
        return 1;
    }
    return 0;
}

/* ---- shadow mode: the comparison ------------------------------------------------------------------------------------------- */

static u32 step_of(u16 a, u16 b) {
    u32 best = 0, c;

    for (c = 0; c < 3; c++) {
        s32 d = (s32)((a >> (5 * c)) & 31u) - (s32)((b >> (5 * c)) & 31u);

        d = d < 0 ? -d : d;
        best = (u32)d > best ? (u32)d : best;
    }
    return best;
}

/* The Vulkan VRAM against the software VRAM over `box`, charged to the class `cmd` / `scope`. `before` (the software VRAM's `box`
 * before the call, row by row) gives the pixels the call changed; NULL: the whole box counts as touched. The differing rectangle of
 * the Vulkan VRAM is then set to the software result, so that a difference is charged once. */
static void compare(const Box *box, u32 cmd, int scope, const u16 *before) {
    const u16 *soft = gpu_soft_vram();
    Row *row = &s.rows[cmd][scope];
    u32 x, y, differing = 0, touched = 0, far = 0, step = 0;
    u32 fx = 0, fy = 0;
    u16 fs = 0, fv = 0;
    int kind = kind_of(cmd);

    if (!vkback_read(box->x, box->y, box->w, box->h, buf_a)) {
        return;
    }
    for (y = 0; y < box->h; y++) {
        const u16 *sp = soft + (box->y + y) * VW + box->x;
        const u16 *vp = buf_a + y * box->w;

        for (x = 0; x < box->w; x++) {
            if (before == NULL || before[y * box->w + x] != sp[x]) {
                touched++;
            }
            if (sp[x] != vp[x]) {
                u32 d = step_of(sp[x], vp[x]);

                if (differing == 0) {
                    fx = box->x + x;
                    fy = box->y + y;
                    fs = sp[x];
                    fv = vp[x];
                }
                differing++;
                step = d > step ? d : step;
                if (kind == KIND_GOURAUD && (d > 1 || ((sp[x] ^ vp[x]) & 0x8000u) != 0)) {
                    far++;
                }
            }
        }
    }
    row->compared++;
    row->touched += touched;
    s.stats.calls_compared++;
    if (differing == 0) {
        return;
    }
    row->with_diff++;
    row->differing += differing;
    row->far += far;
    row->step = step > row->step ? step : row->step;
    s.stats.pixels_differing += differing;
    if (!s.first_named) {
        s.first_named = 1;
        fprintf(stderr, "gpu_select: shadow: first difference in frame %u: %02Xh (%s)%s: %u of %u pixels, largest step %u, first at "
                "(%u, %u) original=0x%04X vulkan=0x%04X\n", s.stats.frames, cmd, class_name(cmd), scope_name[scope], differing, touched,
                step, fx, fy, (unsigned)fs, (unsigned)fv);
    }
    for (y = 0; y < box->h; y++) {
        memcpy(buf_a + y * box->w, soft + (box->y + y) * VW + box->x, box->w * sizeof(u16));
    }
    (void)vkback_write(box->x, box->y, box->w, box->h, buf_a);
}

/* the start of a compared frame: whatever the frames in between left different is counted apart and put right */
static void compare_carried(void) {
    const u16 *soft = gpu_soft_vram();
    u32 i, n = 0;

    if (!vkback_read(0, 0, VW, VH, buf_a)) {
        return;
    }
    for (i = 0; i < VRAM_PIXELS; i++) {
        n += buf_a[i] != soft[i];
    }
    if (n != 0) {
        s.stats.pixels_carried += n;
        (void)vkback_write(0, 0, VW, VH, soft);
    }
}

/* ---- the Vulkan side of one GP0 call --------------------------------------------------------------------------------------- */

/* What the call draws, for shadow mode's comparison: the union of its drawing commands' boxes and the class of the first one, from
 * the environment `env0` and the upload `up0` the call meets. Changes nothing. Returns 0 when the call draws nothing that can be
 * compared now (an upload is compared when its data is complete: vk_feed). */
static int call_span(const u32 *words, u32 count, const u32 *env0, const GpuSoftXfer *up0, Span *out, u32 *cmd_out, int *scope_out) {
    u32 env[6];
    u32 i = 0, left = up_left(up0);
    int found = 0;

    memcpy(env, env0, sizeof(env));
    memset(out, 0, sizeof(*out));
    while (i < count) {
        u32 cmd, n;

        if (left != 0) {
            n = left < count - i ? left : count - i;
            left -= n;
            i += n;
            continue;
        }
        n = command_words(words + i, count - i);
        if (n == 0) {
            break;
        }
        cmd = words[i] >> 24;
        if ((cmd >> 5) == 5) {
            left = (xfer_w(words[i + 2]) * xfer_h(words[i + 2]) + 1u) / 2u;
        } else if (kind_of(cmd) != KIND_NONE) {
            Span a = command_span(words + i, n, env);

            span_add(out, &a);
            if (!found) {
                found = 1;
                *cmd_out = cmd;
                *scope_out = scope_of(cmd, env);
            }
        }
        env_step(env, words + i);
        i += n;
    }
    return found;
}

/* The watcher's side of one GP0 call while the software GPU draws alone (gpu_select_watch_polygons): the call's polygons, found as
 * the software GPU is about to find them (the upload it waits in, if any, takes its data words first; a command that runs past
 * the call ends it). Reads only. */
static void watch_feed(const u32 *words, u32 count, const u32 *source) {
    GpuSoftXfer up;
    u32 record[4];
    u32 i, n;

    gpu_soft_xfers(&up, NULL);
    i = up_left(&up) < count ? up_left(&up) : count;
    while (i < count && (n = command_words(words + i, count - i)) != 0) {
        u32 group = words[i] >> 29;

        if (group == 1) {
            s.watch_fn(s.watch_user, source != NULL ? source + i : NULL, words + i, n, record);
        } else if (group == 5) {
            u32 data = (xfer_w(words[i + 2]) * xfer_h(words[i + 2]) + 1u) / 2u;

            n += data < count - i - n ? data : count - i - n;
        }
        i += n;
    }
}

/* The Vulkan side of one GP0 call the software GPU has taken (or, in shadow mode, drawn): its commands one by one, from the
 * environment `env0` and the upload `up0` the software GPU held before the call. A copy is done here. A read is the software GPU's
 * (gpu_select_gpuread). An upload's data is kept in up_words and, complete, written here under the mask rules; in shadow mode an
 * upload whose command word the Vulkan GPU got is the Vulkan GPU's own work beside that (it is one of the things compared).
 * Returns the commands it met. */
static u32 vk_feed(const u32 *words, u32 count, GpuSoftXfer *up0, u32 *env0) {
    GpuSoftXfer up = *up0;
    u32 *env = env0;        /* stepped in place: the caller's state is the state after these words */
    u32 i = 0, executed = 0;

    while (i < count) {
        u32 cmd, n, group;

        if (up.active) {
            int own = s.xfer_left != 0;

            n = up_left(&up) < count - i ? up_left(&up) : count - i;
            up_keep(up.idx / 2u, words + i, n);
            if (s.fl_on) {
                framelist_upload(env, up.x, up.y, up.w, up.h, up.idx, words + i, n);
            }
            if (own) {
                vkback_gp0(words + i, n);
                s.xfer_left -= n;
            }
            up.idx += n * 2u;
            if (up.idx >= up.w * up.h) {
                up.idx = up.w * up.h;
                if (!own) {
                    up_apply(&up, up.idx, env[5], NULL);
                } else if (s.comparing) {
                    compare(&s.xfer_box, 0xA0, SCOPE_IN, NULL);
                }
                up.active = 0;
                s.up_live = 0;
                s.xfer_left = 0;
            }
            i += n;
            continue;
        }
        n = command_words(words + i, count - i);
        if (n == 0) {
            break;      /* an overrun: the rest of the call is skipped, as gpu_soft does */
        }
        cmd = words[i] >> 24;
        group = cmd >> 5;
        executed++;
        s.stats.commands++;
        if (s.fl_on) {
            framelist_command(env, words + i, n, s.fl_source != NULL ? s.fl_source + i : NULL);
        }
        if (s.watch_live && group == 1) {
            /* the polygon's ids (plan row P2) go into its entry, when the list kept one; the drawing task (P3) takes them here too */
            FrameListEntry *e = s.fl_on ? framelist_last() : NULL;
            u32 record[4] = {0, 0, 0, 0};

            s.watch_fn(s.watch_user, s.watch_source != NULL ? s.watch_source + i : NULL, words + i, n, record);
            if (e != NULL) {
                memcpy(e->record, record, sizeof(record));
            }
        }
        if (kind_of(cmd) != KIND_NONE) {
            int scope = scope_of(cmd, env);

            s.rows[cmd][scope].commands++;
            s.stats.gap_dither += scope == SCOPE_DITHER;
            s.stats.gap_window += scope == SCOPE_WINDOW;
            s.stats.gap_lines += scope == SCOPE_LINES;
        }
        if (group == 4) {
            s.stats.copies++;
            vk_copy(words + i, env);
        } else if (group == 5) {
            u32 rw = xfer_w(words[i + 2]), rh = xfer_h(words[i + 2]);

            up.active = 1;
            up.x = words[i + 1] & 0x3FFu;
            up.y = (words[i + 1] >> 16) & 0x1FFu;
            up.w = rw;
            up.h = rh;
            up.idx = 0;
            s.up_live = 1;
            s.up_first = s.up_end = 0;
            if (s.mode == GPU_SELECT_SHADOW) {
                Span a = command_span(words + i, n, env);

                s.xfer_left = up_left(&up);
                (void)span_box(&a, &s.xfer_box);
                vkback_gp0(words + i, n);
            }
        } else if (group == 6) {
            s.stats.reads += s.mode == GPU_SELECT_VULKAN;
        } else {
            vkback_gp0(words + i, n);
        }
        env_step(env, words + i);
        i += n;
    }
    s.mirror_fresh = 0;
    *up0 = up;
    return executed;
}

/* one GP0 call in shadow mode: the software GPU first, exactly as without the switch (`from_ot`: through its sink) */
static u32 shadow_call(const u32 *words, u32 count, int from_ot) {
    GpuSoftXfer up;
    Span span;
    Box box;
    u32 env[6];
    u32 cmd = 0, executed = 0;
    int scope = SCOPE_IN, have = 0, whole = 0;

    if (s.fl_on) {
        s.fl_source = from_ot ? words : NULL;
    }
    gpu_soft_xfers(&up, NULL);
    env_now(env);
    if (s.comparing && call_span(words, count, env, &up, &span, &cmd, &scope) && span_box(&span, &box)) {
        const u16 *soft = gpu_soft_vram();
        u32 group = cmd >> 5, y;

        have = 1;
        whole = cmd == 0x02 || group == 4;      /* a fill and a copy write every pixel of their rectangle */
        if (!whole) {
            for (y = 0; y < box.h; y++) {
                memcpy(buf_b + y * box.w, soft + (box.y + y) * VW + box.x, box.w * sizeof(u16));
            }
        }
    }
    if (from_ot) {
        gpu_soft_sink(words, count, NULL);
    } else {
        executed = gpu_soft_gp0(words, count);
    }
    s.watch_source = from_ot ? words : NULL;
    s.watch_live = s.watch_fn != NULL;
    (void)vk_feed(words, count, &up, env);
    s.watch_live = 0;
    if (have) {
        compare(&box, cmd, scope, whole ? NULL : buf_b);
    }
    (void)failed();
    return executed;
}

/* one GP0 call in GPU_SELECT_VULKAN: the software GPU takes it whole, as without the switch, with its drawing off */
static u32 vulkan_call(const u32 *words, u32 count, int from_ot) {
    GpuSoftXfer up;
    u32 env[6];
    u32 executed = 0;

    journal_add(0, words, count);
    if (s.mode != GPU_SELECT_VULKAN) {      /* the journal's readback found a failure: the software GPU draws again */
        if (s.watch_fn != NULL) {
            watch_feed(words, count, from_ot ? words : NULL);
        }
        if (from_ot) {
            gpu_soft_sink(words, count, NULL);
            return 0;
        }
        return gpu_soft_gp0(words, count);
    }
    if (s.fl_on) {
        s.fl_source = from_ot ? words : NULL;
    }
    gpu_soft_xfers(&up, NULL);
    env_now(env);
    if (from_ot) {
        gpu_soft_sink(words, count, NULL);
    } else {
        executed = gpu_soft_gp0(words, count);
    }
    s.watch_source = from_ot ? words : NULL;
    s.watch_live = s.watch_fn != NULL;
    (void)vk_feed(words, count, &up, env);
    s.watch_live = 0;
    if (s.j_big) {
        s.mirror_fresh = 0;
        (void)gpu_select_vram();
    }
    (void)failed();
    return executed;
}

static void select_sink(const u32 *words, u32 count, void *user);

/* the ordering-table walker's sink for the mode and the watcher in force: the software GPU's own when it draws alone and nobody
 * watches, exactly as without this file */
static void install_sink(void) {
    if (s.mode == GPU_SELECT_SOFT && s.watch_fn == NULL) {
        gpu_soft_install();
    } else {
        gpu_set_prim_sink(select_sink, NULL);
    }
}

void gpu_select_watch_polygons(GpuSelectPolygonFn fn, void *user) {
    s.watch_fn = fn;
    s.watch_user = fn != NULL ? user : NULL;
    if (s.installed) {
        install_sink();
    }
}

static void select_sink(const u32 *words, u32 count, void *user) {
    (void)user;
    if (s.mode == GPU_SELECT_SOFT) {    /* with a watcher; or after a fallback, before the software sink is back */
        if (s.watch_fn != NULL) {
            watch_feed(words, count, words);
        }
        gpu_soft_sink(words, count, NULL);
    } else if (s.mode == GPU_SELECT_SHADOW) {
        (void)shadow_call(words, count, 1);
    } else {
        (void)vulkan_call(words, count, 1);
    }
}

/* ---- the frame lists (vk/framelist.h; renderer-plan.md, row V10) ------------------------------------------------------------ */

/* the receiver of a list drawn again on the Vulkan GPU: vk_feed, from a transfer state and an environment of its own */
static struct {
    GpuSoftXfer up;
    u32 env[6];
} redraw;

static void redraw_vulkan(void *user, const u32 *words, u32 count) {
    (void)user;
    (void)vk_feed(words, count, &redraw.up, redraw.env);
}

static void redraw_soft(void *user, const u32 *words, u32 count) {
    (void)user;
    (void)gpu_soft_gp0(words, count);
}

int gpu_select_framelist_check(u32 which, const u16 *begin, const u16 *end, u32 *bad_x, u32 *bad_y) {
    static u16 now[VRAM_PIXELS];
    static u16 got_vk[VRAM_PIXELS];
    static Row rows[256][SCOPE_COUNT];
    const FrameListInfo *info = framelist_info(which);
    const u16 *got;
    int on = s.fl_on, sent, result = 0;
    u32 i;

    if (s.mode == GPU_SELECT_SOFT || info->state == FRAMELIST_NONE || !info->replayable) {
        return -1;
    }
    got = gpu_select_vram();
    if (s.mode == GPU_SELECT_SOFT) {
        return -1;
    }
    memcpy(now, got, sizeof(now));
    s.fl_on = 0;        /* what is drawn again is not kept again */
    if (s.mode == GPU_SELECT_SHADOW) {
        GpuSoftState state;

        gpu_soft_state_get(&state);
        gpu_soft_set_quiet(1);
        gpu_soft_gp1(0x01u << 24);      /* the receiver has no transfer pending */
        gpu_soft_write_vram(0, 0, VW, VH, begin);
        sent = framelist_replay(which, redraw_soft, NULL, NULL);
        got = gpu_soft_vram();
        for (i = 0; i < VRAM_PIXELS && got[i] == end[i]; i++) {
        }
        gpu_soft_write_vram(0, 0, VW, VH, now);
        gpu_soft_set_quiet(0);
        gpu_soft_state_set(&state);
    } else {
        GpuSelectStats stats = s.stats;
        int up_live = s.up_live;
        u32 up_first = s.up_first, up_end = s.up_end;
        u32 env[6];
        int ok;

        memcpy(rows, s.rows, sizeof(rows));
        up_words = up_store[1];
        s.up_live = 0;
        memset(&redraw, 0, sizeof(redraw));
        ok = vkback_write(0, 0, VW, VH, begin);
        sent = framelist_replay(which, redraw_vulkan, NULL, NULL);
        ok = ok && vkback_read(0, 0, VW, VH, got_vk);
        for (i = 0; i < VRAM_PIXELS && got_vk[i] == end[i]; i++) {
        }
        env_now(env);
        ok = vkback_write(0, 0, VW, VH, now) && ok;
        ok = vkback_gp0(env, 6) == 6 && ok;
        up_words = up_store[0];
        s.up_live = up_live;
        s.up_first = up_first;
        s.up_end = up_end;
        s.stats = stats;
        memcpy(s.rows, rows, sizeof(rows));
        s.mirror_fresh = 1;     /* `mirror` is `now`, and so is the Vulkan VRAM again */
        if (!ok || failed()) {
            result = -1;
        }
    }
    s.fl_on = on;
    if (result != 0 || sent < 0) {
        return -1;
    }
    if (i < VRAM_PIXELS) {
        if (bad_x != NULL) {
            *bad_x = i % VW;
        }
        if (bad_y != NULL) {
            *bad_y = i / VW;
        }
        return 1;
    }
    return 0;
}

/* the keeping begins (again) in the middle of a frame: a partial list, not checked at its flip */
static void list_begin(void) {
    framelist_begin();
    s.fl_flips = 0;
    s.fl_have = 0;
}

/* a GP1(05h) word while the lists are kept: the check of the list that ends here, then the flip */
static void list_flip(u32 word) {
    s.fl_flips++;
    if (s.fl_every != 0) {
        int due = s.fl_have, next = (s.fl_flips + 1u) % s.fl_every == 0;

        if (due || next) {
            const u16 *v = gpu_select_vram();

            if (s.mode == GPU_SELECT_SOFT) {    /* the readback found a failure: the lists are gone */
                return;
            }
            memcpy(fl_end, v, sizeof(fl_end));
        }
        if (due) {
            const FrameListInfo *info = framelist_info(0);
            u32 x = 0, y = 0;
            int r = info->replayable ? gpu_select_framelist_check(0, fl_begin, fl_end, &x, &y) : -2;

            s.fl.checked += r == 0 || r == 1;
            s.fl.differing += r == 1;
            s.fl.not_replayable += r == -2;
            s.fl.unsure += r == -1;
            if (r == 1 && s.fl.differing <= 5) {
                fprintf(stderr, "gpu_select: frame list: list %u (%u entries, %u words) drawn again differs from the direct run, first at "
                        "(%u, %u)\n", info->number, info->entries, info->words, x, y);
            }
            if (s.mode == GPU_SELECT_SOFT) {
                return;
            }
        }
        if (next) {
            memcpy(fl_begin, fl_end, sizeof(fl_begin));
        }
        s.fl_have = next;
    }
    framelist_flip(word);
}

void gpu_select_framelist(int on, u32 check_every) {
    if (!on && !s.fl_on) {
        return;
    }
    s.fl_on = on != 0;
    s.fl_every = on ? check_every : 0u;
    s.fl_have = 0;
    if (!on) {
        framelist_drop();
    } else if (s.mode != GPU_SELECT_SOFT) {
        list_begin();
    }
}

int gpu_select_framelist_on(void) {
    return s.fl_on;
}

void gpu_select_framelist_checks(GpuSelectListCheck *out) {
    *out = s.fl;
}

/* ---- the ports ------------------------------------------------------------------------------------------------------------- */

u32 gpu_select_gp0(const u32 *words, u32 count) {
    if (s.mode == GPU_SELECT_SOFT) {
        if (s.watch_fn != NULL) {
            watch_feed(words, count, NULL);
        }
        return gpu_soft_gp0(words, count);
    }
    if (s.mode == GPU_SELECT_SHADOW) {
        return shadow_call(words, count, 0);
    }
    return vulkan_call(words, count, 0);
}

void gpu_select_gp1(u32 word) {
    GpuSoftXfer up = {0, 0, 0, 0, 0, 0};
    u32 env[6] = {0, 0, 0, 0, 0, 0};
    u32 cmd = (word >> 24) & 0x3Fu;

    up_cancel(word);
    if (s.mode == GPU_SELECT_VULKAN) {
        journal_add(JOURNAL_GP1, &word, 1);
    }
    if (s.mode != GPU_SELECT_SOFT) {
        gpu_soft_xfers(&up, NULL);
        env_now(env);
    }
    gpu_soft_gp1(word);
    if (s.mode == GPU_SELECT_SOFT) {
        return;
    }
    vkback_gp1(word);
    if (cmd == 0x00 || cmd == 0x01) {       /* the software GPU has dropped its transfers: the data kept for one goes too */
        if (up.active && s.up_live) {       /* the pixels that had arrived stay drawn, as in the software GPU's VRAM (m7-framelist20a) */
            up_apply(&up, up.idx, env[5], NULL);
            s.mirror_fresh = 0;
        }
        s.xfer_left = 0;
        s.up_live = 0;
    } else if (cmd == 0x05) {
        s.stats.frames++;
        if (failed()) {
            return;
        }
        if (s.fl_on) {
            list_flip(word);
            if (s.mode == GPU_SELECT_SOFT) {
                return;
            }
        }
        if (s.mode == GPU_SELECT_SHADOW) {
            s.comparing = s.stats.frames % s.every == 0;
            if (s.comparing) {
                s.stats.frames_compared++;
                compare_carried();
            }
        }
    }
}

/* GPU_SELECT_VULKAN: the two pixels a pending GP0(C0h) read is about to deliver go into the software GPU's VRAM from the Vulkan
 * VRAM as it is now */
static void read_fetch(void) {
    GpuSoftXfer rd;

    gpu_soft_xfers(NULL, &rd);
    if (rd.active) {
        const u16 *px = gpu_select_vram();
        u32 k;

        for (k = 0; k < 2 && s.mode == GPU_SELECT_VULKAN && rd.idx + k < rd.w * rd.h; k++) {
            u32 x = (rd.x + (rd.idx + k) % rd.w) & (VW - 1u), y = (rd.y + (rd.idx + k) / rd.w) & (VH - 1u);

            gpu_soft_write_vram(x, y, 1, 1, &px[y * VW + x]);
        }
    }
}

/* The software GPU answers, in every mode: the read's place, the latch and the status bit are its own. */
u32 gpu_select_gpuread(void) {
    if (s.mode == GPU_SELECT_VULKAN) {
        read_fetch();
    }
    return gpu_soft_gpuread();
}

const u16 *gpu_select_vram(void) {
    if (s.mode != GPU_SELECT_VULKAN) {
        return gpu_soft_vram();
    }
    if (!s.mirror_fresh) {
        static u16 fresh[VRAM_PIXELS];

        if (vkback_read(0, 0, VW, VH, fresh)) {     /* a failed read leaves the last good picture, and the journal, for the fallback */
            GpuSoftXfer up;

            memcpy(mirror, fresh, sizeof(fresh));
            gpu_soft_xfers(&up, NULL);
            if (up.active) {        /* an upload half sent shows its pixels, as the original renderer's VRAM does */
                u32 env[6];

                env_now(env);
                up_apply(&up, up.idx, env[5], mirror);
            }
            s.mirror_fresh = 1;
            journal_start();
        }
    }
    if (failed()) {     /* also with a fresh `mirror`: a failure no call has met yet is met at the next look at the picture */
        return gpu_soft_vram();
    }
    return mirror;
}

u32 gpu_select_vram_hash(void) {
    const u8 *p;
    u32 hash = 2166136261u, i;

    if (s.mode != GPU_SELECT_VULKAN) {
        return gpu_soft_vram_hash();
    }
    p = (const u8 *)gpu_select_vram();      /* FNV-1a over the bytes, as gpu_soft_vram_hash (the hosts are little-endian) */
    for (i = 0; i < VRAM_PIXELS * 2u; i++) {
        hash = (hash ^ p[i]) * 16777619u;
    }
    return hash;
}

/* ---- the mode -------------------------------------------------------------------------------------------------------------- */

GpuSelectMode gpu_select_mode(void) {
    return s.mode;
}

static void report_at_exit(void) {
    (void)gpu_select_report(stderr);
}

int gpu_select_set_mode(GpuSelectMode mode, u32 every, char *why, size_t why_size) {
    GpuSoftEnv env;

    if (mode == s.mode) {
        s.every = every != 0 ? every : 30u;
        return 0;
    }
    if (mode == GPU_SELECT_SOFT) {
        if (s.mode == GPU_SELECT_VULKAN) {
            (void)gpu_select_vram();
            if (s.mode == GPU_SELECT_SOFT) {    /* the read failed: the fallback has done the rest */
                return 0;
            }
            gpu_soft_write_vram(0, 0, VW, VH, mirror);
            gpu_soft_set_drawing(1);
        }
        s.mode = GPU_SELECT_SOFT;
        s.xfer_left = 0;
        s.up_live = 0;
        s.j_used = 0;
        if (s.fl_on) {
            framelist_drop();
        }
        stop_vulkan();
        if (s.installed) {
            install_sink();
        }
        return 0;
    }
    if (!s.vk_started) {
        if (vkback_start(1, why, why_size) != 0) {
            return -1;
        }
        s.vk_started = 1;
    }
    if (s.mode == GPU_SELECT_SOFT) {    /* the Vulkan GPU takes the software GPU's pixels and its drawing environment */
        vkback_reset();
        gpu_soft_env(&env);
        if (!vkback_write(0, 0, VW, VH, gpu_soft_vram()) || vkback_gp0(env.e, 6) != 6) {
            snprintf(why, why_size, "%s", vkback_error() != NULL ? vkback_error() : "the Vulkan GPU did not take the VRAM");
            stop_vulkan();
            return -1;
        }
        memset(&s.stats, 0, sizeof(s.stats));
        memset(s.rows, 0, sizeof(s.rows));
        s.first_named = 0;
        s.xfer_left = 0;
        s.up_live = 0;      /* an upload half sent: its first pixels are in the VRAM, the rest is kept from here (vk_feed) */
    } else if (mode == GPU_SELECT_SHADOW) {     /* from Vulkan to shadow: the software GPU needs the pixels it did not draw */
        (void)gpu_select_vram();
        if (s.mode == GPU_SELECT_SOFT) {
            snprintf(why, why_size, "the Vulkan GPU failed");
            return -1;
        }
        gpu_soft_write_vram(0, 0, VW, VH, mirror);
    } else if (s.xfer_left != 0) {              /* from shadow to Vulkan: an upload of the Vulkan GPU's own ends here (up_words has it) */
        vkback_gp1(0x01u << 24);
        s.xfer_left = 0;
    }
    if (mode == GPU_SELECT_VULKAN) {    /* the journal starts from the software GPU's picture */
        memcpy(mirror, gpu_soft_vram(), sizeof(mirror));
        s.mirror_fresh = s.mode == GPU_SELECT_SOFT;
        journal_start();
    }
    gpu_soft_set_drawing(mode != GPU_SELECT_VULKAN);
    s.mode = mode;
    s.every = every != 0 ? every : 30u;
    s.comparing = 0;
    if (s.fl_on) {      /* another renderer's pixels from here: the lists begin again */
        list_begin();
    }
    if (s.installed) {
        install_sink();
    }
    if (!s.reported) {
        s.reported = 1;
        atexit(report_at_exit);
    }
    return 0;
}

void gpu_select_reset(void) {
    gpu_soft_reset();
    if (s.mode == GPU_SELECT_SOFT) {
        return;
    }
    vkback_reset();
    s.xfer_left = 0;
    s.up_live = 0;
    if (s.mode == GPU_SELECT_VULKAN) {
        memset(mirror, 0, sizeof(mirror));
        s.mirror_fresh = 1;
        journal_start();
    }
    if (s.fl_on) {      /* a cleared VRAM is no entry of a list */
        list_begin();
    }
    (void)failed();
}

void gpu_select_install(void) {
    s.installed = 1;
    install_sink();
}

/* ---- the totals ------------------------------------------------------------------------------------------------------------ */

void gpu_select_stats(GpuSelectStats *out) {
    *out = s.stats;
}

static int row_outside(u32 cmd, const Row *r) {
    switch (kind_of(cmd)) {
    case KIND_EXACT:
        return r->differing != 0;
    case KIND_GOURAUD:
        return r->far != 0 || r->differing > r->touched * TOL_GOURAUD_PERMILLE / 1000u + TOL_SLACK_PIXELS;
    case KIND_TEXTURED:
        return r->differing > r->touched * TOL_TEXTURED_PERMILLE / 1000u + TOL_SLACK_PIXELS;
    default:
        return 0;
    }
}

u32 gpu_select_report(FILE *out) {
    char outside[1024];
    size_t used = 0;
    u32 cmd, bad = 0, in_cmds = 0, in_diff = 0, gap_cmds = 0, gap_diff = 0;
    int scope;

    outside[0] = '\0';
    fprintf(out, "gpu_select: renderer=%s%s%s%s frames=%u commands=%u fallbacks=%u\n",
            s.mode == GPU_SELECT_SOFT ? "original" : s.mode == GPU_SELECT_VULKAN ? "vulkan" : "shadow", s.vk_started ? " (" : "",
            s.vk_started ? vkback_device() : "", s.vk_started ? ")" : "", s.stats.frames, s.stats.commands, s.stats.fallbacks);
    fprintf(out, "gpu_select: not yet drawn as the original draws them: dithered polygons=%u, textured under a texture window=%u, "
            "lines=%u; done by the switch on the CPU: copies=%u, reads=%u\n", s.stats.gap_dither, s.stats.gap_window, s.stats.gap_lines,
            s.stats.copies, s.stats.reads);
    for (cmd = 0; cmd < 256; cmd++) {
        for (scope = 0; scope < SCOPE_COUNT; scope++) {
            const Row *r = &s.rows[cmd][scope];

            if (r->commands == 0) {
                continue;
            }
            fprintf(out, "gpu_select: class %02Xh %s%s: commands=%u", cmd, class_name(cmd), scope_name[scope], r->commands);
            if (s.stats.frames_compared != 0) {
                int is_out = scope == SCOPE_IN && row_outside(cmd, r);

                fprintf(out, " compared=%u with_difference=%u touched=%u differing=%u permille=%.2f step=%u far=%u%s", r->compared,
                        r->with_diff, r->touched, r->differing, r->touched != 0 ? 1000.0 * r->differing / r->touched : 0.0, r->step,
                        r->far, scope != SCOPE_IN ? " (a known gap: not judged)" : is_out ? " OUTSIDE" : "");
                if (scope == SCOPE_IN) {
                    in_cmds += r->compared;
                    in_diff += r->differing;
                } else {
                    gap_cmds += r->compared;
                    gap_diff += r->differing;
                }
                if (is_out) {
                    bad++;
                    if (used < sizeof(outside) - 8) {
                        used += (size_t)snprintf(outside + used, sizeof(outside) - used, "%s%02Xh", used != 0 ? ", " : "", cmd);
                    }
                }
            }
            fputc('\n', out);
        }
    }
    s.stats.rows_outside = bad;
    if (s.fl_on) {
        FrameListStats fs;

        framelist_stats(&fs);
        fprintf(out, "gpu_select: frame list: lists=%u ended whole=%u partial=%u not replayable=%u; largest list: %u entries, %u words "
                "(%u without upload data); ceiling: %u entries, %u words\n", fs.lists, fs.whole, fs.partial, fs.not_replayable,
                fs.max_entries, fs.max_words, fs.max_draw_words, FRAMELIST_MAX_ENTRIES, FRAMELIST_MAX_WORDS);
        if (s.fl_every != 0) {
            fprintf(out, "gpu_select: frame list: drawn again every %u: checked=%u differing=%u not replayable=%u unsure=%u\n", s.fl_every,
                    s.fl.checked, s.fl.differing, s.fl.not_replayable, s.fl.unsure);
        }
    }
    if (s.stats.frames_compared != 0) {
        fprintf(out, "gpu_select: shadow: frames compared=%u (every %u), calls compared=%u; in scope: %u calls, %u pixels differing; "
                "known gaps: %u calls, %u pixels differing; carried in from frames not compared: %u pixels\n", s.stats.frames_compared,
                s.every, s.stats.calls_compared, in_cmds, in_diff, gap_cmds, gap_diff, s.stats.pixels_carried);
        if (bad == 0) {
            fprintf(out, "gpu_select: shadow: inside the tolerance\n");
        } else {
            fprintf(out, "gpu_select: shadow: outside the tolerance: %s\n", outside);
        }
    }
    return bad;
}
