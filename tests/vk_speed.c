/* Four passes per V9 capture, including the initial snapshot upload.
 * Time the calling thread through the final read, excluding fence waits. */
#define main comparison_main
#include "../src/pc/gpuvk/vkcmp.c"
#undef main
#include "vk_cost.h"
#include <dlfcn.h>

VkCost cost;
#define REQUIRE(x) do { if (!(x)) { fprintf(stderr,"V14 line %d: %s\n",__LINE__,#x); exit(1); } } while (0)
static u16 frame[VRAM_WORDS * 64], expected[VRAM_WORDS * 64];
static FILE *twin;
static int writing;

/* The renderer waits for each submission before recording another, so two
 * slots suffice even for the BASE captures with several submissions. */
VkDev *cost_device;
static VkQueryPool pool;
static PFN_vkCmdResetQueryPool reset_queries;
static PFN_vkCmdWriteTimestamp write_stamp;
static PFN_vkGetQueryPoolResults query_results;
static PFN_vkDestroyQueryPool destroy_pool;
static uint64_t tick_mask;

static void timing_init(void) {
    VkDev *d = cost_device;
    u32 count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(d->physical, &count, NULL);
    REQUIRE(count > d->queue_family);
    VkQueueFamilyProperties *families = calloc(count, sizeof(*families));
    REQUIRE(families);
    vkGetPhysicalDeviceQueueFamilyProperties(d->physical, &count, families);
    REQUIRE(count > d->queue_family);
    u32 bits = families[d->queue_family].timestampValidBits;
    free(families);
    if (!bits) return;
    REQUIRE(bits >= 36 && bits <= 64 && d->props.limits.timestampPeriod > 0);
    tick_mask = UINT64_MAX >> (64 - bits);
    void *loader = dlopen("libvulkan.so.1", RTLD_NOW);
    REQUIRE(loader);
    PFN_vkGetInstanceProcAddr proc = (PFN_vkGetInstanceProcAddr)dlsym(loader, "vkGetInstanceProcAddr");
    REQUIRE(proc);
#define LOAD(name) (PFN_##name)proc(d->instance, #name)
    PFN_vkCreateQueryPool create_pool = LOAD(vkCreateQueryPool);
    destroy_pool = LOAD(vkDestroyQueryPool);
    reset_queries = LOAD(vkCmdResetQueryPool);
    write_stamp = LOAD(vkCmdWriteTimestamp);
    query_results = LOAD(vkGetQueryPoolResults);
#undef LOAD
    REQUIRE(create_pool && destroy_pool && reset_queries && write_stamp && query_results);
    REQUIRE(!dlclose(loader)); /* vkdev_open keeps the loader open */
    VkQueryPoolCreateInfo info = {.sType=VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
                                  .queryType=VK_QUERY_TYPE_TIMESTAMP, .queryCount=2};
    REQUIRE(create_pool(d->device, &info, NULL, &pool) == VK_SUCCESS);
}

void stamp_begin(VkCommandBuffer cmd) {
    reset_queries(cmd, pool, 0, 2);
    write_stamp(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, pool, 0);
}

void stamp_end(VkCommandBuffer cmd) {
    write_stamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, pool, 1);
}

void stamp_collect(void) {
    uint64_t ticks[2];
    REQUIRE(query_results(cost_device->device, pool, 0, 2, sizeof(ticks), ticks,
                          sizeof(*ticks), VK_QUERY_RESULT_64_BIT) == VK_SUCCESS);
    cost.gpu_ns += (double)((ticks[1]-ticks[0]) & tick_mask) * cost_device->props.limits.timestampPeriod;
    cost.samples++;
}

static void pixels(const char *name, u32 scene, u32 scale, const char *view, size_t count) {
    if (writing) {
        REQUIRE(fwrite(frame, sizeof(u16), count, twin) == count);
        return;
    }
    REQUIRE(fread(expected, sizeof(u16), count, twin) == count);
    if (getenv("V14_BAD_PIXEL")) frame[count-1] ^= 1;
    for (size_t i = 0; i < count; ++i) {
        if (expected[i] != frame[i]) {
            fprintf(stderr, "V14 mismatch %s scene %u N=%u %s pixel %zu\n", name, scene, scale, view, i);
            exit(1);
        }
    }
}

static void replay(const char *name, u32 scene, u32 scale, u32 *words, u32 count, int measured) {
    gpu_vk_reset();
    REQUIRE(gpu_vk_read_vram(0,0,1,1,frame));
    cost = (VkCost){.timed = measured && pool};
    unsigned long long start = measured ? cpu_ns() : 0;
    unsigned long long wall = measured ? wall_ns() : 0;
    for (u32 at=0; at<count;) {
        u32 h=words[at++], kind=h>>24, len=h&0xffffff;
        REQUIRE(kind<=KIND_META && len<=count-at);
        if (kind==KIND_GP0_CMD || kind==KIND_GP0_DATA) gpu_vk_gp0(words+at,len);
        if (kind==KIND_GP1) for (u32 j=0; j<len; j++) gpu_vk_gp1(words[at+j]);
        if (kind==KIND_READ) for (u32 j=0; j<len; j++) gpu_vk_gpuread();
        at+=len;
    }
    REQUIRE(gpu_vk_read_vram(0,0,1024,512,frame));
    cost.timed = 0;
    if (measured) {
        double ms=(cpu_ns()-start-cost.wait_ns)/4e6;
        REQUIRE(cost.submits && cost.waits==cost.submits && cost.reads && cost.passes && cost.bytes);
        REQUIRE(cost.pipelines && cost.sets && cost.copies && cost.barriers && cost.pixels && cost.blits);
        if (!writing) REQUIRE(cost.submits==1 && cost.reads==1 && cost.pipelines==1 && cost.sets==1);
        REQUIRE(cost.fence_ns > wall);
        REQUIRE(cost.samples == (pool ? cost.submits : 0));
        printf("V14 %s %s %u %u %u %u %u %u %llu %u %u %u %u %llu %.3f %.3f ",writing?"base":"tip",name,scale,cost.passes,
               cost.pipelines,cost.sets,cost.barriers,cost.copies,cost.pixels,cost.blits,cost.submits,
               cost.waits,cost.reads,cost.bytes,ms,(cost.fence_ns-wall)/4e6);
        if (pool) printf("%.3f\n",cost.gpu_ns/4e6);
        else puts("unsupported");
        return;
    }
    pixels(name,scene,scale,"native",VRAM_WORDS);
    REQUIRE(gpu_vk_read_display(0,0,1024*scale,512*scale,frame));
    pixels(name,scene,scale,"scaled",VRAM_WORDS*scale*scale);
}

static void scenes(const char *name, u32 scale, u32 total) {
    char path[80];
    size_t size = 0, pos = 12;
    snprintf(path,sizeof(path),"build/%s.scn",name);
    u8 *data = read_file(total == 1 ? path : "build/pc/vkcmp/scenes.bin",&size);
    REQUIRE(data && size >= 12 && !memcmp(data,"GPUSCN02",8) && le32(data+8)==total);
    for (u32 scene=1; scene<=total; ++scene) {
        REQUIRE(pos+2 <= size);
        pos += 2 + data[pos] + 256*data[pos+1];
        REQUIRE(pos+8 <= size);
        u32 count = le32(data+pos+4);
        pos += 8;
        REQUIRE(count && count <= (size-pos)/4);
        u32 *words = malloc(4ull*count);
        REQUIRE(words);
        for (u32 j=0; j<count; j++) words[j]=le32(data+pos+4ull*j);
        pos += 4ull*count;
        replay(name,scene,scale,words,count,!twin);
        free(words);
    }
    REQUIRE(pos==size);
    free(data);
}

/* The first upload's blit leaves stage in SOURCE in this command buffer.
 * Overwrite it before sampling so a missing DEST transition is visible at
 * the second copy itself. Then exercise band boundaries, blend and mask. */
static void hazards(void) {
    u32 ops[] = {
        0xe407ffff, 0xe1000120,
        0xa0000000, 0x00040004, 0x00010002, 0x7c007c00,
        0xa0000000, 0x00040004, 0x00010002, 0x001f03e0,
        0x65000000, 0x0004000c, 0x00000404, 0x00010002,
        0x600000ff, 0x001f0008, 0x00020002,
        0x65000000, 0x001f0010, 0x00001f08, 0x00020002,
        0x60ff0000, 0x001f0008, 0x00020002,
        0x6200ff00, 0x001f0010, 0x00010001,
        0xe6000001, 0x600000ff, 0x00200010, 0x00010001,
        0xe6000002, 0x60ff0000, 0x00200010, 0x00010001
    };
    gpu_vk_reset();
    REQUIRE(gpu_vk_read_vram(0,0,1,1,frame));
    cost = (VkCost){.timed = pool != VK_NULL_HANDLE};
    unsigned long long wall = wall_ns();
    REQUIRE(gpu_vk_gp0(ops,sizeof(ops)/sizeof(*ops))==13);
    REQUIRE(gpu_vk_read_display(0,0,80,136,frame));
    REQUIRE(frame[128*80+68]==31);
    REQUIRE(frame[124*80+32]==0x7c00);
    REQUIRE(frame[124*80+64]==0x3ff);
    REQUIRE(frame[128*80+64]==0x801f);
    REQUIRE(frame[16*80+48]==0x3e0 && frame[16*80+52]==31);
    REQUIRE(cost.submits==1 && cost.waits==1 && cost.reads==1 && cost.copies==8);
    REQUIRE(cost.bytes==7*6*52+16 && cost.blits==2);
    REQUIRE(gpu_vk_read_vram(12,4,2,1,frame));
    REQUIRE(frame[0]==0x3e0 && frame[1]==31);
    REQUIRE(cost.submits==2 && cost.waits==2 && cost.reads==2);
    REQUIRE(cost.fence_ns > wall);
    REQUIRE(cost.samples == (pool ? 2 : 0));
    cost.timed = 0;
    puts("V14 N=4 sample blend mask upload native PASS");
}

static void random_passes(u32 scale) {
    u32 seed=0x14ad3731;
    const u32 truncate = getenv("V14_SHORT_DRAW") != NULL;
    gpu_vk_reset();
    for (u32 pass=1; pass<=8; ++pass) {
        for (u32 j=0; j<64; ++j) {
            seed=seed*1664525u+1013904223u;
            u32 draw[]={0xe407ffff,0xe6000000u|(seed>>30),
                        0x60000000u|(seed&0x02ffffffu),seed&0x003f003fu,0x00080008};
            REQUIRE(gpu_vk_gp0(draw,sizeof(draw)/sizeof(*draw)-truncate)==3);
        }
        REQUIRE(gpu_vk_read_display(0,0,72*scale,72*scale,frame));
        pixels("seed14ad3731",pass,scale,"scaled",72*72*scale*scale);
        REQUIRE(gpu_vk_read_vram(0,0,72,72,frame));
        pixels("seed14ad3731",pass,scale,"native",72*72);
    }
}

int main(int argc, char **argv) {
    const char *names[]={"title","stage","street","talk","items","parts","options","map","shop"};
    char error[512];
    REQUIRE(argc==2);
    int probe=!strcmp(argv[1],"probe");
    int timed=!strcmp(argv[1],"time-base") || !strcmp(argv[1],"time-tip");
    writing=!strcmp(argv[1],"base") || !strcmp(argv[1],"time-base");
    REQUIRE(probe || timed || writing || !strcmp(argv[1],"tip"));
    if (!probe && !timed) {
        twin=fdopen(3,writing?"wb":"rb");
        REQUIRE(twin);
    }
    for (u32 scale=1; scale<=8; ++scale) {
        if (probe && scale!=4) continue;
        if (gpu_vk_init(scale,NULL,error,sizeof(error))) {
            fprintf(stderr,"%s\n",error);
            return 2;
        }
        if (getenv("V14_GPU")) REQUIRE(!gpu_vk_device_is_cpu());
        printf("V14 %s N=%u device %s\n",argv[1],scale,gpu_vk_device_name());
        if (probe || timed) timing_init();
        if (scale==4 && !timed) hazards();
        if (!probe) {
            if (twin) {
                random_passes(scale);
                scenes("synthetic",scale,107);
            }
            for (int i=0; i<9; i++) scenes(names[i],scale,1);
        }
        if (pool) destroy_pool(cost_device->device, pool, NULL);
        pool = VK_NULL_HANDLE;
        gpu_vk_shutdown();
    }
    if (twin) {
        if (!writing) REQUIRE(fgetc(twin)==EOF && feof(twin) && !ferror(twin));
        REQUIRE(!fclose(twin));
    }
    REQUIRE(!fflush(stdout) && !ferror(stdout));
    return 0;
}
