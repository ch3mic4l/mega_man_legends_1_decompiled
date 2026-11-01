/* DATA-OK: synthetic RAM, independent store list from 80019DE0..80019F90.
 * Seven sound calls must occur in order with the stores visible at each call.
 * SsStart changes the flag word, proving the final OR reloads it after the call.
 * Both initialization loops include their last record; untouched bytes remain. */
#include "fullmem.h"
#include "ps1ptr.h"
#include "wraps.h"
void func_80019DE0(void);
void __real_SsInit(void);
void __real_SsSetTableSize(void *,s16,s16);
void __real_SsSetTickMode(s32);
void __real_SsSetSerialAttr(s32,s32,s32);
void __real_SpuSetEnv(void *);
void __real_SsStart(void);
static FmImg saved,want,got,control;
static unsigned at;
static int active;
static u32 start_flags;
static void w32(u8 *p,u32 a,u32 v) {memcpy(p+a,&v,4);}
static void w16(u8 *p,u32 a,u16 v) {memcpy(p+a,&v,2);}
static void event(unsigned n) {
    unsigned k;FT_CHECK(at++==n);
    if(n==3) {
        w32(want.ram,0x98938,PS1_A(ps1ram+0x0BE4F8));w16(want.ram,0xAD148,64);w16(want.ram,0xAD14A,100);
        want.ram[0x98840]=4;want.ram[0x98788]=0;w32(want.ram,0x98958,0);
        for(k=0;k<4;k+=2)w16(want.ram,0xAD144+k,127);
        w16(want.ram,0xAD14C,127);w16(want.ram,0xAD14E,127);w16(want.ram,0xAD150,127);w16(want.ram,0xAD152,127);
        want.ram[0xAD158]=15;want.ram[0xAD159]=0;
    }
    if(n==5) {
        want.ram[0xAD15A]=0;w32(want.ram,0xAD160,0);w32(want.ram,0xAD15C,PS1_A(ps1ram+0x0821F8));
        for(k=0;k<5;++k) {w16(want.ram,0xC1CC8+k*8,65535);want.ram[0xC1CCA+k*8]=255;}
        for(k=0;k<4;++k) {want.ram[0x98AFA+k*8]=255;want.ram[0x98AD0+k*8]=255;}
        w32(want.ram,0x98A50,PS1_A(ps1ram+0x0B51B0));
    }
    fm_save(&got);FT_CHECK(fm_equal(&want,&got));
}
void __wrap_SsInit(void) {if(active)event(0);else __real_SsInit();}
void __wrap_SsSetTableSize(void *p,s16 s,s16 t) {
    if(!active) {__real_SsSetTableSize(p,s,t);return;}
    FT_CHECK(p==ps1ram+0xC1010 && s==4 && t==4);event(1);
}
void __wrap_SsSetTickMode(s32 m) {if(active) {FT_CHECK(m==1);event(2);}else __real_SsSetTickMode(m);}
void __wrap_SsSetSerialAttr(s32 n,s32 a,s32 m) {
    if(active) {FT_CHECK(n==0 && a==0 && m==1);event(3);}else __real_SsSetSerialAttr(n,a,m);
}
static void serial(int kind,s32 n,s32 l,s32 r,s32 unused) {
    FT_CHECK(kind==FTS_SERIALVOL && n==0 && l==127 && r==127 && unused==0);event(4);
}
void __wrap_SpuSetEnv(void *p) {
    u32 words[2];if(!active) {__real_SpuSetEnv(p);return;}
    memcpy(words,p,8);FT_CHECK(words[0]==1 && words[1]==0);event(5);
}
void __wrap_SsStart(void) {
    if(!active) {__real_SsStart();return;}event(6);
    w32(ps1ram,0x98958,start_flags);w32(want.ram,0x98958,start_flags);
}
void functest_func_80019DE0(void) {
    static const u32 flags[]={0,0x80,0xFFFFFFFEu};unsigned k,killed=0;
    fm_save(&saved);fm_pattern();
    for(k=0;k<3;++k) {
        at=0;start_flags=flags[k];fm_save(&want);active=1;ft_hook_sndmix=serial;
        func_80019DE0();active=0;ft_hook_sndmix=NULL;
        w32(want.ram,0x98958,start_flags|1);fm_save(&got);FT_CHECK(at==7 && fm_equal(&want,&got));
        fm_copy(&control,&want);w32(control.ram,0x98958,1);killed+=!fm_equal(&want,&control); /* assignment in place of OR */
    }
    FT_CHECK(killed==2);fm_copy(&control,&got);
    {unsigned runs=0;FT_CHECK(fm_far_controls(&want,&got,&control,&runs)==2 && runs==2);}
    FT_CHECK(fm_cmp("func_80019DE0","C",&want,&got)==0);fm_load(&saved);
}
