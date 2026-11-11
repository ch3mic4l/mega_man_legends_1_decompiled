/* Exercise exclusive nested attribution on the observer's real clocks. */
#include "../tools/pc/soak_observer.c"
#include <assert.h>
#include <errno.h>

int main(void) {
    observe_thread = 1;
    enter(CORE);
    int old = enter(FRONTEND);
    int parent = enter(PRESENT);
    struct timespec delay = {0, 25000000};
    nanosleep(&delay, NULL);
    enter(parent);
    uint64_t until = ns(CLOCK_THREAD_CPUTIME_ID) + 5000000;
    while (ns(CLOCK_THREAD_CPUTIME_ID) < until) {}
    enter(old);
    assert(wall[PRESENT] >= 20000000);
    assert(cpu_time[PRESENT] < 15000000);
    assert(cpu_time[FRONTEND] >= 4000000);
    assert(wall[FRONTEND] < wall[PRESENT]);
    assert(phase == CORE);
    /* A failed wrapped read preserves the syscall's errno. */
    char byte;
    assert(__wrap_read(-1, &byte, 1) == -1 && errno == EBADF);
    return 0;
}
