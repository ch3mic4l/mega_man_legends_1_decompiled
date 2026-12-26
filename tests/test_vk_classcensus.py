"""The class census (2.0 renderer, "Scenes for the side-by-side check"): the hook src/pc/gpu/classcensus.c on a synthetic GPU stream
(tests/classcensus_driver.c, compiled and linked straight from the sources with the host gcc, as tests/test_vk_fbcensus.py does)
and the merge tool tools/pc/vk_classcensus.py on the tables it writes. No game, no build tree."""
import os
import random
import re
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
PC = ROOT / "src" / "pc"
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import vk_classcensus as cc  # noqa: E402

CENSUS = PC / "gpu" / "classcensus.c"
SOURCES = [PC / "runtime" / "ps1ram.c", PC / "runtime" / "finalizer.c", PC / "gpu" / "gpu_classic.c", PC / "gpu" / "gpu_soft.c",
           PC / "gpu" / "fbcensus.c", CENSUS, ROOT / "tests" / "classcensus_driver.c"]
pytestmark = pytest.mark.skipif(shutil.which("gcc") is None, reason="needs the host gcc")
TOOL = [sys.executable, str(ROOT / "tools" / "pc" / "vk_classcensus.py"), "merge"]

# The stream of tests/classcensus_driver.c, counted by hand from the list in its play(): kind -> (commands, first pass, last pass,
# first frame, first command byte). This table is the expected side; nothing of it is read from the census.
EXPECTED = {
    "polygon": (12, 102, 106, 0, 0x20),         # 20 | 30 20 24 25 | 26 22 22 | 30 24 20 | 20
    "rectangle": (12, 104, 107, 2, 0x62),       # 62 | 64 60 64 | 60 | 64 64 64 64 64 7C 74
    "fill": (1, 106, 106, 4, 0x02),
    "upload": (2, 106, 107, 4, 0xA0),
    "line": (15, 104, 107, 2, 0x42),            # 42 | 40 | 40 | the twelve of lines_inside()
    "polyline": (4, 105, 107, 3, 0x48),         # 48 | 48 48 58
    "copy": (2, 106, 107, 4, 0x80),
    "read": (1, 106, 106, 4, 0xC0),
    "dither-polygon": (3, 103, 104, 1, 0x30),   # 30 24 | 26
    "dither-line": (1, 104, 104, 2, 0x42),
    "window-polygon": (1, 105, 105, 3, 0x24),
    "window-rectangle": (1, 105, 105, 3, 0x64),
    "semi-0": (1, 104, 104, 2, 0x62),
    "semi-1": (1, 104, 104, 2, 0x22),
    "semi-2": (1, 104, 104, 2, 0x42),
    "semi-3": (2, 104, 104, 2, 0x26),           # the textured one by its own page, the next by the draw mode that page left
    "mask-set": (3, 106, 106, 4, 0x20),         # triangle, upload, line
    "mask-check": (3, 106, 106, 4, 0x80),       # copy, rectangle, line
    "button-cell": (3, 107, 107, 5, 0x64),      # the cell of code 54h, the box over a corner of the cells, the 16x16 sprite
    # the three lines and the polyline of passes 104 to 106; of lines_inside(): the last column, the two the offset brings in,
    # the wrapped sum, the shaded line, the polyline that comes in
    "line-inside": (10, 104, 107, 2, 0x42),
}


def build_driver(tmp, *defines, census=CENSUS):
    flags = [*defines, "-m64", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-fno-strict-aliasing", "-fno-pie",
             "-fcommon", f'-DPC_REPO_ROOT="{ROOT}"', f"-I{ROOT / 'include'}", f"-I{PC / 'runtime'}", f"-I{PC / 'gpu'}"]
    objs = []
    for i, src in enumerate(SOURCES):
        obj = tmp / f"{i}.o"
        subprocess.run(["gcc", *flags, "-c", str(census if src == CENSUS else src), "-o", str(obj)], check=True)
        objs.append(str(obj))
    exe = tmp / "classcensus_driver"
    subprocess.run(["gcc", "-m64", "-no-pie", "-o", str(exe), *objs, "-T", str(PC / "runtime" / "arena.ld")], check=True)
    return exe


@pytest.fixture(scope="module")
def driver(tmp_path_factory):
    return build_driver(tmp_path_factory.mktemp("classcensus"))


def table_of(exe, tmp_path):
    r = subprocess.run([str(exe), "table"], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr
    path = tmp_path / "kinds.classcensus.txt"
    path.write_text(r.stdout)
    head, rows = cc.read_leg(path)
    return head, {k: ((v["count"], v["first_pass"], v["last_pass"], v["first_frame"], v["first_cmd"]) if v["count"] else (0,))
                  for k, v in rows.items()}


def run_dir(exe, folder, mode="dir", leg=None):
    folder.mkdir(parents=True, exist_ok=True)
    return subprocess.run([str(exe), mode, str(folder), *([leg] if leg else [])], capture_output=True, text=True)


def manifest(tmp_path, *ids):
    path = tmp_path / "manifest.yaml"
    path.write_text("milestones:\n" + "".join(f"  - id: {i}\n" for i in ids))
    return path


def merge(*args):
    r = subprocess.run([*TOOL, *map(str, args)], capture_output=True, text=True)
    return r.returncode, r.stdout, r.stderr


def gaps(out):
    return [ln for ln in out.splitlines() if ln.startswith("GAP: ")]


# ---- the hook ----------------------------------------------------------------------------------------------------------------

def test_every_kind_of_the_stream_is_counted_as_the_hand_table_says(driver, tmp_path):
    head, got = table_of(driver, tmp_path)
    assert got == EXPECTED
    assert head["leg"] == "kinds" and head["passes"] == 107 and head["frames"] == 5
    assert head["heard"] == head["gpu"] != 0
    # the software GPU's own counts of the same stream (its decoder, not the census's)
    assert (head["gpu_polygons"], head["gpu_lines"], head["gpu_rects"], head["gpu_fills"], head["gpu_transfers"]) == (12, 19, 12, 1, 5)


def test_the_kinds_of_the_hook_are_the_tools_list(driver):
    r = subprocess.run([str(driver), "names"], capture_output=True, text=True, check=True)
    assert tuple(r.stdout.split()) == cc.KINDS == tuple(EXPECTED) and len(cc.KINDS) == 20
    assert set(cc.GROUPS) == set(cc.KINDS)


# Planted faults: each is one rule of classcensus.c changed in a copy of the file; the hand table above must not fit any of them.
MUTANTS = {
    "dither-without-texture-blend": ("((cmd & 0x10u) != 0 || (textured && (cmd & 0x01u) == 0))", "((cmd & 0x10u) != 0)"),
    "dither-on-raw-texture": ("(textured && (cmd & 0x01u) == 0)", "textured"),
    "dither-on-every-polygon": ("(draw_mode & 0x200u) != 0 && ((cmd & 0x10u) != 0 || (textured && (cmd & 0x01u) == 0))",
                                "(draw_mode & 0x200u) != 0"),
    "semi-mode-of-the-draw-mode-for-a-textured-polygon": ("mode = (tpage_word >> 21) & 3u;", "(void)tpage_word;"),
    "semi-mode-bits-one-off": ("mode = (draw_mode >> 5) & 3u;", "mode = (draw_mode >> 6) & 3u;"),
    "semi-without-the-flag": ("semi = (cmd & 0x02u) != 0;", "semi = (cmd & 0x01u) != 0;"),
    "window-on-a-primitive-without-texture": ("kinds |= textured && window != 0 ? 1u << CC_WINDOW_RECTANGLE : 0u;",
                                              "kinds |= window != 0 ? 1u << CC_WINDOW_RECTANGLE : 0u;"),
    "window-polygon-never": ("kinds |= window != 0 ? 1u << CC_WINDOW_POLYGON : 0u;", "(void)window;"),
    "line-and-polyline-exchanged": ("(cmd & 0x08u) ? CC_POLYLINE : CC_LINE", "(cmd & 0x08u) ? CC_LINE : CC_POLYLINE"),
    "dither-line-never": ("kinds |= (draw_mode & 0x200u) ? 1u << CC_DITHER_LINE : 0u;", "(void)draw_mode;"),
    "mask-on-a-read": ("if (group != 6) {", "if (group != 0) {"),
    "mask-bits-exchanged": ("    kinds |= (mask & 1u) ? 1u << CC_MASK_SET : 0u;\n    kinds |= (mask & 2u) ? 1u << CC_MASK_CHECK : 0u;\n    return kinds;\n}",
                            "    kinds |= (mask & 2u) ? 1u << CC_MASK_SET : 0u;\n    kinds |= (mask & 1u) ? 1u << CC_MASK_CHECK : 0u;\n    return kinds;\n}"),
    "copy-counted-as-upload": ("group == 4 ? CC_COPY : group == 5 ? CC_UPLOAD : CC_READ", "group == 4 ? CC_UPLOAD : group == 5 ? CC_COPY : CC_READ"),
    "first-pass-is-the-last": ("            if (r->count++ == 0) {\n                r->first_pass = pass;", "            r->first_pass = pass;\n            if (r->count++ == 0) {"),
    "fill-not-counted": ("        return 1u << CC_FILL;", "        return 0;"),
    # m7-shadowscope20a: the kind button-cell (each near miss of the driver's last pass is one of these)
    # never true, and the parameter stays in use (the copy must compile under -Werror)
    "button-cell-on-every-page": ("    if ((env[0] & 0x1Fu) != 0x1Fu) {", "    if ((env[0] & 0x1Fu) > 0x1Fu) {"),
    "button-cell-page-without-its-row": ("    if ((env[0] & 0x1Fu) != 0x1Fu) {", "    if ((env[0] & 0x0Fu) != 0x0Fu) {"),
    "button-cell-ninth-cell": ("u < 96u && v < 60u", "u < 108u && v < 60u"),
    "button-cell-row-five": ("u < 96u && v < 60u", "u < 96u && v < 72u"),
    "button-cell-by-its-corner-only": ("v < 60u && v + h > 48u;", "v < 60u && v >= 48u;"),
    # 7Ch at row 40 is no longer counted (8 rows end at 47); 74h at row 30 is not counted either way
    "button-cell-fixed-sizes-exchanged": ("size == 2 ? 8u : 16u;", "size == 2 ? 16u : 8u;"),
    # m7-shadowscope20a: the kind line-inside (each near miss of lines_inside() in the driver is one of these)
    "line-inside-without-the-limit-across": ("dx <= 1023 && dy <= 511", "dx <= 2047 && dy <= 511"),
    "line-inside-without-the-limit-down": ("dx <= 1023 && dy <= 511", "dx <= 1023 && dy <= 2047"),
    "line-inside-without-the-offset": ("s32 off_x = s11(env[4]),", "s32 off_x = s11(0u * env[4]),"),
    "line-inside-sum-not-wrapped": ("    return s11((u32)(a + b));", "    return a + b;"),
    "line-inside-a-column-past-the-area": ("lo_x <= ax2 &&", "lo_x <= ax2 + 1 &&"),
    "line-inside-a-row-past-the-area": ("lo_y <= ay2) {", "lo_y <= ay2 + 1) {"),
    "line-inside-colour-read-as-a-vertex": ("        if (shaded && have != 0) {", "        if (shaded && have > 9) {"),
    "line-inside-terminator-read-as-a-vertex": ("if (poly && have >= 2 && (words[i]", "if (poly && have >= 9 && (words[i]"),
    "line-inside-first-segment-only": ("        if (!poly && have == 2) {", "        if (have == 2) {"),
    "line-inside-never": ("(classcensus_line_inside(words, count, env.e) ? 1u << CC_LINE_INSIDE : 0u);", "(classcensus_line_inside(words, count, env.e) ? 0u : 0u);"),
}


@pytest.mark.parametrize("name", sorted(MUTANTS))
def test_a_changed_rule_of_the_hook_does_not_fit_the_hand_table(name, tmp_path):
    old, new = MUTANTS[name]
    source = CENSUS.read_text()
    assert source.count(old) == 1, name
    copy = tmp_path / "gpu" / "classcensus.c"       # beside nothing: its "../path.h" is found through a link
    copy.parent.mkdir()
    (tmp_path / "path.h").symlink_to(PC / "path.h")
    copy.write_text(source.replace(old, new))
    exe = build_driver(tmp_path, census=copy)
    r = subprocess.run([str(exe), "table"], capture_output=True, text=True)
    assert r.returncode == 0
    path = tmp_path / "t.classcensus.txt"
    path.write_text(r.stdout)
    try:
        head, rows = cc.read_leg(path)
    except cc.BadLeg:
        return      # the tool's reader refuses the table: found as well
    got = {k: ((v["count"], v["first_pass"], v["last_pass"], v["first_frame"], v["first_cmd"]) if v["count"] else (0,)) for k, v in rows.items()}
    assert got != EXPECTED or cc.cross_check(head, rows, None), name


def test_without_a_folder_nothing_starts(driver):
    r = subprocess.run([str(driver), "off"], capture_output=True, text=True)
    assert (r.returncode, r.stdout) == (0, "off\n")


def test_the_writer_names_the_table_after_the_press_file_and_never_replaces_one(driver, tmp_path):
    d = tmp_path / "legs"
    r = run_dir(driver, d, leg="some/folder/first-ruin.press")
    assert r.returncode == 0 and r.stderr == ""
    table = d / "first-ruin.classcensus.txt"
    assert sorted(p.name for p in d.iterdir()) == ["first-ruin.classcensus.txt", "first-ruin.fbcensus.tsv"]
    first = table.read_text()
    assert cc.read_leg(table)[0]["leg"] == "first-ruin"
    table.write_text(first.replace("passes=107", "passes=999"))     # marked: a second run must leave it
    r = run_dir(driver, d, leg="first-ruin.press")
    assert r.returncode == 0
    assert "pc_game: classcensus: no table first-ruin.classcensus.txt in" in r.stderr and "left as it is" in r.stderr
    assert "passes=999" in table.read_text() and not (d / "first-ruin.classcensus.txt.tmp").exists()


def test_a_leftover_temporary_file_is_not_touched_and_no_table_is_written(driver, tmp_path):
    d = tmp_path / "legs"
    d.mkdir()
    (d / "run.classcensus.txt.tmp").write_text("another run's\n")
    r = run_dir(driver, d)
    assert r.returncode == 0 and "cannot create the temporary file run.classcensus.txt.tmp" in r.stderr
    assert (d / "run.classcensus.txt.tmp").read_text() == "another run's\n" and not (d / "run.classcensus.txt").exists()


def test_the_writer_refuses_a_missing_folder_and_a_name_with_path_syntax(driver, tmp_path):
    r = subprocess.run([str(driver), "dir", str(tmp_path / "absent")], capture_output=True, text=True)
    assert r.returncode == 2 and "cannot open its folder" in r.stderr
    (tmp_path / "d").mkdir()
    r = subprocess.run([str(driver), "dir", str(tmp_path / "d"), ".."], capture_output=True, text=True)
    assert r.returncode == 2 and "refused: " in r.stderr and list((tmp_path / "d").iterdir()) == []


def test_the_build_without_a_writer_says_so_and_writes_nothing(tmp_path):
    exe = build_driver(tmp_path, "-DCLASSCENSUS_NO_WRITER")
    d = tmp_path / "legs"
    r = run_dir(exe, d)
    assert r.returncode == 0 and "pc_game: classcensus: the class census is not in the Windows build" in r.stderr
    assert [p.name for p in d.iterdir()] == ["run.fbcensus.tsv"]


# ---- the tool ----------------------------------------------------------------------------------------------------------------

@pytest.fixture()
def legs(driver, tmp_path):
    """A folder with the tables of two runs, `a` and `b`, as pc_game leaves them, and their manifest."""
    d = tmp_path / "legs"
    for leg in ("a", "b"):
        assert run_dir(driver, d, leg=leg + ".press").returncode == 0
    return d, manifest(tmp_path, "a", "b")


def edit(path, old, new, count=1):
    text = path.read_text()
    assert text.count(old) >= 1, old
    path.write_text(text.replace(old, new, count))


MARK_RE = re.compile(r" run=([0-9a-f]{16})$", re.M)


def mark_of(path):
    """The run mark in a table's head line, found here by its own pattern (not by the tool's reader)."""
    head = path.read_text().split("\n", 1)[0]
    found = MARK_RE.findall(head)
    assert len(found) == 1, head
    return found[0]


def other_mark(mark):
    return ("1" if mark[0] != "1" else "2") + mark[1:]


def remark(path, change):
    """Rewrites the head line's run mark of a table (either census's) with change(mark)."""
    mark = mark_of(path)
    head, rest = path.read_text().split("\n", 1)
    path.write_text(head.replace(f" run={mark}", f" run={change(mark)}") + "\n" + rest)


def unmark(path):
    mark = mark_of(path)
    head, rest = path.read_text().split("\n", 1)
    path.write_text(head.replace(f" run={mark}", "") + "\n" + rest)


def test_the_two_tables_of_one_run_carry_the_same_mark_and_two_runs_do_not(legs):
    d, _ = legs
    marks = {leg: (mark_of(d / f"{leg}.classcensus.txt"), mark_of(d / f"{leg}.fbcensus.tsv")) for leg in ("a", "b")}
    assert marks["a"][0] == marks["a"][1] and marks["b"][0] == marks["b"][1] and marks["a"][0] != marks["b"][0], marks
    assert cc.read_leg(d / "a.classcensus.txt")[0]["run"] == marks["a"][0] == cc.fb_run_mark(d / "a.fbcensus.tsv")


def rerun_into_an_occupied_folder(driver, tmp_path):
    """The review's path: a run with dithering, then the same leg again without it into the same folder. The class census leaves
    the first run's table (it never replaces one), the framebuffer census's is the second run's. -> (folder, manifest)"""
    d = tmp_path / "legs"
    assert run_dir(driver, d, leg="a.press").returncode == 0
    first = (d / "a.classcensus.txt").read_text(), (d / "a.fbcensus.tsv").read_text()
    r = run_dir(driver, d, mode="undithered", leg="a.press")
    assert r.returncode == 0 and "pc_game: classcensus: no table a.classcensus.txt in" in r.stderr and "left as it is" in r.stderr
    assert (d / "a.classcensus.txt").read_text() == first[0] and (d / "a.fbcensus.tsv").read_text() != first[1]
    assert "\ndither-polygon 3 " in first[0] and "\ndither-line 1 " in first[0]         # what the second run did not draw
    return d, manifest(tmp_path, "a")


def test_a_rerun_into_an_occupied_folder_is_a_gap_and_the_table_left_there_is_not_counted(driver, tmp_path):
    d, man = rerun_into_an_occupied_folder(driver, tmp_path)
    code, out, _ = merge("--legs", d, "--config", man)
    assert code == 1 and len(gaps(out)) == 1 and "the two tables are not of one run" in gaps(out)[0], out
    assert "dither-polygon: NOT SEEN in 0 runs, 0 passes" in out
    assert out.splitlines()[-1] == "vk-classcensus: 0 of 1 runs, 0 of 20 kinds seen, 1 gaps"


def test_without_the_mark_comparison_the_rerun_is_read_as_clean(driver, tmp_path, monkeypatch):
    """The planted fault: the merger as it was (no comparison of the marks) takes the first run's class table beside the second
    run's framebuffer table: every counter the cross-check reads is equal, and the dithered kinds of a run that drew none are
    counted. So the test above fails by the mark alone."""
    d, man = rerun_into_an_occupied_folder(driver, tmp_path)
    monkeypatch.setattr(cc, "fb_run_mark", lambda path: cc.read_leg(d / "a.classcensus.txt")[0]["run"])
    clean, found = cc.merge([("a", d / "a.classcensus.txt", d / "a.fbcensus.tsv")], [d])
    assert found == [] and clean["a"][1]["dither-polygon"]["count"] == 3


# ---- a publication that did not end (m7-shadowscope20afix2) ----

@pytest.fixture(scope="module")
def cut(tmp_path_factory):
    """Libraries that end the process where a writer publishes its table: the class census at its link, the framebuffer census at
    its rename. The temporary file is then left by the writer itself, as by a run that is killed there."""
    d = tmp_path_factory.mktemp("cut")
    calls = {"class": "int linkat(int a, const char *b, int c, const char *d, int e) { (void)a; (void)b; (void)c; (void)d; (void)e; _exit(9); }",
             "fb": "int renameat(int a, const char *b, int c, const char *d) { (void)a; (void)b; (void)c; (void)d; _exit(9); }"}
    for name, text in calls.items():
        (d / f"{name}.c").write_text("#include <unistd.h>\n" + text + "\n")
        subprocess.run(["gcc", "-m64", "-shared", "-fPIC", "-o", str(d / f"{name}.so"), str(d / f"{name}.c")], check=True)
    return {name: d / f"{name}.so" for name in calls}


LEFT = {"class": ("classcensus.txt.tmp",), "fb": ("fbcensus.tsv.tmp",), "both": ("classcensus.txt.tmp", "fbcensus.tsv.tmp")}


def leave_partial(driver, cut, folder, which, finals, leg="a"):
    """[a full run,] a run cut at its publication (two for both files), then an ordinary run, which is refused."""
    folder.mkdir(parents=True, exist_ok=True)
    if finals:
        assert run_dir(driver, folder, leg=leg).returncode == 0
    pair = [folder / f"{leg}.classcensus.txt", folder / f"{leg}.fbcensus.tsv"]
    old = [p.read_bytes() for p in pair] if finals else None
    for kind in ("class", "fb") if which == "both" else (which,):
        r = subprocess.run([str(driver), "dir", str(folder), leg], env={**os.environ, "LD_PRELOAD": str(cut[kind])},
                           capture_output=True, text=True)
        assert r.returncode == 9, r.stderr
    r = run_dir(driver, folder, leg=leg)
    assert r.returncode == 0 and "cannot create the temporary file" in r.stderr, r.stderr
    assert sorted(p.name for p in folder.glob(f"{leg}.*.tmp")) == sorted(f"{leg}.{t}" for t in LEFT[which])
    if finals and which != "class":     # the old pair, whole and of one mark: nothing in the two tables tells the refusal
        assert [p.read_bytes() for p in pair] == old and mark_of(pair[0]) == mark_of(pair[1])


@pytest.mark.parametrize("finals", [True, False], ids=["old-finals", "no-finals"])
@pytest.mark.parametrize("which", sorted(LEFT))
def test_a_refused_rerun_beside_a_left_over_file_is_a_gap_and_in_no_figure(which, finals, driver, cut, tmp_path):
    d = tmp_path / "legs"
    leave_partial(driver, cut, d, which, finals)
    assert run_dir(driver, d, leg="b").returncode == 0      # a clean neighbour, still counted
    code, out, _ = merge("--legs", d, "--config", manifest(tmp_path, "a", "b"))
    found = gaps(out)
    assert code == 1 and len(found) == len(LEFT[which]), out
    for g, t in zip(found, sorted(LEFT[which])):
        assert g.startswith(f"GAP: a: {d / ('a.' + t)}: a half-written table"), out
    assert "polygon: 1 runs, 12 commands; shortest: b at pass 102" in out
    assert out.splitlines()[-1] == f"vk-classcensus: 1 of 2 runs, 20 of 20 kinds seen, {len(found)} gaps"
    # what the documents tell to do: the run's files removed, the run made again
    for p in d.glob("a.*"):
        p.unlink()
    assert run_dir(driver, d, leg="a").returncode == 0
    code, out, _ = merge("--legs", d, "--config", manifest(tmp_path, "a", "b"))
    assert code == 0 and out.splitlines()[-1] == "vk-classcensus: 2 of 2 runs, 20 of 20 kinds seen, 0 gaps"


@pytest.mark.parametrize("which", sorted(LEFT))
def test_the_stage_layout_has_the_same_rule(which, driver, cut, tmp_path):
    overlays = tmp_path / "overlays.yaml"
    overlays.write_text("units:\n  - {id: st00, kind: stage}\n  - {id: st0a, kind: stage}\n")
    stages = tmp_path / "stages"
    leave_partial(driver, cut, stages / "ss10", which, True, leg="run")
    assert run_dir(driver, stages / "ss0").returncode == 0
    code, out, _ = merge("--stages", stages, "--overlays", overlays)
    found = gaps(out)
    assert code == 1 and len(found) == len(LEFT[which]) and all(g.startswith("GAP: stage-10: ") for g in found), out
    assert "polygon: 1 runs, 12 commands; shortest: stage-0 at pass 102" in out


def test_the_scan_that_knows_one_name_reads_the_old_pair_as_clean(driver, cut, tmp_path, monkeypatch):
    """The planted fault: the scan as it was, for the class census's temporary file only."""
    d = tmp_path / "legs"
    leave_partial(driver, cut, d, "fb", True)
    runs = [("a", d / "a.classcensus.txt", d / "a.fbcensus.tsv")]
    clean, found = cc.merge(runs, [d])
    assert clean == {} and len(found) == 1
    monkeypatch.setattr(cc, "TABLES", (cc.SUFFIX,))
    clean, found = cc.merge(runs, [d])
    assert list(clean) == ["a"] and found == []


def test_random_left_over_files_take_out_their_own_runs_and_no_other(driver, tmp_path):
    rng = random.Random(20261224)
    ids = ["a", "a.b", "ab", "b"]       # names that begin or end like another's
    source = tmp_path / "source"
    for i in ids:
        assert run_dir(driver, source, leg=i + ".press").returncode == 0
    assert len(list(source.iterdir())) == 2 * len(ids)
    for n in range(24):
        d = tmp_path / f"case{n}"
        shutil.copytree(source, d)
        left = {(i, s) for i in [*ids, "zz"] for s in ("classcensus.txt", "fbcensus.tsv") if rng.random() < 0.2}
        for i, s in left:
            (d / f"{i}.{s}.tmp").write_text("")
        out_runs = {i for i, _ in left} & set(ids)
        code, out, _ = merge("--legs", d, "--config", manifest(tmp_path, *ids))
        assert code == (1 if left else 0) and len(gaps(out)) == len(left), (n, left, out)
        assert f"vk-classcensus: {len(ids) - len(out_runs)} of {len(ids)} runs," in out, (n, left, out)


def test_a_table_whose_run_wrote_no_mark_is_refused(driver, tmp_path):
    """A writer that could not make a mark writes `-` (fbcensus.c): neither reader takes the table."""
    d = tmp_path / "legs"
    assert run_dir(driver, d, leg="a.press").returncode == 0
    for name in ("a.classcensus.txt", "a.fbcensus.tsv"):
        remark(d / name, lambda m: "-")
    code, out, _ = merge("--legs", d, "--config", manifest(tmp_path, "a"))
    assert code == 1 and "is not 16 hex digits" in gaps(out)[0], out


def test_two_clean_runs_merge_without_a_gap_and_the_shortest_run_is_named(legs):
    d, man = legs
    # run b meets its first line two passes earlier, and holds no polyline at all
    edit(d / "b.classcensus.txt", "\nline 15 104 107 2 42\n", "\nline 15 102 107 0 42\n")
    code, out, _ = merge("--legs", d, "--config", man)
    assert code == 0 and gaps(out) == []
    assert "line: 2 runs, 30 commands; shortest: b at pass 102 (first command 42h)" in out
    assert "polygon: 2 runs, 24 commands; shortest: a at pass 102 (first command 20h)" in out      # a tie: the run named first
    assert "semi-3: 2 runs, 4 commands; shortest: a at pass 104 (first command 26h)" in out
    assert out.splitlines()[-1] == "vk-classcensus: 2 of 2 runs, 20 of 20 kinds seen, 0 gaps"


def test_a_kind_no_run_holds_is_not_seen_with_the_extent_of_the_search(driver, tmp_path):
    d = tmp_path / "legs"
    assert run_dir(driver, d, mode="dir", leg="a.press").returncode == 0
    # a run of the same stream without its polylines: four commands less in every counter that holds them
    t = d / "a.classcensus.txt"
    edit(t, "\npolyline 4 105 107 3 48\n", "\npolyline 0 - - - -\n")
    head = cc.read_leg(t)[0]
    edit(t, f"heard={head['heard']} gpu={head['gpu']}", f"heard={head['heard'] - 4} gpu={head['gpu'] - 4}")
    edit(t, "gpu_lines=19", "gpu_lines=15")
    fbt = d / "a.fbcensus.tsv"
    edit(fbt, f"commands={head['heard']}", f"commands={head['heard'] - 4}")
    code, out, _ = merge("--legs", d, "--config", manifest(tmp_path, "a"))
    assert code == 0, out
    assert "polyline: NOT SEEN in 1 runs, 107 passes" in out
    assert out.splitlines()[-1] == "vk-classcensus: 1 of 1 runs, 19 of 20 kinds seen, 0 gaps"


def test_the_stage_layout_one_folder_a_stage(driver, tmp_path):
    overlays = tmp_path / "overlays.yaml"
    overlays.write_text("units:\n  - {id: st00, kind: stage}\n  - {id: st0a, kind: stage}\n  - {id: logo, kind: other}\n")
    stages = tmp_path / "stages"
    assert run_dir(driver, stages / "ss0").returncode == 0
    code, out, _ = merge("--stages", stages, "--overlays", overlays)
    assert code == 1 and gaps(out) == [f"GAP: stage-10: no table {stages / 'ss10' / 'run.classcensus.txt'}"]
    assert run_dir(driver, stages / "ss10").returncode == 0
    code, out, _ = merge("--stages", stages, "--overlays", overlays)
    assert code == 0 and "copy: 2 runs, 4 commands; shortest: stage-0 at pass 106 (first command 80h)" in out


GAP_CASES = {
    # name: (what is done to run a's files, a text the GAP line holds)
    "no table": (lambda d: (d / "a.classcensus.txt").unlink(), "a: no table "),
    "half-written": (lambda d: (d / "c.classcensus.txt.tmp").write_text("x\n"), "a half-written table"),
    "half-written framebuffer census": (lambda d: (d / "c.fbcensus.tsv.tmp").write_text("x\n"), "a half-written table"),
    "a table no run names": (lambda d: shutil.copy(d / "a.classcensus.txt", d / "zz.classcensus.txt"), "a table no expected run names"),
    "unreadable": (lambda d: ((d / "a.classcensus.txt").unlink(), (d / "a.classcensus.txt").write_bytes(b"\xff\xfe\n")), "unreadable"),
    "cut in a line": (lambda d: (d / "a.classcensus.txt").write_text((d / "a.classcensus.txt").read_text()[:-1]), "the last line is cut"),
    "cut before the end line": (lambda d: (d / "a.classcensus.txt").write_text(
        (d / "a.classcensus.txt").read_text().replace("# end rows=20\n", "")), "no `# end` line"),
    "empty": (lambda d: (d / "a.classcensus.txt").write_text(""), "no `# classcensus` head line"),
    "another format": (lambda d: edit(d / "a.classcensus.txt", "# classcensus 2 ", "# classcensus 3 "), "format '3'"),
    # the format before (m7-shadowscope20a): no run mark, so its table cannot be told from an earlier run's
    "the format before": (lambda d: (edit(d / "a.classcensus.txt", "# classcensus 2 ", "# classcensus 1 "), unmark(d / "a.classcensus.txt")),
                          "format '1'"),
    # ---- the run mark (m7-shadowscope20afix1): the two tables of one run carry the same one ----
    "no run mark": (lambda d: unmark(d / "a.classcensus.txt"), "no run mark"),
    "two run marks": (lambda d: remark(d / "a.classcensus.txt", lambda m: f"{m} run={m}"), "2 run marks"),
    "two different run marks": (lambda d: remark(d / "a.classcensus.txt", lambda m: f"{m} run={other_mark(m)}"), "2 run marks"),
    "a run mark that is none": (lambda d: remark(d / "a.classcensus.txt", lambda m: m[:15]), "is not 16 hex digits"),
    "an empty run mark": (lambda d: remark(d / "a.classcensus.txt", lambda m: ""), "no `# classcensus` head line"),
    "the mark of another run": (lambda d: remark(d / "a.classcensus.txt", other_mark), "the two tables are not of one run"),
    "the framebuffer census of another run": (lambda d: remark(d / "a.fbcensus.tsv", other_mark), "the two tables are not of one run"),
    "the framebuffer census without a mark": (lambda d: unmark(d / "a.fbcensus.tsv"), "a.fbcensus.tsv: no run mark"),
    "the framebuffer census with two marks": (lambda d: remark(d / "a.fbcensus.tsv", lambda m: f"{m} run={m}"),
                                              "the framebuffer census of the same run"),
    "the framebuffer census with the other run's table's mark": (lambda d: shutil.copy(d / "b.fbcensus.tsv", d / "a.fbcensus.tsv"),
                                                               "the two tables are not of one run"),
    "a row less": (lambda d: edit(d / "a.classcensus.txt", "read 1 106 106 4 C0\n", ""), "19 rows"),
    "kinds in another order": (lambda d: edit(d / "a.classcensus.txt", "copy 2 106 107 4 80\nread 1 106 106 4 C0\n",
                                              "read 1 106 106 4 C0\ncopy 2 106 107 4 80\n"), "kind 'read' where the list has 'copy'"),
    "an unknown kind": (lambda d: edit(d / "a.classcensus.txt", "\nfill 1 ", "\nfills 1 "), "kind 'fills' where the list has 'fill'"),
    "a field that is no number": (lambda d: edit(d / "a.classcensus.txt", "fill 1 106 ", "fill 1 x06 "), "unparsed row"),
    "a count of 0 with a pass": (lambda d: edit(d / "a.classcensus.txt", "fill 1 106", "fill 0 106"), "a count of 0 with a first pass"),
    "a count without a pass": (lambda d: edit(d / "a.classcensus.txt", "fill 1 106 106 4 02", "fill 1 - - - -"), "a count without its first pass"),
    "a pass past the run": (lambda d: edit(d / "a.classcensus.txt", "fill 1 106 106 ", "fill 1 106 108 "), "past the run"),
    "a command byte of another group": (lambda d: edit(d / "a.classcensus.txt", "fill 1 106 106 4 02", "fill 1 106 106 4 20"), "command byte outside"),
    # the oracle: a changed count of the checked table is not the other two counters'
    "a copy more than the framebuffer census saw": (lambda d: edit(d / "a.classcensus.txt", "copy 2 ", "copy 3 "),
                                                    "copy + upload + read: 6, the software GPU counted 5"),
    "a read the software GPU did not count": (lambda d: (edit(d / "a.classcensus.txt", "read 1 ", "read 2 "),
                                                         edit(d / "a.classcensus.txt", "gpu_transfers=5", "gpu_transfers=6")),
                                              "read: 2, the framebuffer census counted 1"),
    "a polygon less": (lambda d: edit(d / "a.classcensus.txt", "polygon 12 ", "polygon 11 "), "polygon: 11, the software GPU counted 12"),
    "more dithered polygons than polygons": (lambda d: edit(d / "a.classcensus.txt", "dither-polygon 3 ", "dither-polygon 13 "),
                                             "dither-polygon: 13, more than the 12 of polygon"),
    "frames": (lambda d: edit(d / "a.classcensus.txt", " frames=5 ", " frames=6 "), "frames: 6, the framebuffer census counted 5"),
    "no framebuffer census": (lambda d: (d / "a.fbcensus.tsv").unlink(), "the framebuffer census of the same run"),
    "a cut framebuffer census": (lambda d: (d / "a.fbcensus.tsv").write_text((d / "a.fbcensus.tsv").read_text()[:-2]),
                                 "the framebuffer census of the same run"),
}


@pytest.mark.parametrize("name", sorted(GAP_CASES))
def test_what_cannot_be_read_as_clean_is_a_gap_and_is_not_counted(name, legs):
    d, man = legs
    change, text = GAP_CASES[name]
    change(d)
    code, out, _ = merge("--legs", d, "--config", man)
    found = gaps(out)
    assert code == 1 and found and any(text in g for g in found), out
    if name not in ("half-written", "half-written framebuffer census", "a table no run names"):
        # run a is out of every figure: b alone is counted
        assert "polygon: 1 runs, 12 commands; shortest: b at pass 102" in out
        assert out.splitlines()[-1] == f"vk-classcensus: 1 of 2 runs, 20 of 20 kinds seen, {len(found)} gaps"


def test_a_run_that_drew_nothing_and_a_run_whose_tap_was_taken_are_gaps(driver, tmp_path):
    d = tmp_path / "legs"
    assert run_dir(driver, d, mode="idle", leg="a").returncode == 0
    code, out, _ = merge("--legs", d, "--config", manifest(tmp_path, "a"))
    assert code == 1 and any("heard no command" in g for g in gaps(out))
    assert "polygon: NOT SEEN in 0 runs, 0 passes" in out and out.splitlines()[-1].startswith("vk-classcensus: 0 of 1 runs, 0 of 20 kinds seen")
    d2 = tmp_path / "legs2"
    assert run_dir(driver, d2, mode="stolen").returncode == 0
    (d2 / "run.classcensus.txt").rename(d2 / "a.classcensus.txt")
    (d2 / "run.fbcensus.tsv").rename(d2 / "a.fbcensus.tsv")
    code, out, _ = merge("--legs", d2, "--config", manifest(tmp_path, "a"))
    assert code == 1 and any(re.search(r"heard 1 commands, the software GPU counted \d+ \(somebody else held the tap\)", g) for g in gaps(out))


def test_setup_errors_end_with_status_2(legs, tmp_path):
    d, man = legs
    assert merge()[0] == 2
    assert merge("--legs", d)[0] == 2 and merge("--config", man)[0] == 2 and merge("--stages", d)[0] == 2
    assert merge("--legs", tmp_path / "absent", "--config", man)[0] == 2
    assert merge("--stages", tmp_path / "absent", "--overlays", man)[0] == 2
    assert merge("--legs", d, "--config", tmp_path / "absent.yaml")[0] == 2
    other = tmp_path / "other.yaml"
    other.write_text("milestones: 3\n")
    code, _, err = merge("--legs", d, "--config", other)
    assert code == 2 and "not a manifest" in err
    other.write_text("units: [{id: logo, kind: other}]\n")
    code, _, err = merge("--stages", d, "--overlays", other)
    assert code == 2 and "no stage overlay" in err
    code, _, err = merge("--legs", d, "--config", man, "--out", tmp_path / "absent" / "out.txt")
    assert code == 2 and "cannot write" in err


def test_the_merged_table_is_written_as_printed(legs, tmp_path):
    d, man = legs
    code, out, _ = merge("--legs", d, "--config", man, "--out", tmp_path / "out.txt")
    assert code == 0 and (tmp_path / "out.txt").read_text() == out
