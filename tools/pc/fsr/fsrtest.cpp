// fsrtest: the proof that AMD's FSR 3.1 and FSR 2.3, built from source by tools/pc/fsr_sdk.py, upscale frames on this
// machine's Vulkan (docs/design-2.0/upscalers-plan.md). Not part of pc_game; written by this project.
//
// The frames are synthetic and made here on the CPU by a small ray caster (a checkered floor, a striped wall and a
// sphere; no game data): colour, depth, motion vectors and the sub-pixel jitter, as a renderer would hand them over.
// Each version upscales four runs 2x and the result is scored as PSNR against the same view drawn natively at the
// output size (16 samples per pixel), next to plain bilinear scaling of an unjittered low picture:
//   moving   the camera moves each frame, true motion vectors      must beat bilinear
//   static   the camera stands still (jitter only)                 must beat bilinear
//   cut      the view jumps on the last frame, reset flag set      must beat the same cut without the flag
//   wrongmv  as `moving` with the motion vectors negated           must score worse than `moving` (negative control)
//
//   fsrtest [--device cpu|gpu|any|N] [--frames N] [--size WxH] [--list]
// --device: `gpu` takes the first discrete or integrated GPU and fails when there is none, `cpu` the first software
// driver, `any` (default) a GPU if there is one, N the Nth device of --list. Prints the device, per-run times and
// scores, then `fsrtest: PASS` (exit 0) or the failed checks (exit 1). Exit 2: usage, no Vulkan, no such device.
#include <vulkan/vulkan.h>

#include "ffx_api.h"
#include "ffx_upscale.h"
#include "vk/ffx_api_vk.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

// ------------------------------------------------------------------------------------------------ small helpers

[[noreturn]] static void die(int code, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "fsrtest: error: ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    exit(code);
}

static void vk_ok(VkResult r, const char *what)
{
    if (r != VK_SUCCESS)
        die(1, "%s failed (VkResult %d)", what, (int)r);
}

static void ffx_ok(ffxReturnCode_t r, const char *what)
{
    if (r != FFX_API_RETURN_OK)
        die(1, "%s failed (FFX return code %u)", what, (unsigned)r);
}

static double now_ms()
{
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

static void ffx_message(uint32_t type, const wchar_t *message)
{
    fprintf(stderr, "fsrtest: FFX %s: %ls\n", type == FFX_API_MESSAGE_TYPE_ERROR ? "error" : "warning", message);
}

// ------------------------------------------------------------------------------------------------ the synthetic scene

static const double kTanHalfFov = 0.57735026918962576; // tan(30 degrees): a 60 degree vertical field of view
static const double kFovY = 1.0471975511965976;
static const double kNear = 0.1, kFar = 100.0;

struct Cam
{
    double x, y, z; // looks along +z, y up
};

struct Hit
{
    double x, y, z; // world position
    float r, g, b;
};

static int ifloor(double v)
{
    return (int)std::floor(v);
}

static double frac(double v)
{
    return v - std::floor(v);
}

// The surface a ray through screen position (sx, sy), in pixels of a w x h picture with y down, hits first.
static Hit trace(const Cam &c, double sx, double sy, int w, int h)
{
    const double aspect = (double)w / h;
    const double dx = (2.0 * sx / w - 1.0) * kTanHalfFov * aspect, dy = (1.0 - 2.0 * sy / h) * kTanHalfFov; // dz = 1: t is view depth
    Hit hit{};
    double best = 12.0 - c.z; // the wall z = 12
    int what = 0;
    if (dy < 0.0)
    {
        double t = -c.y / dy; // the floor y = 0
        if (t < best)
        {
            best = t;
            what = 1;
        }
    }
    {
        const double ox = c.x - 0.6, oy = c.y - 1.0, oz = c.z - 6.0; // the sphere: centre (0.6, 1, 6), radius 1
        const double a = dx * dx + dy * dy + 1.0, b = 2.0 * (ox * dx + oy * dy + oz), cc = ox * ox + oy * oy + oz * oz - 1.0;
        const double disc = b * b - 4.0 * a * cc;
        if (disc > 0.0)
        {
            double t = (-b - std::sqrt(disc)) / (2.0 * a);
            if (t > kNear && t < best)
            {
                best = t;
                what = 2;
            }
        }
    }
    hit.x = c.x + best * dx;
    hit.y = c.y + best * dy;
    hit.z = c.z + best;
    if (what == 0)
    {
        bool band = (ifloor((hit.x * 0.9 + hit.y * 0.5) * 6.0) & 1) != 0;
        hit.r = band ? 0.15f : 0.90f;
        hit.g = band ? 0.40f : 0.85f;
        hit.b = band ? 0.70f : 0.30f;
        if (frac(hit.y * 2.0) < 0.06)
            hit.r = hit.g = hit.b = 1.0f;
    }
    else if (what == 1)
    {
        bool cell = ((ifloor(hit.x * 2.0) + ifloor(hit.z * 2.0)) & 1) != 0;
        hit.r = cell ? 0.85f : 0.20f;
        hit.g = cell ? 0.80f : 0.25f;
        hit.b = cell ? 0.70f : 0.30f;
        if (frac(hit.x) < 0.05)
        {
            hit.r = 0.9f;
            hit.g = 0.1f;
            hit.b = 0.1f;
        }
    }
    else
    {
        const double nx = hit.x - 0.6, ny = hit.y - 1.0, nz = hit.z - 6.0;
        bool cell = ((ifloor(std::atan2(nz, nx) * 8.0 / 3.14159265358979) + ifloor(std::asin(ny < -1 ? -1 : ny > 1 ? 1 : ny) * 8.0 / 3.14159265358979)) & 1) != 0;
        hit.r = cell ? 0.80f : 0.95f;
        hit.g = cell ? 0.20f : 0.95f;
        hit.b = cell ? 0.20f : 0.95f;
    }
    return hit;
}

enum class Colour { Raw, Flags, Linear };
enum Picture { Original, Tiles, Night, Lamps, Steps };
static const char *const pictures[] = {"original", "tiles", "night", "lamps", "steps"};

static double decode(double s)
{
    return s <= 0.04045 ? s / 12.92 : std::pow((s + 0.055) / 1.055, 2.4);
}

static double encode(double l)
{
    return l <= 0.0031308 ? 12.92 * l : 1.055 * std::pow(l, 1.0 / 2.4) - 0.055;
}

static uint8_t display_byte(float l)
{
    if (!std::isfinite(l))
        die(1, "non-finite linear pixel");
    return (uint8_t)std::lround(255 * encode(std::clamp(l, 0.f, 1.f)));
}

// Screen-space dither stays fixed under jitter. Each native pixel has one
// dither phase, including all 16 coverage samples in the reference.
static Hit picture_at(Picture picture, const Cam &cam, double sx, double sy, int w, int h)
{
    Hit p = trace(cam, sx, sy, w, h);
    if (picture == Original)
        return p;
    if (picture == Night)
    {
        p.r *= 0.09f;
        p.g *= 0.13f;
        p.b *= 0.22f;
    }
    if (picture == Lamps)
    {
        bool lit = frac(p.x * 1.5) < 0.11 && frac((p.y + p.z) * 2) < 0.55;
        p.r = lit ? 1.f : p.r * 0.04f;
        p.g = lit ? 0.91f : p.g * 0.06f;
        p.b = lit ? 0.58f : p.b * 0.08f;
    }
    if (picture == Steps)
    {
        float ramp = (float)frac(p.x * 0.3 + p.z * 0.2);
        p.r *= ramp;
        p.g *= ramp;
        p.b *= ramp;
    }
    if (picture == Night || picture == Steps)
    {
        static constexpr int matrix[] = {-4,0,-3,1, 2,-2,3,-1, -3,1,-4,0, 3,-1,2,-2};
        int bias = matrix[4 * ((int)sy & 3) + ((int)sx & 3)];
        for (float *c : {&p.r, &p.g, &p.b})
            *c = (std::clamp((int)std::lround(*c * 255) + bias, 0, 255) >> 3) / 31.f;
    }
    return p;
}

static double average(double sum, bool linear)
{
    return linear ? encode(sum / 16) : sum / 16;
}

struct LowFrame
{
    std::vector<uint8_t> color; // RGBA8
    std::vector<float> depth;   // 0 at the near plane, 1 at the far plane
    std::vector<float> motion;  // x, y in pixels: where the surface was last frame minus where it is now
};

// One frame as a renderer hands it to the upscaler. The jitter (jx, jy) moves the picture by that many pixels, so the
// pixel centre samples the unjittered position (x + 0.5 - jx, y + 0.5 - jy). `mvScale` scales the motion vectors
// (1 = true, -1 = the negative control, 0 = none).
static LowFrame render_low(const Cam &cam, const Cam &prev, double jx, double jy, int w, int h, double mvScale, Picture picture)
{
    LowFrame f;
    f.color.resize((size_t)w * h * 4);
    f.depth.resize((size_t)w * h);
    f.motion.resize((size_t)w * h * 2);
    const double aspect = (double)w / h;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
        {
            const double sx = x + 0.5 - jx, sy = y + 0.5 - jy;
            Hit hit = picture_at(picture, cam, sx, sy, w, h);
            size_t i = (size_t)y * w + x;
            f.color[i * 4 + 0] = (uint8_t)std::lround(hit.r * 255.0f);
            f.color[i * 4 + 1] = (uint8_t)std::lround(hit.g * 255.0f);
            f.color[i * 4 + 2] = (uint8_t)std::lround(hit.b * 255.0f);
            f.color[i * 4 + 3] = 255;
            const double vz = hit.z - cam.z;
            f.depth[i] = (float)(kFar / (kFar - kNear) * (1.0 - kNear / vz));
            const double pz = hit.z - prev.z;
            const double px = ((hit.x - prev.x) / (pz * kTanHalfFov * aspect) + 1.0) * 0.5 * w;
            const double py = (1.0 - (hit.y - prev.y) / (pz * kTanHalfFov)) * 0.5 * h;
            f.motion[i * 2 + 0] = (float)((px - sx) * mvScale);
            f.motion[i * 2 + 1] = (float)((py - sy) * mvScale);
        }
    return f;
}

// The same view drawn natively at w x h with 4 x 4 samples per pixel: the picture the upscaler should reach.
static std::vector<float> render_reference(const Cam &cam, int w, int h, Picture picture, bool linear)
{
    std::vector<float> out((size_t)w * h * 3);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
        {
            double r = 0, g = 0, b = 0;
            for (int j = 0; j < 4; j++)
                for (int i = 0; i < 4; i++)
                {
                    Hit hit = picture_at(picture, cam, x + (i + 0.5) / 4.0, y + (j + 0.5) / 4.0, w, h);
                    r += linear ? decode(hit.r) : hit.r;
                    g += linear ? decode(hit.g) : hit.g;
                    b += linear ? decode(hit.b) : hit.b;
                }
            size_t o = ((size_t)y * w + x) * 3;
            out[o] = (float)average(r, linear);
            out[o + 1] = (float)average(g, linear);
            out[o + 2] = (float)average(b, linear);
        }
    return out;
}

// Plain bilinear 2x scaling of an RGBA8 picture (pixel centres at half positions, edges clamped), as RGBA8.
static std::vector<uint8_t> bilinear_scale(const std::vector<uint8_t> &src, int w, int h, int scale = 2)
{
    std::vector<uint8_t> out((size_t)w * scale * h * scale * 4);
    for (int y = 0; y < h * scale; y++)
        for (int x = 0; x < w * scale; x++)
        {
            double fx = (x + 0.5) / scale - 0.5, fy = (y + 0.5) / scale - 0.5;
            int x0 = ifloor(fx), y0 = ifloor(fy);
            double ax = fx - x0, ay = fy - y0;
            auto at = [&](int xx, int yy, int ch) {
                xx = xx < 0 ? 0 : xx >= w ? w - 1 : xx;
                yy = yy < 0 ? 0 : yy >= h ? h - 1 : yy;
                return (double)src[((size_t)yy * w + xx) * 4 + ch];
            };
            for (int ch = 0; ch < 4; ch++)
            {
                double v = (at(x0, y0, ch) * (1 - ax) + at(x0 + 1, y0, ch) * ax) * (1 - ay) + (at(x0, y0 + 1, ch) * (1 - ax) + at(x0 + 1, y0 + 1, ch) * ax) * ay;
                out[((size_t)y * w * scale + x) * 4 + ch] = (uint8_t)std::lround(v);
            }
        }
    return out;
}

// Peak signal-to-noise ratio in dB over red, green and blue of an RGBA8 picture against a float reference.
static double psnr(const std::vector<uint8_t> &rgba, const std::vector<float> &ref, int w, int h)
{
    double sum = 0;
    for (size_t i = 0; i < (size_t)w * h; i++)
        for (int ch = 0; ch < 3; ch++)
        {
            double d = rgba[i * 4 + ch] / 255.0 - ref[i * 3 + ch];
            sum += d * d;
        }
    double mse = sum / ((double)w * h * 3);
    return mse <= 1e-12 ? 120.0 : 10.0 * std::log10(1.0 / mse);
}

// ------------------------------------------------------------------------------------------------ Vulkan

struct Gpu
{
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice phys = VK_NULL_HANDLE;
    VkPhysicalDeviceProperties props{};
    VkPhysicalDeviceMemoryProperties mem{};
    VkDevice dev = VK_NULL_HANDLE;
    uint32_t family = 0;
    VkQueue queue = VK_NULL_HANDLE;
    VkCommandPool pool = VK_NULL_HANDLE;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;
};

struct Image
{
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageCreateInfo info{};
    VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;
};

struct Buffer
{
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    void *map = nullptr;
    VkDeviceSize size = 0;
};

static const char *device_type(VkPhysicalDeviceType t)
{
    switch (t)
    {
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
        return "discrete GPU";
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
        return "integrated GPU";
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
        return "virtual GPU";
    case VK_PHYSICAL_DEVICE_TYPE_CPU:
        return "CPU (software driver)";
    default:
        return "other";
    }
}

static bool is_real_gpu(VkPhysicalDeviceType t)
{
    return t == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU || t == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU;
}

static uint32_t memory_type(const Gpu &g, uint32_t bits, VkMemoryPropertyFlags want)
{
    for (uint32_t i = 0; i < g.mem.memoryTypeCount; i++)
        if ((bits & (1u << i)) && (g.mem.memoryTypes[i].propertyFlags & want) == want)
            return i;
    die(1, "no memory type with properties %#x", (unsigned)want);
}

static void begin(Gpu &g)
{
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vk_ok(vkBeginCommandBuffer(g.cmd, &bi), "vkBeginCommandBuffer");
}

// Ends the command buffer, runs it to completion and opens it again. Returns the wall time of submit and wait in ms.
static double submit(Gpu &g)
{
    vk_ok(vkEndCommandBuffer(g.cmd), "vkEndCommandBuffer");
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1;
    si.pCommandBuffers = &g.cmd;
    double t0 = now_ms();
    vk_ok(vkQueueSubmit(g.queue, 1, &si, g.fence), "vkQueueSubmit");
    vk_ok(vkWaitForFences(g.dev, 1, &g.fence, VK_TRUE, 600ull * 1000 * 1000 * 1000), "vkWaitForFences");
    double t1 = now_ms();
    vk_ok(vkResetFences(g.dev, 1, &g.fence), "vkResetFences");
    vk_ok(vkResetCommandBuffer(g.cmd, 0), "vkResetCommandBuffer");
    begin(g);
    return t1 - t0;
}

static void to_layout(Gpu &g, Image &img, VkImageLayout layout)
{
    if (img.layout == layout)
        return;
    VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.srcAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    b.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    b.oldLayout = img.layout;
    b.newLayout = layout;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = img.image;
    b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdPipelineBarrier(g.cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
    img.layout = layout;
}

static Image make_image(Gpu &g, int w, int h, VkFormat format, VkImageUsageFlags usage)
{
    Image img;
    img.info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    img.info.imageType = VK_IMAGE_TYPE_2D;
    img.info.format = format;
    img.info.extent = {(uint32_t)w, (uint32_t)h, 1};
    img.info.mipLevels = 1;
    img.info.arrayLayers = 1;
    img.info.samples = VK_SAMPLE_COUNT_1_BIT;
    img.info.tiling = VK_IMAGE_TILING_OPTIMAL;
    img.info.usage = usage;
    img.info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    img.info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    vk_ok(vkCreateImage(g.dev, &img.info, nullptr, &img.image), "vkCreateImage");
    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(g.dev, img.image, &req);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = memory_type(g, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    vk_ok(vkAllocateMemory(g.dev, &ai, nullptr, &img.memory), "vkAllocateMemory (image)");
    vk_ok(vkBindImageMemory(g.dev, img.image, img.memory, 0), "vkBindImageMemory");
    return img;
}

static Buffer make_buffer(Gpu &g, VkDeviceSize size)
{
    Buffer b;
    b.size = size;
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = size;
    bi.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vk_ok(vkCreateBuffer(g.dev, &bi, nullptr, &b.buffer), "vkCreateBuffer");
    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(g.dev, b.buffer, &req);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = memory_type(g, req.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    vk_ok(vkAllocateMemory(g.dev, &ai, nullptr, &b.memory), "vkAllocateMemory (buffer)");
    vk_ok(vkBindBufferMemory(g.dev, b.buffer, b.memory, 0), "vkBindBufferMemory");
    vk_ok(vkMapMemory(g.dev, b.memory, 0, size, 0, &b.map), "vkMapMemory");
    return b;
}

static void destroy(Gpu &g, Image &img)
{
    vkDestroyImage(g.dev, img.image, nullptr);
    vkFreeMemory(g.dev, img.memory, nullptr);
}

static void destroy(Gpu &g, Buffer &b)
{
    vkDestroyBuffer(g.dev, b.buffer, nullptr);
    vkFreeMemory(g.dev, b.memory, nullptr);
}

static void upload(Gpu &g, Image &img, Buffer &staging, const void *data, size_t bytes)
{
    if (bytes > staging.size)
        die(1, "staging buffer too small");
    memcpy(staging.map, data, bytes);
    to_layout(g, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    VkBufferImageCopy c{};
    c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    c.imageExtent = img.info.extent;
    vkCmdCopyBufferToImage(g.cmd, staging.buffer, img.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
    to_layout(g, img, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}

#ifndef MML_UPSCALE_TEST
static std::vector<std::string> list_devices(Gpu &g, std::vector<VkPhysicalDevice> &devices)
{
    uint32_t n = 0;
    vk_ok(vkEnumeratePhysicalDevices(g.instance, &n, nullptr), "vkEnumeratePhysicalDevices");
    devices.resize(n);
    if (n)
        vk_ok(vkEnumeratePhysicalDevices(g.instance, &n, devices.data()), "vkEnumeratePhysicalDevices");
    std::vector<std::string> lines;
    for (uint32_t i = 0; i < n; i++)
    {
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(devices[i], &p);
        char buf[512];
        snprintf(buf, sizeof buf, "%u: %s [%s], Vulkan %u.%u.%u, driver %u.%u.%u", i, p.deviceName, device_type(p.deviceType), VK_API_VERSION_MAJOR(p.apiVersion),
                 VK_API_VERSION_MINOR(p.apiVersion), VK_API_VERSION_PATCH(p.apiVersion), VK_API_VERSION_MAJOR(p.driverVersion), VK_API_VERSION_MINOR(p.driverVersion),
                 VK_API_VERSION_PATCH(p.driverVersion));
        lines.push_back(buf);
    }
    return lines;
}

static void open_gpu(Gpu &g, const std::string &want, bool listOnly)
{
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "fsrtest";
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkResult r = vkCreateInstance(&ici, nullptr, &g.instance);
    if (r != VK_SUCCESS)
        die(2, "no Vulkan 1.3 instance (VkResult %d): is a Vulkan driver installed?", (int)r);
    std::vector<VkPhysicalDevice> devices;
    std::vector<std::string> lines = list_devices(g, devices);
    if (listOnly)
    {
        for (auto &l : lines)
            printf("%s\n", l.c_str());
        exit(devices.empty() ? 2 : 0);
    }
    int pick = -1;
    auto first = [&](bool gpu) {
        for (size_t i = 0; i < devices.size(); i++)
        {
            VkPhysicalDeviceProperties p;
            vkGetPhysicalDeviceProperties(devices[i], &p);
            if (gpu ? is_real_gpu(p.deviceType) : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU)
                return (int)i;
        }
        return -1;
    };
    if (want == "gpu")
        pick = first(true);
    else if (want == "cpu")
        pick = first(false);
    else if (want == "any")
        pick = first(true) >= 0 ? first(true) : devices.empty() ? -1 : 0;
    else
    {
        char *end = nullptr;
        long n = strtol(want.c_str(), &end, 10);
        if (want.empty() || *end || n < 0)
            die(2, "--device takes cpu, gpu, any or a device number, not '%s'", want.c_str());
        pick = n < (long)devices.size() ? (int)n : -1;
    }
    if (pick < 0)
    {
        for (auto &l : lines)
            fprintf(stderr, "fsrtest: device %s\n", l.c_str());
        die(2, "no Vulkan device for --device %s (%zu device(s) found)", want.c_str(), devices.size());
    }
    g.phys = devices[pick];
    vkGetPhysicalDeviceProperties(g.phys, &g.props);
    vkGetPhysicalDeviceMemoryProperties(g.phys, &g.mem);
    printf("fsrtest: device %s\n", lines[pick].c_str());
    if (g.props.apiVersion < VK_API_VERSION_1_3)
        die(2, "the device offers Vulkan %u.%u; this test needs 1.3", VK_API_VERSION_MAJOR(g.props.apiVersion), VK_API_VERSION_MINOR(g.props.apiVersion));

    uint32_t nq = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(g.phys, &nq, nullptr);
    std::vector<VkQueueFamilyProperties> q(nq);
    vkGetPhysicalDeviceQueueFamilyProperties(g.phys, &nq, q.data());
    int family = -1;
    for (uint32_t i = 0; i < nq && family < 0; i++)
        if (q[i].queueFlags & VK_QUEUE_COMPUTE_BIT)
            family = (int)i;
    if (family < 0)
        die(1, "the device has no compute queue");
    g.family = (uint32_t)family;

    // every feature the device has is switched on: the kit's backend asks the physical device what it can do and
    // then uses it (16-bit floats, subgroup size control), so the device must have it enabled
    VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    VkPhysicalDeviceVulkan11Features f11{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    f2.pNext = &f11;
    f11.pNext = &f12;
    f12.pNext = &f13;
    vkGetPhysicalDeviceFeatures2(g.phys, &f2);
    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueFamilyIndex = g.family;
    qci.queueCount = 1;
    qci.pQueuePriorities = &prio;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.pNext = &f2;
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    vk_ok(vkCreateDevice(g.phys, &dci, nullptr, &g.dev), "vkCreateDevice");
    vkGetDeviceQueue(g.dev, g.family, 0, &g.queue);
    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pci.queueFamilyIndex = g.family;
    vk_ok(vkCreateCommandPool(g.dev, &pci, nullptr, &g.pool), "vkCreateCommandPool");
    VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = g.pool;
    cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = 1;
    vk_ok(vkAllocateCommandBuffers(g.dev, &cai, &g.cmd), "vkAllocateCommandBuffers");
    VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    vk_ok(vkCreateFence(g.dev, &fci, nullptr, &g.fence), "vkCreateFence");
    begin(g);
}

#endif
// ------------------------------------------------------------------------------------------------ one run

enum RunKind
{
    RUN_MOVING,
    RUN_STATIC,
    RUN_CUT,
    RUN_CUT_NO_RESET,
    RUN_WRONG_MV,
    RUN_COUNT
};
static const char *const kRunNames[RUN_COUNT] = {"moving", "static", "cut", "cut-noreset", "wrongmv"};

// Adjacent-frame mean absolute RGB difference in display code values.
static double change(const std::vector<uint8_t> &a, const std::vector<uint8_t> &b)
{
    double sum = 0;
    for (size_t i = 0; i < a.size(); i++)
        if (i % 4 != 3)
            sum += std::abs(a[i] - b[i]);
    return sum / (a.size() / 4 * 3);
}

// Pair i compares frames i and i+1. Keep the same first seven pairs
// even in longer runs so the start-up figure is comparable too.
struct Flicker
{
    double startup = 0, settled = 0;
};

static Flicker windows(const std::vector<double> &pairs, int frames)
{
    if (frames < 2 || pairs.size() != size_t(frames - 1))
        die(1, "incomplete still pairs");
    Flicker f;
    const int first = frames < 8 ? frames - 1 : 7;
    for (int i = 0; i < first; ++i)
        f.startup += pairs[i];
    f.startup /= first;
    if (frames >= 24)
        for (int i = frames - 9; i < frames - 1; ++i)
            f.settled += pairs[i] / 8;
    return f;
}

static void print_change(int frames, Flicker f)
{
    printf(" start-up %.4f", f.startup);
    if (frames >= 24)
        printf(" settled %.4f", f.settled);
    else
        printf(" no settled window");
}

static void controls()
{
    if (display_byte(0.18f) != 118 || std::abs(decode(0.5) - 0.21404114) > 1e-7)
        die(1, "sRGB transfer mismatch");
    // Eight white and eight black samples. Both sums are 8.
    if (average(8, false) != 0.5 || std::abs(average(8, true) - 0.73535698) > 1e-7)
        die(1, "reference light mismatch");
    if (change({0,0,0,255, 1,2,3,0}, {0,0,0,0, 1,2,9,0}) != 1)
        die(1, "flicker mismatch");
    // Distinct sentinels at both ends and immediately before the tail.
    const auto shortRun = windows({9}, 2);
    const auto a = windows({1,2,3,4,5,6,70, 8,9,10,11,12,13,14,15,16,17,18,19,20,21,22}, 23);
    const auto b = windows({1,2,3,4,5,6,7,8,9,10,11,12,13,14,80, 1,2,3,4,5,6,7,8}, 24);
    if (shortRun.startup != 9 || shortRun.settled != 0 ||
        a.startup != 13 || a.settled != 0 || b.startup != 4 || b.settled != 4.5)
        die(1, "still window mismatch");
}

struct RunResult
{
    double light = 0, bilinearLight = 0;
    std::vector<double> pairs;
    double psnr = 0, bilinear = 0; // the last frame against its native picture
    double createMs = 0, firstMs = 0, laterMs = 0;
    uint64_t gpuBytes = 0;
};

static Cam camera_at(RunKind kind, int frame, int frames, bool reverse)
{
    Cam c{0.0, 1.5, 0.0};
    if (kind == RUN_STATIC)
        return c;
    c.x += (reverse ? -0.055 : 0.03) * frame;
    c.z += (reverse ? -0.015 : 0.04) * frame;
    if ((kind == RUN_CUT || kind == RUN_CUT_NO_RESET) && frame == frames - 1)
    {
        c.x = reverse ? 1.4 : -2.5; // another place altogether
        c.y = 2.2;
        c.z = 1.5;
    }
    return c;
}

#ifndef MML_UPSCALE_TEST
static RunResult run(Gpu &g, uint64_t versionId, RunKind kind, int frames, int w, int h,
                     Picture picture, Colour colour, bool reverse, std::vector<uint8_t> &baseline)
{
    const int W = w * 2, H = h * 2;
    RunResult res;
    VkDeviceContext devctx{g.dev, g.phys, vkGetDeviceProcAddr};

    ffxCreateBackendVKDesc backend{};
    backend.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK;
    backend.deviceContext = devctx;
    ffxOverrideVersion version{};
    version.header.type = FFX_API_DESC_TYPE_OVERRIDE_VERSION;
    version.versionId = versionId;
    ffxCreateContextDescUpscale create{};
    create.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
    create.flags = colour == Colour::Flags ? FFX_UPSCALE_ENABLE_NON_LINEAR_COLORSPACE : 0;
    create.maxRenderSize = {(uint32_t)w, (uint32_t)h};
    create.maxUpscaleSize = {(uint32_t)W, (uint32_t)H};
    create.fpMessage = ffx_message;
    create.header.pNext = &backend.header;
    backend.header.pNext = &version.header;
    ffxContext ctx = nullptr;
    double t0 = now_ms();
    ffx_ok(ffxCreateContext(&ctx, &create.header, nullptr), "ffxCreateContext");
    res.createMs = now_ms() - t0;

    FfxApiEffectMemoryUsage usage{};
    ffxQueryDescUpscaleGetGPUMemoryUsage mq{};
    mq.header.type = FFX_API_QUERY_DESC_TYPE_UPSCALE_GPU_MEMORY_USAGE;
    mq.gpuMemoryUsageUpscaler = &usage;
    if (ffxQuery(&ctx, &mq.header) == FFX_API_RETURN_OK)
        res.gpuBytes = usage.totalUsageInBytes;

    int phases = 0;
    ffxQueryDescUpscaleGetJitterPhaseCount pq{};
    pq.header.type = FFX_API_QUERY_DESC_TYPE_UPSCALE_GETJITTERPHASECOUNT;
    pq.renderWidth = (uint32_t)w;
    pq.displayWidth = (uint32_t)W;
    pq.pOutPhaseCount = &phases;
    ffx_ok(ffxQuery(&ctx, &pq.header), "ffxQuery(jitter phase count)");
    if (phases <= 0)
        die(1, "the upscaler reports %d jitter phases", phases);

    bool linear = colour == Colour::Linear;
    VkFormat format = linear ? VK_FORMAT_R32G32B32A32_SFLOAT : VK_FORMAT_R8G8B8A8_UNORM;
    size_t stride = linear ? 16 : 4;
    std::vector<uint8_t> out((size_t)W * H * 4), previous;
    Image color = make_image(g, w, h, format, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
    Image depth = make_image(g, w, h, VK_FORMAT_R32_SFLOAT, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
    Image motion = make_image(g, w, h, VK_FORMAT_R32G32_SFLOAT, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
    Image output = make_image(g, W, H, format, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    Buffer sColor = make_buffer(g, (VkDeviceSize)w * h * stride), sDepth = make_buffer(g, (VkDeviceSize)w * h * 4), sMotion = make_buffer(g, (VkDeviceSize)w * h * 8);
    Buffer readback = make_buffer(g, (VkDeviceSize)W * H * stride);
    to_layout(g, output, VK_IMAGE_LAYOUT_GENERAL);

    Cam cam{}, prev{};
    for (int frame = 0; frame < frames; frame++)
    {
        const bool last = frame == frames - 1;
        const bool isCut = last && (kind == RUN_CUT || kind == RUN_CUT_NO_RESET);
        cam = camera_at(kind, frame, frames, reverse);
        prev = frame == 0 ? cam : camera_at(kind, frame - 1, frames, reverse);
        float jx = 0, jy = 0;
        ffxQueryDescUpscaleGetJitterOffset jq{};
        jq.header.type = FFX_API_QUERY_DESC_TYPE_UPSCALE_GETJITTEROFFSET;
        jq.index = frame;
        jq.phaseCount = phases;
        jq.pOutX = &jx;
        jq.pOutY = &jy;
        ffx_ok(ffxQuery(&ctx, &jq.header), "ffxQuery(jitter offset)");
        // across a cut a renderer has no motion to give: zero vectors, and the reset flag says so (or, in the
        // cut-noreset run, does not)
        double mvScale = kind == RUN_WRONG_MV ? -1.0 : isCut ? 0.0 : 1.0;
        LowFrame low = render_low(cam, prev, jx, jy, w, h, mvScale, picture);
        if (linear)
        {
            std::vector<float> scene(low.color.size());
            for (size_t i = 0; i < scene.size(); i++)
                scene[i] = (float)decode(low.color[i] / 255.0);
            upload(g, color, sColor, scene.data(), scene.size() * sizeof(float));
        }
        else
            upload(g, color, sColor, low.color.data(), low.color.size());
        upload(g, depth, sDepth, low.depth.data(), low.depth.size() * sizeof(float));
        upload(g, motion, sMotion, low.motion.data(), low.motion.size() * sizeof(float));
        submit(g);

        ffxDispatchDescUpscale d{};
        d.header.type = FFX_API_DISPATCH_DESC_TYPE_UPSCALE;
        d.commandList = g.cmd;
        d.color = ffxApiGetResourceVK(color.image, ffxApiGetImageResourceDescriptionVK(color.image, color.info, 0), FFX_API_RESOURCE_STATE_COMPUTE_READ);
        d.depth = ffxApiGetResourceVK(depth.image, ffxApiGetImageResourceDescriptionVK(depth.image, depth.info, 0), FFX_API_RESOURCE_STATE_COMPUTE_READ);
        d.motionVectors = ffxApiGetResourceVK(motion.image, ffxApiGetImageResourceDescriptionVK(motion.image, motion.info, 0), FFX_API_RESOURCE_STATE_COMPUTE_READ);
        d.output = ffxApiGetResourceVK(output.image, ffxApiGetImageResourceDescriptionVK(output.image, output.info, 0), FFX_API_RESOURCE_STATE_UNORDERED_ACCESS);
        d.jitterOffset = {jx, jy};
        d.motionVectorScale = {1.0f, 1.0f}; // our vectors are in pixels of the render size
        d.renderSize = {(uint32_t)w, (uint32_t)h};
        d.upscaleSize = {(uint32_t)W, (uint32_t)H};
        d.enableSharpening = false;
        d.sharpness = 0.0f;
        d.frameTimeDelta = 1000.0f / 30.0f; // the game draws 30 pictures a second
        d.preExposure = 1.0f;
        d.reset = frame == 0 || (isCut && kind == RUN_CUT);
        d.cameraNear = (float)kNear;
        d.cameraFar = (float)kFar;
        d.cameraFovAngleVertical = (float)kFovY;
        d.viewSpaceToMetersFactor = 1.0f;
        d.flags = colour == Colour::Flags ? FFX_UPSCALE_FLAG_NON_LINEAR_COLOR_SRGB : 0;
        // The pinned providers ignore both bits, so pixels alone cannot detect a missing flag.
        if (create.flags != (colour == Colour::Flags ? 256u : 0u) ||
            d.flags != (colour == Colour::Flags ? 2u : 0u))
            die(1, "colour descriptor mismatch at frame %d", frame);
        ffx_ok(ffxDispatch(&ctx, &d.header), "ffxDispatch");
        double ms = submit(g);
        if (frame == 0)
            res.firstMs = ms;
        else
            res.laterMs += ms / (frames - 1);
        if (picture == Original && !last)
            continue;
        VkBufferImageCopy c{};
        c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        c.imageExtent = output.info.extent;
        vkCmdCopyImageToBuffer(g.cmd, output.image, VK_IMAGE_LAYOUT_GENERAL, readback.buffer, 1, &c);
        submit(g);
        if (linear)
        {
            const float *pixels = static_cast<const float *>(readback.map);
            for (size_t i = 0; i < out.size(); i++)
                out[i] = i % 4 == 3 ? 255 : display_byte(pixels[i]);
        }
        else
            memcpy(out.data(), readback.map, out.size());

        if (picture != Original)
        {
            if (colour == Colour::Raw)
                baseline.insert(baseline.end(), out.begin(), out.end());
            if (colour == Colour::Flags)
            {
                size_t offset = frame * out.size();
                if (baseline.size() != frames * out.size())
                    die(1, "missing raw frames");
                for (size_t i = 0; i < out.size(); i++)
                    if (i % 4 != 3 && out[i] != baseline[offset + i])
                        die(1, "flags differ at frame %d byte %zu", frame, i);
            }
            if (kind == RUN_STATIC)
            {
                if (frame)
                    res.pairs.push_back(change(out, previous));
                previous = out;
            }
        }
    }

    LowFrame plain = render_low(cam, cam, 0.0, 0.0, w, h, 0.0, picture);
    auto bilinear = bilinear_scale(plain.color, w, h);
    auto ref = render_reference(cam, W, H, picture, false);
    res.psnr = psnr(out, ref, W, H);
    res.bilinear = psnr(bilinear, ref, W, H);
    if (picture != Original)
    {
        auto light = render_reference(cam, W, H, picture, true);
        // Convex sRGB decoding makes the light average brighter at edges.
        // Each of these views has at least one edge outside the linear toe.
        bool brighter = false;
        for (size_t i = 0; i < ref.size(); ++i)
        {
            if (!(light[i] + 1e-6 >= ref[i]))
                die(1, "reversed reference light at channel %zu", i);
            brighter |= light[i] > ref[i] + 1e-5;
        }
        if (!brighter)
            die(1, "indistinguishable references");
        res.light = psnr(out, light, W, H);
        res.bilinearLight = psnr(bilinear, light, W, H);
    }

    vk_ok(vkDeviceWaitIdle(g.dev), "vkDeviceWaitIdle");
    ffx_ok(ffxDestroyContext(&ctx, nullptr), "ffxDestroyContext");
    destroy(g, color);
    destroy(g, depth);
    destroy(g, motion);
    destroy(g, output);
    destroy(g, sColor);
    destroy(g, sDepth);
    destroy(g, sMotion);
    destroy(g, readback);
    return res;
}

// ------------------------------------------------------------------------------------------------ main

struct Summary
{
    int count = 0;
    double mean = 0, worst = 121, startup = 0, delta = 0, peak = -1;
    const char *low = nullptr, *unstable = nullptr;

    void add(const char *picture, double score, double flicker, double initial)
    {
        count++;
        mean += score / 4;
        startup += initial / 4;
        delta += flicker / 4;
        if (score < worst)
        {
            worst = score;
            low = picture;
        }
        if (flicker > peak)
        {
            peak = flicker;
            unstable = picture;
        }
    }
};

static void study(Gpu &g, uint64_t id, const char *version, int frames, int w, int h,
                  const std::string &choice, bool reverse)
{
    Summary sample;
    sample.add("a", 20, 4, 5);
    sample.add("b", 10, 1, 6);
    sample.add("c", 30, 2, 7);
    sample.add("d", 40, 3, 8);
    if (sample.mean != 25 || sample.worst != 10 || std::strcmp(sample.low, "b") ||
        sample.startup != 6.5 || sample.delta != 2.5 || sample.peak != 4 || std::strcmp(sample.unstable, "a"))
        die(1, "summary mismatch");
    int runs = 0;
    for (RunKind kind : {RUN_MOVING, RUN_STATIC, RUN_CUT})
    {
        if (kind != (runs == 0 ? RUN_MOVING : runs == 1 ? RUN_STATIC : RUN_CUT))
            die(1, "unexpected camera order");
        ++runs;
        Summary scores[3][2];
        const char *methods[] = {"raw", "linear", "bilinear"};
        int next = Tiles;
        for (Picture p : {Tiles, Night, Lamps, Steps})
        {
            if (p != next++)
                die(1, "unexpected picture order");
            std::vector<uint8_t> baseline;
            auto measure = [&](Colour mode) {
                return run(g, id, kind, frames, w, h, p, mode, reverse, baseline);
            };
            RunResult raw, linear;
            if (choice != "linear")
                raw = measure(Colour::Raw);
            if (choice == "flags" || choice == "all")
            {
                measure(Colour::Flags);
                printf("flags %s %s %d %s identical RGB to raw on all frames (ignored)\n",
                       version, kRunNames[kind], frames, pictures[p]);
            }
            if (choice == "linear" || choice == "all")
                linear = measure(Colour::Linear);
            const auto &pair = choice == "linear" ? linear : raw;
            for (int m = 0; m < 3; m++)
            {
                if ((m == 0 && choice == "linear") || (m == 1 && choice != "linear" && choice != "all"))
                    continue;
                const auto &r = m == 1 ? linear : raw;
                double encoded = m == 2 ? pair.bilinear : r.psnr;
                double light = m == 2 ? pair.bilinearLight : r.light;
                Flicker f; // unjittered static bilinear is constant
                if (kind == RUN_STATIC && m != 2)
                    f = windows(r.pairs, frames);
                scores[m][0].add(pictures[p], encoded, f.settled, f.startup);
                scores[m][1].add(pictures[p], light, f.settled, f.startup);
                printf("picture %s %s %d %s %s encoded %.4f light %.4f", version, kRunNames[kind],
                       frames, pictures[p], methods[m], encoded, light);
                if (kind == RUN_STATIC)
                {
                    print_change(frames, f);
                    if (m != 2)
                    {
                        printf(" pairs");
                        for (double d : r.pairs)
                            printf(" %.4f", d);
                    }
                }
                puts("");
            }
            if (fflush(stdout) || ferror(stdout))
                die(1, "cannot write colour table");
        }
        for (int m = 0; m < 3; m++)
            for (int ref = 0; ref < 2; ref++)
            {
                auto &s = scores[m][ref];
                if ((m == 0 && choice == "linear") || (m == 1 && choice != "linear" && choice != "all"))
                    continue;
                if (s.count != 4 || !s.low || !s.unstable)
                    die(1, "incomplete picture set");
                printf("summary %s %s %d %s %s mean %.4f worst %.4f %s", version, kRunNames[kind],
                       frames, methods[m], ref ? "light" : "encoded", s.mean, s.worst, s.low);
                if (kind == RUN_STATIC)
                {
                    print_change(frames, {s.startup, s.delta});
                    if (frames >= 24)
                        printf(" peak %.4f %s", s.peak, s.unstable);
                }
                puts("");
            }
    }
    if (runs != 3)
        die(1, "incomplete camera set");
}

int main(int argc, char **argv)
{
    std::string device = "any";
    int frames = 4, w = 320, h = 240;
    bool listOnly = false, reverse = false;
    std::string choice;
    for (int i = 1; i < argc; i++)
    {
        std::string a = argv[i];
        if (a == "--colour" && i + 1 < argc && choice.empty())
        {
            choice = argv[++i];
            if (choice != "all" && choice != "raw" && choice != "flags" && choice != "linear")
                die(2, "--colour takes raw, flags, linear or all");
        }
        else if (a == "--reverse" && !reverse)
            reverse = true;
        else if (a == "--list")
            listOnly = true;
        else if (a == "--device" && i + 1 < argc)
            device = argv[++i];
        else if (a == "--frames" && i + 1 < argc)
        {
            char *end = nullptr;
            long n = strtol(argv[++i], &end, 10);
            if (*end || n < 2 || n > 256)
                die(2, "--frames takes a number from 2 to 256");
            frames = (int)n;
        }
        else if (a == "--size" && i + 1 < argc)
        {
            char tail = 0;
            if (sscanf(argv[++i], "%dx%d%c", &w, &h, &tail) != 2 || w < 64 || h < 64 || w > 4096 || h > 4096)
                die(2, "--size takes WxH, each from 64 to 4096");
        }
        else
            die(2, "usage: fsrtest [--device cpu|gpu|any|N] [--frames N] [--size WxH] [--list] [--colour raw|flags|linear|all] [--reverse]");
    }
    if (reverse && choice.empty())
        die(2, "--reverse requires --colour");
    if (!choice.empty())
    {
        if (listOnly || (size_t)w * h * frames > 320u * 240 * 32)
            die(2, "colour runs require no --list and at most 2457600 input pixels across frames");
        controls();
    }
    Gpu g;
    open_gpu(g, device, listOnly);

    // the versions this build of the kit holds, as the kit itself lists them
    VkDeviceContext devctx{g.dev, g.phys, vkGetDeviceProcAddr};
    uint64_t count = 0;
    ffxQueryDescGetVersions vq{};
    vq.header.type = FFX_API_QUERY_DESC_TYPE_GET_VERSIONS;
    vq.createDescType = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
    vq.device = &devctx;
    vq.outputCount = &count;
    ffx_ok(ffxQuery(nullptr, &vq.header), "ffxQuery(version count)");
    if (count == 0 || count > 16)
        die(1, "the kit lists %llu upscaler versions", (unsigned long long)count);
    std::vector<uint64_t> ids(count);
    std::vector<const char *> names(count);
    vq.versionIds = ids.data();
    vq.versionNames = names.data();
    ffx_ok(ffxQuery(nullptr, &vq.header), "ffxQuery(versions)");

    if (!choice.empty() && (count != 2 || ids.size() != 2 || ids[0] == ids[1]))
        die(1, "expected two distinct providers");
    printf("fsrtest: %d frames, %dx%d -> %dx%d, reference: native %dx%d with 16 samples per pixel\n", frames, w, h, w * 2, h * 2, w * 2, h * 2);
    int failed = 0, tested = 0;
    for (const char *want : {"3.1.", "2.3."})
    {
        int found = -1;
        for (uint64_t i = 0; i < count; i++)
            if (names[i] && strncmp(names[i], want, strlen(want)) == 0)
                found = (int)i;
        if (found < 0)
        {
            printf("fsrtest: FAIL: the kit lists no upscaler version %sx\n", want);
            failed++;
            continue;
        }
        tested++;
        if (!choice.empty())
        {
            study(g, ids[found], names[found], frames, w, h, choice, reverse);
            continue;
        }
        std::vector<uint8_t> unused;
        RunResult r[RUN_COUNT];
        for (int k = 0; k < RUN_COUNT; k++)
        {
            r[k] = run(g, ids[found], (RunKind)k, frames, w, h, Original, Colour::Raw, false, unused);
            printf("fsrtest: FSR %s %-11s PSNR %6.2f dB (bilinear %6.2f dB) | context %7.1f ms, first frame %7.1f ms, later frames %7.1f ms, GPU memory %.1f MiB\n",
                   names[found], kRunNames[k], r[k].psnr, r[k].bilinear, r[k].createMs, r[k].firstMs, r[k].laterMs, r[k].gpuBytes / 1048576.0);
            fflush(stdout);
        }
        struct Check
        {
            const char *text;
            bool ok;
        } checks[] = {
            {"moving beats bilinear", r[RUN_MOVING].psnr > r[RUN_MOVING].bilinear},
            {"static beats bilinear", r[RUN_STATIC].psnr > r[RUN_STATIC].bilinear},
            {"cut with reset beats cut without", r[RUN_CUT].psnr > r[RUN_CUT_NO_RESET].psnr},
            {"wrong motion vectors score worse than true ones (negative control)", r[RUN_WRONG_MV].psnr < r[RUN_MOVING].psnr},
        };
        for (auto &c : checks)
        {
            printf("fsrtest: FSR %s check %s: %s\n", names[found], c.ok ? "ok  " : "FAIL", c.text);
            if (!c.ok)
                failed++;
        }
    }
    vkDestroyFence(g.dev, g.fence, nullptr);
    vkDestroyCommandPool(g.dev, g.pool, nullptr);
    vkDestroyDevice(g.dev, nullptr);
    vkDestroyInstance(g.instance, nullptr);
    if (failed || tested != 2)
    {
        printf("fsrtest: FAIL (%d check(s) failed, %d of 2 versions tested)\n", failed, tested);
        return 1;
    }
    puts(choice.empty() ? "fsrtest: PASS (2 versions, 4 checks each)" : "fsrtest: colour study complete (2 versions)");
    if (!choice.empty() && (fflush(stdout) || ferror(stdout)))
        die(1, "cannot write colour table");
    return 0;
}
#endif
