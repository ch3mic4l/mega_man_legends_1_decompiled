/* The memory cards' host side (docs/pc-port.md, "Memory card", "T4: host side"; the contract is in card_host.h). */
#include "card_host.h"

#include "pc_card.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#define PATH_ROOM (PATH_MAX + 16)

typedef struct {
    int used;
    int scratch;
    int lock_fd;                   /* -1 without a lock */
    int dirty;                     /* the image has changes the file does not */
    int warned;                    /* the current outage of write-backs was reported */
    uint32_t last_gen;             /* CardSlot.generation as of the last poll */
    uint32_t writes;
    uint32_t discarded;
    char path[PATH_ROOM];          /* resolved; "" for a scratch card without a file */
    char dir[PATH_ROOM];
    char tmp[PATH_ROOM];
    char lock[PATH_ROOM];
    uint8_t img[MCD_SIZE];
} Host;

static Host hosts[PC_CARDHOST_SLOTS];
static void (*step_hook)(int);
static int installed;
static int depth;                          /* inside a BIOS card call */
static volatile sig_atomic_t pending_signal;

static void set_err(char *err, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static void set_err(char *err, size_t n, const char *fmt, ...) {
    va_list ap;

    if (err != NULL && n != 0) {
        va_start(ap, fmt);
        vsnprintf(err, n, fmt, ap);
        va_end(ap);
    }
}

static int has_ext(const char *path, const char *ext) {
    size_t lp = strlen(path), le = strlen(ext);

    return lp >= le && strcasecmp(path + lp - le, ext) == 0;
}

/* ---- paths ---- */

int pc_cardhost_default_path(char *out, size_t size, char *err, size_t err_size) {
    const char *xdg = getenv("XDG_DATA_HOME"), *home = getenv("HOME");
    int n;

    if (xdg != NULL && xdg[0] == '/') {
        n = snprintf(out, size, "%s/mml-port/cards/card1.mcd", xdg);
    } else if (home != NULL && home[0] == '/') {
        n = snprintf(out, size, "%s/.local/share/mml-port/cards/card1.mcd", home);
    } else {
        set_err(err, err_size, "no default card file: XDG_DATA_HOME and HOME are not set to absolute paths (give the card with --card1 PATH, "
                               "or run without a card with --no-card1)");
        return -1;
    }
    if (n < 0 || (size_t)n >= size) {
        set_err(err, err_size, "the default card path is too long");
        return -1;
    }
    return 0;
}

/* mkdir -p, mode 0755 */
static int mkdir_p(const char *dir, int *err_no) {
    char buf[PATH_ROOM];
    size_t i, len = strlen(dir);

    if (len == 0 || len >= sizeof(buf)) {
        *err_no = ENAMETOOLONG;
        return -1;
    }
    memcpy(buf, dir, len + 1);
    for (i = 1; i <= len; i++) {
        if (buf[i] == '/' || buf[i] == 0) {
            char c = buf[i];

            buf[i] = 0;
            if (mkdir(buf, 0755) != 0 && errno != EEXIST) {
                *err_no = errno;
                return -1;
            }
            buf[i] = c;
        }
    }
    return 0;
}

/* ---- the image file ---- */

static void step(int n) {
    if (step_hook != NULL) {
        step_hook(n);
    }
}

static int write_all(int fd, const uint8_t *p, size_t n) {
    while (n != 0) {
        ssize_t w = write(fd, p, n);

        if (w < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        p += w;
        n -= (size_t)w;
    }
    return 0;
}

/* Writes the image as the card's file: temporary file, fsync, rename, fsync of the directory. Only system calls (a signal handler runs it, with
 * err NULL). 0 or -1 with errno and, with `err`, the message. */
static int write_image(Host *h, char *err, size_t err_size) {
    struct stat st;
    mode_t mode = 0644;
    const char *what = "creating the temporary file";
    int fd, dfd, e;

    if (stat(h->path, &st) == 0) {
        mode = st.st_mode & 07777;
    }
    fd = open(h->tmp, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd < 0) {
        e = errno;
        goto fail_nofd;
    }
    step(0);
    what = "writing the temporary file";
    if (write_all(fd, h->img, MCD_SIZE / 2) != 0) {
        goto fail;
    }
    step(1);
    if (write_all(fd, h->img + MCD_SIZE / 2, MCD_SIZE - MCD_SIZE / 2) != 0) {
        goto fail;
    }
    step(2);
    (void)fchmod(fd, mode);
    what = "syncing the temporary file";
    if (fsync(fd) != 0) {
        goto fail;
    }
    step(3);
    what = "closing the temporary file";
    if (close(fd) != 0) {
        fd = -1;
        goto fail;
    }
    fd = -1;
    what = "renaming the temporary file over the card";
    if (rename(h->tmp, h->path) != 0) {
        goto fail;
    }
    step(4);
    what = "syncing the directory";
    dfd = open(h->dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dfd < 0) {
        e = errno;
        goto fail_nofd;
    }
    if (fsync(dfd) != 0) {
        e = errno;
        close(dfd);
        goto fail_nofd;
    }
    close(dfd);
    step(5);
    return 0;
fail:
    e = errno;
    if (fd >= 0) {
        close(fd);
    }
fail_nofd:
    (void)unlink(h->tmp);
    set_err(err, err_size, "%s: %s: %s", h->path, what, strerror(e));
    errno = e;
    return -1;
}

/* the first bytes of a file that is not a raw card: what it looks like (psx-spx and the emulators' own formats), or NULL */
static const char *foreign_format(const uint8_t *head, size_t n) {
    if (n >= 11 && memcmp(head, "123-456-STD", 11) == 0) {
        return "a DexDrive .gme";
    }
    if (n >= 4 && memcmp(head, "\0PMV", 4) == 0) {
        return "a PSP/PS Vita .vmp";
    }
    if (n >= 4 && memcmp(head, "\0VSP", 4) == 0) {
        return "a PS3 .psv";
    }
    return NULL;
}

static const char *foreign_ext(const char *path) {
    if (has_ext(path, ".gme")) {
        return "a DexDrive .gme";
    }
    if (has_ext(path, ".vmp")) {
        return "a PSP/PS Vita .vmp";
    }
    if (has_ext(path, ".psv")) {
        return "a PS3 .psv";
    }
    return NULL;
}

/* Reads the card file into h->img. 0; -1 with a message. */
static int load_image(Host *h, const char *path, char *err, size_t err_size) {
    struct stat st;
    uint8_t head[16];
    size_t got = 0;
    ssize_t r;
    int fd = open(path, O_RDONLY | O_CLOEXEC);

    if (fd < 0) {
        set_err(err, err_size, "%s: cannot open the card file: %s", path, strerror(errno));
        return -1;
    }
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
        set_err(err, err_size, "%s: not a regular file", path);
        close(fd);
        return -1;
    }
    if (!mcd_size_ok((size_t)st.st_size)) {
        const char *what;

        r = read(fd, head, sizeof(head));
        what = r > 0 ? foreign_format(head, (size_t)r) : NULL;
        set_err(err, err_size, "%s: %lld bytes, a memory card image is exactly %u bytes (a raw .mcd/.mcr file)%s%s%s", path,
                (long long)st.st_size, (unsigned)MCD_SIZE, what != NULL ? "; this looks like " : "", what != NULL ? what : "",
                what != NULL ? " file, which is not supported (convert it to a raw image first)" : "");
        close(fd);
        return -1;
    }
    while (got < MCD_SIZE) {
        r = read(fd, h->img + got, MCD_SIZE - got);
        if (r < 0 && errno == EINTR) {
            continue;
        }
        if (r <= 0) {
            set_err(err, err_size, "%s: cannot read the card file: %s", path, r < 0 ? strerror(errno) : "it got shorter while it was read");
            close(fd);
            return -1;
        }
        got += (size_t)r;
    }
    close(fd);
    return 0;
}

/* ---- opening ---- */

static const char *cardname(uint32_t slot) {
    return slot == 0 ? "--card1" : "--card2";
}

static const char *scratch_hint(uint32_t slot) {
    return slot == 0 ? "use --card1-scratch to play it from memory without saving" : "use --card2-scratch to play it from memory without saving";
}

int pc_cardhost_open(uint32_t slot, const char *path, int scratch, char *err, size_t err_size) {
    Host *h;
    char resolved[PATH_ROOM], dirbuf[PATH_ROOM], base[PATH_ROOM];
    int exists = 0, e = 0;
    uint32_t other;

    if (slot >= PC_CARDHOST_SLOTS) {
        set_err(err, err_size, "no card slot %u", slot);
        return -1;
    }
    h = &hosts[slot];
    if (h->used) {
        set_err(err, err_size, "card %u is already open", slot + 1);
        return -1;
    }
    if (path == NULL && !scratch) {
        set_err(err, err_size, "no card file");
        return -1;
    }
    memset(h, 0, sizeof(*h));
    h->lock_fd = -1;

    if (path != NULL) {
        const char *fmt = foreign_ext(path);

        if (fmt != NULL) {
            set_err(err, err_size, "%s: %s file, which is not supported (convert it to a raw 131,072-byte image first)", path, fmt);
            return -1;
        }
        if (strlen(path) >= PATH_MAX) {
            set_err(err, err_size, "the card path is too long");
            return -1;
        }
        if (realpath(path, resolved) != NULL) {
            exists = 1;
        } else if (errno != ENOENT) {
            set_err(err, err_size, "%s: %s; %s", path, strerror(errno), scratch_hint(slot));
            return -1;
        } else {
            struct stat lst;
            char *slash;
            size_t n;

            if (lstat(path, &lst) == 0) {
                set_err(err, err_size, "%s: a dangling symbolic link", path);
                return -1;
            }
            resolved[0] = 0;
            if (!scratch) {
                /* the directory (made, with its parents), then the file name in it; a scratch card creates nothing */
                snprintf(dirbuf, sizeof(dirbuf), "%s", path);
                slash = strrchr(dirbuf, '/');
                if (slash == NULL) {
                    snprintf(base, sizeof(base), "%s", path);
                    snprintf(dirbuf, sizeof(dirbuf), ".");
                } else {
                    snprintf(base, sizeof(base), "%s", slash + 1);
                    if (slash == dirbuf) {
                        slash[1] = 0;
                    } else {
                        *slash = 0;
                    }
                }
                if (mkdir_p(dirbuf, &e) != 0) {
                    set_err(err, err_size, "%s: cannot make the directory %s: %s; %s", path, dirbuf, strerror(e), scratch_hint(slot));
                    return -1;
                }
                if (realpath(dirbuf, resolved) == NULL) {
                    set_err(err, err_size, "%s: %s: %s", path, dirbuf, strerror(errno));
                    return -1;
                }
                n = strlen(resolved);
                if (n + strlen(base) + 2 > sizeof(resolved)) {
                    set_err(err, err_size, "the card path is too long");
                    return -1;
                }
                snprintf(resolved + n, sizeof(resolved) - n, "%s%s", n > 0 && resolved[n - 1] == '/' ? "" : "/", base);
            }
        }
    } else {
        resolved[0] = 0;
    }

    /* two slots on one file */
    for (other = 0; other < PC_CARDHOST_SLOTS; other++) {
        if (other != slot && hosts[other].used && resolved[0] != 0 && hosts[other].path[0] != 0 && strcmp(hosts[other].path, resolved) == 0) {
            set_err(err, err_size, "%s: %s and %s name the same card file", resolved, cardname(other), cardname(slot));
            return -1;
        }
    }

    h->scratch = scratch;
    if (scratch) {
        /* a copy of the file if there is one (never created, locked or written), else a blank card */
        if (exists) {
            if (load_image(h, resolved, err, err_size) != 0) {
                return -1;
            }
        } else {
            mcd_make_fresh(h->img);
        }
        snprintf(h->path, sizeof(h->path), "%s", exists ? resolved : "");
    } else {
        char *slash;
        int fd;

        if (snprintf(h->path, sizeof(h->path), "%s", resolved) >= (int)sizeof(h->path) ||
            snprintf(h->tmp, sizeof(h->tmp), "%s.tmp", resolved) >= (int)sizeof(h->tmp) ||
            snprintf(h->lock, sizeof(h->lock), "%s.lock", resolved) >= (int)sizeof(h->lock)) {
            set_err(err, err_size, "the card path is too long");
            return -1;
        }
        snprintf(h->dir, sizeof(h->dir), "%s", resolved);
        slash = strrchr(h->dir, '/');
        if (slash == h->dir) {
            slash[1] = 0;
        } else if (slash != NULL) {
            *slash = 0;
        }
        /* unwritable: refused here, not at the first save */
        if (access(h->dir, W_OK | X_OK) != 0) {
            set_err(err, err_size, "%s: the directory %s is not writable (%s); %s", h->path, h->dir, strerror(errno), scratch_hint(slot));
            return -1;
        }
        if (exists && access(h->path, R_OK | W_OK) != 0) {
            set_err(err, err_size, "%s: the card file is not readable and writable (%s); %s", h->path, strerror(errno), scratch_hint(slot));
            return -1;
        }
        fd = open(h->lock, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
        if (fd < 0) {
            set_err(err, err_size, "%s: cannot create the lock file %s: %s; %s", h->path, h->lock, strerror(errno), scratch_hint(slot));
            return -1;
        }
        if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
            int busy = errno == EWOULDBLOCK;

            set_err(err, err_size, "%s: %s", h->path,
                    busy ? "the card is in use by another instance (it holds the lock on the card's .lock file)" : "cannot lock the card");
            close(fd);
            return -1;
        }
        h->lock_fd = fd;
        if (exists) {
            if (load_image(h, h->path, err, err_size) != 0) {
                close(fd);
                h->lock_fd = -1;
                return -1;
            }
        } else {
            mcd_make_fresh(h->img);
            if (write_image(h, NULL, 0) != 0) {
                set_err(err, err_size, "%s: cannot create the card file: %s; %s", h->path, strerror(errno), scratch_hint(slot));
                close(fd);
                h->lock_fd = -1;
                return -1;
            }
            h->writes++;
        }
    }
    h->used = 1;
    pc_card_attach(slot, h->img);
    h->last_gen = pc_card_model()->slot[slot].generation;
    return 0;
}

/* ---- write-back ---- */

static void poll_changes(void) {
    uint32_t s;

    for (s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *h = &hosts[s];
        uint32_t g;

        if (!h->used) {
            continue;
        }
        g = pc_card_model()->slot[s].generation;
        if (g != h->last_gen) {
            h->last_gen = g;
            if (h->scratch) {
                h->discarded++;
            } else {
                h->dirty = 1;
            }
        }
    }
}

/* writes back every dirty card; `quiet`: no messages (a signal handler) */
static void flush_dirty(int quiet) {
    uint32_t s;

    for (s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *h = &hosts[s];
        char err[PATH_ROOM + 128];

        if (!h->used || h->scratch || !h->dirty) {
            continue;
        }
        if (write_image(h, quiet ? NULL : err, sizeof(err)) == 0) {
            h->dirty = 0;
            h->warned = 0;
            h->writes++;
        } else if (!quiet && !h->warned) {
            h->warned = 1;
            fprintf(stderr, "pc_game: card %u: NOT SAVED, %s (the card keeps its changes in memory and is written again at the next card call "
                            "and at exit)\n", s + 1, err);
        }
    }
}

void pc_cardhost_flush(void) {
    poll_changes();
    flush_dirty(0);
}

static void die_of(int sig) {
    signal(sig, SIG_DFL);
    raise(sig);
}

static void on_call_begin(void) {
    depth++;
}

static void on_call_end(void) {
    if (--depth == 0) {
        poll_changes();
        flush_dirty(0);
        if (pending_signal != 0) {
            die_of((int)pending_signal);
        }
    }
}

static void on_signal(int sig) {
    if (depth > 0) {
        pending_signal = sig;          /* the call in progress ends first: its changes must not be written half done */
        return;
    }
    flush_dirty(1);
    die_of(sig);
}

static void on_exit_flush(void) {
    uint32_t s;

    if (depth > 0) {
        fprintf(stderr, "pc_game: the program exits inside a card call: that call's changes are not saved\n");
    } else {
        poll_changes();
        flush_dirty(0);
    }
    for (s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *h = &hosts[s];

        if (h->used && h->scratch && h->discarded != 0) {
            fprintf(stderr, "pc_game: card %u was a scratch card: %u card call(s) changed it and the changes were NOT saved\n", s + 1,
                    h->discarded);
        } else if (h->used && !h->scratch && h->dirty) {
            fprintf(stderr, "pc_game: card %u: the last changes are NOT saved (%s)\n", s + 1, h->path);
        }
    }
}

void pc_cardhost_install(void) {
    static const int sigs[] = {SIGINT, SIGTERM, SIGHUP};
    size_t i;

    pc_card_set_call_hooks(on_call_begin, on_call_end);
    if (!installed) {
        installed = 1;
        atexit(on_exit_flush);
    }
    for (i = 0; i < sizeof(sigs) / sizeof(sigs[0]); i++) {
        struct sigaction old, sa;

        if (sigaction(sigs[i], NULL, &old) == 0 && (old.sa_handler == SIG_IGN || old.sa_handler == on_signal)) {
            continue;                  /* ignored (a background job): keep it so; ours already: nothing to do */
        }
        memset(&sa, 0, sizeof(sa));
        sa.sa_handler = on_signal;
        sigemptyset(&sa.sa_mask);
        sigaction(sigs[i], &sa, NULL);
    }
}

void pc_cardhost_close_all(void) {
    uint32_t s;

    for (s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *h = &hosts[s];

        if (h->used) {
            pc_card_attach(s, NULL);
        }
        if (h->lock_fd >= 0) {
            close(h->lock_fd);          /* close, not LOCK_UN: a forked child shares the open file description */
        }
        h->used = 0;
        h->lock_fd = -1;
        h->dirty = 0;
    }
    pc_card_set_call_hooks(NULL, NULL);
    depth = 0;
    pending_signal = 0;
}

/* ---- accessors ---- */

int pc_cardhost_is_open(uint32_t slot) {
    return slot < PC_CARDHOST_SLOTS && hosts[slot].used;
}

const uint8_t *pc_cardhost_image(uint32_t slot) {
    return slot < PC_CARDHOST_SLOTS && hosts[slot].used ? hosts[slot].img : NULL;
}

const char *pc_cardhost_path(uint32_t slot) {
    return slot < PC_CARDHOST_SLOTS ? hosts[slot].path : "";
}

int pc_cardhost_is_scratch(uint32_t slot) {
    return slot < PC_CARDHOST_SLOTS && hosts[slot].used && hosts[slot].scratch;
}

int pc_cardhost_is_dirty(uint32_t slot) {
    return slot < PC_CARDHOST_SLOTS && hosts[slot].used && hosts[slot].dirty;
}

uint32_t pc_cardhost_writes(uint32_t slot) {
    return slot < PC_CARDHOST_SLOTS ? hosts[slot].writes : 0;
}

uint32_t pc_cardhost_discarded(uint32_t slot) {
    return slot < PC_CARDHOST_SLOTS ? hosts[slot].discarded : 0;
}

void pc_cardhost_set_step_hook(void (*hook)(int step)) {
    step_hook = hook;
}
