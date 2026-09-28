"""config/compilers.yaml must agree with the gate D1 decision (docs/compiler.md) and with the
constants the M2 harness (tools/compiler_matrix.py) used to reach it. Nothing else reads the file
until configure.py arrives in M3."""
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import compiler_matrix as cm  # noqa: E402

CONFIG = yaml.safe_load((ROOT / "config" / "compilers.yaml").read_text())


def unit(name):
    """Effective settings for a unit: the default block with the unit's own keys on top."""
    return {**CONFIG["default"], **CONFIG["units"][name]}


def test_units_are_main_overlays_logo():
    assert set(CONFIG["units"]) == {"main", "overlays", "logo"}


def test_d1_table():
    for name in ("main", "overlays", "logo"):
        u = unit(name)
        assert u["cc1"]["version"] == "2.7.2-psx"
        assert u["char"] == "unsigned"
        assert u["aspsx"] == "2.56"
        assert u["opt"] == "-O2"
    assert unit("main")["g"] == 32
    assert unit("overlays")["g"] == 0
    assert unit("logo")["g"] == 0


def test_main_g_is_marked_provisional_and_only_main():
    assert CONFIG["units"]["main"]["g_provisional"] is True
    assert "g_provisional" not in CONFIG["units"]["overlays"]
    assert "g_provisional" not in CONFIG["units"]["logo"]


def test_overlay_kinds_match_the_inventory():
    inventory = yaml.safe_load((ROOT / "config" / "overlays.us.yaml").read_text())
    assert set(CONFIG["units"]["overlays"]["kinds"]) == {u["kind"] for u in inventory["units"]}


def test_cc1_path_matches_version():
    d = CONFIG["default"]["cc1"]
    assert d["path"] == f"bin/gcc-{d['version']}/cc1"


def test_agrees_with_harness_constants():
    d = CONFIG["default"]
    assert d["cc1"]["version"] in cm.CC1_VERSIONS
    assert d["aspsx"] in cm.ASPSX_VERSIONS
    assert unit("main")["g"] in cm.G_VALUES
    assert d["cc1_flags"] == cm.BASE_CC1_FLAGS
    assert d["as"]["flags"] == cm.AS_FLAGS
    assert d["maspsx"]["flags"] == ["--expand-div"]
    assert d["cpp"]["flags"] == ["-undef", "-nostdinc", "-Iinclude", "-DVERSION_US"]


def test_pipeline_docs_pass_unit_g_to_maspsx_and_keep_final_as_at_g0():
    """maspsx defaults its small-data limit to 0 and does not inherit cc1's -G, so every written
    pipeline must hand it the unit's -G explicitly; the final assembler stays at -G0."""
    for rel in ("CLAUDE.md", "docs/PLAN.md", "docs/compiler.md"):
        lines = (ROOT / rel).read_text().splitlines()
        maspsx = [l for l in lines if "tools/maspsx/maspsx.py" in l]
        assert len(maspsx) == 1, rel
        assert "--expand-div" in maspsx[0] and "-G<g>" in maspsx[0], rel
        cc1 = [l for l in lines if "gcc-2.7.2-psx/cc1" in l and "-O2" in l]
        assert cc1 and all("-G<g>" in l for l in cc1), rel
        assert_as = [l for l in lines if "mipsel-linux-gnu-as" in l and "-no-pad-sections" in l]
        assert assert_as and all(l.split("-O1")[1].split()[0] == "-G0" for l in assert_as), rel
    assert "-G0" in CONFIG["default"]["as"]["flags"]
