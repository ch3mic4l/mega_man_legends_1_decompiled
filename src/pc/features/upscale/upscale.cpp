#include "upscale.h"

#ifndef MML_FSR
static const char absent[] = "Not in this build";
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
extern "C" {
#include "vk_device.h"
#include "ffx_loader.h"
}
#include "ffx_api.h"
#include "ffx_upscale.h"
#include "vk/ffx_api_vk.h"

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

const char *destroy(History &h) {
    History old = h;
    h = {};
    if (!old.context) return nullptr;
    if (!ffx_loader_select(old.instance)) return "Upscaler device closed";
    VkResult idle = vkDeviceWaitIdle(old.device);
    auto result = ffxDestroyContext(&old.context, nullptr);
    if (idle != VK_SUCCESS) return "Upscaler device lost";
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

    VkDeviceContext device{dev->device, dev->physical, mml_ffx_vkGetDeviceProcAddr};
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
    auto result = ffxCreateContext(&h.context, &desc.header, nullptr);
    if (result == FFX_API_RETURN_OK && h.context) {
        if (name) std::strcpy(name, names[found]);
        return nullptr;
    }
    destroy(h);
    return result == FFX_API_RETURN_ERROR_MEMORY ? memory : unsupported;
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
        !std::isfinite(f->jitter_x) || !std::isfinite(f->jitter_y) ||
        !std::isfinite(f->milliseconds) || f->milliseconds <= 0 || !std::isfinite(f->projection_h) ||
        f->projection_h <= 0) return "Invalid upscaler frame";
    auto [w, h, W, H] = current.size;
    ffxDispatchDescUpscale d{};
    d.header.type = FFX_API_DISPATCH_DESC_TYPE_UPSCALE;
    d.commandList = f->commands;
    d.color = image(f->colour, VK_FORMAT_R8G8B8A8_UNORM, w, h);
    d.depth = image(f->depth, VK_FORMAT_R32_SFLOAT, w, h);
    d.motionVectors = image(f->motion, VK_FORMAT_R32G32_SFLOAT, w, h);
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
    auto result = ffxDispatch(&current.context, &d.header);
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
    if (auto error = record(frame)) {
        if (auto failure = upscale_close()) return failure;
        return error;
    }
    return nullptr;
}
#endif
