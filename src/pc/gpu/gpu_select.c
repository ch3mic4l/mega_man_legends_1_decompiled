/* The sink switch (gpu_select.h; docs/design-2.0/renderer-plan.md, row V8, "The sink switch").
 *
 * In GPU_SELECT_SOFT, the default, each call below is one call of the software GPU and returns: nothing of this file's own state
 * is read or written on that path but the mode itself (and, for a feature that listens or writes pixels through the switch, the
 * listener's address: "the listeners" below).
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
#define TOL_STEP 1u                 /* 5-bit steps of a channel an interpolated colour may be away */
#define TOL_STEEP 64                /* texels per pixel a texture coordinate may run per texel of step */
#define TOL_STEEP_MAX 64            /* the largest step, in texels */
#define TOL_PAIR_STEP 2             /* the largest step of a quad whose triangles get a move each: at most 25 moves, 600 pairs */
#define MAX_POLY_WORDS 12u          /* the longest polygon command (3Ch..3Fh) */

/* what a GP0 code is judged as */
enum { KIND_NONE, KIND_EXACT, KIND_GOURAUD, KIND_TEXTURED };

/* The drawing kind a command is counted under, beside its GP0 code: the three kinds the plan's rows V4 to V6 brought (dithering, the
 * texture window, lines) have rows of their own, so that the report can say whether each one came at all. Every kind is judged
 * (compare, row_outside), with the tolerance its GP0 code has in the renderer's reference test (src/pc/gpuvk/vkcmp.c: a line and a
 * rectangle exact, a polygon by its interpolation, pixel by pixel (judge), dithered or under a window or not). */
enum { SCOPE_IN, SCOPE_DITHER, SCOPE_WINDOW, SCOPE_LINES, SCOPE_COUNT };

static const char *const scope_name[SCOPE_COUNT] = {"", " under dithering", " under a texture window", ""};
static const char *const kind_name[SCOPE_COUNT] = {"", "dithered polygons", "textured under a texture window", "lines"};

/* What a command draws with beside its row's kind (m7-shadowscope20a): a row is the command's code and one of the kinds above, and
 * neither says which of the four semi-transparency modes a semi-transparent command took nor whether the mask bit was set or
 * checked. Counted per command (seen) and per compared call that holds such a command (judged); the report has one line each. */
enum { FEAT_SEMI_0, FEAT_SEMI_1, FEAT_SEMI_2, FEAT_SEMI_3, FEAT_MASK_SET, FEAT_MASK_CHECK, FEAT_DITHER_LINE, FEAT_COUNT };

static const char *const feat_name[FEAT_COUNT] = {
    "semi-transparency mode 0", "semi-transparency mode 1", "semi-transparency mode 2", "semi-transparency mode 3",
    "mask bit set while drawing", "mask bit checked while drawing", "dithered lines",
};

typedef struct {
    u32 commands;       /* seen */
    u32 compared;       /* compared calls charged to this class: the class of a call's first drawing command */
    u32 held;           /* commands of this class in a compared call, whichever place they have in it, that can draw there */
    u32 nodraw;         /* shadow mode: commands of this class with no pixel inside the drawing area (never held) */
    int far_named;      /* its first far pixels were printed */
    int nodraw_named;   /* its first command with no pixel was printed */
    u32 with_diff;
    u32 touched;        /* pixels the software GPU changed (the whole rectangle for a fill, an upload and a copy) */
    u32 differing;
    u32 far;            /* interpolated classes: differing pixels that are not near (judge) */
    u32 unjudged;       /* interpolated classes: differing pixels judge could not be asked about (compare): no verdict */
    u32 step;           /* largest channel difference in 5-bit steps */
} Row;

typedef struct {
    u32 x, y, w, h;     /* inside VRAM, w and h > 0 */
} Box;

/* shadow mode: pixels a listener wrote into the software VRAM while the software GPU took the call (gpu_select_write_rect), kept
 * with their place in the call, for the Vulkan side of the same call (vk_feed) */
typedef struct {
    u32 at;             /* the word of the call the software GPU stood at (gpu_soft_gp0_at) */
    int after;          /* written when the upload data taken there was complete (GPU_UPLOAD_END): it goes behind that data */
    Box box;            /* w 0: done */
    u32 px;             /* its pixels: patch_px[px...] */
} Patch;

#define PATCHES 64u

static struct {
    GpuSelectMode mode;
    int vk_started;
    int installed;          /* gpu_select_install was called */
    int unseen;             /* gpu_select_set_unseen */
    int reported;           /* the exit report is registered */
    u32 every;
    int comparing;          /* shadow mode: this frame is compared */
    u32 cmp_frame;          /* its number (stats.frames when it began) */
    u32 stray_events;       /* times pixels were found outside every compared call (compare_carried) */
    u32 stray_last[6];      /* the last find: frame, pixels, and the box round them: x, y, w, h */
    u32 stray_first[6];     /* the first */
    int stray_trace;        /* PC_GPUSELECT_STRAY: asked after every compared call too (slow), each find printed with its call */
    int first_named;        /* the first difference was printed */
    u32 xfer_left;          /* shadow mode: data words the Vulkan GPU's own GP0(A0h) upload still waits for (0: it has none) */
    Box xfer_box;
    int up_live;            /* up_words holds the words [up_first, up_end) of the upload the software GPU waits in */
    u32 up_first, up_end;
    int mirror_fresh;       /* GPU_SELECT_VULKAN: `mirror` is the Vulkan VRAM as it is now */
    u32 j_used;             /* words of `journal` */
    int j_big;              /* a call did not fit the journal: the picture is read back right after it */
    int in_call;            /* a GP0 call is under way in shadow_call / vulkan_call */
    u32 call_pos;           /* GPU_SELECT_VULKAN, in a call: the word of the call the Vulkan side has reached (else ~0) */
    GpuSelectWatch watch;   /* the listeners (gpu_select.h) */
    int watch_placing;
    GpuSelectPacketFn packet_before, packet_after;
    void *packet_user;
    int soft_holds;         /* gpu_select_hold_soft_pixels */
    int soft_part;          /* shadow mode: the software GPU is taking the call (a listener's write is a patch) */
    int watch_event;        /* the event the watch is being told (a GpuWrite), -1 outside one */
    int oracle;             /* GPU_SELECT_VULKAN: the software GPU draws one command in its own VRAM for watch_exact */
    u32 n_patch;            /* shadow mode: the patches of the call under way */
    u32 patch_px_used;
    int patch_lost;         /* one did not fit: the whole software VRAM goes over at the end of the call, counted as late */
    u32 call_patches;       /* shadow mode: the listener's writes the call under way got */
    int up_cmp;             /* shadow mode: uploads of the Vulkan GPU's own became complete in this compared call (up_cmp_box) */
    Box up_cmp_box;
    u32 up_cmp_feats;       /* the features of those uploads (feats_of) */
    u32 feat_seen[FEAT_COUNT];      /* commands with the feature, in every frame */
    u32 feat_judged[FEAT_COUNT];    /* compared calls that hold such a command */
    u32 reads_seen;         /* GP0(C0h) commands, in every mode; these three count from the start of a session, as the rows do */
    int fl_on;              /* the frame lists are kept (vk/framelist.h; gpu_select_framelist) */
    u32 fl_every;           /* not 0: every fl_every-th list is drawn again at its flip and compared with the direct run */
    const u32 *fl_source;   /* the words of the ordering-table packet the call in hand came in, or NULL */
    u32 fl_flips;           /* flips met since the keeping began */
    int fl_have;            /* fl_begin holds the VRAM the current list began on */
    GpuSelectListCheck fl;
    GpuSelectPolygonFn watch_fn;    /* gpu_select_watch_polygons: NULL (the default), nobody is told */
    void *watch_user;
    const u32 *watch_source;        /* the words of the ordering-table packet the call in hand came in, or NULL (a libgpu call) */
    int watch_layers;
    int watch_live;                 /* the call in hand is the game's input (not a frame list drawn again) */
    GpuSelectMotionFn motion_fn;    /* gpu_select_draw_motion: NULL (the default), nobody is asked */
    void *motion_user;
    GpuSelectExactFn exact_fn;      /* gpu_select_draw_exact: NULL (the default), nobody is asked */
    void *exact_user;
    GpuSelectStats stats;
    Row rows[256][SCOPE_COUNT];
} s;

static u16 mirror[VRAM_PIXELS];         /* GPU_SELECT_VULKAN: the picture's copy of the Vulkan VRAM, as of the journal's start */
static u16 buf_a[VRAM_PIXELS];          /* readbacks */
static u16 buf_b[VRAM_PIXELS];          /* the software VRAM before a compared call */
static u16 buf_c[VRAM_PIXELS];          /* judge: the software VRAM's box after the call */
static u16 buf_d[VRAM_PIXELS];          /* judge: the box with the polygon's outline in black */
static u16 patch_px[VRAM_PIXELS];       /* the pixels of the patches */
static Patch patches[PATCHES];
static u32 diff_at[VRAM_PIXELS];        /* compare: the differing pixels of the box, as indices into it (row by row) */
static u8 diff_near[VRAM_PIXELS];       /* judge: by differing pixel, 1: near */
static u8 covered[VRAM_PIXELS];         /* judge: by pixel of the box, 1: the polygon covers it */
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
#define JOURNAL_PATCH (1u << 30)    /* gpu_select_write_rect: the words `at`, x, y, w, h, then the pixels, two to a word */
#define JOURNAL_COUNT (~(JOURNAL_GP1 | JOURNAL_PATCH))
#define JOURNAL_PATCH_ROOM 4096u    /* words kept free for the patches of the call under way */
static u32 journal[JOURNAL_WORDS];
static GpuSoftState journal_state;

static void select_sink(const u32 *words, u32 count, void *user);

/* ---- the decoder ---------------------------------------------------------------------------------------------------------- */

static s32 sext11(u32 v) {
    return (s32)((v & 0x7FFu) ^ 0x400u) - 0x400;
}

static s32 drawing_coord(u32 word, u32 offset) {
    s32 sum = sext11(word) + sext11(offset);
    return gpu_soft_offset_wrap() ? sext11((u32)sum) : sum;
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
    case 2:     /* lines: exact (vkcmp.c's rule) */
    case 3:
    case 4:
    case 5:
        return KIND_EXACT;
    default:
        return KIND_NONE;
    }
}

/* The drawing kind of a command under the environment `env` (SCOPE_IN: none of the three). */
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

/* The features (a mask of 1 << FEAT_*) of the command at w[0], `n` words long, under the environment `env`. The semi-transparency
 * mode of a textured polygon is its own texture page's (the upper half of its second vertex's U/V word, bits 5-6), of anything
 * else the draw mode's (GP0(E1h) bits 5-6). The mask setting (GP0(E6h): bit 0 set, bit 1 check) holds for polygons, lines,
 * rectangles, copies and uploads; a fill ignores it and a read writes nothing. */
static u32 feats_of(const u32 *w, u32 n, const u32 *env) {
    u32 cmd = w[0] >> 24;
    u32 group = cmd >> 5;
    u32 feats = 0;

    if (group < 1 || group > 5) {
        return 0;
    }
    if (group <= 3 && (cmd & 0x02u) != 0) {
        u32 mode = (env[0] >> 5) & 3u;

        if (group == 1 && (cmd & 0x04u) != 0) {
            u32 at = 4u + ((cmd >> 4) & 1u);

            mode = at < n ? (w[at] >> 21) & 3u : mode;
        }
        feats |= 1u << (FEAT_SEMI_0 + mode);
    }
    if (group == 2 && (env[0] & 0x200u) != 0) {
        feats |= 1u << FEAT_DITHER_LINE;
    }
    feats |= (env[5] & 1u) != 0 ? 1u << FEAT_MASK_SET : 0u;
    feats |= (env[5] & 2u) != 0 ? 1u << FEAT_MASK_CHECK : 0u;
    return feats;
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

/* The pixels a polygon, rectangle or line can reach: the box of its corners, cut to the drawing area. `wrapped` 0: the corners
 * come without the drawing offset, which is added here (a rectangle: gpu_soft.c's exec_rect adds it and wraps nothing). 1: they
 * hold it already, following both renderers (R14 unless Fix flicker is on). */
static Span span_clip(s32 x0, s32 y0, s32 x1, s32 y1, const u32 *env, int wrapped) {
    Span a = {0, 0, 0, 0, 0};
    s32 ox = wrapped ? 0 : sext11(env[4]), oy = wrapped ? 0 : sext11(env[4] >> 11);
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
            x = drawing_coord(w[i], env[4]);
            y = drawing_coord(w[i] >> 16, env[4] >> 11);
            x0 = x < x0 ? x : x0;
            y0 = y < y0 ? y : y0;
            x1 = x > x1 ? x : x1;
            y1 = y > y1 ? y : y1;
        }
        if (x0 <= x1) {
            a = span_clip(x0, y0, x1, y1, env, 1);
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
            a = span_clip(x, y, x + rw - 1, y + rh - 1, env, 0);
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

/* ---- the listeners: the write watch and a feature's own pixels (gpu_select.h) ---------------------------------------------- */

/* The software GPU's watch, while it draws (GPU_SELECT_SOFT and GPU_SELECT_SHADOW): its calls go on as they come. */
static void soft_watch(u16 *ram, GpuWrite event, u32 x, u32 y, u32 w, u32 h) {
    (void)ram;
    if (s.watch != NULL && !(event == GPU_WATCH_START && s.watch_placing)) {
        int outer = s.watch_event;

        s.watch_event = (int)event;
        s.watch(event, x, y, w, h);
        s.watch_event = outer;
    }
}

/* after the watch or the mode changed: the software GPU reports while it draws; in GPU_SELECT_VULKAN vk_feed does (watch_command) */
static void watch_place(void) {
    s.watch_placing = 1;
    gpu_soft_watch(s.watch != NULL && s.mode != GPU_SELECT_VULKAN ? soft_watch : NULL);
    s.watch_placing = 0;
}

/* watch_exact's watch: the software GPU's own reports of the one command, passed on as they come */
static void oracle_watch(u16 *ram, GpuWrite event, u32 x, u32 y, u32 w, u32 h) {
    (void)ram;
    if (event != GPU_WATCH_START && s.watch != NULL) {
        s.watch(event, x, y, w, h);
    }
}

/* GPU_SELECT_VULKAN: the report of a polygon, a line or a rectangle whose box `b` reaches the watched corner (x >= 960, y >= 256:
 * gpu_soft.c's put test), pixel for pixel as the original renderer makes it, because the original renderer makes it: the software
 * GPU, whose VRAM holds nothing in this mode (it draws nothing; a change of mode and a fallback write all of it), gets the Vulkan
 * VRAM as it is before the command, the environment the command meets, and draws that one command with the watch set. Its state
 * ends where it was (the end of the call, which it has decoded already), its tap and observer hear nothing. So a command that only
 * comes near the corner reports nothing, and one whose texture is transparent there reports nothing either. A listener's own write
 * from inside the report (gpu_select_write_rect) goes into that VRAM too, as it would on the original renderer. If the Vulkan VRAM
 * cannot be read the pixels are not known: the part of the box in the corner is reported as written (the listener then drops what
 * it had put there; the failed read ends the mode at the end of the call: failed). */
static void watch_exact(const u32 *w, u32 n, const u32 *env, const Box *b) {
    static u16 now_px[VRAM_PIXELS];
    GpuSoftState now;

    if (!vkback_read(0, 0, VW, VH, now_px)) {
        u32 x = b->x > 960u ? b->x : 960u, y = b->y > 256u ? b->y : 256u;

        s.watch(GPU_WRITE, x, y, b->x + b->w - x, b->y + b->h - y);
        return;
    }
    gpu_soft_state_get(&now);
    gpu_soft_set_quiet(1);
    gpu_soft_write_vram(0, 0, VW, VH, now_px);
    gpu_soft_gp1(0x01u << 24);          /* the call may have ended inside an upload: the command is not its data */
    (void)gpu_soft_gp0(env, 6);
    gpu_soft_set_drawing(1);
    s.oracle = 1;
    gpu_soft_watch(oracle_watch);
    (void)gpu_soft_gp0(w, n);
    gpu_soft_watch(NULL);
    s.oracle = 0;
    gpu_soft_set_drawing(0);
    gpu_soft_state_set(&now);
    gpu_soft_set_quiet(0);
}

/* GPU_SELECT_VULKAN: the software GPU rasterizes nothing and so reports nothing; this is its report, made from the command before
 * the Vulkan side runs it: a fill's, a copy's and an upload's rectangle as gpu_soft.c gives them (exec_fill, exec_vram_copy, the
 * decoder's case 5: it reports those by their rectangle too); a polygon's, a line's and a rectangle's pixels in the watched corner
 * one by one (watch_exact), asked for only when its box reaches the corner (no pixel of it lies outside its box: span_clip). */
static void watch_command(const u32 *w, u32 n, const u32 *env) {
    u32 cmd = w[0] >> 24, group = cmd >> 5;

    if (s.watch == NULL || s.mode != GPU_SELECT_VULKAN) {
        return;
    }
    if (cmd == 0x02) {
        s.watch(GPU_WRITE, w[1] & 0x3F0u, (w[1] >> 16) & 0x1FFu, ((w[2] & 0x3FFu) + 0xFu) & ~0xFu, (w[2] >> 16) & 0x1FFu);
    } else if (group == 4) {
        s.watch(GPU_WRITE, w[2] & 0x3FFu, (w[2] >> 16) & 0x1FFu, xfer_w(w[3]), xfer_h(w[3]));
    } else if (group == 5) {
        s.watch((env[5] & 3u) != 0 ? GPU_WRITE : GPU_UPLOAD_BEGIN, w[1] & 0x3FFu, (w[1] >> 16) & 0x1FFu, xfer_w(w[2]), xfer_h(w[2]));
    } else if (group >= 1 && group <= 3) {
        Span a = command_span(w, n, env);
        Box b;

        if (span_box(&a, &b) && b.x + b.w > 960u && b.y + b.h > 256u) {
            watch_exact(w, n, env, &b);
        }
    }
}

void gpu_select_watch(GpuSelectWatch watch) {
    s.watch = watch;
    if (s.mode != GPU_SELECT_VULKAN) {
        gpu_soft_watch(watch != NULL ? soft_watch : NULL);      /* the software GPU says GPU_WATCH_START */
        return;
    }
    gpu_soft_watch(NULL);
    if (watch != NULL) {
        watch(GPU_WATCH_START, 0, 0, VW, VH);
    }
}

int gpu_select_read_rect(u32 x, u32 y, u32 w, u32 h, u16 *out) {
    u32 row;

    if (w == 0 || h == 0 || x + w > VW || y + h > VH) {
        return 0;
    }
    if (s.mode == GPU_SELECT_VULKAN && s.in_call) {     /* inside a call: the Vulkan VRAM as the call's commands so far left it */
        return vkback_read(x, y, w, h, out);
    }
    {
        const u16 *px = gpu_select_vram();

        for (row = 0; row < h; row++) {
            memcpy(out + row * w, px + (y + row) * VW + x, w * sizeof(u16));
        }
    }
    return 1;
}

static void journal_patch(u32 x, u32 y, u32 w, u32 h, const u16 *in);
static int failed(void);

/* A listener's pixels in the kept frame list, at the place where the Vulkan VRAM gets them: they are no input of the game, but a
 * list drawn again without them is not the direct run. An upload that sets and heeds no mask bit, as gpu_select_write_rect does. */
static void list_pixels(u32 x, u32 y, u32 w, u32 h, const u16 *in) {
    static const u32 plain[6] = {0xE1000000u, 0xE2000000u, 0xE3000000u, 0xE4000000u, 0xE5000000u, 0xE6000000u};
    static u32 packed[VRAM_PIXELS / 2];
    u32 n = (w * h + 1u) / 2u;

    if (!s.fl_on) {
        return;
    }
    packed[n - 1u] = 0;
    memcpy(packed, in, w * h * sizeof(u16));
    framelist_upload(plain, x, y, w, h, 0, packed, n);
}

/* shadow mode, the Vulkan side of a call (vk_feed) at the word `at`: the pixels a listener wrote while the software GPU stood
 * there go to the Vulkan VRAM now, with the values it wrote: before the command at `at` (`after` 0: the software GPU's watch is
 * told before the command's pixels are stored), or behind the upload data taken from `at` that completed the upload (`after` 1).
 * So a later command of the same call samples them on both sides, in a frame that is compared and in one that is not. */
static void patch_apply(u32 at, int after) {
    u32 i;

    for (i = 0; i < s.n_patch; i++) {
        Patch *p = &patches[i];

        if (p->box.w != 0 && p->at == at && p->after == after) {
            (void)vkback_write(p->box.x, p->box.y, p->box.w, p->box.h, patch_px + p->px);
            list_pixels(p->box.x, p->box.y, p->box.w, p->box.h, patch_px + p->px);
            p->box.w = 0;
        }
    }
}

/* The end of the Vulkan side of a call: no patch may be left. One that is (its place was not met, or it did not fit the list) is
 * written now, too late for the commands behind its place, and counted: the report then gives no verdict (patches_late). */
static void patch_rest(void) {
    u32 i, late = 0;

    for (i = 0; i < s.n_patch; i++) {
        const Patch *p = &patches[i];

        if (p->box.w != 0) {
            (void)vkback_write(p->box.x, p->box.y, p->box.w, p->box.h, patch_px + p->px);
            list_pixels(p->box.x, p->box.y, p->box.w, p->box.h, patch_px + p->px);
            late++;
        }
    }
    if (s.patch_lost) {
        (void)vkback_write(0, 0, VW, VH, gpu_soft_vram());
        list_pixels(0, 0, VW, VH, gpu_soft_vram());
        late++;
    }
    s.stats.patches_late += late;
    s.n_patch = 0;
    s.patch_px_used = 0;
    s.patch_lost = 0;
}

int gpu_select_write_rect(u32 x, u32 y, u32 w, u32 h, const u16 *in) {
    if (w == 0 || h == 0 || x + w > VW || y + h > VH) {
        return 0;
    }
    if (s.mode != GPU_SELECT_VULKAN) {
        gpu_soft_write_vram(x, y, w, h, in);
    }
    if (s.mode == GPU_SELECT_SHADOW) {
        if (!s.soft_part) {
            (void)vkback_write(x, y, w, h, in);
            list_pixels(x, y, w, h, in);
            if (!s.in_call) {
                (void)failed();
            }
        } else if (s.n_patch < PATCHES && w * h <= VRAM_PIXELS - s.patch_px_used) {
            Patch *b = &patches[s.n_patch++];

            b->at = gpu_soft_gp0_at();
            b->after = s.watch_event == (int)GPU_UPLOAD_END;
            b->box.x = x;
            b->box.y = y;
            b->box.w = w;
            b->box.h = h;
            b->px = s.patch_px_used;
            memcpy(patch_px + b->px, in, w * h * sizeof(u16));
            s.patch_px_used += w * h;
            s.call_patches++;
        } else {        /* more than the list holds */
            s.patch_lost = 1;
            s.call_patches++;
        }
    } else if (s.mode == GPU_SELECT_VULKAN) {
        if (s.oracle) {
            gpu_soft_write_vram(x, y, w, h, in);
        }
        (void)vkback_write(x, y, w, h, in);
        list_pixels(x, y, w, h, in);
        s.mirror_fresh = 0;
        journal_patch(x, y, w, h, in);
        if (!s.in_call) {
            if (s.j_big) {
                (void)gpu_select_vram();
            }
            (void)failed();
        }
    }
    return 1;
}

int gpu_select_hold_soft_pixels(int on) {
    if (!on) {
        s.soft_holds -= s.soft_holds > 0;
        return 0;
    }
    if (s.mode == GPU_SELECT_VULKAN) {
        return -1;
    }
    s.soft_holds++;
    return 0;
}

/* with a packet listener: every packet of the ordering table, in every mode */
static void listen_sink(const u32 *words, u32 count, void *user) {
    GpuSelectPacketFn after = s.packet_after;
    void *packet_user = s.packet_user;

    if (s.packet_before != NULL) {
        s.packet_before(words, count, packet_user);
    }
    select_sink(words, count, user);
    if (after != NULL) {
        after(words, count, packet_user);
    }
}

/* the walker's sink as the mode, the packet listener and the polygon watcher ask for it (after gpu_select_install): the software
 * GPU's own when it draws alone and nobody listens or watches, exactly as without this file */
static void sink_place(void) {
    if (!s.installed) {
        return;
    }
    if (s.packet_before != NULL || s.packet_after != NULL) {
        gpu_set_prim_sink(listen_sink, NULL);
    } else if (s.mode == GPU_SELECT_SOFT && s.watch_fn == NULL) {
        gpu_soft_install();
    } else {
        gpu_set_prim_sink(select_sink, NULL);
    }
}

/* the software GPU keeps the flag for both renderers; shadow mode compares full draws */
static void unseen_place(void) {
    gpu_soft_set_unseen(s.unseen && s.mode != GPU_SELECT_SHADOW);
}

void gpu_select_set_unseen(int on) {
    if (s.unseen && !on) {
        gpu_soft_frames_old();
    }
    s.unseen = on != 0;
    unseen_place();
}

int gpu_select_picture_old(void) {
    return gpu_soft_picture_old();
}

void gpu_select_set_packet_listener(GpuSelectPacketFn before, GpuSelectPacketFn after, void *user) {
    s.packet_before = before;
    s.packet_after = after;
    s.packet_user = user;
    sink_place();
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
    if (count + 1u + JOURNAL_PATCH_ROOM > JOURNAL_WORDS - s.j_used) {
        s.mirror_fresh = 0;
        (void)gpu_select_vram();        /* starts the journal again (or falls back) */
        if (s.mode != GPU_SELECT_VULKAN) {
            return;
        }
        if (count + 1u + JOURNAL_PATCH_ROOM > JOURNAL_WORDS) {
            s.j_big = 1;
            return;
        }
    }
    journal[s.j_used++] = head | count;
    memcpy(journal + s.j_used, words, count * sizeof(u32));
    s.j_used += count;
}

/* GPU_SELECT_VULKAN: a listener's pixels (gpu_select_write_rect) are input like any other, at their own place: behind the GP0 call
 * under way with the word of it the Vulkan side had reached (`at`: the software GPU draws the call up to there, then the pixels,
 * then the rest), or, outside a call, behind what came before. One that does not fit (journal_add keeps JOURNAL_PATCH_ROOM free for
 * a call's own) has the picture read back instead: at once outside a call, right after the call inside one. */
static void journal_patch(u32 x, u32 y, u32 w, u32 h, const u16 *in) {
    u32 n = 5u + (w * h + 1u) / 2u;

    if (s.j_big) {
        return;
    }
    if (n + 1u > JOURNAL_WORDS - s.j_used) {
        s.j_big = 1;
        return;
    }
    journal[s.j_used++] = JOURNAL_PATCH | n;
    journal[s.j_used] = s.in_call ? s.call_pos : ~0u;
    journal[s.j_used + 1] = x;
    journal[s.j_used + 2] = y;
    journal[s.j_used + 3] = w;
    journal[s.j_used + 4] = h;
    journal[s.j_used + n - 1u] = 0;
    memcpy(journal + s.j_used + 5, in, w * h * sizeof(u16));
    s.j_used += n;
}

static void patch_replay(const u32 *p) {
    memcpy(buf_a, p + 5, p[3] * p[4] * sizeof(u16));
    gpu_soft_write_vram(p[1], p[2], p[3], p[4], buf_a);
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
    gpu_soft_set_unseen(0);     /* the journal may begin before the run nobody sees: all of it is drawn (fall_back sets the flag again) */
    while (i < s.j_used) {
        u32 head = journal[i++], n = head & JOURNAL_COUNT;

        if (head & JOURNAL_GP1) {
            gpu_soft_gp1(journal[i]);
        } else if (head & JOURNAL_PATCH) {
            patch_replay(journal + i);
        } else {        /* a GP0 call, cut where a listener wrote pixels (a cut falls between two commands or behind an upload's data) */
            u32 pos = 0, next = i + n;

            while (next < s.j_used && (journal[next] & JOURNAL_PATCH) != 0) {
                const u32 *p = journal + next + 1;
                u32 at = p[0] < n ? p[0] : n;

                if (at > pos) {
                    (void)gpu_soft_gp0(journal + i + pos, at - pos);
                    pos = at;
                }
                patch_replay(p);
                next += 1u + (journal[next] & JOURNAL_COUNT);
            }
            if (pos < n) {
                (void)gpu_soft_gp0(journal + i + pos, n - pos);
            }
            i = next;
            continue;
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

static GpuModeChanged mode_changed;

void gpu_select_on_mode(GpuModeChanged changed) {
    mode_changed = changed;
    if (changed) changed(s.mode);
}

static GpuHistoryReset forget_corners;

void gpu_select_on_history_reset(GpuHistoryReset forget) {
    forget_corners = forget;
}

static void set_active_mode(GpuSelectMode mode) {
    if (forget_corners != NULL) forget_corners();
    s.mode = mode;
    if (mode_changed) mode_changed(mode);
}

/* Replay the journal under the previous drawing rule before changing the default. */
static void fall_back(void) {
    const char *why = vkback_error();

    fprintf(stderr, "pc_game: Vulkan stopped: %s; using the original renderer\n", why != NULL ? why : "unknown failure");
    if (s.mode == GPU_SELECT_VULKAN) {
        journal_replay();
    } else if (s.comparing) {       /* a compared frame cut short: what it left over was never asked (frame_end) */
        s.stats.ends_unread++;
        s.comparing = 0;
    }
    set_active_mode(GPU_SELECT_SOFT);
    s.xfer_left = 0;
    s.up_live = 0;
    s.n_patch = 0;
    s.patch_px_used = 0;
    s.patch_lost = 0;
    s.stats.fallbacks++;
    if (s.fl_on) {
        framelist_drop();
    }
    stop_vulkan();
    sink_place();
    watch_place();
    unseen_place();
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

/* What a compared call holds, for the judgment of its pixels (call_span fills it). */
typedef struct {
    u32 draws;          /* its drawing commands (uploads apart) */
    int plain;          /* every word of it was decoded, and none belongs to an upload */
    const u32 *words;   /* the first drawing command, its words and the environment it meets */
    u32 n;
    u32 env[6];
    u32 feats;          /* the features of all its drawing commands (feats_of) */
} CallInfo;

/* 1 when the two pixels have the same mask bit and no 5-bit channel is more than `tol` steps away (vkcmp.c: near_px) */
static int near_px(u32 a, u32 b, u32 tol) {
    u32 k;

    if (((a ^ b) & 0x8000u) != 0) {
        return 0;
    }
    for (k = 0; k < 15; k += 5) {
        u32 ca = (a >> k) & 31u, cb = (b >> k) & 31u;

        if ((ca > cb ? ca - cb : cb - ca) > tol) {
            return 0;
        }
    }
    return 1;
}

/* The rates of the two texture coordinates of the textured polygon `words` (code `cmd`), in whole texels per pixel: rate[0] the
 * larger of |du/dx| and |du/dy|, rate[1] of |dv/dx| and |dv/dy|, over its triangles (vkcmp.c: tex_rates). The vertices are taken
 * where the polygon is drawn: with the drawing offset of `env`, each sum wrapped only under R14 (span_clip); the reference test
 * draws without an offset, where that is the vertex as it came. */
static void tex_rates(u32 cmd, const u32 *words, const u32 *env, long long rate[2]) {
    u32 gouraud = (cmd >> 4) & 1u, nv = (cmd & 0x08u) ? 4u : 3u, idx = 1, v, t;
    s32 x[4], y[4], a[2][4];

    rate[0] = rate[1] = 0;
    for (v = 0; v < nv; v++) {
        idx += (v > 0 && gouraud) + 1u;     /* past the vertex's colour word and its position word */
        x[v] = drawing_coord(words[idx - 1], env[4]);
        y[v] = drawing_coord(words[idx - 1] >> 16, env[4] >> 11);
        a[0][v] = (s32)(words[idx] & 0xFFu);
        a[1][v] = (s32)((words[idx] >> 8) & 0xFFu);
        idx++;
    }
    for (t = 0; t + 3 <= nv; t++) {
        long long x1 = x[t + 1] - x[t], y1 = y[t + 1] - y[t], x2 = x[t + 2] - x[t], y2 = y[t + 2] - y[t];
        long long area = x1 * y2 - y1 * x2;
        u32 k;

        if (area == 0) {
            continue;
        }
        area = area < 0 ? -area : area;
        for (k = 0; k < 2; k++) {
            long long a1 = a[k][t + 1] - a[k][t], a2 = a[k][t + 2] - a[k][t];
            long long gx = a1 * y2 - a2 * y1, gy = a2 * x1 - a1 * x2;

            gx = (gx < 0 ? -gx : gx) / area;
            gy = (gy < 0 ? -gy : gy) / area;
            rate[k] = gx > rate[k] ? gx : rate[k];
            rate[k] = gy > rate[k] ? gy : rate[k];
        }
    }
}

/* the step, in texels, a coordinate that runs `rate` texels per pixel is given (vkcmp.c: tex_step) */
static s32 tex_step(long long rate) {
    long long step = rate <= TOL_STEEP ? 1 : (rate + TOL_STEEP - 1) / TOL_STEEP;

    return (s32)(step > TOL_STEEP_MAX ? TOL_STEEP_MAX : step);
}

/* the software VRAM's `box`, row by row */
static void box_get(const Box *box, u16 *out) {
    const u16 *soft = gpu_soft_vram();
    u32 y;

    for (y = 0; y < box->h; y++) {
        memcpy(out + y * box->w, soft + (box->y + y) * VW + box->x, box->w * sizeof(u16));
    }
}

/* The verdict of the differing pixels diff_at[0..n) of the one interpolated polygon a compared call drew (`info`), as the
 * renderer's reference test gives it (src/pc/gpuvk/vkcmp.c: coverage, far_pixels): returns how many are FAR. `before` is the
 * software VRAM's `box` before the call and `vk` the Vulkan VRAM's now, row by row. A pixel is NEAR when the polygon covers it and
 * the Vulkan pixel has the mask bit and, within `tol` 5-bit steps a channel (TOL_STEP for a Gouraud colour or a Gouraud modulated
 * texture, else 0), the colour of the pixel the software GPU draws there: as the command came, or, for a textured polygon, with
 * the texel of every pixel moved by a whole number of texels inside the coordinates' range 0..255 (gpu_soft_set_texel_move), u by
 * at most S_u and v by at most S_v (1, or more on a steep polygon: tex_step), or, for a quad whose steps are at most
 * TOL_PAIR_STEP, with a move within the steps for each of its two triangles (gpu_soft_set_texel_move_second). Coverage: the software GPU draws the polygon's
 * outline flat and opaque, in black and in white, without the mask test; the pixels the two pictures differ in are the ones it covers. So a differing pixel beside the polygon, a
 * wrong mask bit and a colour no texel within the step gives are far, whatever their share.
 *
 * The software GPU draws all of that itself, from `before`, in its own VRAM, which is put back as it was found, like its state; its
 * tap, its observer and its write watch hear nothing of it. The polygon draws nowhere outside `box` (span_clip), so the box is all
 * that has to be put back. */
static u32 judge(const Box *box, const u16 *before, const CallInfo *info, const u16 *vk, u32 n) {
    const u16 *soft = gpu_soft_vram();
    const u32 *words = info->words;
    u32 count = info->n, cmd = words[0] >> 24;
    u32 tex = (cmd >> 2) & 1u, raw = cmd & 1u, gouraud = (cmd >> 4) & 1u, nv = (cmd & 0x08u) ? 4u : 3u;
    u32 tol = gouraud && !(tex && raw) ? TOL_STEP : 0u, mask_off = 0xE6000000u;
    u32 flat[5], i, v, idx = 1, pass, left = 0, nfar = 0, size = box->w * box->h;
    s32 step[2] = {1, 1}, rings, ring, du, dv;
    long long rate[2];
    GpuSoftState now, at_cmd;

    gpu_soft_state_get(&now);
    gpu_soft_set_quiet(1);
    gpu_soft_watch(NULL);
    box_get(box, buf_c);
    (void)gpu_soft_gp0(info->env, 6);
    gpu_soft_state_get(&at_cmd);
    for (v = 0; v < nv; v++) {
        idx += v > 0 && gouraud;        /* past the vertex's colour word */
        flat[1 + v] = words[idx];
        idx += 1 + tex;                 /* past its position word and its texture word */
    }
    for (pass = 0; pass < 2; pass++) {
        flat[0] = ((cmd & 0x08u) ? 0x28000000u : 0x20000000u) | (pass != 0 ? 0x00FFFFFFu : 0u);
        gpu_soft_state_set(&at_cmd);
        gpu_soft_write_vram(box->x, box->y, box->w, box->h, before);
        (void)gpu_soft_gp0(&mask_off, 1);
        (void)gpu_soft_gp0(flat, 1 + nv);
        if (pass == 0) {
            box_get(box, buf_d);
        }
    }
    for (i = 0; i < size; i++) {
        covered[i] = buf_d[i] != soft[(box->y + i / box->w) * VW + box->x + i % box->w];
    }
    for (i = 0; i < n; i++) {
        u32 k = diff_at[i];

        diff_near[i] = (u8)(covered[k] && near_px(buf_c[k], vk[k], tol));
        left += covered[k] && !diff_near[i];
    }
    if (tex && left != 0) {
        tex_rates(cmd, words, info->env, rate);
        step[0] = tex_step(rate[0]);
        step[1] = tex_step(rate[1]);
        rings = step[0] > step[1] ? step[0] : step[1];
        for (ring = 1; ring <= rings && left != 0; ring++) {
            for (dv = -ring; dv <= ring && left != 0; dv++) {
                for (du = -ring; du <= ring && left != 0; du++) {
                    if ((du != -ring && du != ring && dv != -ring && dv != ring) || du < -step[0] || du > step[0] || dv < -step[1] ||
                        dv > step[1]) {
                        continue;
                    }
                    /* the texel (du, dv) away at every pixel. Not the command with its vertices' coordinates moved: a
                     * coordinate at 0 or 255 cannot move outward, the polygon's texture is then stretched and not moved, and R9's
                     * rounding moves with it (the Cardon triangle of frame 4897: the software GPU takes texel 21 at (248, 457),
                     * the Vulkan GPU texel 20, and the command with v 0, 31, 16 as 0, 30, 15 gave 19) */
                    gpu_soft_state_set(&at_cmd);
                    gpu_soft_write_vram(box->x, box->y, box->w, box->h, before);
                    gpu_soft_set_texel_move(du, dv);
                    (void)gpu_soft_gp0(words, count);
                    gpu_soft_set_texel_move(0, 0);
                    for (i = 0; i < n; i++) {
                        u32 k = diff_at[i];

                        if (!diff_near[i] && covered[k] &&
                            near_px(soft[(box->y + k / box->w) * VW + box->x + k % box->w], vk[k], tol)) {
                            diff_near[i] = 1;
                            left--;
                        }
                    }
                }
            }
        }
        /* A quad whose steps are at most TOL_PAIR_STEP: each of its two triangles with a move of its own, every pair of two
         * different moves within the steps, for the pixels no single move made near. Where the triangles of a folded quad lie over each other (three
         * sums wrapped under R14: the arena's 2Eh of frame 7615, the town's 2Ch of frame 6295) a pixel holds a texel of each,
         * the second blended over the first or seen through its transparent texels, and each may be a texel apart by itself.
         * A quad may fold without a wrapped sum and be steep by a little: sub-city 1's 2Eh of frame 5916, a sliver whose second
         * triangle runs 66 texels of u a pixel (step 2), with the pixel (68, 120) on the edge both triangles share, half way
         * between two texels in each. A steeper quad gets none: its pairs would be thousands of pictures, and its pixels stay far. */
        if (nv == 4 && step[0] <= TOL_PAIR_STEP && step[1] <= TOL_PAIR_STEP) {
            s32 nu = 2 * step[0] + 1, moves = nu * (2 * step[1] + 1), m1, m2;

            for (m1 = 0; m1 < moves && left != 0; m1++) {
                for (m2 = 0; m2 < moves && left != 0; m2++) {
                    if (m1 == m2) {
                        continue;
                    }
                    gpu_soft_state_set(&at_cmd);
                    gpu_soft_write_vram(box->x, box->y, box->w, box->h, before);
                    gpu_soft_set_texel_move(m1 % nu - step[0], m1 / nu - step[1]);
                    gpu_soft_set_texel_move_second(m2 % nu - step[0], m2 / nu - step[1]);
                    (void)gpu_soft_gp0(words, count);
                    gpu_soft_set_texel_move(0, 0);
                    for (i = 0; i < n; i++) {
                        u32 k = diff_at[i];

                        if (!diff_near[i] && covered[k] &&
                            near_px(soft[(box->y + k / box->w) * VW + box->x + k % box->w], vk[k], tol)) {
                            diff_near[i] = 1;
                            left--;
                        }
                    }
                }
            }
        }
    }
    for (i = 0; i < n; i++) {
        nfar += !diff_near[i];
    }
    gpu_soft_write_vram(box->x, box->y, box->w, box->h, buf_c);
    gpu_soft_state_set(&now);
    gpu_soft_set_quiet(0);
    watch_place();
    return nfar;
}

/* The Vulkan VRAM against the software VRAM over `box`, charged to the class `cmd` / `scope`. `before` (the software VRAM's `box`
 * before the call, row by row) gives the pixels the call changed; NULL: the whole box counts as touched. A differing pixel of an
 * exact class fails its row. One of an interpolated class (a Gouraud or textured polygon) gets its verdict from judge, near or far,
 * when the call is one judge can draw again: one drawing command and nothing else that writes pixels (`info`), no listener's write
 * during it, and nobody recording the software GPU's paint history (the hold). Otherwise it is counted as not judged: neither far
 * nor fine, and the report gives no verdict. The differing rectangle of the Vulkan VRAM is then set to the software result, so
 * that a difference is charged once. */
static int compare(const Box *box, u32 cmd, int scope, const u16 *before, const CallInfo *info, u32 feats) {
    const u16 *soft = gpu_soft_vram();
    Row *row = &s.rows[cmd][scope];
    u32 x, y, differing = 0, touched = 0, far = 0, unjudged = 0, step = 0;
    u32 fx = 0, fy = 0;
    u16 fs = 0, fv = 0;
    int kind = kind_of(cmd);
    int feat;

    if (!vkback_read(box->x, box->y, box->w, box->h, buf_a)) {
        return 0;
    }
    for (feat = 0; feat < FEAT_COUNT; feat++) {
        s.feat_judged[feat] += (feats >> feat) & 1u;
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
                diff_at[differing++] = y * box->w + x;
                step = d > step ? d : step;
            }
        }
    }
    row->compared++;
    row->touched += touched;
    s.stats.calls_compared++;
    if (differing == 0) {
        return 1;
    }
    if (kind == KIND_GOURAUD || kind == KIND_TEXTURED) {
        if (before != NULL && info != NULL && info->draws == 1 && info->plain && info->n <= MAX_POLY_WORDS && s.call_patches == 0 &&
            s.soft_holds == 0) {
            far = judge(box, before, info, buf_a, differing);
            if (far != 0 && !row->far_named) {      /* the class's first far pixels, with the command that drew them */
                u32 i;

                row->far_named = 1;
                for (i = 0; i < differing && diff_near[i]; i++) {
                }
                if (i < differing) {
                    u32 k = diff_at[i], w;

                    fprintf(stderr, "gpu_select: shadow: first far pixels of %02Xh (%s)%s: frame %u, %u far of %u differing in the box "
                            "x=%u y=%u w=%u h=%u, first at (%u, %u) original=0x%04X vulkan=0x%04X; drawing area %08X %08X offset %08X "
                            "draw mode %08X window %08X; command:", cmd, class_name(cmd), scope_name[scope], s.stats.frames, far,
                            differing, box->x, box->y, box->w, box->h, box->x + k % box->w, box->y + k / box->w,
                            (unsigned)soft[(box->y + k / box->w) * VW + box->x + k % box->w], (unsigned)buf_a[k], info->env[2],
                            info->env[3], info->env[4], info->env[0], info->env[1]);
                    for (w = 0; w < info->n; w++) {
                        fprintf(stderr, " %08X", info->words[w]);
                    }
                    fputc('\n', stderr);
                }
            }
        } else {
            unjudged = differing;
        }
    }
    row->with_diff++;
    row->differing += differing;
    row->far += far;
    row->unjudged += unjudged;
    row->step = step > row->step ? step : row->step;
    s.stats.pixels_differing += differing;
    s.stats.pixels_unjudged += unjudged;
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
    return 1;
}

/* The whole Vulkan VRAM against the software VRAM, between two calls: whatever differs now was left by no compared call, and is
 * put right. `was` 1: a compared frame was under way and ends here (the GP1(05h) word behind it, a change of mode, or the report when no frame
 * boundary follows): a difference outside every compared call's box (a pixel drawn beside its command's box, a call that held
 * nothing to compare). Nobody judged it, so it is counted as stray and the report gives no verdict. It is asked there, before a
 * frame that is not compared can add pixels of its own to it: under `shadow:N` with N > 1 the next compared frame could no longer
 * tell the two apart. `was` 0, at the start of a compared frame behind frames that were not compared: what those frames left,
 * counted apart as carried. Returns 0 if the Vulkan VRAM could not be read: nothing is known then, nothing counted here. */
static int compare_carried(int was) {
    const u16 *soft = gpu_soft_vram();
    u32 i, n = 0, x0 = VW, y0 = VH, x1 = 0, y1 = 0;

    if (!vkback_read(0, 0, VW, VH, buf_a)) {
        return 0;
    }
    for (i = 0; i < VRAM_PIXELS; i++) {
        if (buf_a[i] != soft[i]) {
            u32 x = i % VW, y = i / VW;

            n++;
            x0 = x < x0 ? x : x0;
            y0 = y < y0 ? y : y0;
            x1 = x > x1 ? x : x1;
            y1 = y > y1 ? y : y1;
        }
    }
    if (n != 0) {
        if (was) {
            s.stats.pixels_stray += n;
            s.stray_last[0] = s.cmp_frame;
            s.stray_last[1] = n;
            s.stray_last[2] = x0;
            s.stray_last[3] = y0;
            s.stray_last[4] = x1 - x0 + 1u;
            s.stray_last[5] = y1 - y0 + 1u;
            if (s.stray_events++ == 0) {
                memcpy(s.stray_first, s.stray_last, sizeof(s.stray_first));
            }
        } else {
            s.stats.pixels_carried += n;
        }
        (void)vkback_write(0, 0, VW, VH, soft);
    }
    return 1;
}

/* shadow mode: the compared frame under way ends here (see compare_carried). If the Vulkan VRAM cannot be read now, what the frame
 * left over is not known: counted (ends_unread), the report gives no verdict, and 0 is returned. A failure that ends shadow mode
 * in a compared frame counts the same way (fall_back). */
static int frame_end(void) {
    int ok = 1;

    if (s.mode == GPU_SELECT_SHADOW && s.comparing) {
        ok = compare_carried(1);
        if (!ok) {
            s.stats.ends_unread++;
        }
        s.comparing = 0;
    }
    return ok;
}

/* ---- the Vulkan side of one GP0 call --------------------------------------------------------------------------------------- */

/* What the call draws, for shadow mode's comparison: the union of its drawing commands' boxes and the class of the first one, from
 * the environment `env0` and the upload `up0` the call meets. Changes nothing. Returns 0 when the call draws nothing that can be
 * compared now (an upload is compared in the call that completes its data: vk_feed, shadow_call). `info`: what judge needs.
 * `book` 1 (the same walk again, when the call's box has been compared): every drawing command of the call with a pixel inside
 * the drawing area is counted as held by a compared call, in its own row (Row.held). A call is charged to its first command's
 * class, and the game sends lines behind other commands in one call: by `compared` alone the Cardon scene's 1040 lines had been
 * `none in a compared call` although every one of their pixels was compared (m7-shadowscope20a). */
static int call_span(const u32 *words, u32 count, const u32 *env0, const GpuSoftXfer *up0, Span *out, u32 *cmd_out, int *scope_out,
                     CallInfo *info, int book) {
    u32 env[6];
    u32 i = 0, left = up_left(up0);
    int found = 0;

    memcpy(env, env0, sizeof(env));
    memset(out, 0, sizeof(*out));
    memset(info, 0, sizeof(*info));
    info->plain = 1;
    while (i < count) {
        u32 cmd, n;

        if (left != 0) {
            n = left < count - i ? left : count - i;
            left -= n;
            i += n;
            info->plain = 0;
            continue;
        }
        n = command_words(words + i, count - i);
        if (n == 0) {
            info->plain = 0;
            break;
        }
        cmd = words[i] >> 24;
        if ((cmd >> 5) == 5) {
            left = (xfer_w(words[i + 2]) * xfer_h(words[i + 2]) + 1u) / 2u;
            info->plain = 0;
        } else if (kind_of(cmd) != KIND_NONE) {
            Span a = command_span(words + i, n, env);
            Box own;
            int draws_here = span_box(&a, &own) != 0;   /* a pixel of its own inside the drawing area: the rule of `held` */

            if (book) {     /* the call was compared: each of its commands that can draw was in what was compared */
                s.rows[cmd][scope_of(cmd, env)].held += draws_here;
            }
            span_add(out, &a);
            info->draws++;
            /* a feature is judged by a command whose own span is compared: a dithered line parked outside the drawing area behind
             * a rectangle had its feature booked as judged by the rectangle's pixels (m7-shadowscope20a r1 review, finding 2) */
            if (draws_here) {
                info->feats |= feats_of(words + i, n, env);
            }
            if (!found) {
                found = 1;
                *cmd_out = cmd;
                *scope_out = scope_of(cmd, env);
                info->words = words + i;
                info->n = n;
                memcpy(info->env, env, sizeof(env));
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
        u32 cmd, n, group, feats;
        int feat;

        if (up.active) {
            int own = s.xfer_left != 0;

            if (s.mode == GPU_SELECT_SHADOW) {
                patch_apply(i, 0);
            }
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
                } else if (s.comparing) {       /* compared when the call is over, as the software VRAM it is compared with is */
                    Box *u = &s.up_cmp_box;

                    if (!s.up_cmp) {
                        *u = s.xfer_box;
                    } else {
                        u32 x1 = u->x + u->w > s.xfer_box.x + s.xfer_box.w ? u->x + u->w : s.xfer_box.x + s.xfer_box.w;
                        u32 y1 = u->y + u->h > s.xfer_box.y + s.xfer_box.h ? u->y + u->h : s.xfer_box.y + s.xfer_box.h;

                        u->x = u->x < s.xfer_box.x ? u->x : s.xfer_box.x;
                        u->y = u->y < s.xfer_box.y ? u->y : s.xfer_box.y;
                        u->w = x1 - u->x;
                        u->h = y1 - u->y;
                    }
                    s.up_cmp = 1;
                    s.up_cmp_feats |= ((env[5] & 1u) != 0 ? 1u << FEAT_MASK_SET : 0u) | ((env[5] & 2u) != 0 ? 1u << FEAT_MASK_CHECK : 0u);
                }
                if (s.mode == GPU_SELECT_SHADOW) {      /* what a listener wrote when it heard the upload was complete */
                    patch_apply(i, 1);
                }
                up.active = 0;
                s.up_live = 0;
                s.xfer_left = 0;
                s.call_pos = i + n;
                if (s.watch != NULL && s.mode == GPU_SELECT_VULKAN && (env[5] & 3u) == 0) {     /* gpu_soft.c: wr_feed */
                    s.watch(GPU_UPLOAD_END, up.x, up.y, up.w, up.h);
                }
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
        if (kind_of(cmd) != KIND_NONE) {
            int scope = scope_of(cmd, env);

            s.rows[cmd][scope].commands++;
            s.stats.gap_dither += scope == SCOPE_DITHER;
            s.stats.gap_window += scope == SCOPE_WINDOW;
            s.stats.gap_lines += scope == SCOPE_LINES;
            if (s.mode == GPU_SELECT_SHADOW && group != 5) {
                Span a = command_span(words + i, n, env);
                Box own;

                s.rows[cmd][scope].nodraw += span_box(&a, &own) == 0;
                if (!s.rows[cmd][scope].nodraw_named && span_box(&a, &own) == 0) {  /* said once a class, with the command */
                    u32 k;

                    s.rows[cmd][scope].nodraw_named = 1;
                    fprintf(stderr, "gpu_select: shadow: first command with no pixel of %02Xh (%s)%s: frame %u; drawing area %08X "
                            "%08X offset %08X; command:", cmd, class_name(cmd), scope_name[scope], s.stats.frames, env[2], env[3],
                            env[4]);
                    for (k = 0; k < n && k < 12u; k++) {
                        fprintf(stderr, " %08X", words[i + k]);
                    }
                    fputc('\n', stderr);
                }
            }
        }
        for (feat = 0, feats = feats_of(words + i, n, env); feat < FEAT_COUNT; feat++) {
            s.feat_seen[feat] += (feats >> feat) & 1u;
        }
        s.reads_seen += group == 6;
        s.call_pos = i;
        if (s.mode == GPU_SELECT_SHADOW) {
            patch_apply(i, 0);
        }
        watch_command(words + i, n, env);
        /* kept behind what a listener has just written: those pixels were there before the command's (list_pixels) */
        if (s.fl_on) {
            framelist_command(env, words + i, n, s.fl_source != NULL ? s.fl_source + i : NULL);
            FrameListEntry *kept = framelist_last();
            if (kept) kept->unseen = s.unseen;
        }
        if (s.watch_live && s.watch_layers && s.mode == GPU_SELECT_VULKAN && (group == 2 || group == 3)) {
            u32 hit[4] = {0};
            if (s.watch_source) s.watch_fn(s.watch_user, s.watch_source + i, words + i, n, hit);
            vkback_projected(s.watch_source ? hit[0] != 0 : -1);
        }
        if (s.watch_live && group == 1) {
            /* the polygon's ids (plan row P2) go into its entry, when the list kept one; the drawing task (P3) takes them here too */
            FrameListEntry *e = s.fl_on ? framelist_last() : NULL;
            u32 record[4] = {0, 0, 0, 0};

            s.watch_fn(s.watch_user, s.watch_source != NULL ? s.watch_source + i : NULL, words + i, n, record);
            if (s.mode == GPU_SELECT_VULKAN && s.watch_source != NULL) {
                vkback_projected(record[0] || record[1] || record[2] || record[3]);
            }
            if (e != NULL) {
                memcpy(e->record, record, sizeof(record));
            }
            GpuVkCorner at[4];
            int placed = 0;

            if (s.exact_fn != NULL && s.mode == GPU_SELECT_VULKAN) {    /* plan row P3: this one polygon's exact corners */
                if (s.exact_fn(s.exact_user, words + i, n, record, at, 0)) {
                    if (e != NULL) e->exact = 1;
                    vkback_exact((words[i] & 0x08000000u) != 0 ? 4u : 3u, at);
                    placed = 1;
                }
            }
            if (s.motion_fn != NULL && s.mode == GPU_SELECT_VULKAN) {   /* plan row P6: and their motion, for the velocity picture */
                GpuVkMotion by[4];
                u32 cls = s.motion_fn(s.motion_user, words + i, n, record, placed ? at : NULL, by);

                vkback_motion((words[i] & 0x08000000u) != 0 ? 4u : 3u, cls, by);
            }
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
    if (s.mode == GPU_SELECT_SHADOW) {
        patch_rest();
    }
    s.mirror_fresh = 0;
    *up0 = up;
    return executed;
}

/* PC_GPUSELECT_STRAY (a search aid, slow): behind a compared call the whole picture is asked as at the frame's end, so pixels
 * outside every compared call are found at the call that left them (counted as at the frame's end: the totals are the same
 * pixels, found earlier). The first 16 finds are printed with their call's first words. Not asked while an upload waits for
 * data: the software GPU has its first pixels already, the Vulkan copy gets them when it is complete. */
static void stray_trace(const u32 *words, u32 count, int from_ot) {
    GpuSoftXfer up;
    u32 before = s.stray_events, i;

    gpu_soft_xfers(&up, NULL);
    if (up.active || !compare_carried(1) || s.stray_events == before || before >= 16u) {
        return;
    }
    fprintf(stderr, "gpu_select: stray: frame %u: %u pixels inside x=%u y=%u w=%u h=%u behind a call of %u words%s:", s.stray_last[0],
            s.stray_last[1], s.stray_last[2], s.stray_last[3], s.stray_last[4], s.stray_last[5], count, from_ot ? " (ordering table)" : "");
    for (i = 0; i < count && i < 24u; i++) {
        fprintf(stderr, " %08X", words[i]);
    }
    fprintf(stderr, "%s\n", count > 24u ? " ..." : "");
}

/* one GP0 call in shadow mode: the software GPU first, exactly as without the switch (`from_ot`: through its sink) */
static u32 shadow_call(const u32 *words, u32 count, int from_ot) {
    GpuSoftXfer up, up0;
    Span span;
    Box box;
    CallInfo info;
    u32 env[6], env0[6];    /* env0, up0: the state the call met, for the walk behind the comparison (vk_feed steps env and up) */
    u32 cmd = 0, executed = 0;
    int scope = SCOPE_IN, have = 0, whole = 0;

    if (s.fl_on) {
        s.fl_source = from_ot ? words : NULL;
    }
    gpu_soft_xfers(&up, NULL);
    env_now(env);
    s.in_call = 1;
    s.call_patches = 0;
    s.up_cmp = 0;
    s.up_cmp_feats = 0;
    memset(&info, 0, sizeof(info));
    if (s.comparing && call_span(words, count, env, &up, &span, &cmd, &scope, &info, 0) && span_box(&span, &box)) {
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
    s.soft_part = 1;
    if (from_ot) {
        gpu_soft_sink(words, count, NULL);
    } else {
        executed = gpu_soft_gp0(words, count);
    }
    s.soft_part = 0;
    s.watch_source = from_ot ? words : NULL;
    s.watch_live = s.watch_fn != NULL;
    up0 = up;
    memcpy(env0, env, sizeof(env0));
    (void)vk_feed(words, count, &up, env);
    s.watch_live = 0;
    if (s.up_cmp) {
        s.rows[0xA0][SCOPE_IN].held += compare(&s.up_cmp_box, 0xA0, SCOPE_IN, NULL, NULL, s.up_cmp_feats) != 0;
    }
    if (have && compare(&box, cmd, scope, whole ? NULL : buf_b, &info, info.feats)) {
        CallInfo again;     /* the walk leaves `info` and the rest as they are: only the rows' `held` is written */
        Span span2;
        u32 cmd2 = 0;
        int scope2 = SCOPE_IN;

        (void)call_span(words, count, env0, &up0, &span2, &cmd2, &scope2, &again, 1);
    }
    if (s.comparing && s.stray_trace && vkback_error() == NULL) {
        stray_trace(words, count, from_ot);
    }
    s.in_call = 0;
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
    s.in_call = 1;
    s.watch_source = from_ot ? words : NULL;
    s.watch_live = s.watch_fn != NULL;
    (void)vk_feed(words, count, &up, env);
    s.watch_live = 0;
    s.in_call = 0;
    s.call_pos = ~0u;
    if (s.j_big) {
        s.mirror_fresh = 0;
        (void)gpu_select_vram();
    }
    (void)failed();
    return executed;
}

void gpu_select_draw_exact(GpuSelectExactFn fn, void *user) {
    s.exact_fn = fn;
    s.exact_user = fn != NULL ? user : NULL;
}

void gpu_select_draw_motion(GpuSelectMotionFn fn, void *user) {
    s.motion_fn = fn;
    s.motion_user = fn != NULL ? user : NULL;
}

void gpu_select_layers(int enabled) {
    s.watch_layers = enabled;
    vkback_layers(enabled);
}

void gpu_select_watch_polygons(GpuSelectPolygonFn fn, void *user) {
    s.watch_fn = fn;
    s.watch_user = fn != NULL ? user : NULL;
    sink_place();
}

static void select_sink(const u32 *words, u32 count, void *user) {
    (void)user;
    if (s.mode == GPU_SELECT_SOFT) {    /* under a packet listener (listen_sink) or with a watcher */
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

/* Current and previous starting images, the live target and replay readback.
 * The previous list ends exactly where the current one starts. */
static u32 *boundary[2];
static u32 *live_picture;
static u32 *replayed;
static int captured[2];
static u32 picture_scale;
static u32 list_scale;
static u32 list_shrink;
static int motion_only;
static int motion_seed;     /* the private picture is wanted: its starting images are copied at every flip */
static int split_start[2];
static GpuBetweenFn between_fn;
static GpuBetweenSpriteFn between_sprite;
static GpuBetweenFillFn between_fill;
static int between_ready;
static int between_split;
static GpuBetweenSeeds between_seeds;

void gpu_select_between_ahead(GpuBetweenSeeds seeds) {
    between_seeds = seeds;
    if (!seeds) vkback_between_discard();
}

void gpu_select_between(GpuBetweenFn blend) {
    between_fn = blend;
    between_ready = between_split = 0;
}

void gpu_select_between_sprites(GpuBetweenSpriteFn move) {
    between_sprite = move;
}

void gpu_select_between_fill(GpuBetweenFillFn fill) {
    between_fill = fill;
}

int gpu_select_between_ready(void) {
    return between_ready && s.mode == GPU_SELECT_VULKAN && list_scale == vkback_scale() &&
           list_shrink == vkback_shrink() && !vkback_error();
}

int gpu_select_between_split(void) {
    return between_split;
}

int gpu_select_between_pixels(u32 *out, int live) {
    if (live) return s.mode == GPU_SELECT_VULKAN && vkback_picture_pixels(out, 0);
    return gpu_select_between_ready() && vkback_between_pixels(out);
}

static int upload_pending(void) {
    GpuSoftXfer up;

    gpu_soft_xfers(&up, NULL);
    return up.active;
}

int gpu_select_exact_corners(const FrameListEntry *e, const u32 *words, GpuVkCorner at[4]) {
    return e->exact && s.exact_fn != NULL && s.exact_fn(s.exact_user, words, e->count, e->record, at, 1);
}

static int draw_beside(u32 sent[6], const GpuBetweenPolygon *p, u32 n) {
    int ok = 1;

    gpu_soft_set_unseen(0);
    vkback_between_extra(1);        /* as the added sprites: the list's own drawing is counted without them */
    for (; ok && n > 0; --n, ++p) {
        u32 env[6];
        u32 count = framelist_env_delta(sent, &p->entry, p->words, env);

        ok = count == 0 || vkback_gp0(env, count) == count;
        if (ok && p->entry.exact) vkback_exact(p->entry.vertices, p->at);
        ok = ok && vkback_gp0(p->words, p->entry.count) == 1;
    }
    vkback_between_extra(0);
    return ok;
}

/* Copies and uploads are the writes captured by the backend. Replay no
 * GPUREAD or transfer command. Send the original state even for a polygon
 * whose own page will replace part of E1. */
static int draw_between(u32 which, GpuBetweenFn blend) {
    const FrameListInfo *list = framelist_info(which);
    u32 sent[6] = {0};
    int ok = 1, drew = 0;
    if (!blend || list->state != FRAMELIST_WHOLE || !list->replayable ||
        split_start[0] || (which ? split_start[1] : upload_pending()) || !vkback_between_begin()) return 0;
    for (u32 i = 0; ok && i <= list->entries; ++i) {
        const GpuBetweenPolygon *beside = NULL;
        u32 besides = between_fill ? between_fill(which, i, &beside) : 0;
        if (besides) ok = draw_beside(sent, beside, besides);
        if (!ok || i == list->entries) break;
        const FrameListEntry *e = framelist_entry(which, i);
        if (e->kind != FRAMELIST_DRAW && e->kind != FRAMELIST_FILL) continue;
        const u32 *words = framelist_words(which, e);
        u32 copy[12], more = 0;
        const u32 (*extra)[4] = NULL;
        GpuVkCorner at[4];
        u32 env[6];
        u32 count = framelist_env_delta(sent, e, words, env);
        if (e->unseen || (count && vkback_gp0(env, count) != count)) {
            ok = 0;
            break;
        }
        if (e->kind == FRAMELIST_DRAW) drew = 1;
        if ((e->code >> 5) == 1) {
            if (e->count > 12 || (e->exact && !gpu_select_exact_corners(e, words, at))) {
                ok = 0;
                break;
            }
            memcpy(copy, words, e->count * sizeof(u32));
            blend(copy, e->record, e->exact ? at : NULL);
            if (e->exact) vkback_exact(e->vertices, at);
            words = copy;
        } else if ((e->code & 0xfc) == 0x64 && e->count == 4 && between_sprite) {
            memcpy(copy, words, sizeof *extra);
            more = between_sprite(e->source, copy, &extra);
            words = copy;
        }
        gpu_soft_set_unseen(0);
        ok = vkback_gp0(words, e->count) == 1;
        if (ok && more) {       /* the backend counts the list's own drawing to place the uploads between it */
            vkback_between_extra(1);
            for (u32 k = 0; ok && k < more; ++k) ok = vkback_gp0(extra[k], 4) == 1;
            vkback_between_extra(0);
        }
    }
    unseen_place();
    return vkback_between_end() && ok && drew;
}

int gpu_select_between_walk(GpuBetweenFn blend) {
    return s.fl_on && motion_only && s.mode == GPU_SELECT_VULKAN && list_scale == vkback_scale() &&
           list_shrink == vkback_shrink() && draw_between(0, blend) && !failed();
}

int gpu_select_between_room(void) {
    return vkback_between_room();
}

int gpu_select_between_step(u32 step) {
    return s.fl_on && s.mode == GPU_SELECT_VULKAN && list_scale == vkback_scale() && list_shrink == vkback_shrink() &&
           !vkback_error() && vkback_between_ready(step);
}

static void redraw_vulkan(void *user, const u32 *words, u32 count, const FrameListEntry *entry) {
    (void)user;
    if (entry != NULL && entry->exact) {
        GpuVkCorner at[4];

        if (s.exact_fn && s.exact_fn(s.exact_user, words, count, entry->record, at, 1)) {
            vkback_exact((words[0] & 0x08000000u) ? 4u : 3u, at);
        } else {
            s.fl.lost++;
        }
    }
    if (entry) gpu_soft_set_unseen(entry->unseen);
    (void)vk_feed(words, count, &redraw.up, redraw.env);
    if (entry) unseen_place();
}

static void redraw_soft(void *user, const u32 *words, u32 count, const FrameListEntry *entry) {
    (void)entry;
    (void)user;
    (void)gpu_soft_gp0(words, count);
}

int gpu_select_framelist_check(u32 which, const u16 *begin, const u16 *end, u32 *bad_x, u32 *bad_y) {
    static u16 now[VRAM_PIXELS];
    static u16 got_vk[VRAM_PIXELS];
    static Row rows[256][SCOPE_COUNT];
    const FrameListInfo *info = framelist_info(which);
    const u16 *got;
    GpuSelectWatch watch = s.watch;
    int on = s.fl_on, sent, result = 0;
    u32 i, width = VW, pixels = VRAM_PIXELS;

    if (which > 1 || s.mode == GPU_SELECT_SOFT || info->state == FRAMELIST_NONE || !info->replayable) {
        return -1;
    }
    if (s.mode == GPU_SELECT_SHADOW && s.soft_holds != 0) {     /* a recorder would take the commands drawn again for the game's */
        return -1;
    }
    /* A live upload reaches the scaled image only on completion. Replaying
     * either fragment separately would make a false difference. */
    if (s.mode == GPU_SELECT_VULKAN &&
        (list_scale != vkback_scale() || list_shrink != vkback_shrink() ||
         (list_scale > 1 && (motion_only || split_start[which] || (which ? split_start[0] : upload_pending()))))) {
        return -1;
    }
    got = gpu_select_vram();
    if (s.mode == GPU_SELECT_SOFT) {
        return -1;
    }
    memcpy(now, got, sizeof(now));
    s.fl_on = 0;        /* what is drawn again is not kept again, */
    s.watch = NULL;     /* and no listener hears it a second time */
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
        u32 feats[FEAT_COUNT], reads_seen = s.reads_seen;
        u32 scale = vkback_scale();
        const u32 *direct = which ? boundary[0] : live_picture;
        int up_live = s.up_live;
        u32 up_first = s.up_first, up_end = s.up_end, call_pos = s.call_pos;
        u32 env[6];
        int ok;

        if (scale > 1 && (scale != picture_scale || !captured[which] || (which && !captured[0]) ||
                          !vkback_picture_pixels(live_picture, 0))) {
            s.watch = watch;
            s.fl_on = on;
            (void)failed();
            return -1;
        }
        memcpy(rows, s.rows, sizeof(rows));
        memcpy(feats, s.feat_seen, sizeof(feats));
        up_words = up_store[1];
        s.up_live = 0;
        memset(&redraw, 0, sizeof(redraw));
        ok = vkback_depth_aside(1) && vkback_write(0, 0, VW, VH, begin);
        if (scale > 1) ok = ok && vkback_picture_pixels(boundary[which], 1);
        sent = ok ? framelist_replay(which, redraw_vulkan, NULL, NULL) : -1;
        ok = ok && vkback_read(0, 0, VW, VH, got_vk);
        for (i = 0; i < VRAM_PIXELS && got_vk[i] == end[i]; i++) {
        }
        if (ok && i == pixels && scale > 1) {
            pixels *= scale * scale;
            width *= scale;
            ok = vkback_picture_pixels(replayed, 0);
            for (i = 0; ok && i < pixels && replayed[i] == direct[i]; i++) {
            }
        }
        env_now(env);
        ok = vkback_write(0, 0, VW, VH, now) && ok;
        if (scale > 1) ok = vkback_picture_pixels(live_picture, 1) && ok;
        ok = vkback_gp0(env, 6) == 6 && ok;
        ok = vkback_depth_aside(0) && ok;
        up_words = up_store[0];
        s.up_live = up_live;
        s.up_first = up_first;
        s.up_end = up_end;
        s.call_pos = call_pos;
        s.stats = stats;
        memcpy(s.rows, rows, sizeof(rows));
        memcpy(s.feat_seen, feats, sizeof(feats));     /* a command drawn again was seen once */
        s.reads_seen = reads_seen;
        s.mirror_fresh = 1;     /* `mirror` is `now`, and so is the Vulkan VRAM again */
        s.watch = watch;
        s.fl_on = on;
        if (failed() || !ok) {
            result = -1;
        }
    }
    s.watch = watch;
    s.fl_on = on;
    if (result != 0 || sent < 0) {
        return -1;
    }
    if (i < pixels) {
        if (bad_x != NULL) {
            *bad_x = i % width;
        }
        if (bad_y != NULL) {
            *bad_y = i / width;
        }
        return 1;
    }
    return 0;
}

/* the keeping begins (again) in the middle of a frame: a partial list, not checked at its flip */
static void list_begin(void) {
    u32 scale;

    list_scale = s.fl_on && s.mode == GPU_SELECT_VULKAN ? vkback_scale() : 1;
    list_shrink = gpu_select_shrink();
    split_start[0] = split_start[1] = list_scale > 1 && upload_pending();
    scale = motion_only ? 1 : list_scale;

    gpu_select_between(NULL);
    vkback_between_discard();
    if (s.fl_on) framelist_begin();
    captured[0] = captured[1] = 0;
    if (scale != picture_scale) {
        size_t bytes = VRAM_PIXELS * scale * scale * sizeof(u32);

        free(boundary[0]);
        free(boundary[1]);
        free(live_picture);
        free(replayed);
        boundary[0] = boundary[1] = live_picture = replayed = NULL;
        picture_scale = scale;
        if (scale > 1) {
            boundary[0] = malloc(bytes);
            boundary[1] = malloc(bytes);
            live_picture = malloc(bytes);
            replayed = malloc(bytes);
            if (!boundary[0] || !boundary[1] || !live_picture || !replayed) picture_scale = 0;
        }
    }
    if (picture_scale > 1) captured[0] = vkback_picture_pixels(boundary[0], 0);
    s.fl_flips = 0;
    s.fl_have = 0;
}

/* a GP1(05h) word while the lists are kept: the check of the list that ends here, then the flip */
static void list_flip(u32 word) {
    if (s.mode == GPU_SELECT_VULKAN && (list_scale != vkback_scale() || list_shrink != vkback_shrink())) {
        gpu_select_reset_history();
        if (failed()) return;
    }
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
    if (picture_scale > 1) {
        u32 *old = boundary[1];

        boundary[1] = boundary[0];
        boundary[0] = old;
        captured[1] = captured[0];
        captured[0] = vkback_picture_pixels(boundary[0], 0);
        if (failed()) return;
    }
    split_start[1] = split_start[0];
    split_start[0] = (motion_only || list_scale > 1) && upload_pending();
    framelist_flip(word);
    if (motion_only && s.mode == GPU_SELECT_VULKAN) {
        u32 seeds = between_seeds ? between_seeds() : 1;

        between_split = between_fn != NULL && (split_start[0] || split_start[1]);
        between_ready = draw_between(1, between_fn);
        between_fn = NULL;
        if (motion_seed && seeds && !upload_pending()) (void)vkback_between_seeds(seeds);
        else vkback_between_discard();
    }
}

/* A new presentation cannot use the previous frame as its interpolation partner. */
void gpu_select_restart_lists(void) {
    if (s.fl_on && s.mode != GPU_SELECT_SOFT) list_begin();
}

void gpu_select_reset_history(void) {
    gpu_select_restart_lists();
    if (forget_corners != NULL) forget_corners();
}

static void keep_lists(int on, u32 check_every, int motion) {
    motion_only = motion;
    if (!on && !s.fl_on) {
        return;
    }
    s.fl_on = on != 0;
    s.fl_every = on ? check_every : 0u;
    s.fl_have = 0;
    if (!on) {
        list_begin();   /* release drawing-size snapshots */
        framelist_drop();
    } else if (s.mode != GPU_SELECT_SOFT) {
        list_begin();
    }
}

void gpu_select_framelist(int on, u32 check_every) {
    keep_lists(on, check_every, 0);
}

void gpu_select_motion_lists(void) {
    motion_seed = 1;
    keep_lists(1, 0, 1);
}

void gpu_select_answer_lists(void) {
    if (motion_only) return;
    motion_seed = 0;
    keep_lists(1, 0, 1);
}

void gpu_select_answer_lists_off(void) {
    if (motion_only) keep_lists(0, 0, 0);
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
            int was = s.comparing;

            (void)frame_end();
            if (failed()) {
                return;
            }
            s.comparing = s.stats.frames % s.every == 0;
            if (s.comparing) {
                s.stats.frames_compared++;
                if (!was) {     /* behind a compared frame the two are equal already (frame_end) */
                    (void)compare_carried(0);
                }
            }
            s.cmp_frame = s.stats.frames;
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

/* ---- the Vulkan GPU's scale (gpu_select.h; docs/design-2.0/scale-play.md) -------------------------------------------------- */

static u32 scale_wanted = 1, shrink_wanted = 1;     /* kept across the modes: a renderer started later starts with them */

u32 gpu_select_scale(void) {
    return s.mode == GPU_SELECT_VULKAN && s.vk_started ? vkback_scale() / vkback_shrink() : 1u;
}

u32 gpu_select_shrink(void) {
    return s.mode == GPU_SELECT_VULKAN && s.vk_started ? vkback_shrink() : 1u;
}

int gpu_select_set_scale(u32 scale, char *why, size_t why_size) {
    return gpu_select_set_picture(scale, 1, why, why_size);
}

int gpu_select_set_picture(u32 scale, u32 shrink, char *why, size_t why_size) {
    u32 before = gpu_select_scale(), before_shrink = gpu_select_shrink();
    int inputs = vkback_inputs_made();

    if (scale < 1 || scale > GPU_SELECT_MAX_SCALE) {
        snprintf(why, why_size, "the scale must be 1..%u, not %u", GPU_SELECT_MAX_SCALE, (unsigned)scale);
        return -1;
    }
    if (shrink < 1 || shrink > GPU_SELECT_MAX_SCALE / scale) {
        snprintf(why, why_size, "scale %u drawn %u times larger is beyond %u", (unsigned)scale, (unsigned)shrink, GPU_SELECT_MAX_SCALE);
        return -1;
    }
    if (s.mode == GPU_SELECT_SHADOW && shrink > 1) {
        snprintf(why, why_size, "the shadow mode draws at the original size, not %u times larger", (unsigned)shrink);
        return -1;
    }
    if (s.mode == GPU_SELECT_SHADOW && scale > 1) {
        snprintf(why, why_size, "the shadow mode compares the two renderers at the original size: its scale stays 1");
        return -1;
    }
    scale_wanted = scale;
    shrink_wanted = shrink;
    if (s.mode != GPU_SELECT_VULKAN) {
        return 0;
    }
    if (failed()) {
        snprintf(why, why_size, "the Vulkan GPU failed");
        return -1;
    }
    if (vkback_set_picture(scale, shrink, why, why_size) != 0) {
        (void)failed();     /* the software GPU goes on, with the line of every failure */
        return -1;
    }
    if (gpu_select_scale() != before || gpu_select_shrink() != before_shrink) gpu_select_reset_history();
    /* The same size with or without FSR's inputs: only the lists begin anew. The corners' records hold for the picture in hand,
     * which would else be drawn in whole pixels, one jump at every switch. */
    else if (vkback_inputs_made() != inputs) gpu_select_restart_lists();
    return 0;
}

void gpu_select_inputs(int on) {
    vkback_inputs(on);
}

int gpu_select_inputs_made(void) {
    return s.mode == GPU_SELECT_VULKAN && vkback_inputs_made();
}

int gpu_select_set_mode(GpuSelectMode mode, u32 every, char *why, size_t why_size) {
    GpuSoftEnv env;

    if (mode == s.mode) {
        s.every = every != 0 ? every : 30u;
        return 0;
    }
    if (mode == GPU_SELECT_VULKAN && s.soft_holds != 0) {
        snprintf(why, why_size, "a recorder of the original renderer's pixels is running");
        return -1;
    }
    (void)frame_end();  /* leaving shadow mode in a compared frame: its leftover pixels are judged before they are carried away */
    if (mode == GPU_SELECT_SOFT) {
        if (s.mode == GPU_SELECT_VULKAN) {
            (void)gpu_select_vram();
            if (s.mode == GPU_SELECT_SOFT) {    /* the read failed: the fallback has done the rest */
                return 0;
            }
            gpu_soft_write_vram(0, 0, VW, VH, mirror);
            gpu_soft_set_drawing(1);
        }
        set_active_mode(GPU_SELECT_SOFT);
        s.xfer_left = 0;
        s.up_live = 0;
        s.j_used = 0;
        s.n_patch = 0;
        s.patch_px_used = 0;
        s.patch_lost = 0;
        if (s.fl_on) {
            framelist_drop();
        }
        stop_vulkan();
        sink_place();
        watch_place();
        unseen_place();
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
        memset(s.feat_seen, 0, sizeof(s.feat_seen));     /* the feature lines count from here, as the rows do */
        memset(s.feat_judged, 0, sizeof(s.feat_judged));
        s.reads_seen = 0;
        s.first_named = 0;
        s.stray_events = 0;
        s.stray_trace = getenv("PC_GPUSELECT_STRAY") != NULL;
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
    set_active_mode(mode);
    s.every = every != 0 ? every : 30u;
    s.comparing = 0;
    s.call_pos = ~0u;
    if (s.fl_on) {      /* another renderer's pixels from here: the lists begin again */
        list_begin();
    }
    sink_place();
    watch_place();
    unseen_place();
    if (!s.reported) {
        s.reported = 1;
        atexit(report_at_exit);
    }
    if (mode == GPU_SELECT_VULKAN && (scale_wanted != gpu_select_scale() || shrink_wanted != vkback_shrink())) {      /* asked for before this renderer ran */
        char note[256];

        (void)gpu_select_set_picture(scale_wanted, shrink_wanted, note, sizeof(note));
    }
    return 0;
}

void gpu_select_reset(void) {
    if (s.watch != NULL && s.mode == GPU_SELECT_VULKAN) {       /* gpu_soft_reset's report, which it makes only while it draws */
        s.watch(GPU_WRITE, 0, 0, VW, VH);
    }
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
    sink_place();
}

/* ---- the totals ------------------------------------------------------------------------------------------------------------ */

void gpu_select_stats(GpuSelectStats *out) {
    *out = s.stats;
}

static int row_outside(u32 cmd, const Row *r) {
    switch (kind_of(cmd)) {
    case KIND_EXACT:
        return r->differing != 0;
    case KIND_GOURAUD:      /* vkcmp.c, print_rows: no far pixel, and the share */
        return r->far != 0 ||
               (unsigned long long)r->differing * 1000u > (unsigned long long)r->touched * TOL_GOURAUD_PERMILLE + TOL_SLACK_PIXELS * 1000u;
    case KIND_TEXTURED:
        return r->far != 0 ||
               (unsigned long long)r->differing * 1000u > (unsigned long long)r->touched * TOL_TEXTURED_PERMILLE + TOL_SLACK_PIXELS * 1000u;
    default:
        return 0;
    }
}

/* After the table, for each of the three kinds, each feature (feat_name) and the reads: whether it was judged. A kind that never came, or came only in frames that were not
 * compared, has no verdict: it is said, never counted as equal. */
static void report_kinds(FILE *out) {
    int kind;
    u32 cmd;

    for (kind = SCOPE_IN + 1; kind < SCOPE_COUNT; kind++) {
        u32 commands = 0, compared = 0, held = 0, nodraw = 0;
        char none[64];

        for (cmd = 0; cmd < 256; cmd++) {
            commands += s.rows[cmd][kind].commands;
            compared += s.rows[cmd][kind].compared;
            held += s.rows[cmd][kind].held;
            nodraw += s.rows[cmd][kind].nodraw;
        }
        none[0] = '\0';
        if (nodraw != 0) {
            snprintf(none, sizeof(none), " (%u with no pixel in the drawing area)", nodraw);
        }
        if (commands == 0) {
            fprintf(out, "gpu_select: shadow: %s: not seen (no verdict)\n", kind_name[kind]);
        } else if (held == 0) {
            fprintf(out, "gpu_select: shadow: %s: seen in %u commands%s, none in a compared call (no verdict)\n", kind_name[kind],
                    commands, none);
        } else {
            fprintf(out, "gpu_select: shadow: %s: judged in %u of %u commands, in compared calls (%u of the calls charged to the kind)%s\n",
                    kind_name[kind], held, commands, compared, none);
        }
    }
    for (kind = 0; kind < FEAT_COUNT; kind++) {
        if (s.feat_seen[kind] == 0) {
            fprintf(out, "gpu_select: shadow: %s: not seen (no verdict)\n", feat_name[kind]);
        } else if (s.feat_judged[kind] == 0) {
            fprintf(out, "gpu_select: shadow: %s: seen in %u commands, none in a compared call (no verdict)\n", feat_name[kind],
                    s.feat_seen[kind]);
        } else {
            fprintf(out, "gpu_select: shadow: %s: seen in %u commands, judged in %u compared calls\n", feat_name[kind],
                    s.feat_seen[kind], s.feat_judged[kind]);
        }
    }
    /* a read's answer is the software GPU's in shadow mode (gpu_select_gpuread): the Vulkan side is never asked, so nothing of it
     * is compared, and the report says so instead of leaving reads out */
    if (s.reads_seen == 0) {
        fprintf(out, "gpu_select: shadow: reads: not seen (no verdict)\n");
    } else {
        fprintf(out, "gpu_select: shadow: reads: seen in %u commands, answered by the original renderer, not compared (no verdict)\n",
                s.reads_seen);
    }
}

u32 gpu_select_report(FILE *out) {
    char outside[1024], unjudged[1024];
    size_t used = 0, used_un = 0;
    u32 cmd, bad = 0, open = 0, in_cmds = 0, in_diff = 0;
    int scope;

    outside[0] = '\0';
    unjudged[0] = '\0';
    if (!s.in_call) {       /* the last compared frame has no frame boundary behind it: what it left over is judged here */
        int comparing = s.comparing;

        if (frame_end()) {      /* the frame goes on being compared; one that could not be read is over for the comparison */
            s.comparing = comparing;
        }
    }
    fprintf(out, "gpu_select: renderer=%s%s%s%s frames=%u commands=%u fallbacks=%u\n",
            s.mode == GPU_SELECT_SOFT ? "original" : s.mode == GPU_SELECT_VULKAN ? "vulkan" : "shadow", s.vk_started ? " (" : "",
            s.vk_started ? vkback_device() : "", s.vk_started ? ")" : "", s.stats.frames, s.stats.commands, s.stats.fallbacks);
    fprintf(out, "gpu_select: seen: dithered polygons=%u, textured under a texture window=%u, lines=%u; done by the switch on the "
            "CPU: copies=%u, reads=%u\n", s.stats.gap_dither, s.stats.gap_window, s.stats.gap_lines, s.stats.copies, s.stats.reads);
    for (cmd = 0; cmd < 256; cmd++) {
        for (scope = 0; scope < SCOPE_COUNT; scope++) {
            const Row *r = &s.rows[cmd][scope];

            if (r->commands == 0) {
                continue;
            }
            fprintf(out, "gpu_select: class %02Xh %s%s: commands=%u", cmd, class_name(cmd), scope_name[scope], r->commands);
            if (s.stats.frames_compared != 0) {
                /* every kind is judged (compare, row_outside) */
                /* `compared`: calls charged to the row; `held`: its commands in compared calls, whatever the call was charged to */
                fprintf(out, " compared=%u with_difference=%u touched=%u differing=%u permille=%.2f step=%u far=%u not_judged=%u "
                        "held=%u no_pixels=%u%s",
                        r->compared, r->with_diff, r->touched, r->differing, r->touched != 0 ? 1000.0 * r->differing / r->touched : 0.0,
                        r->step, r->far, r->unjudged, r->held, r->nodraw, row_outside(cmd, r) ? " OUTSIDE" :
                        r->unjudged != 0 ? " NOT JUDGED" : r->held == 0 ? " (not compared: no verdict)" : "");
                in_cmds += r->compared;
                in_diff += r->differing;
                if (row_outside(cmd, r)) {
                    bad++;
                    if (used < sizeof(outside) - 8) {
                        used += (size_t)snprintf(outside + used, sizeof(outside) - used, "%s%02Xh", used != 0 ? ", " : "", cmd);
                    }
                }
                if (r->unjudged != 0) {
                    open++;
                    if (used_un < sizeof(unjudged) - 8) {
                        used_un += (size_t)snprintf(unjudged + used_un, sizeof(unjudged) - used_un, "%s%02Xh", used_un != 0 ? ", " : "", cmd);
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
            fprintf(out, "gpu_select: frame list: exact polygons missing records=%u\n", s.fl.lost);
        }
    }
    s.stats.rows_unjudged = open;
    open += s.stats.pixels_stray != 0;
    open += s.stats.patches_late != 0;
    open += s.stats.ends_unread != 0;
    if (s.stats.frames_compared != 0 || open != 0) {
        fprintf(out, "gpu_select: shadow: frames compared=%u (every %u), calls compared=%u; charged to a class: %u calls, %u pixels "
                "differing; carried in from frames not compared: %u pixels\n", s.stats.frames_compared, s.every,
                s.stats.calls_compared, in_cmds, in_diff, s.stats.pixels_carried);
        report_kinds(out);
        if (s.stats.rows_unjudged != 0) {
            fprintf(out, "gpu_select: shadow: not judged: %u differing pixels of interpolated polygons, in calls that cannot be drawn "
                    "again one command at a time: %s\n", s.stats.pixels_unjudged, unjudged);
        }
        if (s.stats.pixels_stray != 0) {
            fprintf(out, "gpu_select: shadow: not judged: %u pixels differing outside every compared call\n", s.stats.pixels_stray);
            fprintf(out, "gpu_select: shadow: found %u times; the first: %u pixels in frame %u, inside x=%u y=%u w=%u h=%u\n",
                    s.stray_events, s.stray_first[1], s.stray_first[0], s.stray_first[2], s.stray_first[3], s.stray_first[4],
                    s.stray_first[5]);
        }
        if (s.stats.patches_late != 0) {
            fprintf(out, "gpu_select: shadow: not judged: %u writes of a listener reached the Vulkan copy late\n", s.stats.patches_late);
        }
        if (s.stats.ends_unread != 0) {
            fprintf(out, "gpu_select: shadow: not judged: %u compared frames ended with the Vulkan picture unreadable\n",
                    s.stats.ends_unread);
        }
        if (bad != 0) {
            fprintf(out, "gpu_select: shadow: outside the tolerance: %s\n", outside);
        } else if (open != 0) {
            fprintf(out, "gpu_select: shadow: no verdict: pixels were not judged\n");
        } else {
            fprintf(out, "gpu_select: shadow: inside the tolerance\n");
        }
    }
    return bad + open;
}
