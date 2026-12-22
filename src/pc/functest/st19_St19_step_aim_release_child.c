/* DATA-OK: byte-offset reference derived from the original instruction sequence. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "plwork.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st19__St19_step_aim_release_child(u8 *);
/* St19_update_linked_part dispatches St19_linked_part_aim_handlers through this type in st19/near_actors_and_gun_foes.c. */
typedef void StgRawFn(u8 *);
_Static_assert(FT_SAME_TYPE(st19__St19_step_aim_release_child, StgRawFn), "st19 body-part dispatch signature");
#define REC 0x1e0000u
#define CHILD 0x1e1000u
static StgRec *parent, *child, *redirect, *bearing_child;
static PL_WORK *player;
static int side, cone, allocation, nc, na, nm, nt, nb, np, mutate_yaw, overlap;
static s16 get16(const u8 *p, int i) { s16 x; memcpy(&x,p+i,2); return x; }
static void put16(u8 *p,int i,u16 x) { memcpy(p+i,&x,2); }
static void put32(u8 *p,int i,u32 x) { memcpy(p+i,&x,4); }
static s32 turn(SVECTOR *a, SVECTOR *b, s16 base, s32 limit) {
    FT_CHECK(limit == 32 && b == (SVECTOR *)&player->pos);
    FT_CHECK(a == (SVECTOR *)&parent->pos || a == &parent->f180[side]);
    FT_CHECK(base == (a == (SVECTOR *)&parent->pos ? 0x345 : -130));
    if (mutate_yaw) parent->f56 = 0x100;
    nt++; return 13;
}
static s32 bear(SVECTOR *a, SVECTOR *b) {
    FT_CHECK(a == &parent->f180[side] && b == (SVECTOR *)&(bearing_child ? bearing_child : child)->pos); nb++; return -130;
}
static s32 cone_hook(VECTOR *a, s32 b, s32 c, VECTOR *d, s32 e, s32 f) {
    FT_CHECK(a == (VECTOR *)((u8 *)parent + 0x1C /* PS1-layout */) && b == ((mutate_yaw ? 0x100 : 0x345) + 13) && c == 0x400);
    FT_CHECK((void *)d == (void *)&player->fix && e == player->rot.y && f == 0x800); nc++; return cone;
}
static u8 *alloc_hook(void) { na++; return allocation ? (u8 *)child : NULL; }
static VECTOR *matrix_hook(MATRIX *m, SVECTOR *v, VECTOR *out) {
    FT_CHECK(m == (MATRIX *)((u8 *)parent + 0x1e8 /* PS1-layout */ + side * 32));
    FT_CHECK(v == (SVECTOR *)&child->pos && out == (VECTOR *)((u8 *)child + 0x1C /* PS1-layout */));
    FT_CHECK(v->vx == (side == 2 ? -0x400 : 0x400) && v->vy == 0x11e0 && v->vz == -0x160);
    out->vx = -31; out->vy = 70000; out->vz = overlap ? (s32)PS1_A(child) : 24;
    if (redirect) put32((u8 *)parent, 0x310, PS1_A(redirect));
    nm++; return out;
}
static long long pitch_hook(int k, long long a, long long b, long long c) {
    FT_CHECK(k == FTG_CA4 && (void *)(intptr_t)a == &parent->f180[side] && (void *)(intptr_t)b == &player->pos);
    FT_CHECK(((uint64_t)c >> 16) == 32); np++; return -7;
}
void functest_st19_St19_step_aim_release_child(void) {
    u8 sp[sizeof(StgRec)], sc[sizeof(StgRec)], wp[sizeof(StgRec)], wc[sizeof(StgRec)];
    FtTurn *ot = ft_hook_Bearing_step_yaw; FtBearing *ob = ft_hook_Bearing_between_svec;
    FtCone *oc = ft_hook_Bearing_in_opposed_windows_vec; FtAlloc *oa = ft_hook_Pool_take_class60_actor;
    FtApplyMatrix *om = ft_hook_ApplyMatrix; FtGenHook *op = ft_gen_hook;
    int s, active, flag, delay, ready, allowed, allocated, timer, pitch;
    parent = (StgRec *)(ps1ram+REC); child = (StgRec *)(ps1ram+CHILD); player = (PL_WORK *)Player_work;
    memcpy(sp,parent,sizeof sp); memcpy(sc,child,sizeof sc);
    ft_hook_Bearing_step_yaw=turn; ft_hook_Bearing_between_svec=bear; ft_hook_Bearing_in_opposed_windows_vec=cone_hook;
    ft_hook_Pool_take_class60_actor=alloc_hook; ft_hook_ApplyMatrix=matrix_hook; ft_gen_hook=pitch_hook;
    for (s=0;s<2;s++) for(active=0;active<2;active++) for(flag=0;flag<2;flag++) for(delay=0;delay<2;delay++)
    for(ready=0;ready<2;ready++) for(allowed=0;allowed<2;allowed++) for(allocated=0;allocated<2;allocated++)
    for(timer=0;timer<3;timer++) for(pitch=0;pitch<3;pitch++) {
        int exists, attempted, i; s16 vals[3] = {-100, 30000, -30000};
        memset(parent,0,sizeof *parent); memset(child,0,sizeof *child); side=s?4:2;
        parent->f0B=s; parent->f56=0x345; parent->f334=timer == 2 ? -32768 : timer ? 2 : 0;
        ((u8 *)parent)[0x34a]=active; ((u8 *)parent)[0x34d]=flag?1:0; ((u8 *)parent)[0x34e]=delay; /* PS1-layout */
        put32((u8 *)parent,0x310,PS1_A(child));
        for(i=0;i<3;i++) put16((u8 *)parent,0x180+side*8+i*2,(u16)vals[i]);
        put16((u8 *)parent,0x32e + side,pitch==0?0:pitch==1?0xc00:0xc01);
        child->f0C=ready?1:0; cone=allowed; allocation=allocated; nc=na=nm=nt=nb=np=0;
        memcpy(wp,parent,sizeof wp); memcpy(wc,child,sizeof wc);
        attempted=!timer && !active && (s || allowed); exists=flag || (attempted && allocated);
        if(timer) put16(wp,0x334,timer == 2 ? 0x7fff : 1);
        else {
            wp[0x34d] |= 8;
            if (!active && !s) put16(wp,0x56,(0x345+13)&0xfff);
            if(attempted && allocated) { wc[0]=1; wc[2]=2; wc[4]=0; wc[3]=0; wc[13]=2; wp[0x34e]=10; wp[0x34d]|=1; }
            if(exists) {
                s32 offs[3]={-31,70000,24};
                for(i=0;i<3;i++) { u16 v=(u16)(vals[i]+offs[i]); put16(wc,0x14+i*2,v); put32(wc,0x1c+i*4,(u32)v<<16); }
                if(!active) wp[0x34a]=1;
                else {
                    put16(wp,0x56,(get16(wp,0x56)+13)&0xfff);
                    if(pitch!=1) put16(wp,0x32e + side,(get16(wp,0x32e + side)-7)&0xfff);
                    if(ready && delay) wp[0x34e]--;
                    else if(ready) { put16(wc,0x64,(u16)-130); wc[12]-=0x80; wp[0x34a]=0;
                        if(s) { put16(wp,0x334,300); wp[0x349]=1; wp[0x0b]=0; }
                        else { wp[0x0b]=1; wp[0x34e]=10; } wp[0x34d]&=0xfe;
                    }
                }
            }
        }
        st19__St19_step_aim_release_child((u8 *)parent);
        FT_CHECK(memcmp(parent,wp,sizeof wp)==0); FT_CHECK(memcmp(child,wc,sizeof wc)==0);
        FT_CHECK(nc==(!timer && !active && !s)); FT_CHECK(na==attempted);
        FT_CHECK(nm==(!timer && exists)); FT_CHECK(nt==(!timer && !active && !s)+(!timer && exists && active));
        FT_CHECK(np==(!timer && exists && active)); FT_CHECK(nb==(!timer && exists && active)*(1+(ready && !delay)));
    }
    /* The first turn callback may change yaw; the assembly reloads it. */
    memset(parent, 0, sizeof *parent); parent->f56 = 0x345;
    side = 2; cone = 0; mutate_yaw = 1;
    st19__St19_step_aim_release_child((u8 *)parent);
    FT_CHECK(parent->f56 == 0x10d);
    mutate_yaw = 0;
    /* ApplyMatrix may change the child address: subsequent loads must use the new one. */
    {
        StgRec *other = (StgRec *)(ps1ram + 0x1e2000u);
        u8 saved_other[sizeof(StgRec)];
        memcpy(saved_other, other, sizeof saved_other);
        memset(parent, 0, sizeof *parent); memset(child, 0, sizeof *child); memset(other, 0, sizeof *other);
        parent->f0B = 1; ((u8 *)parent)[0x34d] = 1; /* PS1-layout */
        put32((u8 *)parent, 0x310, PS1_A(child)); side = 4; allocation = 0; redirect = other;
        other->f1C = 11; other->f20 = 22; other->f24 = 33;
        parent->f180[4].vx = 100; parent->f180[4].vy = 200; parent->f180[4].vz = 300;
        st19__St19_step_aim_release_child((u8 *)parent);
        FT_CHECK(other->pos.x == 111 && other->pos.y == 222 && other->pos.z == 333);
        FT_CHECK(other->f1C == 111 * 65536 && other->f20 == 222u * 65536 && other->f24 == 333u * 65536);
        FT_CHECK(child->pos.x == 0x400 && child->f1C == -31 && child->f20 == 70000 && child->f24 == 24);
        FT_CHECK(((u8 *)parent)[0x34a] == 1); /* PS1-layout */
        redirect = NULL; memcpy(other, saved_other, sizeof saved_other);
    }
    /* An overlapping child's fixed-z store changes the pointer at parent+0x310. */
    {
        StgRec *ordinary = child;
        u8 saved_zero = ps1ram[12];
        memset(parent, 0, sizeof *parent); parent->f0B = 1;
        ((u8 *)parent)[0x34a] = 1; ((u8 *)parent)[0x34d] = 1; /* PS1-layout */
        child = (StgRec *)((u8 *)parent + 0x2ec); /* PS1-layout */
        put32((u8 *)parent, 0x310, PS1_A(child));
        parent->f180[4].vz = 0x7d14;
        side = 4; ps1ram[12] = 0; overlap = 1; bearing_child = (StgRec *)ps1ram;
        st19__St19_step_aim_release_child((u8 *)parent);
        FT_CHECK(memcmp((u8 *)parent + 0x310 /* PS1-layout */, "\0\0\0\200", 4) == 0);
        overlap = 0; bearing_child = NULL; child = ordinary; ps1ram[12] = saved_zero;
    }
    ft_hook_Bearing_step_yaw=ot; ft_hook_Bearing_between_svec=ob; ft_hook_Bearing_in_opposed_windows_vec=oc;
    ft_hook_Pool_take_class60_actor=oa; ft_hook_ApplyMatrix=om; ft_gen_hook=op;
    memcpy(parent,sp,sizeof sp); memcpy(child,sc,sizeof sc);
}
