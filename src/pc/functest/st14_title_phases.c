/* DATA-OK: invented guarded records and scene words. Models follow the loads,
 * stores, branches and calls in E28C/E304/E3EC/E454. The animation double changes
 * state and the scene word; the cursor double changes its own record. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "scene.h"
#include <stdint.h>
#include <string.h>
void st14__Stg_title_controller_phase_2_cue_row_1(StgRec *);
void st14__Stg_title_controller_phase_3_cue_rows_2_to_4(StgRec *);
void st14__Stg_title_controller_phase_4_start_row_5(StgRec *);
void st14__Stg_title_controller_phase_5_sequences(StgRec *);
extern s32 D_800C4C58;
#define REC 0x160010u
#define WIN 0x5C4u
static u8 image[WIN];
static unsigned count, seen;
static u8 after;
static s32 scene, next_scene;
typedef struct { int kind, arg; u8 bytes[WIN]; s32 scene; } Event;
static Event events[3];
static void event(int kind, int arg) {
    Event *e=&events[count++];
    e->kind=kind; e->arg=arg; e->scene=scene; memcpy(e->bytes,image,WIN);
    if(kind==FTG_22A8) { image[0x1A]=after; scene=next_scene; }
    else image[0x510]^=(u8)(arg+0x51);
}
static long long hook(int kind,long long a,long long b,long long c) {
    Event *e;
    FT_CHECK(seen<count); if(seen>=count) return 0;
    e=&events[seen++]; FT_CHECK(kind==e->kind);
    FT_CHECK(memcmp(ps1ram+REC-16,e->bytes,WIN)==0);
    FT_CHECK(D_800C4C58==e->scene);
    if(kind==FTG_22A8) {
        FT_CHECK(a==(long long)(uintptr_t)(ps1ram+REC));
        FT_CHECK(b==e->arg && c==0); ps1ram[REC+0xA]=after; D_800C4C58=next_scene;
    } else {
        FT_CHECK(a==(s32)(PS1_KSEG0_BASE+REC));
        FT_CHECK(b==(long long)(uintptr_t)(ps1ram+REC+0x500) && c==e->arg);
        ps1ram[REC+0x500]^=(u8)(e->arg+0x51);
    }
    return 0;
}
static void model(unsigned phase,unsigned flaw) {
    u8 *r=image+16;
    /* PS1-layout: r byte offsets 0x3, 0xA, 0x56, 0x10B, 0x117, 0x143, 0x147, 0x14B, 0x14F throughout this assembly model. */
    if(r[0xA]==0) { /* PS1-layout */
        if(phase==5) { u16 v=r[3]?0x400:0x100; memcpy(r+0x56,&v,2); } /* PS1-layout */
        event(FTG_22A8,phase==5?0x14:0xE + (int)phase);
        if(phase==3) { r[0x10B]=r[0x117]=255; r[0x143]=r[0x147]=0; } /* PS1-layout */
        if(phase==5) { r[0x117]=r[0x10B]=0; r[0x14B]=r[0x147]=r[0x143]=r[0x14F]=255; } /* PS1-layout */
        if(phase>=4) event(FTG_ST14_E594,(phase==4?5:8)+(int)flaw);
        r[0xA]++; /* PS1-layout */
    }
    if(phase==2 && scene==0x4B) event(FTG_ST14_E594,1+(int)flaw);
    if(phase==3) {
        if(scene==0xBF) event(FTG_ST14_E594,2+(int)flaw);
        if(scene==0xC9) event(FTG_ST14_E594,3+(int)flaw);
        if(scene==0xCD) { event(FTG_ST14_E594,4+(int)flaw); r[0x14B]=r[0x14F]=0; } /* PS1-layout */
    }
    if(phase==5) {
        if(scene==0xA0||scene==0x1E) event(FTG_ST14_E594,6+(int)flaw);
        if(scene==0x7C||scene==0x46) event(FTG_ST14_E594,7+(int)flaw);
        if(scene==0x5A||scene==0x8C) event(FTG_ST14_E594,8+(int)flaw);
    }
}
static void run(unsigned phase) {
    static const s32 values[]={-1,0,0x4B,0xBF,0xC9,0xCD,0xA0,0x1E,0x7C,0x46,0x5A,0x8C};
    static const u8 states[]={0,1,127,255};
    u8 saved[WIN],initial[WIN],want[WIN]; s32 saved_scene=D_800C4C58,want_scene;
    FtGenHook *saved_hook=ft_gen_hook;
    unsigned s,v,n,k,i,kills=0;
    FT_CHECK((void *)&Scene_work.f10 == (void *)&D_800C4C58);
    memcpy(saved,ps1ram+REC-16,WIN); ft_gen_hook=hook;
    for(s=0;s<4;s++) for(v=0;v<12;v++) for(n=0;n<12;n++) for(k=0;k<4;k++) {
        for(i=0;i<WIN;i++) initial[i]=(u8)(i*37+s+v+n);
        initial[16+0xA]=states[s]; initial[16+3]=(u8)k;
        after=states[k]; next_scene=values[n];
        memcpy(image,initial,WIN); scene=values[v]; count=0; model(phase,0);
        memcpy(want,image,WIN); want_scene=scene;
        memcpy(ps1ram+REC-16,initial,WIN); D_800C4C58=values[v]; seen=0;
        switch(phase) {
        case 2: st14__Stg_title_controller_phase_2_cue_row_1((StgRec *)(ps1ram+REC)); break;
        case 3: st14__Stg_title_controller_phase_3_cue_rows_2_to_4((StgRec *)(ps1ram+REC)); break;
        case 4: st14__Stg_title_controller_phase_4_start_row_5((StgRec *)(ps1ram+REC)); break;
        case 5: st14__Stg_title_controller_phase_5_sequences((StgRec *)(ps1ram+REC)); break;
        }
        FT_CHECK(seen==count); FT_CHECK(memcmp(ps1ram+REC-16,want,WIN)==0); FT_CHECK(D_800C4C58==want_scene);
        memcpy(image,initial,WIN); scene=values[v]; count=0; model(phase,1);
        if(memcmp(image,want,WIN)!=0) kills++;
    }
    FT_CHECK(kills>0); ft_gen_hook=saved_hook;
    memcpy(ps1ram+REC-16,saved,WIN); D_800C4C58=saved_scene;
    FT_CHECK(memcmp(ps1ram+REC-16,saved,WIN)==0); FT_CHECK(D_800C4C58==saved_scene); FT_CHECK(ft_gen_hook==saved_hook);
}
void functest_st14_Stg_title_controller_phase_2_cue_row_1(void) { run(2); }
void functest_st14_Stg_title_controller_phase_3_cue_rows_2_to_4(void) { run(3); }
void functest_st14_Stg_title_controller_phase_4_start_row_5(void) { run(4); }
void functest_st14_Stg_title_controller_phase_5_sequences(void) { run(5); }
