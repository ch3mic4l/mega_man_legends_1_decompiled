#ifndef PC_FINALIZER_H
#define PC_FINALIZER_H

/* One function a deliberate abort runs first (docs/pc-card.md, "Memory card", "T4: host side"). exit() runs the atexit functions; abort() runs
 * nothing, and the closure's stubs (missing.c) end the run with an abort on purpose: the card host layer registers its final write-back and its
 * notices here, and the stubs call pc_runtime_finalize() before the stop line. Normal control flow only (never from a signal handler).
 *
 * Signal finalizers (docs/pc-port/clock-and-pad.md, "Sound output (D9 S7)"): up to PC_SIGNAL_FINALIZERS functions that are async-signal-safe (system
 * calls such as pwrite on a saved descriptor, values from lock-free atomics; no stdio, no malloc, no lock). pc_runtime_signal_finalize()
 * runs them, in the order they were added; it is itself async-signal-safe and may run more than once. Callers: the card host's
 * termination handler, just before it re-raises the signal (card_host.c, die_of: SIGINT, SIGTERM, SIGHUP); ps1_fatal, just before its
 * abort(); and pc_runtime_finalize, after the finalizer above. A plain abort() or assert elsewhere, SIGKILL, a crash signal (SIGSEGV, ...)
 * and power loss run none of them. */
#define PC_SIGNAL_FINALIZERS 4

void pc_runtime_set_finalizer(void (*fn)(void));
void pc_runtime_finalize(void);

/* 0 = added (or already there), -1 = the table is full. Any thread, normal control flow. */
int pc_runtime_add_signal_finalizer(void (*fn)(void));
void pc_runtime_signal_finalize(void);

#endif /* PC_FINALIZER_H */
