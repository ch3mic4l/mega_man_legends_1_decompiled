/* DATA-OK: synthetic camera/player RAM. Store list from 80038648..80038890,
 * including the inclusive clear through camera+E0, signed position extension,
 * all 16 descending loop stores and defaults. The real range clear, ring enqueue
 * and distance reset run; only aim is intercepted with its four-argument type.
 * Call-time and final whole-memory images, far stores and a short-loop mutant. */
#include "fullmem.h"
#include "ps1ptr.h"
#include "wraps.h"
void Camera_scene_reset(void);
static FmImg saved,want,got,control;
static unsigned calls;
static void w32(u8 *p,u32 a,u32 v) {memcpy(p+a,&v,4);}
static void w16(u8 *p,u32 a,u16 v) {memcpy(p+a,&v,2);}
static void init_model(const s16 *pos) {
    static const unsigned rate[]={0x3C,0x24,0xC},range[]={0x44,0x2C,0x14},vec[]={0x88,0x68,0x48,0x98};
    static const u32 tune[]={0x200,0x30,0x200,0x300,10,20,3,60,1,1,1200};
    unsigned k,j;memset(want.ram+0xA3958,0,0xE4);want.ram[0xA3958]=1;
    for(k=0;k<3;++k) {w32(want.ram,0xA3958+rate[k],512);w32(want.ram,0xA3958+range[k],48);}
    w32(want.ram,0xA39B4,150);
    for(k=0;k<4;++k)for(j=0;j<3;++j)w32(want.ram,0xA3958+vec[k]+j*4,(u32)(s32)pos[j]);
    want.ram[0xA395C]=1;want.ram[0xA3962]=255;
    for(k=0;k<0x34;k+=4) {if(k!=0x1C)w32(want.ram,0x98668+k,0);}
    w32(want.ram,0x97D28,0);
    memset(want.ram+0x9A55C,0,64);
    for(k=0;k<11;++k)w32(want.ram,0x97D2C+k*4,tune[k]);
}
static void aim(s32 *p,s32 a,s32 b,s32 c) {
    FT_CHECK(calls++==0 && (u8 *)p==ps1ram+0xA39A0 && a==512 && b==0 && c==48);
    fm_save(&got);FT_CHECK(fm_equal(&want,&got));
    /* Callee effect is preserved through the subsequent ring/reset calls. */
    w32(ps1ram,0xA39A0,0x87654321);w32(want.ram,0xA39A0,0x87654321);
}
void functest_Camera_scene_reset(void) {
    static const s16 positions[][3]={{0,0,0},{-32768,32767,-1},{32767,-32768,1},{-513,511,-512}};
    unsigned k,j,killed=0;fm_save(&saved);fm_pattern();
    for(k=0;k<4;++k) {
        for(j=0;j<3;++j)w16(ps1ram,0xB51C4+j*2,(u16)positions[k][j]);
        w32(ps1ram,0x9A55C,0x12345678);fm_save(&want);init_model(positions[k]);
        calls=0;ft_hook_Camera_build_orbit_matrix=aim;Camera_scene_reset();ft_hook_Camera_build_orbit_matrix=NULL;
        w32(want.ram,0x97D6C,0);w32(want.ram,0x97D70,1);w32(want.ram,0x9869C,PS1_A(ps1ram+0x097D58));
        want.ram[0xB55FD]=0;fm_save(&got);FT_CHECK(calls==1 && fm_equal(&want,&got));
        fm_copy(&control,&want);w32(control.ram,0x9A55C,0x12345678);killed+=!fm_equal(&want,&control);
    }
    FT_CHECK(killed==4);fm_copy(&control,&got);
    {unsigned runs=0;FT_CHECK(fm_far_controls(&want,&got,&control,&runs)==2 && runs==2);}
    FT_CHECK(fm_cmp("Camera_scene_reset","C",&want,&got)==0);fm_load(&saved);
}
