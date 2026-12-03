/* LOGO.EXE: Logo_movie_read_start alone, cut out of main.c for its own compiler setting (-fno-expensive-optimizations,
 * docs/compiler.md D1 amendment of 2026-11-02): with it, the address of Logo_cd_result is formed again before each of the
 * three Logo_cd_control_b calls, as in the original. */
#include "common.h"
#include "memmap.h"
#include "psyq/libcd.h"

extern u8 Logo_strip_ready[4];
extern volatile u8 Logo_cd_status;
extern u8 Logo_cd_idle;
extern u8 Logo_cd_errors;
extern u8 Logo_cd_result[8];
extern u8 D_80059C74;
extern s32 Logo_frame_parity;
extern s32 Logo_last_frame;
extern s32 Logo_movie_stop_flag;
extern s32 Logo_strip_wait_for_first_sector;
extern u32 Logo_strip_write_addr;
extern s32 Logo_strip_write_idx;

void Logo_cd_control_b(u8 cmd, u8 *param, u8 *result);
void Logo_cd_ready_cb(u8 intr, u8 *result);

/* One entry of LOGO's copy of the disc file table (248 entries, the same layout as main's CdFileEntry). */
typedef struct {
    s32 lba;
    s32 size;
    s32 first4; /* first word of the file's data */
} LogoFileEntry;
extern LogoFileEntry Logo_file_table[];

/* Starts the CD read of movie file `file`: clears the four strip buffers' ready flags and the error and wait flags, points
 * the strip writer at the first buffer, stores the file's size in Logo_last_frame (Logo_movie_step then replaces it with
 * the command's last frame), installs Logo_cd_ready_cb and sends Setfilter (file 1, channel 1), Setloc and ReadS. */
void Logo_movie_read_start(s32 file) {
    u8 pos[4];
    u8 filter[4];

    Logo_strip_ready[3] = 0;
    Logo_strip_ready[2] = 0;
    Logo_strip_ready[1] = 0;
    Logo_strip_ready[0] = 0;
    Logo_cd_status = 1;
    D_80059C74 = 7;
    Logo_cd_errors = 0;
    Logo_cd_idle = 0;
    Logo_strip_wait_for_first_sector = 0;
    Logo_movie_stop_flag = 0;
    Logo_frame_parity = 0;
    Logo_strip_write_idx = 0;
    Logo_strip_write_addr = LOGO_STRIP_BUF;
    CdIntToPos(Logo_file_table[file].lba, pos);
    Logo_last_frame = Logo_file_table[file].size;
    filter[1] = 1;
    filter[0] = 1;
    CdReadyCallback(Logo_cd_ready_cb);
    Logo_cd_control_b(0xD, filter, Logo_cd_result);
    Logo_cd_control_b(2, pos, Logo_cd_result);
    Logo_cd_control_b(0x1B, NULL, Logo_cd_result);
}
