/* Private entry points of the linked kit. Like vk_device.c this table belongs to
 * the renderer thread. Resolve the entire table before allowing any call. */
#ifdef MML_FSR
#include "ffx_loader.h"
#include <stdlib.h>

#define FFX_CALLS(X) \
    X(vkAllocateMemory) X(vkCreateBuffer) X(vkCreateImage) X(vkDestroyBuffer) X(vkDestroyImage) \
    X(vkEnumerateDeviceExtensionProperties) X(vkGetBufferMemoryRequirements) X(vkGetDeviceProcAddr) \
    X(vkGetImageMemoryRequirements) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceMemoryProperties) \
    X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceProperties2)

#define FIELD(name) PFN_##name name;
struct Binding {
    struct Binding *next;
    VkInstance owner;
    FFX_CALLS(FIELD)
};
static struct Binding *active;
#define table (*active)
#undef FIELD

void ffx_loader_open(VkInstance instance, PFN_vkGetInstanceProcAddr resolve) {
    struct Binding entry = {0}, *binding;
    if (!instance || !resolve) {
        return;
    }
#define FIND(name) entry.name = (PFN_##name)resolve(instance, #name); if (!entry.name) return;
    FFX_CALLS(FIND)
#undef FIND
    binding = malloc(sizeof(*binding));
    if (!binding) return;
    entry.owner = instance;
    entry.next = active;
    *binding = entry;
    active = binding;
}

static void (*on_close)(VkInstance);

void ffx_loader_on_close(void (*fn)(VkInstance)) {
    on_close = fn;
}

void ffx_loader_close(VkInstance instance) {
    struct Binding **link = &active;
    if (on_close) on_close(instance);
    while (*link) {
        struct Binding *binding = *link;
        if (binding->owner == instance) {
            *link = binding->next;
            free(binding);
            return;
        }
        link = &binding->next;
    }
}

int ffx_loader_select(VkInstance instance) {
    struct Binding **link = &active;
    while (*link) {
        struct Binding *binding = *link;
        if (binding->owner == instance) {
            *link = binding->next;
            binding->next = active;
            active = binding;
            return 1;
        }
        link = &binding->next;
    }
    return 0;
}

int ffx_loader_ready(void) {
    return active != NULL;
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
