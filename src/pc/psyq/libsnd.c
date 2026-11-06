/* Psy-Q LIBSND at the API boundary, no audio (docs/pc-port.md, "libsnd/libspu stubs"; M7 task m7-sound; the user's Decision 3, option
 * (a): the study .team/m7-design-r1-report.md C.4/C.5). The sequencer and voice tables are not modelled yet;
 * S9 lays out VAB samples in software SPU RAM. Other game-visible state is: the return values it keeps,
 * the staging copy it makes between the calls of a bank transfer (so
 * the number of those calls decides RAM), and the bytes of the VAB head it reads. Sources, marked per function:
 *   [M] what the original returned when ROCK_NEO.EXE called it, recorded in PCSX-Redux by tools/pc/redux_libsnd.py (arguments and
 *       return values; nothing of the library's code was consulted, docs/legal.md; the check is tools/pc/libsnd_check.py);
 *   [R] the game's own code at the call site (src/main/game_80017618.c, its asm): whether v0 is read;
 *   [P] the public VAB file layout (below);
 *   [A] an assumption, with what retires it.
 * A call is recorded (src/pc/runtime/snd.h: counts and the scalar arguments of the latest call) and then answered. State is native
 * and holds no pointer (C8), the bank table is a plain array. */
#include "psyq/libsnd.h"

#include "snd.h"
#include "runtime.h"
#include "spu.h"

#include <stdint.h>

#include <string.h>

static PcSndRecord records[PC_SND_COUNT];

static const char *const names[PC_SND_COUNT] = {
#define PC_SND_NAME(name) #name,
    PC_SND_FUNCTIONS(PC_SND_NAME)
#undef PC_SND_NAME
};

const PcSndRecord *pc_snd_record(PcSndFn fn) {
    if ((unsigned)fn >= PC_SND_COUNT) {
        ps1_fatal("pc_snd_record: no such sound call %d", (int)fn);
    }
    return &records[fn];
}

const char *pc_snd_name(PcSndFn fn) {
    if ((unsigned)fn >= PC_SND_COUNT) {
        ps1_fatal("pc_snd_name: no such sound call %d", (int)fn);
    }
    return names[fn];
}

s32 pc_snd_find(const char *name) {
    int i;

    for (i = 0; i < PC_SND_COUNT; i++) {
        if (strcmp(names[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

void pc_snd_note4(PcSndFn fn, s32 a, s32 b, s32 c, s32 d) {
    PcSndRecord *r = &records[fn];

    r->calls++;
    r->arg[0] = a;
    r->arg[1] = b;
    r->arg[2] = c;
    r->arg[3] = d;
}

void pc_snd_note(PcSndFn fn, s32 a, s32 b, s32 c) {
    pc_snd_note4(fn, a, b, c, 0);
}

/* ---- the VAB banks ---------------------------------------------------------------------------------------------------------
 * The public VAB layout [P] (the sound-bank file format the SDK's tools write; the head is what the game copies to RAM first):
 *   0x000  32-byte header: form 'pBAV' (u32 0x56414270 read little-endian), version, id, file size (u32 at 0x0C), reserved,
 *          programs `ps` (u16 at 0x12), tones `ts` (u16 at 0x14), VAGs `vs` (u16 at 0x16), volume, pan, attributes
 *   0x020  128 program records of 16 bytes (0x800)
 *   0x820  16 tone records of 32 bytes for each of the `ps` programs (0x200 each)
 *   then   a table of 256 halfwords, the size of each VAG in units of 8 bytes (0x200 bytes): the head ends after it
 * and after the head come the VAG bodies. [M] on all 7 SsVabOpenHeadSticky calls of the boot, title/menu and first-stage runs
 * (headers of 4,128 to 6,176 bytes, 3 to 7 programs, bodies of 59,296 to 337,104 bytes): the head's size is 0x820 + 0x200 * ps +
 * 0x200, the file size minus it equals 8 times the sum of the VAG size table, and the transfer took exactly ceil(body / 0x800) calls of
 * SsVabTransBodyPartly(buffer, 0x800, id). */
#define VAB_FORM 0x56414270u
#define VAB_ID_COUNT 16            /* [A] the library's table of open banks has 16 entries (the Psy-Q manual's maximum); the game uses ids 0-4 */
#define VAB_PROGRAMS_MAX 128
#define VAB_HEAD_FIXED (0x20u + 0x800u + 0x200u)       /* header, program records, the VAG size table */
#define VAB_TONES_PER_PROGRAM 0x200u
#define VAG_TABLE_ENTRIES 256

typedef struct {
    int open;
    int done;           /* the call that completed the transfer was made */
    u32 remaining;      /* the body bytes the transfer still expects */
    u32 base;           /* SPU byte address, never a host pointer */
    u32 offset;         /* logical body bytes already submitted */
    u16 count;
    u16 sizes[VAG_TABLE_ENTRIES];
} Vab;

static Vab vabs[VAB_ID_COUNT];
static s32 reserved_voices;

/* ---- the sequence player's access numbers ---------------------------------------------------------------------------------
 * [P] the public API: SsSetTableSize(table, s_max, t_max) sets how many SEQ/SEP data can be open at once (s_max, at most 32); SsSepOpen
 * (or SsSeqOpen) gives each opened one an access number, which the later calls (play, stop, volume, SsIsEos, close) take. [M] the
 * game's one SsSepOpen in the recorded scripted run returned 0 on a table of 4 (the game's four 8-byte slots at D_80098AF8, each holding
 * the access number it got, -1 = none); that the library hands out the lowest free number, and that a close frees it for reuse, is [A].
 * What plays is a bit per sequence of the SEP (0..31): the sequencer is not modelled, so a sequence started stays "not at its end"
 * until it is stopped or its access number is closed. */
#define SEQ_ACCESS_MAX 32       /* [P] the table's upper bound */
#define SEQ_PER_SEP_MAX 32      /* [A] sequences of one SEP the stub tracks (the game's SEP table byte is a small count) */

typedef struct {
    int open;
    u32 playing;                /* bit n: sequence n of this SEP was started and not stopped */
} SeqAccess;

static SeqAccess seqs[SEQ_ACCESS_MAX];
static s32 seq_table_max;

static u32 le16(const u8 *p) {
    return (u32)p[0] | (u32)p[1] << 8;
}

static u32 le32(const u8 *p) {
    return le16(p) | le16(p + 2) << 16;
}

/* Host input buffers must be inside ps1ram. Integer comparisons avoid ordering or subtracting unrelated pointers. */
static int ram_span(const u8 *p, u32 n) {
    uintptr_t start = (uintptr_t)ps1ram, at = (uintptr_t)p;

    return at >= start && at - start <= PS1_RAM_SIZE && n <= PS1_RAM_SIZE - (at - start);
}

static void need_ram(const u8 *p, u32 n, const char *call) {
    if (!ram_span(p, n)) {
        ps1_fatal("%s: a head of %u bytes at host address %p is outside ps1ram", call, n, (const void *)p);
    }
}

void pc_snd_reset(void) {
    memset(records, 0, sizeof(records));
    memset(vabs, 0, sizeof(vabs));
    memset(seqs, 0, sizeof(seqs));
    reserved_voices = 0;
    seq_table_max = 0;
}

s32 pc_snd_seq_table_max(void) {
    return seq_table_max;
}

int pc_snd_seq_open(s32 acc) {
    return acc >= 0 && acc < SEQ_ACCESS_MAX && seqs[acc].open;
}

int pc_snd_seq_playing(s32 acc, s32 seq) {
    return pc_snd_seq_open(acc) && seq >= 0 && seq < SEQ_PER_SEP_MAX && (seqs[acc].playing >> seq & 1);
}

s32 pc_snd_reserved_voices(void) {
    return reserved_voices;
}

int pc_snd_vab_open(s32 id) {
    return id >= 0 && id < VAB_ID_COUNT && vabs[id].open;
}

u32 pc_snd_vab_remaining(s32 id) {
    return pc_snd_vab_open(id) && !vabs[id].done ? vabs[id].remaining : 0;
}

/* [M/P] docs/sound-d9-study.md, "Bank RAM and SPU RAM": stored ps gives head = 0xA20 + 0x200*ps;
 * copy the size table so overlapping game VH slots cannot change an open bank's sample layout. [M] accepted opens return id.
 * [A] reject malformed heads, inconsistent body sizes, or a base/body outside SPU RAM with -1, leaving existing state intact.
 * [A] reopening an open id replaces its state, as the earlier stub did. Head bytes stay untouched (Decision 3(a)). */
s16 SsVabOpenHeadSticky(u8 *addr, s16 vab_id, s32 sb_addr) {
    const u8 *head = addr;
    Vab bank = {0};
    u32 ps, vs, hsize, fsize, sum = 0;
    int i;

    pc_snd_note(PC_SND_SsVabOpenHeadSticky, vab_id, sb_addr, 0);
    if (vab_id < 0 || vab_id >= VAB_ID_COUNT) {
        return -1;
    }
    need_ram(head, 0x20, "SsVabOpenHeadSticky");
    /* PS1-layout: VAB fixed header's stated file size is the little-endian word at +0x0C. */
    fsize = le32(head + 0x0C);
    if (fsize < 0x20) {
        return -1;
    }
    ps = le16(head + 0x12);
    vs = le16(head + 0x16);
    if (le32(head) != VAB_FORM || ps == 0 || ps > VAB_PROGRAMS_MAX || vs >= VAG_TABLE_ENTRIES) {
        return -1;
    }
    hsize = VAB_HEAD_FIXED + VAB_TONES_PER_PROGRAM * ps;
    if (fsize < hsize) {
        return -1;
    }
    need_ram(head, hsize, "SsVabOpenHeadSticky");
    for (i = 0; i < VAG_TABLE_ENTRIES; i++) {
        bank.sizes[i] = le16(head + hsize - 2 * VAG_TABLE_ENTRIES + 2 * i);
        if ((i == 0 || (u32)i > vs) && bank.sizes[i] != 0) {
            return -1;       /* [A] no samples outside the declared 1..vs range */
        }
        sum += bank.sizes[i] * 8u;
    }
    if (sum != fsize - hsize || sb_addr < 0 || (u32)sb_addr >= PC_SPU_RAM_SIZE || sum > PC_SPU_RAM_SIZE - (u32)sb_addr) {
        return -1;
    }
    bank.open = 1;
    bank.remaining = sum;
    bank.base = (u32)sb_addr;
    bank.count = vs;
    vabs[vab_id] = bank;
    return vab_id;
}

/* [M] docs/sound-d9-study.md, "Bank return values and transfer length": -2 while incomplete, then id; the last
 * logical 1,120 bytes of the 72,800-byte bank copy 1,152 supplied bytes. Copy synchronously, retaining no ring pointer.
 * [A] other part sizes copy their logical span, rounding only the final part; insufficient source or SPU space returns -1
 * without changing RAM or progress. Invalid id/size and calls after completion also return -1; empty banks finish once. */
s16 SsVabTransBodyPartly(u8 *addr, s32 size, s16 vab_id) {
    Vab *v;
    u32 logical, span;

    pc_snd_note(PC_SND_SsVabTransBodyPartly, size, vab_id, 0);
    if (!pc_snd_vab_open(vab_id) || size <= 0) {
        return -1;
    }
    v = &vabs[vab_id];
    if (v->done) {
        return -1;
    }
    logical = v->remaining < (u32)size ? v->remaining : (u32)size;
    span = logical == v->remaining ? pc_spu_dma_span(logical) : logical;
    if (span > (u32)size || (span && !ram_span(addr, span)) || pc_spu_write(v->base + v->offset, addr, span) != 0) {
        return -1;
    }
    v->offset += logical;
    v->remaining -= logical;
    if (v->remaining > 0) {
        return -2;
    }
    v->done = 1;
    return vab_id;
}

/* [M] 1 on all 398 calls (the game calls it after every SsVabTransBodyPartly, ignores the result: [R] a statement in func_8001BB4C;
 * the synchronous native transfer is complete before returning). */
s16 SsVabTransCompleted(s32 mode) {
    pc_snd_note(PC_SND_SsVabTransCompleted, mode, 0, 0);
    return 1;
}

/* [R] void: the game ignores it (src/main/game_80017618.c:1264, the result is overwritten at once). Closes the bank for the
 * transfer state's sake; [M] three observed closes leave SPU RAM byte-equal (sound-d9-study.md). [A] an unknown id is ignored. */
void SsVabClose(s16 vab_id) {
    pc_snd_note(PC_SND_SsVabClose, vab_id, 0, 0);
    if (vab_id >= 0 && vab_id < VAB_ID_COUNT) {
        vabs[vab_id].open = 0;
        vabs[vab_id].done = 0;
        vabs[vab_id].remaining = 0;
    }
}

/* [M] returns its argument: SsSetReservedVoice(0xF) returned 15, the only call in 1,200 live frames (the game calls it when the
 * requested count changes, once at start-up). [R] the game ignores the result (func_8001AEF0 overwrites v0 at once; the study's C.4
 * said it compared it: it does not). [A] for any other argument: the original probably refuses a count above the 24 voices with -1
 * and returns the count it set otherwise; no game call passes more than 15. The count is kept for the tests. */
s8 SsSetReservedVoice(u8 voices) {
    pc_snd_note(PC_SND_SsSetReservedVoice, voices, 0, 0);
    reserved_voices = voices;
    return voices;
}

/* [M] returns its argument (0 once at boot, 2 at the first stage's start: SsUtSetReverbType(0) -> 0, (2) -> 2); [R] the game ignores
 * it. [A] the original probably returns -1 for a type it does not know; no game call passes one. */
s16 SsUtSetReverbType(s16 type) {
    pc_snd_note(PC_SND_SsUtSetReverbType, type, 0, 0);
    return type;
}

/* [R] void and ignored; [M] the original left 1 in v0 (a leftover, not in the C declaration). No effect. */
void SsUtReverbOn(void) {
    pc_snd_note(PC_SND_SsUtReverbOn, 0, 0, 0);
}

/* [R] void and ignored (src/main/game_80017618.c:847-848: the reverb depth and volume after the type was set). [M] 0 in v0. */
void SsUtSetReverbDepth(s16 l_depth, s16 r_depth) {
    pc_snd_note(PC_SND_SsUtSetReverbDepth, l_depth, r_depth, 0);
}

void SsSetRVol(s16 l_vol, s16 r_vol) {
    pc_snd_note(PC_SND_SsSetRVol, l_vol, r_vol, 0);
}

/* [M] 0 on both calls (the game stops a voice by number; [R] the result is not read: func_8001B2F0 is a wrapper that returns
 * nothing). The voice is not stopped: no voice runs. */
s16 SsUtKeyOffV(s16 vc) {
    pc_snd_note(PC_SND_SsUtKeyOffV, vc, 0, 0);
    return 0;
}

/* [M] docs/sound-d9-study.md, contracts table: all 92 results equal base + 8*sum(sizes[0..vag-1]).
 * The argument is a 1-based VAG number from tone +0x16. [A] invalid bank or VAG (including zero) returns -1,
 * outside the valid SPU byte address range; original-library failures remain unmeasured. */
s32 SsUtGetVagAddr(s16 vab, s16 vag) {
    u32 address;
    int i;

    pc_snd_note(PC_SND_SsUtGetVagAddr, vab, vag, 0);
    if (!pc_snd_vab_open(vab) || vag < 1 || vag > vabs[vab].count) {
        return -1;
    }
    address = vabs[vab].base;
    for (i = 0; i < vag; i++) {
        address += 8u * vabs[vab].sizes[i];
    }
    return (s32)address;
}

/* [A] the library's own "all voices off" reset (named by its address: the study read it as the libsnd internal that clears the voice
 * table before the reserved count changes); void and ignored. Nothing in game code reads the tables it writes ([R] no reference to
 * them in game code), so the no-op is safe. Retired by the SPU model. */
void func_80070974(s32 arg0) {
    pc_snd_note(PC_SND_func_80070974, arg0, 0, 0);
}

/* [R] the set-up calls of func_80019DE0 (`SsInit(); SsSetTableSize(...); SsSetTickMode(1); ... SsSetSerialAttr(0, 0, 1);
 * SsSetSerialVol(0, 0x7F, 0x7F); ... SsStart();`) and the volume calls of func_8001AEF0: void in every declaration, the results
 * unread. The original's v0 after them was a leftover register (0, 0x3C, 5, ...) [M], not a value. No audio: nothing happens. */
void SsInit(void) {
    pc_snd_note(PC_SND_SsInit, 0, 0, 0);
}

/* [R] void and ignored (func_80019DE0 passes its table buffer and (4, 4)). [P] `s_max` is the number of access numbers the sequence calls
 * below hand out (kept here, clamped to 0..32); the table buffer is not used. [A] a second call changes the limit only: sequences that
 * are open stay open. */
void SsSetTableSize(void *addr, s16 s_max, s16 t_max) {
    (void)addr;
    pc_snd_note(PC_SND_SsSetTableSize, s_max, t_max, 0);
    seq_table_max = s_max < 0 ? 0 : s_max > SEQ_ACCESS_MAX ? SEQ_ACCESS_MAX : s_max;
}

void SsSetTickMode(s32 tick_mode) {
    pc_snd_note(PC_SND_SsSetTickMode, tick_mode, 0, 0);
}

void SsSetSerialAttr(s32 s_num, s32 attr, s32 mode) {
    pc_snd_note(PC_SND_SsSetSerialAttr, s_num, attr, mode);
}

void SsSetSerialVol(s32 s_num, s16 l_vol, s16 r_vol) {
    pc_snd_note(PC_SND_SsSetSerialVol, s_num, l_vol, r_vol);
}

void SsStart(void) {
    pc_snd_note(PC_SND_SsStart, 0, 0, 0);
}

void SsSetMVol(s16 l_vol, s16 r_vol) {
    pc_snd_note(PC_SND_SsSetMVol, l_vol, r_vol, 0);
}

void SsSetStereo(void) {
    pc_snd_note(PC_SND_SsSetStereo, 0, 0, 0);
}

/* ---- the sequence player (SEP / SEQ), task m7-sndsep ---------------------------------------------------------------------------
 * Callers: func_8001AC58 (SEP: stop and close the slot's old one, open, play), func_8001AA8C (the SEQ twin: SsSeqOpen and SsSeqPlay), func_8001B33C and func_8001AEF0 (stop all four slots; per-frame volumes),
 * func_8001A0A8 (per-frame end-of-sequence poll). Names: SsSepOpen/SsSepPlay/SsSepClose/SsSeqClose/SsIsEos/SsSetMono are the library's
 * own (docs/psyq.md); func_80070114, _SsSndPlay_8007013c, func_80070634 and func_80070694 keep the names of their addresses. */

/* [M] the access number: SsSepOpen(0x8013B000, 4, 2) returned 0 (the one call of the recorded scripted run, the first sound command of
 * the first stage; bank 4 was open, the table 4 wide). [R] the game keeps the result in its slot and treats -1 as "none": the later
 * calls are made only for a slot that holds another number. [A] the lowest free access number below the table size; -1 when there is
 * none (the table is full or SsSetTableSize was never called) and for a bank id outside 0..15; the SEP at `addr` is not read, the
 * bank need not be open, `seq_num` (the SEP's count of sequences) is recorded and unused. */
static s16 seq_open(s16 vab_id) {
    s32 i;

    if (vab_id < 0 || vab_id >= VAB_ID_COUNT) {
        return -1;
    }
    for (i = 0; i < seq_table_max; i++) {
        if (!seqs[i].open) {
            seqs[i].open = 1;
            seqs[i].playing = 0;
            return (s16)i;
        }
    }
    return -1;
}

s16 SsSepOpen(u32 addr, s16 vab_id, s16 seq_num) {
    pc_snd_note(PC_SND_SsSepOpen, (s32)addr, vab_id, seq_num);
    return seq_open(vab_id);
}

/* [R] func_8001AA8C keeps the returned halfword in its slot; -1 skips
 * play, fade reset and command-id update. [A] share the existing SEP access
 * allocator: lowest free number, valid bank 0..15, without parsing SEQ data.
 * No new original-library measurement is claimed. */
s16 SsSeqOpen(u32 addr, s16 vab_id) {
    pc_snd_note(PC_SND_SsSeqOpen, (s32)addr, vab_id, 0);
    return seq_open(vab_id);
}

/* [R] the SEQ caller passes mode 1 and repeats 0 if command byte 1 is
 * nonzero, else 1. [A] SEQ is sequence zero of the shared access number;
 * mode 1 plays, 0 pauses, other modes are ignored. Repeats are recorded,
 * not timed, as for SsSepPlay. No original-library measurement. */
void SsSeqPlay(s16 access_num, s8 play_mode, s16 l_count) {
    pc_snd_note(PC_SND_SsSeqPlay, access_num, play_mode, l_count);
    if (pc_snd_seq_open(access_num)) {
        if (play_mode == 1) seqs[access_num].playing |= 1u;
        else if (play_mode == 0) seqs[access_num].playing &= ~1u;
    }
}

/* [R] void and ignored (func_8001AC58: `SsSepPlay(acc, seq, 1, l_count)` with l_count 0 for a looped sound command (bit 7 of the record's
 * second byte), 1 otherwise). [M] the one recorded call was (0, 0, 1, 1). [A] play_mode 1 starts the sequence, 0 pauses it (the public
 * SSPLAY_PLAY / SSPLAY_PAUSE), any other value changes nothing; a call for an access number that is not open, or a sequence number
 * outside 0..31, is ignored; `l_count` is recorded and has no effect (nothing ends). */
void SsSepPlay(s16 access_num, s16 seq_num, s8 play_mode, s16 l_count) {
    pc_snd_note4(PC_SND_SsSepPlay, access_num, seq_num, play_mode, l_count);
    if (pc_snd_seq_open(access_num) && seq_num >= 0 && seq_num < SEQ_PER_SEP_MAX) {
        if (play_mode == 1) {
            seqs[access_num].playing |= 1u << seq_num;
        } else if (play_mode == 0) {
            seqs[access_num].playing &= ~(1u << seq_num);
        }
    }
}

static void seq_close(s16 access_num) {
    if (access_num >= 0 && access_num < SEQ_ACCESS_MAX) {
        seqs[access_num].open = 0;
        seqs[access_num].playing = 0;
    }
}

/* [R] void and ignored: func_8001AC58 closes the slot's old SEP before it opens the new one, func_8001AA8C the SEQ. [A] one table serves
 * SEP and SEQ (SsSetTableSize's s_max counts both), so both closes free the access number the same way and stop what plays on it;
 * closing a number that is not open is ignored. No close was seen in the recorded runs (one sound command only). */
void SsSepClose(s16 access_num) {
    pc_snd_note(PC_SND_SsSepClose, access_num, 0, 0);
    seq_close(access_num);
}

void SsSeqClose(s16 access_num) {
    pc_snd_note(PC_SND_SsSeqClose, access_num, 0, 0);
    seq_close(access_num);
}

/* [R] void and ignored. The game calls this one for a slot of the SEQ kind and _SsSndPlay_8007013c (below) for a SEP slot, in the same
 * places: func_8001AC58 right before it closes the slot, func_8001B33C when a stage starts or the title begins (next to
 * func_8001B314's key-off of the voices and before the CD request that loads the stage's music). [A] they stop: all sequences of the
 * access number, and one sequence of it (the second argument); not measured (no call in the recorded runs). */
void func_80070114(s32 voice) {
    pc_snd_note(PC_SND_func_80070114, voice, 0, 0);
    if (pc_snd_seq_open(voice)) {
        seqs[voice].playing = 0;
    }
}

void _SsSndPlay_8007013c(s32 voice, s32 seq) {
    pc_snd_note(PC_SND__SsSndPlay_8007013c, voice, seq, 0);
    if (pc_snd_seq_open(voice) && seq >= 0 && seq < SEQ_PER_SEP_MAX) {
        seqs[voice].playing &= ~(1u << seq);
    }
}

/* [M] 1 on all 299 recorded calls (a sequence started and not at its end); the game stores the result in the slot's "played" byte
 * (D_80098AFD) every frame and func_8001AC58 reads it to tell a repeated command from a new one. [A] 1 while the sequence was started
 * and not stopped or closed since, 0 otherwise (also for an access number that is not open): there is no sequencer, so a sequence
 * never reaches its end by itself; the value after a stop is not measured. Retired by the sequencer (D9) or a probe that stops one. */
s16 SsIsEos(s16 access_num, s16 seq_num) {
    pc_snd_note(PC_SND_SsIsEos, access_num, seq_num, 0);
    return pc_snd_seq_playing(access_num, seq_num) ? 1 : 0;
}

/* [R] void and ignored (func_8001AEF0, when the mono option D_800C1B68 is set; the stereo twin SsSetStereo is recorded the same way).
 * No measurement (the option was not set in the recorded runs). No audio: nothing happens. */
void SsSetMono(void) {
    pc_snd_note(PC_SND_SsSetMono, 0, 0, 0);
}

/* [R] void and ignored: func_8001AEF0 sets the volume of each running slot every frame, the SEQ kind through this (access number, left,
 * right) and the SEP kind through func_80070694 (access number, sequence, left, right). [M] func_80070694 was called 299 times, always
 * (0, 0, 0x64, 0x64), the v0 left 0 (ignored). func_80070634 was not called in the recorded runs ([A] the same shape). Volumes are
 * recorded and have no effect: no audio. */
void func_80070634(s16 voice, s16 l, s16 r) {
    pc_snd_note(PC_SND_func_80070634, voice, l, r);
}

void func_80070694(s16 voice, s16 x, s16 l, s16 r) {
    pc_snd_note4(PC_SND_func_80070694, voice, x, l, r);
}
