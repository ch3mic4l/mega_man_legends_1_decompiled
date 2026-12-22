/* One input edge per window pass. The normal command and draw tables still
 * own all script effects, including voice cancellation and wait cleanup. */
#include "mojislot.h"
#include "pc_hooks.h"

static int enabled;
enum { FACE = 0xf000, DIRECTION = 0xf0, PAUSE_PASSES = 15 };
static unsigned quiet_needed;

void pc_mash_text_enable(int on) {
    enabled = on;
    quiet_needed = 0;
}

static int mash_enabled(void) {
    return enabled;
}

/* One pad drives all five windows. Count once, even if the game has
 * blanked a window's pad or the next prompt opens in another slot. */
void pc_hook_mash_input(unsigned held, unsigned edge) {
    if (!mash_enabled() || !quiet_needed)
        return;
    if (edge & DIRECTION)
        quiet_needed = 0;
    else if ((held | edge) & FACE)
        quiet_needed = PAUSE_PASSES;
    else
        --quiet_needed;
}

static int printing(unsigned op) {
    if (op < 0x84)
        return 1;
    switch (op) {
    case 0x86: case 0xaf: /* line breaks */
    case 0x89: case 0x8a: case 0x8e: /* colour, speed and sound */
    case 0x9a: case 0x9b: /* scenario flags */
    case 0xa1: case 0xa2: /* glyph sound control */
    case 0xc8: case 0xd2: /* zenny */
        return 1;
    default:
        return 0;
    }
}

PcMashPass pc_mash_begin(void *window) {
    MojiSlot *slot = window;
    const PcMashPass normal = {~0u, 0};
    if (!mash_enabled() || (slot->flags & 0x08000000) || !(slot->pad.h.hBA & FACE))
        return normal;

    unsigned op = *PS1_P(u8, slot->w6C);
    int finish = printing(op);
    if (!finish) {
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
    quiet_needed = PAUSE_PASSES;
    if (slot->flags & 0x40000)
        slot->pad.h.hB8 |= 0x1000;
    return finish ? (PcMashPass){1024, 1} : (PcMashPass){1, 0};
}

/* A wait gets one dispatch even when it returns "continue". A full screen
 * fits fewer than 27 x 21 cells. Allow room for inline commands too, and
 * count jumps against the limit so a broken script cannot spin here. */
int pc_mash_step(PcMashPass *pass, void *window) {
    MojiSlot *slot = window;
    /* Command and draw cursors share this copy, including CE's pad word.
     * Keep held buttons for the normal 9F wait and voice handling. */
    if (quiet_needed)
        slot->pad.h.hBA &= ~FACE;
    if (pass->remaining == ~0u)
        return 0;
    if (!pass->remaining || (slot->flags & 0x08000000) || !(slot->flags >> 31))
        return 1;
    --pass->remaining;
    if (pass->printing) {
        /* A choice reached in this pass must not see the finishing press. */
        slot->pad.h.hB8 &= ~FACE;
        if (*PS1_P(u8, slot->w6C) < 0x84)
            slot->cnt = 1;
    }
    return 0;
}
