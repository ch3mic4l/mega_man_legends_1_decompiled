/* The Vulkan loader and device choice (vk_device.h). Written from the Vulkan specification (Khronos, public). */
#ifdef MML_VK

#include "vk_device.h"
#include "vk_clock.h"
#ifdef MML_FSR
#include "ffx_loader.h"
#endif

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
void (*pc_win_vk_loader_entry(void))(void); /* src/pc/win/vk_loader_win.c: windows.h stays in src/pc/win */
#else
#include <dlfcn.h>
#endif

#define VKDEV_DEFINE(name) PFN_##name name;
VKDEV_FUNCS(VKDEV_DEFINE)
VKDEV_SURFACE_FUNCS(VKDEV_DEFINE)
#undef VKDEV_DEFINE

static PFN_vkGetInstanceProcAddr get_proc;
static PFN_vkCreateInstance create_instance;

#ifdef MML_FSR
/* The renderer can borrow the presenter's device. Keep handle snapshots
 * (never ownership) for the two opens, invalidated before either closes.
 * A fresh generation distinguishes a driver reusing the very same handle. */
static struct { VkDev dev; unsigned generation; } opened[2];
static unsigned serial;

VkDev *vkdev_find(int (*matches)(const VkDev *), unsigned *generation) {
    for (int i = 0; i < 2; i++) {
        if (opened[i].dev.device && matches(&opened[i].dev)) {
            *generation = opened[i].generation;
            return &opened[i].dev;
        }
    }
    *generation = 0;
    return NULL;
}
#endif

#define MAX_DEVICES 16u

static void set_err(char *err, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static void set_err(char *err, size_t n, const char *fmt, ...) {
    va_list ap;

    if (err != NULL && n != 0) {
        va_start(ap, fmt);
        vsnprintf(err, n, fmt, ap);
        va_end(ap);
    }
}

/* the loader's one exported entry point, or NULL */
static PFN_vkGetInstanceProcAddr open_loader(void) {
#ifdef _WIN32
    return (PFN_vkGetInstanceProcAddr)pc_win_vk_loader_entry();
#else
    void *lib = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
    void *sym;
    PFN_vkGetInstanceProcAddr fn = NULL;

    if (lib == NULL) {
        lib = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
    }
    if (lib == NULL) {
        return NULL;
    }
    sym = dlsym(lib, "vkGetInstanceProcAddr");
    /* POSIX: an object pointer from dlsym is a function's address; memcpy avoids the cast ISO C does not define */
    memcpy(&fn, &sym, sizeof(fn));
    return fn;
#endif
}

static void (*after_load)(void);

void vkdev_test_after_load(void (*fn)(void)) {
    after_load = fn;
}

static int load_instance_functions(VkInstance instance, int surface, char *err, size_t err_size) {
#define VKDEV_LOAD(name)                                                                                                  \
    name = (PFN_##name)get_proc(instance, #name);                                                                         \
    if (name == NULL) {                                                                                                   \
        set_err(err, err_size, "the Vulkan loader has no %s", #name);                                                     \
        return -1;                                                                                                        \
    }
    VKDEV_FUNCS(VKDEV_LOAD)
    if (surface) {
        VKDEV_SURFACE_FUNCS(VKDEV_LOAD)
    }
#undef VKDEV_LOAD
    vkclock_install(instance, get_proc);
    if (after_load != NULL) {
        after_load();
    }
    return 0;
}

/* lower rank = preferred */
static int kind_rank(VkPhysicalDeviceType t) {
    switch (t) {
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
        return 0;
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
        return 1;
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
        return 2;
    case VK_PHYSICAL_DEVICE_TYPE_CPU:
        return 4;
    default:
        return 3;
    }
}

/* the first graphics queue family (with a surface: that can also present to it), or -1 */
static int graphics_family(VkPhysicalDevice pd, VkSurfaceKHR surface) {
    VkQueueFamilyProperties fam[32];
    u32 n = 32, i;

    vkGetPhysicalDeviceQueueFamilyProperties(pd, &n, fam);
    for (i = 0; i < n; i++) {
        VkBool32 shows = VK_TRUE;

        if (fam[i].queueCount == 0 || (fam[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) == 0) {
            continue;
        }
        if (surface != VK_NULL_HANDLE && vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, surface, &shows) != VK_SUCCESS) {
            continue;
        }
        if (shows) {
            return (int)i;
        }
    }
    return -1;
}

/* 1 when the device offers VK_KHR_swapchain */
static int has_swapchain(VkPhysicalDevice pd) {
    VkExtensionProperties *ext;
    u32 n = 0, i;
    int found = 0;

    if (vkEnumerateDeviceExtensionProperties(pd, NULL, &n, NULL) != VK_SUCCESS || n == 0) {
        return 0;
    }
    ext = malloc(n * sizeof(*ext));
    if (ext == NULL) {
        return 0;
    }
    if (vkEnumerateDeviceExtensionProperties(pd, NULL, &n, ext) >= 0) {     /* VK_INCOMPLETE is a usable list too */
        for (i = 0; i < n && !found; i++) {
            found = strcmp(ext[i].extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0;
        }
    }
    free(ext);
    return found;
}

static int format_ok(VkPhysicalDevice pd, VkFormat format) {
    const VkFormatFeatureFlags need = VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT
                                      | VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT;
    VkFormatProperties fp;

    vkGetPhysicalDeviceFormatProperties(pd, format, &fp);
    return (fp.optimalTilingFeatures & need) == need;
}

/* 1 when `part` occurs in `name`, letters compared without case */
static int name_has(const char *name, const char *part) {
    size_t n = strlen(part), i, j;

    for (i = 0; name[i] != 0; i++) {
        for (j = 0; j < n && name[i + j] != 0 && tolower((unsigned char)name[i + j]) == tolower((unsigned char)part[j]); j++) {
        }
        if (j == n) {
            return 1;
        }
    }
    return n == 0;
}

static int all_digits(const char *s) {
    size_t i;

    for (i = 0; s[i] != 0; i++) {
        if (!isdigit((unsigned char)s[i])) {
            return 0;
        }
    }
    return i != 0;
}

int vkdev_open(VkDev *dev, VkFormat format, const char *want, char *err, size_t err_size) {
    return vkdev_open_surface(dev, format, want, NULL, err, err_size);
}

int vkdev_open_surface(VkDev *dev, VkFormat format, const char *want, const VkDevWindow *window, char *err, size_t err_size) {
    static const char *const swapchain[1] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    VkApplicationInfo app;
    VkInstanceCreateInfo ici;
    VkPhysicalDevice found[MAX_DEVICES], cand[MAX_DEVICES];
    VkPhysicalDeviceProperties cprops[MAX_DEVICES];
    VkDeviceQueueCreateInfo qci;
    VkDeviceCreateInfo dci;
    float priority = 1.0f;
    u32 nfound = MAX_DEVICES, ncand = 0, i;
    int pick = -1;
    VkResult r;

    memset(dev, 0, sizeof(*dev));
    if (get_proc == NULL) {
        get_proc = open_loader();
        if (get_proc == NULL) {
            set_err(err, err_size, "no Vulkan loader on this system (libvulkan.so.1 / vulkan-1.dll not found)");
            return -1;
        }
        create_instance = (PFN_vkCreateInstance)get_proc(NULL, "vkCreateInstance");
        if (create_instance == NULL) {
            set_err(err, err_size, "the Vulkan loader has no vkCreateInstance");
            get_proc = NULL;
            return -1;
        }
    }
    memset(&app, 0, sizeof(app));
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "Mega Man Legends";
    app.apiVersion = VK_API_VERSION_1_0;
    memset(&ici, 0, sizeof(ici));
    ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ici.pApplicationInfo = &app;
    if (window != NULL) {
        ici.enabledExtensionCount = window->extension_count;
        ici.ppEnabledExtensionNames = window->extensions;
    }
    r = create_instance(&ici, NULL, &dev->instance);
    if (r != VK_SUCCESS) {
        dev->instance = VK_NULL_HANDLE;
        set_err(err, err_size, "vkCreateInstance failed (%d): no Vulkan driver installed?", (int)r);
        return -1;
    }
    if (load_instance_functions(dev->instance, window != NULL, err, err_size) != 0) {
        /* vkDestroyInstance may be the missing one: the instance is leaked rather than called through NULL */
        dev->instance = VK_NULL_HANDLE;
        return -1;
    }
    if (window != NULL && !window->make_surface(window->user, dev->instance, &dev->surface)) {
        dev->surface = VK_NULL_HANDLE;
        set_err(err, err_size, "the window has no Vulkan surface");
        vkdev_close(dev);
        return -1;
    }
    r = vkEnumeratePhysicalDevices(dev->instance, &nfound, found);
    if (r != VK_SUCCESS && r != VK_INCOMPLETE) {
        set_err(err, err_size, "vkEnumeratePhysicalDevices failed (%d)", (int)r);
        vkdev_close(dev);
        return -1;
    }
    for (i = 0; i < nfound; i++) {
        if (graphics_family(found[i], dev->surface) >= 0 && format_ok(found[i], format) && (window == NULL || has_swapchain(found[i]))) {
            cand[ncand] = found[i];
            vkGetPhysicalDeviceProperties(found[i], &cprops[ncand]);
            ncand++;
        }
    }
    if (ncand == 0) {
        set_err(err, err_size, "no usable Vulkan device (%u found, none with a graphics queue and the VRAM format%s)", (unsigned)nfound,
                window != NULL ? " that can show pictures on this window" : "");
        vkdev_close(dev);
        return -1;
    }
    if (want == NULL) {
        want = getenv("MML_VK_DEVICE");
    }
    if (want != NULL && *want != '\0') {
        if (all_digits(want)) {
            unsigned long idx = strtoul(want, NULL, 10);

            pick = idx < ncand ? (int)idx : -1;
        } else {
            for (i = 0; i < ncand && pick < 0; i++) {
                if (name_has(cprops[i].deviceName, want)) {
                    pick = (int)i;
                }
            }
        }
        if (pick < 0) {
            char list[512];
            size_t at = 0;

            list[0] = 0;
            for (i = 0; i < ncand && at < sizeof(list); i++) {
                at += (size_t)snprintf(list + at, sizeof(list) - at, "%s%u: %s", i != 0 ? "; " : "", (unsigned)i, cprops[i].deviceName);
            }
            set_err(err, err_size, "no Vulkan device matches \"%s\" (the candidates: %s)", want, list);
            vkdev_close(dev);
            return -1;
        }
    } else {
        pick = 0;
        for (i = 1; i < ncand; i++) {
            if (kind_rank(cprops[i].deviceType) < kind_rank(cprops[pick].deviceType)) {
                pick = (int)i;
            }
        }
    }
    dev->physical = cand[pick];
    dev->props = cprops[pick];
    dev->queue_family = (u32)graphics_family(dev->physical, dev->surface);
    vkGetPhysicalDeviceMemoryProperties(dev->physical, &dev->memory);
    memset(&qci, 0, sizeof(qci));
    qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qci.queueFamilyIndex = dev->queue_family;
    qci.queueCount = 1;
    qci.pQueuePriorities = &priority;
    memset(&dci, 0, sizeof(dci));
    dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    if (window != NULL) {
        dci.enabledExtensionCount = 1;
        dci.ppEnabledExtensionNames = swapchain;
    }
    r = vkCreateDevice(dev->physical, &dci, NULL, &dev->device);
    if (r != VK_SUCCESS) {
        dev->device = VK_NULL_HANDLE;
        set_err(err, err_size, "vkCreateDevice failed (%d) on %s", (int)r, dev->props.deviceName);
        vkdev_close(dev);
        return -1;
    }
    vkGetDeviceQueue(dev->device, dev->queue_family, 0, &dev->queue);
#ifdef MML_FSR
    ffx_loader_open(dev->instance, get_proc);
    for (int i = 0; i < 2; i++) {
        if (!opened[i].dev.device) {
            opened[i].dev = *dev;
            opened[i].generation = ++serial;
            break;
        }
    }
#endif
    return 0;
}

void vkdev_close(VkDev *dev) {
#ifdef MML_FSR
    for (int i = 0; i < 2; i++)
        if (opened[i].dev.device == dev->device) memset(&opened[i], 0, sizeof(opened[i]));
    ffx_loader_close(dev->instance);
#endif
    if (dev->device != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(dev->device);
        vkDestroyDevice(dev->device, NULL);
    }
    if (dev->surface != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(dev->instance, dev->surface, NULL);
    }
    if (dev->instance != VK_NULL_HANDLE) {
        vkDestroyInstance(dev->instance, NULL);
    }
    memset(dev, 0, sizeof(*dev));
}

int vkdev_memory_type(const VkDev *dev, u32 type_bits, VkMemoryPropertyFlags flags) {
    u32 i;

    for (i = 0; i < dev->memory.memoryTypeCount; i++) {
        if ((type_bits & (1u << i)) != 0 && (dev->memory.memoryTypes[i].propertyFlags & flags) == flags) {
            return (int)i;
        }
    }
    return -1;
}

VkMemoryPropertyFlags vkdev_mapped_flags(const VkDev *dev, u32 type_bits, int read) {
    const VkMemoryPropertyFlags mapped = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    const VkMemoryPropertyFlags cached = mapped | VK_MEMORY_PROPERTY_HOST_CACHED_BIT;

    return read && vkdev_memory_type(dev, type_bits, cached) >= 0 ? cached : mapped;
}

#else /* !MML_VK */
typedef int vk_device_not_built;    /* ISO C wants a declaration in every translation unit */
#endif
