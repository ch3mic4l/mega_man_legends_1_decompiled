/* DATA-OK: synthetic descriptors, hit flags, health and angular boundaries.
 * Stg_slot_hit_reaction.s selects the sound/control path before calling sound,
 * reloads +36A after sound and +56 after bearing, then writes state/counter
 * and tint. Keep the original numeric matrix and add focused call-effect
 * cases; sound IDs are checked as full s32 words. Descriptor/table/root
 * inputs must remain unchanged, including entries not used by the case.
 * Focused high-only damages isolate bits 17 through 23; bit 16 is in the
 * original matrix. Each must take the nonzero-damage call/store path. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
s32 st09__Stg_slot_hit_reaction(StgRec *);
extern u32 D_80098844;
#define REC 0x140000u
#define TABLE 0x150000u
#define DESC 0x151000u
static u8 before[2][sizeof(StgRec)];
static unsigned calls,expect_turn,use_position,effects;
static s32 expect_sound,bearing_result;
static void put16(u8 *p,u32 v){u16 h=(u16)v;memcpy(p,&h,2);}
static void put32(u8 *p,u32 v){memcpy(p,&v,4);}
static s32 signed16(u32 v){v&=0xffff;return v<0x8000?(s32)v:(s32)v-0x10000;}
static u32 half(const u8 *p){u16 v;memcpy(&v,p,2);return v;}
static void call_effects(StgRec *r,unsigned stage){
    static const u16 angles[]={0x400,0x3ff,0xc00,0xbff};
    if(!effects)return;
    if(stage==0){
        r->f36A=(u16)(effects&1);r->f56=0x1357;r->f09=0xa5;r->state=0xa6;r->f0B=0xa7;
        r->f352=0x1357;r->fB2=0x5678;r->f15E=0x1234;r->sub.flags=2;
        put32((u8 *)r+0x35C /* PS1-layout */,0);
    }else{
        r->f56=(s16)signed16((u32)bearing_result+angles[effects-1]);
        r->f352=0x2468;r->f09=0xb5;r->state=0xb6;r->f0B=0xb7;r->fB2=0x6789;r->f15E=0x2345;
    }
}
static void sound(s32 id,void *p){
    FT_CHECK(calls++==0 && id==expect_sound && p==ps1ram+REC+0x14);
    FT_CHECK(memcmp(ps1ram+REC,before[0],sizeof(StgRec))==0);call_effects((StgRec *)(ps1ram+REC),0);
}
static s32 bearing(SVECTOR *a,SVECTOR *b){
    static const u8 zero[8]={0};
    FT_CHECK(calls++==1 && expect_turn && (u8 *)b==ps1ram+REC+0x364);
    if(use_position)FT_CHECK((u8 *)a==ps1ram+REC+0x14);else FT_CHECK(memcmp(a,zero,8)==0);
    FT_CHECK(memcmp(ps1ram+REC,before[1],sizeof(StgRec))==0);
    call_effects((StgRec *)(ps1ram+REC),1);return bearing_result;
}
static void exercise(u32 damage,u32 mask,u32 health,u32 count,u32 grp,u8 position,
                     u32 angle,s32 result,u8 limit,u8 index,unsigned scenario,unsigned seed){
    u8 initial[sizeof(StgRec)],expected_table[1024],expected_desc[16];StgRec expected_record;u8 *expected=(u8 *)&expected_record;
    u32 hit_word=mask|damage;unsigned i;int active=damage!=0,hit=active && (mask&0x38000000)!=0;
    memset(ps1ram+TABLE,0,1024);put32(ps1ram+TABLE+index*4,PS1_A(ps1ram+DESC));memset(ps1ram+DESC,0x5a,16);ps1ram[DESC+9]=limit;
    memcpy(expected_table,ps1ram+TABLE,sizeof(expected_table));memcpy(expected_desc,ps1ram+DESC,sizeof(expected_desc));
    for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+seed);
    initial[2]=index;put32(initial+0x35C,hit_word);put16(initial+0x6E,health);put16(initial+0x352,count);
    put16(initial+0x348,grp);put16(initial+0x36A,position);put16(initial+0x56,angle);
    memcpy(expected,initial,sizeof(expected_record));effects=scenario;bearing_result=result;expect_turn=0;expect_sound=0;
    if(hit){
        /* PS1-layout: byte offsets below view the complete expected_record object. */
        u32 left=(health-damage)&0xffff;put16(expected+0x6E,left);put16(expected+0xB2,health);
        if(signed16(left)<=0){grp=(grp&0xfffd)|0x88;put16(expected+0x348,grp);damage=limit;}
        if(grp&8){count=(count+damage)&0xffff;put16(expected+0x352,count);expect_turn=(hit_word&0x20000000) || signed16(count)>=limit;}
        expect_sound=((hit_word&0x20000000) || signed16(count)>=limit)?0xA2:0xA0;
    }else if(active)expect_sound=0xA3;
    memcpy(before[0],expected,sizeof(expected_record));
    if(active)call_effects((StgRec *)expected,0);
    /* PS1-layout: byte offsets below view the complete expected_record object. */
    use_position=half(expected+0x36A)&1;
    if(expect_turn){
        u32 out=(u32)result;
        memcpy(before[1],expected,sizeof(expected_record));call_effects((StgRec *)expected,1);
        /* PS1-layout: byte offsets below view the complete expected_record object. */
        if(use_position && (((u32)signed16(half(expected+0x56))-(u32)signed16(out)+0x400)&0xfff)>=0x800)out=(out+0x800)&0xfff;
        put16(expected+0x56,out);expected[9]=4;put16(expected+0xA,0);put16(expected+0x352,0);
    }
    /* PS1-layout: byte offsets below view the complete expected_record object. */
    if(hit)put16(expected+0x15E,0x7fff);
    memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;
    FT_CHECK(st09__Stg_slot_hit_reaction((StgRec *)(ps1ram+REC))==1);
    FT_CHECK(calls==(active?1+expect_turn:0));FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected_record))==0);
    FT_CHECK(D_80098844==PS1_A(ps1ram+TABLE) && memcmp(ps1ram+TABLE,expected_table,sizeof(expected_table))==0 && memcmp(ps1ram+DESC,expected_desc,sizeof(expected_desc))==0);
}
void functest_st09_Stg_slot_hit_reaction(void){
    static const u32 damages[]={0,1,2,255,65536,((1u<<24)-1u),0x20000,0x40000,0x80000,0x100000,0x200000,0x400000,0x800000},masks[]={0,0x04000000,0x08000000,0x10000000,0x20000000,0x38000000,(1u<<31),0x09000000,0x0a000000,0x0c000000,0x48000000,((1u<<31)|0x08000000u)};
    static const u16 flags[]={0,2,8,0xffff},relative[]={0,0x3ff,0x400,0x401,0xbff,0xc00,0xc01};
    static const s32 bearings[]={0,0x8000,0xffff,0x10000,0x12345678};static const u8 limits[]={0,1,255};
    u8 saved[sizeof(StgRec)],ts[1024],ds[16];u32 root=D_80098844;unsigned d,m,h,c,f,p,y,l,e,path,b;
    memcpy(saved,ps1ram+REC,sizeof(saved));memcpy(ts,ps1ram+TABLE,sizeof(ts));memcpy(ds,ps1ram+DESC,sizeof(ds));D_80098844=PS1_A(ps1ram+TABLE);
    ft_hook_Sound_queue_command_at_word=sound;ft_hook_Bearing_between_svec=bearing;
    for(d=0;d<13;d++)for(m=0;m<12;m++)for(h=0;h<7;h++)for(c=0;c<6;c++)for(f=0;f<4;f++)for(p=0;p<2;p++)for(y=0;y<7;y++)for(l=0;l<3;l++){
        if(m>=7 && (d || h!=1 || c!=2 || f!=2 || p || y || l!=1))continue;
        if(d>=6 && (m!=2 || h!=1 || c!=2 || f!=2 || p || y || l!=1))continue;
        u32 healths[]={0,1,(damages[d]-1)&0xffff,damages[d]&0xffff,(damages[d]+1)&0xffff,0x8000,0xffff};
        u32 counts[]={limits[l],(limits[l]+1)&0xffff,(limits[l]-1)&0xffff,0x7fff,0x8000,0xffff};
        s32 result=bearings[(h+c+y)%5];
        exercise(damages[d],masks[m],healths[h],counts[c],flags[f],(u8)p,((u32)result+relative[y])&0xffff,result,limits[l],(h&1)?255:0,0,d+m+h+c+f+p+y+l);
    }
    /* Focused opaque-call cases: A3, A0, threshold A2, forced A2,
     * non-reacting A2, and exact-zero-health A2. Both argument modes occur. */
    for(e=1;e<5;e++)for(path=0;path<6;path++)for(p=0;p<2;p++)for(y=0;y<3;y++)for(b=0;b<5;b++)for(l=1;l<3;l++){
        u32 mask=path==0?0:path==3||path==4?0x20000000:0x08000000;
        u32 grp=path==4?0:path==5?2:8,health=path==5?1:2,count=path==1?0xffff:path==2?limits[l]:0;
        exercise(1,mask,health,count,grp,(u8)p,((u32)bearings[b]+relative[y])&0xffff,bearings[b],limits[l],p?255:0,e,e+path+p+y+b+l);
    }
    ft_hook_Sound_queue_command_at_word=NULL;ft_hook_Bearing_between_svec=NULL;D_80098844=root;
    memcpy(ps1ram+REC,saved,sizeof(saved));memcpy(ps1ram+TABLE,ts,sizeof(ts));memcpy(ps1ram+DESC,ds,sizeof(ds));
}
