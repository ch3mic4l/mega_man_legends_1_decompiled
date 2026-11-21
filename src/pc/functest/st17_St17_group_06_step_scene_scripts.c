/* DATA-OK: synthetic scene/state Cartesian product. Oracle is the original
 * 80106B70 asm, including the late fA4 scene-byte update and signed t02. */
#include "ftcov1n_fixture.h"
#include "objhdr.h"
void st17__St17_group_06_step_scene_scripts(ObjHdr *);
static void setup(void) {
    static const u8 states[]={0,1,2,3,4,5,255},scenes[]={0,3,4,5,255},a4[]={2,3,0x11,0x19,0x20,255};
    static const int times[]={-1,0,1,10,0x1e,0x2d};
    nm[NR+8]=states[ncase/720%7];nm[NR+0xa4]=a4[ncase/4%6];
    nm[SC+9]=scenes[ncase/24%5];ww(nm+SC+0x10,times[ncase/120%6]);
    wh(nm+NR+0x4e2,ncase&1?0x8001:0x7fff);
}
static void model(void) {
    u8 *r=nm+NR;int t=(int32_t)rw(nm+SC+0x10);unsigned s=nm[SC+9];
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    save(r);r[0xad]=r[0xac];
    switch(r[8]) {
    case 0:
        /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
        r[0]|=2;event(FTG_F9C4,NR,0,0,0);initcolor(r,0x200);
        r[0xac]=4;ww(r+0x78,0);r[0xad]=255;wh(r+0x4e2,0);
        script(FTG_ST17_6E94,0);script(FTG_ST17_6EBC,0);r[8]++;break;
    case 1:
        r[0xad]=255;if(s==3 && t==10) { script(FTG_ST17_6EBC,2);r[8]++; }
        break;
    case 2:
        if(s==3 && t==0x2d) { script(FTG_ST17_6E94,2);script(FTG_ST17_6EBC,0); }
        else if(s==4 && t==1) { script(FTG_ST17_6E94,1);script(FTG_ST17_6EBC,1);r[0xac]=5;r[8]++; }
        break;
    case 3:r[0xad]=255;if(s==4 && t==10) r[8]++;break;
    case 4:
        if(s==5) {
            if(t==1) script(FTG_ST17_6EBC,3);
            if(t==0x1e) script(FTG_ST17_6E94,3);
        }
        /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
        switch(r[0xa4]) {
        case 3:nm[SC+7]=1;break;case 0x11:nm[SC+7]=2;break;
        case 0x19:nm[SC+7]=3;break;case 0x20:nm[SC+7]=4;break;
        }break;
    }
    script(FTG_ST17_6EE4,0);anim(r,1);
}
static void step(void) { st17__St17_group_06_step_scene_scripts((ObjHdr *)(ps1ram+NR)); }
void functest_st17_St17_group_06_step_scene_scripts(void) { run(setup,model,step,5040); }
