/* Included only in a disposable MJS build, at the end of gpu_vk.c. */
#include "../display.h"
#include "../../runtime/runtime.h"

void capture_pass(u32 pass);
void capture_pass(u32 pass) {
    static u16 colour[640*480*16];
    static float depth[320*240*16];
    static FILE *stream;
    static unsigned char other[sizeof(colour)];
    const char *mode = getenv("P4_MODE");
    if (!mode) return;
    unsigned n = gpu_vk_scale();
    PcDisplayArea a;
    pc_display_area(&a);
    unsigned w = n*a.w*(a.depth24 ? 3u : 2u)/2u, h = n*a.h;
    if (!n || n>4 || w*h>sizeof(colour)/2 || !gpu_vk_read_display(n*a.x,n*a.y,w,h,colour)) abort();
    if (*mode != 'm') {
        int writing = *mode == 'w';
        if (!stream) stream = fopen("build/pc/twin.bin",writing ? "wb" : "rb");
        if (!stream) abort();
        unsigned header[] = {pass,n,a.x,a.y,w,h,a.depth24,a.blank};
        const void *data[] = {header,ps1ram,colour};
        size_t size[] = {sizeof(header),sizeof(ps1ram),2*w*h};
        for (int i=0;i<3;++i) {
            if (writing) {
                if (fwrite(data[i],1,size[i],stream)!=size[i]) abort();
            } else if (fread(other,1,size[i],stream)!=size[i] || memcmp(data[i],other,size[i])) {
                fprintf(stderr,"FAIL pass %u %s\n",pass,i==0?"area":i==1?"RAM":"colour");
                abort();
            }
        }
    }
    printf("P4 %u %u\n",pass,n);
    unsigned start = (unsigned)atoi(getenv("P4_START"));
    if (pass != start+12 && pass != start+36) return;
    if (w!=320*n || h!=240*n || a.blank || !gpu_vk_device_is_cpu()) abort();
    if (gpu_vk_read_depth(n*a.x,n*a.y,w,h,depth) != (*mode!='w')) abort();
    if (*mode=='w') return;
    char path[128];
    snprintf(path,sizeof(path),"build/pc/%c%u.bin",*mode,pass-start);
    FILE *f = fopen(path,"wb");
    if (!f || fwrite(colour,2,w*h,f)!=w*h || fwrite(depth,4,w*h,f)!=w*h || fclose(f)) abort();
}
