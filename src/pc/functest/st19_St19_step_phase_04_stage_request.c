/* DATA-OK: invented actor/player words, scratch index and callbacks.
 * Literal st19 expected .text+F70..10E0: word-phase switch; two fresh
 * free arguments; signed player halfword, word shift; signed table half;
 * random/sound branch; post-call phase reload; saved z half plus24/word.
 * Whole-memory call snapshots and exact entry restoration. */
#include "fullmem.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include <stdint.h>
void st19__St19_step_phase_04_stage_request(StgHdlRec *);
static FmImg saved,base,want,got,images[5],control;
static unsigned rec,ncall,seen,effects,kinds[5],rnd;
static long long aa[5],bb[5],cc[5];
static u16 get16(const u8*p,unsigned a){u16 v;memcpy(&v,p+a,2);return v;}
static u32 get32(const u8*p,unsigned a){u32 v;memcpy(&v,p+a,4);return v;}
static void put16(u8*p,unsigned a,u16 v){memcpy(p+a,&v,2);}
static void put32(u8*p,unsigned a,u32 v){memcpy(p+a,&v,4);}
static void change(u8*p,u8*s,unsigned k){if(effects){if(k==999){put32(p,rec+0x30,(PS1_KSEG0_BASE | 0x172000u));put16(p,0xB55E8,0x8001);}else{put32(p,rec+0x10,get32(p,rec+0x10)^0x53);put16(p,0xB55EC,get16(p,0xB55EC)^0xC731);}s[2]^=3;}} /* PS1-layout: literal assembly RAM/scratch offsets. */
static void plan(unsigned k,long long a,long long b,long long c){unsigned n=ncall++;FT_CHECK(n<5);kinds[n]=k;aa[n]=a;bb[n]=b;cc[n]=c;fm_copy(&images[n],&want);change(want.ram,want.scr,k);}
static void observe(unsigned k,long long a,long long b,long long c){unsigned n=seen++;FT_CHECK(n<ncall);if(n>=ncall)return;FT_CHECK(kinds[n]==k&&aa[n]==a&&bb[n]==b&&cc[n]==c);fm_save(&got);FT_CHECK(fm_equal(&got,&images[n]));change(ps1ram,g_scratch,k);}
static long long generic(int k,long long a,long long b,long long c){observe(k,a,b,c);return k==FTG_RAND?rnd:0;}
static void free_rec(u8*p){observe(999,PS1_A(p),0,0);}
static void model(void){u8*p=want.ram;u32 phase=get32(p,rec+0x10);unsigned idx;ncall=0;
 switch(phase){case 0:plan(999,get32(p,rec+0x2C),0,0);plan(999,get32(p,rec+0x30),0,0);put16(p,0xB55EC,0xF2FE);p[0xB55F8]=1;put32(p,0xB55E0,(u32)get16(p,0xB55E8)<<16);plan(FTG_ST19_1B1C,2,0,0);break;case 0x50:p[0xB55F8]=0x30;break;case 0x55:plan(FTG_17C30,14,0,0);break;} /* PS1-layout: literal assembly RAM/scratch offsets. */
 idx=get16(want.scr,2)&3;put32(p,0xBC7D4,(u32)(s32)(s16)get16(p,0x118E88+idx*2)<<17);
 if((s32)get32(p,rec+0x10)>0x50){plan(FTG_RAND,0,0,0);if(!(rnd&7))plan(FTG_A008,0xA1,0,0);}
 if((s32)get32(p,rec+0x10)<100){u32 z=get16(p,0xB55EC)+24;put16(p,0xB55EC,(u16)z);put32(p,0xB55E0,z<<16);}
}
void functest_st19_St19_step_phase_04_stage_request(void){static const s32 phases[]={-1,0,1,0x4F,0x50,0x51,0x54,0x55,0x56,99,100,0x7FFFFFFF};static const u16 zs[]={0,0x7FFF,0x8000,0xFFFF};unsigned ph,z,idx,count=0,controls=0;fm_save(&saved);fm_pattern();fm_save(&base);ft_gen_hook=generic;ft_hook_Pool_defer_class20_free=free_rec;
 for(effects=0;effects<2;effects++)for(ph=0;ph<12;ph++)for(z=0;z<4;z++)for(idx=0;idx<4;idx++)for(rnd=0;rnd<9;rnd+=4){fm_load(&base);rec=0x140000+(count&1)*0x10004;put32(ps1ram,rec+0x10,(u32)phases[ph]);put32(ps1ram,rec+0x2C,(PS1_KSEG0_BASE | 0x170000u));put32(ps1ram,rec+0x30,(PS1_KSEG0_BASE | 0x171000u));put16(ps1ram,0xB55EC,zs[z]);put16(ps1ram,0xB55E8,zs[(z+1)&3]);put16(g_scratch,2,0xFFFC|idx);put16(ps1ram,0x118E88,0x8000);put16(ps1ram,0x118E8A,0xFFFF);put16(ps1ram,0x118E8C,1);put16(ps1ram,0x118E8E,0x7FFF);fm_save(&want);model();seen=0;st19__St19_step_phase_04_stage_request((StgHdlRec*)(ps1ram+rec));fm_save(&got);FT_CHECK(fm_cmp("stage request","C",&want,&got)==0);FT_CHECK(seen==ncall);count++;}
 fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2&&controls==2);ft_gen_hook=NULL;ft_hook_Pool_defer_class20_free=NULL;fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));}
