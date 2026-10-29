#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libcd.h"
#include "psyq/libgpu.h"
#include "psyq/libsnd.h"
#include "psyq/libgte.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "stgscroll.h"
#include "scene.h"
#include "cdqueue.h"
#include "gamehelpers.h"
#include "sndseq.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "ovl/titlectl.h"

/* One 16-byte record of the CD request queue; a zero kind ends the list. */
typedef struct CdRequest {
    s32 kind; /* +0: index into the state-handler table D_80087680 */
    s32 file; /* +4: file table index (kinds 1, 4, 6) */
    s32 arg8; /* +8: kind 1 destination buffer, 2 index into D_80087670, 4 start offset (low 24 bits) and 5-bit filter (top byte, +0xB), 7 sector number */
    s32 argC; /* +C: kind 4 end offset (low 24 bits; bit 30, 0x40 in byte +0xF, is the flag Cd_enqueue_4_id ORs in), 2 extra word */
} CdRequest;

/* One entry of the file table (248 entries at Cd_file_table). */
typedef struct CdFileEntry {
    s32 lba;
    s32 size;
    s32 first4; /* first word of the file's data, checked against the first sector read */
} CdFileEntry;

/* One raw CD-ROM sector's worth of buffer (0x800 data bytes). */
typedef struct CdSector {
    u8 data[0x800];
} CdSector;

extern u16 D_800AD142[];
extern s32 Cd_ring_write_idx;
extern volatile u8 D_800988C0;
extern u8 D_80098B42;
extern u8 Cd_mode;
extern u8 D_80098964;
extern CdRequest Cd_request_queue[];
extern u32 Cd_cur_request; /* the PS1 addresses of two records of Cd_request_queue: u32, not `CdRequest *`, so they keep their 4 bytes on the PC */
extern u32 Cd_request_tail;
#define CD_CUR() PS1_P(CdRequest, Cd_cur_request)
#define CD_TAIL() PS1_P(CdRequest, Cd_request_tail)
extern s32 D_80098828;
extern s32 D_800989C8;
extern s32 Cd_state;
extern u8 D_800988D0;
extern u8 Cd_error_flags;
extern u8 D_80098A98[8]; /* the 8-byte result buffer every CdControl / CdSync of the loader fills; byte 0 is the status */
extern u8 D_80098AB8[];
extern CdFileEntry Cd_file_table[];
extern CdSector Cd_sector_ring[10]; /* read ahead by Cd_ready_cb_ring; Cd_ready_cb_buffer uses slot 0 as scratch */
extern u8 Cd_ring_flags[10]; /* 1 = slot filled, indexed like Cd_sector_ring */

extern s8 Game_stage;

void Cd_sync_cb(u8 intr, u8 *result);
void Cd_control_retry(u8 cmd, u8 *param, u8 *result);
void Cd_control_b_retry(u8 cmd, u8 *param, u8 *result);
void Cd_set_mix_volume(u8 arg0);

/* Ends the request at the head of the queue: every later record moves down one, the state is reset and the tail pointer goes back one record. */
void Cd_request_finish(void) {
    CdRequest *rec = Cd_request_queue;
    CdRequest *tail;

    PC_HOOK(checkpoint);
    while (rec->kind != 0) {
        rec->kind = rec[1].kind;
        rec->file = rec[1].file;
        rec->arg8 = rec[1].arg8;
        rec->argC = rec[1].argC;
        rec += 1;
    }
    tail = CD_TAIL();
    rec->kind = 0;
    D_800989C8 = 0;
    Cd_state = 0;
    Cd_request_tail = PS1_A(tail - 1);
}




/* Pauses the drive (command 9) with Cd_sync_cb as the sync callback; clears the error flags and the ready callback. */
void Cd_pause_plain(void) {
    Cd_error_flags = 0;
    CdReadyCallback(NULL);
    CdSyncCallback(Cd_sync_cb);
    Cd_control_retry(9, NULL, D_80098A98);
}


/* Like Cd_pause_plain, but first fades the CD audio out (mix volume 0x7F down to 1) and sets bit 15 of D_800AD142[0]; also clears D_800988D0 and the status byte D_80098AB8[0]. */
void Cd_pause_drive(void) {
    s32 volume = 0x7F;

    do {
        Cd_set_mix_volume(volume);
        volume--;
    } while (volume > 0);
    Cd_error_flags = 0;
    D_800AD142[0] |= 0x8000;
    CdReadyCallback(NULL);
    CdSyncCallback(Cd_sync_cb);
    Cd_control_retry(9, NULL, D_80098A98);
    D_800988D0 = 0;
    D_80098AB8[0] = 0;
}


/* CdSync callback of a pause: removes itself; on result 2 (complete) sets D_80098964 to 1 and clears D_800988C0, otherwise sets D_800988C0 to 0x80 and error flag 8. */
void Cd_sync_cb(u8 intr, u8 *result) {
    CdSyncCallback(NULL);
    if (intr == 2) {
        D_80098964 = 1;
        D_800988C0 = 0;
    } else {
        D_800988C0 = 0x80;
        Cd_error_flags |= 8;
    }
}

extern s32 D_80098A7C;
extern s32 D_8009881C;
extern u32 D_800987A4; /* the PS1 address the sector data goes to (u32: it keeps its 4 bytes on the PC) */


INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001CC7C);


/* CdReady callback of the read into a buffer: each data-ready sector (interrupt 1) is checked against the expected position (error 0x40); whole 0x800-byte sectors go to the destination D_800987A4 (the first word of the first one is checked against the file table's first4, error 0x20), the last partial sector is copied byte by byte, and the drive is paused when the file is done. Any other interrupt is error 4; an error sets D_800988C0 to 0x80 and removes the callback. */
void Cd_ready_cb_buffer(u8 intr, u8 *result) {
    s32 pos;
    s32 bytes_left;
    u8 *src;
    u8 flags;

    D_80098828 = 0;
    if (intr == 1) {
        CdGetSector(Cd_sector_ring[0].data, 3);
        pos = CdPosToInt(Cd_sector_ring[0].data);
        if (pos != D_80098A7C) {
            flags = Cd_error_flags | 0x40;
            goto fail;
        }
        D_80098A7C = pos + 1;
        if (D_8009881C >= 0x800) {
            CdGetSector(PS1_P(u8, D_800987A4), 0x200);
            if (D_800989C8 == 0) {
                if (Cd_file_table[CD_CUR()->file].first4 != *PS1_P(s32, D_800987A4)) {
                    flags = Cd_error_flags | 0x20;
                    goto fail;
                }
                D_800989C8 = intr;
            }
            D_8009881C -= 0x800;
            if (D_8009881C == 0) {
                CdReadyCallback(NULL);
                CdSyncCallback(Cd_sync_cb);
                Cd_control_retry(9, NULL, D_80098A98);
            } else {
                D_800987A4 += 0x800;
            }
        } else {
            CdGetSector(Cd_sector_ring[0].data, 0x200);
            src = Cd_sector_ring[0].data;
            for (bytes_left = D_8009881C; bytes_left != 0; bytes_left--) {
                *PS1_P(u8, D_800987A4) = *src++;
                D_800987A4 += 1;
            }
            CdSyncCallback(Cd_sync_cb);
            Cd_control_retry(9, NULL, D_80098A98);
            goto ready;
        }
    } else {
        flags = Cd_error_flags | 4;
    fail:
        Cd_error_flags = flags;
        D_800988C0 = 0x80;
    ready:
        CdReadyCallback(NULL);
    }
}



/* Like func_8001CC7C, for the ring-buffer reader: clear the ring flags and the write index, set up the position and size of file `file` and install Cd_ready_cb_ring.
 * MATCHING (m7-farmperm3, a farm permuter best of score 10): the read position is held in a local `pos` taken before the flag-clearing loop. */
extern u8 D_80098814[]; /* the read position (CdlLOC) */
extern s32 D_80098A7C;
extern s32 D_8009881C;
void Cd_ready_cb_ring(u8 intr, u8 *result);

void func_8001CF98(s32 file) {
    u8 *pos;
    s32 i;
    s32 lba;

    pos = D_80098814;
    for (i = 0; i < 10; i++) {
        Cd_ring_flags[i] = 0;
    }
    lba = Cd_file_table[file].lba;
    D_800988C0 = 1;
    D_80098B42 = 7;
    Cd_error_flags = 0;
    D_80098828 = 0;
    D_80098964 = 0;
    Cd_ring_write_idx = 0;
    D_80098A7C = lba;
    CdIntToPos(lba, pos);
    D_8009881C = Cd_file_table[file].size;
    CdReadyCallback(Cd_ready_cb_ring);
    Cd_control_b_retry(6, D_80098814, D_80098A98);
}

/* CdReady callback of the ring reader: stores each data-ready sector (checked against the expected position, error 0x40) in the next slot of Cd_sector_ring and marks it in Cd_ring_flags (a slot still full is error 1, another interrupt error 4); when the remaining size D_8009881C is used up, or on an error, it removes the callbacks and pauses the drive. */
void Cd_ready_cb_ring(u8 intr, u8 *result) {
    s32 pos;
    u8 flags;

    D_80098828 = 0;
    if (intr == 1) {
        if (Cd_ring_flags[Cd_ring_write_idx] == 0) {
            CdGetSector(Cd_sector_ring[Cd_ring_write_idx].data, 3);
            pos = CdPosToInt(Cd_sector_ring[Cd_ring_write_idx].data);
            if (pos != D_80098A7C) {
                flags = Cd_error_flags | 0x40;
                goto fail;
            }
            D_80098A7C = pos + 1;
            CdGetSector(Cd_sector_ring[Cd_ring_write_idx].data, 0x200);
            Cd_ring_flags[Cd_ring_write_idx] = 1;
            Cd_ring_write_idx += 1;
            if (Cd_ring_write_idx == 10) {
                Cd_ring_write_idx = 0;
            }
            D_8009881C -= 0x800;
            if (D_8009881C <= 0) {
                CdReadyCallback(NULL);
                Cd_control_retry(9, NULL, D_80098A98);
                CdSyncCallback(Cd_sync_cb);
            }
        } else {
            D_800988C0 = 0x80;
            Cd_error_flags |= 1;
            goto done;
        }
    } else {
        flags = Cd_error_flags | 4;
    fail:
        Cd_error_flags = flags;
        D_800988C0 = 0x80;
    done:
        CdReadyCallback(NULL);
        CdSyncCallback(Cd_sync_cb);
        Cd_control_retry(9, NULL, D_80098A98);
    }
}

/* CdControl(cmd, param, result), after waiting for the previous command (CdSync) and repeated until accepted. */
void Cd_control_retry(u8 cmd, u8 *param, u8 *result) {
    while (CdSync(1, result) == 0) {
    }
    while (CdControl(cmd, param, result) == 0) {
    }
}

/* CdControlB(cmd, param, result), after waiting for the previous command (CdSync) and repeated until accepted. */
void Cd_control_b_retry(u8 cmd, u8 *param, u8 *result) {
    while (CdSync(1, result) == 0) {
    }
    while (CdControlB(cmd, param, result) == 0) {
    }
}

/* Sends Setmode (command 0xE) with `mode` when it differs from Cd_mode; D_80098828 becomes 2 (a 2-tick wait) when the double-speed bit 0x80 changes, else 0. */
void Cd_set_mode(u8 mode) {
    D_80098828 = 0;
    if (Cd_mode != mode) {
        if ((Cd_mode & 0x80) != (mode & 0x80)) {
            D_80098828 = 2;
        }
        Cd_mode = mode;
        Cd_control_b_retry(0xE, &Cd_mode, D_80098A98);
    }
}

extern u8 D_800AD140[];
extern u8 D_800AD154;
extern u8 D_800AD155;
extern u8 D_800AD156;
extern u8 D_800AD157;

/* Sets the CD audio mix to level `vol` (CdMix): all four volumes when bit 0 of D_800AD142[0] is set (mono), else left to left and right to right only (stereo). */
void Cd_set_mix_volume(u8 vol) {
    u8 *base = D_800AD140;

    if (D_800AD142[0] & 1) {
        D_800AD154 = vol;
        D_800AD155 = vol;
        D_800AD156 = vol;
        D_800AD157 = vol;
    } else {
        D_800AD154 = vol;
        D_800AD155 = 0;
        D_800AD156 = vol;
        D_800AD157 = 0;
    }
    CdMix((CdlATV *)(base + 0x14));
}

/* Appends a kind-4 request: a ranged read of file `file` starting at sector offset `offset` (arg8). */
void Cd_enqueue_4(s32 file, s32 offset) {
    CdRequest *rec = CD_TAIL();

    rec->kind = 4;
    rec->file = file;
    rec->arg8 = offset;
    Cd_request_tail = PS1_A(rec + 1);
}

/* Appends a kind-6 request for file `file`. */
void Cd_enqueue_6(s32 file) {
    CdRequest *rec = CD_TAIL();

    rec->kind = 6;
    rec->file = file;
    Cd_request_tail = PS1_A(rec + 1);
}

/* Appends a kind-1 request: read file `file` into the buffer at PS1 address `dest` (arg8). */
void Cd_enqueue_1(s32 file, s32 dest) {
    CdRequest *rec = CD_TAIL();

    rec->kind = 1;
    rec->file = file;
    rec->arg8 = dest;
    Cd_request_tail = PS1_A(rec + 1);
}

/* Appends a kind-2 request (file `file`, state routine index `routine` in arg8, extra word `extra`); when `routine` is 1 the kind-2 requests with routine 1 queued behind the head are removed first, each by shifting the later records down; the scan then steps on without testing the record that moved into the slot, so a match directly after another match stays queued. */
void Cd_enqueue_2(s32 file, s32 routine, s32 extra) {
    CdRequest *rec;
    CdRequest *dst;
    CdRequest *end;
    CdRequest *tail;

    if (routine == 1) {
        for (rec = &Cd_request_queue[1]; rec < CD_TAIL(); rec += 1) {
            if (rec->kind == 2 && rec->arg8 == 1) {
                end = CD_TAIL();
                for (dst = rec; dst + 1 < end; dst += 1) {
                    dst->kind = dst[1].kind;
                    dst->file = dst[1].file;
                    dst->arg8 = dst[1].arg8;
                    dst->argC = dst[1].argC;
                }
                Cd_request_tail = PS1_A(CD_TAIL() - 1);
            }
        }
    }
    tail = CD_TAIL();
    tail->kind = 2;
    tail->file = file;
    tail->arg8 = routine;
    tail->argC = extra;
    Cd_request_tail = PS1_A(tail + 1);
}

/* Two tables in the EXE's data, indexed by the top bits of a chunk id (extent unknown). Their entries are addresses
 * read verbatim (C1: u32, followed with PS1_P): D_80088F9C[sel] is the address of an array of file table indices,
 * D_80088EF8[sel] the address of an array of addresses of record arrays (two words per record); both arrays are
 * indexed by bits 16..27 of the id. */
extern u32 D_80088F9C[];
extern u32 D_80088EF8[];
extern u32 D_800989B8;
extern u32 D_800989BC;
extern u32 D_800989C0;

/* Appends a kind-4 request for chunk id `id` (bits 28..29 pick the tables D_80088F9C / D_80088EF8, bits 16..27 the entry, the low 16 bits the record; bit 30 is kept as a flag in the end offset), and remembers the id in D_800989B8 and the range of the current request in D_800989BC / D_800989C0. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void Cd_enqueue_4_id(u32 id) {
    /* word accesses, not CdRequest fields: with fields cc1 schedules the D_800989B8/BC/C0 stores differently */
    u32 *node = (u32 *)CD_TAIL();
    u32 sel = (id >> 28) & 3;
    u32 idx = (id << 4) >> 20;
    u32 flag = id & 0x40000000;
    u32 *words;
    u32 current_range_start;
    u32 current_range_end;

    D_800989B8 = id;
    node[0] = 4;
    id &= 0xFFFF;
    words = PS1_P(u32, D_80088F9C[sel]);
    node[1] = words[idx];
    words = PS1_P(u32, PS1_P(u32, D_80088EF8[sel])[idx]);
    node[2] = words[id * 2];
    node[3] = words[id * 2 + 1] | flag;
    current_range_start = *(u32 *)((u8 *)CD_CUR() + 8);
    D_800989BC = current_range_start;
    current_range_end = *(u32 *)((u8 *)CD_CUR() + 12);
    Cd_request_tail = PS1_A(node + 4);
    D_800989C0 = current_range_end;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", Cd_enqueue_4_id);
#endif


void Cd_enqueue_7(s32 arg0);

/* Looks chunk `id` up as Cd_enqueue_4_id does and appends a kind-7 request for its start sector (the file's first sector plus the low 24 bits of the record's first word). */
void func_8001D648(u32 id) {
    u32 sel = id >> 28;
    u32 *words = PS1_P(u32, D_80088F9C[sel]);
    u32 *recs = PS1_P(u32, D_80088EF8[sel]);
    u32 idx = (id << 4) >> 20;
    u32 file;

    id &= 0xFFFF;
    file = words[idx];
    words = PS1_P(u32, recs[idx]);
    Cd_enqueue_7(Cd_file_table[file].lba + (words[id * 2] & 0xFFFFFF));
}

/* Queues a kind-7 CD request for `sector` at Cd_request_tail. First drops the kind-7 requests behind the head, each by shifting
 * the later records down 0x10; the scan steps on without testing the record that moved into the slot, so two adjacent kind-7
 * requests leave one queued. Called by Cd_enqueue_7_file and the file loaders. */
void Cd_enqueue_7(s32 sector) {
    CdRequest *rec;
    CdRequest *dst;
    CdRequest *tail;

    for (rec = &Cd_request_queue[1]; rec < CD_TAIL(); rec += 1) {
        if (rec->kind == 7) {
            for (dst = rec; dst + 1 < CD_TAIL(); dst += 1) {
                dst->kind = dst[1].kind;
                dst->file = dst[1].file;
                dst->arg8 = dst[1].arg8;
                dst->argC = dst[1].argC;
            }
            Cd_request_tail = PS1_A(CD_TAIL() - 1);
        }
    }
    tail = CD_TAIL();
    tail->kind = 7;
    tail->arg8 = sector;
    Cd_request_tail = PS1_A(tail + 1);
}

/* Appends a kind-7 request for the first sector of file `file`. */
void Cd_enqueue_7_file(s32 file) {
    Cd_enqueue_7(Cd_file_table[file].lba);
}

void func_80012E98(s32 arg0);

/* Waits, handing control to the main thread each frame, until the request queue is empty. */
void Cd_wait_idle(void) {
    while (CD_TAIL() != Cd_request_queue) {
        func_80012E98(1);
    }
}

/* Nonzero while the request queue is not empty. */
s32 Cd_is_busy(void) {
    return CD_TAIL() != Cd_request_queue;
}

extern u8 D_80098788;

/* Sets D_80098788 to `value` unless it is already nonzero. */
void func_8001D854(u8 value) {
    if (D_80098788 == 0) {
        D_80098788 = value;
    }
}

/* Bit 0x20 (reading) of the last drive status byte D_80098AB8[0]. */
s32 func_8001D878(void) {
    return D_80098AB8[0] & 0x20;
}

void func_8001D888(s32 arg0) { /* the one caller passes 1; unused */
    while (Cd_is_busy() != 0) {
        func_80012E98(1);
    }
}

extern u8 Sce_flag[]; /* the scenario flag bits, 0x100 bytes */
extern u8 D_800B6130[];
void func_80067E18(void);
void func_80067E4C(void);

/* mode 0: clears the 64 words of the scene flags Sce_flag and calls func_80067E18 and func_80067E4C; otherwise copies D_800B6130 into Sce_flag (func_800176DC, count 8). */
void func_8001D8C0(s32 mode) {
    if (mode == 0) {
        s32 *flag_word = (s32 *)Sce_flag; /* PS1-layout: the 64 words of the flag area */
        s32 words_left = 0x3F;

        do {
            *flag_word++ = 0;
        } while (--words_left >= 0);
        func_80067E18();
        func_80067E4C();
    } else {
        func_800176DC(D_800B6130, Sce_flag, 8);
    }
}

extern s32 D_800BE438[16];
extern s32 D_800989F8, D_800989FC, D_80098A00;
extern u8 D_800C4C48[]; /* the record func_8001DDE4 sets up, 0x60+ bytes (PS1-layout); its first word is cleared here */

/* mode 0 also clears the 16 words at D_800BE438; always clears the first word of the record D_800C4C48 and the words D_800989F8, D_800989FC and D_80098A00. */
void func_8001D928(s32 mode) {
    s32 i;
    s32 *word;

    if (mode == 0) {
        word = D_800BE438;
        i = 15;
        do {
            *word = 0;
            i--;
            word++;
        } while (i >= 0);
    }
    *(s32 *)D_800C4C48 = 0;
    D_800989F8 = 0;
    D_800989FC = 0;
    D_80098A00 = 0;
}

extern u8 D_800C1B63[]; /* inside Game_work (+0x53) */ /* extent unknown; incomplete array preserves absolute addressing */

/* Adds 1 to the byte Game_work + 0x53. */
void func_8001D974(void) {
    D_800C1B63[0] += 1;
}

typedef void RecFn(u8 *rec);
extern s8 D_800C356C[];   /* nonzero: skip the stage hook below */
extern u32 D_80088FA8[]; /* per stage: PS1 code address of a routine run while the record D_800C4C48 is idle */
extern u32 D_80089024[]; /* per record mode (byte +1 of D_800C4C48): PS1 code address of its handler */

/* Per-frame step of the record at D_800C4C48 (byte 0: nonzero while a transition is running, byte 1: its mode, 0xFF = none). While idle
 * it runs the stage's routine; then the mode's handler gets the record; when the transition has ended it clears the mode's flag 0x380 + mode. */
void func_8001D990(void) {
    u8 *rec = D_800C4C48;

    if (rec[0] == 0) {
        if (D_800C356C[0] == 0) {
            PS1_FN(ModeFn, D_80088FA8[Game_stage])();
        }
        if (rec[0] == 0) {
            return;
        }
    }
    if (rec[1] != 0xFF) {
        PS1_FN(RecFn, D_80089024[rec[1]])(rec);
    }
    if (rec[0] == 0) {
        func_8001DA8C(rec[1] + 0x380);
    }
}

/* Whether scene flag `flag` is set (bit flag & 7 from the top of byte flag >> 3 of Sce_flag). */
s32 Sce_flag_test(u32 flag) {
    /* unused frame slot shared with the sibling functions func_800323FC, func_80012988, Stage_copy_halfwords (in this unit): the same 8 B frame, registers saved at sp+none, unused local area sp+0..7 */
    u8 pad[8]; /* unused: only reproduces the original's 8-byte stack frame */
    s32 bit = flag & 7;
    s32 idx = flag >> 3;
    s32 mask = 0x80 >> bit;

    return (Sce_flag[idx] & mask) != 0;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_8001DA8C.c (pc_functest); the boot-rung RAM compare (M7) is pending. */
/* Matching stopped at 12 differing lines: the target does not fill the first branch's delay slot (the store stays above the compare);
 * the permuter's only better result read an uninitialised variable (docs/hard.md). The form tried: `u32 n`, a `u8 *p` and a `s8 *sum`. */
extern u8 D_800B5604[]; /* thirty-two slots, each a flag number + 1 or 0 for free */
extern s8 D_800B531C[]; /* mode 12's byte (an array in every unit; this body is FUNCTIONAL, the address is a pointer anyway) */

/* Set scene flag n (bit n & 7 from the top of byte n >> 3 of the flag array), then apply the flags that follow from it:
 * a flag in 0x500..0x51F is recorded in the first free slot of D_800B5604, 0x53A..0x53C recompute D_800B531C, and the flags
 * of 0x500..0x57F set or clear their dependants (n + 0x80 and fixed ones). */
void func_8001DA8C(u32 n) {
    s32 i;
    u32 v;
    s8 *sum;

    Sce_flag[n >> 3] |= 0x80 >> (n & 7);
    if ((n - 0x500) < 0x20) {
        for (i = 0; i < 0x20; i++) {
            if (D_800B5604[i] == 0) {
                D_800B5604[i] = n + 1;
                break;
            }
        }
    }
    sum = D_800B531C;
    if (*sum != 0 && (n - 0x53A) < 3) {
        *sum = Sce_flag_test(0x53A) + Sce_flag_test(0x53B) + Sce_flag_test(0x53C);
    }
    v = n - 0x500;
    if (v < 0x80) {
        if (v < 0x20) {
            func_8001DA8C(n + 0x80);
        } else if ((n - 0x520) < 0x20) {
            if (n == 0x528) {
                func_8001DA8C(0x582);
                func_8001DA8C(0x583);
                func_8001DA8C(0x584);
                func_8001DA8C(0x585);
                func_8001DA8C(0x586);
                func_8001DA8C(0x587);
                func_8001DA8C(0x5C1);
                func_8001DA8C(0x5C2);
            }
            if (n == 0x53A) {
                func_8001DCD0(0x5BA);
                func_8001DA8C(0x5BB);
            }
            if (n == 0x53B) {
                func_8001DCD0(0x5BB);
                func_8001DA8C(0x5BC);
            }
            if (n == 0x53C) {
                func_8001DCD0(0x5BC);
            }
            return;
        } else if ((n - 0x540) < 4) {
            func_8001DA8C(n + 0x80);
        } else if ((n - 0x544) < 0x14) {
            return;
        } else if ((n - 0x558) < 0x28) {
            func_8001DA8C(n + 0x80);
        }
    }
    if (n == 0x2A) {
        func_8001DA8C(0x580);
        func_8001DA8C(0x581);
        func_8001DA8C(0x5C3);
    }
    if (n == 0x51) {
        func_8001DA8C(0x5BA);
        func_8001DA8C(0x588);
        func_8001DA8C(0x589);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DA8C);
#endif

extern u8 D_800B5600[]; /* a 3-byte list of the scenario flags (minus 0x4FF) set at the moment */
extern u8 D_800B5604[]; /* a 0x20-byte list of the same */

/* Clears scenario flag arg0; for the flags 0x500..0x51F it also removes its entry (arg0 - 0x4FF) from the two lists at D_800B5604
 * (0x20 bytes) and D_800B5600 (3 bytes). */
/* MATCHING (m7-swfix21; was FUNCTIONAL, 7 differing lines): the flag byte's address formed as the base first, then the byte index added (`flag += arg0 >> 3`;
 * `&Sce_flag[arg0 >> 3]` adds them the other way round), and the mask 0x80 in `i` (m7-farmperm4). Native test src/pc/functest/func_8001DCD0.c (kept). */
void func_8001DCD0(u32 arg0) {
    u8 *flag = Sce_flag;
    s32 i = 0x80;

    flag += arg0 >> 3;
    *flag &= ~(i >> (arg0 & 7));
    if (arg0 - 0x500 < 0x20) {
        for (i = 0; i < 0x20; i++) {
            if (D_800B5604[i] == arg0 - 0x4FF) {
                D_800B5604[i] = 0;
                break;
            }
        }
        for (i = 0; i < 3; i++) {
            if (D_800B5600[i] == arg0 - 0x4FF) {
                D_800B5600[i] = 0;
                break;
            }
        }
    }
}
