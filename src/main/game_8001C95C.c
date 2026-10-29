#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libcd.h"
#include "cdqueue.h"

/* Cd_supervise alone (0x8001C95C..0x8001CAAC): -G0 with -fno-expensive-optimizations, D1 amendment 2026-10-28 (seventeenth, user), docs/compiler.md.
 * The loader's CD supervisor reaches the status byte D_80098A98 (a scalar of the gp window at -G32; in game_80017618.c it is the array of the result
 * buffer) by lui/%lo before each use and rebuilds its address before each call, which only -G0 with this flag produces. */

/* One 16-byte record of the CD request queue (as in game_80017618.c); only the kind is read here. */
typedef struct CdRequest {
    s32 kind; /* +0: index into the state-handler table D_80087680 */
    s32 file;
    s32 arg8;
    s32 argC;
} CdRequest;

extern u8 Cd_mode;
extern u8 D_80098964;
extern u32 Cd_cur_request; /* the PS1 address of a record of the request queue: u32, so it keeps its 4 bytes on the PC */
#define CD_CUR() PS1_P(CdRequest, Cd_cur_request)
extern u32 D_800989B0; /* the sector the current ranged read ends at */
extern s32 D_800989C8;
extern s32 Cd_state;
extern u8 D_800988D0;
extern u8 Cd_error_flags;
extern u8 D_80098A98; /* byte 0 of the 8-byte result buffer every CdControl / CdSync of the loader fills: the drive status (a scalar here: lui/%lo per use) */
extern u8 D_80098AB8[];
extern u8 D_80098A9D[]; /* the position bytes of the last result */
extern u32 D_80087680[]; /* per request kind: code address of its state handler */
extern u32 D_800989D8, D_800989B8, D_800989C0;

typedef void CdStateFn(void);

void Cd_pause_drive(void);
void Cd_control_b_retry(u8 cmd, u8 *param, u8 *result);

/* The per-frame CD supervisor (0x8001C95C): after an error reset the drive; while reading, poll the status and, once the position reaches the end of the
 * request's range, queue the next chunk or pause; then run the state handler of the current request. */
void Cd_supervise(void) {
    if (Cd_error_flags != 0) {
        D_80098964 = 0;
        Cd_mode = 0;
        Cd_error_flags = 0;
        D_800989C8 = 0;
        Cd_state = 0;
        CdSyncCallback(NULL);
        CdReadyCallback(NULL);
        while (CdReset(0) == 0) {
        }
    }
    if (D_800988D0 == 2) {
        Cd_control_b_retry(1, NULL, &D_80098A98);
        D_80098AB8[0] = D_80098A98;
        if (D_80098A98 & 0x20) {
            Cd_control_b_retry(0x11, NULL, &D_80098A98);
            D_800989D8 = CdPosToInt(D_80098A9D);
            if (D_800989D8 >= D_800989B0) {
                if (D_800989C0 & 0x40000000) {
                    Cd_enqueue_4_id(D_800989B8);
                } else {
                    Cd_pause_drive();
                }
            }
        }
    }
    PS1_FN(CdStateFn, D_80087680[CD_CUR()->kind])(); /* the table holds code addresses (C1) */
}
