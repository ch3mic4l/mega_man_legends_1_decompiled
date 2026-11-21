/* DATA-OK: synthetic PS1 records/table. Asm 2D3C..2FD4: copy triples,
 * state 0 -> 1 table step (lhu, then sb increment), signed F loop limit,
 * reset at 0x44 / advance at 0x67, state-3 A4 gate, four animation tails.
 * E is restricted to the asm's 104-entry table domain; every index runs. */
#include "st17_ftcov1o.h"
#include "objhdr.h"
void st17__St17_step_table_roll_actor(ObjHdr *);
#define TABLE 0x11AF58u
static u8 table[208], saved_table[208];
static void run(unsigned state,unsigned index,int lap,int direction,int parameter,unsigned anim,unsigned a4,int effects) {
    o_begin(state,effects); o_expected[0xE]=index; o_expected[0xF]=lap;
    o_expected[0xC]=parameter; o_expected[0xD]=direction;
    o_expected[0xAC]=anim; o_expected[0xA4]=a4;
    o_start(); o_copy(); o_expected[0xAD]=o_expected[0xAC];
    switch(state) {
    case 0:
        o_expected[3]=1; o_expected[0]|=2;
        o_call(FTG_F9C4,o_ptr(o_rec()+3),0); o_scale(0x200);
        o_expected[0xAD]=255; o_expected[0xAC]=0;
        o_expected[0xC]=0; o_expected[0xD]=1; o_expected[0xE]=56; o_expected[0xF]=0;
        o_expected[8]++;
        /* fallthrough */
    case 1:
        o_sh(o_expected,0x58,o_h(table,2*o_expected[0xE])-0x222);
        o_expected[0xE]++;
        if((s8)o_expected[0xF]<2) {
            if((s8)o_expected[0xE]==68) { o_expected[0xE]=0; o_expected[0xF]++; }
        } else if((s8)o_expected[0xE]==103) o_expected[8]++;
        break;
    case 2:
        o_expected[0xAC]=8; o_expected[0xC]=o_expected[0xD]=0; o_expected[8]++; break;
    case 3:
        if(a4==8) {
            o_expected[3]=0; o_call(FTG_F9C4,o_ptr(o_rec()+3),0); o_scale(0x200);
            o_expected[0xAC]=8; o_expected[0xAD]=255; o_expected[0xC]=8; o_expected[8]++;
        }
        break;
    }
    int moving=o_expected[0xD]!=0;
    if(o_expected[0xAC]!=o_expected[0xAD])
        o_call(moving?FTG_2304:FTG_22A8,o_expected[0xAC],(s8)o_expected[0xC]);
    else o_call(moving?FTG_2538:FTG_2488,0,0);
    if(moving) o_call(O_POSE,0,0);
    st17__St17_step_table_roll_actor((ObjHdr *)o_rec()); o_finish();
    FT_CHECK(memcmp(ps1ram+TABLE,table,sizeof table)==0);
}
void functest_st17_St17_step_table_roll_actor(void) {
    static const int laps[]={-128,-1,0,1,2,127};
    static const int directions[]={-128,0,1,127};
    static const int parameters[]={-128,-1,0,127};
    memcpy(saved_table,ps1ram+TABLE,sizeof table);
    for(unsigned i=0;i<104;i++) o_sh(table,2*i,i*997+0xF131);
    memcpy(ps1ram+TABLE,table,sizeof table);
    for(unsigned i=0;i<104;i++) for(unsigned f=0;f<6;f++)
        run(1,i,laps[f],directions[f%4],parameters[f%4],0xF1,7,f&1);
    for(unsigned s=0;s<7;s++) for(unsigned d=0;d<4;d++) for(unsigned c=0;c<4;c++)
        for(unsigned a=0;a<2;a++) for(int e=0;e<2;e++)
            run(s==6?255:s,67,2,directions[d],parameters[c],a?8:0xF1,a?8:0x88,e);
    memcpy(ps1ram+TABLE,saved_table,sizeof table);
}
