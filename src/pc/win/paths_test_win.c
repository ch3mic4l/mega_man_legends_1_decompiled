/* Native Windows controls: synthetic files only, in this invocation's build/ directory. */
#include "posix_compat.h"
#include "../runtime/outpath.h"
#include "../game/user_paths.h"
#include <errno.h>
#include <pthread.h>
#include <string.h>
#include <windows.h>

/* settings_import.c itself, its one rename (the C library's) sent through race_rename */
static int race_rename(const char *from, const char *to);
#pragma push_macro("rename")
#undef rename
#define rename race_rename
#include "../features/settings/settings_import.c"
#pragma pop_macro("rename")

static const char *race_rival; /* what another start writes to the destination right before the move */
static int race_calls;
static int race_rename(const char *from, const char *to) {
    race_calls++;
    if (race_rival != NULL) {
        FILE *f = fopen(to, "wbx");
        if (f != NULL) { fputs(race_rival, f); fclose(f); }
    }
    return (rename)(from, to);
}

static int file_is(const char *path, const char *text) {
    char got[64] = {0};
    FILE *f = fopen(path, "rb");
    size_t n = f != NULL ? fread(got, 1, sizeof(got) - 1, f) : 0;
    if (f != NULL) fclose(f);
    return f != NULL && n == strlen(text) && strcmp(got, text) == 0;
}

static int checks, failures;
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("FAILED %d: %s (errno %d)\n", __LINE__, #x, errno); } } while (0)

typedef struct { int fd, slot, failed; } Writer;
static void *writer(void *arg) {
    Writer *w = arg;
    char bytes[64];
    memset(bytes, 'A' + w->slot, sizeof(bytes));
    for (int i = 0; i < 128; i++) if (pwrite(w->fd, bytes, sizeof(bytes), 64 * w->slot) != sizeof(bytes)) w->failed++;
    return NULL;
}

int main(void) {
    char root[PATH_MAX], file[PATH_MAX], moved[PATH_MAX], junction[PATH_MAX], normal[PATH_MAX], err[256];
    PcOutState before, after;
    PcUserPaths paths;
    unsigned long long volume, index;
    BY_HANDLE_FILE_INFORMATION info;
    CHECK(getcwd(root, sizeof(root)) != NULL);
    for (char *p = root; *p; p++) if (*p == '\\') *p = '/';
    CHECK(pc_win_set_data_root(root) == 0);
    CHECK(strcmp(pc_win_data_root(), root) == 0);
    CHECK(pc_user_paths(&paths, err, sizeof(err)) == 0);
    printf("pc-winpaths: config=%s data=%s\n", paths.config, paths.data);
    mkdir("build", 0700);
    snprintf(file, sizeof(file), "%s/build/winpaths-control.bin", root);
    snprintf(moved, sizeof(moved), "%s/build/winpaths-moved.bin", root);
    snprintf(junction, sizeof(junction), "%s/build/winpaths-junction", root);
    unlink(file); unlink(moved);
    int fd = pc_win_open(file, O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
    CHECK(fd >= 0);
    if (fd < 0) return 1;
    CHECK(pc_win_identity(file, -1, &volume, &index) == 0);
    CHECK(GetFileInformationByHandle((HANDLE)_get_osfhandle(fd), &info));
    CHECK(volume == info.dwVolumeSerialNumber);
    CHECK(index == (((unsigned long long)info.nFileIndexHigh << 32) | info.nFileIndexLow));
    printf("pc-winpaths: full identity volume=%llu index=%llu\n", volume, index);
    CHECK(pc_out_final_state(file, &before, err, sizeof(err)) == 0);
    CHECK(before.dev == volume && before.ino == index);
    CHECK(lseek(fd, 700, SEEK_SET) == 700);
    pthread_t threads[8]; Writer writers[8];
    for (int i = 0; i < 8; i++) {
        writers[i] = (Writer){fd, i, 0};
        CHECK(pthread_create(&threads[i], NULL, writer, &writers[i]) == 0);
    }
    for (int i = 0; i < 8; i++) {
        CHECK(pthread_join(threads[i], NULL) == 0);
        CHECK(writers[i].failed == 0);
    }
    CHECK(lseek(fd, 0, SEEK_CUR) == 700);
    CHECK(lseek(fd, 0, SEEK_SET) == 0);
    char bytes[512];
    CHECK(read(fd, bytes, sizeof(bytes)) == sizeof(bytes));
    for (int i = 0; i < 512; i++) CHECK(bytes[i] == 'A' + i / 64);
    close(fd);
    CHECK(pc_out_final_unchanged(file, &before, err, sizeof(err)) == 0);
    CHECK(rename(file, moved) == 0);
    FILE *f = fopen(file, "wb"); CHECK(f != NULL); if (f) fclose(f);
    CHECK(pc_out_final_state(file, &after, err, sizeof(err)) == 0);
    CHECK(before.dev != after.dev || before.ino != after.ino);
    CHECK(pc_out_final_unchanged(file, &before, err, sizeof(err)) != 0);
    CHECK(pc_out_confine_dir(root, "build", normal, sizeof(normal), err, sizeof(err)) == 0);
    {
        /* m7-relpath1fix1: a release build's root is the executable's folder, a drive-letter path (pc_win_data_root: "C:/...", no
         * PC_REPO_ROOT). pc_out_confine_dir takes it with '/' or '\\' separators, a relative or a drive-absolute output folder, and
         * refuses a folder outside its build/ and a root that does not exist. */
        char broot[PATH_MAX], expect[PATH_MAX], missing[PATH_MAX];
        CHECK(root[0] != 0 && root[1] == ':' && root[2] == '/');
        snprintf(expect, sizeof(expect), "%s/build", root);
        CHECK(pc_out_confine_dir(root, "build", normal, sizeof(normal), err, sizeof(err)) == 0 && _stricmp(normal, expect) == 0);
        strcpy(broot, root);
        for (char *p = broot; *p; p++) if (*p == '/') *p = '\\';
        CHECK(pc_out_confine_dir(broot, "build", normal, sizeof(normal), err, sizeof(err)) == 0 && _stricmp(normal, expect) == 0);
        CHECK(pc_out_confine_dir(root, expect, normal, sizeof(normal), err, sizeof(err)) == 0 && _stricmp(normal, expect) == 0);
        CHECK(pc_out_confine_dir(root, "disks", normal, sizeof(normal), err, sizeof(err)) != 0);
        snprintf(missing, sizeof(missing), "%s/relpath1fix1-no-such-root", root);
        CHECK(pc_out_confine_dir(missing, "build", normal, sizeof(normal), err, sizeof(err)) != 0);
    }
    {
        /* m7-win20a: a folder named in Polish and Japanese (no western code page has both). The UTF-8 name must reach the real folder
         * through the CRT's narrow calls and through paths_win.c, and come back unchanged. Needs the manifest's UTF-8 code page. */
        static const char word[] = "\xC5\x81\xC3\xB3" "d\xC5\xBA \xE6\x97\xA5\xE6\x9C\xAC";
        char dir[PATH_MAX], leaf[PATH_MAX];
        int u;
        CHECK(GetACP() == CP_UTF8);
        snprintf(dir, sizeof(dir), "%s/build/%s", root, word);
        snprintf(leaf, sizeof(leaf), "%s/winpaths.bin", dir);
        CHECK(mkdir(dir, 0700) == 0);
        CHECK(GetFileAttributesW(L"build\\\u0141\u00F3d\u017A \u65E5\u672C") == FILE_ATTRIBUTE_DIRECTORY);
        u = pc_win_open(leaf, O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
        CHECK(u >= 0);
        if (u >= 0) close(u);
        CHECK(pc_win_identity(leaf, -1, &volume, &index) == 0);
        CHECK(pc_win_fullpath(leaf, normal, sizeof(normal)) == 0 && strcmp(normal, leaf) == 0);
        f = fopen(leaf, "rb"); CHECK(f != NULL); if (f) fclose(f);
        CHECK(unlink(leaf) == 0);
        CHECK(_rmdir(dir) == 0);
    }
    {
        /* m7-testbuild20afix1: the first copy of the 1.0 settings never replaces a 2.0 file made between the look and the move */
        char dir[PATH_MAX], source[PATH_MAX], dest[PATH_MAX], pattern[PATH_MAX];
        WIN32_FIND_DATAA found;
        HANDLE h;
        int files = 0;
        snprintf(dir, sizeof(dir), "%s/build/winpaths-settings", root);
        snprintf(source, sizeof(source), "%s/config.ini", dir);
        snprintf(dest, sizeof(dest), "%s/config-2.0.ini", dir);
        snprintf(pattern, sizeof(pattern), "%s/config*", dir);
        CHECK(mkdir(dir, 0700) == 0);
        f = fopen(source, "wb"); CHECK(f != NULL); if (f) { fputs("volume=60\n", f); fclose(f); }
        race_rival = "volume=33\n";
        CHECK(pc_settings_import(source, dest, err, sizeof(err)) == 0);
        CHECK(race_calls == 1);
        CHECK(file_is(dest, "volume=33\n") && file_is(source, "volume=60\n"));
        CHECK(unlink(dest) == 0);
        race_rival = NULL;
        CHECK(pc_settings_import(source, dest, err, sizeof(err)) == 1);
        CHECK(race_calls == 2);
        CHECK(file_is(dest, "volume=60\n") && file_is(source, "volume=60\n"));
        h = FindFirstFileA(pattern, &found);
        if (h != INVALID_HANDLE_VALUE) { do files++; while (FindNextFileA(h, &found)); FindClose(h); }
        CHECK(files == 2); /* no temporary file is left */
        unlink(source); unlink(dest);
        CHECK(_rmdir(dir) == 0);
    }
    CHECK(pc_win_junction(root, junction) == 0);
    CHECK(pc_out_confine_dir(root, "build/winpaths-junction", normal, sizeof(normal), err, sizeof(err)) != 0);
    snprintf(normal, sizeof(normal), "%s/build/winpaths-junction/build/winpaths-control.bin", root);
    CHECK(pc_win_open(normal, O_WRONLY | O_NOFOLLOW) < 0);
    CHECK(pc_out_final_state(normal, &after, err, sizeof(err)) != 0);
    CHECK(pc_out_tmp_create(junction, normal, sizeof(normal), err, sizeof(err)) < 0);
    CHECK(pc_win_remove_junction(junction) == 0);
    int tmpfd = pc_out_tmp_create("build", normal, sizeof(normal), err, sizeof(err));
    CHECK(tmpfd >= 0);
    if (tmpfd >= 0) { close(tmpfd); unlink(normal); }
    PcOutName one = {0}, two = {0};
    strcpy(one.path, "C:/build/File.hash"); strcpy(one.real, one.path);
    strcpy(two.path, "c:/BUILD/file.hash"); strcpy(two.real, two.path);
    CHECK(pc_out_name_reserved(".PCOUT-synthetic"));
    CHECK(pc_out_name_same(&one, &two));
    CHECK(pc_out_name_listed(two.path, two.real, &one, 1));
    unlink(file); unlink(moved);
    printf("pc-winpaths: %s (%d checks; concurrent pwrite, cursor, identity, replacement, UTF-8 names, settings copy, junction)\n", failures ? "FAIL" : "PASS", checks);
    return failures != 0;
}
