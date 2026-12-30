/* Windows implementation of card_host.h. No Psy-Q headers: Win32 OpenEvent and
 * EnterCriticalSection have game namesakes. See docs/pc-card.md, Windows host. */
#include "card_host.h"
#include "card20.h"
#include "pc_card.h"
#include "finalizer.h"
#undef EnterCriticalSection
#undef ExitCriticalSection
#include <windows.h>
#include <winternl.h>
#include <ctype.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROOM (PATH_MAX + 8)
#define PINS 128

typedef struct {
    int planned, used, scratch, exists, fresh, seeded, dirty, warned;
    HANDLE pins[PINS], lock;
    unsigned npins;
    size_t pinned_prefix;
    BY_HANDLE_FILE_INFORMATION identity;
    char path[ROOM], tmp[ROOM], sidecar[ROOM];
    char place[ROOM + 16]; /* in an app: the image's "volume:/real/name", for comparisons only */
    char legacy[3][ROOM];
    uint8_t img[MCD_SIZE];
    uint32_t generation, writes, discarded;
    int stopped_link;      /* for pc_cardhost_probe_player's words only: what pin_one or load last refused was a link ... */
    char stopped[ROOM];    /* ... and the folder pin_one refused; nothing in the host reads either */
} Host;
static Host hosts[PC_CARDHOST_SLOTS];
typedef void StepHook(int);
typedef void PointHook(const char *);
static StepHook *step_hook;
static PointHook *point_hook;
/* A console handler runs on a separate OS thread. The recursive mutex protects
 * both the card call and its final generation poll/write-back. */
static INIT_ONCE once = INIT_ONCE_STATIC_INIT;
static CRITICAL_SECTION mutex;
static int installed, finalized, in_call, guarded, ignore_console_int;
static volatile LONG in_handler;
static volatile sig_atomic_t pending_signal;

static BOOL CALLBACK init_mutex(PINIT_ONCE init, PVOID arg, PVOID *ctx) {
    (void)init; (void)arg; (void)ctx;
    InitializeCriticalSection(&mutex);
    return TRUE;
}
static void enter(void) { InitOnceExecuteOnce(&once, init_mutex, NULL, NULL); EnterCriticalSection(&mutex); }
static void leave(void) { LeaveCriticalSection(&mutex); }
static void point(const char *p) { if (point_hook) point_hook(p); }
static void step(int n) { if (step_hook) step_hook(n); }
static int error(char *err, size_t size, const char *fmt, ...) {
    va_list ap;
    if (err && size) { va_start(ap, fmt); vsnprintf(err, size, fmt, ap); va_end(ap); }
    return -1;
}
static int winerror(char *err, size_t size, const char *path) {
    if (GetLastError() == ERROR_ACCESS_DENIED || GetLastError() == ERROR_WRITE_PROTECT)
        return error(err, size, "%s: Windows does not let the game write here. Allow your user to change this folder and its files, "
                     "or choose another memory card in the launcher", path);
    return error(err, size, "%s: Windows error %lu (use --card1-scratch/--card2-scratch for a read-only copy)", path, GetLastError());
}
static int valid_handle(HANDLE h) { return h && h != INVALID_HANDLE_VALUE; }
static void drop(Host *h) {
    if (valid_handle(h->lock)) CloseHandle(h->lock);
    for (unsigned i = 0; i < h->npins; i++) CloseHandle(h->pins[i]);
    memset(h, 0, sizeof(*h));
}
static int same_id(const BY_HANDLE_FILE_INFORMATION *a, const BY_HANDLE_FILE_INFORMATION *b) {
    return a->dwVolumeSerialNumber == b->dwVolumeSerialNumber && a->nFileIndexHigh == b->nFileIndexHigh &&
           a->nFileIndexLow == b->nFileIndexLow;
}
/* Restrict names to ordinary drive paths. No UNC/devices, ADS, DOS aliases or
 * trailing-dot/space aliases; reparse points are rejected by handle below. */
static int normalize(const char *path, char out[], char *err, size_t size) {
    char input[ROOM];
    if (!path || !*path || strlen(path) >= sizeof(input)) return error(err, size, "empty or overlong card path");
    snprintf(input, sizeof(input), "%s", path);
    for (char *p = input; *p; p++) if (*p == '\\') *p = '/';
    if (strstr(input, "//") || strchr(input + (isalpha((unsigned char)input[0]) && input[1] == ':' ? 2 : 0), ':'))
        return error(err, size, "card paths must be ordinary local drive paths (no UNC, device or stream names)");
    /* Win32 canonicalization silently trims a final dot/space. Refuse it
     * before GetFullPathName, so the validation cannot lose that evidence. */
    for (const char *p = input; *p;) {
        const char *end = strchr(p, '/'); size_t len = end ? (size_t)(end - p) : strlen(p);
        if (len && (p[len - 1] == ' ' || p[len - 1] == '.') &&
            !(len == 1 && p[0] == '.') && !(len == 2 && p[0] == '.' && p[1] == '.'))
            return error(err, size, "card path has a trailing dot/space alias");
        if (!end) break;
        p = end + 1;
    }
    DWORD n = GetFullPathNameA(input, ROOM, out, NULL);
    if (!n || n >= ROOM) return winerror(err, size, path);
    for (char *p = out; *p; p++) if (*p == '\\') *p = '/';
    if (!isalpha((unsigned char)out[0]) || out[1] != ':' || out[2] != '/') return error(err, size, "card path needs a local drive");
    for (char *p = out + 3; *p;) {
        char *end = strchr(p, '/'); size_t len = end ? (size_t)(end - p) : strlen(p);
        char base[ROOM]; size_t stem = 0;
        if (!len || p[len - 1] == '.' || p[len - 1] == ' ') return error(err, size, "card path has a trailing dot/space or empty component");
        for (size_t i = 0; i < len; i++) if ((unsigned char)p[i] < 32 || strchr("<>\"|?*:~", p[i]))
            return error(err, size, "card path has a reserved character");
        while (stem < len && p[stem] != '.') { base[stem] = (char)toupper((unsigned char)p[stem]); stem++; }
        base[stem] = 0;
        if (!strcmp(base, "CON") || !strcmp(base, "PRN") || !strcmp(base, "AUX") || !strcmp(base, "NUL") ||
            (!strncmp(base, "COM", 3) && stem == 4 && base[3] >= '1' && base[3] <= '9') ||
            (!strncmp(base, "LPT", 3) && stem == 4 && base[3] >= '1' && base[3] <= '9')) return error(err, size, "card path has a DOS device name");
        if (!end) break;
        p = end + 1;
    }
    return 0;
}
/* In an app (pc_win_app_container) the card's folder has no real name with a drive, and folders above it are closed. What pin_dirs could not
 * look at must not matter then: each object opened by name has to lie in the very folder that is pinned, by volume and real name. */
static int in_pinned(const Host *h, HANDLE f, const char *path) {
    if (!pc_win_app_container()) return 1;
    return h->npins != 0 && pc_win_handle_in(h->pins[h->npins - 1], f, strrchr(path, '/') + 1);
}
/* Keep every ancestor open without FILE_SHARE_DELETE. Unlike pathname checks
 * followed by an open, this also prevents an ancestor being renamed afterwards.
 * OPEN_REPARSE_POINT checks the very object pinned, not a prior attribute look.
 * 1: closed to an app, passed over. Never for the folder a file or folder is to be made in (`access`). */
static int pin_one(Host *h, const char *dir, DWORD access, char *err, size_t size) {
    HANDLE d = CreateFileA(dir, FILE_READ_ATTRIBUTES | access, FILE_SHARE_READ | FILE_SHARE_WRITE,
                          NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    BY_HANDLE_FILE_INFORMATION info = {0};
    if (d == INVALID_HANDLE_VALUE) {
        if (GetLastError() == ERROR_ACCESS_DENIED && !access && pc_win_app_container()) return 1;
        DWORD e = GetLastError();
        h->stopped_link = 0; snprintf(h->stopped, sizeof(h->stopped), "%s", dir);
        SetLastError(e);
        return winerror(err, size, dir);
    }
    if (!GetFileInformationByHandle(d, &info) || !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
        (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) || h->npins == PINS) {
        h->stopped_link = (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0; snprintf(h->stopped, sizeof(h->stopped), "%s", dir);
        CloseHandle(d);
        return error(err, size, "%s: this is a link to another folder, not a folder, or too deep. Choose a memory card in the launcher "
                     "whose folders are all real ones", dir);
    }
    h->pins[h->npins++] = d;
    return 0;
}
static int closed_error(const char *dir, char *err, size_t size) {
    return error(err, size, "%s: Windows does not let the app look at this folder. Choose a memory card in the app's own folder", dir);
}
static int same_place(const Host *h, char *err, size_t size);
static int pin_dirs(Host *h, int create, char *err, size_t size) {
    char dir[ROOM];
    int closed; /* the last folder that is there could not be looked at */
    snprintf(dir, sizeof(dir), "%s", h->path);
    char *last = strrchr(dir, '/');
    if (!last || last < dir + 2) return error(err, size, "invalid card directory");
    if (last == dir + 2) last++;
    *last = 0;
    char root[4] = {dir[0], ':', '/', 0};
    if (GetDriveTypeA(root) == DRIVE_REMOTE) return error(err, size, "network drives are not supported for cards");
    /* Ancestors need lookup access, not write access (e.g. C:/Users). Only the
     * actual parent needs add-file permission. Hold the root as well. */
    closed = pin_one(h, root, !h->scratch && !dir[3] ? FILE_ADD_FILE : 0, err, size);
    if (closed < 0) return -1;
    h->pinned_prefix = 3;
    if (!dir[3]) return closed ? closed_error(root, err, size) : 0;
    for (char *p = dir + 3;; p++) {
        if (*p && *p != '/') continue;
        char saved = *p; *p = 0;
        DWORD attr = GetFileAttributesA(dir);
        if (attr == INVALID_FILE_ATTRIBUTES && (GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND)) {
            if (closed) return closed_error(dir, err, size);
            if (!create) {
                if (!h->scratch) {
                    char parent[ROOM]; memcpy(parent, h->path, h->pinned_prefix); parent[h->pinned_prefix] = 0;
                    if (pin_one(h, parent, FILE_ADD_SUBDIRECTORY, err, size)) return -1;
                }
                *p = saved; return 0;
            }
            if (same_place(h, err, size)) return -1; /* no folder is made anywhere else either */
            if (!CreateDirectoryA(dir, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return winerror(err, size, dir);
        }
        closed = pin_one(h, dir, !h->scratch && !saved ? FILE_ADD_FILE : 0, err, size);
        if (closed < 0) return -1;
        h->pinned_prefix = (size_t)(p - dir);
        *p = saved;
        if (!saved) break;
    }
    return closed ? closed_error(dir, err, size) : 0;
}
/* The image's place, from the deepest pinned folder: the same for each drive or closed link that leads there. */
static int find_place(const Host *h, char out[], size_t room, char *err, size_t size) {
    const char *tail = h->path + h->pinned_prefix;
    if (!h->npins || pc_win_volume_name(h->pins[h->npins - 1], out, room))
        return error(err, size, "%s: Windows does not tell the real name of the card's folder", h->path);
    size_t n = strlen(out);
    if (out[n - 1] == '/') out[--n] = 0;
    int w = snprintf(out + n, room - n, "%s%s", *tail == '/' ? "" : "/", tail);
    return w >= 0 && (size_t)w < room - n ? 0 : error(err, size, "canonical card path too long");
}
/* Closed folders are not pinned: before a folder is made and after, the card must still be where it was planned. */
static int same_place(const Host *h, char *err, size_t size) {
    char now[sizeof(h->place)];
    if (!pc_win_app_container()) return 0;
    if (find_place(h, now, sizeof(now), err, size)) return -1;
    return _stricmp(now, h->place) ? error(err, size, "%s: the card's folder is not the one that was looked at", h->path) : 0;
}
/* Resolve the pinned existing ancestor by handle, so SUBST drive spellings and
 * other DOS aliases cannot bypass the reserved-name comparison for missing files.
 * Reparse points have already been refused one component at a time. */
static int canonical_parent(Host *h, char *err, size_t size) {
    char final[ROOM + 4], path[ROOM];
    if (pc_win_app_container()) return find_place(h, h->place, sizeof(h->place), err, size);
    DWORD n = GetFinalPathNameByHandleA(h->pins[h->npins - 1], final, sizeof(final), FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
    if (!n || n >= sizeof(final) || strncmp(final, "\\\\?\\", 4) || !isalpha((unsigned char)final[4]) || final[5] != ':')
        return error(err, size, "cannot resolve the pinned card directory to a local drive path");
    char *base = final + 4;
    for (char *p = base; *p; p++) if (*p == '\\') *p = '/';
    size_t len = strlen(base);
    const char *tail = h->path + h->pinned_prefix;
    int w = snprintf(path, sizeof(path), "%s%s%s", base, *tail && *tail != '/' && base[len - 1] != '/' ? "/" : "", tail);
    if (w < 0 || (size_t)w >= sizeof(path)) return error(err, size, "canonical card path too long");
    snprintf(h->path, sizeof(h->path), "%s", path);
    return 0;
}
/* Inspect and read through the same non-reparse handle. No sharing of writes or
 * deletion while the read runs; the full volume/file index identifies the image. */
static int load(Host *h, int recheck, char *err, size_t size) {
    HANDLE f = CreateFileA(h->path, GENERIC_READ | (h->scratch ? 0 : GENERIC_WRITE), FILE_SHARE_READ, NULL, OPEN_EXISTING,
                           FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (f == INVALID_HANDLE_VALUE) {
        DWORD e = GetLastError();
        if ((e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND) && (!recheck || !h->exists)) {
            h->exists = 0;
            if (!h->seeded) mcd_make_fresh(h->img);
            return 0;
        }
        return winerror(err, size, h->path);
    }
    BY_HANDLE_FILE_INFORMATION info = {0}; DWORD got;
    int ok = in_pinned(h, f, h->path) && GetFileInformationByHandle(f, &info) && !(info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) &&
             (h->scratch || info.nNumberOfLinks == 1) && info.nFileSizeHigh == 0 && info.nFileSizeLow == MCD_SIZE;
    if (ok && recheck) ok = h->exists && same_id(&h->identity, &info);
    if (ok && h->fresh) ok = 0;
    if (ok) ok = ReadFile(f, h->img, MCD_SIZE, &got, NULL) && got == MCD_SIZE;
    CloseHandle(f);
    h->stopped_link = !ok && (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
    if (!ok) return error(err, size, "%s: card must be an unchanged plain raw 131072-byte image (no reparse point or hard link)", h->path);
    h->identity = info; h->exists = 1;
    return 0;
}
static int related(const char *a, const char *b) {
    size_t na = strlen(a), nb = strlen(b);
    return !_stricmp(a, b) || (na < nb && !_strnicmp(a, b, na) && b[na] == '/') ||
           (nb < na && !_strnicmp(a, b, nb) && a[nb] == '/');
}
/* The place of one of a card's reserved names: all of them are siblings of the image. */
static void name_place(const Host *h, const char *name, char out[ROOM + 16]) {
    int dir = (int)(strrchr(h->place, '/') - h->place);
    snprintf(out, ROOM + 16, "%.*s%s", dir, h->place, strrchr(name, '/'));
}
static int related_names(const Host *h, const char *a, const Host *other, const char *b) {
    char pa[ROOM + 16], pb[ROOM + 16];
    if (related(a, b)) return 1;
    if (!h->place[0] || !other->place[0]) return 0;
    name_place(h, a, pa); name_place(other, b, pb);
    return related(pa, pb);
}
static int overlap(uint32_t slot, char *err, size_t size) {
    Host *h = &hosts[slot];
    const char *a[] = {h->path, h->tmp, h->sidecar, h->legacy[0], h->legacy[1], h->legacy[2]};
    for (uint32_t s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *other = &hosts[s];
        if (s == slot || (!other->planned && !other->used)) continue;
        const char *b[] = {other->path, other->tmp, other->sidecar, other->legacy[0], other->legacy[1], other->legacy[2]};
        for (int i = 0; i < 6; i++) for (int j = 0; j < 6; j++)
            if (!(h->scratch && (i == 1 || i == 2)) && !(other->scratch && (j == 1 || j == 2)))
            if (*a[i] && *b[j] && related_names(h, a[i], other, b[j])) return error(err, size, "the two cards have overlapping reserved names");
        if (h->exists && other->exists && same_id(&h->identity, &other->identity)) return error(err, size, "the two cards are the same file");
    }
    return 0;
}
static int check_tmp(Host *h, char *err, size_t size) {
    DWORD a = GetFileAttributesA(h->tmp);
    if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY)) return error(err, size, "%s: temporary name is a directory", h->tmp);
    if (a == INVALID_FILE_ATTRIBUTES && GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND)
        return winerror(err, size, h->tmp);
    return 0;
}
static HANDLE lock_open(Host *h, DWORD how, char *err, size_t size) {
    HANDLE f = CreateFileA(h->sidecar, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, how,
                           FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (f == INVALID_HANDLE_VALUE) { winerror(err, size, h->sidecar); return f; }
    BY_HANDLE_FILE_INFORMATION info; OVERLAPPED ov = {0};
    if (!in_pinned(h, f, h->sidecar) || !GetFileInformationByHandle(f, &info) || info.nNumberOfLinks != 1 ||
        (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) {
        CloseHandle(f); error(err, size, "%s: the card's .lock file is not a plain file", h->path); return INVALID_HANDLE_VALUE;
    }
    if (!LockFileEx(f, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &ov)) {
        CloseHandle(f); error(err, size, "%s: the card is already in use. Close the other copy of the game first", h->path);
        return INVALID_HANDLE_VALUE;
    }
    return f;
}
int pc_cardhost_default_path(char *out, size_t size, char *err, size_t err_size) {
    int app = pc_win_app_container(); /* there LOCALAPPDATA names a cache */
    const char *appdata = app ? pc_win_app_folder() : getenv("LOCALAPPDATA");
    if (app && !appdata) return error(err, err_size, "the app's own folder for memory cards is not known");
    if (!appdata || !*appdata) return error(err, err_size, "LOCALAPPDATA is unset: give --card1 PATH or --no-card1");
    int n = snprintf(out, size, "%s/mml-port/cards/card1.mcd", appdata);
    return n >= 0 && (size_t)n < size ? 0 : error(err, err_size, "default card path is too long");
}
int pc_cardhost_plan(uint32_t slot, const char *path, int scratch, char *err, size_t size) {
    if (slot >= PC_CARDHOST_SLOTS || hosts[slot].planned || hosts[slot].used) return error(err, size, "card slot is invalid or already planned");
    Host *h = &hosts[slot]; h->scratch = !!scratch;
    if (!path && scratch) { mcd_make_fresh(h->img); h->planned = 1; return 0; }
    if (normalize(path, h->path, err, size)) goto fail;
    const char *ext = strrchr(h->path, '.');
    if (ext && (!_stricmp(ext, ".gme") || !_stricmp(ext, ".vmp") || !_stricmp(ext, ".psv"))) {
        error(err, size, "foreign card format: use a raw .mcd image"); goto fail;
    }
    if (strlen(h->path) + 6 >= sizeof(h->path)) { error(err, size, "card path is too long"); goto fail; }
    if (pin_dirs(h, 0, err, size) || canonical_parent(h, err, size)) goto fail;
    if (strlen(h->path) + 6 >= sizeof(h->path)) { error(err, size, "canonical card path is too long"); goto fail; }
    snprintf(h->tmp, sizeof(h->tmp), "%s.tmp", h->path);
    snprintf(h->sidecar, sizeof(h->sidecar), "%s.lock", h->path);
    if (load(h, 0, err, size) || overlap(slot, err, size)) goto fail;
    if (!scratch) {
        if (check_tmp(h, err, size)) goto fail;
        DWORD a = GetFileAttributesA(h->sidecar);
        if (a != INVALID_FILE_ATTRIBUTES) {
            HANDLE probe = lock_open(h, OPEN_EXISTING, err, size);
            if (probe == INVALID_HANDLE_VALUE) goto fail;
            CloseHandle(probe);
        } else if (GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND) {
            winerror(err, size, h->sidecar); goto fail;
        }
    }
    h->planned = 1; return 0;
fail:
    drop(h); return -1;
}
int pc_cardhost_plan_new(uint32_t slot, const char *root, const char subdir[], const char *name, char *err, size_t size) {
    char path[ROOM];
    if (!root || !subdir || !name || !*name || !strcmp(name, ".") || !strcmp(name, "..") || strchr(name, '/') || strchr(name, '\\') || strchr(name, ':') ||
        subdir[0] == '/' || strchr(subdir, ':') || strstr(subdir, "..")) return error(err, size, "new card needs a plain name and relative subdirectory");
    int n = snprintf(path, sizeof(path), "%s/%s/%s", root, subdir, name);
    if (n < 0 || (size_t)n >= sizeof(path)) return error(err, size, "new card path is too long");
    if (pc_cardhost_plan(slot, path, 0, err, size)) return -1;
    if (hosts[slot].exists) { drop(&hosts[slot]); return error(err, size, "new card already exists"); }
    hosts[slot].fresh = 1; return 0;
}
int pc_cardhost_seed_new(uint32_t slot, const char *path, char *err, size_t size) {
    Host seed = {0}; seed.scratch = 1;
    if (slot >= PC_CARDHOST_SLOTS || !hosts[slot].fresh || hosts[slot].used) return error(err, size, "seed needs a planned new card");
    if (normalize(path, seed.path, err, size) || pin_dirs(&seed, 0, err, size) || load(&seed, 0, err, size) || !seed.exists) {
        drop(&seed); return error(err, size, "seed must be an existing raw card");
    }
    memcpy(hosts[slot].img, seed.img, MCD_SIZE); hosts[slot].seeded = 1; drop(&seed); return 0;
}
static int seed_player(Host *h, char *err, size_t size) {
    Host seed = {0};
    seed.scratch = 1; /* load requests GENERIC_READ only */
    strcpy(seed.path, h->legacy[0]);
    if (h->npins) seed.pins[seed.npins++] = h->pins[h->npins - 1]; /* the same folder, still h's to close */
    HANDLE f = CreateFileA(h->legacy[2], GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                           OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    OVERLAPPED ov = {0};
    if (valid_handle(f)) {
        if (!in_pinned(h, f, h->legacy[2])) {
            CloseHandle(f);
            return error(err, size, "%s: the 1.0 card's .lock file is not a plain file", seed.path);
        }
        if (!LockFileEx(f, LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &ov)) {
            CloseHandle(f);
            return error(err, size, "%s: the 1.0 card is in use. Close version 1.0 of the game first", seed.path);
        }
    } else if (GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND) {
        return winerror(err, size, h->legacy[2]);
    }
    int rc = load(&seed, 0, err, size);
    if (valid_handle(f)) CloseHandle(f);
    if (rc) return -1;
    if (seed.exists) {
        memcpy(h->img, seed.img, MCD_SIZE);
        card20_mark_imports(h->img);
        h->seeded = 1;
    } else if (h->seeded) return error(err, size, "%s: 1.0 card disappeared", seed.path);
    return 0;
}

int pc_cardhost_plan_player(uint32_t slot, const char *source, int scratch, char *err, size_t size) {
    char path[ROOM], dest[ROOM];
    if (normalize(source, path, err, size)) return -1;
    if (card20_path(path, dest, ROOM)) return error(err, size, "%s: invalid, already suffixed or overlong 2.0 card path", source);
    if (pc_cardhost_plan(slot, dest, scratch, err, size)) return -1;
    Host *h = &hosts[slot];
    /* Use the canonical, pinned parent of the sibling for both names. */
    strcpy(h->legacy[0], h->path);
    strcpy(strrchr(h->legacy[0], '/') + 1, strrchr(path, '/') + 1);
    strcpy(h->legacy[1], h->legacy[0]);
    strcat(h->legacy[1], ".tmp");
    strcpy(h->legacy[2], h->legacy[0]);
    strcat(h->legacy[2], ".lock");
    if (overlap(slot, err, size) || (!h->exists && seed_player(h, err, size))) {
        drop(h);
        return -1;
    }
    return 0;
}

/* card_host.h. The host's own steps, on a spare Host that is no slot's: normalize, pin_dirs and canonical_parent as pc_cardhost_plan
 * runs them for the 2.0 card, then load() of the 2.0 card and, when there is none, of the chosen file as seed_player loads it. The
 * spare Host is a read-only copy's (`scratch`): the folders are opened to look only, the files to read only, so a folder or card
 * that merely cannot be written is left to the start. Every handle is closed (drop) before this returns. */
int pc_cardhost_probe_player(const char *source, char *where, size_t where_size, char *err, size_t size) {
    static Host probe;
    char path[ROOM], dest[ROOM], none[1];
    int rc = PC_CARDHOST_PROBE_OK;
    if (!where || !where_size) { where = none; where_size = 1; }
    where[0] = 0;
    if (normalize(source, path, err, size)) return PC_CARDHOST_PROBE_NAME;
    if (card20_path(path, dest, ROOM)) { error(err, size, "invalid, already suffixed or overlong 2.0 card path"); return PC_CARDHOST_PROBE_NAME; }
    memset(&probe, 0, sizeof(probe));
    probe.scratch = 1;
    snprintf(probe.path, sizeof(probe.path), "%s", dest);
    if (strlen(probe.path) + 6 >= sizeof(probe.path)) { error(err, size, "card path is too long"); return PC_CARDHOST_PROBE_NAME; }
    if (pin_dirs(&probe, 0, err, size)) {
        rc = !probe.stopped[0] ? PC_CARDHOST_PROBE_NAME : probe.stopped_link ? PC_CARDHOST_PROBE_FOLDER_LINK : PC_CARDHOST_PROBE_FOLDER;
        snprintf(where, where_size, "%s", probe.stopped);
    } else if (canonical_parent(&probe, err, size) || strlen(probe.path) + 6 >= sizeof(probe.path)) {
        rc = PC_CARDHOST_PROBE_NAME;
    } else if (load(&probe, 0, err, size)) {
        rc = probe.stopped_link ? PC_CARDHOST_PROBE_20_LINK : PC_CARDHOST_PROBE_20;
        snprintf(where, where_size, "%s", probe.path);
    } else if (!probe.exists) {
        strcpy(strrchr(probe.path, '/') + 1, strrchr(path, '/') + 1);       /* the chosen file's name in the same folder: seed_player's legacy[0] */
        if (load(&probe, 0, err, size)) {
            rc = probe.stopped_link ? PC_CARDHOST_PROBE_FILE_LINK : PC_CARDHOST_PROBE_FILE;
            snprintf(where, where_size, "%s", probe.path);
        }
    }
    drop(&probe);
    return rc;
}

/* card_host.h */
int pc_cardhost_blank(uint32_t slot) {
    return slot < PC_CARDHOST_SLOTS && hosts[slot].planned && !hosts[slot].used && !hosts[slot].scratch && !hosts[slot].exists && !hosts[slot].seeded;
}

int pc_cardhost_reserved(PcOutName *out, int max) {
    int n = 0;
    for (uint32_t s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *h = &hosts[s]; const char *names[] = {h->path, h->tmp, h->sidecar, h->legacy[0], h->legacy[1], h->legacy[2]};
        if (!h->planned && !h->used) continue;
        for (int i = 0; i < 6 && n < max; i++) {
            if (h->scratch && (i == 1 || i == 2)) continue;
            if (!*names[i]) continue;
            snprintf(out[n].path, sizeof(out[n].path), "%s", names[i]);
            /* outpath's Windows realpath drops the drive on the current drive. */
            char cwd[ROOM]; const char *real = names[i];
            if (GetCurrentDirectoryA(sizeof(cwd), cwd) && (cwd[0] | 32) == (real[0] | 32)) real += 2;
            snprintf(out[n].real, sizeof(out[n].real), "%s", real); n++;
        }
    }
    return n;
}
static int write_data(HANDLE f, const uint8_t *img) {
    DWORD n;
    if (!WriteFile(f, img, MCD_SIZE / 2, &n, NULL) || n != MCD_SIZE / 2) return -1;
    step(1);
    if (!WriteFile(f, img + MCD_SIZE / 2, MCD_SIZE / 2, &n, NULL) || n != MCD_SIZE / 2) return -1;
    step(2);
    if (!FlushFileBuffers(f)) return -1;
    step(3); return 0;
}
/* In an app a closed folder above the card's cannot be pinned, so the way to the card may lead elsewhere from one moment to the next. A
 * write-back there never looks a name up from the top: the old temporary file, the new one and the card are names in the pinned folder's own
 * handle, and what is renamed is the open file that was written. Only the system's native calls take a folder's handle (Win32's rename
 * looks its target up again); without them nothing is written and the card stays unsaved. */
typedef LONG NTAPI CreateIn(PHANDLE, ACCESS_MASK, OBJECT_ATTRIBUTES *, IO_STATUS_BLOCK *, PLARGE_INTEGER, ULONG, ULONG, ULONG, ULONG, PVOID, ULONG);
typedef LONG NTAPI SetFileInfo(HANDLE, IO_STATUS_BLOCK *, PVOID, ULONG, int);
typedef ULONG NTAPI ToWin32(LONG);
static void *native(const char *name) {
    HMODULE m = GetModuleHandleA("ntdll.dll");
    void *p = m ? (void *)GetProcAddress(m, name) : NULL;
    if (!p) SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    return p;
}
static int native_ok(LONG status) {
    ToWin32 *to = (ToWin32 *)native("RtlNtStatusToDosError");
    if (status >= 0) return 1;
    SetLastError(to ? to(status) : ERROR_GEN_FAILURE);
    return 0;
}
static int wide_leaf(const char *path, wchar_t out[MAX_PATH]) { /* the length, 0: none */
    int n = MultiByteToWideChar(CP_ACP, 0, strrchr(path, '/') + 1, -1, out, MAX_PATH);
    return n > 1 ? n - 1 : 0;
}
/* the file called as the last part of `path` in the pinned folder; `how`: FILE_OPEN or FILE_CREATE */
static HANDLE open_in(const Host *h, const char *path, ACCESS_MASK access, ULONG how) {
    CreateIn *create = (CreateIn *)native("NtCreateFile");
    wchar_t leaf[MAX_PATH];
    int n = wide_leaf(path, leaf);
    UNICODE_STRING name = {(USHORT)(n * 2), (USHORT)(n * 2), leaf};
    OBJECT_ATTRIBUTES a;
    IO_STATUS_BLOCK io;
    HANDLE f = INVALID_HANDLE_VALUE;
    if (!create || !n || !h->npins) return INVALID_HANDLE_VALUE;
    InitializeObjectAttributes(&a, &name, OBJ_CASE_INSENSITIVE, h->pins[h->npins - 1], NULL);
    return native_ok(create(&f, access | SYNCHRONIZE | FILE_READ_ATTRIBUTES, &a, &io, NULL, FILE_ATTRIBUTE_NORMAL, 0, how,
                            FILE_NON_DIRECTORY_FILE | FILE_SYNCHRONOUS_IO_NONALERT | FILE_OPEN_REPARSE_POINT | FILE_WRITE_THROUGH, NULL, 0))
           ? f : INVALID_HANDLE_VALUE;
}
static int rename_in(const Host *h, HANDLE f, const char *path, int replace) {
    SetFileInfo *set = (SetFileInfo *)native("NtSetInformationFile");
    union { char room[sizeof(FILE_RENAME_INFO) + MAX_PATH * sizeof(wchar_t)]; FILE_RENAME_INFO info; } u = {{0}};
    wchar_t leaf[MAX_PATH];
    IO_STATUS_BLOCK io;
    int n = wide_leaf(path, leaf);
    if (!set || !n) return -1;
    u.info.ReplaceIfExists = replace != 0;
    u.info.RootDirectory = h->pins[h->npins - 1];
    u.info.FileNameLength = (DWORD)(n * 2);
    memcpy(u.info.FileName, leaf, (size_t)n * 2);
    return native_ok(set(f, &io, &u, sizeof(u), 10 /* FileRenameInformation */)) ? 0 : -1;
}
static int remove_open(HANDLE f) { /* the very file that is open, whatever its name leads to now */
    FILE_DISPOSITION_INFO gone = {TRUE};
    return SetFileInformationByHandle(f, FileDispositionInfo, &gone, sizeof(gone)) ? 0 : -1;
}
/* The card's path still leads to the pinned folder: else a save there would be one the player's next start does not find. */
static int leads_to_pinned(const Host *h) {
    char dir[ROOM];
    BY_HANDLE_FILE_INFORMATION a, b;
    snprintf(dir, sizeof(dir), "%.*s", (int)(strrchr(h->path, '/') + 1 - h->path), h->path);
    HANDLE d = CreateFileA(dir, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING,
                           FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (d == INVALID_HANDLE_VALUE) return 0;
    int same = GetFileInformationByHandle(d, &a) && GetFileInformationByHandle(h->pins[h->npins - 1], &b) && same_id(&a, &b);
    CloseHandle(d);
    if (!same) SetLastError(ERROR_DIRECTORY);
    return same;
}
static int publish_in(Host *h, int first) {
    HANDLE f = open_in(h, h->tmp, DELETE, FILE_OPEN);
    if (valid_handle(f)) { /* an interrupted save of this card */
        int left = remove_open(f);
        CloseHandle(f);
        if (left) return -1;
    } else if (GetLastError() != ERROR_FILE_NOT_FOUND) return -1;
    f = open_in(h, h->tmp, GENERIC_WRITE | DELETE, FILE_CREATE);
    if (!valid_handle(f)) return -1;
    step(0);
    int rc = write_data(f, h->img);
    if (!rc && (!leads_to_pinned(h) || rename_in(h, f, h->path, !first))) rc = -1;
    if (rc) { /* not the card yet: only here may the open file go */
        DWORD why = GetLastError();
        remove_open(f);
        CloseHandle(f);
        SetLastError(why);
        return -1;
    }
    if (GetFileInformationByHandle(f, &h->identity)) h->exists = 1;
    if (!FlushFileBuffers(f)) rc = -1; /* the new name too, as MOVEFILE_WRITE_THROUGH asks for; the whole card is there, written once more */
    CloseHandle(f);
    if (!rc) { step(4); step(5); }
    return rc;
}
/* Same-volume rename only: COPY_ALLOWED is deliberately absent. The sidecar
 * stays open across replacement; the image's identity is updated after success.
 * By name: outside an app every folder of the path is pinned, on its real drive. */
static int publish(Host *h, int first) {
    if (pc_win_app_container()) return publish_in(h, first);
    if (!DeleteFileA(h->tmp) && GetLastError() != ERROR_FILE_NOT_FOUND) return -1;
    HANDLE f = CreateFileA(h->tmp, GENERIC_WRITE, 0, NULL, CREATE_NEW,
                           FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_WRITE_THROUGH, NULL);
    if (f == INVALID_HANDLE_VALUE) return -1;
    step(0);
    int rc = write_data(f, h->img);
    if (!CloseHandle(f)) rc = -1;
    if (!rc && !MoveFileExA(h->tmp, h->path, MOVEFILE_WRITE_THROUGH | (first ? 0 : MOVEFILE_REPLACE_EXISTING))) rc = -1;
    if (!rc) { step(4); step(5); }
    if (rc) DeleteFileA(h->tmp);
    else {
        HANDLE image = CreateFileA(h->path, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                   NULL, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, NULL);
        if (image != INVALID_HANDLE_VALUE) {
            if (GetFileInformationByHandle(image, &h->identity)) h->exists = 1;
            CloseHandle(image);
        }
    }
    return rc;
}
int pc_cardhost_commit(char *err, size_t size) {
    point("commit-start"); point("revalidated");
    for (uint32_t s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *h = &hosts[s];
        if (!h->planned || h->used || h->scratch) continue;
        /* Existing pins remain live. Reopening also pins newly made components. */
        if (pin_dirs(h, 1, err, size) || same_place(h, err, size)) goto fail;
        point("dirs-made");
        h->lock = lock_open(h, OPEN_ALWAYS, err, size);
        if (!valid_handle(h->lock)) goto fail;
    }
    point("locked");
    for (uint32_t s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *h = &hosts[s];
        if (h->planned && !h->used && !h->scratch && (load(h, 1, err, size) || check_tmp(h, err, size) || overlap(s, err, size) ||
            (!h->exists && h->legacy[0][0] && seed_player(h, err, size)))) goto fail;
    }
    point("creating");
    for (uint32_t s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *h = &hosts[s];
        if (!h->planned || h->used) continue;
        if (!h->scratch && !h->exists && publish(h, 1)) { winerror(err, size, h->path); goto fail; }
    }
    for (uint32_t s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *h = &hosts[s];
        if (!h->planned || h->used) continue;
        pc_card_attach(s, h->img); h->used = 1; h->generation = pc_card_model()->slot[s].generation;
        pc_card_model()->slot[s].player_card = h->legacy[0][0] != 0;
    }
    return 0;
fail:
    for (uint32_t s = 0; s < PC_CARDHOST_SLOTS; s++) if (!hosts[s].used) drop(&hosts[s]);
    return -1;
}
int pc_cardhost_open(uint32_t s, const char *p, int scratch, char *err, size_t size) {
    return pc_cardhost_plan(s, p, scratch, err, size) || pc_cardhost_commit(err, size) ? -1 : 0;
}
static void poll_changes(void) {
    for (uint32_t s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *h = &hosts[s];
        if (!h->used) continue;
        uint32_t g = pc_card_model()->slot[s].generation;
        if (g != h->generation) {
            point("poll-generation"); h->generation = g;
            if (h->scratch) h->discarded++; else h->dirty = 1;
        }
    }
}
static void flush_dirty(void) {
    for (uint32_t s = 0; s < PC_CARDHOST_SLOTS; s++) {
        Host *h = &hosts[s];
        if (!h->used || h->scratch || !h->dirty) continue;
        if (!publish(h, 0)) { h->dirty = h->warned = 0; h->writes++; }
        else if (!h->warned && !in_handler) { h->warned = 1; fprintf(stderr, "pc_game: card %u: NOT SAVED, Windows error %lu (retry at next call and exit)\n", s + 1, GetLastError()); }
    }
}
static void on_signal(int sig);
static void finish_guard(void) {
    guarded--;
    int sig = guarded ? 0 : pending_signal;
    if (sig) pending_signal = 0;
    leave();
    if (sig) { pc_cardhost_finalize(); pc_runtime_signal_finalize(); _exit(128 + sig); }
}
void pc_cardhost_flush(void) {
    enter(); guarded++; poll_changes(); point("flush"); flush_dirty(); finish_guard();
}
static void on_begin(void) { enter(); guarded++; in_call++; }
static void on_end(void) {
    point("call-end"); poll_changes(); point("polled"); flush_dirty(); in_call--;
    finish_guard();
}
void pc_cardhost_finalize(void) {
    enter();
    if (!finalized) {
        finalized = 1;
        if (!in_call) pc_cardhost_flush();
        for (uint32_t s = 0; s < PC_CARDHOST_SLOTS; s++) {
            Host *h = &hosts[s];
            if (!in_handler && h->used && h->scratch && h->discarded) fprintf(stderr, "pc_game: card %u was a scratch card: %u card call(s) changed it and the changes were NOT saved\n", s + 1, h->discarded);
            if (!in_handler && h->used && h->dirty) fprintf(stderr, "pc_game: card %u: the last changes are NOT saved (%s)\n", s + 1, h->path);
        }
    }
    leave();
}
static BOOL WINAPI on_console(DWORD event) {
    if (event != CTRL_C_EVENT && event != CTRL_BREAK_EVENT && event != CTRL_CLOSE_EVENT && event != CTRL_LOGOFF_EVENT && event != CTRL_SHUTDOWN_EVENT) return FALSE;
    if (event == CTRL_C_EVENT && ignore_console_int) return TRUE;
    InterlockedExchange(&in_handler, 1);
    pc_cardhost_finalize(); pc_runtime_signal_finalize();
    ExitProcess(128 + event);
    return TRUE;
}
static void on_signal(int sig) {
    /* Only a sig_atomic_t store and handler reinstallation in CRT signal
     * context. Win32 Ctrl events use on_console instead. CRT raise(SIGTERM)
     * is synthetic on Windows; delivery completes at the next host boundary. */
    pending_signal = sig;
    signal(sig, on_signal);
}
void pc_cardhost_install(void) {
    enter();
    pc_card_set_call_hooks(on_begin, on_end); pc_runtime_set_finalizer(pc_cardhost_finalize); finalized = 0;
    if (!installed) {
        installed = 1; atexit(pc_cardhost_finalize);
        if (signal(SIGTERM, on_signal) == SIG_IGN) signal(SIGTERM, SIG_IGN);
        ignore_console_int = signal(SIGINT, on_signal) == SIG_IGN;
        if (ignore_console_int) signal(SIGINT, SIG_IGN);
        /* Win32 invokes handlers in reverse registration order. Register after
         * the CRT's lazy handler so console events flush on this OS thread,
         * even when no further card call will run. */
        if (!SetConsoleCtrlHandler(on_console, TRUE)) fprintf(stderr, "pc_game: cannot install console card finalizer (Windows error %lu)\n", GetLastError());
    }
    leave();
}
void pc_cardhost_close_all(void) {
    enter();
    pc_card_set_call_hooks(NULL, NULL); pc_runtime_set_finalizer(NULL);
    for (uint32_t s = 0; s < PC_CARDHOST_SLOTS; s++) { if (hosts[s].used) pc_card_attach(s, NULL); drop(&hosts[s]); }
    finalized = in_call = guarded = 0; pending_signal = 0; leave();
}
int pc_cardhost_is_open(uint32_t s) { return s < PC_CARDHOST_SLOTS && hosts[s].used; }
const uint8_t *pc_cardhost_image(uint32_t s) { return pc_cardhost_is_open(s) ? hosts[s].img : NULL; }
const char *pc_cardhost_path(uint32_t s) { return s < PC_CARDHOST_SLOTS ? hosts[s].path : ""; }
int pc_cardhost_is_scratch(uint32_t s) { return pc_cardhost_is_open(s) && hosts[s].scratch; }
int pc_cardhost_is_dirty(uint32_t s) { return pc_cardhost_is_open(s) && hosts[s].dirty; }
uint32_t pc_cardhost_writes(uint32_t s) { return s < PC_CARDHOST_SLOTS ? hosts[s].writes : 0; }
uint32_t pc_cardhost_discarded(uint32_t s) { return s < PC_CARDHOST_SLOTS ? hosts[s].discarded : 0; }
void pc_cardhost_set_step_hook(void (*hook)(int)) { step_hook = hook; }
void pc_cardhost_set_point_hook(void (*hook)(const char *)) { point_hook = hook; }
int pc_cardhost_in_signal_handler(void) { return in_handler != 0; }
