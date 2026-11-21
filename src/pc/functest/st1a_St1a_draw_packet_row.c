/* DATA-OK: synthetic RAM and an instruction-derived nine-panel model.
 * The original copies an unassigned fourth point halfword into each packet;
 * those two output bytes are excluded, while every defined byte is compared.
 * The real allocator exercises partial/full queues and input/output aliases. */
#include "functest.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <string.h>
void st1a__St1a_draw_packet_row(void *);
#define REC 0x1e0000u
#define SIZE 0x3000u
#define PACKET (REC+0x2000u)
#define COUNT 0x988fcu
#define QUEUE 0xbe6d8u
static u8 initial[SIZE],expected[SIZE],low[40],queue[1024];
/* PS1-layout: little-endian fields in complete synthetic RAM images. */
static u32 get(const u8 *p,unsigned n) { unsigned i; u32 v=0; for(i=0;i<n;i++) v|=(u32)p[i]<<(8*i); return v; }
static void put(u8 *p,u32 v,unsigned n) { unsigned i; for(i=0;i<n;i++) p[i]=(u8)(v>>(8*i)); }
static void panel(u8 *p,u16 y,unsigned i) {
    /* PS1-layout: packet color/texture/XY/depth fields. */
    put(p+4,0x2e202020u,4); put(p+12,0x3d480040u,4);
    /* PS1-layout: packet color/texture/XY/depth fields. */
    put(p+20,0x002e005fu,4); put(p+28,0x1f40,4); put(p+36,0x1f5f,4);
    /* PS1-layout: packet color/texture/XY/depth fields. */
    put(p+24,64,4); put(p+32,0,4);
    /* PS1-layout: packet color/texture/XY/depth fields. */
    put(p+8,(u16)((int)i*50-200)|((u32)y<<16),4); put(p+16,512,2);
}
void functest_st1a_St1a_draw_packet_row(void) {
    static const u32 counts[]={0,247,248,249,250,251,252,253,254,255,256,0xffffffffu};
    static const u16 ys[]={0,1,0x7fff,0x8000,0xffff,0x7ff0,0x8010,0x1234};
    u8 saved[SIZE],saved_low[40],saved_queue[1024],saved_count[4];
    u32 *cursor=MEMMAP_PTR(SCRATCHPAD(0x70)),saved_cursor=*cursor;
    unsigned f,i,j;
    memcpy(saved,ps1ram+REC,SIZE); memcpy(saved_low,ps1ram,40); memcpy(saved_queue,ps1ram+QUEUE,1024); memcpy(saved_count,ps1ram+COUNT,4);
    for(f=0;f<3072;f++) {
        unsigned obj=(f&1)?PACKET-0x18:REC,allocated=0,used_low=0;
        u32 count=counts[(f/2)%12],address=PS1_A(ps1ram+PACKET),next=count;
        for(i=0;i<SIZE;i++) initial[i]=(u8)(f*83u+i*71u);
        /* PS1-layout: record y +1e, optionally aliasing the first packet color. */
        put(initial+obj-REC+0x1e,ys[(f/24)%8]^(u16)(f/192),2);
        memcpy(expected,initial,SIZE); memset(low,0xa7,40); memset(queue,0xc5,1024);
        for(i=0;i<9;i++) {
            /* y is captured before allocation and reloaded for each panel. */
            u16 y=get(expected+obj-REC+0x1e,2);
            u8 *p;
            if(next<256) { p=expected+PACKET-REC+allocated*40; put(queue+next*4,address+allocated*40,4); next++; allocated++; }
            else {p=low;used_low=1;}
            panel(p,y,i);
        }
        memcpy(ps1ram+REC,initial,SIZE); memset(ps1ram,0xa7,40); memset(ps1ram+QUEUE,0xc5,1024); put(ps1ram+COUNT,count,4); *cursor=address;
        st1a__St1a_draw_packet_row(ps1ram+obj);
        /* Only the original unassigned high halfword of z is unspecified. */
        for(j=0;j<allocated;j++) memcpy(expected+PACKET-REC+j*40+18,ps1ram+PACKET+j*40+18,2);
        if(used_low) memcpy(low+18,ps1ram+18,2);
        FT_CHECK(memcmp(expected,ps1ram+REC,SIZE)==0); FT_CHECK(memcmp(low,ps1ram,40)==0); FT_CHECK(memcmp(queue,ps1ram+QUEUE,1024)==0);
        FT_CHECK(get(ps1ram+COUNT,4)==next); FT_CHECK(*cursor==address+allocated*40);
    }
    memcpy(ps1ram+REC,saved,SIZE); memcpy(ps1ram,saved_low,40); memcpy(ps1ram+QUEUE,saved_queue,1024); memcpy(ps1ram+COUNT,saved_count,4); *cursor=saved_cursor;
}
