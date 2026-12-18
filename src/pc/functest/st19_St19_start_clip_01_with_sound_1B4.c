/* DATA-OK: synthetic records; the model uses the asm's byte offsets and call order. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st19__St19_start_clip_01_with_sound_1B4(StgRec *);
static u8 *active;
static u8 at_animation[sizeof(StgRec)], at_sound[sizeof(StgRec)], final[sizeof(StgRec)];
static u8 animation_state, sound_flags;
static u32 sound_link;
static int phase;

static long long animation(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_22A8 && phase == 0);
    FT_CHECK((u8 *)(intptr_t)a == active && b == 1 && c == 0);
    FT_CHECK(memcmp(active, at_animation, sizeof at_animation) == 0);
    active[9] = animation_state;
    phase = 1;
    return 0;
}
static void sound(s16 id, void *pos) {
    FT_CHECK(phase == 1 && id == 0x1B4 && pos == active + 0x14);
    FT_CHECK(memcmp(active, at_sound, sizeof at_sound) == 0);
    active[0x34D] = sound_flags;
    memcpy(active + 0x310, &sound_link, 4);
    phase = 2;
}
static void release(int kind, long long a) {
    FT_CHECK(phase == 2 && kind == FTP_18D8);
    FT_CHECK((u8 *)(intptr_t)a == PS1_P(u8, sound_link));
    FT_CHECK(memcmp(active, final, sizeof final) == 0);
    phase = 3;
}

void functest_st19_St19_start_clip_01_with_sound_1B4(void) {
    static const unsigned offsets[] = {0x170000, 0x184000};
    static const u8 states[] = {0, 1, 127, 255};
    u8 saved[sizeof(StgRec)];
    FtGenHook *oldgen = ft_gen_hook;
    FtSound *oldsound = ft_hook_Sound_queue_command_at;
    FtPoolHook *oldpool = ft_hook_pool;
    unsigned place, flags, state, i;
    ft_gen_hook = animation;
    ft_hook_Sound_queue_command_at = sound;
    ft_hook_pool = release;
    for (place = 0; place < sizeof offsets / sizeof offsets[0]; place++) {
        active = ps1ram + offsets[place];
        memcpy(saved, active, sizeof saved);
        for (flags = 0; flags < 256; flags++) for (state = 0; state < 4; state++) {
            u32 oldlink = PS1_A(ps1ram + 0x190000);
            for (i = 0; i < sizeof at_animation; i++) active[i] = (u8)(i * 29 + flags + 7);
            active[9] = (u8)(states[state] ^ 0x7F);
            active[0x34D] = (u8)(flags ^ 1); /* opposite of the post-sound decision */
            active[0x30D] = (u8)(flags ^ 1); /* wrong-offset mutant must disagree */
            memcpy(active + 0x310, &oldlink, 4);
            memcpy(at_animation, active, sizeof at_animation);
            at_animation[0xAC] = 1; /* sb in the animation call's delay slot */
            animation_state = states[state];
            memcpy(at_sound, at_animation, sizeof at_sound);
            at_sound[9] = (u8)(animation_state + 1); /* reload after animation */
            sound_flags = flags;
            sound_link = place ? PS1_A(ps1ram + 0x19C000) : (PS1_A(ps1ram + 0x198000) | 0x20000000u);
            memcpy(final, at_sound, sizeof final);
            final[0x34D] = sound_flags;
            memcpy(final + 0x310, &sound_link, 4);
            phase = 0;
            st19__St19_start_clip_01_with_sound_1B4((StgRec *)active);
            FT_CHECK(phase == ((flags & 1) ? 3 : 2));
            FT_CHECK(memcmp(active, final, sizeof final) == 0);
        }
        memcpy(active, saved, sizeof saved);
    }
    ft_gen_hook = oldgen;
    ft_hook_Sound_queue_command_at = oldsound;
    ft_hook_pool = oldpool;
}
