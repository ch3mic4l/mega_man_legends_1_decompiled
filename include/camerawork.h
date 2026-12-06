#ifndef CAMERAWORK_H
#define CAMERAWORK_H

#include "ps1ptr.h"

typedef struct {
    s32 w[4];
} Vec16; /* the camera block's 16-byte vectors */
PS1_LAYOUT(Vec16, 16);
/* The scene camera block at Camera_work; named fields are used by its startup paths. follow_state (+5): the state byte Camera_scene_step switches
 * on (0..6), set to 0, 4 or 6 by the queued commands of Camera_run_queued_command. f0B and f18: named for the word clears of
 * Camera_scene_reset (the original's `sw` at +8 covers f0B, another clears +0x18); nothing else in src/main/game_80037534.c reads them. */
typedef struct {
    u8 f00; s8 mode; u8 f02, f03, f04, follow_state, lock, f07, state; s8 transition, ticks; u8 f0B;
    s32 followDistance, heading, cameraDistance, f18, f1C, f20;
    s32 f24, yaw, f2C, f30, f34, f38;
    s32 distance, goal, f44; Vec16 home; u8 pad58[4];
    s32 height; u8 pad60[8]; Vec16 position, f78;
    Vec16 target; s32 f98, f9C, fA0; u8 padA4[0x3C]; u32 fE0; /* fE0: the followed object's address (PS1_P) */
} CameraWork;
PS1_LAYOUT(CameraWork, 0xE4);
/* The camera block, and Camera_saved_work, the copy that Camera_run_queued_command's commands 3 and 4 save it to and restore it from (0xE4 bytes;
 * the 16-word table D_8009A55C follows it). Its byte-offset users in src/main/game_80037534.c are PS1-layout and address the block through &Camera_work. */
extern CameraWork Camera_work, Camera_saved_work;

#endif
