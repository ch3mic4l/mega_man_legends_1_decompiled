/* The targets in a shot's way, by the game's own two tests (targets.h). */
#include "targets.h"
#include "actorhit.h"
#include "aim.h"
#include "gte.h"
#include "gte_state.h"
#include "hooks.h"
#include "memmap.h"
#include "nearobj.h"
#include "pc_hooks.h"
#include "plwork.h"
#include "ps1ops.h"

#include <stdlib.h>
#include <string.h>

/* PS1-layout: the fields of a game record, at their byte offsets in it. */
#define AT8(rec, off) (*(u8 *)((rec) + (off)))
#define AT16(rec, off) (*(s16 *)((rec) + (off)))
#define AT32(rec, off) (*(s32 *)((rec) + (off)))
#define ATU32(rec, off) (*(u32 *)((rec) + (off)))

extern s32 Nearobj_count[];
extern u8 Nearobj_pair_class_masks[], Projectile_homing_radius_table[];
extern u32 Hit_test_queue_tail[];
extern u8 Hit_test_queue[], Contact_queue_work[];
extern VECTOR Contact_probe_point;
extern s32 Nearobj_slot_mask[];
typedef struct { s16 zmax, xmin, xmax, ymin, ymax, pad; } NearobjWindow; /* per mode: depth limit, then x min / max and y min / max of the window */
extern NearobjWindow Nearobj_pick_windows[];
extern s8 Player_mode8_pick_window[];
extern u8 Nearobj_class_mask_mode0;
SVECTOR *Math_steer_direction(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b);
s32 Contact_move_target(u32 obj, u32 target, s32 arg, s32 mode);

/* ---- the copies ---- */

enum {
    SOLIDS = 64,      /* Hit_test_queue holds 64 records of 12 bytes (0x308 bytes to Hit_target_queue) */
    SPHERES = 64,     /* the capacity Nearobj_append_single checks */
    ROWS = 76,        /* what Nearobj_table can hold before Nearobj_entry_value */
    SHOT_FLAGS = 0x4000, /* class 2: a shot of the first player's record */
    SHOT_ID = 0x10,   /* the pool of the child effects: the ids 0x10..0x1F */
    SHOT_SIZE = 0x10C
};

typedef struct {
    u32 obj;
    s16 kind, arg;
    u8 id;
    /* filled by begin: */
    int live;
    s32 reach;
} Solid;
NATIVE_ONLY(Solid);

static Solid solids[SOLIDS];
static unsigned solid_count;
static NearRec spheres[ROWS + 2];
static u32 sphere_values[ROWS + 2];
static unsigned sphere_count;
static u8 sphere_skipped[ROWS + 2]; /* its owner does not let a shot steer to it */
static int slots_full;                /* no slot left for one more steering shot */
static u32 solids_pass = ~0u, spheres_pass = ~0u;

void pc_targets_keep_solids(void) {
    if (!pc_aim_on()) return;
    const u8 *rec = Hit_test_queue, *end = PS1_P(u8, Hit_test_queue_tail[0]);
    solid_count = 0;
    solids_pass = pc_hooks_frames_completed();
    for (; rec < end && solid_count < SOLIDS; rec += 12) {
        Solid *s = &solids[solid_count++];
        s->obj = ATU32(rec, 0);
        s->kind = AT16(rec, 4);
        s->arg = AT16(rec, 6);
        s->id = AT8(PS1_P(u8, s->obj), 1);
    }
}

void pc_targets_keep_spheres(void) {
    if (!pc_aim_on()) return;
    u32 n = (u32)Nearobj_count[0];
    sphere_count = n < SPHERES ? n : SPHERES;
    spheres_pass = pc_hooks_frames_completed();
    memcpy(spheres, Nearobj_table, ROWS * sizeof(spheres[0]));
    memcpy(sphere_values, Nearobj_entry_value, SPHERES * sizeof(sphere_values[0]));
    for (unsigned k = 0; k < sphere_count; k++) sphere_skipped[k] = (PS1_KUSEG_P(u32, spheres[k].link & 0x7FFFFF)[1] & 0x80) != 0; /* PS1-layout: word +4 */
    slots_full = (u32)Nearobj_slot_mask[0] >= 0xFFFFFF00u;
}

/* ---- the trace ---- */

/* One call of Nearobj_pair_collide that could mark the shot: the two walks' first and second record. */
typedef struct {
    u8 a0, a1, b0, b1;
} Pair;
NATIVE_ONLY(Pair);

static NearRec rows[ROWS + 2];
static u32 values[ROWS + 2];
static Pair pairs[ROWS * 4];
static unsigned pair_count, shot_row;
static int shot_slot, has_spheres, has_solids;
static s32 shot_bounds;
static VECTOR kept_point;
static PcGte kept_gte;
static int homes;       /* the shot steers to home_at */
static s16 home_at[3];
enum { STEER_BYTES = 0xE0 }; /* Math_steer_direction's work objects in game memory */
static u8 kept_steer[STEER_BYTES];

#define SHOT_ADDR SCRATCHPAD(0x200)
#define WORK_ADDR SCRATCHPAD(0x310)
#define SHOT_REC ((u8 *)MEMMAP_PTR(SHOT_ADDR))
#define WORK_REC ((u8 *)MEMMAP_PTR(WORK_ADDR))

/* The radius each launch routine and step registers its spheres with, current and previous point. */
static int radii(int slot, s32 radius[2]) {
    s32 r;
    switch (slot) {
    case 1: r = Projectile_homing_radius_table[((const PL_WORK *)Player_work)->f4F4.f4FC]; break;
    case 2: case 6: r = 0x20; break;
    case 3: r = PS1_P(s16, PS1_OVL_WINDOW_FIRST + 0x624)[(s8)PLW_U8(0x50C)]; break; /* Shl03_collision_extents */
    case 5: r = 8; break;
    case 8: case 11: r = 0x30; break;
    case 9: radius[0] = 8; radius[1] = 0x5C; return 1;
    case 10: r = PS1_P(s16, PS1_OVL_WINDOW_FIRST + 0x710)[(s8)PLW_U8(0x544)]; break; /* Shl_shell_widths */
    default: return 0; /* 13: Shl_update_segmented_beam only changes colour on a hit and goes on to the wall */
    }
    radius[0] = radius[1] = r;
    return 1;
}

static int is_shot(unsigned row, unsigned size) {
    return row >= shot_row && row < shot_row + size;
}

/* Nearobj_collide_pairs' two loops over the kept table with the shot's rows in it. Its callee moves the caller's index on for a joined
 * pair at every call, so which rows meet depends on all rows before them: walk the loops as they are and keep the calls about the shot. */
static void find_pairs(unsigned size) {
    unsigned n = sphere_count + size;
    pair_count = 0;
    for (unsigned i = 0; i + 1 < n; i++) {
        for (unsigned j = i + 1; j < n; j++) {
            if (i > ROWS || j > ROWS) break;
            if (!((Nearobj_pair_class_masks[rows[i].flags >> 13] << (rows[j].flags >> 13)) & 0x80)) continue;
            if (is_shot(i, size) ? is_shot(j, size) : !is_shot(j, size) && rows[i].link >> 24 == rows[j].link >> 24) continue;
            Pair p = {(u8)i, (u8)i, (u8)j, (u8)j};
            if (rows[i].flags & 0x600) p.a1 = (u8)++i;
            if (rows[j].flags & 0x600) p.b1 = (u8)++j;
            /* the callee marks the owners of the rows both indices end on, each with the other's value */
            u32 value = is_shot(p.a1, size) ? values[p.b1] : is_shot(p.b1, size) ? values[p.a1] : 0;
            /* Contact_probe_and_damage ends the shot on any bit of the mark's top byte: a value without one lets it through */
            if ((value >> 24) != 0 && pair_count < sizeof(pairs) / sizeof(pairs[0])) pairs[pair_count++] = p;
        }
    }
}

/* Nearobj_pair_collide's test of the two walks, without its writes. */
static int spheres_meet(const Pair *p) {
    const NearRec *a0 = &rows[p->a0], *a1 = &rows[p->a1], *b0 = &rows[p->b0], *b1 = &rows[p->b1];
    s32 reach = ((a0->flags & 0x1FF) + (b0->flags & 0x1FF)) * 4;
    u32 lim = (u32)reach * 2;
    if (lim < (u32)(a0->x - b0->x + reach) || lim < (u32)(a0->y - b0->y + reach) || lim < (u32)(a0->z - b0->z + reach)) return 0;
    int a_step = p->a1 != p->a0 ? 8 >> ((a0->flags & 0x600) >> 9) : 9;
    int b_step = p->b1 != p->b0 ? 8 >> ((b0->flags & 0x600) >> 9) : 9;
    for (int a = 0; a < 9; a += a_step) {
        for (int b = 0; b < 9; b += b_step) {
            s32 dx = (a0->x * (8 - a) + a1->x * a - (b0->x * (8 - b) + b1->x * b)) / 8;
            s32 dy = (a0->y * (8 - a) + a1->y * a - (b0->y * (8 - b) + b1->y * b)) / 8;
            s32 dz = (a0->z * (8 - a) + a1->z * a - (b0->z * (8 - b) + b1->z * b)) / 8;
            s32 r = ((a0->flags & 0x1FF) * 4 * (8 - a) + (a1->flags & 0x1FF) * 4 * a + (b0->flags & 0x1FF) * 4 * (8 - b) +
                     (b1->flags & 0x1FF) * 4 * b) / 8;
            if ((s32)((u32)r * (u32)r) >= (s32)((u32)dx * (u32)dx + (u32)dy * (u32)dy + (u32)dz * (u32)dz)) return 1;
        }
    }
    return 0;
}

/* The object's position in the test: a part's, or the record's own. The kinds 4 to 7 are effect records with another layout. */
static void solid_position(const Solid *s, s16 at[3]) {
    const u8 *obj = PS1_P(u8, s->obj);
    if (s->kind >= 4) obj += 0x38;
    else if (s->arg >= 0) obj += 0x180 + 8 * s->arg;
    else obj += 0x14;
    memcpy(at, obj, 6);
}

static s32 larger(s32 a, s32 b) {
    a = abs(a);
    b = abs(b);
    return a > b ? a : b;
}

/* How far from the object the test can still find anything, whatever its turn: all its boxes, the shot's bounds, both motions' slack. */
static s32 solid_reach(const Solid *s, const s32 *bounds) {
    const u8 *obj = PS1_P(u8, s->obj);
    u32 list = ATU32(obj, s->kind >= 4 ? 0x14 : 0x88);
    const u8 *box = PS1_P(u8, *PS1_P(u32, list));
    s32 x = 0, y = 0, z = 0, reach = 0x200;
    for (; ATU32(box, 8) != 0; box += 16) {
        const u8 *part = PS1_P(u8, ATU32(box, 8));
        x = larger(x, larger(AT16(box, 0), AT16(box, 2)));
        z = larger(z, larger(AT16(box, 4), AT16(box, 6)));
        for (s32 n = AT32(box, 12); n > 0; n--, part += 8) y = larger(y, larger(AT16(part, 0), AT16(part, 2)));
    }
    if (bounds != NULL) {
        for (int i = 0; i < 6; i++) reach += abs(((const s16 *)bounds)[i]);
    }
    if (s->kind < 4) {
        for (int i = 0; i < 3; i++) reach += abs((AT32(obj, 0x1C + 4 * i) >> 16) - (AT32(obj, 0x34 + 4 * i) >> 16));
    }
    return x + y + z + reach;
}

/* The point of the row or joined pair at *k, as the game takes it for aiming; *k moves on to its last row. */
static void row_middle(unsigned *k, SVECTOR *at) {
    const NearRec *r = &spheres[*k];
    at->vx = r->x;
    at->vy = r->y;
    at->vz = r->z;
    at->pad = 0;
    if ((r->flags & 0x600) == 0) return;
    ++*k;
    at->vx = (r->x + r[1].x) >> 1;
    at->vy = (r->y + r[1].y) >> 1;
    at->vz = (r->z + r[1].z) >> 1;
}

/* Which target a shot launched now steers to: Nearobj_pick_screen_centre's choice for the shot's side (weapon 1 side 0, weapon 8 side 1),
 * the one nearest to the middle column of the picture. The shot follows the last row the target's record registers before the shots' pool
 * is stepped (Nearobj_append_single and _pair write it there). */
static int find_home(int slot) {
    const NearobjWindow *w = &Nearobj_pick_windows[slot == 8 ? Player_mode8_pick_window[0] : 0];
    SVECTOR at, feet = {((const PL_WORK *)Player_work)->pos.x, ((const PL_WORK *)Player_work)->pos.y, ((const PL_WORK *)Player_work)->pos.z, 0};
    s32 depth, nearest = 0x7FFFFFFF;
    s16 sxy[2];
    u32 owner = 0;
    int found = 0;

    if (slots_full) return 0;
    gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(8)));
    gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(8)));
    gte_ldv0(&feet);
    gte_rtps();
    gte_mfc2_sz3q(&depth);
    s32 front = depth + 0x32;
    for (unsigned k = 0; k < sphere_count; k++) {
        if (!((Nearobj_class_mask_mode0 << (spheres[k].flags >> 13)) & 0x80)) continue;
        row_middle(&k, &at);
        if (k >= sphere_count || sphere_skipped[k]) continue;
        gte_ldv0(&at);
        gte_rtps();
        gte_mfc2_sz3q(&depth);
        gte_swc2(14, sxy, 0);
        if (depth <= front) continue;
        if (slot == 8 ? depth >= w->zmax || sxy[0] <= w->xmin || sxy[0] >= w->xmax || sxy[1] <= w->ymin || sxy[1] >= w->ymax
                      : depth >= 0x500 || (u32)((u16)sxy[0] - 0x83) >= 0x3B || (u32)((u16)sxy[1] - 1) >= 0xEF) continue;
        if (abs(0xA0 - sxy[0]) >= nearest) continue;
        nearest = abs(0xA0 - sxy[0]);
        owner = spheres[k].link & 0x7FFFFF;
        found = 1;
    }
    if (!found) return 0;
    found = 0;
    for (unsigned k = 0; k < shot_row; k++) {
        u32 mine = spheres[k].link & 0x7FFFFF;
        row_middle(&k, &at);
        if (mine != owner) continue;
        home_at[0] = at.vx;
        home_at[1] = at.vy;
        home_at[2] = at.vz;
        found = 1;
    }
    return found && (home_at[0] | home_at[1] | home_at[2]) != 0;
}

int pc_targets_steer(int step, const s16 point[4], SVECTOR *way) {
    VECTOR d;
    SVECTOR to = {0}, out;
    s32 side = 0x424, ahead = 0x0F746EA4;

    if (!homes) return 0;
    s16 z = home_at[2];
    if (has_solids && AT8(SHOT_REC, 0x76) != 0 && ATU32(SHOT_REC, 0xC0) != 0) {
        /* It rests on an object's top. The game keeps that object's address at +0xC0, where the steering reads the target's z, and
         * empties the word after the step while the shot has its near-object slot (Nearobj_project_and_clear_vertices): leaving
         * the top then stops no shot. Weapon 1 gives the slot back in its ninth step. */
        z = AT16(SHOT_REC, 0xC0);
        if (shot_slot == 8 || step < 9) ATU32(SHOT_REC, 0xC0) = 0;
    }
    if (shot_slot == 1 && step >= 4) { /* Projectile_step_homing turns less and less, and after its ninth update no more */
        if (step > 9) return 0;
        side = step < 9 ? 0x8F : 0x47;
        ahead = step < 9 ? 0x0FFD813C : 0x0FFF604C;
    }
    d.vx = home_at[0] - point[0];
    d.vy = home_at[1] - point[1];
    d.vz = z - point[2];
    if ((d.vx | d.vy | d.vz) == 0) return 0; /* VectorNormalS has no answer */
    if (abs(d.vx) > 0x687E || abs(d.vy) > 0x687E || abs(d.vz) > 0x687E) {
        d.vx >>= 2;
        d.vy >>= 2;
        d.vz >>= 2;
    }
    VectorNormalS(&d, &to);
    Math_steer_direction(&out, &to, way, side, ahead);
    *way = out;
    return 1;
}

void pc_targets_begin(int slot, const s32 *bounds) {
    s32 radius[2];
    u32 last = pc_hooks_frames_completed() - 1;
    unsigned size = slot == 5 || slot == 11 ? 1 : 2;

    shot_slot = slot;
    kept_point = Contact_probe_point;
    kept_gte = pc_gte;
    /* A copy counts for the one top that follows its pass: at any other nothing says its objects are still there. */
    has_spheres = spheres_pass == last && radii(slot, radius);
    if (has_spheres) {
        /* The shots' pool is stepped after the player registers and before the stage's effects do. */
        for (shot_row = sphere_count; shot_row > 0 && spheres[shot_row - 1].link >> 24 >= 0x20;) shot_row--;
        if (shot_row == 0) shot_row = sphere_count;
        memcpy(rows, spheres, shot_row * sizeof(rows[0]));
        memcpy(values, sphere_values, shot_row * sizeof(values[0]));
        memcpy(rows + shot_row + size, spheres + shot_row, (ROWS - shot_row) * sizeof(rows[0]));
        memcpy(values + shot_row + size, sphere_values + shot_row, (ROWS - shot_row) * sizeof(values[0]));
        for (unsigned k = 0; k < size; k++) {
            rows[shot_row + k].flags = (u16)(((u32)radius[k] >> 2) | (size == 2 ? 0x200 : 0) | SHOT_FLAGS);
            rows[shot_row + k].link = (u32)SHOT_ID << 24;
            values[shot_row + k] = 0;
        }
        find_pairs(size);
    }
    homes = has_spheres && (slot == 1 || slot == 8) && find_home(slot);
    if (homes) memcpy(kept_steer, pc_hook_steer_scratch(), STEER_BYTES);
    /* Weapons 9 and 13 never call Hit_queue_target. */
    has_solids = solids_pass == last && slot != 9 && slot != 13;
    if (!has_solids) return;
    for (unsigned k = 0; k < solid_count; k++) {
        const u8 *obj = PS1_P(u8, solids[k].obj);
        solids[k].live = (AT8(obj, 0) & 3) != 0 && AT8(obj, 1) == solids[k].id;
        if (solids[k].live) solids[k].reach = solid_reach(&solids[k], bounds);
    }
    memset(SHOT_REC, 0, SHOT_SIZE);
    AT8(SHOT_REC, 0) = 0x2B;
    AT8(SHOT_REC, 1) = SHOT_ID;
    /* Weapons 5 and 11 set it at the launch: such a shot is not taken onto an object's top (Contact_test_object). */
    AT8(SHOT_REC, 0x74) = shot_slot == 5 || shot_slot == 11;
    shot_bounds = (s32)PS1_A(bounds);
    AT32(SHOT_REC, 0x78) = shot_bounds;
}

void pc_targets_end(void) {
    Contact_probe_point = kept_point;
    pc_gte = kept_gte;
    if (homes) memcpy(pc_hook_steer_scratch(), kept_steer, STEER_BYTES);
    homes = 0;
}

/* One test of Contact_run_queue on the shot's record. The kinds 4 to 7 go through a work block that stands for the object. */
static s32 test_solid(const Solid *s) {
    if (s->kind < 4) {
        if (s->kind & 1) return Contact_test_object(s->obj, SHOT_ADDR, s->obj, s->arg, 0, s->kind >> 1);
        return Contact_move_target(s->obj, SHOT_ADDR, s->arg, s->kind >> 1);
    }
    const u8 *obj = PS1_P(u8, s->obj);
    u8 *work = WORK_REC;
    memcpy(work + 0x14, Contact_queue_work, 0x78); /* PS1-layout */
    memcpy(work + 0x14 /* PS1-layout */, obj + 0x38, 6); /* PS1-layout */
    memcpy(work + 0x2C /* PS1-layout */, obj + 0x38, 6); /* PS1-layout */
    memset(work + 0x44, 0, 6); /* PS1-layout */
    memset(work + 0x54, 0, 6); /* PS1-layout */
    for (int i = 0; i < 3; i++) {
        u32 fixed = (u32)AT16(obj, 0x38 + 2 * i) << 16;
        ATU32(work, 0x1C + 4 * i) = fixed;
        ATU32(work, 0x34 + 4 * i) = fixed;
    }
    ATU32(work, 0x88) = ATU32(obj, 0x14);
    ATU32(work, 0x78) = ATU32(obj, 0x44);
    if (s->kind & 1) return Contact_test_object(WORK_ADDR, SHOT_ADDR, s->obj, -1, 0, 1);
    return Contact_move_target(WORK_ADDR, SHOT_ADDR, -1, 1);
}

static int in_reach(const Solid *s, const s16 *point, const s16 *previous) {
    s16 at[3];
    s32 reach = s->reach;
    int near = 1;
    if (AT8(SHOT_REC, 0x76) != 0) return 1; /* resting on an object: leaving it is a result too */
    solid_position(s, at);
    for (int i = 0; i < 3; i++) reach += abs((s16)(point[i] - previous[i]));
    for (int i = 0; i < 3; i++) near &= abs((s16)(point[i] - at[i])) <= reach;
    return near;
}

/* Contact_run_queue's loop for the one target: up to nine hits, each with a new round of all tests. */
static int solids_stop(const s16 *previous) {
    u8 *shot = SHOT_REC;
    AT16(shot, 0x7C) = 0;
    for (int tries = 0; tries < 9; tries++) {
        s32 hit = 0;
        for (unsigned k = 0; k < solid_count && hit == 0; k++) {
            const Solid *s = &solids[k];
            if (s->live && (u32)s->kind < 8 && in_reach(s, &AT16(shot, 0x14), previous)) hit = test_solid(s);
        }
        if (hit == 0) break;
        AT16(shot, 0x7C) = (s16)hit;
    }
    return AT16(shot, 0x7C) != 0;
}

int pc_targets_stop(s32 pos[3], s16 point[4], const s16 previous[4]) {
    int hit = 0;

    if (has_spheres && pair_count != 0) {
        NearRec *row = &rows[shot_row];
        s16 first[3];
        for (int i = 0; i < 3; i++) first[i] = shot_slot == 2 ? (s16)(point[i] * 2 - previous[i]) : point[i];
        if (shot_slot == 11) first[1] -= 0x28;
        memcpy(row, first, 6);
        if (shot_slot != 5 && shot_slot != 11) memcpy(row + 1, shot_slot == 2 ? point : previous, 6);
        for (unsigned k = 0; k < pair_count && !hit; k++) hit = spheres_meet(&pairs[k]);
    }
    if (has_solids && solid_count != 0) {
        u8 *shot = SHOT_REC;
        s32 fixed[3];
        memcpy(shot + 0x14, point, 6); /* PS1-layout */
        memcpy(shot + 0x2C, previous, 6); /* PS1-layout */
        for (int i = 0; i < 3; i++) {
            fixed[i] = AT32(shot, 0x1C + 4 * i) = (s32)((u32)pos[i] << 8);
            AT32(shot, 0x34 + 4 * i) = (s32)((u32)(s32)previous[i] << 16);
        }
        /* A target pushes the shot out as it stops it: the mark takes the point where they met, as at a wall. */
        if (solids_stop(previous)) return 1;
        memcpy(point, shot + 0x14, 6); /* PS1-layout */
        for (int i = 0; i < 3; i++) {
            if (AT32(shot, 0x1C + 4 * i) != fixed[i]) pos[i] = AT32(shot, 0x1C + 4 * i) >> 8;
        }
    }
    return hit;
}
