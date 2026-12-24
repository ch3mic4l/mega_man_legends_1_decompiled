/* The GPU input capture (gpucap.h). */
#include "gpucap.h"

#include "gpu_select.h"
#include "gpu_soft.h"

#include <stdlib.h>
#include <string.h>

#define VRAM_WORDS (GPU_SOFT_VRAM_W * GPU_SOFT_VRAM_H)
#define VRAM_U32 (VRAM_WORDS / 2)           /* two pixels a word */
#define CHUNK_MAX ((1u << 24) - 1u)         /* words in one chunk: the header holds 24 bits */

/* chunk kinds (tools/pc/redux_vram.py, Scene.chunks) */
#define KIND_GP0_CMD 0u
#define KIND_GP1 1u
#define KIND_GP0_DATA 2u
#define KIND_READ 3u
#define KIND_META 4u        /* capture metadata, never GPU input: both players skip it (here: one OT packet's word count) */

/* the recorded reset (src/pc/gpusoft/scenes.c, reset_fills; pc_gpusoft's tests compare the two): four fills of the VRAM's quarters */
static const u32 reset_fills[] = {
    0x02000000u, 0x00000000u, 0x01000200u,
    0x02000000u, 0x00000200u, 0x01000200u,
    0x02000000u, 0x01000000u, 0x01000200u,
    0x02000000u, 0x01000200u, 0x01000200u,
};

static int live;
static int have;                    /* a capture was begun (its snapshot and events are readable) */
static u16 *snap;                   /* the VRAM at gpucap_begin */
static GpuSoftEnv snap_env;
static GpuSoftDisplay snap_disp;
static u32 *ev;                     /* the recorded chunks */
static u32 ev_n, ev_cap;
static u32 hdr_at;                  /* index in ev of the open chunk's header */
static int hdr_kind = -1;
static u32 n_prims;
static int overflow, oom;

static void set_err(char *err, size_t n, const char *what) {
    if (err != NULL && n != 0) {
        snprintf(err, n, "%s", what);
    }
}

static void push(u32 w) {
    if (ev_n >= GPUCAP_MAX_EVENT_WORDS) {
        overflow = 1;
        return;
    }
    if (ev_n == ev_cap) {
        u32 cap = ev_cap != 0 ? ev_cap * 2 : 65536;
        u32 *p = realloc(ev, (size_t)cap * sizeof(u32));

        if (p == NULL) {
            oom = 1;
            return;
        }
        ev = p;
        ev_cap = cap;
    }
    ev[ev_n++] = w;
}

/* appends `count` words of chunk kind `kind`: a GP0 command is a chunk of its own, the other kinds extend the open chunk of the same kind
 * (src/pc/gpusoft/scenes.c, record) */
static void record(u32 kind, const u32 *words, u32 count) {
    u32 i;

    if (overflow || oom) {
        return;
    }
    if (kind == KIND_GP0_CMD || kind == KIND_META || hdr_kind != (int)kind || (ev[hdr_at] & CHUNK_MAX) + count > CHUNK_MAX) {
        hdr_at = ev_n;
        hdr_kind = (int)kind;
        push(kind << 24);
    }
    for (i = 0; i < count && !overflow && !oom; i++) {
        push(words[i]);
        ev[hdr_at]++;
    }
}

static void tap(int kind, const u32 *words, u32 count, void *user) {
    (void)user;
    switch (kind) {
    case GPU_SOFT_TAP_RESET: {
        static const u32 gp1[] = {0x00000000u};

        record(KIND_GP1, gp1, 1);
        record(KIND_GP0_CMD, reset_fills + 0, 3);
        record(KIND_GP0_CMD, reset_fills + 3, 3);
        record(KIND_GP0_CMD, reset_fills + 6, 3);
        record(KIND_GP0_CMD, reset_fills + 9, 3);
        break;
    }
    case GPU_SOFT_TAP_OT_PACKET: {
        record(KIND_META, &count, 1);               /* outside the words the GPU receives: an upload may continue across packets */
        break;
    }
    case GPU_SOFT_TAP_GP0_CMD: {
        u32 cmd = words[0] >> 24;

        if (cmd >= 0x20u && cmd <= 0x7Fu) {
            n_prims++;
        }
        record(KIND_GP0_CMD, words, count);
        break;
    }
    case GPU_SOFT_TAP_GP0_DATA:
        record(KIND_GP0_DATA, words, count);
        break;
    case GPU_SOFT_TAP_GP1:
        record(KIND_GP1, words, count);
        break;
    case GPU_SOFT_TAP_READ:
        record(KIND_READ, words, count);
        break;
    default:
        break;
    }
}

int gpucap_begin(char *err, size_t err_size) {
    if (live) {
        set_err(err, err_size, "a capture is already live");
        return -1;
    }
    if (gpu_soft_xfer_pending()) {
        set_err(err, err_size, "a GP0(A0h) upload is waiting for data: the GPU's state is not the words' alone");
        return -1;
    }
    if (snap == NULL) {
        snap = malloc((size_t)VRAM_WORDS * sizeof(u16));
        if (snap == NULL) {
            set_err(err, err_size, "out of memory");
            return -1;
        }
    }
    memcpy(snap, gpu_select_vram(), (size_t)VRAM_WORDS * sizeof(u16));     /* the drawing renderer's pixels (the sink switch) */
    gpu_soft_env(&snap_env);
    gpu_soft_display(&snap_disp);
    ev_n = 0;
    hdr_kind = -1;
    n_prims = 0;
    overflow = oom = 0;
    live = have = 1;
    gpu_soft_set_tap(tap, NULL);
    return 0;
}

int gpucap_active(void) {
    return live;
}

void gpucap_end(void) {
    if (live) {
        gpu_soft_set_tap(NULL, NULL);
        live = 0;
    }
}

u32 gpucap_event_words(void) {
    return have ? ev_n : 0;
}

u32 gpucap_primitives(void) {
    return have ? n_prims : 0;
}

/* the words of steps 1..3 */
static u32 prefix_words(void) {
    return 2u + 4u * 4u                     /* the reset: a GP1 chunk (header + 1) and four fills (header + 3 each) */
           + 4u + 1u + VRAM_U32             /* the upload: header + 3 command words, header + the image */
           + 6u * 2u                        /* six GP0(Exxh) chunks */
           + 1u + 5u;                       /* the display words: one GP1 chunk */
}

u32 *gpucap_scene_words(u32 *n, char *err, size_t err_size) {
    u32 total, *w, at = 0, i;
    GpuSoftDisplay d = snap_disp;

    if (!have) {
        set_err(err, err_size, "no capture was begun");
        return NULL;
    }
    if (overflow || oom) {
        set_err(err, err_size, overflow ? "the capture overflowed (more than 64 Mi words recorded)" : "out of memory while recording");
        return NULL;
    }
    total = prefix_words() + ev_n;
    w = malloc((size_t)total * sizeof(u32));
    if (w == NULL) {
        set_err(err, err_size, "out of memory");
        return NULL;
    }
    w[at++] = (KIND_GP1 << 24) | 1u;
    w[at++] = 0x00000000u;
    for (i = 0; i < 4; i++) {
        w[at++] = (KIND_GP0_CMD << 24) | 3u;
        memcpy(w + at, reset_fills + 3 * i, 3 * sizeof(u32));
        at += 3;
    }
    w[at++] = (KIND_GP0_CMD << 24) | 3u;
    w[at++] = 0xA0000000u;
    w[at++] = 0x00000000u;
    w[at++] = ((u32)GPU_SOFT_VRAM_H << 16) | (u32)GPU_SOFT_VRAM_W;
    w[at++] = (KIND_GP0_DATA << 24) | VRAM_U32;
    memcpy(w + at, snap, (size_t)VRAM_U32 * sizeof(u32));   /* two pixels a word, the low one first (a little-endian host) */
    at += VRAM_U32;
    for (i = 0; i < 6; i++) {
        w[at++] = (KIND_GP0_CMD << 24) | 1u;
        w[at++] = snap_env.e[i];
    }
    w[at++] = (KIND_GP1 << 24) | 5u;
    w[at++] = 0x08000000u | (u32)d.mode;
    w[at++] = 0x06000000u | (u32)d.hrange_x1 | ((u32)d.hrange_x2 << 12);
    w[at++] = 0x07000000u | (u32)d.vrange_y1 | ((u32)d.vrange_y2 << 10);
    w[at++] = 0x05000000u | (u32)d.start_x | ((u32)d.start_y << 10);
    w[at++] = 0x03000000u | (u32)d.display_off;
    memcpy(w + at, ev, (size_t)ev_n * sizeof(u32));
    at += ev_n;
    *n = at;
    return w;
}

int gpucap_write(FILE *f, const char *name, char *err, size_t err_size) {
    u32 n = 0, *w;
    size_t len = strlen(name);
    u32 count = 1, nwords;
    unsigned char head[8 + 4 + 2];
    unsigned char tail[2 + 2 + 4];

    if (len == 0 || len > 95) {
        set_err(err, err_size, "the scene name is empty or longer than 95 characters");
        return -1;
    }
    w = gpucap_scene_words(&n, err, err_size);
    if (w == NULL) {
        return -1;
    }
    nwords = n;
    memcpy(head, "GPUSCN02", 8);
    memcpy(head + 8, &count, 4);
    head[12] = (unsigned char)(len & 0xFF);
    head[13] = (unsigned char)(len >> 8);
    memset(tail, 0, 4);                         /* cell_w, cell_h: not a grid scene */
    memcpy(tail + 4, &nwords, 4);
    if (fwrite(head, 1, sizeof(head), f) != sizeof(head) || fwrite(name, 1, len, f) != len ||
        fwrite(tail, 1, sizeof(tail), f) != sizeof(tail) || fwrite(w, sizeof(u32), n, f) != n) {
        set_err(err, err_size, "writing the capture failed");
        free(w);
        return -1;
    }
    free(w);
    return 0;
}
