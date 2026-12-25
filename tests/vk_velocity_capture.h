/* Included only in a disposable MJS build, at the end of gpu_vk.c (tools/pc/velocity_play.sh). CAPTURE_VELOCITY: the build
 * has the velocity picture (the tip); without it the same file serves the build of BASE, which writes the reference.
 * P6_MODE w: write every pass's display area, RAM and colour; r: compare them, pass by pass, and (the picture on) count the
 * velocity picture's pixels by class; t: time 144 passes. */
#include "display.h"
#include "runtime.h"
#include <time.h>

void capture_pass(u32 pass);
void capture_pass(u32 pass) {
    static u16 colour[640*480*16];
    static FILE *stream;
    static unsigned char other[sizeof(colour)];
    const char *mode = getenv("P6_MODE");
    if (!mode) return;
    unsigned n = gpu_vk_scale();
    unsigned start = (unsigned)atoi(getenv("P6_START"));
    int on = 0;
#ifdef CAPTURE_VELOCITY
    on = g.velocity.image != VK_NULL_HANDLE;
    if (on != vk_velocity_requested()) abort();
#endif
    if (g.failed || gpu_vk_device_is_cpu() == (getenv("MML_CARD") != NULL)) abort();
    if (*mode == 't') {
        static struct timespec begin;
        if (pass == start || pass == start+144) {
            struct timespec now;
            submit_wait();
            if (g.failed) abort();
            clock_gettime(CLOCK_MONOTONIC, &now);
            if (pass == start) begin = now;
            else printf("P6 time %.5f ms/pass allocated %zu bytes velocity %d draws %llu\n",
                        ((now.tv_sec-begin.tv_sec)*1000.0+(now.tv_nsec-begin.tv_nsec)/1e6)/144, (size_t)g.allocated, on,
#ifdef CAPTURE_VELOCITY
                        (unsigned long long)g.stats.velocity_draws
#else
                        0ull
#endif
                        );
        }
        return;
    }
    PcDisplayArea a;
    pc_display_area(&a);
    unsigned w = n*a.w*(a.depth24 ? 3u : 2u)/2u, h = n*a.h;
    if (!n || n>4 || w*h>sizeof(colour)/2 || !gpu_vk_read_display(n*a.x,n*a.y,w,h,colour)) abort();
    {
        int writing = *mode == 'w';
        /* The job's temporary filesystem counts against its memory limit: compress, still comparing every byte of every pass. */
        if (!stream) stream = writing ? popen("gzip -1 > build/pc/twin.bin.gz","w")
                                      : popen("gzip -dc build/pc/twin.bin.gz","r");
        if (!stream) abort();
        unsigned header[] = {pass,n,a.x,a.y,w,h,a.depth24,a.blank};
        const void *data[] = {header,ps1ram,colour};
        size_t size[] = {sizeof(header),sizeof(ps1ram),2*w*h};
        const char *fault = getenv("P6_FAULT");
        if (fault && pass == 2 && !writing) {
            if (!strcmp(fault,"area")) header[2] ^= 1;
            if (!strcmp(fault,"RAM")) ps1ram[0] ^= 1;
            if (!strcmp(fault,"colour")) colour[0] ^= 1;
        }
        for (int i=0;i<3;++i) {
            if (writing) {
                if (fwrite(data[i],1,size[i],stream)!=size[i]) abort();
            } else if (fread(other,1,size[i],stream)!=size[i] || memcmp(data[i],other,size[i])) {
                fprintf(stderr,"FAIL pass %u %s\n",pass,i==0?"area":i==1?"RAM":"colour");
                exit(1);
            }
        }
        if (pass == start+145) {
            if (!writing && (fgetc(stream)!=EOF || ferror(stream))) abort();
            if (pclose(stream)!=0) abort();
            stream = NULL;
        }
    }
    printf("P6 %u %u\n",pass,n);
#ifdef CAPTURE_VELOCITY
    if (!on) return;
    {
        extern signed char Game_stage;
        static float v[320*240*16*4];
        unsigned vw = n*a.w, count[GPU_VK_MOTION_CLASSES] = {0};
        double longest = 0;
        const char *fault = getenv("P6_FAULT"), *dump = getenv("P6_DUMP");
        char name[32];
        if (a.blank || (size_t)vw*h*4 > sizeof(v)/sizeof(*v)) {
            printf("P6 share %u stage %d blank\n", pass, Game_stage);
            return;
        }
        if (!gpu_vk_read_velocity(n*a.x,n*a.y,vw,h,v)) abort();
        if (fault && pass == 2) {
            if (!strcmp(fault,"class")) v[3] = 2.5f;
            if (!strcmp(fault,"vector")) { v[0] = 1; v[3] = GPU_VK_MOTION_CUT; }
            if (!strcmp(fault,"spare")) v[2] = 1;
        }
        for (size_t i = 0; i < (size_t)vw*h; ++i) {
            const float *p = v + 4*i;
            unsigned c = (unsigned)p[3];
            /* what the picture promises of every pixel: a whole class, the spare 0, a finite vector, (0,0) unless known */
            if (!(p[3] >= 0) || c >= GPU_VK_MOTION_CLASSES || (float)c != p[3] || p[2] != 0 || !isfinite(p[0]) || !isfinite(p[1]) ||
                (c != GPU_VK_MOTION_KNOWN && (p[0] != 0 || p[1] != 0))) {
                fprintf(stderr,"FAIL pass %u velocity pixel %zu: (%g,%g) spare %g class %g\n",pass,i,p[0],p[1],p[2],p[3]);
                exit(1);
            }
            count[c]++;
            if (hypot(p[0],p[1]) > longest) longest = hypot(p[0],p[1]);
        }
        printf("P6 share %u stage %d pixels %u :", pass, Game_stage, vw*h);
        for (unsigned c = 0; c < GPU_VK_MOTION_CLASSES; ++c) printf(" %u", count[c]);
        printf(" longest %.3f\n", longest);
        snprintf(name,sizeof(name),",%u,",pass);
        if (dump && strstr(dump,name)) {
            char path[128];
            unsigned head[] = {pass,n,vw,h,a.depth24,(unsigned)(int)Game_stage};
            snprintf(path,sizeof(path),"build/pc/v%u.bin",pass);
            FILE *f = fopen(path,"wb");
            if (!f || fwrite(head,sizeof(head),1,f)!=1 || fwrite(colour,2,(size_t)w*h,f)!=(size_t)w*h ||
                fwrite(v,16,(size_t)vw*h,f)!=(size_t)vw*h || fclose(f)) abort();
        }
    }
#endif
}
