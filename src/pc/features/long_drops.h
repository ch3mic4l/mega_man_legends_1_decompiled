#ifndef PC_LONG_DROPS_H
#define PC_LONG_DROPS_H

/* 2.0 "Drops last longer" (the option row game.long_drops; docs/pc-port/extern-object-bounds-and-decl-vs-decl-alias-hazards-m7-pcbounds1-r1-m7-pcbounds1fix-r1.md, "Drops last longer"): a drop that has come to rest lies
 * 300 passes and blinks twice its 30 to 37, not 150 and once. The hooks are in include/pc_hooks.h. */

#include <stdio.h>

/* Developer (pc_game --drop-trace FILE): one line per pass with a drop in the pool, and a closing line with the pool's highest use, how
 * often the pool was full and how often a drop gave way. The lines are read from game memory: they do not know whether the option is on. */
void pc_long_drops_trace(FILE *file);
/* Developer (pc_game --drop-spray PASS:SPEC[:DX]): at the top of pass PASS the game's Stage_pickup_spray runs with SPEC (its packed
 * counts and type rows) DX units beside the player. Returns -1 when the list (64) is full. */
int pc_long_drops_spray(unsigned pass, unsigned spec, int dx);
/* Developer (pc_game --drop-switch PASS:on|off): the option changed at the top of pass PASS, as a player changes it while playing.
 * Returns -1 when the list (8) is full. pc_long_drops_switch_at_scene (PC_DROP_SWITCH_SCENE=1): on at the first pass in which a scene
 * runs while a drop lies or blinks. */
int pc_long_drops_switch(unsigned pass, int on);
void pc_long_drops_switch_at_scene(void);
/* Once per pass, at its top; `vblanks` is the clock's count of vblanks so far (the time a player sees). */
void pc_long_drops_pass(unsigned pass, unsigned vblanks);
/* Writes the trace's closing line and closes the file. Returns -1 when a write failed (the trace is then not whole). */
int pc_long_drops_trace_end(void);

#endif
