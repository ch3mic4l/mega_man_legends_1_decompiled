/* "Steady models" (steady_models.h; docs/design-2.0/steady-models.md): the option, the lookup's switch per pass, and the exact
 * place of every corner of a polygon on its way to the Vulkan renderer. Nothing here writes the game's RAM or a GP0 word. */
#include "steady_models.h"

#include "options/option_table.h"
#include "precise/lookup.h"
#include "render_scale.h"
#include "../gpu/gpu_select.h"
#include "../gpu/vk/depth.h"
#include "../gte/gte_state.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* what the game's rounding takes off a place on average (steady_models.h) */
#define HALF_PIXEL 0.5

/* the record's place may lie this far below and above the packet's whole pixel (docs/design-2.0/gte-record.md, "P5 packet
 * records": a spliced or reflected corner's exact place minus its word lies in (-1, 2); a projected one's in [0, 1)) */
#define WORD_BELOW 1.0
#define WORD_ABOVE 2.0

static struct {
    int forced;             /* pc_steady_models_force: -1 the option decides */
    int count;              /* --steady-count */
    int depth_only;
    int measure;            /* --steady-measure */
    int active;             /* the work is on */
    int stage;
    u32 pass;
    FILE *trace;
    u32 trace_first, trace_last;
    /* the trace's window, counted apart from its lines so that a reader can tell a trace that is not whole */
    int win_open, win_closed, win_bad;  /* a pass of the window was met; a pass behind it was met; a line could not be written */
    u32 win_passes, win_from, win_to;   /* the window's passes met, the first and the last of them */
    uint64_t win_polygons;              /* polygons asked about in them (this file's count) */
    uint64_t win_lookup;                /* the lookup's own count of polygons (lookup.h, `calls`): at the window's first pass, then
                                         * the difference when the window closes */
    PcSteadyStats st;
} g = {.forced = -1, .trace_last = 0xFFFFFFFFu};

static const char *const result_names[PC_STEADY_RESULTS] = {"exact", "no record", "some corners", "expired", "clipped"};

PcSteadyHow pc_steady_corner(const PcVertex *v, u32 word, GpuVkCorner *out) {
    double sx = (double)(s16)(word & 0xFFFFu), sy = (double)(s16)(word >> 16);
    double x = v->x, y = v->y;

    if (!(x - sx >= -WORD_BELOW && x - sx <= WORD_ABOVE && y - sy >= -WORD_BELOW && y - sy <= WORD_ABOVE)) {
        return PC_STEADY_SATURATED;
    }
    return pc_steady_place(v, out);
}

PcSteadyHow pc_steady_place(const PcVertex *v, GpuVkCorner *out) {
    double x = v->x, y = v->y;
    double depth = v->view[2];
    PcSteadyHow how = PC_STEADY_GTE;

    if (v->h != 0 && depth >= 1.0 && depth < 65536.0) {
        double ir1 = floor(v->view[0]), ir2 = floor(v->view[1]), sz = floor(depth);
        int overflow = 0;
        double n = (double)pc_gte_divide(v->h, (u32)sz, &overflow);

        /* not at the GTE's near limit (its division overflowed) and not with a view coordinate it had to clip */
        if (!overflow && fabs(ir1) <= 32767.0 && fabs(ir2) <= 32767.0) {
            /* the ideal product in place of the GTE's; the screen offset is the same in both */
            x += (double)v->h * v->view[0] / depth - n * ir1 / 65536.0;
            y += (double)v->h * v->view[1] / depth - n * ir2 / 65536.0;
            how = PC_STEADY_IDEAL;
        }
    }
    out->x = (float)(x - HALF_PIXEL);
    out->y = (float)(y - HALF_PIXEL);
    out->depth = (float)depth;
    out->whole = 0;
    return how;
}

/* gpu_select_draw_exact's: one polygon of the game's input, right before the Vulkan GPU gets it */
static int on_exact(void *user, const u32 *words, u32 count, const u32 record[4], GpuVkCorner out[4], int replay) {
    u32 code = words[0] >> 24;
    u32 stride = 1u + ((code >> 2) & 1u) + ((code >> 4) & 1u);
    u32 corners = (code & 0x08u) != 0 ? 4u : 3u;
    u32 i, have = 0, ideal = 0;
    int stage = g.stage >= 0 && g.stage < PC_STEADY_STAGES ? g.stage : PC_STEADY_STAGES;
    int tracing = g.trace != NULL && g.pass >= g.trace_first && g.pass <= g.trace_last;
    PcSteadyResult result = PC_STEADY_EXACT;
    PcVertex v[4];
    PcSteadyHow how[4];

    (void)user;
    if ((code >> 5) != 1 || 1u + (corners - 1u) * stride >= count) {
        return 0;
    }
    memset(v, 0, sizeof(v));
    for (i = 0; i < corners; i++) {
        have += record[i] != 0;
    }
    if (have == 0) {
        result = PC_STEADY_NO_RECORD;
    } else if (have != corners) {
        result = PC_STEADY_SOME;
    }
    for (i = 0; i < corners && result == PC_STEADY_EXACT; i++) {
        const PcVertex *found = pc_precise_vertex(record[i]);

        if (found == NULL) {
            result = PC_STEADY_EXPIRED;
            break;
        }
        v[i] = *found;      /* the answer is valid until the next call of lookup.c */
    }
    for (i = 0; i < corners && result == PC_STEADY_EXACT; i++) {
        how[i] = pc_steady_corner(&v[i], words[1u + i * stride], &out[i]);
        if (how[i] == PC_STEADY_SATURATED) {
            result = PC_STEADY_CLIPPED;
        }
        ideal += how[i] == PC_STEADY_IDEAL;
    }
    if (g.depth_only && result == PC_STEADY_EXACT) {    /* a replay draws whole corners too, as the direct draw did */
        for (i = 0; i < corners; ++i) out[i].whole = 1;
    }
    /* A replay is not another polygon from the game or another trace row. */
    if (replay) return result == PC_STEADY_EXACT && (g.depth_only || !g.measure);
    g.st.polygons[stage][code - 0x20u][result]++;
    if (result == PC_STEADY_EXACT) {
        g.st.ideal += ideal;
        g.st.gte += corners - ideal;
    }
    if (tracing) {
        g.win_polygons++;
        /* P pass stage code result drawn, then per corner: word; and for an exact polygon the record and the place given */
        fprintf(g.trace, "P %u %d %02X %d %d", g.pass, g.stage, code, (int)result, result == PC_STEADY_EXACT && !g.measure);
        for (i = 0; i < corners; i++) {
            fprintf(g.trace, " | %08X", words[1u + i * stride]);
            if (result == PC_STEADY_EXACT) {
                fprintf(g.trace, " %.17g %.17g %.17g %.17g %.17g %u %d %.9g %.9g %.9g", v[i].x, v[i].y, v[i].view[0], v[i].view[1],
                        v[i].view[2], (unsigned)v[i].h, (int)how[i], (double)out[i].x, (double)out[i].y, (double)out[i].depth);
            }
        }
        fputc('\n', g.trace);
        g.win_bad |= ferror(g.trace) != 0;
    }
    if (g.depth_only && result == PC_STEADY_EXACT) {
        return 1;
    }
    return result == PC_STEADY_EXACT && !g.measure;
}

/* The original renderer greys the whole row in the table itself (`needs`). */
static const char *greyed(int value) {
    if (value == 0) {
        return NULL;    /* off can always be chosen */
    }
    if (pc_render_scale_now() * gpu_select_shrink() < 2) {
        return "Needs a resolution above the original";
    }
    return NULL;
}

int pc_steady_models_option(void) {
    return g.forced >= 0 ? g.forced : pc_option(PC_OPT_STEADY_MODELS);
}

static void forget_corners(void) {
    if (pc_precise_enabled) pc_precise_clear();
}

static void upscaler_changed(int before, int now) {
    if (before != now) gpu_select_restart_lists();
}

void pc_steady_models_install(void) {
    gpu_select_on_history_reset(forget_corners);
    pc_option_on_change(PC_OPT_UPSCALER, upscaler_changed);
    pc_option_set_check(PC_OPT_STEADY_MODELS, greyed);
}

void pc_steady_models_force(int on) {
    g.forced = on < 0 ? -1 : on != 0;
}

int pc_steady_models_active(void) {
    return g.active;
}

static void switch_work(int on) {
    if (on == g.active) {
        return;
    }
    gpu_select_reset_history();
    g.active = on;
    g.st.switched++;
    if (on) {
        (void)pc_precise_lookup_use(PC_PRECISE_STEADY, 1);      /* no memory for its table: every polygon then reads "no record" */
        gpu_select_draw_exact(on_exact, NULL);
    } else {
        gpu_select_draw_exact(NULL, NULL);
        (void)pc_precise_lookup_use(PC_PRECISE_STEADY, 0);
    }
}

/* The trace's own account of its window (--steady-trace FILE@FIRST-LAST), at the top of a pass. Every pass of the window gets a
 * line `B pass stage active`, also one in which no polygon comes; the first pass behind the window closes it with a line
 * `E passes polygons`. So a trace that lost its end, a pass or a polygon's line does not read as a whole one, and the totals
 * printed at exit (report_at_exit) are counted here and by the lookup, not read back from the file. */
static void trace_pass(u32 pass, int stage) {
    if (g.trace == NULL || g.win_closed) {
        return;
    }
    if (g.win_open && pass > g.trace_last) {
        g.win_lookup = pc_precise_lookup_stats()->calls - g.win_lookup;
        fprintf(g.trace, "E %u %llu\n", g.win_passes, (unsigned long long)g.win_polygons);
        g.win_bad |= fflush(g.trace) != 0 || ferror(g.trace) != 0;
        g.win_open = 0;
        g.win_closed = 1;
        return;
    }
    if (pass < g.trace_first || pass > g.trace_last) {
        return;
    }
    if (!g.win_open) {
        g.win_open = 1;
        g.win_from = pass;
        g.win_lookup = pc_precise_lookup_stats()->calls;
    }
    g.win_passes++;
    g.win_to = pass;
    fprintf(g.trace, "B %u %d %d\n", pass, stage, g.active);
    g.win_bad |= ferror(g.trace) != 0;
}

void pc_steady_models_pass(u32 pass, int stage) {
    /* the Vulkan renderer draws (not shadow mode, whose picture is the original renderer's) at a scale above 1 */
    int can = gpu_select_mode() == GPU_SELECT_VULKAN && gpu_select_scale() * gpu_select_shrink() > 1;

    g.pass = pass;
    g.stage = stage;
    int steady = can && pc_steady_models_option() != 0;
    g.depth_only = gpu_select_mode() == GPU_SELECT_VULKAN && (gpu_select_inputs_made() || vk_depth_requested()) && (!steady || g.measure);
    /* U2-7 needs the record even at 1x, without asking for subpixel drawing. */
    /* Not at 60 FPS: the pictures in between have no layers, and text enlarged in two ways by turns would flicker. */
    int layers = gpu_select_mode() == GPU_SELECT_VULKAN && pc_option(PC_OPT_UPSCALER) && pc_option(PC_OPT_FRAME_RATE) != 1;
    int recorded = pc_precise_lookup_on();
    /* Taken before Steady models may give its part back and given back after it took one: the table is not made twice in a pass. */
    if (layers) (void)pc_precise_lookup_use(PC_PRECISE_LAYERS, 1);
    switch_work(g.depth_only || steady || (can && g.measure));
    if (!layers) (void)pc_precise_lookup_use(PC_PRECISE_LAYERS, 0);
    /* The incoming OT was built on the preceding pass. */
    gpu_select_layers(layers && recorded && pc_precise_lookup_stats()->capacity != 0);
    g.st.passes_on += g.active != 0;
    trace_pass(pass, stage);
}

const PcSteadyStats *pc_steady_models_stats(void) {
    return &g.st;
}

void pc_steady_models_report(FILE *out) {
    uint64_t total[PC_STEADY_RESULTS] = {0};
    uint64_t all = 0;
    int stage, r;
    u32 code;
    u32 vk[3] = {0, 0, 0};

    for (stage = 0; stage <= PC_STEADY_STAGES; stage++) {
        uint64_t row[PC_STEADY_RESULTS] = {0};
        uint64_t sum = 0;

        for (code = 0; code < 32; code++) {
            for (r = 0; r < PC_STEADY_RESULTS; r++) {
                row[r] += g.st.polygons[stage][code][r];
            }
        }
        for (r = 0; r < PC_STEADY_RESULTS; r++) {
            sum += row[r];
            total[r] += row[r];
        }
        if (sum == 0) {
            continue;
        }
        all += sum;
        fprintf(out, "steady: stage %d: polygons %llu", stage, (unsigned long long)sum);
        for (r = 0; r < PC_STEADY_RESULTS; r++) {
            fprintf(out, ", %s %llu", result_names[r], (unsigned long long)row[r]);
        }
        fprintf(out, "; exact %llu permille\n", (unsigned long long)(row[PC_STEADY_EXACT] * 1000u / sum));
        for (code = 0; code < 32; code++) {
            uint64_t n = 0;

            for (r = 0; r < PC_STEADY_RESULTS; r++) {
                n += g.st.polygons[stage][code][r];
            }
            if (n == 0) {
                continue;
            }
            fprintf(out, "steady: stage %d code %02Xh:", stage, code + 0x20u);
            for (r = 0; r < PC_STEADY_RESULTS; r++) {
                fprintf(out, "%s %s %llu", r != 0 ? "," : "", result_names[r], (unsigned long long)g.st.polygons[stage][code][r]);
            }
            fputc('\n', out);
        }
    }
    if (all == 0) {
        fprintf(out, "steady: no polygon was asked about (passes on: %llu, switched %u times)\n", (unsigned long long)g.st.passes_on,
                g.st.switched);
        return;
    }
    fprintf(out, "steady: all stages: polygons %llu", (unsigned long long)all);
    for (r = 0; r < PC_STEADY_RESULTS; r++) {
        fprintf(out, ", %s %llu", result_names[r], (unsigned long long)total[r]);
    }
    fprintf(out, "; corners of exact polygons: ideal %llu, the GTE's own %llu; passes on: %llu, switched %u times%s\n",
            (unsigned long long)g.st.ideal, (unsigned long long)g.st.gte, (unsigned long long)g.st.passes_on, g.st.switched,
            g.measure ? "; measured only, nothing drawn exactly" : "");
    vkback_exact_counts(vk);
    fprintf(out, "steady: renderer: polygons drawn exactly %u, kept whole-pixel for a wrapped corner %u, places refused %u\n", vk[0], vk[1],
            vk[2]);
}

static void report_at_exit(void) {
    if (g.count) {
        pc_steady_models_report(stderr);
    }
    if (g.trace != NULL) {
        /* the window's totals, counted while it was written: a reader holds the file against them (tools/pc/steady_check.py) */
        if (g.win_closed) {
            fprintf(stderr, "steady: trace window %u..%u: closed; %u passes (%u..%u), %llu polygons asked about, %llu by the lookup's own count\n",
                    g.trace_first, g.trace_last, g.win_passes, g.win_from, g.win_to, (unsigned long long)g.win_polygons,
                    (unsigned long long)g.win_lookup);
        } else {
            fprintf(stderr, "steady: trace window %u..%u: NOT CLOSED (%s); %u passes, %llu polygons asked about\n", g.trace_first,
                    g.trace_last, g.win_open ? "the run ended before a pass behind it" : "no pass of it was met", g.win_passes,
                    (unsigned long long)g.win_polygons);
        }
        g.win_bad |= ferror(g.trace) != 0;
        if (fclose(g.trace) != 0 || g.win_bad) {
            fprintf(stderr, "steady: the trace could not be written whole\n");
        }
        g.trace = NULL;
    }
}

void pc_steady_models_args(int *argc, char **argv) {
    int in, out = 1, at_exit = 0;

    for (in = 1; in < *argc; in++) {
        if (strcmp(argv[in], "--steady-count") == 0) {
            g.count = 1;
            at_exit = 1;
        } else if (strcmp(argv[in], "--steady-measure") == 0) {
            g.measure = 1;
        } else if (strcmp(argv[in], "--steady-trace") == 0) {
            const char *value = in + 1 < *argc ? argv[++in] : "";       /* a string always: the argv string after the option */
            char path[1024];
            const char *window = strrchr(value, '@');
            size_t length = window != NULL ? (size_t)(window - value) : strlen(value);
            unsigned first = 0, last = 0xFFFFFFFFu;

            if (length == 0 || length >= sizeof(path) || (window != NULL && sscanf(window + 1, "%u-%u", &first, &last) != 2)
                || first > last) {
                fprintf(stderr, "pc_game: --steady-trace takes FILE or FILE@FIRST-LAST (passes), not \"%s\"\n", value);
                exit(2);
            }
            memcpy(path, value, length);
            path[length] = '\0';
            g.trace = fopen(path, "w");
            if (g.trace == NULL) {
                fprintf(stderr, "pc_game: --steady-trace: cannot write %s\n", path);
                exit(2);
            }
            g.trace_first = first;
            g.trace_last = last;
            at_exit = 1;
        } else {
            argv[out++] = argv[in];
        }
    }
    argv[out] = NULL;
    *argc = out;
    if (at_exit) {
        atexit(report_at_exit);
    }
}
