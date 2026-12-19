/* DATA-OK: synthetic record, player bytes, table entries and call results.
 * Models the stores and calls in 80100C10..80100E34. Doubles compare both
 * records at every call boundary, including the final indirect dispatch. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include <stdint.h>
#include <string.h>

void st10__St10_step_message_scene_player_cues(StgRec *);
extern u8 St10_message_scene_cues[], St10_message_scene_camera_commands[];
extern u8 D_800A395C;
extern u32 D_80098A58;
extern u32 D_800BC7F0[];

#define RECORD (ps1ram + 0x1C8000)
#define HANDLER_ADDRESS (PS1_KSEG0_BASE + 0x11040u)
#define SIGN_BIT (1u << 31)
enum { CUE_HANDLER = -1 };

typedef struct {
    u8 record[sizeof(StgRec)];
    u8 player[sizeof(PL_WORK)];
    u32 script;
    u8 release;
} CueImage;

typedef struct {
    CueImage image;
    int kind;
    long long a, b, c;
    s32 result;
} CueCall;

static CueCall calls[6];
static unsigned count, next;
static int clear_phase_on_release;

static void put16(u8 p[static 2], u16 value) {
    p[0] = (u8)value;
    p[1] = (u8)(value >> 8);
}

static void put32(u8 p[static 4], u32 value) {
    put16(p, (u16)value);
    put16(p + 2, (u16)(value >> 16));
}

static void check_image(const CueImage *image) {
    FT_CHECK(memcmp(RECORD, image->record, sizeof image->record) == 0);
    FT_CHECK(memcmp(Player_work, image->player, sizeof image->player) == 0);
    FT_CHECK(D_800BC7F0[0] == image->script);
    FT_CHECK(D_800A395C == image->release);
}

static void expect(const CueImage *image, int kind, long long a, long long b, long long c, s32 result) {
    calls[count++] = (CueCall){*image, kind, a, b, c, result};
}

static void converted_position(u8 pos[static 6]) {
    put16(pos, 0x8123);
    put16(pos + 2, 0x4567);
    put16(pos + 4, 0xFEDC);
}

static long long observe(int kind, long long a, long long b, long long c) {
    const CueCall *call;
    PL_WORK *pl = (PL_WORK *)Player_work;

    FT_CHECK(next < count);
    if (next >= count)
        return 0;
    call = &calls[next++];
    FT_CHECK(kind == call->kind && a == call->a && b == call->b && c == call->c);
    check_image(&call->image);
    if (kind == FTG_30150)
        converted_position((u8 *)&pl->savedPos);
    if (kind == FTG_42314 && clear_phase_on_release)
        RECORD[6] = 0;
    if (kind == CUE_HANDLER)
        RECORD[5] = 0xD3;
    return call->result;
}

static void handler(StgHdlRec *record) {
    observe(CUE_HANDLER, (intptr_t)record, 0, 0);
}

static const Ps1FnEntry entries[] = {{HANDLER_ADDRESS, (void (*)(void))handler}};
static const char *const names[] = {"synthetic_cue_handler"};
static const Ps1FnTable dispatch = {entries, names, 1, NULL, 0};

static void model(CueImage *image, u32 countdown, u32 flags, int ready, u8 kind, s32 random_value) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    unsigned phase = image->record[6];

    if (phase == 0) {
        expect(image, FTG_42238, (intptr_t)Player_work, 0, 0, ready);
        if (ready) {
            expect(image, FTG_1F1DC, 0, 0, 0, 0);
            expect(image, FTG_E6C0, 0, 0, 0, 0);
            image->script = PS1_A(St10_message_scene_camera_commands);
            put32(image->record + 0xA4, PS1_A(St10_message_scene_cues));
            image->player[8] = 3;
            image->player[9] = 1;
            put32(image->player + 0x428, (u32)-0x1000000);
            put32(image->player + 0x42C, 0xFFFF0000);
            put32(image->player + 0x430, 0xFEDD0000);
            image->player[0xBD] |= 0x10;
            expect(image, FTG_30150, (intptr_t)&pl->savedFix,
                   (intptr_t)&pl->savedPos, 0, 0);
            converted_position(image->player + 0x438);
            put16(image->player + 0x442, 0x800);
            put16(image->player + 0x440, 0);
            put16(image->player + 0x444, 0);
            image->player[0x448] = 0x30;
            put32(image->record + 0xC, 10);
            image->record[6]++;
            expect(image, FTG_53A08, 1, 0, 0, 0);
        }
    } else if (phase == 1) {
        countdown--;
        put32(image->record + 0xC, countdown);
        if (countdown & SIGN_BIT) {
            image->player[0x448] = 0x32;
            image->record[6]++;
        }
    } else if (phase == 2 && (image->player[0xA7] & 0x80)) {
        expect(image, FTG_RAND, 0, 0, 0, random_value);
        put32(image->record + 0xC, ((u32)random_value & 31) + 16);
        image->record[6]--;
    }
    if ((phase == 1 || phase == 2) && !(flags & SIGN_BIT)) {
        image->release = 1;
        image->record[0] = 0;
        expect(image, FTG_42314, (intptr_t)Player_work, 0, 0, 0);
        if (clear_phase_on_release)
            image->record[6] = 0;
    }
    if (image->record[6] != 0 && kind != 0xFF) {
        expect(image, CUE_HANDLER, (intptr_t)RECORD, 0, 0, 0);
        image->record[5] = 0xD3;
    }
}

void functest_st10_St10_step_message_scene_player_cues(void) {
    static const u32 countdowns[] = {0, 1, 0x100, 0x10000, SIGN_BIT, 0xFFFFFFFFu};
    const u32 saved_flags = D_80098A58;
    FtGenHook *old_hook = ft_gen_hook;
    CueImage saved, wanted;
    u8 saved_table[8];
    unsigned phase, i, options;

    memcpy(saved.record, RECORD, sizeof saved.record);
    memcpy(saved.player, Player_work, sizeof saved.player);
    memcpy(saved_table, St10_message_scene_cues, sizeof saved_table);
    saved.script = D_800BC7F0[0];
    saved.release = D_800A395C;
    ft_gen_hook = observe;
    pc_r4_install(&dispatch);

    for (phase = 0; phase < 4; phase++) for (i = 0; i < sizeof countdowns / sizeof countdowns[0]; i++) {
        for (options = 0; options < 32; options++) {
            u8 kind = options & 4 ? 0xFF : 0xFE;
            u32 flags = options & 8 ? SIGN_BIT : 0;
            s32 random_value = (s32)(0x10203040u + 7 * i);

            memset(wanted.record, 0xA5, sizeof wanted.record);
            memset(wanted.player, 0x52, sizeof wanted.player);
            wanted.record[6] = (u8)phase;
            wanted.player[0xA7] = options & 2 ? 0x80 : 0x7F;
            wanted.script = 0x12345678;
            wanted.release = 0x5B;
            clear_phase_on_release = (options & 16) != 0;
            put32(wanted.record + 0xC, countdowns[i]);
            put32(wanted.record + 0xA4, phase == 0 ? 0 : PS1_A(St10_message_scene_cues));
            put32(St10_message_scene_cues, 0x12A56E00u | kind);
            put32(St10_message_scene_cues + 4, HANDLER_ADDRESS);
            memcpy(RECORD, wanted.record, sizeof wanted.record);
            memcpy(Player_work, wanted.player, sizeof wanted.player);
            D_800BC7F0[0] = wanted.script;
            D_800A395C = wanted.release;
            D_80098A58 = flags;
            count = next = 0;
            model(&wanted, countdowns[i], flags, options & 1, kind, random_value);
            st10__St10_step_message_scene_player_cues((StgRec *)RECORD);
            FT_CHECK(next == count && D_80098A58 == flags);
            check_image(&wanted);
            FT_CHECK(memcmp(St10_message_scene_cues, (u8[]){kind, 0x6E, 0xA5, 0x12}, 4) == 0);
        }
    }

    pc_r4_install(NULL);
    ft_gen_hook = old_hook;
    D_80098A58 = saved_flags;
    D_800BC7F0[0] = saved.script;
    D_800A395C = saved.release;
    memcpy(St10_message_scene_cues, saved_table, sizeof saved_table);
    memcpy(Player_work, saved.player, sizeof saved.player);
    memcpy(RECORD, saved.record, sizeof saved.record);
    check_image(&saved);
    FT_CHECK(D_80098A58 == saved_flags);
    FT_CHECK(memcmp(St10_message_scene_cues, saved_table, sizeof saved_table) == 0);
}
