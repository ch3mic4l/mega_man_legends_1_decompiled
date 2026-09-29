#ifndef INCLUDE_ASM_H
#define INCLUDE_ASM_H

/* Splices a function (or its rodata) that splat disassembled into the object the C compiler emits.
 * The .s files come from `splat split` and are never committed (asm/ is gitignored, docs/legal.md).
 * asm segments start with `.include "macro.inc"` themselves; C files get it from the __asm__ below.
 * The assembler therefore runs with -Iinclude.
 *
 * Units compiled with a non-zero -G (main) need maspsx's `__maspsx_include_asm_hack` wrapper
 * instead (tools/maspsx/README.md); add it here when that unit joins the build. */

#if !defined(M2CTX) && !defined(PERMUTER)

#ifndef INCLUDE_ASM
#define INCLUDE_ASM(FOLDER, NAME) \
    __asm__( \
        ".section .text\n" \
        "    .set noat\n" \
        "    .set noreorder\n" \
        "    .include \"" FOLDER "/" #NAME ".s\"\n" \
        "    .set reorder\n" \
        "    .set at\n" \
    )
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
