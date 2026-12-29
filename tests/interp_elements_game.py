"""N9 half of tests/interp_keys_game.py: the observer's instrumentation, the
planted faults and the judgement of an audit run's output.

Run only through tests/interp_keys_game.py in a disposable MJS game checkout.
"""
from collections import Counter, defaultdict
from pathlib import Path
import os
import re

SITES = ("billboard", "stage", "sprite", "line", "square", "shadow")
REASONS = ("no_step_owner", "no_record", "unknown_owner", "full", "no_identity", "ambiguous", "kind_withheld")
# The kinds that may carry keys: each has a real-game run that shows its pairs right (the route named). The store's
# switches (keys.c, kinds[]) and the observer's own list (interp_elements.c, keyed9) must say the same
# (tests/test_interp_elements.py). A kind without a run stays off, with the reason the store gives.
PROVEN = {"billboard": "kattelox, death", "stage": "kattelox", "sprite": "kattelox", "shadow": "kattelox, death"}
# The observer's own names of the places that tell their elements apart, written here from the game's code by hand
# (not read from the PC_HOOK(key_part) lines the store uses): file -> (the call, the name, the game's part number).
PARTS = {
    "src/main/stage_fx.c": [("packet = Effect_take_sprite_primitive();\n        packet[1] = 0x2C808080;",
                             "pickup sprite", "0")],
    "src/ovl/st02/flight_motion.c": [("Shadow_queue_at_ground(&((St02TumbleFx *)fx)->pos, 0x1F4, 0x200, 0);",
                                      "st02 tumbling thing's shadow", "0")],
    "src/ovl/st05/stage_objects.c": [("Shadow_queue_at_ground(&v, 0x12C, 0x200, 0);", "st05 attack actor body shadow", "0"),
                                     ("Shadow_queue_at_ground(&v, 0xC8, 0x155, obj->f56);", "st05 attack actor part shadow", "i"),
                                     ("Shadow_queue_at_ground(&rec->pos, 0x30, 0x200, 0);", "st05 dropped item's shadow", "0")],
    "src/ovl/st06/charge_and_path_actors.c": [
        ("Shadow_queue_at_ground((u8 *)h + 0x14, 0x100, 0x200, 0);", "st06 variant actor's shadow", "0"),
    ],
    "src/ovl/st06/flyers_and_routes.c": [
        ("Shadow_queue_at_ground(&actor->pos, 0x80, 0x200, actor->f56);",
         "st06 flyer's shadow", "0"),
    ],
    "src/ovl/st06/route_and_puff_fx.c": [
        ("packet = Effect_take_sprite_primitive();\n            if (!(effect->f09 & 1)) {",
         "st06 jittered quad", "point + (shade_index & 8) * 2"),
    ],
    "src/ovl/st06/timed_motion_actors.c": [
        ("Shadow_queue_at_ground(&((StgRec *)h)->f180[0], 0xC0, 0x200, 0);",
         "st06 timed actor's shadow", "0"),
    ],
    "src/ovl/st0a/boss_exit.c": [
        ("Shadow_queue_at_ground((u8 *)h + 0x38, 0x140, 0x200, 0);", "st0a scaled model's shadow", "0"),
    ],
    "src/ovl/st0a/shots_and_particles.c": [
        ("Shadow_queue_at_ground(&r->pos, 0x30, 0x200, 0);", "st0a dropped item's shadow", "0"),
        ("packet = Effect_take_sprite_primitive();\n        index = count & 0xFF;",
         "st0a homing orb's trail", "count"),
        ("packet = Effect_take_sprite_primitive();\n            phase = r->fCC - St0a_ring_emission_rows[i][0];",
         "st0a gathering ring", "i"),
        ("packet = Effect_take_sprite_primitive();\n            if ((u32)r->fCC < (u32)St0a_ring_emission_rows[i][0]) {",
         "st0a spreading ring", "i"),
        ("Shadow_queue_at_ground(&tmp, 0x20, 0x200, 0);", "st0a homing thing's shadow", "0"),
    ],
    "src/ovl/st0b/effects_and_shots.c": [
        ("packet = Effect_take_sprite_primitive();\n        packet[1] = 0x2E808080;",
         "st0b homing shot", "count"),
        ("packet = (u32 *)Effect_take_sprite_primitive();\n        index = count & 0xFF;",
         "st0b homing orb's trail", "count"),
        ("packet = Effect_take_sprite_primitive();\n            phase = r->fCC - St0b_ring_emission_rows[i][0];",
         "st0b gathering ring", "i"),
        ("packet = Effect_take_sprite_primitive();\n            if ((u32)r->fCC < (u32)St0b_ring_emission_rows[i][0]) {",
         "st0b spreading ring", "i"),
        ("packet = (u32 *)Effect_take_sprite_primitive();\n        packet[1] = 0x2E808080;",
         "st0b homing trail", "count"),
        ("packet = (u32 *)Effect_take_sprite_primitive();\n        packet[1] = *(u32 *)((u8 *)r + 0x18);",
         "st0b rising sprite", "0"),
    ],
    "src/ovl/st0c/turning_and_leashed_actors.c": [
        ("Shadow_queue_at_ground(&rec->pos, 0x30, 0x200, 0);", "st0c dropped item's shadow", "0"),
    ],
    "src/ovl/st0e/ruins_actors.c": [
        ("Shadow_queue_at_ground((u8 *)rec + 0xAC, 0x30, 0x200, rec->f56);",
         "st0e hoverer's shadow", "0"),
    ],
    "src/ovl/st10/walker_and_shots.c": [
        ("Shadow_queue_at_ground(&((StgMove *)rec)->pos, 0x30, 0x200, 0);",
         "st10 dropped item's shadow", "0"),
    ],
    "src/ovl/st11/npcs_and_shooters.c": [
        ("Shadow_queue_at_ground(&obj->pos, 0x30, 0x200, 0);", "st11 dropped item's shadow", "0"),
    ],
    "src/ovl/st14/boss_and_lake_group.c": [
        ("Shadow_queue_at_ground((u8 *)r + 0xAC /* PS1-layout */, 0x30, 0x200, (s16)r->f56);",
         "st14 hoverer's shadow", "0"),
    ],
    "src/ovl/st17/part_motion_particles.c": [
        ("packet = Effect_take_sprite_primitive();\n                /* PS1-layout: prim is",
         "st17 timed spark", "index"),
    ],
    "src/ovl/st17/point_actors_shots.c": [
        ("packet = (u32 *)Effect_take_sprite_primitive();\n        packet[1] = 0x2E808080;",
         "st17 homing shot", "count"),
        ("packet = Effect_take_sprite_primitive();\n        index = count & 0xFF;",
         "st17 homing orb's trail", "count"),
        ("packet = Effect_take_sprite_primitive();\n            phase = (u32)r->fCC - St17_ring_emission_rows[i].start;",
         "st17 gathering ring", "i"),
        ("packet = Effect_take_sprite_primitive();\n            if ((u32)r->fCC < (u32)St17_ring_emission_rows[i].start) {",
         "st17 spreading ring", "i"),
        ("packet = Effect_take_sprite_primitive();\n        packet[1] = (c << 16)",
         "st17 sphere quad", "i"),
    ],
    "src/ovl/st19/proximity_actor_shots.c": [
        ("packet = Effect_take_sprite_primitive();\n        packet[1] = 0x2E808080;",
         "st19 homing shot", "count"),
        ("Shadow_queue_at_ground(&rec->pos, 0x30, 0x200, 0);",
         "st19 dropped item's shadow", "0"),
        ("packet = (u32 *)Effect_take_sprite_primitive();\n        index = count & 0xFF;",
         "st19 homing orb's trail", "count"),
        ("packet = Effect_take_sprite_primitive();\n            phase = (u32)r->fCC - St19_ring_emission_rows[i].start;",
         "st19 gathering ring", "i"),
        ("packet = Effect_take_sprite_primitive();\n            if ((u32)r->fCC < (u32)St19_ring_emission_rows[i].start) {",
         "st19 spreading ring", "i"),
    ],
    "src/ovl/st19/sparks_and_particles.c": [
        ("pkt = Effect_take_sprite_primitive();",
         "st19 pulsing spark", "spark_index + (counters[2u * spark_index] >= 0x40) * 16"),
    ],
    "src/ovl/st1a/boss_and_shots.c": [
        ("Shadow_queue_at_ground(&record->pos, 0x30, 0x200, 0);",
         "st1a dropped item's shadow", "0"),
        ("Shadow_queue_at_ground((u8 *)record + 0xAC, 0x30, 0x200, record->f56);",
         "st1a hoverer's shadow", "0"),
    ],
    "src/ovl/st1a/effects.c": [
        ("packet = Effect_take_sprite_primitive();\n        /* Colour, then the texture corners",
         "st1a panel of the row", "panelIndex"),
        ("packet = Effect_take_sprite_primitive();\n            gs = (u32)v << 8;",
         "st1a burst spark", "spark_index"),
    ],
    "src/ovl/st1a/foe_combat.c": [
        ("packet = Effect_take_sprite_primitive();\n            age = work->age[slot]",
         "st1a ring band", "band + slot * 24"),
    ],
    "src/ovl/st1a/ground_actors.c": [
        ("Shadow_queue_at_ground(&draw_pos, 0x24, 0x200, 0);",
         "st1a scripted actor's shadow", "0"),
    ],
    "src/ovl/st1a/quad_actors_shutters.c": [
        ("packet = Effect_take_sprite_primitive();\n    if (age < 16) {",
         "st1a red quad", "0"),
    ],
    "src/ovl/st1d/enemy_shots.c": [
        ("Shadow_queue_at_ground(&rec->pos, 0x30, 0x200, 0);",
         "st1d dropped item's shadow", "0"),
    ],
    "src/ovl/st1e/sprite_scroll_textures.c": [
        ("Shadow_queue_at_ground(&((StgRec *)hdr)->f38, 0x32, 0x2AB, 0);",
         "st1e fixed shadow", "0"),
    ],
}
DECL = """void audit_step(const void *);
void audit_part(const char *, int);
void audit_prim(const void *);
void audit_shadow(unsigned, const unsigned char *, const unsigned char *, unsigned);
void audit_element(unsigned, unsigned, const unsigned char *);
void audit_model(unsigned, const unsigned char *, unsigned, unsigned, unsigned, const unsigned char *, const int *);
int audit_drop(void);
"""
# The st05 landing actor queues its body shadow under one flag (0x100) and its four part shadows under another (0x80).
# The game's code sets and clears the two together (src/ovl/st05/stage_objects.c: 0x19E at the set-up, |= 0x180,
# & 0xFE7F), so on a played route the first never goes while the others stay: the reviewed fault's own scene (a first
# element gone, the later ones drawn) is made in the real scene by the observer's game C, which leaves the body shadow
# out on every odd pass in the binaries of DROPS (audit_drop, N9_DROP_FIRST; in every other binary it changes nothing).
DROP = ("        PC_HOOK(key_part, 0);\n        Shadow_queue_at_ground(&v, 0x12C, 0x200, 0);\n",
        "        if (!audit_drop()) {\n        PC_HOOK(key_part, 0);\n        Shadow_queue_at_ground(&v, 0x12C, 0x200, 0);\n        }\n")
DROP_FILE = "src/ovl/st05/stage_objects.c"
# first_dropped: the store as it is, in the dropped scene: green, no wrong pair, and the scene is there (first_gone).
# count_identity: the reviewed fault in the same dropped scene: red, with wrong pairs.
GREEN = {"first_dropped": ("landing", "first_gone")}
DROPS = ("first_dropped", "count_identity")
STEP = re.compile(r"^(\s*)(PS1_FN\(ObjCallR?, .*\)\((\w+)\);)$", re.M)

# Largest move of a joined element in one pass, in world units (the largest
# axis of the centre; for a line also of its second end), per route, site and
# owner kind: the measured maximum of the reference run, frozen. A longer
# move is red unless REVIEWED lists it with its cause. A kind the run shows
# and this table lacks is red, and so is a listed kind the run lacks.
LIMITS = {
    "kattelox": {
        ("billboard", "10/81"): 101, ("billboard", "80/00"): 12, ("billboard", "80/02"): 0, ("billboard", "80/05"): 0,
        ("billboard", "80/06"): 14, ("billboard", "80/07"): 8, ("billboard", "80/09"): 0, ("billboard", "80/82"): 0,
        ("billboard", "80/83"): 5, ("billboard", "a0/00"): 12, ("billboard", "a0/06"): 0, ("billboard", "a0/07"): 8,
        ("billboard", "a0/09"): 13,
        ("shadow", "00/00"): 44, ("shadow", "20/03"): 48, ("shadow", "20/05"): 4, ("shadow", "20/11"): 0,
        ("shadow", "20/1f"): 4, ("shadow", "20/25"): 3, ("shadow", "20/35"): 0, ("shadow", "40/02"): 32,
        ("shadow", "40/04"): 16, ("shadow", "40/05"): 147, ("shadow", "40/08"): 2,
        # its own step is 23 in x and 52 in z (src/ovl/st02/flight_motion.c, St02_step_tumbling_arc_fx)
        ("shadow", "e0/0d"): 52,
        ("sprite", "80/87"): 68, ("stage", "80/87"): 69,
    },
    "death": {
        ("billboard", "60/06"): 32, ("billboard", "80/02"): 0, ("billboard", "80/08"): 7, ("billboard", "80/83"): 2,
        ("shadow", "00/00"): 37, ("shadow", "20/00"): 16, ("shadow", "20/03"): 20, ("shadow", "20/1f"): 4,
        ("shadow", "20/28"): 0, ("shadow", "20/2b"): 0, ("shadow", "40/05"): 0, ("shadow", "60/06"): 32,
    },
}
# (route, site, kind, pass, move) -> (how many, class, cause). The class is checked against the pair's own values
# (fits), so a listed pass cannot excuse another kind of move:
#   ground  a shadow's y is the height of the ground under its actor: y alone steps, x and z stay inside the limit
#           (32767 is the game's "no ground here");
#   placed  the owner itself was put elsewhere: x or z steps over the limit;
#   unknown shown as it is.
# A listed move explains a snap. It never grants permission to interpolate.
GROUND = "the ground under the actor changes height (y only)"
NO_GROUND = "the ground lookup answers 32767, no ground under the actor (y only)"
SCENE = "the st00 scene puts the actor elsewhere; the store is not named, shown as it is"
REVIEWED = {
    ("kattelox", "shadow", "00/00", 9856, 72): (1, "unknown", "z steps 72, twice the walk's 36; cause unknown, shown as it is"),
    **{("kattelox", "shadow", "00/00", t, 192): (1, "ground", GROUND) for t in (4673, 7385, 8884)},
    ("kattelox", "shadow", "00/00", 22272, 4584): (1, "placed", "src/ovl/st03/area_spawns_and_forest_scenes.c:970 "
                                                   "Stg_step_forest_arrival_scene, state 2 (N8's row of this pass)"),
    **{("kattelox", "shadow", "20/03", t, 128): (1, "ground", GROUND) for t in (1387, 1494, 1589)},
    **{("kattelox", "shadow", "40/05", t, 32768): (1, "ground", NO_GROUND) for t in (17508, 17597, 17615)},
    ("kattelox", "shadow", "40/05", 16190, 7168): (1, "placed", "src/ovl/st00/scene_cues.c:398 St00_cue_set_actor_modes_8_and_0 "
                                                   "(N8's row of this pass: z by 651), and the ground there is 7168 higher"),
    **{("kattelox", "shadow", "40/05", t, 7168): (1, "ground", GROUND) for t in (16684, 16745)},
    **{("kattelox", "shadow", "40/08", t, step): (1, "placed", SCENE) for t, step in ((15697, 384), (16549, 127), (16988, 448))},
    ("death", "shadow", "20/00", 5095, 32768): (1, "ground", NO_GROUND),
    ("death", "shadow", "20/03", 1387, 128): (1, "ground", GROUND),
}

# One fault of the store each; the observer must go red on every one. queue_shifted joins a queue element to the
# record of its neighbour: it needs two queue elements in one pass, which the boss scene holds (two pickups' sprites,
# and the boss's lines between them). queue_record_shifted is the shift one element can show: the allocator's record
# lands one queue place late, and the drawn element finds none.
PLANT_AT = "    unsigned why = PC_ELEMENT_NO_RECORD;\n"
PLANTS = {
    "shadows_swapped": (PLANT_AT, """    static Pending planted;
    if (shadow && q && shadows[index ^ 1].epoch == epoch && !shadows[index ^ 1].why &&
        shadows[index ^ 1].owner != q->owner) {
        planted = shadows[index ^ 1];
        memcpy(planted.stamp, p, sizeof planted.stamp);
        q = &planted;
    }
""" + PLANT_AT),
    "queue_shifted": (PLANT_AT, """    static Pending planted;
    if (!shadow && index + 1 < QUEUE && queue[index + 1].epoch == epoch) {
        planted = queue[index + 1];
        planted.prim = rec;
        q = &planted;
    }
""" + PLANT_AT),
    "queue_record_shifted": ("    Pending *p = pend(queue, QUEUE, index, stepping, true);\n",
                             "    Pending *p = pend(queue, QUEUE, index + 1, stepping, true);\n"),
    "slot_rejoined": ("""    if (free_slot) {
        *free_slot = live ? (Slot){record, (const unsigned char *)record + offset, ++serial, false} : (Slot){0};
    }
""", """    if (free_slot && live) {
        uint64_t kept = free_slot->owner == record ? free_slot->generation : 0;
        *free_slot = (Slot){record, (const unsigned char *)record + offset, kept ? kept : ++serial, false};
    }
"""),
    # The fault of the first review itself: an element is told from its owner's others by how many the owner queued
    # before it in the pass. When an owner's first element goes, every later one takes its neighbour's key.
    "count_identity": ("""    if (needs_place && !place) {
        p->why = PC_ELEMENT_NO_IDENTITY;
        return p;
    }
    p->part = part;
""", """    (void)part;
    p->where = 0;
    p->part = 0;
    for (unsigned i = 0; i < index; ++i)
        if (list[i].epoch == epoch && list[i].owner == owner && list[i].generation == p->generation) p->part++;
    return p;
"""),
    # A place that queued one number twice is forgotten: the one left alone a pass later gets a key.
    "many_forgotten": ("""            many[place] = true;
            many_count++;
""", """            many_count += 0;
"""),
    # A record with two shadows in a pass is forgotten.
    "record_twice_forgotten": ("    p->twice = slot->twice;\n", ""),
    # An owner freed between its queued shadow and the drawer is refused (the store of 67c2922074: the Kattelox
    # observer went red on it at pass 3323, five records of kind 1f freed in the pass they queued their shadows).
    "ended_owner_refused": ("    if (!why && (q->where ? many[q->where] : q->twice)) why = PC_ELEMENT_AMBIGUOUS;\n",
                            "    if (!why && (q->where ? many[q->where] : q->twice || !owned(q->owner))) why = PC_ELEMENT_AMBIGUOUS;\n"),
    # A declaration made while a queue is full waits for the next call of another place.
    "declaration_waits": ("    if (sprites >= QUEUE || shades >= SHADOWS) return;\n", ""),
    # A model drawn twice in a pass is numbered again.
    "twice_numbered": ("            if (key->site >= PC_KEY_BILLBOARD) {\n", "            if (key->site >= PC_KEY_SITES) {\n"),
    # A kind without a real-game run carries keys.
    "kind_on": ('    [PC_KEY_LINE] = {false, "the real game\'s lines come from places that declare no part: no pair of a line has '
                'been seen"},\n',
                "    [PC_KEY_LINE] = {true, NULL},\n"),
}


def plant(source, name):
    anchor, fault = PLANTS[name]
    if source.count(anchor) != 1:
        raise ValueError(("plant anchor", name, source.count(anchor)))
    return source.replace(anchor, fault)


def observe(instrument):
    """Add the observer's calls to the game C (after the key hooks' lines)."""
    main = Path("src/main")
    path = main/"game_states.c"
    source = path.read_text()
    first = source.index("void Actor_step_pool_20(void) {")
    last = source.index("void Stack_switch_scratchpad(void) {")
    walks, count = STEP.subn(r"\1audit_step(\3);\n\1\2\n\1audit_step(0);", source[first:last])
    if count != 9:
        raise ValueError(("pool walk calls", count))
    path.write_text(DECL + source[:first] + walks + source[last:])
    drop = Path(DROP_FILE)
    source = drop.read_text()
    if source.count(DROP[0]) != 1:
        raise ValueError(("the body shadow's two lines", source.count(DROP[0])))
    drop.write_text(source.replace(*DROP))
    for name, calls in PARTS.items():
        instrument(Path(name), [(call, f'audit_part("{label}", {part});', 1) for call, label, part in calls])
    instrument(main/"model_tables.c", [
        ("return PS1_P(u32, prim);", "audit_prim(PS1_P(u32, prim));", 1),
        ("return PS1_P(u32, primitive_address);", "audit_prim(PS1_P(u32, primitive_address));", 1),
        ("if ((rec[7] >> 5) == 1) {", "audit_element(8, i, rec);", 2),
        ("PS1_SET_HALF_PAIR_WORD(corners[0].vx, corners[0].vy, PS1_P(EffectSquare, Effect_sprite_queue[i])->xy);",
         "audit_element(10, i, (const unsigned char *)PS1_P(EffectSquare, Effect_sprite_queue[i]));", 1)])
    instrument(main/"shadow.c", [
        ("Shadow_queue_count = count + 1;", "audit_shadow(slot, actor, actor + 0x14, 4);", 1),
        ("PS1_RAM_REF(s32, Shadow_queue_count) = PS1_RAM_REF(s32, Shadow_queue_count) + 1;",
         "audit_shadow(n, actor, actor + 0x14, 4);", 1),
        ("Shadow_queue_count = Shadow_queue_count + 1;", "audit_shadow(slot, 0, pos, 4);", 1),
        ("packed = Shadow_queue[slot].angle_spread;",
         "audit_element(11, slot, (const unsigned char *)&Shadow_queue[slot]);", 1)])
    stage = []
    for number, name in ((4, "colour_attributes"), (5, "indexed_colours"), (6, "sequential_colours")):
        stage += [(f"Mesh_draw_{name}(*(u32 *)SPAD(0xE8) + rec->pos.pad * 0x14,",
                   f"audit_model(7, (const unsigned char *)rec, {number}, (u16)rec->pos.pad, rec->lists, "
                   "(const unsigned char *)&rec->pos, 0);", 1),
                  (f"Mesh_draw_{name}(*(u32 *)SPAD(0xE8), rec->w30",
                   f"audit_model(7, (const unsigned char *)rec, {number}, 0, rec->lists, "
                   "(const unsigned char *)&rec->pos, 0);", 1)]
    instrument(main/"world_draw.c", [
        ("prim_addr = PS1_GET_SCRATCH_WORD(0x70);",
         "audit_model(6, rec, 0, 0, PS1_GET_BYTE_QUAD_WORD(rec[0], rec[1], rec[2], rec[3]), rec + 8, view);", 1),
        *stage])


def move(site, values):
    """Largest axis step of the element's world points between two passes."""
    if len(values) != 12:
        raise ValueError(values)
    old, new, old_data, new_data = (values[i:i+3] for i in range(0, 12, 3))
    step = max(abs(a-b) for a, b in zip(old, new))
    if site == "line":
        step = max(step, *(abs(a-b) for a, b in zip(old_data, new_data)))
    return step


def fits(site, cause, limit, values):
    """Does a listed move's class describe these pair values?"""
    dx, dy, dz = (abs(a-b) for a, b in zip(values[0:3], values[3:6]))
    if cause == "ground":
        return site == "shadow" and dy > limit and max(dx, dz) <= limit
    if cause == "placed":
        return max(dx, dz) > limit
    return cause == "unknown"


def require(output, route, measure=None):
    """Judge one audit run. Returns the parsed figures; raises on any doubt."""
    if measure is None:
        measure = bool(os.environ.get("N9_MEASURE"))
    summaries, sites = [], {}
    moves = defaultdict(Counter)   # (site, kind) -> move -> count
    events = defaultdict(Counter)  # (site, kind) -> (pass, move) -> count
    pairs = Counter()
    raw = defaultdict(list)
    still = set()
    for line in output.decode().splitlines():
        if line.startswith("pair9 "):
            _, site, kind, index, tick, ordinal, *values = line.split()
            if site not in SITES:
                raise ValueError(("unknown site", line))
            step = move(site, list(map(int, values)))
            moves[site, kind][step] += 1
            events[site, kind][int(tick), step] += 1
            raw[site, kind, int(tick), step].append(list(map(int, values)))
            pairs[site] += 1
        elif line.startswith("still9 "):
            _, site, kind, count = line.split()
            if site not in SITES or (site, kind) in still:
                raise ValueError(("bad still line", line))
            still.add((site, kind))
            moves[site, kind][0] += int(count)
            pairs[site] += int(count)
        elif line.startswith("site9 "):
            _, site, *fields = line.split()
            if site in sites or site not in SITES:
                raise ValueError(("repeated or unknown site", line))
            row = dict(f.split("=") for f in fields)
            for reason in REASONS:
                store, seen = map(int, row[reason].split("/"))
                if store != seen:
                    raise ValueError(("store and observer disagree", site, reason, store, seen))
                row[reason] = store
            row = {k: int(v) for k, v in row.items()}
            if row["drawn"] != row["joined"] + row["new"] + sum(row[r] for r in REASONS):
                raise ValueError(("counts do not add up", line))
            sites[site] = row
        elif line.startswith("N9 frames="):
            summaries.append(line)
    if len(summaries) != 1 or not summaries[0].endswith(" failures=0"):
        if not measure or len(summaries) != 1:
            raise ValueError(("missing or failed N9 audit", route, summaries))
        # A measuring run is never a verdict (its caller exits red): show what a red audit counted.
        print("measure9", route, "AUDIT RED:", summaries[0])
    totals = {k: int(v) for k, v in (f.split("=") for f in summaries[0].split()[1:])}
    if set(sites) != set(SITES):
        raise ValueError(("missing site line", set(SITES) - set(sites)))
    for site in SITES:
        if pairs[site] != sites[site]["joined"]:
            raise ValueError(("missing pair evidence", site, pairs[site], sites[site]["joined"]))
    if sum(pairs.values()) != totals["pairs"]:
        raise ValueError(("pair total", sum(pairs.values()), totals["pairs"]))
    # A scene (tests/interp_keys_game.py, SCENES) has no table of limits: its figures are printed as a measuring run
    # prints them, and the verdict is the observer's (each pair the element it was, failures=0 above).
    limits = LIMITS.get(route, {})
    figures = measure or route not in LIMITS
    worst = {}
    for (site, kind), hist in sorted(moves.items()):
        largest = max(hist)
        worst[site, kind] = largest
        if figures:
            total = sum(hist.values())
            top = sorted(events[site, kind].items(), key=lambda e: -e[0][1])[:4]
            print("measure9", route, site, kind, "pairs", total, "moved", total - hist[0], "max", largest,
                  "top", [(tick, step, n) for (tick, step), n in top])
            print("hist9", route, site, kind, " ".join(f"{step}:{n}" for step, n in sorted(hist.items())))
            for (tick, step), n in sorted(events[site, kind].items(), key=lambda e: (-e[0][1], e[0][0]))[:24]:
                if step > 64:
                    print("big9", route, site, kind, tick, step, n, "values", *raw[site, kind, tick, step][0])
            continue
        if (site, kind) not in limits:
            raise ValueError(("unmeasured kind", route, site, kind, largest))
        limit = limits[site, kind]
        listed = 0
        for (tick, step), n in sorted(events[site, kind].items()):
            if step > limit:
                count, cause, text = REVIEWED.get((route, site, kind, tick, step), (0, "", ""))
                if not text:
                    raise ValueError(("move over the limit", route, site, kind, tick, step, limit))
                if count != n or not all(fits(site, cause, limit, values) for values in raw[site, kind, tick, step]):
                    raise ValueError(("listed move of another count or class", route, site, kind, tick, step, n,
                                      raw[site, kind, tick, step]))
                print("listed9", route, site, kind, tick, step, n, cause + ":", text)
                listed += n
        print("moves9", route, site, kind, "joined", sum(hist.values()), "max", largest, "limit", limit, "listed", listed)
    if not figures:
        missing = set(limits) - set(worst)
        unused = [k for k in REVIEWED if k[0] == route and events[k[1], k[2]][k[3], k[4]] == 0]
        if missing or unused:
            raise ValueError(("limit or listed move without its run evidence", route, sorted(missing), unused))
    for site in SITES:
        row = sites[site]
        print("elements9", route, site, "drawn", row["drawn"], "joined", row["joined"], "new", row["new"],
              "of them after a cut", row["cut"], *(f"{r} {row[r]}" for r in REASONS),
              "largest move", max((v for (s, _), v in worst.items() if s == site), default=0))
    for line in output.decode().splitlines():
        if line.startswith("name9 "):
            print(route, line)
    if totals["wrong_pairs"]:
        raise ValueError(("an element joined to another element's key", route, totals["wrong_pairs"]))
    print(summaries[0])
    return totals, sites, worst


def require_plant(name, returncode, stdout, stderr):
    """A planted wrong join must end the audit red, by the N9 observer. A plant listed in WRONG_PAIR must be seen as
    what it is: an element with the key its neighbour had a pass before."""
    lines = [l for l in stderr.decode().splitlines() if l.startswith("N9 mismatch ")]
    wrong = [l for l in stderr.decode().splitlines() if l.startswith("N9 wrong pair ")]
    summary = [l for l in stdout.decode().splitlines() if l.startswith("N9 frames=")]
    if returncode != 2 or not lines or len(summary) != 1 or summary[0].endswith(" failures=0"):
        raise ValueError(("planted fault not caught", name, returncode, lines[:1], summary))
    if name in WRONG_PAIR:
        totals = {k: int(v) for k, v in (f.split("=") for f in summary[0].split()[1:])}
        if not wrong or totals["wrong_pairs"] <= 0:
            raise ValueError(("planted fault caught, but no wrong pair seen", name, lines[:1], summary))
        print("plant9", name, "wrong pair:", wrong[0], "| wrong_pairs", totals["wrong_pairs"])
    print("plant9", name, "red:", lines[0], "|", summary[0].split()[-1])


def require_green(device, returncode, stdout, route):
    """A device of GREEN: the unplanted store in the dropped scene. The observer must stay green (no mismatch, no wrong
    pair) and must have counted the scene the device is there to make. Returns the run's totals."""
    where, field = GREEN[device]
    if where != route or returncode:
        raise ValueError(("the dropped scene's run failed", device, route, returncode))
    totals = require(stdout, f"{route}/{device}", measure=False)[0]
    if totals[field] <= 0 or totals["named_keyed"] <= 0:
        raise ValueError(("the dropped scene is not there", device, field, totals[field], totals["named_keyed"]))
    print("green9", device, "on", route, field, totals[field], "named_keyed", totals["named_keyed"],
          "wrong_pairs", totals["wrong_pairs"], "failures", totals["failures"])
    return totals


# The route each plant runs on and the figure that shows its scene is there: the fight has no queued sprite, the
# Kattelox replay has (the first ones before pass 1600). count_identity needs an owner whose first named element goes
# while a later one stays (first_gone): the shadows of the st05 landing actor, with the body shadow dropped (DROP), so
# its figure is read from the first_dropped run of the route, every other plant's from the route's unplanted run.
PLANT_SCENES = {"shadows_swapped": ("death", "shadow_pairs"), "slot_rejoined": ("death", "retakes"),
                "queue_record_shifted": ("kattelox", "queue_keyed"), "count_identity": ("landing", "first_gone"),
                "queue_shifted": ("boss", "queue_pairs")}
WRONG_PAIR = ("count_identity",)
# A plant that runs against the synthetic test only, and the figure that says a route holds its scene (None: the scene
# is a kind's switch or a full queue, which no figure counts).
SYNTHETIC_ONLY = {"many_forgotten": "many", "record_twice_forgotten": None, "declaration_waits": None,
                  "twice_numbered": None, "kind_on": None, "ended_owner_refused": None}


def require_scenes(route, totals, dropped=None):
    """The plants need their scenes in the unplanted run of the same route (a plant of DROPS: in the route's
    first_dropped run, whose totals are `dropped`)."""
    fields = [(plant, field) for plant, (where, field) in PLANT_SCENES.items() if where == route]
    if any(GREEN[d][0] == route for d in GREEN) != any(plant in DROPS for plant, _ in fields):
        raise ValueError(("a dropped scene without its plant, or a plant of DROPS without its dropped scene", route))
    if PLANT_SCENES.keys() | SYNTHETIC_ONLY.keys() != PLANTS.keys() or PLANT_SCENES.keys() & SYNTHETIC_ONLY.keys():
        raise ValueError(("plants without a route", route))
    if route in LIMITS and not fields:
        raise ValueError(("a route of the verdict run without a plant", route))
    for name, field in SYNTHETIC_ONLY.items():
        # The day a route holds the scene, the plant belongs in the game run: red until it is moved there.
        if field and totals[field] > 0:
            raise ValueError(("a synthetic-only plant has its scene on this route", name, route, field, totals[field]))
    for plant, field in fields:
        figures = totals
        if plant in DROPS:
            if dropped is None:
                raise ValueError(("no first_dropped run for a plant of the dropped scene", route, plant))
            figures = dropped
        if figures[field] <= 0:
            raise ValueError(("route has no scene for a planted fault", route, field))
