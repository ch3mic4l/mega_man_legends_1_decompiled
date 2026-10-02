#ifndef INCLUDE_ASM_H
#define INCLUDE_ASM_H

/* Splices a function (or its rodata) that splat disassembled into the object the C compiler emits.
 * The .s files come from `splat split` and are never committed (asm/ is gitignored, docs/legal.md).
 * asm segments start with `.include "macro.inc"` themselves; C files get it from the __asm__ below.
 * The assembler therefore runs with -Iinclude.
 *
 * Units compiled with a non-zero -G (main) get MASPSX_INCLUDE_ASM_HACK from configure.py: cc1 then
 * emits every function after the data, so each __asm__ must live in a function whose name starts
 * with `__maspsx_include_asm_hack` and carry `# maspsx-keep`, or maspsx moves it (tools/maspsx/README.md,
 * "INCLUDE_ASM reordering workaround hack").
 *
 * Both forms of INCLUDE_ASM start with an assembler comment `# mml-include-asm NAME`: tools/progress.py runs
 * the real preprocessor and finds still-spliced functions by that marker (comments do not change the object).
 *
 * INCLUDE_RODATA(FOLDER, NAME) splices rodata splat could not move into one function (a table or string that
 * several functions, or only .data, reference: `<FOLDER>/NAME.s`). Only those few lines exist in a C file: a
 * function's own jump tables and strings travel inside its INCLUDE_ASM'd .s (`migrate_rodata_to_functions`).
 * In a -G unit it must sit in a hack wrapper too (marker `# mml-include-rodata NAME`, which progress.py
 * treats as no function): a top-level __asm__ is emitted before every function body, ahead of the function
 * rodata that source order puts before it. docs/rodata.md has the ordering rules.
 *
 * Both macros expand to nothing under M2CTX (m2c context), PERMUTER, and VERSION_PC (the native build: a function
 * still spliced from asm does not exist there, a jump table or string blob is the host compiler's own; docs/pc-port.md). */

#if !defined(M2CTX) && !defined(PERMUTER) && !defined(VERSION_PC)

#ifndef INCLUDE_ASM
#ifdef MASPSX_INCLUDE_ASM_HACK
#define INCLUDE_ASM(FOLDER, NAME) \
    void __maspsx_include_asm_hack_##NAME() { \
        __asm__( \
            ".text # maspsx-keep\n" \
            "    # mml-include-asm " #NAME " # maspsx-keep\n" \
            "    .align 2 # maspsx-keep\n" \
            "    .set noat # maspsx-keep\n" \
            "    .set noreorder # maspsx-keep\n" \
            "    .include \"" FOLDER "/" #NAME ".s\" # maspsx-keep\n" \
            "    .set reorder # maspsx-keep\n" \
            "    .set at # maspsx-keep\n" \
        ); \
    }
#else
#define INCLUDE_ASM(FOLDER, NAME) \
    __asm__( \
        ".section .text\n" \
        "    # mml-include-asm " #NAME "\n" \
        "    .set noat\n" \
        "    .set noreorder\n" \
        "    .include \"" FOLDER "/" #NAME ".s\"\n" \
        "    .set reorder\n" \
        "    .set at\n" \
    )
#endif
#endif

#ifndef INCLUDE_RODATA
#ifdef MASPSX_INCLUDE_ASM_HACK
#define INCLUDE_RODATA(FOLDER, NAME) \
    void __maspsx_include_asm_hack_##NAME() { \
        __asm__( \
            ".section .rodata # maspsx-keep\n" \
            "    # mml-include-rodata " #NAME " # maspsx-keep\n" \
            "    .include \"" FOLDER "/" #NAME ".s\" # maspsx-keep\n" \
            ".section .text # maspsx-keep\n" \
        ); \
    }
#else
#define INCLUDE_RODATA(FOLDER, NAME) \
    __asm__( \
        ".section .rodata\n" \
        "    .include \"" FOLDER "/" #NAME ".s\"\n" \
        ".section .text" \
    )
#endif
#endif

__asm__(".include \"macro.inc\"\n");

#else

#ifndef INCLUDE_ASM
#define INCLUDE_ASM(FOLDER, NAME)
#endif
#ifndef INCLUDE_RODATA
#define INCLUDE_RODATA(FOLDER, NAME)
#endif

#endif /* !defined(M2CTX) && !defined(PERMUTER) && !defined(VERSION_PC) */

#endif /* INCLUDE_ASM_H */
