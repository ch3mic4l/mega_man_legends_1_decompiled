/* The POSIX stand-ins of posix_compat.h (Windows build only; docs/pc-windows.md). */
#include "posix_compat.h"

#include <errno.h>
#include <string.h>
#include <windows.h>

FILE *pc_win_fopen(const char *path, const char *mode) {
    char plain[8];
    size_t i, n = 0;
    int fd, flags;

    if (strchr(mode, 'x') == NULL) {
        return (fopen)(path, mode);
    }
    for (i = 0; mode[i] != '\0' && n + 1 < sizeof(plain); i++) {
        if (mode[i] != 'x') {
            plain[n++] = mode[i];
        }
    }
    plain[n] = '\0';
    flags = _O_CREAT | _O_EXCL | _O_BINARY | (strchr(plain, '+') != NULL ? _O_RDWR : _O_WRONLY);
    if (plain[0] != 'w' || (fd = _open(path, flags, _S_IREAD | _S_IWRITE)) < 0) {
        if (plain[0] != 'w') {
            errno = EINVAL;
        }
        return NULL;
    }
    FILE *f = _fdopen(fd, plain);
    if (f == NULL) {
        _close(fd);
    }
    return f;
}

/* a regular file's size, volume serial and file index, from its handle */
static void handle_identity(HANDLE h, struct stat *st) {
    BY_HANDLE_FILE_INFORMATION info;

    if (h != INVALID_HANDLE_VALUE && GetFileInformationByHandle(h, &info)) {
        unsigned long long index = ((unsigned long long)info.nFileIndexHigh << 32) | info.nFileIndexLow;

        st->st_size = (off_t)(((unsigned long long)info.nFileSizeHigh << 32) | info.nFileSizeLow);
        st->st_dev = info.dwVolumeSerialNumber;
        st->st_rdev = info.dwVolumeSerialNumber;
        st->st_ino = (_ino_t)(index ^ (index >> 16) ^ (index >> 32) ^ (index >> 48));
        st->st_nlink = (short)info.nNumberOfLinks;
    }
}

int pc_win_stat(const char *path, struct stat *st) {
    HANDLE h;

    if ((stat)(path, st) != 0) {
        return -1;
    }
    if (S_ISREG(st->st_mode)) {
        h = CreateFileA(path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        handle_identity(h, st);
        if (h != INVALID_HANDLE_VALUE) {
            CloseHandle(h);
        }
    }
    return 0;
}

int pc_win_fstat(int fd, struct stat *st) {
    if ((fstat)(fd, st) != 0) {
        return -1;
    }
    if (S_ISREG(st->st_mode)) {
        handle_identity((HANDLE)_get_osfhandle(fd), st);
    }
    return 0;
}

int pc_win_rename(const char *from, const char *to) {
    if (!MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING)) {
        errno = GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND ? ENOENT : EACCES;
        return -1;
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
