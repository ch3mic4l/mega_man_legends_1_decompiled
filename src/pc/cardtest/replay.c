/* pc_cardtest --libcard-replay IN OUT [--mutant NAME]: the C side of `make pc-libcard` (M7 task 19, T5; docs/pc-card.md, "Memory card", "T5:
 * replay check"). It plays the card calls of one retained Redux capture through the HLE (src/pc/psyq/libcard.c over the operation model), in the
 * capture's order, on one model, and writes per step what the HLE did: the return, the 8 events' ready/busy vector before and after, the
 * software-class `UnDeliverEvent` calls the call made through the B vector and the hardware-class resets it made internally (recorded by a
 * CardSink, the two lists apart: card_model.h), and the counterpart of the probe's `r_wait_all`. No game data, no timing: the clock is not touched.
 * tools/pc/libcard_check.py writes IN from the plan and the log and judges OUT against the log (the judge is there: this program holds no
 * expectation). OUT is confined to the repository's build/ (outpath.c: no link, one hard link, else exit 2).
 *
 * IN, one record per line (fields separated by one space; numbers decimal, masks `0x` hex):
 *     libcard-replay 1
 *     slot 1 fresh|none|file PATH          (slot 2 the same: what the slot holds before the first call; `fresh` = mcd_make_fresh)
 *     op K s=<mask|-> e=<mask|-> KIND ARGS... [fill=N] [hash=N] [look]
 * `s=`: when the model's 8 events at the step's start differ from this mask, they are set to it (the replay carries its own state from step to
 * step; the logged vector is only an input where the judge says a start check is exact: an earlier error is reported by its own step and the
 * replay goes on from the logged vector). `e=` the same at the end. Both are applied after the output of the vector the model had.
 * KIND: setup (the 8 events are opened and enabled, in the probe's order) | pass (no card call) | init_card PAD | start_card | bu_init |
 * info CHAN | load CHAN | clear CHAN | cwrite CHAN SECTOR | new_card | open NAME FLAGS | close FD | read FD N | fwrite FD N | format DEV |
 * first PATTERN | next | wait MASK | peek MASK. `fill=N` writes 0xA5 over the first N bytes of the read buffer (the probe's fill) and `fill=D` over the
 * DIRENTRY buffer, `hash=N` and `look` add the FNV-1a of the first N bytes of the read buffer and of the DIRENTRY to the output.
 *
 * OUT, one line per op: `K ret=H start=H end=H sync=N v=C:S,.. i=C:S,.. mask=H hits=N seen=I,.. dst=H dent=H` (`-` for an empty list; sync bit 0 the
 * start was set, bit 1 the end). `--mutant NAME` plays a changed HLE (the seven of the doc's list), by changing what reaches the kernel through
 * the sink or what the call leaves behind; the model and the HLE sources carry no test switch. */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psyq/libapi.h"
#include "psyq/libcard.h"

#include "clock.h"
#include "kernel.h"
#include "outpath.h"
#include "pc_card.h"
#include "runtime.h"

/* The output is derived from the user's capture and the disc-independent model, but the same rule as every PC output holds (src/pc/runtime/outpath.c,
 * docs/pc-port.md "Output confinement"): under <repository root>/build, no symbolic link on the way, a plain file with one hard link. The root is
 * baked in by tools/pc/configure_pc.py; a relative path is relative to it. */
#ifndef PC_REPO_ROOT
#error "PC_REPO_ROOT must be defined (tools/pc/configure_pc.py passes it)"
#endif

#define NEV 8
#define BLOCK 0x2000
#define MAXREC 4096
#define LINE_MAX_LEN 1024

typedef struct {
    uint32_t cls, spec;
} Pair;

static const Pair ev_pair[NEV] = {{0xF4000001u, 0x0004}, {0xF4000001u, 0x8000}, {0xF4000001u, 0x0100}, {0xF4000001u, 0x2000},
                                  {0xF0000011u, 0x0004}, {0xF0000011u, 0x8000}, {0xF0000011u, 0x0100}, {0xF0000011u, 0x2000}};
static s32 ev[NEV];
static int events_open;

static uint8_t slot_img[2][MCD_SIZE];
static uint8_t src_buf[2 * BLOCK];
static uint8_t dst_buf[2 * BLOCK + 0x100];
static uint8_t card_buf[128];
static DIRENTRY dent;

static Pair vec[MAXREC], intl[MAXREC];
static int nvec, nintl;

typedef enum { M_NONE, M_INFO_SW_ONLY, M_CLEAR_SW, M_WRITE_SW_LEFT, M_CLOSENEXT_HW, M_CLOSENEXT_NOVEC, M_FIRST_NOVEC, M_INTERNAL_VIA_VECTOR } Mutant;
static Mutant mutant;
static const char *op_kind;          /* the current op's KIND, for the mutants */

static int fail(const char *what) {
    fprintf(stderr, "pc-cardtest: libcard-replay: setup error: %s\n", what);
    return 2;
}

/* The output file's place, confined, nothing created or truncated: the directory part through pc_out_confine_dir, joined to the file name into
 * `full`, with both spellings of it in `name` (the lexical one and the one behind realpath() of the directory). An existing file must be a
 * plain file with a single hard link (pc_out_final_state) and the name must not be one of the reserved temporary names. 0, or -1 with a
 * message on stderr. */
int card_confine_out(const char *path, char *full, size_t size, PcOutName *name, PcOutState *state) {
    char dir[PATH_MAX], normal[PATH_MAX], real[PATH_MAX], why[512];
    const char *slash = strrchr(path, '/');

    if (slash == NULL || slash[1] == '\0' || (size_t)(slash - path) >= sizeof dir) {
        fprintf(stderr, "pc-cardtest: libcard-replay: setup error: the output %s is not a file in a directory\n", path);
        return -1;
    }
    memcpy(dir, path, (size_t)(slash - path));
    dir[slash - path] = '\0';
    if (dir[0] == '\0') {
        strcpy(dir, "/");
    }
    if (pc_out_confine_dir(PC_REPO_ROOT, dir, normal, sizeof normal, why, sizeof why) != 0 ||
        pc_out_join(full, size, normal, slash + 1) != 0) {
        fprintf(stderr, "pc-cardtest: libcard-replay: setup error: the output: %s\n", why[0] != '\0' ? why : "path too long");
        return -1;
    }
    if (pc_out_name_reserved(slash + 1)) {
        fprintf(stderr, "pc-cardtest: libcard-replay: setup error: the output name %s is reserved for temporary files\n", slash + 1);
        return -1;
    }
    if (pc_out_final_state(full, state, why, sizeof why) != 0) {
        fprintf(stderr, "pc-cardtest: libcard-replay: setup error: the output: %s\n", why);
        return -1;
    }
    if (realpath(normal, real) == NULL || pc_out_join(name->real, sizeof name->real, real, slash + 1) != 0 ||
        pc_out_join(name->path, sizeof name->path, normal, slash + 1) != 0) {
        fprintf(stderr, "pc-cardtest: libcard-replay: setup error: the output %s cannot be resolved\n", path);
        return -1;
    }
    return 0;
}

/* The output file, confined and opened after the no-follow, plain-file, single-link checks, truncated only when `truncate` is set (a writer
 * with two destinations opens both with it clear, and truncates once both are open); `state`, when not NULL, is what card_confine_out saw:
 * the file must still be that file. NULL (a message on stderr) on refusal. */
FILE *card_open_confined_out_checked(const char *path, const PcOutState *state, int truncate) {
    char full[PATH_MAX + 8], why[512];
    PcOutName name;
    PcOutState now;
    FILE *f;

    if (card_confine_out(path, full, sizeof full, &name, &now) != 0) {
        return NULL;
    }
    if (state != NULL && pc_out_final_unchanged(full, state, why, sizeof why) != 0) {
        fprintf(stderr, "pc-cardtest: libcard-replay: setup error: the output: %s\n", why);
        return NULL;
    }
    f = truncate ? pc_out_open(full, why, sizeof why) : pc_out_open_keep(full, why, sizeof why);
    if (f == NULL) {
        fprintf(stderr, "pc-cardtest: libcard-replay: setup error: the output: %s\n", why);
    }
    return f;
}

FILE *card_open_confined_out(const char *path) {
    return card_open_confined_out_checked(path, NULL, 1);
}

static uint32_t fnv1a(const uint8_t *p, size_t n) {
    uint32_t h = 0x811C9DC5u;
    size_t i;

    for (i = 0; i < n; i++) {
        h = (h ^ p[i]) * 0x01000193u;
    }
    return h;
}

/* ---- the kernel's events, read without taking them ---------------------------------------------------------------------------------- */

static unsigned read_mask(void) {
    unsigned i, m = 0;

    for (i = 0; i < NEV; i++) {
        if (TestEvent(ev[i])) {
            m |= 1u << i;
            DeliverEvent(ev_pair[i].cls, ev_pair[i].spec);
        }
    }
    return m;
}

static void set_mask(unsigned want) {
    unsigned i;

    for (i = 0; i < NEV; i++) {
        TestEvent(ev[i]);
        if (want & (1u << i)) {
            DeliverEvent(ev_pair[i].cls, ev_pair[i].spec);
        }
    }
}

/* ---- the sink: the model's events go to the kernel, and are recorded in two lists -------------------------------------------------- */

static int is_closenext(void) {
    return strcmp(op_kind, "close") == 0 || strcmp(op_kind, "next") == 0;
}

static void s_deliver(uint32_t cls, uint32_t spec) {
    if (mutant == M_INFO_SW_ONLY && strcmp(op_kind, "info") == 0 && cls == CM_CLASS_HW && spec == CM_SPEC_IOE) {
        return;
    }
    /* `_card_clear` is `_new_card` + `_card_write(chan, 63, 0)` in the model, so the changed delivery of the shared write path hits both (design 2.4: 10) */
    if (mutant == M_CLEAR_SW && (strcmp(op_kind, "clear") == 0 || strcmp(op_kind, "cwrite") == 0) && cls == CM_CLASS_HW && spec == CM_SPEC_IOE) {
        cls = CM_CLASS_SW;
    }
    DeliverEvent(cls, spec);
}

static void s_vector(uint32_t cls, uint32_t spec) {
    if ((mutant == M_CLOSENEXT_NOVEC && is_closenext()) || (mutant == M_FIRST_NOVEC && strcmp(op_kind, "first") == 0)) {
        return;
    }
    if (nvec < MAXREC) {
        vec[nvec].cls = cls;
        vec[nvec].spec = spec;
        nvec++;
    }
    UnDeliverEvent(cls, spec);
}

static void s_internal(uint32_t cls, uint32_t spec) {
    if (mutant == M_INTERNAL_VIA_VECTOR) {
        s_vector(cls, spec);
        return;
    }
    if (nintl < MAXREC) {
        intl[nintl].cls = cls;
        intl[nintl].spec = spec;
        nintl++;
    }
    pc_kernel_undeliver_internal(cls, spec);
}

static const CardSink rec_sink = {s_deliver, s_vector, s_internal};

/* ---- IN ----------------------------------------------------------------------------------------------------------------------------- */

#define MAXTOK 16

static int split(char *line, char **tok) {
    int n = 0;
    char *p = line;

    while (*p != '\0') {
        while (*p == ' ') {
            *p++ = '\0';
        }
        if (*p == '\0') {
            break;
        }
        if (n == MAXTOK) {
            return -1;
        }
        tok[n++] = p;
        while (*p != '\0' && *p != ' ') {
            p++;
        }
    }
    return n;
}

static int num(const char *s, long long *out) {
    char *end;
    long long v;

    if (*s == '\0') {
        return 0;
    }
    v = strtoll(s, &end, 0);
    if (*end != '\0') {
        return 0;
    }
    *out = v;
    return 1;
}

static int load_slot(unsigned slot, const char *mode, const char *path) {
    FILE *f;

    if (strcmp(mode, "none") == 0) {
        pc_card_attach(slot, NULL);
        return 0;
    }
    if (strcmp(mode, "fresh") == 0) {
        mcd_make_fresh(slot_img[slot]);
        pc_card_attach(slot, slot_img[slot]);
        return 0;
    }
    if (strcmp(mode, "file") == 0 && path != NULL) {
        f = fopen(path, "rb");
        if (f == NULL) {
            return fail("a slot image cannot be opened");
        }
        if (fread(slot_img[slot], 1, MCD_SIZE, f) != MCD_SIZE || fgetc(f) != EOF) {
            fclose(f);
            return fail("a slot image is not 131072 bytes");
        }
        fclose(f);
        pc_card_attach(slot, slot_img[slot]);
        return 0;
    }
    return fail("slot: expected none, fresh or file PATH");
}

static void list_out(FILE *out, const char *key, const Pair *l, int n) {
    int i;

    fprintf(out, " %s=", key);
    if (n == 0) {
        fputc('-', out);
    }
    for (i = 0; i < n; i++) {
        fprintf(out, "%s%08X:%04X", i ? "," : "", (unsigned)l[i].cls, (unsigned)l[i].spec);
    }
}

typedef struct {
    int has_s, has_e;
    unsigned s, e;
    int fill_dst, fill_dent, hash_n, look;
} Opts;

static int parse_opts(char **tok, int n, int first, Opts *o) {
    int i;
    long long v;

    memset(o, 0, sizeof *o);
    for (i = first; i < n; i++) {
        if (strncmp(tok[i], "fill=", 5) == 0) {
            if (strcmp(tok[i] + 5, "D") == 0) {
                o->fill_dent = 1;
            } else if (num(tok[i] + 5, &v) && v >= 0 && v <= (long long)sizeof dst_buf) {
                o->fill_dst = (int)v;
            } else {
                return 0;
            }
        } else if (strncmp(tok[i], "hash=", 5) == 0) {
            if (!num(tok[i] + 5, &v) || v < 0 || v > (long long)sizeof dst_buf) {
                return 0;
            }
            o->hash_n = (int)v;
        } else if (strcmp(tok[i], "look") == 0) {
            o->look = 1;
        } else {
            return 0;
        }
    }
    return 1;
}

static int mask_field(const char *tok, const char *key, int *has, unsigned *val) {
    long long v;
    size_t k = strlen(key);

    if (strncmp(tok, key, k) != 0) {
        return 0;
    }
    if (strcmp(tok + k, "-") == 0) {
        *has = 0;
        return 1;
    }
    if (!num(tok + k, &v) || v < 0 || v > 0xFF) {
        return 0;
    }
    *has = 1;
    *val = (unsigned)v;
    return 1;
}

static int run_op(char *line, FILE *out) {
    char *tok[MAXTOK];
    int n = split(line, tok);
    long long a, b, k;
    Opts o;
    int has_s, has_e, argc_kind;
    unsigned s_mask = 0, e_mask = 0, m_start, m_end, sync = 0, wmask = 0, hits = 0;
    int ret = 0, seen[NEV], nseen = 0, i;
    int has_ret = 1;
    const char *kind;

    if (n < 5 || strcmp(tok[0], "op") != 0 || !num(tok[1], &k) || !mask_field(tok[2], "s=", &has_s, &s_mask) ||
        !mask_field(tok[3], "e=", &has_e, &e_mask)) {
        return fail("an op line is `op K s=M e=M KIND ...`");
    }
    kind = tok[4];
    op_kind = kind;
    argc_kind = n - 5;
    nvec = nintl = 0;
    if (strcmp(kind, "setup") == 0) {
        if (events_open) {
            return fail("a second setup step");
        }
        for (i = 0; i < NEV; i++) {
            ev[i] = OpenEvent(ev_pair[i].cls, ev_pair[i].spec, 0x2000, NULL);
            EnableEvent(ev[i]);
        }
        events_open = 1;
        fprintf(out, "%lld ret=0 start=00 end=00 sync=0 v=- i=- mask=00 hits=0 seen=- dst=00000000 dent=00000000\n", k);
        return 0;
    }
    if (!events_open) {
        return fail("a step before the setup step");
    }
    m_start = read_mask();
    if (has_s && m_start != s_mask) {
        set_mask(s_mask);
        sync |= 1;
    }

#define NEED(count)                                                               \
    do {                                                                          \
        if (argc_kind < (count) || !parse_opts(tok, n, 5 + (count), &o)) {        \
            return fail("a bad argument list");                                   \
        }                                                                         \
    } while (0)

    if (strcmp(kind, "pass") == 0) {
        NEED(0);
        has_ret = 0;
    } else if (strcmp(kind, "init_card") == 0) {
        NEED(1);
        if (!num(tok[5], &a)) {
            return fail("init_card PAD");
        }
        ret = InitCARD((s32)a);
    } else if (strcmp(kind, "start_card") == 0) {
        NEED(0);
        ret = StartCARD();
    } else if (strcmp(kind, "bu_init") == 0) {
        NEED(0);
        ret = _bu_init();
    } else if (strcmp(kind, "info") == 0 || strcmp(kind, "load") == 0 || strcmp(kind, "clear") == 0) {
        NEED(1);
        if (!num(tok[5], &a)) {
            return fail("a channel");
        }
        ret = kind[0] == 'i' ? _card_info((s32)a) : kind[0] == 'l' ? _card_load((s32)a) : _card_clear((s32)a);
    } else if (strcmp(kind, "cwrite") == 0) {
        NEED(2);
        if (!num(tok[5], &a) || !num(tok[6], &b)) {
            return fail("cwrite CHAN SECTOR");
        }
        ret = _card_write((s32)a, (s32)b, card_buf);
    } else if (strcmp(kind, "new_card") == 0) {
        NEED(0);
        _new_card();
        has_ret = 0;
    } else if (strcmp(kind, "open") == 0) {
        NEED(2);
        if (!num(tok[6], &a)) {
            return fail("open NAME FLAGS");
        }
        ret = open(tok[5], (u32)a);
    } else if (strcmp(kind, "close") == 0) {
        NEED(1);
        if (!num(tok[5], &a)) {
            return fail("close FD");
        }
        ret = close((s32)a);
    } else if (strcmp(kind, "read") == 0 || strcmp(kind, "fwrite") == 0) {
        NEED(2);
        if (!num(tok[5], &a) || !num(tok[6], &b) || b < 0 || b > (long long)sizeof src_buf) {
            return fail("read/fwrite FD N");
        }
        if (kind[0] == 'r') {
            if (o.fill_dst > 0) {
                memset(dst_buf, 0xA5, (size_t)o.fill_dst);
            }
            ret = read((s32)a, dst_buf, (s32)b);
        } else {
            ret = write((s32)a, src_buf, (s32)b);
        }
    } else if (strcmp(kind, "format") == 0) {
        NEED(1);
        ret = format(tok[5]);
    } else if (strcmp(kind, "first") == 0) {
        NEED(1);
        if (o.fill_dent) {
            memset(&dent, 0xA5, sizeof dent);
        }
        ret = firstfile(tok[5], &dent) != NULL;
    } else if (strcmp(kind, "next") == 0) {
        NEED(0);
        if (o.fill_dent) {
            memset(&dent, 0xA5, sizeof dent);
        }
        ret = nextfile(&dent) != NULL;
    } else if (strcmp(kind, "wait") == 0 || strcmp(kind, "peek") == 0) {
        NEED(1);
        if (!num(tok[5], &a) || a < 0 || a > 0xFF) {
            return fail("wait/peek MASK");
        }
        if (kind[1] == 'a') {          /* wait: the probe's r_wait_all: every event of the mask that is ready is taken, in index order */
            for (i = 0; i < NEV; i++) {
                if ((a & (1 << i)) && TestEvent(ev[i])) {
                    wmask |= 1u << i;
                    seen[nseen++] = i;
                }
            }
            hits = (unsigned)nseen;
            ret = (int)wmask;
        } else {                       /* peek: the first ready event of the mask plus one, nothing taken */
            unsigned m = read_mask() & (unsigned)a;

            ret = 0;
            for (i = 0; i < NEV; i++) {
                if (m & (1u << i)) {
                    ret = i + 1;
                    break;
                }
            }
        }
    } else {
        return fail("unknown KIND");
    }
#undef NEED

    if (mutant == M_WRITE_SW_LEFT && strcmp(kind, "fwrite") == 0 && ret >= 0) {
        DeliverEvent(CM_CLASS_SW, CM_SPEC_IOE);
    }
    if (mutant == M_CLOSENEXT_HW && is_closenext()) {
        pc_kernel_undeliver_internal(CM_CLASS_HW, CM_SPEC_IOE);
    }
    m_end = read_mask();
    if (has_e && m_end != e_mask) {
        set_mask(e_mask);
        sync |= 2;
    }
    fprintf(out, "%lld", k);
    if (has_ret) {
        fprintf(out, " ret=%X", (unsigned)ret);
    } else {
        fprintf(out, " ret=-");
    }
    fprintf(out, " start=%X end=%X sync=%u", m_start, m_end, sync);
    list_out(out, "v", vec, nvec);
    list_out(out, "i", intl, nintl);
    if (nseen > 0) {
        fprintf(out, " mask=%X hits=%u seen=", wmask, hits);
        for (i = 0; i < nseen; i++) {
            fprintf(out, "%s%d", i ? "," : "", seen[i]);
        }
    } else {
        fprintf(out, " mask=%X hits=%u seen=-", wmask, hits);
    }
    fprintf(out, " dst=%08X dent=%08X\n", o.hash_n ? fnv1a(dst_buf, (size_t)o.hash_n) : 0u, o.look ? fnv1a((const uint8_t *)&dent, sizeof dent) : 0u);
    return 0;
}

int card_replay(const char *in_path, const char *out_path, const char *mutant_name) {
    FILE *in, *out;
    char line[LINE_MAX_LEN];
    int rc = 0, first = 1, i;
    unsigned slots_seen = 0;

    static const struct {
        const char *name;
        Mutant m;
    } mutants[] = {{"info-sw-only", M_INFO_SW_ONLY}, {"clear-sw", M_CLEAR_SW}, {"write-sw-left", M_WRITE_SW_LEFT},
                   {"closenext-hw-clear", M_CLOSENEXT_HW}, {"closenext-no-vector", M_CLOSENEXT_NOVEC}, {"first-no-vector", M_FIRST_NOVEC},
                   {"internal-via-vector", M_INTERNAL_VIA_VECTOR}};

    mutant = M_NONE;
    if (mutant_name != NULL) {
        for (i = 0; i < (int)(sizeof mutants / sizeof mutants[0]) && mutant == M_NONE; i++) {
            if (strcmp(mutants[i].name, mutant_name) == 0) {
                mutant = mutants[i].m;
            }
        }
        if (mutant == M_NONE) {
            return fail("unknown mutant");
        }
    }
    in = fopen(in_path, "r");
    if (in == NULL) {
        return fail("the input cannot be opened");
    }
    out = card_open_confined_out(out_path);
    if (out == NULL) {
        fclose(in);
        return 2;
    }
    for (i = 0; i < (int)sizeof src_buf; i++) {
        src_buf[i] = (uint8_t)((7 * i + 13 * (i >> 8) + 0x5A) & 0xFF);
    }
    memset(card_buf, 0, sizeof card_buf);
    card_buf[0] = card_buf[1] = 0xFF;
    memset(dst_buf, 0, sizeof dst_buf);
    memset(&dent, 0, sizeof dent);
    pc_kernel_init();
    pc_clock_reset();
    pc_card_reset();
    pc_card_set_sink(&rec_sink);
    while (rc == 0 && fgets(line, sizeof line, in) != NULL) {
        size_t len = strlen(line);

        if (len == 0 || line[len - 1] != '\n') {
            rc = fail("a line is too long or lacks its newline");
            break;
        }
        line[len - 1] = '\0';
        if (first) {
            first = 0;
            if (strcmp(line, "libcard-replay 1") != 0) {
                rc = fail("the first line is not `libcard-replay 1`");
            }
            continue;
        }
        if (strncmp(line, "slot ", 5) == 0) {
            char *tok[MAXTOK];
            int n = split(line, tok);
            long long s;

            if (n < 3 || !num(tok[1], &s) || (s != 1 && s != 2) || (slots_seen & (1u << s)) || events_open) {
                rc = fail("a slot line is `slot 1|2 none|fresh|file PATH`, once each, before the first op");
            } else {
                slots_seen |= 1u << s;
                rc = load_slot((unsigned)s - 1, tok[2], n > 3 ? tok[3] : NULL);
            }
            continue;
        }
        rc = run_op(line, out);
    }
    if (rc == 0 && slots_seen != 6u) {
        rc = fail("both slot lines are required");
    }
    if (rc == 0 && fclose(out) != 0) {
        rc = fail("the output cannot be written");
    } else if (rc != 0) {
        fclose(out);
    }
    fclose(in);
    pc_card_set_sink(NULL);
    return rc;
}
