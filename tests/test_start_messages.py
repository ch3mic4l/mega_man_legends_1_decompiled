"""No state of the settings file stops a player's start (m7-inimsg20a): src/pc/features/settings/settings_open.c and the reader in
src/pc/game/user_config.c, compiled into a probe that makes the calls pc_main.c makes, on made-up folders. The real programs do the same
in tools/pc/start_cases.py (Linux and Windows, with the disc).

Expected texts and values are written out here or come from the program of an older release (its own writer, compiled from its commit);
none is taken from the code under test.
"""
import os
from pathlib import Path
import shutil
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]
PLAYER = 65534          # the user the probe runs as when the tests run as root, who reads and writes every file

PROBE = r'''
#include "user_config.h"
#include <string.h>
#ifdef NEW
#include "settings_open.h"
#endif
int pc_user_renderer_available(const char *name) { return strcmp(name, "auto") == 0; }
static void dump(const PcUserConfig *c) {
    printf("disc=%s\nscale=%d\nfullscreen=%d\nvolume=%d\nmute=%d\ncross=%s\npad_cross=%s\ncard1=%s\ncard2=%d\nskip=%d\nrecent1=%s\n"
           "filter=%d\nfit=%d\n", c->disc, c->scale, c->fullscreen, c->volume, c->mute, c->keyboard[14], c->gamepad[14], c->card1, c->card2,
           c->skip, c->recent[0], (int)c->filter, (int)c->fit);
}
/* probe open | create | save VOLUME; an older program's: write [DISC] (its first start, with DISC also its launcher's Start: the file
 * as that program leaves it) */
int main(int argc, char **argv) {
    PcUserPaths paths;
    static PcUserConfig config;
    static char err[2 * PC_USER_PATH_MAX + 512];
    int created = 0;
    if (argc < 2 || pc_user_paths(&paths, err, sizeof(err)) != 0) return 2;
#ifdef NEW
    static char notice[2 * PC_USER_PATH_MAX + 512];
    int imported = 0;
    int unsaved = pc_settings_open(&paths, &config, strcmp(argv[1], "open") == 0 ? NULL : &created, &imported, err, sizeof(err), notice,
                                   sizeof(notice));
    printf("unsaved=%d\ncreated=%d\nimported=%d\nnotice=%s\n", unsaved, created, imported, notice);
#else
    const char *file = paths.config;     /* the program's own file: config.ini in 1.0, config-2.0.ini in 2.0 */
    if (pc_user_config_load(file, &config, &created, err, sizeof(err)) != 0) { fprintf(stderr, "%s\n", err); return 3; }
    if (argc == 3) {
        strcpy(config.disc, argv[2]);
        config.scale = 3; config.fullscreen = 1; config.volume = 35; config.skip = 1; config.card2 = 1;
        config.filter = PC_USER_FILTER_LINEAR; config.fit = PC_USER_FIT_STRETCH;
        strcpy(config.keyboard[14], "K"); strcpy(config.gamepad[14], "east"); strcpy(config.card1, "/cards/my card.mcd");
        pc_user_config_add_recent(&config, config.disc);
        if (pc_user_config_save(file, &config, err, sizeof(err)) != 0) { fprintf(stderr, "%s\n", err); return 4; }
        if (pc_user_config_load(file, &config, NULL, err, sizeof(err)) != 0) { fprintf(stderr, "%s\n", err); return 3; }
    }
#endif
    if (argc == 3 && strcmp(argv[1], "save") == 0) {
        sscanf(argv[2], "%d", &config.volume);
        if (pc_user_config_save(paths.config, &config, err, sizeof(err)) != 0) { printf("save=%s\n", err); return 4; }
        printf("save=ok\n");
    }
    dump(&config);
    return 0;
}
'''

GAME = ROOT / "src/pc/game"
NEW = ["-DNEW", f"-I{GAME}", f"-I{ROOT}/src/pc/features/settings", GAME / "user_config.c", GAME / "user_paths.c",
       ROOT / "src/pc/features/options/option_table.c", ROOT / "src/pc/features/settings/settings_import.c",
       ROOT / "src/pc/features/settings/settings_open.c"]
# The revisions of the published programs: the tags, and for the four test archives without one the last first-parent commit that
# carried the version (`git log --first-parent -- config/pc_version.yaml`: the parent of the commit that set the next one).
# Two published programs are not in the history of a 2.0 branch (a job's clone has only that), so each is stood for by the commit before
# it whose settings code is the same, byte for byte: 1.0.3 (0fc211e26b, tag v1.0.3-linux) by 1.0.2 (1ad3b362e2), 2.0-test5.1 (dd04005c41)
# by 2.0-test5 (7f768d8436). `git diff A B -- src/pc/game/user_config.c src/pc/game/user_config.h src/pc/game/user_paths.c
# src/pc/game/user_paths.h src/pc/game/old_path.h src/pc/features/options/option_table.c src/pc/path.h src/pc/card/card20.h` is empty
# for both pairs (2026-12-27).
RELEASES = {"1.0": "65e4041ccf", "1.0.1": "97e53dafcd", "1.0.3": "1ad3b362e2", "2.0-test1": "e911ab49d2^", "2.0-test2": "636107f950^",
            "2.0-test3": "b7dbaa1462^", "2.0-test4": "12f5a3e175^", "2.0-test5": "7f768d8436", "2.0-test5.1": "7f768d8436",
            "2.0-test5.2": "bb4759b321"}


def compile_probe(work, args, name, strict=("-Wall", "-Wextra", "-Werror")):
    r = subprocess.run(["gcc", "-std=gnu17", *strict, *map(str, args), str(work / "probe.c"), "-o", str(work / name)],
                       capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    return work / name


@pytest.fixture(scope="module")
def probes(tmp_path_factory):
    work = tmp_path_factory.mktemp("start-probe")
    (work / "probe.c").write_text(PROBE)
    compile_probe(work, NEW, "new")
    work.chmod(0o755)
    for parent in work.parents:      # the player of a root run must reach the probe
        if os.geteuid() == 0 and parent.stat().st_mode & 0o005 != 0o005 and parent.stat().st_uid == 0 and str(parent).count("/") > 1:
            parent.chmod(parent.stat().st_mode | 0o005)
    return work


@pytest.fixture
def home(tmp_path):
    tmp_path.chmod(0o755)
    folder = tmp_path / "config/mml-pc"
    folder.mkdir(parents=True)
    return folder


def run(probe, home, *args, code=0, **extra):
    """One start. As root the probe runs as another user, who owns the made-up folders: a file mode then means what it means for a player."""
    env = {**os.environ, **extra, "XDG_CONFIG_HOME": str(home.parent), "XDG_DATA_HOME": str(home.parent.parent / "data")}
    who = {}
    if os.geteuid() == 0:
        for path in [home.parent.parent, *home.parent.parent.rglob("*")]:
            os.chown(path, PLAYER, PLAYER, follow_symlinks=False)
        who = {"user": PLAYER, "group": PLAYER, "extra_groups": []}
    p = subprocess.run([str(probe), *args], env=env, capture_output=True, timeout=30, **who)
    assert p.returncode == code, p
    out = p.stdout.decode("utf-8", "replace")      # a damaged file's value may hold any byte; the tests compare whole files as bytes
    # split at the line feed only: a value read from a damaged file may hold a carriage return, a form feed or another of splitlines' ends
    return dict(line.split("=", 1) for line in out.split("\n") if line), p.stderr.decode("utf-8", "replace")


DISC = "/games/Jeux \u00e9t\u00e9/\u30ed\u30c3\u30af.chd"
GOOD = f"# my settings\n[game]\ndisc={DISC}\nscale=3\n[audio]\nvolume=35\n[keyboard]\ncross=K\n[launcher]\nskip=1\n"
WANT = {"disc": DISC, "scale": "3", "volume": "35", "cross": "K", "skip": "1"}
DEFAULTS = {"disc": "", "scale": "2", "volume": "100", "cross": "", "skip": "0"}
ENCODINGS = {
    "plain": GOOD.encode("utf-8"),
    "windows line ends": GOOD.replace("\n", "\r\n").encode("utf-8"),
    "byte-order mark": b"\xef\xbb\xbf" + GOOD.encode("utf-8"),
    "UTF-16 little-endian (Notepad's Unicode)": b"\xff\xfe" + GOOD.replace("\n", "\r\n").encode("utf-16-le"),
    "UTF-16 big-endian": b"\xfe\xff" + GOOD.encode("utf-16-be"),
    "UTF-16 with a letter outside the first plane": b"\xff\xfe" + GOOD.replace("my settings", "my \U0001F3AE settings").encode("utf-16-le"),
    "no line end at the end": GOOD.rstrip("\n").encode("utf-8"),
    "unknown keys and sections": (GOOD + "[future]\nnew=1\n[game]\nspeed=9\n").encode("utf-8"),
}
# the mark stands before `disc=`, the file's first line: read as part of the key, the disc would be lost
ENCODINGS["byte-order mark before the first key"] = b"\xef\xbb\xbf" + f"disc={DISC}\nscale=3\n[audio]\nvolume=35\n[keyboard]\ncross=K\n[launcher]\nskip=1\n".encode("utf-8")


def subset(got, want):
    return {k: got.get(k) for k in want}


@pytest.mark.parametrize("name", ENCODINGS)
@pytest.mark.parametrize("mode", ["open", "create"])
def test_a_file_an_editor_saved_is_read_and_left_alone(probes, home, name, mode):
    path = home / "config-2.0.ini"
    path.write_bytes(ENCODINGS[name])
    got, _ = run(probes / "new", home, mode)
    assert subset(got, WANT) == WANT and got["notice"] == "" and got["unsaved"] == "0" and got["created"] == "0"
    assert path.read_bytes() == ENCODINGS[name] and [p.name for p in home.iterdir()] == ["config-2.0.ini"]


@pytest.mark.parametrize("name", ENCODINGS)
def test_a_save_writes_an_editors_file_back_as_plain_text_with_every_value(probes, home, name):
    path = home / "config-2.0.ini"
    path.write_bytes(ENCODINGS[name])
    got, _ = run(probes / "new", home, "save", "60")
    assert got["save"] == "ok"
    text = path.read_bytes()
    assert not text.startswith((b"\xef\xbb\xbf", b"\xff\xfe", b"\xfe\xff")) and b"\0" not in text
    text.decode("utf-8")
    assert "cross=K" in text.decode("utf-8") and b"volume=60" in text    # the player's other lines stay
    got, _ = run(probes / "new", home, "open")
    assert subset(got, WANT) == {**WANT, "volume": "60"} and got["notice"] == ""


def kept_notice(why, kept):
    return f"The settings file could not be read ({why}). The game starts with the default settings. The old file is kept as {kept}"


DAMAGED = {
    "a picture or other data": (bytes(range(256)) * 4, "it is not a text file"),
    "zero bytes all through": (bytes(64), "it is not a text file"),
    "UTF-16 cut in the middle of a letter": ((b"\xff\xfe" + GOOD.encode("utf-16-le"))[:-1], "it is not a text file"),
    "UTF-16 without its mark": (GOOD.encode("utf-16-le"), "it is not a text file"),
    "another program's text": (b"<html>\n<body>404 Not Found</body>\n</html>\n", "nothing in it is a setting"),
    "one line, no setting": (b"hello\n", "nothing in it is a setting"),
    "over the size limit": (b"# long\n" + b"x=1\n" * 300000, "it is too large"),
}


@pytest.mark.parametrize("name", DAMAGED)
@pytest.mark.parametrize("mode", ["open", "create"])
def test_a_damaged_file_is_kept_under_another_name_and_said_once(probes, home, name, mode):
    data, why = DAMAGED[name]
    path = home / "config-2.0.ini"
    path.write_bytes(data)
    got, err = run(probes / "new", home, mode)
    kept = home / "config-2.0.ini.damaged"
    assert got["notice"] == kept_notice(why, kept) and got["unsaved"] == "0"
    assert subset(got, DEFAULTS) == DEFAULTS
    assert kept.read_bytes() == data
    assert sorted(p.name for p in home.iterdir()) == ["config-2.0.ini", "config-2.0.ini.damaged"][mode == "open":]
    assert got["created"] == str(int(mode == "create"))
    again, _ = run(probes / "new", home, mode)                           # said once: the next start has nothing to say
    assert again["notice"] == "" and kept.read_bytes() == data and len(list(home.iterdir())) == 1 + (mode == "create")
    saved, _ = run(probes / "new", home, "save", "60")                   # and the settings can be saved again
    assert saved["save"] == "ok" and saved["notice"] == "" and b"volume=60" in path.read_bytes()


def cut(at, keep):
    """GOOD as bytes up to `keep` bytes into its line `at`."""
    data = GOOD.encode("utf-8")
    return data[:data.index(at) + keep]


NOT_DAMAGED = {
    "empty": b"",
    "only comments": b"# nothing yet\n; nor here\n\n",
    "cut in the middle of a line": cut(b"scale=3", 4),
    "cut in the middle of a value": cut(b"volume=35", 8),
    "one good line among bad ones": b"hello\nvolume=1\n[audio]\nvolume=40\n???\n",
    "every value out of range": b"scale=99\nfullscreen=perhaps\n[audio]\nvolume=900\n",
    "a known section and nothing else": b"[audio]\n",
}


@pytest.mark.parametrize("name", NOT_DAMAGED)
def test_a_file_with_something_of_ours_in_it_is_read_and_never_moved(probes, home, name):
    """The nearest files that must still be read: the damage rule moves only what holds nothing of ours."""
    path = home / "config-2.0.ini"
    path.write_bytes(NOT_DAMAGED[name])
    got, _ = run(probes / "new", home, "create")
    assert got["notice"] == "" and got["unsaved"] == "0" and got["created"] == "0"
    assert path.read_bytes() == NOT_DAMAGED[name] and [p.name for p in home.iterdir()] == ["config-2.0.ini"]


def test_the_values_of_a_cut_file_are_those_before_the_cut(probes, home):
    (home / "config-2.0.ini").write_bytes(cut(b"volume=35", 8))          # the file ends with "volume=3"
    got, err = run(probes / "new", home, "create")
    assert subset(got, WANT) == {**WANT, "volume": "3", "cross": "", "skip": "0"} and got["notice"] == ""


def test_a_folder_with_the_files_name_is_kept_with_what_is_in_it(probes, home):
    path = home / "config-2.0.ini"
    path.mkdir()
    (path / "inside.txt").write_text("mine")
    got, _ = run(probes / "new", home, "create")
    kept = home / "config-2.0.ini.damaged"
    assert got["notice"] == kept_notice("it is a folder", kept) and got["created"] == "1"
    assert (kept / "inside.txt").read_text() == "mine" and path.is_file()


def test_a_kept_file_is_never_replaced(probes, home):
    path = home / "config-2.0.ini"
    for n, name in enumerate(["config-2.0.ini.damaged", "config-2.0.ini.damaged-2", "config-2.0.ini.damaged-3"]):
        data = bytes([n]) * 16
        path.write_bytes(data)
        got, _ = run(probes / "new", home, "create")
        assert got["notice"].endswith(f"The old file is kept as {home / name}") and (home / name).read_bytes() == data
        path.unlink()
    assert (home / "config-2.0.ini.damaged").read_bytes() == bytes(16) and (home / "config-2.0.ini.damaged-2").read_bytes() == bytes([1]) * 16


def test_a_kept_name_taken_by_a_folder_or_a_dangling_link_is_passed_over(probes, home):
    (home / "config-2.0.ini.damaged").mkdir()
    (home / "config-2.0.ini.damaged-2").symlink_to(home / "nowhere")
    (home / "config-2.0.ini").write_bytes(bytes(8))
    got, _ = run(probes / "new", home, "create")
    assert got["notice"].endswith(f"kept as {home / 'config-2.0.ini.damaged-3'}")
    assert (home / "config-2.0.ini.damaged-3").read_bytes() == bytes(8) and (home / "config-2.0.ini.damaged-2").is_symlink()


def test_when_every_kept_name_is_taken_the_file_stays_and_the_game_starts(probes, home):
    for n in range(1, 100):
        (home / ("config-2.0.ini.damaged" + (f"-{n}" if n > 1 else ""))).write_text(str(n))
    (home / "config-2.0.ini").write_bytes(bytes(8))
    got, _ = run(probes / "new", home, "create")
    assert got["unsaved"] == "1" and got["notice"].startswith("The settings file could not be read (it is not a text file) and could not be moved aside (")
    assert got["notice"].endswith("The game starts with the default settings and cannot save them.")
    assert (home / "config-2.0.ini").read_bytes() == bytes(8) and (home / "config-2.0.ini.damaged-99").read_text() == "99"
    assert subset(got, DEFAULTS) == DEFAULTS


def test_a_file_that_may_not_be_read_is_set_aside_unread(probes, home):
    path = home / "config-2.0.ini"
    path.write_text(GOOD)
    path.chmod(0)
    got, _ = run(probes / "new", home, "create")
    kept = home / "config-2.0.ini.damaged"
    assert got["notice"] == kept_notice("Permission denied", kept) and got["unsaved"] == "0" and got["created"] == "1"
    kept.chmod(0o600)
    assert kept.read_text() == GOOD


@pytest.mark.parametrize("mode", ["open", "create"])
def test_a_read_only_file_is_read_and_a_save_replaces_it(probes, home, mode):
    path = home / "config-2.0.ini"
    path.write_text(GOOD)
    path.chmod(0o444)
    got, _ = run(probes / "new", home, mode)
    assert subset(got, WANT) == WANT and got["notice"] == ""
    got, _ = run(probes / "new", home, "save", "60")
    assert got["save"] == "ok" and "volume=60" in path.read_text() and path.stat().st_mode & 0o777 == 0o444


@pytest.mark.parametrize("state", ["read-only folder, good file", "read-only folder, no file", "read-only folder, damaged file",
                                   "closed folder", "the folder's place is a file", "the folder's parent is read-only"])
def test_a_folder_that_takes_no_file_starts_the_game_on_defaults_and_says_so(probes, home, state):
    path = home / "config-2.0.ini"
    want, unsaved, notice = DEFAULTS, "1", None
    try:
        if state == "read-only folder, good file":
            path.write_text(GOOD)
            home.chmod(0o555)
            want, unsaved, notice = WANT, "0", ""
        elif state == "read-only folder, no file":
            home.chmod(0o555)
            notice = f"The settings cannot be saved (cannot open config {path}: Permission denied). The game starts with the default settings."
        elif state == "read-only folder, damaged file":
            path.write_bytes(bytes(8))
            home.chmod(0o555)
            notice = ("The settings file could not be read (it is not a text file) and could not be moved aside (Permission denied). "
                      "The game starts with the default settings and cannot save them.")
        elif state == "closed folder":
            path.write_text(GOOD)
            home.chmod(0)
            notice = ("The settings file could not be read (Permission denied) and could not be moved aside (Permission denied). "
                      "The game starts with the default settings and cannot save them.")
        elif state == "the folder's place is a file":
            shutil.rmtree(home)
            home.write_text("keep")
            notice = f"The settings cannot be saved (cannot open config {path}: Not a directory). The game starts with the default settings."
        else:
            shutil.rmtree(home)
            home.parent.chmod(0o555)
            notice = f"The settings cannot be saved (cannot create player directory {home}: Permission denied). The game starts with the default settings."
        got, _ = run(probes / "new", home, "create")
        assert got["notice"] == notice and got["unsaved"] == unsaved and subset(got, want) == want and got["created"] == "0"
        again, _ = run(probes / "new", home, "create")       # nothing changed, so it is said at every start
        assert again["notice"] == notice
        if unsaved == "1" or state.startswith("read-only folder"):
            saved, _ = run(probes / "new", home, "save", "60", code=4)
            assert saved["save"].startswith(("cannot save config", "cannot open config", "cannot create player directory", "cannot read config"))
    finally:
        for p in (home.parent, home):
            if p.is_dir():
                p.chmod(0o755)
    if state == "the folder's place is a file":
        assert home.read_text() == "keep"
    elif state.endswith("damaged file"):
        assert path.read_bytes() == bytes(8)
    elif home.is_dir() and path.exists():
        assert path.read_text() == GOOD


@pytest.mark.parametrize("fault", ["a folder", "may not be read"])
def test_a_1_0_file_that_cannot_be_copied_does_not_stop_the_start(probes, home, fault):
    old = home / "config.ini"
    if fault == "a folder":
        old.mkdir()
    else:
        old.write_text("[audio]\nvolume=1\n")
        old.chmod(0)
    got, _ = run(probes / "new", home, "create")
    assert got["notice"].startswith("The 1.0 settings were not taken over (") and got["notice"].endswith(").")
    assert str(old) in got["notice"]
    assert got["unsaved"] == "0" and got["created"] == "1" and subset(got, DEFAULTS) == DEFAULTS
    assert (home / "config-2.0.ini").is_file() and old.exists()
    again, _ = run(probes / "new", home, "create")
    assert again["notice"] == ""


def test_a_damaged_1_0_file_is_copied_set_aside_and_never_changed(probes, home):
    old = home / "config.ini"
    old.write_bytes(bytes(32))
    got, _ = run(probes / "new", home, "create")
    kept = home / "config-2.0.ini.damaged"
    assert got["notice"] == kept_notice("it is not a text file", kept) and got["imported"] == "1"
    assert old.read_bytes() == bytes(32) and kept.read_bytes() == bytes(32) and subset(got, DEFAULTS) == DEFAULTS


def test_a_1_0_file_saved_as_utf16_is_taken_over(probes, home):
    old = home / "config.ini"
    data = ENCODINGS["UTF-16 little-endian (Notepad's Unicode)"]
    old.write_bytes(data)
    got, _ = run(probes / "new", home, "create")
    assert subset(got, WANT) == WANT and got["notice"] == "" and got["imported"] == "1" and old.read_bytes() == data


@pytest.mark.parametrize("kind", ["link", "second name"])
@pytest.mark.parametrize("mode", ["open", "create"])
def test_a_2_0_file_that_is_the_1_0_file_is_set_aside_and_the_1_0_file_stays(probes, home, kind, mode):
    """Somebody made config-2.0.ini a link to config.ini so that both versions share one file: a save would write the 1.0 file. The link
    gets the other name, the settings are copied as at a first start, and the 1.0 file is never written."""
    old, new, kept = home / "config.ini", home / "config-2.0.ini", home / "config-2.0.ini.damaged"
    old.write_text(GOOD)
    new.symlink_to("config.ini") if kind == "link" else os.link(old, new)
    got, _ = run(probes / "new", home, mode)
    notice = ("The settings file could not be read (it is a link to the 1.0 settings file). The game starts with the 1.0 settings. "
              f"The old file is kept as {kept}")
    assert got["notice"] == notice and got["unsaved"] == "0" and subset(got, WANT) == WANT
    assert (kept.is_symlink() if kind == "link" else kept.samefile(old)) and not new.is_symlink() and not new.samefile(old)
    run(probes / "new", home, "save", "60")
    assert old.read_text() == GOOD and "volume=60" in new.read_text()
    again, _ = run(probes / "new", home, mode)
    assert again["notice"] == "" and again["volume"] == "60" and old.read_text() == GOOD


def test_two_starts_at_once_keep_one_damaged_file_and_both_start(probes, home):
    data = bytes(range(256))
    for round_ in range(20):
        for p in home.iterdir():
            p.unlink()
        (home / "config-2.0.ini").write_bytes(data)
        env = {**os.environ, "XDG_CONFIG_HOME": str(home.parent), "XDG_DATA_HOME": str(home.parent.parent / "data")}
        who = {}
        if os.geteuid() == 0:
            for path in [home.parent.parent, *home.parent.parent.rglob("*")]:
                os.chown(path, PLAYER, PLAYER)
            who = {"user": PLAYER, "group": PLAYER, "extra_groups": []}
        starts = [subprocess.Popen([str(probes / "new"), "create"], env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, **who) for _ in range(6)]
        outs = [p.communicate(timeout=30)[0].decode() for p in starts]
        assert all(p.returncode == 0 for p in starts)
        kept = [p for p in home.iterdir() if ".damaged" in p.name]
        # the damaged file is in exactly one kept file, unchanged; a later start may at most have set a fresh template aside
        assert [p.name for p in kept if p.read_bytes() == data] == ["config-2.0.ini.damaged"], (round_, sorted(p.name for p in home.iterdir()))
        assert all(p.read_bytes() == data or b"\0" not in p.read_bytes() for p in kept)
        assert sum("could not be read" in o for o in outs) >= 1 and all("unsaved=0" in o for o in outs)
        assert (home / "config-2.0.ini").is_file()


def any_file(rng):
    """Some file a player may end up with: a good one in any encoding, damaged in one of the ways files get damaged, or plain noise."""
    data = bytearray(rng.choice(sorted(ENCODINGS.values())))
    how = rng.randrange(7)
    if how == 0:
        del data[rng.randrange(len(data) + 1):]                         # cut
    elif how == 1:
        for _ in range(rng.randrange(1, 9)):                            # some bytes changed
            data[rng.randrange(len(data))] = rng.randrange(256)
    elif how == 2:
        at = rng.randrange(len(data) + 1)                               # something else written into it
        data[at:at] = rng.randbytes(rng.randrange(1, 40))
    elif how == 3:
        data = bytearray(rng.randbytes(rng.randrange(0, 300)))          # noise
    elif how == 4:
        data = bytearray(rng.choice([b"hello\n", b"\n\n", b"=\n", b"[", b"\xff\xfe", b"\xef\xbb\xbf", b"[audio", b"volume", b"x" * 5000]))
        data *= rng.randrange(1, 4)
    elif how == 5:
        at = rng.randrange(len(data) + 1)                               # the end overwritten with zeros (a write that did not finish)
        data[at:] = bytes(len(data) - at)
    return bytes(data)


def test_twin_any_file_starts_the_game_and_is_either_read_in_place_or_kept_whole(probes, home, tmp_path):
    """The definition (m7-inimsg20a): whatever bytes the settings file holds, the start ends well and can save, and either the file is
    read where it is and nothing in the folder changes, or the start is the start of a player with no file at all (its twin: every
    value, and the new file byte for byte) plus the old file whole under the other name and one notice that names it. No third outcome.
    Fixed seeds; the first file that breaks it is printed."""
    import random
    twin_home = tmp_path / "twin/config/mml-pc"
    twin_home.mkdir(parents=True)
    (tmp_path / "twin").chmod(0o755)
    twin, _ = run(probes / "new", twin_home, "create")
    template = (twin_home / "config-2.0.ini").read_bytes()
    assert twin["notice"] == "" and twin["created"] == "1" and subset(twin, DEFAULTS) == DEFAULTS
    path, kept = home / "config-2.0.ini", home / "config-2.0.ini.damaged"
    reasons = {"it is not a text file", "nothing in it is a setting"}
    read = moved = 0
    for seed in range(400):
        rng = random.Random(seed)
        data = any_file(rng)
        for old in home.iterdir():
            old.unlink()
        path.write_bytes(data)
        got, _ = run(probes / "new", home, "create")
        names = sorted(p.name for p in home.iterdir())
        where = f"seed {seed}: {data[:80]!r}... ({len(data)} bytes): {got['notice']!r}, files {names}"
        assert got["unsaved"] == "0", where
        if got["notice"] == "":
            assert names == ["config-2.0.ini"] and path.read_bytes() == data and got["created"] == "0", where
            read += 1
        else:
            assert got["notice"] in {kept_notice(why, kept) for why in reasons}, where
            assert names == ["config-2.0.ini", "config-2.0.ini.damaged"] and kept.read_bytes() == data, where
            assert path.read_bytes() == template and {**got, "notice": ""} == twin, where
            moved += 1
    assert read >= 40 and moved >= 40, (read, moved)        # both outcomes were really met, many times


@pytest.fixture(scope="module")
def old_writers(tmp_path_factory):
    """The settings writer of each published program, from its commit."""
    work = tmp_path_factory.mktemp("old-writers")
    (work / "probe.c").write_text(PROBE)
    built, failed = {}, []
    for version, rev in RELEASES.items():
        tree = work / version
        tree.mkdir()
        # every header of the PC code of that commit: the settings code names some of them (the card's, the options', the upscaler's)
        names = subprocess.run(["git", "ls-tree", "-r", "--name-only", rev, "src/pc"], cwd=ROOT, capture_output=True, text=True)
        assert names.returncode == 0 and "src/pc/game/user_config.c" in names.stdout, f"{version}: commit {rev} is not in this repository: {names.stderr}"
        wanted = [n for n in names.stdout.splitlines() if n.endswith(".h") or n in (
            "src/pc/game/user_config.c", "src/pc/game/user_paths.c", "src/pc/features/options/option_table.c")]
        archive = subprocess.run(["git", "archive", rev, *wanted], cwd=ROOT, capture_output=True)
        assert archive.returncode == 0, archive.stderr
        subprocess.run(["tar", "-x", "-C", str(tree)], input=archive.stdout, check=True)
        game = tree / "src/pc/game"
        sources = [game / "user_config.c", game / "user_paths.c", *tree.glob("src/pc/features/options/option_table.c")]
        (tree / "probe.c").write_text(PROBE)
        try:        # an older program's code is compiled as it was, its warnings left alone
            built[version] = compile_probe(tree, [f"-I{game}", *sources], "old", strict=("-w",))
        except AssertionError as error:
            failed.append(f"{version} ({rev}): {str(error)[-600:]}")
    assert not failed, "\n".join(failed)
    return built


@pytest.mark.parametrize("version", RELEASES)
def test_the_settings_an_older_program_wrote_are_taken_over(probes, old_writers, home, version):
    """The older program's own writer makes the file, as its launcher's Start does; the new start reads every value the old one reads back."""
    disc = home.parent.parent / "My games" / "\u30ed\u30c3\u30af.chd"
    disc.parent.mkdir()
    disc.write_bytes(b"x")
    wrote, _ = run(old_writers[version], home, "write", str(disc))
    file = home / ("config.ini" if version.startswith("1.") else "config-2.0.ini")
    before = file.read_bytes()
    assert wrote["disc"] == str(disc) and wrote["volume"] == "35" and wrote["cross"] == "K" and wrote["recent1"] == str(disc)
    got, _ = run(probes / "new", home, "open")
    assert got["notice"] == "" and got["unsaved"] == "0" and got["imported"] == str(int(version.startswith("1.")))
    assert {k: got[k] for k in wrote} == wrote
    assert file.read_bytes() == before
    if version.startswith("1."):
        assert (home / "config-2.0.ini").read_bytes() == before


@pytest.mark.parametrize("version", RELEASES)
def test_the_first_file_an_older_program_made_is_read(probes, old_writers, home, version):
    """Its template, untouched: what a player has who started the older program once and chose nothing."""
    wrote, _ = run(old_writers[version], home, "write")
    got, _ = run(probes / "new", home, "create")
    assert got["notice"] == "" and got["unsaved"] == "0" and {k: got[k] for k in wrote} == wrote
    assert sorted(p.name for p in home.iterdir()) == (["config-2.0.ini", "config.ini"] if version.startswith("1.") else ["config-2.0.ini"])
