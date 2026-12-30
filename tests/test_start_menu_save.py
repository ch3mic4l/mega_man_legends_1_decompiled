"""Exercise the shared menu and save handlers against synthetic PS1 memory."""
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]


# The refusal in the Downtown attack (stage 5 area 1).
ATTACK = "(stage == 5 && area == 1 && Sce_flag_test(9) && !Sce_flag_test(0x59)) ||"

# The refusal in the last phase of the City Hall raid (stage 6 area 2).
RAID = "stage == 6 && area == 2 && Sce_flag_test(0x626) && !Sce_flag_test(0x640)"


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
                     "src/main/camera", "src/main/stage_record_level",
                     "src/pc/features/options/option_table", "src/pc/features/start_menu_save", "src/pc/features/save_rescue", "src/pc/runtime/ps1ram", "tests/start_menu_save"):
            src = ROOT / (unit + ".c")
            obj = tmp_path / (unit.replace("/", "_") + ".o")
            if not hooks and unit.startswith("src/main"):
                lines = src.read_text().splitlines(True)
                src = tmp_path / src.name
                src.write_text("".join(s for s in lines if "PC_HOOK(save_" not in s))
            run(*flags, "-c", src, "-o", obj)
            if unit.startswith("src/main"):
                for name in ("Card_screen_step", "Start_status_strip_draw", "Save_encode_title_glyphs", "Save_header_build",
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
        traces.append(run(exe, "off") if hooks else run(exe))
        if hooks:
            run(exe, "on")
            feature = ROOT / "src/pc/features/start_menu_save.c"
            for store, failure in [
                    ("stage == 0xA && area == 0", "m[102] == 0xB0"),
                    ("stage == 0x19 && area == 0", "m[102] == 0xB0"),
                    ("if (origin == MENU_SCREEN) {", "Stage_request->dst[0] == x"),
                    ("idx[0].node = node;", "idx[0].node == 0"),
                    ("memcpy(Stage_choice_words, choices, sizeof choices);", "memcmp(choices,"),
                    ("memcpy(Game_work + 0x28, totals, sizeof totals);", "memcmp(totals,"),
                    ("memcpy(Game_work + 0x66, counts, sizeof counts);", "memcmp(counts,"),
                    ("quit_row = enabled() ? 6 : 5;", "m[10] == count"),
                    # The place printed last is the one that failed.
                    (ATTACK, "attack under way\nsave: "),
                    ("Sce_flag_test(9) && ", "attack not begun\nsave: "),
                    (" && !Sce_flag_test(0x59)", "attack won\nsave: "),
                    (RAID, "last machine falling\nsave: "),
                    (" && Sce_flag_test(0x626)", "last phase not begun\nsave: "),
                    ("stage == 6 && area == 2 && ", "another City Hall area\nsave: "),
                    ("6 && area == 2 && ", "area 2 of another stage\nsave: "),
                    (" && !Sce_flag_test(0x640)", "raid won\nsave: "),
                    *((f"case {n}: ", f"stage {int(n, 0):02X} without Save\nsave: ") for n in ("2", "0x15", "0x16", "0x17", "0x18", "0x1B")),
                    ("case 0x1B: case 0x1E:", "stage 1E without Save\nsave: ")]:
                source = feature.read_text()
                assert source.count(store) == 1
                mutant = tmp_path / feature.name
                missing_quit = store.startswith("quit_row")
                replacement = "case 0x1B:" if store.endswith("case 0x1E:") else ""
                if store == "stage == 6 && area == 2 && ":
                    replacement = "stage == 6 && "
                elif store == "6 && area == 2 && ":
                    replacement = "stage && area == 2 && "
                elif store.startswith("stage =="):
                    replacement = "0"
                elif missing_quit:
                    replacement = "if (!enabled()) return; quit_row = 6;"
                elif store.startswith("if (origin"):
                    replacement = "if (origin == MENU_SCREEN && entrance.b16) {"
                mutant.write_text(source.replace(store, replacement))
                run(*flags, "-iquote", feature.parent, "-c", mutant,
                    "-o", tmp_path / "src_pc_features_start_menu_save.o")
                run(*flags, "-Wl,--gc-sections", *objects, *aliases, "-o", exe)
                result = subprocess.run([exe, "off" if missing_quit else "on"], cwd=tmp_path, capture_output=True)
                assert result.returncode == -6 and failure.encode() in result.stderr, result.stderr
                print("START caught", store, failure)
    # Five original commands, Close, Triangle, START and Select. Compare
    # both sides of each action, omitting only the separate Quit trial.
    stride = 2 * (4 + 0x210 + 4)
    assert len(traces[0]) == 9 * stride and len(traces[1]) == 10 * stride
    for i in range(9):
        assert traces[0][i*stride:(i+1)*stride] == traces[1][i*stride:(i+1)*stride], i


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
    log = play(*menu, "--frames", "13500", *navigate, *presses(10000, SAVE + CANCEL),
               "--press", "pass:13000", "START", "--", "--save-anywhere")
    compare_visit(log)
    assert re.findall(r"START cursor=(\d+) choices=8 edge=", log)[:8] == list("01234565")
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
            assert "START cursor=5 choices=8 edge=4000" in log
            assert "START cursor=5 choices=8 edge=0040" in log
            assert "START choice=5" not in log
        else:
            assert "START save stage=" not in log
        assert source.read_bytes() == seed
        assert active.read_bytes() == imported
    print("Main Gate refusal passed")


SAVE = ["CROSS"] * 4
CANCEL = ["DOWN", "DOWN", "CROSS"]


def presses(start, keys, gap=400):
    return [arg for i, key in enumerate(keys) for arg in ("--press", f"pass:{start+i*gap}", key)]


def worlds(log, event):
    return [dict(field.split("=") for field in row.split())
            for row in re.findall(rf"START world {event} (.*)", log)]


def compare_visit(log, visits=1):
    before, after = worlds(log, "choice"), worlds(log, "exit")
    assert len(before) == len(after) == visits, (before, after)
    opened, ready = worlds(log, "open"), worlds(log, "ready")
    assert len(opened) == visits + 1 and len(ready) == visits, (opened, ready)
    for original, a, held, b in zip(opened, before, ready, after):
        assert "sentinel" in held
        assert held == b, {k: (v, b[k]) for k, v in held.items() if v != b[k]}
        # START toggles bit 0 of occupied slots' byte 6 (Pool_apply_hold_flags).
        # Check every byte against the records before START applied the effect.
        for key in ("actors", "players"):
            assert original[key] == b[key], (key, original[key], b[key])
            a.pop(key)
            b.pop(key)
        # START's own windows and menu state give way to ordinary play.
        assert b.pop("windows") == "0", "active card window"
        assert b.pop("state") == "3/1"
        assert a.pop("state") == "4/2"
        a.pop("windows")
        assert a == b, {k: (v, b[k]) for k, v in a.items() if v != b[k]}
    for segment in log.split("START world exit ")[1:]:
        assert "main state 3 step 2" in segment and "START save stage=" in segment
    return before[0]


def ruin_walk(quick=False):
    """Replay the opening ruin through the door into area 1. Stop before firing."""
    import random
    import sys
    import tempfile
    from functools import reduce
    from operator import xor
    from struct import unpack_from

    import os
    import threading
    sys.path.insert(0, str(ROOT / "tools/pc"))
    import jev_run
    import savesum_check

    def play(*args, extra=()):
        result = subprocess.run([sys.executable, "tools/pc/game_run.py", "--timeout", "180",
                                 "--trace-state", *args, "--", "--save-anywhere", *extra],
                                cwd=ROOT, timeout=210, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        log = (ROOT / "build/pc/pc_game.log").read_text()
        events = [line for line in log.splitlines() if "pc_game: START " in line and "cursor" not in line]
        print("\n".join(events)[-8000:], flush=True)
        assert result.returncode == 0, result.stdout[-800:]
        return log

    with tempfile.TemporaryDirectory(dir=ROOT / "build/pc") as temp:
        route = Path(temp) / "ruin.press"
        lines = (ROOT / "config/pc_play_area2.press").read_text().splitlines()
        route.write_text("\n".join(s for s in lines if not s.startswith("pass:")
                                   or int(s.split()[0][5:]) < 3451) + "\n")
        cards = ROOT / "build/pc/cards"
        old = cards / (Path(temp).name + ".mcd")
        active = old.with_name(old.stem + "-2.0.mcd")
        play("--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS", "--frames", "8100",
             "--save-at", "pass:8000", "0", "--save-card", old.name, "--save-stage", "4")
        seed = old.read_bytes()
        mount = ["--card1", str(old), "--no-card2"]

        def visit(keys, start=3452, twice=False):
            count = 2 if twice else 1
            args = []
            for _ in range(count):
                args += presses(start, ["START"])
                args += presses(start+400, ["DOWN"]*5 + ["CROSS"], 100)
                args += presses(start+1300, keys)
                # Reopen promptly. Leave 32 passes for the last edge and return
                # to play, before the nearby enemies can kill the player.
                start += 1300 + (len(keys)-1)*400 + 32
            log = play(*mount, "--press-file", str(route), *args, *presses(start, ["START"]),
                       "--frames", str(start+500))
            assert old.read_bytes() == seed
            choice = compare_visit(log, count)
            assert choice["entry"].startswith("0,1,") and int(choice["active"], 16)
            assert choice["pose"].split(",")[:3] != choice["entry"].split(",")[2:5]
            return log, choice

        log, choice = visit(SAVE + CANCEL, twice=True)
        assert log.count("START packing entrance") == 2 and log.count("START card 1/5/4") == 2
        if quick:
            return
        card = active.read_bytes()
        # The second write is the one Continue must restore.
        choice = worlds(log, "choice")[1]
        entry = tuple(map(int, choice["entry"].split(",")))
        assert unpack_from("<BB", card, 0x2194) == entry[:2]
        assert unpack_from("<hhh2xH", card, 0x21C0) == entry[2:]
        assert unpack_from("<h", card, 0x21CC)[0] == int(choice["life"])
        assert unpack_from("<i", card, 0x2184)[0] == int(choice["zenny"])

        def continue_slot(choice, slot):
            name = f"BASLUS-00603-DASH0{slot}"
            assert savesum_check.check_card(active.read_bytes(), name) == [(name, [])]
            moves = [arg for i in range(slot) for arg in ("--press", f"cd:9+{1250+i*50}", "DOWN")]
            entry = tuple(map(int, choice["entry"].split(",")))
            log = play(*mount, "--press", "cd:9+400", "START", "--press", "cd:9+700", "DOWN",
                       "--press", "cd:9+800", "CROSS", "--press", "cd:9+1100", "CROSS",
                       *moves, "--press", "cd:9+1550", "CROSS", "--press", "cd:9+1750", "CROSS", "--frames", "7000")
            assert "main state 3 step 2" in log
            loaded = worlds(log, "spawn")[0]
            # Boot also visits 3/0 before Continue has read the card. Check
            # the first placement after the loader supplies its stage request.
            placed = worlds(log.split("START world spawn ", 1)[1], "placed")[0]
            assert placed["entry"] == choice["entry"]
            assert placed["pose"] == ",".join(map(str, entry[2:])), placed
            for key in ("entry", "flags", "items", "zenny", "life"):
                assert loaded[key] == choice[key], (key, loaded[key], choice[key])
            print("Checksum and Continue passed", name, flush=True)

        continue_slot(choice, 0)
        print("Door save, second save and Continue passed", flush=True)

        for name, actions, expected in [
                ("Cancel", [], []),
                ("missing", ["DOWN", "CROSS", "CROSS"], ["1/2/1"]),
                ("overwrite No", ["CROSS", "CROSS", "RIGHT", "CROSS"] + ["DOWN"]*5 + ["CROSS"],
                 ["1/5/2", "1/5/0", "1/5/1"])]:
            print("Testing", name, flush=True)
            log, _ = visit(actions + CANCEL)
            for state in expected:
                _, marker, log = log.partition("START card " + state)
                assert marker, (name, state)
            assert active.read_bytes() == card
            print(name, "passed", flush=True)

        # Fifteen distinct one-block foreign files, each with its own directory XOR.
        full = bytearray(card)
        for i in range(1, 16):
            frame = bytearray(128)
            frame[:10] = bytes.fromhex("51 00 00 00 00 20 00 00 FF FF")
            frame[10:18] = f"OTHER-{i:02d}".encode()
            frame[-1] = reduce(xor, frame[:-1])
            full[128*i:128*(i+1)] = frame
        active.write_bytes(full)
        log, _ = visit(["CROSS", "CROSS"] + CANCEL)
        assert "START card 1/3/1" in log and active.read_bytes() == full
        print("Full passed", flush=True)
        buttons = "CROSS TRIANGLE START SELECT LEFT RIGHT UP DOWN CIRCLE SQUARE L1 L2 R1 R2".split()
        seen, pressed = set(), set()
        writes = cancels = 0
        for n in range(20):
            active.write_bytes(seed)
            rng = random.Random(20261222+n)
            start = rng.randrange(3452, 3502)
            # Weight confirm so some walks get past all three menus.
            keys = rng.choices(buttons, weights=[9]+[1]*13, k=12)
            ending = (["TRIANGLE"]*3 + ["CROSS"]*4 + CANCEL) * 3
            sent = []
            reopened = 0

            def decide(state):
                nonlocal reopened
                if state["gmode"] == 6:
                    if state["pass"] >= start+1300+400*len(sent):
                        key = (keys + ending)[len(sent)]
                        sent.append(key)
                        return f"A {key} 6"
                elif sent and state["gmode"] == 3 and not reopened:
                    reopened = state["pass"]
                    return "A START 6"
                if reopened and state["pass"] >= reopened+500:
                    return "Q reopened"
                return "A - 1"

            with tempfile.TemporaryDirectory(dir=temp) as folder:
                pipes = [Path(folder)/p for p in ("states", "actions")]
                for path in pipes:
                    os.mkfifo(path)
                fds = [os.open(path, os.O_RDWR) for path in pipes]
                stop = threading.Event()
                service = jev_run.PipeService(*fds, decide, stop)
                service.start()
                try:
                    log = play(*mount, "--press-file", str(route), *presses(start, ["START"]),
                               *presses(start+400, ["DOWN"]*5 + ["CROSS"], 100),
                               "--frames", str(start+1800+400*(len(keys)+len(ending))),
                               extra=("--jev-log", str(Path(folder)/"pad"), "--jev-from", str(start+1300),
                                      "--jev-step", "16", "--jev-live", *map(str, pipes), "--jev-wait", "20"))
                finally:
                    stop.set()
                    service.join()
                    for fd in fds:
                        os.close(fd)
                    if service.error:
                        raise service.error
            states = re.findall(r"START card (\d+/\d+/\d+)", log)
            print("Random visit", n, start, sent, states, flush=True)
            assert reopened and sent and old.read_bytes() == seed
            pressed.update(sent[:len(keys)])
            seen.update(states)
            choice = compare_visit(log)
            slots = re.findall(r"START packing entrance .* slot=(\d+)", log)
            assert len(slots) == states.count("1/5/4") == log.count("START packing entrance")
            if slots:
                assert active.read_bytes() != seed
                for slot in sorted(set(slots)):
                    continue_slot(choice, int(slot))
                writes += 1
            else:
                assert active.read_bytes() == seed
                cancels += 1
        assert set(buttons) == pressed, pressed
        assert {"1/1/1", "1/5/1", "1/5/2", "1/5/3", "1/5/4", "3/0/1"} <= seen, seen
        assert writes and cancels
        print("20 random visits passed", writes, "saved", cancels, "cancelled", flush=True)


def sound_walk():
    """Disposable MJS checkout only. Both arms go through START's sound bank reload.
    At the pending Save dispatch substitute the real map handler in the control.
    Stop before the seeded attack can execute in ordinary play.
    """
    import os
    import sys
    import tempfile
    feature = ROOT / "src/pc/features/start_menu_save.c"
    original = feature.read_text()
    probe = r'''
#include "../spu/spu.h"
#include <stdlib.h>
static int listening;
static void voices(const char *at) {
    unsigned mask = 0;
    for (int v = 0; v < 24; ++v) {
        int phase = pc_spu_voice_state(v).phase;
        if (phase != PC_SPU_PHASE_OFF && phase != PC_SPU_PHASE_RELEASE)
            mask |= 1u << v;
    }
    fprintf(stderr, "voices %s %x\n", at, mask);
}
void pc_hook_save_modal(void) {
    PL_WORK *held = (PL_WORK *)Player_work;
    if (Game_work[0] == 4 && !Game_work[1]) {
        int mode = atoi(getenv("SAVE_MODE"));
        if (mode) {
            held->f170 = held->f172 = mode;
            held->f174 = 0x40;
            held->attack_phase = 2;
            held->weapon_pos = held->pos;
        } else {
            held->f09 = 3;
            held->f0A = 4;
        }
    }
    if (listening && Game_work[0] == 3) {
        voices("after");
        exit(0);
    }
    if (Game_work[0] == 7 && listening)
        voices("during");
    if (origin == MENU_PENDING && Game_work[0] == 3) {
        voices("before");
        listening = 1;
        if (getenv("SAVE_MAP")) {
            origin = POINT;
            Game_work[0] = 7;
            Game_work[1] = 0;
            return;
        }
    }
'''
    source = original
    for marker, sub in [
            ("void pc_hook_save_modal(void) {", probe),
            ("        Thread_yield_with_value(1);", '        Thread_yield_with_value(1);\n        voices("during");'),
            ('    Thread_yield_with_value(1);\n}', '    Thread_yield_with_value(1);\n    voices("after");\n    exit(0);\n}')]:
        assert source.count(marker) == 1
        source = source.replace(marker, sub)
    try:
        feature.write_text(source)
        subprocess.run(["make", "pc"], check=True, cwd=ROOT)
        with tempfile.TemporaryDirectory(dir=ROOT / "build/pc") as folder:
            route = Path(folder)/"start.press"
            route.write_text((ROOT/"config/pc_play_area2.press").read_text().split("pass:3451 ", 1)[0])
            failed = []
            for mode, sound in [(0, 0x8c), (4, 0x123), (7, 0x12b), (12, 0x134), (13, 0x136)]:
                results = []
                for screen in ("map", "card"):
                    env = dict(os.environ, SAVE_MODE=str(mode))
                    env.pop("SAVE_MAP", None)
                    if screen == "map":
                        env["SAVE_MAP"] = "1"
                    end = ["TRIANGLE"] if screen == "map" else CANCEL
                    subprocess.run([sys.executable, "tools/pc/game_run.py", "--trace-state",
                                    "--press-file", route, *presses(3452, ["START"]),
                                    *presses(3852, ["DOWN"]*5 + ["CROSS"], 100),
                                    *presses(4752, end), "--frames", "6000", "--", "--save-anywhere", "--no-audio"],
                                   cwd=ROOT, env=env, check=True)
                    log = (ROOT/"build/pc/pc_game.log").read_text()
                    def samples(event):
                        return [tuple(v for v in (16, 22, 23) if int(mask, 16) & (1 << v))
                                for mask in re.findall(rf"voices {event} ([0-9a-f]+)", log)]
                    before, during, after = map(samples, ("before", "during", "after"))
                    print(hex(sound), screen, before, set(during), len(during), after, flush=True)
                    assert len(before) == len(after) == 1 and len(during) > 100
                    results.append((before, set(during), after))
                before, during, after = results[0]
                if results[0] != results[1] or during != {()} or not before[0] or before != after:
                    failed.append(hex(sound))
            assert not failed, failed
    finally:
        feature.write_text(original)


def attack_walk():
    """The Downtown attack in the recorded play. Disposable MJS checkout only.

    START refuses Save at the first pass the player can open it. After the
    win Save writes a card that Continue loads. Then the same with the
    refusal taken out, which must offer Save during the attack. That build
    also prints every change of the attack's flags over the whole mission.
    """
    import os
    import sys
    from types import SimpleNamespace
    sys.path.insert(0, str(ROOT / "tools/pc"))
    import release_check as rc
    import savesum_check

    cards, work = ROOT / "build/pc/cards", ROOT / "build/pc/attack"
    work.mkdir(parents=True)
    cards.mkdir(parents=True, exist_ok=True)
    doc, _ = rc.load(charged=True)
    entries = {e["id"]: e for e in doc["milestones"]}
    a = SimpleNamespace(program=ROOT / "build/pc/pc_game", cue=None, chd=None, cd_timing="cpu", timeout=1800)
    paths = {"card-attack": cards / "card-attack.mcd"}
    with rc.gr.smoke.terminate_guard() as guard:
        result = rc.run_one(entries["card-attack"], a, work, paths, guard)
    assert result["pass"], result
    source = paths["card-attack"]
    print("card-attack", result["seconds"], flush=True)

    def play(name, frames, cut, *args, scratch=True, route=True):
        """The recorded mission up to pass CUT, then ARGS."""
        entry = {k: v for k, v in entries["card-attack-unforged-win"].items() if k not in ("card", "checks")}
        cmd = rc.command(dict(entry, id=name, frames=frames), a, work, paths)
        script = Path(cmd[cmd.index("--press-file") + 1])
        lines = script.read_text().splitlines()
        script.write_text("\n".join(x for x in lines if route and (
            not x.startswith("pass:") or int(re.match(r"pass:(\d+)", x)[1]) < cut)) + "\n")
        if not route:
            cmd[cmd.index("--press-file"):cmd.index("--press-file") + 2] = []
        if not scratch:
            cmd.remove("--card1-scratch")
        result = subprocess.run([*cmd, *args, "--save-anywhere"], cwd=ROOT, timeout=900, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT,
                                env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", MML_PC_MISSING="abort"))
        log = result.stdout.decode(errors="replace")
        print("==", name, "exit", result.returncode)
        print("\n".join(x for x in log.splitlines() if re.search(r"pc_game: START (save|cursor|choice|packing|card|dropped)|ATTACK ", x)), flush=True)
        assert not result.returncode and f"pc_game: frames {frames} reached" in log, log[-1500:]
        return log

    def menu(start):
        """START, then down to Save, CROSS on it and DOWN."""
        return [*presses(start, ["START"]), *presses(start + 400, ["DOWN"] * 5 + ["CROSS", "DOWN"], 100)]

    def refused(name, start):
        log = play(name, start + 1300, start, *menu(start))
        assert "START save stage=5 area=1 Boss battle in progress" in log
        assert "START cursor=5 choices=8 edge=4000" in log and "START cursor=5 choices=8 edge=0040" in log
        assert "START choice=" not in log and "main state 6 step 0" not in log

    # 9196 is the first pass of the recorded play at which START opens.
    refused("attack-first", 9196)
    refused("attack-later", 9400)

    # The first pass after the win at which START opens. This writes the card.
    given = source.read_bytes()
    active = Path(rc.gr.card20_name(source))
    assert not active.exists()
    start = 34484
    log = play("attack-won", start + 5000, start, *presses(start, ["START"]),
               *presses(start + 400, ["DOWN"] * 5 + ["CROSS"], 100), *presses(start + 1300, SAVE + CANCEL),
               "--press", f"pass:{start + 4500}", "START", scratch=False)
    assert "START save stage=5 area=1 available" in log and "START packing entrance for stage=5 area=1" in log
    choice = worlds(log, "choice")[0]
    assert source.read_bytes() == given
    card = active.read_bytes()
    slot = int(re.search(r"START packing entrance .* slot=(\d+)", log)[1])
    name = f"BASLUS-00603-DASH0{slot}"
    assert savesum_check.check_card(card, name) == [(name, [])]
    log = play("attack-continue", 8000, 0, "--press", "cd:9+400", "START", "--press", "cd:9+700", "DOWN",
               "--press", "cd:9+800", "CROSS", "--press", "cd:9+1100", "CROSS",
               *[x for i in range(slot) for x in ("--press", f"cd:9+{1250 + i * 50}", "DOWN")],
               "--press", "cd:9+1550", "CROSS", "--press", "cd:9+1750", "CROSS", "--press", "pass:7000", "START",
               scratch=False, route=False)
    loaded = worlds(log, "spawn")[0]
    for key in ("entry", "flags", "zenny"):
        assert loaded[key] == choice[key], (key, loaded[key], choice[key])
    assert loaded["entry"].startswith("5,1,") and "START save stage=5 area=1 available" in log
    print("Refused in the attack, saved and loaded after the win", flush=True)
    active.unlink()

    # Take the refusal out and watch the flags. Where they say the attack is
    # under way, this build offers the save nobody could finish the game from.
    feature = ROOT / "src/pc/features/start_menu_save.c"
    original = feature.read_text()
    observer = """void pc_hook_save_modal(void) {
    {
        static int seen = -1;
        static unsigned count;
        PL_WORK *who = (PL_WORK *)Player_work;
        ++count;
        if (Game_work[0] == 3 && Game_work[1] == 2) {
            int open = !D_800C4C48 && !Fade_timer[0] && !(D_80098A58 & 0x0F000000) && who->life >= 0 && !who->fBD && who->kind == 1;
            const char *why = reason();
            int nine = Sce_flag_test(9) ? 1 : 0, won = Sce_flag_test(0x59) ? 1 : 0, boss = Sce_flag_test(0x660) ? 1 : 0;
            int now = nine + won * 2 + boss * 4 + open * 8 + (why ? 0 : 16) + (u8)Game_work[0x51] * 256 + (u8)Game_work[0x50] * 65536;
            if (now != seen)
                fprintf(stderr, "\\nATTACK %u %d.%d nine=%d won=%d boss=%d open=%d %s\\n", count, (u8)Game_work[0x50], (u8)Game_work[0x51],
                        nine, won, boss, open, why ? why : "available");
            seen = now;
        }
    }
"""
    source_text = original
    for old, new in ((ATTACK, ""), ("void pc_hook_save_modal(void) {\n", observer)):
        assert source_text.count(old) == 1
        source_text = source_text.replace(old, new)
    try:
        feature.write_text(source_text)
        subprocess.run(["ninja", "-f", "build/pc/build.ninja", "-j4", "build/pc/pc_game"], cwd=ROOT, check=True)
        log = play("attack-unguarded", 9196 + 1300, 9196, *menu(9196)[:-3])
        assert "START save stage=5 area=1 available" in log and "START choice=5" in log
        play("attack-flags", 38202, 38202)
    finally:
        feature.write_text(original)
    print("Without the refusal the attack offers Save", flush=True)


if __name__ == "__main__":
    import sys
    if "--attack" in sys.argv:
        sys.exit(attack_walk())
    if "--sound" in sys.argv:
        sys.exit(sound_walk())
    ruin_walk("--quick" in sys.argv)
    if "--quick" not in sys.argv:
        for destination in (4, 14):
            disc_walk(destination)
        arena_walk()
