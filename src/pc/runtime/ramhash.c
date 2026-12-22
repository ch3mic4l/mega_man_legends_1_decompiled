/* The PC side of the boot-rung RAM comparison: page hashes of ps1ram and the schema-1 JSON file (docs/pc-port.md). */
#include "ramhash.h"
#include "../path.h"

#include "outpath.h"
#include "runtime.h"
#include "sha1.h"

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
    u32 addr, nwords, keep;
    int has_when;
    u32 when;
    int guard;
} MaskRun;

typedef struct {
    int kind;
    u32 frame, window;
    int stage;
    u32 masked, violations, owned;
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
    MaskRun *runs;        /* the word mask (pc_ramhash_set_mask), sorted by address, disjoint */
    u32 nruns, mask_words;
    char mask_sha1[41];   /* "" = no mask */
    u8 *scratch;          /* the masked copy of ps1ram, PC_RAMHASH_RAM_BYTES */
    int has_guard;        /* some run is guarded: the ownership record is required */
    u32 (**own_runs)[2];  /* the ownership record (pc_ramhash_set_owned): per checkpoint its runs {address, nwords}... */
    u32 *own_nruns;       /* ...and their counts */
    u32 own_ncp;
    char own_sha1[41];    /* "" = no ownership record */
    u8 *own_bits;         /* one byte per RAM word: the words the checkpoint being taken has owned (rebuilt per checkpoint) */
};

#define RAM_BYTES (PC_RAMHASH_PAGES * PC_RAMHASH_PAGE_SIZE)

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

static void lines_of(const u8 *base, u32 out[PC_RAMHASH_PAGES * PC_RAMHASH_LINES]) {
    u32 i;

    for (i = 0; i < PC_RAMHASH_PAGES * PC_RAMHASH_LINES; i++) {
        out[i] = pc_ramhash_line(base + (size_t)i * PC_RAMHASH_LINE_SIZE);
    }
}

static void pages_of(const u8 *base, u32 out[PC_RAMHASH_PAGES]) {
    u32 p;

    for (p = 0; p < PC_RAMHASH_PAGES; p++) {
        out[p] = pc_ramhash_page(base + (size_t)p * PC_RAMHASH_PAGE_SIZE);
    }
}

void pc_ramhash_ram_lines(u32 out[PC_RAMHASH_PAGES * PC_RAMHASH_LINES]) {
    lines_of(ps1ram, out);
}

void pc_ramhash_ram(u32 out[PC_RAMHASH_PAGES]) {
    pages_of(ps1ram, out);
}

/* One output file's names, worked out without creating, truncating or removing anything: the confinement of its directory, the result's
 * name in both spellings (as written, and behind the directory's real path), and the result's state (absent, or a plain file with a single
 * hard link: anything else is refused now, a symbolic link included). A name starting with outpath.h's temporary prefix is the temporary
 * files', never a result's. 0, or -1 with a message. */
static int resolve_output(Output *o, const char *root, const char *file, char *err, size_t err_size) {
    char dir[PATH_MAX], real_dir[PATH_MAX];
    const char *slash = pc_path_last_separator(file, PC_WINDOWS_PATHS);
    const char *base = pc_path_basename(file, slash);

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
    } else if (pc_path_drive_root(file, slash, PC_WINDOWS_PATHS)) {
        snprintf(dir, sizeof(dir), "%.3s", file);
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

/* --- the word mask --------------------------------------------------------------------------------------------------------------- */

static int mask_parse_run(const char *line, MaskRun *run) {
    unsigned addr, n, keep, guard, when;
    char w[32], tail;

    if (sscanf(line, "run 0x%x %u 0x%x %31s %u%c", &addr, &n, &keep, w, &guard, &tail) != 5 || guard > 1) {
        return -1;
    }
    run->addr = addr;
    run->nwords = n;
    run->keep = keep;
    run->guard = (int)guard;
    run->has_when = strcmp(w, "*") != 0;
    run->when = 0;
    if (run->has_when) {
        char *end;
        unsigned long v = strtoul(w, &end, 16);

        if (strncmp(w, "0x", 2) != 0 || *end != 0 || end == w + 2) {
            return -1;
        }
        when = (unsigned)v;
        run->when = when;
    }
    return 0;
}

int pc_ramhash_set_mask(PcRamhash *r, const char *path, char *err, size_t err_size) {
    struct stat st;
    FILE *f;
    char *text, *p, *line, *runs_begin = NULL, *runs_end = NULL;
    size_t len;
    unsigned nruns = 0, nwords = 0;
    char want_sha1[64], got_sha1[41];
    u32 i, total = 0, k = 0;

    if (r->n != 0 || r->runs != NULL) {
        set_err(err, err_size, "the mask is set before the first checkpoint, once");
        return -1;
    }
    if (lstat(path, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0 || st.st_size > (off_t)(8 << 20)) {
        set_err(err, err_size, "the mask file is not a plain file of 1 byte to 8 MiB: %s", path);
        return -1;
    }
    f = fopen(path, "rb");
    if (f == NULL) {
        set_err(err, err_size, "cannot read the mask file (%s): %s", strerror(errno), path);
        return -1;
    }
    len = (size_t)st.st_size;
    text = malloc(len + 1);
    if (text == NULL || fread(text, 1, len, f) != len) {
        set_err(err, err_size, "cannot read the mask file: %s", path);
        free(text);
        fclose(f);
        return -1;
    }
    fclose(f);
    text[len] = 0;
    if (memchr(text, 0, len) != NULL || len == 0 || text[len - 1] != '\n') {
        set_err(err, err_size, "the mask file is not text ending in a newline: %s", path);
        free(text);
        return -1;
    }
    /* header: rammask 1 / sha1 <40 hex> / runs N words W */
    line = text;
    p = line + 9;
    if (strncmp(line, "rammask 1\n", 10) != 0) {
        set_err(err, err_size, "not a `rammask 1` file: %s", path);
        goto bad;
    }
    line = p + 1;
    p = strchr(line, '\n');
    if (p == NULL) {
        set_err(err, err_size, "the mask file ends inside its header: %s", path);
        goto bad;
    }
    *p = 0;
    if (sscanf(line, "sha1 %63s", want_sha1) != 1 || strlen(want_sha1) != 40 || strspn(want_sha1, "0123456789abcdef") != 40) {
        set_err(err, err_size, "the mask file's sha1 line is malformed: %s", path);
        goto bad;
    }
    line = p + 1;
    p = strchr(line, '\n');
    if (p == NULL) {
        set_err(err, err_size, "the mask file ends inside its header: %s", path);
        goto bad;
    }
    *p = 0;
    {
        char tail;

        if (sscanf(line, "runs %u words %u%c", &nruns, &nwords, &tail) != 2 || nruns > PC_RAMHASH_MASK_MAX_RUNS) {
            set_err(err, err_size, "the mask file's runs line is malformed (or more than %d runs): %s", PC_RAMHASH_MASK_MAX_RUNS, path);
            goto bad;
        }
    }
    runs_begin = p + 1;
    r->runs = calloc(nruns != 0 ? nruns : 1, sizeof(*r->runs));
    if (r->runs == NULL) {
        set_err(err, err_size, "out of memory");
        goto bad;
    }
    line = runs_begin;
    for (k = 0; k < nruns; k++) {
        p = strchr(line, '\n');
        if (p == NULL) {
            set_err(err, err_size, "the mask file ends before its %u runs: %s", nruns, path);
            goto bad;
        }
        *p = 0;
        if (mask_parse_run(line, &r->runs[k]) != 0) {
            set_err(err, err_size, "malformed run line %u of the mask file: %.60s", k + 1, line);
            goto bad;
        }
        *p = '\n';
        line = p + 1;
    }
    runs_end = line;
    if (strcmp(line, "end\n") != 0) {
        set_err(err, err_size, "the mask file does not end with `end` after its %u runs: %s", nruns, path);
        goto bad;
    }
    for (i = 0; i < nruns; i++) {
        const MaskRun *m = &r->runs[i];

        if (m->addr < PS1_KSEG0_BASE || (m->addr & 3u) != 0 || m->nwords == 0 || m->nwords > RAM_BYTES / 4 ||
            (unsigned long long)(m->addr - PS1_KSEG0_BASE) + 4ull * m->nwords > RAM_BYTES) {
            set_err(err, err_size, "mask run %u (0x%08x, %u words) is outside the RAM or misaligned", i + 1, (unsigned)m->addr, (unsigned)m->nwords);
            goto bad;
        }
        if (i != 0 && r->runs[i - 1].addr + 4u * r->runs[i - 1].nwords > m->addr) {
            set_err(err, err_size, "mask run %u (0x%08x) is not after the end of run %u (runs are sorted and disjoint)", i + 1, (unsigned)m->addr, i);
            goto bad;
        }
        total += m->nwords;
        if (m->guard) {
            r->has_guard = 1;
        }
    }
    if (total != nwords) {
        set_err(err, err_size, "the mask file's header says %u words, its runs hold %u", nwords, (unsigned)total);
        goto bad;
    }
    pc_sha1_hex_of(runs_begin, (size_t)(runs_end - runs_begin), got_sha1);
    if (strcmp(got_sha1, want_sha1) != 0) {
        set_err(err, err_size, "the SHA-1 of the mask file's runs is %s, its header says %s (an edited file)", got_sha1, want_sha1);
        goto bad;
    }
    r->scratch = malloc(RAM_BYTES);
    if (r->scratch == NULL) {
        set_err(err, err_size, "out of memory");
        goto bad;
    }
    r->nruns = nruns;
    r->mask_words = total;
    snprintf(r->mask_sha1, sizeof(r->mask_sha1), "%s", got_sha1);
    free(text);
    return 0;
bad:
    free(r->runs);
    r->runs = NULL;
    r->has_guard = 0;
    free(text);
    return -1;
}

/* The ownership record (tools/pc/ramhash_mask.py `owned_text`):
 *     ramowned 1 / mask <40 hex> / sha1 <40 hex: SHA-1 of the cp lines> / checkpoints N / cp <n> <-|0x<addr>:<nwords>,...> x N / end
 * Redux's probe writes, per checkpoint, the guarded words a load has written since checkpoint 0; those are compared here, not masked. */
int pc_ramhash_set_owned(PcRamhash *r, const char *path, char *err, size_t err_size) {
    struct stat st;
    FILE *f;
    char *text = NULL, *line, *p, *cps_begin, *cps_end;
    size_t len;
    char want_mask[64], want_sha1[64], got_sha1[41];
    unsigned ncp = 0;
    u32 k, i;
    char tail;

    if (r->runs == NULL || r->n != 0 || r->own_runs != NULL) {
        set_err(err, err_size, "the ownership record is set after the mask and before the first checkpoint, once");
        return -1;
    }
    if (lstat(path, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0 || st.st_size > (off_t)(8 << 20)) {
        set_err(err, err_size, "the ownership file is not a plain file of 1 byte to 8 MiB: %s", path);
        return -1;
    }
    f = fopen(path, "rb");
    if (f == NULL) {
        set_err(err, err_size, "cannot read the ownership file (%s): %s", strerror(errno), path);
        return -1;
    }
    len = (size_t)st.st_size;
    text = malloc(len + 1);
    if (text == NULL || fread(text, 1, len, f) != len) {
        set_err(err, err_size, "cannot read the ownership file: %s", path);
        free(text);
        fclose(f);
        return -1;
    }
    fclose(f);
    text[len] = 0;
    if (memchr(text, 0, len) != NULL || text[len - 1] != '\n') {
        set_err(err, err_size, "the ownership file is not text ending in a newline: %s", path);
        goto bad;
    }
    line = text;
    if (strncmp(line, "ramowned 1\n", 11) != 0) {
        set_err(err, err_size, "not a `ramowned 1` file: %s", path);
        goto bad;
    }
    line += 11;
    for (i = 0; i < 3; i++) {
        p = strchr(line, '\n');
        if (p == NULL) {
            set_err(err, err_size, "the ownership file ends inside its header: %s", path);
            goto bad;
        }
        *p = 0;
        if (i == 0 && (sscanf(line, "mask %63s", want_mask) != 1 || strlen(want_mask) != 40 || strspn(want_mask, "0123456789abcdef") != 40)) {
            set_err(err, err_size, "the ownership file's mask line is malformed: %s", path);
            goto bad;
        }
        if (i == 1 && (sscanf(line, "sha1 %63s", want_sha1) != 1 || strlen(want_sha1) != 40 || strspn(want_sha1, "0123456789abcdef") != 40)) {
            set_err(err, err_size, "the ownership file's sha1 line is malformed: %s", path);
            goto bad;
        }
        if (i == 2 && (sscanf(line, "checkpoints %u%c", &ncp, &tail) != 1 || ncp == 0 || ncp > PC_RAMHASH_MAX_CHECKPOINTS)) {
            set_err(err, err_size, "the ownership file's checkpoints line is malformed: %s", path);
            goto bad;
        }
        line = p + 1;
    }
    if (strcmp(want_mask, r->mask_sha1) != 0) {
        set_err(err, err_size, "the ownership file belongs to mask %s, the mask in use is %s", want_mask, r->mask_sha1);
        goto bad;
    }
    cps_begin = line;
    cps_end = text + len >= line + 4 ? text + len - 4 : NULL;
    if (cps_end == NULL || strcmp(cps_end, "end\n") != 0) {
        set_err(err, err_size, "the ownership file does not end with `end` after its checkpoints: %s", path);
        goto bad;
    }
    pc_sha1_hex_of(cps_begin, (size_t)(cps_end - cps_begin), got_sha1);      /* before the parse below cuts the lines up */
    if (strcmp(got_sha1, want_sha1) != 0) {
        set_err(err, err_size, "the SHA-1 of the ownership file's cp lines is %s, its header says %s (an edited file)", got_sha1, want_sha1);
        goto bad;
    }
    r->own_runs = calloc(ncp, sizeof(*r->own_runs));
    r->own_nruns = calloc(ncp, sizeof(*r->own_nruns));
    if (r->own_runs == NULL || r->own_nruns == NULL) {
        set_err(err, err_size, "out of memory");
        goto bad;
    }
    r->own_ncp = ncp;
    for (k = 0; k < ncp; k++) {
        unsigned n_cp, nruns = 0;
        char *tok, *save = NULL;
        u32 (*runs)[2] = NULL;
        unsigned long long prev_end = PS1_KSEG0_BASE;
        char *eol = strchr(line, '\n');

        if (eol == NULL) {
            set_err(err, err_size, "the ownership file ends before its %u checkpoints: %s", ncp, path);
            goto bad;
        }
        *eol = 0;
        if (sscanf(line, "cp %u ", &n_cp) != 1 || n_cp != k) {
            set_err(err, err_size, "ownership line %u is not `cp %u <runs>`", k, k);
            goto bad;
        }
        tok = line + 3;
        while (*tok >= '0' && *tok <= '9') {
            tok++;
        }
        if (*tok != ' ') {
            set_err(err, err_size, "ownership line %u is not `cp %u <runs>`", k, k);
            goto bad;
        }
        tok++;
        if (strcmp(tok, "-") != 0) {
            char *part;
            unsigned cap = 0;

            for (part = strtok_r(tok, ",", &save); part != NULL; part = strtok_r(NULL, ",", &save)) {
                unsigned addr, n;
                char c1;

                if (sscanf(part, "0x%x:%u%c", &addr, &n, &c1) != 2 || strlen(part) < 12 || part[10] != ':') {
                    set_err(err, err_size, "ownership line %u: malformed run %.40s", k, part);
                    free(runs);
                    goto bad;
                }
                if ((addr & 3u) != 0 || addr < PS1_KSEG0_BASE || n == 0 || (unsigned long long)addr < prev_end || (nruns != 0 && addr == prev_end) ||
                    (unsigned long long)(addr - PS1_KSEG0_BASE) + 4ull * n > RAM_BYTES) {
                    set_err(err, err_size, "ownership line %u: run %.40s is out of order, adjacent to the one before, misaligned or outside the RAM", k, part);
                    free(runs);
                    goto bad;
                }
                if (nruns == cap) {
                    u32 (*grown)[2];

                    cap = cap != 0 ? cap * 2 : 8;
                    grown = realloc(runs, (size_t)cap * sizeof(*runs));
                    if (grown == NULL) {
                        set_err(err, err_size, "out of memory");
                        free(runs);
                        goto bad;
                    }
                    runs = grown;
                }
                runs[nruns][0] = addr;
                runs[nruns][1] = n;
                nruns++;
                prev_end = (unsigned long long)addr + 4ull * n;
            }
        }
        *eol = '\n';
        r->own_runs[k] = runs;
        r->own_nruns[k] = nruns;
        line = eol + 1;
    }
    if (line != cps_end) {
        set_err(err, err_size, "the ownership file has more lines than its %u checkpoints: %s", ncp, path);
        goto bad;
    }
    r->own_bits = malloc(RAM_BYTES / 4);
    if (r->own_bits == NULL) {
        set_err(err, err_size, "out of memory");
        goto bad;
    }
    snprintf(r->own_sha1, sizeof(r->own_sha1), "%s", got_sha1);
    free(text);
    return 0;
bad:
    for (k = 0; k < r->own_ncp; k++) {
        free(r->own_runs[k]);
    }
    free(r->own_runs);
    free(r->own_nruns);
    r->own_runs = NULL;
    r->own_nruns = NULL;
    r->own_ncp = 0;
    free(text);
    return -1;
}

const char *pc_ramhash_owned_sha1(const PcRamhash *r) {
    return r->own_runs != NULL ? r->own_sha1 : NULL;
}

u32 pc_ramhash_checkpoint_owned(const PcRamhash *r, int n) {
    return n >= 0 && n < r->n ? r->cps[n].owned : 0;
}

const char *pc_ramhash_mask_sha1(const PcRamhash *r) {
    return r->runs != NULL ? r->mask_sha1 : NULL;
}

u32 pc_ramhash_mask_words(const PcRamhash *r) {
    return r->runs != NULL ? r->mask_words : 0;
}

u32 pc_ramhash_checkpoint_masked(const PcRamhash *r, int n) {
    return n >= 0 && n < r->n ? r->cps[n].masked : 0;
}

u32 pc_ramhash_checkpoint_violations(const PcRamhash *r, int n) {
    return n >= 0 && n < r->n ? r->cps[n].violations : 0;
}

/* The masked copy of ps1ram for checkpoint `n`, whose window word is `window`: the words of the runs that apply are ANDed with `keep`,
 * except the words of a guarded run that the ownership record says a load has written since checkpoint 0 (compared as they are). */
static void mask_apply(PcRamhash *r, int n, u32 window, u32 *masked, u32 *violations, u32 *owned) {
    u32 i, k;

    memcpy(r->scratch, ps1ram, RAM_BYTES);
    *masked = *violations = *owned = 0;
    if (r->own_bits != NULL) {
        memset(r->own_bits, 0, RAM_BYTES / 4);
        for (i = 0; i < r->own_nruns[n]; i++) {
            for (k = 0; k < r->own_runs[n][i][1]; k++) {
                r->own_bits[(r->own_runs[n][i][0] - PS1_KSEG0_BASE) / 4 + k] = 1;
            }
        }
    }
    for (i = 0; i < r->nruns; i++) {
        const MaskRun *m = &r->runs[i];
        u8 *w = r->scratch + (m->addr - PS1_KSEG0_BASE);

        if (m->has_when && m->when != window) {
            continue;
        }
        for (k = 0; k < m->nwords; k++, w += 4) {
            u32 v;

            if (m->guard && r->own_bits[(m->addr - PS1_KSEG0_BASE) / 4 + k] != 0) {
                (*owned)++;
                continue;
            }
            v = (u32)w[0] | ((u32)w[1] << 8) | ((u32)w[2] << 16) | ((u32)w[3] << 24);
            if (m->guard && (v & ~m->keep) != 0) {
                (*violations)++;
            }
            v &= m->keep;
            w[0] = (u8)v;
            w[1] = (u8)(v >> 8);
            w[2] = (u8)(v >> 16);
            w[3] = (u8)(v >> 24);
            (*masked)++;
        }
    }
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

/* " \"mask\": {sha1, runs, words},\n" or null: the list the hashes were made with (the comparer requires it to be the list in use); then
 * " \"owned\": {sha1},\n" or null: the ownership record read (the comparer requires it to be the one Redux's file carries) */
static void write_mask_field(const PcRamhash *r, FILE *f) {
    if (r->runs != NULL) {
        fprintf(f, " \"mask\": {\"sha1\": \"%s\", \"runs\": %u, \"words\": %u},\n", r->mask_sha1, (unsigned)r->nruns, (unsigned)r->mask_words);
    } else {
        fprintf(f, " \"mask\": null,\n");
    }
    if (r->own_runs != NULL) {
        fprintf(f, " \"owned\": {\"sha1\": \"%s\"},\n", r->own_sha1);
    } else {
        fprintf(f, " \"owned\": null,\n");
    }
}

static void write_json(const PcRamhash *r, FILE *f) {
    int i;
    u32 p;

    fprintf(f, "{\n \"schema\": 1,\n \"side\": \"pc\",\n");
    fprintf(f, " \"hash\": {\"algorithm\": \"fnv1a32-words\", \"offset\": \"0x%08x\", \"prime\": \"0x%08x\", \"page_size\": %u, "
               "\"pages\": %u, \"ram_base\": \"0x%08x\", \"definition\": \"%s\"},\n",
            FNV_OFFSET, FNV_PRIME, PC_RAMHASH_PAGE_SIZE, PC_RAMHASH_PAGES, PS1_KSEG0_BASE, pc_ramhash_definition);
    fprintf(f, " \"pc\": {\"exe_sha1\": \"%s\", \"complete\": %s},\n", r->exe_sha1, pc_ramhash_done(r) ? "true" : "false");
    write_mask_field(r, f);
    if (r->max_checkpoints > 0) {
        fprintf(f, " \"selection\": {\"max_checkpoints\": %d, \"margin\": %d},\n", r->max_checkpoints, r->margin);
    } else {
        fprintf(f, " \"selection\": {\"max_checkpoints\": null, \"margin\": %d},\n", r->margin);
    }
    fprintf(f, " \"checkpoints\": [\n");
    for (i = 0; i < r->n; i++) {
        const Checkpoint *c = &r->cps[i];

        fprintf(f, "  {\"n\": %d, \"kind\": \"%s\", \"frame\": %u, \"state\": \"PC\", \"window\": \"0x%08x\", \"stage\": %d, \"masked\": %u, "
                  "\"guard_violations\": %u, \"owned_words\": %u, \"pages\": [", i,
                c->kind == PC_RAMHASH_MAIN ? "main" : "cd_finish", (unsigned)c->frame, (unsigned)c->window, c->stage, (unsigned)c->masked,
                (unsigned)c->violations, (unsigned)c->owned);
        for (p = 0; p < PC_RAMHASH_PAGES; p++) {
            fprintf(f, "%s\"%08x\"", p != 0 ? ", " : "", (unsigned)c->pages[p]);
        }
        fprintf(f, "]}%s\n", i + 1 < r->n ? "," : "");
    }
    fprintf(f, " ]\n}\n");
}

/* The 64-byte-line hashes of every checkpoint: schema 1, kind "lines" (tools/pc/ramhash_compare.py narrows differing pages with it).
 * Per checkpoint the three counts of the page file's checkpoint (masked, guard_violations, owned_words: the comparer requires them in
 * a masked file and checks them against the page file) and 512 strings, one per page, of 64 x 8 hex digits. */
static void write_lines_json(const PcRamhash *r, FILE *f) {
    int i;
    u32 p, l;

    fprintf(f, "{\n \"schema\": 1,\n \"kind\": \"lines\",\n \"side\": \"pc\",\n");
    fprintf(f, " \"hash\": {\"algorithm\": \"fnv1a32-words\", \"line_size\": %u, \"lines_per_page\": %u, \"pages\": %u, "
               "\"ram_base\": \"0x%08x\", \"definition\": \"%s\"},\n",
            PC_RAMHASH_LINE_SIZE, PC_RAMHASH_LINES, PC_RAMHASH_PAGES, PS1_KSEG0_BASE, pc_ramhash_lines_definition);
    write_mask_field(r, f);
    fprintf(f, " \"checkpoints\": [\n");
    for (i = 0; i < r->n; i++) {
        const Checkpoint *c = &r->cps[i];

        fprintf(f, "  {\"n\": %d, \"masked\": %u, \"guard_violations\": %u, \"owned_words\": %u, \"pages\": [\n", i,
                (unsigned)c->masked, (unsigned)c->violations, (unsigned)c->owned);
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
#ifdef _WIN32
    unsigned long long volume = 0, index = 0;
#endif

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
#ifdef _WIN32
    if (ok && pc_win_identity(NULL, fd, &volume, &index) != 0) ok = 0;
#endif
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
#ifdef _WIN32
    o->state.dev = volume;
    o->state.ino = index;
#else
    o->state.dev = (unsigned long long)st.st_dev;
    o->state.ino = (unsigned long long)st.st_ino;
#endif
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
    c->masked = c->violations = c->owned = 0;
    if (r->runs != NULL) {
        if (r->has_guard && r->own_runs == NULL) {
            set_err(err, err_size, "the mask has guarded (loader-leftover) runs: the ownership record (--ramowned) is required");
            return -1;
        }
        if (r->own_runs != NULL && (u32)r->n >= r->own_ncp) {
            set_err(err, err_size, "checkpoint %d: the ownership record has only %u checkpoints (Redux's run stopped earlier than this one)", r->n,
                    (unsigned)r->own_ncp);
            return -1;
        }
        mask_apply(r, r->n, window, &c->masked, &c->violations, &c->owned);
    }
    pages_of(r->runs != NULL ? r->scratch : ps1ram, c->pages);
    c->lines = NULL;
    if (r->lines_on) {
        c->lines = malloc((size_t)PC_RAMHASH_PAGES * PC_RAMHASH_LINES * sizeof(u32));
        if (c->lines == NULL) {
            set_err(err, err_size, "out of memory");
            return -1;
        }
        lines_of(r->runs != NULL ? r->scratch : ps1ram, c->lines);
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
        u32 k;

        for (i = 0; i < r->n; i++) {
            free(r->cps[i].lines);
        }
        free(r->cps);
        free(r->runs);
        free(r->scratch);
        for (k = 0; k < r->own_ncp; k++) {
            free(r->own_runs[k]);
        }
        free(r->own_runs);
        free(r->own_nruns);
        free(r->own_bits);
        free(r);
    }
}
