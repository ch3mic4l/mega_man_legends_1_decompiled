/* LOGO.EXE: func_80011940 alone, cut out of main.c for its own compiler setting (-fno-expensive-optimizations,
 * docs/compiler.md D1 amendment of 2026-11-02): with it, the address of D_80059C40 is formed again before each of the
 * three Logo_cd_control_b calls, as in the original. */
#include "common.h"
#include "memmap.h"
#include "psyq/libcd.h"

extern u8 Logo_strip_ready[4];
extern volatile u8 D_80059BC8;
extern u8 D_80059BD4;
extern u8 Logo_cd_errors;
extern u8 D_80059C40[8];
extern u8 D_80059C74;
extern s32 Logo_frame_parity;
extern s32 D_80059BB0;
extern s32 D_80059BA4;
extern s32 D_80059B90;
extern u32 D_80059BA8;
extern s32 Logo_strip_write_idx;

void Logo_cd_control_b(u8 cmd, u8 *param, u8 *result);
void Logo_cd_ready_cb(u8 intr, u8 *result);

typedef struct { s32 pos; s32 last_frame; u32 unk8; } LogoFileEnt;
extern LogoFileEnt D_8001D3DC[];

void func_80011940(s32 idx) {
    u8 loc[4];
    u8 filter[4];

    Logo_strip_ready[3] = 0;
    Logo_strip_ready[2] = 0;
    Logo_strip_ready[1] = 0;
    Logo_strip_ready[0] = 0;
    D_80059BC8 = 1;
    D_80059C74 = 7;
    Logo_cd_errors = 0;
    D_80059BD4 = 0;
    D_80059B90 = 0;
    D_80059BA4 = 0;
    Logo_frame_parity = 0;
    Logo_strip_write_idx = 0;
    D_80059BA8 = LOGO_STRIP_BUF;
    CdIntToPos(D_8001D3DC[idx].pos, loc);
    D_80059BB0 = D_8001D3DC[idx].last_frame;
    filter[1] = 1;
    filter[0] = 1;
    CdReadyCallback(Logo_cd_ready_cb);
    Logo_cd_control_b(0xD, filter, D_80059C40);
    Logo_cd_control_b(2, loc, D_80059C40);
    Logo_cd_control_b(0x1B, NULL, D_80059C40);
}
