/* DATA-OK: synthetic records, signed table values and scratchpad selectors.
 * Asm: f10 cases 0/B4/FA, byte +6 wrap, child stores at +9/+A/+D,
 * and conditional signed-halfword table lookup shifted left 16.
 * Checks every resulting byte, global word, table and scratchpad guard. */
#include "functest.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
void st0b__St0b_step_cued_jitter(StgHdlRec *);
extern s32 D_800BC7D4;
extern s16 St0b_jitter_cue_camera_y_offsets[4];
#define REC 0x140000u
#define CHILD 0x141000u
#define SIZE (sizeof(StgRec)+32)
static void sw(u8 *p,u32 v) { memcpy(p,&v,4); }
void functest_st0b_St0b_step_cued_jitter(void) {
    static const s32 clocks[]={-2147483647,-1,0,1,179,180,181,249,250,251,2147483647};
    static const u8 flags[]={0,1,127,128,254,255};
    static const s16 values[4]={-32768,-1,0,32767};
    u8 saved[SIZE],child_saved[SIZE],expected[SIZE],child_expected[SIZE];
    u8 scratch_saved[PS1_SCRATCH_SIZE],scratch_expected[PS1_SCRATCH_SIZE];
    s16 table_saved[4];s32 global_saved=D_800BC7D4;
    unsigned c,f,index,alias,n;u32 global;
    memcpy(saved,ps1ram+REC-16,SIZE);memcpy(child_saved,ps1ram+CHILD-16,SIZE);
    memcpy(table_saved,St0b_jitter_cue_camera_y_offsets,sizeof(table_saved));memcpy(scratch_saved,g_scratch,sizeof(scratch_saved));
    memcpy(St0b_jitter_cue_camera_y_offsets,values,sizeof(values));
    for(c=0;c<11;c++) for(f=0;f<6;f++) for(index=0;index<8;index++) for(alias=0;alias<2;alias++) {
        u8 *r=expected+16,*child=alias?r:child_expected+16;
        u16 selector=(u16)(index<4?index:0xff00u+index);
        for(n=0;n<SIZE;n++) { expected[n]=(u8)(n*37+c+f);child_expected[n]=(u8)(n*29+c+index); }
        for(n=0;n<PS1_SCRATCH_SIZE;n++) scratch_expected[n]=(u8)(n*11+f);
        memcpy(scratch_expected+2,&selector,2);memcpy(g_scratch,scratch_expected,sizeof(scratch_expected));
        sw(r+0x10,(u32)clocks[c]);sw(r+0x24,PS1_KSEG0_BASE+(alias?REC:CHILD));r[6]=flags[f];
        memcpy(ps1ram+REC-16,expected,SIZE);memcpy(ps1ram+CHILD-16,child_expected,SIZE);
        global=0x13579bdfu;D_800BC7D4=0x13579bdf;
        if(clocks[c]==0) { r[6]=0;global=0;child[9]=2;child[10]=0;child[13]=0; } /* PS1-layout */
        else if(clocks[c]==180) r[6]=(u8)(r[6]+1);
        else if(clocks[c]==250) { r[6]=0;global=0; }
        if(r[6]) global=(u32)(s32)values[selector&3]*65536u;
        st0b__St0b_step_cued_jitter((StgHdlRec *)(ps1ram+REC));
        FT_CHECK(memcmp(ps1ram+REC-16,expected,SIZE)==0);
        FT_CHECK(memcmp(ps1ram+CHILD-16,child_expected,SIZE)==0);
        FT_CHECK((u32)D_800BC7D4==global);
        FT_CHECK(memcmp(St0b_jitter_cue_camera_y_offsets,values,sizeof(values))==0);
        FT_CHECK(memcmp(g_scratch,scratch_expected,sizeof(scratch_expected))==0);
    }
    memcpy(ps1ram+REC-16,saved,SIZE);memcpy(ps1ram+CHILD-16,child_saved,SIZE);
    memcpy(St0b_jitter_cue_camera_y_offsets,table_saved,sizeof(table_saved));memcpy(g_scratch,scratch_saved,sizeof(scratch_saved));
    D_800BC7D4=global_saved;
}
