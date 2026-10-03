#ifndef PC_SND_H
#define PC_SND_H

#include "common.h"

/* What the sound-library stubs keep and the tests and the contract check see (src/pc/psyq/libsnd.c, libspu.c; docs/pc-port.md,
 * "libsnd/libspu stubs"). Game code goes through include/psyq/libsnd.h and libspu.h only. */

/* the 24 library calls the stubs answer, in the order of the study's list (.team/m7-design-r1-report.md C.4 and the closure report) */
#define PC_SND_FUNCTIONS(X) \
    X(SsInit) X(SsSetTableSize) X(SsSetTickMode) X(SsSetSerialAttr) X(SsSetSerialVol) X(SpuSetEnv) X(SsStart) X(SsSetMVol) \
    X(SsSetStereo) X(SsSetReservedVoice) X(SsUtSetReverbType) X(SsUtReverbOn) X(SpuSetKey) X(SsUtKeyOffV) X(func_80070974) \
    X(SsVabOpenHeadSticky) X(SsVabTransBodyPartly) X(SsVabTransCompleted) X(SpuGetKeyStatus) X(SpuSetKeyOnWithAttr) \
    X(SsUtGetVagAddr) X(SsVabClose) X(SsSetRVol) X(SsUtSetReverbDepth)

typedef enum {
#define PC_SND_ENUM(name) PC_SND_##name,
    PC_SND_FUNCTIONS(PC_SND_ENUM)
#undef PC_SND_ENUM
    PC_SND_COUNT
} PcSndFn;

/* One call's record: how often the stub was called since the last reset and the scalar arguments of the latest call (a pointer
 * argument is not recorded; unused slots are 0). */
typedef struct {
    u32 calls;
    s32 arg[3];
} PcSndRecord;

const PcSndRecord *pc_snd_record(PcSndFn fn);
const char *pc_snd_name(PcSndFn fn);
/* the call count of a stub, by the name the game uses; -1 for a name that is not one of the 24 */
s32 pc_snd_find(const char *name);

/* the recording, shared by libsnd.c and libspu.c */
void pc_snd_note(PcSndFn fn, s32 a, s32 b, s32 c);

/* back to the state of a fresh program: nothing recorded, no bank open, no voice reserved */
void pc_snd_reset(void);

/* the voices SsSetReservedVoice last set */
s32 pc_snd_reserved_voices(void);

/* the open banks' transfer state, for the tests: 1 while bank `id` is open, with the bytes the transfer still expects */
int pc_snd_vab_open(s32 id);
u32 pc_snd_vab_remaining(s32 id);

#endif /* PC_SND_H */
