#ifndef PC_KEY_NAMES_H
#define PC_KEY_NAMES_H

#include "glyphs.h"

void pc_key_names_install(void);
/* NULL while the original page or controller pictures are in use. */
const Glyph *pc_key_names(void);

#endif
