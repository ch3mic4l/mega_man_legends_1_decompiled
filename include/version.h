#ifndef VERSION_H
#define VERSION_H

/* Exactly one build target is selected on the compiler command line: configure.py passes -DVERSION_US for
 * the PS1 build; the native port (M6) will pass -DVERSION_PC. */
#if defined(VERSION_US) && defined(VERSION_PC)
#error "VERSION_US and VERSION_PC are both defined"
#elif !defined(VERSION_US) && !defined(VERSION_PC)
#error "define exactly one of VERSION_US or VERSION_PC"
#endif

/* PC_HOOK(name) marks a spot where the native port diverges from the PS1 code. It expands to nothing on the
 * PS1 build (so it changes no code there); the PC build turns it into a call of pc_hook_<name>(), declared in
 * pc_hooks.h and defined in src/pc/runtime/hooks.c. Arguments after the name (PC_HOOK(idle, cond)) are passed on; on the PS1 build they are
 * not evaluated either. */
#ifdef VERSION_US
#define PC_HOOK(...)
#else
#include "pc_hooks.h"
#define PC_HOOK(name, ...) pc_hook_##name(__VA_ARGS__)
#endif

/* PS1_OR_PC(ps1, pc) is an expression or statement that differs between the builds: `ps1` on the PS1 build, `pc` on the PC build (the other is
 * dropped by the preprocessor). It marks a call whose original form cannot be written in typed C: the PS1 build keeps the original's instruction
 * stream, the PC build the well-defined one (Sound_call_cmd, include/actorhelpers.h). */
#ifdef VERSION_US
#define PS1_OR_PC(ps1, pc) ps1
#else
#define PS1_OR_PC(ps1, pc) pc
#endif

#endif /* VERSION_H */
