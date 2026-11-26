/* DATA-OK: invented RAM. Oracle: st05 0x8011466C, 128 bytes.
 * State zero initializes and falls through. The lhu/addiu/sh sequence wraps
 * the countdown to 16 bits before its signed test; other states do nothing. */
#include "functest.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdlib.h>
#include <string.h>
void st05__St05_step_paired_actor_wait_60_frames(StgRec *);
#define REC 0x1d0000u
static void put16(u8 *p, unsigned o, unsigned v) { p[o]=v; p[o+1]=v>>8; }
static unsigned get16(const u8 *p, unsigned o) { return p[o]|((unsigned)p[o+1]<<8); }
static void oracle(u8 *p) {
    unsigned n;
    if(p[10]==0) { /* PS1-layout: synthetic record bytes +10. */
        p[10]=1;p[0xac]=0;put16(p,0x44,0);put16(p,0x30c,60); /* PS1-layout: synthetic record bytes +10, +0xac. */
        put16(p,0x310,0);put16(p,0x308,get16(p,0x308)&0xfeff);
    } else if(p[10]!=1) return; /* PS1-layout: synthetic record bytes +10. */
    n=(get16(p,0x30c)-1)&65535;put16(p,0x30c,n);
    if(n&0x8000) put16(p,0x308,get16(p,0x308)|1);
}
void functest_st05_St05_step_paired_actor_wait_60_frames(void) {
    static const unsigned times[]={0,1,2,59,60,61,127,128,255,256,0x7ffe,0x7fff,0x8000,0x8001,0xfffe,0xffff};
    u8 *saved=malloc(PS1_RAM_SIZE),*want=malloc(PS1_RAM_SIZE);
    unsigned state,t,flags,i;
    FT_CHECK(saved && want);if(!saved||!want){free(saved);free(want);return;}
    memcpy(saved,ps1ram,PS1_RAM_SIZE);
    for(state=0;state<256;state++) for(t=0;t<16;t++) for(flags=0;flags<2;flags++) {
        for(i=0;i<sizeof(StgRec);i++) ps1ram[REC+i]=(u8)(i*23+state*7+t);
        ps1ram[REC+10]=state;put16(ps1ram,REC+0x30c,times[t]);
        put16(ps1ram,REC+0x308,flags?0xfffe:0x0100);
        memcpy(want,ps1ram,PS1_RAM_SIZE);oracle(want+REC);
        st05__St05_step_paired_actor_wait_60_frames((StgRec *)(ps1ram+REC));
        FT_CHECK(!memcmp(want,ps1ram,PS1_RAM_SIZE));
    }
    ps1ram[REC+10]=0;memcpy(want,ps1ram,PS1_RAM_SIZE);
    for(i=0;i<64;i++) {
        oracle(want+REC);st05__St05_step_paired_actor_wait_60_frames((StgRec *)(ps1ram+REC));
        FT_CHECK(!memcmp(want,ps1ram,PS1_RAM_SIZE));
    }
    memcpy(ps1ram,saved,PS1_RAM_SIZE);FT_CHECK(!memcmp(saved,ps1ram,PS1_RAM_SIZE));
    free(saved);free(want);
}
