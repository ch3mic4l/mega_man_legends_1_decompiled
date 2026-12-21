/* One input edge per window pass. The normal command and draw tables still
 * own all script effects, including voice cancellation and wait cleanup. */
#include "mojislot.h"
#include "pc_hooks.h"

static int enabled;

void pc_mash_text_enable(int on) {
    enabled = on;
}

static int mash_enabled(void) {
    return enabled;
}

static int mash_pressed(const MojiSlot *slot) {
    return (slot->pad.h.hBA & 0xf000) != 0;
}

PcMashPass pc_mash_begin(void *window) {
    MojiSlot *slot = window;
    const PcMashPass normal = {~0u, 0};
    if (!mash_enabled() || (slot->flags & 0x08000000) || !mash_pressed(slot))
        return normal;

    unsigned op = *PS1_P(u8, slot->w6C);
    if (op >= 0x84) {
        if (!(slot->flags & 0x01000000) || slot->cnt <= 0)
            return normal;
        switch (op) {
        case 0x84: case 0x87: case 0x8b: case 0x9d: case 0x9f: case 0xa4:
            slot->cnt = 0;
            break;
        default:
            return normal;
        }
    }
    if (slot->flags & 0x40000)
        slot->pad.h.hB8 |= 0x1000;
    return op < 0x84 ? (PcMashPass){1024, 1} : (PcMashPass){1, 0};
}

/* A wait gets one dispatch even when it returns "continue". A full screen
 * fits fewer than 27 x 21 cells. Allow room for inline commands too, and
 * count jumps against the limit so a broken script cannot spin here. */
int pc_mash_step(PcMashPass *pass, void *window) {
    MojiSlot *slot = window;
    if (pass->remaining == ~0u)
        return 0;
    if (!pass->remaining || (slot->flags & 0x08000000) || !(slot->flags >> 31))
        return 1;
    --pass->remaining;
    if (pass->printing) {
        /* A choice reached in this pass must not see the finishing press. */
        slot->pad.h.hBA &= ~0xf000;
        slot->pad.h.hB8 &= ~0xf000;
        if (*PS1_P(u8, slot->w6C) < 0x84)
            slot->cnt = 1;
    }
    return 0;
}
