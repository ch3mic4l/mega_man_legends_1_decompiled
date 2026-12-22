#ifndef PC_PATH_H
#define PC_PATH_H

#include <stddef.h>
#include <string.h>

#ifdef _WIN32
#define PC_WINDOWS_PATHS 1
#else
#define PC_WINDOWS_PATHS 0
#endif

/* Host paths only. Backslashes and colons are ordinary filename bytes on Unix. */
static inline const char *pc_path_last_separator(const char *path, int windows) {
    const char *slash = strrchr(path, '/');
    const char *back = windows ? strrchr(path, '\\') : NULL;
    return back && (!slash || back > slash) ? back : slash;
}

static inline int pc_path_drive(const char *path) {
    return ((path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z')) && path[1] == ':';
}

static inline const char *pc_path_basename(const char *path, const char *slash) {
    return slash ? slash + 1 : path;
}

static inline int pc_path_drive_root(const char *path, const char *slash, int windows) {
    return windows && pc_path_drive(path) && slash == path + 2;
}

static inline int pc_path_drive_relative(const char *path) {
    return pc_path_drive(path) && path[2] != '/' && path[2] != '\\';
}

/* Resolve a reference beside a file, preserving the original separator and any
 * rooted path (including UNC). Never depend on a drive's current directory. */
enum PcPathResult { PC_PATH_OK, PC_PATH_TOO_LONG, PC_PATH_DRIVE_RELATIVE };

static inline enum PcPathResult pc_path_beside(const char *file, const char *name, int windows,
                                              char *out, size_t size) {
    if (windows && (pc_path_drive_relative(file) || pc_path_drive_relative(name)))
        return PC_PATH_DRIVE_RELATIVE;
    const char *last = pc_path_last_separator(file, windows);
    int rooted = name[0] == '/' || (windows && (name[0] == '\\' || pc_path_drive(name)));
    size_t prefix = rooted || !last ? 0 : (size_t)(last + 1 - file);
    size_t len = strlen(name);
    if (prefix >= size || len >= size - prefix) return PC_PATH_TOO_LONG;
    memcpy(out, file, prefix);
    memcpy(out + prefix, name, len + 1);
    return PC_PATH_OK;
}
#endif
