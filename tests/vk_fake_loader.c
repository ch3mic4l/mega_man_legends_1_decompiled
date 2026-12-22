/* A stand-in for the system's Vulkan loader, for the start's failure paths (tests/test_pc_vkpresent.py, tools/pc/win/vk_failures.ps1):
 * our own code, no driver behind it. Built as `libvulkan.so.1` or `vulkan-1.dll` and put where the program finds it first. The
 * environment's MML_FAKE_VK names the one thing that goes wrong; every other call succeeds and does nothing, so without it the
 * presenter runs, and shows nothing anywhere. With NO_ENTRY defined the library exports no entry point at all. */
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT __attribute__((visibility("default")))
#endif

#define UNSEEN 5u       /* how many times a minimised window says it has no area */

static int mode(const char *name) {
    const char *v = getenv("MML_FAKE_VK");

    return v != NULL && strcmp(v, name) == 0;
}

/* a handle: any value but null */
static uint64_t handle(void) {
    static uint64_t last = 0x1000;

    return ++last;
}

/* The calls that need no answer: 0 is VK_SUCCESS. Called through types with more parameters, which both 64-bit calling
 * conventions allow (the caller cleans up, a result nobody reads is ignored). */
static intptr_t VKAPI_CALL nothing(void) {
    return 0;
}

/* vkCreateX(device, info, allocator, &handle) */
static VkResult VKAPI_CALL create(void *owner, const void *info, const void *alloc, uint64_t *out) {
    (void)owner, (void)info, (void)alloc;
    *out = handle();
    return VK_SUCCESS;
}

static VkResult list_extensions(const char *const *names, uint32_t have, uint32_t *n, VkExtensionProperties *out) {
    uint32_t i;

    if (out == NULL) {
        *n = have;
        return VK_SUCCESS;
    }
    for (i = 0; i < have && i < *n; i++) {
        memset(&out[i], 0, sizeof(out[i]));
        snprintf(out[i].extensionName, sizeof(out[i].extensionName), "%s", names[i]);
    }
    *n = i;
    return i < have ? VK_INCOMPLETE : VK_SUCCESS;
}

static VkResult VKAPI_CALL instance_extensions(const char *layer, uint32_t *n, VkExtensionProperties *out) {
    static const char *const names[] = {"VK_KHR_surface", "VK_EXT_headless_surface", "VK_KHR_win32_surface"};

    (void)layer;
    return list_extensions(names, mode("no-surface-extension") ? 0 : 3, n, out);
}

static VkResult VKAPI_CALL device_extensions(VkPhysicalDevice pd, const char *layer, uint32_t *n, VkExtensionProperties *out) {
    static const char *const names[] = {"VK_KHR_swapchain"};

    (void)pd, (void)layer;
    return list_extensions(names, mode("no-swapchain") ? 0 : 1, n, out);
}

static VkResult VKAPI_CALL create_instance(const VkInstanceCreateInfo *info, const VkAllocationCallbacks *alloc, VkInstance *out) {
    (void)info, (void)alloc;
    if (mode("no-driver")) {
        return VK_ERROR_INCOMPATIBLE_DRIVER;
    }
    *out = (VkInstance)(uintptr_t)handle();
    return VK_SUCCESS;
}

static VkResult VKAPI_CALL create_surface(VkInstance instance, const void *info, const VkAllocationCallbacks *alloc, VkSurfaceKHR *out) {
    (void)instance, (void)info, (void)alloc;
    if (mode("no-surface")) {
        return VK_ERROR_NATIVE_WINDOW_IN_USE_KHR;
    }
    *out = (VkSurfaceKHR)handle();
    return VK_SUCCESS;
}

static VkResult VKAPI_CALL devices(VkInstance instance, uint32_t *n, VkPhysicalDevice *out) {
    (void)instance;
    if (mode("devices-fail")) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    if (mode("no-device")) {
        *n = 0;
        return VK_SUCCESS;
    }
    if (out != NULL && *n != 0) {
        out[0] = (VkPhysicalDevice)(uintptr_t)0x10;
    }
    *n = 1;
    return VK_SUCCESS;
}

static void VKAPI_CALL device_properties(VkPhysicalDevice pd, VkPhysicalDeviceProperties *out) {
    (void)pd;
    memset(out, 0, sizeof(*out));
    out->apiVersion = VK_API_VERSION_1_0;
    snprintf(out->deviceName, sizeof(out->deviceName), "stand-in");
}

static void VKAPI_CALL queue_families(VkPhysicalDevice pd, uint32_t *n, VkQueueFamilyProperties *out) {
    (void)pd;
    if (out != NULL && *n != 0) {
        memset(out, 0, sizeof(*out));
        out->queueCount = 1;
        out->queueFlags = mode("no-graphics") ? VK_QUEUE_COMPUTE_BIT : VK_QUEUE_GRAPHICS_BIT;
    }
    *n = 1;
}

static void VKAPI_CALL memory_properties(VkPhysicalDevice pd, VkPhysicalDeviceMemoryProperties *out) {
    (void)pd;
    memset(out, 0, sizeof(*out));
    out->memoryTypeCount = out->memoryHeapCount = 1;
    out->memoryTypes[0].propertyFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
                                        | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    out->memoryHeaps[0].size = 1u << 30;
}

static void VKAPI_CALL format_properties(VkPhysicalDevice pd, VkFormat format, VkFormatProperties *out) {
    (void)pd, (void)format;
    memset(out, 0, sizeof(*out));
    out->optimalTilingFeatures = mode("no-format") ? 0 : ~(VkFormatFeatureFlags)0;
}

static VkResult VKAPI_CALL surface_support(VkPhysicalDevice pd, uint32_t family, VkSurfaceKHR surface, VkBool32 *out) {
    (void)pd, (void)family, (void)surface;
    *out = !mode("no-present");
    return VK_SUCCESS;
}

static VkResult VKAPI_CALL surface_capabilities(VkPhysicalDevice pd, VkSurfaceKHR surface, VkSurfaceCapabilitiesKHR *out) {
    static uint32_t asked;
    int hidden = mode("minimised") && asked++ < UNSEEN;

    (void)pd, (void)surface;
    memset(out, 0, sizeof(*out));
    out->minImageCount = 2;
    out->currentExtent.width = hidden ? 0 : 320;
    out->currentExtent.height = hidden ? 0 : 240;
    out->minImageExtent = out->maxImageExtent = out->currentExtent;     /* as on Windows */
    out->maxImageArrayLayers = 1;
    out->supportedTransforms = out->currentTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    out->supportedCompositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    out->supportedUsageFlags = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    return mode("surface-lost") ? VK_ERROR_SURFACE_LOST_KHR : VK_SUCCESS;
}

static VkResult VKAPI_CALL surface_formats(VkPhysicalDevice pd, VkSurfaceKHR surface, uint32_t *n, VkSurfaceFormatKHR *out) {
    (void)pd, (void)surface;
    if (out != NULL && *n != 0) {
        out->format = mode("no-window-format") ? VK_FORMAT_B8G8R8A8_SRGB : VK_FORMAT_B8G8R8A8_UNORM;
        out->colorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    }
    *n = 1;
    return VK_SUCCESS;
}

static VkResult VKAPI_CALL present_modes(VkPhysicalDevice pd, VkSurfaceKHR surface, uint32_t *n, VkPresentModeKHR *out) {
    (void)pd, (void)surface;
    if (out != NULL && *n != 0) {
        *out = VK_PRESENT_MODE_FIFO_KHR;
    }
    *n = 1;
    return VK_SUCCESS;
}

static VkResult VKAPI_CALL create_device(VkPhysicalDevice pd, const void *info, const void *alloc, VkDevice *out) {
    (void)pd, (void)info, (void)alloc;
    if (mode("device-fails")) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    *out = (VkDevice)(uintptr_t)handle();
    return VK_SUCCESS;
}

static void VKAPI_CALL get_queue(VkDevice d, uint32_t family, uint32_t index, VkQueue *out) {
    (void)d, (void)family, (void)index;
    *out = (VkQueue)(uintptr_t)0x20;
}

static VkResult VKAPI_CALL create_swapchain(VkDevice d, const VkSwapchainCreateInfoKHR *info, const void *alloc, VkSwapchainKHR *out) {
    (void)d, (void)alloc;
    if (info->imageExtent.width == 0 || info->imageExtent.height == 0) {
        fprintf(stderr, "stand-in: a swapchain without area was asked for\n");
        abort();
    }
    if (mode("no-chain")) {
        return VK_ERROR_NATIVE_WINDOW_IN_USE_KHR;
    }
    *out = (VkSwapchainKHR)handle();
    return VK_SUCCESS;
}

static VkResult VKAPI_CALL swapchain_images(VkDevice d, VkSwapchainKHR chain, uint32_t *n, VkImage *out) {
    uint32_t i;

    (void)d, (void)chain;
    for (i = 0; out != NULL && i < 3 && i < *n; i++) {
        out[i] = (VkImage)handle();
    }
    *n = 3;
    return VK_SUCCESS;
}

static VkResult VKAPI_CALL acquire(VkDevice d, VkSwapchainKHR chain, uint64_t wait, VkSemaphore s, VkFence f, uint32_t *image) {
    (void)d, (void)chain, (void)wait, (void)s, (void)f;
    *image = 0;
    return VK_SUCCESS;
}

static void VKAPI_CALL requirements(VkDevice d, uint64_t object, VkMemoryRequirements *out) {
    (void)d, (void)object;
    out->size = 4u << 20;       /* the largest picture the tests show needs less */
    out->alignment = 16;
    out->memoryTypeBits = 1;
}

static VkResult VKAPI_CALL map_memory(VkDevice d, VkDeviceMemory m, VkDeviceSize at, VkDeviceSize size, VkMemoryMapFlags flags, void **out) {
    static uint64_t memory[(4u << 20) / 8u];

    (void)d, (void)m, (void)at, (void)size, (void)flags;
    *out = memory;
    return VK_SUCCESS;
}

static VkResult VKAPI_CALL create_pipelines(VkDevice d, VkPipelineCache cache, uint32_t n, const void *info, const void *alloc, VkPipeline *out) {
    (void)d, (void)cache, (void)n, (void)info, (void)alloc;
    if (mode("no-pipeline")) {
        *out = VK_NULL_HANDLE;
        return VK_ERROR_OUT_OF_DEVICE_MEMORY;
    }
    *out = (VkPipeline)handle();
    return VK_SUCCESS;
}

/* vkAllocateX(device, info, &handle), one of each */
static VkResult VKAPI_CALL allocate(VkDevice d, const void *info, uint64_t *out) {
    (void)d, (void)info;
    *out = handle();
    return VK_SUCCESS;
}

#ifdef NO_ENTRY
EXPORT int mml_fake_vk_without_entry(void);
EXPORT int mml_fake_vk_without_entry(void) {
    return 0;
}
#define ENTRY static __attribute__((unused))
#else
#define ENTRY EXPORT
#endif

ENTRY PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance instance, const char *name);
ENTRY PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance instance, const char *name) {
#define F(vk, fn) {#vk, (PFN_vkVoidFunction)fn}
    static const struct {
        const char *name;
        PFN_vkVoidFunction fn;
    } own[] = {
        F(vkGetInstanceProcAddr, vkGetInstanceProcAddr), F(vkEnumerateInstanceExtensionProperties, instance_extensions),
        F(vkCreateInstance, create_instance), F(vkCreateHeadlessSurfaceEXT, create_surface), F(vkCreateWin32SurfaceKHR, create_surface),
        F(vkEnumeratePhysicalDevices, devices), F(vkEnumerateDeviceExtensionProperties, device_extensions),
        F(vkGetPhysicalDeviceProperties, device_properties), F(vkGetPhysicalDeviceQueueFamilyProperties, queue_families),
        F(vkGetPhysicalDeviceMemoryProperties, memory_properties), F(vkGetPhysicalDeviceFormatProperties, format_properties),
        F(vkGetPhysicalDeviceSurfaceSupportKHR, surface_support), F(vkGetPhysicalDeviceSurfaceCapabilitiesKHR, surface_capabilities),
        F(vkGetPhysicalDeviceSurfaceFormatsKHR, surface_formats), F(vkGetPhysicalDeviceSurfacePresentModesKHR, present_modes),
        F(vkCreateDevice, create_device), F(vkGetDeviceQueue, get_queue), F(vkCreateSwapchainKHR, create_swapchain),
        F(vkGetSwapchainImagesKHR, swapchain_images), F(vkAcquireNextImageKHR, acquire), F(vkMapMemory, map_memory),
        F(vkGetImageMemoryRequirements, requirements), F(vkGetBufferMemoryRequirements, requirements),
        F(vkCreateGraphicsPipelines, create_pipelines),
    };
#undef F
    size_t i;

    (void)instance;
    if ((mode("no-create-instance") && strcmp(name, "vkCreateInstance") == 0) || (mode("no-function") && strcmp(name, "vkCmdDraw") == 0)) {
        return NULL;
    }
    for (i = 0; i < sizeof(own) / sizeof(own[0]); i++) {
        if (strcmp(own[i].name, name) == 0) {
            return own[i].fn;
        }
    }
    if (strncmp(name, "vkCreate", 8) == 0) {
        return (PFN_vkVoidFunction)create;
    }
    if (strncmp(name, "vkAllocate", 10) == 0) {
        /* vkAllocateMemory(device, info, allocator, &handle) has the other calls' shape plus an allocator */
        return strcmp(name, "vkAllocateMemory") == 0 ? (PFN_vkVoidFunction)create : (PFN_vkVoidFunction)allocate;
    }
    return (PFN_vkVoidFunction)nothing;
}
