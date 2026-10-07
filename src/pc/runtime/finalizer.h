#ifndef PC_FINALIZER_H
#define PC_FINALIZER_H

/* One function a deliberate abort runs first (docs/pc-port.md, "Memory card", "T4: host side"). exit() runs the atexit functions; abort() runs
 * nothing, and the closure's stubs (missing.c) end the run with an abort on purpose: the card host layer registers its final write-back and its
 * notices here, and the stubs call pc_runtime_finalize() before the stop line. Normal control flow only (never from a signal handler). */
void pc_runtime_set_finalizer(void (*fn)(void));
void pc_runtime_finalize(void);

#endif /* PC_FINALIZER_H */
