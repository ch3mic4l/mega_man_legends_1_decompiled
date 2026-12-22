"""2.0's settings beside an installed 1.0.1 (m7-testbuild20a): the config readers and writers of 1.0.1, compiled from its commit, and 2.0's
run on the same folder, both ways. The real programs do the same in tools/pc/beside10.py (Linux) and tools/pc/win/player20.ps1 (Windows)."""
import os
from pathlib import Path
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]
RELEASE = "97e53dafcd"          # 1.0.1
PROBE = r'''
#include "user_config.h"
#include <string.h>
#ifdef NEW
#include "settings_import.h"
#endif
int pc_user_renderer_available(const char *name) { return strcmp(name, "auto") == 0; }
/* probe [VOLUME]: the player start's settings (2.0: its import first), then with VOLUME a save as the launcher does it */
int main(int argc, char **argv) {
    PcUserPaths paths;
    PcUserConfig config;
    char err[512];
    int created, imported = 0;
    if (pc_user_paths(&paths, err, sizeof(err)) != 0) return 2;
#ifdef NEW
    imported = pc_settings_import(paths.config_1_0, paths.config, err, sizeof(err));
    if (imported < 0) { fprintf(stderr, "%s\n", err); return 3; }
#endif
    if (pc_user_config_load(paths.config, &config, &created, err, sizeof(err)) != 0) { fprintf(stderr, "%s\n", err); return 2; }
    if (argc > 1) {
        sscanf(argv[1], "%d", &config.volume);
        if (pc_user_config_save(paths.config, &config, err, sizeof(err)) != 0) { fprintf(stderr, "%s\n", err); return 4; }
    }
    printf("imported=%d created=%d volume=%d scale=%d cross=%s disc=%s\n", imported, created, config.volume, config.scale,
           config.keyboard[14], config.disc);
    return 0;
}
'''
OLD_TEXT = "# mine\r\n[game]\ndisc=/games/my disc.chd\nscale=4\n\n[audio]\nvolume=60\n[keyboard]\ncross=K\n[odd]\nkey=1\n"
NEW_LINES = ("[mouse]\nsquare=left\nok=middle\nsensitivity=10\n[gamepad]\nstick_sensitivity=50\nok=a\n"
             "[options]\ngame.fast_loading=on\ngraphics.upscaler=fsr1\n")


@pytest.fixture(scope="module")
def probes(tmp_path_factory):
    work = tmp_path_factory.mktemp("beside10")
    (work / "probe.c").write_text(PROBE)
    old = work / "source-1.0.1"
    old.mkdir()
    for name in ("user_config.c", "user_config.h", "user_paths.c", "user_paths.h"):
        r = subprocess.run(["git", "show", f"{RELEASE}:src/pc/game/{name}"], cwd=ROOT, capture_output=True)
        if r.returncode:
            pytest.skip("the 1.0.1 commit is not in this repository")
        (old / name).write_bytes(r.stdout)
    game = ROOT / "src/pc/game"
    builds = {
        "old": [f"-I{old}", old / "user_config.c", old / "user_paths.c"],
        "new": ["-DNEW", f"-I{game}", f"-I{ROOT}/src/pc/features/settings", game / "user_config.c", game / "user_paths.c",
                ROOT / "src/pc/features/options/option_table.c", ROOT / "src/pc/features/settings/settings_import.c"]}
    for name, args in builds.items():
        r = subprocess.run(["gcc", "-std=c17", "-Wall", "-Wextra", "-Werror", *map(str, args), str(work / "probe.c"), "-o", str(work / name)],
                           capture_output=True, text=True)
        assert r.returncode == 0, r.stderr
    return work


@pytest.fixture
def home(tmp_path):
    folder = tmp_path / "config/mml-pc"
    folder.mkdir(parents=True)
    return folder


def run(probes, which, home, *args, code=0):
    env = {**os.environ, "XDG_CONFIG_HOME": str(home.parent), "XDG_DATA_HOME": str(home.parent.parent / "data")}
    p = subprocess.run([str(probes / which), *args], env=env, capture_output=True, text=True, timeout=30)
    assert p.returncode == code, p
    return p.stdout.strip(), p.stderr


def test_2_0_starts_from_the_1_0_settings_and_never_writes_them(probes, home):
    old, new = home / "config.ini", home / "config-2.0.ini"
    old.write_bytes(OLD_TEXT.encode())
    out, _ = run(probes, "new", home)
    assert out == "imported=1 created=0 volume=60 scale=4 cross=K disc=/games/my disc.chd"
    assert new.read_bytes() == old.read_bytes() == OLD_TEXT.encode()
    assert run(probes, "new", home, "25")[0].startswith("imported=0 created=0 volume=25 ")
    assert old.read_bytes() == OLD_TEXT.encode() and b"volume=25" in new.read_bytes()
    kept = new.read_bytes()
    assert " volume=80 " in run(probes, "old", home, "80")[0]            # 1.0.1 saves: 2.0 keeps its own
    assert b"volume=80" in old.read_bytes() and new.read_bytes() == kept
    assert run(probes, "new", home)[0].startswith("imported=0 created=0 volume=25 ") and new.read_bytes() == kept
    assert sorted(p.name for p in home.iterdir()) == ["config-2.0.ini", "config.ini"]


def test_2_0_first_leaves_nothing_for_1_0_to_trip_on(probes, home):
    assert run(probes, "new", home)[0].startswith("imported=0 created=1 volume=100 ")
    assert [p.name for p in home.iterdir()] == ["config-2.0.ini"]
    assert run(probes, "old", home)[0].startswith("imported=0 created=1 volume=100 ")
    assert sorted(p.name for p in home.iterdir()) == ["config-2.0.ini", "config.ini"]


def test_what_1_0_1_does_with_2_0_lines(probes, home):
    """Were the file shared (a player may copy it back by hand): 1.0.1 warns about each 2.0 line, reads the rest and keeps the lines when it
    saves. No setting is lost, but every 1.0.1 start would warn: one reason 2.0 has its own file."""
    old = home / "config.ini"
    old.write_bytes((OLD_TEXT + NEW_LINES).encode())
    out, warnings = run(probes, "old", home, "80")
    assert out == "imported=0 created=0 volume=80 scale=4 cross=K disc=/games/my disc.chd"
    saved = old.read_bytes().decode()
    assert all(line + "\n" in saved for line in NEW_LINES.splitlines())
    assert warnings.count("invalid section") == 3 and "invalid stick_sensitivity" in warnings, warnings      # [odd], [mouse], [options]
    old.write_bytes(OLD_TEXT.encode())
    own = run(probes, "old", home)[1]
    assert own.count("invalid ") == 2 and "invalid section" in own and "config.ini:11: invalid key" in own, own     # [odd] and its key only


@pytest.mark.skipif(os.geteuid() == 0, reason="root reads every file")
def test_an_unreadable_1_0_file_stops_the_start(probes, home):
    old = home / "config.ini"
    old.write_text("volume=1\n")
    old.chmod(0)
    assert "cannot read the 1.0 settings" in run(probes, "new", home, code=3)[1]
    assert [p.name for p in home.iterdir()] == ["config.ini"]


def test_starts_at_once_copy_the_file_once(probes, home):
    (home / "config.ini").write_bytes(OLD_TEXT.encode())
    env = {**os.environ, "XDG_CONFIG_HOME": str(home.parent), "XDG_DATA_HOME": str(home.parent.parent / "data")}
    procs = [subprocess.Popen([str(probes / "new")], env=env, stdout=subprocess.PIPE, text=True) for _ in range(12)]
    outs = [p.communicate(timeout=30)[0] for p in procs]
    assert all(p.returncode == 0 for p in procs) and sum("imported=1" in out for out in outs) == 1
    assert all(" volume=60 " in out for out in outs)
    assert sorted(p.name for p in home.iterdir()) == ["config-2.0.ini", "config.ini"]
