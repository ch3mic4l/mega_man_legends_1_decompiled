/* Four passes per V9 capture, including the initial snapshot upload.
 * Time the calling thread through the final read, excluding fence waits. */
#define main comparison_main
#include "../src/pc/gpuvk/vkcmp.c"
#undef main
#include "vk_cost.h"

VkCost cost;
#define REQUIRE(x) do { if (!(x)) { fprintf(stderr,"V14 line %d: %s\n",__LINE__,#x); exit(1); } } while (0)
static u16 frame[VRAM_WORDS];

static void measure(const char *name, u32 scale) {
    char path[80];
    size_t size = 0;
    snprintf(path,sizeof(path),"build/%s.scn",name);
    u8 *data = read_file(path,&size);
    REQUIRE(data && size >= 14 && !memcmp(data,"GPUSCN02",8) && le32(data+8)==1);
    size_t pos = 14 + data[12] + 256*data[13];
    REQUIRE(pos+8 <= size);
    u32 count = le32(data+pos+4);
    pos += 8;
    REQUIRE(count && (size-pos)==4ull*count);
    u32 *words = malloc(size-pos);
    REQUIRE(words);
    for (u32 j=0; j<count; j++) words[j]=le32(data+pos+4ull*j);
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
    REQUIRE(cost.submits && cost.waits==cost.submits && cost.reads && cost.passes && cost.bytes);
    printf("V14 %s %u %u %u %u %u %u %llu %u %u %u %u %llu %.3f\n",name,scale,cost.passes,
           cost.pipelines,cost.sets,cost.barriers,cost.copies,cost.pixels,cost.blits,cost.submits,
           cost.waits,cost.reads,cost.bytes,ms);
    free(words);
    free(data);
}

int main(void) {
    const char *names[]={"title","stage","street","talk","items","parts","options","map","shop"};
    char error[512];
    for (u32 scale=1; scale<=8; scale*=2) {
        if (gpu_vk_init(scale,NULL,error,sizeof(error))) {
            fprintf(stderr,"%s\n",error);
            return 2;
        }
        printf("V14 device %s\n",gpu_vk_device_name());
        puts("V14 scene N passes pipeline descriptor barriers copies pixels blits submits waits reads bytes cpu_ms/pass");
        for (int i=0; i<9; i++) measure(names[i],scale);
        gpu_vk_shutdown();
    }
    return 0;
}
