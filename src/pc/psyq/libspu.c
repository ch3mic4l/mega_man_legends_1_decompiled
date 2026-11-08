/* Psy-Q LIBSPU at the API boundary (docs/pc-port.md, "libsnd/libspu stubs"; D9 S8): the four calls the game makes straight to the
 * SPU library, driving the software SPU through src/pc/spu/spu.h only. Sources as in libsnd.c: [M] what the original returned or
 * wrote in PCSX-Redux (tools/pc/redux_libsnd.py, docs/sound-d9-study.md), [R] the game's own code at the call site, [A] an
 * assumption (each names the S2 fixture that settles it, docs/sound-d9-plan.md). Every call is still recorded (src/pc/runtime/snd.h).
 *
 * The library keeps a 24-bit key shadow (bit n = voice n keyed on by the library and not keyed off by it since): SpuGetKeyStatus
 * answers from it, not from the voice's envelope. [M] The recorded runs read ENVX 0 at all 88 status calls while the status was 1 on
 * 83 of them (docs/sound-d9-study.md, "Results that control gameplay"; build/pc/d9-envelope-snapshot): the library's answer follows
 * its own key state. The shadow reproduces the 4 plain recorded values (0, 0, 0, 1). */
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

/* [M] SsUtKeyOffV: the library's request and its SPU write are apart. The status (the shadow) is cleared at the call; the key off
 * reached the SPU on the next maintenance pair, about 553,000 cycles (~0.016 s) later (docs/sound-d9-study.md, "Keep the library
 * request separate from its SPU write"). Here it is queued and written at the start of the next pc_snd_seq_tick. */
void pc_snd_spu_key_off(u32 mask) {
    mask &= VOICE_MASK;
    key_shadow &= ~mask;
    pending_off |= mask;
    pending_on &= ~mask;    /* [A] an off after an on in one tick: the voice never starts (S2 fixture: SsUtKeyOnV, SsUtKeyOffV, one frame) */
}

/* D9 S11, SsUtKeyOnV: the status rises at the call, as SsUtKeyOffV's drops at its call [A: by symmetry with the [M] key off; S2
 * fixture: SsUtKeyOnV, then SpuGetKeyStatus in one frame], and the key on is queued with the key offs. [A] A key on in the same tick
 * cancels the queued off of that voice, as SpuSetKey(1) and SpuSetKeyOnWithAttr do. */
void pc_snd_spu_key_on(u32 mask) {
    mask &= VOICE_MASK;
    key_shadow |= mask;
    pending_on |= mask;
    pending_off &= ~mask;
}

/* The queued key offs reach the SPU, then the queued key ons [A: the masks are disjoint (each request cancels the other), so the order
 * only matters for the KOFF/KON writes themselves; psx-spx "Key On": a key on starts the voice from its start address]. */
void pc_snd_spu_flush(void) {
    if (pending_off != 0) {
        pc_spu_key_off(pending_off);
        pending_off = 0;
    }
    if (pending_on != 0) {
        pc_spu_key_on(pending_on);
        pending_on = 0;
    }
}

u32 pc_snd_spu_pending(void) {
    return pending_off | pending_on;
}

u32 pc_snd_spu_key_shadow(void) {
    return key_shadow;
}

/* [R] void and ignored: func_80019DE0 builds a two-word record on its stack (mask 1, value 0) and hands it over. [R] it stays a
 * stored no-op: the record's one field is not a register the software SPU has (the game passes nothing a voice or the mix reads). */
void SpuSetEnv(void *env) {
    (void)env;
    pc_snd_note(PC_SND_SpuSetEnv, 0, 0, 0);
}

/* [R] the game's one caller is func_8001B314: SpuSetKey(0, 0xFF8000), the direct-effect voices 15..23 off. on_off 1 keys the mask
 * on, 0 keys it off (SPU_ON / SPU_OFF), both written at once (psx-spx KON/KOFF). [A] any other on_off is ignored, as neither key
 * register is named by it (S2 fixture: SpuSetKey(2, m) and a status read). The shadow follows. [A] A key on drops the key off of
 * the same voices that SsUtKeyOffV queued and the SPU has not seen yet, as SpuSetKeyOnWithAttr does (S2 fixture: SsUtKeyOffV, then
 * SpuSetKey(1), in one frame). */
void SpuSetKey(s32 on_off, u32 voice_bit) {
    u32 mask = voice_bit & VOICE_MASK;

    pc_snd_note(PC_SND_SpuSetKey, on_off, (s32)voice_bit, 0);
    if (on_off == 1) {
        pc_spu_key_on(mask);
        key_shadow |= mask;
        pending_off &= ~mask;
        pending_on &= ~mask;    /* written now: the queued SsUtKeyOnV of these voices is done */
    } else if (on_off == 0) {
        pc_spu_key_off(mask);
        key_shadow &= ~mask;
        pending_off &= ~mask;
        pending_on &= ~mask;    /* [A] an immediate off also drops a queued SsUtKeyOnV (S2 fixture: SsUtKeyOnV, SpuSetKey(0)) */
    }
}

/* [R] func_8001A744 fills the record (voice mask, field mask 0x60093, volumes, pitch, address, ADSR) and calls this to start a
 * sound. For each voice of attr->voice, the fields the mask names are written as raw registers (psx-spx "SPU Voice Registers"):
 * [R] the volumes as the game computes them (0..3FFFh: bit 15 clear = a direct volume), the pitch, the start address (the record
 * has no loop address field), ADSR1/ADSR2. Then the voices are keyed on together [R] ("KeyOnWithAttr"; psx-spx "Key On"). [A] A
 * mask naming one volume (or one ADSR word) alone keeps the other at the value the library last wrote (S2 fixture: the record with
 * mask 0x1). [A] The bit of each field: include/psyq/libspu.h. A voice the SPU refuses (an address of 512 KiB or more) is still
 * keyed on [A], as the key register is written separately (S2 fixture: an address past sound RAM). [A] A key off of the voice that
 * SsUtKeyOffV queued and the SPU has not seen yet is dropped, so the new sound is not cut (S2 fixture: SsUtKeyOffV, then this, in one
 * frame). */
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

/* [R] func_8001A834 compares the result with 1 (keyed on): a keyed-on voice is only taken over by a command of at least its priority.
 * [M] 1 for a voice the library keyed on and has not keyed off, 0 otherwise (never keyed, SpuSetKey(0), SsUtKeyOffV): the shadow,
 * not the envelope (the header). [A] 3, the value the library returned once in the recorded runs, is never produced: the study
 * gives it no meaning ("do not assign status 3 a meaning from those field names alone"); S2 fixtures (a) a short non-looping sample
 * keyed on and read after its end, (b) key on, key off, read during the release. [A] A mask of several voices answers for its lowest
 * voice; an empty mask gives 0 (S2 fixture: a two-bit mask with one voice on). */
s32 SpuGetKeyStatus(s32 voice_bit) {
    u32 mask = (u32)voice_bit & VOICE_MASK;

    pc_snd_note(PC_SND_SpuGetKeyStatus, voice_bit, 0, 0);
    if (mask == 0) {
        return 0;
    }
    mask &= ~mask + 1u; /* the lowest voice */
    return (key_shadow & mask) != 0 ? 1 : 0;
}
