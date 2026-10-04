/* The scene recorder (scenes.h): taps gpu_soft's ports and writes scenes.bin plus ours/NNNN.vram. */
#include "scenes.h"

#include "gpu_soft.h"
#include "words.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* the player's input buffer (tools/pc/redux/gpu_player.S: 0x80020000..0x800C0000) holds 160 Ki words, chunk headers
 * included; its read log (0x801C0000..0x801F0000) holds 48 Ki words */
#define MAX_SCENE_WORDS (0xA0000u / 4u)
#define MAX_READ_WORDS (0x30000u / 4u)
#define CHUNK_MAX ((1u << 24) - 1u)     /* words in one chunk: the header holds 24 bits */
/* chunk kinds (tools/pc/redux_vram.py, Scene.chunks): what the player does with the words of a chunk */
#define KIND_GP0_CMD 0u     /* one GP0 command: the command word after GPUSTAT bit 26 reads 1, its parameters straight after */
#define KIND_GP1 1u         /* GP1 words, written straight */
#define KIND_GP0_DATA 2u    /* image words of a GP0(A0h) in progress, written straight */
#define KIND_READ 3u        /* GPUREAD words, each once GPUSTAT bit 27 reads 1; the payload is what gpu_soft read */

typedef struct {
    char name[96];
    u32 cell_w, cell_h;
    u32 *words;
    u32 n;
    u32 read_words;
} Scene;

static char out_dir[512];
static Scene *scenes;
static u32 n_scenes, cap_scenes;
static int errors;

/* the scene being recorded */
static Scene cur;
static u32 cur_cap;
static int in_scene;
static u32 hdr_at;      /* index of the open chunk's header word in cur.words */
static int hdr_kind = -1;
static int seen_e3, seen_e4;    /* the scene has set the drawing area's corners since its reset (the reset's is (0,0)-(0,0)) */
static u32 n_prims;             /* primitive commands (polygons, lines, rectangles: command bytes 20h..7Fh) so far */

/* the recorded reset: GP1(00h), then GP0(02h) fills of the four 512 x 256 quarters of the VRAM with colour 0. A fill of
 * 400h x 200h would be empty under psx-spx's masking (width 400h -> 0, height 200h -> 0), so the quarters are used; each is
 * legal and wraps nowhere */
static const u32 reset_fills[] = {
    0x02000000u, 0x00000000u, 0x01000200u,
    0x02000000u, 0x00000200u, 0x01000200u,
    0x02000000u, 0x01000000u, 0x01000200u,
    0x02000000u, 0x01000200u, 0x01000200u,
};

u32 scenes_reset_fills(const u32 **words) {
    *words = reset_fills;
    return (u32)(sizeof(reset_fills) / sizeof(reset_fills[0]));
}

static void fail(const char *fmt, const char *what) {
    fprintf(stderr, "scenes: ");
    fprintf(stderr, fmt, what);
    fputc('\n', stderr);
    errors++;
}

static void push(u32 w) {
    if (cur.n == cur_cap) {
        cur_cap = cur_cap ? cur_cap * 2 : 4096;
        cur.words = realloc(cur.words, (size_t)cur_cap * sizeof(u32));
        if (cur.words == NULL) {
            fprintf(stderr, "scenes: out of memory\n");
            exit(2);
        }
    }
    cur.words[cur.n++] = w;
}

/* appends `count` words of chunk kind `kind`: a GP0 command is a chunk of its own, the other kinds extend the open chunk of
 * the same kind */
static void record(u32 kind, const u32 *words, u32 count) {
    u32 i;

    if (kind == KIND_GP0_CMD || hdr_kind != (int)kind || (cur.words[hdr_at] & CHUNK_MAX) + count > CHUNK_MAX) {
        hdr_at = cur.n;
        hdr_kind = (int)kind;
        push(kind << 24);
    }
    for (i = 0; i < count; i++) {
        push(words[i]);
    }
    cur.words[hdr_at] += count;
    if (kind == KIND_READ) {
        cur.read_words += count;
    }
}

static int is_primitive(u32 word) {
    u32 cmd = word >> 24;

    return cmd >= 0x20u && cmd <= 0x7Fu;
}

static void tap(int kind, const u32 *words, u32 count, void *user) {
    (void)user;
    if (!in_scene) {
        fail("%s", "a GPU port was written outside a scene");
        return;
    }
    switch (kind) {
    case GPU_SOFT_TAP_RESET: {
        static const u32 gp1[] = {0x00000000u};

        seen_e3 = seen_e4 = 0;
        n_prims = 0;
        record(KIND_GP1, gp1, 1);
        record(KIND_GP0_CMD, reset_fills + 0, 3);
        record(KIND_GP0_CMD, reset_fills + 3, 3);
        record(KIND_GP0_CMD, reset_fills + 6, 3);
        record(KIND_GP0_CMD, reset_fills + 9, 3);
        break;
    }
    case GPU_SOFT_TAP_GP1: {
        u32 i;

        for (i = 0; i < count; i++) {
            if (((words[i] >> 24) & 0x3Fu) == 0) {     /* GP1(00h), and its mirrors 40h, 80h, C0h (psx-spx): the drawing area is reset */
                seen_e3 = seen_e4 = 0;      /* (VRAM and the primitive count stay) */
            }
        }
        record(KIND_GP1, words, count);
        break;
    }
    case GPU_SOFT_TAP_GP0_DATA:
        record(KIND_GP0_DATA, words, count);
        break;
    case GPU_SOFT_TAP_READ:
        record(KIND_READ, words, count);
        break;
    case GPU_SOFT_TAP_OT_PACKET:    /* not words: the scenes are what the ports saw (gpucap.c keeps packets as metadata, this does not) */
        break;
    default:
        if (count != 0 && words[0] >> 24 == 0xE3u) {
            seen_e3 = 1;
        } else if (count != 0 && words[0] >> 24 == 0xE4u) {
            seen_e4 = 1;
        } else if (count != 0 && is_primitive(words[0])) {
            n_prims++;
            if (!seen_e3 || !seen_e4) {
                fail("%s: a primitive is drawn before the scene has set both corners of the drawing area (E3h, E4h): the reset's "
                     "(0,0)-(0,0) area clips it", cur.name);
            }
        }
        record(KIND_GP0_CMD, words, count);
        break;
    }
}

int scenes_open(const char *dir) {
    char path[600];

    if (strlen(dir) > 400) {
        fprintf(stderr, "scenes: directory name too long\n");
        return 1;
    }
    strcpy(out_dir, dir);
    if (mkdir(dir, 0777) != 0 && errno != EEXIST) {
        perror(dir);
        return 1;
    }
    snprintf(path, sizeof(path), "%s/ours", dir);
    if (mkdir(path, 0777) != 0 && errno != EEXIST) {
        perror(path);
        return 1;
    }
    gpu_soft_set_tap(tap, NULL);
    return 0;
}

void scenes_begin(const char *name, u32 cell_w, u32 cell_h) {
    if (in_scene) {
        fail("%s", "scenes_begin inside a scene");
        scenes_end();
    }
    memset(&cur, 0, sizeof(cur));
    cur_cap = 0;
    hdr_kind = -1;
    snprintf(cur.name, sizeof(cur.name), "%s", name);
    cur.cell_w = cell_w;
    cur.cell_h = cell_h;
    in_scene = 1;
    gpu_soft_reset();       /* taps itself */
}

/* Replays the scene's recorded words on gpu_soft without its primitives (and without its reads): the VRAM of a scene whose
 * background commands are all that ever reached it. A scene that draws primitives must differ from it, or its "drawing"
 * proved nothing (the guard against a scene whose primitives are all clipped or otherwise invisible). Runs after the scene's
 * own VRAM was saved; leaves gpu_soft in a state the next scenes_begin resets. */
static int primitives_leave_a_mark(const u16 *with) {
    static u16 saved[GPU_SOFT_VRAM_W * GPU_SOFT_VRAM_H];
    u32 i = 0;

    memcpy(saved, with, sizeof(saved));
    gpu_soft_set_tap(NULL, NULL);
    gpu_soft_reset();
    while (i < cur.n) {
        u32 kind = cur.words[i] >> 24, n = cur.words[i] & CHUNK_MAX;
        const u32 *w = cur.words + i + 1;

        if (kind == KIND_GP1) {
            u32 j;

            for (j = 0; j < n; j++) {
                gpu_soft_gp1(w[j]);
            }
        } else if (kind == KIND_GP0_CMD) {
            if (!is_primitive(w[0]) && (w[0] >> 24) != 0xC0u) {
                gpu_soft_gp0(w, n);
            }
        } else if (kind == KIND_GP0_DATA) {
            gpu_soft_gp0(w, n);
        }
        i += 1 + n;
    }
    gpu_soft_set_tap(tap, NULL);
    return memcmp(saved, gpu_soft_vram(), sizeof(saved)) != 0;
}

void scenes_end(void) {
    GpuSoftStats st;
    char path[600];
    FILE *f;

    if (!in_scene) {
        return;
    }
    in_scene = 0;
    gpu_soft_stats(&st);
    if (gpu_soft_xfer_pending()) {
        fail("%s: a CPU->VRAM transfer is still waiting for data", cur.name);
    }
    if (st.overrun != 0) {
        fail("%s: a command ran past the end of its call", cur.name);
    }
    if (((gpu_soft_status() >> 27) & 1u)) {
        fail("%s: a GP0(C0h) read was not read to the end", cur.name);
    }
    if (cur.read_words > MAX_READ_WORDS) {
        fail("%s: more GPUREAD words than the player's log holds", cur.name);
    }
    if (cur.n > MAX_SCENE_WORDS) {
        fail("%s: more words than the player's input buffer holds", cur.name);
    }
    snprintf(path, sizeof(path), "%s/ours/%04u.vram", out_dir, n_scenes);
    f = fopen(path, "wb");
    if (f == NULL || fwrite(gpu_soft_vram(), 1, (size_t)GPU_SOFT_VRAM_W * GPU_SOFT_VRAM_H * 2, f) != (size_t)GPU_SOFT_VRAM_W * GPU_SOFT_VRAM_H * 2) {
        fail("%s: cannot write the VRAM file", path);
    }
    if (f != NULL) {
        fclose(f);
    }
    if (n_prims != 0 && !primitives_leave_a_mark(gpu_soft_vram())) {
        fail("%s: none of its primitives changed the VRAM (a scene whose drawing is clipped or invisible measures nothing)", cur.name);
    }
    if (n_scenes == cap_scenes) {
        cap_scenes = cap_scenes ? cap_scenes * 2 : 64;
        scenes = realloc(scenes, (size_t)cap_scenes * sizeof(Scene));
        if (scenes == NULL) {
            exit(2);
        }
    }
    scenes[n_scenes++] = cur;
    memset(&cur, 0, sizeof(cur));
    cur_cap = 0;
}

u32 scenes_read(u32 x, u32 y, u32 w, u32 h) {
    u32 cmd[3];
    u32 n = 0;

    cmd[0] = 0xC0000000u;
    cmd[1] = ((y & 0x7FFu) << 16) | (x & 0x7FFu);
    cmd[2] = (h << 16) | w;
    gp0n(cmd, 3);
    while ((gpu_soft_status() >> 27) & 1u) {
        (void)gpu_soft_gpuread();
        n++;
    }
    return n;
}

static void put32(FILE *f, u32 v) {
    unsigned char b[4];

    b[0] = (unsigned char)v;
    b[1] = (unsigned char)(v >> 8);
    b[2] = (unsigned char)(v >> 16);
    b[3] = (unsigned char)(v >> 24);
    fwrite(b, 1, 4, f);
}

static void put16(FILE *f, u32 v) {
    unsigned char b[2];

    b[0] = (unsigned char)v;
    b[1] = (unsigned char)(v >> 8);
    fwrite(b, 1, 2, f);
}

int scenes_close(void) {
    char path[600];
    FILE *f;
    u32 i, j;

    if (in_scene) {
        fail("%s", "a scene was left open");
        scenes_end();
    }
    gpu_soft_set_tap(NULL, NULL);
    snprintf(path, sizeof(path), "%s/scenes.bin", out_dir);
    f = fopen(path, "wb");
    if (f == NULL) {
        perror(path);
        return errors + 1;
    }
    fwrite("GPUSCN02", 1, 8, f);
    put32(f, n_scenes);
    for (i = 0; i < n_scenes; i++) {
        u32 len = (u32)strlen(scenes[i].name);

        put16(f, len);
        fwrite(scenes[i].name, 1, len, f);
        put16(f, scenes[i].cell_w);
        put16(f, scenes[i].cell_h);
        put32(f, scenes[i].n);
        for (j = 0; j < scenes[i].n; j++) {
            put32(f, scenes[i].words[j]);
        }
        free(scenes[i].words);
    }
    if (fclose(f) != 0) {
        perror(path);
        errors++;
    }
    free(scenes);
    scenes = NULL;
    printf("pc-gpusoft: exported %u scenes to %s\n", n_scenes, out_dir);
    n_scenes = cap_scenes = 0;
    return errors;
}
