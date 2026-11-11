/* Link-only soak observer: the production player objects and APIs are unchanged. */
#define _GNU_SOURCE
#include "video.h"
#include "audio.h"
#include "clock.h"
#include "sound_clock.h"
#include "hooks.h"
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

extern s8 Game_stage;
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
        fprintf(logfile, "elapsed_s,intervals,mean_hz,p50_ms,p99_ms,max_ms,stalls50,heap_bytes,vblanks,sound_frames,drift_ppm,device,underruns,dropped,reanchors\n");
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
    int result = __real_pc_video_present(v, rgb, w, h, err, n);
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
        }
        if (now - epoch >= 60000000000ULL) {
            struct mallinfo2 heap = mallinfo2();
            PcAudioStats a = pc_audio_stats(audio);
            uint64_t frames = pc_clock_vblanks(), sound = pc_sound_frames();
            double expected = (frames - frames0) * 735.0;
            qsort(intervals, count, sizeof(*intervals), compare);
            fprintf(logfile, "%.6f,%llu,%.9f,%.6f,%.6f,%.6f,%llu,%zu,%llu,%llu,%.6f,%d,%llu,%llu,%u\n",
                (now-begin)/1e9, (unsigned long long)count, count*1e9/total,
                intervals[(count-1)/2]/1e6, intervals[((count*99+99)/100)-1]/1e6, maximum/1e6,
                (unsigned long long)stalls, heap.uordblks+heap.hblkhd,
                (unsigned long long)frames, (unsigned long long)sound,
                expected ? ((sound-sound0)-expected)/expected*1e6 : 0, a.device,
                (unsigned long long)a.underruns, (unsigned long long)a.dropped, t.reanchors);
            fflush(logfile);
            epoch = now; count = total = maximum = stalls = 0;
        }
    }
    previous = now; previous_cpu = cpu_now;
    return result;
}
