/* Test tool: starts a program the way a console starts an installed app (docs/pc-windows.md, "An app's own folder").
 *   pc_applaunch.exe [--children] [--kill MS] EXE QDIR ARGS...
 * EXE runs in an app container: a token made here for this one process, nothing is installed or registered. It sees a drive Q: that only it
 * (and its children) sees and that leads to QDIR, so a real name never begins with the drive of the path. The folders above the one that was
 * opened to app containers answer "access denied" by themselves. Child processes are forbidden, as on the console, without --children (the
 * card suite starts itself). --kill ends the program from outside after MS milliseconds: exit code 126.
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
static int fail(const char *what, long code, int rc) {
    printf("pc-applaunch: %s failed (%#lx)\n", what, code);
    return rc;
}

/* a device directory of its own for `process`, with the one link Q: */
static int give_drive(HANDLE process, const wchar_t *folder) {
    PSECURITY_DESCRIPTOR sd;
    UNICODE_STRING name, target;
    OBJECT_ATTRIBUTES a;
    HANDLE dir, link; /* open until this tool ends */
    wchar_t full[MAX_PATH * 2];
    LONG st;

    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(L"D:(A;;GA;;;WD)(A;;GA;;;AC)S:(ML;;NW;;;LW)", SDDL_REVISION_1, &sd, NULL))
        return fail("security descriptor", (long)GetLastError(), 121);
    InitializeObjectAttributes(&a, NULL, OBJ_CASE_INSENSITIVE, NULL, sd);
    st = ((MakeDir *)nt("NtCreateDirectoryObject"))(&dir, 0xF000F, &a);
    if (st < 0) return fail("NtCreateDirectoryObject", st, 121);
    _snwprintf(full, MAX_PATH * 2, L"\\GLOBAL??\\%ls", folder);
    ((InitString *)nt("RtlInitUnicodeString"))(&name, L"Q:");
    ((InitString *)nt("RtlInitUnicodeString"))(&target, full);
    InitializeObjectAttributes(&a, &name, OBJ_CASE_INSENSITIVE, dir, sd);
    st = ((MakeLink *)nt("NtCreateSymbolicLinkObject"))(&link, 0xF0001, &a, &target);
    if (st < 0) return fail("NtCreateSymbolicLinkObject", st, 121);
    st = ((SetProcess *)nt("NtSetInformationProcess"))(process, 23 /* ProcessDeviceMap */, &dir, sizeof(dir));
    return st < 0 ? fail("ProcessDeviceMap", st, 121) : 0;
}

int wmain(int argc, wchar_t **argv) {
    STARTUPINFOEXW si = {0};
    PROCESS_INFORMATION pi = {0};
    OBJECT_ATTRIBUTES none;
    SIZE_T room = 0;
    PSID sid;
    HANDLE own, box;
    HMODULE userenv = LoadLibraryW(L"userenv.dll"); /* looked up: the build's programs import only what win_check.sh lists */
    NameToSid *name_to_sid = userenv ? (NameToSid *)(void *)GetProcAddress(userenv, "DeriveAppContainerSidFromAppContainerName") : NULL;
    DWORD policy = 1, code = 124, kill = 0, wait;
    wchar_t command[4000], folder[MAX_PATH], exe[MAX_PATH];
    int i = 1, children = 0, rc;
    LONG st;

    for (; i < argc && wcsncmp(argv[i], L"--", 2) == 0; i++) {
        if (wcscmp(argv[i], L"--children") == 0) children = 1;
        else if (wcscmp(argv[i], L"--kill") == 0 && i + 1 < argc && _wtoi(argv[i + 1]) > 0) kill = (DWORD)_wtoi(argv[++i]);
        else return fail("arguments", i, 120);
    }
    if (argc - i < 2 || !GetFullPathNameW(argv[i], MAX_PATH, exe, NULL) || !GetFullPathNameW(argv[i + 1], MAX_PATH, folder, NULL))
        return fail("arguments", argc, 120);
    _snwprintf(command, 4000, L"\"%ls\"", exe);
    for (i += 2; i < argc; i++) {
        if (wcslen(command) + wcslen(argv[i]) + 4 > 4000) return fail("arguments", i, 120);
        wcscat(command, L" \"");
        wcscat(command, argv[i]);
        wcscat(command, L"\"");
    }
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    if (!name_to_sid || FAILED(name_to_sid(L"mml.app.trial", &sid))) return fail("container name", 0, 122);
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ALL_ACCESS, &own)) return fail("OpenProcessToken", (long)GetLastError(), 122);
    InitializeObjectAttributes(&none, NULL, 0, NULL, NULL);
    st = ((LowBox *)nt("NtCreateLowBoxToken"))(&box, own, TOKEN_ALL_ACCESS, &none, sid, 0, NULL, 0, NULL);
    if (st < 0) return fail("NtCreateLowBoxToken", st, 122);
    si.StartupInfo.cb = sizeof(si);
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.StartupInfo.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    si.StartupInfo.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    SetHandleInformation(si.StartupInfo.hStdOutput, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    SetHandleInformation(si.StartupInfo.hStdError, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    InitializeProcThreadAttributeList(NULL, 1, 0, &room);
    si.lpAttributeList = HeapAlloc(GetProcessHeap(), 0, room);
    if (!si.lpAttributeList || !InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &room) ||
        (!children && !UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_CHILD_PROCESS_POLICY, &policy, sizeof(policy), NULL, NULL)))
        return fail("process attributes", (long)GetLastError(), 123);
    if (!CreateProcessAsUserW(box, exe, command, NULL, NULL, TRUE, CREATE_SUSPENDED | EXTENDED_STARTUPINFO_PRESENT, NULL, NULL, &si.StartupInfo, &pi))
        return fail("CreateProcessAsUser", (long)GetLastError(), 123);
    rc = give_drive(pi.hProcess, folder);
    if (rc != 0) {
        TerminateProcess(pi.hProcess, 125);
        return rc;
    }
    ResumeThread(pi.hThread);
    wait = WaitForSingleObject(pi.hProcess, kill ? kill : LIMIT_MS);
    if (wait != WAIT_OBJECT_0) {
        TerminateProcess(pi.hProcess, kill ? 126 : 124);
        WaitForSingleObject(pi.hProcess, 10000);
        printf("pc-applaunch: ended from outside\n");
    }
    if (!GetExitCodeProcess(pi.hProcess, &code)) return fail("GetExitCodeProcess", (long)GetLastError(), 124);
    if (code != 0) printf("pc-applaunch: exit code %lu (%#lx)\n", code, code);
    return (int)code;
}
