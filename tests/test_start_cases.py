"""tools/pc/start_cases.py's rules (m7-inimsg20a), on results kept from real runs of the tool: tests/data/start_cases/linux.json is the
result.json of `start_cases.py run --case ...` for the cases in CASES (an MJS job at the commit before these files' own, the real pc_game and launcher with the
disc), windows.json that of `start_cases.py windows` (MJS 261227-004656-5ffabf, the pc_game.exe of 8b960e39b3). They hold the programs' text and the made-up settings files, no game data.

Every rule is shown a result with one planted fault, and the tool is started the way its callers start it (`judge FILE`). The counts of
checks are written here from the lines those runs printed, not taken from the tool.
"""
import copy
import json
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import start_cases as sc  # noqa: E402

DATA = ROOT / "tests/data/start_cases"
TOOL = ROOT / "tools/pc/start_cases.py"
CASES = ["first", "binary", "read-only-folder", "link-to-1.0", "folder-is-file", "two", "no-launcher", "disc-gone"]
INI, KEPT, CARD = "cfg/mml-pc/config-2.0.ini", "cfg/mml-pc/config-2.0.ini.damaged", "data/mml-pc/card1-2.0.mcd"


def load(name):
    return json.loads((DATA / name).read_text(encoding="utf-8"))


def red(result, only=None):
    return sorted({(name, check) for name, check, ok, _ in sc.judge(copy.deepcopy(result), only).rows if not ok})


def test_the_kept_linux_run_passes_every_check():
    result = load("linux.json")
    rows = sc.judge(copy.deepcopy(result), CASES).rows
    assert [r for r in rows if not r[2]] == []
    assert len(rows) == LINUX_CHECKS and len({r[0] for r in rows}) == LINUX_RUNS


def test_the_kept_windows_run_passes_every_check():
    result = load("windows.json")
    assert result["system"] == "windows"
    rows = sc.judge(copy.deepcopy(result)).rows
    assert [r for r in rows if not r[2]] == []
    assert len(rows) == WINDOWS_CHECKS


# the lines `start-cases: PASS (N of N checks, M case runs)` of the two kept runs
LINUX_CHECKS, LINUX_RUNS = 180, 14
WINDOWS_CHECKS = 363


def run_of(result, case, run):
    return result["cases"][case]["runs"][run]


def edit(case, run, key, old, new):
    def change(result):
        r = run_of(result, case, run)
        assert old in r[key], (case, run, key, old)
        r[key] = r[key].replace(old, new)
    return change


def end(case, path, **values):
    def change(result):
        files = result["cases"][case]["kept"]["end"]
        assert path in files, (case, sorted(files))
        if values:
            files[path].update(values)
        else:
            del files[path]
    return change


def state(case, run, **values):
    def change(result):
        run_of(result, case, run).update(values)
    return change


def both_refused(result):
    head, head2 = run_of(result, "two.two", "head"), run_of(result, "two.two", "head2")
    loser = head if head["exit"] == 2 else head2
    for r in (head, head2):
        r.update(exit=2, out=loser["out"], err=loser["err"])


def second_copy(old, new):
    """Change the line of the copy that came second (which of the two that is differs from run to run)."""
    def change(result):
        lost = [n for n in ("head", "head2") if run_of(result, "two.two", n)["exit"] == 2]
        assert len(lost) == 1, lost
        edit("two.two", lost[0], "err", old, new)(result)
    return change


PLAYS_OR_SAYS = {"head: plays, or says that the other copy has the card", "head2: plays, or says that the other copy has the card"}
NO_OTHER_LINE = {"head: no other line sends the player to a file", "head2: no other line sends the player to a file"}


# What the copy that came second said and wrote in the first Windows run (MJS 261227-004305-acc0db, the same folder): in the kept run both
# copies played, so the refusal is put back from that run, and must pass as it is before a fault is planted in it.
WINDOWS_IN_USE = "the card is already in use. Close the other copy of the game first"
LINUX_IN_USE = "the card is in use by another instance (it holds the lock on the card's .lock file)"
REFUSED_ERR = "pc_game: setup error: --card1: C:/MML1/mml-inimsg20a/sc20/two.two/data/mml-pc/card1-2.0.mcd: " + WINDOWS_IN_USE + "\r\n"


def second_copy_refused(result):
    r = run_of(result, "two.two", "head2")
    assert r["exit"] == 0 and "frames 3 reached" in r["out"]
    r.update(exit=2, err=REFUSED_ERR, out=r["out"].split("pc_game: fast loading: on\r\n")[0] + "pc_game: fast loading: on\r\n")
    assert red(result) == [], red(result)


def test_a_second_copy_that_windows_refused_passes_with_windows_words():
    result = load("windows.json")
    second_copy_refused(result)
    assert WINDOWS_IN_USE in run_of(result, "two.two", "head2")["err"] and WINDOWS_IN_USE in sc.IN_USE["windows"]


def twice(result):
    r = run_of(result, "binary.game", "auto1")
    line = next(line for line in r["err"].splitlines() if "could not be read" in line)
    r["err"] = line + "\n" + r["err"]


def again(result):
    run_of(result, "binary.game", "auto2")["err"] = run_of(result, "binary.game", "auto1")["err"]


# name: (the planted fault, the case run it is in, the check that must refuse it)
FAULTS = {
    "a case run is missing from the result": (lambda r: r["cases"].pop("binary.game"), "binary.game", "carried out"),
    "a start was stopped at its limit": (state("first.game", "auto1", why="limit"), "first.game", "every start ended by itself"),
    "a start has no record": (lambda r: r["cases"]["first.game"]["runs"].pop("head"), "first.game", "every start ended by itself"),
    "the files were not listed at the end": (lambda r: r["cases"]["first.game"]["kept"].pop("end"), "first.game", "every start ended by itself"),
    "a setup step failed": (lambda r: r["cases"]["binary.game"]["errors"].append("mode cfg: Operation not permitted"), "binary.game", "set up"),
    "the notice is one word off": (edit("binary.game", "auto1", "err", "is kept as", "was kept as"), "binary.game",
                                   "the first start says exactly this, once"),
    "the notice is said twice": (twice, "binary.game", "the first start says exactly this, once"),
    "the notice is not said": (edit("binary.game", "auto1", "err", "pc_game: The settings file", "pc_game: the file"), "binary.game",
                               "the first start says exactly this, once"),
    "the second start says it again": (again, "binary.game", "the second start says"),
    "a start that cannot save says nothing the third time": (edit("read-only-folder.game", "head", "err", "pc_game: The settings file", "pc_game: a file"),
                                                             "read-only-folder.game", "the third start says"),
    "the kept file differs by a byte": (end("binary.game", KEPT, sha="0" * 64), "binary.game", "the old file is kept, every byte"),
    "the kept file is gone": (end("binary.game", KEPT), "binary.game", "the old file is kept, every byte"),
    "the kept file became a folder": (end("binary.game", KEPT, kind="folder"), "binary.game", "the old file is kept, every byte"),
    "a damaged file that could not be moved was changed": (end("read-only-folder.game", INI, sha="0" * 64), "read-only-folder.game",
                                                           "the old file is kept, every byte"),
    "the file in the folder's place was changed": (end("folder-is-file.game", "cfg/mml-pc", sha="0" * 64), "folder-is-file.game",
                                                   "the old file is kept, every byte"),
    "the link was replaced by a file": (end("link-to-1.0.game", KEPT, kind="file"), "link-to-1.0.game", "the link is kept under the other name"),
    "the 1.0 file was written": (end("link-to-1.0.game", "cfg/mml-pc/config.ini", sha="0" * 64), "link-to-1.0.game", "the 1.0 file is as it was"),
    "no card was made": (end("first.game", CARD), "first.game", "the player's card was made"),
    "the card is cut short": (end("first.game", CARD, size=4096), "first.game", "the player's card was made"),
    "the game ended with an error": (state("first.game", "head", exit=1), "first.game", "the game plays"),
    "the game never reached its passes": (edit("first.game", "head", "out", "frames 3 reached", "frames 2 reached"), "first.game", "the game plays"),
    "the start was refused for the settings": (edit("binary.game", "auto1", "err", "pc_game: setup error: launcher: SDL_Init",
                                                    "pc_game: setup error: player settings: cannot read config\npc_game: setup error: launcher: SDL_Init"),
                                               "binary.game", "auto1: the start reaches the launcher, not a refusal"),
    "the start never reached the launcher": (edit("first.game", "auto2", "err", "launcher: SDL_Init", "the window: SDL_Init"), "first.game",
                                             "auto2: the start reaches the launcher, not a refusal"),
    "a line sends the player to the file": (edit("first.game", "head", "err", "pc_game: audio:", "pc_game: edit /home/me/.config/mml-pc/config-2.0.ini\npc_game: audio:"),
                                            "first.game", "head: no other line sends the player to a file"),
    "the launcher did not start the game": (edit("first.launcher", "launch", "out", "result=Start", "result=Quit"), "first.launcher", "the launcher answers"),
    "the launcher ended with an error": (edit("first.launcher", "launch", "out", "result=Start", "result=error: Create launcher window"),
                                         "first.launcher", "the launcher answers"),
    "the launcher shows another notice": (edit("binary.launcher", "launch", "out", "shown=The settings file", "shown=A settings file"),
                                          "binary.launcher", "the launcher shows the notice above Start"),
    "the launcher shows no notice": (edit("binary.launcher", "launch", "out", "shown=The settings file", "shown=\nwas=The settings file"),
                                     "binary.launcher", "the launcher shows the notice above Start"),
    "the launcher shows a notice with nothing to say": (edit("first.launcher", "launch", "out", "shown=", "shown=The settings file could not be read."),
                                                        "first.launcher", "the launcher shows the notice above Start"),
    "the launcher's terminal lacks the notice": (edit("binary.launcher", "launch", "err", "pc_game: The settings file", "pc_game: the file"),
                                                 "binary.launcher", "the terminal has the same notice"),
    "Start that cannot save says nothing": (edit("read-only-folder.launcher", "launch", "out", "unsaved=These settings could not be saved", "unsaved=\nwas="),
                                            "read-only-folder.launcher", "Start that cannot save says so and the second Start plays"),
    "Start says it cannot save although it can": (edit("first.launcher", "launch", "out", "unsaved=", "unsaved=These settings could not be saved (x). Press Start again to play without saving them."),
                                                  "first.launcher", "Start that cannot save says so and the second Start plays"),
    "the next launcher repeats a notice that was said": (edit("binary.launcher", "again", "out", "shown=", "shown=The settings file could not be read."),
                                                         "binary.launcher", "the next launcher shows"),
    "the launcher was not pictured": (end("first.launcher", "launcher.bmp"), "first.launcher", "the launcher was pictured"),
    "the launcher has another volume than the file": (edit("link-to-1.0.launcher", "launch", "out", "loaded_volume=35", "loaded_volume=100"),
                                                      "link-to-1.0.launcher", "the launcher has the file's volume"),
    "after Start the game does not play": (state("first.launcher", "head", exit=2), "first.launcher", "after Start the game plays from the saved settings"),
    "a missing disc shows the first-start line, not the reason": (edit("disc-gone.launcher", "launch", "out", "disc_status=disc page: ", "disc_status=disc page: Select a CHD or CUE image.\nwas="),
                                                                  "disc-gone.launcher", "the launcher opens on the disc page with the reason"),
    "a missing disc opens another page": (edit("disc-gone.launcher", "launch", "out", "disc_status=disc page: ", "disc_status=another page: "),
                                          "disc-gone.launcher", "the launcher opens on the disc page with the reason"),
    "a missing disc is not named at a headless start": (edit("disc-gone.game", "head", "err", "MML.chd: ", "MML.chd is "), "disc-gone.game",
                                                        "without a disc the start says why"),
    "a missing disc plays all the same": (state("disc-gone.game", "head", exit=0), "disc-gone.game", "without a disc the start says why"),
    "neither of two copies plays": (both_refused, "two.two", "at least one copy plays"),
    "neither of two copies says the notice": (lambda r: [edit("two.two", n, "err", "pc_game: The settings file", "pc_game: the file")(r)
                                                         for n in ("head", "head2") if "pc_game: The settings file" in run_of(r, "two.two", n)["err"]],
                                              "two.two", "one of them says the notice"),
    "the second copy stops for another reason": (second_copy("in use by another instance", "damaged"), "two.two", PLAYS_OR_SAYS),
    # the one line about a player's file that the second copy may say is the card's lock: the nearest lines that are not it
    "the second copy's line names the settings file, not the card": (second_copy("card1-2.0.mcd: the card is in use", "config-2.0.ini: the card is in use"),
                                                                     "two.two", NO_OTHER_LINE),
    "the second copy's line is no refusal of the start": (second_copy("pc_game: setup error: ", "pc_game: see the file: "), "two.two", NO_OTHER_LINE),
    "the second copy's line names a second file": (second_copy("pc_game: setup error: ", "pc_game: setup error: /home/me/.config/mml-pc/config-2.0.ini: "),
                                                   "two.two", NO_OTHER_LINE),
    "the line without the launcher names the file": (edit("no-launcher.bypass", "bypass", "err", "See ", "No disc selected in /home/me/.config/mml-pc/config-2.0.ini. See "),
                                                     "no-launcher.bypass", "bypass: one line that names no file and says what to do"),
    "the start without the launcher says two lines": (edit("no-launcher.bypass", "headless", "err", "pc_game: No disc", "pc_game: something else\npc_game: No disc"),
                                                      "no-launcher.bypass", "headless: one line that names no file and says what to do"),
    "no settings file was made for the launcher": (end("no-launcher.bypass", INI), "no-launcher.bypass", "a settings file was made for the launcher to fill"),
}


@pytest.mark.parametrize("name", FAULTS)
def test_each_rule_refuses_its_planted_fault(name):
    plant, case, check = FAULTS[name]
    result = load("linux.json")
    assert red(result, CASES) == []
    plant(result)
    got = red(result, CASES)
    assert got and {n for n, _ in got} == {case}, got                    # red, and only in the case run that was changed
    if isinstance(check, set):      # the copy that came second: either of its two rows, by which copy that was
        assert len({c for _, c in got} & check) == 1, got
    else:
        assert (case, check) in got, got


# Windows' own expectations (the cases' `windows` fields), each with the nearest result that must still be refused there
WINDOWS_FAULTS = {
    "Linux's words for a folder that takes no file": (
        edit("read-only-folder.game", "auto1", "err", "). The game starts with the default settings. The old file is kept as",
             ") and could not be moved aside (Permission denied). The game starts with the default settings and cannot save them. Was"),
        "read-only-folder.game", "the first start says exactly this, once"),
    "the start that cannot make the file says nothing": (edit("read-only-folder.game", "head", "err", "pc_game: The settings cannot be saved", "pc_game: saved"),
                                                         "read-only-folder.game", "the third start says"),
    "the second start repeats the notice": (lambda r: run_of(r, "read-only-folder.game", "auto2").update(err=run_of(r, "read-only-folder.game", "auto1")["err"]),
                                            "read-only-folder.game", "the second start says"),
    "the moved file differs by a byte": (end("read-only-folder.game", KEPT, sha="0" * 64), "read-only-folder.game", "the old file is kept, every byte"),
    "the file nobody may read is gone": (end("closed-folder.game", KEPT), "closed-folder.game", "the old file is kept, every byte"),
    "the closed folder was not closed": (lambda r: r["cases"]["closed-folder.game"]["errors"].append("mode cfg/mml-pc: the folder is still open: a file can be made"),
                                         "closed-folder.game", "set up"),
    "Linux's words for a file in the folder's place": (edit("folder-is-file.game", "head", "err", "cannot create player directory", "cannot open config"),
                                                       "folder-is-file.game", "the third start says"),
    "a file in the folder's place says a notice at the first start": (
        edit("folder-is-file.game", "auto1", "err", "pc_game: setup error: launcher", "pc_game: The settings cannot be saved (x). The game starts with the default settings.\npc_game: setup error: launcher"),
        "folder-is-file.game", "the first start says exactly this, once"),
    "the 1.0 file was written": (end("from-1.0.game", "cfg/mml-pc/config.ini", sha="0" * 64), "from-1.0.game", "the 1.0 file is as it was"),
    "the second copy says Linux's words": (lambda r: (second_copy_refused(r), edit("two.two", "head2", "err", WINDOWS_IN_USE, LINUX_IN_USE)(r)),
                                           "two.two", PLAYS_OR_SAYS | NO_OTHER_LINE),
}


@pytest.mark.parametrize("name", WINDOWS_FAULTS)
def test_each_windows_expectation_refuses_its_planted_fault(name):
    plant, case, check = WINDOWS_FAULTS[name]
    result = load("windows.json")
    assert red(result) == []
    plant(result)
    got = red(result)
    assert got and {n for n, _ in got} == {case}, got
    if isinstance(check, set):
        assert {c for _, c in got} <= check and {c for _, c in got} & PLAYS_OR_SAYS, got
    else:
        assert (case, check) in got, got


def test_a_linux_result_is_not_judged_by_the_windows_fields():
    """The same fault the other way round: Windows' words in the Linux run of a case that has Windows fields are refused."""
    result = load("linux.json")
    edit("read-only-folder.game", "head", "err", "pc_game: The settings file could not be read (it is not a text file) and could not be moved aside (Permission denied). The game starts with the default settings and cannot save them.",
         "pc_game: The settings cannot be saved (cannot open config /x/cfg/mml-pc/config-2.0.ini: Permission denied). The game starts with the default settings.")(result)
    assert ("read-only-folder.game", "the third start says") in red(result, CASES)


def test_the_windows_users_own_folder_changed_is_refused():
    result = load("windows.json")
    result["own"] = "CHANGED"
    assert ("windows", "the Windows user's own player folder is as it was") in red(result)
    del result["own"]
    assert ("windows", "the Windows user's own player folder is as it was") in red(result)


def test_a_windows_result_is_judged_with_either_slash():
    """The program joins its names with /, Windows gives \\: the rules read both as one path."""
    result = load("windows.json")
    assert any("\\" in case["root"] for case in result["cases"].values())
    assert red(result) == []


def test_only_the_asked_cases_are_judged_and_a_case_not_run_is_never_a_pass():
    result = load("linux.json")
    names = {r[0] for r in sc.judge(copy.deepcopy(result), ["first"]).rows}
    assert names == {"first.game", "first.launcher"}
    # the whole table against a result that holds eight cases: every other case says so
    missing = {name for name, check in red(result) if check == "carried out"}
    want = {f"{c['id']}.{flow}" for c in sc.cases() if "linux" in c["systems"] and c["id"] not in CASES for flow in c["flows"]}
    assert missing == want and len(want) >= 30


def judge_file(path, *more):
    return subprocess.run([sys.executable, str(TOOL), "judge", str(path), *more], capture_output=True, text=True, timeout=120)


def test_the_tool_itself_judges_a_kept_result(tmp_path):
    args = [a for case in CASES for a in ("--case", case)]
    p = judge_file(DATA / "linux.json", *args, "--table", str(tmp_path / "table.md"))
    assert p.returncode == 0 and p.stdout.splitlines()[-1] == f"start-cases: PASS ({LINUX_CHECKS} of {LINUX_CHECKS} checks, {LINUX_RUNS} case runs)", p.stdout[-400:]
    table = (tmp_path / "table.md").read_text()
    assert "| binary: not a text file | game auto1 | 2 | pc_game: The settings file could not be read (it is not a text file)." in table
    result = load("linux.json")
    FAULTS["the kept file differs by a byte"][0](result)
    (tmp_path / "bad.json").write_text(json.dumps(result))
    p = judge_file(tmp_path / "bad.json", *args)
    assert p.returncode == 1 and "start-cases: binary.game: the old file is kept, every byte: FAIL" in p.stdout
    assert p.stdout.splitlines()[-1] == f"start-cases: FAIL ({LINUX_CHECKS - 1} of {LINUX_CHECKS} checks, {LINUX_RUNS} case runs)"


@pytest.mark.parametrize("name, text", [
    ("no file", None), ("an empty file", ""), ("cut in the middle", '{"system": "linux", "cases": {"first.game": {"root"'),
    ("another JSON value", "[1, 2]"), ("no cases", '{"system": "linux"}'), ("cases that are a list", '{"system": "linux", "cases": []}'),
    ("another system", '{"system": "macos", "cases": {}}'), ("a case run without its parts", '{"system": "linux", "cases": {"first.game": {}}}'),
])
def test_a_result_the_tool_cannot_read_is_a_setup_error_never_a_pass(tmp_path, name, text):
    path = tmp_path / "result.json"
    if text is not None:
        path.write_text(text)
    p = judge_file(path)
    assert p.returncode == 2 and p.stderr.startswith("start-cases: setup error: ") and "PASS" not in p.stdout, (p.stdout[-300:], p.stderr)


def test_a_result_without_any_case_run_fails_every_case():
    p_rows = sc.judge({"system": "linux", "cases": {}}).rows
    assert p_rows and all(not ok and check == "carried out" for _, check, ok, _ in p_rows)
    assert sc.verdict(sc.Rows()) == 1                                   # no check at all is a FAIL too


def test_a_run_needs_its_disc_and_its_programs(tmp_path):
    p = subprocess.run([sys.executable, str(TOOL), "run", "--disc", str(tmp_path / "none.chd"), "--out", str(tmp_path / "out")],
                       capture_output=True, text=True, timeout=120)
    assert p.returncode == 2 and "no disc image" in p.stderr and not (tmp_path / "out").exists()
    with pytest.raises(sc.SetupError, match="is not built"):
        sc.linux(sc.plan("linux", ["first"])["steps"], tmp_path / "none.chd", tmp_path / "out",
                 programs={"game": tmp_path / "pc_game", "demo": tmp_path / "pc_launcher_demo"})


def test_a_step_the_linux_side_does_not_know_is_an_error_of_its_case(tmp_path):
    for name in ("game", "demo"):
        (tmp_path / name).write_text("#!/bin/sh\nexit 0\n")
        (tmp_path / name).chmod(0o755)
    steps = [{"op": "case", "name": "first.game"}, {"op": "drive", "letter": "M", "to": "disc", "case": "first.game"},
             {"op": "write", "to": "a/b.txt", "text": "x", "encoding": "utf-32", "case": "first.game"}]
    result = sc.linux(steps, tmp_path / "none.chd", tmp_path / "out", programs={"game": tmp_path / "game", "demo": tmp_path / "demo"})
    errors = result["cases"]["first.game"]["errors"]
    assert len(errors) == 2 and "no step drive" in errors[0] and "utf-32" in errors[1]
    assert ("first.game", "set up") in red(result, ["first"])


def test_the_plan_holds_every_case_of_its_system_and_windows_gets_no_launcher_script():
    linux, windows = sc.plan("linux")["steps"], sc.plan("windows")["steps"]
    names = lambda steps: [s["name"] for s in steps if s["op"] == "case"]       # noqa: E731
    assert len(names(linux)) == len(set(names(linux))) and len(names(windows)) == len(set(names(windows)))
    assert {n.rsplit(".", 1)[0] for n in names(linux)} == {c["id"] for c in sc.cases() if "linux" in c["systems"]}
    assert {n.rsplit(".", 1)[0] for n in names(windows)} == {c["id"] for c in sc.cases() if "windows" in c["systems"]}
    assert not any(n.endswith(".launcher") for n in names(windows)) and any(n.endswith(".launcher") for n in names(linux))
    programs = {run["program"] for s in windows if s["op"] == "run" for run in s["runs"]}
    assert "demo" not in programs
    assert {"other-drive.game", "network.game"} <= set(names(windows)) and "other-drive.game" not in names(linux)
    assert [s["name"] for s in sc.plan("linux", ["two"])["steps"] if s["op"] == "case"] == ["two.two"]
    with pytest.raises(SystemExit):
        sc.main(["judge", str(DATA / "linux.json"), "--case", "no-such-case"])
