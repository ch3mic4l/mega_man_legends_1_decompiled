#ifndef PSYQ_LIBSPU_H
#define PSYQ_LIBSPU_H

#include "common.h"
#include "ps1ptr.h"

/* Psy-Q LIBSPU: the SPU's own calls (voice keys, the environment). Written for this project from observed usage (docs/legal.md);
 * only what the C code calls is declared, with the types the call sites use. SpuSetEnv is declared in psyq/libsnd.h with the other
 * calls func_80019DE0 makes. Not included by game C: src/main/game_80017618.c declares SpuSetKeyOnWithAttr itself, with its own
 * record type (VoiceAttr), so widening this record changes no PS1 code. */

/* The 0x40-byte voice attribute record as the game fills it (src/main/game_80017618.c, Sound_voice_start; psx-spx names no such
 * record): the voice bit mask, the mask of valid fields, and the fields the game writes. The gaps hold fields the game never sets
 * and the PC HLE never reads. The mask bit of each field: SPU_ATTR_* below. */
typedef struct {
    u32 voice;          /* 0x00 bit n = voice n */
    u32 mask;           /* 0x04 SPU_ATTR_* bits: which fields are valid */
    s16 left;           /* 0x08 volume, 0..3FFFh in the game's use */
    s16 right;          /* 0x0A */
    u8 pad0C[0x8];
    u16 pitch;          /* 0x14 the pitch register (1000h = 44,100 Hz) */
    u8 pad16[0x6];
    u32 addr;           /* 0x1C the sample's SPU byte address */
    u8 pad20[0x1A];
    u16 adsr1;          /* 0x3A the ADSR registers, raw */
    u16 adsr2;          /* 0x3C */
    u8 pad3E[2];
} SpuVoiceAttrRecord;
PS1_LAYOUT(SpuVoiceAttrRecord, 0x40);

/* [R] The game's one mask is 0x60093 (Sound_voice_start): six bits for its six fields. [A] Which bit names which field is read from
 * the field order (the bits ascend with the offsets: 0 and 1 the two volumes, 4 the pitch, 7 the address, 17 and 18 the two
 * ADSR words); a fixture that sets one bit alone (docs/sound-d9-plan.md, S2) settles it. */
#define SPU_ATTR_VOL_L 0x00001u
#define SPU_ATTR_VOL_R 0x00002u
#define SPU_ATTR_PITCH 0x00010u
#define SPU_ATTR_ADDR 0x00080u
#define SPU_ATTR_ADSR1 0x20000u
#define SPU_ATTR_ADSR2 0x40000u

/* on_off: SPU_OFF 0, SPU_ON 1 (public constants); voice_bit: a mask over the 24 voices */
void SpuSetKey(s32 on_off, u32 voice_bit);
/* the mask's lowest voice: 1 keyed on (the key written) with ENVX above 0, 3 keyed on with ENVX 0, 2 keyed off with ENVX above 0,
 * 0 keyed off with ENVX 0; -1 for an empty mask (D9 S19, libspu.c) */
s32 SpuGetKeyStatus(s32 voice_bit);
void SpuSetKeyOnWithAttr(const SpuVoiceAttrRecord *attr);

#endif /* PSYQ_LIBSPU_H */
