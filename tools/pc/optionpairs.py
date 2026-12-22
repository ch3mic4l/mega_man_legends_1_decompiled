#!/usr/bin/env python3
"""The 2.0 options together: every option alone, then every pair of their values, over scripted routes of the real game (`make pc-options-test`).

  .venv/bin/python tools/pc/optionpairs.py [--quick] [--sanitize] [--jobs N] [--routes NAME ...] [--only KEY=VALUE[,KEY=VALUE...] ...] [--list]
                                           [--disc CHD] [--keep DIR] [--mutant] [--checks FILE]

The options and their values come from the program itself (`pc_game --list-options`), never from a list here, and so does what can be used:
each choice is tried with `--option`, and one the program greys is tried again beside every usable value until it works. What stays greyed is
printed as not covered with the program's reason. A row of the test sets some options in the player's own settings file; the rows are the defaults,
each value alone, then a set (greedy, fixed seed) in which any two values of two options meet at least once.

What must hold for an option is its `kind` in src/pc/features/options/option_checks.yaml, for a row the weakest kind of its options:
  draws only    the game's memory, clock, sound and saves are the same on every pass as without it, and the pictures are not
  changes time  the state at the route's marks is the same as with the defaults (config/pc_options_routes.yaml; waits and what they move left out)
  changes play  the tests the entry names pass
A value under an entry's `same` has to run as the default does, pictures too; what it does elsewhere is printed as not covered.
In a row of several, its `draws only` options are taken out (the rest must run the same on every pass), those and its `changes time` options (the
same state at the marks), and each option by itself (something must change, or the others switched it off). Always: the program ends by itself with
exit 0 at the route's last pass, every press went down, no sanitizer finding, no more dropped sound than the defaults and its own options alone, the
settings are read and kept as written, the files of 1.0 are unchanged. A failing row is run again with fewer options: the shortest set that fails is printed.

The game program is the built one with a recorder linked in (optionpairs_observer.c): a real window (SDL's dummy driver), the player's start-up,
but no waiting for real time and no sound device (so dropped device frames are not looked at). Everything lies under build/. --quick leaves the pairs out, and
the routes that go on from another route's save (named as not covered); --sanitize takes the program of build/pc-san; --mutant links the wrong options of tests/data/optionpairs_mutant.c
(what they claim: optionpairs_mutant.yaml beside it).
Exit 0 all hold, 1 a finding or a GAP (something the tool could not see), 2 it could not start.
"""
import argparse
from array import array
from concurrent.futures import ThreadPoolExecutor
import configparser
import gzip
import hashlib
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
import time
import wave

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import pressscript  # noqa: E402

CHECKS = ROOT / "src/pc/features/options/option_checks.yaml"
MUTANT_CHECKS = ROOT / "tests/data/optionpairs_mutant.yaml"
ROUTES = ROOT / "config/pc_options_routes.yaml"
KINDS = ("draws only", "changes time", "changes play")   # from the strongest promise to the weakest
SEED = 20
OPTION_TABLE = ROOT / "src/pc/features/options/option_table.c"
SHRINK = 64         # at most so many smaller sets are tried for one failing row
WRAPS = ("pc_jev_top", "pc_video_open_player", "pc_video_ticks_ms", "SDL_RenderPresent")
SANITIZER = re.compile(r"ERROR: \w+Sanitizer|SUMMARY: \w+Sanitizer|runtime error:")
AUDIO = re.compile(r"^pc_game: audio: (\d+) frames over \d+ ticks from tick \d+ \((\d+) vblanks\).*, (\d+) dropped; .*cd_dropped (\d+)$", re.M)
HEARD = 64          # a sample louder than this (of 32768) in the second before a mark: something is heard there
GAME_CLOCK = range(0xC, 0x10)       # Game_play_frames, which the recorder leaves out of the `game` hash too
MOMENT = re.compile(r"cd:(\d+)\+(\d+)")
MARK = re.compile(r"(cd:\d+\+\d+)((?: \w+=-?\w+)*)")
PART = re.compile(r"(player|game)\+0x([0-9A-F]+)\.\.0x([0-9A-F]+)")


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
    """{key: {kind, why, tests, same}} of the checks file; `same`: {value: why the test's runs must show no difference from the default}."""
    out = load_yaml(path, ["options"])["options"]
    for key, e in (out or {}).items():
        if not isinstance(e, dict) or not set(e) <= {"kind", "why", "tests", "same"} or e.get("kind") not in KINDS or not str(e.get("why") or "").strip():
            raise SetupError(f"{path}: {key}: want a kind of {KINDS} and a why")
        if (e["kind"] == "changes play") != bool(e.get("tests")):
            raise SetupError(f"{path}: {key}: tests belong to `changes play`, and it needs them")
        same = e.get("same", {"-": "-"})
        if not isinstance(same, dict) or not same or not all(isinstance(t, str) and t.strip() for kv in same.items() for t in kv):
            raise SetupError(f"{path}: {key}: same: want VALUE: why, both as text")
        for test in e.get("tests") or []:
            file, _, name = test.partition("::")
            if not name or not (root / file).is_file() or not re.search(rf"^def {re.escape(name)}\(", (root / file).read_text(), re.M):
                raise SetupError(f"{path}: {key}: no such test: {test}")
    return out or {}


def split_mark(mark):
    """("cd:N+K", {field: value}) of a mark: the moment, and what the route has to show there."""
    m = MARK.fullmatch(mark)
    if not m:
        raise SetupError(f"not a mark: {mark!r}")
    return m[1], dict(f.split("=") for f in m[2].split())


def load_routes(path=ROUTES, root=ROOT):
    """The routes in order: name, press file, presses, frames, marks, unequal [{at: [cd:N+K], fields: [...], why}], after, card_files."""
    doc = load_yaml(path, ["card", "routes", "waits"])
    routes = {}
    if set(doc["card"] or {}) != {"press", "saves", "files"}:
        raise SetupError(f"{path}: card: want press, saves and files")
    for name, e in doc["routes"].items():
        if not {"press", "frames", "marks"} <= set(e):
            raise SetupError(f"{path}: {name}: want press, frames and marks")
        if not set(e) <= {"what", "press", "frames", "marks", "unequal", "after", "card_files"}:
            raise SetupError(f"{path}: {name}: an unknown field")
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
        routes[name] = {**e, "presses": len(presses), "unequal": unequal}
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


def not_in_options(source, keys):
    """The options the player's settings file does not keep under [options] (`.setting` or `.game_byte` in the table's source): set by --option."""
    rows = re.findall(r'^    \[PC_OPT_\w+\] = \{\.key = "([^"]+)"(.*?)(?=^    \[PC_OPT_|^\};)', source, re.M | re.S)
    if [k for k, _ in rows] != list(keys):
        raise SetupError("option_table.c: its rows are not those of --list-options")
    return {k for k, rest in rows if re.search(r"\.(setting|game_byte)\b", rest)}


# --- what can be used, and the rows ---------------------------------------------------------------------------------------------------------

def refusals(program, row, cache={}):  # noqa: B006
    """{key: reason}: the values of `row` the program says have no effect. It is started without a disc, so it ends right after that."""
    at = (str(program), tuple(sorted(row.items())))
    if at not in cache:
        p = subprocess.run([str(program), *itertools.chain(*(("--option", f"{k}={v}") for k, v in sorted(row.items()))), "--chd", "no-disc.chd"],
                           capture_output=True, text=True, timeout=60)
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
            for (other, w), more in sorted(needs.items()):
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


def pairs_of(row, keys):
    return {frozenset(p) for p in itertools.combinations([(k, row[k]) for k in keys], 2)}


def cover(options, needs, ask, seed=SEED):
    """(rows, impossible): full rows that together with the defaults and each value alone hold every pair of usable values; impossible:
    {pair: reason} for two values the program itself does not take together."""
    default = {k: d for k, _, d, _ in options if any(o == k for o, _ in needs)}
    domain = {k: [v for v in values if (k, v) in needs] for k, values, _, _ in options if k in default}
    keys, rng, impossible, rows = list(default), random.Random(seed), {}, []
    todo = set(itertools.chain(*(pairs_of(dict(zip((a, b), vs)), (a, b)) for a, b in itertools.combinations(keys, 2)
                                 for vs in itertools.product(domain[a], domain[b]))))

    def held(row):
        no = ask(row)
        return pairs_of(row, [k for k in keys if k not in no])

    for row in [default, *({**default, **more, k: v} for (k, v), more in needs.items())]:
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
            no = ask(small)
            impossible[pair] = "; ".join(sorted(set(no.values())))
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
    return " ".join(f"{k}={v}" for k, v in sorted(row.items())) or "the defaults"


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
    if mutant:      # two rows of the table that have no feature yet become the wrong options
        table = OPTION_TABLE.read_text()
        table = table.replace('#include "option_table.h"', f'#include "{ROOT}/src/pc/features/options/option_table.h"')
        for row in MUTANTS:
            table, n = re.subn(rf"(\[{row}\] = \{{.*?\.built = )PC_OPTION_LATER", r"\g<1>1", table, count=1, flags=re.S)
            if n != 1:
                raise SetupError(f"--mutant: no row {row} to build")
        (out / "option_table.c").write_text(table)
        first += [compiled("tests/data/optionpairs_mutant.c"), compiled(out / "option_table.c")]
    at = args.index("-o") + 2
    subprocess.run([*args[:at], *first, *args[at:], *(f"-Wl,--wrap={w}" for w in WRAPS)], cwd=ROOT, check=True)
    return out / "pc_game"


MUTANTS = ("PC_OPT_SAVE_ANYWHERE", "PC_OPT_SKIP_CUTSCENES", "PC_OPT_MASH_TEXT")


def files_of(home):
    return {str(p.relative_to(home)): hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(home.rglob("*")) if p.is_file()}


def sections(path):
    ini = configparser.RawConfigParser(strict=True, delimiters=("=",), comment_prefixes=("#",))
    ini.optionxform = str
    ini.read_string(path.read_text())
    return {s: dict(ini[s]) for s in ini.sections()}


def parse_record(text):
    """(options {key: (stored, used)}, passes [{field: value}], end {passes, presents, pictures}) of a recorder file; ValueError when it is not whole."""
    options, passes, end, parts = {}, [], None, {}
    for line in text.splitlines():
        kind, _, rest = line.partition(" ")
        if end is not None:
            raise ValueError("a line after the end")
        if kind == "O" and not passes and len(rest.split()) == 3:
            key, stored, used = rest.split()
            options[key] = (stored, used)
        elif kind == "P":
            fields = dict(f.split("=", 1) for f in rest.split())
            if fields["pass"] != str(int(passes[-1]["pass"]) + 1 if passes else 1):
                raise ValueError(f"pass {fields['pass']} is out of order")
            passes.append(fields)
        elif kind == "B" and passes and len(rest.split()) == 2:
            at = parts.setdefault(f"cd:{passes[-1]['cd']}+{passes[-1]['since']}", {})
            at.setdefault(rest.split()[0], bytes.fromhex(rest.split()[1]))      # the first pass of that moment, as in at_marks
        elif kind == "E" and len(rest.split()) == 4:
            end = dict(zip(("passes", "presents", "pictures"), map(int, rest.split()[:3])), hash=rest.split()[3], parts=parts)
        else:
            raise ValueError(f"not a line of the recorder: {line[:80]!r}")
    if end is None or end["passes"] != len(passes) or not passes or not options:
        raise ValueError("the record has no end")
    return options, passes, end


class Runner:
    """Runs of one program; a (row, first route) is run once and its later routes (`after`) follow in the same home."""

    def __init__(self, program, disc, card, routes, work, jobs, keep=None, sanitize=False, by_command=frozenset()):
        self.program, self.disc, self.card, self.routes, self.work, self.keep = program, disc, card, routes, work, keep
        self.by_command = by_command
        self.timeout = 3600 if sanitize else 1200
        self.pool = ThreadPoolExecutor(jobs)
        self.runs = {}
        self.group = {}
        for name, r in routes.items():
            self.group[name] = self.group[r["after"]] if r.get("after") else name

    def start(self, row, route, again=False):
        first = self.group[route]
        at = (tuple(sorted(row.items())), first, again)
        if at not in self.runs:
            self.runs[at] = self.pool.submit(self.home_run, dict(row), first, len(self.runs))
        return self.runs[at]

    def get(self, row, route, again=False):
        """{found: [...], passes, options, wav, card, dropped, seconds} of the run; an exception of its own is a finding too."""
        try:
            return self.start(row, route, again).result()[route]
        except Exception as e:  # noqa: BLE001 - whatever stopped the run, it did not pass
            return {"found": [f"GAP: the run stopped: {type(e).__name__}: {e}"], "passes": None}

    def home_run(self, row, first, number):
        folder = self.work / f"run{number}"
        config, data = folder / "home/.config/mml-pc", folder / "home/.local/share/mml-pc"
        config.mkdir(parents=True)
        data.mkdir(parents=True)
        (config / "config.ini").write_text(f"[game]\ndisc={self.disc}\nscale=2\n[audio]\nvolume=60\n[keyboard]\ncross=K\n")
        settings = config / "config-2.0.ini"
        settings.write_text(f"[game]\ndisc={self.disc}\nscale=2\n[audio]\nvolume=70\n[mouse]\nsquare=left\n[options]\n"
                            + "".join(f"{k}={v}\n" for k, v in sorted(row.items()) if k not in self.by_command))
        shutil.copyfile(self.card, data / "card1.mcd")
        out = {}
        for name in [n for n in self.routes if self.group[n] == first]:
            out[name] = self.route_run(row, name, folder, settings, data)
            if out[name]["found"] and any(r.get("after") == name for r in self.routes.values()):
                for later in [n for n in self.routes if self.group[n] == first and n not in out]:
                    out[later] = {"found": [f"GAP: not run, {name} before it failed"], "passes": None}
                break
        return out

    def route_run(self, row, name, folder, settings, data):
        route, home, found = self.routes[name], folder / "home", []
        record, wav, log = folder / f"{name}.rec", folder / f"{name}.wav", folder / f"{name}.log"
        mine = lambda: {f: h for f, h in files_of(home).items() if "2.0" not in f}  # noqa: E731
        old, asked = mine(), sections(settings)
        env = {k: v for k, v in os.environ.items() if not k.startswith("XDG_")}
        env["OPTIONPAIRS_MARKS"] = " ".join(split_mark(m)[0] for m in route["marks"])
        env.update(HOME=str(home), SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy", OPTIONPAIRS_LOG=str(record), MML_PC_MISSING="abort",
                   ASAN_OPTIONS="strict_string_checks=1:detect_stack_use_after_return=1", UBSAN_OPTIONS="print_stacktrace=1")
        started = time.monotonic()
        with log.open("wb") as stream:
            p = subprocess.Popen(["nice", "-n", "19", str(self.program), "--play", "--no-launcher", "--no-audio", "--audio-wav", str(wav), "--jev-log",
                                  str(folder / f"{name}.jev"), "--jev-record", "--press-file", str(ROOT / route["press"]), "--frames",
                                  str(route["frames"]), "--trace-state",
                                  *itertools.chain(*(("--option", f"{k}={v}") for k, v in sorted(row.items()) if k in self.by_command))],
                                 cwd=ROOT, env=env, stdin=subprocess.DEVNULL, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True)
            try:
                code = p.wait(self.timeout)
            except subprocess.TimeoutExpired:
                code = None
            finally:
                if p.poll() is None:
                    os.killpg(p.pid, signal.SIGKILL)
                    p.wait()
        seconds = time.monotonic() - started
        text = log.read_text(errors="replace")
        if code != 0:
            found.append("it did not end in time" if code is None else f"exit status {code}: {text.strip().splitlines()[-1:]}")
        if f"pc_game: frames {route['frames']} reached" not in text.splitlines():
            found.append("the route's last pass was not reached")
        if SANITIZER.search(text):
            found.append(f"sanitizer: {SANITIZER.search(text)[0]} ({os.path.relpath(log, ROOT)})")
        down = {int(n) for n in re.findall(r"^pc_game: press (\d+) .* down at pass=", text, re.M)}
        if down != set(range(1, route["presses"] + 1)):
            found.append(f"{route['presses'] - len(down)} of {route['presses']} presses never went down, first: "
                         f"{min(set(range(1, route['presses'] + 1)) - down, default='?')}")
        if mine() != old:
            found.append(f"files of 1.0 changed: {sorted(set(mine().items()) ^ set(old.items()))[0][0]}")
        try:
            if sections(settings) != asked:
                found.append("the settings file is not as it was written")
        except (OSError, configparser.Error) as e:
            found.append(f"the settings file cannot be read back: {e}")
        result = {"found": found, "passes": None, "seconds": seconds, "log": os.path.relpath(log, ROOT)}
        sound = AUDIO.findall(text)
        if len(sound) == 1:
            result["dropped"] = int(sound[0][2]) + int(sound[0][3])
        else:
            found.append("GAP: no summary of the sound")
        try:
            options, result["passes"], result["end"] = parse_record(record.read_text())
            for key, value in row.items():
                if options.get(key) != (value, value):
                    found.append(f"{key}={value} in the settings file, but the game has {options.get(key)}")
            if not result["end"]["pictures"]:
                found.append("GAP: no picture was seen")
        except (OSError, ValueError, KeyError) as e:
            found.append(f"GAP: the record: {e}")
        try:
            if result["passes"] and len(sound) == 1:
                result["heard"] = heard(wav, int(sound[0][0]) / int(sound[0][1]), result["passes"], env["OPTIONPAIRS_MARKS"].split())
            result["wav"] = hashlib.sha256(wav.read_bytes()).hexdigest()
            wav.unlink()        # 176 KB a second
            card = data / "card1-2.0.mcd"
            result["card"] = hashlib.sha256(card.read_bytes()).hexdigest()
            shutil.copyfile(card, folder / f"{name}.mcd")
            if route.get("card_files") and card_files(card) != route["card_files"]:
                found.append(f"{card_files(card)} saves on the card, not {route['card_files']}")
        except (OSError, ValueError, EOFError, ZeroDivisionError, wave.Error) as e:
            found.append(f"GAP: a result is missing: {e}")
        if self.keep and record.is_file():
            self.keep.mkdir(parents=True, exist_ok=True)
            stem = f"{folder.name}-{name}-{re.sub(r'[^a-z0-9.=]+', '_', show(row))}"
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

def every_pass(run, ref):
    """What is not the same as in `ref` on some pass, the pictures left out."""
    for a, b in zip(run["passes"], ref["passes"]):
        off = [k for k in b if k != "pictures" and a.get(k) != b[k]]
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


def at_marks(run, ref, route, waits):
    out = []
    for mark in (split_mark(m)[0] for m in route["marks"]):
        cd, since = MOMENT.fullmatch(mark).groups()
        a, b = (next((p for p in r["passes"] if (p["cd"], p["since"]) == (cd, since)), None) for r in (run, ref))
        if a is None or b is None:
            out.append(f"GAP: the mark {mark} was not reached {'with' if a is None else 'without'} the options")
            continue
        off, left = [], {*waits, *(f for u in route["unequal"] if mark in u["at"] for f in u["fields"])}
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


def judge(runner, checks, waits, row, names, singles, ask):
    """[(route, finding)] of a row; `singles`: the rows of one option, whose dropped sound a row that holds them may reach."""
    out = []
    of = {kind: {k for k in row if checks[k]["kind"] == kind} for kind in KINDS}
    plain = without(row, of["draws only"], ask)
    base = without(row, of["draws only"] | of["changes time"], ask)
    for rest, gone in ((plain, of["draws only"]), (base, of["draws only"] | of["changes time"])):
        if gone & set(rest):
            out.append(("all", f"GAP: {', '.join(sorted(gone & set(rest)))} cannot be taken out, another option needs it, so it is not compared"))
    allowed = [{}, *(s for s in singles if s.items() < row.items())] if row else []
    for name in names:
        run = runner.get(row, name)
        found = list(run["found"])
        if run["passes"] and not found:
            for ref_row, wanted, how in ((plain, bool(of["draws only"]), lambda r, ref: [f"not as without its drawing options: {f}" for f in every_pass(r, ref)]),
                                         (base, bool(of["changes time"]), lambda r, ref: at_marks(r, ref, runner.routes[name], waits))):
                if wanted:
                    ref = runner.get(ref_row, name)
                    found += how(run, ref) if ref["passes"] else [f"GAP: nothing to compare with: {show(ref_row)} did not run"]
            if not of["changes play"]:
                found += not_shown(run, runner.routes[name])
            if allowed and "dropped" in run:
                drops = [runner.get(s, name).get("dropped") for s in allowed]
                if None in drops:
                    found.append("GAP: a run with fewer options has no count of dropped sound")
                elif run["dropped"] > max(drops):
                    found.append(f"{run['dropped']} sound frames dropped, {max(drops)} at most with fewer options")
        out += [(name, f) for f in found]
    for key in sorted(row) if not out else []:      # does each option still do something beside the others?
        less, draws = drop(row, key, ask), checks[key]["kind"] == "draws only"
        same = True
        for name in names:
            run, ref = runner.get(row, name), runner.get(less, name)
            if not ref["passes"]:
                out.append((name, f"GAP: nothing to compare with: {show(less)} did not run"))
            same = same and bool(ref["passes"]) and run["end"]["hash"] == ref["end"]["hash"] and (draws or not every_pass(run, ref))
            if not same:
                break
        if row[key] in checks[key].get("same", {}):
            if not same:
                out.append(("all", f"{key}={row[key]} has to be as {show(less)} here (`same` in the checks file), and is not"))
        elif same:
            out.append(("all", f"GAP: {'no picture' if draws else 'nothing'} is another one than with {show(less)}, so nothing shows that {key} ran"))
    return out


def shortest(runner, checks, waits, row, names, singles, ask):
    """The smallest part of a failing row that fails too, and its findings."""
    tried = 0
    for size in range(1, len(row)):
        for part in itertools.combinations(sorted(row.items()), size):
            part = dict(part)
            if ask(part):       # one of them needs an option that is not in this part
                continue
            tried += 1
            if tried > SHRINK:
                return None, []
            found = [f for f in judge(runner, checks, waits, part, names, singles, ask) if "nothing shows" not in f[1]]
            if found:
                return part, found
    return row, []


def named_tests(tests):
    """[finding] for the tests of the `changes play` options."""
    out = []
    for test in tests:
        p = subprocess.run([sys.executable, "-m", "pytest", "-q", "-rs", test], cwd=ROOT, capture_output=True, text=True)
        if p.returncode or "skipped" in p.stdout or not re.search(r"\b\d+ passed", p.stdout):
            out.append(f"{test}: exit {p.returncode}: {p.stdout.strip().splitlines()[-1:]}")
    return out


# --- the command ----------------------------------------------------------------------------------------------------------------------------------

def make_card(program, recipe, disc, work):
    """The memory card the routes start with, made by the game itself on the way from a new game: its file in the run folder."""
    name = f"optionpairs-{work.name}.mcd"
    made = ROOT / "build/pc/cards" / name
    made.parent.mkdir(parents=True, exist_ok=True)
    env = {**os.environ, "OPTIONPAIRS_LOG": str(work / "card.rec"), "SDL_VIDEO_DRIVER": "dummy", "SDL_AUDIO_DRIVER": "dummy",
           "ASAN_OPTIONS": "detect_leaks=0"}
    p = subprocess.run([str(program), "--chd", str(disc), "--no-audio", "--no-card2", "--press-file", str(ROOT / recipe["press"]), "--save-card",
                        name, *shlex.split(recipe["saves"]), "--frames", "60000"], cwd=ROOT, env=env,
                       capture_output=True, text=True, timeout=1800)
    saved = re.findall(r"^pc_game: saved .* result (-?\d+)$", p.stdout, re.M)
    if SANITIZER.search(p.stdout + p.stderr):
        raise SetupError(f"making the card: sanitizer: {SANITIZER.search(p.stdout + p.stderr)[0]}")
    if p.returncode or saved != ["0"] * recipe["files"] or card_files(made) != recipe["files"]:
        raise SetupError(f"making the card: exit {p.returncode}: {(p.stdout + p.stderr).strip()[-500:]}")
    return Path(shutil.move(made, work / "start.mcd"))


def chosen(routes, wanted, quick):
    """(the routes to run, {what is left out: why})."""
    if wanted:
        if not set(wanted) <= set(routes):
            raise SetupError(f"--routes: only {', '.join(routes)}")
        return [n for n in routes if n in wanted], {f"route {n}": "not asked for (--routes)" for n in routes if n not in wanted}
    later = [n for n in routes if quick and routes[n].get("after")]
    return [n for n in routes if n not in later], {f"route {n}": f"--quick: it goes on from the save of {routes[n]['after']}" for n in later}


def parse_row(text):
    row = dict(p.split("=", 1) for p in text.split(",") if p)
    if len(row) != len([p for p in text.split(",") if p]):
        raise SetupError(f"--only: an option twice: {text}")
    return row


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--quick", action="store_true", help="each option alone, no pairs")
    ap.add_argument("--sanitize", action="store_true", help="the program of build/pc-san")
    ap.add_argument("--list", action="store_true", help="print the rows and what is not covered, run nothing")
    ap.add_argument("--jobs", type=int, default=0, help="runs at once (default: one a CPU)")
    ap.add_argument("--routes", nargs="+", help="only these routes")
    ap.add_argument("--only", nargs="+", help="only these rows (KEY=VALUE,KEY=VALUE; an empty one: the defaults)")
    ap.add_argument("--disc", type=Path, default=ROOT / "disks/us/MEGAMAN_LEGENDS.chd")
    ap.add_argument("--keep", type=Path, help="copy every record and log there")
    ap.add_argument("--mutant", action="store_true", help="link the wrong options of tests/data/optionpairs_mutant.c")
    ap.add_argument("--checks", type=Path, default=CHECKS)
    a = ap.parse_args(argv)
    began = time.monotonic()
    try:
        checks = {**load_checks(a.checks), **(load_checks(MUTANT_CHECKS) if a.mutant else {})}
        recipe, routes, waits = load_routes()
        names, not_run = chosen(routes, a.routes, a.quick)
        build = "build/pc-san" if a.sanitize else "build/pc"
        if not (ROOT / build / "pc_game").is_file() or not a.disc.is_file():
            raise SetupError(f"needs {build}/pc_game (make pc-options-test builds it) and the disc image {a.disc}")
        base = ROOT / "build/pc/optionpairs"
        base.mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix="run-", dir=base))
        program = link(build, work, a.mutant)
        ask = lambda row: refusals(program, row)  # noqa: E731
        p = subprocess.run([str(program), "--list-options"], capture_output=True, text=True, timeout=60)
        if p.returncode:
            raise SetupError(f"--list-options: exit {p.returncode}")
        options, left = listed(p.stdout)
        needs, greyed = usable(options, ask)
        for (key, value), why in greyed.items():
            left[f"{key}={value}"] = why
        left.update(not_run)
        default = {k: d for k, _, d, _ in options}
        singles = [{**more, k: v} for (k, v), more in needs.items() if v != default[k]]
        pairs, impossible = cover(options, needs, ask)
        unruled = sorted({k for k, _ in needs if any(o == k and v != default[k] for o, v in needs)} - set(checks))
        if unruled or not set(checks) <= {o[0] for o in options}:
            raise SetupError(f"{a.checks}: no entry for {unruled}, or one for no option: {sorted(set(checks) - {o[0] for o in options})}")
        for key, value in ((k, v) for k, e in checks.items() for v in e.get("same", {})):
            if (key, value) not in needs or value == default[key]:
                raise SetupError(f"{a.checks}: {key}: same: {value} is no value that can be used besides the default")
            left[f"{key}={value} where it is not as the default"] = checks[key]["same"][value]
        by_command = not_in_options(OPTION_TABLE.read_text(), re.findall(r"^[^\t\n]+", p.stdout, re.M))
        print(f"optionpairs: {len(options)} options; {len(singles)} values besides the defaults can be used; rows: the defaults, {len(singles)} alone, {len(pairs)} for the other pairs (seed {SEED})")
        for i, row in enumerate([{}, *singles, *pairs]):
            print(f"optionpairs: row {i}: {show(row)}")
        for what, why in left.items():
            print(f"optionpairs: not covered: {what}: {why}")
        for pair, why in impossible.items():
            print(f"optionpairs: never together: {show(dict(pair))}: {why}")
        if a.list:
            return 0
        rows = [{}, *singles, *([] if a.quick else pairs)]
        if a.only:
            rows = [parse_row(t) for t in a.only]
            for k, v in (kv for row in rows for kv in row.items()):
                if k not in checks or not any(k == o[0] and v in o[1] for o in options):
                    raise SetupError(f"--only: {k}={v} is no value of an option with an entry in the checks file")
        card = make_card(program, recipe, a.disc, work)
        print(f"optionpairs: the card is made ({time.monotonic() - began:.0f} s)", flush=True)
    except (SetupError, OSError, subprocess.SubprocessError, ValueError) as e:
        print(f"optionpairs: setup error: {e}", file=sys.stderr)
        return 2
    cpus = int(os.environ.get("MJS_CPUS") or len(os.sched_getaffinity(0)))
    runner = Runner(program, a.disc.resolve(), card, routes, work, a.jobs or cpus, a.keep, a.sanitize, by_command)
    for name in sorted(names, key=lambda n: -sum(r["frames"] for m, r in routes.items() if runner.group[m] == runner.group[n])):     # the longest first
        runner.start({}, name, again=True)
        for row in rows:
            runner.start(row, name)
    failed, table = 0, []
    for name in names:
        one, two = runner.get({}, name), runner.get({}, name, again=True)
        off = ["GAP: a run is missing"] if not (one["passes"] and two["passes"]) else every_pass(one, two)
        if not off and one["end"] != two["end"]:
            off = ["the pictures are other ones"]
        for f in off:
            failed += 1
            print(f"optionpairs: FAIL the defaults run twice are not the same: {name}: {f}")
    for row in rows:
        try:
            found = judge(runner, checks, waits, row, names, singles, ask)
        except (SetupError, subprocess.SubprocessError) as e:
            found = [("all", f"GAP: {e}")]
        kind = KINDS[max((KINDS.index(checks[k]["kind"]) for k in row), default=0)] if row else "-"
        took = sum(runner.get(row, n).get("seconds", 0) for n in names)
        drops = "/".join(str(runner.get(row, n).get("dropped", "?")) for n in names)
        table.append({"row": row, "kind": kind, "seconds": round(took), "dropped": drops, "found": found})
        print(f"optionpairs: {'FAIL' if found else 'ok  '} {show(row)} | {kind} | dropped {drops} | {took:.0f} s", flush=True)
        for name, f in found:
            print(f"optionpairs:      {name}: {f}")
        if found:
            failed += 1
            if len(row) > 1:
                try:
                    part, why = shortest(runner, checks, waits, row, names, singles, ask)
                except (SetupError, subprocess.SubprocessError) as e:
                    part, why = row, [("all", f"GAP: no smaller set was judged: {e}")]
                print(f"optionpairs:      shortest set that fails: {show(part) if part is not None else f'not found in {SHRINK} tries'}")
                for name, f in why[:4]:
                    print(f"optionpairs:        {name}: {f}")
    tests = sorted({t for row in rows for k in row for t in checks[k].get("tests") or []})
    for f in named_tests(tests):
        failed += 1
        print(f"optionpairs: FAIL {f}")
    runner.pool.shutdown()
    wall = time.monotonic() - began
    (work / "results.json").write_text(json.dumps({"rows": table, "left": left, "seconds": round(wall)}, indent=1) + "\n")
    print(f"optionpairs: {'FAIL' if failed else 'PASS'}: {len(rows)} rows over {len(names)} routes, {failed} failed, "
          f"{len(left)} options, values or routes not covered, {wall:.0f} s; {work.relative_to(ROOT)}")
    return int(bool(failed))


if __name__ == "__main__":
    sys.exit(main())
