#ifndef PC_FAST_LOADING_TRANSITION_H
#define PC_FAST_LOADING_TRANSITION_H

/* The game thread owns both the requested setting and the current load. */
int pc_fast_card_delay(int active);
void pc_fast_loading_restore(int restoring);
void pc_fast_loading_pass(int state, int stage);
int pc_fast_loading_skip(void);

#endif
