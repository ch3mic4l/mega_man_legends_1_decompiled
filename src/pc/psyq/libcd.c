/* Psy-Q LIBCD, natively (docs/pc-port/cd-layer.md, "CD layer"): the eleven calls the game's C makes, over the drive model in
 * src/pc/cd/. The API level (what CdSync returns, what the callbacks receive) is psx-spx's interrupt numbers and the
 * way the game's own loader uses the calls (src/main/cd_loader.c); where that settles nothing the choice is marked
 * [A] and listed in the doc. Buffers are host pointers: callers pass PS1_P / MEMMAP_PTR values. */
#include "psyq/libcd.h"

#include "cd_drive.h"
#include "runtime.h"

/* Initialises the drive and returns 1 when its Init command has completed. [A] with no image open it is a loud
 * failure: the game's loop `while (CdInit() == 0)` would spin forever on a drive that never answers. [R] it returns 1 after
 * about 1100 ticks of model time (cd_model.h). */
s32 CdInit(void) {
    pc_cd_drive_init();
    return 1;
}

s32 CdReset(s32 mode) {
    pc_cd_drive_reset(mode);
    return 1;
}

/* [R] Blocks (the original does): waits for a command still in flight, issues this one and waits for its first response,
 * so it returns 1, never 0 (the game's `while (CdControl(...) == 0)` loops run once). A callback of a command that ends
 * with that response ran before it returns. Callable from a callback (the game's ready callbacks issue Pause) [R]. */
s32 CdControl(u8 cmd, u8 *param, u8 *result) {
    return pc_cd_drive_command(cmd, param, result, 0);
}

/* [R] Like CdControl, but waits for the command's last response: Pause's and SeekP's INT2 and their callback come inside
 * the call (which is why the game's loader may call it after a CdSync). */
s32 CdControlB(u8 cmd, u8 *param, u8 *result) {
    return pc_cd_drive_command(cmd, param, result, 1);
}

/* Mode 0 waits for the command in flight, mode 1 polls. [R] Returns 2 (CdlComplete) once the last command has ended well,
 * also when none was ever sent and for a command with a single response, 5 for an error, 0 while one is in flight. */
s32 CdSync(s32 mode, u8 *result) {
    return pc_cd_drive_sync(mode, result);
}

CdlCB CdSyncCallback(CdlCB func) {
    return pc_cd_drive_set_sync_cb(func);
}

CdlCB CdReadyCallback(CdlCB func) {
    return pc_cd_drive_set_ready_cb(func);
}

void CdMix(CdlATV *vol) {
    pc_cd_drive_set_mix(vol);
}

/* The MSF position of sector i (BCD MM SS FF, absolute time: i + 150), written to p[0..2]. */
u8 *CdIntToPos(s32 i, u8 *p) {
    u8 mm, ss, ff;

    if (pc_cd_lba_to_msf(i, &mm, &ss, &ff) != 0) {
        ps1_fatal("CdIntToPos: sector %d is outside 00:00:00..99:59:74", (int)i);
    }
    p[0] = pc_cd_to_bcd(mm);
    p[1] = pc_cd_to_bcd(ss);
    p[2] = pc_cd_to_bcd(ff);
    return p;
}

s32 CdPosToInt(u8 *p) {
    return pc_cd_msf_to_lba((u8)pc_cd_from_bcd(p[0]), (u8)pc_cd_from_bcd(p[1]), (u8)pc_cd_from_bcd(p[2]));
}

/* Takes `size` 32-bit words from the data buffer (cd_drive.c). */
void CdGetSector(void *madr, s32 size) {
    pc_cd_drive_get_sector(madr, size);
}
