"""tools/rename.py: function / global / file renames through every consumer (a made-up tree in tmp_path, not the repository)."""
import re
import signal
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import rename  # noqa: E402

FILES = {
    "config/symbols.us.main.psyq.txt": "Zz_lib = 0x80068100; // type:func\n",
    "config/symbols.us.main.txt": "// main\nZz_known = 0x80010500; // type:func size:0x10\nZz_data = 0x80090000;\n",
    "config/symbols.us.logo.txt": "func_80010400 = 0x80010400; // type:func\n",
    "config/symbols.us.ovl.st05.txt": "Zz_ovl = 0x80100090; // type:func\n",
    "config/symbols.us.ovl.st06.txt": "",
    "config/splat.us.main.yaml": ("segments:\n  - name: main\n    subsegments:\n"
                                  "      - [0x800, .rodata, game_80010400]   # keep game_80010400 in this comment\n"
                                  "      - [0x2490, c, game_80010400]\n"
                                  "      - [0x2500, c, game_80010800]\n"
                                  "      - { start: 0x1ca0, type: .rodata, name: game_zz, linker_section_order: .data }\n"
                                  "      - [0x2600, c, game_zz]\n"),
    "config/splat.us.ovl.st05.yaml": "segments:\n  - subsegments:\n      - [0x4, .rodata, text]\n      - [0x88c, c, text]\n      - [0x60d4, c, zzstage_801060D4]\n",
    "config/splat.us.logo.yaml": "segments:\n  - subsegments:\n      - [0x800, .rodata, main]\n      - [0xfe8, c, main]\n",
    "config/compilers.yaml": ("units:\n  main:\n    files:\n      src/main/game_80010400.c: {g: 0}\n"
                              "  st06:\n    files:\n      src/ovl/st06/text.c: {g: 0}\n"),
    "config/splat.us.ovl.st06.yaml": "segments:\n  - subsegments:\n      - [0x4, .rodata, text]\n      - [0x88c, c, text]\n",
    "config/shift_acknowledged.us.yaml": ("units:\n  main:\n    src/main/game_80010400.c.o: {abs-sym.bss: 8}\n"
                                          "    src/main/game_80010800.c.o: {abs-sym.bss: 4}\n"
                                          "    src/main/game_zz.c.o: {abs-sym.bss: 2}\n  st05:\n    src/ovl/st05/text.c.o: {abs-sym.bss: 4}\n"
                                          "  st06:\n    src/ovl/st06/text.c.o: {abs-sym.bss: 5}\n"),
    "config/pc_lint_acknowledged.yaml": ("rules:\n  addr:\n    src/main/game_80010400.c: {\"0x80000000\": 1}\n"
                                         "    src/main/game_80010800.c: {\"0x80000000\": 2}\n    src/ovl/st06/text.c: {\"0x80000000\": 3}\n"
                                         "  otmask:\n    src/main/game_80010400.c: {\"0xFFFFFF\": 1}\n    src/main/game_80010800.c: {\"0xFFFFFF\": 4}\n"),
    "config/pc_native_data.yaml": "externs:\n  D_80090004: pointer table defined in src/pc/\n",
    "src/main/game_80010400.c": ('#include "x.h"\nINCLUDE_ASM("asm/us/main/nonmatchings/game_80010400", func_80010404);\n'
                                 "void func_80010400(void) { func_80010800(); D_80090004[0] = 1; }\n"
                                 "/* func_80010400 is called from game_80010800.c */\n"),
    "src/main/game_80010800.c": "void func_80010800(void) { func_80010400(); }\nint v = Zz_data;\n",
    "src/main/game_zz.c": "int zz;\n",
    "src/ovl/st05/text.c": ('INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80100020);\n'
                            "void func_80100010(void) { func_80010400(); }\nvoid func_80100030(void) { func_80100010(); }\n"),
    "src/ovl/st06/text.c": ('INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80100050);\n'
                            'INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text", func_80100070);\n'
                            "void func_80100010(void) { func_80010400(); }\n"),
    "tests/test_ovl.py": ('P6 = "src/ovl/st06/text.c"\nU6 = "st06/text"\nA6 = "asm/us/ovl/st06/nonmatchings/text"\nE6 = "expected/split/st06/asm/text.s"\n'
                          'P5 = "src/ovl/st05/text.c"\nU5 = "st05/text"\n'),
    "docs/layout.md": "st05/text and st06/text are separate files; so are src/ovl/st06/text.c and src/ovl/st05/text.c\nmore on text.c in general\n",
    "src/logo/main.c": "void func_80010400(void) {}\n",
    "include/x.h": "void func_80010400(void);\nextern int D_80090004[];\n",
    "src/pc/functest/func_80010400.c": "/* test of func_80010400 */\nvoid __wrap_func_80010400(void) { __real_func_80010400(); }\n",
    "src/pc/functest/st05_func_80100010.c": "void t(void) { func_80100010(); }\n",
    "src/pc/functest/wraps.c": "void st05__func_80100010(void); void st06__func_80100010(void); void other(void) { func_80100010(); }\n",
    "tools/pc/configure_pc.py": 'DOUBLES = [("src/main/game_80010400.c", "func_80010400", "real"), ("src/main/game_80010800.c", "func_80010800")]\n',
    "tests/test_real.py": 'PATH = "src/main/game_80010400.c"\nUNIT = "main/game_80010400"\n',
    "docs/commands.md": "see `src/main/game_80010400.c` and func_80010400 and game_zz.c\n",
    "docs/naming.md": "| `0x80010500` | `Zz_known` | func | behaviour: x |\nfunc_80010400 stays here\n",
    "docs/naming-log.md": "## m7-x r1\nfunc_80010400 was named here\n",
    "docs/naming/main-80010000.md": "| `main 0x80010400` | `func_80010400` | func | a part row (m7-namesplit1) |\n",
    "docs/naming-log/main-80010000.md": "## m7-y r1\nfunc_80010400 in a log part\n",
    "docs/progress.csv": "func_80010400,1\n",
    "handoffs/H.md": "func_80010400 game_80010400.c\n",
    ".team/t.md": "func_80010400\n",
}


@pytest.fixture
def tree(tmp_path):
    for rel, text in FILES.items():
        p = tmp_path / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text)
    return tmp_path


def go(root, *argv):
    import io
    out = io.StringIO()
    rc = rename.run(root, list(argv), out)
    return rc, out.getvalue()


def read(root, rel):
    return (Path(root) / rel).read_text()


def test_func_refuses_an_include_asm_function(tree):
    rc, out = go(tree, "func", "func_80010404", "Zz_new", "--unit", "main")
    assert rc == 2 and "INCLUDE_ASM" in out
    assert read(tree, "config/symbols.us.main.txt") == FILES["config/symbols.us.main.txt"]


def test_func_main_reaches_every_consumer(tree):
    rc, out = go(tree, "func", "func_80010400", "Zz_first", "--unit", "main")
    assert rc == 0, out
    for rel in ("src/main/game_80010400.c", "src/main/game_80010800.c", "src/ovl/st05/text.c", "src/ovl/st06/text.c", "include/x.h",
                "tools/pc/configure_pc.py", "docs/commands.md"):
        assert "func_80010400" not in read(tree, rel), rel
        assert "Zz_first" in read(tree, rel), rel
    assert "func_80010400" in read(tree, "src/logo/main.c")                  # LOGO has its own symbol space
    assert "func_80010400" in read(tree, "docs/naming.md")                    # rows are written by hand
    assert "func_80010400" in read(tree, "docs/naming-log.md")                # so are the per-task notes
    for rel in ("docs/naming/main-80010000.md", "docs/naming-log/main-80010000.md"):  # and their parts (m7-namesplit1)
        assert "func_80010400" in read(tree, rel), rel
    for rel in ("docs/progress.csv", "handoffs/H.md", ".team/t.md"):          # history
        assert "func_80010400" in read(tree, rel)
    # the test file moves with the function and its derived identifiers follow
    assert not (tree / "src/pc/functest/func_80010400.c").exists()
    t = read(tree, "src/pc/functest/Zz_first.c")
    assert "__wrap_Zz_first" in t and "__real_Zz_first" in t
    # the symbols file: a name with no line gets one at the address in the name
    assert "Zz_first = 0x80010400; // type:func" in read(tree, "config/symbols.us.main.txt")


def test_func_with_a_symbols_line_is_renamed_in_place_and_keeps_its_attributes(tree):
    rc, out = go(tree, "func", "Zz_known", "Zz_renamed", "--unit", "main")
    assert rc == 0, out
    assert "Zz_renamed = 0x80010500; // type:func size:0x10" in read(tree, "config/symbols.us.main.txt")
    assert "Zz_known" not in read(tree, "config/symbols.us.main.txt")


def test_func_local_name_changes_only_its_overlay(tree):
    rc, out = go(tree, "func", "func_80100010", "Stg_zz", "--unit", "st05")
    assert rc == 3, out                                                     # wraps.c mentions the bare name once: review
    assert "Stg_zz" in read(tree, "src/ovl/st05/text.c") and "func_80100010" not in read(tree, "src/ovl/st05/text.c")
    assert "func_80100010" in read(tree, "src/ovl/st06/text.c")             # another overlay's function of that address
    w = read(tree, "src/pc/functest/wraps.c")
    assert "st05__Stg_zz" in w and "st06__func_80100010" in w and "other(void) { func_80100010" in w
    assert (tree / "src/pc/functest/st05_Stg_zz.c").exists()
    assert "Stg_zz = 0x80100010; // type:func" in read(tree, "config/symbols.us.ovl.st05.txt")
    assert "Stg_zz" not in read(tree, "config/symbols.us.ovl.st06.txt")
    assert "wraps.c" in out


def test_func_family_one_name_an_old_name_per_unit(tree):
    rc, out = go(tree, "func", "func_80100010", "Stg_fam", "--unit", "st05:func_80100010", "--unit", "st06:func_80100010")
    assert rc == 3, out
    assert "Stg_fam" in read(tree, "src/ovl/st06/text.c") and "Stg_fam" in read(tree, "src/ovl/st05/text.c")
    assert "Stg_fam = 0x80100010; // type:func" in read(tree, "config/symbols.us.ovl.st06.txt")


def test_func_refuses_a_new_name_that_exists_or_an_occupied_address(tree):
    rc, out = go(tree, "func", "func_80010800", "Zz_known", "--unit", "main")
    assert rc == 2 and "already" in out
    rc, out = go(tree, "func", "func_80010500", "Zz_other", "--unit", "main")      # Zz_known holds this address
    assert rc == 2 and "Zz_known" in out
    rc, out = go(tree, "func", "func_80010800", "func_80010400", "--unit", "main")
    assert rc == 2
    assert read(tree, "src/main/game_80010800.c") == FILES["src/main/game_80010800.c"]


def test_func_dry_run_writes_nothing_and_lists_the_edits(tree):
    before = {rel: read(tree, rel) for rel in FILES}
    rc, out = go(tree, "func", "func_80010800", "Zz_second", "--unit", "main", "--dry-run")
    assert rc == 0 and "dry run" in out and "src/main/game_80010400.c:3" in out and "config/symbols.us.main.txt" in out
    assert {rel: read(tree, rel) for rel in FILES} == before


def test_func_is_rerunnable_after_a_merge(tree):
    assert go(tree, "func", "func_80010800", "Zz_second", "--unit", "main")[0] == 0
    (tree / "src/main/game_zz.c").write_text("void f(void) { func_80010800(); }\n")        # a branch that still uses the old name
    rc, out = go(tree, "func", "func_80010800", "Zz_second", "--unit", "main")
    assert rc == 0, out
    assert "Zz_second" in read(tree, "src/main/game_zz.c") and "func_80010800" not in read(tree, "src/main/game_zz.c")
    assert read(tree, "config/symbols.us.main.txt").count("Zz_second") == 1


def test_data_rename_reaches_config_keys_and_has_no_func_attribute(tree):
    rc, out = go(tree, "data", "D_80090004", "Zz_table", "--unit", "main")
    assert rc == 0, out
    assert "Zz_table = 0x80090004;" in read(tree, "config/symbols.us.main.txt")
    assert "type:func" not in [l for l in read(tree, "config/symbols.us.main.txt").splitlines() if "Zz_table" in l][0]
    assert "Zz_table:" in read(tree, "config/pc_native_data.yaml")
    assert "Zz_table[0]" in read(tree, "src/main/game_80010400.c") and "Zz_table[]" in read(tree, "include/x.h")


def test_file_rename_moves_every_consumer(tree):
    rc, out = go(tree, "file", "game_80010400", "zz_loader", "--unit", "main")
    assert rc == 0, out
    assert (tree / "src/main/zz_loader.c").exists() and not (tree / "src/main/game_80010400.c").exists()
    y = read(tree, "config/splat.us.main.yaml")
    assert "[0x800, .rodata, zz_loader]" in y and "[0x2490, c, zz_loader]" in y
    assert "# keep game_80010400 in this comment" in y                       # comments are history
    assert "[0x2500, c, game_80010800]" in y
    assert 'INCLUDE_ASM("asm/us/main/nonmatchings/zz_loader", func_80010404)' in read(tree, "src/main/zz_loader.c")
    assert "src/main/zz_loader.c: {g: 0}" in read(tree, "config/compilers.yaml")
    assert 'PATH = "src/main/zz_loader.c"' in read(tree, "tests/test_real.py") and '"main/zz_loader"' in read(tree, "tests/test_real.py")
    assert '("src/main/zz_loader.c", "func_80010400"' in read(tree, "tools/pc/configure_pc.py")
    assert "src/main/zz_loader.c" in read(tree, "docs/commands.md") and "game_80010400" not in read(tree, "docs/commands.md")
    assert "game_80010400.c" in read(tree, "handoffs/H.md")
    assert "game_80010400" not in read(tree, "src/main/game_80010800.c")


def test_file_rename_keeps_the_acknowledgement_blocks_sorted(tree):
    rc, out = go(tree, "file", "game_80010400", "zz_loader", "--unit", "main")
    assert rc == 0, out
    shift = read(tree, "config/shift_acknowledged.us.yaml").splitlines()
    keys = [l.split(":")[0].strip() for l in shift if l.startswith("    src/main/")]
    assert keys == sorted(keys) and "src/main/zz_loader.c.o" in keys
    assert "src/ovl/st05/text.c.o" in read(tree, "config/shift_acknowledged.us.yaml")
    lint = read(tree, "config/pc_lint_acknowledged.yaml")
    assert "game_80010400" not in lint                                           # both rules (addr and otmask) moved the key
    for rule in re.split(r"\n(?=  \S)", lint)[1:]:
        keys = [l.split(":")[0].strip() for l in rule.splitlines()[1:] if l.startswith("    src/main/")]
        assert keys == sorted(keys), rule
        assert rule.strip().startswith(("addr:", "otmask:")) and "src/main/zz_loader.c" in keys


def test_file_rename_of_a_plain_word_stem_touches_only_path_forms(tree):
    rc, out = go(tree, "file", "main", "logo_main", "--unit", "logo")
    assert rc == 0, out
    assert (tree / "src/logo/logo_main.c").exists()
    y = read(tree, "config/splat.us.logo.yaml")
    assert ".rodata, logo_main]" in y and "c, logo_main]" in y
    assert "[0x2490, c, game_80010400]" in read(tree, "config/splat.us.main.yaml")


def test_file_rename_dict_row_and_overlay_unit(tree):
    rc, out = go(tree, "file", "game_zz", "zz_other", "--unit", "main")
    assert rc == 0, out
    y = read(tree, "config/splat.us.main.yaml")
    assert "name: zz_other, linker_section_order: .data }" in y and "[0x2600, c, zz_other]" in y
    rc, out = go(tree, "file", "zzstage_801060D4", "stage_tail", "--unit", "st05")
    assert rc == 2 and "does not exist" in out                                 # no such C file in the fixture
    rc, out = go(tree, "file", "text", "stage_core", "--unit", "st05")
    assert rc == 3, out                                                        # docs/layout.md mentions a bare `text.c`: for review
    assert "[0x88c, c, stage_core]" in read(tree, "config/splat.us.ovl.st05.yaml")
    assert "[0x60d4, c, zzstage_801060D4]" in read(tree, "config/splat.us.ovl.st05.yaml")
    assert 'nonmatchings/stage_core", func_80100020' in read(tree, "src/ovl/st05/stage_core.c")
    assert "src/ovl/st05/stage_core.c.o" in read(tree, "config/shift_acknowledged.us.yaml")


def test_file_refuses_existing_target_and_missing_row(tree):
    assert go(tree, "file", "game_80010400", "game_80010800", "--unit", "main")[0] == 2
    (tree / "src/main/game_nope.c").write_text("")
    rc, out = go(tree, "file", "game_nope", "zz", "--unit", "main")
    assert rc == 2 and "no segment row" in out


def test_batch_runs_each_line(tree):
    f = tree / "b.txt"
    f.write_text("# renames\nfunc func_80010800 Zz_second --unit main\n\ndata D_80090004 Zz_table --unit main  # trailing\n")
    assert rename.run(tree, ["batch", str(f)], __import__("io").StringIO()) == 0
    assert "Zz_second" in read(tree, "src/main/game_80010400.c") and "Zz_table" in read(tree, "include/x.h")


def test_unknown_unit_and_bad_identifier(tree):
    assert go(tree, "func", "func_80010800", "Zz_x", "--unit", "nope")[0] == 2
    assert go(tree, "func", "func_80010800", "1bad", "--unit", "main")[0] == 2


def test_git_mv_is_used_in_a_repository(tree):
    subprocess.run(["git", "init", "-q"], cwd=tree, check=True)
    subprocess.run(["git", "-c", "user.email=a@b", "-c", "user.name=t", "add", "-A"], cwd=tree, check=True)
    subprocess.run(["git", "-c", "user.email=a@b", "-c", "user.name=t", "commit", "-qm", "x"], cwd=tree, check=True)
    rc, out = go(tree, "file", "game_80010400", "zz_loader", "--unit", "main")
    assert rc == 0, out
    st = subprocess.run(["git", "status", "--porcelain"], cwd=tree, capture_output=True, text=True).stdout
    assert "src/main/game_80010400.c -> src/main/zz_loader.c" in st and st.count("R") >= 1
    # history files stay as committed
    assert "game_80010400.c" in read(tree, "handoffs/H.md")


def real_main_stem(root):
    """A main C file that exists now, taken from the splat rows (so no live name is written in this file): the smoke test must stay valid
    after the real rename of any file."""
    rows = re.findall(r"\[\s*0x[0-9a-fA-F]+,\s*c,\s*(\w+)\s*\]", (Path(root) / "config/splat.us.main.yaml").read_text())
    return next(r for r in rows if (Path(root) / f"src/main/{r}.c").is_file() and not rename.GENERIC_STEM.match(r))


def test_the_real_tree_dry_run_works():
    """A smoke run on the repository itself: a rename that only lists edits."""
    stem = real_main_stem(ROOT)
    rc, out = go(ROOT, "file", stem, "zz_pool", "--unit", "main", "--dry-run")
    assert rc == 0, out
    assert f"git mv src/main/{stem}.c src/main/zz_pool.c" in out and "config/splat.us.main.yaml" in out, out


def test_a_program_that_crashes_in_a_test_leaves_no_core_file(tmp_path):
    """A core dump in the checkout made the real-tree dry run above refuse (tests/conftest.py sets the limit the children inherit)."""
    r = subprocess.run([sys.executable, "-c", "import os, resource; print(resource.getrlimit(resource.RLIMIT_CORE)[0], flush=True); os.abort()"],
                       cwd=tmp_path, capture_output=True, text=True)
    assert r.returncode == -signal.SIGABRT and r.stdout == "0\n", (r.returncode, r.stdout, r.stderr)
    assert list(tmp_path.iterdir()) == []


def test_a_line_marked_rename_keep_is_neither_rewritten_nor_a_leftover(tree):
    """A doc row that records the old name (docs/naming.md's file table) carries `rename:keep`: a later rename skips it."""
    doc = tree / "docs/naming.md"
    doc.write_text(doc.read_text() + "| `src/main/game_80010400.c` | old row | <!-- rename:keep -->\nlive mention game_80010400\n")
    rc, out = go(tree, "file", "game_80010400", "zz_loader", "--unit", "main")
    assert rc == 0, out
    text = doc.read_text()
    assert "| `src/main/game_80010400.c` | old row | <!-- rename:keep -->" in text and "live mention zz_loader" in text


# ---- review fixes (m7-names1 r2) -------------------------------------------------------------------------------------------------

def test_file_rename_in_one_overlay_leaves_the_other_overlay_alone(tree):
    """Two overlays both have `text.c`: renaming st05's rewrites nothing that belongs to st06 (C, splat, acknowledgements, harness, docs)."""
    before = {rel: read(tree, rel) for rel in FILES}
    rc, out = go(tree, "file", "text", "stage_core", "--unit", "st05")
    assert rc == 3, out                                                        # the bare `text.c` of docs/layout.md is for review
    assert "docs/layout.md" in out
    for rel in ("src/ovl/st06/text.c", "config/splat.us.ovl.st06.yaml", "config/compilers.yaml", "config/symbols.us.ovl.st06.txt"):
        assert read(tree, rel) == before[rel], rel
    shift = read(tree, "config/shift_acknowledged.us.yaml")
    assert "src/ovl/st06/text.c.o: {abs-sym.bss: 5}" in shift and "src/ovl/st05/stage_core.c.o" in shift and "src/ovl/st05/text.c.o" not in shift
    assert 'src/ovl/st06/text.c: {"0x80000000": 3}' in read(tree, "config/pc_lint_acknowledged.yaml")
    t = read(tree, "tests/test_ovl.py")
    assert 'P6 = "src/ovl/st06/text.c"' in t and 'U6 = "st06/text"' in t and 'A6 = "asm/us/ovl/st06/nonmatchings/text"' in t and 'E6 = "expected/split/st06/asm/text.s"' in t
    assert 'P5 = "src/ovl/st05/stage_core.c"' in t and 'U5 = "st05/stage_core"' in t
    assert read(tree, "docs/layout.md").startswith("st05/stage_core and st06/text are separate files; so are src/ovl/st06/text.c and src/ovl/st05/stage_core.c\n")
    assert read(tree, "src/ovl/st05/stage_core.c").count("nonmatchings/stage_core") == 1


def test_a_stem_only_one_unit_has_is_rewritten_bare_everywhere(tree):
    (tree / "docs/x.md").write_text("see game_80010400 and game_80010400.c and the unit main/game_80010400\n")
    rc, out = go(tree, "file", "game_80010400", "zz_loader", "--unit", "main")
    assert rc == 0, out
    assert read(tree, "docs/x.md") == "see zz_loader and zz_loader.c and the unit main/zz_loader\n"


def test_no_docs_leaves_the_documents_to_renamedocs(tree):
    """m7-renametool20a: a rename set changes sources and consumers; tools/renamedocs.py rewrites docs/ once afterwards."""
    before = {p: p.read_bytes() for p in (tree / "docs").rglob("*") if p.is_file()}
    rc, out = go(tree, "file", "game_80010400", "zz_loader", "--unit", "main", "--no-docs")
    assert rc == 0, out
    assert {p: p.read_bytes() for p in before} == before and b"game_80010400" in before[tree / "docs/commands.md"]
    assert "src/main/zz_loader.c: {g: 0}" in read(tree, "config/compilers.yaml")


def test_a_rewrite_that_would_leave_a_consumer_refuses_before_writing(tree, monkeypatch):
    """The pending result is searched before anything is written (here a rewrite that misses a file stands for any bug of it)."""
    orig = rename.StemRules.rewrite
    monkeypatch.setattr(rename.StemRules, "rewrite", lambda self, rel, line: line if rel == "tests/test_real.py" else orig(self, rel, line))
    before = {rel: read(tree, rel) for rel in FILES}
    rc, out = go(tree, "file", "game_80010400", "zz_loader", "--unit", "main")
    assert rc == 1 and "tests/test_real.py:1" in out and "nothing written" in out
    assert {rel: read(tree, rel) for rel in FILES} == before and (tree / "src/main/game_80010400.c").exists() and not (tree / "src/main/zz_loader.c").exists()


MARKED_C = "void func_80010800(void) {} /* rename:keep */\n"


def test_rename_keep_means_nothing_outside_a_docs_table_row(tree):
    (tree / "src/main/marked.c").write_text(MARKED_C)
    (tree / "config/wrapper_sigs.yaml").write_text("  func_80010800: {ret: void}  # rename:keep\n")
    (tree / "docs/rows.md").write_text("| `func_80010800` | old row | <!-- rename:keep -->\nprose func_80010800 rename:keep\n"
                                       "| `func_80010800` | a live row |\n")
    unit = rename.Unit("main")
    assert any(x.startswith("src/main/marked.c") for x in rename.leftovers_symbol(rename.Tree(tree), "func_80010800", unit))   # never a false clean
    rc, out = go(tree, "func", "func_80010800", "Zz_second", "--unit", "main")
    assert rc == 0, out
    assert read(tree, "src/main/marked.c") == "void Zz_second(void) {} /* rename:keep */\n"
    assert read(tree, "config/wrapper_sigs.yaml") == "  Zz_second: {ret: void}  # rename:keep\n"
    assert read(tree, "docs/rows.md") == ("| `func_80010800` | old row | <!-- rename:keep -->\nprose Zz_second rename:keep\n"
                                          "| `Zz_second` | a live row |\n")
    assert rename.leftovers_symbol(rename.Tree(tree), "func_80010800", unit) == []                # the kept row is no leftover


def test_rename_keep_is_the_same_rule_for_a_file_rename(tree):
    (tree / "src/main/marked.c").write_text('const char *p = "src/main/game_80010400.c"; /* rename:keep */\n')
    (tree / "docs/rows.md").write_text("| `src/main/game_80010400.c` | old | <!-- rename:keep -->\n- src/main/game_80010400.c rename:keep\n")
    rc, out = go(tree, "file", "game_80010400", "zz_loader", "--unit", "main")
    assert rc == 0, out
    assert read(tree, "src/main/marked.c") == 'const char *p = "src/main/zz_loader.c"; /* rename:keep */\n'
    assert read(tree, "docs/rows.md") == "| `src/main/game_80010400.c` | old | <!-- rename:keep -->\n- src/main/zz_loader.c rename:keep\n"


def _git(tree, *args):
    subprocess.run(["git", "-c", "user.email=a@b", "-c", "user.name=t", *args], cwd=tree, check=True, capture_output=True)


def test_untracked_files_psyq_headers_and_scripts_are_consumers_too(tree):
    (tree / "include/psyq").mkdir(parents=True)
    (tree / "include/psyq/zz.h").write_text("void func_80010800(void);\n")
    (tree / ".githooks").mkdir()
    (tree / ".githooks/pre-commit").write_text("#!/bin/sh\n# func_80010800 is checked here\n")
    _git(tree, "init", "-q")
    _git(tree, "add", "-A")
    _git(tree, "commit", "-qm", "x")
    (tree / "src/main/newcaller.c").write_text("void f(void) { func_80010800(); }\n")           # untracked, not ignored
    (tree / ".gitignore").write_text("junk/\n")
    (tree / "junk").mkdir()
    (tree / "junk/skip.c").write_text("func_80010800\n")
    rc, out = go(tree, "func", "func_80010800", "Zz_second", "--unit", "main")
    assert rc == 0, out
    assert read(tree, "src/main/newcaller.c") == "void f(void) { Zz_second(); }\n"
    assert read(tree, "include/psyq/zz.h") == "void Zz_second(void);\n"
    assert "Zz_second" in read(tree, ".githooks/pre-commit")
    assert "func_80010800" in read(tree, "junk/skip.c")                                       # ignored: not ours


def test_a_file_that_cannot_be_read_as_text_makes_the_rename_refuse(tree):
    (tree / "src/main/latin.c").write_bytes(b"/* \xe9 */ void f(void) { func_80010800(); }\n")
    (tree / "assets.bin").write_bytes(b"\0\1\2 func_80010800")                                  # binary: not text, not refused
    rc, out = go(tree, "func", "func_80010800", "Zz_second", "--unit", "main")
    assert rc == 2 and "src/main/latin.c (not UTF-8 text)" in out
    assert read(tree, "src/main/game_80010400.c") == FILES["src/main/game_80010400.c"]
    (tree / "src/main/latin.c").unlink()
    assert go(tree, "func", "func_80010800", "Zz_second", "--unit", "main")[0] == 0


def test_a_main_rename_does_not_cross_into_logo(tree):
    """LOGO is its own link unit: the same explicit name in its symbols file, and its docs/config, stay as they are."""
    (tree / "config/symbols.us.logo.txt").write_text("func_80010400 = 0x80010400; // type:func\n")
    (tree / "docs/logo.md").write_text("LOGO's func_80010400 is its own\n")
    rc, out = go(tree, "func", "func_80010400", "Zz_first", "--unit", "main")
    assert rc == 0, out
    assert read(tree, "config/symbols.us.logo.txt") == "func_80010400 = 0x80010400; // type:func\n"
    assert read(tree, "docs/logo.md") == "LOGO's func_80010400 is its own\n" and "func_80010400" in read(tree, "src/logo/main.c")
    assert "Zz_first = 0x80010400" in read(tree, "config/symbols.us.main.txt")
    # and the LOGO unit's own rename reaches only LOGO
    rc, out = go(tree, "func", "func_80010400", "Logo_first", "--unit", "logo")
    assert rc == 3 and "docs/logo.md" in out, out                                               # the doc line is for review, not rewritten
    assert "Logo_first" in read(tree, "src/logo/main.c") and "Logo_first = 0x80010400" in read(tree, "config/symbols.us.logo.txt")


def test_a_proposed_name_in_a_comment_does_not_block_the_rename(tree):
    (tree / "src/main/game_80010800.c").write_text("/* Proposed name `Zz_prop`; rename when it matches (\"Zz_prop\") */\nvoid func_80010800(void) { func_80010400(); }\n")
    rc, out = go(tree, "func", "func_80010800", "Zz_prop", "--unit", "main")
    assert rc == 0, out
    assert "void Zz_prop(void)" in read(tree, "src/main/game_80010800.c")


def test_a_declaration_or_definition_of_the_new_name_still_blocks_it(tree):
    (tree / "include/x.h").write_text(read(tree, "include/x.h") + "void Zz_decl(void);\n")
    (tree / "src/main/game_zz.c").write_text("/* comment */\nint Zz_def(void) { return 0; }\n")
    for new in ("Zz_decl", "Zz_def"):
        rc, out = go(tree, "func", "func_80010800", new, "--unit", "main")
        assert rc == 2 and "already used" in out, (new, out)
    assert read(tree, "src/main/game_80010800.c") == FILES["src/main/game_80010800.c"]


def test_file_rename_moves_the_keys_of_every_lint_rule_and_checks_the_count(tree):
    rc, out = go(tree, "file", "game_80010400", "zz_loader", "--unit", "main")
    assert rc == 0, out
    lint = read(tree, "config/pc_lint_acknowledged.yaml")
    assert lint.count("src/main/zz_loader.c:") == 2 and "game_80010400" not in lint
    # a key line the shape of which the tool does not know is refused rather than half moved
    (tree / "config/pc_lint_acknowledged.yaml").write_text("rules:\n  addr:\n    src/main/game_80010800.c: {}\n")
    unit = rename.Unit("main")
    text, changed = rename.ack_rename("rules:\n  addr:\n    src/main/zz.c: {}\n  otmask:\n    src/main/zz.c: {}\n", unit, "src/main/zz.c", "src/main/yy.c", False)
    assert text.count("src/main/yy.c") == 2 and len(changed) == 2


def test_a_file_rename_removes_the_old_names_generated_outputs_only_when_git_ignores_them(tree):
    (tree / ".gitignore").write_text("build/\nexpected/\nasm/\n")
    for rel in ("build/us/main/src/main/game_80010400.c.o", "build/us/main/src/main/game_80010400.asmproc.d", "build/pc/obj/src/main/game_80010400.o",
                "build/pc/functest/game_80010400.dbl.o", "expected/split/main/asm/game_80010400.s", "expected/us/main/src/main/game_80010400.c.o",
                "asm/us/main/nonmatchings/game_80010400/func_80010404.s"):
        (tree / rel).parent.mkdir(parents=True, exist_ok=True)
        (tree / rel).write_text("x")
    keep = ("build/us/main/src/main/game_80010800.c.o", "build/us/ovl/st05/src/ovl/st05/game_80010400.c.o", "asm/us/ovl/st05/nonmatchings/game_80010400/f.s")
    for rel in keep:
        (tree / rel).parent.mkdir(parents=True, exist_ok=True)
        (tree / rel).write_text("x")
    _git(tree, "init", "-q")
    _git(tree, "add", "-A")
    _git(tree, "commit", "-qm", "x")
    rc, out = go(tree, "file", "game_80010400", "zz_loader", "--unit", "main", "--dry-run")
    assert rc == 0 and out.count("stale output") == 7 and (tree / "build/us/main/src/main/game_80010400.c.o").exists()
    rc, out = go(tree, "file", "game_80010400", "zz_loader", "--unit", "main")
    assert rc == 0 and "removed 7 stale" in out, out
    assert not (tree / "build/us/main/src/main/game_80010400.c.o").exists() and not (tree / "asm/us/main/nonmatchings/game_80010400").exists()
    assert not (tree / "expected/split/main/asm/game_80010400.s").exists() and not (tree / "build/pc/functest/game_80010400.dbl.o").exists()
    assert all((tree / rel).exists() for rel in keep)


def test_stale_outputs_that_git_does_not_ignore_are_left(tree):
    _git(tree, "init", "-q")
    (tree / "expected/split/main/asm").mkdir(parents=True)
    (tree / "expected/split/main/asm/game_80010400.s").write_text("x")          # no .gitignore: it is not a generated file as far as git knows
    rc, out = go(tree, "file", "game_80010400", "zz_loader", "--unit", "main")
    assert rc == 0 and (tree / "expected/split/main/asm/game_80010400.s").exists()


# ---- review fixes (m7-names1 r3) -------------------------------------------------------------------------------------------------

def test_a_c_file_rename_leaves_a_same_stem_header_script_and_their_references_alone(tree):
    """Only the C file moves: its same-stem header, the `#include` of it and a path-qualified mention of it are other files."""
    (tree / "src/main/game_80010400.h").write_text("void func_80010400(void);\n")
    (tree / "src/main/game_80010400.c.inc").write_text("int inc;\n")
    (tree / "src/main/game_80010400.c").write_text(read(tree, "src/main/game_80010400.c")
                                                   + '#include "game_80010400.h"\n#include "game_80010400.c.inc"\n')
    (tree / "docs/hdr.md").write_text("the header src/main/game_80010400.h and main/game_80010400.h and game_80010400.h and tools/game_80010400.py\n"
                                      "the source src/main/game_80010400.c and its object game_80010400.c.o\n"
                                      "the include src/main/game_80010400.c.inc and game_80010400.c.inc; the pieces game_80010400.rodata.s, "
                                      "game_80010400.c.d and game_80010400.asmproc.d.\n")
    rc, out = go(tree, "file", "game_80010400", "zz_loader", "--unit", "main")
    assert rc == 0, out
    assert (tree / "src/main/game_80010400.h").exists() and not (tree / "src/main/zz_loader.h").exists()
    assert '#include "game_80010400.h"' in read(tree, "src/main/zz_loader.c")
    # an independent multi-extension file is not the moved file's: it stays, and so does the include of it
    assert (tree / "src/main/game_80010400.c.inc").exists() and not (tree / "src/main/zz_loader.c.inc").exists()
    assert '#include "game_80010400.c.inc"' in read(tree, "src/main/zz_loader.c")
    assert read(tree, "docs/hdr.md") == ("the header src/main/game_80010400.h and main/game_80010400.h and game_80010400.h and tools/game_80010400.py\n"
                                         "the source src/main/zz_loader.c and its object zz_loader.c.o\n"
                                         "the include src/main/game_80010400.c.inc and game_80010400.c.inc; the pieces zz_loader.rodata.s, "
                                         "zz_loader.c.d and zz_loader.asmproc.d.\n")


def test_a_nul_bearing_source_header_or_script_makes_the_run_refuse(tree):
    """GCC ignores a NUL: a declaration after it is live. Refuse before writing; only established binary artifacts are skipped silently."""
    before = {rel: read(tree, rel) for rel in FILES}
    for rel in ("include/nul.h", "src/main/nul.c", "tools/nul.sh", "tools/nulscript"):
        (tree / rel).write_bytes(b"\0void func_80010800(void);\n")
        rc, out = go(tree, "func", "func_80010800", "Zz_second", "--unit", "main")
        assert rc == 2 and f"{rel} (contains NUL bytes)" in out, (rel, out)
        assert {r: read(tree, r) for r in FILES} == before, rel
        (tree / rel).unlink()
    (tree / "assets.bin").write_bytes(b"\0\1\2 func_80010800")                                 # an established binary artifact: not a consumer
    (tree / "assets.TIM").write_bytes(b"\0\1\2 func_80010800")
    assert go(tree, "func", "func_80010800", "Zz_second", "--unit", "main")[0] == 0


def test_a_real_file_rename_leaves_the_smoke_test_valid(tmp_path):
    """Apply a rename of the real main C file the smoke test picks, in a copy of the tracked tree: the test file is untouched (it names no
    live file) and the smoke test, run again on the copy, picks an existing file and passes."""
    tracked = subprocess.run(["git", "-C", str(ROOT), "ls-files", "-z"], capture_output=True, check=True).stdout.decode().split("\0")
    for rel in filter(None, tracked):
        src = ROOT / rel
        if src.is_file() and not rel.startswith(rename.SUBMODULES):
            (tmp_path / rel).parent.mkdir(parents=True, exist_ok=True)
            (tmp_path / rel).write_bytes(src.read_bytes())
    stem = real_main_stem(tmp_path)
    before = (tmp_path / "tests/test_rename.py").read_text()
    rc, out = go(tmp_path, "file", stem, "zz_pool", "--unit", "main")
    assert rc in (0, 3), out
    assert (tmp_path / "src/main/zz_pool.c").is_file() and (tmp_path / "tests/test_rename.py").read_text() == before
    again = real_main_stem(tmp_path)
    assert again != stem
    rc, out = go(tmp_path, "file", again, "zz_pool2", "--unit", "main", "--dry-run")
    assert rc == 0 and f"git mv src/main/{again}.c src/main/zz_pool2.c" in out


def test_this_file_names_no_live_main_source_file():
    """The fixtures above are invented: a real source stem written here would be a live consumer the tool exempts (`OWN`)."""
    live = {p.stem for p in (ROOT / "src").rglob("*.c") if not rename.GENERIC_STEM.match(p.stem)}
    text = Path(__file__).read_text()
    assert not {s for s in live if re.search(r"(?<![A-Za-z0-9_])" + re.escape(s) + r"(?![A-Za-z0-9_])", text)}


def test_a_main_rename_leaves_explicit_logo_references_in_shared_files(tree):
    """`logo:func_X` in a test list and a mixed main/LOGO docs line: the main function is renamed, LOGO's of the same name is not."""
    (tree / "tests/test_list.py").write_text('FUNCTIONS = ["main:func_80010400", "logo:func_80010400"]\nOTHER = "func_80010400"\n')
    (tree / "docs/mixed.md").write_text("main's func_80010400 and logo func_80010400; logo:func_80010400 / main:func_80010400\n"
                                        "LOGO's func_80010400 stays, st05's func_80010400 too\n")
    rc, out = go(tree, "func", "func_80010400", "Zz_first", "--unit", "main")
    assert rc == 3 and "docs/mixed.md" in out.split("review:")[1], out               # the prose forms (`LOGO's`, `st05's`, `logo `) are for review
    assert read(tree, "tests/test_list.py") == 'FUNCTIONS = ["main:Zz_first", "logo:func_80010400"]\nOTHER = "Zz_first"\n'
    assert read(tree, "docs/mixed.md") == ("main's Zz_first and logo func_80010400; logo:func_80010400 / main:Zz_first\n"
                                           "LOGO's func_80010400 stays, st05's func_80010400 too\n")
    # validation uses the same ownership: the mentions that stay are no leftovers of the main name (the prose ones are in the review list)
    assert rename.leftovers_symbol(rename.Tree(tree), "func_80010400", rename.Unit("main")) == []


def test_a_c_label_or_typedef_named_like_a_unit_does_not_exempt_the_main_identifier_after_it(tree):
    """`st05:` before a call is a C label and `st05` a return type: in C, headers and asm every mention of a main name is main's."""
    (tree / "src/main/game_80010800.c").write_text(read(tree, "src/main/game_80010800.c")
                                                   + "void caller(void) { st05:func_80010800(); }\nst05 func_80010800(void);\n")
    (tree / "include/lbl.h").write_text("typedef int st05;\nst05 func_80010800(void);\n")
    (tree / "asm_hook.s").write_text("st05: jal func_80010800\n")
    rc, out = go(tree, "func", "func_80010800", "Zz_second", "--unit", "main")
    assert rc == 0, out
    for rel in ("src/main/game_80010800.c", "include/lbl.h", "asm_hook.s"):
        assert "func_80010800" not in read(tree, rel), rel
    assert "st05:Zz_second();" in read(tree, "src/main/game_80010800.c") and "st05 Zz_second(void);" in read(tree, "include/lbl.h")


def test_a_prose_form_of_a_foreign_unit_in_a_doc_is_listed_for_review_not_passed_silently(tree):
    """`st05's func_X` may mean the overlay's function or main's helper that the overlay calls: the tool cannot tell, so it asks."""
    (tree / "docs/prose.md").write_text("st05's func_80010800 is the main helper this overlay calls.\nlogo func_80010800; st05_func_80010800; logo:func_80010800 / logo__func_80010800\n")
    rc, out = go(tree, "func", "func_80010800", "Zz_second", "--unit", "main", "--dry-run")           # a dry run lists it too
    assert "docs/prose.md" in out.split("review (")[1], out
    rc, out = go(tree, "func", "func_80010800", "Zz_second", "--unit", "main")
    assert rc == 3 and "docs/prose.md" in out.split("review:")[1], out
    # nothing in the prose line is rewritten: the qualified forms are LOGO's, the prose forms wait for a human
    assert read(tree, "docs/prose.md") == ("st05's func_80010800 is the main helper this overlay calls.\n"
                                           "logo func_80010800; st05_func_80010800; logo:func_80010800 / logo__func_80010800\n")
    assert "Zz_second" in read(tree, "src/main/game_80010800.c")


# ---- rename.py clean (m7-names2): the outputs of a file renamed in another tree and brought in by a merge ---------------------------

def test_clean_removes_the_ignored_outputs_of_stems_no_source_or_segment_names(tree):
    (tree / ".gitignore").write_text("build/\nexpected/\nasm/\n")
    gone = ("build/us/main/src/main/game_80010999.c.o", "expected/split/main/asm/game_80010999.s", "expected/us/main/src/main/game_80010999.c.o",
            "asm/us/main/nonmatchings/game_80010999/func_80010999.s", "build/pc/obj/src/main/game_80010999.o")
    keep = ("build/us/main/src/main/game_80010400.c.o",                        # its source exists
            "build/us/main/src/main/zz_cut.c.o",                              # a splat segment names it, though no source is there yet
            "build/us/ovl/st05/src/ovl/st05/game_80010999.c.o",               # another unit
            "build/pc/sdl3/CMakeFiles/x.dir/src/main/game_80010999.c.o")      # a third-party build tree
    for rel in gone + keep:
        (tree / rel).parent.mkdir(parents=True, exist_ok=True)
        (tree / rel).write_text("x")
    (tree / "config/splat.us.main.yaml").write_text(read(tree, "config/splat.us.main.yaml") + "# game_80010999 was the old name\n      - [0x9000, c, zz_cut]\n")
    _git(tree, "init", "-q")
    _git(tree, "add", "-A")
    _git(tree, "commit", "-qm", "x")
    rc, out = go(tree, "clean", "--unit", "main", "--dry-run")
    assert rc == 0 and out.count("would remove") == len(gone) and all((tree / rel).exists() for rel in gone), out
    rc, out = go(tree, "clean", "--unit", "main")
    assert rc == 0 and f"{len(gone)} stale" in out, out
    assert not any((tree / rel).exists() for rel in gone) and not (tree / "asm/us/main/nonmatchings/game_80010999").exists()
    assert all((tree / rel).exists() for rel in keep)


def test_clean_leaves_outputs_git_does_not_ignore(tree):
    _git(tree, "init", "-q")
    (tree / "expected/split/main/asm").mkdir(parents=True)
    (tree / "expected/split/main/asm/game_80010999.s").write_text("x")
    rc, out = go(tree, "clean", "--unit", "main")
    assert rc == 0 and "0 stale" in out and (tree / "expected/split/main/asm/game_80010999.s").exists()


def test_a_unit_keyed_quoted_name_in_a_script_moves_with_a_local_rename(tree):
    """The Redux probes' hook table `"logo": (EXE, ELF, "func_X")` names the unit's own symbol: a LOGO rename rewrites that line (and no other
    quoted mention of the name) and leaves another unit's line of the same spelling alone."""
    (tree / "tools/pc").mkdir(parents=True, exist_ok=True)
    (tree / "tools/pc/probe.py").write_text('EXES = {"main": (A, B, "func_80010400"),\n'
                                            '        "logo": (C, D, "func_80010400"),\n'
                                            '        "st05": (E, F, "func_80010400")}\n')
    rc, out = go(tree, "func", "func_80010400", "Logo_first", "--unit", "logo")
    assert rc in (0, 3), out
    text = read(tree, "tools/pc/probe.py")
    assert '"logo": (C, D, "Logo_first")' in text, text
    assert '"main": (A, B, "func_80010400")' in text and '"st05": (E, F, "func_80010400")' in text, text


def test_a_new_name_that_is_only_the_start_of_another_identifier_does_not_block_the_rename(tree):
    """`Logo_scene` for D_80059C50 while `Logo_scene_step` exists: an underscore continues an identifier, so the new name is free."""
    (tree / "src/logo/main.c").write_text("extern unsigned char Zz_scene_step;\nvoid func_80010400(void) { Zz_scene_step = 1; }\n")
    rc, out = go(tree, "func", "func_80010400", "Zz_scene", "--unit", "logo")
    assert rc in (0, 3), out
    assert "void Zz_scene(void)" in read(tree, "src/logo/main.c") and "Zz_scene_step = 1" in read(tree, "src/logo/main.c")


def test_a_unit_keyed_name_is_rewritten_only_in_the_value_of_the_unit_key(tree):
    """Several unit entries on one line, an id that is a value (not a key) and a nested dict: only the renamed unit's own value moves; what cannot be
    attributed stays and the file is listed for review (exit 3)."""
    (tree / "tools/pc").mkdir(parents=True, exist_ok=True)
    one = 'EXES = {"main": (A, B, "func_80010400"), "logo": (C, D, "func_80010400"), "st05": (E, F, "func_80010400")}\n'
    hook = 'HOOKS = {"main": ("logo", "func_80010400")}\n'
    pairs = 'PAIRS = [("logo", "func_80010400")]\n'
    nested = 'N = {"logo": {"st05": "func_80010400"}, "st06": ("logo", "func_80010400")}\n'
    (tree / "tools/pc/probe.py").write_text(one + hook + pairs + nested)
    rc, out = go(tree, "func", "func_80010400", "Logo_first", "--unit", "logo")
    assert rc == 3 and "tools/pc/probe.py" in out, out
    text = read(tree, "tools/pc/probe.py")
    assert text == (one.replace('"logo": (C, D, "func_80010400")', '"logo": (C, D, "Logo_first")') + hook + pairs + nested), text


@pytest.mark.parametrize("q", ['"', "'"])
def test_an_escaped_quote_does_not_end_a_string_early_in_a_unit_keyed_table(tree, q):
    """`("a\\"b", "func_X")` holds one string with an escaped quote: main's entry after it is not LOGO's value (r3 review 1)."""
    (tree / "tools/pc").mkdir(parents=True, exist_ok=True)
    esc = q + "a\\" + q + "b" + q
    src = f'EXES = {{{q}logo{q}: ({esc}, {q}func_80010400{q}), {q}main{q}: ({q}func_80010400{q},)}}\n'
    (tree / "tools/pc/probe.py").write_text(src)
    rc, out = go(tree, "func", "func_80010400", "Logo_first", "--unit", "logo")
    assert rc == 3 and "tools/pc/probe.py" in out, out
    assert read(tree, "tools/pc/probe.py") == src.replace(f"{q}func_80010400{q}", f"{q}Logo_first{q}", 1), read(tree, "tools/pc/probe.py")
    # the same text with the escaped quote in the key's own table the other way round: main's entry first, LOGO's after it
    src = f'EXES = {{{q}main{q}: ({esc}, {q}func_80010400{q}), {q}logo{q}: ({q}func_80010400{q},)}}\n'
    (tree / "tools/pc/probe.py").write_text(src)
    rc, out = go(tree, "func", "func_80010400", "Logo_first", "--unit", "logo")
    assert read(tree, "tools/pc/probe.py") == src.replace(f"{q}logo{q}: ({q}func_80010400{q}", f"{q}logo{q}: ({q}Logo_first{q}"), read(tree, "tools/pc/probe.py")


@pytest.mark.parametrize("q", ['"', "'"])
def test_a_quoted_key_inside_a_string_value_is_no_key(tree, q):
    """`{"main": ('"logo":', "func_X")}` has no LOGO key: the script stays byte-identical and is listed for review (r3 review 2)."""
    (tree / "tools/pc").mkdir(parents=True, exist_ok=True)
    other = '"' if q == "'" else "'"
    src = f'HOOKS = {{{q}main{q}: ({q}{other}logo{other}:{q}, {q}func_80010400{q})}}\n'
    (tree / "tools/pc/probe.py").write_text(src)
    rc, out = go(tree, "func", "func_80010400", "Logo_first", "--unit", "logo")
    assert rc == 3 and "tools/pc/probe.py" in out, out
    assert read(tree, "tools/pc/probe.py") == src


def test_a_unit_key_in_a_script_the_parser_cannot_read_is_left_for_review(tree):
    """A syntax error, a non-Python script and a literal that is not plain (a prefix, an f-string, an implicit concatenation) stay as they are."""
    (tree / "tools/pc").mkdir(parents=True, exist_ok=True)
    files = {"bad.py": 'X = {"logo": ("func_80010400",), \n',
             "probe.sh": 'HOOKS={"logo": ("func_80010400",)}\n',
             "odd.py": 'A = {"logo": (r"func_80010400", f"func_80010400", "func_" "80010400")}\n'}
    for name, text in files.items():
        (tree / "tools/pc" / name).write_text(text)
    rc, out = go(tree, "func", "func_80010400", "Logo_first", "--unit", "logo")
    assert rc == 3, out
    for name, text in files.items():
        assert read(tree, "tools/pc/" + name) == text and f"tools/pc/{name}" in out, (name, out)


@pytest.mark.parametrize("name,text", [
    ("concat.py", 'HOOKS = {"logo": ("func_" "80010400",)}\n'),
    ("escaped.py", 'HOOKS = {"logo": ("\\x66unc_80010400",)}\n'),
    ("multiline.py", 'HOOKS = {"logo": ("func_"\n    "80010400",)}\n'),
])
def test_a_literal_that_evaluates_to_the_old_name_but_cannot_be_rewritten_is_listed_for_review(tree, name, text):
    """No other old-name literal in the file: only the AST knows the constant is the old name, and it must not return a false clean."""
    (tree / "tools/pc").mkdir(parents=True, exist_ok=True)
    (tree / "tools/pc" / name).write_text(text)
    rc, out = go(tree, "func", "func_80010400", "Logo_first", "--unit", "logo")
    assert rc == 3 and f"tools/pc/{name}" in out, out
    assert read(tree, "tools/pc/" + name) == text


def test_a_unit_keyed_value_on_several_lines_and_with_non_ascii_text_moves(tree):
    """A value that spans lines, a comment after the key, and a column offset in bytes (non-ASCII text before the literal)."""
    (tree / "tools/pc").mkdir(parents=True, exist_ok=True)
    (tree / "tools/pc/probe.py").write_text('T = {\n    "logo": (  # "main": x\n        "é", "func_80010400",\n    ),\n    "main": ("func_80010400",),\n}\n')
    rc, out = go(tree, "func", "func_80010400", "Logo_first", "--unit", "logo")
    assert rc == 3, out
    assert read(tree, "tools/pc/probe.py") == 'T = {\n    "logo": (  # "main": x\n        "é", "Logo_first",\n    ),\n    "main": ("func_80010400",),\n}\n'


def test_a_derived_identifier_that_the_rename_would_duplicate_refuses_before_any_write(tree):
    """`__wrap_func_X` becomes `__wrap_Zz_scene`: a second definition of that wrapper is a clash, though `Zz_scene` itself is not used."""
    (tree / "src/main/game_80010400.c").write_text("void func_80010400(void) {}\n")
    (tree / "src/main/wrap_zz.c").write_text("void __wrap_Zz_scene(void) {}\nvoid __wrap_func_80010400(void) {}\n")
    before = {p: p.read_text() for p in tree.rglob("*") if p.is_file()}
    rc, out = go(tree, "func", "func_80010400", "Zz_scene", "--unit", "main")
    assert rc == 2 and "__wrap_Zz_scene" in out, out
    assert {p: p.read_text() for p in tree.rglob("*") if p.is_file()} == before


def test_an_overlay_rename_reaches_the_unit_name_lists_of_configure_pc(tree):
    """configure_pc.py's FUNCTEST_OVL_DOUBLES `("st05", ["func_X", ...])` names the overlay's own functions (m7-renamelint1: m7-shlname1's
    renames left old names there and only the farm's link found them): a st05 rename rewrites its own list, on one line or several, and
    leaves another overlay's list, a pair whose second item is a plain string and the `st06__` form alone."""
    text = ('OVL = [("st06", ["func_80100010"]), ("st05", ["func_80100030",\n'
            '                                      "func_80100010"]), ("st05", ("func_80100010",))]\n'
            'PAIR = [("st05", "func_80100010")]\n'
            'GEN = ["st06__func_80100010", "st05__func_80100010"]\n')
    (tree / "tools/pc/configure_pc.py").write_text(text)
    rc, out = go(tree, "func", "func_80100010", "St05_first", "--unit", "st05")
    assert rc in (0, 3), out
    got = read(tree, "tools/pc/configure_pc.py")
    assert got == ('OVL = [("st06", ["func_80100010"]), ("st05", ["func_80100030",\n'
                   '                                      "St05_first"]), ("st05", ("St05_first",))]\n'
                   'PAIR = [("st05", "func_80100010")]\n'
                   'GEN = ["st06__func_80100010", "st05__St05_first"]\n'), got
    # the test file named after the function moves, and wraps.c's overlay-qualified declaration follows
    assert (tree / "src/pc/functest/st05_St05_first.c").exists()
    assert "st05__St05_first" in read(tree, "src/pc/functest/wraps.c") and "st06__func_80100010" in read(tree, "src/pc/functest/wraps.c")


CLAIMS = ("# Claims\n\n| task | unit | functions |\n|---|---|---|\n"
          "| m7-old r1 (done) | main | `src/main/game_80010400.c` func_80010400; `src/ovl/st05/text.c` st05:func_80100010 |\n")


@pytest.mark.parametrize("argv", [("func", "func_80010400", "Zz_first", "--unit", "main"),
                                  ("func", "func_80100010", "St05_x", "--unit", "st05"),
                                  ("file", "game_80010400", "zz_loader", "--unit", "main")])
def test_a_rename_leaves_every_claim_row_byte_for_byte(tree, argv):
    # a claim row records what a task claimed when it ran: a rename must not rewrite the old names in it (stgapply2/5, fnname reviews)
    (tree / "docs/claims.md").write_text(CLAIMS)
    (tree / "docs/claims-archive.md").write_text(CLAIMS)        # the archived rows too (m7-claimsarch1)
    rc, out = go(tree, *argv)
    assert rc in (0, 3), out
    assert read(tree, "docs/claims.md") == CLAIMS and read(tree, "docs/claims-archive.md") == CLAIMS
    assert "docs/claims.md" not in out and "docs/claims-archive.md" not in out


def test_overlay_rename_updates_only_matching_main_external_alias(tree):
    external = tree / "config/symbols.us.main.extern.txt"
    external.write_text("func_80100010 = 0x80100010; // type:func size:0x20\n")
    other = read(tree, "src/ovl/st06/text.c")
    rc, out = go(tree, "func", "func_80100010", "Zz_external", "--unit", "st05")
    assert rc == 3 and "check by hand" in out, out
    assert external.read_text() == "Zz_external = 0x80100010; // type:func size:0x20\n"
    assert read(tree, "src/ovl/st06/text.c") == other
    assert "Zz_external" not in read(tree, "config/symbols.us.main.txt")


def test_overlay_rename_leaves_different_main_external_address(tree):
    external = tree / "config/symbols.us.main.extern.txt"
    text = "func_80100010 = 0x80101010; // type:func\n"
    external.write_text(text)
    rc, out = go(tree, "func", "func_80100010", "Zz_external", "--unit", "st05")
    assert rc == 3 and "check by hand" in out, out
    assert external.read_text() == text


def test_overlay_rename_reaches_wrapper_unit_file_keys(tree):
    (tree / "config/wrapper_sigs.yaml").write_text(
        '\"st05/text:func_80100010\": one\n'
        '\"st06/text:func_80100010\": two\n'
        '\"st05/text:func_801000100\": three\n')
    rc, out = go(tree, "func", "func_80100010", "Stg_zz", "--unit", "st05")
    assert rc == 3, out  # existing bare mention in wraps.c needs review
    assert read(tree, "config/wrapper_sigs.yaml") == (
        '\"st05/text:Stg_zz\": one\n'
        '\"st06/text:func_80100010\": two\n'
        '\"st05/text:func_801000100\": three\n')


# ------------------------------------------------------------------------------- per-unit decls headers (m7-renamedecl1)

def decls_tree(tree, extra=None):
    """st06's C includes its own split decls headers; st05 has a decls header of its own with a name of the same address."""
    files = {
        "include/ovl/st06_decls.h": "/* D_8010C848: the area handler rows */\nextern u32 D_8010C848[];\nextern u32 D_8010C888[];\n",
        "include/ovl/st06obj.h": '#include "ovl/st06_decls.h"\nvoid st06_use(u32 *p);\n',
        "include/ovl/st05_decls.h": "extern u32 D_8010C848[];\n",
        "src/ovl/st06/local.h": "extern u32 D_8010C8C0[];\n",
        "src/ovl/st06/rows.c": ('#include "ovl/st06obj.h"\n#include "local.h"\nextern u32 D_8010C900[];\n'
                                "void f(void) { D_8010C848[0] = D_8010C888[0] + D_8010C8C0[0] + D_8010C900[0]; }\n"),
        "src/ovl/st05/rows.c": '#include "ovl/st05_decls.h"\nvoid g(void) { D_8010C848[0] = 2; }\n',
    }
    files.update(extra or {})
    for rel, text in files.items():
        p = tree / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text)
    return tree


def test_data_rename_reaches_the_units_split_decls_header(tree):
    """The missed form (namepass25: `extern u32 D_8010C848[];` in include/ovl/st0c_decls.h was only listed for review)."""
    decls_tree(tree)
    rc, out = go(tree, "data", "D_8010C848", "St06_area_handler_rows", "--unit", "st06")
    assert rc == 0, out
    h = read(tree, "include/ovl/st06_decls.h")
    assert "extern u32 St06_area_handler_rows[];" in h and "/* St06_area_handler_rows: the area handler rows */" in h
    assert "D_8010C848" not in h and "D_8010C848" not in read(tree, "src/ovl/st06/rows.c")
    assert read(tree, "include/ovl/st05_decls.h") == "extern u32 D_8010C848[];\n"     # st05's own name of that address
    assert "D_8010C848" in read(tree, "src/ovl/st05/rows.c")


@pytest.mark.parametrize("old", ["D_8010C8C0", "D_8010C900"])
def test_data_rename_forms_that_already_worked(tree, old):
    """A header in the unit's source directory and a file-local extern were rewritten before the fix too."""
    decls_tree(tree)
    rc, out = go(tree, "data", old, "St06_zz", "--unit", "st06")
    assert rc == 0, out
    assert old not in read(tree, "src/ovl/st06/rows.c") + read(tree, "src/ovl/st06/local.h")


def test_new_name_already_in_the_units_decls_header_is_refused(tree):
    decls_tree(tree, {"include/ovl/st06obj.h": '#include "ovl/st06_decls.h"\nextern u32 St06_taken[];\n'})
    rc, out = go(tree, "data", "D_8010C848", "St06_taken", "--unit", "st06")
    assert rc == 2 and "include/ovl/st06obj.h" in out, out


def test_stale_declaration_in_a_shared_header_fails_closed(tree):
    """A header the unit's C includes that is not the unit's own (a shared `stg*.h`) still declares the old name: refused, nothing written."""
    decls_tree(tree, {"include/ovl/stgshared.h": "extern u32 D_8010C888[];\n",
                      "include/ovl/st06obj.h": '#include "ovl/st06_decls.h"\n#include "stgshared.h"\n'})
    before = {rel: read(tree, rel) for rel in ("src/ovl/st06/rows.c", "include/ovl/st06_decls.h", "config/symbols.us.ovl.st06.txt")}
    rc, out = go(tree, "data", "D_8010C888", "St06_zz", "--unit", "st06")
    assert rc == 1, out
    assert "include/ovl/stgshared.h:1 (a header st06's C includes still declares `D_8010C888`)" in out and "nothing written" in out
    assert {rel: read(tree, rel) for rel in before} == before


def test_shared_header_in_a_comment_only_is_no_stale_declaration(tree):
    decls_tree(tree, {"include/ovl/stgshared.h": "/* see D_8010C888 */\n",
                      "include/ovl/st06obj.h": '#include "ovl/st06_decls.h"\n#include "stgshared.h"\n'})
    rc, out = go(tree, "data", "D_8010C888", "St06_zz", "--unit", "st06")
    assert rc == 3, out                                                     # listed for review, not refused
    assert "stgshared.h" in out


def test_own_header_another_unit_includes_fails_closed_then_family_passes(tree):
    """st05's C also includes st06_decls.h (as st14 includes st0e_decls.h) and uses the name: rewriting the header alone would break st05."""
    decls_tree(tree, {"src/ovl/st05/rows.c": '#include "ovl/st06_decls.h"\nvoid g(void) { D_8010C888[0] = 2; }\n'})
    rc, out = go(tree, "data", "D_8010C888", "St06_zz", "--unit", "st06")
    assert rc == 1, out
    assert "include/ovl/st06_decls.h (rewritten, but st05 also includes it" in out and "--unit st05:D_8010C888" in out
    assert "D_8010C888" in read(tree, "include/ovl/st06_decls.h")
    rc, out = go(tree, "data", "D_8010C888", "Stg_zz", "--unit", "st06", "--unit", "st05")
    assert rc == 0, out
    assert "Stg_zz" in read(tree, "src/ovl/st05/rows.c") and "Stg_zz" in read(tree, "include/ovl/st06_decls.h")


def test_owns_header_forms():
    u = rename.Unit("st0c")
    for rel in ("include/ovl/st0c_decls.h", "include/ovl/st0cobj.h", "include/st0c.h", "include/st0c_x.h"):
        assert u.owns_header(rel) and u.owns_symbol_file(rel), rel
    for rel in ("include/ovl/stgrec.h", "include/ovl/st0d_decls.h", "include/st0cobj.h", "include/ovl/st0c_decls.c", "include/x/st0c.h"):
        assert not u.owns_header(rel), rel
    assert rename.Unit("support").owns_header("include/support.h")
    assert not rename.Unit("main").owns_header("include/ovl/st0c_decls.h")


# ---------------------------------------------------------------------- m7-renamedecl1fix1: header consumers and angle includes

def test_other_units_header_consumer_fails_closed(tree):
    """Review P2 #1: st05's C includes st05obj.h, which includes st06_decls.h, and the only st05 use is an inline helper in st05obj.h."""
    decls_tree(tree, {
        "include/ovl/st05obj.h": ('#include "ovl/st06_decls.h"\n'
                                  "static inline u32 st05_peek(void) { return D_8010C888[0]; }\n"),
        "src/ovl/st05/rows.c": '#include "ovl/st05obj.h"\nvoid g(void) { st05_peek(); }\n'})
    rels = ("src/ovl/st06/rows.c", "include/ovl/st06_decls.h", "include/ovl/st05obj.h", "src/ovl/st05/rows.c",
            "config/symbols.us.ovl.st06.txt")
    before = {rel: read(tree, rel) for rel in rels}
    rc, out = go(tree, "data", "D_8010C888", "St06_zz", "--unit", "st06")
    assert rc == 1, out
    assert "include/ovl/st06_decls.h (rewritten, but st05 also includes it and its C still uses `D_8010C888`: include/ovl/st05obj.h" in out
    assert "nothing written" in out
    assert {rel: read(tree, rel) for rel in rels} == before
    rc, out = go(tree, "data", "D_8010C888", "Stg_zz", "--unit", "st06", "--unit", "st05")    # the family rename covers the helper
    assert rc == 0, out
    assert "Stg_zz" in read(tree, "include/ovl/st05obj.h") and "D_8010C888" not in read(tree, "include/ovl/st06_decls.h")


def test_other_units_header_comment_only_is_no_consumer(tree):
    decls_tree(tree, {"include/ovl/st05obj.h": '#include "ovl/st06_decls.h"\n/* was D_8010C888 */\n',
                      "src/ovl/st05/rows.c": '#include "ovl/st05obj.h"\n'})
    rc, out = go(tree, "data", "D_8010C888", "St06_zz", "--unit", "st06")
    assert rc in (0, 3), out


@pytest.mark.parametrize("form", ['"stgshared.h"', "<ovl/stgshared.h>"])
def test_stale_declaration_through_quoted_or_angle_include_fails_closed(tree, form):
    """Review P2 #2: `#include <ovl/stgshared.h>` resolves through -Iinclude like the quoted form beside st06obj.h."""
    decls_tree(tree, {"include/ovl/stgshared.h": "extern unsigned D_8010C888[];\n",
                      "include/ovl/st06obj.h": f'#include "ovl/st06_decls.h"\n#include {form}\n'})
    rels = ("src/ovl/st06/rows.c", "include/ovl/st06_decls.h", "include/ovl/stgshared.h", "config/symbols.us.ovl.st06.txt")
    before = {rel: read(tree, rel) for rel in rels}
    rc, out = go(tree, "data", "D_8010C888", "St06_zz", "--unit", "st06")
    assert rc == 1, out
    assert "include/ovl/stgshared.h:1 (a header st06's C includes still declares `D_8010C888`)" in out and "nothing written" in out
    assert {rel: read(tree, rel) for rel in rels} == before


@pytest.mark.parametrize("line, shown", [("#include <ovl/missing.h>", "<ovl/missing.h>"), ('#include "missing.h"', '"missing.h"'),
                                         ("#include STG_HEADER", "STG_HEADER")])
def test_unresolved_include_fails_closed(tree, line, shown):
    """An include the tool cannot resolve may hide the old name's declaration: refused (exit 1), nothing written."""
    decls_tree(tree, {"include/ovl/st06obj.h": f'#include "ovl/st06_decls.h"\n{line}\n'})
    before = {rel: read(tree, rel) for rel in ("src/ovl/st06/rows.c", "include/ovl/st06_decls.h")}
    rc, out = go(tree, "data", "D_8010C888", "St06_zz", "--unit", "st06")
    assert rc == 1, out
    assert f"include/ovl/st06obj.h:2 (`#include {shown}`" in out and "nothing written" in out
    assert {rel: read(tree, rel) for rel in before} == before


def test_c_library_angle_include_is_not_unresolved(tree):
    """`#include <stddef.h>` in a VERSION_PC arm (libgte.h) is the host compiler's header: no refusal."""
    decls_tree(tree, {"include/ovl/st06obj.h": '#include "ovl/st06_decls.h"\n#ifdef VERSION_PC\n#include <stddef.h>\n#endif\n'})
    rc, out = go(tree, "data", "D_8010C888", "St06_zz", "--unit", "st06")
    assert rc == 0, out


@pytest.fixture
def fields(tmp_path):
    files = {
        "include/part.h": """typedef struct Part { int f10, used; } A;
typedef struct { int f10; } B;
typedef struct { A part; B other; } Pair;
""",
        "src/pc/access.c": """#include "part.h"
void update(A *a, B *b, Pair p, void *raw) {
    A value = {.f10 = 1}, array[2];
    B other = {.f10 = 2};
    a->f10 = b->f10 + value.f10 + array[0].f10;
    p.part.f10 = p.other.f10 + ((A *)raw)->f10;
    { B *a = b; a->f10 = 0; }
    a->f10++; /* .f10 */
}
""",
        "tests/layout.c": """#include <stddef.h>
#include "part.h"
_Static_assert(offsetof(A, f10) == offsetof(B, f10), "A.f10");
""",
        "config/data.c": '#include "part.h"\nstruct Part global = {.f10 = 0};\n',
    }
    for name, body in files.items():
        path = tmp_path / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(body)
    return tmp_path


def test_field_sites(fields):
    args = ("field", "A", "f10", "count")
    before = read(fields, "src/pc/access.c")
    rc, log = go(fields, *args, "--dry-run")
    assert rc == 0 and log.count("f10 -> count") == 10, log
    assert read(fields, "src/pc/access.c") == before
    rc, log = go(fields, *args)
    assert rc == 0, log
    assert "int count, used;" in read(fields, "include/part.h")
    assert "int f10; } B;" in read(fields, "include/part.h")
    assert read(fields, "src/pc/access.c") == """#include "part.h"
void update(A *a, B *b, Pair p, void *raw) {
    A value = {.count = 1}, array[2];
    B other = {.f10 = 2};
    a->count = b->f10 + value.count + array[0].count;
    p.part.count = p.other.f10 + ((A *)raw)->count;
    { B *a = b; a->f10 = 0; }
    a->count++; /* .f10 */
}
"""
    assert 'offsetof(A, count) == offsetof(B, f10), "A.f10"' in read(fields, "tests/layout.c")
    assert ".count =" in read(fields, "config/data.c")


def test_field_refuses_before_writing(fields):
    path = fields / "src/unknown.c"
    path.write_text("void g(void) { x->f10++; y.f10++; }\n#if 0\nz.f10++;\n#endif\n")
    args = ("field", "Part", "f10", "count")
    before = {p: p.read_bytes() for p in fields.rglob("*") if p.is_file()}
    rc, log = go(fields, *args)
    assert rc == 1 and log.count("unresolved src/unknown.c:") == 3, log
    assert all(p.read_bytes() == data for p, data in before.items())
    rc, log = go(fields, *args, "--force-unresolved")
    assert rc == 0 and "3 unresolved" in log, log
    assert path.read_bytes() == before[path]
    assert "a->count" in read(fields, "src/pc/access.c")


@pytest.mark.parametrize("wrapper, call", [
    ("IO", "IO(f10, 0)"),
    ("STG_OFF", "STG_OFF(struct (A), f10)"),
    ("WRAP3", "WRAP3(a, (b), f10)"),
])
def test_field_offset_wrapper_other_arg_shapes_stay_unresolved(fields, wrapper, call):
    """m7-fieldname1: OLD as a wrapper argument in any position (nested parens in an earlier argument) is a required site; a
    shape the probe cannot type (member in the type position, parenthesised type, three arguments) stays unresolved."""
    path = fields / "include/part.h"
    check = f"STATIC_ASSERT({call} == 0, a_f10);"
    path.write_text(path.read_text() + f"""#ifndef VERSION_PC
#define {wrapper}(T, f) ((long)&((T *)0)->f)
{check}
#endif
""")
    args = ("field", "Part", "f10", "count")
    before = {p: p.read_bytes() for p in fields.rglob("*") if p.is_file()}
    rc, log = go(fields, *args)
    assert rc == 1 and "unresolved include/part.h:6:" in log and check in log, log
    assert all(p.read_bytes() == data for p, data in before.items())
    rc, log = go(fields, *args, "--force-unresolved")
    assert rc == 0 and "1 unresolved" in log and check in log, log
    assert check in path.read_text() and "int count, used;" in path.read_text()


@pytest.mark.parametrize("wrapper,body", [("STG_OFF", "((long)__builtin_offsetof(T, f))"),
                                          ("OTHER_OFFSET", "((long)&((T *)0)->f)")])
def test_field_ps1_offset_assert(fields, wrapper, body):
    """m7-fieldtool2: an offset wrapper's member argument inside `#ifndef VERSION_PC` (dropped by the PC view) is typed by a
    probe unit: renamed for A, left for B, never unresolved."""
    path = fields / "include/part.h"
    path.write_text(path.read_text() + f"""#ifndef VERSION_PC
#define {wrapper}(T, f) {body}
STATIC_ASSERT({wrapper}(A, f10) == 0, a_f10);
STATIC_ASSERT({wrapper}(B, f10) == 0, b_f10);
#endif
""")
    rc, log = go(fields, "field", "Part", "f10", "count")
    assert rc == 0 and "0 unresolved" in log, log
    text = path.read_text()
    assert f"{wrapper}(A, count) == 0" in text and f"{wrapper}(B, f10) == 0" in text and "int count, used;" in text


def test_field_non_offset_wrapper_in_a_dropped_arm_stays_unresolved(fields):
    path = fields / "include/part.h"
    check = "STATIC_ASSERT(SIZE_OF(A, f10) == 4, a_f10);"
    path.write_text(path.read_text() + f"#ifndef VERSION_PC\n#define SIZE_OF(T, f) sizeof(((T *)0)->f)\n{check}\n#endif\n")
    before = {p: p.read_bytes() for p in fields.rglob("*") if p.is_file()}
    rc, log = go(fields, "field", "Part", "f10", "count")
    assert rc == 1 and "unresolved include/part.h:6:" in log and check in log, log
    assert all(p.read_bytes() == data for p, data in before.items())
    rc, log = go(fields, "field", "Part", "f10", "count", "--force-unresolved")
    assert rc == 0 and "1 unresolved" in log and check in path.read_text() and "int count, used;" in path.read_text(), log


def test_field_src_pc_user_takes_the_pc_build_include_path(fields):
    """m7-fieldtool2: a src/pc/ file preprocesses with configure_pc.PC_SRC_INCLUDES (here src/pc/runtime/)."""
    (fields / "src/pc/runtime").mkdir(parents=True)
    (fields / "src/pc/runtime/rt.h").write_text('#include "part.h"\n')
    user = fields / "src/pc/game/user.c"
    user.parent.mkdir(parents=True)
    user.write_text('#include "rt.h"\nint peek(A *a, B *b) { return a->f10 + b->f10; }\n')
    rc, log = go(fields, "field", "A", "f10", "count")
    assert rc == 0 and "0 unresolved" in log, log
    assert "return a->count + b->f10;" in user.read_text()


def test_field_baseline_yaml_is_kept_not_unresolved(fields):
    """m7-fieldtool2: config/lint_baseline/ keeps BASE text (lint_accepted maps a proved rename); listed, never edited."""
    path = fields / "config/lint_baseline/formlint.x.yaml"
    path.parent.mkdir(parents=True)
    original = 'text: "reread `a->f10` x3"\n'
    path.write_text(original)
    rc, log = go(fields, "field", "A", "f10", "count")
    assert rc == 0 and "0 unresolved" in log and "kept config/lint_baseline/formlint.x.yaml:1:" in log, log
    assert path.read_text() == original and "int count, used;" in read(fields, "include/part.h")


def test_field_non_c_config_tokens(fields):
    path = fields / "config/fields.yaml"
    original = "member: f10\npath: A.f10\nother: f100\n"
    path.write_text(original)
    args = ("field", "A", "f10", "count")
    rc, log = go(fields, *args)
    assert rc == 1 and log.count("unresolved config/fields.yaml:") == 2, log
    assert "int f10, used;" in read(fields, "include/part.h")
    rc, log = go(fields, *args, "--force-unresolved")
    assert rc == 0 and "2 unresolved" in log, log
    assert path.read_text() == original


def test_field_clash(fields):
    rc, log = go(fields, "field", "A", "f10", "used", "--force-unresolved")
    assert rc == 2 and "clash" in log, log
    assert "int f10, used;" in read(fields, "include/part.h")


def test_field_macro_is_not_proved_by_one_expansion(fields):
    """An unused macro body has no expansion to type it: unresolved."""
    path = fields / "src/macro.c"
    path.write_text('#include "part.h"\n#define GET(x) ((x)->f10)\nint g(A *a) { return 0; }\n')
    rc, log = go(fields, "field", "A", "f10", "count")
    assert rc == 1 and "unresolved src/macro.c:2:" in log, log
    assert "int f10, used;" in read(fields, "include/part.h")


def macro_fields(fields, other):
    (fields / "include/get.h").write_text('#include "part.h"\n#define GET(x) ((x)->f10)\n#define GET2(x) GET(x)\n')
    (fields / "src/one.c").write_text('#include "get.h"\nint one(A *a) { return GET(a); }\n')
    (fields / "src/two.c").write_text('#include "get.h"\n' + other)


def test_field_macro_every_expansion_in_every_unit_votes(fields):
    """m7-fieldtool2: units naming the macro (or a macro over it), with no literal OLD, are read too; all agree: renamed."""
    macro_fields(fields, "int two(A *a) { return GET2(a); }\n")
    rc, log = go(fields, "field", "A", "f10", "count")
    assert rc == 0 and "0 unresolved" in log, log
    assert "#define GET(x) ((x)->count)" in read(fields, "include/get.h")


def test_field_macro_with_a_foreign_expansion_is_unresolved(fields):
    macro_fields(fields, "int two(B *b) { return GET2(b); }\n")
    before = read(fields, "include/get.h")
    rc, log = go(fields, "field", "A", "f10", "count")
    assert rc == 1 and "unresolved include/get.h:2:" in log, log
    assert read(fields, "include/get.h") == before


def test_field_macro_with_an_unreadable_consumer_is_unresolved(fields):
    macro_fields(fields, '#include "missing.h"\nint two(A *a) { return GET2(a); }\n')
    rc, log = go(fields, "field", "A", "f10", "count")
    assert rc == 1 and "unresolved include/get.h:2:" in log and "src/two.c" in log, log


def test_field_ps1_exact_arm_is_read_without_non_matching(fields):
    """m7-fieldtool2: the PS1-exact `#else` of `#ifdef NON_MATCHING` (TAIL-Q1) is typed by a second read without NON_MATCHING."""
    path = fields / "src/exact.c"
    path.write_text('#include "part.h"\n#ifdef NON_MATCHING\nint f(A *a) { return a->f10; }\n'
                    '#else\nint f(A *a) { return a->f10 + 1; }\n#endif\nint g(B *b) { return b->f10; }\n')
    rc, log = go(fields, "field", "A", "f10", "count")
    assert rc == 0 and "0 unresolved" in log, log
    text = path.read_text()
    assert "return a->count;" in text and "return a->count + 1;" in text and "return b->f10;" in text


def arm_unit(live, exact):
    """A consumer whose `#ifdef NON_MATCHING` arm holds `live` and whose PS1-exact `#else` holds `exact` (no literal f10)."""
    return f"#ifdef NON_MATCHING\n{live}\n#else\n{exact}\n#endif\n"


# m7-fieldtool2fix1 contract matrix: each input that decides the rewrite set of a macro site (the arm an expansion sits in,
# the file that owns the macro, the consumer kind) gets its own case; an arm that is not read or not typed is unresolved.
@pytest.mark.parametrize("live, exact", [
    ("int f(A *a) { return GET(a); }", "int f(B *b) { return GET(b); }"),     # foreign record in the PS1-exact arm
    ("int f(B *b) { return GET(b); }", "int f(A *a) { return GET(a); }"),     # foreign record in the PC arm
    ("int f(A *a) { return GET2(a); }", "int f(B *b) { return GET2(b); }"),   # through a macro over the macro
], ids=["exact-arm", "pc-arm", "wrapper-macro"])
def test_field_header_macro_with_another_record_in_one_arm_refuses(fields, live, exact):
    (fields / "include/get.h").write_text('#include "part.h"\n#define GET(x) ((x)->f10)\n#define GET2(x) GET(x)\n')
    (fields / "src/arms.c").write_text('#include "get.h"\n' + arm_unit(live, exact))
    before = {p: p.read_bytes() for p in fields.rglob("*") if p.is_file()}
    rc, log = go(fields, "field", "A", "f10", "count")
    assert rc == 1 and "unresolved include/get.h:2:" in log and "nothing written" in log, log
    assert all(p.read_bytes() == data for p, data in before.items())


def test_field_header_macro_with_the_same_record_in_both_arms_is_renamed(fields):
    """Control: both arms expand the header macro on A, so the alternate read agrees and the macro is renamed."""
    (fields / "include/get.h").write_text('#include "part.h"\n#define GET(x) ((x)->f10)\n')
    (fields / "src/arms.c").write_text('#include "get.h"\n' + arm_unit("int f(A *a) { return GET(a); }",
                                                                         "int f(A *a) { return GET(a) + 1; }"))
    rc, log = go(fields, "field", "A", "f10", "count")
    assert rc == 0 and "0 unresolved" in log, log
    assert "#define GET(x) ((x)->count)" in read(fields, "include/get.h")


def test_field_macro_owned_by_the_consumer_with_another_record_in_one_arm_refuses(fields):
    """The macro defined in the consumer .c itself (its #define line is the only literal site, owned in the PC arm)."""
    path = fields / "src/arms.c"
    path.write_text('#include "part.h"\n#define GET(x) ((x)->f10)\n'
                    + arm_unit("int f(A *a) { return GET(a); }", "int f(B *b) { return GET(b); }"))
    before = path.read_bytes()
    rc, log = go(fields, "field", "A", "f10", "count")
    assert rc == 1 and "unresolved src/arms.c:2:" in log and "nothing written" in log, log
    assert path.read_bytes() == before and "int f10, used;" in read(fields, "include/part.h")


def test_field_header_consumer_with_another_record_in_one_arm_refuses(fields):
    """The consumer is a header (read as its own unit), its arms expanding the macro on A and B."""
    (fields / "include/get.h").write_text('#include "part.h"\n#define GET(x) ((x)->f10)\n')
    (fields / "include/arms.h").write_text('#include "get.h"\n' + arm_unit(
        "static inline int f(A *a) { return GET(a); }", "static inline int f(B *b) { return GET(b); }"))
    rc, log = go(fields, "field", "A", "f10", "count")
    assert rc == 1 and "unresolved include/get.h:2:" in log, log
    assert "#define GET(x) ((x)->f10)" in read(fields, "include/get.h")


@pytest.mark.parametrize("exact", [
    "int f(void) { return GET(nowhere); }",          # untyped: the expansion's base has no known record
    "int f(B *b) { return GET(b) +; }",              # unparsed: the C parser rejects the alternate unit
    '#include "missing.h"\nint f(A *a) { return GET(a); }',  # unread: the preprocessor fails on the alternate unit
], ids=["untyped", "unparsed", "unread"])
def test_field_macro_with_an_unusable_exact_arm_is_unresolved(fields, exact):
    """Contract (b): an alternate arm that cannot be typed leaves the macro unresolved, never clean; nothing written."""
    (fields / "include/get.h").write_text('#include "part.h"\n#define GET(x) ((x)->f10)\n')
    (fields / "src/arms.c").write_text('#include "get.h"\n' + arm_unit("int f(A *a) { return GET(a); }", exact))
    before = read(fields, "include/get.h")
    rc, log = go(fields, "field", "A", "f10", "count")
    assert rc == 1 and "unresolved include/get.h:2:" in log and "nothing written" in log, log
    assert read(fields, "include/get.h") == before


def test_field_type_compare_assert_does_not_stop_the_unit(fields):
    """m7-fieldtool2: functest.h's FT_SAME_TYPE (`__builtin_types_compatible_p(__typeof__ ...)`) parses."""
    path = fields / "src/pc/functest/same.c"
    path.parent.mkdir(parents=True)
    path.write_text('#include "part.h"\n#define SAME(a, b) __builtin_types_compatible_p(__typeof__(a), __typeof__(b))\n'
                    'int h(A *a);\n_Static_assert(SAME(h, h), "h");\nint h(A *a) { return a->f10; }\n')
    rc, log = go(fields, "field", "A", "f10", "count")
    assert rc == 0 and "0 unresolved" in log, log
    assert "return a->count;" in path.read_text()


def test_field_test_script_naming_no_type_is_kept(fields):
    """m7-fieldtool2: a tests/ script that never names TYPE is a self-contained fixture: kept; one that names it stays unresolved."""
    kept = fields / "tests/test_other.py"
    kept.write_text('SRC = "typedef struct { int f10; } Local; int g(Local *a) { return a->f10; }"\n')
    rc, log = go(fields, "field", "A", "f10", "count", "--dry-run")  # a dry run: a write would rename A.f10 and the second call would clash
    assert rc == 0 and "kept tests/test_other.py:1:" in log and "0 unresolved" in log, log
    assert "a->f10" in kept.read_text()
    named = fields / "tests/test_named.py"
    named.write_text('SRC = "A *a; a->f10"\n')
    rc, log = go(fields, "field", "A", "f10", "count")
    assert rc == 1 and "unresolved tests/test_named.py:1:" in log, log


# ---- generated overlay yamls: the row of config/ovl_segment_names.yaml (m7-ovlnames1)

GEN_ST06 = rename.gen_ovl_yaml.MARKER + "\nsegments:\n  - name: st06_text\n    subsegments:\n" \
    "      - [0x4, .rodata, text]\n      - [0x8, .rodata, text_80100900]\n      - [0x88c, c, text]\n      - [0x900, c, text_80100900]\n"


@pytest.fixture
def gtree(tree):
    """st06's splat yaml carries the generator's marker; a second C file `text_80100900`; an empty segment-name table."""
    (tree / "config/splat.us.ovl.st06.yaml").write_text(GEN_ST06)
    (tree / "src/ovl/st06/text_80100900.c").write_text('INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80100900", func_80100900);\n')
    (tree / "config/overlays.us.yaml").write_text("units:\n  - {id: st05}\n  - {id: st06}\n")
    (tree / rename.SEGMENT_NAMES).write_text(rename.gen_ovl_yaml.dump_segment_names({}, ["st05", "st06"]))
    return tree


def table(root):
    return rename.gen_ovl_yaml.parse_segment_names(read(root, rename.SEGMENT_NAMES), ["st05", "st06"])


def test_a_generated_units_file_rename_writes_its_segment_name_row_and_keeps_the_key(gtree):
    rc, out = go(gtree, "file", "text_80100900", "late_part", "--unit", "st06")
    assert rc == 0, out
    assert table(gtree) == {"st06": {"text_80100900": "late_part"}}          # the key is the generated name, not swept
    assert "[0x900, c, late_part]" in read(gtree, "config/splat.us.ovl.st06.yaml")
    rc, out = go(gtree, "file", "late_part", "later_part", "--unit", "st06")   # a named file renamed again: the value moves
    assert rc == 0, out
    assert table(gtree) == {"st06": {"text_80100900": "later_part"}}
    rc, out = go(gtree, "file", "later_part", "text_80100900", "--unit", "st06")   # back to the generated name: the row goes
    assert rc == 0, out
    assert table(gtree) == {} and read(gtree, rename.SEGMENT_NAMES).endswith("{}\n")


def test_the_plain_text_default_gets_its_row_too(gtree):
    rc, out = go(gtree, "file", "text", "core_part", "--unit", "st06")
    assert rc in (0, 3), out                                                   # docs/layout.md mentions bare text.c: review
    assert table(gtree) == {"st06": {"text": "core_part"}}


def test_a_dry_run_lists_the_row_and_writes_nothing(gtree):
    before = read(gtree, rename.SEGMENT_NAMES)
    rc, out = go(gtree, "file", "text_80100900", "late_part", "--unit", "st06", "--dry-run")
    assert rc == 0 and "st06: text_80100900: late_part" in out
    assert read(gtree, rename.SEGMENT_NAMES) == before


def test_a_unit_whose_yaml_is_not_generated_gets_no_row(gtree):
    rc, out = go(gtree, "file", "text", "stage_core", "--unit", "st05")       # st05's yaml carries no marker
    assert rc == 3, out
    assert table(gtree) == {}


@pytest.mark.parametrize("setup, new, msg", [
    (lambda t: (t / rename.SEGMENT_NAMES).unlink(), "late_part", "is missing"),
    (lambda t: (t / rename.SEGMENT_NAMES).write_text("st06:\n  text: a\n  text: b\n"), "late_part", "duplicate key"),
    (lambda t: (t / "config/overlays.us.yaml").unlink(), "late_part", "cannot give the unit ids"),
    (lambda t: None, "text_80100A00", "cannot name a generated segment"),        # another generated name
    (lambda t: None, "Late_Part", "cannot name a generated segment"),            # not lower case
    (lambda t: (t / rename.SEGMENT_NAMES).write_text("st06:\n  text: late_part\n"), "late_part", "already names text"),
    (lambda t: (t / rename.SEGMENT_NAMES).write_text("st06:\n  text_80100900: x_part\n"), "late_part", "has the row `x_part`"),
])
def test_a_segment_name_row_that_cannot_be_written_refuses_the_rename(gtree, setup, new, msg):
    setup(gtree)
    before = {p: read(gtree, p) for p in ("config/splat.us.ovl.st06.yaml",)}
    rc, out = go(gtree, "file", "text_80100900", new, "--unit", "st06")
    assert rc == 2 and msg in out, out
    assert {p: read(gtree, p) for p in before} == before and (gtree / "src/ovl/st06/text_80100900.c").exists()


@pytest.mark.parametrize("text, msg", [
    ("st06: {text: [late_part]}\n", "not a descriptive"),                             # collection as a name
    ("st06: {[a]: b}\n", "a sequence as a key"),                                      # collection as a key
])
def test_a_table_with_a_collection_as_name_or_key_refuses_before_any_change(gtree, text, msg):
    (gtree / rename.SEGMENT_NAMES).write_text(text)
    files = lambda: {p: p.read_bytes() for p in gtree.rglob("*") if p.is_file() and ".git" not in p.parts}   # noqa: E731
    before = files()
    rc, out = go(gtree, "file", "text_80100900", "late_part", "--unit", "st06")
    assert rc == 2 and msg in out and "Traceback" not in out, out
    assert files() == before


def test_a_stem_that_is_neither_generated_nor_in_the_table_refuses(gtree):
    (gtree / "src/ovl/st06/odd.c").write_text("int odd;\n")
    (gtree / "config/splat.us.ovl.st06.yaml").write_text(GEN_ST06 + "      - [0x980, c, odd]\n")
    rc, out = go(gtree, "file", "odd", "odd_part", "--unit", "st06")
    assert rc == 2 and "neither a generated segment name" in out


@pytest.mark.parametrize("new", sorted(w for w in rename.gen_ovl_yaml.YAML11_NON_STRING if w.islower()))
def test_a_new_stem_yaml_reads_as_null_or_bool_refuses_before_any_change(gtree, new):
    # m7-ovlnames1fix1 (review P2 #1): written plain the row would read back as None/True/False and the next load would refuse it
    paths = ("config/splat.us.ovl.st06.yaml", rename.SEGMENT_NAMES)
    before = {p: read(gtree, p) for p in paths}
    rc, out = go(gtree, "file", "text_80100900", new, "--unit", "st06")
    assert rc == 2 and "reads as null or a boolean" in out, out
    assert {p: read(gtree, p) for p in paths} == before
    assert (gtree / "src/ovl/st06/text_80100900.c").exists() and not (gtree / f"src/ovl/st06/{new}.c").exists()
