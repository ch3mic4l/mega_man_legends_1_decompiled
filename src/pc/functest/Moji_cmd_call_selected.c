/* Assembly model: lhu +C0 and lbu choice; increment +C0, store w6C+1 at
 * +4C+4*olddepth; call flag(choice|500); reload choice and table word into w6C.
 * A recording callee checks the pre-call state, changes choice/table, and lets
 * the test distinguish using pre-call values. Also exercises depths beyond the eight entries, including overlap with hC0; the table has 64 entries (CBA4..CCA4). */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "mojislot.h"
#include "runtime.h"
#include <string.h>
s32 Moji_cmd_call_selected(MojiSlot *slot);
_Static_assert(FT_SAME_TYPE(Moji_cmd_call_selected, MojiCmdFn), "Moji command signature");
#define REC 0x1F0000u
#define CHOICE 0x98830u
#define TABLE 0x8CBA4u
static u8 at_call[0xC4];
static unsigned calls, oldchoice, newchoice;
static u32 target;
static long long hook(int kind, long long a, long long b, long long c) {
    (void)b; (void)c;
    FT_CHECK(kind==FTG_DA8C); FT_CHECK(a==(oldchoice|0x500));
    FT_CHECK(memcmp(ps1ram+REC,at_call,sizeof(at_call))==0);
    calls++;
    ps1ram[CHOICE]=(u8)newchoice;
    memcpy(ps1ram+TABLE+4*newchoice,&target,4);
    return 0;
}
static void wr(u8 *p,u32 w) {memcpy(p,&w,4);}
void functest_Moji_cmd_call_selected(void) {
    static const unsigned depths[]={0,1,2,3,4,5,6,7,8,9,29};
    static const u32 positions[]={0,1,0x12345678,0x7FFFFFFF,0xFFFFFFFFu};
    u8 image[0xE4],want[0xE4],tables[64*4];
    unsigned depth, di, choice, k,j;
    for(di=0;di<sizeof(depths)/sizeof(depths[0]);di++) for(choice=0;choice<64;choice++) for(k=0;k<5;k++) {
        depth=depths[di];
        for(j=0;j<sizeof(image);j++)image[j]=(u8)(j*19+choice);
        for(j=0;j<64;j++)wr(tables+4*j,0x12340000u+j*31);
        memcpy(image+16+0x6C,&positions[k],4);
        image[16+0xC0]=(u8)depth;image[16+0xC1]=0;
        memcpy(want,image,sizeof(image));
        /* Separate byte image and fixed offsets follow the original stores. */
        want[16+0xC0]=(u8)(depth+1);want[16+0xC1]=0;
        wr(want+16+0x4C+4*depth,positions[k]+1u);
        memcpy(at_call,want+16,sizeof(at_call));
        oldchoice=choice;newchoice=(choice+37)%64;target=0x76540000u+choice*4+depth;
        wr(want+16+0x6C,target);wr(tables+4*newchoice,target);
        memcpy(ps1ram+REC-16,image,sizeof(image));
        /* The replacement table entry must be written by the call, not setup. */
        {u32 prior=0x13579BDFu;memcpy(ps1ram+TABLE,tables,sizeof(tables));memcpy(ps1ram+TABLE+4*newchoice,&prior,4);}
        ps1ram[CHOICE]=(u8)choice;calls=0;ft_gen_hook=hook;
        FT_CHECK(Moji_cmd_call_selected((MojiSlot *)(ps1ram+REC))==1);
        ft_gen_hook=NULL;
        FT_CHECK(calls==1);
        FT_CHECK(memcmp(ps1ram+REC-16,want,sizeof(want))==0);
        FT_CHECK(memcmp(ps1ram+TABLE,tables,sizeof(tables))==0);
        FT_CHECK(ps1ram[CHOICE]==newchoice);
    }
}
