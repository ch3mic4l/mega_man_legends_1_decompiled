"""tools/next.py: reading a function's .s, blocking rules, scoring and ranking, the roadmap config, the segment
filter and the dupes cache. The .s files are tiny invented ones written here in splat's layout (nothing from the
game); the real-data tests at the end skip when asm/ or the build is absent."""
import json
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import next as nxt  # noqa: E402
import progress  # noqa: E402

FOLDER = "asm/us/main/nonmatchings/game"


def insn(addr, text):
    return f"    /* {addr - 0x80010000 + 0x800:X} {addr:08X} 00000000 */  {text}\n"


def asm_text(name, addr, body=(), jtbls=(), data=(), extra_text=""):
    """A splat-style function `.s`: rodata (jump tables, then data blobs) first, then the text."""
    out = ""
    if jtbls or data:
        out += ".section .rodata\n.align 3\n"
        for sym, a in jtbls:
            out += f"nonmatching {sym}\n\ndlabel {sym}\n    /* 1 {a:08X} 00000000 */ .word .L80020000\nenddlabel {sym}\n\n"
        for sym, a in data:
            out += f"nonmatching {sym}\n\ndlabel {sym}\n    /* 1 {a:08X} */ .asciz \"x\"\nenddlabel {sym}\n\n"
    out += f".section .text\nnonmatching {name}, 0x10\n\nglabel {name}\n"
    for i, line in enumerate(body or ["jr $ra", "nop"]):
        out += insn(addr + 4 * i, line)
    return out + extra_text


def make_unit(tmp_path, funcs, g=32, tiers=None, blobs=(), name="main/game", category="main", source=None):
    """UnitData with the given {function: (addr, body, jtbls, data)} written as .s files under tmp_path, and a C
    file (`source`, default one `INCLUDE_RODATA` line per blob) that the real preprocessor reads with the
    project's include/ (so it needs the build cpp, configure.CPP: skipped without)."""
    if shutil.which(progress.configure.CPP) is None:
        pytest.skip("needs the build cpp (configure.CPP)")
    folder = f"asm/us/{name.split('/')[0]}/nonmatchings/{name.split('/')[1]}"
    d = tmp_path / folder
    d.mkdir(parents=True, exist_ok=True)
    folders, measured = {}, dict(tiers or {})
    for fn, (addr, body, jt, data) in funcs.items():
        (d / f"{fn}.s").write_text(asm_text(fn, addr, body, jt, data))
        folders[fn] = folder
        measured[fn] = ("asm", 4 * len(body or [0, 0]))
    if not (tmp_path / "include").exists():
        (tmp_path / "include").symlink_to(ROOT / "include")
    if source is None:
        source = "".join(f'INCLUDE_RODATA("{folder}", D_{b:08X});\n' for b in blobs)
    src = tmp_path / f"src/{name}.c"
    src.parent.mkdir(parents=True, exist_ok=True)
    src.write_text('#include "include_asm.h"\n' + source)
    for b in blobs:
        (d / f"D_{b:08X}.s").write_text("blob")
    return nxt.UnitData(name, category, f"src/{name}.c", g, measured, folders, tmp_path)


# --- reading a .s ----------------------------------------------------------------------------------------------

def test_parse_counts_instructions_and_calls():
    text = asm_text("func_80011000", 0x80011000, ["addiu $sp, $sp, -0x18", "jal func_80012000", "nop",
                                                 "jal func_80012000", "nop", "jal ResetGraph", "nop",
                                                 "j func_80013000", "nop", "jr $ra", "nop"])
    info = nxt.parse_asm(text, "func_80011000")
    assert info.insns == 11
    assert info.addr == 0x80011000
    assert info.callees == ("func_80012000", "ResetGraph", "func_80013000")     # distinct, in order, tail j included
    assert not info.leaf


def test_leaf_and_local_jumps_and_recursion():
    text = asm_text("func_80011000", 0x80011000, ["beqz $v0, .L80011010", "nop", "j .L80011010", "nop",
                                                 "j func_80011000", "nop", "jr $ra", "nop"])
    info = nxt.parse_asm(text, "func_80011000")
    assert info.leaf                                    # a branch or `j` to a local label / itself is no call
    assert nxt.parse_asm(asm_text("f", 0x80011000, ["jalr $t0", "nop"]), "f").leaf is False


def test_rodata_is_parsed_and_jump_table_use_detected():
    text = asm_text("func_80011000", 0x80011000, ["lw $v0, %lo(jtbl_80010924)($at)", "lw $v1, %lo(jtbl_80010A00)($at)"],
                    jtbls=[("jtbl_80010924", 0x80010924)], data=[("D_80010040", 0x80010040)])
    info = nxt.parse_asm(text, "func_80011000")
    assert info.jtbls == (("jtbl_80010924", 0x80010924),)
    assert info.data == (("D_80010040", 0x80010040),)
    assert info.foreign_jtbls == ("jtbl_80010A00",)     # used, defined nowhere in its .s
    assert info.insns == 2                              # rodata lines are not instructions


def test_include_asm_folders_reads_plain_lines_only():
    text = 'INCLUDE_ASM("asm/x", func_A);\n#ifdef NON_MATCHING\nvoid func_B(void) {}\n#else\nINCLUDE_ASM("asm/y", func_B);\n#endif\n// INCLUDE_ASM("a", func_C);\n'
    assert nxt.include_asm_folders(text) == {"func_A": "asm/x", "func_B": "asm/y"}


# --- blocking -------------------------------------------------------------------------------------------------

def blocked_of(tmp_path, funcs, **kw):
    u = make_unit(tmp_path, funcs, **kw)
    return {c.name: c.blocked for c in nxt.build_candidates([u])}


def test_jump_table_at_4_mod_8_is_blocked_and_at_0_mod_8_is_not(tmp_path):
    blocked = blocked_of(tmp_path, {
        "func_A": (0x80011000, None, [("jtbl_80010920", 0x80010920)], ()),
        "func_B": (0x80011100, None, [("jtbl_80010C54", 0x80010C54)], ()),
        "func_C": (0x80011200, None, (), ()),
    }, blobs=[0x80010000, 0x800102B0])                                  # rodata starts at the first blob
    assert blocked["func_A"] == [] and blocked["func_C"] == []
    assert len(blocked["func_B"]) == 1 and "4 mod 8" in blocked["func_B"][0]


def test_alignment_is_relative_to_the_unit_rodata_start(tmp_path):
    # the unit's rodata starts at 4 mod 8 (an envelope-like object): its 4-mod-8 table is at 0 mod 8 of the object
    blocked = blocked_of(tmp_path, {"func_A": (0x80011000, None, [("jtbl_800114A4", 0x800114A4)], ())})
    assert blocked["func_A"] == []


def test_strings_block_only_behind_a_blob_of_their_file_in_a_g_unit(tmp_path):
    funcs = {"func_A": (0x80011000, None, (), [("D_80010040", 0x80010040)]),
             "func_B": (0x80011100, None, (), [("D_80010500", 0x80010500)])}
    # a blob below both strings: cc1 would emit the C strings ahead of it
    blocked = blocked_of(tmp_path / "below", funcs, blobs=[0x80010000, 0x800102B0])
    assert "INCLUDE_RODATA blob" in blocked["func_A"][0] and "INCLUDE_RODATA blob" in blocked["func_B"][0]
    # the only blob is above the strings: nothing of the file's rodata precedes them
    assert blocked_of(tmp_path / "above", funcs, blobs=[0x80010800]) == {"func_A": [], "func_B": []}
    # a string between two blobs is behind the lower one
    assert blocked_of(tmp_path / "between", {"func_A": funcs["func_A"]}, blobs=[0x80010000, 0x80010100])["func_A"] != []
    # no blob in the file: never blocked (the split files without a blob)
    assert blocked_of(tmp_path / "none", funcs, blobs=[]) == {"func_A": [], "func_B": []}
    # -G0 (LOGO, overlays): rodata is in source order
    assert blocked_of(tmp_path / "g0", funcs, g=0, blobs=[0x80010000, 0x800102B0]) == {"func_A": [], "func_B": []}


def test_a_string_of_unknown_address_is_blocked_only_when_a_blob_exists():
    unit = nxt.UnitData("main/game", "main", "src/main/game.c", 32, {}, {})
    c = nxt.Cand("func_A", "main/game", "main", "src/main/game.c", 8, nxt.AsmInfo(data=(("D_name", None),)))
    assert nxt.block_reasons(c, unit, None, [0x80010000]) != []
    assert nxt.block_reasons(c, unit, None, []) == []


def test_blobs_are_those_of_the_units_own_source(tmp_path):
    a = make_unit(tmp_path, {"func_A": (0x80011000, None, (), [("D_80010040", 0x80010040)])}, name="main/one",
                  blobs=[0x80010000])
    b = make_unit(tmp_path, {"func_B": (0x80021000, None, (), [("D_80020040", 0x80020040)])}, name="main/two",
                  blobs=[0x80020800])
    assert nxt.blob_addresses(a) == [0x80010000] and nxt.blob_addresses(b) == [0x80020800]
    blocked = {c.name: c.blocked for c in nxt.build_candidates([a, b])}
    assert blocked["func_A"] != [] and blocked["func_B"] == []          # one's blob is below its string, two's is above
    # a stale D_*.s in the folder (no INCLUDE_RODATA line for it in the source) is not a blob
    (tmp_path / f"asm/us/main/nonmatchings/two/D_80010000.s").write_text("stale")
    assert nxt.blob_addresses(b) == [0x80020800]
    assert blocked_of(tmp_path / "x", {"func_A": (0x80011000, None, (), [("D_80010040", 0x80010040)])}) == {"func_A": []}


def test_a_unit_without_a_source_file_has_no_blobs(tmp_path):
    u = make_unit(tmp_path, {"func_A": (0x80011000, None, (), ())}, blobs=[0x80010000])
    (tmp_path / u.source).unlink()
    assert nxt.blob_addresses(u) == []


def blobs_of_source(tmp_path, source, **kw):
    u = make_unit(tmp_path, {"func_A": (0x80011000, None, (), ())}, source=source, **kw)
    return nxt.blob_addresses(u)


def test_only_live_include_rodata_invocations_are_blobs(tmp_path):
    inc = lambda a: f'INCLUDE_RODATA("{FOLDER}", D_{a:08X});'
    live = blobs_of_source(tmp_path / "live", inc(0x80010000) + "\n" + inc(0x800102B0) + "\n")
    assert live == [0x80010000, 0x800102B0]
    # a multiline comment, a line comment and `#if 0` hide an invocation
    src = f"/* the blob was converted to C:\n{inc(0x80010000)}\n*/\n// {inc(0x80010100)}\n#if 0\n{inc(0x80010200)}\n#endif\n{inc(0x800102B0)}\n"
    assert blobs_of_source(tmp_path / "hidden", src) == [0x800102B0]
    # a disabled branch of #ifdef / #else counts by the build's own defines (VERSION_US is set, NON_MATCHING is not)
    src = f"#ifdef NON_MATCHING\n{inc(0x80010300)}\n#else\n{inc(0x80010400)}\n#endif\n"
    assert blobs_of_source(tmp_path / "ifdef", src) == [0x80010400]


def test_include_rodata_spelling_does_not_matter(tmp_path):
    src = (f'INCLUDE_RODATA ("{FOLDER}", D_80010000);\n'                           # space before the paren
           f'INCLUDE_RODATA\n(\n    "{FOLDER}",\n    D_80010100\n);\n'              # split over lines
           f'    INCLUDE_RODATA("{FOLDER}",D_80010200) ;\n'                           # indented, no space, space before ;
           f'void f(void) {{ INCLUDE_RODATA("{FOLDER}", D_80010300); }}\n')          # not at the start of a line
    assert blobs_of_source(tmp_path, src) == [0x80010000, 0x80010100, 0x80010200, 0x80010300]


def test_blobs_of_a_g0_unit_are_read_too(tmp_path):
    # LOGO and the overlays are -G0: INCLUDE_RODATA expands to a plain file-scope __asm__ without the hack marker
    src = f'INCLUDE_RODATA("{FOLDER}", D_80010000);\n/* INCLUDE_RODATA("{FOLDER}", D_80010100); */\n'
    assert blobs_of_source(tmp_path / "logo", src, g=0, name="logo/game", category="logo") == [0x80010000]
    assert blobs_of_source(tmp_path / "none", "int x;\n", g=0, name="logo/game", category="logo") == []


def test_a_commented_out_blob_no_longer_blocks_a_string(tmp_path):
    funcs = {"func_A": (0x80011000, None, (), [("D_80010040", 0x80010040)])}
    live = f'INCLUDE_RODATA("{FOLDER}", D_80010000);\n'
    assert blocked_of(tmp_path / "live", funcs, source=live)["func_A"] != []
    assert blocked_of(tmp_path / "commented", funcs, source=f"/*\n{live}*/\n")["func_A"] == []
    assert blocked_of(tmp_path / "spaced", funcs, source=live.replace("INCLUDE_RODATA(", "INCLUDE_RODATA ("))["func_A"] != []


def test_a_failing_preprocess_is_an_error_not_a_silent_no_blob(tmp_path):
    u = make_unit(tmp_path, {"func_A": (0x80011000, None, (), ())}, source='#include "missing_header.h"\n')
    with pytest.raises(nxt.NextError):
        nxt.blob_addresses(u)


# --- callers, callees, TU ------------------------------------------------------------------------------------

def test_callers_and_callee_fraction(tmp_path):
    tiers = {"func_done": ("matching", 8), "func_fn": ("functional", 8)}
    u = make_unit(tmp_path, {
        "func_A": (0x80011000, ["jal func_B", "nop", "jal func_done", "nop", "jal ResetGraph", "nop"], (), ()),
        "func_B": (0x80011100, ["jal func_fn", "nop", "jal func_C", "nop"], (), ()),
        "func_C": (0x80011200, None, (), ()),
    }, tiers=tiers)
    c = {x.name: x for x in nxt.build_candidates([u])}
    assert c["func_B"].callers == 1 and c["func_C"].callers == 1 and c["func_A"].callers == 0
    assert c["func_A"].callee_frac == 0.5 and c["func_A"].game_callees == 2    # func_B pending, func_done done, library ignored
    assert c["func_B"].callee_frac == 0.5
    assert c["func_C"].callee_frac == 1.0 and c["func_C"].game_callees == 0    # nothing to wait for
    assert all(x.tu_left == 3 for x in c.values())


def test_external_tiers_count_for_overlay_callees(tmp_path):
    u = make_unit(tmp_path, {"func_A": (0x80100000, ["jal func_80020000", "nop", "jal func_80020004", "nop"], (), ())},
                  g=0, name="st05/title_intro_raid_scenes", category="ovl-stage")
    c = nxt.build_candidates([u], {"func_80020000": "matching", "func_80020004": "asm"})[0]
    assert c.callee_frac == 0.5


def test_same_named_functions_of_two_overlays_do_not_mix(tmp_path):
    a = make_unit(tmp_path, {"func_A": (0x80100000, ["jal func_B", "nop"], (), ()),
                             "func_B": (0x80100100, None, (), ())}, g=0, name="st01/title_screen", category="ovl-stage")
    b = make_unit(tmp_path, {"func_B": (0x80100100, None, (), ())}, g=0, name="st02/opening_flight_scene", category="ovl-stage")
    c = {(x.unit, x.name): x for x in nxt.build_candidates([a, b])}
    assert c[("st01/title_screen", "func_B")].callers == 1 and c[("st02/opening_flight_scene", "func_B")].callers == 0


def test_units_of_one_link_share_callers_and_callees(tmp_path):
    a = make_unit(tmp_path, {"func_A": (0x80011000, ["jal func_E", "nop"], (), ())}, name="main/game")
    b = make_unit(tmp_path, {"func_E": (0x80068000, None, (), ())}, name="main/game_envelope")
    c = {x.name: x for x in nxt.build_candidates([a, b])}
    assert c["func_E"].callers == 1 and c["func_A"].callee_frac == 0.0


def test_sibling_unit_callee_tiers_do_not_depend_on_the_selection(tmp_path):
    a = make_unit(tmp_path, {"func_A": (0x80011000, ["jal func_E", "nop"], (), ())}, name="main/game")
    b = make_unit(tmp_path, {"func_E": (0x80068000, None, (), ())}, name="main/game_envelope")
    both = {x.name: x for x in nxt.build_candidates([a, b])}
    only_a = {x.name: x for x in nxt.build_candidates([a, b], only={"main/game"})}
    assert list(only_a) == ["func_A"]                                        # candidates: the selected unit only
    assert (only_a["func_A"].callee_frac, only_a["func_A"].game_callees) == \
        (both["func_A"].callee_frac, both["func_A"].game_callees) == (0.0, 1)  # func_E (sibling, ASM) still counts


# --- scoring and ranking ----------------------------------------------------------------------------------------

def cand(name="func_A", insns=10, leaf=True, **kw):
    info = nxt.AsmInfo(addr=0x80011000, insns=insns, callees=() if leaf else ("func_X",))
    c = nxt.Cand(name, "main/game", "main", "src/main/game.c", insns * 4, info)
    for k, v in kw.items():
        setattr(c, k, v)
    return c


def test_smaller_leaf_scores_higher():
    small, big, caller = cand(insns=6), cand(insns=200), cand(insns=6, leaf=False)
    for c in (small, big, caller):
        nxt.score(c)
    assert small.score > caller.score and small.score > big.score
    assert small.factors["size"] > big.factors["size"] and small.factors["leaf"] == 1 and caller.factors["leaf"] == 0


def test_each_factor_moves_the_score_the_right_way():
    base = cand()
    nxt.score(base)
    for attr, better in (("callee_frac", 1.0), ("callers", 20), ("dupes", 20), ("tu_left", 1)):
        worse = cand(callee_frac=0.0) if attr == "callee_frac" else cand(**{attr: 5 if attr == "tu_left" else 0})
        good = cand(**{attr: better})
        nxt.score(worse)
        nxt.score(good)
        assert good.score > worse.score, attr
    penalised = cand()
    penalised.asm.foreign_jtbls = ("jtbl_80100000",)
    nxt.score(penalised)
    assert penalised.score < base.score


def test_factors_stay_in_0_1_and_roadmap_neutral_is_half():
    c = cand(callers=10 ** 6, dupes=10 ** 6, tu_left=1)
    f = nxt.factors_of(c)
    assert all(0.0 <= v <= 1.0 for v in f.values())
    assert f["roadmap"] == nxt.ROADMAP_NEUTRAL
    assert nxt.factors_of(cand(roadmap_tier=1), 7)["roadmap"] == 1.0
    assert nxt.factors_of(cand(roadmap_tier=7), 7)["roadmap"] == 0.0


def test_weights_are_the_only_knob():
    c = cand(insns=6)
    nxt.score(c, weights={k: 0.0 for k in nxt.WEIGHTS} | {"size": 2.0})
    assert c.score == pytest.approx(2.0 * c.factors["size"])


def test_rank_excludes_blocked_by_default_and_puts_them_last_with_all():
    good, better = cand("func_G", insns=8), cand("func_H", insns=4)
    blocked = cand("func_B", insns=2, blocked=["needs T8"])
    for c in (good, better, blocked):
        nxt.score(c)
    assert blocked.score > good.score                       # would win on score alone
    assert [c.name for c in nxt.rank([good, better, blocked])] == ["func_H", "func_G"]
    assert [c.name for c in nxt.rank([blocked, good, better], include_blocked=True)] == ["func_H", "func_G", "func_B"]


def test_rank_ties_break_on_size_then_name():
    a, b, c = cand("func_C", insns=8), cand("func_B", insns=8), cand("func_A", insns=8)
    for x in (a, b, c):
        x.factors, x.score = {}, 1.0
    assert [x.name for x in nxt.rank([a, b, c])] == ["func_A", "func_B", "func_C"]


# --- roadmap config ---------------------------------------------------------------------------------------------

def write_roadmap(tmp_path, text):
    p = tmp_path / "roadmap.yaml"
    p.write_text(text)
    return p


def test_roadmap_rules_match_by_name_range_and_segment(tmp_path):
    tiers, rules = nxt.load_roadmap(write_roadmap(tmp_path, """
tiers: 5
rules:
  - name: "Cd_*"
    tier: 2
  - range: [0x80011000, 0x80011100]
    segment: main
    tier: 1
  - range: [0x80011000, 0x80012000]
    segment: st05
    tier: 4
"""))
    assert tiers == 5 and len(rules) == 3
    assert nxt.roadmap_tier(rules, cand("Cd_read_comb")) == 2
    assert nxt.roadmap_tier(rules, cand("func_A")) == 1                     # addr 0x80011000, segment main
    other = cand("func_A")
    other.asm.addr = 0x80011100
    assert nxt.roadmap_tier(rules, other) is None                           # hi is exclusive; st05 rule is another segment
    other.unit, other.category = "st05/title_intro_raid_scenes", "ovl-stage"
    assert nxt.roadmap_tier(rules, other) == 4                              # by link unit


def test_first_matching_rule_wins(tmp_path):
    _, rules = nxt.load_roadmap(write_roadmap(tmp_path, "rules:\n  - {name: 'func_*', tier: 3}\n  - {name: 'func_A', tier: 1}\n"))
    assert nxt.roadmap_tier(rules, cand("func_A")) == 3


def test_missing_or_empty_roadmap_is_neutral(tmp_path):
    assert nxt.load_roadmap(tmp_path / "nope.yaml") == (7, [])
    assert nxt.load_roadmap(write_roadmap(tmp_path, "# only comments\n")) == (7, [])
    assert nxt.load_roadmap(ROOT / nxt.DEFAULT_ROADMAP)[1] is not None       # the versioned file parses


@pytest.mark.parametrize("text, msg", [
    ("tiers: 1\n", "tiers"),
    ("bogus: 1\n", "unknown key"),
    ("rules:\n  - {name: A, tier: 9}\n", "tier must be"),
    ("rules:\n  - {name: A, range: [1, 2], tier: 1}\n", "exactly one"),
    ("rules:\n  - {tier: 1}\n", "exactly one"),
    ("rules:\n  - {range: [5, 2], tier: 1}\n", "range"),
    ("rules:\n  - {name: A, tier: 1, why: x}\n", "unknown key"),
    ("1: x\nbogus: y\n", "unknown key"),
    ("rules:\n  - {name: A, tier: 1, 1: x, why: y}\n", "unknown key"),
    ("rules:\n  - nope\n", "not a mapping"),
    ("42\n", "top level must be a mapping"),
    ("- a\n- b\n", "top level must be a mapping"),
    ("rules: 3\n", "rules must be a list"),
    ("rules: {a: 1}\n", "rules must be a list"),
    ("tiers: true\n", "tiers"),
    ("rules:\n  - {name: A, tier: true}\n", "tier must be"),
    ("rules:\n  - {name: A, tier: 1, segment: false}\n", "segment must be a nonempty string"),
    ("rules:\n  - {name: A, tier: 1, segment: ''}\n", "segment must be a nonempty string"),
    ("rules:\n  - {name: A, tier: 1, segment: [main]}\n", "segment must be a nonempty string"),
    ("rules: [\n", "invalid YAML"),
    ("a: b: c\n", "invalid YAML"),
])
def test_bad_roadmap_is_refused(tmp_path, text, msg):
    with pytest.raises(nxt.NextError, match=msg):
        nxt.load_roadmap(write_roadmap(tmp_path, text))


# --- segments -------------------------------------------------------------------------------------------------

UNITS = [{"name": "main/game", "category": "main"}, {"name": "main/game_envelope", "category": "main"},
         {"name": "logo/main", "category": "logo"}, {"name": "st05/title_intro_raid_scenes", "category": "ovl-stage"},
         {"name": "st06/area_spawns_and_city_hall_scenes", "category": "ovl-stage"}, {"name": "shl_02/aimed_shot", "category": "ovl-shl"}]


def names(segment):
    return [u["name"] for u in nxt.select_units(UNITS, segment)]


def test_segment_by_category_unit_and_link_unit():
    assert names("main") == ["main/game", "main/game_envelope"]
    assert names("ovl-stage") == ["st05/title_intro_raid_scenes", "st06/area_spawns_and_city_hall_scenes"]
    assert names("main/game_envelope") == ["main/game_envelope"]
    assert names("st05") == ["st05/title_intro_raid_scenes"]
    assert names("logo") == ["logo/main"]


def test_unknown_segment_is_an_error():
    with pytest.raises(nxt.NextError, match="unknown segment"):
        nxt.select_units(UNITS, "st99")


# --- dupes ---------------------------------------------------------------------------------------------------------

def test_apply_dupes_maps_by_link_unit_and_start_address():
    a, b = cand("func_A"), cand("func_B")
    b.asm.addr = 0x80011400
    hit = nxt.apply_dupes([a, b], {"main:2147553280": 5})           # 0x80011000
    assert (a.dupes, b.dupes, hit) == (5, 0, 1)                      # b has no piece at its address: no duplicates
    assert nxt.apply_dupes([a], None) == 0 and a.dupes == 5          # factor off: untouched


def fake_disc(project, dat=("A.BIN",), extract_dir="extract/us/disc"):
    disc = project / extract_dir
    (project / "extract" / "us" / "disc" / "CDDATA" / "DAT").mkdir(parents=True, exist_ok=True)
    disc.mkdir(parents=True, exist_ok=True)
    (disc / "ROCK_NEO.EXE").write_bytes(b"x")
    (disc / "SLUS_006.03").write_bytes(b"y")
    for n in dat:
        (project / "extract/us/disc/CDDATA/DAT" / n).write_bytes(b"z")
    (project / "config").mkdir(exist_ok=True)
    (project / "config" / "disc.us.yaml").write_text(f"extract_dir: {extract_dir}\n")
    (project / "config" / "overlays.us.yaml").write_text("units: []\n")
    (project / "tools").mkdir(exist_ok=True)
    for n in ("dupes.py", "psyq_detect.py", "exeinfo.py", "inventory.py", "mmlarc.py"):
        (project / "tools" / n).write_text("#")


def cached_project(tmp_path):
    fake_disc(tmp_path)
    cache = tmp_path / nxt.DUPES_CACHE
    cache.parent.mkdir(parents=True)
    cache.write_text(json.dumps({"key": nxt.dupes_key(nxt.dupes_inputs(tmp_path)), "copies": {"main:1": 2}}))
    return tmp_path


def test_dupes_cache_is_used_only_while_its_inputs_are_unchanged(tmp_path):
    messages = []
    assert nxt.load_dupes(tmp_path, log=messages.append) is None and "no extracted disc" in messages[0]
    cached_project(tmp_path)
    assert nxt.load_dupes(tmp_path) == {"main:1": 2}
    (tmp_path / "extract/us/disc/CDDATA/DAT/A.BIN").write_bytes(b"changed!")      # input changed: stale
    assert nxt.load_dupes(tmp_path) is None                                        # not this checkout: cannot recompute


def test_dupes_cache_is_stale_when_the_producer_changes(tmp_path, monkeypatch):
    cached_project(tmp_path)
    assert nxt.load_dupes(tmp_path) == {"main:1": 2}
    monkeypatch.setattr(nxt, "DUPES_VERSION", nxt.DUPES_VERSION + 1)
    assert nxt.load_dupes(tmp_path) is None


def test_dupes_cache_is_stale_when_compute_dupes_changes(tmp_path, monkeypatch):
    cached_project(tmp_path)
    monkeypatch.setattr(nxt, "compute_dupes", lambda: {})
    assert nxt.load_dupes(tmp_path) is None


def test_dupes_cache_is_stale_when_the_disc_config_changes(tmp_path):
    cached_project(tmp_path)
    cfg = tmp_path / "config" / "disc.us.yaml"
    cfg.write_text("extract_dir: extract/us/disc  # edited\n")
    assert nxt.load_dupes(tmp_path) is None


def test_dupes_inputs_follow_the_extract_dir_of_the_disc_config(tmp_path):
    fake_disc(tmp_path, extract_dir="elsewhere/disc")
    files = nxt.dupes_inputs(tmp_path)
    assert tmp_path / "elsewhere/disc/ROCK_NEO.EXE" in files and tmp_path / "elsewhere/disc/SLUS_006.03" in files
    key = nxt.dupes_key(files)
    (tmp_path / "elsewhere/disc/ROCK_NEO.EXE").write_bytes(b"other exe")
    assert nxt.dupes_key(nxt.dupes_inputs(tmp_path)) != key


def test_dupes_inputs_none_without_a_readable_disc_config(tmp_path):
    fake_disc(tmp_path)
    (tmp_path / "config" / "disc.us.yaml").write_text("serial: x\n")             # no extract_dir
    assert nxt.dupes_inputs(tmp_path) is None
    (tmp_path / "config" / "disc.us.yaml").unlink()
    assert nxt.dupes_inputs(tmp_path) is None


def test_a_corrupt_dupes_cache_is_ignored(tmp_path):
    fake_disc(tmp_path)
    cache = tmp_path / nxt.DUPES_CACHE
    cache.parent.mkdir(parents=True)
    cache.write_text("{not json")
    assert nxt.load_dupes(tmp_path) is None


# --- docs/hard.md ---------------------------------------------------------------------------------------------------

HARD_MD = """# Hard functions

Free text may mention func_80011000 or ### func_80011001 in the middle of a line.

## LOGO

### func_80011010 (`src/main/game.c`, 0x70 bytes)

Best: 1 differing line.

```c
### func_80011020 (`src/main/game.c`)
```

### func_80011030
### `func_80011040` (`src/ovl/st05/title_intro_raid_scenes.c`, the fade)
#### func_80011050 (`src/main/game.c`)
"""


def test_parse_hard_reads_headings_only():
    got = nxt.parse_hard(HARD_MD)
    assert [(n, src) for n, src, _ in got] == [("func_80011010", "src/main/game.c"), ("func_80011030", None),
                                               ("func_80011040", "src/ovl/st05/title_intro_raid_scenes.c")]
    assert got[0][2] == "func_80011010 (`src/main/game.c`, 0x70 bytes)"


def test_parse_hard_survives_an_unclosed_fence_and_empty_text():
    assert nxt.parse_hard("") == []
    assert nxt.parse_hard("### func_80011010 (`a.c`)\n```\n### func_80011020\n") == [
        ("func_80011010", "a.c", "func_80011010 (`a.c`)")]


def _hard_names(text):
    return [n for n, _, _ in nxt.parse_hard(text)]


def test_parse_hard_fence_needs_the_full_opening_run_to_close():
    # a four-backtick example containing a triple-backtick block: the inner ``` does not close it
    text = ("````md\n```c\n### func_FAKE1 (`a.c`)\n```\n### func_FAKE2 (`a.c`)\n````\n\n### func_REAL (`a.c`)\n")
    assert _hard_names(text) == ["func_REAL"]
    # a longer closing run closes it
    assert _hard_names("```\n### func_FAKE\n`````\n### func_REAL\n") == ["func_REAL"]


def test_parse_hard_closing_fence_takes_no_trailing_text():
    text = "```c\n```text\n### func_FAKE\n```\n### func_REAL\n"
    assert _hard_names(text) == ["func_REAL"]
    assert _hard_names("```c\n``` \t\n### func_REAL\n") == ["func_REAL"]     # trailing whitespace is fine


def test_parse_hard_tilde_fences_and_mixed_characters():
    assert _hard_names("~~~~\n~~~\n### func_FAKE\n~~~~\n### func_REAL\n") == ["func_REAL"]
    assert _hard_names("~~~\n```\n### func_FAKE\n```\n~~~ x\n### func_FAKE2\n~~~\n### func_REAL\n") == ["func_REAL"]
    assert _hard_names("```\n~~~\n### func_FAKE\n```\n### func_REAL\n") == ["func_REAL"]


def test_parse_hard_fence_indentation_and_info_strings():
    assert _hard_names("   ```\n### func_FAKE\n   ```\n### func_REAL\n") == ["func_REAL"]
    # four spaces of indent is an indented code block, not a fence: the heading line after it still counts
    assert _hard_names("    ```\n### func_REAL\n") == ["func_REAL"]
    # an indented closing line (4 spaces) does not close
    assert _hard_names("```\n### func_FAKE\n    ```\n### func_FAKE2\n```\n### func_REAL\n") == ["func_REAL"]
    # a backtick fence's info string cannot contain a backtick: this is inline code, not a fence
    assert _hard_names("``` a`b\n### func_REAL\n") == ["func_REAL"]


def test_apply_hard_matches_the_name_and_the_c_file():
    entries = nxt.parse_hard(HARD_MD)
    here, other_unit, unscoped, plain = (cand("func_80011010"), cand("func_80011010", source="src/ovl/st05/title_intro_raid_scenes.c"),
                                         cand("func_80011030", source="src/ovl/st05/title_intro_raid_scenes.c"), cand("func_80011000"))
    nxt.apply_hard([here, other_unit, unscoped, plain], entries)
    assert "docs/hard.md" in here.hard and "0x70 bytes" in here.hard
    assert not other_unit.hard                      # same name, a C file the heading does not name
    assert unscoped.hard                            # no path in the heading: every unit
    assert not plain.hard                           # only mentioned in free text


def test_rank_excludes_hard_by_default_and_marks_it_with_all():
    good, hard = cand("func_G", insns=10), cand("func_H", insns=2, hard="logged in docs/hard.md: func_H")
    for c in (good, hard):
        nxt.score(c)
    assert hard.score > good.score
    assert [c.name for c in nxt.rank([good, hard])] == ["func_G"]
    assert [c.name for c in nxt.rank([hard, good], include_blocked=True)] == ["func_G", "func_H"]
    both = cand("func_B", insns=2, blocked=["needs T8"], hard="logged")
    nxt.score(both)
    assert nxt.rank([both]) == [] and nxt.rank([both], include_blocked=True) == [both]


def write_project_hard(tmp_path, text):
    (tmp_path / "docs").mkdir(exist_ok=True)
    (tmp_path / "docs/hard.md").write_text(text)
    return tmp_path


def test_load_hard_reads_the_project_file_and_tolerates_its_absence(tmp_path):
    assert nxt.load_hard(tmp_path) == []
    assert [e[0] for e in nxt.load_hard(write_project_hard(tmp_path, HARD_MD))] == [
        "func_80011010", "func_80011030", "func_80011040"]


def test_load_hard_also_reads_the_split_files(tmp_path):
    write_project_hard(tmp_path, HARD_MD)
    (tmp_path / "docs/hard-zz.md").write_text("### func_80012000 (`src/main/game.c`, split)\n```\n### func_80012001\n```\n")
    (tmp_path / "docs/hard-aa.md").write_text("### func_80013000\n")
    (tmp_path / "docs/hardly.md").write_text("### func_80014000\n")           # not hard-*.md
    got = nxt.load_hard(tmp_path)
    assert [(e[0], e[3]) for e in got] == [
        ("func_80011010", "docs/hard.md"), ("func_80011030", "docs/hard.md"), ("func_80011040", "docs/hard.md"),
        ("func_80013000", "docs/hard-aa.md"), ("func_80012000", "docs/hard-zz.md")]
    split, plain, main_ = cand("func_80012000"), cand("func_80012001"), cand("func_80011010")
    nxt.apply_hard([split, plain, main_], got)
    assert split.hard.startswith("logged in docs/hard-zz.md: func_80012000")
    assert main_.hard.startswith("logged in docs/hard.md: ")
    assert not plain.hard                                                       # fenced in the split file


def test_load_hard_works_with_only_split_files(tmp_path):
    (tmp_path / "docs").mkdir()
    (tmp_path / "docs/hard-x.md").write_text("### func_80015000\n")
    assert [e[0] for e in nxt.load_hard(tmp_path)] == ["func_80015000"]


def test_load_hard_reads_moved_logs_alongside_legacy_logs(tmp_path):
    write_project_hard(tmp_path, HARD_MD)
    (tmp_path / "docs/hard").mkdir()
    (tmp_path / "docs/hard/hard-m7-retry.md").write_text("### func_80016000\n")
    (tmp_path / "docs/hard-other.md").write_text("### func_80017000\n")
    (tmp_path / "docs/hard/unrelated.md").write_text("### func_80018000\n")
    got = nxt.load_hard(tmp_path)
    assert [(e[0], e[3]) for e in got][-2:] == [
        ("func_80017000", "docs/hard-other.md"),
        ("func_80016000", "docs/hard/hard-m7-retry.md")]


# --- output -----------------------------------------------------------------------------------------------------

def test_table_and_json_carry_names_sizes_scores_and_blocked_marks():
    c = cand("func_A", insns=6, callers=2, dupes=3)
    b = cand("func_B", blocked=["jtbl_80010C54 at 4 mod 8"])
    for x in (c, b):
        nxt.score(x)
    table = nxt.format_table([c, b], explain=True)
    assert "func_A" in table and "2 callers" in table and "3 dupes" in table and "leaf" in table
    assert "BLOCKED: jtbl_80010C54" in table and "size " in table
    d = nxt.as_dict(c)
    assert d["function"] == "func_A" and d["bytes"] == 24 and d["address"] == "0x80011000"
    assert d["hard"] is None
    json.dumps(d)


def test_table_and_json_mark_hard_functions():
    h = cand("func_H", hard="logged in docs/hard.md: func_H (`src/main/game.c`)")
    nxt.score(h)
    assert "HARD: logged in docs/hard.md: func_H" in nxt.format_table([h])
    d = nxt.as_dict(h)
    assert d["hard"].startswith("logged in docs/hard.md") and d["blocked"] == []


# --- real data -----------------------------------------------------------------------------------------------------

needs_project = pytest.mark.skipif(
    not (ROOT / "objdiff.json").is_file() or not (ROOT / "expected" / "us").is_dir()
    or not (ROOT / "asm" / "us" / "main" / "nonmatchings").is_dir() or shutil.which(progress.configure.CPP) is None,
    reason="needs asm/, expected/ and objdiff.json (make, make expected)")


@needs_project
def test_real_main_top_is_asm_and_unblocked():
    top, info = nxt.run(ROOT, "main", 10, use_dupes=False)
    assert len(top) == min(10, info["candidates"] - info["blocked"] - info["hard"])       # empty since 22e446514, befe1c3d7 and d74f885d5: main has no asm left
    units = {u["name"]: u for u in progress.load_units(ROOT)}
    main_units = [u for u in units.values() if u["category"] == "main"]
    assert info["candidates"] == sum(tier == "asm" for u in main_units for tier, _ in progress.measure_unit(ROOT, u).values())
    for c in top:
        assert not c.blocked and progress.measure_unit(ROOT, units[c.unit])[c.name][0] == "asm"
    assert "Stage_set_city_hall_return_entry_sound_id" not in [c.name for c in top]                     # already C
    assert not top or top[0].score >= top[-1].score


@needs_project
def test_real_main_blocked_functions_are_the_4_mod_8_tables_and_strings_behind_a_blob():
    top, info = nxt.run(ROOT, "main", 5000, include_blocked=True, use_dupes=False)
    blocked = [c for c in top if c.blocked]
    assert len(blocked) == info["blocked"]
    assert all("T8" in r or "INCLUDE_RODATA blob" in r for c in blocked for r in c.blocked)
    marked = [c for c in top if c.blocked or c.hard]        # `rank` puts the blocked and the HARD ones after the rest
    assert [c.name for c in top][: len(top) - len(marked)] == [c.name for c in top if not (c.blocked or c.hard)]
    assert "Stage_set_city_hall_return_entry_sound_id" not in [c.name for c in top]


@needs_project
def test_real_callee_factor_is_the_same_under_category_and_unit_selection():
    by_cat = {(c.unit, c.name): c for c in nxt.run(ROOT, "main", 5000, include_blocked=True, use_dupes=False)[0]}
    for unit in {u for u, _ in by_cat}:
        by_unit = {(c.unit, c.name): c for c in nxt.run(ROOT, unit, 5000, include_blocked=True, use_dupes=False)[0]}
        assert by_unit
        for k, c in by_unit.items():
            assert (c.callee_frac, c.game_callees, c.callers) == (by_cat[k].callee_frac, by_cat[k].game_callees,
                                                                  by_cat[k].callers), k


def test_real_logo_and_a_link_unit_run():
    top, info = nxt.run(ROOT, "logo", 3, include_blocked=True, use_dupes=False)      # none left since aebe75437 (func_80011DA8)
    assert len(top) == min(3, info["candidates"]) and info["blocked"] == 0
    links = sorted({u["name"].split("/")[0] for u in progress.load_units(ROOT) if u["category"] == "ovl-stage"})
    for link in links[:3]:                                      # the first with an open function; only three, as an empty pool walks every link (97 s)
        top, _ = nxt.run(ROOT, link, 3, include_blocked=True, use_dupes=False)
        if top:
            break
    assert all(c.unit.split("/")[0] == link for c in top)                            # no stage link unit has an open function now


@needs_project
def test_cli_exit_codes_and_json(capsys):
    assert nxt.main(["--segment", "nope", "--no-dupes"]) == 2
    assert nxt.main(["--segment", "logo", "-n", "2", "--all", "--json", "--no-dupes"]) == 0
    out = json.loads(capsys.readouterr().out)
    assert len(out["functions"]) == min(2, out["info"]["candidates"]) and out["info"]["segment"] == "logo"


@needs_project
def test_real_logo_hard_functions_are_left_out_and_listed_with_all():
    logged = {n for n, *_ in nxt.load_hard(ROOT) if n.startswith("func_800")}
    assert "func_80011DA8" in logged
    top, info = nxt.run(ROOT, "logo", 50, use_dupes=False)
    assert not logged & {c.name for c in top}
    every, info = nxt.run(ROOT, "logo", 50, include_blocked=True, use_dupes=False)
    hard = {c.name for c in every if c.hard}
    assert hard <= logged and info["hard"] == len(hard)                         # func_80011DA8 is logged but FUNCTIONAL since aebe75437: not a candidate


def test_unit_g_is_the_files_own(tmp_path):
    """The -G-file blocking rule (docs/rodata.md) uses the C file's -G: main's loader file is -G0, the rest -G32."""
    assert nxt.unit_g("main/cd_loader", "src/main/cd_loader.c") == 0
    assert nxt.unit_g("main/game", "src/main/game.c") == 32
    assert nxt.unit_g("st05/title_intro_raid_scenes", "src/ovl/st05/title_intro_raid_scenes.c") == 0


def test_rung_names_are_the_asm_and_c_names_of_that_rung_only(tmp_path):
    p = tmp_path / "f.json"
    p.write_text(json.dumps({"rungs": [{"name": "boot", "asm_names": ["a"], "c_names": ["c"]},
                                       {"name": "title", "asm_names": ["a", "b"], "c_names": ["c", "d"]}]}))
    assert nxt.load_rung(p, "boot") == {"a", "c"}
    assert nxt.load_rung(p, "title") == {"a", "b", "c", "d"}
    with pytest.raises(nxt.NextError, match="no rung 'menu'.*boot, title"):
        nxt.load_rung(p, "menu")
    with pytest.raises(nxt.NextError, match="redux_fncov.py --json"):
        nxt.load_rung(tmp_path / "missing.json", "boot")
    p.write_text("{")
    with pytest.raises(nxt.NextError, match="not a function-coverage JSON"):
        nxt.load_rung(p, "boot")


# --- the copy count counts a table access with an index (m7-families15) ------------------------------------------------

@pytest.mark.skipif(not (ROOT / "extract").is_dir(), reason="needs the extracted disc (make extract)")
def test_real_indexed_table_access_copies_are_counted():
    """The 224 B quad emitter (`lui $at,%hi(T); addu $at,$at,$i; lbu %lo(T)($at)` twice) is in five overlays that differ in relocations only: each shows four copies."""
    copies = nxt.compute_dupes()
    for unit, start in (("st19", 0x80109A38), ("st10", 0x8010A584), ("st0b", 0x8010F3B8), ("st17", 0x801105F8), ("st06", 0x8011C0CC)):
        assert copies.get(f"{unit}:{start}") == 4, (unit, hex(start))
