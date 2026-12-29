#ifndef PC_SPU_ADSR_H
#define PC_SPU_ADSR_H

/* The ADSR envelope of one voice (adsr.c; docs/pc-port/software-spu-d9.md, "Software SPU (D9)"; D9 step S4). Internal to src/pc/spu/: voice.c
 * holds one per voice and drives it; the outside world sees the level (ENVX) and the phase through pc_spu_voice_state. */

#include "spu.h"

typedef struct PcSpuEnv {
    int phase;          /* PC_SPU_PHASE_* */
    s32 level;          /* the envelope level (ENVX), 0..7FFFh */
    u32 counter;        /* the envelope counter: the level steps when bit 15 sets */
} PcSpuEnv;
NATIVE_ONLY(PcSpuEnv);

/* Key on: attack from level zero (psx-spx KON "initializes ADSR Volume to zero"). */
void pc_spu_env_key_on(PcSpuEnv *e);

/* Key off: attack, decay or sustain goes to release from the current level; release and off are left as they are. */
void pc_spu_env_key_off(PcSpuEnv *e);

/* Flag code 1 (Loop End without Loop Repeat): "Force Release and set ADSR Level to Zero". */
void pc_spu_env_end_mute(PcSpuEnv *e);

/* One 44,100 Hz tick with the voice's ADSR1/ADSR2 words, then the phase change it reaches (attack at 7FFFh to decay, decay at
 * or below the sustain level to sustain, release at zero to off). Off does nothing. */
void pc_spu_env_tick(PcSpuEnv *e, u16 adsr1, u16 adsr2);

#endif
