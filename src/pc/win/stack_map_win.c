#include "stack_map_win.h"
#include "runtime.h"
#include <windows.h>

size_t pc_win_stack_page(void) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return si.dwPageSize;
}

void *pc_win_stack_map(size_t size, size_t page) {
    DWORD old;
    void *map = VirtualAlloc(NULL, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (map != NULL && !VirtualProtect(map, page, PAGE_NOACCESS, &old)) {
        VirtualFree(map, 0, MEM_RELEASE);
        ps1_fatal("pc_coro_new: cannot protect the guard page");
    }
    return map;
}

void pc_win_stack_unmap(void *map) {
    VirtualFree(map, 0, MEM_RELEASE);
}
