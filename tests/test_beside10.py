"""2.0's settings beside an installed 1.0.1 (m7-testbuild20a): the config readers and writers of 1.0.1, compiled from its commit, and 2.0's
run on the same folder, both ways. The real programs do the same in tools/pc/beside10.py (Linux) and tools/pc/win/player20.ps1 (Windows)."""
import ctypes
import errno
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
#if defined(NEW) && defined(RACE)
#include <errno.h>
#include <stdlib.h>
/* The linker sends settings_import.c's calls here (--wrap). RACE_LINK=no: no hard links. RACE_NOREPLACE=no: no RENAME_NOREPLACE.
 * RACE_RIVAL=TEXT: another start publishes TEXT after the look for the file and right before the call that would name ours. */
int __real_link(const char *from, const char *to);
int __real_rename(const char *from, const char *to);
int __real_renameat2(int from_dir, const char *from, int to_dir, const char *to, unsigned flags);
static int no(const char *name) { return getenv(name) != NULL && strcmp(getenv(name), "no") == 0; }
static void rival(const char *dest) {
    FILE *f = getenv("RACE_RIVAL") != NULL ? fopen(dest, "wx") : NULL;
    if (f != NULL) { fputs(getenv("RACE_RIVAL"), f); fclose(f); fprintf(stderr, "rival wrote\n"); }
}
int __wrap_link(const char *from, const char *to) {
    if (no("RACE_LINK")) { errno = EPERM; return -1; }
    rival(to);
    return __real_link(from, to);
}
int __wrap_rename(const char *from, const char *to) { rival(to); return __real_rename(from, to); }
int __wrap_renameat2(int from_dir, const char *from, int to_dir, const char *to, unsigned flags) {
    rival(to);
    if (no("RACE_NOREPLACE")) { errno = EINVAL; return -1; }
    return __real_renameat2(from_dir, from, to_dir, to, flags);
}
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
    if (imported == 2) fprintf(stderr, "%s\n", err);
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
    builds["race"] = ["-DRACE", "-Wl,--wrap=link,--wrap=rename,--wrap=renameat2", *builds["new"]]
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


def run(probes, which, home, *args, code=0, **extra):
    env = {**os.environ, **extra, "XDG_CONFIG_HOME": str(home.parent), "XDG_DATA_HOME": str(home.parent.parent / "data")}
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


RIVAL = "[audio]\nvolume=33\n"


@pytest.mark.parametrize("fs", [{}, {"RACE_LINK": "no"}, {"RACE_LINK": "no", "RACE_NOREPLACE": "no"}],
                         ids=["hard links", "no hard links", "no exclusive step"])
def test_a_settings_file_made_during_the_copy_is_kept(probes, home, fs):
    """Another start makes config-2.0.ini between this start's look for it and its own publication (m7-testbuild20afix1)."""
    (home / "config.ini").write_bytes(OLD_TEXT.encode())
    out, err = run(probes, "race", home, RACE_RIVAL=RIVAL, **fs)
    assert err.count("rival wrote") == 1, err
    assert (home / "config-2.0.ini").read_text() == RIVAL
    assert out.startswith("imported=0 created=0 volume=33 ") and "not copied" not in err
    assert (home / "config.ini").read_bytes() == OLD_TEXT.encode()
    assert sorted(p.name for p in home.iterdir()) == ["config-2.0.ini", "config.ini"]


AT_FDCWD = -100
RENAME_NOREPLACE = 1
NO_NOREPLACE_ERRNOS = (errno.EINVAL, errno.ENOSYS, errno.EOPNOTSUPP, errno.EPERM)


def disk_supports_rename_noreplace(tmp_path):
    """Real trial on `tmp_path`'s disk: True if renameat2(RENAME_NOREPLACE) works, False if the disk refuses it with one of
    settings_import.c's unsupported-filesystem errnos. Any other error fails closed."""
    probe_dir = tmp_path / "noreplace-probe"
    probe_dir.mkdir()
    src, dst = probe_dir / "src", probe_dir / "dst"
    src.write_bytes(b"x")
    libc = ctypes.CDLL(None, use_errno=True)
    libc.renameat2.argtypes = [ctypes.c_int, ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p, ctypes.c_uint]
    libc.renameat2.restype = ctypes.c_int
    rc = libc.renameat2(AT_FDCWD, os.fsencode(src), AT_FDCWD, os.fsencode(dst), RENAME_NOREPLACE)
    err = ctypes.get_errno()
    if rc == 0:
        assert dst.read_bytes() == b"x" and not src.exists()
        return True
    if err in NO_NOREPLACE_ERRNOS:
        assert src.read_bytes() == b"x" and not dst.exists()
        return False
    raise OSError(err, f"unexpected renameat2(RENAME_NOREPLACE) error on {probe_dir}: {os.strerror(err)}")


def test_without_hard_links_the_copy_is_still_made(probes, home, tmp_path):
    can_noreplace = disk_supports_rename_noreplace(tmp_path)
    (home / "config.ini").write_bytes(OLD_TEXT.encode())
    out, err = run(probes, "race", home, RACE_LINK="no")
    if can_noreplace:
        assert out.startswith("imported=1 created=0 volume=60 ")
        assert (home / "config-2.0.ini").read_bytes() == (home / "config.ini").read_bytes() == OLD_TEXT.encode()
    else:
        assert out.startswith("imported=2 created=1 volume=100 ")
        assert err.count("\n") == 1 and "were not copied" in err, err
        assert (home / "config.ini").read_bytes() == OLD_TEXT.encode()
    assert sorted(p.name for p in home.iterdir()) == ["config-2.0.ini", "config.ini"]


def _fake_libc(err):
    def renameat2(*_args):
        ctypes.set_errno(err)
        return -1

    class FakeLibc:
        pass
    libc = FakeLibc()
    libc.renameat2 = renameat2
    return libc


@pytest.mark.parametrize("err", NO_NOREPLACE_ERRNOS)
def test_disk_noreplace_probe_accepts_only_unsupported_errnos(tmp_path, monkeypatch, err):
    monkeypatch.setattr(ctypes, "CDLL", lambda *_a, **_k: _fake_libc(err))
    assert disk_supports_rename_noreplace(tmp_path) is False


@pytest.mark.parametrize("err", [errno.EACCES, errno.EIO, errno.ENOENT, errno.EEXIST])
def test_disk_noreplace_probe_fails_closed_on_unexpected_errno(tmp_path, monkeypatch, err):
    monkeypatch.setattr(ctypes, "CDLL", lambda *_a, **_k: _fake_libc(err))
    with pytest.raises(OSError) as exc:
        disk_supports_rename_noreplace(tmp_path)
    assert exc.value.errno == err


def test_without_an_exclusive_step_2_0_starts_with_its_defaults(probes, home):
    (home / "config.ini").write_bytes(OLD_TEXT.encode())
    out, err = run(probes, "race", home, RACE_LINK="no", RACE_NOREPLACE="no")
    assert out.startswith("imported=2 created=1 volume=100 ")
    assert err.count("\n") == 1 and "were not copied" in err, err
    assert (home / "config.ini").read_bytes() == OLD_TEXT.encode()
    assert sorted(p.name for p in home.iterdir()) == ["config-2.0.ini", "config.ini"]


CARD_PROBE = r"""
#include "user_config.h"
#include "settings_import.h"
#include <stdlib.h>
#include <string.h>
int pc_user_renderer_available(const char *name) { return strcmp(name, "auto") == 0; }
int __real_pc_user_config_save(const char *path, const PcUserConfig *config, char *err, size_t size);
int __wrap_pc_user_config_save(const char *path, const PcUserConfig *config, char *err, size_t size) {
    if (getenv("BAD_SAVE") != NULL) { snprintf(err, size, "no room"); return -1; }
    return __real_pc_user_config_save(path, config, err, size);
}
int __real_pc_user_config_parse(FILE *file, const char *path, PcUserConfig *config);
int __wrap_pc_user_config_parse(FILE *file, const char *path, PcUserConfig *config) {
    return getenv("BAD_READ") != NULL ? -1 : __real_pc_user_config_parse(file, path, config);
}
/* probe [CARD]: a player start up to its cards; CARD is typed over card 1 in the launcher first */
int main(int argc, char **argv) {
    PcUserPaths paths;
    PcUserConfig config;
    char err[8192];
    int imported;
    if (pc_user_paths(&paths, err, sizeof(err)) != 0) return 2;
    imported = pc_settings_import(paths.config_1_0, paths.config, err, sizeof(err));
    if (imported < 0) { fprintf(stderr, "%s\n", err); return 3; }
    if (pc_user_config_load(paths.config, &config, NULL, err, sizeof(err)) != 0) return 2;
    if (argc > 1) strcpy(config.card1, argv[1]);
    printf("imported=%d\ndisc=%s\n", imported, config.disc);
    for (int slot = 0; slot < 2; slot++) {
        int refused = pc_user_card_unsure(&config, slot, err, sizeof(err));
        printf("card%d=%s\nrefused%d=%s\n", slot + 1, slot == 0 ? config.card1 : config.card2_path, slot + 1, refused ? err : "");
    }
    return 0;
}
"""
MARK = b"# mml-pc: UTF-8 path\n"
BOTH = b"\xc3\xa9"                          # UTF-8 for one letter, two letters in the old page (Latin-1 in the stub)
OLD = "\u00c3\u00a9".encode()               # the name 1.0.1 used for those bytes
OWN = b"\xe9"                               # one letter in the old page, not UTF-8; its name is BOTH
KEYS = {1: b"card1", 2: b"card2_path"}


@pytest.fixture(scope="module")
def card_probe(tmp_path_factory):
    """2.0's start with a made-up old code page: the Windows rule on Linux (m7-oldpaths20a)."""
    from test_pc_user import OLD_PATH_STUB
    work = tmp_path_factory.mktemp("oldcards")
    (work / "probe.c").write_text(CARD_PROBE)
    (work / "stub.c").write_text(OLD_PATH_STUB)
    game = ROOT / "src/pc/game"
    r = subprocess.run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DPC_OLD_PATH_TEST", f"-I{game}", f"-I{ROOT}/src/pc/features/settings",
                        "-Wl,--wrap=pc_user_config_save,--wrap=pc_user_config_parse", work / "probe.c", work / "stub.c", game / "user_config.c",
                        game / "user_paths.c", ROOT / "src/pc/features/options/option_table.c", ROOT / "src/pc/features/settings/settings_import.c",
                        "-o", work / "probe"], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    return work / "probe"


@pytest.fixture(params=[1, 2], ids=["card 1", "card 2"])
def slot(request):
    return request.param


def start(probe, home, *args, code=0, page="1252", **extra):
    env = {**os.environ, **extra, "OLD_PAGE": page, "XDG_CONFIG_HOME": str(home.parent), "XDG_DATA_HOME": str(home.parent.parent / "data")}
    p = subprocess.run([str(probe), *args], env=env, capture_output=True, timeout=30)
    assert p.returncode == code, p
    return dict(line.split(b"=", 1) for line in p.stdout.split(b"\n") if b"=" in line), p.stderr


def cards(tmp_path, *names):
    folder = tmp_path / "saves"
    folder.mkdir(exist_ok=True)
    for name in names:
        Path(os.fsdecode(os.fsencode(folder) + b"/" + name + b".mcd")).write_bytes(b"1.0")
    return os.fsencode(folder) + b"/"


def ini(slot, path, mark=b""):
    return b"[cards]\n" + mark + KEYS[slot] + b"=" + path + b"\n"


def tree(folder):
    return {p: p.read_bytes() for p in folder.rglob("*") if p.is_file()}


@pytest.mark.parametrize("there,value,used", [
    ([OLD], BOTH, OLD), ([BOTH], BOTH, BOTH), ([OLD, BOTH], BOTH, OLD), ([BOTH], OWN, BOTH)],
    ids=["old name there", "UTF-8 name there", "both there", "old page bytes"])
def test_the_copy_holds_the_card_1_0_1_used(card_probe, home, tmp_path, slot, there, value, used):
    saves = cards(tmp_path, *there)
    source = ini(slot, saves + value + b".mcd")
    (home / "config.ini").write_bytes(source)
    before = tree(tmp_path)
    got, err = start(card_probe, home)
    copy = home / "config-2.0.ini"
    assert got[b"imported"] == b"1" and got[b"card%d" % slot] == saves + used + b".mcd" and got[b"refused%d" % slot] == b""
    assert copy.read_bytes() == ini(slot, saves + used + b".mcd", MARK)
    assert (b"two files fit" in err) == (len(there) == 2) and err.count(b"\n") == len(there) - 1
    after = tree(tmp_path)
    kept = after.pop(copy)
    assert after == before                                  # the 1.0 files as they were, no card and no temporary file made
    cards(tmp_path, OLD, BOTH)                              # both names now: the choice stays
    assert start(card_probe, home)[0][b"card%d" % slot] == saves + used + b".mcd" and copy.read_bytes() == kept


@pytest.mark.parametrize("name", ["config.ini", "config-2.0.ini"], ids=["copied now", "copied before the rule"])
@pytest.mark.parametrize("value,why", [(BOTH, b"there is no memory card"), (OWN, b"there is no memory card"), (None, b"cannot tell which file")],
                         ids=["neither there", "old page bytes, not there", "drive missing"])
def test_no_card_for_a_name_nothing_confirms(card_probe, home, tmp_path, slot, name, value, why):
    saves = cards(tmp_path)
    path = b"/unplugged/" + BOTH + b".mcd" if value is None else saves + value + b".mcd"
    (home / name).write_bytes(ini(slot, path))
    before = tree(tmp_path)
    for _ in range(2):                                      # the next start has not forgotten
        got, _ = start(card_probe, home)
        assert why in got[b"refused%d" % slot] and b"Card %d: " % slot in got[b"refused%d" % slot]
        assert got[b"refused%d" % (3 - slot)] == b""
    settled = (home / "config-2.0.ini").read_bytes()
    if name == "config.ini" and value == OWN:               # only one reading: the mark is true
        assert settled == ini(slot, saves + BOTH + b".mcd", MARK)
    else:
        assert settled == ini(slot, path)
    after = tree(tmp_path)
    if name == "config.ini":
        del after[home / "config-2.0.ini"]
    assert after == before
    if value == BOTH:                                       # the 1.0 card is back
        cards(tmp_path, OLD)
        got, _ = start(card_probe, home)
        assert got[b"card%d" % slot] == saves + OLD + b".mcd" and got[b"refused%d" % slot] == b""


@pytest.mark.parametrize("there,value,used", [([OLD], BOTH, OLD), ([OLD, BOTH], BOTH, OLD), ([BOTH], OWN, BOTH), ([BOTH], BOTH, BOTH)])
def test_a_copy_made_before_the_rule_is_read_by_it(card_probe, home, tmp_path, slot, there, value, used):
    saves = cards(tmp_path, *there)
    (home / "config-2.0.ini").write_bytes(ini(slot, saves + value + b".mcd"))
    got, _ = start(card_probe, home)
    assert got[b"imported"] == b"0" and got[b"card%d" % slot] == saves + used + b".mcd" and got[b"refused%d" % slot] == b""
    assert (home / "config-2.0.ini").read_bytes() == ini(slot, saves + value + b".mcd")


def test_a_mark_that_1_0_1_left_over_its_own_path_makes_no_card(card_probe, home, tmp_path, slot):
    saves = cards(tmp_path, OLD)
    source = ini(slot, saves + BOTH + b".mcd", MARK)
    (home / "config.ini").write_bytes(source)
    got, _ = start(card_probe, home)
    assert b"there is no memory card" in got[b"refused%d" % slot] and (home / "config.ini").read_bytes() == source


@pytest.mark.parametrize("mark", [b"", MARK], ids=["unmarked", "marked"])
def test_a_2_0_card_without_its_1_0_card_is_still_used(card_probe, home, tmp_path, slot, mark):
    saves = cards(tmp_path, BOTH + b"-2.0")
    (home / "config.ini").write_bytes(ini(slot, saves + BOTH + b".mcd", mark))
    got, _ = start(card_probe, home)
    assert got[b"card%d" % slot] == saves + BOTH + b".mcd" and got[b"refused%d" % slot] == b""
    assert (home / "config-2.0.ini").read_bytes() == ini(slot, saves + BOTH + b".mcd", MARK)


@pytest.mark.parametrize("page,value", [("1252", b"plain"), ("0", BOTH), ("0", OWN), ("65001", BOTH)])
def test_names_that_cannot_be_misread_are_copied_as_they_are(card_probe, home, tmp_path, slot, page, value):
    source = ini(slot, cards(tmp_path) + value + b".mcd")
    (home / "config.ini").write_bytes(source)
    got, _ = start(card_probe, home, page=page)
    assert got[b"refused1"] == got[b"refused2"] == b"" and (home / "config-2.0.ini").read_bytes() == source


def test_a_disc_nothing_confirms_is_copied_unmarked(card_probe, home, tmp_path):
    source = b"[game]\ndisc=" + cards(tmp_path) + BOTH + b".chd\n"
    (home / "config.ini").write_bytes(source)
    start(card_probe, home)
    assert (home / "config-2.0.ini").read_bytes() == source


def test_a_new_card_typed_in_the_launcher_is_the_players_choice(card_probe, home, tmp_path):
    saves = cards(tmp_path)
    (home / "config-2.0.ini").write_bytes(ini(1, saves + BOTH + b".mcd"))
    assert b"there is no" in start(card_probe, home)[0][b"refused1"]
    assert start(card_probe, home, saves + OLD + b".mcd")[0][b"refused1"] == b""


@pytest.mark.parametrize("fault,why", [("BAD_READ", b"cannot read the copy"), ("BAD_SAVE", b"no room")])
def test_a_copy_that_cannot_be_settled_is_not_published(card_probe, home, tmp_path, slot, fault, why):
    source = ini(slot, cards(tmp_path, OLD) + BOTH + b".mcd")
    (home / "config.ini").write_bytes(source)
    assert why in start(card_probe, home, code=3, **{fault: "yes"})[1]
    assert [p.name for p in home.iterdir()] == ["config.ini"] and (home / "config.ini").read_bytes() == source
