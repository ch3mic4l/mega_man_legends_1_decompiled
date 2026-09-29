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
 * Both forms start with an assembler comment `# mml-include-asm NAME`: tools/progress.py runs the real
 * preprocessor and finds still-spliced functions by that marker (comments do not change the object). */

#if !defined(M2CTX) && !defined(PERMUTER)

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
#define INCLUDE_RODATA(FOLDER, NAME) \
    __asm__( \
        ".section .rodata\n" \
        "    .include \"" FOLDER "/" #NAME ".s\"\n" \
        ".section .text" \
    )
#endif

__asm__(".include \"macro.inc\"\n");

#else

#ifndef INCLUDE_ASM
#define INCLUDE_ASM(FOLDER, NAME)
#endif
#ifndef INCLUDE_RODATA
#define INCLUDE_RODATA(FOLDER, NAME)
#endif

#endif /* !defined(M2CTX) && !defined(PERMUTER) */

#endif /* INCLUDE_ASM_H */
