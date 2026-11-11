/* pc_game --spu-snaps (D9 S20): the reverb work area at listed vblanks, for the comparison with recording R3 (spu_snap.h). */
#include "spu_snap.h"

#include "clock.h"
#include "outpath.h"
#include "sound_clock.h"
#include "spu.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

static u32 wanted[PC_SPU_SNAP_MAX];
static int nwanted, written, failed, have_dir;
static char out_dir[PATH_MAX];
static u8 area[PC_SPU_RAM_SIZE];

int pc_spu_snap_parse(const char *list, char *err, size_t err_size) {
    const char *p = list;

    while (*p != '\0') {
        char *end;
        unsigned long lo = strtoul(p, &end, 10), hi = lo;

        if (end == p) {
            snprintf(err, err_size, "--spu-snaps: '%s' is not a list of vblanks (A,B-C)", list);
            return -1;
        }
        p = end;
        if (*p == '-') {
            p++;
            hi = strtoul(p, &end, 10);
            if (end == p || hi < lo) {
                snprintf(err, err_size, "--spu-snaps: bad range in '%s'", list);
                return -1;
            }
            p = end;
        }
        if (hi - lo >= (unsigned long)(PC_SPU_SNAP_MAX - nwanted) || hi > 0xFFFFFFFFul) {
            snprintf(err, err_size, "--spu-snaps: more than %d vblanks", PC_SPU_SNAP_MAX);
            return -1;
        }
        for (; lo <= hi; lo++) {
            wanted[nwanted++] = (u32)lo;
        }
        if (*p == ',') {
            p++;
        } else if (*p != '\0') {
            snprintf(err, err_size, "--spu-snaps: '%s' is not a list of vblanks (A,B-C)", list);
            return -1;
        }
    }
    return 0;
}

int pc_spu_snap_dir(const char *root, const char *dir, char *err, size_t err_size) {
    if (pc_out_confine_dir(root, dir, out_dir, sizeof(out_dir), err, err_size) != 0) {
        return -1;
    }
    have_dir = 1;
    return 0;
}

static FILE *open_out(const char *name, char *err, size_t err_size) {
    char path[PATH_MAX];

    if (pc_out_join(path, sizeof(path), out_dir, name) != 0) {
        snprintf(err, err_size, "--spu-snaps: the path of %s is too long", name);
        return NULL;
    }
    return pc_out_open(path, err, err_size);
}

static FILE *open_index(void) {
    char path[PATH_MAX], err[256];

    if (pc_out_join(path, sizeof(path), out_dir, "snaps.txt") != 0) {
        return NULL;
    }
    return pc_out_open_keep(path, err, sizeof(err));
}

static void snap(void) {
    u32 v = pc_clock_vblanks(), base, cur, frame;
    char name[64], err[256];
    FILE *f;
    int i, hit = 0;

    if (failed) {
        return;
    }
    for (i = 0; i < nwanted; i++) {
        if (wanted[i] == v) {
            hit = 1;
            wanted[i] = 0xFFFFFFFFu;                /* one snapshot per vblank, the first tick of it */
        }
    }
    if (!hit) {
        return;
    }
    pc_spu_reverb_position(&base, &cur, &frame);
    snprintf(name, sizeof(name), "spuram-%u.bin", v);
    if ((f = open_out(name, err, sizeof(err))) == NULL || pc_spu_read(base, area, PC_SPU_RAM_SIZE - base) != 0 ||
        fwrite(area, 1, PC_SPU_RAM_SIZE - base, f) != PC_SPU_RAM_SIZE - base) {
        fprintf(stderr, "pc_game: --spu-snaps: %s: %s\n", name, f == NULL ? err : "short read or write");
        failed = 1;
    }
    if (f != NULL && fclose(f) != 0) {
        failed = 1;
    }
    if (!failed && (f = open_index()) != NULL) {
        fseek(f, 0, SEEK_END);
        fprintf(f, "snap %u base=0x%05x cur=0x%05x frame=%u vlout=0x%04x vrout=0x%04x eon=0x%06x spucnt=0x%04x mbase=0x%04x\n", v,
                base, cur, frame, pc_spu_reverb_reg_read(PC_SPU_REG_VLOUT), pc_spu_reverb_reg_read(PC_SPU_REG_VROUT),
                pc_spu_reverb_get().on_mask, pc_spu_reverb_reg_read(PC_SPU_REG_SPUCNT), pc_spu_reverb_reg_read(PC_SPU_REG_MBASE));
        if (fclose(f) != 0) {
            failed = 1;
        }
    } else if (!failed) {
        failed = 1;
    }
    if (!failed) {
        written++;
    }
}

int pc_spu_snap_install(char *err, size_t err_size) {
    FILE *f;

    if (nwanted == 0) {
        return 0;
    }
    if (!have_dir) {
        snprintf(err, err_size, "--spu-snaps needs its directory");
        return -1;
    }
    if ((f = open_out("snaps.txt", err, err_size)) == NULL) {
        return -1;
    }
    fclose(f);
    pc_sound_set_tick_observer(snap);
    return 0;
}

int pc_spu_snap_written(void) {
    return written;
}

int pc_spu_snap_failed(void) {
    return failed;
}

int pc_spu_snap_wanted(void) {
    return nwanted > 0;
}
