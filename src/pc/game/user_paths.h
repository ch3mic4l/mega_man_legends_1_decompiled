#ifndef PC_USER_PATHS_H
#define PC_USER_PATHS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PC_USER_PATH_MAX 4096

typedef struct {
    char config[PC_USER_PATH_MAX];     /* 2.0's own settings */
    char config_1_0[PC_USER_PATH_MAX]; /* the 1.0 settings beside it: copied once, never written */
    char data[PC_USER_PATH_MAX];
    char card1[PC_USER_PATH_MAX];
    char card2[PC_USER_PATH_MAX];
} PcUserPaths;

/* Absolute XDG directories, or HOME fallbacks. Resolves names only; makes nothing. */
int pc_user_paths(PcUserPaths *paths, char *err, size_t size);
/* Creates the parent directories of a file, including missing HOME/XDG parents. */
int pc_user_ensure_parent(const char *file, char *err, size_t size);
/* A config disc path is absolute, or relative to the config's directory. */
int pc_user_disc_path(const char *config, const char value[], char *out, size_t size);
/* Canonical absolute path for an existing file, or a normalized absolute name for a missing file. */
int pc_user_resolve_path(const char *path, char out[PC_USER_PATH_MAX]);

#ifdef __cplusplus
}
#endif

#endif
