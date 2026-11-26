/* DATA-OK: invented title records, counters and call mutations only.
 * Literal st15 expected .text+888..A4C: byte substate switch, signed
 * fade gate, title flags, 300/1500 equality, pad bit8, final u32 +1.
 * Every call compares full RAM/scratch and can modify sub/state/counter
 * and the fresh text word. Exact entry restore and synthetic far controls. */
#include "fullmem.h"
#include "wraps.h"
#include "ovl/stgrec.h"
void st15__St15_step_timed_epilogue_transitions(StgRec *);
extern FtNone *ft_hook_Moji_format_clear_time;
static FmImg saved,base,want,got,images[3],control;
static unsigned rec,ncall,seen,effects,kinds[3];
static long long aa[3],bb[3],cc[3];
static u32 get32(const u8*p,unsigned a){u32 v;memcpy(&v,p+a,4);return v;}
static void put32(u8*p,unsigned a,u32 v){memcpy(p+a,&v,4);}
static void put16(u8*p,unsigned a,u16 v){memcpy(p+a,&v,2);}
static void change(u8*p,unsigned k){if(effects){p[rec+4]^=0xA3;p[rec+5]^=0xC1;put32(p,rec+0xC,get32(p,rec+0xC)^0xFEDC0123);if(k==999)put32(p,0x8CE90,(PS1_KSEG0_BASE | 0x173210u));}}
static void plan(unsigned k,long long a,long long b,long long c){unsigned n=ncall++;FT_CHECK(n<3);kinds[n]=k;aa[n]=a;bb[n]=b;cc[n]=c;fm_copy(&images[n],&want);change(want.ram,k);}
static void observe(unsigned k,long long a,long long b,long long c){unsigned n=seen++;FT_CHECK(n<ncall);if(n>=ncall)return;FT_CHECK(kinds[n]==k&&aa[n]==a&&bb[n]==b&&cc[n]==c);fm_save(&got);FT_CHECK(fm_equal(&got,&images[n]));change(ps1ram,k);}
static long long generic(int k,long long a,long long b,long long c){observe(k,a,b,c);return 0;}
static void format(void){observe(999,0,0,0);}
static void model(void){u8*p=want.ram;u32 c=get32(p,rec+0xC);unsigned sub=p[rec+5];int clear=p[0x98A72]==0&&p[0x98A73]==0;ncall=0; /* PS1-layout: literal assembly RAM/scratch offsets. */
 switch(sub){
 case 0:if(clear){p[0xBBA90]&=0xFC;p[0xBBAC8]|=3;plan(FTG_EE90,0x56,0x80,0);plan(FTG_17C30,2,0,0);put32(p,rec+0xC,0);p[rec+5]++;}break; /* PS1-layout: literal assembly RAM/scratch offsets. */
 case 1:if(c==300){plan(FTG_17C30,10,0,0);p[rec+5]++;}break;
 case 2:if(clear){p[0xBBAC8]&=0xFC;p[0xBBB00]|=3;plan(FTG_17C30,2,0,0);put32(p,rec+0xC,0);p[rec+5]++;plan(999,0,0,0);plan(FTG_5382C,0,get32(p,0x8CE90),-1);}break; /* PS1-layout: literal assembly RAM/scratch offsets. */
 case 3:if(c==300)p[rec+5]++;break;
 case 4:if(c==1500||(p[0xC0C2A]&8)){plan(FTG_17C30,11,0,0);p[rec+5]++;}break; /* PS1-layout: literal assembly RAM/scratch offsets. */
 case 5:if(clear){p[rec+4]++;plan(FTG_53A30,0,0,0);}break;
 }put32(p,rec+0xC,get32(p,rec+0xC)+1u);
}
void functest_st15_St15_step_timed_epilogue_transitions(void){static const u32 counters[]={0,299,300,301,1499,1500,1501,0xFFFFFFFF};static const u16 gates[]={0,1,0x8000,0xFFFF};unsigned sub,c,g,pad,count=0,controls=0;fm_save(&saved);fm_pattern();fm_save(&base);ft_gen_hook=generic;ft_hook_Moji_format_clear_time=format;
 for(effects=0;effects<2;effects++)for(sub=0;sub<8;sub++)for(c=0;c<8;c++)for(g=0;g<4;g++)for(pad=0;pad<2;pad++){fm_load(&base);rec=0x140000+(count&1)*0x10004;ps1ram[rec+5]=sub==7?255:sub;ps1ram[rec+4]=(u8)count;put32(ps1ram,rec+0xC,counters[c]);put16(ps1ram,0x98A72,gates[g]);put16(ps1ram,0xC0C2A,pad?0xFFF7:8);put32(ps1ram,0x8CE90,(PS1_KSEG0_BASE | 0x170000u));ps1ram[0xBBA90]=(u8)counters[c];ps1ram[0xBBAC8]=(u8)(counters[c]^0xA5);ps1ram[0xBBB00]=(u8)counters[c]; /* PS1-layout: literal title flag bytes from assembly. */fm_save(&want);model();seen=0;st15__St15_step_timed_epilogue_transitions((StgRec*)(ps1ram+rec));fm_save(&got);FT_CHECK(fm_cmp("epilogue","C",&want,&got)==0);FT_CHECK(seen==ncall);count++;}
 fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2&&controls==2);ft_gen_hook=NULL;ft_hook_Moji_format_clear_time=NULL;fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));}
