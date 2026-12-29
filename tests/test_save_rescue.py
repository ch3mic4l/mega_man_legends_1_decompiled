"""Saves that 2.0-test5 made in the middle of four fights can be finished after Continue."""
from concurrent.futures import ThreadPoolExecutor
import functools
import hashlib
import os
from pathlib import Path
import random
import re
import shutil
import subprocess
import sys
import time
from types import SimpleNamespace

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools/pc"), str(ROOT / "tests")]
import mcd_inspect  # noqa: E402
import release_check as rc  # noqa: E402
import savesum_check  # noqa: E402
from test_start_menu_save import CANCEL, SAVE, presses  # noqa: E402

FEATURE = "src/pc/features/save_rescue.c"
CALL = "    int again = pc_save_rescue();\n"

# Planted fault: what the save it breaks is called in tests/save_rescue.c.
FAULTS = {
    "whole row": ("    {5, 1, RESTART, 9, 0x59},", "", "Downtown attack"),
    "Continue only": ("!(Game_work[RESTORING] & 1)", "0", "walking in"),
    "stage": ("(u8)Game_work[STAGE] != missions[i].stage || ", "", "other area"),
    "stage or later": ("!= missions[i].stage", "< missions[i].stage", "other stage"),
    "stage or earlier": ("!= missions[i].stage", "> missions[i].stage", "other area"),
    "area": (" || (u8)Game_work[AREA] != missions[i].area", "", "other area"),
    "area or later": ("!= missions[i].area", "< missions[i].area", "other area above"),
    "area or earlier": ("!= missions[i].area", "> missions[i].area", "other area"),
    "begun": ("!Sce_flag_test(missions[i].begun) || ", "", "attack neither begun nor won"),
    "won": (" || Sce_flag_test(missions[i].won)", "", "attack won"),
    "flag taken back": ("        Sce_flag_clear(missions[i].begun);\n", "", "Downtown attack"),
    "steps cleared": ("            Sce_flag_clear(n);\n", "            ;\n", "Downtown attack"),
    "steps start": ("STEPS = 0x600", "STEPS = 0x5F0", "Downtown attack"),
    "steps end": ("STEPS_END = 0x800", "STEPS_END = 0x7F8", "Downtown attack"),
    "raid row": ("    {6, 2, RESTART, 0x626, 0x640},", "", "City Hall raid, last machine falls"),
    "raid begun": ("0x626, 0x640", "0x622, 0x640", "City Hall raid, last machine falls"),
    "raid won": ("0x626, 0x640", "0x626, 0x641", "raid won"),
    "raid area": ("{6, 2, RESTART", "{6, 4, RESTART", "City Hall raid, last machine falls"),
    "Woods row": ("    {ANYWHERE, 0, WIN, 0x26, 0x10},", "", "Woods, boss dead"),
    "Woods fight again": ("{ANYWHERE, 0, WIN", "{ANYWHERE, 0, RESTART", "Woods, boss dead"),
    "Woods only where the boss fell": ("{ANYWHERE, 0, WIN", "{0xA, 0, WIN", "Woods, saved again anywhere"),
    "Woods only with the step": ("WIN, 0x26", "WIN, 0x604", "Woods, boss dead"),
    "Woods without flag 26": ("!Sce_flag_test(missions[i].begun) || ", "(missions[i].stage != ANYWHERE && !Sce_flag_test(missions[i].begun)) || ", "before the Woods"),
    "Woods with another flag than 26": ("WIN, 0x26", "WIN, 0x100", "Woods, boss dead"),
    "Woods with another flag than 10": ("0x26, 0x10}", "0x26, 0x13}", "attack won"),
    "Woods won twice": (" || Sce_flag_test(missions[i].won)", " || (missions[i].stage != ANYWHERE && Sce_flag_test(missions[i].won))", "attack won"),
    "Woods win not given": ("            Sce_flag_set(missions[i].won);\n", "", "Woods, boss dead"),
    "Uptown row": ("    {0x19, 0, RESTART, 0x34, 0x52},", "", "Uptown fight"),
    "Uptown given": ("{0x19, 0, RESTART", "{0x19, 0, WIN", "Uptown fight"),
    "Uptown begun": ("0x34, 0x52", "0x35, 0x52", "Uptown fight"),
    "Uptown won": ("0x34, 0x52", "0x34, 0x53", "Uptown fight"),
    "Uptown doors shut": ("                Stage_choice_set(UPTOWN, uptown_doors[n], AS_ON_DISC);\n", "                ;\n", "Uptown fight"),
    "Uptown one door shut": ("0x26, 0x27}", "0x26}", "Uptown fight"),
    "Uptown wrong cell": ("{0x1B, ", "{0x1A, ", "Uptown fight"),
    "Uptown doors broken": ("AS_ON_DISC = 3", "AS_ON_DISC = 0", "Uptown fight"),
    "Uptown doors in every fight": ("        if (missions[i].stage == UPTOWN)\n", "", "Downtown attack"),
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
# it may change, after make pc. The parts need nothing from each other: picture (one Continue, timed), item (the save before the item
# scene and the control without the repair), mission (item and two more saves), more, twins; raid, woods, uptown (the three other fights).

# Every pass: the attack's flags, what the player owns and what changed. HAVE says for each channel what there is now (how many, or the
# value): on the first pass in play and after each change, so an empty channel speaks too. HERE says where the player is and his life, on
# the first pass in a place and on every 60th pass: a run that ended early stops saying it. RESCUE_* in the environment takes one thing out.
OBSERVER = r"""
#include <stdlib.h>
#include "../runtime/kernel.h"
extern u8 Moji_scenario_list[];
static void rescue_have(unsigned count, const char *channel, int value, int say) {
    if (say) fprintf(stderr, "\nHAVE %u %s %d\n", count, channel, value);
}
static void rescue_watch(void) {
    static u8 flags[256], items[256], list[32];
    static unsigned count;
    static int life, zenny, live, given, here, most;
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
    int first = !live, on = 0, owned = 0, listed = 0;
    if (first) {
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
    /* The player cannot die: life never falls below the most there was. Each pass that would have cost life says so. */
    if (getenv("RESCUE_LIFE")) {
        if (who->life < most) {
            fprintf(stderr, "\nHELD %u %d\n", count, who->life);
            who->life = most;
        }
        most = who->life;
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
    for (int n = 0; n < 0x700; ++n) on += !!(Sce_flag[n >> 3] & 0x80 >> n % 8);
    for (int i = 0; i < 256; ++i) owned += !!own[i];
    for (int i = 0; i < 32; ++i) listed += !!Moji_scenario_list[i];
    rescue_have(count, "FLAG", on, first || memcmp(flags, Sce_flag, 0x700 / 8));
    rescue_have(count, "ITEM", owned, first || memcmp(items, own, sizeof items));
    rescue_have(count, "LIST", listed, first || memcmp(list, Moji_scenario_list, sizeof list));
    rescue_have(count, "LIFE", who->life, first || life != who->life);
    rescue_have(count, "ZENNY", Game_zenny[0], first || zenny != Game_zenny[0]);
    int place = (u8)Game_work[0x50] << 8 | (u8)Game_work[0x51];
    if (first || place != here || count % 60 == 0)
        fprintf(stderr, "\nHERE %u %d.%d %d\n", count, place >> 8, place & 255, who->life);
    here = place;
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


CHANNELS = ("FLAG", "ITEM", "LIST", "LIFE", "ZENNY")


def state(text):
    """What a run ends with: flags below 600 (600 and up are the steps of the scene), items, the list of texts, life and Zenny. Each
    channel must have spoken, and what its changes add up to must be what the observer last counted there."""
    flags, items, texts, life, zenny, have = {}, {}, {}, 0, 0, {}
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
        elif line.startswith("HAVE "):
            have[p[2]] = int(p[3])
    silent = [c for c in CHANNELS if c not in have]
    assert not silent, f"not watched: {silent}"
    found = dict(zip(CHANNELS, (sum(flags.values()), sum(map(bool, items.values())), sum(map(bool, texts.values())), life, zenny)))
    assert found == have, f"changes add up to {found}, there is {have}"
    return {"flags": {n for n in flags if flags[n] and n < 0x600}, "steps": {n for n in flags if flags[n] and n >= 0x600},
            "items": {i: v for i, v in items.items() if v}, "texts": sorted(v for v in texts.values() if v), "life": life, "zenny": zenny}


def continued(text, place="5.1"):
    """The log up to the end of the first pass in the fight's area: what Continue brought back. The title's own scene (1.0) runs before."""
    lines = text.splitlines()
    first = next((x.split()[1] for x in lines if x.startswith("FLAG ") and x.split()[2] == place), None)
    assert first, "never in the attack's area"
    last = max(i for i, x in enumerate(lines) if x.split()[1:2] == [first] and x.split()[0] in (*CHANNELS, "HAVE"))
    return "\n".join(lines[:last + 1])


def seen(text):
    """Where the player was seen: (pass, place, life, the flags set then), in the order of the log."""
    flags, out = set(), []
    for line in text.splitlines():
        p = line.split()
        if line.startswith("FLAG "):
            n, _, on = p[3].partition("=")
            (flags.add if on == "1" else flags.discard)(int(n, 16))
        elif line.startswith("HERE "):
            out.append((int(p[1]), p[2], int(p[3]), frozenset(flags)))
    return out


def restored_faults(now, was, lost=(), gained=()):
    """What Continue brought back (NOW) that is not the saved state (WAS) with the flags LOST and GAINED. Life and shots, which every
    Continue fills, are not compared, and STAGE_READY may be there or not."""
    before, after = ({*s["flags"], *s["steps"]} - {STAGE_READY} for s in (was, now))
    owned = [{i: v for i, v in s["items"].items() if i not in REFILLED} for s in (was, now)]
    return [name for name, wrong in (("flags", after != before - {*lost} | {*gained}), ("items", owned[0] != owned[1]), ("zenny", was["zenny"] != now["zenny"])) if wrong]


def control_faults(text, was, place, goal, after, has, hasnt, lost=()):
    """Why TEXT, a run that must not win, shows nothing: it has to bring back the save (its state WAS, in PLACE, without the flags LOST), and
    the player has to be seen alive in GOAL (None: anywhere) at pass AFTER or later, where the repaired run had won, with the flags HAS and
    without HASNT, after no death and no loss of HAS on the way."""
    try:
        faults = restored_faults(state(continued(text, place)), was, lost)
    except AssertionError as e:
        return [f"no Continue: {e}"]
    if faults:
        return [f"another state after Continue: {faults}"]
    way = seen(text)
    way = way[next((i for i, w in enumerate(way) if w[1] == place), len(way)):]
    for number, where, life, flags in way:
        if life <= 0:
            return [f"dead in {where} at pass {number}"]
        if missing := {*has} - flags:
            return [f"flags {sorted(f'{n:x}' for n in missing)} gone in {where} at pass {number}"]
        if goal in (None, where) and number >= after:
            return [f"flags {sorted(f'{n:x}' for n in flags & {*hasnt})} set in {goal}"] if flags & {*hasnt} else []
    return [f"not seen in {goal or 'play'} at pass {after} or later, last {way[-1][:3] if way else None}"]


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


def build_programs(root, work):
    """The program as shipped (plain) and with SWAPS (watched), copied to WORK. The sources are put back, also when a build fails."""
    def make(name):
        subprocess.run(["ninja", "-f", "build/pc/build.ninja", "-j8", "build/pc/pc_game"], cwd=root, check=True, stdout=subprocess.DEVNULL)
        return Path(shutil.copy2(root / "build/pc/pc_game", work / f"pc_game.{name}"))

    programs = {"plain": make("plain")}
    kept = {root / name: (root / name).read_text() for name in SWAPS}
    try:
        for name, swaps in SWAPS.items():
            text = kept[root / name]
            for old, new in swaps:
                assert text.count(old) == 1, old
                text = text.replace(old, new)
            (root / name).write_text(text)
        programs["watched"] = make("watched")
    finally:
        for path, text in kept.items():
            path.write_text(text)
    return programs


@functools.cache
def entries():
    """The release check's entries by name. Read once: it takes many seconds. Plays.run changes copies only."""
    return {e["id"]: e for e in rc.load(charged=True)[0]["milestones"]}


def played(rows, place):
    """What the HASH lines ROWS show of the save Continue loads in PLACE: the index of the first pass there, the passes in play from then on and
    how many of them in PLACE, and why it is no such play (None: it is). The title is played too, in 1.0, and New Game begins in 0.0:
    nothing there counts, nor anything after the player is back there."""
    title = "0.0", "1.0"
    first = next((r for r in rows if r[2].startswith("3/") and r[1] != "1.0"), None)
    if first is None or first[1] != place:
        return None, 0, 0, f"Continue did not reach {place}: " + (f"play begins in {first[1]}" if first else "never in play after the title")
    start = next(i for i, r in enumerate(rows) if r[1] == place)
    end = next((i for i in range(start, len(rows)) if rows[i][1] in title), len(rows))
    play = [r[1] for r in rows[start:end] if r[2].startswith("3/")]
    return start, len(play), play.count(place), None


class Plays:
    """Plays of release check entries by PROGRAMS, with their cards in CARDS and their scripts in WORK."""
    limit = 1500  # seconds for one play

    def __init__(self, programs, cards, work):
        self.programs, self.cards, self.work = programs, cards, work
        self.entries = entries()
        self.seed = cards / "card-attack.mcd"
        self.saved = {}

    def run(self, name, base, paths, program="watched", env=(), cut=None, extra=(), frames=None, **changed):
        """Entry BASE of the release check under another NAME. CUT leaves out its presses from that pass on. Returns the log and the
        release check's own verdict on the entry (None: all facts)."""
        begin = time.monotonic()
        e = {k: v for k, v in self.entries[base].items() if k not in changed.get("without", ())}
        e.update(id=name, **{k: v for k, v in changed.items() if k != "without"})
        e.pop("input_sha256", None)
        e.pop("press_count", None)
        if frames:
            e["frames"] = frames
        if cut is not None:
            script = rc.pressscript.format_script(self.entries[base]["_presses"], min_hold=rc.MIN_HOLD).splitlines()
            keep = [x for x in script if not x.startswith("pass:") or int(re.match(r"pass:(\d+)", x)[1]) < cut]
            e["_presses"] = rc.pressscript.parse_script("\n".join(keep), min_hold=rc.MIN_HOLD)
        a = SimpleNamespace(program=self.programs[program], cue=None, chd=None, cd_timing="cpu", timeout=1800)
        paths = dict(paths, **({name: self.cards / (name + ".mcd")} if e.get("card") else {}))
        cmd = [*rc.command(e, a, self.work, paths), *extra]
        if name.startswith("save-"):  # rc.command mounts a card without writing it: these cards must be written
            cmd.remove("--card1-scratch")
        done = subprocess.run(cmd, cwd=ROOT, timeout=self.limit, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", MML_PC_MISSING="abort", **dict(env)))
        text = done.stdout.decode(errors="replace")
        assert not done.returncode, f"{name}: exit {done.returncode}: {text[-1500:]}"
        why = rc.judge(e, a, paths, text, done.returncode, self.work / (name + ".jev")) if cut is None and "_presses" not in changed and set(extra) <= {"--save-anywhere"} else "not judged"
        assert not e.get("card") or paths[name].is_file(), f"{name}: no card was written"
        (self.work / (name + ".log")).write_text(text)  # kept, so that a finding can be looked into
        print(f"== {name}: {time.monotonic() - begin:.0f} s, release check: {why or 'all facts'}", flush=True)
        return text, why

    def flag(self, card, n):
        return Path(card).read_bytes()[0x2000 + 0x380 + (n >> 3)] >> (7 - n % 8) & 1

    def pool(self, jobs):
        with ThreadPoolExecutor(8) as ex:
            started = {k: ex.submit(f) for k, f in jobs.items()}
            return {k: f.result() for k, f in started.items()}

    def attack_card(self):
        """The recorded save in front of the attack."""
        _, why = self.run("card-attack", "card-attack", {}, "plain")
        assert why is None, f"card-attack: {why}"

    def kept_save(self, moment):
        """The card with the save START made at MOMENT, as test5 could write it, its flags checked."""
        source, start = self.cards / f"src-{moment}.mcd", MOMENTS[moment]
        shutil.copyfile(self.seed, source)
        text, _ = self.run("save-" + moment, "card-attack-unforged-win", {"card-attack": source}, env={"RESCUE_ANY_SAVE": "1"}, cut=start,
                           frames=start + 5000, without=("card", "checks"), extra=["--save-anywhere", *presses(start, ["START"]),
                           *presses(start + 400, ["DOWN"] * 5 + ["CROSS"], 100), *presses(start + 1300, SAVE + CANCEL)])
        packed = "START packing entrance for stage=5 area=1 slot=0"
        assert packed in text, f"{moment}: START saved nothing in the attack"
        self.saved[moment] = state(text[:text.index(packed)])  # the attack goes on after the save
        written, card = Path(rc.gr.card20_name(source)), self.cards / f"late-{moment}.mcd"
        assert written.is_file(), f"{moment}: no card was written"
        shutil.copyfile(written, card)
        wrong = savesum_check.check_card(card.read_bytes(), "BASLUS-00603-DASH00")
        assert wrong == [("BASLUS-00603-DASH00", [])], f"{moment}: the save is damaged: {wrong}"
        have = {f"{n:x}": self.flag(card, n) for n in STEPS}
        print("save", moment, "at pass", MOMENTS[moment], "flags", have, flush=True)
        assert have["9"] and not have["59"] and not have["660"], f"{moment}: not a save of the attack: {have}"
        assert (have["611"], have["620"], have["52d"]) == {"first": (0, 0, 0), "item": (0, 0, 0), "boss": (1, 1, 1)}[moment], f"{moment}: another moment: {have}"
        return card

    def fight_save(self, fight, moment, seed):
        return fight_save(self, fight, moment, seed)

    def forged(self, name, stage, entry, pos, cut=9196):
        """The state of pass CUT, in the attack, saved at another place."""
        self.run(name, "card-attack-unforged-win", {"card-attack": self.seed}, cut=cut, frames=cut + 10, without=("checks",),
                 card=dict(generate=True, at=cut, files=1, chain="copy", stage=stage, entry=entry, pos=pos))
        return self.cards / (name + ".mcd")

    def won_play(self):
        text, why = self.run("won", "card-attack-unforged-win", {"card-attack": self.seed})
        assert why is None, f"the recorded play: {why}"
        return text

    def twin(self, name, card, seed, place, until=8300):
        """Whether the same random presses, up to pass UNTIL, give the same passes with and without the repair. Both sides have to play the
        save, which stands in PLACE."""
        rng = random.Random(seed)
        keys = "UP DOWN LEFT RIGHT CROSS SQUARE CIRCLE TRIANGLE START L1 R1".split()
        at, moves = 5300, []
        while at < until:
            moves += ["--press", f"pass:{at}", rng.choice(keys)]
            at += rng.randrange(20, 90)
        rows = []
        for off in (False, True):
            env = {"RESCUE_HASH": "1", **({"RESCUE_OFF": "1"} if off else {})}
            text, _ = self.run(f"twin-{name}-{seed}-{'off' if off else 'on'}", "card-attack-unforged-win", {"card-attack": card}, env=env, cut=0,
                               frames=until + 200, without=("card", "checks"), extra=[*moves, "--save-anywhere"])
            rows.append([x.split()[1:] for x in text.splitlines() if x.startswith("HASH ")])
        assert len(rows[0]) == len(rows[1]), f"twin {name} {seed}: {len(rows[0])} and {len(rows[1])} passes"
        plays = [played(side, place) for side in rows]
        for which, (_, count, there, why) in zip(("on", "off"), plays):
            assert not why, f"twin {name} {seed} {which}: {why}"
            assert count > 2000, f"twin {name} {seed} {which}: only {count} passes in play after Continue"
            assert there > 500, f"twin {name} {seed} {which}: only {there} passes in play in {place}"
        first = next((i for i, (a, b) in enumerate(zip(*rows)) if a != b), None)
        assert first is None or first >= plays[0][0], f"twin {name} {seed}: different before Continue: {rows[0][first]} {rows[1][first]}"
        print("TWIN", name, "seed", seed, "passes", len(rows[0]), len(rows[1]), "in play after Continue (on, off)", [p[1] for p in plays], "in", place, [p[2] for p in plays],
              "equal" if first is None else f"first different {rows[0][first]} {rows[1][first]}", flush=True)
        return first is None


# ---- The three other fights, a part each. Every save is made by START in the recorded play, at a pass where 2.0-test5.1 offered Save, and
# won after Continue by the presses in tests/data/save_rescue. The same presses without the repair are the control: the player has to be seen
# in the fight, alive and still stuck, when the repaired run has won.
# OPEN: this save is not stuck. Not all three small machines are shot (622 is clear), so the raid can still be won without the repair, which
# begins it again all the same. Its unrepaired run has to show that: it goes on as saved, does not begin again, and wins. The presses are
# those of the repaired run and the player would die of them at pass 12060, so there he cannot die (RESCUE_LIFE). That the raid can be lost
# for good is shown by the other save alone.
# SAVES: name -> (pass of START, presses up to it when they are not the recorded ones, presses of the win).
# WON: the flags the player reaches. BACK and GIVEN: the flags below 600 Continue takes back and sets. OTHER: what may differ from the
# recorded play at the end, because it hangs on how the player fights: shots left and flag 2E1 (it follows step 629 of the raid).
# BEFORE: the place of the recorded save before the fight.
# GOAL and STUCK: where the control must be seen when the repaired run has won, and the flags of the fight it must still have there.
# MISSED: what the recorded play has and the repaired save has not. In the Woods these are two scenes the player does not see: the talk
# after the fight (395) and the Bonnes' scene on the way to City Hall (19, 396). The fight's own visit alone starts them.
FIGHT_PRESSES = ROOT / "tests/data/save_rescue"
SHOTS = {0xE, 0x5E}
# Shots Continue may fill: byte 6 of a weapon's 8-byte row (camera.c, slot charge). In Uptown the player owns one weapon more, row 8,
# and has shot it empty. Only here: at the end its shots are held to the recorded play.
REFILLED = SHOTS | {0x46}
FIGHTS = {
    "raid": dict(link="route-cityhall_raid", before="5.1", place=(6, 2), says="flag 626 cleared", have=(0x626,), won=(0x640, 0x641, 0x630, 0x2C), back=set(), given=set(),
                 keep_steps=False, other={0x2E1}, missed=set(), goal="6.2", stuck=(0x626,), saves={"lost": (20959, "raid-to-save", "raid-lost"), "late": (30456, None, "raid-late")},
                 open={"late"}),
    "woods": dict(link="card-earned-woods-license", before="10.0", place=(10, 0), says="flag 10 set", have=(0x26, 0x604), won=(0x10, 0x13), back=set(), given={0x10},
                  keep_steps=True, other=set(), missed={0x19, 0x395, 0x396}, goal="6.4", stuck=(0x26,), saves={"kill": (34404, None, "woods")}),
    "uptown": dict(link="card-lake-earned-mb-uptown-win", before="25.3", place=(25, 0), says="flag 34 cleared", have=(0x34,), won=(0x34, 0x52), back={0x34}, given=set(),
                   keep_steps=False, other=set(), missed=set(), goal="25.0", stuck=(0x34,), saves={"first": (29716, None, "uptown"), "late": (29825, None, "uptown")}),
}


def control(name, text, was, place, goal, after, has, hasnt, lost=()):
    """control_faults as findings of the part, printed. AFTER None: the repaired run did not win either, so nothing can be shown."""
    faults = ["the repaired run has no win to wait for"] if after is None else control_faults(text, was, place, goal, after, has, hasnt, lost)
    print("CONTROL", name, faults or f"seen alive in {goal} at pass {after} or later, not won", "last seen", [w[:3] for w in seen(text)[-1:]], flush=True)
    return [f"control {name}: {x}" for x in faults]


def open_control(name, text, was, place, f):
    """The unrepaired run of a save that is not stuck: it brings back the save, the fight does not begin again, and the player, never dead
    and never without the fight's flags, is seen after the win."""
    won, again = came_at(text, place, f["won"][-1]), [f"{n:x}" for n in f["have"] if came_at(text, place, n) is not None]
    faults = [f"began again: {again}"] if again else ["it never won"] if won is None else control_faults(text, was, place, None, won, f["stuck"], ())
    print("CONTROL", name, faults or f"goes on as saved and wins at pass {won}, life kept in {len(re.findall(r'^HELD ', text, re.M))} passes", "last seen",
          [w[:3] for w in seen(text)[-1:]], flush=True)
    return [f"control {name}: {x}" for x in faults]


def fight_presses(name):
    return rc.pressscript.parse_script((FIGHT_PRESSES / f"{name}.press").read_text(), min_hold=rc.MIN_HOLD)


def came_at(text, place, n):
    """The pass in which flag N came, after the first pass in PLACE (what the save itself has is there on that pass). None: it never came."""
    lines = text.splitlines()
    start = next((int(x.split()[1]) for x in lines if x.startswith("FLAG ") and x.split()[2] == place), None)
    if start is None:
        return None
    return next((int(x.split()[1]) for x in lines if x.startswith("FLAG ") and x.split()[3] == f"{n:x}=1" and int(x.split()[1]) > start), None)


def until(text, place, n):
    """The log up to the end of the pass in which flag N came. None: it never came."""
    lines, at = text.splitlines(), came_at(text, place, n)
    if at is None:
        return None
    return "\n".join(lines[:1 + max(i for i, x in enumerate(lines) if x.split()[1:2] == [str(at)] and x.split()[0] in (*CHANNELS, "HAVE"))])


def last_frame(presses):
    return max(int(p["spec"].partition(":")[2]) for p in presses if p["spec"].startswith("pass:")) + 600


def start_save(g, name, link, source, at, place, env, cut=None, **changed):
    """START's Save at pass AT of LINK played from the card SOURCE. The card written, the state it was written in, and the log."""
    text, _ = g.run("save-" + name, link, {g.entries[link]["start"]: source}, env=env, cut=cut, frames=at + 5000, without=("card", "checks"),
                    extra=["--save-anywhere", *presses(at, ["START"]), *presses(at + 400, ["DOWN"] * 5 + ["CROSS"], 100), *presses(at + 1300, SAVE + CANCEL)], **changed)
    packed = "START packing entrance for stage={} area={} slot=0".format(*place)
    assert packed in text, f"{name}: START saved nothing in the fight"
    was = state(text[:text.index(packed)])
    written, card = Path(rc.gr.card20_name(source)), g.cards / f"old-{name}.mcd"
    assert written.is_file(), f"{name}: no card was written"
    shutil.copyfile(written, card)
    wrong = savesum_check.check_card(card.read_bytes(), "BASLUS-00603-DASH00")
    assert wrong == [("BASLUS-00603-DASH00", [])], f"{name}: the save is damaged: {wrong}"
    return card, was, text


def fight_save(g, fight, moment, seed):
    """The card START wrote at the pass of MOMENT, and the state it was written in."""
    f, name = FIGHTS[fight], f"{fight}-{moment}"
    at, before, _ = f["saves"][moment]
    source = g.cards / f"src-{name}.mcd"
    shutil.copyfile(seed, source)
    changed = {"_presses": fight_presses(before)} if before else {}
    card, was, _ = start_save(g, name, f["link"], source, at, f["place"], {"RESCUE_ANY_SAVE": "1"}, None if before else at, **changed)
    begun, won = [bool(g.flag(card, n)) for n in f["have"]], g.flag(card, FIGHT_END[fight])
    print("save", name, "at pass", at, "sha256", hashlib.sha256(card.read_bytes()).hexdigest(), "steps", sorted(f"{n:x}" for n in was["steps"]), flush=True)
    assert all(begun) and not won, f"{name}: not a save of the fight"
    if name == "raid-lost":  # these two make the raid impossible to win
        assert g.flag(card, 0x622) and not g.flag(card, 0x640), f"{name}: the raid could still be won"
    return card, was


FIGHT_END = {"raid": 0x640, "woods": 0x10, "uptown": 0x52}


def fight_continue_faults(fight, now, was, unrepaired):
    """What Continue brought back (NOW) that is not the saved state with the fight's own flags taken back or given. Every Continue fills
    life and shots, so those two are held to what the same save brings back without the repair (UNREPAIRED)."""
    f = FIGHTS[fight]
    items = {i: v for i, v in {**was["items"], **{i: unrepaired["items"].get(i, 0) for i in REFILLED}}.items() if v}
    return [name for name, wrong in (("flags lost", was["flags"] - now["flags"] - {STAGE_READY} != f["back"]), ("flags added", now["flags"] - was["flags"] != f["given"]),
                                     ("steps", now["steps"] != (was["steps"] if f["keep_steps"] else set())), ("items", now["items"] != items),
                                     ("zenny", now["zenny"] != was["zenny"]), ("life", now["life"] != unrepaired["life"])) if wrong]


def fight_end_faults(fight, now, recorded):
    """What the player has at the win that the recorded play has not, or the other way round."""
    other, missed = FIGHTS[fight]["other"], FIGHTS[fight]["missed"]
    owned = [{i: v for i, v in s["items"].items() if i not in SHOTS} for s in (now, recorded)]
    return [name for name, wrong in (("flags", now["flags"] - recorded["flags"] - other or recorded["flags"] - now["flags"] - other != missed), ("items", owned[0] != owned[1]),
                                     ("texts", now["texts"] != recorded["texts"])) if wrong]


def seeds(g, last):
    """The recorded play from New Game up to the card LAST, every card judged by the release check."""
    route = [last]
    while (before := g.entries[route[0]].get("start", "new_game")) != "new_game":
        route.insert(0, before)
    for name in route:
        start = g.entries[name].get("start", "new_game")
        _, why = g.run(name, name, {} if start == "new_game" else {start: g.cards / f"{start}.mcd"}, "plain")
        assert why is None, f"{name}: {why}"


def fight_part(g, fight):
    """Continue, win and compare each old save of FIGHT, and a twin on the save before the fight. The control without the repair never
    wins, but for the raid's late save: that one is not stuck, and its control has to win (open_control)."""
    bad, fights = [], {fight: FIGHTS[fight]}
    seeds(g, g.entries[FIGHTS[fight]["link"]]["start"])
    seed = {k: g.cards / (g.entries[f["link"]]["start"] + ".mcd") for k, f in fights.items()}
    names = [(k, m) for k, f in fights.items() for m in f["saves"]]
    made = g.pool({**{(k, m): (lambda k=k, m=m: g.fight_save(k, m, seed[k])) for k, m in names},
                   **{k: (lambda k=k, f=f: g.run("recorded-" + k, f["link"], {g.entries[f["link"]]["start"]: seed[k]})) for k, f in fights.items()}})
    for k in fights:
        assert made[k][1] is None, f"the recorded {k}: {made[k][1]}"

    def won(k, m, kind):
        rows, off = fight_presses(FIGHTS[k]["saves"][m][2]), kind == "-off"
        env = {**({"RESCUE_OFF": "1"} if off else {}), **({"RESCUE_LIFE": "1"} if off and m in FIGHTS[k].get("open", ()) else {})}
        # Uptown's win also leaves a card, from which the recorded play goes on.
        card = {"card": dict(generate=True, at=last_frame(rows) - 20, files=1, chain="copy")} if k == "uptown" else {}
        return g.run(f"win-{k}-{m}{kind}", FIGHTS[k]["link"], {g.entries[FIGHTS[k]["link"]]["start"]: made[k, m][0]}, _presses=rows,
                     env=env, frames=last_frame(rows), without=("checks",) if card else ("card", "checks"), **card)[0]

    played = g.pool({(k, m, kind): (lambda k=k, m=m, kind=kind: won(k, m, kind)) for k, m in names for kind in ("", "-off")})
    for k, m in names:
        f, was = FIGHTS[k], made[k, m][1]
        place, end = "{}.{}".format(*f["place"]), f["won"][-1]
        on, off, is_open = played[k, m, ""], played[k, m, "-off"], m in f.get("open", ())
        says = "save rescue: stage={} area={} {}".format(*f["place"], f["says"])
        for text, repaired in ((on, True), (off, False)):
            came = {f"{n:x}": until(text, place, n) is not None for n in f["won"]}
            print("FIGHT", k, m, "with" if repaired else "without", "the repair:", changes(text, *f["have"], *f["won"]), "places",
                  [(v["stage"], v["area"]) for v in rc.stage_visits(text)], flush=True)
            # Woods: Continue itself sets 10, so it is there from the first pass on.
            wanted = {n: (repaired or is_open) and not (int(n, 16) in f["given"]) for n in came}
            if came != wanted:
                bad.append(f"{k} {m}: {'not won' if repaired else 'not won without the repair' if is_open else 'won without the repair'}")
            if (says in text) != repaired:
                bad.append(f"{k} {m}: {'not repaired' if repaired else 'repaired in the control'}")
        try:
            now, unrepaired = state(continued(on, place)), state(continued(off, place))
        except AssertionError as e:
            bad.append(f"{k} {m}: no Continue: {e}")
            continue
        faults = fight_continue_faults(k, now, was, unrepaired)
        print("CONTINUE", k, m, faults or "as saved but for the repair", "life", was["life"], "->", now["life"], "zenny", now["zenny"], len(was["items"]), "items, shots",
              {f"{i:x}": (was["items"].get(i, 0), now["items"].get(i, 0)) for i in sorted(REFILLED)}, flush=True)
        if faults:
            bad.append(f"continue {k} {m}: {faults}")
        if fight_continue_faults(k, unrepaired, was, unrepaired) == []:
            bad.append(f"continue {k} {m}: the check does not see the missing repair")
        if is_open:
            bad += open_control(f"{k} {m}", off, was, place, f)
        else:
            # A flag Continue itself gives (Woods: 10) never comes after it.
            after = came_at(on, place, end) if says in on and all(until(on, place, n) is not None for n in f["won"] if n not in f["given"]) else None
            bad += control(f"{k} {m}", off, was, place, f["goal"], after, f["stuck"], {*f["won"]} - {*f["stuck"]})
        ends = [until(t, place, end) for t in (on, made[k][0])]
        if None in ends:
            bad.append(f"end {k} {m}: no flag {end:x}")
            continue
        mine, recorded = map(state, ends)
        faults = fight_end_faults(k, mine, recorded)
        print("END", k, m, "at flag", f"{end:x}:", faults or "as recorded", *(f"{key} {mine[key]} (recorded {recorded[key]})" for key in ("life", "zenny")),
              "flags", sorted(f"{n:x}" for n in mine["flags"] ^ recorded["flags"]), "items (mine, recorded)",
              {f"{i:x}": (mine["items"].get(i, 0), recorded["items"].get(i, 0)) for i in {*mine["items"], *recorded["items"]} if mine["items"].get(i) != recorded["items"].get(i)}, flush=True)
        if faults:
            bad.append(f"end {k} {m}: {faults}")

    # What follows Uptown: the recorded play goes on from the won card into the sub-city.
    after, start = "card-lake-earned-mb-subcity1", FIGHTS["uptown"]["link"]
    for m in fights.get("uptown", {"saves": ()})["saves"]:
        text, why = g.run(f"next-uptown-{m}", after, {start: g.cards / f"win-uptown-{m}.mcd"}, "plain")
        print("NEXT uptown", m, [(v["stage"], v["area"]) for v in rc.stage_visits(text)], why or "all facts", flush=True)
        if why:
            bad.append(f"next uptown {m}: {why}")

    twins = {**{f"{k}-before": (seed[k], f["before"]) for k, f in fights.items()}, **{f"{k}-{m}": (made[k, m][0], "{}.{}".format(*FIGHTS[k]["place"])) for k, m in names}}
    same = g.pool({name: (lambda name=name, card=card, place=place: g.twin(name, card, 1, place)) for name, (card, place) in twins.items()})
    bad += [f"twin {name}" for name, equal in same.items() if equal != name.endswith("-before")]
    print("not as wanted:", bad, flush=True)
    assert not bad, bad
    print("save rescue: every old save of this fight can be finished:", *(f"{k}-{m}" for k, m in names), flush=True)


# The Woods save was continued in 2.0-test5, 5.1 or 5.2, which repair nothing (RESCUE_OFF), and saved again on the way to City Hall.
# name -> (the card continued, whether that Continue repaired it, the place of the save, the pass of START, passes the presses come later).
# The way is the recorded one of woods.press from the pass the player first moves in that place. "repaired" is a save made after the repair.
WAY = {(10, 0): 0, (17, 0): 5518, (16, 0): 6546, (6, 0): 8171, (6, 4): 10000}
AGAIN = {
    "second": ("kill", False, (17, 0), 5578, -460),
    "hall": ("kill", False, (6, 0), 8231, -3051),
    "third": ("second", False, (6, 0), 7771, -3051),
    "repaired": ("second", True, (6, 0), 7771, -3051),
}


def way(place, later, end=10 ** 9):
    """The presses of the recorded way from PLACE on, LATER passes later, up to pass END."""
    rows = [x for x in (FIGHT_PRESSES / "woods.press").read_text().splitlines() if x and x[0] != "#"]
    split = [(x, re.match(r"pass:(\d+)(.*)", x)) for x in rows]
    keep = [f"pass:{int(m[1]) + later}{m[2]}" if m else x for x, m in split if not m or int(m[1]) >= WAY[place] and int(m[1]) + later < end]
    return rc.pressscript.parse_script("\n".join(keep), min_hold=rc.MIN_HOLD)


def again_part(g, kill):
    """The Woods save KILL, continued without the repair and saved again elsewhere: each such save reaches City Hall's scene (flag 13)
    with the repair and never without it, and a save made after the repair needs no other."""
    bad, link, cards, at = [], FIGHTS["woods"]["link"], {"kill": kill}, {"kill": ((10, 0), 0)}
    states = {}
    start = g.entries[link]["start"]
    for name, (before, repaired, place, pressed, later) in AGAIN.items():
        source = g.cards / f"src-again-{name}.mcd"
        shutil.copyfile(cards[before], source)
        cards[name], states[name], _ = start_save(g, f"again-{name}", link, source, pressed, place, {} if repaired else {"RESCUE_OFF": "1"}, _presses=way(*at[before], pressed))
        at[name] = place, later
        have = {f"{n:x}": g.flag(cards[name], n) for n in (0x26, 0x10, 0x13, 0x604)}
        print("save again", name, "from", before, "in", place, "at pass", pressed, "sha256", hashlib.sha256(cards[name].read_bytes()).hexdigest(), have, flush=True)
        if have != {"26": 1, "10": int(repaired), "13": 0, "604": 0}:
            bad.append(f"save again {name}: {have}")

    def go(name, off):
        rows = way(*at[name])
        return g.run(f"again-{name}{'-off' if off else ''}", link, {start: cards[name]}, _presses=rows, env={"RESCUE_OFF": "1"} if off else {},
                     frames=last_frame(rows), without=("card", "checks"))[0]

    played = g.pool({(name, off): (lambda name=name, off=off: go(name, off)) for name in AGAIN for off in (False, True)})
    for (name, off), text in played.items():
        _, repaired, place, _, _ = AGAIN[name]
        spot = "{}.{}".format(*place)
        came, says = came_at(text, spot, 0x13) is not None, "save rescue: stage={} area={} flag 10 set".format(*place) in text
        print("AGAIN", name, "without" if off else "with", "the repair:", changes(text, 0x26, 0x10, 0x13), "places", [(v["stage"], v["area"]) for v in rc.stage_visits(text)],
              "repaired now" if says else "not repaired now", flush=True)
        if came != (repaired or not off):
            bad.append(f"again {name}: {'won without the repair' if came else 'not won'}")
        if says != (not repaired and not off):
            bad.append(f"again {name}: {'repaired' if says else 'not repaired'}")
        if off and not repaired:
            bad += control(f"again {name}", text, states[name], spot, "6.4", came_at(played[name, False], spot, 0x13), (0x26,), (0x10, 0x13))
            continue
        try:
            faults = restored_faults(state(continued(text, spot)), states[name], gained=() if repaired else (0x10,))
        except AssertionError as e:
            faults = f"no Continue: {e}"
        if faults:
            bad.append(f"again {name}: Continue brought back something else: {faults}")
    print("not as wanted:", bad, flush=True)
    assert not bad, bad
    print("save rescue: the Woods save can be finished after each save made since:", *AGAIN, flush=True)


def play(part):
    cards, work = ROOT / "build/pc/cards", ROOT / "build/pc/rescue"
    work.mkdir(parents=True)
    cards.mkdir(parents=True, exist_ok=True)
    g = Plays(build_programs(ROOT, work), cards, work)
    if part in FIGHTS:
        fight_part(g, part)
        if part == "woods":
            again_part(g, g.cards / "old-woods-kill.mcd")
        return
    g.attack_card()
    {"picture": picture_part, "twins": twins_part}.get(part, lambda g: mission_part(g, part))(g)


def picture_part(g):
    first = g.kept_save("first")
    picture = g.work / "after-continue.png"
    g.run("picture", "card-attack-unforged-win", {"card-attack": first}, "plain", frames=7000, cut=7000, without=("card", "checks"),
          extra=["--dump-at", "pass:5700", str(picture)])
    assert picture.is_file() and picture.stat().st_size > 1000, "no picture"
    out = Path(os.environ.get("MJS_INPUTS", g.work)) / "rescue-out"
    out.mkdir(exist_ok=True)
    shutil.copy(picture, out)
    print("picture in", out, flush=True)


def mission_part(g, part):
    """Continue saves made in the attack and play the recorded mission to its end. The parts "mission" and "item" take the saves START
    made, all three or the one before the item scene, and walk on through the opened doors; "more" takes saves of other passes and places."""
    bad, more = [], part == "more"
    moments = {"more": ("first",), "item": ("item",), "mission": tuple(MOMENTS)}[part]
    begin = moments[0]
    late = g.pool({**{m: (lambda m=m: g.kept_save(m)) for m in moments}, "won": g.won_play})
    recorded = late.pop("won")
    original = state(recorded)
    assert {9, 0x59} <= original["flags"] and 0x660 in original["steps"], "the recorded play did not win"
    print("channels when the player is first placed:", *re.findall(r"^HAVE \d+ (\w+ -?\d+)$", recorded, re.M)[:len(CHANNELS)], sep=" ", flush=True)
    print("the recorded mission:", changes(recorded, *STEPS), "life", original["life"], "zenny", original["zenny"], flush=True)

    def mission(name, card, **k):
        return g.run("again-" + name, "card-attack-unforged-win", {"card-attack": card}, **k)

    if more:
        # The state of other passes of the attack, saved at other places of the area: the opening scene must not depend on either.
        rng = random.Random(1226)
        others = {f"pass{at}": (at, pos) for at, pos in zip(sorted(rng.sample(range(9196, 31960), 4)), PLACES * 2)}
        late.update(g.pool({name: (lambda name=name, at=at, pos=pos: g.forged(name, 5, 1, pos, cut=at)) for name, (at, pos) in others.items()}))
        print("other saves (pass, place):", others, flush=True)
        good, lost = (*others, "any"), ()
        runs = {"any": lambda: mission("any", late["first"], extra=["--save-anywhere"]),
                "gift": lambda: mission("gift", late["first"], env={"RESCUE_GIFT": "1"}),
                **{m: (lambda m=m: mission(m, late[m])) for m in others}}
    else:
        good, lost = moments, ("off", "keep")
        runs = {"off": lambda: mission("off", late[begin], env={"RESCUE_OFF": "1"}),
                **{m: (lambda m=m: mission(m, late[m])) for m in moments}}
        if part == "mission":
            runs.update(plain=lambda: mission("plain", late["first"], program="plain"),
                        keep=lambda: mission("keep", late["boss"], env={"RESCUE_KEEP_STEPS": "1"}))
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
    gone = g.saved[begin]["flags"] - unrepaired["flags"]
    print("CONTINUE without the repair: flags lost", sorted(f"{n:x}" for n in gone), flush=True)
    if gone != {STAGE_READY}:
        bad.append("continue off")
    for name, moment, has, lost in (("off", begin, (9,), ()), ("keep", "boss", (0x611, 0x620), (9,))):
        if name in played:
            bad += control(name, played[name][0], g.saved[moment], "5.1", "5.1", came_at(played[moment][0], "5.1", 0x660), has, (0x59, 0x660), lost)
    for name in moments:
        now, was = state(continued(played[name][0])), g.saved[name]
        faults = continue_faults(now, was, unrepaired["life"])
        print("CONTINUE", name, faults or "as saved, flag 9 and the steps taken back", "life", was["life"], "->", now["life"], "zenny", was["zenny"],
              "->", now["zenny"], len(was["items"]), "items", len(was["flags"]), "flags, lost", sorted(f"{n:x}" for n in was["flags"] - now["flags"]),
              "added", sorted(f"{n:x}" for n in now["flags"] - was["flags"]), "saved steps", sorted(f"{n:x}" for n in was["steps"]), flush=True)
        if faults:
            bad.append(f"continue {name}: {faults}")
    # Planted faults: the run without the repair, and one thing at a time changed in what Continue really brought back.
    now, was = state(continued(played[begin][0])), g.saved[begin]
    item = next(iter(was["items"]))
    planted = {"no repair": (unrepaired, "flag 9 or other flags lost"),
               "a flag lost": (dict(now, flags=now["flags"] - {min(now["flags"])}), "flag 9 or other flags lost"),
               "a flag added": (dict(now, flags=now["flags"] | {0x59}), "flags added"), "a step left": (dict(now, steps={0x611}), "steps left"),
               "an item lost": (dict(now, items={i: v for i, v in now["items"].items() if i != item}), "items"),
               "an item twice": (dict(now, items=now["items"] | {item: now["items"].get(item, 0) + 1}), "items"),
               "zenny": (dict(now, zenny=now["zenny"] + 1), "zenny"), "life": (dict(now, life=now["life"] - 1), "life")}
    for name, (fault, want) in planted.items():
        found = continue_faults(fault, was, unrepaired["life"])
        print("PLANTED", name, "->", found, flush=True)
        if want not in found or (name != "no repair" and found != [want]):
            bad.append("planted " + name)

    # 4. The doors open: the recorded play goes on from the won card into City Hall. The control is the card that was not won, continued
    # without the repair again: with it the attack would begin anew, and the player would stay out of City Hall for another reason.
    def city_hall(name, card):
        text, why = g.run(name, "route-cityhall_raid", {"card-attack-unforged-win": card}, env={"RESCUE_OFF": "1"} if name == "hall-off" else {})
        return [(v["stage"], v["area"]) for v in rc.stage_visits(text)], why, text

    doors = g.pool({m: (lambda m=m: city_hall("hall-" + m, g.cards / f"again-{m}.mcd")) for m in (*moments, "off")})
    print("places visited after the win:", {m: d[:2] for m, d in doors.items()}, flush=True)
    inside = next((w[0] for w in seen(doors[begin][2]) if w[1] == "6.2"), None)
    bad += control("doors", doors["off"][2], state(played["off"][0]), "5.1", "5.1", inside, (9,), (0x59,))
    for m, (visits, *_) in doors.items():
        if ((6, 2) in visits) == (m == "off"):
            bad.append("doors " + m)
    print("not as wanted:", bad, flush=True)
    assert not bad, bad
    print("save rescue: every save START made can be finished:", *moments, flush=True)


# The pairs of the part "twins": (save, seed) -> (the place Continue has to load, the last pass of the presses). Three pairs open START so
# often that they have to go on longer to be in play for 2000 passes after Continue. In 6.1 the first seed walks through a door into 15.2.
TWINS = {("before", 1): ("5.1", 8300), ("before", 2): ("5.1", 8300), ("won", 1): ("5.1", 8300), ("won", 2): ("5.1", 10300),
         ("other-area", 1): ("5.0", 8300), ("other-area", 2): ("5.0", 10300), ("other-stage", 1): ("6.1", 8300), ("other-stage", 2): ("6.1", 10300),
         ("rescued", 1): ("5.1", 8300)}


def twins_part(g):
    """The same random presses with and without the repair, compared on every pass."""
    bad = []
    made = g.pool({"first": lambda: g.kept_save("first"), "won": g.won_play,
                   "other-area": lambda: g.forged("other-area", 5, 0, "5654,-1,-1408,2048"),
                   "other-stage": lambda: g.forged("other-stage", 6, 1, "0,-1,-140,0")})
    cards = {"before": g.seed, "rescued": made["first"], **{name: g.cards / f"{name}.mcd" for name in ("won", "other-area", "other-stage")}}
    twins = g.pool({(name, s): (lambda name=name, s=s, how=how: g.twin(name, cards[name], s, *how)) for (name, s), how in TWINS.items()})
    for (name, s), same in twins.items():
        if same == (name == "rescued"):
            bad.append(f"twin {name} {s}")
    assert not bad, bad
    print("save rescue: twins equal", flush=True)


# ---- The checks of the plays above, each made to fail once. No game runs: the logs, cards and programs are made up.

NOTHING = dict(flags=set(), items={}, texts=[], life=0, zenny=0)
SAVED = dict(flags={9, 0x100, STAGE_READY, 0x607}, items={1: 2, 0xFF: 1}, texts=[7, 3], life=80, zenny=20)
BACK = dict(SAVED, flags={0x100})
UNREPAIRED = dict(SAVED, flags={9, 0x100, 0x607})
END = dict(SAVED, flags={9, 0x59, 0x100, STAGE_READY, 0x52D, 0x660}, zenny=45)
WON = {9, 0x59, 0x660}
BOSS = {0x611, 0x620}


def made_log(*passes):
    """What the observer prints for made-up passes (number, stage.area, what there is). test_observer holds the real observer to it."""
    was, there, out = None, None, []
    for number, place, now in passes:
        old, first = was or NOTHING, was is None
        if first:
            out.append(f"WATCH {number} from life={now['life']} zenny={now['zenny']}")
        out += [f"FLAG {number} {place} {n:x}={int(n in now['flags'])} life={now['life']} zenny={now['zenny']}" for n in sorted(old["flags"] ^ now["flags"])]
        for kind, key in (("ITEM", "items"), ("LIST", "texts")):
            a, b = (w[key] if key == "items" else dict(enumerate(w[key])) for w in (old, now))
            out += [f"{kind} {number} {i:x} {a.get(i, 0)} {b.get(i, 0)}" for i in sorted({*a, *b}) if a.get(i, 0) != b.get(i, 0)]
        out += [f"{c} {number} {now[c.lower()]}" for c in ("LIFE", "ZENNY") if old[c.lower()] != now[c.lower()]]
        for channel, key in zip(CHANNELS, ("flags", "items", "texts", "life", "zenny")):
            if first or old[key] != now[key]:
                out.append(f"HAVE {number} {channel} {now[key] if channel in ('LIFE', 'ZENNY') else len(now[key])}")
        if place != there or number % 60 == 0:
            out.append(f"HERE {number} {place} {now['life']}")
        was, there = now, place
    return "\n".join(out) + "\n"


WATCHER = r"""
#include "../runtime/kernel.h"
#include "plwork.h"
#include "startscr.h"
#include "scene.h"
#include <stdio.h>
#include <string.h>
s8 Game_work[0x210];
s32 Game_zenny[4];
u8 Player_work[sizeof(PL_WORK)] __attribute__((aligned(16)));
u8 Sce_flag[256], Moji_scenario_list[32];
void Sce_flag_set(u32 n) { Sce_flag[n >> 3] |= 0x80 >> n % 8; }
u32 pc_rand_state(void) { return 0; }
void *ps1_to_host(u32 a) { return NULL; }
""" + OBSERVER + r"""
int main(void) {
    PL_WORK *who = (PL_WORK *)Player_work;
    u8 *own = (u8 *)&who->f4F4;
    Game_work[0x50] = 5;
    Game_work[0x51] = 1;
    rescue_watch(); /* not in play */
    Game_work[0] = 3;
    rescue_watch(); /* nothing at all */
    Sce_flag_set(9), Sce_flag_set(0x6FF);
    own[1] = 2, own[0xFF] = 1, Moji_scenario_list[0] = 7, who->life = 80, Game_zenny[0] = 20;
    rescue_watch();
    rescue_watch(); /* no change */
    own[1] = 0, Game_zenny[0] = 0;
    rescue_watch();
    return 0;
}
"""
WATCHED = dict(flags={9, 0x6FF}, items={1: 2, 0xFF: 1}, texts=[7], life=80, zenny=20)


def watched(tmp_path, source):
    path = tmp_path / "watcher.c"
    path.write_text(source)
    subprocess.run(["gcc", "-std=gnu17", "-DVERSION_PC", "-DNON_MATCHING", "-Iinclude", "-iquote", str(ROOT / "src/pc/features"),
                    "-funsigned-char", "-fno-strict-aliasing", "-fwrapv", "-O1", path, "-o", tmp_path / "watcher"], cwd=ROOT, check=True)
    done = subprocess.run([tmp_path / "watcher"], check=True, capture_output=True, text=True)
    return "".join(x + "\n" for x in done.stderr.splitlines() if x)


def test_observer(tmp_path):
    """The real observer, compiled alone: empty channels speak, and the made-up logs below look like its own."""
    text = watched(tmp_path, WATCHER)
    passes = (2, "5.1", NOTHING), (3, "5.1", WATCHED), (5, "5.1", dict(WATCHED, items={0xFF: 1}, zenny=0))
    assert text == made_log(*passes)
    assert state(text) == {"flags": {9}, "steps": {0x6FF}, "items": {0xFF: 1}, "texts": [7], "life": 80, "zenny": 0}
    assert state(made_log(passes[0])) == {"flags": set(), "steps": set(), "items": {}, "texts": [], "life": 0, "zenny": 0}


@pytest.mark.parametrize("channel", CHANNELS)
def test_silent_observer(tmp_path, channel):
    """An observer that says nothing about one empty channel is refused."""
    line = next(x for x in WATCHER.splitlines() if x.startswith(f'    rescue_have(count, "{channel}"'))
    assert "first || " in line
    text = watched(tmp_path, WATCHER.replace(line, line.replace("first || ", "")))
    with pytest.raises(AssertionError, match=re.escape(f"not watched: ['{channel}']")):
        state("\n".join(x for x in text.splitlines() if x.split()[1] == "2"))


@pytest.mark.parametrize("channel", CHANNELS)
def test_partial_observation(channel):
    text = made_log((1, "5.1", SAVED))
    assert state(text)["zenny"] == 20
    lines = text.splitlines()
    for keep, why in ((lambda x: channel not in x.split()[:3], f"not watched: ['{channel}']"),
                      (lambda x: not x.startswith(channel), "changes add up to")):
        with pytest.raises(AssertionError, match=re.escape(why)):
            state("\n".join(x for x in lines if keep(x)))


def test_absent_observation():
    with pytest.raises(AssertionError, match=re.escape(f"not watched: {list(CHANNELS)}")):
        state("pc_game: frames 38202 reached\n")
    with pytest.raises(AssertionError, match="never in the attack's area"):
        continued(made_log((1, "1.0", SAVED)))


@pytest.mark.parametrize("key,channel", (("flags", "FLAG"), ("items", "ITEM"), ("texts", "LIST"), ("life", "LIFE"), ("zenny", "ZENNY")))
def test_real_zero(key, channel):
    """Nothing in a channel, from the start or taken away later, is a state like any other."""
    empty = dict(SAVED, **{key: NOTHING[key]})
    for passes in (((1, "5.1", empty),), ((1, "5.1", SAVED), (2, "5.1", empty))):
        assert f"HAVE {len(passes)} {channel} 0\n" in made_log(*passes)
        assert state(made_log(*passes))[key] == NOTHING[key]


def made_card(on, damaged=False):
    """A card with one save of the game in which only the flags ON are set."""
    image = bytearray(savesum_check.IMAGE)
    for n in on:
        image[0x380 + (n >> 3)] |= 0x80 >> n % 8
    card = bytearray(mcd_inspect.build_formatted())
    mcd_inspect.put_file(card, 1, 1, "BASLUS-00603-DASH00", 0)
    card[savesum_check.BLOCK:savesum_check.BLOCK + savesum_check.IMAGE] = savesum_check.seal(bytes(image))
    if damaged:
        card[savesum_check.BLOCK + 0x3F0] ^= 4
    return bytes(card)


# In place of pc_game: it prints the log, leaves the card and ends as the files beside it say.
STAND_IN = r"""#!/usr/bin/env python3
import os, pathlib, sys, time
here = pathlib.Path(__file__).parent
off = here / "log-off"
sys.stdout.write((off if "RESCUE_OFF" in os.environ and off.exists() else here / "log").read_text())
sys.stdout.flush()
if "--card1" in sys.argv and "--card1-scratch" not in sys.argv and (here / "card").exists():
    stem, ext = os.path.splitext(sys.argv[sys.argv.index("--card1") + 1])
    pathlib.Path(stem + "-2.0" + ext).write_bytes((here / "card").read_bytes())
if "--save-card" in sys.argv and (here / "card").exists():
    (here / "cards" / sys.argv[sys.argv.index("--save-card") + 1]).write_bytes((here / "card").read_bytes())
time.sleep(float((here / "wait").read_text()))
sys.exit(int((here / "exit").read_text()))
"""


@pytest.fixture
def g(tmp_path, monkeypatch):
    """Plays whose program is STAND_IN. g.make(log, ...) says what it does."""
    monkeypatch.setattr(rc.gr, "disc_args", lambda *a, **k: [])
    program, cards, work = tmp_path / "game", tmp_path / "cards", tmp_path / "work"
    program.write_text(STAND_IN)
    program.chmod(0o755)
    cards.mkdir()
    work.mkdir()
    plays = Plays({"plain": program, "watched": program}, cards, work)
    plays.seed.write_bytes(made_card({0x100}))

    def make(log="", card=None, code=0, wait=0, off=None):
        for name, text in (("log", log), ("exit", str(code)), ("wait", str(wait)), ("log-off", off)):
            if text is not None:
                (tmp_path / name).write_text(text)
        if card is not None:
            (tmp_path / "card").write_bytes(card)
    plays.make = make
    return plays


PACKED = made_log((1, "5.1", SAVED)) + "pc_game: START packing entrance for stage=5 area=1 slot=0\n"
SAVES = {
    "good": (dict(log=PACKED, card=made_card({9})), None),
    "game fails": (dict(log=PACKED, card=made_card({9}), code=3), "save-item: exit 3"),
    "nothing saved": (dict(log=made_log((1, "5.1", SAVED)), card=made_card({9})), "item: START saved nothing in the attack"),
    "nothing watched": (dict(log=PACKED[PACKED.index("pc_game"):], card=made_card({9})), "not watched: ['FLAG', 'ITEM', 'LIST', 'LIFE', 'ZENNY']"),
    "no card": (dict(log=PACKED), "item: no card was written"),
    "damaged card": (dict(log=PACKED, card=made_card({9}, damaged=True)), "item: the save is damaged"),
    "not begun": (dict(log=PACKED, card=made_card({0x100})), "item: not a save of the attack"),
    "won": (dict(log=PACKED, card=made_card({9, 0x59})), "item: not a save of the attack"),
    "boss down": (dict(log=PACKED, card=made_card({9, 0x660})), "item: not a save of the attack"),
    "another moment": (dict(log=PACKED, card=made_card({9, 0x611})), "item: another moment"),
}


@pytest.mark.parametrize("name", SAVES)
def test_kept_save(g, name):
    made, why = SAVES[name]
    g.make(**made)
    if why is None:
        assert g.flag(g.kept_save("item"), 9) and g.saved["item"]["zenny"] == 20
        return
    with pytest.raises(AssertionError, match=re.escape(why)) as stop:
        g.kept_save("item")
    print(name, "->", str(stop.value).splitlines()[0][:200])


PLAYS = {
    "card-attack": lambda g: g.attack_card(),
    "won": lambda g: g.won_play(),
    "forged": lambda g: g.forged("forged", 5, 1, PLACES[0]),
    "twin-won-1-on": lambda g: g.twin("won", g.seed, 1, "5.1"),
}


@pytest.mark.parametrize("name", PLAYS)
def test_game_fails(g, name):
    g.make(code=4)
    with pytest.raises(AssertionError, match=f"^{name}: exit 4"):
        PLAYS[name](g)


@pytest.mark.parametrize("name,why", (("card-attack", "card-attack: save did not succeed"), ("won", "the recorded play: save did not succeed")))
def test_facts_missing(g, name, why):
    g.make("the game ended well\n", made_card(WON))
    with pytest.raises(AssertionError, match=why):
        PLAYS[name](g)


def test_card_missing(g):
    g.make()
    for name, start in (("again-x", lambda: g.run("again-x", "card-attack-unforged-win", {"card-attack": g.seed})), ("forged", lambda: PLAYS["forged"](g))):
        with pytest.raises(AssertionError, match=f"^{name}: no card was written"):
            start()
    g.make(card=made_card(WON))
    g.run("again-x", "card-attack-unforged-win", {"card-attack": g.seed})
    assert g.flag(PLAYS["forged"](g), 0x59)


def test_game_hangs(g):
    g.make(wait=30)
    g.limit = 1
    with pytest.raises(subprocess.TimeoutExpired):
        g.won_play()


def hashes(*runs):
    """HASH lines of made-up passes: (place, state, how many) one after the other."""
    passes = [(place, main) for place, main, count in runs for _ in range(count)]
    return [f"HASH {i} {place} {main} {i:016x} 0\n" for i, (place, main) in enumerate(passes, 1)]


# As the real logs go: the title's scene, a pass between, the loading, play and START's menu.
TITLE = ("1.0", "3/2", 3133), ("0.0", "0/0", 1)
LOADED = *TITLE, ("5.1", "2/1", 2)
FULL = hashes(*LOADED, ("5.1", "3/2", 2001), ("5.1", "4/2", 700))
TWIN_FAULTS = {
    "both stay on the title": (hashes(("1.0", "3/2", 5837)),) * 2 + ("made 1 on: Continue did not reach 5.1: never in play after the title",),
    "off stays on the title": (FULL, hashes(("1.0", "3/2", 5837)), "made 1 off: Continue did not reach 5.1: never in play after the title"),
    "off plays too little": (FULL, hashes(*LOADED, ("5.1", "3/2", 2000), ("5.1", "4/2", 701)), "made 1 off: only 2000 passes in play after Continue"),
    "on plays too little": (hashes(*LOADED, ("5.1", "3/2", 2000), ("5.1", "4/2", 701)), FULL, "made 1 on: only 2000 passes in play after Continue"),
    "both play too little": (hashes(*LOADED, ("5.1", "3/2", 2000), ("5.1", "4/2", 700)),) * 2 + ("made 1 on: only 2000 passes in play after Continue",),
    "loaded, never in play": (hashes(*LOADED, ("5.1", "4/2", 2701)),) * 2 + ("made 1 on: Continue did not reach 5.1: never in play after the title",),
    "New Game": (hashes(*TITLE, ("0.0", "3/2", 2703)),) * 2 + ("made 1 on: Continue did not reach 5.1: play begins in 0.0",),
    "another place": (hashes(*TITLE, ("5.0", "3/2", 700), ("5.1", "3/2", 2003)),) * 2 + ("made 1 on: Continue did not reach 5.1: play begins in 5.0",),
    "dead, then the title": (hashes(*LOADED, ("5.1", "3/2", 1500), ("1.0", "3/2", 1201)),) * 2 + ("made 1 on: only 1500 passes in play after Continue",),
    "dead, then New Game": (hashes(*LOADED, ("5.1", "3/2", 1500), ("0.0", "3/2", 1201)),) * 2 + ("made 1 on: only 1500 passes in play after Continue",),
    "gone at once": (hashes(*LOADED, ("5.1", "3/2", 500), ("6.2", "3/2", 2201)),) * 2 + ("made 1 on: only 500 passes in play in 5.1",),
    "different on the title": (FULL, ["HASH 1 1.0 3/2 0 0\n", *FULL[1:]], "made 1: different before Continue"),
    "off ends early": (FULL, FULL[:-1], "5837 and 5836 passes"),
    "nothing": ([], [], "made 1 on: Continue did not reach 5.1: never in play after the title"),
    "off says nothing": (FULL, [], "5837 and 0 passes"),
}


def test_twin(g):
    text = "".join(FULL)
    g.make(text, off=text)
    assert g.twin("made", g.seed, 1, "5.1")
    for i in (3134, len(FULL) - 1):  # the first pass Continue loads, and the last
        g.make(text, off="".join([*FULL[:i], FULL[i].replace(" 0\n", " 1\n"), *FULL[i + 1:]]))
        assert not g.twin("made", g.seed, 1, "5.1")


@pytest.mark.parametrize("name", TWIN_FAULTS)
def test_twin_unplayed(g, name):
    """A pair shows nothing when one side has not played the loaded save, though every pass is the same."""
    on, off, why = TWIN_FAULTS[name]
    g.make("".join(on), off="".join(off))
    with pytest.raises(AssertionError, match=re.escape(why)) as stop:
        g.twin("made", g.seed, 1, "5.1")
    print(name, "->", str(stop.value).splitlines()[0])


def test_build_programs(tmp_path, monkeypatch):
    """A failed build stops the plays, the first one and the one with the observer, and the sources are as before."""
    ninja = tmp_path / "bin/ninja"
    ninja.parent.mkdir()
    ninja.write_text('#!/bin/sh\ngrep -q rescue_watch src/pc/features/start_menu_save.c && n=2 || n=1\n'
                     '[ "$n" = "$FAILS" ] && exit 5\necho "$n" > build/pc/pc_game\n')
    ninja.chmod(0o755)
    monkeypatch.setenv("PATH", f"{ninja.parent}:{os.environ['PATH']}")
    root, work = tmp_path / "tree", tmp_path / "work"
    work.mkdir()
    (root / "build/pc").mkdir(parents=True)
    for name in SWAPS:
        (root / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / name, root / name)

    def same():
        return all((root / name).read_text() == (ROOT / name).read_text() for name in SWAPS)

    monkeypatch.setenv("FAILS", "0")
    assert [p.read_text() for p in build_programs(root, work).values()] == ["1\n", "2\n"] and same()
    for fails in "12":
        monkeypatch.setenv("FAILS", fails)
        with pytest.raises(subprocess.CalledProcessError, match="exit status 5"):
            build_programs(root, work)
        assert same()
    old = SWAPS[FEATURE][0][0]
    (root / FEATURE).write_text((ROOT / FEATURE).read_text().replace(old, ""))
    with pytest.raises(AssertionError, match="save_rescue.h"):
        build_programs(root, work)


class MadeUp(Plays):
    """Plays with made-up results for the parts. WRONG: (play, what of it, what it is instead)."""
    def __init__(self, tmp_path, *wrong):
        self.cards = self.work = tmp_path
        self.seed, self.saved, self.wrong = tmp_path / "seed", {}, wrong

    def result(self, name):
        won = name not in ("again-off", "again-keep", "hall-off")
        r = dict(back=BACK if won else UNREPAIRED, end=END if won else UNREPAIRED, card=WON if won else {9},
                 places=[(5, 1), (6, 2)] if name != "hall-off" else [(5, 1)])
        if name == "again-keep":
            r["back"] = r["end"] = dict(SAVED, flags={0x100, 0x607, *BOSS})
        if name == "again-gift":
            r["end"] = dict(END, flags=END["flags"] | {0x5FF}, items={**END["items"], 0x80: 1})
        if self.wrong and self.wrong[0] == name:
            r[self.wrong[1]] = self.wrong[2]
        return r

    def run(self, name, *a, **k):
        r = self.result(name)
        (self.cards / (name + ".mcd")).write_bytes(made_card(r["card"]))
        return made_log((3139, "1.0", dict(NOTHING, life=80)), (3140, "5.1", r["back"]), (9000, "6.2" if (6, 2) in r["places"] and name.startswith("hall-") else "5.1", r["end"])) + "".join(
            f"pc_game: stage visit pass=1 stage={s} win={19 + s} area={a} play=1 input=1\n" for s, a in r["places"]), None

    def kept_save(self, moment):
        self.saved[moment] = state(made_log((1, "5.1", dict(SAVED, flags=SAVED["flags"] | BOSS) if moment == "boss" else SAVED)))

    def forged(self, *a, **k):
        pass

    def won_play(self):
        return self.run("won")[0]

    def twin(self, name, card, seed, place, until=8300):
        return (name != "rescued") != (self.wrong == (name, seed))


SEEDS = {"raid": "card-attack-unforged-win", "woods": "card-road-stage10", "uptown": "card-lake-earned-mb-city-gauge"}
COMMON = {0x100, STAGE_READY}
OLD = {"raid": COMMON | {0x626, 0x622}, "woods": COMMON | {0x26, 0x604}, "uptown": COMMON | {0x34}}


class MadeFights(MadeUp):
    """The same for the three other fights: each save, what Continue brings back and what the win adds."""
    def __init__(self, tmp_path, *wrong):
        super().__init__(tmp_path, *wrong)
        self.entries = entries()

    def result(self, name):
        kind, _, rest = name.partition("-")
        fight = rest.partition("-")[0]
        f, off = FIGHTS.get(fight), name.endswith("-off")
        r = dict(back=SAVED, end=SAVED, card=set(), places=[(25, 3)], why=None, says="")
        if kind == "win":
            old = OLD[fight] - {STAGE_READY}
            kept = {n for n in old if n < 0x600 or f["keep_steps"]}
            is_open = rest.partition("-")[2].removesuffix("-off") in f.get("open", ())
            back = old if off else kept - f["back"] - {n for n in f["have"] if not f["keep_steps"]} | f["given"]
            r["back"] = dict(SAVED, flags=back)
            r["end"] = dict(SAVED, flags=back if off and not is_open else back | set(f["won"]) | {STAGE_READY}, life=60, zenny=33)
            r["says"] = "" if off else "save rescue: stage={} area={} {}\n".format(*f["place"], f["says"])
        elif kind == "recorded":
            r["back"] = dict(SAVED, flags=set(COMMON) | ({0x26} if fight == "woods" else set()))
            r["end"] = dict(r["back"], flags=r["back"]["flags"] | set(f["won"]) | f["missed"], zenny=45)
        if self.wrong and self.wrong[0] == name:
            r[self.wrong[1]] = self.wrong[2]
        return r

    def run(self, name, *a, **k):
        r = self.result(name)
        fight = name.partition("-")[2].partition("-")[0]
        place = "{}.{}".format(*FIGHTS[fight]["place"]) if fight in FIGHTS else "5.1"
        goal = FIGHTS[fight]["goal"] if fight in FIGHTS else place
        return made_log((3139, "1.0", dict(NOTHING, life=80)), (3140, place, r["back"]), (9000, goal, r["end"])) + r["says"] + "".join(
            f"pc_game: stage visit pass=1 stage={s} win={19 + s} area={a} play=1 input=1\n" for s, a in r["places"]), r["why"]

    def fight_save(self, fight, moment, seed):
        assert seed.name == SEEDS[fight] + ".mcd"
        return self.cards / f"old-{fight}-{moment}.mcd", state(made_log((1, "5.1", dict(SAVED, flags=OLD[fight]))))

    def twin(self, name, card, seed, place, until=8300):
        return name.endswith("-before") != (self.wrong == (name, seed))


RAID, RAID_END = {0x100}, {0x100, STAGE_READY, 0x640, 0x641, 0x630, 0x2C}
FIGHT_FAULTS = {
    "seed not earned": ("card-road-stage10", "why", "life 3", "card-road-stage10: life 3"),
    "recorded play fails": ("recorded-woods", "why", "life 3", "the recorded woods: life 3"),
    "raid lost again": ("win-raid-lost", "end", dict(SAVED, flags=RAID), "raid lost: not won"),
    "raid without its scene": ("win-raid-lost", "end", dict(SAVED, flags=RAID_END - {0x630}), "raid lost: not won"),
    "raid won anyway": ("win-raid-lost-off", "end", dict(SAVED, flags=RAID_END), "raid lost: won without the repair"),
    "raid not repaired": ("win-raid-late", "says", "", "raid late: not repaired"),
    "control repaired": ("win-raid-late-off", "says", "save rescue: stage=6 area=2 flag 626 cleared", "raid late: repaired in the control"),
    "raid keeps a step": ("win-raid-lost", "back", dict(SAVED, flags={0x100, 0x622}), "continue raid lost: ['steps']"),
    "Woods loses a step": ("win-woods-kill", "back", dict(SAVED, flags={0x100, 0x26, 0x10}), "continue woods kill: ['steps']"),
    "Woods win not given": ("win-woods-kill", "back", dict(SAVED, flags={0x100, 0x26, 0x604}), "continue woods kill: ['flags added']"),
    "Woods walk does not end": ("win-woods-kill", "end", dict(SAVED, flags={0x100, 0x26, 0x604, 0x10}), "woods kill: not won"),
    "Uptown not begun again": ("win-uptown-first", "back", dict(SAVED, flags={0x100, 0x34}), "continue uptown first: ['flags lost']"),
    "Uptown scene without a win": ("win-uptown-first", "end", dict(SAVED, flags={0x100, 0x34}), "uptown first: not won"),
    "Continue costs Zenny": ("win-uptown-late", "back", dict(SAVED, flags={0x100}, zenny=0), "continue uptown late: ['zenny']"),
    "Continue costs an item": ("win-uptown-late", "back", dict(SAVED, flags={0x100}, items={1: 2}), "continue uptown late: ['items']"),
    "Continue costs life": ("win-uptown-late", "back", dict(SAVED, flags={0x100}, life=1), "continue uptown late: ['life']"),
    "Continue costs shots": ("win-raid-late", "back", dict(SAVED, flags=RAID, items={**SAVED["items"], 0x5E: 4}), "continue raid late: ['items']"),
    "Continue fills one weapon more": ("win-uptown-first", "back", dict(SAVED, flags={0x100}, items={**SAVED["items"], 0x46: 32}), "continue uptown first: ['items']"),
    "Woods loses a flag": ("win-woods-kill", "back", dict(SAVED, flags={0x26, 0x604, 0x10}), "continue woods kill: ['flags lost']"),
    "Woods misses a third scene": ("win-woods-kill", "end", dict(SAVED, flags={0x26, 0x604, 0x10, 0x13}), "end woods kill: ['flags']"),
    "Woods misses no scene": ("win-woods-kill", "end", dict(SAVED, flags={0x100, 0x26, 0x604, 0x10, 0x13, 0x19, 0x395, 0x396}), "end woods kill: ['flags']"),
    "blind control": ("win-uptown-late-off", "back", dict(SAVED, flags={0x100}), "continue uptown late: the check does not see the missing repair"),
    "open save not won": ("win-raid-late-off", "end", dict(SAVED, flags=OLD["raid"]), "control raid late: it never won"),
    "open save won by half": ("win-raid-late-off", "end", dict(SAVED, flags=OLD["raid"] | RAID_END - {0x630}), "raid late: not won without the repair"),
    "open save begins again": ("win-raid-late-off", "back", dict(SAVED, flags={0x100, 0x622}), "control raid late: began again: ['626']"),
    "open save loses the raid": ("win-raid-late-off", "end", dict(SAVED, flags=RAID_END), "control raid late: flags ['626'] gone in 6.2 at pass 9000"),
    "item twice": ("win-raid-late", "end", dict(SAVED, flags=RAID_END, items={1: 3, 0xFF: 1}), "end raid late: ['items']"),
    "flag too many": ("win-raid-late", "end", dict(SAVED, flags=RAID_END | {0x5FF}), "end raid late: ['flags']"),
    "text lost": ("win-raid-late", "end", dict(SAVED, flags=RAID_END, texts=[7]), "end raid late: ['texts']"),
    "Uptown leads nowhere": ("next-uptown-first", "why", "stage 25", "next uptown first: stage 25"),
    "twin differs": ("woods-before", 1, "twin woods-before"),
    "twin sees no repair": ("raid-lost", 1, "twin raid-lost"),
}


@pytest.mark.parametrize("fight", FIGHTS)
def test_fight_won(tmp_path, fight):
    fight_part(MadeFights(tmp_path), fight)


@pytest.mark.parametrize("name", FIGHT_FAULTS)
def test_fight_part(tmp_path, name):
    *wrong, why = FIGHT_FAULTS[name]
    fight = next(k for k in FIGHTS if k in why or SEEDS[k] in why)
    with pytest.raises(AssertionError, match=re.escape(why)) as stop:
        fight_part(MadeFights(tmp_path, *wrong), fight)
    print(name, "->", str(stop.value).splitlines()[0])


class MadeAgain(MadeFights):
    """The Woods save made again elsewhere: START's saves write cards, and each Continue goes on as its own card and repair say."""
    def result(self, name):
        play, off = name.removesuffix("-off").removeprefix("save-").removeprefix("again-"), name.endswith("-off")
        repaired, place = AGAIN[play][1], AGAIN[play][2]
        mended = repaired or not off and not name.startswith("save-")
        r = dict(place=place, packed=place, card={0x26} | ({0x10} if repaired else set()), first=set(COMMON) | {0x26} | ({0x10} if mended else set()),
                 last={0x13} if mended and not name.startswith("save-") else set(), says=not repaired and not off, damaged=False)
        if self.wrong and self.wrong[0] == name:
            r[self.wrong[1]] = self.wrong[2]
        return r

    def run(self, name, base, paths, **k):
        r = self.result(name)
        place, first = "{}.{}".format(*r["place"]), dict(SAVED, flags=r["first"])
        text = made_log((3139, "1.0", dict(NOTHING, life=80)), (3140, place, first), (9000, "6.4", dict(first, flags=r["first"] | r["last"])))
        if name.startswith("save-"):
            Path(rc.gr.card20_name(paths[SEEDS["woods"]])).write_bytes(made_card(r["card"], r["damaged"]))
            return text + "pc_game: START packing entrance for stage={} area={} slot=0\n".format(*r["packed"]), None
        return text + ("save rescue: stage={} area={} flag 10 set\n".format(*r["place"]) if r["says"] else ""), None


AGAIN_FAULTS = {
    "row away": ("again-second", "last", set(), "again second: not won"),
    "third save forgotten": ("again-third", "last", set(), "again third: not won"),
    "row says nothing": ("again-hall", "says", False, "again hall: not repaired"),
    "won without the repair": ("again-second-off", "last", {0x13}, "again second: won without the repair"),
    "control repaired": ("again-third-off", "says", True, "again third: repaired"),
    "repaired twice": ("again-repaired", "says", True, "again repaired: repaired"),
    "repaired save is lost": ("again-repaired-off", "last", set(), "again repaired: not won"),
    "saved somewhere else": ("save-again-second", "packed", (10, 0), "again-second: START saved nothing"),
    "second save has the win": ("save-again-second", "card", {0x26, 0x10}, "save again second: "),
    "second save has the step": ("save-again-third", "card", {0x26, 0x604}, "save again third: "),
    "second save is not of the Woods": ("save-again-hall", "card", set(), "save again hall: "),
    "repair not saved": ("save-again-repaired", "card", {0x26}, "save again repaired: "),
    "damaged second save": ("save-again-second", "damaged", True, "again-second: the save is damaged"),
}


@pytest.mark.parametrize("name", [None, *AGAIN_FAULTS])
def test_again_part(tmp_path, name):
    kill = tmp_path / "old-woods-kill.mcd"
    kill.write_bytes(made_card({0x26, 0x604}))
    if name is None:
        again_part(MadeAgain(tmp_path), kill)
        return
    *wrong, why = AGAIN_FAULTS[name]
    with pytest.raises(AssertionError, match=re.escape(why)) as stop:
        again_part(MadeAgain(tmp_path, *wrong), kill)
    print(name, "->", str(stop.value).splitlines()[0])


# What a control may leave behind that shows nothing, made from the log of a good one: nothing at all, no Continue, an end on the way, the
# death and the new game after it (as the Woods save of stage 17 did with presses 160 passes later: every flag gone, alive in 0.0).
def on_pass(text, *numbers):
    return "".join(x + "\n" for x in text.splitlines() if x.split()[1:2] and x.split()[1] in numbers)


def reset(text):
    begun = on_pass(text, "3139", "3140")
    now = state(begun)
    return begun + "".join(f"FLAG 5906 0.0 {n:x}=0 life=80 zenny=20\n" for n in sorted(now["flags"] | now["steps"])) + "HAVE 5906 FLAG 0\nHERE 5906 0.0 80\nHERE 9000 0.0 80\n"


BLIND = {
    "empty log": lambda text: "",
    "missing Continue": lambda text: on_pass(text, "3139"),
    "early end": lambda text: on_pass(text, "3139", "3140"),
    "early death": lambda text: on_pass(text, "3139", "3140") + "HERE 5880 5.1 0\n" + on_pass(text, "9000"),
    "new game": reset,
    "missing HERE": lambda text: "".join(x for x in text.splitlines(True) if not x.startswith("HERE ")),
    "other state": lambda text: text.replace("ZENNY 3140 20", "ZENNY 3140 21").replace("HAVE 3140 ZENNY 20", "HAVE 3140 ZENNY 21"),
}
BLIND_SAYS = {"empty log": "never in the attack's area", "missing Continue": "never in the attack's area", "early end": "not seen in ", "early death": "dead in 5.1 at pass 5880",
              "new game": "gone in 0.0 at pass 5906", "missing HERE": "not seen in ", "other state": "another state after Continue: ['zenny']"}
OPEN_SAYS = {**BLIND_SAYS, "early end": "it never won", "new game": "it never won"}
CONTROLS = {**{f"win-{f}-{m}-off": (f, f"{f} {m}") for f in FIGHTS for m in FIGHTS[f]["saves"]},
            **{f"again-{n}-off": ("again", f"again {n}") for n, row in AGAIN.items() if not row[1]},
            "again-off": ("item", "off"), "again-keep": ("mission", "keep"), "hall-off": ("item", "doors")}


@pytest.mark.parametrize("fault", BLIND)
@pytest.mark.parametrize("control", CONTROLS)
def test_blind_control(tmp_path, monkeypatch, control, fault):
    """No control passes because nothing was seen: each one of each part, with each log that shows nothing."""
    part, name = CONTROLS[control]
    made = (MadeAgain if part == "again" else MadeFights if part in FIGHTS else MadeUp)(tmp_path)
    good = made.run

    def run(play, *a, **k):
        text, why = good(play, *a, **k)
        return (BLIND[fault](text), why) if play == control else (text, why)

    monkeypatch.setattr(made, "run", run)
    kill = tmp_path / "old-woods-kill.mcd"
    kill.write_bytes(made_card({0x26, 0x604}))
    with pytest.raises(AssertionError, match=re.escape((OPEN_SAYS if control == "win-raid-late-off" else BLIND_SAYS)[fault])) as stop:
        again_part(made, kill) if part == "again" else fight_part(made, part) if part in FIGHTS else mission_part(made, part)
    said = str(stop.value).splitlines()[0]
    print(control, fault, "->", said)
    assert name in said or (control == "again-off" and fault in ("empty log", "missing Continue"))


def test_way():
    """The recorded way from a place on: nothing before it, moved as asked, and Continue's own presses stay."""
    def passes(rows):
        return [int(p["spec"][5:]) for p in rows if p["spec"].startswith("pass:")]
    whole, part = way((10, 0), 0), way((17, 0), 40, 6000)
    assert passes(whole) == passes(fight_presses("woods"))
    assert passes(part) == [p + 40 for p in passes(whole) if p >= 5518 and p + 40 < 6000]
    assert [p for p in part if p["spec"].startswith("cd:")] == [p for p in whole if p["spec"].startswith("cd:")] != []


def test_control_runs(tmp_path, monkeypatch):
    """A control has the card, presses and passes of its repaired run. Only the save that is not stuck is played with life kept, and only
    without the repair: the win that counts is never one of those."""
    made, ran = MadeFights(tmp_path), {}
    good = made.run
    monkeypatch.setattr(made, "run", lambda name, *a, **k: ran.update({name: (a, k)}) or good(name, *a, **k))
    for fight in FIGHTS:
        fight_part(made, fight)
    wins = {n: ran[n] for n in ran if n.startswith("win-")}
    pairs = ["win-raid-late", "win-raid-lost", "win-uptown-first", "win-uptown-late", "win-woods-kill"]
    assert sorted(wins) == sorted([*pairs, *(n + "-off" for n in pairs)])
    off = {"RESCUE_OFF": "1"}
    for name in pairs:
        (args, how), (args_off, how_off) = wins[name], wins[name + "-off"]
        assert how["env"] == {} and how_off["env"] == ({**off, "RESCUE_LIFE": "1"} if name == "win-raid-late" else off), name
        assert args == args_off and dict(how, env=0) == dict(how_off, env=0), name


HURT = """    who->life = 30, rescue_watch();
    who->life = -5, rescue_watch();
    who->life = 90, rescue_watch();
    who->life = 85, rescue_watch();
    return 0;
"""


def test_held_life(tmp_path, monkeypatch):
    """Life falls as the game says; with RESCUE_LIFE it goes back to the most there was, and the log says each time what it was."""
    source = WATCHER.replace("    return 0;\n", HURT)
    assert source != WATCHER
    text = watched(tmp_path, source)
    assert re.findall(r"^LIFE \d+ (-?\d+)$", text, re.M) == ["80", "30", "-5", "90", "85"] and "HELD" not in text
    monkeypatch.setenv("RESCUE_LIFE", "1")
    text = watched(tmp_path, source)
    assert re.findall(r"^LIFE \d+ (-?\d+)$", text, re.M) == ["80", "90"]
    assert re.findall(r"^HELD (\d+) (-?\d+)$", text, re.M) == [("6", "30"), ("7", "-5"), ("9", "85")]


def test_fight_allowance():
    """Only the shots left, flag 2E1 of the raid and the two missed scenes of the Woods may differ from the recorded play."""
    end = dict(SAVED, flags={1})
    assert fight_end_faults("raid", dict(end, flags={1, 0x2E1}, items={**SAVED["items"], 0x5E: 7, 0xE: 1}), end) == []
    assert fight_end_faults("raid", dict(end, flags={1, 0x2E2}), end) == ["flags"]
    seen = dict(end, flags={1, 0x19, 0x395, 0x396})
    assert fight_end_faults("woods", end, seen) == [] and fight_end_faults("woods", seen, end) == ["flags"]
    assert fight_end_faults("woods", dict(end, flags={1, 0x2E1}), seen) == ["flags"]
    assert fight_end_faults("uptown", end, seen) == ["flags"]
    # Ready or not when the save was made: only that flag may be gone.
    was, now = dict(SAVED, flags={1, 0x604}, steps=set()), dict(SAVED, flags={1, 0x604, 0x10}, steps=set())
    assert fight_continue_faults("woods", now, was, now) == [] == fight_continue_faults("woods", now, dict(was, flags={1, 0x604, STAGE_READY}), now)
    assert fight_continue_faults("woods", now, dict(was, flags={1, 0x604, STAGE_READY + 1}), now) == ["flags lost"]
    assert fight_end_faults("raid", dict(end, items={**SAVED["items"], 0x5F: 1}), end) == ["items"]
    # Continue fills the empty weapon with and without the repair. Any other byte, and that weapon's shots at the end, are not allowed.
    empty, full, other = (dict(end, steps=set(), items={**SAVED["items"], **more}) for more in ({}, {0x46: 32}, {0x47: 32}))
    was = dict(empty, flags={1, 0x34})
    assert fight_continue_faults("uptown", full, was, full) == [] == fight_continue_faults("uptown", empty, was, empty)
    assert fight_continue_faults("uptown", empty, was, full) == ["items"] == fight_continue_faults("uptown", full, was, empty)
    assert fight_continue_faults("uptown", other, was, other) == ["items"] == fight_end_faults("uptown", full, empty)


FIGHT_LOG = made_log((1, "6.2", dict(SAVED, flags=OLD["raid"])))
FIGHT_PACKED = FIGHT_LOG + "pc_game: START packing entrance for stage=6 area=2 slot=0\n"
FIGHT_SAVES = {
    "good": (dict(log=FIGHT_PACKED, card=made_card({0x626, 0x622})), None),
    "nothing saved": (dict(log=FIGHT_LOG, card=made_card({0x626, 0x622})), "START saved nothing in the fight"),
    "no card": (dict(log=FIGHT_PACKED), "no card was written"),
    "damaged card": (dict(log=FIGHT_PACKED, card=made_card({0x626, 0x622}, damaged=True)), "the save is damaged"),
    "not begun": (dict(log=FIGHT_PACKED, card=made_card({0x622})), "not a save of the fight"),
    "won": (dict(log=FIGHT_PACKED, card=made_card({0x626, 0x622, 0x640})), "not a save of the fight"),
    "raid not lost": (dict(log=FIGHT_PACKED, card=made_card({0x626})), "the raid could still be won"),
}


@pytest.mark.parametrize("name", FIGHT_SAVES)
def test_fight_save(g, name):
    made, why = FIGHT_SAVES[name]
    g.make(**made)
    if why is None:
        card, was = g.fight_save("raid", "lost", g.seed)
        assert g.flag(card, 0x626) and was["steps"] == {0x622, 0x626}
        return
    with pytest.raises(AssertionError, match=re.escape("raid-lost: " + why)):
        g.fight_save("raid", "lost", g.seed)


PARTS = {
    "item": ("item",), "mission": ("mission",), "more": ("more",),
    "item not won": ("item", "again-item", "card", {9}, "['item']"),
    "boss left": ("item", "again-item", "card", {9, 0x59}, "['item']"),
    "won without the repair": ("item", "again-off", "card", WON, "['off']"),
    "won with the steps kept": ("mission", "again-keep", "card", WON, "['keep']"),
    "plain not won": ("mission", "again-plain", "card", {9}, "['plain']"),
    "any not won": ("more", "again-any", "card", {9}, "['any']"),
    "gift not seen": ("more", "again-gift", "end", END, "end state gift: []"),
    "end flag": ("item", "again-item", "end", dict(END, flags=END["flags"] | {0x5FF}), "end state item: ['flags']"),
    "end item": ("item", "again-item", "end", dict(END, items={1: 2}), "end state item: ['items']"),
    "end text": ("item", "again-item", "end", dict(END, texts=[7]), "end state item: ['texts']"),
    **{f"recorded play without {n:x}": ("item", "won", "end", dict(END, flags=END["flags"] - {n}), "the recorded play did not win") for n in sorted(WON)},
    "flag lost at every Continue": ("item", "again-off", "back", dict(UNREPAIRED, flags={9, 0x607}), "'continue off'"),
    "Continue adds a flag": ("item", "again-item", "back", dict(BACK, flags={0x100, 0x200}), "continue item: ['flags added']"),
    "Continue keeps a step": ("item", "again-item", "back", dict(BACK, flags={0x100, 0x607}), "continue item: ['steps left']"),
    "Continue costs life": ("item", "again-item", "back", dict(BACK, life=79), "continue item: ['life']"),
    "Continue costs all Zenny": ("item", "again-item", "back", dict(BACK, zenny=0), "continue item: ['zenny']"),
    "doors shut": ("item", "hall-item", "places", [(5, 1)], "'doors item']"),
    "doors never shut": ("item", "hall-off", "places", [(6, 2)], "'doors off']"),
}


@pytest.mark.parametrize("name", PARTS)
def test_mission_part(tmp_path, name):
    part, *wrong = PARTS[name]
    if not wrong:
        mission_part(MadeUp(tmp_path), part)
        return
    with pytest.raises(AssertionError, match=re.escape(wrong[-1])) as stop:
        mission_part(MadeUp(tmp_path, *wrong[:-1]), part)
    print(name, "->", str(stop.value).splitlines()[0])


def test_blind_continue_check(tmp_path, monkeypatch, capsys):
    """The part notices a Continue check that finds nothing."""
    monkeypatch.setitem(globals(), "continue_faults", lambda *a: [])
    with pytest.raises(AssertionError, match="planted no repair"):
        mission_part(MadeUp(tmp_path), "item")
    wrong = capsys.readouterr().out.split("not as wanted: ")[1]
    names = ("no repair", "a flag lost", "a flag added", "a step left", "an item lost", "an item twice", "zenny", "life")
    assert wrong == str(["planted " + n for n in names]) + "\n"


def test_twins_part(tmp_path):
    twins_part(MadeUp(tmp_path))
    for wrong in (("before", 2), ("other-stage", 1), ("rescued", 1)):
        with pytest.raises(AssertionError, match=f"twin {wrong[0]} {wrong[1]}"):
            twins_part(MadeUp(tmp_path, *wrong))


def test_picture_part(tmp_path, monkeypatch):
    monkeypatch.delenv("MJS_INPUTS", raising=False)
    for size in (None, 1000):
        if size:
            (tmp_path / "after-continue.png").write_bytes(b"x" * size)
        with pytest.raises(AssertionError, match="no picture"):
            picture_part(MadeUp(tmp_path))
    (tmp_path / "after-continue.png").write_bytes(b"x" * 1001)
    picture_part(MadeUp(tmp_path))


if __name__ == "__main__":
    assert len(sys.argv) == 3 and sys.argv[1] == "--play" and sys.argv[2] in ("picture", "item", "mission", "more", "twins", *FIGHTS), __doc__
    play(sys.argv[2])
