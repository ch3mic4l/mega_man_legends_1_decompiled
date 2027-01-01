#!/usr/bin/env python3
"""The 2.0 options together: every option alone, then every pair of their values, over scripted routes of the real game (`make pc-options-test`).

  .venv/bin/python tools/pc/optionpairs.py [--quick] [--sanitize [--runs-only]] [--jobs N] [--routes NAME ...] [--only KEY=VALUE[,KEY=VALUE...] ...] [--list] [--rules] [--high]
                                           [--disc CHD] [--keep DIR] [--mutant alone|together|play|memory|names|room|plain|sharp|background|halfway|focus|pointer|mouse] [--checks FILE]
                                           [--twins N [--until PASS] [--watch FROM-TO:FROM-TO] [--bytes cd:N+K]] [--one-screen]

The options and their values come from the program itself (`pc_game --list-options`), never from a list here, and so does what can be used:
each choice is tried with `--option`, and one the program greys is tried again beside every usable value until it works. What stays greyed is
printed as not covered with the program's reason. A row of the test sets some options in the player's own settings file and every other one to
the value that is 1.0's behaviour ("off": the recorder says which, OPTIONPAIRS_OFF; a player who has chosen nothing gets the defaults, which are
no longer off). The rows are everything off, the defaults (a player's, as --list-options prints them: one row of several options, judged as any
such row), each value alone, then a set (greedy, fixed seed) in which any two values of two options meet at least once. "Without an option" is
always: with that option off.

What must hold for an option is its `kind` in src/pc/features/options/option_checks.yaml, for a row the weakest kind of its options:
  draws only    the game's memory, clock, sound and saves are the same on every pass as without it, and the pictures are not
  changes time  the state at the route's marks is the same as with everything off (config/pc_options_routes.yaml; waits and what they move left out)
  changes play  the same on every pass as without it on a route where it is not used, and before it is used; from there on the test its entry names for
                that route judges this row (its settings, its recorded runs), or the state at the marks is the same. No such entry: a GAP
A value under an entry's `same` has to run as the option's off value does, pictures too; what it does elsewhere is printed as not covered. One under `hidden` has to
show nothing beside the value of the other option it names there (and something wherever that one is not set). One under `grows` draws only where
the picture's place in the window is larger than the picture in both directions (the recorder writes both sizes down for every picture shown, and
hashes the pictures of the two kinds apart): where it is not, the value has to show nothing and hides nothing. A row is also held to how its pictures
were shown: what the program calls a picture of the game straight from the High resolution renderer at the row's Resolution, drawn as many times
larger as Smooth edges says (the start-up text and black pictures may come from memory), or everything from memory without that renderer. With 60 FPS in the row some route has to show pictures
between two passes of the game; no run of a row without it may show one. "Upscaler quality" has to show nothing where FSR 2.3 and 3.1 draw as large with every quality
(`idle_quality`: Original and 2x), and something elsewhere; Resolution beside them has to show nothing where they draw as large as at Original
(`idle_resolution`: 2x with every quality, a larger one with a quality that brings it down to 2x). An entry's `seen` names the routes on
which its pictures have to be other ones than without it, and the moment before which they may not; `pairs` the values that stand in the rows of several
options (each value still runs alone; the others are printed as not covered beside other options), and under `beside` the values of another option beside
which every value stands in a row all the same.
The rules themselves need no program: every row of option_table.c that is built has an entry, and no entry is there for anything else (`rules`,
the first thing the command does, --rules alone before `make pc-options-test` builds, and tests/test_optionpairs.py's first test).
In a row of several, its `draws only` options are taken out (the rest must run the same on every pass), those and its `changes time` options (the
same state at the marks), each `changes play` option (above), and each option by itself (something must change, or the others switched it off). Always: the program ends by itself with
exit 0 at the route's last pass, every press went down, no sanitizer finding, no more dropped sound than everything off and its own options alone, the
settings are read and kept as written, the files of 1.0 are unchanged. That holds for every run that is started, also one that is only there to be
compared with: it fails the command by its own name. A failing row is run again with fewer options: the shortest set that fails is printed.

The game program is the built one with a recorder linked in (optionpairs_observer.c): a real window (SDL's dummy driver), the player's start-up,
but no waiting for real time and no sound device (so dropped device frames are not looked at). Everything lies under build/. --quick leaves the pairs out, and
the routes that go on from another route's save (named as not covered); --sanitize takes the program of build/pc-san, and with
--runs-only each row is run and not compared with other rows (a sanitizer looks for memory errors, not for pairs); --mutant switches on one of the wrong options of
tests/data/optionpairs_mutant.c. --high (make's VK=1) says that High resolution was asked for: a program that cannot start it, or greys it, stops the
command; without it those values are printed as not covered.
Exit 0 all hold, 1 a finding or a GAP (something the tool could not see), 2 it could not start.
"""
import argparse
from array import array
from concurrent.futures import ThreadPoolExecutor
import configparser
import contextlib
import gzip
import hashlib
import importlib.util
import itertools
import json
import os
from pathlib import Path
import random
import re
import shlex
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time
import wave

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import gpu_run  # noqa: E402
import option_twins  # noqa: E402
import pressscript  # noqa: E402

CHECKS = ROOT / "src/pc/features/options/option_checks.yaml"
ROUTES = ROOT / "config/pc_options_routes.yaml"
KINDS = ("draws only", "changes time", "changes play")   # from the strongest promise to the weakest
SEED = 20
OPTION_TABLE = ROOT / "src/pc/features/options/option_table.c"
OPTION_HEADER = ROOT / "src/pc/features/options/option_table.h"
BUILT_WORD = re.compile(r"[01]|PC_[A-Z0-9_]+")    # what a row's `.built` may hold: 1, 0 or a switch of option_table.c, and several of them joined by ||
NEW_ENTRY = ("add `{key}: {{kind: draws only | changes time | changes play, why: ...}}` to src/pc/features/options/option_checks.yaml in the option's own "
             "commit (docs/commands/pc.md, \"A new option's entry\")")
# The route on which an option was seen in the runs so far, where its entry has no `seen` (the logs of m7-fin20pairs, 2026-12-30 and 31: every other option that
# has to be seen was seen on the first route). It only says where to look first: what is not seen there is looked for on every other route.
LIKELY = {"graphics.fix_flicker": ("ruin",)}
SHRINK = 64         # at most so many smaller sets are tried for one failing row
WRAPS = ("pc_jev_top", "pc_hook_key_name", "pc_video_open_player", "pc_video_ticks_ms", "SDL_RenderPresent", "pc_video_vk_show", "pc_render_scale_start",
         "pc_render_scale_shown", "pc_video_present")
MUTANT_WRAPS = ("vkback_set_picture", "pc_video_set_picture", "pc_between_replay", "pc_render_scale_frame")      # what tests/data/optionpairs_mutant.c wraps besides (--mutant room, sharp, halfway, focus)
GAVE_UP = re.compile(r"^pc_game: (?:.*; using the (?:original|standard) renderer|Vulkan: .*; started again on .*|60 FPS cannot start; .*)$", re.M)    # renderer_opt.c, gpu_select.c, video.c, video_vk.c, frame_rate.c
ON_VULKAN = re.compile(r"^pc_game: renderer=vulkan \(.*\)$", re.M)     # renderer_opt.c, start()
HIGH = "high"       # the value of graphics.renderer that is the High resolution renderer (option_table.c, `renderers`)
SIXTY = ("graphics.frame_rate", "60")       # the value that shows pictures between two passes (option_table.c, `frame_rates`)
BETWEEN = re.compile(r"^optionpairs: (\d+) pictures in between$", re.M)        # the recorder, at the end of a run
# What a row has to be shown at, written down here and not taken from the program: the picture a Resolution multiplies and the largest factor
# (render_scale.c: PICTURE_W, PICTURE_H, PC_RENDER_SCALE_MAX), and how many times larger Smooth edges draws (smooth_edges.c).
PICTURE, LARGEST, SMOOTH = (320, 240), 8, {"off": 1, "on": 2}
TEMPORAL = ("fsr2.3", "fsr3.1")     # graphics.upscaler: these draw smaller than Resolution says, by the tenths of "Upscaler quality" (never under 2x)
TENTHS = {"native": 10, "quality": 15, "balanced": 17, "performance": 20, "ultra": 30}
NOT_FIT = re.compile(r"^pc_game: (?:scale \d+ does not fit this graphics device; using scale \d+.*|the window shows the picture at the original size: .*)$", re.M)   # render_scale.c
NOT_SMOOTH = re.compile(r"^pc_game: no Smooth edges.*$", re.M)      # smooth_edges.c
CARD_ARGS = ("--window", "--option", "graphics.renderer=high")   # what gpu_run.py is told of a run with the High resolution renderer: it has a window
SLOW = 10           # so many times a run's time limit when it draws with the High resolution renderer: the test's machines draw on the CPU
SLOW_CARD = 3       # and on a graphics card (inside tools/pc/gpu_run.py): a pass takes about 35 ms there at every Resolution, 7 ms without the
                    # renderer (MJS 261226-072731-18e5f1), so a run that hangs costs an hour, not three
SANITIZER = re.compile(r"ERROR: \w+Sanitizer|SUMMARY: \w+Sanitizer|runtime error:")
AUDIO = re.compile(r"^pc_game: audio: (\d+) frames over \d+ ticks from tick \d+ \((\d+) vblanks\).*, (\d+) dropped, \d+ skipped; .*cd_dropped (\d+)$", re.M)
HEARD = 64          # a sample louder than this (of 32768) in the second before a mark: something is heard there
GAME_CLOCK = range(0xC, 0x10)       # Game_play_frames, which the recorder leaves out of the `game` hash too
MOMENT = re.compile(r"cd:(\d+)\+(\d+)")
LEFT_OUT = re.compile(r"^optionpairs: (\d+) events of a mouse or keyboard that no hand of the route moved left out$", re.M)      # the recorder
FOCUS_LOST = re.compile(r"^optionpairs: focus lost at pass=(\d+)$", re.M)      # the recorder
HAND = re.compile(r"(?:cd:\d+)?\+\d+ (?:key \w+|tap \w+,\d+/\d+|click L|turn \d+|(?:look|stick) -?\d+,-?\d+|spray [0-9a-f]+,-?\d+) [1-9]\d*")     # a line of a route's `hands`
CARD = {"press", "saves", "files"}      # how a memory card is made (make_card)
MARK = re.compile(r"(cd:\d+\+\d+)((?: \w+=-?\w+)*)")
# What a record holds, written down here and not taken from what arrives: the fields of a pass line in the recorder's order, each with its form
# (the recorder's own, then those of pc_jev_state_text), and the bytes of the two records at a mark. Anything else is a GAP.
NUMBER, COUNT, BIT, HASH = r"-?\d+", r"\d+", "[01]", "[0-9a-f]{16}"
ACTOR = r"[fb]\d+(?::-?\d+){7}:[01]"
FIELDS = {
    **dict.fromkeys(("pass", "vblank", "cd", "since"), COUNT),
    **dict.fromkeys(("ram", "pad", "flags", "pieces", "player", "game", "pictures"), HASH),
    "start": COUNT, "pitch": NUMBER, "foes": f"(?:{ACTOR}(?:,{ACTOR})*)?",
    "stage": NUMBER, "win": COUNT, **dict.fromkeys(("x", "y", "z", "yaw", "hp", "gmode", "mode", "msg", "ask", "sel"), NUMBER), "txt": COUNT,
    **dict.fromkeys(("stun", "lock", "fire"), BIT), "rand_calls": COUNT,
    **dict.fromkeys(("chapter", "pending_chapter", "area", "step", "title"), NUMBER),
    **dict.fromkeys(("flag1a", "flag0", "flag4", "flag605", "flag606", "flag608", "flag609", "flag7e1", "flag21", "flag44", "flag53", "flag534",
                     "flag535", "flag536", "flag49", "flag607", "flag2a", "flag44b", "flag563", "flag4c8"), BIT),
    "wsel": NUMBER, "flag604": BIT, "flag521": BIT, "jump": BIT}
PASS_LINE = re.compile("P " + " ".join(f"{name}=({form})" for name, form in FIELDS.items()))
BYTES = {"player": 0x5F4, "game": 0x210}
SHARED = {}         # each value of a pass once, whatever run it is of: hundreds of runs of thousands of passes are held at a time
PART = re.compile(r"(player|game)\+0x([0-9A-F]+)\.\.0x([0-9A-F]+)")
SHOWN = ("after", "picture", "direct", "larger", "in_w", "in_h", "out_w", "out_h", "game")      # an S line of the recorder, after the pass it follows


class SetupError(Exception):
    pass


# --- the inputs ---------------------------------------------------------------------------------------------------------------------------

class UniqueLoader(yaml.SafeLoader):
    """SafeLoader takes the last of two equal keys; here that is an error."""


def unique_map(loader, node, deep=False):
    keys = [loader.construct_object(k, deep=True) for k, _ in node.value]
    if len(set(map(str, keys))) != len(keys):
        raise yaml.constructor.ConstructorError(None, None, "a key twice", node.start_mark)
    return yaml.SafeLoader.construct_mapping(loader, node, deep)


UniqueLoader.add_constructor(yaml.resolver.BaseResolver.DEFAULT_MAPPING_TAG, unique_map)


def load_yaml(path, top):
    try:
        doc = yaml.load(Path(path).read_text(), Loader=UniqueLoader)
    except (OSError, yaml.YAMLError) as e:
        raise SetupError(f"{path}: {e}") from None
    if not isinstance(doc, dict) or set(doc) != {"version", *top} or doc["version"] != 1:
        raise SetupError(f"{path}: want version: 1 and {', '.join(top)}")
    return doc


def load_checks(path=CHECKS, root=ROOT):
    """{key: {kind, why, used, switch, same}} of the checks file; `same`: {value: why the test's runs must show no difference from the default};
    `used`: {route: {from, test or marks, twin, with, leaves}}, where an option that changes play acts; `switch`: {value: the program's own switch};
    `hidden`: {value: {OPTION=VALUE: why it shows nothing beside that one}}, of an option that draws only; `once`: {OPTION=VALUE: {fields, why}},
    of one that changes play: beside that other value, these fields may differ on one single pass where this option is not used; `seen`:
    {route: {from, why}}, of one that draws only: there its pictures are other ones than without it, and not before that moment; `pairs`: {values, why, beside},
    of one that draws only: the values that stand in the rows of several options; `beside` (not needed): {OTHER=VALUE: why}, where the others stand too; `grows`: {value: why}, of one that draws only: the value draws
    only where the picture's place in the window is larger than the picture in both directions."""
    out = load_yaml(path, ["options"])["options"]
    for key, e in (out or {}).items():
        if not isinstance(e, dict) or not set(e) <= {"kind", "why", "used", "switch", "same", "hidden", "once", "seen", "pairs", "grows"} or e.get("kind") not in KINDS or not str(e.get("why") or "").strip():
            raise SetupError(f"{path}: {key}: want a kind of {KINDS} and a why")
        if "used" in e and (e["kind"] != "changes play" or not isinstance(e["used"], dict) or not e["used"]):
            raise SetupError(f"{path}: {key}: used: routes of a `changes play` option")
        switch = e.get("switch", {"-": "--x"})
        if not isinstance(switch, dict) or not switch or not all(isinstance(v, str) and re.fullmatch(r"--[a-z0-9-]+", str(w)) for v, w in switch.items()):
            raise SetupError(f"{path}: {key}: switch: want VALUE: --SWITCH")
        same = e.get("same", {"-": "-"})
        if not isinstance(same, dict) or not same or not all(isinstance(t, str) and t.strip() for kv in same.items() for t in kv):
            raise SetupError(f"{path}: {key}: same: want VALUE: why, both as text")
        hidden = e.get("hidden", {"-": {"a.b=c": "-"}})
        if (not isinstance(hidden, dict) or not hidden or ("hidden" in e and e["kind"] != "draws only")
                or not all(isinstance(v, str) and isinstance(beside, dict) and beside and all(re.fullmatch(r"[a-z0-9_.]+=\S+", str(o)) and str(o).split("=")[0] != key
                                                                                              and str(w or "").strip() for o, w in beside.items())
                           for v, beside in hidden.items())):
            raise SetupError(f"{path}: {key}: hidden: want VALUE: {{OTHER=VALUE: why}}, for an option that draws only")
        once = e.get("once", {"a.b=c": {"fields": ["ram"], "why": "-"}})
        if (not isinstance(once, dict) or not once or ("once" in e and e["kind"] != "changes play")
                or not all(re.fullmatch(r"[a-z0-9_.]+=\S+", str(o)) and str(o).split("=")[0] != key and isinstance(w, dict) and set(w) == {"fields", "why"}
                           and isinstance(w["fields"], list) and w["fields"] and set(map(str, w["fields"])) <= set(FIELDS) and str(w["why"] or "").strip() for o, w in once.items())):
            raise SetupError(f"{path}: {key}: once: want OTHER=VALUE: {{fields: [...], why}}, for an option that changes play")
        seen = e.get("seen", {"r": {"from": "cd:1+1", "why": "-"}})
        if (not isinstance(seen, dict) or not seen or ("seen" in e and e["kind"] != "draws only")
                or not all(isinstance(w, dict) and set(w) == {"from", "why"} and MOMENT.fullmatch(str(w["from"])) and str(w["why"] or "").strip() for w in seen.values())):
            raise SetupError(f"{path}: {key}: seen: want ROUTE: {{from: cd:N+K, why}}, for an option that draws only")
        pairs = e.get("pairs", {"values": ["-"], "why": "-"})
        beside = pairs.get("beside", {"a.b=c": "-"}) if isinstance(pairs, dict) else None
        if (not isinstance(beside, dict) or not beside or not all(re.fullmatch(r"[a-z0-9_.]+=\S+", str(o)) and str(o).split("=")[0] != key and str(w or "").strip()
                                                                  for o, w in beside.items())):
            raise SetupError(f"{path}: {key}: pairs: beside: want {{OTHER=VALUE: why}}")
        if (set(pairs) - {"beside"} != {"values", "why"} or ("pairs" in e and e["kind"] != "draws only") or not str(pairs["why"] or "").strip()
                or not isinstance(pairs["values"], list) or not pairs["values"] or not all(isinstance(v, str) for v in pairs["values"])
                or len(set(pairs["values"])) != len(pairs["values"])):
            raise SetupError(f"{path}: {key}: pairs: want {{values: [VALUE, ...], why}}, the values as text, for an option that draws only")
        grows = e.get("grows", {"-": "-"})
        if not isinstance(grows, dict) or not grows or ("grows" in e and e["kind"] != "draws only") or not all(isinstance(t, str) and t.strip() for kv in grows.items() for t in kv):
            raise SetupError(f"{path}: {key}: grows: want VALUE: why, both as text, for an option that draws only")
        for route, use in e.get("used", {}).items():
            if (not isinstance(use, dict) or not set(use) <= {"from", "test", "marks", "twin", "with", "leaves"} or ("test" in use) == ("marks" in use)
                    or not MOMENT.fullmatch(str(use.get("from"))) or not str(use.get("test", use.get("marks")) or "").strip()
                    or not isinstance(use.get("with", []), list) or not isinstance(use.get("leaves", {}), dict)
                    or not all(re.fullmatch(MOMENT.pattern + rf" (\w+|{PART.pattern})", str(f)) and str(w or "").strip() for f, w in use.get("leaves", {}).items())
                    or ("leaves" in use and "marks" not in use) or use.get("twin", "SQUARE") not in pressscript.BUTTONS):
                raise SetupError(f"{path}: {key}: used: {route}: want from: cd:N+K, and test: FILE::NAME or marks: why (leaves: {{cd:N+K FIELD: why}}, a field or player+0xA..0xB); "
                                 "twin: a button and with: [options] if needed")
            file, _, name = use.get("test", "").partition("::")
            if "test" in use and (not (root / file).is_file() or not re.search(rf"^def {re.escape(name)}\(case\):", (root / file).read_text(), re.M)):
                raise SetupError(f"{path}: {key}: no such test of a row: {use['test']}")
    return out or {}


def check_used(checks, routes, path=CHECKS):
    """`used` names routes there are, and options there are; a route that goes on from another one has no twin; `leaves` names a mark of the route
    and a field of the recorder, or bytes of one of the two records."""
    for key, e in checks.items():
        for name, use in e.get("used", {}).items():
            if name not in routes or not set(use.get("with", [])) <= set(checks) - {key} or ("twin" in use and routes[name].get("after")):
                raise SetupError(f"{path}: {key}: used: {name}: no such route or option, or a twin on a route that goes on from another")
            marks = {split_mark(m)[0] for m in routes[name].get("marks", [])}
            for mark, field in (left.split() for left in use.get("leaves", {})):
                part = PART.fullmatch(field)
                if mark not in marks or not (field in FIELDS or part and int(part[2], 16) <= int(part[3], 16) < BYTES[part[1]]):
                    raise SetupError(f"{path}: {key}: used: {name}: leaves: {mark} {field}: no such mark or field")
        for name in e.get("seen", {}):
            if name not in routes:
                raise SetupError(f"{path}: {key}: seen: {name}: no such route")


def split_mark(mark):
    """("cd:N+K", {field: value}) of a mark: the moment, and what the route has to show there."""
    m = MARK.fullmatch(mark)
    if not m:
        raise SetupError(f"not a mark: {mark!r}")
    return m[1], dict(f.split("=") for f in m[2].split())


def load_routes(path=ROUTES, root=ROOT):
    """The routes in order: name, press file, presses, frames, marks, unequal [{at: [cd:N+K], fields: [...], why}], after, card (its own one), card_files."""
    doc = load_yaml(path, ["card", "routes", "waits"])
    routes = {}
    if set(doc["card"] or {}) != CARD:
        raise SetupError(f"{path}: card: want press, saves and files")
    for name, e in doc["routes"].items():
        if not {"press", "frames", "marks"} <= set(e):
            raise SetupError(f"{path}: {name}: want press, frames and marks")
        if not set(e) <= {"what", "press", "hands", "frames", "marks", "unequal", "after", "card", "card_files"}:
            raise SetupError(f"{path}: {name}: an unknown field")
        if "card" in e and (not isinstance(e["card"], dict) or set(e["card"]) != CARD or e.get("after")):
            raise SetupError(f"{path}: {name}: card: want press, saves and files, on a route that does not go on from another one's save")
        presses = pressscript.parse_script((root / e["press"]).read_text(), min_hold=1)
        moments = [p["spec"] for p in presses]
        if not all(MOMENT.fullmatch(m) for m in moments) or not all(MARK.fullmatch(m) for m in e["marks"]) or not e["marks"]:
            raise SetupError(f"{path}: {name}: every press and mark is a cd:N+K moment, or a run that loads faster cannot follow it")
        if e.get("after") and e["after"] not in routes:
            raise SetupError(f"{path}: {name}: it runs after a route that is not above it")
        moments = [split_mark(m)[0] for m in e["marks"]]
        unequal = e.get("unequal") or []
        for u in unequal:
            if set(u) != {"at", "fields", "why"} or not u["at"] or not u["fields"] or not set(u["at"]) <= set(moments):
                raise SetupError(f"{path}: {name}: unequal: want at (moments of the route's marks), fields and why")
        hands = [line for line in (root / e["hands"]).read_text().splitlines() if line and not line.startswith("#")] if e.get("hands") else []
        if not all(HAND.fullmatch(h) for h in hands) or ("hands" in e and not hands) or (hands and hands[0].startswith("+")):
            raise SetupError(f"{path}: {name}: hands: want lines `cd:N+K` or `+K` (after the line above) and key, tap, click, turn, look, stick or spray, a name, passes")
        routes[name] = {**e, "presses": len(presses), "hand_count": len(hands), "unequal": unequal}
    for name, why in [*doc["waits"].items(), *((f, u["why"]) for r in routes.values() for u in r["unequal"] for f in u["fields"])]:
        part = PART.fullmatch(name)
        if not str(why or "").strip() or not (part or re.fullmatch(r"\w+", name)) or part and int(part[2], 16) > int(part[3], 16):
            raise SetupError(f"{path}: {name}: want a field or player+0xA..0xB / game+0xA..0xB, and a why")
    return doc["card"], routes, doc["waits"]


def listed(text):
    """[(key, values, default, reason)] of --list-options; a range is its ends and default. Second: what that leaves out, {key: why}."""
    out, left = [], {}
    for line in text.splitlines():
        cells = line.split("\t")
        if len(cells) != 7 or not re.fullmatch(r"[a-z_]+\.[a-z0-9_]+", cells[0]) or any(cells[0] == o[0] for o in out):
            raise SetupError(f"--list-options: not a line of the option table: {line!r}")
        key, values, default, reason = cells[0], cells[1], cells[2], cells[6]
        number = re.fullmatch(r"(\d+)\.\.(\d+)", values)
        if values == "-":
            left[key] = "it holds no value"
            continue
        if number:
            low, high = map(int, number.groups())
            chosen = sorted({low, int(default), high})
            if len(chosen) < high - low + 1:
                left[f"{key} (the values between {', '.join(map(str, chosen))})"] = "a range is run at its ends and its default"
            values = [str(v) for v in chosen]
        else:
            values = values.split("|")
        if default not in values or len(set(values)) != len(values):
            raise SetupError(f"--list-options: {key}: the default {default!r} is not one of {values}")
        out.append((key, values, default, reason))
    if not out:
        raise SetupError("--list-options printed no option")
    return out, left


def said_off(text):
    """({key: its off value}, the rest of the text) of the program's output under OPTIONPAIRS_OFF: the recorder's lines `optionpairs: off KEY VALUE`."""
    off, rest = {}, []
    for line in text.splitlines():
        m = re.fullmatch(r"optionpairs: off ([a-z_]+\.[a-z0-9_]+) (\S+)", line)
        if m and m[1] in off:
            raise SetupError(f"the recorder names {m[1]} twice among the off values")
        if m:
            off[m[1]] = m[2]
        else:
            rest.append(line)
    return off, "\n".join(rest)


def baseline(options, off):
    """(the options with the off value in the place of the default, {key: a player's default where it is not off}). The off value is what a row
    starts from; it has to be one of the values the row is run with, and the recorder has to name it for every option and for no other."""
    held = {k for k, _, _, _ in options}
    if set(off) - {k for k, v in off.items() if v == "-"} != held:
        raise SetupError(f"the recorder's off values are not those of the options of --list-options: {sorted(held ^ {k for k, v in off.items() if v != '-'})}")
    for key, values, _, _ in options:
        if off[key] not in values:
            raise SetupError(f"{key}: its off value {off[key]!r} is not one of the values it is run with, {values}")
    return [(k, vs, off[k], r) for k, vs, _, r in options], {k: d for k, _, d, _ in options if d != off[k]}


def defaults_row(player, needs, ask):
    """(the row of a player's defaults, {what of it is not covered: why}): the defaults that are not off, with what they need; one the program greys
    beside the others reads as off and is named."""
    row, left = {}, {}
    for key, value in player.items():
        if (key, value) in needs:
            row.update({**needs[key, value], key: value})
        else:
            left[f"{key}={value}, a player's default"] = "the program greys it (see its own line)"
    for key, why in ask(row).items():
        left[f"{key}={row.pop(key)}, a player's default, beside the other defaults"] = why
    return row, left


def not_in_options(source, keys):
    """The options the player's settings file does not keep under [options] (`.setting` or `.game_byte` in the table's source): set by --option."""
    rows = re.findall(r'^    \[PC_OPT_\w+\] = \{\.key = "([^"]+)"(.*?)(?=^    \[PC_OPT_|^\};)', source, re.M | re.S)
    if sorted(k for k, _ in rows) != sorted(keys) or len({k for k, _ in rows}) != len(rows):      # each once; the file's rows may stand in any order (see built)
        raise SetupError("option_table.c: its rows are not those of --list-options, each once")
    return {k for k, rest in rows if re.search(r"\.(setting|game_byte)\b", rest)}


def switches_of(source):
    """{name: is it on} of the build switches of option_table.c: `#ifndef NAME`, `#define NAME 0|1`, `#endif`, the value a program has that is
    built without -DNAME."""
    return {name: value == "1" for name, value in re.findall(r"^#ifndef (PC_[A-Z0-9_]+)\n#define \1 ([01])\n#endif$", source, re.M)}


def built_value(text, switches):
    """Is a row built, by the whole of its `.built = ...`: 1, 0, a switch of the file, or several of these joined by `||`. None: anything else."""
    words = [w.strip() for w in text.split("||")]
    if not all(BUILT_WORD.fullmatch(w) and (w in ("0", "1") or w in switches) for w in words):
        return None
    return any(w == "1" or switches.get(w, False) for w in words)


def built(source, header):
    """{key: is its row built} of the rows of option_table.c that hold a value, read from the source: no program is needed. The ids of
    option_table.h say which rows there are, and their order (the program's, and that of --list-options); a row that cannot be read is an error,
    never a row left out. The rows of the file may stand in another order than the ids: each names its id (`[PC_OPT_X] = `), so the compiler puts it
    in its place, and the file has them so since Pause in background (its row stands on the Game page, its id is the last)."""
    ids = re.search(r"^typedef enum \{\n((?: {4}PC_OPT_\w+,\n)+) {4}PC_OPT_COUNT\n\} PcOptionId;", header, re.M)
    rows = re.findall(r'^    \[(PC_OPT_\w+)\] = \{\.key = "([^"]+)"(.*?)(?=^    \[PC_OPT_|^\};)', source, re.M | re.S)
    order = re.findall(r"PC_OPT_\w+", ids[1]) if ids else []
    if not ids or len(set(order)) != len(order) or sorted(i for i, _, _ in rows) != sorted(order):
        raise SetupError("option_table.c: its rows are not the ids of option_table.h, each once")
    rows.sort(key=lambda row: order.index(row[0]))
    out, keys, switches = {}, [key for _, key, _ in rows], switches_of(source)
    for _, key, rest in rows:
        state = re.findall(r"\.built = ([^,}]*)[,}]", rest)       # the whole initializer, up to the next field or the row's end
        value = built_value(state[0], switches) if len(state) == 1 else None
        if value is None or rest.count(".built") != 1 or keys.count(key) != 1:
            raise SetupError(f"option_table.c: {key}: want one row with one `.built = ` of 1, 0 or a switch the file defines "
                             f"({', '.join(switches) or 'none'}), or several joined by ||; found {state}")
        if not re.search(r"\.kind = PC_OPTION_ACTION\b", rest):       # an action holds no value: nothing to set, nothing to compare
            out[key] = value
    return out


def rules(checks, rows):
    """What is wrong between the checks file and the table, a line each: a built row without an entry, an entry for no row that is built. An entry
    with `switch` is for a row the program still greys."""
    out = [f"option_checks.yaml: no entry for {key}, whose row in option_table.c is built: {NEW_ENTRY.format(key=key)}"
           for key, there in rows.items() if there and key not in checks]
    return out + [f"option_checks.yaml: {key}: an entry for no row of option_table.c that is built" + (" (or, with `switch`, not built yet)" if key in rows else "")
                  + ": take it out, or build the row in the same commit" for key, e in checks.items() if not rows.get(key) and not (key in rows and "switch" in e)]


# --- what can be used, and the rows ---------------------------------------------------------------------------------------------------------

def slow(row, env=os.environ):
    """So many times the time limit of a run of `row`."""
    return 1 if row.get("graphics.renderer") != HIGH else SLOW_CARD if gpu_run.CARD in env else SLOW


def refusals(program, row, high=False, cache={}):  # noqa: B006
    """{key: reason}: the values of `row` the program says have no effect. It is started without a disc, so it ends right after that.
    `high`: High resolution was asked for, so an answer given after Vulkan could not start is none: it greys what the row would have shown."""
    at = (str(program), high, tuple(sorted(row.items())))
    if at not in cache:
        args = [str(program), *itertools.chain(*(("--option", f"{k}={v}") for k, v in sorted(row.items()))), "--chd", "no-disc.chd"]
        # OPTIONPAIRS_ASKED: the recorder tells the scale the size of the test's window, which a program without a disc never opens
        p = subprocess.run(args, capture_output=True, text=True, timeout=60, env={**os.environ, "OPTIONPAIRS_ASKED": "1"})
        drew = gpu_run.check_asked(p.stderr, args, f"optionpairs asks about {show(row)}")   # in a card run gpu_run.py sees this program too
        if drew:
            raise SetupError(f"asking the program about {show(row)}: {drew}")
        cannot = next(filter(gpu_run.CANNOT_RE.fullmatch, p.stderr.splitlines()), None)
        if high and cannot:
            raise SetupError(f"High resolution was asked for (--high), and its rows cannot run: asked about {show(row)}, the program says: {cannot}")
        said = [line for line in p.stderr.splitlines() if line.startswith("pc_game: --option ")]
        found = [re.fullmatch(r"pc_game: --option (\S+) has no effect: (.+)", line) for line in said]
        if p.returncode != 2 or "--option:" in p.stderr or "no-disc.chd" not in p.stderr or not all(found) or any(m[1] not in row for m in found):
            raise SetupError(f"asking the program about {show(row)}: exit {p.returncode}: {p.stderr.strip()[-300:]}")
        cache[at] = {m[1]: m[2] for m in found}
    return cache[at]


def usable(options, ask):
    """({(key, value): the other values it needs}, {(key, value): why not}) for every value; ask(row) -> {key: reason}."""
    needs, reason = {}, {}
    for key, values, default, _ in options:
        for v in values:
            why = ask({key: v})
            if key in why:
                reason[key, v] = why[key]
            else:
                needs[key, v] = {}
    grown = True
    while grown and reason:     # a value whose need has a need of its own is found in a later turn
        grown = False
        for key, v in sorted(reason):
            for (other, w), more in sorted(needs.items(), key=lambda n: (len(n[1]), n[0])):     # the fewest options first
                row = {**more, other: w}
                if other != key and key not in row and not ask({**row, key: v}):
                    needs[key, v] = row
                    del reason[key, v]
                    grown = True
                    break
    for key, values, default, _ in options:     # a default that is greyed reads as another value: the row does something only where it is not
        if (key, default) in reason:
            for v in values:
                if needs.pop((key, v), None) is not None:
                    reason[key, v] = f"as without the option ({reason[key, default]})"
        else:
            for v in values:
                if (key, v) in needs:
                    needs[key, v] = {**needs[key, default], **needs[key, v]}
    return needs, reason


def paired(checks, needs, default, path=CHECKS):
    """({key: the values that stand in pairs}, {what that leaves out: why}) of the entries' `pairs`: values that can be used, none the default, and at
    least one usable value left out, or the entry says nothing. An option this program greys altogether (no value besides the default can be used:
    Resolution in a program built without the High resolution renderer) stands in no row, so its `pairs` is not asked here; its values are
    already printed as not covered with the program's reason. One usable value is enough for the rule to hold again."""
    only, left = {}, {}
    for key, e in ((k, e) for k, e in checks.items() if "pairs" in e):
        values = e["pairs"]["values"]
        if key in default and not any(o == key and v != default[key] for o, v in needs):
            continue
        rest = [v for o, v in needs if o == key and v != default.get(key) and v not in values]
        if not all((key, v) in needs and v != default[key] for v in values) or not rest:
            raise SetupError(f"{path}: {key}: pairs: want values that can be used, besides the default, and at least one such value left out")
        only[key] = values
        named = "".join(f", and beside {other}" for other in e["pairs"].get("beside", {}))
        left.update({f"{key}={v} beside the values of other options (it runs alone{named})": e["pairs"]["why"] for v in rest})
    return only, left


def beside_rows(checks, needs, default, only, rows, ask, path=CHECKS):
    """The rows that `beside` of the entries' `pairs` asks for: each usable value `pairs` leaves out, with the named value of the other option and what the
    two need, unless one of `rows` holds the two already. A pair the program does not take together stops: the entry names a value beside which there
    is nothing to run."""
    out = []
    for key, other, value in ((k, o.split("=", 1), v) for k in only for o in checks[k]["pairs"].get("beside", {}) for q, v in needs if q == k):
        if tuple(other) not in needs or other[1] == default[other[0]]:
            raise SetupError(f"{path}: {key}: pairs: beside {'='.join(other)}: want a value that can be used, besides the default")
        pair = {key: value, other[0]: other[1]}
        if value == default[key] or value in only[key] or any(pair.items() <= row.items() for row in rows):
            continue
        row = {**needs[key, value], **needs[tuple(other)], **pair}
        no = {k: why for k, why in ask({**default, **row}).items() if k in row}
        if no:
            raise SetupError(f"{path}: {key}: pairs: beside {'='.join(other)}: the program does not take {show(row)} together: {'; '.join(no.values())}")
        out.append(row)
    return out


def pairs_of(row, keys):
    return {frozenset(p) for p in itertools.combinations([(k, row[k]) for k in keys], 2)}


def cover(options, needs, ask, seed=SEED, only=None, first=()):
    """(rows, impossible): full rows that together with everything off, each value alone and the rows `first` hold every pair of usable values;
    impossible: {pair: reason} for two values the program itself does not take together: beside what the two need, beside a full row, and beside
    each usable value of every other option in turn (with what that one needs), the fewest options first. The reason names how many settings were
    tried. `only`: {key: values}, of an option the values that stand
    in pairs (and its off value); its other values run alone. "default" below is the off value, what a row starts from."""
    default = {k: d for k, _, d, _ in options if any(o == k for o, _ in needs)}
    domain = {k: [v for v in values if (k, v) in needs and (k not in (only or {}) or v in only[k] or v == default[k])] for k, values, _, _ in options if k in default}
    keys, rng, impossible, rows = list(default), random.Random(seed), {}, []
    todo = set(itertools.chain(*(pairs_of(dict(zip((a, b), vs)), (a, b)) for a, b in itertools.combinations(keys, 2)
                                 for vs in itertools.product(domain[a], domain[b]))))

    def held(row):
        no = ask(row)
        return pairs_of(row, [k for k in keys if k not in no])

    for row in [default, *({**default, **more, k: v} for (k, v), more in needs.items() if v in domain[k]), *({**default, **r} for r in first)]:
        todo -= held(row)
    while todo:
        pair = rng.choice(sorted(todo, key=sorted))
        fixed = {}
        for k, v in sorted(pair):
            fixed.update({n: w for n, w in needs[k, v].items() if n not in dict(pair)})
        fixed.update(dict(pair))
        small = {**default, **fixed}
        for k in rng.sample(keys, len(keys)):
            if k in fixed:
                continue
            best = None
            for v in rng.sample(domain[k], len(domain[k])):
                more = {**needs[k, v], k: v}
                if any(fixed.get(n, w) != w for n, w in more.items()):
                    continue
                score = len(pairs_of({**fixed, **more}, [*fixed, *(n for n in more if n not in fixed)]) & todo)
                if best is None or score > best[0]:
                    best = (score, more)
            fixed.update(best[1] if best else {k: default[k]})
        for row in ({**default, **fixed}, small):
            if pair in held(row):
                no = ask(row)       # what the program greys here stays at its default
                rows.append({k: v for k, v in row.items() if v != default[k] and k not in no})
                todo -= held(row)
                break
        else:
            tried, both = 2, dict(pair)
            for (k, v), more in sorted(needs.items(), key=lambda n: (len(n[1]), n[0])):
                extra = {**more, k: v}
                if v == default[k] or any(n in both for n in extra):      # the pair's own two values stay as they are
                    continue
                row, tried = {**small, **extra}, tried + 1
                if pair in held(row):
                    no = ask(row)
                    rows.append({k: v for k, v in row.items() if v != default[k] and k not in no})
                    todo -= held(row)
                    break
            else:
                no = ask(small)
                impossible[pair] = "; ".join(sorted(set(no.values()))) + f" ({tried} settings tried: what the two need, a full row, and each usable value of every other option beside them)"
                todo.discard(pair)
    return rows, impossible


def without(row, gone, ask):
    """The row with as many of the options `gone` taken out as the others allow: one that another option needs stays."""
    rest = dict(row)
    for _ in gone:
        for k in sorted(gone & set(rest)):
            less = {o: v for o, v in rest.items() if o != k}
            if not set(ask(less)) - gone:
                rest = less
    return rest


def drop(row, key, ask):
    """The row without `key` and without what needs it."""
    rest = {k: v for k, v in row.items() if k != key}
    while no := ask(rest):
        rest = {k: v for k, v in rest.items() if k not in no}
    return rest


def show(row):
    return " ".join(f"{k}={v}" for k, v in sorted(row.items())) or "everything off"


# --- the program and its runs -----------------------------------------------------------------------------------------------------------------

def link(build, out, mutant=False):
    """The program of `build` with the recorder linked in."""
    def compiled(source, *flags):
        obj = out / (Path(source).stem + ".o")
        subprocess.run(["gcc", "-std=gnu17", "-O2", "-g", "-DVERSION_PC", "-funsigned-char", "-fno-pie", "-Wall", "-Wextra", "-Werror", *flags,
                        *(f"-I{d}" for d in ("include", "src/pc/sdl", "src/pc/runtime", "src/pc/game", "src/pc/cd", "build/pc/sdl3/install/include")),
                        "-c", str(source), "-o", str(obj)], cwd=ROOT, check=True)
        return str(obj)

    graph = f"{build}/build.ninja"
    command = subprocess.check_output(["ninja", "-f", graph, "-t", "commands", f"{build}/pc_game"], cwd=ROOT, text=True).splitlines()[-1]
    env = {**os.environ, "PKG_CONFIG_PATH": str(ROOT / "build/pc/sdl3/install/lib/pkgconfig")}
    sdl = subprocess.check_output(["pkg-config", "--static", "--libs", "sdl3"], env=env, text=True).strip()
    command, n = re.subn(r"\$\(.*?pkg-config --static --libs sdl3\)", lambda _: sdl, command)
    args = shlex.split(command)
    if n != 1 or args.count("-o") != 1:
        raise SetupError(f"{graph}: not the link command this tool knows")
    args[args.index("-o") + 1] = str(out / "pc_game")
    first = [compiled("tools/pc/optionpairs_observer.c")]
    if mutant:
        first.append(compiled("tests/data/optionpairs_mutant.c"))
    at = args.index("-o") + 2
    subprocess.run([*args[:at], *first, *args[at:], *(f"-Wl,--wrap={w}" for w in (*WRAPS, *(MUTANT_WRAPS if mutant else ())))], cwd=ROOT, check=True)
    return out / "pc_game"


def files_of(home):
    return {str(p.relative_to(home)): hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(home.rglob("*")) if p.is_file()}


def sections(path):
    ini = configparser.RawConfigParser(strict=True, delimiters=("=",), comment_prefixes=("#",))
    ini.optionxform = str
    ini.read_string(path.read_text())
    return {s: dict(ini[s]) for s in ini.sections()}


def wrong_fields(line):
    """Why a pass line is not one: what is missing, unknown, twice, out of order or of another form than FIELDS says."""
    cells = [f.partition("=") for f in line.split(" ")[1:]]
    names = [name for name, _, _ in cells]
    out = [f"{what}: {', '.join(found)}" for what, found in (
        ("missing", [n for n in FIELDS if n not in names]), ("unknown", [n or "(empty)" for n in names if n not in FIELDS]),
        ("twice", sorted({n for n in names if names.count(n) > 1})),
        ("not of its form", [f"{n}={v[:40]}" for n, _, v in cells if n in FIELDS and not re.fullmatch(FIELDS[n], v)])) if found]
    return "; ".join(out) or "the fields are in another order"


def parse_record(text, keys, marks):
    """(options {key: (stored, used)}, passes [{field: value}], end {passes, presents, pictures, hash, parts, shown, last, places}) of a recorder file;
    ValueError when it is not whole: `keys` are the options it has to name, at the first pass and again at the end (`last`), `marks` the moments at
    which it has to hold the two records' bytes, if it came there; `shown`: how the pictures came to the window, a dict of SHOWN for every change;
    `places`: {True: (hash, pictures) of the pictures seen whose place in the window was larger in both directions, False: of the others}."""
    options, passes, end, parts, shown, last, places = {}, [], None, {}, [], {}, None
    for line in text.splitlines():
        kind, _, rest = line.partition(" ")
        if end is not None:
            raise ValueError("a line after the end")
        if kind == "O" and not passes and len(rest.split()) == 3:
            key, stored, used = rest.split()
            if key in options or key not in keys:
                raise ValueError(f"the option {key} is {'named twice' if key in options else 'not one of the program'}")
            options[key] = (stored, used)
        elif kind == "P" and not last:
            whole = PASS_LINE.fullmatch(line)
            if not whole:
                raise ValueError(f"a pass line after pass {len(passes)}: {wrong_fields(line)}")
            fields = dict(zip(FIELDS, (SHARED.setdefault(v, v) for v in whole.groups())))
            if fields["pass"] != str(int(passes[-1]["pass"]) + 1 if passes else 1):
                raise ValueError(f"pass {fields['pass']} is out of order")
            passes.append(fields)
        elif kind == "B" and passes and not last and len(rest.split()) == 2:
            name, data = rest.split()
            at = parts.setdefault(int(passes[-1]["pass"]), {})
            if name in at or len(bytes.fromhex(data)) != BYTES.get(name):
                raise ValueError(f"the bytes of {name}: twice, of another size or of no record this tool knows")
            at[name] = bytes.fromhex(data)
        elif kind == "S" and options and not last and re.fullmatch(r"\d+(?: \d+){6} [01]", rest):
            shown.append(dict(zip(SHOWN, (len(passes), *map(int, rest.split())))))
        elif kind == "H" and last and places is None and re.fullmatch(rf"{HASH} \d+ {HASH} \d+", rest):
            grown, n, flat, m = rest.split()
            places = {True: (grown, int(n)), False: (flat, int(m))}
        elif kind == "Q" and passes and len(rest.split()) == 3:
            key, stored, used = rest.split()
            if key in last or key not in keys:
                raise ValueError(f"at the end the option {key} is {'named twice' if key in last else 'not one of the program'}")
            last[key] = (stored, used)
        elif kind == "E" and re.fullmatch(rf"\d+ \d+ \d+ {HASH} \d+", rest):
            end = dict(zip(("passes", "presents", "pictures"), map(int, rest.split()[:3])), hash=rest.split()[3], named=int(rest.split()[4]))
        else:
            raise ValueError(f"not a line of the recorder: {line[:80]!r}")
    if end is None or end["passes"] != len(passes) or not passes or not options:
        raise ValueError("the record has no end")
    if set(options) != set(keys) or set(last) != set(keys):
        raise ValueError(f"no line of the options {', '.join(sorted(set(keys) - set(options))) or 'at the end: ' + ', '.join(sorted(set(keys) - set(last)))}")
    if end["pictures"] and not shown:
        raise ValueError("pictures were seen, and no line says how one came to the window")
    if places is None or places[True][1] + places[False][1] != end["pictures"]:
        raise ValueError("the pictures with a larger place in the window and the others are not counted, or are not all the pictures seen")
    for grows in (True, False):
        if places[grows][1] and not any(larger(s) == grows for s in shown):
            raise ValueError(f"pictures were seen {'with' if grows else 'without'} a larger place in the window, and no line says how one came there")
    marked = {int(p["pass"]): m for p in passes if (m := f"cd:{p['cd']}+{p['since']}") in marks}
    if set(parts) != set(marked) or any(set(at) != set(BYTES) for at in parts.values()):
        raise ValueError("the bytes of the two records are not there at every mark, or somewhere else")
    end["parts"] = {marked[n]: parts[n] for n in sorted(parts, reverse=True)}      # of two passes at one moment the first, as in at_marks
    end["shown"], end["last"], end["places"] = shown, last, places
    return options, passes, end


def press_without(path, button, out):
    """(the press file `path` written to `out` without one button, its presses)."""
    kept = []
    for p in pressscript.parse_script(path.read_text(), min_hold=1):
        rest = [b for b in p["button"].split("+") if b != button]
        kept += [f"{p['spec']} {'+'.join(rest)},{p['hold']}\n"] if rest else []
    out.write_text("".join(kept))
    return out, len(kept)


OWN_LINE = re.compile(r"(pc_game|gpu_select|optionpairs): |\s*$")


def foreign(text, most=6):
    """The lines of a run's log that are not the program's own (a library's error, written where the program's last line says nothing: a
    window system that ends the program in its exit handlers prints before the buffered report lines), for a run with a bad exit status."""
    lines = [line.strip()[:200] for line in text.splitlines() if not OWN_LINE.match(line)]
    return f"; {len(lines)} lines of the log are not the program's own, the first: {lines[:most]}" if lines else "; every line of the log is the program's own"


def fits(out_w, out_h):
    """The scale that Resolution = display stands for where a picture's place in the window is out_w x out_h: the smallest whole number of times
    the game's picture that covers the place, the largest scale at most (docs/pc-port/options-together.md, "Options together")."""
    return max(1, min(LARGEST, max(-(-out_w // PICTURE[0]), -(-out_h // PICTURE[1]))))


def drawn(row, scale):
    """The scale the renderer draws at where Resolution stands for `scale`: FSR 2.3 and 3.1 draw at that size divided by the ratio of "Upscaler
    quality", rounded up, and at 2x at least (docs/design-2.0/upscalers-plan.md, "Live"; option_table.c, pc_option_drawn_scale); None: a quality
    the tool does not know."""
    if row.get("graphics.upscaler") not in TEMPORAL:
        return scale
    tenths = TENTHS.get(row.get("graphics.upscaler_quality"))
    return tenths and max(2, -(-scale * 10 // tenths))


def idle_quality(row, off):
    """Why "Upscaler quality" has nothing to show in this row, or None: at this Resolution FSR 2.3 and 3.1 draw as large with it as with its off
    value (at Original and 2x every quality draws 2x). With Resolution = display the window decides, and in the test's windows (3 and 4 times) it shows."""
    key, held = "graphics.upscaler_quality", {**off, **row}
    number = re.fullmatch(r"([1-9])x", held.get("graphics.resolution") or "")
    scale = int(number[1]) if number else 1 if held.get("graphics.resolution") == "original" else None
    if key not in row or scale is None or held.get("graphics.upscaler") not in TEMPORAL or drawn(held, scale) is None or drawn(held, scale) != drawn({**held, key: off.get(key)}, scale):
        return None
    return f"graphics.resolution={held['graphics.resolution']}"


def idle_resolution(row, off, shown):
    """Why Resolution has nothing to show in this row, or None: FSR 2.3 and 3.1 draw as large with it as at its off value (2x, their least), and what
    they make of it is as large as the window either way. `shown`: the S lines of the row's runs; Resolution = display stands for a scale at each place
    in the window that a picture straight from the renderer had. One place where it is drawn larger, or none known, and it has to show something."""
    key, held = "graphics.resolution", {**off, **row}
    if key not in row or held.get("graphics.upscaler") not in TEMPORAL or off.get(key) != "original" or drawn(held, 1) is None:
        return None
    number = re.fullmatch(r"([1-9])x", row[key])
    scales = {int(number[1])} if number else {fits(s["out_w"], s["out_h"]) for s in shown if s["direct"]} if row[key] == "display" else set()
    if not scales or any(drawn(held, scale) != drawn(held, 1) for scale in scales):
        return None
    return f"graphics.upscaler={held['graphics.upscaler']} graphics.upscaler_quality={held.get('graphics.upscaler_quality')}"


def larger(s):
    """Is the place of this picture (an S line) in the window larger than the picture in both directions? What FSR 1 needs to draw at all
    (docs/pc-port/fsr-1.md, "FSR 1")."""
    return s["out_w"] > s["in_w"] and s["out_h"] > s["in_h"]


def shown_wrong(row, shown):
    """What the pictures of a run were shown at that the row does not say: [finding]. `row` holds every option (what is not set, at its off value);
    `shown`: the recorder's S lines. With the High resolution renderer a picture that the program calls the game's comes straight from the renderer,
    and whatever comes straight from it is at the row's Resolution (a number of times; display: `fits` of the place that very line names; original:
    once), or at what FSR 2.3 and 3.1 draw for it (`drawn`), drawn as many times larger as Smooth edges says; what is not the game's picture (the start-up text, a black picture, a film's frame) may
    come from memory, and a run without any picture of the game shows nothing of the row. Without the renderer every picture comes from memory.
    A renderer that had no room and went on smaller is found here, whatever it printed."""
    high, value, smooth = row.get("graphics.renderer") == HIGH, row.get("graphics.resolution"), row.get("graphics.smooth_edges")
    number = re.fullmatch(r"([1-9])x", value or "")
    if high and (smooth not in SMOOTH or not (number or value in ("original", "display"))):
        return [f"GAP: the tool does not know what graphics.resolution={value} and graphics.smooth_edges={smooth} are shown at"]
    if high and drawn(row, 1) is None:
        return [f"GAP: the tool does not know what graphics.upscaler={row['graphics.upscaler']} draws at with graphics.upscaler_quality={row.get('graphics.upscaler_quality')}"]
    fsr = "".join(f" {k}={row[k]}" for k in ("graphics.upscaler", "graphics.upscaler_quality")) if row.get("graphics.upscaler") in TEMPORAL else ""
    bad = []
    for s in shown:
        want = (0, 1) if not high else (drawn(row, int(number[1]) if number else 1 if value == "original" else fits(s["out_w"], s["out_h"])), SMOOTH[smooth])
        if high and not s["game"] and not s["direct"]:
            continue
        if (s["direct"], s["larger"]) != want or (s["game"] and not high):
            was, to = ("at %dx" % n if n else "from memory at the original size" for n in (s["direct"], want[0]))
            bad.append("{}shown {}, drawn {} times larger (picture {}, after pass {}: {}x{} into {}x{} of the window), not {}, drawn {} times larger, as "
                       "graphics.renderer={} graphics.resolution={} graphics.smooth_edges={}{} say".format(
                           "the game's picture " if s["game"] else "", was, s["larger"], s["picture"], s["after"], s["in_w"], s["in_h"], s["out_w"],
                           s["out_h"], to, want[1], row.get("graphics.renderer"), value, smooth, fsr))
    bad = bad[:1] + ([f"and {len(bad) - 1} more changes of how the pictures were shown that the row does not say"] if len(bad) > 1 else [])
    if high and shown and not any(s["game"] for s in shown):
        bad.append("no picture of the game came to the window (the program called none one), so nothing shows what the High resolution renderer "
                   "was shown at")
    return bad


def placed(runner, row, less, names, key, by, show):
    """[(route, finding)] of `key` in `row` against the runs of `less` (the row without it), for a value that draws only where a picture's place
    in the window is larger than the picture in both directions (`by` None), or that such a value `by` hides. The recorder hashes the pictures
    with such a place and the others apart, so a row that has both gets a verdict for each: the first value has to show nothing among the others
    and something among those with a larger place; the hidden one the other way round. With the High resolution renderer the pictures that came
    from memory alone (the start-up text, black) need not show a change: only a kind of place that held a picture straight from the renderer has to."""
    what, beside, high = f"{key}={row[key]}", f" beside {by}" if by else "", row.get("graphics.renderer") == HIGH
    out, could, seen = [], 0, False
    for name in names:
        ref, bad = compared(runner, less, name)
        if bad:
            return [(name, f) for f in bad]
        ends = [r.get("end") or {} for r in (runner.get(row, name), ref)]
        if any(not e.get("shown") or "places" not in e for e in ends):
            return [("all", f"GAP: a run has no record of how its pictures were shown, so nothing says whether {what}{beside} has to be seen")]
        odd = next((s for e in ends for s in e["shown"] if s["direct"] and s["in_w"] * PICTURE[1] != s["in_h"] * PICTURE[0]), None)
        if odd:     # the place the recorder names is that of a 320x240 picture
            return [("all", f"GAP: a picture of {odd['in_w']}x{odd['in_h']} is not 4:3, so its place in the window is not known and nothing says "
                            f"whether {what}{beside} has to be seen")]
        for grows in (True, False):
            (a, n), (b, m) = (e["places"][grows] for e in ends)
            lines = [s for s in ends[0]["shown"] if larger(s) == grows]
            sizes = ", ".join(sorted({f"{s['in_w']}x{s['in_h']} into {s['out_w']}x{s['out_h']}{'' if grows else ' (no larger)'}" for s in lines}))
            if n != m:
                return [(name, f"GAP: {n} pictures {'with' if grows else 'without'} a larger place in the window, {m} with {show(less)}, so nothing "
                               f"says whether {what}{beside} has to be seen")]
            if not n:
                continue
            if grows == (by is None):       # here it has to be seen
                if not high or any(s["direct"] for s in lines):
                    could, seen = could + 1, seen or a != b
            elif a != b:
                out.append(("all", f"{what} has to show nothing beside {by} (`hidden` in the checks file), and does" if by else
                                   f"{what} has to show nothing where no picture has a larger place in the window than its own size "
                                   f"(`grows` in the checks file; {sizes}), and does"))
    if could and not seen:
        out.append(("all", f"GAP: no picture is another one than with {show(less)}, so nothing shows that {key} ran"))
    return sorted(set(out))


class Runner:
    """Runs of one program; a (row, first route) is run once and its later routes (`after`) follow in the same home."""

    def __init__(self, program, disc, card, routes, work, jobs, keep=None, sanitize=False, by_command=frozenset(), switches=None, keys=(), mutant=None, off=None, cards=None, one_screen=False):
        self.cards = cards or {}    # {route: the card of its own it starts with}; every other route starts with `card`
        self.program, self.disc, self.card, self.routes, self.work, self.keep = program, disc, card, routes, work, keep
        self.off = off or {}        # {key: its off value}: written for every option a row does not set, or a player's defaults would be in force
        self.by_command, self.switches, self.keys, self.mutant = by_command, switches or {}, keys, mutant
        self.timeout = 3600 if sanitize else 1200
        self.one_screen, self.watch, self.bytes = one_screen, None, None
        self.pool = ThreadPoolExecutor(jobs)
        self.runs = {}
        self.group = {}
        self.began, self.ended, self.count = time.monotonic(), 0, threading.Lock()      # for the line of each finished route
        for name, r in routes.items():
            self.group[name] = self.group[r["after"]] if r.get("after") else name

    def start(self, row, route, again=False, less=None):
        """`less`: a button that is not pressed on this route (the first of its home), for the twin of an option's test. `again`: another run of the
        same; a number from 2 on for more than one (--twins)."""
        first = self.group[route]
        if less and first != route:
            raise SetupError(f"no twin of {route}: it goes on from {first}")
        at = (tuple(sorted(row.items())), first, again, less)
        if at not in self.runs:
            self.runs[at] = self.pool.submit(self.home_run, dict(row), first, len(self.runs), less, again)
        return self.runs[at]

    def get(self, row, route, again=False, less=None):
        """{found: [...], passes, end, wav, card, files, settings, dropped, seconds} of the run; an exception of its own is a finding too."""
        try:
            return self.start(row, route, again, less).result()[route]
        except Exception as e:  # noqa: BLE001 - whatever stopped the run, it did not pass
            return {"found": [f"GAP: the run stopped: {type(e).__name__}: {e}"], "passes": None}

    def home_run(self, row, first, number, less=None, again=False):
        folder = self.work / f"run{number}"
        config, data = folder / "home/.config/mml-pc", folder / "home/.local/share/mml-pc"
        config.mkdir(parents=True)
        data.mkdir(parents=True)
        (config / "config.ini").write_text(f"[game]\ndisc={self.disc}\nscale=2\n[audio]\nvolume=60\n[keyboard]\ncross=K\n")
        settings = config / "config-2.0.ini"
        settings.write_text(f"[game]\ndisc={self.disc}\nscale=2\n[audio]\nvolume=70\n[mouse]\nsquare=left\n[keyboard]\ncross=K\nright=Right\nok=O\n[options]\n"
                            + "".join(f"{k}={v}\n" for k, v in sorted({**self.off, **row}.items()) if k not in self.by_command and k not in self.switches))
        shutil.copyfile(self.cards.get(first, self.card), data / "card1.mcd")
        out = {}
        # In a card run each home has a hidden screen to itself. On a common one every window that opens takes the focus from another game, whose
        # keys then go up: `arrival` with a press two passes short was "not as without its drawing options" (MJS 261230-224314-d149a8)
        own = contextlib.nullcontext(({}, list))
        if row.get("graphics.renderer") == HIGH and gpu_run.CARD in os.environ and not self.one_screen:
            (folder / "screen").mkdir()
            own = gpu_run.own_screen(folder / "screen")
        with own as (screen, ended):
            self.home_routes(row, first, folder, settings, data, less, again, out, screen, ended)
        return out

    def home_routes(self, row, first, folder, settings, data, less, again, out, screen, ended):
        for name in [n for n in self.routes if self.group[n] == first and (not less or n == first)]:
            out[name] = self.route_run(row, name, folder, settings, data, less, screen)
            out[name]["found"] += [f"GAP: {what}" for what in ended()]
            with self.count:
                self.ended += 1
                so_far = f"route {self.ended} to end, {len(self.runs)} homes started, {time.monotonic() - self.began:.0f} s since the runs began"
                print(f"optionpairs: ran {name}{again_text(again)}{f' without {less}' if less else ''} | {show(row)} | {out[name].get('seconds', 0):.0f} s | "
                      + ("; ".join(out[name]["found"]) or "nothing found in the run itself")
                      + (f"; in force only after the first pass: {', '.join(out[name]['late'])}" if out[name].get("late") else "")
                      + (f"; {out[name]['strays']} events of the screen's mouse or keyboard left out" if out[name].get("strays") else "") + f" | {so_far}\n", end="", flush=True)    # a job that is stopped still says how far it came, and how fast
            if out[name]["found"] and any(r.get("after") == name for r in self.routes.values()):
                for later in [n for n in self.routes if self.group[n] == first and n not in out]:
                    out[later] = {"found": [f"GAP: not run, {name} before it failed"], "passes": None}
                break

    def route_run(self, row, name, folder, settings, data, less=None, screen=None):
        route, home, found = self.routes[name], folder / "home", []
        press, presses = ROOT / route["press"], route["presses"]
        if less:
            press, presses = press_without(press, less, folder / f"{name}.press")
        record, wav, log, drops = folder / f"{name}.rec", folder / f"{name}.wav", folder / f"{name}.log", folder / f"{name}.droptrace"
        mine = lambda: {f: h for f, h in files_of(home).items() if "2.0" not in f}  # noqa: E731
        old, asked = mine(), sections(settings)
        env = {k: v for k, v in os.environ.items() if not k.startswith("XDG_")}
        env["OPTIONPAIRS_MARKS"] = " ".join(split_mark(m)[0] for m in route["marks"])
        # the High resolution renderer shows through Vulkan, which SDL's dummy driver has not: its rows get the offscreen one (a window on no
        # screen, as tools/pc/gpu_run.py's program_screen). A driver's cache of shaders is no file of the game: it is not written
        high = row.get("graphics.renderer") == HIGH
        env.update(HOME=str(home), SDL_VIDEO_DRIVER="offscreen" if high else "dummy", SDL_AUDIO_DRIVER="dummy",
                   MESA_SHADER_CACHE_DISABLE="true", __GL_SHADER_DISK_CACHE="0", OPTIONPAIRS_LOG=str(record), MML_PC_MISSING="abort",
                   ASAN_OPTIONS="strict_string_checks=1:detect_stack_use_after_return=1", UBSAN_OPTIONS="print_stacktrace=1")
        env.update(screen or {})
        if self.watch:
            env["OPTIONPAIRS_WATCH"] = self.watch
        if self.bytes:
            env["OPTIONPAIRS_BYTES"] = self.bytes
        if high:    # inside `tools/pc/gpu_run.py -- ...` (a --gpu job) the window is on the card's hidden screen; anywhere else nothing changes
            env = gpu_run.child_env(env, CARD_ARGS)
        if route.get("hands"):
            env["OPTIONPAIRS_HANDS"] = str(ROOT / route["hands"])
        if self.mutant:
            env["OPTIONPAIRS_MUTANT"] = self.mutant
        started = time.monotonic()
        with log.open("wb") as stream:
            p = subprocess.Popen(["nice", "-n", "19", str(self.program), "--play", "--no-launcher", "--no-audio", "--audio-wav", str(wav), "--jev-log",
                                  str(folder / f"{name}.jev"), "--jev-record", "--press-file", str(press), "--frames",
                                  str(route["frames"]), "--trace-state", "--drop-trace", str(drops),
                                  *itertools.chain(*(("--option", f"{k}={v}") for k, v in sorted(row.items()) if k in self.by_command)),
                                  *(self.switches[k][v] for k, v in sorted(row.items()) if v in self.switches.get(k, {}))],
                                 cwd=ROOT, env=env, stdin=subprocess.DEVNULL, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True)
            try:
                code = p.wait(self.timeout * slow(row))
            except subprocess.TimeoutExpired:
                code = None
            finally:
                if p.poll() is None:
                    os.killpg(p.pid, signal.SIGKILL)
                    p.wait()
        seconds = time.monotonic() - started
        text = log.read_text(errors="replace")
        if code != 0:
            found.append("it did not end in time" if code is None else f"exit status {code}: {text.strip().splitlines()[-1:]}{foreign(text)}")
        if f"pc_game: frames {route['frames']} reached" not in text.splitlines():
            found.append("the route's last pass was not reached")
        if SANITIZER.search(text):
            found.append(f"sanitizer: {SANITIZER.search(text)[0]} ({os.path.relpath(log, ROOT)})")
        if GAVE_UP.search(text):     # in any row: a renderer that fell back draws another row's pictures
            found.append(f"the renderer gave up: {GAVE_UP.search(text)[0]}")
        if NOT_FIT.search(text):     # and one that went on smaller draws another Resolution's
            found.append(f"the renderer drew smaller than asked: {NOT_FIT.search(text)[0]}")
        if row.get("graphics.smooth_edges") == "on" and NOT_SMOOTH.search(text):
            found.append(f"Smooth edges did not draw: {NOT_SMOOTH.search(text)[0]}")
        elsewhere = gpu_run.check_run(text, CARD_ARGS, f"optionpairs {name} {show(row)}") if high else None
        if elsewhere:       # a card run: drawn and shown on the card from start to end; a --gpu job without gpu_run.py: nobody can tell
            found.append(elsewhere)
        if row.get("graphics.renderer") == HIGH and not ON_VULKAN.search(text):
            found.append(f"graphics.renderer={HIGH} in the row, but the program never said `pc_game: renderer=vulkan (DEVICE)`")
        if row.get("graphics.renderer") != HIGH and ON_VULKAN.search(text):
            found.append("the High resolution renderer ran, and the row does not ask for it")
        down = {int(n) for n in re.findall(r"^pc_game: press (\d+) .* down at pass=", text, re.M)}
        # --until: the route ends before its last presses; those that went down have to be the first ones all the same
        cut = route.get("cut")
        if down != set(range(1, (len(down) if cut else presses) + 1)):
            found.append(f"{presses - len(down)} of {presses} presses never went down, first: "
                         f"{min(set(range(1, presses + 1)) - down, default='?')}")
        moved = {int(n) for n in re.findall(r"^optionpairs: hand (\d+) .* at pass=", text, re.M)}
        hands = route.get("hand_count", 0)
        if moved != set(range(1, (len(moved) if cut else hands) + 1)):
            found.append(f"{hands - len(moved)} of {hands} hands never came to their moment")
        astray = re.findall(r"^optionpairs: hand (\d+) never got there", text, re.M)
        if astray:
            found.append(f"hand {', '.join(astray)}: the player never faced where the hand turns him")
        if text.splitlines().count("optionpairs: the focus is watched") != 1:
            found.append("GAP: nothing says that the focus of the window was watched")
        if len(strays := LEFT_OUT.findall(text)) != 1:
            found.append("GAP: nothing says that the events of a mouse or keyboard nobody moved were left out")
        lost = [int(n) for n in FOCUS_LOST.findall(text) if 0 < int(n) < route["frames"]]
        if lost:
            found.append(f"GAP: the window lost the focus at pass {lost[0]}: the game lets go of every key then, so this run says nothing of its options")
        if mine() != old:
            found.append(f"files of 1.0 changed: {sorted(set(mine().items()) ^ set(old.items()))[0][0]}")
        try:
            if sections(settings) != asked:
                found.append("the settings file is not as it was written")
        except (OSError, configparser.Error) as e:
            found.append(f"the settings file cannot be read back: {e}")
        result = {"found": found, "passes": None, "seconds": seconds, "record": record, "settings": asked, "log": os.path.relpath(log, ROOT), "drops": drops,
                  "strays": int(strays[0]) if len(strays) == 1 else None}
        sound = AUDIO.findall(text)
        if len(sound) == 1:
            result["dropped"] = int(sound[0][2]) + int(sound[0][3])
        else:
            found.append("GAP: no summary of the sound")
        counts = BETWEEN.findall(text)
        if len(counts) != 1:
            found.append("GAP: no count of the pictures in between two passes")
        else:
            result["between"] = int(counts[0])
            if result["between"] and row.get(SIXTY[0]) != SIXTY[1]:
                found.append(f"{counts[0]} pictures in between two passes came to the window, and the row does not ask for 60 FPS")
        try:
            options, result["passes"], result["end"] = parse_record(record.read_text(), self.keys, env["OPTIONPAIRS_MARKS"].split())
            last, result["late"] = result["end"]["last"], []
            for key, value in row.items():
                if key in self.switches:        # the table does not know of it: the option's own test says that it is on
                    continue
                # in force at the first pass and at the end. One that is stored and still at its off value at the first pass (it follows the
                # window, which the game has not looked at yet) has to be in force at the end, and is named in the run's line
                if options.get(key) != (value, value) and (options.get(key) != (value, self.off.get(key)) or last.get(key) != (value, value)):
                    found.append(f"{key}={value} in the settings file, but the game has {options.get(key)}")
                elif last.get(key) != (value, value):
                    found.append(f"{key}={value} in the settings file, but at the end the game has {last.get(key)}")
                elif options.get(key) != (value, value):
                    result["late"].append(key)
            for key, value in self.off.items():     # what the row does not set is off, and not a player's default
                if key not in row and key not in self.by_command and not options.get(key) == last.get(key) == (value, value):
                    found.append(f"{key}={value} (off) in the settings file, but the game has {options.get(key)}, at the end {last.get(key)}")
            if not result["end"]["pictures"]:
                found.append("GAP: no picture was seen")
            found += shown_wrong({**self.off, **row}, result["end"]["shown"])
        except (OSError, ValueError, KeyError) as e:
            found.append(f"GAP: the record: {e}")
        try:
            if result["passes"] and len(sound) == 1:
                result["heard"] = heard(wav, int(sound[0][0]) / int(sound[0][1]), result["passes"], env["OPTIONPAIRS_MARKS"].split())
            result["wav"] = hashlib.sha256(wav.read_bytes()).hexdigest()
            wav.unlink()        # 176 KB a second
            card = data / "card1-2.0.mcd"
            result["card"] = hashlib.sha256(card.read_bytes()).hexdigest()
            result["files"], result["card_path"] = card_files(card), folder / f"{name}.mcd"
            shutil.copyfile(card, result["card_path"])
        except (OSError, ValueError, EOFError, ZeroDivisionError, wave.Error) as e:
            found.append(f"GAP: a result is missing: {e}")
        if self.keep and record.is_file():
            self.keep.mkdir(parents=True, exist_ok=True)
            stem = f"{folder.name}-{name}-{re.sub(r'[^a-z0-9.=]+', '_', show(row))[:120]}"     # the number tells two long ones apart
            with gzip.open(self.keep / f"{stem}.rec.gz", "wb") as z:
                z.write(record.read_bytes())
            shutil.copyfile(log, self.keep / f"{stem}.log")
        return result


def heard(path, rate, passes, moments):
    """{moment: is anything heard in the second before it}; `rate`: sound frames a vblank. The sound ends with the last pass."""
    out = {}
    with wave.open(str(path)) as w:
        if w.getsampwidth() != 2 or w.getnchannels() != 2:
            raise ValueError("the sound is not 16-bit stereo")
        for moment in moments:
            p = next((p for p in passes if f"cd:{p['cd']}+{p['since']}" == moment), None)
            if p is None:
                continue        # not_shown and at_marks say so
            end = max(0, w.getnframes() - round((int(passes[-1]["vblank"]) - int(p["vblank"])) * rate))
            start = max(0, end - w.getframerate())
            w.setpos(start)
            out[moment] = max(map(abs, array("h", w.readframes(end - start))), default=0) > HEARD
    return out


def card_files(path):
    """The files on a card: directory frames 1..15 whose state is a first block in use (psx-spx, "Memory Card Data Format")."""
    b = path.read_bytes()
    if len(b) != 0x20000:
        raise ValueError(f"{path.name} is not a memory card: {len(b)} bytes")
    return sum(b[128 * i] == 0x51 for i in range(1, 16))


# --- what must hold ----------------------------------------------------------------------------------------------------------------------------

def index_of(run, moment):
    """Where the first pass of a moment is in a run; None when it was not reached."""
    return next((i for i, p in enumerate(run["passes"]) if f"cd:{p['cd']}+{p['since']}" == moment), None)


def every_pass(run, ref, until=(), once=()):
    """What is not the same as in `ref` on some pass, the pictures left out; `until`: only before the first of these moments; `once`: these fields may be
    other ones on one single pass."""
    if until:
        ends = [index_of(r, m) for r in (run, ref) for m in until]
        if None in ends:
            return [f"GAP: {' or '.join(until)} was not reached, so nothing says how far the runs have to be the same"]
        run, ref = ({"passes": r["passes"][:min(ends)]} for r in (run, ref))
    spare = set(once)
    for a, b in zip(run["passes"], ref["passes"]):
        off = [k for k in b if k != "pictures" and a.get(k) != b[k]]
        if off and set(off) <= spare and set(a) == set(b):
            spare = set()
            continue
        if off or set(a) != set(b):
            return [f"pass {b['pass']}: {', '.join(f'{k} {b[k]} -> {a.get(k)}' for k in off[:4])}"]
    if len(run["passes"]) != len(ref["passes"]):
        return [f"{len(run['passes'])} passes, not {len(ref['passes'])}"]
    return [f"the {what} is another one" for key, what in (("wav", "sound"), ("card", "memory card")) if run.get(key) != ref.get(key)]


def parts_off(run, ref, moment, name, left):
    """The bytes of a record that differ at a mark, those left out not counted; None when a run has no such bytes."""
    a, b = (r["end"]["parts"].get(moment, {}).get(name) for r in (run, ref))
    if a is None or b is None or len(a) != len(b):
        return None
    skip = set(GAME_CLOCK) if name == "game" else set()
    for m in filter(None, map(PART.fullmatch, left)):
        if m[1] == name:
            skip |= set(range(int(m[2], 16), int(m[3], 16) + 1))
    return [f"{name}+0x{i:X} {b[i]:02x} -> {a[i]:02x}" for i in range(len(b)) if a[i] != b[i] and i not in skip]


def not_shown(run, route):
    """The marks where the run is not at what the route says is there."""
    out = []
    for mark in route["marks"]:
        moment, shows = split_mark(mark)
        p = next((p for p in run["passes"] if f"cd:{p['cd']}+{p['since']}" == moment), None)
        if p is None:
            out.append(f"GAP: the mark {moment} was not reached")
        else:
            out += [f"mark {moment}: {k}={p.get(k)}, but the route is there for {k}={v}" for k, v in shows.items() if p.get(k) != v]
    return out


def not_there(run, route):
    """What a run without a used option has to show by itself: the marks' own words and the number of saves."""
    files = route.get("card_files")
    return not_shown(run, route) + ([f"{run.get('files')} saves on the card, not {files}"] if files and run.get("files") != files else [])


def at_marks(run, ref, route, waits):
    out = []
    for mark in (split_mark(m)[0] for m in route["marks"]):
        cd, since = MOMENT.fullmatch(mark).groups()
        a, b = (next((p for p in r["passes"] if (p["cd"], p["since"]) == (cd, since)), None) for r in (run, ref))
        if a is None or b is None:
            out.append(f"GAP: the mark {mark} was not reached {'with' if a is None else 'without'} the options")
            continue
        off, left = [], {*waits, *(f for u in route["unequal"] if mark in u["at"] for f in u["fields"]), *(w[len(mark) + 1:] for w in waits if w.startswith(f"{mark} "))}
        for k in b:
            if k not in left and a.get(k) != b[k]:
                parts = parts_off(run, ref, mark, k, left) if k in ("player", "game") else None
                if parts is None:
                    off.append(f"{k} {b[k]} -> {a.get(k)}")
                else:
                    off += parts        # none: only bytes that are left out differ
        sounds = [r.get("heard", {}).get(mark) for r in (ref, run)]
        if sounds[0] != sounds[1]:
            off.append(f"sound in the second before it: {sounds[0]} -> {sounds[1]}")
        if off:
            out.append(f"mark {mark}: {len(off)} differ: {', '.join(off[:12])}")
    return out


def again_text(again):
    return "" if not again else " again" if again is True else f" again {again}"


def named(row, again=False, less=None):
    return show(row) + again_text(again) + (f" without {less}" if less else "")


def wrong_with(run):
    """What is wrong with a run by itself: what was found in it, or that it left no record."""
    return list(run["found"]) or ([] if run["passes"] else ["GAP: the run has no record"])


def compared(runner, row, name, **how):
    """(run, []) of a combination another one is held to, or (None, [why not]). The one place that lets such a run in: one in which anything was found
    is no reference, however whole its record is."""
    run = runner.get(row, name, **how)
    bad = wrong_with(run)
    return (None, [f"GAP: nothing to compare with: {named(row, **how)} did not pass: {'; '.join(bad)}"]) if bad else (run, [])


def side_runs(runner, rows, names):
    """[(combination, route, finding)] of every run that was started and is not a selected row on a selected route: those `judge` reports itself. Nothing
    has to have asked for the run's result."""
    out = []
    for items, first, again, less in list(runner.runs):
        row = dict(items)
        for name in [n for n in runner.routes if runner.group[n] == first and (not less or n == first)]:
            if again or less or row not in rows or name not in names:
                out += [(named(row, again, less), name, f) for f in wrong_with(runner.get(row, name, again=again, less=less))]
    return out


class Case:
    """What the test of a row gets, `def NAME(case): return [finding, ...]`: the row, the option it is named by, the route and its marks, the
    settings file the run had, the run of the whole row, the run without this option and without the row's options that draw only (`drawn`: their
    names; with one the pictures of the two runs say nothing), and `twin`, the run in which its button is not pressed."""

    def __init__(self, runner, row, key, name, use, run, without, plain):
        self.row, self.key, self.name, self.route, self.use, self.without = dict(row), key, name, runner.routes[name], use, without
        self.settings, self.seen = run.get("settings"), False
        self.drawn = sorted(k for k in row if plain.get(k) != row[k])      # the row's options that draw only: `without` has none of them
        self._run, self._twin = run, lambda: compared(runner, plain, name, less=use["twin"])

    @property
    def run(self):
        self.seen = True
        return self._run

    @property
    def twin(self):
        twin, bad = self._twin()
        if bad:
            raise ValueError(bad[0])
        return twin


def row_test(test, case):
    """The findings of an entry's test for one row; a test that stops, answers something else or never looks at the row's run is a GAP."""
    file, _, name = test.partition("::")
    try:
        spec = importlib.util.spec_from_file_location(Path(file).stem, ROOT / file)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        found = getattr(module, name)(case)
    except Exception as e:  # noqa: BLE001 - whatever stopped the test, it did not pass
        return [f"GAP: {test} stopped: {type(e).__name__}: {e}"]
    if not isinstance(found, list) or not all(isinstance(f, str) for f in found):
        return [f"GAP: {test} gave no list of findings"]
    return found + ([] if case.seen else [f"GAP: {test} did not look at the run of the row"])


def used_on(checks, row, name):
    """The options of a row that change play on this route."""
    return [k for k in sorted(row) if name in checks[k].get("used", {}) and row[k] not in checks[k].get("same", {})]


def played(runner, checks, waits, row, plain, name, run, ask):
    """The options of a row that change play: nothing changes where one is not used, and where it is, its own test judges this row."""
    out, here = [], used_on(checks, row, name)
    for key in (k for k in sorted(row) if checks[k]["kind"] == "changes play"):
        if not checks[key].get("used"):
            out.append(f"GAP: {key} changes play, and its entry names no test that judges it in a row")
            continue
        less = drop(plain, key, ask)
        (ref, bad), gone = compared(runner, less, name), set(plain) - set(less)
        if bad:
            out += bad
            continue
        if any(checks[k]["kind"] == "changes time" for k in gone):
            out.append(f"GAP: {key} cannot be taken out without an option that changes time, so it is not compared")
            continue
        once = {f for k in gone for o, e in checks[k].get("once", {}).items() if o in {f"{n}={v}" for n, v in less.items()} for f in e["fields"]}
        out += [f"not as without {key}, which is not used {'yet' if key in here else 'here'}: {f}"
                for f in every_pass(run, ref, [checks[k]["used"][name]["from"] for k in here if k in gone], once)]
        if key not in here:
            continue
        use = checks[key]["used"][name]
        alone = [k for k in here if k != key and k not in use.get("with", [])]
        if alone:
            out.append(f"GAP: {key} and {', '.join(alone)} are both used here, and the test of {key} does not say that it judges them together (with)")
        if "test" in use:
            out += [f"{key}: {f}" for f in row_test(use["test"], Case(runner, row, key, name, use, run, ref, plain))]
        else:
            out += [f"not as without {key}: {f}" for f in at_marks(run, ref, runner.routes[name], {**waits, **use.get("leaves", {})})]
    return out


def smaller(row, singles):
    """The rows whose dropped sound this one may reach: the defaults and each of its own options alone."""
    return [{}, *(s for s in singles if s.items() < row.items())] if row else []


def ahead(runner, checks, row, names, singles, ask):
    """Start the runs that judging this row will ask for, so that they run side by side: what the row is compared with on every route, and for the
    question whether each option still does something (`looks`) every route of one that has to show nothing and the first route of any other. What is
    not started here `judge` starts itself."""
    of = {kind: {k for k in row if checks[k]["kind"] == kind} for kind in KINDS}
    try:
        plain = without(row, of["draws only"], ask)
        rests = [plain, *([without(row, of["draws only"] | of["changes time"], ask)] if of["changes time"] else []), *(drop(plain, k, ask) for k in of["changes play"])]
        asked = looks(runner, checks, row, names, plain, ask, [likely_place(row)])
        for name in names:
            for rest in rests + smaller(row, singles) + [o.less for k, o in asked.items() if name in (o.routes if o.every else o.routes[:1]) or name in checks[k].get("seen", {})]:
                runner.start(rest, name)
            for use in (checks[k]["used"][name] for k in used_on(checks, row, name)):
                if "twin" in use:
                    runner.start(plain, name, less=use["twin"])
    except SetupError:
        pass        # judge comes to the same place and says it


def hidden_by(checks, row, key):
    """OPTION=VALUE of the row beside which this value has to show nothing, or None."""
    held = {f"{k}={v}" for k, v in row.items()}
    return next((o for o in checks[key].get("hidden", {}).get(row[key], {}) if o in held), None)


def needs_room(checks, value):
    """Does OPTION=VALUE draw only where the picture grows in the window (`grows` in its entry)?"""
    option, _, v = (value or "=").partition("=")
    return v in checks.get(option, {}).get("grows", {})


def likely_place(row):
    """An S line as the row's pictures probably have it: the place of the picture in the test's window (960x500) or on its screen (1024x768). Only for what
    to start early (`ahead`); `judge` takes the lines of the runs."""
    wide, high = (1024, 768) if row.get("graphics.display") == "fullscreen" else (960, 500)
    times = min(wide / PICTURE[0], high / PICTURE[1])
    times = int(times) if row.get("graphics.scaling") == "integer" else times
    return {"direct": 1, "out_w": int(PICTURE[0] * times), "out_h": int(PICTURE[1] * times)}


class Look:
    """What is asked of one option beside the others: is a run of `less` (the row without it) another one than the row's? `routes`: where, in the order
    they are looked at; `plain`: the same in the order of the test; `every`: it has to show nothing, or is judged apart for each kind of picture
    (`room`, then `placed` goes on after the first difference), so no route can be left out."""

    def __init__(self, less, plain, first, every, room):
        self.less, self.plain, self.every = less, plain, every
        self.more = ", every route is still judged for the place of its pictures" if room else ""
        self.routes = plain if every else sorted(plain, key=lambda n: n not in first)


def looks(runner, checks, row, names, plain, ask, shown):
    """{option: its Look}; `shown`: S lines of the row's runs, which say whether Resolution has anything to show (idle_resolution)."""
    out = {}
    for key in sorted(row):
        plays, by = checks[key]["kind"] == "changes play", hidden_by(checks, row, key)
        room = needs_room(checks, f"{key}={row[key]}") or needs_room(checks, by)
        idle = (key == "graphics.upscaler_quality" and idle_quality(row, runner.off)) or (key == "graphics.resolution" and idle_resolution(row, runner.off, shown))
        out[key] = Look(drop(plain if plays else row, key, ask), [n for n in names if not plays or key in used_on(checks, row, n)],
                        {*checks[key].get("seen", {}), *LIKELY.get(key, ())}, bool(room or idle or by or row[key] in checks[key].get("same", {})), room and not idle)
    return out


def not_seen(run, ref, moment):
    """Why the pictures of a run are not other ones than those of `ref` from `moment` on, as an entry's `seen` says they are; None when they are. Both
    runs have the same passes (the option draws only), and a pass line holds the pictures up to it."""
    at = [index_of(r, moment) for r in (run, ref)]
    if None in at or at[0] != at[1] or len(run["passes"]) != len(ref["passes"]):
        return f"GAP: {moment} was not reached, or at another pass, so nothing says from where the pictures have to differ"
    first = next((i for i, (a, b) in enumerate(zip(run["passes"], ref["passes"])) if a["pictures"] != b["pictures"]), None)
    if first is None:
        return None if run["end"]["hash"] != ref["end"]["hash"] else "no picture is another one"
    p = run["passes"][first]
    return None if first > at[0] else f"a picture is another one by pass {p['pass']} (cd:{p['cd']}+{p['since']}), before {moment}"


def none_between(runner, row, names):
    """[(route, finding)] of a row with 60 FPS none of whose runs showed a picture between two passes: the finished passes come earlier at 60 too, so
    pictures that differ from those at 30 do not show that one was drawn. A route may have none of its own (a menu, a film)."""
    if row.get(SIXTY[0]) != SIXTY[1] or any(runner.get(row, name).get("between") for name in names):
        return []
    return [("all", f"GAP: no picture in between two passes came to the window on any route, so nothing shows that {'='.join(SIXTY)} drew one")]


def settled(runner, checks, row, asked):
    """{option: (same, [(route, finding)])} for each Look of `asked`: whether the row runs as without the option on every route looked at; None and why when
    a run it is held to did not pass. No run is waited for alone while another one is known to be needed: every route of the options that have to
    show nothing is started first, then in rounds the next route of each other option that is still undecided, before the first of them is waited for
    (never more at once than --jobs: the runner's pool). An option is decided by the first route that shows it. Where the routes are not in the order
    of the test and a run did not pass, that order is gone through from its start: what is found is what it says. One line for each decided option: a
    job that is stopped shows how far it came."""
    done, quiet = {}, [k for k in asked if asked[k].every]
    for key in quiet:
        for name in asked[key].routes:
            runner.start(asked[key].less, name)
    for keys in [k for k in asked if k not in quiet], quiet:
        todo = {k: (asked[k].routes, 0, True) for k in keys}        # the routes, how many of them were looked at, the same on all of those
        while todo:
            for key, (routes, n, _) in todo.items():
                for name in routes[n:n + 1]:
                    runner.start(asked[key].less, name)
            for key, (routes, n, same) in list(todo.items()):
                name, bad = routes[n] if n < len(routes) else None, []
                if name:
                    draws, plays = (checks[key]["kind"] == k for k in ("draws only", "changes play"))
                    run, (ref, bad) = runner.get(row, name), compared(runner, asked[key].less, name)
                    if bad and routes != asked[key].plain:
                        todo[key] = (asked[key].plain, 0, True)
                        continue
                    same = not bad and same and (plays or run["end"]["hash"] == ref["end"]["hash"]) and (draws or not every_pass(run, ref))
                    if same and n + 1 < len(routes):
                        todo[key] = (routes, n + 1, same)
                        continue
                del todo[key]
                done[key] = (None if bad else same, [(name, f) for f in bad])
                what = f"cannot be judged on {name}" if bad else "is seen on no route" if same else f"is seen on {name}{asked[key].more}"
                print(f"optionpairs: so far: {key}={row[key]} {what} | {len(done)} of {len(asked)} options of the row looked at, no verdict yet | {show(row)}", flush=True)
    return done


def judge(runner, checks, waits, row, names, singles, ask):
    """[(route, finding)] of a row; `singles`: the rows of one option, whose dropped sound a row that holds them may reach."""
    out = []
    of = {kind: {k for k in row if checks[k]["kind"] == kind} for kind in KINDS}
    plain = without(row, of["draws only"], ask)
    base = without(row, of["draws only"] | of["changes time"], ask)
    for rest, gone in ((plain, of["draws only"]), (base, of["draws only"] | of["changes time"])):
        if gone & set(rest):
            out.append(("all", f"GAP: {', '.join(sorted(gone & set(rest)))} cannot be taken out, another option needs it, so it is not compared"))
    allowed = smaller(row, singles)
    for name in names:
        run = runner.get(row, name)
        found = wrong_with(run)
        if not found:
            for ref_row, wanted, how in ((plain, bool(of["draws only"]), lambda r, ref: [f"not as without its drawing options: {f}" for f in every_pass(r, ref)]),
                                         (base, bool(of["changes time"]), lambda r, ref: at_marks(r, ref, runner.routes[name], waits))):
                if wanted:
                    ref, bad = compared(runner, ref_row, name)
                    found += bad or how(run, ref)
            found += played(runner, checks, waits, row, plain, name, run, ask)
            if not used_on(checks, row, name):      # else the option may be somewhere else at a mark, which its test judges
                found += not_there(run, runner.routes[name])
            if allowed and "dropped" in run:
                refs = [compared(runner, s, name) for s in allowed]
                bad = [f for _, why in refs for f in why]
                drops = [ref.get("dropped") for ref, _ in refs if ref]
                if bad:
                    found += [f for f in bad if f not in found]
                elif None in drops:
                    found.append("GAP: a run with fewer options has no count of dropped sound")
                elif run["dropped"] > max(drops):
                    found.append(f"{run['dropped']} sound frames dropped, {max(drops)} at most with fewer options")
        out += [(name, f) for f in found]
    out += none_between(runner, row, names) if not out else []
    if out:
        return out
    # does each option still do something beside the others?
    asked = looks(runner, checks, row, names, plain, ask, [s for n in names for s in runner.get(row, n)["end"].get("shown") or []])
    for key, (same, bad) in sorted(settled(runner, checks, row, asked).items()):
        draws, less = checks[key]["kind"] == "draws only", asked[key].less
        out += bad
        if same is None:
            continue
        by = hidden_by(checks, row, key)
        if idle := idle_quality(row, runner.off) if key == "graphics.upscaler_quality" else None:
            if not same:
                out.append(("all", f"{key}={row[key]} has to show nothing at {idle}, where every quality draws as large (idle_quality), and does"))
            continue
        if idle := idle_resolution(row, runner.off, [s for n in names for s in runner.get(row, n)["end"].get("shown") or []]) if key == "graphics.resolution" else None:
            if not same:
                out.append(("all", f"{key}={row[key]} has to show nothing beside {idle}, which draws as large at Original (idle_resolution), and does"))
            continue
        if needs_room(checks, f"{key}={row[key]}") or needs_room(checks, by):
            # a value that draws only where the picture grows in the window, or one that such a value hides: judged apart for the pictures
            # that had a larger place in this row's runs and for the others
            if needs_room(checks, f"{key}={row[key]}") and by:
                out.append(("all", f"GAP: {key}={row[key]} draws only where the picture grows (`grows`) and is hidden by {by} (`hidden`): the "
                                   "tool has no rule for both"))
            else:
                out += placed(runner, row, less, names, key, by, show)
            continue
        if row[key] in checks[key].get("same", {}):
            if not same:
                out.append(("all", f"{key}={row[key]} has to be as {show(less)} here (`same` in the checks file), and is not"))
        elif by:
            if not same:
                out.append(("all", f"{key}={row[key]} has to show nothing beside {by} (`hidden` in the checks file), and does"))
        elif same:
            out.append(("all", f"GAP: {'no picture' if draws else 'nothing'} is another one than with {show(less)}, so nothing shows that {key} ran"))
        else:
            for name, where in ((n, w) for n, w in checks[key].get("seen", {}).items() if n in names):
                (ref, bad), run = compared(runner, less, name), runner.get(row, name)
                why = bad[0] if bad else not_seen(run, ref, where["from"])
                if why:
                    out.append((name, f"{key}={row[key]} has to be seen here from {where['from']} on (`seen` in the checks file: {where['why']}): "
                                      f"{why}{'' if bad or why.startswith('GAP') else f' than with {show(less)}'}"))
    return out


def judge_alone(runner, checks, row, names):
    """[(route, finding)] of a row that is compared with nothing (--runs-only): what its own runs show."""
    out = []
    for name in names:
        run = runner.get(row, name)
        found = wrong_with(run)
        if not found and not used_on(checks, row, name):
            found = not_there(run, runner.routes[name])
        out += [(name, f) for f in found]
    return out


def failing(found, names):
    """The routes a row failed on; a finding of no route ("all") needs each of them."""
    where = {route for route, _ in found}
    return names if "all" in where else [n for n in names if n in where]


def shortest(runner, checks, waits, row, names, singles, ask):
    """The smallest part of a failing row that fails too on these routes, and its findings."""
    tried = 0
    for size in range(1, len(row)):
        for part in itertools.combinations(sorted(row.items()), size):
            part = dict(part)
            if ask(part):       # one of them needs an option that is not in this part
                continue
            tried += 1
            if tried > SHRINK:
                return None, []
            ahead(runner, checks, part, names, singles, ask)
            found = [f for f in judge(runner, checks, waits, part, names, singles, ask) if "nothing shows" not in f[1]]
            if found:
                return part, found
    return row, []


# --- the command ----------------------------------------------------------------------------------------------------------------------------------

def make_card(program, recipe, disc, work, title="start"):
    """A memory card that routes start with, made by the game itself on the way from a new game: its file in the run folder."""
    name = f"optionpairs-{work.name}-{title}.mcd"
    made = ROOT / "build/pc/cards" / name
    made.parent.mkdir(parents=True, exist_ok=True)
    env = {**os.environ, "OPTIONPAIRS_LOG": str(work / f"card-{title}.rec"), "SDL_VIDEO_DRIVER": "dummy", "SDL_AUDIO_DRIVER": "dummy",
           "ASAN_OPTIONS": "detect_leaks=0"}
    p = subprocess.run([str(program), "--chd", str(disc), "--no-audio", "--no-card2", "--press-file", str(ROOT / recipe["press"]), "--save-card",
                        name, *shlex.split(recipe["saves"]), "--frames", "60000"], cwd=ROOT, env=env,
                       capture_output=True, text=True, timeout=1800)
    saved = re.findall(r"^pc_game: saved .* result (-?\d+)$", p.stdout, re.M)
    if SANITIZER.search(p.stdout + p.stderr):
        raise SetupError(f"making the card: sanitizer: {SANITIZER.search(p.stdout + p.stderr)[0]}")
    if p.returncode or saved != ["0"] * recipe["files"] or card_files(made) != recipe["files"]:
        raise SetupError(f"making the card: exit {p.returncode}: {(p.stdout + p.stderr).strip()[-500:]}")
    return Path(shutil.move(made, work / f"{title}.mcd"))


def chosen(routes, wanted, quick):
    """(the routes to run, {what is left out: why})."""
    if wanted:
        if not set(wanted) <= set(routes):
            raise SetupError(f"--routes: only {', '.join(routes)}")
        return [n for n in routes if n in wanted], {f"route {n}": "not asked for (--routes)" for n in routes if n not in wanted}
    later = [n for n in routes if quick and routes[n].get("after")]
    return [n for n in routes if n not in later], {f"route {n}": f"--quick: it goes on from the save of {routes[n]['after']}" for n in later}


def needed(routes, names):
    """The routes that are run for these: each one and those whose save it goes on from, in their order; no other one, which nobody would look at."""
    want = set(names)
    for n in reversed(routes):
        if n in want and routes[n].get("after"):
            want.add(routes[n]["after"])
    return {n: r for n, r in routes.items() if n in want}


def parse_row(text):
    row = dict(p.split("=", 1) for p in text.split(",") if p)
    if len(row) != len([p for p in text.split(",") if p]):
        raise SetupError(f"--only: an option twice: {text}")
    return row


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--quick", action="store_true", help="each option alone, no pairs")
    ap.add_argument("--sanitize", action="store_true", help="the program of build/pc-san")
    ap.add_argument("--runs-only", action="store_true", help="with --sanitize: run each row, compare it with no other row")
    ap.add_argument("--list", action="store_true", help="print the rows and what is not covered, run nothing")
    ap.add_argument("--rules", action="store_true", help="only the rules: every built row of option_table.c has its entry, no entry is for anything else; no program is needed")
    ap.add_argument("--high", action="store_true", help="High resolution was asked for (make's VK=1): stop when the program cannot use it, instead of leaving its rows out")
    ap.add_argument("--jobs", type=int, default=0, help="runs at once (default: one a CPU)")
    ap.add_argument("--routes", nargs="+", help="only these routes")
    ap.add_argument("--only", nargs="+", help="only these rows, and the rows for the pairs are not worked out (KEY=VALUE,KEY=VALUE; an empty one, '': everything off. A player's defaults are the row --list marks \"(the defaults)\")")
    ap.add_argument("--disc", type=Path, default=ROOT / "disks/us/MEGAMAN_LEGENDS.chd")
    ap.add_argument("--keep", type=Path, help="copy every record and log there")
    ap.add_argument("--mutant", choices=("alone", "together", "play", "memory", "names", "room", "plain", "sharp", "background", "halfway", "focus", "pointer", "mouse"), help="link a wrong option of tests/data/optionpairs_mutant.c, which has to be found")
    ap.add_argument("--checks", type=Path, default=CHECKS)
    ap.add_argument("--twins", type=int, metavar="N", help="run each row of --only N times on each route and compare every pass and every picture of those runs (option_twins.py); no other judgement")
    ap.add_argument("--until", type=int, metavar="PASS", help="with --twins: end each route at this pass")
    ap.add_argument("--watch", metavar="FROM-TO:FROM-TO", help="with --twins: compare each picture of the window with a number in the first range, and keep and compare the pixels of those in the second")
    ap.add_argument("--bytes", metavar="cd:N+K", help="with --twins: name the bytes of the game's memory that differ at this moment")
    ap.add_argument("--one-screen", action="store_true", help="in a card run: every game on gpu_run.py's one screen, where they take each other's focus (the fault that screens of their own repair)")
    a = ap.parse_args(argv)
    began = time.monotonic()
    try:
        if a.runs_only and not a.sanitize:
            raise SetupError("--runs-only: only with --sanitize; the options are not compared then")
        if a.twins is not None and (a.twins < 2 or not a.only) or (a.until or a.watch or a.bytes) and not a.twins:
            raise SetupError("--twins: want 2 runs or more of the rows of --only; --until, --watch and --bytes: only with --twins")
        if a.bytes and not MOMENT.fullmatch(a.bytes):
            raise SetupError("--bytes: want cd:N+K")
        if a.watch:
            try:
                option_twins.parse_watch(a.watch)
            except ValueError as e:
                raise SetupError(str(e))
        checks = load_checks(a.checks)
        rows = built(OPTION_TABLE.read_text(), OPTION_HEADER.read_text())
        wrong = rules(checks, rows)      # before anything is built or run: it is the cheapest to say
        if wrong:
            raise SetupError("\n".join(wrong))
        if a.rules:
            print(f"optionpairs: rules: {sum(rows.values())} built rows of option_table.c that hold a value, each with its entry; {len(checks)} entries, none for anything else")
            return 0
        recipe, routes, waits = load_routes()
        check_used(checks, routes, a.checks)
        names, not_run = chosen(routes, a.routes, a.quick)
        if a.until:
            for n in routes:
                routes[n].update(frames=min(a.until, routes[n]["frames"]), cut=a.until < routes[n]["frames"])
        build = "build/pc-san" if a.sanitize else "build/pc"
        if not (ROOT / build / "pc_game").is_file() or not a.disc.is_file():
            raise SetupError(f"needs {build}/pc_game (make pc-options-test builds it) and the disc image {a.disc}")
        base = ROOT / "build/pc/optionpairs"
        base.mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix="run-", dir=base))
        program = link(build, work, bool(a.mutant))
        switches = {k: e["switch"] for k, e in checks.items() if "switch" in e}
        ask = lambda row: refusals(program, {k: v for k, v in row.items() if k not in switches}, a.high)  # noqa: E731
        p = subprocess.run([str(program), "--list-options"], capture_output=True, text=True, timeout=60, env={**os.environ, "OPTIONPAIRS_OFF": "1"})
        if p.returncode:
            raise SetupError(f"--list-options: exit {p.returncode}")
        off, table = said_off(p.stdout)
        options, left = listed(table)
        options, player = baseline(options, off)
        for key, words in switches.items():
            values = next((v for k, v, d, _ in options if k == key for v in [set(v) - {d}]), None)
            if values != set(words) or any(key not in refusals(program, {key: v}, a.high) for v in words):
                raise SetupError(f"{a.checks}: {key}: switch: it is for each value besides the default of an option the program greys; once its row is built, drop it")
        needs, greyed = usable(options, ask)
        if a.high and ("graphics.renderer", HIGH) not in needs:
            raise SetupError("High resolution was asked for (--high), and its rows cannot run: "
                             + greyed.get(("graphics.renderer", HIGH), f"the program has no value graphics.renderer={HIGH}"))
        for (key, value), why in greyed.items():
            left[f"{key}={value}"] = why
        left.update(not_run)
        if a.runs_only:
            left["what an option changes"] = "--runs-only: no row is compared with another one, only its own runs are looked at"
        default = {k: d for k, _, d, _ in options}
        singles = [{**more, k: v} for (k, v), more in needs.items() if v != default[k]]
        only, alone = paired(checks, needs, default, a.checks)
        left.update(alone)
        mine, lost = defaults_row(player, needs, ask)
        left.update(lost)
        mine = [mine] if mine and mine not in singles else []        # no row of its own when the defaults are everything off, or one value
        # Rows that --only names need no others: to find the pairs takes hundreds of starts of the program (most of 643 s on a card, MJS 261230-015808-2f78d2)
        pairs, impossible = cover(options, needs, ask, only=only, first=mine) if a.list or not a.only else ([], {})
        if a.list or not a.only:
            pairs += beside_rows(checks, needs, default, only, [*mine, *singles, *pairs], ask, a.checks)
        unruled = sorted({k for k, _ in needs if any(o == k and v != default[k] for o, v in needs)} - set(checks))
        if unruled or not set(checks) <= {o[0] for o in options}:
            raise SetupError(f"{a.checks}: no entry for {unruled}, or one for no option: {sorted(set(checks) - {o[0] for o in options})}")
        for key, value in ((k, v) for k, e in checks.items() for v in e.get("same", {})):
            if (key, value) not in needs or value == default[key]:
                raise SetupError(f"{a.checks}: {key}: same: {value} is no value that can be used besides the default")
            left[f"{key}={value} where it is not as the default"] = checks[key]["same"][value]
        for key, value, other, why in ((k, v, o, w) for k, e in checks.items() for v, beside in e.get("hidden", {}).items() for o, w in beside.items()):
            if (key, value) not in needs or value == default[key] or tuple(other.split("=", 1)) not in needs or other in {f"{k}={v}" for k, v in default.items()}:
                raise SetupError(f"{a.checks}: {key}: hidden: {value} beside {other}: want two values that can be used, both besides the default")
            left[f"what {key}={value} draws beside {other}"] = why
        for key, value, why in ((k, v, w) for k, e in checks.items() for v, w in e.get("grows", {}).items()):
            if (key, value) not in needs or value == default[key]:
                raise SetupError(f"{a.checks}: {key}: grows: {value} is no value that can be used besides the default")
            left[f"what {key}={value} draws where the picture has no larger place in the window"] = why
        for key, other, e in ((k, o, w) for k, c in checks.items() for o, w in c.get("once", {}).items()):
            if tuple(other.split("=", 1)) not in needs or other in {f"{k}={v}" for k, v in default.items()}:
                raise SetupError(f"{a.checks}: {key}: once: {other}: want a value that can be used, besides the default")
            left[f"{', '.join(e['fields'])} on one pass of {key} beside {other}"] = e["why"]
        by_command = not_in_options(OPTION_TABLE.read_text(), re.findall(r"^[^\t\n]+", table, re.M))
        print(f"optionpairs: {len(options)} options; {len(singles)} values besides off can be used; rows: everything off, {'the defaults, ' if mine else ''}{len(singles)} alone, "
              + (f"{len(pairs)} for the other pairs (seed {SEED})" if a.list or not a.only else "those for the other pairs not worked out (--only names the rows to run)"))
        for i, row in enumerate([{}, *mine, *singles, *pairs]):
            print(f"optionpairs: row {i}: {show(row)}{' (the defaults)' if [row] == mine or row == player else ''}")
        if not mine and player:
            print(f"optionpairs: the defaults are the row {show(player)}")
        for what, why in left.items():
            print(f"optionpairs: not covered: {what}: {why}")
        for pair, why in impossible.items():
            print(f"optionpairs: never together: {show(dict(pair))}: {why}")
        if a.list:
            return 0
        rows = [{}, *mine, *singles, *([] if a.quick else pairs)]
        if a.only:
            rows = [parse_row(t) for t in a.only]
            for k, v in (kv for row in rows for kv in row.items()):
                if k not in checks or not any(k == o[0] and v in o[1] for o in options):
                    raise SetupError(f"--only: {k}={v} is no value of an option with an entry in the checks file")
        card = make_card(program, recipe, a.disc, work)
        cards = {n: make_card(program, routes[n]["card"], a.disc, work, n) for n in needed(routes, names) if "card" in routes[n]}
        print(f"optionpairs: the card is made ({time.monotonic() - began:.0f} s)", flush=True)
    except (SetupError, OSError, subprocess.SubprocessError, ValueError) as e:
        print(f"optionpairs: setup error: {e}", file=sys.stderr)
        return 2
    cpus = int(os.environ.get("MJS_CPUS") or len(os.sched_getaffinity(0)))
    runner = Runner(program, a.disc.resolve(), card, needed(routes, names), work, a.jobs or cpus, a.keep, a.sanitize, by_command, switches, {o[0] for o in options} | {k for k in left if re.fullmatch(r"[a-z_]+\.[a-z0-9_]+", k)}, a.mutant,
                    {k: d for k, _, d, _ in options}, cards, a.one_screen)
    if a.twins:
        runner.watch, runner.bytes = a.watch, a.bytes
        return option_twins.compare(runner, rows, names, a.twins)
    for name in sorted(names, key=lambda n: -sum(r["frames"] for m, r in runner.routes.items() if runner.group[m] == runner.group[n])):     # the longest first
        if not a.runs_only:
            runner.start({}, name, again=True)
        for row in rows:
            runner.start(row, name)
    for row in rows if not a.runs_only else []:
        ahead(runner, checks, row, names, singles, ask)
    failed, table = 0, []
    for name in names if not a.runs_only else []:
        (one, bad), (two, worse) = compared(runner, {}, name), compared(runner, {}, name, again=True)
        off = bad + worse or every_pass(one, two)
        if not off and one["end"] != two["end"]:
            off = ["the pictures are other ones"]
        for f in off:
            failed += 1
            print(f"optionpairs: FAIL everything off run twice is not the same: {name}: {f}")
    for row in rows:
        try:
            found = judge_alone(runner, checks, row, names) if a.runs_only else judge(runner, checks, waits, row, names, singles, ask)
        except (SetupError, subprocess.SubprocessError) as e:
            found = [("all", f"GAP: {e}")]
        kind = KINDS[max((KINDS.index(checks[k]["kind"]) for k in row), default=0)] if row else "-"
        took = sum(runner.get(row, n).get("seconds", 0) for n in names)
        drops = "/".join(str(runner.get(row, n).get("dropped", "?")) for n in names)
        table.append({"row": row, "kind": kind, "seconds": round(took), "dropped": drops, "found": found})
        print(f"optionpairs: {'FAIL' if found else 'ok  '} {show(row)} | {kind} | dropped {drops} | {took:.0f} s", flush=True)
        for name, f in found:
            print(f"optionpairs:      {name}: {f}", flush=True)       # the search below is long
        if found:
            failed += 1
            if len(row) > 1 and not a.runs_only:
                try:
                    part, why = shortest(runner, checks, waits, row, failing(found, names), singles, ask)
                except (SetupError, subprocess.SubprocessError) as e:
                    part, why = row, [("all", f"GAP: no smaller set was judged: {e}")]
                print(f"optionpairs:      shortest set that fails: {show(part) if part is not None else f'not found in {SHRINK} tries'}")
                for name, f in why[:4]:
                    print(f"optionpairs:        {name}: {f}")
    side = side_runs(runner, rows, names)
    for what, name, f in side:
        print(f"optionpairs: FAIL a run of a combination that is not a selected row: {what} | {name}: {f}")
    failed += len({what for what, _, _ in side})
    runner.pool.shutdown()
    wall = time.monotonic() - began
    (work / "results.json").write_text(json.dumps({"rows": table, "side": side, "left": left, "seconds": round(wall)}, indent=1) + "\n")
    print(f"optionpairs: {'FAIL' if failed else 'PASS'}{' (runs only)' if a.runs_only else ''}: {len(rows)} rows over {len(names)} routes, {failed} failed, "
          f"{len(left)} options, values or routes not covered, {wall:.0f} s; {work.relative_to(ROOT)}")
    return int(bool(failed))


if __name__ == "__main__":
    sys.exit(main())
