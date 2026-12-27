"""No state of the settings file stops a player's start, and nothing is written when it is not safe (m7-inimsg20a, m7-inimsg20afix1):
src/pc/features/settings/settings_open.c and the reader and writer in src/pc/game/user_config.c, compiled into a probe that makes the
calls pc_main.c makes, on made-up folders. tests/test_start_nowrite_live.py does the same in the real game and the real launcher.

Every "nothing was changed" is the whole made-up tree before and after: each name, each file's bytes, inode, mode and time of change.

Expected texts and values are written out here or come from the program of an older release (its own writer, compiled from its commit);
none is taken from the code under test.
"""
import os
from pathlib import Path
import shutil
import stat
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]
PLAYER = 65534          # the user the probe runs as when the tests run as root, who reads and writes every file

PROBE = r'''
#include "user_config.h"
#include <stdlib.h>
#include <string.h>
#ifdef NEW
#include "settings_open.h"
#endif
int pc_user_renderer_available(const char *name) { return strcmp(name, "auto") == 0; }
/* weak: the probe is also built on the code before m7-inimsg20afix1, which has no such function (the tests must then fail, not the build) */
extern int pc_settings_same_identity(int, unsigned long long, unsigned long long, int, unsigned long long, unsigned long long) __attribute__((weak));
static void dump(const PcUserConfig *c) {
    printf("disc=%s\nscale=%d\nfullscreen=%d\nvolume=%d\nmute=%d\ncross=%s\npad_cross=%s\ncard1=%s\ncard2=%d\nskip=%d\nrecent1=%s\n"
           "filter=%d\nfit=%d\ncard2_path=%s\n", c->disc, c->scale, c->fullscreen, c->volume, c->mute, c->keyboard[14], c->gamepad[14], c->card1, c->card2,
           c->skip, c->recent[0], (int)c->filter, (int)c->fit, c->card2_path);
}
#ifdef RACE
/* What another start, or the file system, does at the worst moment (RACE in the environment). */
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
int __real_flock(int fd, int how);
int __real_renameat2(int a, const char *from, int b, const char *to, unsigned flags);
int __real_link(const char *from, const char *to);
static int race(const char *name) { const char *r = getenv("RACE"); return r != NULL && strcmp(r, name) == 0; }
int __wrap_flock(int fd, int how) {
    if (race("stale")) {        /* between this start's reading and its lock, another start moved the file and made a fresh one */
        static char from[PC_USER_PATH_MAX], to[PC_USER_PATH_MAX + 16];
        FILE *fresh;
        snprintf(from, sizeof(from), "%s/mml-pc/config-2.0.ini", getenv("XDG_CONFIG_HOME"));
        snprintf(to, sizeof(to), "%s.damaged", from);
        if (rename(from, to) != 0 || (fresh = fopen(from, "wx")) == NULL) abort();
        fputs("# the other start's fresh file\n[audio]\nvolume=77\n", fresh);
        fclose(fresh);
    }
    return __real_flock(fd, how);
}
int __wrap_renameat2(int a, const char *from, int b, const char *to, unsigned flags) {
    if (race("nomove")) { errno = ENOSYS; return -1; }     /* a file system without a rename that refuses an existing name */
    return __real_renameat2(a, from, b, to, flags);
}
int __wrap_link(const char *from, const char *to) {
    if (race("nomove")) { errno = EPERM; return -1; }      /* and without hard links */
    return __real_link(from, to);
}
#endif
/* probe open | create | gone | save VOLUME | identity KNOWN VOLUME INDEX KNOWN VOLUME INDEX; an older program's: write [DISC] (its first start,
 * with DISC also its launcher's Start: the file as that program leaves it) */
int main(int argc, char **argv) {
    PcUserPaths paths;
    static PcUserConfig config;
    static char err[2 * PC_USER_PATH_MAX + 512];
    int created = 0;
#ifdef NEW
    if (argc == 8 && strcmp(argv[1], "identity") == 0) {
        unsigned long long v[6];
        for (int i = 0; i < 6; i++) v[i] = strtoull(argv[2 + i], NULL, 0);
        if (!pc_settings_same_identity) { printf("same=absent\n"); return 0; }
        printf("same=%d\n", pc_settings_same_identity((int)v[0], v[1], v[2], (int)v[3], v[4], v[5]));
        return 0;
    }
#endif
    if (argc < 2 || pc_user_paths(&paths, err, sizeof(err)) != 0) return 2;
#ifdef NEW
    static char notice[2 * PC_USER_PATH_MAX + 512];
    int imported = 0;
    int unsaved = pc_settings_open(&paths, &config, strcmp(argv[1], "open") == 0 ? NULL : &created, &imported, err, sizeof(err), notice,
                                   sizeof(notice));
    printf("unsaved=%d\ncreated=%d\nimported=%d\nnotice=%s\n", unsaved, created, imported, notice);
    if (strcmp(argv[1], "gone") == 0) {     /* the file goes away after the start read it; pc_main looks again (its start without the launcher) */
        static PcUserConfig again;
        int made = 0;
        remove(paths.config);
        printf("again=%d\n", pc_user_config_load(paths.config, &again, &made, err, sizeof(err)));
        printf("made=%d\n", made);
        return 0;
    }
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
    compile_probe(work, ["-DRACE", "-Wl,--wrap=flock", "-Wl,--wrap=renameat2", "-Wl,--wrap=link", *NEW], "race")
    from test_pc_user import OLD_PATH_STUB          # Latin-1 stands for the PC's old code page (OLD_PAGE in the environment)
    (work / "stub.c").write_text(OLD_PATH_STUB)
    compile_probe(work, ["-DPC_OLD_PATH_TEST", work / "stub.c", *NEW], "oldpage")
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
    p = subprocess.run([str(probe), *args], env=env, capture_output=True, timeout=20, **who)    # the limit is also the test "never waits"
    assert p.returncode == code, p
    out = p.stdout.decode("utf-8", "replace")      # a damaged file's value may hold any byte; the tests compare whole files as bytes
    # split at the line feed only: a value read from a damaged file may hold a carriage return, a form feed or another of splitlines' ends
    return dict(line.split("=", 1) for line in out.split("\n") if line), p.stderr.decode("utf-8", "replace")


def folder_report(folder, lock=None, rename=None, link=os.link):
    """What the folder itself answers to the three steps a damaged file's move is made of (settings_open.c: flock, renameat2 with
    RENAME_NOREPLACE, link), asked without the program. '' when the folder has them, else the errno numbers, shortest first:
    `lock N` (no start can have the file to itself), `mv N ln M` (no step that refuses an existing name), `mv N` alone for an errno
    that does not mean "this file system has no such rename" (ENOSYS, EINVAL, EOPNOTSUPP: only after those is the link tried)."""
    import ctypes
    import errno
    import fcntl

    def exclusive_rename(a, b):
        libc = ctypes.CDLL(None, use_errno=True)
        if libc.renameat2(-100, os.fsencode(a), -100, os.fsencode(b), 1) != 0:      # AT_FDCWD, RENAME_NOREPLACE
            raise OSError(ctypes.get_errno(), os.strerror(ctypes.get_errno()))

    lock = lock or (lambda f: fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB))
    rename = rename or exclusive_rename
    a, b, c = folder / "ask-a", folder / "ask-b", folder / "ask-c"
    a.write_bytes(b"x")
    said = []
    try:
        with open(a, "rb") as f:
            try:
                lock(f)
            except OSError as e:
                said.append(f"lock {e.errno}")
        try:
            rename(a, b)
            if not b.exists() or a.exists():
                said.append("mv 0 but the file did not move")
        except OSError as e:
            try:
                link(a, b)
                if e.errno not in (errno.ENOSYS, errno.EINVAL, errno.EOPNOTSUPP):
                    said.append(f"mv {e.errno}")
            except OSError as e2:
                said.append(f"mv {e.errno} ln {e2.errno}")
    finally:
        for path in (a, b, c):
            path.unlink(missing_ok=True)
    return " ".join(said)


def test_folder(home):
    """Asked first, and named shortly so that a gate's last lines show the answer: the made-up folder has a lock and a move that
    refuses an existing name. Without them the program is right to move nothing ("touch nothing"), and every test below that expects
    a moved file is red for the folder's reason, not the program's (tip gate MJS 261227-125902-6eda9b: 23 such tests on one host)."""
    said = folder_report(home)
    if said:
        fs = subprocess.run(["stat", "-f", "-c", "%T", str(home)], capture_output=True, text=True).stdout.strip()
        pytest.fail(f"{said} (errno numbers) in {home}, file system {fs or 'not known'}: this folder cannot hold the moved-file tests")


def refuses(number):
    def step(*_):
        raise OSError(number, os.strerror(number))
    return step


@pytest.mark.parametrize("fault,want", [
    ({"lock": refuses(37)}, "lock 37"),                                       # ENOLCK: a network folder without its lock service
    ({"rename": refuses(38), "link": refuses(1)}, "mv 38 ln 1"),              # no exclusive rename and no link
    ({"rename": refuses(1)}, "mv 1"),                                         # EPERM is not "no such rename": the link is not tried
    ({"lock": refuses(37), "rename": refuses(22), "link": refuses(95)}, "lock 37 mv 22 ln 95"),
    ({"rename": refuses(38)}, ""), ({"rename": refuses(22)}, ""), ({"rename": refuses(95)}, ""),      # the link way is enough
    ({}, ""),
])
def test_planted_fault_the_folders_answer_names_each_missing_step(home, fault, want):
    """The check above can fail: each step refused in turn, and the nearest folders that must still pass."""
    if folder_report(home):
        pytest.skip("this folder lacks a step itself: test_folder says which")
    assert folder_report(home, **fault) == want
    assert sorted(p.name for p in home.iterdir()) == []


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


UNTOUCHED = "No settings are saved this time, and no file was changed."


def tree(root):
    """Everything under `root` as it is now: per name what it is, and for a file its bytes, inode, mode and time of change (a file
    replaced by one with the same bytes is another inode; a temporary file made and removed changes its folder's time)."""
    out = {"": ("folder", root.stat().st_mode, root.stat().st_mtime_ns)}
    for p in sorted(root.rglob("*")):
        st, name = p.lstat(), str(p.relative_to(root))
        if stat.S_ISLNK(st.st_mode):
            out[name] = ("link", os.readlink(p))
        elif stat.S_ISDIR(st.st_mode):
            out[name] = ("folder", st.st_mode, st.st_mtime_ns)
        elif stat.S_ISREG(st.st_mode):
            try:
                data = p.read_bytes()
            except PermissionError:
                data = None
            out[name] = ("file", data, st.st_ino, st.st_mode, st.st_mtime_ns, st.st_size)
        else:
            out[name] = ("special", st.st_mode, st.st_ino)
    return out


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
    # a fresh file at once, also for the start that makes none otherwise (the launcher's, where the player may quit before Start)
    assert sorted(p.name for p in home.iterdir()) == ["config-2.0.ini", "config-2.0.ini.damaged"]
    assert got["created"] == str(int(mode == "create"))
    again, _ = run(probes / "new", home, mode)                           # said once: the next start has nothing to say
    assert again["notice"] == "" and kept.read_bytes() == data
    assert sorted(p.name for p in home.iterdir()) == ["config-2.0.ini", "config-2.0.ini.damaged"]       # one damage, one backup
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
            notice = ("The settings file could not be read (it is not a text file) and stays where it is (Permission denied). "
                      "The game starts with the default settings. " + UNTOUCHED)
        elif state == "closed folder":
            path.write_text(GOOD)
            home.chmod(0)
            notice = "The settings file could not be read (Permission denied). The game starts with the default settings. " + UNTOUCHED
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
        if unsaved == "1":           # said at the start; a save then does nothing and has nothing more to say
            saved, _ = run(probes / "new", home, "save", "60")
            assert saved["save"] == "ok" and saved["notice"] == notice
        else:                       # a good file in a folder that takes no new file: read, and a save says why it failed
            saved, _ = run(probes / "new", home, "save", "60", code=4)
            assert saved["save"].startswith("cannot save config")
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
    why = "it is a folder" if fault == "a folder" else "Permission denied"
    assert got["notice"] == f"The 1.0 settings were not taken over (cannot read the 1.0 settings {old}: {why}). The game starts with the default settings."
    assert got["unsaved"] == "0" and got["created"] == "1" and subset(got, DEFAULTS) == DEFAULTS
    assert (home / "config-2.0.ini").is_file() and old.exists()
    again, _ = run(probes / "new", home, "create")
    assert again["notice"] == ""


@pytest.mark.parametrize("mode", ["open", "create"])
@pytest.mark.parametrize("name", DAMAGED)
def test_a_damaged_1_0_file_is_never_copied_never_changed_and_said_once(probes, home, name, mode):
    """One damage, one message (m7-inimsg20afix1, finding 6): also when the player quits before Start (`open` makes no file otherwise)."""
    data, why = DAMAGED[name]
    old = home / "config.ini"
    old.write_bytes(data)
    before = tree(home)["config.ini"]
    got, _ = run(probes / "new", home, mode)
    assert got["notice"] == f"The 1.0 settings were not taken over (cannot read the 1.0 settings {old}: {why}). The game starts with the default settings."
    assert got["imported"] == "0" and got["unsaved"] == "0" and subset(got, DEFAULTS) == DEFAULTS
    for _ in range(2):
        again, _ = run(probes / "new", home, mode)
        assert again["notice"] == "" and again["unsaved"] == "0"
    now = tree(home)
    assert sorted(now) == ["", "config-2.0.ini", "config.ini"] and now["config.ini"] == before       # no backup of a file that was never touched
    assert b"\0" not in (home / "config-2.0.ini").read_bytes()


def test_a_1_0_file_saved_as_utf16_is_taken_over(probes, home):
    old = home / "config.ini"
    data = ENCODINGS["UTF-16 little-endian (Notepad's Unicode)"]
    old.write_bytes(data)
    got, _ = run(probes / "new", home, "create")
    assert subset(got, WANT) == WANT and got["notice"] == "" and got["imported"] == "1" and old.read_bytes() == data


CARD = (b"MC" + bytes(8190)) * 16            # a made-up memory card: its size and first letters, nothing of a real one
SAME = ("The settings file is the same file as the 1.0 settings file (one is a link to the other). The game starts with the settings in it. "
        + UNTOUCHED)


def unread(why):
    return f"The settings file could not be read ({why}). The game starts with the default settings. " + UNTOUCHED


def stays(why, how):
    return f"The settings file could not be read ({why}) and stays where it is ({how}). The game starts with the default settings. " + UNTOUCHED


def link_to_card(home):
    card = home.parent.parent / "cards/card1.mcd"
    card.parent.mkdir()
    card.write_bytes(CARD)
    (home / "config-2.0.ini").symlink_to(card)
    return DEFAULTS, stays("it is not a text file", "it is a link")


def link_to_card_closed_folder(home):
    out = link_to_card(home)
    home.chmod(0o555)
    return out


def link_to_1_0(home):
    (home / "config.ini").write_text(GOOD)
    (home / "config-2.0.ini").symlink_to("config.ini")
    return WANT, SAME


def link_from_1_0(home):
    (home / "config-2.0.ini").write_text(GOOD)
    (home / "config.ini").symlink_to("config-2.0.ini")
    return WANT, SAME


def second_name(home):
    (home / "config.ini").write_text(GOOD)
    os.link(home / "config.ini", home / "config-2.0.ini")
    return WANT, SAME


def link_to_damaged_1_0(home):
    (home / "config.ini").write_bytes(bytes(64))
    (home / "config-2.0.ini").symlink_to("config.ini")
    return DEFAULTS, SAME.replace("the settings in it", "the default settings")


def link_from_1_0_in_closed_folder(home):
    out = link_from_1_0(home)
    home.chmod(0o555)
    return out


def cannot_be_told(home):
    (home / "config-2.0.ini").write_text(GOOD)
    (home / "config.ini").symlink_to("config.ini")           # a link that goes round: what it is cannot be asked
    return WANT, "The settings file cannot be told from the 1.0 settings file. The game starts with the settings in it. " + UNTOUCHED


def no_free_name(home):
    for n in range(1, 100):
        (home / ("config-2.0.ini.damaged" + (f"-{n}" if n > 1 else ""))).write_text(str(n))
    (home / "config-2.0.ini").write_bytes(bytes(8))
    return DEFAULTS, stays("it is not a text file", "all 99 backup names are taken")


def pipe(home):
    os.mkfifo(home / "config-2.0.ini")
    return DEFAULTS, unread("it is not a regular file")


def link_to_pipe(home):
    os.mkfifo(home / "pipe")
    (home / "config-2.0.ini").symlink_to("pipe")
    return DEFAULTS, unread("it is not a regular file")


def device(home):
    (home / "config-2.0.ini").symlink_to("/dev/null")
    return DEFAULTS, unread("it is not a regular file")


def folder(home):
    (home / "config-2.0.ini").mkdir()
    (home / "config-2.0.ini/inside.txt").write_text("mine")
    return DEFAULTS, unread("it is a folder")


def no_right_to_read(home):
    (home / "config-2.0.ini").write_text(GOOD)
    (home / "config-2.0.ini").chmod(0)
    return DEFAULTS, unread("Permission denied")


def link_to_nothing(home):
    (home / "config-2.0.ini").symlink_to(home / "nowhere.ini")
    return DEFAULTS, unread("it is a link to a file that is not there")


def damaged_behind_a_link(home):
    mine = home.parent.parent / "elsewhere/mine.ini"
    mine.parent.mkdir()
    mine.write_bytes(bytes(64))
    (home / "config-2.0.ini").symlink_to(mine)
    return DEFAULTS, stays("it is not a text file", "it is a link")


NOT_OURS = {
    "a link to a made-up memory card": link_to_card,
    "a link to a memory card, in a folder that takes no file": link_to_card_closed_folder,
    "a link to the 1.0 settings": link_to_1_0,
    "the 1.0 name is a link to the 2.0 file": link_from_1_0,
    "the 1.0 name is a link to the 2.0 file, in a folder that takes no file": link_from_1_0_in_closed_folder,
    "one file under both names": second_name,
    "a link to the 1.0 settings, which are damaged": link_to_damaged_1_0,
    "a 1.0 name that cannot be told apart": cannot_be_told,
    "a damaged file and every backup name taken": no_free_name,
    "a pipe nobody writes to": pipe,
    "a link to a pipe": link_to_pipe,
    "a device": device,
    "a folder": folder,
    "a file that may not be read": no_right_to_read,
    "a link to nothing": link_to_nothing,
    "a damaged file behind a link": damaged_behind_a_link,
}


def changed(before, now):
    return sorted(name for name in before.keys() | now.keys() if before.get(name) != now.get(name))


@pytest.mark.parametrize("name", NOT_OURS)
def test_nothing_is_written_all_session_when_the_settings_are_not_ours_to_write(probes, home, name):
    """m7-inimsg20afix1, findings 1 to 5: the start, a start that would make a file, and a save (pc_user_config_save: the launcher's
    Start, the Options pages and the key bindings all end there) leave every file as it was, the game starts, and it plays with what
    could be read. The one sentence is said by the start; the save has nothing to add."""
    root = home.parent.parent
    try:
        values, notice = NOT_OURS[name](home)
        before = tree(root)
        for args in (("open",), ("create",), ("save", "60"), ("save", "61"), ("open",)):
            got, _ = run(probes / "new", home, *args)
            want = {**values, "volume": args[1]} if args[0] == "save" else values      # the session plays with the change, unsaved
            assert got["notice"] == notice and (got["unsaved"], got["created"], got["imported"]) == ("1", "0", "0"), (args, got)
            assert subset(got, want) == want and got.get("save") == ("ok" if args[0] == "save" else None), (args, got)
            assert tree(root) == before, (args, changed(before, tree(root)))
    finally:
        home.chmod(0o755)


@pytest.mark.parametrize("ours", [False, True])
def test_a_file_that_goes_away_is_made_again_only_when_the_session_saves(probes, home, ours):
    """The second look of a start without the launcher (pc_main.c: pc_user_config_load with `created` when the file is not there): in a
    session that saves nothing it makes no file either; the nearest case that must still make one is a session whose file was its own."""
    if ours:
        (home / "config-2.0.ini").write_text(GOOD)
        notice = ""
    else:
        _, notice = no_right_to_read(home)
    got, _ = run(probes / "new", home, "gone")
    assert got["notice"] == notice and got["unsaved"] == ("0" if ours else "1")
    assert (got["again"], got["made"]) == ("0", "1" if ours else "0")
    assert sorted(p.name for p in home.iterdir()) == (["config-2.0.ini"] if ours else [])


def test_a_link_to_good_settings_elsewhere_is_used_as_always(probes, home):
    """The nearest link that must still be written through: a player who keeps the settings in another folder."""
    mine = home.parent.parent / "elsewhere/mine.ini"
    mine.parent.mkdir()
    mine.write_text(GOOD)
    (home / "config-2.0.ini").symlink_to(mine)
    got, _ = run(probes / "new", home, "create")
    assert got["notice"] == "" and got["unsaved"] == "0" and subset(got, WANT) == WANT
    got, _ = run(probes / "new", home, "save", "60")
    assert got["save"] == "ok" and "volume=60" in mine.read_text() and (home / "config-2.0.ini").is_symlink()
    assert sorted(p.name for p in home.iterdir()) == ["config-2.0.ini"]


@pytest.mark.parametrize("kind", ["a pipe", "a link to a pipe"])
@pytest.mark.parametrize("mode", ["open", "create"])
def test_a_pipe_at_the_1_0_name_never_blocks_the_first_start(probes, home, kind, mode):
    old = home / "config.ini"
    if kind == "a pipe":
        os.mkfifo(old)
    else:
        os.mkfifo(home / "pipe")
        old.symlink_to("pipe")
    before = tree(home)
    got, _ = run(probes / "new", home, mode)             # run()'s time limit is the test: nobody ever writes to the pipe
    assert got["notice"] == (f"The 1.0 settings were not taken over (cannot read the 1.0 settings {old}: it is not a regular file). "
                             "The game starts with the default settings.")
    assert got["unsaved"] == "0" and got["imported"] == "0" and subset(got, DEFAULTS) == DEFAULTS
    again, _ = run(probes / "new", home, mode)
    assert again["notice"] == ""
    now = tree(home)
    assert sorted(now) == sorted([*before, "config-2.0.ini"]) and all(now[n] == before[n] for n in before if n != "")


LIMIT = 1024 * 1024         # written down here: docs/start-messages.md, "The 1.0 settings"


@pytest.mark.parametrize("size", [LIMIT, LIMIT + 1])
def test_the_1_0_file_is_taken_over_up_to_a_size_and_not_beyond(probes, home, size):
    head = b"[audio]\nvolume=35\n"
    data = head + b"# pad\n" * ((size - len(head)) // 6)
    data += b";" * (size - len(data))
    old = home / "config.ini"
    old.write_bytes(data)
    got, _ = run(probes / "new", home, "create")
    if size == LIMIT:
        assert got["notice"] == "" and got["imported"] == "1" and got["volume"] == "35" and (home / "config-2.0.ini").read_bytes() == data
    else:
        assert got["notice"] == (f"The 1.0 settings were not taken over (cannot read the 1.0 settings {old}: it is too large). "
                                 "The game starts with the default settings.")
        assert got["imported"] == "0" and got["volume"] == "100" and (home / "config-2.0.ini").stat().st_size < 4096
    assert old.read_bytes() == data


IDENTITIES = [      # (known, volume, index) twice -> the answer
    ((1, 7, 0x00010002, 1, 7, 0x00020001), "0"),        # two files of one volume whose indices are the same number once folded to 16 bits
    ((1, 7, 0x00010002, 1, 7, 0x00010002), "1"),
    ((1, 7, 0x100000002, 1, 7, 0x000000002), "0"),      # they differ above 32 bits only
    ((1, 7, 5, 1, 8, 5), "0"),                          # the same index on another volume
    ((0, 7, 5, 1, 7, 5), "-1"), ((1, 7, 5, 0, 7, 5), "-1"), ((0, 0, 0, 0, 0, 0), "-1"), ((0, 7, 5, 0, 8, 6), "-1"),
]


@pytest.mark.parametrize("numbers,want", IDENTITIES)
def test_two_files_are_one_only_by_their_whole_identity_and_unknown_is_not_no(probes, home, numbers, want):
    """Finding 3: Windows gives a 64-bit file index, of which the C library's st_ino is a 16-bit fold."""
    got, _ = run(probes / "new", home, "identity", *map(str, numbers))
    assert got["same"] == want


def test_the_first_pair_of_identities_is_a_collision_of_the_16_bit_fold():
    def fold(index):
        return (index ^ index >> 16 ^ index >> 32 ^ index >> 48) & 0xFFFF
    (_, _, a, _, _, b), want = IDENTITIES[0]
    assert a != b and fold(a) == fold(b) and want == "0"


def damaged_home(home):
    data = bytes(range(256))
    (home / "config-2.0.ini").write_bytes(data)
    return data


def test_a_damaged_file_another_start_is_busy_with_is_left_alone(probes, home):
    """Finding 4: the judging and the move are one start's at a time (a lock on the file itself, never waited for)."""
    import fcntl
    data = damaged_home(home)
    before = tree(home)
    with open(home / "config-2.0.ini", "rb") as other:
        fcntl.flock(other, fcntl.LOCK_EX)
        got, _ = run(probes / "new", home, "create")
        assert got["notice"] == stays("it is not a text file", "another copy of the game is using it") and got["unsaved"] == "1"
        saved, _ = run(probes / "new", home, "save", "60")
        assert saved["save"] == "ok" and tree(home) == before
    got, _ = run(probes / "new", home, "create")         # the other start is gone: now it is moved, once
    assert got["notice"] == kept_notice("it is not a text file", home / "config-2.0.ini.damaged")
    assert (home / "config-2.0.ini.damaged").read_bytes() == data


def test_a_file_another_start_replaced_after_it_was_read_is_never_moved(probes, home):
    """The interleaving itself, forced: this start has read the damaged file; before its lock, another start moves that file aside and
    makes its fresh one (the probe's wrapped flock does both). This start must not take the fresh file for the damaged one."""
    data = damaged_home(home)
    got, _ = run(probes / "race", home, "create", RACE="stale")
    assert got["notice"] == stays("it is not a text file", "it changed while it was read") and got["unsaved"] == "1"
    assert sorted(p.name for p in home.iterdir()) == ["config-2.0.ini", "config-2.0.ini.damaged"]
    assert (home / "config-2.0.ini.damaged").read_bytes() == data
    assert (home / "config-2.0.ini").read_bytes() == b"# the other start's fresh file\n[audio]\nvolume=77\n"
    assert subset(got, DEFAULTS) == DEFAULTS


def test_without_a_move_that_refuses_an_existing_name_nothing_is_moved(probes, home):
    """A file system with neither renameat2(RENAME_NOREPLACE) nor hard links: a plain rename could replace another start's backup."""
    data = damaged_home(home)
    before = tree(home)
    got, _ = run(probes / "race", home, "create", RACE="nomove")
    assert got["notice"] == stays("it is not a text file", "this folder has no safe way to rename a file") and got["unsaved"] == "1"
    assert tree(home) == before
    got, _ = run(probes / "race", home, "create")        # the same probe without the fault moves it: the wraps refuse nothing by themselves
    assert got["notice"] == kept_notice("it is not a text file", home / "config-2.0.ini.damaged")
    assert (home / "config-2.0.ini.damaged").read_bytes() == data


def test_two_starts_at_once_keep_one_damaged_file_and_both_start(probes, home):
    data = bytes(range(256))
    moved_by = []
    for round_ in range(30):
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
        names = sorted(p.name for p in home.iterdir())
        # one backup, the damaged file whole, and never a second one (a fresh file set aside by a late start)
        assert names == ["config-2.0.ini", "config-2.0.ini.damaged"], (round_, names)
        assert (home / "config-2.0.ini.damaged").read_bytes() == data and b"\0" not in (home / "config-2.0.ini").read_bytes()
        moved = [o for o in outs if "The old file is kept as" in o]
        assert len(moved) == 1 and "unsaved=0" in moved[0], (round_, outs)
        for o in outs:
            late = any(f"stays where it is ({why})" in o for why in ("another copy of the game is using it", "it changed while it was read"))
            assert ("unsaved=1" in o) == late and (late or "unsaved=0" in o), (round_, o)
        moved_by.append(outs.index(moved[0]))
    print("the start that moved the file, per round:", moved_by)


def test_a_utf16_file_keeps_its_paths_as_unicode_also_after_a_save(probes, home):
    """Finding 7. A PC whose old code page is not UTF-8 (the probe's stand-in: Latin-1). A UTF-16 file says what its letters are, so its
    paths are never read as the old code page's bytes; the plain UTF-8 file a save writes says so on each path's line."""
    files = home.parent.parent / "files"
    files.mkdir()
    for name in ("\u00e9.mcd", "\u00c3\u00a9.mcd", "\u00e9 2.mcd", "\u00c3\u00a9 2.mcd", "\u00e9.chd", "\u00c3\u00a9.chd"):
        (files / name).write_bytes(name.encode("utf-8"))            # each file holds its own name
    text = f"[game]\r\ndisc={files}/\u00e9.chd\r\n[cards]\r\ncard1={files}/\u00e9.mcd\r\ncard2=1\r\ncard2_path={files}/\u00e9 2.mcd\r\n[audio]\r\nvolume=35\r\n"
    unicode_ = {"disc": f"{files}/\u00e9.chd", "card1": f"{files}/\u00e9.mcd", "card2_path": f"{files}/\u00e9 2.mcd"}
    path = home / "config-2.0.ini"
    for mark, encoding in ((b"\xff\xfe", "utf-16-le"), (b"\xfe\xff", "utf-16-be")):
        path.write_bytes(mark + text.encode(encoding))
        got, _ = run(probes / "oldpage", home, "open", OLD_PAGE="1252")
        assert subset(got, unicode_) == unicode_ and got["notice"] == "", encoding
        got, _ = run(probes / "oldpage", home, "save", "60", OLD_PAGE="1252")
        assert got["save"] == "ok"
        lines = path.read_bytes().decode("utf-8").split("\r\n")
        for key in unicode_:
            at = next(i for i, line in enumerate(lines) if line.startswith(key + "="))
            assert "# mml-pc: UTF-8 path" in lines[max(0, at - 2):at], (encoding, key, lines)
        got, _ = run(probes / "oldpage", home, "open", OLD_PAGE="1252")
        assert subset(got, unicode_) == unicode_ and got["volume"] == "60", encoding
    # the nearest file that is still read as 1.0.1 wrote it: the same text in plain bytes without a mark names the old code page's files
    path.write_bytes(text.encode("utf-8"))
    got, _ = run(probes / "oldpage", home, "open", OLD_PAGE="1252")
    assert got["card1"] == f"{files}/\u00c3\u00a9.mcd" and got["card2_path"] == f"{files}/\u00c3\u00a9 2.mcd" and got["disc"] == f"{files}/\u00c3\u00a9.chd"


# --- the twin with known values (m7-inimsg20afix1, finding 12) ---------------------------------------------------------------------------
# Each assignment: the section, the line, and what the probe must then print (written down here, not taken from the program).
ASSIGN = [("game", "scale={}", "scale", ["2", "3", "4"]), ("audio", "volume={}", "volume", [str(n) for n in range(0, 101, 7)]),
          ("audio", "mute={}", "mute", ["0", "1"]), ("launcher", "skip={}", "skip", ["0", "1"]), ("cards", "card2={}", "card2", ["0", "1"]),
          ("keyboard", "cross={}", "cross", ["K", "J", "X", "Z"]), ("gamepad", "cross={}", "pad_cross", ["east", "south", "west"]),
          ("game", "disc={}", "disc", ["/games/a.chd", DISC, "/d/Mega Man.cue"])]
LETTERS = "abcdefghijklmnopqrstuvwxyz \u00e9\u30ed0123456789.,:!?/<>()*&%$"


def noise(rng, section_end):
    """Lines that change no value, by the file's own rules (docs/playing.md): a comment, an empty line, a line without `=` that is no
    section, a key this program does not know. An unknown section takes the keys after it, so it stands only where a section follows."""
    words = "".join(rng.choice(LETTERS) for _ in range(rng.randrange(1, 30)))
    kinds = ["# " + words, "; " + words, "", "   ", "x" + words, f"zz_{rng.randrange(99)}={words}"]
    if section_end:
        kinds += [f"[future{rng.randrange(9)}]\nnew=1\nvolume=1\nscale=1"]
    return rng.choice(kinds)


def known_file(rng):
    """(the file's bytes, the same without the noise, the values it sets)"""
    lines, clean, want = [], [], {}
    for _ in range(rng.randrange(1, 9)):
        section, line, name, values = rng.choice(ASSIGN)
        value = rng.choice(values)
        for _ in range(rng.randrange(3)):
            lines.append(noise(rng, True))
        lines.append(f"[{section}]")
        for _ in range(rng.randrange(3)):
            lines.append(noise(rng, False))
        lines.append(line.format(value))
        clean += [f"[{section}]", line.format(value)]
        want[name] = value                # the last one counts
    for _ in range(rng.randrange(3)):
        lines.append(noise(rng, False))
    end = rng.choice(["\n", "\r\n"])
    mark, encoding = rng.choice([(b"", "utf-8"), (b"\xef\xbb\xbf", "utf-8"), (b"\xff\xfe", "utf-16-le"), (b"\xfe\xff", "utf-16-be")])
    text = end.join("\n".join(lines).split("\n")) + rng.choice(["", end])
    return mark + text.encode(encoding), ("\n".join(clean) + "\n").encode("utf-8"), want


def test_twin_known_values_among_noise_are_the_values_of_the_file_without_the_noise(probes, home, tmp_path):
    """The definition: lines that are no setting change no setting. A file of known assignments with such lines among them reads as the
    same assignments alone (its twin), value for value, and both as the values written down in ASSIGN; it is read where it is.
    Fixed seeds; the first file that breaks it is printed."""
    import random
    twin_home = tmp_path / "twin/config/mml-pc"
    twin_home.mkdir(parents=True)
    (tmp_path / "twin").chmod(0o755)
    path, seen = home / "config-2.0.ini", set()
    for seed in range(150):
        data, clean, want = known_file(random.Random(seed))
        path.write_bytes(data)
        (twin_home / "config-2.0.ini").write_bytes(clean)
        got, _ = run(probes / "new", home, "open")
        twin, _ = run(probes / "new", twin_home, "open")
        where = f"seed {seed}: {data[:300]!r} ({len(data)} bytes)"
        assert got["notice"] == "" and got["unsaved"] == "0" and path.read_bytes() == data and [p.name for p in home.iterdir()] == ["config-2.0.ini"], where
        assert subset(got, want) == want, (where, subset(got, want), want)
        assert got == twin, (where, sorted(k for k in got if got[k] != twin[k]))
        seen |= set(want)
    assert seen == {name for _, _, name, _ in ASSIGN}       # every value was among them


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
