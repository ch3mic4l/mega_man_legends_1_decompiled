/* Synthetic, independent coverage and phase oracles at the actual GP0 entry. */
#include "../src/pc/features/upscale/jitter.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "reactive.h"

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

/* 60 FPS beside the sample point (m7-fsrjoin20a). The definition: a game picture's shift, depth, motion and mask are
 * those of that one picture, whatever is drawn in between for the window; a picture in between has no shift and writes
 * none of them; and however many pictures in between are drawn (or the same one shown again), the next game picture takes
 * the next phase of the sequence, once. Oracles: the triangle's place by the rule of coverage() with the shift the Halton
 * formula gives (radical), nothing read back from the renderer; for the mask the twin run without pictures in between. */
static int inside(int i, double x, double y, int right) {
    double u = i%96 - 16 - right - x, v = i/96 - 16 - y;
    return u >= 0 && v >= 0 && u+v < 64;
}

/* A projected triangle with a known vector on a cleared ground and, for the mask, a half transparent one in it (no depth). */
static void triangle(int right, int veil) {
    GpuVkCorner at[] = {{8+right,8,64,0},{40+right,8,64,0},{8+right,40,64,0}};
    GpuVkMotion by[] = {{3,-2},{3,-2},{3,-2}};
    SEND(0x02000000, 0, XY(64,64));
    gpu_vk_exact(3,at);
    gpu_vk_motion(3,GPU_VK_MOTION_KNOWN,by);
    SEND(0x200000ff, XY(8+right,8), XY(40+right,8), XY(8+right,40));
    if (veil) SEND(0x22ff0000, XY(10+right,10), XY(20+right,10), XY(10+right,20));
}

enum { WINDOW = 96*96 };
typedef struct {
    u16 colour[WINDOW];
    float depth[WINDOW], velocity[4*WINDOW];
} Live;

static void live(Live *p, const UpscaleFrame *f, int veil) {
    unsigned veiled = 0;
    CHECK(gpu_vk_read_display(0,0,96,96,p->colour));
    CHECK(gpu_vk_read_depth(0,0,96,96,p->depth));
    CHECK(gpu_vk_read_velocity(0,0,96,96,p->velocity));
    for (int i=0;i<WINDOW;i++) {
        int in = inside(i,f->jitter_x,f->jitter_y,0);
        CHECK(!!p->colour[i] == in);
        CHECK(p->depth[i] == (in ? 1.0f/64 : 0));
        CHECK(p->velocity[4*i] == (in ? 6 : 0) && p->velocity[4*i+1] == (in ? -4 : 0));
        veiled += p->velocity[4*i+2] > 0;
    }
    CHECK(veil ? veiled >= 100 : !veiled);      /* the cover of reactive.h: 10 x 10 PS1 pixels halved, at scale 2 */
}

/* `veil`: MML_VK_REACTIVE=1, the masks into `masks`. `pictures`: how many pictures in between (0: the twin). */
static void between(UpscaleSequence *s, const UpscaleView *a, int veil, unsigned pictures, u8 *masks) {
    static const VkReactiveTable table = {{{.10f, .60f, .15f, .65f}, {.00f, .50f, .05f, .55f}, {.20f, .70f, .25f, .75f},
                                           {.30f, .80f, .35f, .85f}, {.40f, .90f, .45f, .95f}}, .05f, .15f, 8};
    static Live shown, again;
    static float depth[WINDOW];
    static u32 whole[2048*1024];
    struct VkImage_T *image[2];
    UpscaleFrame f = {0}, next = {0};
    unsigned made = gpu_vk_generation(), told = 0;

    upscale_stop(s);
    CHECK(upscale_begin(s,a,&f) == CUT_FIRST && upscale_begin(s,a,&f) == 0);
    CHECK(fabs(f.jitter_x-radical(2,2)) < 1e-6 && fabs(f.jitter_y-radical(2,3)) < 1e-6);
    for (int i=0;i<WINDOW;i++) told += inside(i,f.jitter_x,f.jitter_y,0) != inside(i,0,0,0);
    CHECK(told >= 32);  /* this phase moves the triangle's edge: a picture with and without the shift can be told apart */
    SEND(0xe1000000, 0xe3000000, 0xe407ffff, 0xe6000000);
    if (pictures) CHECK(gpu_vk_between_seeds(pictures));    /* the flip before this picture */
    triangle(0,veil);
    live(&shown,&f,veil);
    for (unsigned step=1;step<=pictures;step++) {
        CHECK(gpu_vk_between_begin());
        CHECK(!gpu_vk_jitter(.375f,-.25f));     /* a picture in between takes no shift, and cannot change the game picture's */
        triangle(4*(int)step,veil);
        CHECK(!gpu_vk_reactive(0,0,96,96,&table,1,image));      /* nor is a mask made of it */
        CHECK(gpu_vk_between_end() && gpu_vk_between_ready(step));
        CHECK(gpu_vk_between_pixels(whole) && gpu_vk_between_depth(0,0,96,96,depth));
        for (int i=0;i<WINDOW;i++) {
            int in = inside(i,0,0,8*(int)step);
            CHECK(!!whole[(i/96)*2048 + i%96] == in);
            CHECK(depth[i] == (in ? 1.0f/64 : 0));
        }
        live(&again,&f,veil);   /* still the game picture's own, at its shifted place */
        CHECK(!memcmp(shown.colour,again.colour,sizeof shown.colour));
        CHECK(!memcmp(shown.depth,again.depth,sizeof shown.depth));
        CHECK(!memcmp(shown.velocity,again.velocity,sizeof shown.velocity));
    }
    CHECK(gpu_vk_generation() == made);
    if (veil) {         /* the game picture's masks: the first picture, then the same held against itself */
        for (int turn=0;turn<2;turn++) {
            CHECK(gpu_vk_reactive(0,0,96,96,&table,!turn,image));
            CHECK(gpu_vk_read_reactive(0,masks+2*turn*WINDOW) && gpu_vk_read_reactive(1,masks+(2*turn+1)*WINDOW));
        }
    }
    CHECK(upscale_begin(s,a,&next) == 0 && !next.reset);       /* the next phase, once: no reset, none skipped */
    CHECK(fabs(next.jitter_x-radical(3,2)) < 1e-6 && fabs(next.jitter_y-radical(3,3)) < 1e-6);
    triangle(0,veil);
    live(&again,&next,veil);
    printf("%u pictures in between%s: no shift, own depth; the game picture's shift, depth and velocity kept; next phase once PASS\n",
           pictures, veil ? ", with the mask" : "");
}

int main(void) {
    UpscaleSequence s = {0};
    UpscaleFrame f = {0};
    UpscaleView a = {.size={640,480,1280,960}}, b;
    char error[256];
    CHECK(!setenv("MML_VK_DEPTH","1",1) && !setenv("MML_VK_VELOCITY","1",1));
    CHECK(upscale_begin(&s,&a,&f) == -1);
    /* Exit 2: no graphics card, so nothing was tested. A failed check is exit 1. */
    if (gpu_vk_init(2,NULL,error,sizeof error)) {
        fprintf(stderr,"pc_jitter: NO CARD: Vulkan does not start here: %s\n",error);
        return 2;
    }
    if (gpu_vk_device_is_cpu()) {
        fprintf(stderr,"pc_jitter: NO CARD: the Vulkan device here is a software driver, %s\n",gpu_vk_device_name());
        return 2;
    }
    fprintf(stderr,"pc_jitter: device %s\n",gpu_vk_device_name());      /* read by jitter_unit.sh */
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
    CHANGE(placement,1,0);          /* placed where it is: the same picture */
#define PLACED(field,value) do { b=a; b.placement=1; b.field=value; CHECK(upscale_begin(&s,&b,&f)==CUT_CAMERA && f.reset); \
    CHECK(upscale_begin(&s,&a,&f)>=0); printf("placed, %s=%d cut PASS\n",#field,value); } while (0)
    PLACED(eye.x,1);                /* steps that are no cut without the placement */
    PLACED(eye.y,-1);
    PLACED(eye.z,1);
    PLACED(yaw,1);
    PLACED(pitch,-1);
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
    for (unsigned n=1;n<=GPU_VK_BETWEEN_MAX;n++) between(&s,&a,0,n,NULL);
    gpu_vk_shutdown();
    CHECK(!gpu_vk_init(2,NULL,error,sizeof error));
    CHECK(upscale_begin(&s,&a,&f)==CUT_FIRST && f.reset);
    gpu_vk_shutdown();
    {   /* the same with the mask for what has no motion data, and its twin without pictures in between */
        static u8 masks[2][4*WINDOW];
        unsigned kinds[256] = {0}, different = 0;
        CHECK(!setenv("MML_VK_REACTIVE","1",1));
        CHECK(!gpu_vk_init(2,NULL,error,sizeof error));
        between(&s,&a,1,2,masks[0]);
        between(&s,&a,1,0,masks[1]);
        gpu_vk_shutdown();
        CHECK(!memcmp(masks[0],masks[1],sizeof masks[0]));
        for (int i=0;i<WINDOW;i++) different += !kinds[masks[0][i]]++;
        CHECK(different >= 3);  /* the first mask tells ground, triangle and veil apart: it was made of this picture */
    }
    puts("device reopen, HUD, projected colour/depth/velocity PASS");
}
