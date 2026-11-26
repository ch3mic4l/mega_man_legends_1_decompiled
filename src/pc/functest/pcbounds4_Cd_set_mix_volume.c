/* DATA-OK: invented mix levels and stereo/mono flags.
 * Literal main .text+5D7C..5DF8: test flag bit0, four byte stores,
 * CdMix at base+14. Every argument/full RAM/scratch snapshot checked;
 * full entry restore, including hook's address-recording global. */
#include "fullmem.h"
#include "wraps.h"
void __real_Cd_set_mix_volume(u8);
static FmImg saved,base,want,got,control;
static unsigned seen,effects;
static void change(u8*p,u8*s){if(effects){p[0xAD155]^=0xC7;s[0x147]^=0xB3;}} /* PS1-layout: literal assembly RAM/scratch offsets. */
static void mix(int k,s32 a,s32 b,s32 c,s32 d){FT_CHECK(k==FTS_CDMIX&&ft_sndmix_atv==(PS1_KSEG0_BASE | 0xAD154u));FT_CHECK(a==want.ram[0xAD154]&&b==want.ram[0xAD155]&&c==want.ram[0xAD156]&&d==want.ram[0xAD157]);fm_save(&got);FT_CHECK(fm_equal(&want,&got));change(ps1ram,g_scratch);seen++;}
void functest_Cd_set_mix_volume(void){unsigned v,flag,controls=0;u32 old_atv=ft_sndmix_atv;fm_save(&saved);fm_pattern();fm_save(&base);ft_hook_sndmix=mix;
 for(effects=0;effects<2;effects++)for(v=0;v<256;v++)for(flag=0;flag<4;flag++){fm_load(&base);ps1ram[0xAD142]=flag==3?255:flag;fm_save(&want);want.ram[0xAD154]=want.ram[0xAD156]=v;want.ram[0xAD155]=want.ram[0xAD157]=(ps1ram[0xAD142]&1)?v:0;seen=0;__real_Cd_set_mix_volume((u8)v);change(want.ram,want.scr);fm_save(&got);FT_CHECK(fm_cmp("CD mix","C",&want,&got)==0);FT_CHECK(seen==1);}
 fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2&&controls==2);ft_hook_sndmix=NULL;ft_sndmix_atv=old_atv;fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));}
