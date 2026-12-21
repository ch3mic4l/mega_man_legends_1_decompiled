/* DATA-OK: synthetic interaction/player records and scene responses.
 * Model: st13/objects_and_actors/Stg_entry_object_wait_player_use.s. Signed/open heading bounds,
 * binding, state and scene gates, signed/low-byte messages, stage byte versus
 * halfword, probe results and both mode nibbles. Every call snapshots both
 * guarded records, including the saved player motion stores. Repeated flag
 * 0x49 calls return both stable and opposite answers in the same invocation. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st13__Stg_entry_object_wait_player_use(StgRec *);
#define BASE 0x140000u
#define SIZE 0x620u
#define PLAYER 0xB51B0u
#define PSIZE 0x800u
#define FLAG_EVENT 7101
#define SOUND_EVENT 7102
static u8 expected[SIZE],player[PSIZE];
typedef struct{int kind;long long a,b,ret;u8 actor[SIZE],player[PSIZE];}Event;
static Event events[8];static unsigned count,cursor;
static void word(u8 *p,unsigned o,u32 v){memcpy(p+o,&v,4);}
static void half(u8 *p,unsigned o,s32 v){u16 h=(u16)v;memcpy(p+o,&h,2);}
static s32 readhalf(u8 *p,unsigned o){s16 h;memcpy(&h,p+o,2);return h;}
static void event(int kind,long long a,long long b,long long ret){Event *e=&events[count++];e->kind=kind;e->a=a;e->b=b;e->ret=ret;memcpy(e->actor,expected,SIZE);memcpy(e->player,player,PSIZE);}
static long long observe(int kind,long long a,long long b){
    Event *e;FT_CHECK(cursor<count);if(cursor>=count)return 0;e=&events[cursor++];
    FT_CHECK(e->kind==kind && e->a==a && e->b==b);FT_CHECK(memcmp(ps1ram+BASE,e->actor,SIZE)==0 && memcmp(ps1ram+PLAYER,e->player,PSIZE)==0);return e->ret;
}
static long long generic(int k,long long a,long long b,long long c){FT_CHECK(c==0);return observe(k,a,b);}
static s32 flag(u32 n){return (s32)observe(FLAG_EVENT,n,0);}
static void sound(s16 id,void *p){observe(SOUND_EVENT,id,(long long)(uintptr_t)p);}
/* The assembly model has explicit exits so an early return never acquires
 * the reset stores from a later branch. No production function computes it. */
static void model(u16 stage,u8 state,u8 mode,s32 message,unsigned flags,unsigned change_flag,unsigned bound,unsigned ready,s16 heading,s16 facing){
    long long rec=(long long)(uintptr_t)(ps1ram+BASE+16),pl=(long long)(uintptr_t)(ps1ram+PLAYER);
    s32 msg;unsigned lower=((u32)(s32)heading+0x620)&0xFFF,upper=((u32)(s32)heading+0x9E0)&0xFFF;
    if((u8)stage==0x13){event(FLAG_EVENT,0x64B,0,flags&1?0x100:0);if(flags&1)return;}
    if(state!=1){event(FLAG_EVENT,0x49,0,flags&2?0x100:0);msg=flags&2?0:message;if(change_flag)flags^=2;}else msg=message;
    if(state==0){
        if(!((s32)lower<facing && facing<(s32)upper && bound))return;
        expected[16+10]=1;word(player,0x184,0);player[0xBD]|=0x40;
        if((u8)stage==0xE || (u8)stage==0x14){event(FTG_53A08,0,0x13,0);return;}
        if(mode==0){event(FTG_53A08,0,0x17,0);return;}
        event(FLAG_EVENT,0x49,0,flags&2?0x100:0);if(!(flags&2))event(FTG_53A08,0,6,0);return;
    }
    if(msg<0)return;
    if(((u32)msg&0xFF)==0){
        event(FTG_42238,pl,0,ready?0x100:0);if(!ready)return;
        if((u8)stage==0xE || (u8)stage==0x14 || stage==0x13){
            expected[16+9]=1;expected[16+0xD]=0x9F;expected[16+0xE]=(u8)(0-expected[16+0xE]);event(SOUND_EVENT,0x178,rec+0x38,0);return;
        }
        event(FLAG_EVENT,0x49,0,flags&2?0x100:0);
        if(flags&2){
            if((mode&0xF)==2){
                unsigned i;event(FTG_42238,pl,0,0);player[8]=3;player[9]=1;player[0xBD]|=0x10;
                for(i=0;i<3;i++){s32 pos=readhalf(player,0x14+2*i);half(player,0x438+2*i,pos);word(player,0x428+4*i,(u32)pos<<16);}
                half(player,0x440,0);half(player,0x444,0);player[0x448]=0;half(player,0x442,facing);
                if(mode&0xF0){
                    event(FLAG_EVENT,0x6B,0,flags&4?0x100:0);
                    if(flags&4){expected[16+0xE]=4;expected[16+9]=2;half(player,0x442,0x7FF);event(SOUND_EVENT,0x176,rec+0x38,0);return;}
                    expected[16+0xE]=0xC;event(FTG_DA8C,0x6B,0,0);event(FTG_53A08,0,0x13,0);expected[16+9]=5;half(player,0x442,0x7FF);return;
                }
                expected[16+0xE]=0xC;expected[16+9]=2;event(SOUND_EVENT,0x176,rec+0x38,0);return;
            }
            expected[16+0xE]=0xF4;expected[16+9]=1;event(SOUND_EVENT,0x178,rec+0x38,0);return;
        }
    }
    player[0xBD]&=0xBF;expected[16+10]=0;
}
void functest_st13_Stg_entry_object_wait_player_use(void){
    static const u16 stages[]={0,0xE,0x14,0x13,0x113,0x80};static const u8 states[]={0,1,2,0xFF},modes[]={0,1,2,0x12,0x82};
    static const s32 messages[]={-1,0,1,0x100,0x101,INT32_MIN};
    static const s16 headings[]={0,0,0,0,0,0,0x900,-32768,32767},facings[]={0x61F,0x620,0x621,0x9DF,0x9E0,0x9E1,0x100,-1,0x800};
    static const s16 positions[]={-32768,-1,0,1,32767};static const u8 dirs[]={0x80,0xFF,0,1,0x7F};
    u8 saved[SIZE],oldplayer[PSIZE],initial[SIZE],initialplayer[PSIZE],oldstage[2];u32 oldmsg;unsigned s,st,m,f,mode,b,r,h,q,i;
    memcpy(saved,ps1ram+BASE,SIZE);memcpy(oldplayer,ps1ram+PLAYER,PSIZE);memcpy(oldstage,ps1ram+0xC1B60,2);memcpy(&oldmsg,ps1ram+0x98A58,4);
    ft_gen_hook=generic;ft_hook_Sce_flag_test=flag;ft_hook_Sound_queue_command_at=sound;
    for(s=0;s<6;s++)for(st=0;st<4;st++)for(m=0;m<6;m++)for(f=0;f<8;f++)for(mode=0;mode<5;mode++)for(b=0;b<2;b++)for(r=0;r<2;r++)for(h=0;h<9;h++)for(q=0;q<2;q++){
        for(i=0;i<SIZE;i++){expected[i]=(u8)(i*37+m);}for(i=0;i<PSIZE;i++){player[i]=(u8)(i*17+st);}
        expected[16+10]=states[st];expected[16+5]=modes[mode];expected[16+0xE]=dirs[h%5];half(expected,16+0x32,headings[h]);
        half(player,0x56,facings[h]);word(player,0x184,PS1_KSEG0_BASE+BASE+16+(b?0:0x1000));player[0xBD]=f&1?0:0xFF;
        for(i=0;i<3;i++)half(player,0x14+2*i,positions[(h+i)%5]);
        memcpy(initial,expected,SIZE);memcpy(initialplayer,player,PSIZE);count=cursor=0;
        model(stages[s],states[st],modes[mode],messages[m],f,q,b,r,headings[h],facings[h]);
        memcpy(ps1ram+BASE,initial,SIZE);memcpy(ps1ram+PLAYER,initialplayer,PSIZE);memcpy(ps1ram+0xC1B60,&stages[s],2);{u32 msg=(u32)messages[m];memcpy(ps1ram+0x98A58,&msg,4);}
        st13__Stg_entry_object_wait_player_use((StgRec *)(ps1ram+BASE+16));FT_CHECK(cursor==count);FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0 && memcmp(ps1ram+PLAYER,player,PSIZE)==0);
    }
    ft_gen_hook=NULL;ft_hook_Sce_flag_test=NULL;ft_hook_Sound_queue_command_at=NULL;memcpy(ps1ram+BASE,saved,SIZE);memcpy(ps1ram+PLAYER,oldplayer,PSIZE);memcpy(ps1ram+0xC1B60,oldstage,2);memcpy(ps1ram+0x98A58,&oldmsg,4);
}
