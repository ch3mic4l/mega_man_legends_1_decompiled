/* The output confinement shared by the PC programs that write derived data (docs/pc-port.md, "Output confinement"). */
#include "outpath.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void set_err(char *err, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static void set_err(char *err, size_t n, const char *fmt, ...) {
    va_list ap;

    if (err != NULL && n != 0) {
        va_start(ap, fmt);
        vsnprintf(err, n, fmt, ap);
        va_end(ap);
    }
}

/* dst = a + sep + b, or -1 if it does not fit (no truncation) */
static int join3(char *dst, size_t size, const char *a, const char *sep, const char *b) {
    size_t la = strlen(a), ls = strlen(sep), lb = strlen(b);

    if (la + ls + lb + 1 > size) {
        return -1;
    }
    memmove(dst, a, la);    /* dst may be a */
    memcpy(dst + la, sep, ls);
    memcpy(dst + la + ls, b, lb + 1);
    return 0;
}

int pc_out_join(char *dst, size_t size, const char *dir, const char *name) {
#ifdef _WIN32
    /* File basenames cannot smuggle a Windows separator or an alternate data stream. */
    if (strpbrk(name, "\\:") != NULL) return -1;
#endif
    return join3(dst, size, dir, "/", name);
}

static int normalise(const char *root, const char *dir, char *out, size_t size) {
#ifdef _WIN32
    char joined[PATH_MAX];
    if (dir[0] == '/' || dir[0] == '\\' || (strlen(dir) > 2 && dir[1] == ':')) {
        return pc_win_fullpath(dir, out, size);
    }
    if (join3(joined, sizeof(joined), root, "/", dir) != 0) return -1;
    return pc_win_fullpath(joined, out, size);
#else
    char raw[PATH_MAX], *comp[PATH_MAX / 2], *save = NULL, *tok;
    size_t n = 0, i, len = 0;

    if (dir[0] == '/') {
        if (strlen(dir) >= sizeof(raw)) {
            return -1;
        }
        strcpy(raw, dir);
    } else if (join3(raw, sizeof(raw), root, "/", dir) != 0) {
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
#endif
}

static int has_prefix(const char *path, const char *base) {
    size_t n = strlen(base);

#ifdef _WIN32
    return _strnicmp(path, base, n) == 0
#else
    return strncmp(path, base, n) == 0
#endif
        && (path[n] == '/' || path[n] == 0);
}

static int plain_dir(const char *path) {
    struct stat st;

    return lstat(path, &st) == 0 && S_ISDIR(st.st_mode) && !S_ISLNK(st.st_mode);
}

int pc_out_confine_dir(const char *root, const char *dir, char *normal, size_t size, char *err, size_t err_size) {
    char root_norm[PATH_MAX], root_real[PATH_MAX], base[PATH_MAX], walk[PATH_MAX], real[PATH_MAX], build_real[PATH_MAX];
    const char *bases[2];
    char *rest, *save = NULL, *tok;
    int b, found = -1;

    if (
#ifndef _WIN32
        root[0] != '/' ||
#endif
        normalise(root, root, root_norm, sizeof(root_norm)) != 0 || realpath(root, root_real) == NULL) {
        set_err(err, err_size, "cannot resolve the repository root: %s", root);
        return -1;
    }
    if (normalise(root, dir, normal, size) != 0) {
        set_err(err, err_size, "path too long: %s", dir);
        return -1;
    }
    bases[0] = root_norm;
    bases[1] = root_real;
    for (b = 0; b < 2 && found < 0; b++) {
        if (join3(base, sizeof(base), bases[b], "/", "build") != 0) {
            set_err(err, err_size, "path too long: %s", dir);
            return -1;
        }
        if (has_prefix(normal, base)) {
            found = b;
        }
    }
    if (found < 0) {
        set_err(err, err_size, "not under the repository's build/ directory: %s (repository root %s)", dir, root);
        return -1;
    }
    if (join3(base, sizeof(base), bases[found], "/", "build") != 0 || join3(walk, sizeof(walk), base, "", "") != 0) {
        set_err(err, err_size, "path too long: %s", dir);
        return -1;
    }
    if (!plain_dir(walk)) {
        set_err(err, err_size, "build/ is not a plain directory (for %s)", dir);
        return -1;
    }
    rest = strdup(normal + strlen(base));
    if (rest == NULL) {
        set_err(err, err_size, "out of memory");
        return -1;
    }
    for (tok = strtok_r(rest, "/", &save); tok != NULL; tok = strtok_r(NULL, "/", &save)) {
        if (join3(walk, sizeof(walk), walk, "/", tok) != 0 || !plain_dir(walk)) {
            set_err(err, err_size, "not an existing plain directory (no symbolic link allowed): %s (in %s)", walk, dir);
            free(rest);
            return -1;
        }
    }
    free(rest);
    if (join3(build_real, sizeof(build_real), root_real, "/", "build") != 0 || realpath(normal, real) == NULL ||
        !has_prefix(real, build_real)) {
        set_err(err, err_size, "does not resolve to a place under the repository's build/ directory: %s (repository root %s)", dir, root);
        return -1;
    }
    return 0;
}

FILE *pc_out_open_keep(const char *path, char *err, size_t err_size) {
    struct stat st;
#ifdef _WIN32
    int fd = pc_win_open(path, O_WRONLY | O_CREAT | O_NOFOLLOW, 0644);
#else
    int fd = open(path, O_WRONLY | O_CREAT | O_NOFOLLOW, 0644);
#endif
    FILE *f;

    if (fd < 0) {
        set_err(err, err_size, "cannot write (%s): %s", strerror(errno), path);
        return NULL;
    }
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_nlink != 1) {
        set_err(err, err_size, "not a plain file with a single link: %s", path);
        close(fd);
        return NULL;
    }
    f = fdopen(fd, "wb");
    if (f == NULL) {
        set_err(err, err_size, "cannot write (%s): %s", strerror(errno), path);
        close(fd);
    }
    return f;
}

FILE *pc_out_open(const char *path, char *err, size_t err_size) {
    FILE *f = pc_out_open_keep(path, err, err_size);

    if (f != NULL && ftruncate(fileno(f), 0) != 0) {
        set_err(err, err_size, "cannot truncate (%s): %s", strerror(errno), path);
        fclose(f);
        return NULL;
    }
    return f;
}

int pc_out_name_reserved(const char *base) {
#ifdef _WIN32
    return _strnicmp(base, PC_OUT_TMP_PREFIX, strlen(PC_OUT_TMP_PREFIX)) == 0;
#else
    return strncmp(base, PC_OUT_TMP_PREFIX, strlen(PC_OUT_TMP_PREFIX)) == 0;
#endif
}

int pc_out_tmp_create(const char *dir, char *tmp, size_t tmp_size, char *err, size_t err_size) {
    int fd;

    if (join3(tmp, tmp_size, dir, "/", PC_OUT_TMP_PREFIX "XXXXXX") != 0) {
        set_err(err, err_size, "path too long: %s", dir);
        return -1;
    }
#ifdef _WIN32
    /* Choose a name, then create exclusively through the checked handle path. */
    fd = _mktemp_s(tmp, strlen(tmp) + 1) == 0 ?
        pc_win_open(tmp, O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW, 0600) : -1;
#else
    fd = mkstemp(tmp);     /* O_RDWR | O_CREAT | O_EXCL, mode 0600 */
#endif
    if (fd < 0) {
        set_err(err, err_size, "cannot create a temporary file (%s) in: %s", strerror(errno), dir);
        return -1;
    }
    if (fchmod(fd, 0644) != 0) {
        set_err(err, err_size, "cannot set the mode of a temporary file (%s): %s", strerror(errno), tmp);
        close(fd);
        unlink(tmp);     /* ours: made by mkstemp just now */
        return -1;
    }
    return fd;
}

int pc_out_final_state(const char *path, PcOutState *s, char *err, size_t err_size) {
    struct stat st;

    memset(s, 0, sizeof(*s));
    if (lstat(path, &st) != 0) {
        if (errno == ENOENT) {
            return 0;
        }
        set_err(err, err_size, "cannot examine (%s): %s", strerror(errno), path);
        return -1;
    }
    if (!S_ISREG(st.st_mode)) {
        set_err(err, err_size, "exists and is not a plain file: %s", path);
        return -1;
    }
    if (st.st_nlink != 1) {
        set_err(err, err_size, "not a plain file with a single link: %s", path);
        return -1;
    }
    s->exists = 1;
#ifdef _WIN32
    if (pc_win_identity(path, -1, &s->dev, &s->ino) != 0) {
        set_err(err, err_size, "cannot identify output: %s", path);
        return -1;
    }
#else
    s->dev = (unsigned long long)st.st_dev;
    s->ino = (unsigned long long)st.st_ino;
#endif
    return 0;
}

int pc_out_final_unchanged(const char *path, const PcOutState *s, char *err, size_t err_size) {
    PcOutState now;

    if (pc_out_final_state(path, &now, err, err_size) != 0) {
        return -1;
    }
    if (now.exists != s->exists || now.dev != s->dev || now.ino != s->ino) {
        set_err(err, err_size, "changed since the start of the run: %s", path);
        return -1;
    }
    return 0;
}

#ifdef _WIN32
#define path_compare _stricmp
#define path_compare_n _strnicmp
#else
#define path_compare strcmp
#define path_compare_n strncmp
#endif

int pc_out_name_same(const PcOutName *a, const PcOutName *b) {
    return path_compare(a->path, b->path) == 0 || path_compare(a->real, b->real) == 0;
}

int pc_out_name_listed(const char *path, const char *real, const PcOutName *list, int n) {
    int i;

    for (i = 0; i < n; i++) {
        if (path_compare(path, list[i].path) == 0 || path_compare(real, list[i].real) == 0) {
            return 1;
        }
    }
    return 0;
}

static int numbered(const char *name, const char *stem, const char *suffix) {
    size_t n = strlen(stem), digits = path_compare_n(name, stem, n) == 0 ? strspn(name + n, "0123456789") : 0;

    return digits != 0 && path_compare(name + n + digits, suffix) == 0;
}

int pc_out_name_numbered(const PcOutName *name, const PcOutName *stem, const char *suffix) {
    return numbered(name->path, stem->path, suffix) || numbered(name->real, stem->real, suffix);
}
