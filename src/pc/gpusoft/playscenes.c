/* Playing scene files through gpu_soft (scenes.h): `pc_gpusoft --play-scenes FILE DIR` and the capture tests. */
#include "scenes.h"

#include "framedump.h"
#include "gpu_soft.h"
#include "outpath.h"

#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define KIND_GP0_CMD 0u
#define KIND_GP1 1u
#define KIND_GP0_DATA 2u
#define KIND_READ 3u
#define KIND_META 4u

static void set_err(char *err, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static void set_err(char *err, size_t n, const char *fmt, ...) {
    va_list ap;

    if (err != NULL && n != 0) {
        va_start(ap, fmt);
        vsnprintf(err, n, fmt, ap);
        va_end(ap);
    }
}

static u32 le32(const u8 *p) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

int scenes_play_words(const u32 *words, u32 n, char *err, size_t err_size) {
    u32 at = 0;

    while (at < n) {
        u32 hdr = words[at++];
        u32 kind = hdr >> 24, count = hdr & ((1u << 24) - 1u), i; /* the chunk count: not an ordering-table link */

        if (kind > KIND_META || count > n - at) {
            set_err(err, err_size, "bad chunk header 0x%08x at word %u", hdr, at - 1);
            return -1;
        }
        switch (kind) {
        case KIND_GP0_CMD:
        case KIND_GP0_DATA:
            if (count != 0) {
                (void)gpu_soft_gp0(words + at, count);
            }
            break;
        case KIND_GP1:
            for (i = 0; i < count; i++) {
                gpu_soft_gp1(words[at + i]);
            }
            break;
        case KIND_META:     /* capture metadata (gpucap.h): not GPU input */
            break;
        default:        /* KIND_READ: the words gpu_soft read were the reference; the reads themselves are replayed */
            for (i = 0; i < count; i++) {
                (void)gpu_soft_gpuread();
            }
            break;
        }
        at += count;
    }
    return 0;
}

int scenes_play_image(const u8 *data, size_t size, ScenePlayed done, void *user, char *err, size_t err_size) {
    size_t pos = 12;
    u32 count, s;

    if (size >= 8 && memcmp(data, "GPUSCN01", 8) == 0) {
        set_err(err, err_size, "an old scenes file (GPUSCN01: no capture metadata chunk): write it again");
        return -1;
    }
    if (size < 12 || memcmp(data, "GPUSCN02", 8) != 0) {
        set_err(err, err_size, "not a scenes file (magic)");
        return -1;
    }
    count = le32(data + 8);
    for (s = 0; s < count; s++) {
        size_t nlen;
        char name[128];
        u32 nwords, i;
        u32 *words;
        int r;

        if (pos + 2 > size) {
            set_err(err, err_size, "truncated scenes file (scene %u)", s);
            return -1;
        }
        nlen = (size_t)data[pos] | ((size_t)data[pos + 1] << 8);
        pos += 2;
        if (nlen >= sizeof(name) || pos + nlen + 8 > size) {
            set_err(err, err_size, "truncated scenes file or a name too long (scene %u)", s);
            return -1;
        }
        memcpy(name, data + pos, nlen);
        name[nlen] = 0;
        pos += nlen + 4;                /* the cell size */
        nwords = le32(data + pos);
        pos += 4;
        if ((size - pos) / 4 < nwords) {
            set_err(err, err_size, "truncated scenes file (scene %u: %u words)", s, nwords);
            return -1;
        }
        words = malloc((size_t)(nwords != 0 ? nwords : 1) * sizeof(u32));
        if (words == NULL) {
            set_err(err, err_size, "out of memory");
            return -1;
        }
        for (i = 0; i < nwords; i++) {
            words[i] = le32(data + pos + 4 * (size_t)i);
        }
        pos += 4 * (size_t)nwords;
        gpu_soft_reset();
        r = scenes_play_words(words, nwords, err, err_size);
        free(words);
        if (r != 0) {
            return -1;
        }
        done(s, name, nwords, user);
    }
    if (pos != size) {
        set_err(err, err_size, "trailing bytes after the last scene");
        return -1;
    }
    return 0;
}

/* `--play-scenes FILE DIR` writes the game's VRAM, so it is confined like every other derived output (src/pc/runtime/outpath.h): DIR must
 * be an existing plain directory under <repository root>/build (PC_REPO_ROOT, baked in by tools/pc/configure_pc.py), every DIR/NNNN.vram
 * is looked at before anything is created (no symbolic link, no hard-linked file, no name made of a truncated path, none of them FILE
 * itself), and each is published through a temporary file and a rename (framedump.h). */
#ifndef PC_REPO_ROOT
#error "PC_REPO_ROOT must be defined (tools/pc/configure_pc.py passes it)"
#endif

#define MAX_SCENES 10000u      /* each destination is looked at before any is written: the table is sized up front */

typedef struct {
    PcFrameTarget *targets;
    u32 count;
    int failed;
} FileJob;

static int fill_vram(FILE *f, void *user, char *err, size_t err_size) {
    const u16 *v = user;
    size_t n = (size_t)GPU_SOFT_VRAM_W * GPU_SOFT_VRAM_H;

    if (fwrite(v, sizeof(u16), n, f) != n) {
        set_err(err, err_size, "short write: %s", strerror(errno));
        return -1;
    }
    return 0;
}

static void write_vram(u32 index, const char *name, u32 nwords, void *user) {
    FileJob *j = user;
    char err[PATH_MAX + 200];

    if (index >= j->count) {
        j->failed = 1;
        return;
    }
    if (pc_frametarget_write_with(&j->targets[index], fill_vram, (void *)gpu_soft_vram(), err, sizeof(err)) != 0) {
        fprintf(stderr, "pc_gpusoft: cannot write %s: %s\n", j->targets[index].path, err);
        j->failed = 1;
        return;
    }
    printf("scene %u %s: %u words, VRAM hash 0x%08x -> %s\n", index, name, nwords, (unsigned)gpu_soft_vram_hash(), j->targets[index].path);
}

/* every destination of the file's scenes, validated (nothing is created, opened, truncated or removed) and compared with the scene file */
static int preflight(PcFrameTarget **targets, u32 count, const char *file, const char *dir, char *err, size_t err_size) {
    char (*store)[PATH_MAX];
    const char **list = NULL;
    char in_real[PATH_MAX];
    u32 i;
    int which = 0, rc = -1;

    *targets = calloc(count != 0 ? count : 1, sizeof(PcFrameTarget));
    list = calloc(count != 0 ? count : 1, sizeof(*list));
    store = calloc(count != 0 ? count : 1, sizeof(*store));
    if (*targets == NULL || list == NULL || store == NULL) {
        set_err(err, err_size, "out of memory");
        goto done;
    }
    for (i = 0; i < count; i++) {
        char base[32];

        snprintf(base, sizeof(base), "%04u.vram", i);
        if (pc_out_join(store[i], PATH_MAX, dir, base) != 0) {
            set_err(err, err_size, "the output directory name is too long: %s", dir);
            goto done;
        }
        list[i] = store[i];
    }
    if (pc_frametargets_open(*targets, (int)count, PC_REPO_ROOT, list, NULL, 0, &which, err, err_size) != 0) {
        goto done;
    }
    if (realpath(file, in_real) != NULL) {
        for (i = 0; i < count; i++) {
            if (strcmp((*targets)[i].real, in_real) == 0 || strcmp((*targets)[i].path, in_real) == 0) {
                set_err(err, err_size, "the scene file is one of the outputs: %s", in_real);
                goto done;
            }
        }
    }
    rc = 0;
done:
    free(list);
    free(store);
    if (rc != 0) {
        free(*targets);
        *targets = NULL;
    }
    return rc;
}

int scenes_play_file(const char *file, const char *dir) {
    FILE *f = fopen(file, "rb");
    u8 *data = NULL;
    long size;
    FileJob job = {NULL, 0, 0};
    char err[PATH_MAX + 256];
    int rc = 2;

    if (f == NULL) {
        fprintf(stderr, "pc_gpusoft: cannot open %s: %s\n", file, strerror(errno));
        return 2;
    }
    if (fseek(f, 0, SEEK_END) != 0 || (size = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0 ||
        (data = malloc((size_t)(size != 0 ? size : 1))) == NULL || fread(data, 1, (size_t)size, f) != (size_t)size) {
        fprintf(stderr, "pc_gpusoft: cannot read %s\n", file);
        fclose(f);
        free(data);
        return 2;
    }
    fclose(f);
    if (size >= 8 && memcmp(data, "GPUSCN01", 8) == 0) {
        fprintf(stderr, "pc_gpusoft: %s: an old scenes file (GPUSCN01): write it again\n", file);
        goto done;
    }
    if (size < 12 || memcmp(data, "GPUSCN02", 8) != 0) {
        fprintf(stderr, "pc_gpusoft: %s: not a scenes file (magic)\n", file);
        goto done;
    }
    job.count = le32(data + 8);
    if (job.count > (size_t)size / 14u || job.count > MAX_SCENES) {   /* a scene is at least a name length, a cell size and a word count */
        fprintf(stderr, "pc_gpusoft: %s: truncated scenes file or too many scenes (%u)\n", file, job.count);
        goto done;
    }
    if (preflight(&job.targets, job.count, file, dir, err, sizeof(err)) != 0) {
        fprintf(stderr, "pc_gpusoft: %s\n", err);
        goto done;
    }
    if (scenes_play_image(data, (size_t)size, write_vram, &job, err, sizeof(err)) != 0) {
        fprintf(stderr, "pc_gpusoft: %s: %s\n", file, err);
        goto done;
    }
    rc = job.failed ? 2 : 0;
done:
    free(job.targets);
    free(data);
    return rc;
}
