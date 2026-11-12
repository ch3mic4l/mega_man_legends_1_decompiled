/* Test-only stand-in for src/pc/runtime/clock.c in the standalone GPU programs (tests/test_pc_gpu.py, tests/test_pc_gpusoft.py,
 * tests/test_redux_vram.py). Those programs link the real cpu_time.c, which libgpu.c charges since m7-inphase6, but never enable the
 * CPU-time model, so pc_cpu_time_charge returns before it reaches the clock. The real clock.c would drag in the CD drive, pad and sound
 * clock; this stand-in aborts instead, so a program that does advance time fails the test rather than passing on a fake clock. */
#include "clock.h"

#include <stdio.h>
#include <stdlib.h>

void pc_clock_advance(u32 ticks) {
    fprintf(stderr, "pc_clock_off: pc_clock_advance(%u) in a program with the CPU-time model off\n", (unsigned)ticks);
    abort();
}
