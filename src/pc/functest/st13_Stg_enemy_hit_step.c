/* DATA-OK: synthetic descriptors, hit words and guarded actor records.
 * Model: st13/objects_and_actors/Stg_enemy_hit_step.s. Low-24-bit step and high-mask
 * gates, signed halfword health floor, descriptor limit/equality, health zero,
 * both bearing-high-half branches, return values and every assembly store.
 * Turn/sound stubs mutate counter, health, flags, bearing and descriptor limit
 * to distinguish assembly reloads from its cached pre-call limit. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
s32 st13__Stg_enemy_hit_step(StgRec *);
#define BASE 0x140000u
#define SIZE 0x620u
#define TAB 0x150000u
static u8 expected[SIZE];
typedef struct{int kind;u8 image[SIZE];}Event;
static Event events[2];static unsigned count,cursor;
static s32 bearing;s16 heading;static s16 sound_id;
static unsigned mutation_mode,descriptor;static u8 limit;
static void half(unsigned o,u32 v){u16 h=(u16)v;memcpy(expected+16+o,&h,2);}
static void word(unsigned o,u32 v){memcpy(expected+16+o,&v,4);}
static u16 gethalf(unsigned o){u16 v;memcpy(&v,expected+16+o,2);return v;}
static u32 getword(unsigned o){u32 v;memcpy(&v,expected+16+o,4);return v;}
/* Callees change fields the assembly reloads, and a limit it already cached. */
static void change(u8 *image,int phase){
    static const u32 after_sound[]={0,0x1234,0xFFFFF800u,0x10000};
    u16 total,health,flags;
    if(!mutation_mode)return;
    if(phase==1){
        total=mutation_mode==1?limit:mutation_mode==2?(u16)(limit+1):0;
        health=mutation_mode==1?1:mutation_mode==2?0:0x8000;
        /* PS1-layout: +16 guard, counter +0x35A and health +0x6E. */
        memcpy(image+16+0x35A,&total,2);memcpy(image+16+0x6E,&health,2);
        if(image==ps1ram+BASE)ps1ram[descriptor]=(u8)(limit^0xFF);
    }else{
        /* PS1-layout: +16 guard, flags +0x348 and bearing +0x354. */
        flags=mutation_mode==3?0xFFFF:0x2400;memcpy(image+16+0x348,&flags,2);memcpy(image+16+0x354,&after_sound[mutation_mode],4);
    }
}
static void event(int kind){events[count].kind=kind;memcpy(events[count++].image,expected,SIZE);}
static void observe(int kind){FT_CHECK(cursor<count);if(cursor<count){FT_CHECK(events[cursor].kind==kind);FT_CHECK(memcmp(ps1ram+BASE,events[cursor++].image,SIZE)==0);}}
static s32 turn(void *pos,u8 *sub,s16 angle,s32 flag){
    FT_CHECK((u8 *)pos==ps1ram+BASE+16+0x14 && sub==ps1ram+BASE+16+0x370 && angle==heading && flag==0);
    observe(1);change(ps1ram+BASE,1);return bearing;
}
static void sound(s16 id,void *pos){FT_CHECK(id==sound_id && pos==ps1ram+BASE+16+0x14);observe(2);change(ps1ram+BASE,2);}
void functest_st13_Stg_enemy_hit_step(void){
    static const u32 flags[]={0,1,0x08000000,0x08000001,0x10000002,0x2000FFFF,0x38010000,0x38FFFFFF,0x40000001};
    static const u16 healths[]={0,1,2,127,32767,32768,65535},totals[]={0,1,254,255,256,65535};
    static const s16 headings[]={-32768,-1,0,1,0x7FF,0xFFF,32767};
    static const u8 limits[]={0,1,127,255},kinds[]={0,1,255};
    static const u32 bearings[]={0,0xFFF,0xFFFF,0x10000,0xFFFFF900u};
    u8 saved[SIZE],table_saved[0x2000],initial[SIZE];u32 oldptr;unsigned f,h,t,l,k,b,m,i;
    memcpy(saved,ps1ram+BASE,SIZE);memcpy(table_saved,ps1ram+TAB,sizeof table_saved);memcpy(&oldptr,ps1ram+0x98844,4);
    {u32 addr=PS1_KSEG0_BASE+TAB;memcpy(ps1ram+0x98844,&addr,4);}
    for(i=0;i<3;i++){u32 addr=PS1_KSEG0_BASE+TAB+0x1000+16*kinds[i];memcpy(ps1ram+TAB+4*kinds[i],&addr,4);}
    ft_hook_Bearing_turn_quadrant=turn;ft_hook_Sound_queue_command_at=sound;
    for(f=0;f<9;f++)for(h=0;h<7;h++)for(t=0;t<6;t++)for(l=0;l<4;l++)for(k=0;k<3;k++)for(b=0;b<5;b++)for(m=0;m<4;m++){
        u32 step=flags[f]&((1u<<24)-1u),left,total,angle; s32 want=0,got;
        for(i=0;i<SIZE;i++)expected[i]=(u8)(i*37+f+h);
        expected[16+2]=kinds[k];heading=headings[h];bearing=b==4?-1792:(s32)bearings[b];
        half(0x56,(u16)heading);half(0x6E,healths[h]);half(0x35A,totals[t]);half(0x348,0x4000);word(0x368,flags[f]);
        mutation_mode=m;limit=limits[l];descriptor=TAB+0x1000+16*kinds[k]+9;ps1ram[descriptor]=limit;memcpy(initial,expected,SIZE);count=cursor=0;
        if(step && (flags[f]&0x38000000u)){
            total=(totals[t]+step)&0xFFFF;half(0x35A,total);half(0xB2,healths[h]);
            left=(healths[h]-step)&0xFFFF;if(left&0x8000)left=0;half(0x6E,left);event(1);change(expected,1);
            word(0x354,bearings[b]);half(0x15E,0x7FFF);
            if(gethalf(0x35A)>limit || gethalf(0x6E)==0){want=-1;half(0x35A,0);sound_id=0xA2;event(2);change(expected,2);half(0x348,gethalf(0x348)|((getword(0x354)&0xFFFF0000u)?0x10:8));}
            else{want=1;sound_id=0xA0;event(2);change(expected,2);}
            angle=getword(0x354);if(angle&0xFFFF0000u)angle+=0x800;word(0x354,angle&0xFFFF);
        }
        memcpy(ps1ram+BASE,initial,SIZE);got=st13__Stg_enemy_hit_step((StgRec *)(ps1ram+BASE+16));
        FT_CHECK(ps1ram[descriptor]==(step && (flags[f]&0x38000000u) && m?(u8)(limit^0xFF):limit));
        FT_CHECK(got==want && cursor==count);FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0);
    }
    ft_hook_Bearing_turn_quadrant=NULL;ft_hook_Sound_queue_command_at=NULL;memcpy(ps1ram+BASE,saved,SIZE);memcpy(ps1ram+TAB,table_saved,sizeof table_saved);memcpy(ps1ram+0x98844,&oldptr,4);
}
