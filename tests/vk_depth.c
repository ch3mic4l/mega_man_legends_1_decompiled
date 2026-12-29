/* Independent picture oracle. Coordinates here are whole packet pixels. */
#include "gpu_vk.h"
#include "gpu_vk_share.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)
#define XY(x,y) ((u32)(x) | ((u32)(y) << 16))
#define SEND(...) do { const u32 packet[] = {__VA_ARGS__}; CHECK(gpu_vk_gp0(packet, sizeof(packet)/4) > 0); } while (0)
static char error[256];

static void triangle(unsigned y, float z, int semi) {
    GpuVkCorner v[] = {{8, y, z, 1}, {40, y, z, 1}, {8, y+32, z, 1}};
    gpu_vk_exact(3, v);
    SEND(semi ? 0x220000ff : 0x200000ff, XY(8,y), XY(40,y), XY(8,y+32));
}

static void pixel(const char *what, u32 x, u32 y, float want) {
    float got = -1;
    unsigned n = gpu_vk_scale();
    CHECK(gpu_vk_read_depth(n*x,n*y,1,1,&got));
    if (got != want) {
        fprintf(stderr, "FAIL %s (%u,%u) got %g expected %g\n", what,x,y,got,want);
        exit(1);
    }
}

static void plane(unsigned n) {
    GpuVkCorner v[] = {{8,8,2,0}, {40,8,4,0}, {8,40,8,0}};
    float samples[160*160];
    unsigned side = 40*n;
    gpu_vk_exact(3,v);
    SEND(0x200000ff, XY(8,8), XY(40,8), XY(8,40));
    CHECK(gpu_vk_read_depth(0,0,side,side,samples));
    for (int y=0; y<(int)side; ++y) {
        for (int x=0; x<(int)side; ++x) {
            int i=x-8*(int)n, j=y-8*(int)n, length=32*(int)n;
            double want = i>=0 && j>=0 && i+j<length ? (4*(length-i-j)+2*i+j)/(8.0*length) : 0;
            float got=samples[y*side+x];
            if (!(fabs(got-want) < 1.e-6)) {
                fprintf(stderr,"FAIL plane %ux (%d,%d) got %g expected %g\n",n,x,y,got,want);
                exit(1);
            }
        }
    }
    printf("plane %ux %u samples PASS\n",n,side*side);
}

static void scene(void) {
    SEND(0xe3000000,0xe407ffff);
    plane(gpu_vk_scale());
    triangle(8,0,0);
    pixel("near clamp",12,12,1);
    triangle(8,2,0);
    triangle(8,8,0);
    pixel("far last",12,12,.125f);
    triangle(8,2,0);
    pixel("near last",12,12,.5f);
    triangle(8,4,1);
    pixel("blend",12,12,.5f);
    /* Direct-colour page x=640. Test all three texel classes. */
    for (unsigned k=0;k<3;k++) {
        SEND(0xa0000000,640,XY(1,1),k==0 ? 0 : k==1 ? 0x801f : 31);
        SEND(0x27000000,XY(8,8),0,XY(40,8),0x010a0000,XY(8,40),0);
        pixel(k==0 ? "hole" : k==1 ? "STP" : "solid texel",12,12,k==2 ? 0 : .5f);
    }
    triangle(8,4,0);
    SEND(0x2000ff00,XY(8,8),XY(40,8),XY(8,40));
    pixel("unknown polygon",12,12,0);
    triangle(8,4,0);
    SEND(0x4000ffff,XY(10,12),XY(20,12));
    pixel("line",12,12,0);
    SEND(0xe6000001);
    triangle(8,4,0);
    SEND(0xe6000002,0x6000ff00,XY(10,10),XY(9,9));
    pixel("masked menu",12,12,.25f);
    SEND(0xa0000000,XY(12,12),XY(1,1),0);
    pixel("masked movie",12,12,.25f);
    SEND(0x80000000,0,XY(12,12),XY(1,1));
    pixel("masked copy",12,12,.25f);
    SEND(0xe6000000,0x6000ff00,XY(10,10),XY(9,9));
    pixel("menu",12,12,0);
    triangle(8,2,0);
    SEND(0xa0000000,XY(12,12),XY(1,1),0);
    pixel("movie",12,12,0);
    pixel("movie edge",13,12,.5f);
    SEND(0x80000000,0,XY(13,12),XY(1,1));
    pixel("copy",13,12,0);
    triangle(248,8,0);
    SEND(0x02000000,0,XY(320,240));
    pixel("scene clear",14,12,0);
    pixel("second buffer",12,252,.125f);
    gpu_vk_reset();
    pixel("reset",12,252,0);
}

static VKAPI_ATTR VkResult VKAPI_CALL lose_device(VkQueue queue, uint32_t count,
                                                  const VkSubmitInfo *info, VkFence fence) {
    (void)queue;
    (void)count;
    (void)info;
    (void)fence;
    return VK_ERROR_DEVICE_LOST;
}

/* Reverse the buffer order, leave a transparent menu over a partial movie,
 * then shrink with a draw pending and lose the next submit during readback. */
static void interruptions(void) {
    float d = -1;
    PFN_vkQueueSubmit submit = vkQueueSubmit;
    SEND(0xe3000000,0xe407ffff);
    triangle(248,4,0);
    triangle(8,8,0);
    SEND(0xa0000000,XY(12,252),XY(2,1),0x12345678);
    SEND(0x620000ff,XY(10,250),XY(8,8));
    pixel("movie under blend",13,252,0);
    pixel("beside movie",14,252,.25f);
    SEND(0x600000ff,XY(14,252),XY(2,2));
    pixel("menu over blend",14,252,0);
    SEND(0x02000000,XY(0,240),XY(320,240));
    pixel("other scene",16,252,0);
    pixel("front retained",12,12,.125f);
    triangle(248,2,0);
    CHECK(!gpu_vk_set_scale(1,error,sizeof(error)));
    CHECK(gpu_vk_scale()==1);
    pixel("shrink front",12,12,0);
    pixel("shrink back",12,252,0);
    triangle(8,4,0);
    pixel("before loss",12,12,.25f);
    vkQueueSubmit = lose_device;
    CHECK(!gpu_vk_read_depth(12,12,1,1,&d));
    vkQueueSubmit = submit;
    CHECK(gpu_vk_error() && strstr(gpu_vk_error(),"vkQueueSubmit"));
    CHECK(!gpu_vk_read_depth(12,12,1,1,&d) && d==-1);
    puts("reverse buffers, movie, menus, scene, shrink and lost submit PASS");
}

static void require_card(unsigned scale) {
    static int announced;
    /* Exit 2: no graphics card, so nothing was tested. A failed check is exit 1. */
    if (gpu_vk_init(scale, NULL, error, sizeof(error))) {
        fprintf(stderr, "pc_vkdepth: NO CARD: Vulkan does not start here: %s\n", error);
        exit(2);
    }
    if (gpu_vk_device_is_cpu()) {
        fprintf(stderr, "pc_vkdepth: NO CARD: the Vulkan device here is a software driver, %s\n", gpu_vk_device_name());
        gpu_vk_shutdown();
        exit(2);
    }
    if (!announced) {
        announced = 1;
        fprintf(stderr, "pc_vkdepth: device %s\n", gpu_vk_device_name()); /* read by vk_depth.sh */
    }
}

int main(void) {
    float d;
    CHECK(setenv("MML_VK_DEPTH","0",1)==0);
    require_card(1);
    CHECK(!gpu_vk_read_depth(0,0,1,1,&d));
    gpu_vk_shutdown();
    CHECK(setenv("MML_VK_DEPTH","1",1)==0);
    require_card(1);
    scene();
    for (unsigned n=2;n<=4;n*=2) {
        SEND(0xe3000000,0xe407ffff);
        triangle(8,2,0);
        CHECK(!gpu_vk_set_picture(n/2,2,error,sizeof(error)));
        CHECK(gpu_vk_scale()==n && gpu_vk_shrink()==2);
        pixel("rebuild",12,12,0);
        scene();
    }
    SEND(0xe3000000,0xe407ffff);
    triangle(8,2,0);
    CHECK(!gpu_vk_move(NULL,error,sizeof(error)));
    pixel("device replacement",12,12,0);
    interruptions();
    gpu_vk_shutdown();
    CHECK(!gpu_vk_read_depth(0,0,1,1,&d));
    puts("depth decisions PASS");
    return 0;
}
