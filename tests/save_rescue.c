#include "../src/pc/features/save_rescue.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef unsigned char u8;
signed char Game_work[0x210];
static u8 flags[256];

/* The game's numbering: flag 0 is the top bit of byte 0. */
int Sce_flag_test(unsigned n) { return flags[n >> 3] >> (7 - n % 8) & 1; }
void Sce_flag_clear(unsigned n) { flags[n >> 3] &= ~(0x80 >> n % 8); }
static void put(unsigned n, int on) {
    Sce_flag_clear(n);
    flags[n >> 3] |= (on ? 0x80 : 0) >> n % 8;
}

static unsigned seed = 1226;
static unsigned roll(unsigned below) {
    seed = seed * 1103515245 + 12345;
    return (seed >> 16 & 0x7FFF) % below;
}

/* One save with every other flag at random. AGAIN is the flag the repair must take back, 0 when the save must stay as it is. */
static void save(const char *name, int stage, int area, int restoring, int set, int won, int other, int again) {
    fprintf(stderr, "save rescue: %s\n", name);
    for (int round = 0; round < 500; ++round) {
        u8 before[256], work[sizeof Game_work];
        for (int i = 0; i < 256; ++i) flags[i] = roll(256);
        for (unsigned i = 0; i < sizeof Game_work; ++i) Game_work[i] = roll(256);
        Game_work[0x50] = stage;
        Game_work[0x51] = area;
        Game_work[0x82] = (Game_work[0x82] & ~1) | restoring;
        put(other, 0);
        put(set, 1);
        put(won, 0);
        if (!again && other) put(other, 1);
        memcpy(before, flags, sizeof flags);
        memcpy(work, Game_work, sizeof work);
        assert(pc_save_rescue() == again);
        assert(!memcmp(work, Game_work, sizeof work));
        for (int n = 0; n < 0x800; ++n) {
            int was = before[n >> 3] >> (7 - n % 8) & 1;
            int want = again && (n == again || n >= 0x600) ? 0 : was;
            if (Sce_flag_test(n) != want) {
                fprintf(stderr, "save rescue: flag %x is %d\n", n, !want);
                assert(!"flags");
            }
        }
    }
}

int main(void) {
    /* name, stage, area, Continue, flag set, flag clear, a third flag (set when nothing may change), flag to take back */
    save("Downtown attack", 5, 1, 1, 9, 0x59, 0x52D, 9);
    save("walking in", 5, 1, 0, 9, 0x59, 0x52D, 0);
    save("attack won", 5, 1, 1, 9, 0x5A, 0x59, 0);
    save("attack not begun", 5, 1, 1, 0x59, 9, 0x5A, 0);
    save("attack neither begun nor won", 5, 1, 1, 0x5A, 9, 0, 0);
    save("other area", 5, 0, 1, 9, 0x59, 0, 0);
    save("other area above", 5, 3, 1, 9, 0x59, 0, 0);
    save("other stage", 6, 1, 1, 9, 0x59, 0, 0);
    save("other stage below", 4, 1, 1, 9, 0x59, 0, 0);
    return 0;
}
