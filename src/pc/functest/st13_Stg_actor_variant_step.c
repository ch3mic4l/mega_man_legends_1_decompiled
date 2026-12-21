/* DATA-OK: synthetic fixtures and hand-read asm offsets/constants only.
 * Oracle: asm/us/ovl/st13/nonmatchings/objects_and_actors/Stg_actor_variant_step.s,
 * 2324 B. Raw byte/halfword operations below track its blocks: hit probe and
 * counters; lethal/threshold/light hits; unsigned-distance AI selection; handler;
 * sound priority and ground gate; variant-2 hide; center and optional paired
 * transformed effects; final draw. No production function supplies expectations.
 * Boundaries: signed life, signed countdown wrap, timer zero/one, unsigned
 * distances 0x1e847/0x80000 and neighbors, descriptor threshold equality,
 * damage's low-24 and force bit, both bearing halves, both cone outcomes,
 * animation 1 gate, flag masks and all nine valid handler indices.
 * Scripts alter fields at collision/handler/sound/ground/effect boundaries so
 * post-call reloads and call/store order are compared, not just end values.
 */
#include "ftcover3_model.h"
#include "psyq/libgpu.h"
void __real_st13__Stg_actor_variant_step(StgRec *);
enum { KH=FTG_N+40, KS=FTG_N+41, KC=FTG_N+42, KB=FTG_N+43,
       KT=FTG_N+44, KG=FTG_N+45, KE=FTG_N+46, KM=FTG_N+47 };
static s32 collision, cone_result, bearing;
static void effects(int k) {
    u8 *r=ram+REC;
    /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
    if(script==1 && k==KH) { r[9]=6;r[0xa6]=12;r[0xca]|=2; }
    if(script==2 && k==KG) { r[3]=2;r[0]=2;wh(r+0x15e,0x8000);r[0x66]=0; }
    if(script==3 && k==KE) { r[0xca]&=0xfd;r[3]=0;r[0]|=2; }
    if(script==4 && k==KS) { r[9]=8;r[0xca]^=0x82; }
    if(script==5 && k==FTG_3648C) { ww(r+0x350,0x20000001);r[9]=1; }
    if(script==6 && k==KH) { r[9]=0;r[3]=2;r[0xa6]=8;r[0xca]&=0xfd; }
    if(k==KG) r[0x98]^=0x63;
    if(k==KE) r[0x350]^=0x59;
}
static long long gen(int k,long long a,long long b,long long c) {
    if(k==FTG_3648C) E(k,off((void*)(intptr_t)a),off((void*)(intptr_t)b),0);
    else E(k,off((void*)(intptr_t)a),b,c);
    return k==FTG_3648C?collision:0;
}
static void snd(s16 id,void *p) { E(KS,id,off(p),0); }
static s32 cone(VECTOR*a,s32 b,s32 c,VECTOR*d,s32 e,s32 f) {
    ev(KC,off(a),b,c,off(d),e,f,0,0,0);return cone_result;
}
static s32 bear(void*a,u8*b,s16 c,s32 d) { ev(KB,off(a),off(b),c,d,0,0,0,0,0);return bearing; }
static s32 turn(SVECTOR*a,SVECTOR*b,s16 c,s32 d) { ev(KT,off(a),off(b),c,d,0,0,0,0,0);return 0; }
static void ground(StgRec*r) { E(KG,off(r),0,0); }
static s32 effect(u8*a,s32 b,s32 c,s32 d,s32 e,u8*f,s32 g,s32 h,s32 i) {
    ev(KE,off(a),b,c,d,e,off(f),g,h,i);return -19;
}
static VECTOR *matrix(MATRIX*m,SVECTOR*v,VECTOR*out) {
    ev(KM,off(m),v->vx,v->vy,v->vz,0,0,0,0,0);
    out->vx=0x12345;out->vy=-0x23456;out->vz=0x34567;return out;
}
static void h0(StgRec*r) { E(KH,off(r),0,0); }
static void h1(StgRec*r) { E(KH,off(r),1,0); }
static void h2(StgRec*r) { E(KH,off(r),2,0); }
static void h3(StgRec*r) { E(KH,off(r),3,0); }
static void h4(StgRec*r) { E(KH,off(r),4,0); }
static void h5(StgRec*r) { E(KH,off(r),5,0); }
static void h6(StgRec*r) { E(KH,off(r),6,0); }
static void h7(StgRec*r) { E(KH,off(r),7,0); }
static void h8(StgRec*r) { E(KH,off(r),8,0); }
static const Ps1FnEntry ent[]={
    {HA+0x000,(void(*)(void))h0},
    {HA+0x100,(void(*)(void))h1},
    {HA+0x200,(void(*)(void))h2},
    {HA+0x300,(void(*)(void))h3},
    {HA+0x400,(void(*)(void))h4},
    {HA+0x500,(void(*)(void))h5},
    {HA+0x600,(void(*)(void))h6},
    {HA+0x700,(void(*)(void))h7},
    {HA+0x800,(void(*)(void))h8}};
static const char *const names[]={"ftcover3_h0","ftcover3_h1","ftcover3_h2","ftcover3_h3","ftcover3_h4","ftcover3_h5","ftcover3_h6","ftcover3_h7","ftcover3_h8"};
static const Ps1FnTable table={ent,names,9,NULL,0};
static void sound(int id) { E(KS,id,REC+0x14,0); }
/* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
static void anim(u8 *r,int id) { r[0xac]=id;E(FTG_22A8,REC,id,0); }
static int window(u8 *r) { ev(KC,REC+0x1c,sh(r+0x56),0x400,PL+0x1c,sh(ram+PL+0x56),0x400,0,0,0);return cone_result; }
static void approach(u8 *r) {
    /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
    r[9]=3;r[10]=r[3]==2?5:0;
    if(branch(0, !!(r[3]==2))) r[0x64]=r[0x65]=r[0x66]=0;
    wh(r+0x382,0x80);
}
static void idle(u8 *r) {
    /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
    r[9]=0;r[10]=6;
    if(branch(1, !!(!(r[0xca]&0x80)))) {r[0xcb]=0;r[0xca]|=0x80;}
    wh(r+0x382,0x10);
}
static void model(void) {
    u8 *r=ram+REC;u32 dmg,j;int v;
    /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
    r[0xca]&=0xf7;E(FTG_3648C,REC+0x368,REC,0);
    if(branch(2, !!(collision))) r[0xca]|=8;
    if(branch(3, !!(r[0x1dd]))) r[0x1dd]--;
    if(branch(4, !!(rh(r+0x1d8)))) wh(r+0x1d8,rh(r+0x1d8)-1u);
    dmg=rd(r+0x350)&PSX_TAG_ADDR_MASK;
    if(branch(5, !!(dmg))) {
        /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
        if(branch(6, !!(r[9]==1))) r[0x1dc]++;
        wh(r+0xb2,rh(r+0x6e));wh(r+0x6e,rh(r+0x6e)-dmg);wh(r+0x1d8,rh(r+0x1d8)+dmg);
        if(branch(7, !!(sh(r+0x6e)<=0))) {r[9]=7;r[0xca]&=0xfd;goto dispatch;}
        wh(r+0x15e,0x7fff);
        if(branch(8, !!(branch(32, !!((!(r[0xca]&16) && rh(r+0x1d8)>=ram[(rd(ram+(rd(ram+0x98844)&0x1fffff)+4*r[2])&0x1fffff)+9]))) || branch(33, !!((rd(r+0x350)&0x20000000)))))) {
            /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
            if(branch(9, !!(r[9]==5))) goto dispatch;
            sound(0xa2);r[0xca]=(r[0xca]|16)&0xdf;wh(r+0x1d8,0);r[0x1dc]=0;r[0x1dd]=30;r[9]=6;
            ev(KB,REC+0x14,REC+0x358,sh(r+0x56),0,0,0,0,0,0);
            wh(r+0x44,0xc0);wh(r+0x46,0xff40);r[0xca]&=0xfd;wh(r+0x56,((u32)bearing+0x800)&0xfff);
            r[10]=branch(59, ((u32)bearing>>16)!=0);anim(r,r[10]?10:8);
        } else {
            sound(0xa0);
            /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
            if(branch(10, !!(r[0x1dd]))) {
                /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
                if(branch(11, !!(branch(34, !!(r[0x1dc]==2)) && branch(35, !!(r[9]!=5))))) {r[9]=5;r[10]=0;anim(r,6);r[0xca]|=0x40;}
            } else {
                /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
                r[0x1dd]=30;r[0x1dc]=0;
                if(branch(12, !!(branch(36, !!(!window(r))) && branch(37, !!(r[9]!=8))))) {r[9]=6;r[10]=4;ev(KT,REC+0x14,PL+0x14,sh(r+0x56),sh(r+0x382),0,0,0,0,0);anim(r,13);}
            }
        }
    } else {
        /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
        if(branch(13, !!(branch(38, !!((u32)(r[9]-2u)<2)) || branch(39, !!((u32)(r[9]-4u)<2)) || branch(40, !!((r[0xca]&16))) || branch(41, !!(r[9]==8))))) goto dispatch;
        if(branch(14, !!((s8)r[0x386]))) r[0x386]--;
        if(branch(15, !!(r[0xca]&8))) {
            /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
            if(branch(16, !!(r[9]!=1))) {
                if(branch(17, !!(window(r)))) {
                    /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
                    if(branch(18, !!(rd(r+0x80)>0x80000))) {r[9]=1;r[10]=0;}
                    else if(branch(19, !!(branch(42, !!(rd(r+0x80)<=0x1e847)) && branch(43, !!(r[0x386]==0))))) approach(r);
                    else { idle(r);if(branch(20, !!(branch(44, !!(r[3]!=2)) && branch(45, !!(!(r[0xca]&1)))))) {r[9]=4;r[0xca]=(r[0xca]|3)&0x7f;anim(r,5);} }
                } else {
                    idle(r);
                    /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
                    if(branch(21, !!(branch(46, !!(rd(r+0x80)<=0x1e847)) && branch(47, !!(r[0x386]==0))))) {approach(r);r[0xca]&=0x7f;}
                }
            }
            /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
            if(branch(22, !!(branch(48, !!((rd(r+8)&0xffff00)==0x60000)) && branch(49, !!(r[0xac]!=1))))) anim(r,1);
        } else if(branch(23, !!(branch(50, !!(r[9]==0)) && branch(51, !!(r[10]==6))))) {wh(r+0x44,0x50);r[10]=0;r[15]=0;r[0x385]=0x78;r[0x384]=0;r[0xca]&=0x7e;}
    }
 dispatch:
    /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
    E(KH,REC,(rd(ram+0x118490+4*r[9])-HA)/0x100,0);
    if(branch(24, !!(r[0xa6]&4))) sound(0x159);else if(branch(25, !!(r[0xa6]&8))) sound(0x15a);
    if(branch(26, !!(branch(52, !!(r[9]!=5)) && branch(53, !!(r[9]!=6)) && branch(54, !!(r[9]!=7))))) E(KG,REC,0,0);
    v=0;
    if(branch(27, !!(r[3]==2))) {if(branch(28, !!(branch(55, !!((rh(r+0x15e)&0x8000))) && branch(56, !!((s8)r[0x66]==0))))) r[0]&=0xfd;if(branch(29, !!(!(r[0]&2)))) v=0x80;}
    memcpy(r+0x348,r+0x180,8);
    ev(KE,REC+0x348,0x50,0,0x8000,r[1],REC+0x350,(s32)(s8)r[0x73]|0x04080000,0x800000,v);
    if(branch(30, !!(r[0xca]&2))) for(j=0;j<2;j++) {
        ev(KM,REC+0x228+j*0x40,0,0x4d0,-0x20,0,0,0,0,0);
        /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
        wh(r+0x348,rh(r+0x190+j*0x10)+0x12345);wh(r+0x34a,rh(r+0x192+j*0x10)-0x23456);wh(r+0x34c,rh(r+0x194+j*0x10)+0x34567);
        ev(KE,REC+0x348,0x28,0,0x8000,r[1],REC+0x360,rh(r+0xc8)|0x05080000,0,0x80);
    }
    /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
    if(branch(31, !!(branch(57, !!(r[3]!=2)) && branch(58, !!((r[0]&2)))))) E(FTG_C8CC,REC,0xa0,0x200);
}
void functest_st13_Stg_actor_variant_step(void) {
    static const u8 flags[]={0,1,2,3,0x10,0x80,0x82,0xff};
    static const u32 dist[]={0,0x1e847,0x1e848,0x80000,0x80001,0xffffffff};
    static const u32 hits[]={1,2,0x20000001,PSX_TAG_ADDR_MASK};
    unsigned n,i,suite;
    start();pc_r4_install(&table);ft_gen_hook=gen;ft_st1a_wrap=1;
    ft_hook_Sound_queue_command_at=snd;ft_hook_Bearing_in_opposed_windows_vec=cone;
    ft_hook_Bearing_turn_quadrant=bear;ft_hook_Bearing_step_yaw=turn;
    ft_hook_st13_ground_follow=ground;ft_hook_Nearobj_append_single=effect;ft_hook_ApplyMatrix=matrix;
    ww(initial+0x98844,PS1_KSEG0_BASE+0x120000);
    for(i=0;i<4;i++) {ww(initial+0x120000+4*i,PS1_KSEG0_BASE+0x120100+i*16);initial[0x120109+i*16]=(u8[]){0,1,2,255}[i];}
    for(i=0;i<9;i++) ww(initial+0x118490+4*i,HA+0x100*i);
    for(suite=0;suite<2;suite++)for(n=0;n<(suite?15552u:10368u);n++) {
        unsigned q=n;u8 *r=initial+REC;
        for(i=0;i<0x600;i++) r[i]=(u8)(i*29+n*17+(n>>5));
        /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
        r[9]=q%9;q/=9;r[0xca]=flags[q%8];q/=8;
        r[3]=(q%2)?2:0;q/=2;collision=(q%2)?-1:0;q/=2;
        r[0x386]=(u8[]){0,1,128}[q%3];q/=3;cone_result=q%2;q/=2;
        ww(r+0x80,dist[q%6]);
        r[0]=n&3;r[1]=(u8)n;r[2]=(n/7)%4;r[10]=(n&1)?6:0;r[11]=0;
        r[0xac]=(n&2)?1:0;r[0xa6]=(n%4)*4;r[0x66]=(n&8)?0:255;
        wh(r+0x15e,(n&16)?0x8000:0x7fff);wh(r+0x56,(n&32)?0x8000:0x7fff);
        wh(r+0x6e,(u16[]){1,2,0x7fff,0x8000,0xffff}[n%5]);
        wh(r+0x1d8,(u16[]){0,1,2,254,255,0xffff}[n%6]);
        r[0x1dc]=(u8[]){0,1,2,255}[n%4];r[0x1dd]=(u8[]){0,1,2}[n%3];
        ww(r+0x350,suite?hits[(n/9)%4]:0);
        bearing=(s32[]){0,0xffff,0x10000,-1}[n%4];script=(n/19)%7;
        memcpy(expected,initial,PS1_RAM_SIZE);ram=expected;logp=&want;want.n=0;model();
        memcpy(ps1ram,initial,PS1_RAM_SIZE);ram=ps1ram;logp=&got;got.n=0;
        __real_st13__Stg_actor_variant_step((StgRec*)(ps1ram+REC));compare(n+suite*10368u);
    }
    for(i=0;i<60;i++) {
        if(branch_seen[i]!=3) fprintf(stderr,"oracle branch %u missing outcome (mask %u)\n",i,branch_seen[i]);
        FT_CHECK(branch_seen[i]==3);
    }
    ft_gen_hook=NULL;ft_st1a_wrap=0;ft_hook_Sound_queue_command_at=NULL;ft_hook_Bearing_in_opposed_windows_vec=NULL;
    ft_hook_Bearing_turn_quadrant=NULL;ft_hook_Bearing_step_yaw=NULL;ft_hook_st13_ground_follow=NULL;
    ft_hook_Nearobj_append_single=NULL;ft_hook_ApplyMatrix=NULL;pc_r4_install(NULL);finish();
    puts("ftcover3 st13: 25920 cases; whole-RAM and ordered snapshot comparisons");
}
