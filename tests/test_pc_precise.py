"""The lookup of the exact corners (src/pc/features/precise/lookup.c, told its polygons by src/pc/gpu/gpu_select.c;
docs/design-2.0/precise-lookup.md; renderer-plan.md, row P2): tests/pc_precise.c, one case per run, on synthetic input (no game
data, no window).

An ordinary build runs the cases of the original renderer (off, classes, stale, bounds, owned, twin soft, bench) and their mutants.
`make pc-vk-select-test` builds the runtime with MML_VK=1 and runs everything on a Vulkan driver (MJS --gpu); it sets MML_VK_TEST=1. The game-level twin runs and the per-stage counts are tools/pc/precise_check.py's."""
import os
import re
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import gpu_run  # noqa: E402
LIB = ROOT / "build/pc/libpcrt.a"
LOOKUP = ROOT / "src/pc/features/precise/lookup.c"
SELECT = ROOT / "src/pc/gpu/gpu_select.c"
WITH_VULKAN = os.environ.get("MML_VK_TEST") == "1"
MODES = ("shadow", "vulkan")

pytestmark = pytest.mark.skipif(not LIB.exists() and not WITH_VULKAN, reason="the built PC runtime library is required")
vulkan = pytest.mark.skipif(not WITH_VULKAN, reason="run by make pc-vk-select-test")

# the random streams: SHARDS runs of STREAMS seeds per mode
SHARDS, STREAMS = 4, 50
MUTANT_STREAMS = 20

# The mutations: one place of a source each (the text must be there exactly once), and the case that must fail on it.
# (source, old, new, case, needs Vulkan)
MUTANTS = {
    "a later command of a packet asked for at the packet's first address": (
        SELECT, "            s.watch_fn(s.watch_user, source != NULL ? source + i : NULL, words + i, n, record);",
        "            s.watch_fn(s.watch_user, source, words + i, n, record);", ("classes",), False),
    "the same in the Vulkan renderer's decoder": (
        SELECT, "            s.watch_fn(s.watch_user, s.watch_source != NULL ? s.watch_source + i : NULL, words + i, n, record);",
        "            s.watch_fn(s.watch_user, s.watch_source, words + i, n, record);", ("twin", "shadow", "0", str(MUTANT_STREAMS)), True),
    "an upload's data words looked up as polygons": (
        SELECT, "    i = up_left(&up) < count ? up_left(&up) : count;\n    while (i < count && (n = command_words(words + i, count - i)) != 0) {",
        "    i = 0;\n    while (i < count && (n = command_words(words + i, count - i)) != 0) {", ("classes",), False),
    "a polygon written straight to GP0 given the words' own address": (
        SELECT, "            watch_feed(words, count, NULL);\n        }\n        return gpu_soft_gp0(words, count);",
        "            watch_feed(words, count, words);\n        }\n        return gpu_soft_gp0(words, count);", ("classes",), False),
    "a word reaches the software GPU twice when the lookup is on": (
        SELECT, "            s.watch_fn(s.watch_user, source != NULL ? source + i : NULL, words + i, n, record);",
        "            s.watch_fn(s.watch_user, source != NULL ? source + i : NULL, words + i, n, record); (void)gpu_soft_gp0(words + i, 1);",
        ("twin", "soft", "0", str(MUTANT_STREAMS)), False),
    "the lookup moves a counter of the switch": (
        SELECT, "            FrameListEntry *e = s.fl_on ? framelist_last() : NULL;",
        "            FrameListEntry *e = s.fl_on ? framelist_last() : NULL; s.stats.commands++;", ("twin", "vulkan", "0", str(MUTANT_STREAMS)), True),
    "a frame list drawn again is looked up again": (
        SELECT, "        if (s.watch_live && group == 1) {", "        if (s.watch_fn != NULL && group == 1) {",
        ("twin", "vulkan", "0", str(MUTANT_STREAMS)), True),
    "the ids are not put into the kept entry": (
        SELECT, "                memcpy(e->record, record, sizeof(record));", "                (void)e;", ("kept", "shadow"), True),
    "with the lookup on the original renderer's sink stays the software GPU's own (nobody is told)": (
        SELECT, "    } else if (s.mode == GPU_SELECT_SOFT && s.watch_fn == NULL) {", "    } else if (s.mode == GPU_SELECT_SOFT) {", ("classes",), False),
    "a corner asked for one word off": (
        LOOKUP, "            if (pc_precise_lookup(source + at, words[at], &found[i])) {",
        "            if (pc_precise_lookup(source + at + (i == 3), words[at], &found[i])) {", ("classes",), False),
    "an id whose room is free again is answered": (
        # the table of 8 of `bounds`: the freed id's slot holds a newer record there; in `stale` its own old record still
        # lies in the slot and the second refusal (its time is over) hides the fault
        LOOKUP, "    if (id - g.oldest >= g.next - g.oldest) {", "    if (id - g.oldest >= g.next - g.oldest && id >= g.next) {", ("bounds",), False),
    "the table's epoch does not begin with the record's clear": (
        LOOKUP, "    if (moved != 0) {", "    if (0) {", ("stale",), False),
    "a full table overwrites its oldest records": (
        LOOKUP, "    if (kept >= g.capacity) {\n        g.st.overflow++;", "    if (0) {\n        g.st.overflow++;", ("bounds",), False),
    # the two clocks (m7-precise20afix1, review finding 1)
    "a kept list's ids end with the recorder's epochs (the review's sequence)": (
        LOOKUP, "    return g.epoch - k->epoch < PC_PRECISE_EPOCHS || list_kept(k->list);",
        "    return g.epoch - k->epoch < PC_PRECISE_EPOCHS || (list_kept(k->list) && 0);", ("owned",), False),
    "the same through the sink switch: a display frame of several passes": (
        LOOKUP, "    return g.epoch - k->epoch < PC_PRECISE_EPOCHS || list_kept(k->list);",
        "    return g.epoch - k->epoch < PC_PRECISE_EPOCHS || (list_kept(k->list) && 0);", ("kept", "shadow"), True),
    "several clears with no polygon looked up between them count as one epoch": (
        LOOKUP, "        g.epoch += moved;", "        g.epoch += 1u;", ("owned",), False),
    "an id is asked for without the recorder's clears being counted": (
        LOOKUP, "    table_sync();\n    if (id - g.oldest >= g.next - g.oldest) {", "    if (id - g.oldest >= g.next - g.oldest) {", ("owned",), False),
    "a list that is no longer kept still owns its ids": (
        LOOKUP, "    return 0;\n}\n\n/* a record answers while", "    return 1;\n}\n\n/* a record answers while", ("owned",), False),
    "a polygon no list kept an entry for is owned by the list in hand": (
        LOOKUP, "            if (e != NULL && e->kind == FRAMELIST_DRAW && e->source == source) {", "            if (e != NULL || 1) {", ("owned",), False),
    "a record that no longer answers is given while it is still stored": (
        LOOKUP, "    if (!alive(k)) {", "    if (0) {", ("owned",), False),
    "the room of the records that no longer answer never comes free": (
        LOOKUP, "    while (g.oldest != g.next && !alive(", "    while (0 && g.oldest != g.next && !alive(", ("bounds",), False),
    "a full table is not counted": (
        LOOKUP, "        g.st.overflow++;\n        return 0;", "        return 0;", ("bounds",), False),
    "a corner without an id is counted exact": (
        LOOKUP, "            if ((have & (1u << i)) != 0 && (out->id[i] = table_add(&found[i], list)) != 0) {",
        "            if ((have & (1u << i)) != 0 && ((out->id[i] = table_add(&found[i], list)) != 0 || 1)) {", ("bounds",), False),
    "no table: the corners are not counted": (
        LOOKUP, "        g.st.no_table++;\n        return 0;", "        return 0;", ("bounds",), False),
    "the counts go to the stage before": (
        LOOKUP, "    g.stage = stage >= 0 && stage < PC_PRECISE_STAGES ? (u32)stage : PC_PRECISE_STAGES;",
        "    g.stage = stage > 0 && stage <= PC_PRECISE_STAGES ? (u32)stage - 1u : PC_PRECISE_STAGES;", ("classes",), False),
    "switched off, the record stays on": (
        LOOKUP, "        gpu_select_watch_polygons(NULL, NULL);\n        pc_precise_enable(0);", "        gpu_select_watch_polygons(NULL, NULL);",
        ("off",), False),
    "the model of the test: a polygon with some corners counted as all": (
        LOOKUP, "        out->cls = out->exact == (1u << corners) - 1u ? PC_PRECISE_ALL : out->exact != 0 ? PC_PRECISE_SOME : PC_PRECISE_NONE;",
        "        out->cls = out->exact != 0 ? PC_PRECISE_ALL : PC_PRECISE_NONE;", ("twin", "soft", "0", str(MUTANT_STREAMS)), False),
}

# The faults of case `mix` (m7-precisejoin20a): (source, what it says, [(old, new)])
MIX_STREAMS = 30
MIX_MUTANTS = {
    "the lists of before a stretch on the original renderer are kept over it": (SELECT, "one too many", [
        ("        if (s.fl_on) {\n            framelist_drop();\n        }\n        stop_vulkan();", "        stop_vulkan();")]),
    "the reset does not begin the lists again": (SELECT, "the lists did not begin again", [
        ("    if (s.fl_on) {      /* a cleared VRAM", "    if (s.fl_on && 0) {      /* a cleared VRAM")]),
    "a listener's pixels are not kept": (SELECT, "drawn again is not its frame", [
        ("    if (!s.fl_on) {\n        return;\n    }\n    packed[n - 1u] = 0;", "    if (n != 0) {\n        return;\n    }\n    packed[n - 1u] = 0;")]),
    "a list that is gone still owns its ids": (LOOKUP, "an id of a list that is gone still answers", [
        ("    return 0;\n}\n\n/* a record answers while", "    return 1;\n}\n\n/* a record answers while")]),
}


def build(out, sources=()):
    return subprocess.run(["gcc", "-std=gnu17", "-O1", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-funsigned-char", "-no-pie",
                           "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections", "-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/gpu",
                           "-Isrc/pc/gpu/vk", "-Isrc/pc/features/precise", "tests/pc_precise.c", *map(str, sources), str(LIB), "-lm", "-o", str(out)],
                          cwd=ROOT, capture_output=True, text=True)


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    out = tmp_path_factory.mktemp("precise") / "pc_precise"
    p = build(out)
    assert p.returncode == 0, p.stderr
    return out


NO_DEVICE = {"off", "classes", "stale", "bounds", "owned", "bench"}      # the cases that draw nothing through Vulkan


def run(program, *case, check=True):
    env = {k: v for k, v in os.environ.items() if k != "MML_VK_DEVICE"}
    # Repeated instance creation fails after unloading the NVIDIA ICD on the MJS cards.
    if env.get("MML_CARD", "").startswith("NVIDIA "):
        env["LD_PRELOAD"] = ("libGLX_nvidia.so.0 " + env.get("LD_PRELOAD", "")).rstrip()
    p = subprocess.run([str(program), *case], env=env, capture_output=True, text=True, timeout=1500)
    gpu_run.check_drawing(p.stderr, "precise " + " ".join(case), case[0] not in NO_DEVICE and "soft" not in case)
    if check:
        assert p.returncode == 0 and f"precise: PASS {case[0]}" in p.stdout and "FAIL" not in p.stdout, p.stdout + p.stderr
    return p


@vulkan
@pytest.mark.parametrize("plant,why", [("another card", "not NVIDIA no such card"), ("no name", "it names no device")])
def test_a_run_whose_device_is_not_the_card_is_refused(program, tmp_path, monkeypatch, plant, why):
    """The planted faults of run(): the same good run with another card asked for, and with its stderr, where it names its device, gone."""
    ledger = tmp_path / "ledger"
    monkeypatch.setenv(gpu_run.LEDGER, str(ledger))
    if plant == "another card":
        monkeypatch.setenv(gpu_run.CARD, "NVIDIA no such card")
    else:
        monkeypatch.setenv(gpu_run.CARD, os.environ.get(gpu_run.CARD, "NVIDIA no such card"))
        quiet = tmp_path / "quiet"
        quiet.write_text(f'#!/bin/sh\nexec {program} "$@" 2>/dev/null\n')
        quiet.chmod(0o755)
        program = quiet
    with pytest.raises(gpu_run.CardError, match=why):
        run(program, "kept", "shadow")
    code, line = gpu_run.verdict(ledger, 0)
    assert code == 1 and "1 runs judged, 1 not on the card" in line and why in line


def test_off_nothing_is_called_and_the_sink_is_the_software_gpus_own(program):
    p = run(program, "off")
    assert "precise:" not in p.stderr, p.stderr


def test_every_polygon_code_gets_its_class_its_ids_and_its_counts(program):
    p = run(program, "classes")
    # the report the developer switch prints: per stage, per code, the patterns, the table
    assert len(re.findall(r"^precise: stage 3 code [23][0-9A-F]h: all=2 some=2 none=2 no address=0$", p.stdout, re.M)) == 32, p.stdout
    assert re.search(r"^precise: table: ids=\d+ frames=0 largest frame=0 largest kept=\d+ of 131072; overflow=0 no table=0 expired=0; "
                     r"lookups=\d+$", p.stdout, re.M), p.stdout


def test_no_record_outlives_a_pass_a_clear_or_a_switch_and_an_old_id_is_refused(program):
    run(program, "stale")


def test_a_full_table_and_a_failed_allocation_give_whole_pixel_corners_and_are_counted(program):
    p = run(program, "bounds")
    assert "a table of 8: 6 corners counted as overflow; no table: 8 corners counted" in p.stdout, p.stdout


def test_an_id_lives_as_long_as_the_kept_list_that_owns_it_and_an_unowned_one_three_epochs(program):
    """The review's sequences (m7-precise20a r1, finding 1): several clears inside one display frame, clears with no addressed
    lookup between them, a list dropped early; and the table stays bounded."""
    p = run(program, "owned")
    assert ("a kept list's ids answered through 7 recorder epochs in one display frame and 4 more as the previous list, and ended with "
            "the second flip; 3 clears with no lookup between ended an unowned id, 2 did not") in p.stdout, p.stdout


def twin(program, mode, shard):
    p = run(program, "twin", mode, str(shard * STREAMS), str(STREAMS))
    line = [ln for ln in p.stdout.splitlines() if ln.startswith(f"precise: twin {mode} ")]
    assert len(line) == 1 and line[0].endswith(": 0 differences"), p.stdout
    m = re.search(r"(\d+) streams twice, (\d+) words to the software GPU a run, (\d+) polygons \(all (\d+), some (\d+), none (\d+), "
                  r"no address (\d+)\) as the model has them; kept lists (\d+), corners read back by id (\d+), none refused;", line[0])
    assert m, line[0]
    n = [int(v) for v in m.groups()]
    # every kind of polygon occurred and was looked at: a run that checked nothing is a failure
    assert n[0] == STREAMS and n[1] > 1000 and n[2] == sum(n[3:7]) and min(n[3:7]) > STREAMS, line[0]
    return n


@pytest.mark.parametrize("shard", range(SHARDS))
def test_twin_the_lookup_changes_no_word_no_answer_no_state_no_pixel(program, shard):
    n = twin(program, "soft", shard)
    assert n[7] == 0 and n[8] == 0      # the original renderer keeps no lists


@vulkan
@pytest.mark.parametrize("mode", MODES)
@pytest.mark.parametrize("shard", range(SHARDS))
def test_twin_on_the_vulkan_renderer_and_in_shadow_mode(program, mode, shard):
    n = twin(program, mode, shard)
    assert n[7] > 4 * STREAMS and n[8] > 10 * STREAMS


@vulkan
@pytest.mark.parametrize("mode", MODES)
def test_the_table_follows_the_kept_frame_lists(program, mode):
    p = run(program, "kept", mode)
    assert re.search(rf"precise: kept {mode}: 6 streams, \d+ list checks, \d+ corners read back by id as their own record", p.stdout), p.stdout
    # the streams with several passes in one display frame: lists that saw more recorder epochs than an unowned record lives
    m = re.search(rf"precise: kept {mode}, several passes a display frame: 6 streams, (\d+) list checks, (\d+) corners read back by id as their "
                  r"own record .*, (\d+) lists of 3 or more recorder epochs$", p.stdout, re.M)
    assert m and int(m[1]) >= 30 and int(m[2]) > 500 and int(m[3]) >= 15, p.stdout


@vulkan
@pytest.mark.parametrize("mode", MODES)
def test_no_order_of_switches_resets_and_unseen_stretches_gives_another_frame(program, mode):
    p = run(program, "mix", mode, "0", str(MIX_STREAMS))
    assert f"precise: mix {mode} 0 to {MIX_STREAMS - 1}: " in p.stdout, p.stdout
    print(p.stdout)


@vulkan
@pytest.mark.parametrize("name", sorted(MIX_MUTANTS))
def test_the_random_orders_tell_a_fault(name, tmp_path):
    source, says, changes = MIX_MUTANTS[name]
    text = source.read_text()
    for old, new in changes:
        assert text.count(old) == 1, (name, old)
        text = text.replace(old, new)
    (tmp_path / source.name).write_text(text)
    out = tmp_path / "pc_precise_mutant"
    p = build(out, [tmp_path / source.name])
    assert p.returncode == 0, p.stderr
    p = run(out, "mix", "shadow", "0", str(MIX_STREAMS), check=False)
    assert p.returncode == 1 and "precise: FAIL mix: " in p.stdout and says in p.stdout and "PASS" not in p.stdout, name + "\n" + p.stdout + p.stderr
    print(f"{name}: {p.stdout.strip()}")


def test_the_cost_is_printed(program):
    p = run(program, "bench")
    lines = re.findall(r"^precise: bench: (\d+) quads a frame, every corner recorded: the walk takes ([\d.]+) us with the lookup off, "
                       r"([\d.]+) us on", p.stdout, re.M)
    assert [int(a) for a, _, _ in lines] == [512, 2048, 8192], p.stdout
    print(p.stdout)


@pytest.mark.parametrize("name", sorted(MUTANTS))
def test_a_mutant_fails(name, tmp_path):
    source, old, new, case, needs_vulkan = MUTANTS[name]
    if needs_vulkan and not WITH_VULKAN:
        pytest.skip("run by make pc-vk-select-test")
    text = source.read_text()
    assert text.count(old) == 1, name
    (tmp_path / source.name).write_text(text.replace(old, new))
    out = tmp_path / "pc_precise_mutant"
    p = build(out, [tmp_path / source.name])        # its objects come before the library's
    assert p.returncode == 0, p.stderr
    p = run(out, *case, check=False)
    assert p.returncode == 1 and "precise: FAIL" in p.stdout and "PASS" not in p.stdout, name + "\n" + p.stdout + p.stderr


def test_the_mutations_are_places_of_the_sources():
    for name, (source, old, new, case, _) in MUTANTS.items():
        assert source.read_text().count(old) == 1 and old != new and case, name


def test_every_case_of_the_program_is_run_here():
    """A case added to tests/pc_precise.c and not run by this file would be a check nobody makes."""
    usage = re.search(r'usage: pc_precise ([^\\]+?) \(MODE', (ROOT / "tests/pc_precise.c").read_text()).group(1)
    cases = {part.split()[0] for part in usage.split(" | ")}
    here = Path(__file__).read_text()
    assert cases == {"off", "classes", "stale", "bounds", "owned", "twin", "kept", "mix", "bench"}
    for case in cases:
        assert f'"{case}"' in here, case
