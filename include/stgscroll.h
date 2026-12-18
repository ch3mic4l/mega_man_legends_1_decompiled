#ifndef STGSCROLL_H
#define STGSCROLL_H

/* Main's scroll word (a 16.16 value; the stage overlays add to it too). One declaration for every unit: the PC build links the
 * overlays' references and main's as one object. [] keeps lui addressing (the [] ruling). */
extern s32 Camera_motion_pos_y[];

#endif
