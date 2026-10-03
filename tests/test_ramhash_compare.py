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
    assert out[-1] == "ramhash-compare: 3 checkpoints, 3 match, 0 differ" and out[0].startswith("checkpoint 0 main: MATCH")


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
