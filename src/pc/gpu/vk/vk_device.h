#ifndef PC_GPU_VK_DEVICE_H
#define PC_GPU_VK_DEVICE_H

/* The Vulkan loader and device of the 2.0 GPU renderer (docs/design-2.0/renderer-plan.md). Compiled only with MML_VK
 * (tools/pc/configure_pc.py, `MML_VK=1`): without it this directory builds to nothing and no build needs the Vulkan
 * headers. The headers come from the pinned folder outside the checkout (tools/pc/vk_sdk.py); no loader library is
 * linked: the system's loader (`libvulkan.so.1`, `vulkan-1.dll`) is opened at run time, so a machine without Vulkan
 * still starts the game and the renderer reports why it is not there. Not game-facing. */
#ifdef MML_VK

#include "common.h"

#include <stddef.h>

#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>

/* Every Vulkan entry point the renderer calls, as a pointer of the same name filled by vkdev_open. The first is fetched
 * without an instance, the others through the instance (the loader's dispatch works for device functions too). */
#define VKDEV_FUNCS(X)                                                                                                    \
    X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties)                                    \
    X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties)                                     \
    X(vkGetPhysicalDeviceFormatProperties) X(vkCreateDevice) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle)    \
    X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkAllocateMemory) X(vkFreeMemory)                 \
    X(vkBindImageMemory) X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateBuffer) X(vkDestroyBuffer)                   \
    X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkMapMemory) X(vkCreateSampler) X(vkDestroySampler)           \
    X(vkCreateRenderPass) X(vkDestroyRenderPass) X(vkCreateFramebuffer) X(vkDestroyFramebuffer) X(vkCreateShaderModule)    \
    X(vkDestroyShaderModule) X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreatePipelineLayout)      \
    X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) X(vkCreateDescriptorPool)                 \
    X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCreateCommandPool)                \
    X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkQueueSubmit)     \
    X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkResetCommandBuffer)                         \
    X(vkCmdBeginRenderPass) X(vkCmdEndRenderPass) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets)                          \
    X(vkCmdBindVertexBuffers) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdPushConstants) X(vkCmdDraw)                    \
    X(vkCmdClearAttachments) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCmdBlitImage) X(vkCmdCopyImage)       \
    X(vkCmdPipelineBarrier)

#define VKDEV_DECLARE(name) extern PFN_##name name;
VKDEV_FUNCS(VKDEV_DECLARE)

/* The further entry points of a device that shows its pictures on a window (vkdev_open_surface); they stay NULL while only
 * vkdev_open has been called, whose instance has no surface extension. */
#define VKDEV_SURFACE_FUNCS(X)                                                                                            \
    X(vkCreateSemaphore) X(vkDestroySemaphore) X(vkEnumerateDeviceExtensionProperties) X(vkDestroySurfaceKHR)              \
    X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR)                                   \
    X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR) X(vkCreateSwapchainKHR)           \
    X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR)

VKDEV_SURFACE_FUNCS(VKDEV_DECLARE)
#undef VKDEV_DECLARE

typedef struct VkDev {
    VkInstance instance;
    VkSurfaceKHR surface;       /* vkdev_open_surface only; destroyed by vkdev_close */
    VkPhysicalDevice physical;
    VkDevice device;
    VkQueue queue;
    u32 queue_family;
    VkPhysicalDeviceMemoryProperties memory;
    VkPhysicalDeviceProperties props;
} VkDev;

#ifdef MML_FSR
VkDev *vkdev_find(int (*matches)(const VkDev *), unsigned *generation);
#endif

/* Opens the loader, makes an instance (Vulkan 1.0, no extension, no surface: the first stage draws offscreen), chooses a
 * physical device and makes the logical device with one graphics queue. The choice: every device that has a graphics
 * queue and can use `format` as a colour attachment, a sampled image and a blit source and destination is a candidate;
 * `want` (the environment's MML_VK_DEVICE when NULL is passed) picks one by its index in the candidate list ("0", "1")
 * or by a part of its name, any case ("llvmpipe"); with no wish the order is discrete GPU, integrated GPU, virtual GPU,
 * other, CPU (a software driver), the first of the best kind. 0, or -1 with a message that names what is missing (no
 * loader, no device, the wished device not among the candidates, which are then listed). */
int vkdev_open(VkDev *dev, VkFormat format, const char *want, char *err, size_t err_size);

/* The window a device must be able to show pictures on: the instance extensions its window system needs and the call that makes
 * the surface (1, or 0 on failure). No window system's type is named here: the caller is src/pc/sdl/video_vk.c, or a test. */
typedef struct {
    const char *const *extensions;
    u32 extension_count;
    int (*make_surface)(void *user, VkInstance instance, VkSurfaceKHR *surface);
    void *user;
} VkDevWindow;

/* vkdev_open with a surface: the instance gets the window's extensions, dev->surface is made, a candidate must also have
 * VK_KHR_swapchain and a graphics queue that can present to the surface, and the device is made with that extension. */
int vkdev_open_surface(VkDev *dev, VkFormat format, const char *want, const VkDevWindow *window, char *err, size_t err_size);

/* Destroys the device, the surface and the instance (the loader stays open for the program's life). Safe on a zeroed or failed VkDev. */
void vkdev_close(VkDev *dev);

/* The index of a memory type among `type_bits` with all of `flags`, or -1. */
int vkdev_memory_type(const VkDev *dev, u32 type_bits, VkMemoryPropertyFlags flags);

/* The flags to ask vkdev_memory_type for, for a mapped buffer: always a coherent type, so no flush or invalidate is needed (the
 * specification promises one). `read`: the program reads the buffer, so a cached type comes first. The specification makes a
 * driver list the type with fewer flags first, so a plain search finds the uncached one, which the processor reads very slowly. */
VkMemoryPropertyFlags vkdev_mapped_flags(const VkDev *dev, u32 type_bits, int read);

/* For tests (tests/pc_scaleplay.c): `fn` is called each time the entry points above have been loaded, so a test can put its
 * own function in the place of one (a planted failure) and keep it there across a new device. NULL: no call. */
void vkdev_test_after_load(void (*fn)(void));

#endif /* MML_VK */
#endif /* PC_GPU_VK_DEVICE_H */
