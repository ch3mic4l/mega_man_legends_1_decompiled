#ifndef PC_FFX_LOADER_H
#define PC_FFX_LOADER_H

#include <vulkan/vulkan.h>

/* Bind only for the lifetime of the owning renderer instance. */
void ffx_loader_open(VkInstance instance, PFN_vkGetInstanceProcAddr resolve);
void ffx_loader_on_close(void (*fn)(VkInstance));
void ffx_loader_close(VkInstance instance);
int ffx_loader_select(VkInstance instance);
int ffx_loader_ready(void);
VkResult ffx_loader_error(void);
void ffx_loader_begin_create(void);
VkResult ffx_loader_enumeration(void);
VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL mml_ffx_vkGetDeviceProcAddr(VkDevice device, const char *name);

#endif
