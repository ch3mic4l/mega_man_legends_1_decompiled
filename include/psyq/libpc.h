#ifndef PSYQ_LIBPC_H
#define PSYQ_LIBPC_H

#include "common.h"

/* Psy-Q LIBPC: the PCdrv calls of the development link (files of the host PC). The shipped game flow does not use them; the development loader
 * Thread_reload_current_program does. Written for this project from observed usage (docs/legal.md); only what the C code calls is declared. */

s32 PCopen(char *name, s32 flags, s32 perms);
s32 PCread(s32 fd, void *buf, s32 len);
s32 PCclose(s32 fd);

#endif
