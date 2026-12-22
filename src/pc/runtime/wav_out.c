/* The WAV writer of the sound output (D9 S7): see wav_out.h. SDL-free. */
#include "wav_out.h"
#include "../path.h"

#include "finalizer.h"

#include <errno.h>
#include <limits.h>
#include <sched.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#define WAV_REPORT_PREFIX "pc_game: --audio-wav: "
#define WAV_CHUNK_FRAMES 1024u

struct PcWavOut {
    FILE *f;
    int fd;
    u32 data;           /* bytes of whole frames written and counted in the header */
    u32 limit;          /* PC_WAV_DATA_MAX, or a test's smaller one (a multiple of 4) */
    u32 fail_after;     /* test: a write that would pass this many data bytes fails; UINT32_MAX = never */
    int stopped;        /* 0, 1 = limit, 2 = write error */
    u32 messages;
    FILE *report;
    char path[PATH_MAX + 8];
    void (*test_hook)(int phase);
};

/* The armed WAV (pc_wav_arm_signal), as the signal finalizer sees it: its descriptor (-1 = none) and the committed data size, published
 * only after the frames it counts are written. sig_users counts finalizers inside their pwrite: close waits for 0 before the fclose. */
static _Atomic int sig_fd = -1;
static _Atomic u32 sig_data;
static _Atomic int sig_users;
static PcWavOut *sig_owner;

_Static_assert(ATOMIC_INT_LOCK_FREE == 2, "a signal handler reads these: they must be lock-free");

static void set_err(char *err, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static void set_err(char *err, size_t n, const char *fmt, ...) {
    va_list ap;

    if (err == NULL || n == 0) {
        return;
    }
    va_start(ap, fmt);
    vsnprintf(err, n, fmt, ap);
    va_end(ap);
}

static void report(PcWavOut *w, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

static void report(PcWavOut *w, const char *fmt, ...) {
    va_list ap;

    w->messages++;
    if (w->report == NULL) {
        return;
    }
    fputs(WAV_REPORT_PREFIX, w->report);
    va_start(ap, fmt);
    vfprintf(w->report, fmt, ap);
    va_end(ap);
    fputc('\n', w->report);
    fflush(w->report);
}

/* n little-endian bytes of v at byte off of the header buffer h */
static void put_le(u8 *h, u32 off, u32 v, u32 n) {
    u32 i;

    for (i = 0; i < n; i++) {
        h[off + i] = (u8)((v >> (8u * i)) & 0xFFu);
    }
}

void pc_wav_header(u8 out[PC_WAV_HEADER_BYTES], u32 data_bytes) {
    if (data_bytes > PC_WAV_DATA_MAX) {
        data_bytes = PC_WAV_DATA_MAX;
    }
    memcpy(out + 0, "RIFF", 4);
    put_le(out, 4, 36u + data_bytes, 4u);         /* the RIFF size: everything after these 8 bytes */
    memcpy(out + 8, "WAVE", 4);
    memcpy(out + 12, "fmt ", 4);
    put_le(out, 16, 16u, 4u);                     /* the fmt chunk's size for PCM */
    put_le(out, 20, 1u, 2u);                      /* format 1: PCM */
    put_le(out, 22, PC_WAV_CHANNELS, 2u);
    put_le(out, 24, PC_WAV_RATE, 4u);
    put_le(out, 28, PC_WAV_BYTE_RATE, 4u);
    put_le(out, 32, PC_WAV_BLOCK_ALIGN, 2u);
    put_le(out, 34, PC_WAV_BITS, 2u);
    memcpy(out + 36, "data", 4);
    put_le(out, 40, data_bytes, 4u);
}

/* ramhash's rule (resolve_output there): a file name, not a temporary file's, in a directory confined under <root>/build. */
int pc_wav_resolve(const char *root, const char *file, PcOutName *name, char *err, size_t err_size) {
    char dir[PATH_MAX], normal[PATH_MAX], real_dir[PATH_MAX];
    const char *slash = pc_path_last_separator(file, PC_WINDOWS_PATHS);
    const char *base = file + (slash != NULL ? (size_t)(slash - file) + 1u : 0u);
    PcOutState state;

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
    } else if (PC_WINDOWS_PATHS && pc_path_drive(file) && slash == file + 2) {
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
    if (pc_out_confine_dir(root, dir, normal, sizeof(normal), err, err_size) != 0) {
        return -1;
    }
    if (pc_out_join(name->path, PATH_MAX, normal, base) != 0) {
        set_err(err, err_size, "path too long: %s", file);
        return -1;
    }
    if (realpath(normal, real_dir) == NULL || pc_out_join(name->real, PATH_MAX, real_dir, base) != 0) {
        set_err(err, err_size, "cannot resolve the directory: %s", file);
        return -1;
    }
    return pc_out_final_state(name->path, &state, err, err_size);
}

static int write_all(int fd, const u8 *p, size_t n, size_t *done) {
    *done = 0;
    while (*done < n) {
        ssize_t k = write(fd, p + *done, n - *done);

        if (k < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (k == 0) {
            errno = EIO;
            return -1;
        }
        *done += (size_t)k;
    }
    return 0;
}

static int write_header(PcWavOut *w) {
    u8 h[PC_WAV_HEADER_BYTES];
    size_t done = 0;

    pc_wav_header(h, w->data);
    while (done < sizeof(h)) {
        ssize_t k = pwrite(w->fd, h + done, sizeof(h) - done, (off_t)done);

        if (k < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (k == 0) {
            errno = EIO;
            return -1;
        }
        done += (size_t)k;
    }
    return 0;
}

/* the committed data size: after the frames it counts are written, before the header is rewritten from it */
static void publish(PcWavOut *w) {
    if (w == sig_owner) {
        atomic_store(&sig_data, w->data);
    }
}

static void test_point(PcWavOut *w, int phase) {
    if (w->test_hook != NULL) {
        w->test_hook(phase);
    }
}

/* A write error: one message, the WAV stops; the file is cut back to the frames the header counts (best effort) and keeps them. */
static void stop_on_error(PcWavOut *w, const char *what, int e) {
    w->stopped = 2;
    report(w, "%s failed (%s) after %u data bytes: the WAV stops here, the game runs on: %s", what, strerror(e), (unsigned)w->data,
           w->path);
    if (ftruncate(w->fd, (off_t)PC_WAV_HEADER_BYTES + (off_t)w->data) != 0) {
        /* the header still names the right data size; trailing bytes past it are not part of the WAV */
    }
    (void)write_header(w);
}

PcWavOut *pc_wav_open(const char *root, const char *file, char *err, size_t err_size) {
    PcOutName name;
    PcWavOut *w;

    if (pc_wav_resolve(root, file, &name, err, err_size) != 0) {
        return NULL;
    }
    w = calloc(1, sizeof(*w));
    if (w == NULL) {
        set_err(err, err_size, "out of memory");
        return NULL;
    }
    w->f = pc_out_open(name.path, err, err_size);
    if (w->f == NULL) {
        free(w);
        return NULL;
    }
    w->fd = fileno(w->f);
    w->limit = PC_WAV_DATA_MAX;
    w->fail_after = UINT32_MAX;
    w->report = stderr;
    snprintf(w->path, sizeof(w->path), "%s", name.path);
    {
        u8 h[PC_WAV_HEADER_BYTES];
        size_t done;

        pc_wav_header(h, 0);
        if (write_all(w->fd, h, sizeof(h), &done) != 0) {
            set_err(err, err_size, "cannot write the header (%s): %s", strerror(errno), w->path);
            fclose(w->f);
            free(w);
            return NULL;
        }
    }
    return w;
}

u32 pc_wav_write(PcWavOut *w, const s16 *lr, u32 nframes) {
    u8 buf[WAV_CHUNK_FRAMES * PC_WAV_BLOCK_ALIGN];
    u32 room, written = 0;

    if (w == NULL || w->stopped || nframes == 0) {
        return 0;
    }
    room = (w->limit - w->data) / PC_WAV_BLOCK_ALIGN;
    if (nframes > room) {
        nframes = room;
    }
    while (written < nframes) {
        u32 n = nframes - written, i, bytes;
        size_t done;

        if (n > WAV_CHUNK_FRAMES) {
            n = WAV_CHUNK_FRAMES;
        }
        for (i = 0; i < n * 2u; i++) {
            put_le(buf, i * 2u, (u16)lr[(written * 2u) + i], 2u);
        }
        bytes = n * PC_WAV_BLOCK_ALIGN;
        if (w->fail_after != UINT32_MAX && w->data + bytes > w->fail_after) {
            stop_on_error(w, "writing the frames", ENOSPC);
            return written;
        }
        test_point(w, PC_WAV_TEST_BEFORE_APPEND);
        if (write_all(w->fd, buf, bytes, &done) != 0) {
            int e = errno;

            w->data += (u32)(done / PC_WAV_BLOCK_ALIGN) * PC_WAV_BLOCK_ALIGN;
            written += (u32)(done / PC_WAV_BLOCK_ALIGN);
            publish(w);
            stop_on_error(w, "writing the frames", e);
            return written;
        }
        w->data += bytes;
        written += n;
        publish(w);
        test_point(w, PC_WAV_TEST_AFTER_PUBLISH);
    }
    if (write_header(w) != 0) {
        stop_on_error(w, "rewriting the header", errno);
        return written;
    }
    if (w->data >= w->limit) {
        w->stopped = 1;
        report(w, "the WAV reached its size limit (%u data bytes: the RIFF sizes are 32 bits): it stops here, the game runs on: %s",
               (unsigned)w->data, w->path);
    }
    return written;
}

int pc_wav_close(PcWavOut *w) {
    int rc = 0;

    if (w == NULL) {
        return 0;
    }
    if (w == sig_owner) {
        atomic_store(&sig_fd, -1);          /* no finalizer starts on this descriptor from here on ... */
        while (atomic_load(&sig_users) != 0) {
            sched_yield();                  /* ... and one that has started (another thread's handler) ends first */
        }
        sig_owner = NULL;
    }
    if (w->stopped == 2) {
        rc = -1;
    } else if (write_header(w) != 0) {
        report(w, "rewriting the header on close failed (%s): %s", strerror(errno), w->path);
        rc = -1;
    }
    if (fclose(w->f) != 0 && rc == 0) {
        report(w, "closing failed (%s): %s", strerror(errno), w->path);
        rc = -1;
    }
    free(w);
    return rc;
}

void pc_wav_signal_finalize(void) {
    int saved_errno = errno, fd;
    u8 h[PC_WAV_HEADER_BYTES];
    size_t done = 0;

    atomic_fetch_add(&sig_users, 1);
    fd = atomic_load(&sig_fd);
    if (fd >= 0) {
        pc_wav_header(h, atomic_load(&sig_data));
        while (done < sizeof(h)) {
            ssize_t k = pwrite(fd, h + done, sizeof(h) - done, (off_t)done);

            if (k < 0 && errno == EINTR) {
                continue;
            }
            if (k <= 0) {
                break;
            }
            done += (size_t)k;
        }
    }
    atomic_fetch_sub(&sig_users, 1);
    errno = saved_errno;
}

int pc_wav_arm_signal(PcWavOut *w) {
    if (w == NULL || (sig_owner != NULL && sig_owner != w)) {
        return -1;
    }
    sig_owner = w;
    atomic_store(&sig_data, w->data);
    atomic_store(&sig_fd, w->fd);
    return pc_runtime_add_signal_finalizer(pc_wav_signal_finalize);
}

u32 pc_wav_data_bytes(const PcWavOut *w) {
    return w != NULL ? w->data : 0;
}

int pc_wav_stopped(const PcWavOut *w) {
    return w != NULL ? w->stopped : 0;
}

u32 pc_wav_messages(const PcWavOut *w) {
    return w != NULL ? w->messages : 0;
}

const char *pc_wav_path(const PcWavOut *w) {
    return w != NULL ? w->path : "";
}

void pc_wav_set_report(PcWavOut *w, FILE *report_to) {
    if (w != NULL) {
        w->report = report_to;
    }
}

void pc_wav_test_set_limit(PcWavOut *w, u32 data_max) {
    if (w == NULL) {
        return;
    }
    if (data_max > PC_WAV_DATA_MAX) {
        data_max = PC_WAV_DATA_MAX;
    }
    w->limit = data_max - (data_max % PC_WAV_BLOCK_ALIGN);
    if (w->limit < w->data) {
        w->limit = w->data;
    }
}

void pc_wav_test_fail_after(PcWavOut *w, u32 bytes) {
    if (w != NULL) {
        w->fail_after = bytes;
    }
}

void pc_wav_test_set_hook(PcWavOut *w, void (*hook)(int phase)) {
    if (w != NULL) {
        w->test_hook = hook;
    }
}
