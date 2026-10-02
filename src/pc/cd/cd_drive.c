/* The CD drive model (docs/pc-port.md, "CD layer"). The drive's behaviour is psx-spx's ("CDROM Controller": the
 * status byte, the command and response tables, the interrupts INT1..INT5, Setmode, Setfilter, "CDROM Sector
 * Encoding"); what psx-spx does not give is a cd_model.h number or an [A] note here. No other implementation was
 * read.
 *
 * Model: one command in flight at a time, and the read stream beside it. Each is a due time on one tick clock that only
 * pc_cd_advance() moves. A command has a first response (INT3) and, for some, a second (INT2); the last response of
 * a command completes it and runs CdSyncCallback. A running read delivers a sector every 60 or 120 ticks: a data
 * sector sets the data buffer and runs CdReadyCallback (INT1); an XA audio sector goes to the XA sink instead. */
#include "cd_drive.h"
#include "cd_model.h"
#include "runtime.h"

#include <stdint.h>
#include <string.h>

typedef struct {
    PcCdImage *image;
    uint64_t now;
    int dispatching;               /* a callback is running */
    unsigned poll_streak;          /* busy polls since something last succeeded */

    int inited;                    /* CdInit has run: the motor is on */
    u8 mode;                       /* Setmode */
    u8 filter_file, filter_channel;/* Setfilter */
    s32 loc_lba;                   /* Setloc */
    int loc_pending;               /* Setloc given and not yet used by a seek or read */
    s32 head_lba;                  /* the sector last read or sought to (GetlocP) */
    s32 next_lba;                  /* the next sector a read delivers */
    int read_active;               /* a ReadN/ReadS is running: seeking to its start, or delivering sectors */
    int read_seeking;              /* ... and it is still in the implicit seek of its start (no sector yet) */
    int seeking;                   /* a SeekP is between its first and second response */
    uint64_t read_due;             /* the end of the implicit seek, or the next sector */

    int cmd_active;                /* a command whose last response has not been delivered */
    u8 cmd;
    int cmd_phase;                 /* 1: the first response is next, 2: the second */
    uint64_t cmd_due;
    u8 cmd_param[3];
    int cmd_has_pos;               /* SeekP was given a position (the game passes one: the Setloc is implied) */
    u8 *cmd_result;                /* where the caller of CdControl wants the response bytes */
    int cmd_acked;                 /* the first response has been delivered */

    s32 last_intr;                 /* what CdSync reports: the last response of the last completed command */
    u8 last_resp[8];
    u32 last_len;

    CdlCB sync_cb, ready_cb;

    u8 raw[PC_CD_SECTOR_SIZE];     /* scratch: the sector being read from the image (never what CdGetSector sees) */
    u8 sector[PC_CD_SECTOR_SIZE];  /* the CPU data buffer: the last sector delivered with INT1; a window into it is read */
    int buf_valid;
    u32 buf_off, buf_len, buf_pos;

    CdlATV mix;
    PcCdXaSink sink;
    void *sink_user;
    PcCdStats stats;
} Drive;

static Drive g;

/* ---- the host's side ---- */

void pc_cd_attach_image(PcCdImage *image) {
    if (g.image != NULL && g.image != image) {
        pc_cd_image_close(g.image);
    }
    g.image = image;
    g.inited = 0;
}

int pc_cd_open_image(const char *cue_path, char *err, size_t err_size) {
    PcCdImage *image = pc_cd_image_open(cue_path, err, err_size);

    if (image == NULL) {
        return -1;
    }
    pc_cd_attach_image(image);
    return 0;
}

PcCdImage *pc_cd_image(void) {
    return g.image;
}

uint64_t pc_cd_now(void) {
    return g.now;
}

PcCdXaSink pc_cd_set_xa_sink(PcCdXaSink sink, void *user) {
    PcCdXaSink old = g.sink;

    g.sink = sink;
    g.sink_user = user;
    return old;
}

void pc_cd_get_stats(PcCdStats *out) {
    *out = g.stats;
}

void pc_cd_get_mix(CdlATV *out) {
    *out = g.mix;
}

void pc_cd_drive_set_mix(const CdlATV *volumes) {
    if (volumes == NULL) {
        ps1_fatal("CdMix: NULL volume block");
    }
    g.mix = *volumes;
}

/* ---- responses ---- */

/* psx-spx, "CDROM Controller", status code: bit1 motor on, bit5 read, bit6 seek; "only ONE of these bits can be set at a
 * time (ie. Read/Play won't get set until after Seek completion)". So the seek bit is set from the first response of SeekP
 * until its second, and during the implicit seek at the start of a ReadN/ReadS; the read bit from the end of that seek. */
static u8 stat_byte(void) {
    u8 s = 0;

    if (g.inited) {
        s |= PC_CD_STAT_MOTOR;
    }
    if (g.read_active && !g.read_seeking) {
        s |= PC_CD_STAT_READ;
    }
    if (g.seeking || (g.read_active && g.read_seeking)) {
        s |= PC_CD_STAT_SEEK;
    }
    return s;
}

static void run_callback(CdlCB cb, u8 intr, u8 *resp) {
    if (cb != NULL) {
        g.dispatching++;
        cb(intr, resp);
        g.dispatching--;
    }
}

/* A response of the command in flight. `last` completes the command: CdSync reports it and CdSyncCallback runs. */
static void respond(u8 intr, const u8 *bytes, u32 len, int last) {
    u8 resp[8] = {0};
    CdlCB cb = g.sync_cb;

    memcpy(resp, bytes, len);
    if (g.cmd_result != NULL) {
        memcpy(g.cmd_result, resp, len);
    }
    if (!last) {
        return;
    }
    g.cmd_active = 0;
    g.cmd_result = NULL;
    g.last_intr = intr;
    g.last_len = len;
    memcpy(g.last_resp, resp, sizeof(resp));
    run_callback(cb, intr, resp);
}

static void respond_stat(u8 intr, int last) {
    u8 s = stat_byte();

    respond(intr, &s, 1, last);
}

static void respond_error(u8 code) {
    u8 e[2];

    e[0] = (u8)(stat_byte() | PC_CD_STAT_ERROR);
    e[1] = code;
    respond(PC_CD_INT_ERROR, e, 2, 1);
}

static uint64_t sector_ticks(void) {
    return (g.mode & PC_CD_MODE_DOUBLE_SPEED) ? PC_CD_SECTOR_TICKS_2X : PC_CD_SECTOR_TICKS_1X;
}

/* psx-spx: Setloc's parameters are BCD minutes, seconds, sector. Invalid values give INT5 (error 10h, [A]). */
static int setloc_valid(const u8 *p) {
    return pc_cd_bcd_valid(p[0]) && pc_cd_bcd_valid(p[1]) && pc_cd_bcd_valid(p[2]) && pc_cd_from_bcd(p[1]) <= 59 &&
           pc_cd_from_bcd(p[2]) <= 74;
}

/* GetlocP (psx-spx): track, index, relative MM SS FF, absolute MM SS FF, all BCD. The track is the one data track, index 1,
 * and its time starts at LBA 0. [A] the position is the sector last read or sought to. */
static void getlocp_response(u8 *out) {
    u8 mm, ss, ff;
    s32 lba = g.head_lba;

    out[0] = pc_cd_to_bcd(1);
    out[1] = pc_cd_to_bcd(1);
    if (lba >= 0 && pc_cd_lba_to_msf(lba - PC_CD_PREGAP, &mm, &ss, &ff) == 0) {
        out[2] = pc_cd_to_bcd(mm);
        out[3] = pc_cd_to_bcd(ss);
        out[4] = pc_cd_to_bcd(ff);
    } else {
        out[2] = out[3] = out[4] = 0;
    }
    if (pc_cd_lba_to_msf(lba, &mm, &ss, &ff) == 0) {
        out[5] = pc_cd_to_bcd(mm);
        out[6] = pc_cd_to_bcd(ss);
        out[7] = pc_cd_to_bcd(ff);
    } else {
        out[5] = out[6] = out[7] = 0;
    }
}

/* The first or second response of the command in flight falls due. */
static void deliver_command(void) {
    u8 cmd = g.cmd;

    if (g.cmd_phase == 1) {
        g.cmd_acked = 1;
    }
    if (g.cmd_phase == 2) {
        /* the second response (INT2) of Pause, SeekP and Init */
        if (cmd == PC_CD_CMD_SEEKP) {
            g.seeking = 0;
        }
        respond_stat(PC_CD_INT_COMPLETE, 1);
        return;
    }
    switch (cmd) {
    case PC_CD_CMD_GETSTAT:
    case PC_CD_CMD_SETFILTER:
    case PC_CD_CMD_SETMODE:
    case PC_CD_CMD_SETLOC:
    case PC_CD_CMD_READN:
    case PC_CD_CMD_READS:
    case PC_CD_CMD_GETLOCP:
        if (cmd == PC_CD_CMD_SETFILTER) {
            g.filter_file = g.cmd_param[0];
            g.filter_channel = g.cmd_param[1];
        } else if (cmd == PC_CD_CMD_SETMODE) {
            g.mode = g.cmd_param[0];
        } else if (cmd == PC_CD_CMD_SETLOC) {
            if (!setloc_valid(g.cmd_param)) {
                respond_error(PC_CD_ERR_INVALID_ARG);
                return;
            }
            g.loc_lba = pc_cd_msf_to_lba((u8)pc_cd_from_bcd(g.cmd_param[0]), (u8)pc_cd_from_bcd(g.cmd_param[1]),
                                         (u8)pc_cd_from_bcd(g.cmd_param[2]));
            g.loc_pending = 1;
        } else if (cmd == PC_CD_CMD_READN || cmd == PC_CD_CMD_READS) {
            /* psx-spx, "Setloc, Read, Pause": with an unprocessed Setloc the drive seeks there (and the Setloc is
             * processed); without one, a read in progress just continues (its deadline stays), and a paused one resumes
             * at the most recently received sector, which is returned once more. psx-spx, status code: Read is not set
             * until the seek has completed. [A] timing: the first sector comes one sector period after the first response,
             * or after the implicit seek (PC_CD_READ_SEEK_TICKS) when the head has to move. */
            if (g.loc_pending) {
                int moved = g.loc_lba != g.next_lba;

                g.next_lba = g.head_lba = g.loc_lba;
                g.loc_pending = 0;
                g.read_active = 1;
                g.read_seeking = moved;
                g.read_due = g.now + (moved ? PC_CD_READ_SEEK_TICKS : sector_ticks());
            } else if (!g.read_active) {
                g.next_lba = g.head_lba;
                g.read_active = 1;
                g.read_seeking = 0;
                g.read_due = g.now + sector_ticks();
            }
        } else if (cmd == PC_CD_CMD_GETLOCP) {
            u8 r[8];

            getlocp_response(r);
            respond(PC_CD_INT_ACK, r, 8, 1);
            return;
        }
        respond_stat(PC_CD_INT_ACK, 1);
        return;
    case PC_CD_CMD_PAUSE: {
        u8 s = stat_byte();    /* psx-spx, Pause: the first response still shows the read in progress */

        /* [A] a Pause during the implicit seek of a read cancels the read (psx-spx: it may fail with INT5 80h "during
         * certain phases of a seek operation"; which phases is not given). The head stays at the target. */
        g.read_active = g.read_seeking = 0;
        g.cmd_due = g.now + PC_CD_PAUSE_SECOND_TICKS;
        g.cmd_phase = 2;
        respond(PC_CD_INT_ACK, &s, 1, 0);
        return;
    }
    case PC_CD_CMD_SEEKP:
        /* psx-spx, SeekP (16h): INT3(stat), INT2(stat); seeks to Setloc's position by the subchannel Q position, "will stop
         * any current or pending ReadN or ReadS", the head stays there. [A] the game passes SeekP the position to seek to
         * (Cd_state_seek); psx-spx's SeekP has no parameters, so a given position stands for a Setloc first (an invalid
         * one is INT5 as Setloc's is). The model has no subchannel, so SeekP and SeekL (15h, not modelled: nobody sends it)
         * would not differ. */
        if (g.cmd_has_pos) {
            if (!setloc_valid(g.cmd_param)) {
                respond_error(PC_CD_ERR_INVALID_ARG);
                return;
            }
            g.loc_lba = pc_cd_msf_to_lba((u8)pc_cd_from_bcd(g.cmd_param[0]), (u8)pc_cd_from_bcd(g.cmd_param[1]),
                                         (u8)pc_cd_from_bcd(g.cmd_param[2]));
            g.loc_pending = 1;
        }
        g.read_active = g.read_seeking = 0;
        if (g.loc_pending) {
            g.next_lba = g.head_lba = g.loc_lba;
            g.loc_pending = 0;
        }
        g.seeking = 1;
        g.cmd_due = g.now + PC_CD_SEEK_SECOND_TICKS;
        g.cmd_phase = 2;
        {
            u8 s = stat_byte();

            respond(PC_CD_INT_ACK, &s, 1, 0);
        }
        return;
    case PC_CD_CMD_INIT:
        g.cmd_due = g.now + PC_CD_INIT_SECOND_TICKS;
        g.cmd_phase = 2;
        {
            u8 s = stat_byte();

            respond(PC_CD_INT_ACK, &s, 1, 0);
        }
        return;
    default:
        ps1_fatal("CD drive: command 0x%02X reached delivery without being modelled", cmd);
    }
}

/* psx-spx, "Data/ADPCM Sector Filtering/Delivery": an audio+real-time sector is a Mode 2 sector (header mode byte 2) whose
 * submode has the audio (bit 2) and real-time (bit 6) bits, both; nothing about Form 2 (bit 5) is required. */
static int is_xa_audio(const u8 *raw) {
    return raw[PC_CD_OFF_HEADER + 3] == 2 && (raw[PC_CD_OFF_SUBHEADER + 2] & 0x44) == 0x44;
}

/* The next sector of the read falls due. */
static void deliver_sector(void) {
    char err[PC_CD_ERR_SIZE];
    s32 lba = g.next_lba;
    u8 resp[8] = {0};

    if (g.image == NULL || pc_cd_image_read(g.image, lba, g.raw, err, sizeof(err)) != 0) {
        ps1_fatal("CD read: %s", g.image == NULL ? "no image" : err);
    }
    g.head_lba = lba;
    g.next_lba = lba + 1;
    g.read_due += sector_ticks();
    g.stats.sectors_read++;
    /* psx-spx, "Data/ADPCM Sector Filtering/Delivery", in its order: the ADPCM decoder takes an audio+real-time sector when
     * Setmode bit 6 is set and, with the filter (bit 3) on, file and channel match Setfilter's. Otherwise the data path
     * rejects it whenever the filter is on, whatever its file and channel. With the filter off and bit 6 clear it is an
     * ordinary data sector (below). [A] neither a sector the decoder takes nor one that is dropped raises INT1. Such a
     * sector never reaches the CPU data buffer: g.sector, buf_pos and buf_len stay as the last INT1 left them (psx-spx
     * keeps ADPCM delivery apart from the data FIFO), so a CdGetSector still to come reads the sector it was announced for. */
    if (is_xa_audio(g.raw) && ((g.mode & PC_CD_MODE_XA_ADPCM) || (g.mode & PC_CD_MODE_XA_FILTER))) {
        const u8 *sub = g.raw + PC_CD_OFF_SUBHEADER;
        int adpcm = (g.mode & PC_CD_MODE_XA_ADPCM) != 0;
        int filter = (g.mode & PC_CD_MODE_XA_FILTER) != 0;

        if (filter && (!adpcm || sub[0] != g.filter_file || sub[1] != g.filter_channel)) {
            g.stats.xa_filtered_out++;
        } else {
            PcCdXaSector s;

            s.lba = lba;
            s.file = sub[0];
            s.channel = sub[1];
            s.submode = sub[2];
            s.coding = sub[3];
            s.raw = g.raw;
            g.stats.xa_to_sink++;
            if (g.sink != NULL) {
                g.sink(&s, g.sink_user);
            } else {
                g.stats.xa_default_drops++;
            }
        }
        return;
    }
    /* psx-spx, "Data/ADPCM Sector Filtering/Delivery": the data path's first attempt sends INT1 + data whatever the file
     * and channel (its second attempt, which does check them, is not modelled: one INT1 per sector). Setmode bit 5: 0x924
     * bytes from the header, or 0x800 bytes of user data from +24. Only here is the raw sector copied into the CPU data
     * buffer, and its read cursor reset. */
    memcpy(g.sector, g.raw, sizeof(g.sector));
    if (g.mode & PC_CD_MODE_WHOLE_SECTOR) {
        g.buf_off = PC_CD_OFF_HEADER;
        g.buf_len = 0x924;
    } else {
        g.buf_off = PC_CD_OFF_DATA;
        g.buf_len = 0x800;
    }
    g.buf_pos = 0;
    g.buf_valid = 1;
    g.stats.data_sectors++;
    resp[0] = stat_byte();
    run_callback(g.ready_cb, PC_CD_INT_DATA_READY, resp);
}

void pc_cd_advance(uint32_t ticks) {
    uint64_t target = g.now + ticks;

    if (g.dispatching) {
        g.now = target;    /* interrupts are held back while a callback runs */
        return;
    }
    for (;;) {
        int cmd_due = g.cmd_active && g.cmd_due <= target;
        int read_due = g.read_active && g.read_due <= target;
        int take_cmd;
        uint64_t due;

        if (!cmd_due && !read_due) {
            break;
        }
        take_cmd = cmd_due && (!read_due || g.cmd_due <= g.read_due);
        due = take_cmd ? g.cmd_due : g.read_due;
        if (due > g.now) {
            g.now = due;
        }
        if (take_cmd) {
            deliver_command();
        } else if (g.read_seeking) {
            /* the implicit seek of the read is over: Read is set, the first sector is one period away */
            g.read_seeking = 0;
            g.read_due += sector_ticks();
        } else {
            deliver_sector();
        }
    }
    if (target > g.now) {
        g.now = target;
    }
}

/* ---- waiting and polling ---- */

/* How many ticks until the next thing falls due (0 if it already has); -1 if nothing is pending. */
static int64_t ticks_to_next_event(void) {
    int64_t best = -1;

    if (g.cmd_active) {
        best = g.cmd_due > g.now ? (int64_t)(g.cmd_due - g.now) : 0;
    }
    if (g.read_active) {
        int64_t d = g.read_due > g.now ? (int64_t)(g.read_due - g.now) : 0;

        if (best < 0 || d < best) {
            best = d;
        }
    }
    return best;
}

/* Moves the model until `*flag` is non-zero. Loud failure when it cannot be, or does not happen in
 * PC_CD_WAIT_LIMIT_TICKS. (A callback cannot wait: nothing is delivered while it runs.) */
static void wait_until(const int *flag, int expect, const char *what) {
    uint64_t start = g.now;

    if (g.dispatching) {
        ps1_fatal("%s: waiting inside a CD callback can never complete: nothing is delivered while a callback runs", what);
    }
    while ((*flag != 0) != expect) {
        int64_t step = ticks_to_next_event();

        if (step < 0) {
            ps1_fatal("%s: nothing is pending that could complete it", what);
        }
        if (g.now - start + (uint64_t)step > PC_CD_WAIT_LIMIT_TICKS) {
            ps1_fatal("%s: not complete after %u ticks of model time", what, (unsigned)PC_CD_WAIT_LIMIT_TICKS);
        }
        pc_cd_advance((uint32_t)step);
    }
}

/* a busy poll: stands for the time a spin loop takes (cd_model.h) */
static void busy_poll(const char *what) {
    if (++g.poll_streak > PC_CD_POLL_LIMIT) {
        ps1_fatal("%s: the drive stayed busy for %u polls in a row (model time %llu ticks)", what, PC_CD_POLL_LIMIT,
                  (unsigned long long)g.now);
    }
    pc_cd_advance(PC_CD_POLL_TICKS);
}

/* ---- the Psy-Q layer's side ---- */

static void require_inited(const char *what) {
    if (!g.inited) {
        ps1_fatal("%s: the drive is not initialised (CdInit first)", what);
    }
}

static void drive_reset_state(void) {
    g.dispatching = 0;
    g.poll_streak = 0;
    g.mode = PC_CD_MODE_AFTER_INIT;
    g.filter_file = g.filter_channel = 0;
    g.loc_lba = g.head_lba = g.next_lba = 0;
    g.loc_pending = 0;
    g.read_active = g.read_seeking = g.seeking = 0;
    g.cmd_active = 0;
    g.cmd_result = NULL;
    g.buf_valid = 0;
    g.sync_cb = g.ready_cb = NULL;
}

static void issue(u8 cmd, const u8 *param, u32 nparam, u8 *result) {
    memset(g.cmd_param, 0, sizeof(g.cmd_param));
    if (nparam != 0) {
        memcpy(g.cmd_param, param, nparam);
    }
    g.cmd_has_pos = 0;
    g.cmd_active = 1;
    g.cmd = cmd;
    g.cmd_phase = 1;
    g.cmd_due = g.now + PC_CD_ACK_TICKS;
    g.cmd_result = result;
    g.cmd_acked = 0;
    g.poll_streak = 0;
}

/* psx-spx, "CDROM Controller Command Summary", Init: INT3(stat), INT2(stat); "Sets mode=20h, activates drive motor, Standby,
 * abort all commands" (so the mode is PC_CD_MODE_AFTER_INIT). Returns once the second response is in. */
void pc_cd_drive_init(void) {
    if (g.image == NULL) {
        ps1_fatal("CdInit: no disc image is open (the host calls pc_cd_open_image first)");
    }
    drive_reset_state();
    g.inited = 1;
    g.stats = (PcCdStats){0};
    issue(PC_CD_CMD_INIT, NULL, 0, NULL);
    wait_until(&g.cmd_active, 0, "CdInit");
}

void pc_cd_drive_reset(s32 mode) {
    if (mode != 0) {
        pc_cd_drive_init();
        return;
    }
    /* [A] CdReset(0): the library's state is reset (no callbacks, nothing in flight, nothing reading); the drive's own
     * (Setmode, Setfilter, the position) stays, and CdSync reports a completed command. */
    require_inited("CdReset");
    g.sync_cb = g.ready_cb = NULL;
    g.cmd_active = 0;
    g.cmd_result = NULL;
    g.read_active = g.read_seeking = g.seeking = 0;
    g.buf_valid = 0;
    g.poll_streak = 0;
    g.last_intr = PC_CD_INT_COMPLETE;
    g.last_len = 1;
    memset(g.last_resp, 0, sizeof(g.last_resp));
    g.last_resp[0] = stat_byte();
}

static u32 param_count(u8 cmd) {
    switch (cmd) {
    case PC_CD_CMD_SETLOC:
        return 3;
    case PC_CD_CMD_SETFILTER:
        return 2;
    case PC_CD_CMD_SETMODE:
        return 1;
    case PC_CD_CMD_GETSTAT:
    case PC_CD_CMD_READN:
    case PC_CD_CMD_READS:
    case PC_CD_CMD_PAUSE:
    case PC_CD_CMD_GETLOCP:
    case PC_CD_CMD_SEEKP:
        return 0;
    default:
        ps1_fatal("CdControl: command 0x%02X is not modelled (the game uses 01 02 06 09 0D 0E 11 16 1B)", cmd);
    }
}

int pc_cd_drive_command(u8 cmd, const u8 *param, u8 *result, int blocking) {
    const char *what = blocking ? "CdControlB" : "CdControl";
    u32 n = param_count(cmd);

    require_inited(what);
    if (g.cmd_active) {
        busy_poll(what);
        return 0;
    }
    if (n != 0 && param == NULL) {
        ps1_fatal("%s: command 0x%02X takes %u parameter byte(s), the parameter pointer is NULL", what, cmd, n);
    }
    if (cmd == PC_CD_CMD_SETMODE) {
        u8 unsupported = param[0] & (PC_CD_MODE_CDDA | PC_CD_MODE_AUTOPAUSE | PC_CD_MODE_REPORT | PC_CD_MODE_IGNORE);

        if (unsupported != 0) {
            ps1_fatal("%s: Setmode 0x%02X: bits 0x%02X (CDDA, AutoPause, Report, Ignore) are not modelled", what, param[0],
                      unsupported);
        }
    }
    issue(cmd, param, (cmd == PC_CD_CMD_SEEKP && param != NULL) ? 3 : n, result);
    g.cmd_has_pos = cmd == PC_CD_CMD_SEEKP && param != NULL;
    if (blocking) {
        wait_until(&g.cmd_acked, 1, what);
    }
    return 1;
}

s32 pc_cd_drive_sync(s32 mode, u8 *result) {
    require_inited("CdSync");
    if (mode == 0) {
        wait_until(&g.cmd_active, 0, "CdSync(0)");
    } else if (mode == 1) {
        if (g.cmd_active) {
            busy_poll("CdSync(1)");
            if (g.cmd_active) {
                return PC_CD_INT_NONE;
            }
        }
    } else {
        ps1_fatal("CdSync: mode %d (the game uses 1; 0 waits, 1 polls)", (int)mode);
    }
    g.poll_streak = 0;
    if (result != NULL) {
        memcpy(result, g.last_resp, g.last_len);
    }
    return g.last_intr;
}

CdlCB pc_cd_drive_set_sync_cb(CdlCB func) {
    CdlCB old = g.sync_cb;

    g.sync_cb = func;
    return old;
}

CdlCB pc_cd_drive_set_ready_cb(CdlCB func) {
    CdlCB old = g.ready_cb;

    g.ready_cb = func;
    return old;
}

/* The data buffer is read through one pointer that moves on (psx-spx: the data FIFO): CdGetSector takes the next
 * `words` 32-bit words of the sector the last INT1 announced, from the header on when Setmode bit 5 is set. */
void pc_cd_drive_get_sector(void *dst, s32 words) {
    uint64_t bytes;

    if (words < 0 || words > 0x10000) {
        ps1_fatal("CdGetSector: %d words", (int)words);
    }
    if (!g.buf_valid) {
        ps1_fatal("CdGetSector: no sector in the data buffer (no INT1 has delivered one)");
    }
    bytes = (uint64_t)words * 4;
    if (g.buf_pos + bytes > g.buf_len) {
        ps1_fatal("CdGetSector: %d words at offset %u run past the %u-byte data buffer", (int)words, (unsigned)g.buf_pos,
                  (unsigned)g.buf_len);
    }
    memcpy(dst, g.sector + g.buf_off + g.buf_pos, (size_t)bytes);
    g.buf_pos += (u32)bytes;
}
