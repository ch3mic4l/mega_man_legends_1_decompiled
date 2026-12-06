"""tools/pc/nullslot.py, the report of PS1_P follows with no null test (the low-RAM class, m7-segroute12), on scratch files
written here (host gcc preprocessing with `-Iinclude` only, m2c's pycparser; no build, no game data): an untested follow of a
field some function tests for 0 is reported, the same follow with its test, a constant address, a tested local, a tested
result pointer and a tested base plus an offset are not, a byte compared with 0 is not a test of an address, and a preprocessor failure exits 2."""
import shutil
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import nullslot  # noqa: E402

pytestmark = pytest.mark.skipif(shutil.which("gcc") is None, reason="needs the host gcc")

SRC = """typedef unsigned int u32; typedef unsigned char u8;
void *ps1_to_host(u32 addr);
#define PS1_P(T, v) ((T *)ps1_to_host((u32)(v)))
typedef struct { u8 f00; u8 f01; u8 pad[2]; u32 link; u32 other; u32 bytes; } Rec;
extern u32 table[];
void tests_link(Rec *r) { if (r->link != 0) { PS1_P(u8, r->link)[0] = 1; } }
void follows_link(Rec *r) { PS1_P(u8, r->link)[1] = 2; }
void follows_other(Rec *r) { PS1_P(u8, r->other)[1] = 2; }
void constant(void) { PS1_P(u8, 0x80010000)[0] = 1; }
void tested_local(Rec *r) { u32 p = r->link; if (p) { PS1_P(u8, p)[0] = 1; } }
void tested_result(Rec *r) { u8 *q; q = PS1_P(u8, r->link); if (q != 0) { q[0] = 1; } }
void tests_table(int i) { if (table[i] == 0) { return; } }
void follows_table(int i) { PS1_P(u8, table[i + 1])[0] = 3; }
void byte_test(Rec *r) { if (((u8 *)PS1_P(u8, r->bytes))[4] == 0) { return; } }
void follows_bytes(Rec *r) { PS1_P(u8, r->bytes)[0] = 3; }
void tested_plus(int i) { if (table[i] != 0) { PS1_P(u8, table[i] + 0xA)[0] = 2; } }
"""


def scan(tmp_path, text):
    (tmp_path / "src").mkdir()
    (tmp_path / "src" / "x.c").write_text(text)
    return nullslot.scan(tmp_path, ["src/x.c"], lambda root, rel: [], 1)


def test_sites_and_nullable(tmp_path):
    sites, nullable = scan(tmp_path, SRC)
    funcs = {s[3]: s for s in sites}
    assert "<Rec*>->link" in nullable and "table[]" in nullable
    assert "<Rec*>->bytes" not in nullable           # a byte read through a u8 cast, compared with 0: not an address test
    reported = sorted(s[3] for s in sites if s[5] in nullable and nullslot.specific(s[5]))
    assert reported == ["follows_link", "follows_table"]
    assert {"constant", "tested_local", "tested_result", "tests_link", "tested_plus"}.isdisjoint(funcs)
    assert funcs["follows_link"][2] == "field" and funcs["follows_table"][2] == "table"
    assert funcs["follows_other"][5] == "<Rec*>->other"   # reported by --all only (no function tests it)


def test_specific():
    assert nullslot.specific("<StgRec*>->f38") and nullslot.specific("Scene_slot_actors[]")
    assert not nullslot.specific("<s32*>[]") and not nullslot.specific("*<u32*>")


def test_preprocessor_failure_is_setup_error(tmp_path):
    with pytest.raises(nullslot.pc_check.SetupError, match="preprocessor failed"):
        scan(tmp_path, '#include "missing_header.h"\nint f(void) { return 0; }\n')


def test_main_exit_2_on_failure(tmp_path, monkeypatch, capsys):
    (tmp_path / "src").mkdir()
    bad = tmp_path / "src" / "bad.c"
    bad.write_text("int f(void) { return }\n")
    monkeypatch.setattr(nullslot.pc_check, "ROOT", tmp_path)
    monkeypatch.setattr(nullslot.pc_check, "gcc_flags_memo", lambda root: (lambda r, rel: []))
    assert nullslot.main(["-j", "1", str(bad)]) == 2
    assert "nullslot: setup error:" in capsys.readouterr().err
