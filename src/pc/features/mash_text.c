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

/* Include parser skips (even when the draw handler formats a field),
 * text calls, returns and branches. Leave choice setup/answers, entries
 * and requests for other windows to the menu. Exclude branches that
 * set a timer (B5), change flags or lists (C7/CA/CF/D4), patch text
 * (CC/D1/E1/E7) or roll a random number (D5), plus other game actions,
 * window setup, effects and subcommands that can yield.
 * Only an already running text wait can be shortened separately below. */
static int printing(unsigned op) {
    if (op < 0x84)
        return 1;
    switch (op) {
    case 0x86: case 0xaf: /* line breaks */
    case 0x89: case 0x8a: case 0x8e: /* colour, speed and sound */
    case 0x90: case 0x91: case 0xc1: case 0xc9: case 0xd0: case 0xda: case 0xe0: /* call/return */
    case 0x9a: case 0x9b: case 0x9c: /* scenario flags */
    case 0xbf: case 0xc2: case 0xc3: case 0xeb: /* fixed, count, funds and fade branches */
    case 0xa0: case 0xae: case 0xb0: case 0xdb: case 0xed: /* position and shade */
    case 0xba: case 0xc0: case 0xc5: case 0xc6: case 0xcd: case 0xd3: /* inline fields */
    case 0xb6: case 0xd6: case 0xde: case 0xe3: case 0xe5: /* parser skips, drawn by the list */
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
    /* A list can restart its description every draw with a zero counter.
     * A page turn (87) also resets the text start but leaves five passes
     * of delay. A press during that delay belongs to the new page. */
    if (finish && slot->w6C == slot->w48 && slot->cnt == 0)
        return normal;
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
