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

void pc_snd_note(PcSndFn fn, s32 a, s32 b, s32 c) {
    PcSndRecord *r = &records[fn];

    r->calls++;
    r->arg[0] = a;
    r->arg[1] = b;
    r->arg[2] = c;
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
    reserved_voices = 0;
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
s8 SsSetReservedVoice(s8 voices) {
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

void SsSetTableSize(void *addr, s16 s_max, s16 t_max) {
    (void)addr;
    pc_snd_note(PC_SND_SsSetTableSize, s_max, t_max, 0);
}

void SsSetTickMode(s32 tick_mode) {
    pc_snd_note(PC_SND_SsSetTickMode, tick_mode, 0, 0);
}

void SsSetSerialAttr(s32 s_num, s32 attr, s32 mode) {
    pc_snd_note(PC_SND_SsSetSerialAttr, s_num, attr, mode);
}

void SsSetSerialVol(s32 s_num, s32 l_vol, s32 r_vol) {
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
