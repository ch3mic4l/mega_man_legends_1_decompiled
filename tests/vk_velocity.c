/* The velocity picture (src/pc/gpu/vk/velocity.h) at the renderer's own door, gpu_vk_gp0: every expected value below is
 * worked out here from the packet's corners and the vectors given, never read from the renderer. Places are PS1 pixels;
 * a vector is in pixels of the drawing image (PS1 pixels times the drawing scale), previous place minus this one. */
#include "gpu_vk.h"
#include "gpu_vk_share.h"
#include "vk_backend.h"
#include "velocity.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)
#define XY(x,y) ((u32)(x) | ((u32)(y) << 16))
#define SEND(...) do { const u32 packet[] = {__VA_ARGS__}; CHECK(gpu_vk_gp0(packet, sizeof(packet)/4) > 0); } while (0)
static char error[256];
static unsigned long checked;

/* 16-bit floats keep 11 bits: the step is 1/1024 of the value's power of two */
static int near(float got, double want) {
    return fabs(got - want) <= 1.0/1024 + fabs(want)/1024;
}

static void pixel(const char *what, u32 x, u32 y, double dx, double dy, unsigned cls) {
    float got[4] = {-1, -1, -1, -1};
    unsigned n = gpu_vk_scale();
    CHECK(gpu_vk_read_velocity(n*x, n*y, 1, 1, got));
    ++checked;
    if (!near(got[0], dx) || !near(got[1], dy) || got[2] != 0 || got[3] != (float)cls) {
        fprintf(stderr, "FAIL %s %ux (%u,%u) got (%g,%g) spare %g class %g expected (%g,%g) class %u\n",
                what, n, x, y, got[0], got[1], got[2], got[3], dx, dy, cls);
        exit(1);
    }
}

/* the triangle (8,y) (40,y) (8,y+32), its corners moved by `by` since the pass before */
static void triangle(unsigned y, u32 cls, const GpuVkMotion *by, int semi) {
    if (by) gpu_vk_motion(3, cls, by);
    SEND(semi ? 0x220000ff : 0x200000ff, XY(8,y), XY(40,y), XY(8,y+32));
}

/* Every pixel of the block around a triangle whose three corners moved differently: (0,0), (dx,0) and (0,dy) PS1 pixels.
 * Linear over the triangle. A pixel is sampled at its own whole position, as the PS1 samples it (prim.vert moves every
 * corner half a drawing pixel for that): at drawing pixel (x, y) the vector is (dx*i, dy*j)/32 for the offset (i, j) from
 * the first corner in drawing pixels, since n*d*(i/(32n)) = d*i/32. The corner's own pixel holds the corner's vector. */
static void gradient(double dx, double dy) {
    unsigned n = gpu_vk_scale(), side = 48*n;
    float *got = malloc((size_t)side*side*4*sizeof(float));
    GpuVkMotion by[3] = {{0, 0}, {(float)dx, 0}, {0, (float)dy}};
    unsigned long inside = 0;
    SEND(0x02000000, 0, XY(64,64));
    triangle(8, GPU_VK_MOTION_KNOWN, by, 0);
    CHECK(got && gpu_vk_read_velocity(0, 0, side, side, got));
    for (unsigned y = 0; y < side; ++y) {
        for (unsigned x = 0; x < side; ++x) {
            const float *p = got + ((size_t)y*side + x)*4;
            double i = (double)x - 8*n, j = (double)y - 8*n;
            int in = i >= 0 && j >= 0 && i + j < 32*n;
            double wx = in ? dx*i/32 : 0, wy = in ? dy*j/32 : 0;
            if (!near(p[0], wx) || !near(p[1], wy) || p[2] != 0 || p[3] != (in ? 1 : 0)) {
                fprintf(stderr, "FAIL gradient %ux (%u,%u) got (%g,%g) class %g expected (%g,%g) class %d\n",
                        n, x, y, p[0], p[1], p[3], wx, wy, in);
                exit(1);
            }
            inside += in;
        }
    }
    checked += (unsigned long)side*side;
    printf("gradient (%g,%g) %ux: %u pixels, %lu inside PASS\n", dx, dy, n, side*side, inside);
    free(got);
}

static void scene(void) {
    unsigned n = gpu_vk_scale();
    GpuVkStats a, b;
    const GpuVkMotion left[3] = {{3, -2}, {3, -2}, {3, -2}};
    const GpuVkMotion other[3] = {{-5, 7}, {-5, 7}, {-5, 7}};
    const GpuVkMotion quad[4] = {{1, 1}, {1, 1}, {1, 1}, {1, 1}};
    const GpuVkMotion bad[3] = {{1, 1}, {NAN, 1}, {1, 1}};
    const GpuVkMotion far[3] = {{1, 1}, {1, 5000}, {1, 1}};
    SEND(0xe3000000, 0xe407ffff, 0xe6000000);
    SEND(0x02000000, 0, XY(320,240));
    pixel("cleared", 12, 12, 0, 0, GPU_VK_MOTION_NONE);
    /* the whole polygon moved 3 right and 2 up since the pass before: it was at +3, -2 */
    triangle(8, GPU_VK_MOTION_KNOWN, left, 0);
    pixel("sign and unit", 12, 12, 3.0*n, -2.0*n, GPU_VK_MOTION_KNOWN);
    pixel("beside it", 44, 12, 0, 0, GPU_VK_MOTION_NONE);
    /* the last opaque fragment wins, as in the colour */
    triangle(8, GPU_VK_MOTION_KNOWN, other, 0);
    pixel("drawn over", 12, 12, -5.0*n, 7.0*n, GPU_VK_MOTION_KNOWN);
    /* a semi-transparent fragment leaves what is under it */
    triangle(8, GPU_VK_MOTION_KNOWN, left, 1);
    pixel("blend", 12, 12, -5.0*n, 7.0*n, GPU_VK_MOTION_KNOWN);
    /* no vector given: "no record", and never the vector of the polygon before */
    triangle(8, 0, NULL, 0);
    pixel("no record", 12, 12, 0, 0, GPU_VK_MOTION_NO_RECORD);
    /* each class of "unknown": the class, the vector (0,0) whatever was passed */
    for (u32 c = GPU_VK_MOTION_NO_RECORD; c < GPU_VK_MOTION_CLASSES; ++c) {
        triangle(8, c, left, 0);
        pixel("unknown class", 12, 12, 0, 0, c);
    }
    /* a vector for four corners does not fit a triangle; the next polygon has none again */
    gpu_vk_motion(4, GPU_VK_MOTION_KNOWN, quad);
    triangle(8, 0, NULL, 0);
    pixel("wrong count", 12, 12, 0, 0, GPU_VK_MOTION_NO_RECORD);
    triangle(8, GPU_VK_MOTION_KNOWN, left, 0);
    triangle(8, 0, NULL, 0);
    pixel("used once", 12, 12, 0, 0, GPU_VK_MOTION_NO_RECORD);
    /* not a number, or farther than any picture is wide: refused and counted */
    gpu_vk_stats(&a);
    triangle(8, GPU_VK_MOTION_KNOWN, bad, 0);
    pixel("not a number", 12, 12, 0, 0, GPU_VK_MOTION_UNRESOLVED);
    triangle(8, GPU_VK_MOTION_KNOWN, far, 0);
    pixel("too far", 12, 12, 0, 0, GPU_VK_MOTION_UNRESOLVED);
    gpu_vk_stats(&b);
    CHECK(b.motion_refused - a.motion_refused == 2);
    /* a quad: both triangles carry it */
    gpu_vk_motion(4, GPU_VK_MOTION_KNOWN, quad);
    SEND(0x280000ff, XY(8,8), XY(40,8), XY(8,40), XY(40,40));
    pixel("quad first half", 12, 12, n, n, GPU_VK_MOTION_KNOWN);
    pixel("quad second half", 36, 36, n, n, GPU_VK_MOTION_KNOWN);
    /* exact corners first, then the vector: the vector is kept; the other order drops it (gpu_vk.h) */
    {
        GpuVkCorner at[] = {{8, 8, 64, 0}, {40, 8, 64, 0}, {8, 40, 64, 0}};
        gpu_vk_exact(3, at);
        triangle(8, GPU_VK_MOTION_KNOWN, left, 0);
        pixel("after exact", 12, 12, 3.0*n, -2.0*n, GPU_VK_MOTION_KNOWN);
        gpu_vk_motion(3, GPU_VK_MOTION_KNOWN, left);
        gpu_vk_exact(3, at);
        triangle(8, 0, NULL, 0);
        pixel("before exact", 12, 12, 0, 0, GPU_VK_MOTION_NO_RECORD);
    }
    /* texels: a hole leaves the pixel, a solid one writes it */
    triangle(8, GPU_VK_MOTION_KNOWN, left, 0);
    SEND(0xa0000000, 640, XY(1,1), 0);
    gpu_vk_motion(3, GPU_VK_MOTION_KNOWN, other);
    SEND(0x27000000, XY(8,8), 0, XY(40,8), 0x010a0000, XY(8,40), 0);
    pixel("hole", 12, 12, 3.0*n, -2.0*n, GPU_VK_MOTION_KNOWN);
    SEND(0xa0000000, 640, XY(1,1), 31);
    gpu_vk_motion(3, GPU_VK_MOTION_KNOWN, other);
    SEND(0x27000000, XY(8,8), 0, XY(40,8), 0x010a0000, XY(8,40), 0);
    pixel("solid texel", 12, 12, -5.0*n, 7.0*n, GPU_VK_MOTION_KNOWN);
    /* 2D: a line and a rectangle have no record */
    SEND(0x4000ffff, XY(10,12), XY(20,12));
    pixel("line", 12, 12, 0, 0, GPU_VK_MOTION_NO_RECORD);
    pixel("under the line", 12, 14, -5.0*n, 7.0*n, GPU_VK_MOTION_KNOWN);
    SEND(0x6000ff00, XY(10,10), XY(9,9));
    pixel("rectangle", 12, 14, 0, 0, GPU_VK_MOTION_NO_RECORD);
    /* the mask bit refuses the vector where it refuses the colour */
    SEND(0xe6000001);
    triangle(8, GPU_VK_MOTION_KNOWN, left, 0);
    SEND(0xe6000002);
    triangle(8, GPU_VK_MOTION_KNOWN, other, 0);
    pixel("masked", 12, 12, 3.0*n, -2.0*n, GPU_VK_MOTION_KNOWN);
    SEND(0xe6000000);
    /* a picture sent or copied over it: nothing known there any more */
    SEND(0xa0000000, XY(12,12), XY(1,1), 0);
    pixel("upload", 12, 12, 0, 0, GPU_VK_MOTION_NONE);
    pixel("beside upload", 13, 12, 3.0*n, -2.0*n, GPU_VK_MOTION_KNOWN);
    SEND(0x80000000, 0, XY(13,12), XY(1,1));
    pixel("copy", 13, 12, 0, 0, GPU_VK_MOTION_NONE);
    /* the other frame buffer keeps its own; a clear takes its rectangle only */
    triangle(248, GPU_VK_MOTION_KNOWN, other, 0);
    SEND(0x02000000, 0, XY(320,240));
    pixel("scene clear", 14, 12, 0, 0, GPU_VK_MOTION_NONE);
    pixel("second buffer", 12, 252, -5.0*n, 7.0*n, GPU_VK_MOTION_KNOWN);
    /* corners that moved differently, in four directions and two sizes */
    gradient(32, 16);
    gradient(-32, 16);
    gradient(7, -96);
    gradient(-1, -3);
    gpu_vk_stats(&a);
    CHECK(a.velocity_draws > 0);
    gpu_vk_reset();
    pixel("reset", 12, 252, 0, 0, GPU_VK_MOTION_NONE);
}

/* Random vectors and classes (fixed seeds): the pixel in the triangle holds the last opaque one. */
static void random_scene(unsigned seed) {
    unsigned n = gpu_vk_scale();
    double dx = 0, dy = 0;
    unsigned cls = 0;
    srand(seed);
    SEND(0xe3000000, 0xe407ffff, 0xe6000000);
    SEND(0x02000000, 0, XY(320,240));
    for (unsigned i = 0; i < 200; ++i) {
        float x = (float)(rand() % 2001 - 1000) / 8, y = (float)(rand() % 2001 - 1000) / 8;
        u32 c = 1 + (u32)rand() % (GPU_VK_MOTION_CLASSES - 1);
        int semi = rand() % 4 == 0;
        GpuVkMotion by[3] = {{x, y}, {x, y}, {x, y}};
        triangle(8, c, by, semi);
        if (!semi) {
            cls = c;
            dx = c == GPU_VK_MOTION_KNOWN ? x*n : 0;
            dy = c == GPU_VK_MOTION_KNOWN ? y*n : 0;
        }
        if (i % 20 == 19) pixel("random", 12 + i % 7, 12, dx, dy, cls);
    }
    pixel("random end", 12, 12, dx, dy, cls);
}

/* With the picture not asked for: nothing of it exists, and the colour picture of the same commands is the same. */
static u32 colour_hash(void) {
    static u16 px[64*64];
    u32 h = 2166136261u;
    CHECK(gpu_vk_read_vram(0, 0, 64, 64, px));
    for (unsigned i = 0; i < 64*64; ++i) h = (h ^ px[i]) * 16777619u;
    return h;
}

static u32 colour_scene(void) {
    const GpuVkMotion by[3] = {{3, -2}, {3, -2}, {3, -2}};
    SEND(0xe3000000, 0xe407ffff, 0xe6000000);
    SEND(0x02000000, 0, XY(320,240));
    triangle(8, GPU_VK_MOTION_KNOWN, by, 0);
    SEND(0x30ff0000, XY(20,20), 0x0000ff00, XY(60,24), 0x000000ff, XY(24,60));
    triangle(16, GPU_VK_MOTION_CUT, by, 1);
    return colour_hash();
}

static void require_card(unsigned scale) {
    static int announced;
    /* Exit 2: no graphics card, so nothing was tested. A failed check is exit 1. */
    if (gpu_vk_init(scale, NULL, error, sizeof(error))) {
        fprintf(stderr, "pc_vkvelocity: NO CARD: Vulkan does not start here: %s\n", error);
        exit(2);
    }
    if (gpu_vk_device_is_cpu()) {
        fprintf(stderr, "pc_vkvelocity: NO CARD: the Vulkan device here is a software driver, %s\n", gpu_vk_device_name());
        gpu_vk_shutdown();
        exit(2);
    }
    if (!announced) {
        announced = 1;
        fprintf(stderr, "pc_vkvelocity: device %s\n", gpu_vk_device_name()); /* read by vk_velocity.sh */
    }
}

int main(void) {
    float v[4] = {-1, -1, -1, -1};
    GpuVkStats s;
    u32 off, on;
    CHECK(unsetenv("MML_VK_VELOCITY") == 0);
    CHECK(!vk_velocity_requested());
    require_card(2);
    off = colour_scene();
    CHECK(!gpu_vk_read_velocity(0, 0, 1, 1, v) && v[0] == -1);
    gpu_vk_stats(&s);
    CHECK(s.velocity_draws == 0 && s.motion_refused == 0);
    printf("off: no picture, no draw, colour %08x\n", off);
    gpu_vk_shutdown();
    CHECK(setenv("MML_VK_VELOCITY", "0", 1) == 0 && !vk_velocity_requested());
    CHECK(setenv("MML_VK_VELOCITY", "1", 1) == 0 && vk_velocity_requested());
    require_card(2);
    on = colour_scene();
    printf("on: colour %08x\n", on);
    CHECK(on == off);
    CHECK(!gpu_vk_set_scale(1, error, sizeof(error)));
    scene();
    for (unsigned n = 2; n <= 4; n *= 2) {
        const GpuVkMotion by[3] = {{3, -2}, {3, -2}, {3, -2}};
        SEND(0xe3000000, 0xe407ffff);
        triangle(8, GPU_VK_MOTION_KNOWN, by, 0);
        CHECK(!gpu_vk_set_scale(n, error, sizeof(error)));
        CHECK(gpu_vk_scale() == n);
        pixel("rebuild", 12, 12, 0, 0, GPU_VK_MOTION_NONE);
        scene();
        for (unsigned seed = 1; seed <= 4; ++seed) random_scene(seed);
    }
    gpu_vk_shutdown();
    CHECK(!gpu_vk_read_velocity(0, 0, 1, 1, v));
    printf("velocity picture PASS (%lu pixels compared)\n", checked);
    return 0;
}
