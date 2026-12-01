/* Synthetic native probe: prints captured frames and exercises DbgHelp success and failure. */
#include <execinfo.h>
#include <stdio.h>
#include <string.h>

__attribute__((noinline, dllexport)) int pc_backtrace_probe(void) {
    void *frames[16];
    char name[1024];
    int n = backtrace(frames, 16), named = 0;
    if (backtrace(NULL, 16) != 0 || backtrace(frames, 0) != 0 || backtrace(frames, -1) != 0 || n <= 0 || n > 16) {
        return 1;
    }
    for (int i = 0; i < n; ++i) {
        int ok = pc_win_backtrace_name(frames[i], name, sizeof(name));
        printf("  from: %p %s\n", frames[i], ok ? name : "(symbol unavailable)");
        if (ok && strstr(name, "pc_backtrace_probe") != NULL) {
            named = 1;
        }
    }
    if (pc_win_backtrace_name(NULL, name, sizeof(name)) != 0 || name[0] != '\0' ||
        pc_win_backtrace_name(frames[0], NULL, 0) != 0) {
        return 1;
    }
    return !named;
}

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    int failed = pc_backtrace_probe();
    printf("pc-backtracetest: %s (capture, exported caller symbol, invalid arguments)\n", failed ? "FAIL" : "PASS");
    return failed;
}
