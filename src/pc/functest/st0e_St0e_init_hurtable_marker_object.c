/* DATA-OK: synthetic marker objects, asm-derived offsets and scripted callee effects.
 * Whole-record checks cover both position words, word and halfword clears, callee order,
 * and the final hit-word clear after spawning. Matrix callbacks change the branch heading. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0e__St0e_init_hurtable_marker_object(StgRec *);
static u8 *object;
static u8 expected[sizeof(StgRec)];
static unsigned phase;
static s16 final_heading;
static void put16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static long long registration(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_F9C4 && (u8 *)(intptr_t)a==object && (u8 *)(intptr_t)b==object+3 && c==0);
    FT_CHECK(phase==0 && memcmp(object,expected,sizeof expected)==0);
    object[3]^=0x35; expected[3]^=0x35;
    phase=1; return 0;
}
static void rotate(SVECTOR *angles,MATRIX *matrix) {
    unsigned i;
    FT_CHECK(phase==1 && (u8 *)angles==object+0x54 && (u8 *)matrix==object+0x8C);
    FT_CHECK(memcmp(object,expected,sizeof expected)==0);
    for(i=0;i<sizeof(MATRIX);i++) object[0x8C+i]=expected[0x8C+i]=(u8)(i*37+19);
    phase=2;
}
static MATRIX *scale(MATRIX *matrix,VECTOR *factors) {
    unsigned i;
    FT_CHECK(phase==2 && (u8 *)matrix==object+0x8C);
    FT_CHECK(factors->vx==4096 && factors->vy==4096 && factors->vz==4096);
    FT_CHECK(memcmp(object,expected,sizeof expected)==0);
    for(i=0;i<sizeof(MATRIX);i++) object[0x8C+i]=expected[0x8C+i]=(u8)(i*23+0x81);
    put16(object+0x56,final_heading); put16(expected+0x56,final_heading);
    phase=3; return matrix;
}
static s32 map_value(s32 n,s16 *pos) {
    FT_CHECK(phase==3 && n==1);
    put32(expected+0xB4,0x808080); expected[8]=1; put16(expected+0x6E,1);
    put32(expected+0x78,0); expected[0xFB]=1;
    FT_CHECK(memcmp(object,expected,sizeof expected)==0);
    FT_CHECK(pos[0]==(final_heading==0?-0xB00:-0x1B00));
    FT_CHECK(pos[1]==-0x181 && pos[2]==(final_heading==0?-0xD00:-0x1100));
    phase=4; return -709;
}
static s32 spawn(s32 slot,s32 key) {
    FT_CHECK(phase==4 && slot==-709 && key==(final_heading==0?0x31802:0x31702));
    FT_CHECK(memcmp(object,expected,sizeof expected)==0);
    put32(object+0xD4,0xFEDCBA98u); put32(expected+0xD4,0xFEDCBA98u);
    phase=5; return 0;
}
void functest_st0e_St0e_init_hurtable_marker_object(void) {
    static const s16 headings[]={-32768,-1,0,1,0xFFF,32767};
    u8 saved[sizeof(StgRec)]; unsigned flag,h,late,i;
    FtGenHook *oldgen=ft_gen_hook; FtRotYXZ *oldrot=ft_hook_RotMatrixYXZ;
    FtScaleMat *oldscale=ft_hook_ScaleMatrix; FtMapValue *oldmap=ft_hook_Map_tile_in_stage_rect;
    FtSwap *oldspawn=ft_hook_Stage_idx_swap_node;
    object=ps1ram+0x180000; memcpy(saved,object,sizeof saved);
    ft_gen_hook=registration; ft_hook_RotMatrixYXZ=rotate; ft_hook_ScaleMatrix=scale;
    ft_hook_Map_tile_in_stage_rect=map_value; ft_hook_Stage_idx_swap_node=spawn;
    for(flag=0;flag<256;flag++) for(h=0;h<6;h++) for(late=0;late<6;late++) {
        for(i=0;i<sizeof expected;i++) expected[i]=(u8)(i*17+flag+h);
        expected[0]=flag; expected[0xFB]=flag; put16(expected+0x56,headings[h]);
        memcpy(object,expected,sizeof expected);
        memcpy(expected+0xAC,expected+0x14,8); put16(expected+0x54,0); put16(expected+0x58,0);
        put32(expected+0x44,0); put32(expected+0x48,0); put32(expected+0x64,0);
        put32(expected+0x70,0); put32(expected+0x74,0); expected[0]|=6;
        final_heading=headings[late]; phase=0; st0e__St0e_init_hurtable_marker_object((StgRec *)object);
        put32(expected+0xD4,0);
        FT_CHECK(phase==5 && memcmp(object,expected,sizeof expected)==0);
    }
    ft_gen_hook=oldgen; ft_hook_RotMatrixYXZ=oldrot; ft_hook_ScaleMatrix=oldscale;
    ft_hook_Map_tile_in_stage_rect=oldmap; ft_hook_Stage_idx_swap_node=oldspawn;
    memcpy(object,saved,sizeof saved);
}
