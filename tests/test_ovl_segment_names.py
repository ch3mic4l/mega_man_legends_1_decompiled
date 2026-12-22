"""config/ovl_segment_names.yaml and how tools/gen_ovl_yaml.py applies it (no disc needed).

The generator names an overlay's translation units `text` / `text_<vram>`; the table gives the descriptive names the committed
splat yamls carry. The disc-bound proof that the generator reproduces the committed files is tests/test_gen_ovl_yaml.py; here the
table is checked against the committed yamls (an independent source: the files the renames wrote), and its parser and the
rendering are checked on synthetic input.
"""
import sys
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import gen_ovl_yaml as gen  # noqa: E402

UNITS = gen.load_units()
IDS = [u["id"] for u in UNITS]


def committed_names():
    """{unit: {generated name: committed name}} read from the marked splat yamls: the first `c` row of the text segment is the
    generator's `text`, each later one `text_<vram of its offset>` (plan_rodata), and each `.rodata` row carries its `c` row's name."""
    found = {}
    for uid in IDS:
        text = gen.splat_yaml_path("us", uid).read_text()
        if not text.startswith(gen.MARKER):
            continue
        for seg in yaml.safe_load(text)["segments"]:
            if not isinstance(seg, dict) or seg["name"] != f"{uid}_text":
                continue
            base = seg["vram"] - seg["start"]
            cs = [s for s in seg["subsegments"] if s[1] == "c"]
            ro = [s for s in seg["subsegments"] if s[1] == ".rodata"]
            assert not ro or [s[2] for s in ro] == [s[2] for s in cs], uid
            for i, (off, _, name) in enumerate(cs):
                generated = "text" if i == 0 else f"text_{base + off:08X}"
                if name != generated:
                    found.setdefault(uid, {})[generated] = name
    return found


def test_the_committed_table_is_the_names_of_the_committed_marked_yamls():
    table = gen.load_segment_names(IDS)
    assert table == committed_names()
    assert sum(len(r) for r in table.values()) == 191


def test_the_committed_table_is_in_canonical_form():
    text = gen.SEGMENT_NAMES.read_text()
    assert gen.dump_segment_names(gen.parse_segment_names(text, IDS), IDS) == text


def test_the_oracle_refuses_a_corrupted_table():
    # a name changed in the table (not in the yamls) disagrees with the committed yamls
    table = gen.load_segment_names(IDS)
    table["st00"]["text_801010C4"] = "something_else"
    assert table != committed_names()
    del table["st00"]["text_801010C4"]
    assert table != committed_names()


# ---- render

def unit(uid="st01"):
    return {"id": uid, "kind": "stage", "vram": "0x80100000", "size": 0x100, "sha1": "0" * 40}


PLAN = {"rodata": 0x10, "files": [("text", 0x10, 0x40), ("text_80100080", 0x18, 0x80)]}


def rows(text):
    return [line.strip() for line in text.splitlines() if line.strip().startswith("- [")]


def test_render_applies_a_name_to_the_rodata_and_the_c_row_and_keeps_the_default_without_one():
    out = rows(gen.render(unit(), "us", 0x40, 0xC0, PLAN, {"text_80100080": "late_part"}))
    assert "- [0x10, .rodata, text]" in out and "- [0x40, c, text]" in out
    assert "- [0x18, .rodata, late_part]" in out and "- [0x80, c, late_part]" in out
    assert not any("text_80100080" in r for r in out)
    # no names: the generator's defaults, byte for byte what it wrote before the table
    assert gen.render(unit(), "us", 0x40, 0xC0, PLAN, {}) == gen.render(unit(), "us", 0x40, 0xC0, PLAN)


def test_render_applies_the_text_name_in_the_three_part_layout():
    out = rows(gen.render(unit(), "us", 0x40, 0xC0, None, {"text": "title_screen"}))
    assert "- [0x40, c, title_screen]" in out
    assert "- [0x0, data, head]" in out and "- [0xc0, data, data]" in out


def test_generated_names_of_a_plan_and_of_the_three_part_layout():
    assert gen.generated_names(PLAN) == ["text", "text_80100080"]
    assert gen.generated_names(None) == ["text"]


def test_a_stale_row_is_refused_and_a_name_without_a_row_keeps_its_default():
    table = {"st01": {"text_80100080": "late_part"}}
    assert gen.segment_names(table, "st01", ["text", "text_80100080"]) == {"text_80100080": "late_part"}
    assert gen.segment_names(table, "st02", ["text"]) == {}
    with pytest.raises(gen.SegmentNamesError, match="stale row.*text_80100080"):
        gen.segment_names(table, "st01", ["text", "text_80100090"])
    with pytest.raises(gen.SegmentNamesError, match="stale"):
        gen.segment_names({"st01": {"text": "title_screen"}}, "st01", ["text_80100080"])


# ---- the parser: accepted YAML forms (YAML 1.1 as PyYAML reads it)

@pytest.mark.parametrize("text", [
    "st01:\n  text_80100080: late_part\n",                     # block mappings, plain scalars
    "st01: {text_80100080: late_part}\n",                      # flow mapping in a block mapping
    "{st01: {text_80100080: late_part}}\n",                    # flow mappings only
    "'st01':\n  \"text_80100080\": 'late_part'\n",              # single- and double-quoted scalars
    "# a comment\nst01:   # trailing\n  text_80100080: late_part  # trailing\n",   # comments
    "---\nst01:\n  text_80100080: late_part\n...\n",          # explicit document start and end markers
])
def test_accepted_forms(text):
    assert gen.parse_segment_names(text, ["st01"]) == {"st01": {"text_80100080": "late_part"}}


@pytest.mark.parametrize("value", ["late_part", "'late_part'", '"late_part"'])     # the three accepted scalar styles, one each
def test_each_accepted_scalar_style(value):
    assert gen.parse_segment_names(f"st01:\n  text_80100080: {value}\n", ["st01"]) == {"st01": {"text_80100080": "late_part"}}


def test_the_committed_table_round_trips_load_dump_load():
    table = gen.load_segment_names(IDS)
    assert gen.parse_segment_names(gen.dump_segment_names(table, IDS), IDS) == table
    assert all(gen.descriptive_stem(n) for rows in table.values() for n in rows.values())


@pytest.mark.parametrize("word", sorted(gen.YAML11_NON_STRING))
def test_every_yaml11_null_or_bool_spelling_is_not_a_descriptive_stem(word):
    assert not gen.descriptive_stem(word)


def test_descriptive_stem_asks_the_resolver_too(monkeypatch):
    # a spelling left out of YAML11_NON_STRING that PyYAML resolves as a non-string is still refused (fail closed)
    monkeypatch.setattr(gen, "YAML11_NON_STRING", frozenset())
    assert not gen.descriptive_stem("yes") and not gen.descriptive_stem("null") and not gen.descriptive_stem("off")
    assert gen.descriptive_stem("late_part")


def test_an_empty_flow_mapping_is_the_empty_table_and_dumps_back():
    assert gen.parse_segment_names("{}\n", IDS) == {}
    assert gen.dump_segment_names({}, IDS).endswith("\n{}\n")
    assert gen.parse_segment_names(gen.dump_segment_names({}, IDS), IDS) == {}


# ---- refused forms and states

@pytest.mark.parametrize("text, msg", [
    ("", "0 YAML documents"),                                                         # empty (half-written) file
    ("# only a comment\n", "0 YAML documents"),
    ("- st01\n", "document is a list"),                                               # block sequence at the top
    ("st01: late_part\n", "non-empty mapping"),                                       # a unit that is not a mapping
    ("st01: {}\n", "non-empty mapping"),                                              # an empty unit
    ("st01:\n  text: a\nst01:\n  text_80100080: b\n", "duplicate key `st01`"),        # duplicate unit key
    ("st01:\n  text: a\n  text: b\n", "duplicate key `text`"),                        # duplicate generated key
    ("st01: &u\n  text: a\nst02: *u\n", "anchor"),                                    # anchor and alias
    ("st01:\n  text: !!str late_part\n", "explicit tag"),                             # explicit tag
    ("st01:\n  text: a\n---\nst02:\n  text: b\n", "2 YAML documents"),                # several documents
    ("st01:\n  text: [a\n", "not valid YAML"),                                        # broken syntax
    ("st01:\n  text: 0x10\n", "not a descriptive"),                                   # int scalar
    ("st01:\n  text: yes\n", "not a descriptive"),                                    # bool scalar (YAML 1.1)
    ("st01:\n  text: null\n", "not a descriptive"),                                   # null scalar
    ("st01:\n  text: 'null'\n", "YAML 1.1 reads it plain as a non-string"),           # quoted null: plain on dump (review P2 #1)
    ("st01:\n  text: 'yes'\n", "YAML 1.1 reads it plain as a non-string"),            # quoted bool
    ("st01:\n  text: \"off\"\n", "YAML 1.1 reads it plain as a non-string"),           # double-quoted bool
    ("st01:\n  text: 'y'\n", "YAML 1.1 reads it plain as a non-string"),              # YAML 1.1 bool y (PyYAML: a string)
    ("st01:\n  text: 'n'\n", "YAML 1.1 reads it plain as a non-string"),              # YAML 1.1 bool n
    ("st01:\n  text: 'NULL'\n", "not a descriptive"),                                 # upper case: also not a stem
    ("st01:\n  text: |-\n    late_part\n", "literal block scalar"),                 # literal, strip chomping (review P2 #2)
    ("st01:\n  text: >-\n    late_part\n", "folded block scalar"),                  # folded, strip chomping
    ("st01:\n  text: |\n    late_part\n", "literal block scalar"),                  # literal, clip chomping
    ("st01:\n  text: >\n    late_part\n", "folded block scalar"),                   # folded, clip chomping
    ("st01: [late_part]\n", "non-empty mapping"),                                    # flow sequence as a unit
    ("st01:\n  text: Late_Part\n", "not a descriptive"),                              # not lower case
    ("st01:\n  text: text_80100080\n", "not a descriptive"),                          # a generated name as the name
    ("st01:\n  text_8010008: a\n", "not a generated segment name"),                   # short vram
    ("st01:\n  text_8010008a: a\n", "not a generated segment name"),                  # lower-case hex
    ("st01:\n  game_80100080: a\n", "not a generated segment name"),
    ("st01:\n  1: a\n", "not a generated segment name"),                              # int key
    ("st99:\n  text: a\n", "not a unit of the overlay inventory"),                    # unknown unit
    ("st01:\n  text: a\n  text_80100080: a\n", "names both"),                         # one name for two segments
])
def test_refused_forms(text, msg):
    with pytest.raises(gen.SegmentNamesError, match=msg):
        gen.parse_segment_names(text, ["st01", "st02"])


# Collections where a scalar belongs, the merge key, and texts PyYAML itself fails on with something else than a YAMLError
# (m7-ovlnames1fix2): each ends in SegmentNamesError, never in a TypeError, ValueError or RecursionError.
@pytest.mark.parametrize("text, msg", [
    ("st01: {text: [late_part]}\n", "not a descriptive"),                             # flow sequence as a name
    ("st01:\n  text:\n    - late_part\n", "not a descriptive"),                       # block sequence as a name
    ("st01: {text: {nested: late_part}}\n", "not a descriptive"),                     # flow mapping as a name
    ("st01:\n  text:\n    nested: late_part\n", "not a descriptive"),                 # block mapping as a name
    ("st01: {text: []}\n", "not a descriptive"),                                      # empty collections
    ("st01: {text: {}}\n", "not a descriptive"),
    ("{[a]: {text: x}}\n", "a sequence as a key"),                                    # unit level: flow sequence key
    ("? [a]\n: {text: x}\n", "a sequence as a key"),                                  # unit level: explicit key
    ("{{a: b}: {text: x}}\n", "a mapping as a key"),                                  # unit level: flow mapping key
    ("? {a: b}\n", "a mapping as a key"),                                             # unit level: explicit mapping key, no value
    ("st01: {[a]: b}\n", "a sequence as a key"),                                      # name level
    ("st01:\n  ? {a: b}\n  : c\n", "a mapping as a key"),
    ("%YAML 1.1\n---\nst01: {text: late_part}\n", "a directive .%YAML"),
    ("<<: {st01: {text: late_part}}\n", "the merge key `<<`"),                        # merge key, unit level
    ("<<: late_part\n", "the merge key `<<`"),
    ("'<<': {text: late_part}\n", "`<<` is not a unit"),                              # quoted: a string, refused by the name rules
    ("st01:\n  <<: {text: late_part}\n", "the merge key `<<`"),                      # merge key, name level
    ("st01:\n  <<: [{text: late_part}]\n", "the merge key `<<`"),
    ("st01:\n  <<: late_part\n", "the merge key `<<`"),
    ("st01:\n  text: {<<: {a: b}}\n", "the merge key `<<`"),                         # below the name level
    ("st01:\n  \"<<\": late_part\n", "`<<` is not a generated segment name"),        # quoted
    ("st01:\n  =: late_part\n", "`=` is not a generated segment name"),              # YAML 1.1 value key
    ("st01:\n  text: 2026-13-45\n", "not a descriptive"),                            # timestamp form, no such date
    ("st01:\n  text: 0x_\n", "not a descriptive"),                                   # int form without digits
    ('st01:\n  text: "\\U00110000"\n', "not valid YAML"),                            # escape past the last code point
    ('st01:\n  text: "\\UFFFFFFFF"\n', "not valid YAML"),
    pytest.param("st01:\n  text: " + "[" * 2000 + "]" * 2000 + "\n", "cannot be loaded", id="nested-past-the-recursion-limit"),
])
def test_collections_merge_keys_and_loader_failures_end_in_the_controlled_error(text, msg):
    with pytest.raises(gen.SegmentNamesError, match=msg):
        gen.parse_segment_names(text, ["st01", "st02"])


def test_a_missing_or_unreadable_table_is_refused(tmp_path):
    with pytest.raises(gen.SegmentNamesError, match="cannot be read"):
        gen.load_segment_names(IDS, tmp_path / "nope.yaml")
    bad = tmp_path / "bad.yaml"
    bad.write_bytes(b"st01:\n  text: \xff\n")
    with pytest.raises(gen.SegmentNamesError, match="cannot be read"):
        gen.load_segment_names(IDS, bad)


def test_dump_refuses_an_unknown_unit():
    with pytest.raises(gen.SegmentNamesError, match="unknown unit"):
        gen.dump_segment_names({"st99": {"text": "a"}}, IDS)


@pytest.mark.parametrize("text, msg", [
    ("st00:\n  text: a\n  text: b\n", "duplicate key `text`"),
    ("st00: {text: [late_part]}\n", "not a descriptive"),                             # collection as a name
    ("st00: {[a]: b}\n", "a sequence as a key"),                                      # collection as a key
])
def test_main_exits_2_on_a_refused_table_before_reading_the_disc(tmp_path, monkeypatch, capsys, text, msg):
    bad = tmp_path / "t.yaml"
    bad.write_text(text)
    monkeypatch.setattr(gen, "SEGMENT_NAMES", bad)
    monkeypatch.setattr(gen, "ROOT", tmp_path)      # no extract/ here: the table must be refused first
    monkeypatch.setattr(gen, "load_units", lambda version="us": UNITS)
    assert gen.main(["--check"]) == 2
    err = capsys.readouterr().err
    assert err.startswith("gen_ovl_yaml: error: ") and msg in err and "Traceback" not in err
