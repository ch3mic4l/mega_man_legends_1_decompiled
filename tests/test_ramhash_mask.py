"""tools/pc/ramhash_mask.py: the `words:` section of config/pc_ram_excluded.yaml, its strict validation, the resolution to runs, the
mask file both sides read, the reference application and the psyq-only generator rule. Synthetic data only (the ELF's symbols and the
objects' references are monkeypatched); the last tests resolve the real list against a built tree when there is one (skipped otherwise).
No game bytes."""
import hashlib
import shutil
import subprocess
import sys
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import ramhash_mask as rm  # noqa: E402

BASE = rm.RAM_BASE


def entries(text):
    return rm.parse_words(yaml.safe_load(text))


def one(**kw):
    d = {"class": "kernel", "reason": "r", **kw}
    return rm.parse_words([d])[0]


def fake_symbols(monkeypatch, table, funcs=()):
    """Make the ELF's symbols `table` ({name: (addr, size)}) and its function names `funcs`."""
    monkeypatch.setattr(rm, "elf_symbol_table", lambda elf: ({n: {v} for n, v in table.items()}, set(funcs)))


# --- the schema ------------------------------------------------------------------------------------------------------------

@pytest.mark.parametrize("d, what", [
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x80001003, "extra": 1}, "unknown key"),
    ({"reason": "r", "lo": 0x80001000, "hi": 0x80001003}, "missing `class`"),
    ({"class": "kernel", "lo": 0x80001000, "hi": 0x80001003}, "missing `reason`"),
    ({"class": "nonsense", "reason": "r", "lo": 0x80001000, "hi": 0x80001003}, "is not one of"),
    ({"class": "kernel", "reason": "", "lo": 0x80001000, "hi": 0x80001003}, "one-line"),
    ({"class": "kernel", "reason": "a\nb", "lo": 0x80001000, "hi": 0x80001003}, "one-line"),
    ({"class": "kernel", "reason": 5, "lo": 0x80001000, "hi": 0x80001003}, "one-line"),
    ({"class": "kernel", "reason": "r"}, "exactly one of"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000}, "exactly one of"),
    ({"class": "kernel", "reason": "r", "hi": 0x80001003}, "exactly one of"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x80001003, "symbol": "x"}, "exactly one of"),
    ({"class": "kernel", "reason": "r", "lo": "x", "hi": 0x80001003}, "integers"),
    ({"class": "kernel", "reason": "r", "lo": True, "hi": 0x80001003}, "integers"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x80001002}, "not word-aligned"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001001, "hi": 0x80001003}, "not word-aligned"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001004, "hi": 0x80001003}, "not inside the 2 MiB"),
    ({"class": "kernel", "reason": "r", "lo": 0x7FFFFFFC, "hi": 0x7FFFFFFF}, "not inside the 2 MiB"),
    ({"class": "kernel", "reason": "r", "lo": 0x801FFFFC, "hi": 0x80200003}, "not inside the 2 MiB"),
    ({"class": "kernel", "reason": "r", "symbol": ""}, "must be a name"),
    ({"class": "kernel", "reason": "r", "symbol": "x", "words": 0}, "positive integer"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x80001003, "words": 1}, "goes with `symbol`"),
    ({"class": "kernel", "reason": "r", "generate": "everything"}, "is not one of"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x8000100F, "stride": 8}, "go together"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x8000100F, "offsets": [0]}, "go together"),
    ({"class": "kernel", "reason": "r", "symbol": "x", "stride": 8, "offsets": [0]}, r"go with lo\+hi"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x8000100F, "stride": 6, "offsets": [0]}, "multiple of 4"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x8000100F, "stride": 8, "offsets": []}, "distinct multiples of 4"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x8000100F, "stride": 8, "offsets": [8]}, "distinct multiples of 4"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x8000100F, "stride": 8, "offsets": [2]}, "distinct multiples of 4"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x8000100F, "stride": 8, "offsets": [4, 4]}, "distinct multiples of 4"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x80001013, "stride": 8, "offsets": [0]}, "whole number of 8-byte records"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x80001003, "keep": -1}, "32-bit"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x80001003, "keep": 1 << 32}, "32-bit"),
    ({"class": "kernel", "reason": "r", "generate": "psyq-only", "keep": 1}, "does not go with `generate`"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x80001003, "when_window": 0x15}, "not a loaded chunk id"),
    ({"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x80001003, "when_window": "title"}, "not a loaded chunk id"),
])
def test_a_malformed_entry_is_a_mask_error(d, what):
    with pytest.raises(rm.MaskError, match=what):
        rm.parse_words([d])


def test_the_section_must_be_a_list_of_mappings():
    with pytest.raises(rm.MaskError, match="not a list"):
        rm.parse_words({"lo": 1})
    with pytest.raises(rm.MaskError, match="not a mapping"):
        rm.parse_words(["x"])
    assert rm.parse_words(None) == [] and rm.parse_words([]) == []


def test_the_loader_reads_the_section_and_names_the_file(tmp_path):
    f = tmp_path / "ex.yaml"
    f.write_text("version: 1\nranges: []\nwords:\n  - {lo: 0x80001000, hi: 0x80001003, class: kernel, reason: r}\n")
    assert len(rm.load_words(f)) == 1
    f.write_text("version: 1\nranges: []\n")
    assert rm.load_words(f) == []
    f.write_text("version: 1\nranges: []\nwords:\n  - {lo: 0x80001000, hi: 0x80001002, class: kernel, reason: r}\n")
    with pytest.raises(rm.MaskError, match="ex.yaml.*not word-aligned"):
        rm.load_words(f)
    f.write_text("[: not yaml")
    with pytest.raises(rm.MaskError, match="ex.yaml"):
        rm.load_words(f)
    with pytest.raises(rm.MaskError, match="nope"):
        rm.load_words(tmp_path / "nope.yaml")


def test_every_class_has_a_definition_in_the_code_the_file_header_and_the_doc():
    header = (ROOT / "config" / "pc_ram_excluded.yaml").read_text().split("\nversion: 1\n", 1)[0]
    chapter = ROOT / "docs" / "pc-port" / "word-masks.md"
    doc_path = chapter if chapter.is_file() else ROOT / "docs" / "pc-port.md"
    doc = doc_path.read_text()
    for cls, definition in rm.CLASSES.items():
        assert definition.strip() and "\n" not in definition
        assert cls in header, f"{cls} is not defined in the file header"
        assert f"`{cls}`" in doc, f"{cls} is not defined in {doc_path.relative_to(ROOT)}"
    assert rm.GUARDED <= set(rm.CLASSES)


# --- the resolution ---------------------------------------------------------------------------------------------------------

def test_a_range_a_stride_and_keep_resolve_to_the_expected_words():
    res = rm.resolve(entries(
        "- {lo: 0x80001000, hi: 0x80001007, class: kernel, reason: r}\n"
        "- {lo: 0x80002000, hi: 0x8000203F, stride: 16, offsets: [8, 12], class: sound-staging, reason: r, when_window: 0x14}\n"
        "- {lo: 0x80003000, hi: 0x80003003, keep: 0xFFFF, class: loader-leftover, reason: r}\n"))
    assert [(e.cls, addrs) for e, addrs in res.entries] == [
        ("kernel", [0x80001000, 0x80001004]),
        ("sound-staging", [0x80002008, 0x8000200C, 0x80002018, 0x8000201C, 0x80002028, 0x8000202C, 0x80002038, 0x8000203C]),
        ("loader-leftover", [0x80003000])]
    # adjacent words with the same keep/when/guard are one run; a different `when` or `keep` is not joined
    assert res.runs == [(0x80001000, 2, 0, None, 0),
                        (0x80002008, 2, 0, 0x14, 0), (0x80002018, 2, 0, 0x14, 0), (0x80002028, 2, 0, 0x14, 0), (0x80002038, 2, 0, 0x14, 0),
                        (0x80003000, 1, 0xFFFF, None, 1)]
    assert res.words == 2 + 8 + 1
    assert res.applicable_words(0) == 3 and res.applicable_words(0x14) == 11 and res.applicable_words(0x13) == 3
    assert res.class_counts(0x14) == {"kernel": 2, "sound-staging": 8, "loader-leftover": 1}
    assert res.class_counts(0) == {"kernel": 2, "loader-leftover": 1}
    # the words inside a skipped (excluded) page are not counted
    assert res.class_counts(0x14, skip_pages={1}) == {"sound-staging": 8, "loader-leftover": 1}


def test_a_symbol_resolves_from_the_elf_by_size_or_by_words(monkeypatch):
    fake_symbols(monkeypatch, {"D_A": (0x80001000, 12), "D_B": (0x80002000, 0), "D_C": (0x80003000, 5)})
    res = rm.resolve(entries("- {symbol: D_A, class: hle-state, reason: r}\n- {symbol: D_B, words: 2, class: hle-state, reason: r}\n"
                             "- {symbol: D_C, class: hle-state, reason: r}\n"), elf="x.elf")
    assert [addrs for _, addrs in res.entries] == [[0x80001000, 0x80001004, 0x80001008], [0x80002000, 0x80002004],
                                                   [0x80003000, 0x80003004]]         # 5 bytes: the two words it touches


def test_a_symbol_that_is_not_in_the_elf_is_a_mask_error(monkeypatch):
    fake_symbols(monkeypatch, {"D_A": (0x80001000, 4)})
    with pytest.raises(rm.MaskError, match="symbol D_MISSING is not in the ELF"):
        rm.resolve(entries("- {symbol: D_MISSING, class: hle-state, reason: r}\n"), elf="x.elf")
    with pytest.raises(rm.MaskError, match="the ELF is needed"):
        rm.resolve(entries("- {symbol: D_A, class: hle-state, reason: r}\n"))


def test_a_symbol_without_a_size_needs_words_and_a_misaligned_or_ambiguous_one_is_refused(monkeypatch):
    monkeypatch.setattr(rm, "elf_symbol_table", lambda elf: ({"D_Z": {(0x80001000, 0)}, "D_M": {(0x80001002, 4)},
                                                            "D_TWO": {(0x80001000, 4), (0x80002000, 4)}}, set()))
    for name, what in (("D_Z", "has no size: give `words`"), ("D_M", "not word-aligned"), ("D_TWO", "defined at 2 addresses")):
        with pytest.raises(rm.MaskError, match=what):
            rm.resolve(entries(f"- {{symbol: {name}, class: hle-state, reason: r}}\n"), elf="x.elf")


def test_overlapping_entries_are_a_mask_error_even_through_a_symbol(monkeypatch):
    fake_symbols(monkeypatch, {"D_A": (0x80001000, 8)})
    with pytest.raises(rm.MaskError, match=r"both list the word at 0x80001004"):
        rm.resolve(entries("- {lo: 0x80001004, hi: 0x80001007, class: kernel, reason: r}\n"
                           "- {symbol: D_A, class: hle-state, reason: r}\n"), elf="x.elf")
    with pytest.raises(rm.MaskError, match="both list"):
        rm.resolve(entries("- {lo: 0x80001000, hi: 0x80001007, class: kernel, reason: r}\n"
                           "- {lo: 0x80001004, hi: 0x8000100B, class: stack, reason: r}\n"))
    # a stride whose records interleave with a plain range at other offsets does not overlap
    res = rm.resolve(entries("- {lo: 0x80001000, hi: 0x8000100F, stride: 8, offsets: [0], class: kernel, reason: r}\n"
                             "- {lo: 0x80001004, hi: 0x80001007, class: stack, reason: r}\n"))
    assert res.words == 3


def test_the_mask_text_is_the_header_the_runs_and_the_sha1_of_the_runs():
    res = rm.resolve(entries("- {lo: 0x80001000, hi: 0x80001007, class: kernel, reason: r}\n"
                             "- {lo: 0x80002000, hi: 0x80002003, keep: 0xFFFF, class: loader-leftover, reason: r, when_window: 0x14}\n"))
    runs = "run 0x80001000 2 0x00000000 * 0\nrun 0x80002000 1 0x0000ffff 0x14 1\n"
    assert res.run_lines == ["run 0x80001000 2 0x00000000 * 0", "run 0x80002000 1 0x0000ffff 0x14 1"]
    assert res.sha1 == hashlib.sha1(runs.encode()).hexdigest()
    assert res.mask_text() == f"rammask 1\nsha1 {res.sha1}\nruns 2 words 3\n{runs}end\n"
    assert rm.read_mask_text(res.mask_text()) == (res.sha1, 2, 3)
    # the order of the entries does not change the mask (runs are sorted by address)
    swapped = rm.resolve(entries("- {lo: 0x80002000, hi: 0x80002003, keep: 0xFFFF, class: loader-leftover, reason: r, when_window: 0x14}\n"
                                 "- {lo: 0x80001000, hi: 0x80001007, class: kernel, reason: r}\n"))
    assert swapped.sha1 == res.sha1
    # a different keep, window or guard changes it
    other = rm.resolve(entries("- {lo: 0x80001000, hi: 0x80001007, class: kernel, reason: r}\n"
                               "- {lo: 0x80002000, hi: 0x80002003, keep: 0xFFFF, class: loader-leftover, reason: r, when_window: 0x13}\n"))
    assert other.sha1 != res.sha1


@pytest.mark.parametrize("edit, what", [
    (lambda t: t.replace("rammask 1", "rammask 2"), "not a rammask 1 file"),
    (lambda t: t.rstrip("\n"), "not a rammask 1 file"),
    (lambda t: t.replace("end\n", ""), "not a rammask 1 file"),
    (lambda t: t.replace("runs 2", "runs 3"), "header says 3 runs"),
    (lambda t: t.replace("words 3", "words 4"), "header says 4 words"),
    (lambda t: t.replace("sha1 ", "sha1 0"), "malformed sha1 or runs"),
    (lambda t: t.replace("0x80001000 2", "0x80001002 2"), "misaligned"),
    (lambda t: t.replace("run 0x80002000", "run 0x80001004"), "out of order"),
    (lambda t: t.replace("0x80001000 2 0x00000000", "0x80001000 2 0x100000000"), "out of order"),
    (lambda t: t.replace(" * 0\n", " * 2\n"), "malformed run line"),
    (lambda t: t.replace("0x14 1", "zz 1"), "malformed run line"),
    (lambda t: t.replace("0x80001000 2 0x00000000", "0x80001000 2 0x00000001"), "SHA-1 of the runs"),
])
def test_read_mask_text_refuses_what_pc_game_and_the_probe_refuse(edit, what):
    res = rm.resolve(entries("- {lo: 0x80001000, hi: 0x80001007, class: kernel, reason: r}\n"
                             "- {lo: 0x80002000, hi: 0x80002003, keep: 0xFFFF, class: loader-leftover, reason: r, when_window: 0x14}\n"))
    with pytest.raises(rm.MaskError, match=what):
        rm.read_mask_text(edit(res.mask_text()))


# --- the reference application ------------------------------------------------------------------------------------------------

def ram_with(words):
    ram = bytearray(rm.RAM_SIZE)
    for addr, w in words.items():
        ram[addr - BASE:addr - BASE + 4] = w.to_bytes(4, "little")
    return ram


def word(buf, addr):
    return int.from_bytes(buf[addr - BASE:addr - BASE + 4], "little")


def test_apply_zeroes_keeps_bits_and_honours_the_window():
    res = rm.resolve(entries("- {lo: 0x80001000, hi: 0x80001003, class: kernel, reason: r}\n"
                             "- {lo: 0x80001004, hi: 0x80001007, keep: 0x0000FFFF, class: kernel, reason: r}\n"
                             "- {lo: 0x80001008, hi: 0x8000100B, class: sound-staging, reason: r, when_window: 0x14}\n"))
    ram = ram_with({0x80001000: 0xDEADBEEF, 0x80001004: 0xDEADBEEF, 0x80001008: 0xDEADBEEF, 0x8000100C: 0xDEADBEEF})
    for window, third in ((0, 0xDEADBEEF), (0x13, 0xDEADBEEF), (0x14, 0)):
        out, masked, viol = res.apply(ram, window)
        assert (word(out, 0x80001000), word(out, 0x80001004), word(out, 0x80001008), word(out, 0x8000100C)) == (0, 0xBEEF, third, 0xDEADBEEF)
        assert masked == (3 if window == 0x14 else 2) and viol == 0
    assert word(ram, 0x80001000) == 0xDEADBEEF                      # the input is never written


def test_the_guard_wants_zero_on_the_pc_and_the_checkpoint_zero_value_on_redux():
    res = rm.resolve(entries("- {lo: 0x80001000, hi: 0x80001007, keep: 0xFFFF0000, class: loader-leftover, reason: r}\n"))
    base = ram_with({0x80001000: 0x1234ABCD, 0x80001004: 0x5678EF01})
    # Redux, later: the masked bits equal what they were at checkpoint 0 (the keep bits may have changed freely)
    same = ram_with({0x80001000: 0xAAAAABCD, 0x80001004: 0x1111EF01})
    assert res.apply(same, 0, base=base)[1:] == (2, 0)
    changed = ram_with({0x80001000: 0xAAAAABCD, 0x80001004: 0x1111EF02})
    assert res.apply(changed, 0, base=base)[1:] == (2, 1)
    # the PC: the masked (not kept) bits must be zero
    assert res.apply(ram_with({0x80001000: 0x12340000, 0x80001004: 0}), 0)[1:] == (2, 0)
    assert res.apply(ram_with({0x80001000: 0x12340001, 0x80001004: 0}), 0)[1:] == (2, 1)
    # an unguarded class never counts
    kern = rm.resolve(entries("- {lo: 0x80001000, hi: 0x80001003, class: kernel, reason: r}\n"))
    assert kern.apply(ram_with({0x80001000: 0xFFFFFFFF}), 0)[1:] == (1, 0)


def test_a_masked_range_that_a_later_load_owns_is_a_guard_violation_not_a_hidden_difference():
    """Negative control of the loader-leftover entries: the leftover is zero on the PC, so a chunk the PC loads over the range (nonzero
    words) is counted, and Redux's words that changed since checkpoint 0 are counted: neither side can hide a load in the mask."""
    res = rm.resolve(entries("- {lo: 0x80108000, hi: 0x8010800F, class: loader-leftover, reason: r, when_window: 0x14}\n"))
    base = ram_with({0x80108000: 0xAA, 0x80108004: 0xBB, 0x80108008: 0xCC, 0x8010800C: 0xDD})
    loaded_pc = ram_with({0x80108004: 0x4C4F4144})
    assert res.apply(loaded_pc, 0x14)[1:] == (4, 1)
    loaded_redux = ram_with({0x80108000: 0xAA, 0x80108004: 0x4C4F4144, 0x80108008: 0xCC, 0x8010800C: 0xDD})
    assert res.apply(loaded_redux, 0x14, base=base)[1:] == (4, 1)
    # outside the window state the entry is off entirely: no mask, no guard
    assert res.apply(loaded_pc, 0)[1:] == (0, 0)


# --- the psyq-only rule -------------------------------------------------------------------------------------------------------

def edges(refs, data=()):
    """[Ref] for `refs` ({name: {"lib", "game"}}) and `data` ([(src symbol, target symbol)], exact sites)."""
    out = [rm.Ref(kind, name) for name, kinds in refs.items() for kind in sorted(kinds)]
    out += [rm.Ref("data", target, src, 0, True) for src, target in data]
    return out


def psyq_world(monkeypatch, table, refs, funcs=(), data=()):
    fake_symbols(monkeypatch, {"main_DATA_START": (0x80080000, 0), "main_BSS_END": (0x800C0000, 0), **table}, funcs)
    monkeypatch.setattr(rm, "reference_edges", lambda objs: edges(refs, data))


def test_the_psyq_only_rule_takes_what_only_library_code_names(monkeypatch):
    psyq_world(monkeypatch,
               {"D_LIB": (0x80090000, 16), "D_BOTH": (0x80090010, 16), "D_GAME": (0x80090020, 16), "D_NOSIZE": (0x80090030, 0),
                "D_BELOW": (0x80070000, 16), "D_HEAP": (0x800BFF00, 0x100), "D_FUNC": (0x80090040, 16), "D_UNREF": (0x80090050, 16),
                "D_LIB2": (0x80090060, 6)},
               {"D_LIB": {"lib"}, "D_BOTH": {"lib", "game"}, "D_GAME": {"game"}, "D_NOSIZE": {"lib"}, "D_BELOW": {"lib"},
                "D_HEAP": {"lib"}, "D_FUNC": {"lib"}, "D_LIB2": {"lib"}, "D_ABSENT": {"lib"}},
               funcs={"D_FUNC"})
    got = rm.psyq_only_symbols("x.elf", "objs")
    # the library-only data symbols between main_DATA_START and main_BSS_END, except the symbol that reaches the end of bss (the heap)
    assert got == [("D_LIB", 0x80090000, 16), ("D_LIB2", 0x80090060, 6)]


def test_a_library_variable_the_game_reaches_through_a_data_table_is_not_masked(monkeypatch):
    """game -> data table -> library variable: no game object names D_LIBVAR, but the game reads it through the table the data objects
    hold (a relocation inside D_TABLE). The same table not reached by the game leaves it masked."""
    world = {"D_TABLE": (0x80091000, 8), "D_LIBVAR": (0x80092000, 8), "D_MID": (0x80093000, 8), "D_END": (0x80094000, 8)}
    psyq_world(monkeypatch, world, {"D_TABLE": {"game"}, "D_LIBVAR": {"lib"}}, data=[("D_TABLE", "D_LIBVAR")])
    assert rm.psyq_only_symbols("x.elf", "objs") == []
    psyq_world(monkeypatch, world, {"D_LIBVAR": {"lib"}}, data=[("D_TABLE", "D_LIBVAR")])
    assert rm.psyq_only_symbols("x.elf", "objs") == [("D_LIBVAR", 0x80092000, 8)]
    # two hops: game -> D_TABLE -> D_MID (a table too) -> D_END
    psyq_world(monkeypatch, world, {"D_TABLE": {"game"}, "D_END": {"lib"}}, data=[("D_TABLE", "D_MID"), ("D_MID", "D_END")])
    assert rm.psyq_only_symbols("x.elf", "objs") == []
    # a table whose relocation is not exactly inside a sized symbol (extent unknown) counts as reached when its symbol is
    monkeypatch.setattr(rm, "reference_edges", lambda objs: [rm.Ref("game", "D_TABLE"), rm.Ref("lib", "D_LIBVAR"),
                                                              rm.Ref("data", "D_LIBVAR", "D_TABLE", 4, False)])
    assert rm.psyq_only_symbols("x.elf", "objs") == []
    # and one with no symbol before it at all is conservative: reached whatever the game does
    monkeypatch.setattr(rm, "reference_edges", lambda objs: [rm.Ref("lib", "D_LIBVAR"), rm.Ref("data", "D_LIBVAR", None, 0, False)])
    assert rm.psyq_only_symbols("x.elf", "objs") == []


@pytest.mark.parametrize("alias_at", [0x80090000, 0x80090008, 0x8009000F])
def test_an_unsized_game_alias_at_or_inside_a_library_variable_keeps_it_compared(monkeypatch, alias_at):
    """The game names D_ALIAS (no size) at the library variable's address, or in the middle of it: by name D_LIB is library-only, by
    address the game's pointer lands inside it, so the variable (and every word of it) stays compared."""
    psyq_world(monkeypatch, {"D_LIB": (0x80090000, 16), "D_ALIAS": (alias_at, 0)}, {"D_LIB": {"lib"}, "D_ALIAS": {"game"}})
    assert rm.psyq_only_symbols("x.elf", "objs") == []
    assert rm.psyq_only_words("x.elf", "objs") == []
    # one byte past the end is not inside it
    psyq_world(monkeypatch, {"D_LIB": (0x80090000, 16), "D_ALIAS": (0x80090010, 0)}, {"D_LIB": {"lib"}, "D_ALIAS": {"game"}})
    assert rm.psyq_only_symbols("x.elf", "objs") == [("D_LIB", 0x80090000, 16)]


# --- relocation addends (ramexcl r3, item 1) ------------------------------------------------------------------------------------

def hi_lo(hi, lo):
    """The two instruction words (`lui`, `addiu`) with the given immediates, little-endian bytes."""
    return (0x3C080000 | hi).to_bytes(4, "little") + (0x25080000 | (lo & 0xFFFF)).to_bytes(4, "little")


def test_rel_addends_decode_the_implicit_mips_addends():
    # R_MIPS_32: the word; negative as signed 32
    content = (8).to_bytes(4, "little") + (0xFFFFFFF8).to_bytes(4, "little")
    assert rm.rel_addends([(2, 1, 0), (2, 1, 4)], content) == [8, -8]
    # GPREL16: the low 16 bits, sign-extended
    content = (0x8FA1FFF0).to_bytes(4, "little") + (0x8FA10010).to_bytes(4, "little")
    assert rm.rel_addends([(7, 1, 0), (7, 1, 4)], content) == [-16, 16]
    # HI16 + LO16: (hi << 16) + sext(lo); a LO16 below 0x8000 or above
    assert rm.rel_addends([(5, 1, 0), (6, 1, 4)], hi_lo(1, 0x0008)) == [0x10008, 0x10008]
    assert rm.rel_addends([(5, 1, 0), (6, 1, 4)], hi_lo(1, 0x8000)) == [0x8000, 0x8000]      # 0x10000 - 0x8000
    # one `lui`, two low halves: the second LO16 reuses the high half last paired
    content = hi_lo(2, 4) + (0x8D090008).to_bytes(4, "little")
    assert rm.rel_addends([(5, 1, 0), (6, 1, 4), (6, 1, 8)], content) == [0x20004, 0x20004, 0x20008]
    # pairs interleaved with another symbol's pair are matched by symbol
    content = hi_lo(1, 1) + hi_lo(2, 2)
    assert rm.rel_addends([(5, 1, 0), (5, 2, 8), (6, 2, 12), (6, 1, 4)], content) == [0x10001, 0x20002, 0x20002, 0x10001]
    # code targets: 0
    assert rm.rel_addends([(4, 1, 0), (10, 1, 0)], (0x0C000000).to_bytes(4, "little")) == [0, 0]
    # undetermined: an unpaired HI16, a LO16 with no high half before it, an undecoded type, a site outside the contents, no contents
    assert rm.rel_addends([(5, 1, 0)], hi_lo(1, 0)) == [None]
    assert rm.rel_addends([(6, 1, 4)], hi_lo(1, 0)) == [None]
    assert rm.rel_addends([(3, 1, 0)], hi_lo(1, 0)) == [None]
    assert rm.rel_addends([(2, 1, 8)], hi_lo(1, 0)) == [None]
    assert rm.rel_addends([(2, 1, 0)], None) == [None]


def lui(rt, hi):
    return (0x3C000000 | (rt << 16) | hi).to_bytes(4, "little")


def lw(rt, base, lo):
    return (0x8C000000 | (base << 21) | (rt << 16) | (lo & 0xFFFF)).to_bytes(4, "little")


def test_a_reused_lo16_with_several_high_halves_reaches_every_one_whatever_its_base_register():
    # two high halves of one symbol live in $8 and $9; the table order is pair 1, pair 2, then the reused LO16 (base $8 / base $9)
    content = (lui(8, 1) + lw(8, 8, 0) + lui(9, 2) + lw(9, 9, 0) + lw(10, 8, 8) + lw(11, 9, 8))
    relocs = [(5, 1, 0), (6, 1, 4), (5, 1, 8), (6, 1, 12), (6, 1, 16), (6, 1, 20)]
    stats = {}
    # the ABI pairs the first HI16 with the first LO16 and the second with the second: each pair is exact; the reused ones get the tuple
    assert rm.rel_addends(relocs, content, stats) == [0x10000, 0x10000, 0x20000, 0x20000, (0x10008, 0x20008), (0x10008, 0x20008)]
    assert stats == {"paired": 2, "reused-all": 2, "undetermined": 0}
    # a base in a register no `lui` of the symbol writes ($10: a copy or an `addu` result): the same tuple
    content = lui(8, 1) + lw(8, 8, 0) + lui(9, 2) + lw(9, 9, 0) + lw(11, 10, 8)
    relocs = [(5, 1, 0), (6, 1, 4), (5, 1, 8), (6, 1, 12), (6, 1, 16)]
    stats = {}
    assert rm.rel_addends(relocs, content, stats)[4] == (0x10008, 0x20008)
    assert stats["reused-all"] == 1
    # a `lui` of another symbol is not a candidate, in whatever register
    content = lui(8, 1) + lw(8, 8, 0) + lui(9, 2) + lw(9, 9, 0) + lui(10, 3) + lw(11, 10, 8)
    relocs = [(5, 1, 0), (6, 1, 4), (5, 1, 8), (6, 1, 12), (5, 2, 16), (6, 2, 20)]
    assert rm.rel_addends(relocs, content, {})[5] == 0x30008
    # one distinct high half: it is the one (exact), whatever the register
    content = lui(8, 1) + lw(8, 8, 0) + lw(11, 10, 8)
    stats = {}
    assert rm.rel_addends([(5, 1, 0), (6, 1, 4), (6, 1, 8)], content, stats)[2] == 0x10008
    assert stats["reused-single"] == 1
    # a reused LO16 of a symbol with no HI16 at all stays undetermined
    stats = {}
    assert rm.rel_addends([(6, 1, 0)], lw(11, 10, 8), stats) == [None]
    assert stats["undetermined"] == 1


needs_as = pytest.mark.skipif(not shutil.which("mipsel-linux-gnu-as"), reason="no mipsel-linux-gnu-as")


def assemble(tmp_path, rel, text):
    src = tmp_path / "x.s"
    src.write_text(".set noreorder\n" + text)
    out = tmp_path / "objs" / rel
    out.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["mipsel-linux-gnu-as", "-march=r3000", "-G0", str(src), "-o", str(out)], check=True)


@needs_as
def test_reference_edges_read_the_nonzero_addends_from_real_objects(tmp_path):
    assemble(tmp_path, "game.o", """
.text
lui $t0, %hi(D_ALIAS+8)
addiu $t0,$t0,%lo(D_ALIAS+8)
lw $t1, %lo(D_ALIAS+12)($t0)
lui $t2, %hi(D_BIG+0x18000)
lw $t3, %lo(D_BIG+0x18000)($t2)
jal func
nop
.data
.word D_ALIAS+8
.word D_OTHER
.word D_NEG-4
""")
    refs = rm.reference_edges(tmp_path / "objs")
    got = [(r.target, r.addend) for r in refs]
    assert got == [("D_ALIAS", 8), ("D_ALIAS", 8), ("D_ALIAS", 12), ("D_BIG", 0x18000), ("D_BIG", 0x18000), ("func", 0),
                   ("D_ALIAS", 8), ("D_OTHER", 0), ("D_NEG", -4)]


@needs_as
def test_an_addend_through_an_unsized_base_symbol_reaches_the_variable_it_lands_in(tmp_path, monkeypatch):
    """The object-reader path end to end: a game `lui`/`addiu` pair and a data word both name D_ALIAS (no size) with addend 8, and
    the library names D_LIB at D_ALIAS + 8. By name D_LIB is library-only; by address the game reaches it."""
    assemble(tmp_path, "game.o", ".text\nlui $t0, %hi(D_ALIAS+8)\naddiu $t0,$t0,%lo(D_ALIAS+8)\n")
    assemble(tmp_path, "psyq_text.s.o", ".text\nlui $t0, %hi(D_LIB)\naddiu $t0,$t0,%lo(D_LIB)\n")
    table = {"main_DATA_START": {(0x80080000, 0)}, "main_BSS_END": {(0x800C0000, 0)},
             "D_ALIAS": {(0x80090000, 0)}, "D_LIB": {(0x80090008, 4)}}
    refs = rm.reference_edges(tmp_path / "objs")
    assert rm.select_psyq_only(table, set(), 0x80080000, 0x800C0000, refs)[0] == []
    # the same pair without the addend lands elsewhere: D_LIB stays library-only
    assemble(tmp_path, "game.o", ".text\nlui $t0, %hi(D_ALIAS)\naddiu $t0,$t0,%lo(D_ALIAS)\n")
    refs = rm.reference_edges(tmp_path / "objs")
    assert rm.select_psyq_only(table, set(), 0x80080000, 0x800C0000, refs)[0] == [("D_LIB", 0x80090008, 4)]


@needs_as
def test_an_addend_in_a_data_table_reaches_the_variable_it_lands_in(tmp_path):
    """game -> D_TABLE; the data object's D_TABLE holds D_ALIAS + 8 (an unsized base); D_LIB sits at that address."""
    assemble(tmp_path, "game.o", ".text\nlui $t0, %hi(D_TABLE)\naddiu $t0,$t0,%lo(D_TABLE)\n")
    assemble(tmp_path, "psyq_text.s.o", ".text\nlui $t0, %hi(D_LIB)\naddiu $t0,$t0,%lo(D_LIB)\n")
    assemble(tmp_path, "data/tab.o", ".data\n.globl D_TABLE\nD_TABLE:\n.word D_ALIAS+8\n.size D_TABLE, 4\n")
    table = {"main_DATA_START": {(0x80080000, 0)}, "main_BSS_END": {(0x800C0000, 0)}, "D_TABLE": {(0x80091000, 4)},
             "D_ALIAS": {(0x80090000, 0)}, "D_LIB": {(0x80090008, 4)}}
    refs = rm.reference_edges(tmp_path / "objs")
    assert [(r.kind, r.target, r.src, r.addend) for r in refs if r.kind == "data"] == [("data", "D_ALIAS", "D_TABLE", 8)]
    assert rm.select_psyq_only(table, set(), 0x80080000, 0x800C0000, refs)[0] == []
    # the table not reached by the game: D_LIB stays library-only
    assemble(tmp_path, "game.o", ".text\nnop\n")
    refs = rm.reference_edges(tmp_path / "objs")
    assert rm.select_psyq_only(table, set(), 0x80080000, 0x800C0000, refs)[0] == [("D_LIB", 0x80090008, 4)]


@needs_as
def test_a_data_section_symbol_in_a_game_object_is_unresolved_and_keeps_everything_compared(tmp_path):
    """A static variable of a game object is reached through the section symbol: its place is the link's. No candidate is masked."""
    assemble(tmp_path, "game.o", ".text\nlui $t0, %hi(.data+4)\naddiu $t0,$t0,%lo(.data+4)\n.data\n.word 1,2\n")
    assemble(tmp_path, "psyq_text.s.o", ".text\nlui $t0, %hi(D_LIB)\naddiu $t0,$t0,%lo(D_LIB)\n")
    table = {"main_DATA_START": {(0x80080000, 0)}, "main_BSS_END": {(0x800C0000, 0)}, "D_LIB": {(0x80090008, 4)}}
    refs = rm.reference_edges(tmp_path / "objs")
    assert any(r.target == rm.SECTION_REF for r in refs)
    assert rm.select_psyq_only(table, set(), 0x80080000, 0x800C0000, refs) == ([], [])


SECTION_TABLE = {"main_DATA_START": {(0x80080000, 0)}, "main_BSS_END": {(0x800C0000, 0)},
                 "D_INSIDE": {(0x80090104, 4)}, "D_PAST": {(0x80090120, 4)}, "D_OUTSIDE": {(0x80090200, 4)}}
SECTION_LIB = "".join(f"lui $t0, %hi({n})\naddiu $t0,$t0,%lo({n})\n" for n in ("D_INSIDE", "D_PAST", "D_OUTSIDE"))


def section_world(tmp_path, offset=4):
    """A game object that reaches its own 8-byte .sdata through the section symbol (GPREL16, the real case), and a library that names
    one variable inside that section, one 0x20 past its start and one far away."""
    assemble(tmp_path, "src/game.c.o", f".text\nlw $t0, %gp_rel(.sdata+{offset})($gp)\n.section .sdata,\"aw\"\n.word 1,2\n")
    assemble(tmp_path, "psyq_text.s.o", ".text\n" + SECTION_LIB)


PLACED = """
Discarded input sections

 .sdata         0x00000000        0x0 build/objs/src/other.c.o

Linker script and memory map

 build/objs/src/game.c.o(.sdata)
 .sdata         0x80090100        0x8 build/objs/src/game.c.o
                0x80090108                _end_of_it = .
 .bss           0x80090400        0x4 build/objs/src/game.c.o
"""


@needs_as
def test_a_data_section_symbol_the_link_map_places_reaches_only_that_section(tmp_path, capsys):
    """The object's own .sdata keeps D_INSIDE compared; the two variables outside its span are the library's alone."""
    section_world(tmp_path)
    (tmp_path / "objs.map").write_text(PLACED)
    stats = {}
    refs = rm.reference_edges(tmp_path / "objs", stats)
    assert [(r.target, r.addend, r.span) for r in refs if r.kind == "game"] == [(rm.SECTION_REF, 4, (0x80090100, 8))]
    assert (stats["section-placed"], stats["section-unplaced"]) == (1, 0)
    got = rm.select_psyq_only(SECTION_TABLE, set(), 0x80080000, 0x800C0000, refs)[0]
    assert got == [("D_PAST", 0x80090120, 4), ("D_OUTSIDE", 0x80090200, 4)]
    assert capsys.readouterr().err == ""


@needs_as
def test_an_addend_past_the_section_reaches_the_byte_it_computes_like_a_symbols(tmp_path):
    section_world(tmp_path, offset=0x20)
    (tmp_path / "objs.map").write_text(PLACED)
    refs = rm.reference_edges(tmp_path / "objs")
    assert rm.select_psyq_only(SECTION_TABLE, set(), 0x80080000, 0x800C0000, refs)[0] == [("D_OUTSIDE", 0x80090200, 4)]


def test_an_undetermined_addend_through_a_placed_section_keeps_the_whole_interval_compared():
    refs = [rm.Ref("game", rm.SECTION_REF, addend=None, span=(0x80090100, 8)), rm.Ref("lib", "D_OUTSIDE")]
    assert rm.select_psyq_only(SECTION_TABLE, set(), 0x80080000, 0x800C0000, refs) == ([], [])


@needs_as
@pytest.mark.parametrize("map_text, what", [
    (None, "no map at all"),
    ("Linker script and memory map\n\n .sdata         0x80090100        0x8 build/objs/src/other.c.o\n", "another object's section"),
    ("Discarded input sections\n\n .sdata         0x80090100        0x8 build/objs/src/game.c.o\n", "only the discarded block"),
    ("Linker script and memory map\n\n .sdata         0x80090100        0xc build/objs/src/game.c.o\n", "a size other than the object's"),
    ("Linker script and memory map\n\n .sdata         0x80090100        0x8 build/objs/src/game.c.o\n"
     " .sdata         0x80090300        0x8 build/objs/src/game.c.o\n", "two places"),
])
def test_a_data_section_the_map_does_not_place_keeps_everything_compared_and_says_so(tmp_path, capsys, map_text, what):
    section_world(tmp_path)
    if map_text is not None:
        (tmp_path / "objs.map").write_text(map_text)
    stats = {}
    refs = rm.reference_edges(tmp_path / "objs", stats)
    assert [r.span for r in refs if r.target == rm.SECTION_REF] == [None], what
    assert (stats["section-placed"], stats["section-unplaced"]) == (0, 1), what
    assert rm.select_psyq_only(SECTION_TABLE, set(), 0x80080000, 0x800C0000, refs) == ([], []), what
    err = capsys.readouterr().err
    assert err.count("\n") == 1 and "does not place 1 data section(s)" in err and "src/game.c.o(.sdata)" in err and "stays empty" in err, what


def test_the_map_reader_keeps_the_linked_input_sections_of_data_sections_only(tmp_path):
    (tmp_path / "a.map").write_text(PLACED + " .text          0x80010000       0x10 build/objs/src/game.c.o\n"
                                    " COMMON         0x80090500        0x4 build/objs/src/game.c.o\n")
    got = rm.read_map_placements(tmp_path / "a.map")
    assert got == {("game.c.o", ".sdata"): [("build/objs/src/game.c.o", 0x80090100, 8)],
                   ("game.c.o", ".bss"): [("build/objs/src/game.c.o", 0x80090400, 4)],
                   ("game.c.o", "COMMON"): [("build/objs/src/game.c.o", 0x80090500, 4)]}
    assert rm.read_map_placements(tmp_path / "absent.map") == {}


def test_a_short_object_path_that_matches_two_map_paths_is_not_placed():
    two = {("g.o", ".data"): [("build/a/g.o", 0x100, 4), ("build/b/g.o", 0x200, 4)]}
    assert rm.map_placement(two, "g.o", ".data", 4) is None
    assert rm.map_placement(two, "a/g.o", ".data", 4) == (0x100, 4)


def addend_world(monkeypatch, table, refs):
    fake_symbols(monkeypatch, {"main_DATA_START": (0x80080000, 0), "main_BSS_END": (0x800C0000, 0), **table})
    monkeypatch.setattr(rm, "reference_edges", lambda objs: refs)


def test_the_effective_address_of_a_reference_decides_what_the_game_reaches(monkeypatch):
    world = {"D_ALIAS": (0x80090000, 0), "D_LIB": (0x80090008, 4), "D_SIZED": (0x80090100, 16), "D_LIB2": (0x80090110, 4)}
    lib = [rm.Ref("lib", "D_LIB"), rm.Ref("lib", "D_LIB2")]
    # addend 0: the alias is one byte at 0x80090000, D_LIB stays library-only
    addend_world(monkeypatch, world, lib + [rm.Ref("game", "D_ALIAS", addend=0)])
    assert [n for n, _, _ in rm.psyq_only_symbols("x.elf", "o")] == ["D_LIB", "D_LIB2"]
    # addend 8 (and 11, the last byte): inside D_LIB; 12: one past its end
    for addend, left in ((8, ["D_LIB2"]), (11, ["D_LIB2"]), (12, ["D_LIB", "D_LIB2"]), (7, ["D_LIB", "D_LIB2"])):
        addend_world(monkeypatch, world, lib + [rm.Ref("game", "D_ALIAS", addend=addend)])
        assert [n for n, _, _ in rm.psyq_only_symbols("x.elf", "o")] == left, addend
    # a sized base with an addend past its size: D_SIZED + 16 is D_LIB2's first byte (the end pointer of an array)
    addend_world(monkeypatch, world, lib + [rm.Ref("game", "D_SIZED", addend=16)])
    assert [n for n, _, _ in rm.psyq_only_symbols("x.elf", "o")] == ["D_LIB"]
    # a negative addend lands below the base
    addend_world(monkeypatch, world, lib + [rm.Ref("game", "D_SIZED", addend=-0xF8)])
    assert [n for n, _, _ in rm.psyq_only_symbols("x.elf", "o")] == ["D_LIB2"]
    # the words follow: nothing of a reached variable is masked
    addend_world(monkeypatch, world, lib + [rm.Ref("game", "D_ALIAS", addend=9)])
    assert rm.psyq_only_words("x.elf", "o") == [0x80090110]


def test_an_addend_in_a_reachable_data_table_decides_what_the_table_reaches(monkeypatch):
    world = {"D_TABLE": (0x80091000, 8), "D_ALIAS": (0x80090000, 0), "D_LIB": (0x80090008, 4), "D_UNREACHED": (0x80092000, 8)}
    refs = [rm.Ref("lib", "D_LIB"), rm.Ref("game", "D_TABLE"), rm.Ref("data", "D_ALIAS", "D_TABLE", 0, True, 8)]
    addend_world(monkeypatch, world, refs)
    assert rm.psyq_only_symbols("x.elf", "o") == []
    refs[2] = rm.Ref("data", "D_ALIAS", "D_TABLE", 0, True, 0)
    addend_world(monkeypatch, world, refs)
    assert rm.psyq_only_symbols("x.elf", "o") == [("D_LIB", 0x80090008, 4)]
    # the table not reached by the game: its addend is not followed
    refs = [rm.Ref("lib", "D_LIB"), rm.Ref("game", "D_UNREACHED"), rm.Ref("data", "D_ALIAS", "D_TABLE", 0, True, 8)]
    addend_world(monkeypatch, world, refs)
    assert rm.psyq_only_symbols("x.elf", "o") == [("D_LIB", 0x80090008, 4)]
    # two hops, the addends adding up through the tables: game -> T1 -> ALIAS+8 ... the second table sits at that address
    world2 = {"D_T1": (0x80091000, 4), "D_ALIAS": (0x80093000, 0), "D_T2": (0x80093004, 4), "D_ALIAS2": (0x80090000, 0),
              "D_LIB": (0x80090008, 4)}
    refs = [rm.Ref("lib", "D_LIB"), rm.Ref("game", "D_T1"), rm.Ref("data", "D_ALIAS", "D_T1", 0, True, 4),
            rm.Ref("data", "D_ALIAS2", "D_T2", 0, True, 8)]
    addend_world(monkeypatch, world2, refs)
    assert rm.psyq_only_symbols("x.elf", "o") == []


def test_an_undetermined_addend_keeps_the_whole_data_interval_compared(monkeypatch):
    world = {"D_ALIAS": (0x80090000, 0), "D_LOW": (0x8008F000, 4), "D_HIGH": (0x80098000, 4)}
    refs = [rm.Ref("lib", "D_LOW"), rm.Ref("lib", "D_HIGH"), rm.Ref("game", "D_ALIAS", addend=None)]
    addend_world(monkeypatch, world, refs)
    assert rm.psyq_only_symbols("x.elf", "o") == []                 # below the symbol too: the target can be negative
    # an unresolved table entry is followed with its (undetermined) addend too, in both directions
    for lib in ("D_HIGH", "D_LOW"):
        refs = [rm.Ref("lib", lib), rm.Ref("game", "D_T"), rm.Ref("data", "D_ALIAS", "D_T", 0, True, None)]
        addend_world(monkeypatch, {**world, "D_T": (0x80091000, 4)}, refs)
        assert rm.psyq_only_symbols("x.elf", "o") == [], lib
    # a table the game does not reach is not followed
    refs = [rm.Ref("lib", "D_LOW"), rm.Ref("data", "D_ALIAS", "D_T", 0, True, None)]
    addend_world(monkeypatch, {**world, "D_T": (0x80091000, 4)}, refs)
    assert [n for n, _, _ in rm.psyq_only_symbols("x.elf", "o")] == ["D_LOW"]


def test_a_tuple_of_addends_reaches_each_target(monkeypatch):
    world = {"D_ALIAS": (0x80090000, 0), "D_A": (0x80090008, 4), "D_B": (0x80090108, 4), "D_C": (0x80090208, 4)}
    lib = [rm.Ref("lib", "D_A"), rm.Ref("lib", "D_B"), rm.Ref("lib", "D_C")]
    addend_world(monkeypatch, world, lib + [rm.Ref("game", "D_ALIAS", addend=(8, 0x108))])
    assert [n for n, _, _ in rm.psyq_only_symbols("x.elf", "o")] == ["D_C"]


@needs_as
def test_a_reused_lo16_reaches_every_high_half_of_its_symbol_in_a_real_object(tmp_path):
    """The reviewer's case: two high halves of one unsized symbol live in $t0 and $t1, a later load goes through $t0 (the earlier
    one). Its address is D_ALIAS+0x10008 = D_LIB, which the game therefore reaches; D_LIB3 (the later one's target) is reached too,
    the rule does not decide between them."""
    assemble(tmp_path, "game.o", """
.text
lui $t0, %hi(D_ALIAS+0x10000)
addiu $t0,$t0,%lo(D_ALIAS+0x10000)
lui $t1, %hi(D_ALIAS+0x20000)
addiu $t1,$t1,%lo(D_ALIAS+0x20000)
lw $t2, %lo(D_ALIAS+0x10008)($t0)
""")
    assemble(tmp_path, "psyq_text.s.o", ".text\nlui $t0, %hi(D_LIB)\naddiu $t0,$t0,%lo(D_LIB)\n")
    table = {"main_DATA_START": {(0x80080000, 0)}, "main_BSS_END": {(0x800C0000, 0)},
             "D_ALIAS": {(0x80080000, 0)}, "D_LIB": {(0x80090008, 4)}, "D_LIB3": {(0x800A0008, 4)}}
    stats = {}
    refs = rm.reference_edges(tmp_path / "objs", stats)
    assert [r.addend for r in refs if r.kind == "game"] == [0x10000, 0x10000, 0x20000, 0x20000, (0x10008, 0x20008)]
    assert stats["reused-all"] == 1
    lib3 = [rm.Ref("lib", "D_LIB3")]
    assert rm.select_psyq_only(table, set(), 0x80080000, 0x800C0000, refs + lib3)[0] == []      # both targets are reached
    # the reviewer's copied-base case: $t0 holds the earlier base, is copied into $t1, which a different same-symbol `lui` also
    # writes; the load through $t1 really reads D_ALIAS+0x10008 = D_LIB (0x80090008), which must stay compared
    assemble(tmp_path, "game.o", """
.text
lui $t0, %hi(D_ALIAS+0x10000)
addiu $t0,$t0,%lo(D_ALIAS+0x10000)
lui $t1, %hi(D_ALIAS+0x20000)
addiu $t1,$t1,%lo(D_ALIAS+0x20000)
move $t1, $t0
lw $t3, %lo(D_ALIAS+0x10008)($t1)
""")
    refs = rm.reference_edges(tmp_path / "objs", {})
    assert [r.addend for r in refs if r.kind == "game"][-1] == (0x10008, 0x20008)
    assert rm.select_psyq_only(table, set(), 0x80080000, 0x800C0000, refs + [rm.Ref("lib", "D_LIB")])[0] == []
    # and with the two high halves alone D_LIB is still protected while a target no high half reaches is not
    table["D_FAR"] = {(0x800B0008, 4)}
    sel = rm.select_psyq_only(table, set(), 0x80080000, 0x800C0000, refs + [rm.Ref("lib", "D_LIB"), rm.Ref("lib", "D_FAR")])[0]
    assert sel == [("D_FAR", 0x800B0008, 4)]


@needs_as
def test_an_undetermined_negative_target_keeps_the_storage_below_the_symbol_compared(tmp_path):
    """The reviewer's case through the real reader: D_ALIAS-0x1000 whose high half is a literal, so only the LO16 is relocated and its
    addend cannot be determined; D_LOW at 0x8008F000 is the actual target and is library-named."""
    assemble(tmp_path, "game.o", ".text\nlui $t0, 0x8009\nlw $t1, %lo(D_ALIAS-0x1000)($t0)\n")
    assemble(tmp_path, "psyq_text.s.o", ".text\nlui $t0, %hi(D_LOW)\naddiu $t0,$t0,%lo(D_LOW)\n")
    table = {"main_DATA_START": {(0x80080000, 0)}, "main_BSS_END": {(0x800C0000, 0)},
             "D_ALIAS": {(0x80090000, 0)}, "D_LOW": {(0x8008F000, 4)}}
    stats = {}
    refs = rm.reference_edges(tmp_path / "objs", stats)
    assert [(r.target, r.addend) for r in refs if r.kind == "game"] == [("D_ALIAS", None)]
    assert stats["undetermined"] == 1
    assert rm.select_psyq_only(table, set(), 0x80080000, 0x800C0000, refs) == ([], [])


def test_a_word_shared_with_game_storage_is_not_masked_whole(monkeypatch):
    """Rounding to words must not take a word the game's own variable also occupies: D_LIB ends mid-word and D_GAME starts in that word."""
    psyq_world(monkeypatch, {"D_LIB": (0x80090000, 6), "D_GAME": (0x80090006, 4)}, {"D_LIB": {"lib"}, "D_GAME": {"game"}})
    assert rm.psyq_only_symbols("x.elf", "objs") == [("D_LIB", 0x80090000, 6)]
    assert rm.psyq_only_words("x.elf", "objs") == [0x80090000]                   # 0x80090004 is shared: compared
    # the same neighbour in a word of its own: both words are the library's
    psyq_world(monkeypatch, {"D_LIB": (0x80090000, 6), "D_GAME": (0x80090008, 4)}, {"D_LIB": {"lib"}, "D_GAME": {"game"}})
    assert rm.psyq_only_words("x.elf", "objs") == [0x80090000, 0x80090004]
    # an unreferenced symbol or one at the start of the next word is also a neighbour when it touches the word
    psyq_world(monkeypatch, {"D_LIB": (0x80090000, 6), "D_SPARE": (0x80090006, 2)}, {"D_LIB": {"lib"}})
    assert rm.psyq_only_words("x.elf", "objs") == [0x80090000]


def test_the_generated_entry_never_takes_a_word_an_explicit_entry_lists(monkeypatch):
    psyq_world(monkeypatch, {"D_LIB": (0x80090000, 16), "D_OTHER": (0x80090100, 4)}, {"D_LIB": {"lib"}})
    res = rm.resolve(entries("- {generate: psyq-only, class: hle-state, reason: r}\n"
                             "- {lo: 0x80090004, hi: 0x80090007, class: host-value, reason: r}\n"
                             "- {symbol: D_OTHER, class: kernel, reason: r}\n"), elf="x.elf", objects_dir="objs")
    by_class = {e.cls: addrs for e, addrs in res.entries}
    assert by_class["hle-state"] == [0x80090000, 0x80090008, 0x8009000C]
    assert by_class["host-value"] == [0x80090004] and by_class["kernel"] == [0x80090100]
    # a symbol that starts in the middle of a word masks both words it touches
    psyq_world(monkeypatch, {"D_ODD": (0x80090002, 4)}, {"D_ODD": {"lib"}})
    res = rm.resolve(entries("- {generate: psyq-only, class: hle-state, reason: r}\n"), elf="x.elf", objects_dir="objs")
    assert res.entries[0][1] == [0x80090000, 0x80090004]


def test_generate_needs_the_objects(monkeypatch):
    fake_symbols(monkeypatch, {})
    with pytest.raises(rm.MaskError, match="needs the build's objects"):
        rm.resolve(entries("- {generate: psyq-only, class: hle-state, reason: r}\n"), elf="x.elf")


# --- the real list against a built tree -----------------------------------------------------------------------------------------

ELF, OBJS = ROOT / "build/us/main.elf", ROOT / "build/us/main"
built = pytest.mark.skipif(not (ELF.is_file() and ELF.with_suffix(".map").is_file() and OBJS.is_dir() and list(OBJS.rglob("*.o"))), reason="run `make` first")


@built
def test_the_real_list_resolves_to_a_stable_disjoint_mask():
    words = rm.load_words(ROOT / "config" / "pc_ram_excluded.yaml")
    a, b = rm.resolve(words, ELF, OBJS), rm.resolve(words, ELF, OBJS)
    assert a.sha1 == b.sha1 and a.mask_text() == b.mask_text() and a.words > 0
    assert rm.read_mask_text(a.mask_text())[0] == a.sha1
    addrs = [x for _, ws in a.entries for x in ws]
    assert len(addrs) == len(set(addrs)) == sum(r[1] for r in a.runs)
    assert {e.cls for e, _ in a.entries} <= set(rm.CLASSES)
    assert all(BASE <= x < BASE + rm.RAM_SIZE and x % 4 == 0 for x in addrs)


@built
def test_the_psyq_only_set_is_library_data_that_no_game_object_names():
    syms = rm.psyq_only_symbols(ELF, OBJS)
    assert len(syms) > 100
    table, funcs = rm.elf_symbol_table(ELF)
    lo, end = rm.data_range(table, ELF)
    refs = rm.reference_edges(OBJS)
    game = {r.target for r in refs if r.kind == "game"}
    lib = {r.target for r in refs if r.kind == "lib"}
    for name, addr, size in syms:
        assert name not in funcs and lo <= addr < end and size > 0
        assert name in lib and name not in game, name
    # known members and non-members: the library's reverb tables are in; the game's own tables are not
    names = {n for n, _, _ in syms}
    assert "D_80092EC4" in names and "D_800C5688" not in names           # the heap (the symbol that runs to the end of bss) is out


# --- field types and the CLI (r2 items 4 and 5) ---------------------------------------------------------------------------------

BAD_TYPES = [[], {}, ["kernel"], {"a": 1}, 5, None, True]


@pytest.mark.parametrize("bad", BAD_TYPES)
def test_a_class_or_window_of_the_wrong_type_is_a_mask_error_not_a_crash(bad):
    base = {"class": "kernel", "reason": "r", "lo": 0x80001000, "hi": 0x80001003}
    with pytest.raises(rm.MaskError, match="class"):
        rm.parse_words([{**base, "class": bad}])
    with pytest.raises(rm.MaskError, match="when_window|loaded chunk id"):
        rm.parse_words([{**base, "when_window": bad}] if bad is not None else [{**base, "when_window": "x"}])
    with pytest.raises(rm.MaskError, match="generate"):
        rm.parse_words([{"class": "kernel", "reason": "r", "generate": bad}])


@pytest.mark.parametrize("bad", ["[]", "{}", "[kernel]", "{a: 1}"])
@pytest.mark.parametrize("field", ["class", "when_window"])
def test_the_cli_of_the_generator_and_of_the_comparer_say_exit_2_for_a_wrong_typed_field(tmp_path, capsys, bad, field):
    import ramhash_compare as rcmp
    entry = {"class": "kernel", "when_window": "0x14"}
    entry[field] = bad
    f = tmp_path / "ex.yaml"
    f.write_text("version: 1\nranges: []\nwords:\n  - {lo: 0x80001000, hi: 0x80001003, reason: r, class: %s, when_window: %s}\n"
                 % (entry["class"], entry["when_window"]))
    assert rm.main(["--excluded", str(f), "--elf", str(tmp_path / "x.elf"), "--objects", str(tmp_path / "x")]) == 2
    err = capsys.readouterr().err
    assert err.count("\n") == 1 and err.startswith("ramhash_mask: setup error:") and "Traceback" not in err
    # the comparer's `ranges:` class goes through the same check
    if field == "class":
        g = tmp_path / "ranges.yaml"
        g.write_text("version: 1\nranges:\n  - {lo: 0x80000000, hi: 0x80000FFF, reason: r, class: %s}\n" % bad)
        with pytest.raises(rcmp.SetupError, match="class"):
            rcmp.load_excluded(g)


def test_the_generator_cli_refuses_an_out_file_it_may_not_write_with_one_setup_error_line(tmp_path, capsys, monkeypatch):
    import redux_otmap
    monkeypatch.setattr(redux_otmap, "BUILD", tmp_path / "build")      # keep the boundary independent of pytest's basetemp
    f = tmp_path / "ex.yaml"
    f.write_text("version: 1\nranges: []\nwords:\n  - {lo: 0x80001000, hi: 0x80001003, reason: r, class: kernel}\n")
    base = ["--excluded", str(f), "--elf", str(tmp_path / "x.elf"), "--objects", str(tmp_path / "x")]
    for out in (tmp_path / "mask.txt", "/etc/passwd", "relative-outside.txt"):
        assert rm.main([*base, "--out", str(out)]) == 2
        err = capsys.readouterr().err
        assert err.count("\n") == 1 and err.startswith("ramhash_mask: setup error:") and "--out" in err
    # a publication failure (the target is a directory) is the same one line and exit 2, no traceback
    (tmp_path / "build").mkdir()
    (tmp_path / "build" / "dir").mkdir()
    assert rm.main([*base, "--out", str(tmp_path / "build" / "dir")]) == 2
    err = capsys.readouterr().err
    assert err.count("\n") == 1 and err.startswith("ramhash_mask: setup error:")
    # a file under build/ is written and the summary printed
    assert rm.main([*base, "--out", str(tmp_path / "build" / "m.txt")]) == 0
    assert (tmp_path / "build" / "m.txt").read_text().startswith("rammask 1\n")


def test_the_real_tree_does_not_mask_the_word_that_shares_game_storage():
    """r2 regression: D_800C0F68 (46 bytes) ends in the middle of the word at 0x800C0F94, whose other half is the game's D_800C0F96."""
    if not (ROOT / "build/us/main.elf").is_file() or not (ROOT / "build/us/main.map").is_file() or not (ROOT / "build/us/main").is_dir():
        pytest.skip("needs a built tree")
    table, funcs = rm.elf_symbol_table(str(ROOT / "build/us/main.elf"))
    lo, end = rm.data_range(table, str(ROOT / "build/us/main.elf"))
    syms, words = rm.select_psyq_only(table, funcs, lo, end, rm.reference_edges(str(ROOT / "build/us/main")))
    assert 0x800C0F94 not in set(words) and len(syms) == 363


def test_a_failed_publication_is_one_setup_error_line_and_leaves_the_old_file(tmp_path, capsys, monkeypatch):
    import redux_otmap
    monkeypatch.setattr(redux_otmap, "BUILD", tmp_path / "build")
    (tmp_path / "build").mkdir()
    f = tmp_path / "ex.yaml"
    f.write_text("version: 1\nranges: []\nwords:\n  - {lo: 0x80001000, hi: 0x80001003, reason: r, class: kernel}\n")
    base = ["--excluded", str(f), "--elf", str(tmp_path / "x.elf"), "--objects", str(tmp_path / "x")]
    out = tmp_path / "build" / "m.txt"
    out.write_text("old\n")
    import os

    def boom(fd):
        raise OSError(28, "No space left on device")
    monkeypatch.setattr(os, "fsync", boom)
    assert rm.main([*base, "--out", str(out)]) == 2
    err = capsys.readouterr().err
    assert err.count("\n") == 1 and err.startswith("ramhash_mask: setup error:") and "No space" in err and "Traceback" not in err
    assert out.read_text() == "old\n" and [p.name for p in out.parent.iterdir()] == ["m.txt"]       # no partial file, no temporary left
