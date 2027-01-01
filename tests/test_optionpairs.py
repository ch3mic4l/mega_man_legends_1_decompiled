"""tools/pc/optionpairs.py without the game: the option list, what can be used, the pairs, and that nothing it cannot see passes as clean. The
runs of the real program are `make pc-options-test`; its wrong options are test_wrong_options_are_found (skipped without the disc and build)."""
from array import array
from concurrent.futures import ThreadPoolExecutor
import itertools
import json
import os
from pathlib import Path
import random
import re
import subprocess
import sys
import time
import wave

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import gpu_run  # noqa: E402
import optionpairs as op  # noqa: E402
import savesum_check  # noqa: E402
sys.path.insert(0, str(ROOT / "tests"))
import optionpairs_rows as rows  # noqa: E402

CHECKS = {"g.draw": {"kind": "draws only"}, "g.time": {"kind": "changes time"}, "g.play": {"kind": "changes play", "used": {"r": {"from": "cd:1+1", "marks": "w"}}}}
OPTIONS = [("g.a", ["off", "on"], "off", "-"), ("g.b", ["x", "y", "z"], "x", "-"), ("g.c", ["off", "on"], "off", "Needs b"),
           ("g.d", ["off", "on"], "off", "Not included in this build"), ("g.e", ["1", "5", "10"], "5", "Needs c")]


def table(folder, monkeypatch, keys, state="1"):
    """A made-up option table and its header for the command: one built row a key."""
    ids = [f"PC_OPT_{k.split('.')[1].upper()}" for k in keys]
    (folder / "table.h").write_text("typedef enum {\n" + "".join(f"    {i},\n" for i in ids) + "    PC_OPT_COUNT\n} PcOptionId;\n")
    (folder / "table.c").write_text("".join(f'    [{i}] = {{.key = "{k}", .built = {state}}},\n' for i, k in zip(ids, keys)) + "};\n")
    monkeypatch.setattr(op, "OPTION_TABLE", folder / "table.c")
    monkeypatch.setattr(op, "OPTION_HEADER", folder / "table.h")


# --- the rules, without a program: the first tests of the file, so that an option without its entry is the first thing a coder reads ----------------

def test_every_built_option_has_its_entry_and_no_entry_is_for_nothing():
    """The real table against the real checks file. A line of `wrong` says what to write."""
    wrong = op.rules(op.load_checks(), op.built(op.OPTION_TABLE.read_text(), op.OPTION_HEADER.read_text()))
    assert not wrong, "\n".join(wrong)


# the rows built since 2026-12-22, written here by hand (never read from the table or the checks file)
NEWEST = ("controls.crosshair_color", "controls.crosshair_size", "controls.crosshair_opacity", "graphics.fix_flicker", "graphics.smooth_edges",
          "graphics.frame_rate", "graphics.upscaler_quality")


def test_a_real_row_without_its_entry_and_a_real_entry_without_its_row_are_named():
    """The real files with one thing wrong each: the newest entry gone; a row that is not built yet built; a built row taken back."""
    source, header, checks = op.OPTION_TABLE.read_text(), op.OPTION_HEADER.read_text(), op.load_checks()
    for key in NEWEST:      # also the one the program greys (graphics.smooth_edges): its row is built, so it has its entry
        less = {k: e for k, e in checks.items() if k != key}
        assert op.rules(less, op.built(source, header)) == [
            f"option_checks.yaml: no entry for {key}, whose row in option_table.c is built: add `{key}: {{kind: draws only | changes time | "
            "changes play, why: ...}` to src/pc/features/options/option_checks.yaml in the option's own commit (docs/commands/pc.md, \"A new option's entry\")"]
    # every row of the real table is built since FSR 2.3 and 3.1: the row not built yet is this one, taken back, without its entry
    later = 'CHOICE(qualities), .needs = NEEDS_UPSCALER, .built = PC_OPTION_LATER || PC_FSR_JOINED}'
    assert later in source
    back, less = source.replace("#define PC_FSR_JOINED 1", "#define PC_FSR_JOINED 0"), {k: e for k, e in checks.items() if k != "graphics.upscaler_quality"}
    assert back != source and op.rules(less, op.built(back, header)) == []
    said = op.rules(less, op.built(back.replace(later, later.replace("PC_OPTION_LATER || PC_FSR_JOINED", "1")), header))
    assert len(said) == 1 and said[0].startswith("option_checks.yaml: no entry for graphics.upscaler_quality, whose row")
    gone = 'TOGGLE, .fallback = PC_OPTION_FOLLOWS, .player = 1, .built = 1},\n};'
    assert gone in source       # the table's last row, game.long_drops
    said = op.rules(checks, op.built(source.replace(gone, gone.replace("= 1}", "= PC_OPTION_LATER}")), header))
    assert said == ["option_checks.yaml: game.long_drops: an entry for no row of option_table.c that is built (or, with `switch`, not built yet): take it out, "
                    "or build the row in the same commit"]


HEADER = "typedef enum {\n    PC_OPT_A,\n    PC_OPT_B,\n    PC_OPT_C,\n    PC_OPT_COUNT\n} PcOptionId;\n"
LATER = "#ifndef PC_OPTION_LATER\n#define PC_OPTION_LATER 0\n#endif\n"       # the switch the made-up table uses, defined as the real file defines it
SOURCE = (LATER + 'static const PcOptionRow rows[PC_OPT_COUNT] = {\n    [PC_OPT_A] = {.key = "g.a", .label = "A",\n        TOGGLE, .built = 1},\n'
          '    [PC_OPT_B] = {.key = "g.b", TOGGLE, .built = PC_OPTION_LATER},\n\n    [PC_OPT_C] = {.key = "g.c", .kind = PC_OPTION_ACTION, .built = 1},\n};\n')


def test_the_rows_of_the_table_are_read_from_its_source():
    """Built, not built in each of its two forms, and a row that holds no value, which is no option to check."""
    assert op.built(SOURCE, HEADER) == {"g.a": True, "g.b": False}
    assert op.built(SOURCE.replace("PC_OPTION_LATER", "0"), HEADER) == {"g.a": True, "g.b": False}
    assert op.built(SOURCE.replace("PC_OPTION_LATER", "1").replace(".kind = PC_OPTION_ACTION, ", ""), HEADER) == {"g.a": True, "g.b": True, "g.c": True}


SWITCHES = "#ifndef PC_FSR_JOINED\n#define PC_FSR_JOINED %s\n#endif\n"        # the second switch; SOURCE defines the first


@pytest.mark.parametrize("joined,text,is_built", [
    ("1", "PC_OPTION_LATER || PC_FSR_JOINED", True), ("0", "PC_OPTION_LATER || PC_FSR_JOINED", False), ("1", "PC_OPTION_LATER", False),
    ("0", "PC_FSR_JOINED || 1", True), ("1", "PC_FSR_JOINED", True), ("1", "0 || 0", False), ("0", "PC_OPTION_LATER||PC_FSR_JOINED || 1", True)])
def test_a_row_built_by_a_switch_is_read_by_its_whole_expression(joined, text, is_built):
    """m7-pairsdist20a review, finding 9: `.built = PC_OPTION_LATER || PC_FSR_JOINED` (the rows of FSR 2 and 3) was read as its left word alone, so
    a build with the right one at 1 had built rows the rule did not know of. The switches' values are those the file gives a plain build."""
    source = SWITCHES % joined + SOURCE.replace(".built = PC_OPTION_LATER", f".built = {text}")
    assert op.switches_of(source) == {"PC_OPTION_LATER": False, "PC_FSR_JOINED": joined == "1"}
    assert op.built(source, HEADER) == {"g.a": True, "g.b": is_built}
    assert bool(op.rules({"g.a": {}}, op.built(source, HEADER))) == is_built       # a built row without its entry is named


@pytest.mark.parametrize("text", ["PC_OPTION_LATER && PC_FSR_JOINED", "PC_OPTION_LATER || PC_OTHER", "!PC_FSR_JOINED", "PC_OPTION_LATER | PC_FSR_JOINED",
                                  "(PC_OPTION_LATER || PC_FSR_JOINED)", "PC_OPTION_LATER ||", "PC_FSR_JOINED > 0", "2 || PC_FSR_JOINED", "PC_FSR_JOINED ? 1 : 0", ""])
def test_an_expression_of_a_row_that_is_not_understood_stops(text):
    with pytest.raises(op.SetupError, match="g.b: want one row with one `.built = ` of 1, 0 or a switch the file defines"):
        op.built(SWITCHES % "1" + SOURCE.replace(".built = PC_OPTION_LATER", f".built = {text}"), HEADER)


def test_the_real_tables_switches_are_read_and_its_joined_rows_are_built():
    """The real file: FSR 2.3 and 3.1 are joined in a plain build, and every row that hangs on them is built and has its entry."""
    source = op.OPTION_TABLE.read_text()
    assert op.switches_of(source) == {"PC_OPTION_LATER": False, "PC_FSR_JOINED": True}
    assert source.count(".built = PC_OPTION_LATER || PC_FSR_JOINED") >= 1
    plain, joined = (op.built(source.replace("#define PC_FSR_JOINED 1", f"#define PC_FSR_JOINED {n}"), op.OPTION_HEADER.read_text()) for n in "01")
    more = sorted(k for k in joined if joined[k] and not plain[k])
    assert len(more) == source.count(".built = PC_OPTION_LATER || PC_FSR_JOINED") and more, more
    less = {k: e for k, e in op.load_checks().items() if k not in more}
    assert op.rules(op.load_checks(), joined) == []
    assert [line.split(":")[1].strip() for line in op.rules(less, joined)] == [f"no entry for {k}, whose row in option_table.c is built" for k in more]


@pytest.mark.parametrize("old,new", [
    (", .built = PC_OPTION_LATER", ""), (".built = PC_OPTION_LATER", ".built = 1, .built = 1"), (".built = PC_OPTION_LATER", ".built = 2"),
    (".built = PC_OPTION_LATER", ".built = PC_OPTION_LATER || PC_FSR_JOINED"),
    (".built = PC_OPTION_LATER", ".built = PC_OPTION_SOON"), (".built = PC_OPTION_LATER", ".built = !PC_OPTION_LATER"), ('"g.b"', '"g.a"'),
    ('    [PC_OPT_B] = {.key = "g.b", TOGGLE, .built = PC_OPTION_LATER},\n', ""), ("[PC_OPT_B]", "[PC_OPT_D]"), ("    [PC_OPT_B]", "        [PC_OPT_B]"),
    ("    PC_OPT_B,\n", ""), ("    PC_OPT_B,\n", "    PC_OPT_B,\n    PC_OPT_B,\n"), ("    PC_OPT_B,\n", "    PC_OPT_A,\n"), ("    PC_OPT_COUNT\n", ""), ("typedef enum", "enum"),
    ("[PC_OPT_B]", "[PC_OPT_A]"), ('    [PC_OPT_B] = {.key = "g.b", TOGGLE, .built = PC_OPTION_LATER},\n', '    [PC_OPT_B] = {.key = "g.b", TOGGLE, .built = PC_OPTION_LATER},\n' * 2),
    ('.key = "g.b"', '.label = "b"')])
def test_a_table_that_is_not_read_for_sure_stops(old, new):
    """A row without its `built`, with two, with another word, a key twice, a row or an id missing or twice, one id for two rows, or a row indented otherwise."""
    assert old in SOURCE + HEADER
    with pytest.raises(op.SetupError):
        op.built(SOURCE.replace(old, new), HEADER.replace(old, new))


A_ROW, B_ROW = '    [PC_OPT_A] = {.key = "g.a", .label = "A",\n        TOGGLE, .built = 1},\n', '    [PC_OPT_B] = {.key = "g.b", TOGGLE, .built = PC_OPTION_LATER},\n\n'


def test_the_rows_of_the_file_may_stand_in_another_order_than_the_ids():
    """As the real file has them since Pause in background and Crosshair (the row on its page, the id the last): each row names its id. What is read is the
    same and in the ids' order, which is that of --list-options; and the real file is such a file, or this test would have nothing real behind it."""
    assert A_ROW + B_ROW in SOURCE
    moved = SOURCE.replace(A_ROW + B_ROW, B_ROW + A_ROW)
    assert list(op.built(moved, HEADER).items()) == list(op.built(SOURCE, HEADER).items()) == [("g.a", True), ("g.b", False)]
    other = HEADER.replace("    PC_OPT_A,\n    PC_OPT_B,\n", "    PC_OPT_B,\n    PC_OPT_A,\n")
    assert list(op.built(SOURCE, other)) == list(op.built(moved, other)) == ["g.b", "g.a"]
    header, source = op.OPTION_HEADER.read_text(), op.OPTION_TABLE.read_text()
    ids = re.findall(r"^    (PC_OPT_\w+),$", header, re.M)
    in_file = re.findall(r"^    \[(PC_OPT_\w+)\] = ", source, re.M)
    assert sorted(ids) == sorted(in_file) and len(set(ids)) == len(ids) > 20 and ids != in_file and ids[-1] == "PC_OPT_CROSSHAIR"
    keys = dict(re.findall(r'^    \[(PC_OPT_\w+)\] = \{\.key = "([^"]+)"', source, re.M))
    assert [k for k in (keys[i] for i in ids) if k in op.built(source, header)] == list(op.built(source, header))


@pytest.mark.parametrize("checks,says", [
    ({"g.a": {}}, []), ({}, ["no entry for g.a, whose row in option_table.c is built: add `g.a: {kind: draws only | changes time | changes play, why: ...}` to src/pc"]),
    ({"g.a": {}, "g.b": {}}, ["g.b: an entry for no row of option_table.c that is built (or, with `switch`, not built yet)"]),
    ({"g.a": {}, "g.b": {"switch": {"on": "--b"}}}, []), ({"g.a": {}, "g.c": {}}, ["g.c: an entry for no row of option_table.c that is built: take it out"]),
    ({"g.a": {}, "g.x": {"switch": {"on": "--x"}}}, ["g.x: an entry for no row of option_table.c that is built: take it out"]),
    ({"g.b": {}}, ["no entry for g.a", "g.b: an entry for no row"])])
def test_a_built_row_needs_an_entry_and_an_entry_a_row(checks, says):
    """g.a is built, g.b is not, g.c holds no value, g.x is no row. Each thing wrong is one line."""
    said = op.rules(checks, op.built(SOURCE, HEADER))
    assert len(said) == len(says) and all(want in line for want, line in zip(says, said)), said


def ask(row):
    """A program: c works with b=y or b=z only, e with c only, d never, a and b=z not together."""
    no = {}
    if "g.d" in row and row["g.d"] != "off":
        no["g.d"] = "Not included in this build"
    if row.get("g.c", "off") == "on" and row.get("g.b", "x") == "x":
        no["g.c"] = "Needs b"
    if row.get("g.e", "5") != "5" and (row.get("g.c", "off") != "on" or "g.c" in no):
        no["g.e"] = "Needs c"
    if row.get("g.a") == "on" and row.get("g.b") == "z":
        no["g.a"] = "Not with z"
    return no


def test_every_pair_of_usable_values_is_in_a_row():
    needs, greyed = op.usable(OPTIONS, ask)
    assert greyed == {("g.d", "on"): "Not included in this build"}
    assert needs["g.c", "on"] == {"g.b": "y"} and needs["g.e", "10"] == {"g.b": "y", "g.c": "on"}
    rows, never = op.cover(OPTIONS, needs, ask)
    assert rows == op.cover(OPTIONS, needs, ask)[0]     # a fixed seed
    default = {k: d for k, _, d, _ in OPTIONS}
    every = [{}, *({**more, k: v} for (k, v), more in needs.items()), *rows]
    held = set()
    for row in every:       # counted here by the program's rule alone
        full = {**default, **row}
        held |= {frozenset(p) for p in itertools.combinations([(k, v) for k, v in full.items() if k not in ask(full)], 2)}
    for (a, va, *_), (b, vb, *_) in itertools.combinations(OPTIONS, 2):
        for pair in itertools.product([(a, v) for v in va], [(b, v) for v in vb]):
            assert (frozenset(pair) in held) != (frozenset(pair) in never or ("g.d", "on") in pair), pair
    assert frozenset({("g.a", "on"), ("g.b", "z")}) in never and len(rows) < 12


def test_a_default_that_is_greyed():
    """As graphics.fix_flicker: on by default, greyed without another row. Its `off` alone is no row of the test."""
    options = [("g.r", ["low", "high"], "low", "-"), ("g.f", ["off", "on"], "on", "Needs high")]
    assert op.usable(options, lambda row: {"g.f": "Not included"} if row.get("g.f") == "on" else {})[0] == {("g.r", "low"): {}, ("g.r", "high"): {}}

    def ask(row):
        return {"g.f": "Needs high"} if row.get("g.f") == "on" and row.get("g.r", "low") == "low" else {}
    needs, greyed = op.usable(options, ask)
    assert not greyed and needs["g.f", "off"] == needs["g.f", "on"] == {"g.r": "high"}


def test_a_value_alone_brings_only_what_it_needs():
    """As the 2.0 controls: b, c and d each need a, and none of them another one."""
    options = [(f"g.{k}", ["off", "on"], "off", "-") for k in "bcda"]
    needs, _ = op.usable(options, lambda row: {k: "Needs a" for k in ("g.b", "g.c", "g.d") if row.get(k) == "on" and row.get("g.a") != "on"})
    assert all(needs[f"g.{k}", "on"] == {"g.a": "on"} for k in "bcd") and needs["g.a", "on"] == {}


def test_the_list_of_the_program():
    line = "g.a\toff|on\toff\tGame\tLabel\tnow\t-"
    options, left = op.listed(f"{line}\ng.r\t1..10\t5\tGame\tR\tnow\t-\ng.act\t-\t-\tGame\tA\tnow\t-")
    assert options == [("g.a", ["off", "on"], "off", "-"), ("g.r", ["1", "5", "10"], "5", "-")]
    assert set(left) == {"g.act", "g.r (the values between 1, 5, 10)"}
    for bad in ("", "g.a\toff|on\toff", line.replace("\toff\t", "\tmaybe\t"), f"{line}\n{line}", line.replace("off|on", "off|off")):
        with pytest.raises(op.SetupError):
            op.listed(bad)


@pytest.mark.parametrize("code,said", [
    (0, "pc_game: --option g.a has no effect: no\nno-disc.chd"),        # it ran, so it never looked for the disc
    (2, "pc_game: --option g.b has no effect: no\nno-disc.chd"),        # another option than asked
    (2, "pc_game: --option g.a is odd\nno-disc.chd"),
    (2, "pc_game: setup error: --option: not a value of g.a"),
    (2, "something else stopped it"),
])
def test_an_answer_of_the_program_that_is_not_understood_stops(tmp_path, code, said):
    program = tmp_path / "program"
    program.write_text(f"#!/bin/sh\ncat >&2 <<'X'\n{said}\nX\nexit {code}\n")
    program.chmod(0o755)
    with pytest.raises(op.SetupError):
        op.refusals(program, {"g.a": "on"})


def test_asking_about_the_renderer_in_a_card_run(tmp_path, monkeypatch):
    """The question goes to gpu_run.py (check_asked) with the very command line that was started. The program asked about the
    renderer starts its device and says so (renderer_opt.c, start()); one that shows a window when it is only asked stops the test,
    in a card run and outside one, and so does one that answers on another device than the card in a card run."""
    import json
    ledger = tmp_path / "ledger"
    ledger.write_text("")

    def make(name, *lines):
        program = tmp_path / name
        program.write_text("#!/bin/sh\n" + "".join(f"echo '{line}' >&2\n" for line in lines) + "echo no-disc.chd >&2\nexit 2\n")
        program.chmod(0o755)
        return program
    program = make("program", "pc_game: renderer=vulkan (A Card)")
    cpu = make("cpu", "pc_game: renderer=vulkan (llvmpipe (LLVM 20.1.2, 256 bits))")
    without = make("without", "pc_game: Vulkan cannot start: this program was built without the Vulkan renderer; using the original renderer")
    draws = make("draws", "pc_game: renderer=vulkan (A Card)", "pc_game: video=x11 renderer=vulkan (A Card)")
    monkeypatch.setenv(gpu_run.CARD, "A Card")
    monkeypatch.setenv(gpu_run.LEDGER, str(ledger))
    assert op.refusals(program, {"graphics.renderer": "high", "g.a": "on"}) == {} and op.refusals(program, {"g.a": "on"}) == {}
    rows = [json.loads(line) for line in ledger.read_text().splitlines()]
    assert [r["asked"] for r in rows] == [f"{program} --option g.a=on --option graphics.renderer=high --chd no-disc.chd"]
    assert gpu_run.verdict(ledger, 0, [rows[0]["asked"] + " "])[0] == 1        # questions alone are no card run
    for other, why in ((cpu, "asked on llvmpipe"), (without, "asked in a card run, but Vulkan cannot start")):
        with pytest.raises(op.SetupError, match=why):
            op.refusals(other, {"graphics.renderer": "high", "g.c": "on"})
    for card in (True, False):
        if not card:
            monkeypatch.delenv(gpu_run.CARD)
        with pytest.raises(op.SetupError, match="a renderer spoke"):
            op.refusals(draws, {"graphics.renderer": "high", "g.b": str(card)})
    for other in (cpu, without):                        # outside a card run: the CPU driver's test, and a program without the renderer
        assert op.refusals(other, {"graphics.renderer": "high", "g.d": "on"}) == {}
    assert op.refusals(cpu, {"graphics.renderer": "high", "g.d": "on"}, True) == {}       # High resolution asked for: it has to start, wherever
    with pytest.raises(op.SetupError, match="High resolution was asked for .*g.d=on.*Vulkan cannot start"):
        op.refusals(without, {"graphics.renderer": "high", "g.d": "on"}, True)
    assert op.refusals(draws, {"g.a": "on"}) == {}      # not asked about the renderer: gpu_run.py does not count such a program either


def test_the_time_limit_of_a_run():
    high = {"graphics.renderer": op.HIGH, "graphics.resolution": "8x"}
    assert op.slow(high, {}) == op.SLOW == 10 and op.slow(high, {gpu_run.CARD: "x"}) == op.SLOW_CARD == 3
    assert op.slow({"graphics.resolution": "8x"}, {gpu_run.CARD: "x"}) == 1 and op.slow({}, {}) == 1


def test_the_real_files_load():
    checks = op.load_checks()
    _, routes, waits = op.load_routes()
    assert checks and routes and waits
    assert all(e["why"] for e in checks.values())


@pytest.mark.parametrize("text", [
    "version: 1\noptions: {g.a: {kind: draws, why: x}}", "version: 1\noptions: {g.a: {kind: draws only}}",
    "version: 2\noptions: {}", "version: 1", "options: [",
    "version: 1\noptions:\n  g.a: {kind: draws only, why: x}\n  g.a: {kind: changes time, why: x}",
    "version: 1\noptions: {g.a: {kind: draws only, why: x, used: {r: {from: 'cd:1+1', marks: x}}}}",
    *(f"version: 1\noptions: {{g.a: {{kind: changes play, why: x, used: {used}}}}}" for used in (
        "{}", "{r: 1}", "{r: {from: 'cd:1+1'}}", "{r: {marks: x}}", "{r: {from: 'pass:5', marks: x}}", "{r: {from: 'cd:1+1', marks: ''}}",
        "{r: {from: 'cd:1+1', test: 'tests/optionpairs_rows.py::no_such'}}", "{r: {from: 'cd:1+1', test: 'tests/no_such.py::x'}}",
        "{r: {from: 'cd:1+1', marks: x, test: 'tests/optionpairs_rows.py::run_and_shoot'}}", "{r: {from: 'cd:1+1', marks: x, twin: FIRE}}",
        "{r: {from: 'cd:1+1', marks: x, leaves: {'cd:1+1 txt': ''}}}", "{r: {from: 'cd:1+1', marks: x, leaves: {txt: x}}}", "{r: {from: 'cd:1+1', marks: x, with: g.b}}",
        "{r: {from: 'cd:1+1', test: 'tests/optionpairs_rows.py::run_and_shoot', leaves: {'cd:1+1 txt': x}}}", "{r: {from: 'cd:1+1', marks: x, more: 1}}")),
    *(f"version: 1\noptions: {{g.a: {{kind: changes play, why: x, switch: {switch}}}}}" for switch in ("{}", "--x", "{on: x}", "{on: ''}", "{1: --x}")),
    *(f"version: 1\noptions: {{g.a: {{kind: changes play, why: x, once: {once}}}}}" for once in (
        "{}", "{g.b=on: w}", "{g.b=on: {fields: [ram]}}", "{g.b=on: {fields: [], why: w}}", "{g.b=on: {fields: [rom], why: w}}", "{g.b=on: {fields: [ram], why: ''}}",
        "{g.a=on: {fields: [ram], why: w}}", "{g.b: {fields: [ram], why: w}}", "{g.b=on: {fields: ram, why: w}}")),
    "version: 1\noptions: {g.a: {kind: draws only, why: x, once: {g.b=on: {fields: [ram], why: w}}}}",
    "version: 1\noptions: {g.a: {kind: draws only, why: x, names: w}}", "version: 1\noptions: {g.a: {kind: changes play, why: x, names: ''}}",
    "version: 1\noptions: {g.a: {kind: changes play, why: x, names: [w]}}",
    "version: 1\noptions: {g.a: {kind: draws only, why: x, quiet: 1}}", "version: 1\noptions: {g.a: {kind: changes time, why: x, hidden: {'on': {g.b=on: w}}}}",
    *(f"version: 1\noptions: {{g.a: {{kind: draws only, why: x, same: {same}}}}}" for same in ("{}", "auto", "{auto: ''}", "{on: x}", "{auto: 1}", ""))])
def test_a_checks_file_that_is_not_sure_stops(tmp_path, text):
    path = tmp_path / "c.yaml"
    path.write_text(text)
    with pytest.raises(op.SetupError):
        op.load_checks(path)


@pytest.mark.parametrize("use,good", [({"from": "cd:1+1", "marks": "w", "twin": "UP", "with": ["g.b"]}, True), ({"from": "cd:1+1", "marks": "w", "with": ["g.x"]}, False),
                                      ({"from": "cd:1+1", "marks": "w", "with": ["g.a"]}, False), ({"from": "cd:1+1", "marks": "w", "leaves": {"cd:1+1 txt": "w"}}, True),
                                      ({"from": "cd:1+1", "marks": "w", "leaves": {"cd:1+2 txt": "w"}}, False),
                                      ({"from": "cd:1+1", "marks": "w", "leaves": {"cd:1+1 text": "w"}}, False),
                                      ({"from": "cd:1+1", "marks": "w", "leaves": {"cd:1+1 player+0xB6..0xB7": "w"}}, True),
                                      ({"from": "cd:1+1", "marks": "w", "leaves": {"cd:1+1 player+0xB7..0xB6": "w"}}, False),
                                      ({"from": "cd:1+1", "marks": "w", "leaves": {"cd:1+1 player+0x5F0..0x5F4": "w"}}, False),
                                      ({"from": "cd:1+1", "marks": "w", "leaves": {"cd:1+2 game+0x1..0x2": "w"}}, False)])
def test_where_an_option_is_used_is_a_route_there_is(use, good):
    entry = {"g.a": {"kind": "changes play", "used": {"r": use}}, "g.b": {"kind": "changes play"}}
    if good:
        op.check_used(entry, {"r": {"marks": ["cd:1+1 hp=80"]}})
        for routes in ({"s": {}}, {"r": {"after": "s"}}):       # no such route; no twin of a route that goes on from another, and no mark there
            with pytest.raises(op.SetupError):
                op.check_used(entry, routes)
    else:
        with pytest.raises(op.SetupError):
            op.check_used(entry, {"r": {"marks": ["cd:1+1 hp=80"]}})


def test_a_route_with_a_pass_moment_stops(tmp_path):
    (tmp_path / "p.press").write_text("pass:5 START\n")
    (tmp_path / "r.yaml").write_text("version: 1\ncard: {press: p, saves: s, files: 1}\nwaits: {}\nroutes: {a: {press: p.press, frames: 9, marks: ['cd:1+1']}}")
    with pytest.raises(op.SetupError, match="cd:N"):
        op.load_routes(tmp_path / "r.yaml", tmp_path)


@pytest.mark.parametrize("change", [("cd:1+1", "cd:1"), ("cd:1+1", "cd:1+1 a"), ("cd:1+1", "pass:4"), ("['cd:1+1']", "[]"), ("waits: {}", "waits: {ram: ''}"),
                                    ("waits: {}", "waits: {player+0x9..0x8: x}"), ("waits: {}", "waits: {ram+0x1..0x2: x}"), ("press: p.", "pres: p."), ("frames: 9, ", ""),
                                    (", files: 1", "")])
def test_a_routes_file_that_is_not_sure_stops(tmp_path, change):
    (tmp_path / "p.press").write_text("cd:1+1 START\n")
    text = "version: 1\ncard: {press: p, saves: s, files: 1}\nwaits: {}\nroutes: {a: {press: p.press, frames: 9, marks: ['cd:1+1']}}"
    path = tmp_path / "r.yaml"
    path.write_text(text)
    assert op.load_routes(path, tmp_path)[1]["a"]["presses"] == 1
    path.write_text(text.replace(*change))
    with pytest.raises(op.SetupError):
        op.load_routes(path, tmp_path)


@pytest.mark.parametrize("card,after,good", [("{press: q, saves: t, files: 1}", "", True), ("{press: q, saves: t}", "", False), ("{press: q, saves: t, files: 1, more: 1}", "", False),
                                             ("q", "", False), ("null", "", False), ("{press: q, saves: t, files: 1}", ", after: b", False)])
def test_a_route_may_bring_a_whole_card_of_its_own(tmp_path, card, after, good):
    """Not half a card, and none on a route that goes on in the home of another one, whose card is there already."""
    (tmp_path / "p.press").write_text("cd:1+1 START\n")
    path = tmp_path / "r.yaml"
    one = "press: p.press, frames: 9, marks: ['cd:1+1']"
    path.write_text(f"version: 1\ncard: {{press: p, saves: s, files: 1}}\nwaits: {{}}\nroutes: {{b: {{{one}}}, a: {{{one}, card: {card}{after}}}}}")
    if good:
        routes = op.load_routes(path, tmp_path)[1]
        assert routes["a"]["card"]["saves"] == "t" and "card" not in routes["b"]
    else:
        with pytest.raises(op.SetupError, match="r.yaml: a: card: "):
            op.load_routes(path, tmp_path)


@pytest.mark.parametrize("unequal,good", [
    ("{at: ['cd:1+1'], fields: [ram, player+0x9..0xA], why: x}", True), ("{at: ['cd:1+2'], fields: [ram], why: x}", False),
    ("{at: [], fields: [ram], why: x}", False), ("{at: ['cd:1+1'], fields: [], why: x}", False), ("{at: ['cd:1+1'], fields: [ram], why: ''}", False),
    ("{at: ['cd:1+1'], fields: [player+0x9], why: x}", False), ("{at: ['cd:1+1'], fields: [ram]}", False), ("{fields: [ram], why: x}", False)])
def test_what_a_route_leaves_out_names_its_marks(tmp_path, unequal, good):
    (tmp_path / "p.press").write_text("cd:1+1 START\n")
    path = tmp_path / "r.yaml"
    path.write_text(f"version: 1\ncard: {{press: p, saves: s, files: 1}}\nwaits: {{}}\nroutes: {{a: {{press: p.press, frames: 9, marks: ['cd:1+1 area=1'], unequal: [{unequal}]}}}}")
    if good:
        assert op.load_routes(path, tmp_path)[1]["a"]["unequal"][0]["at"] == ["cd:1+1"]
    else:
        with pytest.raises(op.SetupError):
            op.load_routes(path, tmp_path)


def test_a_field_is_left_out_at_its_mark_only():
    a, b = made(rng="1", vblank=9), made(rng="2", vblank=9)
    for run in (a, b):
        run["passes"].append({**run["passes"][0], "pass": "2", "cd": "2"})
    found = op.at_marks(b, a, {**ROUTES["r"], "marks": ["cd:1+1", "cd:2+1"]}, WAITS)
    assert found == ["mark cd:2+1: 1 differ: rng 1 -> 2"]


@pytest.mark.parametrize("hands,count", [
    ("# x\n\ncd:1+1 key O 9\n+5 tap K,4/12 40\ncd:1+2 click L 3\ncd:1+3 look -4,5 6\n+7 stick 20000,-1 8\ncd:1+4 turn 1092 9\n", 6), ("", 0), ("# x\n", 0), ("+5 key O 9\n", 0),
    ("cd:1+1 key O\n", 0), ("cd:1+1 key O 0\n", 0), ("pass:4 key O 9\n", 0), ("cd:1+1 tap K 9\n", 0), ("cd:1+1 look 4 9\n", 0), ("cd:1+1 click R 9\n", 0),
    ("cd:1+1 press O 9\n", 0), ("cd:1+1 turn -5 9\n", 0), ("cd:1+1 turn 5,6 9\n", 0), (None, 0)])
def test_the_hands_of_a_route_are_counted_or_refused(tmp_path, hands, count):
    (tmp_path / "p.press").write_text("cd:1+1 START\n")
    if hands is not None:
        (tmp_path / "p.hands").write_text(hands)
    path = tmp_path / "r.yaml"
    path.write_text("version: 1\ncard: {press: p, saves: s, files: 1}\nwaits: {}\nroutes: {a: {press: p.press, hands: p.hands, frames: 9, marks: ['cd:1+1']}}")
    if count:
        assert op.load_routes(path, tmp_path)[1]["a"]["hand_count"] == count
    else:
        with pytest.raises((op.SetupError, OSError)):
            op.load_routes(path, tmp_path)


def test_a_route_that_is_not_run_is_named():
    routes = {"a": {}, "b": {"after": "a"}, "c": {"after": None}}
    assert op.chosen(routes, None, False) == (["a", "b", "c"], {})
    names, left = op.chosen(routes, None, True)
    assert names == ["a", "c"] and list(left) == ["route b"]
    names, left = op.chosen(routes, ["b"], True)
    assert names == ["b"] and list(left) == ["route a", "route c"]
    with pytest.raises(op.SetupError):
        op.chosen(routes, ["d"], False)


def test_a_mark_and_what_it_shows():
    assert op.split_mark("cd:9+20 title=2 hp=-10") == ("cd:9+20", {"title": "2", "hp": "-10"})


# One pass line as the recorder writes it, copied here by hand: 60 fields.
LINE = ("P pass=1 vblank=9 cd=0 since=0 ram=00000000000000a1 pad=00000000000000a2 flags=00000000000000a3 pieces=00000000000000a4 player=00000000000000a5"
        " game=00000000000000a6 pictures=00000000000000a7 start=0 pitch=0 foes=f0:14:30:-5:0:7:1:2:1,b3:9:0:1:2:3:0:0:0 stage=3 win=0 x=1055 y=-1 z=7936 yaw=3072 hp=80"
        " gmode=3 mode=0 msg=0 ask=0 sel=0 txt=0 stun=0 lock=0 fire=0 rand_calls=12 chapter=1 pending_chapter=-1 area=1 step=2 title=0 flag1a=0 flag0=1 flag4=0"
        " flag605=0 flag606=0 flag608=0 flag609=0 flag7e1=0 flag21=0 flag44=0 flag53=0 flag534=0 flag535=0 flag536=0 flag49=0 flag607=0 flag2a=0 flag44b=0"
        " flag563=0 flag4c8=0 wsel=0 flag604=0 flag521=0 jump=0")
LINE2 = LINE.replace("pass=1 ", "pass=2 ").replace("cd=0 since=0", "cd=1 since=1").replace("a1 pad", "b1 pad")
RECORD = f"O g.a off off\n{LINE}\n{LINE2}\nS 2 0 1 320 240 666 500 0\nQ g.a off off\nH {'d' * 16} 3 {'1' * 16} 0\nE 2 9 3 {'c' * 16} 0\n"
AT_MARK = RECORD.replace("\nS 2", f"\nB player {'0a' * 0x5F4}\nB game {'01' * 0x210}\nS 2")


def test_two_runs_hold_an_equal_value_once():
    """Hundreds of runs are held at a time: a value of its own for each field of each pass is 6 KB a pass."""
    a, b = (op.parse_record(RECORD, ["g.a"], [])[1] for _ in range(2))
    assert all(p[k] is q[k] for p, q in zip(a, b) for k in p)


def test_a_record_is_whole_or_refused():
    options, passes, end = op.parse_record(RECORD, ["g.a"], [])
    assert options == {"g.a": ("off", "off")} and [p["ram"][-2:] for p in passes] == ["a1", "b1"] and end["pictures"] == 3 and len(passes[0]) == 60
    lines = RECORD.splitlines(keepends=True)
    for bad in ("", "".join(lines[:-1]), "".join(lines[1:]), "".join([lines[0], *lines[2:]]), RECORD + "x\n", RECORD.replace("E 2", "E 3"),
                "".join([lines[0], lines[2], lines[1], *lines[3:]]), RECORD.replace("P pass=2", "Q pass=2"),
                # m7-pairsdist20afix1: how a picture came to the window and the options at the end are part of a whole record
                RECORD.replace(lines[3], ""), RECORD.replace(lines[4], ""), RECORD.replace(lines[4], lines[4] * 2), RECORD.replace("Q g.a", "Q g.b"),
                RECORD.replace("S 2 0 1 320", "S 2 0 320"), RECORD.replace("S 2 0", "S 2 -1"), "".join([*lines[:2], lines[4], lines[2], lines[3], *lines[5:]]),
                "".join([lines[3], *lines[:3], *lines[4:]]), "".join([*lines[:3], lines[4], lines[3], *lines[5:]]),
                # the pictures with a larger place and the others, hashed apart: the line once, after the options at the end, its two counts all
                # the pictures seen, and a kind of place that held pictures named by a line
                RECORD.replace(lines[5], ""), RECORD.replace(lines[5], lines[5] * 2), "".join([*lines[:4], lines[5], lines[4], lines[6]]),
                RECORD.replace(f"{'d' * 16} 3", f"{'d' * 16} 2"), RECORD.replace(f"{'d' * 16} 3 {'1' * 16} 0", f"{'d' * 16} 2 {'1' * 16} 1"),
                RECORD.replace(f"H {'d' * 16}", "H d"), RECORD.replace("666 500 0\n", "666 500 2\n"), RECORD.replace("666 500 0\n", "666 500\n"), RECORD.replace("Q g.a off off", "Q g.a off"), lines[0] + f"E 0 0 0 {'c' * 16} 0\n", RECORD.replace(f"{'c' * 16} 0", "c" * 16),
                RECORD.replace("c" * 16, "c"), lines[0] + RECORD, RECORD.replace("O g.a", "O g.b")):
        with pytest.raises(ValueError):
            op.parse_record(bad, ["g.a"], [])
    with pytest.raises(ValueError, match="no line of the options g.b"):
        op.parse_record(RECORD, ["g.a", "g.b"], [])
    with pytest.raises(ValueError, match="no line of the options at the end: g.b"):
        op.parse_record(RECORD.replace("O g.a off off\n", "O g.a off off\nO g.b on on\n"), ["g.a", "g.b"], [])
    assert end["last"] == {"g.a": ("off", "off")} and end["shown"] == [dict(after=2, picture=2, direct=0, larger=1, in_w=320, in_h=240, out_w=666, out_h=500, game=0)]
    assert end["places"] == {True: ("d" * 16, 3), False: ("1" * 16, 0)}
    mixed = RECORD.replace(lines[3], lines[3] + "S 5 4 1 1280 960 666 500 1\n").replace(f"{'d' * 16} 3 {'1' * 16} 0", f"{'d' * 16} 2 {'1' * 16} 1")
    assert op.parse_record(mixed, ["g.a"], [])[2]["places"][False] == ("1" * 16, 1)
    blind = RECORD.replace(lines[3], "").replace(f"{'d' * 16} 3", f"{'d' * 16} 0").replace("E 2 9 3", "E 2 9 0")       # no picture was seen: nothing to say of one (the run is a gap elsewhere)
    assert op.parse_record(blind, ["g.a"], [])[2]["shown"] == []


def test_the_summary_of_the_sound_is_the_one_the_program_prints():
    """The words of audio.c's own format, its numbers counted up: a word more there is known before a run."""
    text = (ROOT / "src/pc/sdl/audio.c").read_text()
    text = text[text.index('"pc_game: audio: %" PRIu64 " frames over'):]
    text = "".join(re.findall(r'"([^"]*)"|(?:PRIu64)', text[:text.index("s.frames_in")]))
    count = itertools.count(1)
    line = re.sub(r"%u|%", lambda _: str(next(count)), text).replace("\\n", "\n")
    names = re.findall(r"(\d+)(?: (\w+))?", line)
    found = op.AUDIO.findall(line)
    assert len(found) == 1, line
    assert found[0] == (names[0][0], next(n for n, w in names if w == "vblanks"), next(n for n, w in names if w == "dropped"), names[-1][0])
    assert not op.AUDIO.findall(line.replace(" skipped", " skipped, 7 late"))


def test_the_fields_are_those_of_the_recorder():
    """The tool's list against the format strings the program prints with: a field more or less there is known before a run."""
    observer, state = ((ROOT / f).read_text() for f in ("tools/pc/optionpairs_observer.c", "src/pc/game/jev_link.c"))
    own = observer[observer.index('fprintf(out, "P pass'):observer.index("ev->pass, pc_clock")]
    state = state[state.index('"stage=%d win'):state.index("(int)Game_stage, (unsigned)*PS1_P")]
    names = re.findall(r"(\w+)=", own) + ["foes"] + re.findall(r"(\w+)=", state)
    assert names == list(op.FIELDS) == re.findall(r"(\w+)=", LINE)


@pytest.mark.parametrize("old,new,says", [
    (" flags=00000000000000a3", "", "missing: flags"), (" jump=0", "", "missing: jump"), (" jump=0", " jump=0 later=1", "unknown: later"),
    (" hp=80", " hp=80 hp=80", "twice: hp"), (" hp=80", " hp=", "not of its form: hp="), ("00000000000000a1", "a1", "not of its form: ram=a1"),
    (" x=1055 y=-1", " y=-1 x=1055", "another order"), (":2:1,b3", ",b3", "not of its form: foes="), (" hp=80", "  hp=80", "unknown: (empty)")])
def test_a_field_missing_unknown_or_twice_is_refused(old, new, says):
    """In every line of the record, so that two runs would agree on it."""
    assert old in LINE
    with pytest.raises(ValueError) as e:
        op.parse_record(RECORD.replace(old, new), ["g.a"], [])
    assert says in str(e.value)


def test_the_bytes_of_a_mark():
    parts = op.parse_record(AT_MARK, ["g.a"], ["cd:1+1", "cd:5+5"])[2]["parts"]
    assert parts == {"cd:1+1": {"player": bytes([10]) * 0x5F4, "game": bytes([1]) * 0x210}}
    player, game = (line + "\n" for line in AT_MARK.splitlines() if line.startswith("B "))
    for bad in (AT_MARK.replace("0a", "0", 1), AT_MARK.replace("0a", "", 1), player + AT_MARK, AT_MARK.replace(player, ""), AT_MARK.replace(game, ""),
                AT_MARK.replace(player, player + player), AT_MARK.replace("B game", "B foes"), RECORD):
        with pytest.raises(ValueError):
            op.parse_record(bad, ["g.a"], ["cd:1+1"])
    with pytest.raises(ValueError):
        op.parse_record(AT_MARK, ["g.a"], [])


# --- the judging, on made-up runs ---------------------------------------------------------------------------------------------------------------

ROUTES = {"r": {"marks": ["cd:1+1"], "unequal": [{"at": ["cd:1+1"], "fields": ["rng"], "why": "w"}]}}
WAITS = {"pass": "w", "vblank": "w"}


def free(row):
    return {}


def made(ram="7", pictures="p0", vblank=9, wav="w", card="c", dropped=0, found=(), **more):
    passes = [{"pass": "1", "cd": "1", "since": "1", "vblank": str(vblank), "ram": ram, "pictures": "x", "rng": "1", **more}]
    return {"found": list(found), "passes": passes, "wav": wav, "card": card, "dropped": dropped, "end": {"hash": pictures}, "seconds": 1}


class Runs:
    routes = ROUTES

    def __init__(self, **runs):
        self.runs = runs

    def start(self, row, name, again=False, less=None):
        """Nothing to play: the runs are made up."""

    def get(self, row, name, again=False, less=None):
        key = "_".join(sorted(k[2:] for k in row)) or "none"
        return self.runs[f"{key}@{name}" if f"{key}@{name}" in self.runs else key]


def judged(row, singles=(), **runs):
    return [f for _, f in op.judge(Runs(**{"none": made(), "draw": made(pictures="p1"), "time": made(vblank=5), **runs}), CHECKS, WAITS,
                                   {f"g.{k}": "on" for k in row}, ["r"], [{f"g.{s}": "on"} for s in singles], free)]


def test_what_holds_is_clean():
    assert judged([]) == judged(["draw"]) == judged(["time"]) == []
    assert judged(["draw", "time"], ["draw", "time"], draw_time=made(vblank=5, pictures="p1")) == []


@pytest.mark.parametrize("row,runs,says", [
    (["draw"], {"draw": made(ram="8", pictures="p1")}, "pass 1: ram 7 -> 8"),
    (["draw"], {"draw": made(vblank=8, pictures="p1")}, "vblank"),
    (["draw"], {"draw": made(wav="v", pictures="p1")}, "sound"),
    (["draw"], {"draw": made(card="d", pictures="p1")}, "memory card"),
    (["draw"], {"draw": made()}, "no picture is another one than with everything off"),
    (["draw"], {"none": {"found": ["x"], "passes": None}}, "nothing to compare"),
    (["time"], {"time": made(ram="8", vblank=5)}, "mark cd:1+1: 1 differ: ram 7 -> 8"),
    (["time"], {"time": made(vblank=5, cd="2")}, "was not reached with the options"),
    (["time"], {"none": made(cd="2"), "time": made(vblank=5)}, "was not reached without"),
    (["time"], {"time": made()}, "nothing is another one than with everything off, so nothing shows that g.time ran"),
    (["time"], {"time": made(vblank=5, dropped=1)}, "1 sound frames dropped, 0 at most"),
    (["time"], {"time": {**made(vblank=5), "heard": {"cd:1+1": False}}, "none": {**made(), "heard": {"cd:1+1": True}}}, "sound in the second before it: True -> False"),
    (["time"], {"time": made(vblank=5, foes="f1:2"), "none": made(foes="f1:3")}, "foes f1:3 -> f1:2"),
    (["time"], {"time": made(vblank=5, found=["exit status 1"])}, "exit status 1"),
    (["draw", "time"], {"draw_time": made(vblank=5)}, "no picture is another one than with g.time=on, so nothing shows that g.draw ran"),
    (["draw", "time"], {"draw_time": made(pictures="p1"), "time": made(vblank=5)}, "not as without its drawing options"),
    (["draw", "time"], {"draw_time": made(vblank=5, pictures="p1", rng="2")}, "not as without its drawing options"),
    (["draw", "time"], {"draw_time": made(vblank=5, pictures="p1", dropped=4), "time": made(vblank=5, dropped=4), "draw": made(dropped=3)}, None),
    (["draw", "time"], {"draw_time": made(vblank=5, pictures="p1", dropped=4), "time": made(vblank=5, dropped=1)}, "4 sound frames dropped, 1 at"),
    (["draw", "time"], {"draw_time": made(vblank=5, pictures="p1", dropped=0), "time": {**made(vblank=5), "dropped": None}}, "no count of dropped sound"),
    (["draw", "time"], {"draw_time": made(vblank=5, pictures="p1"), "draw": {"found": ["x"], "passes": None}}, "g.draw=on did not pass: x"),
    (["play", "time"], {"play_time": made(vblank=5, hp="1"), "play": made(hp="2")}, "mark cd:1+1: 1 differ: hp 2 -> 1"),
    (["play", "time"], {"play_time": made(vblank=5, hp="2"), "play": made(hp="2")}, None),
    (["play", "time"], {"play_time": made(hp="2"), "play": made(hp="2")}, "than with g.play=on, so nothing shows that g.time ran"),
    (["play", "time"], {"play_time": made(vblank=5), "play": made(hp="2"), "time": made(vblank=5)}, "hp 2 -> None"),
])
def test_what_does_not_hold_is_found(row, runs, says):
    found = judged(row, ["draw", "time"] if len(row) > 1 else [], **runs)
    assert any(says in f for f in found) if says else found == []


def test_two_that_draw_and_one_hides_the_other():
    """The pair's pictures are those of the first alone: the second's drawing is lost."""
    checks = {"g.a": {"kind": "draws only"}, "g.b": {"kind": "draws only"}}
    runs = {"none": made(), "a": made(pictures="pa"), "b": made(pictures="pb"), "a_b": made(pictures="pa")}
    row = {"g.a": "on", "g.b": "on"}
    assert [f for _, f in op.judge(Runs(**runs), checks, WAITS, row, ["r"], [], free)] == \
        ["GAP: no picture is another one than with g.a=on, so nothing shows that g.b ran"]
    assert op.judge(Runs(**{**runs, "a_b": made(pictures="pab")}), checks, WAITS, row, ["r"], [], free) == []


def test_two_that_change_play_and_one_hides_the_other():
    """Each is judged together with the other, and what the pair does is what the first does alone."""
    checks = {k: {"kind": "changes play", "used": {"r": {"from": "cd:1+1", "marks": "w", "leaves": {"cd:1+1 hp": "w"}, "with": [o]}}} for k, o in (("g.a", "g.b"), ("g.b", "g.a"))}
    runs = {"none": made(), "a": made(hp="1"), "b": made(hp="2"), "a_b": made(hp="1")}
    assert [f for _, f in op.judge(Runs(**runs), checks, WAITS, {"g.a": "on", "g.b": "on"}, ["r"], [], free)] == \
        ["GAP: nothing is another one than with g.a=on, so nothing shows that g.b ran"]


@pytest.mark.parametrize("auto,both,says", [
    (made(), made(vblank=5), None), (made(pictures="p1"), made(vblank=5), "g.draw=auto has to be as everything off here"),
    (made(), made(vblank=5, pictures="p1"), "g.draw=auto has to be as g.time=on here"), (made(ram="8"), made(vblank=5), "ram 7 -> 8")])
def test_a_value_that_is_the_same_here_has_to_be(auto, both, says):
    checks = {**CHECKS, "g.draw": {"kind": "draws only", "same": {"auto": "w"}}}
    runs = Runs(none=made(), draw=auto, time=made(vblank=5), draw_time=both)
    found = [f for row in ({"g.draw": "auto"}, {"g.draw": "auto", "g.time": "on"}) for _, f in op.judge(runs, checks, WAITS, row, ["r"], [], free)]
    assert any(says in f for f in found) if says else found == []
    assert op.judge(runs, checks, WAITS, {"g.draw": "on"}, ["r"], [], free) if says is None else True      # another value of it still has to show


@pytest.mark.parametrize("runs,row,says", [
    ({}, {"g.draw": "on", "g.by": "x"}, None),
    ({"by_draw": made(pictures="p3")}, {"g.draw": "on", "g.by": "x"}, "g.draw=on has to show nothing beside g.by=x (`hidden` in the checks file), and does"),
    ({}, {"g.draw": "on", "g.by": "y"}, "no picture is another one than with g.by=y, so nothing shows that g.draw ran"),
    ({}, {"g.draw": "more", "g.by": "x"}, "no picture is another one than with g.by=x, so nothing shows that g.draw ran"),
    ({"draw": made()}, {"g.draw": "on"}, "no picture is another one than with everything off")])
def test_a_value_hidden_beside_another_has_to_be_and_only_there(runs, row, says):
    checks = {"g.draw": {"kind": "draws only", "hidden": {"on": {"g.by=x": "w"}}}, "g.by": {"kind": "draws only"}}
    runs = {"none": made(), "draw": made(pictures="p1"), "by": made(pictures="p2"), "by_draw": made(pictures="p2"), **runs}
    found = [f for _, f in op.judge(Runs(**runs), checks, WAITS, row, ["r"], [], free)]
    assert any(says in f for f in found) if says else found == [], found


def shown(*pictures, end=None, **more):
    """A run of one pass a picture hash: cd:1+1, cd:1+2, ...; a pass line holds the pictures before it."""
    run = made(pictures=end or pictures[-1], **more)
    run["passes"] = [{**run["passes"][0], "pass": str(i), "since": str(i), "pictures": p} for i, p in enumerate(pictures, 1)]
    return run


SEEN = {"g.draw": {"kind": "draws only", "seen": {"r": {"from": "cd:1+2", "why": "the mouse moves"}}}, "g.by": {"kind": "draws only"}}


@pytest.mark.parametrize("draw,says", [
    (shown("a", "a", "b"), None), (shown("a", "a", "a", end="b"), None),
    (shown("a", "b", "b"), "g.draw=on has to be seen here from cd:1+2 on (`seen` in the checks file: the mouse moves): a picture is another one by pass 2 (cd:1+2), "
                           "before cd:1+2 than with everything off"),
    (shown("b", "b", "b"), "a picture is another one by pass 1 (cd:1+1), before cd:1+2"),
    (shown("a", "a", "a"), "no picture is another one than with everything off, so nothing shows that g.draw ran"),
    ({**shown("a", "a", "b"), "passes": [{**p, "since": str(int(p["since"]) + 5)} for p in shown("a", "a", "b")["passes"]]}, "pass 1: since 1 -> 6")])
def test_an_option_that_has_to_be_seen_on_a_route_is_seen_there_and_not_before(draw, says):
    found = [f for _, f in op.judge(Runs(none=shown("a", "a", "a"), draw=draw), SEEN, WAITS, {"g.draw": "on"}, ["r"], [], free)]
    assert found == [] if says is None else any(says in f for f in found), found


def test_what_is_seen_on_another_route_only_is_not_seen_here():
    """The entry names r; the pictures differ on s alone: that shows that the option ran, and not that it is seen where the entry says."""
    runs = Runs(**{"none": shown("a", "a", "a"), "draw@r": shown("a", "a", "a"), "draw@s": shown("a", "a", "b")})
    runs.routes = {"r": ROUTES["r"], "s": ROUTES["r"]}
    assert op.judge(runs, SEEN, WAITS, {"g.draw": "on"}, ["r", "s"], [], free) == [
        ("r", "g.draw=on has to be seen here from cd:1+2 on (`seen` in the checks file: the mouse moves): no picture is another one than with everything off")]
    assert op.judge(runs, SEEN, WAITS, {"g.draw": "on"}, ["s"], [], free) == []      # r is not run (--routes): its `not covered` line says so
    runs.runs["draw@r"] = shown("a", "a", "b")
    assert op.judge(runs, SEEN, WAITS, {"g.draw": "on"}, ["r", "s"], [], free) == []


def test_what_has_to_be_seen_is_compared_with_the_row_without_it_at_the_same_moment():
    """Beside another option the reference is that option alone; a moment that is not there, or a reference with a finding, is no pass."""
    runs = {"none": shown("a", "a", "a"), "by": shown("c", "c", "c"), "draw": shown("a", "a", "b"), "by_draw": shown("c", "c", "d")}
    row = {"g.draw": "on", "g.by": "on"}
    assert op.judge(Runs(**runs), SEEN, WAITS, row, ["r"], [], free) == []
    assert "before cd:1+2 than with g.by=on" in op.judge(Runs(**{**runs, "by_draw": shown("c", "d", "d")}), SEEN, WAITS, row, ["r"], [], free)[0][1]
    far = {"g.draw": {"kind": "draws only", "seen": {"r": {"from": "cd:1+9", "why": "w"}}}}
    assert "GAP: cd:1+9 was not reached" in op.judge(Runs(**runs), far, WAITS, {"g.draw": "on"}, ["r"], [], free)[0][1]
    assert op.not_seen(shown("a", "a", "b"), shown("a", "a"), "cd:1+2").startswith("GAP: cd:1+2 was not reached, or at another pass")
    assert op.not_seen(shown("a", "b"), {**shown("a", "a"), "passes": shown("a", "a", "a")["passes"][1:]}, "cd:1+2").startswith("GAP")


def test_a_value_that_is_hidden_is_not_asked_to_be_seen():
    checks = {"g.draw": {**SEEN["g.draw"], "hidden": {"on": {"g.by=on": "w"}}}, "g.by": {"kind": "draws only"}}
    runs = {"none": shown("a", "a", "a"), "by": shown("c", "c", "c"), "draw": shown("a", "a", "b"), "by_draw": shown("c", "c", "c")}
    assert op.judge(Runs(**runs), checks, WAITS, {"g.draw": "on", "g.by": "on"}, ["r"], [], free) == []


@pytest.mark.parametrize("entry,good", [
    ("{kind: draws only, why: x, seen: {r: {from: 'cd:1+1', why: w}}}", True), ("{kind: changes time, why: x, seen: {r: {from: 'cd:1+1', why: w}}}", False),
    ("{kind: draws only, why: x, seen: {}}", False), ("{kind: draws only, why: x, seen: {r: {from: 'pass:5', why: w}}}", False),
    ("{kind: draws only, why: x, seen: {r: {from: 'cd:1+1'}}}", False), ("{kind: draws only, why: x, seen: {r: {from: 'cd:1+1', why: ''}}}", False),
    ("{kind: draws only, why: x, seen: {r: {from: 'cd:1+1', why: w, to: 'cd:1+2'}}}", False), ("{kind: draws only, why: x, seen: [r]}", False),
    ("{kind: draws only, why: x, seen: {q: {from: 'cd:1+1', why: w}}}", False),
    ("{kind: draws only, why: x, pairs: {values: ['y'], why: w}}", True), ("{kind: changes play, why: x, pairs: {values: ['y'], why: w}}", False),
    ("{kind: draws only, why: x, pairs: {values: [], why: w}}", False), ("{kind: draws only, why: x, pairs: {values: ['y']}}", False),
    ("{kind: draws only, why: x, pairs: {values: ['y'], why: ''}}", False), ("{kind: draws only, why: x, pairs: {values: [10], why: w}}", False),
    ("{kind: draws only, why: x, pairs: {values: ['y', 'y'], why: w}}", False), ("{kind: draws only, why: x, pairs: ['y']}", False),
    ("{kind: draws only, why: x, pairs: {values: y, why: w}}", False)])
def test_where_an_option_is_seen_and_what_stands_in_pairs_is_written_in_one_form(tmp_path, entry, good):
    path = tmp_path / "c.yaml"
    path.write_text(f"version: 1\noptions: {{g.a: {entry}}}")
    try:
        op.check_used(op.load_checks(path), {"r": {"marks": ["cd:1+1"]}}, path)
        assert good
    except op.SetupError:
        assert not good


def test_only_the_named_values_stand_in_pairs_and_each_value_still_runs_alone():
    """g.b is x (the default), y or z; with `pairs: [y]`, z is in no row of several, y is beside every value it can be beside, and z has its row alone."""
    needs, _ = op.usable(OPTIONS, ask)
    default = {k: d for k, _, d, _ in OPTIONS}
    checks = {"g.b": {"kind": "draws only", "pairs": {"values": ["y"], "why": "one table"}}}
    only, left = op.paired(checks, needs, default)
    assert only == {"g.b": ["y"]} and left == {"g.b=z beside the values of other options (it runs alone)": "one table"}
    rows, never = op.cover(OPTIONS, needs, ask, only=only)
    assert rows and all(row.get("g.b") != "z" for row in rows) and not any(("g.b", "z") in pair for pair in never)
    assert {"g.b": "z"} in [{**more, k: v} for (k, v), more in needs.items()]      # the single rows are not cut
    held = set()
    for row in [{}, *({**more, k: v} for (k, v), more in needs.items()), *rows]:
        full = {**default, **row}
        held |= {frozenset(p) for p in itertools.combinations([(k, v) for k, v in full.items() if k not in ask(full)], 2)}
    for other, values, *_ in (o for o in OPTIONS if o[0] not in ("g.b", "g.d")):
        assert all(frozenset({("g.b", "y"), (other, v)}) in held for v in values), other
    whole, _ = op.cover(OPTIONS, needs, ask)
    assert any(len(row) > 1 and row.get("g.b") == "z" for row in whole)      # without `pairs` z does stand in rows of several


def beside(named, needs=None, ask=ask, rows=(), values=("y",)):
    """The rows for g.b (y stands in pairs) of an entry that names `named` beside."""
    needs = needs if needs is not None else op.usable(OPTIONS, ask)[0]
    checks = {"g.b": {"kind": "draws only", "pairs": {"values": list(values), "why": "w", "beside": {o: "why" for o in named}}}}
    default = {k: d for k, _, d, _ in OPTIONS}
    only, left = op.paired(checks, needs, default)
    return op.beside_rows(checks, needs, default, only, list(rows), ask), left


def test_a_value_left_out_of_pairs_stands_beside_the_value_the_entry_names():
    """m7-pairsjoin20afix1: Resolution's 2x, 3x, 6x and 8x stood in no row with 60 FPS, whose copies of the picture memory grow with it. Here g.b=z is
    left out: beside g.c=on and beside g.e=10, which needs g.c, it gets its row, with what the two need; not where a row holds the two already."""
    needs = op.usable(OPTIONS, ask)[0]
    assert needs["g.e", "10"] == {"g.b": "y", "g.c": "on"}      # found with y; the program takes z too, and is asked
    rows, left = beside(["g.c=on", "g.e=10"], needs)
    assert rows == [{"g.b": "z", "g.c": "on"}, {"g.b": "z", "g.c": "on", "g.e": "10"}]
    assert left == {"g.b=z beside the values of other options (it runs alone, and beside g.c=on, and beside g.e=10)": "w"}
    assert beside(["g.c=on"], needs, rows=[{"g.b": "z", "g.c": "on", "g.a": "off"}])[0] == []
    assert beside(["g.c=on"], needs, rows=[{"g.b": "z"}, {"g.b": "y", "g.c": "on"}, {"g.c": "on"}])[0] == rows[:1]     # neither alone holds the two


@pytest.mark.parametrize("named,says", [("g.a=on", "does not take g.a=on g.b=z together: Not with z"), ("g.c=off", "besides the default"), ("g.c=no", "besides the default"),
                                        ("g.d=on", "besides the default"), ("g.x=on", "besides the default")])
def test_a_value_beside_which_there_is_nothing_to_run_stops(named, says):
    """Not together in the program, the default, no value, greyed altogether, no option."""
    with pytest.raises(op.SetupError, match=re.escape(says)):
        beside([named])


@pytest.mark.parametrize("text,good", [("{g.c=on: why}", True), ("{}", False), ("[g.c=on]", False), ("{g.c: why}", False), ("{g.c=on: ''}", False), ("{g.b=x: why}", False)])
def test_the_form_of_beside(tmp_path, text, good):
    path = tmp_path / "checks.yaml"
    path.write_text(f"version: 1\noptions:\n  g.b: {{kind: draws only, why: x, pairs: {{values: [y], why: w, beside: {text}}}}}\n")
    if good:
        assert op.load_checks(path)["g.b"]["pairs"]["beside"] == {"g.c=on": "why"}
    else:
        with pytest.raises(op.SetupError, match="beside: want"):
            op.load_checks(path)


def test_every_resolution_stands_beside_60_fps():
    """The real file, with the values written here by hand: 4x and display in the rows of several options, the other four in rows of their own."""
    checks, high = op.load_checks(), {"graphics.renderer": "high"}
    needs = {("graphics.resolution", "original"): {}, ("graphics.frame_rate", "30"): {}, ("graphics.frame_rate", "60"): high,
             **{("graphics.resolution", v): high for v in ("2x", "3x", "4x", "6x", "8x", "display")}}
    default = {"graphics.resolution": "original", "graphics.frame_rate": "30", "graphics.renderer": "original"}
    checks = {"graphics.resolution": checks["graphics.resolution"]}
    only, _ = op.paired(checks, needs, default)
    rows = op.beside_rows(checks, needs, default, only, [], lambda row: {})
    assert only == {"graphics.resolution": ["4x", "display"]}
    assert rows == [{**high, "graphics.resolution": v, "graphics.frame_rate": "60"} for v in ("2x", "3x", "6x", "8x")]


@pytest.mark.parametrize("values", [["x"], ["w"], ["y", "z"], ["on"]])
def test_values_for_pairs_that_say_nothing_stop(values):
    """The default, no value of the option, every value (nothing is left out), a value of another option."""
    needs, _ = op.usable(OPTIONS, ask)
    with pytest.raises(op.SetupError):
        op.paired({"g.b": {"kind": "draws only", "pairs": {"values": values, "why": "w"}}}, needs, {k: d for k, _, d, _ in OPTIONS})


@pytest.mark.parametrize("usable,values,says", [
    ([], ["y"], "nothing"), (["x"], ["y"], "nothing"), ([], ["w"], "nothing"),      # greyed altogether: with and without its default
    (["x", "y"], ["z"], "stop"), (["x", "z"], ["y", "z"], "stop"), (["y"], ["y"], "stop"), (["x", "y"], ["y"], "stop"), (["x", "y", "z"], ["y"], "rule")])
def test_pairs_of_an_option_the_program_greys_altogether_say_nothing_and_one_usable_value_brings_the_rule_back(usable, values, says):
    """m7-pairsdist20a: without the High resolution renderer every value of Resolution is greyed, and `make pc-options-test` stopped at its `pairs`
    (MJS 261225-173012-5c53c0, exit 2). Only that case is let through: a listed value that is greyed beside a usable one, and all usable values
    listed, still stop."""
    needs = {("g.a", "off"): {}, ("g.a", "on"): {}, **{("g.b", v): {} for v in usable}}
    call = lambda: op.paired({"g.b": {"kind": "draws only", "pairs": {"values": values, "why": "w"}}}, needs, {"g.a": "off", "g.b": "x"})  # noqa: E731
    if says == "stop":
        with pytest.raises(op.SetupError):
            call()
    else:
        assert call() == (({}, {}) if says == "nothing" else ({"g.b": ["y"]}, {"g.b=z beside the values of other options (it runs alone)": "w"}))


@pytest.mark.parametrize("hidden,ends", [("{'on': {g.b=on: why}}", 0), ("{'on': {g.b=off: why}}", 2), ("{'off': {g.b=on: why}}", 2), ("{'on': {g.b=x: why}}", 2),
                                         ("{'on': {g.c=on: why}}", 2), ("{'on': {g.a=on: why}}", 2), ("{'on': {g.b=on: ''}}", 2), ("{'on': {}}", 2), ("{}", 2),
                                         ("{'on': {g.b: why}}", 2), ("{on: {g.b=on: why}}", 2)])
def test_what_is_hidden_is_named_as_not_covered(tmp_path, monkeypatch, capsys, hidden, ends):
    monkeypatch.setattr(op, "load_checks", lambda path, load=op.load_checks: load(patched(path)))

    def patched(path):
        path.write_text(path.read_text().replace("g.a: {kind: draws only, why: x}", f"g.a: {{kind: draws only, why: x, hidden: {hidden}}}"))
        return path
    code, said = command(tmp_path, monkeypatch, capsys, "", ["--list"], kinds=("draws only", "draws only"))
    assert code == ends, said
    assert ends or "not covered: what g.a=on draws beside g.b=on: why" in said.out


@pytest.mark.parametrize("other,ends", [("g.b=on", 0), ("g.b=off", 2), ("g.b=x", 2), ("g.c=on", 2)])
def test_what_may_differ_once_is_named_as_not_covered(tmp_path, monkeypatch, capsys, other, ends):
    monkeypatch.setattr(op, "load_checks", lambda path, load=op.load_checks: load(patched(path)))

    def patched(path):
        path.write_text(path.read_text().replace("g.a: {kind: draws only, why: x}", f"g.a: {{kind: changes play, why: x, once: {{{other}: {{fields: [ram], why: w}}}}}}"))
        return path
    code, said = command(tmp_path, monkeypatch, capsys, "", ["--list"], kinds=("draws only", "draws only"))
    assert code == ends, said
    assert ends or "not covered: ram on one pass of g.a beside g.b=on: w" in said.out


@pytest.mark.parametrize("value,ends", [("'on'", 0), ("'off'", 2), ("maybe", 2)])
def test_a_value_that_is_the_same_here_is_named_as_not_covered(tmp_path, monkeypatch, capsys, value, ends):
    (tmp_path / "build/pc").mkdir(parents=True)
    for name in ("build/pc/pc_game", "disc"):
        (tmp_path / name).write_text("")
    (tmp_path / "checks.yaml").write_text(f"version: 1\noptions: {{g.a: {{kind: draws only, why: x, same: {{{value}: no controller}}}}}}\n")
    monkeypatch.setattr(op, "ROOT", tmp_path)
    table(tmp_path, monkeypatch, ["g.a"])
    monkeypatch.setattr(op, "link", lambda build, out, mutant: stand_in(tmp_path, ""))
    assert op.main(["--list", "--disc", str(tmp_path / "disc"), "--checks", str(tmp_path / "checks.yaml")]) == ends
    assert ends or "not covered: g.a=on where it is not as the default: no controller" in capsys.readouterr().out


def test_the_sound_allowed_is_of_the_options_of_the_row():
    """Another option's dropped sound is no allowance."""
    runs = Runs(none=made(), draw=made(pictures="p1"), time=made(vblank=5), draw_time=made(vblank=5, pictures="p1", dropped=2), play=made(dropped=9))
    found = op.judge(runs, CHECKS, WAITS, {"g.draw": "on", "g.time": "on"}, ["r"], [{"g.draw": "on"}, {"g.time": "on"}, {"g.play": "on"}], free)
    assert [f for _, f in found] == ["2 sound frames dropped, 0 at most with fewer options"]


def test_what_is_taken_out_of_a_row():
    row = {"g.a": "on", "g.b": "y", "g.c": "on", "g.e": "10"}       # e needs c, c needs b
    assert op.without(row, {"g.a"}, ask) == {"g.b": "y", "g.c": "on", "g.e": "10"}
    assert op.without(row, {"g.b"}, ask) == row and op.without(row, {"g.b", "g.c", "g.e"}, ask) == {"g.a": "on"}
    assert op.drop(row, "g.c", ask) == {"g.a": "on", "g.b": "y"} and op.drop(row, "g.b", ask) == {"g.a": "on"}
    checks = {**{k: {"kind": "changes play"} for k in row}, "g.b": {"kind": "draws only"}}
    runs = type("R", (), {"routes": ROUTES, "get": lambda self, row, name: made(ram=str(len(row)))})()
    assert ("all", "GAP: g.b cannot be taken out, another option needs it, so it is not compared") in op.judge(runs, checks, WAITS, row, ["r"], [], ask)


def test_where_the_settings_file_keeps_an_option():
    source = '''rows = {
    [PC_OPT_A] = {.key = "g.a", TOGGLE},
    [PC_OPT_B] = {.key = "g.b",
        TOGGLE, .setting = "[x] y", .built = 1},
    [PC_OPT_C] = {.key = "g.c", TOGGLE, .game_byte = 4},
};
'''
    assert op.not_in_options(source, ["g.a", "g.b", "g.c"]) == {"g.b", "g.c"}
    assert op.not_in_options(source, ["g.b", "g.a", "g.c"]) == {"g.b", "g.c"}        # the order of --list-options is the ids', the file's may be another
    for keys in (["g.a", "g.b"], ["g.a", "g.b", "g.d"], ["g.a", "g.b", "g.c", "g.c"], ["g.a", "g.b", "g.b"], []):
        with pytest.raises(op.SetupError):
            op.not_in_options(source, keys)
    with pytest.raises(op.SetupError):       # a key in two rows
        op.not_in_options(source.replace('"g.c"', '"g.a"'), ["g.a", "g.a", "g.b"])


def test_an_option_kept_elsewhere_is_set_by_the_command(tmp_path):
    runner = one_run(tmp_path, "")
    runner.by_command = {"g.a"}
    assert runner.get({"g.a": "on"}, "r")["found"] == []
    settings = (next(tmp_path.glob("work/run0/home/.config/mml-pc/config-2.0.ini"))).read_text()
    assert "g.a" not in settings and "--option g.a=on" in (tmp_path / "asked").read_text()


def test_what_is_heard_before_a_mark(tmp_path):
    path = tmp_path / "x.wav"
    with wave.open(str(path), "wb") as w:
        w.setparams((2, 2, 100, 0, "NONE", ""))
        w.writeframes(array("h", [0, 0] * 200 + [0, -900] * 100 + [0, 0] * 300).tobytes())     # heard in the third second of six
    passes = [{"cd": "1", "since": str(s), "vblank": str(100 + 10 * s)} for s in range(1, 7)]       # ten vblanks a second, the sound ends with the last
    assert op.heard(path, 10, passes, ["cd:1+1", "cd:1+2", "cd:1+3", "cd:1+4", "cd:9+9"]) == {"cd:1+1": False, "cd:1+2": False, "cd:1+3": True, "cd:1+4": False}
    with wave.open(str(path), "wb") as w:
        w.setparams((1, 2, 100, 0, "NONE", ""))
    with pytest.raises(ValueError):
        op.heard(path, 10, passes, ["cd:1+1"])


def test_the_games_clock_is_no_difference():
    a, b = bytes(16), bytes(12) + b"\1\1\1\1"
    runs = [{"end": {"parts": {"m": {n: x for n in ("game", "player")}}}} for x in (a, b)]
    assert op.parts_off(*runs, "m", "game", {}) == [] and len(op.parts_off(*runs, "m", "player", {})) == 4


def with_bytes(hashed, data, vblank=9):
    run = made(vblank=vblank, player=hashed)
    run["end"]["parts"] = {"cd:1+1": {"player": data}} if data is not None else {}
    return run


@pytest.mark.parametrize("data,left,says", [
    (b"\1\2\3", {}, "mark cd:1+1: 1 differ: player+0x1 05 -> 02"), (b"\1\2\3", {"player+0x1..0x1": "w"}, None),
    (b"\1\2\4", {"player+0x1..0x1": "w"}, "player+0x2 03 -> 04"), (b"\1\2\3", {"game+0x1..0x1": "w"}, "player+0x1"),
    (None, {"player+0x1..0x1": "w"}, "player a -> b"), (b"\1\2", {"player+0x1..0x1": "w"}, "player a -> b")])
def test_the_bytes_that_differ_are_named_and_only_the_listed_ones_left_out(data, left, says):
    """No bytes of a run, or another number of them: the whole record counts as different."""
    found = op.at_marks(with_bytes("b", data), with_bytes("a", b"\1\5\3"), ROUTES["r"], {**WAITS, **left})
    assert says in found[0] if says else found == []


@pytest.mark.parametrize("row", [[], ["draw"], ["time"]])
def test_a_route_that_is_not_where_it_says_is_found(monkeypatch, row):
    """The defaults too: a route that no longer comes to its door would compare nothing."""
    monkeypatch.setitem(ROUTES["r"], "marks", ["cd:1+1 area=2"])
    there = {"none": made(area="2"), "draw": made(area="2", pictures="p1"), "time": made(area="2", vblank=5)}
    assert judged(row, **there) == []
    assert any("area=1, but the route is there for area=2" in f for f in judged(row, **{k: {**r, "passes": [{**r["passes"][0], "area": "1"}]} for k, r in there.items()}))
    monkeypatch.setitem(ROUTES["r"], "marks", ["cd:5+5"])
    assert any("GAP: the mark cd:5+5 was not reached" in f for f in judged(row))


def test_the_saves_on_the_card_are_counted(tmp_path, monkeypatch):
    """Not where an option is used that may write one more: its test counts them."""
    monkeypatch.setitem(ROUTES["r"], "card_files", 2)
    assert judged([], none={**made(), "files": 2}) == []
    assert judged([], none={**made(), "files": 3}) == ["3 saves on the card, not 2"] and judged([]) == ["None saves on the card, not 2"]
    assert not any("saves" in f for f in judged(["play"], none=made(), play={**made(hp="2"), "files": 3}))


def test_a_run_that_breaks_is_a_gap(tmp_path):
    card = tmp_path / "card"
    card.write_bytes(bytes(128 * 1024))
    runner = op.Runner("no-such-program", "disc", tmp_path / "missing", {"r": {"press": "p", "marks": []}}, tmp_path, 1)
    assert runner.get({}, "r")["found"][0].startswith("GAP: the run stopped")


# --- one run and the card, with a stand-in for the program ------------------------------------------------------------------------------------------

STAND_IN = """#!{python}
import os, pathlib, random, sys, time, wave
mode, a, keys = {mode!r}, sys.argv, {keys!r}
if "--list-options" in a:
    for k in keys if mode != "no off" else keys[1:]:        # the recorder's lines, before the program's own
        print("optionpairs: off " + k + " off")
    for k in keys:
        print(chr(9).join([k, "off|on", "on" if mode == "player" and k in keys[-2:] else "off", "Game", "L", "now", "-"]))
    sys.exit(0)
if "no-disc.chd" in a:      # what can be used?
    print("no-disc.chd", file=sys.stderr)
    sys.exit(2)
home = pathlib.Path(os.environ["HOME"])
if "--save-card" in a:      # making the card
    for n in (1, 2):
        print("pc_game: saved X on card 1 at pass=1: result " + ("-1" if mode == "save" and n == 2 else "0"))
    if mode == "sanitizer":
        print("x.c:1:2: runtime error: shift", file=sys.stderr)
    if mode != "no card":
        pathlib.Path("build/pc/cards", a[a.index("--save-card") + 1]).write_bytes((bytes(128) + bytes([0x51]) + bytes(127) + bytes([0 if mode == "one save" else 0x51])).ljust(0x20000, bytes(1)))
    sys.exit(mode == "exit")
pathlib.Path({asked!r}).write_text(" ".join(a))
if mode.startswith("nth "):     # "nth N KIND": only the Nth run has this wrong
    number = 0
    while True:
        try:
            os.close(os.open(pathlib.Path({asked!r}).parent / ("nth%d" % number), os.O_CREAT | os.O_EXCL))
            break
        except FileExistsError:
            number += 1
    mode = mode.split(" ", 2)[2] if number == int(mode.split()[1]) else ""
if mode == "killed":
    os.kill(os.getpid(), 9)
if mode == "slow":
    time.sleep(60)
data, config = home / ".local/share/mml-pc", home / ".config/mml-pc"
settings = (config / "config-2.0.ini").read_text()
vals = dict((k, "off") for k in keys)        # every option as the settings file has it, or the command
for k, v in (s.split("=", 1) for s in settings.splitlines() + a if "=" in s):
    if k in vals:
        vals[k] = v
if mode == "stays on":      # a program whose default stays in force though the settings file says off
    vals[keys[-1]] = "on"
row = [k for k in keys if vals[k] == "on"]
on = "g.a" in row
used = "on" if on and mode not in ("option", "late") else "off"
FOCUS = {{"focus": 3, "focus before": 0, "focus after": 5}}
high, res = vals.get("graphics.renderer") == "high", vals.get("graphics.resolution", "original")
direct = 0 if not high else 3 if res == "display" else int(res[0]) if res[0].isdigit() else 1      # the window of the test: 666x500 for the picture
direct = min(direct, 3) if mode == "shown low" else 0 if mode == "shown memory" else 2 if mode == "shown high" else direct
larger = 2 if (high and vals.get("graphics.smooth_edges") == "on" and mode != "not smooth") or mode == "smooth unasked" else 1
game = 0 if mode == "no game" else 1 if high or direct else 0       # what the frame loop calls a picture of the game: one the renderer drew
shown = "S 0 0 %d 320 240 666 500 0" % larger + chr(10) if mode in ("start-up", "no game") else ""    # the start-up text, from memory
shown += "" if mode == "no shown" else "S 1 %d %d %d %d 666 500 %d" % (direct, larger, 320 * max(direct, 1), 240 * max(direct, 1), game) + chr(10)
if mode == "shown later":       # the first picture as the row says, a later one not
    shown += "S 2 0 1 320 240 666 500 1" + chr(10)
if mode == "menu low":          # a picture a menu showed in between, straight from the renderer at another scale: not called the game's
    shown += "S 2 2 1 640 480 666 500 0" + chr(10)
seen = 0 if mode == "blind" else 1
ram = "%016x" % (random.getrandbits(60) if mode == "unsteady" else 2 if on and mode == "touches" else 1)
line = {line!r}.replace("00000000000000a1", ram).replace("vblank=9", "vblank=" + str(9 + 2 * ("g.b" in row) + 4 * ("g.c" in row)))
if mode == "no field":
    line = line.replace(" flags=00000000000000a3", "")
record = "O g.a " + ("on " if on else "off ") + used + chr(10)
record += "".join("O " + k + " " + vals[k] + " " + vals[k] + chr(10) for k in keys[1:]) + line + chr(10) + "B player " + "00" * 0x5F4 + chr(10) + "B game " + "00" * 0x210 + chr(10)
record += shown + "Q g.a " + ("on " if on else "off ") + ("on" if on and mode not in ("option", "ends off") else "off") + chr(10)
record += "".join("Q " + k + " " + vals[k] + " " + ("off" if mode == "other ends off" else vals[k]) + chr(10) for k in keys[1:])
record += "H " + (("f" if on else "e") * 16 + " %d " + "1" * 16 + " %d") % ((seen, 0) if max(direct, 1) < 3 else (0, seen)) + chr(10)
record += "" if mode == "cut" else "E 1 2 " + ("0" if mode == "blind" else "1") + " " + ("f" if on else "e") * 16 + (" 5" if mode == "named" else " 0") + chr(10)
if mode != "no record":
    pathlib.Path(os.environ["OPTIONPAIRS_LOG"]).write_text(record)
if mode != "no sound file":
    with wave.open(a[a.index("--audio-wav") + 1], "wb") as w:
        w.setparams((2, 2, 44100, 0, "NONE", ""))
        w.writeframes(bytes(400))
if mode != "no card":
    (data / "card1-2.0.mcd").write_bytes(bytes(9) if mode == "short card" else (bytes(128) + bytes([0x51 if mode != "saves" else 0])).ljust(0x20000, bytes(1)))
if mode == "old card":
    (data / "card1.mcd").write_bytes(b"x")
if mode == "old settings":
    (config / "config.ini").unlink()
if mode == "settings":
    (config / "config-2.0.ini").write_text("[options]" + chr(10) + "g.a=off" + chr(10))
if mode == "settings broken":
    (config / "config-2.0.ini").write_text("g.a")
if mode in ("sanitizer", "late sanitizer"):
    print("x.c:1:2: runtime error: shift")
if mode == "press 2 only":
    print("pc_game: press 2 cd:0+2 START down at pass=2")
elif mode != "press":
    print("pc_game: press 1 cd:0+1 START down at pass=1")
if mode not in ("no hand", "no hands", "hand 2 only"):
    print("optionpairs: hand 1 key O at pass=1" + chr(10) + "optionpairs: hand 2 tap K at pass=1")
if mode == "astray":
    print("optionpairs: hand 2 never got there")
if mode == "hand 2 only":
    print("optionpairs: hand 2 tap K at pass=1")
if mode == "no hand":
    print("optionpairs: hand 1 key O at pass=1")
if mode != "no sound":
    print("pc_game: audio: 100 frames over 9 ticks from tick 1 (2 vblanks); device 0 frames, " + ("3" if mode == "dropped" else "0") + " dropped, 5 skipped; x cd_dropped 4")
if mode != "no count":       # as many as a run at 60 shows, or none
    sixty = high and vals.get("graphics.frame_rate") == "60" and mode != "none between" or mode == "between unasked"
    print("optionpairs: " + ("7" if sixty else "0") + " pictures in between" + (chr(10) + "optionpairs: 0 pictures in between" if mode == "two counts" else ""))
if mode != "no watch":
    print("optionpairs: the focus is watched")
if mode != "no strays":
    print("optionpairs: " + ("2" if mode == "strays" else "0") + " events of a mouse or keyboard that no hand of the route moved left out" + (chr(10) + "optionpairs: 1 events of a mouse or keyboard that no hand of the route moved left out" if mode == "strays twice" else ""))
if mode in FOCUS:
    print("optionpairs: focus lost at pass=" + str(FOCUS[mode]))
if mode == "no sixty":
    print("pc_game: 60 FPS cannot start; the game goes on at 30")
if mode == "fell back":
    print("pc_game: Vulkan cannot start: no device; using the original renderer")
if mode == "stopped":
    print("pc_game: Vulkan stopped: device lost; using the original renderer")
if mode == "window again":
    print("pc_game: Vulkan: device lost; started again on llvmpipe")
if mode.startswith("not fit"):
    print("pc_game: scale 8 does not fit this graphics device; using scale 3" + (" after the display's change" if mode.endswith("later") else ""))
if mode == "window original":
    print("pc_game: the window shows the picture at the original size: it is not shown through Vulkan")
if mode == "no smooth":
    print("pc_game: no Smooth edges: this graphics device has no memory for the larger picture")
if mode == "standard":
    print("pc_game: Vulkan cannot start: no surface; using the standard renderer")
if mode.startswith("card"):   # a run with every line tools/pc/gpu_run.py reads: the device that draws, the one that shows, the end
    card = "Another Card" if mode == "card other" else os.environ.get("MML_CARD", "no card")
    print("pc_game: renderer=vulkan (" + card + ")")
    if mode == "card slow":
        __import__("time").sleep(1.5)
    if mode != "card no window":
        print("pc_game: video=" + os.environ["SDL_VIDEO_DRIVER"] + " renderer=vulkan (" + ("llvmpipe (LLVM 20)" if mode == "card cpu window" else card) + ")")
    print("gpu_select: renderer=vulkan (" + card + ") frames=5 commands=9 fallbacks=" + ("1" if mode == "card fallback" else "0"))
    pathlib.Path({asked!r}).with_name("screen").write_text(" ".join(os.environ.get(k, "-") for k in ("SDL_VIDEO_DRIVER", "DISPLAY", "__GL_SHADER_DISK_CACHE")))
elif ("graphics.renderer=high" in settings and mode != "not vulkan") or mode == "vulkan unasked":
    print("pc_game: renderer=vulkan (llvmpipe)")
if mode == "exit loud":     # a library ends the program in its exit handlers: its line stands before the program's last ones
    print("X Error of failed request:  BadWindow (invalid Window parameter)")
if mode != "early":
    print("pc_game: frames 5 reached")
sys.exit(3 if mode in ("exit", "exit row", "exit loud") or mode == "only " + " ".join(row) else 0)
"""


def stand_in(folder, mode, keys=("g.a",)):
    program = folder / "program"
    program.write_text(STAND_IN.format(python=sys.executable, mode=mode, keys=list(keys), line=LINE, asked=str(folder / "asked")))
    program.chmod(0o755)
    return program


def one_run(tmp_path, mode, routes=("r",)):
    (tmp_path / "p.press").write_text("cd:0+1 START\n")
    (tmp_path / "card").write_bytes(bytes(512))
    table = {}
    for n in routes:
        table[n] = {"press": tmp_path / "p.press", "presses": 1, "hand_count": 2, "frames": 5, "marks": ["cd:0+0"], "card_files": 1, "after": routes[0] if table else None}
    (tmp_path / "work").mkdir()
    runner = op.Runner(stand_in(tmp_path, mode), "disc", tmp_path / "card", table, tmp_path / "work", 1, keys=["g.a"])
    if mode == "slow":
        runner.timeout = 1
    return runner


@pytest.mark.parametrize("mode,says", [
    ("", None), ("exit", "exit status 3: ['pc_game: frames 5 reached']; every line of the log is the program's own"),
    ("exit loud", "exit status 3: ['pc_game: frames 5 reached']; 1 lines of the log are not the program's own, the first: ['X Error of failed request:  BadWindow (invalid Window parameter)']"),
    ("slow", "did not end in time"), ("early", "last pass was not reached"), ("sanitizer", "sanitizer: runtime error"),
    ("press", "1 of 1 presses never went down"), ("no hand", "1 of 2 hands never came to their moment"), ("no hands", "2 of 2 hands never"), ("astray", "hand 2: the player never faced"), ("old card", "files of 1.0 changed"), ("old settings", "files of 1.0 changed"),
    ("settings", "not as it was written"), ("settings broken", "cannot be read back"), ("no sound", "GAP: no summary of the sound"),
    ("no record", "GAP: the record"), ("cut", "GAP: the record"), ("blind", "GAP: no picture"), ("option", "but the game has ('on', 'off')"),
    ("ends off", "g.a=on in the settings file, but at the end the game has ('on', 'off')"),
    ("no shown", "GAP: the record: pictures were seen, and no line says how one came to the window"),
    ("shown high", "shown at 2x, drawn 1 times larger (picture 1, after pass 1: 640x480 into 666x500 of the window), not from memory at the original size, drawn 1 times larger, as graphics.renderer=None"),
    ("smooth unasked", "shown from memory at the original size, drawn 2 times larger"),

    ("no sound file", "GAP: a result is missing"), ("no card", "GAP: a result is missing"), ("no field", "GAP: the record: a pass line after pass 0: missing: flags"),
    ("short card", "GAP: a result is missing: card1-2.0.mcd is not a memory card"),
    ("fell back", "the renderer gave up: pc_game: Vulkan cannot start: no device; using the original renderer"),
    ("stopped", "the renderer gave up: pc_game: Vulkan stopped: device lost; using the original renderer"),
    ("window again", "the renderer gave up: pc_game: Vulkan: device lost; started again on llvmpipe"),
    ("standard", "the renderer gave up: pc_game: Vulkan cannot start: no surface; using the standard renderer"),
    ("no count", "GAP: no count of the pictures in between two passes"), ("two counts", "GAP: no count of the pictures in between two passes"),
    ("between unasked", "7 pictures in between two passes came to the window, and the row does not ask for 60 FPS"),
    ("no sixty", "the renderer gave up: pc_game: 60 FPS cannot start; the game goes on at 30"),
    ("vulkan unasked", "the High resolution renderer ran, and the row does not ask for it"),
    # m7-fin20c1a: a game that loses the focus lets go of its keys; before the first pass and at the last one nothing of the route is left to spoil
    ("focus", "GAP: the window lost the focus at pass 3"), ("focus before", None), ("focus after", None),
    ("no watch", "GAP: nothing says that the focus of the window was watched"),
    ("strays", None), ("no strays", "GAP: nothing says that the events of a mouse"), ("strays twice", "GAP: nothing says that the events of a mouse")])
def test_one_thing_wrong_with_a_run(tmp_path, mode, says):
    found = one_run(tmp_path, mode).get({"g.a": "on"}, "r")["found"]
    assert any(says in f for f in found) if says else found == [], found


@pytest.mark.parametrize("mode,cut,says", [
    ("", True, None), ("press", True, None), ("no hand", True, None), ("no hands", True, None),
    ("press 2 only", True, "presses never went down, first: 1"), ("hand 2 only", True, "hands never came to their moment"),
    ("", False, "1 of 2 presses never went down, first: 2"), ("press 2 only", False, "1 of 2 presses never went down, first: 1")])
def test_a_route_cut_short_may_miss_only_its_last_presses(tmp_path, mode, cut, says):
    """--until ends a route before its last presses and hands: only those may be missing, never one before a press or hand that came (m7-fin20c1a)."""
    runner = one_run(tmp_path, mode)
    runner.routes["r"].update(presses=2, cut=cut)
    found = runner.get({"g.a": "on"}, "r")["found"]
    assert any(says in f for f in found) if says else found == [], found


def test_the_count_of_sprites_put_back_is_read_and_is_no_finding(tmp_path):
    """m7-pairsdist20a: the recorder judges a message's sprites as the game wrote them where the names of keys rewrote them, in every row (a keyboard
    names keys with every scheme), and counts the words: the count is read from the end line and is not a finding."""
    run = one_run(tmp_path, "named").get({"g.a": "on"}, "r")
    assert run["found"] == [] and run["end"]["named"] == 5
    (tmp_path / "d").mkdir()
    assert one_run(tmp_path / "d", "").get({"g.a": "on"}, "r")["end"]["named"] == 0


def test_the_recorder_wraps_the_hook_of_the_names_and_no_entry_speaks_of_them():
    assert "pc_hook_key_name" in op.WRAPS       # without the wrap the recorder would judge the sprites as the names left them
    assert not [k for k, e in op.load_checks().items() if "names" in e]


def test_dropped_sound_is_both_counts(tmp_path):
    assert one_run(tmp_path, "dropped").get({"g.a": "on"}, "r")["dropped"] == 7


def test_a_route_starts_with_its_own_card_and_the_others_with_the_common_one(tmp_path, monkeypatch):
    cards = {n: tmp_path / n for n in ("common", "own")}
    for n, path in cards.items():
        path.write_text(n)
    routes = {"r": {}, "s": {}, "t": {"after": "s"}}
    (tmp_path / "work").mkdir()
    runner = op.Runner("program", "disc", cards["common"], routes, tmp_path / "work", 1, cards={"s": cards["own"]})
    held = {}

    def route_run(self, row, name, folder, settings, data, less=None, screen=None):
        held[name] = (data / "card1.mcd").read_text()
        return {"found": [], "passes": []}
    monkeypatch.setattr(op.Runner, "route_run", route_run)
    for name in routes:
        runner.get({}, name)
    assert held == {"r": "common", "s": "own", "t": "own"}      # t goes on in the home of s


def test_a_later_route_does_not_run_after_a_failure(tmp_path):
    runner = one_run(tmp_path, "exit", ("r", "s"))
    assert runner.get({"g.a": "on"}, "s")["found"] == ["GAP: not run, r before it failed"]


def test_a_run_is_used_again_only_for_the_same_row_route_and_turn(tmp_path):
    runner = one_run(tmp_path, "", ("r", "s"))
    runner.group["s"] = "s"
    first = runner.start({"g.a": "on"}, "r")
    assert runner.start({"g.a": "on"}, "r") is first
    others = [runner.start({"g.a": "off"}, "r"), runner.start({"g.a": "on", "g.b": "x"}, "r"), runner.start({"g.a": "on"}, "s"),
              runner.start({"g.a": "on"}, "r", again=True), runner.start({"g.a": "on"}, "r", again=2), runner.start({"g.a": "on"}, "r", again=3),
              runner.start({"g.a": "on"}, "r", less="START")]
    assert len({id(r) for r in [first, *others]}) == 8
    runner.pool.shutdown()


def test_an_answer_is_used_again_only_for_the_same_program_and_row(tmp_path):
    asked, programs = [], []
    for n in "ab":
        (tmp_path / n).mkdir()
        program = tmp_path / n / "program"
        program.write_text(f"#!/bin/sh\necho x >> {tmp_path / n / 'asked'}\necho no-disc.chd >&2\nexit 2\n")
        program.chmod(0o755)
        programs.append(program)
    for program, row in [(programs[0], {"g.a": "on"}), (programs[0], {"g.a": "on"}), (programs[0], {"g.a": "off"}), (programs[1], {"g.a": "on"})]:
        assert op.refusals(program, row) == {}
        asked.append(sum(len((tmp_path / n / "asked").read_text().split()) for n in "ab" if (tmp_path / n / "asked").exists()))
    assert asked == [1, 1, 2, 3]


@pytest.mark.parametrize("mode,good", [("", True), ("exit", False), ("save", False), ("one save", False), ("no card", False), ("sanitizer", False)])
def test_the_card_is_made_or_the_test_stops(tmp_path, monkeypatch, mode, good):
    (tmp_path / "build/pc/cards").mkdir(parents=True)
    monkeypatch.setattr(op, "ROOT", tmp_path)
    program = stand_in(tmp_path, mode)
    recipe = {"press": "p.press", "saves": "", "files": 2}
    if good:
        assert op.card_files(op.make_card(program, recipe, "disc", tmp_path)) == 2
    else:
        with pytest.raises((op.SetupError, OSError)):
            op.make_card(program, recipe, "disc", tmp_path)


@pytest.mark.parametrize("key,row,exit_status,ends,says", [
    ("g.a", "g.a", 0, 0, ""), ("g.b", "g.b", 0, 2, "option_checks.yaml: no entry for g.b, whose row in option_table.c is built: add `g.b: {kind:"),
    ("g.b", "g.a", 0, 2, "no entry for ['g.b'], or one for no option: ['g.a']"), ("g.a", "g.a", 1, 2, "--list-options: exit 1"), ("", "g.a", 0, 2, "printed no option")])
def test_the_command_stops_when_the_program_or_an_entry_is_not_known(tmp_path, monkeypatch, capsys, key, row, exit_status, ends, says):
    """g.b has no entry in the checks file: the table's source says so before any program is linked (the line names what to write), and the program's own
    list says so when the source did not; an empty list, or one of a program that failed, is no list."""
    (tmp_path / "build/pc").mkdir(parents=True)
    for name in ("build/pc/pc_game", "disc"):
        (tmp_path / name).write_text("")
    program = tmp_path / "program"
    program.write_text(f"#!/bin/sh\n[ \"$1\" = --list-options ] || {{ echo no-disc.chd >&2; exit 2; }}\n"
                       f"[ -z '{key}' ] || printf 'optionpairs: off {key} off\\n{key}\\toff|on\\toff\\tGame\\tL\\tnow\\t-\\n'\nexit {exit_status}\n")
    program.chmod(0o755)
    (tmp_path / "checks.yaml").write_text("version: 1\noptions: {g.a: {kind: draws only, why: x}}\n")
    monkeypatch.setattr(op, "ROOT", tmp_path)
    linked = []
    monkeypatch.setattr(op, "link", lambda build, out, mutant: linked.append(1) or program)
    table(tmp_path, monkeypatch, sorted({"g.a", row}))
    assert op.main(["--list", "--disc", str(tmp_path / "disc"), "--checks", str(tmp_path / "checks.yaml")]) == ends
    said = capsys.readouterr()
    assert says in said.err and (not ends or said.err.count("\n") == 1), said
    assert linked == ([] if (key, row) == ("g.b", "g.b") else [1])     # the rule of the source fails first, before anything is built
    assert op.main(["--rules", "--checks", str(tmp_path / "checks.yaml")]) == (2 if (key, row) == ("g.b", "g.b") else 0)      # the rules alone: the source, no program
    said = capsys.readouterr()
    assert (says in said.err and said.err.count("\n") == 1 and not said.out if (key, row) == ("g.b", "g.b") else
            said.out == f"optionpairs: rules: {len({'g.a', row})} built rows of option_table.c that hold a value, each with its entry; 1 entries, none for anything else\n"), said
    assert len(linked) <= 1


CANNOT = "pc_game: Vulkan cannot start: this program was built without the Vulkan renderer; using the original renderer"
GREY = "pc_game: --option graphics.renderer has no effect: there is no Vulkan"


@pytest.mark.parametrize("values,says,why", [
    ("original|high", "pc_game: renderer=vulkan (A Card)", None),
    ("original|high", CANNOT + "\n" + GREY, "Vulkan cannot start: this program was built without"),
    ("original|high", CANNOT, "Vulkan cannot start: this program was built without"),       # the renderer is not even greyed
    ("original|high", GREY, "its rows cannot run: there is no Vulkan"),                     # greyed, and no word of a start
    ("original|other", "", "the program has no value graphics.renderer=high")])
def test_high_resolution_that_was_asked_for_and_cannot_run_stops_the_command(tmp_path, monkeypatch, capsys, values, says, why):
    """The review's fault (m7-cardplays20a, finding 1): with VK=1 and no driver the rows of High resolution were printed as not covered, and
    the command ended green. With --high (make's VK=1) it ends red and says why; without it such a program has its other rows, as ever."""
    (tmp_path / "build/pc").mkdir(parents=True)
    for name in ("build/pc/pc_game", "disc"):
        (tmp_path / name).write_text("")
    program = tmp_path / "program"
    program.write_text(f"""#!/bin/sh
if [ "$1" = --list-options ]; then
    printf 'optionpairs: off graphics.renderer original\\ngraphics.renderer\\t{values}\\toriginal\\tGraphics\\tRenderer\\tnow\\t-\\n'
    exit 0
fi
case "$*" in *graphics.renderer=high*) cat >&2 <<'END'
{says}
END
esac
echo no-disc.chd >&2
exit 2
""")
    program.chmod(0o755)
    (tmp_path / "checks.yaml").write_text("version: 1\noptions: {graphics.renderer: {kind: draws only, why: x}}\n")
    monkeypatch.setattr(op, "ROOT", tmp_path)
    monkeypatch.setattr(op, "link", lambda build, out, mutant: program)
    monkeypatch.delenv(gpu_run.CARD, raising=False)
    table(tmp_path, monkeypatch, ["graphics.renderer"])
    args = ["--list", "--disc", str(tmp_path / "disc"), "--checks", str(tmp_path / "checks.yaml")]
    code, said = op.main([*args, "--high"]), capsys.readouterr()
    assert code == (2 if why else 0) and ("optionpairs: setup error: High resolution was asked for (--high)" in said.err and why in said.err if why else not said.err), said
    assert ("graphics.renderer=high" in said.out) == (not why), said
    code, said = op.main(args), capsys.readouterr()
    assert code == 0 and ("not covered: graphics.renderer=high: there is no Vulkan" in said.out) == (GREY in says), said
    # the answers the plain run kept are not taken for the one that asked for High resolution
    code, said = op.main([*args, "--high"]), capsys.readouterr()
    assert code == (2 if why else 0) and (why or "") in said.err, said


LOAD_ROUTES = op.load_routes        # the tool's own, kept here: a test may call `command` twice, and the second call must not wrap the first one's stand-in


def command(tmp_path, monkeypatch, capsys, mode, more, mark="pass=1", files=1, kinds=("draws only",)):
    """(exit status, what it said) of the command with the stand-in."""
    (tmp_path / "build/pc").mkdir(parents=True)
    (tmp_path / "build/pc-san").mkdir()
    for name in ("build/pc/pc_game", "build/pc-san/pc_game", "disc"):
        (tmp_path / name).write_text("")
    (tmp_path / "p.press").write_text("cd:1+1 START\n")
    (tmp_path / "p.hands").write_text("# x\ncd:1+1 key O 9\n+4 tap K,4/12 40\n")
    (tmp_path / "r.yaml").write_text("version: 1\ncard: {press: p.press, saves: '', files: 2}\nwaits: {pass: x, vblank: x}\n"
                                     f"routes: {{r: {{press: p.press, hands: p.hands, frames: 5, marks: ['cd:0+0 {mark}'], card_files: {files}}}}}")
    keys = [f"g.{k}" for k in "abc"[:len(kinds)]]
    (tmp_path / "checks.yaml").write_text("version: 1\noptions:\n" + "".join(f"  {k}: {{kind: {kind}, why: x}}\n" for k, kind in zip(keys, kinds)))
    monkeypatch.setattr(op, "load_routes", lambda: LOAD_ROUTES(tmp_path / "r.yaml", tmp_path))
    monkeypatch.setattr(op, "ROOT", tmp_path)
    table(tmp_path, monkeypatch, keys)
    program = stand_in(tmp_path, mode, keys)
    monkeypatch.setattr(op, "link", lambda build, out, mutant: program)
    args = ["--disc", str(tmp_path / "disc"), "--checks", str(tmp_path / "checks.yaml"), "--jobs", "2", *more]
    return op.main(args), capsys.readouterr()


@pytest.mark.parametrize("mode,only,ends,says", [
    ("", None, 0, "optionpairs: PASS: 2 rows over 1 routes, 0 failed"), ("touches", None, 1, "FAIL g.a=on | draws only"),
    ("unsteady", None, 1, "FAIL everything off run twice is not the same: r: pass 1: ram"), ("exit", None, 2, "making the card"),
    ("early", None, 1, "last pass was not reached"), ("", "g.a=maybe", 2, "is no value of an option"), ("", "g.x=on", 2, "is no value of an option")])
def test_the_command_from_end_to_end(tmp_path, monkeypatch, capsys, mode, only, ends, says):
    code, said = command(tmp_path, monkeypatch, capsys, mode, ["--only", only] if only else [])
    assert code == ends and says in said.out + said.err, said


@pytest.mark.parametrize("more,asked", [([], True), (["--only", "g.a=on"], False), (["--only", ""], False), (["--list"], True), (["--list", "--only", "g.a=on"], True)])
def test_the_pairs_are_worked_out_only_where_they_are_run_or_listed(tmp_path, monkeypatch, capsys, more, asked):
    """MJS 261230-031959-7c2386: a card step of one named row asked the program about every pair first and was cut at 600 s as its runs began."""
    calls = []
    for name, none in (("cover", ([], {})), ("beside_rows", [])):
        monkeypatch.setattr(op, name, lambda *a, _name=name, _none=none, **k: calls.append(_name) or _none)
    code, said = command(tmp_path, monkeypatch, capsys, "", more, kinds=("draws only", "changes time"))      # the stand-in's g.b moves the count of pictures
    assert code == 0 and calls == (["cover", "beside_rows"] if asked else []), said
    assert ("those for the other pairs not worked out (--only names the rows to run)" in said.out) != asked, said
    assert ("0 for the other pairs (seed" in said.out) == asked, said


def test_each_run_says_that_it_ended(tmp_path, monkeypatch, capsys):
    """A job that is stopped has no line of a row yet: these say how far it came."""
    out = command(tmp_path, monkeypatch, capsys, "early", [])[1].out
    lines = [line for line in out.splitlines() if line.startswith("optionpairs: ran ")]
    ran = [re.sub(r"\d+ s", "N s", line.rsplit(" | ", 1)[0]) for line in lines]
    assert sorted(ran) == sorted(f"optionpairs: ran {r} | N s | the route's last pass was not reached" for r in ("r | everything off", "r again | everything off", "r | g.a=on"))


def test_each_run_says_how_far_the_whole_has_come(tmp_path, monkeypatch, capsys):
    """The last part of each line counts the routes that have ended, in the order of the lines, and gives the seconds since the runs
    began: a job that was cut off shows how many runs it made in its time, and a route that hangs shows as lines that stop.
    (Twelve rows were cut off on 2026-12-27 and 28 with nothing to size the next try by.)"""
    out = command(tmp_path, monkeypatch, capsys, "early", [])[1].out
    lines = [line for line in out.splitlines() if line.startswith("optionpairs: ran ")]
    last = [re.fullmatch(r"route (\d+) to end, (\d+) homes started, (\d+) s since the runs began", line.rsplit(" | ", 1)[1]) for line in lines]
    assert len(lines) == 3 and all(last), lines
    assert [int(m[1]) for m in last] == [1, 2, 3], lines                    # each line once, counted as it is printed
    assert all(int(m[1]) <= int(m[2]) <= 3 for m in last) and int(last[-1][2]) == 3, lines      # a route ends in a home that was started; three homes in all
    assert [int(m[3]) for m in last] == sorted(int(m[3]) for m in last), lines       # the clock is one for all the runs, and does not go back


@pytest.mark.parametrize("mode,more,ends,says", [
    ("", {}, 0, "optionpairs: PASS (runs only): 1 rows over 1 routes, 0 failed"), ("late sanitizer", {}, 1, "r: sanitizer: runtime error"),
    ("exit row", {}, 1, "r: exit status 3"), ("no field", {}, 1, "r: GAP: the record"), ("press", {}, 1, "never went down"),
    ("", {"mark": "pass=2"}, 1, "the route is there for pass=2"), ("", {"files": 2}, 1, "1 saves on the card, not 2")])
def test_a_row_that_is_only_run_is_judged_by_its_own_runs(tmp_path, monkeypatch, capsys, mode, more, ends, says):
    code, said = command(tmp_path, monkeypatch, capsys, mode, ["--sanitize", "--runs-only", "--only", "g.a=on"], **more)
    assert code == ends and says in said.out, said
    assert said.out.count("optionpairs: ran ") == 1 and "not covered: what an option changes: --runs-only" in said.out


THREE = ("draws only", "changes time", "changes time")


def test_three_options_and_nothing_wrong(tmp_path, monkeypatch, capsys):
    """The twin of the next test: the same rows and side runs, all of them good."""
    code, said = command(tmp_path, monkeypatch, capsys, "", [], kinds=THREE)
    assert code == 0 and "PASS: 5 rows over 1 routes, 0 failed" in said.out, said
    assert "ran r | g.b=on g.c=on |" in said.out and "row 4: g.a=on g.b=on g.c=on" in said.out and "row 5" not in said.out


@pytest.mark.parametrize("bad", ["g.b g.c", "g.a g.b", "g.a g.c"])
def test_a_side_run_that_fails_fails_the_command(tmp_path, monkeypatch, capsys, bad):
    """The pair is no row of the five: it is run to compare the row of three with. Its record is whole and right, only its exit status is not 0."""
    code, said = command(tmp_path, monkeypatch, capsys, f"only {bad}", [], kinds=THREE)
    name = " ".join(f"{k}=on" for k in bad.split())
    assert "row 4: g.a=on g.b=on g.c=on" in said.out and not re.search(rf"row \d+: {name}$", said.out, re.M)
    assert code == 1 and f"optionpairs: FAIL a run of a combination that is not a selected row: {name} | r: exit status 3" in said.out, said
    assert f"GAP: nothing to compare with: {name} did not pass: exit status 3" in said.out


def test_a_side_run_nobody_asks_about_fails_the_command(tmp_path, monkeypatch, capsys):
    """Whoever judges the rows does not look at it: what was started counts by itself."""
    monkeypatch.setattr(op, "judge", lambda *a: [])
    code, said = command(tmp_path, monkeypatch, capsys, "only g.b g.c", [], kinds=THREE)
    assert code == 1 and "ok   g.a=on g.b=on g.c=on" in said.out and "not a selected row: g.b=on g.c=on | r: exit status 3" in said.out, said
    assert "1 failed" in said.out


def test_every_run_that_is_no_selected_row_is_looked_at(tmp_path):
    runner = one_run(tmp_path, "exit", ("r", "s"))
    runner.start({"g.a": "on"}, "r")
    runner.start({"g.a": "on"}, "r", again=True)
    runner.start({"g.a": "on"}, "r", less="START")
    runner.start({}, "r")
    assert sorted({(what, name) for what, name, _ in op.side_runs(runner, [{"g.a": "on"}], ["r"])}) == sorted([
        ("g.a=on", "s"), ("g.a=on again", "r"), ("g.a=on again", "s"), ("g.a=on without START", "r"), ("everything off", "r"), ("everything off", "s")])


def test_whatever_is_wrong_with_any_one_run_fails_the_command(tmp_path, monkeypatch, capsys):
    """Every run the command starts, whatever for, in turn: it alone has one thing wrong, two kinds each. The number of runs is the stand-in's own count."""
    def ends(name, mode):
        (tmp_path / name).mkdir()
        with monkeypatch.context() as patch:
            code, said = command(tmp_path / name, patch, capsys, mode, ["--jobs", "1"], kinds=THREE)
        return code, said.out, len(list((tmp_path / name).glob("nth*")))

    code, out, runs = ends("clean", "nth -1 x")
    assert code == 0 and runs == out.count("optionpairs: ran ") > 6, out      # five rows, everything off again, and the pairs one is compared with
    kinds = ("exit row", "sanitizer", "killed", "no record", "cut", "press", "early", "no sound")
    for n in range(runs):
        for kind in (kinds[n % len(kinds)], kinds[(n + 4) % len(kinds)]):
            code, out, _ = ends(f"{n} {kind}", f"nth {n} {kind}")
            assert code == 1 and "optionpairs: FAIL" in out, (n, kind, out)


def test_a_route_that_goes_on_from_another_needs_it_and_no_other():
    routes = {"a": {}, "b": {"after": "a"}, "c": {"after": "b"}, "d": {}}
    assert [list(op.needed(routes, n)) for n in (["a"], ["b"], ["c"], ["d", "b"])] == [["a"], ["a", "b"], ["a", "b", "c"], ["a", "b", "d"]]


@pytest.mark.parametrize("reads", ["plain", "base", "drops", "alone", "play", "twin"])
def test_no_run_with_a_finding_is_compared_with(tmp_path, monkeypatch, reads):
    """Every place that reads the passes of another run: each gets one that is whole and right, with one finding in it."""
    bad = {"found": ["exit status 1"]}
    good = {"draw": made(pictures="p1"), "time": made(vblank=5), "draw_time": made(vblank=5, pictures="p1")}
    if reads in ("play", "twin"):
        runs = {"none": {**walk(80, 80), **(bad if reads == "play" else {})}, "a": walk(80, 70)}
        monkeypatch.setattr(Runs, "get", lambda self, row, name, again=False, less=None: {**walk(33), **bad} if less else self.runs["a" if row else "none"])
        found = play(tmp_path, monkeypatch, runs, row=("a",), routes=("r",), a={"r": use(test="rows.py::twin", twin="UP")})
    elif reads == "plain":
        found = judged(["draw", "time"], **{**good, "time": {**good["time"], **bad}})
    elif reads == "base":
        found = judged(["draw", "time"], **{**good, "none": {**made(), **bad}})
    elif reads == "drops":
        found = judged(["draw", "time"], ["draw"], **{**good, "draw": {**good["draw"], **bad}})     # the first to read `draw` is the count of dropped sound
    else:
        found = judged(["draw", "time"], **{**good, "draw": {**good["draw"], **bad}})       # without the single rows only taking `time` out reads it
    assert any("nothing to compare with" in f and "did not pass: exit status 1" in f for f in found), found


def test_only_the_sanitizer_runs_without_a_comparison(tmp_path, monkeypatch, capsys):
    """`touches` draws only and changes the memory: seen by the comparison, not by --runs-only, which therefore is no way to run the pairs."""
    code, said = command(tmp_path, monkeypatch, capsys, "touches", ["--runs-only"])
    assert code == 2 and "--runs-only: only with --sanitize" in said.err


def test_a_run_without_a_record_is_a_gap_when_it_is_only_run():
    assert op.judge_alone(Runs(none={"found": [], "passes": None}), CHECKS, {}, ["r"]) == [("r", "GAP: the run has no record")]


@pytest.mark.parametrize("command", ["gcc a.o -o x", "gcc $(pkg-config --static --libs sdl3) a.o"])
def test_a_link_command_that_is_not_known_stops(tmp_path, monkeypatch, command):
    monkeypatch.setattr(op.subprocess, "check_output", lambda args, **_: command if args[0] == "ninja" else "-lSDL3")
    monkeypatch.setattr(op.subprocess, "run", lambda *a, **k: None)
    with pytest.raises(op.SetupError):
        op.link("build/pc", tmp_path)


@pytest.mark.parametrize("bad", ["ninja", "pkg-config", "gcc -c", "gcc -o"])
def test_a_build_step_that_fails_stops_the_command(tmp_path, monkeypatch, capsys, bad):
    (tmp_path / "bin").mkdir()
    (tmp_path / "build/pc").mkdir(parents=True)
    for name in ("build/pc/pc_game", "disc"):
        (tmp_path / name).write_text("")
    for name, body in (("ninja", "echo 'gcc a.o $(pkg-config --static --libs sdl3) -o x'"), ("pkg-config", "echo -lx"), ("gcc", ":")):
        tool, _, flag = bad.partition(" ")
        fails = "exit 1" if not flag else 'case " $* " in *" -c "*) exit %d;; *) exit %d;; esac' % ((1, 0) if flag == "-c" else (0, 1))
        (tmp_path / "bin" / name).write_text(f"#!/bin/sh\n{body}\n{fails if name == tool else ''}\n")
        (tmp_path / "bin" / name).chmod(0o755)
    monkeypatch.setenv("PATH", str(tmp_path / "bin"), prepend=":")
    monkeypatch.setattr(op, "ROOT", tmp_path)
    assert op.main(["--list", "--disc", str(tmp_path / "disc")]) == 2
    said = capsys.readouterr().err
    assert f"'{bad.split()[0]}'" in said and "returned non-zero exit status 1" in said


# --- options that change play, judged as the row they are in ---------------------------------------------------------------------------------------

PLAY = '\n'.join(["def good(case):", "    return [] if case.run['passes'] and case.row['g.a'] == 'on' else ['x']", "def bad(case):", "    return [case.run['passes'][1]['hp']]",
                  "def blind(case):", "    return []", "def odd(case):", "    return case.run and None", "def stops(case):", "    return case.run['none']",
                  "def life(case):", "    want = 80 - 10 * ('g.a' in case.row) - 20 * ('g.b' in case.row)", "    hp = int(case.run['passes'][1]['hp'])",
                  "    return [] if hp == want else [f'{hp}, not {want}']", "def twin(case):", "    return [case.twin['passes'][0]['hp'] + case.settings] if case.run else []"])


def play(tmp_path, monkeypatch, runs, row=("a", "b"), routes=("r", "s"), **uses):
    """Two options that change play; each is used on the route its entry names, from cd:1+2 on."""
    (tmp_path / "rows.py").write_text(PLAY)
    monkeypatch.setattr(op, "ROOT", tmp_path)
    checks = {f"g.{k}": {"kind": "changes play", **({"used": u} if u else {})} for k, u in uses.items()}
    runner = Runs(**runs)
    runner.routes = {n: {"marks": ["cd:1+2"], "unequal": []} for n in routes}
    return [f for _, f in op.judge(runner, checks, WAITS, {f"g.{k}": "on" for k in row}, list(routes), [], free)]


def walk(*hp, **more):
    """One pass an entry: cd:1+1, cd:1+2, ..."""
    run = made(**more)
    run["passes"] = [{**run["passes"][0], "pass": str(i), "since": str(i), "hp": str(h)} for i, h in enumerate(hp, 1)]
    return run


def use(**more):
    return {"from": "cd:1+2", **more}


def test_two_options_right_alone_and_wrong_together(tmp_path, monkeypatch):
    """The life is 80, 70 with a, 60 with b. Together it has to be 50 and is 11: another one than with either, and no crash."""
    runs = {"none": walk(80, 80), "a": walk(80, 70), "b": walk(80, 60), "a_b": walk(80, 11)}
    say = {k: {"r": use(test="rows.py::life", **{"with": [f"g.{o}"]})} for k, o in ("ab", "ba")}
    for row in ((), ("a",), ("b",)):
        assert play(tmp_path, monkeypatch, runs, row=row, routes=("r",), **say) == []
    assert play(tmp_path, monkeypatch, runs, routes=("r",), **say) == ["g.a: 11, not 50", "g.b: 11, not 50"]
    assert play(tmp_path, monkeypatch, {**runs, "a_b": walk(80, 50)}, routes=("r",), **say) == []
    for k in "ab":
        del say[k]["r"]["with"]     # a test that does not say it judges the two together
    found = play(tmp_path, monkeypatch, {**runs, "a_b": walk(80, 50)}, routes=("r",), **say)
    assert len(found) == 2 and all(f.startswith("GAP: ") and "does not say that it judges them together" in f for f in found)


def test_two_options_used_on_two_routes_and_wrong_together(tmp_path, monkeypatch):
    """No test is needed to see it: where only one is used, the other has to change nothing."""
    apart = {"a": {"r": use(marks="w", leaves={"cd:1+2 hp": "w"})}, "b": {"s": use(marks="w", leaves={"cd:1+2 hp": "w"})}}
    runs = {**{k: walk(80, 80) for k in ("none", "a@s", "b@r")}, "a@r": walk(80, 70), "b@s": walk(80, 60), "a_b@r": walk(80, 70), "a_b@s": walk(80, 60)}
    for row in (("a",), ("b",), ("a", "b")):
        assert play(tmp_path, monkeypatch, runs, row=row, **apart) == []
    assert play(tmp_path, monkeypatch, {**runs, "a_b@r": walk(80, 11)}, **apart) == ["not as without g.b, which is not used here: pass 2: hp 70 -> 11"]


def test_before_it_is_used_an_option_changes_nothing(tmp_path, monkeypatch):
    runs = {"none": walk(80, 80), "a": walk(80, 70)}
    entry = {"r": use(marks="w", leaves={"cd:1+2 hp": "w"})}
    assert play(tmp_path, monkeypatch, runs, row=("a",), routes=("r",), a=entry) == []
    assert "which is not used yet: pass 1: hp 80 -> 79" in play(tmp_path, monkeypatch, {**runs, "a": walk(79, 70)}, row=("a",), routes=("r",), a=entry)[0]
    assert "GAP: cd:1+2 was not reached" in play(tmp_path, monkeypatch, {**runs, "a": walk(80)}, row=("a",), routes=("r",), a=entry)[0]
    assert "hp 80 -> 70" in play(tmp_path, monkeypatch, runs, row=("a",), routes=("r",), a={"r": use(marks="w")})[0]


def test_what_differs_once_is_one_pass_of_one_field_beside_one_option(tmp_path, monkeypatch):
    def ram(*at, **more):
        run = walk(80, 80, 80)
        for i in at:
            run["passes"][i].update({"ram": "9", **more})
        return run
    once = {"g.b=on": {"fields": ["ram"], "why": "w"}}
    both = {"g.a": "on", "g.b": "on"}

    def said(run, row=both, **runs):
        (tmp_path / "rows.py").write_text(PLAY)
        checks = {k: {"kind": "changes play", "used": {"s": use(marks="w")}} for k in both}
        checks["g.a"]["once"] = once
        runner = Runs(**{"none": walk(80, 80, 80), "a": walk(80, 80, 80), "b": walk(80, 80, 80), "a_b": run, **runs})
        runner.routes = {"r": {"marks": ["cd:1+3"], "unequal": []}}
        return [f for _, f in op.judge(runner, checks, WAITS, row, ["r"], [], free) if "without g.a" in f]
    assert said(ram(1)) == [] and said(ram()) == []
    assert said(ram(0, 1)) == ["not as without g.a, which is not used here: pass 2: ram 7 -> 9"]
    assert "hp 80 -> 70" in said(ram(1, hp="70"))[0]
    assert "pass 2: ram 7 -> 9" in said(None, {"g.a": "on"}, a=ram(1))[0]       # alone it has no such pass


def test_what_an_entry_leaves_out_is_one_field_at_one_mark(tmp_path, monkeypatch):
    entry = {"r": use(marks="w", leaves={"cd:1+2 hp": "w"})}
    other = walk(80, 70)
    other["passes"][1]["txt"] = "9"
    base = walk(80, 80)
    base["passes"][1]["txt"] = "8"
    assert play(tmp_path, monkeypatch, {"none": base, "a": other}, row=("a",), routes=("r",), a=entry) == ["not as without g.a: mark cd:1+2: 1 differ: txt 8 -> 9"]
    route = {"marks": ["cd:1+1", "cd:1+2"], "unequal": []}
    assert op.at_marks(walk(70, 70), walk(80, 80), route, {"cd:1+2 hp": "w"}) == ["mark cd:1+1: 1 differ: hp 80 -> 70"]
    # bytes of a record: at that mark only, and those bytes only
    run, ref = walk(80, 80), walk(80, 80)
    for r, at in ((run, {0xB6: 0xFC, 0xB7: 0xFF}), (ref, {})):
        for p in r["passes"]:
            p["player"] = "f" * 16 if at else "0" * 16
        r["end"] = {"parts": {m: {"player": bytes(at.get(i, 0) for i in range(0x5F4)), "game": bytes(0x210)} for m in route["marks"]}}
    assert op.at_marks(run, ref, route, {f"{m} player+0xB6..0xB7": "w" for m in route["marks"]}) == []
    assert op.at_marks(run, ref, route, {"cd:1+2 player+0xB6..0xB7": "w"}) == ["mark cd:1+1: 2 differ: player+0xB6 00 -> fc, player+0xB7 00 -> ff"]
    assert op.at_marks(run, ref, route, {f"{m} player+0xB6..0xB6": "w" for m in route["marks"]})[0] == "mark cd:1+1: 1 differ: player+0xB7 00 -> ff"
    assert op.at_marks(walk(70, 70), walk(80, 80), route, {"cd:1+20 hp": "w"}) != [] == op.at_marks(walk(70, 70), walk(80, 80), route, {"hp": "w"})


@pytest.mark.parametrize("test,says", [("good", None), ("bad", "g.a: 70"), ("blind", "did not look at the run of the row"), ("odd", "gave no list of findings"),
                                       ("stops", "GAP: rows.py::stops stopped: KeyError"), ("none", "GAP: rows.py::none stopped: AttributeError"),
                                       ("twin", "g.a: 33settings")])
def test_the_test_of_an_option_gets_the_row(tmp_path, monkeypatch, test, says):
    runs = {"none": walk(80, 80), "a": {**walk(80, 70), "settings": "settings"}}
    monkeypatch.setattr(Runs, "get", lambda self, row, name, again=False, less=None: walk(33) if less == "UP" else self.runs["a" if row else "none"])
    found = play(tmp_path, monkeypatch, runs, row=("a",), routes=("r",), a={"r": use(test=f"rows.py::{test}", twin="UP")})
    assert any(says in f for f in found) if says else found == [], found


def test_an_option_without_a_test_of_a_row_is_a_gap(tmp_path, monkeypatch):
    runs = {"none": walk(80, 80), "a": walk(80, 70), "b": walk(80, 80), "a_b": walk(80, 70)}
    for row in (("a",), ("a", "b")):
        assert "GAP: g.a changes play, and its entry names no test that judges it in a row" in play(tmp_path, monkeypatch, runs, row=row, a=None, b=None)


def test_the_button_of_a_twin_is_taken_out(tmp_path):
    path = tmp_path / "p.press"
    path.write_text("# x\ncd:1+1 UP+SQUARE,9\ncd:1+2 SQUARE\ncd:1+3 START,4\n")
    out, n = op.press_without(path, "SQUARE", tmp_path / "q.press")
    assert n == 2 and out.read_text() == "cd:1+1 UP,9\ncd:1+3 START,4\n"
    runner = one_run(tmp_path, "", ("r", "s"))
    with pytest.raises(op.SetupError):
        runner.start({}, "s", less="SQUARE")
    assert runner.start({}, "r", less="SQUARE") is not runner.start({}, "r")
    runner.pool.shutdown()


# --- the tests of Run and shoot and of Save anywhere, on made-up runs with one thing wrong ----------------------------------------------------------

STATE = dict(re.findall(r"(\w+)=(\S*)", LINE))


class Row:
    """A case as the row tests read it."""
    def __init__(self, run, without, twin=None, drawn=()):
        self.run, self.without, self.twin, self.drawn = run, without, twin, list(drawn)


def path(n=50, fires=range(10, 40), stops=False, change=(), start=True, files=2):
    """n passes of a run away from the door, 30 a pass; START opens after them. `change`: {pass: {field: value}}."""
    passes, x = [], 1055
    for i in range(1, n + 1):
        fire = i in fires
        x -= 0 if stops and fire else 30
        passes.append({**STATE, "pass": str(i), "x": str(x), "fire": str(int(fire)), "lock": str(int(fire)), **dict(change).get(i, {})})
    return {"passes": passes + ([{**STATE, "pass": str(n + 1), "gmode": "4"}] if start else []), "files": files}


def shot(run=None, without=None, twin=None):
    return rows.run_and_shoot(Row(run or path(), without or path(stops=True), twin or path(fires=())))


def test_firing_on_the_run_changes_nothing_of_the_run():
    assert shot() == []
    assert shot(path(change={20: {"hp": "73"}})) == ["pass 20: not as without the shots: hp 80 -> 73"]
    assert "pass 12: not as without the shots: yaw 3072 -> 1024" in shot(path(change={12: {"yaw": "1024"}}))
    assert shot(path(change={20: {"lock": "0"}})) == ["pass 20: not as without the shots: lock 1 -> 0"]
    assert shot(path(change={45: {"lock": "1"}})) == ["pass 45: not as without the shots: lock 0 -> 1"]
    assert "START opens at another pass: [51, 50, 50]" not in shot() and "START opens at another pass" in shot(path(n=51))[0]
    assert "the run without SQUARE fires" in shot(twin=path())[0]
    assert shot(path(fires=range(10, 25))) == ["only 15 passes on which it fires and moves"]
    assert shot(without=path()) == ["without the option the player runs as far, so this route does not show it"]
    assert shot(path(files=3)) == ["3 saves on the card, 2 without the option"]
    with pytest.raises(StopIteration):      # START never opens: row_test makes a GAP of it
        shot(path(start=False))


def card_of(path, hp=80, break_sum=False, slot=rows.SLOT, **place):
    """A card whose file `slot` holds a sealed save: the area's entrance, but for `place`."""
    want, card = {**rows.entrance(), **place}, bytearray(0x20000)
    image = bytearray(savesum_check.IMAGE)
    image[0x194:0x196] = bytes([want["stage"], want["area"]])
    image[0x1C0:0x1CA] = b"".join((want[k] & 0xFFFF).to_bytes(2, "little") for k in ("x", "y", "z")) + bytes(2) + want["yaw"].to_bytes(2, "little")
    image[0x1CC:0x1CE] = hp.to_bytes(2, "little")
    image = bytearray(savesum_check.seal(bytes(image)))
    image[0x1D0] ^= break_sum
    card[0x100] = 0x51
    card[0x10A:0x10A + 19] = b"BASLUS-00603-DASH%02d" % slot
    card[0x4000:0x4000 + len(image)] = image
    path.write_bytes(card)
    return path


def saved(card, back=(), last=(), screen=True, files=3, x="610"):
    """Play at x=610, the save screen, play again and a step."""
    at = {**STATE, "z": str(rows.entrance()["z"]), "x": x}
    passes = [at, {**at, "gmode": "4"}, *([{**at, "gmode": "6"}] * 2 if screen else []), {**at, **dict(back)}, {**at, "x": "500", **dict(last)}]
    return rows.save_anywhere(Row({"passes": passes, "card_path": card, "files": files}, {"files": 2}))


def test_a_save_from_start_holds_the_entrance_and_play_goes_on(tmp_path):
    good = card_of(tmp_path / "good")
    assert saved(good) == []
    assert saved(good, screen=False) == ["the save screen never opened"]
    assert saved(good, back={"hp": "73"}) == ["the save changed hp: 80 -> 73"]
    assert saved(good, back={"flags": "1"}) == ["the save changed flags: 00000000000000a3 -> 1"]
    assert saved(good, back={"gmode": "6"}, last={"gmode": "6"}) == ["play does not go on after the save"]
    assert saved(good, files=2) == ["2 saves on the card, 2 without the option"]
    assert saved(good, last={"x": "610"}) == ["the step after the save moves nobody"]
    assert saved(card_of(tmp_path / "x", x=610)) == ["the save holds x=610, the entrance has 2822"]
    assert saved(card_of(tmp_path / "area", area=2)) == ["the save holds area=2, the entrance has 1"]
    assert saved(card_of(tmp_path / "hp", hp=73)) == ["the save holds hp=73, the game had 80"]
    assert "the player stands at the entrance" in saved(good, x="2822")[0]
    with pytest.raises(ValueError, match="sums are wrong"):
        saved(card_of(tmp_path / "sum", break_sum=True))
    with pytest.raises(KeyError):
        saved(card_of(tmp_path / "slot", slot=0))


def test_continue_from_that_save_is_at_the_entrance():
    want = {**STATE, **{k: str(v) for k, v in rows.entrance().items()}}
    title = {**STATE, "stage": "0", "area": "0", "x": "0"}
    assert rows.entrance() == {"stage": 0, "area": 1, "x": 2822, "y": -1, "z": -4833, "yaw": 0}
    case = lambda here, off=title: rows.saved_anywhere(Row({"passes": [here]}, {"passes": [off]}))  # noqa: E731
    assert case(want) == []
    assert case({**want, "x": "610"}) == ["after Continue x=610, not 2822"]
    assert case({**want, "gmode": "1"}) == ["after Continue gmode=1, not 3"]
    assert case(want, want) == ["without the option the game is there too, so this route does not show it"]


# --- the tests of the controls, of Skip cutscene and of Mash through text, the same way ---------------------------------------------------------------

HANDS = {"hands": "config/pc_options_look.hands"}


def looking(change=(), walk=None, **settings):
    """The run of the route `look`: the numbers of a run that was watched (MJS 261223-032654-ebaf2a), or those of the settings."""
    want, passes = rows.looked((ROOT / HANDS["hands"]).read_text(), settings), []
    for since in range(580, 900):
        yaw, pitch = want.get(since, want[590 if since < 590 else 848])
        p = {**STATE, "cd": "14", "since": str(since), "x": "2822", "z": "-4833", "yaw": str(yaw), "pitch": str(pitch), **dict(change).get(since, {})}
        if since >= 855:
            p.update(x=str(2822 + (walk or (-157, -28))[0]), z=str(-4833 + (walk or (-157, -28))[1]))
        passes.append(p)
    return {"passes": passes}


def still():
    return {"passes": [{**p, "yaw": "0", "pitch": "0"} for p in looking()["passes"]]}


def turned(run, off=None, key="controls.scheme", **settings):
    case = Row(run, off or still())
    case.key, case.route, case.settings = key, HANDS, {"options": settings}
    return rows.look_turns(case)


def test_the_look_is_what_the_hands_and_the_settings_say():
    hands = (ROOT / HANDS["hands"]).read_text()
    for settings, seen in (({}, {601: (0, 0), 602: (40, 0), 611: (400, 0), 715: (636, 0), 731: (907, 0), 764: (907, -219), 781: (907, -507), 802: (907, -512)}),
                           ({"controls.mouse_sensitivity": "10"}, {602: (80, 0), 611: (800, 0), 731: (1307, 0), 781: (1307, -507)}),
                           ({"controls.stick_sensitivity": "1"}, {611: (400, 0), 704: (410, 0), 731: (501, 0), 781: (501, -101), 811: (501, -301)}),
                           ({"controls.invert_stick": "on"}, {731: (907, 0), 781: (907, 507), 802: (907, 488), 811: (907, 308)})):    # watched in the game, not made here; up is negative since m7-lockup20a
                                                                           # (MJS 261226-165224-79c0ed: scheme 2.0 alone, cd:14+752: pitch -16)
        want = rows.looked(hands, settings)
        assert {k: want[k] for k in seen} == seen, settings
    with pytest.raises(ValueError, match="no mouse or no stick"):
        rows.looked(hands.replace("look", "key"), {})


def test_the_mouse_and_the_stick_turn_by_the_settings():
    assert turned(looking()) == []
    assert "yaw 416 pitch 0, not 403 0" in turned(looking(), key="controls.stick_sensitivity", **{"controls.stick_sensitivity": "1"})[0]
    assert "yaw 40 pitch 0, not 80 0" in turned(looking(), **{"controls.mouse_sensitivity": "10"})[0]
    assert "pitch -16, not 907 16" in turned(looking(), **{"controls.invert_stick": "on"})[0]
    assert turned(looking({620: {"yaw": "401"}})) == ["cd:14+620: he looks at yaw 401 pitch 0, not 400 0"]
    assert turned(looking(), looking()) == ["cd:14+602: without the scheme he looks at yaw 40 pitch 0, not 0 0"]
    assert turned(looking(), looking(), key="controls.mouse_sensitivity") == []     # there the scheme is on without the option too
    assert "the run after it goes 0,-160, which is 80 degrees off" in turned(looking(walk=(0, -160)))[0]
    assert "the run after it goes -15,-3" in turned(looking(walk=(-15, -3)))[0]
    assert turned({"passes": looking()["passes"][:200]})[0].startswith("GAP: the first room is left")


def heading(change=(), parts=(), n=5):
    passes = [{**STATE, "pass": str(i), "yaw": "-256", **dict(change).get(i, {})} for i in range(1, n + 1)]
    data = bytearray(0x5F4)
    for at, value in {0x56: -256, 0x1A8: 3782, **dict(parts)}.items():
        data[at:at + 2] = value.to_bytes(2, "little", signed=True)
    return {"passes": passes, "end": {"parts": {"cd:21+1000": {"player": bytes(data)}}}}


def test_the_scheme_in_a_fight_changes_only_how_the_heading_is_written():
    said = lambda run: rows.heading_rounded(Row(run, heading()))  # noqa: E731
    assert said(heading({3: {"yaw": "3840", "ram": "1", "player": "2"}}, {0x56: 3840, 0x1A8: 3784})) == []
    assert said(heading({3: {"yaw": "3841"}})) == ["pass 3 cd:0+0: yaw -256 -> 3841"] and said(heading({3: {"hp": "70"}})) == ["pass 3 cd:0+0: hp 80 -> 70"]
    assert said(heading({4: {"foes": "f0"}}))[0].startswith("pass 4 cd:0+0: foes") and said(heading(n=6)) == ["6 passes, not 5"]
    assert said(heading(parts={0x56: 3839})) == ["mark cd:21+1000: player+0x56 -256 -> 3839"]
    assert said(heading(parts={0x1A8: 3791})) == ["mark cd:21+1000: player+0x1A8 3782 -> 3791"] and said(heading(parts={0x1A6: 1})) == ["mark cd:21+1000: player+0x1A6 0 -> 1"]


SKIPPED = "pc_game: skip: stage 03 scene 08 run fast: 395 passes, 13.2 s of the game in 0.74 s\n"        # its form and numbers: MJS 261229-010054-d2a2d5
PEOPLE = "f3:5:0:-5040:-1:1500:1:1:1,f4:37:0:-4896:-1:1538:1:1:1"


def skipped(tmp_path, change=(), log=SKIPPED, off="", jumps=("run", "off"), asked=True, early=()):
    """START at cd:11+80, the scene, and a jump on the fourth pass after it; the run with the option has other random numbers and gets there later.
    `change`: on the last pass before the jump; `early`: on a pass inside the scene."""
    runs = []
    for name, text, late in (("run", log, 5), ("off", off, 0)):
        (tmp_path / name).write_text(text)
        mine = dict(change) if name == "run" else {}
        passes = [{**STATE, "cd": "11", "since": "79", "foes": PEOPLE, "y": "9"}, *({**STATE, "cd": "11", "since": str(80 + i), "foes": PEOPLE} for i in range(4 + late))]
        passes[-1].update({"rand_calls": str(late), "ram": name, "player": name, **mine})
        passes[2].update(dict(early) if name == "run" else {})
        passes += [{**passes[-1], "cd": "12", "since": "1", "y": "-9" if name in jumps else STATE["y"]}]
        runs.append({"passes": passes if asked else [{**p, "since": "1"} for p in passes], "log": tmp_path / name})
    return rows.scene_skipped(Row(*runs))


def test_a_scene_run_to_its_end_leaves_the_same_state(tmp_path):
    assert skipped(tmp_path) == skipped(tmp_path, early={"flags": "1"}) == []
    assert skipped(tmp_path, log="")[0].startswith("skipped: []") and skipped(tmp_path, log=SKIPPED * 2)[0].startswith("skipped: ")
    for other in (("scene 08", "scene 01"), ("stage 03", "stage 00"), ("run fast", "skipped")):
        assert skipped(tmp_path, log=SKIPPED.replace(*other))[0].startswith("skipped: ")
    assert skipped(tmp_path, off=SKIPPED)[0].startswith("skipped: ")
    for k in ("flags", "pieces", "stage", "area", "x", "z", "yaw", "hp", "gmode", "mode", "start", "msg", "ask", "title", "step", "chapter"):
        assert skipped(tmp_path, {k: "77"}) == [f"when he can move again {k} is 77, not {STATE[k]}"]


def test_he_has_to_jump_after_the_scene_with_and_without_the_option(tmp_path):
    for jumps, how in ((("off",), "with"), (("run",), "without"), ((), "with")):
        assert skipped(tmp_path, jumps=jumps)[0].startswith(f"GAP: {how} the option he never jumps after cd:11+80")
    assert skipped(tmp_path, asked=False)[0].startswith("GAP: with the option he never jumps")


def test_an_actor_may_stand_elsewhere_and_nothing_more(tmp_path):
    assert skipped(tmp_path, {"foes": PEOPLE.replace("-4896", "-4371").replace("1500", "1656")}) == []
    for a, b in ((":37:", ":38:"), (":1538:1:", ":1538:0:"), (",f4:37:0:-4896:-1:1538:1:1:1", ""), ("-1:1500", "-9:1500"), ("f3", "f5")):
        assert skipped(tmp_path, {"foes": PEOPLE.replace(a, b)})[0].startswith("when he can move again the actors are "), a


def test_the_arrival_route_asks_where_its_test_looks():
    """The moment the test starts from is the press of START in the route's own file, the entry's `from` is the same, Cross is tapped before it, and OK
    goes down after it and is held for more than the three seconds (90 passes) of docs/pc-skip.md."""
    route, use = op.load_routes()[1]["arrival"], op.load_checks()["game.skip_cutscenes"]["used"]
    presses = [line.split() for line in (ROOT / route["press"]).read_text().splitlines() if not line.startswith("#")]
    hands = [line.split() for line in (ROOT / route["hands"]).read_text().splitlines() if not line.startswith("#")]
    assert presses[-1][0] == rows.ASKED and presses[-1][1].startswith("START") and list(use) == ["arrival"] and use["arrival"]["from"] == rows.ASKED
    (at, _, cross, _), (more, what, ok, held) = hands
    before = int(at.removeprefix("cd:11+"))
    assert before < 80 < before + int(more) and cross.startswith("K,") and (what, ok) == ("key", "O") and int(held) > 90


def talk(ask, over=570, change=(), after=(), n=700):
    """A talk whose question comes `ask` passes after its first tap: Right at 556, Cross at 568, and the box closes."""
    passes = []
    for i in range(-3, n):
        p = {"cd": "15", "since": str(i + 8), "msg": str(int(i < over)), "ask": str(int(ask <= i < over)), "sel": str(int(557 <= i < over))}
        passes.append({**STATE, "pass": str(i + 4), **p, **(dict(after) if i >= over else {}), **dict(change).get(i, {})})
    return {"passes": passes}


def test_the_talks_hands_are_at_the_moments_its_test_looks_at():
    """`+K` counts from the hand above it, not from the first one."""
    at, moments = 0, []
    for line in (op.ROOT / op.load_routes()[1]["talk"]["hands"]).read_text().splitlines():
        if line.startswith(("cd:15", "+")):
            at += int(line.split()[0][1:]) if line[0] == "+" else 0
            moments.append((at, line.split()[2]))
    assert moments == [(0, "K,4/12"), (rows.POINTS, "Right"), (rows.ANSWERS, "K")]


def test_text_that_is_mashed_through_ends_the_same():
    said = lambda run, off=None: rows.text_mashed(Row(run, off or talk(538)))  # noqa: E731
    assert said(talk(100)) == []
    assert said(talk(538)) == ["the question comes after 538 passes, and after 538 without the option: the text was not mashed through"]
    assert "with the option pass 124: the question is answered or moved" in said(talk(100, over=120))[0]
    assert "with the option pass 204: the question is answered or moved" in said(talk(100, change={200: {"sel": "1"}}))[0]
    assert "with the option pass 560: the question is answered or moved" in said(talk(100, change={556: {"sel": "1"}}))[0]     # one pass before Right
    assert said(talk(100, change={i: {"sel": "0"} for i in range(556, 570)})) == ["with the option the second answer is not the chosen one"]
    assert said(talk(100, over=620)) == ["with the option the talk does not end with the answer"]
    assert said(talk(100, after={"flags": "1"})) == ["after the talk flags is 1, not 00000000000000a3"] and said(talk(100, after={"x": "1"})) == ["after the talk x is 1, not 1055"]
    assert said(talk(9999)) == said(talk(100, n=600)) == ["GAP: with the option the question never came"]
    assert said(talk(100), talk(9999)) == ["GAP: without the option the question never came"]


def test_all_that_a_row_is_compared_with_is_started_before_it_is_judged():
    """`judge` waits for each run it asks for: one that is not started yet runs alone, on one CPU of eight (the single rows did: 2 h for a row)."""
    runs = {"none": made(), "draw": made(pictures="p1"), "time": made(vblank=5), "draw_time": made(vblank=5, pictures="p1")}
    row, singles, started, asked = {"g.draw": "on", "g.time": "on"}, [{"g.draw": "on"}, {"g.time": "on"}, {"g.play": "on"}], [], []

    class Seen(Runs):
        def start(self, row, name, again=False, less=None):
            started.append((op.show(row), name))

        def get(self, row, name, again=False, less=None):
            asked.append((op.show(row), name))
            return super().get(row, name)

    runner = Seen(**runs)
    runner.routes = {"r": ROUTES["r"], "s": ROUTES["r"]}
    op.ahead(runner, CHECKS, row, ["r", "s"], singles, free)
    assert op.judge(runner, CHECKS, WAITS, row, ["r", "s"], singles, free) == []
    assert set(asked) - set(started) == {(op.show(row), n) for n in "rs"}       # the row itself: main starts it
    assert {(op.show(s), n) for s in ({}, *singles[:2]) for n in "rs"} <= set(started) and ("g.play=on", "r") not in started


@pytest.mark.parametrize("found", [[("r", "x")], [("all", "x"), ("r", "y")]])
def test_what_was_found_stands_in_the_log_before_the_search(tmp_path, monkeypatch, capsys, found):
    """The search is long: a job stopped in it has said what is wrong."""
    seen = []
    monkeypatch.setattr(op, "judge", lambda runner, checks, waits, row, names, singles, ask: found if len(row) > 1 else [])
    monkeypatch.setattr(op, "shortest", lambda runner, checks, waits, row, names, singles, ask: seen.append((names, capsys.readouterr().out)) or (row, []))
    assert command(tmp_path, monkeypatch, capsys, "", [], kinds=THREE)[0] == 1
    assert [names for names, _ in seen] == [["r"]] and all(f"      {n}: {f}\n" in seen[0][1] for n, f in found)


def test_the_shortest_set_is_looked_for_where_the_row_fails():
    assert op.failing([("s", "x"), ("s", "y")], ["r", "s"]) == ["s"] and op.failing([("s", "x"), ("all", "y")], ["r", "s"]) == ["r", "s"]


def test_the_shortest_set(monkeypatch):
    bad = {"g.b": "y", "g.c": "on"}
    monkeypatch.setattr(op, "ahead", lambda *a: None)
    monkeypatch.setattr(op, "judge", lambda runner, checks, waits, row, names, singles, ask: [("r", "x")] if bad.items() <= row.items() else [])
    assert op.shortest(None, {}, {}, {**bad, "g.a": "on"}, ["r"], [], ask)[0] == bad
    monkeypatch.setattr(op, "judge", lambda *a: [])
    assert op.shortest(None, {}, {}, bad, ["r"], [], ask) == (bad, [])
    assert op.shortest(None, {}, {}, {f"g.{i}": "on" for i in range(7)}, ["r"], [], free) == (None, [])       # more than SHRINK sets


# --- m7-optfast20a: the runs of the judging step side by side, and the same verdicts -----------------------------------------------------------------

BEFORE = Path(__file__).parent / "data/optionpairs_judge_before.py"


def judge_before():
    """`ahead` and `judge` as they were, with the tool's own helpers."""
    space = dict(vars(op))
    exec(compile(BEFORE.read_text(), str(BEFORE), "exec"), space)
    return space["ahead"], space["judge"]


class World:
    """Made-up runs of any row on any route: `shows` says on which routes an option is seen, `beside` which other one hides it there, `bad` which runs did
    not pass. Keeps what was started and what was waited for, in order."""

    def __init__(self, checks, routes, shows, beside=(), bad=(), places=()):
        self.checks, self.shows, self.beside, self.bad, self.places = checks, shows, dict(beside), set(bad), dict(places)
        self.routes = {n: {"marks": ["cd:1+1"], "unequal": []} for n in routes}
        self.off, self.started, self.asked, self.log = {}, set(), [], []

    def at(self, row, name, less):
        return tuple(sorted(row.items())), name, less

    def start(self, row, name, again=False, less=None):
        self.started.add(self.at(row, name, less))
        self.log.append(("start", self.at(row, name, less)))

    def get(self, row, name, again=False, less=None):
        at = self.at(row, name, less)
        self.asked.append(at)
        self.log.append(("get", at))
        if at in self.bad:
            return made(found=["exit status 3"])
        seen = [k for k in sorted(row) if name in self.shows[k] and self.beside.get(k) not in row]
        kind = {n: [k for k in seen if self.checks[k]["kind"] == n] for n in op.KINDS}
        # what a pass holds only moves with the options that may move it, so that the promises of the kinds hold
        run = made(pictures="-".join(["p", *seen]), vblank=9 + len(kind["changes time"]), **({"hp": "-".join(kind["changes play"])} if kind["changes play"] else {"hp": "0"}))
        grown = self.places.get(name, True)
        size = (666, 500) if grown else (320, 240)
        run["end"].update(places={grown: (run["end"]["hash"], 9), (not grown): ("0", 0)}, shown=[
            {"after": 1, "picture": 1, "direct": 0, "larger": 1, "in_w": 320, "in_h": 240, "out_w": size[0], "out_h": size[1], "game": 0}])
        return run


def a_world(seed):
    """(its World, the row, the routes): options of every kind, some of which have to show nothing, and now and then a run that did not pass."""
    dice = random.Random(seed)
    routes = [f"r{i}" for i in range(dice.randint(1, 5))]
    some = lambda most: {n for n in routes if dice.random() < most}  # noqa: E731
    checks, shows, beside, row = {}, {}, {}, {}
    for k in "abcdef"[:dice.randint(1, 6)]:
        key, entry = f"g.{k}", {"kind": dice.choice(["draws only"] * 4 + ["changes time"])}
        shows[key], row[key] = some(dice.choice([0.0, 0.3, 0.9, 1.0])), "on"
        what = dice.choice(["", "", "same", "hidden", "grows", "seen"]) if entry["kind"] == "draws only" else ""
        if what == "same":
            entry["same"], shows[key] = {"on": "w"}, set() if dice.random() < 0.8 else shows[key]
        elif what == "grows":
            entry["grows"] = {"on": "w"}
        elif what == "seen":
            entry["seen"] = {n: {"from": "cd:1+1", "why": "w"} for n in some(0.4)}
        elif what == "hidden" and checks and checks[other := dice.choice(sorted(checks))]["kind"] == "draws only":
            entry["hidden"] = {"on": {f"{other}=on": "w"}}
            beside.update({key: other} if dice.random() < 0.8 else {})
        checks[key] = entry
    if dice.random() < 0.4:
        used = some(0.6)
        checks["g.p"] = {"kind": "changes play", "used": {n: {"from": "cd:1+1", "marks": "w", "leaves": {"cd:1+1 hp": "w"}} for n in used}}
        shows["g.p"], row["g.p"] = used if dice.random() < 0.8 else set(), "on"
    places = {n: dice.random() < 0.8 for n in routes}
    world = World(checks, routes, shows, beside, places=places)
    if dice.random() < 0.35:
        less = [dict(row), *({o: v for o, v in row.items() if o != k} for k in row)]
        world.bad = {world.at(dice.choice(less[1:] * 4 + less), dice.choice(routes), None) for _ in range(dice.randint(1, 2))}
    return world, row, routes


def test_every_verdict_is_the_one_of_before(monkeypatch):
    """3,000 made-up rows through the judging as it was, one game at a time, and as it is: the same findings in the same words and order. The one exception,
    which is asserted: where the route looked at first is not the test's first one, a run that did not pass is not made at all when the option is seen
    elsewhere. And every run that is waited for was started before, those of `ahead` and of the rounds together."""
    monkeypatch.setattr(op, "LIKELY", {"g.a": ("r2",), "g.b": ("r4", "r1")})
    ahead, judge = judge_before()
    clean = found = not_made = early = 0
    for seed in range(3000):
        (old, row, names), (new, _, _) = a_world(seed), a_world(seed)
        ahead(old, old.checks, row, names, [], free)
        was = judge(old, old.checks, WAITS, row, names, [], free)
        op.ahead(new, new.checks, row, names, [], free)
        now = op.judge(new, new.checks, WAITS, row, names, [], free)
        whole = {new.at(row, n, None) for n in names}       # main starts the rows themselves
        assert set(new.asked) <= new.started | whole, seed
        early += bool((new.started & new.bad) - set(old.asked))
        if now != was:
            gone = [f for f in was if f not in now]
            assert all("did not pass: exit status 3" in text for _, text in gone) and [f for f in was if f not in gone] == [f for f in now if f in was], (seed, was, now)
            lost = (set(old.asked) & old.bad) - new.started - whole
            assert lost and {name for name, _ in gone} <= {at[1] for at in lost}, (seed, was, now)
            not_made += 1
        clean, found = clean + (not was), found + bool(was)
    print(f"{clean} rows clean, {found} with findings, {not_made} where a run was not made, {early} where a run that did not pass was started early")
    assert min(clean, found) > 600 and not_made and early


def test_what_the_comparison_with_before_would_see(monkeypatch):
    """The comparison above is not blind: a judging step that stops looking after the first route, or takes a run that did not pass, differs."""
    _, judge = judge_before()
    worlds = [(a_world(seed), a_world(seed)) for seed in range(400)]

    def differ():
        return sum(judge(old, old.checks, WAITS, row, names, [], free) != op.judge(new, new.checks, WAITS, row, names, [], free) for (old, row, names), (new, _, _) in worlds)
    assert differ() == 0
    real = op.settled
    with monkeypatch.context() as patch:
        patch.setattr(op, "settled", lambda runner, checks, row, asked: {k: (same, []) for k, (same, bad) in real(runner, checks, row, asked).items()})
        assert differ()
    with monkeypatch.context() as patch:
        def first_only(*a):
            out = op_looks(*a)
            for look in out.values():
                look.routes = look.plain = look.plain[:1]
            return out
        op_looks = op.looks
        patch.setattr(op, "looks", first_only)
        assert differ()


def gets_of(world, row, key):
    less = {k: v for k, v in row.items() if k != key}
    return [name for what, (items, name, _) in world.log if what == "get" and dict(items) == less]


DRAWS = {"kind": "draws only"}


@pytest.mark.parametrize("entry,more,row", [
    ({"same": {"on": "w"}}, {}, {"g.a": "on"}), ({"hidden": {"on": {"g.b=on": "w"}}}, {"g.b": DRAWS}, {"g.a": "on", "g.b": "on"}),
    ({"grows": {"on": "w"}}, {}, {"g.a": "on"})])
def test_an_option_that_has_to_show_nothing_has_all_its_routes_started_ahead(entry, more, row):
    world = World({"g.a": {**DRAWS, **entry}, **more}, ["r", "s", "t"], {"g.a": set(), "g.b": {"r", "s", "t"}})
    op.ahead(world, world.checks, row, ["r", "s", "t"], [], free)
    less = {k: v for k, v in row.items() if k != "g.a"}
    assert {world.at(less, n, None) for n in "rst"} <= world.started and not world.asked


@pytest.mark.parametrize("resolution,quality,display,key,every", [
    ("2x", "ultra", "window", "graphics.upscaler_quality", True), ("2x", "ultra", "window", "graphics.resolution", True),
    ("4x", "quality", "window", "graphics.resolution", False), ("4x", "quality", "window", "graphics.upscaler_quality", False),
    ("display", "quality", "window", "graphics.resolution", True), ("display", "quality", "fullscreen", "graphics.resolution", False)])
def test_idle_quality_and_resolution_have_all_their_routes_started_ahead(resolution, quality, display, key, every):
    """Resolution = display stands for 3 times in the test's window, which Quality brings down to 2, and for 4 times on its screen (the runs say it in the
    end; here it is what they are expected to say)."""
    row = {"graphics.renderer": "high", "graphics.upscaler": "fsr2.3", "graphics.upscaler_quality": quality, "graphics.resolution": resolution,
           **({"graphics.display": display} if display != "window" else {})}
    world = World({k: DRAWS for k in row}, ["r", "s", "t"], {k: {"r"} for k in row})
    world.off = {"graphics.upscaler_quality": "native", "graphics.resolution": "original"}
    op.ahead(world, world.checks, row, ["r", "s", "t"], [], free)
    less = {k: v for k, v in row.items() if k != key}
    assert ({n for n in "rst" if world.at(less, n, None) in world.started} == set("rst")) == every


def test_the_options_still_undecided_are_looked_at_in_rounds():
    """Three options seen only on the third route: the next route of each is started before the first of them is waited for, and none beyond that."""
    row = {f"g.{k}": "on" for k in "abc"}
    world = World({k: DRAWS for k in row}, ["r", "s", "t", "u"], {k: {"t"} for k in row})
    op.ahead(world, world.checks, row, ["r", "s", "t", "u"], [], free)
    world.log.clear()
    assert op.judge(world, world.checks, WAITS, row, ["r", "s", "t", "u"], [], free) == []
    log = [(what, name) for what, (items, name, _) in world.log if len(items) == 2]
    assert log == [(what, name) for name in "rst" for what in ("start", "get") for _ in range(3)]
    assert not any(name == "u" and len(items) == 2 for items, name, _ in world.started)


def test_an_option_seen_on_a_late_route_only(monkeypatch, capsys):
    """The judging as it was finds it there, route after route; the one of now looks there first when the checks file or LIKELY says so, and else in the
    same order. All say that the option is seen; a route that is wrongly called likely costs one run and changes nothing."""
    names = ["r", "s", "t"]
    for entry, likely, looked in (({}, (), ["r", "s", "t"]), ({}, ("t",), ["t"]), ({}, ("s",), ["s", "r", "t"]),
                                  ({"seen": {"t": {"from": "cd:1+0", "why": "w"}}}, (), ["t"])):
        monkeypatch.setattr(op, "LIKELY", {"g.a": likely})
        world = World({"g.a": {**DRAWS, **entry}, "g.b": DRAWS}, names, {"g.a": {"t"}, "g.b": set(names)})
        row = {"g.a": "on", "g.b": "on"}
        found = op.judge(world, world.checks, WAITS, row, names, [], free)
        assert found == ([("t", found[0][1])] if entry else []), found       # made-up runs of one pass cannot name a moment; the order is what is asked here
        assert list(dict.fromkeys(gets_of(world, row, "g.a")))[:len(looked)] == looked
        assert "so far: g.a=on is seen on t | " in capsys.readouterr().out


def test_a_bad_run_on_the_likely_route_is_said_as_before(monkeypatch):
    """The likely route's run did not pass: the routes are gone through from the first, and what is found is what the order of the test finds."""
    monkeypatch.setattr(op, "LIKELY", {"g.a": ("t",)})
    row, names = {"g.a": "on", "g.b": "on"}, ["r", "s", "t"]
    for shows, bad, says in (((), "t", ["t"]), ((), "st", ["s"]), (("s",), "t", [])):
        world = World({"g.a": DRAWS, "g.b": DRAWS}, names, {"g.a": set(shows), "g.b": set(names)})
        world.bad = {world.at({"g.b": "on"}, n, None) for n in bad}
        assert [name for name, _ in op.judge(world, world.checks, WAITS, row, names, [], free)] == says
        assert world.at({"g.b": "on"}, "t", None) in world.started      # and the run that did not pass was started: side_runs fails the command by its name


class Timed(op.Runner):
    """The tool's own runner and pool; only the game is made up. Counts how many are played at once."""

    def __init__(self, tmp_path, world, jobs, takes=0.02):
        super().__init__(None, None, None, world.routes, tmp_path, jobs)
        self.world, self.takes, self.now, self.most = world, takes, 0, 0

    def home_run(self, row, first, number, less=None, again=False):
        with self.count:
            self.now += 1
            self.most = max(self.most, self.now)
        time.sleep(self.takes)
        with self.count:
            self.now -= 1
        return {first: self.world.get(row, first, less=less)}


@pytest.mark.parametrize("jobs", [1, 3, 6])
def test_never_more_games_at_once_than_jobs(tmp_path, jobs):
    """Six options, three of which have to show nothing, over eight routes, the others seen on the last: with each number of jobs all of them are used, and no more."""
    names = [f"r{i}" for i in range(8)]
    row = {f"g.{k}": "on" for k in "abcdef"}
    checks = {k: {**DRAWS, **({"same": {"on": "w"}} if k in ("g.a", "g.b", "g.c") else {})} for k in row}
    world = World(checks, names, {k: set() if "same" in checks[k] else {"r7"} for k in row})
    runner = Timed(tmp_path, world, jobs)
    for name in names:
        runner.start(row, name)
    op.ahead(runner, checks, row, names, [], free)
    assert op.judge(runner, checks, WAITS, row, names, [], free) == []
    assert runner.most == jobs


def test_a_run_started_early_that_did_not_pass_is_no_pass(tmp_path):
    """Resolution = display is expected to show nothing beside Quality in the test's window, so all its routes are started; the runs then say that the picture
    had another place, it is seen on the first route, and nobody asks for the others. The judging as it was never played them. One did not pass: the row
    is clean as before, and the command fails by that run's name."""
    row = {"graphics.upscaler": "fsr2.3", "graphics.upscaler_quality": "quality", "graphics.resolution": "display"}
    names, off = ["r", "s", "t"], {"graphics.upscaler_quality": "native", "graphics.resolution": "original"}
    world = World({k: DRAWS for k in row}, names, {k: set(names) for k in row})
    less = {k: v for k, v in row.items() if k != "graphics.resolution"}
    world.bad = {world.at(less, "t", None)}
    (tmp_path / "old").mkdir()
    (tmp_path / "new").mkdir()
    said = []
    for folder, (ahead, judge) in (("old", judge_before()), ("new", (op.ahead, op.judge))):
        runner = Timed(tmp_path / folder, world, 2, takes=0)
        runner.off = off
        for name in names:
            runner.start(row, name)
        ahead(runner, world.checks, row, names, [], free)
        said.append((judge(runner, world.checks, WAITS, row, names, [], free), [f"{what} | {name}: {f}" for what, name, f in op.side_runs(runner, [row], names)]))
    assert said == [([], []), ([], ["graphics.upscaler=fsr2.3 graphics.upscaler_quality=quality | t: exit status 3"])]


def test_an_option_that_is_decided_is_named_at_once_and_it_is_no_verdict(tmp_path, monkeypatch, capsys):
    """Through the command: each option of a row has its line before the row's own, and no line of it can be read as a verdict."""
    code, said = command(tmp_path, monkeypatch, capsys, "", [], kinds=THREE)
    lines = said.out.splitlines()
    last = next(i for i, line in enumerate(lines) if line.startswith("optionpairs: ok   g.a=on g.b=on g.c=on |"))
    told = [line for line in lines[:last] if line.startswith("optionpairs: so far: ") and line.endswith(" | g.a=on g.b=on g.c=on")]
    assert code == 0 and [re.sub(r"^optionpairs: so far: (\S+) is seen on r \| (\d) of 3 options of the row looked at, no verdict yet \| .*", r"\1 \2", t) for t in told] == ["g.a=on 1", "g.b=on 2", "g.c=on 3"], told
    assert not any(word in t for t in told for word in ("PASS", "FAIL", "ok  "))


def test_a_run_that_is_cut_off_is_no_pass(tmp_path):
    """The command as make starts it, ended by `timeout` while the games are played: its status is not 0, there is no verdict and no results.json."""
    script = tmp_path / "cut.py"
    script.write_text(f"""import sys, time, pathlib, pytest
sys.path[:0] = [{str(Path(__file__).parent)!r}, {str(ROOT / 'tools/pc')!r}]
import test_optionpairs as t
class Said:
    readouterr = staticmethod(lambda: None)
real = t.op.settled
def slow(*a):
    done = real(*a)
    print('reached', flush=True)
    time.sleep(60)
    return done
t.op.settled = slow
with pytest.MonkeyPatch.context() as patch:
    sys.exit(t.command(pathlib.Path({str(tmp_path / 'run')!r}), patch, Said, '', [], kinds=t.THREE)[0])
""")
    p = subprocess.Popen([sys.executable, str(script)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, cwd=ROOT)
    said = []
    for line in p.stdout:
        said.append(line)
        if line == "reached\n":
            p.terminate()
    assert p.wait(30) != 0 and "reached\n" in said, said
    assert any(line.startswith("optionpairs: so far: ") for line in said) and not any(re.match(r"optionpairs: (ok|PASS|FAIL)", line) for line in said), said
    assert not list((tmp_path / "run").rglob("results.json"))


REAL = "OPTIONPAIRS_REAL"
NOWHERE = ("  controls.crosshair_size:\n    kind: draws only\n    why: how long the arms of that sight are (src/pc/features/aim/crosshair.h, pc_overlay_cross)\n"
           "    seen:\n")
STAYS = "        test: tests/optionpairs_rows.py::text_mashed\n"         # the end of Mash text's entry
PLANTED = {NOWHERE: "      door:\n        from: cd:11+90\n        why: planted\n",
           STAYS: "      drops:\n        from: cd:14+750\n        test: tests/optionpairs_rows.py::drops_last\n"}


HIGH_8X = "graphics.renderer=high,graphics.resolution=8x"
SIXTY = "graphics.frame_rate=60,graphics.renderer=high"
ENLARGED = "graphics.filter=linear,graphics.upscaler=fsr1"       # the original renderer's 320x240 in the test's window: FSR 1 draws
BYPASSED = "graphics.filter=linear,graphics.renderer=high,graphics.resolution=4x,graphics.upscaler=fsr1"       # 1280x960 into the same window: it does not


@pytest.mark.skipif(not os.environ.get(REAL), reason="the real game, minutes a case: `make pc-options-test PLANTED=1` runs it (an MJS job, --game-data), not the merge check")
@pytest.mark.parametrize("mutant,routes,rows,wrong,says", [
    ("memory", ["ruin"], ["graphics.fix_flicker=on"], ["graphics.fix_flicker=on"], ["not as without its drawing options: pass 1200: ", "ram "]),
    (NOWHERE, ["door", "look"], ["controls.crosshair_size=10,controls.scheme=2.0"], [],
     ["door: controls.crosshair_size=10 has to be seen here from cd:11+90 on (`seen` in the checks file: planted): no picture is another one than with controls.scheme=2.0"]),
    (STAYS, ["drops"], ["game.mash_text=on"], ["game.mash_text=on"], ["lay 150, blinked", "want timeout, 300 and twice the countdown"]),
    ("", ["drops"], ["game.long_drops=on"], None, ["optionpairs: PASS: 1 rows over 1 routes, 0 failed"]),
    ("", ["look", "ruin"], ["controls.crosshair_size=10,controls.scheme=2.0", "graphics.fix_flicker=on"], None, ["optionpairs: PASS: 2 rows over 2 routes, 0 failed"]),
    ("alone", ["start"], ["game.play_timer=on"], ["game.play_timer=on"], ["pass 1200: ram"]),
    ("names", ["look", "ruin"], ["controls.scheme=2.0"], ["controls.scheme=2.0"], ["ruin: not as without controls.scheme, which is not used yet: pass ", ": ram "]),
    ("", ["look", "ruin"], ["controls.scheme=2.0"], None, ["optionpairs: PASS: 1 rows over 2 routes, 0 failed"]),
    ("together", ["start"], ["game.play_timer=on", "controls.button_pictures=ybax", "game.play_timer=on,controls.button_pictures=ybax,game.fast_loading=on"], [],
     ["shortest set that fails: controls.button_pictures=ybax game.play_timer=on\n"]),
    ("play", ["field"], ["game.run_and_shoot=on", "game.save_anywhere=on", "game.run_and_shoot=on,game.save_anywhere=on"], [],
     ["shortest set that fails: game.run_and_shoot=on game.save_anywhere=on\n", "game.run_and_shoot: ", "not as without game.save_anywhere, which is not used yet"]),
    # m7-pairsdist20afix1 (these need the program with the High resolution renderer: VK=1): the scale a row is really shown at, and FSR 1's two cases
    pytest.param("room", ["door"], [HIGH_8X], [], ["shown at 3x, drawn 1 times larger", "not at 8x, drawn 1 times larger, as graphics.renderer=high graphics.resolution=8x"], id="room-8x-drawn-at-3x"),
    pytest.param("room", ["door"], [HIGH_8X.replace("8x", "3x")], None, ["optionpairs: PASS: 1 rows over 1 routes, 0 failed"], id="room-true-3x"),
    pytest.param("", ["door"], [HIGH_8X], None, ["optionpairs: PASS: 1 rows over 1 routes, 0 failed"], id="shown-true-8x"),
    pytest.param("plain", ["door"], [ENLARGED], [], ["graphics.filter=linear has to show nothing beside graphics.upscaler=fsr1 (`hidden` in the checks file), and does"], id="plain-filter-seen-beside-fsr1"),
    pytest.param("", ["door"], [ENLARGED], None, ["optionpairs: PASS: 1 rows over 1 routes, 0 failed"], id="shown-fsr1-enlarges"),
    pytest.param("sharp", ["door"], [BYPASSED], [], ["so nothing shows that graphics.filter ran"], id="sharp-filter-not-drawn-where-fsr1-is-bypassed"),
    pytest.param("", ["door"], [BYPASSED], None, ["optionpairs: PASS: 1 rows over 1 routes, 0 failed"], id="shown-fsr1-bypassed"),
    # the same fault in the row of Filter alone, on the original renderer (the reviewer's question "can a missing effect still pass?", tried
    # in MJS 261227-123115-a8fa26: there the window was made sharp at the first pass only, and the row passed; in 261227-140512-ce09ef it was
    # made sharp at its opening, the frontend asked for the smooth filter right after, and the row passed again: the mutant now wraps the request)
    pytest.param("sharp", ["door"], ["graphics.filter=linear"], ["graphics.filter=linear"], ["so nothing shows that graphics.filter ran"], id="sharp-filter-alone-never-drawn"),
    pytest.param("", ["door"], ["graphics.filter=linear"], None, ["optionpairs: PASS: 1 rows over 1 routes, 0 failed"], id="shown-filter-alone"),
    # m7-pairsjoin20a: Pause in background (pbp-input's row) has to run as off in the test's runs (`same` in its entry): a picture that differs is found
    pytest.param("background", ["door"], ["game.pause_background=on"], ["game.pause_background=on"],
                 ["game.pause_background=on has to be as ", " here (`same` in the checks file), and is not"], id="background-pause-shows-in-a-run"),
    pytest.param("", ["door"], ["game.pause_background=on"], None, ["optionpairs: PASS: 1 rows over 1 routes, 0 failed"], id="shown-pause-alone"),
    # m7-pairsjoin20afix1: 60 FPS whose pictures in between are never drawn; the finished passes still come earlier, so only their count shows it
    pytest.param("halfway", ["door"], [SIXTY], [], ["GAP: no picture in between two passes came to the window on any route, so nothing shows that graphics.frame_rate=60 drew one"], id="halfway-60-without-pictures-in-between"),
    pytest.param("", ["door"], [SIXTY], None, ["optionpairs: PASS: 1 rows over 1 routes, 0 failed"], id="shown-60"),
    # m7-fin20c1a: the focus taken from a game while Cross is down, as a neighbour on the same screen did: said by name, and not blamed on the option
    pytest.param("focus", ["arrival"], ["graphics.renderer=high"], ["graphics.renderer=high"], ["GAP: the window lost the focus at pass 2445"], id="focus-taken-by-another-game"),
    # m7-fin20c1a: the pointer of the screen moves before the Options screen opens: left out, and the row passes; let through, and it is group C1's failure
    pytest.param("pointer", ["start"], ["graphics.renderer=high,graphics.upscaler=fsr2.3,graphics.upscaler_quality=quality"], None, ["events of the screen's mouse or keyboard left out", "optionpairs: PASS: 1 rows over 1 routes, 0 failed"], id="shown-pointer-left-out"),
    pytest.param("mouse", ["start"], ["graphics.renderer=high,graphics.upscaler=fsr2.3,graphics.upscaler_quality=quality"], ["graphics.renderer=high,graphics.upscaler=fsr2.3,graphics.upscaler_quality=quality"], ["graphics.upscaler_quality=quality has to show nothing at graphics.resolution=original"], id="mouse-let-through")])
def test_wrong_options_are_found(tmp_path, mutant, routes, rows, wrong, says):
    """In the real game. Each option of a pair is right alone, and the two together are not; Fix flicker writes a byte of the game's memory; an entry
    says that the sight is seen on a route where no mouse aims (the entry's text, with one route more, in place of a mutant); and, the control, the same
    rows with nothing planted pass (on `look`, where the mouse aims, and `ruin`, the route on which Fix flicker changes a picture). With scheme 2.0 a letter
    of a message stands a line lower (`names`: a field the names of keys do not write, so the memory is another one), and the control: the scheme alone passes on `look` and `ruin` (`ruin`, whose talk names keys, and `look`, where the mouse turns him: on `ruin` alone the scheme's
    run is as the one with everything off on every pass once the names are judged as written, which the tool rightly calls a gap). An entry says that
    Mash text makes the drops of the route `drops` last longer (the test of Drops last longer, on drops that last as ever); the row of Drops last longer itself passes there. `wrong`: the rows of one option that fail; None: no row fails."""
    assert (ROOT / "build/pc/pc_game").is_file() and (ROOT / "disks/us/MEGAMAN_LEGENDS.chd").is_file(), "asked for, and there is no program or no disc image"
    subprocess.run(["ninja", "-f", "build/pc/build.ninja", "build/pc/pc_game"], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)      # not an old one
    how = ["--mutant", mutant] if mutant and mutant not in PLANTED else []
    if mutant in PLANTED:
        text = op.CHECKS.read_text()
        assert text.count(mutant) == 1
        (tmp_path / "checks.yaml").write_text(text.replace(mutant, mutant + PLANTED[mutant]))
        how = ["--checks", str(tmp_path / "checks.yaml")]
    how += ["--high"] if any("graphics.renderer=high" in row for row in rows) else []
    p = subprocess.run([sys.executable, "tools/pc/optionpairs.py", *how, "--routes", *routes, "--only", *rows], cwd=ROOT, capture_output=True,
                       text=True, timeout=3600)     # a row with the renderer on the processor's driver: 1676 s measured (MJS 261227-140512-ce09ef), over 1800 s beside three others (261227-150541-6c7f12)
    assert p.returncode == (wrong is not None), p.stdout + p.stderr
    for row in rows:
        shown = " ".join(sorted(row.split(",")))
        assert f"{'FAIL' if wrong is not None and (row in wrong or ',' in row) else 'ok  '} {shown} |" in p.stdout, p.stdout
    assert all(s in p.stdout for s in says), p.stdout


# --- m7-pairsdist20a: a player's defaults are no longer "off"; a row starts from the off values, and the defaults are a row ------------------

def test_the_off_values_are_the_recorders_and_the_defaults_are_what_differs():
    text = "optionpairs: off g.a off\noptionpairs: off g.act -\noptionpairs: off g.r 5\ng.a\toff|on\ton\tGame\tL\tnow\t-\ng.r\t1..10\t5\tGame\tR\tnow\t-\ng.act\t-\t-\tGame\tA\tnow\t-"
    off, table = op.said_off(text)
    assert off == {"g.a": "off", "g.act": "-", "g.r": "5"} and table.splitlines()[0].startswith("g.a\t") and "optionpairs: off" not in table
    options, _ = op.listed(table)
    assert options[0] == ("g.a", ["off", "on"], "on", "-")       # the program's list has the player's default
    based, player = op.baseline(options, off)
    assert based == [("g.a", ["off", "on"], "off", "-"), ("g.r", ["1", "5", "10"], "5", "-")] and player == {"g.a": "on"}
    with pytest.raises(op.SetupError, match="twice"):
        op.said_off(text + "\noptionpairs: off g.a on")
    # planted: the recorder leaves an option out, names one the list does not have, or an off value the row is not run with
    for wrong, says in (({"g.a": "off", "g.act": "-"}, "g.r"), ({**off, "g.x": "off"}, "g.x"), ({**off, "g.a": "maybe"}, "'maybe' is not one of the values"),
                        ({**off, "g.r": "3"}, "'3' is not one of the values"), ({}, "g.a")):
        with pytest.raises(op.SetupError, match=says):
            op.baseline(options, wrong)


def test_the_row_of_the_defaults_brings_what_they_need_and_names_what_is_greyed():
    needs, _ = op.usable(OPTIONS, ask)
    assert op.defaults_row({}, needs, ask) == ({}, {})
    assert op.defaults_row({"g.c": "on", "g.e": "10"}, needs, ask) == ({"g.b": "y", "g.c": "on", "g.e": "10"}, {})
    row, left = op.defaults_row({"g.a": "on", "g.d": "on"}, needs, ask)       # d is in no build
    assert row == {"g.a": "on"} and list(left) == ["g.d=on, a player's default"]
    needs["g.b", "z"] = {}
    row, left = op.defaults_row({"g.b": "z", "g.a": "on"}, needs, ask)        # a is greyed beside z: it reads as off there
    assert row == {"g.b": "z"} and left == {"g.a=on, a player's default, beside the other defaults": "Not with z"}


def test_the_defaults_are_a_row_and_every_other_option_is_written_off(tmp_path, monkeypatch, capsys):
    """g.b and g.c are on for a player: the row of the defaults is judged as a row; in each run's settings file every option the row does not set is off."""
    code, said = command(tmp_path, monkeypatch, capsys, "player", [], kinds=THREE)
    assert code == 0 and "rows: everything off, the defaults, 3 alone" in said.out and "row 1: g.b=on g.c=on (the defaults)" in said.out, said
    assert "ok   g.b=on g.c=on | changes time |" in said.out
    assert "row 0: everything off" in said.out and "ok   everything off | - |" in said.out
    files = {p.read_text().split("[options]\n")[1] for p in tmp_path.glob("build/pc/optionpairs/run-*/run*/home/.config/mml-pc/config-2.0.ini")}
    assert "g.a=off\ng.b=off\ng.c=off\n" in files and "g.a=off\ng.b=on\ng.c=on\n" in files and all(f.count("=") == 3 for f in files), files
    code, said = command(tmp_path / "two", monkeypatch, capsys, "", [], kinds=THREE)      # the twin: nothing is on for a player, no such row
    assert code == 0 and "the defaults," not in said.out and "(the defaults)" not in said.out.replace("row 0: everything off (the defaults)", "") and "rows: everything off, 3 alone" in said.out, said


def test_a_program_that_does_not_say_what_is_off_stops(tmp_path, monkeypatch, capsys):
    code, said = command(tmp_path, monkeypatch, capsys, "no off", [], kinds=THREE)
    assert code == 2 and "the recorder's off values are not those of the options of --list-options: ['g.a']" in said.err, said


def test_a_default_that_stays_in_force_is_found(tmp_path):
    """Planted: the settings file says g.b=off, and the program runs with its default, on. The twin: the same program without the fault."""
    for mode, found in (("stays on", ["g.b=off (off) in the settings file, but the game has ('on', 'on'), at the end ('on', 'on')"]), ("", [])):
        folder = tmp_path / (mode or "good")
        folder.mkdir()
        runner = one_run(folder, mode)
        runner.program, runner.keys, runner.off = stand_in(folder, mode, ("g.a", "g.b")), ["g.a", "g.b"], {"g.a": "off", "g.b": "off"}
        assert runner.get({"g.a": "on"}, "r")["found"] == found
        assert (folder / "work/run0/home/.config/mml-pc/config-2.0.ini").read_text().endswith("[options]\ng.a=on\ng.b=off\n")


@pytest.mark.parametrize("mode,row,says", [
    ("", "high", None), ("not vulkan", "high", "graphics.renderer=high in the row, but the program never said `pc_game: renderer=vulkan (DEVICE)`"),
    ("fell back", "high", "the renderer gave up"), ("window again", "high", "the renderer gave up: pc_game: Vulkan: device lost; started again on llvmpipe"),
    ("vulkan unasked", "original", "the High resolution renderer ran, and the row does not ask for it"), ("", "original", None)])
def test_a_row_with_the_high_resolution_renderer_really_ran_on_it(tmp_path, mode, row, says):
    """The stored value alone proves nothing: the program keeps `high` in the settings when the device cannot start, and draws with the original.
    The value's name is the table's own (option_table.c), read here from the source and not from the tool."""
    names = re.search(r"static const PcOptionValue renderers\[\] = \{\{\.name = \"(\w+)\".*?\{\.name = \"(\w+)\"", (ROOT / "src/pc/features/options/option_table.c").read_text())
    assert names and names.groups() == ("original", "high") == ("original", op.HIGH)
    found = high_run(tmp_path, mode, row)
    assert any(says in f for f in found) if says else found == [], found


GRAPHICS = {"g.a": "off", "graphics.renderer": "original", "graphics.resolution": "original", "graphics.smooth_edges": "off", "graphics.frame_rate": "30"}


def high_run(tmp_path, mode, row="high", **more):
    """The findings of one run of a row with the renderer `row`; `more`: resolution=, smooth_edges=."""
    runner = one_run(tmp_path, mode)
    runner.program, runner.keys, runner.off = stand_in(tmp_path, mode, tuple(GRAPHICS)), list(GRAPHICS), dict(GRAPHICS)
    runner.one_screen = True        # the devices are looked at here; test_every_game_of_a_card_run_has_a_screen_to_itself has the screens
    return runner.get({"g.a": "on", "graphics.renderer": row, **{f"graphics.{k}": v for k, v in more.items()}}, "r")["found"]


def test_a_row_at_60_has_to_show_a_picture_in_between_on_some_route(tmp_path):
    """m7-pairsjoin20afix1. At 60 the finished passes come earlier too, so other pictures than at 30 do not show that one in between was drawn: the
    recorder counts them. The count of a run at 60, of one at 30, and of one at 60 that drew none (planted), then what the row's judge says of them."""
    row, counts = {"g.a": "on", "graphics.renderer": "high", "graphics.frame_rate": "60"}, {}
    for mode, asked in (("", row), ("none between", row), ("at 30", {**row, "graphics.frame_rate": "30"})):
        folder = tmp_path / (mode or "good").replace(" ", "")
        folder.mkdir()
        runner = one_run(folder, mode)
        runner.program, runner.keys, runner.off = stand_in(folder, mode, tuple(GRAPHICS)), list(GRAPHICS), dict(GRAPHICS)
        run = runner.get(asked, "r")
        assert run["found"] == [], (mode, run["found"])
        counts[mode] = run["between"]
        assert bool(op.none_between(runner, asked, ["r"])) == (mode == "none between"), mode
    assert counts == {"": 7, "none between": 0, "at 30": 0}
    draws = {k: {"kind": "draws only"} for k in ("graphics.frame_rate", "graphics.renderer")}
    sixty = {"graphics.frame_rate": "60", "graphics.renderer": "high"}

    def said(first, second):
        both = "aphics.frame_rate_aphics.renderer"
        runs = Runs(**{"none": made(), "aphics.renderer": made(pictures="p1"), "aphics.frame_rate": made(pictures="p3"),
                       f"{both}@r": {**made(pictures="p2"), **first}, f"{both}@s": {**made(pictures="p2"), **second}})
        runs.routes = {"r": ROUTES["r"], "s": ROUTES["r"]}
        return op.judge(runs, draws, WAITS, sixty, ["r", "s"], [], free)
    none = [("all", "GAP: no picture in between two passes came to the window on any route, so nothing shows that graphics.frame_rate=60 drew one")]
    assert said({"between": 3}, {"between": 0}) == []       # a route without one of its own (a menu) beside one with
    assert said({"between": 0}, {"between": 0}) == said({}, {}) == none


@pytest.mark.parametrize("mode,says", [
    ("card", None), ("card other", "not on the card: draws on Another Card, not Some Card"), ("card cpu window", "shows on llvmpipe (LLVM 20), not Some Card"),
    ("card no window", "0 lines of the window's device, not 1"), ("card fallback", "1 falls back to the original renderer"),
    ("", "draws on llvmpipe, not Some Card")])
def test_in_a_card_run_a_row_with_the_renderer_is_drawn_and_shown_on_the_card(tmp_path, monkeypatch, mode, says):
    """Inside tools/pc/gpu_run.py (its three variables): the window goes to the hidden screen, and the run is judged by gpu_run's own rule and
    written to its ledger, which its last line is made from. The card's name here is not one the stand-in knows by itself."""
    ledger = tmp_path / "ledger"
    for k, v in ((gpu_run.CARD, "Some Card"), (gpu_run.SCREEN, ":77"), (gpu_run.LEDGER, str(ledger))):
        monkeypatch.setenv(k, v)
    monkeypatch.setenv("DISPLAY", ":0")
    monkeypatch.delenv(gpu_run.PLANT, raising=False)
    found = high_run(tmp_path, mode)
    assert any(says in f for f in found) if says else found == [], found
    rows = [json.loads(line) for line in ledger.read_text().splitlines()]
    assert len(rows) == 1 and rows[0]["game"] and bool(rows[0]["problems"]) == bool(says) and rows[0]["run"].startswith("optionpairs r "), rows
    assert gpu_run.verdict(ledger, 0, ["the run"])[0] == (1 if says else 0)
    if mode.startswith("card"):
        assert (tmp_path / "screen").read_text() == "x11 :77 0"


@pytest.mark.parametrize("how,says", [
    ("own", None), ("one screen", None), ("no manager", None), ("screen fails", "GAP: the run stopped: CardError: no hidden screen"),
    ("manager fails", "GAP: the run stopped: CardError: no window manager"), ("screen ends", "GAP: its hidden screen ended"),
    ("manager ends", "GAP: its window manager ended"), ("size unknown", "GAP: the run stopped: CardError: no screen of its own")])
def test_every_game_of_a_card_run_has_a_screen_to_itself(tmp_path, monkeypatch, how, says):
    """m7-fin20c1a: on one screen a game that opens its window takes the focus of another, whose keys go up. Two runs side by side get two
    screens of the card run's size, each with its window manager, that are gone when the run is; --one-screen, the fault kept to be shown, gets none."""
    bin_, seen = tmp_path / "bin", tmp_path / "seen"
    bin_.mkdir()
    seen.mkdir()
    end = {"screen": "sleep 0.2" if how == "screen ends" else "exec sleep 60", "manager": "sleep 0.2" if how == "manager ends" else "exec sleep 60"}
    (bin_ / "Xvfb").write_text("#!/bin/bash\n" + ("exit 1\n" if how == "screen fails" else f'echo "$*" >{seen}/screen.$$; echo $$ >&$2; {end["screen"]}\n'))
    (bin_ / "openbox").write_text("#!/bin/bash\n" + ("exit 1\n" if how == "manager fails" else f'echo $DISPLAY >{seen}/manager.$$; eval "$3"; {end["manager"]}\n'))
    for f in bin_.iterdir():
        f.chmod(0o755)
    monkeypatch.setenv("PATH", f"{bin_}:{os.environ['PATH']}")
    for k, v in ((gpu_run.CARD, "Some Card"), (gpu_run.SCREEN, ":77"), (gpu_run.LEDGER, str(tmp_path / "ledger")), (gpu_run.SCREEN_SIZE, "1024x768"),
                 (gpu_run.MANAGED, "0" if how == "no manager" else "1")):
        monkeypatch.setenv(k, v)
    monkeypatch.delenv(gpu_run.PLANT, raising=False)
    if how == "size unknown":
        monkeypatch.delenv(gpu_run.SCREEN_SIZE)
    runner = one_run(tmp_path, "card slow" if how.endswith("ends") else "card")
    runner.pool, runner.one_screen = ThreadPoolExecutor(2), how == "one screen"
    runner.program, runner.keys, runner.off = stand_in(tmp_path, "card slow" if how.endswith("ends") else "card", tuple(GRAPHICS)), list(GRAPHICS), dict(GRAPHICS)
    row = {"g.a": "on", "graphics.renderer": "high"}
    runner.start(row, "r")
    runner.start(row, "r", again=True)
    found = [runner.get(row, "r", again=again)["found"] for again in (False, True)]
    assert all(any(says in f for f in one) if says else one == [] for one in found), found
    screens = {p.name.split(".")[1]: p.read_text() for p in seen.glob("screen.*")}
    managed = sorted(p.read_text().strip() for p in seen.glob("manager.*"))
    if how in ("own", "no manager"):
        assert len(screens) == 2 and all("-screen 0 1024x768x24" in s for s in screens.values()), screens
        assert managed == ([] if how == "no manager" else sorted(f":{n}" for n in screens))
        assert (tmp_path / "screen").read_text().split()[1] in {f":{n}" for n in screens}
        assert not any(Path(f"/proc/{n}").exists() for n in screens)        # and both are stopped
    if how == "one screen":
        assert not screens and not managed and (tmp_path / "screen").read_text() == "x11 :77 0"


def test_a_row_without_the_renderer_is_no_card_run_and_keeps_its_screen(tmp_path, monkeypatch):
    """The nearest cases that stay as they were: in a card run a row on the original renderer is not judged and has no window on the hidden screen;
    outside a card run a row with the renderer keeps SDL's offscreen driver and writes no ledger."""
    ledger = tmp_path / "ledger"
    monkeypatch.setenv("DISPLAY", ":0")
    for k in (gpu_run.CARD, gpu_run.PLANT, "MJS_GPU"):
        monkeypatch.delenv(k, raising=False)
    one = tmp_path / "one"
    one.mkdir()
    assert high_run(one, "card") == [] and (one / "screen").read_text() == "offscreen :0 0" and not ledger.exists()
    for k, v in ((gpu_run.CARD, "Some Card"), (gpu_run.SCREEN, ":77"), (gpu_run.LEDGER, str(ledger))):
        monkeypatch.setenv(k, v)
    two = tmp_path / "two"
    two.mkdir()
    assert high_run(two, "", "original") == [] and not ledger.exists()
    asked = (two / "asked").read_text()
    assert "--window" not in asked.split()


def test_a_gpu_job_without_the_cards_runner_refuses_the_renderers_rows(tmp_path, monkeypatch):
    """`tools/mjs/run.py --gpu ... -- optionpairs.py` without gpu_run.py: nobody checks the devices, so the row is no pass."""
    monkeypatch.setenv("MJS_GPU", "1")
    monkeypatch.delenv(gpu_run.CARD, raising=False)
    assert any("outside tools/pc/gpu_run.py" in f for f in high_run(tmp_path, "card"))


# --- m7-pairsdist20a: Drops last longer on the route `drops` -----------------------------------------------------------------------------------------

def test_every_run_has_a_trace_of_its_drops_and_a_spray_is_a_hand(tmp_path):
    runner = one_run(tmp_path, "")
    run = runner.get({}, "r")
    asked = (tmp_path / "asked").read_text().split()
    assert asked[asked.index("--drop-trace") + 1] == str(run["drops"]) == str(tmp_path / "work/run0/r.droptrace")
    assert op.HAND.fullmatch("cd:14+600 spray 100010,300 1") and op.HAND.fullmatch("+4 spray 100010,-300 1")
    assert not op.HAND.fullmatch("cd:14+600 spray 100010 1") and not op.HAND.fullmatch("cd:14+600 spray 10001g,300 1")
    hands = (ROOT / op.load_routes()[1]["drops"]["hands"]).read_text().splitlines()
    assert [h.split()[1] for h in hands if not h.startswith("#")] == ["key", "spray"]


def lying(folder, name, drops, n=700, cut=False, held=()):
    """A run with its trace: drops [(slot, first pass, passes falling, passes lying, the countdown rand() gave, passes blinking)], sampled at the top of
    each pass as pc_game --drop-trace does; `held`: passes in which nothing moves (START is open)."""
    lines, age = [], {}
    for number in range(1, n + 1):
        items = []
        for slot, first, fall, wait, countdown, blink in drops:
            if number >= first and number not in held:
                age[slot] = age.get(slot, -1) + 1
            t = age.get(slot)
            if t is None or t > fall + wait + blink:
                continue
            state, timer = (1, 0) if t < fall else (2, (wait - (t - fall) - 1) % 150 + 1) if t < fall + wait else (4, 0) if t == fall + wait + blink else \
                (3, countdown if t == fall + wait else blink - (t - fall - wait))
            items.append(f" {slot}:2:1:{state}:{timer}:{t % 2}")
        if items:
            lines.append(f"pass {number} vb {2 * number} use {len(items)} full 0 gave 0 mode 3.0 scene 0 drops {len(items)}:{''.join(items)}")
    (folder / name).write_text("\n".join(lines + ([] if cut else [f"end passes {n} high 2 at 30 full 0 gave 0"])) + "\n")
    return folder / name


def lies(tmp_path, name, drops, change=(), n=700, differs=True, **how):
    """A run of `n` passes with these drops; its memory is another one after pass 180 (the pass that ends the first wait of 150 after a rest at 31)."""
    passes = [{**STATE, "pass": str(i), "ram": "r1" if differs and i > 180 else STATE["ram"], **dict(change).get(i, {})} for i in range(1, n + 1)]
    return {"passes": passes, "drops": lying(tmp_path, name, drops, n, **how)}


OFF_DROPS = [(3, 20, 11, 150, 31, 31), (7, 20, 14, 150, 36, 36)]
ON_DROPS = [(3, 20, 11, 300, 31, 62), (7, 20, 14, 300, 36, 72)]


def test_a_case_names_the_options_of_its_row_that_draw_only():
    """What `played` hands a row's test: the names of the row's options that the run it is compared with does not have."""
    import types
    runner = types.SimpleNamespace(routes={"drops": {}})
    plain = {"game.long_drops": "on", "game.mash_text": "on"}
    case = lambda row: op.Case(runner, row, "game.long_drops", "drops", {}, {}, {}, plain)  # noqa: E731
    assert case({**plain, "graphics.display": "fullscreen", "graphics.filter": "linear"}).drawn == ["graphics.display", "graphics.filter"]
    assert case(plain).drawn == []


def test_drops_that_last_longer(tmp_path):
    off = lies(tmp_path, "off", OFF_DROPS, differs=False)
    said = lambda name, drops=ON_DROPS, ref=off, **how: rows.drops_last(Row(lies(tmp_path, name, drops, **how), ref))  # noqa: E731
    assert said("good") == []
    # planted: the option does nothing; one drop lies as long as without it; the blink is not doubled; rand() gave it another number
    assert said("as off", OFF_DROPS)[0].startswith("the drop of slot 3: timeout, lay 150, blinked 31 (countdown 31); want timeout, 300 and twice the countdown 31")
    assert said("one", [ON_DROPS[0], OFF_DROPS[1]]) == ["the drop of slot 7: timeout, lay 150, blinked 36 (countdown 36); want timeout, 300 and twice the countdown 36 it has without the option"]
    assert "lay 300, blinked 31 (countdown 31)" in said("blink", [(3, 20, 11, 300, 31, 31), ON_DROPS[1]])[0]
    assert "blinked 64 (countdown 32); want timeout, 300 and twice the countdown 31" in said("luck", [(3, 20, 11, 300, 32, 64), ON_DROPS[1]])[0]
    assert "lay 299" in said("short", [(3, 20, 11, 299, 31, 62), ON_DROPS[1]])[0]
    # another slot, a later fall, a drop more or fewer: not the same drops
    for name, drops in (("slot", [(4, 20, 11, 300, 31, 62), ON_DROPS[1]]), ("late", [(3, 21, 11, 300, 31, 62), ON_DROPS[1]]), ("fall", [(3, 20, 12, 300, 31, 62), ON_DROPS[1]]),
                        ("fewer", ON_DROPS[:1]), ("more", [*ON_DROPS, (9, 20, 11, 300, 31, 62)])):
        assert said(name, drops)[0].startswith("the drops are other ones than without the option"), name
    # the run still open at the end, a drop that is taken away (the trace ends before it is freed)
    assert "the drop of slot 7: open" in " ".join(said("open", n=380))
    # something else of the game changes: before the first wait ends anything counts, after it all but memory, scratchpad and pictures
    assert said("early", change={180: {"ram": "x"}}) == ["pass 180 (up to pass 180, which ends the first wait): ram 00000000000000a1 -> x"]
    assert said("pictures early", change={100: {"pictures": "x"}})[0].startswith("pass 100 (up to pass 180")
    # a row with an option that draws only is compared with a run without it: its pictures say nothing (the real row 53: Drops last longer beside
    # full screen, pass 1, MJS 261226-120302-22503a), everything else before the first wait still counts, and a row without such an option keeps the rule
    full = lambda name, **change: rows.drops_last(Row(lies(tmp_path, name, ON_DROPS, change={1: change}), off, drawn=["graphics.display"]))  # noqa: E731
    assert full("full screen", pictures="c27bc5d4a2768436") == []
    assert full("full screen memory", pictures="x", ram="x") == ["pass 1 (up to pass 180, which ends the first wait): ram 00000000000000a1 -> x"]
    assert full("full screen place", x="9")[0].startswith("pass 1 (up to pass 180, which ends the first wait): x ")
    assert said("windowed", change={1: {"pictures": "c27bc5d4a2768436"}})[0].startswith("pass 1 (up to pass 180, which ends the first wait): pictures ")
    assert said("rand", change={400: {"rand_calls": "13"}}) == ["pass 400 (after pass 180, which ends the first wait): rand_calls 12 -> 13"]
    assert said("place", change={181: {"x": "9"}}) == ["pass 181 (after pass 180, which ends the first wait): x 1055 -> 9"]
    assert said("late pictures", change={400: {"pictures": "x", "pad": "y"}}) == []
    assert said("same memory", differs=False) == ["the memory is the same on every pass after pass 180, so no drop's record shows the longer time"]
    assert said("passes", n=701)[0] == "701 passes, not 700"
    # nothing to judge: no drop, a trace that is cut or missing, a route whose drops do not run out their time without the option
    assert said("none", [])[0].startswith("GAP: 0 drops with the option, 2 without")
    assert said("no off", ref=lies(tmp_path, "empty", [], differs=False))[0].startswith("GAP: 2 drops with the option, 0 without")
    assert said("cut", cut=True)[0].startswith("GAP: a trace of the drops cannot be read:") and "no closing line" in said("cut2", cut=True)[0]
    gone = lies(tmp_path, "gone", ON_DROPS)
    gone["drops"].unlink()
    assert rows.drops_last(Row(gone, off))[0].startswith("GAP: a trace of the drops cannot be read:")
    held = lies(tmp_path, "held off", OFF_DROPS, differs=False, held=range(100, 110))
    assert "GAP: without the option the drop of slot 3 is not one that ran out its time: timeout, lay 150, blinked 31 (countdown 31), stood still 10" in \
        rows.drops_last(Row(lies(tmp_path, "held", ON_DROPS, held=range(100, 110)), held))[0]


# --- m7-pairsdist20afix1: a pair is dropped only after other settings were tried; the scale and the effect a row was really shown with -----------

STEADY = [("r.renderer", ["original", "high"], "original", "-"), ("r.resolution", ["original", "display", "2x", "8x"], "original", "Needs high"),
          ("r.smooth", ["off", "on"], "off", "Needs high"), ("r.steady", ["off", "on"], "off", "Needs high"), ("r.other", ["off", "on"], "off", "-")]


def steady_ask(row, window=3):
    """The program's rules of the four options, written here from docs/pc-port.md and not from the tool: all need the High resolution renderer;
    Smooth edges not at 8x; Steady models where scale times Smooth edges' factor is at least 2 (display: the scale of the test's window)."""
    full = {**{k: d for k, _, d, _ in STEADY}, **row}
    high = full["r.renderer"] == "high"
    no = {k: "Needs the High resolution renderer" for k in ("r.resolution", "r.smooth", "r.steady") if not high and full[k] != {"r.resolution": "original"}.get(k, "off")}
    scale = {"original": 1, "display": window, "2x": 2, "8x": 8}[full["r.resolution"]] if high else 1
    if high and full["r.smooth"] == "on" and scale == 8:
        no["r.smooth"] = "Not at 8x"
    if high and full["r.steady"] == "on" and scale * (2 if full["r.smooth"] == "on" and "r.smooth" not in no else 1) < 2:
        no["r.steady"] = "Needs a larger picture"
    return no


def all_rows(needs, rows):
    return [{}, *({**more, k: v} for (k, v), more in needs.items()), *rows]


def test_a_pair_that_another_setting_makes_possible_is_in_a_row():
    """Review finding 1: Steady models with Resolution = original is greyed beside the renderer alone, and works once Smooth edges draws twice as
    large; Resolution = display beside Steady models works at the test's window. Both pairs were dropped as "never together". The refusal that is
    one stays: Smooth edges at 8x."""
    needs, greyed = op.usable(STEADY, steady_ask)
    assert not greyed
    rows, never = op.cover(STEADY, needs, steady_ask)
    held = set()
    for row in all_rows(needs, rows):
        full = {**{k: d for k, _, d, _ in STEADY}, **row}
        held |= {frozenset(p) for p in itertools.combinations([(k, v) for k, v in full.items() if k not in steady_ask(full)], 2)}
    for pair in ({("r.resolution", "original"), ("r.steady", "on")}, {("r.resolution", "display"), ("r.steady", "on")}):
        assert frozenset(pair) in held and frozenset(pair) not in never, pair
    assert any(r.get("r.steady") == "on" and r.get("r.smooth") == "on" and r.get("r.resolution", "original") == "original" for r in rows)
    eight = frozenset({("r.resolution", "8x"), ("r.smooth", "on")})
    assert eight in never and eight not in held and never[eight].startswith("Not at 8x (") and "settings tried" in never[eight]
    # counted here by the program's rule alone, over every setting of the five options: a pair in no row is one no setting holds
    reachable = set()
    for values in itertools.product(*(v for _, v, _, _ in STEADY)):
        full = dict(zip((k for k, *_ in STEADY), values))
        reachable |= {frozenset(p) for p in itertools.combinations([(k, v) for k, v in full.items() if k not in steady_ask(full)], 2)}
    assert reachable == held and not (set(never) & reachable)


def test_a_pair_no_setting_reaches_is_still_named_and_one_that_needs_two_more_options_is_too():
    """The limit of the search: one other option at a time (with what that one needs). At a window whose scale is 1 `display` beside Steady models
    needs Smooth edges, which is found; a pair that only two further options together would make possible is named as never together, with the count
    of settings that were tried, and is not silently out of the list."""
    small = lambda row: steady_ask(row, window=1)  # noqa: E731
    needs, _ = op.usable(STEADY, small)
    rows, never = op.cover(STEADY, needs, small)
    assert frozenset({("r.resolution", "display"), ("r.steady", "on")}) not in never
    assert any(r.get("r.resolution") == "display" and r.get("r.steady") == "on" and r.get("r.smooth") == "on" for r in rows)

    def two(row):       # c works beside a only when d and e are both on
        full = {"g.a": "off", "g.c": "off", "g.d": "off", "g.e": "off", **row}
        return {"g.c": "Not yet"} if full["g.c"] == "on" and full["g.a"] == "on" and not (full["g.d"] == full["g.e"] == "on") else {}
    options = [(k, ["off", "on"], "off", "-") for k in ("g.a", "g.c", "g.d", "g.e")]
    needs, _ = op.usable(options, two)
    rows, never = op.cover(options, needs, two)
    pair = frozenset({("g.a", "on"), ("g.c", "on")})
    # the full row (everything on) holds the pair here, so it is found; with a third condition that the full row breaks it is named
    assert pair not in never and any(r == {"g.a": "on", "g.c": "on", "g.d": "on", "g.e": "on"} for r in rows)


def test_the_scale_of_the_window_is_the_programs_rule():
    """`fits` against render_scale.c's own numbers and rule, read from the source: a change there is known before a run."""
    source = (ROOT / "src/pc/features/render_scale.c").read_text()
    header = (ROOT / "src/pc/features/render_scale.h").read_text()
    assert (int(re.search(r"#define PICTURE_W (\d+)", source)[1]), int(re.search(r"#define PICTURE_H (\d+)", source)[1])) == op.PICTURE == (320, 240)
    assert int(re.search(r"#define PC_RENDER_SCALE_MAX (\d+)", header)[1]) == op.LARGEST == 8
    assert "int across = (int)((w + PICTURE_W - 1) / PICTURE_W), down = (int)((h + PICTURE_H - 1) / PICTURE_H), scale = across > down ? across : down;" in source
    for (w, h), scale in {(666, 500): 3, (960, 720): 3, (961, 720): 4, (960, 721): 4, (1024, 768): 4, (320, 240): 1, (321, 240): 2, (1, 1): 1,
                          (2560, 1920): 8, (3840, 2160): 8, (2561, 1920): 8, (640, 480): 2}.items():
        assert op.fits(w, h) == scale, (w, h)
    assert "#define WINDOW_W 960" in (ROOT / "tools/pc/optionpairs_observer.c").read_text()


@pytest.mark.parametrize("mode,more,says", [
    ("", dict(resolution="8x"), None), ("", dict(resolution="3x"), None), ("shown low", dict(resolution="3x"), None), ("shown low", dict(resolution="2x"), None),
    ("shown low", dict(resolution="8x"), "shown at 3x, drawn 1 times larger (picture 1, after pass 1: 960x720 into 666x500 of the window), not at 8x, drawn 1 times "
                                         "larger, as graphics.renderer=high graphics.resolution=8x graphics.smooth_edges=off say"),
    ("shown low", dict(resolution="4x"), "shown at 3x"), ("shown memory", dict(resolution="8x"), "shown from memory at the original size, drawn 1 times larger"),
    ("shown memory", dict(), "shown from memory at the original size"), ("", dict(), None), ("", dict(resolution="original"), None),
    ("", dict(resolution="display"), None), ("shown high", dict(resolution="display"), "shown at 2x, drawn 1 times larger (picture 1, after pass 1: 640x480 into 666x500 of the window), not at 3x"),
    ("shown high", dict(resolution="2x"), None), ("", dict(resolution="4x", smooth_edges="on"), None),
    ("not smooth", dict(resolution="4x", smooth_edges="on"), "shown at 4x, drawn 1 times larger (picture 1, after pass 1: 1280x960 into 666x500 of the window), not at 4x, drawn 2 times larger"),
    ("smooth unasked", dict(resolution="4x"), "shown at 4x, drawn 2 times larger"), ("shown later", dict(resolution="4x"), "shown from memory at the original size, drawn 1 times larger (picture 2, after pass 1"),
    ("shown later", dict(resolution="4x"), "not at 4x"), ("", dict(resolution="auto"), "GAP: the tool does not know what graphics.resolution=auto and graphics.smooth_edges=off are shown at"),
    ("not fit", dict(resolution="8x"), "the renderer drew smaller than asked: pc_game: scale 8 does not fit this graphics device; using scale 3"),
    ("not fit later", dict(resolution="8x"), "the renderer drew smaller than asked: pc_game: scale 8 does not fit this graphics device; using scale 3 after the display's change"),
    ("window original", dict(resolution="8x"), "the renderer drew smaller than asked: pc_game: the window shows the picture at the original size: it is not shown through Vulkan"),
    ("no smooth", dict(resolution="4x", smooth_edges="on"), "Smooth edges did not draw: pc_game: no Smooth edges: this graphics device has no memory for the larger picture"),
    ("no smooth", dict(resolution="4x"), None),
    # what the program does not call the game's picture may come from memory (the start-up text); a run with nothing else shows nothing of the row,
    # and a picture straight from the renderer is held to the row whoever showed it
    ("start-up", dict(resolution="4x"), None), ("start-up", dict(resolution="8x"), None), ("start-up", dict(), None),
    ("no game", dict(resolution="4x"), "no picture of the game came to the window (the program called none one)"),
    ("menu low", dict(resolution="4x"), "shown at 2x, drawn 1 times larger (picture 2, after pass 1: 640x480 into 666x500 of the window), not at 4x"),
    ("menu low", dict(resolution="2x"), None)])
def test_a_row_is_shown_at_its_scale_or_it_is_found(tmp_path, mode, more, says):
    """Review finding 4: a renderer without room goes on at a smaller scale and the option stays stored and chosen (tests/pc_options_live.c,
    *room:3). Planted: 8x drawn at 3x, beside a true 8x and a true 3x; shown from memory; Smooth edges that did not draw, or drew unasked; a later
    picture that is not as the first; the program's own lines of a smaller scale, whatever the pictures say."""
    found = high_run(tmp_path, mode, **more)
    assert any(says in f for f in found) if says else found == [], found


def test_a_row_with_fsr_2_or_3_is_held_to_the_size_its_quality_draws():
    """The table of docs/design-2.0/upscalers-plan.md, "Live", written by hand: Resolution -> what native, quality, balanced, performance and ultra draw.
    Each other size is a finding, also the row's own Resolution where that is not what is drawn; FSR 1 and Off stay at the Resolution."""
    drawn = {"original": (2, 2, 2, 2, 2), "2x": (2, 2, 2, 2, 2), "3x": (3, 2, 2, 2, 2), "4x": (4, 3, 3, 2, 2), "6x": (6, 4, 4, 3, 2), "8x": (8, 6, 5, 4, 3),
             "display": (3, 2, 2, 2, 2)}      # the display's window here: 666x500, 3x

    def wrong(at, upscaler, quality, resolution):
        s = dict(direct=at, larger=1, game=1, picture=1, after=1, in_w=320 * at, in_h=240 * at, out_w=666, out_h=500)
        return op.shown_wrong({"graphics.renderer": "high", "graphics.resolution": resolution, "graphics.smooth_edges": "off", "graphics.upscaler": upscaler,
                               "graphics.upscaler_quality": quality}, [s])

    for resolution, sizes in drawn.items():
        for quality, size in zip(("native", "quality", "balanced", "performance", "ultra"), sizes):
            for upscaler in ("fsr2.3", "fsr3.1"):
                assert [at for at in range(1, 9) if not wrong(at, upscaler, quality, resolution)] == [size], (resolution, quality)
            for upscaler in ("off", "fsr1"):
                own = {"original": 1, "display": 3}.get(resolution) or int(resolution[0])
                assert [at for at in range(1, 9) if not wrong(at, upscaler, quality, resolution)] == [own], (resolution, quality)
    assert wrong(8, "fsr2.3", "ultra", "8x")[0].endswith("not at 3x, drawn 1 times larger, as graphics.renderer=high graphics.resolution=8x "
                                                         "graphics.smooth_edges=off graphics.upscaler=fsr2.3 graphics.upscaler_quality=ultra say")
    assert wrong(2, "fsr3.1", "auto", "2x") == ["GAP: the tool does not know what graphics.upscaler=fsr3.1 draws at with graphics.upscaler_quality=auto"]


def test_a_row_without_the_renderer_is_shown_from_memory(tmp_path):
    for mode, says in (("", None), ("shown high", "the game's picture shown at 2x"), ("smooth unasked", "drawn 2 times larger"), ("start-up", None)):
        folder = tmp_path / (mode or "good").replace(" ", "")
        folder.mkdir()
        found = high_run(folder, mode, "original")
        assert any(says in f for f in found) if says else found == [], found


def test_an_option_that_follows_the_window_may_come_into_force_after_the_first_pass_and_no_later(tmp_path):
    """Steady models beside Resolution = display: stored, and still off at the first pass, when the game has not looked at its window. It has to be
    in force at the end, and the run's line names it. One that never comes into force, or goes out of force, is a finding as before."""
    for mode, found, late in (("late", [], ["g.a"]), ("", [], []), ("option", ["g.a=on in the settings file, but the game has ('on', 'off')"], []),
                              ("ends off", ["g.a=on in the settings file, but at the end the game has ('on', 'off')"], []),
                              ("other ends off", [f"{k}={v} in the settings file, but at the end the game has ('{v}', 'off')" for k, v in
                                                  (("graphics.renderer", "high"), ("graphics.resolution", "4x"), ("graphics.smooth_edges", "on"), ("graphics.frame_rate", "60"))], [])):
        folder = tmp_path / (mode or "good").replace(" ", "")
        folder.mkdir()
        runner = one_run(folder, mode)
        runner.program, runner.keys, runner.off = stand_in(folder, mode, tuple(GRAPHICS)), list(GRAPHICS), dict(GRAPHICS)
        run = runner.get({"g.a": "on", "graphics.renderer": "high", "graphics.resolution": "4x", "graphics.smooth_edges": "on", "graphics.frame_rate": "60"}, "r")
        assert run["found"] == found and run.get("late", []) == late, (mode, run["found"])
    # an option that is not at its off value at the first pass is never "late": a default left in force is no such case
    runner = one_run(tmp_path, "late")
    runner.off = {"g.a": "auto"}
    assert runner.get({"g.a": "on"}, "r")["found"] == ["g.a=on in the settings file, but the game has ('on', 'off')"]


def sized(run, *sizes, direct=0):
    """A made-up run whose pictures came to the window at these sizes: (in_w, in_h, out_w, out_h[, direct]); its pictures' hash is that of the
    pictures with a larger place and of the others, or a pair (with a larger place, the others)."""
    lines = [dict(zip(op.SHOWN, (1, n, s[4] if len(s) > 4 else direct, 1, *s[:4], 1 if (s[4] if len(s) > 4 else direct) else 0))) for n, s in enumerate(sizes, 1)]
    both = run["end"]["hash"] if isinstance(run["end"]["hash"], tuple) else (run["end"]["hash"],) * 2
    places = {grows: (both[not grows], sum(op.larger(s) == grows for s in lines)) for grows in (True, False)}
    return {**run, "end": {**run["end"], "shown": lines, "places": places}}


GROWS = (320, 240, 666, 500)
FULL = (1280, 960, 666, 500)
MIXED = (GROWS, FULL)
HIGH_MIXED = (GROWS, (*FULL, 4))        # the start-up text from memory, the game at 4x straight from the renderer
HIGH_GROWS = (GROWS, (640, 480, 666, 500, 2))


@pytest.mark.parametrize("sizes,room", [([GROWS], True), ([FULL], False), ([(960, 720, 960, 720)], False), ([(960, 720, 961, 720)], False), ([(960, 720, 961, 721)], True),
                                        ([(640, 480, 1024, 480)], False), ([GROWS, (640, 480, 666, 500)], True), ([GROWS, FULL], None)])
def test_whether_a_picture_grows_in_the_window_is_counted_from_both_sizes(sizes, room):
    """Larger in both directions, as src/pc/sdl/fsr1_sdl.c and src/pc/gpu/vk/present.c ask (read here from the source); as large in one is not."""
    assert "if (out_w <= w || out_h <= h) return false;" in (ROOT / "src/pc/sdl/fsr1_sdl.c").read_text()
    assert "pc_fsr1_on() && at->w > (s32)(out.w / p->shrink) && at->h > (s32)(out.h / p->shrink)" in (ROOT / "src/pc/gpu/vk/present.c").read_text()
    assert "if (!pc_fsr1_on() || at->w <= (s32)in.w || at->h <= (s32)in.h) {" in (ROOT / "src/pc/gpu/vk/present.c").read_text()     # a picture from memory too
    kinds = {op.larger(s) for s in sized(made(), *sizes)["end"]["shown"]}
    assert (kinds.pop() if len(kinds) == 1 else None) is room
    places = sized(made(), *sizes)["end"]["places"]
    assert places[True][1] + places[False][1] == len(sizes) and (places[True][1] > 0, places[False][1] > 0) == {True: (True, False), False: (False, True), None: (True, True)}[room]
    # the recorder's own rule, read from its source: the same comparison, of the same four numbers
    assert "grows_now = out_w > in_w && out_h > in_h;" in (ROOT / "tools/pc/optionpairs_observer.c").read_text()


FSR = {"g.up": {"kind": "draws only", "grows": {"fsr": "only enlarges"}}, "g.filter": {"kind": "draws only", "hidden": {"linear": {"g.up=fsr": "FSR draws in its place"}}},
       "g.by": {"kind": "draws only"}, "graphics.renderer": {"kind": "draws only"}}


@pytest.mark.parametrize("size,row,runs,says", [
    # the picture grows in the window: FSR 1 is seen, and the filter beside it shows nothing
    (GROWS, {"g.up": "fsr"}, {}, None), (GROWS, {"g.up": "fsr"}, {"up": made()}, "no picture is another one than with everything off, so nothing shows that g.up ran"),
    (GROWS, {"g.up": "fsr", "g.filter": "linear"}, {}, None),
    (GROWS, {"g.up": "fsr", "g.filter": "linear"}, {"filter_up": made(pictures="p9")}, "g.filter=linear has to show nothing beside g.up=fsr (`hidden` in the checks file), and does"),
    (GROWS, {"g.up": "fsr", "g.filter": "linear"}, {"filter_up": made(pictures="p2")}, "no picture is another one than with g.filter=linear, so nothing shows that g.up ran"),
    # it does not: FSR 1 shows nothing, and the filter beside it is seen
    (FULL, {"g.up": "fsr"}, {"up": made()}, None),
    (FULL, {"g.up": "fsr"}, {}, "g.up=fsr has to show nothing where no picture has a larger place in the window than its own size (`grows` in the checks file; 1280x960 into 666x500 (no larger)), and does"),
    (FULL, {"g.up": "fsr", "g.filter": "linear"}, {"up": made(), "filter_up": made(pictures="p2")}, None),
    (FULL, {"g.up": "fsr", "g.filter": "linear"}, {"up": made(), "filter_up": made()}, "no picture is another one than with g.up=fsr, so nothing shows that g.filter ran"),
    (FULL, {"g.up": "fsr", "g.filter": "linear"}, {"up": made(), "filter_up": made(pictures="p9")}, "g.up=fsr has to show nothing where no picture has a larger place"),
    # some do and some do not (the start-up text from memory, then the High resolution renderer's 4x): each kind of place has its verdict.
    # A pair of hashes: (the pictures with a larger place, the others). Right: FSR 1 changes the first and not the others, the filter beside it
    # the others and not the first
    (MIXED, {"g.up": "fsr"}, {"none": made(pictures=("a", "b")), "up": made(pictures=("A", "b"))}, None),
    (MIXED, {"g.up": "fsr"}, {"none": made(pictures=("a", "b")), "up": made(pictures=("A", "B"))}, "g.up=fsr has to show nothing where no picture has a larger place in the window than its own size (`grows` in the checks file; 1280x960 into 666x500 (no larger)), and does"),
    (MIXED, {"g.up": "fsr"}, {"none": made(pictures=("a", "b")), "up": made(pictures=("a", "B"))}, "g.up=fsr has to show nothing where no picture has a larger place"),
    (MIXED, {"g.up": "fsr"}, {"none": made(pictures=("a", "b")), "up": made(pictures=("a", "b"))}, "no picture is another one than with everything off, so nothing shows that g.up ran"),
    (MIXED, {"g.up": "fsr", "g.filter": "linear"}, {"up": made(pictures=("A", "b")), "filter": made(pictures=("f", "F")), "filter_up": made(pictures=("A", "F"))}, None),
    (MIXED, {"g.up": "fsr", "g.filter": "linear"}, {"up": made(pictures=("A", "b")), "filter": made(pictures=("f", "F")), "filter_up": made(pictures=("A", "b"))}, "no picture is another one than with g.up=fsr, so nothing shows that g.filter ran"),
    (MIXED, {"g.up": "fsr", "g.filter": "linear"}, {"up": made(pictures=("A", "b")), "filter": made(pictures=("f", "F")), "filter_up": made(pictures=("f", "F"))}, "g.filter=linear has to show nothing beside g.up=fsr (`hidden` in the checks file), and does"),
    (MIXED, {"g.up": "fsr", "g.filter": "linear"}, {"up": made(pictures=("A", "b")), "filter": made(pictures=("f", "F")), "filter_up": made(pictures=("f", "F"))}, "no picture is another one than with g.filter=linear, so nothing shows that g.up ran"),
    # with the High resolution renderer the pictures from memory alone need not show FSR 1 (a black picture enlarged is black), the renderer's must
    (HIGH_MIXED, {"g.up": "fsr", "graphics.renderer": "high"}, {"aphics.renderer": made(pictures=("a", "b")), "aphics.renderer_up": made(pictures=("a", "b"))}, None),
    (HIGH_MIXED, {"g.up": "fsr", "graphics.renderer": "high"}, {"aphics.renderer": made(pictures=("a", "b")), "aphics.renderer_up": made(pictures=("a", "B"))}, "g.up=fsr has to show nothing where no picture has a larger place"),
    (HIGH_GROWS, {"g.up": "fsr", "graphics.renderer": "high"}, {"aphics.renderer": made(pictures=("a", "b")), "aphics.renderer_up": made(pictures=("a", "b"))}, "so nothing shows that g.up ran"),
    (HIGH_MIXED, {"g.up": "fsr", "g.filter": "linear", "graphics.renderer": "high"}, {"aphics.renderer_up": made(pictures=("A", "b")), "aphics.renderer_filter": made(pictures=("f", "F")), "aphics.renderer_filter_up": made(pictures=("A", "b"))}, "so nothing shows that g.filter ran"),
    # a kind of place with another number of pictures than in the run it is compared with, or a picture of another shape: no verdict
    (MIXED, {"g.up": "fsr"}, {"none": sized(made(), GROWS, GROWS, FULL)}, "GAP: 1 pictures with a larger place in the window, 2 with everything off, so nothing says whether g.up=fsr has to be seen"),
    (((1280, 900, 666, 500, 4),), {"g.up": "fsr"}, {}, "GAP: a picture of 1280x900 is not 4:3, so its place in the window is not known"),
    (None, {"g.up": "fsr"}, {}, "GAP: a run has no record of how its pictures were shown, so nothing says whether g.up=fsr has to be seen"),
    # the nearest cases the rule leaves alone: the filter alone, and another option beside FSR 1
    (FULL, {"g.filter": "linear"}, {}, None), (FULL, {"g.filter": "linear"}, {"filter": made()}, "nothing shows that g.filter ran"),
    (None, {"g.filter": "linear"}, {}, None), (None, {"g.by": "on"}, {}, None)])
def test_fsr_1_is_judged_by_whether_the_picture_grows(size, row, runs, says):
    """Review finding 2: the rule said that Filter = linear shows nothing beside FSR 1, in every row; where the picture is not enlarged FSR 1 is
    bypassed and the filter draws. Both cases, and in each the wrong effect planted in both directions."""
    all_runs = {"none": made(), "up": made(pictures="p1"), "filter": made(pictures="p2"), "by": made(pictures="p3"), "filter_up": made(pictures="p1"), **runs}
    if size is not None:
        all_runs = {k: r if "shown" in r["end"] else sized(r, *(size if isinstance(size[0], tuple) else (size,))) for k, r in all_runs.items()}
    found = [f for _, f in op.judge(Runs(**all_runs), FSR, WAITS, row, ["r"], [], free)]
    assert any(says in f for f in found) if says else found == [], found


def test_the_quality_shows_only_where_it_draws_smaller():
    """At Original and 2x every quality draws 2x, so it has to show nothing there; at 4x it has to show something. Both wrong ways planted.
    The stand-in's Resolution shows nothing at 2x and 3x, where Quality draws 2x as at Original (the next test judges that rule)."""
    off = {"graphics.upscaler_quality": "native", "graphics.resolution": "original", "graphics.renderer": "original", "graphics.upscaler": "off"}
    base = {"graphics.renderer": "high", "graphics.upscaler": "fsr2.3", "graphics.upscaler_quality": "quality"}
    for resolution, idle in (({}, "original"), ({"graphics.resolution": "2x"}, "2x"), ({"graphics.resolution": "3x"}, None), ({"graphics.resolution": "4x"}, None),
                             ({"graphics.resolution": "display"}, None)):
        row = {**base, **resolution}
        assert op.idle_quality(row, off) == (idle and f"graphics.resolution={idle}")
        assert op.idle_quality({k: v for k, v in row.items() if k != "graphics.upscaler_quality"}, off) is None

        class Kept:
            routes, start = ROUTES, Runs.start

            def __init__(self, shows):
                self.shows, self.off = shows, off

            def get(self, some, name, again=False, less=None):
                hidden = {"graphics.upscaler_quality": not self.shows, "graphics.resolution": some.get("graphics.resolution") in ("2x", "3x")}
                return made(pictures="-".join(sorted(k for k in some if not hidden.get(k))) or "p0")
        checks = {k: {"kind": "draws only"} for k in off}
        with pytest.MonkeyPatch.context() as patch:
            patch.setattr(op, "wrong_with", lambda run: [])
            for shows in (False, True):
                found = [f for _, f in op.judge(Kept(shows), checks, WAITS, row, ["r"], [], free)]
                want = [] if shows != bool(idle) else ["graphics.upscaler_quality=quality has to show nothing at graphics.resolution=" + idle] if idle else ["nothing shows that graphics.upscaler_quality ran"]
                assert len(found) == len(want) and all(w in f for w, f in zip(want, found)), (row, shows, found)


FSR_WINDOW, FULL_WINDOW = (640, 480, 666, 500, 2), (640, 480, 1024, 768, 2)      # drawn at 2x straight from the renderer; 3 and 4 times 320x240


@pytest.mark.parametrize("resolution,quality,places,idle", [
    # by hand from the table of docs/design-2.0/upscalers-plan.md, "Live": idle is where the row's column says 640x480, as it does at Original
    ("2x", None, [FSR_WINDOW], True), ("2x", "quality", [FSR_WINDOW], True), ("2x", "ultra", [FSR_WINDOW], True), ("3x", None, [FSR_WINDOW], False),
    ("3x", "quality", [FSR_WINDOW], True), ("4x", None, [FSR_WINDOW], False), ("4x", "quality", [FSR_WINDOW], False), ("4x", "balanced", [FSR_WINDOW], False),
    ("4x", "performance", [FSR_WINDOW], True), ("4x", "ultra", [FSR_WINDOW], True), ("6x", "performance", [FSR_WINDOW], False), ("6x", "ultra", [FSR_WINDOW], True),
    ("8x", "ultra", [FSR_WINDOW], False),
    # Display: the window decides, by the places of the pictures straight from the renderer (the start-up text from memory says nothing)
    ("display", None, [FSR_WINDOW], False), ("display", "quality", [GROWS, FSR_WINDOW], True), ("display", "balanced", [FSR_WINDOW], True), ("display", "ultra", [FSR_WINDOW], True),
    ("display", "balanced", [FULL_WINDOW], False), ("display", "ultra", [FULL_WINDOW], True), ("display", "balanced", [FSR_WINDOW, FULL_WINDOW], False),
    ("display", "ultra", [GROWS], False), ("display", "ultra", [], False),
    # a quality the tool does not know is no reason to show nothing
    ("2x", "auto", [FSR_WINDOW], False)])
@pytest.mark.parametrize("upscaler", ["fsr2.3", "fsr3.1", "off", "fsr1"])
def test_the_resolution_shows_nothing_only_where_fsr_2_or_3_draw_no_larger(resolution, quality, places, idle, upscaler):
    """MJS 261230-034556-63d2af: eight rows were called not shown where the tool's own sizes say that nothing can show. Both wrong ways planted; without
    FSR 2.3 or 3.1 the Resolution always has to show something."""
    off = {"graphics.upscaler_quality": "native", "graphics.resolution": "original", "graphics.renderer": "original", "graphics.upscaler": "off"}
    row = {"graphics.renderer": "high", "graphics.upscaler": upscaler, "graphics.resolution": resolution, **({"graphics.upscaler_quality": quality} if quality else {})}
    idle = idle and upscaler in ("fsr2.3", "fsr3.1")
    assert bool(op.idle_resolution(row, off, sized(made(), *places)["end"]["shown"])) == idle
    assert op.idle_resolution({k: v for k, v in row.items() if k != "graphics.resolution"}, off, []) is None

    class Kept:
        routes, start = ROUTES, Runs.start

        def __init__(self, shows):
            self.shows, self.off = shows, off

        def get(self, some, name, again=False, less=None):
            # each other option shows (the quality too: what is judged here is the Resolution)
            return sized(made(pictures="-".join(sorted(k for k in some if k != "graphics.resolution" or self.shows)) or "p0"), *places)
    with pytest.MonkeyPatch.context() as patch:
        patch.setattr(op, "wrong_with", lambda run: [])
        for shows in (False, True):
            found = [f for _, f in op.judge(Kept(shows), {k: {"kind": "draws only"} for k in off}, WAITS, row, ["r"], [], free) if not f.startswith("graphics.upscaler_quality=")]
            want = None if shows != idle else f"graphics.resolution={resolution} has to show nothing beside graphics.upscaler={upscaler} " if idle else "so nothing shows that graphics.resolution ran"
            assert len(found) == bool(want) and all(want in f for f in found), (shows, found)


def test_the_real_entry_of_fsr_1_says_where_it_draws():
    checks = op.load_checks()
    assert list(checks["graphics.upscaler"]["grows"]) == ["fsr1"] and "graphics.upscaler=fsr1" in checks["graphics.filter"]["hidden"]["linear"]
    assert op.needs_room(checks, "graphics.upscaler=fsr1") and not op.needs_room(checks, "graphics.filter=linear") and not op.needs_room(checks, None)


@pytest.mark.parametrize("grows,ends", [("{'on': why}", 0), ("{'off': why}", 2), ("{'x': why}", 2), ("{'on': ''}", 2), ("{}", 2), ("[on]", 2), ("on", 2)])
def test_what_draws_only_where_the_picture_grows_is_named_as_not_covered(tmp_path, monkeypatch, capsys, grows, ends):
    monkeypatch.setattr(op, "load_checks", lambda path, load=op.load_checks: load(patched(path)))

    def patched(path):
        path.write_text(path.read_text().replace("g.a: {kind: draws only, why: x}", f"g.a: {{kind: draws only, why: x, grows: {grows}}}"))
        return path
    code, said = command(tmp_path, monkeypatch, capsys, "", ["--list"], kinds=("draws only", "draws only"))
    assert code == ends, said
    assert ends or "not covered: what g.a=on draws where the picture has no larger place in the window: why" in said.out


def test_only_an_option_that_draws_says_where_it_grows(tmp_path):
    path = tmp_path / "c.yaml"
    path.write_text("version: 1\noptions: {g.a: {kind: changes time, why: x, grows: {'on': why}}}")
    with pytest.raises(op.SetupError, match="grows"):
        op.load_checks(path)


def test_the_command_says_what_an_empty_row_is(capsys):
    """Review finding 10: `--only ''` is everything off; a player's defaults are a row of their own."""
    with pytest.raises(SystemExit):
        op.main(["--help"])
    said = " ".join(capsys.readouterr().out.split())
    assert "an empty one, '': everything off. A player's defaults are the row --list marks \"(the defaults)\"" in said and "an empty one: the defaults" not in said


def test_every_wrap_has_its_function():
    """--mutant room wraps the renderer's own call for memory (linked only with a mutant: `link`); the recorder holds every other one."""
    text = (ROOT / "tests/data/optionpairs_mutant.c").read_text()
    assert op.MUTANT_WRAPS == ("vkback_set_picture", "pc_video_set_picture", "pc_between_replay", "pc_render_scale_frame") and "pc_render_scale_start" in op.WRAPS and "pc_render_scale_shown" in op.WRAPS
    assert all(f"__wrap_{w}(" in text for w in op.MUTANT_WRAPS) and all(f"__wrap_{w}(" in (ROOT / "tools/pc/optionpairs_observer.c").read_text() for w in op.WRAPS)


# Row lines of a real list (MJS 261227-091100-490660, f704009085, `make pc-options-test VK=1 VK_SWDRIVER=1 OPTIONS_ARGS=--list`), some of the 62
CARD_LIST = """optionpairs: 26 options; 49 values besides off can be used; rows: everything off, the defaults, 49 alone, 12 for the other pairs (seed 20)
optionpairs: row 0: (everything off)
optionpairs: row 6: graphics.display=fullscreen
optionpairs: row 7: graphics.renderer=high
optionpairs: row 8: graphics.upscaler=fsr1
optionpairs: row 43: graphics.renderer=high graphics.resolution=2x
optionpairs: row 47: graphics.renderer=high graphics.resolution=8x
optionpairs: row 48: graphics.renderer=high graphics.resolution=display
optionpairs: row 49: graphics.renderer=high graphics.smooth_edges=on
optionpairs: row 50: graphics.renderer=high graphics.resolution=2x graphics.steady_models=on
optionpairs: row 57: controls.button_pictures=xaby controls.crosshair_size=10 controls.invert_stick=on controls.mouse_sensitivity=10 controls.scheme=2.0 controls.stick_sensitivity=1 game.fast_loading=on game.skip_cutscenes=on graphics.fix_flicker=on graphics.renderer=high graphics.resolution=4x graphics.scaling=stretch graphics.upscaler=fsr1
optionpairs: row 60: graphics.renderer=high graphics.smooth_edges=on graphics.steady_models=on
optionpairs: row 61: graphics.renderer=high graphics.upscaler=fsr2.3 graphics.upscaler_quality=ultra
optionpairs: row 62: controls.button_pictures=auto controls.mouse_sensitivity=10 controls.scheme=2.0 controls.stick_sensitivity=10 game.long_drops=on game.mash_text=on game.play_timer=on graphics.fix_flicker=on graphics.renderer=high graphics.resolution=display graphics.scaling=stretch graphics.steady_models=on
optionpairs: not covered: graphics.upscaler=fsr2.3: Needs the High resolution renderer
"""
CARD_OWN = ("graphics.renderer=high graphics.renderer=high,graphics.resolution=2x graphics.renderer=high,graphics.resolution=8x "
            "graphics.renderer=high,graphics.resolution=display graphics.renderer=high,graphics.smooth_edges=on "
            "graphics.renderer=high,graphics.resolution=2x,graphics.steady_models=on graphics.renderer=high,graphics.smooth_edges=on,graphics.steady_models=on "
            "graphics.renderer=high,graphics.upscaler=fsr2.3,graphics.upscaler_quality=ultra")
CARD_MAKE = """#!/bin/bash
echo "$*" >> "$CARD_CALLS"
case "$*" in
    -j4) echo "the build's last line"; exit ${FAIL_BUILD:-0};;
    "pc-vk-sdk pc-fsr-sdk") exit 0;;
    *--list*) cat "$CARD_LIST"; exit ${FAIL_LIST:-0};;
    *"--jobs 1 "*) sleep ${SLOW_1A:-0}; echo "optionpairs: ok   the control"; echo "noise of the build"; exit ${FAIL_1A:-0};;
    *"--jobs 2 "*) mkdir -p build/pc/optionpairs/run-x; echo "nothing the filter keeps"; exit ${FAIL_1B:-0};;
    *"--jobs 4 "*) echo "optionpairs: PASS: 7 rows over 1 routes, 0 failed"; echo "gpu-run: PASS"; exit ${FAIL_2:-0};;
esac
exit 99
"""


def card_script(tmp_path, rows="8", script=None, **env):
    """(exit status, output, the stand-in make's calls) of tools/pc/optionpairs_card.sh, started as the job starts it (bash, the worktree's
    folder: here a folder of its own), with a stand-in for make and none for the card's launcher."""
    make = tmp_path / "make"
    make.write_text(CARD_MAKE)
    make.chmod(0o755)
    (tmp_path / "real.txt").write_text(CARD_LIST)
    calls = tmp_path / "calls"
    calls.write_text("")
    run = subprocess.run(["bash", str(script or ROOT / "tools/pc/optionpairs_card.sh"), *([rows] if rows else [])], cwd=tmp_path, capture_output=True, text=True, timeout=60,
                         env={"PATH": os.environ["PATH"], "OPTIONPAIRS_CARD_MAKE": str(make), "OPTIONPAIRS_CARD_RUN": "env", "CARD_CALLS": str(calls),
                              "CARD_LIST": str(tmp_path / "real.txt"), **env})
    return run.returncode, run.stdout + run.stderr, calls.read_text().splitlines()


def test_the_card_job_keeps_each_steps_status_and_stops_after_a_red_control(tmp_path):
    """Review finding 5 (m7-pairsdist20a): the step function echoed the status and returned the tidy-up's, so a red control did not stop the job,
    and step 3 asked `door` for a verdict it cannot give. The rows of step 2 are chosen by rule from a real list, and their number is the caller's."""
    code, said, calls = card_script(tmp_path)
    assert code == 0 and [c.split()[0] for c in calls] == ["-j4", "pc-vk-sdk", "pc-options-test", "pc-options-test", "pc-options-test", "pc-options-test"], said
    assert "1a the control, one run at a time EXIT 0" in said and "1b the control, two runs side by side EXIT 0" in said and said.rstrip().endswith("CARD EXIT 0")
    assert "2 the 8 rows of the renderer and its own options EXIT 0" in said and "optionpairs: PASS: 7 rows over 1 routes, 0 failed\ngpu-run: PASS" in said
    assert calls[2] == "pc-options-test VK=1 OPTIONS_ARGS=--list"      # no driver named: the program answers on the card
    assert calls[3] == "pc-options-test VK=1 OPTIONS_ARGS=--jobs 1 --routes door --only graphics.display=fullscreen,graphics.renderer=high"
    assert calls[5] == f"pc-options-test VK=1 OPTIONS_ARGS=--jobs 4 --routes door --only {CARD_OWN}" and f"ROWS 8: {CARD_OWN}" in said
    assert "noise of the build" not in said and not (tmp_path / "build/pc/optionpairs/run-x").exists()       # filtered, and tidied after each step
    # a red control ends the job with the control's own status, and nothing runs after it; a filter that keeps no line (1b) is no red step
    for env, status, last, runs in ((dict(FAIL_1A="1"), 1, "1a the control, one run at a time EXIT 1", 4), (dict(FAIL_1B="3"), 3, "1b the control, two runs side by side EXIT 3", 5),
                                    (dict(FAIL_2="2"), 2, "2 the 8 rows of the renderer and its own options EXIT 2", 6),
                                    (dict(SLOW_1A="5", OPTIONPAIRS_CARD_SECONDS="1 1 1"), 124, "1a the control, one run at a time EXIT 124", 4),
                                    (dict(FAIL_BUILD="2"), 2, "the build's last line", 1), (dict(FAIL_LIST="2"), 2, "optionpairs: not covered: graphics.upscaler=fsr2.3: Needs the High resolution renderer", 3)):
        code, said, calls = card_script(tmp_path, **env)
        assert code == status and said.rstrip().endswith(last) and len(calls) == runs and "CARD EXIT" not in said, (env, said)
    # another number of rows than the caller counted, or none given: no run
    code, said, calls = card_script(tmp_path, rows="9")
    assert code == 2 and "ROWS EXIT 2: 8 rows of the list hold the renderer with its own options only, not 9" in said and len(calls) == 3
    code, said, calls = card_script(tmp_path, rows="")
    assert code != 0 and "usage: optionpairs_card.sh ROWS" in said and calls == []
    # planted: the step function as it was (the status echoed, the tidy-up's returned): the job goes on after a red control
    old = tmp_path / "old.sh"
    text = (ROOT / "tools/pc/optionpairs_card.sh").read_text()
    assert text.count('    return "$status"\n') == 1
    old.write_text(text.replace('    return "$status"\n', ""))
    code, said, calls = card_script(tmp_path, script=old, FAIL_1A="1")
    assert code == 0 and "1a the control, one run at a time EXIT 1" in said and "CARD EXIT 0" in said and len(calls) == 6
