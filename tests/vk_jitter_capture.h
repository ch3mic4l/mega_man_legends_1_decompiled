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

#ifdef JITTER_RESUME
#include "../src/pc/features/precise/lookup.h"
#include "plwork.h"

int jitter_caption;

static void observe(unsigned pass) {
    extern GameDB Display_buffers[];
    static RECT previous;
    if (jitter_caption && pass>=741) {
        u16 pixels[128 * 16];
        char digest[41];
        if (!gpu_vk_read_display(2*(previous.x+128), 2*(previous.y+96), 128, 16, pixels)) abort();
        unsigned different=0;
        for (unsigned i=0;i<128*16;i++) different += pixels[i]!=pixels[5*16+7];
        pc_sha1_hex_of(pixels, sizeof(pixels), digest);
        printf("caption %u %u %s\n", pass-1, different, digest);
    }
    previous=Display_buffers[g_scratch[0]&1].draw.clip;
    jitter_caption=getenv("J_WINDOW") && pass>=738 && pass<750;
    if (getenv("P6_WEAPONS") && pass>=5700 && pass<=6120) {
        PL_WORK *p=(PL_WORK *)Player_work;
        printf("jump %u %u %d\n", pass, p->f09, p->pos.y);
    }
    {
        const PcPreciseStats *s=pc_precise_lookup_stats();
        unsigned long long total=0, exact=0, missing=0;
        for (int k=0;k<=PC_PRECISE_STAGES;k++) {
            total+=s->corners[k];
            exact+=s->exact[k];
        }
        for (unsigned c=0;c<32;c++) for (unsigned mask=1;mask<16;mask++) {
            unsigned n=(c&8)?4:3;
            for (unsigned i=0;i<n;i++) if (!(mask&(1u<<i))) missing+=s->pattern[c][mask];
        }
        printf("corners %u %llu %llu %llu %llu\n",pass,total,exact,missing,
               (unsigned long long)(s->overflow+s->no_table));
    }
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
#ifdef JITTER_RESUME
    observe(pass);
#endif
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
        unsigned made=gpu_vk_generation();
        int cut=upscale_begin(&sequence,&v,&f);
        if (cut<0) abort();
        char line[256];
        int len=snprintf(line,sizeof(line),"view %u %d %d %u %u %u %u %u %d %d %d %d %d %d %d %d %d %u\n",
                         pass,cut,f.reset,v.stage,v.area,v.scene,v.screen,v.page,v.movie,v.loading,v.fading,
                         v.placement,v.eye.x,v.eye.y,v.eye.z,v.yaw,v.pitch,made);
        if (len<0 || (size_t)len>=sizeof(line)) abort();
        fputs(line,stdout);
        const char *trace=getenv("J_TRACE");
        if (trace) {
            static FILE *out;
            if (!out) out=fopen(trace,"w");
            if (!out || fputs(line,out)<0 || fflush(out)) abort();
        }
    }
#endif
    fflush(stdout);
}
