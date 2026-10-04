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

const char pc_ramhash_lines_definition[] =
    "fnv1a32-words: h = 0x811C9DC5; per 32-bit little-endian word w of the line: h = ((h ^ w) * 0x01000193) mod 2^32; "
    "512 pages of 4096 bytes from 0x80000000, 64 lines of 64 bytes per page, 16 words per line";

typedef struct {
    int kind;
    u32 frame, window;
    int stage;
    u32 pages[PC_RAMHASH_PAGES];
    u32 *lines;           /* PC_RAMHASH_PAGES * PC_RAMHASH_LINES hashes when the lines file is on, else NULL */
} Checkpoint;

struct PcRamhash {
    char path[PATH_MAX];
    char tmp[PATH_MAX + 8];
    int max_checkpoints, margin;
    char exe_sha1[41];
    Checkpoint *cps;
    int n, cap;
    char lines_path[PATH_MAX];
    char lines_tmp[PATH_MAX + 8];
    int lines_on;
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

static u32 fnv_words(const u8 *p, u32 n) {
    u32 h = FNV_OFFSET, i;

    for (i = 0; i < n; i += 4) {
        u32 w = (u32)p[i] | ((u32)p[i + 1] << 8) | ((u32)p[i + 2] << 16) | ((u32)p[i + 3] << 24);

        h = (h ^ w) * FNV_PRIME;      /* u32 arithmetic: mod 2^32 */
    }
    return h;
}

u32 pc_ramhash_page(const u8 *page) {
    return fnv_words(page, PC_RAMHASH_PAGE_SIZE);
}

u32 pc_ramhash_line(const u8 *line) {
    return fnv_words(line, PC_RAMHASH_LINE_SIZE);
}

void pc_ramhash_ram_lines(u32 out[PC_RAMHASH_PAGES * PC_RAMHASH_LINES]) {
    u32 i;

    for (i = 0; i < PC_RAMHASH_PAGES * PC_RAMHASH_LINES; i++) {
        out[i] = pc_ramhash_line(ps1ram + (size_t)i * PC_RAMHASH_LINE_SIZE);
    }
}

void pc_ramhash_ram(u32 out[PC_RAMHASH_PAGES]) {
    u32 p;

    for (p = 0; p < PC_RAMHASH_PAGES; p++) {
        out[p] = pc_ramhash_page(ps1ram + (size_t)p * PC_RAMHASH_PAGE_SIZE);
    }
}

/* One output file's names, worked out without creating, truncating or removing anything: the confinement of its directory, the result's
 * name, its temporary file's, and both again behind the directory's real path (`real`, `real_tmp`; what two spellings of one place
 * have in common), and the result's lstat (a plain file or nothing: rename() would replace a link, not follow it, but a directory is
 * an error to say now; any other failure of lstat, such as a component that is not a directory, is one too).
 * path/real are PATH_MAX bytes, tmp/real_tmp PATH_MAX + 8. 0, or -1 with a message. */
static int resolve_output(const char *root, const char *file, char *path, char *tmp, char *real, char *real_tmp, char *err,
                          size_t err_size) {
    char dir[PATH_MAX], normal[PATH_MAX], real_dir[PATH_MAX];
    const char *slash = strrchr(file, '/'), *base = slash != NULL ? slash + 1 : file;
    struct stat st;

    if (*base == 0 || strcmp(base, ".") == 0 || strcmp(base, "..") == 0) {
        set_err(err, err_size, "not a file name: %s", file);
        return -1;
    }
    if (strlen(base) + strlen(".tmp") > NAME_MAX) {
        set_err(err, err_size, "the file name is %u characters: too long (the file system's limit is %d, and the temporary file adds 4)",
                (unsigned)strlen(base), NAME_MAX);
        return -1;
    }
    if (slash == NULL) {
        snprintf(dir, sizeof(dir), ".");
    } else if (slash == file) {
        snprintf(dir, sizeof(dir), "/");
    } else if ((size_t)(slash - file) >= sizeof(dir)) {
        set_err(err, err_size, "path too long: %s", file);
        return -1;
    } else {
        memcpy(dir, file, (size_t)(slash - file));
        dir[slash - file] = 0;
    }
    if (pc_out_confine_dir(root, dir, normal, sizeof(normal), err, err_size) != 0) {
        return -1;
    }
    if (pc_out_join(path, PATH_MAX, normal, base) != 0 || snprintf(tmp, PATH_MAX + 8, "%s.tmp", path) >= PATH_MAX + 8) {
        set_err(err, err_size, "path too long: %s", file);
        return -1;
    }
    if (realpath(normal, real_dir) == NULL || pc_out_join(real, PATH_MAX, real_dir, base) != 0 ||
        snprintf(real_tmp, PATH_MAX + 8, "%s.tmp", real) >= PATH_MAX + 8) {
        set_err(err, err_size, "cannot resolve the directory: %s", file);
        return -1;
    }
    if (lstat(path, &st) == 0) {
        if (!S_ISREG(st.st_mode)) {
            set_err(err, err_size, "exists and is not a plain file: %s", path);
            return -1;
        }
    } else if (errno != ENOENT) {
        set_err(err, err_size, "cannot examine (%s): %s", strerror(errno), path);
        return -1;
    }
    return 0;
}

/* The output is usable now, not at checkpoint 0: the temporary file is created (and removed again) here, so an unwritable directory,
 * a temporary name that is a link or has another hard link, or a name the file system refuses is this call's failure. Only after
 * every name of the run has been checked against every other (pc_ramhash_open): this is what truncates and unlinks. */
static int probe_output(const char *tmp, char *err, size_t err_size) {
    FILE *probe = pc_out_open(tmp, err, err_size);

    if (probe == NULL) {
        return -1;
    }
    fclose(probe);
    if (unlink(tmp) != 0) {
        set_err(err, err_size, "cannot remove the probe file (%s): %s", strerror(errno), tmp);
        return -1;
    }
    return 0;
}

int pc_ramhash_names(const char *root, const char *file, const char *lines_file, PcOutName *names, int *n, char *err, size_t err_size) {
    char path[PATH_MAX], tmp[PATH_MAX + 8], real[PATH_MAX], real_tmp[PATH_MAX + 8];

    *n = 0;
    if (resolve_output(root, file, path, tmp, real, real_tmp, err, err_size) != 0) {
        return -1;
    }
    snprintf(names[0].path, sizeof(names[0].path), "%s", path);
    snprintf(names[0].real, sizeof(names[0].real), "%s", real);
    snprintf(names[1].path, sizeof(names[1].path), "%s", tmp);
    snprintf(names[1].real, sizeof(names[1].real), "%s", real_tmp);
    *n = 2;
    if (lines_file != NULL) {
        if (resolve_output(root, lines_file, path, tmp, real, real_tmp, err, err_size) != 0) {
            *n = 0;
            return -1;
        }
        snprintf(names[2].path, sizeof(names[2].path), "%s", path);
        snprintf(names[2].real, sizeof(names[2].real), "%s", real);
        snprintf(names[3].path, sizeof(names[3].path), "%s", tmp);
        snprintf(names[3].real, sizeof(names[3].real), "%s", real_tmp);
        *n = 4;
    }
    return 0;
}

PcRamhash *pc_ramhash_open(const char *root, const char *file, const char *lines_file, int max_checkpoints, int margin,
                           const char *exe_sha1, char *err, size_t err_size) {
    PcRamhash *r;
    char real[PATH_MAX], real_tmp[PATH_MAX + 8], lreal[PATH_MAX], lreal_tmp[PATH_MAX + 8];

    if (max_checkpoints < 0 || max_checkpoints >= PC_RAMHASH_MAX_CHECKPOINTS || margin < 0 || margin >= PC_RAMHASH_MAX_CHECKPOINTS) {
        set_err(err, err_size, "--checkpoints and --margin must be in 0..%d", PC_RAMHASH_MAX_CHECKPOINTS - 1);
        return NULL;
    }
    r = calloc(1, sizeof(*r));
    if (r == NULL) {
        set_err(err, err_size, "out of memory");
        return NULL;
    }
    if (resolve_output(root, file, r->path, r->tmp, real, real_tmp, err, err_size) != 0) {
        free(r);
        return NULL;
    }
    if (lines_file != NULL) {
        /* Both writers rename a temporary file over their result. One writer's result or temporary file must never be the other's: that
         * would truncate or replace it at every checkpoint and the run would still report success. So all four names (each as written and
         * behind the directory's real path) are compared before anything is created, truncated or removed. */
        if (resolve_output(root, lines_file, r->lines_path, r->lines_tmp, lreal, lreal_tmp, err, err_size) != 0) {
            free(r);
            return NULL;
        }
        if (strcmp(r->lines_path, r->path) == 0 || strcmp(lreal, real) == 0) {
            set_err(err, err_size, "the lines file is the page-hash file");
            free(r);
            return NULL;
        }
        if (strcmp(r->lines_path, r->tmp) == 0 || strcmp(lreal, real_tmp) == 0 || strcmp(r->lines_tmp, r->path) == 0 ||
            strcmp(lreal_tmp, real) == 0 || strcmp(r->lines_tmp, r->tmp) == 0 || strcmp(lreal_tmp, real_tmp) == 0) {
            set_err(err, err_size, "the lines file and the page-hash file collide: one's result is the other's temporary file (%s, %s)",
                    r->lines_path, r->path);
            free(r);
            return NULL;
        }
    }
    if (probe_output(r->tmp, err, err_size) != 0 || (lines_file != NULL && probe_output(r->lines_tmp, err, err_size) != 0)) {
        free(r);
        return NULL;
    }
    r->lines_on = lines_file != NULL;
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
        set_err(err, err_size, "writing the temporary file failed: %s", r->tmp);
        unlink(r->tmp);
        return -1;
    }
    if (rename(r->tmp, r->path) != 0) {
        set_err(err, err_size, "cannot rename the temporary file to its result (%s): %s -> %s", strerror(errno), r->tmp, r->path);
        unlink(r->tmp);
        return -1;
    }
    return 0;
}

/* The 64-byte-line hashes of every checkpoint: schema 1, kind "lines" (tools/pc/ramhash_compare.py narrows differing pages with it).
 * Per checkpoint 512 strings, one per page, of 64 x 8 hex digits. */
static int write_lines_json(const PcRamhash *r, char *err, size_t err_size) {
    FILE *f = pc_out_open(r->lines_tmp, err, err_size);
    int i, ok;
    u32 p, l;

    if (f == NULL) {
        return -1;
    }
    fprintf(f, "{\n \"schema\": 1,\n \"kind\": \"lines\",\n \"side\": \"pc\",\n");
    fprintf(f, " \"hash\": {\"algorithm\": \"fnv1a32-words\", \"line_size\": %u, \"lines_per_page\": %u, \"pages\": %u, "
               "\"ram_base\": \"0x%08x\", \"definition\": \"%s\"},\n",
            PC_RAMHASH_LINE_SIZE, PC_RAMHASH_LINES, PC_RAMHASH_PAGES, PS1_KSEG0_BASE, pc_ramhash_lines_definition);
    fprintf(f, " \"checkpoints\": [\n");
    for (i = 0; i < r->n; i++) {
        const Checkpoint *c = &r->cps[i];

        fprintf(f, "  {\"n\": %d, \"pages\": [\n", i);
        for (p = 0; p < PC_RAMHASH_PAGES; p++) {
            fprintf(f, "   \"");
            for (l = 0; l < PC_RAMHASH_LINES; l++) {
                fprintf(f, "%08x", (unsigned)c->lines[p * PC_RAMHASH_LINES + l]);
            }
            fprintf(f, "\"%s\n", p + 1 < PC_RAMHASH_PAGES ? "," : "");
        }
        fprintf(f, "  ]}%s\n", i + 1 < r->n ? "," : "");
    }
    fprintf(f, " ]\n}\n");
    ok = fflush(f) == 0 && ferror(f) == 0 && fsync(fileno(f)) == 0;
    if (fclose(f) != 0) {
        ok = 0;
    }
    if (!ok) {
        set_err(err, err_size, "writing the temporary lines file failed: %s", r->lines_tmp);
        unlink(r->lines_tmp);
        return -1;
    }
    if (rename(r->lines_tmp, r->lines_path) != 0) {
        set_err(err, err_size, "cannot rename the temporary lines file to its result (%s): %s -> %s", strerror(errno), r->lines_tmp, r->lines_path);
        unlink(r->lines_tmp);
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
    c->lines = NULL;
    if (r->lines_on) {
        c->lines = malloc((size_t)PC_RAMHASH_PAGES * PC_RAMHASH_LINES * sizeof(u32));
        if (c->lines == NULL) {
            set_err(err, err_size, "out of memory");
            return -1;
        }
        pc_ramhash_ram_lines(c->lines);
    }
    r->n++;
    if (kind == PC_RAMHASH_CD_FINISH) {
        r->nfinish++;
        if (window == PC_RAMHASH_TITLE_WORD && r->title_n == 0) {
            r->title_n = r->nfinish;
        }
    }
    if (write_json(r, err, err_size) != 0) {
        return -1;
    }
    return r->lines_on ? write_lines_json(r, err, err_size) : 0;
}

void pc_ramhash_close(PcRamhash *r) {
    if (r != NULL) {
        int i;

        for (i = 0; i < r->n; i++) {
            free(r->cps[i].lines);
        }
        free(r->cps);
        free(r);
    }
}
