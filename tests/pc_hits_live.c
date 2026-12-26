/* Appended to tests/pc_lock_live.c by tools/pc/lock_shots.py: which object the game's lock picked and what every buster shot really met. The answers are
 * the game's own: its two collision tests run as they are, then again for one shot at a time to learn which object it was (everything
 * is put back). In the log of that file, the rows of a pass before its P row, in the order the game makes them:
 *     O slot id kind                    the first solid object that stopped the shot (Contact_run_queue)
 *     E slot r solid                    the shot's own step ends it: r 0x7FFF a sphere, another number not 0 the map; solid: the mark of an O row
 *     J slot count r x y z vx vy vz     each buster shot after its step (count 0: launched in this pass), its radius, place and velocity
 *     Q id x y z r x y z r              while a shot is up: each sphere, or joined pair, of the objects a shot can meet
 *     B slot id kind damage             the shot met this object's sphere (Nearobj_collide_pairs): its next step ends it
 *     U slot                            it met a sphere and no single object explains it
 *     N target id kind area x y z n x y z r    the target for the next pass (0: none): address, near-object id, word +0 >> 8 & 0xFFFF, the area of the
 *                                       stage, its place +0x14 at which the lock aims, its spheres, the one it was picked by */
#include "movecheck.h"
#include "nearobj.h"
#include "gte_state.h"

enum { SHOTS = 16, SHOT_BYTES = 0x10C, BUSTER = 129, QUEUE_ENTRY = 12 };
extern s32 Nearobj_count[];
extern u8 Nearobj_pair_class_masks[];
extern u32 Nearobj_entry_value[];
extern u8 Hit_test_queue[], Hit_target_queue[], D_800C1B61[];
extern u32 Hit_test_queue_tail[], Hit_target_queue_tail[];
void Nearobj_pair_collide(u32 *pi, u32 *pj, s16 *keep);

static u8 *buster(int k) {
    u8 *q = Pool_child_effect_records + SHOT_BYTES * k;

    return (q[0] & 1) && q[2] == BUSTER && q[8] != 0 ? q : NULL;
}

static int half(const u8 *rec, int off) {
    s16 v;

    memcpy(&v, rec + off, 2);
    return v;
}

static u32 word(const u8 *rec, int off) {
    u32 v;

    memcpy(&v, rec + off, 4);
    return v;
}

static int kind_of(int id) {
    const u8 *rec = Nearobj_lookup_id(id);

    return rec != NULL ? rec[2] | rec[3] << 8 : -1;
}

s32 __real_Contact_probe_and_damage(u8 *rec, s32 damage);
s32 __wrap_Contact_probe_and_damage(u8 *rec, s32 damage) {
    long at = rec - Pool_child_effect_records;
    s32 r = __real_Contact_probe_and_damage(rec, damage);

    if (at >= 0 && at < SHOTS * SHOT_BYTES && at % SHOT_BYTES == 0 && rec[2] == BUSTER && (r != 0 || half(rec, 0x7C) != 0))
        fprintf(log_file(), "E %ld %d %d\n", at / SHOT_BYTES, r, half(rec, 0x7C));
    return r;
}

void __real_Contact_run_queue(void);
void __wrap_Contact_run_queue(void) {
    static u8 before[PS1_RAM_SIZE], after[PS1_RAM_SIZE], pad_before[1024], pad_after[1024];
    PcGte gte_before = pc_gte, gte_after;
    u32 entries = (Hit_test_queue_tail[0] - PS1_A(Hit_test_queue)) / QUEUE_ENTRY, targets = (Hit_target_queue_tail[0] - PS1_A(Hit_target_queue)) / 4;
    int any = 0, marked[SHOTS];

    for (int k = 0; k < SHOTS; k++) any |= buster(k) != NULL;
    if (any) {
        memcpy(before, ps1ram, sizeof(before));
        memcpy(pad_before, MEMMAP_PTR(SCRATCHPAD(0)), sizeof(pad_before));
    }
    __real_Contact_run_queue();
    if (!any) return;
    any = 0;
    for (int k = 0; k < SHOTS; k++) any |= marked[k] = buster(k) != NULL && half(buster(k), 0x7C) != 0;
    if (!any) return;
    memcpy(after, ps1ram, sizeof(after));
    memcpy(pad_after, MEMMAP_PTR(SCRATCHPAD(0)), sizeof(pad_after));
    gte_after = pc_gte;
    for (int k = 0; k < SHOTS; k++) {
        u8 *q = Pool_child_effect_records + SHOT_BYTES * k;
        u32 shot = PS1_A(q), turn = 0;
        int found = 0;

        if (!marked[k]) continue;
        while (turn < targets && word(before + (PS1_A(Hit_target_queue) - PS1_KSEG0_BASE), 4 * (int)turn) != shot) turn++;
        /* The queue takes one target after the other, and each meets the entries in their order. So: the targets before this shot as they were, then the
         * shot against the first entry, the first two, ... The entry that brings its mark is its first contact; what it would have met later is not named. */
        for (u32 n = 1; turn < targets && !found && n <= entries; n++) {
            memcpy(ps1ram, before, sizeof(before));
            memcpy(MEMMAP_PTR(SCRATCHPAD(0)), pad_before, sizeof(pad_before));
            pc_gte = gte_before;
            Hit_target_queue_tail[0] = PS1_A(Hit_target_queue) + 4 * turn;
            __real_Contact_run_queue();
            memcpy(Hit_target_queue, &shot, 4);
            Hit_target_queue_tail[0] = PS1_A(Hit_target_queue) + 4;
            Hit_test_queue_tail[0] = PS1_A(Hit_test_queue) + QUEUE_ENTRY * n;
            __real_Contact_run_queue();
            if (half(q, 0x7C) != 0) {
                const u8 *obj = PS1_P(u8, word(Hit_test_queue, (int)(QUEUE_ENTRY * (n - 1))));

                found = 1;
                fprintf(log_file(), "O %d %d %d\n", k, obj[1], obj[2] | obj[3] << 8);
            }
        }
        if (!found) fprintf(log_file(), "U %d\n", k);
    }
    memcpy(ps1ram, after, sizeof(after));
    memcpy(MEMMAP_PTR(SCRATCHPAD(0)), pad_after, sizeof(pad_after));
    pc_gte = gte_after;
}

/* The game pairs two rows only if its table lets the class of the earlier one meet the class of the later one. */
static int may_meet(u32 a, u32 b) {
    u32 i = a < b ? a : b, j = a < b ? b : a;

    return ((Nearobj_pair_class_masks[Nearobj_table[i].flags >> 13] << (Nearobj_table[j].flags >> 13)) & 0x80) != 0;
}

/* The game's pair test for one shot and one object: its words are emptied before and put back after. 1: the shot ends by it. */
static int meets(u32 shot, u32 row, int *damage) {
    u8 *mine = PS1_P(u8, (Nearobj_table[shot].link & 0x7FFFFF) + PS1_KSEG0_BASE), *its = PS1_P(u8, (Nearobj_table[row].link & 0x7FFFFF) + PS1_KSEG0_BASE);
    u8 kept_mine[16], kept_its[16];
    s16 keep[4] = {0};
    u32 i = shot < row ? shot : row, j = shot < row ? row : shot;
    int hit;

    memcpy(kept_mine, mine, 16);
    memcpy(kept_its, its, 16);
    memset(mine, 0, 4);
    memset(its, 0, 4);
    Nearobj_pair_collide(&i, &j, keep);
    hit = word(mine, 0) >> 24 != 0;
    *damage = (int)(word(its, 0) & 0xFFFF);
    memcpy(its, kept_its, 16);
    memcpy(mine, kept_mine, 16);
    return hit;
}

void __real_Nearobj_collide_pairs(void);
void __wrap_Nearobj_collide_pairs(void) {
    u32 n = (u32)Nearobj_count[0], tgt;
    int up = 0, best[4] = {0}, spheres = 0, near = 0x7FFFFFFF;
    const PL_WORK *pl = (const PL_WORK *)Player_work;

    for (int k = 0; k < SHOTS; k++) {
        const u8 *q = buster(k);

        if (q == NULL) continue;
        up = 1;
        fprintf(log_file(), "J %d %d %d %d %d %d %d %d %d\n", k, q[0x0B], half(q, 0x98), half(q, 0x14), half(q, 0x16), half(q, 0x18), half(q, 0x44), half(q, 0x46), half(q, 0x48));
    }
    __real_Nearobj_collide_pairs();
    tgt = (u32)Nearobj_target[0];
    for (u32 row = 0; row < n; row++) {
        const NearRec *a = &Nearobj_table[row], *b = a->flags & 0x600 ? a + 1 : a;
        int id = (int)(a->link >> 24), x = (a->x + b->x) >> 1, y = (a->y + b->y) >> 1, z = (a->z + b->z) >> 1;
        int d = (x - pl->pos.x) * (x - pl->pos.x) + (y - pl->pos.y) * (y - pl->pos.y) + (z - pl->pos.z) * (z - pl->pos.z);

        /* class 2: a shot of his; before or behind the object in the table */
        if (up && ((Nearobj_pair_class_masks[2] << (a->flags >> 13)) | (Nearobj_pair_class_masks[a->flags >> 13] << 2)) & 0x80)
            fprintf(log_file(), "Q %d %d %d %d %d %d %d %d %d\n", id, a->x, a->y, a->z, (a->flags & 0x1FF) * 4, b->x, b->y, b->z, (b->flags & 0x1FF) * 4);
        if (tgt != 0 && id == (int)Nearobj_selected_id) {
            spheres++;
            if (d < near) near = d, best[0] = x, best[1] = y, best[2] = z, best[3] = (a->flags & 0x1FF) * 4;
        }
        if (b != a) row++;
    }
    for (int k = 0; k < SHOTS; k++) {
        const u8 *q = buster(k);
        u32 shot = n;
        int found = 0;

        if (q == NULL || word(q, 0xC4) >> 24 == 0) continue;
        for (u32 row = 0; row < n; row++) {
            if (Nearobj_table[row].link >> 24 == q[1]) shot = row;
            if (Nearobj_table[row].flags & 0x600) row++;
        }
        for (u32 row = 0; shot < n && row < n; row++) {
            int damage;

            if (row != shot && Nearobj_table[row].link >> 24 != q[1] && may_meet(shot, row) && meets(shot, row, &damage)) {
                found = 1;
                fprintf(log_file(), "B %d %d %d %d\n", k, (int)(Nearobj_table[row].link >> 24), kind_of((int)(Nearobj_table[row].link >> 24)), damage);
            }
            if (Nearobj_table[row].flags & 0x600) row++;
        }
        if (!found) fprintf(log_file(), "U %d\n", k);
    }
    if (tgt == 0) {
        fprintf(log_file(), "N 0 0 0 %d 0 0 0 0 0 0 0 0\n", D_800C1B61[0]);
    } else {
        const u8 *t = PS1_P(u8, tgt);

        fprintf(log_file(), "N %u %d %d %d %d %d %d %d %d %d %d %d\n", tgt, (int)Nearobj_selected_id, t[2] | t[3] << 8, D_800C1B61[0], half(t, 0x14), half(t, 0x16), half(t, 0x18),
                spheres, best[0], best[1], best[2], best[3]);
    }
}
