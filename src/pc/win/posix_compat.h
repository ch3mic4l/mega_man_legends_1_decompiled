/* The POSIX calls the runtime uses that MinGW-w64's CRT lacks, for the Windows build only (docs/pc-windows.md). The Windows ninja file
 * (tools/pc/win/configure_win.py) force-includes this header (`-include`) into every runtime and test source; the Linux build never sees
 * it (tools/pc/configure_pc.py skips src/pc/win/). Each name maps to the nearest Windows behaviour; where that is weaker than POSIX
 * (no O_CLOEXEC) the line says so, and docs/pc-windows.md lists it as an M11 item. */
#ifndef PC_WIN_POSIX_COMPAT_H
#define PC_WIN_POSIX_COMPAT_H

#ifdef _WIN32
/* MinGW's <io.h> (also included by <fcntl.h>) declares deprecated MSVC `long tell(int)` in the global namespace,
 * colliding with static `tell(...)` helpers in POSIX/Linux sources (e.g. src/pc/features/interp/between.c). */
#define tell pc_win_mingw_deprecated_tell
#include <fcntl.h>
#include <direct.h>
#include <io.h>
#undef tell
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#ifndef NAME_MAX
#define NAME_MAX 255
#endif
/* O_NOFOLLOW selects pc_win_open checks in outpath.c. Both flags include _O_BINARY: the CRT's default text mode
 * turns each 0x0A into 0x0D 0x0A (the WAV test, 2026-11-30). */
#define O_NOFOLLOW (0x20000000 | _O_BINARY) /* pc_win_open enforces reparse-point refusal */
#define O_CLOEXEC _O_BINARY    /* no fork/exec in the Windows build */
#define O_DIRECTORY 0
#define S_ISLNK(m) 0        /* pc_win_lstat rejects reparse points before returning mode bits */
int pc_win_lstat(const char *path, struct stat *st);
#define lstat(path, st) pc_win_lstat((path), (st))
int pc_win_open(const char *path, int flags, ...);
/* Full volume serial + 64-bit file index; never use the CRT's folded st_ino for identity. */
int pc_win_identity(const char *path, int fd, unsigned long long *volume, unsigned long long *index);
/* One start at a time judges and moves a damaged settings file (features/settings/settings_open.c): a named mutex of the file's full
 * path, never waited for. 0 taken, -1 another start holds it or it cannot be made. */
int pc_win_settings_lock(const char *path);
void pc_win_settings_unlock(void);
int pc_win_plain_path(const char *path, int missing_leaf);
int pc_win_fullpath(const char *path, char *out, size_t size);
const char *pc_win_data_root(void);
int pc_win_set_data_root(const char *path);
int pc_win_appdata(char *out, size_t size);
/* An installed app (a console's always) runs in an app container: Windows answers "access denied" for the folders above the app's own, and
 * a console also for every form of a real name that holds a drive. 1 in such a program, 0 in an ordinary one (docs/pc-windows.md). */
int pc_win_app_container(void);
/* The folder an app keeps the player's settings and cards in, given once at the start by the app's own front (its LocalState folder; the
 * system's name for it needs a system call this code does not make). Refused in an ordinary program. NULL: not given. */
int pc_win_set_app_folder(const char *path);
const char *pc_win_app_folder(void);
/* One folder of a path in an app, from the top down: 0 there or made now, 1 closed to us (whether it is a link is not known), -1 with errno.
 * `in_closed`: the folder above was closed; nothing new is made in it. */
int pc_win_app_dir(const char *path, int in_closed);
/* `file` (an open handle) is `name` directly in the open `folder`, by volume and real name. */
int pc_win_handle_in(void *folder, void *file, const char *name);
/* "volume serial:/real/name" of an open object: the same for every spelling of its path. */
int pc_win_volume_name(void *handle, char *out, size_t size);
int pc_win_junction(const char *target, const char *path);
int pc_win_remove_junction(const char *path);
/* stat and fstat: the CRT's, with a regular file's size and identity read through a handle. NTFS updates the directory entry, which the
 * CRT's stat reads, lazily while another handle writes the file (a WAV being written, read back by its test); and the CRT gives no file
 * identity (st_ino 0; fstat's st_dev is the fd). Here st_dev is the volume serial and st_ino the file index folded to the CRT's 16 bits
 * (legacy metadata only; output identity uses pc_win_identity) */
int pc_win_stat(const char *path, struct stat *st);
int pc_win_fstat(int fd, struct stat *st);
#define stat(path, st) pc_win_stat((path), (st))
#define fstat(fd, st) pc_win_fstat((fd), (st))
/* rename: POSIX replaces an existing target (the CRT's rename fails with EEXIST) */
int pc_win_rename(const char *from, const char *to);
#define rename(from, to) pc_win_rename((from), (to))
/* fopen: msvcrt's has no C11 exclusive mode ("wx" fails with EINVAL); the stand-in opens those with O_CREAT|O_EXCL */
FILE *pc_win_fopen(const char *path, const char *mode);
#define fopen(path, mode) pc_win_fopen((path), (mode))
#define fsync(fd) _commit(fd)
#define fchmod(fd, mode) ((void)(fd), (void)(mode), 0)

/* realpath: absolute drive path, refusing reparse components; `resolved` NULL = malloc'd. */
char *pc_win_realpath(const char *path, char *resolved);
#define realpath pc_win_realpath
ssize_t pc_win_pwrite(int fd, const void *buf, size_t n, off_t off);
#define pwrite pc_win_pwrite
ssize_t pc_win_getline(char **line, size_t *cap, FILE *f);
#define getline pc_win_getline
/* mkdir(path, mode): the mode is ignored (MinGW's mkdir takes the path only) */
#define mkdir(path, ...) _mkdir(path)
/* Link creation is unsupported by this shim. Native refusal controls use a directory junction. */
int pc_win_nolink(const char *target, const char *path);
#define symlink pc_win_nolink
#define link pc_win_nolink
#define geteuid() 1
int pc_win_setenv(const char *name, const char *value, int overwrite);
#define setenv pc_win_setenv
#define unsetenv(name) pc_win_setenv((name), "", 1)
/* the bytes of the process's address space that are reserved or committed (Linux: the sum of /proc/self/maps) */
size_t pc_win_mapped_bytes(void);
/* after a start error: a console window that only this program uses stays open until Enter (start_error_win.c) */
void pc_win_hold_console(void);
#endif

#endif /* PC_WIN_POSIX_COMPAT_H */
