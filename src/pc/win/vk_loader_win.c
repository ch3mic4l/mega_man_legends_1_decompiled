/* The Windows side of the Vulkan loader lookup (src/pc/gpu/vk/vk_device.c): opens the system's vulkan-1.dll at run time and
 * returns its one exported entry point, vkGetInstanceProcAddr, as a plain function pointer (NULL: no loader on this machine).
 * It lives here because windows.h belongs in src/pc/win; it needs no Vulkan header. The library stays loaded for the life of
 * the program. */
#include <windows.h>

void (*pc_win_vk_loader_entry(void))(void);
void pc_win_vk_no_dialogs(void);

void (*pc_win_vk_loader_entry(void))(void) {
    HMODULE lib = LoadLibraryA("vulkan-1.dll");

    if (lib == NULL) {
        return NULL;
    }
    /* a function pointer of one type read as another: the documented way to take an entry point from a DLL */
    return (void (*)(void))GetProcAddress(lib, "vkGetInstanceProcAddr");
}

/* A damaged vulkan-1.dll (or a driver it opens) is an error to report and go on from: without this Windows may stop the start
 * with a message box of its own. For the calling thread, which makes the window and starts Vulkan (video_vk.c), from now on. */
void pc_win_vk_no_dialogs(void) {
    DWORD mode = GetThreadErrorMode();

    SetThreadErrorMode(mode | SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, NULL);
}
