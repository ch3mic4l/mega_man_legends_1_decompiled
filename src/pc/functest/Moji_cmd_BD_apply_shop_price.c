/* DATA-OK: synthetic prices, menu records, player halfwords and call mutations.
 * Assembly oracle: main 800572C8..80057404, collide_moji_hud.s. Flag 2EE
 * selects quarter-price refund, clear(item|500), rebuild; otherwise negate
 * unsigned halfword price, reload item after payment, apply 23/24/25 effect,
 * then reload item for sound. Item 23 loads UNSIGNED max, adds 10 and stores
 * low halfword to max and life before charging; 25 increments count modulo
 * 256. Every return increments slot word +6C modulo 2^32 and returns 1.
 * Independent byte-offset image and call snapshots cover all item bytes,
 * both flag branches, signed life edges and callee mutation/reloads.
 */
#include "fullmem.h"
#include "wraps.h"
#include "mojislot.h"
s32 Moji_cmd_BD_apply_shop_price(MojiSlot *);
#define ARG 0x120000u
static FmImg saved,start,want,actual,control;
static unsigned event,refund,mutate,case_id;
static u32 word(const u8*p,u32 o){u32 v;memcpy(&v,p+o,4);return v;}
static u16 half(const u8*p,u32 o){u16 v;memcpy(&v,p+o,2);return v;}
static void ww(u8*p,u32 o,u32 v){memcpy(p+o,&v,4);}
static void wh(u8*p,u32 o,u16 v){memcpy(p+o,&v,2);}
static void same(void){fm_save(&actual);FT_CHECK(fm_cmp("Moji_cmd_BD_apply_shop_price","call",&want,&actual)==0);}
static s32 flag(u32 n){FT_CHECK(n==0x2EE);FT_CHECK(event++==0);same();return refund? -1:0;}
static long long hook(int kind,long long a,long long b,long long c){
 u8 *p=want.ram;unsigned item=p[0x98930]; /* PS1-layout: item byte 98930; saved shot counts C1B8C/C1B8D. */
 if(event==1){
  FT_CHECK(kind==FTG_43294);FT_CHECK(a==(refund?(s32)(half(p,0x8FD3C+item*2)>>2):-(s32)half(p,0x8FD3C+item*2)));FT_CHECK(b==0&&c==0);same();
  if(mutate){p[0x98930]=(u8)(case_id*17+0x23);ps1ram[0x98930]=p[0x98930];} /* PS1-layout: item byte 98930; saved shot counts C1B8C/C1B8D. */
  if(!refund){
   item=p[0x98930]; /* PS1-layout: item byte 98930; saved shot counts C1B8C/C1B8D. */
   if(item==0x23){u16 max=(u16)(half(p,0xB5260)+0x10);wh(p,0xB5260,max);wh(p,0xB521E,max);/* real charge(1) leaves the equal signed halfwords unchanged */}
   else if(item==0x24){p[0xC1B8C]=3;p[0xC1B8D]=3;} /* PS1-layout: item byte 98930; saved shot counts C1B8C/C1B8D. */
   else if(item==0x25){p[0xC1B8D]++;p[0xC1B8C]=p[0xC1B8D];} /* PS1-layout: item byte 98930; saved shot counts C1B8C/C1B8D. */
  }
 }else if(event==2){
  FT_CHECK(kind==(refund?FTG_DCD0:FTG_DA8C));FT_CHECK(a==(s32)(item|0x500));FT_CHECK(b==0&&c==0);same();
 }else{FT_CHECK(refund&&event==3&&kind==FTG_61320);FT_CHECK(a==0&&b==0&&c==0);same();}
 /* A callback can change the eventual parse cursor; the final load must see it. */
 ww(p,ARG+0x6C,word(p,ARG+0x6C)+0x101);ww(ps1ram,ARG+0x6C,word(p,ARG+0x6C));
 event++;return 0;
}
void functest_Moji_cmd_BD_apply_shop_price(void){
 static const u16 lives[]={0,1,0x7FEF,0x7FFF,0x8000,0xFFEF,0xFFF0,0xFFFF};
 unsigned k,i,controls=0;
 fm_save(&saved);fm_pattern();fm_save(&start);ft_hook_Sce_flag_test=flag;ft_gen_hook=hook;
 for(k=0;k<8192;k++){
  fm_load(&start);case_id=k;refund=(k/256)&1;mutate=(k/512)&1;
  ps1ram[0x98930]=(u8)k;ps1ram[0xC1B8D]=(u8)(k/32);wh(ps1ram,0xB5260,lives[k/1024]);
  ww(ps1ram,ARG+0x6C,0xFFFFFFFFu-k*0x12345u);
  for(i=0;i<256;i++)wh(ps1ram,0x8FD3C+i*2,(u16)(k*127+i*271));
  fm_save(&want);event=0;FT_CHECK(Moji_cmd_BD_apply_shop_price((MojiSlot*)(ps1ram+ARG))==1);
  FT_CHECK(event==(refund?4u:3u));ww(want.ram,ARG+0x6C,word(want.ram,ARG+0x6C)+1);
  fm_save(&actual);FT_CHECK(fm_cmp("Moji_cmd_BD_apply_shop_price","C",&want,&actual)==0);
 }
 fm_copy(&control,&actual);FT_CHECK(fm_far_controls(&want,&actual,&control,&controls)==2&&controls==2);
 ft_hook_Sce_flag_test=NULL;ft_gen_hook=NULL;fm_load(&saved);
    fm_save(&actual);
    FT_CHECK(fm_equal(&saved, &actual));
}
