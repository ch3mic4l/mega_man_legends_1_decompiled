/* "Fix flicker" against the original drawing (tools/pc/wrap_compare.py): linked into a private copy of pc_game. A second software GPU, compiled
 * from the same source here, gets every word the game's GPU gets, with the wrap of the drawing offset the other way. After each command whose
 * corners leave the 11 bits the pixels it painted in either are noted; at the end of each pass the two VRAMs are compared.
 *
 * WRAP_OUT=FILE      the report (a `%` in it becomes the process number)
 * WRAP_SHADOW=on|same|none   the second GPU: with the fix; as the game's own (the tool's control: no difference); left out
 * WRAP_HASH=1        one line per pass: the hash of the RAM image and of the VRAM; every run ends with both, chained over all passes, and the
 *                    second GPU's (`second`; the game's own when it is left out). `ram` leaves out the words of `take_pads`, `pads` is their hash
 * WRAP_ONLY=ID,ID    only these replays (their press file's name) are looked at; another one runs as pc_game would, without a report
 * WRAP_RAM=N         the RAM image after pass N, into FILE.ram (game data: it stays in the job's folder)
 * WRAP_SHOTS=N,N..   the picture the game's GPU drew in each of these passes, 320 x 240 halfwords, into FILE.N.raw
 *
 * `read` counts the changed pixels a primitive painted with a texture that is the picture itself: a 15-bit page over the display buffers, read
 * where the two VRAMs already differed.
 * NEW lines: a primitive that paints a pixel with the fix that it did not paint without. OTHER lines: a pass with a different pixel no
 * wrapped primitive touched; PIXEL lines after it say who painted the first of these pixels, newest first: the primitive's number and words in the
 * game's GPU (`was`) and in the second (`now`), and COPY lines the pass's copies inside the VRAM, which no history holds. */
#include "common.h"
#include "hooks.h"
#include "ps1ptr.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef WRAP_HASH_ONLY /* defined for a revision without the option */
#define gpu_soft_env second_env
#define gpu_soft_reset second_reset
#define gpu_soft_vram second_vram
#define gpu_soft_vram_hash second_vram_hash
#define gpu_soft_read_vram second_read_vram
#define gpu_soft_set_unseen second_set_unseen
#define gpu_soft_unseen_at second_unseen_at
#define gpu_soft_frames_old second_frames_old
#define gpu_soft_picture_old second_picture_old
#define gpu_soft_set_offset_wrap second_set_offset_wrap
#define gpu_soft_offset_wrap second_offset_wrap
#define gpu_soft_set_texel_move second_set_texel_move
#define gpu_soft_set_texel_move_second second_set_texel_move_second
#define gpu_soft_gp0 second_gp0
#define gpu_soft_gp1 second_gp1
#define gpu_soft_status second_status
#define gpu_soft_gpuread second_gpuread
#define gpu_soft_display second_display
#define gpu_soft_xfer_pending second_xfer_pending
#define gpu_soft_stats second_stats
#define gpu_soft_stats_reset second_stats_reset
#define gpu_soft_set_tap second_set_tap
#define gpu_soft_set_history second_set_history
#define gpu_soft_set_history_id second_set_history_id
#define gpu_soft_sink second_sink
#define gpu_soft_install second_install
#define gpu_soft_watch second_watch
#define gpu_soft_set_observer second_set_observer
#define gpu_soft_gp0_at second_gp0_at
#define gpu_soft_set_drawing second_set_drawing
#define gpu_soft_set_quiet second_set_quiet
#define gpu_soft_state_get second_state_get
#define gpu_soft_state_set second_state_set
#define gpu_soft_write_vram second_write_vram
#define gpu_soft_xfers second_xfers
#include "../../src/pc/gpu/gpu_soft.c"
#undef gpu_soft_env
#undef gpu_soft_vram
#undef gpu_soft_offset_wrap
#undef gpu_soft_set_tap
#undef gpu_soft_set_history
#undef gpu_soft_set_history_id
#undef gpu_soft_install
void gpu_soft_env(GpuSoftEnv *out);
const u16 *gpu_soft_vram(void);
int gpu_soft_offset_wrap(void);
void gpu_soft_set_tap(GpuSoftTap tap, void *user);
void gpu_soft_set_history(uint64_t *history);
void gpu_soft_set_history_id(u16 id);
void gpu_soft_install(void);
#else
#include "gpu_soft.h"
#endif

typedef uint64_t u64;

#define PIXELS (GPU_SOFT_VRAM_W * GPU_SOFT_VRAM_H)

void __real_pc_hook_frame(void);
void __wrap_pc_hook_frame(void);

static FILE *out;
static char out_name[4096];
static const char *shots;
static int hashing, idle;
static u32 pass, ram_pass;
static uint64_t ram_chain, vram_chain, second_chain;

static uint64_t mix(const void *data, size_t bytes) {
    const uint64_t *p = data;
    uint64_t h = 0xCBF29CE484222325u;

    for (bytes /= 8; bytes-- > 0; p++) {
        h = (h ^ *p) * 0x9E3779B97F4A7C15u;
        h ^= h >> 29;
    }
    return h;
}

static void shot(void) {
    char name[4200], want[16];
    const char *at;
    GpuSoftEnv env;
    FILE *f;
    u32 x, y, i;

    snprintf(want, sizeof(want), "%u", (unsigned)pass);
    for (at = shots; at != NULL; at = strchr(at, ',') != NULL ? strchr(at, ',') + 1 : NULL) {
        if (strncmp(at, want, strlen(want)) == 0 && (at[strlen(want)] == ',' || at[strlen(want)] == 0)) break;
    }
    if (at == NULL) return;
    snprintf(name, sizeof(name), "%s.%u.raw", out_name, (unsigned)pass);
    f = fopen(name, "wb");
    if (f == NULL) abort();
    gpu_soft_env(&env);         /* the drawing area is still the one of the pass */
    x = env.e[2] & 0x3FFu;
    y = (env.e[2] >> 10) & 0x1FFu;
    if (x + 320 > GPU_SOFT_VRAM_W || y + 240 > GPU_SOFT_VRAM_H) abort();
    for (i = 0; i < 240; i++) fwrite(gpu_soft_vram() + (y + i) * GPU_SOFT_VRAM_W + x, 2, 320, f);
    fclose(f);
}

#ifndef WRAP_HASH_ONLY
static int shadow;
static uint64_t was[PIXELS], now[PIXELS];       /* the paint histories of the game's GPU and of the second */
static u8 noted[PIXELS];                        /* 1 torn, 2 moved whole, 3 read from a changed picture: painted by such a primitive, and different since */

/* what was seen of the commands 20h to 7Fh, by their upper six bits */
typedef struct {
    u64 sent, refused, torn, whole, px_was, px_now, fresh;
} Kind;
static Kind kinds[32];
static u64 passes, passes_differ, px_torn, px_whole, px_read, px_other;
static u32 id, fresh_lines, other_lines;
static u32 sent_words[0x10000][12];             /* the last command with this number */
static u8 sent_counts[0x10000];
static u32 copies[64][4], ncopies;              /* the pass's VRAM to VRAM copies */

static struct {
    int live, how;              /* a command under way whose corners left the 11 bits */
    Kind *kind;
    u32 word[16], count;
    u16 id;
    s32 x1, y1, x2, y2;
} cur;

/* the box of VRAM the second GPU may paint now */
static int area(s32 *x1, s32 *y1, s32 *x2, s32 *y2) {
    *x1 = imax(g.area_x1, 0);
    *y1 = imax(g.area_y1, 0);
    *x2 = imin(g.area_x2, VRAM_W - 1);
    *y2 = imin(g.area_y2, VRAM_H - 1);
    return *x1 <= *x2 && *y1 <= *y2;
}

/* the command before is done in both */
static void settle(void) {
    u64 a = 0, b = 0, fresh = 0;
    s32 x, y;
    u32 i;

    if (!cur.live) return;
    cur.live = 0;
    for (y = cur.y1; y <= cur.y2; y++) {
        for (x = cur.x1; x <= cur.x2; x++) {
            u32 at = (u32)(y * VRAM_W + x);
            int p = (was[at] & 0xFFFFu) == cur.id, q = (now[at] & 0xFFFFu) == cur.id;

            a += (u64)p;
            b += (u64)q;
            fresh += (u64)(q && !p);
            if ((p || q) && noted[at] != 1) noted[at] = (u8)cur.how;
        }
    }
    if (cur.how == 3) return;   /* its corners stay inside: no wrap to count */
    cur.kind->px_was += a;
    cur.kind->px_now += b;
    cur.kind->fresh += fresh;
    if (fresh != 0 && fresh_lines++ < 2000) {
        fprintf(out, "NEW pass=%u px=%llu was=%llu now=%llu offset=%d,%d words=", (unsigned)pass, (unsigned long long)fresh, (unsigned long long)a,
                (unsigned long long)b, g.off_x, g.off_y);
        for (i = 0; i < cur.count; i++) fprintf(out, "%s%08x", i != 0 ? "," : "", (unsigned)cur.word[i]);
        fputc('\n', out);
    }
}

static int left(s32 v) {
    return v < -1024 || v > 1023;
}

/* which corners of the command leave the 11 bits: 0 none, 1 some (torn), 2 all. A line's ends count like
 * corners; of a rectangle only its own corner is added to the offset, and gpu_soft never wraps that */
static int leaves(const u32 *w, u32 count, int *refused) {
    u32 cmd = w[0] >> 24, idx = 1, n = 0, i;
    int gouraud = cmd < 0x60u && (cmd & 0x10u) != 0, tex = cmd < 0x40u && (cmd & 4u) != 0, all = 1, any = 0;
    u32 want = cmd >= 0x60u ? 1u : cmd >= 0x40u ? ((cmd & 8u) != 0 ? 256u : 2u) : (cmd & 8u) != 0 ? 4u : 3u;
    Vtx v, before[3];

    memset(before, 0, sizeof(before));
    *refused = 0;
    for (; n < want && idx < count; n++) {
        if (cmd >= 0x40u && cmd < 0x60u && n >= 2 && (w[idx] & 0xF000F000u) == 0x50005000u) break;
        if (gouraud && n > 0) idx++;
        if (idx >= count) break;
        parse_xy(w[idx++], &v);
        idx += (u32)tex;
        for (i = 0; i < (cmd < 0x40u ? 2u : cmd < 0x60u ? 1u : 0u); i++) *refused |= n > i && edge_too_big(&before[(n - 1u - i) % 3u], &v);
        before[n % 3u] = v;
        if (left(v.x + g.off_x) || left(v.y + g.off_y)) any = 1;
        else all = 0;
    }
    if (cmd < 0x40u && *refused) return 0;      /* the size check drops it before the offset is added */
    return !any ? 0 : all ? 2 : 1;
}

/* the command's texture is a 15-bit page over the display buffers, and the texels its corners span are not the same in both VRAMs */
static int reads_a_change(const u32 *w, u32 count) {
    u32 cmd = w[0] >> 24, mode = g.draw_mode, u1 = 255, v1 = 255, u2 = 0, v2 = 0, u, v, i;
    const u16 *a = gpu_soft_vram(), *b = second_vram();

    if ((cmd & 4u) == 0 || (cmd >= 0x40u && cmd < 0x60u)) return 0;
    if (cmd < 0x40u) {
        u32 step = (cmd & 0x10u) != 0 ? 3u : 2u, n = (cmd & 8u) != 0 ? 4u : 3u;

        if (count < 2u + step * (n - 1u) + 1u) return 0;
        mode = w[2u + step] >> 16;
        for (i = 0; i < n; i++) {
            u = w[2u + step * i] & 0xFFu;
            v = (w[2u + step * i] >> 8) & 0xFFu;
            if (u < u1) u1 = u;
            if (u > u2) u2 = u;
            if (v < v1) v1 = v;
            if (v > v2) v2 = v;
        }
    }
    if (((mode >> 7) & 3u) < 2u || (mode & 0xFu) * 64u >= 320u) return 0;
    if (cmd >= 0x60u || g.tex_window != 0) {        /* the whole page */
        u1 = v1 = 0;
        u2 = v2 = 255;
    }
    for (v = v1; v <= v2; v++) {
        u32 at = (((mode >> 4) & 1u) * 256u + v) * GPU_SOFT_VRAM_W + (mode & 0xFu) * 64u;

        for (u = u1; u <= u2; u++) {
            if (a[at + u] != b[at + u]) return 1;
        }
    }
    return 0;
}

static void command(const u32 *w, u32 count) {
    u32 cmd = w[0] >> 24, i;

    if (cmd >= 0x80u && cmd < 0xA0u && count >= 4) {
        if (ncopies < 64) memcpy(copies[ncopies], w, sizeof(copies[0]));
        ncopies++;
    }
    if (cmd >= 0x20u && cmd < 0x80u) {
        Kind *k = &kinds[(cmd >> 2) - 8u];
        int refused, how = leaves(w, count, &refused);

        id = id == 0xFFFFu ? 0 : id + 1u;
        if (id == 0) {          /* the numbers start again: no pixel may hold an old one */
            memset(was, 0, sizeof(was));
            memset(now, 0, sizeof(now));
            id = 1;
        }
        sent_counts[id] = (u8)(count < 12u ? count : 12u);
        memcpy(sent_words[id], w, sent_counts[id] * sizeof(u32));
        gpu_soft_set_history_id((u16)id);
        second_set_history_id((u16)id);
        k->sent++;
        k->refused += (u64)refused;
        k->torn += (u64)(how == 1);
        k->whole += (u64)(how == 2);
        if (how == 0 && reads_a_change(w, count)) how = 3;
        if (how != 0 && area(&cur.x1, &cur.y1, &cur.x2, &cur.y2)) {
            cur.live = 1;
            cur.how = how;
            cur.kind = k;
            cur.id = (u16)id;
            cur.count = count < 16u ? count : 16u;
            for (i = 0; i < cur.count; i++) cur.word[i] = w[i];
        }
    }
}

static void on_tap(int kind, const u32 *words, u32 count, void *user) {
    (void)user;
    settle();
    if (kind == GPU_SOFT_TAP_GP0_CMD) {
        command(words, count);
        second_gp0(words, count);
    } else if (kind == GPU_SOFT_TAP_GP0_DATA) {
        second_gp0(words, count);
    } else if (kind == GPU_SOFT_TAP_GP1) {
        second_gp1(words[0]);
    } else if (kind == GPU_SOFT_TAP_READ) {
        second_gpuread();
    } else if (kind == GPU_SOFT_TAP_RESET) {
        second_reset();
        memset(noted, 0, sizeof(noted));
    }
}

static void painters(const char *name, uint64_t history) {
    u32 i, k;

    for (k = 0; k < 4; k++, history >>= 16) {
        u32 n = (u32)(history & 0xFFFFu);

        if (n == 0) break;
        fprintf(out, " %s%u=", name, (unsigned)n);
        for (i = 0; i < sent_counts[n]; i++) fprintf(out, "%s%08x", i != 0 ? "," : "", (unsigned)sent_words[n][i]);
    }
}

/* the first pixels nothing explains */
static void explain(const u16 *a, const u16 *b) {
    u32 i, k, shown = 0;

    if (other_lines++ >= 50) return;
    for (i = 0; i < PIXELS && shown < 3; i++) {
        if (a[i] == b[i] || noted[i] != 0) continue;
        shown++;
        fprintf(out, "PIXEL pass=%u at=%u,%u game=%04x second=%04x last=%u offset=%d,%d", (unsigned)pass, i % VRAM_W, i / VRAM_W, a[i], b[i], (unsigned)id,
                g.off_x, g.off_y);
        painters("was", was[i]);
        painters("now", now[i]);
        fputc('\n', out);
    }
    for (k = 0; k < ncopies && k < 64; k++) {
        fprintf(out, "COPY pass=%u words=%08x,%08x,%08x,%08x\n", (unsigned)pass, (unsigned)copies[k][0], (unsigned)copies[k][1], (unsigned)copies[k][2],
                (unsigned)copies[k][3]);
    }
}

/* 1 when the two VRAMs differ */
static int compare(void) {
    const u16 *a = gpu_soft_vram(), *b = second_vram();
    u64 n[4] = {0, 0, 0, 0};
    u32 i, first = 0;

    settle();
    passes++;
    if (memcmp(a, b, PIXELS * sizeof(u16)) == 0) {
        memset(noted, 0, sizeof(noted));
        ncopies = 0;
        return 0;
    }
    for (i = 0; i < PIXELS; i++) {
        if (a[i] == b[i]) {
            noted[i] = 0;
        } else {
            if (noted[i] == 0 && n[0] == 0) first = i;
            n[noted[i]]++;
        }
    }
    passes_differ++;
    px_other += n[0];
    px_torn += n[1];
    px_whole += n[2];
    px_read += n[3];
    fprintf(out, "DIFF pass=%u torn=%llu whole=%llu read=%llu other=%llu\n", (unsigned)pass, (unsigned long long)n[1], (unsigned long long)n[2],
            (unsigned long long)n[3], (unsigned long long)n[0]);
    if (n[0] != 0) {
        fprintf(out, "OTHER pass=%u px=%llu first=%u,%u\n", (unsigned)pass, (unsigned long long)n[0], first % VRAM_W, first / VRAM_W);
        explain(a, b);
    }
    ncopies = 0;
    return 1;
}

static void summary(void) {
    static const char *const family[3] = {"polygon", "line", "rectangle"};
    u64 sent = 0;
    u32 i;

    for (i = 0; i < 24; i++) {
        const Kind *k = &kinds[i];

        if (k->sent == 0) continue;
        sent += k->sent;
        fprintf(out, "KIND %02x %s sent=%llu refused=%llu torn=%llu whole=%llu px_was=%llu px_now=%llu fresh=%llu\n", 0x20 + i * 4, family[i / 8],
                (unsigned long long)k->sent, (unsigned long long)k->refused, (unsigned long long)k->torn, (unsigned long long)k->whole,
                (unsigned long long)k->px_was, (unsigned long long)k->px_now, (unsigned long long)k->fresh);
    }
    fprintf(out, "SUM passes=%llu differ=%llu torn=%llu whole=%llu read=%llu other=%llu new=%u game_wraps=%d sent=%llu\n", (unsigned long long)passes,
            (unsigned long long)passes_differ, (unsigned long long)px_torn, (unsigned long long)px_whole, (unsigned long long)px_read,
            (unsigned long long)px_other, (unsigned)fresh_lines, gpu_soft_offset_wrap(), (unsigned long long)sent);
}
#endif

static uint64_t chain(uint64_t before, uint64_t hash) {
    return (before ^ hash) * 0x100000001B3u;
}

/* The fourth words of the two position vectors (+0x1C, +0x34) of the 32 records of Pool_class60_records. The game copies a whole VECTOR out of a
 * local whose fourth word it never set, so they hold what the host's stack held: another value in every run of the same program. */
#define PADS 64
static u32 *pad_word(int i) {
    return (u32 *)(void *)((u8 *)g_arena + 0x9CF88 + i / 2 * 0x10C + (i % 2 != 0 ? 0x40 : 0x28));
}

static void take_pads(u32 *kept) {
    int i;

    for (i = 0; i < PADS; i++) {
        kept[i] = *pad_word(i);
        *pad_word(i) = 0;
    }
}

static void put_pads(const u32 *kept) {
    int i;

    for (i = 0; i < PADS; i++) *pad_word(i) = kept[i];
}

static void end_of_pass(void) {
    u32 kept[PADS];
    uint64_t ram, picture = mix(gpu_soft_vram(), PIXELS * sizeof(u16)), second = picture;

    take_pads(kept);
    ram = mix(g_arena, 0x200000);
    put_pads(kept);
#ifndef WRAP_HASH_ONLY
    if (shadow && compare()) second = mix(second_vram(), PIXELS * sizeof(u16));
#endif
    ram_chain = chain(ram_chain, ram);
    vram_chain = chain(vram_chain, picture);
    second_chain = chain(second_chain, second);
    if (hashing) {
        fprintf(out, "HASH pass=%u ram=%016llx pads=%016llx vram=%016llx\n", (unsigned)pass, (unsigned long long)ram,
                (unsigned long long)mix(kept, sizeof(kept)), (unsigned long long)picture);
    }
    if (shots != NULL) shot();
    if (ram_pass != 0 && ram_pass == pass) {
        char name[4200];
        FILE *f;

        snprintf(name, sizeof(name), "%s.ram", out_name);
        f = fopen(name, "wb");
        if (f == NULL || fwrite(g_arena, 1, 0x200000, f) != 0x200000 || fclose(f) != 0) abort();
    }
}

static void finish(void) {
    end_of_pass();
#ifndef WRAP_HASH_ONLY
    if (shadow) summary();
#endif
    fprintf(out, "END passes=%u ram=%016llx vram=%016llx second=%016llx\n", (unsigned)pass, (unsigned long long)ram_chain,
            (unsigned long long)vram_chain, (unsigned long long)second_chain);
    if (fclose(out) != 0) _exit(1);
}

static void begin(void) {
    const char *name = getenv("WRAP_OUT"), *mark = name != NULL ? strchr(name, '%') : NULL;
    char args[4096];
    size_t n, i;
    FILE *f;

    if (name == NULL) {
        fprintf(stderr, "wrap_probe: WRAP_OUT is not set\n");
        exit(3);
    }
    if (mark != NULL) snprintf(out_name, sizeof(out_name), "%.*s%d%s", (int)(mark - name), name, (int)getpid(), mark + 1);
    else snprintf(out_name, sizeof(out_name), "%s", name);
    out = fopen(out_name, "w");
    if (out == NULL) {
        fprintf(stderr, "wrap_probe: cannot write %s\n", out_name);
        exit(3);
    }
    f = fopen("/proc/self/cmdline", "rb");
    n = f != NULL ? fread(args, 1, sizeof(args), f) : 0;
    if (f != NULL) fclose(f);
    fputs("ARGS", out);
    for (i = 0; i < n; i++) fputc(args[i] != 0 ? args[i] : ' ', out);
    fputc('\n', out);
    shots = getenv("WRAP_SHOTS");
    hashing = getenv("WRAP_HASH") != NULL;
    if (getenv("WRAP_RAM") != NULL) ram_pass = (u32)strtoul(getenv("WRAP_RAM"), NULL, 10);
}

/* 1 when this run is to be looked at (WRAP_ONLY) */
static int wanted(void) {
    const char *only = getenv("WRAP_ONLY"), *at;
    static char args[8192];
    char name[300];
    size_t n, i, len;
    FILE *f;

    if (only == NULL) return 1;
    f = fopen("/proc/self/cmdline", "rb");
    n = f != NULL ? fread(args, 1, sizeof(args) - 1, f) : 0;
    if (f != NULL) fclose(f);
    for (i = 0; i < n; i++) {
        if (args[i] == 0) args[i] = ' ';
    }
    for (at = only; *at != 0; at += len + (at[len] == ',')) {
        len = strcspn(at, ",");
        if (len != 0 && snprintf(name, sizeof(name), "/%.*s.press ", (int)len, at) < (int)sizeof(name) && strstr(args, name) != NULL) return 1;
    }
    return 0;
}

/* before main: the game's GPU is reset and fed from its first word on. A run without a picture leaves the software GPU out, and the ordering
 * tables would reach neither GPU: it is put in here */
__attribute__((constructor)) static void install(void) {
    idle = !wanted();
    if (idle) return;
    gpu_soft_install();
#ifndef WRAP_HASH_ONLY
    const char *s = getenv("WRAP_SHADOW");

    shadow = s == NULL || strcmp(s, "none") != 0;
    if (shadow) {
        second_reset();
        gpu_soft_set_history(was);
        second_set_history(now);
        gpu_soft_set_tap(on_tap, NULL);
    }
#endif
}

void __wrap_pc_hook_frame(void) {
    if (idle) {
        __real_pc_hook_frame();
        return;
    }
    if (out == NULL) {
        begin();
        atexit(finish);
#ifndef WRAP_HASH_ONLY
        /* the options are in force by now, and nothing has been drawn */
        second_set_offset_wrap(getenv("WRAP_SHADOW") != NULL && strcmp(getenv("WRAP_SHADOW"), "same") == 0 ? gpu_soft_offset_wrap() : 0);
#endif
    } else {
        end_of_pass();
    }
    pass++;
    __real_pc_hook_frame();
}
