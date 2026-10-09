#ifndef OVL_SHLREC_H
#define OVL_SHLREC_H

/* Partial overlay of the SHL caller's record that the effect spawners read (PS1-layout: offsets in the comments; the total
 * size and the other fields are unknown, so there is no PS1_LAYOUT). The bytes at 0x01 and 0x02 and the halfwords at 0x14,
 * 0x16 and 0x18 are seen so far; the halfwords are read as unsigned. */
typedef struct {
    u8 pad0;
    u8 b1;          /* 0x01 */
    u8 b2;          /* 0x02 */
    u8 pad3[0x11];
    u16 h14;        /* 0x14 */
    u16 h16;        /* 0x16 */
    u16 h18;        /* 0x18 */
} ShlSrc;

#endif /* OVL_SHLREC_H */
