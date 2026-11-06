/* DATA-OK: synthetic requests and callback addresses. Model from
 * 8001C95C..8001CAA8: error reset (including retries), optional status/position
 * queries, unsigned position limit, enqueue-or-pause, then late request dispatch.
 * Result bytes differ between the two queries. Enqueue/pause switches the
 * request, exposing an early dispatch load. Callbacks have their real types. */
#include "fullmem.h"
#include "wraps.h"
#include "ps1ptr.h"
#include "r4.h"
#include "psyq/libcd.h"
void Cd_supervise(void);
void __real_Cd_control_b_retry(u8,u8 *,u8 *);
CdlCB __real_CdSyncCallback(CdlCB);
CdlCB __real_CdReadyCallback(CdlCB);
s32 __real_CdReset(s32);
s32 __real_CdPosToInt(u8 *);
static FmImg saved,want,got,control;
static unsigned list[16],len,at,resets,delay;
static u32 pos;
static u8 status;
static int active,switched;
static void w32(u8 *p,u32 a,u32 v) {memcpy(p+a,&v,4);}
static void event(unsigned kind) {
    FT_CHECK(at<len);if(at<len)FT_CHECK(list[at]==kind);++at;
    fm_save(&got);FT_CHECK(fm_equal(&want,&got));
}
static void next_request(void) {
    switched=1;w32(ps1ram,0x98A84,PS1_A(ps1ram+0x150020));w32(want.ram,0x98A84,PS1_A(ps1ram+0x150020));
}
static void handler0(void) {FT_CHECK(!switched);event(8);}
static void handler1(void) {FT_CHECK(switched);event(9);}
CdlCB __wrap_CdSyncCallback(CdlCB cb) {if(!active)return __real_CdSyncCallback(cb);FT_CHECK(cb==NULL);event(1);return NULL;}
FtCdReadyHook *ft_hook_cdready;
CdlCB __wrap_CdReadyCallback(CdlCB cb) {if(!active) {if(ft_hook_cdready) {ft_hook_cdready(cb);return NULL;}return __real_CdReadyCallback(cb);}FT_CHECK(cb==NULL);event(2);return NULL;}
s32 __wrap_CdReset(s32 mode) {
    if(!active) {return __real_CdReset(mode);}
    FT_CHECK(mode==0);event(3);return resets++>=delay;
}
void Cd_control_b_retry(u8 cmd,u8 *param,u8 *result) {
    unsigned k;if(!active) {__real_Cd_control_b_retry(cmd,param,result);return;}
    FT_CHECK(param==NULL && result==ps1ram+0x98A98);event(cmd==1?4:5);FT_CHECK(cmd==1 || cmd==17);
    if(cmd==1) {
        result[0]=want.ram[0x98A98]=status; /* PS1-layout */
        want.ram[0x98AB8]=status; /* caller stores this after the return */
    } else for(k=0;k<8;++k)result[k]=want.ram[0x98A98+k]=(u8)(0x83+k*7);
}
s32 __wrap_CdPosToInt(u8 *p) {
    if(!active) {return __real_CdPosToInt(p);}
    FT_CHECK(p==ps1ram+0x98A9D);event(6);w32(want.ram,0x989D8,pos);return (s32)pos;
}
static long long enqueue(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_ENQ4ID && (u32)a==0x12345678u && b==0 && c==0);event(7);next_request();return 0;
}
static long long pause_hook(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTL_PAUSE && a==0 && b==0 && c==0);event(10);next_request();return 0;
}
void functest_Cd_supervise(void) {
    static const Ps1FnEntry entries[]={{0x9000,handler0},{0x9004,handler1}};
    static const Ps1FnTable table={entries,NULL,2,NULL,0};
    static const u32 positions[]={99,100,101,0xFFFFFFFFu};
    unsigned err,mode,playing,flag,p,d,k,killed=0;fm_save(&saved);fm_pattern();pc_r4_install(&table);
    for(err=0;err<2;++err)for(mode=0;mode<3;++mode)for(playing=0;playing<2;++playing)
    for(flag=0;flag<2;++flag)for(p=0;p<4;++p)for(d=0;d<2;++d) {
        status=playing?0xA1:0x81;pos=positions[p];delay=d?2:0;resets=at=len=0;switched=0;
        ps1ram[0x9896C]=err?0x83:0;ps1ram[0x988D0]=(u8)mode;
        w32(ps1ram,0x989B0,100);w32(ps1ram,0x989B8,0x12345678);w32(ps1ram,0x989C0,flag?0x40000000u:0);
        w32(ps1ram,0x98A84,PS1_A(ps1ram+0x150000));w32(ps1ram,0x150000,0);w32(ps1ram,0x150020,1);
        w32(ps1ram,0x87680,0x9000);w32(ps1ram,0x87684,0x9004);fm_save(&want);
        if(err) {
            want.ram[0x98964]=want.ram[0x988EC]=want.ram[0x9896C]=0;
            w32(want.ram,0x989C8,0);w32(want.ram,0x989C4,0);
            list[len++]=1;list[len++]=2;for(k=0;k<=delay;++k)list[len++]=3;
        }
        if(mode==2) {list[len++]=4;if(playing) {list[len++]=5;list[len++]=6;if(pos>=100)list[len++]=flag?7:10;}}
        list[len++]=(mode==2 && playing && pos>=100)?9:8;
        active=1;ft_gen_hook=enqueue;ft_hook_ldr=pause_hook;Cd_supervise();active=0;ft_gen_hook=NULL;ft_hook_ldr=NULL;
        FT_CHECK(at==len);fm_save(&got);FT_CHECK(fm_equal(&want,&got));
        if(mode==2 && playing && pos==100)++killed; /* strict-greater limit mutant omits the end action */
    }
    FT_CHECK(killed>0);fm_copy(&control,&got);
    {unsigned runs=0;FT_CHECK(fm_far_controls(&want,&got,&control,&runs)==2 && runs==2);}
    FT_CHECK(fm_cmp("Cd_supervise","C",&want,&got)==0);pc_r4_install(NULL);fm_load(&saved);
}
