/* Test build only. Appended to the recorder in libpcrt by precise_probe.py. */
#include "runtime.h"
#include "gpu_soft.h"
#include "hooks.h"
#include <stdio.h>
extern s8 Game_stage;
typedef struct {
    uintptr_t site;
    unsigned expected, generation, epoch, word, direct;
} Trace;
static Trace ram_trace[PS1_RAM_SIZE / 4], scratch_trace[PS1_SCRATCH_SIZE / 4];
static unsigned ids[3], serial, epoch = 1;
static unsigned long corners[31], before[31], after[31], missed[31][2][8];
static unsigned digest = 2166136261u;
static int swap_pair, swapped;
typedef struct {
    uintptr_t site;
    unsigned long count[31][8];
} Writer;
static Writer writers[1024];

static Trace *trace_at(uintptr_t addr) {
    if (addr - (uintptr_t)ps1ram < sizeof ps1ram)
        return ram_trace + (addr - (uintptr_t)ps1ram) / 4;
    if (addr - (uintptr_t)g_scratch < sizeof g_scratch)
        return scratch_trace + (addr - (uintptr_t)g_scratch) / 4;
    return NULL;
}

static void written(uintptr_t p, size_t n, uintptr_t site) {
    for (uintptr_t a = p & ~(uintptr_t)3; a < p + n; a += 4) {
        Trace *t = trace_at(a);
        if (t) {
            t->site = site;
            t->expected = 0;
        }
    }
}

/* GCC also emits this before noreturn calls. No ASan stack shadow here. */
void __asan_handle_no_return(void) {}

#define HERE ((uintptr_t)__builtin_return_address(0) - 1)
#define CALLBACK(n) void __asan_store##n##_noabort(void *p) { written((uintptr_t)p, n, HERE); }
CALLBACK(1)
CALLBACK(2)
CALLBACK(4)
CALLBACK(8)
CALLBACK(16)
void __asan_storeN_noabort(void *p, size_t n) { written((uintptr_t)p, n, HERE); }

void probe_clear(void) {
    epoch++;
    memset(ids, 0, sizeof ids);
}

void probe_reg(unsigned reg) {
    if (reg == 15) {
        ids[0] = ids[1];
        ids[1] = ids[2];
        ids[2] = 0;
    } else if (reg >= 12 && reg <= 14)
        ids[reg - 12] = 0;
}

unsigned probe_project(void) {
    probe_reg(15);
    if (!++serial) abort();
    return ids[2] = serial;
}

void probe_store(unsigned reg, void *p, unsigned word, uintptr_t site) {
    Trace *t = trace_at((uintptr_t)p);
    if (!t) return;
    t->site = site;
    t->epoch = epoch;
    t->generation = epoch;
    t->word = word;
    t->direct = t->expected = reg >= 12 && reg <= 15 ? ids[reg == 15 ? 2 : reg - 12] : 0;
}

/* The instrumentation reads the original CPU assignment or face index,
 * never the source argument of a recorder hook. Preserve the store PC. */
void probe_copy(const void *dst, const void *src) {
    Trace *t = trace_at((uintptr_t)dst), *s = trace_at((uintptr_t)src);
    if (!t || !s) abort();
    t->expected = s->generation == epoch ? s->expected : 0;
    t->generation = epoch;
}

void probe_face(const void *packet, const unsigned *table, unsigned face, int n) {
    for (int i = 0; i < n; i++, face >>= 8)
        probe_copy((const u8 *)packet + 8 + 8 * i, table + (face & 255));
}

static void observe_p5(int kind, const u32 *w, u32 count, void *user) {
    (void)user;
    if (kind != GPU_SOFT_TAP_GP0_CMD) return;
    for (unsigned i = 0; i < count; i++) digest = (digest ^ w[i]) * 16777619u;
    if (w[0] >> 29 != 1) return;
    int stage = Game_stage;
    unsigned op = w[0] >> 24, group = (op >> 2) & 7;
    unsigned stride = 1 + ((op >> 2) & 1) + ((op >> 4) & 1);
    unsigned n = (op & 8) ? 4 : 3;
    if (stage < 0 || stage > 30 || count != n * stride + !(op & 16)) abort();
    PcVertex v[4] = {0};
    int hit[4];
    for (unsigned j = 0; j < n; j++) {
        unsigned i = 1 + j * stride;
        hit[j] = pc_precise_lookup(w + i, w[i], v + j);
    }
    if (swap_pair && !swapped && hit[0] && hit[1] && v[0].id != v[1].id) {
        PcVertex tmp = v[0];
        v[0] = v[1];
        v[1] = tmp;
        swapped = 1;
    }
    for (unsigned j = 0; j < n; j++) {
        unsigned i = 1 + j * stride;
        Trace *t = trace_at((uintptr_t)(w + i));
        if (!t || !t->site) {
            fprintf(stderr, "P5 missing last writer stage %d group %u\n", stage, group);
            abort();
        }
        unsigned expected = t->generation == epoch ? t->expected : 0;
        if (pc_precise_enabled && (hit[j] ? v[j].id : 0) != expected) {
            fprintf(stderr, "P5 wrong ID stage %d site %lx expected %u got %u\n",
                    stage, (unsigned long)t->site, expected, hit[j] ? v[j].id : 0);
            abort();
        }
        corners[stage]++;
        if (t->epoch == epoch && t->direct && t->word == w[i]) before[stage]++;
        else missed[stage][0][group]++;
        if (hit[j]) after[stage]++;
        else {
            missed[stage][1][group]++;
            size_t k = (t->site >> 2) % 1024;
            for (unsigned tries = 0; writers[k].site && writers[k].site != t->site; tries++) {
                if (tries == 1024) abort();
                k = (k + 1) % 1024;
            }
            writers[k].site = t->site;
            writers[k].count[stage][group]++;
        }
    }
}

void p5_report(void) {
    unsigned h = 2166136261u;
    for (size_t i = 0; i < sizeof ps1ram; i++) h = (h ^ ps1ram[i]) * 16777619u;
    fprintf(stderr, "\nP5-end %d %u %08x %08x %08x %d\n", Game_stage, pc_hooks_frames_completed(),
            h, digest, gpu_soft_vram_hash(), pc_precise_enabled);
    for (int s = 0; s < 31; s++) {
        if (!corners[s]) continue;
        fprintf(stderr, "P5 %d %lu %lu %lu", s, corners[s], before[s], after[s]);
        for (int b = 0; b < 2; b++)
            for (int g = 0; g < 8; g++) fprintf(stderr, " %lu", missed[s][b][g]);
        fputc('\n', stderr);
        for (int k = 0; k < 1024; k++)
            for (int g = 0; g < 8; g++)
                if (writers[k].count[s][g])
                    fprintf(stderr, "P5-site %d %x %lx %lu\n", s, 32 + g * 4,
                            (unsigned long)writers[k].site, writers[k].count[s][g]);
    }
}

void p5_install(void) {
    gpu_soft_reset();
    gpu_soft_install();
    swap_pair = getenv("P5_SWAP") != NULL;
    pc_precise_enable(!getenv("P5_OFF"));
    gpu_soft_set_tap(observe_p5, NULL);
}
