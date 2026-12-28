/* The settings at the start of the program: one decision, never a refusal (settings_open.h). */
#define _GNU_SOURCE /* renameat2 */
#include "settings_open.h"
#include "settings_import.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#ifndef _WIN32
#include <sys/file.h>
#endif

#define KEPT_NAMES 99

int pc_settings_same_identity(int known_a, unsigned long long volume_a, unsigned long long index_a, int known_b,
                              unsigned long long volume_b, unsigned long long index_b) {
    if (!known_a || !known_b) return -1;
    return volume_a == volume_b && index_a == index_b;
}

/* Is the opened `file` the file at `path` (a link there is followed)? 1 yes, 0 no or nothing is there, -1 it cannot be told. */
static int same_file(FILE *file, const char *path) {
    unsigned long long volume[2] = {0, 0}, index[2] = {0, 0};
    int known[2];
#ifdef _WIN32
    if (access(path, F_OK) != 0 && errno == ENOENT) return 0;
    known[0] = pc_win_identity(NULL, fileno(file), &volume[0], &index[0]) == 0;
    known[1] = pc_win_identity(path, -1, &volume[1], &index[1]) == 0; /* the whole file index; a link there is not followed: not known */
#else
    struct stat own, other;

    if (stat(path, &other) != 0) {
        if (errno == ENOENT || errno == ENOTDIR) return 0;
        known[1] = 0;
    } else {
        known[1] = 1;
        volume[1] = (unsigned long long)other.st_dev;
        index[1] = (unsigned long long)other.st_ino;
    }
    known[0] = fstat(fileno(file), &own) == 0;
    if (known[0]) {
        volume[0] = (unsigned long long)own.st_dev;
        index[0] = (unsigned long long)own.st_ino;
    }
#endif
    return pc_settings_same_identity(known[0], volume[0], index[0], known[1], volume[1], index[1]);
}

/* 1 when the name `path` is a link (Windows: or lies behind one). */
static int is_link(const char *path) {
    struct stat st;
#ifdef _WIN32
    return lstat(path, &st) != 0 && errno == ELOOP;
#else
    return lstat(path, &st) == 0 && S_ISLNK(st.st_mode);
#endif
}

/* Gives the damaged file a free name beside itself, by a step that refuses an existing name. 0 with the name in `kept`; -1 with the
 * reason in `why`, and then nothing was moved. */
static int set_aside(const char *path, char *kept, size_t size, char *why, size_t why_size) {
    for (int n = 1; n <= KEPT_NAMES; n++) {
        struct stat st;
        int length = n == 1 ? snprintf(kept, size, "%s.damaged", path) : snprintf(kept, size, "%s.damaged-%d", path, n);
        int moved = -1;

        if (length < 0 || (size_t)length >= size) {
            snprintf(why, why_size, "its name is too long");
            return -1;
        }
        if (lstat(kept, &st) == 0) continue;
#if defined(RENAME_NOREPLACE) && !defined(_WIN32)
        moved = renameat2(AT_FDCWD, path, AT_FDCWD, kept, RENAME_NOREPLACE);
        if (moved != 0 && (errno == EINVAL || errno == ENOSYS || errno == EOPNOTSUPP))
#endif
        moved = pc_settings_publish(path, kept);
        if (moved == 0) return 0;
        if (moved == 1) {       /* a plain rename could replace another start's backup: never */
            snprintf(why, why_size, "this folder has no safe way to rename a file");
            return -1;
        }
        if (errno != EEXIST) {
            snprintf(why, why_size, "%s", strerror(errno));
            return -1;
        }
    }
    snprintf(why, why_size, "all %d backup names are taken", KEPT_NAMES);
    return -1;
}

/* One start at a time judges and moves a damaged file. 0 when this start has the file to itself. */
static int lock_damaged(FILE *file, const char *path) {
#ifdef _WIN32
    (void)file;
    return pc_win_settings_lock(path);
#else
    (void)path;
    return flock(fileno(file), LOCK_EX | LOCK_NB);
#endif
}

/* The name still holds the very file that was read, and it is a regular file, not a link. */
static int still_there(FILE *file, const char *path) {
    struct stat st;

    return lstat(path, &st) == 0 && S_ISREG(st.st_mode) && same_file(file, path) == 1;
}

/* No file at the 2.0 name: the 1.0 settings once, else the defaults; with `make` the file is written. 0, or 1 with `notice` when no file
 * can be made (and the session then saves nothing). */
static int first_start(const PcUserPaths *paths, PcUserConfig *config, int *created, int make, int *copied, char *import_note,
                       size_t note_size, char *notice, size_t size) {
    char err[2 * PC_USER_PATH_MAX + 256];
    int made = 0;

    *copied = pc_settings_import(paths->config_1_0, paths->config, err, sizeof(err));
    if (*copied < 0) {
        /* said once: the file made now is what the next start finds */
        snprintf(notice, size, "The 1.0 settings were not taken over (%s). The game starts with the default settings.", err);
        make = 1;
    } else if (*copied == 2 && import_note != NULL) {
        snprintf(import_note, note_size, "%s", err);
    }
    if (pc_user_config_load(paths->config, config, make ? &made : NULL, err, sizeof(err)) != 0) {
        pc_user_config_init(config);
        pc_user_config_no_writes();
        /* the folder takes no file: that is what the player has to know, also beside a 1.0 file that was not copied */
        snprintf(notice, size, "The settings cannot be saved (%s). The game starts with the default settings.", err);
        return 1;
    }
    if (created != NULL) *created = made;
    return 0;
}

#define UNTOUCHED "No settings are saved this time, and no file was changed."

int pc_settings_open(const PcUserPaths *paths, PcUserConfig *config, int *created, int *imported, char *import_note, size_t note_size,
                     char *notice, size_t size) {
    char why[256] = "", stays[256] = "", kept[PC_USER_PATH_MAX + 16];
    const char *path = paths->config;
    int linked = is_link(path), copied = 0, same, damaged, moved = -1, unsaved;
    FILE *file;

    *notice = 0;
    if (created != NULL) *created = 0;
    if (imported != NULL) *imported = 0;
    pc_user_config_init(config);
    file = pc_settings_open_regular(path);
    if (file == NULL) {
        if ((errno == ENOENT || errno == ENOTDIR) && !linked) {
            unsaved = first_start(paths, config, created, created != NULL, &copied, import_note, note_size, notice, size);
            if (imported != NULL && copied > 0) *imported = copied;
            return unsaved;
        }
        /* a folder, a pipe, a device, a file without the right to read it, a link to nothing */
        pc_user_config_no_writes();
        snprintf(notice, size, "The settings file could not be read (%s). The game starts with the default settings. " UNTOUCHED,
                 errno == EISDIR ? "it is a folder" : errno == EINVAL ? "it is not a regular file" :
                 errno == ENOENT ? "it is a link to a file that is not there" : strerror(errno));
        return 1;
    }
    same = same_file(file, paths->config_1_0);
    damaged = pc_user_config_damaged(file, path, why, sizeof(why));
    if (!damaged && (fseek(file, 0, SEEK_SET) != 0 || pc_user_config_parse(file, path, config) != 0)) {
        damaged = 1;
        snprintf(why, sizeof(why), "it cannot be read");
        pc_user_config_init(config);
    }
    if (same != 0) {
        /* one file under both names (a link in either direction, a second name), or not known: a save would write 1.0's settings */
        fclose(file);
        pc_user_config_no_writes();
        snprintf(notice, size, "The settings file %s the 1.0 settings file%s. The game starts with %s. " UNTOUCHED,
                 same > 0 ? "is the same file as" : "cannot be told from", same > 0 ? " (one is a link to the other)" : "",
                 damaged ? "the default settings" : "the settings in it");
        return 1;
    }
    if (!damaged) {
        fclose(file);
        return 0;
    }
    if (linked) {
        snprintf(stays, sizeof(stays), "it is a link");
    } else if (lock_damaged(file, path) != 0) {
        snprintf(stays, sizeof(stays), "another copy of the game is using it");
    } else {
        if (!still_there(file, path)) {
            snprintf(stays, sizeof(stays), "it changed while it was read");
        } else {
#ifdef _WIN32
            fclose(file); /* a file that is open is not renamed there; the lock is by name */
            file = NULL;
#endif
            moved = set_aside(path, kept, sizeof(kept), stays, sizeof(stays));
        }
        if (moved == 0) {
            /* a fresh file at once, also when the caller makes none: the next start then has nothing to say */
            unsaved = first_start(paths, config, created, 1, &copied, import_note, note_size, notice, size);
            if (imported != NULL && copied > 0) *imported = copied;
            if (!unsaved) {
                snprintf(notice, size, "The settings file could not be read (%s). The game starts with the default settings. "
                                       "The old file is kept as %s", why, kept);
            }
#ifdef _WIN32
            pc_win_settings_unlock();
#else
            fclose(file); /* and with it the lock */
#endif
            return unsaved;
        }
#ifdef _WIN32
        pc_win_settings_unlock();
#endif
    }
    if (file != NULL) fclose(file);
    pc_user_config_no_writes();
    snprintf(notice, size, "The settings file could not be read (%s) and stays where it is (%s). The game starts with the default "
                           "settings. " UNTOUCHED, why, stays);
    return 1;
}
