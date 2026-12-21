/* DATA-OK: test fixtures, not game data. Synthetic RAM, records and descriptor
 * tables. Independent asm model of st0b Stg_init_lake_multipart_actor (the +0x380 sub-block
 * initialiser): every store in asm order, the jal argument records with a
 * snapshot of the record and the linked record at each call, both f03 arms,
 * both Pool_take_class20_actor outcomes. All raw offsets are PS1-layout accesses into
 * complete synthetic RAM. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void st0b__Stg_init_lake_multipart_actor(StgRec *);
#define ACT 0x1B0000u            /* the record; its sub-block at +0x380 */
#define SUB (ACT + 0x380u)
#define LINK 0x1B0800u           /* the record Pool_take_class20_actor hands back */
#define TAB 0x1C1000u            /* Stage_class_40_kind_table's table of descriptor addresses */
#define DESC 0x1C2000u           /* 256 16-byte descriptors */
#define FOUND 0x1D0000u          /* Nearobj_lookup_id's results */
#define KLOOK 2001
#define KLINK 2002
#define KPOOL 2100
#define NFLAW 11
static u8 initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE], flawed[PS1_RAM_SIZE];
static u8 scratch_expected[PS1_SCRATCH_SIZE], *ram;
static u32 seed = 0x45F8;
static u32 rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static u16 h(u32 o) { u16 v; memcpy(&v, ram + o, 2); return v; }
static u32 w(u32 o) { u32 v; memcpy(&v, ram + o, 4); return v; }
static void sh(u32 o, u32 v) { u16 a = (u16)v; memcpy(ram + o, &a, 2); }
static void sw(u32 o, u32 v) { memcpy(ram + o, &v, 4); }
static u32 hoff(long long p) { return p ? (u32)((const u8 *)(intptr_t)p - ps1ram) : 0; }
static u32 hash(void) { u32 a = 0, i; for (i = 0; i < 0x470; i++) a = a * 33 + ram[ACT + i]; for (i = 0; i < 0x60; i++) a = a * 33 + ram[LINK + i]; return a; }
typedef struct { int kind; u32 a, b, c, hash; } Event;
static Event logs[3][16];
static int which, nlog;
static u32 found_off, link_off; /* 0: the callee returns NULL */
static void event(int kind, u32 a, u32 b, u32 c) {
    Event ev = {kind, a, b, c, hash()};
    if (nlog < 16) logs[which][nlog] = ev;
    nlog++;
}
static long long hook(int kind, long long a, long long b, long long c) {
    if (kind == FTG_F9C4) event(kind, hoff(a), hoff(b), 0);
    else event(kind, hoff(a), (u32)b, (u32)c);
    return 0;
}
static long long link_hook(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    event(kind == FTG_ST08_31418 ? KLINK : -1, 0, 0, 0);
    return link_off ? (long long)(intptr_t)(ps1ram + link_off) : 0;
}
static u8 *lookup(s32 id) { event(KLOOK, (u32)id, 0, 0); return found_off ? ps1ram + found_off : NULL; }
static void pool(int kind, long long a) { event(KPOOL + kind, hoff(a), 0, 0); }
static u32 desc(void) { return w(TAB + 4 * ram[ACT + 2]) - PS1_KSEG0_BASE; }
static void cp(u32 dst, u32 src, u32 n) { memcpy(ram + dst, ram + src, n); }
/* The asm, store by store; flaw > 0 is a control that must be caught. */
static void model(int flaw) {
    u32 i, part, v;
    u16 old_b0;
    ram[ACT] |= 2;
    if (flaw == 1) event(FTG_F9C4, ACT, 0, 0);
    ram[ACT + 6] |= 0x20;
    if (flaw != 1) event(FTG_F9C4, ACT, 0, 0);
    sw(ACT + 0x158, 0x02800280u);
    sw(ACT + 0x15C, 0x280);
    sh(ACT + 0x15E, 0);
    for (i = 0; i < (flaw == 2 ? 8u : 9u); i++) sh(ACT + 0x1C6 - 8 * i, 0x4210);
    sh(ACT + 0x54, 0); sh(ACT + 0x58, 0);
    sw(ACT + 0x64, 0); sw(ACT + 0x44, 0); sw(ACT + 0x48, 0);
    ram[ACT + 0xD] = 0;
    sh(SUB, 0x467C); sh(SUB + 0xD8, 0); sw(SUB + 4, 0); sw(SUB + 8, 0);
    event(FTG_6478, SUB + 0x38, 0, 0xFFFFFFA0u);
    sh(SUB + 0xC, 0);
    event(KLOOK, (u32)(s32)(s8)ram[ACT + 0xC], 0, 0);
    ram[SUB + 0xE] = 0; sw(SUB + 0xA4, 0); sw(SUB + 0xAC, 0); ram[SUB + 0xF] = 0; sw(SUB + 0xB4, 0);
    if (flaw != 3) sw(SUB + 0x60, found_off ? PS1_KSEG0_BASE + found_off : 0);
    sw(SUB + 0x64, 0); sw(SUB + 0xCC, 0); sw(SUB + 0xE4, 0); sw(SUB + 0xE8, 0); sw(SUB + 0x98, 0); sw(SUB + 0x9C, 0);
    old_b0 = h(ACT + 0xB0);
    sh(SUB + 0xDC, 0);
    sw(SUB + 0xE0, PS1_KSEG0_BASE + 0x11AAF0u);
    sh(SUB + 0xA2, old_b0); sh(SUB + 0xA0, old_b0);
    for (i = 0; i < (flaw == 4 ? 1u : 2u); i++) {
        part = SUB + i * 0x14;
        sw(part + 0x18, 0); sw(part + 0x1C, 0); sw(part + 0x70, 0); sw(part + 0x74, 0);
        v = (u32)ram[desc() + (flaw == 5 ? 0xB : 0xA)] << 5;
        sh(part + 0x22, v); sh(part + 0x20, v);
        v = (u32)ram[desc() + 0xB] << 5;
        sh(part + 0x7A, v); sh(part + 0x78, v);
    }
    v = (u32)ram[desc() + 8] << 5;
    sw(ACT + 0x78, PS1_KSEG0_BASE + 0x11AB48u);
    sw(ACT + 0x10, 0);
    sh(ACT + 0x6E, v); sh(ACT + 0xB0, v); sh(ACT + 0xB2, v);
    if (ram[ACT + 3] == 0) {
        ram[ACT + 8] = 3; ram[ACT + 9] = 1; sh(ACT + 0xA, 0);
        event(FTG_22A8, ACT, 0, 0);
        if (flaw != 6) ram[ACT + 0xE] = 0;
        sh(SUB + 0xDA, 0xFFFF);
    } else if (ram[ACT + 3] == 1) {
        ram[ACT + 8] = 1; ram[ACT + 9] = 0; sh(ACT + 0xA, 0);
        if (flaw == 7) event(FTG_22A8, ACT, ram[ACT + 0xA4], ram[ACT + 0xAC]);
        else event(FTG_22A8, ACT, ram[ACT + 0xAC], ram[ACT + 0xA4]);
        sh(SUB + 0xDA, 0xFFFF);
        if (flaw != 8) sh(SUB, h(SUB) | 0x2000);
    }
    event(KLINK, 0, 0, 0);
    if (link_off) {
        sw(SUB + 0xD0, PS1_KSEG0_BASE + link_off);
        ram[link_off] = 1; ram[link_off + 2] = 0x31; ram[link_off + 4] = 0; ram[link_off + 3] = 0;
        cp(link_off + 0x14, ACT + 0x14, flaw == 9 ? 0x10 : 0x18);
        cp(link_off + 0x54, ACT + 0x54, 8);
        if (flaw != 10) ram[link_off + 0xC] = ram[ACT + 1];
    } else if (flaw != 11) {
        event(KPOOL + FTP_187C, ACT, 0, 0);
    }
    event(FTG_ST0B_48FC, ACT, 0, 0);
}
static void fixture(u32 i) {
    u32 j;
    ram = initial;
    for (j = 0; j < PS1_RAM_SIZE; j++) ram[j] = (u8)(j * 29u + i * 7u);
    for (j = 0; j < 0x470; j++) ram[ACT + j] = (u8)rnd();
    for (j = 0; j < 0x60; j++) ram[LINK + j] = (u8)rnd();
    for (j = 0; j < 256 * 16; j++) ram[DESC + j] = (u8)rnd();
    for (j = 0; j < 256; j++) sw(TAB + 4 * j, PS1_KSEG0_BASE + DESC + 16 * ((j * 37u + i) & 255));
    sw(0x9884C, PS1_KSEG0_BASE + TAB);
    ram[ACT + 3] = (u8)(i % 3 == 2 ? (rnd() | 2) : i % 3);
    if (i % 7 == 0) ram[ACT + 0xC] = (u8)(0x80 | rnd());
    found_off = i % 5 == 1 ? 0 : FOUND + (rnd() & 0xFF0);
    link_off = i % 4 == 3 ? 0 : LINK;
}
void functest_st0b_Stg_init_lake_multipart_actor(void) {
    u8 *save = malloc(PS1_RAM_SIZE), saved_scratch[PS1_SCRATCH_SIZE];
    u32 i, k; int want, f, seen[NFLAW + 1] = {0};
    FT_CHECK(save != NULL); if (!save) return;
    memcpy(save, ps1ram, PS1_RAM_SIZE); memcpy(saved_scratch, g_scratch, sizeof saved_scratch);
    for (i = 0; i < 400; i++) {
        fixture(i);
        memcpy(expected, initial, PS1_RAM_SIZE); memset(logs, 0, sizeof logs);
        ram = expected; which = 0; nlog = 0; model(0); want = nlog;
        memcpy(ps1ram, initial, PS1_RAM_SIZE); memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE); memset(scratch_expected, 0x6B, PS1_SCRATCH_SIZE);
        ram = ps1ram; which = 1; nlog = 0;
        ft_gen_hook = hook; ft_hook_st08_hit = link_hook; ft_hook_Nearobj_lookup_id = lookup; ft_hook_pool = pool;
        st0b__Stg_init_lake_multipart_actor((StgRec *)(ps1ram + ACT));
        ft_gen_hook = NULL; ft_hook_st08_hit = NULL; ft_hook_Nearobj_lookup_id = NULL; ft_hook_pool = NULL;
        FT_CHECK(nlog == want); FT_CHECK(memcmp(logs[0], logs[1], sizeof logs[0]) == 0);
        k = 0; while (k < PS1_RAM_SIZE && expected[k] == ps1ram[k]) k++;
        if (k != PS1_RAM_SIZE) printf("  case %u: first difference at ram 0x%X: got %02X, want %02X\n", i, k, ps1ram[k], expected[k]);
        FT_CHECK(k == PS1_RAM_SIZE); FT_CHECK(memcmp(scratch_expected, g_scratch, PS1_SCRATCH_SIZE) == 0);
        for (f = 1; f <= NFLAW; f++) {
            memcpy(flawed, initial, PS1_RAM_SIZE); memset(logs[2], 0, sizeof logs[2]);
            ram = flawed; which = 2; nlog = 0; model(f);
            if (nlog != want || memcmp(logs[0], logs[2], sizeof logs[0]) != 0 || memcmp(flawed, expected, PS1_RAM_SIZE) != 0) seen[f]++;
        }
    }
    for (f = 1; f <= NFLAW; f++) FT_CHECK(seen[f] >= 3);
    FT_CHECK(ft_gen_hook == NULL);
    memcpy(ps1ram, save, PS1_RAM_SIZE); memcpy(g_scratch, saved_scratch, sizeof saved_scratch); free(save);
}
