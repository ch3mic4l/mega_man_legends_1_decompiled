#ifndef PLAYERPOS_H
#define PLAYERPOS_H

/* The player record's position halfwords (x, y, z) and the copy the camera compares them with. One declaration for every unit (main and
 * the stage overlays): the PC build links them as one object each. A consumer that needs another width or signedness casts at the use
 * (PS1-layout: the pair C4/C6 and DC/DE are read as one word). Outside the gp window: [] keeps lui addressing. */
extern s16 Player_work_pos[], D_800B51C6[], D_800B51C8[];
extern s16 Player_work_pos2[], D_800B51DE[], D_800B51E0[];

/* PLAYER_POS_SVECTOR(): the player position as the `SVECTOR *` the vector routines take (Bearing_step_yaw, Bearing_between_svec): the three
 * position halfwords Player_work_pos, D_800B51C6 and D_800B51C8 and the record's pad halfword after them are Player_work + 0x14..0x1B, the eight bytes of one
 * SVECTOR, and the original passes that address as it is (lui/addiu of Player_work_pos). The one place that holds the cast, the same in the
 * PS1 and the PC build (the four halfwords are adjacent in both), so a body names the view and does not cast the symbol by hand (user
 * ruling DE2-Q1 (b), 2026-12-01; docs/hard/hard-m7-de2acc1.md). Not a ps1-split macro: its two builds do not differ. The file that uses
 * it includes the SVECTOR type (psyq/libgte.h). */
#define PLAYER_POS_SVECTOR() ((SVECTOR *)Player_work_pos)

#endif
