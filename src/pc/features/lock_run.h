#ifndef PC_LOCK_RUN_H
#define PC_LOCK_RUN_H

/* 2.0: he runs while he is locked on (docs/design-2.0/controls.md, hook 5). On with the option Run and shoot, in control scheme 2.0 only.
 *
 * ONE RULE. While the lock-on button is held and a movement key too, he moves as the same keys move him without it: the game's own movement
 * actions run, and read the pad without the aim button. Beside them the aim stance's own step (Actor_action_aim_target) runs once a pass for
 * what it does to heading, aim pitch and camera: its target, its limits and its turn of 0x80 a pass. So on every pass the movement equals that of
 * a run without the button that has the same heading at the start of that pass. Exceptions: the pass's look does not turn him while there is a target.
 * A special weapon or the kick stops him, also one the game lets him fire on the run; its own push or recoil is the stance's.
 * The button let go in the stance takes the game's own one pass before he moves, as at any time.
 * Without a movement key he stands in the game's stance, which takes heading and pitch over as they are.
 *
 * Why not give the stance movement: speed, start and stop, steps, slopes, collision, doors and the animation are all in the movement actions. */
void pc_lock_run_set(int on);

#endif
