/* Exercise exclusive nested attribution on the observer's real clocks. */
#include "../tools/pc/soak_observer.c"
#include <assert.h>
#include <errno.h>

static unsigned presses_seen;
int pc_pad_script_add_pass(u32 pass, u16 mask, u32 hold, char *err, size_t size) {
    (void)err; (void)size;
    assert(pass == (presses_seen ? 123 : 9) && mask == 64 && hold == 6);
    ++presses_seen;
    return 0;
}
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
    /* With no controller reply at all, a full state queue still returns.
     * A queued press is delivered exactly once at the consuming pass. */
    int sockets[2];
    assert(socketpair(AF_UNIX, SOCK_SEQPACKET, 0, sockets) == 0);
    PcPassEvent ev = {.pass = 9};
    for (int i = 0; i < 10000; ++i) queue_input(sockets[0], "state", 5, &ev);
    assert(state_drops > 0 && presses_seen == 0);
    assert(send(sockets[1], "0 64 6", 6, 0) == 6);
    queue_input(sockets[0], "state", 5, &ev);
    queue_input(sockets[0], "state", 5, &ev);
    assert(presses_seen == 1);
    assert(send(sockets[1], "123 64 6", 8, 0) == 8);
    queue_input(sockets[0], "state", 5, &ev);
    assert(presses_seen == 2);
    close(sockets[0]); close(sockets[1]);
    return 0;
}
