/* The memory cards' host side in the Windows build (docs/pc-windows.md): not yet ported. src/pc/card/card_host.c pins each card's
 * directory with openat/O_NOFOLLOW, locks it with flock and blocks the termination signals around a write-back; none of that exists in
 * MinGW's CRT, and the Windows equivalents (CreateFile handles relative to a directory handle, LockFileEx, a console control handler)
 * are an M11 task. Until then a file card is refused at planning with one message (the game runs with `--no-card1`), and everything
 * else answers "no card". */
#include "card_host.h"

#include <stdio.h>

static const char NOT_YET[] = "memory card files are not supported in the Windows build yet (M11); run with --no-card1";

static int refuse(char *err, size_t err_size) {
    if (err != NULL && err_size != 0) {
        snprintf(err, err_size, "%s", NOT_YET);
    }
    return -1;
}

int pc_cardhost_default_path(char *out, size_t size, char *err, size_t err_size) {
    (void)out;
    (void)size;
    return refuse(err, err_size);
}

int pc_cardhost_plan(uint32_t slot, const char *path, int scratch, char *err, size_t err_size) {
    (void)slot;
    (void)path;
    (void)scratch;
    return refuse(err, err_size);
}

int pc_cardhost_plan_new(uint32_t slot, const char *root, const char *subdir, const char *name, char *err, size_t err_size) {
    (void)slot;
    (void)root;
    (void)subdir;
    (void)name;
    return refuse(err, err_size);
}

int pc_cardhost_seed_new(uint32_t slot, const char *path, char *err, size_t err_size) {
    (void)slot;
    (void)path;
    return refuse(err, err_size);
}

int pc_cardhost_reserved(PcOutName *out, int max) {
    (void)out;
    (void)max;
    return 0;
}

int pc_cardhost_commit(char *err, size_t err_size) {
    (void)err;
    (void)err_size;
    return 0;
}

int pc_cardhost_open(uint32_t slot, const char *path, int scratch, char *err, size_t err_size) {
    (void)slot;
    (void)path;
    (void)scratch;
    return refuse(err, err_size);
}

void pc_cardhost_install(void) {
}

void pc_cardhost_flush(void) {
}

void pc_cardhost_finalize(void) {
}

void pc_cardhost_close_all(void) {
}

int pc_cardhost_is_open(uint32_t slot) {
    (void)slot;
    return 0;
}

const uint8_t *pc_cardhost_image(uint32_t slot) {
    (void)slot;
    return NULL;
}

const char *pc_cardhost_path(uint32_t slot) {
    (void)slot;
    return "";
}

int pc_cardhost_is_scratch(uint32_t slot) {
    (void)slot;
    return 0;
}

int pc_cardhost_is_dirty(uint32_t slot) {
    (void)slot;
    return 0;
}

uint32_t pc_cardhost_writes(uint32_t slot) {
    (void)slot;
    return 0;
}

uint32_t pc_cardhost_discarded(uint32_t slot) {
    (void)slot;
    return 0;
}

void pc_cardhost_set_step_hook(void (*hook)(int step)) {
    (void)hook;
}

void pc_cardhost_set_point_hook(void (*hook)(const char *point)) {
    (void)hook;
}

int pc_cardhost_in_signal_handler(void) {
    return 0;
}
