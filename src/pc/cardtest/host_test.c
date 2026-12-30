/* pc_cardtest, part 3: the memory cards' host side (M7 task 19, T4; docs/pc-card.md, "Memory card", "T4: host side"; src/pc/card/card_host.c).
 * No game data, no SDL3. Everything happens under <repository root>/build/pc/cardtest-work/host (every path goes through `at()`, which checks the
 * prefix): the files of the cards, their directories, their locks and temporary files. The kill -9 trials fork a child and kill it between the
 * steps of a write-back; the file must then be exactly the old image or exactly the new one. Expected images are made by the image core's own
 * functions (part 1 tests those against hand-derived frames), expected returns by the table of the doc. */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "card_host.h"
#include "card20.h"
#include "card_look.h"
#include "../features/play_timer.h"
#include "runtime.h"
#include <sys/resource.h>
#include "mcd.h"
#include "missing.h"
#include "outpath.h"
#include "pc_card.h"

#ifndef PC_REPO_ROOT
#error "PC_REPO_ROOT must be defined (tools/pc/configure_pc.py passes it)"
#endif

/* the BIOS calls (include/psyq/libcard.h maps open/read/write/close to these names; that header is not included here: this file uses the
 * host's own open/write/close) */
typedef struct {
    char name[20];
    uint32_t attr;
    int32_t size;
    uint32_t next, head, system;
} Dir;
int32_t _card_info(int32_t chan);
int32_t psyq_open(const char *name, uint32_t flags);
int32_t psyq_write(int32_t fd, void *buf, int32_t n);
int32_t psyq_read(int32_t fd, void *buf, int32_t n);
int32_t psyq_close(int32_t fd);
int32_t format(const char *dev);
Dir *firstfile(const char *pattern, Dir *entry);

static int checks, failures;

#define CHECK(cond)                                                                                          \
    do {                                                                                                     \
        checks++;                                                                                            \
        if (!(cond)) {                                                                                       \
            failures++;                                                                                      \
            fprintf(stderr, "pc-cardtest: FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                     \
        }                                                                                                    \
    } while (0)

#define CHECK_EQ(a, b)                                                                                       \
    do {                                                                                                     \
        long long va_ = (long long)(a), vb_ = (long long)(b);                                                \
        checks++;                                                                                            \
        if (va_ != vb_) {                                                                                    \
            failures++;                                                                                      \
            fprintf(stderr, "pc-cardtest: FAIL %s:%d: %s = %lld, expected %s = %lld\n", __FILE__, __LINE__, #a, va_, #b, vb_); \
        }                                                                                                    \
    } while (0)

/* the child must have died of signal `sig`; on a failure the raw wait status, how it ended and the signal are printed (finding 4 of the T8f r1 review) */
#define CHECK_SIGNALED(status, sig)                                                                          \
    do {                                                                                                     \
        int st_ = (status), sg_ = (sig);                                                                     \
        checks++;                                                                                            \
        if (!(WIFSIGNALED(st_) && WTERMSIG(st_) == sg_)) {                                                   \
            failures++;                                                                                      \
            fprintf(stderr, "pc-cardtest: FAIL %s:%d: child status 0x%X (%s %d), expected death by signal %d\n", __FILE__,       \
                    __LINE__, (unsigned)st_, WIFSIGNALED(st_) ? "killed by signal" : WIFEXITED(st_) ? "exited with" : "other",    \
                    WIFSIGNALED(st_) ? WTERMSIG(st_) : WIFEXITED(st_) ? WEXITSTATUS(st_) : 0, sg_);          \
        }                                                                                                    \
    } while (0)

#define HAS(msg, text) (strstr((msg), (text)) != NULL)

#define WORK PC_REPO_ROOT "/build/pc/cardtest-work/host"

/* ---- files and directories under WORK ------------------------------------------------------------------------------------------------ */

/* WORK/rel, after checking that nothing in `rel` leaves WORK */
static const char *at(const char *rel) {
    static char bufs[512][PATH_MAX];            /* a ring: a path stays valid for the next 511 calls */
    static int next;
    char *b = bufs[next++ & 511];

    CHECK(strstr(rel, "..") == NULL && rel[0] != '/');
    snprintf(b, PATH_MAX, "%s/%s", WORK, rel);
    return b;
}

static void make_dirs(const char *path) {
    char buf[PATH_MAX];
    size_t i, len = strlen(path);

    snprintf(buf, sizeof(buf), "%s", path);
    for (i = 1; i <= len; i++) {
        if (buf[i] == '/' || buf[i] == 0) {
            char c = buf[i];

            buf[i] = 0;
            mkdir(buf, 0755);
            buf[i] = c;
        }
    }
}

/* removes `path` and everything under it; only below WORK */
static void rm_tree(const char *path) {
    struct stat st;

    if (strncmp(path, WORK, sizeof(WORK) - 1) != 0 || (path[sizeof(WORK) - 1] != 0 && path[sizeof(WORK) - 1] != '/')) {
        fprintf(stderr, "pc-cardtest: FAIL host_test.c: rm_tree outside the work directory: %s\n", path);
        failures++;                      /* not a check: the count must not depend on what a former run left */
        return;
    }
    if (lstat(path, &st) != 0) {
        return;
    }
    if (S_ISDIR(st.st_mode)) {
        DIR *d;
        struct dirent *e;

        chmod(path, 0755);
        d = opendir(path);
        while (d != NULL && (e = readdir(d)) != NULL) {
            char sub[PATH_MAX];

            if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) {
                continue;
            }
            snprintf(sub, sizeof(sub), "%s/%s", path, e->d_name);
            rm_tree(sub);
        }
        if (d != NULL) {
            closedir(d);
        }
        rmdir(path);
    } else {
        unlink(path);
    }
}

/* a clean directory WORK/name */
static const char *clean(const char *name) {
    const char *p = at(name);

    rm_tree(p);
    make_dirs(p);
    return p;
}

static long file_size(const char *path) {
    struct stat st;

    return stat(path, &st) == 0 ? (long)st.st_size : -1;
}

static int exists(const char *path) {
    struct stat st;

    return lstat(path, &st) == 0;
}

static int read_file(const char *path, uint8_t *buf, size_t n) {
    int fd = open(path, O_RDONLY);
    size_t got = 0;

    if (fd < 0) {
        return -1;
    }
    while (got < n) {
        ssize_t r = read(fd, buf + got, n - got);

        if (r <= 0) {
            break;
        }
        got += (size_t)r;
    }
    close(fd);
    return got == n ? 0 : -1;
}

static void write_file(const char *path, const uint8_t *buf, size_t n) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);

    CHECK(fd >= 0);
    if (fd >= 0) {
        CHECK(write(fd, buf, n) == (ssize_t)n);
        close(fd);
    }
}

/* 1 if the file is exactly `img` (MCD_SIZE bytes) */
static int file_is(const char *path, const uint8_t *img) {
    static uint8_t buf[MCD_SIZE + 1];

    return file_size(path) == (long)MCD_SIZE && read_file(path, buf, MCD_SIZE) == 0 && memcmp(buf, img, MCD_SIZE) == 0;
}

static void pattern(uint8_t *p, uint32_t seed, uint32_t n) {
    uint32_t i;

    for (i = 0; i < n; i++) {
        p[i] = (uint8_t)(seed * 31 + i * 7 + (i >> 8));
    }
}

/* a card with one file of 2 blocks, "OLDSAVE" */
static void populated(uint8_t *img) {
    static uint8_t data[2 * MCD_BLOCK];
    uint32_t first;

    mcd_make_fresh(img);
    CHECK_EQ(mcd_create(img, "OLDSAVE", 2, &first), MCD_OK);
    pattern(data, 3, sizeof(data));
    CHECK_EQ(mcd_file_write(img, first, 0, data, sizeof(data)), MCD_OK);
}

/* ---- the model under the host layer --------------------------------------------------------------------------------------------------- */

static void nop_event(uint32_t cls, uint32_t spec) {
    (void)cls;
    (void)spec;
}

static void (*on_deliver)(void);

static void sink_deliver(uint32_t cls, uint32_t spec) {
    (void)cls;
    (void)spec;
    if (on_deliver != NULL) {
        void (*f)(void) = on_deliver;

        on_deliver = NULL;
        f();
    }
}

static const CardSink test_sink = {sink_deliver, nop_event, nop_event};

/* an empty model with a sink that touches no kernel; the host layer from nothing */
static void fresh_model(void) {
    pc_cardhost_close_all();
    pc_card_reset();
    pc_card_set_sink(&test_sink);
    on_deliver = NULL;
    pc_cardhost_set_step_hook(NULL);
    pc_cardhost_set_point_hook(NULL);
}

static char err[1024];

/* The closure's tables, which libpcrt's missing.c needs and only a program with generated stubs has: two entries for the tests of the aborting path. */
const PcMissing pc_missing_funcs[] = {{"test_missing_func", 0x12345u, 64}};
const u32 pc_missing_func_count = 1;
const PcMissing pc_missing_libs[] = {{"test_missing_lib", 0x67890u, 0}};
const u32 pc_missing_lib_count = 1;

/* strerror, as the C library has it, except that it ends the process (status 99) when the card host's signal handler calls it: strerror is not
 * async-signal-safe, and the handler's path must not reach it. (This replaces the library's function for the whole test program.) */
char *strerror(int e) {
    static __thread char buf[256];

    if (pc_cardhost_in_signal_handler()) {
        static const char msg[] = "pc-cardtest: strerror called from the signal handler\n";

        (void)!write(2, msg, sizeof(msg) - 1);
        _exit(99);
    }
    if (strerror_r(e, buf, sizeof(buf)) != 0) {
        snprintf(buf, sizeof(buf), "error %d", e);
    }
    return buf;
}

static int open_card(uint32_t slot, const char *path, int scratch) {
    err[0] = 0;
    return pc_cardhost_open(slot, path, scratch, err, sizeof(err));
}

/* ---- running something in a child, its stderr in `out` -------------------------------------------------------------------------------- */

static int run_child(int (*fn)(void *), void *arg, char *out, size_t out_size, int *status) {
    int fds[2];
    pid_t pid;
    size_t got = 0;

    CHECK(pipe(fds) == 0);
    fflush(stdout);
    fflush(stderr);
    pid = fork();
    if (pid == 0) {
        close(fds[0]);
        dup2(fds[1], 2);
        close(fds[1]);
        exit(fn(arg));
    }
    close(fds[1]);
    while (got + 1 < out_size) {
        ssize_t r = read(fds[0], out + got, out_size - 1 - got);

        if (r <= 0) {
            break;
        }
        got += (size_t)r;
    }
    out[got] = 0;
    close(fds[0]);
    waitpid(pid, status, 0);
    return 0;
}

/* ---- tests ---------------------------------------------------------------------------------------------------------------------------- */

static void test_default_path(void) {
    char path[PATH_MAX];
    char *xdg = getenv("XDG_DATA_HOME"), *home = getenv("HOME");
    char xdg_save[PATH_MAX] = "", home_save[PATH_MAX] = "";
    int had_xdg = xdg != NULL, had_home = home != NULL;

    if (had_xdg) {
        snprintf(xdg_save, sizeof(xdg_save), "%s", xdg);
    }
    if (had_home) {
        snprintf(home_save, sizeof(home_save), "%s", home);
    }
    setenv("XDG_DATA_HOME", "/xdg/data", 1);
    setenv("HOME", "/home/u", 1);
    CHECK_EQ(pc_cardhost_default_path(path, sizeof(path), err, sizeof(err)), 0);
    CHECK(strcmp(path, "/xdg/data/mml-port/cards/card1.mcd") == 0);
    setenv("XDG_DATA_HOME", "relative/dir", 1);          /* not absolute: ignored, as the XDG rules say */
    CHECK_EQ(pc_cardhost_default_path(path, sizeof(path), err, sizeof(err)), 0);
    CHECK(strcmp(path, "/home/u/.local/share/mml-port/cards/card1.mcd") == 0);
    unsetenv("XDG_DATA_HOME");
    CHECK_EQ(pc_cardhost_default_path(path, sizeof(path), err, sizeof(err)), 0);
    CHECK(strcmp(path, "/home/u/.local/share/mml-port/cards/card1.mcd") == 0);
    CHECK_EQ(pc_cardhost_default_path(path, 20, err, sizeof(err)), -1);              /* does not fit */
    CHECK(HAS(err, "too long"));
    setenv("HOME", "not/absolute", 1);
    CHECK_EQ(pc_cardhost_default_path(path, sizeof(path), err, sizeof(err)), -1);
    CHECK(HAS(err, "--card1") && HAS(err, "--no-card1"));
    unsetenv("HOME");
    CHECK_EQ(pc_cardhost_default_path(path, sizeof(path), err, sizeof(err)), -1);
    if (had_xdg) {
        setenv("XDG_DATA_HOME", xdg_save, 1);
    }
    if (had_home) {
        setenv("HOME", home_save, 1);
    }
}

static void test_create_and_load(void) {
    static uint8_t want[MCD_SIZE], old[MCD_SIZE], zero[MCD_SIZE];
    const char *dir = clean("create");
    const char *card = at("create/a/b/card1.mcd");
    struct stat st1, st2;
    Dir d;

    (void)dir;
    /* a missing file: created, with its directories, as a formatted blank card */
    fresh_model();
    CHECK_EQ(open_card(0, card, 0), 0);
    mcd_make_fresh(want);
    CHECK(file_is(card, want));
    CHECK(pc_cardhost_is_open(0) && !pc_cardhost_is_open(1) && !pc_cardhost_is_scratch(0));
    CHECK(memcmp(pc_cardhost_image(0), want, MCD_SIZE) == 0);
    CHECK(pc_card_model()->slot[0].img == pc_cardhost_image(0) && pc_card_model()->slot[1].img == NULL);
    CHECK(mcd_formatted(pc_cardhost_image(0)));
    CHECK(exists(at("create/a/b/card1.mcd.lock")) && !exists(at("create/a/b/card1.mcd.tmp")));
    CHECK_EQ(pc_cardhost_writes(0), 1);
    CHECK(firstfile("bu00:*", &d) == NULL);                      /* blank: no file */
    CHECK_EQ(pc_cardhost_writes(0), 1);                          /* a call that changed nothing writes nothing */
    CHECK(strstr(pc_cardhost_path(0), "/create/a/b/card1.mcd") != NULL);

    /* an existing card: loaded as it is, the file untouched */
    fresh_model();
    populated(old);
    write_file(at("create/old.mcd"), old, MCD_SIZE);
    CHECK_EQ(stat(at("create/old.mcd"), &st1), 0);
    CHECK_EQ(open_card(0, at("create/old.mcd"), 0), 0);
    CHECK(memcmp(pc_cardhost_image(0), old, MCD_SIZE) == 0);
    CHECK_EQ(pc_cardhost_writes(0), 0);
    CHECK(firstfile("bu00:*", &d) == &d && strcmp(d.name, "OLDSAVE") == 0 && d.size == 2 * (int)MCD_BLOCK);
    CHECK_EQ(stat(at("create/old.mcd"), &st2), 0);
    CHECK(st1.st_mtime == st2.st_mtime && st1.st_ino == st2.st_ino);
    CHECK(file_is(at("create/old.mcd"), old));

    /* an unformatted image (all zero): loaded as it is, not formatted, not rewritten */
    fresh_model();
    memset(zero, 0, sizeof(zero));
    write_file(at("create/zero.mcd"), zero, MCD_SIZE);
    CHECK_EQ(open_card(0, at("create/zero.mcd"), 0), 0);
    CHECK(!mcd_formatted(pc_cardhost_image(0)) && file_is(at("create/zero.mcd"), zero) && pc_cardhost_writes(0) == 0);

    /* card 2 on its own file, card 1 not open */
    fresh_model();
    CHECK_EQ(open_card(1, at("create/second.mcd"), 0), 0);
    CHECK(!pc_cardhost_is_open(0) && pc_cardhost_is_open(1) && pc_card_model()->slot[0].img == NULL && pc_card_model()->slot[1].img != NULL);
    mcd_make_fresh(want);
    CHECK(file_is(at("create/second.mcd"), want));
    fresh_model();
}

static void test_refusals(void) {
    static uint8_t buf[0x50000], want[MCD_SIZE];
    static const size_t sizes[] = {0, 1, MCD_SIZE - 1, MCD_SIZE + 1, 2 * MCD_SIZE};
    size_t i;
    const char *exts[] = {".gme", ".vmp", ".psv", ".GME"};
    const char *kinds[] = {"DexDrive", "Vita", "PS3", "DexDrive"};

    clean("refuse");
    memset(buf, 0x5A, sizeof(buf));
    /* a wrong size: the message names the size and the right one, the file is not touched, no card is open */
    for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        char name[64];
        const char *p;

        snprintf(name, sizeof(name), "refuse/size%zu.mcd", sizes[i]);
        p = at(name);
        write_file(p, buf, sizes[i]);
        fresh_model();
        CHECK_EQ(open_card(0, p, 0), -1);
        CHECK(HAS(err, "131072") && HAS(err, name + 7));
        CHECK(!pc_cardhost_is_open(0) && file_size(p) == (long)sizes[i] && pc_card_model()->slot[0].img == NULL);
        CHECK(!HAS(err, "not supported"));
        snprintf(name, sizeof(name), "refuse/size%zu.mcd.lock", sizes[i]);
        CHECK(!exists(at(name)));                                /* refused by looking: no lock, no temporary */
        snprintf(name, sizeof(name), "refuse/size%zu.mcd.tmp", sizes[i]);
        CHECK(!exists(at(name)));
        CHECK_EQ(open_card(0, p, 1), -1);                        /* scratch refuses a wrong size too */
    }
    /* the three foreign formats, by name: refused before anything is created (not even the directory) */
    for (i = 0; i < 4; i++) {
        char rel[64];

        snprintf(rel, sizeof(rel), "refuse/newdir%zu/card%s", i, exts[i]);
        fresh_model();
        CHECK_EQ(open_card(0, at(rel), 0), -1);
        CHECK(HAS(err, kinds[i]) && HAS(err, "not supported"));
        CHECK(!exists(at(rel)));
        snprintf(rel, sizeof(rel), "refuse/newdir%zu", i);
        CHECK(!exists(at(rel)));
        CHECK_EQ(open_card(0, at("refuse/x.psv"), 1), -1);        /* also as a scratch card */
    }
    /* the same formats under a card's name: recognised by their first bytes */
    {
        static const struct {
            const char *magic;
            size_t magic_len, size;
            const char *kind;
        } foreign[] = {{"123-456-STD", 11, 0x20F40, "DexDrive"}, {"\0PMV", 4, 0x20080, "Vita"}, {"\0VSP", 4, 0x2080, "PS3"}};

        for (i = 0; i < 3; i++) {
            const char *p = at("refuse/magic.mcd");

            memset(buf, 0, sizeof(buf));
            memcpy(buf, foreign[i].magic, foreign[i].magic_len);
            write_file(p, buf, foreign[i].size);
            fresh_model();
            CHECK_EQ(open_card(0, p, 0), -1);
            CHECK(HAS(err, foreign[i].kind) && HAS(err, "131072"));
            CHECK_EQ(file_size(p), (long)foreign[i].size);
            CHECK(!exists(at("refuse/magic.mcd.lock")));
        }
    }
    /* a directory, a dangling link */
    fresh_model();
    make_dirs(at("refuse/adir"));
    CHECK_EQ(open_card(0, at("refuse/adir"), 0), -1);
    CHECK(HAS(err, "not a regular file"));
    CHECK(!exists(at("refuse/adir.lock")));
    CHECK_EQ(symlink("nowhere.mcd", at("refuse/dangling.mcd")), 0);
    CHECK_EQ(open_card(0, at("refuse/dangling.mcd"), 0), -1);
    CHECK(HAS(err, "dangling"));
    /* a directory that cannot be made (a file in the way) */
    write_file(at("refuse/afile"), buf, 10);
    CHECK_EQ(open_card(0, at("refuse/afile/sub/card.mcd"), 0), -1);
    CHECK(HAS(err, "Not a directory") && HAS(err, "--card1-scratch"));
    CHECK_EQ(open_card(1, at("refuse/afile/sub/card.mcd"), 0), -1);
    CHECK(HAS(err, "--card2-scratch"));
    /* no file and no scratch */
    CHECK_EQ(pc_cardhost_open(0, NULL, 0, err, sizeof(err)), -1);
    /* a bad slot */
    CHECK_EQ(pc_cardhost_open(2, at("refuse/s.mcd"), 0, err, sizeof(err)), -1);
    /* a card opened twice */
    fresh_model();
    CHECK_EQ(open_card(0, at("refuse/twice.mcd"), 0), 0);
    CHECK_EQ(open_card(0, at("refuse/twice2.mcd"), 0), -1);
    CHECK(HAS(err, "already open"));
    /* two slots on one file, also through a link to it */
    mcd_make_fresh(want);
    CHECK_EQ(symlink("twice.mcd", at("refuse/alias.mcd")), 0);
    CHECK_EQ(open_card(1, at("refuse/twice.mcd"), 0), -1);
    CHECK(HAS(err, "same card file"));
    CHECK_EQ(open_card(1, at("refuse/alias.mcd"), 0), -1);
    CHECK(HAS(err, "same card file"));
    CHECK(!pc_cardhost_is_open(1));
    fresh_model();
}

static void test_read_only(void) {
    static uint8_t img[MCD_SIZE];
    const char *p;

    clean("ro");
    if (geteuid() == 0) {
        fprintf(stderr, "pc-cardtest: note: running as root, the read-only cases are skipped (access(2) lets root write)\n");
        return;
    }
    populated(img);
    /* a read-only file */
    p = at("ro/file.mcd");
    write_file(p, img, MCD_SIZE);
    CHECK_EQ(chmod(p, 0444), 0);
    fresh_model();
    CHECK_EQ(open_card(0, p, 0), -1);
    CHECK(HAS(err, "not readable and writable") && HAS(err, "--card1-scratch") && HAS(err, "file.mcd"));
    CHECK(!pc_cardhost_is_open(0) && !exists(at("ro/file.mcd.lock")) && file_is(p, img));
    CHECK_EQ(open_card(1, p, 0), -1);
    CHECK(HAS(err, "--card2-scratch"));
    /* the same file as a scratch card plays */
    CHECK_EQ(open_card(0, p, 1), 0);
    CHECK(pc_cardhost_is_scratch(0) && memcmp(pc_cardhost_image(0), img, MCD_SIZE) == 0);
    fresh_model();
    CHECK_EQ(chmod(p, 0644), 0);
    /* a read-only directory: an existing card in it cannot be saved, a missing one cannot be created */
    make_dirs(at("ro/dir"));
    write_file(at("ro/dir/card.mcd"), img, MCD_SIZE);
    CHECK_EQ(chmod(at("ro/dir"), 0555), 0);
    CHECK_EQ(open_card(0, at("ro/dir/card.mcd"), 0), -1);
    CHECK(HAS(err, "not writable") && HAS(err, "--card1-scratch"));
    CHECK_EQ(open_card(0, at("ro/dir/new.mcd"), 0), -1);
    CHECK(HAS(err, "not writable") && HAS(err, "--card1-scratch") && !exists(at("ro/dir/new.mcd")));
    CHECK(!exists(at("ro/dir/card.mcd.lock")) && !exists(at("ro/dir/new.mcd.lock")));
    CHECK_EQ(open_card(0, at("ro/dir/sub/new.mcd"), 0), -1);       /* a directory that cannot be made */
    CHECK(HAS(err, "not writable") && HAS(err, "--card1-scratch") && !exists(at("ro/dir/sub")));
    CHECK_EQ(open_card(0, at("ro/dir/card.mcd"), 1), 0);          /* scratch: plays, creates nothing */
    CHECK(!exists(at("ro/dir/card.mcd.lock")));
    fresh_model();
    CHECK_EQ(chmod(at("ro/dir"), 0755), 0);
}

static int child_try_scratch(void *arg) {
    char msg[1024];

    pc_cardhost_close_all();
    return pc_cardhost_open(0, arg, 1, msg, sizeof(msg)) == 0 ? 0 : 2;
}

static void test_scratch(void) {
    static uint8_t old[MCD_SIZE], blank[MCD_SIZE];
    const char *p;
    Dir d;

    clean("scratch");
    populated(old);
    mcd_make_fresh(blank);
    /* an existing file: a copy in memory, the file never touched, no lock, no temporary file */
    p = at("scratch/card.mcd");
    write_file(p, old, MCD_SIZE);
    fresh_model();
    CHECK_EQ(open_card(0, p, 1), 0);
    pc_cardhost_install();
    CHECK(pc_cardhost_is_scratch(0) && memcmp(pc_cardhost_image(0), old, MCD_SIZE) == 0);
    CHECK_EQ(format("bu00:"), 1);                                     /* changes the card in memory */
    CHECK(memcmp(pc_cardhost_image(0), old, MCD_SIZE) != 0);
    CHECK(firstfile("bu00:*", &d) == NULL);
    CHECK_EQ(pc_cardhost_discarded(0), 1);
    CHECK_EQ(pc_cardhost_writes(0), 0);
    CHECK(!pc_cardhost_is_dirty(0));
    CHECK(file_is(p, old) && !exists(at("scratch/card.mcd.lock")) && !exists(at("scratch/card.mcd.tmp")));
    CHECK_EQ(_card_info(0), 1);                                       /* a call that changes nothing is not counted */
    CHECK_EQ(pc_cardhost_discarded(0), 1);
    pc_cardhost_flush();                                              /* nothing to write */
    CHECK(file_is(p, old));
    /* it plays while the file is locked by a real instance (another process), and not in the same process */
    fresh_model();
    CHECK_EQ(open_card(0, p, 0), 0);
    CHECK_EQ(open_card(1, p, 1), -1);
    CHECK(HAS(err, "same card file"));
    {
        char out[512];
        int status = 0;

        run_child(child_try_scratch, (void *)p, out, sizeof(out), &status);
        CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    }
    fresh_model();
    /* a missing file: a blank card in memory, nothing is created (not the file, not its directory) */
    fresh_model();
    CHECK_EQ(open_card(0, at("scratch/nodir/new.mcd"), 1), 0);
    pc_cardhost_install();
    CHECK(memcmp(pc_cardhost_image(0), blank, MCD_SIZE) == 0 && !exists(at("scratch/nodir")));
    CHECK_EQ(format("bu00:"), 1);
    CHECK_EQ(pc_cardhost_discarded(0), 1);
    CHECK(!exists(at("scratch/nodir")) && !exists(at("scratch/nodir/new.mcd")));
    /* no path at all */
    fresh_model();
    CHECK_EQ(pc_cardhost_open(0, NULL, 1, err, sizeof(err)), 0);
    CHECK(memcmp(pc_cardhost_image(0), blank, MCD_SIZE) == 0 && strcmp(pc_cardhost_path(0), "") == 0);
    fresh_model();
}

static int child_scratch_exit(void *arg) {
    const char *p = arg;

    fresh_model();
    if (open_card(0, p, 1) != 0) {
        return 3;
    }
    pc_cardhost_install();
    format("bu00:");
    format("bu00:");
    return 0;                                                         /* exit(): the exit function says what happened */
}

static void test_scratch_notice(void) {
    static uint8_t old[MCD_SIZE];
    char out[2048];
    int status = 0;
    const char *p = at("scratch/notice.mcd");

    clean("scratch");
    populated(old);
    write_file(p, old, MCD_SIZE);
    run_child(child_scratch_exit, (void *)p, out, sizeof(out), &status);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    CHECK(HAS(out, "card 1 was a scratch card") && HAS(out, "2 card call(s)") && HAS(out, "NOT saved"));
    CHECK(file_is(p, old) && !exists(at("scratch/notice.mcd.lock")));
}

static int child_try_open(void *arg) {
    char msg[1024];

    pc_cardhost_close_all();                                          /* the parent's lock lives on: close(2) of a shared description */
    if (pc_cardhost_open(0, arg, 0, msg, sizeof(msg)) != 0) {
        fprintf(stderr, "%s\n", msg);
        return 2;
    }
    return 0;
}

static void test_lock(void) {
    char out[1024];
    int status = 0;
    const char *p;

    clean("lock");
    p = at("lock/card.mcd");
    fresh_model();
    CHECK_EQ(open_card(0, p, 0), 0);
    run_child(child_try_open, (void *)p, out, sizeof(out), &status);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 2);
    CHECK(HAS(out, "lock/card.mcd") && HAS(out, "in use by another instance"));
    pc_cardhost_close_all();                                          /* the lock goes with the descriptor */
    run_child(child_try_open, (void *)p, out, sizeof(out), &status);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    /* the same card through a link: the same lock */
    CHECK_EQ(symlink("card.mcd", at("lock/link.mcd")), 0);
    fresh_model();
    CHECK_EQ(open_card(0, at("lock/link.mcd"), 0), 0);
    run_child(child_try_open, (void *)p, out, sizeof(out), &status);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 2);
    fresh_model();
}

static void test_write_back(void) {
    static uint8_t want[MCD_SIZE], data[MCD_BLOCK], back[MCD_BLOCK];
    const char *p;
    struct stat st;
    Dir d;
    int32_t fd;
    uint32_t first;

    clean("wb");
    p = at("wb/card.mcd");
    fresh_model();
    CHECK_EQ(open_card(0, p, 0), 0);
    pc_cardhost_install();
    CHECK_EQ(pc_cardhost_writes(0), 1);                                /* the creation */
    CHECK_EQ(chmod(p, 0600), 0);
    /* a create is one write-back, a write of 8192 bytes (64 sectors in the original) is one, close, read and the listing are none */
    fd = psyq_open("bu00:HELLO", (1u << 16) | 0x200);
    CHECK(fd >= 2);
    CHECK_EQ(pc_cardhost_writes(0), 2);
    CHECK(file_is(p, pc_cardhost_image(0)));
    pattern(data, 9, sizeof(data));
    CHECK_EQ(psyq_write(fd, data, (int32_t)sizeof(data)), (int32_t)sizeof(data));
    CHECK_EQ(pc_cardhost_writes(0), 3);
    CHECK(file_is(p, pc_cardhost_image(0)));
    CHECK_EQ(psyq_close(fd), fd);
    CHECK(firstfile("bu00:*", &d) == &d && strcmp(d.name, "HELLO") == 0);
    CHECK_EQ(_card_info(0), 1);
    fd = psyq_open("bu00:HELLO", 1);
    CHECK(fd >= 2 && psyq_read(fd, back, (int32_t)sizeof(back)) == (int32_t)sizeof(back) && memcmp(back, data, sizeof(data)) == 0);
    CHECK_EQ(psyq_close(fd), fd);
    CHECK_EQ(psyq_open("bu00:MISSING", 1), -1);
    CHECK_EQ(pc_cardhost_writes(0), 3);
    CHECK(!exists(at("wb/card.mcd.tmp")));
    CHECK(stat(p, &st) == 0 && (st.st_mode & 07777) == 0600);          /* the file's own mode is kept */
    /* the same expectation made with the image core alone */
    mcd_make_fresh(want);
    CHECK_EQ(mcd_create(want, "HELLO", 1, &first), MCD_OK);
    CHECK_EQ(mcd_file_write(want, first, 0, data, sizeof(data)), MCD_OK);
    CHECK(file_is(p, want));
    /* and a new run reads it back */
    fresh_model();
    CHECK_EQ(open_card(0, p, 0), 0);
    CHECK(firstfile("bu00:*", &d) == &d && strcmp(d.name, "HELLO") == 0 && d.size == (int)MCD_BLOCK);
    CHECK_EQ(pc_cardhost_writes(0), 0);
    /* a card behind a link: the link stays, its target changes */
    fresh_model();
    CHECK_EQ(symlink("card.mcd", at("wb/link.mcd")), 0);
    CHECK_EQ(open_card(0, at("wb/link.mcd"), 0), 0);
    pc_cardhost_install();
    CHECK_EQ(format("bu00:"), 1);
    {
        struct stat l;

        CHECK(lstat(at("wb/link.mcd"), &l) == 0 && S_ISLNK(l.st_mode));
    }
    CHECK(file_is(p, pc_cardhost_image(0)));
    mcd_make_fresh(want);
    CHECK(memcmp(pc_cardhost_image(0), want, 128) == 0);               /* formatted: the header frame is back */
    fresh_model();
}

/* stderr into a file under WORK until cap_end, which returns the text */
static int cap_saved = -1;

static void cap_begin(const char *path) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);

    fflush(stderr);
    cap_saved = dup(2);
    dup2(fd, 2);
    close(fd);
}

static void cap_end(const char *path, char *text, size_t size) {
    int fd;
    ssize_t n;

    fflush(stderr);
    dup2(cap_saved, 2);
    close(cap_saved);
    fd = open(path, O_RDONLY);
    n = fd >= 0 ? read(fd, text, size - 1) : 0;
    text[n > 0 ? n : 0] = 0;
    if (fd >= 0) {
        close(fd);
    }
}

static void test_failed_write_back(void) {
    static uint8_t old[MCD_SIZE];
    char text[4096];
    const char *p, *first;

    clean("fail");
    if (geteuid() == 0) {
        return;
    }
    populated(old);
    p = at("fail/dir/card.mcd");
    make_dirs(at("fail/dir"));
    write_file(p, old, MCD_SIZE);
    fresh_model();
    CHECK_EQ(open_card(0, p, 0), 0);
    pc_cardhost_install();
    /* the directory turns read-only after the open: the call's write-back fails, loudly, once per outage; the card stays dirty */
    CHECK_EQ(chmod(at("fail/dir"), 0555), 0);
    cap_begin(at("fail/stderr.txt"));
    CHECK_EQ(format("bu00:"), 1);
    CHECK(pc_cardhost_is_dirty(0) && pc_cardhost_writes(0) == 0);
    CHECK_EQ(_card_info(0), 1);                                        /* the retry fails again: no second message */
    cap_end(at("fail/stderr.txt"), text, sizeof(text));
    CHECK(file_is(p, old));
    CHECK(HAS(text, "card 1: NOT SAVED") && HAS(text, "card.mcd") && HAS(text, "Permission denied"));
    first = strstr(text, "NOT SAVED");
    CHECK(first != NULL && strstr(first + 1, "NOT SAVED") == NULL);
    /* the directory is back: the next card call writes the card, with the changes of the failed one */
    CHECK_EQ(chmod(at("fail/dir"), 0755), 0);
    CHECK_EQ(_card_info(0), 1);
    CHECK(!pc_cardhost_is_dirty(0) && pc_cardhost_writes(0) == 1 && file_is(p, pc_cardhost_image(0)));
    CHECK(!file_is(p, old));
    /* a failure that lasts until the explicit flush, which then writes */
    CHECK_EQ(chmod(at("fail/dir"), 0555), 0);
    cap_begin(at("fail/stderr2.txt"));
    CHECK_EQ(format("bu00:"), 1);
    pc_cardhost_flush();
    cap_end(at("fail/stderr2.txt"), text, sizeof(text));
    CHECK(pc_cardhost_is_dirty(0) && HAS(text, "NOT SAVED"));
    CHECK_EQ(chmod(at("fail/dir"), 0755), 0);
    pc_cardhost_flush();
    CHECK(!pc_cardhost_is_dirty(0) && file_is(p, pc_cardhost_image(0)));
    fresh_model();
}

/* ---- exit, signals, kill -9 ----------------------------------------------------------------------------------------------------------- */

static char g_card[PATH_MAX];

/* A child that tests death by a signal must not depend on how the test program itself was started: a background job or `nohup` leaves SIGINT / SIGHUP ignored,
 * and pc_cardhost_install keeps an ignored signal ignored on purpose (child_signal_ignored below tests that). So the signals the host handler takes are set to the
 * default and unblocked before the handler is installed. */
static void default_signals(void) {
    static const int sigs[] = {SIGINT, SIGTERM, SIGHUP};
    sigset_t set;
    size_t i;

    sigemptyset(&set);
    for (i = 0; i < sizeof(sigs) / sizeof(sigs[0]); i++) {
        signal(sigs[i], SIG_DFL);
        sigaddset(&set, sigs[i]);
    }
    sigprocmask(SIG_UNBLOCK, &set, NULL);
}

/* the child's card has a change the file does not have (a write-back that failed), then ... */
static void dirty_the_card(const char *dir) {
    if (chmod(dir, 0555) != 0) {
        _exit(4);
    }
    format("bu00:");
    if (chmod(dir, 0755) != 0) {
        _exit(4);
    }
}

static int child_exit_dirty(void *arg) {
    (void)arg;
    fresh_model();
    if (open_card(0, g_card, 0) != 0) {
        return 3;
    }
    pc_cardhost_install();
    dirty_the_card(at("sig/dir"));
    return 0;                                                          /* exit(0): the exit function writes it */
}

static int child_signal_dirty(void *arg) {
    default_signals();
    fresh_model();
    if (open_card(0, g_card, 0) != 0) {
        return 3;
    }
    pc_cardhost_install();
    dirty_the_card(at("sig/dir"));
    raise(*(int *)arg);                                                /* the handler writes it and dies of the signal */
    return 5;
}

static void raise_term(void) {
    raise(SIGTERM);
}

static int child_signal_in_call(void *arg) {
    (void)arg;
    default_signals();
    fresh_model();
    if (open_card(0, g_card, 0) != 0) {
        return 3;
    }
    pc_cardhost_install();
    on_deliver = raise_term;                                           /* the signal arrives while `format` delivers its events */
    format("bu00:");
    return 5;                                                          /* not reached: the end of the call writes back and dies */
}

static int child_signal_ignored(void *arg) {
    (void)arg;
    signal(SIGTERM, SIG_IGN);
    fresh_model();
    if (open_card(0, g_card, 0) != 0) {
        return 3;
    }
    pc_cardhost_install();
    raise(SIGTERM);                                                    /* started with it ignored: it stays ignored */
    return 0;
}

static void test_exit_and_signals(void) {
    static uint8_t old[MCD_SIZE], want[MCD_SIZE];
    char out[2048];
    int status = 0, sig;

    if (geteuid() == 0) {
        return;
    }
    populated(old);
    memcpy(want, old, MCD_SIZE);
    mcd_format(want);
    snprintf(g_card, sizeof(g_card), "%s", at("sig/dir/card.mcd"));

    /* exit with a change the file does not have */
    clean("sig");
    make_dirs(at("sig/dir"));
    write_file(g_card, old, MCD_SIZE);
    run_child(child_exit_dirty, NULL, out, sizeof(out), &status);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    CHECK(HAS(out, "NOT SAVED"));                                      /* the call's own write-back failed, said so */
    CHECK(file_is(g_card, want));                                      /* the exit function wrote it */
    CHECK(!exists(at("sig/dir/card.mcd.tmp")));

    /* SIGINT and SIGTERM and SIGHUP with a change the file does not have: written, then the process dies of the signal */
    {
        static const int sigs[] = {SIGINT, SIGTERM, SIGHUP};
        size_t i;

        for (i = 0; i < 3; i++) {
            sig = sigs[i];
            write_file(g_card, old, MCD_SIZE);
            run_child(child_signal_dirty, &sig, out, sizeof(out), &status);
            CHECK_SIGNALED(status, sig);
            CHECK(file_is(g_card, want));
        }
    }
    /* a signal during a card call waits for the call's end: the call's whole change is written, then the process dies */
    write_file(g_card, old, MCD_SIZE);
    run_child(child_signal_in_call, NULL, out, sizeof(out), &status);
    CHECK_SIGNALED(status, SIGTERM);
    CHECK(file_is(g_card, want));
    /* a signal the process was started ignoring stays ignored */
    write_file(g_card, old, MCD_SIZE);
    run_child(child_signal_ignored, NULL, out, sizeof(out), &status);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    fresh_model();
}

/* one operation of the kill trials: the states the card passes through and the calls that make them */
#define KILL_MAX_STATES 3
static uint8_t states[KILL_MAX_STATES][MCD_SIZE];
static int kill_op;
static int kill_flush, kill_step, flushes_seen;

static void kill_hook(int step) {
    if (step == 0) {
        flushes_seen++;
    }
    if (flushes_seen == kill_flush && step == kill_step) {
        kill(getpid(), SIGKILL);
    }
}

/* kill_op 0: `format` (one write-back); kill_op 1: a create and a write of 8192 bytes (two) */
static int child_kill_trial(void *arg) {
    static uint8_t data[MCD_BLOCK];

    (void)arg;
    fresh_model();
    if (open_card(0, g_card, 0) != 0) {
        return 3;
    }
    pc_cardhost_install();
    flushes_seen = 0;
    pc_cardhost_set_step_hook(kill_hook);
    if (kill_op == 0) {
        format("bu00:");
    } else {
        int32_t fd = psyq_open("bu00:HELLO", (1u << 16) | 0x200);

        pattern(data, 9, sizeof(data));
        psyq_write(fd, data, (int32_t)sizeof(data));
    }
    return 7;                                                          /* not reached: the trial kills the process */
}

static void test_kill_during_write_back(void) {
    static uint8_t data[MCD_BLOCK];
    char out[1024];
    int status = 0, trials = 0, op, alias;
    uint32_t first;

    snprintf(g_card, sizeof(g_card), "%s", at("kill/card.mcd"));
    /* alias 1: the temporary name is a hard link to the card (a stale one), and another name (the observer) holds the same inode: whatever the
     * write-back does, the original inode keeps its content (the observer) and the card is the old image or the new one */
    for (alias = 0; alias < 2; alias++)
    for (op = 0; op < 2; op++) {
        int nflush = op == 0 ? 1 : 2, f, step;

        for (f = 1; f <= nflush; f++) {
            for (step = 0; step < PC_CARDHOST_STEPS; step++) {
                const uint8_t *old_img, *new_img;
                int32_t fd;

                /* the states: 0 = before, 1 = after the first write-back, 2 = after the second */
                populated(states[0]);
                memcpy(states[1], states[0], MCD_SIZE);
                if (op == 0) {
                    mcd_format(states[1]);
                } else {
                    CHECK_EQ(mcd_create(states[1], "HELLO", 1, &first), MCD_OK);
                    memcpy(states[2], states[1], MCD_SIZE);
                    pattern(data, 9, sizeof(data));
                    CHECK_EQ(mcd_file_write(states[2], first, 0, data, sizeof(data)), MCD_OK);
                }
                old_img = states[f - 1];
                new_img = states[f];
                clean("kill");
                write_file(g_card, states[0], MCD_SIZE);
                if (alias) {
                    CHECK_EQ(link(g_card, at("kill/card.mcd.tmp")), 0);
                    CHECK_EQ(link(g_card, at("kill/observer.mcd")), 0);
                }
                kill_op = op;
                kill_flush = f;
                kill_step = step;
                run_child(child_kill_trial, NULL, out, sizeof(out), &status);
                trials++;
                CHECK_SIGNALED(status, SIGKILL);
                /* exactly one of the two images: the old one up to the fsync (steps 0-3), the new one from the rename on (4, 5) */
                CHECK(file_is(g_card, old_img) || file_is(g_card, new_img));
                CHECK(step <= 3 ? file_is(g_card, old_img) : file_is(g_card, new_img));
                CHECK(file_size(g_card) == (long)MCD_SIZE);
                if (alias) {
                    CHECK(file_is(at("kill/observer.mcd"), states[0]));
                }
                /* what a temporary file the kill left is, a following run copes: it opens (the lock died with the process), loads what the
                 * file holds and its next write-back replaces the stale temporary file */
                fresh_model();
                CHECK_EQ(open_card(0, g_card, 0), 0);
                CHECK(memcmp(pc_cardhost_image(0), step <= 3 ? old_img : new_img, MCD_SIZE) == 0);
                pc_cardhost_install();
                fd = psyq_open("bu00:AFTER", (1u << 16) | 0x200);
                CHECK(fd >= 2);
                CHECK(pc_cardhost_writes(0) >= 1 && !pc_cardhost_is_dirty(0));
                CHECK(file_is(g_card, pc_cardhost_image(0)));
                CHECK(!exists(at("kill/card.mcd.tmp")));
                fresh_model();
            }
        }
    }
    CHECK_EQ(trials, 36);
}


/* ---- plan and commit: nothing is made before everything is known; the names of the two cards ------------------------------------------------ */

static void test_plan_and_commit(void) {
    static uint8_t buf[MCD_SIZE], want[MCD_SIZE];
    PcOutName names[PC_CARDHOST_NAMES];
    const char *a = at("plan/a/b/card.mcd"), *b = at("plan/c/card2.mcd");
    int fd, n;

    clean("plan");
    /* planning looks and makes nothing: not the directories, the file, the lock or the temporary file */
    fresh_model();
    CHECK_EQ(pc_cardhost_plan(0, a, 0, err, sizeof(err)), 0);
    CHECK(!exists(at("plan/a")) && !pc_cardhost_is_open(0) && pc_card_model()->slot[0].img == NULL);
    n = pc_cardhost_reserved(names, PC_CARDHOST_NAMES);
    CHECK_EQ(n, 3);
    CHECK(strcmp(names[0].path, a) == 0 && strcmp(names[1].path, at("plan/a/b/card.mcd.tmp")) == 0 &&
          strcmp(names[2].path, at("plan/a/b/card.mcd.lock")) == 0 && strcmp(names[0].real, names[0].path) == 0);
    /* a card 2 that is refused: the first card's directories and lock are still not made */
    CHECK_EQ(pc_cardhost_plan(1, at("plan/x.vmp"), 0, err, sizeof(err)), -1);
    CHECK(!exists(at("plan/a")) && !exists(at("plan/x.vmp")) && pc_cardhost_reserved(names, PC_CARDHOST_NAMES) == 3);
    memset(buf, 7, 100);
    write_file(at("plan/short.mcd"), buf, 100);
    CHECK_EQ(pc_cardhost_plan(1, at("plan/short.mcd"), 0, err, sizeof(err)), -1);
    CHECK(HAS(err, "131072") && !exists(at("plan/short.mcd.lock")) && !exists(at("plan/a")));
    /* the first card, still planned, is committed: now the directories, the lock and the blank card appear */
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), 0);
    mcd_make_fresh(want);
    CHECK(file_is(a, want) && exists(at("plan/a/b/card.mcd.lock")) && pc_cardhost_is_open(0) && pc_card_model()->slot[0].img != NULL);
    fresh_model();

    /* both cards planned, the lock of the second taken by someone else between the plan and the commit: nothing is attached, no card file is
     * made, and the plan is gone (the slot can be planned again) */
    clean("plan");
    make_dirs(at("plan/c"));
    CHECK_EQ(pc_cardhost_plan(0, a, 0, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_plan(1, b, 0, err, sizeof(err)), 0);
    fd = open(at("plan/c/card2.mcd.lock"), O_RDWR | O_CREAT, 0644);
    CHECK(fd >= 0 && flock(fd, LOCK_EX | LOCK_NB) == 0);
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), -1);
    CHECK(HAS(err, "in use by another instance") && HAS(err, "card2.mcd"));
    CHECK(!exists(a) && !exists(b) && !pc_cardhost_is_open(0) && !pc_cardhost_is_open(1) && pc_card_model()->slot[0].img == NULL);
    CHECK_EQ(pc_cardhost_reserved(names, PC_CARDHOST_NAMES), 0);
    close(fd);
    CHECK_EQ(pc_cardhost_plan(0, a, 0, err, sizeof(err)), 0);          /* card 1's lock was released with the failed commit */
    CHECK_EQ(pc_cardhost_plan(1, b, 0, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), 0);
    CHECK(pc_cardhost_is_open(0) && pc_cardhost_is_open(1) && file_is(a, want) && file_is(b, want));
    fresh_model();

    /* a card file that changes between the plan and the commit is not trusted */
    clean("plan");
    populated(buf);
    write_file(at("plan/chg.mcd"), buf, MCD_SIZE);
    CHECK_EQ(pc_cardhost_plan(0, at("plan/chg.mcd"), 0, err, sizeof(err)), 0);
    write_file(at("plan/chg2.mcd"), want, MCD_SIZE);
    CHECK_EQ(rename(at("plan/chg2.mcd"), at("plan/chg.mcd")), 0);      /* another file (made while the first lived: another inode) under the name */
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), -1);
    CHECK(HAS(err, "replaced while the program started") && file_is(at("plan/chg.mcd"), want) && !pc_cardhost_is_open(0));
    fresh_model();
    CHECK_EQ(pc_cardhost_plan(0, at("plan/new.mcd"), 0, err, sizeof(err)), 0);
    write_file(at("plan/new.mcd"), buf, MCD_SIZE);                     /* a file appears where a blank one was to be made */
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), -1);
    CHECK(HAS(err, "appeared while the program started") && file_is(at("plan/new.mcd"), buf));
    fresh_model();
}

static void test_card_names_overlap(void) {
    static uint8_t buf[MCD_SIZE];
    const char *a = at("names/card.mcd");
    PcOutName names[PC_CARDHOST_NAMES];
    static const char *const sfx[] = {".tmp", ".lock", ""};
    char other[PATH_MAX];
    size_t i;

    clean("names");
    populated(buf);
    /* card 2 on a name card 1 will write: its temporary file, its lock, its own file; and the other way round */
    for (i = 0; i < 3; i++) {
        fresh_model();
        CHECK_EQ(pc_cardhost_plan(0, a, 0, err, sizeof(err)), 0);
        snprintf(other, sizeof(other), "%s%s", a, sfx[i]);
        CHECK_EQ(pc_cardhost_plan(1, other, 0, err, sizeof(err)), -1);
        CHECK(HAS(err, "card.mcd") && (i == 2 ? HAS(err, "same card file") : HAS(err, "temporary file or lock")));
        CHECK(pc_cardhost_reserved(names, PC_CARDHOST_NAMES) == 3 && !exists(other));
        fresh_model();
        CHECK_EQ(pc_cardhost_plan(1, other, 0, err, sizeof(err)), 0);
        CHECK_EQ(pc_cardhost_plan(0, a, 0, err, sizeof(err)), -1);
        CHECK(HAS(err, "card.mcd") && !pc_cardhost_is_open(0) && pc_cardhost_reserved(names, PC_CARDHOST_NAMES) == 3);
    }
    /* a scratch card reserves the file it reads (an output must not replace it) and not the temporary and lock it never makes */
    write_file(a, buf, MCD_SIZE);
    fresh_model();
    CHECK_EQ(pc_cardhost_plan(0, a, 1, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_reserved(names, PC_CARDHOST_NAMES), 1);
    CHECK(strstr(names[0].path, "/names/card.mcd") != NULL);
    snprintf(other, sizeof(other), "%s.tmp", a);
    CHECK_EQ(pc_cardhost_plan(1, other, 0, err, sizeof(err)), 0);       /* nothing of the scratch card lives there */
    fresh_model();
    CHECK_EQ(pc_cardhost_plan(0, a, 1, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_plan(1, a, 0, err, sizeof(err)), -1);          /* but its file is its file */
    CHECK(HAS(err, "same card file"));
    /* a scratch card of a file that does not exist reserves the name too, and creates nothing */
    fresh_model();
    snprintf(other, sizeof(other), "%s", at("names/dir/none.mcd"));
    CHECK_EQ(pc_cardhost_plan(0, other, 1, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_reserved(names, PC_CARDHOST_NAMES), 1);
    CHECK_EQ(pc_cardhost_plan(1, other, 0, err, sizeof(err)), -1);
    CHECK(!exists(at("names/dir")) && strcmp(pc_cardhost_path(0), "") == 0);
    /* two names for one inode: a hard link is the same card file */
    fresh_model();
    write_file(at("names/b.mcd"), buf, MCD_SIZE);
    CHECK_EQ(link(at("names/b.mcd"), at("names/c.mcd")), 0);
    CHECK_EQ(pc_cardhost_plan(0, at("names/b.mcd"), 0, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_plan(1, at("names/c.mcd"), 0, err, sizeof(err)), -1);
    CHECK(HAS(err, "same card file") && HAS(err, "link"));
    fresh_model();
    /* a name that is a directory (the temporary or the lock) or a link (the lock) cannot be one */
    make_dirs(at("names/d.mcd.tmp"));
    CHECK_EQ(pc_cardhost_plan(0, at("names/d.mcd"), 0, err, sizeof(err)), -1);
    CHECK(HAS(err, "is a directory") && !exists(at("names/d.mcd")));
    fresh_model();
    CHECK_EQ(symlink("elsewhere", at("names/e.mcd.lock")), 0);
    CHECK_EQ(pc_cardhost_plan(0, at("names/e.mcd"), 0, err, sizeof(err)), -1);
    CHECK(HAS(err, "lock") && !exists(at("names/elsewhere")));
    fresh_model();
}

/* a stale or planted temporary name is taken away, never opened: the inode it names stays what it was */
static void test_stale_temporary(void) {
    static uint8_t old[MCD_SIZE], want[MCD_SIZE], other[MCD_SIZE], junk[MCD_SIZE];
    const char *a = at("stale/card.mcd"), *tmp = at("stale/card.mcd.tmp");
    struct stat st;

    clean("stale");
    populated(old);
    memcpy(want, old, MCD_SIZE);
    mcd_format(want);
    pattern(other, 5, MCD_SIZE);
    memset(junk, 0x5A, MCD_SIZE);

    /* the temporary name is a hard link to the card: the write-back must not truncate the card through it */
    write_file(a, old, MCD_SIZE);
    CHECK_EQ(link(a, tmp), 0);
    CHECK_EQ(link(a, at("stale/observer.mcd")), 0);
    fresh_model();
    CHECK_EQ(open_card(0, a, 0), 0);
    pc_cardhost_install();
    CHECK_EQ(format("bu00:"), 1);
    CHECK(file_is(a, want) && file_is(at("stale/observer.mcd"), old) && !exists(tmp));
    CHECK(stat(a, &st) == 0 && st.st_nlink == 1);
    fresh_model();

    /* ... a symbolic link (not followed: its target is untouched) */
    write_file(a, old, MCD_SIZE);
    write_file(at("stale/target.mcd"), other, MCD_SIZE);
    CHECK_EQ(symlink("target.mcd", tmp), 0);
    CHECK_EQ(open_card(0, a, 0), 0);
    pc_cardhost_install();
    CHECK_EQ(format("bu00:"), 1);
    CHECK(file_is(a, want) && file_is(at("stale/target.mcd"), other) && !exists(tmp));
    fresh_model();

    /* ... another card's file (a hard link to the card in slot 2): card 2's content is not touched by card 1's saves */
    write_file(a, old, MCD_SIZE);
    write_file(at("stale/two.mcd"), other, MCD_SIZE);
    CHECK_EQ(link(at("stale/two.mcd"), tmp), 0);
    CHECK_EQ(open_card(0, a, 0), 0);
    CHECK_EQ(open_card(1, at("stale/two.mcd"), 0), 0);
    pc_cardhost_install();
    CHECK_EQ(format("bu00:"), 1);
    CHECK(file_is(a, want) && file_is(at("stale/two.mcd"), other) && !exists(tmp));
    CHECK(stat(at("stale/two.mcd"), &st) == 0 && st.st_nlink == 1);
    fresh_model();

    /* a leftover of a kill (plain junk of the right size, or a short one) is replaced */
    write_file(a, old, MCD_SIZE);
    write_file(tmp, junk, 1000);
    CHECK_EQ(open_card(0, a, 0), 0);
    pc_cardhost_install();
    CHECK_EQ(format("bu00:"), 1);
    CHECK(file_is(a, want) && !exists(tmp));
    fresh_model();

    /* card 2 cannot be card 1's temporary: its content is never read as the temporary and never lost by opening */
    write_file(a, old, MCD_SIZE);
    write_file(tmp, other, MCD_SIZE);
    CHECK_EQ(open_card(0, a, 0), 0);
    CHECK_EQ(open_card(1, tmp, 0), -1);
    CHECK(file_is(tmp, other) && !pc_cardhost_is_open(1));
    fresh_model();
}

/* ---- a name of one card on the way to the other's; the pinned directories; every check again under the locks ------------------------------ */

static int count_entries(const char *dir) {
    DIR *d = opendir(dir);
    struct dirent *e;
    int n = 0;

    while (d != NULL && (e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") != 0 && strcmp(e->d_name, "..") != 0) {
            n++;
        }
    }
    if (d != NULL) {
        closedir(d);
    }
    return n;
}

/* a card 1 file whose reserved name (image, temporary, lock) is a directory of card 2's names, and the other way round, in both slot orders:
 * refused in the read-only plan, before any directory or lock is made */
static void test_names_on_the_way(void) {
    static const char *const sfx[] = {"", ".tmp", ".lock"};
    char under[PATH_MAX];
    const char *a = at("way/card.mcd");
    int i, first, slot;

    for (i = 0; i < 3; i++) {
        snprintf(under, sizeof(under), "%s%s/other.mcd", a, sfx[i]);
        for (first = 0; first < 2; first++) {
            for (slot = 0; slot < 2; slot++) {
                const char *p1 = first == 0 ? a : under, *p2 = first == 0 ? under : a;

                clean("way");
                fresh_model();
                CHECK_EQ(pc_cardhost_plan((uint32_t)slot, p1, 0, err, sizeof(err)), 0);
                CHECK_EQ(pc_cardhost_plan((uint32_t)(1 - slot), p2, 0, err, sizeof(err)), -1);
                CHECK(HAS(err, "directory on the way") && HAS(err, "card.mcd"));
                CHECK_EQ(count_entries(at("way")), 0);              /* no directory, no lock, no file */
                CHECK(!pc_cardhost_is_open(0) && !pc_cardhost_is_open(1));
                fresh_model();
                CHECK_EQ(count_entries(at("way")), 0);
            }
        }
    }
    /* a name that only starts like another's is not on the way ("a.mcd.tmp2/x" against "a.mcd.tmp") */
    clean("way");
    fresh_model();
    snprintf(under, sizeof(under), "%s.tmp2/other.mcd", a);
    CHECK_EQ(pc_cardhost_plan(0, a, 0, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_plan(1, under, 0, err, sizeof(err)), 0);
    CHECK_EQ(count_entries(at("way")), 0);
    fresh_model();
}

static const char *swap_point, *swap_from, *swap_to, *swap_target;
static int swap_done;

/* at the commit's point `swap_point`: the directory `swap_from` is moved to `swap_to` and a symbolic link to `swap_target` takes its name */
static void swap_hook(const char *point) {
    if (!swap_done && strcmp(point, swap_point) == 0) {
        swap_done = 1;
        CHECK_EQ(rename(swap_from, swap_to), 0);
        CHECK_EQ(symlink(swap_target, swap_from), 0);
    }
}

static void arm_swap(const char *point, const char *from, const char *to, const char *target) {
    swap_point = point;
    swap_from = from;
    swap_to = to;
    swap_target = target;
    swap_done = 0;
    pc_cardhost_set_point_hook(swap_hook);
}

/* the card's directory is pinned at the plan: a change of a directory's name later cannot send a write to another card's file */
static void test_pinned_directories(void) {
    static uint8_t other[MCD_SIZE], blank[MCD_SIZE], old[MCD_SIZE], want[MCD_SIZE];
    PcOutName names[PC_CARDHOST_NAMES];
    const char *left = at("pin/left"), *right = at("pin/right"), *moved = at("pin/left.old");

    pattern(other, 9, MCD_SIZE);
    mcd_make_fresh(blank);
    populated(old);
    memcpy(want, old, MCD_SIZE);
    mcd_format(want);

    /* card 1 missing at left/a.mcd, card 2 existing at right/a.mcd.tmp (card 1's temporary name, were left right); between the plan and the
     * commit `left` is replaced by a symbolic link to `right`: refused, and card 2 is as it was */
    clean("pin");
    make_dirs(left);
    make_dirs(right);
    write_file(at("pin/right/a.mcd.tmp"), other, MCD_SIZE);
    fresh_model();
    CHECK_EQ(pc_cardhost_plan(0, at("pin/left/a.mcd"), 0, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_plan(1, at("pin/right/a.mcd.tmp"), 0, err, sizeof(err)), 0);
    CHECK_EQ(rmdir(left), 0);
    CHECK_EQ(symlink(right, left), 0);
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), -1);
    CHECK(HAS(err, "changed while the program started") && HAS(err, "a.mcd"));
    CHECK(file_is(at("pin/right/a.mcd.tmp"), other) && count_entries(right) == 1);
    CHECK(!pc_cardhost_is_open(0) && !pc_cardhost_is_open(1) && pc_card_model()->slot[0].img == NULL);
    fresh_model();

    /* the same with the directory moved away and a link in its place: also refused */
    clean("pin");
    make_dirs(left);
    make_dirs(right);
    write_file(at("pin/right/a.mcd.tmp"), other, MCD_SIZE);
    CHECK_EQ(pc_cardhost_plan(0, at("pin/left/a.mcd"), 0, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_plan(1, at("pin/right/a.mcd.tmp"), 0, err, sizeof(err)), 0);
    CHECK_EQ(rename(left, moved), 0);
    CHECK_EQ(symlink(right, left), 0);
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), -1);
    CHECK(HAS(err, "changed while the program started"));
    CHECK(file_is(at("pin/right/a.mcd.tmp"), other) && count_entries(right) == 1 && count_entries(moved) == 0);
    fresh_model();

    /* the change comes after the directories were found unchanged (the point "revalidated"): everything is still done through the pinned
     * directory, which is now `left.old`; the missing card is made there, nothing is made in `right` */
    clean("pin");
    make_dirs(left);
    make_dirs(right);
    write_file(at("pin/right/a.mcd.tmp"), other, MCD_SIZE);
    CHECK_EQ(pc_cardhost_plan(0, at("pin/left/a.mcd"), 0, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_plan(1, at("pin/right/a.mcd.tmp"), 0, err, sizeof(err)), 0);
    arm_swap("revalidated", left, moved, right);
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), 0);
    CHECK(swap_done && file_is(at("pin/left.old/a.mcd"), blank) && exists(at("pin/left.old/a.mcd.lock")));
    CHECK(file_is(at("pin/right/a.mcd.tmp"), other) && !exists(at("pin/right/a.mcd")) && count_entries(right) == 2);
    /* the reservations follow the pinned directory (where it is now) as well as the planned name */
    CHECK_EQ(pc_cardhost_reserved(names, PC_CARDHOST_NAMES), 6);
    CHECK(strcmp(names[0].path, at("pin/left/a.mcd")) == 0 && strcmp(names[0].real, at("pin/left.old/a.mcd")) == 0);
    CHECK(strcmp(names[1].real, at("pin/left.old/a.mcd.tmp")) == 0 && strcmp(names[2].real, at("pin/left.old/a.mcd.lock")) == 0);
    fresh_model();

    /* directories still to be made are made below the pinned ancestor, not below whatever its name leads to now */
    clean("pin");
    make_dirs(left);
    make_dirs(right);
    CHECK_EQ(pc_cardhost_plan(0, at("pin/left/sub/deep/a.mcd"), 0, err, sizeof(err)), 0);
    arm_swap("revalidated", left, moved, right);
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), 0);
    CHECK(swap_done && file_is(at("pin/left.old/sub/deep/a.mcd"), blank) && count_entries(right) == 0);
    fresh_model();

    /* a write-back of an existing card goes through the pinned directory: its temporary name is unlinked and renamed there, and card 2's file
     * (named like the temporary file of the card, were the directories one) is never touched */
    clean("pin");
    make_dirs(left);
    make_dirs(right);
    write_file(at("pin/left/a.mcd"), old, MCD_SIZE);
    write_file(at("pin/right/a.mcd.tmp"), other, MCD_SIZE);
    CHECK_EQ(pc_cardhost_plan(0, at("pin/left/a.mcd"), 0, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_plan(1, at("pin/right/a.mcd.tmp"), 0, err, sizeof(err)), 0);
    arm_swap("revalidated", left, moved, right);
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), 0);
    pc_cardhost_set_point_hook(NULL);
    pc_cardhost_install();
    CHECK_EQ(format("bu00:"), 1);
    CHECK(file_is(at("pin/left.old/a.mcd"), want) && !exists(at("pin/left.old/a.mcd.tmp")));
    CHECK(file_is(at("pin/right/a.mcd.tmp"), other) && !exists(at("pin/right/a.mcd")) && count_entries(right) == 2);
    fresh_model();
}


/* ---- the generator's card: pc_cardhost_plan_new (docs/pc-card-t9.md, "T9a"): a plain name in a directory reached from a root without a link ---- */

static const char *plant_point, *plant_target, *plant_at;
static int plant_hard, plant_done;

/* at the commit's point `plant_point`: a symbolic link (or a hard link) to `plant_target` appears at `plant_at` */
static void plant_hook(const char *point) {
    if (!plant_done && strcmp(point, plant_point) == 0) {
        plant_done = 1;
        CHECK_EQ(plant_hard ? link(plant_target, plant_at) : symlink(plant_target, plant_at), 0);
    }
}

static void arm_plant(const char *point, const char *target, const char *where, int hard) {
    plant_point = point;
    plant_target = target;
    plant_at = where;
    plant_hard = hard;
    plant_done = 0;
    pc_cardhost_set_point_hook(plant_hook);
}

#define GEN_SUB "build/pc/cards"

static void test_plan_new(void) {
    static uint8_t blank[MCD_SIZE], victim[MCD_SIZE], want[MCD_SIZE], buf[MCD_SIZE];
    const char *root = at("gen/root"), *out = at("gen/outside"), *vic = at("gen/outside/victim.mcd");
    const char *names[] = {"a/b.mcd", "../x.mcd", "..", ".", "", "x.mcd.tmp", "x.mcd.lock", "x.gme", "x.vmp", "x.psv", PC_OUT_TMP_PREFIX "abc",
                           "/tmp/x.mcd", "sub/"};
    const char *cards = at("gen/root/" GEN_SUB), *pc = at("gen/root/build/pc"), *build = at("gen/root/build");
    const char *card = at("gen/root/" GEN_SUB "/n.mcd"), *lock = at("gen/root/" GEN_SUB "/n.mcd.lock"), *tmp = at("gen/root/" GEN_SUB "/n.mcd.tmp");
    size_t i;

    mcd_make_fresh(blank);
    pattern(victim, 5, MCD_SIZE);
    memcpy(want, blank, MCD_SIZE);
    mcd_format(want);
#define GEN_RESET()                                                                                                       \
    do {                                                                                                                  \
        clean("gen");                                                                                                     \
        make_dirs(root);                                                                                                  \
        make_dirs(out);                                                                                                   \
        write_file(vic, victim, MCD_SIZE);                                                                                \
        fresh_model();                                                                                                    \
    } while (0)

    /* the happy path from a root with nothing in it: planning looks only, the commit makes the three directories through the descriptor, the
     * lock and the blank card; a write-back later goes through the pinned directory */
    GEN_RESET();
    CHECK_EQ(pc_cardhost_plan_new(0, root, GEN_SUB, "n.mcd", err, sizeof(err)), 0);
    CHECK_EQ(count_entries(root), 0);
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), 0);
    CHECK(file_is(card, blank) && exists(lock) && !exists(tmp) && pc_cardhost_is_open(0) && !pc_cardhost_is_scratch(0));
    pc_cardhost_install();
    CHECK_EQ(format("bu00:"), 1);
    CHECK(file_is(card, want) && !exists(tmp));
    fresh_model();

    /* the file name is one plain name */
    GEN_RESET();
    for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        CHECK_EQ(pc_cardhost_plan_new(0, root, GEN_SUB, names[i], err, sizeof(err)), -1);
        CHECK(!pc_cardhost_is_open(0));
    }
    CHECK_EQ(count_entries(root), 0);
    CHECK_EQ(pc_cardhost_plan_new(0, root, GEN_SUB, "n.mcd", err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_plan_new(0, root, GEN_SUB, "m.mcd", err, sizeof(err)), -1);           /* the slot is taken */
    fresh_model();

    /* a name that exists: a plain file, a link to a file outside, a dangling link, a hard link to a file outside: refused at the plan, and
     * nothing is made, changed or opened */
    for (i = 0; i < 4; i++) {
        GEN_RESET();
        make_dirs(cards);
        if (i == 0) {
            write_file(card, blank, MCD_SIZE);
        } else if (i == 1) {
            CHECK_EQ(symlink(vic, card), 0);
        } else if (i == 2) {
            CHECK_EQ(symlink(at("gen/outside/nothing.mcd"), card), 0);
        } else {
            CHECK_EQ(link(vic, card), 0);
        }
        CHECK_EQ(pc_cardhost_plan_new(0, root, GEN_SUB, "n.mcd", err, sizeof(err)), -1);
        CHECK(HAS(err, "exists already"));
        CHECK(!exists(lock) && !exists(tmp) && file_is(vic, victim) && !exists(at("gen/outside/nothing.mcd")) && count_entries(out) == 1);
        CHECK(!pc_cardhost_is_open(0));
    }
    fresh_model();

    /* a link, or a file, on the way: build, build/pc or build/pc/cards; nothing outside is created or changed, nothing inside either */
    for (i = 0; i < 4; i++) {
        const char *link_at = i == 0 ? build : i == 1 ? pc : cards;

        GEN_RESET();
        if (i == 3) {
            make_dirs(pc);
            write_file(cards, victim, 16);                                    /* cards is a plain file */
        } else {
            make_dirs(i == 0 ? root : i == 1 ? build : pc);
            CHECK_EQ(symlink(out, link_at), 0);
        }
        CHECK_EQ(pc_cardhost_plan_new(0, root, GEN_SUB, "n.mcd", err, sizeof(err)), -1);
        CHECK(HAS(err, "not a plain directory"));
        CHECK(file_is(vic, victim) && count_entries(out) == 1 && !pc_cardhost_is_open(0));
        CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), 0);                    /* nothing is planned: nothing to do, nothing made */
        CHECK(file_is(vic, victim) && count_entries(out) == 1 && !exists(at("gen/outside/n.mcd")) && !exists(at("gen/outside/n.mcd.lock")));
        fresh_model();
    }

    /* a link appears at the card's name between the plan and the commit (every commit point): refused, the file it leads to is untouched */
    {
        const char *points[] = {"commit-start", "revalidated", "dirs-made", "locked", "creating"};

        for (i = 0; i < 10; i++) {
            int hard = (int)(i & 1);

            GEN_RESET();
            make_dirs(cards);
            CHECK_EQ(pc_cardhost_plan_new(0, root, GEN_SUB, "n.mcd", err, sizeof(err)), 0);
            arm_plant(points[i >> 1], vic, card, hard);
            CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), -1);
            CHECK(plant_done);
            CHECK(file_is(vic, victim) && count_entries(out) == 1 && !pc_cardhost_is_open(0));
            if (hard) {
                struct stat st;

                CHECK(stat(vic, &st) == 0 && st.st_nlink == 2);                /* still the one planted link, nothing else */
            }
            fresh_model();
        }
    }

    /* the same with a dangling symbolic link at the card's name, at the point after the last look (only the exclusive, no-follow create is left
     * to refuse it): the file it names outside is not made */
    for (i = 0; i < 5; i++) {
        GEN_RESET();
        make_dirs(cards);
        CHECK_EQ(pc_cardhost_plan_new(0, root, GEN_SUB, "n.mcd", err, sizeof(err)), 0);
        arm_plant(i == 4 ? "creating" : i == 3 ? "locked" : i == 2 ? "dirs-made" : i == 1 ? "revalidated" : "commit-start", at("gen/outside/nothing.mcd"), card, 0);
        CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), -1);
        CHECK(plant_done && !exists(at("gen/outside/nothing.mcd")) && file_is(vic, victim) && count_entries(out) == 1 && !pc_cardhost_is_open(0));
        fresh_model();
    }

    /* a link to a file outside at the lock's name (a symbolic one, a hard one, a dangling one): refused, the file is not locked, opened for
     * writing, changed or made */
    for (i = 0; i < 3; i++) {
        GEN_RESET();
        make_dirs(cards);
        CHECK_EQ(pc_cardhost_plan_new(0, root, GEN_SUB, "n.mcd", err, sizeof(err)), 0);
        arm_plant("commit-start", i == 2 ? at("gen/outside/nothing.mcd") : vic, lock, (int)(i == 1));
        CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), -1);
        CHECK(plant_done && HAS(err, "lock") && !exists(card) && !exists(at("gen/outside/nothing.mcd")));
        CHECK(file_is(vic, victim) && count_entries(out) == 1);
        fresh_model();
    }

    /* a link at the temporary name: the write-back unlinks the name and makes its own file; the file the link led to is untouched */
    GEN_RESET();
    CHECK_EQ(pc_cardhost_plan_new(0, root, GEN_SUB, "n.mcd", err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), 0);
    CHECK_EQ(symlink(vic, tmp), 0);
    pc_cardhost_install();
    CHECK_EQ(format("bu00:"), 1);
    CHECK(file_is(card, want) && !exists(tmp) && file_is(vic, victim) && count_entries(out) == 1);
    fresh_model();

    /* the directory is replaced by a link after the plan: the card is made in the directory that was opened (moved away, now cards.old),
     * and nothing at all in the one the link leads to */
    for (i = 0; i < 2; i++) {
        const char *old = i == 0 ? at("gen/root/build/pc/cards.old") : at("gen/root/build/pc.old");

        GEN_RESET();
        make_dirs(i == 0 ? cards : pc);                                      /* i == 1: cards itself is still to be made below build/pc */
        CHECK_EQ(pc_cardhost_plan_new(0, root, GEN_SUB, "n.mcd", err, sizeof(err)), 0);
        arm_swap("revalidated", i == 0 ? cards : pc, old, out);
        CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), 0);
        CHECK(swap_done);
        CHECK(file_is(vic, victim) && count_entries(out) == 1);
        if (i == 0) {
            CHECK(file_is(at("gen/root/build/pc/cards.old/n.mcd"), blank) && exists(at("gen/root/build/pc/cards.old/n.mcd.lock")));
        } else {
            CHECK(file_is(at("gen/root/build/pc.old/cards/n.mcd"), blank));
        }
        pc_cardhost_set_point_hook(NULL);
        pc_cardhost_install();
        CHECK_EQ(format("bu00:"), 1);
        CHECK(read_file(i == 0 ? at("gen/root/build/pc/cards.old/n.mcd") : at("gen/root/build/pc.old/cards/n.mcd"), buf, MCD_SIZE) == 0 &&
              memcmp(buf, want, MCD_SIZE) == 0 && file_is(vic, victim) && count_entries(out) == 1);
        fresh_model();
    }

    /* the card is not found where a second card of this process (an ordinary one) names the same file: the names are reserved */
    GEN_RESET();
    make_dirs(cards);
    CHECK_EQ(pc_cardhost_plan_new(0, root, GEN_SUB, "n.mcd", err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_plan(1, card, 0, err, sizeof(err)), -1);
    CHECK(HAS(err, "same card file"));
    fresh_model();
#undef GEN_RESET
}

static const char *locked_path;
static int locked_mode;                 /* 0: make a directory of the path, else chmod it to this mode */

/* when the commit has taken every lock: the second card's temporary name becomes a directory, or its directory stops being writable */
static void locked_hook(const char *point) {
    if (strcmp(point, "locked") == 0 && locked_path != NULL) {
        if (locked_mode == 0) {
            make_dirs(locked_path);
        } else {
            CHECK_EQ(chmod(locked_path, (mode_t)locked_mode), 0);
        }
        locked_path = NULL;
    }
}

/* a directory or a lock that stops the second card appears between the plan and the commit: no card file is created, the first card's included */
static void test_commit_checks_every_card(void) {
    const char *a = at("again/a.mcd"), *b = at("again/b.mcd");

    clean("again");
    fresh_model();
    CHECK_EQ(pc_cardhost_plan(0, a, 0, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_plan(1, b, 0, err, sizeof(err)), 0);
    make_dirs(at("again/b.mcd.tmp"));                    /* the temporary file of card 2 becomes a directory */
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), -1);
    CHECK(HAS(err, "is a directory") && HAS(err, "b.mcd"));
    CHECK(!exists(a) && !exists(b) && !pc_cardhost_is_open(0) && !pc_cardhost_is_open(1));
    fresh_model();
    /* ... and the first card's */
    clean("again");
    CHECK_EQ(pc_cardhost_plan(0, a, 0, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_plan(1, b, 0, err, sizeof(err)), 0);
    make_dirs(at("again/a.mcd.tmp"));
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), -1);
    CHECK(HAS(err, "is a directory") && HAS(err, "a.mcd") && !exists(a) && !exists(b));
    fresh_model();
    /* the second card's directory stops being writable */
    if (geteuid() != 0) {
        clean("again");
        make_dirs(at("again/d1"));
        make_dirs(at("again/d2"));
        CHECK_EQ(pc_cardhost_plan(0, at("again/d1/a.mcd"), 0, err, sizeof(err)), 0);
        CHECK_EQ(pc_cardhost_plan(1, at("again/d2/b.mcd"), 0, err, sizeof(err)), 0);
        CHECK_EQ(chmod(at("again/d2"), 0555), 0);
        CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), -1);
        CHECK(HAS(err, "b.mcd") && HAS(err, "--card2-scratch"));     /* (the lock file of card 2 cannot be made: the second look is not reached) */
        CHECK(!exists(at("again/d1/a.mcd")) && !exists(at("again/d2/b.mcd")));
        CHECK_EQ(chmod(at("again/d2"), 0755), 0);
        fresh_model();
    }
    /* the same after the locks are taken (the second look under the locks is what finds it) */
    clean("again");
    CHECK_EQ(pc_cardhost_plan(0, a, 0, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_plan(1, b, 0, err, sizeof(err)), 0);
    locked_path = at("again/b.mcd.tmp");
    locked_mode = 0;
    pc_cardhost_set_point_hook(locked_hook);
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), -1);
    CHECK(locked_path == NULL && HAS(err, "is a directory") && HAS(err, "b.mcd") && !exists(a) && !exists(b));
    pc_cardhost_set_point_hook(NULL);
    fresh_model();
    if (geteuid() != 0) {
        clean("again");
        make_dirs(at("again/d1"));
        make_dirs(at("again/d2"));
        CHECK_EQ(pc_cardhost_plan(0, at("again/d1/a.mcd"), 0, err, sizeof(err)), 0);
        CHECK_EQ(pc_cardhost_plan(1, at("again/d2/b.mcd"), 0, err, sizeof(err)), 0);
        locked_path = at("again/d2");
        locked_mode = 0555;
        pc_cardhost_set_point_hook(locked_hook);
        CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), -1);
        CHECK(locked_path == NULL && HAS(err, "not writable") && HAS(err, "--card2-scratch"));
        CHECK(!exists(at("again/d1/a.mcd")) && !exists(at("again/d2/b.mcd")));
        pc_cardhost_set_point_hook(NULL);
        CHECK_EQ(chmod(at("again/d2"), 0755), 0);
        fresh_model();
    }
    /* the second card's lock name becomes something that is not a plain file (a directory) */
    clean("again");
    CHECK_EQ(pc_cardhost_plan(0, a, 0, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_plan(1, b, 0, err, sizeof(err)), 0);
    make_dirs(at("again/b.mcd.lock"));
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), -1);
    CHECK(!exists(a) && !exists(b));
    fresh_model();
}

/* ---- signals at the points of a call ------------------------------------------------------------------------------------------------------- */

static const char *sig_point;
static int sig_step = -1;

static void sig_point_hook(const char *point) {
    if (sig_point != NULL && strcmp(point, sig_point) == 0) {
        sig_point = NULL;
        raise(SIGTERM);
    }
}

static void sig_step_hook(int s) {
    if (s == sig_step) {
        sig_step = -1;
        raise(SIGTERM);
    }
}

/* arg: {point name or NULL, step or -1}; the child formats the card, with a SIGTERM raised at that point of the call's end or step of its write-back */
typedef struct {
    const char *point;
    int step;
} SigCase;

static int child_signal_at(void *arg) {
    const SigCase *c = arg;

    default_signals();
    alarm(20);
    fresh_model();
    if (open_card(0, g_card, 0) != 0) {
        return 3;
    }
    pc_cardhost_install();
    sig_point = c->point;
    sig_step = c->step;
    pc_cardhost_set_point_hook(sig_point_hook);
    pc_cardhost_set_step_hook(sig_step_hook);
    format("bu00:");
    return 5;                                                          /* not reached: the end of the call handles the signal */
}

/* a failed write-back first (the directory is read-only for the call), the directory back, then a flush with the signal in it */
static int child_signal_in_flush(void *arg) {
    (void)arg;
    default_signals();
    alarm(20);
    fresh_model();
    if (open_card(0, g_card, 0) != 0) {
        return 3;
    }
    pc_cardhost_install();
    dirty_the_card(at("sigpt/dir"));
    sig_point = "flush";
    pc_cardhost_set_point_hook(sig_point_hook);
    pc_cardhost_flush();
    return 5;
}

/* the directory stays unwritable: the handler's own write-back fails; it must neither hang nor leave the process alive */
static int child_signal_failing_flush(void *arg) {
    (void)arg;
    default_signals();
    alarm(20);
    fresh_model();
    if (open_card(0, g_card, 0) != 0) {
        return 3;
    }
    pc_cardhost_install();
    if (chmod(at("sigpt/dir"), 0555) != 0) {
        return 4;
    }
    format("bu00:");                                                   /* the call's write-back fails: dirty */
    if (!pc_cardhost_is_dirty(0)) {
        return 6;
    }
    raise(SIGTERM);                                                    /* the handler tries to write: fails */
    return 5;
}

static void test_signal_points(void) {
    static uint8_t old[MCD_SIZE], want[MCD_SIZE];
    static const char *const points[] = {"call-end", "poll-generation", "polled"};
    char out[2048];
    SigCase c;
    int status = 0, s;
    size_t i;

    if (geteuid() == 0) {
        return;
    }
    populated(old);
    memcpy(want, old, MCD_SIZE);
    mcd_format(want);
    clean("sigpt");
    make_dirs(at("sigpt/dir"));
    snprintf(g_card, sizeof(g_card), "%s", at("sigpt/dir/card.mcd"));

    /* a SIGTERM at the end hook of a call (before the poll), between the poll's two updates and between the poll and the write-back: the
     * call's change is saved, then the process dies of the signal */
    for (i = 0; i < 3; i++) {
        write_file(g_card, old, MCD_SIZE);
        c.point = points[i];
        c.step = -1;
        run_child(child_signal_at, &c, out, sizeof(out), &status);
        CHECK_SIGNALED(status, SIGTERM);
        CHECK(file_is(g_card, want));
        CHECK(!exists(at("sigpt/dir/card.mcd.tmp")));
    }
    /* ... at every step of the write-back: the write-back is finished first */
    for (s = 0; s < PC_CARDHOST_STEPS; s++) {
        write_file(g_card, old, MCD_SIZE);
        c.point = NULL;
        c.step = s;
        run_child(child_signal_at, &c, out, sizeof(out), &status);
        CHECK_SIGNALED(status, SIGTERM);
        CHECK(file_is(g_card, want));
        CHECK(!exists(at("sigpt/dir/card.mcd.tmp")));
    }
    /* ... in a flush of normal control flow */
    write_file(g_card, old, MCD_SIZE);
    run_child(child_signal_in_flush, NULL, out, sizeof(out), &status);
    CHECK_SIGNALED(status, SIGTERM);
    CHECK(file_is(g_card, want));
    /* a handler whose write-back fails: no strerror (the replacement above ends the process with 99), no hang, the signal's death, the old file */
    write_file(g_card, old, MCD_SIZE);
    run_child(child_signal_failing_flush, NULL, out, sizeof(out), &status);
    CHECK_SIGNALED(status, SIGTERM);
    CHECK(HAS(out, "could not be saved while the program was ended by a signal") && !HAS(out, "from the signal handler"));
    CHECK_EQ(chmod(at("sigpt/dir"), 0755), 0);
    CHECK(file_is(g_card, old) && !exists(at("sigpt/dir/card.mcd.tmp")));
    fresh_model();
}

/* ---- the deliberate aborts of the closure's stubs -------------------------------------------------------------------------------------------- */

static int child_missing(void *arg) {
    int lib = *(int *)arg;

    alarm(20);
    fresh_model();
    if (open_card(0, g_card, 0) != 0) {
        return 3;
    }
    pc_cardhost_install();
    dirty_the_card(at("stub/dir"));                                    /* the call's own write-back fails: dirty, said once */
    if (lib == 1) {
        (void)chmod(at("stub/dir"), 0555);                             /* ... and keeps failing up to the abort */
    }
    if (lib == 0) {
        pc_missing_func(0);
    } else {
        pc_missing_lib(0);
    }
    return 5;
}

static int child_missing_scratch(void *arg) {
    (void)arg;
    alarm(20);
    fresh_model();
    if (open_card(0, g_card, 1) != 0) {
        return 3;
    }
    pc_cardhost_install();
    format("bu00:");                                                   /* changed, discarded */
    pc_missing_lib(0);
    return 5;
}

static void test_missing_stub_path(void) {
    static uint8_t old[MCD_SIZE], want[MCD_SIZE];
    char out[4096];
    const char *notice;
    int status = 0, which;

    if (geteuid() == 0) {
        return;
    }
    populated(old);
    memcpy(want, old, MCD_SIZE);
    mcd_format(want);
    clean("stub");
    make_dirs(at("stub/dir"));
    snprintf(g_card, sizeof(g_card), "%s", at("stub/dir/card.mcd"));

    /* a card that could not be saved earlier is written by the retry before the abort of a missing game function; the stop line follows */
    write_file(g_card, old, MCD_SIZE);
    which = 0;
    run_child(child_missing, &which, out, sizeof(out), &status);
    CHECK_SIGNALED(status, SIGABRT);
    CHECK(file_is(g_card, want) && !exists(at("stub/dir/card.mcd.tmp")));
    CHECK(HAS(out, "card 1: NOT SAVED") && HAS(out, "pc_missing_func: test_missing_func (0x00012345, 64 bytes asm)"));
    CHECK(!HAS(out, "the last changes are NOT saved"));
    /* ... and one that still cannot be saved says so, before the stop line (the runner's classification wants nothing after it) */
    write_file(g_card, old, MCD_SIZE);
    which = 1;
    run_child(child_missing, &which, out, sizeof(out), &status);
    CHECK_SIGNALED(status, SIGABRT);
    CHECK_EQ(chmod(at("stub/dir"), 0755), 0);
    CHECK(file_is(g_card, old));
    notice = strstr(out, "the last changes are NOT saved");
    CHECK(notice != NULL && strstr(out, "pc_missing_lib: test_missing_lib") != NULL && notice < strstr(out, "pc_missing_lib: test_missing_lib"));
    /* a scratch card's discarded changes are reported the same way */
    write_file(g_card, old, MCD_SIZE);
    run_child(child_missing_scratch, NULL, out, sizeof(out), &status);
    CHECK_SIGNALED(status, SIGABRT);
    notice = strstr(out, "was a scratch card: 1 card call(s) changed it");
    CHECK(notice != NULL && strstr(out, "pc_missing_lib: test_missing_lib") != NULL && notice < strstr(out, "pc_missing_lib: test_missing_lib"));
    CHECK(file_is(g_card, old));
    fresh_model();
}

/* ---- all of it ------------------------------------------------------------------------------------------------------------------------ */

static void test_player_import(void);
static void test_card_look(void);
void card_host_tests(int *checks_out, int *failures_out) {
    make_dirs(WORK);
    CHECK(strncmp(at("x"), PC_REPO_ROOT "/build/", sizeof(PC_REPO_ROOT "/build/") - 1) == 0);
    test_default_path();
    test_create_and_load();
    test_refusals();
    test_read_only();
    test_scratch();
    test_scratch_notice();
    test_lock();
    test_write_back();
    test_failed_write_back();
    test_exit_and_signals();
    test_plan_and_commit();
    test_card_names_overlap();
    test_stale_temporary();
    test_names_on_the_way();
    test_pinned_directories();
    test_plan_new();
    test_commit_checks_every_card();
    test_signal_points();
    test_missing_stub_path();
    test_kill_during_write_back();
    test_player_import();
    test_card_look();
    fresh_model();
    pc_card_reset();                    /* no card, no hooks, the default sink: nothing of this part is left behind */
    if (failures == 0) {
        rm_tree(WORK);                  /* a failed run keeps its files for a look */
    }
    *checks_out += checks;
    *failures_out += failures;
}

static uint32_t card_hash(const uint8_t *img) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < MCD_SIZE; i++) h = (h ^ img[i]) * 16777619u;
    return h;
}

/* Limit only the child. Force the second half of the temporary file to
 * fail, or kill the writer between halves, without filling a real disk. */
static int interrupted_import(void *arg) {
    struct rlimit limit;
    fresh_model();
    if (pc_cardhost_plan_player(0, arg, 0, err, sizeof(err))) return 2;
    if (kill_flush) {
        flushes_seen = 0;
        kill_step = 1;
        pc_cardhost_set_step_hook(kill_hook);
    } else {
        if (getrlimit(RLIMIT_FSIZE, &limit)) return 3;
        limit.rlim_cur = MCD_SIZE / 2;
        signal(SIGXFSZ, SIG_IGN);
        if (setrlimit(RLIMIT_FSIZE, &limit)) return 4;
    }
    return pc_cardhost_commit(err, sizeof(err)) == -1 && HAS(err, "cannot create") ? 0 : 5;
}

static uint64_t elapsed;
static uint64_t virtual_ms(void) { return elapsed; }

static uint32_t timer_run(int enabled) {
    Card20Extra snapshot;
    char line[32];
    elapsed = 5000;
    pc_timer_init(enabled ? virtual_ms : NULL);
    pc_hook_timer_start(0);
    elapsed += 2000;
    /* START is ordinary elapsed time, with no hook on entry or exit. */
    elapsed += 3456;
    pc_hook_timer_loading(1);
    elapsed += 500;
    pc_hook_timer_file(1);
    pc_hook_timer_loading(0);
    elapsed += 1100;
    pc_hook_timer_file(0);
    elapsed += 100;
    CHECK(pc_timer_read().milliseconds == (enabled ? 5556u : 0u));
    CHECK(pc_timer_save(&snapshot) == enabled);
    elapsed += 888;
    pc_hook_timer_quit();
    CHECK(pc_timer_read().milliseconds == (enabled ? 5556u : 0u));
    pc_hook_timer_start(0);
    elapsed += 360062999;
    pc_hook_clear_time_screen();
    elapsed += 10000;
    pc_hook_clear_time_screen();
    snapshot = pc_timer_read();
    CHECK(snapshot.milliseconds == (enabled ? 360062999u : 0u));
    pc_timer_format(line, sizeof(line), snapshot);
    CHECK(!strcmp(line, enabled ? "100:01:02" : "00:00:00"));
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < PS1_RAM_SIZE; i++) hash = (hash ^ ps1ram[i]) * 16777619u;
    return hash;
}

static void test_player_import(void) {
    static uint8_t original[MCD_SIZE], disk[MCD_SIZE], data[CARD20_IMAGE];
    const char *src = at("import/card.mcd"), *dst = at("import/card-2.0.mcd");
    Card20Extra extra;
    uint32_t first = 0;
    int status, fd;
    char out[1024];

    uint32_t control = timer_run(0);
    CHECK(timer_run(1) == control);
    pc_timer_init(NULL);
    fresh_model();
    clean("import");
    CHECK_EQ(pc_cardhost_plan_player(0, dst, 0, err, sizeof(err)), -1);
    CHECK(HAS(err, dst));
    CHECK_EQ(pc_cardhost_plan_player(0, "card-2.0", 0, err, sizeof(err)), -1);
    CHECK(HAS(err, "card-2.0"));
    populated(original);
    CHECK_EQ(mcd_create(original, "BASLUS-00603-DASH04", 1, &first), MCD_OK);
    uint8_t *block = original + first * MCD_BLOCK;
    block[0x180] = 45;
    block[CARD20_IMAGE - 1] = 12;
    uint32_t before = card_hash(original);
    write_file(src, original, 27);
    CHECK_EQ(pc_cardhost_plan_player(0, src, 0, err, sizeof(err)), -1);
    CHECK(!exists(dst) && HAS(err, "131072"));
    write_file(src, original, MCD_SIZE);
    fd = open(at("import/card.mcd.lock"), O_CREAT | O_RDWR, 0644);
    CHECK(fd >= 0 && !flock(fd, LOCK_EX));
    CHECK_EQ(pc_cardhost_plan_player(0, src, 0, err, sizeof(err)), -1);
    CHECK(!exists(dst) && HAS(err, "in use"));
    close(fd);
    CHECK_EQ(unlink(at("import/card.mcd.lock")), 0);
    CHECK_EQ(chmod(src, 0444), 0);
    if (geteuid()) {
        CHECK_EQ(chmod(at("import"), 0555), 0);
        CHECK_EQ(pc_cardhost_plan_player(0, src, 0, err, sizeof(err)), -1);
        CHECK(!exists(dst) && HAS(err, "not writable"));
        CHECK_EQ(chmod(at("import"), 0755), 0);
    }
    kill_flush = 0;
    run_child(interrupted_import, (void *)src, out, sizeof(out), &status);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0 && !exists(dst));
    kill_flush = 1;
    run_child(interrupted_import, (void *)src, out, sizeof(out), &status);
    CHECK_SIGNALED(status, SIGKILL);
    CHECK(!exists(dst) && file_is(src, original));
    CHECK_EQ(pc_cardhost_plan_player(0, src, 0, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), 0);
    CardModel *m = pc_card_model();
    uint8_t *img = m->slot[0].img;
    if (!img) return;
    uint8_t *save = img + first * MCD_BLOCK;
    CHECK(file_is(dst, img) && !memcmp(img, original, first * MCD_BLOCK + CARD20_IMAGE));
    CHECK(card20_read(save, &extra) && extra.flags == CARD20_IMPORTED && extra.milliseconds == 1500);
    save[20] ^= 1;
    CHECK(!card20_read(save, &extra) && !extra.flags);
    save[20] ^= 1;
    save[CARD20_IMAGE + 8] ^= 1;
    CHECK(!card20_read(save, &extra));
    save[CARD20_IMAGE + 8] ^= 1;
    CHECK_EQ(cm_import_save(m, 0, original, 4, 1, 0), MCD_OK);
    pc_cardhost_flush();
    CHECK(file_is(dst, img));
    McdEntry entry;
    CHECK_EQ(mcd_find(img, "BASLUS-00603-DASH01", &entry), MCD_OK);
    CHECK(!memcmp(img + entry.block * MCD_BLOCK, block, CARD20_IMAGE));
    CHECK_EQ(cm_import_save(m, 0, original, 2, 1, 1), MCD_E_NOTFOUND);
    CHECK_EQ(cm_import_save(m, 0, original, 4, 1, 0), MCD_E_EXISTS);
    CHECK(file_is(dst, img));
    CHECK_EQ(cm_import_save(m, 0, original, 4, 1, 1), MCD_OK);
    CHECK_EQ(cm_import_save(m, 0, original, 4, 5, 1), MCD_E_ARG);
    cm_bu_init(m);
    fd = cm_open(m, "bu00:BASLUS-00603-DASH04", 2);
    CHECK(fd >= 0);
    pattern(data, 19, sizeof(data));
    CHECK_EQ(cm_close(m, fd), fd);
    fd = cm_open(m, "bu00:BASLUS-00603-DASH03", (1u << 16) | 0x200);
    CHECK(fd >= 0);
    CHECK_EQ(cm_write(m, fd, data, CARD20_IMAGE), CARD20_IMAGE);
    CHECK_EQ(mcd_find(img, "BASLUS-00603-DASH03", &entry), MCD_OK);
    CHECK(!card20_read(img + entry.block * MCD_BLOCK, &extra));
    CHECK_EQ(cm_close(m, fd), fd);
    pc_timer_init(virtual_ms);
    pc_timer_stage(block, NULL);
    pc_hook_timer_start(1);
    CHECK(pc_timer_read().milliseconds == 1500 && pc_timer_read().flags == CARD20_IMPORTED);
    elapsed += 321;
    fd = cm_open(m, "bu00:BASLUS-00603-DASH04", 1);
    CHECK_EQ(cm_read(m, fd, data, CARD20_IMAGE), CARD20_IMAGE);
    CHECK_EQ(cm_close(m, fd), fd);
    CHECK(pc_timer_read().milliseconds == 1821); /* still awaiting game validation */
    pc_hook_timer_start(1);
    CHECK(pc_timer_read().milliseconds == 1500);
    elapsed += 700;
    pattern(data, 19, sizeof(data));
    fd = cm_open(m, "bu00:BASLUS-00603-DASH04", 2);
    CHECK_EQ(cm_write(m, fd, data, CARD20_IMAGE), CARD20_IMAGE);
    CHECK_EQ(cm_close(m, fd), fd);
    pc_cardhost_flush();
    CHECK(!memcmp(save, data, CARD20_IMAGE) && file_is(dst, img));
    CHECK(card20_read(save, &extra) && extra.flags == CARD20_IMPORTED && extra.milliseconds == 2200);
    elapsed += 4000;
    pc_hook_timer_quit();
    CHECK(pc_timer_read().milliseconds == 2200);
    pc_hook_timer_start(0x80);
    elapsed += 1000;
    CHECK(pc_timer_read().milliseconds == 2200 && pc_timer_read().flags == CARD20_IMPORTED);
    pc_hook_timer_quit();
    CHECK(pc_timer_read().milliseconds == 2200 && pc_timer_read().flags == CARD20_IMPORTED);
    fd = cm_open(m, "bu00:BASLUS-00603-DASH04", 1);
    CHECK_EQ(cm_read(m, fd, data, CARD20_IMAGE), CARD20_IMAGE);
    CHECK_EQ(cm_close(m, fd), fd);
    pc_hook_timer_start(1);
    CHECK(pc_timer_read().milliseconds == 2200 && pc_timer_read().flags == CARD20_IMPORTED);
    pc_hook_timer_start(0);
    elapsed += 99;
    fd = cm_open(m, "bu00:BASLUS-00603-DASH04", 2);
    CHECK_EQ(cm_write(m, fd, data, CARD20_IMAGE), CARD20_IMAGE);
    CHECK_EQ(cm_close(m, fd), fd);
    CHECK(card20_read(save, &extra) && !extra.flags && extra.milliseconds == 99);
    pc_cardhost_flush();
    pc_timer_init(NULL);
    fresh_model();
    CHECK_EQ(pc_cardhost_plan_player(0, src, 0, err, sizeof(err)), 0);
    CHECK_EQ(pc_cardhost_commit(err, sizeof(err)), 0);
    CHECK(m->slot[0].img && !memcmp(m->slot[0].img + first * MCD_BLOCK, data, CARD20_IMAGE));
    CHECK(!exists(at("import/card.mcd.lock")) && !exists(at("import/card.mcd.tmp")));
    CHECK(read_file(src, disk, MCD_SIZE) == 0 && card_hash(disk) == before && file_is(src, original));
    fresh_model();
    mcd_make_fresh(disk);
    CHECK_EQ(mcd_create(disk, "FULL", MCD_DATA_BLOCKS, &first), MCD_OK);
    CHECK_EQ(card20_copy(original, 4, disk, 0, 0), MCD_E_FULL);
}

/* ---- the launcher's look at a card (card_look.h) against the host's own verdict ---------------------------------------------------------- */

/* what pc_cardhost_plan_player says of `path`, with nothing planned before or after */
static int host_takes(const char *path) {
    int rc;

    fresh_model();
    rc = pc_cardhost_plan_player(0, path, 0, err, sizeof(err));
    fresh_model();
    return rc == 0;
}

/* a formatted card with `us` saves of the US game and one file of the game one serial number on (which must not count) */
static void us_card(uint8_t *img, int us) {
    static const char *const names[] = {"BASLUS-00603-DASH00", "BASLUS-00603-DASH03", "BASLUS-00603-DASH04"};
    uint32_t first;

    populated(img);
    CHECK_EQ(mcd_create(img, "BASLUS-00604-DASH00", 1, &first), MCD_OK);
    for (int i = 0; i < us; i++) CHECK_EQ(mcd_create(img, names[i], 1, &first), MCD_OK);
}

/* One look and one plan of `path`: the kind is `kind`, the host agrees on whether the card can be used, and neither left, took or changed
 * a file (`entries` names in `dir`, `keep` still `bytes` of `n` bytes when not NULL). */
static void look_case(const char *what, const char *path, PcCardLookKind kind, const char *dir, const char *keep, const uint8_t *bytes,
                      size_t n) {
    static uint8_t got[MCD_SIZE + 2];
    PcCardLook look;
    int entries = count_entries(dir), takes;

    pc_card_look(path, &look);
    takes = host_takes(path);
    if (look.kind != kind || takes != !pc_card_look_refused(&look) || !look.text[0]) {
        fprintf(stderr, "pc-cardtest: look \"%s\": kind %d (expected %d), host %s: \"%s\" / \"%s\"\n", what, (int)look.kind, (int)kind,
                takes ? "takes it" : "refuses it", look.text, takes ? "" : err);
    }
    CHECK(look.kind == kind);
    CHECK(takes == !pc_card_look_refused(&look));
    CHECK(look.text[0] != 0 && strstr(look.text, WORK) == NULL);    /* a player's words, no path of ours */
    CHECK_EQ(count_entries(dir), entries);
    if (keep != NULL) {
        CHECK(file_size(keep) >= 0 && (size_t)file_size(keep) == n && read_file(keep, got, n) == 0 && memcmp(got, bytes, n) == 0);
    }
}

/* What the look's read hook does, once, to the file whose path ends in `look_hook_leaf`, at the moment between the look at its size and
 * its read: 1 one byte shorter (a short read), 2 a folder in its place (an open that works and a read that fails), 3 gone (no open). */
static const char *look_hook_leaf;
static int look_hook_what, look_hook_hits;

static void look_hook(const char *path) {
    size_t n = strlen(path), m = look_hook_leaf != NULL ? strlen(look_hook_leaf) : 0;

    if (m == 0 || n < m || strcmp(path + n - m, look_hook_leaf) != 0 || look_hook_hits != 0) {
        return;
    }
    look_hook_hits++;
    if (look_hook_what == 1) {
        CHECK_EQ(truncate(path, MCD_SIZE - 1), 0);
    } else {
        CHECK_EQ(unlink(path), 0);
        if (look_hook_what == 2) CHECK_EQ(mkdir(path, 0755), 0);
    }
}

/* One look at `path` during which the file `leaf` changes as `what` says: the look refuses, with `kind` and `word` and the file's name.
 * Then, the files being what they now are, the look and the host agree again. */
static void look_changed(const char *path, const char *leaf, int what, PcCardLookKind kind, const char *word) {
    PcCardLook look, after;
    int takes;

    look_hook_leaf = leaf;
    look_hook_what = what;
    look_hook_hits = 0;
    pc_card_look_set_read_hook(look_hook);
    pc_card_look(path, &look);
    pc_card_look_set_read_hook(NULL);
    if (look.kind != kind || !HAS(look.text, word)) {
        fprintf(stderr, "pc-cardtest: look, \"%s\" changed (%d) at its read: kind %d (expected %d) \"%s\"\n", leaf, what, (int)look.kind,
                (int)kind, look.text);
    }
    CHECK_EQ(look_hook_hits, 1);
    CHECK(look.kind == kind && pc_card_look_refused(&look));
    CHECK(HAS(look.text, word) && HAS(look.text, leaf + 1) && strstr(look.text, WORK) == NULL);
    pc_card_look(path, &after);
    takes = host_takes(path);
    CHECK(takes == !pc_card_look_refused(&after));
}

static uint32_t look_rand(uint32_t *state) {
    *state = *state * 1664525u + 1013904223u;
    return *state >> 8;
}

static int look_access_rows, look_folder_rows;

/* m7-cardbrowse20afix2. One look and one plan of `path` while the folder `shut` has mode `mode` (0333, 0311: its files can be read
 * and written and new ones made, but the folder itself cannot be opened for reading, which the host's walk to the card needs): the look
 * refuses with the folder's name `leaf`, the host refuses with its own reason, nothing in `dir` is made or taken. Then, the folder
 * readable again, both take the card and the look says `kind`. */
static void look_shut(const char *what, const char *path, const char *shut, mode_t mode, const char *leaf, PcCardLookKind kind, const char *dir) {
    PcCardLook look;
    char quoted[200];
    int entries = count_entries(dir), takes;

    snprintf(quoted, sizeof(quoted), "The folder \"%s\" on the way to this card cannot be opened for reading", leaf);
    CHECK(entries >= 0);
    CHECK_EQ(chmod(shut, mode), 0);
    pc_card_look(path, &look);
    takes = host_takes(path);
    CHECK_EQ(chmod(shut, 0755), 0);
    if (look.kind != PC_CARD_LOOK_UNREADABLE || takes || !HAS(look.text, quoted)) {
        fprintf(stderr, "pc-cardtest: look, %s, folder \"%s\" mode %o: kind %d \"%s\", host %s \"%s\"\n", what, leaf, (unsigned)mode,
                (int)look.kind, look.text, takes ? "takes it" : "refuses it:", takes ? "" : err);
    }
    CHECK(look.kind == PC_CARD_LOOK_UNREADABLE && pc_card_look_refused(&look));
    CHECK(HAS(look.text, quoted) && strstr(look.text, WORK) == NULL);
    CHECK(!takes && HAS(err, "cannot open the directory") && HAS(err, "Permission denied"));       /* the host's own reason */
    CHECK_EQ(count_entries(dir), entries);
    look_case(what, path, kind, dir, NULL, NULL, 0);                                                /* the control: readable again */
    look_folder_rows++;
}

static void test_card_look(void) {
    static uint8_t blank[MCD_SIZE], other[MCD_SIZE], two[MCD_SIZE], raw[MCD_SIZE], big[MCD_SIZE + 1], gme[0xF40 + 64];
    /* a per-game card as DuckStation names it (TITLE_1.mcd in "memcards"), in a folder with a space, brackets and letters of two scripts */
    static const char dir[] = "look/Spiele [PS1] \xC3\xA9\xE6\x97\xA5\xE6\x9C\xAC/memcards";
    static const char card[] = "look/Spiele [PS1] \xC3\xA9\xE6\x97\xA5\xE6\x9C\xAC/memcards/Mega Man Legends (USA)_1.mcd";
    static const char card20[] = "look/Spiele [PS1] \xC3\xA9\xE6\x97\xA5\xE6\x9C\xAC/memcards/Mega Man Legends (USA)_1-2.0.mcd";
    PcCardLook look;
    static char d[PATH_MAX];                    /* at()'s ring would give its place away */
    char name[PATH_MAX];

    mcd_make_fresh(blank);
    us_card(other, 0);
    us_card(two, 2);
    memset(raw, 0x5A, sizeof(raw));
    memset(big, 0, sizeof(big));
    memset(gme, 0, sizeof(gme));
    memcpy(gme, "123-456-STD", 11);
    clean("look");
    make_dirs(at(dir));
    snprintf(d, sizeof(d), "%s", at(dir));

    /* the file's own states, each with the host */
    look_case("no file", at(card), PC_CARD_LOOK_NEW, d, NULL, NULL, 0);
    write_file(at(card), two, MCD_SIZE);
    look_case("two US saves", at(card), PC_CARD_LOOK_SAVES, d, at(card), two, MCD_SIZE);
    pc_card_look(at(card), &look);
    CHECK_EQ(look.saves, 2);
    CHECK(HAS(look.text, "2 Mega Man Legends saves") && HAS(look.text, "\"Mega Man Legends (USA)_1-2.0.mcd\"") && HAS(look.text, "unchanged"));
    write_file(at(card), other, MCD_SIZE);
    look_case("no US save", at(card), PC_CARD_LOOK_EMPTY, d, at(card), other, MCD_SIZE);
    write_file(at(card), blank, MCD_SIZE);
    look_case("a blank card", at(card), PC_CARD_LOOK_EMPTY, d, at(card), blank, MCD_SIZE);
    write_file(at(card), raw, MCD_SIZE);
    look_case("not formatted", at(card), PC_CARD_LOOK_UNFORMATTED, d, at(card), raw, MCD_SIZE);
    /* the sizes beside a card's, and nothing */
    write_file(at(card), two, MCD_SIZE - 1);
    look_case("one byte short", at(card), PC_CARD_LOOK_SIZE, d, at(card), two, MCD_SIZE - 1);
    pc_card_look(at(card), &look);
    CHECK(HAS(look.text, "131071 bytes") && HAS(look.text, "131,072"));
    write_file(at(card), big, MCD_SIZE + 1);
    look_case("one byte long", at(card), PC_CARD_LOOK_SIZE, d, at(card), big, MCD_SIZE + 1);
    write_file(at(card), big, 0);
    look_case("empty file", at(card), PC_CARD_LOOK_SIZE, d, at(card), big, 0);
    write_file(at(card), gme, sizeof(gme));
    look_case("a .gme under a card's name", at(card), PC_CARD_LOOK_SIZE, d, at(card), gme, sizeof(gme));
    pc_card_look(at(card), &look);
    CHECK(HAS(look.text, ".gme") && HAS(look.text, "Export it as a raw 128 KB"));
    CHECK_EQ(unlink(at(card)), 0);

    /* by name: the foreign formats (a card's bytes do not help them), 2.0's own name, and the names the host takes as they are */
    {
        static const char *const foreign[] = {"a.gme", "a.vmp", "a.psv", "a.GME"}, *const raws[] = {"a.mcr", "a.mc", "a.bin", "a", "a.MCD"};
        for (size_t i = 0; i < sizeof(foreign) / sizeof(foreign[0]); i++) {
            snprintf(name, sizeof(name), "%s/%s", dir, foreign[i]);
            write_file(at(name), two, MCD_SIZE);
            look_case(foreign[i], at(name), PC_CARD_LOOK_FOREIGN, d, at(name), two, MCD_SIZE);
            pc_card_look(at(name), &look);
            CHECK(HAS(look.text, "Export it as a raw 128 KB"));
            CHECK_EQ(unlink(at(name)), 0);
        }
        for (size_t i = 0; i < sizeof(raws) / sizeof(raws[0]); i++) {
            snprintf(name, sizeof(name), "%s/%s", dir, raws[i]);
            write_file(at(name), two, MCD_SIZE);
            look_case(raws[i], at(name), PC_CARD_LOOK_SAVES, d, at(name), two, MCD_SIZE);
            CHECK_EQ(unlink(at(name)), 0);
        }
    }
    write_file(at(card20), two, MCD_SIZE);
    look_case("2.0's own file", at(card20), PC_CARD_LOOK_OWN, d, at(card20), two, MCD_SIZE);

    /* today's 2.0 card is kept, whatever the file beside it is; the plan reads and changes neither */
    look_case("a 2.0 card and no file", at(card), PC_CARD_LOOK_KEPT, d, at(card20), two, MCD_SIZE);
    write_file(at(card), other, MCD_SIZE);
    look_case("a 2.0 card beside the file", at(card), PC_CARD_LOOK_KEPT, d, at(card20), two, MCD_SIZE);
    pc_card_look(at(card), &look);
    CHECK_EQ(look.saves, 2);
    CHECK(HAS(look.text, "keeps playing on that card") && HAS(look.text, "Neither file is overwritten"));
    CHECK(file_is(at(card), other));
    write_file(at(card), other, 27);
    look_case("a 2.0 card beside a file of the wrong size", at(card), PC_CARD_LOOK_KEPT, d, at(card20), two, MCD_SIZE);
    /* a 2.0 card that was read whole and is not formatted is kept too (the game offers to format it): the note, no refusal */
    write_file(at(card20), raw, MCD_SIZE);
    look_case("a 2.0 card that is not formatted", at(card), PC_CARD_LOOK_KEPT, d, at(card20), raw, MCD_SIZE);
    pc_card_look(at(card), &look);
    CHECK_EQ(look.saves, -1);
    /* a 2.0 name that holds no card */
    write_file(at(card), two, MCD_SIZE);
    write_file(at(card20), two, MCD_SIZE - 1);
    look_case("the 2.0 name holds something else", at(card), PC_CARD_LOOK_BAD_20, d, at(card20), two, MCD_SIZE - 1);
    CHECK_EQ(unlink(at(card20)), 0);
    snprintf(name, sizeof(name), "%s/elsewhere.mcd", dir);
    write_file(at(name), two, MCD_SIZE);
    CHECK_EQ(symlink(at(name), at(card20)), 0);
    look_case("the 2.0 name is a link", at(card), PC_CARD_LOOK_BAD_20, d, at(name), two, MCD_SIZE);
    CHECK_EQ(unlink(at(card20)), 0);
    CHECK_EQ(mkdir(at(card20), 0755), 0);
    look_case("the 2.0 name is a folder", at(card), PC_CARD_LOOK_BAD_20, d, at(card), two, MCD_SIZE);
    CHECK_EQ(rmdir(at(card20)), 0);

    /* m7-cardbrowse20afix1: a 2.0 card of the right size that the start cannot read, or cannot write, is refused by the look as the host
     * refuses it, in a sentence that names it; with or without the original; neither file changes, and with the access back it is kept.
     * (Root reads and writes past a file's mode: not run then, and said.) */
    write_file(at(card), other, MCD_SIZE);
    write_file(at(card20), two, MCD_SIZE);
    if (geteuid() == 0) {
        fprintf(stderr, "pc-cardtest: note: running as root, the look's cases of a 2.0 card without access are skipped\n");
    } else {
        static const struct {
            mode_t mode;
            const char *what, *word;
        } modes[] = {{0000, "the 2.0 card: no access", "cannot be read"},
                     {0200, "the 2.0 card: write-only", "cannot be read"},
                     {0444, "the 2.0 card: read-only", "is read-only"}};

        for (size_t i = 0; i < sizeof(modes) / sizeof(modes[0]); i++) {
            CHECK_EQ(chmod(at(card20), modes[i].mode), 0);
            look_case(modes[i].what, at(card), PC_CARD_LOOK_BAD_20, d, at(card), other, MCD_SIZE);
            CHECK(HAS(err, "Mega Man Legends (USA)_1-2.0.mcd") && HAS(err, "not readable and writable"));       /* the host's own reason */
            pc_card_look(at(card), &look);
            CHECK(HAS(look.text, "2.0's own card \"Mega Man Legends (USA)_1-2.0.mcd\"") && HAS(look.text, modes[i].word));
            CHECK_EQ(unlink(at(card)), 0);
            look_case(modes[i].what, at(card), PC_CARD_LOOK_BAD_20, d, NULL, NULL, 0);
            write_file(at(card), other, MCD_SIZE);
            CHECK_EQ(chmod(at(card20), 0644), 0);
            CHECK(file_is(at(card20), two));
            look_case("the 2.0 card: its access back", at(card), PC_CARD_LOOK_KEPT, d, at(card20), two, MCD_SIZE);
            look_access_rows++;
        }
        /* m7-cardbrowse20afix2: the card's own folder, and the folder two above it, without the right to read them. With both files,
         * the original alone, the 2.0 card alone, neither, and a card in a folder still to be made below the shut one. */
        {
            static const char top[] = "look";
            char below[PATH_MAX], shut_dir[PATH_MAX], shut_top[PATH_MAX];

            snprintf(shut_dir, sizeof(shut_dir), "%s", at(dir));
            snprintf(shut_top, sizeof(shut_top), "%s", at(top));
            snprintf(below, sizeof(below), "%s/new folder/below.mcd", at(dir));
            look_shut("both files", at(card), shut_dir, 0333, "memcards", PC_CARD_LOOK_KEPT, d);
            look_shut("both files, a folder above", at(card), shut_top, 0333, "look", PC_CARD_LOOK_KEPT, d);
            look_shut("both files, search only", at(card), shut_dir, 0311, "memcards", PC_CARD_LOOK_KEPT, d);
            look_shut("a folder still to be made", below, shut_dir, 0333, "memcards", PC_CARD_LOOK_NEW, d);
            CHECK(!exists(at("look/Spiele [PS1] \xC3\xA9\xE6\x97\xA5\xE6\x9C\xAC/memcards/new folder")));
            CHECK_EQ(unlink(at(card20)), 0);
            look_shut("the original alone", at(card), shut_dir, 0333, "memcards", PC_CARD_LOOK_EMPTY, d);
            look_shut("the original alone, a folder above", at(card), shut_top, 0333, "look", PC_CARD_LOOK_EMPTY, d);
            CHECK_EQ(unlink(at(card)), 0);
            look_shut("neither file", at(card), shut_dir, 0333, "memcards", PC_CARD_LOOK_NEW, d);
            look_shut("neither file, a folder above", at(card), shut_top, 0333, "look", PC_CARD_LOOK_NEW, d);
            write_file(at(card20), two, MCD_SIZE);
            look_shut("the 2.0 card alone", at(card), shut_dir, 0333, "memcards", PC_CARD_LOOK_KEPT, d);
            write_file(at(card), other, MCD_SIZE);
            CHECK(file_is(at(card), other) && file_is(at(card20), two));
            /* the nearest folder that stays the start's to name: one that can be read and searched but takes no new file */
            CHECK_EQ(chmod(shut_dir, 0555), 0);
            pc_card_look(at(card), &look);
            CHECK_EQ(chmod(shut_dir, 0755), 0);
            CHECK_EQ(look.kind, PC_CARD_LOOK_KEPT);
        }
    }
    /* a file that changes between the look at its size and its read: a short read, a read error, no open. The 2.0 card, then the file */
    look_changed(at(card), "/Mega Man Legends (USA)_1-2.0.mcd", 1, PC_CARD_LOOK_BAD_20, "cannot be read");
    CHECK(file_size(at(card20)) >= 0 && (size_t)file_size(at(card20)) == MCD_SIZE - 1);
    CHECK(file_is(at(card), other));
    write_file(at(card20), two, MCD_SIZE);
    look_changed(at(card), "/Mega Man Legends (USA)_1-2.0.mcd", 2, PC_CARD_LOOK_BAD_20, "cannot be read");
    CHECK_EQ(rmdir(at(card20)), 0);
    write_file(at(card20), two, MCD_SIZE);
    look_changed(at(card), "/Mega Man Legends (USA)_1-2.0.mcd", 3, PC_CARD_LOOK_BAD_20, "cannot be read");
    CHECK(!exists(at(card20)) && file_is(at(card), other));
    look_changed(at(card), "/Mega Man Legends (USA)_1.mcd", 1, PC_CARD_LOOK_UNREADABLE, "cannot be read");
    write_file(at(card), other, MCD_SIZE);
    look_changed(at(card), "/Mega Man Legends (USA)_1.mcd", 2, PC_CARD_LOOK_UNREADABLE, "cannot be read");
    CHECK_EQ(rmdir(at(card)), 0);
    write_file(at(card), other, MCD_SIZE);
    look_changed(at(card), "/Mega Man Legends (USA)_1.mcd", 3, PC_CARD_LOOK_UNREADABLE, "cannot be read");
    CHECK(!exists(at(card)) && !exists(at(card20)));
    write_file(at(card), two, MCD_SIZE);

    /* no file at the name, or on the way */
    snprintf(name, sizeof(name), "%s/folder.mcd", dir);
    CHECK_EQ(mkdir(at(name), 0755), 0);
    look_case("a folder", at(name), PC_CARD_LOOK_NOT_FILE, d, NULL, NULL, 0);
    snprintf(name, sizeof(name), "%s/elsewhere.mcd/below.mcd", dir);
    look_case("a file on the way", at(name), PC_CARD_LOOK_NOT_FILE, d, NULL, NULL, 0);
    snprintf(name, sizeof(name), "%s/new folder/below.mcd", dir);
    look_case("a folder still to be made", at(name), PC_CARD_LOOK_NEW, d, NULL, NULL, 0);
    /* a link that leads nowhere, as the card's name and on the way to it: the host refuses both */
    snprintf(name, sizeof(name), "%s/nowhere.mcd", dir);
    CHECK_EQ(symlink("not there.mcd", at(name)), 0);
    look_case("a link that leads nowhere", at(name), PC_CARD_LOOK_NOT_FILE, d, NULL, NULL, 0);
    pc_card_look(at(name), &look);
    CHECK(HAS(look.text, "\"nowhere.mcd\" is a link that leads nowhere"));
    snprintf(name, sizeof(name), "%s/nowhere.mcd/below.mcd", dir);
    look_case("a link that leads nowhere on the way", at(name), PC_CARD_LOOK_NOT_FILE, d, NULL, NULL, 0);
    pc_card_look(at(name), &look);
    CHECK(HAS(look.text, "\"nowhere.mcd\" on the way to this card is a link that leads nowhere"));
    snprintf(name, sizeof(name), "%s/nowhere.mcd", dir);
    CHECK_EQ(unlink(at(name)), 0);
    snprintf(name, sizeof(name), "%s/", at(dir));
    pc_card_look(name, &look);
    CHECK_EQ(look.kind, PC_CARD_LOOK_PATH);
    CHECK(!host_takes(name));
    pc_card_look("", &look);
    CHECK_EQ(look.kind, PC_CARD_LOOK_PATH);

    /* The twin: any file and any 2.0 file beside it, under any of the names; the look refuses exactly what the host refuses. Fixed seeds;
     * the first case that differs is printed with what makes it. */
    {
        static const char *const stems[] = {"c", "Mega Man Legends (USA)_1", "shared_card_1", "SLUS-00603_1", "c-2.0", "\xC3\xA9 [x]"};
        static const char *const exts[] = {".mcd", ".mcr", ".mc", ".bin", "", ".gme", ".vmp", ".psv", ".MCD", ".Gme"};
        static const size_t sizes[] = {0, 27, MCD_SIZE - 1, MCD_SIZE, MCD_SIZE, MCD_SIZE, MCD_SIZE, MCD_SIZE, MCD_SIZE + 1, sizeof(gme)};
        static const uint32_t seeds[] = {1, 20261229, 603};
        int differ = 0, refused = 0, taken = 0, no_access = 0, read_only = 0, shorter = 0, nowhere = 0, root = geteuid() == 0;
        int closed = 0, closed_alone = 0;      /* the folder shut (0333); of them the cases only the host's walk refuses */

        for (size_t s = 0; s < sizeof(seeds) / sizeof(seeds[0]) && !differ; s++) {
            uint32_t state = seeds[s], state2 = seeds[s] ^ 0x5BD1E995u;   /* the folder's draw has its own row of numbers: the files' draws stay */

            for (int i = 0; i < 300 && !differ; i++) {
                int shut = look_rand(&state2) % 8 == 0 && !root;
                const char *stem = stems[look_rand(&state) % (sizeof(stems) / sizeof(stems[0]))];
                const char *ext = exts[look_rand(&state) % (sizeof(exts) / sizeof(exts[0]))];
                uint32_t file = look_rand(&state) % 12, beside = look_rand(&state) % 8, content = look_rand(&state) % 4;
                size_t size = sizes[look_rand(&state) % (sizeof(sizes) / sizeof(sizes[0]))];
                size_t size20 = sizes[look_rand(&state) % (sizeof(sizes) / sizeof(sizes[0]))];
                /* a 2.0 file of a card's size: 0 no access, 1 read-only, 2 one byte shorter at the moment the look reads it */
                uint32_t access20 = look_rand(&state) % 8;
                const uint8_t *bytes = content == 0 ? two : content == 1 ? other : content == 2 ? raw : gme;
                char twin[PATH_MAX], twin20[PATH_MAX], leaf20[96];
                int takes, entries;

                if (size > MCD_SIZE || (bytes == gme && size > sizeof(gme))) bytes = big;     /* zeros: long enough for every size */
                clean("look");
                make_dirs(at("look/t"));
                snprintf(twin, sizeof(twin), "look/t/%s%s", stem, ext);
                snprintf(twin20, sizeof(twin20), "look/t/%s-2.0%s", stem, ext);
                if (file == 0) CHECK_EQ(mkdir(at(twin), 0755), 0);                 /* a folder */
                else if (file == 1) CHECK_EQ(symlink("nowhere", at(twin)), 0);     /* a link that leads nowhere */
                else if (file > 2) write_file(at(twin), bytes, size);              /* 2: no file */
                nowhere += file == 1;
                if (beside == 0) CHECK_EQ(mkdir(at(twin20), 0755), 0);
                else if (beside == 1) CHECK_EQ(symlink("nowhere", at(twin20)), 0);
                else if (beside < 5) write_file(at(twin20), size20 > MCD_SIZE ? big : two, size20);          /* 5..7: no 2.0 file */
                look_hook_leaf = NULL;
                if (beside >= 2 && beside < 5 && size20 == MCD_SIZE) {
                    if (access20 < 2 && !root) {
                        CHECK_EQ(chmod(at(twin20), access20 == 0 ? 0000 : 0444), 0);
                        no_access += access20 == 0;
                        read_only += access20 == 1;
                    } else if (access20 == 2) {
                        snprintf(leaf20, sizeof(leaf20), "/%s-2.0%s", stem, ext);
                        look_hook_leaf = leaf20;
                        look_hook_what = 1;
                        look_hook_hits = 0;
                        pc_card_look_set_read_hook(look_hook);
                    }
                }
                entries = count_entries(at("look/t"));
                if (shut) CHECK_EQ(chmod(at("look/t"), 0333), 0);
                pc_card_look(at(twin), &look);
                pc_card_look_set_read_hook(NULL);
                if (look_hook_leaf != NULL && look_hook_hits == 1) {
                    shorter++;
                    CHECK(look.kind == PC_CARD_LOOK_BAD_20);
                }
                takes = host_takes(at(twin));
                if (shut) {
                    CHECK_EQ(chmod(at("look/t"), 0755), 0);
                    CHECK(!takes && pc_card_look_refused(&look));
                    closed++;
                    closed_alone += look.kind == PC_CARD_LOOK_UNREADABLE && HAS(look.text, "The folder \"t\" on the way to this card cannot be opened for reading");
                }
                if (takes == pc_card_look_refused(&look) || count_entries(at("look/t")) != entries) {
                    fprintf(stderr, "pc-cardtest: look twin, seed %u case %d: \"%s%s\" file %u of %zu bytes (content %u), 2.0 file %u of %zu bytes (access %u): "
                            "the folder %s; the look says kind %d \"%s\", the host %s \"%s\"; %d names before, %d after\n", (unsigned)seeds[s], i, stem, ext,
                            (unsigned)file, size, (unsigned)content, (unsigned)beside, size20, (unsigned)access20, shut ? "shut (0333)" : "open", (int)look.kind, look.text,
                            takes ? "takes it" : "refuses it:", takes ? "" : err, entries, count_entries(at("look/t")));
                    differ = 1;
                }
                refused += !takes;
                taken += takes;
            }
        }
        CHECK(!differ);
        CHECK(refused >= 200 && taken >= 80);      /* both verdicts were really met: a twin of one answer proves nothing */
        /* the new rows were really met too (as root a mode stops nothing: those two are not made, and the line says 0) */
        CHECK(shorter >= 3 && nowhere >= 30 && (root || (no_access >= 10 && read_only >= 10)));
        CHECK(root || (closed >= 50 && closed_alone >= 5 && look_folder_rows == 9));
        printf("pc-cardtest: look twin: %d cards the host takes, %d it refuses, the look agrees on each\n", taken, refused);
        printf("pc-cardtest: look twin: of them a 2.0 card with no access %d, read-only %d, one byte shorter at its read %d; a link that leads "
               "nowhere %d; fixed rows of a 2.0 card without access: %d of 3\n", no_access, read_only, shorter, nowhere, look_access_rows);
        printf("pc-cardtest: look twin: a folder that cannot be opened for reading %d, of them refused by the host's walk alone %d; fixed rows "
               "of such a folder: %d of 9\n", closed, closed_alone, look_folder_rows);
    }
    fresh_model();
    clean("look");
}
