"""The kept form of AMD's finished kit (tools/pc/fsr_kept.py, m7-gatevk20afix1), how the step `vk compile` takes it, and how the gate
and the merge check name it. The synthetic kit and the stand-in programs of tests/test_fsr_sdk.py only: nothing of AMD's, no
download, no Vulkan, no game data."""
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
for sub in ("tools/pc", "tools/mjs", "tools/orch", "tests"):
    sys.path.insert(0, str(ROOT / sub))
import fsr_kept  # noqa: E402
import fsr_sdk  # noqa: E402
import gate  # noqa: E402
import vk_compile as vc  # noqa: E402
import vk_sdk  # noqa: E402
from test_fsr_sdk import K, ground, ident_of  # noqa: E402,F401  (ground: a fetched synthetic kit and stand-in compilers)

SUMS = vk_sdk.KEPT_SUMS


@pytest.fixture
def built(ground):  # noqa: F811
    """The complete folder of the synthetic kit: (folder, identity, tmp folder)."""
    dest, vk, tmp = ground
    fsr_sdk.build(dest, vk, ground.ident, "linux", 4)
    assert fsr_sdk.missing(dest, ground.ident, "linux") == []
    return dest, ground.ident, tmp


def test_a_kept_kit_restores_a_complete_folder(built):
    dest, ident, tmp = built
    kept = fsr_kept.keep(dest, ident, tmp / "store")
    assert kept.name == "tools-fsrkit-" + ident["key"] and fsr_kept.NAME.fullmatch(kept.name)
    assert fsr_kept.keep(dest, ident, tmp / "store") == kept                             # written once, then checked and left
    fresh = tmp / "fresh"
    fsr_kept.restore(kept, fresh, ident)
    assert fsr_sdk.missing(fresh, ident, "linux") == []
    assert (fresh / f"src/kit/{K}/api/include/ffx_api.h").is_file()                       # the headers fsr_link_test.cpp is compiled with
    assert (fresh / "licenses/miniz/LICENSE").is_file() and (fresh / "licenses/FidelityFX-SDK/MIT.txt").is_file()
    assert not (fresh / "archives").exists() and not (fresh / "obj").exists() and not list(kept.rglob("*.tar.gz"))
    library = fsr_sdk.built_files(fresh, "linux")["library"]
    assert library.read_bytes() == fsr_sdk.built_files(dest, "linux")["library"].read_bytes()


def resum(kept):
    (kept / SUMS).write_text(vk_sdk.kept_sums(kept))


def break_kept(kept, how):
    library, header = fsr_sdk.built_files(kept, "linux")["library"], kept / f"src/kit/{K}/api/include/ffx_api.h"
    if how.startswith("changed library"):
        library.write_bytes(library.read_bytes() + b"x")
    elif how.startswith("missing library"):
        library.unlink()
    elif how.startswith("no record"):
        (kept / "built-linux.json").unlink()
    elif how.startswith("unlisted source"):
        (kept / f"src/kit/{K}/api/include/binary_only.h").write_text("/* not on the list */\n")
    elif how.startswith("stray file"):
        (kept / "bin/stray").write_text("x")
    elif how.startswith("other licence"):
        doc = kept / "licenses/FidelityFX-SDK/license.md"
        doc.write_text(doc.read_text().replace("free of charge", "for a fee"))
    elif how == "changed header":
        header.write_text("/* other */\n")
    elif how == "no sums":
        (kept / SUMS).unlink()
    elif how == "a link":
        header.unlink()
        header.symlink_to(library)
    if how.endswith("sums rewritten"):
        resum(kept)


@pytest.mark.parametrize("how, says", [
    ("changed library", f"differ from its {SUMS}"), ("missing library", f"differ from its {SUMS}"), ("changed header", f"differ from its {SUMS}"),
    ("stray file", f"differ from its {SUMS}"), ("no sums", "cannot be read"), ("a link", "is no plain file or folder"),
    ("changed library, sums rewritten", "is no finished kit of this checkout: lib/linux/"),
    ("missing library, sums rewritten", "is no finished kit of this checkout: lib/linux/"),
    ("no record, sums rewritten", "is no finished kit of this checkout: built-linux.json"),
    ("other licence, sums rewritten", "is no finished kit of this checkout: licenses/FidelityFX-SDK/license.md"),
    ("unlisted source, sums rewritten", "binary_only.h is not on the kit's MIT list"),
    ("stray file, sums rewritten", "a file no record, source or licence folder accounts for"),
])
def test_a_damaged_kept_kit_is_refused_and_changes_nothing(built, how, says):
    dest, ident, tmp = built
    kept = fsr_kept.keep(dest, ident, tmp / "store")
    break_kept(kept, how)
    with pytest.raises(vk_sdk.Problem, match=re.escape(says)):
        fsr_kept.restore(kept, tmp / "fresh", ident)
    assert not (tmp / "fresh").exists()


def test_a_kept_kit_of_another_identity_or_none_at_all_is_refused(built, ground):  # noqa: F811
    dest, ident, tmp = built
    kept = fsr_kept.keep(dest, ident, tmp / "store")
    other = ident_of(ground.entries, own={"fsr_sdk.py": "9" * 64})
    assert fsr_kept.kept_name(other) != kept.name
    with pytest.raises(vk_sdk.Problem, match="of another script, shim set, edit, pin or setting"):
        fsr_kept.restore(kept, tmp / "fresh", other)
    with pytest.raises(vk_sdk.Problem, match="is no folder"):
        fsr_kept.restore(tmp / "store/none", tmp / "fresh", ident)


def test_keep_needs_a_complete_folder(ground):  # noqa: F811
    dest, _vk, tmp = ground
    with pytest.raises(vk_sdk.Problem, match="is incomplete") as e:
        fsr_kept.keep(dest, ground.ident, tmp / "store")
    assert e.value.code == 3 and not (tmp / "store").exists()


# --------------------------------------------------------------------------------------------------------------- the step

def step_env(monkeypatch, tmp, ident, **env):
    monkeypatch.setattr(fsr_kept, "this_identity", lambda: ident)
    return {"MML_FSR_SDK": str(tmp / "job-fsr"), "HOME": str(tmp), **env}


def no_network(monkeypatch):
    def refuse(*_a, **_k):
        raise vk_sdk.Problem("fidelityfx-sdk: download failed (no network)")
    monkeypatch.setattr(vk_sdk, "obtain", refuse)


def test_the_step_takes_a_complete_folder_then_a_kept_kit_without_a_network(built, monkeypatch):
    dest, ident, tmp = built
    no_network(monkeypatch)
    f = vc.Findings()
    assert vc.fsr_kit(f, 4, tmp / "vk", step_env(monkeypatch, tmp, ident, MML_FSR_SDK=str(dest))) == dest and not f.items
    kept = fsr_kept.keep(dest, ident, tmp / "store")
    assert vc.fsr_kit(f, 4, tmp / "vk", step_env(monkeypatch, tmp, ident, MML_FSR_KIT=str(kept))) == tmp / "job-fsr" and not f.items
    env = step_env(monkeypatch, tmp, ident, MML_FSR_SDK=str(tmp / "job2"), MML_FSR_KIT_NAME=kept.name, GAME_WORK=str(tmp / "store"))
    assert vc.fsr_kit(f, 4, tmp / "vk", env) == tmp / "job2" and not f.items


@pytest.mark.parametrize("env, says", [
    ({}, "no kept kit (MML_FSR_KIT and MML_FSR_KIT_NAME are not set); download and build failed (fidelityfx-sdk: download failed (no network))"),
    ({"MML_FSR_KIT": "/no/such/kit"}, "the kept kit /no/such/kit was refused (/no/such/kit is no folder)"),
    ({"MML_FSR_KIT_NAME": "tools-vkkit-0123456789abcdef", "GAME_WORK": "/tmp"}, "names no kept kit of this job"),
    ({"MML_FSR_KIT": "DAMAGED"}, f"differ from its {SUMS}"),
])
def test_a_missing_or_damaged_kit_without_a_network_is_red_in_one_sentence(built, monkeypatch, env, says):
    dest, ident, tmp = built
    kept = fsr_kept.keep(dest, ident, tmp / "store")
    break_kept(kept, "changed library")
    no_network(monkeypatch)
    env = {k: str(kept) if v == "DAMAGED" else v for k, v in env.items()}
    f = vc.Findings()
    assert vc.fsr_kit(f, 4, tmp / "vk", step_env(monkeypatch, tmp, ident, **env)) is None
    assert len(f.items) == 1 and "\n" not in f.items[0] and says in f.items[0] and f.items[0].startswith("fsr kit: no FSR kit: "), f.items


def test_a_refused_kit_is_said_and_built_from_the_pinned_archives(built, ground, monkeypatch, capsys):  # noqa: F811
    dest, ident, tmp = built
    kept = fsr_kept.keep(dest, ident, tmp / "store")
    break_kept(kept, "changed library")
    monkeypatch.setattr(fsr_sdk, "lock_entries", lambda: ground.entries)
    monkeypatch.setattr(vk_sdk, "lock_entries", lambda: {})
    real = vk_sdk.obtain
    monkeypatch.setattr(vk_sdk, "obtain", lambda tool, to, archives=None: real(tool, to, ground.arch))
    f = vc.Findings()
    got = vc.fsr_kit(f, 4, ground[1], step_env(monkeypatch, tmp, ident, MML_FSR_KIT=str(kept)))
    assert not f.items and got == tmp / "job-fsr" and fsr_sdk.missing(got, ident, "linux") == []
    out = capsys.readouterr().out
    assert "downloaded and built" in out and "was refused" in out


def test_a_build_that_leaves_the_folder_incomplete_is_red(built, monkeypatch):
    _dest, ident, tmp = built
    monkeypatch.setattr(fsr_kept, "build", lambda *_a: None)
    f = vc.Findings()
    assert vc.fsr_kit(f, 4, tmp / "vk", step_env(monkeypatch, tmp, ident)) is None and "is incomplete after its build" in f.items[0]


# ------------------------------------------------------------------------------------- the name, the gate, the merge check

def script_tree(root, body):
    (root / "tools/pc").mkdir(parents=True)
    (root / fsr_kept.SCRIPT).write_text(body)
    return root


def test_the_trees_own_script_names_the_kit(tmp_path):
    store, name = tmp_path / "store", "tools-fsrkit-0123456789abcdef"
    store.mkdir()
    root = script_tree(tmp_path / "root", f"print('{name}')\n")
    assert fsr_kept.kept_in_store(root, store) is None                                   # named, not kept
    (store / name).mkdir()
    assert fsr_kept.kept_in_store(root, store) == name
    assert fsr_kept.kept_in_store(tmp_path / "older", store) is None                     # a revision before the script
    for n, body in enumerate(("print('../elsewhere')\n", "raise SystemExit(3)\n", "def (\n", "")):
        with pytest.raises(vk_sdk.Problem, match="kept-name"):
            fsr_kept.kept_in_store(script_tree(tmp_path / f"bad{n}", body), store)


def test_the_script_names_this_checkouts_kit():
    p = subprocess.run([sys.executable, str(ROOT / fsr_kept.SCRIPT), "kept-name"], capture_output=True, text=True)
    assert p.returncode == 0 and p.stdout == fsr_kept.kept_name(fsr_kept.this_identity()) + "\n"
    p = subprocess.run([sys.executable, str(ROOT / fsr_kept.SCRIPT), "keep"], capture_output=True, text=True)
    assert p.returncode == 2 and "needs a folder" in p.stderr


def git(cwd, *args):
    env = {**os.environ, **{f"GIT_{w}_{k}": v for w in ("AUTHOR", "COMMITTER") for k, v in (("NAME", "t"), ("EMAIL", "t@localhost"))}}
    return subprocess.run(["git", *args], cwd=cwd, check=True, capture_output=True, text=True, env=env).stdout.strip()


def test_the_gate_reads_the_name_from_the_revision_not_from_the_checkout(tmp_path, monkeypatch, capsys):
    first, second = "tools-fsrkit-" + "1" * 16, "tools-fsrkit-" + "2" * 16
    store = tmp_path / "store"
    for name in (first, second):
        (store / name).mkdir(parents=True)
    repo = script_tree(tmp_path / "repo", f"print('{first}')\n")
    (repo / "tools/tools.lock").write_text("{}\n")
    git(repo, "init", "-q")
    git(repo, "add", "-A")
    git(repo, "commit", "-q", "-m", "a")
    rev = git(repo, "rev-parse", "HEAD")
    (repo / fsr_kept.SCRIPT).write_text(f"print('{second}')\n")
    monkeypatch.setattr(gate, "ROOT", repo)
    assert gate.fsr_kit(rev, store) == first
    assert gate.fsr_kit("f" * 40, store) is None and "no kept FSR kit looked up" in capsys.readouterr().err


def test_the_gates_step_names_both_kits_and_stages_them():
    vk, fsr, rev = "tools-vkkit-" + "1" * 16, "tools-fsrkit-" + "2" * 16, "a" * 40
    name, command = gate.vk_step(rev, lambda _r: vk, lambda _r: fsr)
    assert (name, command) == ("vk compile", f"MML_VK_KIT_NAME={vk} MML_FSR_KIT_NAME={fsr} {gate.VK_STEP[1]}")
    argv = gate.run_argv("tip", "t", rev, gate.script([(name, command)]))
    assert argv[argv.index("--vk-kit") + 1] == vk and argv[argv.index("--fsr-kit") + 1] == fsr
    argv = gate.run_argv("tip", "t", rev, gate.script([gate.vk_step(rev, lambda _r: None, lambda _r: fsr)]))
    assert "--vk-kit" not in argv and argv[argv.index("--fsr-kit") + 1] == fsr
    for half in ("code", "suite"):
        assert "--fsr-kit" not in gate.run_argv("final", "t", rev, gate.script([(name, command)]), half)


@pytest.mark.parametrize("route", [["--code-portable"], ["--code-only"], ["--kind", "x"]])
def test_run_py_stages_the_kit_on_the_image_route_only(tmp_path, monkeypatch, route):
    import run as run_tool
    name = "tools-fsrkit-" + "3" * 16
    (tmp_path / name).mkdir()
    monkeypatch.setattr(run_tool.game_data, "STORE", tmp_path)
    with pytest.raises(ValueError, match="--fsr-kit is for the image route only"):
        run_tool.main(["HEAD", *route, "--fsr-kit", name, "--dry-run", "--", "true"])


def test_the_merge_job_names_the_kit_once_per_key(tmp_path, monkeypatch):
    import mjs_job
    name, store = "tools-fsrkit-" + "4" * 16, tmp_path / "store"
    store.mkdir()
    monkeypatch.setattr(vk_sdk, "KEPT_STORE", store)
    monkeypatch.setattr(mjs_job, "vk_kit", lambda _root: "")
    publisher, root = script_tree(tmp_path / "publisher", f"print('{name}')\n"), tmp_path / "root"
    root.mkdir()
    ask = lambda key, mode="merge": mjs_job.submission_inputs(root, key, mode, ["a"], publisher)[3]  # noqa: E731
    assert ask("before") == ""
    (store / name).mkdir()
    assert ask("before") == "" and ask("after") == name                                  # reattached: as first submitted
    assert mjs_job.submission_inputs(root, "gate", "gate", ["0"], publisher)[3] == ""
    (publisher / fsr_kept.SCRIPT).write_text("raise SystemExit(1)\n")
    assert ask("broken") == "" and json.loads(next((root / ".team/orch/mjs-inputs").glob("*.json")).read_text())["fsr_kit"] in ("", name)


def test_the_build_without_the_vulkan_kits_compiler_source_fetches_it(built, ground, monkeypatch):  # noqa: F811
    """A Vulkan kit restored from its kept form has no src/glslang, which the FSR kit's own shader compiler is built from."""
    _dest, ident, tmp = built
    vk, asked = ground[1], []
    shutil.rmtree(vk / "src")
    entry = {"name": vk_sdk.GLSLANG}
    monkeypatch.setattr(fsr_sdk, "lock_entries", lambda: ground.entries)
    monkeypatch.setattr(vk_sdk, "lock_entries", lambda: {vk_sdk.GLSLANG: entry})
    real, unpack = vk_sdk.obtain, vk_sdk.unpack

    def obtain(tool, to, archives=None):
        asked.append(tool["name"])
        return Path("glslang.tar.gz") if tool is entry else real(tool, to, ground.arch)

    def unpack_source(archive, to, keep):
        if archive != Path("glslang.tar.gz"):
            return unpack(archive, to, keep)
        to.mkdir(parents=True)
        (to / "CMakeLists.txt").write_text("project(x)\n")
    monkeypatch.setattr(vk_sdk, "obtain", obtain)
    monkeypatch.setattr(vk_sdk, "unpack", unpack_source)
    fsr_kept.build(tmp / "again", vk, ident, 4)
    assert asked[0] == vk_sdk.GLSLANG and fsr_sdk.missing(tmp / "again", ident, "linux") == []
