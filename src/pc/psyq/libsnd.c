/* Psy-Q LIBSND at the API boundary, no audio (docs/pc-port.md, "libsnd/libspu stubs"; M7 task m7-sound; the user's Decision 3, option
 * (a): the study .team/m7-design-r1-report.md C.4/C.5). The sequencer, the voice tables and the SPU behind these calls are not
 * modelled; what the game can see is: the return values it keeps, the staging copy it makes between the calls of a bank transfer (so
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

static void need_ram(const u8 *p, u32 n, const char *call) {
    if (p < ps1ram || n > PS1_RAM_SIZE || (u32)(p - ps1ram) > PS1_RAM_SIZE - n) {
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

/* [M] returns `vab_id` for a bank it accepted (ids 0, 2, 3 and 4 were opened: 0, 2, 3, 4 came back; the game keeps the result and
 * compares it with what the transfer returns, src/main/game_80017618.c: D_800C1CC8[id].v). [A] -1 for a head it cannot take (an id
 * outside 0..15, no 'pBAV' form, more than 128 programs, more than 255 VAGs, a file smaller than its head): the failure value and
 * its causes are not measured, no game call fails; retired by a probe that opens a damaged head. [A] the original rewrites the
 * head in place (about 540-580 bytes between offsets 0x28 and 0x81B, the program records [M]); this stub does not: the game's own
 * reads of the head are all of the tone records at 0x862 and up [M] (docs/pc-port.md, "libsnd/libspu stubs": Decision 3 (b) is not
 * needed for the title, menu and first stage). `sb_addr` (the SPU address the bank goes to) is recorded and not used. */
s16 SsVabOpenHeadSticky(u8 *addr, s16 vab_id, s32 sb_addr) {
    const u8 *head = addr;
    u32 ps, vs, hsize, sum = 0;
    int i;

    pc_snd_note(PC_SND_SsVabOpenHeadSticky, vab_id, sb_addr, 0);
    if (vab_id < 0 || vab_id >= VAB_ID_COUNT) {
        return -1;
    }
    need_ram(head, 0x20, "SsVabOpenHeadSticky");
    ps = le16(head + 0x12);
    vs = le16(head + 0x16);
    if (le32(head) != VAB_FORM || ps == 0 || ps > VAB_PROGRAMS_MAX || vs > VAG_TABLE_ENTRIES - 1) {
        return -1;
    }
    hsize = VAB_HEAD_FIXED + VAB_TONES_PER_PROGRAM * ps;
    if (le32(head + 0x0C) < hsize) {
        return -1;
    }
    need_ram(head, hsize, "SsVabOpenHeadSticky");
    for (i = 0; i < VAG_TABLE_ENTRIES; i++) {
        sum += le16(head + hsize - 2 * VAG_TABLE_ENTRIES + 2 * i);
    }
    vabs[vab_id].open = 1;
    vabs[vab_id].done = 0;
    vabs[vab_id].remaining = sum * 8;
    return vab_id;
}

/* [M] `-2` while more of the body is expected, `vab_id` on the call that completes it: 71, 165, 36, 29 and 97 calls for the five banks
 * of the runs, each ceil(body / 0x800) with every call 0x800 bytes (the 234 + 5 -2/id returns of the 236 + 162 + 236 calls; tools/pc/
 * redux_libsnd.py "VAB transfers"). The game copies the next 0x800 bytes into its staging buffer between the calls, so the number of
 * calls is what the RAM comparison sees; an immediate `vab_id` would change it. [A] the call takes `size` bytes of the body (the
 * game always passes 0x800, so the counts above are the only measurement; the final partial chunk counts as one call); a bank with no
 * VAG bytes completes on its first call; a bank that is not open, or a size of 0, returns -1; a call after the completing one also
 * returns -1 (nothing left). Retired by a probe that passes other sizes and calls after the end. The buffer is not read. */
s16 SsVabTransBodyPartly(u8 *addr, s32 size, s16 vab_id) {
    Vab *v;

    (void)addr;
    pc_snd_note(PC_SND_SsVabTransBodyPartly, size, vab_id, 0);
    if (vab_id < 0 || vab_id >= VAB_ID_COUNT || !vabs[vab_id].open || size <= 0) {
        return -1;
    }
    v = &vabs[vab_id];
    if (v->done) {
        return -1;
    }
    v->remaining = v->remaining > (u32)size ? v->remaining - (u32)size : 0;
    if (v->remaining > 0) {
        return -2;
    }
    v->done = 1;
    return vab_id;
}

/* [M] 1 on all 398 calls (the game calls it after every SsVabTransBodyPartly, ignores the result: [R] a statement in func_8001BB4C;
 * the original returns 1 = "completed" with the transfer done in the same call, which is what the stub's native copy-free
 * transfer is). */
s16 SsVabTransCompleted(s32 mode) {
    pc_snd_note(PC_SND_SsVabTransCompleted, mode, 0, 0);
    return 1;
}

/* [R] void: the game ignores it (src/main/game_80017618.c:1264, the result is overwritten at once). Closes the bank for the
 * transfer state's sake; [A] closing a bank that is not open is ignored. */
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

/* [A] the SPU address of a tone's sample. [R] the game stores it into a stack record that only SpuSetKeyOnWithAttr takes, which this
 * build does not run on a voice; the original returned SPU addresses (0x8D60, 0x16280, 0x52280 ... [M]), 0 here: no SPU memory is
 * laid out. Retired by the SPU model, a later milestone (D9: real sound). */
s32 SsUtGetVagAddr(s16 vab, s16 tone) {
    pc_snd_note(PC_SND_SsUtGetVagAddr, vab, tone, 0);
    return 0;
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
 * Callers: func_8001AC58 (SEP: stop and close the slot's old one, open, play), func_8001AA8C (the SEQ twin: SsSeqOpen, SsSeqPlay,
 * a SEQ is the one sequence 0 of its access number), func_8001B33C and func_8001AEF0 (stop all four slots; per-frame volumes),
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

/* [R] SsSeqOpen(*(u32 *)(table + sep * 8), bank) in func_8001AA8C, the plain-SEQ twin of SsSepOpen (no sequence count); the result is
 * kept in the slot and -1 means "none". [A] the same rules and the same table as SsSepOpen; the SEQ at `addr` is not read. */
s16 SsSeqOpen(u32 addr, s16 vab_id) {
    pc_snd_note(PC_SND_SsSeqOpen, (s32)addr, vab_id, 0);
    return seq_open(vab_id);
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

/* [R] func_8001AA8C: SsSeqPlay(acc, 1, 0) for a looped sound command (bit 7 of the record's second byte), SsSeqPlay(acc, 1, 1) otherwise.
 * [A] the SEQ is sequence 0 of its access number: play_mode 1 starts it, 0 pauses it, any other value changes nothing; an access number
 * that is not open is ignored; `l_count` is recorded and has no effect. */
void SsSeqPlay(s16 access_num, s8 play_mode, s16 l_count) {
    pc_snd_note(PC_SND_SsSeqPlay, access_num, play_mode, l_count);
    if (pc_snd_seq_open(access_num)) {
        if (play_mode == 1) {
            seqs[access_num].playing |= 1u;
        } else if (play_mode == 0) {
            seqs[access_num].playing &= ~1u;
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
