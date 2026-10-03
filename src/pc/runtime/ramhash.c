/* The PC side of the boot-rung RAM comparison: page hashes of ps1ram and the schema-1 JSON file (docs/pc-port.md). */
#include "ramhash.h"

#include "outpath.h"
#include "runtime.h"

#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define FNV_OFFSET 0x811C9DC5u
#define FNV_PRIME 0x01000193u

const char pc_ramhash_definition[] =
    "fnv1a32-words: h = 0x811C9DC5; per 32-bit little-endian word w of the page: h = ((h ^ w) * 0x01000193) mod 2^32; "
    "512 pages of 4096 bytes from 0x80000000";

typedef struct {
    int kind;
    u32 frame, window;
    int stage;
    u32 pages[PC_RAMHASH_PAGES];
} Checkpoint;

struct PcRamhash {
    char path[PATH_MAX];
    char tmp[PATH_MAX + 8];
    int max_checkpoints, margin;
    char exe_sha1[41];
    Checkpoint *cps;
    int n, cap;
    int nfinish;          /* Cd_request_finish checkpoints so far */
    int title_n;          /* the cd_finish number of the first one with the title window word; 0 = none yet */
};

static void set_err(char *err, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static void set_err(char *err, size_t n, const char *fmt, ...) {
    va_list ap;

    if (err != NULL && n != 0) {
        va_start(ap, fmt);
        vsnprintf(err, n, fmt, ap);
        va_end(ap);
    }
}

u32 pc_ramhash_page(const u8 *page) {
    u32 h = FNV_OFFSET, i;

    for (i = 0; i < PC_RAMHASH_PAGE_SIZE; i += 4) {
        u32 w = (u32)page[i] | ((u32)page[i + 1] << 8) | ((u32)page[i + 2] << 16) | ((u32)page[i + 3] << 24);

        h = (h ^ w) * FNV_PRIME;      /* u32 arithmetic: mod 2^32 */
    }
    return h;
}

void pc_ramhash_ram(u32 out[PC_RAMHASH_PAGES]) {
    u32 p;

    for (p = 0; p < PC_RAMHASH_PAGES; p++) {
        out[p] = pc_ramhash_page(ps1ram + (size_t)p * PC_RAMHASH_PAGE_SIZE);
    }
}

PcRamhash *pc_ramhash_open(const char *root, const char *file, int max_checkpoints, int margin, const char *exe_sha1, char *err,
                           size_t err_size) {
    PcRamhash *r;
    char dir[PATH_MAX], normal[PATH_MAX];
    const char *slash = strrchr(file, '/'), *base = slash != NULL ? slash + 1 : file;
    struct stat st;

    if (max_checkpoints < 0 || max_checkpoints >= PC_RAMHASH_MAX_CHECKPOINTS || margin < 0 || margin >= PC_RAMHASH_MAX_CHECKPOINTS) {
        set_err(err, err_size, "--checkpoints and --margin must be in 0..%d", PC_RAMHASH_MAX_CHECKPOINTS - 1);
        return NULL;
    }
    if (*base == 0 || strcmp(base, ".") == 0 || strcmp(base, "..") == 0) {
        set_err(err, err_size, "%s: not a file name", file);
        return NULL;
    }
    if (strlen(base) + strlen(".tmp") > NAME_MAX) {
        set_err(err, err_size, "the file name is %u characters: too long (the file system's limit is %d, and the temporary file adds 4)",
                (unsigned)strlen(base), NAME_MAX);
        return NULL;
    }
    if (slash == NULL) {
        snprintf(dir, sizeof(dir), ".");
    } else if (slash == file) {
        snprintf(dir, sizeof(dir), "/");
    } else if ((size_t)(slash - file) >= sizeof(dir)) {
        set_err(err, err_size, "%s: path too long", file);
        return NULL;
    } else {
        memcpy(dir, file, (size_t)(slash - file));
        dir[slash - file] = 0;
    }
    r = calloc(1, sizeof(*r));
    if (r == NULL) {
        set_err(err, err_size, "out of memory");
        return NULL;
    }
    if (pc_out_confine_dir(root, dir, normal, sizeof(normal), err, err_size) != 0) {
        free(r);
        return NULL;
    }
    if (pc_out_join(r->path, sizeof(r->path), normal, base) != 0 ||
        snprintf(r->tmp, sizeof(r->tmp), "%s.tmp", r->path) >= (int)sizeof(r->tmp)) {
        set_err(err, err_size, "%s: path too long", file);
        free(r);
        return NULL;
    }
    /* the result itself: a plain file or nothing (rename() would replace a link, not follow it, but a directory is an error to say now);
     * any other failure of lstat (a component that is not a directory, a name too long, no search permission) is one too */
    if (lstat(r->path, &st) == 0) {
        if (!S_ISREG(st.st_mode)) {
            set_err(err, err_size, "%s exists and is not a plain file", r->path);
            free(r);
            return NULL;
        }
    } else if (errno != ENOENT) {
        set_err(err, err_size, "cannot examine %s (%s)", r->path, strerror(errno));
        free(r);
        return NULL;
    }
    /* the output is usable now, not at checkpoint 0: the temporary file is created (and removed again) here, so an unwritable
     * directory, a temporary name that is a link or has another hard link, or a name the file system refuses is this call's failure */
    {
        FILE *probe = pc_out_open(r->tmp, err, err_size);

        if (probe == NULL) {
            free(r);
            return NULL;
        }
        fclose(probe);
        if (unlink(r->tmp) != 0) {
            set_err(err, err_size, "cannot remove the probe file %s (%s)", r->tmp, strerror(errno));
            free(r);
            return NULL;
        }
    }
    r->max_checkpoints = max_checkpoints;
    r->margin = margin;
    snprintf(r->exe_sha1, sizeof(r->exe_sha1), "%s", exe_sha1 != NULL ? exe_sha1 : "");
    return r;
}

int pc_ramhash_count(const PcRamhash *r) {
    return r->n;
}

const char *pc_ramhash_path(const PcRamhash *r) {
    return r->path;
}

int pc_ramhash_done(const PcRamhash *r) {
    if (r->n == 0) {
        return 0;
    }
    if (r->max_checkpoints > 0) {
        return r->n >= r->max_checkpoints + 1;
    }
    return r->title_n != 0 && r->nfinish >= r->title_n + r->margin;
}

static int write_json(const PcRamhash *r, char *err, size_t err_size) {
    FILE *f = pc_out_open(r->tmp, err, err_size);
    int i, ok = 1;
    u32 p;

    if (f == NULL) {
        return -1;
    }
    fprintf(f, "{\n \"schema\": 1,\n \"side\": \"pc\",\n");
    fprintf(f, " \"hash\": {\"algorithm\": \"fnv1a32-words\", \"offset\": \"0x%08x\", \"prime\": \"0x%08x\", \"page_size\": %u, "
               "\"pages\": %u, \"ram_base\": \"0x%08x\", \"definition\": \"%s\"},\n",
            FNV_OFFSET, FNV_PRIME, PC_RAMHASH_PAGE_SIZE, PC_RAMHASH_PAGES, PS1_KSEG0_BASE, pc_ramhash_definition);
    fprintf(f, " \"pc\": {\"exe_sha1\": \"%s\", \"complete\": %s},\n", r->exe_sha1, pc_ramhash_done(r) ? "true" : "false");
    if (r->max_checkpoints > 0) {
        fprintf(f, " \"selection\": {\"max_checkpoints\": %d, \"margin\": %d},\n", r->max_checkpoints, r->margin);
    } else {
        fprintf(f, " \"selection\": {\"max_checkpoints\": null, \"margin\": %d},\n", r->margin);
    }
    fprintf(f, " \"checkpoints\": [\n");
    for (i = 0; i < r->n; i++) {
        const Checkpoint *c = &r->cps[i];

        fprintf(f, "  {\"n\": %d, \"kind\": \"%s\", \"frame\": %u, \"state\": \"PC\", \"window\": \"0x%08x\", \"stage\": %d, \"pages\": [", i,
                c->kind == PC_RAMHASH_MAIN ? "main" : "cd_finish", (unsigned)c->frame, (unsigned)c->window, c->stage);
        for (p = 0; p < PC_RAMHASH_PAGES; p++) {
            fprintf(f, "%s\"%08x\"", p != 0 ? ", " : "", (unsigned)c->pages[p]);
        }
        fprintf(f, "]}%s\n", i + 1 < r->n ? "," : "");
    }
    fprintf(f, " ]\n}\n");
    ok = fflush(f) == 0 && ferror(f) == 0 && fsync(fileno(f)) == 0;
    if (fclose(f) != 0) {
        ok = 0;
    }
    if (!ok) {
        set_err(err, err_size, "writing %s failed", r->tmp);
        unlink(r->tmp);
        return -1;
    }
    if (rename(r->tmp, r->path) != 0) {
        set_err(err, err_size, "cannot rename %s to %s", r->tmp, r->path);
        unlink(r->tmp);
        return -1;
    }
    return 0;
}

int pc_ramhash_checkpoint(PcRamhash *r, PcRamhashKind kind, u32 frame, u32 window, int stage, char *err, size_t err_size) {
    Checkpoint *c;

    if ((r->n == 0) != (kind == PC_RAMHASH_MAIN)) {
        set_err(err, err_size, "checkpoint %d: kind %s is out of order (main first, then cd_finish only)", r->n,
                kind == PC_RAMHASH_MAIN ? "main" : "cd_finish");
        return -1;
    }
    if (r->n >= PC_RAMHASH_MAX_CHECKPOINTS) {
        set_err(err, err_size, "more than %d checkpoints without the stop rule being met", PC_RAMHASH_MAX_CHECKPOINTS);
        return -1;
    }
    if (r->n == r->cap) {
        int cap = r->cap != 0 ? r->cap * 2 : 8;
        Checkpoint *grown = realloc(r->cps, (size_t)cap * sizeof(*grown));

        if (grown == NULL) {
            set_err(err, err_size, "out of memory");
            return -1;
        }
        r->cps = grown;
        r->cap = cap;
    }
    c = &r->cps[r->n];
    c->kind = kind;
    c->frame = frame;
    c->window = window;
    c->stage = stage;
    pc_ramhash_ram(c->pages);
    r->n++;
    if (kind == PC_RAMHASH_CD_FINISH) {
        r->nfinish++;
        if (window == PC_RAMHASH_TITLE_WORD && r->title_n == 0) {
            r->title_n = r->nfinish;
        }
    }
    return write_json(r, err, err_size);
}

void pc_ramhash_close(PcRamhash *r) {
    if (r != NULL) {
        free(r->cps);
        free(r);
    }
}
