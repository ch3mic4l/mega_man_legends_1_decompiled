/* Original asm emits five-word sprites from the least significant decimal
 * digit, using signed division truncated toward zero. Its two zero flags act
 * on the remaining value, not the digit. Model uses a wider quotient, keeps
 * the incoming address segment in the returned cursor, and compares guards. */
#include "functest.h"
#include "common.h"
#include "gamehelpers.h"
#include "runtime.h"
#include "memmap.h"
#include "tagword.h"
#include <limits.h>
#include <stdint.h>
#include <string.h>
#define PACKETS 0x124000u
#define SIZE (255*20+32)
static void wr(u8 *p,u32 w){memcpy(p,&w,4);}
void functest_Start_pair_digits_draw(void) {
    static const s32 values[]={0,1,9,10,100,101,1000,1000000000,INT_MAX,-1,-9,-10,-101,INT_MIN};
    static const u32 segments[]={PS1_KSEG0_BASE,PS1_KSEG1_BASE};
    u8 before[SIZE],want[SIZE];
    unsigned width,flags,v,seg,j;
    for(width=0;width<256;width++) for(flags=0;flags<4;flags++)
    for(v=0;v<sizeof(values)/sizeof(values[0]);v++) for(seg=0;seg<2;seg++) {
        u32 prim=segments[seg]|PACKETS, cursor=prim,xy=0xFFFFFFFCu+width;
        s32 opts=(s32)(0x76540000u | width | (flags*256));
        int64_t value=values[v];
        int i;
        for(j=0;j<SIZE;j++)before[j]=(u8)(j*37+width+v);
        memcpy(want,before,SIZE);
        for(i=(int)width-1;i>=0;i--) {
            int64_t q=value/10,r=value-q*10;
            int omit=(value==0 && (flags&1) && ((unsigned)i!=width-1 || (flags&2)));
            if(!omit) {
                unsigned off=16+(cursor-prim);
                wr(want+off,tw_make(4,cursor+20));
                wr(want+off+4,0x64808080u);
                wr(want+off+8,xy+(u32)i*7);
                wr(want+off+12,0x3E82C000u|(u32)(r*8));
                wr(want+off+16,0x80006u);cursor+=20;
            }
            value=q;
        }
        memcpy(ps1ram+PACKETS-16,before,SIZE);
        FT_CHECK(Start_pair_digits_draw(prim,xy,values[v],opts)==cursor);
        FT_CHECK(memcmp(ps1ram+PACKETS-16,want,SIZE)==0);
    }
    /* No-digit and suppressed-zero calls never touch the supplied address. */
    FT_CHECK(Start_pair_digits_draw(0xDEADBEEFu,0,INT_MIN,0)==0xDEADBEEFu);
    FT_CHECK(Start_pair_digits_draw(0xDEADBEEFu,0,0,0x301)==0xDEADBEEFu);
}
