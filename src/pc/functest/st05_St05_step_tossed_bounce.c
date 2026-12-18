/* DATA-OK: offsets and branch cases from the target's instructions. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st05__St05_step_tossed_bounce(StgRec *);
#define REC 0x1f0000u
#define FX 0x1f1000u
#define PLAYER 0x0b51b0u
#define TABLE 0x1318b8u
#define MUSIC 0x098788u
#define FADE 0x0ad146u
#define P(n) ((long long)(intptr_t)(ps1ram + (n)))
typedef struct { int kind; long long a,b,c; } Event;
static Event expected[32], actual[32];
static int ne, na, hit_value, fx_present;
static void event(Event *log, int *n, int kind, long long a, long long b, long long c) {
    if (*n < 32) { log[*n].kind=kind; log[*n].a=a; log[*n].b=b; log[*n].c=c; }
    ++*n;
}
static long long hook(int k, long long a, long long b, long long c) {
    event(actual, &na, k,a,b,c);
    return k == FTG_B414 ? hit_value : 0;
}
static long long debris(int k, long long a, long long b, long long c) {
    event(actual, &na, k,a,b,c);
    if (k == FTG_RCOS) return 2048;
    if (k == FTG_RSIN) return -1024;
    return fx_present ? P(FX) : 0;
}
static void sound(s16 id, void *pos) { event(actual, &na, 10000, id,(long long)(intptr_t)pos,0); }
static u16 h(const u8 *p) { u16 v; memcpy(&v,p,2); return v; }
static u32 w(const u8 *p) { u32 v; memcpy(&v,p,4); return v; }
static void sh(u8 *p,u16 v) { memcpy(p,&v,2); }
static void sw(u8 *p,u32 v) { memcpy(p,&v,4); }
#define E(k,a,b,c) event(expected,&ne,(k),(a),(b),(c))
static void model(u8 *r, u8 *fx, u8 *player, u8 *scratch, u8 *fade, int music) {
    /* PS1-layout: record state at +0x0F. */
    int state=(s8)r[15], count;
    if (state == 0) {
        /* PS1-layout: player +0x56/+0xBD; record +0x0E/+0x0F and +0x44..0x4E. */
        E(FTG_DA8C,0x42,0,0); E(FTG_22A8,P(REC),0x16,0);
        E(FTG_RCOS,(s16)h(player+0x56),0,0); sh(r+0x48,(u16)-512);
        E(FTG_RSIN,(s16)h(player+0x56),0,0); sh(r+0x44,256);
        sh(r+0x4e,0x80); r[14]=0; sh(r+0x46,h(ps1ram+TABLE)); r[15]++;
        player[0xbd] |= 0x20; E(FTG_1D854,0x10,0,0); E(FTG_1E3F0,3,0,0); sh(fade,100);
    /* PS1-layout: record state at +0x0F. */
    } else if (state == 1 && !music) { E(FTG_A008,11,0,0); r[15]++; }
    /* PS1-layout: record state at +0x0F. */
    if ((s8)r[15] != 0) {
        /* PS1-layout: record +0x1C..0x24 and +0x44..0x56. */
        sh(r+0x54,h(r+0x54)+0x200); sh(r+0x56,h(r+0x56)+0x100);
        E(FTG_2538,P(REC),0,0); E(FTG_33A28,P(REC),0,0); sh(scratch,h(r+0x54)); E(FTG_346C,P(REC),0,0);
        sh(r+0x46,h(r+0x46)+h(r+0x4e));
        sw(r+0x1c,w(r+0x1c)+((u32)(s32)(s16)h(r+0x44)<<12));
        sw(r+0x24,w(r+0x24)+((u32)(s32)(s16)h(r+0x48)<<12));
        sw(r+0x20,w(r+0x20)+((u32)(s32)(s16)h(r+0x46)<<12));
        E(FTG_30150,P(REC+0x1c),P(REC+0x14),0);
    }
    E(FTG_B414,P(REC),0,0);
    if (hit_value) {
        E(10000,0x129,P(REC+0x14),0);
        if (hit_value & 0x1000) {
            /* PS1-layout: record count at +0x0E. */
            count=(s8)r[14]; r[14]=(u8)(count+1);
            if (count >= 2) {
                /* PS1-layout: record motion at +0x44..0x54. */
                sh(r+0x44,0); sh(r+0x46,0); sh(r+0x48,0); sh(r+0x4c,0); sh(r+0x4e,0); sh(r+0x50,0); sh(r+0x54,0); return;
            }
            /* PS1-layout: record count +0x0E and motion +0x44..0x48. */
            sh(r+0x46,h(ps1ram+TABLE+2*(s8)r[14]));
            sh(r+0x48,(s16)h(r+0x48)>>2); sh(r+0x44,(s16)h(r+0x44)>>2);
            E(FTG_31618,0,0,0);
            /* PS1-layout: effect +0..3/+0x1C..0x20 and record position +0x14..0x18. */
            if (fx_present) { fx[0]=1; fx[2]=0x83; fx[3]=0; sh(fx+0x1c,h(r+0x14)); sh(fx+0x1e,h(r+0x16)); sh(fx+0x20,h(r+0x18)); }
        }
        E(FTG_4AC8C,P(REC+0x44),hit_value,0);
    }
    /* PS1-layout: record +0x0E/+0x0F and player +0xBD. */
    if ((s8)r[14]>=3 && (s8)r[15]>=2) { E(FTG_DA8C,0x642,0,0); player[0xbd]&=0xdf; }
}
void functest_st05_St05_step_tossed_bounce(void) {
    u8 saved_r[0x180], saved_fx[0x48], saved_pl[0x100], saved_table[0x200], saved_fade[2], saved_music, saved_scratch[2];
    u8 r[0x180], fx[0x48], pl[0x100], fade[2], scratch[2];
    u8 *sp=(u8 *)MEMMAP_PTR(SCRATCHPAD(0x128));
    static const int states[]={0,1,2,0xff}, counts[]={0,1,2,3,0xfd}, hits[]={0,1,0x1000,0x1001};
    unsigned a,b,c,d,i;
    memcpy(saved_r,ps1ram+REC,sizeof r); memcpy(saved_fx,ps1ram+FX,sizeof fx); memcpy(saved_pl,ps1ram+PLAYER,sizeof pl);
    memcpy(saved_table,ps1ram+TABLE-0x100,sizeof saved_table); memcpy(saved_fade,ps1ram+FADE,2); saved_music=ps1ram[MUSIC]; memcpy(saved_scratch,sp,2);
    for (i=0;i<sizeof saved_table;i++) ps1ram[TABLE-0x100+i]=(u8)(i*17+3);
    ft_gen_hook=hook; ft_st05_collision_wrap=1; ft_hook_debris=debris; ft_hook_Sound_queue_command_at=sound;
    for(a=0;a<4;a++) for(b=0;b<5;b++) for(c=0;c<4;c++) for(d=0;d<2;d++) {
        for(i=0;i<sizeof r;i++) r[i]=(u8)(i*13+a*17+b*7);
        for(i=0;i<sizeof fx;i++) fx[i]=(u8)(i*9+31);
        for(i=0;i<sizeof pl;i++) pl[i]=(u8)(i*3+19);
        r[15]=states[a]; r[14]=counts[b]; hit_value=hits[c]; fx_present=d;
        fade[0]=11; fade[1]=12; scratch[0]=13; scratch[1]=14;
        memcpy(ps1ram+REC,r,sizeof r); memcpy(ps1ram+FX,fx,sizeof fx); memcpy(ps1ram+PLAYER,pl,sizeof pl);
        memcpy(ps1ram+FADE,fade,2); memcpy(sp,scratch,2); ps1ram[MUSIC]=d;
        ne=na=0; model(r,fx,pl,scratch,fade,d); st05__St05_step_tossed_bounce((StgRec *)(ps1ram+REC));
        FT_CHECK(ne==na); for(i=0;i<(unsigned)ne && i<32 && i<(unsigned)na;i++) FT_CHECK(expected[i].kind==actual[i].kind && expected[i].a==actual[i].a && expected[i].b==actual[i].b && expected[i].c==actual[i].c);
        FT_CHECK(memcmp(r,ps1ram+REC,sizeof r)==0); FT_CHECK(memcmp(fx,ps1ram+FX,sizeof fx)==0);
        FT_CHECK(memcmp(pl,ps1ram+PLAYER,sizeof pl)==0); FT_CHECK(memcmp(fade,ps1ram+FADE,2)==0); FT_CHECK(memcmp(scratch,sp,2)==0);
    }
    ft_st05_collision_wrap=0; ft_gen_hook=NULL; ft_hook_debris=NULL; ft_hook_Sound_queue_command_at=NULL;
    memcpy(ps1ram+REC,saved_r,sizeof r); memcpy(ps1ram+FX,saved_fx,sizeof fx); memcpy(ps1ram+PLAYER,saved_pl,sizeof pl);
    memcpy(ps1ram+TABLE-0x100,saved_table,sizeof saved_table); memcpy(ps1ram+FADE,saved_fade,2); ps1ram[MUSIC]=saved_music; memcpy(sp,saved_scratch,2);
}
