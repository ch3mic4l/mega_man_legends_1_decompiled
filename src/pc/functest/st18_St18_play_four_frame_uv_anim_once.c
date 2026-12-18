/* DATA-OK: invented node, pair list and UV words. Assembly model: increment
 * byte +0xC, wrap at 4 and advance +0xD; release when +0xD reaches 4.
 * Otherwise read node sublist 0/pair 5 and copy the two UV words for that
 * frame into row 0 of its word-2 address. Valid records start with both
 * counters zero (Stg_spawn_type_0B), so all four table rows are exercised.
 * Whole PS1 RAM, the synthetic symbols and the prior free hook are restored.
 * The deliberately wrong frame model is a synthetic-only control. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "objhdr.h"
#include "psyq/libgpu.h"
#include <string.h>
void st18__St18_play_four_frame_uv_anim_once(ObjHdr *);
extern s32 St18_four_frame_uv_rows[4][2];
#define R 0x14A010u
#define NODE 0x150000u
#define SUB 0x151000u
#define TARGET 0x152010u
#define RAM_SIZE 0x200000u
static u8 saved[RAM_SIZE],want[RAM_SIZE];
static unsigned frees;
static void put32(u8 *p,u32 value) { memcpy(p,&value,4); }
static void release(u8 *p) {
    FT_CHECK(p==ps1ram+R);FT_CHECK(p[12]==0&&p[13]==4); /* PS1-layout */
    frees++;p[0]^=0x40; /* PS1-layout */
}
void functest_st18_St18_play_four_frame_uv_anim_once(void) {
    FtFree *old=ft_hook_Pool_defer_classC0_free;s32 table[4][2];
    static const unsigned headers[]={0,3,31};unsigned seed,h,i,pass;
    memcpy(saved,ps1ram,RAM_SIZE);memcpy(table,St18_four_frame_uv_rows,sizeof table);
    ft_hook_Pool_defer_classC0_free=release;
    for(seed=0;seed<8;seed++)for(h=0;h<3;h++) {
        unsigned head=headers[h];frees=0;
        memset(ps1ram+R-16,0xD7,0x24+32);ps1ram[R]=1;ps1ram[R+2]=0xB;
        ps1ram[R+12]=ps1ram[R+13]=0;put32(ps1ram+R+0x1C,PS1_A(ps1ram+NODE));
        memset(ps1ram+NODE,0xB9,0x100);memset(ps1ram+SUB,0xC7,0x200);memset(ps1ram+TARGET-16,0xE3,40);
        put32(ps1ram+NODE+0x18,PS1_A(ps1ram+SUB));put32(ps1ram+SUB,0xAABB0000u|head);
        for(i=0;i<8;i++) { put32(ps1ram+SUB+4+4*head+8*i,0x5A000000u|((TARGET+0x80+16*i)&PSX_TAG_ADDR_MASK));put32(ps1ram+SUB+8+4*head+8*i,0xC3000000u|((TARGET+0x180+16*i)&PSX_TAG_ADDR_MASK)); }
        put32(ps1ram+SUB+4+4*head+40,0x7E000000u|TARGET);
        for(i=0;i<8;i++) { u32 v=0x12345678u+seed*0x10101u+i*0x11111111u;memcpy(&St18_four_frame_uv_rows[i/2][i%2],&v,4); }
        for(pass=0;pass<16;pass++) {
            unsigned tick=pass%4,frame=pass/4;memcpy(want,ps1ram,RAM_SIZE);
            want[R+12]=(u8)((tick+1)%4);want[R+13]=(u8)(frame+(tick==3));
            if(pass==15)want[R]^=0x40;
            else memcpy(want+TARGET,St18_four_frame_uv_rows[want[R+13]],8);
            st18__St18_play_four_frame_uv_anim_once((ObjHdr *)(ps1ram+R));
            FT_CHECK(memcmp(ps1ram,want,RAM_SIZE)==0);FT_CHECK(frees==(pass==15));
            if(pass<15) { u8 wrong[8];memcpy(wrong,St18_four_frame_uv_rows[(want[R+13]+1)%4],8);FT_CHECK(memcmp(wrong,want+TARGET,8)!=0); }
        }
    }
    memcpy(ps1ram,saved,RAM_SIZE);memcpy(St18_four_frame_uv_rows,table,sizeof table);ft_hook_Pool_defer_classC0_free=old;
    FT_CHECK(memcmp(ps1ram,saved,RAM_SIZE)==0);FT_CHECK(memcmp(St18_four_frame_uv_rows,table,sizeof table)==0);FT_CHECK(ft_hook_Pool_defer_classC0_free==old);
}
