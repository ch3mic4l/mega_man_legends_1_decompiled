"""tools/pc/gtelib_check.py (the real-table check of rsin/rcos, `make pc-gtelib`) and the C side it drives, on a synthetic EXE. No game data:
the table is built from the formula."""
import math
import os
import struct
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import gtelib_check as g  # noqa: E402
import psxexe  # noqa: E402

PROGRAM = ROOT / "build/pc/pc_libgtetest"
TABLE_ADDR = 0x80092348
LOAD_ADDR = 0x80010000


def formula_table():
    return [round(4096 * math.sin(i * 2 * math.pi / 4096)) for i in range(g.TABLE_ENTRIES)]


def synthetic_exe(table):
    text = bytearray(TABLE_ADDR - LOAD_ADDR + 2 * g.TABLE_ENTRIES + 16)
    struct.pack_into(f"<{g.TABLE_ENTRIES}h", text, TABLE_ADDR - LOAD_ADDR, *table)
    return psxexe.pack(bytes(text), load_addr=LOAD_ADDR, entry=LOAD_ADDR)


def test_the_input_list_has_the_documented_shape():
    xs = g.inputs()
    assert len(xs) == 2 * g.RANGE + len(g.EDGES) + g.RANDOM == 36876
    assert xs[0] == -g.RANGE and xs[2 * g.RANGE - 1] == g.RANGE - 1 and xs[2 * g.RANGE:2 * g.RANGE + len(g.EDGES)] == g.EDGES
    assert all(-(1 << 31) <= x < (1 << 31) for x in xs)
    assert len(set(xs[-g.RANDOM:])) > g.RANDOM - 5      # a pseudo-random sequence, not a constant


def test_the_reference_is_the_sine_on_a_formula_table():
    t = formula_table()
    full = g.full_table(t)
    for x in range(4096):
        assert abs(full[x] - 4096 * math.sin(x * 2 * math.pi / 4096)) <= 0.5001
    assert g.expected(t, [0, 1024, 2048, 3072, 4096, -1024]) == [(0, 4096), (4096, 0), (0, -4096), (-4096, 0), (0, 4096), (-4096, 0)]


def test_table_must_have_1025_entries():
    with pytest.raises(ValueError):
        g.full_table([0] * 1024)


def test_each_mutation_changes_the_expected_results():
    t = formula_table()
    xs = g.inputs()
    base = g.expected(t, xs)
    for name, kw, table in g.mutations(t):
        assert g.expected(table, xs, **kw) != base, name


def test_compare_counts_the_differing_records_and_hides_values():
    xs = [1, 2, 3]
    want = [(5, 6), (7, 8), (9, 10)]
    res = [(1, 5, 6), (2, 7, 99), (3, 0, 0)]
    n, notes = g.compare(res, xs, want)
    assert n == 2 and notes == ["angle 2: rsin ok, rcos differs", "angle 3: rsin differs, rcos differs"]
    assert "99" not in " ".join(notes)       # the notes name angles and which function differs, never a value
    n, notes = g.compare([(9, 5, 6)] * 3, xs, want)
    assert n == 3 and "input list" in notes[0]


def test_parse_results_is_little_endian_triples():
    data = struct.pack("<iii", -5, 12, -13) + struct.pack("<iii", 1, 2, 3)
    assert g.parse_results(data) == [(-5, 12, -13), (1, 2, 3)]
    with pytest.raises(ValueError):
        g.parse_results(data[:-1])


def test_a_symlinked_or_hard_linked_result_file_is_refused(tmp_path):
    target = tmp_path / "t"
    target.write_text("keep")
    link = tmp_path / "real.bin"
    link.symlink_to(target)
    with pytest.raises(g.SetupError):
        g.prepare_output(link)
    link.unlink()
    os.link(target, link)
    with pytest.raises(g.SetupError):
        g.prepare_output(link)
    assert target.read_text() == "keep"
    link.unlink()
    plain = tmp_path / "plain.bin"
    plain.write_text("x")
    g.prepare_output(plain)
    assert not plain.exists()


def test_main_refuses_an_output_outside_build(capsys):
    assert g.main(["--out", "/tmp/not-build", "--no-build"]) == 2
    assert capsys.readouterr().out.startswith("pc-gtelib: setup error:")


@pytest.mark.skipif(not PROGRAM.is_file() or not (ROOT / "build/pc/syms.ld").is_file(), reason="make pc first")
def test_the_c_program_agrees_with_the_reference_on_a_synthetic_exe(tmp_path):
    for label, table in (("formula", formula_table()), ("scrambled", [(i * 7919) % 8193 - 4096 if i else 0 for i in range(g.TABLE_ENTRIES)])):
        exe = tmp_path / f"{label}.exe"
        out = tmp_path / f"{label}.bin"
        exe.write_bytes(synthetic_exe(table))
        r = subprocess.run([str(PROGRAM), "--real", str(exe), str(out)], capture_output=True, text=True, timeout=60)
        assert r.returncode == 0, r.stdout + r.stderr
        xs = g.inputs()
        results = g.parse_results(out.read_bytes())
        n, notes = g.compare(results, xs, g.expected(table, xs))
        assert n == 0, (label, notes)
        for name, kw, mutated in g.mutations(table):
            assert g.compare(results, xs, g.expected(mutated, xs, **kw))[0] > 0, (label, name)


@pytest.mark.skipif(not PROGRAM.is_file(), reason="make pc first")
def test_the_c_program_refuses_a_file_that_is_not_an_exe(tmp_path):
    bad = tmp_path / "bad.exe"
    bad.write_bytes(b"x" * 0x900)
    r = subprocess.run([str(PROGRAM), "--real", str(bad), str(tmp_path / "o.bin")], capture_output=True, text=True, timeout=60)
    assert r.returncode == 2 and "not the PS-X EXE" in r.stderr


def test_missing_reference_is_not_a_shorter_comparison():
    with pytest.raises(ValueError, match="reference rows"):
        g.compare([(1, 2, 3)], [1], [])


@pytest.mark.parametrize("fault", ["valid", "stale", "short", "extra", "reorder", "value", "control", "exit", "total"])
def test_real_table_verdict(tmp_path, monkeypatch, capsys, fault):
    import hashlib

    monkeypatch.setattr(g, "ROOT", tmp_path)
    monkeypatch.setattr(g.cd_check, "ROOT", tmp_path)
    exe = synthetic_exe(formula_table())
    for name, data in [(g.cd_check.EXTRACTED_EXE, exe), (g.cd_check.MAIN_ELF, b"x"),
                       ("build/pc/pc_libgtetest", b"x"), ("build/pc/syms.ld", b"x"),
                       (g.cd_check.CONFIG, f"files:\n  ROCK_NEO.EXE: {hashlib.sha1(exe).hexdigest()}\n".encode())]:
        path = tmp_path / name
        path.parent.mkdir(exist_ok=True, parents=True)
        path.write_bytes(data)

    def run(cmd, **kwargs):
        if cmd[0] == g.cd_check.NM:
            return subprocess.CompletedProcess(cmd, 0, "80092348 D D_80092348\n", "")
        # Independent of the quadrant and mutation implementations.
        rows = [struct.pack("<iii", x, round(4096 * math.sin((x % 4096) * math.pi / 2048)),
                            round(4096 * math.cos((x % 4096) * math.pi / 2048))) for x in g.inputs()]
        if fault == "short":
            rows.pop()
        if fault == "extra":
            rows.append(rows[-1])
        if fault == "reorder":
            rows.reverse()
        if fault == "value":
            rows[-1] = rows[-1][:4] + bytes(8)
        path = Path(cmd[-1])
        path.write_bytes(b"".join(rows))
        if fault == "stale":
            os.utime(path, (1, 1))
        total = 1 if fault == "total" else 36876
        return subprocess.CompletedProcess(cmd, int(fault == "exit"), f"pc-libgtetest: wrote {total} inputs\n", "")

    monkeypatch.setattr(g.subprocess, "run", run)
    if fault == "control":
        original = g.mutations
        monkeypatch.setattr(g, "mutations", lambda t: original(t)[:-1])
    rc = g.main(["--no-build"])
    out = capsys.readouterr().out
    assert rc == (0 if fault == "valid" else 1), out
    assert ("PASS" in out) == (fault == "valid")
    print(fault, out.splitlines()[-1])
