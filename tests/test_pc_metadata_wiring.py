"""Issue #1 metadata wiring: configure_pc --metadata (Darwin and Linux) drives the ninja build without
build/us/main.elf, overlay ELFs/.bin, objdiff.json or splat linker scripts, and the gensyms/closure/ovl_link
rules carry the snapshot path. Synthetic metadata fixtures only (no game data)."""
import io
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import configure  # noqa: E402
import configure_pc  # noqa: E402
import ovl_link  # noqa: E402
import pc_metadata  # noqa: E402
import ps1_metadata  # noqa: E402

META_REL = "config/ps1_metadata.us.json"
FILES = ["src/main/game.c", "src/main/game_80014AC0.c", "src/ovl/st05/text.c",
         "src/pc/runtime/ps1ram.c", "src/pc/game/pc_main.c"]


def make_tree(tmp_path):
    for rel in FILES:
        p = tmp_path / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text("int x;\n")
    return tmp_path


def fake_flags(rel):
    return ["-Iinclude", "-DVERSION_PC", f"-DUNIT_{Path(rel).stem}"]


def unwrap(text):
    return re.sub(r"(?<!\$)((?:\$\$)*)\$\n *", r"\1", text)


def edges(text):
    text = unwrap(text)
    result, cur = {}, None
    for line in text.splitlines():
        m = re.match(r"build (\S+)(?: [^:]*)?: (\w+) ?(.*)$", line)
        if m:
            cur = m[1]
            result[cur] = (m[2], m[3], {})
        elif line.startswith("  ") and cur and " = " in line:
            k, v = line.strip().split(" = ", 1)
            result[cur][2][k] = v
    return result


def rule_block(text, name):
    return text.split(f"rule {name}\n", 1)[1].split("\nrule ", 1)[0]


def metadata_doc():
    """A valid schema-v1 snapshot with empty symbols/overlays, and the compilers.yaml unit source mapping
    needed to resolve PC flags without splat's generated linker scripts."""
    compilers = configure.load_yaml("config/compilers.yaml")
    main_sources = set((compilers["units"]["main"].get("files") or {}))
    main_sources.update(rel for rel in FILES if rel.startswith("src/main/"))
    units = {f"main/{Path(rel).stem}": ("main", rel) for rel in sorted(main_sources)}
    units["st05/text"] = ("ovl-stage", "src/ovl/st05/text.c")
    unit_rows = [{"name": name, "category": cat, "source": rel}
                 for name, (cat, rel) in sorted(units.items())]
    links = sorted({name.split("/", 1)[0] for name in units})
    return {
        "schema": pc_metadata.SCHEMA,
        "schema_version": pc_metadata.VERSION,
        "ps1_version": "us",
        "main": {
            "symbols": [["main_TEXT_START", 0x80010000, 0, "STB_GLOBAL", "STT_NOTYPE", "defined"]],
            "functions": [["func_80010000", 0x80010000, 0x10]],
            "data_symbols": {"D_800C3560": 0x800C3560},
            "data_skipped": {},
            "bss": None,
        },
        "overlays": {
            "st05": {
                "window": 0x80100000, "size": 0x1000, "tag": 0x14,
                "symbols": [], "functions": [], "data_symbols": {}, "data_skipped": {}, "r4_entries": [],
            },
        },
        "aliases": [],
        "units": unit_rows,
        "tiers": {link: {} for link in links},
    }


def write_metadata(tree):
    path = tree / META_REL
    path.parent.mkdir(parents=True, exist_ok=True)
    doc = metadata_doc()
    pc_metadata.validate(doc)
    path.write_text(json.dumps(doc))
    return path


def generate_meta(tmp_path, platform="darwin", metadata=META_REL):
    out = io.StringIO()
    outputs = configure_pc.generate(make_tree(tmp_path), "build/pc", fake_flags, "build/us/main.elf", out,
                                    platform=platform, metadata=metadata)
    return out.getvalue(), outputs


@pytest.mark.parametrize("platform", ["darwin", "linux"])
def test_configure_metadata_uses_snapshot_for_all_ps1_dependencies(tmp_path, platform):
    text, _ = generate_meta(tmp_path, platform=platform)
    flat = unwrap(text)
    e = edges(text)
    assert "build/us/main.elf" not in text and "objdiff.json" not in text
    assert "build/us/ovl/" not in text and "st05.elf" not in text and "st05.bin" not in text
    # ovl_link gets --metadata and no overlay ELF input/variable
    ovrule = rule_block(text, "ovlink")
    assert f"--metadata {META_REL}" in ovrule and "--elf" not in ovrule
    ovl = e["build/pc/ovl/st05.o"]
    assert ovl[0] == "ovlink" and ovl[1].split(" |")[0].split() == ["build/pc/obj/src/ovl/st05/text.o"]
    assert META_REL in ovl[1] and "tools/pc/ovl_link.py" in ovl[1] and "tools/pc/pc_metadata.py" in ovl[1]
    assert ovl[2] == {"id": "st05"}
    # gensyms gets --metadata, no --elf/--overlay-elf/--aliases from the matching tree
    genrule = rule_block(text, "gensyms")
    assert f"--metadata {META_REL}" in genrule and "--elf" not in genrule and "--overlay-elf" not in genrule
    assert "--aliases" not in genrule
    syms_out = "build/pc/syms.s" if platform == "darwin" else "build/pc/syms.ld"
    syms = e[syms_out]
    assert syms[0] == "gensyms" and META_REL in syms[1]
    assert "build/us/main.elf" not in syms[1] and "build/us/ovl/st05.elf" not in syms[1]
    assert "ovl_elfs" not in syms[2]
    if platform == "darwin":
        assert "--format macho --nm nm" in genrule and "build/pc/syms.o" in e
        assert e["build/pc/syms.o"][0] == "asm"
    else:
        assert "--format" not in genrule
    # closure gets --metadata only, and no matching-tree ELF/payload/objdiff implicit inputs
    clrule = rule_block(text, "closure")
    assert f"--metadata {META_REL}" in clrule and "--elf" not in clrule and "--ovl-elf-dir" not in clrule
    cl = e["build/pc/closure/stubs.c"]
    implicit = cl[1].split("| ")[1].split()
    assert META_REL in implicit and "tools/pc/pc_metadata.py" in implicit
    for bad in ("build/us/main.elf", "build/us/ovl/st05.elf", "build/us/ovl/st05.bin", "objdiff.json"):
        assert bad not in implicit
    assert "config/link_aliases.us.txt" not in implicit


def test_link_rule_commands_pass_the_metadata_snapshot(tmp_path):
    text, _ = generate_meta(tmp_path, platform="darwin")
    flat = unwrap(text)
    assert f"{configure_pc.PYTHON} tools/pc/ovl_link.py --id $id --metadata {META_REL} --out $out $in" in flat
    assert f"{configure_pc.PYTHON} tools/pc/gen_syms.py --metadata {META_REL} --format macho --nm nm --out $out $in" in flat
    assert f"{configure_pc.PYTHON} tools/pc/closure.py --build-dir build/pc --metadata {META_REL} --out build/pc/closure" in flat
    ltext, _ = generate_meta(tmp_path / "linux", platform="linux")
    assert f"{configure_pc.PYTHON} tools/pc/gen_syms.py --metadata {META_REL} --out $out $in" in unwrap(ltext)


def test_metadata_flags_of_uses_snapshot_units_without_link_scripts():
    meta = pc_metadata.Ps1Metadata(metadata_doc())
    flags_of = configure_pc.metadata_flags_of(meta)
    game_flags = flags_of("src/main/game.c")
    loader_flags = flags_of("src/main/game_80017618.c")
    assert "-DVERSION_PC" in game_flags and "-DVERSION_US" not in game_flags
    # game.c has main's -G32 (INCLUDE_ASM hack define); the loader file's files: {g: 0} override drops it
    assert "-DMASPSX_INCLUDE_ASM_HACK" in game_flags
    assert "-DMASPSX_INCLUDE_ASM_HACK" not in loader_flags
    with pytest.raises(configure_pc.SetupError, match="not a unit source in the PS1 metadata"):
        flags_of("src/main/not_in_snapshot.c")
    # a compilers.yaml files: override missing from the snapshot source list is a setup error
    doc = metadata_doc()
    doc["units"] = [u for u in doc["units"] if u["source"] != "src/main/game_80017618.c"]
    doc["tiers"] = {link: {} for link in {u["name"].split("/", 1)[0] for u in doc["units"]}}
    bad = configure_pc.metadata_flags_of(pc_metadata.Ps1Metadata(doc))
    with pytest.raises(configure_pc.SetupError, match="not a C source this unit builds"):
        bad("src/main/game.c")


def test_configure_pc_main_metadata_darwin_without_matching_artifacts(tmp_path, monkeypatch, capsys):
    root = make_tree(tmp_path)
    write_metadata(root)
    assert not (root / "build/us/main.elf").exists()
    assert not (root / "objdiff.json").exists()
    monkeypatch.setattr(configure_pc, "ROOT", root)
    assert configure_pc.main(["--platform", "darwin", "--metadata", META_REL]) == 0
    text = (root / "build/pc/build.ninja").read_text()
    assert "clang $cflags" in text
    assert f"--metadata {META_REL}" in text
    for bad in ("build/us/main.elf", "objdiff.json", "build/us/ovl/", "st05.elf", "st05.bin"):
        assert bad not in text
    assert "wrote build/pc/build.ninja" in capsys.readouterr().out
    # without --metadata the missing matching-build main.elf is still a setup error
    assert configure_pc.main(["--platform", "darwin", "--build-dir", "build/pc-default"]) == 2
    assert "run `make` first" in capsys.readouterr().err
    # --elf and --metadata are mutually exclusive, and a missing snapshot is a setup error
    assert configure_pc.main(["--metadata", META_REL, "--elf", "build/us/main.elf"]) == 2
    assert "mutually exclusive" in capsys.readouterr().err
    assert configure_pc.main(["--metadata", "config/missing.json"]) == 2
    assert "not found" in capsys.readouterr().err


def test_ovl_link_own_functions_metadata_matches_overlay_functions():
    doc = metadata_doc()
    doc["overlays"]["st05"].update(functions=[["func_80100010", 0x80100010, 16], ["func_80100020", 0x80100020, 8]])
    meta = pc_metadata.Ps1Metadata(doc)
    assert ovl_link.own_functions_metadata(meta, "st05") == {"func_80100010", "func_80100020"}
    with pytest.raises(ovl_link.SetupError, match="no overlay st07"):
        ovl_link.own_functions_metadata(meta, "st07")


def test_extractor_doc_validates_with_wiring_fixture():
    doc = metadata_doc()
    pc_metadata.validate(doc)
    # the synthetic snapshot renders deterministically through the same extractor renderer
    assert ps1_metadata.render(doc) == ps1_metadata.render(doc)


@pytest.mark.skipif(shutil.which("ninja") is None, reason="needs ninja")
def test_darwin_metadata_ninja_plans_without_matching_artifacts(tmp_path):
    text, _ = generate_meta(tmp_path, platform="darwin")
    write_metadata(tmp_path)
    marker = tmp_path / "bin" / ".sdl3-src.sha256"
    marker.parent.mkdir(parents=True)
    marker.write_text("x\n")
    (tmp_path / "src/pc/runtime/arena_macho.s").write_text("")
    (tmp_path / "tools/pc").mkdir(parents=True)
    for f in ("gen_syms.py", "build_sdl3.py", "build_libchdr.py", "closure.py", "redux_fncov.py", "ovl_link.py",
              "build_rev.py", "macho_arena.py", "pc_metadata.py", "macho.py"):
        (tmp_path / "tools/pc" / f).write_text("")
    (tmp_path / "tools/progress.py").write_text("")
    (tmp_path / "tools/ovl_symbols.py").write_text("")
    bd = tmp_path / "build/pc"
    bd.mkdir(parents=True)
    (bd / "build.ninja").write_text(text.replace("  pool = console\n", ""))
    assert not (tmp_path / "build/us").exists() and not (tmp_path / "objdiff.json").exists()
    r = subprocess.run(["ninja", "-n", "-f", "build/pc/build.ninja", "pc"], cwd=tmp_path,
                       capture_output=True, text=True)
    assert r.returncode == 0, r.stderr + r.stdout
    assert "OVL st05" in r.stdout and "GEN build/pc/syms.s" in r.stdout and "CLOSURE" in r.stdout
    assert "LINK build/pc/pc_game" in r.stdout and "build/us/main.elf" not in r.stdout
