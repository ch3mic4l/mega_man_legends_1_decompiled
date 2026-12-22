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
