"""tools/wrappers.py: recognising the 8-instruction one-call wrapper, the allow-list, the generated C and prototype,
and the verify-or-revert loop (ninja and diff.py replaced by fakes). The .s files are invented here, no game data."""
import json
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import wrappers  # noqa: E402

FOLDER = "asm/us/ovl/st99/nonmatchings/text"
SIGS = """callees:
  Pool_defer_class20_free: {ret: void, args: ["u8 *"], source: "test"}
  func_80032000: {ret: s32, args: ["s32", "u8 *"], source: "test"}
  func_80032100: {ret: u8 *, args: [], source: "test"}
"""


def wrapper_s(name, callee, addr=0x80100000, extra=None, delay=" nop", ret0=False):
    body = ["addiu      $sp, $sp, -0x18", "sw         $ra, 0x10($sp)", f"jal        {callee}", delay,
            "lw         $ra, 0x10($sp)", "addiu      $sp, $sp, 0x18", "jr         $ra", " nop"]
    if ret0:
        body[5:8] = ["addu       $v0, $zero, $zero", "jr         $ra", " addiu     $sp, $sp, 0x18"]
    if extra:
        body.insert(2, extra)
    out = f"nonmatching {name}, 0x20\n\nglabel {name}\n"
    for i, line in enumerate(body):
        out += f"    /* {i * 4:X} {addr + 4 * i:08X} 00000000 */  {line}\n"
    return out + f"endlabel {name}\n"


@pytest.fixture
def tree(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config/wrapper_sigs.yaml").write_text(SIGS)
    (tmp_path / "include").mkdir()
    (tmp_path / "include/common.h").write_text("void func_80032000_unrelated(void);\ns32 func_80032000(s32 a, u8 *b);\n")
    # declared only in a header the source never includes: it must not suppress the prototype
    (tmp_path / "include/unused.h").write_text("u8 *func_80032100(void);\n")
    (tmp_path / "objdiff.json").write_text(json.dumps({"units": [
        {"name": "st99/text", "base_path": "build/st99.o",
         "metadata": {"source_path": "src/ovl/st99/text.c"}},
        {"name": "other", "base_path": "build/other.o", "metadata": {}}]}))
    d = tmp_path / FOLDER
    d.mkdir(parents=True)
    (d / "func_80100000.s").write_text(wrapper_s("func_80100000", "Pool_defer_class20_free"))
    (d / "func_80100020.s").write_text(wrapper_s("func_80100020", "Pool_defer_class20_free"))
    (d / "func_80100040.s").write_text(wrapper_s("func_80100040", "func_80032000"))
    (d / "func_80100060.s").write_text(wrapper_s("func_80100060", "func_80032100"))
    (d / "func_80100080.s").write_text(wrapper_s("func_80100080", "func_80099999"))
    (d / "func_801000A0.s").write_text(wrapper_s("func_801000A0", "Pool_defer_class20_free", extra="move       $a1, $zero"))
    (d / "func_801000C0.s").write_text("glabel func_801000C0\n    /* 0 80100000 00000000 */  jr $ra\n"
                                       "    /* 4 80100004 00000000 */   nop\n")
    lines = ['#include "common.h"', ""]
    for n in ("80100000", "80100020", "80100040", "80100060", "80100080", "801000A0", "801000C0"):
        lines += [f'INCLUDE_ASM("{FOLDER}", func_{n});', ""]
    (tmp_path / "src/ovl/st99").mkdir(parents=True)
    (tmp_path / "src/ovl/st99/text.c").write_text("\n".join(lines))
    return tmp_path


def test_wrapper_callee_shape():
    assert wrapper_callee_of("func_x", "Pool_defer_class20_free") == "Pool_defer_class20_free"
    assert wrapper_callee_of("func_x", "Pool_defer_class20_free", extra="move       $a1, $zero") is None
    assert wrappers.wrapper_callee("glabel f\n") is None


def wrapper_callee_of(name, callee, **kw):
    return wrappers.wrapper_callee(wrapper_s(name, callee, **kw))


def test_candidates_and_dry_run(tree, capsys):
    sigs = wrappers.load_sigs(tree)
    cands = wrappers.find_candidates(tree, wrappers.load_units(tree))
    assert [(c["func"], c["callee"]) for c in cands] == [
        ("func_80100000", "Pool_defer_class20_free"), ("func_80100020", "Pool_defer_class20_free"),
        ("func_80100040", "func_80032000"), ("func_80100060", "func_80032100"),
        ("func_80100080", "func_80099999")]
    assert [c["func"] for c in wrappers.select(cands, sigs)] == ["func_80100000", "func_80100020",
                                                                  "func_80100040", "func_80100060"]
    assert [c["func"] for c in wrappers.select(cands, sigs, max_total=1)] == ["func_80100000"]
    assert [c["func"] for c in wrappers.select(cands, sigs, per_unit=3)][-1] == "func_80100040"
    before = (tree / "src/ovl/st99/text.c").read_text()
    assert wrappers.main(["--dry-run"], root=tree) == 0
    out = capsys.readouterr().out
    assert "5 candidates, 4 with a listed callee, 1 without" in out
    assert "not listed: func_80099999 x1" in out
    assert (tree / "src/ovl/st99/text.c").read_text() == before


def test_generated_c_and_prototypes(tree):
    sigs = wrappers.load_sigs(tree)
    cands = wrappers.select(wrappers.find_candidates(tree, wrappers.load_units(tree)), sigs)
    text = wrappers.apply(tree, (tree / "src/ovl/st99/text.c").read_text(), cands, sigs)
    assert text.startswith('#include "common.h"\n\nu8 *func_80032100(void);\n\ns32 func_80032000(s32 arg0, u8 *arg1);\n'
                           '\nvoid Pool_defer_class20_free(u8 *arg0);\n')
    assert "void func_80100000(u8 *arg0) {\n    Pool_defer_class20_free(arg0);\n}\n" in text
    assert text.count("void Pool_defer_class20_free(u8 *arg0);") == 1
    assert "s32 func_80100040(s32 arg0, u8 *arg1) {\n    return func_80032000(arg0, arg1);\n}\n" in text
    assert "u8 *func_80100060(void) {\n    return func_80032100();\n}\n" in text
    # a header's declaration (here common.h's, or unused.h's, which the source never includes) is never relied on
    assert text.count("s32 func_80032000(s32 arg0, u8 *arg1);") == 1
    assert text.count("u8 *func_80032100(void);") == 1
    assert 'INCLUDE_ASM("%s", func_80100080);' % FOLDER in text and "func_801000C0" in text


def test_prototype_is_always_emitted_once_per_callee(tree):
    sigs = wrappers.load_sigs(tree)
    cands = wrappers.select(wrappers.find_candidates(tree, wrappers.load_units(tree)), sigs)
    src = (tree / "src/ovl/st99/text.c").read_text()
    # an active, a commented, an inactive (#if 0) and a later declaration all leave the prototype in
    for above in ("void Pool_defer_class20_free(u8 *p);", "void Pool_defer_class20_free(u8 *p) {}", "/* void Pool_defer_class20_free(u8 *p); */",
                  "#if 0\nvoid Pool_defer_class20_free(u8 *p);\n#endif"):
        text = wrappers.apply(tree, src.replace('#include "common.h"\n', f'#include "common.h"\n{above}\n', 1),
                              cands, sigs)
        assert text.count("void Pool_defer_class20_free(u8 *arg0);") == 1
    text = wrappers.apply(tree, src + "void Pool_defer_class20_free(u8 *p) {}\n", cands, sigs)
    assert text.count("void Pool_defer_class20_free(u8 *arg0);") == 1


def test_inactive_declaration_does_not_hide_the_prototype_from_the_host_compiler(tree, tmp_path):
    """The reviewed failure: a pointer-returning callee declared only inside `#if 0` above the wrapper."""
    gcc = shutil.which("gcc")
    if not gcc:
        pytest.skip("no host gcc")
    sigs = wrappers.load_sigs(tree)
    cands = [c for c in wrappers.select(wrappers.find_candidates(tree, wrappers.load_units(tree)), sigs)
             if c["callee"] == "func_80032100"]
    assert len(cands) == 1
    src = (tree / "src/ovl/st99/text.c").read_text().replace(
        '#include "common.h"\n', '#include "common.h"\n#if 0\nu8 *func_80032100(void);\n#endif\n', 1)
    text = wrappers.apply(tree, src, cands, sigs)
    stub = tmp_path / "stub"
    stub.mkdir()
    (stub / "common.h").write_text("typedef unsigned char u8;\ntypedef int s32;\n#define INCLUDE_ASM(a, b)\n")
    c = tmp_path / "wrapper.c"
    c.write_text(text)
    cmd = [gcc, "-m64", "-fsyntax-only", "-Werror", "-Wint-to-pointer-cast", "-Wimplicit-function-declaration",
           "-I", str(stub), str(c)]
    assert subprocess.run(cmd, capture_output=True, text=True).returncode == 0
    # the control: without the prototype the same wrapper is rejected by gcc
    bare = text.replace("u8 *func_80032100(void);\n", "")
    assert "u8 *func_80032100(void);" not in bare
    c.write_text(bare)
    assert subprocess.run(cmd, capture_output=True, text=True).returncode != 0


def test_bad_sigs(tmp_path):
    (tmp_path / "config").mkdir()
    for body in ("callees:\n  f: {ret: void, args: []}\n", "callees:\n  f: {ret: void, args: [], source: ' '}\n",
                 "callees:\n  f: {ret: void, args: u8, source: x}\n"):
        (tmp_path / "config/wrapper_sigs.yaml").write_text(body)
        with pytest.raises(wrappers.WrapperError):
            wrappers.load_sigs(tmp_path)
    with pytest.raises(wrappers.WrapperError):
        wrappers.load_sigs(tmp_path / "nowhere")


def run(tree, matches, build_ok=lambda keep: True, argv=()):
    built = []

    def build(root, obj):
        text = (Path(root) / "src/ovl/st99/text.c").read_text()
        built.append(text)
        return build_ok(text), "log"

    rc = wrappers.main(list(argv), root=tree, build=build, matches=matches)
    return rc, built


def test_all_kept(tree, capsys):
    rc, built = run(tree, lambda root, f, u: True, argv=["--per-unit", "5"])
    out = capsys.readouterr().out
    assert rc == 0
    assert "st99/text: 4 converted: func_80100000, func_80100020, func_80100040, func_80100060" in out
    text = (tree / "src/ovl/st99/text.c").read_text()
    assert 'INCLUDE_ASM("%s", func_80100000)' % FOLDER not in text
    assert "func_80100080" in text


def test_non_match_is_reverted(tree, capsys):
    rc, built = run(tree, lambda root, f, u: f != "func_80100020", argv=["--unit", "st99/text"])
    out = capsys.readouterr().out
    assert rc == 1
    assert "3 converted" in out and "REVERTED (not MATCH or not building): func_80100020" in out
    text = (tree / "src/ovl/st99/text.c").read_text()
    assert 'INCLUDE_ASM("%s", func_80100020);' % FOLDER in text
    assert "void func_80100000(u8 *arg0)" in text
    assert built[-1] == text  # the last build is of the file as kept


def test_build_failure_restores_file(tree, capsys):
    before = (tree / "src/ovl/st99/text.c").read_text()
    rc, _ = run(tree, lambda root, f, u: True, build_ok=lambda text: False)
    assert rc == 2
    assert (tree / "src/ovl/st99/text.c").read_text() == before


def test_one_function_that_does_not_build_is_rejected(tree, capsys):
    rc, _ = run(tree, lambda root, f, u: True, build_ok=lambda text: "u8 *func_80100060(void)" not in text)
    out = capsys.readouterr().out
    assert rc == 1
    assert "REVERTED (not MATCH or not building): func_80100060" in out
    assert "void func_80100000(u8 *arg0)" in (tree / "src/ovl/st99/text.c").read_text()


def test_survivor_is_rechecked_against_the_final_object(tree, capsys):
    """A function that matches while 80100020 is converted but not once 80100020 is taken out is rejected too."""
    def matches(root, f, u):
        text = (tree / "src/ovl/st99/text.c").read_text()
        if f == "func_80100020":
            return False
        if f == "func_80100040":  # only matches while 80100020 is still C
            return "void func_80100020(u8 *arg0)" in text
        return True
    rc, built = run(tree, matches, argv=["--per-unit", "5"])
    out = capsys.readouterr().out
    assert rc == 1
    assert "REVERTED (not MATCH or not building): func_80100020, func_80100040" in out
    assert "2 converted: func_80100000, func_80100060" in out
    text = (tree / "src/ovl/st99/text.c").read_text()
    assert 'INCLUDE_ASM("%s", func_80100040);' % FOLDER in text
    assert built[-1] == text


def test_all_rejected_leaves_the_original(tree):
    before = (tree / "src/ovl/st99/text.c").read_text()
    rc, built = run(tree, lambda root, f, u: False, argv=["--per-unit", "5"])
    assert rc == 1
    assert (tree / "src/ovl/st99/text.c").read_text() == before and built[-1] == before


def test_unknown_unit(tree):
    assert wrappers.main(["--unit", "nope"], root=tree) == 2


def test_unit_scoped_entry(tree, capsys):
    (tree / "config/wrapper_sigs.yaml").write_text(
        'callees:\n  "st99/text:func_80099999": {ret: void, args: ["void *"], source: t}\n'
        '  "st98/text:Pool_defer_class20_free": {ret: s32, args: [], source: t}\n'
        "  Pool_defer_class20_free: {ret: void, args: [\"u8 *\"], source: t}\n")
    sigs = wrappers.load_sigs(tree)
    assert wrappers.lookup(sigs, "st99/text", "func_80099999")["args"] == ["void *"]
    assert wrappers.lookup(sigs, "st98/text", "func_80099999") is None
    assert wrappers.lookup(sigs, "st98/text", "Pool_defer_class20_free")["ret"] == "s32"  # the scoped entry wins
    assert wrappers.lookup(sigs, "st99/text", "Pool_defer_class20_free")["ret"] == "void"
    rc, _ = run(tree, lambda root, f, u: True, argv=["--per-unit", "9"])
    text = (tree / "src/ovl/st99/text.c").read_text()
    assert "void func_80100080(void *arg0) {\n    func_80099999(arg0);\n}\n" in text
    assert "void func_80099999(void *arg0);\n" in text


def test_constant_argument_and_return_zero_shapes():
    s = wrapper_s("f", "func_8001DA8C", delay=" addiu      $a0, $zero, 0x1FF", ret0=True)
    assert wrappers.wrapper_info(s) == ("func_8001DA8C", {0: "0x1FF"}, True)
    assert wrappers.wrapper_info(wrapper_s("f", "g", delay=" addiu      $a1, $zero, 0x2")) == ("g", {1: "0x2"}, False)
    assert wrappers.wrapper_info(wrapper_s("f", "g", delay=" addiu      $a1, $a1, 0x2")) is None
    assert wrappers.wrapper_info(wrapper_s("f", "g", delay=" addiu      $t0, $zero, 0x2")) is None
    sig1 = {"ret": "void", "args": ["s32"]}
    sig2 = {"ret": "s32", "args": ["s32", "s32"]}
    assert wrappers.wrapper_c("f", "g", sig1, {0: "0x1FF"}, True) == \
        "s32 f(void) {\n    g(0x1FF);\n    return 0;\n}\n"
    assert wrappers.wrapper_c("f", "g", sig2, {1: "0x2"}) == "s32 f(s32 arg0) {\n    return g(arg0, 0x2);\n}\n"
    assert wrappers.wrapper_c("f", "g", sig2, {0: "1"}) == "s32 f(s32 arg0, s32 arg1) {\n    return g(1, arg1);\n}\n"


def test_constant_wrappers_end_to_end(tree):
    d = tree / FOLDER
    (d / "func_80100080.s").write_text(wrapper_s("func_80100080", "Pool_defer_class20_free", delay=" addiu      $a1, $zero, 0x1"))
    (tree / "config/wrapper_sigs.yaml").write_text(
        'callees:\n  Pool_defer_class20_free: {ret: void, args: ["s32", "s32"], source: t}\n')
    rc, _ = run(tree, lambda root, f, u: True, argv=["--per-unit", "9"])
    assert rc == 0
    text = (tree / "src/ovl/st99/text.c").read_text()
    assert "void func_80100080(s32 arg0) {\n    Pool_defer_class20_free(arg0, 0x1);\n}\n" in text


PAYLOAD = "Error: SECRET_ASM_PAYLOAD addiu $sp, $sp, -0x18 /tmp/x.s:12"


@pytest.mark.parametrize("build_ok", [
    lambda text: False,                                                  # nothing builds
    lambda text: "Pool_defer_class20_free(arg0);" not in text or "func_80032000" not in text,  # builds alone, not together
])
def test_build_failure_message_has_no_compiler_text(tree, capsys, build_ok):
    def build(root, obj):
        text = (Path(root) / "src/ovl/st99/text.c").read_text()
        return build_ok(text), PAYLOAD

    rc = wrappers.main(["--per-unit", "5"], root=tree, build=build, matches=lambda root, f, u: True)
    cap = capsys.readouterr()
    assert rc == 2
    assert "SECRET_ASM_PAYLOAD" not in cap.out + cap.err
    err = cap.err
    assert "st99/text" in err and "src/ovl/st99/text.c" in err and "func_8010000" in err
    assert "build/wrappers/st99_text.log" in err
    assert PAYLOAD in (tree / "build/wrappers/st99_text.log").read_text()  # kept for the human
    assert len(err) < 600


def test_many_function_names_are_bounded():
    assert wrappers.names(f"f{i}" for i in range(25)).endswith("and 15 more")
    assert wrappers.names(["a", "b"]) == "a, b"
