/* Minimal mock of Redux's native `PCSX` FFI surface (bin/pcsx-redux/src/core/pcsxffi.lua's
 * `ffi.cdef` block), for tests/test_loader_lua_runtime.py. Implements only the entry points
 * tools/trace/loader.lua actually calls (addBreakpoint/enable/disable/remove, getCPUCycles,
 * getMemPtr, getRegisters, quit) as plain, free-standing functions -- LuaJIT's `ffi.load` resolves
 * the rest of pcsxffi.lua's declared functions lazily, per-call, so anything loader.lua never
 * invokes (screenshots, save states, ...) needs no implementation here at all.
 *
 * Plus a handful of test-only accessor functions (`mock_*`), declared via a second, separate
 * `ffi.cdef` block in the test's own driver script, not in pcsxffi.lua -- these let the test
 * observe registration/removal counts and poke registers/memory without going through Lua.
 */
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

typedef bool (*Invoker)(uint32_t address, unsigned width, const char *cause);

#define MAX_BP 64
#define MEM_SIZE 0x200000u  /* PSX RAM window; loader.lua masks vaddr & 0x1FFFFF */
#define REGS_WORDS 256      /* >= sizeof(psxRegisters)/4; GPR (34 words) lives at offset 0 */

typedef struct {
    int in_use;
    uint32_t address;
    unsigned width;
    int type;
    Invoker invoker;
    int enabled;
} MockBreakpoint;

static MockBreakpoint g_bp[MAX_BP];
static int g_bp_registered = 0;
static int g_bp_removed = 0;
static uint8_t g_mem[MEM_SIZE];
static uint32_t g_regs[REGS_WORDS];
static uint64_t g_cycles = 0;
static int g_quit_called = 0;
static int g_quit_code = 0;

/* --- pcsxffi.lua's own cdef surface, as actually exercised by loader.lua ------------------- */

uint64_t getCPUCycles(void) { return g_cycles; }
uint8_t *getMemPtr(void) { return g_mem; }
uint8_t *getParPtr(void) { return NULL; }
uint8_t *getRomPtr(void) { return NULL; }
uint8_t *getScratchPtr(void) { return NULL; }
void *getRegisters(void) { return g_regs; }
uint8_t **getReadLUT(void) { return NULL; }
uint8_t **getWriteLUT(void) { return NULL; }

void *addBreakpoint(uint32_t address, int type, unsigned width, const char *cause, Invoker invoker,
                     const char *label) {
    (void)cause;
    (void)label;
    for (int i = 0; i < MAX_BP; i++) {
        if (!g_bp[i].in_use) {
            g_bp[i].in_use = 1;
            g_bp[i].address = address;
            g_bp[i].width = width;
            g_bp[i].type = type;
            g_bp[i].invoker = invoker;
            g_bp[i].enabled = 1;
            g_bp_registered++;
            return &g_bp[i];
        }
    }
    return NULL;
}

void enableBreakpoint(void *bp) {
    if (bp) ((MockBreakpoint *)bp)->enabled = 1;
}

void disableBreakpoint(void *bp) {
    if (bp) ((MockBreakpoint *)bp)->enabled = 0;
}

bool breakpointEnabled(void *bp) { return bp ? ((MockBreakpoint *)bp)->enabled != 0 : false; }

void removeBreakpoint(void *bp) {
    if (!bp) return;
    MockBreakpoint *b = (MockBreakpoint *)bp;
    if (b->in_use) {
        b->in_use = 0;
        b->invoker = NULL;
        g_bp_removed++;
    }
}

void pauseEmulator(void) {}
void resumeEmulator(void) {}
void softResetEmulator(void) {}
void hardResetEmulator(void) {}
/* Redux's own `print`/`PCSX.log` (pcsxffi.lua) don't always append their own trailing newline --
 * this mock always does, so its output never runs onto the same physical line as a later
 * `HARNESS ...` marker line the test driver script writes straight to the same fd. */
void luaMessage(const char *msg, bool error) {
    FILE *out = error ? stderr : stdout;
    fputs(msg, out);
    fputc('\n', out);
}
void luaLog(const char *msg) {
    fputs(msg, stdout);
    fputc('\n', stdout);
}
void jumpToPC(uint32_t address) { (void)address; }
void jumpToMemory(uint32_t address, unsigned width) {
    (void)address;
    (void)width;
}
void invalidateCache(void) {}
void quit(int code) {
    g_quit_called = 1;
    g_quit_code = code;
}

/* --- test-only accessors (not part of pcsxffi.lua's cdef) ---------------------------------- */

int mock_bp_registered_count(void) { return g_bp_registered; }
int mock_bp_removed_count(void) { return g_bp_removed; }
int mock_quit_called(void) { return g_quit_called; }
int mock_quit_code(void) { return g_quit_code; }
void mock_set_cycles(uint64_t c) { g_cycles = c; }

/* Slot pointer for the breakpoint registered at `address` (0 if none), so a Lua driver can find
 * `MML_TRACE.handles[i]` by pointer equality against a known, documented breakpoint address
 * (e.g. VSYNC_TRAP_ADDR) rather than by fragile registration order. */
void *mock_bp_by_address(uint32_t address) {
    for (int i = 0; i < MAX_BP; i++) {
        if (g_bp[i].in_use && g_bp[i].address == address) return &g_bp[i];
    }
    return NULL;
}

void mock_set_gpr(int index, uint32_t value) {
    if (index >= 0 && index < 34) g_regs[index] = value;
}

uint32_t mock_get_gpr(int index) { return (index >= 0 && index < 34) ? g_regs[index] : 0; }

uint8_t *mock_mem_ptr(void) { return g_mem; }
