/* Included only in a disposable MJS build, at the end of gpu_vk.c (tools/pc/velocity_play.sh). CAPTURE_VELOCITY: the build
 * has the velocity picture (the tip); without it the same file serves the build of BASE, which writes the reference.
 * P6_MODE w: write every pass's display area, RAM and colour; r: compare them, pass by pass, and (the picture on) count the
 * velocity picture's pixels by class; c: no reference, only the counts (a run in a window, tools/pc/velocity_play.py `window`);
 * t: time 144 passes. Every pass whose display is in the 24-bit mode (a film's frame) is named (`P6 depth24`). P6_AUTO=M: a pass with M or more known pixels moving two PS1 pixels or more is dumped with the pass before it
 * (at most 8, 150 passes apart): the passes the vectors are tried on the game's colour at. P6_FAULT in mode t, each a planted
 * fault of the off-cost checks: alloc (a buffer the switch did not ask for), draws (a velocity draw counted).
 * The veil: put_primitive tells capture_semi the box of every semi-transparent primitive (the launcher's line in gpu_vk.c); a dump
 * ends with one byte a pixel, 1 where such a box of this pass or of the pass before lies (the display's two buffers are drawn in
 * turn): there the colour is a mix of two layers and velocity_play does not try the vector on it. More boxes than the list
 * holds: the capture stops. Every call ends with the output flushed: under gdb (the window runs) the debugger's own lines
 * would cut a buffered line in two. */
#include "display.h"
#include "runtime.h"
#include <time.h>

#define SEMI_BOXES 16384
typedef struct { Rect box[SEMI_BOXES]; unsigned count, lost; } SemiList;
static SemiList semi_now, semi_before;

void capture_semi(s32 x0, s32 y0, s32 x1, s32 y1);
void capture_semi(s32 x0, s32 y0, s32 x1, s32 y1) {
    if (semi_now.count == SEMI_BOXES) {
        semi_now.lost++;
        return;
    }
    semi_now.box[semi_now.count++] = (Rect){x0, y0, x1, y1};
}

#ifdef CAPTURE_VELOCITY     /* BASE's build dumps nothing: the function unused would stop it (-Werror) */
/* 1 for every pixel of the display area (x, y, w, h in PS1 pixels, shown at scale n) under a box of the two lists */
static void semi_veil(unsigned char *veil, unsigned n, s32 x, s32 y, s32 w, s32 h) {
    memset(veil, 0, (size_t)n*n*(size_t)w*(size_t)h);
    for (int k = 0; k < 2; ++k) {
        const SemiList *list = k ? &semi_before : &semi_now;
        if (list->lost) {
            fprintf(stderr, "FAIL semi-transparent boxes: %u more than the list of %d holds\n", list->lost, SEMI_BOXES);
            exit(1);
        }
        for (unsigned i = 0; i < list->count; ++i) {
            /* a PS1 pixel wider on every side: at scale an edge may reach into the next one */
            s32 x0 = imax(list->box[i].x0 - 1 - x, 0), y0 = imax(list->box[i].y0 - 1 - y, 0);
            s32 x1 = imin(list->box[i].x1 + 1 - x, w), y1 = imin(list->box[i].y1 + 1 - y, h);
            if (x0 >= x1) continue;
            for (s32 row = y0*(s32)n; row < y1*(s32)n; ++row) memset(veil + (size_t)row*n*(size_t)w + (size_t)x0*n, 1, (size_t)(x1-x0)*n);
        }
    }
}
#endif

static void capture_body(u32 pass);
void capture_pass(u32 pass);
void capture_pass(u32 pass) {
    capture_body(pass);
    semi_before = semi_now;
    semi_now.count = semi_now.lost = 0;
    fflush(stdout);
}

static void capture_body(u32 pass) {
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
        const char *fault = getenv("P6_FAULT");
        if (fault && pass == start) {
            static VkBuffer planted;
            static VkDeviceMemory planted_memory;
            void *map = NULL;
            if (!strcmp(fault,"alloc") && !make_buffer(4096, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, &planted, &planted_memory, &map)) abort();
#ifdef CAPTURE_VELOCITY
            if (!strcmp(fault,"draws")) g.stats.velocity_draws++;
#endif
        }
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
    if (*mode != 'c') {
        int writing = *mode == 'w';
        /* The job's temporary filesystem counts against its memory limit: compress, still comparing every byte of every pass. */
        if (!stream) stream = writing ? popen("gzip -1 > build/pc/twin.bin.gz","w")
                                      : popen("gzip -dc build/pc/twin.bin.gz","r");
        if (!stream) abort();
        unsigned header[] = {pass,n,a.x,a.y,w,h,a.depth24,a.blank};
        const void *data[] = {header,ps1ram,colour};
        size_t size[] = {sizeof(header),sizeof(ps1ram),2*w*h};
        const char *fault = getenv("P6_FAULT");
        int plant = fault && !strcmp(fault,"check") && pass == 2;
        for (int i=0;i<3;++i) {
            if (writing) {
                if (fwrite(data[i],1,size[i],stream)!=size[i]) abort();
            } else {
                const char *field = i==0?"area":i==1?"RAM":"colour";
                if (fread(other,1,size[i],stream)!=size[i]) abort();
                /* Judge the real input first, then a damaged copy. A planted
                 * mismatch must leave the game running for the device report. */
                for (int bad=0; bad<=plant; ++bad) {
                    if (bad) other[0] ^= 1;
                    if (memcmp(data[i],other,size[i])) {
                        fprintf(stderr,"%sFAIL pass %u %s\n",bad?"planted: ":"",pass,field);
                        if (!bad) exit(1);
                    }
                }
            }
        }
        if (pass == start+145) {
            if (!writing && (fgetc(stream)!=EOF || ferror(stream))) abort();
            if (pclose(stream)!=0) abort();
            stream = NULL;
        }
    }
    printf("P6 %u %u\n",pass,n);
    if (a.depth24) printf("P6 depth24 %u\n",pass);     /* a film's frame on the display: velocity_play counts these passes */
#ifdef CAPTURE_VELOCITY
    if (!on) return;
    {
        extern signed char Game_stage;
        static float v[320*240*16*4], v_before[320*240*16*4];
        static u16 colour_before[640*480*16];
        static unsigned char veil[320*240*16], veil_before[320*240*16];
        static unsigned before_pass, before_w, before_h, before_vw, before_stage, autos, auto_last;
        unsigned vw = n*a.w, count[GPU_VK_MOTION_CLASSES] = {0}, moving = 0;
        double longest = 0;
        const char *fault = getenv("P6_FAULT"), *dump = getenv("P6_DUMP");
        char name[32];
        if (a.blank || (size_t)vw*h*4 > sizeof(v)/sizeof(*v)) {
            printf("P6 share %u stage %d blank\n", pass, Game_stage);
            before_pass = 0;
            return;
        }
        if (!gpu_vk_read_velocity(n*a.x,n*a.y,vw,h,v)) abort();
        semi_veil(veil, n, (s32)a.x, (s32)a.y, (s32)a.w, (s32)a.h);
        size_t plants = fault && !strcmp(fault,"check") && pass == 2 ? 3 : 0;
        float damaged[3][4];
        const char *names[] = {"class", "vector", "spare"};
        if (plants) {
            for (size_t j=0; j<plants; ++j) memcpy(damaged[j],v,sizeof(damaged[j]));
            damaged[0][3] = 2.5f;
            damaged[1][0] = 1; damaged[1][3] = GPU_VK_MOTION_CUT;
            damaged[2][2] = 1;
        }
        for (size_t j = 0; j < plants + (size_t)vw*h; ++j) {
            size_t i = j < plants ? 0 : j - plants;
            const float *p = j < plants ? damaged[j] : v + 4*i;
            unsigned c = (unsigned)p[3];
            /* what the picture promises of every pixel: a whole class, the spare 0, a finite vector, (0,0) unless known */
            if (!(p[3] >= 0) || c >= GPU_VK_MOTION_CLASSES || (float)c != p[3] || p[2] != 0 || !isfinite(p[0]) || !isfinite(p[1]) ||
                (c != GPU_VK_MOTION_KNOWN && (p[0] != 0 || p[1] != 0))) {
                if (j < plants) {
                    fprintf(stderr,"planted: FAIL pass %u velocity pixel 0 %s\n",pass,names[j]);
                    continue;
                }
                fprintf(stderr,"FAIL pass %u velocity pixel %zu: (%g,%g) spare %g class %g\n",pass,i,p[0],p[1],p[2],p[3]);
                exit(1);
            }
            if (j < plants) abort();
            count[c]++;
            if (hypot(p[0],p[1]) > longest) longest = hypot(p[0],p[1]);
            if (c == GPU_VK_MOTION_KNOWN && (fabsf(p[0]) >= 2*n || fabsf(p[1]) >= 2*n)) moving++;
        }
        printf("P6 share %u stage %d pixels %u :", pass, Game_stage, vw*h);
        for (unsigned c = 0; c < GPU_VK_MOTION_CLASSES; ++c) printf(" %u", count[c]);
        printf(" longest %.3f\n", longest);
        snprintf(name,sizeof(name),",%u,",pass);
        {
            const char *wanted = getenv("P6_AUTO");
            int chosen = wanted && !a.depth24 && autos < 8 && moving >= (unsigned)atoi(wanted) && before_pass == pass-1 &&
                         before_w == w && before_h == h && before_vw == vw && (!auto_last || pass >= auto_last+150);
            for (int k = chosen ? 0 : 1; k < 2; ++k) {     /* 0: the pass before, kept from the last call; 1: this pass */
                char path[128];
                unsigned head[] = {k ? pass : before_pass,n,vw,h,a.depth24,k ? (unsigned)(int)Game_stage : before_stage};
                if (k && !chosen && !(dump && strstr(dump,name))) break;
                snprintf(path,sizeof(path),"build/pc/v%u.bin",head[0]);
                FILE *f = fopen(path,"wb");
                if (!f || fwrite(head,sizeof(head),1,f)!=1 || fwrite(k ? colour : colour_before,2,(size_t)w*h,f)!=(size_t)w*h ||
                    fwrite(k ? v : v_before,16,(size_t)vw*h,f)!=(size_t)vw*h ||
                    fwrite(k ? veil : veil_before,1,(size_t)vw*h,f)!=(size_t)vw*h || fclose(f)) abort();
            }
            if (chosen) {
                printf("P6 auto %u moving %u\n", pass, moving);
                autos++;
                auto_last = pass;
            }
        }
        memcpy(colour_before, colour, 2*(size_t)w*h);
        memcpy(v_before, v, 16*(size_t)vw*h);
        memcpy(veil_before, veil, (size_t)vw*h);
        before_pass = pass, before_w = w, before_h = h, before_vw = vw, before_stage = (unsigned)(int)Game_stage;
    }
#endif
}
