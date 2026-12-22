#ifndef PC_FSR1_SDL_H
#define PC_FSR1_SDL_H

#include "../features/fsr1/fsr1.h"

#include <SDL3/SDL.h>

/* FSR 1 in the window (../features/fsr1/fsr1.h). */
typedef struct PcFsr1Sdl PcFsr1Sdl;

/* Draws the picture rgb[w * h * 3] through FSR 1 where the renderer's logical presentation puts it, one filtered pixel per window pixel.
 * False, with nothing drawn, when the option is off, the picture is not enlarged or it cannot run: the caller then draws as ever. *s
 * starts as NULL; it is made when the option goes on and freed when it goes off. */
bool pc_fsr1_sdl_draw(PcFsr1Sdl **s, SDL_Renderer *renderer, const u8 *rgb, int w, int h);
void pc_fsr1_sdl_free(PcFsr1Sdl **s);

#endif
