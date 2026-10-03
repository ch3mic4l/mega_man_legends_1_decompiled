/* M6 exit test 6 (`make pc-data`, tools/pc/data_check.py): archives of CDDATA/DAT read from the disc image through the
 * libcd HLE, their type-0 chunks loaded verbatim into ps1ram, and the C walks of src/pc/data/datawalk.c run over them. The
 * output is tools/pc/datawalk.py's: the same walk line per chunk, the same `finding:` lines and the same last line
 * (`datawalk: ...`), so the wrapper compares the two line for line; before them one `chunk` line per loaded chunk.
 *
 *     pc_datacheck --cue FILE --archive NAME=LBA,SIZE ... [--walks idx,ebd,...] [--all] [--poke NAME:ADDR:VALUE ...]
 *     pc_datacheck --file NAME=PATH ...  [same options]             (an archive file instead of the disc image)
 *
 * `--all` is datawalk.py's: the default walks are idx,ebd and an archive without a chunk of a walked kind is skipped (it
 * is still loaded: the loader reads every archive it is given). Without it every archive is walked with all seven walks.
 * `--poke` overwrites one word of ps1ram after the archive NAME is loaded (a test hook: the wrapper plants a bad pointer).
 *
 *   chunk <archive> <index> <KIND>@<load address> size=<n> sha1=<hex>     the bytes loaded, as read from the archive
 *   <walk line>                                                           per walked chunk, datawalk.py's format
 *   finding: <text>                                                       overlaps first, then the walks'
 *   datawalk: A archives, W walks, N nodes, K findings, all-fnv1a32=0x...
 *   pc-datacheck: PASS (...) / FAIL (...)
 *
 * Nothing of the game is stored and no byte is printed: addresses, counts and hashes. Exit 0, 1 (a finding, or a chunk in
 * ps1ram that is not the bytes read), 2 (usage, an unreadable image, an archive the loader refuses). */
#include "chunk.h"
#include "datawalk.h"

#include "cd_drive.h"
#include "cd_image.h"
#include "ps1ptr.h"
#include "psyq/libcd.h"
#include "runtime.h"
#include "sha1.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ARCHIVES 512
#define MAX_POKES 16

typedef struct {
    char name[PC_DATA_NAME_SIZE];
    s32 lba;
    u32 size;
    const char *path;       /* --file: the archive file, else NULL (read from the image) */
} ArchiveArg;

typedef struct {
    char name[PC_DATA_NAME_SIZE];
    u32 addr;
    u32 value;
} Poke;

static void on_fatal(const char *message) {
    fprintf(stderr, "ps1: %s\n", message);
    printf("pc-datacheck: FAIL (fatal: %s)\n", message);
    exit(1);
}

static int usage(const char *why) {
    fprintf(stderr, "pc-datacheck: %s\n", why);
    fprintf(stderr, "usage: pc_datacheck (--cue FILE --archive NAME=LBA,SIZE ... | --file NAME=PATH ...) [--walks LIST] [--all] "
                    "[--poke NAME:ADDR:VALUE ...]\n");
    printf("pc-datacheck: FAIL (usage: %s)\n", why);
    return 2;
}

static int parse_name(const char *s, size_t n, char *out) {
    if (n == 0 || n >= PC_DATA_NAME_SIZE) {
        return -1;
    }
    memcpy(out, s, n);
    out[n] = 0;
    return 0;
}

/* NAME=LBA,SIZE */
/* a whole, non-negative number that fits `max` (no sign, no overflow, no trailing text); 0 or -1 */
static int parse_num(const char *s, char **endp, unsigned long long max, unsigned long long *out) {
    char *end;

    if (*s < '0' || *s > '9') {
        return -1;
    }
    errno = 0;
    *out = strtoull(s, &end, 0);
    if (errno != 0 || end == s || *out > max) {
        return -1;
    }
    *endp = end;
    return 0;
}

static int parse_archive(const char *arg, ArchiveArg *a) {
    const char *eq = strchr(arg, '='), *comma;
    char *end;
    unsigned long long v;

    if (eq == NULL || parse_name(arg, (size_t)(eq - arg), a->name) != 0) {
        return -1;
    }

    if (parse_num(eq + 1, &end, INT32_MAX, &v) != 0 || *end != ',') {
        return -1;
    }
    a->lba = (s32)v;
    comma = end;
    if (parse_num(comma + 1, &end, UINT32_MAX, &v) != 0 || *end != 0) {
        return -1;
    }
    a->size = (u32)v;
    a->path = NULL;
    return 0;
}

/* NAME=PATH */
static int parse_file(const char *arg, ArchiveArg *a) {
    const char *eq = strchr(arg, '=');

    if (eq == NULL || eq[1] == 0 || parse_name(arg, (size_t)(eq - arg), a->name) != 0) {
        return -1;
    }
    a->lba = 0;
    a->size = 0;
    a->path = eq + 1;
    return 0;
}

/* NAME:ADDR:VALUE */
static int parse_poke(const char *arg, Poke *p) {
    const char *c1 = strchr(arg, ':'), *c2 = c1 ? strchr(c1 + 1, ':') : NULL;
    char *end;
    unsigned long long v;

    if (c1 == NULL || c2 == NULL || parse_name(arg, (size_t)(c1 - arg), p->name) != 0) {
        return -1;
    }
    if (parse_num(c1 + 1, &end, UINT32_MAX, &v) != 0 || end != c2) {
        return -1;
    }
    p->addr = (u32)v;
    if (parse_num(c2 + 1, &end, UINT32_MAX, &v) != 0 || *end != 0) {
        return -1;
    }
    p->value = (u32)v;
    return 0;
}

static int load_file(const ArchiveArg *a, PcDataArchive *out, char *err, size_t err_size) {
    FILE *f = fopen(a->path, "rb");
    u8 *buf;
    long n;
    int rc;

    memset(out, 0, sizeof(*out));
    if (f == NULL) {
        snprintf(err, err_size, "%.31s: cannot open %.200s", a->name, a->path);
        return -1;
    }
    if (fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        snprintf(err, err_size, "%.31s: cannot size %.200s", a->name, a->path);
        return -1;
    }
    if ((unsigned long)n > UINT32_MAX) {
        fclose(f);
        snprintf(err, err_size, "%.31s: %.200s is larger than 4 GiB", a->name, a->path);
        return -1;
    }
    buf = malloc((size_t)n + 1);
    if (buf == NULL || fread(buf, 1, (size_t)n, f) != (size_t)n) {
        free(buf);
        fclose(f);
        snprintf(err, err_size, "%.31s: cannot read %.200s", a->name, a->path);
        return -1;
    }
    fclose(f);
    rc = pc_data_load_bytes(a->name, buf, (u32)n, out, err, err_size);
    free(buf);
    return rc;
}

static void sha1_of_ram(u32 addr, u32 size, char hex[41]) {
    PcSha1 s;
    uint8_t d[20];

    pc_sha1_init(&s);
    if (size != 0) {
        pc_sha1_update(&s, ps1_to_host(addr), size);
    }
    pc_sha1_final(&s, d);
    pc_sha1_hex(d, hex);
}

int main(int argc, char **argv) {
    static ArchiveArg archives[MAX_ARCHIVES];
    static Poke pokes[MAX_POKES];
    const char *cue = NULL, *walks_arg = NULL;
    PcWalkKind walks[PC_WALKS];
    int n_archives = 0, n_pokes = 0, n_walks_sel = 0, all_mode = 0, i, from_disc = 0, from_file = 0;
    char err[PC_DATA_ERR_SIZE + 160];
    PcFindings overlap_findings = {0}, walk_findings = {0};
    unsigned long n_arch = 0, n_loaded_chunks = 0;
    PcWalkTotals totals;
    int verbatim_bad = 0;
    size_t k;

    pc_walk_totals_init(&totals);
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--cue") == 0 && i + 1 < argc) {
            cue = argv[++i];
        } else if (strcmp(argv[i], "--archive") == 0 && i + 1 < argc) {
            if (n_archives >= MAX_ARCHIVES) {
                return usage("too many archives");
            }
            if (parse_archive(argv[++i], &archives[n_archives]) != 0) {
                return usage("--archive is not NAME=LBA,SIZE");
            }
            n_archives++;
            from_disc = 1;
        } else if (strcmp(argv[i], "--file") == 0 && i + 1 < argc) {
            if (n_archives >= MAX_ARCHIVES) {
                return usage("too many archives");
            }
            if (parse_file(argv[++i], &archives[n_archives]) != 0) {
                return usage("--file is not NAME=PATH");
            }
            n_archives++;
            from_file = 1;
        } else if (strcmp(argv[i], "--walks") == 0 && i + 1 < argc) {
            walks_arg = argv[++i];
        } else if (strcmp(argv[i], "--skew-reached") == 0 && i + 1 < argc) {
            /* test hook for make pc-data's negative run: read the Nth reached EBD/PBD node through a wrong translation */
            char *end;
            unsigned long long v;

            if (parse_num(argv[++i], &end, INT32_MAX, &v) != 0 || *end != 0) {
                return usage("--skew-reached is not a node number");
            }
            pc_walk_test_skew_reached((s32)v);
        } else if (strcmp(argv[i], "--all") == 0) {
            all_mode = 1;
        } else if (strcmp(argv[i], "--poke") == 0 && i + 1 < argc) {
            if (n_pokes >= MAX_POKES || parse_poke(argv[++i], &pokes[n_pokes]) != 0) {
                return usage("--poke is not NAME:ADDR:VALUE (or too many)");
            }
            n_pokes++;
        } else {
            return usage("unknown or incomplete argument");
        }
    }
    if (n_archives == 0) {
        return usage("name at least one archive");
    }
    if (from_disc && (from_file || cue == NULL)) {
        return usage("--archive needs --cue and cannot be mixed with --file");
    }
    if (walks_arg != NULL) {
        char list[128], *tok, *save = NULL;

        if (strlen(walks_arg) >= sizeof(list)) {
            return usage("--walks is too long");
        }
        strcpy(list, walks_arg);
        for (tok = strtok_r(list, ",", &save); tok != NULL; tok = strtok_r(NULL, ",", &save)) {
            if (n_walks_sel >= PC_WALKS || pc_walk_parse(tok, &walks[n_walks_sel]) != 0) {
                return usage("--walks names an unknown walk (known: idx,ebd,hed,hd2,stg,mdt,pbd)");
            }
            n_walks_sel++;
        }
    } else if (all_mode) {
        walks[n_walks_sel++] = PC_WALK_IDX;
        walks[n_walks_sel++] = PC_WALK_EBD;
    } else {
        for (i = 0; i < PC_WALKS; i++) {
            walks[n_walks_sel++] = (PcWalkKind)i;
        }
    }
    ps1_set_fatal_hook(on_fatal);
    if (from_disc) {
        if (pc_cd_open_image(cue, err, sizeof(err)) != 0) {
            printf("pc-datacheck: FAIL (cannot open the image: %s)\n", err);
            fprintf(stderr, "pc-datacheck: %s\n", err);
            return 2;
        }
        if (CdInit() != 1) {
            printf("pc-datacheck: FAIL (CdInit failed)\n");
            return 1;
        }
    }

    for (i = 0; i < n_archives; i++) {
        const ArchiveArg *aa = &archives[i];
        PcDataArchive arch;
        PcWalker *walker;
        u32 c, o;
        int p, w, has_kind = 0;

        memset(ps1ram, 0, PS1_RAM_SIZE);    /* each archive starts from an empty image, as datawalk.py's Image */
        if ((aa->path != NULL ? load_file(aa, &arch, err, sizeof(err))
                              : pc_data_load_disc(aa->name, aa->lba, aa->size, &arch, err, sizeof(err))) != 0) {
            fprintf(stderr, "pc-datacheck: %s\n", err);
            printf("pc-datacheck: FAIL (%s)\n", err);
            return 2;
        }
        n_loaded_chunks += arch.n_chunks;
        for (c = 0; c < arch.n_chunks; c++) {
            const PcDataChunk *ch = &arch.chunks[c];

            printf("chunk %s %u %s@%08X size=%u sha1=%s\n", arch.name, (unsigned)ch->index, ch->kind_name, (unsigned)ch->base,
                   (unsigned)ch->size, ch->sha1);
        }
        for (o = 0; o < arch.n_overlaps; o++) {
            char text[160];

            snprintf(text, sizeof(text), "%s: type-0 chunks %u and %u overlap in RAM", arch.name, (unsigned)arch.overlaps[o].first,
                     (unsigned)arch.overlaps[o].second);
            pc_findings_add(&overlap_findings, text);
        }
        /* "loaded verbatim": what ps1ram holds is the `size` bytes read (not checkable where chunks overlap: a later one
         * overwrote an earlier one, and that is a finding already) */
        if (arch.n_overlaps == 0) {
            for (c = 0; c < arch.n_chunks; c++) {
                const PcDataChunk *ch = &arch.chunks[c];
                char hex[41];

                sha1_of_ram(ch->base, ch->size, hex);
                if (strcmp(hex, ch->sha1) != 0) {
                    verbatim_bad++;
                    fprintf(stderr, "pc-datacheck: %s chunk %u: ps1ram does not hold the bytes read\n", arch.name,
                            (unsigned)ch->index);
                }
            }
        }
        for (p = 0; p < n_pokes; p++) {
            if (strcmp(pokes[p].name, arch.name) == 0) {
                u32 v = pokes[p].value, at = pokes[p].addr;
                const PcDataChunk *in = at % 4 == 0 ? pc_data_chunk_at(&arch, at) : NULL;

                /* the whole aligned word must lie inside a loaded chunk: not null, not past the image */
                if (in == NULL || at + 4 < at || at + 4 > in->base + in->size) {
                    snprintf(err, sizeof(err), "--poke %s:0x%08X is not a complete aligned word of a loaded chunk", arch.name,
                             (unsigned)at);
                    fprintf(stderr, "pc-datacheck: %s\n", err);
                    printf("pc-datacheck: FAIL (%s)\n", err);
                    pc_data_free(&arch);
                    return 2;
                }
                memcpy(ps1_to_host(at), &v, sizeof(v));
            }
        }
        for (w = 0; w < n_walks_sel; w++) {
            for (c = 0; c < arch.n_chunks; c++) {
                has_kind |= arch.chunks[c].kind == pc_walk_data_kind(walks[w]);
            }
        }
        if (all_mode && !has_kind) {
            pc_data_free(&arch);
            continue;
        }
        n_arch++;
        walker = pc_walker_new(&arch);
        for (w = 0; w < n_walks_sel; w++) {
            for (c = 0; c < arch.n_chunks; c++) {
                const PcDataChunk *ch = &arch.chunks[c];
                PcWalkResult r;
                char line[600];

                if (ch->kind != pc_walk_data_kind(walks[w])) {
                    continue;
                }
                pc_walk_chunk(walker, ch, &walk_findings, &r);
                pc_walk_format(&arch, ch, &r, line, sizeof(line));
                printf("%s\n", line);
                pc_walk_totals_add(&totals, &r);
            }
        }
        pc_walker_free(walker);
        pc_data_free(&arch);
    }

    /* datawalk.py's order: the overlaps of every archive, then the walks' findings, repeats dropped */
    {
        PcFindings all = {0};

        for (k = 0; k < overlap_findings.n; k++) {
            pc_findings_add(&all, overlap_findings.text[k]);
        }
        for (k = 0; k < walk_findings.n; k++) {
            pc_findings_add(&all, walk_findings.text[k]);
        }
        for (k = 0; k < all.n; k++) {
            printf("finding: %s\n", all.text[k]);
        }
        if (totals.walks != 0) {
            printf("datawalk: %lu archives, %lu walks, %lu nodes, %zu findings, all-fnv1a32=0x%08X\n", n_arch, totals.walks,
                   totals.nodes, all.n, (unsigned)totals.all_fnv1a32);
        } else if (all.n != 0) {
            printf("datawalk: %zu findings\n", all.n);
        }
        if (all.n != 0 || verbatim_bad != 0) {
            printf("pc-datacheck: FAIL (%zu findings, %d chunks not as read; %d archives loaded, %lu chunks)\n", all.n,
                   verbatim_bad, n_archives, n_loaded_chunks);
        } else {
            printf("pc-datacheck: PASS (%d archives loaded, %lu type-0 chunks verbatim in ps1ram, %lu walks, 0 findings)\n",
                   n_archives, n_loaded_chunks, totals.walks);
        }
        k = all.n;
        pc_findings_free(&all);
    }
    pc_findings_free(&overlap_findings);
    pc_findings_free(&walk_findings);
    return k != 0 || verbatim_bad != 0 ? 1 : 0;
}
