/* Native Windows host tests. Invented images only; no game headers/data. */
#undef EnterCriticalSection
#undef ExitCriticalSection
#include <windows.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "card_host.h"
#include "card20.h"
#include "pc_card.h"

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
static void reset(void) { pc_cardhost_set_step_hook(NULL); pc_cardhost_set_point_hook(NULL); pc_cardhost_close_all(); pc_card_reset(); }
static int open_card(const char *p, int scratch) { return pc_cardhost_open(0, p, scratch, error_text, sizeof(error_text)); }
static void die_step(int n) { if (n == kill_step) TerminateProcess(GetCurrentProcess(), 77); }
static void raise_point(const char *p) { if (!strcmp(p, signal_point)) { pc_cardhost_set_point_hook(NULL); raise(SIGTERM); } }
static int child(const char mode[], int step) {
    reset();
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
    CHECK(system("cmd /c mklink /J junction \"%CD%\" >nul") == 0);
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
    CHECK(strstr(error_text, "lock is unsafe or card is already in use") != NULL);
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
    /* OpenSSH need not provide a console; create our own when necessary. */
    int allocated_console = AllocConsole() != 0;
    const char *console_modes[] = {"console-break", "console-ignore", "console-record", "console-record-late"};
    for (unsigned i = 0; i < sizeof(console_modes)/sizeof(*console_modes); i++) {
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
    CHECK(SetCurrentDirectoryA(original)); RemoveDirectoryA("build/win-cardtest");
    fprintf(stdout, "win-cardhost: %d checks, %d failures (native files, locking, crash boundaries, retry, scratch, deferred SIGTERM)\n", checks, failures);
    *count += checks; *failed += failures;
}
int main(int argc, char *argv[]) {
    if (argc == 4 && !strcmp(argv[1], "--win-host-child")) return child(argv[2], atoi(argv[3]));
    return pc_cardtest_main(argc, argv);
}
