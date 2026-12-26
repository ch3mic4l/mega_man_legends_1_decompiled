"""tools/pc/vk_inputs.py (m7-gatevk20afix1): which files an input of the Vulkan step reads, from text and from what a run recorded.
Tmp trees and written-out records only; the last test asks the machine's own gcc for its list."""
import json
from pathlib import Path
import shutil
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import vk_inputs as vi  # noqa: E402


def tree(root, files):
    for rel, text in files.items():
        (root / rel).parent.mkdir(parents=True, exist_ok=True)
        (root / rel).write_text(text)
    return root


@pytest.mark.parametrize("line", ['#include "h.h"', "#include <h.h>", '  #\tinclude   "h.h" /* why */', '#include"h.h"', '#include_next "h.h"', '#import "h.h"',
                                  '#embed "h.h"', '#include \\\n "h.h"', '#include \\\r\n "h.h"', '#include "../include/h.h"', '#include "./h.h"',
                                  '#if 0\n#include "h.h"\n#endif', '#/**/include "h.h"', '/* why */ #include <h.h>', '%:include "h.h"',
                                  '/* two\n * lines **/ # /* a */ include /* b */ "h.h" // c', '\f%: include <h.h>'])
def test_each_form_of_an_include_line_is_followed(tmp_path, line):
    tree(tmp_path, {"src/a.c": line + "\n", "include/h.h": "", "include/other.h": ""})
    assert vi.closure(tmp_path, ["src/a.c"], []) == {"src/a.c", "include/h.h"}


def test_a_name_is_every_file_it_could_mean_and_a_cycle_ends(tmp_path):
    tree(tmp_path, {"tests/a.c": '#include "x/h.h"\n', "include/x/h.h": '#include "x/h.h"\n', "src/pc/x/h.h": "", "src/pc/y/h.h": "", "src/x_h.h": ""})
    assert vi.closure(tmp_path, ["tests/a.c", "tests/gone.c"], []) == {"tests/a.c", "include/x/h.h", "src/pc/x/h.h"}


@pytest.mark.parametrize("line", ["#include HEADER", "#include HEADER(x)", '#include "cut', "#include"])
def test_an_include_that_names_no_file_is_opaque(tmp_path, line):
    tree(tmp_path, {"tests/a.c": '#include "b.h"\n', "tests/b.h": line + "\n"})
    with pytest.raises(vi.Opaque, match="tests/b.h: .* names no file"):
        vi.closure(tmp_path, ["tests/a.c"], [])


@pytest.mark.parametrize("line", ["import help_a", "import os, help_a as h", "from help_a import x", "def f():\n    import help_a", "from tools.pc import help_a",
                                  "import help_a.sub", "try:\n    import help_a\nexcept ImportError:\n    pass"])
def test_each_form_of_an_import_is_followed(tmp_path, line):
    tree(tmp_path, {"tests/test_a.py": line + "\n", "tools/pc/help_a.py": "import help_b\n", "tests/help_b.py": "", "tools/help_c.py": ""})
    assert vi.closure(tmp_path, [], ["tests/test_a.py"]) == {"tests/test_a.py", "tools/pc/help_a.py", "tests/help_b.py"}


def test_a_package_is_followed_and_python_that_does_not_parse_is_opaque(tmp_path):
    tree(tmp_path, {"tests/test_a.py": "import pack\n", "tools/pack/__init__.py": ""})
    assert "tools/pack/__init__.py" in vi.closure(tmp_path, [], ["tests/test_a.py"])
    tree(tmp_path, {"tools/pack/__init__.py": "def (:\n"})
    with pytest.raises(vi.Opaque, match="tools/pack/__init__.py is no Python"):
        vi.closure(tmp_path, [], ["tests/test_a.py"])


@pytest.mark.parametrize("line, want", [
    ('T = "tests/data/t.txt"', "tests/data/t.txt"), ('T = ROOT / "tests" / "data" / "t.txt"', "tests/data/t.txt"), ('T = HERE / "data/t.txt"', "tests/data/t.txt"),
    ('T = (ROOT / "tests/data").glob("*")', "tests/data/t.txt"), ('T = f"{ROOT}/tests/data/t.txt"', "tests/data/t.txt"),
    ('T = ROOT / "config/data.yaml"', "config/data.yaml"), ('T = "config/gone.yaml"', None),
    ('run(["python", "tools/gen.py"])', "tools/gen.py"), ('T = "tests/data/gone.txt"', None), ('T = "t.text"', None), ('def f():\n    "tests/data/t.txt"', None),
    ("# tests/data/t.txt", None)])
def test_a_file_that_a_helper_names_in_a_string_is_an_input(tmp_path, line, want):
    """The step's own run found the case: tests/fsr1's table, named by a module a Vulkan test imports, not by the test itself."""
    tree(tmp_path, {"tests/test_a.py": "def f():\n    from help_a import x\n", "tests/help_a.py": line + "\n", "tests/data/t.txt": "1\n",
                    "config/data.yaml": "1\n", "tests/other.txt": "", "tools/gen.py": "import gen_b\n", "tools/gen_b.py": "", "tools/other.py": ""})
    got = vi.closure(tmp_path, [], ["tests/test_a.py"]) - {"tests/test_a.py", "tests/help_a.py"}
    assert got == ({want} if want else set()) | ({"tools/gen_b.py"} if want == "tools/gen.py" else set())


def test_a_source_that_a_helper_names_is_followed_and_game_c_that_a_tool_names_is_not_read(tmp_path):
    tree(tmp_path, {"tests/test_a.py": 'S = "src/main/a.c"\n', "src/main/a.c": '#include "a.h"\n', "include/a.h": "", "src/main/b.c": "", "src/pc/c.c": "",
                    "tools/root.py": 'S = ["src/main/b.c", "src/pc/c.c"]\nimport deep\n', "tools/deep.py": 'S = "tests/t.txt"\n', "tests/t.txt": ""})
    got = vi.closure(tmp_path, [], ["tests/test_a.py", "tools/root.py"])
    assert got == {"tests/test_a.py", "src/main/a.c", "include/a.h", "tools/root.py", "src/pc/c.c", "tools/deep.py"}


def test_a_submodules_files_are_no_part_of_the_tree(tmp_path):
    tree(tmp_path, {"tools/sub/.git": "gitdir: x\n", "tools/sub/h.h": "", "tests/__pycache__/h.h": "", "include/h.h": ""})
    assert vi.tree_files(tmp_path) == ["include/h.h"]


def test_make_rules():
    text = "a.o: tests/a.c include/b.h \\\n include/with\\ space.h\n\nb.o: x.c\n"
    assert vi.make_rules(text) == [("a.o", ["tests/a.c", "include/b.h", "include/with space.h"]), ("b.o", ["x.c"])]
    for bad in ("gcc: error: no input\nx", "two words: a.c", "nothing"):
        with pytest.raises(ValueError):
            vi.make_rules(bad)


def test_ninja_deps():
    good = "a.o: #deps 2, deps mtime 5 (VALID)\n    a.c\n    b.h\n\nold.o: deps not found\nc.o: #deps 0, deps mtime 5 (VALID)\n\n"
    assert vi.ninja_deps(good) == ({"a.o": ["a.c", "b.h"], "c.o": []}, {}) and vi.ninja_deps("") == ({}, {})
    assert vi.ninja_deps(good.replace("5 (VALID)\n    a", "5 (STALE)\n    a")) == ({"c.o": []}, {"a.o": ["a.c", "b.h"]})
    for bad in (good.replace("VALID", "ODD"), good.replace("#deps 2", "#deps 3"), "ninja: error: x\n", "a.o: #deps 2, deps mtime 5 (VALID)\n    a.c\n"):
        with pytest.raises(ValueError):
            vi.ninja_deps(bad)


def test_what_lies_in_the_checkout(tmp_path):
    inside = lambda p, cwd=None: vi.in_checkout(p, tmp_path, cwd)  # noqa: E731
    assert inside("tests/a.h") == inside(tmp_path / "tests/a.h") == inside("../tests/a.h", tmp_path / "src") == "tests/a.h"
    for out in ("/usr/include/x.h", "../x.h", "build/pc/gen.h", ".venv/lib/x.py", "tests/__pycache__/a.pyc", "objdiff.json", "."):
        assert inside(out) is None
    assert vi.unselected({"b": "x", "a": "y"}, lambda f: f == "a") == {"b": "x"}


@pytest.mark.skipif(not shutil.which("gcc"), reason="no gcc")
def test_the_closure_holds_all_that_gcc_itself_lists(tmp_path):
    tree(tmp_path, {"tests/a.c": '#include "one.h"\n#include <two.h>\n#/**/include "four.h"\n/* a\n */ #include "five.h"\n%:include "six.h"\nint main(void) { return two; }\n', "tests/one.h": '#include "sub/three.h"\n',
                    "tests/sub/three.h": "", "tests/four.h": "", "tests/five.h": "", "tests/six.h": "", "include/two.h": "#define two 0\n", "src/b.c": '#include "two.h"\nint b;\n'})
    subprocess.run(["gcc", "-Iinclude", "tests/a.c", "src/b.c", "-o", "out"], cwd=tmp_path, check=True,
                   env={"PATH": "/usr/bin:/bin", "DEPENDENCIES_OUTPUT": str(tmp_path / "deps")})
    rules = vi.make_rules((tmp_path / "deps").read_text())
    assert [inputs[0] for _t, inputs in rules] == ["tests/a.c", "src/b.c"]         # one rule per source, also of a line with two
    listed = {rel for _t, inputs in rules for p in inputs if (rel := vi.in_checkout(p, tmp_path))}
    assert listed == vi.closure(tmp_path, ["tests/a.c", "src/b.c"], []) and len(listed) == 8


@pytest.mark.parametrize("end, rc", [("", 0), ("sys.exit(3)", 3), ("raise ValueError('x')", 1)])
def test_a_recorded_script_runs_as_itself_and_its_files_are_listed(tmp_path, end, rc):
    tree(tmp_path, {"tools/s.py": "import sys, helper\nassert __name__ == '__main__' and sys.argv[1:] == ['a', '-b']\nopen('config/t.yaml').read()\n"
                                  "open('out.txt', 'w').write('x')\n" + end + "\n", "tools/helper.py": "", "tools/unused.py": "", "config/t.yaml": ""})
    p = subprocess.run([sys.executable, str(ROOT / "tools/pc/vk_inputs.py"), "list.json", "tools/s.py", "a", "-b"], cwd=tmp_path, capture_output=True, text=True)
    assert p.returncode == rc, p.stderr
    listed = {rel for f in json.loads((tmp_path / "list.json").read_text()) if (rel := vi.in_checkout(f, tmp_path))}
    assert listed == {"tools/s.py", "tools/helper.py", "config/t.yaml"}
    assert subprocess.run([sys.executable, str(ROOT / "tools/pc/vk_inputs.py"), "x"], capture_output=True).returncode == 1
