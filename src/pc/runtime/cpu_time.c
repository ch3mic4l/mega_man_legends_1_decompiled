/* The CPU-time model of `pc_game --cd-timing cpu` (cpu_time.h; docs/pc-port.md, "Timing"). */
#include "cpu_time.h"

#include "clock.h"

static int enabled;
static u32 carry;   /* tenths of a cycle charged and not yet a whole tick */

void pc_cpu_time_enable(int on) {
    enabled = on != 0;
    carry = 0;
}

int pc_cpu_time_enabled(void) {
    return enabled;
}

void pc_cpu_time_charge(u32 decicycles) {
    if (!enabled) {
        return;
    }
    carry += decicycles;
    while (carry >= PC_CPU_TICK_DECICYCLES) {
        carry -= PC_CPU_TICK_DECICYCLES;
        pc_clock_advance(1);
    }
}
