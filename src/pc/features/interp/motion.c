/* motion.h: the velocity picture's switch, the per-polygon callback and its counts. */
#include "motion.h"
#include "between.h"
#include "../precise/lookup.h"
#include "../../gpu/gpu_select.h"
#include "../../gpu/vk/velocity.h"

static struct {
    bool on, started;
    int stage;
    PcMotionStats st;
} g;

static const char *const names[PC_MOTION_CLASSES] = {
    "none", "known", "no-record", "cut", "new-object", "object-jump", "unresolved"
};

const char *pc_motion_class_name(unsigned cls) {
    return cls < PC_MOTION_CLASSES ? names[cls] : "?";
}

bool pc_motion_wanted(void) {
    return vk_velocity_requested();
}

/* gpu_select_draw_motion's: one polygon of the game's input, right before the Vulkan GPU gets it */
static u32 on_motion(void *user, const u32 *words, u32 count, const u32 record[4], const GpuVkCorner *exact, GpuVkMotion by[4]) {
    u32 code = words[0] >> 24;
    u32 stride = 1u + ((code >> 2) & 1u) + ((code >> 4) & 1u);
    u32 corners = (code & 0x08u) != 0 ? 4u : 3u;
    unsigned stage = g.stage >= 0 && g.stage < PC_MOTION_STAGES ? (unsigned)g.stage : PC_MOTION_STAGES;
    PcMotionClass cls = PC_MOTION_KNOWN;

    (void)user;
    if ((code >> 5) != 1 || 1u + (corners - 1u) * stride >= count) {
        return PC_MOTION_NO_RECORD;
    }
    for (u32 i = 0; i < corners; i++) {
        float d[2] = {0, 0};
        PcMotionClass one = PC_MOTION_NO_RECORD;
        const PcVertex *found = record[i] ? pc_precise_vertex(record[i]) : NULL;

        if (found != NULL) {
            PcVertex v = *found;    /* the answer is valid until the next call of lookup.c */
            one = pc_between_motion(&v, words[1u + i * stride], exact ? &exact[i] : NULL, d);
        }
        by[i].dx = d[0];
        by[i].dy = d[1];
        if (cls == PC_MOTION_KNOWN) cls = one;
    }
    g.st.polygons[stage][cls]++;
    return (u32)cls;
}

static bool enable(void) {
    if (!pc_between_answers()) return false;
    gpu_select_draw_motion(on_motion, NULL);
    g.on = true;
    return true;
}

bool pc_motion_enable(void) {
    if (g.on) return true;
    if (!pc_motion_wanted()) return false;
    return enable();
}

bool pc_motion_start(void) {
    if (g.on) return true;
    if (gpu_select_framelist_on()) return false;    /* a developer's --frame-list has the lists for itself */
    g.started = enable();
    return g.started;
}

void pc_motion_stop(void) {
    if (!g.started) return;
    g.started = g.on = false;
    gpu_select_draw_motion(NULL, NULL);
    pc_between_answers_off();
}

bool pc_motion_on(void) {
    return g.on;
}

void pc_motion_pass(int stage) {
    g.stage = stage;
}

const PcMotionStats *pc_motion_stats(void) {
    return &g.st;
}

void pc_motion_report(FILE *out) {
    uint64_t total[PC_MOTION_CLASSES] = {0};
    if (!g.on) return;
    for (unsigned s = 0; s <= PC_MOTION_STAGES + 1; s++) {
        const uint64_t *row = s <= PC_MOTION_STAGES ? g.st.polygons[s] : total;
        uint64_t all = 0;
        for (unsigned c = 1; c < PC_MOTION_CLASSES; c++) all += row[c];
        if (!all && s <= PC_MOTION_STAGES) continue;
        if (s <= PC_MOTION_STAGES) fprintf(out, "motion: stage %u polygons %llu", s, (unsigned long long)all);
        else fprintf(out, "motion: total polygons %llu", (unsigned long long)all);
        for (unsigned c = 1; c < PC_MOTION_CLASSES; c++) {
            fprintf(out, " %s %llu", names[c], (unsigned long long)row[c]);
            if (s <= PC_MOTION_STAGES) total[c] += row[c];
        }
        fputc('\n', out);
    }
}
