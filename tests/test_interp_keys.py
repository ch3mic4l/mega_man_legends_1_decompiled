"""Synthetic N8 boundaries and the success paths of the actual pool allocators."""
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def test_keys(tmp_path):
    interp = ROOT / "src/pc/features/interp"
    exe = tmp_path / "keys"
    pool = ROOT / "src/main/pool_alloc.c"
    subprocess.run(["gcc", "-std=gnu17", "-DVERSION_PC", "-DNON_MATCHING", "-I", ROOT / "include",
                    "-I", ROOT / "src/pc/runtime", "-ffunction-sections", "-c", pool, "-o", tmp_path / "pool.o"], check=True)
    subprocess.run(["gcc", "-std=c17", "-Wall", "-Wextra", "-Werror", "-I", interp,
                    "-I", ROOT / "include", interp / "keys.c", ROOT / "tests/interp_keys.c",
                    "-Wl,--gc-sections", tmp_path / "pool.o", "-o", exe], check=True)
    subprocess.run([exe], check=True)


def test_allocations():
    bodies = {}
    for folder in ("main", "ovl"):
        for path in (ROOT / "src" / folder).rglob("*.c"):
            for name, body in re.findall(r"^u8 \*Pool_take_(\w+)\([^)]*\) \{(.*?)^\}",
                                         path.read_text(), re.M | re.S):
                assert name not in bodies
                bodies[name] = body
    expected = dict(class20_actor="0", class40_actor="0", class60_actor="0x88",
                    child_effect_slot="0x88", small_effect="0x14", classC0_object="0",
                    classE0_object="0x14", classE0_object_at="0x14")
    assert bodies.keys() == expected.keys()
    for name, body in bodies.items():
        var = "rec" if name.endswith("_at") else "slot"
        assert body.count("PC_HOOK(key_take") == 1
        assert re.search(rf"PC_HOOK\(key_take, {var}, {expected[name]}\);\s+return {var};", body)
        assert body.count("return ") == (3 if var == "rec" else 2)


def test_missing_evidence(tmp_path):
    import runpy
    import pytest
    check = runpy.run_path(str(ROOT / "tests/interp_keys_game.py"))
    path = tmp_path / "capture"
    end = b"end pass=2 errors=0 midpass=0 reason=end_pass stage=3\n"
    a, b = b"S pass=1 stage=0\n", b"S pass=2 stage=3\n"
    for bad in (a+b, a+end, b+end, a+a+b+end, a+b+end+end, a+b+end.replace(b"errors=0", b"errors=1")):
        path.write_bytes(bad)
        with pytest.raises(ValueError):
            check["states"](path, 2)
    path.write_bytes(a+b+end)
    rows = check["states"](path, 2)
    for other in ([a], [a, a], [a, b, b]):
        with pytest.raises(ValueError):
            check["compare"](rows, other)
    with pytest.raises(ValueError):
        check["instrument"](path, [("missing", "", 1)])
    with pytest.raises(ValueError):
        check["route"]([b"stage=0 area=3 flag606=0"])
    summary = b"N8 frames=26659 failures=0\n"
    for bad in (b"", summary * 2, summary.replace(b"failures=0", b"failures=1")):
        with pytest.raises(ValueError):
            check["require_audit"](bad)
