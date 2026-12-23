/* Four passes per V9 capture, including the initial snapshot upload.
 * Time the calling thread through the final read, excluding fence waits. */
#define main comparison_main
#include "../src/pc/gpuvk/vkcmp.c"
#undef main
#include "vk_cost.h"

VkCost cost;
#define REQUIRE(x) do { if (!(x)) { fprintf(stderr,"V14 line %d: %s\n",__LINE__,#x); exit(1); } } while (0)
static u16 frame[VRAM_WORDS * 64], expected[VRAM_WORDS * 64];
static FILE *twin;
static int writing;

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
    cost = (VkCost){0};
    unsigned long long start = cpu_ns();
    for (u32 at=0; at<count;) {
        u32 h=words[at++], kind=h>>24, len=h&0xffffff;
        REQUIRE(kind<=KIND_META && len<=count-at);
        if (kind==KIND_GP0_CMD || kind==KIND_GP0_DATA) gpu_vk_gp0(words+at,len);
        if (kind==KIND_GP1) for (u32 j=0; j<len; j++) gpu_vk_gp1(words[at+j]);
        if (kind==KIND_READ) for (u32 j=0; j<len; j++) gpu_vk_gpuread();
        at+=len;
    }
    REQUIRE(gpu_vk_read_vram(0,0,1024,512,frame));
    double ms=(cpu_ns()-start-cost.wait_ns)/4e6;
    if (measured) {
        REQUIRE(cost.submits && cost.waits==cost.submits && cost.reads && cost.passes && cost.bytes);
        REQUIRE(cost.pipelines && cost.sets && cost.copies && cost.barriers && cost.pixels && cost.blits);
        if (!writing) REQUIRE(cost.submits==1 && cost.reads==1 && cost.pipelines==1 && cost.sets==1);
        printf("V14 %s %u %u %u %u %u %u %llu %u %u %u %u %llu %.3f\n",name,scale,cost.passes,
               cost.pipelines,cost.sets,cost.barriers,cost.copies,cost.pixels,cost.blits,cost.submits,
               cost.waits,cost.reads,cost.bytes,ms);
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
        replay(name,scene,scale,words,count,total==1);
        free(words);
    }
    REQUIRE(pos==size);
    free(data);
}

/* One submission. Sample a red rectangle across a band boundary, overwrite
 * the source, then add green to red and try to replace a protected pixel. */
static void hazards(void) {
    u32 ops[] = {
        0xe407ffff, 0xe1000120,
        0x600000ff, 0x001f0008, 0x00020002,
        0x65000000, 0x001f0010, 0x00001f08, 0x00020002,
        0x60ff0000, 0x001f0008, 0x00020002,
        0x6200ff00, 0x001f0010, 0x00010001,
        0xe6000001, 0x600000ff, 0x00200010, 0x00010001,
        0xe6000002, 0x60ff0000, 0x00200010, 0x00010001
    };
    gpu_vk_reset();
    REQUIRE(gpu_vk_read_vram(0,0,1,1,frame));
    cost = (VkCost){0};
    gpu_vk_gp0(ops,sizeof(ops)/sizeof(*ops));
    REQUIRE(gpu_vk_read_display(0,0,80,136,frame));
    REQUIRE(frame[128*80+68]==31);
    REQUIRE(frame[124*80+32]==0x7c00);
    REQUIRE(frame[124*80+64]==0x3ff);
    REQUIRE(frame[128*80+64]==0x801f);
    REQUIRE(cost.submits==1 && cost.waits==1 && cost.reads==1 && cost.copies==6);
    REQUIRE(cost.bytes==6*6*52);
    puts("V14 N=4 sample blend mask PASS");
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
    writing=!strcmp(argv[1],"base");
    REQUIRE(probe || writing || !strcmp(argv[1],"tip"));
    if (!probe) {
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
        if (scale==4) hazards();
        if (!probe) {
            random_passes(scale);
            scenes("synthetic",scale,107);
            puts("V14 scene N passes pipeline descriptor barriers copies pixels blits submits waits reads bytes cpu_ms/pass");
            for (int i=0; i<9; i++) scenes(names[i],scale,1);
        }
        gpu_vk_shutdown();
    }
    if (!probe) {
        if (!writing) REQUIRE(fgetc(twin)==EOF && feof(twin) && !ferror(twin));
        REQUIRE(!fclose(twin));
    }
    return 0;
}
