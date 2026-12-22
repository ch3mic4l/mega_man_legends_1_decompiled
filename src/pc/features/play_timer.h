#ifndef PC_PLAY_TIMER_H
#define PC_PLAY_TIMER_H

#include "../card/card20.h"
#include "pc_hooks.h"

/* A null millisecond clock disables timing. All calls run on the game thread. */
void pc_timer_init(uint64_t (*clock_ms)(void));
void pc_timer_stage(const uint8_t *image, const uint8_t *block);
int pc_timer_save(Card20Extra *out);
int pc_timer_playing(void);
int pc_timer_finished(void);
Card20Extra pc_timer_read(void);
void pc_timer_format(char *text, size_t size, Card20Extra value);

#endif
