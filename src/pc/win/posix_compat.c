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
    char *out = resolved != NULL ? resolved : malloc(PATH_MAX);
    if (out == NULL) { errno = ENOMEM; return NULL; }
    if (pc_win_plain_path(path, 0) != 0 || pc_win_fullpath(path, out, PATH_MAX) != 0) {
        if (resolved == NULL) free(out);
        return NULL;
    }
    return out;
}

/* ReOpenFile gives this call its own asynchronous handle: neither WriteFile nor another thread
 * changes the CRT descriptor's cursor. A synchronous handle with OVERLAPPED would still move it.
 * https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-reopenfile */
ssize_t pc_win_pwrite(int fd, const void *buf, size_t n, off_t off) {
    HANDLE original = (HANDLE)_get_osfhandle(fd), h;
    OVERLAPPED ov = {0};
    DWORD done = 0;
    BOOL ok;
    if (off < 0 || n > UINT_MAX) { errno = EINVAL; return -1; }
    if (original == INVALID_HANDLE_VALUE) { errno = EBADF; return -1; }
    h = ReOpenFile(original, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, FILE_FLAG_OVERLAPPED);
    if (h == INVALID_HANDLE_VALUE) { errno = EACCES; return -1; }
    ov.Offset = (DWORD)(unsigned long long)off;
    ov.OffsetHigh = (DWORD)((unsigned long long)off >> 32);
    ov.hEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (ov.hEvent == NULL) { CloseHandle(h); errno = EIO; return -1; }
    ok = WriteFile(h, buf, (DWORD)n, &done, &ov);
    if (!ok && GetLastError() == ERROR_IO_PENDING) ok = GetOverlappedResult(h, &ov, &done, TRUE);
    CloseHandle(ov.hEvent);
    CloseHandle(h);
    if (!ok) { errno = EIO; return -1; }
    return (ssize_t)done;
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
