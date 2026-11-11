/* D9 S10: native SEQ/SEP sequencer. Sources: psx-spx "CDROM File Audio Sequences SEQ/SEP", "VAB",
 * "SPU ADPCM Pitch", and loveemu's original public PSX_SEQ_Format notes (2006-06-30). No library asm or
 * third-party implementation was read. [M] game contracts are in sound-d9-study.md; [A] S2 will measure
 * repeat/control semantics, tick phase, tuning and gain. Synthetic vectors pin these choices in one module. */
#include "psyq/libsnd.h"
#include "libsnd_seq.h"
#include "runtime.h"
#include "snd.h"
#include <math.h>
#include <stdint.h>
#include <string.h>

#define ACCESS_MAX 32
#define TRACK_MAX 32
#define SOUND_HZ 60u                 /* [A] nominal NTSC sound cadence; S2/S6 measure suppression/phase */
#define EVENT_BUDGET 65536            /* global dispatch cap per tick, across all accesses/tracks */

typedef struct {
    u32 pos, end;
    u8 running;
} Reader;
typedef struct {
    u32 delta, tempo;
    u8 status, a, b;
} Event;
typedef struct {
    u8 program, volume, pan, expression, nrpn;
    u16 bend;
} Channel;
typedef struct {
    u32 start, end, initial_tempo, tempo, events, rewinds;   /* rewinds: CC99 loop rewinds since the play (D9 S16) */
    u16 resolution;
    Reader reader;
    Event next;
    uint64_t wait;                    /* delta * tempo * SOUND_HZ, in resolution-microseconds */
    Reader loop;
    int loop_valid, loop_left;
    int state, repeats;               /* 0 stopped, 1 playing, 2 paused; 0 repeats is infinite */
    s16 left, right;
    u32 keyed;                        /* voices this score keyed on since SsSeqOpen: rule K's end mask [M] */
    Channel channel[16];
} Track;
typedef struct {
    int open, count, bank;
    Track track[TRACK_MAX];
} Access;
typedef struct {
    int active, access, sequence, channel, note, velocity;
    u32 on_tick, off_tick;            /* sound_tick of the key on / of the key off (S11 allocator) */
    u32 serial;                       /* the order of the key on among all key ons (S19: the allocator's age) */
    PcSndTone tone;
    PcSpuVoice params;
} Note;
NATIVE_ONLY(Reader);
NATIVE_ONLY(Event);
NATIVE_ONLY(Channel);
NATIVE_ONLY(Track);
NATIVE_ONLY(Access);
NATIVE_ONLY(Note);
static Access accesses[ACCESS_MAX];
static Note notes[PC_SPU_VOICES];
static int access_limit, track_limit;
static int tick_start;               /* flattened (access, track) slot after the last capped track */
static u32 sound_tick;
static u32 held;                     /* voices SsUtKeyOnV keyed on, not released by SsUtKeyOffV nor taken by a score since */
static u32 key_serial;               /* key ons so far (Note.serial) */
static PcSpuVoice util_regs[PC_SPU_VOICES];   /* SsUtKeyOnV's registers, written at the next tick (S19) */
static u32 util_set, util_rvb;
static PcSndSeqObserver observer;

static u32 be(const u8 *p, int n) {
    u32 value = 0;
    while (n--) value = value * 256 + *p++;
    return value;
}
static int byte(Reader *r, u8 *out) {
    if (r->pos >= r->end) return 0;
    *out = ps1ram[r->pos++];
    return 1;
}
static int vlq(Reader *r, u32 *value) {
    int i;
    u8 v;
    *value = 0;
    for (i = 0; i < 4; i++) {
        if (!byte(r, &v)) return 0;
        *value = *value * 128 + (v & 127);
        if (!(v & 128)) return 1;
    }
    return 0;
}
/* [P] channel running status and SEQ's meta running status; FF51 has three tempo bytes without a length.
 * EOT is FF2F00. Other MIDI meta events carry their standard VLQ length; unsupported system messages fail closed. */
static int event(Reader *r, Event *e) {
    u8 v;
    u32 size;
    *e = (Event){0};
    if (!vlq(r, &e->delta) || r->pos >= r->end) return 0;
    v = ps1ram[r->pos];
    if (v & 128) {
        r->running = v;
        r->pos++;
    }
    e->status = r->running;
    if (e->status == 255) {
        if (!byte(r, &e->a)) return 0;
        if (e->a == 0x51) {
            if (r->end - r->pos < 3) return 0;
            e->tempo = be(ps1ram + r->pos, 3);
            r->pos += 3;
            return e->tempo != 0;
        }
        if (!vlq(r, &size) || size > r->end - r->pos || (e->a == 0x2F && size != 0)) return 0;
        r->pos += size;
        return 1;
    }
    if (e->status < 0x80 || e->status >= 0xF0 || !byte(r, &e->a) || e->a > 127) return 0;
    if ((e->status & 0xE0) != 0xC0 && (!byte(r, &e->b) || e->b > 127)) return 0;
    return 1;
}
static Track *track(int a, int s) {
    return a >= 0 && a < ACCESS_MAX && accesses[a].open && s >= 0 && s < accesses[a].count ?
        &accesses[a].track[s] : NULL;
}
static int eot(const Event *e) { return e->status == 255 && e->a == 0x2F; }

/* Validate the complete linear stream before consuming an access number. Internal loops are played later;
 * finite storage bounds guarantee this validation terminates even for an infinite phrase loop. */
static int parse_track(Track *t, u32 header, u32 start, u32 end, int exact) {
    Reader r = {start, end, 0};
    Event e;
    const u8 *h = ps1ram + header;
    memset(t, 0, sizeof(*t));
    /* PS1-layout: shared SEQ/SEP timing header: resolution +0 (2 BE), tempo +2 (3 BE), meter +5/+6. */
    t->resolution = be(h, 2);
    t->tempo = t->initial_tempo = be(h + 2, 3);
    /* [A] reject nonsensical meter; it does not change playback time. S2 will measure invalid inputs. */
    if (!t->resolution || !t->tempo || !h[5] || h[6] > 7) return 0;
    while (event(&r, &e)) {
        if (eot(&e)) {
            if (exact && r.pos != end) return 0;
            t->start = start;
            t->end = r.pos;
            t->left = t->right = 127;
            return 1;
        }
    }
    return 0;
}

s16 pc_snd_seq_open_sized(u32 addr, u32 length, s16 bank, s16 count, int sep) {
    u32 pos = addr & 0x1FFFFFFFu, end, size;
    Access candidate = {0};
    int i, slot;
    if (bank < 0 || bank >= 16 || pos >= PS1_RAM_SIZE || length > PS1_RAM_SIZE - pos || length < 6) return -1;
    if (addr >= PS1_RAM_SIZE && addr - pos != PS1_KSEG0_BASE && addr - pos != PS1_KSEG1_BASE) return -1;
    if (memcmp(ps1ram + pos, "pQES", 4)) return -1;
    for (slot = 0; slot < access_limit && accesses[slot].open; slot++);
    if (slot == access_limit) return -1;
    end = pos + length;
    if (sep) {
        if (be(ps1ram + pos + 4, 2) != 0 || count <= 0 || count > track_limit) return -1;
        pos += 6;
        for (i = 0; i < count; i++) {
            if (end - pos < 13 || be(ps1ram + pos, 2) != (u32)i) return -1;
            size = be(ps1ram + pos + 9, 4);
            if (size > end - pos - 13 || !parse_track(&candidate.track[i], pos + 2, pos + 13, pos + 13 + size, 1)) return -1;
            pos += 13 + size;
        }
    } else {
        if (length < 15 || be(ps1ram + pos + 4, 4) != 1 || track_limit < 1) return -1;
        if (!parse_track(&candidate.track[0], pos + 8, pos + 15, end, 0)) return -1;
        count = 1;
    }
    candidate.open = 1;
    candidate.bank = bank;
    candidate.count = count;
    accesses[slot] = candidate;
    return slot;
}
static s16 open_ram(u32 addr, s16 bank, s16 count, int sep) {
    u32 off = addr & 0x1FFFFFFFu;
    return pc_snd_seq_open_sized(addr, off < PS1_RAM_SIZE ? PS1_RAM_SIZE - off : 0, bank, count, sep);
}
s16 SsSeqOpen(u32 addr, s16 bank) {
    pc_snd_note(PC_SND_SsSeqOpen, (s32)addr, bank, 0);
    return open_ram(addr, bank, 1, 0);
}
s16 SsSepOpen(u32 addr, s16 bank, s16 count) {
    pc_snd_note(PC_SND_SsSepOpen, (s32)addr, bank, count);
    return open_ram(addr, bank, count, 1);
}

static int clamp(int x, int hi) { return x < 0 ? 0 : x > hi ? hi : x; }
/* D9 S13 rules P/R (docs/sound-d9-alloc.md). [M] Redux fixtures (sequences, tone fine 0..127): the tone's fine tune, 1/128
 * semitone, is kept to 1/16 semitone (>> 3) and raises the pitch; the step is floor(4096*2^(i/192)) for the 1/16-semitone step i
 * inside the octave, shifted by the octave (calc/12 - 5), a right shift truncating; 0x1000 at the centre.
 * [A] no fixture calls SsUtKeyOnV or reaches 128: the call's fine adds to the tone's, a sum of a full semitone carries into the
 * note, a calc below 0 floor-divides. The shift is clamped for the API's s16 note and fine (no game caller): past +16 the pitch
 * is above PC_SPU_PITCH_MAX anyway, and at -31 the step is 0. */
static double table_pitch(int note, const PcSndTone *tone, int fine) {
    int sf = (fine + tone->fine) >> 3, carry = sf >> 4;
    int calc = note - tone->center + 60 + carry;
    int oct = calc >= 0 ? calc / 12 : -((11 - calc) / 12);
    int i = 16 * (calc - 12 * oct) + (sf & 15), sh = oct - 5;
    u32 step = (u32)(4096.0 * exp2(i / 192.0));

    if (sh > 16) sh = 16;
    else if (sh < -31) sh = -31;
    return sh >= 0 ? (double)(step << sh) : (double)(step >> -sh);
}
/* D9 S19 [M] (R2 fixtures, docs/sound-d9-study.md, "R2 fixture observations").
 * Bend (r2_bend, r2_bend_s: 12 values from 0 to 3FFFh, ranges 12/2 and 2/12): only the 14-bit value's high 7 bits m count; the bend
 * is (m - 64) * down * 128 / 64 below the centre and (m - 64) * up * 128 / 63 above it, in 1/128 semitone (down = tone byte +12,
 * up = +13), added to the tone's fine tune before the table, so it keeps the table's 1/16-semitone steps (0 -> -down, 7Fh -> +up
 * exactly; 2080h moves nothing). A note keyed on a bent channel starts at its plain pitch: the bend reaches the notes already keyed
 * when it is sent (r2_bend: bend 3FFFh, then a note on that channel in the same tick: pitch 5CDh, the unbent value) [M]; [A] a later
 * update of that note (another controller) is taken to apply the channel's bend then.
 * Gain (r2_gain*, r2_svol, and every score note of r2_hold, r2_over and r2_prio: 41 register values): a = velocity * CC7 / 127, then a
 * 15-bit level 129 * a (16383 * a / 127) scaled by CC11, the bank, tone and program volumes and the sequence's own volume
 * (func_80070634/func_80070694), each x / 127 truncated, and the register is level * level / 16383: the sequencer's gain is the
 * square of the product. [A] the order of the truncations past "bank before tone" (r2_hold) is not measured: other orders differ by
 * at most a few units.
 * Pan (r2_pan*: 13 CC10 values, tone pan 32, program pan 96, bank pan 32): CC10, the tone pan and the program pan each attenuate the
 * opposite side alone, p / 63 on the right for p below 64 and (127 - p) / 63 on the left above it (63 and 64 are both centre), before
 * the square; the bank pan is not used. A note already keyed that a controller re-volumes (update) takes CC10 0 as 1 [M] (r2_pan,
 * r2_mono: CC10 0 sent to a sounding note gives the right side 2 at level 12900 and 4 at 16383, pan 1's values, where a note keyed
 * at CC10 0 gets 0) [A: the other updates (CC7, CC11, bend, the sequence volume) are taken to do the same; only CC10 was sent]. */
static int bend_fine(const Channel *c, const PcSndTone *tone) {
    int m = c->bend >> 7;
    return m < 64 ? (m - 64) * tone->bend_down * 128 / 64 : (m - 64) * tone->bend_up * 128 / 63;
}
static void pan_side(int p, int64_t *l, int64_t *r) {
    if (p < 64) *r = *r * p / 63;
    else if (p > 64) *l = *l * (127 - p) / 63;
}
/* int64_t: the bank, tone and program volume bytes are not limited to 127 (pc_snd_bank_tone), so with all three at 255 the level
 * reaches 132618 and its square passes INT_MAX. The register takes the low 16 bits of the wide result, C's defined conversion; R2
 * measured no byte above 127, so that value is no claim about the original library (seqtest.c, wide_volume_bytes). */
static void parameters(Note *n, int live) {
    Track *t = track(n->access, n->sequence);
    Channel *c = &t->channel[n->channel];
    PcSndTone *tone = &n->tone;
    double pitch = table_pitch(n->note, tone, live ? bend_fine(c, tone) : 0);
    int64_t level = 129 * (n->velocity * c->volume / 127), l, r;
    level = level * c->expression / 127;
    level = level * tone->bank_volume / 127;
    level = level * tone->volume / 127;
    level = level * tone->program_volume / 127;
    l = level * t->left / 127;
    r = level * t->right / 127;
    pan_side(live && c->pan == 0 ? 1 : c->pan, &l, &r);
    pan_side(tone->pan, &l, &r);
    pan_side(tone->program_pan, &l, &r);
    n->params.pitch = pitch >= PC_SPU_PITCH_MAX ? PC_SPU_PITCH_MAX : (u16)(pitch + 0.5);
    n->params.vol_l = (u16)(l * l / 16383);
    n->params.vol_r = (u16)(r * r / 16383);
}
/* D9 S18 (R1, docs/sound-d9-alloc.md "Rule T"): the sequencer's key ons and offs are not written in the tick that dispatches them.
 * They collect in two masks, and the next tick writes them at its start, after the queued SsUtKeyOffV/SsUtKeyOnV keys (seq_tick):
 * Redux's tick (SsSeqCalledTbyT) calls its key write (func_800725E0: SpuSetKey(0, off), SpuSetKey(1, on), then
 * SpuSetReverbVoice, the EON write) before it walks the scores [M]. So a keyed voice's EON bit (the tone's mode byte) is written
 * with its key on, after it [M]. A key on cancels an off of the same voice still in the masks and an off an on [A], as the
 * library's request queue does (libspu.c). */
static u32 seq_off, seq_on, seq_rvb;
static void seq_key_off(u32 mask) { seq_off |= mask; seq_on &= ~mask; }
static void seq_key_on(u32 mask, int reverb) {
    seq_on |= mask;
    seq_off &= ~mask;
    seq_rvb = reverb ? seq_rvb | mask : seq_rvb & ~mask;
}
/* S20: the EON write is whole registers, EON_lo then EON_hi [A: R1 logs value changes only, and only EON_lo changes], after the
 * key on, in a tick that keys a voice [A: whether a tick with no key on stores EON again is not visible in R1; no value differs]. */
static void seq_key_flush(void) {
    u32 o = seq_off, n = seq_on, eon;
    seq_off = seq_on = 0;
    pc_snd_spu_write_keys(o, n);    /* the library's flush calls SpuSetKey: its key shadow follows (S19) */
    if (n == 0) return;
    eon = (pc_spu_reverb_get().on_mask & ~n) | (seq_rvb & n);
    pc_spu_reverb_reg_write(PC_SPU_REG_EON_LO, (u16)eon);
    pc_spu_reverb_reg_write(PC_SPU_REG_EON_HI, (u16)(eon >> 16));
}
static void off(int v) {
    seq_key_off(1u << v);
    notes[v].active = 0;             /* the voice keeps its release tail: pick() leaves it alone until its envelope ends */
    notes[v].off_tick = sound_tick;
}
static void silence(int a, int s) {
    int v;
    for (v = 0; v < PC_SPU_VOICES; v++)
        if (notes[v].active && notes[v].access == a && notes[v].sequence == s) off(v);
}
/* D9 rule K (docs/sound-d9-alloc.md): a sequence that stops (_SsSndPlay_8007013c, func_80070114, SsSeqClose / SsSepClose) or reaches
 * its end keys off every voice the score has keyed on since it was opened, sounding or not, and the mask is kept after the key off
 * [M: Redux fixtures nm0 0xF, A5 0x1FFF, A2-A4 0x7FFF at the end and again at the close; the capture's SpuSetKey(0, 0x7FFF) after
 * the game's stop at -84, at frame 0 (+1, the stopped menu music had keyed all 15 voices) and at the end (+440)]. A stop from the game reaches the SPU at the next tick, as
 * SsUtKeyOffV does (libspu.c, pc_snd_spu_key_off), and cancels the score's key ons still queued; the end, found inside a tick, joins
 * that tick's note offs, written at the next tick's start (S18).
 * [A] a loop rewind and a pause key off only the sequence's own notes (silence), and a rewind keeps the mask. [A] every fixture
 * plays one score: the mask also keys off a voice another score or SsUtKeyOnV has taken since, while that voice's note stays active
 * for its new owner. */
static int in_tick;  /* pc_snd_seq_in_tick: set while seq_tick dispatches */
static void release_all(int a, int s) {
    int v;
    Track *t = track(a, s);
    u32 mask = t ? t->keyed : 0;
    for (v = 0; v < PC_SPU_VOICES; v++)
        if (notes[v].active && notes[v].access == a && notes[v].sequence == s) {
            mask |= 1u << v;
            notes[v].active = 0;
            notes[v].off_tick = sound_tick;
        }
    if (in_tick) seq_key_off(mask);
    else {
        seq_on &= ~mask;            /* [A] one set of request masks, as in pc_snd_seq_util_on */
        pc_snd_spu_key_off(mask);
    }
}
static void note_off(int a, int s, int ch, int key) {
    int v;
    for (v = 0; v < PC_SPU_VOICES; v++)
        if (notes[v].active && notes[v].access == a && notes[v].sequence == s && notes[v].channel == ch && notes[v].note == key) off(v);
}
/* D9 S11 voice allocation, inside [0, limit) only (limit = SsSetReservedVoice, 15 in the game: the 0x7fff maintenance partition,
 * voices 15..23 belong to the game's own SpuSetKeyOnWithAttr sounds) [M]. A voice is free when its envelope has ended: phase off,
 * or a release at level 0 (psx-spx "SPU Volume and ADSR Generator": the release runs down to zero) [P]. Rules, in order
 * (rule A, docs/sound-d9-alloc.md):
 *  1. the lowest free voice, never one a sequence holds or SsUtKeyOnV keyed [M: the 81 music key ons of the scripted capture never
 *     land on a keyed voice nor skip a never-used one; 10 of them pass over a lower voice released earlier, whose tail had not ended;
 *     S19, R2 r2_hold: 15 notes in one tick pass over voice 0, keyed by SsUtKeyOnV, for voices 1..14];
 *  2. [M: Redux fixtures A1-A5, replay groups] else steal the voice with the lowest current envelope level, held or releasing
 *     alike (a just-keyed voice still in its attack goes before older sustained ones, and a releasing voice at a high level is
 *     passed over), then the one keyed on first, then the lowest. A voice SsUtKeyOnV keyed is a candidate too [M: r2_hold, the 15th
 *     note takes it (keyed 5 vblanks before), and that note is the score's from then on];
 *  3. voices keyed on in this same tick are the last resort: only with no other candidate [M: A4a, the 16th note of one tick takes
 *     voice 0; the jingle replay, 13 of 15 groups if these voices compete in rule 2, 14 of 15 with this rule]; among them the same
 *     order. "Keyed on first" counts key ons, not ticks [M: S19, R2 r2_over: of 17 notes in one tick on 15 voices, the 16th takes
 *     voice 0 and the 17th voice 1, the voice keyed first after voice 0's new note].
 * A held voice whose tone priority (VAB tone byte +0) is above the new note's is never taken, an equal one may be, and a lower
 * priority goes first; with no candidate the new note is dropped [M: S19, R2 r2_prio_a/b/c (priorities 10 and 0 on 15 voices): a
 * priority-10 note takes the oldest priority-0 voice over older priority-10 ones, a priority-0 note takes a priority-0 voice, and a
 * priority-0 note facing 15 priority-10 voices is dropped, its release too]. */
static int voice_free(int v) {
    PcSpuVoiceState st = pc_spu_voice_state(v);
    return st.phase == PC_SPU_PHASE_OFF || (st.phase == PC_SPU_PHASE_RELEASE && st.envx == 0);
}
/* key on a came before key on b, across the 32-bit wrap */
static int older(u32 a, u32 b) {
    return (s32)(a - b) < 0;
}
static int pick(int limit, int priority) {
    u32 busy = pc_snd_spu_pending();   /* [A] a voice with a library key on/off still queued is not the sequencer's */
    int v, same_tick, best = -1;
    u16 best_env = 0;
    for (v = 0; v < limit; v++)
        if (!notes[v].active && !((busy | held) >> v & 1u) && voice_free(v)) return v;
    for (same_tick = 0; same_tick < 2 && best < 0; same_tick++)   /* rule 2 over the older voices, then rule 3 */
        for (v = 0; v < limit; v++) {
            int keyed = notes[v].active || (held >> v & 1u);
            u16 env;
            if ((busy >> v & 1u) || (keyed && notes[v].tone.priority > priority) ||
                (keyed && notes[v].on_tick == sound_tick) != same_tick) continue;
            env = pc_spu_voice_state(v).envx;
            if (best < 0 || notes[v].tone.priority < notes[best].tone.priority ||
                (notes[v].tone.priority == notes[best].tone.priority &&
                 (env < best_env || (env == best_env && older(notes[v].serial, notes[best].serial))))) {
                best = v;
                best_env = env;
            }
        }
    return best;
}
static void note_on(int a, int s, int ch, int key, int velocity) {
    Track *t = track(a, s);
    PcSndTone tone;
    int i, v, address, limit = clamp(pc_snd_reserved_voices(), PC_SPU_VOICES);
    /* [A] all matching tones layer, each on its own voice while another candidate exists; with none, rule 3 of pick() can take the
     * note's own earlier tone [?] */
    for (i = 0; i < 16; i++) {
        if (!pc_snd_bank_tone(accesses[a].bank, t->channel[ch].program, i, &tone) || key < tone.low || key > tone.high) continue;
        address = SsUtGetVagAddr(accesses[a].bank, tone.vag);
        if (address < 0) continue;
        v = pick(limit, tone.priority);
        if (v < 0) continue;            /* [A] a later layered tone of higher priority may still steal */
        held &= ~(1u << v);             /* a voice SsUtKeyOnV keyed is the score's now (r2_hold) */
        util_set &= ~(1u << v);
        notes[v] = (Note){.active=1, .access=a, .sequence=s, .channel=ch, .note=key, .velocity=velocity, .on_tick=sound_tick,
            .off_tick=sound_tick, .serial=++key_serial, .tone=tone,
            .params={.set=PC_SPU_SET_ALL, .start=address, .repeat=address, .adsr1=tone.adsr1, .adsr2=tone.adsr2}};
        parameters(&notes[v], 0);
        if (pc_spu_voice_set(v, &notes[v].params)) { notes[v].active = 0; continue; }
        seq_key_on(1u << v, (tone.mode & 4) != 0);   /* [P] the tone's mode byte, written after the key on (seq_key_flush) [M] */
        t->keyed |= 1u << v;
    }
}
/* D9 S11 SsUtKeyOnV / SsUtKeyOffV (libsnd.c). The voice leaves any sequence that held it (that sequence's later key off no longer
 * touches it). D9 S19 [M] (R2 r2_hold): it is not held against the scores: pick() passes over it while a free voice is left (rule 1)
 * and may take it like any keyed voice after that (rules 2/3, with the tone's priority and the call as its key on). Its registers
 * and its key on are written at the next tick [M] (r2_pair: the registers at the tick even when SsUtKeyOffV dropped the key on in
 * the same frame; two calls in one frame write the second's registers and one key on). The gain is linear [M] (r2_ks/r2_pair:
 * 16383 * vol / 127 * tone / 127 * bank / 127, as written; no square, unlike a score's note).
 * SsUtKeyOffV on any voice, held or a sequence's, ends the sequence's ownership too: pick() then treats it as releasing (rules 1/2). */
int pc_snd_seq_util_on(int v, const PcSndTone *tone, u32 address, int key, int fine, int voll, int volr) {
    PcSpuVoice p = {.set=PC_SPU_SET_ALL, .start=address, .repeat=address, .adsr1=tone->adsr1, .adsr2=tone->adsr2};
    double pitch = table_pitch(key, tone, fine);
    double gain = 16383.0 * tone->volume / 127 * tone->program_volume / 127 * tone->bank_volume / 127;

    if (v < 0 || v >= PC_SPU_VOICES || address >= PC_SPU_RAM_SIZE) return -1;
    p.pitch = pitch >= PC_SPU_PITCH_MAX ? PC_SPU_PITCH_MAX : (u16)(pitch + 0.5);
    /* through int64_t: with the three volume bytes at 255 the gain is about 132618, past u16, and a double out of the target's
     * range converts with undefined behaviour; the register takes the low 16 bits, as parameters() does */
    p.vol_l = (u16)(int64_t)(gain * clamp(voll, 127) / 127 + 0.5);
    p.vol_r = (u16)(int64_t)(gain * clamp(volr, 127) / 127 + 0.5);
    util_regs[v] = p;
    util_set |= 1u << v;
    util_rvb = (tone->mode & 4) != 0 ? util_rvb | 1u << v : util_rvb & ~(1u << v);   /* as note_on */
    notes[v] = (Note){.on_tick=sound_tick, .off_tick=sound_tick, .serial=++key_serial, .tone=*tone};
    held |= 1u << v;
    seq_off &= ~(1u << v);          /* [A] one set of request masks: the library's key on cancels the score's queued key of the voice */
    seq_on &= ~(1u << v);
    pc_snd_spu_key_on(1u << v);
    return v;
}
void pc_snd_seq_util_off(int v) {
    if (v < 0 || v >= PC_SPU_VOICES) return;
    held &= ~(1u << v);
    seq_on &= ~(1u << v);           /* [A] as above: the key off (queued by libsnd.c) cancels the score's queued key on */
    notes[v].active = 0;            /* also a voice a sequence holds: that sequence no longer owns it, and its tail frees it */
    notes[v].off_tick = sound_tick;
}
static void update(int a, int s, int ch) {
    int v;
    for (v = 0; v < PC_SPU_VOICES; v++) {
        if (notes[v].active && notes[v].access == a && notes[v].sequence == s && (ch < 0 || notes[v].channel == ch)) {
            PcSpuVoice p;
            parameters(&notes[v], 1);
            p = notes[v].params;
            p.set = PC_SPU_SET_VOL | PC_SPU_SET_PITCH;
            pc_spu_voice_set(v, &p);
        }
    }
}
static int next(Track *t) {
    if (!event(&t->reader, &t->next)) { t->state = 0; return 0; }
    t->wait = (uint64_t)t->next.delta * t->tempo * SOUND_HZ;
    return 1;
}
static int rewind_track(Track *t) {
    int i;
    t->reader = (Reader){t->start, t->end, 0};
    t->tempo = t->initial_tempo;
    t->loop_valid = 0;
    for (i = 0; i < 16; i++) t->channel[i] = (Channel){.volume=127, .pan=64, .expression=127, .bend=8192};
    return next(t);
}
static void dispatch(int a, int s) {
    Track *t = track(a, s);
    Event e = t->next;
    int ch = e.status & 15;
    Channel *c = &t->channel[ch];
    t->events++;
    if (observer) observer(a, s, sound_tick, e.status, e.a, e.b);
    if (eot(&e)) {
        if (t->repeats == 0 || t->repeats > 1) {
            if (t->repeats > 1) t->repeats--;
            silence(a, s);
            rewind_track(t);
        } else { release_all(a, s); t->state = 0; }
        return;
    }
    if (e.status == 255) {
        if (e.a == 0x51) t->tempo = e.tempo;
    } else switch (e.status >> 4) {
    case 8: note_off(a, s, ch, e.a); break;
    case 9: if (e.b) note_on(a, s, ch, e.a, e.b); else note_off(a, s, ch, e.a); break;
    case 12: c->program = e.a; break;
    case 14: c->bend = e.a + e.b * 128; update(a, s, ch); break;
    case 11:
        switch (e.a) {
        case 7: c->volume = e.b; update(a, s, ch); break;
        case 10: c->pan = e.b; update(a, s, ch); break;
        case 11: c->expression = e.b; update(a, s, ch); break;
        case 99:
            c->nrpn = e.b;
            if (e.b == 20) { t->loop = t->reader; t->loop_valid = 1; t->loop_left = 0; }
            if (e.b == 30 && t->loop_valid && t->loop_left) {
                if (t->loop_left != 127) t->loop_left--;
                t->reader = t->loop;
                t->rewinds++;
            }
            break;
        case 6: if (c->nrpn == 20 && t->loop_valid) { t->loop_left = e.b; t->loop = t->reader; } break;
        }
        break;
    }
    if (!next(t)) release_all(a, s);   /* mutated live RAM is checked again at every event */
}
/* Consume all events due in the given time budget; leftover sub-delta time crosses tempo changes exactly.
 * A play starts zero-delta events on the first hook (tick 1), not inside the API call [A]; the hooks count from the first tick after
 * the play [M: R1, the game-over jingle's first note (8.57 hooks) keyed on at the 10th tick after SsSepPlay, dispatched at the 9th].
 * At 65,536 dispatches, drop this tick's remaining time, including for unvisited tracks. Cursors
 * survive; the next hook starts past the capped track. Every live track is visited within at most
 * ACCESS_MAX * TRACK_MAX hooks, even if every visited track exhausts the cap. */
/* SsUtKeyOnV's registers (and EON bit), written before the queued keys (S19) */
static void util_flush(void) {
    int v;
    for (v = 0; v < PC_SPU_VOICES; v++)
        if (util_set >> v & 1u) {
            (void)pc_spu_voice_set(v, &util_regs[v]);
            pc_spu_reverb_voice(v, (util_rvb >> v & 1u) != 0);
        }
    util_set = 0;
}
static void seq_tick(void) {
    int i, events = 0;
    util_flush();
    pc_snd_spu_flush(); /* the key offs SsUtKeyOffV queued since the last tick reach the SPU first (libspu.c) [M] */
    seq_key_flush();    /* then the previous tick's own note keys (S18) [M] */
    sound_tick++;
    for (i = 0; i < ACCESS_MAX * TRACK_MAX; i++) {
        int slot = (tick_start + i) % (ACCESS_MAX * TRACK_MAX);
        int a = slot / TRACK_MAX, s = slot % TRACK_MAX;
        if (accesses[a].open && s < accesses[a].count) {
            Track *t = &accesses[a].track[s];
            uint64_t budget = (uint64_t)t->resolution * 1000000;
            while (t->state == 1 && t->wait <= budget) {
                budget -= t->wait;
                dispatch(a, s);
                if (++events == EVENT_BUDGET) {
                    tick_start = (slot + 1) % (ACCESS_MAX * TRACK_MAX);
                    return;
                }
            }
            if (t->state == 1 && t->wait > budget) t->wait -= budget;
        }
    }
}
void pc_snd_seq_tick(void) {
    in_tick = 1;
    seq_tick();
    in_tick = 0;
}
void pc_snd_seq_flush(void) {
    in_tick = 1;
    seq_key_flush();
    in_tick = 0;
}
u32 pc_snd_seq_now(void) { return sound_tick; }
int pc_snd_seq_in_tick(void) { return in_tick; }
/* [A] S2 will measure: mode 0 pauses and keys off, mode 1 resumes a paused cursor or restarts otherwise;
 * stop rewinds, close frees the access. Repeats count total plays (0 infinite). EOS is zero while paused/stopped. */
static void play(int a, int s, int mode, int repeats) {
    Track *t = track(a, s);
    if (!t) return;
    if (mode == 0) { if (t->state == 1) { t->state = 2; silence(a, s); } }
    else if (mode == 1) {
        if (t->state != 2) {
            silence(a, s);
            t->repeats = repeats < 0 ? 1 : repeats;
            t->events = t->rewinds = 0;
            if (!rewind_track(t)) return;
        }
        t->state = 1;
    }
}
void SsSeqPlay(s16 a, s8 mode, s16 repeats) {
    pc_snd_note(PC_SND_SsSeqPlay, a, mode, repeats);
    play(a, 0, mode, repeats);
}
void SsSepPlay(s16 a, s16 s, s8 mode, s16 repeats) {
    pc_snd_note4(PC_SND_SsSepPlay, a, s, mode, repeats);
    play(a, s, mode, repeats);
}
static void stop(int a, int s) {
    Track *t = track(a, s);
    if (t) { release_all(a, s); t->state = 0; }
}
void func_80070114(s32 a) {
    int s;
    pc_snd_note(PC_SND_func_80070114, a, 0, 0);
    if (pc_snd_seq_open(a)) for (s = 0; s < accesses[a].count; s++) stop(a, s);
}
void _SsSndPlay_8007013c(s32 a, s32 s) {
    pc_snd_note(PC_SND__SsSndPlay_8007013c, a, s, 0);
    stop(a, s);
}
static void close_access(int a) {
    int s;
    if (!pc_snd_seq_open(a)) return;
    for (s = 0; s < accesses[a].count; s++) stop(a, s);
    accesses[a].open = 0;
}
void SsSeqClose(s16 a) { pc_snd_note(PC_SND_SsSeqClose, a, 0, 0); close_access(a); }
void SsSepClose(s16 a) { pc_snd_note(PC_SND_SsSepClose, a, 0, 0); close_access(a); }
s16 SsIsEos(s16 a, s16 s) {
    pc_snd_note(PC_SND_SsIsEos, a, s, 0);
    return pc_snd_seq_playing(a, s);
}
/* The sequence's own volume per side, a factor of the gain (parameters) [M] (S19, R2 r2_svol: 127/100/64/0/1 per side, a held note
 * follows at the next tick). [M] a value above 127 is 127, -1 too (r2_svol: 200 and 0xFFFFFFFF): the original compares unsigned.
 * Native writes the held notes at the call, the original at its next tick. */
static int seq_volume(s16 x) { return (u16)x > 127 ? 127 : x; }
static void volume(int a, int s, s16 left, s16 right) {
    Track *t = track(a, s);
    if (t) { t->left = seq_volume(left); t->right = seq_volume(right); update(a, s, -1); }
}
void func_80070634(s16 a, s16 left, s16 right) {
    pc_snd_note(PC_SND_func_80070634, a, left, right);
    volume(a, 0, left, right);
}
void func_80070694(s16 a, s16 s, s16 left, s16 right) {
    pc_snd_note4(PC_SND_func_80070694, a, s, left, right);
    volume(a, s, left, right);
}
void pc_snd_seq_reset(void) {
    int v;
    for (v = 0; v < PC_SPU_VOICES; v++) if (notes[v].active) off(v);
    seq_on = 0;         /* a reset writes its key offs at once and drops the key ons not yet written */
    seq_key_flush();
    seq_rvb = 0;
    memset(accesses, 0, sizeof(accesses));
    memset(notes, 0, sizeof(notes));
    access_limit = track_limit = 0;
    tick_start = 0;
    sound_tick = 0;
    held = 0;
    key_serial = 0;
    util_set = util_rvb = 0;
    observer = NULL;
}
void pc_snd_seq_limits(int a, int s) { access_limit = clamp(a, ACCESS_MAX); track_limit = clamp(s, TRACK_MAX); }
s32 pc_snd_seq_table_max(void) { return access_limit; }
int pc_snd_seq_open(s32 a) { return a >= 0 && a < ACCESS_MAX && accesses[a].open; }
int pc_snd_seq_playing(s32 a, s32 s) { Track *t = track(a, s); return t && t->state == 1; }
u32 pc_snd_seq_event_count(int a, int s) { Track *t = track(a, s); return t ? t->events : 0; }
u32 pc_snd_seq_rewind_count(int a, int s) { Track *t = track(a, s); return t ? t->rewinds : 0; }
int pc_snd_seq_voice(int v, PcSpuVoice *p) {
    if (v < 0 || v >= PC_SPU_VOICES || !notes[v].active) return 0;
    *p = notes[v].params;
    return 1;
}
void pc_snd_seq_observe(PcSndSeqObserver fn) { observer = fn; }
