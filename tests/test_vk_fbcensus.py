"""The framebuffer census (2.0 renderer row V11): the hook src/pc/gpu/fbcensus.c on synthetic GPU streams (tests/fbcensus_driver.c,
compiled and linked straight from the sources with the host gcc, as tests/test_pc_gpusoft.py does) and the merge tool
tools/pc/vk_fbcensus.py on tables written here. No game, no build tree."""
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
PC = ROOT / "src" / "pc"
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import vk_fbcensus as fb  # noqa: E402

SOURCES = [PC / "runtime" / "ps1ram.c", PC / "runtime" / "finalizer.c", PC / "gpu" / "gpu_classic.c", PC / "gpu" / "gpu_soft.c",
           PC / "gpu" / "fbcensus.c", ROOT / "tests" / "fbcensus_driver.c"]
needs_gcc = pytest.mark.skipif(shutil.which("gcc") is None, reason="needs the host gcc")


def build_driver(tmp, *defines):
    flags = [*defines, "-m64", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-fno-strict-aliasing", "-fno-pie",
             "-fcommon", f'-DPC_REPO_ROOT="{ROOT}"', f"-I{ROOT / 'include'}", f"-I{PC / 'runtime'}", f"-I{PC / 'gpu'}"]
    objs = []
    for i, src in enumerate(SOURCES):
        obj = tmp / f"{i}.o"
        subprocess.run(["gcc", *flags, "-c", str(src), "-o", str(obj)], check=True)
        objs.append(str(obj))
    exe = tmp / "fbcensus_driver"
    subprocess.run(["gcc", "-m64", "-no-pie", "-o", str(exe), *objs, "-T", str(PC / "runtime" / "arena.ld")], check=True)
    return exe


@pytest.fixture(scope="module")
def driver(tmp_path_factory):
    return build_driver(tmp_path_factory.mktemp("fbcensus"))


@pytest.fixture(scope="module")
def driver_no_writer(tmp_path_factory):
    """The driver as the Windows build compiles the census: without the writer (FBCENSUS_NO_WRITER, there from `_WIN32`)."""
    return build_driver(tmp_path_factory.mktemp("fbcensus_no_writer"), "-DFBCENSUS_NO_WRITER")


def play(driver, mode, tmp_path):
    r = subprocess.run([str(driver), mode], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr
    leg = tmp_path / f"{mode}.fbcensus.tsv"
    leg.write_text(r.stdout)
    return fb.read_leg(leg)


def brief(r):
    return (r["class"], r["cmd"], r["via"], r["src"], r["dst"], r["tpage"], r["clut"], r["target"], r["hit"], r["count"], r["first_frame"],
            r["first_pass"], r["stage"], r["packet"])


SHOWN, BEFORE = (0, 240, 320, 240), (0, 0, 320, 240)
# the fixed table of the `cases` stream (worked out by hand from the stream in tests/fbcensus_driver.c, not from the hook's output)
CASES = {
    "TEX": ("TEX", 0x24, "ot", (10, 10, 41, 41), None, 0x100, 0, "display-last", BEFORE, 1, 2, 102, 5, 0x1000),
    "TEXPAGE": ("TEXPAGE", 0x64, "direct", (256, 0, 256, 256), None, 0x104, 0, "display", SHOWN, 1, 2, 102, 5, None),
    "CLUT": ("CLUT", 0x64, "direct", (0, 250, 16, 1), None, 0x00A, 250 << 6, "display", SHOWN, 1, 2, 102, 5, None),
    "COPY": ("COPY", 0x80, "direct", (0, 0, 16, 16), (640, 256, 16, 16), 0, 0, "display-last", BEFORE, 1, 2, 102, 5, None),
    "READ": ("READ", 0xC0, "direct", (700, 300, 2, 1), None, 0, 0, "none", None, 1, 2, 102, 5, None),
    "UPLOAD": ("UPLOAD", 0xA0, "direct", (100, 300, 2, 1), None, 0, 0, "display", SHOWN, 1, 2, 102, 5, None),
}


@needs_gcc
@pytest.mark.parametrize("cls", sorted(CASES))
def test_the_synthetic_stream_holds_each_case(driver, tmp_path, cls):
    head, rows = play(driver, "cases", tmp_path)
    assert [brief(r) for r in rows if r["class"] == cls] == [CASES[cls]]
    assert len(rows) == len(CASES) and head["dropped"] == 0
    assert (head["frames"], head["commands"], head["textured"], head["uploads"], head["copies"], head["reads"]) == (2, 11, 3, 2, 1, 1)
    assert head["stages"] == [5] and [d[:4] for d in head["displays"]] == [BEFORE, SHOWN]
    assert (640, 256, 16, 16) not in [x[:4] for x in head["areas"]]         # a copy's destination is a row, not a listed area


@needs_gcc
def test_a_stream_that_never_touches_the_picture_is_empty(driver, tmp_path):
    head, rows = play(driver, "empty", tmp_path)
    assert rows == [] and head["rows"] == 0 and head["textured"] == 2 and head["uploads"] == 1 and head["fills"] == 1


@needs_gcc
def test_an_offscreen_drawing_area_counts_for_its_frame_and_the_next_only(driver, tmp_path):
    head, rows = play(driver, "target", tmp_path)
    got = sorted((r["target"], r["src"], r["hit"], r["first_frame"], r["count"]) for r in rows)
    assert got == [("drawn", (512, 256, 16, 16), (512, 256, 64, 64), 2, 1), ("drawn-last", (512, 256, 16, 16), (512, 256, 64, 64), 3, 1)]
    assert head["textured"] == 3 and (512, 256, 64, 64) in [a[:4] for a in head["areas"]]


@needs_gcc
def test_an_upload_over_a_drawn_area_is_a_case(driver, tmp_path):
    _, rows = play(driver, "more", tmp_path)
    assert [brief(r) for r in rows if r["class"] == "UPLOAD"] == [
        ("UPLOAD", 0xA0, "direct", (520, 260, 2, 1), None, 0, 0, "drawn", (512, 256, 64, 64), 1, 2, 102, 5, None)]


@needs_gcc
def test_a_direct_command_after_a_cut_packet_is_not_the_packets(driver, tmp_path):
    _, rows = play(driver, "more", tmp_path)
    assert [brief(r) for r in rows if r["class"] != "UPLOAD"] == [CASES["TEXPAGE"]]         # direct, no packet address


@needs_gcc
def test_the_hook_is_inert_until_it_is_started(driver, tmp_path):
    head, rows = play(driver, "off", tmp_path)
    assert rows == [] and head["frames"] == 0 and head["commands"] == 0


@needs_gcc
def test_a_directly_sent_command_carries_its_call_chain(driver, tmp_path):
    head, rows = play(driver, "cases", tmp_path)
    if head["callers"] != "backtrace":
        pytest.skip("this C library records no call chains")
    assert all(r["callers"] for r in rows if r["via"] == "direct") and all(not r["callers"] for r in rows if r["via"] == "ot")


# ---- the merge tool on written tables ----------------------------------------------------------------------------------------------

HEAD = ("# fbcensus 1 leg={leg} frames=9 commands=40 textured=7 uploads=2 copies=1 reads=0 fills=3 rows={rows} dropped={dropped} "
        "area_over={area_over} seen_over=0 stage_unknown={stage_unknown} callers={callers} stages=5,6")
ROW_OT = "TEX\t2C\tot\t0,0,64,64\t-\t100\t0000\tdisplay\t0,0,320,240\t3\t4\t6\t104\t106\t5\t00098A00\t-"
ROW_DIRECT = "UPLOAD\tA0\tdirect\t0,0,320,240\t-\t000\t0000\tdisplay\t0,0,320,240\t2\t4\t5\t104\t105\t6\t-\t401010,400110,400210"
ROW_COPY = "COPY\t80\tot\t0,0,16,16\t640,0,16,16\t000\t0000\tnone\t-\t1\t4\t4\t104\t104\t5\t00140010\t-"
NM = ("0000000000400100 T Stage_image_load\t/x/mml/src/main/cd_loader.c:240\n"
      "0000000000400200 T main\t/x/mml/src/pc/game/pc_main.c:700\n"
      "0000000000401000 T LoadImage\t/x/mml/src/pc/psyq/libgpu.c:211\n"
      "0000000000402000 T gpu_soft_gp0\t/x/mml/src/pc/gpu/gpu_soft.c:900\n"
      "0000000000600000 D some_data\n")
MANIFEST = "version: 1\nmilestones:\n- id: leg-a\n  frames: 10\n- id: leg-b\n"
OVERLAYS = "units:\n- id: st05\n  kind: stage\n- id: st06\n  kind: stage\n- id: st07\n  kind: stage\n- id: shl_02\n  kind: shl\n"


def leg_text(leg, rows=(ROW_OT, ROW_DIRECT), count=None, dropped=0, area_over=0, stage_unknown=0, callers="backtrace"):
    head = HEAD.format(leg=leg, rows=len(rows) if count is None else count, dropped=dropped, area_over=area_over,
                       stage_unknown=stage_unknown, callers=callers)
    return "\n".join([head, "# display 0,0,320,240 frames=1..9", "# area 0,240,320,240 frames=1..9", "\t".join(fb.COLUMNS), *rows,
                      f"# end rows={len(rows)}"]) + "\n"


@pytest.fixture
def world(tmp_path):
    legs = tmp_path / "legs"
    legs.mkdir()
    (legs / "leg-a.fbcensus.tsv").write_text(leg_text("leg-a"))
    (legs / "leg-b.fbcensus.tsv").write_text(leg_text("leg-b", rows=(ROW_COPY,)))
    (tmp_path / "manifest.yaml").write_text(MANIFEST)
    (tmp_path / "nm.txt").write_text(NM)
    (tmp_path / "overlays.yaml").write_text(OVERLAYS)
    sym = tmp_path / "sym"
    sym.mkdir()
    (sym / "symbols.us.main.txt").write_text("Fade_overlay_tiles = 0x80098A00;\nOther = 0x80090000;\n")
    (sym / "symbols.us.ovl.st05.txt").write_text("St05_scroll_move = 0x80140000;\n")
    return tmp_path


def run(world, capsys, manifest="manifest.yaml", nm=("--nm", "nm.txt"), symbols="sym", overlays="overlays.yaml", out="out.tsv"):
    args = ["merge", "--legs", str(world / "legs"), "--config", str(world / manifest), nm[0], str(world / nm[1]), "--out",
            str(world / out), "--symbols", str(world / symbols), "--overlays", str(world / overlays)]
    rc = fb.main(args)
    out = capsys.readouterr()
    return rc, out.out, out.err


def test_a_clean_merge_names_the_builders_and_the_coverage(world, capsys):
    rc, out, _ = run(world, capsys)
    assert rc == 0 and "GAP:" not in out, out
    rows = {(r["leg"], r["class"]): r for r in fb.read_table(world / "out.tsv")}
    assert rows[("leg-a", "TEX")]["builder"] == "Fade_overlay_tiles"                       # a static primitive of main
    assert rows[("leg-a", "UPLOAD")]["builder"] == "Stage_image_load (LoadImage)"          # the game function and its libgpu call
    assert rows[("leg-b", "COPY")]["builder"] == "St05_scroll_move+0x10"                   # the stage's overlay symbols
    assert "2 of 2 legs read; 18 frames" in out and "vk_fbcensus: TEX: 1 rows, 3 occurrences" in out
    assert "stages visited (2 of 3): 5,6" in out and "stages not visited: 7 (st07)" in out
    assert "3 rows merged" in out and "0 GAP line(s)" in out


def test_a_packet_far_from_any_symbol_is_a_buffer(world, capsys):
    (world / "legs" / "leg-a.fbcensus.tsv").write_text(leg_text("leg-a", rows=(ROW_OT.replace("00098A00", "000A0000"),)))
    rc, out, _ = run(world, capsys)
    assert rc == 0 and fb.read_table(world / "out.tsv")[0]["builder"] == "buffer@800A0000"


def test_the_report_groups_the_merged_rows_into_cases(world, capsys):
    (world / "legs" / "leg-b.fbcensus.tsv").write_text(leg_text("leg-b"))
    assert run(world, capsys)[0] == 0
    assert fb.main(["report", str(world / "out.tsv")]) == 0
    out = capsys.readouterr().out
    assert "TEX\t2C\tot\t0,0,64,64\t-\tdisplay\t0,0,320,240\tFade_overlay_tiles\t6\t2\t5\tleg-a" in out and "4 rows, 2 cases" in out


# (a) identity: what selects the tables. Nothing is cached or reused; each input below changes the selection on its own.
def test_identity_a_manifest_entry_without_a_table_is_a_gap(world, capsys):
    (world / "legs" / "leg-b.fbcensus.tsv").unlink()
    rc, out, _ = run(world, capsys)
    assert rc == 1 and "GAP: leg-b: no table" in out and "1 of 2 legs read" in out


def test_identity_a_table_no_entry_names_is_a_gap(world, capsys):
    (world / "legs" / "leg-c.fbcensus.tsv").write_text(leg_text("leg-c"))
    rc, out, _ = run(world, capsys)
    assert rc == 1 and "GAP: leg-c.fbcensus.tsv: no manifest entry names it" in out


def test_identity_another_manifest_selects_other_tables(world, capsys):
    (world / "other.yaml").write_text("milestones:\n- id: leg-b\n")
    rc, out, _ = run(world, capsys, manifest="other.yaml")
    assert rc == 1 and "1 of 1 legs read" in out and "GAP: leg-a.fbcensus.tsv: no manifest entry names it" in out
    assert [r["leg"] for r in fb.read_table(world / "out.tsv")] == ["leg-b"]


def test_identity_a_table_under_another_legs_name_is_a_gap(world, capsys):
    (world / "legs" / "leg-b.fbcensus.tsv").write_text(leg_text("leg-a"))
    rc, out, _ = run(world, capsys)
    assert rc == 1 and "GAP: leg-b: the table is leg 'leg-a'" in out


def test_identity_another_symbol_table_names_other_builders(world, capsys):
    (world / "nm.txt").write_text(NM.replace("Stage_image_load", "Movie_frame_show"))
    assert run(world, capsys)[0] == 0
    assert "Movie_frame_show (LoadImage)" in (world / "out.tsv").read_text()


def test_identity_another_symbols_folder_names_other_packets(world, capsys):
    (world / "sym2").mkdir()
    (world / "sym2" / "symbols.us.main.txt").write_text("Menu_window_prims = 0x80098A00;\n")
    (world / "sym2" / "symbols.us.ovl.st05.txt").write_text("St05_other = 0x80140010;\n")
    assert run(world, capsys, symbols="sym2")[0] == 0
    rows = {(r["leg"], r["class"]): r["builder"] for r in fb.read_table(world / "out.tsv")}
    assert rows[("leg-a", "TEX")] == "Menu_window_prims" and rows[("leg-b", "COPY")] == "St05_other"


def test_identity_another_overlay_table_changes_the_coverage_and_the_symbol_file(world, capsys):
    (world / "ovl2.yaml").write_text("units:\n- id: st05\n  kind: stage\n- id: st06\n  kind: stage\n")
    rc, out, _ = run(world, capsys, overlays="ovl2.yaml")
    assert rc == 0 and "stages visited (2 of 2): 5,6" in out and "stages not visited: none" in out
    (world / "ovl3.yaml").write_text("units:\n- id: st06\n  kind: stage\n")              # stage 5 is no stage of this table
    rc, out, _ = run(world, capsys, overlays="ovl3.yaml")
    assert rc == 1 and "GAP: leg-a: stage 5 is not in the overlay table" in out
    assert {r["leg"]: r["builder"] for r in fb.read_table(world / "out.tsv")}["leg-b"] == "buffer@80140010"     # no st05 symbols asked


# (b) fail closed, (f) input states: every state of a table outside what fbcensus.c writes is a GAP line and exit 1
GOOD = leg_text("leg-a")
BROKEN = {
    "empty file": ("", "no `# fbcensus` head line"),
    "no head line": (GOOD.split("\n", 1)[1], "no `# fbcensus` head line"),
    "another format": (GOOD.replace("# fbcensus 1 ", "# fbcensus 2 "), "format '2'"),
    "unknown callers mode": (leg_text("leg-a", callers="libunwind"), "unknown callers mode"),
    "no column line": (GOOD.replace("\tcallers\n", "\tcallers\textra\n"), "no column line"),
    "no end line": (GOOD.rsplit("# end", 1)[0], "no `# end` line"),
    "cut last line": (GOOD[:-1], "the last line is cut"),
    "a row lost": (GOOD.replace(ROW_OT + "\n", ""), "1 rows, the head says 2"),
    "end count wrong": (GOOD.replace("# end rows=2", "# end rows=3"), "2 rows, the head says 2 and the end line 3"),
    "unknown class": (GOOD.replace("TEX\t2C", "BLUR\t2C"), "unknown class 'BLUR'"),
    "unknown route": (GOOD.replace("\tot\t", "\tdma\t"), "unknown route 'dma'"),
    "unknown target": (GOOD.replace("\tdisplay\t0,0,320,240\t3", "\tscreen\t0,0,320,240\t3"), "unknown target 'screen'"),
    "bad rectangle": (GOOD.replace("0,0,64,64", "0,0,64"), "unparsed rectangle"),
    "rectangle outside VRAM": (GOOD.replace("0,0,64,64", "1000,0,64,64"), "outside VRAM"),
    "bad number": (GOOD.replace("\t3\t4\t6\t", "\tx\t4\t6\t"), "unparsed count"),
    "fields missing": (GOOD.replace("\t00098A00\t-", "\t00098A00"), "16 fields"),
    "last before first": (GOOD.replace("\t3\t4\t6\t", "\t3\t7\t6\t"), "a last before a first"),
    "target without area": (GOOD.replace("display\t0,0,320,240\t3", "display\t-\t3"), "areas that do not fit"),
    "copy area on a texture": (GOOD.replace("0,0,64,64\t-", "0,0,64,64\t1,1,2,2"), "areas that do not fit"),
    "texture without target": (GOOD.replace("display\t0,0,320,240\t3", "none\t-\t3"), "a TEX row without a target"),
    "packet on a direct row": (GOOD.replace("6\t-\t401010", "6\t00001000\t401010"), "does not fit the route"),
    "call chain on a packet": (GOOD.replace("\t00098A00\t-", "\t00098A00\t401010"), "a call chain on an ordering-table packet"),
    "dropped rows": (leg_text("leg-a", dropped=4), "4 case(s) dropped"),
    "areas not kept": (leg_text("leg-a", area_over=1), "more drawn areas or display rectangles"),
    "frame without stage": (leg_text("leg-a", stage_unknown=1), "a frame without a stage number"),
    "packet outside RAM": (GOOD.replace("00098A00", "FFFFFFFE"), "packet is outside PS1 RAM"),
    "no game function": (GOOD.replace("401010,400110,400210", "401010,400210"), "without a named game function"),
    "no call chain": (leg_text("leg-a", callers="none").replace("401010,400110,400210", "-"), "the program records no call chains"),
}


@pytest.mark.parametrize("state", sorted(BROKEN))
def test_fail_closed_a_table_outside_the_format_is_a_gap(world, capsys, state):
    text, message = BROKEN[state]
    (world / "legs" / "leg-a.fbcensus.tsv").write_text(text)
    rc, out, _ = run(world, capsys)
    assert rc == 1 and "GAP: leg-a" in out and message in out, out


def test_fail_closed_an_unreadable_table_is_a_gap(world, capsys):
    (world / "legs" / "leg-a.fbcensus.tsv").write_bytes(b"\xff\xfe# fbcensus\n")
    rc, out, _ = run(world, capsys)
    assert rc == 1 and "GAP: leg-a: unreadable" in out


def test_fail_closed_a_half_written_table_is_a_gap(world, capsys):
    (world / "legs" / "leg-b.fbcensus.tsv.tmp").write_text(GOOD)
    rc, out, _ = run(world, capsys)
    assert rc == 1 and "leg-b.fbcensus.tsv.tmp: a half-written table" in out


@pytest.mark.parametrize("cls", fb.CLASSES)
def test_input_states_every_class_the_hook_writes_is_read(tmp_path, cls):
    row = ROW_COPY.replace("COPY", cls) if cls in ("COPY", "READ") else ROW_OT.replace("TEX", cls)
    if cls == "READ":
        row = row.replace("640,0,16,16", "-")
    (tmp_path / "x.tsv").write_text(leg_text("x", rows=(row,)))
    assert fb.read_leg(tmp_path / "x.tsv")[1][0]["class"] == cls


@pytest.mark.parametrize("target", [t for t in fb.TARGETS if t != "none"])
def test_input_states_every_target_the_hook_writes_is_read(tmp_path, target):
    (tmp_path / "x.tsv").write_text(leg_text("x", rows=(ROW_OT.replace("\tdisplay\t", f"\t{target}\t"),)))
    assert fb.read_leg(tmp_path / "x.tsv")[1][0]["target"] == target


@pytest.mark.parametrize("callers", fb.CALLER_MODES)
def test_input_states_both_callers_modes_are_read(tmp_path, callers):
    (tmp_path / "x.tsv").write_text(leg_text("x", rows=(ROW_OT,), callers=callers))
    assert fb.read_leg(tmp_path / "x.tsv")[0]["callers"] == callers


def test_input_states_the_order_of_the_tables_does_not_matter(world, capsys):
    (world / "manifest.yaml").write_text("milestones:\n- id: leg-b\n- id: leg-a\n")
    rc, out, _ = run(world, capsys)
    assert rc == 0 and [r["leg"] for r in fb.read_table(world / "out.tsv")] == ["leg-b", "leg-a", "leg-a"]


def test_fail_closed_a_missing_legs_folder_is_a_setup_error(world, capsys):
    shutil.rmtree(world / "legs")
    rc, _, err = run(world, capsys)
    assert rc == 2 and "no such folder" in err


@pytest.mark.parametrize("state", ["missing", "no-symbol", "a-folder"])
def test_fail_closed_a_main_symbol_file_that_names_nothing_is_a_setup_error(world, capsys, state):
    main = world / "sym" / "symbols.us.main.txt"
    main.unlink()
    if state == "no-symbol":
        main.write_text("/* nothing */\nFade_overlay_tiles 0x80098A00\n")
    elif state == "a-folder":
        main.mkdir()
    rc, _, err = run(world, capsys)
    assert rc == 2 and "missing, unreadable or without a symbol" in err and not (world / "out.tsv").exists()


@pytest.mark.parametrize("state", ["missing", "no-symbol"])
def test_fail_closed_a_stage_symbol_file_that_names_nothing_is_a_gap(world, capsys, state):
    ovl = world / "sym" / "symbols.us.ovl.st05.txt"
    ovl.unlink()
    if state == "no-symbol":
        ovl.write_text("\n")
    rc, out, _ = run(world, capsys)
    assert rc == 1 and "GAP: stage 5: symbols.us.ovl.st05.txt is missing, unreadable or without a symbol" in out
    assert "buffer@80140010" in (world / "out.tsv").read_text()


def test_fail_closed_a_stage_outside_the_overlay_table_is_a_gap(world, capsys):
    (world / "legs" / "leg-a.fbcensus.tsv").write_text(leg_text("leg-a").replace("stages=5,6", "stages=5,255"))
    rc, out, _ = run(world, capsys)
    assert rc == 1 and "GAP: leg-a: stage 255 is not in the overlay table" in out


def test_fail_closed_an_output_that_cannot_be_written_is_a_setup_error(world, capsys):
    rc, _, err = run(world, capsys, out="no-such-folder/out.tsv")
    assert rc == 2 and "cannot be written" in err


def test_fail_closed_a_missing_saved_symbol_table_is_a_setup_error(world, capsys):
    rc, _, err = run(world, capsys, nm=("--nm", "none.txt"))
    assert rc == 2 and "unreadable" in err


def test_fail_closed_a_changed_merged_table_is_refused(world, capsys):
    assert run(world, capsys)[0] == 0
    text = (world / "out.tsv").read_text()
    (world / "out.tsv").write_text(text.replace("leg-b\tCOPY", "leg-b\tSMEAR"))
    assert fb.main(["report", str(world / "out.tsv")]) == 2
    (world / "out.tsv").write_text(text.rsplit("# end", 1)[0])
    assert fb.main(["report", str(world / "out.tsv")]) == 2
    assert fb.main(["report", str(world / "missing.tsv")]) == 2


# (c) exit status: the tool's one child process is nm
def test_exit_status_a_failing_nm_is_a_setup_error(world, capsys):
    rc, out, err = run(world, capsys, nm=("--program", "no-such-program"))
    assert rc == 2 and "nm failed on" in err and "(exit 1)" in err and not (world / "out.tsv").exists()


def test_exit_status_a_missing_nm_is_a_setup_error(world, capsys, monkeypatch):
    monkeypatch.setenv("PATH", str(world))
    rc, _, err = run(world, capsys, nm=("--program", "no-such-program"))
    assert rc == 2 and "nm did not start" in err


def test_exit_status_a_symbol_table_without_functions_is_a_setup_error(world, capsys):
    (world / "nm.txt").write_text("0000000000600000 D some_data\n")
    rc, _, err = run(world, capsys)
    assert rc == 2 and "names no function" in err


# (d) oracle: the tool's one verifier is the row count of a table: it counts the rows it read and compares them with two figures the
# hook wrote apart from the rows (the head's `rows=`, from its table's fill; the end line's, counted while writing). Neither is
# built from the rows the tool read, so a table that lost or gained a row after the hook wrote it is found. (The tests' own expected
# side for the hook is the fixed table CASES, worked out by hand.)
@needs_gcc
@pytest.mark.parametrize("change", ["a row lost", "a row twice"])
def test_oracle_a_table_whose_rows_changed_is_a_gap(driver, world, capsys, change):
    r = subprocess.run([str(driver), "cases"], capture_output=True, text=True)
    assert r.returncode == 0
    lines = r.stdout.replace("leg=cases", "leg=leg-a").split("\n")
    at = next(i for i, x in enumerate(lines) if x.startswith("READ\t"))
    good = world / "legs" / "leg-a.fbcensus.tsv"
    good.write_text("\n".join(lines))
    assert len(fb.read_leg(good)[1]) == len(CASES)                           # the hook's own table passes the check
    good.write_text("\n".join(lines[:at] + ([] if change == "a row lost" else [lines[at]] * 2) + lines[at + 1:]))
    rc, out, _ = run(world, capsys)
    assert rc == 1 and "GAP: leg-a: " in out and "the head says 6" in out and "1 of 2 legs read" in out


# (e) foreign syntax: the YAML manifest and overlay table. The accepted and refused forms are listed in the tool's own text.
@pytest.mark.parametrize("text", [
    "milestones:\n- id: leg-a\n- id: leg-b\n",                              # block sequence, plain scalars
    "milestones: [{id: leg-a}, {id: leg-b}]\n",                             # flow sequence of flow mappings
    "milestones:\n- id: 'leg-a'\n- id: \"leg-b\"\n",                        # quoted scalars
    "{milestones: [{id: leg-a}, {id: leg-b}]}\n",                           # a flow mapping at the top
    "version: 1\nmilestones:\n- id: leg-a\n  frames: 3\n- frames: 4\n  id: leg-b\nother: x\n",     # other keys beside the ones read
    "milestones:\n- id: !!str leg-a\n- id: leg-b\n",                         # an explicit !!str tag
    "name: &n leg-a\nmilestones:\n- id: *n\n- id: leg-b\n",                  # an id through an alias
    "milestones:\n- id: leg-a\n  presses: &p [1, 2]\n- id: leg-b\n  presses: *p\n",      # anchors and aliases beside the id
], ids=["block", "flow", "quoted", "flow-top", "other-keys", "str-tag", "alias-id", "anchors"])
def test_foreign_syntax_accepted_manifest_forms(tmp_path, text):
    (tmp_path / "m.yaml").write_text(text)
    assert fb.manifest_ids(tmp_path / "m.yaml") == ["leg-a", "leg-b"]


@pytest.mark.parametrize("text", [
    "- id: leg-a\n",                                # a sequence at the top
    "just text\n",                                  # a scalar at the top
    "version: 1\n",                                 # no milestones
    "milestones: []\n",                             # an empty list
    "milestones:\n  leg-a: {}\n",                   # a mapping in place of the list
    "milestones:\n- leg-a\n",                       # entries that are no mappings
    "milestones:\n- id: 7\n",                       # an id that is no string
    "milestones:\n- id: a/b\n",                     # an id that is a path
    "milestones:\n- id: leg-a\n- id: leg-a\n",      # an id twice
    "milestones:\n- id: [unclosed\n",               # not YAML
    "milestones:\n- id: !!python/name:os.system x\n",   # a tag safe_load refuses
    "milestones:\n- id: |\n    leg-a\n",         # a block scalar (its line end is part of the id)
    "milestones:\n- id: >-\n    leg a\n",        # a folded scalar with a space
    "milestones:\n- id: ''\n",                   # an empty id
    "milestones:\n- id: ..\n",                   # an id that is no plain name
    "milestones:\n- id: leg-a\n  id: leg-b\n",   # `id` twice in one entry
    "milestones:\n- id: leg-a\nmilestones:\n- id: leg-b\n",     # `milestones` twice
    "milestones:\n- id: !!int 7\n",              # an explicit tag that is no string
], ids=["sequence", "scalar", "no-list", "empty", "mapping", "plain-entries", "int-id", "path-id", "repeat", "invalid", "tag",
        "block-scalar", "folded", "empty-id", "dots", "id-twice", "list-twice", "int-tag"])
def test_foreign_syntax_refused_manifest_forms(world, capsys, text):
    (world / "manifest.yaml").write_text(text)
    rc, _, err = run(world, capsys)
    assert rc == 2 and "setup error" in err and not (world / "out.tsv").exists()


def test_foreign_syntax_a_missing_manifest_is_a_setup_error(world, capsys):
    rc, _, err = run(world, capsys, manifest="none.yaml")
    assert rc == 2 and "unreadable manifest" in err


@pytest.mark.parametrize("text", [
    "units:\n- id: st05\n  kind: stage\n- id: shl_02\n  kind: shl\n",                    # block
    "{units: [{id: st05, kind: stage}, {kind: shl, id: shl_02}]}\n",                     # flow
    "other: 1\nunits:\n- id: 'st05'\n  kind: \"stage\"\n  size: 4\n- just-a-name\n",       # quoted, other keys, an entry that is no mapping
], ids=["block", "flow", "quoted"])
def test_foreign_syntax_accepted_overlay_tables(tmp_path, text):
    (tmp_path / "o.yaml").write_text(text)
    assert fb.stage_ids(tmp_path / "o.yaml") == {5: "st05"}


@pytest.mark.parametrize("text", ["- id: st05\n", "units: []\n", "units:\n- id: shl_02\n  kind: shl\n", "units: [\n",
                                  "units:\n- id: st05\n  kind: stage\n  kind: shl\n", "units: []\nunits:\n- id: st05\n  kind: stage\n",
                                  "units:\n- id: st5\n  kind: stage\n", "units:\n- id: ST05\n  kind: stage\n"],
                         ids=["sequence", "empty", "no-stage", "invalid", "kind-twice", "units-twice", "short-id", "upper-id"])
def test_foreign_syntax_refused_overlay_tables(world, capsys, text):
    (world / "overlays.yaml").write_text(text)
    rc, _, err = run(world, capsys)
    assert rc == 2 and "setup error" in err


def test_the_repo_overlay_table_lists_the_stage_overlays():
    stages = fb.stage_ids(ROOT / "config" / "overlays.us.yaml")
    assert len(stages) == 31 and stages[0] == "st00" and all(v == f"st{k:02x}" for k, v in stages.items())


# ---- the writer pc_game uses (fbcensus_begin_dir; m7-fbpath20a): it writes only inside the folder it is given ----

LONG = "n" * 200
# (press file, the name by Unix rules, the name by Windows rules); None: refused
LEG_NAMES = [
    ("leg.press", "leg", "leg"),
    ("leg", "leg", "leg"),
    ("", "run", "run"),
    ("config/pc_play_01.press", "pc_play_01", "pc_play_01"),
    ("/abs/dir/leg.press", "leg", "leg"),
    ("../leg.press", "leg", "leg"),
    ("a/../../leg.press", "leg", "leg"),
    ("..\\leg.press", None, "leg"),                     # the review's form: a parent folder by Windows' separator
    ("..\\..\\leg.press", None, "leg"),
    ("a\\b/c.press", "c", "c"),
    ("a/b\\c.press", None, "c"),
    ("C:leg.press", None, "leg"),                       # a drive prefix without a separator
    ("C:\\dir\\leg.press", None, "leg"),
    ("c:/dir/leg.press", "leg", "leg"),
    ("\\\\host\\share\\leg.press", None, "leg"),
    ("C:..", None, None),
    ("C:..\\..", None, None),
    ("C:", None, None),
    ("C:D:leg.press", None, None),                      # path syntax left after the prefix
    ("dir\\leg:stream.press", None, None),
    ("leg:stream", None, None),
    ("dir/", None, None),                               # no file name
    ("dir\\", None, None),
    (".", None, None),
    ("..", None, None),
    ("a/..", None, None),
    ("a\\..", None, None),
    ("a/.", None, None),
    ("..press", None, None),                            # `.` once `.press` is off
    ("...press", None, None),                           # `..` once `.press` is off
    (".press", ".press", ".press"),                     # no name before the ending: kept whole, a plain name
    ("...", "...", "..."),
    ("a\tb.press", None, None),
    ("a\nb", None, None),
    (LONG + ".press", LONG, LONG),
    (LONG + "n.press", None, None),
    ("dir/" + LONG + "n", None, None),
]


@needs_gcc
@pytest.mark.parametrize("system", ["unix", "windows"])
@pytest.mark.parametrize("leg,unix,windows", LEG_NAMES, ids=[repr(x[0])[:24] for x in LEG_NAMES])
def test_writer_names_the_table_by_the_bare_file_name(driver, system, leg, unix, windows):
    want = unix if system == "unix" else windows
    r = subprocess.run([str(driver), "name", system, leg], capture_output=True, text=True)
    if want is None:
        assert r.returncode == 3 and r.stdout.startswith("refused: the framebuffer census cannot name its table") and r.stdout.count("\n") == 1
    else:
        assert r.returncode == 0 and r.stdout == want + "\n"
        # whatever is accepted is one plain name on both systems
        assert want not in (".", "..") and not set(want) & set("/\\:") and len(want) <= 200


def write_dir(driver, folder, leg=None, cwd=None):
    return subprocess.run([str(driver), "dir", str(folder)] + ([leg] if leg is not None else []), capture_output=True, text=True, cwd=cwd)


def tree(folder):
    """Every name below `folder`, with a link's target (not followed) or a file's bytes."""
    found = {}
    for p in sorted(Path(folder).rglob("*")):
        rel = str(p.relative_to(folder))
        found[rel] = ("link", os.readlink(p)) if p.is_symlink() else ("dir",) if p.is_dir() else ("file", p.read_bytes())
    return found


def whole(table, leg):
    head, rows = fb.read_leg(table)
    assert head["leg"] == leg and head["rows"] == len(CASES) and sorted(r["class"] for r in rows) == sorted(CASES)
    return True


@needs_gcc
def test_writer_writes_the_table_and_replaces_a_plain_file(driver, tmp_path):
    out = tmp_path / "out"
    out.mkdir()
    r = write_dir(driver, out, "legs/leg-a.press")
    assert r.returncode == 0 and r.stdout == "" and r.stderr == ""
    assert sorted(tree(out)) == ["leg-a.fbcensus.tsv"] and whole(out / "leg-a.fbcensus.tsv", "leg-a")
    (out / "leg-a.fbcensus.tsv").write_text("an older table\n")
    r = write_dir(driver, out, "legs/leg-a.press")
    assert r.returncode == 0 and r.stderr == "" and sorted(tree(out)) == ["leg-a.fbcensus.tsv"] and whole(out / "leg-a.fbcensus.tsv", "leg-a")
    r = write_dir(driver, out)
    assert r.returncode == 0 and r.stderr == "" and sorted(tree(out)) == ["leg-a.fbcensus.tsv", "run.fbcensus.tsv"]


@needs_gcc
@pytest.mark.parametrize("leg", ["..\\leg.press", "..", "sub/..", "C:leg.press", "sub/"], ids=["backslash", "dotdot", "sub-dotdot", "drive", "no-name"])
def test_writer_refuses_a_name_with_path_syntax_and_writes_nothing(driver, tmp_path, leg):
    out = tmp_path / "top" / "out"
    out.mkdir(parents=True)
    before = tree(tmp_path)
    r = write_dir(driver, out, leg, cwd=out)
    assert r.returncode == 2 and r.stderr.startswith("fbcensus_driver: the framebuffer census cannot name its table") and r.stderr.count("\n") == 1
    assert tree(tmp_path) == before


@needs_gcc
def test_writer_takes_a_press_file_in_parent_folders_into_its_own_folder(driver, tmp_path):
    out = tmp_path / "top" / "out"
    out.mkdir(parents=True)
    r = write_dir(driver, out, "../../../leg.press", cwd=out)
    assert r.returncode == 0 and r.stderr == "" and sorted(tree(tmp_path)) == ["top", "top/out", "top/out/leg.fbcensus.tsv"]


@needs_gcc
@pytest.mark.parametrize("kind", ["file", "dangling", "folder"])
def test_writer_leaves_a_link_at_the_temporary_name(driver, tmp_path, kind):
    out, outside = tmp_path / "out", tmp_path / "outside"
    out.mkdir()
    outside.mkdir()
    if kind == "file":
        (outside / "victim").write_text("not the census's\n")
    link = out / "leg.fbcensus.tsv.tmp"
    link.symlink_to(outside if kind == "folder" else outside / "victim")
    before = tree(tmp_path)
    r = write_dir(driver, out, "leg.press")
    assert r.returncode == 0 and r.stderr.startswith("pc_game: fbcensus: no table leg.fbcensus.tsv in ") and r.stderr.count("\n") == 1
    assert "cannot create the temporary file leg.fbcensus.tsv.tmp" in r.stderr
    assert tree(tmp_path) == before         # the link, what it names and the folder are as they were; no table


@needs_gcc
@pytest.mark.parametrize("kind", ["link", "dangling", "folder", "two-names"])
def test_writer_replaces_only_a_plain_file_at_the_final_name(driver, tmp_path, kind):
    out, outside = tmp_path / "out", tmp_path / "outside"
    out.mkdir()
    outside.mkdir()
    final = out / "leg.fbcensus.tsv"
    if kind == "folder":
        final.mkdir()
    elif kind == "two-names":
        (outside / "victim").write_text("not the census's\n")
        os.link(outside / "victim", final)
    else:
        if kind == "link":
            (outside / "victim").write_text("not the census's\n")
        final.symlink_to(outside / "victim")
    before = tree(tmp_path)
    r = write_dir(driver, out, "leg.press")
    assert r.returncode == 0 and r.stderr.startswith("pc_game: fbcensus: no table leg.fbcensus.tsv in ") and r.stderr.count("\n") == 1
    assert "not a plain file with a single link" in r.stderr
    assert tree(tmp_path) == before         # nothing replaced, no temporary file left


@needs_gcc
@pytest.mark.parametrize("kind", ["missing", "a-file", "dangling", "empty"])
def test_writer_needs_its_folder_at_the_start(driver, tmp_path, kind):
    out = tmp_path / "out"
    if kind == "a-file":
        out.write_text("a file\n")
    elif kind == "dangling":
        out.symlink_to(tmp_path / "nowhere")
    before = tree(tmp_path)
    r = write_dir(driver, "" if kind == "empty" else out, "leg.press")
    assert r.returncode == 2 and r.stderr.count("\n") == 1
    assert ("needs a folder" if kind == "empty" else "cannot open its folder") in r.stderr
    assert tree(tmp_path) == before         # no folder made, nothing written


@needs_gcc
def test_writer_stays_in_the_folder_it_opened(driver, tmp_path):
    out, moved, alt = tmp_path / "out", tmp_path / "moved", tmp_path / "alt"
    out.mkdir()
    alt.mkdir()
    r = subprocess.run([str(driver), "swap", str(out), "leg.press", str(moved), str(alt)], capture_output=True, text=True)
    assert r.returncode == 0 and r.stderr == ""
    assert out.is_symlink() and sorted(tree(alt)) == [] and sorted(tree(moved)) == ["leg.fbcensus.tsv"] and whole(moved / "leg.fbcensus.tsv", "leg")


@needs_gcc
def test_writer_second_run_leaves_the_first_runs_temporary_file(driver, tmp_path):
    """Two runs at once, the moment made still: the other run's temporary file is there (a plain file, half written)."""
    out = tmp_path / "out"
    out.mkdir()
    (out / "leg.fbcensus.tsv.tmp").write_text("# fbcensus 1 half\n")
    (out / "leg.fbcensus.tsv").write_text("the table before\n")
    before = tree(out)
    r = write_dir(driver, out, "leg.press")
    assert r.returncode == 0 and r.stderr.count("\n") == 1 and "another run is writing this table or left it" in r.stderr
    assert tree(out) == before


@needs_gcc
def test_writer_two_runs_at_once_leave_one_whole_table(driver, tmp_path):
    """Really at once, 8 runs of one leg, 40 rounds: each run either writes the table or says in one line that another run's temporary
    file was there; the table is whole after every round and no temporary file stays. (The order is the system's: this case cannot
    say which run wins, and before m7-fbpath20a it failed only when two writes happened to interleave. A run that examined the
    table in the moment another run's rename replaced it read a file with no link and refused it: tip gate 261222-085150-444a6a,
    one failure in 6 rounds; hence 40.)"""
    out = tmp_path / "out"
    out.mkdir()
    wrote = 0
    for _ in range(40):
        runs = [subprocess.Popen([str(driver), "dir", str(out), "leg.press"], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
                for _ in range(8)]
        ends = [(p.communicate(), p.returncode) for p in runs]
        for (so, se), rc in ends:
            assert rc == 0 and so == ""
            assert se == "" or (se.count("\n") == 1 and "cannot create the temporary file leg.fbcensus.tsv.tmp (File exists)" in se), se
        wrote += sum(1 for (_, se), _ in ends if se == "")
        assert sum(1 for (_, se), _ in ends if se == "") >= 1
        assert sorted(tree(out)) == ["leg.fbcensus.tsv"] and whole(out / "leg.fbcensus.tsv", "leg")
    assert wrote >= 40


# ---- the Windows build has no writer (m7-fbpath20afix1): one line, no census, no file ----

NO_WRITER_LINE = "pc_game: fbcensus: the framebuffer census is not in the Windows build\n"
FILE_CALLS = re.compile(r"open|creat|rename|unlink|remove|stat|MoveFile|DeleteFile|CreateFile|mkdir|rmdir|link", re.I)


@needs_gcc
@pytest.mark.parametrize("leg", [None, "leg.press", "..\\leg.press", "NUL.press"])
def test_no_writer_build_says_so_in_one_line_and_goes_on(driver_no_writer, tmp_path, leg):
    out = tmp_path / "out"
    out.mkdir()
    (out / "kept").write_text("kept")
    r = write_dir(driver_no_writer, out, leg, cwd=tmp_path)
    # the driver plays its stream to the end (exit 0): the program went on
    assert (r.returncode, r.stdout, r.stderr) == (0, "", NO_WRITER_LINE)
    assert tree(tmp_path) == {"out": ("dir",), "out/kept": ("file", b"kept")}


@needs_gcc
def test_no_writer_build_needs_no_folder(driver_no_writer, tmp_path):
    r = write_dir(driver_no_writer, tmp_path / "missing", "leg.press", cwd=tmp_path)
    assert (r.returncode, r.stdout, r.stderr) == (0, "", NO_WRITER_LINE) and tree(tmp_path) == {}


@needs_gcc
def test_no_writer_build_keeps_the_census_itself(driver, driver_no_writer, tmp_path):
    """The same streams give the same table in both builds: the head, and every row without its call chain (return addresses, which
    differ between two programs; rows of one key are written in the order of those addresses, so the rows are compared sorted)."""
    for mode in ("cases", "empty", "target", "off"):
        got = []
        for name, d in (("with", driver), ("without", driver_no_writer)):
            r = subprocess.run([str(d), mode], capture_output=True, text=True)
            assert (r.returncode, r.stderr) == (0, "") and r.stdout.startswith("# fbcensus 1 "), (mode, name)
            (tmp_path / name).mkdir(exist_ok=True)
            head, rows = play(d, mode, tmp_path / name)
            got.append((head, sorted((brief(row) for row in rows), key=repr)))
        assert got[0] == got[1], mode
        assert len(got[0][1]) == got[0][0]["rows"], mode


def undefined(obj):
    """The names an object imports (nm -u); nm failing or printing nothing fails the test, an object with no imports is not believed."""
    r = subprocess.run(["nm", "-u", str(obj)], capture_output=True, text=True)
    names = [line.split()[-1] for line in r.stdout.splitlines() if line.split()]
    assert r.returncode == 0 and r.stderr == "" and names, (r.returncode, r.stderr)
    return names


@needs_gcc
def test_no_writer_object_imports_no_file_call(tmp_path):
    flags = ["-m64", "-O2", "-DVERSION_PC", "-funsigned-char", "-fno-strict-aliasing", "-fcommon", f'-DPC_REPO_ROOT="{ROOT}"',
             f"-I{ROOT / 'include'}", f"-I{PC / 'runtime'}", f"-I{PC / 'gpu'}"]
    found = {}
    for name, defines in (("with", []), ("without", ["-DFBCENSUS_NO_WRITER"])):
        obj = tmp_path / f"{name}.o"
        subprocess.run(["gcc", *flags, *defines, "-c", str(PC / "gpu" / "fbcensus.c"), "-o", str(obj)], check=True)
        found[name] = [n for n in undefined(obj) if FILE_CALLS.search(n)]
    # the rule sees the writer's calls where the writer is (else an empty list below would prove nothing)
    assert all(any(call in n for n in found["with"]) for call in ("openat", "renameat", "unlinkat")), found["with"]
    assert found["without"] == []
