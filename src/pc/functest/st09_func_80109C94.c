/* DATA-OK: synthetic descriptors, hit flags, health and angular boundaries.
 * st09/func_80109C94.s: low-24 damage gates hits, health is narrowed
 * before signed <=0, dead actors use descriptor limit as counter step.
 * Counter comparisons are signed HALFWORDS. Sound precedes optional
 * bearing; origin versus position and the 0x800 yaw split are checked.
 * Every store and call snapshot is compared, including unchanged guards. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
s32 st09__func_80109C94(StgRec *);
extern u32 D_80098844;
#define REC 0x140000u
#define TABLE 0x150000u
#define DESC 0x151000u
static u8 before[sizeof(StgRec)];
static unsigned calls,expect_turn,use_position;
static s32 expect_sound;
static s32 bearing_result;
static void put16(u8 *p,u32 v){u16 h=(u16)v;memcpy(p,&h,2);}
static void put32(u8 *p,u32 v){memcpy(p,&v,4);}
static s32 signed16(u32 v){v&=0xffff;return v<0x8000?(s32)v:(s32)v-0x10000;}
static void sound(s16 id,void *p){FT_CHECK(calls++==0 && id==expect_sound && p==ps1ram+REC+0x14);FT_CHECK(memcmp(ps1ram+REC,before,sizeof(before))==0);}
static s32 bearing(SVECTOR *a,SVECTOR *b){
    static const u8 zero[8]={0};FT_CHECK(calls++==1 && expect_turn && (u8 *)b==ps1ram+REC+0x364);
    if(use_position)FT_CHECK((u8 *)a==ps1ram+REC+0x14);else FT_CHECK(memcmp(a,zero,8)==0);
    FT_CHECK(memcmp(ps1ram+REC,before,sizeof(before))==0);return bearing_result;
}
void functest_st09_func_80109C94(void){
    static const u32 damages[]={0,1,2,255,65536,((1u<<24)-1u)},masks[]={0,0x04000000,0x08000000,0x10000000,0x20000000,0x38000000,(1u<<31)};
    static const u16 flags[]={0,2,8,0xffff},relative[]={0,0x3ff,0x400,0x401,0xbff,0xc00,0xc01};
    static const s32 bearings[]={0,0x8000,0xffff,0x10000,0x12345678};static const u8 limits[]={0,1,255};
    u8 saved[sizeof(StgRec)],ts[1024],ds[16],initial[sizeof(StgRec)],expected[sizeof(StgRec)];u32 root=D_80098844;
    unsigned d,m,h,c,f,p,y,l,i;
    memcpy(saved,ps1ram+REC,sizeof(saved));memcpy(ts,ps1ram+TABLE,sizeof(ts));memcpy(ds,ps1ram+DESC,sizeof(ds));D_80098844=PS1_A(ps1ram+TABLE);
    ft_hook_func_8001A050=sound;ft_hook_func_80031198=bearing;
    for(d=0;d<6;d++)for(m=0;m<7;m++)for(h=0;h<7;h++)for(c=0;c<6;c++)for(f=0;f<4;f++)for(p=0;p<2;p++)for(y=0;y<7;y++)for(l=0;l<3;l++){
        u32 healths[]={0,1,(damages[d]-1)&0xffff,damages[d]&0xffff,(damages[d]+1)&0xffff,0x8000,0xffff};
        u32 counts[]={limits[l],(limits[l]+1)&0xffff,(limits[l]-1)&0xffff,0x7fff,0x8000,0xffff};
        u32 health=healths[h],count=counts[c],grp=flags[f],step=damages[d],word=masks[m]|step,angle;
        unsigned idx=(h&1)?255:0;int active=step!=0,hit=active && (masks[m]&0x38000000)!=0;
        bearing_result=bearings[(h+c+y)%5];angle=((u32)bearing_result+relative[y])&0xffff;
        memset(ps1ram+TABLE,0,1024);put32(ps1ram+TABLE+idx*4,PS1_A(ps1ram+DESC));memset(ps1ram+DESC,0x5a,16);ps1ram[DESC+9]=limits[l];
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+d+m+h+c+f+p+y+l);
        initial[2]=(u8)idx;put32(initial+0x35C,word);put16(initial+0x6E,health);put16(initial+0x352,count);put16(initial+0x348,grp);put16(initial+0x36A,p);put16(initial+0x56,angle);
        memcpy(expected,initial,sizeof(expected));expect_turn=0;expect_sound=0;use_position=p;
        if(hit){
            u32 left=(health-step)&0xffff;put16(expected+0x6E,left);put16(expected+0xB2,health);
            if(signed16(left)<=0){grp=(grp&0xfffd)|0x88;put16(expected+0x348,grp);step=limits[l];}
            if(grp&8){count=(count+step)&0xffff;put16(expected+0x352,count);expect_turn=(word&0x20000000) || signed16(count)>=limits[l];}
            expect_sound=((word&0x20000000) || signed16(count)>=limits[l])?0xA2:0xA0;
        }else if(active)expect_sound=0xA3;
        memcpy(before,expected,sizeof(expected));
        if(expect_turn){
            u32 out=(u32)bearing_result;
            if(p && (((angle-(u32)signed16(out))+0x400)&0xfff)>=0x800)out=(out+0x800)&0xfff;
            put16(expected+0x56,out);expected[9]=4;put16(expected+0xA,0);put16(expected+0x352,0);
        }
        if(hit)put16(expected+0x15E,0x7fff);
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;
        FT_CHECK(st09__func_80109C94((StgRec *)(ps1ram+REC))==1);
        FT_CHECK(calls==(active?1+expect_turn:0));FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_hook_func_8001A050=NULL;ft_hook_func_80031198=NULL;D_80098844=root;memcpy(ps1ram+REC,saved,sizeof(saved));memcpy(ps1ram+TABLE,ts,sizeof(ts));memcpy(ps1ram+DESC,ds,sizeof(ds));
}
