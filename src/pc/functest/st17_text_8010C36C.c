/* DATA-OK: synthetic records/tables. Models derived from the original
 * C36C/C6DC/C994 asm. Includes loop bounds, halfword wrapping, signed easing,
 * PS1 pointer returns and call-boundary images of the partially filled buffer. */
#include "ftcov1n_fixture.h"
#include "objhdr.h"
void st17__func_8010C36C(ObjHdr *);
void st17__func_8010C6DC(StgRec *,s32 *);
void st17__func_8010C994(StgRec *,s32 *);
static void setupc36c(void) {
    static const u8 states[]={0,1,2,3,4,5,6,255};
    static const int times[]={0,8,0x5a,-1},vals[]={0,1,-1,32767,-32768,32760,-32760,17};
    u8 *r=nm+NR;unsigned j,v=ncase/4%8;
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    r[8]=states[ncase/128%8];ww(nm+SC+0x10,times[ncase/32%4]);
    for(j=0;j<3;j++) wh(r+0x14+j*2,vals[(v+j)%8]);
    for(j=0;j<7;j++) wh(r+0x44+j*2,vals[(v+j+2)%8]);
    wh(r+0x58,vals[v]);
    for(j=0;j<56;j++) nm[NT+j]=(j*17+ncase*23)&255;
}
static void modelc36c(void) {
    u8 *r=nm+NR;unsigned j,i;int t=(int32_t)rw(nm+SC+0x10);
    save(r);
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    switch(r[8]) {
    case 0:
        /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
        r[0]|=2;event(FTG_F9C4,NR,0,0,0);initcolor(r,0x200);ww(r+0x78,0);
        wh(r+0x44,0);wh(r+0x46,0);wh(r+0x48,0);r[12]=r[13]=0;
        event(FTG_22A8,NR,9,0,0);r[8]++;
        ww(nm+SC+0xa0,(unsigned)event(FTG_ST17_5A0C,NR,3,NP,0));nm[NC+6]|=0x20;break;
    case 1:event(FTG_2488,NR,0,0,0);break;
    case 3:
        wh(r+0x58,0x28);event(FTG_2538,NR,0,0,0);event(NPOSE,NR,0,0,0);r[8]++;break;
    case 4:
        wh(r+0x58,rh(r+0x58)+(t&8?10:-10));
        if(t==0x5a) { wh(r+0x44,-20);wh(r+0x46,64);wh(r+0x4e,4);wh(r+0x48,-320);wh(r+0x50,-4);r[8]++; }
        event(FTG_2538,NR,0,0,0);event(NPOSE,NR,0,0,0);break;
    case 5:
        wh(r+0x48,rh(r+0x48)+rh(r+0x50));wh(r+0x58,rh(r+0x58)+(sh(r+0x48)>>4));
        wh(r+0x14,rh(r+0x14)+rh(r+0x44));wh(r+0x46,rh(r+0x46)+rh(r+0x4e));
        wh(r+0x16,rh(r+0x16)+(sh(r+0x46)>>4));wh(r+0x18,rh(r+0x18)+15);
        for(j=0;j<3;j++) ww(r+0x1c+j*4,rh(r+0x14+j*2)<<16);
        event(FTG_2538,NR,0,0,0);event(NPOSE,NR,0,0,0);break;
    }
    /* The asm rebuilds the matrix for every vector, including iterations 1..6. */
    for(i=0;i<7;i++) {
        event(NROT,NR+0x54,0,0,0);event(NAPPLY,NT+i*8,0,0,0);
        /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
        for(j=0;j<3;j++) wh(nm+NP+i*8+j*2,rh(r+0x14+j*2)+0x7ff1u+i*109u+j*0x4321u);
    }
}
static void stepc36c(void) { st17__func_8010C36C((ObjHdr *)(ps1ram+NR)); }
void functest_st17_func_8010C36C(void) { run(setupc36c,modelc36c,stepc36c,1024); }
static void setupc6dc(void) {
    static const int ks[]={-128,-1,0,1,4,5,127},speeds[]={-32768,-9,-8,-7,-1,0,1,32767};
    u8 *r=nm+NR;int k=ks[ncase/640%7],threshold=k*0x540+0x1e00;
    int z=(const int[]){-32768,32767,threshold-1,threshold,threshold+1}[ncase/128%5];
    if(z < -32768) z=-32768;
    if(z>32767) z=32767;
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    r[8]=(const u8[]){0,1,2,255}[ncase/4%4];r[12]=k;
    wh(r+0x18,z);wh(r+0x48,speeds[ncase/16%8]);
}
static void modelc6dc(void) {
    u8 *r=nm+NR;int k;
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    save(r);r[0xad]=r[0xac];
    if(r[8]==0) {
        /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
        r[0]|=0x42;event(FTG_F9EC,NR,0,0,0);initcolor(r,0xc00);
        ww(r+0x78,0);r[0xac]=0;r[0xad]=255;wh(r+0x48,0);r[9]=0;r[8]++;
    }
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    k=(int8_t)r[12];
    if(k<5) {
        /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
        if(sh(r+0x18)>k*0x540+0x1e00) wh(r+0x48,-(5-k)*4);
        else if(sh(r+0x48)<0) { wh(r+0x48,rh(r+0x48)+8);if(sh(r+0x48)>0) wh(r+0x48,0); }
    }
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    wh(r+0x18,rh(r+0x18)+rh(r+0x48));ww(r+0x24,rh(r+0x18)<<16);anim(r,0);
}
static void stepc6dc(void) { st17__func_8010C6DC((StgRec *)(ps1ram+NR),(s32 *)(ps1ram+NS)); }
void functest_st17_func_8010C6DC(void) { run(setupc6dc,modelc6dc,stepc6dc,4480); }
static void setupc994(void) {
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    unsigned i,j;u8 *r=nm+NR;r[2]=ncase/4;
    ww(nm+0x9884c,((1u<<31)+0x01c0000u));
    for(i=0;i<256;i++) {
        ww(nm+0x1c0000+i*4,((1u<<31)+0x01c0800u)+i*16);
        for(j=0;j<16;j++) nm[0x1c0800+i*16+j]=(i*17+j*73+nmode*97)&255;
    }
    for(i=0;i<128;i++) nm[NO+i]=(i*43+ncase*17)&255;
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    wh(r+0x14,0x7fff);wh(r+0x16,0x8000);wh(r+0x18,0xfffa);
}
static void modelc994(void) {
    u8 *r=nm+NR,*s=nm+NS,*e;unsigned i,j,v,sum;
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    r[0]|=0x42;event(FTG_F9EC,NR,0,0,0);ww(r+0x158,0x0c000c00);ww(r+0x15c,0xc00);
    e=nm+(rw(nm+0x1c0000+r[2]*4)&0x1fffffu);
    for(i=0;i<12;i++) {
        j=(const u8[]){10,11,12,13,13,13,13,13,13,8,10,11}[i];v=e[j]*16u;
        /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
        wh(s+0xa0+i*2,v);wh(s+0xb8+i*2,v);ww(s+0xd0+i*8,0);ww(s+0xd4+i*8,0);s[0x130+i]=255;
    }
    /* PS1-layout: record +0x00..+0xFFF, scene +0x00..+0xA3 and point bytes follow the asm offsets below. */
    sum=rh(s+0xb8)+rh(s+0xba)+rh(s+0xbc)+rh(s+0xca);
    wh(r+0xb0,sum);wh(r+0xb2,sum);wh(r+0x6e,sum);
    event(FTG_ST17_EBC0,NR,NS,12,0x4210);
    for(i=0;i<16;i++) for(j=0;j<3;j++) wh(s+0x20+i*8+j*2,rh(nm+NO+i*8+j*2)+rh(r+0x14+j*2));
    s[0x1e]=e[9];ww(s+0xc,(unsigned)event(FTG_ST17_5A0C,NR,0,NS+0x20,0));
    event(FTG_ST17_ROW,NR,1,NS+0x38,0);ww(s+0x10,((1u<<31)+0x01d0740u));
    wh(s+0x14,2);wh(s+0x18,0);wh(s+0x1a,0);ww(s+4,0);ww(s+8,0);s[0x1f]=0;
    memset(s+0x13c,0,6);wh(s+0x142,0);ww(s+0x144,0);event(FTG_6478,NS+0x148,0,0,0);
    r[0xad]=255;r[12]=0;wh(r+0x48,0);wh(r+0x46,0);wh(r+0x44,0);
    wh(r+0x50,0);wh(r+0x4e,0);wh(r+0x4c,0);ww(r+0x78,0);r[0xac]=0;r[8]=1;r[9]=r[10]=r[11]=0;
}
static void stepc994(void) { st17__func_8010C994((StgRec *)(ps1ram+NR),(s32 *)(ps1ram+NS)); }
void functest_st17_func_8010C994(void) { run(setupc994,modelc994,stepc994,1024); }
