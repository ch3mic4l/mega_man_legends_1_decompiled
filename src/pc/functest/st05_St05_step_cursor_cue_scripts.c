/* DATA-OK: invented memory only. Oracle: st05 801037CC..801038C0.
 * Signed halfword indices and markers; save old values, advance/reset/hold,
 * reload each table and index, then emit two bytes in instruction order.
 * Whole RAM/scratch comparison includes cursor/table/output alias cases.
 * Far-store controls are synthetic-only; exact entry image is restored. */
#include "fullmem.h"
void st05__St05_step_cursor_cue_scripts(u8 *);
static FmImg saved,start,expected,actual,control;
static u16 h(const u8 *p,u32 a){u16 v;memcpy(&v,p+a,2);return v;}
static u32 w(const u8 *p,u32 a){u32 v;memcpy(&v,p+a,4);return v;}
static void sh(u8 *p,u32 a,u16 v){memcpy(p+a,&v,2);}
static void sw(u8 *p,u32 a,u32 v){memcpy(p+a,&v,4);}
static u32 entry(const u8 *p,u32 t,u32 i,s32 next){return (w(p,t)&0x1FFFFFu)+((s16)h(p,i)+next)*2;}
static void model(u8 *p,u32 out){
    const u32 b=0x137E00; s16 i=(s16)h(p,b+4),mark;
    sh(p,b+2,h(p,b));mark=(s16)h(p,entry(p,b+12,b+4,1));
    if(mark!=0x3FFF)sh(p,b+4,mark==0x7FFF?0:(u16)(i+1));
    sh(p,b,h(p,entry(p,b+12,b+4,0)));
    i=(s16)h(p,b+10);sh(p,b+8,h(p,b+6));
    mark=(s16)h(p,entry(p,b+16,b+10,1));
    if(mark!=0x3FFF)sh(p,b+10,mark==0x7FFF?0:(u16)(i+1));
    sh(p,b+6,h(p,entry(p,b+16,b+10,0)));
    p[out+0x168]=(u8)h(p,b);p[out+0x169]=(u8)h(p,b+6);
}
void functest_st05_St05_step_cursor_cue_scripts(void){
    unsigned k,j,controls=0;const u32 b=0x137E00;u32 a,c,out; s16 i,n;
    fm_save(&saved);fm_pattern();fm_save(&start);
    for(k=0;k<4096;k++){
        fm_load(&start);a=0x140040;c=0x150040;i=(s16)((k%17)-8);n=(s16)(((k/17)%17)-8);
        for(j=0;j<64;j++){sh(ps1ram,0x140000+j*2,(u16)(k*31+j*71));sh(ps1ram,0x150000+j*2,(u16)(k*61+j*131));}
        sh(ps1ram,b,(u16)(k*97));sh(ps1ram,b+6,(u16)(k*111));
        if(k%19==0){a=b;i=0;}else sh(ps1ram,a+(i+1)*2,k%3==0?0x3FFF:k%3==1?0x7FFF:0x8000);
        if(k%23==0){c=b;n=0;}else sh(ps1ram,c+(n+1)*2,(k/3)%3==0?0x3FFF:(k/3)%3==1?0x7FFF:0xFFFF);
        sh(ps1ram,b+4,(u16)i);sh(ps1ram,b+10,(u16)n);sw(ps1ram,b+12,(1u << 31)|a);sw(ps1ram,b+16,(1u << 31)|c);
        out=k%7==0?b+6-0x168:0x160000;
        fm_save(&expected);model(expected.ram,out);st05__St05_step_cursor_cue_scripts(ps1ram+out);fm_save(&actual);
        FT_CHECK(fm_cmp("st05 cursor","C",&expected,&actual)==0);
    }
    fm_copy(&control,&actual);FT_CHECK(fm_far_controls(&expected,&actual,&control,&controls)==2 && controls==2);
    fm_load(&saved);fm_save(&actual);FT_CHECK(fm_equal(&saved,&actual));
}
