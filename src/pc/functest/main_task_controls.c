/* DATA-OK: synthetic RAM. Models of 800133D8..80013414 and
 * 80013578..800135D8: three clears before task replacement; byte XOR before
 * ordered stage stores.
 * Task replacement is intercepted with its real callback type. All RAM and
 * scratchpad are checked, including aliases of the task byte with each output. */
#include "fullmem.h"
#include "taskrec.h"
void Boot_start_title_task(TaskStateRec *);
void Title_toggle_stage(u8 *);
void Title_run_task(void);
void Game_run_main_task(void);
void __real_Thread_request_reopen(void (*)(void));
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
void Thread_request_reopen(void (*fn)(void)) {
    if(!active) {__real_Thread_request_reopen(fn);return;}
    FT_CHECK(calls++==0 && fn==entry);check();
}
void functest_Boot_start_title_task(void) {
    unsigned k,killed=0;fm_save(&saved);fm_pattern();entry=Title_run_task;
    for(k=0;k<4;++k) {
        w32(ps1ram,0x98AA8,0x12340000+k);w32(ps1ram,0x98AAC,0xABCDEF01+k);w32(ps1ram,0x98AB0,0x98765432+k);
        fm_save(&want);memset(want.ram+0x98AA8,0,12);calls=0;active=1;
        Boot_start_title_task(k?(TaskStateRec *)(ps1ram+0x98AA8):NULL);active=0; /* PS1-layout */
        FT_CHECK(calls==1);check();
        fm_copy(&control,&want);control.ram[0x98AB0]=1;killed+=!fm_equal(&want,&control); /* omitted third clear */
    }
    FT_CHECK(killed==4);finish("Boot_start_title_task");
}
void functest_Title_toggle_stage(void) {
    static const u32 addr[]={0x150003,0xC1B60,0xC1B61,0xC1B92};
    unsigned a,v,killed=0;fm_save(&saved);fm_pattern();entry=Game_run_main_task;
    for(a=0;a<4;++a)for(v=0;v<256;++v) {
        u8 toggled=(u8)(v^1);ps1ram[addr[a]]=(u8)v;fm_save(&want);
        want.ram[addr[a]]=toggled;want.ram[0xC1B60]=toggled?1:7;want.ram[0xC1B61]=0;want.ram[0xC1B92]=0x80;
        calls=0;active=1;Title_toggle_stage(ps1ram+addr[a]-3);active=0;
        FT_CHECK(calls==1);check();
        /* Test-before-XOR mutant chooses the wrong stage for 0 and 1. */
        killed+=((v?1:7)!=(toggled?1:7));
    }
    FT_CHECK(killed==8);finish("Title_toggle_stage");
}
