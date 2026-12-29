#ifndef PC_CD_DRIVE_H
#define PC_CD_DRIVE_H

#include "cd_image.h"
#include "psyq/libcd.h"

#include <stdint.h>

/* The CD drive model (docs/pc-port/cd-layer.md, "CD layer"): one drive, no threads, no wall-clock. Its time moves only
 * inside pc_cd_advance(); the numbers are in cd_model.h. src/pc/psyq/libcd.c is the Psy-Q API over it. */

/* Command codes (psx-spx, "CDROM Controller Command Summary"), the ones the model knows. */
#define PC_CD_CMD_GETSTAT 0x01    /* the game calls it Nop */
#define PC_CD_CMD_SETLOC 0x02
#define PC_CD_CMD_READN 0x06
#define PC_CD_CMD_PAUSE 0x09
#define PC_CD_CMD_INIT 0x0A
#define PC_CD_CMD_SETFILTER 0x0D
#define PC_CD_CMD_SETMODE 0x0E
#define PC_CD_CMD_GETLOCP 0x11
#define PC_CD_CMD_SEEKP 0x16    /* SeekP; SeekL is 15h (not modelled: the game never sends it) */
#define PC_CD_CMD_READS 0x1B

/* Interrupt numbers (psx-spx, "CDROM Controller Interrupts"); 0 = none yet. */
#define PC_CD_INT_NONE 0
#define PC_CD_INT_DATA_READY 1    /* INT1: a sector is in the data buffer */
#define PC_CD_INT_COMPLETE 2      /* INT2: the second response of a command */
#define PC_CD_INT_ACK 3           /* INT3: the first response */
#define PC_CD_INT_ERROR 5         /* INT5: error, response (stat | 1, error code) */

/* Setmode bits (psx-spx, "CDROM Controller Command Summary", Setmode). */
#define PC_CD_MODE_CDDA 0x01
#define PC_CD_MODE_AUTOPAUSE 0x02
#define PC_CD_MODE_REPORT 0x04
#define PC_CD_MODE_XA_FILTER 0x08
#define PC_CD_MODE_IGNORE 0x10
#define PC_CD_MODE_WHOLE_SECTOR 0x20    /* 0x924 bytes from the header instead of 0x800 data bytes */
#define PC_CD_MODE_XA_ADPCM 0x40
#define PC_CD_MODE_DOUBLE_SPEED 0x80

/* Stat byte bits (psx-spx, "CDROM Controller", the status code). */
#define PC_CD_STAT_ERROR 0x01
#define PC_CD_STAT_MOTOR 0x02
#define PC_CD_STAT_READ 0x20
#define PC_CD_STAT_SEEK 0x40

/* ---- the host's side ---- */

/* Opens the image of the CUE sheet and attaches it (closing the previous one). 0, or -1 with a message in err. */
int pc_cd_open_image(const char *cue_path, char *err, size_t err_size);
/* Attaches an image the caller opened (the drive takes it over); NULL detaches and closes. */
void pc_cd_attach_image(PcCdImage *image);
PcCdImage *pc_cd_image(void);

/* Moves the model forward by `ticks` (1/9000 s; cd_model.h) and delivers what falls due in that time, in order: the
 * responses of the command in flight and the sectors of a read, each followed by its callback (CdSyncCallback for the
 * last response of a command, CdReadyCallback for a data sector). The only place callbacks run from, apart from the
 * busy polls and the blocking calls below, which call it. It may be called from a callback (a CdControl or a CdSync poll in
 * one): what falls due while it moves the clock is delivered inside the callback, nested callbacks included. */
void pc_cd_advance(u32 ticks);
uint64_t pc_cd_now(void);    /* ticks since the model was created */

/* Where the drive's own time goes. pc_cd_advance() above moves the model and nothing else. A blocking call (CdSync(0), CdControl,
 * CdControlB, CdInit, CdReset) and a busy poll spend time inside the drive, and with a hook installed they spend it through the
 * hook instead: hook(ticks) must move the model by at least `ticks` (it calls pc_cd_advance, once or in pieces) and may do more
 * around it. The virtual clock (src/pc/runtime/clock.c) installs itself so that this time also counts toward vblanks. The
 * default, no hook, is pc_cd_advance itself. Returns the previous hook; the hook survives a new image and a power-on. */
typedef void (*PcCdTimeHook)(u32 ticks);
PcCdTimeHook pc_cd_set_time_hook(PcCdTimeHook hook);

/* The Seek status bit (stat_byte in cd_drive.c). Shown unless set to 0 (psx-spx). With 0, as `pc_game` sets it by default since 2026-11-11
 * (`--cd-timing cpu`, the user's decision, m7-cdflip1; m7-cdlag3, m7-cdlag2's variant, src/pc/runtime/cpu_time.h; `--cd-timing off` shows it),
 * the bit is never set and a read shows the Read bit from its first response, as on Redux; the drive's timing is unchanged. Survives a new
 * image and a power-on; returns the previous setting. */
int pc_cd_set_seek_bit(int shown);

/* An audio sector the drive does not hand to the CPU. */
typedef struct {
    s32 lba;
    u8 file, channel, submode, coding;    /* the subheader (psx-spx: file, channel, submode, coding) */
    const u8 *raw;                        /* the whole 2352-byte sector, valid during the call only */
} PcCdXaSector;

typedef void (*PcCdXaSink)(const PcCdXaSector *sector, void *user);

/* Installs the XA sink (part 2's decoder plugs in here); NULL restores the default, which counts and drops. Returns the
 * previous sink. */
PcCdXaSink pc_cd_set_xa_sink(PcCdXaSink sink, void *user);
/* The sink and user installed now (NULL, NULL: the default). For tests: pc_selftest calls the sink pc_game installed as the
 * drive would. */
void pc_cd_get_xa_sink(PcCdXaSink *sink, void **user);

typedef struct {
    u32 sectors_read;      /* every sector the drive read from the image */
    u32 data_sectors;      /* delivered with INT1 */
    u32 xa_to_sink;        /* audio sectors given to the sink (the default sink included) */
    u32 xa_filtered_out;   /* audio sectors dropped because the filter (Setmode bit 3) is on: no match, or bit 6 off */
    u32 xa_default_drops;  /* of xa_to_sink: no sink was installed */
} PcCdStats;

void pc_cd_get_stats(PcCdStats *out);

/* The volumes CdMix last stored (zero until it is called). */
void pc_cd_get_mix(CdlATV *out);

/* ---- the Psy-Q layer's side (src/pc/psyq/libcd.c) ---- */

void pc_cd_drive_init(void);                 /* CdInit: power-on state, the Init command, waits for it */
void pc_cd_drive_reset(s32 mode);            /* CdReset */
/* Always 1, after the command's first response (its last with `blocking`, CdControlB); a command in flight is waited for
 * first (cd_drive.c). `result` gets the first response's bytes and nothing later (Q13), so it need only outlive the call. */
int pc_cd_drive_command(u8 cmd, const u8 *param, u8 *result, int blocking);
s32 pc_cd_drive_sync(s32 mode, u8 *result);
CdlCB pc_cd_drive_set_sync_cb(CdlCB func);
CdlCB pc_cd_drive_set_ready_cb(CdlCB func);
void pc_cd_drive_get_sector(void *dst, s32 words);
void pc_cd_drive_set_mix(const CdlATV *volumes);

#endif /* PC_CD_DRIVE_H */
