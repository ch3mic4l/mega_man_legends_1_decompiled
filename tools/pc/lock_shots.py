"""Does a locked-on buster shot HIT, in the real game? Run in a disposable MJS --game-data checkout after building pc_game.

    lock_shots.py CASE...           plays the cases and judges every shot; `all` is every case
    lock_shots.py --survey CASE...  the same runs and their table, no pitch judged; a run without a lock or a locked shot says PROVES NOTHING and is an error
    lock_shots.py [--survey] --areas STAGE...   every area of these stages (3), or the one place (0/4), the disc names a spawn point of: controller, mouse, both once more with looks up and down between the holds, the controller with a direction held through every hold, and the original with and without that, each from a card of its own.
                                    STAGE:N and STAGE/PLACE:N set the card to chapter N: Cardon Forest (3) and South Cardon (12) give him no weapon before chapter 1
    lock_shots.py [--survey] --raids [NAME...]  the raids in Downtown and at City Hall and the battle in South Cardon: the recording up to it, then the same
    --seed N, first of all: another random walk than the usual one (1) for --areas and --raids
    lock_shots.py --fault           breaks the checkout's program, the probe and the input in turn (FAULTS): passes when each turns `first` red, and when the
                                    probe itself changes no pass of the game

The game's own collision tests say what a shot met (tests/pc_hits_live.c); nothing here is asked of aim.c. A shot counts when it left with the lock on: the
aim stance's step followed a target in the pass it was fired in. What became of it:
    HIT     the game's tests ended it at the target's own spheres or solid boxes
    other   at another object    map     at a wall, the floor or the ceiling    range   it flew its whole way
A shot that did not hit is looked at once more, from its first place along its first direction:
    aimed   that line goes through the target as it stood: something was in the way, the target moved on, or it was too far
    turning it does not, and the lock was still bringing him round: his heading or pitch changed in the last pass, or the pitch stood still for the one pass
            in which the original's step turns back (the target went from above his aim to below it, or the other way)
    asked   it does not, but its pitch is the one the original's own step ends at for this target: from his place to the target's, 0x1C0 at most. The
            target stands too high or low for that, or its spheres are far from its place. His heading must be right as well: within the target's
            width, or the bearing from his place to the target's; else it is `turning` or WRONG like any other
    WRONG   it does not, and he had come to rest: with the pitch (off up or down) or the heading at fault. A pitch is WRONG in the turn too when the lock
            set out from the player's own pitch and the shot goes further past the target than a level one would: the original's lock sets out level.
            Only in the original (a case named *original*) it may set out from the pitch the player steered to in the same hold, with up or down and
            no target there yet: its own directions do that. Nor does the original level the pitch its lock left when a target is gone: the next
            lock of the same hold sets out from there
A shot fired with the lock button held (R2, with or without L2) and a target there, but no lock, is a `nolock` shot: `level` when the player's own pitch
is 0, WRONG when that pitch is another one and does not go through the target. With the mouse (a case named *-mouse*) the crosshair shows that pitch: a
shot along the crosshair's pitch is `crosshair`, any other still WRONG; with a controller nothing shows it. With no target there it is nothing the lock could aim (`alone`, only counted).
A case named *_alone has no target: each shot with the button held must leave level, and one with a target or a lock in it proves nothing.
A run fails without a lock, without a shot in the lock, with a shot the game's tests cannot explain, or with a WRONG pitch or heading, locked or not.
The second line of a table counts the locked shots' hits by where the target was (near: under 800; higher, lower: 200 or more) and by him, standing or moving."""
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import math
import os
from pathlib import Path
import random
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools/pc")]
import crosshair_join as join  # noqa: E402
import lock_aim  # noqa: E402
import original  # noqa: E402

WRAPS = (*lock_aim.WRAPS, "Contact_probe_and_damage", "Contact_run_queue", "Nearobj_collide_pairs")
AIM, PROBE = "src/pc/features/aim/aim.c", "tests/pc_hits_live.c"
SIZES = {"O": 3, "E": 3, "J": 9, "Q": 9, "B": 4, "U": 1, "N": 12}
UNIT = 4096 / math.tau
SPEED = 256             # a shot's velocity in the log is in 1/256 of the unit of its place
STEEPEST = 0x1C0        # Actor_action_aim_target's bound of a locked pitch (src/main/actor_actions.c), and the least it adds to its step in a pass
LEAST = 4
TILT = 0x0050           # up or down in the record's held word (R2 is 0x0200 there, src/pc/runtime/pad.h): what steers the pitch of the original's stance without a target
REST = 8        # his heading and pitch moved no more than this in the last pass: the lock has brought him round


def read(text):
    """lock_aim's log with the rows of tests/pc_hits_live.c in it."""
    lock_aim.SIZES.update(SIZES)
    return lock_aim.read(text)


def off(place, way, balls, radius):
    """How far the line from `place` along `way` misses the nearest of the balls (0: through it), and by which angles, down and to the side."""
    long = math.hypot(*way)
    best = None
    for *a, ra, bx, by, bz, rb in balls:
        for k in range(9):              # a joined pair is walked in eighths, as the game does
            ball = [(p * (8 - k) + q * k) / 8 - s for p, q, s in zip(a, (bx, by, bz), place)]
            size = (ra * (8 - k) + rb * k) / 8 + radius
            t = max(0, sum(p * w for p, w in zip(ball, way)) / long)
            gap = max(0, math.dist(ball, [t * w / long for w in way]) - size)
            if best is None or gap < best[0]:
                down = math.atan2(way[1], math.hypot(way[0], way[2])) - math.atan2(ball[1], math.hypot(ball[0], ball[2]))
                side = (math.atan2(way[0], way[2]) - math.atan2(ball[0], ball[2]) + math.pi) % math.tau - math.pi
                room = math.asin(min(1, size / max(1, math.hypot(*ball))))
                best = gap, round(down * UNIT), round(side * UNIT), round(room * UNIT), round(math.hypot(*ball))
    return best


def beside(at, way, balls):
    """How far a shot at `at` passes the nearest of the balls within the step before and the step after: by the contact list, not by the game's test."""
    gaps, way = [], [w / SPEED for w in way]
    for *a, ra, bx, by, bz, rb in balls:
        for k in range(9):
            ball = [(p * (8 - k) + q * k) / 8 - s for p, q, s in zip(a, (bx, by, bz), at)]
            t = max(-1, min(1, sum(p * w for p, w in zip(ball, way)) / max(1, sum(w * w for w in way))))
            gaps.append(math.dist(ball, [t * w for w in way]) - (ra * (8 - k) + rb * k) / 8)
    return min(gaps, default=math.inf)


def shots(log, mouse=False, old=False):
    """Every buster shot from its launch to its end, with the target the aim stance followed when it left."""
    live, out, seen, balls, fired = {}, [], {}, {}, []
    target = follow = was_target = None       # was_target: the one the game had picked before this pass
    lock, before, ends, now_marks = False, None, {}, {}
    stance = brought = 0        # the pitch the stance's last step left (0: no step in the last pass, its entry clears it); what a lock set out from
    steered = False             # OLD, the original: he steered that pitch with up or down since the stance began
    kept = None                 # OLD: the pitch the hold's last lock left, as long as nothing has moved it since
    swing = 0                   # what the lock's step added to his pitch in the last pass
    stepped = was = False       # the stance took a step in this pass; the last pass's step was a lock's
    for kind, v in log:
        if kind == "A":
            lock, follow = v[0] == 1, target if v[0] == 1 else None
            if lock and not was:
                brought = 0 if old and (steered or stance == kept) else stance
            kept = v[1] if lock or v[1] == kept else None
            stance, stepped = v[1], True
        elif kind == "N":
            target = dict(zip(("at", "id", "kind", "area", "x", "y", "z", "balls", "sx", "sy", "sz", "r"), v)) if v[0] else None
        elif kind == "E":
            ends[v[0]] = v[1:]
        elif kind in "OB":
            now_marks.setdefault(v[0], []).append((kind, *v[1:]))
        elif kind == "U":
            now_marks.setdefault(v[0], []).append(("U", -1, -1))
        elif kind == "J":
            seen[v[0]] = v[1:]
        elif kind == "Q":
            balls.setdefault(v[0], []).append(v[1:])
        elif kind == "P":
            for slot, ident in [(s, m[1]) for s, ms in now_marks.items() for m in ms if m[0] == "B"]:
                if slot not in seen:
                    raise ValueError(f"pass {v['n']}: a shot in slot {slot} met something and is not in the log")
                count, radius, *at = seen[slot]
                if beside(at[:3], at[3:], balls.get(ident, [])) > radius:
                    raise ValueError(f"pass {v['n']}: the shot in slot {slot} is said to have met {ident:#x}, and no sphere of that is near it")
            for slot in list(live):
                f = live[slot]
                gone = slot not in seen or seen[slot][0] == 0
                if slot in ends or gone:
                    # its first contact: a sphere of the pass before, else the first solid object of this one; what it would have met after that is no hit
                    met = f.pop("mark") or [m for m in now_marks.get(slot, []) if m[0] == "O"][:1]
                    r, solid = ends.get(slot, (0, 0))
                    f.update(end=v["n"], met=met, r=r, solid=solid, full=slot not in ends)
                    del live[slot]
            for slot, (count, radius, *at) in seen.items():
                if slot not in live:
                    if count != 0:
                        raise ValueError(f"pass {v['n']}: a shot in slot {slot} without its launch")
                    f = live[slot] = {"n": v["n"], "slot": slot, "lock": lock, "target": follow or (was_target if v["held"] & lock_aim.R2 else None), "brought": brought if lock else 0, "radius": radius, "place": at[:3], "way": at[3:], "path": [], "mark": [],
                                      "stage": v["stage"], "act": v["act"], "run": v["held"], "me": (v["x"], v["y"], v["z"]), "g108": v["g108"], "cross": v["cpitch"] if mouse else None,
                                      "rest": before is not None and lock and before[2] and abs((v["yaw"] - before[0] + 0x800) % 0x1000 - 0x800) <= REST and abs(v["g108"] - before[1]) <= REST,
                                      "step": v["g108"] - before[1] if before is not None and lock and before[2] else 0,
                                      "swing": swing if lock else 0,
                                      "moving": before is not None and (v["x"], v["y"], v["z"]) != before[3], "balls": []}
                    f["balls"] = balls.get(f["target"]["id"], []) if f["target"] else []
                    out.append(f)
                live[slot]["path"].append(at[:3])
                live[slot]["mark"] = [m for m in now_marks.get(slot, []) if m[0] != "O"]
            swing = v["g108"] - before[1] if before is not None and lock and before[2] else 0
            before, was, was_target = (v["yaw"], v["g108"], lock, (v["x"], v["y"], v["z"])), lock, target
            steered = stepped and (steered or not lock and bool(v["held"] & TILT))
            stance, kept = (stance, kept) if stepped else (0, None)
            lock, stepped, follow, seen, balls, ends, now_marks = False, False, None, {}, {}, {}, {}
    for f in live.values():
        f["cut"] = True         # still in the air when the run ended
    return [f for f in out if not f.get("cut")]


def verdict(f):
    """(what became of it, how it was aimed) of one shot that left with the lock on, or with its button held and a target there."""
    ident = f["target"]["id"]
    if any(m[0] == "U" for m in f["met"]):
        raise ValueError(f"pass {f['n']}: the shot in slot {f['slot']} met something no object explains")
    if any(m[1] == ident for m in f["met"]):
        return "HIT", ""
    if f["full"]:
        what = "range"
    elif f["met"]:
        what = "other " + ",".join(sorted({f"{m[1]:#x}/{m[2]:#x}" for m in f["met"]}))
    elif f["r"] == 0x7FFF or f["solid"]:
        raise ValueError(f"pass {f['n']}: the game ended the shot in slot {f['slot']} at an object the log does not name")
    else:
        what = "map"
    if not f["balls"]:
        return what, "gone"     # the target has no sphere any more in the pass the shot left
    gap, down, side, room, _ = off(f["place"], f["way"], f["balls"], f["radius"])
    if gap == 0:
        return what, "aimed"
    pitch = round(math.atan2(f["way"][1], math.hypot(f["way"][0], f["way"][2])) * UNIT)
    if not f["lock"]:
        if pitch == 0 or abs(down) <= room:
            return what, "turning" if pitch else "level"
        return what, "crosshair" if f["cross"] is not None and abs(pitch - f["cross"]) <= REST else "WRONG pitch"
    t = f["target"]
    ask = round(math.atan2(t["y"] - f["me"][1], math.hypot(t["x"] - f["me"][0], t["z"] - f["me"][2])) * UNIT)
    ask = max(-STEEPEST, min(STEEPEST, ask))
    high = abs(pitch - ask) <= REST
    bearing = math.atan2(f["me"][0] - t["x"], f["me"][2] - t["z"]) - math.atan2(-f["way"][0], -f["way"][2])
    if high and (abs(side) <= room or abs((bearing + math.pi) % math.tau - math.pi) * UNIT <= REST):
        return what, "asked"
    down = 0 if high else down      # with the pitch as the original has it only the heading is left to be at fault
    if f["brought"] and abs(down) > max(room, abs(down - pitch)):
        return what, "WRONG pitch"
    if not f["rest"] or abs(down) > room and (f["step"] if ask > pitch else -f["step"]) >= LEAST:
        return what, "turning"
    if abs(down) > room and f["step"] == 0 and (-f["swing"] if ask > pitch else f["swing"]) > 0:
        return what, "turning"      # Actor_action_aim_target clears its step (+0x10E) before it turns back: one pass without any
    return what, "WRONG pitch" if abs(down) > room else "WRONG heading"


def table(name, log, every=True):
    """Prints each locked shot; returns the count of each verdict."""
    fired = shots(log, "-mouse" in name, "original" in name)
    locked = [f for f in fired if f["lock"]]
    held = [f for f in fired if f["lock"] or f["target"]]
    passes = sum(kind == "A" and v[0] == 1 for kind, v in log)
    count, rows = Counter(), []
    for f in held:
        what, how = verdict(f)
        t = f["target"]
        what = what if f["lock"] else "nolock " + what
        count[" ".join(what.split()[:1 if f["lock"] else 2]) + (" " + how if how else "")] += 1
        flat = math.hypot(f["way"][0], f["way"][2])
        pitch = round(math.atan2(f["way"][1], flat) * UNIT)
        yaw = round(math.atan2(-f["way"][0], -f["way"][2]) * UNIT) % 4096
        aim = off(f["place"], f["way"], f["balls"], f["radius"]) if f["balls"] else None
        rows.append((t["id"], t["kind"], f"  {name} pass {f['n']} st{f['stage']:02x}/{t['area']} target {t['id']:#x} kind {t['kind']:#x} at {t['x']},{t['y']},{t['z']} sphere {t['sx']},{t['sy']},{t['sz']} r{t['r']} "
                     f"he {f['me'][0]},{f['me'][1]},{f['me'][2]} | left {tuple(f['place'])} pitch {pitch} (+108 {f['g108']}) heading {yaw}"
                     + (f" off {aim[0]:.0f} ({aim[1]:+d} down, {aim[2]:+d} side, room {aim[3]}) {aim[4]} away" if aim else "")
                     + f" | {len(f['path'])} steps to {tuple(f['path'][-1])}: {what} {how} {[m[:4] for m in f['met']]}"))
    if every:
        for *_, row in rows:
            print(row)
    where = {}
    for f in locked:
        t = f["target"]
        far, up = math.dist(f["me"], (t["x"], t["y"], t["z"])) >= 800, f["me"][1] - t["y"]
        for key in ("far" if far else "near", "higher" if up >= 200 else "lower" if up <= -200 else "same height", "moving" if f["moving"] else "standing"):
            where.setdefault(key, []).append(verdict(f)[0] == "HIT")
    kinds = Counter((f["stage"], f["target"]["area"], f["target"]["kind"]) for f in locked)
    print(f"{name}: {passes} passes locked, {len(fired)} shots, {len(locked)} in the lock: " + (", ".join(f"{k} {n}" for k, n in sorted(count.items())) or "none")
          + f" | alone {sum(not f['target'] and bool(f['run'] & lock_aim.R2) for f in fired)}"
          + " | targets " + ", ".join(f"st{s:02x}/{a} {k:#x}: {n}" for (s, a, k), n in sorted(kinds.items())))
    print(f"{name} hits: " + (", ".join(f"{k} {sum(v)}/{len(v)}" for k, v in sorted(where.items())) or "none"))
    return passes, locked, count


def judge_alone(name, log):
    """No target anywhere near, the look moved with L2 down before R2 came: each shot of the hold leaves level, as the original's do."""
    fired = [f for f in shots(log) if f["run"] & lock_aim.R2]
    pitches = [round(math.atan2(f["way"][1], math.hypot(f["way"][0], f["way"][2])) * UNIT) for f in fired]
    print(f"{name}: {len(fired)} shots with R2 held, pitches {dict(Counter(pitches))}")
    if any(f["lock"] or f["target"] for f in fired) or any(kind == "A" and v[0] == 1 for kind, v in log):
        raise ValueError(f"{name}: a target was there")
    if len(fired) < 5:
        raise ValueError(f"{name}: only {len(fired)} shots with R2 held")
    if any(pitches):
        raise ValueError(f"{name}: {sum(map(bool, pitches))} of {len(fired)} shots without a target left with a pitch that is not level")


def judge(name, passes, locked, count):
    wrong = sum(n for k, n in count.items() if "WRONG" in k)
    if wrong:
        raise ValueError(f"{name}: {wrong} of {count.total()} shots with the lock button held left with a pitch or heading that does not go through the target")
    if not passes:
        raise ValueError(f"{name}: the lock never followed a target")
    if not locked:
        raise ValueError(f"{name}: no shot left with the lock on")
    if not count["HIT"]:
        raise ValueError(f"{name}: none of {len(locked)} locked shots hit the target")


# --- the cases: name -> (script, arguments); 2.0 with a player's defaults, or the original ---
NEW = "*pad title~Return .30 Return ?game free~Z .10 text~Up .10 play~Right,Z .10 +Up .30 - .20 "
LOCK, OLD_LOCK = "+2+1", "+2"


def meet(lock, look=""):
    """The first enemy of a New Game: a hold standing, one after a run, one pressed while he runs and shoots, and short ones; before all of them the look."""
    s = NEW + look + "?lock "
    for _ in range(3):
        s += f"*life:0 {lock} .30 {lock}+A .60 - .10 +Up .12 {lock} .20 {lock}+A .40 - .6 +Up+A .10 {lock}+A .40 - .10 {lock}+A .16 - .20 "
    return s


def l2_first(alone):
    """L2 down, then a look, then R2 with it: the press that comes second must level his aim too. Alone: at the start of the ruin, before he walks on."""
    s = NEW.replace("+Up .30 - .20 ", "?nolock ") if alone else NEW + "?lock "
    for y in (32767, -32768, 32767):
        s += f"*life:0 +1 .10 *stick:0,{y} .12 *stick:0,0 .4 {LOCK} .30 {LOCK}+A .60 - .20 " + ("" if alone else "+Up .12 - .4 ")
    return s


# the original's runs draw with the original renderer and name it and Fix flicker (off, as it was with it) themselves; a player's run names neither
PLAYER, ORIGINAL = [], original.options(renderer="original")
CASES = {
    "first": (meet(LOCK), PLAYER), "first_original": (meet(OLD_LOCK), ORIGINAL),
    "first_r2": (meet(OLD_LOCK), PLAYER),
    # he goes on running while he locks and fires
    "first_run": (meet("+Up" + LOCK), PLAYER), "first_run_original": (meet("+Up" + OLD_LOCK), ORIGINAL),
    # he looked about with the right stick first; the pitch he left it with stays, and with a controller nothing on the screen shows it
    **{f"first_{way}{name}": (meet(lock, f"*stick:0,{y} .12 *stick:0,0 "), PLAYER) for way, y in (("down", 32767), ("up", -32768)) for name, lock in (("", LOCK), ("_r2", OLD_LOCK))},
    "first_l2": (l2_first(False), PLAYER), "first_l2_alone": (l2_first(True), PLAYER)}


def roam(how, seed):
    """Walks about at random and holds the lock wherever he is: far and near, standing, running, after a jump. The same walk for every device.
    HOW_look: he also looks up or down between the holds, by a dice of its own: up and down alone turn no step of the walk.
    HOW_run: a direction is held through each hold and its shots, by a dice of its own."""
    rng, eyes = random.Random(seed), random.Random(-seed)
    how, _, more = how.partition("_")
    looks, legs = more == "look", random.Random(1000 + seed) if more == "run" else None
    lock, fire, off = {"pad": (LOCK, f"{LOCK}+A", ""), "mouse": ("*right:1 -", "*down", "*up *right:0 "), "original": (OLD_LOCK, f"{OLD_LOCK}+A", "")}[how]
    s = ""
    for _ in range(45):
        s += f"*life:0 +{rng.choice(('Up', 'Up', 'Up', 'Up+Left', 'Up+Right', 'Down', 'Left', 'Right'))} .{rng.randrange(6, 40)} "
        s += rng.choice(("", "- .8 ", "+Z .6 "))
        if looks:
            up = eyes.choice((-1, 1)) * eyes.randrange(100, 400)
            s += f"*look:0,{up} " if how == "mouse" else f"*stick:0,{32767 if up > 0 else -32768} .{eyes.randrange(1, 7)} *stick:0,0 "
        leg = "+" + legs.choice(("Up", "Up+Left", "Up+Right", "Down", "Left", "Right")) if legs else ""
        s += f"{leg}{lock} .{rng.randrange(1, 30)} {leg}{fire} .{rng.randrange(16, 40)} {off}- .{rng.randrange(6, 14)} "
    return s + "- .60"


SEED = 1
HOW = {"pad": PLAYER, "mouse": PLAYER, "pad_look": PLAYER, "mouse_look": PLAYER, "pad_run": PLAYER, "original": ORIGINAL, "original_run": ORIGINAL}


CHAPTER_FLAGS = ("0x2c", "0x52b")       # what seg_forest_chapter2_card sets beside its chapter (config/release_milestones.yaml): the attack is over, the license is his


# 6/15 is stage 6, area 5: in chapter 0 only a scene of the City Hall raid's end passes through it, and no door leads there. A new card in that chapter
# starts the scene without the raid before it (flag 0x641), so area 2 loads the file of its end and starts the raid: Table_lookup_entry finds no entry
# and stops the game, as on the PS1. From chapter 1 on he can stand there; nothing in it can be locked.
FROM_CHAPTER = {"6/15": "1"}


def at_chapter(card, chapter):
    """The same card in a later chapter of the story; a chapter from 2 on has the attack and the license behind it."""
    cards = ROOT / "build/pc/cards"
    late = cards / f"{card.removesuffix('.mcd')}-chapter{chapter}.mcd"
    late.unlink(missing_ok=True)
    flags = [x for f in CHAPTER_FLAGS for x in ("--set-flag", f)] if int(chapter) >= 2 else []
    done = subprocess.run([sys.executable, str(ROOT / "tools/pc/story_card.py"), str(cards / card), str(late), "--chapter", chapter, *flags], cwd=ROOT, capture_output=True, text=True)
    if done.returncode or not late.exists():
        raise ValueError(f"{late.name} not made: {done.stdout[-300:]} {done.stderr[-300:]}")
    return late.name


def areas(asked):
    """A case for every area and each of HOW: from a card saved there, through the title's Continue. ASKED: stages (3) and single places ("0/4"), with ":2" in chapter 2."""
    import crosshair_foes as foes
    out = {}
    named = {a: str(a).partition(":") for a in asked}
    if any(colon and not (chapter.isdecimal() and int(chapter)) for _, colon, chapter in named.values()):
        raise SystemExit("a chapter is a number from 1")
    hits = [(p, a) for p in foes.spawn_places() for a in sorted(asked, key=str) if named[a][0] in (p, p.split("/")[0])]
    places = list(dict.fromkeys(p for p, _ in hits))
    bare = asked - {a for _, a in hits}
    if bare:
        raise SystemExit(f"no spawn point of stage {sorted(bare, key=str)} on the disc")
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        cards = dict(zip(places, pool.map(foes.make_card, places)))
    for place, chapter in dict.fromkeys((p, named[a][2] or FROM_CHAPTER.get(p, "")) for p, a in hits):
        card = cards[place]
        if chapter:
            place, card = f"{place}:{chapter}", at_chapter(card, chapter)
        for how, args in HOW.items():
            start = "*pad title~Return .30 +Down .4 - .20 free~Z .10 play~Right,Z .10 "
            out[f"{place}-{how}".replace("/", "+")] = (start + roam(how, SEED), ["--card1", str(ROOT / "build/pc/cards" / card), "--card1-scratch", *args])
    return out


RAIDS = {"downtown": ("attack_robot1", 9180, "card-attack"), "cityhall": ("cityhall_raid", 8280, "card-attack-unforged-win"), "cardon": ("seg_cardon_battle_first", 19820, "seg_forest_chapter2_card")}


def raids(names=()):
    """The recorded play up to the fight, in scheme 1.0 as it was recorded; from there on 2.0's keys, or still the original's."""
    import scheme_game
    if set(names) - set(RAIDS):
        raise SystemExit(f"no such raid: {sorted(set(names) - set(RAIDS))}")
    wanted = {n: RAIDS[n] for n in names or RAIDS}
    folder, out = ROOT / "build/pc/lock-shots-cards", {}
    folder.mkdir(parents=True, exist_ok=True)
    cards = [card.resolve() for card in scheme_game.chain_cards(folder, *(card for *_, card in wanted.values()))]
    for (name, (route, cut, _)), card in zip(wanted.items(), cards):
        short = folder / f"{name}.press"
        lines = (ROOT / f"config/pc_play_{route}.press").read_text().splitlines(True)
        # with its cd: presses, which join.route leaves out: they are the Continue
        short.write_text("".join(x for x in lines if x.startswith("cd:") or x.startswith("pass:") and int(x[5:].split()[0]) < cut))
        for how in HOW:
            args = ["--press-file", str(short), "--card1", str(card), "--card1-scratch", *ORIGINAL]
            if not how.startswith("original"):
                args += lock_aim.KEEN       # run and shoot, as a player has it
            out[f"{name}-{how}"] = (f"*pad .{cut} {'' if how.startswith('original') else '*scheme:1 '}.4 " + roam(how, SEED), args)
    return out


def play(game, folder, name, case, **more):
    """One run; MORE: other variables of the probe. What the game printed stays in NAME.out."""
    from test_options_live import DISC, DUMMY
    script, args = case
    log, home = folder / f"{name}.log", folder / f"home-{name}"
    log.unlink(missing_ok=True)
    home.mkdir(parents=True, exist_ok=True)
    env = {**DUMMY, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"), "LIVE": script, "LIVE_LOG": str(log), **more}
    if "--press-file" in args:      # beside a window only the recorder takes a press file
        args = ["--jev-record", "--jev-log", str((folder / f"{name}.pad").relative_to(ROOT)), *args]
    command = [str(game), "--play", "--no-launcher", "--chd", str(DISC), *([] if "--card1" in args else ["--no-card1"]), "--no-audio", "--scale", "2", *args]
    if "controls.scheme=1.0" in args:       # a run with the helper's rows: the renderer and Fix flicker must be its pair too
        command = original.checked(command)
    done = subprocess.run(command,
                          cwd=ROOT, env=env, capture_output=True, text=True, timeout=1500)
    (folder / f"{name}.out").write_text(done.stdout + done.stderr)
    if done.returncode:
        raise ValueError(f"{name}: exit {done.returncode}\n{done.stdout[-500:]}\n{done.stderr[-800:]}")
    return read(log.read_text())


def program(folder):
    """lock_aim's program with the probe of the hits behind its own."""
    folder.mkdir(parents=True, exist_ok=True)
    probe = folder / "probe.c"
    probe.write_text((ROOT / "tests/pc_lock_live.c").read_text() + (ROOT / "tests/pc_hits_live.c").read_text())
    return join.build(folder, probe, WRAPS)


# name -> (edits (file, old, new), a case, a script for a player with its defaults or None (`first`), what the judge must say); each breaks one thing the judge or the probe answers for
FAULTS = {
    "none": ([], None, None),
    "the locked shots rise": ([(AIM, "        locked = 1;\n", "        REC16(rec, REC_AIM_PITCH) = -300;\n        locked = 1;\n")], None, "left with a pitch or heading that does not go through"),
    "the button locks nothing": ([(AIM, "    *manual = (", "    if (used) return *manual = 1;\n    *manual = (")], None, "never followed a target"),
    "R2 after L2 leaves the look's pitch": ([(AIM, "(press & pl->btn_aim) || (press && pad_lock == 0)", "press && pad_lock == 0")], "first_l2_alone", "without a target left with a pitch that is not level"),
    "every shot is said to have met the target": ([(PROBE, " || word(q, 0xC4) >> 24 == 0) continue;", ") continue;"),
                                                   (PROBE, "    hit = word(mine, 0) >> 24 != 0;", "    hit = Nearobj_table[row].link >> 24 == (u32)Nearobj_selected_id;")], None, "no sphere of that is near it"),
    "a sphere met is not named": ([(PROBE, "    hit = word(mine, 0) >> 24 != 0;", "    hit = 0;")], None, "no object explains"),
    "the probe keeps the damage": ([(PROBE, "    memcpy(its, kept_its, 16);\n    memcpy(mine", "    memset(its, 0, 16);\n    memcpy(mine")], None, "the probe changes the game"),
    "the player holds no lock button": ([], meet(""), "never followed a target"),
    "the player does not fire": ([], meet(LOCK).replace("+A", ""), "no shot left with the lock on")}


def look(name, log, every=True):
    """The table of a run and its verdict."""
    if name.endswith("_alone"):
        judge_alone(name, log)
    else:
        judge(name, *table(name, log, every))


def report(names, runs, survey):
    """The tables of all runs, in their order; True when one of them failed or, in a survey too, proved nothing."""
    bad = False
    for n in names:
        try:
            log = runs[n].result()
            if not survey:
                look(n, log)
                print(f"{n} PASS")
                continue
            found = table(n, log)
            if not found[1]:
                print(f"{n} PROVES NOTHING: {'no shot left with the lock on' if found[0] else 'the lock never followed a target'}")
                bad = True
        except (ValueError, OSError, subprocess.TimeoutExpired) as exc:
            print(f"{n} FAIL {exc}")
            bad = True
    return bad


def faults(folder):
    """Each program is built from the one checkout, so one after the other; the games play side by side."""
    kept = {name: (ROOT / name).read_text() for name in (AIM, PROBE)}
    bad = 0
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        bare = pool.submit(play, join.build(folder / "plain", "pc_lock_live.c", lock_aim.WRAPS), folder / "plain", "first", CASES["first"])
        runs = {}
        for name, (edits, script, _) in FAULTS.items():
            here, case = folder / name.replace(" ", "-").replace("'", ""), script if script in CASES else "first"
            try:
                for file, old, new in edits:
                    text = (ROOT / file).read_text()
                    if text.count(old) != 1:
                        raise RuntimeError(f"fault {name}: {text.count(old)} sites in {file}")
                    (ROOT / file).write_text(text.replace(old, new))
                join.make(name)
                game = program(here)
            except (AssertionError, RuntimeError) as exc:       # the others still run; this one is not caught
                runs[name] = case, exc
                continue
            finally:
                for file, text in kept.items():
                    (ROOT / file).write_text(text)
            runs[name] = case, pool.submit(play, game, here, case, CASES[case] if script in CASES or script is None else (script, PLAYER))
        plain = bare.result()
        for name, (edits, script, says) in FAULTS.items():
            case, run = runs[name]
            said = "green"
            try:
                if isinstance(run, Exception):
                    raise ValueError(f"no game to play: {run}")
                log = run.result()
                look(case, log, False)
                if script is None and AIM not in [e[0] for e in edits]:
                    ours = [e for e in log if e[0] not in SIZES]
                    first = next((k for k, (a, b) in enumerate(zip(ours, plain)) if a != b), min(len(ours), len(plain)))
                    if ours != plain:
                        raise ValueError(f"the probe changes the game: line {first} of {len(plain)} differs")
                    print(f"{len(plain)} lines of the log without the probe: the same with it")
            except ValueError as exc:
                said = str(exc)
            good = said == "green" if says is None else says in said
            bad |= not good
            print(f"fault {name}: {'as it must be' if good else 'NOT CAUGHT'}: {said}", flush=True)
    return bad


if __name__ == "__main__":
    if not os.environ.get("GAME_WORK"):
        raise SystemExit("run it in a disposable MJS --game-data checkout")
    names = sys.argv[1:]
    if names[:1] == ["--seed"]:
        if len(names) < 3 or not names[1].isdecimal() or names[2] not in ("--areas", "--raids", "--survey"):
            raise SystemExit("--seed N goes before --areas, --raids or --survey")
        SEED, names = int(names[1]), names[2:]
    if names == ["--fault"]:
        raise SystemExit(bool(faults(ROOT / "build/pc/lock-shots-faults")))
    survey = names[:1] == ["--survey"]
    names = names[survey:]
    if names[:1] == ["--areas"]:
        CASES = areas({int(n) if n.isdecimal() else n for n in names[1:]})
        names = list(CASES)
    elif names[:1] == ["--raids"]:
        CASES = raids(names[1:])
        names = list(CASES)
    elif names == ["all"]:
        names = list(CASES)
    if not names or names[0].startswith("--"):
        raise SystemExit(__doc__)
    here = ROOT / "build/pc/lock-shots"
    game = program(here)
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        runs = {n: pool.submit(play, game, here, n, CASES[n]) for n in names}
    raise SystemExit(report(names, runs, survey))
