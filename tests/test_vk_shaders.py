"""Compare configure_pc.py and configure_win.py Ninja edges with the consumers in src/pc/gpu/vk/ and src/pc/gpuvk/."""
import io
from pathlib import Path
import re
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc/win"))
import configure_win  # noqa: E402
import vk_sdk  # noqa: E402

cp = configure_win.cp
# A shader's variants: the prefix of the generated header, and the define its source must read.
VARIANTS = {"depth_": "DEPTH_PICTURE", "velocity_": "VELOCITY_PICTURE", "reactive_": "REACTIVE_PICTURE"}
# Every folder compiled with the generated headers on its include path, and the platforms that build it.
FOLDERS = {"src/pc/gpu/vk": ("pc", "win"), "src/pc/gpuvk": ("pc",)}


def includes(*folders):
    # Literal header names only. Fail on an unfamiliar spelling instead of dropping a consumer.
    found = set()
    for path in (p for folder in folders for p in folder.rglob("*")):
        if path.suffix not in (".c", ".h", ".inc", ".cpp"):
            continue
        for line in path.read_text().replace("\\\n", "").splitlines():
            if ".spv.h" in line:
                match = re.fullmatch(r'\s*#\s*include\s*(?:"(\w+\.spv\.h)"|<(\w+\.spv\.h)>)\s*(?://.*|/\*.*\*/)?', line)
                assert match, (path, line)
                found.add(match[1] or match[2])
    assert found, folders
    return found


@pytest.mark.parametrize("platform", ["pc", "win"])
def test_shader_headers(platform, monkeypatch):
    """Observe the actual Writer calls, including order-only dependencies. No SDK, compiler or disc."""
    b = f"build/{platform}"
    headers = includes(*(ROOT / folder for folder in FOLDERS))
    expected = {}
    for name in headers:
        stem = name.removesuffix(".spv.h")
        prefix = next((p for p in VARIANTS if stem.startswith(p + "prim_")), "")     # reactive.frag is a shader of its own
        source = ".".join(stem.removeprefix(prefix).rsplit("_", 1))
        path = "src/pc/gpu/vk/shaders/" + source
        assert (ROOT / path).is_file(), path
        variables = {"vn": stem + "_spv"}
        if prefix:
            reads = rf"^#(ifdef {VARIANTS[prefix]}|(if|elif) defined\({VARIANTS[prefix]}\))$"
            assert re.search(reads, (ROOT / path).read_text(), re.M), (path, VARIANTS[prefix])
            variables["defines"] = "-D" + VARIANTS[prefix]
        expected[f"{b}/vk/{name}"] = (path, variables)

    writer = cp.ninja_syntax.Writer
    build, rule = writer.build, writer.rule
    shaders, rules, consumers = {}, [], []

    def record_rule(self, name, command, **kwargs):
        if name == "glsl":
            rules.append(command)
        return rule(self, name, command, **kwargs)

    def record_build(self, outputs, rule, inputs=None, **kwargs):
        if rule == "glsl":
            assert outputs not in shaders, outputs
            shaders[outputs] = (inputs, kwargs.get("variables"))
        if rule == "cc" and str(inputs).startswith(tuple(folder + "/" for folder in FOLDERS)):
            consumers.append((inputs, kwargs.get("order_only")))
        return build(self, outputs, rule, inputs, **kwargs)

    monkeypatch.setattr(writer, "rule", record_rule)
    monkeypatch.setattr(writer, "build", record_build)
    monkeypatch.setenv("MML_VK", "1")
    monkeypatch.setenv("MML_VK_SDK", "/sdk")
    monkeypatch.setattr(vk_sdk, "missing", lambda sdk, entries: [])
    monkeypatch.delenv("MML_FSR", raising=False)
    args = (lambda rel: [], "build/us/main.elf", io.StringIO())
    if platform == "pc":
        cp.generate(ROOT, b, *args)
    else:
        configure_win.generate(ROOT, b, "bin/mingw-w64", *args)
    assert shaders == expected
    assert rules == ["/sdk/bin/glslang -V --quiet $defines --vn $vn -o $out $in"]
    for folder, platforms in FOLDERS.items():
        assert any(source.startswith(folder + "/") for source, _ in consumers) == (platform in platforms), folder
    for source, deps in consumers:
        assert expected.keys() <= set(deps or []), source


@pytest.mark.parametrize("line", ['#include "new.spv.h"', ' # include <new.spv.h> // variant', '#include "new.\\\nspv.h"'])
def test_literal_includes(tmp_path, line):
    (tmp_path / "test.h").write_text(line)
    assert includes(tmp_path) == {"new.spv.h"}


@pytest.mark.parametrize("line", ["", '#include "new.spv.h', '#include <new.spv.h"', '#include "path/new.spv.h"'])
def test_unknown_or_empty_input(tmp_path, line):
    (tmp_path / "test.c").write_text(line)
    with pytest.raises(AssertionError):
        includes(tmp_path)


def test_every_folder_is_read(tmp_path):
    for name in ("one", "two"):
        (tmp_path / name).mkdir()
        (tmp_path / name / "test.c").write_text(f'#include "{name}.spv.h"\n')
    assert includes(tmp_path / "one", tmp_path / "two") == {"one.spv.h", "two.spv.h"}
