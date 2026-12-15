"""Tests for include/entryalias.h, PS1_ENTRY_ALIAS ([M42], docs/dualentry-survey.md): a scratch translation unit through each arm.
PS1: the real pipeline of an overlay unit (cpp | cc1 | maspsx | as); the alias is a global FUNC symbol of its own size at owner + offset
and the object's text is the same with and without the line. PC: host gcc; STOP reaches the stale-tail hook with the file and the
name, FORWARD runs the target with the caller's arguments. Made-up C only (no game data, docs/legal.md)."""
import re
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT))
import configure  # noqa: E402

OWNER = """
int owner_fn(int *p, int n) {
    int i, sum = 0;
    for (i = 0; i < n; i++) {
        sum += p[i] * 3;
    }
    return sum;
}
"""
PS1_SRC = '#include "entryalias.h"\nvoid tail_fn(int, int);\n' + OWNER + "%s\n"
ALIAS = "PS1_ENTRY_ALIAS(tail_fn, owner_fn, 8, 12, STOP);"


def ps1_stages():
    compilers = configure.load_yaml(ROOT / "config/compilers.yaml")
    comp = configure.unit_compiler(compilers, "overlays")
    return configure.cc_stages(comp, comp["g"])


def ps1_object(tmp_path, body, name):
    """Compiles `body` as st13's files are compiled; returns (object path, the preprocessed text)."""
    cpp, cc1, maspsx, assembler = ps1_stages()
    if not (ROOT / cc1[0]).is_file() or not (ROOT / configure.MASPSX).is_file():
        pytest.skip("PS1 compiler or maspsx not installed (make setup)")
    src = tmp_path / f"{name}.c"
    src.write_text(body)
    obj = tmp_path / f"{name}.o"
    pre = subprocess.run([*cpp, str(src)], cwd=ROOT, capture_output=True, text=True, check=True).stdout
    asm = subprocess.run(cc1, cwd=ROOT, input=pre, capture_output=True, text=True, check=True).stdout
    asm = subprocess.run(maspsx, cwd=ROOT, input=asm, capture_output=True, text=True, check=True).stdout
    subprocess.run([*assembler, "-o", str(obj)], cwd=ROOT, input=asm, capture_output=True, text=True, check=True)
    return obj, pre


def symbols(obj):
    """name -> (value, size, flags, section) from objdump -t."""
    out = subprocess.run([f"{configure.TOOLS}objdump", "-t", str(obj)], capture_output=True, text=True, check=True).stdout
    syms = {}
    for line in out.splitlines():
        m = re.match(r"([0-9a-f]{8}) (.{7}) (\S+)\s+([0-9a-f]{8}) (\S+)$", line)
        if m:
            syms[m.group(5)] = (int(m.group(1), 16), int(m.group(4), 16), m.group(2), m.group(3))
    return syms


def text_bytes(obj, tmp_path):
    out = tmp_path / (obj.name + ".text")
    subprocess.run([f"{configure.TOOLS}objcopy", "-O", "binary", "-j", ".text", str(obj), str(out)], check=True)
    return out.read_bytes()


def test_ps1_alias_is_a_sized_function_symbol_at_owner_plus_offset(tmp_path):
    obj, pre = ps1_object(tmp_path, PS1_SRC % ALIAS, "with")
    syms = symbols(obj)
    owner, tail = syms["owner_fn"], syms["tail_fn"]
    assert tail[0] == owner[0] + 8
    assert tail[1] == 12                                # its own size, not the owner's
    assert "g" in tail[2] and "F" in tail[2]            # global, STT_FUNC
    assert tail[3] == owner[3] == ".text"               # a section symbol, not ABS
    assert '"mml-entry-alias tail_fn owner_fn 8 12 STOP"' in pre


def test_ps1_alias_adds_no_bytes(tmp_path):
    with_alias, _ = ps1_object(tmp_path, PS1_SRC % ALIAS, "with")
    without, _ = ps1_object(tmp_path, PS1_SRC % "", "without")
    assert text_bytes(with_alias, tmp_path) == text_bytes(without, tmp_path)
    assert "tail_fn" not in symbols(without)


def test_ps1_marker_carries_the_forward_target(tmp_path):
    _, pre = ps1_object(tmp_path, PS1_SRC % "PS1_ENTRY_ALIAS(tail_fn, owner_fn, 8, 12, FORWARD(owner_fn));", "fwd")
    assert '"mml-entry-alias tail_fn owner_fn 8 12 FORWARD(owner_fn)"' in pre


@pytest.mark.parametrize("define", ["M2CTX", "PERMUTER"])
def test_expands_to_nothing_for_m2c_and_the_permuter(tmp_path, define):
    src = tmp_path / "ctx.c"
    src.write_text('#include "entryalias.h"\nint before;\n' + ALIAS + "\nint after;\n")
    out = subprocess.run(["gcc", "-E", "-P", f"-D{define}", "-I", str(ROOT / "include"), str(src)], capture_output=True, text=True,
                         check=True).stdout
    assert out.split() == "int before; ; int after;".split()


PC_SRC = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "entryalias.h"

void pc_hook_stale_tail_entry(const char *file, const char *name) {
    printf("stop %s %s\n", strrchr(file, '/') + 1, name);
    exit(42);
}

void tail_fn(int zero, int kind, int count, void *pos);     /* the entry's prototype: four arguments */
int face_entry(int *p, int n);
""" + OWNER + r"""
static int target_calls;
int face_body(int *p, int n) {
    target_calls++;
    return owner_fn(p, n) + 1000;
}
PS1_ENTRY_ALIAS(tail_fn, owner_fn, 8, 12, STOP);
PS1_ENTRY_ALIAS(face_entry, owner_fn, 28, 192, FORWARD(face_body));

int main(int argc, char **argv) {
    (void)argv;
    int v[3] = {1, 2, 3};
    int got = face_entry(v, 3);
    /* volatile: clang on Mach-O does not know the assembler alias, and would fold the comparison of two distinct function symbols */
    void *volatile entry_addr = (void *)face_entry;
    void *volatile body_addr = (void *)face_body;

    printf("forward %d calls %d same %d\n", got, target_calls, entry_addr == body_addr);
    fflush(stdout);
    if (argc > 1) {
        tail_fn(0, 5, 1, v);
        printf("returned\n");
    }
    return 0;
}
"""


def pc_program(tmp_path, extra=()):
    if shutil.which("gcc") is None:
        pytest.skip("no host gcc")
    src = tmp_path / "pcalias.c"
    src.write_text(PC_SRC)
    exe = tmp_path / "pcalias"
    r = subprocess.run(["gcc", "-m64", "-std=gnu17", "-O2", "-DVERSION_PC", "-DNON_MATCHING", "-Wall", "-Wextra", "-Werror", *extra,
                        "-I", str(ROOT / "include"), str(src), "-o", str(exe)], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    assert r.stderr == ""                                # no warning either: the alias-type one is silenced in the macro
    return exe


def test_pc_forward_calls_the_target_with_the_callers_arguments(tmp_path):
    r = subprocess.run([str(pc_program(tmp_path))], capture_output=True, text=True)
    assert r.returncode == 0
    assert r.stdout == "forward 1018 calls 1 same 1\n"   # (1+2+3)*3 + 1000, through face_body once


def test_pc_stop_reaches_the_stale_tail_hook_and_never_returns(tmp_path):
    r = subprocess.run([str(pc_program(tmp_path)), "stop"], capture_output=True, text=True)
    assert r.returncode == 42
    assert r.stdout.splitlines()[-1] == "stop pcalias.c tail_fn"
    assert "returned" not in r.stdout


def test_pc_arms_are_clean_under_the_sanitizers(tmp_path):
    exe = pc_program(tmp_path, ["-fsanitize=address,undefined", "-fno-sanitize-recover=all"])
    r = subprocess.run([str(exe), "stop"], capture_output=True, text=True)
    assert r.returncode == 42 and r.stderr == ""
