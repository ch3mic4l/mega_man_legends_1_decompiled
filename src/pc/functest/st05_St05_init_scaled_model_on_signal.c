/* DATA-OK: synthetic model records/vector/callback mutations.
 * Literal st05 .text+D878..D938: signed signal, identity word stores,
 * byte mask6, scale z/y/x 400, ScaleMatrix then attach, tail stores and
 * freshly loaded mode increment. Full call-time/final RAM/scratch images.
 * Callback effects are synthetic controls; entry restore is exact. */
#include "fullmem.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include <stdint.h>
void st05__St05_init_scaled_model_on_signal(StgRec *);
static FmImg saved,base,want,got,images[2],control;
static unsigned rec,ncall,seen,effects;
static void put16(u8*p,unsigned a,u16 v){memcpy(p+a,&v,2);}
static void put32(u8*p,unsigned a,u32 v){memcpy(p+a,&v,4);}
static void change(u8*p,unsigned k){if(effects){p[rec+8]^=k?0x91:0xE3;p[rec+9]^=0x67;put32(p,rec+0x20,0xFEED1234);put16(p,0x137FB0,0x9876);}}
static void plan(unsigned k){fm_copy(&images[ncall++],&want);change(want.ram,k);}
static void observe(unsigned k){FT_CHECK(seen==k&&seen<ncall);if(seen>=ncall)return;fm_save(&got);FT_CHECK(fm_equal(&got,&images[seen++]));change(ps1ram,k);}
static MATRIX* scale(MATRIX*m,VECTOR*v){FT_CHECK((u8*)m==ps1ram+rec+0x18&&(u8*)v==ps1ram+0x137FA0);observe(0);return m;}
static long long generic(int k,long long a,long long b,long long c){FT_CHECK(k==FTG_F9C4&&(u8*)(intptr_t)a==ps1ram+rec&&b==0&&c==0);observe(1);return 0;}
static void model(void){u8*p=want.ram;unsigned i;ncall=0;if(!p[rec+0xF])return;for(i=0x18;i<=0x34;i+=4)put32(p,rec+i,(i==0x18||i==0x20||i==0x28)?0x1000:0);p[rec]|=6;put32(p,0x137FA8,0x400);put32(p,0x137FA4,0x400);put32(p,0x137FA0,0x400);plan(0);plan(1);put16(p,0x137FB0,0);put32(p,rec+0x40,0x808080);p[rec+0xE]=0x10;p[rec+0xF]=0;p[rec+9]=0;p[rec+8]++;}
void functest_st05_St05_init_scaled_model_on_signal(void){unsigned signal,mode,controls=0,count=0;fm_save(&saved);fm_pattern();fm_save(&base);ft_hook_ScaleMatrix=scale;ft_gen_hook=generic;
 for(effects=0;effects<2;effects++)for(signal=0;signal<256;signal++)for(mode=0;mode<4;mode++){fm_load(&base);rec=0x140000+(count&1)*0x10004;ps1ram[rec+0xF]=signal;ps1ram[rec+8]=mode==3?255:mode;fm_save(&want);model();seen=0;st05__St05_init_scaled_model_on_signal((StgRec*)(ps1ram+rec));fm_save(&got);FT_CHECK(fm_cmp("scaled model","C",&want,&got)==0);FT_CHECK(seen==ncall);count++;}
 fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2&&controls==2);ft_hook_ScaleMatrix=NULL;ft_gen_hook=NULL;fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));}
