/* Microsoft CaptureStackBackTrace / SymFromAddr contracts are linked in docs/pc-windows.md.
 * All DbgHelp calls share this lock. No symbol server or external search path is requested. */
#include <windows.h>
#include <dbghelp.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <execinfo.h>

static SRWLOCK symbol_lock = SRWLOCK_INIT;
static int initialized;
static int symbols_ready;

int backtrace(void **frames, int depth) {
    if (frames == NULL || depth <= 0) {
        return 0;
    }
    return (int)CaptureStackBackTrace(1, (ULONG)(depth > 65535 ? 65535 : depth), frames, NULL);
}

int pc_win_backtrace_name(void *frame, char *name, size_t size) {
    union {
        SYMBOL_INFO info;
        unsigned char bytes[sizeof(SYMBOL_INFO) + MAX_SYM_NAME];
    } storage;
    DWORD64 displacement = 0;
    int found = 0;
    HANDLE process = GetCurrentProcess();

    if (name == NULL || size == 0) {
        return 0;
    }
    name[0] = '\0';
    AcquireSRWLockExclusive(&symbol_lock);
    if (!initialized) {
        SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_FAIL_CRITICAL_ERRORS);
        symbols_ready = SymInitialize(process, "", TRUE) != FALSE;
        initialized = 1;
    }
    memset(&storage, 0, sizeof(storage));
    storage.info.SizeOfStruct = sizeof(SYMBOL_INFO);
    storage.info.MaxNameLen = MAX_SYM_NAME;
    if (symbols_ready && SymFromAddr(process, (DWORD64)(uintptr_t)frame, &displacement, &storage.info)) {
        snprintf(name, size, "%s+0x%llx", storage.info.Name, (unsigned long long)displacement);
        found = 1;
    }
    ReleaseSRWLockExclusive(&symbol_lock);
    return found;
}
