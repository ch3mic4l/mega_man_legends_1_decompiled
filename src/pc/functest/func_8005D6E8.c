/* The asm scans offsets 48,6C,90; a nonzero signed byte and matching +20
 * selects the first row. It decrements the count modulo 32 bits, clears eight
 * words at +0..1C, and preserves +20. Distinct and duplicate ids, all mode-byte
 * encodings, all row combinations, counter underflow and guards are synthetic. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include <string.h>
void func_8005D6E8(void *object);
#define HUD 0xBBD78u
#define COUNT 0x98AF0u
static void wr(u8 *p,u32 w) {memcpy(p,&w,4);}
void functest_func_8005D6E8(void) {
    u8 saved_hud[0xF8], saved_count[12];
    u8 image[0xF8],want[0xF8],counts[12],wc[12];
    static const u32 seeds[]={0,1,0x7FFFFFFF,0xFFFFFFFFu};
    unsigned mode,active,matching,k,j,r;
    memcpy(saved_hud, ps1ram+HUD-16, sizeof(saved_hud));
    memcpy(saved_count, ps1ram+COUNT-4, sizeof(saved_count));
    for(mode=1;mode<256;mode++) for(active=0;active<8;active++)
    for(matching=0;matching<8;matching++) for(k=0;k<4;k++) {
        u8 *objp=ps1ram+((matching&1)?0x1000u:0x87650u);        /* two objects; the rows hold their PS1 addresses */
        u32 obj=PS1_A(objp),remaining=seeds[k];
        int found=-1;
        for(j=0;j<sizeof(image);j++)image[j]=(u8)(j*47+mode);
        for(j=0;j<sizeof(counts);j++)counts[j]=(u8)(j*13+active);
        for(r=0;r<6;r++) {
            unsigned off=16+36*r;
            image[off]=(u8)((r>=2&&r<=4)?((active&(1u<<(r-2)))?mode:0):mode);
            wr(image+off+32, (r>=2&&r<=4&&!(matching&(1u<<(r-2))))?~obj:obj);
        }
        wr(counts+4,remaining);memcpy(wc,counts,sizeof(wc));
        memcpy(want,image,sizeof(want));
        for(r=0;r<3;r++)if((active&(1u<<r))&&(matching&(1u<<r))){found=(int)r;break;}
        if(found>=0){memset(want+16+36*(found+2),0,32);wr(wc+4,remaining-1u);}
        memcpy(ps1ram+HUD-16,image,sizeof(image));memcpy(ps1ram+COUNT-4,counts,sizeof(counts));
        func_8005D6E8(objp);
        FT_CHECK(memcmp(ps1ram+HUD-16,want,sizeof(want))==0);
        FT_CHECK(memcmp(ps1ram+COUNT-4,wc,sizeof(wc))==0);
    }
    memcpy(ps1ram+HUD-16, saved_hud, sizeof(saved_hud));
    memcpy(ps1ram+COUNT-4, saved_count, sizeof(saved_count));
    FT_CHECK(memcmp(ps1ram+HUD-16, saved_hud, sizeof(saved_hud)) == 0);
    FT_CHECK(memcmp(ps1ram+COUNT-4, saved_count, sizeof(saved_count)) == 0);
}
