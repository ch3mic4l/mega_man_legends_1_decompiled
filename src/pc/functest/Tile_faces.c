/* DATA-OK: synthetic tile records, GTE inputs and scratchpad layouts derived from
 * the two assembly listings. Equivalence test of the FAKEMATCH(ps1-split) `Tile_draw` and
 * `Tile_draw_subdivided` (src/main/game_800203A8.c; FUNCTIONAL until m7-fableswarm1). The oracle
 * uses addresses and word stores, independently of the C. It deliberately retains dirty OT tag
 * bytes and SLLV modulo 32. */
#define LT_OTW 0x800u
#include "rendtest.h"

extern void Tile_draw(u8 *, SVECTOR *, u32);
extern void Tile_draw_subdivided(u8 *, SVECTOR *, u32);
extern u32 __real_Tile_split_quad(void);
extern u32 Tile_cell_table[];
extern void __real_pc_gte_cmd(u32);
#define IN 0x140000u
#define FACE (IN + 0x40u)
#define UV (IN + 0x100u)
#define POS (IN + 0x180u)
#define MASK 0x00FFFFFFu
#define CHAIN 0x10000000u
#define TRI 0x20000000u
#define TWO 0x40000000u

typedef struct { u32 op, regs[64]; } Event;
typedef struct { RtImg pre, post; u32 ret; } Callback;
typedef struct { Event e[256]; Callback cb[8]; u32 n, nc; } Trace;
static Trace traces[2];
static Trace *trace;
static int active;

void __wrap_pc_gte_cmd(u32 op) {
    if (active) {
        FT_CHECK(trace->n < 256);
        if (trace->n < 256) {
            Event *e = &trace->e[trace->n++];
            e->op = op & 0x01FFFFFFu;
            pc_gte_get_regs(e->regs);
        }
    }
    __real_pc_gte_cmd(op);
}
u32 Tile_split_quad(void) {
    u32 r;
    Callback *cb = NULL;
    if (active) {
        FT_CHECK(trace->nc < 8 && trace->n < 256);
        cb = &trace->cb[trace->nc++];
        rt_grab(&cb->pre);
        trace->e[trace->n++].op = 0; /* marker interleaves callback and GTE order */
    }
    r = __real_Tile_split_quad();
    if (cb) { rt_grab(&cb->post); cb->ret = r; }
    return r;
}

/* Register-level translation of 80021B14/8002235C. No production helpers or
 * packet macros: all tag words follow the assembly's OR/store sequence. */
static void model(u32 flags, int sub, int mutant) {
    u32 a = mr32(IN), b = mr32(IN + 4), rec = b & MASK, uv = a & MASK;
    u32 count = b >> 24, head = 0, selector = 0, i, k, word, p, slot, len, ta, tb;
    u32 scale = g_scratch[0x74], shift = ((a >> 28) + scale) & 31;
    u32 origin[3], depth[4], colour;
    for (i = 0; i < 3; i++) origin[i] = (u32)(s32)mr16s(POS + 2*i) << (scale & 31);
    if (flags & 0x80) sw32(0x13C, mr32(IN - 4));
    else {
        k = ((flags << 1) & 0xF8) >> 2;
        word = Tile_cell_table[k]; selector = word & 255;
        sw32(0x13C, (word & 0xFFFF0000u) | 0x1D);
        sw32(0x180, Tile_cell_table[k + 1]);
    }
    sw32(0x1C0, sr32(0x13C) & 0xFFFF0000u);
    sw32(0x1C4, sr32(0x13C) << 16);
    while (count) {
        static const u8 xi[4] = {4,7,10,13}, zi[4] = {6,9,12,15};
        count--;
        for (i = 0; i < 4; i++) {
            u32 x = (u32)(s32)(s8)mr8(rec + xi[i]) << shift;
            u32 z = (u32)(s32)(s8)mr8(rec + zi[i]) << shift;
            if ((flags & 1) && mutant != 3) { u32 t = x; x = z; z = 0u - t; }
            x = (flags & 2) ? origin[0] - (u16)x : origin[0] + (u16)x;
            z = (flags & 2) ? origin[2] - (u16)z : origin[2] + (u16)z;
            sw16(0x1A0 + 8*i, x); sw16(0x1A2 + 8*i, origin[1]); sw16(0x1A4 + 8*i, z);
        }
        for (i = 0; i < 6; i++) s_lwc2(i, 0x1A0 + 4*i);
        pc_gte_cmd(RT_RTPT); pc_gte_cmd(RT_NCLIP);
        word = mr32(rec);
        if (((s32)pc_gte_mfc2(24) < (mutant == 2 ? 0 : 1)) && !(word & TWO)) {
            if (sub && !(word & TRI)) return;
            if (!(word & CHAIN)) head = 0;
            goto next;
        }
        /* Undefined incoming s1 is outside the fixture domain. */
        FT_CHECK(!(word & CHAIN) || head);
        p = sr32(0x70);
        for (i = 0; i < 3; i++) {
            m_swc2(12+i, p + 8 + 8*i);
            if (sub) s_swc2(12+i, 0x150 + 4*i);
        }
        colour = (word & 0x03FFFFFFu) | ((word & TRI) ? 0x24000000u : 0x2C000000u);
        sw32(0x144, colour);
        if (word & TRI) {
            len = 7;
            for (i = 0; i < 3; i++) depth[i] = pc_gte_mfc2(17+i);
            depth[3] = depth[2];
        } else {
            len = 9; s_lwc2(0, 0x1B8); s_lwc2(1, 0x1BC); pc_gte_cmd(RT_RTPS);
            m_swc2(14, p + 0x20); if (sub) s_swc2(14, 0x15C);
            for (i = 0; i < 4; i++) depth[i] = pc_gte_mfc2(16+i);
        }
        pc_gte_mtc2(6, colour);
        if (word & CHAIN) slot = head;
        else {
            u32 max = depth[0];
            for (i = 1; i < 4; i++) if (depth[i] > max) max = depth[i];
            slot = sr32(0x3C) + (((g_scratch[0x78] & 1) && (s32)origin[1] >= 0) ? 0x1F40 : ((max >> 3) << 2));
        }
        sw32(0x178, slot);
        if (mutant != 4) pc_gte_cmd(RT_DPCS);
        if (flags & 0x80) {
            ta = mr32(uv); tb = mr32(uv+4);
            if (mutant != 5) { sw32(0x180, ta); sw32(0x184, tb); }
            if (sub) {
                u32 r = Tile_split_quad();
                if (!(word & CHAIN)) head = r;
                goto next;
            }
        } else {
            u32 s = selector, off;
            if (flags & 0x8000) { ta = mr32(uv); tb = mr32(uv+4); if (count >= 4) s = g_scratch[0x187-count]; }
            else { ta = 0x001F0000; tb = 0x1F1F1F00; }
            off = (s & 7) << 5 | (s >> 3) << 13 | (s & 7) << 21 | (s >> 3) << 29;
            ta += off; tb += off;
        }
        mw32(p+0xC, (ta & 0xFFFF) | sr32(0x1C0) | sr32(0x138));
        mw32(p+0x14, (ta >> 16) | sr32(0x1C4)); mw32(p+0x1C, tb & 0xFFFF);
        if (len == 9) mw32(p+0x24, tb >> 16);
        mw32(p, (len << 24) | (mr32(slot) & (mutant == 1 ? MASK : ~0u)));
        mw32(slot, (p & MASK) | ((word & CHAIN) ? len << 24 : 0));
        if (!(word & CHAIN)) head = p;
        m_swc2(22, p+4); sw32(0x70, p+0x28);
next:
        rec += 16; uv += 8;
    }
}

static void setup(u32 flags, u32 bits, int n, int dirty, int y, int scale) {
    int i;
    static const s8 x[4] = {-16,16,-16,16}, z[4] = {0,0,32,32};
    static const u8 qi[16] = {0,4,5,6,4,1,6,7,5,6,2,8,6,7,8,3};
    static const u8 ti[12] = {0,4,5,4,1,6,5,6,2,4,6,5};
    lt_scene(dirty); lt_gte(0, 256, 160, 120); pc_gte_mtc2(30,0);
    memset(ps1ram + IN - 4, 0xAC, 0x204);
    memset(g_scratch + 0x130, 0x93, 0xC0);
    sw32(0x138, 0x00008000); g_scratch[0x74] = scale;
    mw32(IN-4, 0x0156001D); mw32(IN, UV | (1u << 28)); mw32(IN+4, FACE | ((u32)n << 24));
    mw16(POS, -20); mw16(POS+2, y); mw16(POS+4, 512); mw16(POS+6, 0xA19E);
    for (i = 0; i < n; i++) {
        int j;
        mw32(FACE+16*i, bits | (i ? CHAIN : 0) | 0x00123456);
        for (j = 0; j < 4; j++) { mw8(FACE+16*i+4+3*j,x[j]); mw8(FACE+16*i+6+3*j,z[j]); }
        mw32(UV+8*i,0x817F10F0u+i); mw32(UV+8*i+4,0xE020FF80u-i);
    }
    memcpy(g_scratch+0x1D0, qi, sizeof(qi)); memcpy(g_scratch+0x1E0, ti, sizeof(ti));
    for (i = 0; i < 64; i++) Tile_cell_table[i] = (0x120000u + ((u32)i << 16)) | (0x13 + i);
    (void)flags;
}

static void tile_faces(u32 sub) {
    static RtImg before, expected, actual, mutated;
    RtReg regions[] = {{"UV table",PS1_A(Tile_cell_table) & 0x1FFFFF,256}, {"input", IN-4, 0x204},
                       {"OT/packets",LT_WIN,LT_WIN_LEN}, {"scratch",RT_SP,0x400}};
    static const u32 flags[] = {0,1,2,3,0x80,0x81,0x82,0x83,0x8000,0x802C};
    u32 f, row, mut, sc, killed[6] = {0};
    static const u8 scales[] = {0,30,31,32,33,255};
    rt_use(regions,4);
    for (sc=0;sc<sizeof(scales);sc++) for (f = 0; f < sizeof(flags)/sizeof(flags[0]); f++) for (row = 0; row < 12; row++) {
        const char *d;
        u32 bits = (row & 1 ? TRI : 0) | (row & 2 ? TWO : 0);
        int n = row == 0 ? 0 : sc ? 1 : row == 3 ? 6 : ((row & 2) || row == 8 ? 3 : 1);
        if (sc && (flags[f] & 0x80)) continue;
        int y = row < 4 ? -32 : row < 8 ? 0 : 32;
        setup(flags[f],bits,n,row & 1,y,scales[sc]);
        if (row == 11) g_scratch[0x78] = 1;
        rt_grab(&before); rt_snap_outside();
        memset(traces,0,sizeof(traces)); trace=&traces[0]; active=1;
        model(flags[f],sub,0); active=0; rt_grab(&expected);
        FT_CHECK(rt_outside_same("Tile_faces","model"));
        rt_put(&before); trace=&traces[1]; active=1;
        if (sub) Tile_draw_subdivided(ps1ram+IN,(SVECTOR *)(ps1ram+POS),flags[f]);
        else Tile_draw(ps1ram+IN,(SVECTOR *)(ps1ram+POS),flags[f]);
        active=0; rt_grab(&actual);
        FT_CHECK(rt_outside_same("Tile_faces","C"));
        d=rt_diff(&actual,&expected);
        if (d) fprintf(stderr,"Tile_faces sub=%u flags=%X row=%u: %s\n",sub,flags[f],row,d);
        FT_CHECK(d==NULL);
        FT_CHECK(!memcmp(traces,traces+1,sizeof(Trace)));
        /* Literal zero-face case: no command/callback, no write pointer movement. */
        if (!n) { FT_CHECK(!traces[0].n); FT_CHECK(sr32(0x70)==PS1_KSEG0_BASE+LT_PRIM); FT_CHECK(sr32(0x1C4)==0x001D0000); }
        if (sc == 0 && sub == 0 && f == 0 && row == 1) {
            /* H=256, z={512,512,576}: farthest/8=72. The dirty OT
             * word is 0x4B200120; the length OR makes the tag 0x4F200120. */
            FT_CHECK(rt_r32(&expected,LT_PRIM)==0x4F200120u);
            FT_CHECK(rt_r32(&expected,LT_WIN+288)==LT_PRIM);
            FT_CHECK(rt_r32(&expected,RT_SP|0x70)==PS1_KSEG0_BASE+LT_PRIM+40);
            FT_CHECK(rt_r16(&expected,RT_SP|0x1A0)==(u16)-52);
            FT_CHECK(rt_r16(&expected,RT_SP|0x1A4)==512);
        }
        for (mut=1;mut<=5;mut++) {
            rt_put(&before); model(flags[f],sub,mut); rt_grab(&mutated);
            if (rt_diff(&mutated,&expected)) killed[mut]++;
        }
    }
    for (mut=1;mut<=5;mut++) {
        printf("Tile_faces sub=%u mutant %u killed by %u cases\n",sub,mut,killed[mut]);
        FT_CHECK(killed[mut]>0);
    }
    FT_CHECK(!rt_fail);
}

void functest_Tile_draw(void) { tile_faces(0); }
void functest_Tile_draw_subdivided(void) { tile_faces(1); }
