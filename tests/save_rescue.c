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
void Sce_flag_set(unsigned n) { flags[n >> 3] |= 0x80 >> n % 8; }
static void put(unsigned n, int on) {
    Sce_flag_clear(n);
    flags[n >> 3] |= (on ? 0x80 : 0) >> n % 8;
}

/* The six doors of Uptown, a bit each, in the order of their numbers. */
static unsigned doors;
int Stage_choice_set(int stage, int record, int state) {
    static const int cells[] = {0x1B, 0x1C, 0x1D, 0x25, 0x26, 0x27};
    assert(stage == 0x19 && state == 3);
    for (int i = 0; i < 6; ++i)
        if (cells[i] == record) {
            doors |= 1u << i;
            return 1;
        }
    fprintf(stderr, "save rescue: cell %x is no door\n", record);
    assert(!"door");
}

static unsigned seed = 1226;
static unsigned roll(unsigned below) {
    seed = seed * 1103515245 + 12345;
    return (seed >> 16 & 0x7FFF) % below;
}

/* Any place but those of the three other fights. */
enum { ANYWHERE = -1 };
static void somewhere(int *stage, int *area) {
    do {
        *stage = roll(0x1F);
        *area = roll(16);
    } while ((*stage == 5 && *area == 1) || (*stage == 6 && *area == 2) || (*stage == 0x19 && *area == 0));
}

/* One save with every other flag at random. AGAIN is the flag the repair must take back, 0 when the save must stay as it is.
 * The Woods' row looks at no place, so flag 10 is set in all saves but those of the Woods.
 * GIVEN is the flag the repair must set, and then nothing else changes. */
static void check(const char *name, int stage, int area, int restoring, int set, int won, int other, int again, int given) {
    fprintf(stderr, "save rescue: %s\n", name);
    int woods = set == 0x26 || won == 0x26, anywhere = stage == ANYWHERE;
    for (int round = 0; round < 500; ++round) {
        if (anywhere) somewhere(&stage, &area);
        u8 before[256], work[sizeof Game_work];
        for (int i = 0; i < 256; ++i) flags[i] = roll(256);
        for (unsigned i = 0; i < sizeof Game_work; ++i) Game_work[i] = roll(256);
        Game_work[0x50] = stage;
        Game_work[0x51] = area;
        Game_work[0x82] = (Game_work[0x82] & ~1) | restoring;
        put(other, 0);
        if (!woods) put(0x10, 1);
        put(set, 1);
        put(won, 0);
        if (!again && !given && other) put(other, 1);
        memcpy(before, flags, sizeof flags);
        memcpy(work, Game_work, sizeof work);
        doors = 0;
        assert(pc_save_rescue() == (given ? given : again));
        assert(doors == (again == 0x34 ? 63 : 0));
        assert(!memcmp(work, Game_work, sizeof work));
        for (int n = 0; n < 0x800; ++n) {
            int was = before[n >> 3] >> (7 - n % 8) & 1;
            int want = again && (n == again || n >= 0x600) ? 0 : given && n == given ? 1 : was;
            if (Sce_flag_test(n) != want) {
                fprintf(stderr, "save rescue: flag %x is %d\n", n, !want);
                assert(!"flags");
            }
        }
    }
}

static void save(const char *name, int stage, int area, int restoring, int set, int won, int other, int again) {
    check(name, stage, area, restoring, set, won, other, again, 0);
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

    save("City Hall raid, last machine falls", 6, 2, 1, 0x626, 0x640, 0x641, 0x626);
    save("raid, walking in", 6, 2, 0, 0x626, 0x640, 0x641, 0);
    save("raid won", 6, 2, 1, 0x626, 0x641, 0x640, 0);
    save("raid, last machine not begun", 6, 2, 1, 0x628, 0x626, 0, 0);
    save("City Hall, another area", 6, 4, 1, 0x626, 0x640, 0, 0);

    check("Woods, boss dead", 0xA, 0, 1, 0x26, 0x10, 0, 0, 0x10);
    check("Woods, saved again anywhere", ANYWHERE, 0, 1, 0x26, 0x10, 0, 0, 0x10);
    save("Woods, walking in", ANYWHERE, 0, 0, 0x26, 0x10, 0, 0);
    save("before the Woods", ANYWHERE, 0, 1, 0x100, 0x26, 0, 0);
    save("Woods won", ANYWHERE, 0, 1, 0x26, 0x13, 0x10, 0);

    save("Uptown fight", 0x19, 0, 1, 0x34, 0x52, 0x13, 0x34);
    save("Uptown, walking in", 0x19, 0, 0, 0x34, 0x52, 0x13, 0);
    save("Uptown won", 0x19, 0, 1, 0x34, 0x13, 0x52, 0);
    save("Uptown not begun", 0x19, 0, 1, 0x13, 0x34, 0, 0);
    save("Uptown, another area", 0x19, 3, 1, 0x34, 0x52, 0, 0);
    return 0;
}
