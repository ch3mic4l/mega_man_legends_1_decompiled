#ifndef ENTRYALIAS_H
#define ENTRYALIAS_H

/* PS1_ENTRY_ALIAS(name, owner, offset, size, pc): a dual entry ([M42], docs/lane-rules-promotion.md; docs/dualentry-survey.md).
 * The original enters code at a second address that another C function's bytes hold; the line goes after the C functions it names.
 *
 *   name    the second entry's symbol (the split's name for that address); it needs a prototype before the line
 *   owner   the C function whose bytes hold the entry's first word
 *   offset  bytes from the owner's start to the entry (a multiple of 4, inside the owner)
 *   size    the entry symbol's size in bytes (the split's)
 *   pc      what the entry is in the PC build: STOP or FORWARD(target)
 *
 * PS1 build: no code. `name` becomes a function symbol of its own size at owner + offset, so every `jal` and table word that names it
 * resolves to the original address. The assembler comment `# mml-entry-alias ...` is the marker the tools read (tools/dualentry.py,
 * tools/progress.py); comments do not change the object. tools/dualentry.py (run by `make check`) checks the bounds on the built ELF.
 *
 * PC build (the entry is a native function, with no address in it):
 *   STOP             the entry is a stale tail that runs on another function's frame, so it must never run natively: the function
 *                    stops through the stale-tail hook (pc_hooks.h, pc_hook_stale_tail_entry: the report names "<unit>:<name>"),
 *                    whatever its arguments.
 *   FORWARD(target)  the bytes before `target` do nothing (a `nop` prefix), so entering there is calling `target` with the same
 *                    arguments: the entry is `target`'s code under a second name.
 * Both are written as GNU aliases because the entry's signature is known only from its prototype: STOP names a function that takes
 * nothing and never returns (any caller's arguments are ignored), FORWARD names `target` itself (same type, checked by the compiler).
 *
 * Written with a `;` after it, like INCLUDE_ASM. Expands to nothing under M2CTX and PERMUTER, like INCLUDE_ASM (include_asm.h). */

#define PS1_ENTRY_ALIAS_STR_(x) #x
#define PS1_ENTRY_ALIAS_STR(x) PS1_ENTRY_ALIAS_STR_(x)

#if defined(M2CTX) || defined(PERMUTER)

#define PS1_ENTRY_ALIAS(name, owner, offset, size, pc)

#elif defined(VERSION_PC)

#include "version.h"

/* `pc` selects the arm: PS1_ENTRY_ALIAS_PC_STOP or PS1_ENTRY_ALIAS_PC_FORWARD(target), each a (macro, argument) pair */
#define PS1_ENTRY_ALIAS_PC_STOP PS1_ENTRY_ALIAS_STOP_, ~
#define PS1_ENTRY_ALIAS_PC_FORWARD(target) PS1_ENTRY_ALIAS_FORWARD_, target
#define PS1_ENTRY_ALIAS_APPLY2(arm, arg, name) arm(name, arg)
#define PS1_ENTRY_ALIAS_APPLY(...) PS1_ENTRY_ALIAS_APPLY2(__VA_ARGS__)

#if defined(__APPLE__)
/* Mach-O has no __attribute__((alias)); the integrated assembler's .set makes the global symbol an alias of the target's symbol (the C
 * names carry a leading underscore). It is a true alias in the object: same address, no trampoline bytes. */
#define PS1_ENTRY_ALIAS_MACHO_SET_(name, target) \
    __asm__( \
        ".globl _" #name "\n" \
        ".set _" #name ", _" #target "\n" \
    )

/* the stop takes no arguments and never returns, so aliasing it under the entry's own prototype is safe */
#define PS1_ENTRY_ALIAS_STOP_(name, unused) \
    static __attribute__((used)) void name##__entry_stop(void) { PC_HOOK(stale_tail_entry, __FILE__, #name); } \
    PS1_ENTRY_ALIAS_MACHO_SET_(name, name##__entry_stop); \
    extern __typeof__(name) name

#define PS1_ENTRY_ALIAS_FORWARD_(name, target) \
    _Static_assert(__builtin_types_compatible_p(__typeof__(&name), __typeof__(&target)), \
                   "PS1_ENTRY_ALIAS FORWARD: target and entry have different types"); \
    PS1_ENTRY_ALIAS_MACHO_SET_(name, target)
#else
/* the stop takes no arguments and never returns, so aliasing it under the entry's own prototype is safe; the alias-type warning is
 * silenced for that one declaration */
#define PS1_ENTRY_ALIAS_STOP_(name, unused) \
    static __attribute__((used)) void name##__entry_stop(void) { PC_HOOK(stale_tail_entry, __FILE__, #name); } \
    _Pragma("GCC diagnostic push") \
    _Pragma("GCC diagnostic ignored \"-Wattribute-alias\"") \
    __typeof__(name) name __attribute__((alias(PS1_ENTRY_ALIAS_STR(name##__entry_stop)))); \
    _Pragma("GCC diagnostic pop") \
    extern __typeof__(name) name

#define PS1_ENTRY_ALIAS_FORWARD_(name, target) \
    __typeof__(target) name __attribute__((alias(PS1_ENTRY_ALIAS_STR(target))))
#endif

#define PS1_ENTRY_ALIAS(name, owner, offset, size, pc) PS1_ENTRY_ALIAS_APPLY(PS1_ENTRY_ALIAS_PC_##pc, name)

#else

/* `pc` is dropped but still named in the marker, so the tools read one line for both builds; the marker's words are one string
 * literal ("mml-entry-alias NAME OWNER OFFSET SIZE PC"), so a tool finds it whole in the preprocessed text */
#define PS1_ENTRY_ALIAS(name, owner, offset, size, pc) \
    __asm__( \
        "    # " PS1_ENTRY_ALIAS_STR_(mml-entry-alias name owner offset size pc) "\n" \
        "    .globl " #name "\n" \
        "    .type " #name ", @function\n" \
        "    .set " #name ", " #owner " + " #offset "\n" \
        "    .size " #name ", " #size "\n" \
    )

#endif

#endif /* ENTRYALIAS_H */
