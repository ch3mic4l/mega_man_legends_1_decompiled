/* Private entry points of the linked kit. Like vk_device.c this table belongs to
 * the renderer thread. Resolve the entire table before allowing any call. */
#ifdef MML_FSR
#include "ffx_loader.h"

#define FFX_CALLS(X) \
    X(vkAllocateMemory) X(vkCreateBuffer) X(vkCreateImage) X(vkDestroyBuffer) X(vkDestroyImage) \
    X(vkEnumerateDeviceExtensionProperties) X(vkGetBufferMemoryRequirements) X(vkGetDeviceProcAddr) \
    X(vkGetImageMemoryRequirements) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceMemoryProperties) \
    X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceProperties2)

#define FIELD(name) PFN_##name name;
static struct {
    VkInstance owner;
    FFX_CALLS(FIELD)
} table;
#undef FIELD

void ffx_loader_open(VkInstance instance, PFN_vkGetInstanceProcAddr resolve) {
    table.owner = VK_NULL_HANDLE;
    if (!instance || !resolve) {
        return;
    }
#define FIND(name) table.name = (PFN_##name)resolve(instance, #name); if (!table.name) return;
    FFX_CALLS(FIND)
#undef FIND
    table.owner = instance;
}

void ffx_loader_close(VkInstance instance) {
    if (instance == table.owner) {
        table.owner = VK_NULL_HANDLE;
    }
}

int ffx_loader_ready(void) {
    return table.owner != VK_NULL_HANDLE;
}

/* Void calls report failure out of band. A failed open disables the entire table. */
VkResult ffx_loader_error(void) {
    return ffx_loader_ready() ? VK_SUCCESS : VK_ERROR_INITIALIZATION_FAILED;
}

/* Check each definition against the pinned header's calling convention and types. */
#define FORWARD(type, name, params, args, failed) \
    VKAPI_ATTR type VKAPI_CALL mml_ffx_##name params { \
        if (!ffx_loader_ready() || !table.name) { failed; } \
        return table.name args; \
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
#endif
