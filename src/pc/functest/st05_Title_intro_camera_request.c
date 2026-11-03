/* DATA-OK: synthetic title records and camera parameters, not game data. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/titlectl.h"
#include <string.h>

void st05__Title_intro_camera_request(TitleCtl *);
#define REC 0x1a0000u
#define CAMERA 0xc3560u
static int calls;
static unsigned callee_state;
static u8 at_call[sizeof(TitleCtl)];

static void put16(u8 *p, unsigned off, u16 value) { memcpy(p + off, &value, 2); }
static long long start(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_17C30 && a == 10 && b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram + REC, at_call, sizeof at_call) == 0);
    calls++;
    ps1ram[REC + 4] = callee_state;
    return 0;
}

/* The asm has three active states; the start call precedes the state reload.
 * Its terminal state fills the request's signed position, yaw, bytes and modes,
 * then disables the controller. Check every byte of both affected records. */
void functest_st05_Title_intro_camera_request(void) {
    static const s16 fades[] = {-32768, -1, 0, 1, 32767};
    static const unsigned after_call[] = {0, 254, 255};
    u8 saved[sizeof(TitleCtl)], saved_camera[24], saved_fade[2];
    u8 expected[sizeof(TitleCtl)], camera[24];
    FtGenHook *saved_hook = ft_gen_hook;
    unsigned state, fi, mi;
    memcpy(saved, ps1ram + REC, sizeof saved);
    memcpy(saved_camera, ps1ram + CAMERA, sizeof saved_camera);
    memcpy(saved_fade, ps1ram + 0x98a72, 2);
    ft_gen_hook = start;
    for (state = 0; state < 256; state++) for (fi = 0; fi < 5; fi++)
    for (mi = 0; mi < 3; mi++) {
        memset(ps1ram + REC, 0xa5, sizeof saved);
        ps1ram[REC + 4] = state;
        memset(ps1ram + CAMERA, 0x5a, sizeof camera);
        put16(ps1ram, 0x98a72, (u16)fades[fi]);
        memcpy(expected, ps1ram + REC, sizeof expected);
        memcpy(at_call, expected, sizeof at_call);
        memcpy(camera, ps1ram + CAMERA, sizeof camera);
        callee_state = after_call[mi];
        if (!state) expected[4] = (callee_state + 1) & 255u;
        if (state == 1 && fades[fi] == 0) expected[4] = 2;
        if (state == 2) {
            put16(camera, 0, (u16)-64);
            put16(camera, 2, (u16)-1);
            put16(camera, 4, 208);
            put16(camera, 10, 1024);
            camera[12] = camera[16] = 2;
            camera[13] = 0;
            camera[14] = 15;
            camera[15] = 1;
            camera[17] = 255;
            expected[0] = 0;
        }
        calls = 0;
        st05__Title_intro_camera_request((TitleCtl *)(ps1ram + REC));
        FT_CHECK(calls == (state == 0));
        FT_CHECK(memcmp(ps1ram + REC, expected, sizeof expected) == 0);
        FT_CHECK(memcmp(ps1ram + CAMERA, camera, sizeof camera) == 0);
    }
    ft_gen_hook = saved_hook;
    memcpy(ps1ram + REC, saved, sizeof saved);
    memcpy(ps1ram + CAMERA, saved_camera, sizeof saved_camera);
    memcpy(ps1ram + 0x98a72, saved_fade, 2);
}
