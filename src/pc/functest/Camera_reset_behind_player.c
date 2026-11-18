/* Asm snapshot model: explicit byte stores/copy plus the shorter circle arc.
 * Strict inequalities preserve ties at half a turn. Signed halfword player
 * coordinates, full source words and all untouched camera/player/global bytes
 * are compared; every masked yaw has both neighbours of the half-turn tie. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include <string.h>
void Camera_reset_behind_player(void);
#define CAM 0xA3950u
#define PLAYER 0xB51B0u
#define GLOBAL 0x98660u
static void wr(u8*p,u32 w){memcpy(p,&w,4);}
static void half(u8*p,s16 w){memcpy(p,&w,2);}
static s16 rh(u8*p){s16 w;memcpy(&w,p,2);return w;}
static void run(u32 seed,u32 current,u32 goal) {
    u8 cam[0x110],want[0x110],pl[0x460],pw[0x460],glob[64],gw[64],count[12],cw[12];
    unsigned i; s32 delta=(s32)goal-(s32)current;
    for(i=0;i<sizeof(cam);i++)cam[i]=(u8)(seed+i*37);
    for(i=0;i<sizeof(pl);i++)pl[i]=(u8)(seed+i*53);
    for(i=0;i<sizeof(glob);i++)glob[i]=(u8)(seed+i*73);
    for(i=0;i<sizeof(count);i++)count[i]=(u8)(seed+i*17);
    half(pl+0x56,(s16)(goal-0x800));
    wr(glob+0x2C,(seed&0xFFFFF000u)|current);
    memcpy(want,cam,sizeof(want));memcpy(pw,pl,sizeof(pw));
    memcpy(gw,glob,sizeof(gw));memcpy(cw,count,sizeof(cw));
    want[9]=2;want[0x12]=0x40;
    memcpy(want+0x70,glob+0x18,16);
    wr(cw+4,0x200);wr(want+0x44,0x200);memcpy(want+0x2C,glob+0x28,4);
    wr(want+0x64,0x96);wr(want+0x4C,0x30);want[0x11]=0xFC;
    wr(want+0x90,(s32)rh(pl+0x14));wr(want+0x94,(s32)rh(pl+0x16)-150);
    wr(want+0x98,(s32)rh(pl+0x18));pw[0x44D]=0;
    memcpy(want+0x34,glob+0x30,4);
    wr(want+0x30,current+(delta>2048?4096:0));
    wr(want+0x48,goal+(delta< -2048?4096:0));
    memcpy(ps1ram+CAM,cam,sizeof(cam));memcpy(ps1ram+PLAYER,pl,sizeof(pl));
    memcpy(ps1ram+GLOBAL,glob,sizeof(glob));memcpy(ps1ram+0x97D28,count,sizeof(count));
    Camera_reset_behind_player();
    FT_CHECK(memcmp(ps1ram+CAM,want,sizeof(want))==0);
    FT_CHECK(memcmp(ps1ram+PLAYER,pw,sizeof(pw))==0);
    FT_CHECK(memcmp(ps1ram+GLOBAL,gw,sizeof(gw))==0);
    FT_CHECK(memcmp(ps1ram+0x97D28,cw,sizeof(cw))==0);
}
void functest_Camera_reset_behind_player(void) {
    static const int delta[]={0,1,2047,2048,2049,4095,-2047,-2048,-2049};
    unsigned cur,j;u32 seed=0x3A264u;
    for(cur=0;cur<4096;cur++)for(j=0;j<sizeof(delta)/sizeof(delta[0]);j++) {
        seed=seed*1664525u+1013904223u;run(seed,cur,(cur+delta[j])&4095);
    }
    for(j=0;j<10000;j++){seed=seed*1664525u+1013904223u;run(seed,seed&4095,(seed>>16)&4095);}
}
