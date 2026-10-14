/* Tag words for the functests' independent models and doubles (convention C6: no link arithmetic of their own): a tag word is made and changed on a local temporary through the libgpu
 * accessors (setaddr/getaddr, setlen), and the finished word is copied into the image. `to` is the PS1 address of the next primitive; the link is its low 24 bits, the physical address (the
 * arena offset on the PC, the same for ps1ram). No game data. */
#ifndef TAGWORD_H
#define TAGWORD_H

#include "psyq/libgpu.h"

#define TW_UNUSED __attribute__((unused))

/* a tag word of len words that links to `to` */
TW_UNUSED static u32 tw_make(u32 len, u32 to) {
    u32 w = 0;

    setaddr(&w, to);
    setlen(&w, len);
    return w;
}

/* the tag word w with its link replaced by the link of the tag word `src` (the length stays) */
TW_UNUSED static u32 tw_relink(u32 w, u32 src) {
    setaddr(&w, getaddr(&src));
    return w;
}

/* the tag word w with its link replaced by the one to the PS1 address `to` (the length stays) */
TW_UNUSED static u32 tw_link_to(u32 w, u32 to) {
    setaddr(&w, to);
    return w;
}

#endif
