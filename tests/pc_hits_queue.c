/* Made-up queues for the probe tests/pc_hits_live.c (PROBE), run by the game's own Contact_run_queue; built by tests/test_lock_shots.py, no game data.
 * The two contact tests are stand-ins: an object touches a target on a stretch of one line and pushes it elsewhere. They keep the first contact each
 * target really had, which is what the probe must name. */
#include "memmap.h"
#include "nearobj.h"
#include "plwork.h"
#include "psyq/libgte.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern s32 Nearobj_target[];
extern u8 ps1ram[], Pool_child_effect_records[], Contact_queue_work[];

void pc_runtime_signal_finalize(void) {}

static FILE *rows;
static FILE *log_file(void) { return rows; }
#include PROBE

enum { OBJECTS = 6, ROUNDS = 4000 };
PcGte pc_gte;
void Contact_run_queue(void);
static int real, first[SHOTS];       /* the id of the first contact in the run that counts; 0: none */
static struct { int from, to, push, other; } rule[OBJECTS];

static u8 *object(int k) { return ps1ram + 0x180000 + 0x200 * k; }

static s32 touch(u32 obj, u32 target) {
    u8 *t = PS1_P(u8, target);
    int k = (int)word(PS1_P(u8, obj), obj == PS1_A(Contact_queue_work) - 0x14 ? 0x78 : 0x44), at = half(t, 0x38), slot = (int)(t - Pool_child_effect_records) / SHOT_BYTES;
    s16 to;

    if (at < rule[k].from + half(object(k), 0x3A) || at > rule[k].to + half(object(k), 0x3A)) return 0;
    to = (s16)(at + rule[k].push);
    memcpy(t + 0x38, &to, 2);
    to = (s16)rule[k].other;            /* and it moves an object too: a later target finds it elsewhere */
    memcpy(object((k + 1) % OBJECTS) + 0x3A, &to, 2);
    if (real && first[slot] == 0) first[slot] = object(k)[1];
    return 1 + k;
}

s32 Contact_move_target(u32 obj, u32 target, s32 arg, s32 mode) { return touch(obj, target); }
s32 Contact_test_object(u32 obj, u32 target, u32 owner, s32 arg, s32 val, s32 mode) { return touch(obj, target); }

/* The queue as the game calls it, behind the wrapper: only its first run in a pass is the real one. */
int main(void) {
    int wrong = 0, contacts = 0, choice = 0;

    srand(1);
    for (int round = 0; round < ROUNDS; round++) {
        static u8 kept[PS1_RAM_SIZE];
        char *text = NULL, want[256] = "";
        size_t size = 0;
        int tests = 1 + rand() % 8, shots = 1 + rand() % 4, touching;

        memset(ps1ram, 0, PS1_RAM_SIZE);
        for (int k = 0; k < OBJECTS; k++) {
            u32 index = (u32)k;

            rule[k].from = rand() % 80, rule[k].to = rule[k].from + rand() % 40, rule[k].push = rand() % 81 - 40, rule[k].other = rand() % 3 ? 0 : rand() % 61 - 30;
            object(k)[1] = (u8)(7 + k), object(k)[2] = 3;
            memcpy(object(k) + 0x44, &index, 4);
        }
        for (int n = 0; n < tests; n++) {
            u32 rec[3] = {PS1_A(object(rand() % OBJECTS)), (u32)(rand() % 8), 0};      /* the object, its kind of test */

            memcpy(Hit_test_queue + QUEUE_ENTRY * n, rec, QUEUE_ENTRY);
        }
        for (int n = 0; n < shots; n++) {
            u8 *q = Pool_child_effect_records + SHOT_BYTES * n;
            u32 at = PS1_A(q);
            s16 x = (s16)(rand() % 100);

            q[0] = 1, q[2] = BUSTER, q[8] = 1;
            memcpy(q + 0x38, &x, 2);
            memcpy(Hit_target_queue + 4 * n, &at, 4);
        }
        Hit_test_queue_tail[0] = PS1_A(Hit_test_queue) + QUEUE_ENTRY * (u32)tests;
        Hit_target_queue_tail[0] = PS1_A(Hit_target_queue) + 4 * (u32)shots;
        memcpy(kept, ps1ram, sizeof(kept));
        /* the plain run, for the first contacts and for what the wrapper must leave behind */
        memset(first, 0, sizeof(first));
        real = 1;
        __real_Contact_run_queue();
        real = 0;
        static u8 plain[PS1_RAM_SIZE];
        memcpy(plain, ps1ram, sizeof(plain));
        memcpy(ps1ram, kept, sizeof(kept));
        rows = open_memstream(&text, &size);
        Contact_run_queue();
        fclose(rows);
        touching = 0;
        for (int n = 0; n < shots; n++)
            if (first[n]) touching++, sprintf(want + strlen(want), "O %d %d 3\n", n, first[n]);
        contacts += touching;
        choice += touching && tests > 1;
        if (strcmp(text, want) != 0 || memcmp(plain, ps1ram, sizeof(plain)) != 0) {
            if (wrong++ == 0) printf("round %d: the first contacts are\n%sand the probe says\n%s", round, want, text);
        }
        free(text);
    }
    printf("%d queues, %d first contacts, %d queues with a choice: %d wrong\n", ROUNDS, contacts, choice, wrong);
    return wrong != 0 || contacts < ROUNDS / 2;
}
