/* Included at the end of gpu_vk.c only in jitter_play.sh. */
#include "display.h"
#include "../src/pc/cd/sha1.h"
#ifdef JITTER_TIP
#include "../src/pc/features/upscale/game_view.h"

enum { PIXELS = 640*480 };
typedef struct {
    float info[3];
    u16 colour[PIXELS];
    float depth[PIXELS], velocity[4*PIXELS];
} Draw;

/* Keep four preceding non-cut stage pictures. Read the OT's destination
 * at the next pass boundary, before its display flip. */
static void sample_cut(unsigned pass, RECT clip, UpscaleFrame f, int stage) {
    static Draw history[5];
    static unsigned count;
    static int saved;
    if (saved || !getenv("J_CAPTURE")) return;
    if (!stage || clip.w!=320 || clip.h!=240) { count=0; return; }
    Draw *p = &history[count%5];
    unsigned x=2u*clip.x, y=2u*clip.y;
    if (!gpu_vk_read_display(x,y,640,480,p->colour) ||
        !gpu_vk_read_depth(x,y,640,480,p->depth)) abort();
    unsigned covered=0;
    for (int i=0;i<PIXELS;i++) covered += p->depth[i]>0;
    if (covered<1000) { count=0; return; }
    if (!gpu_vk_read_velocity(x,y,640,480,p->velocity)) abort();
    p->info[0]=f.jitter_x;
    p->info[1]=f.jitter_y;
    p->info[2]=(float)f.reset;
    if (f.reset && count>=4) {
        FILE *file=fopen("build/pc/cut.bin","wb");
        if (!file) abort();
        for (unsigned i=count-4;i<=count;i++)
            if (fwrite(&history[i%5],sizeof(Draw),1,file)!=1) abort();
        if (fclose(file)) abort();
        printf("captured cut %u covered %u\n",pass,covered);
        saved=1;
    }
    count=f.reset ? 0 : count+1;
}
#endif

void capture_pass(u32 pass);
void capture_pass(u32 pass) {
    const char *mode=getenv("P6_MODE");
    if (!mode) return;
    unsigned n=gpu_vk_scale();
    PcDisplayArea a;
    pc_display_area(&a);
    if (n!=2 || gpu_vk_device_is_cpu()) abort();
    printf("P6 %u %u\n",pass,n);
    if (*mode=='s') { fflush(stdout); return; }
    if (*mode!='c') {
        static u16 colour[640*480*4];
        unsigned w=n*a.w*(a.depth24?3u:2u)/2, h=n*a.h;
        char digest[41];
        if (w*h>sizeof(colour)/2 || !gpu_vk_read_display(n*a.x,n*a.y,w,h,colour)) abort();
        pc_sha1_hex_of(colour,w*h*2,digest);
        printf("off %u %u %u %u %u %d %d %zu %llu %s\n",pass,a.x,a.y,w,h,a.depth24,a.blank,
               (size_t)g.allocated,jitter_draws,digest);
    }
#ifdef JITTER_TIP
    else {
        extern GameDB Display_buffers[];
        static UpscaleSequence sequence;
        static UpscaleFrame f;
        static RECT clip;
        if (pass>1) sample_cut(pass-1,clip,f,sequence.last.screen==3);
        clip=Display_buffers[g_scratch[0]&1].draw.clip;
        UpscaleView v=upscale_game_view((UpscaleSize){640,480,1280,960},0);
        int cut=upscale_begin(&sequence,&v,&f);
        if (cut<0) abort();
        printf("view %u %d %d %u %u %u %u %u %d %d %d %d %d %d %d %d %d\n",
               pass,cut,f.reset,v.stage,v.area,v.scene,v.screen,v.page,v.movie,v.loading,v.fading,
               v.placement,v.eye.x,v.eye.y,v.eye.z,v.yaw,v.pitch);
    }
#endif
    fflush(stdout);
}
