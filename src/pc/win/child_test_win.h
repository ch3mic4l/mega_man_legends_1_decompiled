/* Windows-only test subprocesses. No Win32 declarations in Psy-Q-facing units. */
#ifndef PC_CHILD_TEST_WIN_H
#define PC_CHILD_TEST_WIN_H
#include <stddef.h>
#include <stdio.h>
#include <stdint.h>
#define PC_TEST_ACCESS_VIOLATION UINT32_C(0xc0000005)
#define PC_TEST_ABORT UINT32_C(3)
int pc_test_child_run(const char *args, unsigned limit_ms, uint32_t *code,
                      char *output, size_t output_size, int *timed_out);
void pc_test_child_init(void);
/* Binary, delete-on-close capture in MML_TMPDIR (directory must exist). If unset, the cwd must
 * be the repository root with an existing build/ directory. */
FILE *pc_test_capture(void);
/* One process-lifetime watchdog, used only by padtest. */
int pc_test_watchdog(void (*callback)(int), unsigned ms);
#endif
