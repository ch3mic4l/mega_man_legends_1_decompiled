/* A failed start after a double click (m7-winpack20a). Windows gives the program a console window of its own and closes it with the
 * program, so the message would be gone before anyone could read it. Started from a command prompt or a script, the console belongs to
 * more than one process (or the streams are redirected) and nothing waits. */
#include <io.h>
#include <stdio.h>
#include <windows.h>

void pc_win_hold_console(void) {
    DWORD pids[2];
    int c;

    fflush(stdout);
    if (GetConsoleProcessList(pids, 2) != 1 || !_isatty(_fileno(stdin)) || !_isatty(_fileno(stderr))) {
        return;
    }
    fprintf(stderr, "\nPress Enter to close this window.\n");
    fflush(stderr);
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}
