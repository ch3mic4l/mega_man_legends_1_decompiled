"""Run only in a disposable MJS game checkout after building pc_game.

With the same input every Jev state line must match the hook-free control, with no exceptions.
The observer build is separate from the three timing builds.
"""
from pathlib import Path
import math
import os
import random
import re
import shutil
import statistics
import subprocess
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
import interp_elements_game as elements  # noqa: E402  (the N9 half)

GAME = Path("build/pc/pc_game")
# The second route (N9): a fight in the ruin, GAME OVER, the attract demo and the title, from boot.
FIGHT = Path("config/pc_play_death.press")
FIGHT_END = 6900
KEYS = Path("src/pc/features/interp/keys.c")
END = 26660
PLANT_END = 4000
# The situations the two routes above do not hold, one MJS job each (N9_SCENE=name): the release check's entry whose
# last leg is played (config/release_milestones.yaml; the legs before it make its card with the hook-free control)
# and what the leg holds. Each: the control, the twins and the observer with equal state lines on every pass, the
# observer green, and the planted faults whose scene is there (elements.PLANT_SCENES). The last leg runs to its own
# end in every binary and each run is judged by the release check's own rules for that entry (outcome, below): its
# facts at their passes, its presses, its end and its card. Equal state lines alone never say the scene happened.
SCENES = {
    "attack": ("route-attack_robots", "the attack on the city in stage 5: two of the robots brought down"),
    "continue": ("attack-unforged-win-continue", "Continue from the title into stage 5"),
    "gameover": ("death-continue-title", "GAME OVER, then Continue"),
    "weapon": ("seg_maingate_win", "a special weapon fired at the Main Gate's boss until it is down"),
    "boss": ("seg_lake_bosskill", "the boss of the Lake Jyun sub-gate, brought down"),
    "start": ("pause-return", "the START screen opened and closed in the first ruin"),
    "landing": ("route-attack_unforged", "the attack on the city in stage 5 to its end (the robots and what lands after them)"),
    # The last leg of this entry ends below its frame count in passes (the stage loads' frames are no passes): the
    # third item is the least number of passes its trace must hold.
    "shop": ("card-road-stage10", "the Junk Shop (two parts bought), the START screen (both equipped), the road", 30300),
    "save": ("support-save2", "the SUPPORT screen and the game's own save to file 2"),
    # The four that hold N11's repaired places (docs/design-2.0/interpolation.md, "What was repaired"); st05's is in
    # "landing", st10's and st11's in "shop".
    "cityhall": ("card-cityhall-unforged-heal", "City Hall's plaza after the attack (stage 6): the flyers, the smoke", 53600),
    "woods": ("card-forest-entrance-unforged", "the boss of the Cardon woods (stage 0a), then the way to the forest", 50600),
    "cardon": ("card-cardon-chapter4", "the Cardon forest and its sub-gate (stages 0c and 0e)", 51400),
    "lake": ("card-lake-chained-chapter7", "Lake Jyun, its sub-gate and what follows (stages 0b, 0d and 14)", 133900),
    # These play the long earned chain first (about half an hour), so each is a job of its own or shares one with one other.
    "airship": ("card-lake-earned-mb-city-gauge", "the fight in the air (stage 17)", 43400),
    "uptown": ("card-lake-earned-mb-uptown-win", "the fight in the city's old town (stage 19)", 31900),
    "street": ("card-lake-earned-mb-street2", "the ruined streets (stage 1d)", 27600),
    "omega": ("card-lake-earned-mb-maingate-door-omega", "the Main Gate to the last door (stage 1a)", 29800),
    "ending": ("seg_lake_earned_mb_maingate_omega_through", "the last boss and the ending (stages 1a and 1e)"),
}

# Frozen Kattelox root p95 and allowed change of part offset, in world
# units. A bad pair must never enlarge its own envelope. See the N8 table.
# The planted failures of the scenes' outcome (N9_SCENE_PLANT=1 with N9_SCENE=name): the last so many presses of the
# entry are left out in every binary alike, so the named thing never happens and the state lines stay equal; the
# release check's rules must refuse each run with this text. Pause-return's last two presses open and close the START
# screen; support-save2's last presses choose and confirm the second file.
SCENE_PLANTS = {
    "start": (2, "gmode=3, expected 4"),
    "save": (8, "card entries ['BASLUS-00603-DASH00'], expected ['BASLUS-00603-DASH00', 'BASLUS-00603-DASH01']"),
}

# The ten kinds of model that covered most of what still moved at 30 before they had a limit (docs/design-2.0/interpolation.md, Test 6), and
# the scene each is in: there the observer must see it joined to itself in every pass, moving, and most of it within its row of the table in
# src/pc/features/interp/between.c. A kind that never left its place in the recorded routes has the smallest row there is, 1 and 1 (e0/2f, 80/10:
# they turn, or the camera moves past them): it must be seen joined and never beyond that row.
SCENE_MODELS = {
    "woods": ("40/01",), "lake": ("60/12", "e0/2f", "40/0b", "80/10", "40/17"), "airship": ("40/12",), "street": ("20/57",),
    "cityhall": ("20/23",), "ending": ("40/16",),
}

LIMITS = {
    "00/00": (36, 192),
    "20/00": (5, 32), "20/03": (48, 160), "20/05": (4, 32),
    "20/0a": (160, 32), "20/11": (0, 16), "20/1d": (31, 96),
    "20/1f": (0, 8), "20/25": (3, 32), "20/27": (0, 0), "20/35": (0, 0),
    "40/02": (16, 128), "40/04": (7, 160), "40/05": (32, 160),
    "40/06": (0, 128), "40/07": (0, 8), "40/08": (1, 144),
    "60/0a": (40, 0), "80/80": (0, 0),
    "e0/01": (0, 0), "e0/02": (0, 0), "e0/03": (0, 0),
    "e0/05": (0, 0), "e0/07": (0, 0), "e0/08": (0, 0), "e0/0d": (52, 0),
}

# Kind, pass, max axis step, scale change -> submitted parts and cause.
# An exception explains a snap. It never grants permission to interpolate.
UNKNOWN = "cause unknown, shown as it is"
FLIGHT = "src/ovl/st02/opening_flight_scene.c:"
REVIEWED = {
    **{("20/1f", first+i, 4, False): (1 if i == 0 else 2, UNKNOWN)
       for first in (1378, 1485, 1580) for i in range(8)},
    ("40/05", 16190, 651, True): (18, "src/ovl/st00/scene_cues.c:398 St00_cue_set_actor_modes_8_and_0"),
    ("20/0a", 18198, 1633, False): (2, UNKNOWN),
    ("20/0a", 20658, 636, False): (2, FLIGHT+"778-780 St02_step_flight_reset_and_effect_ramp"),
    ("40/05", 18858, 264, False): (18, FLIGHT+"385-387 St02_place_flight_actor_and_step_modes"),
    ("40/05", 21197, 270, False): (18, FLIGHT+"883-886 St02_flight_scene_E_1_place_actor_mode_7"),
    **{("40/06", t, 44, False): (18, FLIGHT+"2346 St02_scene_move_z_until_frame_17")
       for t in range(21861, 21866)},
    ("00/00", 22272, 4584, False): (18, "src/ovl/st03/area_spawns_and_forest_scenes.c:970 "
                                        "Stg_step_forest_arrival_scene, state 2"),
}


def instrument(path, changes):
    decl = """void audit_birth(const void *);
void audit_cut(void);
void audit_frame(int);
void audit_mesh(unsigned, const unsigned char *, unsigned, unsigned, unsigned, const void *, unsigned);
""" + elements.DECL
    source = path.read_text()
    for anchor, code, count in changes:
        if source.count(anchor) != count:
            raise ValueError((path, anchor, source.count(anchor)))
        source = source.replace(anchor, code + "\n    " + anchor)
    path.write_text(decl + source)


# The stores the fix3 review named as candidate causes of three listed snaps (its P3 1 and 2): each is logged with its
# pass by the audit run, so the list names the one that fired. Line -> the text that line must hold.
NOTES = {
    Path("src/ovl/st03/area_spawns_and_forest_scenes.c"): {
        970: "player->savedFix.x = 0xEE180000;", 1005: "player->savedFix.x = 0xEE180000;",
        1097: "player->savedFix.x = 0xEE180000;"},
    Path("src/ovl/st02/opening_flight_scene.c"): {
        711: "rec->f1C = 0;", 750: "rec->f1C = 0;", 778: "rec->f1C = 0;", 963: "linked_actor->f1C = 0;"},
}


# Listed snap pass -> the logged stores that ran on it or one pass before, as the logged run showed. The causes named
# in REVIEWED rest on this; none of the four flight stores runs at 18198, whose cause stays unknown.
STORES_AT = {18198: [], 20658: ["opening_flight_scene.c:778"], 22272: ["area_spawns_and_forest_scenes.c:970"]}


def note_stores():
    for path, lines in NOTES.items():
        source = path.read_text().split("\n")
        for number in sorted(lines, reverse=True):
            if source[number-1].strip() != lines[number]:
                raise ValueError((path, number, source[number-1]))
            source.insert(number-1, f'audit_note("{path.name}:{number}");')
        path.write_text("void audit_note(const char *);\n" + "\n".join(source))


def notes(output, passes):
    """Print which logged stores ran on (or one pass before) each of the given passes; every label's total too."""
    seen = {}
    for line in output.decode().splitlines():
        if line.startswith("note pass="):
            _, tick, label = line.split()
            seen.setdefault(label, []).append(int(tick.removeprefix("pass=")))
    expected = {f"{path.name}:{number}" for path, lines in NOTES.items() for number in lines}
    if not seen or seen.keys() - expected:
        raise ValueError(("missing or unknown store notes", sorted(seen)))
    for label in sorted(expected):
        ticks = seen.get(label, [])
        print("store", label, "runs", len(ticks), "first", ticks[:1], "last", ticks[-1:])
    if set(passes) != set(STORES_AT):
        raise ValueError(("passes without an expected store list", passes))
    for tick in passes:
        ran = sorted(label for label, ticks in seen.items() if tick in ticks or tick-1 in ticks)
        print("store-at", tick, ran)
        if ran != STORES_AT[tick]:
            raise ValueError(("a listed snap's named store did not run there, or another did", tick, ran, STORES_AT[tick]))


def observe():
    note_stores()
    main = Path("src/main")
    instrument(main/"pool_alloc.c", [("return slot;", "audit_birth(slot);", 4)])
    instrument(main/"pool_bearing.c", [("return slot;", "audit_birth(slot);", 3),
                                       ("return rec;", "audit_birth(rec);", 1)])
    instrument(main/"actor_math.c", [
        ("Memory_range_zero(Player_work,", "audit_birth(Player_work);", 1),
        ("Memory_range_zero(Pool_child_effect_records,", "audit_cut();", 1),
        ("Spawn_head((SpawnHead *)player,", "audit_birth(player);", 1)])
    instrument(Path("src/ovl/st00/stage_entry_and_intro_cues.c"),
               [("Pool_player_in_use = 1u << 31;", "audit_birth(pl);", 1)])
    instrument(main/"game.c", [("lim = *vsync_lim;",
              "audit_frame(Frame_prim_bank[0] || Frame_skip_draw_otag[0] || Frame_skip_put_env);", 1)])
    camera = main/"camera.c"
    instrument(camera, [("Camera_work = Camera_saved_work;", "audit_cut();", 1)])
    source = camera.read_text()
    for name in ("scene_reset", "reset_to_player", "start_player", "reset_behind_player"):
        anchor = f"void Camera_{name}(void) {{"
        assert source.count(anchor) == 1
        source = source.replace(anchor, anchor + "\n    audit_cut();")
    camera.write_text(source)
    instrument(main/"world_draw.c", [
        ("Mesh_draw_gouraud_tris(PS1_P",
         "audit_mesh(1, pl, j-1, Player_mesh_part_indices[j-1], PS1_P(MeshHdr, CUR)->verts, OUT, 0);", 1),
        ("Model_draw_block_bounded(PS1_P",
         "audit_mesh(2, obj, i, obj[248+4*i], *(u32 *)(obj+136), SPAD(192), *(u8 *)SPAD(0x74));", 1),
        ("Model_draw_jointed_block(PS1_P",
         "audit_mesh(3, obj, i, obj[248+4*i], *(u32 *)(obj+136), SPAD(192), *(u8 *)SPAD(0x74));", 1),
        ("Mesh_draw_textured(PS1_P(MeshList, SW(0xE8) +",
         "audit_mesh(4, rec, 0, *(u16 *)(rec+42), *(u32 *)rec, SPAD(192), 0);", 1),
        ("Mesh_draw_textured(PS1_P(MeshList, SW(0xE8)),",
         "audit_mesh(4, rec, 0, 0, *(u32 *)rec, SPAD(192), 0);", 1)])
    elements.observe(instrument)
    KEYS.write_text(KEYS.read_text() + root_guard() +
                    '\n#define N8_AUDIT\n#define N9_AUDIT\n#include "../../../../tests/interp_keys.c"\n'
                    '#include "../../../../tests/interp_elements.c"\n')


def build(name):
    subprocess.run(["ninja", "-j4", "-f", "build/pc/build.ninja", str(GAME)], check=True)
    shutil.copy2(GAME, "build/" + name)


def control(source):
    lines = source.splitlines(True)
    hooks = [line for line in lines if re.search(rb"PC_HOOK\(key_(?!name\b)", line)]
    if not hooks or any(not re.fullmatch(rb"\s*PC_HOOK\(key_\w+[^;]*\);(?: /\* PS1-layout \*/)?\s*", line)
                        for line in hooks):
        raise ValueError("missing or non-standalone key hook")
    return b"".join(line for line in lines if line not in hooks)


def binaries(scene=None):
    """Every binary of the verdict run; with a scene's name only that scene's (no Kattelox observer, its own plants)."""
    plants = [name for name, (where, _) in elements.PLANT_SCENES.items() if (where == scene if scene else where not in SCENES)]
    greens = [name for name, (where, _) in elements.GREEN.items() if where == scene]
    if sys.flags.optimize or Path("build/audit").exists() or Path("build/audit2").exists():
        raise RuntimeError("requires assertions and fresh MJS build")
    # Other tasks can land above N8 while its gate runs. Keep their changes
    # identical in both twins and remove only the N8 game hooks for the control.
    # (git's own -P is not there in every build of git, so the pattern is Python's.)
    paths = [p for p in map(Path, subprocess.check_output(
        ["git", "grep", "-l", "-F", "PC_HOOK(key_", "--", "src/main", "src/ovl"], text=True).splitlines())
        if re.search(rb"PC_HOOK\(key_(?!name\b)", p.read_bytes())]
    # key_name is another feature's hook (the name of a keyboard key, collide_moji_hud.c), no part of the store's.
    # The files that place elements (elements.PARTS) are among these; the others hold the store's other hooks.
    assert {Path(p) for p in elements.PARTS} <= set(paths) and len(paths) - len(elements.PARTS) == 11, paths
    saved = {p: p.read_bytes() for p in {*paths, KEYS, *NOTES, *map(Path, elements.PARTS), Path(elements.DROP_FILE)}}
    try:
        build("off")
        KEYS.write_text(KEYS.read_text() + """
__attribute__((constructor)) static void enable_test(void) { pc_interp_keys_enable(true); }
""")
        build("on")
        KEYS.write_bytes(saved[KEYS])
        observe()
        if not scene:
            build("audit")
        # The fight route's observer (N8's Kattelox figures not judged there) and one binary per planted wrong join.
        audit = KEYS.read_text()
        other = audit.replace("\n#define N8_AUDIT\n", "\n#define N8_AUDIT\n#define N9_OTHER_ROUTE\n")
        assert other != audit
        for name in ["audit2", *greens, *plants]:
            text = other if name == "audit2" or name in greens else elements.plant(other, name)
            if name in elements.DROPS:
                dropping = text.replace("\n#define N9_OTHER_ROUTE\n", "\n#define N9_OTHER_ROUTE\n#define N9_DROP_FIRST\n")
                assert dropping != text
                text = dropping
            KEYS.write_text(text)
            build(name)
        KEYS.write_bytes(saved[KEYS])
        for p in NOTES:
            p.write_bytes(saved[p])
        for p in paths:
            p.write_bytes(control(saved[p]))
        build("base")
    finally:
        for p, data in saved.items():
            p.write_bytes(data)


def states(path, end, reason="end_pass"):
    """The S lines of a state log, numbered from 1 without a gap, and its one end line (no error, the stated reason).
    END is the number of lines it must hold; None (a run that ends by itself): as many as it has, the end line's pass."""
    rows = []
    last = []
    for line in path.read_bytes().splitlines():
        if line.startswith(b"S "):
            if not line.startswith(f"S pass={len(rows)+1} ".encode()):
                raise ValueError((path, "missing or duplicate pass", len(rows)+1))
            rows.append(line)
        elif line.startswith(b"end "):
            last.append(line)
    if end is None:
        end = len(rows)
    if not rows or len(rows) != end or len(last) != 1 or not last[0].startswith(
            f"end pass={end} errors=0 midpass=0 reason={reason} ".encode()):
        raise ValueError((path, len(rows), last))
    return rows


def scene_states(path, frames, least):
    """A scene's last leg, run to its own end: every pass of it, at least LEAST and never more than the entry's frames
    plus one. A run that ends by --frames N writes the state line at the top of pass N+1 before the bound ends it
    (pc_hook_frame, src/pc/runtime/hooks.c: the observers, then the limit; the N passes ran whole), so it holds N+1
    lines; one that ends at its save holds fewer."""
    rows = states(path, None, "run_ended")
    if not least <= len(rows) <= frames + 1:
        raise ValueError((path, "the leg ended at pass", len(rows), "expected", least, "to", frames + 1))
    return rows


def stated(entry):
    """What a manifest entry states about its own end, for the scene's line; None when it states nothing a run could
    fail (no fact and no card: such a scene is never printed as ok)."""
    parts = []
    checks = entry.get("checks", [])
    if checks:
        passes = sorted(c["pass"] for c in checks)
        parts.append(f"{sum(len(c['facts']) for c in checks)} facts at passes {passes}")
    if entry.get("card"):
        parts.append(f"card files {entry['card']['files']}")
    return "; ".join(parts) or None


def card_written(entry, cards):
    """The file a run of ENTRY leaves its card in; None for an entry without a card. An entry that makes its card
    (--save-card) writes the named file. One that plays on from a copy of an earlier card (--card1 COPY, not scratch)
    never changes COPY: the 2.0 program takes it as the import source and writes every change to its sibling
    `COPY-stem-2.0.ext`, seeded once from it (src/pc/card/card20.h, card20_path; pc_main.c, "The memory cards"). So the
    sibling is the card to judge, and it must be removed before each run: one left by an earlier run would be played
    instead of the copy, and would still hold that run's save."""
    card = entry.get("card")
    if not card:
        return None
    path = cards[entry["id"]]
    if card.get("generate"):
        return path
    if entry.get("start", "new_game") == "new_game" or path.stem.endswith("-2.0"):
        raise ValueError(("an entry with a card that neither makes it nor starts from one, or a 2.0 name as the source",
                          entry["id"], path.name))
    return path.with_name(path.stem + "-2.0" + path.suffix)


def card_fresh(entry, cards):
    """Before a run of ENTRY: no card of an earlier run where this run writes its own (and no lock file of it)."""
    path = card_written(entry, cards)
    if path:
        path.unlink(missing_ok=True)
        path.with_name(path.name + ".lock").unlink(missing_ok=True)
    return path


def outcome(rc, entry, args, cards, text, returncode, trace):
    """One finished run of a scene's last entry, judged by the release check's own rules (release_check.judge: the
    exit, the end or the save, every press, the windows, the facts read from TRACE, the card). Raises when the run
    did not do what the manifest states. The card it judges is the one the run wrote (card_written)."""
    try:
        written = card_written(entry, cards)
        why = rc.judge(entry, args, {**cards, entry["id"]: written} if written else cards, text, returncode, Path(trace))
    except (OSError, ValueError, rc.gr.SetupError) as error:
        why = str(error) or repr(error)
    if why:
        raise ValueError(("the scene's entry did not do what its manifest states", entry["id"], why))
    return True


def compare(left, right):
    for n, (a, b) in enumerate(zip(left, right, strict=True), 1):
        if a != b:
            raise ValueError(("first differing pass", n, a, b))


def route(rows):
    records = [dict(re.findall(rb"(\w+)=(-?\d+)", row)) for row in rows]
    points = [(int(r[b"stage"]), int(r[b"area"]), int(r[b"flag606"])) for r in records]
    start = points.index((0, 3, 0))
    death = points.index((0, 3, 1), start)
    flight = next(n for n, p in enumerate(points) if n > death and p[0] == 2)
    assert flight < len(points)-1 and points[-1][:2] == (3, 1)


def measure():
    """N9_MEASURE=1: one logged audit of each route and the plants, every judgement tried and its refusal printed.
    Never a verdict: it always ends red (exit 3). The limits of the tables are read from its measure9 lines."""
    def attempt(what, judge):
        try:
            judge()
        except (ValueError, KeyError, AssertionError) as error:
            print("measure-refused", what, repr(error)[:600])
    census = os.environ.get("N9_CENSUS")
    if census:
        # name=press:end,... : the other-route observer on each (side by side), only to see which route holds which scenes.
        runs = []
        for item in census.split(","):
            name, rest = item.split("=")
            press, end = rest.rsplit(":", 1)
            out = open(f"build/census-{name}.out", "wb")
            runs.append((name, out, subprocess.Popen(
                ["build/audit2", "--chd", "disks/us/MEGAMAN_LEGENDS.chd", "--no-card1", "--no-audio", "--frames",
                 str(int(end)+1), "--press-file", press, "--jev-log", f"build/census-{name}.jev", "--jev-step", "1",
                 "--jev-from", "1", "--jev-end-pass", end], stdout=out, stderr=subprocess.DEVNULL)))
        for name, out, process in runs:
            print("census-exit", name, process.wait())
            out.close()
            output = Path(out.name).read_bytes()
            elements.LIMITS.setdefault(name, {})
            attempt("census " + name, lambda: elements.require(output, name, measure=True))
        sys.exit(3)
    _, result = play("audit", Path("config/pc_play_kattelox.press"), END, "measure", stdout=subprocess.PIPE)
    print("measure-exit audit", result.returncode)
    attempt("N8 audit", lambda: require_audit(result.stdout))
    attempt("store notes", lambda: notes(result.stdout, (18198, 20658, 22272)))
    attempt("N9 kattelox", lambda: elements.require_scenes(
        "kattelox", elements.require(result.stdout, "kattelox", measure=True)[0]))
    _, second = play("audit2", FIGHT, FIGHT_END, "measure", stdout=subprocess.PIPE)
    print("measure-exit audit2", second.returncode)
    attempt("N9 death", lambda: elements.require_scenes(
        "death", elements.require(second.stdout, "death", measure=True)[0]))
    for name in (p for p, (where, _) in elements.PLANT_SCENES.items() if where not in SCENES):
        planted = play_plant(name, "measure")
        attempt("plant " + name, lambda: elements.require_plant(name, planted.returncode, planted.stdout, planted.stderr))
    sys.exit(3)


def scene_run(name):
    """N9_SCENE=name: one situation of SCENES. With N9_MEASURE=1 every judgement is tried and its refusal printed, and
    the run ends red (exit 3), never a verdict."""
    from types import SimpleNamespace
    sys.path.insert(0, "tools/pc")
    import release_check as rc
    measuring = bool(os.environ.get("N9_MEASURE"))
    binaries(name)
    doc, _ = rc.load(charged=True)
    entries = {e["id"]: e for e in doc["milestones"]}
    chain, at = [], SCENES[name][0]
    while at != "new_game":
        chain.insert(0, entries[at])
        at = entries[at].get("start", "new_game")
    work = Path(f"build/scene-{name}").absolute()
    work.mkdir()
    carddir = Path("build/pc/cards").absolute()
    carddir.mkdir(parents=True, exist_ok=True)
    cards = {e["id"]: carddir / f"scene-{name}-{e['id']}.mcd" for e in chain if e.get("card")}
    args = SimpleNamespace(program=Path("build/base").absolute(), cue=None, chd="disks/us/MEGAMAN_LEGENDS.chd",
                           cd_timing="cpu", stage_setup_charge=True, timeout=3000)
    # N9_CARDS=DIR: the last leg starts from DIR/ID.mcd, the card an earlier run of the leg before it left (stage_steps.py play --cards)
    if os.environ.get("N9_CARDS") and len(chain) > 1:
        shutil.copy2(Path(os.environ["N9_CARDS"]) / f"{chain[-2]['id']}.mcd", cards[chain[-2]["id"]])
        print("scene-card", name, chain[-2]["id"], "of an earlier run", flush=True)
        chain = chain[-1:]
    with rc.gr.smoke.terminate_guard() as guard:
        for e in chain[:-1]:
            result = rc.run_one(e, args, work, cards, guard)
            print("scene-card", name, e["id"], "frames", e["frames"], "PASS" if result["pass"] else "FAIL", result["detail"],
                  flush=True)
            if not result["pass"]:
                raise ValueError(("the scene's card was not made", name, e["id"], result["detail"]))
    last = chain[-1]
    least = SCENES[name][2] if len(SCENES[name]) > 2 else last["frames"] + 1
    told = stated(last)
    planting = os.environ.get("N9_SCENE_PLANT")
    if planting:
        if planting != "1" and not re.fullmatch(r"drop:[1-9][0-9]*", planting) or planting == "1" and name not in SCENE_PLANTS:
            raise ValueError(("no planted failure of this scene, or an unknown form", name, planting))
        drop = SCENE_PLANTS[name][0] if planting == "1" else int(planting.removeprefix("drop:"))
        if drop >= len(last["_presses"]):
            raise ValueError(("more presses to leave out than the entry has", name, drop, len(last["_presses"])))
        last = {**last, "_presses": last["_presses"][:-drop]}
    env = {**os.environ, "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy", "MML_PC_MISSING": "abort"}

    def leg(binary, **pipes):
        # command() writes the press script and, for an entry that plays on a copy of its card, a fresh copy
        # Each leg writes its own card: pc_game refuses an existing --save-card name (exit 2), and a played-on card's
        # 2.0 sibling left by the leg before would be played, and judged, in place of this leg's (card_written).
        card_fresh(last, cards)
        cmd = rc.command(last, args, work, cards)
        if "--jev-log" in cmd:
            at = cmd.index("--jev-log")
            assert cmd[at+2] == "--jev-from" and cmd[at+4] == "--jev-step"
            del cmd[at:at+6]
        assert cmd[:3] == ["nice", "-n", "19"] and cmd[3] == str(args.program)
        cmd[3] = str(Path("build/" + binary).absolute())
        path = Path(f"build/scene-{name}-{binary}.jev")
        # every pass, to the run's own end (the entry's frames or its save): the release check's facts are read from it
        cmd += ["--jev-log", str(path.absolute()), "--jev-step", "1", "--jev-from", "1"]
        path.unlink(missing_ok=True)
        return path, subprocess.run(cmd, env=env, **pipes)

    def attempt(what, judge):
        if not measuring:
            return judge()
        try:
            return judge()
        except (ValueError, KeyError, AssertionError, subprocess.CalledProcessError) as error:
            print("measure-refused", what, repr(error)[:600])

    traces = {}
    refused = {}
    for binary in ("base", "off", "on") if planting else ("base", "off", "on", "audit2"):
        path, result = leg(binary, stdout=subprocess.PIPE, stderr=subprocess.STDOUT if binary != "audit2" else None)
        print("scene-exit", name, binary, result.returncode, flush=True)
        if result.returncode and not measuring:
            raise ValueError(("scene run failed", name, binary, result.returncode, result.stdout[-600:]))
        traces[binary] = attempt("states " + binary, lambda: scene_states(path, last["frames"], least))
        text = result.stdout.decode(errors="replace")
        if planting:
            try:
                outcome(rc, last, args, cards, text, result.returncode, path)
            except ValueError as error:
                refused[binary] = error.args[0][2]
                print("scene-plant", name, planting, "red in", binary + ":", refused[binary], flush=True)
        else:
            if attempt("outcome " + binary, lambda: outcome(rc, last, args, cards, text, result.returncode, path)):
                print("scene-outcome", name, binary, "all facts:" if told else "judged, but the entry states no outcome:",
                      told, flush=True)
        if binary == "audit2":
            output = result.stdout
    end = len(traces["base"]) if traces["base"] else 0
    if planting:
        # the planted failure's premise: the twins are as equal as ever; only the outcome's judgement can see it
        for binary in ("off", "on"):
            compare(traces["base"], traces[binary])
        want = SCENE_PLANTS[name][1] if planting == "1" else None
        if set(refused) != set(traces) or want and any(want not in why for why in refused.values()):
            raise ValueError(("a planted failure of the scene's outcome was not refused, or not for its reason", name,
                              planting, refused, want))
        print("scene-plant", name, planting, "red in every binary, state lines equal to pass", end)
        return
    for binary in ("off", "on", "audit2"):
        attempt("chain " + binary, lambda: compare(traces["base"], traces[binary]))
        attempt("statecmp " + binary, lambda: subprocess.run(
            [sys.executable, "tools/statecmp.py", "lines", f"build/scene-{name}-base.jev",
             f"build/scene-{name}-{binary}.jev"], check=True))
        print("scene-chain", name, binary, "passes", end, flush=True)
    dropped = None
    for device in (d for d, (where, _) in elements.GREEN.items() if where == name):
        _, run = leg(device, stdout=subprocess.PIPE)
        print("scene-exit", name, device, run.returncode, flush=True)
        dropped = attempt("N9 " + name + " " + device,
                          lambda: elements.require_green(device, run.returncode, run.stdout, name))
    attempt("N9 " + name, lambda: elements.require_scenes(name, elements.require(output, name, measure=measuring)[0], dropped))
    attempt("models " + name, lambda: require_models(name, output, game_limits()))
    for plant in (p for p, (where, _) in elements.PLANT_SCENES.items() if where == name):
        _, planted = leg(plant, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        attempt("plant " + plant, lambda: elements.require_plant(plant, planted.returncode, planted.stdout, planted.stderr))
    if measuring:
        sys.exit(3)
    if not told:
        print("scene", name, "NOT judged: its manifest entry", last["id"], "states no outcome (no fact, no card);",
              "the state lines are equal, which does not say the scene happened")
        sys.exit(4)
    print("scene", name, "ok:", SCENES[name][1], "| the entry", last["id"], "judged by the release check in each of the four runs:",
          told, "| passes", end)


def run():
    if os.environ.get("N9_SCENE"):
        return scene_run(os.environ["N9_SCENE"])
    binaries()
    if os.environ.get("N9_MEASURE"):
        measure()
    times = {name: [] for name in ["base", "off", "on"]}
    prefix = "".join(line for line in Path("config/pc_play_area2.press").read_text().splitlines(True)
                     if line.startswith("pass:") and int(line.split(":")[1].split()[0]) < 740)
    for seed in range(6):
        end = 1200 if seed else END
        press = Path("config/pc_play_kattelox.press")
        order = list(times)
        if seed:
            rng = random.Random(seed)
            rng.shuffle(order)
            press = Path("build/random.press")
            keys = "UP LEFT DOWN RIGHT CROSS SQUARE R1 UP+SQUARE".split()
            press.write_text(prefix + "".join(f"pass:{t} {rng.choice(keys)},8\n"
                                             for t in range(740, end-8, 9)))
        else:
            order.append("audit")
        traces = {}
        for name in order:
            path = Path(f"build/{name}-{seed}.jev")
            start = time.monotonic()
            result = subprocess.run(["build/" + name, "--chd", "disks/us/MEGAMAN_LEGENDS.chd",
                            "--no-card1", "--no-audio", "--frames", str(end+1),
                            "--press-file", press, "--jev-log", path, "--jev-step", "1",
                            "--jev-from", "1", "--jev-end-pass", str(end)], check=True,
                            stdout=subprocess.PIPE if name == "audit" else None)
            elapsed = time.monotonic() - start
            if name == "audit":
                require_audit(result.stdout)
                notes(result.stdout, (18198, 20658, 22272))
                elements.require_scenes("kattelox", elements.require(result.stdout, "kattelox")[0])
            if seed:
                times[name].append(round(elapsed, 4))
            traces[name] = states(path, end)
        if not seed:
            route(traces["base"])
        for name in order:
            if name != "base":
                compare(traces["base"], traces[name])
                subprocess.run([sys.executable, "tools/statecmp.py", "lines",
                                f"build/base-{seed}.jev", f"build/{name}-{seed}.jev"], check=True)
    fight()
    for name, runs in times.items():
        print(name, runs, "median", statistics.median(runs))


def play(name, press, end, tag, **pipes):
    path = Path(f"build/{name}-{tag}.jev")
    result = subprocess.run(["build/" + name, "--chd", "disks/us/MEGAMAN_LEGENDS.chd",
                             "--no-card1", "--no-audio", "--frames", str(end+1),
                             "--press-file", press, "--jev-log", path, "--jev-step", "1",
                             "--jev-from", "1", "--jev-end-pass", str(end)], **pipes)
    return path, result


def play_plant(name, tag):
    """One planted binary on the route that holds its scene (the Kattelox replay only as far as its first sprites)."""
    press, end = {"death": (FIGHT, FIGHT_END),
                  "kattelox": (Path("config/pc_play_kattelox.press"), PLANT_END)}[elements.PLANT_SCENES[name][0]]
    return play(name, press, end, tag, stdout=subprocess.PIPE, stderr=subprocess.PIPE)[1]


def fight():
    """N9's second route: the twins, the observer and the three planted faults of the game run."""
    traces = {}
    for name in ("base", "off", "on", "audit2"):
        path, result = play(name, FIGHT, FIGHT_END, "fight", check=True,
                            stdout=subprocess.PIPE if name == "audit2" else None)
        traces[name] = states(path, FIGHT_END)
        if name == "audit2":
            totals, _, _ = elements.require(result.stdout, "death")
            elements.require_scenes("death", totals)
    for name in ("off", "on", "audit2"):
        compare(traces["base"], traces[name])
        subprocess.run([sys.executable, "tools/statecmp.py", "lines",
                        "build/base-fight.jev", f"build/{name}-fight.jev"], check=True)
    for name in (p for p, (where, _) in elements.PLANT_SCENES.items() if where not in SCENES):
        result = play_plant(name, "fight")
        elements.require_plant(name, result.returncode, result.stdout, result.stderr)


def movement(values):
    x, y, *points = values
    if not (0 <= x <= 3 and 0 <= y <= 3 and len(points) == 12):
        raise ValueError(values)
    part = [points[i+3] / (1 << y) - points[i] / (1 << x) for i in range(3)]
    root = [points[i+3] - points[i] for i in range(6, 9)]
    relative = max(abs(a-b) for a, b in zip(part, root))
    return max(map(abs, part)), max(map(abs, root)), x != y, relative


def p95(histogram):
    total = sum(histogram.values())
    seen = 0
    for speed in sorted(histogram):
        seen += histogram[speed]
        if seen * 100 >= 95 * total:
            return speed
    return 0


def root_limit(speed):
    return min(256, 6 * speed)


def classify(part, root, ordinary, speed):
    if root > root_limit(speed):
        return "snap"
    if part > ordinary or root > speed:
        return "moving" if root else "articulation"
    return "ordinary"


def root_guard():
    """Compile the reviewed limits into the observer, including the refill test."""
    lines = ["", "static int reviewed_root(unsigned group, unsigned kind, unsigned pass,",
             "                         int distance, int changed) {",
             "    switch (group * 256 + kind) {"]
    for kind, (speed, _) in LIMITS.items():
        lines.append(f"    case 0x{kind.replace('/', '')}:")
        for (name, tick, step, changed), _ in REVIEWED.items():
            if name == kind:
                lines.append(f"        if (pass == {tick} && distance == {step} && "
                             f"changed == {int(changed)}) return 1;")
        lines.append(f"        return distance <= {root_limit(speed)};")
    return "\n".join(lines + ["    default: return 0;", "    }", "}", ""])


def game_limits(source=None):
    """The table of limits the game is built with: kind -> (root, part, turn in hundredths); a limit from rest is left out."""
    source = source or Path("src/pc/features/interp/between.c").read_text()
    table = source.split("static const unsigned limits[][5] = {")[1].split("};")[0]
    rows = re.findall(r"\{(0x[0-9a-f]+|0),(\d+),(\d+),(\d+)(?:,\d+)?\}", table)
    if len(rows) != table.count("{"):
        raise ValueError("a row of the table of limits is not read")
    return {f"{int(k, 0) >> 8:02x}/{int(k, 0) & 255:02x}": tuple(map(int, row)) for k, *row in rows}


def require_models(scene, output, limits):
    """The pair lines of a scene's observer (tests/interp_keys.c: places read from the game's records, identities from its allocations)."""
    from collections import Counter
    seen = {kind: Counter() for kind in SCENE_MODELS.get(scene, ())}
    for line in output.decode(errors="replace").splitlines():
        if not line.startswith("pair "):
            continue
        _, kind, _, tick, slot, part, draw, previous, current, *values = line.split()
        if previous != current:
            raise ValueError(("a model joined to another model", scene, line))
        if kind not in seen:
            continue
        _, root, _, relative = movement(list(map(int, values)))
        c = seen[kind]
        c["pairs"] += 1
        c["root"], c["part"] = max(c["root"], root), max(c["part"], math.ceil(relative))
        if root or relative:
            within = kind in limits and root <= limits[kind][0] and relative <= limits[kind][1]
            c["within" if within else "beyond"] += 1
    wrong = []
    for kind, c in seen.items():
        print("models8", scene, kind, "pairs", c["pairs"], "moved within its row", c["within"], "beyond", c["beyond"],
              "largest root", c["root"], "part", c["part"], "row", limits.get(kind))
        if kind not in limits:
            wrong.append(("a kind of the scene has no row in the table of limits", scene, kind))
        elif not c["pairs"] or c["beyond"] >= max(c["within"], 1) or not c["within"] and limits[kind][:2] != (1, 1):
            wrong.append(("a kind of the scene is not there, or does not move within its row", scene, kind, dict(c)))
    if wrong:       # every kind has its line above, whichever is wrong
        raise ValueError(wrong)


def require_audit(output):
    from collections import Counter, defaultdict
    summaries = []
    expected = {}
    groups = defaultdict(Counter)
    events = Counter()
    snaps = Counter()
    misses = []
    retakes = []
    serial = 0
    for line in output.decode().splitlines():
        if line.startswith("pair "):
            _, kind, index, tick, slot, part, draw, previous, current, *values = line.split()
            serial += 1
            if int(index) != serial:
                raise ValueError(("missing or repeated pair", line))
            if int(previous) != int(current):
                raise ValueError("wrong spawn join: " + line)
            step = movement(list(map(int, values)))
            if kind not in LIMITS:
                raise ValueError(("unreviewed kind", kind))
            _, limit = LIMITS[kind]
            if step[3] > limit:
                raise ValueError(("relative displacement", kind, tick, step[3], limit))
            groups[kind][step] += 1
            events[kind, int(tick), step[1], step[2]] += 1
        elif line.startswith("kind "):
            _, kind, counts, pairs, changed = line.split()
            a, b = map(int, counts.split("/"))
            if kind in expected or a != b or not a:
                raise ValueError(line)
            expected[kind] = (a, int(pairs.removeprefix("pairs=")))
        elif line.startswith("N8 frames="):
            summaries.append(line)
            print(line)
        elif line.startswith(("miss ", "retake ")):
            (misses if line.startswith("miss ") else retakes).append(line)
            print(line)
    if len(summaries) != 1 or not summaries[0].endswith(" failures=0"):
        raise ValueError(("missing or invalid audit", summaries))
    totals = dict(pair.split("=") for pair in summaries[0].split()[1:])
    if len(misses) != 1 or not any(" slot=81 kind=80 site=4 " in line for line in retakes):
        raise ValueError("missing miss or pool retake evidence")
    counts = dict(pair.split("=") for pair in misses[0].split()[1:])
    if (int(counts["retakes"]) != len(retakes) or
            sum(int(counts[k]) for k in "new cut area load absent model kind draw".split())
            != int(counts["total"]) or int(counts["total"]) != int(totals["no_previous"])):
        raise ValueError("incomplete miss or retake counts")
    if (not expected or groups.keys() - expected.keys() or
            sum(n for n, _ in expected.values()) != int(totals["samples"]) or
            sum(n for _, n in expected.values()) != int(totals["matches"])):
        raise ValueError("missing kind evidence")
    for kind, (samples, pairs) in expected.items():
        hist = groups[kind]
        if sum(hist.values()) != pairs:
            raise ValueError(("missing pair evidence", kind))
        origins, roots = Counter(), Counter()
        widest = 0
        for (part, root, changed, relative), n in hist.items():
            origins[part] += n
            roots[root] += n
            widest = max(widest, relative)
        ordinary, speed = p95(origins), p95(roots)
        if kind not in LIMITS:
            raise ValueError(("unreviewed kind", kind))
        above = Counter()
        for step, n in hist.items():
            part, root, changed, relative = step
            cause = classify(part, root, ordinary, LIMITS[kind][0])
            if cause != "ordinary":
                above[cause, changed] += n
        print("distribution", kind, samples, pairs, "part95/max", ordinary, max(origins, default=0),
              "root95/max", speed, max(roots, default=0), "above", dict(above),
              "relative max/limit", widest, LIMITS[kind][1])
    for event, count in events.items():
        kind, tick, root, changed = event
        if root > root_limit(LIMITS[kind][0]):
            snaps[event] = count
            if event not in REVIEWED:
                raise ValueError(("unexpected displacement", event))
            print("snap", event, count, REVIEWED[event][1])
    for event, (count, cause) in REVIEWED.items():
        if not cause or snaps[event] != count:
            raise ValueError(("snap count", event, snaps[event], count))
    if expected.keys() != LIMITS.keys():
        raise ValueError(("missing kind", LIMITS.keys() - expected.keys()))
    return snaps


if __name__ == "__main__":
    run()
