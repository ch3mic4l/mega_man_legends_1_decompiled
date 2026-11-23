/* DATA-OK: synthetic inputs. Oracle: text_80109334 asm, 80109334..80109E5C.
 * Explicit scene/state partitions, signed timer parameters and post-call
 * reloads. Shared images also check motion backups and untouched bytes. */
#include "ftcov1n_fixture.h"
#include "objhdr.h"
void st17__St17_group_0B_step_scene_scripts(ObjHdr *);
void st17__St17_group_0B_step_timed_text(ObjHdr *);
void st17__St17_group_0B_init_scene_variant_actor(StgRec *);
static void setup9334(void) {
    static const u8 states[]={0,1,2,3,4,5,6,7,255}, scenes[]={0,1,2,3,255};
    static const int times[]={-1,0,1,10,0x32,0x3c,0x5a,0x82,0x96,0xa0,0xc8,0x100};
    u8 *r=nm+NR;
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    r[8]=states[ncase/480%9];r[0xa4]=ncase/4%2?0x1d:0x1c;
    nm[SC+9]=scenes[ncase/8%5];ww(nm+SC+0x10,times[ncase/40%12]);
    wh(r+0x4e2,ncase&1?0x8001:0x7fff);
}
static void model9334(void) {
    u8 *r=nm+NR;int t=(int32_t)rw(nm+SC+0x10);unsigned s=nm[SC+9];
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    save(r);r[0xad]=r[0xac];
    switch(r[8]) {
    case 0:
        /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
        r[0]|=2;event(FTG_F9C4,NR,0,0,0);initcolor(r,0x200);
        r[0xac]=1;ww(r+0x78,0);r[0xad]=255;wh(r+0x4e2,0);
        script(FTG_ST17_971C,5);script(FTG_ST17_9744,5);r[8]++;break;
    case 1:
        if(r[0xa4]==0x1d) { script(FTG_ST17_971C,6);r[0xad]=255;wh(r+0x4e2,0x1d);r[8]++; }
        break;
    case 2:
        r[0xad]=255;
        if(t==0x32) script(FTG_ST17_9744,10);
        if(t==0x5a) { script(FTG_ST17_971C,0);script(FTG_ST17_9744,6);r[8]++; }
        if(t==0xa0) r[8]++;
        break;
    case 3:
        if(s==2 && t==1) { r[0xac]=2;wh(r+0x4e2,0);script(FTG_ST17_9744,0);r[8]++; }
        break;
    case 4:
        if(t==10) { script(FTG_ST17_971C,7);script(FTG_ST17_9744,7); }
        if(t==0x3c) { script(FTG_ST17_971C,8);script(FTG_ST17_9744,8); }
        if(t==0x82) { script(FTG_ST17_971C,2);script(FTG_ST17_9744,2);r[0xac]=3;wh(r+0x4e2,0);r[8]++; }
        break;
    case 5:
        if(s==2) {
            if(t==0x96) { script(FTG_ST17_971C,8);script(FTG_ST17_9744,8); }
            if(t==0xc8) { script(FTG_ST17_971C,2);script(FTG_ST17_9744,2); }
        /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
        } else if(s==3 && t==1) { r[0xac]=4;wh(r+0x4e2,0);r[8]++; }
        break;
    case 6:
        if(t==1) { script(FTG_ST17_971C,9);script(FTG_ST17_9744,9); }
        if(t==0x3c) { script(FTG_ST17_971C,4);script(FTG_ST17_9744,4); }break;
    }
    script(FTG_ST17_976C,0);anim(r,1);
}
static void step9334(void) { st17__St17_group_0B_step_scene_scripts((ObjHdr *)(ps1ram+NR)); }
void functest_st17_St17_group_0B_step_scene_scripts(void) { run(setup9334,model9334,step9334,4320); }
static void setup9a58(void) {
    static const int times[]={-1,0,1,0x14,0x15,0x16,0x3d,0x3e,0x4b,0x69,0xa5,0xb4,0x10e,0x12c,0x17c,0x19a,0x1ae,0x1af,0x1f4,0x7fffffff};
    nm[SC+9]=(const u8[]){1,2,3,255}[ncase/80%4];ww(nm+SC+0x10,times[ncase/4%20]);
}
static void model9a58(void) {
    u8 *r=nm+NR;int t;
    save(r);if(nm[SC+9]!=2) return;
    t=(int32_t)rw(nm+SC+0x10);
    if(t==1) {
        /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
        r[0]|=2;event(FTG_F9C4,NR,0,0,0);initcolor(r,0x200);ww(r+0x78,0);
        wh(r+0x44,0);wh(r+0x46,0);wh(r+0x48,0);r[12]=r[13]=0;
        event(FTG_ST17_98B4,NR+0x4e0,0,0,0);event(FTG_ST17_98D4,NR+0x4e0,0,0,0);
        event(FTG_22A8,NR,5,0,0);
    } else if((unsigned)t-0x16u<0x28u || t>=0x1af) event(FTG_2488,NR,0,0,0);
    /* The assembly rereads the timer after the animation call. */
    t=(int32_t)rw(nm+SC+0x10);
    switch(t) {
    case 0x14:case 0x69:case 0xb4:case 0x12c:case 0x1ae:
        event(FTG_ST17_98D4,NR+0x4e0,1,0,0);break;
    case 0x10e:case 0x4b:case 0x1f4:
        event(FTG_ST17_98B4,NR+0x4e0,1,0,0);
        event(FTG_ST17_98D4,NR+0x4e0,0,0,0);break;
    case 0xa5:case 0x17c:event(FTG_ST17_98D4,NR+0x4e0,0,0,0);break;
    case 0x19a:event(FTG_ST17_98B4,NR+0x4e0,1,0,0);break;
    }
    event(FTG_ST17_98F4,NR,NR+0x4e0,0,0);
}
static void step9a58(void) { st17__St17_group_0B_step_timed_text((ObjHdr *)(ps1ram+NR)); }
void functest_st17_St17_group_0B_step_timed_text(void) { run(setup9a58,model9a58,step9a58,320); }
static void setup9d18(void) {
    nm[SC+8]=ncase/16;
    nm[NR+13]=(const u8[]){0,1,254,255}[ncase/4%4];
}
static void model9d18(void) {
    u8 *r=nm+NR;
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    initcolor(r,0x200);r[0]|=2;event(FTG_F9C4,NR,0,0,0);
    switch(nm[SC+8]) {
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    case 2:event(FTG_22A8,NR,1,0,0);r[9]=1;break;
    case 4:wh(r+0x18,0xfa);event(FTG_22A8,NR,3,0,0);r[9]=3;break;
    case 8:wh(r+0x18,0xf0);event(FTG_22A8,NR,4,0,0);r[9]=4;break;
    case 11:event(FTG_22A8,NR,7,0,0);r[9]=5;r[13]++;break;
    }
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    event(FTG_ST17_A364,NR,NR+0x4e0,0,0);r[10]=0;r[13]++;
}
static void step9d18(void) { st17__St17_group_0B_init_scene_variant_actor((StgRec *)(ps1ram+NR)); }
void functest_st17_St17_group_0B_init_scene_variant_actor(void) { run(setup9d18,model9d18,step9d18,4096); }
