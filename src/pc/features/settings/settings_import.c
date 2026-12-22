/* The one-time copy of the 1.0 settings file (settings_import.h). */
#define _GNU_SOURCE /* renameat2 */
#include "settings_import.h"
#include "../../game/user_config.h"
#include "../../game/old_path.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Gives the finished temporary file its name, in one step that refuses an existing `dest`: 0 done, -1 with errno (EEXIST: `dest` exists),
 * 1 the file system has no such step. */
static int publish(const char *tmp, const char *dest) {
#ifdef _WIN32
    return (rename)(tmp, dest); /* the C library's own, which never replaces */
#else
    if (link(tmp, dest) == 0) return unlink(tmp);
    if (errno == EEXIST) return -1;
#ifdef RENAME_NOREPLACE
    /* a file system without hard links */
    if (renameat2(AT_FDCWD, tmp, AT_FDCWD, dest, RENAME_NOREPLACE) == 0) return 0;
    if (errno != EINVAL && errno != ENOSYS && errno != EOPNOTSUPP && errno != EPERM) return -1;
#endif
    return 1;
#endif
}

static int copy(FILE *in, int fd) {
    char buffer[4096];
    size_t n;
    FILE *out = fdopen(fd, "wb");
    int saved = 0;

    if (out == NULL) {
        saved = errno;
        close(fd);
        errno = saved;
        return -1;
    }
    while (saved == 0 && (n = fread(buffer, 1, sizeof(buffer), in)) > 0) {
        if (fwrite(buffer, 1, n, out) != n) saved = errno ? errno : EIO;
    }
    if (saved == 0 && (ferror(in) || fflush(out) != 0 || fsync(fd) != 0)) saved = errno ? errno : EIO;
    if (fclose(out) != 0 && saved == 0) saved = errno;
    errno = saved;
    return saved == 0 ? 0 : -1;
}

/* Windows: 1.0.1 wrote paths in the PC's old code page (old_path.h). What each path of the copy means is decided while the 1.0 files are
 * as 1.0 left them, and written as marked UTF-8; a path that cannot be told keeps its bytes, unmarked. The copy lies beside `source`, so
 * relative paths mean the same, and messages name `source`. */
static int settle_paths(const char *source, const char *tmp, char *err, size_t size) {
    unsigned page = pc_old_page();
    PcUserConfig config;
    FILE *file;
    int bad;

    if (page == PC_PAGE_NONE || page == PC_PAGE_UTF8) return 0;
    file = fopen(tmp, "rb");
    pc_user_config_init(&config);
    bad = file == NULL || pc_user_config_parse(file, source, &config) != 0;
    if (file != NULL && fclose(file) != 0) bad = 1;
    if (bad) {
        snprintf(err, size, "cannot read the copy of the 1.0 settings %s: %s", source, strerror(errno));
        return -1;
    }
    return pc_user_config_save(tmp, &config, err, size);
}

int pc_settings_import(const char *source, const char *dest, char *err, size_t size) {
    char tmp[4096 + 8];
    struct stat st;
    FILE *in;
    int fd, saved, no_publish = 0;

    if (lstat(dest, &st) == 0) return 0;
    in = fopen(source, "rb");
    if (in == NULL) {
        if (errno == ENOENT) return 0;
        snprintf(err, size, "cannot read the 1.0 settings %s: %s", source, strerror(errno));
        return -1;
    }
    if (snprintf(tmp, sizeof(tmp), "%s.XXXXXX", dest) >= (int)sizeof(tmp)) {
        fclose(in);
        snprintf(err, size, "the settings path is too long");
        return -1;
    }
    fd = mkstemp(tmp); /* mode 0600 */
    if (fd < 0) {
        saved = errno;
    } else {
        saved = copy(in, fd) == 0 ? 0 : errno;
        if (saved == 0 && settle_paths(source, tmp, err, size) != 0) {
            unlink(tmp);
            fclose(in);
            return -1;
        }
        if (saved == 0) saved = (no_publish = publish(tmp, dest)) == 0 ? 0 : errno;
        if (saved != 0 || no_publish) unlink(tmp);
    }
    fclose(in);
    if (saved == 0 && !no_publish) return 1;
    if (lstat(dest, &st) == 0) return 0; /* another start was first */
    if (no_publish == 1) {
        snprintf(err, size, "the 1.0 settings %s were not copied: this file system cannot add %s without the risk of replacing one", source, dest);
        return 2;
    }
    snprintf(err, size, "cannot copy the 1.0 settings %s to %s: %s", source, dest, strerror(saved));
    return -1;
}
