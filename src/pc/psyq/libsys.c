/* The Psy-Q start-up, cache and memory-card set-up calls the PC build answers with a recorded contract and no behaviour
 * (docs/pc-port.md, "libgte set-up and libsys"). Each is a call whose effect on the PS1 is on the machine itself (the instruction
 * cache, the constructor list, the card driver's hardware), none of which the PC has, and whose result the game ignores. The sources
 * are the way the game calls them and what the calls did in PCSX-Redux (the M7 study, .team/m7-design-r1-report.md C.1-C.3; counts
 * and values only). The memory card itself (saves) is a later HLE of its own (PLAN M7): InitCARD and StartCARD become real there. */
#include "psyq/libapi.h"

/* [A] crt0 calls main's start-up hook once, and the game is assumed to have no static constructors, so the PC does nothing here.
 * Observed ([M], PCSX-Redux, the M7 study C.3): the call returned what v0 held on entry (the stack top), not a result. Evidence for
 * "nothing to run", none of it conclusive: the library body is 8 bytes (config/symbols.us.main.psyq.txt: size 0x8), which leaves no
 * room for a loop over a constructor list but would hold a tail call into one; and main.elf has no .ctors/.dtors section, but that
 * ELF is our reconstruction, so it says nothing about the original. Retired by M7 study task 3 (redux_kernel.py), which counts the
 * functions entered and the RAM stores made between __main's entry and its return in Redux (facts only). The C declaration is void;
 * the PC runtime does crt0's remaining work (EXE load, bss clear) before it calls main. */
void __main(void) {
}

/* [A] the original invalidates the instruction cache after code was written to RAM. The PC runs no loaded code (the game's C is
 * compiled in, the overlays' code is not run natively), so there is nothing to flush; the two game callers are loaders that flush
 * after a code copy. */
void FlushCache(void) {
}

/* [R] The three memory-card set-up calls, made once from the boot code (func_8006479C) after the game opened its events: the C
 * declarations are void and the call site ignores any result (src/main/game_80064060.c: `InitCARD(1); StartCARD(); _bu_init();`).
 * On the PS1 they initialise and start the BIOS card driver, which would later deliver the events the game opened; on the PC the
 * boot rung never reaches code that waits for one (the TestEvent callers are not entered before the memory-card screens), so a
 * call records nothing and delivers nothing. */
void InitCARD(s32 pad_enable) {
    (void)pad_enable;
}

void StartCARD(void) {
}

void _bu_init(void) {
}
