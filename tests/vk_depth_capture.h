/* Included only in a disposable MJS build, at the end of gpu_vk.c. */
#include "display.h"
#include "runtime.h"
#include <time.h>

void capture_pass(u32 pass);
void capture_pass(u32 pass) {
    static u16 colour[640*480*16];
    static float depth[320*240*16];
    static FILE *stream;
    static unsigned char other[sizeof(colour)];
    const char *mode = getenv("P4_MODE");
    if (!mode) return;
    unsigned n = gpu_vk_scale();
    unsigned start = (unsigned)atoi(getenv("P4_START"));
    if (*mode == 't') {
        static struct timespec begin;
        if (pass == start || pass == start+144) {
            submit_wait();
            if (g.failed || gpu_vk_device_is_cpu() == (getenv("MML_CARD") != NULL) || !!g.depth.image != vk_depth_requested()) abort();
            struct timespec now;
            clock_gettime(CLOCK_MONOTONIC, &now);
            if (pass == start) begin = now;
            else printf("P4 time %.5f ms/pass allocated %zu bytes\n",
                        ((now.tv_sec-begin.tv_sec)*1000.0+(now.tv_nsec-begin.tv_nsec)/1e6)/144, (size_t)g.allocated);
        }
        return;
    }
    PcDisplayArea a;
    pc_display_area(&a);
    unsigned w = n*a.w*(a.depth24 ? 3u : 2u)/2u, h = n*a.h;
    if (!n || n>4 || w*h>sizeof(colour)/2 || !gpu_vk_read_display(n*a.x,n*a.y,w,h,colour)) abort();
    if (*mode != 'm') {
        int writing = *mode == 'w';
        /* The job's temporary filesystem counts against its memory limit.
         * Compress losslessly, still comparing every byte on every pass. */
        if (!stream) stream = writing ? popen("gzip -1 > build/pc/twin.bin.gz","w")
                                      : popen("gzip -dc build/pc/twin.bin.gz","r");
        if (!stream) abort();
        unsigned header[] = {pass,n,a.x,a.y,w,h,a.depth24,a.blank};
        const void *data[] = {header,ps1ram,colour};
        size_t size[] = {sizeof(header),sizeof(ps1ram),2*w*h};
        const char *fault = getenv("P4_FAULT");
        for (int i=0;i<3;++i) {
            if (writing) {
                if (fwrite(data[i],1,size[i],stream)!=size[i]) abort();
            } else {
                const char *field = i==0?"area":i==1?"RAM":"colour";
                if (fread(other,1,size[i],stream)!=size[i]) abort();
                /* Corrupt the reference only. Finish the planted run so the
                 * card judge sees the final device and frame count too. */
                int planted = fault && pass == 2 && !strcmp(fault,field);
                if (planted) other[0] ^= 1;
                if (memcmp(data[i],other,size[i])) {
                    fprintf(stderr,"FAIL pass %u %s\n",pass,field);
                    if (!planted) exit(1);
                }
            }
        }
        if (pass == start+145) {
            if (!writing && (fgetc(stream)!=EOF || ferror(stream))) abort();
            if (pclose(stream)!=0) abort();
            stream = NULL;
        }
    }
    printf("P4 %u %u\n",pass,n);
    if (pass != start+12 && pass != start+36) return;
    if (w!=320*n || h!=240*n || a.blank || gpu_vk_device_is_cpu() == (getenv("MML_CARD") != NULL)) abort();
    if (gpu_vk_read_depth(n*a.x,n*a.y,w,h,depth) != (*mode!='w')) abort();
    if (*mode=='w') return;
    char path[128];
    snprintf(path,sizeof(path),"build/pc/%c%u.bin",*mode,pass-start);
    FILE *f = fopen(path,"wb");
    if (!f || fwrite(colour,2,w*h,f)!=w*h || fwrite(depth,4,w*h,f)!=w*h || fclose(f)) abort();
}
