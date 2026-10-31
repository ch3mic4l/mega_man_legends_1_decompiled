/* DATA-OK: synthetic matrix/object records, with an instruction-order byte oracle. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "objhdr.h"
#include <stdint.h>
#include <string.h>
void st1a__func_80125628(ObjHdr *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__func_80125628),ObjCall),"object handler type");
#define BASE 0x1a0000u
#define SIZE 0x1400u
#define REC 0x300u
enum { INIT=1, LOOKUP, ROTATE, SCALE, APPLY };
typedef struct { unsigned kind,offset; s32 x,y,z; u8 bytes[SIZE]; } Event;
typedef struct { unsigned count; Event event[5]; } Log;
static Log wanted,actual,*logp;
static u8 initial[SIZE],expected[SIZE],*image;
static unsigned seed,anchor;
static u32 word(const u8 *p) { return p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24; } /* PS1-layout: synthetic little-endian record. */
static unsigned half(const u8 *p) { return p[0]|(unsigned)p[1]<<8; } /* PS1-layout: synthetic little-endian record. */
static void put16(u8 *p,unsigned v) { p[0]=(u8)v; p[1]=(u8)(v>>8); } /* PS1-layout: synthetic little-endian record. */
static void put32(u8 *p,u32 v) { unsigned i; for(i=0;i<4;i++) p[i]=(u8)(v>>(8*i)); }
static s32 signed_half(unsigned v) { return v<32768?(s32)v:(s32)v-65536; }
static void event(unsigned kind,unsigned offset,s32 x,s32 y,s32 z) {
    Event *e=&logp->event[logp->count++]; unsigned i;
    e->kind=kind; e->offset=offset; e->x=x; e->y=y; e->z=z; memcpy(e->bytes,image,SIZE);
    if(kind==INIT && (seed&1)) { image[REC+8]=255; image[REC+9]=(u8)((seed/2)%5); image[REC+12]=(u8)seed; }
    if(kind==LOOKUP && (seed&2)) put32(image+REC+0x48,0x7fffffffu);
    if(kind==ROTATE || kind==SCALE) {
        for(i=0;i<32;i++) image[offset+i]=(u8)(kind*73+i*31+(u32)x+(u32)y+(u32)z);
        if(seed&4) put32(image+REC+0x48,((u32)INT32_MIN+1u));
    }
    if(kind==APPLY && (seed&8)) {
        put16(image+anchor+0x180,0xffff); put16(image+anchor+0x182,0x8000); put16(image+anchor+0x184,0x7fff);
    }
}
static void output(unsigned result[3]) { result[0]=(seed&1)?0x8000:0x7fff; result[1]=(seed&2)?0xffff:0; result[2]=(seed*137u)&65535; }
static long long init_hook(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_F9C4); FT_CHECK((u8 *)(intptr_t)a==ps1ram+BASE+REC); FT_CHECK((u8 *)(intptr_t)b==ps1ram+BASE+REC+3); (void)c;
    event(INIT,REC,0,0,0); return 0;
}
static u8 *lookup(s32 id) { event(LOOKUP,anchor,id,0,0); return ps1ram+BASE+anchor; }
static void rotate(SVECTOR *v,MATRIX *m) { event(ROTATE,(unsigned)((u8 *)m-image),v->vx,v->vy,v->vz); }
static MATRIX *scale(MATRIX *m,VECTOR *v) { event(SCALE,(unsigned)((u8 *)m-image),v->vx,v->vy,v->vz); return m; }
static SVECTOR *apply(MATRIX *m,SVECTOR *v,SVECTOR *out) {
    unsigned values[3]; event(APPLY,(unsigned)((u8 *)m-image),v->vx,v->vy,v->vz); output(values);
    out->vx=(s16)values[0]; out->vy=(s16)values[1]; out->vz=(s16)values[2]; return out;
}
static void model(void) {
    unsigned phase=image[REC+8],sub,values[3],axis,group; u8 block[16];
    if(phase==0) {
        image[REC]|=6; event(INIT,REC,0,0,0); put32(image+REC+0x40,0x808080); image[REC+8]++;
    } else if(phase!=1) return;
    sub=image[REC+9];
    if(sub==0) {
        event(LOOKUP,anchor,image[REC+12],0,0);
        for(group=0;group<2;group++) {
            memcpy(block,image+anchor+0x1e8+16*group,16); memcpy(image+REC+0x18+16*group,block,16);
        }
        event(APPLY,anchor+0x1e8,0,signed_half((word(image+REC+0x48)+1500u)&65535),0); output(values);
        for(axis=0;axis<3;axis++) put16(image+REC+0x38+2*axis,values[axis]+half(image+anchor+0x180+2*axis));
    } else if(sub==1 || sub==2) {
        event(ROTATE,REC+0x18,0,0,512); event(SCALE,REC+0x18,512,512,512);
        event(APPLY,REC+0x18,0,signed_half(word(image+REC+0x48)&65535),0); output(values);
        for(axis=0;axis<3;axis++) put16(image+REC+0x38+2*axis,values[axis]);
    } else if(sub==3) {
        event(ROTATE,REC+0x18,0,0,0); event(SCALE,REC+0x18,2048,2048,2048);
    }
}
void functest_st1a_func_80125628(void) {
    static const int overlaps[]={-16,-4,0,4,16,128};
    static const u32 angles[]={0,0x7fffffffu,((u32)INT32_MIN),0xffffffffu,0x7fff,0x8000};
    u8 saved[SIZE]; unsigned i,phase,sub; ObjCall *handler=st1a__func_80125628;
    FtGenHook *old_gen=ft_gen_hook; FtObjectLookup *old_lookup=ft_hook_func_80036294;
    FtRotYXZ *old_rotate=ft_hook_RotMatrixYXZ; FtScaleMat *old_scale=ft_hook_ScaleMatrix; FtApplySV *old_apply=ft_hook_ApplyMatrixSV;
    memcpy(saved,ps1ram+BASE,SIZE);
    for(seed=0;seed<16384;seed++) {
        phase=seed<8192?(seed&1):(seed/32)&255; sub=(seed/2)&255;
        anchor=REC+0x18-0x1e8+overlaps[(seed/16)%6];
        for(i=0;i<SIZE;i++) initial[i]=(u8)(seed*37u+i*83u);
        initial[REC+8]=(u8)phase; initial[REC+9]=(u8)sub; initial[REC+12]=(u8)seed;
        put32(initial+REC+0x48,angles[(seed/4)%6]);
        memcpy(expected,initial,SIZE); memset(&wanted,0,sizeof wanted); image=expected; logp=&wanted; model();
        memcpy(ps1ram+BASE,initial,SIZE); memset(&actual,0,sizeof actual); image=ps1ram+BASE; logp=&actual;
        ft_gen_hook=init_hook; ft_hook_func_80036294=lookup; ft_hook_RotMatrixYXZ=rotate; ft_hook_ScaleMatrix=scale; ft_hook_ApplyMatrixSV=apply;
        handler((ObjHdr *)(ps1ram+BASE+REC));
        ft_gen_hook=old_gen; ft_hook_func_80036294=old_lookup; ft_hook_RotMatrixYXZ=old_rotate; ft_hook_ScaleMatrix=old_scale; ft_hook_ApplyMatrixSV=old_apply;
        FT_CHECK(memcmp(expected,ps1ram+BASE,SIZE)==0); FT_CHECK(memcmp(&wanted,&actual,sizeof wanted)==0);
    }
    memcpy(ps1ram+BASE,saved,SIZE);
}
