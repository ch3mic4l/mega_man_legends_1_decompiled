/* Independent model of Support_build_weapon_list.s: forty 0x50-byte weapon records,
 * flag queries only for indices 13..25, table reload after a successful query,
 * lookup(record, record+3), then a reloaded byte increment. Synthetic tables
 * overlap exactly as the symbol addresses do. Calls snapshot the complete record;
 * the final comparison covers all RAM and scratchpad, including untouched bytes. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>

void __real_support__Support_build_weapon_list(void);
#define WORK 0x1EF000u
#define ROWS 0x1DBF48u
#define FLAGS 0x1DC0AEu
#define SELECT 0x1DC0A4u
#define SLOT 0xB5322u
static u8 model[PS1_RAM_SIZE], scratch[PS1_SCRATCH_SIZE];
static struct Event { unsigned kind, index, arg; u8 record[0x50]; } events[53];
static unsigned count, cursor, seed, flags_seen, lookups_seen;
static int calls_ok;
/* PS1-layout: a halfword at byte offsets 0 and 1. */
static unsigned half(const u8 *p) { return p[0] | (unsigned)p[1] << 8; }
static void word(u8 *p, u32 v) { memcpy(p, &v, 4); }
static unsigned flag_result(unsigned i) { return ((i + seed) % 3) != 0; }
/* Deliberate callee effects: force the table to be re-read and the byte to wrap.
 * The last lookup also changes the selected weapon, detecting an early read. */
static void flag_effect(u8 *ram, unsigned i) { ram[ROWS + i * 8 + 6] ^= 0x69; }
static void lookup_effect(u8 *ram, unsigned i) {
    ram[WORK + i * 0x50 + 8] = (u8)(seed + i * 17);
    if (i == 39) ram[SLOT] = seed % 5;
}
static void record_event(unsigned kind, unsigned i, unsigned arg) {
    struct Event *e = &events[count++];
    e->kind = kind; e->index = i; e->arg = arg;
    memcpy(e->record, model + WORK + i * 0x50, 0x50);
}
static struct Event *next_event(unsigned kind) {
    struct Event *e;
    if (cursor >= count) { calls_ok = 0; return &events[0]; }
    e = &events[cursor++];
    if (kind != e->kind || memcmp(e->record, ps1ram + WORK + e->index * 0x50, 0x50)) calls_ok = 0;
    return e;
}
static s32 flag_hook(u32 arg) {
    struct Event *e = next_event(1);
    if (arg != e->arg) calls_ok = 0;
    flags_seen++;
    flag_effect(ps1ram, e->index);
    return flag_result(e->index);
}
static void lookup_hook(void *rec, void *key) {
    struct Event *e = next_event(2);
    /* PS1-layout: the lookup key is byte 3 of the 0x50-byte record. */
    if (rec != ps1ram + WORK + e->index * 0x50 || key != (u8 *)rec + 3) calls_ok = 0;
    lookups_seen++;
    lookup_effect(ps1ram, e->index);
}
static void asm_model(void) {
    unsigned i, off, key;
    count = 0;
    for (i = 0; i != 40; ++i) {
        off = WORK + i * 0x50;
        model[off] = 7; model[off+1] = 0xE0; model[off+2] = 0x11;
        model[off+3] = half(model + ROWS + i*8 + 6);
        if (i >= 13 && i <= 25) {
            record_event(1, i, half(model + FLAGS + i*2) + 0x4C0);
            flag_effect(model, i);
            key = flag_result(i) ? half(model + ROWS + i*8 + 6) : 5;
        } else key = half(model + ROWS + i*8 + 6);
        model[off+3] = key;
        word(model+off+8, 0);
        memcpy(model+off+0x38, model+ROWS+i*8, 8);
        word(model+off+0x40, 0x808080);
        word(model+off+0x18, 0x200); word(model+off+0x1C, 0);
        word(model+off+0x20, 0x200); word(model+off+0x24, 0);
        word(model+off+0x28, 0x200);
        record_event(2, i, 0);
        lookup_effect(model, i);
        model[off+8] = (u8)(model[off+8]+1);
    }
    key = half(model + SELECT + (s8)model[SLOT]*2);
    model[0x1DC212] = model[0x1DC213] = 0;
    model[0x1DC29A] = model[0x1DC29B] = 0;
    word(model+0x1DC268, key);
}
void functest_support_Support_build_weapon_list(void) {
    unsigned i;
    ft_hook_Sce_flag_test = flag_hook;
    ft_hook_Table_lookup_entry_support = lookup_hook;
    for (seed = 0; seed < 48; ++seed) {
        u32 rng = seed + 1;
        for (i = 0; i < PS1_RAM_SIZE; ++i) {
            rng = rng * 1664525u + 1013904223u;
            ps1ram[i] = rng >> 24;
        }
        ps1ram[SLOT] = (seed + 1) % 5;
        memcpy(model, ps1ram, sizeof(model));
        memcpy(scratch, g_scratch, sizeof(scratch));
        asm_model();
        cursor = flags_seen = lookups_seen = 0; calls_ok = 1;
        __real_support__Support_build_weapon_list();
        FT_CHECK(calls_ok && cursor == 53 && flags_seen == 13 && lookups_seen == 40);
        FT_CHECK(memcmp(ps1ram, model, sizeof(model)) == 0);
        FT_CHECK(memcmp(g_scratch, scratch, sizeof(scratch)) == 0);
    }
    ft_hook_Sce_flag_test = NULL;
    ft_hook_Table_lookup_entry_support = NULL;
}
