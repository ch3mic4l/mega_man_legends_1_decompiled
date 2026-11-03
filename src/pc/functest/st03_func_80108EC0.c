/* DATA-OK: synthetic choice tables, signed box geometry, and deterministic draws. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
void st03__func_80108EC0(StgRec *);
#define REC 0x140000u
#define TABLE 0x116FBCu
#define SPEED 0x116DACu
/* Asm: first draw selects the action, optional second draw selects away/heading,
 * and a distinct final draw selects the pause. Wrongly reusing the action draw
 * is the hand mutant below; every case gives it a different pause. */
static int draws;
static long long hook(int k,long long a,long long b,long long c) {
    FT_CHECK(k==FTG_RAND && a==0 && b==0 && c==0);
    return draws++ == 0 ? 3 : draws == 2 ? 7 : 15;
}
void functest_st03_func_80108EC0(void) {
    static const u8 kinds[]={0x2a,0x11,0x39,5};
    static const u8 choices[]={0,1,2,3,255};
    static const s16 dims[]={32,0,-20};
    u8 oldrec[sizeof(StgRec)], oldtable[0x50], oldspeed[0x100];
    StgRec expected;
    unsigned k,act,flags,box,calm,i, cases=0, killed=0;
    memcpy(oldrec,ps1ram+REC,sizeof(oldrec)); memcpy(oldtable,ps1ram+TABLE,sizeof(oldtable)); memcpy(oldspeed,ps1ram+SPEED,sizeof(oldspeed));
    ft_gen_hook=hook;
    for(k=0;k<4;k++) for(act=0;act<5;act++) for(flags=0;flags<2;flags++) for(box=0;box<3;box++) for(calm=0;calm<2;calm++) {
        StgRec *r=(StgRec *)(ps1ram+REC), *e=&expected; int nd=1, action=choices[act], within; s32 dx,dz;
        for(i=0;i<sizeof(expected);i++) ((u8 *)&expected)[i]=(u8)(i*19+box);
        e->f02=kinds[k]; e->f0D=flags?8:0; e->state=250; e->pos.x=0x7ff8; e->pos.z=-32760;
        e->f354.x=0x7fff; e->f354.z=-32755; e->f35C=dims[box]; e->f35E=dims[box];
        memcpy(r,&expected,sizeof(expected)); memset(ps1ram+TABLE,0,0x50); memset(ps1ram+SPEED,0,0x100);
        ps1ram[TABLE+(k==0?0x10:0)+3]=action; ps1ram[TABLE+(k==0?0x30:0x20)+7]=calm;
        ps1ram[TABLE+0x40+7]=0x56; ps1ram[TABLE+0x40+15]=0xAB; ps1ram[SPEED+kinds[k]]=0x73;
        dx=(u16)e->pos.x-(u16)e->f354.x+(e->f35C>>1); dz=(u16)e->pos.z-(u16)e->f354.z+(e->f35E>>1);
        within=(u16)dx<e->f35C && (u16)dz<e->f35E;
        if(action==0) {
            if(flags || calm) { if(!flags) nd++; e->fAC=2; e->f44=k==0?0x40:k==3?0x140:0x180; }
            else { nd++; e->fAC=k==2?0:1; e->f44=0x73; }
        } else if(action==1) e->fAC=(k==1);
        else if(action==2) { if(within) {e->f44=0x73; e->fAC=2;} else action=255; }
        else { nd++; e->f64=7; e->fAC=k==2?0:1; e->f366=1; }
        e->f350=(nd==1?0x56:0xAB); nd++; if(action!=255) e->state+=action+1;
        cases++;
        if (e->f350 != ps1ram[TABLE+0x40+3]) killed++;
        draws=0; st03__func_80108EC0(r); FT_CHECK(draws==nd); FT_CHECK(memcmp(r,&expected,sizeof(expected))==0);
    }
    FT_CHECK(cases==240 && killed==cases);
    ft_gen_hook=NULL; memcpy(ps1ram+REC,oldrec,sizeof(oldrec)); memcpy(ps1ram+TABLE,oldtable,sizeof(oldtable)); memcpy(ps1ram+SPEED,oldspeed,sizeof(oldspeed));
}
