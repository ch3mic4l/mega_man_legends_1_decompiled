#ifndef PC_FAST_LOADING_TRANSITION_H
#define PC_FAST_LOADING_TRANSITION_H

/* The game thread owns both the requested setting and the current load. */
void pc_fast_loading_set(int on);
void pc_fast_loading_pass(int state, int stage);
int pc_fast_loading_skip(void);

#endif
