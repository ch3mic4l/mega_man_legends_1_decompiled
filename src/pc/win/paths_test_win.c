/* Native Windows controls: synthetic files only, in this invocation's build/ directory. */
#include <windows.h>
/* The laptop has one volume: for the object `other_volume` Windows' answer names another one. */
static HANDLE other_volume;
static BOOL told_information(HANDLE h, BY_HANDLE_FILE_INFORMATION *info) {
    BOOL ok = GetFileInformationByHandle(h, info);
    if (ok && other_volume != NULL && h == other_volume) info->dwVolumeSerialNumber ^= 1;
    return ok;
}
#define GetFileInformationByHandle told_information
#include "paths_win.c" /* itself: the tests set app_container and call checked_handle */
#undef GetFileInformationByHandle
#include "../runtime/outpath.h"
#include "../game/user_config.h"
#include "../game/user_paths.h"
#include "../features/settings/settings_open.h"
#include "../card/card_host.h"
#include "../card/card_look.h"
#include "../card/mcd.h"
#include "../card/pc_card.h"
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

int pc_user_renderer_available(const char *name) { return strcmp(name, "auto") == 0; }

/* m7-rel102fix1: which file a card or disc path in the settings of 1.0.1 means. Made-up files in build/oldpaths, removed at the end. */
static char top[PATH_MAX], ini[PATH_MAX];
static UINT old_page;
static PcUserConfig config;

/* top/<folder>/<name in page>.mcd as UTF-8; `write` (if not 0) makes that file with this one byte, through the wide calls */
static const char *old_file(const char *folder, const char *name, UINT page, char write) {
    static char out[4][PATH_MAX];
    static int turn;
    wchar_t base[PATH_MAX], stem[64], full[PATH_MAX];
    char *path = out[turn++ & 3];
    CHECK(MultiByteToWideChar(CP_UTF8, 0, top, -1, base, PATH_MAX) && MultiByteToWideChar(page, 0, name, -1, stem, 64));
    swprintf(full, PATH_MAX, L"%ls/%hs/%ls.mcd", base, folder, stem);
    CHECK(WideCharToMultiByte(CP_UTF8, 0, full, -1, path, PATH_MAX, NULL, NULL));
    if (write != 0) {
        DWORD n = 0;
        HANDLE h = CreateFileW(full, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
        CHECK(h != INVALID_HANDLE_VALUE && WriteFile(h, &write, 1, &n, NULL) && n == 1);
        CloseHandle(h);
    }
    return path;
}
static int holds(const char *path) {        /* the byte in the file, opened as the game opens it; 0: no file */
    FILE *f = fopen(path, "rb");
    int c = f != NULL ? getc(f) : 0;
    if (f != NULL) fclose(f);
    return c;
}
static void settings(const char *first, const char *second, const char *disc) {
    FILE *f = fopen(ini, "wb");
    CHECK(f != NULL);
    if (f == NULL) return;
    fprintf(f, "[game]\r\ndisc=%s\r\n[cards]\r\ncard1=%s\r\ncard2=1\r\ncard2_path=%s\r\n", disc, first, second);
    fclose(f);
}
static size_t contents(char *out, size_t size) {
    FILE *f = fopen(ini, "rb");
    size_t n = f != NULL ? fread(out, 1, size - 1, f) : 0;
    if (f != NULL) fclose(f);
    out[n] = 0;
    return n;
}
static int load(void) { char err[512]; return pc_user_config_load(ini, &config, NULL, err, sizeof(err)); }
static int save(void) { char err[512]; return pc_user_config_save(ini, &config, err, sizeof(err)); }

static void old_paths(const char *root) {
    static const char both[] = "\xC3\xA9";     /* UTF-8 for one letter, two letters in the old page */
    static const char mark[] = "# mml-pc: UTF-8 path\r\n";
    static const char *const folders[] = {"one", "two", "disc"};
    static char before[8192], after[8192], a[PATH_MAX], b[PATH_MAX], c[PATH_MAX], err[512];
    char own[16];                              /* the same letter in the old page, not UTF-8 */
    BOOL lost = FALSE;
    GetLocaleInfoEx(LOCALE_NAME_SYSTEM_DEFAULT, LOCALE_IDEFAULTANSICODEPAGE | LOCALE_RETURN_NUMBER, (wchar_t *)&old_page, 2);
    if (GetACP() != CP_UTF8 || old_page == 0 || old_page == CP_UTF8 ||
        !WideCharToMultiByte(old_page, WC_NO_BEST_FIT_CHARS, L"\u00E9", -1, own, sizeof(own), NULL, &lost) || lost) {
        printf("pc-winpaths: SKIPPED the 1.0.1 settings paths (process page %u, system page %u)\n", GetACP(), old_page);
        return;
    }
    printf("pc-winpaths: 1.0.1 settings paths, system page %u\n", old_page);
    snprintf(top, sizeof(top), "%s/build/oldpaths", root);
    snprintf(ini, sizeof(ini), "%s/config.ini", top);
    CHECK(mkdir(top, 0700) == 0);
    for (int i = 0; i < 3; i++) { snprintf(a, sizeof(a), "%s/%s", top, folders[i]); CHECK(mkdir(a, 0700) == 0); }
    snprintf(a, sizeof(a), "%s/one/%s.mcd", top, both);
    snprintf(b, sizeof(b), "%s/two/%s.mcd", top, both);
    snprintf(c, sizeof(c), "%s/disc/%s.mcd", top, both);

    /* neither file is there: UTF-8 stays, the rest is the old page's name */
    settings(a, b, c);
    CHECK(load() == 0 && strcmp(config.card1, a) == 0 && strcmp(config.card2_path, b) == 0);
    snprintf(after, sizeof(after), "one/%s.mcd", own); snprintf(before, sizeof(before), "%s/two/%s.mcd", top, own);
    settings(after, before, c);
    CHECK(load() == 0 && strcmp(config.card1, a) == 0 && strcmp(config.card2_path, b) == 0);
    /* both cards of 1.0.1 have the two-letter name; the disc came from the file dialog, so only its UTF-8 name exists */
    old_file("one", both, old_page, '1'); old_file("two", both, old_page, '2'); old_file("disc", both, CP_UTF8, 'D');
    settings(a, b, c);
    CHECK(load() == 0 && holds(config.card1) == '1' && holds(config.card2_path) == '2' && holds(config.disc) == 'D');
    CHECK(strcmp(config.card1, old_file("one", both, old_page, 0)) == 0);
    /* saved: marked, stable, and not decided again when the other name appears */
    CHECK(save() == 0 && contents(before, sizeof(before)) > 0);
    snprintf(after, sizeof(after), "[game]\r\n%sdisc=%s\r\n[cards]\r\n%scard1=%s\r\ncard2=1\r\n%scard2_path=%s\r\n", mark, c,
             mark, old_file("one", both, old_page, 0), mark, old_file("two", both, old_page, 0));
    CHECK(strcmp(before, after) == 0);
    CHECK(load() == 0 && save() == 0 && contents(after, sizeof(after)) > 0 && strcmp(before, after) == 0);
    old_file("disc", both, old_page, 'X');
    CHECK(load() == 0 && holds(config.card1) == '1' && holds(config.card2_path) == '2' && holds(config.disc) == 'D');
    /* both names there: the one 1.0.1 used */
    old_file("one", both, CP_UTF8, 'n'); old_file("two", both, CP_UTF8, 'n');
    settings(a, b, c);
    CHECK(load() == 0 && holds(config.card1) == '1' && holds(config.card2_path) == '2');
    /* bytes that are only good in the old page */
    snprintf(after, sizeof(after), "one/%s.mcd", own); snprintf(before, sizeof(before), "%s/two/%s.mcd", top, own);
    settings(after, before, c);
    CHECK(load() == 0 && holds(config.card1) == 'n' && holds(config.card2_path) == 'n');
    /* plain letters: the file keeps its bytes */
    settings("one/plain.mcd", "two/plain.mcd", "disc/plain.chd");
    CHECK(contents(before, sizeof(before)) > 0 && load() == 0 && save() == 0 && contents(after, sizeof(after)) > 0 && strcmp(before, after) == 0);
    /* a drive without a folder: read, shown as it is, refused as a card, and its line kept by a save */
    settings("C:one.mcd", "\"c:two.mcd\"", "C:disc.chd");
    CHECK(load() == 0 && strcmp(config.card1, "C:one.mcd") == 0 && strcmp(config.card2_path, "c:two.mcd") == 0);
    CHECK(pc_user_path_no_folder(config.disc) && strcmp(config.disc, "C:disc.chd") == 0);
    CHECK(pc_user_card_unsure(&config, 0, err, sizeof(err)) && strstr(err, PC_USER_NO_FOLDER) != NULL);
    CHECK(pc_user_card_unsure(&config, 1, err, sizeof(err)) && strstr(err, PC_USER_NO_FOLDER) != NULL);
    config.volume = 7;
    CHECK(save() == 0 && contents(after, sizeof(after)) > 0 && strstr(after, "card1=C:one.mcd\r\n") != NULL &&
          strstr(after, "card2_path=\"c:two.mcd\"\r\n") != NULL && strstr(after, "disc=C:disc.chd\r\n") != NULL && strstr(after, mark) == NULL);
    strcpy(config.card1, "C:/saves/one.mcd");
    CHECK(save() == 0 && load() == 0 && strcmp(config.card1, "C:/saves/one.mcd") == 0 && !pc_user_card_unsure(&config, 0, err, sizeof(err)));
    /* a drive that is not there: refused, and its line stays as it was, unmarked */
    char drive = 'Z';
    while (drive > 'C' && (GetLogicalDrives() & (1u << (drive - 'A')))) drive--;
    CHECK(drive > 'C');
    snprintf(a, sizeof(a), "%c:/saves/%s.mcd", drive, both);
    settings(a, "", "");
    CHECK(load() == 0 && pc_user_card_unsure(&config, 0, err, sizeof(err)) && !pc_user_card_unsure(&config, 1, err, sizeof(err)));
    config.volume = 7;
    CHECK(save() == 0 && contents(after, sizeof(after)) > 0 && strstr(after, "volume=7") != NULL && strstr(after, mark) == NULL);
    snprintf(before, sizeof(before), "card1=%s\r\n", a);
    CHECK(strstr(after, before) != NULL);

    for (int i = 0; i < 3; i++) {
        unlink(old_file(folders[i], both, old_page, 0)); unlink(old_file(folders[i], both, CP_UTF8, 0));
        snprintf(a, sizeof(a), "%s/%s", top, folders[i]);
        CHECK(_rmdir(a) == 0);
    }
    CHECK(unlink(ini) == 0 && _rmdir(top) == 0);
}

/* Parents that answer "access denied", as an installed app meets them: a rule on two made-up folders denies everybody the look, and
 * app_container is set by hand. build/hidden cannot be listed, build/hidden/up not looked at; .../up/app is the app's own folder. */
static HANDLE plain_open(const char *path) { /* follows links, as an open that came after a swap would */
    return CreateFileA(path, FILE_READ_ATTRIBUTES, 7, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
}
static void drop_privilege(const char *name) { /* an administrator's "backup" rights look past every rule: off for this test */
    TOKEN_PRIVILEGES p = {1, {{{0, 0}, 0}}};
    HANDLE t;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES, &t)) return;
    if (LookupPrivilegeValueA(NULL, name, &p.Privileges[0].Luid)) AdjustTokenPrivileges(t, FALSE, &p, 0, NULL, NULL);
    CloseHandle(t);
}
static void hidden_parents(const char *root) {
    static const char *const made[] = {"up/app/f.bin", "up/loose.bin", "up/app/new.bin", "up/app/sub/s.bin", "aside/s.bin"};
    static const char *const dirs[] = {"up/app/sub", "up/app", "up", "aside", ""};
    char d[PATH_MAX], w[PATH_MAX], p[PATH_MAX], q[PATH_MAX], command[PATH_MAX * 2 + 100];
    BY_HANDLE_FILE_INFORMATION info;
    unsigned long long volume, index;
    HANDLE h;
    int fd, saved = app_container;
#define AT(out, name) snprintf(out, sizeof(out), "%s/%s", d, name)
    snprintf(d, sizeof(d), "%s/build/hidden", root);
    for (int i = 4; i >= 0; i--) { AT(p, dirs[i]); CHECK(mkdir(p, 0700) == 0); }
    for (int i = 0; i < 5; i++) if (i != 2) { FILE *f; AT(p, made[i]); f = fopen(p, "wb"); CHECK(f != NULL); if (f) fclose(f); }
    AT(p, "up/app/link"); AT(q, "aside"); CHECK(pc_win_junction(q, p) == 0);
    AT(p, "up/linkapp"); AT(q, "up/app"); CHECK(pc_win_junction(q, p) == 0);
    strcpy(w, d);
    for (char *c = w; *c; c++) if (*c == '/') *c = '\\';
    snprintf(command, sizeof(command), "icacls \"%s\\up\" /deny *S-1-1-0:(RA) >nul && icacls \"%s\" /deny *S-1-1-0:(RD) >nul", w, w);
    CHECK(system(command) == 0);
    drop_privilege("SeBackupPrivilege"); drop_privilege("SeRestorePrivilege");
    AT(p, "up");
    CHECK(GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_ACCESS_DENIED); /* the scene is what it should be */

    AT(p, "up/app/f.bin");
    app_container = 0; /* an ordinary program: refused, as before */
    CHECK(pc_win_plain_path(p, 0) != 0 && pc_win_identity(p, -1, &volume, &index) != 0 && pc_win_open(p, O_RDWR | O_NOFOLLOW) < 0);
    app_container = 1;
    CHECK(pc_win_plain_path(p, 0) == 0 && pc_win_identity(p, -1, &volume, &index) == 0);
    fd = pc_win_open(p, O_RDWR | O_NOFOLLOW); CHECK(fd >= 0); if (fd >= 0) close(fd);
    AT(p, "up/app/new.bin");
    fd = pc_win_open(p, O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW, 0600); CHECK(fd >= 0); if (fd >= 0) close(fd);
    AT(p, "up/app/sub/s.bin"); CHECK(pc_win_identity(p, -1, &volume, &index) == 0);
    AT(p, "up/app"); CHECK(realpath(p, q) != NULL && pc_win_identity(p, -1, &volume, &index) == 0); /* the app's own folder */
    /* right in the folder nobody could look at: no file, old or new */
    AT(p, "up/loose.bin"); CHECK(pc_win_plain_path(p, 0) != 0 && pc_win_open(p, O_RDWR | O_NOFOLLOW) < 0);
    AT(p, "up/none.bin"); CHECK(pc_win_plain_path(p, 1) != 0 && pc_win_open(p, O_RDWR | O_CREAT | O_NOFOLLOW, 0600) < 0);
    /* links in and as the first folder that can be looked at, streams, devices */
    AT(p, "up/app/link/s.bin"); CHECK(pc_win_plain_path(p, 0) != 0 && errno == ELOOP && pc_win_open(p, O_RDWR | O_NOFOLLOW) < 0);
    AT(p, "up/linkapp/f.bin"); CHECK(pc_win_plain_path(p, 0) != 0 && errno == ELOOP && pc_win_open(p, O_RDWR | O_NOFOLLOW) < 0);
    AT(p, "up/app/f.bin:s"); CHECK(pc_win_open(p, O_RDWR | O_CREAT | O_NOFOLLOW, 0600) < 0);
    CHECK(pc_win_open("//./NUL", O_RDWR | O_NOFOLLOW) < 0);
    /* the opened object: what an open gets when a folder is swapped for a link after the look */
    AT(p, "up/app/link/s.bin"); AT(q, "up/app/sub/s.bin"); h = plain_open(p);
    CHECK(h != INVALID_HANDLE_VALUE && checked_handle(h, q, &info) != 0); CloseHandle(h);
    h = plain_open(q); CHECK(h != INVALID_HANDLE_VALUE && checked_handle(h, q, &info) == 0);
    /* the same names on another volume are another place */
    char here[PATH_MAX], there[PATH_MAX];
    HANDLE top;
    AT(p, "up/app/sub"); top = plain_open(p);
    CHECK(top != INVALID_HANDLE_VALUE && pc_win_handle_in(top, h, "s.bin") && !pc_win_handle_in(top, h, "t.bin") && !pc_win_handle_in(h, h, "s.bin"));
    CHECK(pc_win_volume_name(h, here, sizeof(here)) == 0 && strstr(here, "/up/app/sub/s.bin") != NULL);
    other_volume = h;
    CHECK(!pc_win_handle_in(top, h, "s.bin") && checked_handle(h, q, &info) != 0);
    CHECK(pc_win_volume_name(h, there, sizeof(there)) == 0 && strcmp(here, there) != 0);
    other_volume = NULL;
    CloseHandle(top); CloseHandle(h);

    /* the player's settings: made in the app's own folder, whatever the environment says; never in, or through, a folder nobody could look at */
    static PcUserPaths user;
    static PcUserConfig config;
    char err[512];
    int created = 0;
    CHECK(pc_user_paths(&user, err, sizeof(err)) != 0); /* the front has not said where */
    AT(p, "up"); CHECK(pc_win_set_app_folder(p) != 0);
    AT(p, "up/linkapp"); CHECK(pc_win_set_app_folder(p) != 0 && pc_win_app_folder() == NULL);
    AT(p, "up/app/"); CHECK(pc_win_set_app_folder(p) == 0);
    AT(p, "up/app"); CHECK(pc_user_paths(&user, err, sizeof(err)) == 0 && strncmp(user.config, p, strlen(p)) == 0 && strcmp(user.config + strlen(p), "/mml-pc/config-2.0.ini") == 0);
    CHECK(strncmp(user.card1, p, strlen(p)) == 0 && strcmp(user.card1 + strlen(p), "/mml-pc/card1.mcd") == 0);
    CHECK(pc_user_config_load(user.config, &config, &created, err, sizeof(err)) == 0 && created);
    config.scale = 3; CHECK(pc_user_config_save(user.config, &config, err, sizeof(err)) == 0);
    CHECK(pc_user_config_load(user.config, &config, &created, err, sizeof(err)) == 0 && !created && config.scale == 3);
    /* m7-inimsg20ajoin: the start's own opener in the app's folder, its parents closed. A good file is read as it is; a damaged one gets
     * the name beside itself and a fresh file is there at once; without a file the first start makes one. None of the three ends in a
     * session that saves nothing. */
    static const char junk[] = "these lines are\nno settings at all\n";
    static char notice[1024], note[1024];
    char kept[PATH_MAX + 16];
    int imported = 0, races = race_calls;
    FILE *bad;
    CHECK(pc_settings_open(&user, &config, &created, &imported, note, sizeof(note), notice, sizeof(notice)) == 0 && !created && !imported &&
          notice[0] == 0 && config.scale == 3);
    bad = fopen(user.config, "wb"); CHECK(bad != NULL); if (bad != NULL) { fputs(junk, bad); fclose(bad); }
    snprintf(kept, sizeof(kept), "%s.damaged", user.config);
    CHECK(pc_settings_open(&user, &config, &created, &imported, note, sizeof(note), notice, sizeof(notice)) == 0 && created && config.scale == 2);
    printf("pc-winpaths: app folder, damaged settings: %s\n", notice);
    CHECK(strstr(notice, "(nothing in it is a setting)") != NULL && strstr(notice, "The old file is kept as ") != NULL && strstr(notice, kept) != NULL);
    CHECK(file_is(kept, junk) && !file_is(user.config, junk));
    config.scale = 3; CHECK(pc_user_config_save(user.config, &config, err, sizeof(err)) == 0);
    CHECK(pc_settings_open(&user, &config, &created, &imported, note, sizeof(note), notice, sizeof(notice)) == 0 && !created && notice[0] == 0 &&
          config.scale == 3);
    CHECK(unlink(kept) == 0 && unlink(user.config) == 0);
    CHECK(pc_settings_open(&user, &config, &created, &imported, note, sizeof(note), notice, sizeof(notice)) == 0 && created && !imported &&
          notice[0] == 0);
    CHECK(GetFileAttributesA(user.config) != INVALID_FILE_ATTRIBUTES && !pc_user_config_writes_off());
    race_calls = races;
    CHECK(unlink(user.config) == 0); AT(p, "up/app/mml-pc"); CHECK(_rmdir(p) == 0);
    AT(p, "up/config.ini"); CHECK(pc_user_ensure_parent(p, err, sizeof(err)) != 0);
    AT(p, "up/made/config.ini"); CHECK(pc_user_ensure_parent(p, err, sizeof(err)) != 0);
    AT(p, "up/app/link/made/config.ini"); CHECK(pc_user_ensure_parent(p, err, sizeof(err)) != 0);
    AT(p, "up/app/f.bin/config.ini"); CHECK(pc_user_ensure_parent(p, err, sizeof(err)) != 0);
    app_container = 0; /* an ordinary program keeps its own places and cannot be given another */
    AT(p, "up/app"); CHECK(pc_win_set_app_folder(p) != 0 && pc_win_app_folder() == NULL);
    CHECK(pc_win_set_app_folder(root) != 0 && pc_win_app_folder() == NULL); /* nor a folder it can see */
    app_container = 1; CHECK(pc_win_set_app_folder(root) == 0); /* which is nothing but the program's kind */
    app_container = 0; CHECK(pc_win_set_app_folder(root) != 0 && pc_win_app_folder() == NULL);
    AT(p, "up/app/made/config.ini"); CHECK(pc_user_ensure_parent(p, err, sizeof(err)) != 0);

    app_container = saved;
    snprintf(command, sizeof(command), "icacls \"%s\" /remove:d *S-1-1-0 >nul && icacls \"%s\\up\" /remove:d *S-1-1-0 >nul", w, w);
    CHECK(system(command) == 0);
    AT(p, "up/none.bin"); CHECK(GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES); /* the refused name was not made */
    AT(p, "up/made"); CHECK(GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES);
    AT(p, "aside/made"); CHECK(GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES);
    AT(p, "up/app/made"); CHECK(GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES);
    AT(p, "up/app/link"); CHECK(pc_win_remove_junction(p) == 0);
    AT(p, "up/linkapp"); CHECK(pc_win_remove_junction(p) == 0);
    for (int i = 0; i < 5; i++) { AT(p, made[i]); CHECK(unlink(p) == 0); }
    for (int i = 0; i < 5; i++) { AT(p, dirs[i]); CHECK(_rmdir(p) == 0); }
#undef AT
}

/* m7-inierr20a: the settings code's pc_old_page() (configure_win.py: --wrap): the real one, then `left_errno` in errno, as system code
 * may leave it. -1: errno as the real one left it. */
static int left_errno = -1, old_page_calls;
unsigned __real_pc_old_page(void);
unsigned __wrap_pc_old_page(void);
unsigned __wrap_pc_old_page(void) {
    unsigned page = __real_pc_old_page();
    old_page_calls++;
    if (left_errno >= 0) errno = left_errno;
    return page;
}

/* A new player's first save (no folder, no file), and a settings file that is there but cannot be opened. */
static void first_save(const char *root) {
    static const int left[] = {-1, 0, EACCES, EEXIST, ENOENT};
    static const char text[] = "[audio]\nvolume=36\n";
    static PcUserConfig mine;
    char base[PATH_MAX], folder[PATH_MAX], path[PATH_MAX], err[PATH_MAX + 256];
    HANDLE h;
    DWORD n = 0;
    int rc;

    snprintf(base, sizeof(base), "%s/build/winpaths-first", root);
    snprintf(folder, sizeof(folder), "%s/mml-pc", base);
    snprintf(path, sizeof(path), "%s/config-2.0.ini", folder);
    for (size_t i = 0; i < sizeof(left) / sizeof(left[0]); i++) {
        CHECK(GetFileAttributesA(base) == INVALID_FILE_ATTRIBUTES);
        CHECK(pc_user_config_load(path, &mine, NULL, err, sizeof(err)) == 0);
        strcpy(mine.disc, "C:/discs/game.chd");
        old_page_calls = 0;
        left_errno = left[i];
        rc = pc_user_config_save(path, &mine, err, sizeof(err));
        left_errno = -1;
        if (rc != 0) printf("pc-winpaths: first save, errno %d left behind: %s\n", left[i], err);
        CHECK(rc == 0 && old_page_calls > 0);
        CHECK(GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES);
        CHECK(pc_user_config_load(path, &mine, NULL, err, sizeof(err)) == 0 && strcmp(mine.disc, "C:/discs/game.chd") == 0);
        unlink(path); _rmdir(folder); _rmdir(base);
    }
    /* another program holds the file: its own reason is told, and it is never taken for a missing one and replaced */
    CHECK(mkdir(base, 0700) == 0 && mkdir(folder, 0700) == 0);
    h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
    CHECK(h != INVALID_HANDLE_VALUE && WriteFile(h, text, sizeof(text) - 1, &n, NULL) && n == sizeof(text) - 1);
    left_errno = ENOENT;
    rc = pc_user_config_save(path, &mine, err, sizeof(err));
    left_errno = -1;
    printf("pc-winpaths: settings file in use: %s\n", rc != 0 ? err : "saved");
    CHECK(rc != 0 && strstr(err, "cannot open config ") == err && strstr(err, strerror(EACCES)) != NULL);
    CloseHandle(h);
    CHECK(file_is(path, text));
    CHECK(unlink(path) == 0 && _rmdir(folder) == 0 && _rmdir(base) == 0);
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
    if (GetACP() != CP_UTF8) {
        printf("pc-winpaths: SKIPPED the UTF-8 folder name (this Windows ignores the manifest: process page %u)\n", GetACP());
    } else {
        /* m7-win20a: a folder named in Polish and Japanese (no western code page has both). The UTF-8 name must reach the real folder
         * through the CRT's narrow calls and through paths_win.c, and come back unchanged. Needs the manifest's UTF-8 code page. */
        static const char word[] = "\xC5\x81\xC3\xB3" "d\xC5\xBA \xE6\x97\xA5\xE6\x9C\xAC";
        char dir[PATH_MAX], leaf[PATH_MAX];
        int u;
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
        {
            /* m7-cardbrowse20a: a card under the name an emulator gives a per-game card (TITLE_1.mcd: spaces, round brackets), in a
             * folder with square brackets below the folder of two scripts. The launcher's look (card_look.h) and the card host must
             * agree on it with '/' and with '\\' in the path; the first start makes NAME-2.0 beside it and leaves the file as it is;
             * with NAME-2.0 there the look says it is kept. Invented card bytes only. */
            static uint8_t card[MCD_SIZE], got[MCD_SIZE];
            static const WCHAR wide20[] = L"build\\\u0141\u00F3d\u017A \u65E5\u672C\\[PS1] memcards\\Mega Man Legends (USA)_1-2.0.mcd";
            char sub[PATH_MAX], cpath[PATH_MAX], back[PATH_MAX], pattern[PATH_MAX], cerr[512] = "";
            WIN32_FIND_DATAA found;
            WIN32_FILE_ATTRIBUTE_DATA info20;
            PcCardLook look, look2;
            uint32_t first = 0;
            HANDLE h;
            snprintf(sub, sizeof(sub), "%s/[PS1] memcards", dir);
            snprintf(cpath, sizeof(cpath), "%s/Mega Man Legends (USA)_1.mcd", sub);
            snprintf(back, sizeof(back), "%s", cpath);
            for (char *p = back; *p; p++) if (*p == '/') *p = '\\';
            mcd_make_fresh(card);
            CHECK(mcd_create(card, "BASLUS-00603-DASH00", 1, &first) == MCD_OK);
            CHECK(mkdir(sub, 0700) == 0);
            f = fopen(cpath, "wb"); CHECK(f != NULL); if (f) { CHECK(fwrite(card, 1, MCD_SIZE, f) == MCD_SIZE); fclose(f); }
            pc_card_look(cpath, &look);
            pc_card_look(back, &look2);
            if (look.kind != PC_CARD_LOOK_SAVES || look2.kind != PC_CARD_LOOK_SAVES) printf("pc-winpaths: look: %d \"%s\" / %d \"%s\"\n", (int)look.kind, look.text, (int)look2.kind, look2.text);
            CHECK(look.kind == PC_CARD_LOOK_SAVES && look.saves == 1 && strstr(look.text, "\"Mega Man Legends (USA)_1-2.0.mcd\"") != NULL);
            CHECK(look2.kind == look.kind && look2.saves == 1 && strcmp(look2.text, look.text) == 0);
            CHECK(GetFileAttributesW(wide20) == INVALID_FILE_ATTRIBUTES);                 /* looking made nothing */
            /* one byte short: the look and the host both refuse it, and nothing is made */
            f = fopen(cpath, "wb"); CHECK(f != NULL); if (f) { fwrite(card, 1, MCD_SIZE - 1, f); fclose(f); }
            pc_card_look(back, &look2);
            CHECK(look2.kind == PC_CARD_LOOK_SIZE && strstr(look2.text, "131071 bytes") != NULL);
            CHECK(pc_cardhost_plan_player(0, back, 0, cerr, sizeof(cerr)) == -1);
            pc_cardhost_close_all(); pc_card_reset();
            CHECK(GetFileAttributesW(wide20) == INVALID_FILE_ATTRIBUTES);
            f = fopen(cpath, "wb"); CHECK(f != NULL); if (f) { fwrite(card, 1, MCD_SIZE, f); fclose(f); }
            /* the start, by the path with backslashes as a Windows file list gives it */
            CHECK(pc_cardhost_plan_player(0, back, 0, cerr, sizeof(cerr)) == 0);
            CHECK(pc_cardhost_commit(cerr, sizeof(cerr)) == 0);
            if (cerr[0]) printf("pc-winpaths: card host: %s\n", cerr);
            pc_cardhost_flush();
            pc_cardhost_close_all(); pc_card_reset();
            CHECK(GetFileAttributesExW(wide20, GetFileExInfoStandard, &info20) && info20.nFileSizeHigh == 0 && info20.nFileSizeLow == MCD_SIZE);
            memset(got, 0, sizeof(got));
            f = fopen(cpath, "rb"); CHECK(f != NULL); if (f) { CHECK(fread(got, 1, MCD_SIZE, f) == MCD_SIZE && fgetc(f) == EOF); fclose(f); }
            CHECK(memcmp(got, card, MCD_SIZE) == 0);                                      /* the chosen file: every byte as it was */
            pc_card_look(cpath, &look);
            CHECK(look.kind == PC_CARD_LOOK_KEPT && look.saves == 1 && strstr(look.text, "keeps playing on that card") != NULL);
            printf("pc-winpaths: emulator card name: the look and the host agree, NAME-2.0 made, the file unchanged (%s)\n", look.text);
            /* m7-cardbrowse20afix1: NAME-2.0 marked read-only. The host cannot open it to save on it, and the look refuses it by its
             * name; with the mark off it is kept again. */
            CHECK(SetFileAttributesW(wide20, FILE_ATTRIBUTE_READONLY));
            pc_card_look(back, &look2);
            if (look2.kind != PC_CARD_LOOK_BAD_20) printf("pc-winpaths: look, read-only 2.0 card: %d \"%s\"\n", (int)look2.kind, look2.text);
            CHECK(look2.kind == PC_CARD_LOOK_BAD_20 && strstr(look2.text, "\"Mega Man Legends (USA)_1-2.0.mcd\" beside this file is read-only") != NULL);
            CHECK(pc_cardhost_plan_player(0, back, 0, cerr, sizeof(cerr)) == -1);
            pc_cardhost_close_all(); pc_card_reset();
            CHECK(SetFileAttributesW(wide20, FILE_ATTRIBUTE_NORMAL));
            pc_card_look(back, &look2);
            CHECK(look2.kind == PC_CARD_LOOK_KEPT && look2.saves == 1);
            CHECK(pc_cardhost_plan_player(0, back, 0, cerr, sizeof(cerr)) == 0);
            pc_cardhost_close_all(); pc_card_reset();
            printf("pc-winpaths: a read-only NAME-2.0: the look and the host both refuse it; writable again, both take it\n");
            snprintf(pattern, sizeof(pattern), "%s/*", sub);
            h = FindFirstFileA(pattern, &found);
            if (h != INVALID_HANDLE_VALUE) {
                do {
                    char one[PATH_MAX];
                    if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                    snprintf(one, sizeof(one), "%s/%s", sub, found.cFileName);
                    SetFileAttributesA(one, FILE_ATTRIBUTE_NORMAL);
                    CHECK(unlink(one) == 0);
                } while (FindNextFileA(h, &found));
                FindClose(h);
            }
            CHECK(_rmdir(sub) == 0);
        }
        CHECK(_rmdir(dir) == 0);
    }
    {
        /* m7-testbuild20afix1: the first copy of the 1.0 settings never replaces a 2.0 file made between the look and the move */
        /* m7-inimsg20ajoin: the source is a settings file (a file without one setting is not copied: m7-inimsg20a) */
        char dir[PATH_MAX], source[PATH_MAX], dest[PATH_MAX], pattern[PATH_MAX];
        WIN32_FIND_DATAA found;
        HANDLE h;
        int files = 0;
        snprintf(dir, sizeof(dir), "%s/build/winpaths-settings", root);
        snprintf(source, sizeof(source), "%s/config.ini", dir);
        snprintf(dest, sizeof(dest), "%s/config-2.0.ini", dir);
        snprintf(pattern, sizeof(pattern), "%s/config*", dir);
        CHECK(mkdir(dir, 0700) == 0);
        f = fopen(source, "wb"); CHECK(f != NULL); if (f) { fputs("[audio]\nvolume=60\n", f); fclose(f); }
        race_rival = "[audio]\nvolume=33\n";
        CHECK(pc_settings_import(source, dest, err, sizeof(err)) == 0);
        CHECK(race_calls == 1);
        CHECK(file_is(dest, "[audio]\nvolume=33\n") && file_is(source, "[audio]\nvolume=60\n"));
        CHECK(unlink(dest) == 0);
        race_rival = NULL;
        CHECK(pc_settings_import(source, dest, err, sizeof(err)) == 1);
        CHECK(race_calls == 2);
        CHECK(file_is(dest, "[audio]\nvolume=60\n") && file_is(source, "[audio]\nvolume=60\n"));
        h = FindFirstFileA(pattern, &found);
        if (h != INVALID_HANDLE_VALUE) { do files++; while (FindNextFileA(h, &found)); FindClose(h); }
        CHECK(files == 2); /* no temporary file is left */
        unlink(source); unlink(dest);
        CHECK(_rmdir(dir) == 0);
    }
    old_paths(root);
    hidden_parents(root);
    first_save(root);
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
    printf("pc-winpaths: %s (%d checks; concurrent pwrite, cursor, identity, replacement, UTF-8 names, settings copy, 1.0.1 settings, first save, junction, unreadable parents)\n", failures ? "FAIL" : "PASS", checks);
    return failures != 0;
}
