/* DATA-OK: synthetic records and byte patterns only.
 * Literal st02 expected .text+7C4..910: ten descending byte clears
 * (offset48 down to0), sixteen literal word stores, then a freshly
 * loaded byte+8 increment. Includes records whose byte+8 aliases a
 * table word; complete RAM/scratch comparison and exact entry restore.
 * The two stray-store controls are synthetic, separate from the real
 * production constant mutant retained in the task evidence. */
#include "fullmem.h"
#include "ovl/stgrec.h"
void st02__Stg_glow_init(StgRec *);
static FmImg saved,base,want,got,control;
static void put32(u8*p,unsigned a,u32 v){memcpy(p+a,&v,4);}
void functest_st02_Stg_glow_init(void){
 static const u32 words[]={0x00500201,0x20204028,0x001E0101,0x28283808,0xFFEC0101,0x10101004,0xFFE20201,0x38383808,0xFFCE0101,0x4040400A,0xFF9C0201,0x20203012,0xFF7E0101,0x1010101A,0xFF6A0201,0x28282824};
 static const unsigned records[]={0x140000,0x150004,0x10A620,0x10A65C};
 unsigned r,mode,seed,i,rec,controls=0;int off;
 fm_save(&saved);fm_pattern();fm_save(&base);
 for(seed=0;seed<2;seed++)for(r=0;r<4;r++)for(mode=0;mode<256;mode++){
  fm_load(&base);rec=records[r];for(i=0;i<0x50;i++)ps1ram[0x10A628+i]^=seed?0xFF:0;ps1ram[rec+8]=mode;fm_save(&want);
  for(off=0x48;off>=0;off-=8)want.ram[0x10A628+off]=0;
  for(i=0;i<16;i++)put32(want.ram,0x10A628+i*4,words[i]);
  want.ram[rec+8]++;
  st02__Stg_glow_init((StgRec*)(ps1ram+rec));fm_save(&got);FT_CHECK(fm_cmp("glow init","C",&want,&got)==0);
 }
 fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2&&controls==2);fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
