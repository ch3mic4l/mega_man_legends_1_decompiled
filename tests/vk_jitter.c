/* Synthetic, independent coverage and phase oracles at the actual GP0 entry. */
#include "../src/pc/features/upscale/jitter.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)
#define XY(x,y) ((u32)(x) | ((u32)(y) << 16))
#define SEND(...) do { const u32 packet[] = {__VA_ARGS__}; CHECK(gpu_vk_gp0(packet, sizeof(packet)/4) > 0); } while (0)

static double radical(unsigned i, unsigned base) {
    double v = 0, f = 1;
    for (; i; i /= base) {
        f /= base;
        v += f * (i % base);
    }
    return v - 0.5;
}

static void coverage(float x, float y, int projected) {
    GpuVkCorner at[] = {{8,8,64,0},{40,8,64,0},{8,40,64,0}};
    GpuVkMotion by[] = {{3,-2},{3,-2},{3,-2}};
    static float velocity[96*96*4], depth[96*96];
    static u16 colour[96*96];
    CHECK(gpu_vk_jitter(x,y));
    SEND(0xe3000000, 0xe407ffff, 0xe6000000);
    SEND(0x02000000, 0, XY(64,64));
    if (projected) {
        if (projected == 2) for (int k=0;k<3;k++) at[k].whole=1;
        gpu_vk_exact(3,at);
        gpu_vk_motion(3,GPU_VK_MOTION_KNOWN,by);
    }
    SEND(0x200000ff, XY(8,8), XY(40,8), XY(8,40));
    CHECK(gpu_vk_read_display(0,0,96,96,colour));
    CHECK(gpu_vk_read_depth(0,0,96,96,depth));
    CHECK(gpu_vk_read_velocity(0,0,96,96,velocity));
    for (int i=0;i<96*96;i++) {
        double u = i%96 - 16 - (projected ? x : 0);
        double v = i/96 - 16 - (projected ? y : 0);
        int inside = u >= 0 && v >= 0 && u+v < 64;
        /* Unprojected HUD uses the same coverage rule with a zero shift. */
        CHECK(!!colour[i] == inside);
        CHECK(depth[i] == (inside && projected ? 1.0f/64 : 0));
        if (inside && projected) CHECK(velocity[4*i] == 6 && velocity[4*i+1] == -4);
        else CHECK(!velocity[4*i] && !velocity[4*i+1]);
    }
}

int main(void) {
    UpscaleSequence s = {0};
    UpscaleFrame f = {0};
    UpscaleView a = {.size={640,480,1280,960}}, b;
    char error[256];
    CHECK(!setenv("MML_VK_DEPTH","1",1) && !setenv("MML_VK_VELOCITY","1",1));
    CHECK(upscale_begin(&s,&a,&f) == -1);
    CHECK(!gpu_vk_init(2,NULL,error,sizeof error));
    CHECK(gpu_vk_device_is_cpu());
    CHECK(!gpu_vk_jitter(NAN,0) && !gpu_vk_jitter(0,0.51f));
    for (int k=0;k<2;k++) {
        int count = k ? 18 : 32;
        if (k) a.size = (UpscaleSize){640,480,960,720};
        for (int i=0;i<2*count+1;i++) {
            CHECK(upscale_begin(&s,&a,&f) == (i ? 0 : k ? CUT_SIZE : CUT_FIRST));
            CHECK(f.reset == !i);
            CHECK(fabs(f.jitter_x-radical(1+i%count,2)) < 1e-6);
            CHECK(fabs(f.jitter_y-radical(1+i%count,3)) < 1e-6);
        }
        printf("Halton %d phases twice PASS\n",count);
    }
#define CHANGE(field,value,why) do { b=a; b.field=value; CHECK(upscale_begin(&s,&b,&f)==why && f.reset==!!(why)); \
    CHECK(upscale_begin(&s,&a,&f)>=0); printf("%s=%d cut %d PASS\n",#field,value,why); } while (0)
    CHANGE(settings,1,CUT_SETTING);
    CHANGE(size.width,638,CUT_SIZE);
    CHANGE(size.height,478,CUT_SIZE);
    CHANGE(size.output_width,962,CUT_SIZE);
    CHANGE(size.output_height,722,CUT_SIZE);
    CHANGE(stage,1,CUT_MAP);
    CHANGE(area,1,CUT_MAP);
    CHANGE(scene,1,CUT_SCENE);
    CHANGE(screen,4,CUT_SCREEN);
    CHANGE(page,3,CUT_SCREEN);
    CHANGE(movie,1,CUT_MOVIE);
    CHANGE(loading,1,CUT_LOAD);
    CHANGE(fading,1,CUT_FADE);
    CHANGE(placement,1,CUT_CAMERA);
    CHANGE(eye.x,1393,0);
    CHANGE(eye.z,-1394,CUT_CAMERA);
    CHANGE(yaw,1488,0);
    CHANGE(pitch,-1489,CUT_CAMERA);
    CHANGE(yaw,4095,0);
    CHANGE(eye.y,-1393,0);
    CHANGE(eye.x,65535,0);
    CHANGE(yaw,1489,CUT_CAMERA);
    CHANGE(pitch,-1488,0);
    b=a; b.size.width=0;
    CHECK(upscale_begin(&s,&b,&f) == -1);
    CHECK(upscale_begin(&s,&a,&f)==CUT_FIRST && f.reset);
    upscale_stop(&s);
    CHECK(upscale_begin(&s,&a,&f)==CUT_FIRST && f.reset);
    for (int i=0;i<3;i++) {
        coverage(.375f,-.25f,i);
        coverage(-.25f,.375f,i);
    }
    gpu_vk_shutdown();
    CHECK(!gpu_vk_init(2,NULL,error,sizeof error));
    CHECK(upscale_begin(&s,&a,&f)==CUT_FIRST && f.reset);
    gpu_vk_shutdown();
    puts("device reopen, HUD, projected colour/depth/velocity PASS");
}
