"""tools/fieldmacros.py (field-list macros for the lexical struct readers) and tools/recviews.py (the record-view census), m7-rectype1.
Synthetic C only; nothing here needs game data."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import devicelint  # noqa: E402
import extentlint  # noqa: E402
import fieldmacros  # noqa: E402
import recviews  # noqa: E402

HDR = ("#define REC_HEAD \\\n    u8 f00; /* 0x00 */ \\\n    u8 f01;\n"
       "#define REC_TAIL \\\n    s16 f02; \\\n    s16 f04;\n"
       "#define LIMIT \\\n    0x10\n"
       "typedef struct Rec {\n    REC_HEAD\n    REC_TAIL\n} Rec;\n"
       "typedef struct RecKind {\n    REC_HEAD\n    u32 word;\n} RecKind;\n")
FLAT = ("typedef struct Rec {\n    u8 f00;\n    u8 f01;\n    s16 f02;\n    s16 f04;\n} Rec;\n"
        "typedef struct RecKind {\n    u8 f00;\n    u8 f01;\n    u32 word;\n} RecKind;\n")


def test_expand_fields_and_keeps_other_macros():
    out = fieldmacros.expand(HDR)
    assert "typedef struct Rec {\n    u8 f00; /* 0x00 */ \n    u8 f01;\n    s16 f02; \n    s16 f04;\n} Rec;" in out
    assert "#define LIMIT" in out and "#define REC_HEAD" not in out
    assert fieldmacros.expand("int a;\n") == "int a;\n"


def test_extentlint_reads_macro_structs_like_flat_ones():
    sa, sb = dict(extentlint.SIZE), dict(extentlint.SIZE)
    ba, bb = {}, {}
    extentlint.parse_structs(HDR, sa, ba)
    extentlint.parse_structs(FLAT, sb, bb)
    assert ba == bb and ba["RecKind"]["word"] == 4
    assert extentlint.struct_types(HDR) == extentlint.struct_types(FLAT)


def test_devicelint_reads_header_macros(tmp_path):
    h = tmp_path / "rec.h"
    h.write_text(HDR)
    text = devicelint.read_text(str(h))
    assert devicelint.record_bodies(text)["RecKind"][0] == "struct"
    assert "u32 word;" in devicelint.record_bodies(text)["RecKind"][1]


def test_recviews_sites():
    body = ("void f(StgRec *obj) {\n"
            "    *(StgPos *)((u8 *)obj + 0x364) = obj->pos; /* PS1-layout */\n"
            "    *(u32 *)&obj->f15C = 1;\n"
            "    g((u8 *)obj + 0x388);\n"
            "    h((StgSub *)((u8 *)obj + 0x348));\n"
            "}\n")
    got = sorted(recviews.sites(body))
    assert got == sorted([("cast", "StgRec", 0x364, "StgPos"), ("fcast", "StgRec", 0x15C, "u32"),
                          ("raw", "StgRec", 0x388, "u8"), ("view", "StgRec", 0x348, "StgSub")])


def test_recviews_kind_resolution():
    """--kinds (m7-rectype1fix): a store or guard on f02 selects the site's kind; the first parameter takes the function's kinds
    (dispatch tables, callers, fixtures, hard rows); any other base stays unresolved."""
    body = ("void f(StgRec *owner, s32 i) {\n"
            "    StgRec *slot;\n"
            "    StgRec *peer;\n"
            "    slot = alloc();\n"
            "    slot->f02 = 0x20;\n"
            "    *(u32 *)((u8 *)slot + 0x328) = 1; /* PS1-layout */\n"
            "    *(u32 *)((u8 *)owner + 0x328) = 2; /* PS1-layout */\n"
            "    if (peer->f02 == 0x23) {\n"
            "        g((u8 *)peer + 0x364);\n"
            "    }\n"
            "    h((u8 *)other + 0x10);\n"
            "}\n")
    got = recviews.site_vars(body)
    res = {(s[4], s[2]): (kinds, how) for s, kinds, how in recviews.resolve_sites(body, got, {0x23}, 'caller')}
    assert res[("slot", 0x328)] == ({0x20}, "store")
    assert res[("owner", 0x328)] == ({0x23}, "caller")
    assert res[("peer", 0x364)] == ({0x23}, "guard")
    assert res[("other", 0x10)] == (set(), "?")
    assert recviews.kind_label({0x23, 0x20}) == "f02=0x20|0x23" and recviews.kind_label(set()) == "f02=?"
    # without the function's kinds the parameter is unresolved
    res = {(s[4], s[2]): how for s, _, how in recviews.resolve_sites(body, got, set(), '?')}
    assert res[("owner", 0x328)] == "?"


def test_recviews_caller_kinds_need_every_caller():
    tables = {"disp_a": {5}, "disp_b": {6}}
    callers = {"leaf": {"mid"}, "mid": {"disp_a", "disp_b"}, "half": {"disp_a", "setup"}, "loop": {"loop", "disp_a"}}
    got = recviews.caller_kinds(tables, callers)
    assert got["mid"] == {5, 6} and got["leaf"] == {5, 6}
    assert "half" not in got and "loop" not in got
