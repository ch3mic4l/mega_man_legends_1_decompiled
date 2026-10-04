#ifndef PLAYERPOS_H
#define PLAYERPOS_H

/* The player record's position halfwords (x, y, z) and the copy the camera compares them with. One declaration for every unit (main and
 * the stage overlays): the PC build links them as one object each. A consumer that needs another width or signedness casts at the use
 * (PS1-layout: the pair C4/C6 and DC/DE are read as one word). Outside the gp window: [] keeps lui addressing. */
extern s16 D_800B51C4[], D_800B51C6[], D_800B51C8[];
extern s16 D_800B51DC[], D_800B51DE[], D_800B51E0[];

#endif
