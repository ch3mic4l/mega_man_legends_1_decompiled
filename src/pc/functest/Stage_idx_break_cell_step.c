/* DATA-OK: synthetic 3x3 tile maps. Independent neighbor/filter model of
 * 80037CD8..80037F5C, including signed tile IDs, unsigned bounds, both neighbor
 * lists, low-12-bit counts, node-key equality, stack pop/push order and call.
 * All RAM/scratchpad and call-time RAM are compared. A reversed key comparison
 * is evaluated separately and must disagree on real branch cases. */
#include "fullmem.h"
#include "ps1ptr.h"
#include "wraps.h"
void Stage_idx_break_cell_step(u16);
static FmImg saved,want,got,control;
static unsigned calls,coverage[8];
static const s8 dx[8]={-1,0,1,-1,1,-1,0,1},dz[8]={-1,-1,-1,0,0,1,1,1};
static const s8 ax[4]={-1,1,0,0},az[4]={0,0,-1,1};
static u16 r16(const u8 *p,u32 a) {u16 v;memcpy(&v,p+a,2);return v;}
static u32 r32(const u8 *p,u32 a) {u32 v;memcpy(&v,p+a,4);return v;}
static void w16(u8 *p,u32 a,u16 v) {memcpy(p+a,&v,2);}
static void w32(u8 *p,u32 a,u32 v) {memcpy(p+a,&v,4);}
static void model(FmImg *m,unsigned x,unsigned z,int reverse,int count) {
    unsigned n,live=r16(m->ram,0x15C012)&4095,top=r16(m->ram,0x97D24);
    if(!live)--top;
    for(n=0;n<(live?8u:4u);++n) {
        int nx=(int)x+(live?dx[n]:ax[n]),nz=(int)z+(live?dz[n]:az[n]);
        int code,accept=0;
        if(nx<0 || nx>=3) {if(count)++coverage[0];continue;}
        if(nz<0 || nz>=3) {if(count)++coverage[1];continue;}
        code=(s16)r16(m->ram,0x150000+2*(nx+nz*3));
        if(code<1 || code>2047) {if(count)++coverage[2];continue;}
        if(live) {accept=code==1;if(count)++coverage[3];}
        else if(code!=1) {
            u32 ptr=r32(m->ram,0x15C008+code*12)&0x1FFFFF;
            int eq=r16(m->ram,ptr+2)==r16(m->ram,0x154006);
            if(count)++coverage[eq?4:5];
            accept=(reverse?!eq:eq) && (r16(m->ram,0x15C006+code*12)&4095);
            if(count && !(r16(m->ram,0x15C006+code*12)&4095))++coverage[6];
        }
        if(accept) {w16(m->ram,0x9A378+top*2,(u16)(nx+nz*256));++top;if(count)++coverage[7];}
    }
    w16(m->ram,0x97D24,(u16)top);
}
static long long consume(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_37818 && a==1 && b==0 && c==0 && calls++==0);
    fm_save(&got);FT_CHECK(fm_equal(&want,&got));return 0;
}
void functest_Stage_idx_break_cell_step(void) {
    static const s16 codes[]={0,-1,2047,2048,1,2,3,1};
    static const unsigned ids[]={1,2,3,2047};
    unsigned phase,x,z,k,live,killed=0;fm_save(&saved);fm_pattern();
    w16(g_scratch,0x44,3);w16(g_scratch,0x46,3);w32(g_scratch,0x48,PS1_A(ps1ram+0x150000));
    memcpy(ps1ram+0x89EEC,dx,8);memcpy(ps1ram+0x89EF4,dz,8);memcpy(ps1ram+0x89EFC,ax,4);memcpy(ps1ram+0x89F00,az,4);
    for(phase=0;phase<32;++phase)for(z=0;z<3;++z)for(x=0;x<3;++x) {
        for(k=0;k<9;++k)w16(ps1ram,0x150000+2*k,(u16)codes[(phase+k)%8]);
        w16(ps1ram,0x150000+2*(x+z*3),1);w16(ps1ram,0x97D24,3);
        for(k=0;k<4;++k) {
            unsigned id=ids[k];w16(ps1ram,0x15C006+12*id,(u16)(0xF000|((phase>>k)&1)));
            w32(ps1ram,0x15C008+12*id,PS1_A(ps1ram+0x154000)+id*4);w16(ps1ram,0x154002+id*4,(u16)(100+((phase>>(k+1))&1)));
        }
        live=r16(ps1ram,0x15C012)&4095;fm_save(&want);fm_copy(&control,&want);
        model(&want,x,z,0,1);model(&control,x,z,1,0);killed+=!fm_equal(&want,&control);
        calls=0;ft_gen_hook=consume;Stage_idx_break_cell_step((u16)(x+z*256));ft_gen_hook=NULL;
        fm_save(&got);FT_CHECK(calls==(live!=0) && fm_equal(&want,&got));
    }
    for(k=0;k<8;++k) {FT_CHECK(coverage[k]>0);}
    FT_CHECK(killed>0);fm_copy(&control,&got);
    {unsigned runs=0;FT_CHECK(fm_far_controls(&want,&got,&control,&runs)==2 && runs==2);}
    FT_CHECK(fm_cmp("Stage_idx_break_cell_step","C",&want,&got)==0);fm_load(&saved);
}
