/* DATA-OK: invented camera/player words and callback mutations.
 * Assembly oracle: main 800392CC..80039498, expected split game_80037534.s.
 * Signed player halfwords -> camera +48/+4C/+50, +4C minus D2; heading
 * +10 = signed player yaw +800. Active blend predecrements frames (wrapping
 * word), clears active only at zero, and computes low-word products then
 * arithmetic >>4. Otherwise pad bit 1 increments the unsigned mode byte,
 * wraps values >=3 to 1, then sets target 4B0/190, frames 10 and active 1.
 * Subtract unsigned shake from aim Y, store byte +8=1, call aim with
 * (+48,+C,+10,+14). Reload POST-call shake and saturating subtract A.
 * Every byte mode/shake, both branches, signed frame/multiply edges,
 * callback arguments/order and complete RAM/scratchpad are checked.
 */
#include "fullmem.h"
#include "wraps.h"
void Camera_step_behind_player(void);
#define CAM 0xA3958u
static FmImg saved, start, expected, before_call, actual;
static unsigned calls, post_shake;
static u32 word(const u8 *p,u32 o){u32 x;memcpy(&x,p+o,4);return x;}
static s16 half(const u8 *p,u32 o){s16 x;memcpy(&x,p+o,2);return x;}
static void ww(u8 *p,u32 o,u32 x){memcpy(p+o,&x,4);}
static void wh(u8 *p,u32 o,u16 x){memcpy(p+o,&x,2);}
static void aim(s32 *v,s32 a,s32 b,s32 c){
 FT_CHECK((u8 *)v==ps1ram+CAM+0x48);
 FT_CHECK((u32)a==word(before_call.ram,CAM+0xC));
 FT_CHECK((u32)b==word(before_call.ram,CAM+0x10));
 FT_CHECK((u32)c==word(before_call.ram,CAM+0x14));
 fm_save(&actual);FT_CHECK(fm_equal(&actual,&before_call));calls++;
 ps1ram[CAM+7]=(u8)post_shake;ww(ps1ram,CAM+0x4C,0x81234567);
}
void functest_Camera_step_behind_player(void){
 static const u32 frames[]={0,1,2,16,17,0xFFFFFFFFu,(1u<<31),0x7FFFFFFFu};
 unsigned k,controls=0;
 fm_save(&saved);fm_pattern();fm_save(&start);ft_hook_Camera_build_orbit_matrix=aim;
 for(k=0;k<2048;k++){
  u8 *p;u32 n,dist,target,mode;
  fm_load(&start);ps1ram[CAM+6]=(u8)(k*73);ps1ram[CAM+7]=(u8)k;
  ww(ps1ram,0x97D4C,(k/256)&1);ww(ps1ram,0x97D50,frames[k/256]);
  ww(ps1ram,0x97D54,0xF8123456u+k*113u);ww(ps1ram,CAM+0xC,0x7FFFFFFFu-k*179u);
  wh(ps1ram,0xC0C2A,(u16)((k/128)&1));
  wh(ps1ram,0xB51C4,(u16)(k*7001));wh(ps1ram,0xB51C6,(u16)(k*7013));
  wh(ps1ram,0xB51C8,(u16)(k*7027));wh(ps1ram,0xB5206,(u16)(k*7039));
  fm_save(&expected);p=expected.ram;
  ww(p,CAM+0x48,(u32)(s32)half(p,0xB51C4));
  ww(p,CAM+0x4C,(u32)((s32)half(p,0xB51C6)-0xD2));
  ww(p,CAM+0x50,(u32)(s32)half(p,0xB51C8));
  ww(p,CAM+0x10,(u32)((s32)half(p,0xB5206)+0x800));
  if(word(p,0x97D4C)){
   n=word(p,0x97D50)-1;ww(p,0x97D50,n);if(!n)ww(p,0x97D4C,0);
   dist=word(p,CAM+0xC);target=word(p,0x97D54);
   ww(p,CAM+0xC,(u32)((s32)(dist*n+target*(16u-n))>>4));
  }else if(half(p,0xC0C2A)&1){
   mode=(u8)(p[CAM+6]+1);if(mode>=3)mode=1;p[CAM+6]=(u8)mode;
   if(mode==1||mode==2){ww(p,0x97D54,mode==1?0x4B0:0x190);ww(p,0x97D50,16);ww(p,0x97D4C,1);}
  }
  ww(p,CAM+0x4C,word(p,CAM+0x4C)-p[CAM+7]);p[CAM+8]=1;
  fm_copy(&before_call,&expected);post_shake=(k*113+17)&255;
  p[CAM+7]=(u8)(post_shake<10?0:post_shake-10);ww(p,CAM+0x4C,0x81234567);
  calls=0;Camera_step_behind_player();FT_CHECK(calls==1);fm_save(&actual);
  FT_CHECK(fm_cmp("Camera_step_behind_player","C",&expected,&actual)==0);
 }
 fm_copy(&before_call,&actual);FT_CHECK(fm_far_controls(&expected,&actual,&before_call,&controls)==2&&controls==2);
 ft_hook_Camera_build_orbit_matrix=NULL;fm_load(&saved);
    fm_save(&actual);
    FT_CHECK(fm_equal(&saved, &actual));
}
