/* The POSIX calls the runtime uses that MinGW-w64's CRT lacks, for the Windows build only (docs/pc-windows.md). The Windows ninja file
 * (tools/pc/win/configure_win.py) force-includes this header (`-include`) into every runtime and test source; the Linux build never sees
 * it (tools/pc/configure_pc.py skips src/pc/win/). Each name maps to the nearest Windows behaviour; where that is weaker than POSIX
 * (no symbolic-link refusal, no O_CLOEXEC) the line says so, and docs/pc-windows.md lists it as an M11 item. */
#ifndef PC_WIN_POSIX_COMPAT_H
#define PC_WIN_POSIX_COMPAT_H

#ifdef _WIN32
#include <fcntl.h>
#include <direct.h>
#include <io.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#ifndef NAME_MAX
#define NAME_MAX 255
#endif
/* O_NOFOLLOW and O_CLOEXEC have no Windows meaning; they carry _O_BINARY instead, so the runtime's file opens (each names one of them)
 * are binary as on Linux: the CRT's default text mode turns each 0x0A written into 0x0D 0x0A (the WAV test, 2026-11-30) */
#define O_NOFOLLOW _O_BINARY   /* weaker: Windows opens through a link (M11: reparse-point check) */
#define O_CLOEXEC _O_BINARY    /* no fork/exec in the Windows build */
#define O_DIRECTORY 0
#define S_ISLNK(m) 0        /* weaker: lstat is stat, a link is never seen (M11) */
#define lstat stat
/* stat: the CRT's, with a regular file's size read through an open handle: NTFS updates the directory entry, which the CRT's stat reads,
 * lazily while another handle writes the file (a WAV being written, read back by its test) */
int pc_win_stat(const char *path, struct stat *st);
#define stat(path, st) pc_win_stat((path), (st))
#define fsync(fd) _commit(fd)
#define fchmod(fd, mode) ((void)(fd), (void)(mode), 0)

/* realpath: GetFullPathName, with POSIX's failure for a path that does not exist; `resolved` NULL = malloc'd */
char *pc_win_realpath(const char *path, char *resolved);
#define realpath pc_win_realpath
ssize_t pc_win_pwrite(int fd, const void *buf, size_t n, off_t off);
#define pwrite pc_win_pwrite
ssize_t pc_win_getline(char **line, size_t *cap, FILE *f);
#define getline pc_win_getline
/* mkdir(path, mode): the mode is ignored (MinGW's mkdir takes the path only) */
#define mkdir(path, ...) _mkdir(path)
/* links: refused (EPERM) until M11 decides on reparse points; the tests that make one check the refusal paths only on Linux */
int pc_win_nolink(const char *target, const char *path);
#define symlink pc_win_nolink
#define link pc_win_nolink
#define geteuid() 1
int pc_win_setenv(const char *name, const char *value, int overwrite);
#define setenv pc_win_setenv
#define unsetenv(name) pc_win_setenv((name), "", 1)
/* the bytes of the process's address space that are reserved or committed (Linux: the sum of /proc/self/maps) */
size_t pc_win_mapped_bytes(void);
#endif

#endif /* PC_WIN_POSIX_COMPAT_H */
