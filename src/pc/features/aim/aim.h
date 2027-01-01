#ifndef PC_FEATURES_AIM_H
#define PC_FEATURES_AIM_H

#include "common.h"

/* 2.0 mouse and right-stick aim (docs/design-2.0/controls.md, option B, hooks 1 to 3; docs/pc-port/clock-and-pad.md, "2.0 aim"). Off by default; while
 * it is off every hook returns at once and the game runs as it always did.
 *
 * The look of a pass (src/pc/features/input/) turns Mega Man and moves the 2.0 aim pitch, a value this file keeps: the game's own pitch
 * field (+0x108 of the player record) is zeroed by the game in several places and is only a copy of it in the aim stance. Shots take the
 * 2.0 pitch, standing and walking. The game's lock-on runs only while the lock-on button (the game's L2 action, +0x13E) is held, or while a
 * gamepad holds the stance's own button (R2, +0x140), which locks on as in the original. A gamepad's press of either
 * button also levels the 2.0 pitch, as the original's stance starts level: no crosshair shows what the stick left it at
 * once he has not aimed for a second. While the lock-on follows a target, shots and crosshair take the game's pitch, which starts from level; the 2.0 pitch stays the player's own, and is the
 * shots' again afterwards (a gamepad's lock keeps it level). */

/* The option: 1 turns the scheme on. Each change sets the 2.0 pitch to 0 and starts with no look pending. */
void pc_aim_set(int on);
int pc_aim_on(void);
/* 1 when the game read the pad for the player in the pass that just ended (asked before pc_aim_pass): the look reached him, he was steered.
 * 0 in a scene, a text box, a menu, a demo, and with the scheme off. */
int pc_aim_steered(void);

/* Once at the top of each pass of the game loop, BEFORE pc_input_pass: it closes the last pass. That pass's look reached Mega Man only if
 * the game read the pad for him (PC_HOOK(player_input)); a scene, a menu or a text box that did not read it lost it, and the fraction of a
 * unit the input layer kept from it is dropped here (pc_input_look_restart), before the input layer takes the new pass's look. */
void pc_aim_pass(void);

/* The handlers: pc_game installs them (pc_hooks_set_aim, src/pc/runtime/hooks.h) and the PC_HOOK lines of src/main/actor_actions.c,
 * camera.c and game_states.c reach them through hooks.c. `rec` is the player's record. */
void pc_aim_player_input(void *rec);            /* hook 1: the pad's input was copied into the record */
void pc_aim_stance_pitch(void *rec, int lock_on); /* hook 1b: before the aim stance hands its pitch to the camera */
int pc_aim_shot_pitch(int *pitch);              /* hook 2: 1 and the shot's pitch, or 0 for the game's own */
int pc_aim_manual(void *rec, int *manual);      /* hook 3: 1 and the answer, or 0 for the game's own */
int pc_aim_lock_held(void *rec);                /* 1 while the player holds the lock-on in the stance's button: what hook 3 answers, without its effects */
void pc_aim_player_placed(void *rec);           /* the player was put at a spawn point: the 2.0 pitch starts at 0 */

/* The 2.0 aim pitch, in the game's units (4096 a turn), -0x200 (up) .. 0x200 (down), the game's own manual limits and
 * direction: the player's own, also during a lock. */
s32 pc_aim_pitch(void);

/* The crosshair: where a shot fired now goes. `shown` is 1 only while the scheme is on, the game read the pad for Mega Man in the last pass
 * (no scene, menu or text box) and one of the two looks:
 *   - the mouse is what looks (pc_input_look_mouse: the last pass with any look had mouse motion): always, as before the stick had one;
 *   - else, with a gamepad open (pc_input_stick_there), WHILE HE AIMS: in the last pass, or in one of the 30 passes before it (one second: it
 *     does not blink between two moves), the game read the pad for him and the right stick was out of its dead zone (pc_input_look_stick), or
 *     he stood in the aim stance (his action 0x0E), or the lock-on followed a target (also running, lock_run.h), or a weapon's action ran (+0x174 & 0xC0: he fires). Every pass of the game loop counts
 *     for the 30, those of a menu, a text or a scene too. Walking, jumping and turning with the buttons do not show it.
 * The option switched (pc_aim_set) forgets that he aimed. Without a gamepad nothing has changed: the mouse's rule alone. yaw and pitch are the rotation a shot is launched with: his
 * heading at the time of the call, so after every turn the game itself gave him in the pass (lock-on, quick turn), and the pitch hook 2
 * answers (the lock-on's while it follows a target). Ask after the pass's update, as the draw does. Drawing it is the overlay layer's (m7-overlay20a). */
typedef struct {
    int shown;
    s32 yaw, pitch;
} PcAimCrosshair;
void pc_aim_crosshair(PcAimCrosshair *out);

#endif /* PC_FEATURES_AIM_H */
