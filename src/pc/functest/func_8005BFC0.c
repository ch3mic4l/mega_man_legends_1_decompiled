/* Independent asm model uses the high-half multiply reciprocal sequences.
 * Stores are applied to the evolving byte image in order 6,5,3,2,0, including
 * output/table overlaps. Every byte outside those stores must survive. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include <stdint.h>
void func_8005BFC0(u32 frames,u8 *out);
#include <string.h>
#define TABLE 0x8D028u
static u32 hi(u32 a,u32 b){return (u32)(((uint64_t)a*b)>>32);}
static void model(u8 *image,unsigned out,u32 f) {
    u32 sec=hi(f,0x88888889u)>>4;
    u32 f3=hi(f,0xAAAAAAABu)>>1;
    u32 sub=hi(f-sec*30,0xAAAAAAABu)>>1;
    u32 min=hi(sec,0x88888889u)>>5;
    u32 s10=hi(sec,0xCCCCCCCDu)>>3;
    u32 tens=hi(sec-min*60,0xCCCCCCCDu)>>3;
    u32 m10=hi(min,0xCCCCCCCDu)>>3;
    image[out+6]=image[16+(f-f3*3)*3];
    image[out+5]=image[16+sub];
    image[out+3]=image[16+sec-s10*10];
    image[out+2]=image[16+tens];
    image[out]=image[16+min-m10*10];
}
static void run(u32 frames,unsigned start) {
    u8 image[80],want[80];unsigned j;
    for(j=0;j<sizeof(image);j++)image[j]=(u8)(j*73+frames);
    memcpy(want,image,sizeof(image));model(want,start,frames);
    memcpy(ps1ram+TABLE-16,image,sizeof(image));
    func_8005BFC0(frames,ps1ram+TABLE-16+start);
    FT_CHECK(memcmp(ps1ram+TABLE-16,want,sizeof(want))==0);
}
void functest_func_8005BFC0(void) {
    u32 f,seed=0x5BFC0u;unsigned start;
    /* Full first minute; every rollover, then full-width random and top edge. */
    for(f=0;f<=1800;f++)for(start=8;start<=40;start++)run(f,start);
    for(f=0;f<20000;f++){seed=seed*1664525u+1013904223u;run(seed,8+f%33);}
    for(f=0;f<1800;f++)run(0xFFFFFFFFu-f,8+f%33);
}
