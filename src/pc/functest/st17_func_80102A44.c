/* DATA-OK: synthetic spark records, packet words and table bytes. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st17__func_80102A44(u8 *, s32);
void st17__func_801069BC(void *, s32);
void st0d__func_80109498(u8 *, s32);
void st17__func_80102974(u8 *, s32);
void st17__func_801068EC(void *, s32);
void st17__func_80106AA0(void *, s32);
extern u8 D_8011AF44[], D_8011B534[], D_8010E4C0[];
#define REC 0x1a0000u
#define PKT 0x1b0000u
#define TAB 20u /* the tables are read at 0..19 (life 0..79) */
static u8 pre_rec[16],pre_pkt[40],new_rec[16],tab_saved[TAB];
static u8 *table;
static unsigned step,seed,idx;
static int ungated; /* 1: the ungated members (no byte +4 test) */
#define LIVE(ph) (ungated||phases[ph]<2)
static void put16(u8 *p,unsigned n,u16 v){memcpy(p+n,&v,2);}
static u16 get16(const u8 *p,unsigned n){u16 v;memcpy(&v,p+n,2);return v;}
static u32 get32(const u8 *p,unsigned n){u32 v;memcpy(&v,p+n,4);return v;}
static void a44(void *h,s32 c){st17__func_80102A44((u8 *)h,c);}
static void b9bc(void *h,s32 c){st17__func_801069BC(h,c);}
static void d498(void *h,s32 c){st0d__func_80109498((u8 *)h,c);}
static void a974(void *h,s32 c){st17__func_80102974((u8 *)h,c);}
static void b8ec(void *h,s32 c){st17__func_801068EC(h,c);}
static void baa0(void *h,s32 c){st17__func_80106AA0(h,c);}
/* The packet call: nothing written yet; the table byte is read before it (rewriting it here must not
 * change id) and the step and the four halfwords after it (the rewritten values must show up). */
static long long alloc(int kind,long long a,long long b,long long c){
    (void)a;(void)b;(void)c;
    FT_CHECK(kind==FTG_D464&&step==0);step=1;
    FT_CHECK(memcmp(ps1ram+REC,pre_rec,sizeof pre_rec)==0);
    FT_CHECK(memcmp(ps1ram+PKT,pre_pkt,sizeof pre_pkt)==0);
    table[idx]^=0x5a;
    memcpy(ps1ram+REC+5,new_rec+5,11); /* PS1-layout: step and f8..fE */
    return (long long)(intptr_t)(ps1ram+PKT);
}
/* Instruction-derived model: only when byte +4 < 2 (unsigned): id = table[(s16)half(+6) >> 2] read
 * before the packet call (no NULL test), then words 1..9 = color - b5*0x10101, (u16)fA | fC << 16,
 * id | 0x3D480000, (s32)fE, (id + 0x1F) | K, (u16)f8, id | 0x1F00, 8, (id + 0x1F) | 0x1F00; word 0
 * and the record untouched. The ungated members do the same for every byte +4. */
static void run_case(void (*fn)(void *,s32),u8 *tab,u32 k){
    static const u8 phases[]={0,1,2,3,0x80,0xff};
    u8 *saved=malloc(PS1_RAM_SIZE),*initial=malloc(PS1_RAM_SIZE);
    FtGenHook *old=ft_gen_hook;
    u8 *r=ps1ram+REC,*pk=ps1ram+PKT;unsigned ph,i;
    FT_CHECK(saved!=NULL&&initial!=NULL);if(!saved||!initial){free(saved);free(initial);return;}
    memcpy(saved,ps1ram,PS1_RAM_SIZE);memcpy(tab_saved,tab,TAB);
    table=tab;ft_gen_hook=alloc;
    for(ph=0;ph<sizeof phases;ph++)for(seed=0;seed<80;seed++){
        u32 color=0x9e3779b9u*(seed+1u)^0x00c0ffeeu,id,want[10];
        u16 life=(u16)seed; /* life 0..79: indexes the whole table */
        for(i=0;i<TAB;i++)tab[i]=(u8)(seed*37u+i*11u+ph);
        for(i=0;i<16;i++)r[i]=(u8)(seed*17u+i*29u+3u);
        r[4]=phases[ph];put16(r,6,life); /* PS1-layout: phase, life */
        for(i=0;i<40;i++)pk[i]=(u8)(seed*5u+i*13u+1u);
        memcpy(pre_rec,r,16);memcpy(pre_pkt,pk,40);
        for(i=0;i<16;i++)new_rec[i]=(u8)(seed*71u+i*23u+0x81u);
        idx=(unsigned)((s16)get16(r,6)>>2);id=tab[idx];
        for(i=0;i<10;i++)want[i]=get32(pre_pkt,4*i);
        if(LIVE(ph)){
            want[1]=color-new_rec[5]*0x10101u;
            want[2]=get16(new_rec,0xa)|((u32)get16(new_rec,0xc)<<16);
            want[3]=id|0x3d480000u;
            want[4]=(u32)(s32)(s16)get16(new_rec,0xe);
            want[5]=(id+0x1fu)|k;
            want[6]=get16(new_rec,8);
            want[7]=id|0x1f00u;want[8]=8;want[9]=(id+0x1fu)|0x1f00u;
        }
        memcpy(initial,ps1ram,PS1_RAM_SIZE);step=0;
        fn(r,(s32)color);
        FT_CHECK(step==(LIVE(ph)?1u:0u));
        for(i=0;i<10;i++)FT_CHECK(get32(pk,4*i)==want[i]);
        if(LIVE(ph)){memcpy(pre_rec+5,new_rec+5,11);tab[idx]^=0x5a;} /* PS1-layout */
        FT_CHECK(memcmp(r,pre_rec,16)==0);
        memcpy(r,initial+REC,16);memcpy(pk,initial+PKT,40);
        FT_CHECK(memcmp(ps1ram,initial,PS1_RAM_SIZE)==0); /* nothing else written */
    }
    ft_gen_hook=old;memcpy(tab,tab_saved,TAB);
    memcpy(ps1ram,saved,PS1_RAM_SIZE);free(saved);free(initial);
}
/* func_80102A44 (text.c): table D_8011AF44, word 5 from `lui $v1, 0x2E` (K = 0x2E0000). */
void functest_st17_func_80102A44(void){
    run_case(a44,D_8011AF44,0x2e0000u);
}
/* func_801069BC (text_80105A0C.c), its own fixture: its asm differs from func_80102A44 in a non-relocation
 * instruction, so it is checked against its own listing, not as a family member. From its 57 instructions:
 * `lbu 0x4; sltiu 2; beqz` gate; `lhu 0x6; sll 16; sra 18` index into D_8011B534 (`lbu $s0`) before
 * `jal func_8002D464`; after it `sw` word 1 = $a1 - b5*0x10101 (`sll 8; addu; sll 8; addu; subu`), word 2 =
 * `lhu 0xA | lh 0xC << 16`, word 3 = id | `lui 0x3D48`, word 4 = `lh 0xE`, word 5 = (id + 0x1F) | `lui 0x4E`
 * (K = 0x4E0000), word 6 = `lhu 0x8`, word 7 = id | 0x1F00, word 8 = 8, word 9 = (id + 0x1F) | 0x1F00. */
void functest_st17_func_801069BC(void){
    run_case(b9bc,D_8011B534,0x4e0000u);
}
/* st0d func_80109498 (text_80104C9C.c): its 57 instructions equal func_80102A44's but for the table
 * relocation (D_8010E4C0) and the call; K = 0x2E0000 from the same `lui $v1, 0x2E`. */
void functest_st0d_func_80109498(void){
    run_case(d498,D_8010E4C0,0x2e0000u);
}
/* The ungated members (byte +4 not read; otherwise the asm of func_801069BC): func_80102974 (text_80101E74.c, table D_8011AF44),
 * func_801068EC and func_80106AA0 (text_80105A0C.c, table D_8011B534), word 5 from `lui 0x4E` (K = 0x4E0000). */
void functest_st17_func_80102974(void){
    ungated=1;run_case(a974,D_8011AF44,0x4e0000u);ungated=0;
}
void functest_st17_func_801068EC(void){
    ungated=1;run_case(b8ec,D_8011B534,0x4e0000u);ungated=0;
}
void functest_st17_func_80106AA0(void){
    ungated=1;run_case(baa0,D_8011B534,0x4e0000u);ungated=0;
}
