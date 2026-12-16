/* DATA-OK: synthetic file entries, destinations, positions and result bytes.
 * Model: main/game_80017618/Cd_read_buffer_start.s (228 bytes, no branch). With e = Cd_file_table[file]: Cd_callback_status = 1, D_80098B42 = 7, Cd_error_flags = 0,
 * Cd_state_ticks = 0 (word), Cd_drive_paused = 0, Cd_read_next_lba = e.lba; CdIntToPos(e.lba, Cd_read_loc); Cd_read_dest = the PS1 address of dest, Cd_read_bytes_left = e.size
 * (read after that call); CdReadyCallback(Cd_ready_cb_buffer); Cd_control_b_retry(2, Cd_read_loc, Cd_result); Cd_control_b_retry(6, NULL, Cd_result).
 * Each call's kind and arguments are checked in order, with the whole RAM at that moment; the callees' writes (the position, the result bytes) are
 * simulated in both images, and the whole RAM must equal the model's after the return. Model-only controls (each must differ from the asm model on at
 * least three cases): the busy byte 2, the state 6, the read command 7, the seek with a NULL position, the size taken from first4, the LBA from the size,
 * the destination stored after the callback, the error flags left alone. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void Cd_read_buffer_start(s32 file, u8 *dest);
void Cd_ready_cb_buffer(u8 intr, u8 *result);
#define TABLE 0x82CD0u
#define POS 0x98814u
#define RESULT 0x98A98u
#define NFLAW 8
#define WIN 0x98700u /* the window of the CD globals every call's snapshot holds (all the stores fall in it) */
#define WIN_SIZE 0x500u
enum { POSITION = 7301, READY, CONTROL };
typedef struct { int kind; long long a, b, c; u8 win[WIN_SIZE]; } Event;
typedef struct { Event e[4]; unsigned n; } Log;
static Log want, alt_log;
static unsigned cursor;
static u8 saved[PS1_RAM_SIZE], start_img[PS1_RAM_SIZE], expected[PS1_RAM_SIZE], alt[PS1_RAM_SIZE], position[4];
static void word(u8 *ram, unsigned o, u32 v) { memcpy(ram + o, &v, 4); }
static u32 readword(const u8 *ram, unsigned o) { u32 v; memcpy(&v, ram + o, 4); return v; }
static void event(Log *g, const u8 *ram, int k, long long a, long long b, long long c) {
    Event *e;
    FT_CHECK(g->n < 4);
    if (g->n >= 4) return;
    e = &g->e[g->n++];
    e->kind = k; e->a = a; e->b = b; e->c = c; memcpy(e->win, ram + WIN, WIN_SIZE);
}
static void observe(int k, long long a, long long b, long long c) {
    Event *e;
    FT_CHECK(cursor < want.n);
    if (cursor >= want.n) return;
    e = &want.e[cursor++];
    FT_CHECK(k == e->kind && a == e->a && b == e->b && c == e->c);
    FT_CHECK(memcmp(ps1ram + WIN, e->win, WIN_SIZE) == 0);
}
static void control_effect(u8 *ram, u8 cmd) { unsigned i; for (i = 0; i < 8; i++) ram[RESULT + i] = (u8)(0x40 + cmd * 3 + i); }
static long long hook(int k, long long a, long long b, long long c) {
    if (k == FTG_CD_POSITION) {
        u8 *p = (u8 *)(uintptr_t)b;
        FT_CHECK(p != NULL && c == 0);
        observe(POSITION, a, b, 0);
        if (p) memcpy(p, position, 4);
        return (long long)(uintptr_t)p;
    }
    FT_CHECK(k == FTG_CD_CONTROL_ALIAS);
    observe(CONTROL, a, b, c);
    control_effect(ps1ram, (u8)a);
    return 0;
}
static void ready(void (*cb)(u8, u8 *)) { observe(READY, (long long)(uintptr_t)cb, 0, 0); }
#define HP(o) ((long long)(uintptr_t)(ps1ram + (o)))
/* the asm on `ram`, logging its calls to `g`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *ram, Log *g, u32 file, u32 dest_off, unsigned flaw) {
    u32 e = TABLE + file * 12u; /* PS1-layout: 12-byte CdFileEntry */
    u32 lba = readword(ram, flaw == 6 ? e + 4 : e);
    u8 cmd = flaw == 3 ? 7 : 6;

    g->n = 0;
    /* PS1-layout: the CD globals' bytes 0x988C0, 0x98B42, 0x9896C and 0x98964 of the RAM image */
    ram[0x988C0] = flaw == 1 ? 2 : 1;
    ram[0x98B42] = flaw == 2 ? 6 : 7;
    if (flaw != 8) ram[0x9896C] = 0;
    word(ram, 0x98828, 0);
    ram[0x98964] = 0;
    word(ram, 0x98A7C, lba);
    event(g, ram, POSITION, (s32)lba, HP(POS), 0);
    memcpy(ram + POS, position, 4);
    if (flaw != 7) word(ram, 0x987A4, PS1_KSEG0_BASE + dest_off);
    word(ram, 0x9881C, readword(ram, flaw == 5 ? e + 8 : e + 4));
    event(g, ram, READY, (long long)(uintptr_t)Cd_ready_cb_buffer, 0, 0);
    if (flaw == 7) word(ram, 0x987A4, PS1_KSEG0_BASE + dest_off);
    event(g, ram, CONTROL, 2, flaw == 4 ? 0 : HP(POS), HP(RESULT));
    control_effect(ram, 2);
    event(g, ram, CONTROL, cmd, 0, HP(RESULT));
    control_effect(ram, cmd);
}
static int same_log(const Log *x, const Log *y) {
    unsigned i;
    if (x->n != y->n) return 0;
    for (i = 0; i < x->n; i++)
        if (x->e[i].kind != y->e[i].kind || x->e[i].a != y->e[i].a || x->e[i].b != y->e[i].b || x->e[i].c != y->e[i].c ||
            memcmp(x->e[i].win, y->e[i].win, WIN_SIZE) != 0)
            return 0;
    return 1;
}
void functest_Cd_read_buffer_start(void) {
    static const u32 files[] = {0, 1, 2, 77, 246, 247};
    static const u32 lbas[] = {0, 150, 0x12345, 0xFFFFFFFFu, 0x7FFFFFFFu};
    static const u32 dests[] = {0x10000, 0x150000, 0x1FF800, 0x1};
    unsigned f, l, d, r, i, flaw, seen[NFLAW + 1] = {0};
    FtGenHook *oldgen = ft_hook_solsw105;
    FtCdReadyHook *oldready = ft_hook_cdready;
    u32 s = 0x5C1CC7Cu;

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    ft_hook_solsw105 = hook;
    ft_hook_cdready = ready;
    for (f = 0; f < 6; f++) for (l = 0; l < 5; l++) for (d = 0; d < 4; d++) for (r = 0; r < 2; r++) {
        u32 e = TABLE + files[f] * 12u; /* PS1-layout */
        memcpy(start_img, saved, PS1_RAM_SIZE);
        for (i = 0; i < WIN_SIZE; i++) { s = s * 1664525u + 1013904223u; start_img[WIN + i] = (u8)(s >> 16); } /* the CD globals, random */
        if (r) for (i = 0; i < 0xBA0; i++) { s = s * 1664525u + 1013904223u; start_img[TABLE + i] = (u8)(s >> 16); } /* the whole table, random */
        word(start_img, e, lbas[l]);
        s = s * 1664525u + 1013904223u; word(start_img, e + 4, s);
        s = s * 1664525u + 1013904223u; word(start_img, e + 8, s ^ 0x5A5A5A5Au);
        for (i = 0; i < 4; i++) { s = s * 1664525u + 1013904223u; position[i] = (u8)(s >> 16); }
        memcpy(expected, start_img, PS1_RAM_SIZE);
        model(expected, &want, files[f], dests[d], 0);
        for (flaw = 1; flaw <= NFLAW; flaw++) {
            memcpy(alt, start_img, PS1_RAM_SIZE);
            model(alt, &alt_log, files[f], dests[d], flaw);
            if (!same_log(&want, &alt_log) || memcmp(alt, expected, PS1_RAM_SIZE) != 0) seen[flaw]++;
        }
        memcpy(ps1ram, start_img, PS1_RAM_SIZE);
        cursor = 0;
        Cd_read_buffer_start((s32)files[f], ps1ram + dests[d]);
        FT_CHECK(cursor == want.n && want.n == 4);
        FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
    }
    for (flaw = 1; flaw <= NFLAW; flaw++) FT_CHECK(seen[flaw] >= 3);
    ft_hook_solsw105 = oldgen;
    ft_hook_cdready = oldready;
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
}
