"""tools/rename.py: function / global / file renames through every consumer (a made-up tree in tmp_path, not the repository)."""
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
    "config/symbols.us.logo.txt": "",
    "config/symbols.us.ovl.st05.txt": "Zz_ovl = 0x80100090; // type:func\n",
    "config/symbols.us.ovl.st06.txt": "",
    "config/splat.us.main.yaml": ("segments:\n  - name: main\n    subsegments:\n"
                                  "      - [0x800, .rodata, game_80010400]   # keep game_80010400 in this comment\n"
                                  "      - [0x2490, c, game_80010400]\n"
                                  "      - [0x2500, c, game_80010800]\n"
                                  "      - { start: 0x1ca0, type: .rodata, name: game_zz, linker_section_order: .data }\n"
                                  "      - [0x2600, c, game_zz]\n"),
    "config/splat.us.ovl.st05.yaml": "segments:\n  - subsegments:\n      - [0x4, .rodata, text]\n      - [0x88c, c, text]\n      - [0x60d4, c, text_801060D4]\n",
    "config/splat.us.logo.yaml": "segments:\n  - subsegments:\n      - [0x800, .rodata, main]\n      - [0xfe8, c, main]\n",
    "config/compilers.yaml": "units:\n  main:\n    files:\n      src/main/game_80010400.c: {g: 0}\n",
    "config/shift_acknowledged.us.yaml": ("units:\n  main:\n    src/main/game_80010400.c.o: {abs-sym.bss: 8}\n"
                                          "    src/main/game_80010800.c.o: {abs-sym.bss: 4}\n"
                                          "    src/main/game_zz.c.o: {abs-sym.bss: 2}\n  st05:\n    src/ovl/st05/text.c.o: {abs-sym.bss: 4}\n"),
    "config/pc_lint_acknowledged.yaml": ("rules:\n  addr:\n    src/main/game_80010400.c: {\"0x80000000\": 1}\n"
                                         "    src/main/game_80010800.c: {\"0x80000000\": 2}\n  otmask: {}\n"),
    "config/pc_native_data.yaml": "externs:\n  D_80090004: pointer table defined in src/pc/\n",
    "src/main/game_80010400.c": ('#include "x.h"\nINCLUDE_ASM("asm/us/main/nonmatchings/game_80010400", func_80010404);\n'
                                 "void func_80010400(void) { func_80010800(); D_80090004[0] = 1; }\n"
                                 "/* func_80010400 is called from game_80010800.c */\n"),
    "src/main/game_80010800.c": "void func_80010800(void) { func_80010400(); }\nint v = Zz_data;\n",
    "src/main/game_zz.c": "int zz;\n",
    "src/ovl/st05/text.c": ('INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text", func_80100020);\n'
                            "void func_80100010(void) { func_80010400(); }\nvoid func_80100030(void) { func_80100010(); }\n"),
    "src/ovl/st06/text.c": "void func_80100010(void) { func_80010400(); }\n",
    "src/logo/main.c": "void func_80010400(void) {}\n",
    "include/x.h": "void func_80010400(void);\nextern int D_80090004[];\n",
    "src/pc/functest/func_80010400.c": "/* test of func_80010400 */\nvoid __wrap_func_80010400(void) { __real_func_80010400(); }\n",
    "src/pc/functest/st05_func_80100010.c": "void t(void) { func_80100010(); }\n",
    "src/pc/functest/wraps.c": "void st05__func_80100010(void); void st06__func_80100010(void); void other(void) { func_80100010(); }\n",
    "tools/pc/configure_pc.py": 'DOUBLES = [("src/main/game_80010400.c", "func_80010400", "real"), ("src/main/game_80010800.c", "func_80010800")]\n',
    "tests/test_real.py": 'PATH = "src/main/game_80010400.c"\nUNIT = "main/game_80010400"\n',
    "docs/commands.md": "see `src/main/game_80010400.c` and func_80010400 and game_zz.c\n",
    "docs/naming.md": "| `0x80010500` | `Zz_known` | func | behaviour: x |\nfunc_80010400 stays here\n",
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
    lint = [l.split(":")[0].strip() for l in read(tree, "config/pc_lint_acknowledged.yaml").splitlines() if l.startswith("    src/main/")]
    assert lint == sorted(lint) and "src/main/zz_loader.c" in lint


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
    rc, out = go(tree, "file", "text_801060D4", "stage_tail", "--unit", "st05")
    assert rc == 2 and "does not exist" in out                                 # no such C file in the fixture
    rc, out = go(tree, "file", "text", "stage_core", "--unit", "st05")
    assert rc == 0, out
    assert "[0x88c, c, stage_core]" in read(tree, "config/splat.us.ovl.st05.yaml")
    assert "[0x60d4, c, text_801060D4]" in read(tree, "config/splat.us.ovl.st05.yaml")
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


def test_the_real_tree_dry_run_works():
    """A smoke run on the repository itself: a rename that is refused and one that only lists edits."""
    rc, out = go(ROOT, "file", "game_80031618", "zz_pool", "--unit", "main", "--dry-run")
    assert rc == 0 and "git mv src/main/game_80031618.c src/main/zz_pool.c" in out and "config/splat.us.main.yaml" in out


def test_a_line_marked_rename_keep_is_neither_rewritten_nor_a_leftover(tree):
    """A doc row that records the old name (docs/naming.md's file table) carries `rename:keep`: a later rename skips it."""
    doc = tree / "docs/naming.md"
    doc.write_text(doc.read_text() + "| `src/main/game_80010400.c` | old row | <!-- rename:keep -->\nlive mention game_80010400\n")
    rc, out = go(tree, "file", "game_80010400", "zz_loader", "--unit", "main")
    assert rc == 0, out
    text = doc.read_text()
    assert "| `src/main/game_80010400.c` | old row | <!-- rename:keep -->" in text and "live mention zz_loader" in text
