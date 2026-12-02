/* The CPU-time model of `pc_game --cd-timing cpu` (cpu_time.h; docs/pc-port.md, "Timing"). */
#include "cpu_time.h"

#include "clock.h"

static int enabled;
static u32 carry;   /* tenths of a cycle charged and not yet a whole tick */
static int setup_enabled;   /* the stage set-up charges (m7-cdcharge1; pc_game turns them on, m7-cdcharge5) */

void pc_cpu_time_enable(int on) {
    enabled = on != 0;
    carry = 0;
}

int pc_cpu_time_enabled(void) {
    return enabled;
}

void pc_cpu_setup_charge_enable(int on) {
    setup_enabled = on != 0;
}

int pc_cpu_setup_charge_enabled(void) {
    return setup_enabled;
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

/* One charge at a time, never a sum: a tick's pc_clock_advance may run a callback that charges too, and that charge adds to the carry. */
void pc_cpu_time_charge_n(u32 count, u32 decicycles) {
    while (count > 0) {
        pc_cpu_time_charge(decicycles);
        count--;
    }
}
