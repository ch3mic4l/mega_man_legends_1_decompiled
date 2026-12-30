/* Test of the coroutines, the kernel thread/event/critical-section HLE and its block in ps1ram (`make pc-test`, `make pc-san-test`;
 * docs/pc-port/kernel-and-events.md, "Kernel and events"; M7 task m7-coro). No SDL3, no game code, no game data. The facts are hand-coded from the M7
 * study (.team/m7-design-r1-report.md, A.1, A.5, B.1; measured once on the BIOS Redux loaded (probably SCPH-7001, not recorded)): the handle values 0xFF000000/1/2, ChangeTh
 * returning 1 on both sides, the TCB status word 0x40000404 the game's slot set-up writes at TCB+0x94 through the table at KUSEG 0x110,
 * the scheduler / task / helper interleaving, the restart pattern (CloseTh + OpenTh on the same slot), the memory card's 8 events;
 * no Redux log is read (`redux_kernel.py` is a later task). One game function runs here, the FUNCTIONAL `Thread_init_slots` (the slot
 * set-up), against the HLE's block: the program links `libgame.a` and `syms.ld` under --gc-sections (only what that function names is
 * kept), the thread slots and the routine table live in `ps1ram` at their PS1 addresses. Prints one summary line; exit 0 if every
 * check passed, 1 otherwise.
 *
 * The BIOS random generator (`psyq_rand`/`psyq_srand`, docs/pc-port/bios-random-generator.md, "BIOS random generator") is tested here too: hand-derived values (the
 * ANSI C sample generator is the same formula: seed 1 gives 16838, 5758, 10113, 17515, 31051, 5627), the start value measured on
 * the SCPH-7001 Redux loaded (`redux_rand.py` names it in its evidence; its first 8 results), the 15-bit range, reseeding, and the wrap of the 32-bit state. `--rand-replay IN OUT` (the PC side of
 * tools/pc/redux_rand.py, `make pc-rand`) plays a plan of `op arg` lines (0 rand, 1 srand, 2 no call) and writes one decimal result per line.
 *
 *     pc_threadtest [--rand-replay IN OUT] */
#ifdef _WIN32
#include "../win/child_test_win.h"
#endif
#include "psyq/libapi.h"

#include "coro.h"
#include "kernel.h"
#include "runtime.h"

#include <errno.h>
#include <fcntl.h>
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <sys/wait.h>
#endif
#include <unistd.h>

static int n_checks, n_failed;

#define CHECK(cond) check((cond) != 0, #cond, __LINE__)

static void check(int ok, const char *what, int line) {
    n_checks++;
    if (!ok) {
        n_failed++;
        fprintf(stderr, "threadtest.c:%d: FAILED: %s\n", line, what);
    }
}

/* ---- loud failures: the hook longjmps back (to a buffer set on the same stack); a fatal nobody expected ends the program ---- */

static jmp_buf fatal_jmp;
static char last_message[240];
static int expecting;

static void on_fatal(const char *message) {
    if (!expecting) {
        fprintf(stderr, "threadtest.c: unexpected ps1_fatal: %s\n", message);
        printf("pc-threadtest: FAIL (unexpected fatal: %s)\n", message);
        exit(1);
    }
    snprintf(last_message, sizeof(last_message), "%s", message);
    longjmp(fatal_jmp, 1);
}

#define EXPECT_FATAL(stmt, needle)                                                                        \
    do {                                                                                                  \
        volatile int fatal_ = 0;                                                                          \
                                                                                                          \
        last_message[0] = 0;                                                                              \
        expecting = 1;                                                                                    \
        if (setjmp(fatal_jmp) == 0) {                                                                     \
            stmt;                                                                                         \
        } else {                                                                                          \
            fatal_ = 1;                                                                                   \
        }                                                                                                 \
        expecting = 0;                                                                                    \
        check(fatal_, "fatal expected: " #stmt, __LINE__);                                                \
        check(fatal_ && strstr(last_message, needle) != NULL, "message has \"" needle "\": " #stmt, __LINE__); \
        if (fatal_ && strstr(last_message, needle) == NULL) {                                             \
            fprintf(stderr, "  message was: %s\n", last_message);                                         \
        }                                                                                                 \
    } while (0)

/* The thread handles as the game spells them (TH_HANDLE, include/psyq/libapi.h); test_handles checks the encoding against the values
 * measured in the study, written out. */
#define H_MAIN TH_HANDLE(0)
#define H_1 TH_HANDLE(1)
#define H_2 TH_HANDLE(2)
#define H_3 TH_HANDLE(3)
#define TCB_SR 0x40000404u
#define SP_ARG (PS1_KSEG0_BASE + 0x1FEC00u)     /* the stack top and gp the game passes (values never used by the HLE) */
#define GP_ARG (PS1_KSEG0_BASE + 0x97864u)

static u32 kvar(u32 off) {
    return *(u32 *)(ps1ram + off);
}

/* The TCB of table index i, found as the game's own code finds it: the word at KUSEG 0x110, plus 0xC0 * i. */
static u8 *tcb_bytes(u32 i) {
    return PS1_P(u8, kvar(0x110) + 0xC0u * i);
}

static u32 tcb_word(u32 i, u32 off) {
    return *(u32 *)(tcb_bytes(i) + off);
}

/* the running thread's TCB address as the exception callback finds it: [[0x108]] */
static u32 current_tcb_via_pcb(void) {
    return *PS1_P(u32, kvar(0x108));
}

static void test_handles(void) {
    CHECK(TH_HANDLE(1) == 0xFF000001u && TH_HANDLE(2) == 0xFF000002u && TH_HANDLE(3) == 0xFF000003u);
    CHECK(H_MAIN + 1u == 0xFF000001u);
    CHECK(pc_kernel_current_thread() == H_MAIN);
}

/* ---- 1. round trips ---- */

static u32 order, rt_bad;

static void rt_task(void) {
    u32 turn = 0;

    for (;;) {
        turn++;
        if (order != 2 * turn - 1) {
            rt_bad++;
        }
        order++;
        if (ChangeTh(H_MAIN) != 1) {
            rt_bad++;
        }
    }
}

static void test_round_trips(void) {
    u32 h = OpenTh(rt_task, SP_ARG, GP_ARG);
    u32 i;

    CHECK(h == H_1);
    for (i = 1; i <= 1000; i++) {
        order++;
        if (ChangeTh(h) != 1) {
            rt_bad++;
        }
        if (order != 2 * i) {
            rt_bad++;
        }
    }
    CHECK(rt_bad == 0);
    CHECK(order == 2000);
    CHECK(pc_kernel_current_thread() == H_MAIN);
    CHECK(CloseTh(h) == 1);
}

/* ---- 2. the restart pattern, with ASan's abandon-and-reuse case: a task asks for a restart with a new entry (it yields and never runs
 * again), the scheduler closes it and opens the new one on the same slot, the new one runs from the top ---- */

static void (*restart_req)(void);
static u32 started_a, started_b, resumed_b, ran_after_restart;
static u32 slot_handle_bad;

static void restart_to(void (*entry)(void)) {
    volatile u8 frame[3000];     /* a live local across the abandon: its stack redzones are poisoned under ASan */

    memset((void *)frame, 0xA5, sizeof(frame));
    restart_req = entry;
    ChangeTh(H_MAIN);
    ran_after_restart++;         /* the thread is closed before it could be resumed: never reached */
}

/* A frame that writes all of a big local array: on a reused stack it covers the places where an abandoned thread's frames left redzones
 * (restart_to's array and the words around it); stale poison there would be reported as an overflow (the stack is cleaned when it is
 * handed out). */
static void __attribute__((noinline)) scribble(void) {
    volatile u8 big[12000];

    memset((void *)big, 0x5A, sizeof(big));
}

static void entry_a(void);

static void entry_b(void) {
    started_b++;
    scribble();
    ChangeTh(H_MAIN);            /* a plain yield: resumes below, not from the top */
    resumed_b++;
    scribble();
    restart_to(entry_a);
}

static void entry_a(void) {
    started_a++;
    scribble();
    restart_to(entry_b);
}

static void test_restart(void) {
    u32 h = OpenTh(entry_a, SP_ARG, GP_ARG);
    u32 i;

    CHECK(h == H_1);
    for (i = 0; i < 600; i++) {
        ChangeTh(h);
        if (restart_req != NULL) {
            void (*e)(void) = restart_req;

            restart_req = NULL;
            CloseTh(h);
            h = OpenTh(e, SP_ARG, GP_ARG);
            if (h != H_1) {
                slot_handle_bad++;
            }
        }
    }
    CHECK(slot_handle_bad == 0);                  /* the lowest free slot again: the same handle */
    CHECK(started_a == 200 && started_b == 200);  /* every restart starts from the top */
    CHECK(resumed_b == 200);                      /* a yield resumes where it stopped */
    CHECK(ran_after_restart == 0);
    CloseTh(h);
}

/* ---- 3. three live contexts: the scheduler (main), a task and a helper ---- */

static char trace[64];
static u32 trace_len, ctx_bad, base_seen;

static void trace_add(char who, u32 n) {
    trace[trace_len++] = who;
    trace[trace_len++] = (char)('0' + n);
    trace[trace_len] = 0;
}

/* in thread `idx`: the PCB's current TCB is table entry idx, the table base did not move, the status word the scheduler wrote is there */
static void ctx_look(u32 idx) {
    if (current_tcb_via_pcb() != base_seen + 0xC0u * idx) {
        ctx_bad++;
    }
    if (kvar(0x110) != base_seen) {
        ctx_bad++;
    }
    if (tcb_word(idx, 0x94) != TCB_SR) {
        ctx_bad++;
    }
}

static void ctx_a(void) {
    u32 n;

    for (n = 0;; n++) {
        trace_add('A', n);
        ctx_look(1);
        if (pc_kernel_current_thread() != H_1 || ChangeTh(H_MAIN) != 1) {
            ctx_bad++;
        }
    }
}

static void ctx_b(void) {
    u32 n;

    for (n = 0;; n++) {
        trace_add('B', n);
        ctx_look(2);
        if (pc_kernel_current_thread() != H_2 || ChangeTh(H_MAIN) != 1) {
            ctx_bad++;
        }
    }
}

/* The game's slot set-up, as Thread_init_slots does it: SR at TCB base + 0xC0 * k + 0x94 for k = 1..4 (the main thread's is not written;
 * the fourth write lands one TCB past the 4-entry table, in the slot the HLE block reserves). */
static void scheduler_setup(void) {
    u32 k;

    for (k = 1; k <= 4; k++) {
        *(u32 *)(tcb_bytes(k) + 0x94) = TCB_SR;
    }
}

/* The game's slot set-up (Thread_init_slots, FUNCTIONAL): it reads the TCB table base from the kernel variable at KUSEG 0x110 (through its KSEG0
 * alias, the one ps1_to_host takes) and the gp of TCB 0, then fills four 0x80-byte slots, writes SR into TCBs 1..4 (the fourth one is the
 * reserved slot behind the 4-entry table), copies the nine routine words and makes slot 0 the running one. */
extern void Thread_init_slots(void);

/* main's nine-word routine table (Thread_routine_defaults) and a distinct value per word */
#define ROUTINE_SRC (PS1_KSEG0_BASE + 0x80870u)
#define ROUTINE_WORD(i) (PS1_KSEG0_BASE + 0x10000u + 0x111u * (i))
#define SLOT_BYTES 0x80u
#define SLOT_STATE 0x00u
#define SLOT_SP 0x10u
#define SLOT_TCB 0x0Cu
#define SLOT_GP 0x44u
#define SLOT_RESTORE 0x70u

static u32 ram_word(u32 addr) {
    return *(u32 *)ps1_to_host(addr);
}

static void test_game_slot_setup(void) {
    u32 base, i, k;
    u8 *slots;
    u32 *routines;

    pc_kernel_init();
    base = kvar(0x110);
    pc_kernel_tcb(0)->reg[28] = GP_ARG;             /* the gp the game reads: TCB 0, +0x78 */
    memset(ps1_to_host(THREAD_SLOTS), 0xAA, 4 * SLOT_BYTES);       /* every field the set-up owns must be written, not left as it was */
    for (i = 0; i < 9; i++) {
        *(u32 *)ps1_to_host(ROUTINE_SRC + 4 * i) = ROUTINE_WORD(i);      /* the routine words (main's table) */
        *(u32 *)ps1_to_host(THREAD_ROUTINES + 4 * i) = 0;
    }
    *(u32 *)ps1_to_host(THREAD_CURRENT) = 0;

    Thread_init_slots();

    slots = ps1_to_host(THREAD_SLOTS);
    for (i = 0; i < 4; i++) {
        u8 *s = slots + i * SLOT_BYTES;

        CHECK(*(u16 *)(s + SLOT_STATE) == 0);
        CHECK(*(u32 *)(s + SLOT_SP) == THREAD_STACKS + 0x400u * i);
        CHECK(*(u32 *)(s + SLOT_GP) == GP_ARG);
        CHECK(*(u32 *)(s + SLOT_TCB) == base + 0xC0u * (i + 1));
        CHECK(s[SLOT_RESTORE] == 0);
        CHECK(*(u32 *)(s + 0x14) == 0xAAAAAAAAu);         /* what it does not own stays */
    }
    for (k = 1; k <= 4; k++) {
        CHECK(tcb_word(k, 0x94) == TCB_SR);
    }
    CHECK(tcb_word(0, 0x94) == 0);                       /* the main thread's SR is not written */
    CHECK(tcb_word(0, 0) == 0x4000 && tcb_word(3, 0) == 0x1000 && tcb_word(3, 0x78) == 0);     /* nothing else of the table changed */
    routines = ps1_to_host(THREAD_ROUTINES);
    for (i = 0; i < 9; i++) {
        CHECK(routines[i] == ROUTINE_WORD(i));
    }
    CHECK(ram_word(THREAD_ROUTINES + 9 * 4) == 0);        /* exactly nine words */
    CHECK(ram_word(THREAD_CURRENT) == THREAD_SLOTS);
    CHECK(kvar(0x110) == base && pc_kernel_current_thread() == H_MAIN);
    pc_kernel_init();
}

static void test_three_contexts(void) {
    u32 a, b, i;
    u32 reserved;

    pc_kernel_init();
    base_seen = kvar(0x110);
    CHECK(kvar(0x108) != 0 && base_seen != 0 && kvar(0x108) != base_seen);
    CHECK(tcb_word(0, 0) == 0x4000 && tcb_word(1, 0) == 0x1000 && tcb_word(3, 0) == 0x1000);   /* [A] in use / free */
    CHECK(current_tcb_via_pcb() == base_seen);

    /* the real order: the scheduler writes SR first, the threads are opened afterwards; the fourth write stays inside the HLE block */
    reserved = base_seen + 0xC0u * 4;
    CHECK(reserved + 0x94 + 4 <= PS1_KERNEL_BLOCK + PC_KERNEL_BLOCK_SIZE && reserved >= PS1_KERNEL_BLOCK);
    CHECK(tcb_word(4, 0x94) == 0);
    scheduler_setup();
    CHECK(tcb_word(4, 0x94) == TCB_SR && tcb_word(0, 0x94) == 0);
    CHECK(tcb_word(3, 0) == 0x1000 && tcb_word(3, 0x78) == 0);          /* the write reached nothing else */
    a = OpenTh(ctx_a, SP_ARG, GP_ARG);
    b = OpenTh(ctx_b, SP_ARG - 0x800u, GP_ARG);
    CHECK(a == H_1 && b == H_2);
    CHECK(tcb_word(1, 0) == 0x4000 && tcb_word(2, 0) == 0x4000 && tcb_word(3, 0) == 0x1000);
    CHECK(tcb_word(1, 0x78) == GP_ARG && tcb_word(1, 0x7C) == SP_ARG && tcb_word(2, 0x7C) == SP_ARG - 0x800u);
    CHECK(tcb_word(1, 0x94) == TCB_SR && tcb_word(2, 0x94) == TCB_SR && tcb_word(3, 0x94) == TCB_SR);     /* OpenTh left SR */
    for (i = 0; i < 3; i++) {
        CHECK(ChangeTh(a) == 1);
        CHECK(current_tcb_via_pcb() == base_seen && pc_kernel_current_thread() == H_MAIN);     /* back in the scheduler */
        CHECK(ChangeTh(b) == 1);
    }
    CHECK(strcmp(trace, "A0B0A1B1A2B2") == 0);
    CHECK(ctx_bad == 0);
    CHECK(tcb_word(0, 0x94) == 0 && tcb_word(1, 0x94) == TCB_SR && tcb_word(3, 0x94) == TCB_SR);       /* switching changes no SR */
    CHECK(ChangeTh(H_MAIN) == 1);                 /* to the running thread: nothing happens */
    CHECK(pc_coro_current() == pc_coro_main());

    /* the table: a third task takes the last slot; a fourth does not fit */
    CHECK(OpenTh(ctx_a, SP_ARG, GP_ARG) == H_3);
    EXPECT_FATAL(OpenTh(ctx_a, SP_ARG, GP_ARG), "no free thread control block");
    /* handles that are not open threads, and the threads that cannot be closed */
    EXPECT_FATAL(ChangeTh(0xFF000009u), "not an open thread");
    EXPECT_FATAL(ChangeTh(0x12345678u), "not an open thread");
    EXPECT_FATAL(CloseTh(H_MAIN), "main thread");
    CHECK(CloseTh(H_3) == 1);
    EXPECT_FATAL(ChangeTh(H_3), "not an open thread");
    EXPECT_FATAL(CloseTh(H_3), "not an open thread");
    CHECK(tcb_word(3, 0) == 0x1000 && tcb_word(3, 0x94) == TCB_SR);     /* closed: free, and only that changed */
    CHECK(CloseTh(a) == 1 && CloseTh(b) == 1);
    CHECK(tcb_word(1, 0) == 0x1000 && tcb_word(1, 0x94) == TCB_SR && tcb_word(2, 0x94) == TCB_SR);
    CHECK(OpenTh(ctx_a, SP_ARG - 0x100u, GP_ARG) == H_1);     /* lowest free again: a restart; SR was not rewritten and is still there */
    CHECK(tcb_word(1, 0) == 0x4000 && tcb_word(1, 0x94) == TCB_SR && tcb_word(1, 0x7C) == SP_ARG - 0x100u);
    CHECK(CloseTh(H_1) == 1);
    CHECK(tcb_word(1, 0x94) == TCB_SR);
}

static size_t mapped_bytes(void);

/* ---- 3b. a thread that closes itself (the game's Thread_exit: CloseTh on its own handle in a critical section, then
 * ChangeTh to the main thread). Measured in PCSX-Redux on that call: CloseTh returns 1, the TCB is free (0x1000) at once, the PCB's
 * current pointer stays on the closed TCB until the ChangeTh. ---- */

static s32 sc_ret;
static u32 sc_status_in, sc_pcb_in, sc_cur_in, sc_depth_in, sc_after, sc_runs, sc_bad;
static int sc_via_game;

/* the game's own function; the slot it reads is the one THREAD_CURRENT names */
extern void Thread_exit(void);
#define SLOT_HANDLE 0x08u

static void self_closer(void) {
    for (;;) {
        sc_runs++;
        if (sc_via_game) {
            Thread_exit();
        } else {
            EnterCriticalSection();
            sc_ret = CloseTh(pc_kernel_current_thread());
            sc_status_in = tcb_word(1, 0);                    /* seen from inside, before the switch */
            sc_pcb_in = current_tcb_via_pcb();
            sc_cur_in = pc_kernel_current_thread();
            sc_depth_in = (u32)pc_kernel_critical_depth();
            ExitCriticalSection();                            /* still works on the closed thread */
            ChangeTh(H_MAIN);
        }
        sc_after++;                                           /* never reached: nothing resumes a closed thread */
    }
}

static void test_self_close(void) {
    u32 h, i;
    size_t s0, s1;

    pc_kernel_init();
    sc_runs = sc_after = 0;
    h = OpenTh(self_closer, SP_ARG, GP_ARG);
    CHECK(h == H_1);
    ChangeTh(h);
    CHECK(sc_runs == 1 && sc_after == 0);
    /* [M] = measured on the BIOS Redux loaded (probably SCPH-7001, not recorded), the game's own self-close; the return 1 is also [psx-spx] */
    CHECK(sc_ret == 1);                                       /* [M] [psx-spx] */
    CHECK(sc_status_in == 0x1000);                            /* [M] free at once, while still running */
    CHECK(sc_cur_in == H_1 && sc_pcb_in == pc_kernel_tcb_addr(1));   /* [M] the PCB still names the closed thread until the switch */
    CHECK(sc_depth_in == 1 && pc_kernel_critical_depth() == 0);
    CHECK(pc_kernel_current_thread() == H_MAIN && current_tcb_via_pcb() == pc_kernel_tcb_addr(0));
    CHECK(tcb_word(1, 0) == 0x1000);
    EXPECT_FATAL(ChangeTh(h), "not an open thread");          /* the handle is closed */
    EXPECT_FATAL(CloseTh(h), "not an open thread");
    EXPECT_FATAL(CloseTh(H_MAIN), "main thread");

    /* the slot is free again: the same handle, a fresh run from the top */
    CHECK(OpenTh(self_closer, SP_ARG, GP_ARG) == h);
    ChangeTh(h);
    CHECK(sc_runs == 2 && sc_after == 0 && tcb_word(1, 0) == 0x1000);

    CHECK(OpenTh(self_closer, SP_ARG, GP_ARG) == h);
    CHECK(CloseTh(h) == 1);                                   /* closed from outside, not running: ordinary (and still works) */

    /* the game's own function, on the game's slot: state 0, handle in the slot, the current-slot word */
    memset(ps1_to_host(THREAD_SLOTS), 0, SLOT_BYTES);
    *(u32 *)ps1_to_host(THREAD_SLOTS) = 0xFFFFu;
    *(u32 *)ps1_to_host(THREAD_SLOTS + SLOT_HANDLE) = H_1;
    *(u32 *)ps1_to_host(THREAD_CURRENT) = THREAD_SLOTS;
    sc_via_game = 1;
    CHECK(OpenTh(self_closer, SP_ARG, GP_ARG) == H_1);
    ChangeTh(H_1);
    CHECK(sc_after == 0 && tcb_word(1, 0) == 0x1000 && pc_kernel_current_thread() == H_MAIN);
    CHECK(*(u16 *)ps1_to_host(THREAD_SLOTS) == 0);            /* the slot's state was cleared */
    CHECK(pc_kernel_critical_depth() == 0);

    /* many cycles: the stacks are given back (mapped address space does not grow) */
    for (i = 0; i < 20; i++) {
        CHECK(OpenTh(self_closer, SP_ARG, GP_ARG) == H_1);
        ChangeTh(H_1);
    }
    s0 = mapped_bytes();
    for (i = 0; i < 300; i++) {
        CHECK(OpenTh(self_closer, SP_ARG, GP_ARG) == H_1);
        ChangeTh(H_1);
        if (tcb_word(1, 0) != 0x1000 || pc_kernel_current_thread() != H_MAIN) {
            sc_bad++;
        }
    }
    s1 = mapped_bytes();
    CHECK(sc_bad == 0 && sc_after == 0);
    CHECK(s0 != 0 && s1 < s0 + (4u << 20));
    sc_via_game = 0;
    memset(ps1_to_host(THREAD_SLOTS), 0, SLOT_BYTES);
    *(u32 *)ps1_to_host(THREAD_CURRENT) = 0;
    pc_kernel_init();
}

/* a closed running thread whose next call is OpenTh, not ChangeTh: [A] loud */
static u32 reopen_fatal;

static void reopener(void) {
    CloseTh(pc_kernel_current_thread());
    expecting = 1;
    if (setjmp(fatal_jmp) == 0) {      /* the longjmp stays on this coroutine's stack */
        OpenTh(reopener, SP_ARG, GP_ARG);
    } else {
        reopen_fatal = strstr(last_message, "would be reopened") != NULL;
    }
    expecting = 0;
    ChangeTh(H_MAIN);
}

/* the closing thread switches straight to a thread that has not started: that one's first entry frees the closed stack */
static u32 hop_ran;

static void hop_target(void) {
    hop_ran++;
    ChangeTh(H_MAIN);
    for (;;) {
        ChangeTh(H_MAIN);
    }
}

static void hop_closer(void) {
    CloseTh(pc_kernel_current_thread());
    ChangeTh(H_2);
    hop_ran += 100;                    /* never reached */
}

static void test_self_close_edges(void) {
    size_t s0, s1;
    u32 i;

    pc_kernel_init();
    CHECK(OpenTh(reopener, SP_ARG, GP_ARG) == H_1);
    ChangeTh(H_1);
    CHECK(reopen_fatal == 1 && pc_kernel_current_thread() == H_MAIN && tcb_word(1, 0) == 0x1000);
    pc_kernel_init();

    hop_ran = 0;
    for (i = 0; i < 20; i++) {
        CHECK(OpenTh(hop_closer, SP_ARG, GP_ARG) == H_1 && OpenTh(hop_target, SP_ARG, GP_ARG) == H_2);
        ChangeTh(H_1);                 /* closes itself, switches to H_2, which starts and yields to main */
        CHECK(pc_kernel_current_thread() == H_MAIN && tcb_word(1, 0) == 0x1000 && tcb_word(2, 0) == 0x4000);
        CHECK(CloseTh(H_2) == 1);
    }
    s0 = mapped_bytes();
    for (i = 0; i < 300; i++) {
        OpenTh(hop_closer, SP_ARG, GP_ARG);
        OpenTh(hop_target, SP_ARG, GP_ARG);
        ChangeTh(H_1);
        CloseTh(H_2);
    }
    s1 = mapped_bytes();
    CHECK(hop_ran == 320);
    CHECK(s0 != 0 && s1 < s0 + (4u << 20));
    pc_kernel_init();
}

/* ---- 4. events ---- */

/* the two event modes (psx-spx EvMdINTR / EvMdNOINTR), written out */
#define EVENT_MODE_CB 0x1000
#define EVENT_MODE_FLAG 0x2000

static u32 cb_calls;

static s32 event_cb(void) {
    cb_calls++;
    return 0;
}

static void test_events(void) {
    s32 h[9], e1, e2, e3;
    u32 i;
    static const u32 card_desc[8] = {0xF4000001u, 0xF4000001u, 0xF4000001u, 0xF4000001u,
                                     0xF0000011u, 0xF0000011u, 0xF0000011u, 0xF0000011u};
    static const u32 card_spec[4] = {0x0004, 0x8000, 0x0100, 0x2000};

    pc_kernel_init();

    /* the memory card's open sequence: 8 events in mode 0x2000, handles consecutive from 0xF1000000, all quiet */
    for (i = 0; i < 8; i++) {
        h[i] = OpenEvent(card_desc[i], card_spec[i % 4], EVENT_MODE_FLAG, NULL);
        CHECK((u32)h[i] == 0xF1000000u + i);
    }
    for (i = 0; i < 8; i++) {
        CHECK(EnableEvent(h[i]) == 1);
    }
    for (i = 0; i < 8; i++) {
        CHECK(TestEvent(h[i]) == 0);
    }
    CHECK(TestEvent(h[0]) == 0 && TestEvent(h[7]) == 0);     /* nothing delivered: still 0, however often asked */
    /* the exception event: callback mode 0x1000, enabled; never delivered, so its callback does not run */
    h[8] = OpenEvent(0xF0000010u, 0x1000, EVENT_MODE_CB, event_cb);
    CHECK((u32)h[8] == 0xF1000008u && EnableEvent(h[8]) == 1 && TestEvent(h[8]) == 0 && cb_calls == 0);

    /* a delivery reaches the matching enabled events, once */
    DeliverEvent(0xF4000001u, 0x0100);                       /* h[2] */
    CHECK(TestEvent(h[2]) == 1);
    CHECK(TestEvent(h[2]) == 0);                  /* the flag is cleared by the test */
    CHECK(TestEvent(h[6]) == 0);                  /* other class, same spec */
    CHECK(TestEvent(h[0]) == 0 && TestEvent(h[1]) == 0 && TestEvent(h[3]) == 0);     /* same class, other specs */
    DeliverEvent(0xF4000001u, 0x0100);
    DeliverEvent(0xF4000001u, 0x0100);
    CHECK(TestEvent(h[2]) == 1 && TestEvent(h[2]) == 0);     /* two deliveries before a test make one flag */

    /* a disabled event is not delivered; enabled again it is */
    CHECK(DisableEvent(h[2]) == 1);
    DeliverEvent(0xF4000001u, 0x0100);
    CHECK(TestEvent(h[2]) == 0);
    CHECK(EnableEvent(h[2]) == 1);
    DeliverEvent(0xF4000001u, 0x0100);
    CHECK(TestEvent(h[2]) == 1);

    /* ready -> disable -> test: a disabled event reports nothing (psx-spx: TestEvent is 1 only for a ready event) */
    DeliverEvent(0xF0000011u, 0x2000);                       /* h[7] is ready */
    CHECK(DisableEvent(h[7]) == 1);
    CHECK(TestEvent(h[7]) == 0);
    CHECK(EnableEvent(h[7]) == 1);                           /* enabling made it busy again: the old delivery is gone */
    CHECK(TestEvent(h[7]) == 0);
    DeliverEvent(0xF0000011u, 0x2000);
    CHECK(TestEvent(h[7]) == 1 && TestEvent(h[7]) == 0);
    /* ready -> enable -> test: enabling an event that is already ready resets it to busy */
    DeliverEvent(0xF0000011u, 0x2000);
    CHECK(EnableEvent(h[7]) == 1);
    CHECK(TestEvent(h[7]) == 0);
    /* a ready event is not delivered to again, and a disabled one stays disabled through deliveries and tests */
    DeliverEvent(0xF0000011u, 0x2000);
    DisableEvent(h[7]);
    DeliverEvent(0xF0000011u, 0x2000);
    CHECK(TestEvent(h[7]) == 0);
    EnableEvent(h[7]);
    DeliverEvent(0xF0000011u, 0x2000);
    CHECK(TestEvent(h[7]) == 1);
    CHECK(CloseEvent(h[7]) == 1);
    EXPECT_FATAL(TestEvent(h[7]), "not an open event");
    EXPECT_FATAL(EnableEvent(h[7]), "not an open event");
    EXPECT_FATAL(CloseEvent(h[7]), "not an open event");
    DeliverEvent(0xF0000011u, 0x2000);           /* the closed one is skipped without complaint */
    /* the handle comes back (lowest free index), as a new event: quiet and disabled until enabled */
    e1 = OpenEvent(0xF0000011u, 0x2000, EVENT_MODE_FLAG, NULL);
    CHECK(e1 == h[7]);
    CHECK(TestEvent(e1) == 0);
    DeliverEvent(0xF0000011u, 0x2000);
    CHECK(TestEvent(e1) == 0);
    CHECK(EnableEvent(e1) == 1);
    DeliverEvent(0xF0000011u, 0x2000);
    CHECK(TestEvent(e1) == 1);

    /* the callback mode: the function runs for each delivery, the event never becomes ready */
    DeliverEvent(0xF0000010u, 0x1000);
    DeliverEvent(0xF0000010u, 0x1000);
    CHECK(cb_calls == 2 && TestEvent(h[8]) == 0);
    DeliverEvent(0xF0000010u, 0x1000);
    CHECK(cb_calls == 3 && TestEvent(h[8]) == 0);
    /* callback mode without a function: nothing to call, and it stays busy (never ready) */
    e2 = OpenEvent(0xF0000010u, 0x0800, EVENT_MODE_CB, NULL);
    CHECK(TestEvent(e2) == 0);
    EnableEvent(e2);
    DeliverEvent(0xF0000010u, 0x0800);
    CHECK(TestEvent(e2) == 0);
    DeliverEvent(0xF0000010u, 0x0800);
    CHECK(TestEvent(e2) == 0 && cb_calls == 3);
    /* a mode that is neither callback nor flag: never delivered to [A] */
    e3 = OpenEvent(0xF0000010u, 0x0400, 0x3000, event_cb);
    EnableEvent(e3);
    DeliverEvent(0xF0000010u, 0x0400);
    CHECK(TestEvent(e3) == 0 && cb_calls == 3);
    CloseEvent(e2);
    CloseEvent(e3);

    /* handles that were never opened, init forgetting every event, two events of one class and spec, and a full table */
    EXPECT_FATAL(TestEvent((s32)(0xF1000000u + PC_KERNEL_EVENTS)), "not an open event");
    EXPECT_FATAL(TestEvent(0x12345678), "not an open event");
    pc_kernel_init();
    EXPECT_FATAL(TestEvent(h[0]), "not an open event");
    e1 = OpenEvent(1, 1, EVENT_MODE_FLAG, NULL);
    e2 = OpenEvent(1, 1, EVENT_MODE_FLAG, NULL);
    e3 = OpenEvent(1, 2, EVENT_MODE_FLAG, NULL);
    CHECK((u32)e1 == 0xF1000000u && (u32)e2 == 0xF1000001u && (u32)e3 == 0xF1000002u);
    EnableEvent(e1);
    EnableEvent(e2);
    EnableEvent(e3);
    DeliverEvent(1, 1);
    CHECK(TestEvent(e1) == 1 && TestEvent(e2) == 1 && TestEvent(e3) == 0);
    for (i = 3; i < PC_KERNEL_EVENTS; i++) {
        OpenEvent(2, 2, EVENT_MODE_FLAG, NULL);
    }
    EXPECT_FATAL(OpenEvent(2, 2, EVENT_MODE_FLAG, NULL), "events are open");
    pc_kernel_init();
}

/* ---- 5. critical sections ---- */

static void cs_task(void) {
    ExitCriticalSection();       /* the other half of a section the scheduler opened */
    ChangeTh(H_MAIN);
}

static void test_critical_sections(void) {
    u32 h;

    pc_kernel_init();
    CHECK(pc_kernel_critical_depth() == 0);
    CHECK(EnterCriticalSection() == 1);          /* [A] the outermost one reports "was not in a section" */
    CHECK(EnterCriticalSection() == 0);
    CHECK(EnterCriticalSection() == 0);
    CHECK(pc_kernel_critical_depth() == 3);
    ExitCriticalSection();
    ExitCriticalSection();
    CHECK(pc_kernel_critical_depth() == 1);
    ExitCriticalSection();
    CHECK(pc_kernel_critical_depth() == 0);
    ExitCriticalSection();                       /* unbalanced: counted, not fatal */
    CHECK(pc_kernel_critical_depth() == -1);
    CHECK(EnterCriticalSection() == 0);
    CHECK(pc_kernel_critical_depth() == 0);
    /* a section across a switch: the net count is what balances */
    EnterCriticalSection();
    h = OpenTh(cs_task, SP_ARG, GP_ARG);
    ChangeTh(h);
    CHECK(pc_kernel_critical_depth() == 0);
    CloseTh(h);
    EnterCriticalSection();
    pc_kernel_init();
    CHECK(pc_kernel_critical_depth() == 0);      /* init starts from nothing */
}

/* ---- 6. the coroutine layer itself: a stack that is really there, and the loud failures ---- */

static u32 big_ok;
static PcCoro *g_c;     /* the guard-page cases' coroutine (section 7) */

static void big_stack(void) {
    volatile u8 buf[128 * 1024];
    size_t i;

    for (i = 0; i < sizeof(buf); i += 1024) {
        buf[i] = (u8)i;
    }
    big_ok = buf[127 * 1024] == (u8)(127 * 1024);
    pc_coro_switch(pc_coro_current(), pc_coro_main());
}

static void test_coro_api(void) {
    PcCoro *c = pc_coro_new(big_stack, 0);

    CHECK(pc_coro_current() == pc_coro_main());
    CHECK(pc_coro_stack_low(c) != NULL && pc_coro_stack_low(pc_coro_main()) == NULL);
    pc_coro_switch(pc_coro_main(), c);
    CHECK(big_ok == 1);                           /* 128 KiB of locals fit the default 256 KiB stack */
    CHECK(pc_coro_current() == pc_coro_main());
    EXPECT_FATAL(pc_coro_switch(c, pc_coro_main()), "not the running one");
    EXPECT_FATAL(pc_coro_destroy(pc_coro_main()), "main coroutine");
    EXPECT_FATAL(pc_coro_new(NULL, 0), "no entry");
    pc_coro_destroy(c);
}

/* ---- 6b. resources across repeated abandonment: the stacks and, under ASan with detect_stack_use_after_return (make pc-san-test sets
 * it), the fake stacks (about 2.8 MiB each, one per coroutine that ran a function with address-taken locals). The count is the
 * address space mapped at the moment (/proc/self/maps): an abandoned coroutine whose resources are not given back adds its share to
 * every restart (review r1, finding 1: 400 restarts left 400 fake stacks mapped). The bound is far below one leaked fake stack per
 * 10 restarts and far above the allocator's own bookkeeping. ---- */

#ifdef _WIN32
/* Windows: the process's reserved and committed regions (src/pc/win/posix_compat.c; docs/pc-windows.md) */
static size_t mapped_bytes(void) {
    return pc_win_mapped_bytes();
}
#else
static size_t mapped_bytes(void) {
    FILE *f = fopen("/proc/self/maps", "r");
    char line[512];
    size_t total = 0;

    if (f == NULL) {
        return 0;
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        unsigned long lo, hi;

        if (sscanf(line, "%lx-%lx", &lo, &hi) == 2) {
            total += hi - lo;
        }
    }
    fclose(f);
    return total;
}
#endif

/* abandoned mid-function with a live address-taken local (under ASan: a frame on the coroutine's fake stack) */
static void abandoned(void) {
    volatile u8 frame[3000];

    memset((void *)frame, 0xA5, sizeof(frame));
    ChangeTh(H_MAIN);
    ran_after_restart++;
}

static void abandon_cycles(u32 n) {
    u32 i;

    for (i = 0; i < n; i++) {
        u32 h = OpenTh(abandoned, SP_ARG, GP_ARG);

        ChangeTh(h);
        CloseTh(h);
    }
}

#define RESOURCE_SLACK (4u << 20)

static void test_abandon_resources(void) {
    size_t s0, s1;

    pc_kernel_init();
    ran_after_restart = 0;
    abandon_cycles(20);                                    /* warm-up: lazily mapped runtime structures */
    s0 = mapped_bytes();
    CHECK(s0 != 0);                                        /* /proc/self/maps is readable */
    abandon_cycles(300);
    s1 = mapped_bytes();
    CHECK(s1 < s0 + RESOURCE_SLACK);
    if (s1 >= s0 + RESOURCE_SLACK) {
        fprintf(stderr, "  300 restarts grew the mapped address space from %zu to %zu bytes\n", s0, s1);
    }
    CHECK(ran_after_restart == 0);
}

/* The atexit hook's job on demand: coroutines left suspended (never closed) are all given back, stacks and fake stacks. */
static void parked(void) {
    volatile u8 frame[3000];

    memset((void *)frame, 0x5A, sizeof(frame));
    for (;;) {
        pc_coro_switch(pc_coro_current(), pc_coro_main());
    }
}

static void test_release_all(void) {
    enum { N = 40 };
    PcCoro *c[N];
    size_t before, parked_size, after;
    u32 i;

    before = mapped_bytes();
    for (i = 0; i < N; i++) {
        c[i] = pc_coro_new(parked, 0);
        pc_coro_switch(pc_coro_main(), c[i]);
    }
    parked_size = mapped_bytes();
    CHECK(parked_size >= before + (size_t)N * PC_CORO_STACK_SIZE);     /* the stacks are there while the coroutines live */
    pc_coro_release_all();
    after = mapped_bytes();
    CHECK(after < before + RESOURCE_SLACK);
    if (after >= before + RESOURCE_SLACK) {
        fprintf(stderr, "  release_all left %zu bytes mapped (before: %zu, with the coroutines: %zu)\n", after, before, parked_size);
    }
    CHECK(pc_coro_current() == pc_coro_main());
}

/* ---- 7. the guard page and the entry that returns, in a child process (a fatal signal ends the child) ---- */

static void overrun_guard(void) {
    volatile u8 *p = (volatile u8 *)pc_coro_stack_low(g_c) - 1;     /* the byte right below the stack: the guard page */

    *p = 1;
    pc_coro_switch(pc_coro_current(), pc_coro_main());
}

static void touch_lowest(void) {
    volatile u8 *p = (volatile u8 *)pc_coro_stack_low(g_c);     /* the lowest usable byte: fine */

    *p = 1;
    pc_coro_switch(pc_coro_current(), pc_coro_main());
}

static void returns(void) {
}

/* Runs `entry` on a coroutine in a child; returns the wait status, or -1 if the child could not be reaped or was still running after
 * `limit_ms` (then it is killed with SIGKILL and reaped, and *timed_out is set: a hang is a failure that ends, not a hung `make
 * pc-test`). The child's stderr is dropped (a sanitizer's SEGV report would otherwise reach the program's own stderr, which the
 * sanitizer run scans), and the signals' default action is restored, so the status says how it died whether or not a sanitizer is
 * loaded. */
#ifndef _WIN32
static int run_in_child(void (*entry)(void), u32 limit_ms, int *timed_out) {
    pid_t pid;
    int status = -1;
    u32 waited = 0;

    *timed_out = 0;
    fflush(NULL);
    pid = fork();
    if (pid == 0) {
        int null = open("/dev/null", O_WRONLY);

        if (null >= 0) {
            dup2(null, 2);
        }
        ps1_set_fatal_hook(NULL);
        signal(SIGSEGV, SIG_DFL);
        signal(SIGABRT, SIG_DFL);
        g_c = pc_coro_new(entry, 0);
        pc_coro_switch(pc_coro_main(), g_c);
        _exit(0);
    }
    if (pid < 0) {
        return -1;
    }
    for (;;) {
        pid_t r = waitpid(pid, &status, WNOHANG);

        if (r == pid) {
            return status;
        }
        if (r < 0 && errno != EINTR) {
            return -1;
        }
        if (r == 0 && waited >= limit_ms) {
            break;
        }
        if (r == 0) {
            usleep(5000);
            waited += 5;
        }
    }
    *timed_out = 1;
    kill(pid, SIGKILL);
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
    }
    return -1;
}

#define CHILD_LIMIT_MS 20000

static void hangs(void) {
    for (;;) {
        pause();
    }
}

static void test_guard_page(void) {
    int timed_out;
    int st = run_in_child(touch_lowest, CHILD_LIMIT_MS, &timed_out);

    CHECK(!timed_out && WIFEXITED(st) && WEXITSTATUS(st) == 0);        /* the control: the lowest usable byte does not die */
    st = run_in_child(overrun_guard, CHILD_LIMIT_MS, &timed_out);
    CHECK(!timed_out && WIFSIGNALED(st) && WTERMSIG(st) == SIGSEGV);   /* one byte below: the guard page stops it */
    if (!(WIFSIGNALED(st) && WTERMSIG(st) == SIGSEGV)) {
        fprintf(stderr, "  the overrun child's status was 0x%x\n", (unsigned)st);
    }
    st = run_in_child(returns, CHILD_LIMIT_MS, &timed_out);
    CHECK(!timed_out && WIFSIGNALED(st) && WTERMSIG(st) == SIGABRT);   /* an entry that returns is the loud failure */
    /* the watchdog itself: a child that hangs is reported as timed out, killed and reaped (a second wait finds no child) */
    st = run_in_child(hangs, 300, &timed_out);
    CHECK(timed_out && st == -1);
    CHECK(waitpid(-1, &st, WNOHANG) < 0 && errno == ECHILD);
}
#else
static void test_guard_page(void) {
    const char *cases[] = {"lowest", "overrun", "returns", "hangs"};
    const uint32_t expected[] = {0, PC_TEST_ACCESS_VIOLATION, PC_TEST_ABORT};
    int i;
    for (i = 0; i < 4; i++) {
        char args[64];
        uint32_t code;
        int timed_out, ok;
        snprintf(args, sizeof(args), "--test-child %s", cases[i]);
        ok = pc_test_child_run(args, i == 3 ? 300 : 20000, &code, NULL, 0, &timed_out);
        if (i == 3) CHECK(!ok && timed_out);
        else CHECK(ok && !timed_out && code == expected[i]);
    }
}
#endif

/* a thread left suspended at the end: the atexit walk frees it (no leak report under LeakSanitizer) */
static void idle(void) {
    for (;;) {
        ChangeTh(H_MAIN);
    }
}

/* ---- the BIOS random generator ---- */

static void expect_seq(u32 seed, const int *want, int n) {
    int i, ok = 1;

    psyq_srand(seed);
    for (i = 0; i < n; i++) {
        ok &= psyq_rand() == want[i];
    }
    CHECK(ok);
}

/* before any srand: the start value (checked first in main: nothing else calls psyq_rand) */
static void test_rand_initial(void) {
    static const int first[8] = {0x0C90, 0x71E3, 0x427E, 0x7A10, 0x6194, 0x3B38, 0x078B, 0x49FD};
    int i, ok = 1;

    for (i = 0; i < 8; i++) {
        ok &= psyq_rand() == first[i];
    }
    CHECK(ok);
}

static void test_rand(void) {
    static const int seed1[6] = {16838, 5758, 10113, 17515, 31051, 5627};
    static const int seed0[6] = {0, 21468, 9988, 22117, 3498, 16927};
    static const int seedmax[6] = {15929, 4409, 9862, 26718, 8713, 28226};
    int i, lo = 0x7FFF, hi = 0, in_range = 1;

    expect_seq(1, seed1, 6);
    expect_seq(0, seed0, 6);
    expect_seq(0xFFFFFFFFu, seedmax, 6);
    expect_seq(1u << 31, seed0, 6);           /* bit 31 of the state never reaches an output bit */
    psyq_srand(1);
    CHECK(psyq_rand() == 16838);
    psyq_srand(1);                               /* reseeding restarts the sequence */
    CHECK(psyq_rand() == 16838);
    CHECK(psyq_rand() == 5758);
    psyq_srand(12345);
    for (i = 0; i < 200000; i++) {
        int r = psyq_rand();

        if (r < lo) {
            lo = r;
        }
        if (r > hi) {
            hi = r;
        }
        in_range &= r >= 0 && r <= 0x7FFF;
    }
    CHECK(in_range);
    CHECK(lo < 16 && hi > 0x7FF0);               /* the whole 15-bit range is reached */
}

static int rand_replay(const char *in, const char *out) {
    FILE *fi = fopen(in, "r"), *fo = fopen(out, "w");
    unsigned op, arg;

    if (fi == NULL || fo == NULL) {
        fprintf(stderr, "pc-threadtest: cannot open %s or %s\n", in, out);
        return 2;
    }
    while (fscanf(fi, "%u %u", &op, &arg) == 2) {
        int r = 0;

        if (op == 0) {
            r = psyq_rand();
        } else if (op == 1) {
            psyq_srand(arg);
        }
        fprintf(fo, "%d\n", r);
    }
    fclose(fi);
    return fclose(fo) == 0 ? 0 : 2;
}

int main(int argc, char **argv) {
    Ps1FatalHook old;

#ifdef _WIN32
    if (argc == 3 && strcmp(argv[1], "--test-child") == 0) {
        void (*entry)(void) = NULL;
        pc_test_child_init();
        if (strcmp(argv[2], "hangs") == 0) { for (;;) { usleep(5000); } }
        if (strcmp(argv[2], "lowest") == 0) entry = touch_lowest;
        if (strcmp(argv[2], "overrun") == 0) entry = overrun_guard;
        if (strcmp(argv[2], "returns") == 0) entry = returns;
        if (!entry) return 10;
        g_c = pc_coro_new(entry, 0);
        pc_coro_switch(pc_coro_main(), g_c);
        return 0;
    }
#endif
    if (argc == 4 && strcmp(argv[1], "--rand-replay") == 0) {
        return rand_replay(argv[2], argv[3]);
    }
    test_rand_initial();
    test_rand();
    old = ps1_set_fatal_hook(on_fatal);
    pc_kernel_init();
    test_handles();
    test_round_trips();
    test_restart();
    test_game_slot_setup();
    test_three_contexts();
    test_self_close();
    test_self_close_edges();
    test_events();
    test_critical_sections();
    test_coro_api();
    test_abandon_resources();
    test_release_all();
    test_guard_page();
    ps1_set_fatal_hook(old);
    pc_kernel_init();
    ChangeTh(OpenTh(idle, SP_ARG, GP_ARG));     /* suspended and never closed */

    if (n_failed != 0) {
        printf("pc-threadtest: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-threadtest: PASS (%d checks; 1,000 round trips, 600 restarts, 640 self-closing threads, resources across 300 more, 3 contexts, events, critical sections, guard page, the game's slot set-up, the BIOS random generator)\n",
           n_checks);
    return 0;
}
