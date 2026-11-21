/* DATA-OK: synthetic records. Model transcribes 8003450C..800346A8:
 * VSync, rebuild, player lookup, clear count, unsigned n<2 return;
 * timed ordered pair walk with bit-7 class mask and unequal link high bytes.
 * Both timer samples wrap below the 65530 start: 3/19 give masked 9/25.
 * The callee may change either index. Its real third keep argument is retained:
 * zero on the first call and persistent thereafter, a PC-defined stack policy.
 * Wrappers forward outside this fixture. No claim about initial retail residue. */
#include "fullmem.h"
#include "ps1ptr.h"
void Nearobj_collide_pairs(void);
void __real_Nearobj_pick_screen_centre(void);
u32 __real_Nearobj_pick_nearest(u8 *);
void __real_Nearobj_pair_collide(u32 *,u32 *,s16 *);
extern s32 (*ft_scene_vsync)(s32);
static FmImg saved, initial, want, got, control;
static struct {u32 i,j;} pairs[64];
static unsigned np, cursor, step, count, move_mode;
static s16 history[4];
static int active;
static void w32(u8 *p,u32 a,u32 v) {memcpy(p+a,&v,4);}
static u16 r16(const u8 *p,u32 a) {u16 v;memcpy(&v,p+a,2);return v;}
static u32 r32(const u8 *p,u32 a) {u32 v;memcpy(&v,p+a,4);return v;}
static void check_image(void) {fm_save(&got);FT_CHECK(fm_equal(&want,&got));}
static s32 sync_hook(s32 mode) {
    FT_CHECK(mode==1);check_image();
    if(step==0) {step=1;return 65530;}
    if(step==3) {step=4;w32(want.ram,0xD9BF4,9);return 3;}
    FT_CHECK(step==4 && cursor==np);step=5;return 19;
}
void Nearobj_pick_screen_centre(void) {
    if(!active) {__real_Nearobj_pick_screen_centre();return;}
    FT_CHECK(step++==1);w32(want.ram,0xD9BE4,65530);check_image();
    w32(ps1ram,0x988E0,count);w32(want.ram,0x988E0,count);
}
u32 __wrap_Nearobj_pick_nearest(u8 *p) {
    if(!active) return __real_Nearobj_pick_nearest(p);
    FT_CHECK(step++==2);FT_CHECK(p==ps1ram+0xB51B0);check_image();w32(want.ram,0x97D08,0x12345678);w32(want.ram,0x988E0,0);return 0x12345678;
}
void Nearobj_pair_collide(u32 *i,u32 *j,s16 *keep) {
    unsigned k;
    if(!active) {__real_Nearobj_pair_collide(i,j,keep);return;}
    FT_CHECK(step==4 && cursor<np);
    if(cursor>=np)return;
    FT_CHECK(*i==pairs[cursor].i && *j==pairs[cursor].j);
    FT_CHECK(memcmp(keep,history,sizeof(history))==0);
    w32(want.ram,0xD9BF4,9);check_image();
    for(k=0;k<4;++k) keep[k]=history[k]=(s16)(100+cursor*4+k);
    if(move_mode && cursor==0) {++*i;++*j;}
    ++cursor;
}
void functest_Nearobj_collide_pairs(void) {
    unsigned n,mask,mode,k,mutant=0;
    fm_save(&saved);fm_pattern();
    for(n=0;n<=8;++n)for(mask=0;mask<4;++mask)for(mode=0;mode<2;++mode) {
        u32 i=0,j=1;
        count=n;move_mode=mode;np=cursor=step=0;memset(history,0,sizeof(history));
        for(k=0;k<8;++k) {
            u16 flags=(u16)(k<<13);u32 link=(k%3)<<24|0x10000|k;
            memcpy(ps1ram+0xA2F4E + k*12,&flags,2);w32(ps1ram,0xA2F50+k*12,link);
            ps1ram[0x97D00+k]=(u8)(mask==0?0:mask==1?255:mask==2?(1u<<(k&7)):0xA5);
        }
        /* Separate state-machine walk of the asm's branch targets. */
        while(n>=2 && i<n-1) {
            if(j>=n) {++i;j=i+1;continue;}
            {unsigned ci=r16(ps1ram,0xA2F4E + i*12)>>13,cj=r16(ps1ram,0xA2F4E + j*12)>>13;
             int hit=(ps1ram[0x97D00+ci] & (0x80u>>cj))!=0;
             int different=(r32(ps1ram,0xA2F50+i*12)>>24)!=(r32(ps1ram,0xA2F50+j*12)>>24);
             if(hit && different) {pairs[np].i=i;pairs[np++].j=j;if(mode && np==1) {++i;++j;}}
             if(hit && !different) ++mutant; /* dropping high-byte test calls spuriously */
            }
            ++j;
        }
        fm_save(&initial);fm_copy(&want,&initial);
        active=1;ft_scene_vsync=sync_hook;
        Nearobj_collide_pairs();active=0;ft_scene_vsync=NULL;
        w32(want.ram,0x97D08,0x12345678);w32(want.ram,0x988E0,0);
        if(n>=2) {w32(want.ram,0xD9BF4,9);w32(want.ram,0xD9BF8,25);}
        FT_CHECK(step==(n<2?3u:5u));FT_CHECK(cursor==np);check_image();
    }
    FT_CHECK(mutant>0);fm_copy(&control,&got);
    {unsigned runs=0;FT_CHECK(fm_far_controls(&want,&got,&control,&runs)==2 && runs==2);}
    FT_CHECK(fm_cmp("Nearobj_collide_pairs","C",&want,&got)==0);fm_load(&saved);
}
