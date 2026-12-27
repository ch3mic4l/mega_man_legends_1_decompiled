/* Test tool: starts a program the way a console starts an installed app (docs/pc-windows.md, "An app's own folder").
 *   pc_applaunch.exe [--children] [--kill MS] EXE QDIR ARGS...
 * EXE runs in an app container: a token made here for this one process, nothing is installed or registered. It sees a drive Q: that only it
 * (and its children) sees and that leads to QDIR, so a real name never begins with the drive of the path. The folders above the one that was
 * opened to app containers answer "access denied" by themselves. Child processes are forbidden, as on the console, without --children (the
 * card suite starts itself; each child gets the drive before its first instruction). The program gets a desktop of its own that nobody sees:
 * the one of a service is closed to app containers, and user32.dll does not load without one. --kill ends the program from outside MS milliseconds
 * after it has reported a completed save (it sets the event whose handle MML_APP_SAVED names): exit code 126. No report in a minute: 124.
 * The exit code is the program's; 120 to 125 are this tool's own. */
#include <windows.h>
#include <sddl.h>
#include <stdio.h>
#include <wchar.h>
#include <winternl.h>

#ifndef PROC_THREAD_ATTRIBUTE_CHILD_PROCESS_POLICY
#define PROC_THREAD_ATTRIBUTE_CHILD_PROCESS_POLICY 0x2000e
#endif
#define LIMIT_MS 480000
typedef LONG NTAPI LowBox(PHANDLE, HANDLE, ACCESS_MASK, OBJECT_ATTRIBUTES *, PSID, ULONG, PSID_AND_ATTRIBUTES, ULONG, HANDLE *);
typedef LONG NTAPI MakeDir(PHANDLE, ACCESS_MASK, OBJECT_ATTRIBUTES *);
typedef LONG NTAPI MakeLink(PHANDLE, ACCESS_MASK, OBJECT_ATTRIBUTES *, PUNICODE_STRING);
typedef LONG NTAPI SetProcess(HANDLE, int, PVOID, ULONG);
typedef void NTAPI InitString(PUNICODE_STRING, PCWSTR);
typedef HRESULT WINAPI NameToSid(PCWSTR, PSID *);

static void *nt(const char *name) { return (void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), name); }
static int fail(const char *what, DWORD code, int rc) {
    printf("pc-applaunch: %s failed (%#lx)\n", what, code);
    return rc;
}

/* everybody, every app container and low integrity may use what is made here for the program */
static PSECURITY_DESCRIPTOR open_to_apps(void) {
    PSECURITY_DESCRIPTOR sd;
    return ConvertStringSecurityDescriptorToSecurityDescriptorW(L"D:(A;;GA;;;WD)(A;;GA;;;AC)S:(ML;;NW;;;LW)", SDDL_REVISION_1, &sd, NULL) ? sd : NULL;
}

/* a window station and a desktop for the program; both end with this tool */
static int give_desktop(wchar_t *name, size_t size) {
    SECURITY_ATTRIBUTES a = {sizeof(a), open_to_apps(), FALSE};
    wchar_t station[40];
    HWINSTA ws;

    _snwprintf(station, 40, L"mmlapp%lu", GetCurrentProcessId());
    _snwprintf(name, size, L"%ls\\app", station);
    ws = a.lpSecurityDescriptor ? CreateWindowStationW(station, 0, MAXIMUM_ALLOWED, &a) : NULL;
    if (!ws || !SetProcessWindowStation(ws) || !CreateDesktopW(L"app", NULL, NULL, 0, GENERIC_ALL, &a))
        return fail("window station and desktop", GetLastError(), 121);
    return 0;
}

static HANDLE drives; /* the program's own device directory */
static int set_drives(HANDLE process) {
    LONG st = ((SetProcess *)nt("NtSetInformationProcess"))(process, 23 /* ProcessDeviceMap */, &drives, sizeof(drives));
    return st < 0 ? fail("ProcessDeviceMap", (DWORD)st, 121) : 0;
}

/* a device directory with the one link Q: */
static int make_drives(const wchar_t *folder) {
    PSECURITY_DESCRIPTOR sd = open_to_apps();
    UNICODE_STRING name, target;
    OBJECT_ATTRIBUTES a;
    HANDLE link; /* open until this tool ends */
    wchar_t full[MAX_PATH * 2];
    LONG st;

    if (!sd) return fail("security descriptor", GetLastError(), 121);
    InitializeObjectAttributes(&a, NULL, OBJ_CASE_INSENSITIVE, NULL, sd);
    st = ((MakeDir *)nt("NtCreateDirectoryObject"))(&drives, 0xF000F, &a);
    if (st < 0) return fail("NtCreateDirectoryObject", (DWORD)st, 121);
    _snwprintf(full, MAX_PATH * 2, L"\\GLOBAL??\\%ls", folder);
    ((InitString *)nt("RtlInitUnicodeString"))(&name, L"Q:");
    ((InitString *)nt("RtlInitUnicodeString"))(&target, full);
    InitializeObjectAttributes(&a, &name, OBJ_CASE_INSENSITIVE, drives, sd);
    st = ((MakeLink *)nt("NtCreateSymbolicLinkObject"))(&link, 0xF0001, &a, &target);
    return st < 0 ? fail("NtCreateSymbolicLinkObject", (DWORD)st, 121) : 0;
}

/* A child does not inherit the drive and may not set it itself. As its debugger this tool hears of each child before that runs.
 * Ends when the program `first` has ended; WAIT_TIMEOUT after `limit` ms. */
static DWORD follow_children(DWORD first, DWORD limit) {
    ULONGLONG end = GetTickCount64() + limit;
    DEBUG_EVENT e;
    for (;;) {
        ULONGLONG now = GetTickCount64();
        DWORD answer = DBG_CONTINUE;
        if (now >= end || !WaitForDebugEvent(&e, (DWORD)(end - now))) return WAIT_TIMEOUT;
        if (e.dwDebugEventCode == CREATE_PROCESS_DEBUG_EVENT) {
            if (e.u.CreateProcessInfo.hFile) CloseHandle(e.u.CreateProcessInfo.hFile);
            if (e.dwProcessId != first && set_drives(e.u.CreateProcessInfo.hProcess)) TerminateProcess(e.u.CreateProcessInfo.hProcess, 121);
        } else if (e.dwDebugEventCode == LOAD_DLL_DEBUG_EVENT) {
            if (e.u.LoadDll.hFile) CloseHandle(e.u.LoadDll.hFile);
        } else if (e.dwDebugEventCode == EXCEPTION_DEBUG_EVENT && e.u.Exception.ExceptionRecord.ExceptionCode != EXCEPTION_BREAKPOINT) {
            answer = DBG_EXCEPTION_NOT_HANDLED; /* the program's own business */
        }
        ContinueDebugEvent(e.dwProcessId, e.dwThreadId, answer);
        if (e.dwDebugEventCode == EXIT_PROCESS_DEBUG_EVENT && e.dwProcessId == first) return WAIT_OBJECT_0;
    }
}

int wmain(int argc, wchar_t **argv) {
    STARTUPINFOEXW si = {0};
    PROCESS_INFORMATION pi = {0};
    OBJECT_ATTRIBUTES none;
    SIZE_T room = 0;
    PSID sid;
    HANDLE own, box, saved = NULL;
    HMODULE userenv = LoadLibraryW(L"userenv.dll"); /* looked up: the build's programs import only what win_check.sh lists */
    NameToSid *name_to_sid = userenv ? (NameToSid *)(void *)GetProcAddress(userenv, "DeriveAppContainerSidFromAppContainerName") : NULL;
    DWORD policy = 1, code = 124, kill = 0, wait;
    wchar_t command[4000], desktop[60], folder[MAX_PATH], exe[MAX_PATH];
    int i = 1, children = 0, rc;
    LONG st;

    for (; i < argc && wcsncmp(argv[i], L"--", 2) == 0; i++) {
        if (wcscmp(argv[i], L"--children") == 0) children = 1;
        else if (wcscmp(argv[i], L"--kill") == 0 && i + 1 < argc && _wtoi(argv[i + 1]) > 0) kill = (DWORD)_wtoi(argv[++i]);
        else return fail("arguments", (DWORD)i, 120);
    }
    if (argc - i < 2 || !GetFullPathNameW(argv[i], MAX_PATH, exe, NULL) || !GetFullPathNameW(argv[i + 1], MAX_PATH, folder, NULL))
        return fail("arguments", (DWORD)argc, 120);
    _snwprintf(command, 4000, L"\"%ls\"", exe);
    for (i += 2; i < argc; i++) {
        if (wcslen(command) + wcslen(argv[i]) + 4 > 4000) return fail("arguments", (DWORD)i, 120);
        wcscat(command, L" \"");
        wcscat(command, argv[i]);
        wcscat(command, L"\"");
    }
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    if (!name_to_sid || FAILED(name_to_sid(L"mml.app.trial", &sid))) return fail("container name", 0, 122);
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ALL_ACCESS, &own)) return fail("OpenProcessToken", GetLastError(), 122);
    InitializeObjectAttributes(&none, NULL, 0, NULL, NULL);
    st = ((LowBox *)nt("NtCreateLowBoxToken"))(&box, own, TOKEN_ALL_ACCESS, &none, sid, 0, NULL, 0, NULL);
    if (st < 0) return fail("NtCreateLowBoxToken", (DWORD)st, 122);
    if ((rc = give_desktop(desktop, 60)) != 0 || (rc = make_drives(folder)) != 0) return rc;
    si.StartupInfo.cb = sizeof(si);
    si.StartupInfo.lpDesktop = desktop;
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.StartupInfo.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    si.StartupInfo.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    SetHandleInformation(si.StartupInfo.hStdOutput, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    SetHandleInformation(si.StartupInfo.hStdError, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    if (kill) {
        SECURITY_ATTRIBUTES inherit = {sizeof(inherit), NULL, TRUE};
        wchar_t number[24];
        saved = CreateEventW(&inherit, TRUE, FALSE, NULL);
        _snwprintf(number, 24, L"%llu", (unsigned long long)(ULONG_PTR)saved);
        if (!saved || !SetEnvironmentVariableW(L"MML_APP_SAVED", number)) return fail("event", GetLastError(), 123);
    }
    InitializeProcThreadAttributeList(NULL, 1, 0, &room);
    si.lpAttributeList = HeapAlloc(GetProcessHeap(), 0, room);
    if (!si.lpAttributeList || !InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &room) ||
        (!children && !UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_CHILD_PROCESS_POLICY, &policy, sizeof(policy), NULL, NULL)))
        return fail("process attributes", GetLastError(), 123);
    if (!CreateProcessAsUserW(box, exe, command, NULL, NULL, TRUE, CREATE_SUSPENDED | EXTENDED_STARTUPINFO_PRESENT | (children ? DEBUG_PROCESS : 0), NULL, NULL, &si.StartupInfo, &pi))
        return fail("CreateProcessAsUser", GetLastError(), 123);
    rc = set_drives(pi.hProcess);
    if (rc != 0) {
        TerminateProcess(pi.hProcess, 125);
        return rc;
    }
    ResumeThread(pi.hThread);
    if (kill) {
        HANDLE both[2] = {pi.hProcess, saved};
        wait = WaitForMultipleObjects(2, both, FALSE, 60000);
        if (wait != WAIT_OBJECT_0 && wait != WAIT_OBJECT_0 + 1) {
            TerminateProcess(pi.hProcess, 124);
            WaitForSingleObject(pi.hProcess, 10000);
            printf("pc-applaunch: no completed save to interrupt after\n");
            return 124;
        }
    }
    wait = kill ? kill : LIMIT_MS;
    wait = children ? follow_children(pi.dwProcessId, wait) : WaitForSingleObject(pi.hProcess, wait);
    if (wait != WAIT_OBJECT_0) {
        TerminateProcess(pi.hProcess, kill ? 126 : 124);
        if (!children) WaitForSingleObject(pi.hProcess, 10000);
        printf("pc-applaunch: ended from outside%s\n", kill ? " after a completed save" : "");
    }
    if (children && wait != WAIT_OBJECT_0) return 124; /* a debugged process ends with its debugger */
    if (!GetExitCodeProcess(pi.hProcess, &code)) return fail("GetExitCodeProcess", GetLastError(), 124);
    if (code != 0) printf("pc-applaunch: exit code %lu (%#lx)\n", code, code);
    return (int)code;
}
