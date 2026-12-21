/* DATA-OK: synthetic record, step tables and descriptor rows; no game data.
 * PS1-layout: assembly model of the four-state step mover shared by st14 Stg_actor_hops_forward,
 * st1a Stg_actor_hops_forward, st1d Stg_actor_hops_forward and st09 Stg_actor_hops_forward
 * (byte-identical asm apart from the two table addresses, each copy called directly).
 * Every state, both 0x40 table choices, the f6E/f04/f32C sign tests, each probe mask and the
 * u8 wrap of f0B; each call is checked against the full pre-call record image, and callees
 * alter f03, f0B, fAC, f6E, f56 and the table word to test the asm's reloads. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st14__Stg_actor_hops_forward(StgRec *);
void st1a__Stg_actor_hops_forward(StgRec *);
void st1d__Stg_actor_hops_forward(StgRec *);
void st09__Stg_actor_hops_forward(StgRec *);
extern u8 St14_slow_forward_hop_steps[], St14_forward_hop_steps[], St1a_slow_forward_hop_steps[], St1a_forward_hop_steps[], St1d_slow_forward_hop_steps[], Subcity_forward_hop_steps[];
extern u8 St09_slow_forward_hop_steps[], St09_forward_hop_steps[];
extern u32 D_80098844;
#define BASE 0x140000u
#define SIZE 0x400u
#define TAB 0x150000u   /* two synthetic step tables, 0x200 apart */
#define PT 0x180000u    /* row pointer table read through D_80098844 */
#define DB 0x190000u    /* descriptor rows, 0x40 apart, base at +0x20 */
#define G 0x328u        /* the group record */
#define MOVE (-1)
#define PROBE (-2)
#define SOUND (-3)
#define TURN (-4)
typedef struct { int id; long long a, b, c, d; u8 image[SIZE]; } Call;
static u8 expected[SIZE]; static Call calls[4];
static unsigned count, seen, seed, which; static s32 probe_ret, delta;
static u8 *tab_a, *tab_b;
static void p16(u8 *p, unsigned o, u32 v) { u16 h = (u16)v; memcpy(p + o, &h, 2); }
static u32 g16(const u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; }
static void p32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }
static u32 g32(const u8 *p, unsigned o) { u32 v; memcpy(&v, p + o, 4); return v; }
static long long ptr(unsigned off) { return (long long)(intptr_t)(ps1ram + BASE + off); }
static void logcall(int id, long long a, long long b, long long c, long long d) {
    Call *p = &calls[count++]; FT_CHECK(count <= 4); p->id=id; p->a=a; p->b=b; p->c=c; p->d=d; memcpy(p->image,expected,SIZE);
}
/* What each stub changes in the record; applied to the model image and to RAM alike. */
static void effect(u8 *p, int id) {
    static const u8 f0b[] = {0, 6, 7, 8, 9, 0xFD, 0xFE, 0xFF};
    static const u16 f6e[] = {0, 1, 0xFFFF, 0x7FFF, 0x8000};
    unsigned h = seed * 2654435761u >> 7;
    if (!(h & 1)) return;
    switch (id) {
    case MOVE: p[3] ^= 0x40; p[0xB] = f0b[(h >> 1) & 7]; p[0xAC] += 3; break; /* PS1-layout */
    case PROBE: p[3] ^= (h & 0x10) ? 0x40 : 0; p[0xB] += 1; p16(p, 0x6E, f6e[(h >> 5) % 5]); break; /* PS1-layout */
    case SOUND:
        p[3] ^= 0x40; p[0xB] = f0b[(h >> 8) & 7]; p[0xAC] ^= 0x55; p16(p, 0x6E, f6e[(h >> 11) % 5]); /* PS1-layout */
        p32(p, G + 0x3C, PS1_KSEG0_BASE | (TAB + ((h & 0x4000) ? 0x200 : 0))); break;
    default: p16(p, 0x56, 0xF00u + seed * 77); p16(p, 0x36C, 0xBEEF); break;
    }
}
static void consume(int id, long long a, long long b, long long c, long long d) {
    FT_CHECK(seen < count);
    if (seen < count) { Call *p=&calls[seen++]; FT_CHECK(id==p->id && a==p->a && b==p->b && c==p->c && d==p->d); FT_CHECK(memcmp(ps1ram+BASE,p->image,SIZE)==0); }
    effect(ps1ram + BASE, id);
}
static long long nogen(int id,long long a,long long b,long long c) { (void)id;(void)a;(void)b;(void)c; FT_CHECK(0); return 0; }
static void move(u8 *a,s32 b,s32 c,s32 d) { consume(MOVE,(intptr_t)a,b,c,d); }
static s32 probe(u8 *a) { consume(PROBE,(intptr_t)a,0,0,0); return probe_ret; }
static void sound(s16 a,void *b) { consume(SOUND,a,(intptr_t)b,0,0); }
static s32 turn(SVECTOR *a,SVECTOR *b,s16 c,s32 d) { consume(TURN,(intptr_t)a,(intptr_t)b,c,d); return delta; }
static u8 *table(void) { return PS1_P(u8, g32(expected, G + 0x3C)); }
static void model(void) {
    u8 *e = expected; u32 a2, v, r;
    u8 st = e[0xA]; /* PS1-layout */
    if (st == 0) {
        e[0xA] = 1; e[0xAC] = 0xC; p16(e, G + 8, 0); p16(e, G, g16(e, G) & 0xFFF7); /* PS1-layout */
        if (e[3] & 0x40) { /* PS1-layout */
            p16(e, 0x44, 8); p32(e, G + 0x3C, PS1_A(tab_a)); p16(e, G + 2, 7); p16(e, G + 4, tab_a[0]);
            p16(e, G + 8, PS1_P(u8, PS1_P(u32, D_80098844)[e[2]])[(s32)(s16)g16(e, G + 6) * 16 + 0xB]); /* PS1-layout */
        } else {
            p16(e, 0x44, 0x10); p32(e, G + 0x3C, PS1_A(tab_b)); p16(e, G + 4, tab_b[0]);
        }
        if ((s16)g16(e, 0x6E) <= 0) p16(e, G, g16(e, G) & 0xFFFB);
    }
    if (st <= 1 && (s16)g16(e, G + 4) < 0) e[0xA] = 2; /* PS1-layout */
    if (st <= 2) {
        a2 = g16(e, G + 4) - 1; p16(e, G + 4, a2);
        v = table()[e[0xB] + 1] - a2; /* PS1-layout */
        p16(e, 0x46, v * 8);
        logcall(MOVE, ptr(0), (s32)(s16)g16(e, 0x44) * 16, (s32)(s16)(u16)(v * 8) * 16, 0); effect(e, MOVE);
        logcall(PROBE, ptr(0), 0, 0, 0); effect(e, PROBE);
        r = (u32)probe_ret; p32(e, G + 0x48, r);
        if (r == 0) return;
        if (r & 0xF00) p16(e, 0x44, 0);
        if (!(r & 0x1000)) return;
        logcall(SOUND, 0xDE, ptr(0x14), 0, 0); effect(e, SOUND);
        e[0xB] += 2; /* PS1-layout */
        if (e[0xB] < 0xA) { /* PS1-layout */
            e[0xA] = 1; e[0xAC] += 1; p16(e, 0x44, (e[3] & 0x40) ? 8 : 0x10); /* PS1-layout */
            p16(e, G, g16(e, G) | 8); p16(e, G + 4, table()[e[0xB]]); /* PS1-layout */
        } else if ((s16)g16(e, 0x6E) <= 0) {
            p16(e, G, g16(e, G) | 1);
        } else {
            e[0xA] = 3; e[0xAC] = 0x11; p16(e, G + 4, 0x12); /* PS1-layout */
        }
        return;
    }
    if (st == 3) {
        p16(e, G + 4, g16(e, G + 4) - 1);
        if ((s16)g16(e, G + 4) < 0) { p16(e, G, g16(e, G) | 9); return; }
        logcall(TURN, ptr(0x14), (intptr_t)(ps1ram + 0xB51C4), (s16)g16(e, 0x56), 0x80); effect(e, TURN);
        p16(e, 0x36C, (u32)delta); p16(e, 0x56, (g16(e, 0x56) + (u32)delta) & 0xFFF);
    }
}
static void run(void) {
    StgRec *rec = (StgRec *)(ps1ram + BASE);
    switch (which) {
    case 0: st14__Stg_actor_hops_forward(rec); break;
    case 1: st1a__Stg_actor_hops_forward(rec); break;
    case 2: st1d__Stg_actor_hops_forward(rec); break;
    default: st09__Stg_actor_hops_forward(rec); break;
    }
}
void functest_st14_Stg_actor_hops_forward(void) {
    static const u8 states[] = {0, 1, 2, 3, 4, 0xFF};
    static const u8 f0b[] = {0, 5, 6, 7, 8, 0xFD, 0xFE, 0xFF};
    static const u16 f04[] = {0, 1, 0x12, 0x7FFF, 0x8000, 0x8001, 0xFFFF};
    static const u16 f6e[] = {0, 1, 0xFFFF, 0x7FFF, 0x8000};
    static const u16 f32e[] = {0, 1, 0xFFFF, 0xFFFE};
    static const s32 probes[] = {0, 1, 0x100, 0x1000, 0x1100, 0x1F00, (s32)(1u << 31), -1, 0xEFFF};
    static const s32 deltas[] = {0, 1, -1, 0x7FFF, -0x8000, 0x12345678};
    static u8 *const tabs[4][2] = {{St14_slow_forward_hop_steps, St14_forward_hop_steps}, {St1a_slow_forward_hop_steps, St1a_forward_hop_steps}, {St1d_slow_forward_hop_steps, Subcity_forward_hop_steps},
                                   {St09_slow_forward_hop_steps, St09_forward_hop_steps}};
    static u8 saved[SIZE], tsave[4][0x140], tabsave[0x400], ptsave[0x400], dbsave[0x4000];
    u32 root = D_80098844; unsigned i, s, k;
    FtGenHook *old=ft_gen_hook; FtMove *oldmove=ft_hook_Actor_move_by_heading; FtProbeRec *oldprobe=ft_hook_Contact_move_actor;
    FtSound *oldsound=ft_hook_Sound_queue_command_at; FtSoundWord *oldword=ft_hook_Sound_queue_command_at_word; FtTurn *oldturn=ft_hook_Bearing_step_yaw;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(tabsave,ps1ram+TAB,0x400); memcpy(ptsave,ps1ram+PT,0x400); memcpy(dbsave,ps1ram+DB,0x4000);
    for (i = 0; i < 4; i++) memcpy(tsave[i], tabs[i][1], 0x140);
    for (i = 0; i < 4; i++) for (k = 0; k < 0x140; k++) tabs[i][1][k] = (u8)(k * 29 + i * 101 + 3);
    for (k = 0; k < 0x400; k++) ps1ram[TAB + k] = (u8)(k * 53 + 17);
    for (i = 0; i < 256; i++) { u32 p = PS1_KSEG0_BASE | (DB + i * 0x40 + 0x20); memcpy(ps1ram + PT + i * 4, &p, 4); }
    for (k = 0; k < 0x4000; k++) ps1ram[DB + k] = (u8)(k * 7 + (k >> 6) * 13);
    D_80098844 = PS1_KSEG0_BASE | PT;
    ft_gen_hook=nogen; ft_hook_Actor_move_by_heading=move; ft_hook_Contact_move_actor=probe; ft_hook_Sound_queue_command_at=sound;
    ft_hook_Sound_queue_command_at_word=NULL; ft_hook_Bearing_step_yaw=turn;
    for (which = 0; which < 4; which++) {
        tab_a = tabs[which][0]; tab_b = tabs[which][1];
        for (s = 0; s < sizeof(states); s++) for (k = 0; k < 512; k++) {
            unsigned h;
            seed = k + s * 512 + which * 4096; h = seed * 40503u;
            for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 43 + seed * 31 + (i >> 3));
            expected[0xA] = states[s];
            expected[3] = (u8)((expected[3] & ~0x40) | ((k & 1) ? 0x40 : 0));
            expected[0xB] = f0b[(k >> 1) & 7];
            p16(expected, G + 4, f04[(k >> 4) % 7]);
            p16(expected, 0x6E, f6e[(h >> 3) % 5]);
            p16(expected, G + 6, f32e[(h >> 6) & 3]);
            p32(expected, G + 0x3C, PS1_KSEG0_BASE | (TAB + ((h & 0x100) ? 0x200 : 0)));
            probe_ret = probes[(k >> 2) % 9]; delta = deltas[(h >> 9) % 6];
            memcpy(ps1ram+BASE,expected,SIZE); count=seen=0; model(); run();
            FT_CHECK(seen==count && memcmp(ps1ram+BASE,expected,SIZE)==0);
        }
    }
    ft_gen_hook=old; ft_hook_Actor_move_by_heading=oldmove; ft_hook_Contact_move_actor=oldprobe; ft_hook_Sound_queue_command_at=oldsound;
    ft_hook_Sound_queue_command_at_word=oldword; ft_hook_Bearing_step_yaw=oldturn; D_80098844 = root;
    for (i = 0; i < 4; i++) memcpy(tabs[i][1], tsave[i], 0x140);
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(ps1ram+TAB,tabsave,0x400); memcpy(ps1ram+PT,ptsave,0x400); memcpy(ps1ram+DB,dbsave,0x4000);
}
