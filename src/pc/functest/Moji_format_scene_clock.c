/* Independent expectation formats the unsigned frame count with 64-bit time
 * arithmetic. Original asm uses multu reciprocals for /30, /60, /10 and /100,
 * writing only glyph bytes at FF4,FF5,FF7,FF8,FFA,FFB. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include <stdint.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
void Moji_format_scene_clock(void);
#define TABLE 0x8D028u
#define OUTPUT 0x97FE0u
#define COUNTER 0xC1B24u
static void run(u32 frames) {
    static const unsigned off[]={0x14,0x15,0x17,0x18,0x1A,0x1B};
    u8 image[64],want[64],table[32],counts[32],digits[32];
    char text[32];uint64_t seconds=(uint64_t)frames/30;
    unsigned i;
    for(i=0;i<sizeof(image);i++)image[i]=(u8)(frames+i*37);
    for(i=0;i<sizeof(table);i++)table[i]=(u8)(0x73+i*19);
    for(i=0;i<sizeof(counts);i++)counts[i]=(u8)(frames+i*13);
    for(i=0;i<sizeof(digits);i++)digits[i]=(u8)(frames+i*67);
    memcpy(counts+16,&frames,4);
    memcpy(want,image,sizeof(want));
    snprintf(text,sizeof(text),"%02u%02u%02u",(unsigned)((seconds/3600)%100),
             (unsigned)((seconds/60)%60),(unsigned)(seconds%60));
    for(i=0;i<6;i++)want[off[i]]=table[8+(unsigned)(text[i]-'0')];
    memcpy(ps1ram+OUTPUT,image,sizeof(image));
    memcpy(ps1ram+TABLE-8,table,sizeof(table));
    memcpy(ps1ram+COUNTER-16,counts,sizeof(counts));
    memcpy(ps1ram+0x987F0,digits,sizeof(digits));
    Moji_format_scene_clock();
    FT_CHECK(memcmp(ps1ram+OUTPUT,want,sizeof(want))==0);
    FT_CHECK(memcmp(ps1ram+TABLE-8,table,sizeof(table))==0);
    FT_CHECK(memcmp(ps1ram+COUNTER-16,counts,sizeof(counts))==0);
    FT_CHECK(memcmp(ps1ram+0x987F0,digits,sizeof(digits))==0);
}
void functest_Moji_format_scene_clock(void) {
    u32 i,seed=0x67B7Cu;
    for(i=0;i<=108000;i++)run(i);
    for(i=0;i<10000;i++){seed=seed*1664525u+1013904223u;run(seed);}
    for(i=0;i<1800;i++)run(0xFFFFFFFFu-i);
    run(99u*108000+107999);run(100u*108000);run((u32)INT_MIN);run(0x7FFFFFFFu);
}
