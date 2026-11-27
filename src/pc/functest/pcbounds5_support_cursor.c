/* DATA-OK: invented bytes. SUPPORT expected .text 13FC..1660 literal
 * LH/LHU/LB/LBU/SB/SH/SW model, call ordering and callback reloads.
 * Full call-time/final RAM/scratch, exact entry and hook restore.
 * Far-store controls below are synthetic, separate from real mutants. */
#include "fullmem.h"
#include "wraps.h"
void __real_support__Support_roll_change_weapon_cursor(void);
static FmImg saved,initial,want,got,at[16],control;
static unsigned mut,seed,seen,nc;static int kk[16];static long long aa[16],bb[16],cc[16];
enum{FLAG=900};
static u32 rw(const u8*p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;} /* PS1-layout */
static u32 rh(const u8*p){return p[0]|(u32)p[1]<<8;} /* PS1-layout */
static void sw(u8*p,u32 v){p[0]=v;p[1]=v>>8;p[2]=v>>16;p[3]=v>>24;} /* PS1-layout */
static void sh(u8*p,u32 v){p[0]=v;p[1]=v>>8;} /* PS1-layout */
static void effect(u8*p,int k){
 if(!mut)return;
 sw(p+0x1DC268 /* PS1-layout */,seed%13);sh(p+0x1DC29A /* PS1-layout */,(seed%3)-1);sh(p+0xC0C2A /* PS1-layout */,(seed&2)?0x5008:0); /* PS1-layout: post-call reloads. */
 p[0xB55FE] /* PS1-layout */=(u8)(seed%4==0?0:seed%4==1?1:seed%4==2?127:128);p[0xB5322] /* PS1-layout */=(u8)(seed*43+k); /* PS1-layout */
}
static s32 call(int k,long long a,long long b,long long c){
 unsigned i=nc++;FT_CHECK(i<16);kk[i]=k;aa[i]=a;bb[i]=b;cc[i]=c;fm_copy(&at[i],&want);effect(want.ram,k);return k==FLAG?(seed&1?0x10000:0):0;
}
static long long hook(int k,long long a,long long b,long long c){
 unsigned i=seen++;FT_CHECK(i<nc);if(i>=nc)return 0;
 FT_CHECK(k==kk[i] && a==aa[i] && b==bb[i] && c==cc[i]);fm_save(&got);FT_CHECK(fm_equal(&at[i],&got));effect(ps1ram,k);return k==FLAG?(seed&1?0x10000:0):0;
}
static s32 flag(u32 n){return hook(FLAG,n,0,0);}
static void model(void){
 u8*p=want.ram;u32 pos;int d;
 if((s16)rh(p+0x1DC212 /* PS1-layout */))return; /* PS1-layout */
 if(rh(p+0xC0C26 /* PS1-layout */)&0x10)sh(p+0x1DC29A /* PS1-layout */,0xFFFF);
 if(rh(p+0xC0C26 /* PS1-layout */)&0x40)sh(p+0x1DC29A /* PS1-layout */,1); /* PS1-layout */
 pos=rw(p+0x1DC268 /* PS1-layout */)+(s16)rh(p+0x1DC29A /* PS1-layout */);if((s32)pos>=13)pos=0;if((s32)pos<0)pos=12;sw(p+0x1DC268 /* PS1-layout */,pos); /* PS1-layout */
 if(call(FLAG,rh(p+0x1DC0C8 /* PS1-layout */+pos*2)+0x4C0,0,0)==0){sh(p+0x1DC212 /* PS1-layout */,(u32)(s16)rh(p+0x1DC29A /* PS1-layout */)*16);return;} /* PS1-layout */
 d=(s16)rh(p+0x1DC29A /* PS1-layout */);if(d){
  sh(p+0x1DC212 /* PS1-layout */,(u32)d*16);sh(p+0x1DC29A /* PS1-layout */,0);call(FTG_53AA4,0,0,0); /* PS1-layout */
  call(FTG_5382C,0,PS1_A(ps1ram+0x1E4000),p[0x1DC088+rw(p+0x1DC268 /* PS1-layout */)*2] /* PS1-layout */); /* PS1-layout */
  sh(p+0x1DC294 /* PS1-layout */,0);sh(p+0x1DC292 /* PS1-layout */,0);sh(p+0x1DC290 /* PS1-layout */,0); /* PS1-layout */
 }
 if(rh(p+0xC0C2A /* PS1-layout */)&0x1000){sh(p+0x1DC298 /* PS1-layout */,2);call(FTG_53AA4,0,0,0);} /* PS1-layout */
 if(rh(p+0xC0C2A /* PS1-layout */)&0x4008){
  call(FTG_53AA4,0,0,0);call(FTG_5382C,0,PS1_A(ps1ram+0x1E4000),0x65);call(FTG_A008,0x88,0,0);
  sh(p+0x1DC29C /* PS1-layout */,8);pos=rw(p+0x1DC268 /* PS1-layout */);sh(p+0x1DC298 /* PS1-layout */,1);p[0xB5322] /* PS1-layout */=(u8)rh(p+0x1DC0C8 /* PS1-layout */+pos*2);call(FTG_37594,0,0,0); /* PS1-layout */
  if((s8)p[0xB55FE] /* PS1-layout */>0){call(FTG_EE90,8,0x80,0);p[0xB5320] /* PS1-layout */=p[0xB5322] /* PS1-layout */;p[0xB55FF] /* PS1-layout */=(s8)p[0xB5320] /* PS1-layout */>0;call(FTG_1F5E4,0,0,0);} /* PS1-layout */
 }
}
void functest_support_Support_roll_change_weapon_cursor(void){
 static const int positions[]={-1,0,12,13};static const u16 edges[]={0,0x1000,0x4008,0x5008};
 unsigned a,b,c,cases=0,controls=0;FtGenHook*old=ft_gen_hook;FtFlagQuery*oldf=ft_hook_Sce_flag_test;
 fm_save(&saved);fm_pattern();fm_save(&initial);ft_gen_hook=hook;ft_hook_Sce_flag_test=flag;
 for(mut=0;mut<2;mut++)for(seed=0;seed<12;seed++)for(a=0;a<4;a++)for(b=0;b<4;b++)for(c=0;c<4;c++){
  fm_load(&initial);sh(ps1ram+0x1DC212,seed>=9?seed:0);sh(ps1ram+0x1DC29A,(seed%3)-1);sw(ps1ram+0x1DC268,positions[a]); /* PS1-layout */
  sh(ps1ram+0xC0C26,(b&1?0x10:0)|(b&2?0x40:0));sh(ps1ram+0xC0C2A,edges[c]);ps1ram[0xB55FE]=(u8)(seed%4==0?0:seed%4==1?1:seed%4==2?127:128); /* PS1-layout */
  for(unsigned j=0;j<13;j++){sh(ps1ram+0x1DC0C8+j*2,(seed*43+j*37)&255);sh(ps1ram+0x1DC088+j*2,seed*513+j*71);} /* PS1-layout */
  fm_save(&want);nc=seen=0;model();__real_support__Support_roll_change_weapon_cursor();FT_CHECK(seen==nc);fm_save(&got);FT_CHECK(fm_cmp("support cursor","C",&want,&got)==0);cases++;
 }
 FT_CHECK(cases==1536);fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2 && controls==2);
 ft_gen_hook=old;ft_hook_Sce_flag_test=oldf;FT_CHECK(ft_gen_hook==old && ft_hook_Sce_flag_test==oldf);fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
