/* DATA-OK: synthetic CD state, requests, file entries and drive responses.
 * Model: main/game_80017618/Cd_state_read_range.s. Every state/default and
 * readiness/wait/skip/status/timeout gate, command order and parameter bytes,
 * all 127 volume calls, call-time global snapshots and final whole RAM. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void Cd_state_read_range(void);
#define CD 0x98820u
#define CD_SIZE 0x400u
#define MIX 0xAD140u
#define MIX_SIZE 0x20u
#define REQUEST 0x150000u
#define LOW24 ((1u<<24)-1u)
enum { PAUSE=7201, MODE, FINISH, POSITION, CONTROL, VOLUME };
typedef struct { int kind;long long a;u8 data[8];unsigned size;u8 cd[CD_SIZE],mix[MIX_SIZE]; } Event;
static Event events[136];static unsigned count,cursor;
static u8 saved[PS1_RAM_SIZE],expected[PS1_RAM_SIZE],position[8];
static u8 pause_ready,result_status;static u32 mode_wait;
static void word(u8 *ram,unsigned o,u32 v){memcpy(ram+o,&v,4);}
static void half(u8 *ram,unsigned o,u16 v){memcpy(ram+o,&v,2);}
static u32 readword(const u8 *ram,unsigned o){u32 v;memcpy(&v,ram+o,4);return v;}
static u16 readhalf(const u8 *ram,unsigned o){u16 v;memcpy(&v,ram+o,2);return v;}
static void event(int k,long long a,const u8 *data,unsigned size){
    Event *e=&events[count++];e->kind=k;e->a=a;e->size=size;if(size)memcpy(e->data,data,size);
    memcpy(e->cd,expected+CD,CD_SIZE);memcpy(e->mix,expected+MIX,MIX_SIZE);
}
static void observe(int k,long long a,const u8 *data){
    Event *e;FT_CHECK(cursor<count);if(cursor>=count)return;e=&events[cursor++];
    FT_CHECK(k==e->kind && a==e->a);if(e->size)FT_CHECK(data!=NULL && memcmp(data,e->data,e->size)==0);else FT_CHECK(data==NULL);
    FT_CHECK(memcmp(ps1ram+CD,e->cd,CD_SIZE)==0 && memcmp(ps1ram+MIX,e->mix,MIX_SIZE)==0);
}
static void control_effect(u8 *ram,u8 cmd){
    unsigned i;for(i=0;i<8;i++)ram[0x98A98+i]=(u8)(0xA0+cmd+i);
    ram[0x98A98] /* PS1-layout: first byte of the CD result buffer. */ =cmd==0x1B?result_status:(u8)(0x80|cmd);
    if(cmd==0x1B)word(ram,0x98828,0x123456);
}
static long long loader(int k,long long a,long long b,long long c){
    FT_CHECK(b==0 && c==0);
    if(k==FTL_PAUSE){observe(PAUSE,a,NULL);ps1ram[0x98964]=pause_ready;}
    else if(k==FTL_MODE){observe(MODE,a,NULL);word(ps1ram,0x98828,mode_wait);}
    else {FT_CHECK(k==FTL_FINISH);observe(FINISH,a,NULL);}return 0;
}
static long long hook(int k,long long a,long long b,long long c){
    if(k==FTG_CD_POSITION){u8 *p=(u8 *)(uintptr_t)b;FT_CHECK(p!=NULL && c==0);observe(POSITION,a,NULL);memcpy(p,position,8);return (long long)(uintptr_t)p;}
    if(k==FTG_CD_CONTROL_ALIAS){u8 *p=(u8 *)(uintptr_t)b;FT_CHECK(c==(long long)(uintptr_t)(ps1ram+0x98A98));observe(CONTROL,a,p);control_effect(ps1ram,(u8)a);return 0;}
    FT_CHECK(k==FTG_CD_VOLUME && b==0 && c==0);observe(VOLUME,a,NULL);return 0;
}
static void model(s32 selector,s32 lba,u32 arg8,u32 argC){
    unsigned i;u32 timer;u8 filter[2]={1,(u8)((arg8>>24)&31)};
    if(selector<0 || selector>3)return;
    if(selector==0){
        if(expected[0x98964]==0){event(PAUSE,0,NULL,0);expected[0x98964]=pause_ready;}
        expected[0x988D0]=2;word(expected,0x989C4,readword(expected,0x989C4)+1);
    }
    if(selector<=1){
        if(expected[0x98964]==0)return;
        half(expected,0xAD14E,0x7F);event(MODE,0xC8,NULL,0);word(expected,0x98828,mode_wait);
        word(expected,0x989C4,readword(expected,0x989C4)+1);
    }
    if(selector<=2){
        timer=readword(expected,0x98828);if(timer){word(expected,0x98828,timer-1);return;}
        expected[0x988C0]=0;expected[0x98964]=0;expected[0x9896C]=0;
        if(expected[0x98B42]!=2){
            word(expected,0x989B0,(u32)lba+(argC&LOW24));
            event(POSITION,(s32)((int64_t)lba+(arg8&LOW24)),NULL,0);
            event(CONTROL,0xD,filter,2);control_effect(expected,0xD);
            event(CONTROL,2,position,8);control_effect(expected,2);
            event(CONTROL,0x1B,NULL,0);control_effect(expected,0x1B);
            word(expected,0x98828,0);expected[0x98AB8]=expected[0x98A98];
        }
        word(expected,0x989C4,readword(expected,0x989C4)+1);
    }
    if((expected[0x98AB8]&0x20)==0){
        timer=readword(expected,0x98828)+1;word(expected,0x98828,timer);if(timer>=0x96)expected[0x9896C]|=0x10;return;
    }
    for(i=0;i<0x7F;i++)event(VOLUME,i,NULL,0);
    expected[0x98B42]=0;half(expected,0xAD142,readhalf(expected,0xAD142)&0x7FFF);event(FINISH,0,NULL,0);
}
void functest_Cd_state_read_range(void){
    static const s32 states[]={-1,0,1,2,3,4,255},timers[]={-2,-1,0,1,148,149,150},lbas[]={0,150,12345,-150};
    /* PS1-layout: Cd_file_table is 0xBA0 bytes, 248 12-byte entries. */
    static const u32 files[]={0,1,2,247};
    static const u8 idles[]={0,1,0x80},skips[]={0,2,0xFF};
    static const u32 args8[]={0,0x1F000001u,0xFF123456u,(1u<<31)|1u},argsC[]={0,1,(0xABu<<24)|0x654321u,LOW24};
    unsigned s,idle,ready,t,delay,skip,status,p,i;FtGenHook *oldldr=ft_hook_ldr,*oldprivate=ft_hook_solsw105;
    memcpy(saved,ps1ram,PS1_RAM_SIZE);ft_hook_ldr=loader;ft_hook_solsw105=hook;
    for(s=0;s<7;s++)for(idle=0;idle<3;idle++)for(ready=0;ready<2;ready++)for(t=0;t<7;t++)for(delay=0;delay<2;delay++)for(skip=0;skip<3;skip++)for(status=0;status<2;status++)for(p=0;p<4;p++){
        memcpy(expected,saved,PS1_RAM_SIZE);for(i=0;i<CD_SIZE;i++)expected[CD+i]=(u8)(i*37+s+p);for(i=0;i<MIX_SIZE;i++)expected[MIX+i]=(u8)(i*17+t);
        word(expected,0x989C4,(u32)states[s]);word(expected,0x98828,(u32)timers[t]);expected[0x98964]=idles[idle];expected[0x98B42]=skips[skip];expected[0x98AB8]=status?0x20:0x1F;expected[0x9896C]=0xA5;
        half(expected,0xAD142,(u16)(0x8001+p));word(expected,0x98A84,PS1_KSEG0_BASE+REQUEST);word(expected,REQUEST+4,files[p]);word(expected,REQUEST+8,args8[p]);word(expected,REQUEST+12,argsC[p]);word(expected,0x82CD0+12*files[p],(u32)lbas[p]);
        pause_ready=(u8)ready;mode_wait=delay?2:0;result_status=(p&1)?0x20:0;for(i=0;i<8;i++)position[i]=(u8)(0x91+i*3+p);
        memcpy(ps1ram,expected,PS1_RAM_SIZE);count=cursor=0;model(states[s],lbas[p],args8[p],argsC[p]);FT_CHECK(count<=136);
        Cd_state_read_range();FT_CHECK(cursor==count);FT_CHECK(memcmp(ps1ram,expected,PS1_RAM_SIZE)==0);
    }
    ft_hook_ldr=oldldr;ft_hook_solsw105=oldprivate;memcpy(ps1ram,saved,PS1_RAM_SIZE);
}
