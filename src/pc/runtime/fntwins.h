#ifndef PC_FNTWINS_H
#define PC_FNTWINS_H

#include "ps1ptr.h"
#include "r4.h"

/* The typed twins of Scene_idle_handler (src/pc/runtime/fntwins.c); pc_main installs them with pc_r4_install_twins. */

/* the kind of a twin is its own type (PS1_FN_KIND_OF), so a twin of the wrong type cannot be registered for another kind; a type that has no
 * kind in PS1_FN_KIND_LIST (kind 0: PS1_FN would never select it) is a compile error, the negative array size. tools/tablecheck.py reads
 * the entries of this initializer from the preprocessed text and checks the twin's type against the same list. */
#ifdef PS1_NO_GENERIC
#define PS1_FN_TWIN_KIND(twin) 0u
#else
#define PS1_FN_TWIN_KIND(twin) (PS1_FN_KIND_OF(&twin) + 0u * sizeof(char[PS1_FN_KIND_OF(&twin) ? 1 : -1]))
#endif
#define PS1_FN_TWIN(fn, twin) {(void (*)(void))(fn), PS1_FN_TWIN_KIND(twin), (void (*)(void))(twin)}

extern const Ps1FnTwin pc_fn_twins[];
extern const u32 pc_fn_twins_count;

#endif
