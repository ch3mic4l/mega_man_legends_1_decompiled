"""Exercise the shared menu and save handlers against synthetic PS1 memory."""
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def test_start_menu_save(tmp_path):
    def run(*args):
        return subprocess.check_output(args, cwd=ROOT)

    flags = ["gcc", "-std=gnu17", "-DVERSION_PC", "-DNON_MATCHING", "-Iinclude",
             "-funsigned-char", "-fno-strict-aliasing", "-fwrapv", "-fno-inline",
             "-ffunction-sections", "-fdata-sections", "-O1"]
    symbols = (ROOT / "config/symbols.us.main.txt").read_text()
    addresses = dict(re.findall(r"^(\w+) = 0x(\w+);", symbols, re.M))
    traces = []
    for hooks in (False, True):
        objects = []
        for unit in ("src/main/collide_moji_hud", "src/main/start_menu", "src/main/memcard_save",
                     "src/pc/features/options/option_table", "src/pc/features/start_menu_save", "src/pc/runtime/ps1ram", "tests/start_menu_save"):
            src = ROOT / (unit + ".c")
            obj = tmp_path / (unit.replace("/", "_") + ".o")
            if not hooks and unit.startswith("src/main"):
                lines = src.read_text().splitlines(True)
                src = tmp_path / src.name
                src.write_text("".join(s for s in lines if "PC_HOOK(save_" not in s))
            run(*flags, "-c", src, "-o", obj)
            if unit.startswith("src/main"):
                for name in ("Start_status_strip_draw", "Save_encode_title_glyphs", "Save_header_build",
                             *(f"Buster_sort_parts_by_stat{i}" for i in range(1, 5))):
                    run("objcopy", "--weaken-symbol=" + name, obj)
            objects.append(obj)

        # Bind overlapping data labels as in the game. The packer writes the
        # ring while the loader reads labels inside it and the stage request.
        names = set(re.findall(r" U (\w+)", run("nm", "-u", *objects).decode()))
        aliases = []
        for name in sorted(names):
            addr = int(addresses.get(name, name[2:] if re.fullmatch(r"D_800[0-9A-F]{5}", name) else "0"), 16)
            if 0x80080000 <= addr < 0x80100000:
                aliases.append(f"-Wl,--defsym={name}=ps1ram+{addr - 0x80000000}")
        exe = tmp_path / "save"
        run(*flags, "-Wl,--gc-sections", *objects, *aliases, "-o", exe)
        traces.append(run(exe))
        if hooks:
            run(exe, "on")
    assert traces[0] and traces[0] == traces[1]


def disc_walk(stage):
    """Run separately in a game-data job after make check and make pc.

    As in the card host walk, start with a forged Continue. Use the game's
    actual START and card menus. Keep all pictures and cards in the job.
    """
    import sys
    import tempfile
    sys.path.insert(0, str(ROOT / "tools/pc"))
    import redux_frame
    import savesum_check

    def play(*args):
        result = subprocess.run([sys.executable, "tools/pc/game_run.py", "--timeout", "150",
                                 "--trace-state", *args], cwd=ROOT, timeout=180)
        log = (ROOT / "build/pc/pc_game.log").read_text()
        result.check_returncode()
        print("\n".join(line for line in log.splitlines() if "main state" in line or "pc_game: START " in line)[-1800:])
        return log

    # Area 0 arrivals documented in docs/playthrough/3-clozer.md (market)
    # and docs/pc-ahead.md (Cardon). No dependency on overlay symbol names.
    pos = {4: "-3584,-1,3072,2048", 14: "-3179,-385,2816,0"}[stage]
    name = "saveany-" + str(stage)
    cards = ROOT / "build/pc/cards"
    old, active = cards / (name + ".mcd"), cards / (name + "-2.0.mcd")
    assert not old.exists() and not active.exists()
    play("--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS", "--frames", "10000",
         "--save-at", "pass:8000", "0", "--save-card", old.name, "--save-stage", str(stage),
         "--save-entry", "0", "--save-pos=" + pos)
    seed = old.read_bytes()
    cont = ["--card1", str(old), "--press", "cd:9+400", "START", "--press", "cd:9+700", "DOWN",
            "--press", "cd:9+800", "CROSS", "--press", "cd:9+1100", "CROSS",
            "--press", "cd:9+1300", "CROSS", "--press", "cd:9+1500", "CROSS"]
    menu = [*cont, "--press", "pass:7000", "START"]
    with tempfile.TemporaryDirectory(dir=ROOT / "build/pc") as work:
        pictures = []
        for extra in ([], ["--save-anywhere"]):
            path = str(Path(work) / "menu.png")
            log = play(*menu, "--frames", "8100", "--", *extra, "--dump-at", "pass:7600", path)
            assert "main state 4 step 2" in log
            w, h, pixels = redux_frame.read_png(Path(path).read_bytes())
            pictures.append(pixels)
            Path(path).unlink()
        # With the same cursor and help, the extra row must leave the
        # status and lower help windows unchanged.
        rows = [y for y in range(h) if pictures[0][3*w*y:3*w*(y+1)] != pictures[1][3*w*y:3*w*(y+1)]]
        print("menu changed rows", min(rows), max(rows), "height", h)
        assert min(rows) >= h//4 and max(rows) < 188*h//240
    imported = active.read_bytes()
    # Visit every row and return to Save. Check the live cursor before
    # accepting a state transition as evidence of a menu save.
    navigate = [arg for i, key in enumerate(["DOWN"] * 6 + ["UP", "CROSS"])
                for arg in ("--press", f"pass:{7500 + i*100}", key)]
    log = play(*menu, "--frames", "13500", *navigate, "--press", "pass:10000", "CROSS",
               "--press", "pass:10400", "CROSS", "--press", "pass:11000", "CROSS",
               "--press", "pass:11500", "CROSS", "--", "--save-anywhere")
    assert re.findall(r"START cursor=(\d+) choices=7 edge=", log)[:8] == list("01234565")
    assert "START choice=5" in log
    assert "main state 6 step 0" in log
    assert f"START packing entrance for stage={stage} area=0" in log
    saved = active.read_bytes()
    assert seed == old.read_bytes() and saved[0x2180:0x2184] != imported[0x2180:0x2184]
    assert savesum_check.check_card(saved) == [("BASLUS-00603-DASH00", [])]
    assert saved[0x21C0:0x21CA] == seed[0x21C0:0x21CA]
    log = play(*cont, "--frames", "8000")
    assert f"stage={stage} " in log and "main state 3 step 2" in log
    assert seed == old.read_bytes()
    print("START save and Continue passed for stage", stage)


def arena_walk():
    """Use the chapter 8 Main Gate route from docs/playthrough/4-maingate-ending.md."""
    import sys

    def play(*args):
        subprocess.run([sys.executable, "tools/pc/game_run.py", "--timeout", "180",
                        "--trace-state", *args], cwd=ROOT, timeout=210, check=True)
        log = (ROOT / "build/pc/pc_game.log").read_text()
        print("\n".join(line for line in log.splitlines() if "main state" in line or "pc_game: START " in line)[-1800:])
        return log

    cards = ROOT / "build/pc/cards"
    source = cards / "saveany-arena.mcd"
    active = cards / "saveany-arena-2.0.mcd"
    assert not source.exists() and not active.exists()
    play("--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS", "--frames", "8100",
         "--save-at", "pass:8000", "0", "--save-card", "saveany-seed.mcd", "--save-stage", "26",
         "--save-entry", "2", "--save-pos=0,-1,-3072,0", "--", "--no-audio", "--cd-timing", "cpu")
    subprocess.run([sys.executable, "tools/pc/story_card.py", cards / "saveany-seed.mcd",
                    source, "--chapter", "8"], cwd=ROOT, check=True)
    seed = source.read_bytes()
    # First mount adds the 2.0 import record. Compare each card to its
    # own baseline so either replay writing the slot fails the test.
    play("--card1", str(source), "--frames", "600", "--", "--no-audio", "--cd-timing", "cpu")
    imported = active.read_bytes()
    assert source.read_bytes() == seed
    assert imported[0x2000:0x2200] == seed[0x2000:0x2200]
    route = ["--card1", str(source), "--press-file", "config/pc_play_seg_maingate.press",
             "--press", "pass:9560", "START", "--frames", "11000"]
    navigate = [arg for i, key in enumerate(["DOWN"] * 5 + ["CROSS", "DOWN"])
                for arg in ("--press", f"pass:{9950 + i*100}", key)]
    for option in ([], ["--save-anywhere"]):
        log = play(*route, *navigate, "--", "--no-audio", "--cd-timing", "cpu", *option)
        assert "main state 4 step 2" in log and "main state 6 step 0" not in log
        if option:
            assert re.search(r"START save stage=26 area=15 (Battle|Boss battle) in progress", log)
            assert "START cursor=5 choices=7 edge=4000" in log
            assert "START cursor=5 choices=7 edge=0040" in log
            assert "START choice=5" not in log
        else:
            assert "START save stage=" not in log
        assert source.read_bytes() == seed
        assert active.read_bytes() == imported
    print("Main Gate refusal passed")


if __name__ == "__main__":
    for destination in (4, 14):
        disc_walk(destination)
    arena_walk()
