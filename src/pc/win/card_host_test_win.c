/* Native Windows host tests. Invented images only; no game headers/data. */
#undef EnterCriticalSection
#undef ExitCriticalSection
#include "paths_win.c" /* itself: the tests set app_container */
#include <windows.h>
#include <winioctl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "card_host.h"
#include "card_look.h"
#include "card20.h"
#include "pc_card.h"
#include "../game/user_config.h"
#include "../game/user_paths.h"

int pc_cardtest_main(int argc, char **argv);
int32_t format(const char *dev);
static int checks, failures, kill_step;
static const char *signal_point;
static volatile sig_atomic_t recorded_break;
/* Returning keeps the child alive: only the card console handler may save/exit. */
static void record_break(int sig) { recorded_break = sig; }
static char error_text[1024], exe[MAX_PATH];
static uint8_t blank[MCD_SIZE], changed[MCD_SIZE], readback[MCD_SIZE];
#define CHECK(x) do { checks++; if (!(x)) { failures++; fprintf(stderr, "win-cardhost: FAIL line %d: %s (%s)\n", __LINE__, #x, error_text); } } while (0)
/* The cards of the single starts (--app-start), byte by byte from the card's layout (docs/pc-card.md) and the 2.0 record's (card20.h): no call into
 * the code that makes or writes a card, so a fault there, or one changed byte anywhere in a card, shows. */
static uint8_t payload(unsigned i) { return (uint8_t)(i * 7 + (i >> 8) + 3); }
static void put32(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i)); }
static void expected_frame(uint8_t *f) { f[127] = 0; for (int i = 0; i < 127; i++) f[127] ^= f[i]; }
static void expected_save(uint8_t *block) { /* the saved game that is put on the card: a pattern, 90 passes played */
    for (unsigned i = 0; i < 8192; i++) block[i] = payload(i);
    put32(block + 0x180, 90);
}
static void expected_card(uint8_t *c, int listed, int data) {
    memset(c, 0, 131072);
    c[0] = 'M'; c[1] = 'C'; expected_frame(c);
    memcpy(c + 63 * 128, c, 128);
    for (int k = 1; k <= 35; k++) {
        uint8_t *f = c + k * 128;
        if (k <= 15) f[0] = 0xA0; else memset(f, 0xFF, 4);
        f[8] = f[9] = 0xFF;
        if (listed && k == 1) { f[0] = 0x51; f[5] = 0x20; memcpy(f + 10, "BASLUS-00603-DASH03", 19); }
        expected_frame(f);
    }
    if (data) {
        uint8_t *b = c + 8192, *r = b + 0x1F00;
        uint32_t sum = 2166136261u;
        expected_save(b);
        memcpy(r, "MMLX", 4); put32(r + 4, 1); put32(r + 8, 1); put32(r + 12, 3000); put32(r + 16, 0);
        memcpy(r + 20, r - 16, 16);
        for (unsigned i = 0; i < 0x1F00 + 36; i++) sum = (sum ^ b[i]) * 16777619u;
        put32(r + 36, sum);
    }
}
static int exists(const char *p) { return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES; }
static int write_img(const char *p, const uint8_t *b) {
    HANDLE f = CreateFileA(p, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    DWORD n = 0;
    if (f == INVALID_HANDLE_VALUE) return -1;
    int ok = WriteFile(f, b, MCD_SIZE, &n, NULL) && n == MCD_SIZE && FlushFileBuffers(f);
    CloseHandle(f); return ok ? 0 : -1;
}
static int is_img(const char *p, const uint8_t *b) {
    HANDLE f = CreateFileA(p, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    DWORD n = 0;
    if (f == INVALID_HANDLE_VALUE) return 0;
    int ok = GetFileSize(f, NULL) == MCD_SIZE && ReadFile(f, readback, MCD_SIZE, &n, NULL) && n == MCD_SIZE;
    CloseHandle(f); return ok && !memcmp(readback, b, MCD_SIZE);
}
static int write_part(const char *p, const uint8_t *b, DWORD size) {
    HANDLE f = CreateFileA(p, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    DWORD n = 0;
    int ok = f != INVALID_HANDLE_VALUE && WriteFile(f, b, size, &n, NULL) && n == size;
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    return ok ? 0 : -1;
}
static int is_part(const char *p, const uint8_t *b, DWORD size) {
    static uint8_t got[MCD_SIZE + 1];
    HANDLE f = CreateFileA(p, GENERIC_READ, 7, NULL, OPEN_EXISTING, 0, NULL);
    DWORD n = 0;
    int ok = f != INVALID_HANDLE_VALUE && ReadFile(f, got, sizeof(got), &n, NULL) && n == size && !memcmp(got, b, size);
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    return ok;
}
static void reset(void) { pc_cardhost_set_step_hook(NULL); pc_cardhost_set_point_hook(NULL); pc_cardhost_close_all(); pc_card_reset(); }
static int open_card(const char *p, int scratch) { return pc_cardhost_open(0, p, scratch, error_text, sizeof(error_text)); }
static void die_step(int n) { if (n == kill_step) TerminateProcess(GetCurrentProcess(), 77); }
static void raise_point(const char *p) { if (!strcmp(p, signal_point)) { pc_cardhost_set_point_hook(NULL); raise(SIGTERM); } }
/* A junction written directly: "cmd /c mklink" needs a child process, which an app may not start. */
static int reparse(const char *path, const void *data, DWORD size) {
    DWORD n;
    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS, NULL);
    int ok = h != INVALID_HANDLE_VALUE && DeviceIoControl(h, FSCTL_SET_REPARSE_POINT, (void *)data, size, NULL, 0, &n, NULL);
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    return ok ? 0 : -1;
}
static int make_junction(const char *target, const char *path) {
    struct { DWORD tag; WORD size, reserved, sub, sub_size, print, print_size; WCHAR text[MAX_PATH * 2 + 8]; } b = {0};
    WCHAR full[MAX_PATH], name[MAX_PATH];
    if (!MultiByteToWideChar(CP_ACP, 0, target, -1, name, MAX_PATH) || !GetFullPathNameW(name, MAX_PATH, full, NULL)) return -1;
    size_t n = wcslen(full);
    wcscpy(b.text, L"\\??\\"); wcscat(b.text, full); wcscpy(b.text + n + 5, full);
    b.tag = IO_REPARSE_TAG_MOUNT_POINT;
    b.sub_size = (WORD)((n + 4) * 2); b.print = (WORD)((n + 5) * 2); b.print_size = (WORD)(n * 2);
    b.size = (WORD)(8 + b.sub_size + 2 + b.print_size + 2);
    if (!CreateDirectoryA(path, NULL)) return -1;
    if (reparse(path, &b, b.size + 8u) == 0) return 0;
    RemoveDirectoryA(path);
    return -1;
}
/* A file that is a link: a tag of our own instead of a symbolic link's, which needs a right that neither an app nor every user has. */
static int make_file_link(const char *path) {
    struct { DWORD tag; WORD size, reserved; GUID id; char data[8]; } b = {0x42, 8, 0, {0x6d6d6c31, 1, 2, {3, 4, 5, 6, 7, 8, 9, 10}}, "link"};
    return write_img(path, changed) == 0 ? reparse(path, &b, 24 + 8) : -1;
}
static const char *in(const char *dir, const char *name) {
    static char text[8][MAX_PATH * 2];
    static int next;
    char *p = text[next++ & 7];
    snprintf(p, sizeof(text[0]), "%s/%s", dir, name);
    return p;
}
static int plan(uint32_t slot, const char *p) { return pc_cardhost_plan(slot, p, 0, error_text, sizeof(error_text)); }
static int commit(void) { return pc_cardhost_commit(error_text, sizeof(error_text)); }

/* Every way to another object than a plain card in a plain folder is refused, and nothing is written there. The same list runs in an ordinary
 * program, below closed folders, and in a real app container. `dir` exists, is empty and is empty again afterwards. */
static DWORD run_child(const char *mode, int step);
static void safety(const char *dir) {
    static const char *const names[] = {"real/card.mcd:s", "real/card.mcd::$DATA", "real:s/card.mcd", "real/NUL", "real/CON.mcd", "real/COM1.mcd",
                                        "real/card.mcd.", "real/link.mcd", "real/folder.mcd", "real/hard.mcd", "real/locked.mcd",
                                        "jump/card.mcd", "up/real/card.mcd", "real/jump.mcd"};
    static const char *const files[] = {"real/card.mcd", "real/card.mcd.lock", "real/link.mcd", "real/twin.mcd", "real/hard.mcd", "real/locked.mcd",
                                        "real/locked.mcd.lock", "real/late.mcd", "real/late.mcd.lock"};
    const char *card = in(dir, "real/card.mcd");
    char keep[MAX_PATH * 2], full[MAX_PATH * 2], device[MAX_PATH * 2 + 8];
    snprintf(keep, sizeof(keep), "%s", card);
    reset();
    CHECK(CreateDirectoryA(in(dir, "real"), NULL) && CreateDirectoryA(in(dir, "real/folder.mcd"), NULL));
    CHECK(write_img(keep, changed) == 0 && make_file_link(in(dir, "real/link.mcd")) == 0 && write_img(in(dir, "real/twin.mcd"), changed) == 0);
    CHECK(CreateHardLinkA(in(dir, "real/hard.mcd"), in(dir, "real/twin.mcd"), NULL));
    CHECK(write_img(in(dir, "real/locked.mcd"), changed) == 0 && make_file_link(in(dir, "real/locked.mcd.lock")) == 0);
    CHECK(make_junction(in(dir, "real"), in(dir, "jump")) == 0 && make_junction(dir, in(dir, "up")) == 0 &&
          make_junction(in(dir, "real"), in(dir, "real/jump.mcd")) == 0);
    CHECK(open_card(keep, 0) == 0); reset(); /* the plain one opens */
    CHECK(pc_cardhost_plan(0, in(dir, "real/twin.mcd"), 1, error_text, sizeof(error_text)) == 0 && /* two names of one file: not in both slots */
          pc_cardhost_plan(1, in(dir, "real/hard.mcd"), 1, error_text, sizeof(error_text)) == -1 && strstr(error_text, "the same file") != NULL); reset();
    for (unsigned i = 0; i < sizeof(names) / sizeof(*names); i++) {
        for (int scratch = 0; scratch < 2; scratch++) {
            /* a read-only copy may come from a file with two names, and takes no lock */
            if (scratch && (!strcmp(names[i], "real/hard.mcd") || !strcmp(names[i], "real/locked.mcd"))) continue;
            int rc = open_card(in(dir, names[i]), scratch);
            if (rc != -1) fprintf(stderr, "win-cardhost: %s opened (scratch %d)\n", names[i], scratch);
            CHECK(rc == -1); reset();
        }
    }
    CHECK(GetFullPathNameA(keep, sizeof(full), full, NULL) != 0);
    snprintf(device, sizeof(device), "\\\\.\\%s", full); CHECK(open_card(device, 0) == -1); reset();
    snprintf(device, sizeof(device), "\\\\?\\%s", full); CHECK(open_card(device, 0) == -1); reset();
    /* another object under the same name between the look and the opening */
    CHECK(plan(0, keep) == 0);
    CHECK(MoveFileA(keep, in(dir, "real/late.mcd")) && write_img(keep, changed) == 0);
    CHECK(commit() == -1 && is_img(keep, changed)); reset();
    CHECK(DeleteFileA(in(dir, "real/late.mcd")));
    CHECK(plan(0, in(dir, "real/late.mcd")) == 0 && write_img(in(dir, "real/late.mcd"), changed) == 0);
    CHECK(commit() == -1 && is_img(in(dir, "real/late.mcd"), changed)); reset();
    /* one lock and one slot for a card; its folder stays while it is open */
    CHECK(plan(0, keep) == 0 && plan(1, in(dir, "REAL/CARD.MCD")) == -1); reset();
    HANDLE other = CreateFileA(in(dir, "real/card.mcd.lock"), GENERIC_READ | GENERIC_WRITE, 7, NULL, OPEN_ALWAYS, 0, NULL);
    OVERLAPPED ov = {0};
    CHECK(other != INVALID_HANDLE_VALUE && LockFileEx(other, LOCKFILE_EXCLUSIVE_LOCK, 0, 1, 0, &ov));
    CHECK(open_card(keep, 0) == -1 && strstr(error_text, "already in use") != NULL); reset();
    CloseHandle(other);
    CHECK(open_card(keep, 0) == 0 && !MoveFileA(in(dir, "real"), in(dir, "moved")));
    pc_cardhost_install();
    CHECK(format("bu00:") == 1 && is_img(keep, blank)); reset();
    CHECK(is_img(in(dir, "real/twin.mcd"), changed));
    CHECK(RemoveDirectoryA(in(dir, "jump")) && RemoveDirectoryA(in(dir, "up")) && RemoveDirectoryA(in(dir, "real/jump.mcd")) &&
          RemoveDirectoryA(in(dir, "real/folder.mcd")));
    for (unsigned i = 0; i < sizeof(files) / sizeof(*files); i++) DeleteFileA(in(dir, files[i]));
    CHECK(RemoveDirectoryA(in(dir, "real"))); /* empty: no file was made beside or below it */
}

/* m7-cardbrowse20afix2: the launcher's look (card_look.h) asks the host's own opening (pc_cardhost_probe_player), so a link on the way
 * to a card, or as the card, is refused at the field as pc_cardhost_plan_player refuses it at the start, and a link that leads nowhere
 * is not called "no file yet". One row: the look's kind and words, the host's verdict, and that neither made a file. Real objects:
 * junctions (also one whose folder is gone) and a file with a tag of our own; a symbolic link to no file where this account may make one. */
static int look_row(const char *what, const char *path, int kind, const char *word, int host_takes) {
    PcCardLook look;
    pc_card_look(path, &look);
    int rc = pc_cardhost_plan_player(0, path, 0, error_text, sizeof(error_text));
    reset();
    /* kind -1: any kind that takes the card; -2: any refusal (which of the look's own reads meets a file link first is the C library's
     * business: the row's line prints the sentence) */
    int ok = (kind == -1 ? !pc_card_look_refused(&look) : kind == -2 ? pc_card_look_refused(&look) : (int)look.kind == kind) && strstr(look.text, word) != NULL && (rc == 0) == host_takes && (rc == 0) == !pc_card_look_refused(&look) &&
             (host_takes || strstr(look.text, "There is no file") == NULL);
    printf("win-cardhost: look, %s: kind %d \"%s\"; the host %s%s\n", what, (int)look.kind, look.text, rc == 0 ? "takes it" : "refuses it: ",
           rc == 0 ? "" : error_text);
    return ok;
}
static int look_gaps;
static void look_links(const char *dir) {
    char keep[MAX_PATH * 2], gone[MAX_PATH * 2];
    snprintf(keep, sizeof(keep), "%s", in(dir, "real/card.mcd"));
    snprintf(gone, sizeof(gone), "%s", in(dir, "target"));
    reset();
    CHECK(CreateDirectoryA(in(dir, "real"), NULL) && CreateDirectoryA(gone, NULL) && write_img(keep, changed) == 0);
    CHECK(write_img(in(dir, "real/two.mcd"), changed) == 0 && make_file_link(in(dir, "real/two-2.0.mcd")) == 0 && make_file_link(in(dir, "real/link.mcd")) == 0);
    CHECK(make_junction(in(dir, "real"), in(dir, "jump")) == 0 && make_junction(gone, in(dir, "gone")) == 0 && RemoveDirectoryA(gone));
    CHECK(GetFileAttributesA(gone) == INVALID_FILE_ATTRIBUTES);                           /* the junction "gone" leads nowhere now */
    /* the controls: a plain card in a plain folder, and no file yet in it */
    CHECK(look_row("a plain card", keep, -1, "", 1));
    CHECK(look_row("no file yet", in(dir, "real/new.mcd"), PC_CARD_LOOK_NEW, "There is no file", 1));
    CHECK(look_row("no file yet, in a folder still to be made", in(dir, "real/sub/new.mcd"), PC_CARD_LOOK_NEW, "There is no file", 1));
    /* a folder on the way that is a link: one that leads nowhere (the card's folder, and two above the card), and one that leads to a folder */
    CHECK(look_row("a junction that leads nowhere", in(dir, "gone/card.mcd"), PC_CARD_LOOK_NOT_FILE, "\"gone\" on the way to this card is a link", 0));
    CHECK(look_row("a junction that leads nowhere, higher up", in(dir, "gone/sub/card.mcd"), PC_CARD_LOOK_NOT_FILE, "\"gone\" on the way to this card is a link", 0));
    CHECK(look_row("a junction to the card's folder", in(dir, "jump/card.mcd"), PC_CARD_LOOK_NOT_FILE, "\"jump\" on the way to this card is a link", 0));
    /* the card itself, and the 2.0 card beside a good one, is a link (a tag of our own: see make_file_link) */
    CHECK(look_row("the card is a link", in(dir, "real/link.mcd"), -2, "\"link.mcd\"", 0));
    CHECK(look_row("the 2.0 card is a link", in(dir, "real/two.mcd"), PC_CARD_LOOK_BAD_20, "\"two-2.0.mcd\" beside this", 0));
    /* the card is a symbolic link to no file: only where the account may make one */
    if (CreateSymbolicLinkA(in(dir, "real/nowhere.mcd"), "not there.mcd", 2 /* SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE */)) {
        CHECK(look_row("a symbolic link that leads nowhere", in(dir, "real/nowhere.mcd"), -2, "", 0));
        CHECK(DeleteFileA(in(dir, "real/nowhere.mcd")));
    } else {
        look_gaps++;
        printf("win-cardhost: MJS GAP: this account may not make a symbolic link (Windows error %lu): the card that is a symbolic link to no file was not made\n", GetLastError());
    }
    /* looking made nothing: no 2.0 card, no lock, no folder */
    CHECK(!exists(in(dir, "real/card-2.0.mcd")) && !exists(in(dir, "real/card.mcd.lock")) && !exists(in(dir, "real/new-2.0.mcd")) && !exists(in(dir, "real/sub")));
    CHECK(is_img(keep, changed) && is_img(in(dir, "real/two.mcd"), changed));
    CHECK(RemoveDirectoryA(in(dir, "jump")) && RemoveDirectoryA(in(dir, "gone")));
    CHECK(DeleteFileA(keep) && DeleteFileA(in(dir, "real/two.mcd")) && DeleteFileA(in(dir, "real/two-2.0.mcd")) && DeleteFileA(in(dir, "real/link.mcd")));
    CHECK(RemoveDirectoryA(in(dir, "real")));                                               /* empty */
    printf("win-cardhost: look and links: 8 rows, %d not made (MJS GAP)\n", look_gaps);
}

/* Folders that answer "access denied", made with a rule for everybody; app_container is set by hand. closed/up and the junction closed/alias
 * cannot be looked at; closed/up/app is the app's own folder. closed/up2 is what somebody could turn the alias to. */
static int rule(const char *what, const char *path) {
    char text[MAX_PATH * 2];
    snprintf(text, sizeof(text), "icacls %s %s /L >nul", path, what);
    return system(text);
}
static int turn_alias(const char *target) { /* "closed" is opened for the change: below it even icacls may not look */
    if (rule("/remove:d *S-1-1-0", "closed")) return -1;
    if (GetFileAttributesA("closed/alias") != INVALID_FILE_ATTRIBUTES || GetLastError() == ERROR_ACCESS_DENIED) {
        if (rule("/remove:d *S-1-1-0", "closed\\alias") || !RemoveDirectoryA("closed/alias")) return -1;
    }
    return make_junction(target, "closed/alias") || rule("/deny *S-1-1-0:(RA)", "closed\\alias") || rule("/deny *S-1-1-0:(RD)", "closed") ? -1 : 0;
}
/* At step `turn_at` of a save (-1: before its first look at any file) the way to the card leads to another folder. */
static int turn_at, turned;
static void turn_now(void) { turned = turn_alias("closed/up2") == 0 ? 1 : -1; }
static void turn_step(int n) { if (n == turn_at) turn_now(); }
static void turn_point(const char *p) { if (turn_at == -1 && !turned && !strcmp(p, "polled")) turn_now(); }
static void turned_while_saving(void) {
    static uint8_t theirs[MCD_SIZE], half[MCD_SIZE / 2];
    const char *a = "closed/up/app/card.mcd", *b = "closed/up2/app/card.mcd", *b_tmp = "closed/up2/app/card.mcd.tmp";
    memcpy(theirs, changed, MCD_SIZE); theirs[MCD_SIZE - 9] = 0x77;
    memset(half, 0x5A, sizeof(half));
    for (int n = -1; n < PC_CARDHOST_STEPS; n++) {
        int saved = n >= 4; /* the card was replaced before the way changed */
        CHECK(turn_alias("closed/up") == 0);
        CHECK(write_img(a, changed) == 0 && write_part("closed/up/app/card.mcd.tmp", half, 100) == 0); /* an interrupted save in each folder */
        CHECK(write_img(b, theirs) == 0 && write_part(b_tmp, half, sizeof(half)) == 0);
        CHECK(open_card("closed/alias/app/card.mcd", 0) == 0); pc_cardhost_install();
        turn_at = n; turned = 0;
        pc_cardhost_set_step_hook(turn_step); pc_cardhost_set_point_hook(turn_point);
        CHECK(format("bu00:") == 1 && turned == 1);
        pc_cardhost_set_step_hook(NULL); pc_cardhost_set_point_hook(NULL);
        CHECK(pc_cardhost_is_dirty(0) == !saved && pc_cardhost_writes(0) == (uint32_t)saved);
        CHECK(is_img(a, saved ? blank : changed) && !exists("closed/up/app/card.mcd.tmp"));
        CHECK(is_img(b, theirs) && is_part(b_tmp, half, sizeof(half)) && !exists("closed/up2/app/card.mcd.lock"));
        if (!saved) { pc_cardhost_flush(); CHECK(pc_cardhost_is_dirty(0) && is_img(a, changed) && is_img(b, theirs)); } /* still elsewhere */
        CHECK(turn_alias("closed/up") == 0);
        pc_cardhost_flush();
        CHECK(!pc_cardhost_is_dirty(0) && pc_cardhost_writes(0) == 1 && is_img(a, blank) && !exists("closed/up/app/card.mcd.tmp"));
        CHECK(is_img(b, theirs) && is_part(b_tmp, half, sizeof(half))); reset();
    }
    CHECK(DeleteFileA(b_tmp));
}
static void drop_privilege(const char *name) { /* an administrator's "backup" rights look past every rule */
    TOKEN_PRIVILEGES p = {1, {{{0, 0}, 0}}};
    HANDLE t;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES, &t)) return;
    if (LookupPrivilegeValueA(NULL, name, &p.Privileges[0].Luid)) AdjustTokenPrivileges(t, FALSE, &p, 0, NULL, NULL);
    CloseHandle(t);
}
static int closed_to_us(const char *path) { return GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_ACCESS_DENIED; }
static void closed_folders(void) {
    static const char *const dirs[] = {"closed", "closed/up", "closed/up/app", "closed/up2", "closed/up2/app"};
    char text[MAX_PATH];
    for (int i = 0; i < 5; i++) CHECK(CreateDirectoryA(dirs[i], NULL));
    CHECK(write_img("closed/up/loose.mcd", changed) == 0 && write_img("closed/up/app/card.mcd", changed) == 0 && write_img("closed/up2/app/card.mcd", changed) == 0);
    CHECK(turn_alias("closed/up") == 0 && rule("/deny *S-1-1-0:(RA)", "closed\\up") == 0);
    drop_privilege("SeBackupPrivilege"); drop_privilege("SeRestorePrivilege");
    CHECK(closed_to_us("closed/up") && closed_to_us("closed/alias") && !closed_to_us("closed/up/app")); /* the scene is what it should be */
    app_container = 0; /* an ordinary program: refused, as ever */
    CHECK(open_card("closed/up/app/card.mcd", 0) == -1); reset();
    CHECK(open_card("closed/up/app/card.mcd", 1) == -1); reset();
    CHECK(pc_win_set_app_folder("closed/up/app") == -1 && pc_win_app_folder() == NULL);
    app_container = 1;
    CHECK(pc_cardhost_default_path(text, sizeof(text), error_text, sizeof(error_text)) == -1); /* never the cache LOCALAPPDATA names */
    CHECK(pc_win_set_app_folder("closed/up") == -1 && pc_win_set_app_folder("closed/up/app") == 0);
    CHECK(pc_cardhost_default_path(text, sizeof(text), error_text, sizeof(error_text)) == 0 && strstr(text, "/closed/up/app/mml-port/cards/card1.mcd") != NULL);
    CHECK(pc_win_set_app_folder("closed/none") == -1 && pc_win_app_folder() == NULL);
    CHECK(open_card("closed/up/app/card.mcd", 0) == 0); reset();
    CHECK(DeleteFileA("closed/up/app/card.mcd.lock"));
    CHECK(CreateDirectoryA("closed/up/app/safety", NULL));
    safety("closed/up/app/safety");
    CHECK(RemoveDirectoryA("closed/up/app/safety"));
    /* nothing right in a folder nobody could look at, old, new, a copy or a folder to be made */
    for (int scratch = 0; scratch < 2; scratch++) {
        CHECK(open_card("closed/up/loose.mcd", scratch) == -1); reset();
        CHECK(open_card("closed/up/none.mcd", scratch) == -1); reset();
        CHECK(open_card("closed/up/new/none.mcd", scratch) == -1); reset();
    }
    /* one card, two ways to it: not made yet, there, and locked */
    CHECK(plan(0, "closed/up/app/n.mcd") == 0 && plan(1, "closed/alias/app/n.mcd") == -1); reset();
    CHECK(plan(0, "closed/up/app/sub/n.mcd") == 0 && plan(1, "closed/alias/app/SUB/n.mcd") == -1); reset();
    CHECK(plan(0, "closed/up/app/n.mcd") == 0 && plan(1, "closed/alias/app/n.mcd.lock") == -1); reset();
    CHECK(plan(0, "closed/up/app/card.mcd") == 0 && plan(1, "closed/alias/app/card.mcd") == -1); reset();
    CHECK(plan(0, "closed/up/app/card.mcd") == 0 && plan(1, "closed/up2/app/card.mcd") == 0); reset(); /* two cards are two cards */
    CHECK(open_card("closed/up/app/card.mcd", 0) == 0 && run_child("closed-lock", 0) == 0); reset();
    /* the closed folder turns into a way to another place: after the look, and with the card open */
    CHECK(plan(0, "closed/alias/app/card.mcd") == 0 && turn_alias("closed/up2") == 0);
    CHECK(commit() == -1); reset();
    CHECK(!exists("closed/up2/app/card.mcd.lock"));
    CHECK(plan(0, "closed/alias/app/deep/n.mcd") == 0 && turn_alias("closed/up") == 0);
    CHECK(commit() == -1); reset();
    CHECK(!exists("closed/up/app/deep") && !exists("closed/up2/app/deep")); /* nor is the card's folder made there */
    CHECK(is_img("closed/up/app/card.mcd", changed) && is_img("closed/up2/app/card.mcd", changed));
    CHECK(open_card("closed/alias/app/card.mcd", 0) == 0); pc_cardhost_install();
    CHECK(turn_alias("closed/up2") == 0);
    CHECK(format("bu00:") == 1 && pc_cardhost_is_dirty(0) && is_img("closed/up2/app/card.mcd", changed) && !exists("closed/up2/app/card.mcd.tmp"));
    CHECK(is_img("closed/up/app/card.mcd", changed));
    CHECK(turn_alias("closed/up") == 0);
    pc_cardhost_flush();
    CHECK(!pc_cardhost_is_dirty(0) && is_img("closed/up/app/card.mcd", blank) && is_img("closed/up2/app/card.mcd", changed)); reset();
    turned_while_saving();
    app_container = 0;
    CHECK(rule("/remove:d *S-1-1-0", "closed") == 0 && rule("/remove:d *S-1-1-0", "closed\\up") == 0 && rule("/remove:d *S-1-1-0", "closed\\alias") == 0);
    CHECK(!exists("closed/up/none.mcd") && !exists("closed/up/new") && !exists("closed/up/loose.mcd.lock"));
    CHECK(RemoveDirectoryA("closed/alias") && system("cmd /d /c rmdir /s /q closed") == 0 && !exists("closed"));
}

int pc_user_renderer_available(const char *name) { return name[0] != 0; } /* the real one is in the video code, which this program has not */
/* One start of a program in an app, as the game does it (tools/pc/win/run_remote.py --app): settings and cards in the app's own folder. */
#define SAY(...) do { printf("app-start: " __VA_ARGS__); printf("\n"); fflush(stdout); } while (0)
#define NEED(x) do { if (!(x)) { SAY("%s: FAIL line %d: %s (%s)", mode, __LINE__, #x, error_text); return 20; } } while (0)
static size_t settings(const char *path, char text[16384]) {
    FILE *f = fopen(path, "rb");
    size_t n = f ? fread(text, 1, 16383, f) : 0;
    if (f && fclose(f) != 0) n = 0;
    text[n] = 0;
    return n;
}
/* The settings file is one of the two complete versions, each kept by a start that nobody interrupted ("write"). The scale of it, or 0. */
static int whole_settings(const char *path) {
    static char text[16384], kept[16384];
    size_t n = settings(path, text);
    for (int scale = 1; scale <= 3; scale += 2) {
        size_t m = settings(in(pc_win_app_folder(), scale == 1 ? "settings-1.kept" : "settings-3.kept"), kept);
        if (m > 500 && strstr(kept, scale == 1 ? "\nscale=1" : "\nscale=3") && strstr(kept, "# game.fast_loading=on") && m == n && !memcmp(text, kept, n)) return scale;
    }
    return 0;
}
static int app_start(const char *mode, const char *folder) {
    static uint8_t want[MCD_SIZE], none[MCD_SIZE];
    static PcUserPaths paths;
    static PcUserConfig config;
    char above[MAX_PATH];
    int created, step = 0;
    CardModel *model = pc_card_model();
    snprintf(above, sizeof(above), "%s", folder);
    for (char *p = above; *p; p++) if (*p == '\\') *p = '/';
    *strrchr(above, '/') = 0;
    NEED(pc_win_app_container() == 1 && closed_to_us(above) && closed_to_us("Q:/")); /* the console's conditions, or no verdict */
    mcd_make_fresh(blank); memcpy(changed, blank, MCD_SIZE);
    NEED(mcd_create(changed, "BASLUS-00603-DASH02", 1, &(uint32_t){0}) == MCD_OK);
    expected_save(changed + MCD_BLOCK);
    expected_card(want, 1, 1); expected_card(none, 0, 0);
    NEED(pc_user_paths(&paths, error_text, sizeof(error_text)) == -1); /* not before the front has said where */
    NEED(pc_win_set_app_folder(folder) == 0 && pc_user_paths(&paths, error_text, sizeof(error_text)) == 0);
    NEED(strncmp(paths.config, pc_win_app_folder(), strlen(pc_win_app_folder())) == 0 && strncmp(paths.card1, pc_win_app_folder(), strlen(pc_win_app_folder())) == 0);
    NEED(pc_user_config_load(paths.config, &config, &created, error_text, sizeof(error_text)) == 0);
    if (!strcmp(mode, "settings-loop")) {
        const char *saved = getenv("MML_APP_SAVED"); /* the launcher's event: it ends this program only after a completed save */
        int before = whole_settings(paths.config);
        NEED(saved != NULL && before != 0 && config.scale == before);
        for (int n = 0;; n++) {
            config.scale = 4 - config.scale; /* 1 and 3 in turn: each save changes the file */
            NEED(pc_user_config_save(paths.config, &config, error_text, sizeof(error_text)) == 0);
            if (n == 0) {
                NEED(whole_settings(paths.config) == 4 - before);
                SAY("settings-loop: ok, this start changed scale %d to %d", before, 4 - before);
                NEED(SetEvent((HANDLE)(ULONG_PTR)strtoull(saved, NULL, 10)));
            } else if (n % 100 == 0) SAY("settings-loop: %d saves", n + 1);
        }
    }
    if (!strcmp(mode, "settings-check")) {
        int scale = whole_settings(paths.config);
        NEED(!created && scale != 0 && config.scale == scale);
        SAY("settings-check: ok, the whole version with scale %d", scale);
        return 0;
    }
    if (!strcmp(mode, "write")) {
        NEED(created);
        for (config.scale = 1;; config.scale = 3) {
            char text[16384];
            NEED(pc_user_config_save(paths.config, &config, error_text, sizeof(error_text)) == 0);
            size_t n = settings(paths.config, text);
            NEED(n != 0 && write_part(in(pc_win_app_folder(), config.scale == 1 ? "settings-1.kept" : "settings-3.kept"), (uint8_t *)text, (DWORD)n) == 0);
            if (config.scale == 3) break;
        }
        NEED(whole_settings(paths.config) == 3);
    } else NEED(!created && config.scale == 3);
    if (!strcmp(mode, "in-use")) {
        NEED(pc_cardhost_plan_player(0, paths.card1, 0, error_text, sizeof(error_text)) == -1 && strstr(error_text, "already in use") != NULL);
        const char *real = getenv("MML_APP_REAL"); /* the same folder, with its real drive */
        char other[MAX_PATH];
        NEED(real != NULL);
        snprintf(other, sizeof(other), "%s/mml-pc/card1.mcd", real);
        NEED(pc_cardhost_plan_player(0, other, 0, error_text, sizeof(error_text)) == -1 && strstr(error_text, "already in use") != NULL);
        SAY("in-use: ok, refused by both names");
        return 0;
    }
    NEED(pc_cardhost_plan_player(0, paths.card1, 0, error_text, sizeof(error_text)) == 0);
    if (!strcmp(mode, "two-names")) {
        const char *real = getenv("MML_APP_REAL");
        char other[MAX_PATH];
        NEED(real != NULL);
        snprintf(other, sizeof(other), "%s/mml-pc/card1.mcd", real);
        NEED(pc_cardhost_plan_player(1, other, 0, error_text, sizeof(error_text)) == -1);
        SAY("two-names: ok, %s", error_text);
        reset();
        snprintf(above, sizeof(above), "%s/none.mcd", pc_win_app_folder()); snprintf(other, sizeof(other), "%s/none.mcd", real);
        NEED(plan(0, above) == 0 && plan(1, other) == -1 && strstr(error_text, "overlapping") != NULL);
        return 0;
    }
    NEED(pc_cardhost_plan_player(1, paths.card2, 0, error_text, sizeof(error_text)) == 0 && commit() == 0);
    if (!strcmp(mode, "write")) expected_card(want, 0, 0); /* two new cards */
    if (!strcmp(mode, "empty")) expected_card(want, 0, 1); /* formatted: no save is listed, the data blocks keep what they held */
    NEED(memcmp(pc_cardhost_image(0), want, MCD_SIZE) == 0 && is_img(pc_cardhost_path(0), want)); /* every start: both whole cards, as read and as they lie there */
    NEED(memcmp(pc_cardhost_image(1), none, MCD_SIZE) == 0 && is_img(pc_cardhost_path(1), none));
    pc_cardhost_install();
    if (!strcmp(mode, "write")) {
        NEED(cm_import_save(model, 0, changed, 2, 3, 0) == MCD_OK);
        pc_cardhost_flush();
        expected_card(want, 1, 1);
        NEED(pc_cardhost_writes(0) == 1 && !pc_cardhost_is_dirty(0) && is_img(pc_cardhost_path(0), want));
        SAY("write: ok, settings %s, card %s", paths.config, pc_cardhost_path(0));
    } else if (!strcmp(mode, "read")) {
        NEED(cm_import_save(model, 0, changed, 2, 3, 0) == MCD_E_EXISTS); /* the save of the start before */
        SAY("read: ok, the whole card and the setting are there");
    } else if (!strcmp(mode, "empty")) {
        SAY("empty: ok, the formatted card is whole");
    } else if (!strcmp(mode, "hold")) {
        SAY("hold: ok, the card is open");
        Sleep(12000);
    } else if (sscanf(mode, "cut%d", &step) == 1) {
        kill_step = step;
        pc_cardhost_set_step_hook(die_step);
        format("bu00:");
        return 21;
    } else return 22;
    reset();
    return 0;
}
static int child(const char mode[], int step) {
    reset();
    if (!strcmp(mode, "closed-lock")) {
        app_container = 1; /* another program, the other way to the card its parent holds */
        drop_privilege("SeBackupPrivilege"); drop_privilege("SeRestorePrivilege");
        return open_card("closed/alias/app/card.mcd", 0) == -1 && strstr(error_text, "already in use") ? 0 : 10;
    }
    if (!strcmp(mode, "lock")) return open_card("card.mcd", 0) == -1 ? 0 : 10;
    if (!strcmp(mode, "scratch")) return open_card("card.mcd", 1) == 0 ? 0 : 11;
    if (open_card("card.mcd", 0)) return 12;
    if (!strcmp(mode, "ignore")) signal(SIGTERM, SIG_IGN);
    if (!strcmp(mode, "console-ignore")) signal(SIGINT, SIG_IGN);
    if (!strcmp(mode, "console-record")) signal(SIGBREAK, record_break);
    pc_cardhost_install();
    /* Before-install SIGBREAK initialises the CRT early; this variant retains
     * its lazy registration during install, exposing an incorrectly earlier
     * Win32 finalizer when the CRT consumes the later CTRL_BREAK event. */
    if (!strcmp(mode, "console-record-late")) signal(SIGBREAK, record_break);
    if (!strncmp(mode, "console-", 8)) {
        if (!strcmp(mode, "console-ignore")) raise(SIGINT);
        HANDLE blocker = CreateFileA("card.mcd", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                      NULL, OPEN_EXISTING, 0, NULL);
        if (blocker == INVALID_HANDLE_VALUE || format("bu00:") != 1 || !pc_cardhost_is_dirty(0)) return 15;
        CloseHandle(blocker);
        char name[80]; snprintf(name, sizeof(name), "Local\\MML1CardReady%d", step);
        HANDLE ready = OpenEventA(EVENT_MODIFY_STATE, FALSE, name);
        if (!ready || !SetEvent(ready)) return 16;
        CloseHandle(ready);
        Sleep(INFINITE); /* No card call/flush: only the console handler can save. */
        return 17;
    }
    if (!strcmp(mode, "kill")) { kill_step = step; pc_cardhost_set_step_hook(die_step); }
    if (!strncmp(mode, "signal-", 7)) {
        signal_point = mode + 7; pc_cardhost_set_point_hook(raise_point);
        if (!strcmp(signal_point, "flush")) {
            cm_format(pc_card_model(), "bu00:"); pc_cardhost_flush(); return 14;
        }
    }
    int rc = format("bu00:") == 1 ? 0 : 13;
    if (!strcmp(mode, "ignore")) raise(SIGTERM);
    return rc;
}
static DWORD run_child(const char *mode, int step) {
    char cmd[MAX_PATH + 100]; STARTUPINFOA si = {0}; PROCESS_INFORMATION pi;
    si.cb = sizeof(si); snprintf(cmd, sizeof(cmd), "\"%s\" --win-host-child %s %d", exe, mode, step);
    if (!CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) return 999;
    DWORD rc = 998;
    if (WaitForSingleObject(pi.hProcess, 20000) == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &rc);
    else TerminateProcess(pi.hProcess, 998);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return rc;
}
static void console_child(const char *mode) {
    char cmd[MAX_PATH + 100], name[80]; STARTUPINFOA si = {0}; PROCESS_INFORMATION pi;
    snprintf(name, sizeof(name), "Local\\MML1CardReady%lu", GetCurrentProcessId());
    HANDLE ready = CreateEventA(NULL, TRUE, FALSE, name);
    CHECK(ready != NULL);
    si.cb = sizeof(si);
    snprintf(cmd, sizeof(cmd), "\"%s\" --win-host-child %s %lu", exe, mode, GetCurrentProcessId());
    int started = CreateProcessA(NULL, cmd, NULL, NULL, FALSE, CREATE_NEW_PROCESS_GROUP, NULL, NULL, &si, &pi);
    CHECK(started);
    if (started) {
        DWORD wait = WaitForSingleObject(ready, 10000);
        CHECK(wait == WAIT_OBJECT_0);
        if (wait == WAIT_OBJECT_0) CHECK(GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, pi.dwProcessId));
        wait = WaitForSingleObject(pi.hProcess, 5000);
        DWORD rc = 998;
        CHECK(wait == WAIT_OBJECT_0);
        if (wait == WAIT_OBJECT_0) CHECK(GetExitCodeProcess(pi.hProcess, &rc));
        else { TerminateProcess(pi.hProcess, 998); WaitForSingleObject(pi.hProcess, 5000); }
        CHECK(rc == 128 + CTRL_BREAK_EVENT);
        int saved = is_img("card.mcd", blank);
        CHECK(saved);
        printf("win-cardhost: %s CTRL_BREAK outside card call: exit=%lu saved=%d (5000 ms bound)\n", mode, rc, saved);
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    }
    if (ready) CloseHandle(ready);
}
void card_host_tests(int *count, int *failed) {
    char original[MAX_PATH];
    CHECK(GetCurrentDirectoryA(sizeof(original), original) != 0);
    CHECK(GetModuleFileNameA(NULL, exe, sizeof(exe)) != 0);
    CreateDirectoryA("build", NULL); CreateDirectoryA("build/win-cardtest", NULL);
    CHECK(SetCurrentDirectoryA("build/win-cardtest"));
    reset();
    memset(blank, 0x53, sizeof(blank)); mcd_make_fresh(blank);
    /* Real Win32 paths, a read-only legacy image, and the 1.0 sidecar lock. */
    CHECK(pc_cardhost_plan_player(1, "legacy-2.0.mcd", 0, error_text, sizeof(error_text)) == -1);
    CHECK(strstr(error_text, "legacy-2.0.mcd") != NULL);
    DeleteFileA("legacy-2.0.mcd");
    DeleteFileA("legacy.mcd.lock");
    memcpy(changed, blank, MCD_SIZE);
    uint32_t block = 0;
    CHECK(mcd_create(changed, "BASLUS-00603-DASH02", 1, &block) == MCD_OK);
    changed[block * MCD_BLOCK + 0x180] = 30;
    CHECK(write_img("legacy.mcd", changed) == 0);
    CHECK(SetFileAttributesA("legacy.mcd", FILE_ATTRIBUTE_READONLY));
    HANDLE busy = CreateFileA("legacy.mcd.lock", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    OVERLAPPED import_ov = {0};
    CHECK(LockFileEx(busy, LOCKFILE_EXCLUSIVE_LOCK, 0, 1, 0, &import_ov));
    CHECK(pc_cardhost_plan_player(1, ".\\legacy.mcd", 0, error_text, sizeof(error_text)) == -1);
    CHECK(!exists("legacy-2.0.mcd"));
    CloseHandle(busy);
    DeleteFileA("legacy.mcd.lock");
    CHECK(!pc_cardhost_plan_player(1, ".\\legacy.mcd", 0, error_text, sizeof(error_text)));
    CHECK(!pc_cardhost_commit(error_text, sizeof(error_text)));
    Card20Extra extra;
    const uint8_t *img = pc_cardhost_image(1);
    CHECK(img && card20_read(img + block * MCD_BLOCK, &extra) && extra.flags == CARD20_IMPORTED && extra.milliseconds == 1000);
    CHECK(cm_import_save(pc_card_model(), 1, changed, 2, 3, 0) == MCD_OK);
    CHECK(cm_import_save(pc_card_model(), 1, changed, 2, 3, 0) == MCD_E_EXISTS);
    pc_cardhost_flush();
    CHECK(img && is_img("legacy-2.0.mcd", img));
    reset();
    CHECK(is_img("legacy.mcd", changed) && !exists("legacy.mcd.lock"));
    SetFileAttributesA("legacy.mcd", FILE_ATTRIBUTE_NORMAL);
    DeleteFileA("legacy.mcd");
    DeleteFileA("legacy-2.0.mcd");
    DeleteFileA("legacy-2.0.mcd.lock");
    memcpy(changed, blank, sizeof(blank)); changed[MCD_FRAME + 10] = 0x42;
    /* Plan is read-only, including missing ancestors, even when slot 2 fails. */
    CHECK(pc_cardhost_plan(0, "not-created/sub/card.mcd", 0, error_text, sizeof(error_text)) == 0);
    CHECK(!exists("not-created"));
    CHECK(pc_cardhost_plan(1, "NUL.mcd", 0, error_text, sizeof(error_text)) == -1);
    CHECK(!exists("not-created")); reset();
    const char *bad[] = {"card.mcd.", "card.mcd ", "card.mcd:stream", "//server/card.mcd", "CON", "a~1/card.mcd", "foreign.gme"};
    for (unsigned i = 0; i < sizeof(bad)/sizeof(*bad); i++) { CHECK(open_card(bad[i], 0) == -1); reset(); }
    HANDLE short_file = CreateFileA("short.mcd", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    CHECK(short_file != INVALID_HANDLE_VALUE); CloseHandle(short_file);
    CHECK(open_card("short.mcd", 0) == -1); reset(); DeleteFileA("short.mcd");
    CHECK(write_img("card.mcd", changed) == 0);
    CHECK(SetFileAttributesA("card.mcd", FILE_ATTRIBUTE_READONLY));
    CHECK(open_card("card.mcd", 0) == -1); reset();
    CHECK(open_card("card.mcd", 1) == 0); reset();
    CHECK(SetFileAttributesA("card.mcd", FILE_ATTRIBUTE_NORMAL));
    CHECK(make_junction(".", "junction") == 0);
    CHECK(open_card("junction/card.mcd", 0) == -1); reset();
    CHECK(RemoveDirectoryA("junction"));
    CHECK(pc_cardhost_plan(0, "card.mcd", 0, error_text, sizeof(error_text)) == 0);
    CHECK(pc_cardhost_plan(1, "CARD.MCD", 0, error_text, sizeof(error_text)) == -1); reset();
    CHECK(pc_cardhost_plan(0, "card.mcd", 0, error_text, sizeof(error_text)) == 0);
    CHECK(pc_cardhost_plan(1, "card.mcd.lock", 0, error_text, sizeof(error_text)) == -1); reset();
    CHECK(open_card("card.mcd", 0) == 0); reset();
    CHECK(CreateHardLinkA("alias.lock", "card.mcd.lock", NULL));
    CHECK(open_card("card.mcd", 0) == -1); reset(); DeleteFileA("alias.lock");
    /* A competitor takes the lock between plan and commit: retain its reason. */
    CHECK(pc_cardhost_plan(0, "card.mcd", 0, error_text, sizeof(error_text)) == 0);
    HANDLE race_lock = CreateFileA("card.mcd.lock", GENERIC_READ | GENERIC_WRITE,
                                  FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    OVERLAPPED ov = {0};
    CHECK(race_lock != INVALID_HANDLE_VALUE);
    CHECK(LockFileEx(race_lock, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &ov));
    CHECK(pc_cardhost_commit(error_text, sizeof(error_text)) == -1);
    CHECK(strstr(error_text, "already in use. Close the other copy") != NULL);
    CloseHandle(race_lock); reset();
    CHECK(open_card("card.mcd", 0) == 0); pc_cardhost_install();
    CHECK(run_child("lock", 0) == 0); CHECK(run_child("scratch", 0) == 0);
    /* Pins prevent renaming even an ancestor after planning/commit. */
    CHECK(!MoveFileA("../win-cardtest", "../win-cardtest-moved"));
    CHECK(format("bu00:") == 1); CHECK(pc_cardhost_writes(0) == 1);
    CHECK(is_img("card.mcd", blank)); CHECK(!exists("card.mcd.tmp")); reset();
    CHECK(write_img("card.mcd", changed) == 0);
    CHECK(open_card("card.mcd", 1) == 0); pc_cardhost_install();
    CHECK(format("bu00:") == 1); CHECK(pc_cardhost_discarded(0) == 1);
    CHECK(pc_cardhost_writes(0) == 0); CHECK(is_img("card.mcd", changed)); reset();
    /* Block atomic replacement with an actual Windows no-delete share handle:
     * the old file survives; release it and the dirty generation is retried. */
    CHECK(open_card("card.mcd", 0) == 0); pc_cardhost_install();
    HANDLE blocker = CreateFileA("card.mcd", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(blocker != INVALID_HANDLE_VALUE); CHECK(format("bu00:") == 1);
    CHECK(pc_cardhost_is_dirty(0)); CHECK(is_img("card.mcd", changed));
    CloseHandle(blocker); pc_cardhost_flush();
    CHECK(!pc_cardhost_is_dirty(0)); CHECK(pc_cardhost_writes(0) == 1); CHECK(is_img("card.mcd", blank)); reset();
    /* The temporary name is taken, by a file somebody holds and by a folder: nothing is saved, the card says so, and the retry saves it. */
    for (int n = 0; n < 2; n++) {
        CHECK(write_img("card.mcd", changed) == 0);
        CHECK(open_card("card.mcd", 0) == 0); pc_cardhost_install();
        HANDLE held = n ? NULL : CreateFileA("card.mcd.tmp", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CREATE_ALWAYS, 0, NULL);
        CHECK(n ? CreateDirectoryA("card.mcd.tmp", NULL) : held != INVALID_HANDLE_VALUE);
        CHECK(format("bu00:") == 1 && pc_cardhost_is_dirty(0) && pc_cardhost_writes(0) == 0);
        CHECK(is_img("card.mcd", changed) && exists("card.mcd.tmp"));
        CHECK(n ? RemoveDirectoryA("card.mcd.tmp") : CloseHandle(held));
        pc_cardhost_flush();
        CHECK(!pc_cardhost_is_dirty(0) && pc_cardhost_writes(0) == 1 && is_img("card.mcd", blank) && !exists("card.mcd.tmp")); reset();
    }
    /* Abrupt termination at each publication boundary yields exactly old/new. */
    for (int n = 0; n < PC_CARDHOST_STEPS; n++) {
        CHECK(write_img("card.mcd", changed) == 0);
        CHECK(run_child("kill", n) == 77);
        CHECK(is_img("card.mcd", n < 4 ? changed : blank));
        CHECK(open_card("card.mcd", 0) == 0); reset();
    }
    const char *signals[] = {"signal-call-end", "signal-poll-generation", "signal-polled", "signal-flush"};
    for (unsigned i = 0; i < sizeof(signals)/sizeof(*signals); i++) {
        CHECK(write_img("card.mcd", changed) == 0);
        CHECK(run_child(signals[i], 0) == 128 + SIGTERM); CHECK(is_img("card.mcd", blank));
    }
    CHECK(write_img("card.mcd", changed) == 0);
    CHECK(run_child("ignore", 0) == 0); CHECK(is_img("card.mcd", blank));
    int app = pc_win_app_container();
    if (app) printf("win-cardhost: SKIP CTRL_BREAK: an app has no console\n");
    /* OpenSSH need not provide a console; create our own when necessary. */
    int allocated_console = !app && AllocConsole() != 0;
    const char *console_modes[] = {"console-break", "console-ignore", "console-record", "console-record-late"};
    for (unsigned i = 0; !app && i < sizeof(console_modes)/sizeof(*console_modes); i++) {
        CHECK(write_img("card.mcd", changed) == 0);
        console_child(console_modes[i]);
    }
    if (allocated_console) CHECK(FreeConsole());
    /* A sidecar or image hardlink is refused; a temporary hardlink is unlinked
     * rather than opened/truncated, preserving its independent original. */
    CHECK(CreateHardLinkA("alias.mcd", "card.mcd", NULL));
    CHECK(open_card("alias.mcd", 0) == -1); reset(); DeleteFileA("alias.mcd");
    CHECK(write_img("other.mcd", changed) == 0);
    CHECK(CreateHardLinkA("card.mcd.tmp", "other.mcd", NULL));
    CHECK(open_card("card.mcd", 0) == 0); pc_cardhost_install();
    CHECK(format("bu00:") == 1); CHECK(is_img("other.mcd", changed)); reset();
    CHECK(pc_cardhost_plan_new(0, original, "build/win-cardtest/newdir", "fresh.mcd", error_text, sizeof(error_text)) == 0);
    CHECK(!exists("newdir"));
    CHECK(pc_cardhost_seed_new(0, "other.mcd", error_text, sizeof(error_text)) == 0);
    CHECK(pc_cardhost_commit(error_text, sizeof(error_text)) == 0);
    CHECK(is_img("newdir/fresh.mcd", changed)); reset();
    CHECK(open_card("newdir/fresh.mcd", 0) == 0); reset();
    DeleteFileA("newdir/fresh.mcd"); DeleteFileA("newdir/fresh.mcd.lock"); CHECK(RemoveDirectoryA("newdir"));
    CHECK(pc_cardhost_plan_new(0, original, "build/win-cardtest", "..", error_text, sizeof(error_text)) == -1);
    DeleteFileA("card.mcd"); DeleteFileA("card.mcd.lock"); DeleteFileA("card.mcd.tmp"); DeleteFileA("other.mcd");
    CHECK(CreateDirectoryA("safety", NULL)); safety("safety"); CHECK(RemoveDirectoryA("safety"));
    if (!app) { CHECK(CreateDirectoryA("looklinks", NULL)); look_links("looklinks"); CHECK(RemoveDirectoryA("looklinks")); }
    if (app) {
        CHECK(closed_to_us("Q:/")); /* the list above ran below closed folders */
        CHECK(open_card("C:/Windows/card.mcd", 0) == -1); reset();
    } else closed_folders();
    CHECK(SetCurrentDirectoryA(original)); RemoveDirectoryA("build/win-cardtest");
    fprintf(stdout, "win-cardhost: %d checks, %d failures (native files, locking, crash boundaries, retry, scratch, deferred SIGTERM)\n", checks, failures);
    *count += checks; *failed += failures;
}
int main(int argc, char *argv[]) {
    if (argc == 4 && !strcmp(argv[1], "--win-host-child")) return child(argv[2], atoi(argv[3]));
    if (argc == 4 && !strcmp(argv[1], "--app-start")) return app_start(argv[2], argv[3]);
    if (argc == 3 && !strcmp(argv[1], "--app-suite")) { /* the whole suite in an app's own folder */
        if (pc_win_app_container() != 1 || !SetCurrentDirectoryA(argv[2])) { printf("pc-cardtest: FAIL (no app container, or not its folder)\n"); return 1; }
        argc = 1;
    }
    return pc_cardtest_main(argc, argv);
}
