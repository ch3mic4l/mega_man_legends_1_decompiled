/* The native equivalence tests of FUNCTIONAL game functions (`pc_functest`, docs/pc-port.md, "FUNCTIONAL equivalence tests"; docs/PLAN.md REQ-5).
 * One function per test file: `src/pc/functest/<function>.c` defines `void functest_<function>(void)`, which builds synthetic PS1-layout
 * data in `ps1ram` (no game data), calls the real compiled game function and compares its result with an expectation derived in the
 * test from the original asm, not by calling the C. main.c lists the tests in its table. */
#ifndef FUNCTEST_H
#define FUNCTEST_H

/* one check: `what` is the condition's text, printed with the failing line */
void functest_check(int ok, const char *what, const char *file, int line);

#define FT_CHECK(cond) functest_check((cond) != 0, #cond, __FILE__, __LINE__)

void functest_func_8002D22C(void);

#endif
