/* DATA-OK: synthetic packet table and instruction-derived constants. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st0a__Stg_ring_rows_emit_fade(u8 *);
void st0b__Stg_ring_rows_emit_fade(u8 *);
void st17__Stg_ring_rows_emit_fade(u8 *);
void st19__Stg_ring_rows_emit_fade(u8 *);
#define REC 0x1d0000u
#define PACKETS 0x1d4000u
#define STRIDE 0x30u
static int calls, sin_calls, cos_calls, angles[24];
static long long alloc(int kind,long long a,long long b,long long c) {
    (void)a; (void)b; (void)c; FT_CHECK(kind==FTG_D464); return (long long)(intptr_t)(ps1ram+PACKETS+STRIDE*calls++);
}
static long long trig(int kind,long long a,long long b,long long c) {
    (void)b; (void)c;
    if(kind==FTG_RSIN) { FT_CHECK(a==angles[sin_calls]); sin_calls++; return 4096; }
    FT_CHECK(kind==FTG_RCOS); FT_CHECK(a==angles[cos_calls]); cos_calls++; return -4096;
}
static void w16(u8 *p,unsigned n) { u16 v=(u16)n; memcpy(p,&v,2); }
static void w32(u8 *p,u32 n) { memcpy(p,&n,4); }
void functest_st0a_Stg_ring_rows_emit_fade(void) {
    void (*const f[])(u8 *)={st0a__Stg_ring_rows_emit_fade,st0b__Stg_ring_rows_emit_fade,st17__Stg_ring_rows_emit_fade,st19__Stg_ring_rows_emit_fade};
    const u32 tables[]={0x116420,0x11b668,0x11c138,0x1180a4};
    const u32 times[]={0,1,7,8,9,10,15,16,17,20,25,26,100,2015,2016,0xffffffff};
    const s16 entries[4][4]={{0,64,0,48},{0,-48,100,-32},{10,80,200,64},{-8,-48,10,32}};
    u8 *saved=malloc(PS1_RAM_SIZE),r[0x400],packets[24*STRIDE]; unsigned n,k,i,j; int count;
    FT_CHECK(saved!=NULL); if(!saved) return; memcpy(saved,ps1ram,PS1_RAM_SIZE);
    for(n=0;n<4;n++) for(k=0;k<sizeof(times)/sizeof(times[0]);k++) {
        memset(ps1ram+REC,0,0x400); memset(ps1ram+PACKETS,0xa5,sizeof packets);
        for(i=0;i<24;i++) for(j=0;j<4;j++) w16(ps1ram+tables[n]+i*8+j*2,i<4?entries[i][j]:(j==0?2000:0));
        w16(ps1ram+REC+0x14,-100); w16(ps1ram+REC+0x16,200); w16(ps1ram+REC+0x18,300);
        ps1ram[REC+0x0b]=1; w32(ps1ram+REC+0xcc,times[k]);
        memcpy(r,ps1ram+REC,sizeof r); memcpy(packets,ps1ram+PACKETS,sizeof packets); count=0;
        for(i=0;i<24;i++) {
            s16 base=i<4?entries[i][0]:2000;
            if(times[k]<(u32)(base+16)) {
                s32 radius=i<4?entries[i][1]:0, height=i<4?entries[i][3]:0;
                s32 red=96, green=224; u32 radial, rise;
                s16 x,y,z; u8 *q=packets+STRIDE*count;
                if(times[k]<(u32)(s32)base) {
                    rise=(u32)(height/16)*times[k]; radial=(u32)(radius/16)*times[k];
                } else {
                    u32 elapsed=times[k]-(u32)(s32)base;
                    red=96-(s16)elapsed*6; green=224-(s16)elapsed*14;
                    rise=(u32)(height/16)*(u32)(s32)base+(u32)(height/32)*elapsed;
                    radial=(u32)(radius/16)*(u32)(s32)base+(u32)(radius/32)*elapsed;
                }
                angles[count]=i<4?entries[i][2]:0;
                x=(s16)(-100+(s16)radial); z=(s16)(300-(s16)radial); y=(u16)(200+rise);
                w32(q+4,0x2e000000u|((red&255)<<16)|((green&255)<<8)|(red&255));
                w32(q+8,((u32)(u16)y<<16)+(u32)(s32)x); w32(q+12,0x3d482040); w32(q+16,(u32)(s32)z);
                w32(q+20,0x2e205f); w32(q+24,0x30); w32(q+28,0x3f40); w32(q+32,0); w32(q+36,0x3f5f); count++;
            }
            if(times[k]==(u32)(base+16)) r[0x0b]--;
        }
        calls=sin_calls=cos_calls=0; ft_gen_hook=alloc; ft_hook_debris=trig;
        f[n](ps1ram+REC);
        ft_gen_hook=NULL; ft_hook_debris=NULL;
        FT_CHECK(calls==count && sin_calls==count && cos_calls==count);
        FT_CHECK(memcmp(r,ps1ram+REC,sizeof r)==0); FT_CHECK(memcmp(packets,ps1ram+PACKETS,sizeof packets)==0);
    }
    memcpy(ps1ram,saved,PS1_RAM_SIZE); free(saved);
}
