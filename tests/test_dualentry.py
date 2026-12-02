"""Tests for tools/dualentry.py, the lint of rule [M42] (dual entries, PS1_ENTRY_ALIAS). Synthetic units only: made-up function
layouts and hand-encoded MIPS words (jr/j/jal/branches and a filler), no game data (docs/legal.md). One test per failure kind,
the two sweeps' findings, and the passing pending / live states of both forms."""
import io
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import dualentry as de  # noqa: E402

BASE = 0x80100000
JR, NOP, FILL = 0x03E00008, 0, 0x24420001            # jr $ra; nop; addiu $v0, $v0, 1


def jal(t):
    return 0x0C000000 | ((t >> 2) & 0x03FFFFFF)


def j(t):
    return 0x08000000 | ((t >> 2) & 0x03FFFFFF)


def bne(pc, t):
    return 0x14800000 | (((t - pc - 4) >> 2) & 0xFFFF)   # bne $a0, $zero, t


def unit(funcs, data=(), name="stxx", objects=(), extern=()):
    """funcs: [(name, addr, words, game)]; data: [(addr, word)]."""
    fs, words = [], dict(data)
    for fname, addr, ws, game in funcs:
        fs.append(de.Func(fname, addr, 4 * len(ws), game))
        for i, w in enumerate(ws):
            words.setdefault(addr + 4 * i, w)
    return de.Unit(name, fs, words, extern, objects)


HOST, TAIL, CALLER = BASE, BASE + 32, BASE + 48


def pending_form_i():
    """A host whose code runs on into its tail (a second symbol) and jumps into the tail's middle; a caller that calls the tail."""
    return unit([("host", HOST, [FILL, j(TAIL + 8), FILL, FILL, FILL, FILL, FILL, FILL], True),
                 ("tail", TAIL, [FILL, FILL, JR, NOP], True),
                 ("caller", CALLER, [jal(TAIL), NOP, JR, NOP], True)])


def live_form_i():
    """The same bytes after the promotion: the host's symbol covers the tail, which is an alias symbol at host + 32."""
    return unit([("host", HOST, [FILL, j(TAIL + 8), FILL, FILL, FILL, FILL, FILL, FILL, FILL, FILL, JR, NOP], True),
                 ("tail", TAIL, [FILL, FILL, JR, NOP], True),
                 ("caller", CALLER, [jal(TAIL), NOP, JR, NOP], True)])


SITE_I = {"id": "T1", "unit": "stxx", "file": "src/ovl/stxx/a.c", "entry": "tail", "owner": "host", "offset": 32, "size": 16,
          "pc": "STOP"}
ALIAS_I = dict(unit="stxx", file="src/ovl/stxx/a.c", alias="tail", owner="host", offset=32, size=16, pc="STOP")

IDLE, ENTRY, BODY = BASE, BASE + 12, BASE + 16
SITE_II = {"id": "T2", "unit": "stxx", "file": "src/ovl/stxx/a.c", "entry": "face", "owner": "idle", "offset": 12, "size": 20,
           "pc": "FORWARD", "target": "face_body"}
ALIAS_II = dict(unit="stxx", file="src/ovl/stxx/a.c", alias="face", owner="idle", offset=12, size=20, pc="FORWARD",
                target="face_body")


def live_form_ii(prefix=NOP):
    """idle (16 B) ends in jr + a nop delay slot; face_body (16 B) follows; the alias `face` is the nop plus the body (20 B)."""
    return unit([("idle", IDLE, [FILL, FILL, JR, prefix], True),
                 ("face_body", BODY, [FILL, FILL, JR, NOP], True),
                 ("face", ENTRY, [prefix, FILL, FILL, JR, NOP], True),
                 ("caller", BASE + 64, [jal(ENTRY), NOP, JR, NOP], True)],
                data=[(BASE + 0x100, BASE + 64), (BASE + 0x104, BODY), (BASE + 0x108, BASE + 64)])


def run(u, sites, aliases=(), c_funcs=None, split=None):
    split = {(s["unit"], s["entry"]): u_addr(u, s["entry"]) for s in sites} if split is None else split
    return de.check({u.name: u}, sites, [de.Alias(**a) for a in aliases], c_funcs, split)


def u_addr(u, name):
    return next((f.addr for f in u.funcs if f.name == name), None)


def kinds(failures):
    return sorted(k for k, _ in failures)


# --- passing states ----------------------------------------------------------------------------------------------------------------

def test_pending_site_covers_its_findings():
    failures, states, findings, _ = run(pending_form_i(), [SITE_I])
    assert failures == []
    assert states["T1"][0] == "pending" and "2 sweep finding(s)" in states["T1"][1]
    assert sorted(f.kind for f in findings) == ["branch-into", "runs-past-end"]


def test_live_form_i_has_no_findings_and_its_bounds_hold():
    failures, states, findings, _ = run(live_form_i(), [SITE_I], [ALIAS_I], {("stxx", "src/ovl/stxx/a.c"): {"host", "caller"}})
    assert failures == [] and findings == []
    assert states["T1"][0] == "live" and "form (i) inside, bounds hold" in states["T1"][1]


def test_live_form_ii_has_no_findings_and_its_bounds_hold():
    failures, states, findings, _ = run(live_form_ii(), [SITE_II], [ALIAS_II],
                                        {("stxx", "src/ovl/stxx/a.c"): {"idle", "face_body", "caller"}})
    assert failures == [] and findings == []             # the table word names face_body's start; the jal names the alias
    assert states["T2"][0] == "live" and "form (ii) shared prefix, bounds hold" in states["T2"][1]


# --- one test per failure kind -----------------------------------------------------------------------------------------------------

def test_unlisted_alias_fails():
    failures, _, _, _ = run(live_form_i(), [], [ALIAS_I])
    assert "unlisted-alias" in kinds(failures)
    assert "overlap" in " ".join(t for _, t in failures)  # and its symbol is an undeclared overlap: a new dual entry


@pytest.mark.parametrize("change", [{"owner": "caller"}, {"offset": 28}, {"size": 12}, {"pc": "FORWARD", "target": "caller"},
                                    {"file": "src/ovl/stxx/b.c"}])
def test_alias_line_that_differs_from_its_row_fails(change):
    failures, _, _, _ = run(live_form_i(), [SITE_I], [{**ALIAS_I, **change}])
    assert "alias-mismatch" in kinds(failures)


def test_the_same_alias_twice_fails():
    failures, _, _, _ = run(live_form_i(), [SITE_I], [ALIAS_I, ALIAS_I])
    assert "alias-mismatch" in kinds(failures)


def bounds_texts(u, site, alias, c_funcs=None):
    failures, _, _, _ = run(u, [site], [alias], c_funcs)
    return [t for k, t in failures if k == "bounds"]


def test_bounds_offset_outside_the_owner():
    site = {**SITE_I, "offset": 48}
    assert any("outside the owner" in t for t in bounds_texts(live_form_i(), site, {**ALIAS_I, "offset": 48}))


def test_bounds_offset_not_a_multiple_of_4():
    site = {**SITE_I, "offset": 30}
    assert any("not a multiple of 4" in t for t in bounds_texts(live_form_i(), site, {**ALIAS_I, "offset": 30}))


def test_bounds_form_i_past_the_owners_end():
    # the host's C is short of the whole function (DE3 today: 160 B of 172): the line is refused until it covers the tail
    u = unit([("host", HOST, [FILL] * 8 + [JR, NOP], True), ("tail", TAIL, [JR, NOP, JR, NOP], True)])
    texts = bounds_texts(u, SITE_I, ALIAS_I)
    assert any("form (i) needs offset + size <= sizeof(owner): 32 + 16 > 40" in t for t in texts)


def test_bounds_alias_symbol_not_at_owner_plus_offset():
    u = live_form_i()
    next(f for f in u.funcs if f.name == "tail").addr = TAIL + 4
    assert any("not owner + offset" in t for t in bounds_texts(u, SITE_I, ALIAS_I))


def test_bounds_owner_must_be_plain_c_of_the_file():
    texts = bounds_texts(live_form_i(), SITE_I, ALIAS_I, {("stxx", "src/ovl/stxx/a.c"): {"caller"}})
    assert any("the owner host is not plain C" in t for t in texts)


def test_bounds_missing_symbols():
    u = unit([("tail", TAIL, [FILL, FILL, JR, NOP], True)])
    assert any("is no function symbol" in t for t in bounds_texts(u, SITE_I, ALIAS_I))
    u = unit([("host", HOST, [FILL] * 10 + [JR, NOP], True)])
    assert any("has no function symbol tail" in t for t in bounds_texts(u, SITE_I, ALIAS_I))


def test_bounds_stop_is_form_i_only_and_forward_is_form_ii_only():
    # FORWARD on an alias that lies inside its owner
    site = {**SITE_I, "pc": "FORWARD", "target": "caller"}
    texts = bounds_texts(live_form_i(), site, {**ALIAS_I, "pc": "FORWARD", "target": "caller"})
    assert any("FORWARD is form (ii) only" in t for t in texts)
    # STOP on an alias that runs past its owner
    site = {**SITE_II, "pc": "STOP"}
    site.pop("target")
    alias = {**ALIAS_II, "pc": "STOP", "target": None}
    assert any("form (i) needs offset + size <= sizeof(owner)" in t for t in bounds_texts(live_form_ii(), site, alias))


def test_bounds_form_ii_prefix_must_be_nops():
    texts = bounds_texts(live_form_ii(prefix=FILL), SITE_II, ALIAS_II)
    assert any("is not a nop" in t for t in texts)


def test_bounds_form_ii_total_and_target_position():
    site = {**SITE_II, "size": 16}
    texts = bounds_texts(live_form_ii(), site, {**ALIAS_II, "size": 16})
    assert any("offset + size == sizeof(owner) + sizeof(target): 12 + 16 != 16 + 16" in t for t in texts)
    site = {**SITE_II, "target": "caller"}
    texts = bounds_texts(live_form_ii(), site, {**ALIAS_II, "target": "caller"})
    assert any("does not start at the owner's end" in t for t in texts)


def test_bounds_offset_and_size_must_be_numbers():
    aliases = de.source_aliases("stxx", "src/ovl/stxx/a.c", "PS1_ENTRY_ALIAS(tail, host, OFF, 16, STOP);\n")
    failures, _, _, _ = de.check({"stxx": live_form_i()}, [SITE_I], aliases, None, {("stxx", "tail"): TAIL})
    assert any(k == "bounds" and "plain numbers" in t for k, t in failures)


def test_split_mismatch_of_a_live_alias():
    failures, _, _, _ = run(live_form_i(), [SITE_I], [ALIAS_I], split={("stxx", "tail"): TAIL + 4})
    assert kinds(failures) == ["split-mismatch"]
    failures, _, _, _ = run(live_form_i(), [SITE_I], [ALIAS_I], split={("stxx", "tail"): None})
    assert kinds(failures) == ["split-mismatch"]
    u = live_form_i()
    next(f for f in u.funcs if f.name == "tail").size = 12          # the alias's .size differs from the row's (the split's)
    failures, _, _, _ = run(u, [SITE_I], [ALIAS_I])
    assert kinds(failures) == ["split-mismatch"]


def test_split_mismatch_of_a_pending_row():
    failures, _, _, _ = run(pending_form_i(), [{**SITE_I, "size": 20}])
    assert kinds(failures) == ["split-mismatch"]


def test_new_dual_entry_runs_past_end_and_branch_into():
    failures, _, _, _ = run(pending_form_i(), [])
    assert kinds(failures) == ["new-dual-entry", "new-dual-entry"]
    assert any("runs on into tail" in t for _, t in failures) and any("enters tail + 8" in t for _, t in failures)


def test_new_dual_entry_interior_jal():
    u = unit([("f", BASE, [FILL, FILL, JR, NOP], True), ("g", BASE + 16, [jal(BASE + 4), NOP, JR, NOP], True)])
    failures, _, _, _ = run(u, [])
    assert kinds(failures) == ["new-dual-entry"] and "jal at 0x80100010 (g) enters f + 4" in failures[0][1]


def test_new_dual_entry_conditional_branch_into_another_function():
    u = unit([("f", BASE, [bne(BASE, BASE + 24), NOP, JR, NOP], True), ("g", BASE + 16, [FILL, FILL, JR, NOP], True)])
    failures, _, _, _ = run(u, [])
    assert kinds(failures) == ["new-dual-entry"] and "branch at 0x80100000 (f) enters g + 8" in failures[0][1]


def test_new_dual_entry_table_word_inside_a_function():
    fs = [("f", BASE, [FILL, FILL, JR, NOP], True), ("g", BASE + 16, [FILL, FILL, JR, NOP], True)]
    table = [(BASE + 0x100, BASE), (BASE + 0x104, BASE + 20), (BASE + 0x108, BASE + 16)]
    failures, _, findings, _ = run(unit(fs, table), [])
    assert kinds(failures) == ["new-dual-entry"] and "holds 0x80100014 = g + 4" in failures[0][1]
    assert [f.kind for f in findings] == ["interior-word"]


def test_new_dual_entry_undeclared_overlapping_symbols():
    failures, _, _, _ = run(live_form_i(), [])
    assert kinds(failures) == ["new-dual-entry"] and "overlaps host" in failures[0][1]


def test_stale_site_without_its_symbol_or_without_findings():
    u = unit([("host", HOST, [FILL] * 6 + [JR, NOP], True), ("tail", TAIL, [FILL, FILL, JR, NOP], True)])
    failures, _, _, _ = run(u, [SITE_I])                 # two closed functions: nothing dual about them
    assert kinds(failures) == ["stale-site"] and "no sweep finding belongs to it" in failures[0][1]
    failures, _, _, _ = run(unit([("host", HOST, [FILL] * 6 + [JR, NOP], True)]), [SITE_I])
    assert kinds(failures) == ["stale-site"] and "no function symbol tail" in failures[0][1]
    failures, _, _, _ = de.check({}, [SITE_I], [])
    assert kinds(failures) == ["stale-site"] and "no ELF for unit stxx" in failures[0][1]


# --- what the sweeps leave alone ---------------------------------------------------------------------------------------------------

def test_library_code_is_counted_but_never_fails():
    u = unit([("lib_a", BASE, [FILL, FILL, FILL, FILL], False), ("lib_b", BASE + 16, [jal(BASE + 8), NOP, JR, NOP], False)])
    failures, _, findings, _ = run(u, [])
    assert failures == [] and sorted(f.kind for f in findings) == ["interior-jal", "runs-past-end"]
    assert not any(f.game for f in findings)


def test_game_call_into_library_interior_fails():
    u = unit([("lib_a", BASE, [FILL, FILL, JR, NOP], False), ("g", BASE + 16, [jal(BASE + 8), NOP, JR, NOP], True)])
    assert kinds(run(u, [])[0]) == ["new-dual-entry"]


def test_overlay_call_into_the_interior_of_a_main_function_fails():
    main_f = [de.Func("Main_fn", 0x80010000, 16, True)]
    u = unit([("g", BASE, [jal(0x80010008), NOP, JR, NOP], True)], extern=main_f)
    failures, _, _, _ = run(u, [])
    assert kinds(failures) == ["new-dual-entry"] and "enters Main_fn + 8" in failures[0][1]
    u = unit([("g", BASE, [jal(0x80010000), NOP, JR, NOP], True)], extern=main_f)
    assert run(u, [])[0] == []


def test_tail_jump_to_a_function_start_is_counted_not_a_finding():
    u = unit([("f", BASE, [FILL, FILL, j(BASE + 16), NOP], True), ("g", BASE + 16, [FILL, FILL, JR, NOP], True)])
    failures, _, findings, counts = run(u, [])
    assert failures == [] and findings == [] and counts["stxx"]["tail jumps"] == 1


def test_trailing_alignment_nops_inside_a_symbol_do_not_count_as_running_on():
    u = unit([("f", BASE, [FILL, FILL, JR, NOP, NOP, NOP], True)])
    assert run(u, [])[2] == []


def test_words_that_are_not_a_handler_table_are_coincidental():
    fs = [("f", BASE, [FILL, FILL, JR, NOP], True), ("g", BASE + 16, [FILL] * 6 + [JR, NOP], True)]
    cases = {
        "jump table (no start in the run)": [(BASE + 0x100, BASE + 20), (BASE + 0x104, BASE + 24), (BASE + 0x108, BASE + 28)],
        "one start only": [(BASE + 0x100, BASE), (BASE + 0x104, BASE + 20)],
        "a lone packed word": [(BASE + 0x100, 0x00101E00), (BASE + 0x104, BASE + 20), (BASE + 0x108, 0x00181D00)],
        "unaligned value": [(BASE + 0x100, BASE), (BASE + 0x104, BASE + 21), (BASE + 0x108, BASE + 16)],
    }
    for label, table in cases.items():
        failures, _, findings, _ = run(unit(fs, table), [])
        assert failures == [] and findings == [], label
    # a table ends where the next data symbol starts: two starts, then another object's first word
    table = [(BASE + 0x100, BASE), (BASE + 0x104, BASE + 16), (BASE + 0x108, BASE + 20)]
    failures, _, _, counts = run(unit(fs, table, objects=[BASE + 0x100, BASE + 0x108]), [])
    assert failures == [] and counts["stxx"]["coincidental words"] == 1
    assert kinds(run(unit(fs, table, objects=[BASE + 0x100]), [])[0]) == ["new-dual-entry"]


# --- parsing -----------------------------------------------------------------------------------------------------------------------

def test_source_aliases_reads_both_arms_and_skips_comments():
    text = """
/* PS1_ENTRY_ALIAS(commented, host, 4, 8, STOP); */
// PS1_ENTRY_ALIAS(also_commented, host, 4, 8, STOP);
PS1_ENTRY_ALIAS(tail, host, 208, 0x3C, STOP);
    PS1_ENTRY_ALIAS(face, idle, 28, 192, FORWARD(face_body));
"""
    got = [(a.alias, a.owner, a.offset, a.size, a.pc, a.target) for a in de.source_aliases("stxx", "a.c", text)]
    assert got == [("tail", "host", 208, 60, "STOP", None), ("face", "idle", 28, 192, "FORWARD", "face_body")]


# every use of the word is accounted for: the one spelling the lint reads, or an `unparsed-alias` failure (m7-dualentry2 review #1)

UNPARSED = [
    "PS1_ENTRY_ALIAS(tail, host, (0), 8, STOP);",                    # the review's example: a parenthesised offset
    "PS1_ENTRY_ALIAS(tail, host, 4 + 4, 8, STOP);",                  # a numeric expression as the offset
    "PS1_ENTRY_ALIAS(tail, host, 8, 2 * 4, STOP);",                  # ... and as the size
    "PS1_ENTRY_ALIAS(tail, host, 8, sizeof(int), STOP);",
    "PS1_ENTRY_ALIAS(tail, host, -8, 8, STOP);",
    "PS1_ENTRY_ALIAS(tail, host, 8, 8, FORWARD((body)));",
    "PS1_ENTRY_ALIAS(tail, host, 8, 8, HALT);",                      # an unknown PC arm
    "PS1_ENTRY_ALIAS(tail, host, 8, STOP);",                         # an argument missing
    "PS1_ENTRY_ALIAS(tail, host, 8, \\\n    8, STOP);",              # a line continuation inside the line
    "PS1_ENTRY_ALIAS(tail, host, 8, 8, STOP",                        # never closed
    "#define TAIL_ALIAS PS1_ENTRY_ALIAS\nTAIL_ALIAS(tail, host, 8, 8, STOP);",   # the word without its arguments: a wrapper
    "WRAP(PS1_ENTRY_ALIAS, tail, host, 8, 8, STOP);",
]


@pytest.mark.parametrize("text", UNPARSED)
def test_a_use_the_scan_cannot_parse_is_a_failure_not_a_skip(text):
    aliases, failures = de.scan_aliases("stxx", "src/ovl/stxx/a.c", "void host(void) {}\n" + text + "\n")
    assert aliases == []
    assert [k for k, _ in failures] == ["unparsed-alias"]
    assert failures[0][1].startswith("stxx src/ovl/stxx/a.c:2: `") and "the lint cannot check it" in failures[0][1]


def test_the_unparsed_message_quotes_the_line():
    _, failures = de.scan_aliases("stxx", "src/ovl/stxx/a.c", "\n\nPS1_ENTRY_ALIAS(unlisted, host, (0), 8, STOP);\n")
    assert failures == [("unparsed-alias", "stxx src/ovl/stxx/a.c:3: `PS1_ENTRY_ALIAS(unlisted, host, (0), 8, STOP)` is not "
                         "PS1_ENTRY_ALIAS(name, owner, offset, size, STOP | FORWARD(target)) with single-word arguments (offset and "
                         "size plain numbers): the lint cannot check it ([M42]); write the numbers out")]


def test_the_scan_reads_a_line_wherever_it_stands_and_keeps_strings_and_comments_apart():
    text = (
        'int x; PS1_ENTRY_ALIAS(mid, host, 4, 8, STOP);\n'                       # not at the start of its line: still read
        'PS1_ENTRY_ALIAS\n  ( split , host ,\n 8 , 8 , FORWARD ( body ) ) ;\n'   # over several lines: still read
        'const char *s = "/*"; PS1_ENTRY_ALIAS(after_string, host, (0), 8, STOP); /* a string is no comment opener */\n'
        'const char *t = "PS1_ENTRY_ALIAS(in_string, host, 0, 8, STOP)";\n'       # in a string: parsed, so it must be listed
        "/* PS1_ENTRY_ALIAS(commented, host, (0), 8, STOP); */ // PS1_ENTRY_ALIAS\n"
        "PS1_ENTRY_ALIAS_STR(x) MY_PS1_ENTRY_ALIAS(y)\n")                         # other words: not the macro
    aliases, failures = de.scan_aliases("stxx", "a.c", text)
    assert [(a.alias, a.pc, a.target) for a in aliases] == [("mid", "STOP", None), ("split", "FORWARD", "body"),
                                                            ("in_string", "STOP", None)]
    assert [(k, t.split("`")[1]) for k, t in failures] == [("unparsed-alias", "PS1_ENTRY_ALIAS(after_string, host, (0), 8, STOP)")]
    assert [a.alias for a in de.source_aliases("stxx", "a.c", text)] == ["mid", "split", "in_string"]


def test_the_reviews_case_fails_the_check():
    """The alias the old scan dropped: same address and size as its 8-byte owner, so no sweep sees it (the two symbols are one
    extent). With the scan's failure the check fails; without it (the old behaviour) nothing does."""
    u = unit([("host", HOST, [JR, NOP], True), ("unlisted", HOST, [JR, NOP], True)])
    aliases, unparsed = de.scan_aliases("stxx", "src/ovl/stxx/a.c", "PS1_ENTRY_ALIAS(unlisted, host, (0), 8, STOP);\n")
    assert aliases == [] and de.check({"stxx": u}, [], aliases)[0] == []           # the sweeps alone: silent
    failures, _, _, _ = de.check({"stxx": u}, [], aliases, unparsed=unparsed)
    assert kinds(failures) == ["unparsed-alias"]


def test_the_word_outside_the_scanned_c_files_fails(tmp_path):
    files = {
        "src/ovl/stxx/a.c": "PS1_ENTRY_ALIAS(tail, host, 8, 8, STOP);\n",                       # a build source: the scan's
        "include/entryalias.h": "#define PS1_ENTRY_ALIAS(name, owner, offset, size, pc)\n",     # the definition
        "include/wrap.h": "/* doc */\n#define TAIL(n, o) PS1_ENTRY_ALIAS(n, o, 8, 8, STOP)\n",  # a wrapper macro in a header
        "src/ovl/stxx/unbuilt.c": "PS1_ENTRY_ALIAS(tail2, host, 8, 8, STOP);\n",                # a C file no unit lists
        "src/pc/runtime/missing.c": "/* The stop of a PS1_ENTRY_ALIAS(..., STOP) line */\n",    # a comment: fine
        "src/ovl/stxx/data.bin": "\xff\xfe binary",
    }
    for rel, text in files.items():
        (tmp_path / rel).parent.mkdir(parents=True, exist_ok=True)
        (tmp_path / rel).write_text(text, encoding="latin-1")
    got = de.stray_alias_uses(tmp_path, {"src/ovl/stxx/a.c"})
    assert [k for k, _ in got] == ["unparsed-alias"] * 2
    assert got[0][1].startswith("src/ovl/stxx/unbuilt.c:1: `PS1_ENTRY_ALIAS(tail2, host, 8, 8, STOP)`: PS1_ENTRY_ALIAS outside a C file")
    assert got[1][1].startswith("include/wrap.h:2: `PS1_ENTRY_ALIAS(n, o, 8, 8, STOP)`: ")


def test_run_exits_1_on_an_unparsed_line(tmp_path, monkeypatch):
    """`run` (what `make check` calls) reports the line and fails, for the review's spelling in a build source."""
    src = "src/ovl/stxx/a.c"
    (tmp_path / "src/ovl/stxx").mkdir(parents=True)
    (tmp_path / "include").mkdir()
    (tmp_path / "config").mkdir()
    (tmp_path / "config/dualentry.us.yaml").write_text("sites: []\n")
    u = unit([("host", HOST, [JR, NOP], True), ("unlisted", HOST, [JR, NOP], True)])
    monkeypatch.setattr(de, "ROOT", tmp_path)
    monkeypatch.setattr(de, "load_build", lambda version: ({"stxx": u}, {"stxx": [src]}))
    (tmp_path / src).write_text("void host(void) {}\nPS1_ENTRY_ALIAS(unlisted, host, (0), 8, STOP);\n")
    buf = io.StringIO()
    assert de.run("us", quiet=True, out=buf) == 1
    out = buf.getvalue()
    assert "dualentry: FAIL unparsed-alias: stxx src/ovl/stxx/a.c:2: `PS1_ENTRY_ALIAS(unlisted, host, (0), 8, STOP)`" in out
    assert out.strip().splitlines()[-1].endswith("0 PS1_ENTRY_ALIAS line(s), 1 failure(s)")
    (tmp_path / src).write_text("void host(void) {}\n")
    assert de.run("us", quiet=True, out=io.StringIO()) == 0


def test_every_alias_word_in_the_repo_is_accounted_for():
    """The real tree: no use of the word outside what the scan reads (the build sources are checked by `run`, below)."""
    import progress
    sources = {u["source"] for u in progress.load_units(ROOT)} if (ROOT / "objdiff.json").is_file() else None
    if sources is None:
        pytest.skip("no objdiff.json")
    assert de.stray_alias_uses(ROOT, sources) == []
    for src in sorted(sources):
        text = (ROOT / src).read_text(errors="replace")
        if "PS1_ENTRY_ALIAS" in text:
            assert de.scan_aliases("x", src, text)[1] == [], src


def test_split_symbol_from_the_symbols_file_or_the_default_name():
    text = "Stg_x = 0x8010D400; // type:func\nOther = 0x80100000;\n"
    assert de.split_symbol("Stg_x", text) == 0x8010D400
    assert de.split_symbol("func_8010D9F8", text) == 0x8010D9F8
    assert de.split_symbol("Named_elsewhere", text) is None


def test_load_sites_rejects_bad_rows(tmp_path):
    p = tmp_path / "sites.yaml"
    good = "sites:\n  - {id: A, unit: u, file: f.c, entry: e, owner: o, offset: 4, size: 8, pc: STOP}\n"
    p.write_text(good)
    assert de.load_sites(p)[0]["entry"] == "e"
    for bad in (good.replace("pc: STOP", "pc: FORWARD"), good.replace("pc: STOP", "pc: STOP, target: t"),
                good.replace(", size: 8", ""), good.replace("id: A", "id: A, extra: 1"), good + good.split("\n")[1] + "\n", "x: 1\n"):
        p.write_text(bad)
        with pytest.raises(de.InputError):
            de.load_sites(p)


def test_the_repo_allowlist_is_the_three_survey_sites():
    sites = de.load_sites(ROOT / "config/dualentry.us.yaml")
    assert [(s["id"], s["unit"], s["entry"], s["owner"], s["offset"], s["size"], s["pc"]) for s in sites] == [
        ("DE1", "st03", "Stg_face_near_obj_step", "St03_step_idle", 28, 192, "FORWARD"),
        ("DE2", "st13", "func_8010D9F8", "Stg_chase_player_timed", 208, 60, "STOP"),
        ("DE3", "st14", "St14_stop_at_crossing_fx_tail", "St14_spawn_crossing_fx", 116, 56, "STOP")]


ASM = """
    .set noreorder
    .text
    .globl host
    .type host, @function
host:
    addiu $2, $2, 1
    jr $31
    nop
    nop
    .size host, . - host
    .globl tail
    .type tail, @function
    .set tail, host + 8
    .size tail, 8
    .data
    .globl table
    .type table, @object
table:
    .word host
    .size table, 4
"""


def test_read_elf_takes_functions_words_and_data_symbols_from_a_real_elf(tmp_path):
    import configure
    tools = configure.TOOLS
    src, obj, elf = tmp_path / "t.s", tmp_path / "t.o", tmp_path / "t.elf"
    src.write_text(ASM)
    try:
        subprocess.run([f"{tools}as", "-EL", "-march=r3000", "-mabi=32", "-o", str(obj), str(src)], check=True, capture_output=True)
        subprocess.run([f"{tools}ld", "-EL", "-Ttext", "0x80100000", "-Tdata", "0x80100100", "-e", "host", "-o", str(elf), str(obj)],
                       check=True, capture_output=True)
    except FileNotFoundError:
        pytest.skip("MIPS binutils not installed")
    funcs, words, objects = de.read_elf(elf, {"host"})
    by = {f.name: (f.addr, f.size, f.game) for f in funcs}
    assert by == {"host": (0x80100000, 16, True), "tail": (0x80100008, 8, False)}
    assert words[0x80100004] == JR and words[0x80100100] == 0x80100000
    assert objects == {0x80100100}
    assert de.object_function_names(obj) == {"host", "tail"}


def test_main_exit_codes_on_the_built_tree():
    """The real build, when there is one: no failure, and the three sites are reported."""
    if not (ROOT / "build/us/main.elf").is_file() or not (ROOT / "objdiff.json").is_file():
        pytest.skip("no build")
    r = subprocess.run([sys.executable, str(ROOT / "tools/dualentry.py")], capture_output=True, text=True, cwd=ROOT)
    assert r.returncode == 0, r.stdout + r.stderr
    last = r.stdout.strip().splitlines()[-1]
    assert last.startswith("dualentry: 3 site(s)") and last.endswith("0 failure(s)")


# --- pending FORWARD sites: the address after the entry's nops (tools/pc/closure.py's extra R4 entries) -----------------------------

def pending_form_ii():
    """The split's view of form (ii): idle is 12 B (its jr's delay slot is the entry's first word), the entry is the nop + the body."""
    return unit([("idle", IDLE, [FILL, FILL, JR], True), ("face", ENTRY, [NOP, FILL, FILL, JR, NOP], True)])


def test_pending_forward_entry_is_the_address_after_the_entrys_nops():
    assert de.pending_forward_entries(pending_form_ii(), [SITE_II], []) == {ENTRY + 4: "face"}
    # live: the target has its own symbol, nothing extra
    assert de.pending_forward_entries(live_form_ii(), [SITE_II], [de.Alias(**ALIAS_II)]) == {}
    # a STOP site, another unit's site, an entry the ELF lacks, an entry with no nop: nothing
    assert de.pending_forward_entries(pending_form_i(), [SITE_I], []) == {}
    assert de.pending_forward_entries(pending_form_ii(), [{**SITE_II, "unit": "styy"}], []) == {}
    assert de.pending_forward_entries(unit([("idle", IDLE, [FILL, FILL, JR], True)]), [SITE_II], []) == {}
    no_nop = unit([("idle", IDLE, [FILL, FILL, JR], True), ("face", ENTRY, [FILL, FILL, FILL, JR, NOP], True)])
    assert de.pending_forward_entries(no_nop, [SITE_II], []) == {}


def test_r4_entries_reads_the_tree(tmp_path):
    import configure
    tools = configure.TOOLS
    asm = (".set noreorder\n.text\n.globl idle\n.type idle, @function\nidle:\n addiu $2,$2,1\n addiu $2,$2,1\n jr $31\n.size idle, .-idle\n"
           ".globl face\n.type face, @function\nface:\n nop\n addiu $2,$2,1\n jr $31\n nop\n.size face, .-face\n")
    src, obj, elf = tmp_path / "t.s", tmp_path / "t.o", tmp_path / "stxx.elf"
    src.write_text(asm)
    try:
        subprocess.run([f"{tools}as", "-EL", "-march=r3000", "-mabi=32", "-o", str(obj), str(src)], check=True, capture_output=True)
        subprocess.run([f"{tools}ld", "-EL", "-Ttext", "0x80100000", "-e", "idle", "-o", str(elf), str(obj)], check=True,
                       capture_output=True)
    except FileNotFoundError:
        pytest.skip("MIPS binutils not installed")
    assert de.r4_entries(tmp_path, "us", "stxx", elf) == {}                  # no allowlist in the tree
    (tmp_path / "config").mkdir()
    row = "{id: T2, unit: stxx, file: src/a.c, entry: face, owner: idle, offset: 12, size: 16, pc: FORWARD, target: body}"
    (tmp_path / "config/dualentry.us.yaml").write_text(f"sites:\n  - {row}\n")
    assert de.r4_entries(tmp_path, "us", "stxx", elf) == {0x80100010: "face"}
    assert de.r4_entries(tmp_path, "us", "styy", elf) == {}
    (tmp_path / "src").mkdir()
    (tmp_path / "src/a.c").write_text("PS1_ENTRY_ALIAS(face, idle, 12, 16, FORWARD(body));\n")
    assert de.r4_entries(tmp_path, "us", "stxx", elf) == {}                  # live
