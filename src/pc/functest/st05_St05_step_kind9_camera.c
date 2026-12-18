/* DATA-OK: synthetic records and callback mutations only.
 * Literal expected st05 .text+45BC..4794: byte state switch, signed
 * focus halfwords, flag bit 08000000, busy calls and player bit masks.
 * Fourth focus word is PS1 stack residue: PC PS1_RESIDUE defines zero.
 * Each call checks the complete pre-call RAM/scratch image and mutates
 * fresh state/player bytes. Full entry restoration is asserted. */
#include "fullmem.h"
#include "wraps.h"
#include "ovl/stgrec.h"
void st05__St05_step_kind9_camera(StgRec *);
static FmImg saved,base,want,got,callimage[2],control;
static unsigned rec,ncall,seen,kinds[2],effects,busy_result;
static s32 focus_want[4],yaw_want,pitch_want;
static u16 get16(const u8*p,unsigned a){u16 v;memcpy(&v,p+a,2);return v;}
static u32 get32(const u8*p,unsigned a){u32 v;memcpy(&v,p+a,4);return v;}
static void put16(u8*p,unsigned a,u16 v){memcpy(p+a,&v,2);}
static void put32(u8*p,unsigned a,u32 v){memcpy(p+a,&v,4);}
static void change(u8*p){if(effects){p[rec+0xA]^=0xF3;p[rec+0xF]^=0xB5;p[0xB51B0]^=0xC6;p[0xB526D]^=0x71;}} /* PS1-layout: literal assembly RAM/scratch offsets. */
static void plan(unsigned k){FT_CHECK(ncall<2);kinds[ncall]=k;fm_copy(&callimage[ncall++],&want);change(want.ram);}
static void observe(unsigned k){FT_CHECK(seen<ncall);if(seen>=ncall)return;FT_CHECK(kinds[seen]==k);fm_save(&got);FT_CHECK(fm_equal(&got,&callimage[seen++]));change(ps1ram);}
static u32 busy(void){observe(1);return busy_result;}
static void hold(s32*p,s32 d,s32 y,s32 t){FT_CHECK(d==0x100&&y==yaw_want&&t==pitch_want);FT_CHECK(memcmp(p,focus_want,16)==0);observe(2);}
static void end(void){observe(3);}
static long long generic(int k,long long a,long long b,long long c){FT_CHECK(k==FTG_53A08&&a==0&&c==0);observe((unsigned)b+10);return 0;}
static void model(void){u8*p=want.ram;unsigned state=p[rec+0xA],q,i;ncall=0;
 switch(state){
 case 0:p[0xC4C49]=255;p[0xC4C48]=1;p[0xB51B0]&=0xFD;q=rec;yaw_want=0xC00;pitch_want=(s32)get32(p,0xA396C);for(i=0;i<3;i++)focus_want[i]=(s16)get16(p,q+0x180+i*2);focus_want[1]+=16;focus_want[3]=0;plan(2);p[rec+0xF]=0;p[rec+0xA]++;break; /* PS1-layout: literal assembly RAM/scratch offsets. */
 case 1:case 3:plan(1);if(!busy_result){plan(state==1?11:21);p[rec+0xA]++;}break;
 case 2:if(!(get32(p,0x98A58)&0x08000000)){p[rec+0xF]=0;p[rec+0xA]++;q=get32(p,0x13808C)&0x1FFFFF;for(i=0;i<3;i++)focus_want[i]=(s16)get16(p,q+0x180+i*2);focus_want[3]=0;yaw_want=0x400;pitch_want=0x100;plan(2);}break;
 case 4:if(!(get32(p,0x98A58)&0x08000000)){p[rec+0xA]++;plan(3);}break;
 case 5:plan(1);if(!busy_result){p[0xB526D]&=0xDF;p[0xB51B0]|=2;p[rec+9]=0;p[0xC4C49]=0;p[0xC4C48]=0;}break; /* PS1-layout: literal assembly RAM/scratch offsets. */
 }
}
void functest_st05_St05_step_kind9_camera(void){unsigned state,flag,count=0,controls=0;fm_save(&saved);fm_pattern();fm_save(&base);ft_hook_Camera_is_blending=busy;ft_hook_camera_hold=hold;ft_hook_camera_end_restore=end;ft_gen_hook=generic;
 for(effects=0;effects<2;effects++)for(state=0;state<256;state++)for(flag=0;flag<2;flag++)for(busy_result=0;busy_result<2;busy_result++){
 fm_load(&base);rec=0x140000+(count&1)*0x10004;ps1ram[rec+0xA]=state;put32(ps1ram,0x98A58,flag?0x08000000:0xF7FFFFFF);put32(ps1ram,0x13808C,(PS1_KSEG0_BASE | 0x160000u));put32(ps1ram,0xA396C,0x12345678+count);put16(ps1ram,rec+0x180,0x8000+count);put16(ps1ram,rec+0x182,0x7FFF-count);put16(ps1ram,rec+0x184,0xFFFF-count);fm_save(&want);model();seen=0;st05__St05_step_kind9_camera((StgRec*)(ps1ram+rec));fm_save(&got);FT_CHECK(fm_cmp("kind9 camera","C",&want,&got)==0);FT_CHECK(seen==ncall);count++;}
 fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2&&controls==2);ft_hook_Camera_is_blending=NULL;ft_hook_camera_hold=NULL;ft_hook_camera_end_restore=NULL;ft_gen_hook=NULL;fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));}
