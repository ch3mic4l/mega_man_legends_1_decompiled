/* The Jev player's side of pc_game (jev_link.h). The state line mirrors state_pairs of redux/jev_probe.lua field by field, from the same
 * RAM words (docs/emulator.md, "Input recording and the Jev player", the table of state fields); only the way a word is read differs.
 * The extra PC area/step/title/scene facts support release_check.py; cross-backend comparisons use their existing shared field list. */
#include "jev_link.h"
#include "jev_foe.h"
#include "jev_shots.h"
#include "jev_wrec.h"

#include "gauge.h"
#include "kernel.h"
#include "memmap.h"
#include "mojislot.h"
#include "outpath.h"
#include "pad.h"
#include "pad_script.h"
#include "plwork.h"
#include "runtime.h"
#include "scene.h"
#include "stagedata.h"
#include "startscr.h"
#include "taskrec.h"

#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>

#define JEV_MIN_HOLD 4u            /* the Redux pad is never shown a tap shorter than four frames (pressscript.MIN_REDUX_HOLD) */
#define JEV_SLOTS 5                /* message-window slots */
#define JEV_REASON_TEXT 80         /* characters of a `Q` text kept (jev_probe.lua: reply:sub(3, 80)) */
#define JEV_MAX_ERRORS 5
#define JEV_SYNTH_MAX 4096         /* entries of --jev-synth */
#define JEV_REPLY_MAX 4096

extern s8 Game_stage;
extern s8 Stage_choice_group_by_stage[];          /* the stage's group of window records, -1 for none */
extern s32 Stage_choice_words[];        /* the stage window records' 2-bit states, 4 groups of 0x80 words */
extern u8 D_800B56AC[];          /* attack, energy, range, rapid */
extern s16 D_800C1B6C;           /* Lake boat life */
extern u16 D_800C1B6E;           /* Lake boat maximum life */
extern s8 D_800C1B62[];          /* current chapter, Game_work +0x52 */
extern u8 Game_pending_chapter[];         /* pending chapter, Game_work +0x53 */
extern MojiSlot Moji_work[];      /* the five message-window slots (Moji_work) */
extern u8 Hud_work[];           /* the HUD block: six 0x24-byte rows (src/main/collide_moji_hud.c, Hud); rows 2..4 hold an enemy's object */
extern u8 D_8009F108[];           /* the pool of 16 records of 0x3C0 (the spawn list's kind-0x20 entries), as main declares it */
extern u32 Pool_class20_in_use;            /* its in-use bits (bit 31 - n: record n), as main declares it */
extern u8 Pool_class40_records[];           /* the big-actor pool, 4 records of 0x5A4 (src/main/pool_alloc.c), as main declares it */
extern u8 Pool_class60_records[];           /* m7-segroute62: the pool of 32 records of 0x10C (Pool_take_class60_actor; the arena boss's kind-0x30 shots) */
extern u8 Pool_child_effect_records[];           /* m7-segroute62: the pool of 16 records of 0x10C (Pool_take_child_effect_slot) */
extern u32 Pool_class60_in_use, Pool_child_effect_in_use; /* their in-use bits (bit 31 - n: record n) */
extern u32 Pool_class40_in_use;            /* its in-use bits, as main declares it */
extern s32 Nearobj_target[];          /* the PS1 address of the R2 lock target record (0 for none), as main declares it */

/* m7-pcplay44: the summed life of the live records of the set in a pool (the same tests as jev_foe_pick_in in jev_foe.h) */
static int jev_foe_life_sum(const u8 *pool, int records, int stride, u32 inuse, const u32 *sel) {
    int i, sum = 0;

    for (i = 0; i < records; i++) {
        const JevFoe *r = (const JevFoe *)(pool + i * stride);

        if (((inuse << i) & (1u << 31)) != 0 && (r->flag & r->mask & 1) != 0 && jev_foe_sel_has(sel, r->kind) && r->life > 0) {
            sum += r->life;
        }
    }
    return sum;
}

/* A HUD enemy row (src/main/collide_moji_hud.c, HudRow) and the head of the object it names, as far as --jev-foe reads them. */
typedef struct {
    s8 mode;                       /* 0x00: 0 free, 3 taken */
    u8 pad1[0x1F];
    u32 obj;                       /* 0x20: the PS1 address of the row's object */
} JevHudRow;
PS1_LAYOUT(JevHudRow, 0x24);

static struct {
    int active;
    int live;
    int finished;
    int quiet;                     /* no message on stdout: set in the SIGABRT handler */
    FILE *log;
    int state_fd, action_fd;
    u32 from, step, end_pass, wait_s;
    u32 pass;                      /* the latest top seen, for the end line written at exit */
    int nerrors;
    char errors[JEV_MAX_ERRORS][120];
    char inbuf[JEV_REPLY_MAX + 1];
    size_t inlen;
    int record;                    /* --jev-record */
    int foe;                       /* --jev-foe */
    int foe_records;               /* --jev-foe-sel given: the foe is a pool record of foe_sel (jev_foe.h) */
    u32 foe_sel[8];                /* --jev-foe-sel: the selector set, 256 bits */
    int recs;                      /* --jev-recs */
    u16 wrec[JEV_WREC_MAX];        /* --jev-wrec */
    int wrec_n;
    PcPadSource inner;             /* the source the recorder replaced (the window's SDL input), or NULL */
    u16 script_mask;               /* the scripted presses' mask, handed over by pc_main */
    struct { u32 at, hold; u16 mask; } synth[JEV_SYNTH_MAX];
    int nsynth;
    u32 midpass;                   /* refreshes of a pass whose mask differs from the pass's first */
    u32 sampled_pass;              /* the pass of the latest first sample */
    u16 last_mask, first_mask;     /* the last mask logged / the first mask of the pass being sampled */
    u32 ram_from[JEV_RAMDUMP_MAX], ram_to[JEV_RAMDUMP_MAX]; /* --jev-ramdump */
    int ram_n;
    char ram_base[PATH_MAX + 8];   /* the log's confined path, the dump files' prefix */
} j;

void pc_jev_options_init(PcJevOptions *o) {
    memset(o, 0, sizeof(*o));
    o->step = 6;
    o->wait_s = 120;
}

static void note_error(const char *what, const char *why) {
    if (j.nerrors < JEV_MAX_ERRORS) {
        snprintf(j.errors[j.nerrors], sizeof(j.errors[0]), "%s%s", what, why);
    }
    j.nerrors++;
}

/* m7-segroute113: Game_work +0x66 / +0x67, the stage 5 / stage 6 unit counts (scene.h; each unit declares them itself) */
extern u8 Game_downtown_unit_count[], Game_city_hall_unit_count[];

/* jev_wrcut_count's flag test: an observer only, so a stage index that is not (or no longer) loaded must not reach ps1_to_host's fatal
 * range check */
static int wrcut_flag_top(const IdxRecord *rec, void *ctx) {
    u32 node = rec->node, flags;

    (void)ctx;
    if (node - PS1_KSEG0_BASE >= PS1_RAM_SIZE) {
        return -1;
    }
    flags = (PS1_P(StgNode, node)->sub[0] & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE;
    if (flags - PS1_KSEG0_BASE >= PS1_RAM_SIZE) {
        return -1;
    }
    return (*PS1_P(u32, flags) & 0xF0000000) != 0;
}

/* Extra route facts belong to PC logs; shared state formatting and controller messages keep their existing contract. */
static void append_route_facts(char *buf, size_t size) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    size_t used;
    int sp_energy = 0;
    int wrcut = -1;
    s8 group;

    if (size == 0) {
        return;
    }
    used = strlen(buf);
    /* m7-pcplay60: the armed special weapon's energy (as wen= on the foe line, m7-pcplay44), on every line */
    if (pl->f170 > 0 && pl->f170 < 16) {
        sp_energy = *(const s16 *)((const u8 *)pl + 0x4F4 + 8 * pl->f170 + 6);   /* PS1-layout */
    }
    /* m7-segroute113: wrcut, how many records of the stage index the next Stage_idx_save_choices (the save) would clear in the stage's group of
     * window records (Stage_choice_words, saved at image +0x480): jev_wrec.h's jev_wrcut_count, a record whose object's flag word has a bit in its
     * top nibble and whose halfword d (+6) has none in 0xFFF (a piece worn down), counted only in the 16-record words the walk stores
     * (m7-segroute113fix: not the last, partial one before the terminator). The states are cleared only when Stage_idx_save_choices runs (at the
     * save, not during the fight), so a route that keeps every piece keeps wrcut at 0. -1 with no group; -2 when an address is outside
     * RAM (an index not loaded); -3 while the stage is not running (Game_work +0, the state line's gmode, other than 3): during the stage
     * load the index is in place before the objects it points at are set up, so their flag words are not yet the game's (the intact route
     * read 31 from pass 4973 to 5112, gmode 1; the save runs only in gmode 3) */
    group = Stage_choice_group_by_stage[(u8)Game_stage];
    if (group >= 0 && group < 4) {
        wrcut = (u8)Game_work[0] != 3 ? -3 : jev_wrcut_count((const IdxRecord *)MEMMAP_PTR(STAGE_IDX), wrcut_flag_top, NULL);
    }
    snprintf(buf + used, size - used,
             " flag53d=%d flag521=%d boat_hp=%d boat_max=%u zenny_raw=%d"
             " buster_attack=%u buster_energy=%u buster_range=%u buster_rapid=%u"
             " part0=%u part1=%u part2=%u flag50b=%d flag50d=%d flag50f=%d hp_max=%d flag523=%d"
             " flag537=%d flag538=%d flag539=%d sp_energy=%d flag68=%d flag618=%d canteen=%u canteen_max=%u units5=%u units6=%u wrcut=%d",
             Sce_flag_test(0x53D) != 0, Sce_flag_test(0x521) != 0,
             (int)D_800C1B6C, (unsigned)D_800C1B6E, (int)Game_zenny[0],
             (unsigned)D_800B56AC[0], (unsigned)D_800B56AC[1], (unsigned)D_800B56AC[2], (unsigned)D_800B56AC[3],
             (unsigned)Moji_scenario_short_list[0], (unsigned)Moji_scenario_short_list[1], (unsigned)Moji_scenario_short_list[2],
             Sce_flag_test(0x50B) != 0, Sce_flag_test(0x50D) != 0, Sce_flag_test(0x50F) != 0,
             (int)pl->life_max, Sce_flag_test(0x523) != 0,   /* m7-pcplay59: max life; 0x523 the Life Gauge */
             Sce_flag_test(0x537) != 0, Sce_flag_test(0x538) != 0, Sce_flag_test(0x539) != 0,   /* m7-pcplay60: the three keys */
             sp_energy,
             Sce_flag_test(0x68) != 0, Sce_flag_test(0x618) != 0,   /* m7-pcplay63: sub-city 1's street 3 cleared (st1d Subcity_step_key_door) */
             (unsigned)Game_start_count[0], (unsigned)Game_start_count_limit[0],   /* m7-pcplay64: the Energy Canteen's units and size (Game_work +0x7C/+0x7D) */
             (unsigned)Game_downtown_unit_count[0], (unsigned)Game_city_hall_unit_count[0],   /* m7-segroute113: the stage 5 / 6 unit counts (Game_work +0x66/+0x67, saved) */
             wrcut);
}

static void log_line(const char *line) {
    char text[4800];        /* m7-segroute114: room for --jev-recs' pieces= with the route facts (was 1536) */

    snprintf(text, sizeof(text), "%s", line);
    if (strncmp(line, "S ", 2) == 0 || strncmp(line, "end ", 4) == 0) {
        append_route_facts(text, sizeof(text));
    }
    fputs(text, j.log);
    fputc('\n', j.log);
    fflush(j.log);
}

/* --jev-recs (m7-segroute60): ` lk=<f|b><index>` (the lock target Nearobj_target as a record of the pool D_8009F108 or the big-actor pool
 * Pool_class40_records; `lk=-` for none, `lk=?` for another address) and ` recs=` with every in-use record of both pools (jev_foe.h, jev_recs_text;
 * `f` items for D_8009F108, `b` for Pool_class40_records; `recs=-` when both are empty). */
static int pool_index(u32 addr, const u8 *pool, int records, int stride) {
    u32 base = PS1_A(pool);

    if (addr >= base && addr < base + (u32)(records * stride) && (addr - base) % (u32)stride == 0) {
        return (int)((addr - base) / (u32)stride);
    }
    return -1;
}

/* m7-segroute114, with --jev-recs: ` pieces=p<R>:<x>:<z>:<d>,...` every record of the stage index that the save's walk would clear once
 * worn down (wrcut_flag_top 1: its object's flag word has a top-nibble bit), up to the walk's terminator: its index R, its halfwords +0 and
 * +4 (signed; the record's world x and z, on a 256-unit grid: st05's group-0 record 79 at (-1024, 5632) and 82 at (-2560, 6144), where the
 * uptown boss's missed kind-1 shots wear them; m7-segroute114) and its live d (+6, low 12 bits; 0 = worn down, cleared at the save).
 * `pieces=-` with none, outside gmode 3 or with no window group (as wrcut's -3 / -1); a record whose flag word cannot be read ends the
 * list. Whole items only: a full buffer drops the rest. jev_state_tail writes it (jev_wrec.h); this is its `ok`. */
static int pieces_ok(void) {
    s8 group = Stage_choice_group_by_stage[(u8)Game_stage];

    return group >= 0 && group < 4 && (u8)Game_work[0] == 3;
}

static void append_recs(char *buf, size_t size) {
    u32 tgt = (u32)Nearobj_target[0];
    size_t used = strlen(buf);
    int k;

    if (tgt == 0) {
        snprintf(buf + used, size - used, " lk=-");
    } else if ((k = pool_index(tgt, D_8009F108, JEV_FOE_POOL_RECORDS, JEV_FOE_POOL_STRIDE)) >= 0) {
        snprintf(buf + used, size - used, " lk=f%d", k);
    } else if ((k = pool_index(tgt, Pool_class40_records, JEV_FOE_POOL3_RECORDS, JEV_FOE_POOL3_STRIDE)) >= 0) {
        snprintf(buf + used, size - used, " lk=b%d", k);
    } else {
        snprintf(buf + used, size - used, " lk=?");
    }
    used = strlen(buf);
    snprintf(buf + used, size - used, " recs=");
    if (jev_recs_text(buf, size, 'f', D_8009F108, JEV_FOE_POOL_RECORDS, JEV_FOE_POOL_STRIDE, Pool_class20_in_use) +
            jev_recs_text(buf, size, 'b', Pool_class40_records, JEV_FOE_POOL3_RECORDS, JEV_FOE_POOL3_STRIDE, Pool_class40_in_use) == 0) {
        used = strlen(buf);
        snprintf(buf + used, size - used, "-");
    }    /* m7-segroute62: ` shots=` with every in-use record of the two 0x10C pools (`s` items for Pool_class60_records, `t` for Pool_child_effect_records;
     * the same item fields, read through the same record head; `shots=-` when both are empty) */
    used = strlen(buf);
    snprintf(buf + used, size - used, " shots=");
    if (jev_recs_text(buf, size, 's', Pool_class60_records, JEV_SHOT_POOL_RECORDS, JEV_SHOT_POOL_STRIDE, Pool_class60_in_use) +
            jev_recs_text(buf, size, 't', Pool_child_effect_records, JEV_SHOT_POOL2_RECORDS, JEV_SHOT_POOL_STRIDE, Pool_child_effect_in_use) == 0) {
        used = strlen(buf);
        snprintf(buf + used, size - used, "-");
    }
}

void pc_jev_state_text(char *buf, size_t size) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    int msg = 0, ask = 0, sel = 0, i;
    u32 txt = 0;

    for (i = 0; i < JEV_SLOTS; i++) {
        const MojiSlot *slot = &Moji_work[i];

        if ((slot->flags & (1u << 31)) != 0) {                 /* bit 31: the window is shown */
            if (msg == 0) {
                txt = (u32)slot->w6C & PS1_RAM_MASK;            /* the parse position, as an offset in RAM */
            }
            msg |= 1 << i;
            if ((slot->flags & 0x800u) != 0) {                  /* a question waits for its answer */
                if (ask == 0) {
                    sel = slot->b71;
                }
                ask |= 1 << i;
            }
        }
    }
    snprintf(buf, size,
             "stage=%d win=%u x=%d y=%d z=%d yaw=%d hp=%d gmode=%d mode=%d msg=%d ask=%d sel=%d txt=%u stun=%d lock=%d fire=%d rand_calls=%u"
             " chapter=%d pending_chapter=%d area=%d step=%d title=%d flag1a=%d flag0=%d flag4=%d flag605=%d flag606=%d flag608=%d flag609=%d flag7e1=%d"
             " flag21=%d flag44=%d flag53=%d flag534=%d flag535=%d flag536=%d flag49=%d flag607=%d flag2a=%d flag44b=%d flag563=%d flag4c8=%d wsel=%d flag604=%d"
             " flag521=%d jump=%d",
             (int)Game_stage, (unsigned)*PS1_P(const u32, PS1_STAGE_WINDOW), (int)pl->pos.x, (int)pl->pos.y, (int)pl->pos.z, (int)pl->rot.y,
             (int)pl->life, (int)(u8)Game_work[0], (int)(s8)D_800B5320[0], msg, ask, sel, (unsigned)txt, (pl->f168 | pl->f169) != 0 ? 1 : 0,
             (pl->f174 & 0x02) != 0 ? 1 : 0, (pl->f174 & 0x80) != 0 ? 1 : 0,
             (unsigned)psyq_rand_calls(), (int)(u8)D_800C1B62[0], (int)Game_pending_chapter[0], (int)(u8)D_800C1B61[0], (int)(u8)Game_work[1], (int)Title_task_rec.b.state,
             Sce_flag_test(0x1A) != 0, Sce_flag_test(0) != 0, Sce_flag_test(4) != 0, Sce_flag_test(0x605) != 0,
             Sce_flag_test(0x606) != 0, Sce_flag_test(0x608) != 0, Sce_flag_test(0x609) != 0, Sce_flag_test(0x7E1) != 0,
             /* m7-pcplay36: the Clozer sub-gate's three keys, the boss (0x53), the completed key (0x44) and the refractor scene's 0x21 */
             Sce_flag_test(0x21) != 0, Sce_flag_test(0x44) != 0, Sce_flag_test(0x53) != 0, Sce_flag_test(0x534) != 0,
             Sce_flag_test(0x535) != 0, Sce_flag_test(0x536) != 0,
             /* m7-pcplay38: the sub-gate generator's flag (ST13 MSG entry 0x12), which powers its lifts (st13 Stg_entry_object_wait_player_use) */
             Sce_flag_test(0x49) != 0, Sce_flag_test(0x607) != 0, Sce_flag_test(0x2A) != 0,
             /* m7-pcplay43: area 5's raised west chest (0x44B), the Guidance Unit it holds (0x563) and the Active Buster Roll develops from it (0x4C8) */
             Sce_flag_test(0x44B) != 0, Sce_flag_test(0x563) != 0, Sce_flag_test(0x4C8) != 0,
             /* m7-pcplay45: the special weapon chosen at Roll's (Change Weapon writes +0x172; `mode` is +0x170, the armed one, which
              * takes +0x172 only on an area entry that allows weapons: the Flutter's areas do not) */
             (int)pl->f172,
             /* m7-pcplay46: the Woods boss's defeat (st0a func_8010E254 state 3 sets 0x604 only) */
             Sce_flag_test(0x604) != 0,
             /* m7-pcplay52: the Jump Springs Roll develops from the Spring Set (0x521) and their START-screen switch, bit 0 of +0x16B
              * (Actor_action_jump: jump velocity -0x320 instead of -0x1C0) */
             Sce_flag_test(0x521) != 0, pl->f16B & 1);
    if (j.foe && j.foe_records) {
        size_t used = strlen(buf);
        int n = 0, n3 = 0, tot, wen = 0;
        long long d = 0, d3 = 0;
        int k = jev_foe_pick_in(D_8009F108, JEV_FOE_POOL_RECORDS, JEV_FOE_POOL_STRIDE, Pool_class20_in_use, j.foe_sel, pl->pos.x, pl->pos.z, &n, &d);
        /* m7-pcplay37: and the big-actor pool (st13's boss bodies); the nearer of the two pools' picks */
        int k3 = jev_foe_pick_in(Pool_class40_records, JEV_FOE_POOL3_RECORDS, JEV_FOE_POOL3_STRIDE, Pool_class40_in_use, j.foe_sel, pl->pos.x, pl->pos.z, &n3, &d3);
        const u8 *picked = k >= 0 ? D_8009F108 + k * JEV_FOE_POOL_STRIDE : 0;

        if (k3 >= 0 && (k < 0 || d3 < d)) {
            picked = Pool_class40_records + k3 * JEV_FOE_POOL3_STRIDE;
        }
        n += n3;
        /* m7-pcplay44: the life of every live record of the set (both pools; st13's boss has three bodies) and the armed special
         * weapon's energy, the s16 at +6 of the player's slot record +0x4F4 + 8 * slot (docs/pc-ahead.md; 0 with none armed) */
        tot = jev_foe_life_sum(D_8009F108, JEV_FOE_POOL_RECORDS, JEV_FOE_POOL_STRIDE, Pool_class20_in_use, j.foe_sel) +
              jev_foe_life_sum(Pool_class40_records, JEV_FOE_POOL3_RECORDS, JEV_FOE_POOL3_STRIDE, Pool_class40_in_use, j.foe_sel);
        if (pl->f170 > 0 && pl->f170 < 16) {
            wen = *(const s16 *)((const u8 *)pl + 0x4F4 + 8 * pl->f170 + 6);   /* PS1-layout */
        }
        if (picked) {
            const JevFoe *foe = (const JevFoe *)picked;

            snprintf(buf + used, size - used, " foe=%d fx=%d fy=%d fz=%d fm=%d fk=%d fn=%d ftot=%d wen=%d", (int)foe->life, (int)foe->x,
                     (int)foe->y, (int)foe->z, (int)(((u32)foe->mode << 8) | foe->sub), (int)foe->kind, n, tot, wen);
        } else {
            snprintf(buf + used, size - used, " foe=-1 fn=0 ftot=0 wen=%d", wen);
        }
    } else if (j.foe) {
        const JevHudRow *rows = (const JevHudRow *)Hud_work;
        size_t used = strlen(buf);

        for (i = 2; i < 5; i++) {
            if (rows[i].mode != 0 && rows[i].obj != 0) {
                const JevFoe *foe = PS1_P(const JevFoe, rows[i].obj);

                snprintf(buf + used, size - used, " foe=%d fx=%d fy=%d fz=%d fm=%d", (int)foe->life, (int)foe->x, (int)foe->y, (int)foe->z,
                         (int)(((u32)foe->mode << 8) | foe->sub));
                break;
            }
        }
        if (i == 5) {
            snprintf(buf + used, size - used, " foe=-1");
        }
    }
    if (j.recs) {
        append_recs(buf, size);
    }
    /* --jev-wrec (m7-uptown2): ` wr<G>_<R>=<state>` per named stage window record, its 2-bit state in group G of Stage_choice_words (0x200 bytes a
     * group, 16 records a word; what Stage_choice_get_for_stage reads and Stage_choice_set writes; saved at image +0x480); then, with --jev-recs, the
     * pieces as the line's last field, so a long list never crowds those fields out of the buffer (it writes only whole items;
     * m7-segroute114fix). jev_wrec.h's jev_state_tail holds that order, and pc_selftest checks it (m7-segroute114fix2). */
    jev_state_tail(buf, size, j.wrec, j.wrec_n, Stage_choice_words, Stage_choice_group_by_stage[(u8)Game_stage], (const IdxRecord *)MEMMAP_PTR(STAGE_IDX), j.recs,
                   j.recs ? pieces_ok() : 0, wrcut_flag_top, NULL);
}

/* the end line, the error lines, and the end of the process (exit status 0, or 1 with errors) */
static void finish(const char *reason, u32 pass) {
    char state[4096], text[JEV_REASON_TEXT * 4 + 64], line[4700];
    size_t k;
    int i;

    if (j.finished) {
        return;
    }
    j.finished = 1;
    pc_jev_state_text(state, sizeof(state));
    snprintf(text, sizeof(text), "%s", reason);
    for (k = 0; text[k] != 0; k++) {
        if (text[k] == ' ' || text[k] == '\t' || text[k] == '\n' || text[k] == '\r') {
            text[k] = '_';
        }
    }
    snprintf(line, sizeof(line), "end pass=%u errors=%d midpass=%u reason=%s %s", (unsigned)pass, j.nerrors, (unsigned)j.midpass, text, state);
    log_line(line);
    for (i = 0; i < j.nerrors && i < JEV_MAX_ERRORS; i++) {
        snprintf(line, sizeof(line), "error %d %s", i + 1, j.errors[i]);
        log_line(line);
    }
    if (!j.quiet) {
        printf("pc_game: jev: ended at pass %u: %s\n", (unsigned)pass, reason);
        fflush(stdout);
    }
}

static void end_run(const char *reason, u32 pass) {
    finish(reason, pass);
    exit(j.nerrors != 0 ? 1 : 0);
}

/* abort() (a closure stub: missing.c prints its stop line first) runs no exit function: the end line is written here, with the reason `abort`
 * (tools/pc/jev_pcrun.py replaces it with the stop line's text), and the signal goes on to its default action, the core-less abort */
static void on_abort(int sig) {
    j.quiet = 1;
    finish("abort", j.pass);
    signal(sig, SIG_DFL);
    raise(sig);
}

static void at_exit(void) {
    if (j.active && !j.finished) {
        finish("run ended", j.pass);
    }
}

/* ---- the FIFOs ---------------------------------------------------------------------------------------------------------- */

static double now_s(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

/* The state line down the state FIFO, within the wait (--jev-wait) like the reply. The descriptor is nonblocking: a full pipe (no reader, or
 * one that does not read) is waited for with poll(POLLOUT) until a monotonic deadline, a partial write goes on from where it stopped, EINTR
 * retries. -1 and `why` on expiry or a write error. */
static int send_line(const char *text, const char **why) {
    char line[4352];
    size_t n, done = 0;
    double deadline = now_s() + (double)j.wait_s;

    n = (size_t)snprintf(line, sizeof(line), "%s\n", text);
    if (n >= sizeof(line)) {
        *why = "the state line is too long";
        return -1;
    }
    while (done < n) {
        struct pollfd pfd;
        double left;
        ssize_t w = write(j.state_fd, line + done, n - done);

        if (w > 0) {
            done += (size_t)w;
            continue;
        }
        if (w < 0 && errno == EINTR) {
            continue;
        }
        if (w == 0 || (errno != EAGAIN && errno != EWOULDBLOCK)) {
            *why = "the state pipe write failed";
            return -1;
        }
        left = deadline - now_s();
        if (left <= 0) {
            *why = "the state pipe stayed full within the wait";
            return -1;
        }
        pfd.fd = j.state_fd;
        pfd.events = POLLOUT;
        pfd.revents = 0;
        if (poll(&pfd, 1, (int)(left < 5 ? left * 1000 + 1 : 5000)) < 0 && errno != EINTR) {
            *why = "poll failed";
            return -1;
        }
    }
    return 0;
}

/* The next reply line into `line` (no newline), or -1 and `why` (timeout, closed FIFO, a line that is too long). */
static int read_line(char *line, size_t size, const char **why) {
    double deadline = now_s() + (double)j.wait_s;

    for (;;) {
        char *nl = memchr(j.inbuf, '\n', j.inlen);
        struct pollfd pfd;
        double left;
        ssize_t n;

        if (nl != NULL) {
            size_t len = (size_t)(nl - j.inbuf);

            if (len >= size) {
                *why = "reply too long";
                return -1;
            }
            memcpy(line, j.inbuf, len);
            line[len] = 0;
            memmove(j.inbuf, nl + 1, j.inlen - len - 1);
            j.inlen -= len + 1;
            return 0;
        }
        if (j.inlen >= JEV_REPLY_MAX) {
            *why = "reply too long";
            return -1;
        }
        left = deadline - now_s();
        if (left <= 0) {
            *why = "no answer within the wait";
            return -1;
        }
        pfd.fd = j.action_fd;
        pfd.events = POLLIN;
        pfd.revents = 0;
        n = poll(&pfd, 1, (int)(left < 5 ? left * 1000 + 1 : 5000));
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            *why = "poll failed";
            return -1;
        }
        if (n > 0) {
            size_t used = j.inlen < JEV_REPLY_MAX ? j.inlen : JEV_REPLY_MAX;
            ssize_t r = read(j.action_fd, j.inbuf + used, JEV_REPLY_MAX - used);

            if (r < 0 && errno == EINTR) {
                continue;
            }
            if (r <= 0) {
                *why = "the action pipe closed";
                return -1;
            }
            j.inlen += (size_t)r;
        }
    }
}

/* `A BUTTONS HOLD`: the chord's mask and the hold, or 0 with *mask 0 for `-`; -1 when it is not that */
static int parse_action(const char *reply, u16 *mask, u32 *hold, char *buttons, size_t buttons_size) {
    const char *p = reply + 2, *sp;
    unsigned long long v = 0;
    size_t len;

    if (reply[0] != 'A' || reply[1] != ' ') {
        return -1;
    }
    sp = strchr(p, ' ');
    if (sp == NULL || sp == p || sp - p >= (long)buttons_size) {
        return -1;
    }
    len = (size_t)(sp - p);
    memcpy(buttons, p, len);
    buttons[len] = 0;
    sp++;
    if (*sp == 0) {
        return -1;
    }
    for (; *sp != 0; sp++) {
        if (*sp < '0' || *sp > '9' || (v = v * 10 + (unsigned)(*sp - '0')) > PC_PAD_SCRIPT_HOLD_MAX) {
            return -1;
        }
    }
    *hold = (u32)v;
    *mask = 0;
    if (strcmp(buttons, "-") != 0) {
        const char *q = buttons;

        while (*q != 0) {
            const char *plus = strchr(q, '+');
            size_t n = plus != NULL ? (size_t)(plus - q) : strlen(q);
            u16 m = pc_pad_button_from_name(q, n);

            if (m == 0) {
                return -1;
            }
            *mask |= m;
            q += n + (plus != NULL ? 1 : 0);
        }
        if (*hold < JEV_MIN_HOLD) {
            return -1;
        }
    }
    return 0;
}

/* ---- the recorder (--jev-record) ---------------------------------------------------------------------------------------------- */

/* the synthetic feed: a chord is down from the top of its pass for `hold` passes (redux/jev_probe.lua's synth_vsync) */
static u16 synth_mask(u32 pass) {
    u16 m = 0;
    int i;

    for (i = 0; i < j.nsynth; i++) {
        if (pass >= j.synth[i].at && pass < j.synth[i].at + j.synth[i].hold) {
            m |= j.synth[i].mask;
        }
    }
    return m;
}

/* the pad core's source while recording, asked at every vertical blank: the mask the game will be shown, remembered for the log */
static u16 record_source(void) {
    u16 m = (u16)((j.inner != NULL ? j.inner() : 0) | j.script_mask | synth_mask(j.pass));
    char line[48];

    if (j.pass < 1 || j.finished) {                    /* nothing is recorded before the game is in its frame loop */
        return m;
    }
    if (j.pass > j.sampled_pass) {
        j.sampled_pass = j.pass;
        j.first_mask = m;
        if (m != j.last_mask) {
            snprintf(line, sizeof(line), "pad %u 0x%04x", (unsigned)j.pass, (unsigned)m);
            log_line(line);
            j.last_mask = m;
        }
    } else if (m != j.first_mask) {
        j.midpass++;
        j.first_mask = m;
    }
    return m;
}

/* "PASS|BUTTON[+BUTTON]|HOLD;..." into j.synth. 0, or -1 with a message */
static int parse_synth(const char *text, char *err, size_t err_size) {
    const char *p = text;

    while (*p != 0) {
        char *end;
        unsigned long at, hold;
        const char *bar;
        u16 mask = 0;

        at = strtoul(p, &end, 10);
        if (end == p || *end != '|' || at > 2147483647ul) {
            snprintf(err, err_size, "--jev-synth: expected PASS|BUTTON[+BUTTON]|HOLD at \"%.20s\"", p);
            return -1;
        }
        p = end + 1;
        bar = strchr(p, '|');
        if (bar == NULL) {
            snprintf(err, err_size, "--jev-synth: no HOLD after \"%.20s\"", p);
            return -1;
        }
        while (p < bar) {
            const char *plus = memchr(p, '+', (size_t)(bar - p));
            size_t n = plus != NULL ? (size_t)(plus - p) : (size_t)(bar - p);
            u16 m = pc_pad_button_from_name(p, n);

            if (m == 0) {
                snprintf(err, err_size, "--jev-synth: not a button: \"%.*s\"", (int)(n < 20 ? n : 20), p);
                return -1;
            }
            mask |= m;
            p += n + (plus != NULL ? 1 : 0);
        }
        p = bar + 1;
        hold = strtoul(p, &end, 10);
        if (end == p || hold == 0 || hold > PC_PAD_SCRIPT_HOLD_MAX || (*end != 0 && *end != ';')) {
            snprintf(err, err_size, "--jev-synth: bad HOLD at \"%.20s\"", p);
            return -1;
        }
        if (j.nsynth >= JEV_SYNTH_MAX) {
            snprintf(err, err_size, "--jev-synth: more than %d presses", JEV_SYNTH_MAX);
            return -1;
        }
        j.synth[j.nsynth].at = (u32)at;
        j.synth[j.nsynth].hold = (u32)hold;
        j.synth[j.nsynth].mask = mask;
        j.nsynth++;
        p = end + (*end == ';' ? 1 : 0);
    }
    return 0;
}

int pc_jev_recording(void) {
    return j.active && j.record;
}

void pc_jev_script_mask(u16 mask) {
    j.script_mask = mask;
}

/* ---- the top of a pass ------------------------------------------------------------------------------------------------------ */

static int at_step(u32 pass) {
    return pass >= j.from && (pass - j.from) % j.step == 0;
}

/* --jev-ramdump: ps1ram, raw, to <log>.<pass>.ram (a failed write is a noted error, the run goes on). */
static void ram_dump(u32 pass) {
    char path[PATH_MAX + 40], at[24], why[PATH_MAX + 120];
    FILE *f;
    int k;

    for (k = 0; k < j.ram_n && (pass < j.ram_from[k] || pass > j.ram_to[k]); k++) {
    }
    if (k == j.ram_n) {
        return;
    }
    snprintf(path, sizeof(path), "%s.%u.ram", j.ram_base, (unsigned)pass);
    snprintf(at, sizeof(at), "at pass %u", (unsigned)pass); /* the error names the pass: the path may not fit */
    /* the log's checks (m7-replaydiv1fix): the directory is the log's, confined under build/ at open; pc_out_open refuses a link
     * or a file that is not plain before it truncates */
    f = pc_out_open(path, why, sizeof(why));
    if (f == NULL) {
        note_error("ramdump: refused (a link, not a plain file) or cannot open, ", at); /* why holds the path: too long for the log */
        return;
    }
    if (fwrite(ps1ram, 1, PS1_RAM_SIZE, f) != PS1_RAM_SIZE) {
        note_error("ramdump: short write ", at);
    }
    if (fclose(f) != 0) {
        note_error("ramdump: close failed ", at);
    }
}

static void decide(const PcPassEvent *ev, const char *state_line) {
    char reply[JEV_REPLY_MAX], buttons[96], log[160], err[200];
    const char *why = NULL;
    u16 mask = 0;
    u32 hold = 0;

    if (send_line(state_line, &why) != 0) {
        note_error("player: ", why);
        snprintf(log, sizeof(log), "player: %s", why);
        end_run(log, ev->pass);
    }
    if (read_line(reply, sizeof(reply), &why) != 0) {
        note_error("player: ", why);
        snprintf(log, sizeof(log), "player: %s", why);
        end_run(log, ev->pass);
    }
    if (reply[0] == 'Q') {
        snprintf(log, sizeof(log), "player quit: %.*s", JEV_REASON_TEXT - 2, reply[1] != 0 ? reply + 2 : "");
        end_run(log, ev->pass);
    }
    if (parse_action(reply, &mask, &hold, buttons, sizeof(buttons)) != 0) {
        note_error("bad reply: ", "(not `A BUTTONS HOLD` or `Q why`)");
        end_run("bad reply", ev->pass);
    }
    snprintf(log, sizeof(log), "act pass=%u buttons=%s hold=%u", (unsigned)ev->pass, buttons, (unsigned)hold);
    log_line(log);
    if (mask != 0 && pc_pad_script_add_pass(ev->pass, mask, hold, err, sizeof(err)) != 0) {
        note_error("press: ", err);
        end_run("press refused", ev->pass);
    }
}

void pc_jev_top(const PcPassEvent *ev) {
    char state[4096], line[4200];

    if (!j.active || j.finished) {
        return;
    }
    j.pass = ev->pass;
    if (j.end_pass != 0 && ev->pass >= j.end_pass) {
        if (at_step(ev->pass)) {
            ram_dump(ev->pass);
            pc_jev_state_text(state, sizeof(state));
            snprintf(line, sizeof(line), "S pass=%u cd=%u %s", (unsigned)ev->pass, (unsigned)ev->cd, state);
            log_line(line);
        }
        end_run("end pass", ev->pass);
    }
    if (at_step(ev->pass)) {
        ram_dump(ev->pass);
        pc_jev_state_text(state, sizeof(state));
        snprintf(line, sizeof(line), "S pass=%u cd=%u %s", (unsigned)ev->pass, (unsigned)ev->cd, state);
        log_line(line);
        if (j.live) {
            decide(ev, line);
        }
    }
}

/* ---- start-up -------------------------------------------------------------------------------------------------------------- */

static int open_fifo(const char *path, const char *what, int *fd, char *err, size_t err_size) {
    struct stat st;

    *fd = open(path, O_RDWR | O_NOCTTY);
    if (*fd < 0 || fstat(*fd, &st) != 0) {
        snprintf(err, err_size, "%s: cannot open %s", what, path);
        return -1;
    }
    if (!S_ISFIFO(st.st_mode)) {
        snprintf(err, err_size, "%s: %s is not a FIFO", what, path);
        close(*fd);
        *fd = -1;
        return -1;
    }
    return 0;
}

int pc_jev_start(const PcJevOptions *o, const char *root, char *err, size_t err_size) {
    char dir[PATH_MAX], normal[PATH_MAX], path[PATH_MAX + 8];
    const char *slash;

    if (o->log == NULL) {
        snprintf(err, err_size, "--jev-log FILE is required with the other --jev options");
        return -1;
    }
    if (o->step == 0) {
        snprintf(err, err_size, "--jev-step is not a count of at least 1");
        return -1;
    }
    if ((o->state_fifo == NULL) != (o->action_fifo == NULL)) {
        snprintf(err, err_size, "--jev-live needs both FIFOs");
        return -1;
    }
    if (o->record && o->state_fifo != NULL) {
        snprintf(err, err_size, "--jev-record and --jev-live are two modes");
        return -1;
    }
    if (o->synth != NULL && !o->record) {
        snprintf(err, err_size, "--jev-synth needs --jev-record");
        return -1;
    }
    slash = strrchr(o->log, '/');
    if (slash == NULL) {
        snprintf(dir, sizeof(dir), ".");
    } else if (slash == o->log) {
        snprintf(dir, sizeof(dir), "/");
    } else if ((size_t)(slash - o->log) >= sizeof(dir)) {
        snprintf(err, err_size, "--jev-log: the path is too long");
        return -1;
    } else {
        snprintf(dir, sizeof(dir), "%.*s", (int)(slash - o->log), o->log);
    }
    if (pc_out_confine_dir(root, dir, normal, sizeof(normal), err, err_size) != 0) {
        return -1;
    }
    if (pc_out_join(path, sizeof(path), normal, slash != NULL ? slash + 1 : o->log) != 0) {
        snprintf(err, err_size, "--jev-log: the path is too long");
        return -1;
    }
    memset(&j, 0, sizeof(j));
    j.state_fd = j.action_fd = -1;
    j.log = pc_out_open(path, err, err_size);
    if (j.log == NULL) {
        return -1;
    }
    j.from = o->from;
    j.step = o->step;
    memcpy(j.ram_from, o->ram_from, sizeof(j.ram_from));
    memcpy(j.ram_to, o->ram_to, sizeof(j.ram_to));
    j.ram_n = o->ram_n;
    snprintf(j.ram_base, sizeof(j.ram_base), "%s", path);
    j.end_pass = o->end_pass;
    j.wait_s = o->wait_s != 0 ? o->wait_s : 120;
    if (o->state_fifo != NULL) {
        if (open_fifo(o->state_fifo, "--jev-live", &j.state_fd, err, err_size) != 0 ||
            open_fifo(o->action_fifo, "--jev-live", &j.action_fd, err, err_size) != 0) {
            fclose(j.log);
            j.log = NULL;
            return -1;
        }
        if (fcntl(j.state_fd, F_SETFL, fcntl(j.state_fd, F_GETFL) | O_NONBLOCK) != 0) {
            snprintf(err, err_size, "--jev-live: cannot make %s nonblocking", o->state_fifo);
            fclose(j.log);
            j.log = NULL;
            return -1;
        }
        j.live = 1;
    }
    if (o->record) {
        j.record = 1;
        if (o->synth != NULL && parse_synth(o->synth, err, err_size) != 0) {
            fclose(j.log);
            j.log = NULL;
            return -1;
        }
        j.inner = pc_pad_set_source(record_source);
    }
    j.foe = o->foe || o->foe_records;
    j.foe_records = o->foe_records;
    j.recs = o->recs;
    memcpy(j.wrec, o->wrec, sizeof(j.wrec));
    j.wrec_n = o->wrec_n;
    memcpy(j.foe_sel, o->foe_sel, sizeof(j.foe_sel));
    j.active = 1;
    log_line(j.live ? "jev 1 mode=live backend=pc" : j.record ? "jev 1 mode=record backend=pc" : "jev 1 mode=replay backend=pc");
    atexit(at_exit);
    signal(SIGABRT, on_abort);
    return 0;
}

int pc_jev_active(void) {
    return j.active;
}
