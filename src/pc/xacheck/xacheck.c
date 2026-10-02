/* M6 exit test 4, the C side (`make pc-xa`, tools/pc/xa_check.py): every named (file, channel) of an XA file decoded through the CD
 * layer, the way the game reads it, and the decoder's PCM written to disk for the Python wrapper to compare with tools/pc/xa_ref.py.
 *
 *     pc_xacheck --cue FILE --lba N --count N --out DIR --stream FILE:CHANNEL [--stream ...]
 *
 * For each stream: Setmode 0xC8 (double speed, XA-ADPCM, filter), Setfilter (file, channel), Setloc N, ReadS, the model moved one
 * tick at a time until `count` sectors were read, Pause; the decoder (src/pc/cd/xa.c) sits on the drive's XA sink and its raw output,
 * before the CdMix volumes, goes to DIR/f<file>c<channel>.pcm as S16LE in the decoder's native layout. The image is opened read-only
 * (the CD layer's reader). One line per stream with counts, the format and a SHA-1 of the PCM (no samples are printed), and a last
 * line `pc-xacheck: PASS (...)` / `FAIL (...)`; the PASS only says the program ran: the comparison with the reference is the
 * wrapper's. Exit 0 / 1 / 2 (usage, the image cannot be opened, or DIR is not an existing directory under <repository root>/build:
 * the root is baked in at build time, a relative DIR is relative to it, and build/ and every component below it must be a plain
 * directory, no symbolic link). No game data is stored: the PCM goes under build/ only, and each file is opened without following
 * a symbolic link, only if it is a plain file with a single hard link, and truncated after those checks. */
#include "psyq/libcd.h"

#include "cd_drive.h"
#include "cd_image.h"
#include "runtime.h"
#include "sha1.h"
#include "xa.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define MAX_STREAMS 64

typedef struct {
    FILE *f;
    PcSha1 sha;
    uint64_t bytes;
    u32 format_changes;
    int channels;
    u32 rate;
    int failed;
} Out;

/* The confinement of the output (the decoded samples are game data). The allowed place is <repository root>/build, the root being
 * PC_REPO_ROOT, an absolute path tools/pc/configure_pc.py bakes in when it builds this program: it does not depend on the current
 * directory, so a copy run from anywhere else cannot be pointed at another tree's build/. `dir` is made absolute (a relative one is
 * relative to the repository root, not the current directory) and normalised lexically into `normal`; it must lie under
 * <root>/build (the root as written or as realpath() names it), build/ itself must be a plain directory (not a symbolic link) and
 * so must every component below it. */
#ifndef PC_REPO_ROOT
#error "PC_REPO_ROOT must be defined (tools/pc/configure_pc.py passes it)"
#endif

/* dst = a + sep + b, or -1 if it does not fit (no truncation) */
static int join(char *dst, size_t size, const char *a, const char *sep, const char *b) {
    size_t la = strlen(a), ls = strlen(sep), lb = strlen(b);

    if (la + ls + lb + 1 > size) {
        return -1;
    }
    memmove(dst, a, la);    /* dst may be a */
    memcpy(dst + la, sep, ls);
    memcpy(dst + la + ls, b, lb + 1);
    return 0;
}

static int normalise(const char *dir, char *out, size_t size) {
    char raw[PATH_MAX], *comp[PATH_MAX / 2], *save = NULL, *tok;
    size_t n = 0, i, len = 0;

    if (dir[0] == '/') {
        if (strlen(dir) >= sizeof(raw)) {
            return -1;
        }
        strcpy(raw, dir);
    } else if (join(raw, sizeof(raw), PC_REPO_ROOT, "/", dir) != 0) {
        return -1;
    }
    for (tok = strtok_r(raw, "/", &save); tok != NULL; tok = strtok_r(NULL, "/", &save)) {
        if (strcmp(tok, ".") == 0) {
            continue;
        }
        if (strcmp(tok, "..") == 0) {
            if (n > 0) {
                n--;
            }
            continue;
        }
        comp[n++] = tok;
    }
    out[0] = 0;
    for (i = 0; i < n; i++) {
        int w = snprintf(out + len, size - len, "/%s", comp[i]);

        if (w < 0 || (size_t)w >= size - len) {
            return -1;
        }
        len += (size_t)w;
    }
    if (n == 0) {
        strcpy(out, "/");
    }
    return 0;
}

static int has_prefix(const char *path, const char *base) {
    size_t n = strlen(base);

    return strncmp(path, base, n) == 0 && (path[n] == '/' || path[n] == 0);
}

static int plain_dir(const char *path) {
    struct stat st;

    return lstat(path, &st) == 0 && S_ISDIR(st.st_mode) && !S_ISLNK(st.st_mode);
}

static int confine_dir(const char *dir, char *normal, size_t size) {
    char root_norm[PATH_MAX], root_real[PATH_MAX], base[PATH_MAX], walk[PATH_MAX], real[PATH_MAX], build_real[PATH_MAX];
    const char *bases[2];
    char *rest, *save = NULL, *tok;
    int b, found = -1;

    if (PC_REPO_ROOT[0] != '/' || normalise(PC_REPO_ROOT, root_norm, sizeof(root_norm)) != 0 ||
        realpath(PC_REPO_ROOT, root_real) == NULL) {
        fprintf(stderr, "pc-xacheck: cannot resolve the repository root %s\n", PC_REPO_ROOT);
        return -1;
    }
    if (normalise(dir, normal, size) != 0) {
        fprintf(stderr, "pc-xacheck: %s: path too long\n", dir);
        return -1;
    }
    bases[0] = root_norm;
    bases[1] = root_real;
    for (b = 0; b < 2 && found < 0; b++) {
        if (join(base, sizeof(base), bases[b], "/", "build") != 0) {
            return -1;
        }
        if (has_prefix(normal, base)) {
            found = b;
        }
    }
    if (found < 0) {
        fprintf(stderr, "pc-xacheck: %s: not under %s/build\n", dir, PC_REPO_ROOT);
        return -1;
    }
    if (join(base, sizeof(base), bases[found], "/", "build") != 0 || join(walk, sizeof(walk), base, "", "") != 0) {
        return -1;
    }
    if (!plain_dir(walk)) {
        fprintf(stderr, "pc-xacheck: %s: build/ is not a plain directory\n", dir);
        return -1;
    }
    rest = strdup(normal + strlen(base));
    if (rest == NULL) {
        return -1;
    }
    for (tok = strtok_r(rest, "/", &save); tok != NULL; tok = strtok_r(NULL, "/", &save)) {
        if (join(walk, sizeof(walk), walk, "/", tok) != 0 || !plain_dir(walk)) {
            fprintf(stderr, "pc-xacheck: %s: %s is not an existing plain directory (no symbolic link allowed)\n", dir, walk);
            free(rest);
            return -1;
        }
    }
    free(rest);
    if (join(build_real, sizeof(build_real), root_real, "/", "build") != 0 || realpath(normal, real) == NULL || !has_prefix(real, build_real)) {
        fprintf(stderr, "pc-xacheck: %s: does not resolve to a place under %s/build\n", dir, PC_REPO_ROOT);
        return -1;
    }
    return 0;
}

/* an output file in the confined directory: never through a symbolic link, only a plain file with one hard link; emptied after the checks */
static FILE *open_output(const char *path) {
    struct stat st;
    int fd = open(path, O_WRONLY | O_CREAT | O_NOFOLLOW, 0644);
    FILE *f;

    if (fd < 0) {
        fprintf(stderr, "pc-xacheck: cannot write %s (%s)\n", path, strerror(errno));
        return NULL;
    }
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_nlink != 1 || ftruncate(fd, 0) != 0) {
        fprintf(stderr, "pc-xacheck: %s is not a plain file with a single link\n", path);
        close(fd);
        return NULL;
    }
    f = fdopen(fd, "wb");
    if (f == NULL) {
        close(fd);
    }
    return f;
}

static void on_fatal(const char *message) {
    fprintf(stderr, "ps1: %s\n", message);
    printf("pc-xacheck: FAIL (fatal: %s)\n", message);
    exit(1);
}

static int usage(const char *why) {
    fprintf(stderr, "pc-xacheck: %s\n", why);
    fprintf(stderr, "usage: pc_xacheck --cue FILE --lba N --count N --out DIR --stream FILE:CHANNEL [--stream ...]\n");
    printf("pc-xacheck: FAIL (usage: %s)\n", why);
    return 2;
}

static void on_raw(const s16 *samples, int channels, u32 frames, u32 rate, void *user) {
    Out *o = (Out *)user;
    size_t n = (size_t)frames * (size_t)channels;
    u8 *le = malloc(n * 2);
    size_t i;

    if (le == NULL) {
        o->failed = 1;
        return;
    }
    for (i = 0; i < n; i++) {    /* S16LE whatever the host's byte order */
        le[i * 2] = (u8)((u16)samples[i] & 0xFF);
        le[i * 2 + 1] = (u8)((u16)samples[i] >> 8);
    }
    if (o->channels != channels || o->rate != rate) {
        o->format_changes++;
        o->channels = channels;
        o->rate = rate;
    }
    if (fwrite(le, 1, n * 2, o->f) != n * 2) {
        o->failed = 1;
    }
    pc_sha1_update(&o->sha, le, n * 2);
    o->bytes += n * 2;
    free(le);
}

/* one stream: the game's read pattern for XA, then the numbers. 0, or -1 */
static int run_stream(const char *dir, u32 file, u32 channel, s32 lba, u32 count, int *decoded_sectors) {
    static PcXaSink sink;
    char path[PATH_MAX], name[32], hex[41];
    u8 res[8], pos[4], fc[2], mode = 0xC8, digest[20];
    PcCdStats s;
    u32 before, guard = 0;
    Out o;

    snprintf(name, sizeof(name), "f%02xc%02x.pcm", file, channel);
    if (join(path, sizeof(path), dir, "/", name) != 0) {
        fprintf(stderr, "pc-xacheck: output path too long\n");
        return -1;
    }
    memset(&o, 0, sizeof(o));
    o.f = open_output(path);
    if (o.f == NULL) {
        return -1;
    }
    pc_sha1_init(&o.sha);
    pc_xa_sink_init(&sink, on_raw, NULL, &o);
    pc_xa_sink_install(&sink);
    if (CdControlB(PC_CD_CMD_SETMODE, &mode, res) != 1) {
        return -1;
    }
    fc[0] = (u8)file;
    fc[1] = (u8)channel;
    if (CdControlB(PC_CD_CMD_SETFILTER, fc, res) != 1) {
        return -1;
    }
    CdIntToPos(lba, pos);
    if (CdControlB(PC_CD_CMD_SETLOC, pos, res) != 1) {
        return -1;
    }
    CdReadyCallback(NULL);
    pc_cd_get_stats(&s);
    before = s.sectors_read;
    if (CdControlB(PC_CD_CMD_READS, NULL, res) != 1) {
        return -1;
    }
    do {
        pc_cd_advance(1);
        pc_cd_get_stats(&s);
        if (++guard > 100000u + count * 200u) {
            fprintf(stderr, "pc-xacheck: the read made no progress\n");
            return -1;
        }
    } while (s.sectors_read < before + count);
    while (CdSync(1, res) == 0) {
    }
    while (CdControl(PC_CD_CMD_PAUSE, NULL, res) == 0) {
    }
    if (CdSync(0, res) != 2) {
        return -1;
    }
    pc_cd_get_stats(&s);
    if (s.sectors_read != before + count) {
        fprintf(stderr, "pc-xacheck: read %u sectors, wanted %u\n", (unsigned)(s.sectors_read - before), (unsigned)count);
        return -1;
    }
    pc_xa_sink_remove();
    if (fclose(o.f) != 0 || o.failed) {
        fprintf(stderr, "pc-xacheck: writing %s failed\n", path);
        return -1;
    }
    pc_sha1_final(&o.sha, digest);
    pc_sha1_hex(digest, hex);
    printf("stream file=%u channel=%u sectors=%u frames=%llu bytes=%llu channels=%d rate=%u formats=%u resets=%u reserved=%u sha1=%s\n",
           (unsigned)file, (unsigned)channel, (unsigned)sink.sectors, (unsigned long long)sink.frames, (unsigned long long)o.bytes,
           o.channels, (unsigned)o.rate, (unsigned)o.format_changes, (unsigned)sink.resets, (unsigned)sink.reserved, hex);
    *decoded_sectors += (int)sink.sectors;
    return 0;
}

int main(int argc, char **argv) {
    const char *cue = NULL, *out = NULL;
    long lba = -1, count = -1;
    u32 sf[MAX_STREAMS], sc[MAX_STREAMS];
    int ns = 0, i, total = 0;
    char err[PC_CD_ERR_SIZE], outdir[PATH_MAX];

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--cue") == 0 && i + 1 < argc) {
            cue = argv[++i];
        } else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            out = argv[++i];
        } else if (strcmp(argv[i], "--lba") == 0 && i + 1 < argc) {
            lba = strtol(argv[++i], NULL, 0);
        } else if (strcmp(argv[i], "--count") == 0 && i + 1 < argc) {
            count = strtol(argv[++i], NULL, 0);
        } else if (strcmp(argv[i], "--stream") == 0 && i + 1 < argc) {
            char *colon, *end;
            unsigned long f, c;

            if (ns >= MAX_STREAMS) {
                return usage("too many --stream");
            }
            f = strtoul(argv[++i], &colon, 0);
            if (*colon != ':' || f > 255) {
                return usage("--stream is not FILE:CHANNEL");
            }
            c = strtoul(colon + 1, &end, 0);
            if (*end != 0 || c > 255) {
                return usage("--stream is not FILE:CHANNEL");
            }
            sf[ns] = (u32)f;
            sc[ns] = (u32)c;
            ns++;
        } else {
            return usage("unknown or incomplete argument");
        }
    }
    if (cue == NULL || out == NULL || lba < 0 || count <= 0 || ns == 0) {
        return usage("--cue, --out, --lba, --count and at least one --stream are required");
    }
    if (confine_dir(out, outdir, sizeof(outdir)) != 0) {
        printf("pc-xacheck: FAIL (--out is not an existing directory under the repository's build/)\n");
        return 2;
    }
    out = outdir;
    ps1_set_fatal_hook(on_fatal);
    if (pc_cd_open_image(cue, err, sizeof(err)) != 0) {
        fprintf(stderr, "pc-xacheck: %s\n", err);
        printf("pc-xacheck: FAIL (cannot open the image: %s)\n", err);
        return 2;
    }
    if (CdInit() != 1) {
        printf("pc-xacheck: FAIL (CdInit)\n");
        return 1;
    }
    for (i = 0; i < ns; i++) {
        if (run_stream(out, sf[i], sc[i], (s32)lba, (u32)count, &total) != 0) {
            printf("pc-xacheck: FAIL (stream %u:%u)\n", (unsigned)sf[i], (unsigned)sc[i]);
            return 1;
        }
    }
    printf("pc-xacheck: PASS (%d streams, %d sectors decoded from %ld sectors read per stream)\n", ns, total, count);
    return 0;
}
