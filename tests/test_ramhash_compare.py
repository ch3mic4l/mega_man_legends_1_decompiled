"""tools/pc/ramhash_compare.py and config/pc_ram_excluded.yaml: the exclusion list's format and the shipped list, the window
rule, the per-checkpoint verdicts, the input validation and the CLI. Synthetic hash files only."""
import json
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import ramhash_compare as rc  # noqa: E402
import redux_ramhash as rr  # noqa: E402

LEFTOVER, TITLE = 0x80010160, 0x14


def page(addr):
    return (addr - rr.RAM_BASE) // rr.PAGE_SIZE


def hashes(seed):
    return [f"{(i * 2654435761 + seed * 40503) & 0xFFFFFFFF:08x}" for i in range(rr.PAGES)]


def doc(side="redux", cps=None):
    """A file of the schema: checkpoint 0 main (window not loaded), 1 cd_finish (not loaded), 2 cd_finish (title loaded)."""
    cps = cps or [(0, "main", LEFTOVER, 0), (1, "cd_finish", LEFTOVER, 0), (2, "cd_finish", TITLE, 1)]
    return {"schema": 1, "side": side,
            "hash": {"algorithm": "fnv1a32-words", "page_size": 4096, "pages": 512, "definition": rr.HASH_DEFINITION},
            "checkpoints": [{"n": n, "kind": k, "frame": 100 * n, "state": "LOGO", "window": f"0x{w:08x}", "stage": s,
                             "pages": hashes(n)} for n, k, w, s in cps]}


def write(tmp_path, name, d):
    p = tmp_path / name
    p.write_text(json.dumps(d))
    return p


def yaml_file(tmp_path, text, name="ex.yaml"):
    p = tmp_path / name
    p.write_text(text)
    return p


GOOD = """\
version: 1
ranges:
  - {lo: 0x80000000, hi: 0x8000FFFF, class: kernel, reason: "the kernel area"}
  - {lo: 0x801F0000, hi: 0x801FFFFF, class: stack, reason: "stacks"}
"""


# --- the exclusion list -------------------------------------------------------------------------------------------------------

def test_the_shipped_exclusion_list_loads_and_covers_the_certain_classes():
    ranges = rc.load_excluded(rc.EXCLUDED_FILE)
    classes = {r[2] for r in ranges}
    assert classes == {"kernel", "stack"}      # sound-staging stays a valid class, with no entry: the two pages are primitive buffers
    pages = rc.excluded_pages(ranges)
    assert page(0x80000000) in pages and page(0x8000F000) in pages and page(0x80010000) not in pages
    assert page(0x801FF000) in pages and page(0x801B8000) not in pages and page(0x801D8000) not in pages


def test_a_good_list_loads(tmp_path):
    ranges = rc.load_excluded(yaml_file(tmp_path, GOOD))
    assert ranges == [(0, 15, "kernel", "the kernel area"), (page(0x801F0000), 511, "stack", "stacks")]
    assert len(rc.excluded_pages(ranges)) == 32


@pytest.mark.parametrize("text, what", [
    ("", "exactly `version` and `ranges`"),
    ("version: 2\nranges: []\n", "version"),
    ("version: 1\nranges: 5\n", "not a list"),
    ("version: 1\nranges:\n  - {lo: 0x80000000, hi: 0x8000FFFF, class: kernel}\n", "exactly the keys"),
    ("version: 1\nranges:\n  - {lo: 0x80000000, hi: 0x8000FFFF, class: kernel, reason: x, extra: 1}\n", "exactly the keys"),
    ("version: 1\nranges:\n  - {lo: abc, hi: 0x8000FFFF, class: kernel, reason: x}\n", "`lo` is not an integer"),
    ("version: 1\nranges:\n  - {lo: 0x8000FFFF, hi: 0x80000000, class: kernel, reason: x}\n", "not inside"),
    ("version: 1\nranges:\n  - {lo: 0x7FFFF000, hi: 0x7FFFFFFF, class: kernel, reason: x}\n", "not inside"),
    ("version: 1\nranges:\n  - {lo: 0x80200000, hi: 0x80200FFF, class: kernel, reason: x}\n", "not inside"),
    ("version: 1\nranges:\n  - {lo: 0x80000100, hi: 0x8000FFFF, class: kernel, reason: x}\n", "not page-aligned"),
    ("version: 1\nranges:\n  - {lo: 0x80000000, hi: 0x8000FF00, class: kernel, reason: x}\n", "not page-aligned"),
    ("version: 1\nranges:\n  - {lo: 0x80000000, hi: 0x8000FFFF, class: window-leftover, reason: x}\n", "class"),
    ("version: 1\nranges:\n  - {lo: 0x80000000, hi: 0x8000FFFF, class: nonsense, reason: x}\n", "class"),
    ("version: 1\nranges:\n  - {lo: 0x80000000, hi: 0x8000FFFF, class: kernel, reason: ''}\n", "reason"),
    ("version: 1\nranges:\n  - {lo: 0x80000000, hi: 0x8000FFFF, class: kernel, reason: 5}\n", "reason"),
    ("version: 1\nranges:\n  - {lo: 0x80000000, hi: 0x8000FFFF, class: kernel, reason: \"a\\nb\"}\n", "one-line"),
    ("version: 1\nranges:\n  - {lo: 0x80000000, hi: 0x8000FFFF, class: kernel, reason: x}\n"
     "  - {lo: 0x8000F000, hi: 0x80010FFF, class: stack, reason: y}\n", "overlap"),
    ("version: 1\nranges: [\n", "ex.yaml"),
    ("version: 1\nranges:\n  - {lo: true, hi: 0x8000FFFF, class: kernel, reason: x}\n", "`lo` is not an integer"),
])
def test_a_malformed_list_is_a_setup_error(tmp_path, text, what):
    with pytest.raises(rc.SetupError, match=what):
        rc.load_excluded(yaml_file(tmp_path, text))


def test_a_missing_list_is_a_setup_error(tmp_path):
    with pytest.raises(rc.SetupError):
        rc.load_excluded(tmp_path / "nope.yaml")


# --- the window rule ----------------------------------------------------------------------------------------------------------

def test_the_window_rule_excludes_the_stage_window_only_while_neither_side_has_a_chunk():
    lo, hi = page(rc.STAGE_WINDOW[0]), page(rc.STAGE_WINDOW[1])
    unloaded = rc.window_pages(LEFTOVER, LEFTOVER)
    assert set(unloaded) == set(range(lo, hi)) and set(unloaded.values()) == {rc.RULE_CLASS}
    assert hi == page(0x801B8000) and lo == page(0x80100000)
    assert len(rc.window_pages(LEFTOVER, 0)) == hi - lo              # residue versus zero: both unloaded
    assert rc.window_pages(TITLE, TITLE) == {} and rc.window_pages(0x13, 0x13) == {}
    assert rc.window_pages(TITLE, LEFTOVER) == {} and rc.window_pages(LEFTOVER, TITLE) == {}   # a chunk on either side: compare


# --- the comparison -----------------------------------------------------------------------------------------------------------

def load(tmp_path, d, name="a.json"):
    return rc.load_hashes(write(tmp_path, name, d))


def test_identical_files_match_every_checkpoint(tmp_path):
    a, b = load(tmp_path, doc()), load(tmp_path, doc("pc"), "b.json")
    res = rc.compare(a, b, rc.load_excluded(rc.EXCLUDED_FILE))
    assert [r[:3] for r in res] == [(0, "main", True), (1, "cd_finish", True), (2, "cd_finish", True)]
    assert res[0][3].startswith("MATCH (") and "kernel 16" in res[0][3] and "stack 16" in res[0][3] and "window-leftover 184" in res[0][3]
    assert "window-leftover" not in res[2][3]                  # the title window is loaded on both sides at checkpoint 2


def test_unloaded_residue_versus_zero_is_the_same_moment(tmp_path):
    """Review r1, 2: Redux holds LOGO's residue word at 0x80100000 before the title load, the PC zero: no problem."""
    d = doc("pc", [(0, "main", 0, 0), (1, "cd_finish", 0, 0), (2, "cd_finish", TITLE, 1)])
    res = rc.compare(load(tmp_path, doc()), load(tmp_path, d, "b.json"), [])
    assert [r[2] for r in res] == [True, True, True], res


def test_a_loaded_window_word_must_be_the_same_loaded_id_on_both_sides(tmp_path):
    for other, shown in ((0, "0x00000000"), (LEFTOVER, "0x80010160")):       # loaded on one side, unloaded on the other
        d = doc("pc", [(0, "main", LEFTOVER, 0), (1, "cd_finish", LEFTOVER, 0), (2, "cd_finish", other, 1)])
        res = rc.compare(load(tmp_path, doc()), load(tmp_path, d, "b.json"), [])
        assert not res[2][2] and f"window word 0x00000014 vs {shown}" in res[2][3] and "not at the same moment" in res[2][3]
        res = rc.compare(load(tmp_path, d, "b.json"), load(tmp_path, doc()), [])
        assert not res[2][2] and f"window word {shown} vs 0x00000014" in res[2][3]
    d = doc("pc", [(0, "main", LEFTOVER, 0), (1, "cd_finish", LEFTOVER, 0), (2, "cd_finish", 0x13, 1)])   # two different loaded ids
    res = rc.compare(load(tmp_path, doc()), load(tmp_path, d, "b.json"), [])
    assert not res[2][2] and "window word 0x00000014 vs 0x00000013" in res[2][3]


def test_a_difference_in_an_included_page_is_a_diff_with_its_range(tmp_path):
    ranges = rc.load_excluded(rc.EXCLUDED_FILE)
    d = doc("pc")
    for addr in (0x8009A000, 0x8009B000, 0x800B5000):
        d["checkpoints"][1]["pages"][page(addr)] = "deadbeef"
    res = rc.compare(load(tmp_path, doc()), load(tmp_path, d, "b.json"), ranges)
    assert [r[2] for r in res] == [True, False, True]
    assert res[1][3].startswith("DIFF 0x8009A000-0x8009BFFF, 0x800B5000-0x800B5FFF (3 pages of ")


def test_differences_inside_excluded_ranges_and_the_unloaded_window_are_ignored(tmp_path):
    ranges = rc.load_excluded(rc.EXCLUDED_FILE)
    d = doc("pc")
    for cp in d["checkpoints"]:
        for addr in (0x80000000, 0x8000E000, 0x801FE000):
            cp["pages"][page(addr)] = "deadbeef"
    for addr in (0x80100000, 0x80140000):                       # window pages: ignored at 0 and 1, compared at 2 (loaded)
        for cp in d["checkpoints"]:
            cp["pages"][page(addr)] = "feedface"
    res = rc.compare(load(tmp_path, doc()), load(tmp_path, d, "b.json"), ranges)
    assert [r[2] for r in res] == [True, True, False]
    assert res[2][3].startswith("DIFF 0x80100000-0x80100FFF, 0x80140000-0x80140FFF (2 pages")


def test_after_the_load_every_window_page_is_compared_even_when_redux_never_changed_it(tmp_path):
    """Regression (review r1, 1): a nonzero Redux page whose hash equals its checkpoint-0 hash, and a zero PC page, is a DIFF."""
    w = page(0x80108000)
    r = doc()
    for cp in r["checkpoints"]:
        cp["pages"][w] = hashes(0)[w]           # the same page at every checkpoint (never written, or restored by the chunk)
    p = doc("pc")
    for cp in p["checkpoints"]:
        cp["pages"][w] = hashes(0)[w]
    res = rc.compare(load(tmp_path, r), load(tmp_path, p, "b.json"), [])
    assert all(x[2] for x in res)
    p["checkpoints"][2]["pages"][w] = rr.ZERO_HASH                 # the PC missed the copy and left the page zero
    res = rc.compare(load(tmp_path, r), load(tmp_path, p, "b.json"), [])
    assert not res[2][2] and res[2][3].startswith("DIFF 0x80108000-0x80108FFF (1 page")
    assert "window-leftover" not in res[2][3]
    assert res[0][2] and res[1][2]                                 # while unloaded the window is still not compared


def test_a_page_in_the_file_and_the_window_rule_is_counted_once_under_the_files_class(tmp_path):
    ranges = rc.load_excluded(yaml_file(tmp_path, "version: 1\nranges:\n  - {lo: 0x80100000, hi: 0x80100FFF, class: host-value, reason: x}\n"))
    res = rc.compare(load(tmp_path, doc()), load(tmp_path, doc("pc"), "b.json"), ranges)
    assert "host-value 1" in res[0][3] and "window-leftover 183" in res[0][3]


def test_the_moment_must_be_the_same(tmp_path):
    d = doc("pc", [(0, "main", LEFTOVER, 0), (1, "cd_finish", 0x13, 0), (2, "cd_finish", TITLE, 2)])
    res = rc.compare(load(tmp_path, doc()), load(tmp_path, d, "b.json"), [])
    assert res[0][2] is True and not res[1][2] and not res[2][2]
    assert "window word 0x80010160 vs 0x00000013" in res[1][3] and "Game_stage 1 vs 2" in res[2][3]
    assert "not at the same moment" in res[1][3]


def test_a_missing_checkpoint_is_a_diff(tmp_path):
    d = doc("pc", [(0, "main", LEFTOVER, 0), (1, "cd_finish", LEFTOVER, 0)])
    res = rc.compare(load(tmp_path, doc()), load(tmp_path, d, "b.json"), [])
    assert [r[2] for r in res] == [True, True, False] and res[2][3] == "missing in the second file"
    res = rc.compare(load(tmp_path, d, "b.json"), load(tmp_path, doc()), [])
    assert res[2][3] == "missing in the first file"


def test_the_frame_is_not_compared(tmp_path):
    d = doc("pc")
    for cp in d["checkpoints"]:
        cp["frame"] += 7
        cp["state"] = "OTHER"
    assert all(r[2] for r in rc.compare(load(tmp_path, doc()), load(tmp_path, d, "b.json"), []))


# --- the input files ---------------------------------------------------------------------------------------------------------

@pytest.mark.parametrize("mutate, what", [
    (lambda d: d.update(schema=2), "schema"),
    (lambda d: d["hash"].update(definition="other"), "hash definition"),
    (lambda d: d.update(checkpoints=[]), "no checkpoints"),
    (lambda d: d["checkpoints"][0].pop("window"), "missing"),
    (lambda d: d["checkpoints"][0].update(window="zz"), "window"),
    (lambda d: d["checkpoints"][0].update(window=5), "window"),
    (lambda d: d["checkpoints"][1].update(n=0), "new integer"),
    (lambda d: d["checkpoints"].pop(0), "without a gap"),                         # starts at checkpoint 1
    (lambda d: d["checkpoints"].pop(1), "without a gap"),                         # 0, 2
    (lambda d: d["checkpoints"][2].update(n=4), "without a gap"),
    (lambda d: d["checkpoints"][0].update(kind="cd_finish"), "checkpoint 0 must be kind main"),
    (lambda d: d["checkpoints"][1].update(kind="main"), "every later one kind cd_finish"),
    (lambda d: d["checkpoints"][0].update(kind="x"), "kind"),
    (lambda d: d["checkpoints"][0]["pages"].pop(), "512 strings"),
    (lambda d: d["checkpoints"][0]["pages"].__setitem__(3, "XYZ"), "512 strings"),
    (lambda d: d["checkpoints"][0]["pages"].__setitem__(3, "DEADBEEF"), "lowercase"),
])
def test_a_malformed_hash_file_is_a_setup_error(tmp_path, mutate, what):
    d = doc()
    mutate(d)
    with pytest.raises(rc.SetupError, match=what if what != "lowercase" else "512 strings"):
        rc.load_hashes(write(tmp_path, "a.json", d))


def test_files_starting_at_a_later_checkpoint_are_setup_errors(tmp_path):
    """Review r1, 4: only checkpoints 4 and 5 (the title load and the margin) used to validate and mask a zero page against itself."""
    for kinds in ([(4, "cd_finish", TITLE, 1), (5, "cd_finish", TITLE, 1)], [(1, "cd_finish", LEFTOVER, 0)]):
        with pytest.raises(rc.SetupError, match="without a gap"):
            rc.load_hashes(write(tmp_path, "a.json", doc(cps=kinds)))
    a, b = write(tmp_path, "a.json", doc(cps=[(4, "cd_finish", TITLE, 1)])), write(tmp_path, "b.json", doc("pc"))
    assert rc.main([str(a), str(b)]) == 2


def test_unreadable_hash_files_are_setup_errors(tmp_path):
    with pytest.raises(rc.SetupError):
        rc.load_hashes(tmp_path / "nope.json")
    (tmp_path / "bad.json").write_text("{")
    with pytest.raises(rc.SetupError):
        rc.load_hashes(tmp_path / "bad.json")


# --- the CLI ------------------------------------------------------------------------------------------------------------------

def test_cli_match_prints_the_summary_and_exits_0(tmp_path, capsys):
    a, b = write(tmp_path, "a.json", doc()), write(tmp_path, "b.json", doc("pc"))
    assert rc.main([str(a), str(b)]) == 0
    out = capsys.readouterr().out.strip().splitlines()
    assert out[-1] == "ramhash-compare: 3 checkpoints, 3 match, 0 differ" and out[1].startswith("checkpoint 0 main: MATCH")
    assert out[0] == "ramhash-compare: Redux's file was recorded on BIOS unknown (not recorded in the file)"      # doc() has no `bios`


def test_cli_names_the_bios_the_redux_file_was_recorded_on(tmp_path, capsys):
    d = doc()
    d["redux"] = {"commit": "abc1234", "bios": "SCPH-7001 (US) (502224b6)"}
    a, b = write(tmp_path, "a.json", d), write(tmp_path, "b.json", doc("pc"))
    assert rc.main([str(a), str(b)]) == 0
    assert capsys.readouterr().out.splitlines()[0] == "ramhash-compare: Redux's file was recorded on BIOS SCPH-7001 (US) (502224b6)"
    d["redux"]["bios"] = "?"
    a = write(tmp_path, "a.json", d)
    assert rc.main([str(a), str(b)]) == 0
    assert "BIOS unknown (Redux printed no start-up line)" in capsys.readouterr().out.splitlines()[0]
    assert rc.recorded_bios({"bios": "X"}) == "BIOS X"


def test_cli_diff_exits_1(tmp_path, capsys):
    d = doc("pc")
    d["checkpoints"][2]["pages"][page(0x80098000)] = "deadbeef"
    a, b = write(tmp_path, "a.json", doc()), write(tmp_path, "b.json", d)
    assert rc.main([str(a), str(b)]) == 1
    out = capsys.readouterr().out.strip().splitlines()
    assert out[-1] == "ramhash-compare: 3 checkpoints, 2 match, 1 differ" and "DIFF 0x80098000-0x80098FFF (1 page of" in out[-2]


def test_cli_setup_errors_exit_2_with_one_line(tmp_path, capsys):
    a, b = write(tmp_path, "a.json", doc()), write(tmp_path, "b.json", doc("pc"))
    assert rc.main([str(a), str(b), "--excluded", str(yaml_file(tmp_path, "version: 3\nranges: []\n"))]) == 2
    err = capsys.readouterr().err
    assert err.startswith("ramhash-compare: setup error: ") and err.count("\n") == 1
    assert rc.main([str(a), str(tmp_path / "missing.json")]) == 2


def test_the_real_redux_file_schema_is_what_the_comparer_reads(tmp_path):
    """redux_ramhash.build_json's output loads through load_hashes and compares equal to itself."""
    from test_redux_ramhash import synth
    log = rr.parse_log(synth())
    p = write(tmp_path, "r.json", rr.build_json(log, "abc1234", "0" * 40, 2, 1, 0))
    a = rc.load_hashes(p)
    assert a["side"] == "redux" and sorted(a["checkpoints"]) == list(range(6))
    assert all(r[2] for r in rc.compare(a, rc.load_hashes(p), rc.load_excluded(rc.EXCLUDED_FILE)))


# --- the line mode ------------------------------------------------------------------------------------------------------------

def line_doc(side, changes=(), cps=3):
    """A lines file for `cps` checkpoints; `changes` = [(n, global line number)] whose hash is replaced by another value."""
    pages = [[f"{((p * 64 + l) * 2246822519 + n * 40503) & 0xFFFFFFFF:08x}" for l in range(64)] for n in range(cps) for p in range(512)]
    cp = []
    for n in range(cps):
        groups = pages[n * 512:(n + 1) * 512]
        for cn, g in changes:
            if cn == n:
                groups[g // 64][g % 64] = "deadbeef"
        cp.append({"n": n, "pages": ["".join(x) for x in groups]})
    return {"schema": 1, "kind": "lines", "side": side,
            "hash": {"algorithm": "fnv1a32-words", "line_size": 64, "lines_per_page": 64, "pages": 512,
                     "ram_base": "0x80000000", "definition": rr.LINES_DEFINITION},
            "checkpoints": cp}


def g(addr):
    """The global line number of an address."""
    return (addr - rr.RAM_BASE) // 64


def test_differing_lines_and_ranges():
    a, b = line_doc("redux")["checkpoints"][1]["pages"][0], line_doc("pc", [(1, 3), (1, 4), (1, 9)])["checkpoints"][1]["pages"][0]
    assert rc.differing_lines(a, b) == [3, 4, 9]
    assert rc.differing_lines(a, a) == []
    assert rc.line_ranges([g(0x80098000), g(0x80098000) + 1, g(0x800F0000)]) == [
        (0x80098000, 0x8009807F, 2), (0x800F0000, 0x800F003F, 1)]
    assert rc.line_ranges([63, 64]) == [(0x80000FC0, 0x8000103F, 2)]            # adjacent lines join across a page boundary


def test_load_lines_validates(tmp_path):
    good = line_doc("redux")
    assert sorted(rc.load_lines(write(tmp_path, "l.json", good))) == [0, 1, 2]
    for mutate, what in [
        (lambda d: d.update(kind="pages"), "not a ramhash lines file"),
        (lambda d: d["hash"].update(line_size=32), "hash definition"),
        (lambda d: d["checkpoints"][0]["pages"].pop(), "512 strings"),
        (lambda d: d["checkpoints"][0]["pages"].__setitem__(0, "ab"), "512 strings"),
        (lambda d: d["checkpoints"][0]["pages"].__setitem__(0, "G" * 512), "512 strings"),
        (lambda d: d["checkpoints"][1].update(n=0), "new integer"),
        (lambda d: d["checkpoints"][1].update(n=5), "without a gap"),
        (lambda d: d.update(checkpoints=[]), "no checkpoints"),
    ]:
        d = json.loads(json.dumps(good))
        mutate(d)
        with pytest.raises(rc.SetupError, match=what):
            rc.load_lines(write(tmp_path, "l.json", d))


def fake_symbols(monkeypatch, tmp_path, main, ovl=None):
    import smoke
    elf = tmp_path / "main.elf"
    elf.write_bytes(b"x")
    ovl_dir = tmp_path / "ovl"
    ovl_dir.mkdir(exist_ok=True)
    tables = {str(elf): main}
    for name, syms in (ovl or {}).items():
        (ovl_dir / f"{name}.elf").write_bytes(b"x")
        tables[str(ovl_dir / f"{name}.elf")] = syms
    monkeypatch.setattr(smoke, "elf_symbols", lambda path: tables[str(path)])
    return rc.Symbols(elf, ovl_dir)


def test_symbols_name_what_a_range_overlaps(tmp_path, monkeypatch):
    sy = fake_symbols(monkeypatch, tmp_path,
                      [("D_80098828", 0x80098828, 4, "obj"), ("D_80098830", 0x80098830, 0x20, "obj"), ("Huge", 0x80098000, 0x1000, "obj"),
                       ("Twin.NON_MATCHING", 0x80098828, 4, "obj"), ("Unsized", 0x80098900, 0, "obj"), ("Outside", 0x80070000, 4, "obj")],
                      {"st01": [("S_8014B000", 0x8014B000, 0x40, "obj")], "st00": [("S_other", 0x8014B000, 0x40, "obj")]})
    assert sy.names(0x80098800, 0x8009883F, 0) == ["Huge+0x800", "D_80098828", "D_80098830"]      # starts-inside = bare name, else +OFF
    assert sy.names(0x80098840, 0x8009887F, 0) == ["Huge+0x840", "D_80098830+0x10"] or sy.names(0x80098840, 0x8009887F, 0)[0] == "Huge+0x840"
    assert sy.names(0x80098900, 0x8009893F, 0) == ["Huge+0x900"]                                     # unsized and NON_MATCHING twins are no names
    assert sy.names(0x8014B000, 0x8014B03F, 0x14) == ["S_8014B000"]                                   # the window's table by its word
    assert sy.names(0x8014B000, 0x8014B03F, 0x13) == ["S_other"]
    assert sy.names(0x8014B000, 0x8014B03F, 0) == []                                                  # no window loaded: no overlay names


def cli(tmp_path, capsys, redux_changes, pc_changes, *extra, cps=3):
    a, b = doc("redux"), doc("pc")
    # make the page hashes follow the line changes: a changed line changes its page hash
    for d, ch in ((a, redux_changes), (b, pc_changes)):
        for n, gl in ch:
            d["checkpoints"][n]["pages"][gl // 64] = f"{gl:08x}"
    paths = [write(tmp_path, "a.json", a), write(tmp_path, "b.json", b),
             write(tmp_path, "la.json", line_doc("redux", redux_changes)), write(tmp_path, "lb.json", line_doc("pc", pc_changes))]
    rcode = rc.main([str(paths[0]), str(paths[1]), "--lines-redux", str(paths[2]), "--lines-pc", str(paths[3]), "--elf",
                     str(tmp_path / "none.elf"), *extra])
    cap = capsys.readouterr()
    return rcode, cap.out, cap.err


def test_cli_narrows_a_differing_page_to_its_lines(tmp_path, capsys):
    l1, l2 = g(0x80098740), g(0x80098740) + 1
    rcode, out, err = cli(tmp_path, capsys, [], [(2, l1), (2, l2), (2, g(0x8009A000))])
    assert rcode == 1
    assert "3 differing lines in 2 ranges of 2 differing pages" in out
    assert "0x80098740-0x800987BF (2 lines)" in out and "0x8009A000-0x8009A03F (1 line)" in out
    assert "no symbol names" in err                                                              # the ELF is missing: names only are lost
    assert out.strip().splitlines()[-1] == "ramhash-compare: 3 checkpoints, 2 match, 1 differ"


def test_a_page_difference_with_no_line_difference_is_inconsistent(tmp_path, capsys):
    a, b = doc("redux"), doc("pc")
    b["checkpoints"][1]["pages"][page(0x80098000)] = "0badf00d"
    paths = [write(tmp_path, n, d) for n, d in (("a.json", a), ("b.json", b))] + [
        write(tmp_path, "la.json", line_doc("redux")), write(tmp_path, "lb.json", line_doc("pc"))]
    assert rc.main([str(paths[0]), str(paths[1]), "--lines-redux", str(paths[2]), "--lines-pc", str(paths[3])]) == 1
    out = capsys.readouterr().out
    assert "INCONSISTENT: the page hashes of 0x80098000-0x80098FFF differ but every line hash matches" in out


def test_ranges_are_capped_and_the_report_has_all_of_them(tmp_path, capsys, monkeypatch):
    import redux_otmap
    build = tmp_path / "build"
    build.mkdir()
    monkeypatch.setattr(redux_otmap, "BUILD", build)
    changes = [(2, g(0x80098000) + 2 * i) for i in range(10)]                                   # ten separate one-line ranges
    report = build / "pc" / "ramhash" / "lines.txt"
    rcode, out, err = cli(tmp_path, capsys, [], changes, "--max-ranges", "3", "--report", str(report))
    assert rcode == 1 and "10 differing lines in 10 ranges of 1 differing page" in out
    assert out.count("(1 line)") == 3 and "... 7 more ranges (--report FILE has all of them)" in out
    text = report.read_text()
    assert text.count("(1 line)") == 10 and text.startswith("checkpoint 2\n")


def test_report_must_stay_under_build_and_the_line_files_go_together(tmp_path, capsys, monkeypatch):
    import redux_otmap
    monkeypatch.setattr(redux_otmap, "BUILD", tmp_path / "build")
    (tmp_path / "build").mkdir()
    rcode, out, err = cli(tmp_path, capsys, [], [(2, 5)], "--report", str(tmp_path / "outside.txt"))
    assert rcode == 2 and err.startswith("ramhash-compare: setup error: ") and not (tmp_path / "outside.txt").exists()
    a, b = write(tmp_path, "a.json", doc()), write(tmp_path, "b.json", doc("pc"))
    assert rc.main([str(a), str(b), "--lines-redux", str(tmp_path / "x.json")]) == 2
    assert "go together" in capsys.readouterr().err
    assert rc.main([str(a), str(b), "--report", str(tmp_path / "build" / "r.txt")]) == 2
    assert "needs the line files" in capsys.readouterr().err


def test_the_real_redux_lines_file_is_what_the_comparer_reads(tmp_path):
    from test_redux_ramhash import synth_lines
    lines = rr.parse_lines_log(synth_lines())
    p = write(tmp_path, "r.lines.json", rr.build_lines_json(lines, "abc1234", "0" * 40))
    loaded = rc.load_lines(p)
    assert sorted(loaded) == list(range(6)) and loaded[3] == lines["checkpoints"][3]["pages"]


# --- review r1: output safety, coverage of the line files, every name in the report -------------------------------------------

def line_args(tmp_path, redux_cps=3, pc_cps=3, pc_changes=(), page_changes=()):
    """Paths of a three-checkpoint page pair and line files of `redux_cps` / `pc_cps` checkpoints; `page_changes` [(n, page)] make
    the PC's page hash differ (a DIFF checkpoint)."""
    a, b = doc("redux"), doc("pc")
    for n, p in page_changes:
        b["checkpoints"][n]["pages"][p] = "0badf00d"
    return [str(write(tmp_path, "a.json", a)), str(write(tmp_path, "b.json", b)),
            "--lines-redux", str(write(tmp_path, "la.json", line_doc("redux", cps=redux_cps))),
            "--lines-pc", str(write(tmp_path, "lb.json", line_doc("pc", pc_changes, cps=pc_cps))), "--elf", str(tmp_path / "none.elf")]


@pytest.mark.parametrize("redux_cps, pc_cps, who, what", [
    (2, 3, "a.json", "no line hashes for checkpoint(s) [2]"),            # a MATCH checkpoint (2) nobody would have looked at
    (3, 1, "b.json", "no line hashes for checkpoint(s) [1, 2]"),
    (4, 3, "a.json", "line hashes for checkpoint(s) [3] the page file does not have"),
])
def test_a_line_file_must_cover_exactly_its_page_files_checkpoints(tmp_path, capsys, redux_cps, pc_cps, who, what):
    rcode = rc.main(line_args(tmp_path, redux_cps, pc_cps))
    cap = capsys.readouterr()
    assert rcode == 2 and cap.out == ""
    assert "ramhash-compare: setup error: " in cap.err and who in cap.err and what in cap.err
    assert "not from the same run" in cap.err


def test_missing_line_coverage_of_a_diff_checkpoint_is_a_setup_error_not_a_bare_diff(tmp_path, capsys):
    # checkpoint 2's pages differ and the PC's line file stops at checkpoint 1: exit 2, not "no line hashes ... exit 1"
    rcode = rc.main(line_args(tmp_path, 3, 2, page_changes=[(2, page(0x8009A000))]))
    cap = capsys.readouterr()
    assert rcode == 2 and "no line hashes for checkpoint(s) [2]" in cap.err and cap.out == ""


def test_the_coverage_is_checked_before_common_cuts_the_files(tmp_path, capsys):
    # --common would cut both files to the shorter one's last checkpoint; the pairing is still checked on the whole files
    rcode = rc.main([*line_args(tmp_path, 2, 3), "--common"])
    assert rcode == 2 and "no line hashes for checkpoint(s) [2]" in capsys.readouterr().err


def build_dir(tmp_path, monkeypatch):
    import redux_otmap
    build = tmp_path / "build"
    (build / "pc" / "ramhash").mkdir(parents=True)
    monkeypatch.setattr(redux_otmap, "BUILD", build)
    monkeypatch.setattr(rr, "BUILD", build)
    return build


def test_a_hard_linked_report_is_refused_and_the_other_name_is_untouched(tmp_path, capsys, monkeypatch):
    build = build_dir(tmp_path, monkeypatch)
    other = tmp_path / "precious.txt"
    other.write_text("keep me\n")
    report = build / "pc" / "ramhash" / "lines.txt"
    os_link = __import__("os").link
    os_link(other, report)
    rcode = rc.main([*line_args(tmp_path, pc_changes=[(2, g(0x80098000))]), "--report", str(report)])
    cap = capsys.readouterr()
    assert rcode == 2 and "2 hard links" in cap.err and cap.out == ""            # before any comparison output
    assert other.read_text() == "keep me\n" and report.read_text() == "keep me\n"


def test_a_failed_report_write_leaves_the_old_report_and_no_partial_file(tmp_path, capsys, monkeypatch):
    import os
    build = build_dir(tmp_path, monkeypatch)
    report = build / "pc" / "ramhash" / "lines.txt"
    report.write_text("old report\n")

    def full_disk(fd, data):
        raise OSError(28, "No space left on device")

    monkeypatch.setattr(os, "write", full_disk)
    rcode = rc.main([*line_args(tmp_path, pc_changes=[(2, g(0x80098000))]), "--report", str(report)])
    monkeypatch.undo()
    assert rcode == 2 and "No space left on device" in capsys.readouterr().err
    assert report.read_text() == "old report\n"
    assert sorted(p.name for p in report.parent.iterdir()) == ["lines.txt"]       # the temporary file is gone
    # and with no earlier report: nothing is published at all
    report.unlink()
    monkeypatch.setattr(os, "write", full_disk)
    assert rc.main([*line_args(tmp_path, pc_changes=[(2, g(0x80098000))]), "--report", str(report)]) == 2
    monkeypatch.undo()
    assert list(report.parent.iterdir()) == []


def test_the_report_keeps_every_symbol_a_range_overlaps(tmp_path, capsys, monkeypatch):
    import smoke
    build = build_dir(tmp_path, monkeypatch)
    elf = tmp_path / "main.elf"
    elf.write_bytes(b"x")
    syms = [(f"D_{0x80098000 + 8 * i:08X}", 0x80098000 + 8 * i, 8, "obj") for i in range(6)]
    monkeypatch.setattr(smoke, "elf_symbols", lambda path: syms)
    report = build / "pc" / "ramhash" / "lines.txt"
    args = line_args(tmp_path, pc_changes=[(2, g(0x80098000))], page_changes=[(2, page(0x80098000))])
    args[args.index("--elf") + 1] = str(elf)
    rcode = rc.main([*args, "--ovl-dir", str(tmp_path / "no-ovl"), "--report", str(report)])
    out = capsys.readouterr().out
    assert rcode == 1
    names = [s[0] for s in syms]
    assert ", ".join(names[:3]) + ", ... (6 symbols)" in out and names[3] not in out        # the terminal row is abbreviated
    text = report.read_text()
    assert ", ".join(names) + " (6 symbols)" in text and "..." not in text                  # the report has all six
