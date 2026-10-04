/* Playing scene files through gpu_soft (scenes.h): `pc_gpusoft --play-scenes FILE DIR` and the capture tests. */
#include "scenes.h"

#include "gpu_soft.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define KIND_GP0_CMD 0u
#define KIND_GP1 1u
#define KIND_GP0_DATA 2u
#define KIND_READ 3u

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

        if (kind > KIND_READ || count > n - at) {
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

    if (size < 12 || memcmp(data, "GPUSCN01", 8) != 0) {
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

typedef struct {
    const char *dir;
    int failed;
} FileJob;

static void write_vram(u32 index, const char *name, u32 nwords, void *user) {
    FileJob *j = user;
    char path[600];
    FILE *f;
    const u16 *v = gpu_soft_vram();

    snprintf(path, sizeof(path), "%s/%04u.vram", j->dir, index);
    f = fopen(path, "wb");
    if (f == NULL || fwrite(v, sizeof(u16), (size_t)GPU_SOFT_VRAM_W * GPU_SOFT_VRAM_H, f) != (size_t)GPU_SOFT_VRAM_W * GPU_SOFT_VRAM_H ||
        fclose(f) != 0) {
        fprintf(stderr, "pc_gpusoft: cannot write %s: %s\n", path, strerror(errno));
        j->failed = 1;
        return;
    }
    printf("scene %u %s: %u words, VRAM hash 0x%08x -> %s\n", index, name, nwords, (unsigned)gpu_soft_vram_hash(), path);
}

int scenes_play_file(const char *file, const char *dir) {
    FILE *f = fopen(file, "rb");
    u8 *data = NULL;
    long size;
    FileJob job = {dir, 0};
    char err[256];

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
    if (mkdir(dir, 0777) != 0 && errno != EEXIST) {
        fprintf(stderr, "pc_gpusoft: cannot create %s: %s\n", dir, strerror(errno));
        free(data);
        return 2;
    }
    if (scenes_play_image(data, (size_t)size, write_vram, &job, err, sizeof(err)) != 0) {
        fprintf(stderr, "pc_gpusoft: %s: %s\n", file, err);
        free(data);
        return 2;
    }
    free(data);
    return job.failed ? 2 : 0;
}
