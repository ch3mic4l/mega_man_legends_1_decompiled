/* Windows filesystem services. Kept away from Psy-Q-facing translation units. */
#include "posix_compat.h"
#include "../game/old_path.h"
#include <errno.h>
#include <stdarg.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>
#include <shlobj.h>

#define PC_OLD_NAME_MAX 4096 /* PC_USER_PATH_MAX: a settings path may be longer than PATH_MAX */

static int wide(const char *path, wchar_t out[PATH_MAX]) {
    if (!MultiByteToWideChar(CP_ACP, 0, path, -1, out, PATH_MAX)) {
        errno = ENAMETOOLONG;
        return -1;
    }
    return 0;
}

static int narrow(const wchar_t *path, char *out, size_t size) {
    /* pc_game's manifest makes the code page UTF-8, for which Windows refuses the best-fit flag and the lost-character result */
    UINT page = GetACP();
    BOOL lost = FALSE, utf8 = page == CP_UTF8;
    if (!WideCharToMultiByte(page, utf8 ? WC_ERR_INVALID_CHARS : WC_NO_BEST_FIT_CHARS, path, -1, out, (int)size, NULL, utf8 ? NULL : &lost) || lost) {
        errno = ENAMETOOLONG;
        return -1;
    }
    for (char *p = out; *p; p++) if (*p == '\\') *p = '/';
    return 0;
}

int pc_win_fullpath(const char *path, char *out, size_t size) {
    wchar_t input[PATH_MAX], full[PATH_MAX];
    DWORD n;
    if (wide(path, input) != 0) return -1;
    n = GetFullPathNameW(input, PATH_MAX, full, NULL);
    if (n == 0 || n >= PATH_MAX) { errno = ENAMETOOLONG; return -1; }
    return narrow(full, out, size);
}

/* An installed app (a console's always) runs in an app container: Windows keeps the folders above the app's own closed to it, even
 * for a look. -1: not asked yet; the tests set it. */
static int app_container = -1;
int pc_win_app_container(void) {
    DWORD is = 0, n;
    if (app_container < 0) /* -4: this process's own token (GetCurrentProcessToken) */
        app_container = GetTokenInformation((HANDLE)(LONG_PTR)-4, TokenIsAppContainer, &is, sizeof(is), &n) && is != 0;
    return app_container;
}

/* Check every component, including ancestors of build/. A missing final file is allowed only for creation.
 * Refuse device/UNC names and alternate data streams: these are not ordinary output files.
 * In an app container a parent that answers "access denied" is passed over: whether IT is a link is then not known. The first folder
 * below the last such parent is the anchor (its length in *anchor, 0: every parent was seen): it and all below it are checked as ever. */
static int plain_path(const char *path, int missing_leaf, size_t *anchor) {
    char full[PATH_MAX];
    wchar_t w[PATH_MAX];
    size_t n;
    int hidden = 0;
    *anchor = 0;
    if (pc_win_fullpath(path, full, sizeof(full)) != 0 || wide(full, w) != 0) return -1;
    if (w[1] != L':' || w[2] != L'/') { errno = EACCES; return -1; }
    n = wcslen(w);
    for (size_t i = 3; i <= n; i++) {
        wchar_t save = w[i];
        DWORD attrs;
        if (save == L':') { errno = EACCES; return -1; }
        if (save != L'/' && save != 0) continue;
        w[i] = 0;
        attrs = GetFileAttributesW(w);
        w[i] = save;
        if (attrs == INVALID_FILE_ATTRIBUTES) {
            DWORD e = GetLastError();
            if (e == ERROR_ACCESS_DENIED && i < n && pc_win_app_container()) { hidden = 1; *anchor = 0; continue; }
            if (hidden && *anchor == 0) { errno = EACCES; return -1; } /* a new name right in a folder nobody could look at */
            if (missing_leaf && i == n && e == ERROR_FILE_NOT_FOUND) return 0;
            errno = e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND ? ENOENT : EACCES;
            return -1;
        }
        if (attrs & FILE_ATTRIBUTE_REPARSE_POINT) { errno = ELOOP; return -1; }
        if (i < n && !(attrs & FILE_ATTRIBUTE_DIRECTORY)) { errno = ENOTDIR; return -1; }
        if (hidden && *anchor == 0) {
            if (!(attrs & FILE_ATTRIBUTE_DIRECTORY)) { errno = EACCES; return -1; } /* a file there: no folder to judge it by */
            *anchor = i;
        }
    }
    return 0;
}

int pc_win_plain_path(const char *path, int missing_leaf) {
    return plain_path(path, missing_leaf, &(size_t){0});
}

/* The object's real name without its drive or volume. Links are resolved in it; unlike the "normalized" name it needs no look at the parents. */
static int name_on_volume(HANDLE h, wchar_t out[PATH_MAX]) {
    union { FILE_NAME_INFO info; char room[sizeof(FILE_NAME_INFO) + PATH_MAX * sizeof(wchar_t)]; } u;
    size_t n;
    if (!GetFileInformationByHandleEx(h, FileNameInfo, &u, sizeof(u))) return -1;
    n = u.info.FileNameLength / sizeof(wchar_t);
    if (n == 0 || n >= PATH_MAX) return -1;
    memcpy(out, u.info.FileName, n * sizeof(wchar_t));
    out[n] = 0;
    return 0;
}

/* `h` lies in the opened folder `top` under `rest` (a separator and a name, or more): the same volume, and its real name is the folder's
 * plus `rest`. No drive name is needed: a console refuses every form of a real name that holds one. */
static int below(HANDLE top, HANDLE h, const wchar_t *rest) {
    wchar_t actual[PATH_MAX], folder[PATH_MAX];
    BY_HANDLE_FILE_INFORMATION a, b;
    size_t n;
    if (!GetFileInformationByHandle(top, &a) || !GetFileInformationByHandle(h, &b) || a.dwVolumeSerialNumber != b.dwVolumeSerialNumber ||
        !(a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || (a.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
        name_on_volume(top, folder) != 0 || name_on_volume(h, actual) != 0) return 0;
    n = wcslen(folder);
    if (n > 0 && folder[n - 1] == L'\\') n--; /* a volume's own folder */
    return _wcsnicmp(actual, folder, n) == 0 && _wcsicmp(actual + n, rest) == 0;
}

int pc_win_handle_in(void *folder, void *file, const char *name) {
    wchar_t rest[PATH_MAX];
    rest[0] = L'\\';
    if (!MultiByteToWideChar(CP_ACP, 0, name, -1, rest + 1, PATH_MAX - 1) || wcspbrk(rest + 1, L"/\\:") != NULL) return 0;
    return below(folder, file, rest);
}

int pc_win_volume_name(void *handle, char *out, size_t size) {
    wchar_t name[PATH_MAX];
    BY_HANDLE_FILE_INFORMATION info;
    if (size < 10 || !GetFileInformationByHandle(handle, &info) || name_on_volume(handle, name) != 0) return -1;
    snprintf(out, size, "%08lx:", info.dwVolumeSerialNumber);
    return narrow(name, out + 9, size - 9);
}

/* The opened object lies where the path says, seen from the anchor: the same volume, and its real name is the anchor's real name plus the
 * rest of the path. A drive letter that stands for something else (a console's Q:) and what is above the anchor do not matter to this. */
static int below_anchor(HANDLE h, wchar_t *expected, size_t anchor) {
    wchar_t save = expected[anchor];
    HANDLE a;
    int ok;
    expected[anchor] = 0;
    a = CreateFileW(expected, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING,
                    FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS, NULL);
    expected[anchor] = save;
    if (a == INVALID_HANDLE_VALUE) return -1;
    ok = below(a, h, expected + anchor);
    CloseHandle(a);
    return ok ? 0 : -1;
}

/* Also validate the opened object, so a final reparse point is never followed and an ancestor redirect
 * between the name check and open is detected before bytes are written or truncated. */
static int checked_handle(HANDLE h, const char *path, BY_HANDLE_FILE_INFORMATION *info) {
    wchar_t actual[PATH_MAX], expected[PATH_MAX], input[PATH_MAX];
    size_t anchor = 0;
    DWORD n;
    if (h == INVALID_HANDLE_VALUE || !GetFileInformationByHandle(h, info) ||
        (info->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) || wide(path, input) != 0) return -1;
    n = GetFullPathNameW(input, PATH_MAX, expected, NULL);
    if (n == 0 || n >= PATH_MAX) return -1;
    for (wchar_t *p = expected; *p; p++) if (*p == L'/') *p = L'\\';
    if (pc_win_app_container() && plain_path(path, 0, &anchor) != 0) return -1;
    if (anchor != 0) return below_anchor(h, expected, anchor);
    n = GetFinalPathNameByHandleW(h, actual, PATH_MAX, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
    if (n == 0 || n >= PATH_MAX) return -1;
    return _wcsicmp(wcsncmp(actual, L"\\\\?\\", 4) == 0 ? actual + 4 : actual, expected) == 0 ? 0 : -1;
}

int pc_win_identity(const char *path, int fd, unsigned long long *volume, unsigned long long *index) {
    HANDLE h;
    BY_HANDLE_FILE_INFORMATION info;
    wchar_t w[PATH_MAX];
    if (path != NULL) {
        if (pc_win_plain_path(path, 0) != 0 || wide(path, w) != 0) return -1;
        h = CreateFileW(w, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS, NULL);
    } else h = (HANDLE)_get_osfhandle(fd);
    int ok = path != NULL ? checked_handle(h, path, &info) :
        (h != INVALID_HANDLE_VALUE && GetFileInformationByHandle(h, &info) ? 0 : -1);
    if (path != NULL && h != INVALID_HANDLE_VALUE) CloseHandle(h);
    if (ok != 0) { errno = EACCES; return -1; }
    *volume = info.dwVolumeSerialNumber;
    *index = ((unsigned long long)info.nFileIndexHigh << 32) | info.nFileIndexLow;
    return 0;
}

static HANDLE settings_mutex;

int pc_win_settings_lock(const char *path) {
    char full[PATH_MAX];
    wchar_t name[64];
    unsigned long long hash = 1469598103934665603ULL; /* FNV-1a of the full path, letters folded as file names are */
    HANDLE mutex;
    DWORD got;

    if (settings_mutex != NULL || pc_win_fullpath(path, full, sizeof(full)) != 0) return -1;
    for (const char *p = full; *p != 0; p++) {
        unsigned char c = (unsigned char)(*p == '/' ? '\\' : *p >= 'A' && *p <= 'Z' ? *p - 'A' + 'a' : *p);
        hash = (hash ^ c) * 1099511628211ULL;
    }
    swprintf(name, 64, L"Local\\mml-pc-settings-%016llx", hash);
    mutex = CreateMutexW(NULL, FALSE, name);
    if (mutex == NULL) { errno = EACCES; return -1; }
    got = WaitForSingleObject(mutex, 0);
    if (got != WAIT_OBJECT_0 && got != WAIT_ABANDONED) {
        CloseHandle(mutex);
        errno = EBUSY;
        return -1;
    }
    settings_mutex = mutex;
    return 0;
}

void pc_win_settings_unlock(void) {
    if (settings_mutex == NULL) return;
    ReleaseMutex(settings_mutex);
    CloseHandle(settings_mutex);
    settings_mutex = NULL;
}

int pc_win_lstat(const char *path, struct stat *st) {
    if (pc_win_plain_path(path, 0) != 0) return -1;
    return pc_win_stat(path, st);
}

int pc_win_open(const char *path, int flags, ...) {
    int mode = 0;
    HANDLE h;
    wchar_t w[PATH_MAX];
    BY_HANDLE_FILE_INFORMATION info;
    if (flags & O_CREAT) {
        va_list ap;
        va_start(ap, flags); mode = va_arg(ap, int); va_end(ap);
    }
    if (!(flags & 0x20000000)) return _open(path, flags, mode);
    if (pc_win_plain_path(path, !!(flags & O_CREAT)) != 0 || wide(path, w) != 0) return -1;
    DWORD access = (flags & O_RDWR) ? GENERIC_READ | GENERIC_WRITE : (flags & O_WRONLY) ? GENERIC_WRITE : GENERIC_READ;
    DWORD create = (flags & O_CREAT) ? ((flags & O_EXCL) ? CREATE_NEW : OPEN_ALWAYS) : OPEN_EXISTING;
    h = CreateFileW(w, access, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, create,
                    FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (checked_handle(h, path, &info) != 0 || (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || info.nNumberOfLinks != 1) {
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        errno = EACCES; return -1;
    }
    int fd = _open_osfhandle((intptr_t)h, (flags & ~0x20000000) | _O_BINARY);
    if (fd < 0) CloseHandle(h);
    else if ((flags & O_TRUNC) && _chsize_s(fd, 0) != 0) { _close(fd); return -1; }
    return fd;
}

static char data_root[PATH_MAX];

int pc_win_set_data_root(const char *path) {
    char full[PATH_MAX];
    struct stat st;
    if (pc_win_fullpath(path, full, sizeof(full)) != 0 || pc_win_stat(full, &st) != 0 || !S_ISDIR(st.st_mode)) return -1;
    strcpy(data_root, full);
    return 0;
}

const char *pc_win_data_root(void) {
    if (data_root[0] == 0) {
        wchar_t module[PATH_MAX], *slash;
        DWORD n = GetModuleFileNameW(NULL, module, PATH_MAX);
        if (n == 0 || n >= PATH_MAX || (slash = wcsrchr(module, L'\\')) == NULL) return NULL;
        *slash = 0;
        if (narrow(module, data_root, sizeof(data_root)) != 0) return NULL;
    }
    return data_root;
}

static char app_folder[PATH_MAX];

int pc_win_set_app_folder(const char *path) {
    char full[PATH_MAX];
    size_t n;
    app_folder[0] = 0;
    if (!pc_win_app_container()) { errno = EPERM; return -1; }
    if (pc_win_plain_path(path, 0) != 0 || pc_win_fullpath(path, full, sizeof(full)) != 0) return -1;
    n = strlen(full);
    if (n > 3 && full[n - 1] == '/') full[n - 1] = 0;
    strcpy(app_folder, full);
    return 0;
}

const char *pc_win_app_folder(void) { return app_folder[0] != 0 ? app_folder : NULL; }

int pc_win_app_dir(const char *path, int in_closed) {
    wchar_t w[PATH_MAX];
    DWORD attrs, e;
    if (wide(path, w) != 0) return -1;
    attrs = GetFileAttributesW(w);
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        e = GetLastError();
        if (e == ERROR_ACCESS_DENIED) return 1;
        if (in_closed || (e != ERROR_FILE_NOT_FOUND && e != ERROR_PATH_NOT_FOUND)) { errno = EACCES; return -1; }
        return _wmkdir(w);
    }
    if (attrs & FILE_ATTRIBUTE_REPARSE_POINT) { errno = ELOOP; return -1; }
    if (!(attrs & FILE_ATTRIBUTE_DIRECTORY)) { errno = ENOTDIR; return -1; }
    return 0;
}

int pc_win_appdata(char *out, size_t size) {
    PWSTR path = NULL;
    int rc = -1;
    if (SUCCEEDED(SHGetKnownFolderPath(&FOLDERID_RoamingAppData, KF_FLAG_DEFAULT, NULL, &path))) rc = narrow(path, out, size);
    CoTaskMemFree(path);
    return rc;
}

unsigned pc_old_page(void) {
    DWORD page = 0, size;
    wchar_t text[16];
    if (GetACP() != CP_UTF8) return PC_PAGE_UTF8; /* Windows before 10 1903 ignores the manifest: as in 1.0.1 */
    /* The page a program without our manifest gets. The registry value also shows the "UTF-8 for worldwide language support" setting,
     * which the locale's own page does not. */
    size = sizeof(text);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\Nls\\CodePage", L"ACP", RRF_RT_REG_SZ, NULL, text, &size) == 0)
        page = wcstoul(text, NULL, 10);
    if (page == 0) GetLocaleInfoEx(LOCALE_NAME_SYSTEM_DEFAULT, LOCALE_IDEFAULTANSICODEPAGE | LOCALE_RETURN_NUMBER, (wchar_t *)&page, 2);
    return page != 0 ? page : ~0u; /* no such page: pc_old_name fails, and the path stays undecided */
}

int pc_old_name(unsigned page, const char *bytes, char *out, size_t size) {
    wchar_t name[PC_OLD_NAME_MAX];
    int exact = MultiByteToWideChar(page, MB_ERR_INVALID_CHARS, bytes, -1, name, PC_OLD_NAME_MAX) != 0;
    if (!exact && !MultiByteToWideChar(page, 0, bytes, -1, name, PC_OLD_NAME_MAX)) return -1;
    if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, name, -1, out, (int)size, NULL, NULL)) return -1;
    return exact;
}

PcPathThere pc_path_there(const char *utf8) {
    wchar_t name[PC_OLD_NAME_MAX], full[PC_OLD_NAME_MAX];
    PcPathThere there = PC_PATH_UNKNOWN;
    DWORD mode, n;
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8, -1, name, PC_OLD_NAME_MAX)) return PC_PATH_UNKNOWN;
    SetThreadErrorMode(SEM_FAILCRITICALERRORS, &mode); /* no "insert a disk" box for an empty drive */
    if (GetFileAttributesW(name) != INVALID_FILE_ATTRIBUTES) {
        there = PC_PATH_THERE;
    } else switch (GetLastError()) {
        case ERROR_INVALID_NAME: case ERROR_BAD_PATHNAME: case ERROR_FILENAME_EXCED_RANGE:
            there = PC_PATH_MISSING; /* no file can have it */
            break;
        case ERROR_FILE_NOT_FOUND: case ERROR_PATH_NOT_FOUND:
            /* a drive that is not there gives the same error as a missing folder */
            n = GetFullPathNameW(name, PC_OLD_NAME_MAX, full, NULL);
            if (n == 0 || n >= PC_OLD_NAME_MAX) break;
            if (full[1] == L':') {
                full[3] = 0;
                if (GetFileAttributesW(full) == INVALID_FILE_ATTRIBUTES) break;
            }
            there = PC_PATH_MISSING;
            break;
    }
    SetThreadErrorMode(mode, NULL);
    return there;
}

/* Test-only junction creation: cmd's built-in mklink /J needs no elevation. */
int pc_win_junction(const char *target, const char *path) {
    char command[PATH_MAX * 2 + 64], target_win[PATH_MAX], path_win[PATH_MAX];
    if (strpbrk(target, "\"%&|<>^!\r\n") || strpbrk(path, "\"%&|<>^!\r\n") ||
        strlen(target) >= sizeof(target_win) || strlen(path) >= sizeof(path_win)) return -1;
    strcpy(target_win, target); strcpy(path_win, path);
    for (char *p = target_win; *p; p++) if (*p == '/') *p = '\\';
    for (char *p = path_win; *p; p++) if (*p == '/') *p = '\\';
    snprintf(command, sizeof(command), "cmd /d /c mklink /J \"%s\" \"%s\" >nul", path_win, target_win);
    return system(command) == 0 ? 0 : -1;
}

int pc_win_remove_junction(const char *path) { return _rmdir(path); }
