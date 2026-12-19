/* DATA-OK: synthetic handler/bound records, player words and request bytes. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include "ovl/st06_decls.h"
#include <string.h>

void st06__Stg_advance_player_entry1(StgHdlRec *);
static u8 *active, *bound;
static u8 actor_before[sizeof(StgRec)], actor_expected[sizeof(StgRec)];
static u8 bound_before[sizeof(StgRec)], bound_expected[sizeof(StgRec)];
static u8 player_before[sizeof(PL_WORK)], player_expected[sizeof(PL_WORK)];
static u8 request_expected[6];
static unsigned calls;
static void put16(u8 *p, unsigned value) { u16 bits = value; memcpy(p, &bits, 2); }
static void put32(u8 *p, u32 value) { memcpy(p, &value, 4); }
static void read_request(u8 out[6]) {
    out[0] = D_800C356C; out[1] = D_800C356D;
    out[2] = Stage_request_stage; out[3] = Stage_request_entry;
    out[4] = D_800C3570; out[5] = D_800C3571;
}
static void write_request(const u8 in[6]) {
    D_800C356C = in[0]; D_800C356D = in[1];
    Stage_request_stage = in[2]; Stage_request_entry = in[3];
    D_800C3570 = in[4]; D_800C3571 = in[5];
}
static void check_memory(void) {
    u8 request[6];
    read_request(request);
    FT_CHECK(memcmp(active, actor_expected, sizeof actor_expected) == 0);
    FT_CHECK(memcmp(bound, bound_expected, sizeof bound_expected) == 0);
    FT_CHECK(memcmp(Player_work, player_expected, sizeof player_expected) == 0);
    FT_CHECK(memcmp(request, request_expected, sizeof request) == 0);
}
static long long finish(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_F158 && calls == 0);
    check_memory();
    active[0xA] = actor_expected[0xA] = 0x93;
    active[0xB] = actor_expected[0xB] = 0x27;
    put32(player_expected + 0x430, 0xAABBCCDDu);
    memcpy(&((PL_WORK *)Player_work)->savedFix.z, player_expected + 0x430, 4);
    put16(bound + 0x44, 0x7654);
    put16(bound_expected + 0x44, 0x7654);
    request_expected[0] = 0x96;
    request_expected[2] = 0x35;
    write_request(request_expected);
    calls++;
    return 0;
}
static void run_case(u32 frame, u32 fixed) {
    static const u8 initial_request[] = {0x83, 0xB7, 0x29, 0x4B, 0x6D, 0xEF};
    u32 sum = (u32)((unsigned long long)fixed + 5 * 65536);
    put32(actor_before + 0x10, frame);
    put32(actor_before + 0x24, PS1_A(bound));
    put32(player_before + 0x430, fixed);
    memcpy(active, actor_before, sizeof actor_before);
    memcpy(bound, bound_before, sizeof bound_before);
    memcpy(Player_work, player_before, sizeof player_before);
    memcpy(actor_expected, actor_before, sizeof actor_expected);
    memcpy(bound_expected, bound_before, sizeof bound_expected);
    memcpy(player_expected, player_before, sizeof player_expected);
    memcpy(request_expected, initial_request, sizeof request_expected);
    write_request(initial_request);
    if (frame == 1) put16(bound_expected + 0x44, 64);
    put32(player_expected + 0x430, sum);
    put16(player_expected + 0x43C, sum / 65536);
    if (frame == 150) {
        static const u8 requested[] = {1, 0, 6, 1, 255, 10};
        memcpy(request_expected, requested, sizeof request_expected);
        actor_expected[0xB] = 1;
        actor_expected[0xA] = 0;
    }
    calls = 0;
    st06__Stg_advance_player_entry1((StgHdlRec *)active);
    FT_CHECK(calls == (frame == 150));
    check_memory();
}
void functest_st06_Stg_advance_player_entry1(void) {
    static const u32 frames[] = {0, 1, 2, 149, 150, 151, 0xFFFF, 0x10001, 0x10096, (1u << 31) + 1u, 0xFFFFFFFFu};
    static const u32 fixed[] = {0, 1, 65535, 65536, 0x7FFAFFFFu, 0x7FFB0000u, 0x7FFFFFFFu, 1u << 31, 0xFFFAFFFFu, 0xFFFB0000u, 0xFFFFFFFFu};
    static const unsigned offsets[] = {0x170000, 0x184000};
    u8 saved_actor[sizeof(StgRec)], saved_bound[sizeof(StgRec)], saved_player[sizeof(PL_WORK)], saved_request[6];
    FtGenHook *old = ft_gen_hook;
    unsigned place, i, frame, value;
    bound = ps1ram + 0x198000;
    memcpy(saved_bound, bound, sizeof saved_bound);
    memcpy(saved_player, Player_work, sizeof saved_player);
    read_request(saved_request);
    ft_gen_hook = finish;
    for (place = 0; place < 2; place++) {
        active = ps1ram + offsets[place];
        memcpy(saved_actor, active, sizeof saved_actor);
        for (i = 0; i < sizeof actor_before; i++) {
            actor_before[i] = (u8)(i * 31 + place);
            bound_before[i] = (u8)(i * 17 + 5);
        }
        for (i = 0; i < sizeof player_before; i++) player_before[i] = (u8)(i * 13 + 7);
        for (frame = 0; frame < sizeof frames / sizeof frames[0]; frame++)
            for (value = 0; value < sizeof fixed / sizeof fixed[0]; value++)
                run_case(frames[frame], fixed[value]);
        for (value = 0; value < 65536; value++) {
            u32 word = (value << 16) | ((value * 37) & 65535);
            run_case(1, word);
            run_case(150, word);
            run_case(151, word);
        }
        memcpy(active, saved_actor, sizeof saved_actor);
    }
    memcpy(bound, saved_bound, sizeof saved_bound);
    memcpy(Player_work, saved_player, sizeof saved_player);
    write_request(saved_request);
    ft_gen_hook = old;
}
