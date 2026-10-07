/* The memory cards' host side (docs/pc-port.md, "Memory card", "T4: host side"; the contract is in card_host.h). */
#include "card_host.h"

#include "finalizer.h"
#include "pc_card.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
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
    int planned;                   /* resolved and validated, not attached yet (pc_cardhost_plan) */
    int used;
    int scratch;
    int exists;                    /* the card file existed when it was planned ... */
    dev_t dev;                     /* ... and was this file */
    ino_t ino;
    int lock_fd;                   /* -1 without a lock */
    int dirty;                     /* the image has changes the file does not */
    int warned;                    /* the current outage of write-backs was reported */
    uint32_t last_gen;             /* CardSlot.generation as of the last poll */
    uint32_t writes;
    uint32_t discarded;
    char name[PATH_ROOM];          /* the resolved file name, a scratch card's too (its reservation); "" for a scratch card with no name */
    char path[PATH_ROOM];          /* the file the image is written to; "" for a scratch card without a file */
    char dir[PATH_ROOM];
    char tmp[PATH_ROOM];
    char lock[PATH_ROOM];
    uint8_t img[MCD_SIZE];
} Host;

static Host hosts[PC_CARDHOST_SLOTS];
static void (*step_hook)(int);
static void (*point_hook)(const char *);
static int installed;
static int finalized;
static int in_call;                        /* inside a BIOS card call */
static volatile sig_atomic_t guard;        /* > 0: a card call, a poll or a write-back of normal control flow is running: a signal waits */
static volatile sig_atomic_t pending_signal;
static volatile sig_atomic_t in_handler;   /* inside on_signal's own work (tests look: no strerror or stdio may run there) */
static sigset_t guard_set, guard_saved;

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

/* snprintf(dst, n, "%s", src) for names inside one array of Hosts (the compiler cannot tell the fields apart) */
static void copy_str(char *dst, size_t n, const char *src) {
    size_t l = strlen(src);

    if (l >= n) {
        l = n - 1;
    }
    memmove(dst, src, l);
    dst[l] = 0;
}

static void point(const char *name) {
    if (point_hook != NULL) {
        point_hook(name);
    }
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

/* The resolved name of `path` (an absolute name behind every symbolic link that exists), whether or not the file exists: the deepest existing
 * ancestor through realpath(), then the components below it as written (no ".." there: nothing says where it would lead). `*exists` is set when
 * the file itself exists; `*anc` receives the deepest existing directory of the name. 0, or -1 with a message. */
static int resolve_name(const char *path, char *out, size_t out_size, int *exists, char *anc, size_t anc_size, char *err, size_t err_size) {
    char abs[PATH_ROOM], head[PATH_ROOM], rest[PATH_ROOM];
    struct stat st;
    char *slash;
    size_t n;

    *exists = 0;
    if (strlen(path) >= PATH_MAX) {
        set_err(err, err_size, "the card path is too long");
        return -1;
    }
    if (path[0] == '/') {
        snprintf(abs, sizeof(abs), "%s", path);
    } else {
        char cwd[PATH_MAX];

        if (getcwd(cwd, sizeof(cwd)) == NULL) {
            set_err(err, err_size, "%s: cannot find the current directory: %s", path, strerror(errno));
            return -1;
        }
        if (snprintf(abs, sizeof(abs), "%s/%s", cwd, path) >= (int)sizeof(abs)) {
            set_err(err, err_size, "the card path is too long");
            return -1;
        }
    }
    if (realpath(abs, out) != NULL) {
        *exists = 1;
        snprintf(anc, anc_size, "%s", out);
        return 0;
    }
    if (errno != ENOENT) {
        set_err(err, err_size, "%s: %s", path, strerror(errno));
        return -1;
    }
    if (lstat(abs, &st) == 0) {
        set_err(err, err_size, "%s: a dangling symbolic link", path);
        return -1;
    }
    /* strip trailing components until the rest exists */
    snprintf(head, sizeof(head), "%s", abs);
    rest[0] = 0;
    for (;;) {
        char comp[PATH_ROOM];

        slash = strrchr(head, '/');
        if (slash == NULL) {
            set_err(err, err_size, "%s: not an absolute path after all", path);
            return -1;
        }
        snprintf(comp, sizeof(comp), "%s%s%s", slash + 1, rest[0] != 0 ? "/" : "", rest);
        snprintf(rest, sizeof(rest), "%s", comp);
        if (slash == head) {
            slash[1] = 0;
        } else {
            *slash = 0;
        }
        if (realpath(head, out) != NULL) {
            break;
        }
        if (errno != ENOENT) {
            set_err(err, err_size, "%s: %s: %s", path, head, strerror(errno));
            return -1;
        }
        if (lstat(head, &st) == 0) {
            set_err(err, err_size, "%s: %s is a dangling symbolic link", path, head);
            return -1;
        }
    }
    if (stat(out, &st) != 0 || !S_ISDIR(st.st_mode)) {
        set_err(err, err_size, "%s: %s is not a directory", path, out);
        return -1;
    }
    snprintf(anc, anc_size, "%s", out);
    /* the components below it, "." and empty ones dropped, ".." refused */
    {
        char *tok, *save = NULL;

        for (tok = strtok_r(rest, "/", &save); tok != NULL; tok = strtok_r(NULL, "/", &save)) {
            if (strcmp(tok, ".") == 0) {
                continue;
            }
            if (strcmp(tok, "..") == 0) {
                set_err(err, err_size, "%s: \"..\" below a directory that does not exist yet", path);
                return -1;
            }
            n = strlen(out);
            if (n + strlen(tok) + 2 > out_size) {
                set_err(err, err_size, "the card path is too long");
                return -1;
            }
            snprintf(out + n, out_size - n, "%s%s", n > 1 ? "/" : "", tok);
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

/* Writes the image as the card's file: temporary file, fsync, rename, fsync of the directory. A signal handler runs it too, so it uses system
 * calls only, and converts the error to text (strerror, formatting) only when `err` is given, which normal control flow alone does. The
 * temporary name is removed first (unlink takes the name, never the inode it names: a stale file, a hard link to the card or to another card
 * stays whole) and created exclusively, so nothing that was there is ever opened or truncated. 0 or -1 with errno and, with `err`, the message. */
static int write_image(Host *h, char *err, size_t err_size) {
    struct stat st;
    mode_t mode = 0644;
    const char *what = "creating the temporary file";
    int fd, dfd, e;

    if (stat(h->path, &st) == 0) {
        mode = st.st_mode & 07777;
    }
    (void)unlink(h->tmp);
    fd = open(h->tmp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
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
    if (err != NULL) {
        set_err(err, err_size, "%s: %s: %s", h->path, what, strerror(e));
    }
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

/* Reads the card file into h->img; with `check_id` it must be the file that was planned. 0; -1 with a message. */
static int load_image(Host *h, const char *path, int check_id, char *err, size_t err_size) {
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
    if (check_id && (st.st_dev != h->dev || st.st_ino != h->ino)) {
        set_err(err, err_size, "%s: the card file was replaced while the program started", path);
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

/* ---- planning: everything that can refuse a card, looking only ---- */

static const char *cardname(uint32_t slot) {
    return slot == 0 ? "--card1" : "--card2";
}

static const char *scratch_hint(uint32_t slot) {
    return slot == 0 ? "use --card1-scratch to play it from memory without saving" : "use --card2-scratch to play it from memory without saving";
}

static int slot_holds(const Host *h) {
    return h->planned || h->used;
}

/* The file names `h` will create, truncate or rename over (a scratch card only reads its file: that name alone), as `names[3]`. */
static int reserved_names(const Host *h, const char *names[3]) {
    int n = 0;

    if (!h->scratch) {
        names[n++] = h->path;
        names[n++] = h->tmp;
        names[n++] = h->lock;
    } else if (h->name[0] != 0) {
        names[n++] = h->name;
    }
    return n;
}

/* every name and the file of this card against those of the other slot's card; 0, or -1 with a message */
static int check_overlap(uint32_t slot, char *err, size_t err_size) {
    const Host *h = &hosts[slot];
    uint32_t other;

    for (other = 0; other < PC_CARDHOST_SLOTS; other++) {
        const Host *o = &hosts[other];
        const char *mine[3], *theirs[3];
        int nm, nt, i, j;

        if (other == slot || !slot_holds(o)) {
            continue;
        }
        if (h->exists && o->exists && h->dev == o->dev && h->ino == o->ino) {
            set_err(err, err_size, "%s: %s and %s are the same card file (one is a link to the other)", h->name, cardname(other), cardname(slot));
            return -1;
        }
        nm = reserved_names(h, mine);
        nt = reserved_names(o, theirs);
        for (i = 0; i < nm; i++) {
            for (j = 0; j < nt; j++) {
                if (strcmp(mine[i], theirs[j]) == 0) {
                    if (i == 0 && j == 0) {
                        set_err(err, err_size, "%s: %s and %s name the same card file", mine[i], cardname(other), cardname(slot));
                    } else {
                        set_err(err, err_size, "%s: a file of %s's card (its image, temporary file or lock) is a file of %s's card", mine[i],
                                cardname(slot), cardname(other));
                    }
                    return -1;
                }
            }
        }
    }
    return 0;
}

static int plan_inner(uint32_t slot, const char *path, int scratch, char *err, size_t err_size) {
    Host *h;
    struct stat st;
    char anc[PATH_ROOM];
    int exists = 0;
    const char *fmt;

    if (slot >= PC_CARDHOST_SLOTS) {
        set_err(err, err_size, "no card slot %u", slot);
        return -1;
    }
    h = &hosts[slot];
    if (slot_holds(h)) {
        set_err(err, err_size, "card %u is already open", slot + 1);
        return -1;
    }
    if (path == NULL && !scratch) {
        set_err(err, err_size, "no card file");
        return -1;
    }
    memset(h, 0, sizeof(*h));
    h->lock_fd = -1;
    h->scratch = scratch;
    anc[0] = 0;

    if (path != NULL) {
        fmt = foreign_ext(path);
        if (fmt != NULL) {
            set_err(err, err_size, "%s: %s file, which is not supported (convert it to a raw 131,072-byte image first)", path, fmt);
            return -1;
        }
        if (resolve_name(path, h->name, sizeof(h->name), &exists, anc, sizeof(anc), err, err_size) != 0) {
            h->name[0] = 0;
            if (!scratch && err != NULL && strlen(err) + 80 < err_size) {
                strcat(err, "; ");
                strcat(err, scratch_hint(slot));
            }
            return -1;
        }
        if (strlen(h->name) + 6 >= PATH_MAX + 8) {          /* room in a PcOutName for the name and ".lock" */
            set_err(err, err_size, "the card path is too long");
            h->name[0] = 0;
            return -1;
        }
        h->exists = exists;
        if (exists) {
            if (stat(h->name, &st) != 0 || !S_ISREG(st.st_mode)) {
                set_err(err, err_size, "%s: not a regular file", h->name);
                h->name[0] = 0;
                return -1;
            }
            h->dev = st.st_dev;
            h->ino = st.st_ino;
        }
    }
    if (!scratch && path != NULL) {
        const char *nm = h->name;
        size_t len = strlen(nm);

        if (len + sizeof(".lock") > sizeof(h->path) || len + sizeof(".lock") > sizeof(h->tmp) || len + sizeof(".lock") > sizeof(h->lock)) {
            set_err(err, err_size, "the card path is too long");
            return -1;
        }
        copy_str(h->path, sizeof(h->path), nm);
        copy_str(h->tmp, sizeof(h->tmp), nm);
        memcpy(h->tmp + len, ".tmp", sizeof(".tmp"));
        copy_str(h->lock, sizeof(h->lock), nm);
        memcpy(h->lock + len, ".lock", sizeof(".lock"));
    }
    /* the names are known: against the other slot's card before anything else is looked at (a lock held in this very process would
     * otherwise be reported as another instance) */
    h->planned = 1;
    if (check_overlap(slot, err, err_size) != 0) {
        return -1;
    }
    if (scratch) {
        /* a copy of the file if there is one, else a blank card; nothing is created, locked or written */
        if (exists) {
            if (load_image(h, h->name, 0, err, err_size) != 0) {
                return -1;
            }
            copy_str(h->path, sizeof(h->path), h->name);
        } else {
            mcd_make_fresh(h->img);
        }
    } else {
        char *slash;

        copy_str(h->dir, sizeof(h->dir), h->name);
        slash = strrchr(h->dir, '/');
        if (slash == h->dir) {
            slash[1] = 0;
        } else if (slash != NULL) {
            *slash = 0;
        }
        /* unwritable: refused here, not at the first save (a directory still to be made: its deepest existing ancestor) */
        if (access(exists ? h->dir : anc, W_OK | X_OK) != 0) {
            set_err(err, err_size, "%s: the directory %s is not writable (%s); %s", h->path, exists ? h->dir : anc, strerror(errno),
                    scratch_hint(slot));
            return -1;
        }
        if (exists) {
            if (access(h->path, R_OK | W_OK) != 0) {
                set_err(err, err_size, "%s: the card file is not readable and writable (%s); %s", h->path, strerror(errno), scratch_hint(slot));
                return -1;
            }
            if (load_image(h, h->path, 1, err, err_size) != 0) {
                return -1;
            }
        } else {
            mcd_make_fresh(h->img);
        }
        /* the temporary and the lock name: what may already be there */
        if (lstat(h->tmp, &st) == 0 && S_ISDIR(st.st_mode)) {
            set_err(err, err_size, "%s: %s is a directory (the temporary file of the card)", h->path, h->tmp);
            return -1;
        }
        if (lstat(h->lock, &st) == 0) {
            int fd;

            if (!S_ISREG(st.st_mode)) {
                set_err(err, err_size, "%s: %s is not a plain file (the lock of the card)", h->path, h->lock);
                return -1;
            }
            fd = open(h->lock, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
            if (fd >= 0) {
                int busy = flock(fd, LOCK_EX | LOCK_NB) != 0 && errno == EWOULDBLOCK;

                close(fd);                      /* the probe's lock goes with it */
                if (busy) {
                    set_err(err, err_size, "%s: the card is in use by another instance (it holds the lock on the card's .lock file)", h->path);
                    return -1;
                }
            }
        }
    }
    return 0;
}

int pc_cardhost_plan(uint32_t slot, const char *path, int scratch, char *err, size_t err_size) {
    int rc = plan_inner(slot, path, scratch, err, err_size);

    if (rc != 0 && slot < PC_CARDHOST_SLOTS && !hosts[slot].used) {
        hosts[slot].planned = 0;                    /* a refused card holds no names */
    }
    return rc;
}

int pc_cardhost_reserved(PcOutName *out, int max) {
    int n = 0;
    uint32_t s;

    for (s = 0; s < PC_CARDHOST_SLOTS; s++) {
        const char *names[3];
        int k, cnt;

        if (!slot_holds(&hosts[s])) {
            continue;
        }
        cnt = reserved_names(&hosts[s], names);
        for (k = 0; k < cnt && n < max; k++) {
            snprintf(out[n].path, sizeof(out[n].path), "%s", names[k]);
            snprintf(out[n].real, sizeof(out[n].real), "%s", names[k]);
            n++;
        }
    }
    return n;
}

/* ---- committing: directories, locks, the files ---- */

static void drop_plan(Host *h) {
    if (h->lock_fd >= 0) {
        close(h->lock_fd);
    }
    h->lock_fd = -1;
    h->planned = 0;
}

int pc_cardhost_commit(char *err, size_t err_size) {
    uint32_t s;
    int e = 0;

    /* 1. the directories and the locks of every planned file card: a second instance is found out before anything is read or written */
    for (s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *h = &hosts[s];
        struct stat st;
        int fd;

        if (!h->planned || h->used || h->scratch) {
            continue;
        }
        if (mkdir_p(h->dir, &e) != 0) {
            set_err(err, err_size, "%s: cannot make the directory %s: %s; %s", h->path, h->dir, strerror(e), scratch_hint(s));
            goto fail;
        }
        fd = open(h->lock, O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC, 0644);
        if (fd < 0) {
            set_err(err, err_size, "%s: cannot create the lock file %s: %s; %s", h->path, h->lock, strerror(errno), scratch_hint(s));
            goto fail;
        }
        if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
            set_err(err, err_size, "%s: %s is not a plain file (the lock of the card)", h->path, h->lock);
            close(fd);
            goto fail;
        }
        if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
            int busy = errno == EWOULDBLOCK;

            set_err(err, err_size, "%s: %s", h->path,
                    busy ? "the card is in use by another instance (it holds the lock on the card's .lock file)" : "cannot lock the card");
            close(fd);
            goto fail;
        }
        h->lock_fd = fd;
    }
    /* 2. under the locks, look again: what was planned is what is there; only then is anything created */
    for (s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *h = &hosts[s];
        struct stat st;

        if (!h->planned || h->used || h->scratch) {
            continue;
        }
        if (lstat(h->path, &st) == 0) {
            if (!h->exists) {
                set_err(err, err_size, "%s: the card file appeared while the program started", h->path);
                goto fail;
            }
            if (load_image(h, h->path, 1, err, err_size) != 0) {
                goto fail;
            }
        } else if (h->exists) {
            set_err(err, err_size, "%s: the card file disappeared while the program started", h->path);
            goto fail;
        }
    }
    /* 3. the missing card files, blank */
    for (s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *h = &hosts[s];
        char msg[PATH_ROOM + 128];

        if (!h->planned || h->used || h->scratch || h->exists) {
            continue;
        }
        mcd_make_fresh(h->img);
        if (write_image(h, msg, sizeof(msg)) != 0) {
            set_err(err, err_size, "cannot create the card file: %s; %s", msg, scratch_hint(s));
            goto fail;
        }
        h->writes++;
        h->exists = 1;
    }
    for (s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *h = &hosts[s];

        if (!h->planned || h->used) {
            continue;
        }
        h->used = 1;
        pc_card_attach(s, h->img);
        h->last_gen = pc_card_model()->slot[s].generation;
    }
    return 0;
fail:
    for (s = 0; s < PC_CARDHOST_SLOTS; s++) {
        if (hosts[s].planned && !hosts[s].used) {
            drop_plan(&hosts[s]);
        }
    }
    return -1;
}

int pc_cardhost_open(uint32_t slot, const char *path, int scratch, char *err, size_t err_size) {
    if (pc_cardhost_plan(slot, path, scratch, err, err_size) != 0) {
        return -1;
    }
    if (pc_cardhost_commit(err, err_size) != 0) {
        return -1;
    }
    return 0;
}

/* ---- write-back, signals ---- */

/* From a card call's beginning to the end of its write-back, and in every flush of normal control flow, the termination signals are blocked in
 * this thread, and a handler that runs anyway (another thread's) only notes the signal. The end of the guard unblocks them: a signal that
 * came meanwhile is handled then, with nothing dirty any more (or what could not be written, which the handler tries once more). */
static void guard_enter(void) {
    if (guard++ == 0) {
        pthread_sigmask(SIG_BLOCK, &guard_set, &guard_saved);
    }
}

static void die_of(int sig) {
    signal(sig, SIG_DFL);
    raise(sig);
}

static void guard_leave(void) {
    if (--guard == 0) {
        pthread_sigmask(SIG_SETMASK, &guard_saved, NULL);
        if (pending_signal != 0) {
            die_of((int)pending_signal);
        }
    }
}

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
            point("poll-generation");
            if (h->scratch) {
                h->discarded++;
            } else {
                h->dirty = 1;
            }
        }
    }
}

/* writes back every dirty card; `quiet`: a signal handler (system calls only, no text made from an error) */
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
        } else if (quiet) {
            static const char msg[] = "pc_game: a card could not be saved while the program was ended by a signal\n";

            (void)!write(2, msg, sizeof(msg) - 1);
        } else if (!h->warned) {
            h->warned = 1;
            fprintf(stderr, "pc_game: card %u: NOT SAVED, %s (the card keeps its changes in memory and is written again at the next card call "
                            "and at exit)\n", s + 1, err);
        }
    }
}

void pc_cardhost_flush(void) {
    guard_enter();
    poll_changes();
    point("flush");
    flush_dirty(0);
    guard_leave();
}

static void on_call_begin(void) {
    guard_enter();
    in_call++;
}

static void on_call_end(void) {
    point("call-end");
    if (in_call == 1) {
        poll_changes();
        point("polled");
        flush_dirty(0);
    }
    in_call--;
    guard_leave();
}

static void on_signal(int sig) {
    if (guard > 0) {
        pending_signal = sig;          /* the call (or the write-back) in progress ends first: its changes must not be written half done */
        return;
    }
    in_handler = 1;
    flush_dirty(1);
    in_handler = 0;
    die_of(sig);
}

int pc_cardhost_in_signal_handler(void) {
    return in_handler;
}

/* what the program does before it ends: by exit() (atexit) and before a deliberate abort (pc_runtime_finalize); once */
void pc_cardhost_finalize(void) {
    uint32_t s;

    if (finalized) {
        return;
    }
    finalized = 1;
    if (in_call > 0) {
        fprintf(stderr, "pc_game: the program exits inside a card call: that call's changes are not saved\n");
    } else {
        pc_cardhost_flush();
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

    sigemptyset(&guard_set);
    for (i = 0; i < sizeof(sigs) / sizeof(sigs[0]); i++) {
        sigaddset(&guard_set, sigs[i]);
    }
    pc_card_set_call_hooks(on_call_begin, on_call_end);
    pc_runtime_set_finalizer(pc_cardhost_finalize);
    if (!installed) {
        installed = 1;
        atexit(pc_cardhost_finalize);
    }
    finalized = 0;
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
        memset(h, 0, sizeof(*h));
        h->lock_fd = -1;
    }
    pc_card_set_call_hooks(NULL, NULL);
    pc_runtime_set_finalizer(NULL);
    if (guard > 0) {
        pthread_sigmask(SIG_SETMASK, &guard_saved, NULL);
    }
    guard = 0;
    in_call = 0;
    pending_signal = 0;
    finalized = 0;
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

void pc_cardhost_set_point_hook(void (*hook)(const char *point)) {
    point_hook = hook;
}
