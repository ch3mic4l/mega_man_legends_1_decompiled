/* Psy-Q LIBSND at the API boundary, no audio (docs/pc-port/libsnd-libspu-stubs.md, "libsnd/libspu stubs"; M7 task m7-sound; the user's Decision 3, option
 * (a): the study .team/m7-design-r1-report.md C.4/C.5). S10 sequences live in libsnd_seq.c;
 * S9 lays out VAB samples in software SPU RAM. Other game-visible state is: the return values it keeps,
 * the staging copy it makes between the calls of a bank transfer (so
 * the number of those calls decides RAM), and the bytes of the VAB head it reads. Sources, marked per function:
 *   [M] what the original returned when ROCK_NEO.EXE called it, recorded in PCSX-Redux by tools/pc/redux_libsnd.py (arguments and
 *       return values; nothing of the library's code was consulted, docs/legal.md; the check is tools/pc/libsnd_check.py);
 *   [R] the game's own code at the call site (src/main/cd_loader.c, its asm): whether v0 is read;
 *   [P] the public VAB file layout (below);
 *   [A] an assumption, with what retires it.
 * A call is recorded (src/pc/runtime/snd.h: counts and the scalar arguments of the latest call) and then answered. State is native
 * and holds no pointer (C8), the bank table is a plain array. */
#include "psyq/libsnd.h"

#include "snd.h"
#include "runtime.h"
#include "spu.h"
#include "libsnd_seq.h"

#include <stdint.h>

#include <string.h>

static PcSndRecord records[PC_SND_COUNT];
static PcSndCallObserver call_observer;    /* pc_snd_observe_calls; not cleared by pc_snd_reset */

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
    if (call_observer != NULL) {
        call_observer(fn, a, b, c, d);
    }
}

void pc_snd_observe_calls(PcSndCallObserver observer) {
    call_observer = observer;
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
    u8 programs[0x800];
    u8 tones[128 * 0x200];
    u16 programs_count;
    u8 volume, pan;
} Vab;

static Vab vabs[VAB_ID_COUNT];
static s32 reserved_voices;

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
    pc_snd_seq_reset();
    pc_snd_spu_reset();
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

/* [M/P] docs/sound-d9-study.md, "Bank RAM and SPU RAM": stored ps gives head = 0xA20 + 0x200*ps;
 * copy the size table so overlapping game VH slots cannot change an open bank's sample layout. [M] accepted opens return id.
 * [A] reject malformed heads, inconsistent body sizes, or a base/64-byte-rounded body outside SPU RAM with -1,
 * leaving existing state intact.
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
    if (sum != fsize - hsize || sb_addr < 0 || (u32)sb_addr >= PC_SPU_RAM_SIZE ||
        pc_spu_dma_span(sum) > PC_SPU_RAM_SIZE - (u32)sb_addr) {
        return -1;
    }
    /* PS1-layout: VH programs +0x20 (128 x 16), packed tones +0x820 (ps x 0x200), gains +0x18/+0x19. */
    memcpy(bank.programs, head + 0x20, sizeof(bank.programs));
    memcpy(bank.tones, head + 0x820, ps * 0x200);
    bank.programs_count = ps;
    bank.volume = head[0x18];
    bank.pan = head[0x19];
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

/* [M] 1 on all 398 calls (the game calls it after every SsVabTransBodyPartly, ignores the result: [R] a statement in Cd_state_read_chunks;
 * the synchronous native transfer is complete before returning). */
s16 SsVabTransCompleted(s32 mode) {
    pc_snd_note(PC_SND_SsVabTransCompleted, mode, 0, 0);
    return 1;
}

/* [R] void: the game ignores it (src/main/cd_loader.c:1264, the result is overwritten at once). Closes the bank for the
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
 * requested count changes, once at start-up). [R] the game ignores the result (Sound_mixer_step overwrites v0 at once; the study's C.4
 * said it compared it: it does not). [A] for any other argument: the original probably refuses a count above the 24 voices with -1
 * and returns the count it set otherwise; no game call passes more than 15. The count is kept for the tests. */
s8 SsSetReservedVoice(u8 voices) {
    pc_snd_note(PC_SND_SsSetReservedVoice, voices, 0, 0);
    reserved_voices = voices;
    return voices;
}

static int16_t rvol_level(s16 v);

/* D9 S20: one register store to the SPU's reverb unit (spu.h), in the original's order (R1, docs/sound-d9-reverb.md). */
static void rvb_store(u32 reg, u16 value) {
    pc_spu_reverb_reg_write(reg, value);
}
static void rvb_out_volume(u16 l, u16 r) {
    rvb_store(PC_SPU_REG_VLOUT, l);
    rvb_store(PC_SPU_REG_VROUT, r);
}

/* [M] returns its argument (0 once at boot, 2 at the first stage's start: SsUtSetReverbType(0) -> 0, (2) -> 2); [R] the game ignores
 * it. [A] the original probably returns -1 for a type it does not know; no game call passes one (nothing is written here).
 * [M] (R1, D9 S20) the stores: SPUCNT bit 7 cleared if it was set, vLOUT/vROUT 0, the 32 registers DC0h..DFEh in port order
 * (type 0: all 0; type 2: psx-spx's Studio Small), mBASE (type 0: FFFEh, a 16-byte area; type 2: FC18h), then bit 7 set again
 * if it was set (type 2 at the first stage); with bit 7 clear (type 0 at boot) SPUCNT is not written at all. */
s16 SsUtSetReverbType(s16 type) {
    u16 regs[32], mbase, cnt;
    int i;

    pc_snd_note(PC_SND_SsUtSetReverbType, type, 0, 0);
    if (type == 0) {
        memset(regs, 0, sizeof(regs));
        mbase = 0xFFFE;
    } else if (pc_spu_reverb_preset((u32)(u16)type, regs, &mbase) != 0) {
        return type;
    }
    cnt = pc_spu_reverb_reg_read(PC_SPU_REG_SPUCNT);
    if (cnt & 0x80u) {
        rvb_store(PC_SPU_REG_SPUCNT, (u16)(cnt & ~0x80u));
    }
    rvb_out_volume(0, 0);
    for (i = 0; i < 32; i++) {
        rvb_store(PC_SPU_REG_REVERB + 2u * (u32)i, regs[i]);
    }
    rvb_store(PC_SPU_REG_MBASE, mbase);
    if (cnt & 0x80u) {
        rvb_store(PC_SPU_REG_SPUCNT, cnt);
    }
    return type;
}

/* [R] void and ignored; [M] the original left 1 in v0 (a leftover, not in the C declaration). [M] (R1) one store: SPUCNT with
 * bit 7 (the unit's write enable) set (C001h -> C081h); the call names no voice, EON comes per voice from the tone's mode byte at
 * key on (libsnd_seq.c). (SsUtReverbOff is called only inside the library, never by the game: no HLE.) */
void SsUtReverbOn(void) {
    pc_snd_note(PC_SND_SsUtReverbOn, 0, 0, 0);
    rvb_store(PC_SPU_REG_SPUCNT, (u16)(pc_spu_reverb_reg_read(PC_SPU_REG_SPUCNT) | 0x80u));
}

/* [R] void and ignored (src/main/cd_loader.c:2154-2155: the reverb depth and volume after the type was set). [M] 0 in v0.
 * [M] (R1, R2 r2_vol) vLOUT then vROUT with SsSetRVol's law (rvol_level): the game's (0x40, 0x40) stores 4080h twice, and its
 * SsSetRVol(0x40, 0x40) right after stores the same values again. */
void SsUtSetReverbDepth(s16 l_depth, s16 r_depth) {
    pc_snd_note(PC_SND_SsUtSetReverbDepth, l_depth, r_depth, 0);
    rvb_out_volume((u16)rvol_level(l_depth), (u16)rvol_level(r_depth));
}

/* D9 S19, the libsnd volume scales [M] (R2 fixture r2_vol: inputs 0, 1, 2, 3Fh/40h, 41h/7Eh, 7Fh, 80h/FFh, 7FFFh/-1 on both
 * sides; docs/sound-d9-study.md, "R2 fixture observations"). The original computes each register in 32 bits and stores 16:
 *  - the reverb output volume (SsSetRVol, and SsUtSetReverbDepth): v * 7FFFh / 7Fh, no clamp (80h -> 8101h, 7FFFh -> 0, -1 -> FEFEh);
 *  - the CD and external inputs (SsSetSerialVol): v * 7FFEh / 7Fh (= v * 102h, so 7Fh -> 7FFEh), v above 7Fh taken as 7Fh, none
 *    below (-1 -> FEFEh);
 *  - the main volume (SsSetMVol): v * 3FFFh / 7Fh (= v * 81h, 7Fh -> 3FFFh) in the 15 bits of the direct mode, no clamp
 *    (80h -> 4080h, FFh -> 007Fh). */
static int16_t rvol_level(s16 v) {
    return (int16_t)(v * 0x7FFF / 0x7F);
}
static int16_t serial_level(s16 v) {
    if (v > 0x7F) v = 0x7F;
    return (int16_t)(v * 0x7FFE / 0x7F);
}
static u16 main_level(s16 v) {
    return (u16)((v * 0x3FFF / 0x7F) & 0x7FFF);
}

/* [M] (R1) vLOUT then vROUT. */
void SsSetRVol(s16 l_vol, s16 r_vol) {
    pc_snd_note(PC_SND_SsSetRVol, l_vol, r_vol, 0);
    rvb_out_volume((u16)rvol_level(l_vol), (u16)rvol_level(r_vol));
}

/* [M] 0 on both calls (the game stops a voice by number; [R] the result is not read: Sound_key_off_voice is a wrapper that returns
 * nothing). [M] The library's status for the voice drops at once; the key off reaches the SPU later (libspu.c, pc_snd_spu_key_off:
 * queued, written at the next sequencer tick). [A] a number outside 0..23 does nothing. */
s16 SsUtKeyOffV(s16 vc) {
    pc_snd_note(PC_SND_SsUtKeyOffV, vc, 0, 0);
    if (vc >= 0 && vc < PC_SPU_VOICES) {
        pc_snd_seq_util_off(vc);
        pc_snd_spu_key_off(1u << vc);
    }
    return 0;
}

static s32 vag_address(s16 vab, s16 vag);

/* D9 S11, Psy-Q API completeness: [R] no game caller (the game's own sounds use SpuSetKeyOnWithAttr). The voice is the caller's,
 * inside the reservation or not, and a score may take it back (D9 S19 [M], libsnd_seq.c pc_snd_seq_util_on); the tone's sample,
 * ADSR and pitch and the key on reach the SPU at the next sequencer tick [M] (R2 r2_pair; libspu.c, pc_snd_spu_key_on), where the
 * key on cancels an off queued for the same voice [M]. [M] (R2 r2_ks/r2_pair, tone 0 of programs 1 and 2) voll/volr 0..127 scale
 * the tone's gain linearly, with the pitch of rule P; [A] fine is 1/128 semitone added to the tone's (rule P, libsnd_seq.c
 * table_pitch), no pan law; the result is the voice [M: 0..9 returned], -1 for a voice outside 0..23 or a missing bank, program,
 * tone or sample [A].
 * The record keeps the first four arguments (voice, bank, program, tone). */
s16 SsUtKeyOnV(s16 vc, s16 vab, s16 prog, s16 tone, s16 note, s16 fine, s16 voll, s16 volr) {
    PcSndTone t;
    s32 address;

    pc_snd_note4(PC_SND_SsUtKeyOnV, vc, vab, prog, tone);
    if (vc < 0 || vc >= PC_SPU_VOICES || !pc_snd_bank_tone(vab, prog, tone, &t)) {
        return -1;
    }
    address = vag_address(vab, t.vag);
    if (address < 0) {
        return -1;
    }
    return pc_snd_seq_util_on(vc, &t, (u32)address, note, fine, voll, volr);
}

/* [M] docs/sound-d9-study.md, contracts table: all 92 results equal base + 8*sum(sizes[0..vag-1]).
 * The argument is a 1-based VAG number from tone +0x16. [A] invalid bank or VAG (including zero) returns -1,
 * outside the valid SPU byte address range; original-library failures remain unmeasured. */
s32 SsUtGetVagAddr(s16 vab, s16 vag) {
    pc_snd_note(PC_SND_SsUtGetVagAddr, vab, vag, 0);
    return vag_address(vab, vag);
}

static s32 vag_address(s16 vab, s16 vag) {
    u32 address;
    int i;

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

/* [R] the set-up calls of Sound_init (`SsInit(); SsSetTableSize(...); SsSetTickMode(1); ... SsSetSerialAttr(0, 0, 1);
 * SsSetSerialVol(0, 0x7F, 0x7F); ... SsStart();`) and the volume calls of Sound_mixer_step: void in every declaration, the results
 * unread. The original's v0 after them was a leftover register (0, 0x3C, 5, ...) [M], not a value. The volumes reach the software
 * SPU (SsSetSerialVol, SsSetMVol below); the rest is recorded only. */
/* [M] (R1, D9 S20) SsInit's reverb stores: vLOUT/vROUT 0, mBASE FFFEh (the 16-byte area), vLOUT/vROUT 0 again. */
void SsInit(void) {
    pc_snd_note(PC_SND_SsInit, 0, 0, 0);
    rvb_out_volume(0, 0);
    rvb_store(PC_SPU_REG_MBASE, 0xFFFE);
    rvb_out_volume(0, 0);
}

/* [R] void and ignored (Sound_init passes its table buffer and (4, 4)). [P] `s_max` is the number of access numbers the sequence calls
 * below hand out (kept here, clamped to 0..32); the table buffer is not used. [A] a second call changes the limit only: sequences that
 * are open stay open. */
void SsSetTableSize(void *addr, s16 s_max, s16 t_max) {
    (void)addr;
    pc_snd_note(PC_SND_SsSetTableSize, s_max, t_max, 0);
    pc_snd_seq_limits(s_max, t_max);
}

void SsSetTickMode(s32 tick_mode) {
    pc_snd_note(PC_SND_SsSetTickMode, tick_mode, 0, 0);
}

void SsSetSerialAttr(s32 s_num, s32 attr, s32 mode) {
    pc_snd_note(PC_SND_SsSetSerialAttr, s_num, attr, mode);
}

/* D9 S8: serial input 0 (the CD) at 0..7Fh, as the CD input volume (psx-spx CD Audio Input Volume, 1F801DB0h, signed 16-bit), the
 * scale of serial_level [M] (S19, R2 r2_vol: 7Fh -> 7FFEh); written through pc_spu_cd_input with no frames, and the audio sink
 * passes it back with each CD block (pc_spu_cd_volume). Serial input 1 (external audio, 1F801DB4h) is recorded only: the original
 * writes it with the same law [M] (R2: (1, 40h, 7Fh) -> 4080h/7FFEh), and the console has nothing on it. */
void SsSetSerialVol(s32 s_num, s16 l_vol, s16 r_vol) {
    pc_snd_note(PC_SND_SsSetSerialVol, s_num, l_vol, r_vol);
    if (s_num == 0) {
        pc_spu_cd_input(NULL, 0, serial_level(l_vol), serial_level(r_vol));
    }
}

void SsStart(void) {
    pc_snd_note(PC_SND_SsStart, 0, 0, 0);
}

/* D9 S8: the main volume at 0..7Fh as the main volume register in direct mode (psx-spx Main Volume, 1F801D80h: bit 15 clear, the
 * level is the register x 2, so 7Fh -> 3FFFh, a level of 7FFEh), the scale of main_level [M] (S19, R2 r2_vol). */
void SsSetMVol(s16 l_vol, s16 r_vol) {
    pc_snd_note(PC_SND_SsSetMVol, l_vol, r_vol, 0);
    pc_spu_main_volume(main_level(l_vol), main_level(r_vol));
}

void SsSetStereo(void) {
    pc_snd_note(PC_SND_SsSetStereo, 0, 0, 0);
}

/* PS1-layout: public VH program records are 16 bytes (tone count +0, volume +1, pan +4); packed tone records
 * are 32 bytes (priority +0, volume/pan +2/+3, centre/fine +4/+5, key bounds +6/+7, bends +12/+13, ADSR +16/+18, VAG +22).
 * [P/A] Copy one public-format tone from S9's retained VH tables. Nonempty programs consume packed 0x200-byte
 * tone blocks; the program byte is the MIDI program number. Malformed counts/ranges never address outside the copy.
 * [A] program packing follows the public VH layout; S2 will measure tuning and gain details. */
int pc_snd_bank_tone(int bank, int program, int tone, PcSndTone *out) {
    Vab *v;
    const u8 *p, *t;
    int i, packed = 0;

    if (!pc_snd_vab_open(bank) || program < 0 || program >= 128 || tone < 0 || tone >= 16) return 0;
    v = &vabs[bank];
    /* PS1-layout: program count +0 and gains +1/+4; packed tone priority +0, volume/pan +2/+3, centre/fine +4/+5,
     * key bounds +6/+7, bends +12/+13, ADSR +16/+18 and VAG +22, as documented above. */
    p = v->programs + program * 16;
    if (p[0] > 16 || tone >= p[0]) return 0;
    for (i = 0; i < program; i++) packed += v->programs[i * 16] != 0;
    if (packed >= v->programs_count) return 0;
    t = v->tones + packed * 0x200 + tone * 32;
    if (t[6] > t[7] || t[7] > 127 || t[4] > 127 || t[5] > 127) return 0;
    *out = (PcSndTone){.priority=t[0], .mode=t[1], .volume=t[2], .pan=t[3], .center=t[4], .fine=t[5], .low=t[6], .high=t[7],
        .bend_down=t[12], .bend_up=t[13], .adsr1=le16(t+16), .adsr2=le16(t+18), .vag=le16(t+22),
        .program_volume=p[1], .program_pan=p[4], .bank_volume=v->volume, .bank_pan=v->pan};
    return 1;
}

/* [R] the game calls it when its mono option is set (cd_loader.c). [M] recorded only (S19, R2 r2_mono): in the original it
 * writes no SPU register, and the sequencer's voices keep their panned volumes, the notes keyed after it (CC10 0, 127, 32: left
 * 3FFFh/right 0, 0/3FFFh, 3FFFh/1082h, as before it) and a note held across it alike. SsSetStereo likewise. */
void SsSetMono(void) {
    pc_snd_note(PC_SND_SsSetMono, 0, 0, 0);
}
