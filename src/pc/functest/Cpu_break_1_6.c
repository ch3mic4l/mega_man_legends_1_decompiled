/* Cpu_break_1_6 (src/main/game_80017618.c) through PS1_BREAK (include/ps1ops.h): the asm is `break 1, 6`, a trap the game never
 * comes back from. On the PC the trap stops the program through ps1_fatal (PC_HOOK(break_trap), src/pc/runtime/hooks.c): the test
 * catches the stop with the fatal hook, checks that it happened before the function returned and that the message names the code
 * `break 1, 6`. The negative control runs a function that returns through the same trap harness and must not be reported. */
#include "functest.h"
#include "common.h"
#include "runtime.h"

#include <setjmp.h>
#include <stdio.h>
#include <string.h>

void Cpu_break_1_6(void);

static jmp_buf jb;
static char fatal_msg[320];
static int fatal_calls;
static void on_fatal(const char *msg) {
    snprintf(fatal_msg, sizeof(fatal_msg), "%s", msg);
    fatal_calls++;
    longjmp(jb, 1);
}

static void returns(void) {
}

static volatile int returned;

/* the call under the fatal hook: 1 when it stopped at the trap, 0 when it returned */
static __attribute__((noinline)) int call_trapped(void (*fn)(void)) {
    Ps1FatalHook old = ps1_set_fatal_hook(on_fatal);
    volatile int stopped = 0;

    returned = 0;
    fatal_msg[0] = 0;
    if (setjmp(jb) == 0) {
        fn();
        returned = 1;
    } else {
        stopped = 1;
    }
    ps1_set_fatal_hook(old);
    return stopped;
}

void functest_Cpu_break_1_6(void) {
    int i;

    for (i = 0; i < 3; i++) {
        int before = fatal_calls;

        FT_CHECK(call_trapped(Cpu_break_1_6) == 1);
        FT_CHECK(returned == 0);
        FT_CHECK(fatal_calls == before + 1);
        FT_CHECK(strstr(fatal_msg, "break 1, 6") != NULL);
    }
    /* negative control: a function that returns is not a stop, and leaves no message */
    FT_CHECK(call_trapped(returns) == 0);
    FT_CHECK(returned == 1);
    FT_CHECK(fatal_msg[0] == 0);
    FT_CHECK(fatal_calls == 3);
}
