/* Original asm selects a signed group byte, rejects negative record/group,
 * and increments one two-bit pair unless it is three. All other bits survive.
 * Synthetic full group images cover every record 0..2047 in four groups, all
 * pair states and negative-group encodings; negative records need no table read. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include <string.h>
#include <limits.h>
s32 func_8003B4BC(s32 stage, s32 record);
#define TABLE 0x89F04u
#define DATA 0xBD3B8u
#define BYTES (4 * 0x200u)
static void wr(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 rd(const u8 *p) { u32 v; memcpy(&v,p,4); return v; }
void functest_func_8003B4BC(void) {
    u8 before[BYTES+32], want[BYTES+32], table[64];
    unsigned g, rec, state, j, stage;
    for (g=0;g<4;g++) for (rec=0;rec<2048;rec++) for (state=0;state<4;state++) {
        unsigned off=16+g*512+(rec/16)*4, bit=(rec%16)*2;
        u32 w;
        stage=(rec+g)%64;
        for(j=0;j<sizeof(before);j++) before[j]=(u8)(j*37+rec*17+g);
        for(j=0;j<64;j++) table[j]=(u8)(j%4);
        table[stage]=(u8)g;
        w=rd(before+off);
        w=(w&~(3u<<bit))|(state<<bit); wr(before+off,w);
        memcpy(want,before,sizeof(want));
        /* By construction the selected base-4 digit changes, without carrying. */
        if(state<3) wr(want+off,w+(1u<<bit));
        memcpy(ps1ram+TABLE,table,64);memcpy(ps1ram+DATA-16,before,sizeof(before));
        FT_CHECK(func_8003B4BC(stage,rec)==(state==3?0:1));
        FT_CHECK(memcmp(ps1ram+DATA-16,want,sizeof(want))==0);
        FT_CHECK(memcmp(ps1ram+TABLE,table,64)==0);
    }
    for(g=128;g<256;g++) {
        memset(before,0xA5,sizeof(before));memcpy(ps1ram+DATA-16,before,sizeof(before));
        ps1ram[TABLE+3]=(u8)g;
        FT_CHECK(func_8003B4BC(3,2047)==-1);
        FT_CHECK(memcmp(ps1ram+DATA-16,before,sizeof(before))==0);
    }
    FT_CHECK(func_8003B4BC(0x7FFFFFFF,-1)==-1);
    FT_CHECK(func_8003B4BC(-1,INT_MIN)==-1);
}
