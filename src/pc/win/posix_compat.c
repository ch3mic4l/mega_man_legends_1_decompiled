/* The POSIX stand-ins of posix_compat.h (Windows build only; docs/pc-windows.md). */
#include "posix_compat.h"

#include <errno.h>
#include <string.h>
#include <windows.h>

int pc_win_stat(const char *path, struct stat *st) {
    struct stat fst;
    int fd;

    if ((stat)(path, st) != 0) {
        return -1;
    }
    if (S_ISREG(st->st_mode) && (fd = _open(path, _O_RDONLY | _O_BINARY)) >= 0) {
        if (fstat(fd, &fst) == 0) {
            st->st_size = fst.st_size;
        }
        _close(fd);
    }
    return 0;
}

char *pc_win_realpath(const char *path, char *resolved) {
    char full[PATH_MAX];
    DWORD n = GetFullPathNameA(path, sizeof(full), full, NULL);
    char *out;

    if (n == 0 || n >= sizeof(full)) {
        errno = ENAMETOOLONG;
        return NULL;
    }
    if (GetFileAttributesA(full) == INVALID_FILE_ATTRIBUTES) {
        errno = ENOENT;
        return NULL;
    }
    for (char *p = full; *p != '\0'; p++) {     /* one separator, as the callers join with '/' */
        if (*p == '\\') {
            *p = '/';
        }
    }
    /* A path on the current drive loses its drive letter: the runtime's path rules (src/pc/runtime/outpath.c) take an absolute path to start
     * with '/', and "/mml/build" opens on the current drive. A path on another drive keeps "D:/..." and fails those rules (M11: drive-aware
     * paths; docs/pc-windows.md). */
    char cwd[PATH_MAX];
    const char *res = full;

    if (_getcwd(cwd, sizeof(cwd)) != NULL && full[1] == ':' && cwd[1] == ':' && (full[0] | 0x20) == (cwd[0] | 0x20)) {
        res = full + 2;
    }
    out = resolved != NULL ? resolved : malloc(PATH_MAX);
    if (out == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    memcpy(out, res, strlen(res) + 1);
    return out;
}

ssize_t pc_win_pwrite(int fd, const void *buf, size_t n, off_t off) {
    off_t here = lseek(fd, 0, SEEK_CUR);
    ssize_t r;

    if (here < 0 || lseek(fd, off, SEEK_SET) < 0) {
        return -1;
    }
    r = write(fd, buf, (unsigned)n);
    lseek(fd, here, SEEK_SET);
    return r;
}

ssize_t pc_win_getline(char **line, size_t *cap, FILE *f) {
    size_t len = 0;
    int c;

    if (*line == NULL || *cap == 0) {
        *cap = 128;
        *line = malloc(*cap);
        if (*line == NULL) {
            return -1;
        }
    }
    while ((c = fgetc(f)) != EOF) {
        if (len + 2 > *cap) {
            char *grown = realloc(*line, *cap * 2);

            if (grown == NULL) {
                return -1;
            }
            *line = grown;
            *cap *= 2;
        }
        (*line)[len++] = (char)c;
        if (c == '\n') {
            break;
        }
    }
    if (len == 0) {
        return -1;
    }
    (*line)[len] = '\0';
    return (ssize_t)len;
}

int pc_win_nolink(const char *target, const char *path) {
    (void)target;
    (void)path;
    errno = EPERM;
    return -1;
}

int pc_win_setenv(const char *name, const char *value, int overwrite) {
    if (!overwrite && getenv(name) != NULL) {
        return 0;
    }
    return _putenv_s(name, value) == 0 ? 0 : -1;
}

size_t pc_win_mapped_bytes(void) {
    MEMORY_BASIC_INFORMATION mbi;
    const char *p = NULL;
    size_t total = 0;

    while (VirtualQuery(p, &mbi, sizeof(mbi)) == sizeof(mbi)) {
        if (mbi.State != MEM_FREE) {
            total += mbi.RegionSize;
        }
        if ((const char *)mbi.BaseAddress + mbi.RegionSize <= p) {
            break;
        }
        p = (const char *)mbi.BaseAddress + mbi.RegionSize;
    }
    return total;
}
