/* DATA-OK: invented RAM, trig-table halfwords, display buffers and packet tags.
 * Assembly oracle: main 18850..18BB0 and 194C4..1969C, expected split
 * game_80017618.s. lb substate: only 0/1 act. Init writes 32*2 ring
 * packets (words 08000000,3AFFFFFF,FFFFFF,0,0 at 0,4,C,14,1C),
 * rcos/rsin(i*80), and two SetDrawMode packets; grey writes two TILEs
 * (03000000,62080808,0,00F00140). Frame ring: signed counter*4,
 * fixed centre for corners 0/1, trig-scaled corners 2/3, 32 OT links
 * then draw mode. Grey: TILE then draw mode links. lbu counter +/-1,
 * sb then SIGNED compare >=40 (ring) / zero (grey), followed by fade
 * stores. Every counter byte, both buffers, all inactive substates,
 * transition wrap and whole RAM/scratchpad are checked. libgte/HLE
 * are dependencies; their outputs, not target code, seed the oracle.
 */
#include "fullmem.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
void Load_screen_expand_ring(void);
void Load_screen_step_grey_overlay(void);
static FmImg saved, start, expected, actual;
static u32 get32(const u8 *p, u32 o) { u32 v; memcpy(&v,p+o,4); return v; }
static s16 get16(const u8 *p, u32 o) { s16 v; memcpy(&v,p+o,2); return v; }
static void put32(u8 *p, u32 o, u32 v) { memcpy(p+o,&v,4); }
static void put16(u8 *p, u32 o, u16 v) { memcpy(p+o,&v,2); }
static void draw(u8 *p, u32 o) {
    p[o+3]=2; put32(p,o+4,0xE1000740u); put32(p,o+8,0);
}
static void link_packet(u8 *p, u32 db, u32 q) {
    u32 tag=get32(p,q), ot=get32(p,db+0x78);
    setaddr(&tag,getaddr(&ot)); put32(p,q,tag);
    ot=get32(p,db+0x78); setaddr(&ot,PS1_KSEG0_BASE+q); put32(p,db+0x78,ot);
}
static void model(unsigned grey, unsigned sub, unsigned buf, u32 db) {
    u8 *p=expected.ram; unsigned i,k;
    if (sub==0) {
        if (!grey) for(i=0;i<32;i++) {
            put16(p,0x99AD8+4*i,(u16)rcos(i*0x80));
            put16(p,0x99ADA+4*i,(u16)rsin(i*0x80));
        }
        for(k=0;k<2;k++) {
            if(grey) {
                u32 q=0x98178+k*16;
                put32(p,q,0x03000000); put32(p,q+4,0x62080808);
                put32(p,q+8,0); put32(p,q+12,0x00F00140);
            } else for(i=0;i<32;i++) {
                u32 q=0x991D8+k*0x480+i*0x24;
                put32(p,q,0x08000000); put32(p,q+4,0x3AFFFFFF);
                put32(p,q+12,0x00FFFFFF); put32(p,q+20,0); put32(p,q+28,0);
            }
            draw(p,0x98160+k*12);
        }
        if(grey) p[0x98A6C]=0x3F; /* PS1-layout: fade bytes at RAM 98A68/6A/6B/6C, done 98A70 and request 98A76. */
        p[0x98A6B]++; /* PS1-layout: fade bytes at RAM 98A68/6A/6B/6C, done 98A70 and request 98A76. */
    } else if(sub==1) {
        if(grey) link_packet(p,db,0x98178+buf*16);
        else {
            s32 r=(s8)p[0x98A6C]*4; /* PS1-layout: fade bytes at RAM 98A68/6A/6B/6C, done 98A70 and request 98A76. */
            put32(p,0x98810,0);
            for(i=0;i<32;i++) {
                u32 q=0x991D8+buf*0x480+i*0x24, j=(i+1)&31;
                put16(p,q+8,0xA0); put16(p,q+10,0x78);
                put16(p,q+16,0xA0); put16(p,q+18,0x78);
                put16(p,q+24,(u16)(((get16(p,0x99AD8+4*i)*r)>>12)+0xA0));
                put16(p,q+26,(u16)(((get16(p,0x99ADA+4*i)*r)>>12)+0x78));
                put16(p,q+32,(u16)(((get16(p,0x99AD8+4*j)*r)>>12)+0xA0));
                put16(p,q+34,(u16)(((get16(p,0x99ADA+4*j)*r)>>12)+0x78));
                link_packet(p,db,q);
            }
        }
        link_packet(p,db,0x98160+buf*12);
        if(grey) put32(p,0x98810,0);
        p[0x98A6C]=(u8)(p[0x98A6C]+(grey?-1:1)); /* PS1-layout: fade bytes at RAM 98A68/6A/6B/6C, done 98A70 and request 98A76. */
        if(grey ? p[0x98A6C]==0 : (s8)p[0x98A6C]>=0x40) { /* PS1-layout: fade bytes at RAM 98A68/6A/6B/6C, done 98A70 and request 98A76. */
            put16(p,0x98A70,1); p[0x98A68]=0; p[0x98A6B]=0; /* PS1-layout: fade bytes at RAM 98A68/6A/6B/6C, done 98A70 and request 98A76. */
            put16(p,0x98A76,0xFF); p[0x98A6A]++; /* PS1-layout: fade bytes at RAM 98A68/6A/6B/6C, done 98A70 and request 98A76. */
        }
    }
}
static void run(unsigned grey) {
    unsigned sub,c,buf,count=0,controls=0;
    fm_save(&saved); fm_pattern(); fm_save(&start);
    for(buf=0;buf<2;buf++)
    for(sub=0;sub<256;sub++) for(c=0;c<(sub==1?256u:1u);c++) {
        u32 db=0x140000+buf*0x10004;
        fm_load(&start); g_scratch[0]=(u8)buf;
        ps1ram[0x98A6B]=(u8)sub; ps1ram[0x98A6C]=(u8)c;
        ps1ram[0x98A6A]=(u8)(0xFE + c);
        put32(ps1ram,0x98934,PS1_KSEG0_BASE+db);
        fm_save(&expected); model(grey,sub,buf,db);
        if(grey) Load_screen_step_grey_overlay(); else Load_screen_expand_ring();
        fm_save(&actual);
        FT_CHECK(fm_cmp("Load_screen_expand_grey","C",&expected,&actual)==0);
        count++;
    }
    FT_CHECK(count==1022);
    fm_copy(&start,&actual);
    FT_CHECK(fm_far_controls(&expected,&actual,&start,&controls)==2 && controls==2);
    fm_load(&saved);
    fm_save(&actual);
    FT_CHECK(fm_equal(&saved, &actual));
}

void functest_Load_screen_expand_ring(void) { run(0); }
void functest_Load_screen_step_grey_overlay(void) { run(1); }
