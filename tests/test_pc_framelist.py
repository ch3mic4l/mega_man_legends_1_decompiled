"""The kept frame lists (src/pc/gpu/vk/framelist.c, fed by src/pc/gpu/gpu_select.c; docs/design-2.0/renderer-plan.md, row V10):
tests/pc_framelist.c, one case per run, on synthetic input (no game data, no window).

`make pc-vk-select-test` builds the runtime with MML_VK=1 and runs every case on a Vulkan driver (VK_SWDRIVER=1: the pinned CPU
one); it sets MML_VK_TEST=1. In an ordinary build only `soft` runs (the original renderer keeps nothing): the lists are fed from
the decoder of the Vulkan renderer's input, which an ordinary build never reaches."""
import os
import re
from pathlib import Path
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]
LIB = ROOT / "build/pc/libpcrt.a"
SOURCE = ROOT / "src/pc/gpu/vk/framelist.c"
WITH_VULKAN = os.environ.get("MML_VK_TEST") == "1"
MODES = ("shadow", "vulkan")

pytestmark = pytest.mark.skipif(not LIB.exists() and not WITH_VULKAN, reason="the built PC runtime library is required")
vulkan = pytest.mark.skipif(not WITH_VULKAN, reason="run by make pc-vk-select-test")

# the random streams: SHARDS runs of STREAMS seeds per mode
SHARDS, STREAMS = 4, 40
# seeds a mutant is run on
MUTANT_STREAMS = 30

# The mutations: one line of framelist.c each (the text must be there exactly once).
MUTANTS = {
    "a lost state change": (
        "    memcpy(e->env, env, sizeof(e->env));",
        "    memcpy(e->env, f->info.entries > 1 ? (e - 1)->env : env, sizeof(e->env));"),
    "a lost upload": (
        "        last = add(FRAMELIST_UPLOAD, 0xA0, env, words, n);",
        "        last = NULL; (void)env;"),
    "an entry in the wrong frame": (
        "    last = add(kind, cmd, env, words, n);",
        "    if (kind == FRAMELIST_FILL && frames[cur ^ 1u].info.replayable) { cur ^= 1u; last = add(kind, cmd, env, words, n); cur ^= 1u; }"
        " else { last = add(kind, cmd, env, words, n); }"),
    "the previous list overwritten too early": (
        "    cur ^= 1u;\n    open_list(FRAMELIST_WHOLE, gp1_word);",
        "    frames[cur ^ 1u] = frames[cur];\n    open_list(FRAMELIST_WHOLE, gp1_word);"),
}


def build(out, sources=()):
    return subprocess.run(["gcc", "-std=gnu17", "-O1", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-funsigned-char", "-no-pie",
                           "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections", "-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/gpu",
                           "-Isrc/pc/gpu/vk", "tests/pc_framelist.c", *map(str, sources), str(LIB), "-lm", "-o", str(out)],
                          cwd=ROOT, capture_output=True, text=True)


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    out = tmp_path_factory.mktemp("framelist") / "pc_framelist"
    p = build(out)
    assert p.returncode == 0, p.stderr
    return out


def run(program, *case, check=True):
    env = {k: v for k, v in os.environ.items() if k != "MML_VK_DEVICE"}
    p = subprocess.run([str(program), *case], env=env, capture_output=True, text=True, timeout=1500)
    if check:
        assert p.returncode == 0 and f"framelist: PASS {case[0]}" in p.stdout, p.stdout + p.stderr
    return p



def test_the_original_renderer_keeps_nothing(program):
    p = run(program, "soft")
    assert "gpu_select:" not in p.stderr and "ulkan" not in p.stderr, p.stderr


@vulkan
@pytest.mark.parametrize("mode", MODES)
def test_an_entry_holds_its_state_its_words_and_its_source(program, mode):
    run(program, "entries", mode)


@vulkan
@pytest.mark.parametrize("mode", MODES)
def test_over_the_ceiling_a_list_is_marked_not_cut(program, mode):
    p = run(program, "ceiling", mode)
    assert "over it: counted (16386 entries, 2621443 words asked), not drawn again" in p.stdout, p.stdout


@vulkan
@pytest.mark.parametrize("mode", MODES)
@pytest.mark.parametrize("shard", range(SHARDS))
def test_every_list_drawn_again_is_the_direct_run(program, mode, shard):
    p = run(program, "frames", mode, str(shard * STREAMS), str(STREAMS))
    line = [ln for ln in p.stdout.splitlines() if ln.startswith(f"framelist: frames {mode} ")]
    assert len(line) == 1 and line[0].endswith(": 0 differences"), p.stdout
    m = re.search(r"(\d+) streams, (\d+) lists: drawn again at their flip (\d+) \((\d+) entries; (\d+) partial, (\d+) empty, (\d+) uploads cut\), "
                  r"as the previous list (\d+), in the middle of a frame (\d+); flips nobody watched (\d+), pictures read (\d+), times on "
                  r"the original renderer (\d+) \((\d+) by a failure\)", line[0])
    assert m, line[0]
    n = [int(v) for v in m.groups()]
    # every event occurred and was looked at: a run that checked nothing is a failure
    assert n[0] == STREAMS and min(n) > 0 and n[3] > 3 * n[2], line[0]


@vulkan
@pytest.mark.parametrize("mode", MODES)
def test_the_option_changes_nothing_and_off_calls_nothing(program, mode):
    p = run(program, "twin", mode, "1000", "30")
    assert "30 streams, the option off, on and on with the check: 0 differences; off: 0 calls of framelist.c" in p.stdout, p.stdout
    assert "differing 0" in p.stdout and "framelist: twin time: off " in p.stdout, p.stdout
    assert "differs" not in p.stderr, p.stderr
    m = re.search(r"compared only up to a failure met in Vulkan mode: (\d+) of 30", p.stdout)
    assert m and int(m.group(1)) < 20, p.stdout       # most runs with the check are compared to the end


@vulkan
@pytest.mark.parametrize("name", sorted(MUTANTS))
def test_a_mutant_fails(name, tmp_path):
    old, new = MUTANTS[name]
    text = SOURCE.read_text()
    assert text.count(old) == 1, name
    (tmp_path / "framelist.c").write_text(text.replace(old, new))
    out = tmp_path / "pc_framelist_mutant"
    p = build(out, [tmp_path / "framelist.c"])      # its objects come before the library's
    assert p.returncode == 0, p.stderr
    p = run(out, "frames", "shadow", "0", str(MUTANT_STREAMS), check=False)
    assert p.returncode == 1 and "framelist: FAIL stream" in p.stdout and "PASS" not in p.stdout, name + "\n" + p.stdout + p.stderr


def test_the_mutations_are_lines_of_the_source():
    text = SOURCE.read_text()
    for name, (old, new) in MUTANTS.items():
        assert text.count(old) == 1 and old != new, name
