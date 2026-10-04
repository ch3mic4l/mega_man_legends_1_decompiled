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

/* One output file of the run: its two spellings (outpath.h's PcOutName; the result's name only: the temporary files are made at each write,
 * uniquely named, and never have a name of anyone's), the confined directory they lie in, and what the result was when first looked at. */
typedef struct {
    PcOutName name;
    char dir[PATH_MAX];
    PcOutState state;
} Output;

struct PcRamhash {
    char root[PATH_MAX];
    Output page, lines;
    int max_checkpoints, margin;
    char exe_sha1[41];
    Checkpoint *cps;
    int n, cap;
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
 * name in both spellings (as written, and behind the directory's real path), and the result's state (absent, or a plain file with a single
 * hard link: anything else is refused now, a symbolic link included). A name starting with outpath.h's temporary prefix is the temporary
 * files', never a result's. 0, or -1 with a message. */
static int resolve_output(Output *o, const char *root, const char *file, char *err, size_t err_size) {
    char dir[PATH_MAX], real_dir[PATH_MAX];
    const char *slash = strrchr(file, '/'), *base = slash != NULL ? slash + 1 : file;

    if (*base == 0 || strcmp(base, ".") == 0 || strcmp(base, "..") == 0) {
        set_err(err, err_size, "not a file name: %s", file);
        return -1;
    }
    if (strlen(base) > NAME_MAX) {
        set_err(err, err_size, "the file name is %u characters: too long (the file system's limit is %d): %s", (unsigned)strlen(base),
                NAME_MAX, file);
        return -1;
    }
    if (pc_out_name_reserved(base)) {
        set_err(err, err_size, "names starting with \"%s\" are the temporary files' (pick another name): %s", PC_OUT_TMP_PREFIX, file);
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
    if (pc_out_confine_dir(root, dir, o->dir, sizeof(o->dir), err, err_size) != 0) {
        return -1;
    }
    if (pc_out_join(o->name.path, PATH_MAX, o->dir, base) != 0) {
        set_err(err, err_size, "path too long: %s", file);
        return -1;
    }
    if (realpath(o->dir, real_dir) == NULL || pc_out_join(o->name.real, PATH_MAX, real_dir, base) != 0) {
        set_err(err, err_size, "cannot resolve the directory: %s", file);
        return -1;
    }
    return pc_out_final_state(o->name.path, &o->state, err, err_size);
}

/* The output is usable now, not at checkpoint 0: a temporary file is created (and removed again) in its directory, so an unwritable
 * directory or a name the file system refuses is this call's failure. Only after every name of the run has been compared with every other
 * (pc_ramhash_open): this creates and unlinks. The file is ours (O_EXCL, a unique name), so removing it can touch nothing else. */
static int probe_output(const Output *o, char *err, size_t err_size) {
    char tmp[PATH_MAX + 16];
    int fd = pc_out_tmp_create(o->dir, tmp, sizeof(tmp), err, err_size);

    if (fd < 0) {
        return -1;
    }
    close(fd);
    if (unlink(tmp) != 0) {
        set_err(err, err_size, "cannot remove the probe file (%s): %s", strerror(errno), tmp);
        return -1;
    }
    return 0;
}

/* The run's outputs resolved and compared, nothing created: the page file, and the lines file when there is one, which must not be the
 * page file (by either spelling): both writers rename a file over their result, so a shared name would replace one with the other at every
 * checkpoint and the run would still report success. */
static int resolve_outputs(PcRamhash *r, const char *root, const char *file, const char *lines_file, char *err, size_t err_size) {
    if (strlen(root) >= sizeof(r->root)) {
        set_err(err, err_size, "path too long: %s", root);
        return -1;
    }
    snprintf(r->root, sizeof(r->root), "%s", root);
    if (resolve_output(&r->page, root, file, err, err_size) != 0) {
        return -1;
    }
    r->lines_on = lines_file != NULL;
    if (r->lines_on) {
        if (resolve_output(&r->lines, root, lines_file, err, err_size) != 0) {
            return -1;
        }
        if (pc_out_name_same(&r->page.name, &r->lines.name)) {
            set_err(err, err_size, "the lines file is the page-hash file: %s", r->page.name.path);
            return -1;
        }
    }
    return 0;
}

int pc_ramhash_names(const char *root, const char *file, const char *lines_file, PcOutName *names, int *n, char *err, size_t err_size) {
    PcRamhash *r = calloc(1, sizeof(*r));

    *n = 0;
    if (r == NULL) {
        set_err(err, err_size, "out of memory");
        return -1;
    }
    if (resolve_outputs(r, root, file, lines_file, err, err_size) != 0) {
        free(r);
        return -1;
    }
    names[0] = r->page.name;
    *n = 1;
    if (r->lines_on) {
        names[1] = r->lines.name;
        *n = 2;
    }
    free(r);
    return 0;
}

PcRamhash *pc_ramhash_open(const char *root, const char *file, const char *lines_file, int max_checkpoints, int margin,
                           const char *exe_sha1, char *err, size_t err_size) {
    PcRamhash *r;

    if (max_checkpoints < 0 || max_checkpoints >= PC_RAMHASH_MAX_CHECKPOINTS || margin < 0 || margin >= PC_RAMHASH_MAX_CHECKPOINTS) {
        set_err(err, err_size, "--checkpoints and --margin must be in 0..%d", PC_RAMHASH_MAX_CHECKPOINTS - 1);
        return NULL;
    }
    r = calloc(1, sizeof(*r));
    if (r == NULL) {
        set_err(err, err_size, "out of memory");
        return NULL;
    }
    /* every name is looked at and compared first (nothing is created yet); only then are the directories tried */
    if (resolve_outputs(r, root, file, lines_file, err, err_size) != 0 || probe_output(&r->page, err, err_size) != 0 ||
        (r->lines_on && probe_output(&r->lines, err, err_size) != 0)) {
        free(r);
        return NULL;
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
    return r->page.name.path;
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

static void write_json(const PcRamhash *r, FILE *f) {
    int i;
    u32 p;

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
}

/* The 64-byte-line hashes of every checkpoint: schema 1, kind "lines" (tools/pc/ramhash_compare.py narrows differing pages with it).
 * Per checkpoint 512 strings, one per page, of 64 x 8 hex digits. */
static void write_lines_json(const PcRamhash *r, FILE *f) {
    int i;
    u32 p, l;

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
}

/* Rewrites one result whole: a uniquely named temporary file (outpath.h) in its directory, flushed and fsync'd, then renamed over it, so the
 * file on disk is always a complete document. The directory and the result are looked at again at the start and just before the rename (the
 * one step that touches the result): a link or another file put there since the start of the run is refused, never followed or replaced. */
static int publish(PcRamhash *r, Output *o, void (*body)(const PcRamhash *, FILE *), const char *what, char *err, size_t err_size) {
    char normal[PATH_MAX], tmp[PATH_MAX + 16];
    struct stat st;
    FILE *f;
    int fd, ok;

    if (pc_out_confine_dir(r->root, o->dir, normal, sizeof(normal), err, err_size) != 0 ||
        pc_out_final_unchanged(o->name.path, &o->state, err, err_size) != 0) {
        return -1;
    }
    fd = pc_out_tmp_create(o->dir, tmp, sizeof(tmp), err, err_size);
    if (fd < 0) {
        return -1;
    }
    f = fdopen(fd, "wb");
    if (f == NULL) {
        set_err(err, err_size, "cannot write (%s): %s", strerror(errno), tmp);
        close(fd);
        unlink(tmp);
        return -1;
    }
    body(r, f);
    ok = fflush(f) == 0 && ferror(f) == 0 && fsync(fd) == 0 && fstat(fd, &st) == 0;
    if (fclose(f) != 0) {
        ok = 0;
    }
    if (!ok) {
        set_err(err, err_size, "writing the temporary %sfile failed: %s", what, tmp);
        unlink(tmp);
        return -1;
    }
    if (pc_out_final_unchanged(o->name.path, &o->state, err, err_size) != 0) {
        unlink(tmp);
        return -1;
    }
    if (rename(tmp, o->name.path) != 0) {
        set_err(err, err_size, "cannot rename the temporary %sfile to its result (%s): %s -> %s", what, strerror(errno), tmp, o->name.path);
        unlink(tmp);
        return -1;
    }
    o->state.exists = 1;
    o->state.dev = (unsigned long long)st.st_dev;
    o->state.ino = (unsigned long long)st.st_ino;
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
    if (publish(r, &r->page, write_json, "", err, err_size) != 0) {
        return -1;
    }
    return r->lines_on ? publish(r, &r->lines, write_lines_json, "lines ", err, err_size) : 0;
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
