"""Saves made during the Downtown attack in 2.0-test5 start the attack again on Continue."""
from pathlib import Path
import re
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]
FEATURE = "src/pc/features/save_rescue.c"
CALL = "    int again = pc_save_rescue();\n"

# Planted fault: what the save it breaks is called in tests/save_rescue.c.
FAULTS = {
    "whole row": ("    {5, 1, 9, 0x59},", "", "Downtown attack"),
    "Continue only": ("!(Game_work[RESTORING] & 1)", "0", "walking in"),
    "stage": ("(u8)Game_work[STAGE] != missions[i].stage || ", "", "other stage"),
    "stage or later": ("!= missions[i].stage", "< missions[i].stage", "other stage"),
    "stage or earlier": ("!= missions[i].stage", "> missions[i].stage", "other stage below"),
    "area": ("(u8)Game_work[AREA] != missions[i].area ||", "", "other area"),
    "area or later": ("!= missions[i].area", "< missions[i].area", "other area above"),
    "area or earlier": ("!= missions[i].area", "> missions[i].area", "other area"),
    "begun": ("!Sce_flag_test(missions[i].begun) || ", "", "attack neither begun nor won"),
    "won": (" || Sce_flag_test(missions[i].won)", "", "attack won"),
    "flag taken back": ("        Sce_flag_clear(missions[i].begun);\n", "", "Downtown attack"),
    "steps cleared": ("            Sce_flag_clear(n);\n", "            ;\n", "Downtown attack"),
    "steps start": ("STEPS = 0x600", "STEPS = 0x5F0", "Downtown attack"),
    "steps end": ("STEPS_END = 0x800", "STEPS_END = 0x7F8", "Downtown attack"),
}


def build(tmp_path, source):
    exe = tmp_path / "rescue"
    path = tmp_path / "save_rescue.c"
    path.write_text(source)
    subprocess.run(["gcc", "-std=gnu17", "-DVERSION_PC", "-DNON_MATCHING", "-Iinclude", "-iquote", str(ROOT / "src/pc/features"),
                    "-funsigned-char", "-fno-strict-aliasing", "-fwrapv", "-O1", path, "tests/save_rescue.c", "-o", exe],
                   cwd=ROOT, check=True)
    return subprocess.run([exe], cwd=tmp_path, capture_output=True, text=True)


def test_rescue(tmp_path):
    result = build(tmp_path, (ROOT / FEATURE).read_text())
    assert result.returncode == 0, result.stderr


@pytest.mark.parametrize("name", FAULTS)
def test_planted_fault(tmp_path, name):
    old, new, where = FAULTS[name]
    source = (ROOT / FEATURE).read_text()
    assert source.count(old) == 1
    result = build(tmp_path, source.replace(old, new))
    last = [x for x in result.stderr.splitlines() if x.startswith("save rescue: ") and " is " not in x][-1]
    print(name, "->", result.stderr.splitlines()[-2:])
    assert result.returncode == -6 and last == "save rescue: " + where, result.stderr


# ---- The real game. A person or a brief's MJS job starts this with --play PART, in a checkout
# it may change, after make pc. The parts need nothing from each other: picture (one Continue, timed), mission, more, twins.

# Every pass: the attack's flags, what the player owns and what changed. RESCUE_* in the environment takes one thing out.
OBSERVER = r"""
#include <stdlib.h>
#include "../runtime/kernel.h"
extern u8 Moji_scenario_list[];
static void rescue_watch(void) {
    static u8 flags[256], items[256], list[32];
    static unsigned count;
    static int life, zenny, live, given;
    PL_WORK *who = (PL_WORK *)Player_work;
    const u8 *own = (const u8 *)&who->f4F4;
    const char *hash = getenv("RESCUE_HASH");
    ++count;
    if (hash) {
        const u32 *ram = PS1_P(u32, 0x80000000u);
        unsigned long long sum = 1469598103934665603ull;
        for (int i = 0; i < 0x80000; ++i)
            sum = (sum ^ ram[i]) * 1099511628211ull;
        fprintf(stderr, "\nHASH %u %d.%d %d/%d %016llx %x\n", count, (u8)Game_work[0x50], (u8)Game_work[0x51], Game_work[0], Game_work[1],
                sum, pc_rand_state());
    }
    if (Game_work[0] != 3) return;
    if (!live) {
        live = 1;
        fprintf(stderr, "\nWATCH %u from life=%d zenny=%d\n", count, who->life, Game_zenny[0]);
    }
    /* A planted gift: one item and one story flag more than the player earned. It comes before the comparison, so that it is seen. */
    if (getenv("RESCUE_GIFT") && !given && count >= 26500) {
        given = 1;
        int i = 0x80;
        while (own[i]) ++i;
        ((u8 *)own)[i] = 1;
        Sce_flag_set(0x5FF);
    }
    for (int n = 0; n < 0x700; ++n)
        if ((flags[n >> 3] ^ Sce_flag[n >> 3]) & 0x80 >> n % 8)
            fprintf(stderr, "\nFLAG %u %d.%d %x=%d life=%d zenny=%d\n", count, (u8)Game_work[0x50], (u8)Game_work[0x51], n,
                    !!(Sce_flag[n >> 3] & 0x80 >> n % 8), who->life, Game_zenny[0]);
    for (int i = 0; i < 256; ++i)
        if (items[i] != own[i])
            fprintf(stderr, "\nITEM %u %x %d %d\n", count, i, items[i], own[i]);
    for (int i = 0; i < 32; ++i)
        if (list[i] != Moji_scenario_list[i])
            fprintf(stderr, "\nLIST %u %x %d %d\n", count, i, list[i], Moji_scenario_list[i]);
    if (life != who->life) fprintf(stderr, "\nLIFE %u %d\n", count, who->life);
    if (zenny != Game_zenny[0]) fprintf(stderr, "\nZENNY %u %d\n", count, Game_zenny[0]);
    memcpy(flags, Sce_flag, sizeof flags);
    memcpy(items, own, sizeof items);
    memcpy(list, Moji_scenario_list, sizeof list);
    life = who->life;
    zenny = Game_zenny[0];
}
"""
SWAPS = {
    "src/pc/features/start_menu_save.c": [
        ("static const char *reason(void) {\n", OBSERVER + 'static const char *reason(void) {\n    if (getenv("RESCUE_ANY_SAVE")) return NULL;\n'),
        ("void pc_hook_save_modal(void) {\n", "void pc_hook_save_modal(void) {\n    rescue_watch();\n")],
    FEATURE: [
        ('#include "save_rescue.h"\n', '#include "save_rescue.h"\n#include <stdlib.h>\n'),
        ("    if (!(Game_work[RESTORING] & 1))\n", '    if (!(Game_work[RESTORING] & 1) || getenv("RESCUE_OFF"))\n'),
        ("n < STEPS_END; ++n)", 'n < STEPS_END && !getenv("RESCUE_KEEP_STEPS"); ++n)')],
}


def state(text):
    """What a run ends with: flags below 600 (600 and up are the steps of the scene), items, the list of texts, life and Zenny."""
    flags, items, texts, life, zenny = {}, {}, {}, None, None
    for line in text.splitlines():
        p = line.split()
        if line.startswith("FLAG "):
            n, _, on = p[3].partition("=")
            flags[int(n, 16)] = int(on)
        elif line.startswith("ITEM "):
            items[int(p[2], 16)] = int(p[4])
        elif line.startswith("LIST "):
            texts[int(p[2], 16)] = int(p[4])
        elif line.startswith("LIFE "):
            life = int(p[2])
        elif line.startswith("ZENNY "):
            zenny = int(p[2])
    assert flags and items and life is not None, "nothing was watched"
    return {"flags": {n for n in flags if flags[n] and n < 0x600}, "steps": {n for n in flags if flags[n] and n >= 0x600},
            "items": {i: v for i, v in items.items() if v}, "texts": sorted(v for v in texts.values() if v), "life": life, "zenny": zenny}


def continued(text):
    """The log up to the end of the first pass in the attack's area: what Continue brought back. The title's own scene (1.0) runs before."""
    lines = text.splitlines()
    first = next(x.split()[1] for x in lines if x.startswith("FLAG ") and x.split()[2] == "5.1")
    last = max(i for i, x in enumerate(lines) if x.split()[1:2] == [first] and x.split()[0] in ("FLAG", "ITEM", "LIST", "LIFE", "ZENNY"))
    return "\n".join(lines[:last + 1])


# "The area's opening handler is done": the game itself clears it at every stage start (Stage_enter_selected_area), Continue or not.
STAGE_READY = 0x1FF


def continue_faults(now, was, life):
    """What Continue brought back (NOW) that is not the saved state (WAS) with flag 9 and the steps of the scene taken back. LIFE: what
    the same save brings back without the repair."""
    return [name for name, wrong in (("flag 9 or other flags lost", was["flags"] - now["flags"] != {9, STAGE_READY}), ("flags added", now["flags"] - was["flags"]),
                                     ("steps left", now["steps"]), ("items", now["items"] != was["items"]), ("zenny", now["zenny"] != was["zenny"]),
                                     ("life", now["life"] != life)) if wrong]


def changes(text, *numbers):
    """The passes at which each flag was set or cleared after the player was first placed."""
    return {f"{n:x}": [f"{m[1]}:{m[3]}" for m in re.finditer(r"^FLAG (\d+) \S+ ([0-9a-f]+)=(\d)", text, re.M) if int(m[2], 16) == n]
            for n in numbers}


STEPS = (9, 0x611, 0x620, 0x52D, 0x621, 0x660, 0x59)
# Two places in the area for saves whose state is taken at another pass: the recorded entrance and the middle of the map.
PLACES = ("5634,-1,-1599,2048", "0,-1,0,0")
# The recorded play of config/pc_play_attack_unforged_win.press: START first opens in the attack; every robot is down and the
# item still lies there; START first opens in front of the boss, after the item scene.
MOMENTS = {"first": 9196, "item": 27880, "boss": 31960}


def play(part):
    from concurrent.futures import ThreadPoolExecutor
    import os
    import random
    import shutil
    import sys
    import time
    from types import SimpleNamespace
    sys.path[:0] = [str(ROOT / "tools/pc"), str(ROOT / "tests")]
    import release_check as rc
    import savesum_check
    from test_start_menu_save import CANCEL, SAVE, presses

    cards, work = ROOT / "build/pc/cards", ROOT / "build/pc/rescue"
    work.mkdir(parents=True)
    cards.mkdir(parents=True, exist_ok=True)
    programs = {"plain": work / "pc_game.plain", "watched": work / "pc_game.watched"}

    def make():
        subprocess.run(["ninja", "-f", "build/pc/build.ninja", "-j8", "build/pc/pc_game"], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)

    make()
    shutil.copy2(ROOT / "build/pc/pc_game", programs["plain"])
    kept = {ROOT / name: (ROOT / name).read_text() for name in SWAPS}
    try:
        for name, swaps in SWAPS.items():
            text = kept[ROOT / name]
            for old, new in swaps:
                assert text.count(old) == 1, old
                text = text.replace(old, new)
            (ROOT / name).write_text(text)
        make()
        shutil.copy2(ROOT / "build/pc/pc_game", programs["watched"])
    finally:
        for path, text in kept.items():
            path.write_text(text)

    doc, _ = rc.load(charged=True)
    entries = {e["id"]: e for e in doc["milestones"]}

    def run(name, base, paths, program="watched", env=(), cut=None, extra=(), frames=None, **changed):
        """Entry BASE of the release check under another NAME. CUT leaves out its presses from that pass on. Returns the log and the
        release check's own verdict on the entry (None: all facts)."""
        begin = time.monotonic()
        e = {k: v for k, v in entries[base].items() if k not in changed.get("without", ())}
        e.update(id=name, **{k: v for k, v in changed.items() if k != "without"})
        e.pop("input_sha256", None)
        e.pop("press_count", None)
        if frames:
            e["frames"] = frames
        if cut is not None:
            script = rc.pressscript.format_script(entries[base]["_presses"], min_hold=rc.MIN_HOLD).splitlines()
            keep = [x for x in script if not x.startswith("pass:") or int(re.match(r"pass:(\d+)", x)[1]) < cut]
            e["_presses"] = rc.pressscript.parse_script("\n".join(keep), min_hold=rc.MIN_HOLD)
        a = SimpleNamespace(program=programs[program], cue=None, chd=None, cd_timing="cpu", timeout=1800)
        paths = dict(paths, **({name: cards / (name + ".mcd")} if e.get("card") else {}))
        cmd = [*rc.command(e, a, work, paths), *extra]
        written = rc.written_card(cmd) if e.get("card") else None
        if written:
            paths[name] = written
        done = subprocess.run(cmd, cwd=ROOT, timeout=1500, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", MML_PC_MISSING="abort", **dict(env)))
        text = done.stdout.decode(errors="replace")
        assert not done.returncode, (name, text[-1500:])
        why = rc.judge(e, a, paths, text, done.returncode, work / (name + ".jev")) if cut is None and set(extra) <= {"--save-anywhere"} else "not judged"
        if written:  # under a plain name another run can continue it
            os.replace(written, cards / (name + ".mcd"))
        print(f"== {name}: {time.monotonic() - begin:.0f} s, release check: {why or 'all facts'}", flush=True)
        return text, why

    def flag(card, n):
        return rc_card(card)[0x380 + (n >> 3)] >> (7 - n % 8) & 1

    def rc_card(card):
        return Path(card).read_bytes()[0x2000:]

    def pool(jobs):
        with ThreadPoolExecutor(8) as ex:
            started = {k: ex.submit(f) for k, f in jobs.items()}
            return {k: f.result() for k, f in started.items()}

    # 1. The recorded save in front of the attack.
    text, why = run("card-attack", "card-attack", {}, "plain")
    assert why is None, why
    seed = cards / "card-attack.mcd"

    # 2. What test5 could write: START's own Save in the attack.
    def save(moment):
        source = cards / f"src-{moment}.mcd"
        shutil.copyfile(seed, source)
        start = MOMENTS[moment]
        text, _ = run("save-" + moment, "card-attack-unforged-win", {"card-attack": source}, env={"RESCUE_ANY_SAVE": "1"}, cut=start,
                      frames=start + 5000, without=("card", "checks"), extra=["--save-anywhere", *presses(start, ["START"]),
                      *presses(start + 400, ["DOWN"] * 5 + ["CROSS"], 100), *presses(start + 1300, SAVE + CANCEL)])
        return text, source

    # rc.command mounts a card without writing it. These cards must be written.
    command = rc.command
    rc.command = lambda e, *a, **k: [x for x in command(e, *a, **k) if x != "--card1-scratch" or not e["id"].startswith("save-")]

    def forged(name, stage, entry, pos, cut=9196):
        """The state of pass CUT, in the attack, saved at another place."""
        run(name, "card-attack-unforged-win", {"card-attack": seed}, cut=cut, frames=cut + 10, without=("checks",),
            card=dict(generate=True, at=cut, files=1, chain="copy", stage=stage, entry=entry, pos=pos))
        return cards / (name + ".mcd")

    saved = {}

    def kept_save(moment):
        """The card with the save made at MOMENT, its flags checked."""
        text, source = save(moment)
        packed = "START packing entrance for stage=5 area=1 slot=0"
        assert packed in text, moment
        saved[moment] = state(text[:text.index(packed)])  # the attack goes on after the save
        card = cards / f"late-{moment}.mcd"
        shutil.copyfile(rc.gr.card20_name(source), card)
        assert savesum_check.check_card(card.read_bytes(), "BASLUS-00603-DASH00") == [("BASLUS-00603-DASH00", [])]
        have = {f"{n:x}": flag(card, n) for n in STEPS}
        print("save", moment, "at pass", MOMENTS[moment], "flags", have, flush=True)
        assert have["9"] and not have["59"] and not have["660"]
        assert (have["611"], have["620"], have["52d"]) == {"first": (0, 0, 0), "item": (0, 0, 0), "boss": (1, 1, 1)}[moment], have
        return card

    def won_play():
        return run("won", "card-attack-unforged-win", {"card-attack": seed})

    if part == "picture":
        first = kept_save("first")
        picture = work / "after-continue.png"
        run("picture", "card-attack-unforged-win", {"card-attack": first}, "plain", frames=7000, cut=7000, without=("card", "checks"),
            extra=["--dump-at", "pass:5700", str(picture)])
        assert picture.stat().st_size > 1000
        out = Path(os.environ.get("MJS_INPUTS", work)) / "rescue-out"
        out.mkdir(exist_ok=True)
        shutil.copy(picture, out)
        print("picture in", out, flush=True)
        return
    if part in ("mission", "more"):
        mission_part(SimpleNamespace(**locals()), part == "more")
    else:
        twins_part(SimpleNamespace(**locals()))


def mission_part(g, more):
    """Continue saves made in the attack and play the recorded mission to its end. The first part takes the three saves START made and
    walks on through the opened doors; the other part (MORE) takes saves of other passes and places."""
    bad = []
    made = g.pool({**{m: (lambda m=m: g.kept_save(m)) for m in (("first",) if more else MOMENTS)}, "won": g.won_play})
    recorded, why = made.pop("won")
    late = made
    original = state(recorded)
    assert why is None and {9, 0x59} <= original["flags"] and 0x660 in original["steps"], why
    print("the recorded mission:", changes(recorded, *STEPS), "life", original["life"], "zenny", original["zenny"], flush=True)

    def mission(name, card, **k):
        return g.run("again-" + name, "card-attack-unforged-win", {"card-attack": card}, **k)

    if more:
        # The state of other passes of the attack, saved at other places of the area: the opening scene must not depend on either.
        rng = g.random.Random(1226)
        others = {f"pass{at}": (at, pos) for at, pos in zip(sorted(rng.sample(range(9196, 31960), 4)), PLACES * 2)}
        late.update(g.pool({name: (lambda name=name, at=at, pos=pos: g.forged(name, 5, 1, pos, cut=at)) for name, (at, pos) in others.items()}))
        print("other saves (pass, place):", others, flush=True)
        good, lost = (*others, "any"), ()
        runs = {"any": lambda: mission("any", late["first"], extra=["--save-anywhere"]),
                "gift": lambda: mission("gift", late["first"], env={"RESCUE_GIFT": "1"}),
                **{m: (lambda m=m: mission(m, late[m])) for m in others}}
    else:
        good, lost = tuple(MOMENTS), ("off", "keep")
        runs = {"plain": lambda: mission("plain", late["first"], program="plain"),
                "off": lambda: mission("off", late["first"], env={"RESCUE_OFF": "1"}),
                "keep": lambda: mission("keep", late["boss"], env={"RESCUE_KEEP_STEPS": "1"}),
                **{m: (lambda m=m: mission(m, late[m])) for m in MOMENTS}}
    played = g.pool(runs)
    for name, (text, why) in played.items():
        card = g.cards / f"again-{name}.mcd"
        won = g.flag(card, 0x59) and g.flag(card, 0x660)
        print("MISSION", name, "WON" if won else "NOT WON", "rescued" if "save rescue: stage=5 area=1 flag 9 cleared" in text else "not rescued",
              changes(text, *STEPS) if name != "plain" else "", flush=True)
        if (name in lost) == bool(won):
            bad.append(name)
        if name in (*good, "gift"):
            now = state(text)
            # Nothing given twice, nothing lost.
            differs = [key for key in ("flags", "items", "texts") if now[key] != original[key]]
            if differs != (["flags", "items"] if name == "gift" else []):
                bad.append(f"end state {name}: {differs}")
            for key in original:
                print("  ", key, "as recorded" if now[key] == original[key] else
                      f"now {now[key] if key in ('life', 'zenny') else sorted(set(now[key]) ^ set(original[key]))}"
                      f" recorded {original[key] if key in ('life', 'zenny') else ''}")
            if now["texts"] != original["texts"]:
                print("   texts", now["texts"], original["texts"])
    if more:
        print("not as wanted:", bad, flush=True)
        assert not bad, bad
        print("save rescue: saves of other passes and places can be finished", flush=True)
        return

    # What Continue brought back, before anything is played.
    unrepaired = state(continued(played["off"][0]))
    gone = g.saved["first"]["flags"] - unrepaired["flags"]
    print("CONTINUE without the repair: flags lost", sorted(f"{n:x}" for n in gone), flush=True)
    if gone != {STAGE_READY}:
        bad.append("continue off")
    for name in MOMENTS:
        now, was = state(continued(played[name][0])), g.saved[name]
        faults = continue_faults(now, was, unrepaired["life"])
        print("CONTINUE", name, faults or "as saved, flag 9 and the steps taken back", "life", was["life"], "->", now["life"], "zenny", was["zenny"],
              "->", now["zenny"], len(was["items"]), "items", len(was["flags"]), "flags, lost", sorted(f"{n:x}" for n in was["flags"] - now["flags"]),
              "added", sorted(f"{n:x}" for n in now["flags"] - was["flags"]), "saved steps", sorted(f"{n:x}" for n in was["steps"]), flush=True)
        if faults:
            bad.append(f"continue {name}: {faults}")
    # Planted faults: the run without the repair, and one thing at a time changed in what Continue really brought back.
    now, was = state(continued(played["first"][0])), g.saved["first"]
    item = next(iter(was["items"]))
    planted = {"no repair": (unrepaired, "flag 9 or other flags lost"),
               "a flag lost": (dict(now, flags=now["flags"] - {min(now["flags"])}), "flag 9 or other flags lost"),
               "a flag added": (dict(now, flags=now["flags"] | {0x59}), "flags added"), "a step left": (dict(now, steps={0x611}), "steps left"),
               "an item lost": (dict(now, items={i: v for i, v in now["items"].items() if i != item}), "items"),
               "an item twice": (dict(now, items=now["items"] | {item: now["items"].get(item, 0) + 1}), "items"),
               "zenny": (dict(now, zenny=(now["zenny"] or 0) + 1), "zenny"), "life": (dict(now, life=now["life"] - 1), "life")}
    for name, (fault, want) in planted.items():
        found = continue_faults(fault, was, unrepaired["life"])
        print("PLANTED", name, "->", found, flush=True)
        if want not in found or (name != "no repair" and found != [want]):
            bad.append("planted " + name)

    # 4. The doors open: the recorded play goes on from the won card into City Hall.
    def city_hall(name, card):
        text, why = g.run(name, "route-cityhall_raid", {"card-attack-unforged-win": card}, "plain")
        return [(v["stage"], v["area"]) for v in g.rc.stage_visits(text)], why

    doors = g.pool({m: (lambda m=m: city_hall("hall-" + m, g.cards / f"again-{m}.mcd")) for m in (*MOMENTS, "off")})
    print("places visited after the win:", doors, flush=True)
    for m, (visits, _) in doors.items():
        if ((6, 2) in visits) == (m == "off"):
            bad.append("doors " + m)
    print("not as wanted:", bad, flush=True)
    assert not bad, bad
    print("save rescue: every save START made can be finished", flush=True)


def twins_part(g):
    """The same random presses with and without the repair, compared on every pass."""
    bad = []
    made = g.pool({"first": lambda: g.kept_save("first"), "won": g.won_play,
                   "other-area": lambda: g.forged("other-area", 5, 0, "5654,-1,-1408,2048"),
                   "other-stage": lambda: g.forged("other-stage", 6, 1, "0,-1,-140,0")})
    assert made["won"][1] is None, made["won"][1]

    def twin(name, card, seed_):
        rng = g.random.Random(seed_)
        keys = "UP DOWN LEFT RIGHT CROSS SQUARE CIRCLE TRIANGLE START L1 R1".split()
        at, moves = 5300, []
        while at < 8300:
            moves += ["--press", f"pass:{at}", rng.choice(keys)]
            at += rng.randrange(20, 90)
        rows = []
        for off in (False, True):
            env = {"RESCUE_HASH": "1", **({"RESCUE_OFF": "1"} if off else {})}
            text, _ = g.run(f"twin-{name}-{seed_}-{'off' if off else 'on'}", "card-attack-unforged-win", {"card-attack": card}, env=env, cut=0,
                          frames=8500, without=("card", "checks"), extra=[*moves, "--save-anywhere"])
            rows.append([x.split()[1:] for x in text.splitlines() if x.startswith("HASH ")])
        first = next((i for i, (a, b) in enumerate(zip(*rows)) if a != b), None)
        in_play = [r for r in rows[0] if r[2].startswith("3/")]
        print("TWIN", name, "seed", seed_, "passes", len(rows[0]), len(rows[1]), "in play", len(in_play), "at", sorted({r[1] for r in in_play}),
              "equal" if first is None and len(rows[0]) == len(rows[1]) else f"first different {rows[0][first]} {rows[1][first]}", flush=True)
        assert len(rows[0]) == len(rows[1]) and len(in_play) > 2000
        return first is None

    twins = g.pool({(name, s): (lambda name=name, card=card, s=s: twin(name, card, s))
                  for name, card in (("before", g.seed), ("won", g.cards / "won.mcd"), ("other-area", g.cards / "other-area.mcd"),
                                     ("other-stage", g.cards / "other-stage.mcd"), ("rescued", made["first"]))
                  for s in ((1, 2) if name != "rescued" else (1,))})
    for (name, s), same in twins.items():
        if same == (name == "rescued"):
            bad.append(f"twin {name} {s}")

    assert not bad, bad
    print("save rescue: twins equal", flush=True)


if __name__ == "__main__":
    import sys
    assert len(sys.argv) == 3 and sys.argv[1] == "--play" and sys.argv[2] in ("picture", "mission", "more", "twins"), __doc__
    play(sys.argv[2])
