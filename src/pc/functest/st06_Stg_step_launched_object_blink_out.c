/* DATA-OK: synthetic records and frame tables. st00/text_8010A9C8/Stg_step_launched_object_blink_out.s has the same asm as st09 Stg_step_launched_object_blink_out
 * (the 660 B family): a copy of that one's test with st00's tables and callees (ft_hook_st06_d4). Model derived from st09
 * func_801131FC's assembly, including each mask, velocity gate, table arm,
 * signed timer/flicker boundary and effect allocation result. Guarded full
 * images at ordered calls also check reloads after motion/position callees. */
/* m7-fakematch4: a copy of st00_Stg_step_launched_object_blink_out.c (the same asm) with st06's tables and same-overlay callees renamed by position. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "plwork.h"
#include <stdint.h>
#include <string.h>
void st06__Stg_step_launched_object_blink_out(StgRec *);
extern u16 St06_launched_shape_u[],St06_launched_shape_v[],St06_launched_mask80_shape_u[],St06_launched_mask80_shape_v[];
#define BASE 0x140000u
#define SIZE 0x420u
#define R (ps1ram+BASE+16)
static u8 expected[SIZE];
static unsigned pending, change, effect;
static s32 sine,cosine;
static s16 yaw;
static u8 *e(void) { return expected+16; }
static void p16(unsigned o,u16 v) { memcpy(e()+o,&v,2); }
static void p32(unsigned o,u32 v) { memcpy(e()+o,&v,4); }
static u16 g16(unsigned o) { u16 v;memcpy(&v,e()+o,2);return v; }
static u32 g32(unsigned o) { u32 v;memcpy(&v,e()+o,4);return v; }
static void poke(unsigned o,u8 v) { e()[o]=R[o]=v; }
static void image(void) { FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0); }
static void common(void) {
    unsigned table = PS1_A(e()[3]&0x80 ? St06_launched_mask80_shape_u : St06_launched_shape_u)-PS1_KSEG0_BASE;
    unsigned row = e()[0xF]*4u; /* fixture selector domain: rows 0..2 */
    p32(0x9C,0);
    if(g32(0x44)!=0 || (s16)g16(0x48)!=0) {
        e()[0x96]=ps1ram[table+row]; e()[0x97]=ps1ram[table+row+2];
    }
    memcpy(e()+0x34,e()+0x1C,16); memcpy(e()+0x2C,e()+0x14,8); pending=2;
}
static u16 velocity(s32 v) {
    u32 shifted=(0u-(u32)v)<<5;
    return (u16)((shifted>>4)|(shifted&(1u<<31)?0xF0000000u:0));
}
static void after_motion(void) {
    int timer=(s8)e()[0xD];
    p16(0x90,g16(0x14)); p16(0x94,g16(0x18)); p16(0x92,g16(0x16)-16u);
    if(timer<30) {
        if(timer&(timer<15?1:-1)) p32(0x8C,e()[0x8C]==0xFF?0x2C808080:0x2CFFFFFF);
        e()[0xD]++; pending=10;
    } else pending=6;
}
static long long call(int kind,long long a,long long b,long long c) {
    image(); (void)c;
    if(kind==FTG_30150) {
        unsigned off=pending==3?0x34:0x1C;
        FT_CHECK((pending==3 || pending==4) && (void *)(intptr_t)a==R+off && (void *)(intptr_t)b==R+(pending==3?0x2C:0x14));
        if(change) { poke(off+2,e()[off+2]^0xA5); poke(pending==3?0x2D:0x17,e()[pending==3?0x2D:0x17]^0x8B); }
        pending++; return 0;
    }
    FT_CHECK((void *)(intptr_t)a==R);
    if(kind==FTG_ST06_D4_DEA8) {
        FT_CHECK(pending==2);
        if(change) { poke(0xD,e()[0xD]^0x41); poke(0x15,e()[0x15]^0x87); }
        pending=3;
    } else if(kind==FTG_ST06_D4_DC0C) {
        FT_CHECK(pending==5);
        if(change) { poke(0xD,e()[0xD]^0x80); poke(0x19,e()[0x19]^0x91); }
        after_motion(); return 0x1234;
    } else {
        FT_CHECK(kind==FTG_ST06_D4_DF9C && pending==7 && (void *)(intptr_t)b==R+0x300);
        poke(0,e()[0]^0xFF); poke(0x301,0x73); e()[0]=0; pending=9;
    }
    return 0;
}
static long long debris(int kind,long long a,long long b,long long c) {
    image(); (void)b; (void)c;
    if(kind==FTG_RSIN) {
        FT_CHECK(pending==0 && a==yaw);
        if(change) { yaw^=0x7312; ((PL_WORK *)Player_work)->rot.y=yaw; }
        p16(0x44,velocity(sine)); p16(0x46,0xF000); pending=1; return sine;
    }
    if(kind==FTG_RCOS) {
        FT_CHECK(pending==1 && a==yaw);
        p16(0x48,velocity(cosine)); e()[0xA]=1; e()[8]=1;
        p16(0x4C,0); p16(0x4E,0x200); p16(0x50,0); p32(0x9C,0); common(); return cosine;
    }
    FT_CHECK(kind==FTG_31618 && pending==6);
    if(effect) pending=7; else { e()[0]=0; pending=9; }
    return effect?(long long)(intptr_t)(R+0x300):0;
}
static void pool(int kind,long long a) {
    image(); FT_CHECK(kind==FTP_18D8 && pending==9 && (void *)(intptr_t)a==R); pending=10;
}
static void run(u32 flags,u8 state,u32 motion,u16 z,u8 variant,u8 selector,u8 timer,u8 color) {
    unsigned i;
    for(i=0;i<SIZE;i++) expected[i]=(u8)(i*37+state*13+selector*7+timer);
    e()[0xA]=state; e()[3]=variant; e()[0xF]=selector; e()[0xD]=timer; e()[0x8C]=color;
    p32(0x9C,flags); p32(0x44,motion); p16(0x48,z);
    p16(0x14,0x8000); p16(0x16,0x8007); p16(0x18,0x7FFF);
    memcpy(ps1ram+BASE,expected,SIZE); yaw=(s16)0x9345; ((PL_WORK *)Player_work)->rot.y=yaw;
    if(flags&0x20000000) pending=0;
    else if(flags&(state?0x1C000000:0x1A000000)) { p32(0x9C,0); pending=6; }
    else { common(); }
    st06__Stg_step_launched_object_blink_out((StgRec *)R); FT_CHECK(pending==10); image();
}
void functest_st06_Stg_step_launched_object_blink_out(void) {
    static const u32 flags[]={0,1,0x02000000,0x04000000,0x08000000,0x10000000,0x20000000,0x3E000000,1u<<31};
    static const u8 timers[]={0x80,0xFF,0,1,2,14,15,16,29,30,31,127};
    static const s32 trig[]={-4096,0,1,4096,0x01000000};
    static const u8 selectors[]={0,1,2};
    static const u8 states[]={0,1,0x80,0xFF};
    u8 saved[SIZE],tables[0x40]; s16 saved_yaw=((PL_WORK *)Player_work)->rot.y;
    u8 *table=ps1ram+(PS1_A(St06_launched_shape_u)-PS1_KSEG0_BASE);
    unsigned i,j,k,t;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(tables,table,sizeof(tables));
    for(i=0;i<sizeof(tables);i++) table[i]=(u8)(i*43+(i>>8)*17);
    ft_gen_hook=call; ft_hook_st06_d4=call; ft_hook_debris=debris; ft_hook_pool=pool;
    for(change=0;change<2;change++) for(effect=0;effect<2;effect++) {
        sine=17; cosine=-4096;
        for(i=0;i<sizeof(flags)/sizeof(flags[0]);i++) for(j=0;j<4;j++) for(k=0;k<2;k++)
            run(flags[i],states[j],0,0,(u8)(k?0x80:0),0,timers[(i+j)%12],k?0xFF:0x80);
        for(t=0;t<12;t++) for(i=0;i<4;i++) for(j=0;j<3;j++) for(k=0;k<2;k++)
            run(0,0,i==1?1:i==2?0x10000u:0,i==3?0x8000:0,k?0xFF:0x7F,selectors[j],timers[t],j?0xFF:0xFE);
        for(i=0;i<5;i++) { sine=trig[i]; cosine=trig[4-i]; run(0x20000000,0,0,0,0,0,0,0); }
    }
    ft_gen_hook=NULL; ft_hook_st06_d4=NULL; ft_hook_debris=NULL; ft_hook_pool=NULL;
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(table,tables,sizeof(tables)); ((PL_WORK *)Player_work)->rot.y=saved_yaw;
}
