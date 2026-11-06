/* SPU reverb (docs/pc-port.md, "Software SPU (D9)"): a stub until step S14. It stores the settings the libspu HLE programs,
 * the reverb mode, the reverb output volume (psx-spx "SPU Reverb Registers": EVOLL/EVOLR, signed 16-bit) and the reverb-on
 * mask (EON, bit n = voice n), and reads them back. It has no audible effect: pc_spu_render adds nothing for reverb, and no
 * reverb work area in sound RAM is read or written. S14 implements psx-spx "SPU Reverb Formula" behind the same calls. */
#include "spu.h"

#include <string.h>

static PcSpuReverb reverb;

void pc_spu_reverb_reset(void) {
    memset(&reverb, 0, sizeof(reverb));
}

void pc_spu_reverb_set(const PcSpuReverb *p) {
    if (p != NULL) {
        reverb = *p;
        reverb.on_mask &= (1u << PC_SPU_VOICES) - 1;
    }
}

PcSpuReverb pc_spu_reverb_get(void) {
    return reverb;
}
