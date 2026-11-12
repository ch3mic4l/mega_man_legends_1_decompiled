"""tools/pc/signidx.py, the report of signed terms converted into a u32 array index (the P-S6.2 class), on scratch
files written here (host gcc, `-Iinclude` only; no build, no game data): rule `index` (a signed narrow field added
to a u32 inside `[]`), rule `var` (a signed value converted into a u32 local that a later subscript names), and
the forms that stay quiet (a signed index, a u8 term, a u32 local never used as an index)."""
import shutil
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import signidx  # noqa: E402

pytestmark = pytest.mark.skipif(shutil.which("gcc") is None, reason="needs the host gcc")

SRC = """typedef unsigned int u32; typedef signed char s8; typedef unsigned char u8; typedef int s32;
typedef struct { s8 f0D; u8 f0E; } Fx;
extern u8 tab[];
u8 bad_index(Fx *fx, u32 t) { return tab[t * 16 + fx->f0D * 4]; }
u8 good_index(Fx *fx, u32 t) { return tab[(s32)t * 16 + fx->f0D * 4]; }
u8 u8_term(Fx *fx, u32 t) { return tab[t * 16 + fx->f0E * 4]; }
u8 bad_var(u8 count) {
    u32 idx;
    idx = (0xF0 - count) % 6;
    return tab[idx * 2];
}
u32 quiet_var(u8 count) {
    u32 v;
    v = (0xF0 - count) % 6;
    return v;
}
"""


def sites(tmp_path, text):
    (tmp_path / "src").mkdir()
    (tmp_path / "src" / "x.c").write_text(text)
    lines = text.splitlines()
    return sorted(signidx.sites_of(tmp_path, "src/x.c", lambda root, rel: [], lambda rel: lines))


def test_rules(tmp_path):
    found = sites(tmp_path, SRC)
    assert [(ln, rule) for _, ln, _, rule, _ in found] == [(4, "index"), (9, "var")]


def test_in_subscript():
    assert signidx.in_subscript("a[b + c]", 5)
    assert not signidx.in_subscript("a[b] + c", 7)
    assert signidx.in_subscript("a[b[c] + d]", 9)


def test_compile_failure_is_setup_error(tmp_path):
    with pytest.raises(signidx.pc_check.SetupError, match="gcc failed on src/x.c"):
        sites(tmp_path, '#include "missing_header.h"\nint f(void) { return 0; }\n')


def test_main_exit_2_on_compile_failure(tmp_path, monkeypatch, capsys):
    (tmp_path / "src").mkdir()
    bad = tmp_path / "src" / "bad.c"
    bad.write_text("int f(void) { return }\n")
    monkeypatch.setattr(signidx.pc_check, "ROOT", tmp_path)
    monkeypatch.setattr(signidx.pc_check, "gcc_flags_memo", lambda root: (lambda r, rel: []))
    monkeypatch.setattr(sys, "argv", ["signidx.py", str(bad)])
    assert signidx.main() == 2
    assert "signidx: setup error: gcc failed on src/bad.c" in capsys.readouterr().err
