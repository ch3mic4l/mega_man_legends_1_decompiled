#include "upscale.h"

#ifndef MML_FSR
static const char absent[] = "Not in this build";
int upscale_jitter(UpscaleSize, unsigned, float *, float *) { return 0; }
const char *upscale_probe(VkDev *, UpscaleVersion, int, char name[32]) {
    if (name) name[0] = 0;
    return absent;
}
const char *upscale_open(VkDev *, UpscaleVersion, UpscaleSize) { return absent; }
const char *upscale_run(const UpscaleFrame *) { return absent; }
const char *upscale_close() { return nullptr; }
#else
#include <cmath>
#include <cstring>
#include <new>
#include <cstdlib>
#include <tuple>
#include <iterator>
extern "C" {
#include "vk_device.h"
#include "ffx_loader.h"
}
#include "ffx_api.h"
#include "ffx_upscale.h"
#include "vk/ffx_api_vk.h"

int upscale_jitter(UpscaleSize size, unsigned index, float *x, float *y) {
    if (!x || !y || !size.width || !size.height || size.output_width < size.width ||
        size.output_height < size.height || size.output_width > 16384 || size.output_height > 16384 ||
        size.output_width > 8 * size.width) return 0;
    int phases = 0;
    ffxQueryDescUpscaleGetJitterPhaseCount count{};
    count.header.type = FFX_API_QUERY_DESC_TYPE_UPSCALE_GETJITTERPHASECOUNT;
    count.renderWidth = size.width;
    count.displayWidth = size.output_width;
    count.pOutPhaseCount = &phases;
    if (ffxQuery(nullptr, &count.header) != FFX_API_RETURN_OK || phases <= 0) return 0;
    ffxQueryDescUpscaleGetJitterOffset offset{};
    offset.header.type = FFX_API_QUERY_DESC_TYPE_UPSCALE_GETJITTEROFFSET;
    offset.index = index % phases;
    offset.phaseCount = phases;
    offset.pOutX = x;
    offset.pOutY = y;
    return ffxQuery(nullptr, &offset.header) == FFX_API_RETURN_OK ? phases : 0;
}

namespace {
struct History {
    VkInstance instance;
    VkDevice device;
    UpscaleSize size;
    ffxContext context;
    bool first;
};
History current{};
const char unsupported[] = "Not supported by this graphics card";
const char memory[] = "Not enough memory for upscaling";

// Creation is synchronous on the renderer thread. The kit publishes no
// context on failure. Keep enough information to unwind without one.
// Descriptor sets are owned by their pool. Freeing memory also unmaps it.
struct Opening {
    struct Entry {
        void *handle;
        void (*release)(VkDevice, void *);
    };
    Entry entries[512];
    unsigned count = 0;

    void forget(void *handle) {
        for (unsigned i = count; i; --i) {
            if (entries[i-1].handle == handle) {
                entries[i-1].handle = nullptr;
                return;
            }
        }
    }
    void unwind(VkDevice device) {
        while (count) {
            auto &e = entries[--count];
            if (e.handle) e.release(device, e.handle);
        }
    }
};

Opening *opening;
VkResult firstError;

void remember(VkResult result) {
    if (firstError == VK_SUCCESS) firstError = result;
}

const char *reason(VkResult result) {
    switch (result) {
    case VK_ERROR_OUT_OF_HOST_MEMORY:
    case VK_ERROR_OUT_OF_DEVICE_MEMORY:
    case VK_ERROR_OUT_OF_POOL_MEMORY: return memory;
    case VK_ERROR_DEVICE_LOST: return "Upscaler device lost";
    default: return "Upscaler graphics operation failed";
    }
}

void *allocateHost(void *, uint64_t size) {
    if (opening->count == std::size(opening->entries)) throw std::bad_alloc();
    void *p = std::malloc(size);
    if (!p) throw std::bad_alloc();
    opening->entries[opening->count++] = {p, [](VkDevice, void *ptr) { std::free(ptr); }};
    return p;
}

void freeHost(void *, void *p) {
    if (opening) opening->forget(p);
    std::free(p);
}

const ffxAllocationCallbacks host{nullptr, allocateHost, freeHost};

#define OBJECTS(X) \
    X(CreateBuffer, DestroyBuffer) X(CreateImage, DestroyImage) X(CreateImageView, DestroyImageView) \
    X(CreateDescriptorPool, DestroyDescriptorPool) X(CreateDescriptorSetLayout, DestroyDescriptorSetLayout) \
    X(CreateSampler, DestroySampler) X(CreatePipelineLayout, DestroyPipelineLayout) \
    X(CreateShaderModule, DestroyShaderModule) X(CreateComputePipelines, DestroyPipeline) X(AllocateMemory, FreeMemory)

template<class T> T proc(VkDevice device, const char *name) {
    return reinterpret_cast<T>(mml_ffx_vkGetDeviceProcAddr(device, name));
}

// Resolve against the selected instance on each call. A probe can use
// a different device while an earlier history is still live.
template<class Tag, class Fn> struct Checked;
template<class Tag, class... Args>
struct Checked<Tag, VkResult (VKAPI_PTR *)(VkDevice, Args...)> {
    static VKAPI_ATTR VkResult VKAPI_CALL call(VkDevice device, Args... args) {
        using Fn = VkResult (VKAPI_PTR *)(VkDevice, Args...);
        if (opening && opening->count == std::size(opening->entries)) throw std::bad_alloc();
        auto result = proc<Fn>(device, Tag::name)(device, args...);
        remember(result);
        if constexpr (requires { Tag::destroy; }) {
            auto out = std::get<sizeof...(Args)-1>(std::tie(args...));
            if (result == VK_SUCCESS && opening) {
                using Handle = std::remove_reference_t<decltype(*out)>;
                opening->entries[opening->count++] = {*out, [](VkDevice d, void *p) {
                    proc<typename Tag::Release>(d, Tag::destroy)(d, static_cast<Handle>(p), nullptr);
                }};
            }
            // Vulkan leaves failed output handles undefined. Dynamic view
            // slots can already be reserved when the kit tears down.
            if (result != VK_SUCCESS) *out = VK_NULL_HANDLE;
        }
        return result;
    }
};

#define CREATE(make, drop) struct make { \
    static constexpr auto name = "vk" #make; \
    static constexpr auto destroy = "vk" #drop; \
    using Release = PFN_vk##drop; \
};
OBJECTS(CREATE)
#undef CREATE

// A shader module is temporary even during a successful open.
static VKAPI_ATTR void VKAPI_CALL dropShader(VkDevice d, VkShaderModule module, const VkAllocationCallbacks *a) {
    if (opening) opening->forget(module);
    proc<PFN_vkDestroyShaderModule>(d, "vkDestroyShaderModule")(d, module, a);
}

#define RESULTS(X) X(BindBufferMemory) X(BindImageMemory) X(MapMemory) X(FlushMappedMemoryRanges) X(AllocateDescriptorSets) X(FreeDescriptorSets)
#define RESULT(fn) struct fn { static constexpr auto name = "vk" #fn; };
RESULTS(RESULT)
#undef RESULT

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL resolve(VkDevice device, const char *name) {
#define ROUTE(fn) if (!std::strcmp(name, "vk" #fn)) \
        return reinterpret_cast<PFN_vkVoidFunction>(Checked<fn, PFN_vk##fn>::call);
#define CREATE(make, drop) ROUTE(make)
    OBJECTS(CREATE)
    RESULTS(ROUTE)
    if (!std::strcmp(name, "vkDestroyShaderModule")) return reinterpret_cast<PFN_vkVoidFunction>(dropShader);
    return mml_ffx_vkGetDeviceProcAddr(device, name);
#undef RESULT
#undef CREATE
#undef ROUTE
}
#undef RESULTS
#undef OBJECTS

const char *destroy(History &h) {
    History old = h;
    h = {};
    if (!old.context) return nullptr;
    if (!ffx_loader_select(old.instance)) return "Upscaler device closed";
    VkResult idle = vkDeviceWaitIdle(old.device);
    firstError = VK_SUCCESS;
    auto result = ffxDestroyContext(&old.context, &host);
    if (idle != VK_SUCCESS) return reason(idle);
    if (firstError != VK_SUCCESS) return reason(firstError);
    return result == FFX_API_RETURN_OK ? nullptr : "Upscaler shutdown failed";
}

void closing(VkInstance instance) {
    if (current.instance == instance) upscale_close();
}

bool supported(VkDev *dev, VkFormat format, VkFormatFeatureFlags need) {
    VkFormatProperties props{};
    vkGetPhysicalDeviceFormatProperties(dev->physical, format, &props);
    return (props.optimalTilingFeatures & need) == need;
}

const char *create(History &h, VkDev *dev, UpscaleVersion version, UpscaleSize size, char *name) {
    if (!dev) return "Needs the GPU renderer";
    if (!dev->device || !dev->physical || !ffx_loader_select(dev->instance)) return unsupported;
    if (version != UPSCALE_23 && version != UPSCALE_31) return "Unknown upscaler";
    auto [w, height, W, H] = size;
    auto limit = dev->props.limits.maxImageDimension2D;
    if (!w || !height || W < w || H < height || W > limit || H > limit)
        return "Invalid upscaler size";
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(dev->physical, &count, nullptr);
    if (dev->queue_family >= count) return unsupported;
    auto families = new (std::nothrow) VkQueueFamilyProperties[count];
    if (!families) return memory;
    vkGetPhysicalDeviceQueueFamilyProperties(dev->physical, &count, families);
    bool compute = dev->queue_family < count && (families[dev->queue_family].queueFlags & VK_QUEUE_COMPUTE_BIT);
    delete[] families;
    if (!compute ||
        !supported(dev, VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT) ||
        !supported(dev, VK_FORMAT_R32_SFLOAT, VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) ||
        !supported(dev, VK_FORMAT_R32G32_SFLOAT, VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT)) return unsupported;

    VkDeviceContext device{dev->device, dev->physical, resolve};
    uint64_t n = 0, ids[2]{};
    const char *names[2]{};
    ffxQueryDescGetVersions q{};
    q.header.type = FFX_API_QUERY_DESC_TYPE_GET_VERSIONS;
    q.createDescType = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
    q.device = &device;
    q.outputCount = &n;
    if (ffxQuery(nullptr, &q.header) != FFX_API_RETURN_OK || !n || n > 2) return unsupported;
    auto expected = n;
    q.versionIds = ids;
    q.versionNames = names;
    if (ffxQuery(nullptr, &q.header) != FFX_API_RETURN_OK || n != expected ||
        (n == 2 && ids[0] == ids[1])) return unsupported;
    int found = -1;
    for (unsigned i = 0; i < n; ++i) {
        if (!names[i] || std::strlen(names[i]) >= 32) return unsupported;
        if (!std::strncmp(names[i], version == UPSCALE_23 ? "2.3." : "3.1.", 4)) {
            if (found >= 0) return unsupported;
            found = int(i);
        }
    }
    if (found < 0) return unsupported;
    ffxCreateBackendVKDesc backend{};
    backend.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK;
    backend.deviceContext = device;
    ffxOverrideVersion choice{};
    choice.header.type = FFX_API_DESC_TYPE_OVERRIDE_VERSION;
    choice.versionId = ids[found];
    ffxCreateContextDescUpscale desc{};
    desc.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
    desc.flags = FFX_UPSCALE_ENABLE_DEPTH_INVERTED | FFX_UPSCALE_ENABLE_DEPTH_INFINITE;
    desc.maxRenderSize = {w, height};
    desc.maxUpscaleSize = {W, H};
    desc.header.pNext = &backend.header;
    backend.header.pNext = &choice.header;
    h = {dev->instance, dev->device, size, nullptr, true};
    Opening pending;
    opening = &pending;
    firstError = VK_SUCCESS;
    ffx_loader_begin_create();
    ffxReturnCode_t result;
    try {
        result = ffxCreateContext(&h.context, &desc.header, &host);
    } catch (const std::bad_alloc &) {
        result = FFX_API_RETURN_ERROR_MEMORY;
    }
    opening = nullptr;
    auto failure = ffx_loader_enumeration();
    if (failure == VK_SUCCESS) failure = firstError;
    if (failure != VK_SUCCESS || result != FFX_API_RETURN_OK || !h.context) {
        pending.unwind(h.device);
        h = {};
        if (failure != VK_SUCCESS) return reason(failure);
        return result == FFX_API_RETURN_ERROR_MEMORY ? memory : unsupported;
    }
    if (name) std::strcpy(name, names[found]);
    return nullptr;
}

FfxApiResource image(VkImage handle, VkFormat format, unsigned w, unsigned h, bool output = false) {
    VkImageCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    info.imageType = VK_IMAGE_TYPE_2D;
    info.extent = {w, h, 1};
    info.mipLevels = info.arrayLayers = 1;
    info.samples = VK_SAMPLE_COUNT_1_BIT;
    info.format = format;
    info.usage = output ? VK_IMAGE_USAGE_STORAGE_BIT : VK_IMAGE_USAGE_SAMPLED_BIT;
    return ffxApiGetResourceVK(handle, ffxApiGetImageResourceDescriptionVK(handle, info, 0),
        output ? FFX_API_RESOURCE_STATE_UNORDERED_ACCESS : FFX_API_RESOURCE_STATE_COMPUTE_READ);
}

const char *record(const UpscaleFrame *f) {
    if (!current.context || !ffx_loader_select(current.instance)) return "Upscaler closed";
    if (!f || !f->commands || !f->colour || !f->depth || !f->motion || !f->output ||
        f->colour == f->output || f->motion == f->output || f->depth == f->output ||
        f->colour == f->depth || f->colour == f->motion || f->depth == f->motion ||
        !f->reactive != !f->transparency ||
        !std::isfinite(f->jitter_x) || !std::isfinite(f->jitter_y) ||
        !std::isfinite(f->milliseconds) || f->milliseconds <= 0 || !std::isfinite(f->projection_h) ||
        f->projection_h <= 0) return "Invalid upscaler frame";
    if (f->reactive) {
        if (f->reactive == f->transparency) return "Invalid upscaler frame";
        for (auto other : {f->colour, f->depth, f->motion, f->output})
            if (f->reactive == other || f->transparency == other) return "Invalid upscaler frame";
    }
    auto [w, h, W, H] = current.size;
    ffxDispatchDescUpscale d{};
    d.header.type = FFX_API_DISPATCH_DESC_TYPE_UPSCALE;
    d.commandList = f->commands;
    d.color = image(f->colour, VK_FORMAT_R8G8B8A8_UNORM, w, h);
    d.depth = image(f->depth, VK_FORMAT_R32_SFLOAT, w, h);
    d.motionVectors = image(f->motion, VK_FORMAT_R32G32_SFLOAT, w, h);
    // Every device can sample R8 UNORM (the specification's required formats): nothing to ask at opening.
    if (f->reactive) {
        d.reactive = image(f->reactive, VK_FORMAT_R8_UNORM, w, h);
        d.transparencyAndComposition = image(f->transparency, VK_FORMAT_R8_UNORM, w, h);
    }
    d.output = image(f->output, VK_FORMAT_R8G8B8A8_UNORM, W, H, true);
    d.jitterOffset = {f->jitter_x, f->jitter_y};
    d.motionVectorScale = {1, 1};
    d.renderSize = {w, h};
    d.upscaleSize = {W, H};
    d.frameTimeDelta = f->milliseconds;
    d.preExposure = 1;
    d.reset = current.first || f->reset;
    d.cameraNear = 1;
    d.cameraFar = 65535; // SZ range. Infinite projection uses only the smaller distance.
    d.cameraFovAngleVertical = 2 * std::atan(120.f / f->projection_h);
    d.viewSpaceToMetersFactor = 1;
    firstError = VK_SUCCESS;
    auto result = ffxDispatch(&current.context, &d.header);
    if (firstError != VK_SUCCESS) return reason(firstError);
    if (result == FFX_API_RETURN_ERROR_MEMORY) return memory;
    if (result != FFX_API_RETURN_OK) return "Upscaler dispatch failed";
    current.first = false;
    return nullptr;
}
}

const char *upscale_probe(VkDev *dev, UpscaleVersion version, int inputs, char name[32]) {
    if (name) name[0] = 0;
    if (!dev) return "Needs the GPU renderer";
    if (!inputs) return "Needs depth and motion data";
    History probe{};
    if (auto error = create(probe, dev, version, {64, 64, 128, 128}, name)) return error;
    auto error = destroy(probe);
    if (error && name) name[0] = 0;
    return error;
}

const char *upscale_close() {
    ffx_loader_on_close(nullptr);
    return destroy(current);
}

const char *upscale_open(VkDev *dev, UpscaleVersion version, UpscaleSize size) {
    if (auto error = upscale_close()) return error;
    if (auto error = create(current, dev, version, size, nullptr)) return error;
    ffx_loader_on_close(closing);
    return nullptr;
}

const char *upscale_run(const UpscaleFrame *frame) {
    firstError = VK_SUCCESS;
    if (auto error = record(frame)) {
        // Preserve the original Vulkan failure even if shutdown also fails.
        bool graphicsFailure = firstError != VK_SUCCESS;
        if (auto failure = upscale_close(); failure && !graphicsFailure) return failure;
        return error;
    }
    return nullptr;
}
#endif
