// The mask for what has no motion data (src/pc/gpu/vk/reactive.h) in front of both upscaler versions, on made-up pictures:
// the game's renderer draws them at 2x with a moving sample point (gpu_vk_jitter, as in the game), both libraries make 4x of it, and the same picture drawn at
// 4x by the renderer is what it should be. What is measured is the mean distance of a colour byte from that picture, over the thing
// that moves ("on it"), over the places it left in the last ten pictures ("behind it": the ghost) and over the rest.
//   pc_reactive_upscale list              `SCENE VERSION`, one a line: each is a run of its own (reactive_unit.sh)
//   pc_reactive_upscale measure RUN       a line of `list`, a grid of values: where the table's values come from
//   pc_reactive_upscale edges RUN         the table in use with other bounds for "changed" and other values on known surfaces
//   pc_reactive_upscale replay NAME still|moving LOW0 LOW1 HIGH     recorded passes of the game (tools/pc/reactive_play.py);
//                                         `moving`: drawn with the moving sample point, and judged; `still`: shown only
//   pc_reactive_upscale floors            the smallest value a pixel without a vector may have
//   pc_reactive_upscale remade            the replay's remaking of a mask gives the mask back (no renderer; REACTIVE_FAULT=max must fail)
//   pc_reactive_upscale check RUN         the values in use, held to the rules of `refusal` below; an empty, a full and the last
//                                         picture's mask must break them. The mask in use is held to `mask_wrong`: the rules, or
//                                         for a run of the list `REMAINDERS` its written figures (REACTIVE_FAULT=wide|last|empty
//                                         puts another mask in its place: the planted faults of reactive_unit.sh check)
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>
extern "C" {
#include "vk_device.h"
#include "ffx_loader.h"
#include "gpu_vk.h"
#include "gpu_vk_share.h"
#include "reactive.h"
}
#include "upscale.h"
#define MML_UPSCALE_TEST
#include "fsr/fsrtest.cpp"

#define REQUIRE(x) do { if (!(x)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

constexpr int PW = 160, PH = 120, LOW = 2, HIGH = 4;    // PS1 pixels, the two drawing scales
constexpr int w = PW*LOW, h = PH*LOW, W = PW*HIGH, H = PH*HIGH;
constexpr int FRAMES = 36, JUDGED = 4;                  // pictures of a run; the last ones are compared

using Bytes = std::vector<uint8_t>;

static void send(std::initializer_list<u32> words) {
    std::vector<u32> packet(words);
    REQUIRE(gpu_vk_gp0(packet.data(), u32(packet.size())) > 0);
}

static u32 xy(double x, double y) {
    return (u32(int(std::floor(x + .5))) & 0xffff) | u32(int(std::floor(y + .5))) << 16;
}

struct Box { double x0, y0, x1, y1; };
struct Shift { double x = 0, y = 0; };                  // of the sample point, in PS1 pixels
struct Paint { int u0 = 0, v0 = 0, u1 = 0, v1 = 0; u32 colour = 0; int mix = -1; bool texture = false; };

// The twin of a scene: the same wall and camera, and the thing where it is at picture STAND but without a ghost of its own. A veil
// goes with the wall, a figure stands on it and has its vector, the 2D layer stands on the screen, a texture does not run.
// What an upscaler is off by there is what it makes of such a picture, a moving wall's grain included; it is no ghost.
constexpr int STAND = FRAMES - 2;
static bool held;
static int clock_of(int t) { return held ? STAND : t; }

// A projected quad: corners between the pixels, a distance, and what is known of its motion.
static void quad(Shift s, Box b, double z, Paint p, u32 cls, double dx = 0, double dy = 0) {
    const double x[] = {b.x0, b.x1, b.x0, b.x1}, y[] = {b.y0, b.y0, b.y1, b.y1};
    GpuVkCorner at[4]{};
    GpuVkMotion by[4];
    for (int i = 0; i < 4; ++i) {
        at[i].x = float(x[i] + s.x);
        at[i].y = float(y[i] + s.y);
        at[i].depth = float(z);
        by[i] = {float(dx), float(dy)};
    }
    if (p.mix >= 0) send({0xe1000000u | u32(p.mix) << 5});      // before the corners: any command forgets them
    gpu_vk_exact(4, at);
    gpu_vk_motion(4, cls, by);
    u32 command = (p.texture ? 0x2d000000 : 0x28000000) | (p.mix >= 0 ? 0x02000000 : 0);
    if (!p.texture) {
        send({command | p.colour, xy(x[0], y[0]), xy(x[1], y[1]), xy(x[2], y[2]), xy(x[3], y[3])});
        return;
    }
    const u32 page = 10 | 2u << 7;      // the 15-bit page at (640, 0)
    auto uv = [](int u, int v) { return u32(u) | u32(v) << 8; };
    send({command, xy(x[0], y[0]), uv(p.u0, p.v0), xy(x[1], y[1]), uv(p.u1, p.v0) | page << 16,
          xy(x[2], y[2]), uv(p.u0, p.v1), xy(x[3], y[3]), uv(p.u1, p.v1)});
}

// v 0..127: a wall with fine grain and joints; 128..255: a figure's cloth, in other colours
static void textures() {
    std::vector<u16> t(256*256);
    u32 r = 12345;
    for (int y = 0; y < 256; ++y) {
        for (int x = 0; x < 256; ++x) {
            r = r*1664525 + 1013904223;
            int grain = int(r >> 28) - 8, c[3];
            if (y < 128) {
                bool joint = y % 16 == 0 || (x + (y/16 % 2)*12) % 24 < 2;
                c[0] = (joint ? 5 : 15) + grain/2;
                c[1] = (joint ? 5 : 13) + grain/2;
                c[2] = (joint ? 6 : 10) + grain/2;
            } else {
                bool stripe = (x/6 + y/10) % 2;
                c[0] = (stripe ? 27 : 6) + grain/3;
                c[1] = (stripe ? 9 : 14) + grain/3;
                c[2] = (stripe ? 5 : 27) + grain/3;
            }
            for (int &v : c) v = std::clamp(v, 1, 31);
            t[size_t(y)*256 + size_t(x)] = u16(c[0] | c[1] << 5 | c[2] << 10);
        }
    }
    REQUIRE(gpu_vk_write_vram(640, 0, 256, 256, t.data()));
}

static void wall(Shift s, double pan = 0, double step = 0) {
    for (int i = -1; i < 3; ++i) {
        double x = i*80 + pan;
        quad(s, {x, 0, x + 80, 60}, 900, {0, 0, 239, 63, 0, -1, true}, GPU_VK_MOTION_KNOWN, step);
        quad(s, {x, 60, x + 80, PH}, 900, {0, 64, 239, 127, 0, -1, true}, GPU_VK_MOTION_KNOWN, step);
    }
}

static const Paint cloth{0, 128, 59, 255, 0, -1, true};

struct Scene {
    const char *name;
    bool still;
    std::function<Box(int t)> where;        // what has no motion data, at picture t
    std::function<void(Shift s, int t)> draw;
    double carry = 0;                       // what the twin's thing moves a picture, with the wall
    double slow = 0;                        // `slow_part` below
    // where the thing is at picture t, and where it was `back` pictures before that; the twin's own places move with it
    Box box(int t, int back = 0) const {
        Box b = where(clock_of(t) - back);
        if (held) b.x0 += carry*(t - STAND), b.x1 += carry*(t - STAND);
        return b;
    }
};

static Box run_to(int t, double x, double y, double wide, double tall, double step) {
    return {x + step*t, y, x + step*t + wide, y + tall};
}

static const std::vector<Scene> named = {
    // light added to the wall, moving
    {"glow", false, [](int t) { return run_to(t, 8, 40, 26, 30, 2.75); }, [](Shift s, int t) {
        wall(s); quad(s, run_to(clock_of(t), 8, 40, 26, 30, 2.75), 500, {0, 0, 0, 0, 0x2060a0, 1}, GPU_VK_MOTION_NO_RECORD); }},
    // half of the wall, half of its own colour, moving
    {"smoke", false, [](int t) { return run_to(t, 8, 40, 26, 30, 2.75); }, [](Shift s, int t) {
        wall(s); quad(s, run_to(clock_of(t), 8, 40, 26, 30, 2.75), 500, {0, 0, 0, 0, 0xe8e8e8, 0}, GPU_VK_MOTION_NO_RECORD); }},
    // a shadow: the wall minus a colour
    {"shadow", false, [](int t) { return run_to(t, 8, 40, 26, 30, 2.75); }, [](Shift s, int t) {
        wall(s); quad(s, run_to(clock_of(t), 8, 40, 26, 30, 2.75), 500, {0, 0, 0, 0, 0x404040, 2}, GPU_VK_MOTION_NO_RECORD); }},
    // a figure walking whose motion the recorder lost: class "object jump"
    {"person", false, [](int t) { return run_to(t, 10, 30, 20, 60, 2.25); }, [](Shift s, int t) {
        wall(s); quad(s, run_to(clock_of(t), 10, 30, 20, 60, 2.25), 400, cloth, GPU_VK_MOTION_OBJECT_JUMP); }},
    // the same standing in the picture's middle while the camera follows it: the wall moves and says so
    {"follow", false, [](int) { return Box{70, 30, 90, 90}; }, [](Shift s, int t) {
        wall(s, -1.75*t, 1.75); quad(s, {70, 30, 90, 90}, 400, cloth, held ? GPU_VK_MOTION_KNOWN : GPU_VK_MOTION_UNRESOLVED); }},
    // a picture on a wall that says it stands still while its texture runs
    {"water", false, [](int) { return Box{50, 30, 110, 90}; }, [](Shift s, int t) {
        wall(s); quad(s, {50, 30, 110, 90}, 890, {(5*clock_of(t)) % 120, 128, (5*clock_of(t)) % 120 + 120, 188, 0, -1, true}, GPU_VK_MOTION_KNOWN); }},
    // a bar that runs over the picture without a record, on whole pixels, as the 2D layer is drawn
    {"bar", false, [](int t) { return run_to(t, 8, 50, 30, 10, 3); }, [](Shift s, int t) {
        wall(s); Box b = run_to(clock_of(t), 8, 50, 30, 10, 3);
        send({0x60000000u | 0x30e030, xy(b.x0, b.y0), xy(b.x1 - b.x0, b.y1 - b.y0)}); }},
    // everything stands: a figure without motion data, one the resolver gave up on, glass, a bar
    {"still figure", true, [](int) { return Box{20, 20, 60, 100}; }, [](Shift s, int) {
        wall(s); quad(s, {20, 20, 60, 100}, 400, {0, 128, 119, 255, 0, -1, true}, GPU_VK_MOTION_OBJECT_JUMP); }},
    {"still glass", true, [](int) { return Box{40, 20, 120, 100}; }, [](Shift s, int) {
        wall(s); quad(s, {40, 20, 120, 100}, 500, {0, 0, 0, 0, 0xe8e8e8, 0}, GPU_VK_MOTION_NO_RECORD); }},
};

// An edge of a thing drawn with the moving sample point that goes by less than three drawn pixels a picture over what is behind
// it. The sample point moves an edge by up to one pixel, so such an edge may look as if it went by one, which reactive.h leaves
// out on purpose: there the first pixel past it is seen in some pictures only. In PS1 pixels a picture.
static bool is_slow(double by) {
    by = std::abs(by)*LOW;
    return by > 0 && by < 3;
}

// The front of a thing is what it covers now and did not a picture ago: a strip along the edge that leads sideways and one along
// the edge that leads up or down (the corner counted with the first). How much of the front lies in strips of a slow edge, 0..1.
// A thing fast along one axis and slow along the other has most of its front in the fast strip, and is held to the fast rule there.
// wide, tall: the thing; sx, sy: what it goes by on the screen; rx, ry: the same over what is behind it. PS1 pixels.
static double slow_part(double wide, double tall, double sx, double sy, double rx, double ry) {
    sx = std::min(std::abs(sx), wide), sy = std::min(std::abs(sy), tall);
    const double across = sx*tall, along = sy*(wide - sx);
    if (across + along <= 0) return 0;
    return ((is_slow(rx) ? across : 0) + (is_slow(ry) ? along : 0))/(across + along);
}

// The same things at other places, sizes, speeds and directions, over a wall that may move too (a camera): fixed seeds.
static Scene random_scene(u32 seed) {
    static const char *names[] = {"random 0", "random 1", "random 2", "random 3", "random 4", "random 5", "random 6", "random 7", "random 8", "random 9",
        "random 10", "random 11", "random 12", "random 13", "random 14", "random 15", "random 16", "random 17", "random 18", "random 19",
        "random 20", "random 21", "random 22", "random 23", "random 24", "random 25", "random 26", "random 27", "random 28", "random 29",
        "random 30", "random 31", "random 32", "random 33", "random 34", "random 35", "random 36", "random 37", "random 38", "random 39",
        "random 40", "random 41", "random 42", "random 43", "random 44", "random 45", "random 46", "random 47", "random 48", "random 49",
        "random 50", "random 51", "random 52", "random 53", "random 54", "random 55", "random 56", "random 57", "random 58", "random 59",
        "random 60", "random 61", "random 62", "random 63", "random 64", "random 65", "random 66", "random 67", "random 68", "random 69",
        "random 70", "random 71", "random 72", "random 73", "random 74", "random 75", "random 76", "random 77", "random 78", "random 79"};
    u32 r = seed*7919 + 17;
    auto pick = [&r](int n) { r = r*1664525 + 1013904223; return int((r >> 16) % u32(n)); };
    const int kind = int(seed % 5);
    const double wide = 18 + pick(20), tall = 14 + pick(24), dx = (1 + pick(4))*(pick(2) ? 1 : -1), dy = (pick(5) - 2);
    const double part = kind == 4 ? 0 : .25*pick(4), pan = 1.25*(pick(3) - 1);     // the bar moves on whole pixels, as the 2D layer
    const u32 light = u32(0x20 + pick(0x60)) | u32(0x20 + pick(0x60)) << 8 | u32(0x20 + pick(0x60)) << 16;
    const double x = std::floor(80 - wide/2), y = std::floor(60 - tall/2);
    auto where = [=](int t) { return run_to(t - 30, x, y + dy*(t - 30), wide, tall, dx + part); };
    return {names[seed], false, where, [=](Shift s, int t) {
        Box b = where(clock_of(t));
        const double by = held && kind < 4 ? pan*(t - STAND) : 0;
        b.x0 += by, b.x1 += by;
        wall(s, pan*(t - 18), -pan);
        if (kind < 3) quad(s, b, 500, {0, 0, 0, 0, kind ? light : 0x3060a0, kind == 0 ? 1 : kind == 1 ? 0 : 2}, GPU_VK_MOTION_NO_RECORD);
        else if (kind == 3) quad(s, b, 400, cloth, held ? GPU_VK_MOTION_KNOWN : GPU_VK_MOTION_NEW_OBJECT, held ? -pan : 0);
        else send({0x60000000u | light, xy(b.x0, b.y0), xy(b.x1 - b.x0, b.y1 - b.y0)});
    }, kind < 4 ? pan : 0, kind < 4 ? slow_part(wide, tall, dx + part, dy, dx + part - pan, dy) : 0};     // the bar has no moving sample point
}

static std::vector<Scene> all_scenes() {
    auto all = named;
    for (u32 seed = 0; seed < 80; ++seed) all.push_back(random_scene(seed));
    return all;
}

static const std::vector<Scene> scenes = all_scenes();

static double halton(int i, int base) {
    double v = 0, f = 1;
    for (; i; i /= base) { f /= base; v += f*(i % base); }
    return v - .5;
}

// s: the sample point's shift in PS1 pixels. The renderer moves it (gpu_vk_jitter, in drawn pixels), not the scene's corners.
static void picture(const Scene &scene, int t, Shift s) {
    REQUIRE(gpu_vk_jitter(float(s.x*gpu_vk_scale()), float(s.y*gpu_vk_scale())));
    send({0xe3000000, 0xe4000000u | u32(PW-1) | u32(PH-1) << 10, 0xe5000000, 0xe6000000});
    send({0x02000000, 0, xy(PW, PH)});
    scene.draw({}, t);
}

static Bytes colour(int wide, int tall) {
    std::vector<u16> px(size_t(wide)*size_t(tall));
    Bytes out(px.size()*4, 255);
    REQUIRE(gpu_vk_read_display(0, 0, u32(wide), u32(tall), px.data()));
    for (size_t i = 0; i < px.size(); ++i)
        for (int k = 0; k < 3; ++k) out[4*i + size_t(k)] = uint8_t(((px[i] >> 5*k) & 31)*255/31);
    return out;
}

struct Ground {     // one device for the renderer and the upscaler, as in the game
    const uint32_t w, h, W, H;
    VkDev dev{};
    Gpu g{};
    Image colour, depth, motion, output, mask[2];
    Buffer c, z, m, k[2], read;

    Ground(uint32_t w, uint32_t h, uint32_t W, uint32_t H) : w(w), h(h), W(W), H(H) {
        char error[512]{};
        REQUIRE(!setenv("MML_VK_DEPTH", "1", 1) && !setenv("MML_VK_VELOCITY", "1", 1) && !setenv("MML_VK_REACTIVE", "1", 1));
        /* Exit 2: no graphics card, so nothing was tested. A failed check is exit 1. */
        if (vkdev_open(&dev, VK_FORMAT_R8G8B8A8_UNORM, nullptr, error, sizeof error)) {
            std::fprintf(stderr, "pc_reactive_upscale: NO CARD: Vulkan does not start here: %s\n", error);
            std::exit(2);
        }
        if (dev.props.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU) {
            std::fprintf(stderr, "pc_reactive_upscale: NO CARD: the Vulkan device here is a software driver, %s\n", dev.props.deviceName);
            vkdev_close(&dev);
            std::exit(2);
        }
        if (gpu_vk_init(LOW, nullptr, error, sizeof error)) {
            std::fprintf(stderr, "pc_reactive_upscale: NO CARD: Vulkan renderer does not start here: %s\n", error);
            vkdev_close(&dev);
            std::exit(2);
        }
        if (gpu_vk_device_is_cpu()) {
            std::fprintf(stderr, "pc_reactive_upscale: NO CARD: the Vulkan device here is a software driver, %s\n", gpu_vk_device_name());
            gpu_vk_shutdown();
            vkdev_close(&dev);
            std::exit(2);
        }
        REQUIRE(!gpu_vk_move(&dev, error, sizeof error));
        std::fprintf(stderr, "pc_reactive_upscale: device %s\n", dev.props.deviceName); /* read by reactive_unit.sh */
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
        colour = make_image(g, w, h, VK_FORMAT_R8G8B8A8_UNORM, usage);
        depth = make_image(g, w, h, VK_FORMAT_R32_SFLOAT, usage);
        motion = make_image(g, w, h, VK_FORMAT_R32G32_SFLOAT, usage);
        output = make_image(g, W, H, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
        for (int i = 0; i < 2; ++i) mask[i] = make_image(g, w, h, VK_FORMAT_R8_UNORM, usage), k[i] = make_buffer(g, w*h);
        c = make_buffer(g, w*h*4), z = make_buffer(g, w*h*4), m = make_buffer(g, w*h*8), read = make_buffer(g, W*H*4);
        to_layout(g, output, VK_IMAGE_LAYOUT_GENERAL);
        textures();
    }
    ~Ground() {
        vkDestroyCommandPool(g.dev, g.pool, nullptr);
        vkDestroyFence(g.dev, g.fence, nullptr);
        for (Image *i : {&colour, &depth, &motion, &output, &mask[0], &mask[1]}) destroy(g, *i);
        for (Buffer *b : {&c, &z, &m, &k[0], &k[1], &read}) destroy(g, *b);
        gpu_vk_shutdown();
        vkdev_close(&dev);
    }
    void scale(u32 n) {
        char error[512]{};
        REQUIRE(!gpu_vk_set_scale(n, error, sizeof error));
    }
    // One picture through the open library; velocity as the renderer's picture (four floats a pixel). The upscaled bytes.
    Bytes step(const Bytes &low, const float *z_in, const float *velocity, const VkImage masks[2], double jx, double jy, bool reset) {
        std::vector<float> two(size_t(w)*h*2);
        for (size_t i = 0; i < size_t(w)*h; ++i) two[2*i] = velocity[4*i], two[2*i+1] = velocity[4*i+1];
        upload(g, colour, c, low.data(), low.size());
        upload(g, depth, z, z_in, size_t(w)*h*4);
        upload(g, motion, m, two.data(), two.size()*4);
        submit(g);
        UpscaleFrame f{};
        f.commands = g.cmd;
        f.colour = colour.image;
        f.depth = depth.image;
        f.motion = motion.image;
        f.output = output.image;
        f.jitter_x = float(jx);
        f.jitter_y = float(jy);
        f.milliseconds = 33;
        f.projection_h = 320;
        f.reset = reset;
        f.reactive = masks[0];
        f.transparency = masks[1];
        REQUIRE(!upscale_run(&f));
        VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT};
        vkCmdPipelineBarrier(g.cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &barrier, 0, nullptr, 0, nullptr);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = output.info.extent;
        vkCmdCopyImageToBuffer(g.cmd, output.image, VK_IMAGE_LAYOUT_GENERAL, read.buffer, 1, &copy);
        submit(g);
        auto p = static_cast<uint8_t *>(read.map);
        return Bytes(p, p + size_t(W)*H*4);
    }
};

enum Mask { WITHOUT, MASK, LAST };          // LAST: the mask of the picture before, the planted mix-up
// front: the part of "on it" it did not cover a picture before; sharp: the mean step from a pixel to its right neighbour, in the rest
// (a ghost has edges of its own, so where one is, less of them is no loss)
struct Errors { double on = 0, behind = 0, rest = 0, front = 0, sharp = 0, all = 0, known = 0; size_t known_count = 0; Bytes last; };

static double gap(const Bytes &a, const Bytes &b, size_t i) {
    return (std::abs(a[4*i] - b[4*i]) + std::abs(a[4*i+1] - b[4*i+1]) + std::abs(a[4*i+2] - b[4*i+2])) / 3.0;
}

static bool inside(Box b, double x, double y, double wider) {
    return x >= b.x0 - wider && x < b.x1 + wider && y >= b.y0 - wider && y < b.y1 + wider;
}

static Errors run(Ground &ground, const Scene &scene, const std::vector<Bytes> &truth, UpscaleVersion version, Mask mode, const VkReactiveTable *table) {
    Errors e;
    double sum[4]{}, steps = 0;
    size_t count[4]{};
    REQUIRE(!upscale_open(&ground.dev, version, {w, h, W, H}));
    std::vector<float> depth(w*h), velocity(w*h*4);
    VkImage mask[2]{};
    for (int t = 0; t < FRAMES; ++t) {
        double jx = halton(1 + t % 32, 2), jy = halton(1 + t % 32, 3);
        picture(scene, t, {jx/LOW, jy/LOW});
        Bytes low = colour(w, h);
        REQUIRE(gpu_vk_read_depth(0, 0, w, h, depth.data()) && gpu_vk_read_velocity(0, 0, w, h, velocity.data()));
        bool late = mode == LAST && t;
        if (mode != WITHOUT && !late) REQUIRE(gpu_vk_reactive(0, 0, w, h, table, !t, mask));
        Bytes made = ground.step(low, depth.data(), velocity.data(), mask, jx, jy, !t);
        if (late) REQUIRE(gpu_vk_reactive(0, 0, w, h, table, 0, mask));
        int judged = t - (FRAMES - JUDGED);
        if (judged < 0) continue;
        e.last = std::move(made);
        for (int y = 0; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                double px = (x + .5)/HIGH, py = (y + .5)/HIGH;
                int place = 2;
                if (inside(scene.box(t), px, py, .5)) place = 0;
                else for (int back = 1; back <= 10 && place == 2; ++back) if (inside(scene.box(t, back), px, py, .5)) place = 1;
                if (px < 2 || py < 2 || px > PW-2 || py > PH-2) continue;
                const size_t at = size_t(y*W + x);
                const double off = gap(e.last, truth[size_t(judged)], at);
                sum[place] += off;
                ++count[place];
                if (inside(scene.box(t), px, py, 0) && !inside(scene.box(t, 1), px, py, 0)) sum[3] += off, ++count[3];
                if (place == 2) for (size_t k = 0; k < 3; ++k) steps += std::abs(e.last[4*at + k] - e.last[4*at + 4 + k]) / 3.0;
            }
        }
    }
    REQUIRE(!upscale_close());
    REQUIRE(count[0] && count[2]);
    e.on = sum[0]/double(count[0]);
    e.behind = count[1] ? sum[1]/double(count[1]) : 0;
    e.rest = sum[2]/double(count[2]);
    e.front = count[3] ? sum[3]/double(count[3]) : 0;
    e.sharp = steps/double(count[2]);
    return e;
}

static std::vector<Bytes> truth_of(Ground &ground, const Scene &scene) {
    std::vector<Bytes> out;
    ground.scale(HIGH);
    for (int t = FRAMES - JUDGED; t < FRAMES; ++t) {
        picture(scene, t, {});
        out.push_back(colour(W, H));
    }
    ground.scale(LOW);
    return out;
}

// the scene's twin through the library without a mask
static Errors twin_of(Ground &ground, const Scene &scene, UpscaleVersion v) {
    held = true;
    const Errors e = run(ground, scene, truth_of(ground, scene), v, WITHOUT, nullptr);
    held = false;
    return e;
}

static VkReactiveTable even(float still_r, float moved_r, float still_t, float moved_t, bool known_too = true) {
    VkReactiveTable t = vk_reactive_tables[0];
    for (int i = 0; i < REACTIVE_KINDS; ++i) {
        const float v[] = {still_r, moved_r, still_t, moved_t};
        std::copy(v, v + 4, t.value[i]);
    }
    if (known_too) return t;
    t.value[REACTIVE_KNOWN][0] = t.value[REACTIVE_KNOWN][2] = 0;
    return t;
}

static const char *name_of(UpscaleVersion v) { return v == UPSCALE_23 ? "2.3" : "3.1"; }

static std::string run_name(const Scene &scene, UpscaleVersion v) { return std::string(scene.name) + " " + name_of(v); }

static void print(const char *scene, UpscaleVersion v, const char *what, const Errors &e) {
    std::printf("%-12s %s %-32s on %7.3f behind %7.3f rest %7.3f\n", scene, name_of(v), what, e.on, e.behind, e.rest);
    if (e.sharp > 0) std::printf("%-12s %s %-32s front %7.3f sharp %7.3f\n", scene, name_of(v), what, e.front, e.sharp);
    std::fflush(stdout);
}

static void measure(Ground &ground, const std::string &only) {
    int seen = 0;
    for (const Scene &scene : scenes) {
        for (auto v : {UPSCALE_23, UPSCALE_31}) {
            if (run_name(scene, v) != only) continue;
            ++seen;
            auto truth = truth_of(ground, scene);
            print(scene.name, v, "without", run(ground, scene, truth, v, WITHOUT, nullptr));
            for (float r : {0.f, .3f, .6f, .9f}) {
                for (float t : {0.f, .5f, 1.f}) {
                    char what[64];
                    std::snprintf(what, sizeof what, "%s reactive %.1f transparency %.1f", scene.still ? "still" : "moved", r, t);
                    // a standing scene is given the "still" value, a moving one the "moved" value and nothing elsewhere
                    auto table = scene.still ? even(r, r, t, t, false) : even(0, r, 0, t);
                    print(scene.name, v, what, run(ground, scene, truth, v, MASK, &table));
                }
            }
            if (scene.still) for (float small : {.05f, .1f, .2f}) {
                char what[64];
                auto table = even(small, small, small, small, false);
                std::snprintf(what, sizeof what, "still both %.2f", small);
                print(scene.name, v, what, run(ground, scene, truth, v, MASK, &table));
            }
            print(scene.name, v, "table", run(ground, scene, truth, v, MASK, &vk_reactive_tables[v]));
        }
    }
    REQUIRE(seen == 1);
}

// The bounds of "changed" (reactive.h) and what a known surface gets when it changed, with the rest of the table in use; then the
// whole picture marked, and the masks of the picture before.
static void edges(Ground &ground, const std::string &only) {
    int seen = 0;
    for (const Scene &scene : scenes) {
        for (auto v : {UPSCALE_23, UPSCALE_31}) {
            if (run_name(scene, v) != only) continue;
            ++seen;
            auto truth = truth_of(ground, scene);
            print(scene.name, v, "without", run(ground, scene, truth, v, WITHOUT, nullptr));
            for (auto [low, high] : {std::pair{.05f, .15f}, {.1f, .2f}, {.1f, .3f}, {.2f, .4f}}) {
                for (float known : {0.f, .5f, 1.f}) {
                    char what[64];
                    auto table = vk_reactive_tables[v];
                    table.low = low, table.high = high, table.value[REACTIVE_KNOWN][1] = known;
                    std::snprintf(what, sizeof what, "from %.2f to %.2f known %.1f", low, high, known);
                    print(scene.name, v, what, run(ground, scene, truth, v, MASK, &table));
                }
            }
            auto most = vk_reactive_tables[v];
            for (auto &kind : most.value) kind[1] = .9f;
            print(scene.name, v, "reactive 0.9 where changed", run(ground, scene, truth, v, MASK, &most));
            print(scene.name, v, "twin", twin_of(ground, scene, v));
            auto full = even(1, 1, 1, 1);
            print(scene.name, v, "full", run(ground, scene, truth, v, MASK, &full));
            print(scene.name, v, "last", run(ground, scene, truth, v, LAST, &vk_reactive_tables[v]));
        }
    }
    REQUIRE(seen == 1);
}

// Why the pictures `e` are not what the mask is for, against the same library without a mask: `none` the same scene, `twin` its
// twin (`held` above), which has no ghost, `full` the scene with the whole picture marked, where nothing old is left; NULL when they
// are. The rules ask nothing of the mask itself, only of the upscaled pictures. A ghost is what `none` is off by more than
// `twin`, on the thing and behind it; from GHOST on (of 255) three tenths of it must go, a smaller one must not grow.
// The front, the part the thing just reached, has no past there: the twin, which has one, is better than any mask can make it, so
// there the measure is `full`. At most FRONT_PART of what `full` takes away may be left, and at most FRONT_MOST of 255.
// Of the front's part along a slow edge (slow_part) at most SLOW_PART may be left, without a limit in 255: the two limits are
// mixed by that part. (Until m7-reactive20afix1 a thing slow along either axis had the slow limit for its whole front; random 35
// goes by half a drawn pixel sideways and by four down, so two thirds of its front were judged too mildly and the last picture's
// mask passed there with 3.1.)
// A front where marking the whole picture takes less than NOTHING of 255 away holds nothing old that a mask could remove: what
// `none` is off by more than the twin there is the past the twin has and no mask gives. That front has no ghost, and nothing is
// asked there but that it does not grow (random 41 and 56 with 2.3 and the moving sample point, MJS 261227-004322-e508cc: `full`
// took .17 and .49 away, and the old rule refused every mask there, the whole one and the one in use too). A library that takes
// no mask at all has `full` equal to `none` in every scene; `check` refuses that by the whole mask, which must do harm elsewhere.
// The limits were set on the seeds 0 to 29. The nearest that must be refused there, the last picture's mask: .34 or 3.2 left at the
// front, .75 behind. The seeds 30 to 39 were added after that, 40 to 59 after the mix, 60 to 79 after every rule and limit here (no rule was changed for them). Elsewhere no more error, and no less sharp than both the scene without a mask and its twin: what
// `none` has over its twin is old edges.
constexpr double GHOST = 2, STAYS = .7, FRONT_PART = .3, FRONT_MOST = 2.5, SLOW_PART = .5, NOTHING = .5;
static bool stays(double none, double twin, double e) {
    return none - twin >= GHOST ? e - twin > STAYS*(none - twin) : e > 1.02*none + .05;
}

static bool front_ghost(const Errors &none, const Errors &twin, const Errors &full) {
    return none.front - std::min(twin.front, full.front) >= GHOST && none.front - full.front >= NOTHING;
}

static bool front_stays(const Errors &none, const Errors &twin, const Errors &full, const Errors &e, double slow) {
    if (!front_ghost(none, twin, full)) return e.front > 1.02*none.front + .05;
    const double left = e.front - full.front;
    const double ghost = none.front - full.front;   // at least NOTHING
    const double most = slow*SLOW_PART*ghost + (1 - slow)*std::min(FRONT_PART*ghost, FRONT_MOST);
    return left > most;
}

constexpr const char *FRONT_STAYS = "the ghost at its front stays";

// every rule that refuses, in the order `refusal` asks them
static std::vector<const char *> refusals(const Errors &none, const Errors &twin, const Errors &full, const Errors &e, double slow) {
    std::vector<const char *> out;
    if (e.rest > 1.01*none.rest) out.push_back("more error elsewhere");
    if (e.sharp < .985*std::min(none.sharp, twin.sharp)) out.push_back("less sharp");
    if (stays(none.on, twin.on, e.on)) out.push_back("the ghost on it stays");
    if (front_stays(none, twin, full, e, slow)) out.push_back(FRONT_STAYS);
    if (stays(none.behind, twin.behind, e.behind)) out.push_back("the ghost behind it stays");
    return out;
}

static const char *refusal(const Errors &none, const Errors &twin, const Errors &full, const Errors &e, double slow) {
    const auto all = refusals(none, twin, full, e, slow);
    return all.empty() ? nullptr : all[0];
}

// The judge's own noise: two figures nearer than this are the same figure (`near`, `as_none`).
static double noise(double x, double y) { return .005*std::max(x, y) + .01; }

// The known remainder of the 3.1 mask in use (`narrow` 2, reactive.h): in these runs the rule of the front refuses it.
// The mask stays as it is (orchestrator's ruling 2026-12-27, m7-reactive20afix2: the scripted scene of the game decided, .891 of
// the rest without a mask, inside the unchanged 1 % limit; no third repair), and the rules are not loosened: each run is written
// down with the error at its front (of 255) without a mask, with the mask in use and with the whole picture marked, as MJS
// 261228-214314-049848 measured on the RTX 2080 at 8755947048.
// The RTX 5080 (261228-215353-ef6a69) also fits every row within noise().
// Keep one reference per run and the same limits on both cards.
// The residual ghost is front minus full, out of none minus full.
// A run of this list is wrong (mask_wrong) when
//   - another rule than the front's refuses it (they are all asked, not only the first as in `refusal`),
//   - the rule of the front passes it, or the scene without a mask or with the whole one is no longer the one measured: the list
//     is stale and must be written again,
//   - its front is worse than written by more than the judge's noise,
//   - the mask does not lower the front against no mask by more than that noise.
// A run outside the list is held to `refusal` as before.
// `bar 3.1` is the twenty-first (orchestrator's ruling 2026-12-29, m7-fsrlive20a; OPEN, for after 2.0): 2.503 of 255 is left at its
// front, FRONT_MOST is 2.5 and stays. MJS 261229-160211-dc71d8 on the RTX 5080 at b5f77f40a8; 2.482 at 8755947048
// (261228-201909-209065, the same card). Cause: the mask's rule for a texture finer than the picture (reactive.h), without it 2.482
// again (261229-164535-5bfbfc): the wall's pixels beside the bar lose a mark that also covered a little of the bar's front.
// `at_limit`: such a figure lies nearer to the limit than the judge's noise, so another card may pass it. That row is stale only when
// its front is better than written by more than the noise; every other rule holds for it as for the rest.
struct Remainder { const char *run; double none, front, full; bool at_limit = false; };
constexpr Remainder REMAINDERS[] = {
    {"shadow 3.1",    41.810543, 14.841919, 12.285164},
    {"random 7 3.1",  20.305422, 15.838809, 13.865874},
    {"random 12 3.1", 13.246840, 11.125494, 10.196041},
    {"random 13 3.1", 58.296875, 33.076678, 30.114583},
    {"random 15 3.1", 62.041495, 28.334821, 21.237637},
    {"random 17 3.1", 22.349625, 20.838369, 18.674615},
    {"random 18 3.1", 57.402157, 28.651874, 25.738878},
    {"random 25 3.1", 26.751998, 21.732377, 17.677797},
    {"random 27 3.1", 25.610313, 22.710921, 18.279180},
    {"random 30 3.1", 24.337891, 21.960775, 18.003418},
    {"random 37 3.1", 20.185905, 19.411583, 17.570474},
    {"random 39 3.1",  3.291667,  2.786458,  1.857329},
    {"random 47 3.1", 43.936021, 27.128698, 19.089620},
    {"random 49 3.1",  3.132179,  2.752815,  1.828407},
    {"random 50 3.1", 27.191574, 22.799639, 18.473696},
    {"random 57 3.1", 23.142677, 16.887626, 13.435354},
    {"random 60 3.1", 27.891850, 24.410530, 19.516688},
    {"random 62 3.1", 23.917023, 18.774395, 14.828822},
    {"random 67 3.1",  9.569849,  7.437821,  6.503460},
    {"random 70 3.1", 55.500306, 24.579044, 19.016973},
    {"bar 3.1",       19.024,     5.205,     2.702, true},
};
constexpr const char *STALE_GREEN = "a known remainder that the rule of the front passes: the list is stale",
                     *STALE_SCENE = "a known remainder whose scene without a mask or with the whole one is not the one written down: the list is stale",
                     *WORSE = "the ghost at its front is worse than the known remainder written down",
                     *NOT_LOWER = "the mask does not lower the ghost at its front against no mask";

static const Remainder *remainder_of(const std::string &run) {
    for (const Remainder &r : REMAINDERS) if (run == r.run) return &r;
    return nullptr;
}

// What is wrong with the mask in use, `known` its row of the list or NULL; empty: nothing.
static std::vector<const char *> mask_wrong(const Remainder *known, const Errors &none, const Errors &twin, const Errors &full, const Errors &e, double slow) {
    const auto all = refusals(none, twin, full, e, slow);
    if (!known) return all.empty() ? all : std::vector<const char *>{all[0]};
    std::vector<const char *> out;
    bool red = false;
    for (const char *why : all) {
        if (why == FRONT_STAYS) red = true;
        else out.push_back(why);
    }
    if (std::abs(none.front - known->none) > noise(none.front, known->none) || std::abs(full.front - known->full) > noise(full.front, known->full)) out.push_back(STALE_SCENE);
    if (!red && !(known->at_limit && e.front >= known->front - noise(e.front, known->front))) out.push_back(STALE_GREEN);
    if (e.front > known->front + noise(e.front, known->front)) out.push_back(WORSE);
    if (e.front >= none.front - noise(e.front, none.front)) out.push_back(NOT_LOWER);
    return out;
}

static bool near(const Errors &a, const Errors &b) {
    auto same = [](double x, double y) { return std::abs(x - y) <= noise(x, y); };
    return same(a.on, b.on) && same(a.behind, b.behind) && same(a.rest, b.rest) && same(a.front, b.front) && same(a.sharp, b.sharp);
}

// An empty mask is no mask. 2.3 makes the same bytes of both. 3.1 does not (with no mask it reads its own one-pixel picture, with
// one ours, and its pictures differ a little where things move), so there `e` is held to `none` in the ghost's own measure:
// where none has a ghost (GHOST) an empty mask leaves at least EMPTY_KEEPS of it and adds no more than the rest of it; everywhere
// else, and for the rest of the picture and its sharpness, the two are as near as `near` asks.
constexpr double EMPTY_KEEPS = .9;
static bool as_none(const Errors &none, const Errors &twin, const Errors &full, const Errors &e) {
    auto same = [](double x, double y, double ghost) {
        return std::abs(x - y) <= std::max(.005*std::max(x, y) + .01, ghost >= GHOST ? (1 - EMPTY_KEEPS)*ghost : 0);
    };
    return same(e.on, none.on, none.on - twin.on) && same(e.behind, none.behind, none.behind - twin.behind) &&
           same(e.front, none.front, front_ghost(none, twin, full) ? none.front - full.front : 0) &&
           same(e.rest, none.rest, 0) && same(e.sharp, none.sharp, 0);
}

// Each limit of the rules from both sides, on numbers written out by hand: what is just inside passes, what is just outside is refused.
static void rules_hold() {
    const auto of = [](double on, double behind, double front) { Errors e; e.on = on, e.behind = behind, e.front = front, e.rest = e.sharp = 10; return e; };
    const Errors none = of(20, 20, 20), twin = of(10, 10, 10), full = of(10, 10, 10), wide = of(20, 20, 40);
    const auto says = [&](const Errors &n, const Errors &e, double slow, const char *want) {
        const char *why = refusal(n, twin, full, e, slow);
        REQUIRE(want ? why && !std::strcmp(why, want) : !why);
    };
    const char *on = "the ghost on it stays", *behind = "the ghost behind it stays", *front = FRONT_STAYS;
    says(none, of(16.9, 10, 10), false, nullptr), says(none, of(17.1, 10, 10), false, on);
    says(none, of(10, 16.9, 10), false, nullptr), says(none, of(10, 17.1, 10), false, behind);
    says(none, of(10, 10, 12.4), false, nullptr), says(none, of(10, 10, 12.6), false, front);
    says(of(20, 20, 16), of(10, 10, 11.7), false, nullptr), says(of(20, 20, 16), of(10, 10, 11.9), false, front);
    says(none, of(10, 10, 14.9), 1, nullptr), says(none, of(10, 10, 15.1), 1, front);
    says(wide, of(10, 10, 24.9), 1, nullptr), says(wide, of(10, 10, 12.6), 0, front);
    // a front half in a slow strip: the two limits half each, .5*5 + .5*2.5 of a ghost of 10; .5*15 + .5*2.5 of one of 30
    says(none, of(10, 10, 13.7), .5, nullptr), says(none, of(10, 10, 13.8), .5, front);
    says(wide, of(10, 10, 18.7), .5, nullptr), says(wide, of(10, 10, 18.8), .5, front);
    // random 35 with 3.1 as m7-reactive20a measured it (MJS 261226-221415-010da1): a third of its front is slow
    {
        Errors n = of(13.929, 13.774, 19.292), t = of(13.108, 13.580, 16.187), f = of(13.469, 14.966, 16.798);
        n.rest = 12.991, t.rest = 12.989, f.rest = 14.135, n.sharp = 9.955, t.sharp = 9.963, f.sharp = 8.621;
        Errors mask = of(12.847, 13.830, 15.442), last = of(12.646, 13.860, 18.006), empty = of(13.881, 13.766, 19.150);
        mask.rest = 12.979, mask.sharp = 9.922, last.rest = 12.969, last.sharp = 9.915, empty.rest = 12.991, empty.sharp = 9.953;
        const double part = slow_part(21, 21, -1, 2, .25, 2);    // 21 by 21, one to the left and two down, the wall 1.25 to the left
        REQUIRE(part > .34 && part < .35);
        REQUIRE(!refusal(n, t, f, mask, part) && refusal(n, t, f, last, part) && refusal(n, t, f, empty, part));
        REQUIRE(!refusal(n, t, f, last, 1));     // the old rule, the whole front slow: passed, wrongly
        REQUIRE(as_none(n, t, f, empty) && !near(empty, n));
        empty.front = n.front - .11*(n.front - f.front);     // an empty mask that took more than a tenth of the ghost away
        REQUIRE(!as_none(n, t, f, empty));
        empty.front = 19.150, empty.rest = 1.006*n.rest;     // or changed the rest of the picture
        REQUIRE(!as_none(n, t, f, empty));
    }
    // the twin says a ghost of 4 at the front, the whole mask takes .51 of it away: .3 of that may stay; it takes .49 away:
    // no ghost there, the front must only not grow (1.02 times and .05)
    {
        const Errors n = of(10, 10, 14), least = of(10, 10, 13.49), less = of(10, 10, 13.51);
        const auto with = [&](const Errors &f, const Errors &e) { return refusal(n, twin, f, e, 0); };
        REQUIRE(front_ghost(n, twin, least) && !front_ghost(n, twin, less) && !front_ghost(n, twin, n));
        REQUIRE(!with(least, of(10, 10, 13.64)) && with(least, of(10, 10, 13.65)) && !std::strcmp(with(least, n), front));
        REQUIRE(!with(less, n) && !with(less, of(10, 10, 14.32)) && with(less, of(10, 10, 14.34)) && !std::strcmp(with(less, of(10, 10, 14.34)), front));
        REQUIRE(!as_none(n, twin, least, of(10, 10, 13.9)) && as_none(n, twin, least, of(10, 10, 13.95)));
    }
    // The known remainder, each of its rules from both sides: without a mask 20, written 13, the whole mask 10. The front's rule
    // lets 2.5 of that ghost of 10 stay; the noise of 13 is .075, of 20 .11.
    {
        using Reasons = std::vector<const char *>;
        const Remainder k = {"by hand", 20, 13, 10}, high = {"by hand", 20, 19.95, 10}, edge = {"by hand", 20, 12.51, 10, true}, plain = {"by hand", 20, 12.51, 10};
        const auto told = [&](const Remainder *known, const Errors &n, const Errors &e, const Reasons &want) {
            const Reasons got = mask_wrong(known, n, twin, full, e, 0);
            REQUIRE(got.size() == want.size());
            for (size_t i = 0; i < got.size(); ++i) REQUIRE(!std::strcmp(got[i], want[i]));
        };
        told(nullptr, none, of(10, 10, 12.4), {}), told(nullptr, none, of(10, 10, 13), {front});
        told(&k, none, of(10, 10, 13), {}), told(&k, none, of(10, 10, 12.6), {}), told(&k, none, of(10, 10, 12.4), {STALE_GREEN});
        told(&k, none, of(10, 10, 13.07), {}), told(&k, none, of(10, 10, 13.09), {WORSE});
        told(&high, none, of(10, 10, 19.88), {}), told(&high, none, of(10, 10, 19.9), {NOT_LOWER});
        told(&k, none, of(10, 10, 20), {WORSE, NOT_LOWER});
        // written .01 over the limit of 12.5, the noise .073: passed by less than that only where the row says so, never by more
        told(&edge, none, of(10, 10, 12.51), {}), told(&edge, none, of(10, 10, 12.45), {}), told(&edge, none, of(10, 10, 12.43), {STALE_GREEN});
        told(&plain, none, of(10, 10, 12.51), {}), told(&plain, none, of(10, 10, 12.45), {STALE_GREEN});
        told(&edge, none, of(10, 10, 12.58), {}), told(&edge, none, of(10, 10, 12.6), {WORSE}), told(&edge, none, of(10, 17.1, 12.45), {behind});
        // a ghost elsewhere does not hide behind the front's: `refusal` alone stops at the front
        REQUIRE(refusal(none, twin, full, of(10, 17.1, 13), 0) == front);
        told(&k, none, of(10, 17.1, 13), {behind}), told(&k, none, of(10, 16.9, 13), {});
        told(&k, none, of(17.1, 10, 13), {on}), told(&k, none, of(16.9, 10, 13), {});
        Errors more = of(10, 10, 13);
        more.rest = 10.2;
        told(&k, none, more, {"more error elsewhere"});
        more.rest = 10, more.sharp = 9.8;
        told(&k, none, more, {"less sharp"});
        told(&k, of(20, 20, 20.1), of(10, 10, 13), {}), told(&k, of(20, 20, 20.2), of(10, 10, 13), {STALE_SCENE});
        const Errors whole_other = of(10, 10, 10.1);
        REQUIRE(mask_wrong(&k, none, twin, whole_other, of(10, 10, 13), 0) == Reasons{STALE_SCENE});
        REQUIRE(mask_wrong(&k, none, twin, of(10, 10, 10.05), of(10, 10, 13), 0).empty());
    }
    Errors off = of(10, 10, 10);
    off.rest = 10.2;
    says(none, off, 1, "more error elsewhere");
    off.rest = 10, off.sharp = 9.8;
    says(none, off, 1, "less sharp");
    REQUIRE(is_slow(1) && is_slow(-1.25) && !is_slow(1.5) && !is_slow(-1.5) && !is_slow(0) && !is_slow(4));
    // 20 by 10, going 2 sideways and 1 down on the screen: strips of 20 and 18 pixels
    REQUIRE(slow_part(20, 10, 2, 1, 2, 1) == 18/38.);
    REQUIRE(slow_part(20, 10, 2, 1, 1, 1) == 1 && slow_part(20, 10, 2, 1, 2, 2) == 0 && slow_part(20, 10, 2, 1, 1, 2) == 20/38.);
    REQUIRE(slow_part(20, 10, 0, 0, 1, 1) == 0 && slow_part(20, 10, 0, 1, 1, 1) == 1 && slow_part(20, 10, 2, 0, 1, 1) == 1);
}

static bool fault_is(const char *name) {
    const char *fault = std::getenv("REACTIVE_FAULT");
    return fault && !std::strcmp(fault, name);
}

static void check(Ground &ground, const std::string &only) {
    rules_hold();
    // every row of the list is a run of `list`, once
    for (const Remainder &r : REMAINDERS) {
        int runs = 0;
        for (const Scene &scene : scenes) runs += run_name(scene, UPSCALE_31) == r.run;
        REQUIRE(runs == 1 && remainder_of(r.run) == &r);
    }
    REQUIRE(!std::getenv("REACTIVE_FAULT") || fault_is("wide") || fault_is("last") || fault_is("empty"));
    int seen = 0;
    for (const Scene &scene : scenes) {
        for (auto v : {UPSCALE_23, UPSCALE_31}) {
            if (run_name(scene, v) != only) continue;
            ++seen;
            auto truth = truth_of(ground, scene);
            const auto nothing = even(0, 0, 0, 0), whole = even(1, 1, 1, 1);
            const Box a = scene.where(0), b = scene.where(1);
            const bool stands = a.x0 == b.x0 && a.y0 == b.y0;
            const Errors none = run(ground, scene, truth, v, WITHOUT, nullptr), twin = twin_of(ground, scene, v);
            const Errors full = run(ground, scene, truth, v, MASK, &whole);
            print(scene.name, v, "without", none);
            print(scene.name, v, "twin, without", twin);
            // where nothing has a ghost an empty mask is as good as the right one
            const bool ghost = none.on - twin.on >= GHOST || front_ghost(none, twin, full) || none.behind - twin.behind >= GHOST;
            // every scene made to have a ghost must have one, or its checks would ask nothing
            if (&scene < &scenes[named.size()]) REQUIRE(ghost == !(scene.still || !std::strcmp(scene.name, "follow")));
            // the mask in use; or, planted in its place: as wide as the change (the first round's), the last picture's, an empty one
            VkReactiveTable used = fault_is("empty") ? nothing : vk_reactive_tables[v];
            if (fault_is("wide")) used.narrow = 0;
            const char *use = fault_is("wide") ? "mask (planted: wide)" : fault_is("last") ? "mask (planted: last)" : fault_is("empty") ? "mask (planted: empty)" : "mask";
            const Remainder *known = remainder_of(only);
            const struct { const char *what; Mask mode; const VkReactiveTable *table; bool refused; } tries[] = {
                {use, fault_is("last") ? LAST : MASK, &used, false},
                {"planted: empty mask", MASK, &nothing, ghost},
                {"planted: full mask", MASK, &whole, true},
                {"planted: the last picture's mask", LAST, &vk_reactive_tables[v], ghost && !stands},     // what stands has the same mask
            };
            int wrong = 0;
            for (const auto &one : tries) {
                const Errors e = one.table == &whole ? full : run(ground, scene, truth, v, one.mode, one.table);
                const char *why = refusal(none, twin, full, e, scene.slow);
                print(scene.name, v, one.what, e);
                if (&one == &tries[0]) {
                    const auto wrongs = mask_wrong(known, none, twin, full, e, scene.slow);
                    for (const char *reason : wrongs) std::printf("%-12s %s %-32s WRONG: %s\n", scene.name, name_of(v), one.what, reason);
                    if (wrongs.empty() && known)
                        std::printf("%-12s %s %-32s right: known remainder: %s, %.3f (written %.3f; without a mask %.3f, the whole mask %.3f)\n",
                                    scene.name, name_of(v), one.what, FRONT_STAYS, e.front, known->front, none.front, full.front);
                    else if (wrongs.empty()) std::printf("%-12s %s %-32s right: good\n", scene.name, name_of(v), one.what);
                    wrong += !wrongs.empty();
                    continue;
                }
                const bool asked = one.refused;
                const bool good = one.table == &nothing ? (v == UPSCALE_23 ? e.last == none.last : as_none(none, twin, full, e)) && (!one.refused || why) : one.mode == LAST && !one.refused ? true : one.refused == (why != nullptr);
                std::printf("%-12s %s %-32s %s: %s%s\n", scene.name, name_of(v), one.what, good ? "right" : "WRONG", why ? why : "good", asked ? "" : " (not asked)");
                wrong += !good;
            }
            REQUIRE(!wrong);
        }
    }
    REQUIRE(seen == 1);
}

// Passes of the game (tests/vk_reactive_capture.h): drawn at 2x with both versions' masks, and at 4x. `moving`: the 2x passes
// were drawn with the moving sample point (RV_JITTER), each with its shift, which the library is told; that is how it will run
// and what is judged. `still`: the game's points stand, as before the join; shown only. "on": a pixel under a semi-transparent fragment or without a vector whose colour changed since the last pass;
// "behind": such a pixel of the last ten passes, not of this one; "rest": all others. The rest is also told apart (`parts`), and two
// halves of the mask are tried alone: what it marks as changed, and the small values of what merely has no vector. Shown, not judged.
struct Pass { uint32_t head[3]{}; float shift[3]{}; std::vector<u16> colour; std::vector<float> depth, velocity; Bytes mask[2]; };

static std::vector<Pass> passes_of(const char *path, bool low) {
    FILE *file = std::fopen(path, "rb");
    REQUIRE(file);
    std::vector<Pass> out;
    for (Pass p; std::fread(p.head, sizeof p.head, 1, file) == 1; out.push_back(std::move(p)), p = {}) {
        size_t n = size_t(p.head[1])*p.head[2];
        REQUIRE(n && n <= 1280*960);
        p.colour.resize(n);
        REQUIRE(std::fread(p.colour.data(), 2, n, file) == n);
        if (!low) continue;
        p.depth.resize(n), p.velocity.resize(4*n), p.mask[0].resize(n), p.mask[1].resize(n);
        REQUIRE(std::fread(p.shift, sizeof p.shift, 1, file) == 1 && std::abs(p.shift[0]) <= .5f && std::abs(p.shift[1]) <= .5f);
        REQUIRE(std::fread(p.depth.data(), 4, n, file) == n && std::fread(p.velocity.data(), 16, n, file) == n);
        REQUIRE(std::fread(p.mask[0].data(), 1, n, file) == n && std::fread(p.mask[1].data(), 1, n, file) == n);
    }
    REQUIRE(std::feof(file) && !std::fclose(file) && out.size() == FRAMES);
    return out;
}

static Bytes wide(const std::vector<u16> &px) {
    Bytes out(px.size()*4, 255);
    for (size_t i = 0; i < px.size(); ++i)
        for (int k = 0; k < 3; ++k) out[4*i + size_t(k)] = uint8_t(((px[i] >> 5*k) & 31)*255/31);
    return out;
}

// The rest of a picture by what the mask in use says of the pixel; `standing`: its colour was the same in the last ten passes.
// The last three split the unmarked rest by the five passes before (the mask the game made, whatever is tried): FSR 3.1 takes the
// past of a marked pixel and of its eight neighbours away for about four pictures (reactive.h, `narrow`).
constexpr const char *parts[] = {"known", "known and marked", "without a vector", "without one and marked", "standing",
                                 "unmarked, itself marked in the five passes before", "unmarked, only a neighbour was", "unmarked, none near was"};
constexpr int PARTS = 8;
struct Part { double off = 0, step = 0; size_t count = 0; };

// The sample point really moved, by the capture's own account: no pass with the shift of the pass before (but one that begins
// anew), at least eight different ones, none at the middle of the pixel, the same in both versions' runs; `still`: none at all.
// NULL, or what is wrong.
static const char *shifts_wrong(const std::vector<Pass> low[2], bool jittered) {
    std::vector<std::pair<float, float>> seen;
    for (int t = 0; t < FRAMES; ++t) {
        const float *s = low[0][t].shift;
        if (s[0] != low[1][t].shift[0] || s[1] != low[1][t].shift[1] || s[2] != low[1][t].shift[2]) return "the two versions' runs have other shifts";
        if (!jittered) {
            if (s[0] != 0 || s[1] != 0) return "a shift in a run that stands";
            continue;
        }
        if (s[0] == 0 && s[1] == 0) return "a pass without a shift";
        if (t && s[2] == 0 && s[0] == low[0][t-1].shift[0] && s[1] == low[0][t-1].shift[1]) return "a pass with the shift of the pass before";
        if (std::find(seen.begin(), seen.end(), std::pair{s[0], s[1]}) == seen.end()) seen.push_back({s[0], s[1]});
    }
    return jittered && seen.size() < 8 ? "fewer than eight shifts" : nullptr;
}

// A mask made again from the capture with "changed" (reactive.h) altered: a pixel's pair (still, moved) follows from its class and
// cover as in reactive.frag, "changed" from the byte the game made. For looking only: where do the marks act?
// "changed" is read from whichever of the two pictures shows more of it: `narrow` makes one of them a pixel narrower, and that is
// done again here ("marks as wide as the change": not done, the mask before `narrow`; "marks a pixel narrower everywhere": `narrow`
// 1 whatever the table says, the first repair).
static bool remade_fault(const char *name) {
    const char *fault = std::getenv("REACTIVE_FAULT");
    return fault && !std::strcmp(fault, name);
}

// The byte of a value given in byte steps. A tie takes the game's byte: the value lies half way between two bytes (within TIE of
// a step), the game's byte is one of the two, and this pixel's "changed" is the game's own (`own`). 2.3's "still" 0.1 is 25.5
// steps: the renderer's mix of 0.1 with 0.1 under a veil gives a float bit less or more, so the card writes 25 for an unmarked
// pixel under a veil and 26 for one without, and the library tells the two apart (the scripted scene's figure stretch: the rest
// 5.606 with 26 everywhere against 5.678, MJS 261227-114513-c11afa). Anything else is rounded. Planted faults (REACTIVE_FAULT):
// `tie` never takes the game's byte; `step` takes it whenever it is one step from the rounded one.
constexpr float TIE = .01f;
static uint8_t byte_of(float steps, uint8_t game, bool own, bool *tied = nullptr) {
    const float low = std::floor(steps);
    const uint8_t rounded = uint8_t(std::floor(steps + .5f));
    bool tie = own && std::abs(steps - low - .5f) <= TIE && (game == low || game == low + 1);
    if (remade_fault("tie")) tie = false;
    if (remade_fault("step")) tie = own && std::abs(int(game) - int(rounded)) == 1;
    if (tied) *tied = tie && game != rounded;
    return tie ? game : rounded;
}

// `ties`, if asked for: how many bytes took the game's byte at a tie instead of the rounded one (added to).
static Bytes remade(const char *what, const VkReactiveTable &table, const Pass &p, int image, int t, uint32_t w, uint32_t h, size_t *ties = nullptr) {
    const size_t n = size_t(w)*h;
    std::vector<float> still(n), moved(n), changed(n), narrow;
    std::vector<uint8_t> own(n);    // "changed" is the one read from the game's bytes: no variant altered it, no narrowing here
    const bool judged = t >= FRAMES - JUDGED;
    const auto is = [what](const char *name) { return !std::strcmp(what, name); };
    for (size_t at = 0; at < n; ++at) {
        const float *v = &p.velocity[4*at];
        const int kind = std::min(int(v[3] + .5f), 3);
        const float veil = std::min(v[2]*table.gain, 1.f);
        still[at] = table.value[kind][2*image] + (table.value[REACTIVE_SEMI][2*image] - table.value[kind][2*image])*veil;
        moved[at] = table.value[kind][2*image+1] + (table.value[REACTIVE_SEMI][2*image+1] - table.value[kind][2*image+1])*veil;
        // A byte says "changed" only to half a step: every value of [lo, hi] makes it. One both pictures' bytes allow is taken
        // (the middle of what they share), so an unmarked pixel stays unmarked in both; where they share none (`narrow`: one
        // picture shows less), the picture that shows more. REACTIVE_FAULT=max is the planted fault: the larger of the two
        // readings, which marks every pixel whose other picture's "still" byte was rounded up (2.3: 0.1 is byte 26).
        float c = 0, lo = 0, hi = 1, most = 0;
        for (int i = 0; i < 2; ++i) {
            const float a = table.value[kind][2*i] + (table.value[REACTIVE_SEMI][2*i] - table.value[kind][2*i])*veil;
            const float b = table.value[kind][2*i+1] + (table.value[REACTIVE_SEMI][2*i+1] - table.value[kind][2*i+1])*veil;
            if (!(b > a)) continue;
            const float least = std::clamp(((p.mask[i][at] - .5f)/255 - a)/(b - a), 0.f, 1.f), top = std::clamp(((p.mask[i][at] + .5f)/255 - a)/(b - a), 0.f, 1.f);
            lo = std::max(lo, least), hi = std::min(hi, top);
            most = std::max(most, (least + top)/2);
            c = std::max(c, std::clamp((p.mask[i][at]/255.f - a)/(b - a), 0.f, 1.f));
        }
        if (!remade_fault("max")) c = lo <= hi ? (lo + hi)/2 : most;
        const float read = c;
        if (is("marks in the judged passes alone") && !judged) c = 0;
        if (is("marks before them alone") && judged) c = 0;
        if (is("no marks where it begins anew") && (!t || p.shift[2] != 0)) c = 0;
        if (is("marks in the first picture alone") && image == 1) c = 0;
        if (is("marks in the second alone") && image == 0) c = 0;
        if (is("half the marks")) c *= .5f;
        if (is("marks from a half on") && c < .5f) c = 0;
        if (is("no marks on pixels of no class") && kind == REACTIVE_NONE) c = 0;
        if (is("no marks on pixels without a record") && kind == REACTIVE_NO_RECORD) c = 0;
        if (is("no marks on lost pixels") && kind == REACTIVE_LOST) c = 0;
        if (is("no marks under a veil") && veil > 0) c = 0;
        changed[at] = c;
        own[at] = c == read;
    }
    const float mode = is("marks a pixel narrower everywhere") ? 1 : table.narrow;
    if (mode != 0 && image == 0 && !is("marks as wide as the change")) {
        narrow = changed;
        for (int y = 0; y < int(h); ++y)
            for (int x = 0; x < int(w); ++x)
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) {
                        const int nx = x + dx, ny = y + dy;
                        if (nx >= 0 && ny >= 0 && nx < int(w) && ny < int(h)) narrow[size_t(y)*w + size_t(x)] = std::min(narrow[size_t(y)*w + size_t(x)], changed[size_t(ny)*w + size_t(nx)]);
                    }
        if (mode == 2) {        // a thin change keeps its marks: no wide one beside it brings them back (reactive.h)
            std::vector<float> kept = narrow;
            for (int y = 0; y < int(h); ++y)
                for (int x = 0; x < int(w); ++x) {
                    float core = 0;
                    for (int dy = -1; dy <= 1; ++dy)
                        for (int dx = -1; dx <= 1; ++dx) {
                            const int nx = x + dx, ny = y + dy;
                            if (nx >= 0 && ny >= 0 && nx < int(w) && ny < int(h)) core = std::max(core, narrow[size_t(ny)*w + size_t(nx)]);
                        }
                    if (core < changed[size_t(y)*w + size_t(x)]) kept[size_t(y)*w + size_t(x)] = changed[size_t(y)*w + size_t(x)];
                }
            narrow = kept;
        }
        for (size_t at = 0; at < n; ++at) own[at] = own[at] && narrow[at] == changed[at];
        changed = narrow;
    }
    Bytes out(n);
    for (uint32_t y = 0; y < h; ++y) {
        for (uint32_t x = 0; x < w; ++x) {
            const size_t at = size_t(y)*w + x;
            float c = changed[at];
            const float steps = (still[at] + (moved[at] - still[at])*c)*255;
            bool tied = false;
            out[at] = byte_of(steps, p.mask[image][at], own[at], &tied);
            if (ties) *ties += tied;
        }
    }
    return out;
}

// How many bytes of `made` are other than the game's own mask: "marks as they are" must give it back, or the variants beside it
// say nothing. With `narrow` the first picture is narrowed again by this file's working-out, so only the second is held to it.
// Every difference counts (a tie has taken the game's byte in `byte_of` already); `step`: one step off, `more`: further.
struct Others { size_t other = 0, step = 0, more = 0; };

static Others other_bytes(const Bytes &made, const Bytes &game) {
    REQUIRE(made.size() == game.size() && !game.empty());
    Others o;
    for (size_t i = 0; i < game.size(); ++i) {
        const int d = std::abs(int(made[i]) - int(game[i]));
        if (d) ++o.other, ++(d == 1 ? o.step : o.more);
    }
    return o;
}

// The shift the library is told is the picture's own: told the shift of the pass before or after, the picture is further off
// WHERE THE LIBRARY KNOWS WHERE THE PAST BELONGS: pixels at rest with a known vector. A pixel without a vector is taken as
// standing; in a scripted scene it is not (the wall scrolls), its past lies beside it by the scroll, and a neighbour's shift moves
// that by a part of a pixel either way (the figure stretch, MJS 261227-114513-c11afa: the whole picture 6.418 with its own shift,
// 6.414 with the one before, 6.428 after; none of its pixels has a vector). So the rule asks only where it has ground: at least a
// hundredth of the picture at rest with a known vector, a pass. 0: no ground, 1: the own shift is the best, 2: it is not.
// REACTIVE_FAULT=ground is the planted fault: any count is ground.
static int shift_rule(size_t known, size_t picture, double own, double before, double after) {
    if (known*100 < picture && !remade_fault("ground")) return 0;
    return before > own && after > own ? 1 : 2;
}

// `remade` on masks worked out here from the definition (reactive.h, `value`), no renderer and no library: every class, veils,
// unmarked and marked pixels; with `narrow` a picture without marks, or one "changed" for all of it. First by hand the
// pixel the scripted scene's figure stretch is full of: no vector, no veil, unmarked.
static void remade_check() {
    constexpr uint32_t rw = 64, rh = 48;
    size_t pictures = 0;
    for (int version = 0; version < 2; ++version) {
        const VkReactiveTable &table = vk_reactive_tables[version];
        for (u32 seed = 0; seed < 8; ++seed) {
            Pass p;
            const size_t n = size_t(rw)*rh;
            p.velocity.assign(4*n, 0), p.mask[0].resize(n), p.mask[1].resize(n);
            u32 state = 0x9E3779B9u*(seed + 1) + u32(version);
            const auto next = [&state] { state = state*1664525u + 1013904223u; return (state >> 8)/double(1 << 24); };
            const double one = .25 + .75*next();
            for (size_t at = 0; at < n; ++at) {
                const bool hand = !seed && !at;
                const int kind = hand ? REACTIVE_NONE : int(next()*4);
                const double cover = hand || next() < .5 ? 0 : next()*.25;
                const double c = hand ? 0 : table.narrow != 0 ? (seed & 1 ? one : 0) : next() < .5 ? 0 : next();
                p.velocity[4*at+2] = float(cover), p.velocity[4*at+3] = float(kind);
                const double veil = std::min(double(float(cover))*table.gain, 1.0);
                for (int i = 0; i < 2; ++i) {
                    const double a = table.value[kind][2*i] + (double(table.value[REACTIVE_SEMI][2*i]) - table.value[kind][2*i])*veil;
                    const double b = table.value[kind][2*i+1] + (double(table.value[REACTIVE_SEMI][2*i+1]) - table.value[kind][2*i+1])*veil;
                    p.mask[i][at] = uint8_t(std::floor((a + (b - a)*c)*255 + .5));
                }
            }
            if (!seed && !version) REQUIRE(p.mask[0][0] == 0 && p.mask[1][0] == 26);    // 2.3 by hand: 0 and 0.1
            for (int i = 0; i < 2; ++i) {
                size_t ties = 0;
                const Bytes made = remade("marks as they are", table, p, i, FRAMES - 1, rw, rh, &ties);
                if (!seed) REQUIRE(made[0] == p.mask[i][0]);        // the unmarked pixel without a vector stays unmarked
                // with `narrow` and marks, the first picture is narrowed from readings that differ a little from pixel to pixel
                const bool held = i == 1 || table.narrow == 0 || !(seed & 1);
                const Others same = other_bytes(made, p.mask[i]);
                if (held) REQUIRE(same.other == 0 && ties == 0);
                const Bytes none = remade("marks in the judged passes alone", table, p, i, 0, rw, rh);     // altered: really other bytes
                if (seed & 1 || table.narrow == 0) REQUIRE(other_bytes(none, p.mask[i]).other > n/8);
                pictures += held;
            }
            if (!seed && !version) {
                // The tie by hand, as the card writes it: the same unmarked pixel with 25 for 0.1 (25.5 steps). Made again it is
                // the game's 25, counted as a tie; with its marks taken away by a variant that alters nothing on it, 25 too; and
                // the pixel stays unmarked in the first picture.
                p.mask[1][0] = 25;
                size_t ties = 0;
                const Bytes second = remade("marks as they are", table, p, 1, FRAMES - 1, rw, rh, &ties);
                REQUIRE(second[0] == 25 && ties == 1);
                REQUIRE(other_bytes(second, p.mask[1]).other == 0);
                REQUIRE(remade("half the marks", table, p, 1, FRAMES - 1, rw, rh)[0] == 25);
                REQUIRE(remade("marks as they are", table, p, 0, FRAMES - 1, rw, rh)[0] == 0);
                p.mask[1][0] = 26;
            }
        }
    }
    // The byte's rule by hand: a tie takes the game's byte, either neighbour; not a byte two away; not away from a tie (25.8;
    // the fault `max` is one step off at 0.556); not where a variant altered the pixel's "changed".
    bool tied = false;
    REQUIRE(byte_of(25.5f, 25, true, &tied) == 25 && tied);
    REQUIRE(byte_of(25.5f, 26, true, &tied) == 26 && !tied);
    REQUIRE(byte_of(25.5f, 24, true, &tied) == 26 && !tied);
    REQUIRE(byte_of(25.8f, 25, true, &tied) == 26 && !tied);
    REQUIRE(byte_of(.556f, 0, true, &tied) == 1 && !tied);
    REQUIRE(byte_of(25.5f, 25, false, &tied) == 26 && !tied);
    const Others hand = other_bytes({26, 1, 27, 26, 26}, {26, 0, 25, 25, 24});
    REQUIRE(hand.other == 4 && hand.step == 2 && hand.more == 2);
    // The shift's rule on the card run's own figures (MJS 261227-114513-c11afa; pixels a pass at rest with a known vector, how
    // far they are off with the own shift, the one before, the one after): the boss's two stretches have ground and the own
    // shift is the best, with 2.3 and 3.1; the scripted scene's two have none (no pixel with a vector), whatever its figures say.
    const size_t whole = size_t(2*w)*(2*h);
    REQUIRE(shift_rule(176678, whole, .835, 1.141, 1.152) == 1 && shift_rule(176678, whole, .856, 1.038, 1.091) == 1);
    REQUIRE(shift_rule(32539, whole, 4.170, 5.203, 4.769) == 1 && shift_rule(32539, whole, 4.170, 4.779, 4.750) == 1);
    REQUIRE(shift_rule(0, whole, 6.418, 6.414, 6.428) == 0);
    REQUIRE(shift_rule(0, whole, 5.981, 5.873, 6.268) == 0);
    // with ground a neighbour's shift that is as good or better is refused, each side; just under a hundredth is no ground
    REQUIRE(shift_rule(32539, whole, 4.170, 4.170, 4.750) == 2 && shift_rule(32539, whole, 4.170, 4.779, 4.169) == 2);
    REQUIRE(shift_rule(whole/100, whole, 2, 1, 3) == 2 && shift_rule(whole/100 - 1, whole, 2, 1, 3) == 0);
    std::printf("remade: %zu masks given back byte for byte, each another one with its marks taken away; a tie by hand takes the game's byte, five that are not ties do not;"
                " the shift's rule holds on the card run's eight rows\n", pictures);
}

// A picture to look at, the last pass: above, the pass drawn at 4x, upscaled without a mask, upscaled with it; below, where each
// pixel is counted (red: on, blue: behind, grey: the rest, white where the mask marks it), and how far the two are off, eight
// times enlarged. P6, FOLDER/NAME-VERSION.ppm.
static void sheet(const char *folder, const char *name, UpscaleVersion version, const Bytes &truth, const Bytes &none, const Bytes &mask,
                  const std::vector<Bytes> &moving, const std::vector<Pass> &low, uint32_t W2, uint32_t H2) {
    REQUIRE(truth.size() == size_t(W2)*H2*4 && none.size() == truth.size() && mask.size() == truth.size());
    Bytes out(size_t(3*W2)*(2*H2)*3);
    const int t = FRAMES - 1;
    const Pass &p = low[size_t(t)];
    for (uint32_t y = 0; y < H2; ++y) {
        for (uint32_t x = 0; x < W2; ++x) {
            const size_t i = size_t(y)*W2 + x, at = size_t(y/2)*(W2/2) + x/2;
            int place = moving[size_t(t)][at] ? 0 : 2;
            for (int back = 1; back <= 10 && place == 2; ++back) if (moving[size_t(t-back)][at]) place = 1;
            const bool marked = std::max(p.mask[0][at], p.mask[1][at]) > 32;
            const uint8_t map[3][3] = {{160, 0, 0}, {0, 0, 160}, {96, 96, 96}};
            for (int k = 0; k < 3; ++k) {
                auto put = [&](uint32_t col, uint32_t row, int v) { out[(size_t(row*H2 + y)*3*W2 + col*W2 + x)*3 + size_t(k)] = uint8_t(std::clamp(v, 0, 255)); };
                put(0, 0, truth[4*i+size_t(k)]), put(1, 0, none[4*i+size_t(k)]), put(2, 0, mask[4*i+size_t(k)]);
                put(0, 1, place == 2 && marked ? 255 : map[place][k]);
                put(1, 1, 8*int(gap(none, truth, i))), put(2, 1, 8*int(gap(mask, truth, i)));
            }
        }
    }
    const std::string path = std::string(folder) + "/" + name + "-" + name_of(version) + ".ppm";
    FILE *file = std::fopen(path.c_str(), "wb");
    REQUIRE(file && std::fprintf(file, "P6\n%u %u\n255\n", 3*W2, 2*H2) > 0 && std::fwrite(out.data(), 1, out.size(), file) == out.size() && !std::fclose(file));
    std::printf("%-12s %s sheet %s\n", name, name_of(version), path.c_str());
}

static void replay(const char *name, bool jittered, char **files) {
    std::vector<Pass> low[2] = {passes_of(files[0], true), passes_of(files[1], true)}, high = passes_of(files[2], false);
    const uint32_t w = low[0][0].head[1], h = low[0][0].head[2];
    for (int t = 0; t < FRAMES; ++t) {
        for (auto &one : low) REQUIRE(one[t].head[0] == high[t].head[0] && one[t].head[1] == w && one[t].head[2] == h);
        REQUIRE(high[t].head[1] == 2*w && high[t].head[2] == 2*h && low[0][t].colour == low[1][t].colour);
    }
    const char *why = shifts_wrong(low, jittered);
    if (why) std::fprintf(stderr, "%s: %s\n", name, why);
    REQUIRE(!why);
    if (jittered) {     // the planted faults of shifts_wrong, on the shifts alone: a pass with the shift of the pass before; none at all
        std::vector<Pass> bad[2] = {std::vector<Pass>(FRAMES), std::vector<Pass>(FRAMES)};
        for (auto &one : bad) for (int t = 0; t < FRAMES; ++t) std::copy(low[0][t].shift, low[0][t].shift + 3, one[t].shift);
        for (auto &one : bad) std::copy(one[7].shift, one[7].shift + 2, one[8].shift), one[8].shift[2] = 0;
        why = shifts_wrong(bad, true);
        REQUIRE(why && !std::strcmp(why, "a pass with the shift of the pass before"));
        for (auto &one : bad) for (Pass &p : one) p.shift[0] = p.shift[1] = 0;
        why = shifts_wrong(bad, true);
        REQUIRE(why && !std::strcmp(why, "a pass without a shift"));
        why = shifts_wrong(low, false);
        REQUIRE(why && !std::strcmp(why, "a shift in a run that stands"));
        std::printf("%-12s planted: a pass with the shift of the pass before, passes without a shift, a moving run read as standing: refused\n", name);
        int resets = 0;
        std::string where;
        for (int t = 1; t < FRAMES; ++t) if (low[0][t].shift[2] != 0) ++resets, where += " " + std::to_string(t);
        std::printf("%-12s the sample point: %d passes, each with another shift than the pass before; %d of them begin anew (the passes%s of 0..%d; judged from %d on)\n",
                    name, FRAMES, resets, where.c_str(), FRAMES - 1, FRAMES - JUDGED);
    }
    std::vector<Bytes> moving(FRAMES, Bytes(size_t(w)*h));
    for (int t = 1; t < FRAMES; ++t) {
        const Pass &p = low[0][t], &q = low[0][t-1];
        for (size_t i = 0; i < size_t(w)*h; ++i) {
            int change = 0;
            for (int k = 0; k < 15; k += 5) change = std::max(change, std::abs((p.colour[i] >> k & 31) - (q.colour[i] >> k & 31)));
            moving[t][i] = change > 2 && (p.velocity[4*i+2] > .02f || p.velocity[4*i+3] > 1);
        }
    }
    std::vector<Bytes> still(FRAMES, Bytes(size_t(w)*h));
    for (int t = 10; t < FRAMES; ++t) {
        for (size_t i = 0; i < size_t(w)*h; ++i) {
            still[t][i] = 1;
            for (int back = 1; back <= 10; ++back) still[t][i] &= low[0][t].colour[i] == low[0][t-back].colour[i];
        }
    }
    Ground ground(w, h, 2*w, 2*h);
    int wrong = 0;
    for (auto version : {UPSCALE_23, UPSCALE_31}) {
        std::vector<Errors> got;
        // the two "shift of" are planted: no mask, and the library told the shift of the pass before, or of the pass after.
        // The ones after them are shown only (`remade` below): where the marks ("changed") do their harm or good.
        for (const char *what : {"without", "mask", "empty", "full", "last", "changed alone", "small values alone", "shift of the pass before", "shift of the pass after",
                                 "marks as they are", "marks in the judged passes alone", "marks before them alone", "no marks where it begins anew",
                                 "marks in the first picture alone", "marks in the second alone", "half the marks", "marks from a half on",
                                 "no marks on pixels of no class", "no marks on pixels without a record", "no marks on lost pixels", "no marks under a veil",
                                 "marks as wide as the change", "marks a pixel narrower everywhere"}) {
            const int told = !std::strcmp(what, "shift of the pass before") ? -1 : !std::strcmp(what, "shift of the pass after") ? 1 : 0;
            const bool again = !std::strncmp(what, "marks", 5) || !std::strncmp(what, "no marks", 8) || !std::strncmp(what, "half", 4);
            if ((told || again) && !jittered) continue;
            Errors e;
            double sum[3]{};
            size_t count[3]{}, bytes = 0, ties = 0;
            Others back;
            Part part[PARTS];
            Bytes shown;
            REQUIRE(!upscale_open(&ground.dev, version, {w, h, 2*w, 2*h}));
            for (int t = 0; t < FRAMES; ++t) {
                const Pass &p = low[version][t];
                VkImage images[2]{};
                if (std::strcmp(what, "without") && !told) {
                    for (int i = 0; i < 2; ++i) {
                        Bytes used = low[version][!std::strcmp(what, "last") && t ? t-1 : t].mask[i];
                        if (!std::strcmp(what, "empty")) std::fill(used.begin(), used.end(), 0);
                        if (!std::strcmp(what, "full")) std::fill(used.begin(), used.end(), 255);
                        if (again) used = remade(what, vk_reactive_tables[version], p, i, t, w, h, &ties);
                        if (!std::strcmp(what, "marks as they are") && (i == 1 || vk_reactive_tables[version].narrow == 0)) {
                            const Others o = other_bytes(used, p.mask[i]);
                            back.other += o.other, back.step += o.step, back.more += o.more, bytes += used.size();
                        }
                        // one of a version's two images holds "changed" as it is, the other has the small values too (vk_reactive_tables)
                        for (size_t at = 0; at < used.size(); ++at) {
                            const int a = p.mask[i][at], b = p.mask[1-i][at];
                            if (!std::strcmp(what, "changed alone")) used[at] = uint8_t(std::min(a, b));
                            if (!std::strcmp(what, "small values alone")) used[at] = uint8_t(std::max(a - b, 0));
                        }
                        upload(ground.g, ground.mask[i], ground.k[i], used.data(), used.size());
                        images[i] = ground.mask[i].image;
                    }
                }
                const float *shift = low[version][std::clamp(t + told, 0, FRAMES - 1)].shift;
                Bytes made = ground.step(wide(p.colour), p.depth.data(), p.velocity.data(), images, shift[0], shift[1], !t || p.shift[2] != 0);
                if (t < FRAMES - JUDGED) continue;
                if (t == FRAMES - 1) shown = made;
                Bytes truth = wide(high[t].colour);
                for (uint32_t y = 0; y < 2*h; ++y) {
                    for (uint32_t x = 0; x < 2*w; ++x) {
                        size_t at = size_t(y/2)*w + x/2;
                        int place = moving[t][at] ? 0 : 2;
                        for (int back = 1; back <= 10 && place == 2; ++back) if (moving[t-back][at]) place = 1;
                        sum[place] += gap(made, truth, size_t(y)*2*w + x);
                        ++count[place];
                        if (place != 2) continue;
                        const bool known = int(p.velocity[4*at+3] + .5f) == 1, marked = std::max(p.mask[0][at], p.mask[1][at]) > 32;
                        int before = 7;     // 5: itself marked in t-5..t-1, 6: one of its eight neighbours, 7: none of the nine
                        for (int back = 1; back <= 5 && before != 5; ++back) {
                            const Pass &was = low[version][t-back];
                            for (int dy = -1; dy <= 1; ++dy) {
                                for (int dx = -1; dx <= 1; ++dx) {
                                    const int nx = int(x/2) + dx, ny = int(y/2) + dy;
                                    if (nx < 0 || ny < 0 || nx >= int(w) || ny >= int(h)) continue;
                                    const size_t n = size_t(ny)*w + size_t(nx);
                                    if (std::max(was.mask[0][n], was.mask[1][n]) > 32) before = dx || dy ? std::min(before, 6) : 5;
                                }
                            }
                        }
                        for (int k : {(known ? 0 : 2) + marked, 4, before}) {
                            if (k == 4 && !still[t][at]) continue;
                            if (k >= 5 && marked) continue;
                            const size_t i = size_t(y)*2*w + x;
                            part[k].off += gap(made, truth, i);
                            if (x + 1 < 2*w) for (size_t j = 0; j < 3; ++j) part[k].step += std::abs(made[4*i+j] - made[4*i+4+j])/3.0;
                            ++part[k].count;
                        }
                    }
                }
            }
            REQUIRE(!upscale_close());
            REQUIRE(count[0] && count[2]);
            for (int k = 0; k < PARTS; ++k)
                std::printf("%-12s %s %-18s rest, %-22s %7zu pixels, off %7.3f sharp %7.3f\n", name, name_of(version), what, parts[k], part[k].count/JUDGED,
                            part[k].off/double(std::max<size_t>(part[k].count, 1)), part[k].step/double(std::max<size_t>(part[k].count, 1)));
            e.on = sum[0]/double(count[0]), e.behind = count[1] ? sum[1]/double(count[1]) : 0, e.rest = sum[2]/double(count[2]);
            e.all = (sum[0] + sum[1] + sum[2])/double(count[0] + count[1] + count[2]);
            e.known_count = part[0].count/JUDGED, e.known = part[0].off/double(std::max<size_t>(part[0].count, 1));
            e.last = std::move(shown);
            print(name, version, what, e);
            std::printf("%-12s %s %-18s the whole picture %7.3f: on %zu pixels a pass, behind %zu, rest %zu\n", name, name_of(version), what, e.all,
                        count[0]/JUDGED, count[1]/JUDGED, count[2]/JUDGED);
            got.push_back(std::move(e));
            if (!std::strcmp(what, "marks as they are")) {
                // not the end of the run: the judged figures below do not pass through `remade`, and are printed whatever this says
                const bool given_back = bytes >= size_t(FRAMES)*w*h && back.other*1000 <= bytes;
                std::printf("%-12s %s the marks made again: %zu of %zu bytes other than the game's mask (%zu one step off, %zu more; limit one in a thousand);"
                            " %zu ties between two bytes took the game's byte: %s\n", name, name_of(version), back.other, bytes, back.step, back.more, ties,
                            given_back ? "given back" : "NOT given back");
                wrong += !given_back;
            }
        }
        // the ghost less with the mask, nothing else worse, and an empty mask as none; a full one is only shown
        const bool good = got[1].on < got[0].on && got[1].rest <= 1.01*got[0].rest && near(got[2], got[0]);
        if (jittered) {     // the remaking gives the mask back: its variants say something. Not the end of the run (as above).
            REQUIRE(got.size() == 23);
            const bool as_made = near(got[9], got[1]);
            if (!as_made) std::printf("%-12s %s the marks made again are NOT judged as the game's mask\n", name, name_of(version));
            wrong += !as_made;
        }
        if (!jittered) {
            std::printf("%-12s %s still: %s, shown and not judged\n", name, name_of(version), good ? "inside the limits" : "outside the limits");
            continue;
        }
        // The shift the library is told is the picture's own (shift_rule): asked where the stretch has ground, and said aloud where
        // it has none; tools/pc/reactive_play.py holds which stretches are asked to its own list.
        const int shift = shift_rule(got[0].known_count, size_t(2*w)*(2*h), got[0].known, got[7].known, got[8].known);
        const bool own = shift != 2;
        std::printf("%-12s %s moving: the rest with the mask %.3f of %.3f without (limit 1.01); at rest with a known vector %zu pixels a pass, off %.3f, with the shift of"
                    " the pass before %.3f, after %.3f (the whole picture %.3f, %.3f, %.3f): %s\n", name, name_of(version), got[1].rest/got[0].rest, got[0].rest,
                    got[0].known_count, got[0].known, got[7].known, got[8].known, got[0].all, got[7].all, got[8].all,
                    shift == 1 ? "the picture's own shift is the best" : shift ? "NOT the picture's own shift" : "no ground for the shift, not asked");
        std::printf("%-12s %s shift: %s\n", name, name_of(version), shift ? "asked" : "no ground");
        if (const char *folder = std::getenv("REACTIVE_SHEET")) sheet(folder, name, version, wide(high[FRAMES-1].colour), got[0].last, got[1].last, moving, low[version], 2*w, 2*h);
        std::printf("%-12s %s %s\n", name, name_of(version), good && own ? "right" : "WRONG");
        std::fflush(stdout);
        wrong += !(good && own);
    }
    REQUIRE(!wrong);
}

// the smallest value each picture may have on a pixel without a vector, 0..255, by version: what the game's passes are held to
static void floors() {
    for (const auto &t : vk_reactive_tables)
        for (int k : {0, 2}) {
            float least = 1;
            for (int kind : {REACTIVE_NONE, REACTIVE_NO_RECORD, REACTIVE_LOST}) least = std::min({least, t.value[kind][k], t.value[kind][k+1]});
            std::printf("%d ", int(std::floor(least*255)));
        }
    std::puts("");
}

int main(int argc, char **argv) {
    REQUIRE(argc >= 2);
    if (!std::strcmp(argv[1], "floors")) return floors(), 0;
    if (!std::strcmp(argv[1], "remade")) return remade_check(), 0;
    if (!std::strcmp(argv[1], "replay")) {
        REQUIRE(argc == 7 && (!std::strcmp(argv[3], "still") || !std::strcmp(argv[3], "moving")));
        replay(argv[2], !std::strcmp(argv[3], "moving"), argv + 4);
        std::puts("reactive upscale: done");
        return 0;
    }
    if (!std::strcmp(argv[1], "list")) {
        for (const Scene &scene : scenes) for (auto v : {UPSCALE_23, UPSCALE_31}) std::puts(run_name(scene, v).c_str());
        return 0;
    }
    REQUIRE(argc == 3);
    Ground ground(w, h, W, H);
    if (!std::strcmp(argv[1], "measure")) measure(ground, argv[2]);
    else if (!std::strcmp(argv[1], "edges")) edges(ground, argv[2]);
    else if (!std::strcmp(argv[1], "check")) check(ground, argv[2]);
    else REQUIRE(!"a known mode");
    std::puts("reactive upscale: done");
}
