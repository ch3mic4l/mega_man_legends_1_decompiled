// The mask for what has no motion data (src/pc/gpu/vk/reactive.h) in front of both upscaler versions, on made-up pictures:
// the game's renderer draws them at 2x with a moving sample point, both libraries make 4x of it, and the same picture drawn at
// 4x by the renderer is what it should be. What is measured is the mean distance of a colour byte from that picture, over the thing
// that moves ("on it"), over the places it left in the last ten pictures ("behind it": the ghost) and over the rest.
//   pc_reactive_upscale list              `SCENE VERSION`, one a line: each is a run of its own (reactive_unit.sh)
//   pc_reactive_upscale measure RUN       a line of `list`, a grid of values: where the table's values come from
//   pc_reactive_upscale edges RUN         the table in use with other bounds for "changed" and other values on known surfaces
//   pc_reactive_upscale replay NAME LOW0 LOW1 HIGH     recorded passes of the game (tools/pc/reactive_play.py)
//   pc_reactive_upscale floors            the smallest value a pixel without a vector may have
//   pc_reactive_upscale check RUN         the values in use, held to the rules of `refusal` below; an empty, a full and the last
//                                         picture's mask must break them
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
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
    bool slow = false;                      // `is_slow` below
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

// A thing drawn with the moving sample point that goes by less than three drawn pixels a picture over what is behind it, along either
// axis. The sample point moves an edge by up to one pixel, so such an edge may look as if it went by one, which reactive.h leaves
// out on purpose: there the first pixel past it is seen in some pictures only. x and y in PS1 pixels.
static bool is_slow(double x, double y) {
    x = std::abs(x)*LOW, y = std::abs(y)*LOW;
    return (x > 0 && x < 3) || (y > 0 && y < 3);
}

// The same things at other places, sizes, speeds and directions, over a wall that may move too (a camera): fixed seeds.
static Scene random_scene(u32 seed) {
    static const char *names[] = {"random 0", "random 1", "random 2", "random 3", "random 4", "random 5", "random 6", "random 7", "random 8", "random 9",
        "random 10", "random 11", "random 12", "random 13", "random 14", "random 15", "random 16", "random 17", "random 18", "random 19",
        "random 20", "random 21", "random 22", "random 23", "random 24", "random 25", "random 26", "random 27", "random 28", "random 29",
        "random 30", "random 31", "random 32", "random 33", "random 34", "random 35", "random 36", "random 37", "random 38", "random 39"};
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
    }, kind < 4 ? pan : 0, kind < 4 && is_slow(dx + part - pan, dy)};     // the bar has no moving sample point
}

static std::vector<Scene> all_scenes() {
    auto all = named;
    for (u32 seed = 0; seed < 40; ++seed) all.push_back(random_scene(seed));
    return all;
}

static const std::vector<Scene> scenes = all_scenes();

static double halton(int i, int base) {
    double v = 0, f = 1;
    for (; i; i /= base) { f /= base; v += f*(i % base); }
    return v - .5;
}

static void picture(const Scene &scene, int t, Shift s) {
    send({0xe3000000, 0xe4000000u | u32(PW-1) | u32(PH-1) << 10, 0xe5000000, 0xe6000000});
    send({0x02000000, 0, xy(PW, PH)});
    scene.draw(s, t);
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
        REQUIRE(!vkdev_open(&dev, VK_FORMAT_R8G8B8A8_UNORM, nullptr, error, sizeof error));
        REQUIRE(!gpu_vk_init(LOW, nullptr, error, sizeof error));
        REQUIRE(!gpu_vk_move(&dev, error, sizeof error));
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
struct Errors { double on = 0, behind = 0, rest = 0, front = 0, sharp = 0; Bytes last; };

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
// Of a slow thing (is_slow) at most SLOW_PART may be left, without a limit in 255.
// The limits were set on the seeds 0 to 29. The nearest that must be refused there, the last picture's mask: .34 or 3.2 left at the
// front, .53 at a slow thing's, .75 behind. The seeds 30 to 39 were added after that. Elsewhere no more error, and no less sharp than both the scene without a mask and its twin: what
// `none` has over its twin is old edges.
constexpr double GHOST = 2, STAYS = .7, FRONT_PART = .3, FRONT_MOST = 2.5, SLOW_PART = .5;
static bool stays(double none, double twin, double e) {
    return none - twin >= GHOST ? e - twin > STAYS*(none - twin) : e > 1.02*none + .05;
}

static bool front_ghost(const Errors &none, const Errors &twin, const Errors &full) {
    return none.front - std::min(twin.front, full.front) >= GHOST;
}

static bool front_stays(const Errors &none, const Errors &twin, const Errors &full, const Errors &e, bool slow) {
    if (!front_ghost(none, twin, full)) return e.front > 1.02*none.front + .05;
    const double left = e.front - full.front;       // a library that takes no mask has none == full == e: refused, not passed
    const double most = slow ? SLOW_PART*(none.front - full.front) : std::min(FRONT_PART*(none.front - full.front), FRONT_MOST);
    return none.front - full.front < .5 || left > most;
}

static const char *refusal(const Errors &none, const Errors &twin, const Errors &full, const Errors &e, bool slow) {
    if (e.rest > 1.01*none.rest) return "more error elsewhere";
    if (e.sharp < .985*std::min(none.sharp, twin.sharp)) return "less sharp";
    if (stays(none.on, twin.on, e.on)) return "the ghost on it stays";
    if (front_stays(none, twin, full, e, slow)) return "the ghost at its front stays";
    if (stays(none.behind, twin.behind, e.behind)) return "the ghost behind it stays";
    return nullptr;
}

static bool near(const Errors &a, const Errors &b) {
    auto same = [](double x, double y) { return std::abs(x - y) <= .005*std::max(x, y) + .01; };
    return same(a.on, b.on) && same(a.behind, b.behind) && same(a.rest, b.rest) && same(a.front, b.front) && same(a.sharp, b.sharp);
}

// Each limit of the rules from both sides, on numbers written out by hand: what is just inside passes, what is just outside is refused.
static void rules_hold() {
    const auto of = [](double on, double behind, double front) { Errors e; e.on = on, e.behind = behind, e.front = front, e.rest = e.sharp = 10; return e; };
    const Errors none = of(20, 20, 20), twin = of(10, 10, 10), full = of(10, 10, 10), wide = of(20, 20, 40);
    const auto says = [&](const Errors &n, const Errors &e, bool slow, const char *want) {
        const char *why = refusal(n, twin, full, e, slow);
        REQUIRE(want ? why && !std::strcmp(why, want) : !why);
    };
    const char *on = "the ghost on it stays", *behind = "the ghost behind it stays", *front = "the ghost at its front stays";
    says(none, of(16.9, 10, 10), false, nullptr), says(none, of(17.1, 10, 10), false, on);
    says(none, of(10, 16.9, 10), false, nullptr), says(none, of(10, 17.1, 10), false, behind);
    says(none, of(10, 10, 12.4), false, nullptr), says(none, of(10, 10, 12.6), false, front);
    says(of(20, 20, 16), of(10, 10, 11.7), false, nullptr), says(of(20, 20, 16), of(10, 10, 11.9), false, front);
    says(none, of(10, 10, 14.9), true, nullptr), says(none, of(10, 10, 15.1), true, front);
    says(wide, of(10, 10, 24.9), true, nullptr), says(wide, of(10, 10, 12.6), false, front);
    Errors off = of(10, 10, 10);
    off.rest = 10.2;
    says(none, off, true, "more error elsewhere");
    off.rest = 10, off.sharp = 9.8;
    says(none, off, true, "less sharp");
    REQUIRE(is_slow(1, 0) && is_slow(4, -1.25) && is_slow(-1.25, 4) && !is_slow(1.5, 0) && !is_slow(0, -1.5) && !is_slow(4, 0));
}

static void check(Ground &ground, const std::string &only) {
    rules_hold();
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
            const struct { const char *what; Mask mode; const VkReactiveTable *table; bool refused; } tries[] = {
                {"mask", MASK, &vk_reactive_tables[v], false},
                {"planted: empty mask", MASK, &nothing, ghost},
                {"planted: full mask", MASK, &whole, true},
                {"planted: the last picture's mask", LAST, &vk_reactive_tables[v], ghost && !stands},     // what stands has the same mask
            };
            int wrong = 0;
            for (const auto &one : tries) {
                const Errors e = one.table == &whole ? full : run(ground, scene, truth, v, one.mode, one.table);
                const char *why = refusal(none, twin, full, e, scene.slow);
                print(scene.name, v, one.what, e);
                const bool asked = one.refused || one.table == &vk_reactive_tables[v];
                const bool good = one.table == &nothing ? (v == UPSCALE_23 ? e.last == none.last : near(e, none)) && (!one.refused || why) : one.mode == LAST && !one.refused ? true : one.refused == (why != nullptr);
                std::printf("%-12s %s %-32s %s: %s%s\n", scene.name, name_of(v), one.what, good ? "right" : "WRONG", why ? why : "good", asked ? "" : " (not asked)");
                wrong += !good;
            }
            REQUIRE(!wrong);
        }
    }
    REQUIRE(seen == 1);
}

// Passes of the game (tests/vk_reactive_capture.h): drawn at 2x with both versions' masks, and at 4x. The game's points are not
// jittered here. "on": a pixel under a semi-transparent fragment or without a vector whose colour changed since the last pass;
// "behind": such a pixel of the last ten passes, not of this one; "rest": all others. The rest is also told apart (`parts`), and two
// halves of the mask are tried alone: what it marks as changed, and the small values of what merely has no vector. Shown, not judged.
struct Pass { uint32_t head[3]{}; std::vector<u16> colour; std::vector<float> depth, velocity; Bytes mask[2]; };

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
constexpr const char *parts[] = {"known", "known and marked", "without a vector", "without one and marked", "standing"};
struct Part { double off = 0, step = 0; size_t count = 0; };

static void replay(const char *name, char **files) {
    std::vector<Pass> low[2] = {passes_of(files[0], true), passes_of(files[1], true)}, high = passes_of(files[2], false);
    const uint32_t w = low[0][0].head[1], h = low[0][0].head[2];
    for (int t = 0; t < FRAMES; ++t) {
        for (auto &one : low) REQUIRE(one[t].head[0] == high[t].head[0] && one[t].head[1] == w && one[t].head[2] == h);
        REQUIRE(high[t].head[1] == 2*w && high[t].head[2] == 2*h && low[0][t].colour == low[1][t].colour);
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
        for (const char *what : {"without", "mask", "empty", "full", "last", "changed alone", "small values alone"}) {
            Errors e;
            double sum[3]{};
            size_t count[3]{};
            Part part[5];
            REQUIRE(!upscale_open(&ground.dev, version, {w, h, 2*w, 2*h}));
            for (int t = 0; t < FRAMES; ++t) {
                const Pass &p = low[version][t];
                VkImage images[2]{};
                if (std::strcmp(what, "without")) {
                    for (int i = 0; i < 2; ++i) {
                        Bytes used = low[version][!std::strcmp(what, "last") && t ? t-1 : t].mask[i];
                        if (!std::strcmp(what, "empty")) std::fill(used.begin(), used.end(), 0);
                        if (!std::strcmp(what, "full")) std::fill(used.begin(), used.end(), 255);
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
                Bytes made = ground.step(wide(p.colour), p.depth.data(), p.velocity.data(), images, 0, 0, !t);
                if (t < FRAMES - JUDGED) continue;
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
                        for (int k : {(known ? 0 : 2) + marked, 4}) {
                            if (k == 4 && !still[t][at]) continue;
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
            for (int k = 0; k < 5; ++k)
                std::printf("%-12s %s %-18s rest, %-22s %7zu pixels, off %7.3f sharp %7.3f\n", name, name_of(version), what, parts[k], part[k].count/JUDGED,
                            part[k].off/double(std::max<size_t>(part[k].count, 1)), part[k].step/double(std::max<size_t>(part[k].count, 1)));
            e.on = sum[0]/double(count[0]), e.behind = count[1] ? sum[1]/double(count[1]) : 0, e.rest = sum[2]/double(count[2]);
            print(name, version, what, e);
            got.push_back(std::move(e));
        }
        // the ghost less with the mask, nothing else worse, and an empty mask as none; a full one is only shown
        const bool good = got[1].on < got[0].on && got[1].rest <= 1.01*got[0].rest && near(got[2], got[0]);
        std::printf("%-12s %s %s\n", name, name_of(version), good ? "right" : "WRONG");
        std::fflush(stdout);
        wrong += !good;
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
    if (!std::strcmp(argv[1], "replay")) {
        REQUIRE(argc == 6);
        replay(argv[2], argv + 3);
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
