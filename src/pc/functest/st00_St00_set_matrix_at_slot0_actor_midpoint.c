/* DATA-OK: synthetic actor records, matrices and signed boundary positions.
 * Asm: capture actor slot, RotMatrix(0x400,0,0), MulMatrix0(actor+0x2A0,
 * rotation, rec+0x18), ScaleMatrix(0x8000 per axis), then signed midpoint
 * halfwords (division toward zero) at +0x38/+0x3A/+0x3C and colour +0x40. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st00__St00_set_matrix_at_slot0_actor_midpoint(StgRec *);
#define REC 0x140000u
#define ACT 0x160000u
#define SLOT 0xc4c6cu
#define WIN 0x600u
static u8 expected[WIN],actor_expected[0x800];
static u32 slot_expected;
static unsigned phase, change;
static MATRIX *rotation;
static void put16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static s32 get16(const u8 *p) { u16 v;memcpy(&v,p,2);return v<32768?v:(s32)v-65536; }
static void check_record(void) { u32 slot;memcpy(&slot,ps1ram+SLOT,4);FT_CHECK(slot==slot_expected);FT_CHECK(memcmp(ps1ram+ACT,actor_expected,sizeof actor_expected)==0);FT_CHECK(memcmp(ps1ram+REC,expected,WIN)==0); }
static MATRIX *rotate(SVECTOR *angle,MATRIX *out) {
    FT_CHECK(phase==0 && angle->vx==0x400 && angle->vy==0 && angle->vz==0);
    check_record();memset(out,0x63,sizeof *out);rotation=out;
    /* The assembly captures the actor before even the first library call. */
    if(change) { slot_expected=PS1_KSEG0_BASE+ACT+0x400;put32(ps1ram+SLOT,slot_expected); }
    phase=1;return out;
}
static long long multiply(int kind,long long a,long long b,long long c) {
    FT_CHECK(phase==1 && kind==FTG_MUL0);
    FT_CHECK((u8 *)(intptr_t)a==ps1ram+ACT+0x2a0 && (MATRIX *)(intptr_t)b==rotation);
    FT_CHECK((u8 *)(intptr_t)c==ps1ram+REC+0x18);
    check_record();
    for(unsigned i=0;i<18;i++) { FT_CHECK(((u8 *)rotation)[i]==0x63);expected[0x18+i]=(u8)(0x25+i*7); }
    memcpy(ps1ram+REC+0x18,expected+0x18,18);phase=2;return c;
}
static MATRIX *scale(MATRIX *m,VECTOR *v) {
    FT_CHECK(phase==2 && (u8 *)m==ps1ram+REC+0x18);
    FT_CHECK(v->vx==0x8000 && v->vy==0x8000 && v->vz==0x8000);
    check_record();
    for(unsigned i=0;i<18;i++) expected[0x18+i]^=0xa5;
    memcpy(ps1ram+REC+0x18,expected+0x18,18);
    if(change) { put16(actor_expected+0x1a0,0x8000);put16(actor_expected+0x1ba,0xffff);memcpy(ps1ram+ACT,actor_expected,sizeof actor_expected); }
    /* The actor was captured before all three calls. */
    slot_expected=PS1_KSEG0_BASE+ACT+0x400;put32(ps1ram+SLOT,slot_expected);
    phase=3;return m;
}
void functest_st00_St00_set_matrix_at_slot0_actor_midpoint(void) {
    static const s32 positions[]={-32768,-32767,-3,-2,-1,0,1,2,3,32766,32767};
    u8 saved[WIN],savedact[0x800],savedslot[4];
    FtGenHook *oldgen=ft_hook_st00_St00_set_matrix_at_slot0_actor_midpoint;FtRot *oldrot=ft_hook_RotMatrix;FtScaleMat *oldscale=ft_hook_ScaleMatrix;
    unsigned a,b,k,i,axis;
    memcpy(saved,ps1ram+REC,WIN);memcpy(savedact,ps1ram+ACT,sizeof savedact);memcpy(savedslot,ps1ram+SLOT,4);
    ft_hook_st00_St00_set_matrix_at_slot0_actor_midpoint=multiply;ft_hook_RotMatrix=rotate;ft_hook_ScaleMatrix=scale;
    for(a=0;a<11;a++) for(b=0;b<11;b++) for(k=0;k<2;k++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+a+b+k);
        for(i=0;i<0x800;i++) ps1ram[ACT+i]=(u8)(i*17+a+b);
        for(axis=0;axis<3;axis++) {
            put16(ps1ram+ACT+0x1a0+axis*2,(u16)positions[(a+axis)%11]);
            put16(ps1ram+ACT+0x1b8+axis*2,(u16)positions[(b+axis)%11]);
        }
        memcpy(actor_expected,ps1ram+ACT,sizeof actor_expected);slot_expected=PS1_KSEG0_BASE+ACT;put32(ps1ram+SLOT,slot_expected);memcpy(ps1ram+REC,expected,WIN);
        phase=0;change=k;st00__St00_set_matrix_at_slot0_actor_midpoint((StgRec *)(ps1ram+REC));
        for(axis=0;axis<3;axis++) put16(expected+0x38+axis*2,(u16)((get16(actor_expected+0x1a0+axis*2)+get16(actor_expected+0x1b8+axis*2))/2));
        put32(expected+0x40,0x02808080);FT_CHECK(phase==3);check_record();
    }
    ft_hook_st00_St00_set_matrix_at_slot0_actor_midpoint=oldgen;ft_hook_RotMatrix=oldrot;ft_hook_ScaleMatrix=oldscale;
    memcpy(ps1ram+REC,saved,WIN);memcpy(ps1ram+ACT,savedact,sizeof savedact);memcpy(ps1ram+SLOT,savedslot,4);
}
