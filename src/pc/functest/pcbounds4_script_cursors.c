/* DATA-OK: invented byte strings and assembly-derived layouts only.
 * st17 .text+4B8..59C and st19 .text+1838..191C: signed index/next-byte
 * loads, 7E hold / 7F reset / byte-wrapped increment, four current-byte
 * stores, then player +168/+169. Loaded nonzero cursor domain only.
 * Full RAM/scratch comparisons and exact entry restoration; far-store
 * controls are synthetic and do not replace production-mutant evidence. */
#include "fullmem.h"
static FmImg saved,start,expected,actual,control;
void st17__Stg_sequence_pair_step_player(void);
void st19__Stg_script_cursors_advance(void);
static void put(u8 *p,unsigned a,u32 v) {memcpy(p+a,&v,4);}
static int signed_byte(u8 n) {return n<128?n:(int)n-256;}
static void run(void (*subject)(void),unsigned base,unsigned p0,unsigned p1,unsigned i0,unsigned i1,unsigned c0,unsigned c1) {
    static const int indices[]={-128,-1,0,1,2,3,5,126,127};
    static const u8 next_bytes[]={0x00,0x42,0x7E,0x7F,0x80,0xFF};
    unsigned a,b,x,y,controls=0;
    fm_save(&saved);fm_pattern();fm_save(&start);
    for(a=0;a<9;a++)for(b=0;b<9;b++)for(x=0;x<6;x++)for(y=0;y<6;y++) {
        int n0=indices[a],n1=indices[b];u8 *p;
        fm_load(&start);put(ps1ram,base+p0,(PS1_KSEG0_BASE | 0x170100u));put(ps1ram,base+p1,(PS1_KSEG0_BASE | 0x171100u));
        ps1ram[base+i0]=(u8)n0;ps1ram[base+i1]=(u8)n1;
        ps1ram[0x170100+n0+1]=next_bytes[x];ps1ram[0x171100+n1+1]=next_bytes[y]; /* PS1-layout: synthetic string addresses. */
        fm_save(&actual);fm_copy(&expected,&actual);p=expected.ram;
        if(next_bytes[x]!=0x7E)p[base+i0]=next_bytes[x]==0x7F?0:(u8)(n0+1);
        if(next_bytes[y]!=0x7E)p[base+i1]=next_bytes[y]==0x7F?0:(u8)(n1+1);
        n0=signed_byte(p[base+i0]);n1=signed_byte(p[base+i1]);
        p[base+c0]=p[base+c0+1]=p[0x170100+n0];p[base+c1]=p[base+c1+1]=p[0x171100+n1]; /* PS1-layout: synthetic string addresses. */
        p[0xB5318]=p[base+c0];p[0xB5319]=p[base+c1]; /* PS1-layout: player +168/+169. */
        subject();fm_save(&actual);FT_CHECK(fm_cmp("script cursors","C",&expected,&actual)==0);
    }
    fm_copy(&control,&actual);FT_CHECK(fm_far_controls(&expected,&actual,&control,&controls)==2 && controls==2);
    fm_load(&saved);fm_save(&actual);FT_CHECK(fm_equal(&saved,&actual));
}
void functest_st17_Stg_sequence_pair_step_player(void) {run(st17__Stg_sequence_pair_step_player,0x122B88,8,12,2,5,0,3);}
void functest_st19_Stg_script_cursors_advance(void) {run(st19__Stg_script_cursors_advance,0x11F4C8,4,8,14,17,12,15);}
