/* DATA-OK: synthetic debug-text records/palette/OT. Independent byte decoder
 * and packet word stores from 800203A8..800207F4; every control code, both glyph
 * banks, multiple records, dirty OT tags, gating, cursor priority/repeat/wrap,
 * palette timing and in-place glyph rewriting. SetDrawMode runs for real.
 * Literal one-glyph packet checks and an omitted-queue-reset mutant accompany
 * whole-RAM/scratchpad comparisons and far-store negative controls. */
#include "fullmem.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
void Debug_draw_text(void);
static FmImg saved,want,got,control;
static u16 r16(const u8 *p,u32 a) {u16 v;memcpy(&v,p+a,2);return v;}
static u32 r32(const u8 *p,u32 a) {u32 v;memcpy(&v,p+a,4);return v;}
static void w16(u8 *p,u32 a,u16 v) {memcpy(p+a,&v,2);}
static void w32(u8 *p,u32 a,u32 v) {memcpy(p+a,&v,4);}
static void link_packet(u8 *m,u32 packet) {
    u32 head=r32(m,0x150070);w32(m,packet,(r32(m,packet)&~PSX_TAG_ADDR_MASK)|(head&PSX_TAG_ADDR_MASK));
    w32(m,0x150070,(head&~PSX_TAG_ADDR_MASK)|packet);
}
static void model(void) {
    u8 *m=want.ram;u32 ptr=0xBEAD8,end=r32(m,0x9893C)&0x1FFFFF;
    unsigned held=r16(m,0xC0D8E),press=r16(m,0xC0D92);
    if((r32(m,0x98A58)&0x400000)||r32(m,0x98824))return;
    if(held&1) {
        int direction=(press&16)?1:(held&16)?1:(press&64)?-1:(held&64)?-1:0;
        int fresh=(press&16)||(!(held&16)&&(press&64));
        if(direction) {
            if(fresh)m[0x97C40]=0; /* PS1-layout: absolute RAM offsets from the asm. */
            if(fresh || (s8)m[0x97C40]>=16)m[0x987DC]=(u8)(m[0x987DC]+direction); /* PS1-layout: absolute RAM offsets from the asm. */
            else ++m[0x97C40]; /* PS1-layout: absolute RAM offsets from the asm. */
        }
        if((s8)m[0x987DC]>30)m[0x987DC]=0; /* PS1-layout: absolute RAM offsets from the asm. */
        if((s8)m[0x987DC]<0)m[0x987DC]=30; /* PS1-layout: absolute RAM offsets from the asm. */
    }
    if(ptr==end)return;
    ++m[0x98348];if(m[0x98348]==10) {m[0x98348]=0;++m[0x9834C];if(m[0x9834C]==5)m[0x9834C]=0;} /* PS1-layout: absolute RAM offsets from the asm. */
    while(ptr<end) {
        int x=((u32)m[ptr]<<8)|m[ptr+1],origin=x,y=m[ptr+2];unsigned colour=m[ptr+3];ptr+=4;
        while(m[ptr]) {
            unsigned ch=m[ptr];
            if(ch==7) {m[0x98340]^=1;m[0x98344]=m[0x9834C];} /* PS1-layout: absolute RAM offsets from the asm. */
            else if(ch==8)x-=8;
            else if(ch==9)x+=32;
            else if(ch==10) {x=origin;y+=8;}
            else if(ch==11)y+=8;
            else if(ch==12 || ch==13) {}
            else if(ch==32)x+=8;
            else {
                unsigned col=colour,index;u32 p=r32(want.scr,0x70)&0x1FFFFF;
                if((s8)m[0x98340]) {col=m[0x89888+(s8)m[0x98344]];if(++m[0x98344]==5)m[0x98344]=0;} /* PS1-layout: absolute RAM offsets from the asm. */
                index=(ch-(ch>=95?95:33))&255;if(ch>=95)col+=8;m[ptr]=(u8)index;
                w32(want.scr,0x70,PS1_A(ps1ram+0x000000)+p+16);
                m[p+3]=3;w32(m,p+4,0x74808080);w16(m,p+8,(u16)x);w16(m,p+10,(u16)y);
                m[p+12]=(u8)(240+(index%2)*8);m[p+13]=(u8)((index&254)*4);w16(m,p+14,r16(m,0x97C44+(col&255)*2));
                link_packet(m,p);x+=8;
            }
            ++ptr;
        }
        m[0x98340]=0;++ptr; /* PS1-layout: absolute RAM offsets from the asm. */
    }
    {
        u32 p=r32(want.scr,0x70)&0x1FFFFF;
        w32(want.scr,0x70,PS1_A(ps1ram+0x000000)+p+12);m[p+3]=2;w32(m,p+4,0xE100001F);w32(m,p+8,0);link_packet(m,p);w32(m,0x9893C,PS1_A(ps1ram+0x0BEAD8));
    }
}
static void run(void) {fm_save(&want);model();Debug_draw_text();fm_save(&got);FT_CHECK(fm_equal(&want,&got));}
static void base(void) {
    unsigned k;fm_pattern();w32(ps1ram,0x98A58,0);w32(ps1ram,0x98824,0);w16(ps1ram,0xC0D8E,0);w16(ps1ram,0xC0D92,0);
    w32(ps1ram,0x9893C,PS1_A(ps1ram+0x0BEAD8));w32(ps1ram,0x98934,PS1_A(ps1ram+0x150000));w32(ps1ram,0x150070,0xA5FEDCBA);w32(g_scratch,0x70,PS1_A(ps1ram+0x151000));
    ps1ram[0x98340]=ps1ram[0x98344]=ps1ram[0x98348]=ps1ram[0x9834C]=0;
    for(k=0;k<5;++k)ps1ram[0x89888+k]=(u8)(k+2);
    for(k=0;k<256;++k)w16(ps1ram,0x97C44+k*2,(u16)(0x6000+k));
}
void functest_Debug_draw_text(void) {
    static const u16 held[]={0,1,17,65,81},press[]={0,16,64,80};
    static const u8 cursor[]={0,1,30,31,127,128,255},repeat[]={0,15,16,127,255};
    static const u8 text[]={33,94,95,255,7,33,95,33,33,33,33,7,8,9,10,11,12,13,32,1,2,3,4,5,6,14,15,0};
    unsigned h,p,c,r,k,t,killed=0;fm_save(&saved);base();
    for(h=0;h<5;++h)for(p=0;p<4;++p)for(c=0;c<7;++c)for(r=0;r<5;++r) {
        w16(ps1ram,0xC0D8E,held[h]);w16(ps1ram,0xC0D92,press[p]);ps1ram[0x987DC]=cursor[c];ps1ram[0x97C40]=repeat[r];run();
    }
    for(t=0;t<12;++t) {
        u32 end=0xBEAD8;base();ps1ram[0x98348]=(u8)(t%2?9:255);ps1ram[0x9834C]=(u8)(t%5);
        w32(ps1ram,0x98A58,t==10?0x400000:0);w32(ps1ram,0x98824,t==11?1:0);
        for(k=0;k<2;++k) {ps1ram[end++]=255;ps1ram[end++]=(u8)(240+k);ps1ram[end++]=249;ps1ram[end++]=(u8)(250+k);memcpy(ps1ram+end,text,sizeof(text));end+=sizeof(text);}
        w32(ps1ram,0x9893C,PS1_A(ps1ram+0x000000)+end);run();
        if(t<10) {fm_copy(&control,&want);w32(control.ram,0x9893C,PS1_A(ps1ram+0x000000)+end);killed+=!fm_equal(&want,&control);}
    }
    base();ps1ram[0xBEAD8]=0;ps1ram[0xBEAD9]=10;ps1ram[0xBEADA]=20;ps1ram[0xBEADB]=3;ps1ram[0xBEADC]=33;ps1ram[0xBEADD]=0;w32(ps1ram,0x9893C,PS1_A(ps1ram+0x0BEADE));run();
    FT_CHECK(r32(ps1ram,0x151000)==0x03FEDCBA && r32(ps1ram,0x151004)==0x74808080);
    FT_CHECK(r16(ps1ram,0x151008)==10 && r16(ps1ram,0x15100A)==20 && r16(ps1ram,0x15100E)==0x6003);
    FT_CHECK(killed==10);fm_copy(&control,&got);
    {unsigned runs=0;FT_CHECK(fm_far_controls(&want,&got,&control,&runs)==2 && runs==2);}
    FT_CHECK(fm_cmp("Debug_draw_text","C",&want,&got)==0);fm_load(&saved);
}
