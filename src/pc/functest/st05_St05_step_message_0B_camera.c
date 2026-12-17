/* DATA-OK: invented memory, no game data. Oracle: st05 80117DFC..80117FC4.
 * Byte state is loaded after the setup call. States 0/1 reload f09 after
 * their call; state 2 increments its early byte before camera restore.
 * State 3 reloads camera globals and signed table index after busy query.
 * Every call and return checks full RAM/scratch; restore checks entry image.
 * Stack focus compares the three asm-written words and PC's zero residue.
 * Far-store controls are synthetic-only. All 256 states and both busy/flag
 * branches run; callbacks alter reload-sensitive bytes and camera globals. */
#include "fullmem.h"
#include <stdint.h>
#include "wraps.h"
#include "ovl/stgrec.h"
void st05__St05_step_message_0B_camera(StgRec *);
enum { SETUP, BUSY, MESSAGE, CAMERA, RESTORE };
static FmImg saved,start,expected,actual,at_call[4],control;
static unsigned rec,ncall,next,busy_value;
static struct Call { unsigned kind; s32 a,b,c,focus[4]; } calls[4];
static s16 h(const u8 *p,u32 a){s16 v;memcpy(&v,p+a,2);return v;}
static u32 w(const u8 *p,u32 a){u32 v;memcpy(&v,p+a,4);return v;}
static void sw(u8 *p,u32 a,u32 v){memcpy(p+a,&v,4);}
static void change(u8 *p,unsigned kind){
    p[0x1E0004+kind]^=(u8)(0x91+kind); /* PS1-layout: absolute RAM offsets in the asm oracle or invented callback stores. */
    if(kind==SETUP)p[rec+9]^=0xA5;
    if(kind==CAMERA || kind==MESSAGE)p[rec+9]^=0x37;
    if(kind==BUSY){p[rec+9]^=0x6D;p[0x138084]^=0x83;p[0x138034]^=0x55;sw(p,0xA3964,w(p,0xA3964)^0x31529A28u);p[0xB526D]^=0x91;} /* PS1-layout: absolute RAM offsets in the asm oracle or invented callback stores. */
}
static void e(unsigned kind,s32 a,s32 b,s32 c){
    u8 *p=expected.ram;FT_CHECK(ncall<4);calls[ncall]=(struct Call){kind,a,b,c,{0,0,0,0}};
    if(kind==CAMERA){calls[ncall].focus[0]=h(p,rec+0x180);calls[ncall].focus[1]=h(p,rec+0x182)-0x20;calls[ncall].focus[2]=h(p,rec+0x184);}
    fm_copy(&at_call[ncall++],&expected);change(p,kind);
}
static void observe(unsigned kind,s32 a,s32 b,s32 c){
    FT_CHECK(next<ncall);if(next>=ncall)return;
    FT_CHECK(calls[next].kind==kind && calls[next].a==a && calls[next].b==b && calls[next].c==c);
    fm_save(&actual);FT_CHECK(fm_equal(&actual,&at_call[next]));next++;change(ps1ram,kind);
}
static long long generic(int kind,long long a,long long b,long long c){
    (void)c;
    if(kind==FTG_2488){FT_CHECK((u8 *)(intptr_t)a==ps1ram+rec);observe(SETUP,0,0,0);}
    else {FT_CHECK(kind==FTG_53A08);observe(MESSAGE,(s32)a,(s32)b,0);}
    return 0;
}
static u32 busy(void){observe(BUSY,0,0,0);return busy_value;}
static void camera(s32 *p,s32 a,s32 b,s32 c){
    FT_CHECK(next<ncall);if(next<ncall)FT_CHECK(memcmp(p,calls[next].focus,sizeof(calls[next].focus))==0);
    observe(CAMERA,a,b,c);
}
static void restore(void){observe(RESTORE,0,0,0);}
static void model(void){
    u8 *p=expected.ram;unsigned step;ncall=0;e(SETUP,0,0,0);step=p[rec+9];
    switch(step){
    case 0:p[0xC4C49]=0xFF;p[0xC4C48]=1;p[0xB51B0]&=0xFD;e(CAMERA,0x100,0x400,(s32)(w(p,0xA396C)+0x40));p[rec+9]++;break; /* PS1-layout: absolute RAM offsets in the asm oracle or invented callback stores. */
    case 1:e(BUSY,0,0,0);if(busy_value==0){e(MESSAGE,0,0xB,0);p[rec+9]++;}break;
    case 2:if(!(w(p,0x98A58)&0x08000000)){p[rec+9]=(u8)(step+1);e(RESTORE,0,0,0);}break;
    case 3:e(BUSY,0,0,0);if(busy_value==0){p[0xA395A]=p[0x138084];p[0xA395B]=p[0x138034];sw(p,0xA3988,w(p,0xA3964));p[0xB526D]&=0xDF;p[0xB51B0]|=2;p[rec+8]=1;p[rec+14]=(u8)w(p,0x131894+(s8)p[rec+13]*8);p[0xC4C49]=0;p[0xC4C48]=0;}break; /* PS1-layout: absolute RAM offsets in the asm oracle or invented callback stores. */
    }
}
void functest_st05_St05_step_message_0B_camera(void){
    unsigned k,j,controls=0;fm_save(&saved);fm_pattern();fm_save(&start);
    ft_gen_hook=generic;ft_hook_Camera_is_blending=busy;ft_hook_camera_hold=camera;ft_hook_camera_end_restore=restore;
    for(k=0;k<16384;k++){
        fm_load(&start);rec=0x140000+(k&1)*0x10004;busy_value=(k>>8)&1;
        ps1ram[rec+9]=(u8)(k^0xA5);ps1ram[rec+13]=(u8)(k*131+(k>>8)*97);ps1ram[0xB51B0]=(u8)(k*71);
        sw(ps1ram,0x98A58,((k>>9)&1)*0x08000000u);sw(ps1ram,0xA396C,0x10010000+k*37);
        for(j=0;j<256;j++)sw(ps1ram,0x131894+((s32)j-128)*8,k*31+j*71);
        fm_save(&expected);model();next=0;st05__St05_step_message_0B_camera((StgRec *)(ps1ram+rec));
        FT_CHECK(next==ncall);fm_save(&actual);FT_CHECK(fm_cmp("st05 message","C",&expected,&actual)==0);
    }
    fm_copy(&control,&actual);FT_CHECK(fm_far_controls(&expected,&actual,&control,&controls)==2 && controls==2);
    ft_gen_hook=NULL;ft_hook_Camera_is_blending=NULL;ft_hook_camera_hold=NULL;ft_hook_camera_end_restore=NULL;
    fm_load(&saved);fm_save(&actual);FT_CHECK(fm_equal(&saved,&actual));
}
