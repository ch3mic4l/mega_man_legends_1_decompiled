/* DATA-OK: synthetic handler table and patterned record, no game data.
 * Asm: lbu f09 selects a handler; lb f0D AFTER that call controls animation;
 * the final helper always receives the original record + 0x4E0. The
 * dispatcher itself stores nothing. Doubles compare the entire record. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "r4.h"
#include "objhdr.h"
#include <stdint.h>
#include <string.h>
void st17__St17_timed_paired_script_actor_update(ObjHdr *);
#define REC 0x140000u
#define TAB 0x11b648u
#define WIN 0x600u
static u8 expected[WIN];
static unsigned phase, wanted, next_d;
static void handler(StgRec *r, unsigned tag) {
    FT_CHECK((u8 *)r==ps1ram+REC && phase==0 && tag==wanted);
    FT_CHECK(memcmp(ps1ram+REC,expected,WIN)==0);
    ps1ram[REC+0xD]=expected[0xD]=(u8)next_d;
    ps1ram[REC+9]=expected[9]^=0x5a;
    phase=1;
}
static void h0(StgRec *r) { handler(r,0); }
static void h1(StgRec *r) { handler(r,1); }
static void h2(StgRec *r) { handler(r,2); }
static long long call(int kind,long long a,long long b,long long c) {
    FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC && c==0);
    FT_CHECK(memcmp(ps1ram+REC,expected,WIN)==0);
    if(kind==FTG_2488) {
        FT_CHECK(phase==1 && next_d==0 && b==0);
        ps1ram[REC+0xD]=expected[0xD]=0x75;
        phase=2;
    } else {
        FT_CHECK(kind==FTG_ST17_7AEC && phase==(next_d==0?2u:1u));
        FT_CHECK((u8 *)(intptr_t)b==ps1ram+REC+0x4e0);
        ps1ram[REC+0x4e0]=expected[0x4e0]^=0x31;
        phase=3;
    }
    return 0;
}
void functest_st17_St17_timed_paired_script_actor_update(void) {
    static const Ps1FnEntry entries[]={{0x10000,(void (*)(void))h0},{0x10004,(void (*)(void))h1},{0x10008,(void (*)(void))h2}};
    static const char *const names[]={"h0","h1","h2"};
    static const Ps1FnTable table={entries,names,3,NULL,0};
    static const u8 d[]={0,1,127,128,255};
    u8 saved[WIN],savedtab[1024],expectedtab[1024];
    FtGenHook *oldhook=ft_gen_hook;
    unsigned index,j,k,i,divisor,cases=0;
    memcpy(saved,ps1ram+REC,WIN);memcpy(savedtab,ps1ram+TAB,sizeof savedtab);
    pc_r4_install(&table);ft_gen_hook=call;
    /* The six base-three digits distinguish every pair of byte indices.
     * A single repeating three-handler layout would miss index +/-3. */
    for(divisor=1;divisor<=243;divisor*=3) {
        for(index=0;index<256;index++) {
            u32 addr=0x10000+4*((index/divisor)%3);
            memcpy(expectedtab+4*index,&addr,4);
        }
        memcpy(ps1ram+TAB,expectedtab,sizeof expectedtab);
        for(index=0;index<256;index++) for(j=0;j<5;j++) for(k=0;k<5;k++) {
            for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+index+j+k);
            expected[9]=(u8)index;expected[0xD]=d[j];
            memcpy(ps1ram+REC,expected,WIN);
            wanted=(index/divisor)%3;next_d=d[k];phase=0;
            st17__St17_timed_paired_script_actor_update((ObjHdr *)(ps1ram+REC));
            FT_CHECK(phase==3 && memcmp(ps1ram+REC,expected,WIN)==0);
            FT_CHECK(memcmp(ps1ram+TAB,expectedtab,sizeof expectedtab)==0);cases++;
        }
    }
    /* Full post-handler byte domain: every nonzero bit must skip animation. */
    for(index=0;index<256;index++) {
        u32 addr=0x10000+4*(index%3);memcpy(expectedtab+4*index,&addr,4);
    }
    memcpy(ps1ram+TAB,expectedtab,sizeof expectedtab);
    for(k=0;k<256;k++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+k);
        expected[9]=(u8)k;expected[0xd]=(u8)(k^0xa5);memcpy(ps1ram+REC,expected,WIN);
        wanted=k%3;next_d=k;phase=0;
        st17__St17_timed_paired_script_actor_update((ObjHdr *)(ps1ram+REC));
        FT_CHECK(phase==3 && memcmp(ps1ram+REC,expected,WIN)==0);
        FT_CHECK(memcmp(ps1ram+TAB,expectedtab,sizeof expectedtab)==0);cases++;
    }
    FT_CHECK(cases==38656);
    ft_gen_hook=oldhook;pc_r4_install(NULL);
    memcpy(ps1ram+REC,saved,WIN);memcpy(ps1ram+TAB,savedtab,sizeof savedtab);
}
