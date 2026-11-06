/* DATA-OK: synthetic complete records and word tables only. PS1-layout offsets
 * model asm widths, call order, signed table indices and output aliases.
 * Table words are sentinels, never extracted data. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st0d__func_80107EF8(StgRec *, void *);
#define REC 0x140000u
#define WIN 0x500u
#define TABLE 0x10E200u
#define TSIZE 0x500u
static u8 expected[WIN];
static unsigned phase, input_kind, index_value, output, seed;
static u32 height;
static void sh(unsigned o, u16 v) { memcpy(expected+o,&v,2); }
static void sw(unsigned o, u32 v) { memcpy(expected+o,&v,4); }
static u32 table(unsigned addr) { u32 v; memcpy(&v,ps1ram+addr,4); return v; }
static long long hook(int kind,long long a,long long b,long long c) {
    unsigned i; u32 v;
    FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC && c==0 && memcmp(expected,ps1ram+REC,WIN)==0);
    if(phase==0) {
        FT_CHECK(kind==(input_kind ? FTG_F9EC : FTG_F9C4) && (u8 *)(intptr_t)b==ps1ram+REC+3);
        for(i=0;i<WIN;i++) expected[i]^=(u8)(i*17+seed);
        memcpy(ps1ram+REC,expected,WIN);
        sw(0x158,0x02000200); sw(0x15C,0x200); sh(0x15E,0x4210); sw(0x78,0);
    } else {
        FT_CHECK(phase==1 && kind==FTG_8E6C && b==0);
        expected[13]=(u8)index_value; expected[8]=(u8)seed;
        memcpy(ps1ram+REC,expected,WIN);
        sh(0x16,(u16)height); sw(0x20,height<<16); sw(0x10,PS1_KSEG0_BASE+0x10E41C);
        sh(0x6E,0); sh(0xB0,0); sh(0xB2,0); expected[0xAC]=0; expected[0xAD]=0xFF;
        sw(output,table(0x10E428+(s8)expected[13]*4));
        sw(output+4,table(0x10E43C+(s8)expected[13]*4));
        v=table(0x10E47C+(s8)expected[13]*4); sw(output+12,1); sw(output+8,v);
        sw(output+16,table(0x10E468+(s8)expected[13]*4));
        expected[9]=0; expected[8]++;
    }
    phase++; return (s32)height;
}
void functest_st0d_func_80107EF8(void) {
    static const unsigned outputs[]={0x348,0x400,0,4,0x0C};
    static const u32 heights[]={0,0x7FFF,0x8000,0xFFFF,0x12345678,0xFFFFFEDCu};
    static const u8 kinds[]={0,1,0x80,0xFF};
    u8 saved[WIN],saved_table[TSIZE],table_image[TSIZE];
    FtGenHook *old=ft_gen_hook,*oldalt=ft_hook_st06_func_8010C408;
    unsigned i,j,k;
    memcpy(saved,ps1ram+REC,WIN); memcpy(saved_table,ps1ram+TABLE,TSIZE);
    for(i=0;i<TSIZE;i++) table_image[i]=(u8)(i*71+(i>>3)*19);
    memcpy(ps1ram+TABLE,table_image,TSIZE); ft_gen_hook=hook; ft_hook_st06_func_8010C408=hook;
    for(index_value=0;index_value<256;index_value++) for(j=0;j<4;j++) for(k=0;k<5;k++) {
        output=outputs[k]; input_kind=kinds[j]; seed=index_value+j*73+k;
        height=heights[(index_value+j+k)%6]; phase=0;
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*43+seed*13);
        expected[12]=(u8)input_kind; expected[13]=(u8)(index_value^0x55);
        memcpy(ps1ram+REC,expected,WIN); expected[0]|=2;
        st0d__func_80107EF8((StgRec *)(ps1ram+REC),ps1ram+REC+output);
        FT_CHECK(phase==2 && memcmp(expected,ps1ram+REC,WIN)==0 && memcmp(ps1ram+TABLE,table_image,TSIZE)==0);
    }
    ft_gen_hook=old; ft_hook_st06_func_8010C408=oldalt;
    memcpy(ps1ram+REC,saved,WIN); memcpy(ps1ram+TABLE,saved_table,TSIZE);
}
