#ifndef PC_CD_PBP_H
#define PC_CD_PBP_H

#include "cd_image.h"

typedef struct PcPbp PcPbp;

PcPbp *pc_pbp_open(const char *path, u32 *sectors, char *err, size_t size);
void pc_pbp_close(PcPbp *pbp);
int pc_pbp_read(PcPbp *pbp, u32 lba, u8 *out, char *err, size_t size);

#endif
