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

int p5_fault = -1;
unsigned p5_calls[3], p5_packets[3];

void p5_report(void) {
    unsigned h = 2166136261u;
    for (size_t i = 0; i < sizeof ps1ram; i++) h = (h ^ ps1ram[i]) * 16777619u;
    fprintf(stderr, "\nP5-end %d %u %08x %08x %08x %d\n", Game_stage, pc_hooks_frames_completed(),
            h, digest, gpu_soft_vram_hash(), pc_precise_enabled);
    fprintf(stderr, "P5-writers %u %u %u %u %u %u\n", p5_calls[0], p5_packets[0],
            p5_calls[1], p5_packets[1], p5_calls[2], p5_packets[2]);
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

#include "gte_state.h"
#include <math.h>

void Effect_draw_queued_sprites(void);
void Effect_draw_queued_squares(void);
void Model_draw_billboard(u8 *, s32);

static unsigned seed = 0x51ce1234;
static int sample(int range) {
    seed = seed * 1664525u + 1013904223u;
    return (seed >> 8) % range;
}

static int quantize(double v) {
    return v < -1024 ? -1024 : v >= 1024 ? 1023 : (int)floor(v);
}

/* Each invocation owns a fresh process. The identity camera and power-of-two
 * depths give exact binary ratios, independent of the GTE divider and FIFO.
 * Rotate the two signed basis vectors directly for all four corners. */
int p5_test(const char *mode) {
    static const char *names[] = {"sprites", "squares", "billboard"};
    static const u32 identity[8] = {4096, 0, 4096, 0, 4096, 0, 0, 0};
    enum { REC = 0x120000, PRIM = 0x121000, OT = 0x130000, TRIALS = 512 };
    for (int i = 0; i < 3; i++)
        if (!strcmp(mode, names[i])) p5_fault = i;
    if (!strcmp(mode, "view")) p5_fault = 3;    /* the splice keeps the packet word and spoils the record's depth */
    if (p5_fault < 0 && strcmp(mode, "all")) return 2;
    pc_precise_enable(1);
    for (int writer = 0; writer < 3; writer++) {
        int clipped = 0, different = 0, bill = writer == 2;
        for (int t = 0; t < TRIALS; t++) {
            int rotate = bill && (t & 1), scale = bill && (t & 2);
            int factor = 1 << scale, z = 256 << sample(3);
            int x = bill ? sample(6001) - 3000 : sample(501) - 250;
            int y = bill ? sample(6001) - 3000 : sample(201) - 100;
            int r = 1 + sample(2200), angle = sample(64);
            int sine = sample(2) ? 2458 : -2458, cosine = 3277;
            int a = rotate ? (int)floor(cosine * r * factor / 4096.0) : r * factor;
            int b = rotate ? (int)floor(sine * r * factor / 4096.0) : 0;
            double ratio = 256.0 / (z * factor);
            double center[] = {x * factor * ratio + .5, y * factor * ratio + .25};
            u32 *rec = (u32 *)(ps1ram + REC);
            u8 *packet = ps1ram + (bill ? PRIM : REC);
            memset(g_scratch, 0, sizeof g_scratch);
            memcpy(g_scratch + 8, identity, sizeof identity);
            memcpy(ps1ram + 0x97cd4, identity, sizeof identity);
            *(u16 *)(g_scratch + 6) = 8191;
            *(u32 *)(g_scratch + 0x3c) = PS1_KSEG0_BASE | OT;
            *(u32 *)(g_scratch + 0x70) = PS1_KSEG0_BASE | PRIM;
            g_scratch[0x74] = scale;
            *(u32 *)(ps1ram + 0x988fc) = 1;
            *(u32 *)(ps1ram + 0xbe6d8) = PS1_KSEG0_BASE | REC;
            *(s16 *)(ps1ram + 0xbbcf8 + 2 * angle) = sine;
            *(s16 *)(ps1ram + 0xbaeb0 + 2 * angle) = cosine;
            memset(rec, 0, 40);
            rec[1] = 0x2c000000;
            rec[2] = (u16)x | ((u32)y << 16);
            rec[3] = z;
            rec[4] = bill ? r | (angle << 16) : z;
            rec[6] = r;
            rec[8] = 8;
            pc_gte_reset();
            pc_gte_ctc2(24, 32768);
            pc_gte_ctc2(25, 16384);
            pc_gte_ctc2(26, 256);
            pc_precise_clear();
            if (bill) Model_draw_billboard((u8 *)rec, 8 | (rotate ? 32 : 0));
            else if (writer) Effect_draw_queued_squares();
            else Effect_draw_queued_sprites();
            for (int j = 0; j < 4; j++) {
                int u = (j & 1) ? 1 : -1, v = (j & 2) ? 1 : -1;
                int view[] = {x * factor + u * a - v * b, y * factor + u * b + v * a};
                u32 *word = (u32 *)(packet + 8 + j * 8);
                PcVertex vertex;
                if (!pc_precise_lookup(word, *word, &vertex)) {
                    fprintf(stderr, "P5 %s trial %d corner %d miss\n", names[writer], t, j);
                    return 1;
                }
                for (int k = 0; k < 2; k++) {
                    double exact = view[k] * ratio + (k ? .25 : .5);
                    int actual = (s16)(*word >> (16 * k)), expected = quantize(exact);
                    int reflected = bill && j >= 2;
                    double loss = 0;
                    if (reflected) {
                        double c = center[k], end = 2 * c - exact;
                        expected = 2 * quantize(c) - quantize(end);
                        loss = 2 * (floor(c) - quantize(c)) - (floor(end) - quantize(end));
                        different += !loss && floor(exact) != actual;
                    }
                    clipped += reflected ? loss != 0 : floor(exact) != expected;
                    double residual = exact - actual - loss;
                    if (vertex.view[k] != view[k] || vertex.view[2] != z * factor ||
                        (k ? vertex.y : vertex.x) != exact || actual != expected ||
                        (reflected && !(residual > -1 && residual < 2))) {
                        fprintf(stderr, "P5 %s trial %d corner %d axis %d mismatch\n", names[writer], t, j, k);
                        return 1;
                    }
                }
            }
        }
        fprintf(stderr, "P5 %s packets %u clipped axes %d rounding differences %d\n",
                names[writer], p5_packets[writer], clipped, different);
        if (p5_calls[writer] != TRIALS || p5_packets[writer] != TRIALS || !clipped || (bill && !different))
            return 1;
    }
    return 0;
}
