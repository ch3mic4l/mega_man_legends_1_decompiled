"""Real shots at real targets against the sight (docs/pc-port/clock-and-pad.md, "2.0 aim").

Run in a disposable MJS game-data checkout after configuring pc_game. The
replay copy steers the mouse at the nearest target the game has registered,
keeps the player alive and fires; the game launches and ends every shot.
"""
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import gzip
import hashlib
import inspect
import math
import os
from pathlib import Path
import re
import subprocess
import sys
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parent))
import crosshair as base
import redux_frame
import stage_spawns

LOGS = base.BUILD / "foes"
KEEP = JUDGE = None   # --keep DIR: every log of a run is also kept there; --judge DIR: the kept logs are judged again, no game runs
OLD = False   # set by a caller that judges logs of the probe before its ROWS rows (docs/pc-crosshair-targets.md); weapons 1 and 8 are refused even then

PROBE = r"""
#include "actorhelpers.h"
#include "crosshair.h"
#include "gamedb.h"
#include "movecheck.h"
#include "runtime.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#define ENV(name) (getenv(name) ? atoi(getenv(name)) : 0)
extern u8 Pool_child_effect_records[];
extern s8 Game_stage[];
u8 *Nearobj_lookup_id(s32 id);
int foe_mark(int *x, int *y);
extern double foe_world[3];
extern s16 foe_path[260][3];
extern int foe_steps, foe_stops, foe_asked;
static int foe_id = -1;
extern void (*foe_solid_observer)(u32, u32, s32);
extern void (*foe_map_observer)(u8 *);
extern void (*foe_queue_observer)(int);
extern void (*foe_home_observer)(const u8 *);
extern u8 Projectile_homing_speed_table[];
extern s8 Player_homing_speed_index[];
int pc_aim_in_play(void);

/* Every row goes out through here and is counted: ROWS, the last row of each pass, says how many rows of each name were written since the one before it, and how
 * many fields they have in all. So the reader can tell a row that was lost or doubled, also where a row stands for something that need not happen. */
static struct { char tag[16]; unsigned rows, fields; } foe_written[40];
static int foe_writing = -1; /* the name of the row that is not at its end yet */
__attribute__((format(printf, 1, 2))) static void foe_say(const char *form, ...) {
    char text[512];
    va_list args;
    va_start(args, form);
    int size = vsnprintf(text, sizeof(text), form, args);
    va_end(args);
    if (size <= 0 || size >= (int)sizeof(text)) abort();
    if (foe_writing < 0) {
        size_t len = strcspn(text, " \n");
        if (len == 0 || len >= sizeof(foe_written[0].tag)) abort();
        for (foe_writing = 0; foe_written[foe_writing].tag[0] != 0; foe_writing++) {
            if (strlen(foe_written[foe_writing].tag) == len && memcmp(foe_written[foe_writing].tag, text, len) == 0) break;
            if (foe_writing == 38) abort();
        }
        memcpy(foe_written[foe_writing].tag, text, len);
        foe_written[foe_writing].rows++;
    }
    for (int i = 0; i < size; i++) foe_written[foe_writing].fields += text[i] == ' ';
    if (text[size - 1] == '\n') foe_writing = -1;
    fputs(text, stderr);
}
static void foe_rows(unsigned pass) {
    if (foe_writing >= 0) abort();
    fprintf(stderr, "ROWS %u", pass);
    for (int i = 0; foe_written[i].tag[0] != 0; i++) {
        if (foe_written[i].rows != 0) fprintf(stderr, " %s %u %u", foe_written[i].tag, foe_written[i].rows, foe_written[i].fields);
        foe_written[i].rows = foe_written[i].fields = 0;
    }
    fprintf(stderr, "\n");
}

/* What ends a shot, told by the game's own code as it happens: the shot's record keeps neither. */
static int foe_shot(const u8 *rec) {
    long at = rec - Pool_child_effect_records;
    return at >= 0 && at < 268 * 16 && at % 268 == 0 ? (int)(at / 268) : -1;
}
static void foe_solid_hit(u32 target, u32 obj, s32 hit) {
    int k = foe_shot(PS1_P(u8, target));
    if (k >= 0) foe_say("SOLIDHIT %u %d %u %d\n", pc_hooks_frames_completed(), k, AT8(PS1_P(u8, obj), 1), (s16)hit);
}
/* Every shot's record right before and right after Contact_run_queue of the pass. */
static u8 foe_entry[16][268], foe_exit[16][268];
static int foe_kept[16]; /* the object whose top it rested on after the pass before: 1 it still has it before this test, 0 lost, -1 it rested on none.
                         * The mark at +0x76 can outlast the top: +0xC0 is then the z of its home, no address */
static int foe_entered;
static void foe_queue_run(int after) {
    for (int k = 0; k < 16; k++) {
        const u8 *q = Pool_child_effect_records + 268 * k, *was = foe_exit[k];
        if (!after) foe_kept[k] = (was[0] & 1) && (q[0] & 1) && was[2] == q[2] && was[8] != 0 && was[0x76] != 0 && ATU32(was, 0xC0) >> 24 == 0x80 ? ATU32(q, 0xC0) == ATU32(was, 0xC0) : -1;
    }
    memcpy(after ? foe_exit : foe_entry, Pool_child_effect_records, sizeof(foe_entry));
    foe_entered = 1;
}
static void foe_map_hit(u8 *rec) {
    int k = foe_shot(rec);
    if (k >= 0) foe_say("MAPHIT %u %d %d %d %d\n", pc_hooks_frames_completed(), k, AT16(rec, 20), AT16(rec, 22), AT16(rec, 24)); /* pushed out of the map */
}
/* The point a steering shot goes for, read from its record as its step begins: the game writes it there in each pass and clears it again. One for
 * each step; and the record as it stood before its first step. AIMS: one row for each step of each shot that has a SHOT row past its launch, "1 x y z" with a home
 * and "0" without one, so a step without its row is a hole in the log and never "no home". */
enum { FLY = 64 };
static s16 foe_homes[16][FLY + 1][4]; /* x, y, z, 1: this step has one */
static int foe_flown_steps[16];
static u8 foe_stepping[16]; /* its SHOT row of this pass stands past the launch: the step to come gets its row */
static s32 foe_pushes[16][FLY + 1][6]; /* what the solid objects moved the real shot by after each step: 16.16, then its rounded place */
static u8 foe_first[16][268], foe_middles[16][268]; /* and with the launch the sight shows: foe_middle */
static void foe_home(const u8 *rec) {
    int k = foe_shot(rec);
    s16 home[4];
    if (k < 0 || !foe_stepping[k]) return;
    memcpy(home, rec + 0xBC, 6);
    home[3] = rec[3] >= 0x80 && (AT32(rec, 0xBC) | AT32(rec, 0xC0)) != 0;
    if (home[3]) foe_say("AIMS %u %d 1 %d %d %d\n", pc_hooks_frames_completed(), k, home[0], home[1], home[2]);
    else foe_say("AIMS %u %d 0\n", pc_hooks_frames_completed(), k);
    if (foe_flown_steps[k] >= 0 && foe_flown_steps[k] <= FLY) memcpy(foe_homes[k][foe_flown_steps[k]++], home, sizeof(home));
}

/* The speed of weapon 1's and weapon 8's shots, from the tables their steps read (Projectile_step_homing, Shl08_update_homing_shot). */
static int foe_scale(int slot) {
    return slot == 1 ? Projectile_homing_speed_table[Player_homing_speed_index[0]] : *PS1_P(u16, PS1_OVL_WINDOW_FIRST + 0x8D8 + 2 * PLW_U8(0x536));
}
/* `steps` steps of a shot of weapon 1, 2 or 8 from the record it had before its first, by the game's own vector routines on that record's numbers: to
 * homes[n - 1] before step n. A home without its last field leads nowhere: weapon 2's flight, and one with no foe.
 * nudge[n]: what an object it rests on moved it by after step n, 16.16 and its rounded place; fix: each step's place before that, 16.16. */
static void foe_fly(const u8 *first, int slot, s16 (*homes)[4], int steps, s16 (*out)[3], s32 (*nudge)[6], s32 (*fix)[3]) {
    s32 at[3], step[3];
    s16 here[3];
    SVECTOR way, to = {0}, turned;
    int scale = slot == 2 ? 0 : foe_scale(slot), on = slot != 2;
    memcpy(&way, first + (slot == 1 ? 0xA4 : 0x44), sizeof(way));
    for (int i = 0; i < 3; i++) {
        at[i] = AT32(first, 0x1C + 4 * i);
        step[i] = AT16(first, 0x44 + 2 * i) * (slot == 8 ? scale * 16 : 256);
        out[0][i] = AT16(first, 0x14 + 2 * i);
        fix[0][i] = at[i];
    }
    for (int n = 1; n <= steps; n++) {
        const s16 *home = homes[n - 1];
        for (int i = 0; i < 3; i++) {
            at[i] += nudge[n - 1][i];
            here[i] = (s16)(out[n - 1][i] + nudge[n - 1][3 + i]);
        }
        VECTOR d = {home[0] - here[0], home[1] - here[1], home[2] - here[2], 0};
        if (on && home[3] && (d.vx | d.vy | d.vz) != 0) {
            int count = slot == 1 ? AT8(first, 0x0B) + n : 1;
            if ((u32)(d.vx + 0x687E) > 0xD0FC || (u32)(d.vy + 0x687E) > 0xD0FC || (u32)(d.vz + 0x687E) > 0xD0FC) d.vx >>= 2, d.vy >>= 2, d.vz >>= 2;
            VectorNormalS(&d, &to);
            Math_steer_direction(&turned, &to, &way, count < 4 ? 0x424 : count < 9 ? 0x8F : 0x47, count < 4 ? 0x0F746EA4 : count < 9 ? 0x0FFD813C : 0x0FFF604C);
            if (count >= 9) on = 0;
            way = turned;
            const s16 w[3] = {way.vx, way.vy, way.vz};
            for (int i = 0; i < 3; i++) step[i] = slot == 1 ? (s16)((w[i] * scale) >> 4) * 256 : w[i] * scale * 16;
        }
        for (int i = 0; i < 3; i++) out[n][i] = (s16)((fix[n][i] = at[i] += step[i]) >> 16);
    }
}

/* A shot between two steps, as Contact_run_queue finds and leaves it: its places (16.16 and rounded) and what it rests on. An object whose top lies less
 * than 4 below or 32 above it takes it onto that top without a hit, and leaving that top is a hit (Contact_test_object, 0x4000): that goes from step to step. */
typedef struct {
    s32 at[3], was[3];
    s16 point[4], before[4];
    u8 rest[4]; /* +0x74 to +0x77 */
    u32 owner;  /* +0xC0 */
} FoeStand;

/* The game's own test of the solid objects on the shot's record at a point it did not come to: Contact_run_queue over the queue that stands in memory
 * from the pass just played. All memory is put back. Without a hit the shot stands as the test leaves it. */
extern u8 Hit_test_queue[], Hit_target_queue[];
extern u32 Hit_test_queue_tail[], Hit_target_queue_tail[];
void Hit_queue_target(u8 *rec);
void Contact_run_queue(void);
static int foe_touch(int k, const u8 *base, FoeStand *s) {
    static u8 ram[PS1_RAM_SIZE];
    u8 scratch[1024], *q = Pool_child_effect_records + 268 * k;
    PcGte gte = pc_gte;
    void (*observer)(u32, u32, s32) = foe_solid_observer;
    void (*runs)(int) = foe_queue_observer;
    if (solid_count == 0) return 0;
    memcpy(ram, ps1ram, sizeof(ram));
    memcpy(scratch, MEMMAP_PTR(SCRATCHPAD(0)), sizeof(scratch));
    for (unsigned n = 0; n < solid_count; n++) {
        if (ATU32(Hit_test_queue, 12 * n) != solids[n].obj) foe_say("the queue of the pass is gone\n"), abort();
    }
    if (base != NULL) memcpy(q, base, 268); /* its slot may be another's by now */
    memcpy(q + 0x14, s->point, 6);
    memcpy(q + 0x2C, s->before, 6);
    memcpy(q + 0x1C, s->at, 12);
    memcpy(q + 0x34, s->was, 12);
    memcpy(q + 0x74, s->rest, 4);
    ATU32(q, 0xC0) = s->owner;
    q[0] |= 1;
    Hit_target_queue_tail[0] = PS1_A(Hit_target_queue);
    Hit_queue_target(q);
    Hit_test_queue_tail[0] = PS1_A(Hit_test_queue) + 12 * solid_count;
    foe_solid_observer = NULL;
    foe_queue_observer = NULL;
    Contact_run_queue();
    foe_solid_observer = observer;
    foe_queue_observer = runs;
    int hit = AT16(q, 0x7C) != 0;
    if (!hit) {
        memcpy(s->point, q + 0x14, 6);
        memcpy(s->at, q + 0x1C, 12);
        memcpy(s->rest, q + 0x74, 4);
        s->owner = ATU32(q, 0xC0);
    }
    memcpy(ps1ram, ram, sizeof(ram));
    memcpy(MEMMAP_PTR(SCRATCHPAD(0)), scratch, sizeof(scratch));
    pc_gte = gte;
    return hit;
}
/* That test on the record as the game's own test of the pass just played found it, to be held against the game's word: TOUCH pass slot 0 or 1. The shots step
 * after that test (Game_step_frame), so the shot stands a step farther by now, or is gone. RESTS: where the shot came from an object's top, whether it steers
 * (weapons 1 and 8, and had its near-object slot after the step before), and whether its record still names that object. */
static int foe_held[16];
static void foe_real_touch(unsigned pass, int k) {
    const u8 *q = foe_entry[k];
    FoeStand s = {0};
    memcpy(s.at, q + 0x1C, 12);
    memcpy(s.was, q + 0x34, 12);
    memcpy(s.point, q + 0x14, 6);
    memcpy(s.before, q + 0x2C, 6);
    memcpy(s.rest, q + 0x74, 4);
    s.owner = ATU32(q, 0xC0);
    if (foe_kept[k] >= 0) foe_say("RESTS %u %d %d %d\n", pass, k, foe_held[k], foe_kept[k]);
    foe_say("TOUCH %u %d %d\n", pass, k, foe_touch(k, q, &s));
}
/* Weapons 2 and 8 turn each launch by two draws of 0 to `draws` - 1, taken less their half and twice, for pitch and yaw (Shl_initialize_aimed_shot by the
 * weapon's level, Shl08_initialize_homing_shot). The sight shows weapon 8's launch without a turn and weapon 2's with their mean, -1. The record before its
 * first step, with that launch. The real one must be one of the draws, else nothing here is known. */
static void foe_velocity(int slot, int pitch, int yaw, s16 *out) {
    SVECTOR turn = {(s16)pitch, (s16)yaw, 0, 0}, ahead = {0, 0, -0x1000, 0};
    VECTOR way;
    MATRIX m;
    RotMatrixYXZ(&turn, &m);
    ApplyMatrix(&m, &ahead, &way);
    const s32 w[3] = {way.vx, way.vy, way.vz};
    for (int i = 0; i < 3; i++) out[i] = (s16)(slot == 8 ? w[i] : (s8)PLW_U8(0x507) >= 3 ? w[i] * 15 >> 1 : w[i] * 25 >> 2);
}
static void foe_middle(int slot, const u8 *first, u8 *out) {
    int level = (s8)PLW_U8(0x508), draws = slot == 8 || level == 1 ? 8 : level == 0 ? 4 : 16, known = 0;
    int pitch = Camera_get_shot_pitch(), yaw = AT16(first, 0x64) & 0xFFF, middle = slot == 8 ? 0 : -1;
    s16 way[3];
    memcpy(out, first, 268);
    for (int n = 0; n < draws * draws; n++) {
        foe_velocity(slot, pitch + (n % draws) * 2 - draws, yaw + (n / draws) * 2 - draws, way);
        known |= memcmp(way, first + 0x44, 6) == 0;
    }
    if (!known) foe_say("no draw gives this launch\n"), abort();
    foe_velocity(slot, pitch + middle, yaw + middle, way);
    memcpy(out + 0x44, way, 6);
}

/* Questions of a second run of the same replay (QUESTIONS, rows "pass slot steps x,y,z"): how far would the shot in that slot, whose last pass this is,
 * have flown at a target that stood at x, y, z (0,0,0: at none)? FLOWN: its real flight computed once more, to be held against the SHOT rows. STOOD: the
 * flight asked for, for weapons 2 and 8 with the launch the sight shows (foe_middle). ANSWER: the game's own tests of the solid objects and of the map on it
 * step by step, 0 the one it stands still in: the first step that touches an object (S, its point: a real shot counts there too, not where the object pushes
 * it) or is blocked (the last free and the first blocked of its 32 parts, for either rounding), or -1. ASKED: the question's place. */
static int foe_blocked(const s16 *point, const s16 *before, s32 *box, int id, s16 *last, s16 *part) {
    if (!Map_probe_move_blocked((u8 *)point, (u8 *)before, box, id)) return 0;
    int free_part = 32, blocked_part = 0;
    for (int up = 0; up < 2; up++) { /* every coordinate rounded down, then up: along a wall one unit is a long way, and no rounding is the right one */
        s16 at[4] = {0};
        int m = 0;
        do {
            m++;
            for (int i = 0; i < 3; i++) at[i] = (s16)(before[i] + (((point[i] - before[i]) * m + up * 31) >> 5));
        } while (m < 32 && !Map_probe_move_blocked((u8 *)at, (u8 *)before, box, id));
        if (m - 1 < free_part) free_part = m - 1;
        if (m > blocked_part) blocked_part = m;
    }
    memset(last, 0, 8);
    memset(part, 0, 8);
    for (int i = 0; i < 3; i++) {
        last[i] = (s16)(before[i] + (point[i] - before[i]) * free_part / 32);
        part[i] = (s16)(before[i] + (point[i] - before[i]) * blocked_part / 32);
    }
    return 1;
}
static void foe_points(const char *tag, unsigned pass, int k, s16 (*points)[3], int steps) {
    foe_say("%s %u %d", tag, pass, k);
    for (int n = 0; n <= steps; n++) foe_say(" %d,%d,%d", points[n][0], points[n][1], points[n][2]);
    foe_say("\n");
}
static void foe_answer(unsigned pass) {
    static FILE *file;
    static char row[256];
    static int left = 1;
    if (getenv("QUESTIONS") == NULL) return;
    if (file == NULL) {
        if ((file = fopen(getenv("QUESTIONS"), "r")) == NULL) abort();
        left = fgets(row, sizeof(row), file) != NULL;
    }
    while (left && (unsigned)atoi(row) == pass) {
        u8 kept[1024], steer[STEER_BYTES];
        s16 points[FLY + 1][3], last[4], part[4], stood[FLY + 1][4] = {{0}};
        s32 nudge[FLY + 1][6] = {{0}}, fix[FLY + 1][3];
        FoeStand s = {0};
        int k = -1, steps = 0, n, slot = ENV("SLOT");
        PcGte gte = pc_gte;
        if (sscanf(row, "%*u %d %d %hd,%hd,%hd", &k, &steps, &stood[0][0], &stood[0][1], &stood[0][2]) != 5 || steps < 1 || steps > FLY) abort();
        const u8 *q = Pool_child_effect_records + 268 * k;
        if (k < 0 || k > 15 || !(q[0] & 1) || q[2] != 128 + slot || foe_flown_steps[k] < 0 || foe_flown_steps[k] > FLY || (slot != 1 && slot != 2 && slot != 8)) foe_say("no shot %u %d to ask for\n", pass, k), abort();
        memcpy(kept, MEMMAP_PTR(SCRATCHPAD(0)), sizeof(kept));
        memcpy(steer, pc_hook_steer_scratch(), sizeof(steer));
        int flown = slot == 2 ? foe_first[k][0x0B] - q[0x0B] : foe_flown_steps[k]; /* weapon 2: by its range's counter */
        if (flown < 0 || flown > FLY) abort();
        stood[0][3] = (stood[0][0] | stood[0][1] | stood[0][2]) != 0;
        for (n = 1; n <= FLY; n++) memcpy(stood[n], stood[0], sizeof(stood[0]));
        foe_fly(foe_first[k], slot, foe_homes[k], flown, points, foe_pushes[k], fix);
        foe_points("FLOWN", pass, k, points, flown);
        foe_say("ASKED %u %d %d,%d,%d\n", pass, k, stood[0][0], stood[0][1], stood[0][2]);
        const u8 *start = slot == 1 ? foe_first[k] : foe_middles[k];
        foe_fly(start, slot, stood, steps, points, nudge, fix);
        memcpy(s.at, fix[0], sizeof(s.at));
        memcpy(s.point, points[0], 6);
        memcpy(s.rest, start + 0x74, 4);
        s.owner = ATU32(start, 0xC0);
        int solid = 0;
        foe_say("NUDGED %u %d", pass, k); /* each step after which it stood elsewhere, on the top of an object: the step, the place */
        for (n = 0; n <= steps; n++) {
            memcpy(s.was, s.at, sizeof(s.was));
            memcpy(s.before, s.point, sizeof(s.before));
            memcpy(s.at, fix[n], sizeof(s.at));
            memcpy(s.point, points[n], 6);
            if ((solid = foe_touch(k, NULL, &s))) break;
            /* The word that names the object it rests on is also the home's z: its next step reads the object's address there. Then, while it steers, the game
             * empties that word (Nearobj_project_and_clear_vertices, over the slots in use; weapon 1 gives its slot back in its ninth step). */
            int bent = 0;
            if (stood[0][3] && s.rest[2] != 0 && s.owner != 0) {
                bent = stood[n][2] != (s16)s.owner;
                stood[n][2] = (s16)s.owner;
            }
            if (stood[0][3] && (slot == 8 || (slot == 1 && AT8(start, 0x0B) + n + 1 < 9))) s.owner = 0;
            if (bent || memcmp(s.at, fix[n], sizeof(s.at)) != 0 || memcmp(s.point, points[n], 6) != 0) {
                foe_say(" %d,%d,%d,%d", n, s.point[0], s.point[1], s.point[2]);
                for (int i = 0; i < 3; i++) nudge[n][i] = s.at[i] - fix[n][i], nudge[n][3 + i] = s.point[i] - points[n][i];
                foe_fly(start, slot, stood, steps, points, nudge, fix);
            }
            if (foe_blocked(s.point, s.before, PS1_P(s32, ATU32(q, 0x78)), q[1], last, part)) break;
        }
        foe_say("\n");
        foe_points("STOOD", pass, k, points, steps);
        if (solid) foe_say("ANSWER %u %d %d S %d,%d,%d\n", pass, k, n, points[n][0], points[n][1], points[n][2]);
        else if (n <= steps) foe_say("ANSWER %u %d %d %d,%d,%d,%d,%d,%d\n", pass, k, n, last[0], last[1], last[2], part[0], part[1], part[2]);
        else foe_say("ANSWER %u %d -1\n", pass, k);
        memcpy(MEMMAP_PTR(SCRATCHPAD(0)), kept, sizeof(kept));
        memcpy(pc_hook_steer_scratch(), steer, sizeof(steer));
        pc_gte = gte;
        left = fgets(row, sizeof(row), file) != NULL;
    }
}

/* Every slot the game takes for a new shot or effect of a weapon, told by its own allocator. */
extern void (*foe_take_observer)(s32);
static unsigned foe_taken;
static void foe_take(s32 k) {
    foe_taken |= 1u << k;
}

/* The way a shot of weapon 1 or 10 that was struck had still before it, had nobody come: on as it flew (one that was struck before its first step: as its velocity says), by the game's own map test, to the first step that is
 * blocked, or whose point touches a solid object. That step's last field: the last free and the first blocked of its 32 parts, or that point. The step now ending counts too: a struck shot never asks the map. */
static void foe_ahead(unsigned pass, int k, const u8 *q, int fall) {
    s32 step[3], fix[3], nudged[64][4];
    s16 came[3];
    int nudges = 0;
    FoeStand s = {0};
    u8 kept[1024];
    s32 *box = PS1_P(s32, ATU32(q, 0x78));
    memcpy(kept, MEMMAP_PTR(SCRATCHPAD(0)), sizeof(kept));
    memcpy(s.at, q + 0x1C, 12);
    memcpy(s.was, q + 0x34, 12);
    memcpy(s.point, q + 0x14, 6);
    memcpy(s.before, q + 0x2C, 6);
    memcpy(s.rest, q + 0x74, 4);
    s.owner = ATU32(q, 0xC0);
    for (int i = 0; i < 3; i++) step[i] = s.at[i] - s.was[i]; /* the place before is kept after the test, so no push is in it */
    int still = !(step[0] | step[1] | step[2]);
    for (int i = 0; i < 3 && still; i++) step[i] = AT16(q, 0x44 + 2 * i) * 256;
    foe_say("AHEAD %u %d", pass, k);
    for (int n = 0; n < 64; n++) {
        foe_say(" %d,%d,%d", s.point[0], s.point[1], s.point[2]);
        s16 part[4], last[4];
        memcpy(fix, s.at, sizeof(fix));
        memcpy(came, s.point, sizeof(came));
        if (n != 0 && foe_touch(k, NULL, &s)) {
            foe_say(" S,%d,%d,%d", s.point[0], s.point[1], s.point[2]);
            break;
        }
        if (memcmp(fix, s.at, sizeof(fix)) != 0 || memcmp(came, s.point, sizeof(came)) != 0) {
            const s32 row[4] = {n, s.point[0], s.point[1], s.point[2]};
            memcpy(nudged[nudges++], row, sizeof(row));
        }
        if (foe_blocked(s.point, s.before, box, q[1], last, part)) {
            foe_say(" B,%d,%d,%d,%d,%d,%d", last[0], last[1], last[2], part[0], part[1], part[2]);
            break;
        }
        memcpy(s.before, s.point, sizeof(s.before));
        memcpy(s.was, s.at, sizeof(s.was));
        step[1] += fall * 65536;
        for (int i = 0; i < 3; i++) s.point[i] = (s16)((s.at[i] += step[i]) >> 16);
    }
    foe_say("\n");
    foe_say("AHEADNUDGED %u %d", pass, k);
    for (int n = 0; n < nudges; n++) foe_say(" %d,%d,%d,%d", nudged[n][0], nudged[n][1], nudged[n][2], nudged[n][3]);
    foe_say("\n");
    memcpy(MEMMAP_PTR(SCRATCHPAD(0)), kept, sizeof(kept));
}

static int fault(const char *name) {
    const char *planted = getenv("FAULT");
    return planted != NULL && strcmp(planted, name) == 0;
}
static u8 foe_flying[16];

/* TOP "step,below,side": the stage's own solid object (the first of kind 4 or more) is moved under the flight: its top lies `below` units under the point a
 * launch's sight had at that step, its near edge 20 before it; across the flight its middle
 * there (side 0), or its edge 10 past that point on the side the flight goes to (side 1), so the next step leaves the top. The player may stand on that object, so it goes far away after the first flight, the next launch
 * gives the line, and after that flight it stands under it, for the game and for the sight. */
static s16 top_line[2][3];
static int top_flown, top_away, top_known, top_set;
void foe_place_top(void);
void foe_place_top(void) {
    static s16 at[3];
    int step, below, side, k;
    if (getenv("TOP") == NULL || !top_flown) return;
    if (sscanf(getenv("TOP"), "%d,%d,%d", &step, &below, &side) != 3) abort();
    u8 *rec = Hit_test_queue, *end = PS1_P(u8, Hit_test_queue_tail[0]);
    while (rec < end && AT16(rec, 4) < 4) rec += 12;
    if (rec >= end) return;
    u8 *obj = PS1_P(u8, ATU32(rec, 0));
    for (k = 0; k < 16 && !top_set; k++) {
        if (!foe_flying[k]) continue;
        if (top_away) memcpy(obj + 0x38, at, 6);
        return;
    }
    if (!top_known) {
        if (!top_away) memcpy(at, obj + 0x38, 6);
        top_away = 1;
        at[1] = 20000;
    } else if (!top_set) {
        const u8 *box = PS1_P(u8, *PS1_P(u32, ATU32(obj, 0x14))), *part = PS1_P(u8, ATU32(box, 8));
        int along = abs(top_line[1][0] - top_line[0][0]) < abs(top_line[1][2] - top_line[0][2]), top = 0x7FFF;
        for (int n = AT32(box, 12); n > 0; n--, part += 8) top = AT16(part, 0) < top ? AT16(part, 0) : top;
        for (int i = 0; i < 2; i++) {
            int a = AT16(box, 4 * i), b = AT16(box, 4 * i + 2), here = top_line[1][2 * i], low = a < b ? a : b, high = a < b ? b : a;
            int on = here > top_line[0][2 * i];
            if (i != along) at[2 * i] = (s16)(!side ? here - (a + b) / 2 : on ? here + 10 - high : here - 10 - low);
            else at[2 * i] = (s16)(here > top_line[0][2 * i] ? here - 20 - low : here + 20 - high);
        }
        at[1] = (s16)(top_line[1][1] + below - top);
        top_set = 1;
        foe_say("TOPSET %u %d %d %d box %d %d %d %d top %d\n", pc_hooks_frames_completed(), at[0], at[1], at[2], AT16(box, 0), AT16(box, 2), AT16(box, 4), AT16(box, 6), top);
    }
    memcpy(obj + 0x38, at, 6);
}

static int foe_row(unsigned k) {
    return spheres[k].link >> 24 >= 0x20 && sphere_values[k] >> 24 != 0 &&
           ((Nearobj_pair_class_masks[spheres[k].flags >> 13] << 2) & 0x80);
}

/* The look that turns the muzzle's line onto the nearest target. It stands from 6 passes before each press of the fire button to 12 after
 * it, and on until the shot is launched: the mark of the launch pass is judged, and the same pass's look would still turn the shot. The arm goes up for the shot, so the
 * line is laid from where the muzzle was at the last launch. */
static s16 muzzle_rise[3];
static int muzzle_known;
static int launched; /* the last pass a shot was launched in: this pass's look still turns that shot, for it takes its direction in the next */
static void foe_steer(float *dx, float *dy) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    int slot = ENV("SLOT"), best = -1;
    s16 muzzle[3];
    double nearest = 1e9;
    if (pc_hooks_frames_completed() < (unsigned)ENV("BEGIN") + 100) return;
    if (ENV("HOLD") == ENV("BEGIN") + 1) { /* straight ahead: one count there and back, so the mouse looked last */
        unsigned n = pc_hooks_frames_completed() - (unsigned)ENV("BEGIN") - 100;
        if (n < 2) *dx = n ? -1 : 1;
        return;
    }
    memcpy(muzzle, slot == 1 ? &PLW_U8(0x3E0) : &PLW_U8(0x3C8), 6);
    if (muzzle_known) {
        muzzle[0] = (s16)(pl->pos.x + muzzle_rise[0]);
        muzzle[1] = (s16)(pl->pos.y + muzzle_rise[1]);
        muzzle[2] = (s16)(pl->pos.z + muzzle_rise[2]);
    }
    int press = (int)pc_hooks_frames_completed() - ENV("BEGIN") - 154;
    if (launched == (int)pc_hooks_frames_completed()) return;
    if (press >= 0 && press % 40 < 18) return;
    if (press >= 0 && press % 40 < 34 && launched < (int)pc_hooks_frames_completed() - press % 40) return;
    for (unsigned k = 0; k < sphere_count; k++) {
        if (!foe_row(k)) continue;
        double d = hypot(spheres[k].x - pl->pos.x, spheres[k].z - pl->pos.z);
        if ((int)(spheres[k].link >> 24) == foe_id) d -= 400;
        if (d < nearest) { nearest = d; best = (int)k; }
    }
    if (getenv("HOLD") && pc_hooks_frames_completed() >= (unsigned)ENV("HOLD")) return; /* the aim stands, the enemies walk */
    if (best < 0) { *dx = 1; return; }
    foe_id = (int)(spheres[best].link >> 24);
    double x = spheres[best].x - muzzle[0], y = spheres[best].y - muzzle[1], z = spheres[best].z - muzzle[2];
    double flat = hypot(x, z), aside = ENV("ASIDE");
    if (getenv("SEED")) { /* one point near the target per shot: the edges, not only the middle */
        unsigned n = (unsigned)(press + 200) / 40 * 2654435761u + (unsigned)ENV("SEED") * 40503u;
        int reach = 3 * (spheres[best].flags & 0x1FF) * 4;
        n ^= n >> 15;
        aside = (int)(n % (unsigned)(2 * reach + 1)) - reach;
        y += (int)((n >> 12) % 241) - 120;
    }
    if (flat < 1) return;
    double ax = x + aside * z / flat, az = z - aside * x / flat;
    double pitch = atan2(y, flat) * 2048 / M_PI;
    if (slot == 10) {
        double speed = Weapon_get_slot_range(Player_work, slot), miss = 1e9;
        for (int p = -512; p <= 512; p += 4) {
            double a = (p - 128) * M_PI / 2048, n = flat / (speed * cos(a));
            double m = fabs(speed * sin(a) * n + n * (n + 1) - y);
            if (m < miss) { miss = m; pitch = p; }
        }
    }
    int turn = ((int)lround(atan2(-ax, -az) * 2048 / M_PI) - pl->rot.y) & 0xFFF;
    if (turn > 2048) turn -= 4096;
    PcAimCrosshair aim;
    pc_aim_crosshair(&aim);
    *dx = (float)turn;
    *dy = (float)(lround(pitch) - aim.pitch); /* the mouse moved down aims down */
}

void foe_look(float *dx, float *dy);
void foe_look(float *dx, float *dy) {
    if (getenv("WHOLE")) return;
    if (getenv("LOOKS")) { /* the twin has no sight and so no targets to steer by: it gets the looks of the run it is held against */
        static FILE *looks;
        static unsigned at;
        static float x, y;
        static int left = 1;
        if (looks == NULL && (looks = fopen(getenv("LOOKS"), "r")) == NULL) abort();
        while (left && at < pc_hooks_frames_completed()) left = fscanf(looks, "%u %f %f", &at, &x, &y) == 3;
        *dx = left && at == pc_hooks_frames_completed() ? x : 0;
        *dy = left && at == pc_hooks_frames_completed() ? y : 0;
    } else {
        foe_steer(dx, dy);
    }
    if (*dx != 0 || *dy != 0) foe_say("LOOK %u %.0f %.0f\n", pc_hooks_frames_completed(), *dx, *dy);
}

static void foe_pass(unsigned pass) {
    unsigned begin = (unsigned)ENV("BEGIN");
    int slot = ENV("SLOT"), x, y;
    foe_solid_observer = foe_solid_hit;
    foe_queue_observer = foe_queue_run;
    foe_map_observer = foe_map_hit;
    foe_home_observer = foe_home;
    foe_take_observer = foe_take;
    for (int k = 0; k < 16; k++) {
        if (foe_taken >> k & 1) foe_say("TAKEN %u %d %d\n", pass, k, Pool_child_effect_records[268 * k + 2]);
    }
    foe_taken = 0;
    /* the recorded routes were played without the option: it comes on where the measuring starts */
    if (pass < begin && pc_aim_on()) pc_aim_set(0);
    if (pass == begin) pc_aim_set(1);
    if (pass >= begin) ((PL_WORK *)Player_work)->life = ((PL_WORK *)Player_work)->life_max; /* staged: he does not die */
    if (slot != 1 && pass == begin) {
        extern void Stage_sync_player_sounds(void);
        PLW_U8(0x170) = PLW_U8(0x172) = (u8)slot;
        Stage_sync_player_sounds();
        PLW_U8(0x44F) = 1;
        Player_work[0x4FA + slot * 8] = 200;
        Player_work[0x4FB + slot * 8] = 0;
    }
    if (getenv("DRAW")) {
        u8 before[1024];
        memcpy(before, MEMMAP_PTR(SCRATCHPAD(0)), sizeof(before));
        PcGte gte = pc_gte;
        clock_t clock_start = clock();
        pc_crosshair_capture();
        double us = 1e6 * (double)(clock() - clock_start) / CLOCKS_PER_SEC;
        if (memcmp(before, MEMMAP_PTR(SCRATCHPAD(0)), sizeof(before))) foe_say("scratch changed at %u\n", pass), abort();
        if (memcmp(&gte, &pc_gte, sizeof(gte))) foe_say("GTE changed at %u\n", pass), abort();
        if (getenv("WHOLE")) {
            static int stage = -1, area = -1, asked, stops;
            static unsigned from;
            if (Game_stage[0] != stage || Game_stage[1] != area) {
                if (stage >= 0) foe_say("WHOLE %u %u %d %d %d %d\n", from, pass - 1, stage, area, foe_asked - asked, foe_stops - stops);
                stage = Game_stage[0], area = Game_stage[1], asked = foe_asked, stops = foe_stops, from = pass;
            }
        }
        if (pass >= begin) {
            int shown = foe_mark(&x, &y);
            foe_say("PLAY %u %d\n", pass, pc_aim_in_play());
            foe_say("MARK %u %d %d %d %.1f %u %u %.0f %.0f %.0f\n", pass, shown, shown ? x : 0, shown ? y : 0, us, sphere_count,
                    solid_count, foe_world[0], foe_world[1], foe_world[2]);
            no_targets = 1;
            pc_crosshair_capture();
            no_targets = 0;
            shown = foe_mark(&x, &y);
            foe_say("WALL %u %d %d %d %.0f %.0f %.0f\n", pass, shown, shown ? x : 0, shown ? y : 0, foe_world[0], foe_world[1], foe_world[2]);
            pc_crosshair_capture();
        }
    }
    if (fault("write") && pass == (getenv("WHOLE") ? 1500 : begin + 200)) ps1ram[0x1FFFF0] ^= 1;
    unsigned long long h = 14695981039346656037ULL, word;
    for (size_t i = 0; i < PS1_RAM_SIZE; i += 8) {
        memcpy(&word, ps1ram + i, 8);
        h = (h ^ word) * 1099511628211ULL;
    }
    foe_say("STATE %u %llx\n", pass, h);
    if (!getenv("DRAW") || pass < begin) return;
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    const MATRIX *m = MEMMAP_PTR(SCRATCHPAD(8));
    const s32 *t = MEMMAP_PTR(SCRATCHPAD(0x30));
    if (pass % 50 == 0) foe_say("PLACE %u %d %d %d %d %d\n", pass, Game_stage[0], pl->pos.x, pl->pos.y, pl->pos.z, pl->rot.y);
    foe_say("VIEW %u", pass);
    for (int i = 0; i < 3; i++) foe_say(" %d %d %d %d", m->m[i][0], m->m[i][1], m->m[i][2], t[i]);
    foe_say(" %u %d %d 0\n", pc_gte.ctrl[26] & 65535u, (s32)pc_gte.ctrl[24], (s32)pc_gte.ctrl[25]);
    /* the weapon's charge, which the game lowers by one for a shot */
    foe_say("CHARGE %u %d %d\n", pass, AT16(Player_work, 0x4FA + slot * 8), Weapon_get_slot_max_charge(Player_work, slot));
    if (pass == begin) {
        foe_say("WEAPON %d\n", slot);
        foe_say("MASKS %u", pass);
        for (int k = 0; k < 8; k++) foe_say(" %u", Nearobj_pair_class_masks[k]);
        foe_say("\n");
    }
    /* the whole table of the pass as Nearobj_collide_pairs found it, in its order: flags (radius, merge bits, class), id, position, value */
    foe_say("TABLE %u", pass);
    for (unsigned k = 0; k < sphere_count; k++)
        foe_say(" %u,%u,%d,%d,%d,%u", spheres[k].flags, (unsigned)(spheres[k].link >> 24), spheres[k].x, spheres[k].y, spheres[k].z, sphere_values[k]);
    foe_say("\n");
    int busy = 0;
    for (int k = 0; k < 16; k++) {
        const u8 *q = Pool_child_effect_records + 268 * k;
        if (foe_entered && foe_flying[k] && foe_entry[k][8] != 0) foe_real_touch(pass - 1, k);
        /* where the game left the shot when it freed it: after the contact's push */
        if (foe_flying[k] && !(q[0] & 1)) foe_say("SPARK %u %d %d %d %d %d\n", pass, k, AT16(q, 20), AT16(q, 22), AT16(q, 24), (u16)AT16(q, 0x7C));
        foe_flying[k] = (q[0] & 1) && q[2] == 128 + slot;
        foe_stepping[k] = foe_flying[k] && q[8] != 0;
        if (!foe_flying[k]) continue;
        busy = 1;
        if (q[8] == 0) {
            foe_flown_steps[k] = -1;
            muzzle_known = 1;
            launched = (int)pass;
            muzzle_rise[0] = (s16)(AT16(q, 20) - pl->pos.x);
            muzzle_rise[1] = (s16)(AT16(q, 22) - pl->pos.y);
            muzzle_rise[2] = (s16)(AT16(q, 24) - pl->pos.z);
            top_flown = 1;
            if (getenv("TOP") && top_away && !top_known && atoi(getenv("TOP")) < foe_steps && atoi(getenv("TOP")) > 0) {
                memcpy(top_line, foe_path[atoi(getenv("TOP")) - 1], sizeof(top_line));
                top_known = 1;
            }
            foe_say("PATH %u", pass);
            for (int n = 0; n < foe_steps; n++) foe_say(" %d,%d,%d", foe_path[n][0], foe_path[n][1], foe_path[n][2]);
            foe_say("\n");
        }
        foe_say("SHOT %u %d %d %d %d %d %d %d %d %d\n", pass, k, q[8], AT16(q, 20), AT16(q, 22), AT16(q, 24), q[0xC7],
                (u16)AT16(q, 0x7C), q[3], q[1]);
        foe_held[k] = (slot == 1 || slot == 8) && q[3] >= 0x80;
        if (q[8] != 0 && foe_flown_steps[k] < 0) {
            foe_say("MODE %u %d %d %d\n", pass, k, foe_sight_mode, q[0x74]); /* the sight's record as it set it up and the shot's: 0 rests on objects, else not */
            memcpy(foe_first[k], q, 268);
            if (slot == 2 || slot == 8) foe_middle(slot, q, foe_middles[k]);
            foe_flown_steps[k] = 0;
        }
        int flown = q[8] == 0 ? 0 : slot == 2 ? foe_first[k][0x0B] - q[0x0B] : foe_flown_steps[k];
        for (int i = 0; i < 3 && flown > 0 && flown <= FLY; i++) { /* the test before this step: after step flown - 1 */
            foe_pushes[k][flown - 1][i] = AT32(foe_exit[k], 0x1C + 4 * i) - AT32(foe_entry[k], 0x1C + 4 * i);
            foe_pushes[k][flown - 1][3 + i] = AT16(foe_exit[k], 0x14 + 2 * i) - AT16(foe_entry[k], 0x14 + 2 * i);
        }
        /* how many more steps its range lets it fly, by its own counter: weapon 1 counts up, 2 and 8 down; -1: no such counter, 10 flies until it meets something */
        if (q[8] != 0) foe_say("LIFE %u %d %d\n", pass, k, slot == 1 ? Weapon_get_slot_range(Player_work, 1) - q[0x0B] : slot == 2 || slot == 8 ? q[0x0B] : -1);
        if (q[8] != 0 && q[0xC7] != 0 && (slot == 1 || slot == 10)) foe_ahead(pass, k, q, slot == 10 ? 2 : 0); /* 10 falls 2 units faster each pass: docs/pc-port.md, the flight table */
    }
    foe_entered = 0;
    foe_answer(pass);
    for (unsigned k = 0; k < sphere_count; k++) {
        unsigned id = spheres[k].link >> 24;
        int joined = (spheres[k].flags & 0x600) != 0;
        if (!foe_row(k)) continue;
        const u8 *rec = Nearobj_lookup_id((s32)id);
        foe_say("FOE %u %u %u %d %d %d %d %d %08x %d\n", pass, id, rec != NULL ? (unsigned)(rec[2] << 8 | rec[3]) : 0,
                (spheres[k].flags & 0x1FF) * 4, spheres[k].flags >> 13, spheres[k].x, spheres[k].y, spheres[k].z, sphere_values[k], joined);
    }
    for (unsigned k = 0; k < solid_count && (busy || pass % 50 == 0); k++) {
        s16 at[3];
        solid_position(&solids[k], at);
        foe_say("SOLID %u %u %d %d %d %d %d\n", pass, solids[k].id, solids[k].kind, solids[k].arg, at[0], at[1], at[2]);
    }
}

void foe_watch(void);
void foe_watch(void) {
    unsigned pass = pc_hooks_frames_completed();
    if (getenv("GENERATE")) return;
    foe_pass(pass);
    foe_rows(pass);
}
"""

MARK = r"""
int foe_mark(int *x, int *y);
int foe_mark(int *x, int *y) {
    PcOverlay list;
    PcOverlayRect rect, full = {0, 0, 320, 240};
    pc_overlay_clear(&list, NULL);
    pc_crosshair_draw(&list, D_80098934[0] == PS1_A(&Display_buffers[1]));
    if (list.count != 4) return 0;
    pc_overlay_item_rect(&list.item[2], &full, &rect);
    *x = rect.x + rect.w / 2;
    *y = rect.y + rect.h / 2;
    return 1;
}
"""


def build():
    if not os.environ.get("GAME_WORK"):
        raise RuntimeError("probe edits require a disposable MJS game-data checkout")
    main = base.ROOT / "game/pc_main.c"
    targets = base.ROOT / "features/aim/targets.c"
    base.patch(base.ROOT / "features/input/input.c", "void pc_input_pass(void) {", """void foe_look(float *dx, float *dy);
void pc_input_pass(void) {
    focused = true;
    foe_look(&motion_x, &motion_y);""")
    sight = base.ROOT / "features/aim/crosshair.c"
    base.patch(sight, "static Mark marks[2];", "static Mark marks[2];\ndouble foe_world[3];\ns16 foe_path[260][3];\nint foe_steps, foe_stops, foe_asked;")
    base.patch(sight, "        hit = pc_targets_stop(pos, point, previous);", """        memcpy(foe_path[n], point, 6);
        foe_steps = n + 1;
        hit = pc_targets_stop(pos, point, previous);
        foe_asked += n == 0;
        foe_stops += hit != 0;""")
    # WHOLE: a recorded route played to its end with the option off, the sight drawn all the same wherever he could aim
    aim = base.ROOT / "features/aim/aim.c"
    base.patch(aim, "static int option_on;\n", "#include <stdlib.h>\nstatic PL_WORK *whole, *whole_next;\nstatic int option_on;\n")
    # taken over once a pass: the window and the sight both ask for the aim
    base.patch(aim, "void pc_aim_pass(void) {\n", "void pc_aim_pass(void) {\n    whole = whole_next, whole_next = NULL;\n")
    base.patch(aim, "    if (!aim_on()) return;\n    used = 1;", "    if (getenv(\"WHOLE\")) whole_next = rec;\n    if (!aim_on()) return;\n    used = 1;")
    base.patch(aim, "void pc_aim_crosshair(PcAimCrosshair *out) {", """void pc_aim_crosshair(PcAimCrosshair *out) {
    if (getenv("WHOLE")) {
        out->shown = whole != NULL;
        if (whole != NULL) {
            out->yaw = whole->rot.y & 0xFFF;
            out->pitch = REC16(whole, REC_AIM_PITCH);
        }
        return;
    }""")
    base.patch(aim, "int pc_aim_on(void) {", "int pc_aim_in_play(void);\nint pc_aim_in_play(void) {\n    return in_play;\n}\n\nint pc_aim_on(void) {")
    base.patch(sight, "world[i] = point[i];", "foe_world[i] = world[i] = point[i];")
    base.patch(main, "    pc_crosshair_capture();", "    extern void foe_watch(void);\n    foe_watch();")
    # without DRAW nothing of the sight runs at all, neither the copies nor the trace
    for name in ("solids", "spheres"):
        base.patch(targets, f"void pc_targets_keep_{name}(void) {{\n    if (!pc_aim_on()) return;",
                   f"void pc_targets_keep_{name}(void) {{\n    if ((!pc_aim_on() && !getenv(\"WHOLE\")) || getenv(\"DRAW\") == NULL) return;")
    base.patch(targets, "void pc_targets_keep_solids(void) {\n", "void foe_place_top(void);\nvoid pc_targets_keep_solids(void) {\n    foe_place_top();\n")
    contact = Path("src/main/collide_moji_hud.c")
    base.patch(contact, "                PS1_P(StgRec, *target_ptr)->f7C = hit;", """                PS1_P(StgRec, *target_ptr)->f7C = hit;
                if (foe_solid_observer) foe_solid_observer(*target_ptr, hit_rec->obj, hit);""")
    base.patch(contact, "void Contact_run_queue(void) {", """void (*foe_solid_observer)(u32, u32, s32);
void (*foe_queue_observer)(int);
static void observed_queue(void);
void Contact_run_queue(void) {
    if (foe_queue_observer) foe_queue_observer(0);
    observed_queue();
    if (foe_queue_observer) foe_queue_observer(1);
}
static void observed_queue(void) {""")
    # the planted faults "owner": a shot that steers still knows the object whose top it rests on; "bend": the step from such a top steers to the enemy
    base.patch(targets, "        if (shot_slot == 8 || step < 9) ATU32(SHOT_REC, 0xC0) = 0;", '        if ((shot_slot == 8 || step < 9) && (!getenv("FAULT") || strcmp(getenv("FAULT"), "owner"))) ATU32(SHOT_REC, 0xC0) = 0;')
    base.patch(targets, "        z = AT16(SHOT_REC, 0xC0);", '        if (!getenv("FAULT") || strcmp(getenv("FAULT"), "bend")) z = AT16(SHOT_REC, 0xC0);')
    base.patch(contact, "s32 Contact_move_actor(u8 *rec) {", """void (*foe_map_observer)(u8 *);
static s32 observed_move(u8 *rec);
s32 Contact_move_actor(u8 *rec) {
    s32 result = observed_move(rec);
    if (result && foe_map_observer) foe_map_observer(rec);
    return result;
}
static s32 observed_move(u8 *rec) {""")
    for name, head, more in (("src/main/weapon_attacks.c", "void Projectile_step_homing({} *rec)", "void (*foe_home_observer)(const u8 *);\n"),
                             ("src/ovl/shl_08/homing_shot.c", "void Shl08_update_homing_shot({} *rec)", "extern void (*foe_home_observer)(const u8 *);\n")):
        head = head.format("u8" if "main" in name else "StgRec")
        inner = "static " + re.sub(r"\w+\(", "observed_step(", head, count=1)
        base.patch(Path(name), head + " {", f"{more}{inner};\n{head} {{\n    if (foe_home_observer) foe_home_observer((const u8 *)rec);\n    observed_step(rec);\n}}\n{inner} {{")
    take = "u8 *Pool_take_child_effect_slot(void) {\n"
    base.patch(Path("src/main/pool_alloc.c"), take, "void (*foe_take_observer)(s32);\n" + take)
    slot = "            u8 *slot = Pool_child_effect_records + slot_index * 0x10C;\n"
    base.patch(Path("src/main/pool_alloc.c"), slot, slot + "            if (foe_take_observer) foe_take_observer(slot_index);\n")
    base.patch(targets, "/* ---- the trace ---- */", "static int no_targets;\nstatic int foe_sight_mode = -1; /* the record lies in the scratchpad: it is the game's again after the trace */\n")
    base.patch(targets, "    shot_bounds = (s32)PS1_A(bounds);\n", "    foe_sight_mode = AT8(SHOT_REC, 0x74);\n    shot_bounds = (s32)PS1_A(bounds);\n")
    base.patch(targets, "    int hit = 0;\n", "    int hit = 0;\n    if (no_targets) return 0;\n")
    base.patch(targets, "    if (!homes) return 0;", "    if (!homes || no_targets || planted_straight()) return 0;")
    # the planted faults: every sphere 300 larger ("wideN": N, also below 0), and a sight that goes through the map
    base.patch(targets, "    s32 reach = ((a0->flags & 0x1FF) + (b0->flags & 0x1FF)) * 4;",
               "    s32 grow = planted_wide();\n    s32 reach = ((a0->flags & 0x1FF) + (b0->flags & 0x1FF)) * 4 + grow;")
    base.patch(targets, "                     (b1->flags & 0x1FF) * 4 * b) / 8;", "                     (b1->flags & 0x1FF) * 4 * b) / 8 + grow;")
    base.patch(targets, "/* The radius each launch routine", "static int planted_straight(void) { return getenv(\"FAULT\") && !strcmp(getenv(\"FAULT\"), \"straight\"); }\nstatic int planted_wide(void) { const char *f = getenv(\"FAULT\"); return !f || strncmp(f, \"wide\", 4) ? 0 : f[4] ? atoi(f + 4) : 300; }\nstatic int planted_nine(void) { return getenv(\"FAULT\") && !strcmp(getenv(\"FAULT\"), \"nine\"); }\n/* The radius each launch routine")
    for walk in "ab":   # "nine": every joined pair at all nine weights, whatever its merge bits
        base.patch(targets, f"8 >> (({walk}0->flags & 0x600) >> 9)", f"planted_nine() ? 1 : 8 >> (({walk}0->flags & 0x600) >> 9)")
    base.patch(sight, "        hit = Map_probe_move_blocked(", "        hit = getenv(\"FAULT\") && !strcmp(getenv(\"FAULT\"), \"nomap\") ? 0 : Map_probe_move_blocked(")
    base.patch(sight, '#include "crosshair.h"', '#include "crosshair.h"\n#include <stdlib.h>')
    base.patch(targets, "#include <stdlib.h>\n", "#include <stdlib.h>\n#include <time.h>\n")
    with targets.open("a") as out:
        out.write(PROBE)
    with sight.open("a") as out:
        out.write(MARK)
    base.compile_game()


# name: press route, or stage card arguments; the pass the steering starts at
PLACES = {
    "ruin": ("config/pc_play_death.press", 1249),
    "ruin-late": ("config/pc_play_death.press", 1351),   # the buster is his from here on
    "ruin-area2": ("config/pc_play_kattelox.press", 4100),
    "ruin-boss": ("config/pc_play_kattelox.press", 11000),
    "uptown": ("config/pc_play_attack.press", 95310),
}
OVERLAYS = {}
CONTINUE = [(400, "START"), (700, "DOWN"), (800, "CROSS"), (1100, "CROSS"), (1300, "CROSS"), (1500, "CROSS")]


def named_table(text, patterns, what, *_):
    """stage_spawns.table_symbol for tables that have a name: the address comes from the overlay's ELF."""
    found = {m for pat in patterns for m in pat.findall(text)}
    if len(found) != 1:
        raise stage_spawns.SetupError(f"{what}: {len(found)} candidates in the C, need one")
    name = found.pop()
    rows = subprocess.run(["mipsel-linux-gnu-nm", f"build/us/ovl/{what[:4]}.elf"], capture_output=True, text=True, check=True).stdout
    at = {int(row.split()[0], 16) for row in rows.splitlines() if row.split()[-1] == name and len(row.split()) == 3}
    if len(at) != 1:
        raise stage_spawns.SetupError(f"{what}: {len(at)} addresses of {name} in the ELF, need one")
    return at.pop()


def spawn_candidates(stage):
    # stage_spawns knows only tables without a name (D_80...); m7-oldnames20afix1 repairs it
    stage_spawns.ENT_RE = tuple(re.compile(p) for p in (r"SCRATCHPAD\(0x50\)\) = ([A-Z]\w*)\[", r"extra = &([A-Z]\w*)\["))
    stage_spawns.SPAWN_RE = (re.compile(r"Stage_spawn_entry_list\(PS1_P\(\w+, ([A-Z]\w*)\["),)
    stage_spawns.table_symbol = named_table
    return stage_spawns.candidates(stage_spawns.ROOT, stage, OVERLAYS)


def spawn_args(stage, choice):
    pick = spawn_candidates(stage)[stage_spawns.AUTO_PICK.get(stage, 0) if choice is None else choice]
    return ["--save-entry", str(pick["area"]), "--save-pos", "{x},{y},{z},{ang}".format(**pick)]


def spawn_places():
    """Every area of every stage a table of the disc names a point of, one place each: "stage/candidate"."""
    out = []
    for stage in range(stage_spawns.NSTAGES):
        seen = set()
        for k, found in enumerate(spawn_candidates(stage)):
            if found["area"] not in seen:
                seen.add(found["area"])
                out.append(f"{stage}/{k}")
    return out


def make_card(place):
    """A place is "stage" (its usual spawn), "stage/candidate" of stage_spawns or "stage@area,x,y,z,angle"."""
    name = f"foes{place}.mcd".replace("/", "+")
    stage = re.match(r"\d+", place)[0]
    if "@" in place:
        area, pos = place.split("@")[1].split(",", 1)
        place = ["--save-entry", area, "--save-pos", pos]
    else:
        place = spawn_args(int(stage), int(place.split("/")[1]) if "/" in place else None)
    args = ["--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS", "--frames", "8100", "--save-at", "pass:8000", "0",
            "--save-card", name, "--save-stage", stage, *place]
    (base.BUILD / "cards" / name).unlink(missing_ok=True)   # one of an earlier run in this checkout: the game never writes over a card
    proc = subprocess.run(base.GAME + args, env=dict(os.environ, GENERATE="1", BEGIN="99999", SLOT="1"),
                          capture_output=True, text=True, timeout=600)
    if proc.returncode or not any("pc_game: saved " in line and "result 0" in line for line in proc.stdout.splitlines()):
        raise ValueError(f"card {name} not saved: {proc.stdout[-300:]!r} {proc.stderr[-300:]!r}")
    return name


def digest(cmd, env, looks):
    """What a kept log depends on: the game's and the sight's sources, the probe, the builder of the cards and this one run's input."""
    trees = [subprocess.run(["git", "rev-parse", f"HEAD:{name}"], capture_output=True, text=True, check=True).stdout
             for name in ("src", "include", "config", "tools/pc/crosshair.py", "tools/pc/stage_spawns.py")]
    text = [*trees, PROBE, MARK, *map(inspect.getsource, (build, make_card, spawn_args, spawn_candidates, named_table)), repr(cmd), repr(sorted(env.items())), repr(looks)]
    return hashlib.sha256("\0".join(text).encode()).hexdigest()


def kept(name, want):
    """The kept log of a run, if it is of these sources and this input."""
    path = JUDGE / f"{name}.log.gz"
    if not path.exists():
        raise ValueError(f"no kept log {path.name}")
    try:
        with gzip.open(path, "rt") as rows:
            head, *lines = rows.read().splitlines()
    except (EOFError, zlib.error, UnicodeDecodeError) as exc:
        raise ValueError(f"kept log {path.name} is cut off or broken: {exc}") from exc
    if head != f"KEPT {want}":
        raise ValueError(f"kept log {path.name} is of other sources or another input")
    return lines


def run(place, slot, draw=True, **options):
    """One replay, and where a shot is judged by a flight it did not fly (steers_elsewhere) a second one, equal to the bit, that asks the game's
    own map how far that flight goes. Its answers are added to the first one's log."""
    lines = play(place, slot, draw, **options)
    if not draw or slot not in STEERS + TURNED:
        return lines
    asked = questions(lines, slot)
    if not asked:
        return lines
    again = play(place, slot, draw, **options, asked=asked)
    same(*([x for x in log if x.startswith("STATE ")] for log in (lines, again)))
    return lines + [x for x in again if x.split(" ")[0] in ANSWERS]


def play(place, slot, draw=True, aside=0, passes=900, fault="", hold=0, seed=0, looks=None, pictures=(), asked=(), top=""):
    """One replay: steer from `begin` + 100, fire from `begin` + 160. With `hold` the aim stands from `begin` + `hold` on. `looks`: the log of
    the run whose looks this one repeats. `asked`: the rows of questions()."""
    name = f"{place}.{slot}.{draw}.{aside}.{fault}.{hold}.{seed}{'.top' + top if top else ''}{'.asked' if asked else ''}".replace("/", "+")
    if place not in PLACES:
        begin = 6900
        intro = ["--card1", str(base.BUILD / "cards" / f"foes{place}.mcd".replace("/", "+")), "--card1-scratch"]
        for when, key in CONTINUE:
            intro += ["--press", f"cd:9+{when}", key]
    else:
        source, begin = PLACES[place]
        rows = [row for row in Path(source).read_text().splitlines(keepends=True)
                if not row.startswith("pass:") or int(row.split()[0][5:]) < begin]
        route = LOGS / f"{name}.press"
        route.write_text("".join(rows))
        intro = ["--press-file", str(route)]
    frames = begin + passes
    cmd = base.GAME + ["--aim-2.0", "--no-audio", "--frames", str(frames), *intro]
    for t in range(begin + 160, frames - 120, 40):
        cmd += ["--press", f"pass:{t}", ("SQUARE" if slot == 1 else "TRIANGLE") + ",6"]
    for t in pictures:
        cmd += ["--dump-at", f"pass:{t}", str(LOGS / f"pass{t}.png")]
    env = {k: v for k, v in os.environ.items() if k not in ("GENERATE", "DRAW", "FAULT", "HOLD", "SEED", "LOOKS", "QUESTIONS", "TOP")}
    # each run its own default card folder: two runs of one route may not share a card
    env["XDG_DATA_HOME"] = str(LOGS.resolve() / f"data-{name}")
    env.update(SLOT=str(slot), BEGIN=str(begin), ASIDE=str(aside), **({"DRAW": "1"} if draw else {}))
    moves = None
    if looks is not None:
        moves = [line[5:] for line in looks if line.startswith("LOOK ")]
        if not moves and hold != 1:
            raise ValueError(f"{name}: no look to repeat")
        env["LOOKS"] = str((LOGS / f"{name}.looks").resolve())
        Path(env["LOOKS"]).write_text("\n".join(moves) + "\n")
    if asked:
        env["QUESTIONS"] = str((LOGS / f"{name}.questions").resolve())
        Path(env["QUESTIONS"]).write_text("\n".join(asked) + "\n")
    if fault:
        env["FAULT"] = fault
    if seed:
        env["SEED"] = str(seed)
    if top:
        env["TOP"] = top
    if hold:
        env["HOLD"] = str(begin + hold)
    mine = digest(cmd, {k: env[k] for k in ("SLOT", "BEGIN", "ASIDE", "DRAW", "FAULT", "SEED", "HOLD", "TOP") if k in env}, [moves, asked] if asked else moves) if KEEP or JUDGE else ""
    if JUDGE:
        lines = kept(name, mine)
    else:
        log = LOGS / f"{name}.log"
        with log.open("w") as out:
            proc = subprocess.run(cmd, stdout=out, stderr=out, env=env, timeout=1500)
        lines = log.read_text().splitlines()
        if proc.returncode:
            raise ValueError(f"{log.name}: exit {proc.returncode}: {lines[-6:]}")
        if KEEP:
            with gzip.open(KEEP / f"{name}.log.gz", "wt", compresslevel=4) as out:
                out.write("\n".join([f"KEPT {mine}", *lines]) + "\n")
    states(lines, frames + 1)
    whole(lines)
    return lines


# ---- the log: every stream the probe writes, and what makes it whole ----

INT, POINT, HEX = r"-?\d+", r"-?\d+,-?\d+,-?\d+", r"[0-9a-f]+"
FORMS = {tag: re.compile(form.replace("POINT", POINT).replace("INT", INT).replace("HEX", HEX)) for tag, form in {
    "ROWS": r"\d+( [A-Z]+ [1-9]\d* [1-9]\d*)+", "STATE": r"\d+ HEX", "PLAY": r"\d+ [01]", "PLACE": r"\d+( INT){5}", "LOOK": r"\d+ INT INT",
    "MARK": r"\d+ [01] INT INT \d+\.\d \d+ \d+( INT){3}", "WALL": r"\d+ [01]( INT){5}", "VIEW": r"\d+( INT){15} 0", "CHARGE": r"\d+ INT INT",
    "WEAPON": r"\d+", "MASKS": r"\d+( \d+){8}", "TABLE": r"\d+( \d+,\d+,INT,INT,INT,\d+)*", "FOE": r"\d+( \d+){4}( INT){3} [0-9a-f]{8} [01]", "SOLID": r"\d+( INT){6}",
    "TAKEN": r"\d+ \d+ \d+", "SHOT": r"\d+ \d+( INT){8}", "SPARK": r"\d+ \d+( INT){4}", "PATH": r"\d+( POINT)*", "MODE": r"\d+ \d+ INT INT", "LIFE": r"\d+ \d+ INT",
    "AIMS": r"\d+ \d+ (0|1( INT){3})", "TOUCH": r"\d+ \d+ [01]", "RESTS": r"\d+ \d+ [01] [01]", "SOLIDHIT": r"\d+ \d+ INT INT", "MAPHIT": r"\d+ \d+( INT){3}",
    "AHEAD": r"\d+ \d+( POINT)+( S,POINT| B,POINT,POINT)?", "AHEADNUDGED": r"\d+ \d+( INT,POINT)*", "TOPSET": r"\d+( INT){3} box( INT){4} top INT", "WHOLE": r"\d+ \d+( INT){4}",
    "ANSWER": r"\d+ \d+ (-1|\d+ S POINT|\d+ POINT,POINT)", "FLOWN": r"\d+ \d+( POINT)+", "STOOD": r"\d+ \d+( POINT)+", "ASKED": r"\d+ \d+ POINT", "NUDGED": r"\d+ \d+( INT,POINT)*",
}.items()}
ANSWERS = ("ANSWER", "FLOWN", "STOOD", "ASKED", "NUDGED")   # run() adds them from the second replay, whose own ROWS counted them
OTHERS = re.compile(r"pc_game: .*|Mega Man Legends \d.*")   # the game's own lines, which share the log; anything else is a piece of a row
SLOTTED = ("SHOT", "SPARK", "TAKEN", "MODE", "LIFE", "AIMS", "TOUCH", "RESTS", "AHEAD", "AHEADNUDGED", "SOLIDHIT", "MAPHIT", *ANSWERS)   # pass and pool slot first


def whose(lines, t, k):
    """The shot a row of pass t and slot k is of, by its launch row, for a message."""
    found = None
    for f in (x.split() for x in lines if x.startswith("SHOT ")):
        if f[2:4] == [str(k), "0"] and f[1].isdigit() and int(f[1]) <= t:
            found = int(f[1])
    return f"shot {found} slot {k}, pass {t}" if found is not None else f"slot {k}, pass {t}, of no launch"


def formed(lines):
    """Every row of the probe is whole by its form, its name is known, and no stream's passes go backwards. Inside one pass its rows may stand in any
    order: the game's events come as they come. Held before anything groups or sorts the rows."""
    last = {}
    for line in lines:
        tag, _, rest = line.partition(" ")
        if tag not in FORMS:
            if not OTHERS.fullmatch(line):
                raise ValueError(f"a line that is no row of a known name and none of the game's: {line[:80]!r}")
            continue
        if not FORMS[tag].fullmatch(rest):
            at = re.match(r"(\d+) (\d+)\b", rest) if tag in SLOTTED else None
            raise ValueError(f"a broken {tag} row{' of ' + whose(lines, int(at[1]), int(at[2])) if at else ''}: {line[:80]}")
        if tag != "WEAPON":
            t = int(rest.split(" ", 1)[0])
            if t < last.get(tag, 0):
                raise ValueError(f"{tag}: a row of pass {t} after one of pass {last[tag]}")
            last[tag] = t


def counted(lines):
    """The rows and fields of each pass against ROWS, the probe's own count of them, from pass 0 to the last STATE."""
    have, size, t, end = Counter(), Counter(), 0, None
    for line in lines:
        tag, _, rest = line.partition(" ")
        if tag != "ROWS":
            if tag in FORMS:
                have[tag] += 1
                size[tag] += line.count(" ")
                end = int(rest.split(" ", 1)[0]) if tag == "STATE" else end
            continue
        at, *said = rest.split()
        if int(at) != t:
            raise ValueError(f"ROWS: the row of pass {at} where that of pass {t} belongs")
        rows, fields = dict(zip(said[::3], map(int, said[1::3]))), dict(zip(said[::3], map(int, said[2::3])))
        for tag in sorted(rows.keys() | have.keys()):
            if (have[tag], size[tag]) != (rows.get(tag, 0), fields.get(tag, 0)):
                raise ValueError(f"pass {t}: {have[tag]} {tag} rows with {size[tag]} fields, the probe wrote {rows.get(tag, 0)} with {fields.get(tag, 0)}")
        have, size, t = Counter(), Counter(), t + 1
    left = sorted(set(have) - set(ANSWERS))
    if left or end != t - 1:
        raise ValueError(f"rows after the last ROWS row, of pass {t - 1}: {left}; the last state is of pass {end}")


def dated(lines):
    """Does this log have the probe's count of its rows? One without it cannot show that a row is missing: a GAP. With OLD its other rows must do, by
    what they prove of each other (consistent); a weapon that steers is refused all the same, for a step with no home left no row then."""
    if any(x.startswith("ROWS ") for x in lines):
        return True
    if not OLD:
        raise ValueError("GAP: no ROWS rows, a log of an older probe: it cannot tell a missing row")
    weapon = next((x.split()[1] for x in lines if x.startswith("WEAPON ")), None)   # the runs without the sight have no such row
    if weapon in map(str, STEERS):
        raise ValueError(f"GAP: weapon {weapon} steers and this log is of an older probe: it cannot tell a missing AIMS row from a step without a home")
    return False


def whole(lines):
    """Any log as the probe wrote it: rows of their form, in order, none lost or doubled."""
    full_count = dated(lines)
    formed(lines)
    if full_count:
        counted(lines)


def table(lines, tag):
    rows = {}
    for line in lines:
        name, _, rest = line.partition(" ")
        if name == tag:
            fields = rest.split()
            rows.setdefault(int(fields[0]), []).append(fields[1:])
    return rows


def one_each(lines, tag, passes):
    """The one row of `tag` in each of the passes; a pass without it or with two is a broken log."""
    rows = table(lines, tag)
    if list(rows) != list(passes) or any(len(row) != 1 for row in rows.values()):
        raise ValueError(f"{tag}: not one row in each of the {len(passes)} passes")
    return {t: row[0] for t, row in rows.items()}


def keyed(lines, tag):
    """The rows of `tag` by pass and pool slot, each pair once."""
    out = {}
    for t, rows in table(lines, tag).items():
        for k, *data in rows:
            if (t, int(k)) in out:
                raise ValueError(f"two rows {tag} {t} {k}: {whose(lines, t, int(k))}")
            out[t, int(k)] = data
    return out


def tracks(lines, passes):
    """Every shot from the pass in which the game took its slot to the last one it lived in: (pass, slot, last pass). The game's allocator
    names the shots; every SHOT and every SPARK row belongs to exactly one of them. A shot from before the measured passes is left out,
    by its taking."""
    live, ends = keyed(lines, "SHOT"), keyed(lines, "SPARK")
    kind = 128 + int(weapon_of(lines))
    left, sparks = set(live), set(ends)
    out, early = [], 0
    for (t, k), (what,) in sorted(keyed(lines, "TAKEN").items()):
        if int(what) != kind:
            continue
        end = first = max(t, passes[0])
        if t < passes[0] and (first, k) not in live:
            continue   # it ended before the measured passes
        while (end, k) in left:
            if (live[end, k][0] == "0") != (end == t):
                raise ValueError(f"shot {t} {k}: a launch row in pass {end}, or none at its launch")
            left.remove((end, k))
            end += 1
        if end == first:
            raise ValueError(f"shot {t} {k}: the game launched it, the log has no row of it")
        if (end, k) not in sparks:
            raise ValueError(f"unfinished shot {t} {k}: last seen {end - 1}, no end in the next pass")
        sparks.remove((end, k))
        if t < passes[0]:
            early += 1
        elif end - 1 == t:
            raise ValueError(f"shot {t} {k}: only its launch")
        else:
            out.append((t, k, end - 1))
    if left or sparks:
        raise ValueError(f"rows of no launch: SHOT {sorted(left)[:3]}, SPARK {sorted(sparks)[:3]}")
    return out


def weapon_of(lines):
    rows = [line.split()[1] for line in lines if line.startswith("WEAPON ")]
    if len(rows) != 1:
        raise ValueError(f"{len(rows)} WEAPON rows")
    return rows[0]


def answered(row):
    """An ANSWER row: "free" where neither the map nor a solid object is on that flight, else (the step, the two ends of its first blocked part,
    or twice the point that touches an object)."""
    if row == ["-1"]:
        return "free"
    if len(row) == 3 and row[1] == "S" and int(row[0]) >= 0:
        at = tuple(map(int, row[2].split(",")))
        if len(at) == 3:
            return int(row[0]), (at, at)
    ends = tuple(map(int, row[1].split(","))) if len(row) == 2 else ()
    if len(ends) != 6 or int(row[0]) < 0:
        raise ValueError(f"a broken ANSWER row {row}")
    return int(row[0]), (ends[:3], ends[3:])


def flights(lines, tag):
    """The rows FLOWN or STOOD by pass and slot: the points of a flight, whole units."""
    out = {}
    for key, row in keyed(lines, tag).items():
        out[key] = [tuple(map(int, field.split(","))) for field in row]
        if any(len(p) != 3 for p in out[key]):
            raise ValueError(f"a broken {tag} row {key}")
    return out


def nudges(lines, tag):
    """The rows NUDGED or AHEADNUDGED by pass and slot: {step: where the object the shot rests on put it after that step}."""
    out = {}
    for key, row in keyed(lines, tag).items():
        rows = [tuple(map(int, field.split(","))) for field in row]
        if any(len(r) != 4 for r in rows) or [r[0] for r in rows] != sorted({r[0] for r in rows}):
            raise ValueError(f"a broken {tag} row {key}")
        out[key] = {r[0]: r[1:] for r in rows}
    return out


def count_launches(lines, shots, passes):
    """The launches against the weapon's charge, a halfword of the player's record that the game lowers by one for each shot. Weapon 1's
    fills up again: in a pass that filled it the shot cannot be seen in it. Weapon 6 throws several for one."""
    slot = int(weapon_of(lines))
    charge = {t: tuple(map(int, row)) for t, row in one_each(lines, "CHARGE", passes).items()}
    if any(value == 0x7FFF for value, _ in charge.values()):
        raise ValueError("a charge without end counts nothing")
    fired = {}
    for t, *_ in shots:
        fired[t] = fired.get(t, 0) + 1
    seen = 0
    for before, t in zip(passes, passes[1:]):
        used = charge[before][0] - charge[t][0]
        if slot == 6:
            wrong = (used > 0) != (t in fired)
        elif slot == 1 and charge[t][0] in (charge[t][1], charge[t][1] - 1) and used <= 0:
            continue
        else:
            wrong = used != fired.get(t, 0)
        if wrong:
            raise ValueError(f"pass {t}: the game's charge went down by {used}, the log has {fired.get(t, 0)} launches")
        seen += used
    return seen


# ---- the game's walk over its table: Nearobj_collide_pairs and Nearobj_pair_collide (src/main/nearobj_collide.c), from the game's C alone ----

def eighth(n):
    """C's n / 8: towards zero."""
    return n // 8 if n >= 0 else -(-n // 8)


def word(n):
    """n as a signed 32-bit word."""
    return (n + 0x80000000) % 0x100000000 - 0x80000000 if isinstance(n, int) else n   # fractions: only in lenient()


def weights(flags):
    """The weights of the second point: 8 >> merge bits apart; a sphere of its own has the first only."""
    merge = flags >> 9 & 3
    return range(0, 9, 8 >> merge) if merge else (0,)


def pair_meets(a, a2, b, b2):
    """One call of Nearobj_pair_collide. a, b: the first rows (flags, id, x, y, z, value) of both walks; a2, b2: the rows after them."""
    ra, ra2, rb, rb2 = ((row[0] & 0x1FF) * 4 for row in (a, a2, b, b2))
    for p, q in zip(a[2:5], b[2:5]):
        if not 0 <= p - q + ra + rb <= 2 * (ra + rb):
            return False
    for i in weights(a[0]):
        for j in weights(b[0]):
            gap = [eighth(p * (8 - i) + p2 * i - (q * (8 - j) + q2 * j)) for p, p2, q, q2 in zip(a[2:5], a2[2:5], b[2:5], b2[2:5])]
            reach = eighth(ra * (8 - i) + ra2 * i + rb * (8 - j) + rb2 * j)
            if word(reach * reach) >= word(sum(d * d for d in gap)):
                return True
    return False


def marked_by(rows, masks, ident):
    """The top byte the walk leaves in the mark of the object `ident`: the values of all it met. Every call moves the index of a joined pair on
    to its second row, also the outer loop's: which rows meet later depends on it."""
    out, i, n = 0, 0, len(rows)
    while i < n - 1:
        j = i + 1
        while j < n:
            a, b = rows[i], rows[j]
            if masks[a[0] >> 13] << (b[0] >> 13) & 0x80 and a[1] != b[1]:
                ends = i + (a[0] & 0x600 != 0), j + (b[0] & 0x600 != 0)
                if ends[1] >= n:
                    raise ValueError("a joined row without its second")
                last = rows[ends[0]], rows[ends[1]]
                if ident in (last[0][1], last[1][1]) and pair_meets(a, last[0], b, last[1]):
                    for mine, other in (last, last[::-1]):
                        if mine[1] == ident:
                            out |= other[5] >> 24
                i, j = ends
            j += 1
        i += 1
    return out


def spheres_table(row):
    """The rows of a TABLE line. A row with other than six fields is refused."""
    out = [tuple(map(int, field.split(","))) for field in row]
    if any(len(r) != 6 for r in out) or len(out) > 64:
        raise ValueError("a broken TABLE row")
    return out


def place_in(launch, later, ident):
    """Where the shot's rows stand in the table of its launch pass, had it registered there: the order of the table it registered in first."""
    at = next(n for n, r in enumerate(later) if r[1] == ident)
    before = {r[1] for r in later[:at]}
    if any(r[1] == ident for r in launch):
        raise ValueError(f"object {ident} registered before its launch")
    place = max((n + 1 for n, r in enumerate(launch) if r[1] in before), default=0)
    while place < len(launch) and 0x10 <= launch[place][1] < ident:   # another shot, gone since: the pool goes by slot
        place += 1
    return place


def meets(shot, own):
    """Do the shot's rows `own` meet anything in the table of its launch pass that ends a shot?"""
    rows = shot["launch"]
    return marked_by(rows[:shot["place"]] + own + rows[shot["place"]:], shot["masks"], shot["ident"]) != 0


def leftovers(lines, flown, live, masks, tables):
    """The mark a shot shows in its launch pass, before it registers anything: the game does not clear it when it takes a slot, so it is what
    the slot's last user left. No step reads it then. A shot that registered once more in the pass that freed it may have met something there:
    the walk adds to the mark. {(pass, slot): that value}, for each slot whose last user was a shot of this log."""
    users, last, out = {}, {(t, k): end for t, k, end in flown}, {}
    for t, k in sorted(keyed(lines, "TAKEN")):
        if (t, k) in last and users.get(k) in last:
            end = last[users[k]]
            mark, ident = live[end, k][4], live[end, k][7]
            rows = spheres_table(tables[end + 1][0])
            out[t, k] = mark | marked_by(rows, masks, ident) if any(r[1] == ident for r in rows) else mark
        users[k] = t, k
    return out


def ways_on(lines):
    """The AHEAD rows by pass and slot: (the points of the way on, the two ends of the first blocked part of its last step or None)."""
    out = {}
    for key, fields in keyed(lines, "AHEAD").items():
        wall = None
        if fields and fields[-1].startswith("S,"):
            at = tuple(map(int, fields.pop()[2:].split(",")))
            if len(at) != 3:
                raise ValueError(f"a broken AHEAD row {key}")
            wall = at, at
        elif fields and fields[-1].startswith("B,"):
            ends = tuple(map(int, fields.pop()[2:].split(",")))
            if len(ends) != 6:
                raise ValueError(f"a broken AHEAD row {key}")
            wall = ends[:3], ends[3:]
        points = [tuple(map(int, field.split(","))) for field in fields]
        if not points or any(len(p) != 3 for p in points):
            raise ValueError(f"a broken AHEAD row {key}")
        out[key] = points, wall
    return out


def placed(foes):
    """What of the foes' rows decides whether a shot meets them: whose they are, their sizes and places."""
    return sorted((f[0], f[2], *f[4:7]) for f in foes)


def strayed(launch, now):
    """The places of the solid objects that did not stand in the same place at the launch and in the shot's last pass, where the probe tested them."""
    return sorted({tuple(map(int, o[3:6])) for a, b in ((launch, now), (now, launch)) for o in a if o not in b})


def matched(lines, tag, got, want, why):
    """The keys (pass, slot) of a stream against those another stream says it must have."""
    for lost, keys in ((True, want - got), (False, got - want)):
        if keys:
            t, k = min(keys)
            raise ValueError(f"{whose(lines, t, k)}: {f'no {tag} row, {why}' if lost else f'a {tag} row too many, nobody asked for it'} ({len(keys)} such)")


def foes_in(rows, masks):
    """The FOE rows a TABLE makes, but for the kind: the spheres of other objects that end a shot (foe_row in the probe)."""
    return [(ident, (flags & 0x1FF) * 4, flags >> 13, x, y, z, f"{value:08x}", int(flags & 0x600 != 0))
            for flags, ident, x, y, z, value in rows if ident >= 0x20 and value >> 24 and masks[flags >> 13] << 2 & 0x80]


def foe_key(f):
    """A FOE row as foes_in() has it: all but the kind."""
    return int(f[0]), *map(int, f[2:7]), f[7], int(f[8])


def in_table_order(foes, tables, masks):
    """The FOE rows of each pass in the order of its TABLE, whatever order the log has them in: which sphere of an object a shot met is told by its place
    among them. After consistent(), which held the two to be the same rows."""
    out = {}
    for t, rows in foes.items():
        want = foes_in(spheres_table(tables[t][0]), masks)
        out[t] = sorted(rows, key=lambda f: want.index(foe_key(f)))
    return out


def consistent(lines, passes, shots, live, marks, tables, masks, slot):
    """What the streams say of each other: each row that another one calls for is there once, and none besides."""
    moving = {key for key, data in live.items() if data[0] != 0}
    own = {(u, k): end for t, k, end in shots for u in range(t, end + 1)}
    step = "one for each SHOT row past the launch"
    matched(lines, "AIMS", set(keyed(lines, "AIMS")), moving if slot in STEERS else set(), "one for each step of a shot that steers")
    matched(lines, "TOUCH", set(keyed(lines, "TOUCH")), moving, step)
    matched(lines, "LIFE", set(keyed(lines, "LIFE")), moving, step)
    matched(lines, "MODE", set(keyed(lines, "MODE")), {(t + 1, k) for t, k, _ in shots}, "one for the pass after each launch")
    matched(lines, "RESTS", set(keyed(lines, "RESTS")) - moving, set(), step)
    maps = Counter((t, int(r[0])) for t, rows in table(lines, "MAPHIT").items() for r in rows)
    for (t, k), n in sorted(maps.items()):
        if (t, k) in own and (n > 1 or t != own[t, k]):
            raise ValueError(f"{whose(lines, t, k)}: {n} MAPHIT rows, its last pass is {own[t, k]}")
    fired = Counter(t for (t, _), data in live.items() if data[0] == 0)
    paths, foes, objects, places = (table(lines, tag) for tag in ("PATH", "FOE", "SOLID", "PLACE"))
    busy = {t for t, _ in live}
    for tag, rows in (("PATH", paths), ("FOE", foes), ("SOLID", objects), ("PLACE", places)):
        if not rows.keys() <= set(passes):
            raise ValueError(f"{tag}: rows outside the measured passes")
    for t in passes:
        spheres, mark = spheres_table(tables[t][0]), marks[t][0]
        near = [foe_key(f) for f in foes.get(t, [])]
        held = objects.get(t, [])
        for tag, got, want in (("PATH", len(paths.get(t, [])), fired[t]), ("TABLE", len(spheres), int(mark[4])), ("PLACE", len(places.get(t, [])), int(t % 50 == 0)),
                               ("SOLID", len(held), int(mark[5]) if t in busy or t % 50 == 0 else 0)):
            if got != want:
                raise ValueError(f"pass {t}: {got} in {tag}, there were {want}")
        if len(set(map(tuple, held))) != len(held):
            raise ValueError(f"pass {t}: two SOLID rows of one object")
        if sorted(near) != sorted(foes_in(spheres, masks)):
            raise ValueError(f"pass {t}: its FOE rows are not those of its TABLE")


def launches(lines):
    """Every shot the game launched: the mark and view of its launch pass, its real end, and what was there."""
    full_count = dated(lines)
    formed(lines)
    passes = list(table(lines, "PLAY"))
    ran = max(table(lines, "STATE"), default=-1) + 1
    states(lines, ran)
    if not passes or passes != list(range(passes[0], ran)):
        raise ValueError("the measured passes have a gap")
    marks, walls, views, play, tables = ({t: [row] for t, row in one_each(lines, tag, passes).items()} for tag in ("MARK", "WALL", "VIEW", "PLAY", "TABLE"))
    foes, sparks = table(lines, "FOE"), table(lines, "SPARK")
    live = {key: list(map(int, data)) for key, data in keyed(lines, "SHOT").items()}
    shots = tracks(lines, passes)
    count_launches(lines, shots, passes)
    slot = int(weapon_of(lines))
    masks = list(map(int, one_each(lines, "MASKS", passes[:1])[passes[0]]))
    if len(masks) != 8:
        raise ValueError("MASKS: not eight")
    consistent(lines, passes, shots, live, marks, tables, masks, slot)
    foes = in_table_order(foes, tables, masks)
    leftover, ahead = leftovers(lines, shots, live, masks, tables), ways_on(lines)
    paths, looks = table(lines, "PATH"), table(lines, "LOOK")
    aims = {key: tuple(map(int, row[1:])) if row[0] == "1" else None for key, row in keyed(lines, "AIMS").items()}   # None: the row says "no home"
    flown, stood = flights(lines, "FLOWN"), flights(lines, "STOOD")
    nudged, ahead_nudged = nudges(lines, "NUDGED"), nudges(lines, "AHEADNUDGED")
    modes, rests = keyed(lines, "MODE"), keyed(lines, "RESTS")
    objects = table(lines, "SOLID")
    lives = {key: int(row[0]) for key, row in keyed(lines, "LIFE").items()}
    answers = {key: answered(row) for key, row in keyed(lines, "ANSWER").items()}
    asked = {key: row[0] for key, row in flights(lines, "ASKED").items()}
    touches = {key: row for key, row in keyed(lines, "TOUCH").items()}
    solids, maps = ({(t, int(r[0])): r for t, rows in table(lines, tag).items() for r in rows} for tag in ("SOLIDHIT", "MAPHIT"))
    out = []
    for t, k, end in shots:
        if t in looks:
            raise ValueError(f"the look moved in the launch pass {t}")
        _, x, y, z, struck, solid, sub, ident = live[end, k]
        view = list(map(int, views[t][0]))
        truth = base.project(view, (x, y, z))
        def at(rows):
            shown, px, py, *_ = rows[t][0]
            return (int(px), int(py)) if shown == "1" else None
        near = None
        for foe in foes.get(end - 1, []) + foes.get(end, []):
            gap = math.dist((x, y, z), tuple(map(int, foe[4:7]))) - int(foe[2])
            if near is None or gap < near[0]:
                near = gap, foe
        moved = drift = None
        if near is not None:
            first = [f for f in foes.get(t, []) if f[0] == near[1][0] and f[2] == near[1][2]]
            if first:
                moved = math.dist(tuple(map(int, first[0][4:7])), tuple(map(int, near[1][4:7])))
                if moved:
                    try:
                        drift = math.dist(base.project(view, tuple(map(int, first[0][4:7]))), base.project(view, tuple(map(int, near[1][4:7]))))
                    except (ValueError, ZeroDivisionError):
                        pass
        mark, wall = at(marks), at(walls)
        left = [tuple(map(int, row[1:])) for row in sparks.get(end + 1, []) if int(row[0]) == k]
        if len(left) != 1:
            raise ValueError(f"shot {t} {k}: {len(left)} ends")
        solid = int(solids[end, k][1]) if (end, k) in solids else 0
        on_map = (end, k) in maps
        left = [left[0][:3]]
        pushed = tuple(map(int, maps[end, k][1:])) if on_map else None
        if on_map and (len(pushed) != 3 or slot != 8 and not solid and pushed != left[0]):   # weapon 8 moves a step on as it is freed
            raise ValueError(f"shot {t} {k}: the map left it at {pushed}, its end is {left[0]}")
        spark = math.dist(mark, base.project(view, left[0])) if mark else None
        flight = [tuple(live[u, k][1:4]) for u in range(t, end + 1)]
        # the walk as this file has it against the game's own word, in every pass of the flight: it must give the mark the game left
        full = [spheres_table(tables[u][0]) for u in range(t, end + 1)]
        own = [[r for r in rows if r[1] == ident] for rows in full]
        for u, rows in zip(range(t, end + 1), full):
            if u == t and not own[0]:
                if live[t, k][4] != leftover.get((t, k), live[t, k][4]):
                    raise ValueError(f"shot {t} {k}: its launch row has the mark {live[t, k][4]:#x}, its slot was left with {leftover[t, k]:#x}")
                continue
            if marked_by(rows, masks, ident) != live[u, k][4]:
                raise ValueError(f"shot {t} {k}, pass {u}: the walk gives {marked_by(rows, masks, ident):#x}, the game {live[u, k][4]:#x}")
        # the solid objects' test the flights that were not flown are put to, against the game's own word in every pass of this one
        for u in range(t + 1, end + 1):
            if touches.get((u, k)) != [str(int((u, k) in solids))]:
                raise ValueError(f"shot {t} {k}, pass {u}: the probe's test of the solid objects says {touches.get((u, k))}, the game {solids.get((u, k))}")
        for u in range(t + 1, end + 1):   # the game must forget the object under a shot that steers, and only under such a one: the standing flights count on it
            if (u, k) in rests and (len(rests[u, k]) != 2 or rests[u, k][0] == rests[u, k][1]):
                raise ValueError(f"shot {t} {k}, pass {u}: it steers and its record names the object it rests on: {rests[u, k]}")
        mode = modes.get((t + 1, k), ())
        if len(mode) != 2 or mode[0] != mode[1]:
            raise ValueError(f"shot {t} {k}: the sight's record and the shot's have the modes {mode}")
        # its range: one step less in each pass, and none left where it ended at nothing
        steps = [lives.get((u, k)) for u in range(t + 1, end + 1)]
        if None in steps or steps[0] != -1 and steps != list(range(steps[0], steps[0] - len(steps), -1)) or steps[0] == -1 and set(steps) != {-1}:
            raise ValueError(f"shot {t} {k}: the steps it has left are {steps}")
        if not struck and not solid and not on_map and steps[-1] != 0:   # -1: weapon 10 has no range, something must have stopped it
            raise ValueError(f"shot {t} {k}: it ended at nothing with {steps[-1] if steps[-1] > 0 else 'no end to its'} steps left")
        first = next((n for n, rows in enumerate(own) if rows), None)
        if first is None:
            raise ValueError(f"shot {t} {k} registered no sphere")
        out.append(dict(life=steps[0], left_steps=steps[-1], answer=answers.get((end, k)), nudged=nudged.get((end, k)), ahead_nudged=ahead_nudged.get((end, k)), slot=slot, masks=masks, ident=ident, own=own, ahead=ahead.get((end, k)), launch=full[0], place=place_in(full[0], full[first], ident) if first else 0, play=play[t][0][0] == "1", view=view, aims=[aims[u, k] if slot in STEERS else None for u in range(t + 1, end + 1)], flown=flown.get((end, k)), stood=stood.get((end, k)),
                        asked=asked.get((end, k)), strayed=strayed(objects.get(t, []), objects.get(end, [])),
                        calm=all(placed(foes.get(u, [])) == placed(foes.get(t, [])) for u in range(t, end + 1)), foes=[foes.get(u, []) for u in range(t, end + 2)], rest=all(sorted(f for f in foes.get(u, []) if f[0] == near[1][0]) ==
                                                         sorted(f for f in foes.get(t, []) if f[0] == near[1][0])
                                                         for u in range(t, end + 1)) if near else None,
                        flight=flight, sight=[tuple(map(int, at.split(","))) for at in paths[t][0]], near=foes.get(t, []), trace=tuple(map(int, marks[t][0][6:9])), left=pushed or left[0], spark=spark, t=t, k=k, passes=end - t, end=(x, y, z), struck=struck, solid=solid, on_map=on_map, sub=sub, drift=drift, truth=truth, mark=mark, wall=wall,
                        error=math.dist(mark, truth) if mark else None, before=math.dist(wall, truth) if wall else None,
                        foe=near[1] if near else None, gap=near[0] if near else None, moved=moved))
    met = {key for key, data in live.items() if data[0] != 0 and data[4] != 0} if slot in (1, 10) else set()
    for tag in ("AHEAD", "AHEADNUDGED"):
        matched(lines, tag, set(keyed(lines, tag)), met, "one for each struck shot of weapons 1 and 10")
    if full_count:
        counted(lines)
    return out


# ---- the verdict ----

STEERS = (1, 8)   # Projectile_step_homing, Shl08_update_homing_shot
TURNED = (2, 8)   # each launch turned by random draws; the sight shows one launch for all
LIMIT = 4.0   # PS1 pixels: the walls' own limit (crosshair.py, limit)


def side(shot, foe):
    """Where a foe stood at the launch, from the shot's own flight: (its distance to the flown path less its radius, whether it lies
    farther along the last step's direction than the end, its distance to that extended line less its radius)."""
    centre, radius = tuple(map(int, foe[4:7])), int(foe[2])
    a, b = shot["flight"][-2:]
    step = [q - p for p, q in zip(a, b)]
    size = math.hypot(*step)
    if not size:
        raise ValueError("a shot without a last step")
    along = sum((c - q) * d for c, q, d in zip(centre, b, step)) / size
    off = math.dist(centre, [q + along * d / size for q, d in zip(b, step)])
    return min(segment(centre, p, q) for p, q in zip(shot["flight"], shot["flight"][1:])) - radius, along > 0, off - radius


def still(shot):
    """Where this shot, as it really flew, first meets a foe where it stood at the launch. None: nothing of the launch is on the way."""
    for point, mine in zip(shot["flight"], shot["own"]):
        if mine and meets(shot, mine):
            return point
    return None


NEAR = 500   # world units: a solid object whose middle lies this near to a flight may reach it (the door of stage 20 is met 234 from its middle)


def segment(centre, p, q):
    """The distance of a point to the line from p to q."""
    d = [v - u for u, v in zip(p, q)]
    n = sum(v * v for v in d)
    f = 0 if not n else min(1, max(0, sum((c - u) * v for c, u, v in zip(centre, p, d)) / n))
    return math.dist(centre, [u + f * v for u, v in zip(p, d)])


def settled(shot, points):
    """A flight that was not flown is put to the solid objects where they were in the shot's last pass: with one near it that had moved since the
    launch there is no verdict."""
    for at in shot["strayed"]:
        if any(segment(at, p, q) < NEAR for p, q in zip(points, points[1:] or points)):
            raise ValueError(f"shot {shot['t']}: no telling, the solid object at {at} moved near a flight that was not flown")


def onward(shot):
    """Where a shot that a foe came to meet would have ended had nobody moved: on along its way, at a foe where that stood at the launch or at
    the map, whichever is first (the game asks for a foe's mark before it asks the map). As the two ends of a line."""
    if shot["ahead"] is None:
        raise ValueError(f"shot {shot['t']}: struck, no AHEAD row")
    if shot["ahead_nudged"] is None:
        raise ValueError(f"shot {shot['t']}: struck, no AHEADNUDGED row")
    points, wall = shot["ahead"]
    if len(points) > 1 and points[0] == points[1]:
        raise ValueError(f"shot {shot['t']}: its AHEAD row stands still")
    if points[0] != shot["flight"][-1] or not shot["own"][-1]:
        raise ValueError(f"shot {shot['t']}: its AHEAD row starts elsewhere")
    left = shot["left_steps"]
    if left >= 0 and (len(points) > left + 1 or wall is None and len(points) == left + 1):   # its range ends before that
        points, wall = points[:left + 1], (points[left],) * 2
    way = [shot["flight"][-2], *points]
    ends = lambda n: settled(shot, points[:n + 1])
    for n, (before, point) in enumerate(zip(way[1:], way[2:]), 1):
        before = shot["ahead_nudged"].get(n - 1, before)
        # the shot's first row goes with the point, the second with the point before
        shifts = [[p - q for p, q in zip(point, way[1])]] + [[p - q for p, q in zip(before, way[0])]] * (len(shot["own"][-1]) - 1)
        if meets(shot, [(*r[:2], *(v + d for v, d in zip(r[2:5], shift)), r[5]) for r, shift in zip(shot["own"][-1], shifts)]):
            ends(n)
            return point, point
    if wall is None:
        raise ValueError(f"shot {shot['t']}: no telling where it would have ended, nothing on {len(points)} steps")
    ends(len(points))
    return wall


def surface(shot):
    """The flat surface the last step of the flight crossed, as (axis, coordinate): the game pushed the shot back onto it along that axis. None:
    it pushed along several, or to a place the last step did not cross (a slope, an edge)."""
    a, b = shot["flight"][-2:]
    left = shot["left"]
    pushed = [i for i in range(3) if left[i] != b[i]]
    if len(pushed) != 1 or a[pushed[0]] == b[pushed[0]]:
        return None
    i = pushed[0]
    return (i, left[i]) if 0 <= (left[i] - a[i]) / (b[i] - a[i]) <= 1 else None


def crossing(a, b, axis, value):
    f = (value - a[axis]) / (b[axis] - a[axis])
    return tuple(u + f * (v - u) for u, v in zip(a, b))


WHOLE = 2.0   # world units: the shot and the sight each round every point to whole ones


def contact(shot):
    """Where the flight met the map, as the two ends of a line. On a known flat surface: the part of the flight that lies as near to it as
    whole units put a second shot of the same aim. That is a point where it flies into a wall, and long where it grazes one. Else the last step, for the log tells no more than that the shot met it on that step."""
    a, b = shot["flight"][-2:]
    flat = surface(shot)
    if flat is None:
        return a, b
    point, size = crossing(a, b, *flat), math.dist(a, b)
    slope = abs(b[flat[0]] - a[flat[0]]) / size
    before, after = min(WHOLE / slope, math.dist(shot["flight"][0], point)), min(WHOLE / slope, FAR * size)
    return tuple(tuple(p + n * (v - u) / size for p, u, v in zip(point, a, b)) for n in (-before, after))


def middles(foes):
    """Every foe row or joined pair: (its id and place in the foe's list, the point a shot steers to)."""
    out, seen, k = [], {}, 0
    while k < len(foes):
        joined = foes[k][8] == "1" and k + 1 < len(foes) and foes[k + 1][0] == foes[k][0]
        first = tuple(map(int, foes[k][4:7]))
        if joined:
            first = tuple((u + int(v)) >> 1 for u, v in zip(first, foes[k + 1][4:7]))
        n = seen[foes[k][0]] = seen.get(foes[k][0], -1) + 1
        out.append(((foes[k][0], n), first))
        k += 1 + joined
    return out


def follows(shot):
    """Did this shot steer to a foe that was not where it stood at the launch, or moved on? (The point read in its last pass led no step.)"""
    homes = {at for at in shot["aims"][:-1] if at is not None}
    return len(homes) > 1 or bool(homes) and not homes & {at for _, at in middles(shot["near"])}


FAR = 64   # steps: farther than any weapon flies; FLY in the probe


def standing_home(shot):
    """Where the point this shot steered to was at its launch, by the foe it belongs to; 0, 0, 0 (the game's own word for none) if it steered to none."""
    if not 0 < shot["life"] <= FAR:
        raise ValueError(f"shot {shot['t']}: a range of {shot['life']} steps")
    if not any(shot["aims"]):
        return 0, 0, 0
    for u, home in enumerate(shot["aims"]):   # which row of which foe that is: registered in this pass before the shot's step, or in the one before
        names = [name for name, at in middles(shot["foes"][1 + u]) + middles(shot["foes"][2 + u]) if at == home]
        if names:
            break
    else:
        raise ValueError(f"shot {shot['t']}: steers to {shot['aims'][:1]}, no foe is there")
    stood = [at for name, at in middles(shot["near"]) if name == names[0]]
    if len(stood) != 1:
        raise ValueError(f"shot {shot['t']}: its foe {names[0]} was not there at the launch")
    return stood[0]


def steers_elsewhere(shot, slot):
    """Is this shot judged by a flight it did not fly? It followed a foe that moved, or another one came to meet it on its way. And every shot of
    weapons 2 and 8: their random turn decides what they meet and how they steer, and the sight shows one launch for all."""
    return slot in TURNED or slot in STEERS and (follows(shot) or bool(shot["struck"] and any(shot["aims"]) and not shot["rest"] and still(shot) is None))


def questions(lines, slot):
    """What the probe is asked in the second replay: the pass and slot of the shot's last row, its range in steps, where its foe stood at the launch."""
    return ["{} {} {} {},{},{}".format(*row) for row in sorted(
        (shot["t"] + shot["passes"], shot["k"], shot["life"], *standing_home(shot)) for shot in launches(lines) if shot["play"] and steers_elsewhere(shot, slot))]


def steered_end(shot, slot):
    """Where the flight the sight shows for this shot ends had its foe stood as at the launch, as the two ends of a line: at the first foe as it stood
    then, at a solid object or the map by the game's own answer, or at its range. The game asks for a foe's mark before it asks the map. The probe that computed
    this flight must have given the real one too, to the unit."""
    if None in (shot["answer"], shot["flown"], shot["stood"], shot["asked"], shot["nudged"]):
        raise ValueError(f"shot {shot['t']}: no answer for the flight at its standing foe")
    if shot["asked"] != standing_home(shot):
        raise ValueError(f"shot {shot['t']}: the answer is for a foe at {shot['asked']}, it stood at {standing_home(shot)}")
    real, points = shot["flight"][1:], shot["stood"]
    if shot["flown"][:len(real)] != real:
        raise ValueError(f"shot {shot['t']}: computed once more it flew {shot['flown']}, really {real}")
    if points[0] != real[0] or len(points) != shot["life"] + 1:
        raise ValueError(f"shot {shot['t']}: a flight of {len(points) - 1} steps from {points[0]}, asked for {shot['life']} from {real[0]}")
    step, wall = (len(points), None) if shot["answer"] == "free" else shot["answer"]
    if step >= len(points) and wall:
        raise ValueError(f"shot {shot['t']}: an answer for step {step} of {len(points) - 1}")
    like = next(rows for rows in shot["own"] if rows)   # the shot's own two rows: the point, the point before
    if len(like) != 2:
        raise ValueError(f"shot {shot['t']}: {len(like)} rows of such a shot")
    for n, (before, point) in enumerate(zip(points[:1] + points, points[:step + 1])):
        before = shot["nudged"].get(n - 1, before)
        # weapon 2 registers the point a step on and the point (Stg_near_obj_register), the others the point and the one before
        places = ([2 * p - q for p, q in zip(point, before)], point) if slot == 2 else (point, before)
        if meets(shot, [(*row[:2], *at, row[5]) for row, at in zip(like, places)]):
            settled(shot, points[:n + 1])
            return point, point
    settled(shot, points[:step + 1])
    return wall or (points[-1],) * 2


def outside(view, point):
    """Is this point out of the picture (or behind the eye)?"""
    try:
        x, y = base.project(view, point)
    except (ValueError, ZeroDivisionError):
        return True
    return not (0 <= x < 320 and 0 <= y < 240)


def expected(shot, slot):
    """Where the mark belongs, for any end of the shot, as the two ends of a line (one point twice, but at the map: contact): at a foe, where
    this flight meets the foes as they stood at the launch; else where it would have ended had nobody moved."""
    if shot["struck"]:
        if shot["foe"] is None:
            raise ValueError(f"shot {shot['t']}: struck without a foe")
        stood = still(shot)
        if shot["calm"] and stood != shot["end"]:
            raise ValueError(f"shot {shot['t']}: a standing foe was met at {shot['end']}, the registered spheres say {stood}")
    if steers_elsewhere(shot, slot):
        return steered_end(shot, slot)
    away = still(shot)   # also a foe of the launch that left the line before the shot came
    if away is not None:
        return away, away
    if shot["struck"]:
        return onward(shot)
    return contact(shot) if shot["on_map"] and not shot["solid"] else (shot["end"],) * 2


def replied(lines, shots, slot):
    """The second replay's rows: each of the five once for every shot in play that is judged by a flight it did not fly, and for no other."""
    want = {(s["t"] + s["passes"], s["k"]) for s in shots if s["play"] and steers_elsewhere(s, slot)}
    for tag in ANSWERS:
        matched(lines, tag, set(keyed(lines, tag)), want, "no answer for the flight at its standing foe")


def off_line(mark, view, line):
    """How far the mark lies from the picture of a line (its two ends, the same point twice for a point)."""
    p, q = (base.project(view, at) for at in line)
    d = [v - u for u, v in zip(p, q)]
    n = sum(v * v for v in d)
    f = 0 if not n else min(1, max(0, sum((m - u) * v for m, u, v in zip(mark, p, d)) / n))
    return math.dist(mark, [u + f * v for u, v in zip(p, d)])


def judge(lines, want, kinds, least, slot):
    """All shots of a run launched in play, each within the limit; `least` of them of the case's own kind: the game's records say what ended a
    shot, a sphere's mark, an object's contact or neither. The mark is measured against `expected`. Returns (the case's shots, their
    worst, worst to the real end at a foe that moved, its number, the other shots, their worst)."""
    every = launches(lines)
    # A scene took the pad from him between the press and the launch (Player_step_input did not run): nobody aims and no mark is drawn.
    shots = [s for s in every if s["play"]]
    marked = [s["t"] for s in every if not s["play"] and s["mark"] is not None]
    if marked:
        raise ValueError(f"a mark in a scene at {marked}")
    if want == "sphere":
        mine = [s for s in shots if s["struck"] and s["foe"] and int(s["foe"][1]) in kinds]
    elif want == "solid":
        mine = [s for s in shots if not s["struck"] and s["solid"]]
    elif want == "any":
        mine = shots
    else:
        mine = []
        for s in shots:
            if s["struck"] or s["solid"] or not s["on_map"]:
                continue
            for foe in s["near"]:
                gap, beyond, off = side(s, foe)
                if int(foe[1]) in kinds and (beyond and off < 0 if want == "behind" else not beyond and 0 < gap < 400):
                    mine.append(s)
                    break
    if len(mine) < least:
        raise ValueError(f"{len(mine)} of {len(shots)} shots are {want}, need {least}")
    replied(lines, every, slot)
    real, rest, over, moving = [], [], [], []
    for s in shots:
        own = any(s is m for m in mine)
        where = expected(s, slot)
        if own and s["struck"] and not s["rest"] and s["mark"]:
            moving.append(s["error"])
        if s["mark"] is None:
            if own and want != "any" or not any(outside(s["view"], at) for at in where):
                over.append((s["t"], "no mark"))
            continue
        error = off_line(s["mark"], s["view"], where)
        (real if own else rest).append(error)
        if not error <= LIMIT:
            over.append((s["t"], round(error, 1), "end", s["end"], "struck", s["struck"], "solid", s["solid"], "expected", *(tuple(map(round, at)) for at in dict.fromkeys(where)),
                         "sight", s["trace"], "wall mark" if s["mark"] == s["wall"] else "target mark"))
    if over:
        raise ValueError(f"over {LIMIT}: {len(over)} of {len(shots)}: {over}")
    if not real:
        raise ValueError("no shot measured")
    return len(mine), max(real), max(moving, default=None), len(moving), len(rest), max(rest, default=0)


def states(lines, passes):
    rows = [row for row in (line.split() for line in lines) if row and row[0] == "STATE"]
    broken = next((row for row in rows if len(row) != 3 or not row[1].isdigit()), None)   # asked before the forms of all rows are
    if broken:
        raise ValueError(f"a broken STATE row: {' '.join(broken)[:80]}")
    if [int(row[1]) for row in rows] != list(range(passes)):
        raise ValueError(f"{len(rows)} states, need {passes} in order")
    return [row[2] for row in rows]


def same(a, b):
    for t, (left, right) in enumerate(zip(a, b, strict=True)):
        if left != right:
            raise ValueError(f"RAM differs first at pass {t}")


def crossings(lines):
    """The spans of passes in which the sight ended at a target and not at the wall behind: (first pass, passes, marks on the way)."""
    marks, walls = table(lines, "MARK"), table(lines, "WALL")
    spans = []
    for t in sorted(marks):
        near, far = marks[t][0], walls[t][0]
        if near[6:9] != far[3:6]:
            if not spans or spans[-1][0] + len(spans[-1][1]) != t:
                spans.append((t, []))
            spans[-1][1].append((near[0], near[1], near[2], far[1], far[2], *near[6:9]))
    return spans


def sheet(out):
    """Nine pictures of enemies that walk through a standing aim, each with the sight's own mark painted in, three a row."""
    place, first, step = "19/20", 7058, 5
    passes = [first + step * n for n in range(9)]
    make_card(place)
    lines = run(place, 2, hold=130, pictures=passes)
    marks, walls = table(lines, "MARK"), table(lines, "WALL")
    tiles = []
    for t in passes:
        w, h, rgb = redux_frame.read_png((LOGS / f"pass{t}.png").read_bytes())
        if (w, h) != (320, 240):
            raise ValueError(f"picture of pass {t}: {w} x {h}")
        rgb = bytearray(rgb)
        near, far = marks[t][0], walls[t][0]
        for (shown, x, y), colour in ((far[:3], (0, 160, 255)), (near[:3], (255, 0, 0))):
            for d in range(-6, 7) if shown == "1" else ():
                for px, py in ((int(x) + d, int(y)), (int(x), int(y) + d)):
                    if abs(d) > 1 and 0 <= px < w and 0 <= py < h:
                        rgb[3 * (py * w + px):3 * (py * w + px) + 3] = bytes(colour)
        tiles.append(rgb)
        print(f"sheet pass {t}: mark {near[:3]} wall mark {far[:3]}, ends at", "a target" if near[6:9] != far[3:6] else "the wall")
    rows = b"".join(bytes(tiles[3 * k + n][3 * 320 * y:3 * 320 * (y + 1)]) for k in range(3) for y in range(240) for n in range(3))
    Path(out).write_bytes(redux_frame.png_bytes(960, 720, rows))
    spans = [len(rows) for _, rows in crossings(lines)]
    print("sheet: the mark stayed at a target for", spans, "passes")


# route: passes to play; death goes on through the game over, the attract scene and the title
ROUTES = {"death": 7000, "kattelox": 26700, "attack": 97000}


def routes():
    """Recorded routes from power on to their end, option off: the RAM of every pass with the sight taken and drawn against that without."""
    def one(job):
        name, draw, fault = job
        log = LOGS / f"whole-{name}-{draw}-{fault}.log"
        env = {k: v for k, v in os.environ.items() if k not in ("DRAW", "FAULT", "HOLD", "SEED", "LOOKS", "GENERATE")}
        env.update(WHOLE="1", BEGIN="1000000000", SLOT="1", XDG_DATA_HOME=str(LOGS.resolve() / f"data-{log.stem}"))
        env |= {"DRAW": "1"} if draw else {}
        env |= {"FAULT": fault} if fault else {}
        cmd = base.GAME + ["--aim-2.0", "--no-audio", "--frames", str(ROUTES[name]), "--press-file", f"config/pc_play_{name}.press"]
        with log.open("w") as out:
            proc = subprocess.run(cmd, stdout=out, stderr=out, env=env, timeout=5000)
        lines = log.read_text().splitlines()
        if proc.returncode:
            raise ValueError(f"{log.name}: exit {proc.returncode}: {lines[-4:]}")
        whole(lines)
        return lines
    jobs = [(n, d, "") for n in ROUTES for d in (True, False)] + [("death", True, "write")]
    with ThreadPoolExecutor(8) as pool:
        logs = dict(zip(jobs, pool.map(one, jobs)))
    chains = {job: states(lines, ROUTES[job[0]] + 1) for job, lines in logs.items()}
    for name in ROUTES:
        for line in logs[name, True, ""]:
            if line.startswith("WHOLE "):
                print(f"  {name}: passes {{}} to {{}} stage {{}} area {{}}: sights {{}}, at a target {{}}".format(*line.split()[1:]))
        asked, stops = (sum(int(x.split()[k]) for x in logs[name, True, ""] if x.startswith("WHOLE ")) for k in (5, 6))
        if not asked or not stops:
            raise ValueError(f"route {name}: {asked} sights, {stops} at a target: nothing was tried")
        same(chains[name, True, ""], chains[name, False, ""])
        print(f"route {name}: {len(chains[name, True, ''])} passes equal with and without the sight; {asked} sights, {stops} at a target")
    if not refused("a write to RAM on a route", lambda: same(chains["death", True, "write"], chains["death", False, ""])):
        raise SystemExit("routes FAIL")
    print("routes PASS")


CHAIN = r"""
/* the RAM chain of a build without the option, the probe of crosshair_foes.py --chain */
static void chain_pass(void) {
    unsigned pass = pc_hooks_frames_completed();
    unsigned long long h = 14695981039346656037ULL, word;
    if (getenv("FAULT") && pass == 1500) ps1ram[0x1FFFF0] ^= 1;
    for (size_t i = 0; i < PS1_RAM_SIZE; i += 8) {
        memcpy(&word, ps1ram + i, 8);
        h = (h ^ word) * 1099511628211ULL;
    }
    fprintf(stderr, "STATE %u %llx\n", pass, h);
}
"""


def chain(out):
    """The RAM chain of this checkout's pc_game with the option off, written to `out`: run it at two revisions and compare the files."""
    if not os.environ.get("GAME_WORK"):
        raise RuntimeError("probe edits require a disposable MJS game-data checkout")
    main = base.ROOT / "game/pc_main.c"
    base.patch(main, "static void on_aim_pass(void) {", CHAIN + "\nstatic void on_aim_pass(void) {")
    scheme = "    pc_option_on_change(PC_OPT_SCHEME, change_scheme);"   # control scheme 1.0 leaves the pass start to this probe
    base.patch(main, scheme, "    pc_hooks_set_pass_start(chain_pass);\n" + scheme)
    base.compile_game()
    passes = 4000
    text = []
    for fault in ("", "write"):
        cmd = base.GAME + ["--no-audio", "--frames", str(passes), "--press-file", "config/pc_play_death.press"]
        env = dict(os.environ, XDG_DATA_HOME=str(LOGS.resolve() / f"data-chain{fault}"))
        env.pop("FAULT", None)
        if fault:
            env["FAULT"] = fault
        proc = subprocess.run(cmd, capture_output=True, text=True, env=env, timeout=1500)
        if proc.returncode:
            raise ValueError(f"chain: exit {proc.returncode}: {proc.stderr[-400:]}")
        text.append(states(proc.stderr.splitlines(), passes + 1))
    try:
        same(*text)
    except ValueError as exc:
        print("planted write in the chain:", exc)
    else:
        raise ValueError("the planted write was not seen")
    Path(out).write_text("\n".join(text[0]) + "\n")
    print(f"chain: {len(text[0])} passes written, last {text[0][-1]}")


# place, weapon, what ends the shot, the foes' kinds, the least number of such shots, options of run()
ENTRY = "14@0,-3179,-385,2816,0"
CASES = [
    (ENTRY, 1, "solid", (), 8, dict(hold=1)),
    (ENTRY, 2, "solid", (), 8, dict(hold=1)),
    (ENTRY, 10, "solid", (), 8, dict(hold=1)),
    ("ruin", 2, "sphere", (0x1F00,), 8, {}),              # a standing enemy
    ("ruin", 8, "sphere", (0x1F00,), 2, {}),              # weapon 8 steers too
    ("ruin", 10, "sphere", (0x1F00,), 1, dict(seed=1)),
    ("19/15", 2, "sphere", (0x1300,), 1, dict(hold=130)),  # a small one
    ("19/20", 1, "sphere", (0x480,), 4, dict(hold=130)),   # small ones that cross
    ("19/20", 2, "sphere", (0x480,), 3, dict(hold=130)),
    ("19/20", 10, "sphere", (0x480,), 3, dict(hold=130)),
    ("29/4", 1, "sphere", (0x3701,), 4, {}),
    ("29/4", 2, "sphere", (0x3701,), 4, dict(passes=1800)),   # they knock him down: not every press fires
    ("29/4", 10, "sphere", (0x3701,), 1, {}),
    ("ruin-boss", 1, "sphere", (0x201,), 8, {}),           # the large one, a boss: it walks and stands
    ("ruin-boss", 2, "sphere", (0x201,), 8, {}),
    ("ruin-boss", 8, "sphere", (0x201,), 2, {}),
    ("ruin-boss", 10, "sphere", (0x201,), 2, {}),
    ("13", 2, "sphere", (0x1C00,), 8, {}),                 # a breakable object
    ("13", 10, "sphere", (0x1C00,), 1, {}),
    ("20/0", 2, "solid", (), 8, dict(hold=130)),           # solid objects
    ("29/6", 1, "solid", (), 4, dict(seed=1)),
    ("29/6", 10, "solid", (), 4, dict(seed=1)),
    ("20/0", 1, "behind", (0x300,), 4, dict(hold=130)),    # an enemy behind the wall
    ("9/4", 2, "behind", (0x500, 0xE00, 0xE20, 0x200, 0x1300), 4, dict(hold=130)),
    ("ruin", 2, "beside", (0x1F00,), 2, dict(seed=1)),     # just beside the line
    ("ruin", 2, "beside", (0x1F00,), 2, dict(seed=2)),
    ("ruin", 10, "beside", (0x1F00,), 2, dict(seed=1)),
]
# run again without the sight: the RAM of every pass must be the same; the first of a part also with a planted write
TWINS = [("ruin-boss", 1), ("19/20", 2), ("29/4", 10), (ENTRY, 1), ("13", 2)]
# an enemy that stands right before a wall: a sight that knows only the map has its mark in the same place there
BACKED = {("ruin", 2, "sphere"), ("ruin", 8, "sphere")}
# a case of CASES, the planted fault of its replay
FAULTS = [("ruin-boss", 1, "sphere", "straight"), ("19/20", 1, "sphere", "straight"), ("ruin", 2, "beside", "wide"), ("ruin", 10, "beside", "wide"), ("20/0", 1, "behind", "nomap"), ("9/4", 2, "behind", "nomap")]


def refused(what, call, says=""):
    try:
        call()
    except ValueError as exc:
        print("planted", what, "FAIL:", str(exc)[:200])
        if says in str(exc):
            return True
        print("planted", what, "was refused for another reason than", repr(says))
        return False
    print("planted", what, "was NOT refused")
    return False


def as_wall(lines):
    """The same log with the marks of a sight that knows only the map."""
    walls, out = table(lines, "WALL"), []
    for line in lines:
        if line.startswith("MARK "):
            f = line.split()
            shown, x, y, *at = walls[int(f[1])][0]
            line = " ".join([*f[:2], shown, x, y, *f[5:8], *at])
        out.append(line)
    return out


def remarked(lines, places):
    """The log with the marks of some passes elsewhere: {pass: (x, y)}."""
    out = []
    for line in lines:
        f = line.split()
        if f and f[0] == "MARK" and int(f[1]) in places:
            f[2:5] = "1", *map(str, places[int(f[1])])
            line = " ".join(f)
        out.append(line)
    return out


def misled(lines, slot):
    """The marks a reader wants that takes missing AIMS rows for "no home": {pass: (x, y)}, where the full log refuses them. The case of the review of
    m7-crosshairfoe20afix1: such marks passed once the rows were deleted."""
    out = {}
    for s in launches(lines):
        if not s["play"] or s["mark"] is None:
            continue
        try:
            ends = [base.project(s["view"], at) for at in expected(dict(s, aims=[None] * len(s["aims"])), slot)]
        except ValueError:   # that reader has no telling here
            continue
        mark = tuple(round(sum(v) / 2) for v in zip(*ends))
        if off_line(mark, s["view"], expected(s, slot)) > LIMIT:
            out[s["t"]] = mark
    return out


def steering_faults(lines, want, kinds, least, slot):
    """A steering weapon's log with AIMS rows missing or doubled: (what, the broken log's verdict, what it must say)."""
    t, k, end = max(tracks(lines, list(table(lines, "PLAY"))), key=lambda shot: shot[2] - shot[0])
    one = f"AIMS {(t + 1 + end) // 2} {k}"
    at = next(n for n, x in enumerate(lines) if x.startswith(one + " "))
    shot = [f"AIMS {u} {k}" for u in range(t + 1, end + 1)]
    broken = [("one AIMS row missing", without(lines, one), "no AIMS row"), ("all AIMS rows of a shot missing", without(lines, *shot), "no AIMS row"),
              ("all AIMS rows missing", without(lines, "AIMS"), "no AIMS row"), ("an AIMS row twice", lines[:at + 1] + lines[at:], "two rows AIMS"),
              ("an AIMS row without its state", lines[:at] + [one] + lines[at + 1:], "a broken AIMS row")]
    if slot == 1:   # weapon 8 is judged by the flight at its standing foe always
        places = misled(lines, slot)
        if places:
            moved = remarked(lines, places)
            broken += [(f"{len(places)} marks where a reader without AIMS wants them, full log", moved, "over"),
                       ("the same marks, AIMS rows missing", without(moved, "AIMS"), "no AIMS row")]
        else:
            print("no shot here is judged elsewhere without its AIMS rows")
    return [(what, lambda a=log: judge(a, want, kinds, least, slot), says) for what, log, says in broken]


def stream_faults(lines, want, kinds, least, slot):
    """For every stream in the log: one row deleted, one doubled, one broken, and the rows of two passes exchanged."""
    out = []
    for tag in sorted({x.split(" ")[0] for x in lines} & FORMS.keys()):
        at = [n for n, x in enumerate(lines) if x.startswith(tag + " ")]
        mid = at[len(at) // 2]
        first, last = at[0], at[-1]
        broken = [("deleted", lines[:mid] + lines[mid + 1:]), ("doubled", lines[:mid + 1] + lines[mid:]), ("broken", lines[:mid] + [lines[mid] + "x"] + lines[mid + 1:])]
        if lines[first].split()[1] != lines[last].split()[1]:
            swapped = list(lines)
            swapped[first], swapped[last] = lines[last], lines[first]
            broken.append(("exchanged", swapped))
        out += [((tag, how), lambda a=log: judge(a, want, kinds, least, slot)) for how, log in broken]
    return out


def moved_marks(lines, want, kinds, slot):
    """The marks of the case's launch passes one pixel farther from the expected points than allowed."""
    far = {}
    for s in launches(lines):
        if not s["play"] or want != "any" and (not s["struck"] or int(s["foe"][1]) not in kinds):
            continue
        ends = [base.project(s["view"], at) for at in expected(s, slot)]
        far[s["t"]] = math.ceil(max(x for x, _ in ends) + LIMIT + 1), round(ends[0][1])
    if not far:
        raise RuntimeError("no mark to move")
    return remarked(lines, far)


def moved_homes(lines):
    """The same log with every point a shot steers to 200 farther along x."""
    out = []
    for line in lines:
        f = line.split()
        if f and f[0] == "AIMS" and f[3] == "1":
            f[4] = str(int(f[4]) + 200)
            line = " ".join(f)
        out.append(line)
    return out


def grazes(lines, slot):
    """The shots whose expected point is a line of more than LIMIT pixels in the picture, and the longest: how much room the check gives."""
    out = [math.dist(*(base.project(s["view"], at) for at in expected(s, slot))) for s in launches(lines) if s["play"]]
    return sum(n > LIMIT for n in out), max(out, default=0)


def hide(lines):
    """The same log without a mark in any pass."""
    return [" ".join([*x.split()[:2], "0", "0", "0", *x.split()[5:]]) if x.startswith("MARK ") else x for x in lines]


def without(lines, *rows):
    """The log without its rows that start with one of `rows` (tag, pass, slot)."""
    heads = tuple(row + " " for row in rows)
    out = [x for x in lines if not x.startswith(heads)]
    if len(out) == len(lines):
        raise RuntimeError("no row to delete")
    return out


def track_faults(lines, want, kinds, least, slot):
    """One shot's rows broken while the others stand: (what, the broken log's verdict, what it must say). The shot is not one the case needs."""
    count = judge(lines, want, kinds, least, slot)[0]
    t, k, end = tracks(lines, list(table(lines, "PLAY")))[0]
    at = next(n for n, x in enumerate(lines) if x.startswith(f"SHOT {t} {k} "))
    flight = [f"SHOT {u} {k}" for u in range(t, end + 1)]
    ends = f"SPARK {end + 1} {k}"
    need = min(least, count - 1)
    broken = [("a launch row deleted", without(lines, flight[0]), "the log has no row of it"),
              ("a row in the flight deleted", without(lines, flight[len(flight) // 2]), "unfinished shot"),
              ("the last row of a flight deleted", without(lines, flight[-1]), "unfinished shot"),
              ("a row doubled", lines[:at] + [lines[at]] + lines[at:], "two rows SHOT"),
              ("the taking of a slot deleted", without(lines, f"TAKEN {t} {k}"), "rows of no launch"),
              ("a flight deleted, its launch stands", without(lines, *flight, ends), "the log has no row of it"),
              ("a whole shot deleted", without(lines, *flight, ends, f"TAKEN {t} {k}"), "charge went down")]
    if len(flight) < 3:
        broken = [b for b in broken if "in the flight" not in b[0] and "last row" not in b[0]]
    return [(what, lambda a=log: judge(a, want, kinds, need, slot), says) for what, log, says in broken]


def unmarked(lines):
    """The log with the game's mark taken from the first shot that has one."""
    for n, x in enumerate(lines):
        f = x.split()
        if f and f[0] == "SHOT" and f[7] != "0":
            return lines[:n] + [" ".join([*f[:7], "0", *f[8:]])] + lines[n + 1:]
    raise RuntimeError("no struck shot")


def lenient(lines):
    """In how many passes of all flights nine weights for every pair, without the game's rounding, would have found another answer than the
    game's walk: (passes, others). What the check did before m7-crosshairfoe20afix1."""
    global weights, eighth
    masks = list(map(int, next(x for x in lines if x.startswith("MASKS ")).split()[2:]))
    tables, live = table(lines, "TABLE"), keyed(lines, "SHOT")
    rows = [(live[u, k][-1], spheres_table(tables[u][0])) for t, k, end in tracks(lines, list(tables)) for u in range(t, end + 1)]
    exact = [marked_by(table_row, masks, int(ident)) for ident, table_row in rows]
    kept_rules = weights, eighth
    try:
        weights, eighth = (lambda flags: range(9) if flags & 0x600 else (0,)), (lambda n: n / 8)
        loose = [marked_by(table_row, masks, int(ident)) for ident, table_row in rows]
    finally:
        weights, eighth = kept_rules
    return len(rows), sum(a != b for a, b in zip(exact, loose))


def judge_faults(lines, want, kinds, least, slot):
    """A passing case's log, broken in one way each."""
    last = max(i for i, x in enumerate(lines) if x.startswith("SPARK "))
    shift = [" ".join([*x.split()[:3], str(int(x.split()[3]) + 5), *x.split()[4:]]) if x.startswith("MARK ") else x for x in lines]
    count = sum(x.startswith("STATE ") for x in lines)
    *touch, touch_said = next(x for x in lines if x.startswith("TOUCH ")).split()[1:]
    rest = [("the object under a shot turned round", lambda: judge([re.sub(r"^(RESTS \d+ \d+ \d) (\d)", lambda m: f"{m[1]} {1 - int(m[2])}", x) for x in lines], want, kinds, least, slot), "names the object it rests on")]
    return track_faults(lines, want, kinds, least, slot) + rest * any(x.startswith("RESTS ") for x in lines) + [
            ("a pass without its table", lambda: judge(without(lines, f"TABLE {list(table(lines, 'PLAY'))[-1]}"), want, kinds, least, slot), "TABLE: not one row"),
            ("a mark the game did not leave", lambda: judge([re.sub(r"^(SHOT \d+ \d+ [1-9]\d* \S+ \S+ \S+) 0 ", r"\1 1 ", x) for x in lines], want, kinds, least, slot), "the walk gives"),
            ("a launch with a mark its slot did not hold", lambda: judge([re.sub(r"^(SHOT \d+ \d+ 0 \S+ \S+ \S+) \d+ ", r"\1 64 ", x) for x in lines], want, kinds, least, slot), "its slot was left with"),
            ("the solid objects' test turned round in one pass", lambda: judge([re.sub(r"^(TOUCH %s) \d" % " ".join(touch), lambda m: f"{m[1]} {1 - int(touch_said)}", x) for x in lines], want, kinds, least, slot), "the probe's test of the solid objects"),
            ("a sight that rests on objects as the shot does not", lambda: judge([re.sub(r"^(MODE \d+ \d+) \d+ ", r"\1 1 ", x) for x in lines], want, kinds, least, slot), "have the modes"),
            ("a shot without the modes", lambda: judge(without(lines, "MODE"), want, kinds, least, slot), "no MODE row"),
            ("a shot without its range", lambda: judge(without(lines, "LIFE"), want, kinds, least, slot), "no LIFE row"),
            ("too few shots", lambda: judge(lines, want, kinds, 1000, slot)),
            ("no mark at a shot in play", lambda: judge(hide(lines), want, kinds, 1, slot)),
            ("a mark in a scene", lambda: judge([x[:-1] + "0" if x.startswith("PLAY ") else x for x in lines], want, kinds, 1, slot)),
            ("only shots in scenes", lambda: judge([x[:-1] + "0" if x.startswith("PLAY ") else x for x in hide(lines)], want, kinds, 1, slot)),
            ("another foe's kind", lambda: judge(lines, "sphere", (0xFFFF,), 1, slot)),
            ("a shot without its end", lambda: judge(lines[:last] + lines[last + 1:], want, kinds, least, slot)),
            ("a pass without its state", lambda: states([x for x in lines if not x.startswith("STATE 700 ")], count)),
            ("marks 5 pixels to the right", lambda: judge(shift, want, kinds, least, slot))]


def random_cases(seed):
    """Aims at random points near the targets, the edges among them; every shot is judged, whatever it hits. No weapon 1 in stage 13 and early in
    the ruin: he has no buster there."""
    return [(place, slot, "any", (), 1, dict(seed=seed)) for place, slots in
            (("ruin", (2, 8, 10)), ("ruin-late", (1,)), ("19/20", (1, 2, 8, 10)), ("29/4", (1, 2, 8, 10)), ("ruin-boss", (1, 2, 8, 10)),
             ("13", (2, 8, 10)), ("20/0", (1, 2, 8, 10))) for slot in slots]


def part_places(cases, part, parts):
    """The places of one part of the verdict. A place stays whole: its twins and planted faults run with its cases."""
    return list(dict.fromkeys(c[0] for c in cases))[part - 1::parts]


def verdict(part=1, parts=1, all_cases=CASES, weapons=None):
    """`weapons`: only the cases, twins and planted faults of these."""
    bad = []
    mine = part_places(all_cases, part, parts)
    cases, faults, twins = ([c for c in rows if c[0] in mine and (weapons is None or c[1] in weapons)]
                            for rows in (all_cases, FAULTS if all_cases is CASES else [], TWINS if all_cases is CASES else []))
    if not cases:
        raise SystemExit("crosshair foes FAIL: no case of these weapons in this part")
    jobs = {(p, s, w, tuple(o.items()), "", True): o for p, s, w, _, _, o in cases}
    for p, s in twins:
        o = next(c[5] for c in cases if c[:2] == (p, s))
        jobs[p, s, "", tuple(o.items()), "", False] = o
    for p, s, w, fault in faults:
        o = next(c[5] for c in cases if c[:3] == (p, s, w))
        jobs[p, s, w, tuple(o.items()), fault, True] = o
    for p, s in twins[:1]:
        o = next(c[5] for c in cases if c[:2] == (p, s))
        jobs[p, s, "", tuple(o.items()), "write", False] = o

    def one(item):
        (place, slot, _, _, fault, draw), options = item
        try:
            return run(place, slot, draw=draw, fault=fault, **options)
        except (ValueError, OSError, subprocess.SubprocessError) as exc:
            return exc
    seen = {k: v for k, v in jobs.items() if k[5]}
    with ThreadPoolExecutor(8) as pool:
        logs = dict(zip(seen, pool.map(one, seen.items())))
        for key in [k for k in jobs if not k[5]]:   # a twin repeats the looks of the run it is held against
            place, slot, _, opts, _, _ = key
            want = next(c[2] for c in cases if c[:2] == (place, slot))
            got = logs[place, slot, want, opts, "", True]
            jobs[key] = dict(jobs[key], looks=[] if isinstance(got, Exception) else got)
        twin = {k: v for k, v in jobs.items() if not k[5]}
        logs |= dict(zip(twin, pool.map(one, twin.items())))
    passed = {}
    for place, slot, want, kinds, least, options in cases:
        name = f"{place} weapon {slot} {want} {options}"
        lines = logs[place, slot, want, tuple(options.items()), "", True]
        try:
            if isinstance(lines, Exception):
                raise ValueError(f"no run: {lines!r}"[:600])
            count, worst, moving, moved, others, others_worst = judge(lines, want, kinds, least, slot)
            passed[place, slot, want] = lines, kinds, least
            scene = sum(not s["play"] for s in launches(lines))
            print(f"case {name}: {count} shots, max {worst:.3f} px; {others} others, max {others_worst:.3f} px" +
                  (f"; {moved} at a foe that moved in the flight, there up to {moving:.1f} px from the real end" if moved and moving is not None else "") +
                  (f"; {scene} launched in a scene, unmarked, left out" if scene else ""))
        except (ValueError, KeyError, ZeroDivisionError) as exc:
            print(f"case {name}: FAIL {exc!r}"[:1500])
            if not isinstance(lines, Exception) and not KEEP and not JUDGE:
                for line in lines:   # the log is gone with the job: the measured part of it
                    if re.match(r"(MARK|PLAY|WALL|VIEW|SHOT|AIMS|LIFE|AHEAD|AHEADNUDGED|NUDGED|MODE|RESTS|ANSWER|ASKED|TOUCH|FLOWN|STOOD|SOLID|FOE|TAKEN|SPARK|SOLIDHIT|MAPHIT|LOOK|PATH) ", line):
                        print("FAILLOG", line)
            bad.append(name)
    passes = {}
    for place, slot in twins:
        o = tuple(next(c[5] for c in cases if c[:2] == (place, slot)).items())
        want = next(c[2] for c in cases if c[:2] == (place, slot))
        try:
            count = int(re.fullmatch(r"STATE (\d+) \w+", next(x for x in reversed(logs[place, slot, "", o, "", False]) if x.startswith("STATE ")))[1]) + 1
            passes[place, slot] = off = states(logs[place, slot, "", o, "", False], count)
            same(states(logs[place, slot, want, o, "", True], count), off)
            print(f"twin {place} weapon {slot}: {count} passes equal with and without the sight")
        except (ValueError, TypeError, StopIteration) as exc:
            print(f"twin {place} weapon {slot}: FAIL {exc!r}"[:600])
            bad.append(f"twin {place} {slot}")
    # planted faults: every one must be refused
    checks, streams = [], Counter()
    for (place, slot, want), (lines, kinds, least) in passed.items():
        if (place, slot, want) in BACKED:
            try:
                judge(as_wall(lines), want, kinds, least, slot)
                print(f"no map-only sight for {place} weapon {slot}: the wall right behind its enemy lies in the same pixel; ruin-boss weapon {slot} has it")
            except ValueError:
                print(f"map-only sight, {place} weapon {slot}: it is refused, take the case off BACKED")
                bad.append(f"BACKED {place} {slot}")
        elif want in ("sphere", "solid"):
            checks.append((f"map-only sight, {place} weapon {slot}", lambda a=lines, w=want, k=kinds, n=least, s=slot: judge(as_wall(a), w, k, n, s)))
        if slot == 1 and want == "sphere":
            checks.append((f"a steering record beside every foe, {place} weapon {slot}",
                           lambda a=lines, w=want, k=kinds, n=least, s=slot: judge(moved_homes(a), w, k, n, s)))
        if slot in STEERS:
            checks += [(f"{what}, {place} weapon {slot} {want}", call, says) for what, call, says in steering_faults(lines, want, kinds, least, slot)]
        if slot in STEERS and want == "sphere" or want == "any":
            checks.append((f"marks one pixel past the allowance, {place} weapon {slot}",
                           lambda a=lines, w=want, k=kinds, n=least, s=slot: judge(moved_marks(a, w, k, s), w, k, n, s)))
    for (place, slot, want), (lines, _, _) in passed.items():
        total, other = lenient(lines)
        print("room {} weapon {} {}: {} shots judged along more than 4 px of a wall, the longest {:.1f} px".format(place, slot, want, *grazes(lines, slot)))
        rests = [x.split()[3] for x in lines if x.startswith("RESTS ")]
        print(f"rest {place} weapon {slot} {want}: {len(rests)} passes of flight began on an object's top, in {rests.count('1')} of them the shot steered")
        print(f"walk {place} weapon {slot} {want}: the game's own mark in {total} passes of flight as computed; nine weights without rounding would differ in {other}")
    for (place, slot, want), (lines, kinds, least) in passed.items():
        if any(x.startswith("ANSWER ") for x in lines):
            checks.append((f"the map's answers deleted, {place} weapon {slot} {want}", lambda a=without(lines, "ANSWER"), w=want, k=kinds, n=least, s=slot: judge(a, w, k, n, s), "no answer for the flight"))
            checks.append((f"the asked place 40 aside, {place} weapon {slot} {want}", lambda a=[re.sub(r"^(ASKED \d+ \d+) (-?\d+)", lambda m: f"{m[1]} {int(m[2]) + 40}", x) for x in lines], w=want, k=kinds, n=least, s=slot: judge(a, w, k, n, s), "the answer is for a foe at"))
    for (place, slot, want), (lines, kinds, least) in passed.items():
        if any(x.startswith("AHEAD ") for x in lines):
            checks.append((f"the way on of a struck shot deleted, {place} weapon {slot} {want}", lambda a=without(lines, "AHEAD"), w=want, k=kinds, n=least, s=slot: judge(a, w, k, n, s), "no AHEAD row"))
    seen_tags = set()   # each stream broken in every way, in the first log that has it
    for (place, slot, want), (lines, kinds, least) in passed.items():
        new = {x.split(" ")[0] for x in lines} & FORMS.keys() - seen_tags
        seen_tags |= new
        for (tag, how), call in stream_faults(lines, want, kinds, least, slot) if new else ():
            if tag not in new:
                continue
            noticed = refused(f"{tag} {how}, {place} weapon {slot} {want}", call)
            streams[noticed] += 1
            if not noticed:
                print(f"{'GAP: an old log cannot show' if OLD else 'not noticed'}: {tag} {how}")
                bad += [] if OLD else [f"{tag} {how}"]
    print(f"streams {sorted(seen_tags)}: {streams[True]} planted faults refused, {streams[False]} not")
    if passed:
        (place, slot, want), (lines, kinds, least) = next(((k, v) for k, v in passed.items() if k[2] == "sphere"), next(iter(passed.items())))
        checks += judge_faults(lines, want, kinds, least, slot)
        if any(x.startswith("SHOT ") and x.split()[7] != "0" for x in lines):
            checks.append(("a mark of the game deleted", lambda a=lines, w=want, k=kinds, n=least, s=slot: judge(unmarked(a), w, k, n, s), "the walk gives"))
    if twins and twins[0] in passes:
        o = tuple(next(c[5] for c in cases if c[:2] == twins[0]).items())
        written = logs[(*twins[0], "", o, "write", False)]
        if isinstance(written, Exception):
            print(f"{'GAP: no old log of' if OLD else 'no run of'} a write to RAM, {twins[0]}: {str(written)[:200]}")
            bad += [] if OLD else ["a write to RAM: no run"]
        else:
            checks.append(("a write to RAM", lambda: same(states(written, len(passes[twins[0]])), passes[twins[0]]), "RAM differs first"))
    for place, slot, want, fault in faults:
        case = next(c for c in cases if c[:3] == (place, slot, want))
        lines = logs[place, slot, want, tuple(case[5].items()), fault, True]
        if isinstance(lines, Exception) or (place, slot, want) not in passed:
            print(f"planted {fault}, {place} weapon {slot}: no run or no passing case to break: {str(lines)[:200] if isinstance(lines, Exception) else ''}")
            bad.append(f"fault {fault} {place}")
            continue
        checks.append((f"{fault}, {place} weapon {slot}", lambda a=lines, c=case: judge(a, c[2], c[3], c[4], c[1])))
    bad += [what for what, call, *says in checks if not refused(what, call, *says)]
    # an enemy that walks through the standing aim
    for place, slot in (("19/20", 2), ("ruin-boss", 1)):
        got = passed.get((place, slot, "sphere"))
        if got:
            print(f"crossing {place} weapon {slot}: first pass, passes, mark, wall mark, sight's end")
            for first, rows in crossings(got[0]):
                for t, row in enumerate(rows):
                    if t in (0, len(rows) // 2, len(rows) - 1):
                        print("  ", first + t, f"{t + 1}/{len(rows)}", *row)
    if bad:
        raise SystemExit(f"crosshair foes FAIL: {bad}")
    print(f"crosshair foes PASS, part {part}/{parts}: {len(cases)} of {len(all_cases)} cases, {len(twins)} twins, {len(checks)} planted faults refused")


def marks_off(clean, broken, far):
    """The shots whose mark a fault takes away, adds, or moves by more than `far`. The right mark lies within `worst` of the shot's real end, so
    one moved by more than LIMIT + worst lies over LIMIT from it and must be refused."""
    if clean.keys() != broken.keys():
        raise ValueError(f"not the same shots: {sorted(clean.keys() ^ broken.keys())[:4]}")
    return {key: (a, broken[key]) for key, a in clean.items() if a != broken[key] and (None in (a, broken[key]) or math.dist(a, broken[key]) > far)}


def tops():
    """Shots that steer onto an object's top and off it again: the stage's own solid object stands under the flight at several heights. The mark must be right in
    every run, and a sight without either rule of that top ("owner", "bend") must be refused wherever it moves a mark."""
    place, bad = "20/0", []
    make_card(place)

    def one(job):
        slot, top, fault = job
        try:
            return run(place, slot, hold=130, top=top, fault=fault)
        except (ValueError, OSError, subprocess.SubprocessError) as exc:
            return exc
    # a shot is 16 thick, and a top takes it from 4 over that: from 16 to 19 it lands at that very step, at 24 later, at 12 it hits the front
    jobs = [(slot, f"{step},{below},{side}", fault) for slot in STEERS for side in (0, 1) for step in (2, 3) for below in (12, 16, 17, 18, 19, 24) for fault in ("", "owner", "bend")]
    with ThreadPoolExecutor(8) as pool:
        logs = dict(zip(jobs, pool.map(one, jobs)))
    count = {slot: 0 for slot in STEERS}
    caught = {(slot, fault): 0 for slot in STEERS for fault in ("owner", "bend")}
    for slot, top, _ in jobs[::3]:
        name, runs = f"tops weapon {slot} at {top}", [logs[slot, top, fault] for fault in ("", "owner", "bend")]
        broken = [repr(x)[:400] for x in runs if isinstance(x, Exception)]
        if broken:
            print(f"{name}: FAIL no run {broken}")
            bad.append(name)
            continue
        steered = sum(x.startswith("RESTS ") and x.split()[3] == "1" for x in runs[0])
        try:
            if not any(x.startswith("TOPSET ") for x in runs[0]):
                raise ValueError("the object was not moved")
            shots, worst, *_ = judge(runs[0], "any", (), 1, slot)
        except (ValueError, KeyError, ZeroDivisionError) as exc:
            print(f"{name}: {steered} steps from a top, FAIL {exc!r}"[:1500])
            bad.append(name)
            continue
        print(f"{name}: {shots} shots, max {worst:.3f} px, {steered} steered steps from a top")
        count[slot] += steered
        if steered and not refused(f"the object under a steering shot kept, {name}", lambda a=[re.sub(r"^(RESTS \d+ \d+ 1) 0", r"\1 1", x) for x in runs[0]], s=slot: judge(a, "any", (), 1, s), "names the object it rests on"):
            bad.append(name)
        clean = {(s["t"], s["k"]): s["mark"] for s in launches(runs[0]) if s["play"]}
        for fault, log in zip(("owner", "bend"), runs[1:]):
            same(*([x for x in rows if x.startswith("STATE ")] for rows in (runs[0], log)))
            off = marks_off(clean, {(s["t"], s["k"]): s["mark"] for s in launches(log) if s["play"]}, LIMIT + worst)
            if off:
                print(f"{fault} moves marks, {name}: {list(off.items())[:2]}")
                if refused(f"{fault}, {name}", lambda a=log, s=slot: judge(a, "any", (), 1, s), "over"):
                    caught[slot, fault] += 1
                else:
                    bad.append(f"{fault} {name}")
    print("tops: steered steps from a top by weapon", count, "faults caught", caught)
    bad += [f"weapon {slot}: no shot steered from a top" for slot in STEERS if not count[slot]]
    bad += [f"{fault}: never seen" for fault in ("owner", "bend") if not any(caught[slot, fault] for slot in STEERS)]
    if bad:
        raise SystemExit(f"crosshair tops FAIL: {bad}")
    print("crosshair tops PASS")


def survey(places, slots, asides=(0,)):
    def one(job):
        place, slot, aside = job
        place, *more = place.split("+")   # "PLACE+hold=N+seed=N"
        try:
            return job, run(place, slot, aside=aside, **{k: int(v) for k, v in (m.split("=") for m in more)})
        except (ValueError, subprocess.SubprocessError) as exc:
            return job, exc
    jobs = [(p, s, a) for p in places for s in slots for a in asides]
    with ThreadPoolExecutor(8) as pool:
        for (place, slot, aside), lines in pool.map(one, jobs):
            print(f"== {place} weapon {slot} aside {aside}")
            if isinstance(lines, Exception):
                print("  FAILED", repr(lines)[:900])
                continue
            for line in lines:
                if line.startswith("PLACE ") and int(line.split()[1]) % 300 == 0:
                    print("  " + line)
            kinds = {}
            for t, rows in table(lines, "FOE").items():
                for foe in rows:
                    kinds.setdefault((foe[1], foe[2], foe[3], foe[7]), set()).add(foe[0])
            for kind, ids in sorted(kinds.items()):
                print("  kind", *kind, "ids", *sorted(ids))
            seen = {}
            for t, rows in sorted(table(lines, "FOE").items()):
                for foe in rows:
                    seen.setdefault((foe[0], foe[1], foe[2]), {}).setdefault(t, tuple(map(int, foe[4:7])))
            for key, at in seen.items():
                step = [math.dist(at[t], at[t - 1]) for t in at if t - 1 in at]
                span = math.dist(*[tuple(f(p[i] for p in at.values()) for i in range(3)) for f in (min, max)])
                here = [tuple(map(int, r[0][1:4])) for t, r in table(lines, "PLACE").items() if min(at) <= t <= max(at)]
                near = min((math.dist(p, q) for p in here for q in at.values()), default=-1)
                print("  motion", *key, "passes", min(at), max(at), f"span {span:.0f} fastest {max(step, default=0):.0f} nearest {near:.0f}")
            for first, rows in crossings(lines):
                print("  target from", first, "passes", len(rows), "first", *rows[0], "last", *rows[-1])
            try:
                shots = launches(lines)
            except ValueError as exc:
                print("  FAILED", exc)
                continue
            for s in shots:
                fmt = lambda v: "-" if v is None else f"{v:.1f}"
                print("  shot", s["t"], "passes", s["passes"], "end", *s["end"], "struck", s["struck"], "solid", s["solid"], "map", int(s["on_map"]), "drift", fmt(s["drift"]),
                      "trace", *s["trace"], "left", s["left"], "spark", fmt(s["spark"]), "mark", s["mark"], "error", fmt(s["error"]), "wall-only", fmt(s["before"]), "foe", *(s["foe"] or ["-"]),
                      "gap", fmt(s["gap"]), "moved", fmt(s["moved"]))
                if (s["error"] is None or s["error"] > 4) and sys.argv[2] != "all":
                    print("    still", still(s), "ahead", s["ahead"], "rest", s["rest"], "contact", contact(s))
                    if slot in STEERS + TURNED:
                        try:
                            print("    expected", *(tuple(map(round, at)) for at in expected(s, slot)))
                        except (ValueError, ZeroDivisionError, IndexError) as exc:
                            print("    steered:", exc)
                    print("    sight", *s["sight"])
                    print("    shot ", *s["flight"])
            us = [float(rows[0][3]) for rows in table(lines, "MARK").values()]
            if us:
                print(f"  cost us mean {sum(us)/len(us):.0f} max {max(us):.0f}")


if __name__ == "__main__":
    LOGS.mkdir(parents=True, exist_ok=True)
    if sys.argv[1:2] == ["--chain"] and len(sys.argv) == 3:
        chain(sys.argv[2])
        raise SystemExit
    if sys.argv[1:2] == ["--compare"] and len(sys.argv) == 4:
        left, right = (Path(name).read_text().split() for name in sys.argv[2:])
        if len(left) != len(right) or not left:
            raise ValueError(f"chains of {len(left)} and {len(right)} passes")
        same(left, right)
        print(f"compare: {len(left)} passes equal")
        raise SystemExit
    usage = ("usage: crosshair_foes.py [--keep DIR | --judge DIR] [--part K/N] [--weapons N,...] [--random SEED] | --survey all|PLACE;... SLOT,... | --sheet FILE | "
             "--routes | --tops | --chain FILE | --compare FILE FILE")
    args, part, cases, weapons = sys.argv[1:], (1, 1), CASES, None
    if args[:1] in (["--keep"], ["--judge"]):
        if len(args) < 2 or not Path(args[1]).is_dir():
            raise SystemExit(usage)
        KEEP, JUDGE = (Path(args[1]), None) if args[0] == "--keep" else (None, Path(args[1]))
        args = args[2:]
    if args[:1] == ["--part"] and len(args) > 1 and re.fullmatch(r"[1-9]/[1-9]", args[1]):
        part = tuple(map(int, args[1].split("/")))
        args = args[2:]
    if args[:1] == ["--weapons"] and len(args) > 1 and re.fullmatch(r"\d+(,\d+)*", args[1]):
        weapons = set(map(int, args[1].split(",")))
        if not weapons <= {c[1] for c in CASES}:
            raise SystemExit(usage)
        args = args[2:]
    if args[:1] == ["--random"] and len(args) == 2 and re.fullmatch(r"[1-9]\d{0,3}", args[1]):
        cases = random_cases(int(args[1]))
        args = []
    plain = KEEP is None and JUDGE is None and part == (1, 1) and cases is CASES and weapons is None
    if part[0] > part[1] or args and (not plain or (args[0], len(args)) not in (("--survey", 3), ("--sheet", 2), ("--routes", 1), ("--tops", 1))):
        raise SystemExit(usage)
    if JUDGE:
        verdict(*part, cases, weapons)
        raise SystemExit
    build()
    if args[:1] == ["--sheet"]:
        sheet(args[1])
        raise SystemExit
    if args[:1] == ["--routes"]:
        routes()
        raise SystemExit
    if args[:1] == ["--tops"]:
        tops()
        raise SystemExit
    places = part_places(cases, *part) if not args else spawn_places() if args[1] == "all" else args[1].split(";")

    def card(stage):
        try:
            make_card(stage)
        except (ValueError, OSError, stage_spawns.SetupError, subprocess.SubprocessError) as exc:
            print("no card for stage", stage, repr(exc)[:600])
            return stage
    with ThreadPoolExecutor(8) as pool:
        lost = set(pool.map(card, sorted({p.split("+")[0] for p in places} - set(PLACES))))
    if not args:
        verdict(*part, cases, weapons)   # a place without its card has no run: its cases fail there
        raise SystemExit
    survey([p for p in places if p.split("+")[0] not in lost], [int(s) for s in args[2].split(",")])
