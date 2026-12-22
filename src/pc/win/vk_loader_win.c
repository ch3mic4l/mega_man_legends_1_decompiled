/* The Windows side of the Vulkan loader lookup (src/pc/gpu/vk/vk_device.c): opens the system's vulkan-1.dll at run time and
 * returns its one exported entry point, vkGetInstanceProcAddr, as a plain function pointer (NULL: no loader on this machine).
 * It lives here because windows.h belongs in src/pc/win; it needs no Vulkan header, and nothing links it unless the
 * renderer is compiled in (MML_VK=1). The library stays loaded for the life of the program. */
#include <windows.h>

void (*pc_win_vk_loader_entry(void))(void);

void (*pc_win_vk_loader_entry(void))(void) {
    HMODULE lib = LoadLibraryA("vulkan-1.dll");

    if (lib == NULL) {
        return NULL;
    }
    /* a function pointer of one type read as another: the documented way to take an entry point from a DLL */
    return (void (*)(void))GetProcAddress(lib, "vkGetInstanceProcAddr");
}
