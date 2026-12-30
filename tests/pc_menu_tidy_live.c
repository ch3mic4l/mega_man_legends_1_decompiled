
/* Appended to pc_options_live.c by tests/menu_tidy_game.py (m7-menutidy20afix1): what he has in his hand and what it fires, pass by pass, so that a
 * twin of the Crosshair row can show it was played with a special weapon and that a shot of it flew. It reads the game's memory and writes nothing
 * to it. Printed, one line each, every field always there:
 *     tidy hand pass=P slot=N chosen=N allowed=N armed=N energy=N   at the first pass and whenever one of them changes: the special weapon in use
 *                                                                    (+0x170; 0: none, Triangle kicks), the START screen's choice (+0x172), whether
 *                                                                    the stage allows one (+0x44E) and it is armed (+0x44F), the slot's energy
 *     tidy shot pass=P type=T slot=N                                a shot record came to life; T is 128 + the weapon that fired it (the way of
 *                                                                    tests/pc_weapon_give.c), `slot` the weapon in use in that pass
 *     tidy action pass=P slot=N fire=XX sight=S                     a pass in which the special weapon's action runs (+0x174 & 0x40, the bit by which
 *                                                                    crosshair.c takes the special weapon's reach); `sight` the aiming marks of the list
 *                                                                    last handed to the window
 *     tidy movie pass=P                                             a pass whose display is 24 bits deep: a movie's frame (the PC game has none:
 *                                                                    LOGO, the only caller of the decoder, is not built) */
#include "gamedb.h"

extern u8 Pool_child_effect_records[];
extern GameDB Display_buffers[];

enum { TIDY_SHOT = 0x10C, TIDY_SHOTS = 16 };

void __real_pc_frame_rate_pass(unsigned pass, unsigned vblanks);
void __wrap_pc_frame_rate_pass(unsigned pass, unsigned vblanks) {
    static u8 was[TIDY_SHOTS];
    static int hand[5] = {-1, -1, -1, -1, -1};
    int slot = PLW_U8(0x170);
    int now[5] = {slot, PLW_U8(0x172), (s8)PLW_U8(0x44E), PLW_U8(0x44F), (s16)(PLW_U8(0x4FA + slot * 8) | PLW_U8(0x4FB + slot * 8) << 8)};

    if (memcmp(now, hand, sizeof(now)) != 0) {
        printf("tidy hand pass=%u slot=%d chosen=%d allowed=%d armed=%d energy=%d\n", pass, now[0], now[1], now[2], now[3], now[4]);
        memcpy(hand, now, sizeof(now));
    }
    for (int i = 0; i < TIDY_SHOTS; i++) {
        const u8 *q = Pool_child_effect_records + TIDY_SHOT * i;
        u8 type = (q[0] & 1) && q[2] >= 128 && q[2] <= 141 ? q[2] : 0;

        if (type != 0 && type != was[i]) printf("tidy shot pass=%u type=%d slot=%d\n", pass, type, slot);
        was[i] = type;
    }
    if (PLW_U8(0x174) & 0x40) printf("tidy action pass=%u slot=%d fire=%02x sight=%d\n", pass, slot, PLW_U8(0x174), sight_now);
    if (Display_buffers[0].disp.isrgb24 || Display_buffers[1].disp.isrgb24) printf("tidy movie pass=%u\n", pass);
    __real_pc_frame_rate_pass(pass, vblanks);
}
