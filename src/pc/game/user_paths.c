/* Player paths and directory creation. Keep platform-specific filesystem calls here. */
#include "user_paths.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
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

    if (absolute(base)) {
        n = snprintf(out, size, "%s/mml-pc%s", base, suffix);
    } else {
        base = getenv("HOME");
        if (!absolute(base)) {
            return -1;
        }
        n = snprintf(out, size, "%s/%s/mml-pc%s", base, fallback, suffix);
    }
    return n < 0 || (size_t)n >= size ? -1 : 0;
}

int pc_user_paths(PcUserPaths *paths, char *err, size_t size) {
    int n;

    if (path_for("XDG_CONFIG_HOME", ".config", "/config.ini", paths->config, sizeof(paths->config)) != 0 ||
        path_for("XDG_DATA_HOME", ".local/share", "", paths->data, sizeof(paths->data)) != 0) {
        snprintf(err, size, "player paths need absolute HOME or XDG_CONFIG_HOME/XDG_DATA_HOME, and paths shorter than %d bytes",
                 PC_USER_PATH_MAX);
        return -1;
    }
    n = snprintf(paths->card1, sizeof(paths->card1), "%s/card1.mcd", paths->data);
    if (n < 0 || (size_t)n >= sizeof(paths->card1)) {
        snprintf(err, size, "the player card path is too long");
        return -1;
    }
    return 0;
}

int pc_user_ensure_parent(const char *file, char *err, size_t size) {
    char path[PC_USER_PATH_MAX];
    size_t i, length = strlen(file);

    if (length >= sizeof(path)) {
        snprintf(err, size, "the player path is too long");
        return -1;
    }
    memcpy(path, file, length + 1);
    for (i = 1; i < length; i++) {
        struct stat st;
        int made;

        if (path[i] != '/') {
            continue;
        }
        path[i] = 0;
#ifdef _WIN32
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
    return 0;
}

int pc_user_disc_path(const char *config, const char value[], char *out, size_t size) {
    const char *slash = strrchr(config, '/');
    int n;

    if (value[0] == 0) {
        return -1;
    }
    if (absolute(value)) {
        n = snprintf(out, size, "%s", value);
    } else if (slash != NULL) {
        n = snprintf(out, size, "%.*s/%s", (int)(slash - config), config, value);
    } else {
        return -1;
    }
    return n < 0 || (size_t)n >= size ? -1 : 0;
}
