/* Psy-Q LIBSPU at the API boundary (docs/pc-port/libsnd-libspu-stubs.md, "libsnd/libspu stubs"; D9 S8): the four calls the game makes straight to the
 * SPU library, driving the software SPU through src/pc/spu/spu.h only. Sources as in libsnd.c: [M] what the original returned or
 * wrote in PCSX-Redux (tools/pc/redux_libsnd.py, docs/sound-d9-study.md), [R] the game's own code at the call site, [A] an
 * assumption (each names the S2 fixture that settles it, docs/sound-d9-plan.md). Every call is still recorded (src/pc/runtime/snd.h).
 *
 * The library keeps a 24-bit key shadow (bit n = voice n's last key register write was a key on): SpuGetKeyStatus answers from it
 * and the voice's envelope (ENVX), D9 S19 [M] (R2 r2_ks, docs/sound-d9-study.md, "R2 fixture observations"). The shadow follows
 * the writes, not the requests: libsnd's queued SsUtKeyOnV/SsUtKeyOffV change it when the next tick writes them. */
#include "psyq/libspu.h"
#include "psyq/libsnd.h"

#include "snd.h"
#include "spu.h"

#define VOICE_MASK ((1u << PC_SPU_VOICES) - 1u)

static u32 key_shadow;      /* bit n: voice n keyed on by the library and not keyed off since */
static u32 pending_off;     /* SsUtKeyOffV requests not yet written to the SPU (pc_snd_spu_flush) */
static u32 pending_on;      /* SsUtKeyOnV requests not yet written to the SPU (pc_snd_spu_flush; D9 S11) */
static u16 vol_shadow[PC_SPU_VOICES][2];    /* the last volume registers the library wrote, per voice */
static u16 adsr_shadow[PC_SPU_VOICES][2];   /* the last ADSR1/ADSR2 the library wrote, per voice */

void pc_snd_spu_reset(void) {
    int v;

    key_shadow = 0;
    pending_off = 0;
    pending_on = 0;
    for (v = 0; v < PC_SPU_VOICES; v++) {
        vol_shadow[v][0] = vol_shadow[v][1] = 0;
        adsr_shadow[v][0] = adsr_shadow[v][1] = 0;
    }
}

/* [M] SsUtKeyOffV: the library's request and its SPU write are apart. The key off reached the SPU on the next maintenance pair, about
 * 553,000 cycles (~0.016 s) later (docs/sound-d9-study.md, "Keep the library request separate from its SPU write"); here it is queued
 * and written at the start of the next pc_snd_seq_tick. [M] (S19, R2 r2_ks) the status keeps its value until that write: 1 in the
 * same frame as the call, 2 (the release) after it. [M] (R2 r2_pair) an off after an on of the same voice in one tick drops the on:
 * the voice never starts, and the off is still written. */
void pc_snd_spu_key_off(u32 mask) {
    mask &= VOICE_MASK;
    pending_off |= mask;
    pending_on &= ~mask;
}

/* D9 S11, SsUtKeyOnV: the key on is queued with the key offs [M] (S19, R2 r2_ks/r2_pair: written at the next tick; the status is 0
 * in the frame of the call, 1 after the write). [M] (R2 r2_pair) a key on in the same tick cancels the queued off of that voice:
 * only the on is written. */
void pc_snd_spu_key_on(u32 mask) {
    mask &= VOICE_MASK;
    pending_on |= mask;
    pending_off &= ~mask;
}

/* The key registers as the library's key flush writes them (SpuSetKey(0, off), then SpuSetKey(1, on): R1); the shadow follows. */
void pc_snd_spu_write_keys(u32 off, u32 on) {
    off &= VOICE_MASK;
    on &= VOICE_MASK;
    if (off != 0) {
        pc_spu_key_off(off);
        key_shadow &= ~off;
    }
    if (on != 0) {
        pc_spu_key_on(on);
        key_shadow |= on;
    }
}

/* The queued key offs reach the SPU, then the queued key ons [M: the masks are disjoint (each request cancels the other)]. */
void pc_snd_spu_flush(void) {
    u32 off = pending_off, on = pending_on;

    pending_off = pending_on = 0;
    pc_snd_spu_write_keys(off, on);
}

u32 pc_snd_spu_pending(void) {
    return pending_off | pending_on;
}

u32 pc_snd_spu_key_shadow(void) {
    return key_shadow;
}

/* [R] void and ignored: Sound_init builds a two-word record on its stack (mask 1, value 0) and hands it over. [R] it stays a
 * stored no-op: the record's one field is not a register the software SPU has (the game passes nothing a voice or the mix reads). */
void SpuSetEnv(void *env) {
    (void)env;
    pc_snd_note(PC_SND_SpuSetEnv, 0, 0, 0);
}

/* [R] the game's one caller is Sound_key_off_voices_15_to_23: SpuSetKey(0, 0xFF8000), the direct-effect voices 15..23 off. on_off 1 keys the mask
 * on, 0 keys it off (SPU_ON / SPU_OFF), both written at once (psx-spx KON/KOFF) [M] (S19, R2 r2_ks: the key write in the frame of the
 * call, the status 3 (on, ENVX 0) or 2 (off, releasing) at once). [M] (R2 r2_ks) any other on_off is ignored: SpuSetKey(2, m) wrote
 * no key and left the status 1. The shadow follows. [M] (R2 r2_pair) libsnd's queue is not touched: a SsUtKeyOnV queued before
 * SpuSetKey(0) in one frame is still written at the next tick (the voice starts again), and a SsUtKeyOffV queued before SpuSetKey(1)
 * still keys the voice off there. */
void SpuSetKey(s32 on_off, u32 voice_bit) {
    pc_snd_note(PC_SND_SpuSetKey, on_off, (s32)voice_bit, 0);
    if (on_off == 1) {
        pc_snd_spu_write_keys(0, voice_bit);
    } else if (on_off == 0) {
        pc_snd_spu_write_keys(voice_bit, 0);
    }
}

/* [R] Sound_voice_start fills the record (voice mask, field mask 0x60093, volumes, pitch, address, ADSR) and calls this to start a
 * sound. For each voice of attr->voice, the fields the mask names are written as raw registers (psx-spx "SPU Voice Registers"):
 * [R] the volumes as the game computes them (0..3FFFh: bit 15 clear = a direct volume), the pitch, the start address (the record
 * has no loop address field), ADSR1/ADSR2. Then the voices are keyed on together [R] ("KeyOnWithAttr"; psx-spx "Key On"). [A] A
 * mask naming one volume (or one ADSR word) alone keeps the other at the value the library last wrote (S2 fixture: the record with
 * mask 0x1). [A] The bit of each field: include/psyq/libspu.h. A voice the SPU refuses (an address of 512 KiB or more) is still
 * keyed on [A], as the key register is written separately (S2 fixture: an address past sound RAM). [A] A key off of the voice that
 * SsUtKeyOffV queued and the SPU has not seen yet is dropped, so the new sound is not cut (S2 fixture: SsUtKeyOffV, then this, in one
 * frame). R2 measured the same pair with SpuSetKey(1) (r2_pair): there the queued off is still written (SpuSetKey above), which
 * argues that this call leaves libsnd's queue alone too; kept until a fixture calls this one (not an S19 item). */
void SpuSetKeyOnWithAttr(const SpuVoiceAttrRecord *attr) {
    u32 voices = attr->voice & VOICE_MASK;
    u32 m = attr->mask;
    int v;

    pc_snd_note(PC_SND_SpuSetKeyOnWithAttr, (s32)attr->voice, (s32)attr->mask, 0);
    for (v = 0; v < PC_SPU_VOICES; v++) {
        PcSpuVoice p = {0};

        if ((voices & (1u << v)) == 0) {
            continue;
        }
        if (m & SPU_ATTR_VOL_L) {
            vol_shadow[v][0] = (u16)attr->left;
        }
        if (m & SPU_ATTR_VOL_R) {
            vol_shadow[v][1] = (u16)attr->right;
        }
        if (m & (SPU_ATTR_VOL_L | SPU_ATTR_VOL_R)) {
            p.set |= PC_SPU_SET_VOL;
            p.vol_l = vol_shadow[v][0];
            p.vol_r = vol_shadow[v][1];
        }
        if (m & SPU_ATTR_PITCH) {
            p.set |= PC_SPU_SET_PITCH;
            p.pitch = attr->pitch;
        }
        if (m & SPU_ATTR_ADDR) {
            p.set |= PC_SPU_SET_START;
            p.start = attr->addr;
        }
        if (m & SPU_ATTR_ADSR1) {
            adsr_shadow[v][0] = attr->adsr1;
        }
        if (m & SPU_ATTR_ADSR2) {
            adsr_shadow[v][1] = attr->adsr2;
        }
        if (m & (SPU_ATTR_ADSR1 | SPU_ATTR_ADSR2)) {
            p.set |= PC_SPU_SET_ADSR;
            p.adsr1 = adsr_shadow[v][0];
            p.adsr2 = adsr_shadow[v][1];
        }
        if (p.set != 0) {
            (void)pc_spu_voice_set(v, &p);
        }
    }
    if (voices != 0) {
        pc_spu_key_on(voices);
        key_shadow |= voices;
        pending_off &= ~voices;
        pending_on &= ~voices;
    }
}

/* [R] Sound_voice_can_start compares the result with 1 (keyed on): a keyed-on voice is only taken over by a command of at least its priority.
 * D9 S19 [M] (R2 r2_ks: 17 status reads beside the voice's ENVX): the lowest voice of the mask answers, from its key (the shadow)
 * and its envelope: keyed on with ENVX above 0 -> 1 (SPU_ON), keyed on with ENVX 0 -> 3 (the frame of the key on, or an envelope
 * decayed to 0 with the key held), keyed off with ENVX above 0 -> 2 (the release), keyed off with ENVX 0 -> 0; an empty mask -> -1.
 * This replaces the S8 reading that the status follows the shadow alone: the ENVX the recorded game runs read beside their status
 * calls came from a register file that did not hold the live envelope (docs/sound-d9-study.md). */
s32 SpuGetKeyStatus(s32 voice_bit) {
    u32 mask = (u32)voice_bit & VOICE_MASK;
    int v, env;

    pc_snd_note(PC_SND_SpuGetKeyStatus, voice_bit, 0, 0);
    if (mask == 0) {
        return -1;
    }
    for (v = 0; (mask >> v & 1u) == 0; v++) {
    }
    env = pc_spu_voice_state(v).envx != 0;
    if (key_shadow >> v & 1u) {
        return env ? 1 : 3;
    }
    return env ? 2 : 0;
}
