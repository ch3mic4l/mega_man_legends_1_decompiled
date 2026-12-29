#ifndef PC_FSR1_H
#define PC_FSR1_H

#include "common.h"

#include <stddef.h>

/* `graphics.upscaler=fsr1` (../options/option_table.h): AMD's FidelityFX Super Resolution 1 over the finished picture, on the CPU
 * (docs/pc-port/fsr-1.md, "FSR 1"). EASU enlarges the picture along its edges, RCAS sharpens the result. No SDL here: the window's side is
 * ../../sdl/fsr1_sdl.h. */

/* 1 when the option asks for it. */
int pc_fsr1_on(void);
/* Before the options come into force: the row is greyed while a refusal stands. */
void pc_fsr1_install(void);
/* Why it cannot run now, as shown in the option's row; NULL: it can. */
void pc_fsr1_refuse(const char *reason);

typedef struct PcFsr1 PcFsr1;

/* A filter from in_w x in_h to out_w x out_h, for `workers` threads at once. NULL when out of memory. */
PcFsr1 *pc_fsr1_new(int in_w, int in_h, int out_w, int out_h, int workers);
/* Takes in the picture rgb[in_w * in_h * 3]. */
void pc_fsr1_picture(PcFsr1 *f, const u8 *rgb);
/* Writes the rows first..end-1 of the result (0xFFRRGGBB words) into the picture at `out`. Several threads may do so at once, each with
 * its own `worker` (0..workers-1). */
void pc_fsr1_rows(PcFsr1 *f, int worker, int first, int end, void *out, size_t pitch);
void pc_fsr1_free(PcFsr1 *f);

#endif
