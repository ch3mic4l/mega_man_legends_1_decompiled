"""Skip cutscene (src/pc/features/skip/; docs/pc-port/video.md, "Skip cutscene").

Most tests drive the state machine on a made-up game (tests/pc_skip.c) and need only gcc. The last skips the opening scene of the real
game, headless and in a dummy window, and compares the option off and on (tools/pc/skip_compare.py); it needs `make pc` and the disc.
"""
import concurrent.futures
import functools
from pathlib import Path
import re
import subprocess
import sys
import tempfile

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from pc import scene_census, skip_compare  # noqa: E402

DISC = ROOT / "disks/us/MEGAMAN_LEGENDS.chd"
SPLIT_DATA = ROOT / "asm/us/main/data/data.data.s"
BUILD = ROOT / "build/us"
EXPECTED = """\
prompt: shown 0.00 start=0 up=1 earlier=4
half: shown 0.50 cross=0
others: held=8010 new=8010
released: shown 0.00
idle: hidden 0.00 up=0
tapping: hidden 0.00
held before: shown 0.00
held again: skipping 1.00
short start: shown 0.00 start=0
no scene: hidden 0.00 start=1
title: hidden 0.00 start=1
demo: hidden 0.00 start=1
question: hidden 0.00
fast: skipping 1.00 unseen=1 buttons=5000
asked: hidden 0.00 unseen=0 buttons=0000 pressed=0000
answer: pressed=4000
resumed: skipping 1.00 unseen=1
last text: skipping 1.00
ended: hidden 0.00 unseen=0 buttons=0000 calls=4
scene has them: skipping 1.00 unseen=1
round: hidden 0.00 unseen=0 buttons=0000
played: new=8080
start: hidden 0.00 new=0000
after it: skipping 1.00 unseen=1
at its end: hidden 0.00 unseen=0
kind 1 flags 20: skipping 1.00 unseen=1
kind 1 flags 40: skipping 1.00 unseen=1
kind 1 flags 80: skipping 1.00 unseen=1
kind 3 flags 00: skipping 1.00 unseen=1
died: hidden 0.00 unseen=0 then: hidden 0.00 unseen=0 calls=2
prompt in a round: hidden 0.00 start=1
stalling: skipping 1.00
stalled: hidden 0.00 unseen=0 buttons=0000
own: skipping 1.00 unseen=0 answers=3
taken: skipping 1.00 answers=0 allowed=0
own ended: hidden 0.00 unseen=0
own refused: skipping 1.00 unseen=1 allowed=0
seen: unseen=1 allowed=0
first viewing: unseen=1 allowed=1
own, byte set: unseen=0 allowed=1
never own: unseen=1
off 0: hidden 0.00 up=0 unseen=0 buttons=0000 allowed=0 pressed=0000 start: hidden 0.00 1 on: hidden 0.00 skipping 1.00
off 1: hidden 0.00 up=0 unseen=0 buttons=0000 allowed=0 pressed=0000 start: hidden 0.00 1 on: hidden 0.00 skipping 1.00
off 2: hidden 0.00 up=0 unseen=0 buttons=0000 allowed=0 pressed=0000 start: hidden 0.00 1 on: hidden 0.00 skipping 1.00
off 3: hidden 0.00 up=0 unseen=0 buttons=0000 allowed=0 pressed=0000 start: hidden 0.00 1 on: hidden 0.00 skipping 1.00
"""


def build(out, change=None, real=False):
    """The made-up game; `change` = (old, new) in skip.c first; `real`: with the game's own scene lists."""
    skip = ROOT / "src/pc/features/skip/skip.c"
    if change:
        text = skip.read_text()
        assert text.count(change[0]) == 1, change[0]
        skip = out.with_suffix(".c")
        skip.write_text(text.replace(*change))
    p = subprocess.run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-fno-strict-aliasing", "-no-pie",
                        *(["-Wno-error"] if change else []), "-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/features/skip", "tests/pc_skip.c", str(skip),
                        "src/pc/features/skip/skip_waits.c", *(["-DREAL_SCENES", "src/pc/features/skip/skip_scenes.c"] if real else []), "-o", str(out)], cwd=ROOT, capture_output=True, text=True, timeout=300)
    assert p.returncode == 0, p.stdout + p.stderr
    return out


@pytest.fixture(scope="module")
def game(tmp_path_factory):
    return build(tmp_path_factory.mktemp("skip") / "skip")


@pytest.mark.parametrize("change, shops", [(None, ["04/09", "10/1D"]), (("&& !in_shop()", ""), [])], ids=["the rule", "m7-skipcore20a"])
def test_opening_shops_and_title_have_no_prompt(tmp_path, change, shops):
    """Start and OK in every scene of every stage, with the list the game has."""
    p = run(build(tmp_path / "skip", change, real=True), "scenes")
    never = {f"{stage:02X}/{mode}" for stage in range(0x1F) for mode in ("0A", "47", "FF")}      # demo, title, no scene
    assert p.returncode == 0, p.stderr
    assert sorted(p.stdout.split()) == sorted(never | set(shops) | {"00/01"})


def run(program, *args):
    return subprocess.run([str(program), *map(str, args)], capture_output=True, text=True, timeout=600)


def test_only_proven_repeats_use_start(tmp_path):
    """Hold through the real policy with both values of each game permission bit."""
    p = run(build(tmp_path / "skip", real=True), "policy")
    assert p.returncode == 0, p.stderr
    expected = []
    for seen in (0, 1):
        for allowed in (0, 1):
            for stage in range(31):
                for mode in range(256):
                    pair = f"{stage:02X}/{mode:02X}"
                    prefix = f"{seen}{allowed} {pair}"
                    if mode in (0x0A, 0x47, 0xFF) or pair in ("00/01", "04/09", "10/1D"):
                        expected.append(f"{prefix} 0 4000")
                    elif seen and pair in ("07/24", "18/30"):
                        expected.append(f"{prefix} 0 0008")
                    elif pair == "05/0C":
                        expected.append(f"{prefix} 1 0000")
                    else:
                        expected.append(f"{prefix} 1 5000")
    assert p.stdout.splitlines() == expected


def test_the_states(game):
    p = run(game)
    assert p.returncode == 0, p.stderr
    assert p.stdout == EXPECTED
    assert "stage 01 scene 05 GAVE UP" in p.stderr and "stage 10 scene 22 skipped by its own skip" in p.stderr


# what OK's input presses of the pad: Cross while OK follows it; nothing; a key that is OK, Cross and Triangle; one that is OK and Circle
@pytest.mark.parametrize("bits", ["4000", "0", "5000", "2000"])
def test_every_pass_is_the_games_own_less_ok_and_start(game, bits):
    p = run(game, "twin", 60, 4000, bits, 0)
    assert p.returncode == 0, p.stdout


def test_every_pass_with_a_scripted_pad(game):
    p = run(game, "twin", 60, 4000, "4000", 1)
    assert p.returncode == 0, p.stdout


@pytest.mark.parametrize("old, new", [
    ("    s.hidden |= raw & PC_PAD_START;", "    s.hidden |= raw;"),                                              # everything under the prompt
    ("        s.hidden_ok |= ok_bits;\n        s.idle", "        s.idle"),                                          # OK held already as it opens
    ("s.hidden_ok &= still & ok_bits;", "s.hidden_ok &= still & (s.phase == PROMPT ? 0xFFFF : 0);"),              # OK held as it ends
    ("s.hidden_ok &= still & ok_bits;", "s.hidden_ok &= still;"),                                                  # another input's Cross
    ("s.hidden &= still;", "if (s.phase == PROMPT) s.hidden &= still; else s.hidden = 0;"),                        # Start held as it ends
    ("if (!s.on && (s.hidden | s.hidden_ok | s.gave) == 0) return;", "if (!s.on) return;"),                          # held as it is switched off
], ids=["m7-skipcore20a", "at the opening", "at the end", "shared button", "start", "switched off"])
def test_the_twin_finds_a_leak(tmp_path, old, new):
    p = run(build(tmp_path / "skip", (old, new)), "twin", 60, 4000, "4000", 0)
    assert p.returncode == 1 and "without the option" in p.stdout, p.stdout


@pytest.mark.parametrize("old, new", [
    ("pl->kind == 1 && ", ""), ("(0x80 | 0x40 | 0x20)", "(0x80 | 0x40)"), ("(0x80 | 0x40 | 0x20)", "(0x40 | 0x20)"),
    ("!asking && ((const PL_WORK *)Player_work)->kind != 2", "!asking"), ("s.phase == ANSWER ? raw & PC_PAD_START : raw", "s.phase == ANSWER ? 0 : raw"),
], ids=["pose", "scripted input", "held still", "died", "start"])
def test_the_states_need_each_condition(tmp_path, old, new):
    p = run(build(tmp_path / "skip", (old, new)))
    assert p.returncode == 0 and p.stdout != EXPECTED


def waits():
    """The rows of skip_waits.c: opcode, whether it needs a new press, handler."""
    text = (ROOT / "src/pc/features/skip/skip_waits.c").read_text()
    rows = [(int(op, 16), press == "1", name) for op, press, name in re.findall(r'\{0x(\w\w), ([01]), "(\w+)"\}', text)]
    assert len(rows) == text.count('"Moji_cmd_') and len({op for op, _, _ in rows}) == len(rows)
    return rows


def test_a_skip_stops_at_every_wait_and_goes_on(game):
    """Fast into the wait: the picture, the pace and the sound are back, OK held on answers nothing, a new press does, the scene is run on."""
    stops = ("{:02X}: hidden 0.00 unseen=0 held=0000 pressed=0000 answer=4000 then: skipping 1.00 unseen=1 end: hidden 0.00 unseen=0")
    passes = ("{:02X}: skipping 1.00 unseen=1 held=5000 pressed=0000 answer=0000 then: skipping 1.00 unseen=1 end: hidden 0.00 unseen=0")
    assert run(game, "waits").stdout.splitlines() == [(stops if press else passes).format(op) for op, press, _ in waits()]


# Every function of the game that reads the pad, or a window's copy of it, and why a skip need not stop for it. The text commands are in
# skip_waits.c; docs/design-2.0/cutscene-skip.md, "Where running fast stops", has more on each kind.
MENU = "a main state of 4 or more: the skip ends there"
CURSOR = "moves the cursor of a list whose window stands at a command of skip_waits.c"
TITLE = "the title and its demo: modes 0x47 and 0x0A or no scene, left out"
DEBUG = "a debug tool, or controller 2, which a PC game has not"
NO_SCENE = "asked only while no scene runs"
FREE = "optional: nothing waits for it"
READERS = {
    "Moji_run_windows": "copies the pad into the windows; Triangle held speeds the text up",
    "Moji_draw_96_choice_cursor": CURSOR, "Moji_draw_AD_choice_toggle_cursor": CURSOR, "Moji_draw_B7_scroll_choice_cursor": CURSOR,
    "Moji_draw_D7_choice_cursor": CURSOR, "Moji_draw_DD_list_cursor": CURSOR,
    "Player_step_input": "pc_skip_player_plays", "Effect_radial_check_gate": "pc_skip_player_plays", "Shl_test_player_effect_end": "pc_skip_player_plays",
    "Stg_step_score_round": "pc_skip_player_plays; it masks the pad of a round and counts its time",
    "Scene_check_skip_request": FREE, "Camera_step_behind_player": FREE,
    "St04_step_held_player_message_music": "any button held ends it, and it ends with the voice",
    "St15_step_timed_epilogue_transitions": "ends after 1,500 passes without a button",
    "Game_play_state": NO_SCENE, "Game_check_soft_reset": FREE,
    "Map_view_update": MENU, "Map_view_state": MENU, "Game_over_state": MENU, "Game_over_alt_state": MENU, "Card_screen_step": MENU,
    "Card_format_step": MENU, "Start_select_main_step": MENU, "Start_choice_list_step": MENU, "Start_step_choice_menu": MENU,
    "Start_choice_refill_life": MENU, "Start_choice_toggle_setting": MENU, "Start_down_menu_step": MENU, "Start_pad_layout_step": MENU,
    "Start_cancel_check": MENU, "Start_choice_cycle": MENU, "Support_roll_change_weapon_cursor": MENU, "Support_roll_enhance_weapon_cursor": MENU,
    "Support_roll_enhance_choice": MENU,
    "Title_run_task": TITLE, "Title_menu_step": TITLE, "Title_continue_step": TITLE, "Title_message_step": TITLE, "Title_step_intro_load": TITLE,
    "Title_wait_intro_confirm": TITLE,
    "Camera_scene_step": DEBUG, "Debug_toggle_trap_flag": DEBUG, "Debug_draw_crash_screen": DEBUG, "Debug_move_memory_cursor": DEBUG,
    "Debug_draw_text": DEBUG, "Island_map_step": DEBUG, "Debug_menu_step": DEBUG, "St0d_animation_preview_step": DEBUG,
    "Pads_update": "reads the hardware", "Game_system_init": "reads the hardware",
}
READS = re.compile(r"\bPad_state_port[12]\w*|\bCard_screen_pad_\w+|\bDebug_menu_pad_(?:edges|held)|pad\.h\.hB[8A]|\bD_800B52CC\b"
                   r"|D_80098A58(?:\[0\])? & 0x[2-6]0000000")    # the last: the answer a choice left


def test_every_pad_reader_of_the_game_is_known():
    found = {name for path in [*(ROOT / "src/main").glob("*.c"), *(ROOT / "src/ovl").rglob("*.c"), *(ROOT / "src/logo").rglob("*.c")]
             for name, _, body in scene_census.functions(scene_census.clean(path.read_text())) if READS.search(body)}
    assert found == set(READERS) | {name for _, _, name in waits()}


def need(path):
    """An input of a census. Without it the census has looked at nothing, so it fails; a skip would leave the run green. config/gate_pytest.tsv
    keeps this file in the jobs that run `make` first."""
    assert path.is_file(), f"{path} is missing: run `make` first"
    return path


def test_every_opcode_of_those_commands_is_in_the_table():
    data = need(SPLIT_DATA)
    base = int(re.search(r"^Moji_command_handlers = (0x\w+)", (ROOT / "config/symbols.us.main.txt").read_text(), re.M)[1], 16)
    table = {(int(at, 16) - base) // 4: name for at, name in re.findall(r"/\* \w+ (\w{8}) \w+ \*/ \.word (\w+)", data.read_text())
             if 0x84 <= (int(at, 16) - base) // 4 <= 0xED}
    names = {name for _, _, name in waits()}
    assert {op: name for op, name in table.items() if name in names} == {op: name for op, _, name in waits()}


# ---- the same list from the original object code: every load from the pad's records, from the player's copy of them or from a window's copy ----
# Found by the search, and no reader: it pairs the upper half of one address with the lower half of another (a jump table at 0x80010Dxx and a
# variable at 0x800Cxxxx, say). The splitter's own reading of each (expected/split/; the C for the St17_ one) names no address
# of a pad or of a copy of one.
OBJECT_ONLY = {
    "Backdrop_draw_layers", "Map_view_draw_cells", "Scene_door_phase1", "St17_init_actor_at_entry_position", "Stg_entry_setup",
    "Stg_step_looping_scene_actor", "Weapon_step_normal_attack", "Weapon_step_sustained_special", "func_800723AC", "func_80074398", "note2pitch",
}
# In the list by the search of the C code, and rightly not found by this one.
C_ONLY = {
    "Pads_update": "hands the records to the pad library", "Game_system_init": "hands the records to the pad library",
    "Title_continue_step": "only clears the pad",
    **dict.fromkeys(("Card_format_step", "Start_choice_list_step", "Start_step_choice_menu", "Start_choice_refill_life",
                     "Start_choice_toggle_setting"), "reads the answer a choice left (D_80098A58)"),
}


def symbols():
    out = {}
    for path in sorted((ROOT / "config").glob("symbols.us.*.txt")):
        for name, at in re.findall(r"^(\w+)\s*=\s*0x(\w+)", path.read_text(), re.M):
            out.setdefault(name, int(at, 16))
    return out


def pad_ranges(names):
    """(first, end, what). A record ends at its last field (padstate.h, +0x46); other variables lie between the two and after them."""
    pad, window, player = names["Pad_state_port1"], names["Moji_work"], names["Player_work"]
    assert names["Pad_state_port2"] == pad + 0x168
    out = [(pad, pad + 0x46, "pad"), (pad + 0x168, pad + 0x168 + 0x46, "pad"), (player + 0x11C, player + 0x124, "player's copy")]
    out += [(window + i * 0xC4 + 0xB8, window + i * 0xC4 + 0xBC, "window's copy") for i in range(5)]
    copies = ("Card_screen_pad_state", "Card_screen_pad_edge", "Debug_menu_pad_edges", "Debug_menu_pad_held")
    return out + [(names[n], names[n] + 2, n) for n in copies]


def object_readers(elf, gp, ranges, window):
    """{function: {what it reads}} of one program, and how many functions it has. Values are followed without regard to the order of the
    instructions, so a function may be listed that reads no pad. Not seen: an address that comes in as an argument or from memory, or that is
    made in more than two steps; the search of the C code above has those by their names."""
    listing = subprocess.run(["mipsel-linux-gnu-readelf", "-sW", str(elf)], capture_output=True, text=True, check=True).stdout
    starts = {int(at, 16): name for at, name in re.findall(r"^\s*\d+: (\w{8})\s+\S+ FUNC\s+\S+\s+\S+\s+\S+ (\S+)$", listing, re.M)}
    text = subprocess.run(["mipsel-linux-gnu-objdump", "-d", "-M", "no-aliases", "--no-show-raw-insn", str(elf)], capture_output=True, text=True,
                          check=True).stdout
    bodies, name = {}, f"{elf.name}: before its first function"
    for at, op, args in re.findall(r"^\s*(\w{8}):\s+(\w+)[ \t]*(\S*)", text, re.M):
        name = starts.get(int(at, 16), name)
        bodies.setdefault(name, []).append((op, args))
    found = {}
    for name, body in bodies.items():
        values = {"gp": {gp}}
        hits, slot_loads = set(), False
        for _ in range(3):
            for op, args in body:
                if m := re.fullmatch(r"(\w+),0x(\w+)", args) if op == "lui" else None:
                    values.setdefault(m[1], set()).add(int(m[2], 16) << 16)
                elif m := re.fullmatch(r"(\w+),(\w+),(-?\w+)", args) if op in ("addiu", "ori") else None:
                    bases = [v for v in values.get(m[2], ()) if v & 0xFFFF == 0 or v == gp]
                    values.setdefault(m[1], set()).update([(v + int(m[3], 0)) & 0xFFFFFFFF for v in bases])
                elif m := re.fullmatch(r"(\w+),(\w+),(\w+)", args) if op in ("addu", "or") else None:
                    for source in m[2], m[3]:
                        values.setdefault(m[1], set()).update(values.get(source, set()) - {gp})
                elif (m := re.fullmatch(r"\w+,(-?\d+)\((\w+)\)", args)) and op[0] == "l":
                    slot_loads |= m[1] in ("184", "186")
                    hits |= {f"{what} {v + int(m[1]):08X}" for v in values.get(m[2], ()) for lo, hi, what in ranges if lo <= v + int(m[1]) < hi}
        if slot_loads and (name.startswith("Moji_") or any(window <= v < window + 5 * 0xC4 for held in values.values() for v in held)):
            hits.add("a window's +B8")
        if hits:
            found[name] = hits
    return found, len(starts)


def test_the_object_code_has_no_other_pad_reader():
    elfs = [need(BUILD / "main.elf"), *sorted((BUILD / "ovl").glob("*.elf"))]
    overlays = {p.name for p in (ROOT / "src/ovl").iterdir() if p.is_dir()}
    assert overlays
    for name in sorted(overlays):
        need(BUILD / f"ovl/{name}.elf")
    names = symbols()
    gp = int(re.search(r"gp_value: (0x\w+)", (ROOT / "config/splat.us.main.yaml").read_text())[1], 16)
    work = functools.partial(object_readers, gp=gp, ranges=pad_ranges(names), window=names["Moji_work"])
    with concurrent.futures.ProcessPoolExecutor(max_workers=4) as pool:
        results = list(pool.map(work, elfs))
    found = {}
    for elf, (readers, functions) in zip(elfs, results):
        assert functions > 0, f"{elf.name}: no function found"
        for name, what in readers.items():
            found.setdefault(name, set()).update(what)
    known = set(READERS) | {name for _, _, name in waits()}
    print(f"{len(elfs)} programs, {sum(n for _, n in results)} functions, {len(found)} readers, {len(known)} known")
    new = [f"{name}: {', '.join(sorted(what))}" for name, what in sorted(found.items()) if name not in known | OBJECT_ONLY]
    assert not new, "\n".join(new)
    assert OBJECT_ONLY <= set(found)
    assert known - set(found) == set(C_ONLY)


@pytest.mark.parametrize("census, missing", [
    (test_every_opcode_of_those_commands_is_in_the_table, "asm/us/main/data/data.data.s"),
    (test_the_object_code_has_no_other_pad_reader, "build/us/main.elf"),
    (test_the_object_code_has_no_other_pad_reader, "build/us/ovl/st05.elf"),
], ids=["split data", "main program", "an overlay"])
def test_a_census_without_its_input_fails(tmp_path, monkeypatch, census, missing):
    build_dir = tmp_path / "build/us"
    (build_dir / "ovl").mkdir(parents=True)
    for name in ["main.elf", *(f"ovl/{p.name}.elf" for p in (ROOT / "src/ovl").iterdir() if p.is_dir())]:
        if f"build/us/{name}" != missing:
            (build_dir / name).touch()
    monkeypatch.setitem(globals(), "SPLIT_DATA", tmp_path / "asm/us/main/data/data.data.s")
    monkeypatch.setitem(globals(), "BUILD", build_dir)
    # a skip is caught too: let through, it would only mark this test as skipped
    with pytest.raises((AssertionError, pytest.skip.Exception)) as why:
        census()
    assert why.type is AssertionError
    assert f"{tmp_path / missing} is missing: run `make` first" in str(why.value)


def end(**changes):
    fields = dict({k: "1" for k in skip_compare.EQUAL}, flagbits="00" * 256, rand_calls="1")
    return {"END": {**fields, **changes}, "INFO": {"skipped": "9"}, "log": ["stage 00 scene 01 run fast"]}


def test_a_difference_is_a_finding():
    judge = skip_compare.judge
    assert judge(end(), end(rand_calls="2")) == ("PASS", "equal")
    assert judge(end(), end(zenny="2"))[0] == "FINDING"
    assert judge(end(), end(flagbits="00" * 2 + "40" + "00" * 253)) == ("FINDING", "flags 011")
    assert judge(end(), {**end(), "log": []})[0] == "UNKNOWN"
    assert judge(end(), "exit 5: ")[0] == "UNKNOWN"


def test_a_whole_route_may_differ_from_its_own_prompt_on():
    route = skip_compare.route_verdict
    assert route([b"a", b"b"], [b"a", b"b"], "prompts=0 first=0 states=3,")[0] == "PASS"
    assert route([b"a", b"b", b"c"], [b"a", b"b", b"x"], "prompts=1 first=3 states=3,")[0] == "PROMPT"
    assert route([b"a", b"b", b"c"], [b"a", b"x", b"x"], "prompts=1 first=3 states=3,")[0] == "FINDING"
    assert route([b"a", b"b"], [b"a", b"x"], "prompts=0 first=0 states=3,")[0] == "FINDING"
    # a run that lost its end: no prompt explains that
    assert route([b"a", b"b", b"c"], [b"a", b"b"], "prompts=1 first=3 states=3,")[0] == "FINDING"
    assert route([b"a", b"b"], [b"a", b"b", b"x"], "prompts=1 first=3 states=3,")[0] == "FINDING"


# --- two runs at once in one tree ---

FAKE_GAME = """#!%s
import sys, time
from pathlib import Path
script = Path(sys.argv[sys.argv.index("--press-file") + 1])
(script.parent / "here").touch()
end = time.monotonic() + 60
while len(list(Path("build/pc/release-check").glob("*/here"))) < %d:      # both runs are at work at the same time
    if time.monotonic() > end:
        sys.exit("the other run never came")
    time.sleep(0.01)
Path("build/pc/cards", sys.argv[sys.argv.index("--save-card") + 1]).write_text(script.parent.name)
print("pc_game: press 1 pass:2 START down at pass=2\\npc_game: saved card result 0")
sys.exit(%d)
"""


@pytest.fixture
def small_tree(tmp_path, monkeypatch):
    """A tree with a made-up pc_game: the entry `card` leaves a start card, `route` starts from it. Returns a function that writes the game."""
    release = skip_compare.release
    presses = release.pressscript.parse_script("pass:2 START")
    doc = {"_charged": [], "milestones": [
        {"id": "card", "start": "new_game", "frames": 20, "_presses": presses, "card": {"generate": True, "at": 10, "files": 1}},
        {"id": "route", "start": "card", "frames": 20, "_presses": presses}]}
    for module in (skip_compare, release):
        monkeypatch.setattr(module, "ROOT", tmp_path)
    monkeypatch.setattr(release, "load", lambda **_: (doc, []))
    monkeypatch.setattr(release, "card_error", lambda path, files: None if path.is_file() else "card was not written")
    monkeypatch.setattr(release.gr, "disc_args", lambda *_: [])
    monkeypatch.setenv("MML_RELEASE_REVISION", "a" * 40)

    def game(runs, code=0):
        path = tmp_path / "build/pc/pc_game"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(FAKE_GAME % (sys.executable, runs, code))
        path.chmod(0o700)
    return game


def prepare_at_once(names, n):
    with concurrent.futures.ThreadPoolExecutor(n) as pool:
        return [f.result() for f in [pool.submit(skip_compare.prepare, names, 1, 60) for _ in range(n)]]


@pytest.mark.parametrize("n", [2, 5])
def test_runs_at_once_keep_their_own_folder_and_card(small_tree, n):
    small_tree(n)
    runs = prepare_at_once(["route"], n)
    assert len({work for _, _, work, _ in runs}) == n
    for _, _, work, commands in runs:
        command = commands["route"]
        card = Path(command[command.index("--card1") + 1])
        assert card.read_text() == work.name                        # written by this run's own game
        assert Path(command[command.index("--press-file") + 1]).parent == work


def test_runs_at_once_without_a_start_card_keep_their_own_folder(small_tree):
    assert len({work for _, _, work, _ in prepare_at_once(["card"], 4)}) == 4


def test_a_start_card_whose_run_failed_is_not_used(small_tree):
    small_tree(1, code=1)
    with pytest.raises(RuntimeError, match="a start card is not to be trusted: .*/run-.*/results.json"):
        skip_compare.prepare(["route"], 1, 60)


def test_a_prepared_route_starts_from_the_card_its_parent_left(small_tree, monkeypatch):
    """`second` saves on into a copy, so the card it leaves is the 2.0 one beside the copy (release-card); both runs keep to their own."""
    release = skip_compare.release
    doc, _ = release.load()
    doc["milestones"] += [{**doc["milestones"][1], "id": name, "start": start, "card": {"files": files}}
                          for name, start, files in (("second", "card", 2), ("third", "second", 3))]

    def run_local(doc, options, made):
        assert [e["id"] for e in doc["milestones"]] == ["card", "second"]
        base = skip_compare.ROOT / "build/pc/release-check"
        base.mkdir(parents=True, exist_ok=True)
        made.append(Path(tempfile.mkdtemp(prefix="run-", dir=base)))
        folder = skip_compare.ROOT / "build/pc/cards"
        folder.mkdir(exist_ok=True)
        for name in ("card", "second", "second-2.0"):
            (folder / f"release-{made[0].name}-{name}.mcd").write_text(f"{made[0].name} {name}")
        return 0
    monkeypatch.setattr(release, "run_local", run_local)
    for _, _, work, commands in prepare_at_once(["third"], 3):
        command = commands["third"]
        assert Path(command[command.index("--card1") + 1]).read_text() == f"{work.name} second-2.0"


SLOW_LINK = """set -e
out=$2; shift 2
gcc -o $out.whole "$@"
size=$(stat -c %s $out.whole)
rm -f $out
head -c $((size / 2)) $out.whole > $out
chmod +x $out
sleep 0.2
tail -c +$((size / 2 + 1)) $out.whole >> $out
"""


def test_a_probe_linked_again_can_be_started_all_the_time(tmp_path, monkeypatch):
    """Two callers link one probe again and again, with a linker that takes its time over the file, while others start it."""
    link = skip_compare.probe_link
    monkeypatch.setattr(link.release, "ROOT", tmp_path)
    monkeypatch.setattr(link.release, "build", lambda: None)
    (tmp_path / "build/pc").mkdir(parents=True)
    (tmp_path / "build/pc/build.ninja").write_text("rule link\n  command = sh link.sh -o $out $in\nbuild build/pc/pc_game: link game.c\n")
    (tmp_path / "link.sh").write_text(SLOW_LINK)
    (tmp_path / "probe.c").write_text("int __wrap_number(void) { return 7; }\n")
    (tmp_path / "game.c").write_text("extern int number(void);\nint main(void) { return number(); }\n")
    program = tmp_path / "build/pc/probe"

    def again(_):
        for _ in range(3):
            link.link("probe.c", program, ["number"], ["-O2", "-Wall"])
    again(0)
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        jobs = [pool.submit(again, k) for k in range(2)]
        codes = []
        while not all(j.done() for j in jobs):
            codes.append(subprocess.run([program]).returncode)
        for j in jobs:
            j.result()
    assert len(codes) > 20 and set(codes) == {7}
    assert sorted(p.name for p in (tmp_path / "build/pc").iterdir()) == ["build.ninja", "probe"]


@pytest.mark.parametrize("broken, error, failed", [
    (None, None, None),
    ("no build.ninja", subprocess.CalledProcessError, "-t commands"),
    ("another link rule", ValueError, None),
    ("probe.c does not compile", subprocess.CalledProcessError, "-c probe.c"),
    ("the link fails", subprocess.CalledProcessError, "-Wl,--wrap=number")])
def test_a_probe_that_was_not_linked_is_an_error(tmp_path, monkeypatch, broken, error, failed):
    """Each program link() starts fails alone: the caller is told which one (`failed`: a failed gcc must not first show as a link without
    its probe.o), the probe of before stays, and nothing half done is left."""
    link = skip_compare.probe_link
    monkeypatch.setattr(link.release, "ROOT", tmp_path)
    monkeypatch.setattr(link.release, "build", lambda: None)
    folder, program = tmp_path / "build/pc", tmp_path / "build/pc/probe"
    folder.mkdir(parents=True)
    out = "-o elsewhere/pc_game" if broken == "another link rule" else "-o $out"
    if broken != "no build.ninja":
        (folder / "build.ninja").write_text(f"rule link\n  command = gcc {out} $in\nbuild build/pc/pc_game: link game.c\n")
    (tmp_path / "probe.c").write_text("int __wrap_number(void) { return 7; }\n" + ("no C\n" if broken == "probe.c does not compile" else ""))
    (tmp_path / "game.c").write_text("extern int number(void);\nint main(void) { return number()" + (" + nowhere()" if broken == "the link fails" else "")
                                     + "; }\n")
    program.write_text("the one of before")
    if error is None:
        link.link("probe.c", program, ["number"], ["-O2"])
        assert subprocess.run([program]).returncode == 7
        return
    with pytest.raises(error) as told:
        link.link("probe.c", program, ["number"], ["-O2"])
    if failed:
        command = told.value.cmd
        assert failed in (command if isinstance(command, str) else " ".join(command))
    assert program.read_text() == "the one of before"
    assert {p.name for p in folder.iterdir()} <= {"build.ninja", "probe"}


# ---- the comparison of what a skip leaves undrawn (skip_compare.py --unseen, --endings): each way it must not call a fault fine ----
def rows(n=6, hidden=3, **changes):
    """A trace: `hidden` black passes with the flag on, then pictures. changes: row number -> {column: value}, as r3={7: 'ff'}."""
    out = [[str(100 + i), "1", "3,2", "2" if i < hidden else "0", str(int(i < hidden)), f"{i:016x}", "a" * 16, f"{i + 1:016x}", str(int(i < hidden)),
            "-" if i < hidden else f"{i + 1:016x}"] for i in range(n)]
    for key, columns in changes.items():
        for k, v in columns.items():
            out[int(key[1:])][k] = v
    return out


def info(**changes):
    return {"INFO": {**dict(flags="1", flag="0", lithidden="0", blacks="9", blackreads="0", direct="0", blackdirect="0", uploads="4", mode="0", began="100", passes="3"), **changes}, "log": ["run fast"],
            "forced": ["over forced at pass 100, flag 1"]}


FAILED = {**info(), "forced": ["fail forced at pass 100, flag 1"]}
ALL = {"memory": skip_compare.RAM, "VRAM": skip_compare.VRAM, "the window": skip_compare.SHOWN}


@pytest.mark.parametrize("other, told", [
    (rows(r4={5: "f" * 16}), "memory differs first in pass 104"), (rows(r2={6: "b" * 16}), "VRAM differs first in pass 102"),
    (rows(r5={7: "0" * 16}), "the window differs first in pass 105"), (rows(5), "6 and 5 passes"), ([], "missing or empty"), (None, "missing or empty"),
    ([*rows(5), ["105", "1"]], "broken row"),
], ids=["memory", "upload", "picture", "cut", "empty", "missing", "broken"])
def test_two_traces_that_differ_are_a_finding(other, told):
    assert skip_compare.same_passes(rows(), rows(), ALL) == ""
    assert told in skip_compare.same_passes(rows(), other, ALL)


@pytest.mark.parametrize("run, trace, told", [
    (info(blackreads="2"), rows(), "2 black pictures asked for the VRAM"), (info(flag="1"), rows(), "still on"),
    (info(mode="1", direct="9", blackdirect="3"), rows(), "take 3 black pictures from the graphics device"),
    (info(mode="1"), rows(), "no picture of the Vulkan run was taken from the graphics device"),
    (info(lithidden="1"), rows(), "1 pictures given out while the flag was on were not black"),
    (info(), rows(r5={4: "1", 8: "1"}), "still on"), (info(), rows(r1={8: "0"}), "pass 101 was not black"),
    (info(), rows(hidden=0), "nothing was hidden"), (info(blacks="0"), rows(), "nothing was hidden"), (info(), None, "nothing was hidden"),
], ids=["readback", "left on", "from the device", "none from the device", "picture counted", "left on in the trace", "picture", "nothing", "no black picture", "no trace"])
def test_a_skip_that_shows_or_reads_or_stays_on_is_a_finding(run, trace, told):
    assert skip_compare.black_while_hidden(info(), rows()) == ""
    assert skip_compare.black_while_hidden(info(mode="1", direct="9"), rows()) == ""
    assert told in skip_compare.black_while_hidden(run, trace)


@pytest.mark.parametrize("how, run, trace, told", [
    ("over", info(), rows(r5={4: "1"}), "the flag was on in pass 105"), ("over", info(), [], "the flag was on"),
    ("over", info(), rows(hidden=1, r1={8: "1"}, r2={8: "1"}, r3={8: "1"}, r4={8: "1"}, r5={8: "1"}), "no picture came back"),
    ("menu", info(), rows(hidden=1), "not forced"), ("over", {**info(), "forced": ["over forced at pass 100, flag 0"]}, rows(hidden=1), "not forced"),
    ("over", "exit 5", None, "exit 5"), ("fail", {**info(mode="1"), "forced": ["fail forced at pass 100, flag 1"]}, rows(hidden=1), "did not stop"),
    ("fail", FAILED, rows(hidden=1), "nothing was hidden after"), ("fail", {**FAILED, "INFO": {**FAILED["INFO"], "flag": "1"}}, rows(), "stayed on"),
    ("fail", FAILED, rows(r5={4: "1"}), "stayed on"), ("fail", FAILED, rows(r3={8: "1"}, r4={8: "1"}, r5={8: "1"}), "no picture came back"),
], ids=["stays on", "no trace", "stays black", "another ending", "not hidden", "no run", "no failure", "shown after the failure", "on at the end", "on in the last pass", "black for good"])
def test_an_ending_that_leaves_the_flag_on_is_a_finding(how, run, trace, told):
    assert skip_compare.ending_verdict("over", info(), rows(hidden=1), rows(hidden=1)) == "" and skip_compare.ending_verdict("fail", FAILED, rows(), rows()) == ""
    assert told in skip_compare.ending_verdict(how, run, trace, trace)


@pytest.mark.parametrize("how, run, hidden", [("over", info(), 1), ("fail", FAILED, 3)])
def test_a_picture_after_an_ending_that_lacks_something_is_a_finding(how, run, hidden):
    for other in (rows(hidden=hidden, r5={7: "f" * 16}), rows(hidden=hidden, r5={6: "f" * 16}), rows(5, hidden=hidden), None):
        assert "against all drawn" in skip_compare.ending_verdict(how, run, rows(hidden=hidden), other)


def test_the_pictures_after_a_skip_may_begin_black_and_no_more():
    """Black passes at the start alone, no more of them than the window waits; any other picture, and black later on, is a finding."""
    seen = rows(20, hidden=0)

    def black(*at):
        return [[*row[:skip_compare.SHOWN], "7cd4", "1", "-"] if i in at else row for i, row in enumerate(seen)]
    assert skip_compare.same_pictures(seen, black()) == (0, "") and skip_compare.same_pictures(seen, black(*range(6))) == (6, "")
    assert skip_compare.same_pictures(seen, black(*range(7))) == (7, "the window stays black for 7 passes")
    assert skip_compare.same_pictures([[*seen[0][:7], "7cd4", "1", "-"], *seen[1:]], black(0, 1, 2)) == (3, "")         # both black at first
    none = [[*seen[0][:7], "0" * 16, "0", "none"], *black(1, 2)[1:]]
    assert skip_compare.same_pictures([none[0], *seen[1:]], none) == (3, "")                                    # no picture in the first pass
    dark = [[*row[:7], "7cd4", "1", "-"] for row in seen]
    assert skip_compare.same_pictures(dark, dark) == (0, "") and "stays black for 9" in skip_compare.same_pictures([*dark[:8], *seen[8:]], [*dark[:9], *seen[9:]])[1]
    assert "pass 103 (3 after" in skip_compare.same_pictures(seen, black(3))[1]
    assert "pass 103" in skip_compare.same_pictures(seen, black(0, 1, 3))[1]
    assert "pass 100" in skip_compare.same_pictures(seen, rows(20, hidden=0, r0={7: "f" * 16}))[1]
    assert "missing or empty" in skip_compare.same_pictures(seen, [])[1] and "20 and 19 passes" in skip_compare.same_pictures(seen, seen[:19])[1]


def test_the_black_time_may_end_between_two_pictures_of_a_pass():
    """Then the pictures behind it are compared one by one: another one, a black one more, one too few, or a pass with too many to tell is a finding."""
    def seen(each="aa,bb,cc", shown="5ee1"):
        return [[*row[:skip_compare.SHOWN], shown, "0", each] if i == 3 else row for i, row in enumerate(rows(20, hidden=0))]

    def skipped(each, dark=(0, 1, 2)):
        return [[*row[:skip_compare.SHOWN], "7cd4", "1", "-"] if i in dark else row for i, row in enumerate(seen(each, "d1ff"))]
    for each in "-,bb,cc", "-,-,cc":
        assert skip_compare.same_pictures(seen(), skipped(each)) == (4, "")
    for each in "-,bb,dd", "-,dd,cc", "-,bb,-", "-,cc", "-,bb,cc,cc", "aa,bb,dd", "aa,-,cc", "dd,bb,cc", "many":
        tail, why = skip_compare.same_pictures(seen(), skipped(each))
        assert tail == 3 and "pass 103" in why, each
    assert "pass 104" in skip_compare.same_pictures(seen(), [*skipped("-,bb,cc")[:4], [*rows(20)[4][:7], "f00d", "0", "-,5"], *rows(20, hidden=0)[5:]])[1]
    later = [[*row[:7], "d1ff", "0", "-,5"] if i == 5 else row for i, row in enumerate(skipped("aa,bb,cc", ()))]
    later[3] = seen()[3]
    assert "pass 105" in skip_compare.same_pictures(seen(), later)[1]           # black again later on: not the black start
    assert "stays black for 7" in skip_compare.same_pictures(rows(20, hidden=0), skipped("-,bb,cc", range(7)))[1]


def test_only_a_picture_that_differs_by_chance_is_none_of_the_skips_doing():
    why = "the window differs first in pass 103 (3 after the start of the scene): 1 and 2"

    def run(calls):
        return {**info(), "END": {} if calls is None else {"rand_calls": calls}}
    assert skip_compare.by_chance(why, "", run("7"), run("8")).startswith(skip_compare.RANDOM)
    for other in (why, "", run("7"), run("7")), (why, "VRAM differs", run("7"), run("8")), (why, "", run(None), run("8")), (why, "", run("7"), run(None)), \
            ("6 and 5 passes", "", run("7"), run("8")), ("the window stays black for 7 passes", "", run("7"), run("8")), \
            ("a trace is missing or empty", "", run("7"), run("8")), ("", "", run("7"), run("8")):
        assert skip_compare.by_chance(*other) == other[0]


def test_a_picture_torn_in_the_other_buffer_needs_an_equal_run_in_the_same_one():
    """The nearest cases that stay a finding: the same buffer, no second run, one that failed, ended in the wrong buffer or state, or differs too."""
    def run(lower, zenny="1", **changes):
        return {**info(lower=lower, skipped="9", **changes), "END": end(zenny=zenny)["END"]}
    torn, last = rows(r5={7: "f" * 16}), "watched against skipped, the pictures"
    base = {"skip": (run("0"), rows()), "drawn": (run("0"), rows()), "watched": (run("1"), torn)}

    def told(**arms):
        (what, why), = [row for row in skip_compare.unseen("m", "06/1a", {"original": {**base, **arms}}) if last in row[0]]
        return what, why
    assert skip_compare.wants_again(base) and not skip_compare.wants_again({**base, "watched": (run("0"), torn)})
    assert not skip_compare.wants_again({**base, "watched": (run("1"), rows())}) and not skip_compare.wants_again({**base, "watched": ("exit 1", None)})
    assert not skip_compare.wants_again({**base, "watched": (info(), torn)})           # a run that does not say its buffer
    what, why = told(again=(run("0"), rows()))
    assert why == "" and "in the other one the window differs first in pass 105" in what
    for arms in {}, {"again": (run("1"), rows())}, {"again": (run("0"), torn)}, {"again": (run("0", zenny="2"), rows())}, {"again": ("exit 5", None)}, {"again": (info(), rows())}, \
            {"again": (run("0"), None)}, {"again": (run("0", mode="1"), rows())}, {"watched": (run("0"), torn)}:
        assert told(**arms)[1] != "", arms


def test_a_run_on_another_renderer_is_a_finding():
    arms = {arm: (info(), rows()) for arm in ("skip", "drawn", "watched")}
    assert "the renderer was mode 0" in skip_compare.unseen("m", "00/01", {"vulkan": arms})[0][1]
    none = {arm: ({**info(), "INFO": {**info()["INFO"], "lens": "9" if arm != "drawn" else "0"}}, rows()) for arm in arms}
    assert skip_compare.unseen("m", "00/01", {"original": none}, True) == [("original: the runs", "drawn: the lens was never drawn")]
    assert skip_compare.unseen("m", "00/01", {"original": {**arms, "watched": ("exit 1: x", None)}}) == [("original: the runs", "watched: exit 1: x")]


def test_a_route_starts_from_the_card_its_parent_left(monkeypatch):
    entries = {"first": {"id": "first", "card": {"generate": True}}, "second": {"id": "second", "start": "first", "card": {"files": 2}},
               "third": {"id": "third", "start": "second", "card": {"files": 3}}, "new": {"id": "new"}}
    cards = {name: Path(f"cards/{name}.mcd") for name in entries}
    monkeypatch.setattr(skip_compare.release, "command", lambda e, options, work, cards: (str(cards.get(e.get("start"))), str(cards[e["id"]])))
    got = {name: skip_compare.route_command(e, entries, None, None, cards) for name, e in entries.items()}
    assert got == {"first": ("None", "cards/first.mcd"), "second": ("cards/first.mcd", "cards/second.mcd"),
                   "third": ("cards/second-2.0.mcd", "cards/third.mcd"), "new": ("None", "cards/new.mcd")}


def test_the_opening_scene(capfd):
    if not (ROOT / "build/pc/pc_game").is_file() or not DISC.is_file():
        pytest.skip("make pc and the disc first")
    code = skip_compare.main(["--scene", "first-fights:00/01", "--windowed"])
    out = capfd.readouterr().out
    assert code == 0, out[-3000:]
    assert out.count("skip_compare: PASS 00/01") == 2
    windowed = out[out.index("windowed)"):]
    info = [dict(re.findall(r'"(\w+)": "([^"]*)"', line)) for line in windowed.splitlines() if "INFO" in line or '"began"' in line]
    watched, skipped = info[-2:]
    assert watched["picture"] == skipped["picture"]         # same picture after the fade
    assert skipped["pictures"] == "0"                       # no hold-to-skip phase
    # afterwards the window paces the game again: 60 vertical blanks a second
    for info in (watched, skipped):
        assert int(info["settlevblanks"]) > 0
        assert float(info["settle"]) > 0.9 * int(info["settlevblanks"]) / 60, info
