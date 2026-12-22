/* DATA-OK: invented fixtures; offsets/constants hand-read from
 * asm/us/ovl/st04/nonmatchings/area_spawns_and_near_actors/St04_step_player_message_scene.s (548 B).
 * The model follows the switch branches, signed timer decrement, signed fA7,
 * global sign gate and post-call state/entry reloads, including delay-slot stores.
 * Calls record arguments and pre-call images; convert and release doubles write
 * RAM so ordering is observable. r4 resolves invented handler addresses only.
 * Case product: states 0,1,2,3,255; probe 0/nonzero; timers INT_MIN,-1,0,1,
 * INT_MAX; fA7 -128,-1,0,127; global INT_MIN,-1,0,INT_MAX; terminator 0/255;
 * rand low-bit boundaries; and independent scripts changing reloaded fields.
 */
#include "ftcover3_model.h"
void st04__St04_step_player_message_scene(StgRec *);
enum { H=FTG_N+30 };
static int probe, random_value;
static void effects(int k) {
    u8 *r=ram+REC;
    if(k==FTG_30150) { wh(ram+PL+0x438,0x1234);wh(ram+PL+0x43a,0xabcd);wh(ram+PL+0x43c,0x5678); }
    /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
    if(script==1 && k==FTG_42314) r[6]=0;
    if(script==2 && k==FTG_1F1DC) r[6]=4;
    if(script==3 && k==FTG_53A08) { r[6]=0; }
    if(script==4 && k==FTG_42314) { ww(r+0xa4,PS1_KSEG0_BASE+0x120100); }
    if(k==H) r[0x99]^=0xa5;
}
static long long gen(int k,long long a,long long b,long long c) {
    if(k==FTG_42238 || k==FTG_42314) E(k,off((void*)(intptr_t)a),0,0);
    else if(k==FTG_30150) E(k,off((void*)(intptr_t)a),off((void*)(intptr_t)b),0);
    else E(k,a,b,c);
    return k==FTG_42238?probe:k==FTG_RAND?random_value:0;
}
static void handler(StgRec *r) { E(H,off(r),0,0); }
static const Ps1FnEntry ent[]={{HA,(void(*)(void))handler}};
static const char *const names[]={"ftcover3_st04_handler"};
static const Ps1FnTable table={ent,names,1,NULL,0};
static void model(void) {
    u8 *r=ram+REC,*p=ram+PL;
    /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
    switch(r[6]) {
    case 0:
        E(FTG_42238,PL,0,0);
        if(branch(0, !!(!probe))) break;
        E(FTG_1F1DC,0,0,0);E(FTG_E6C0,0,0,0);
        /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
        ww(ram+0xbc7f0,PS1_KSEG0_BASE+0x10bfe8);ww(r+0xa4,PS1_KSEG0_BASE+0x10bfd8);
        p[8]=3;p[9]=1;ww(p+0x428,0xffe00000);ww(p+0x42c,0xffff0000);ww(p+0x430,0x1300000);
        p[0xbd]|=16;E(FTG_30150,PL+0x428,PL+0x438,0);
        wh(p+0x440,0);wh(p+0x442,0);wh(p+0x444,0);p[0x448]=0x30;
        ww(r+12,10);r[6]++;E(FTG_53A08,1,0,0);break;
    case 1:
        ww(r+12,rd(r+12)-1u);
        if(branch(1, !!((s32)rd(r+12)<0))) { p[0x448]=0x32;r[6]++; }
        if(branch(2, !!((s32)rd(ram+0x98a58)>=0))) { ram[0xa395c]=1;r[0]=0;E(FTG_42314,PL,0,0); }break;
    case 2:
        if(branch(3, !!((s8)p[0xa7]<0))) { E(FTG_RAND,0,0,0);ww(r+12,((u32)random_value&31)+16);r[6]--; }
        if(branch(4, !!((s32)rd(ram+0x98a58)>=0))) { ram[0xa395c]=1;r[0]=0;E(FTG_42314,PL,0,0); }break;
    }
    /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
    if(branch(5, !!(branch(6, !!(r[6])) && branch(7, !!(ram[rd(r+0xa4)&0x1fffff]!=255))))) E(H,REC,0,0);
}
void functest_st04_St04_step_player_message_scene(void) {
    static const u8 states[]={0,1,2,3,255};
    static const u32 timers[]={(1u << 31),0xffffffff,0,1,0x7fffffff};
    static const u32 globals[]={(1u << 31),0xffffffff,0,0x7fffffff};
    unsigned a,b,c,d,e,f,g,n=0,i;
    start();ft_gen_hook=gen;pc_r4_install(&table);
    for(a=0;a<5;a++)for(b=0;b<2;b++)for(c=0;c<5;c++)for(d=0;d<4;d++)for(e=0;e<4;e++)for(f=0;f<2;f++)for(g=0;g<5;g++) {
        u8 *r=initial+REC;
        probe=b?-7:0;random_value=(int)(n*0x10001u+31u);script=g;
        /* PS1-layout: asm offsets in synthetic stage [0,0x600), player [0,0x460). */
        r[6]=states[a];r[0]=0xe7;ww(r+12,timers[c]);ww(r+0xa4,PS1_KSEG0_BASE+0x120000);
        initial[PL+0xa7]=(u8[]){128,255,0,127}[d];ww(initial+0x98a58,globals[e]);
        initial[0x10bfd8]=initial[0x120000]=f?255:0;
        ww(initial+0x10bfdc,HA);ww(initial+0x120004,HA);
        initial[0x120100]=f?0:255;ww(initial+0x120104,HA);
        memcpy(expected,initial,PS1_RAM_SIZE);ram=expected;logp=&want;want.n=0;model();
        memcpy(ps1ram,initial,PS1_RAM_SIZE);ram=ps1ram;logp=&got;got.n=0;
        st04__St04_step_player_message_scene((StgRec*)(ps1ram+REC));compare(n++);
    }
    for(i=0;i<8;i++) {
        if(branch_seen[i]!=3) fprintf(stderr,"oracle branch %u missing outcome (mask %u)\n",i,branch_seen[i]);
        FT_CHECK(branch_seen[i]==3);
    }
    ft_gen_hook=NULL;pc_r4_install(NULL);finish();
    printf("ftcover3 st04: %u cases; whole-RAM and ordered snapshot comparisons\n",n);
}
