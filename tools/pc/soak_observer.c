/* Link-only soak observer: the production player objects and APIs are unchanged. */
#define _GNU_SOURCE
#include "video.h"
#include "audio.h"
#include "clock.h"
#include "sound_clock.h"
#include "hooks.h"
#include "jev_link.h"
#include "pad_script.h"
#include "startscr.h"
#include "cd_image.h"
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/resource.h>
#include <unistd.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

extern s8 Game_stage;
extern u16 Card_screen_work;
enum { CORE, FRONTEND, CD_READ, IO_READ, IO_WRITE, PRESENT, CONTROL, PHASES };
static const char *names[] = {"core", "frontend", "cd_read", "read", "write", "present", "control"};
static uint64_t wall[PHASES], cpu_time[PHASES], stamp, cpu_stamp, runqueue0;
static int phase, schedfd = -1;
static uint64_t control_max, state_drops;
static _Thread_local int observe_thread;
static uint64_t ns(clockid_t id) {
    struct timespec t;
    clock_gettime(id, &t);
    return (uint64_t)t.tv_sec * 1000000000ULL + t.tv_nsec;
}
static struct rusage faults0;
static uint64_t io_max, io_max_cpu;
static const char *io_name = "none";
static int io_fd = -1;
static void note_io(const char *name, int fd, uint64_t start, uint64_t cpu_start) {
    uint64_t elapsed = ns(CLOCK_MONOTONIC)-start;
    if (elapsed > io_max) {
        io_max = elapsed; io_max_cpu = ns(CLOCK_THREAD_CPUTIME_ID)-cpu_start;
        io_name = name; io_fd = fd;
    }
}
static int enter(int next) {
    int old = phase;
    uint64_t w = ns(CLOCK_MONOTONIC), c = ns(CLOCK_THREAD_CPUTIME_ID);
    if (stamp) { wall[old] += w-stamp; cpu_time[old] += c-cpu_stamp; }
    stamp = w; cpu_stamp = c; phase = next;
    return old;
}
static uint64_t runqueue(void) {
    char text[160]; unsigned long long running, waiting;
    if (schedfd == -1) schedfd = open("/proc/thread-self/schedstat", O_RDONLY | O_CLOEXEC);
    ssize_t n = schedfd < 0 ? -1 : pread(schedfd, text, sizeof(text)-1, 0);
    if (n < 0) return 0;
    text[n] = 0;
    return sscanf(text, "%llu %llu", &running, &waiting) == 2 ? waiting : 0;
}
static PcVblankObserver frontend;
static void observe_frontend(u32 vblank) {
    int old = enter(FRONTEND);
    if (frontend) frontend(vblank);
    enter(old);
}
PcVblankObserver __real_pc_clock_set_vblank_observer(PcVblankObserver);
PcVblankObserver __wrap_pc_clock_set_vblank_observer(PcVblankObserver fn) {
    PcVblankObserver old = frontend;
    frontend = fn;
    __real_pc_clock_set_vblank_observer(fn ? observe_frontend : NULL);
    return old;
}
int __real_pc_cd_image_read(PcCdImage *, s32, u8 *, char *, size_t);
int __wrap_pc_cd_image_read(PcCdImage *image, s32 lba, u8 *out, char *err, size_t n) {
    int old = enter(CD_READ);
    int result = __real_pc_cd_image_read(image, lba, out, err, n);
    enter(old);
    return result;
}
void __real_pc_cardhost_flush(void);
void __wrap_pc_cardhost_flush(void) {
    int old = enter(IO_WRITE);
    __real_pc_cardhost_flush();
    enter(old);
}
/* Only the game thread contributes. SDL helper threads must not touch these
 * counters. Low-level calls catch the host card's internal flush_dirty path,
 * which does not call the public pc_cardhost_flush entry point. */
#define IO_WRAP(type, name, params, args, category, descriptor) \
    type __real_##name params; \
    type __wrap_##name params { \
        if (!observe_thread) return __real_##name args; \
        int old = enter(category); \
        uint64_t w = ns(CLOCK_MONOTONIC), c = ns(CLOCK_THREAD_CPUTIME_ID); \
        type result = __real_##name args; \
        int saved_errno = errno; \
        note_io(#name, descriptor, w, c); \
        enter(old); errno = saved_errno; return result; \
    }
IO_WRAP(ssize_t, read, (int fd, void *p, size_t n), (fd, p, n), IO_READ, fd)
IO_WRAP(ssize_t, pread, (int fd, void *p, size_t n, off_t at), (fd, p, n, at), IO_READ, fd)
IO_WRAP(ssize_t, write, (int fd, const void *p, size_t n), (fd, p, n), IO_WRITE, fd)
IO_WRAP(ssize_t, pwrite, (int fd, const void *p, size_t n, off_t at), (fd, p, n, at), IO_WRITE, fd)
IO_WRAP(int, fsync, (int fd), (fd), IO_WRITE, fd)
IO_WRAP(int, fdatasync, (int fd), (fd), IO_WRITE, fd)
IO_WRAP(int, renameat, (int a, const char *p, int b, const char *q), (a, p, b, q), IO_WRITE, a)
IO_WRAP(size_t, fread, (void *p, size_t size, size_t n, FILE *file), (p, size, n, file), IO_READ, fileno(file))
IO_WRAP(int, fseeko, (FILE *file, off_t offset, int whence), (file, offset, whence), IO_READ, fileno(file))
IO_WRAP(int, fseeko64, (FILE *file, off64_t offset, int whence), (file, offset, whence), IO_READ, fileno(file))
static void queue_input(int fd, const char *state, int length, const PcPassEvent *ev) {
    char packet[1280], err[256];
    unsigned target, mask, hold;
    int n;
    uint64_t start = ns(CLOCK_MONOTONIC);
    if (send(fd, state, length, MSG_NOSIGNAL | MSG_DONTWAIT) != length) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) exit(2);
        ++state_drops; /* State telemetry may drop; queued presses never do. */
    }
    for (int queued = 0; queued < 64; ++queued) {
        n = recv(fd, packet, sizeof(packet)-1, MSG_DONTWAIT);
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
        if (n <= 0) exit(2);
        packet[n] = 0;
        if (sscanf(packet, "%u %u %u", &target, &mask, &hold) != 3 || mask > 65535 || hold > 600) exit(2);
        if (target && target < ev->pass) { fprintf(stderr, "soak input: late queued press\n"); exit(2); }
        if (mask && pc_pad_script_add_pass(target ? target : ev->pass, mask, hold, err, sizeof(err))) {
            fprintf(stderr, "soak input: %s\n", err); exit(2);
        }
    }
    uint64_t elapsed = ns(CLOCK_MONOTONIC)-start;
    if (elapsed > control_max) control_max = elapsed;
}
void __real_pc_jev_top(const PcPassEvent *);
void __wrap_pc_jev_top(const PcPassEvent *ev) {
    observe_thread = 1;
    static int fd = -2;
    if (fd == -2) { const char *s = getenv("SOAK_CONTROL_FD"); fd = s ? atoi(s) : -1; }
    if (fd >= 0) {
        int old = enter(CONTROL);
        char state[1024], packet[1280];
        pc_jev_state_text(state, sizeof(state));
        int n = snprintf(packet, sizeof(packet), "pass=%u cd=%u since=%u main=%d step=%d screen=%u %s",
            ev->pass, ev->cd, ev->since, D_800C1B10[0], D_800C1B10[1], Card_screen_work, state);
        queue_input(fd, packet, n, ev);
        enter(old);
    }
    __real_pc_jev_top(ev);
}
static uint64_t previous_cpu;
static FILE *logfile;
static PcAudioOut *audio;
static uint64_t intervals[8192], count, total, previous, epoch, begin, frames0, sound0;
static uint64_t stalls, maximum;
static int compare(const void *a, const void *b) {
    uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;
    return (x > y) - (x < y);
}
PcVideo *__real_pc_video_open(int, int, char *, size_t);
PcVideo *__wrap_pc_video_open(int scale, int pace, char *err, size_t n) {
    PcVideo *v = __real_pc_video_open(scale, pace, err, n);
    if (v) pc_video_measure(v);
    const char *path = getenv("SOAK_METRICS");
    if (path && !logfile) {
        logfile = fopen(path, "wx");
        if (!logfile) { perror("soak metrics"); exit(2); }
        fprintf(logfile, "elapsed_s,intervals,mean_hz,p50_ms,p99_ms,max_ms,stalls50,heap_bytes,vblanks,sound_frames,drift_ppm,device,underruns,dropped,reanchors,control_max_ms,state_drops\n");
        fflush(logfile);
    }
    return v;
}
void __real_pc_audio_install(PcAudioOut *);
void __wrap_pc_audio_install(PcAudioOut *out) {
    audio = out;
    __real_pc_audio_install(out);
}
int __real_pc_video_present(PcVideo *, const u8 *, u32, u32, char *, size_t);
int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n) {
    int old = enter(PRESENT);
    int result = __real_pc_video_present(v, rgb, w, h, err, n);
    enter(old);
    PcVideoTiming t = pc_video_timing(v);
    uint64_t now = t.present_ns;
    struct timespec cpu;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &cpu);
    uint64_t cpu_now = (uint64_t)cpu.tv_sec * 1000000000ULL + cpu.tv_nsec;
    if (!begin) { begin = epoch = now; frames0 = pc_clock_vblanks(); sound0 = pc_sound_frames(); }
    if (previous && logfile) {
        uint64_t dt = now - previous;
        if (count == sizeof(intervals) / sizeof(*intervals)) { fputs("soak observer overflow\n", stderr); exit(2); }
        intervals[count++] = dt; total += dt;
        if (dt > maximum) maximum = dt;
        if (dt > 50000000) {
            ++stalls;
            fprintf(stderr, "soak stall elapsed=%.6f ms=%.6f cpu_ms=%.6f draw_ms=%.6f wait_ms=%.6f pass=%u stage=%d vblank=%u\n",
                (now-begin)/1e9, dt/1e6, (cpu_now-previous_cpu)/1e6, t.draw_ns/1e6, t.wait_ns/1e6,
                pc_hooks_frames_completed(), (int)Game_stage, pc_clock_vblanks());
            uint64_t rq = runqueue();
            fprintf(stderr, "soak phases runqueue_ms=%.6f", (rq-runqueue0)/1e6);
            for (int i = 0; i < PHASES; ++i)
                fprintf(stderr, " %s_wall_ms=%.6f %s_cpu_ms=%.6f %s_offcpu_ms=%.6f",
                    names[i], wall[i]/1e6, names[i], cpu_time[i]/1e6, names[i],
                    wall[i] > cpu_time[i] ? (wall[i]-cpu_time[i])/1e6 : 0);
            fputc('\n', stderr);
            struct rusage faults;
            getrusage(RUSAGE_THREAD, &faults);
            char link[64], path[512] = "unavailable";
            snprintf(link, sizeof(link), "/proc/self/fd/%d", io_fd);
            ssize_t length = readlink(link, path, sizeof(path)-1);
            if (length >= 0) path[length] = 0;
            fprintf(stderr, "soak blocking call=%s wall_ms=%.6f cpu_ms=%.6f fd=%d path=%s minor_faults=%ld major_faults=%ld\n",
                io_name, io_max/1e6, io_max_cpu/1e6, io_fd, path,
                faults.ru_minflt-faults0.ru_minflt, faults.ru_majflt-faults0.ru_majflt);
        }
        if (now - epoch >= 60000000000ULL) {
            struct mallinfo2 heap = mallinfo2();
            PcAudioStats a = pc_audio_stats(audio);
            uint64_t frames = pc_clock_vblanks(), sound = pc_sound_frames();
            double expected = (frames - frames0) * 735.0;
            qsort(intervals, count, sizeof(*intervals), compare);
            fprintf(logfile, "%.6f,%llu,%.9f,%.6f,%.6f,%.6f,%llu,%zu,%llu,%llu,%.6f,%d,%llu,%llu,%u,%.6f,%llu\n",
                (now-begin)/1e9, (unsigned long long)count, count*1e9/total,
                intervals[(count-1)/2]/1e6, intervals[((count*99+99)/100)-1]/1e6, maximum/1e6,
                (unsigned long long)stalls, heap.uordblks+heap.hblkhd,
                (unsigned long long)frames, (unsigned long long)sound,
                expected ? ((sound-sound0)-expected)/expected*1e6 : 0, a.device,
                (unsigned long long)a.underruns, (unsigned long long)a.dropped, t.reanchors, control_max/1e6, (unsigned long long)state_drops);
            fflush(logfile);
            epoch = now; count = total = maximum = stalls = control_max = state_drops = 0;
        }
    }
    previous = now; previous_cpu = cpu_now;
    io_max = io_max_cpu = 0; io_name = "none"; io_fd = -1;
    getrusage(RUSAGE_THREAD, &faults0);
    runqueue0 = runqueue();
    for (int i = 0; i < PHASES; ++i) wall[i] = cpu_time[i] = 0;
    stamp = ns(CLOCK_MONOTONIC); cpu_stamp = ns(CLOCK_THREAD_CPUTIME_ID);
    return result;
}
