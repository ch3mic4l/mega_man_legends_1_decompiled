/* The settings at the start of the program: read, made, or set aside, never a refusal (settings_open.h). */
#define _GNU_SOURCE /* renameat2 */
#include "settings_open.h"
#include "settings_import.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define KEPT_NAMES 99

/* Gives the damaged file a free name beside itself. 0 with the name in `kept`, 1 it is gone already (another start moved it), -1 with
 * errno. */
static int set_aside(const char *path, char *kept, size_t size) {
    for (int n = 1; n <= KEPT_NAMES; n++) {
        struct stat st;
        int length = n == 1 ? snprintf(kept, size, "%s.damaged", path) : snprintf(kept, size, "%s.damaged-%d", path, n);

        if (length < 0 || (size_t)length >= size) {
            errno = ENAMETOOLONG;
            return -1;
        }
        if (lstat(kept, &st) == 0) continue;
        int moved = -1;
#if defined(RENAME_NOREPLACE) && !defined(_WIN32)
        /* one step, so two starts at once keep one copy */
        moved = renameat2(AT_FDCWD, path, AT_FDCWD, kept, RENAME_NOREPLACE);
        if (moved != 0 && (errno == EINVAL || errno == ENOSYS || errno == EOPNOTSUPP))
#endif
        moved = pc_settings_publish(path, kept);
        /* a file system without a step that refuses an existing name: the name was free a moment ago */
        if (moved == 1) moved = rename(path, kept);
        if (moved == 0) return 0;
        if (errno == ENOENT) return 1;
        if (errno != EEXIST) return -1;
    }
    errno = EEXIST;
    return -1;
}

int pc_settings_open(const PcUserPaths *paths, PcUserConfig *config, int *created, int *imported, char *import_note, size_t note_size,
                     char *notice, size_t size) {
    char err[PC_USER_PATH_MAX + 256], why[256], kept[PC_USER_PATH_MAX + 16];
    int copied;

    *notice = 0;
    if (created != NULL) *created = 0;
    if (imported != NULL) *imported = 0;
    copied = pc_settings_import(paths->config_1_0, paths->config, err, sizeof(err));
    if (copied < 0) {
        snprintf(notice, size, "The 1.0 settings were not taken over (%s).", err);
    } else {
        if (imported != NULL) *imported = copied;
        if (copied == 2 && import_note != NULL) snprintf(import_note, note_size, "%s", err);
    }
    if (pc_user_config_damaged(paths->config, why, sizeof(why))) {
        int moved = set_aside(paths->config, kept, sizeof(kept));
        if (moved < 0) {
            snprintf(notice, size, "The settings file could not be read (%s) and could not be moved aside (%s). "
                                   "The game starts with the default settings and cannot save them.", why, strerror(errno));
            pc_user_config_init(config);
            return 1;
        }
        if (moved == 0) {
            snprintf(notice, size, "The settings file could not be read (%s). The game starts with the default settings. "
                                   "The old file is kept as %s", why, kept);
        }
    }
    if (pc_user_config_load(paths->config, config, created, err, sizeof(err)) != 0) {
        pc_user_config_init(config);
        if (created != NULL) *created = 0;
        /* the folder takes no file: that is what the player has to know, also beside a 1.0 file that was not copied */
        snprintf(notice, size, "The settings cannot be saved (%s). The game starts with the default settings.", err);
        return 1;
    }
    return 0;
}
