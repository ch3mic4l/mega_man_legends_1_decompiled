"""N9 half of tests/interp_keys_game.py: the observer's instrumentation, the
planted faults and the judgement of an audit run's output.

Run only through tests/interp_keys_game.py in a disposable MJS game checkout.
"""
from collections import Counter, defaultdict
from pathlib import Path
import os
import re

SITES = ("billboard", "stage", "sprite", "line", "square", "shadow")
REASONS = ("no_step_owner", "no_record", "unknown_owner", "full")
DECL = """void audit_step(const void *);
void audit_prim(const void *);
void audit_shadow(unsigned, const unsigned char *, const unsigned char *, unsigned);
void audit_element(unsigned, unsigned, const unsigned char *);
void audit_model(unsigned, const unsigned char *, unsigned, unsigned, unsigned, const unsigned char *, const int *);
"""
STEP = re.compile(r"^(\s*)(PS1_FN\(ObjCallR?, .*\)\((\w+)\);)$", re.M)

# Largest move of a joined element in one pass, in world units (the largest
# axis of the centre; for a line also of its second end), per route, site and
# owner kind: the measured maximum of the reference run, frozen. A longer
# move is red unless REVIEWED lists it with its cause. A kind the run shows
# and this table lacks is red, and so is a listed kind the run lacks.
LIMITS = {
    "kattelox": {},
    "death": {},
}
# (route, site, kind, pass, move) -> cause
REVIEWED = {}

# One wrong join each; the observer must go red on every one.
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
    "slot_rejoined": ("""    if (free_slot) {
        *free_slot = live ? (Slot){record, (const unsigned char *)record + offset, ++serial} : (Slot){0};
    }
""", """    if (free_slot && live) {
        uint64_t kept = free_slot->owner == record ? free_slot->generation : 0;
        *free_slot = (Slot){record, (const unsigned char *)record + offset, kept ? kept : ++serial};
    }
"""),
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


def require(output, route, measure=None):
    """Judge one audit run. Returns the parsed figures; raises on any doubt."""
    if measure is None:
        measure = bool(os.environ.get("N9_MEASURE"))
    summaries, sites = [], {}
    moves = defaultdict(Counter)   # (site, kind) -> move -> count
    events = defaultdict(Counter)  # (site, kind) -> (pass, move) -> count
    pairs = Counter()
    raw = {}
    still = set()
    for line in output.decode().splitlines():
        if line.startswith("pair9 "):
            _, site, kind, index, tick, ordinal, *values = line.split()
            if site not in SITES:
                raise ValueError(("unknown site", line))
            step = move(site, list(map(int, values)))
            moves[site, kind][step] += 1
            events[site, kind][int(tick), step] += 1
            raw.setdefault((site, kind, int(tick), step), " ".join(values))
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
    limits = LIMITS[route]
    worst = {}
    for (site, kind), hist in sorted(moves.items()):
        largest = max(hist)
        worst[site, kind] = largest
        if measure:
            total = sum(hist.values())
            top = sorted(events[site, kind].items(), key=lambda e: -e[0][1])[:4]
            print("measure9", route, site, kind, "pairs", total, "moved", total - hist[0], "max", largest,
                  "top", [(tick, step, n) for (tick, step), n in top])
            print("hist9", route, site, kind, " ".join(f"{step}:{n}" for step, n in sorted(hist.items())))
            for (tick, step), n in sorted(events[site, kind].items(), key=lambda e: (-e[0][1], e[0][0]))[:24]:
                if step > 64:
                    print("big9", route, site, kind, tick, step, n, "values", raw[site, kind, tick, step])
            continue
        if (site, kind) not in limits:
            raise ValueError(("unmeasured kind", route, site, kind, largest))
        limit = limits[site, kind]
        listed = 0
        for (tick, step), n in sorted(events[site, kind].items()):
            if step > limit:
                cause = REVIEWED.get((route, site, kind, tick, step))
                if not cause:
                    raise ValueError(("move over the limit", route, site, kind, tick, step, limit))
                print("listed9", route, site, kind, tick, step, n, cause)
                listed += n
        print("moves9", route, site, kind, "joined", sum(hist.values()), "max", largest, "limit", limit, "listed", listed)
    if not measure:
        missing = set(limits) - set(worst)
        unused = [k for k in REVIEWED if k[0] == route and events[k[1], k[2]][k[3], k[4]] == 0]
        if missing or unused:
            raise ValueError(("limit or listed move without its run evidence", route, sorted(missing), unused))
    for site in SITES:
        row = sites[site]
        print("elements9", route, site, "drawn", row["drawn"], "joined", row["joined"], "new", row["new"],
              "of them after a cut", row["cut"], *(f"{r} {row[r]}" for r in REASONS),
              "largest move", max((v for (s, _), v in worst.items() if s == site), default=0))
    print(summaries[0])
    return totals, sites, worst


def require_plant(name, returncode, stdout, stderr):
    """A planted wrong join must end the audit red, by the N9 observer."""
    lines = [l for l in stderr.decode().splitlines() if l.startswith("N9 mismatch ")]
    summary = [l for l in stdout.decode().splitlines() if l.startswith("N9 frames=")]
    if returncode != 2 or not lines or len(summary) != 1 or summary[0].endswith(" failures=0"):
        raise ValueError(("planted fault not caught", name, returncode, lines[:1], summary))
    print("plant9", name, "red:", lines[0], "|", summary[0].split()[-1])


# The route each plant runs on and the figure of that route's unplanted run that shows its scene is there: the fight
# has no queued sprite, the Kattelox replay has (the first ones before pass 1600).
PLANT_SCENES = {"shadows_swapped": ("death", "shadow_pairs"), "slot_rejoined": ("death", "retakes"),
                "queue_shifted": ("kattelox", "queue_pairs")}


def require_scenes(route, totals):
    """The plants need their scenes in the unplanted run of the same route."""
    fields = [field for plant, (where, field) in PLANT_SCENES.items() if where == route]
    if PLANT_SCENES.keys() != PLANTS.keys() or not fields:
        raise ValueError(("plants without a route, or a route without a plant", route))
    for field in fields:
        if totals[field] <= 0:
            raise ValueError(("route has no scene for a planted fault", route, field))
