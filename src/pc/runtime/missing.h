#ifndef PC_MISSING_H
#define PC_MISSING_H

#include "common.h"

/* The stubs of the closure (tools/pc/closure.py, docs/pc-port.md, "Closure"). Every game function of main that is still asm, and every
 * Psy-Q library call the C makes without an HLE, has a generated stub `NAME` whose body is `return pc_missing_func(INDEX)` /
 * `return pc_missing_lib(INDEX)`: the program links and runs until the first one is entered.
 *
 * A game stub prints `pc_missing_func: <name> (0x<addr>, <bytes> bytes asm)`, the running thread and the native return addresses
 * (named when the R4 table knows them) and aborts. With MML_PC_MISSING=log it prints that one line the first time each function
 * is entered and returns 0 (a survey mode: the run climbs past the missing code; never use it in a check). A library stub
 * (`pc_missing_lib: <name> (0x<addr>)`) always aborts, in every mode: a library call returns something, and a made-up
 * value would hide the contract the HLE has to keep. Any other value of MML_PC_MISSING is a loud failure. */
/* Everything that takes part in an abort (the stubs, pc_missing_*, the backtrace code) is in the linker section `pc_missing`, so the
 * backtrace can skip its own frames: whether a stub tail-calls (-O2) or a sanitizer build keeps the call, the first frame it names is the
 * game function. */
#define PC_MISSING_SECTION __attribute__((section("pc_missing")))
/* The generated stubs are weak: a test program (src/pc/functest/) that defines a still-asm game function itself (a labelled stand-in, never the
 * production callee) takes the symbol, and the linker drops the stub; in `pc_game` nothing else defines it, so the stub is what is linked. */
#define PC_MISSING_STUB __attribute__((section("pc_missing"), weak))

typedef struct {
    const char *name;
    u32 addr;
    u32 size;     /* the original's bytes (0: not known) */
} PcMissing;

/* defined by the generated stubs.c */
extern const PcMissing pc_missing_funcs[];
extern const u32 pc_missing_func_count;
extern const PcMissing pc_missing_libs[];
extern const u32 pc_missing_lib_count;

unsigned long pc_missing_func(u32 index);
unsigned long pc_missing_lib(u32 index);       /* aborts; declared as returning so that a stub tail-calls it */

#endif /* PC_MISSING_H */
