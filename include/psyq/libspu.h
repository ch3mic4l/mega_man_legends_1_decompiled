#ifndef PSYQ_LIBSPU_H
#define PSYQ_LIBSPU_H

#include "common.h"

/* Psy-Q LIBSPU: the SPU's own calls (voice keys, the environment). Written for this project from observed usage (docs/legal.md);
 * only what the C code calls is declared, with the types the call sites use. SpuSetEnv is declared in psyq/libsnd.h with the other
 * calls func_80019DE0 makes. Not included by game C: src/main/game_80017618.c declares SpuSetKeyOnWithAttr itself, with its own record
 * type, so the prototype here takes the record by its first two words only. */

/* The first two words of the public SpuVoiceAttr record: the voice bit mask and the mask of valid fields (psx-spx names no such
 * record; the layout is the game's own use, src/main/game_80017618.c: voice at +0, mask at +4). */
typedef struct {
    u32 voice;
    u32 mask;
} SpuVoiceAttrHead;

/* on_off: SPU_OFF 0, SPU_ON 1 (public constants); voice_bit: a mask over the 24 voices */
void SpuSetKey(s32 on_off, u32 voice_bit);
/* keyed on (1) or off (0, 2 and 3 are the reset states) per the library's own shadow of the last key writes */
s32 SpuGetKeyStatus(s32 voice_bit);
void SpuSetKeyOnWithAttr(const SpuVoiceAttrHead *attr);

#endif /* PSYQ_LIBSPU_H */
