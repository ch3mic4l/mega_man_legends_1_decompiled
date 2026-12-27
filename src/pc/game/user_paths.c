/* Player paths and directory creation. Keep platform-specific filesystem calls here. */
#define _XOPEN_SOURCE 700
#include "user_paths.h"
#include "../path.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <unistd.h>
#endif

static int absolute(const char path[]) {
    if (path == NULL) {
        return 0;
    }
#ifdef _WIN32
    if ((path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z')) {
        return path[1] == ':' && (path[2] == '/' || path[2] == '\\');
    }
    return path[0] == '/' || path[0] == '\\';
#else
    return path[0] == '/';
#endif
}

static int path_for(const char *variable, const char *fallback, const char *suffix, char *out, size_t size) {
    const char *base = getenv(variable);
    int n;

#ifdef _WIN32
    if (pc_win_app_container()) {
        /* never a folder the system names in the environment: in an app that is a cache */
        base = pc_win_app_folder();
        n = base == NULL ? -1 : snprintf(out, size, "%s/mml-pc%s", base, suffix);
        return n < 0 || (size_t)n >= size ? -1 : 0;
    }
#endif
    if (absolute(base)) {
        n = snprintf(out, size, "%s/mml-pc%s", base, suffix);
    } else {
        base = getenv("HOME");
        if (!absolute(base)) {
#ifdef _WIN32
            char roaming[PC_USER_PATH_MAX];
            if ((base == NULL || base[0] == 0) && pc_win_appdata(roaming, sizeof(roaming)) == 0) {
                n = snprintf(out, size, "%s/mml-pc%s", roaming, suffix);
                return n < 0 || (size_t)n >= size ? -1 : 0;
            }
#endif
            return -1;
        }
        n = snprintf(out, size, "%s/%s/mml-pc%s", base, fallback, suffix);
    }
    return n < 0 || (size_t)n >= size ? -1 : 0;
}

int pc_user_paths(PcUserPaths *paths, char *err, size_t size) {
    if (path_for("XDG_CONFIG_HOME", ".config", "/config-2.0.ini", paths->config, sizeof(paths->config)) != 0 ||
        path_for("XDG_CONFIG_HOME", ".config", "/config.ini", paths->config_1_0, sizeof(paths->config_1_0)) != 0 ||
        path_for("XDG_DATA_HOME", ".local/share", "", paths->data, sizeof(paths->data)) != 0) {
#ifdef _WIN32
        if (pc_win_app_container()) {
            snprintf(err, size, "the app's own folder for settings and memory cards is not known, or its name is too long");
            return -1;
        }
#endif
        snprintf(err, size, "player paths need absolute HOME or XDG_CONFIG_HOME/XDG_DATA_HOME, and paths shorter than %d bytes",
                 PC_USER_PATH_MAX);
        return -1;
    }
    if (snprintf(paths->card1, sizeof(paths->card1), "%s/card1.mcd", paths->data) >= (int)sizeof(paths->card1) ||
        snprintf(paths->card2, sizeof(paths->card2), "%s/card2.mcd", paths->data) >= (int)sizeof(paths->card2)) {
        snprintf(err, size, "the player card path is too long");
        return -1;
    }
    return 0;
}

int pc_user_ensure_parent(const char *file, char *err, size_t size) {
    char path[PC_USER_PATH_MAX];
    size_t i, length = strlen(file);
#ifdef _WIN32
    int closed = 0;
#endif

    if (length >= sizeof(path)) {
        snprintf(err, size, "the player path is too long");
        return -1;
    }
    memcpy(path, file, length + 1);
    for (i = 1; i < length; i++) {
        struct stat st;
        int made;

        if (path[i] != '/'
#ifdef _WIN32
            && path[i] != '\\'
#endif
        ) {
            continue;
        }
#ifdef _WIN32
        if (i == 2 && path[1] == ':') continue;
#endif
        path[i] = 0;
#ifdef _WIN32
        if (pc_win_app_container()) {
            closed = pc_win_app_dir(path, closed);
            if (closed < 0) {
                snprintf(err, size, "cannot create player directory %s: %s", path, strerror(errno));
                return -1;
            }
            path[i] = '/';
            continue;
        }
        made = _mkdir(path);
#else
        made = mkdir(path, 0700);
#endif
        if ((made != 0 && errno != EEXIST) || stat(path, &st) != 0 || !S_ISDIR(st.st_mode)) {
            snprintf(err, size, "cannot create player directory %s: %s", path, strerror(errno));
            return -1;
        }
        path[i] = '/';
    }
#ifdef _WIN32
    if (closed) {
        snprintf(err, size, "cannot use the folder of %s: Windows does not let the app look at it", file);
        return -1;
    }
#endif
    return 0;
}

int pc_user_disc_path(const char *config, const char value[], char *out, size_t size) {
    if (!*value || (!absolute(value) && !pc_path_last_separator(config, PC_WINDOWS_PATHS))) return -1;
    return pc_path_beside(config, value, PC_WINDOWS_PATHS, out, size) == PC_PATH_OK ? 0 : -1;
}

int pc_user_resolve_path(const char *path, char out[PC_USER_PATH_MAX]) {
    if (*path == 0) {
        return -1;
    }
#ifdef _WIN32
    return _fullpath(out, path, PC_USER_PATH_MAX) == NULL ? -1 : 0;
#else
    char *resolved = realpath(path, NULL);
    char input[PC_USER_PATH_MAX], cwd[PC_USER_PATH_MAX];
    char *part, *rest;
    size_t used = 0;
    int length;

    if (resolved != NULL) {
        length = snprintf(out, PC_USER_PATH_MAX, "%s", resolved);
        free(resolved);
        return length < 0 || length >= PC_USER_PATH_MAX ? -1 : 0;
    }
    if (absolute(path)) {
        length = snprintf(input, sizeof(input), "%s", path);
    } else {
        if (getcwd(cwd, sizeof(cwd)) == NULL) return -1;
        length = snprintf(input, sizeof(input), "%s/%s", cwd, path);
    }
    if (length < 0 || length >= PC_USER_PATH_MAX) return -1;

    for (part = strtok_r(input, "/", &rest); part != NULL; part = strtok_r(NULL, "/", &rest)) {
        if (strcmp(part, ".") == 0) continue;
        if (strcmp(part, "..") == 0) {
            while (used > 0 && out[--used] != '/') {}
            continue;
        }
        size_t n = strlen(part);
        out[used++] = '/';
        memcpy(out + used, part, n);
        used += n;
    }
    if (used == 0) out[used++] = '/';
    out[used] = 0;
    return 0;
#endif
}
