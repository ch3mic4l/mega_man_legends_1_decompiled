/* DATA-OK: synthetic records and constants from the argument/store instructions. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>

void st06__St06_queue_joint_4_near_entry(StgRec *);

static u8 *active;
static u8 entry[sizeof(StgRec)];
static int calls, mutate;

static s32 effect(u8 *joint, s32 count, s32 zero, s32 mode, s32 kind,
                  u8 *words, s32 colour, s32 last1, s32 last2) {
    FT_CHECK(joint == active + 0x1A0);
    FT_CHECK(count == 0x20 && zero == 0 && mode == 0xA000);
    FT_CHECK(kind == entry[1]);
    FT_CHECK(words == active + 0x2D0);
    FT_CHECK(colour == 0x64000010 && last1 == 0 && last2 == 0);
    FT_CHECK(memcmp(active, entry, sizeof entry) == 0);
    calls++;
    if (mutate) {
        /* A callee may write both words before the caller clears only the first. */
        u32 result[2] = {0x12345678, 0x9ABCDEF0};
        memcpy(words, result, sizeof result);
    }
    return -19; /* The return value is ignored. */
}

void functest_st06_St06_queue_joint_4_near_entry(void) {
    static const unsigned offsets[] = {0x170000, 0x184000, 0x198000};
    u8 saved[sizeof(StgRec)], expected[sizeof(StgRec)];
    FtEffect41BC *old = ft_hook_Nearobj_append_single;
    unsigned place, kind, i;
    ft_hook_Nearobj_append_single = effect;
    for (place = 0; place < sizeof offsets / sizeof offsets[0]; place++) {
        active = ps1ram + offsets[place];
        memcpy(saved, active, sizeof saved);
        for (kind = 0; kind < 256; kind++) for (mutate = 0; mutate < 2; mutate++) {
            for (i = 0; i < sizeof entry; i++) entry[i] = (u8)(i * 37 + kind + 13);
            entry[1] = kind;
            memcpy(active, entry, sizeof entry);
            memcpy(expected, entry, sizeof expected);
            if (mutate) {
                u32 result[2] = {0x12345678, 0x9ABCDEF0};
                memcpy(expected + 0x2D0, result, sizeof result);
            }
            /* Assembly: sw zero,0x2D0(s0), after the jal. */
            memset(expected + 0x2D0, 0, 4);
            calls = 0;
            st06__St06_queue_joint_4_near_entry((StgRec *)active);
            FT_CHECK(calls == 1);
            FT_CHECK(memcmp(active, expected, sizeof expected) == 0);
        }
        memcpy(active, saved, sizeof saved);
    }
    ft_hook_Nearobj_append_single = old;
}
