/* DATA-OK: synthetic tile tables, vectors, fog palette and queue. The model of
 * 8002196C..80021B10 drives the documented GTE command separately, then uses
 * literal depth intervals and byte/word stores, independently of the C body.
 * Both table routes, each depth boundary and queue counts 0/127/128/129 are
 * checked. GTE registers, all RAM/scratchpad, draw arguments and translations
 * are compared. The PC policy initializes the assembly's unwritten pad to zero. */
#include "fullmem.h"
#include "ps1ptr.h"
#include "gte.h"
#include "psyq/libgte.h"
void Tile_draw_by_depth(s32,s32,s32);
void __real_Tile_draw(u8 *,SVECTOR *,u32);
void pc_gte_get_regs(u32 *);
void pc_gte_set_regs(const u32 *);
static FmImg saved,want,got,control;
static u32 saved_regs[64],initial[64],expected[64],actual[64];
static unsigned calls;
static u32 record,flags;
static SVECTOR point;
static int active;
static void w32(u8 *p,u32 a,u32 v) {memcpy(p+a,&v,4);}
static void check(void) {fm_save(&got);FT_CHECK(fm_equal(&want,&got));pc_gte_get_regs(actual);FT_CHECK(memcmp(actual,expected,sizeof(actual))==0);}
void Tile_draw(u8 *p,SVECTOR *v,u32 f) {
    unsigned k;if(!active) {__real_Tile_draw(p,v,f);return;}
    FT_CHECK(calls++==0 && p==ps1ram+record+8 && f==flags);
    FT_CHECK(v->vx==point.vx && v->vy==point.vy && v->vz==point.vz && v->pad==0);check();
    /* Changes to the restore translation must be read after this call. */
    for(k=0;k<3;++k)w32(ps1ram,0x150100+k*4,0); /* unrelated memory side effect */
    memset(want.ram+0x150100,0,12);
    for(k=0;k<3;++k)w32(g_scratch,0x30+k*4,0x12340000+k*91);
    for(k=0;k<3;++k)w32(want.scr,0x30+k*4,0x12340000+k*91);
}
void functest_Tile_draw_by_depth(void) {
    static const s32 depths[]={-513,-1,0,1024,1025,2800,2801,7200,7201,10000};
    static const u32 counts[]={0,127,128,129};
    unsigned d,route,q,k,killed=0;fm_save(&saved);pc_gte_get_regs(saved_regs);fm_pattern();
    for(k=0;k<32;++k)ps1ram[0xC0DC0+k]=(u8)(k*7+3);
    for(d=0;d<10;++d)for(route=0;route<2;++route)for(q=0;q<4;++q) {
        s32 x=(s32)(d*19)-1,y=(s32)(q*53);u32 tile=0x9D35u|(route?0x80u:0),n=counts[q];
        unsigned slot=depths[d]>=7201?2:depths[d]>=2801?1:0;
        u32 tab=route?0x150000:0x194000;
        point.vx=(s16)((u32)x*512-32512);point.vy=(s16)-(s32)((tile&0x1F00)/2);point.vz=(s16)((u32)y*512-32512);point.pad=0;
        for(k=0;k<3;++k) {w32(ps1ram,tab+0x18+k*4,PS1_A(ps1ram+0x151000)+k*0x100);w32(g_scratch,0x1C+k*4,100+k);w32(g_scratch,0x30+k*4,200+k);}
        w32(ps1ram,0x139F04+((tile*2)&0xF8),PS1_A(ps1ram+0x150000));w32(ps1ram,0x9886C,n);
        memset(initial,0,sizeof(initial));pc_gte_set_regs(initial);
        pc_gte_ctc2(0,4096);pc_gte_ctc2(2,4096);pc_gte_ctc2(4,4096);pc_gte_ctc2(7,(u32)(depths[d]-point.vz));pc_gte_get_regs(initial);
        /* Independent register sequence; zero pad is the explicit PC policy. */
        pc_gte_mtc2(0,(u16)point.vx|((u32)(u16)point.vy<<16));pc_gte_mtc2(1,(u16)point.vz);pc_gte_cmd(0x480012);
        FT_CHECK((s32)pc_gte_mfc2(27)==depths[d]);fm_save(&want);
        if(depths[d]<=1024) {
            if(n<128) {w32(want.ram,0xBBE50+4*n,((u32)x<<24)|((u32)y<<16)|tile);w32(want.ram,0x9886C,n+1);}
        } else {
            w32(want.scr,0x138,(u32)ps1ram[0xC0DC0+((depths[d]/512)&31)]<<16);
            for(k=0;k<3;++k)pc_gte_ctc2(5+k,100+k);
        }
        pc_gte_get_regs(expected);pc_gte_set_regs(initial);
        record=0x151000+slot*0x100;flags=slot?tile&0x7FFF:tile;calls=0;active=1;
        Tile_draw_by_depth(x,y,(s32)tile);active=0;
        if(depths[d]>1024)for(k=0;k<3;++k)expected[32+5+k]=0x12340000+k*91;
        check();FT_CHECK(calls==(depths[d]>1024));
        if(depths[d]==1024 && n<128)++killed; /* queue <1024 mutant draws at the boundary */
    }
    FT_CHECK(killed==4);fm_copy(&control,&got);
    {unsigned runs=0;FT_CHECK(fm_far_controls(&want,&got,&control,&runs)==2 && runs==2);}
    FT_CHECK(fm_cmp("Tile_draw_by_depth","C",&want,&got)==0);fm_load(&saved);pc_gte_set_regs(saved_regs);
}
