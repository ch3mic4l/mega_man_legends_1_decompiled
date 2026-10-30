/* DATA-OK: synthetic records/packets and an instruction-derived model.
 * The allocator runs for real, including the full-queue low-RAM destination.
 * Aliased object/partner/packet fixtures check which position values survive
 * the color and XY stores, independently of the source's packet field grouping. */
#include "functest.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <string.h>
void st1a__func_801254E8(StgRec *,StgRec *);
#define REC 0x1e0000u
#define SIZE 0x3000u
#define PACKET (REC+0x2000u)
#define COUNT 0x988fcu
#define QUEUE 0xbe6d8u
static u8 initial[SIZE],expected[SIZE],low[40],queue[1024];
/* PS1-layout: little-endian field access within complete synthetic images. */
static u32 get(const u8 *p,unsigned n) { unsigned i; u32 v=0; for(i=0;i<n;i++) v|=(u32)p[i]<<(8*i); return v; }
static void put(u8 *p,u32 v,unsigned n) { unsigned i; for(i=0;i<n;i++) p[i]=(u8)(v>>(8*i)); }
static void model(unsigned obj,unsigned owner,u32 count) {
    u8 *packet=count<256?expected+PACKET-REC:low;
    /* PS1-layout: partner frame +10 is narrowed after subtracting five. */
    u32 age=(get(expected+owner-REC+0x10,4)-5)&255u,red;
    s16 x,y,z;
    if(count<256) put(queue+count*4,PS1_A(ps1ram+PACKET),4);
    if(age<16) red=age*8;
    else if(age>32) red=(48u-age)*8;
    else red=128;
    put(packet+4,0x2e000000u|red,4);
    /* PS1-layout: load x/y at +38/+3a, store XY0, then load z at +3c. */
    x=(s16)get(expected+obj-REC+0x38,2); y=(s16)get(expected+obj-REC+0x3a,2);
    put(packet+8,(u16)(x-24)|((u32)(y+36)<<16),4);
    z=(s16)get(expected+obj-REC+0x3c,2);
    put(packet+28,0x7fa0,4); put(packet+36,0x7fbf,4);
    put(packet+12,0x3d4860a0u,4); put(packet+20,0x2e60bf,4);
    put(packet+24,8,4); put(packet+32,8,4); put(packet+16,(s32)z-16,4);
}
void functest_st1a_func_801254E8(void) {
    static const u16 pos[]={0,1,0x7fff,0x8000,0xffff,0x7ff0,0x8010,0x100};
    static const u32 counts[]={0,255,256,0xffffffffu};
    u8 saved[SIZE],saved_low[40],saved_queue[1024],saved_count[4];
    u32 *cursor=MEMMAP_PTR(SCRATCHPAD(0x70)),saved_cursor=*cursor;
    unsigned f,i;
    memcpy(saved,ps1ram+REC,SIZE); memcpy(saved_low,ps1ram,40); memcpy(saved_queue,ps1ram+QUEUE,1024); memcpy(saved_count,ps1ram+COUNT,4);
    for(f=0;f<22528;f++) {
        unsigned alias=f/2048,obj=alias?PACKET+(alias-1)*4-0x38:REC,owner=(f&1024)?obj:REC+0x800;
        u32 count=counts[(f/256)%4],address=PS1_A(ps1ram+PACKET);
        for(i=0;i<SIZE;i++) initial[i]=(u8)(f*83u+i*71u);
        /* PS1-layout: original frame +10 and signed position +38/+3a/+3c. */
        put(initial+owner-REC+0x10,(u32)(f%256)+(f/256)*0x10000000u,4);
        for(i=0;i<3;i++) put(initial+obj-REC+0x38+i*2,pos[(f/256+i)%8],2);
        memset(low,0xa7,40); memset(queue,0xc5,1024); memcpy(expected,initial,SIZE); model(obj,owner,count);
        memcpy(ps1ram+REC,initial,SIZE); memset(ps1ram,0xa7,40); memset(ps1ram+QUEUE,0xc5,1024); put(ps1ram+COUNT,count,4); *cursor=address;
        st1a__func_801254E8((StgRec *)(ps1ram+obj),(StgRec *)(ps1ram+owner));
        FT_CHECK(memcmp(expected,ps1ram+REC,SIZE)==0); FT_CHECK(memcmp(low,ps1ram,40)==0); FT_CHECK(memcmp(queue,ps1ram+QUEUE,1024)==0);
        FT_CHECK(get(ps1ram+COUNT,4)==(count<256?count+1:count)); FT_CHECK(*cursor==(count<256?address+40:address));
    }
    memcpy(ps1ram+REC,saved,SIZE); memcpy(ps1ram,saved_low,40); memcpy(ps1ram+QUEUE,saved_queue,1024); memcpy(ps1ram+COUNT,saved_count,4); *cursor=saved_cursor;
}
