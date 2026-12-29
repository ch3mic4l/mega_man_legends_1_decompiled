#ifndef PC_SND_H
#define PC_SND_H

#include "common.h"

/* What the sound-library stubs keep and the tests and the contract check see (src/pc/psyq/libsnd.c, libspu.c; docs/pc-port/libsnd-libspu-stubs.md,
 * "libsnd/libspu stubs"). Game code goes through include/psyq/libsnd.h and libspu.h only. */

/* the library calls the stubs answer: the 24 of the first task in the order of the study's list (.team/m7-design-r1-report.md C.4 and the
 * closure report), then the ten of the sequence player and sound set-up (m7-sndsep), the SEQ twin (m7-mainbig4), and SsUtKeyOnV (D9 S11; no
 * game caller, Psy-Q API completeness) */
#define PC_SND_FUNCTIONS(X) \
    X(SsInit) X(SsSetTableSize) X(SsSetTickMode) X(SsSetSerialAttr) X(SsSetSerialVol) X(SpuSetEnv) X(SsStart) X(SsSetMVol) \
    X(SsSetStereo) X(SsSetReservedVoice) X(SsUtSetReverbType) X(SsUtReverbOn) X(SpuSetKey) X(SsUtKeyOffV) X(func_80070974) \
    X(SsVabOpenHeadSticky) X(SsVabTransBodyPartly) X(SsVabTransCompleted) X(SpuGetKeyStatus) X(SpuSetKeyOnWithAttr) \
    X(SsUtGetVagAddr) X(SsVabClose) X(SsSetRVol) X(SsUtSetReverbDepth) \
    X(SsSepOpen) X(SsSepPlay) X(SsSepClose) X(SsSeqClose) X(func_80070114) X(_SsSndPlay_8007013c) X(SsIsEos) X(SsSetMono) \
    X(func_80070634) X(func_80070694) X(SsSeqOpen) X(SsSeqPlay) \
    X(SsUtKeyOnV)

typedef enum {
#define PC_SND_ENUM(name) PC_SND_##name,
    PC_SND_FUNCTIONS(PC_SND_ENUM)
#undef PC_SND_ENUM
    PC_SND_COUNT
} PcSndFn;

/* One call's record: how often the stub was called since the last reset and the scalar arguments of the latest call (a pointer
 * argument is not recorded; unused slots are 0; four slots: SsSepPlay and func_80070694 take four). */
typedef struct {
    u32 calls;
    s32 arg[4];
} PcSndRecord;

const PcSndRecord *pc_snd_record(PcSndFn fn);
const char *pc_snd_name(PcSndFn fn);
/* the call count of a stub, by the name the game uses; -1 for a name that is not one of the stubs */
s32 pc_snd_find(const char *name);

/* the recording, shared by libsnd.c and libspu.c */
void pc_snd_note(PcSndFn fn, s32 a, s32 b, s32 c);
void pc_snd_note4(PcSndFn fn, s32 a, s32 b, s32 c, s32 d);
/* A trace hook (pc_game --trace-sound, D9 S13): observer(fn, a, b, c, d) runs at every recorded call, with the arguments as
 * recorded. NULL (the default) turns it off; pc_snd_reset leaves it set. */
typedef void (*PcSndCallObserver)(PcSndFn fn, s32 a, s32 b, s32 c, s32 d);
void pc_snd_observe_calls(PcSndCallObserver observer);

/* back to the state of a fresh program: nothing recorded, no bank open, no voice reserved, no sequence table */
void pc_snd_reset(void);

/* S6 calls once per nominal 60 Hz sound tick, after the game vsync callback. No SDL clock dependence. */
void pc_snd_seq_tick(void);
/* D9 S18: write the key ons/offs the last tick dispatched, as the next tick's start would (pc_snd_seq_in_tick reads 1 meanwhile);
 * for a caller that stops ticking a sequence, the census (sndtest.c) */
void pc_snd_seq_flush(void);
/* the sound ticks since pc_snd_seq_reset, and 1 while pc_snd_seq_tick runs (its queued key flush included), else 0 */
u32 pc_snd_seq_now(void);
int pc_snd_seq_in_tick(void);

/* the voices SsSetReservedVoice last set */
s32 pc_snd_reserved_voices(void);

/* the sequence tables as SsSetTableSize last set them (the number of access numbers) */
s32 pc_snd_seq_table_max(void);
/* the sequence access numbers: 1 while `acc` is open (SsSepOpen/SsSeqOpen returned it and no SsSepClose/SsSeqClose followed), and the sequence
 * `seq` (0..31) of it is playing */
int pc_snd_seq_open(s32 acc);
int pc_snd_seq_playing(s32 acc, s32 seq);

/* libspu.c's library state (D9 S8): the 24-bit key shadow SpuGetKeyStatus answers from, and the key offs SsUtKeyOffV queued.
 * reset clears both (pc_snd_reset calls it); key_off queues the SPU key off (the shadow changes when it is written, D9 S19); flush
 * writes the queued keys (pc_snd_seq_tick calls it first); key_shadow reads the shadow, for the tests. */
void pc_snd_spu_reset(void);
void pc_snd_spu_key_off(u32 mask);
void pc_snd_spu_flush(void);
/* D9 S11: SsUtKeyOnV's queued key on (written at the next flush; it and key_off cancel each other's queued request for a voice), and
 * the voices with a request still queued (the sequencer allocates none of them). */
void pc_snd_spu_key_on(u32 mask);
/* D9 S19: write the key registers (off, then on) and update the key shadow SpuGetKeyStatus reads, as the library's own key writes
 * do (pc_snd_spu_flush, SpuSetKey, the sequencer's key flush). */
void pc_snd_spu_write_keys(u32 off, u32 on);
u32 pc_snd_spu_pending(void);
u32 pc_snd_spu_key_shadow(void);

/* the open banks' transfer state, for the tests: 1 while bank `id` is open, with the bytes the transfer still expects */
int pc_snd_vab_open(s32 id);
u32 pc_snd_vab_remaining(s32 id);

#endif /* PC_SND_H */
