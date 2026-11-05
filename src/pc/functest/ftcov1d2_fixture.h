/* DATA-OK: synthetic fixtures. PS1-layout: byte offsets are from the original
 * st1a asm. Reuse ftcov1d's full RAM/scratch comparison and call snapshots. */
#ifndef FTCOV1D2_FIXTURE_H
#define FTCOV1D2_FIXTURE_H
#include "ftcov1d_fixture.h"
#include "ovl/stgrec.h"
#define FC2_OWNER (FC_REC + 0x580u)
static long long extra_gen(int k, long long a, long long b, long long c) {
    if (k >= FTG_ST1A_11BF0 && k <= FTG_ST1A_190EC)
        return fc_event(k, fc_ptr(a), fc_ptr(b), c, 0);
    FT_CHECK(0); return 0;
}
static void callee_write(int k) {
    unsigned char *r=fc_ram+FC_REC, *b=fc_ram+FC_SUB;
    if (k >= FTG_ST1A_11BF0 && k <= FTG_ST1A_190EC) {
        /* Changes survive unless a later store is specified by the asm.
         * In particular 18560 must reload f03 after its second init call. */
        r[3]=(fc_case/4+(k==FTG_ST1A_190C4))%4;
        r[8]^=0x57; r[9]^=0x63; r[10]^=0xa9; r[11]^=0x91; r[12]^=0x71;
        b[0]^=0xb1; b[2]^=0x87; b[11]^=0x39; b[18]^=0x53;
        fc_w16(r+0x15e,0x5678);
    }
}
static void run(void (*model)(unsigned char *), void (*step)(void)) {
    fc_extra_gen=extra_gen; fc_callee_write=callee_write;
    ft_st1a_ftcov1d2_wrap=1;
    fc_run(model,step);
    ft_st1a_ftcov1d2_wrap=0;
    fc_extra_gen=NULL; fc_callee_write=NULL; fc_setup=NULL;
}
#endif
