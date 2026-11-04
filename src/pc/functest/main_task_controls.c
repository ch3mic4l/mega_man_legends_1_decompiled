/* DATA-OK: synthetic RAM. Models of 800123FC..80012420,
 * 800133D8..80013414 and 80013578..800135D8: one wrapping word increment;
 * three clears before task replacement; byte XOR before ordered stage stores.
 * Task replacement is intercepted with its real callback type. All RAM and
 * scratchpad are checked, including aliases of the task byte with each output. */
#include "fullmem.h"
#include "taskrec.h"
s32 func_800123FC(void);
void func_800133D8(TaskStateRec *);
void func_80013578(u8 *);
void func_80013420(void);
void func_800155A4(void);
void __real_func_80012F78(void (*)(void));
static FmImg saved,want,got,control;
static int active,calls;
static void (*entry)(void);
static void w32(u8 *p,u32 a,u32 v) {memcpy(p+a,&v,4);}
static void check(void) {fm_save(&got);FT_CHECK(fm_equal(&want,&got));}
static void finish(const char *name) {
    unsigned runs=0;fm_copy(&control,&got);
    FT_CHECK(fm_far_controls(&want,&got,&control,&runs)==2 && runs==2);
    FT_CHECK(fm_cmp(name,"C",&want,&got)==0);fm_load(&saved);
}
void func_80012F78(void (*fn)(void)) {
    if(!active) {__real_func_80012F78(fn);return;}
    FT_CHECK(calls++==0 && fn==entry);check();
}
void functest_func_800123FC(void) {
    static const u32 input[]={0,1,0x7FFFFFFE,0x7FFFFFFF,2147483648u,0xFFFFFFFE,0xFFFFFFFF};
    unsigned k,killed=0;fm_save(&saved);fm_pattern();
    for(k=0;k<sizeof(input)/sizeof(*input);++k) {
        u32 v=input[k],out=v+1;w32(ps1ram,0x98888,v);fm_save(&want);w32(want.ram,0x98888,out);
        FT_CHECK((u32)func_800123FC()==out);check();
        /* Return-old-value mutant: differs even if the store is correct. */
        killed+=(v!=out);
    }
    FT_CHECK(killed==7);finish("func_800123FC");
}
void functest_func_800133D8(void) {
    unsigned k,killed=0;fm_save(&saved);fm_pattern();entry=func_80013420;
    for(k=0;k<4;++k) {
        w32(ps1ram,0x98AA8,0x12340000+k);w32(ps1ram,0x98AAC,0xABCDEF01+k);w32(ps1ram,0x98AB0,0x98765432+k);
        fm_save(&want);memset(want.ram+0x98AA8,0,12);calls=0;active=1;
        func_800133D8(k?(TaskStateRec *)(ps1ram+0x98AA8):NULL);active=0; /* PS1-layout */
        FT_CHECK(calls==1);check();
        fm_copy(&control,&want);control.ram[0x98AB0]=1;killed+=!fm_equal(&want,&control); /* omitted third clear */
    }
    FT_CHECK(killed==4);finish("func_800133D8");
}
void functest_func_80013578(void) {
    static const u32 addr[]={0x150003,0xC1B60,0xC1B61,0xC1B92};
    unsigned a,v,killed=0;fm_save(&saved);fm_pattern();entry=func_800155A4;
    for(a=0;a<4;++a)for(v=0;v<256;++v) {
        u8 toggled=(u8)(v^1);ps1ram[addr[a]]=(u8)v;fm_save(&want);
        want.ram[addr[a]]=toggled;want.ram[0xC1B60]=toggled?1:7;want.ram[0xC1B61]=0;want.ram[0xC1B92]=0x80;
        calls=0;active=1;func_80013578(ps1ram+addr[a]-3);active=0;
        FT_CHECK(calls==1);check();
        /* Test-before-XOR mutant chooses the wrong stage for 0 and 1. */
        killed+=((v?1:7)!=(toggled?1:7));
    }
    FT_CHECK(killed==8);finish("func_80013578");
}
