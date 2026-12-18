/* DATA-OK: synthetic script, vectors and RAM, not game data. */
/* Moji_cmd_A5_aim_camera.s: first-entry reads +9,+3, bearing,+5,+7,
 * then scene 0 selects scene-hold, otherwise ordinary camera start; read
 * +1 follows the camera call. The busy query always follows the flag stores.
 * Record every argument and the slot/request state at each call, then compare
 * all RAM. The fourth look word is PS1 stack residue, zero by host convention;
 * only its first three words have assembly-defined values. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "mojislot.h"
#include "wraps.h"
#include <string.h>

s32 Moji_cmd_A5_aim_camera(MojiSlot *slot);
s32 __real_Moji_read_u16(u8 *bytes);
void __real_Camera_move_start(s32 *look, s32 distance, s32 yaw, s32 pitch);

#define SLOT 0x140000u
#define SCRIPT 0x140100u
#define TARGET 0x140200u
#define PLAYER 0xB51B0u
#define REQUEST 0x987B0u
#define SCENE 0xC4C48u
#define PITCH 0xA396Cu

enum { READ = 1, BEARING, HOLD, START, BUSY };
typedef struct {
    u32 kind, flags, script, request;
    s32 a, b, c, v[4];
    s32 to[4];
} Event;
static Event actual[8], expected[8];
static unsigned count, active;
static u32 busy_result;
static s32 bearing_result;
static u8 final[PS1_RAM_SIZE];

static u32 word(u32 off) {
    u32 v;
    memcpy(&v, ps1ram + off, sizeof(v));
    return v;
}
static void put32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, sizeof(v));
}
static void put16(u32 off, u16 v) {
    ps1ram[off] = (u8)v;
    ps1ram[off + 1] = (u8)(v >> 8);
}
static Event *record(u32 kind) {
    Event *e;
    FT_CHECK(count < 8);
    if (count >= 8)
        return &actual[7];
    e = &actual[count++];
    *e = (Event){.kind = kind, .flags = word(SLOT),
                 .script = word(SLOT + 0x6C), .request = ps1ram[REQUEST + 1]};
    return e;
}

/* Same-unit Moji_read_u16 calls use this strong double; all other tests
 * forward to the unweakened original. The decoder itself still runs here. */
s32 Moji_read_u16(u8 *bytes) {
    if (active)
        record(READ)->a = (s32)(bytes - ps1ram);
    return __real_Moji_read_u16(bytes);
}
static s32 bearing(SVECTOR *from, SVECTOR *to) {
    Event *e = record(BEARING);
    e->v[0] = from->vx;
    e->v[1] = from->vy;
    e->v[2] = from->vz;
    e->v[3] = from->pad;
    e->to[0] = to->vx;
    e->to[1] = to->vy;
    e->to[2] = to->vz;
    e->to[3] = to->pad;
    return bearing_result;
}
static void camera(u32 kind, s32 *look, s32 distance, s32 yaw, s32 pitch) {
    Event *e = record(kind);
    e->a = distance;
    e->b = yaw;
    e->c = pitch;
    memcpy(e->v, look, sizeof(e->v));
}
static void hold(s32 *look, s32 distance, s32 yaw, s32 pitch) {
    camera(HOLD, look, distance, yaw, pitch);
}
void __wrap_Camera_move_start(s32 *look, s32 distance, s32 yaw, s32 pitch) {
    if (active)
        camera(START, look, distance, yaw, pitch);
    else
        __real_Camera_move_start(look, distance, yaw, pitch);
}
static u32 busy(void) {
    record(BUSY);
    return busy_result;
}

static void run(u8 scene, u32 flags, u32 result, unsigned high) {
    static const u32 offsets[] = {9, 3, 0, 5, 7, 0, 1, 0};
    const u32 script_address = PS1_KSEG0_BASE | SCRIPT;
    const u16 request = high ? 0xABCD : 0x0102;
    const u16 distance = high ? 0x8001 : 7;
    const u16 turn = high ? 0xFEDC : 13;
    const u16 tilt = high ? 0xFFFF : 23;
    const s16 height = high ? -1234 : 37;
    const s32 base_pitch = high ? -76543 : 1987;
    u32 setup_flags = flags | 0x01000000u, end_flags;
    unsigned i, n = (flags & 0x01000000u) ? 1 : 8;
    s32 rv;

    for (i = 0; i < PS1_RAM_SIZE; ++i)
        ps1ram[i] = (u8)(i * 13u + 0x59u + high);
    put32(SLOT, flags);
    put32(SLOT + 0x6C, script_address);
    put32(REQUEST + 8, PS1_KSEG0_BASE | TARGET);
    put32(PITCH, (u32)base_pitch);
    ps1ram[SCENE] = scene;
    put16(SCRIPT + 1, request);
    put16(SCRIPT + 3, distance);
    put16(SCRIPT + 5, turn);
    put16(SCRIPT + 7, tilt);
    put16(SCRIPT + 9, (u16)height);
    put16(TARGET, (u16)-321);
    put16(TARGET + 2, (u16)-2345);
    put16(TARGET + 4, 12345);
    put16(TARGET + 6, 0x2468);
    put16(PLAYER + 0x14, 101);
    put16(PLAYER + 0x16, 202);
    put16(PLAYER + 0x18, 303);
    put16(PLAYER + 0x1A, 404);
    bearing_result = high ? -23456 : 3456;
    busy_result = result;
    memset(actual, 0, sizeof(actual));
    memset(expected, 0, sizeof(expected));
    for (i = 0; i < n; ++i) {
        Event *e = &expected[i];
        e->kind = READ;
        e->flags = setup_flags;
        e->script = script_address;
        e->request = ps1ram[REQUEST + 1];
        e->a = (s32)(SCRIPT + offsets[i]);
    }
    if (n == 8) {
        expected[2].kind = BEARING;
        expected[2].a = 0;
        expected[2].v[0] = -321;
        expected[2].v[1] = -2345;
        expected[2].v[2] = 12345;
        expected[2].v[3] = 0x2468;
        expected[2].to[0] = 101;
        expected[2].to[1] = 202;
        expected[2].to[2] = 303;
        expected[2].to[3] = 404;
        expected[5].kind = scene ? START : HOLD;
        expected[5].a = distance;
        expected[5].b = bearing_result + turn;
        expected[5].c = base_pitch + tilt;
        expected[5].v[0] = -321;
        expected[5].v[1] = -2345 + height;
        expected[5].v[2] = 12345;
        expected[5].v[3] = 0; /* host PS1_RESIDUE convention */
        expected[6].flags |= 0x10000;
        setup_flags |= 0x10000;
    }
    expected[n - 1] = (Event){.kind = BUSY, .flags = setup_flags | 0x10000000u,
                            .script = script_address,
                            .request = n == 8 ? (u8)request : ps1ram[REQUEST + 1]};
    memcpy(final, ps1ram, sizeof(final));
    end_flags = setup_flags | 0x10000000u;
    if (!result)
        end_flags &= 0xEEFFFFFFu;
    memcpy(final + SLOT, &end_flags, sizeof(end_flags));
    if (!result) {
        u32 next = script_address + 11;
        memcpy(final + SLOT + 0x6C, &next, sizeof(next));
    }
    if (n == 8)
        final[REQUEST + 1] = (u8)request;
    count = 0;
    rv = Moji_cmd_A5_aim_camera((MojiSlot *)(ps1ram + SLOT)); /* PS1-layout */
    FT_CHECK(rv == (result ? 0 : 1));
    FT_CHECK(count == n);
    for (i = 0; i < n; ++i) {
        FT_CHECK(actual[i].kind == expected[i].kind);
        FT_CHECK(actual[i].a == expected[i].a);
        FT_CHECK(actual[i].b == expected[i].b);
        FT_CHECK(actual[i].c == expected[i].c);
        FT_CHECK(memcmp(actual[i].v, expected[i].v, sizeof(actual[i].v)) == 0);
        FT_CHECK(memcmp(actual[i].to, expected[i].to, sizeof(actual[i].to)) == 0);
        FT_CHECK(actual[i].flags == expected[i].flags);
        FT_CHECK(actual[i].script == expected[i].script);
        FT_CHECK(actual[i].request == expected[i].request);
    }
    FT_CHECK(memcmp(ps1ram, final, sizeof(final)) == 0);
}

void functest_main_Moji_cmd_A5_aim_camera(void) {
    static const u8 scenes[] = {0, 1, 255};
    static const u32 flags[] = {0, 0xC4025A97u, 0x01000000u, 0xFFFFFFFFu};
    static const u32 results[] = {0, 1, 0xFFFFFFFFu};
    unsigned s, f, r, h;
    active = 1;
    ft_hook_Bearing_between_svec = bearing;
    ft_hook_Camera_is_blending = busy;
    ft_hook_camera_hold = hold;
    for (s = 0; s < 3; ++s)
        for (f = 0; f < 4; ++f)
            for (r = 0; r < 3; ++r)
                for (h = 0; h < 2; ++h)
                    run(scenes[s], flags[f], results[r], h);
    ft_hook_camera_hold = NULL;
    ft_hook_Camera_is_blending = NULL;
    ft_hook_Bearing_between_svec = NULL;
    active = 0;
}
