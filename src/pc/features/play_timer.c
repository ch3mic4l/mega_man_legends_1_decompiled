#include <inttypes.h>
#include "play_timer.h"

#include <stdio.h>

/* Never use game memory as scratch. The pending read is separate because
 * the game still has to check its own checksum before it restores a slot. */
static struct {
    uint64_t (*now)(void);
    uint64_t last;
    Card20Extra current, saved, pending;
    int playing, loading, finished;
} timer;


void pc_timer_init(uint64_t (*clock_ms)(void)) {
    timer.now = clock_ms;
    timer.current = timer.saved = timer.pending = (Card20Extra){0};
    timer.playing = timer.loading = timer.finished = 0;
    timer.last = 0;
}

int pc_timer_playing(void) { return timer.playing; }
int pc_timer_finished(void) { return timer.finished; }

Card20Extra pc_timer_read(void) {
    if (timer.now && timer.playing && !timer.loading && !timer.finished) {
        uint64_t now = timer.now();
        uint64_t delta = now - timer.last;
        if (now >= timer.last) {
            uint64_t room = UINT64_MAX - timer.current.milliseconds;
            timer.current.milliseconds += delta > room ? room : delta;
        }
        timer.last = now;
    }
    return timer.current;
}

void pc_timer_format(char *text, size_t size, Card20Extra value) {
    uint64_t seconds = value.milliseconds / 1000;
    snprintf(text, size, "%02" PRIu64 ":%02" PRIu64 ":%02" PRIu64, seconds / 3600, seconds / 60 % 60, seconds % 60);
}

void pc_timer_stage(const uint8_t *image, const uint8_t *block) {
    if (!timer.now) return;
    if (block && card20_read(block, &timer.pending)) {
        timer.pending.flags &= CARD20_IMPORTED;
    } else {
        const uint8_t *p = image + 0x180;
        uint64_t passes = p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
        timer.pending = (Card20Extra){CARD20_IMPORTED, passes * 1000 / 30};
    }
}

void pc_hook_timer_start(int restore) {
    /* The full restore byte marks the title intro and attract demo with bit 7. */
    if (!timer.now || (restore & 0x80)) return;
    timer.current = timer.saved = (restore & 1) ? timer.pending : (Card20Extra){0};
    timer.pending = (Card20Extra){0};
    timer.last = timer.now();
    timer.playing = 1;
    timer.finished = 0;
}

static void set_load(int mask, int busy) {
    int next = busy ? timer.loading | mask : timer.loading & ~mask;
    if (!timer.now) return;
    if (!timer.loading && next) pc_timer_read();
    if (timer.loading && !next) timer.last = timer.now();
    timer.loading = next;
}

void pc_hook_timer_loading(int busy) { set_load(1, busy); }
void pc_hook_timer_file(int busy) { set_load(2, busy); }

int pc_timer_save(Card20Extra *out) {
    if (!timer.now || !timer.playing) return 0;
    *out = timer.saved = pc_timer_read();
    return 1;
}

void pc_hook_timer_quit(void) {
    timer.current = timer.saved;
    timer.playing = timer.finished = 0;
}

void pc_hook_clear_time_screen(void) {
    pc_timer_read();
    timer.finished = 1;
}
