/* Test-only CreateProcessW runner: exact executable path, bounded wait and captured stderr.
 * A temporary file avoids pipe-buffer deadlocks while waiting for a deliberately fatal child. */
#include "child_test_win.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <io.h>
#include <fcntl.h>

FILE *pc_test_capture(void) {
    wchar_t path[32768], root[32768];
    DWORD n;
    HANDLE handle;
    int fd;
    FILE *f;
    static unsigned serial;

    n = GetEnvironmentVariableW(L"MML_TMPDIR", root, 32768);
    if (n >= 32768) return NULL;
    if (!n && !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                    PC_REPO_ROOT "/build", -1, root, 32768)) return NULL;
    if (swprintf(path, 32768, L"%ls/child-capture-%lu-%u.tmp", root, GetCurrentProcessId(), serial++) < 0) return NULL;
    handle = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                         NULL, CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (handle == INVALID_HANDLE_VALUE) return NULL;
    fd = _open_osfhandle((intptr_t)handle, _O_RDWR | _O_BINARY);
    if (fd < 0) { CloseHandle(handle); return NULL; }
    f = _fdopen(fd, "w+b");
    if (!f) _close(fd);
    return f;
}

void pc_test_child_init(void) {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
}

int pc_test_child_run(const char *args, unsigned limit_ms, uint32_t *code,
                      char *output, size_t output_size, int *timed_out) {
    wchar_t exe[32768], command[33024], wide_args[256];
    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi = {0};
    HANDLE err = NULL;
    FILE *capture = pc_test_capture();
    DWORD wait, exit_code;
    int ok = 0;
    DWORD n = GetModuleFileNameW(NULL, exe, 32768);

    *timed_out = 0;
    *code = UINT32_MAX;
    if (output_size) output[0] = 0;
    if (!capture || !n || n >= 32768 ||
        !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, args, -1, wide_args, 256)) goto done;
    if (swprintf(command, 33024, L"\"%ls\" %ls", exe, wide_args) < 0) goto done;
    if (!DuplicateHandle(GetCurrentProcess(), (HANDLE)_get_osfhandle(_fileno(capture)),
                         GetCurrentProcess(), &err, 0, TRUE, DUPLICATE_SAME_ACCESS)) goto done;
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = err;
    si.hStdError = err;
    fflush(NULL);
    if (!CreateProcessW(exe, command, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) goto done;
    wait = WaitForSingleObject(pi.hProcess, limit_ms);
    if (wait != WAIT_OBJECT_0) {
        *timed_out = wait == WAIT_TIMEOUT;
        TerminateProcess(pi.hProcess, 124);
        WaitForSingleObject(pi.hProcess, INFINITE);
    } else if (GetExitCodeProcess(pi.hProcess, &exit_code)) {
        *code = exit_code;
        ok = 1;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    if (output_size) {
        size_t count;
        rewind(capture);
        count = fread(output, 1, output_size - 1, capture);
        output[count] = 0;
    }
done:
    if (err) CloseHandle(err);
    if (capture) fclose(capture);
    return ok;
}

static void (*watchdog_callback)(int);
static unsigned watchdog_ms;
static DWORD WINAPI watchdog_thread(LPVOID unused) {
    (void)unused;
    Sleep(watchdog_ms);
    watchdog_callback(0);
    return 0;
}

int pc_test_watchdog(void (*callback)(int), unsigned ms) {
    HANDLE thread;
    watchdog_callback = callback;
    watchdog_ms = ms;
    thread = CreateThread(NULL, 0, watchdog_thread, NULL, 0, NULL);
    if (!thread) return 0;
    CloseHandle(thread);
    return 1;
}
