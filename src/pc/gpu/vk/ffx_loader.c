/* Private entry points of the linked kit. No system loader import. Like vk_device.c,
 * this table belongs to the renderer thread. Void calls report failure out of band. */
#ifdef MML_FSR
#include "ffx_loader.h"

static VkInstance owner;
static PFN_vkGetInstanceProcAddr lookup;
static VkResult status;

void ffx_loader_open(VkInstance instance, PFN_vkGetInstanceProcAddr resolve) {
    owner = instance;
    lookup = instance ? resolve : NULL;
    status = VK_SUCCESS;
}

void ffx_loader_close(VkInstance instance) {
    if (instance == owner) {
        ffx_loader_open(VK_NULL_HANDLE, NULL);
    }
}

VkResult ffx_loader_error(void) {
    return lookup ? status : VK_ERROR_INITIALIZATION_FAILED;
}

static PFN_vkVoidFunction entry(const char *name) {
    PFN_vkVoidFunction fn = lookup ? lookup(owner, name) : NULL;
    if (!fn) {
        status = VK_ERROR_INITIALIZATION_FAILED;
    }
    return fn;
}

/* Check each definition against the pinned header's calling convention and types. */
#define FORWARD(type, name, params, args, failed) \
    VKAPI_ATTR type VKAPI_CALL mml_ffx_##name params { \
        PFN_##name fn = (PFN_##name)entry(#name); \
        if (!fn) { failed; } \
        return fn args; \
    } \
    _Static_assert(__builtin_types_compatible_p(__typeof__(&mml_ffx_##name), PFN_##name), #name)

#define RESULT(name, params, args) FORWARD(VkResult, name, params, args, return VK_ERROR_INITIALIZATION_FAILED)
#define VOID(name, params, args) FORWARD(void, name, params, args, return)

FORWARD(PFN_vkVoidFunction, vkGetDeviceProcAddr, (VkDevice d, const char *name), (d, name), return NULL);
RESULT(vkEnumerateDeviceExtensionProperties,
       (VkPhysicalDevice d, const char *layer, uint32_t *count, VkExtensionProperties *out), (d, layer, count, out));
RESULT(vkAllocateMemory, (VkDevice d, const VkMemoryAllocateInfo *info, const VkAllocationCallbacks *a, VkDeviceMemory *out),
       (d, info, a, out));
RESULT(vkCreateBuffer, (VkDevice d, const VkBufferCreateInfo *info, const VkAllocationCallbacks *a, VkBuffer *out),
       (d, info, a, out));
RESULT(vkCreateImage, (VkDevice d, const VkImageCreateInfo *info, const VkAllocationCallbacks *a, VkImage *out),
       (d, info, a, out));
VOID(vkDestroyBuffer, (VkDevice d, VkBuffer b, const VkAllocationCallbacks *a), (d, b, a));
VOID(vkDestroyImage, (VkDevice d, VkImage i, const VkAllocationCallbacks *a), (d, i, a));
VOID(vkGetBufferMemoryRequirements, (VkDevice d, VkBuffer b, VkMemoryRequirements *out), (d, b, out));
VOID(vkGetImageMemoryRequirements, (VkDevice d, VkImage i, VkMemoryRequirements *out), (d, i, out));
VOID(vkGetPhysicalDeviceFeatures2, (VkPhysicalDevice d, VkPhysicalDeviceFeatures2 *out), (d, out));
VOID(vkGetPhysicalDeviceMemoryProperties, (VkPhysicalDevice d, VkPhysicalDeviceMemoryProperties *out), (d, out));
VOID(vkGetPhysicalDeviceProperties, (VkPhysicalDevice d, VkPhysicalDeviceProperties *out), (d, out));
VOID(vkGetPhysicalDeviceProperties2, (VkPhysicalDevice d, VkPhysicalDeviceProperties2 *out), (d, out));

int ffx_loader_ready(void) {
    return lookup && status == VK_SUCCESS;
}
#endif
