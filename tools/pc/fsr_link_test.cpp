// Exercise the library through the same renderer device as the module.
#include <cstdio>
#include <cstdlib>
#include <cstring>
extern "C" {
#include "vk_device.h"
#include "vk_backend.h"
#include "gpu_vk_share.h"
#include "ffx_loader.h"
}
#include "../../src/pc/features/options/option_table.h"
#include "upscale.h"
#define MML_UPSCALE_TEST
#include "fsr/fsrtest.cpp"
#include <chrono>
#include <map>
#include <random>

#define REQUIRE(x) do { if (!(x)) { std::fprintf(stderr, "FSR link failed: %s\n", #x); std::exit(1); } } while (0)

static void exercise(VkDev &dev) {
    VkDeviceContext device{dev.device, dev.physical, mml_ffx_vkGetDeviceProcAddr};
    uint64_t count = 0, ids[2] = {};
    const char *names[2] = {};
    ffxQueryDescGetVersions q{};
    q.header.type = FFX_API_QUERY_DESC_TYPE_GET_VERSIONS;
    q.createDescType = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
    q.device = &device;
    q.outputCount = &count;
    REQUIRE(ffxQuery(nullptr, &q.header) == FFX_API_RETURN_OK && count == 2);
    q.versionIds = ids;
    q.versionNames = names;
    REQUIRE(ffxQuery(nullptr, &q.header) == FFX_API_RETURN_OK && count == 2 && ids[0] != ids[1]);
    const char *order[] = {"3.1.", "2.3.", "2.3.", "3.1.", "3.1.", "2.3."};
    for (auto prefix : order) {
        int i = names[0] && !std::strncmp(names[0], prefix, 4) ? 0 : 1;
        REQUIRE(names[i] && !std::strncmp(names[i], prefix, 4));
        ffxCreateBackendVKDesc backend{};
        backend.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK;
        backend.deviceContext = device;
        ffxOverrideVersion version{};
        version.header.type = FFX_API_DESC_TYPE_OVERRIDE_VERSION;
        version.versionId = ids[i];
        ffxCreateContextDescUpscale create{};
        create.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
        create.maxRenderSize = {320, 240};
        create.maxUpscaleSize = {640, 480};
        create.header.pNext = &backend.header;
        backend.header.pNext = &version.header;
        ffxContext ctx = nullptr;
        REQUIRE(ffxCreateContext(&ctx, &create.header, nullptr) == FFX_API_RETURN_OK && ctx);
        REQUIRE(ffxDestroyContext(&ctx, nullptr) == FFX_API_RETURN_OK);
        REQUIRE(ffx_loader_ready());
        std::printf("created and destroyed %s\n", names[i]);
    }
}

static bool lost;
static VKAPI_ATTR VkResult VKAPI_CALL lose(VkDevice) {
    lost = true;
    return VK_ERROR_DEVICE_LOST;
}

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL missing(VkInstance, const char *) {
    return nullptr;
}

static void disconnected() {
    REQUIRE(!ffx_loader_ready());
    REQUIRE(!mml_ffx_vkGetDeviceProcAddr(VK_NULL_HANDLE, "vkCreateBuffer"));
    REQUIRE(ffx_loader_error() == VK_ERROR_INITIALIZATION_FAILED);
}

// Interpose at the kit ABI. For the conventional twin only, change the
// projection and the depth upload together. Count actual device allocations
// reached through the backend's proc table, independently of kit statistics.
static std::map<VkDeviceMemory, VkDeviceSize> live;
static VkDeviceSize bytes;
static int contexts, created, destroyed;
static bool conventional, noMemory, dispatchFailure, loseDuringDispatch;
static bool directKit, expectedReset;
static float expectedX, expectedY;
static VkImage expectedReactive, expectedTransparency;
static VkExtent2D expectedMask;
#include "fsr_faults.h"

extern "C" {
decltype(ffxQuery) __real_ffxQuery;
static int queryFault;
ffxReturnCode_t __wrap_ffxQuery(ffxContext *ctx, ffxQueryDescHeader *header) {
    auto rc = __real_ffxQuery(ctx, header);
    if (rc || !queryFault || header->type != FFX_API_QUERY_DESC_TYPE_GET_VERSIONS) return rc;
    auto &q = *reinterpret_cast<ffxQueryDescGetVersions *>(header);
    if (!q.versionIds) {
        if (queryFault == 1) return FFX_API_RETURN_ERROR_RUNTIME_ERROR;
        if (queryFault == 2) *q.outputCount = 0;
        if (queryFault == 3) *q.outputCount = 3;
    } else {
        REQUIRE(*q.outputCount == 2);
        switch (queryFault) {
            case 4: return FFX_API_RETURN_ERROR_RUNTIME_ERROR;
            case 5: *q.outputCount = 1; break;
            case 6: q.versionIds[1] = q.versionIds[0]; break;
            case 7: q.versionNames[1] = nullptr; break;
            case 8: q.versionNames[1] = "3.1.123456789012345678901234567890"; break;
            case 9: q.versionNames[0] = q.versionNames[1] = "3.1.6"; break;
            case 10: q.versionNames[0] = q.versionNames[1] = "2.3.4"; break;
            case 11:
                std::swap(q.versionIds[0], q.versionIds[1]);
                std::swap(q.versionNames[0], q.versionNames[1]);
                break;
        }
    }
    return rc;
}

decltype(ffxCreateContext) __real_ffxCreateContext;
decltype(ffxDestroyContext) __real_ffxDestroyContext;
decltype(ffxDispatch) __real_ffxDispatch;

ffxReturnCode_t __wrap_ffxCreateContext(ffxContext *ctx, ffxCreateContextDescHeader *header,
                                        const ffxAllocationCallbacks *cb) {
    REQUIRE(contexts == 0 || (probing && contexts == 1));
    if (noMemory) return FFX_API_RETURN_ERROR_MEMORY;
    auto desc = *reinterpret_cast<ffxCreateContextDescUpscale *>(header);
    auto backend = *reinterpret_cast<ffxCreateBackendVKDesc *>(header->pNext);
    desc.header.pNext = &backend.header;
    if (!directKit) REQUIRE(desc.flags == (FFX_UPSCALE_ENABLE_DEPTH_INVERTED | FFX_UPSCALE_ENABLE_DEPTH_INFINITE));
    if (conventional) desc.flags = 0;
    auto rc = __real_ffxCreateContext(ctx, &desc.header, cb);
    if (!rc) { ++contexts; ++created; }
    return rc;
}

ffxReturnCode_t __wrap_ffxDestroyContext(ffxContext *ctx, const ffxAllocationCallbacks *cb) {
    auto rc = __real_ffxDestroyContext(ctx, cb);
    if (!rc) { --contexts; ++destroyed; }
    return rc;
}

ffxReturnCode_t __wrap_ffxDispatch(ffxContext *ctx, const ffxDispatchDescHeader *header) {
    auto d = *reinterpret_cast<const ffxDispatchDescUpscale *>(header);
    REQUIRE(d.cameraNear == 1 && d.cameraFar > 1 && fabs(d.cameraFovAngleVertical - kFovY) < 1e-5);
    REQUIRE(d.jitterOffset.x == expectedX && d.jitterOffset.y == expectedY);
    REQUIRE(d.motionVectorScale.x == 1 && d.motionVectorScale.y == 1);
    REQUIRE(bool(d.reset) == expectedReset);
    REQUIRE(!d.flags && d.frameTimeDelta == 33 && d.preExposure == 1);
    REQUIRE(d.reactive.resource == (void *)expectedReactive && d.transparencyAndComposition.resource == (void *)expectedTransparency);
    if (expectedReactive) for (const auto &mask : {d.reactive, d.transparencyAndComposition})
        REQUIRE(mask.description.format == FFX_API_SURFACE_FORMAT_R8_UNORM && mask.state == d.depth.state &&
                mask.description.width == expectedMask.width && mask.description.height == expectedMask.height);
    if (conventional) {
        d.cameraNear = kNear;
        d.cameraFar = kFar;
    }
    auto rc = __real_ffxDispatch(ctx, &d.header);
    REQUIRE(!rc || injected);
    if (loseDuringDispatch) vkDeviceWaitIdle = lose;
    return dispatchFailure ? FFX_API_RETURN_ERROR_RUNTIME_ERROR : rc;
}
}

static void closed() {
    REQUIRE(contexts == 0 && bytes == 0 && live.empty() && objects.empty());
    REQUIRE(!strcmp(upscale_run(nullptr), "Upscaler closed"));
}

static VKAPI_ATTR void VKAPI_CALL refuse(VkPhysicalDevice, VkFormat, VkFormatProperties *p) { *p = {}; }

static void changes(VkDev &dev, VkDev &other) {
    char name[32];
    REQUIRE(!strcmp(upscale_probe(nullptr, UPSCALE_23, 1, name), "Needs the GPU renderer"));
    REQUIRE(!strcmp(upscale_probe(&dev, UPSCALE_31, 0, name), "Needs depth and motion data"));
    for (auto v : {UPSCALE_23, UPSCALE_31}) {
        REQUIRE(!upscale_probe(&dev, v, 1, name));
        REQUIRE(!strcmp(name, v == UPSCALE_23 ? "2.3.4" : "3.1.6"));
        closed();
    }
    for (queryFault = 1; queryFault <= 10; ++queryFault) {
        strcpy(name, "stale");
        REQUIRE(!strcmp(upscale_probe(&dev, UPSCALE_31, 1, name), "Not supported by this graphics card"));
        REQUIRE(!*name);
        closed();
    }
    REQUIRE(!upscale_probe(&dev, UPSCALE_31, 1, name) && !strcmp(name, "3.1.6"));
    queryFault = 0;
    UpscaleSize base{64,64,128,128};
    auto replace = [](VkDev *owner, UpscaleVersion v, UpscaleSize size) {
        int starts = created, stops = destroyed, previous = contexts;
        REQUIRE(!upscale_open(owner, v, size));
        REQUIRE(created == starts + 1 && destroyed == stops + previous);
        REQUIRE(contexts == 1 && bytes);
    };
    replace(&dev, UPSCALE_23, base);
    replace(&dev, UPSCALE_31, base);
    replace(&other, UPSCALE_31, base);
    replace(&other, UPSCALE_31, {65,64,128,128});
    replace(&other, UPSCALE_31, {65,65,128,128});
    replace(&other, UPSCALE_31, {65,65,129,128});
    replace(&other, UPSCALE_31, {65,65,129,129});
    REQUIRE(!upscale_close());
    closed();
    VkDeviceSize first = 0;
    std::mt19937 rng(28289);
    for (int i = 0; i <= 50; ++i) {
        UpscaleSize s = base;
        if (i % 2) s.width += 1 + rng() % 32;
        if (i && i < 50 && !(i % 2)) s.output_height += 2;
        replace(i % 3 ? &dev : &other, (i && i < 50 && rng() % 2) ? UPSCALE_31 : UPSCALE_23, s);
        if (!i) first = bytes;
    }
    printf("50 changes: %llu -> %llu device bytes\n", (unsigned long long)first, (unsigned long long)bytes);
    REQUIRE(bytes == first);
    noMemory = true;
    REQUIRE(!strcmp(upscale_open(&dev, UPSCALE_23, base), "Not enough memory for upscaling"));
    REQUIRE(upscale_probe(&dev, UPSCALE_31, 1, name) && !*name);
    noMemory = false;
    closed();
    auto saved = vkGetPhysicalDeviceFormatProperties;
    vkGetPhysicalDeviceFormatProperties = refuse;
    REQUIRE(!strcmp(upscale_open(&dev, UPSCALE_31, base), "Not supported by this graphics card"));
    vkGetPhysicalDeviceFormatProperties = saved;
    closed();
    for (auto size : {UpscaleSize{0,64,128,128}, {64,0,128,128}, {64,64,63,128},
                      {64,64,128,63}, {64,64,~0u,128}, {64,64,128,~0u}}) {
        REQUIRE(!strcmp(upscale_open(&dev, UPSCALE_31, size), "Invalid upscaler size"));
        closed();
    }
    VkDev bad = dev;
    bad.queue_family = ~0u;
    REQUIRE(upscale_open(&bad, UPSCALE_23, base));
    bad = dev;
    bad.instance = VK_NULL_HANDLE;
    REQUIRE(upscale_open(&bad, UPSCALE_23, base));
    REQUIRE(!upscale_open(&dev, UPSCALE_31, base));
    REQUIRE(!strcmp(upscale_run(nullptr), "Invalid upscaler frame"));
    closed();
    UpscaleFrame valid{(VkCommandBuffer)1, (VkImage)2, (VkImage)3, (VkImage)4, (VkImage)5, 0, 0, 33, 240, 0};
    for (int fault = 0; fault < 28; ++fault) {
        auto f = valid;
        switch (fault) {
            case 0: f.commands = nullptr; break;
            case 1: f.colour = nullptr; break;
            case 2: f.depth = nullptr; break;
            case 3: f.motion = nullptr; break;
            case 4: f.output = nullptr; break;
            case 5: f.colour = f.output; break;
            case 6: f.motion = f.output; break;
            case 7: f.depth = f.output; break;
            case 8: f.colour = f.depth; break;
            case 9: f.colour = f.motion; break;
            case 10: f.depth = f.motion; break;
            case 11: f.jitter_x = NAN; break;
            case 12: f.jitter_y = INFINITY; break;
            case 13: f.milliseconds = NAN; break;
            case 14: f.milliseconds = 0; break;
            case 15: f.projection_h = INFINITY; break;
            case 16: f.projection_h = 0; break;
            case 17: f.reactive = (VkImage)6; break;
            case 18: f.transparency = (VkImage)6; break;
            case 19: f.reactive = f.transparency = (VkImage)6; break;
        }
        if (fault > 19) {
            f.reactive = (VkImage)6, f.transparency = (VkImage)7;
            const VkImage others[] = {f.colour, f.depth, f.motion, f.output};
            (fault < 24 ? f.reactive : f.transparency) = others[fault % 4];
        }
        REQUIRE(!upscale_open(&dev, UPSCALE_23, base));
        REQUIRE(!strcmp(upscale_run(&f), "Invalid upscaler frame"));
        closed();
    }
    REQUIRE(!upscale_open(&other, UPSCALE_23, base));
    vkdev_close(&other);
    closed();
}

using Pixels = std::vector<uint8_t>;
enum Mode { Normal, Forward, DepthFault, MotionFault, JitterFault, WithoutReset, OtherHistory, Fail, Lost, Probe, Refusal, EmptyMask, ReactiveMask, TransparencyMask };
struct Score {
    double quality, plain;
    Pixels cut;
    std::vector<Pixels> frames;
};

static Score draw(VkDev &dev, UpscaleVersion version, int scale, Mode mode, bool reverse) {
    const unsigned w = 128, h = 96, W = w * scale, H = h * scale;
    const int count = 24;
    Score score{};
    Gpu g{};
    g.dev = dev.device;
    g.mem = dev.memory;
    g.queue = dev.queue;
    VkCommandPoolCreateInfo pool{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pool.queueFamilyIndex = dev.queue_family;
    vk_ok(vkCreateCommandPool(g.dev, &pool, nullptr, &g.pool), "pool");
    VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    alloc.commandPool = g.pool;
    alloc.commandBufferCount = 1;
    vk_ok(vkAllocateCommandBuffers(g.dev, &alloc, &g.cmd), "commands");
    VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    vk_ok(vkCreateFence(g.dev, &fence, nullptr, &g.fence), "fence");
    begin(g);
    const auto usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    auto color = make_image(g, w, h, VK_FORMAT_R8G8B8A8_UNORM, usage);
    auto depth = make_image(g, w, h, VK_FORMAT_R32_SFLOAT, usage);
    auto motion = make_image(g, w, h, VK_FORMAT_R32G32_SFLOAT, usage);
    auto output = make_image(g, W, H, VK_FORMAT_R8G8B8A8_UNORM,
                             VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    auto c = make_buffer(g, w*h*4), z = make_buffer(g, w*h*4), m = make_buffer(g, w*h*8);
    auto read = make_buffer(g, W*H*4);
    Image masks[2];
    Buffer mask_bytes[2];
    const bool masked = mode >= EmptyMask;
    for (int i = 0; masked && i < 2; ++i) {
        masks[i] = make_image(g, w, h, VK_FORMAT_R8_UNORM, usage);
        mask_bytes[i] = make_buffer(g, w*h);
        Pixels all(w*h, mode == (i ? TransparencyMask : ReactiveMask) ? 255 : 0);
        upload(g, masks[i], mask_bytes[i], all.data(), all.size());
    }
    expectedReactive = masked ? masks[0].image : VK_NULL_HANDLE;
    expectedTransparency = masked ? masks[1].image : VK_NULL_HANDLE;
    expectedMask = {w, h};
    to_layout(g, output, VK_IMAGE_LAYOUT_GENERAL);
    conventional = mode == Forward;
    REQUIRE(!upscale_open(&dev, version, {w,h,W,H}));
    Cam previous{};
    std::mt19937 rng(78231);
    double elapsed = 0;
    for (int i = 0; i <= count; ++i) {
        bool cut = i == count;
        Cam cam = camera_at(RUN_CUT, i, count + 1, reverse);
        if (!cut && mode == OtherHistory) cam.x -= 2;
        if (reverse) cam.y += (int(rng() % 101) - 50) * .0005;
        float x = 0, y = 0;
        ffxQueryDescUpscaleGetJitterOffset jq{};
        jq.header.type = FFX_API_QUERY_DESC_TYPE_UPSCALE_GETJITTEROFFSET;
        jq.index = i;
        jq.phaseCount = 8 * scale * scale;
        jq.pOutX = &x;
        jq.pOutY = &y;
        ffx_ok(ffxQuery(nullptr, &jq.header), "jitter");
        auto low = render_low(cam, i && !cut ? previous : cam, x, y, w, h, mode == MotionFault ? -1 : 1, Original);
        previous = cam;
        if (!conventional && mode != DepthFault)
            for (unsigned b = 0; b < h; ++b)
                for (unsigned a = 0; a < w; ++a)
                    low.depth[b*w+a] = 1.0 / (trace(cam, a+.5-x, b+.5-y, w, h).z - cam.z);
        upload(g, color, c, low.color.data(), w*h*4);
        upload(g, depth, z, low.depth.data(), w*h*4);
        upload(g, motion, m, low.motion.data(), w*h*8);
        submit(g);
        UpscaleFrame frame{g.cmd, color.image, depth.image, motion.image, output.image,
                           mode == JitterFault ? -x : x, mode == JitterFault ? -y : y,
                           33, float(120 / kTanHalfFov), cut && mode != WithoutReset,
                           expectedReactive, expectedTransparency};
        auto idle = vkDeviceWaitIdle;
        dispatchFailure = (mode == Fail || mode == Lost) && i == (reverse ? 7 : 1);
        loseDuringDispatch = dispatchFailure && mode == Lost;
        expectedX = frame.jitter_x;
        expectedY = frame.jitter_y;
        expectedReset = !i || frame.reset;
        if (mode == Probe && i == 1) {
            probing = true;
            char name[32];
            REQUIRE(!upscale_probe(&dev, version == UPSCALE_23 ? UPSCALE_31 : UPSCALE_23, 1, name));
            REQUIRE(*name && contexts == 1);
            probing = false;
        }
        if (mode == Refusal && i == failFrame) armed = true;
        if (armed && failFrame == 7) vkDeviceWaitIdle = lose;
        bool control = mode == Normal && scale == 2 && i < 2;
        if (control) { calls.clear(); armed = true; }
        auto error = upscale_run(&frame);
        if (control) {
            for (auto [call, n] : calls) printf("picture %d %d %s %d\n", int(version), i, call.c_str(), n);
            armed = false;
            REQUIRE(calls["vkCreateImageView"] == (version == UPSCALE_23 ? 5 : 11));
            REQUIRE(calls.size() == 1);
        }
        if (armed) {
            vkDeviceWaitIdle = idle;
            checkRefusal(error);
            closed();
            break; // destroy the pool without submitting any of the failed picture
        }
        if (dispatchFailure) {
            REQUIRE(error && !strcmp(error, loseDuringDispatch ? "Upscaler device lost" : "Upscaler dispatch failed"));
            vkDeviceWaitIdle = idle;
            dispatchFailure = loseDuringDispatch = false;
            closed();
            printf("discard frame %d: %s\n", i, error);
            break;
        }
        REQUIRE(!error);
        VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
        barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        vkCmdPipelineBarrier(g.cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                             0, 1, &barrier, 0, nullptr, 0, nullptr);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = output.info.extent;
        vkCmdCopyImageToBuffer(g.cmd, output.image, VK_IMAGE_LAYOUT_GENERAL, read.buffer, 1, &copy);
        elapsed += submit(g);
        auto p = static_cast<uint8_t *>(read.map);
        score.frames.emplace_back(p, p + W*H*4);
        if (i == count - 1) {
            auto reference = render_reference(cam, W, H, Original, false);
            score.quality = psnr(score.frames.back(), reference, W, H);
            auto src = render_low(cam, cam, 0, 0, w, h, 0, Original);
            score.plain = psnr(bilinear_scale(src.color, w, h, scale), reference, W, H);
        }
        if (cut) score.cut = score.frames.back();
    }
    if (mode == Refusal) REQUIRE(score.frames.size() == size_t(failFrame));
    else if (mode == Fail || mode == Lost) REQUIRE(score.frames.size() == (reverse ? 7u : 1u));
    else REQUIRE(score.frames.size() == count + 1);
    if (mode == Normal) printf("submit+readback %.2f ms/frame\n", elapsed / (count+1));
    REQUIRE(!upscale_close());
    closed();
    vkDestroyCommandPool(g.dev, g.pool, nullptr);
    vkDestroyFence(g.dev, g.fence, nullptr);
    destroy(g, color); destroy(g, depth); destroy(g, motion); destroy(g, output);
    destroy(g, c); destroy(g, z); destroy(g, m); destroy(g, read);
    for (int i = 0; masked && i < 2; ++i) destroy(g, masks[i]), destroy(g, mask_bytes[i]);
    expectedReactive = expectedTransparency = VK_NULL_HANDLE;
    return score;
}

static void comparePictures(VkDev &dev, UpscaleVersion v, bool reverse) {
    for (int scale = 1; scale <= 4; ++scale) {
        if (reverse && scale != 2) continue;
        auto a = draw(dev, v, scale, Normal, reverse);
        auto b = draw(dev, v, scale, Forward, reverse);
        auto twin = draw(dev, v, scale, OtherHistory, reverse);
        printf("%s %dx reverse=%d inverted %.5f forward %.5f delta %+.5f bilinear %.5f cut identical=%d\n",
               v == UPSCALE_23 ? "2.3" : "3.1", scale, reverse, a.quality, b.quality,
               a.quality-b.quality, a.plain, a.cut == twin.cut);
        REQUIRE(fabs(a.quality - b.quality) < 0.001);
        REQUIRE(a.plain == b.plain && a.quality > a.plain);
        REQUIRE(!a.cut.empty() && a.frames.front() != twin.frames.front() && a.cut == twin.cut);
        if (scale != 2) continue;
        auto repeat = draw(dev, v, scale, Probe, reverse);
        for (size_t i = 0; i < a.frames.size(); ++i)
            if (a.frames[i] != repeat.frames[i]) {
                const auto &p = a.frames[i], &q = repeat.frames[i];
                size_t j = std::mismatch(p.begin(), p.end(), q.begin()).first - p.begin();
                die(1, "random twin differs at frame %zu byte %zu: %u vs %u", i, j, p[j], q[j]);
            }
        // An empty mask is no mask; each of the two alone reaches the library and changes the picture.
        REQUIRE(draw(dev, v, scale, EmptyMask, reverse).frames == a.frames);
        auto reactive = draw(dev, v, scale, ReactiveMask, reverse), transparency = draw(dev, v, scale, TransparencyMask, reverse);
        REQUIRE(reactive.frames != a.frames && transparency.frames != a.frames && reactive.frames != transparency.frames);
        printf("masks: empty = none; full reactive %.5f dB, full transparency %.5f dB, none %.5f dB\n", reactive.quality, transparency.quality, a.quality);
        auto missed = draw(dev, v, scale, WithoutReset, reverse);
        REQUIRE(a.cut != missed.cut);
        puts("RED missing reset: different cut pixels");
        for (auto fault : {DepthFault, MotionFault, JitterFault}) {
            auto bad = draw(dev, v, scale, fault, reverse);
            size_t i = 0;
            while (i < a.frames.size() && a.frames[i] == bad.frames[i]) ++i;
            REQUIRE(i < a.frames.size());
            if (fault == DepthFault) REQUIRE(fabs(bad.quality - b.quality) > 0.001);
            else REQUIRE(a.quality - bad.quality > 3);
            printf("RED wrong %s at frame %zu, %.5f vs %.5f dB\n",
                   fault == DepthFault ? "depth" : fault == MotionFault ? "motion" : "jitter", i, bad.quality, a.quality);
        }
        draw(dev, v, scale, Fail, reverse);
        draw(dev, v, scale, Lost, reverse);
    }
}

static const char *timedProbe(VkDev *dev, UpscaleVersion version, int inputs, char *name) {
    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    auto error = upscale_probe(dev, version, inputs, name);
    double ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    std::printf("probe FSR %s %s %.3f ms\n", version == UPSCALE_23 ? "2.3" : "3.1", error ? error : name, ms);
    return error;
}

// Same writes with and without a menu probe must give identical VRAM on every pass.
static void menu(bool cpu) {
    // No dispatch or history comparison here. Device-local memory need not be host visible.
    clearTestMemory = false;
    std::mt19937 random(20261226);
    unsigned previous = 0;
    pc_option_set_running(PC_OPT_RENDERER, 1);
    pc_option_start();
    for (int pass = 0; pass <= 10; ++pass) {
        char err[512]{};
        REQUIRE(!vkback_start(1, err, sizeof(err)));
        VkDev *dev;
        unsigned generation;
        REQUIRE(vkback_upscaler(&dev, &generation) && dev && gpu_vk_on(dev));
        REQUIRE(generation && generation != previous);
        previous = generation;
        auto type = dev->props.deviceType;
        REQUIRE(cpu ? type == VK_PHYSICAL_DEVICE_TYPE_CPU :
                      type == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU || type == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU);
        u16 input[256], reference[256], result[256];
        for (auto &pixel : input) pixel = random();
        unsigned x = random() % 1009, y = random() % 497;
        REQUIRE(vkback_write(x, y, 16, 16, input) && vkback_read(x, y, 16, 16, reference));
        REQUIRE(vkback_write(x, y, 16, 16, input));
        int before = created;
        pc_option_probe(dev, timedProbe);
        REQUIRE(created == before + 2 && destroyed == created);
        closed();
        auto values = pc_option_row(PC_OPT_UPSCALER)->values;
        REQUIRE(!strcmp(values[2].text, "FSR 2.3.4") && !strcmp(values[3].text, "FSR 3.1.6"));
        for (int i : {2, 3})
            REQUIRE(!strcmp(pc_option_value_reason(PC_OPT_UPSCALER, i), "Needs depth and motion data"));
        queryFault = 1;
        pc_option_probe(dev, timedProbe);
        queryFault = 0;
        closed();
        for (int i : {2, 3})
            REQUIRE(!strcmp(pc_option_value_reason(PC_OPT_UPSCALER, i), "Not supported by this graphics card"));
        REQUIRE(vkback_read(x, y, 16, 16, result));
        for (int i = 0; i < 256; ++i) {
            if (reference[i] != input[i] || reference[i] != result[i]) {
                std::fprintf(stderr, "pass %d pixel %d: wrote %x twin %x probe %x\n", pass, i, input[i], reference[i], result[i]);
                std::exit(1);
            }
        }
        std::printf("pass %d %s: %d contexts released, VRAM identical\n", pass, vkback_device(), destroyed);
        vkback_inject_failure("device lost");
        REQUIRE(vkback_upscaler(&dev, &generation) && !dev && !generation);
        pc_option_probe(dev, timedProbe);
        REQUIRE(created == before + 2);
        vkback_stop();
        closed();
    }
}

static void open_card(VkDev *dev, bool announce) {
    char err[512]{};
    /* Exit 2: no graphics card, so nothing was tested. A failed check is exit 1. */
    if (vkdev_open(dev, VK_FORMAT_R8G8B8A8_UNORM, nullptr, err, sizeof(err))) {
        std::fprintf(stderr, "pc_fsr_link_test: NO CARD: Vulkan does not start here: %s\n", err);
        std::exit(2);
    }
    if (dev->props.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU) {
        std::fprintf(stderr, "pc_fsr_link_test: NO CARD: the Vulkan device here is a software driver, %s\n", dev->props.deviceName);
        vkdev_close(dev);
        std::exit(2);
    }
    if (announce)
        std::fprintf(stderr, "pc_fsr_link_test: device %s\n", dev->props.deviceName); /* read by reactive_unit.sh */
}

int main(int argc, char **argv) {
    setbuf(stdout, nullptr);
    if (argc == 2 && (!strcmp(argv[1], "menu-cpu") || !strcmp(argv[1], "menu-gpu"))) {
        menu(!strcmp(argv[1], "menu-cpu"));
        return 0;
    }
    /* Device-local memory on a real graphics card need not be host visible. */
    clearTestMemory = false;
    if (argc != 1) {
        REQUIRE(argc == 6);
        VkDev dev{};
        open_card(&dev, false);
        REQUIRE(!strcmp(argv[1], "23") || !strcmp(argv[1], "31"));
        REQUIRE(!strcmp(argv[5], "d") || !strcmp(argv[5], "h") || !strcmp(argv[5], "l"));
        auto v = *argv[1] == '2' ? UPSCALE_23 : UPSCALE_31;
        failFrame = number(argv[2]);
        target = argv[3];
        ordinal = number(argv[4]);
        REQUIRE(failFrame >= -3 && failFrame <= 7 && ordinal > 0);
        if (*argv[5] == 'l') refusal = VK_ERROR_DEVICE_LOST;
        if (*argv[5] == 'h') refusal = VK_ERROR_OUT_OF_HOST_MEMORY;
        UpscaleSize size{64,64,128,128};
        if (failFrame >= 0) draw(dev, v, 2, Refusal, true);
        else if (failFrame == -3) {
            REQUIRE(!upscale_open(&dev, v, size));
            armed = true;
            checkRefusal(upscale_close());
        }
        else {
            char name[32] = "stale";
            armed = true;
            auto error = failFrame == -1 ? upscale_open(&dev, v, size) : upscale_probe(&dev, v, 1, name);
            if (failFrame == -2) REQUIRE(!*name);
            checkRefusal(error);
        }
        closed();
        REQUIRE(!upscale_open(&dev, v, size));
        REQUIRE(!upscale_close());
        closed();
        vkdev_close(&dev);
        return 0;
    }
    controls();
    print_change(23, {}); print_change(24, {}); puts("");
    disconnected();
    ffx_loader_open(reinterpret_cast<VkInstance>(1), missing);
    disconnected();
    for (int pass = 0; pass < 2; ++pass) {
        VkDev dev{}, other{};
        open_card(&dev, pass == 0);
        printf("GPU %s, after loss %d\n", dev.props.deviceName, pass);
        open_card(&other, false);
        if (pass) std::swap(dev, other);
        if (!pass) for (auto v : {UPSCALE_23, UPSCALE_31}) {
            calls.clear();
            armed = true;
            REQUIRE(!upscale_open(&dev, v, {64,64,128,128}));
            armed = false;
            REQUIRE(!upscale_close());
            closed();
            for (auto [call, n] : calls) printf("control %s %s %d\n", v == UPSCALE_23 ? "23" : "31", call.c_str(), n);
            REQUIRE(calls == expectedOpen(v));
        }
        if (!pass) changes(dev, other);
        else vkdev_close(&other);
        REQUIRE(ffx_loader_ready());
        directKit = true;
        exercise(dev);
        directKit = false;
        closed();
        for (auto v : {UPSCALE_23, UPSCALE_31}) comparePictures(dev, v, pass);
        if (!pass) vkDeviceWaitIdle = lose;
        vkdev_close(&dev);
        REQUIRE(lost);
        disconnected();
    }
    puts("upscale: PASS");
}
