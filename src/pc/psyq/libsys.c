/* The Psy-Q start-up, cache and memory-card set-up calls the PC build answers with a recorded contract and no behaviour
 * (docs/pc-port/libgte-set-up-and-libsys.md, "libgte set-up and libsys"). Each is a call whose effect on the PS1 is on the machine itself (the instruction
 * cache, the constructor list, the card driver's hardware), none of which the PC has, and whose result the game ignores. The sources
 * are the way the game calls them and what the calls did in PCSX-Redux (the M7 study, .team/m7-design-r1-report.md C.1-C.3; counts
 * and values only). The memory-card calls are src/pc/psyq/libcard.c. */
#include "psyq/libapi.h"

/* [M] crt0 calls main's start-up hook once; the game has no static constructors, so the PC does nothing here. Observed (PCSX-Redux,
 * the M7 study C.3): the call returned what v0 held on entry (the stack top), not a result. Measured by tools/pc/redux_kernel.py
 * (M7 study task 3, d6aefd2): between __main's entry and its return the original executes 2 instructions (pcs 0x80067ff8 and
 * 0x80067ffc), enters no function and stores nothing to RAM (a control window shows the probe sees a change); main.elf has no
 * ctor/dtor symbol and crt0 has no constructor loop. The C declaration is void; the PC runtime does crt0's remaining work (EXE
 * load, bss clear) before it calls main. */
void __main(void) {
}

/* [A] the original invalidates the instruction cache after code was written to RAM. The PC runs no loaded code (the game's C is
 * compiled in, the overlays' code is not run natively), so there is nothing to flush; the two game callers are loaders that flush
 * after a code copy. */
void FlushCache(void) {
}
