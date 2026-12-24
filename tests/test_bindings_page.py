"""The Key bindings page of the Options screen, played in the running game (docs/pc-options-pages.md, "Key bindings").

tests/pc_options_live.c is the player: SDL events of a keyboard, a mouse and a gamepad through the program's own event loop, on the title's
Options and on the START menu's. What the page shows is read from what the Options layer draws (a mark's `drawn`), what the game got from its
own pad record (`seen`, `leak`, `late`), what was saved from the settings file at that moment (`*ini`). The expected keys, names and file
lines are written down here; none is taken from the program. Needs `make pc` and the disc.

PLANTED: fourteen faults, each in a copy of one source file (one of them in two) linked in place of the real one; the checks of the real page must then fail, each
at its own line, each by the check that is there for it."""
import re
import shlex
import subprocess
from pathlib import Path

import pytest

import test_pc_overlay as overlay
from test_options_live import NEW_GAME, PROMPT, TEXT, WRAPS, play
from test_pc_overlay import BUILD, DISC, ROOT, SDL

pytestmark = pytest.mark.skipif(not (BUILD / "pc_game").is_file() or not DISC.is_file(), reason="make pc and the disc first")

LINE = 12       # a line of the game's text, in its pixels (the font page's cell; written down here, not read from the program)
HEAD_GAP = 5    # the least room between the head's count and Keyboard, in the game's pixels (a third of a letter cell)
SCREEN = "src/pc/features/options/options_screen.c"
PAGE = "src/pc/features/options/bindings_page.c"
MODEL = "src/pc/features/options/bindings.c"
PADS = "src/pc/sdl/pad_sdl.c"
INPUT = "src/pc/features/input/input.c"
FAULTS = {      # name: (file, the line as it is, the line with the fault, the words of the check that must fail)
    "held button leaks on closing": (SCREEN, "if (pc_options_menu_page() != page || pc_options_menu_sub() != sub) s.hidden = raw;",
                                     "if (pc_options_menu_page() != page || (0 && pc_options_menu_sub() != sub)) s.hidden = raw;", "held as the page closed"),
    "save left out": (PAGE, "if (pc_bindings_save(err, sizeof(err)) != 0) fprintf", "if (0) fprintf", "not in the settings file"),
    "cursor starts on Yes": (PAGE, "page.yes = 0; /* the cursor starts on No */", "page.yes = 1;", "cursor of the question"),
    "the head's count runs into Keyboard": (PAGE, 'snprintf(text, sizeof(text), "%d/%d", page.line + 1, rows);',
                                            'snprintf(text, sizeof(text), "rows %d-%d/%d", page.top + 1, page.top + shown, rows);', "run into each other"),
    "the head's count has no room of its own": (PAGE, "if (count > label) label = count;", "(void)count;", "stands too near"),
    "Start may lose its only key": (MODEL, "|| bit == PC_PAD_DOWN || bit == PC_PAD_START;", "|| bit == PC_PAD_DOWN;", "Start lost its only key"),
    "buttons reach the game": (SCREEN, "s.hidden |= raw & (pc_options_menu_sub() ? 0xFFFF :", "s.hidden |= raw & (0 ? 0xFFFF :", "reached the game"),
    "OK's own key is no press": (SCREEN, "if (ok && !s.ok_held) pressed |= PC_PAD_CROSS;", "(void)ok;", "OK's own key, let go and pressed again, started no change"),
    "OK's own controller button is no press": (PADS, "return ((keyboard_mask() | gamepads_mask()) & PC_INPUT_OK_BIT) != 0;",
                                               "return (keyboard_mask() & PC_INPUT_OK_BIT) != 0;", "OK's own controller button, let go and pressed again, started no change"),
    "OK's own mouse button is no press": (INPUT, "return pc_pad_sdl_ok_alone() || (focused && ok_bound && !as_cross && source_down(ok_source));",
                                          "return pc_pad_sdl_ok_alone() || (as_cross && !focused && !ok_bound);", None),
    "a held OK is a press in every pass": (SCREEN, "if (ok && !s.ok_held) pressed |= PC_PAD_CROSS;", "if (ok) pressed |= PC_PAD_CROSS;", "OK did not answer No"),
    # a keyboard repeats a key that stays down: two places drop the repeats of one held since it was bound, and this line passes both
    "a held key's repeats are presses": (PADS, "if (pc_input_gate_event(event)) return;",
                                         "if (pc_input_gate_event(event) && !(event->type == SDL_EVENT_KEY_DOWN && event->key.repeat)) return;\n    switched = false;", None),
    "a controller button held since it was bound counts": (INPUT, "return capture.state == PC_CAPTURE_OFF && (dead == NULL || !(*dead >> source & 1));",
                                                           "return capture.state == PC_CAPTURE_OFF;", None),
    # a controller's button that is a button of the game is kept from it twice: by the line above, and by the screen, which hides every
    # button held as a page closes until it is let go. Either alone keeps Up's new button from walking; this fault takes both away (the
    # second only for Up and only once the screen is closed: forgetting every held button also breaks the page, and the check stops earlier)
    "a controller button held since it was bound counts, and the closed screen lets a held Up through": (
        INPUT, "return capture.state == PC_CAPTURE_OFF && (dead == NULL || !(*dead >> source & 1));", "return capture.state == PC_CAPTURE_OFF;", None,
        (SCREEN, "withheld = s.hidden;", "withheld = is_open() ? s.hidden : s.hidden & ~PC_PAD_UP;")),
    "the controller column has another layout's names": (SCREEN, "return layout == GLYPH_YBAX ? 1 : layout == GLYPH_XABY ? 2 : 0;",
                                                         "return layout == GLYPH_YBAX ? 2 : layout == GLYPH_XABY ? 1 : 0;", "the Controller column shows"),
}
# the check that must find each fault, and its words there (a fault two checks are there for is run by both)
FOUND_BY = {
    "OK's own key is no press": [("ok key", "OK's own key, let go and pressed again, started no change"),
                                 ("ok start", "OK's own key, let go and pressed again, started no change")],
    "OK's own mouse button is no press": [("ok mouse", "OK's own mouse button, let go and pressed again, started no change")],
    "OK's own controller button is no press": [("ok pad", "OK's own controller button, let go and pressed again, started no change")],
    # a press of the script lasts several passes: the first answers the question, the next starts a change the player did not ask for
    "a held OK is a press in every pass": [("ok key", "OK did not answer No")],
    "a held key's repeats are presses": [("ok key", "held since it was bound, started a change"), ("held through", "never let go since it was bound, walked")],
    "a controller button held since it was bound counts": [("ok pad", "held since it was bound, started a change")],
    "a controller button held since it was bound counts, and the closed screen lets a held Up through": [("held through pad", "never let go since it was bound, walked")],
    "the controller column has another layout's names": [("column", "the Controller column shows")],
    "buttons reach the game": [("random", "reached the game")],
    "Start may lose its only key": [("rows", "Start lost its only key")],
}


def build(folder, fault=None):
    """The game with the player linked in (as test_pc_overlay.build_game). For a fault the changed copy of its file is an object of the link's
    own, named before the archives: it has every symbol of the real one, so the archive's copy is never taken (a fault that is not linked
    leaves the checks green, and its test fails)."""
    folder.mkdir(parents=True, exist_ok=True)
    commands = subprocess.run(["ninja", "-f", "build/pc/build.ninja", "-t", "commands", "build/pc/pc_game"], cwd=ROOT, capture_output=True, text=True, timeout=60)
    assert commands.returncode == 0, commands.stderr
    lines = commands.stdout.splitlines()
    extra = []
    parts = [] if fault is None else [FAULTS[fault][:3], *FAULTS[fault][4:]]       # a fault of two files: its second part follows the words
    for n, (source, old, new) in enumerate(parts):
        text = (ROOT / source).read_text()
        assert text.count(old) == 1, f"{source} has the line {old!r} {text.count(old)} times: the fault cannot be planted"
        (folder / Path(source).name).write_text(text.replace(old, new))
        cc = shlex.split(next(line for line in lines if source in shlex.split(line)))
        cc[cc.index(source)] = str(folder / Path(source).name)
        cc[cc.index("-o") + 1] = str(folder / f"fault{n}.o")
        extra.append(str(folder / f"fault{n}.o"))
        cc[cc.index("-MF") + 1] = str(folder / f"fault{n}.d")
        overlay.build([*cc, f"-I{Path(source).parent}"])
    front = "build/pc/obj/src/pc/game/frontend.o"
    probe, obj, game = folder / "probe.c", folder / "probe.o", folder / "probe"
    probe.write_text((ROOT / "tests/pc_options_live.c").read_text())
    cc = shlex.split(next(line for line in lines if f"-o {front}" in line))
    cc[cc.index("src/pc/game/frontend.c")] = str(probe)
    cc[cc.index("-o") + 1] = str(obj)
    cc[cc.index("-MF") + 1] = str(folder / "probe.d")
    overlay.build([*cc, "-Isrc/pc/game", f"-I{SDL}/include"])
    pkg = "$(PKG_CONFIG_PATH=build/pc/sdl3/install/lib/pkgconfig pkg-config --static --libs sdl3)"
    assert pkg in lines[-1]
    link = shlex.split(lines[-1].replace(pkg, overlay.sdl_libs()))
    link[link.index("-o") + 1] = str(game)
    link[link.index(front):link.index(front)] = [str(obj), *extra]
    overlay.build([*link, *[f"-Wl,--wrap={w}" for w in WRAPS]])
    return game


@pytest.fixture(scope="module")
def game(tmp_path_factory):
    return build(tmp_path_factory.mktemp("bindpage"))


# --- reading a run ---

class Run:
    def __init__(self, live, name):
        self.live, self.name, self.marks = live, name, live.marks
        self.files = {m[1]: m[2] for m in re.finditer(r"^ini (\S+) (.*)$", live.text, re.M)}
        self.rand = [(int(m[1]), int(m[2])) for m in re.finditer(r"^rand (\d+) passes=(\d+) of", live.text, re.M)]

    def at(self, mark):
        assert mark in self.marks, f"{self.name}: the run never came to `{mark}` (exit {self.live.code}):\n{self.trail()}\n{self.live.text[-700:]}\n{self.live.errors[-600:]}"
        return self.marks[mark]

    def trail(self):
        """The run's marks in short, for a run that stopped early."""
        return "\n".join(m[0][:150] for m in re.finditer(r"^(mark|state|stuck) .*$", self.live.text, re.M))[-3000:]

    def drawn(self, mark):
        """[(x, y, text)] of everything the Options layer drew; a picture is `#`."""
        return [(x, y, text) for x, y, _, text in self.boxes(mark)]

    def boxes(self, mark):
        """[(x, y, width, text)] of the same."""
        items = [i.split(";", 3) for i in self.at(mark)["drawn"][1:-1].split("|") if i]
        return [(int(x), int(y), int(w), text) for x, y, w, text in items]

    def nothing_runs_into_its_neighbour(self, mark):
        """No two things of one line share a pixel (two pixels of slack: both places and the width are rounded apart). A line is 12 high; a thing
        without a width would pass unseen, so it fails."""
        boxes = sorted(self.boxes(mark))
        assert all(w > 0 for _, _, w, _ in boxes), f"{self.name} {mark}: a drawn thing has no width: {boxes}"
        for i, (x, y, w, text) in enumerate(boxes):
            for x2, y2, _, text2 in boxes[i + 1:]:
                assert not (abs(y2 - y) < LINE and x2 < x + w - 2), f"{self.name} {mark}: `{text}` at {x},{y} ({w} wide) and `{text2}` at {x2},{y2} run into each other"

    def texts(self, mark):
        return [t for _, _, t in self.drawn(mark)]

    def table(self, mark):
        """({label: [keyboard, mouse, controller]}, (label, column) under the cursor or None, the cursor's row of the rows, as the head has it). The columns are where
        the heads stand; a cell's text begins one letter cell right of its head, where the cursor's picture goes."""
        self.nothing_runs_into_its_neighbour(mark)
        items = self.drawn(mark)
        heads = sorted((x, t) for x, y, t in items if t in ("Keyboard", "Mouse", "Controller"))
        assert [t for _, t in heads] == ["Keyboard", "Mouse", "Controller"], f"{self.name} {mark}: the page is not up: {self.texts(mark)}"
        head_y = next(y for x, y, t in items if t == "Keyboard")
        sight = next((t for x, y, t in items if y == head_y and x < heads[0][0]), "")
        for x, y, w, t in self.boxes(mark):
            assert not (y == head_y and x < heads[0][0] and x + w + HEAD_GAP > heads[0][0]), \
                f"{self.name} {mark}: `{t}` at {x} ({w} wide) stands too near Keyboard at {heads[0][0]}"
        starts = [x for x, _ in heads] + [10000]
        rows, cursor = {}, None
        for y in sorted({y for _, y, _ in items if head_y < y}):
            line = sorted((x, t) for x, yy, t in items if yy == y)
            if not line or line[0][0] >= heads[0][0] or line[0][1] in ("#",) or y >= head_y + 30 + 8 * 12:
                continue
            label, cells = line[0][1], ["", "", ""]
            for x, t in line[1:]:
                column = max(c for c in range(3) if starts[c] <= x)
                if x == starts[column] and t == "#":
                    cursor = (label, column)
                else:
                    cells[column] += t
            rows[label] = cells
        return rows, cursor, sight

    def cell(self, mark, label, column):
        rows = self.table(mark)[0]
        assert label in rows, f"{self.name} {mark}: no row {label} in sight: {list(rows)}"
        return rows[label][column]

    def ini(self, name):
        """{section: {key: value}} of the settings file as it was at `*ini:name`."""
        assert name in self.files, f"{self.name}: no `ini {name}` line (exit {self.live.code}):\n{self.live.text[-800:]}"
        return sections_of(self.files[name].split("|"))

    def saved(self, name, section, key):
        return self.ini(name).get(section, {}).get(key)

    def nothing_reached_the_game(self, *marks):
        for mark in marks:
            m = self.at(mark)
            assert m["leak"] == "0000", f"{self.name} {mark}: with the page up a button reached the game: {m['leak']} ({m['subn']} passes)"


def sections_of(lines):
    """{section: {key: value}} of a settings file's lines."""
    sections, here = {}, None
    for line in lines:
        if (m := re.match(r"\s*\[(\w+)\]", line)):
            here = sections.setdefault(m[1], {})
        elif here is not None and (m := re.match(r"\s*(\w+)\s*=\s*(.*?)\s*$", line)):
            here[m[1]] = m[2]
    return sections


def played(game, home, name, script, *options):
    ini = home / "config/mml-pc/config-2.0.ini"
    overlay.DUMMY["LIVE_INI"] = str(ini)        # test_options_live.play gives the program this environment
    return Run(play(game, home, script, *options), name)


def normal(value, key):
    """The settings file's value is the normal one: no line, the normal key itself, or the file's word for it."""
    return value in (None, key, "default")


def question(run, mark, on):
    """The question's cursor stands left of `on`."""
    line = [(x, t) for x, y, t in run.drawn(mark) if y == max(y for _, y, t in run.drawn(mark) if t == "No")]
    line.sort()
    names = [t for _, t in line]
    assert "Yes" in names and "No" in names and names.count("#") == 1, f"{run.name} {mark}: no question: {names}"
    assert names[names.index("#") + 1] == on, f"{run.name} {mark}: the cursor of the question is not on {on}: {names}"


def down(n):
    return "Down " * n


def up(n):
    return "Up " * n


# --- the scripts. TEXT's last press of Square's key is never let go (its @8~A:140 ends with the key down): START lets it go.
# The default keys are Z Cross, X Circle, A Square, S Triangle, Q L1, W R1, 1 L2, 2 R2, Return Start, Right Shift Select ---

HELD_OPEN = "+Z .20 =open - .10 "       # the Cross that opens the page stays down: it must start no change
TITLE = "title~Return .30 Down Down Z ?options .30 2 .20 Up .10 "
START = f"{NEW_GAME}{PROMPT}{TEXT}+A .2 - .10 play~Right,Z .20 =p0 +Up .12 =p1 - .20 menu~Return .20 =m0 Up =m1 Up =m2 .10 Z ?options .30 2 .20 Up .10 "

KEYS = (TITLE + HELD_OPEN + "*ini:start "
        + down(4) + "Z .10 =listen K .20 =key *ini:key "                # Cross (row 5): K
        "Down K .10 K .20 =ask K .20 =kept *ini:kept "                  # Circle asks for K: the question, answered where its cursor stands
        "K .10 K .20 Left .5 =yes K .20 =swapped *ini:swapped "         # again, and Yes: Cross X, Circle K
        "Up A .20 =refused "                                            # Cross may not lose its only key
        + down(4) + "A .20 =cleared *ini:l1 Right_Shift .20 =reset Down A .20 =tenth *ini:cleared "     # L1 cleared and reset, R1 cleared
        + up(5) + "Right X .10 =listenmouse *mb:2:1 .4 *mb:2:0 .20 =mouse *ini:mouse "           # Cross's mouse cell: the middle button
        "+S .20 =held - .20 =let S ?title .20 =title "                  # Triangle held as the page closes; then out of Options
        "Z .20 =oldkey X ?options .30 =newkey S ?title .20 *mb:2:1 .4 *mb:2:0 ?options .30 =newmouse")

AGAIN = ("title~Return .30 Down Down X ?options .30 2 .20 Up .10 X .20 " + down(9) + up(5) + "Right .10 =again "
         + up(6) + ".10 =onreset X .20 =askreset X .20 =noreset *ini:noreset X .20 Left .5 =yesreset X .20 =resetall *ini:reset "
         "Down Down Left .10 =defaults Up +Z .20 =back - .10 =after S ?title .20 =title")

PAD = ("*pad .20 " + TITLE + HELD_OPEN + down(4) + "Right Right .10 =cell Z .10 =listen *pb:7:1 .4 *pb:7:0 .20 =ask Left .5 Z .20 =swapped *ini:pad "
       "*pb:7:1 .4 *pb:7:0 .10 =listen2 *unplug .20 =unplugged Z .20 =nopad *pad .20 S .20 =closed S ?title .20 *pb:7:1 .4 *pb:7:0 ?options .30 =opens")

EXITS = (TITLE + HELD_OPEN + "Z .10 =listen *focus:0 .20 =nofocus *focus:1 .10 Z .200 =timeout Z .10 Escape .20 =escape "
         "Down Z .10 J .20 =j Down Z .10 =last *quit .60 =never")

IN_START = (START + HELD_OPEN + "Q W Return 1 2 .10 =still Z .10 I .20 =up *ini:up "            # Up: the key I
            + down(6) + "Right Z .10 *mb:3:1 .4 *mb:3:0 .20 =fire *ini:fire "                   # Square's mouse cell: the right button
            "+S .20 =held - .20 =let S ?menu .20 play~Return .30 =q0 +Up .12 =q1 - .10 +I .12 =q2 - .10 *mb:3:1 .6 =shot *mb:3:0 .20 =end")

# PS1 pad bits (psx-spx, "Controllers": the digital pad's 16-bit word), written down here; the page's rows in the order of the picture
BITS = {"Select": 0x0001, "L3": 0x0002, "R3": 0x0004, "Start": 0x0008, "Up": 0x0010, "Right": 0x0020, "Down": 0x0040, "Left": 0x0080,
        "L2": 0x0100, "R2": 0x0200, "L1": 0x0400, "R1": 0x0800, "Triangle": 0x1000, "Circle": 0x2000, "Cross": 0x4000, "Square": 0x8000}
NEW = {"Left": "F", "Right": "G", "Circle": "H", "Square": "B", "L1": "N", "R1": "M", "L2": "T", "R2": "Y", "Start": "U", "Select": "O", "L3": "P", "R3": "L"}
OLD = ["Left", "Right", "X", "A", "Q", "W", "1", "2", "Right_Shift", "Return", "Keypad_Enter"]


def change(label):
    return f"Z .10 {NEW[label]} .20 "


def hold(key, name):
    return f"+{key} .4 ={name} - .8 "


# Start may not be cleared; then twelve rows get a new key each, from the bottom up (Square's key is the one that clears: it goes late)
ROWS = (TITLE + HELD_OPEN + down(12) + "A .20 =startclear *ini:startclear " + change("Start") + "Down " + change("Select") + "Down " + change("L3")
        + "Down " + change("R3") + "=low " + up(4) + change("R2") + "Up " + change("L2") + "Up " + change("R1") + "Up " + change("L1") + "=mid "
        + up(2) + change("Square") + "Up " + change("Circle") + up(2) + change("Right") + "Up " + change("Left") + "=set *ini:set S .20 S ?title .20 =out "
        + "".join(hold(NEW[label], "new" + label) for label in NEW if label != "Start")
        + "".join(hold(key, "old" + key) for key in OLD) + "=stillmenu " + hold(NEW["Start"], "newStart"))

# the new key stays down from the moment it is bound until the game plays again, repeating as a keyboard's key does: it walks only after it was let go
HELD_THROUGH = (START + HELD_OPEN + "Z .10 *key:I:1 .20 =bound *ini:a S .20 =closed S ?menu .20 play~Return .30 =h0 *key:I:2 .6 *key:I:2 .6 =h1 "
                "*key:I:0 .6 *key:I:1 .12 =h2 *key:I:0 .10 K J *mb:2:1 .4 *mb:2:0 .10 *ini:b =end")
# the same with a controller's button (Guide, SDL's button 5, which no row has): Up's controller cell
HELD_THROUGH_PAD = ("*pad .20 " + START + HELD_OPEN + "Right Right Z .10 *pb:5:1 .20 =bound *ini:a S .20 =closed S ?menu .20 play~Return .30 =h0 .12 =h1 "
                    "*pb:5:0 .6 *pb:5:1 .12 =h2 *pb:5:0 .10 *ini:b =end")

# OK gets a key of its own, J (the page's last row; three lines up from the first). Held since it was bound it does nothing, repeating or not; let go
# and pressed again it does what Cross does: starts a change, answers a question where the cursor stands, chooses Reset all and Back, and
# on the Controls page opens the page and changes a row. The game's own menu does not take it.
OK_KEY = (TITLE + HELD_OPEN + up(3) + ".10 =onok Z .10 *key:J:1 .20 =bound *ini:bound *key:J:2 .10 =held Up *key:J:2 .10 =moved *key:J:0 .6 "
          + up(2) + "J .10 =listen L .20 =select *ini:select "                  # Select: the key L
          + up(2) + "J .10 L .20 =ask J .20 =kept J .10 L .20 Left .5 =yes J .20 =swapped *ini:swapped "    # R2 asks for L: No, then Yes
          + down(6) + "=onreset J .20 =askreset J .20 =noreset Right .10 +J .20 =back - .10 =after J .20 =reopened S .20 =closed "
          "Up .10 =pic0 J .20 =pic1 S ?title .20 =title J .20 =jtitle")
# the same with a controller: Guide. Pressed for another row it is asked about (only Cross may share with OK), and it answers that question
OK_PAD = ("*pad .20 " + TITLE + HELD_OPEN + up(3) + "Right Right .10 =cell Z .10 =listen *pb:5:1 .20 =bound *ini:bound .10 =held Up .10 =moved *pb:5:0 .6 "
          "*pb:5:1 .4 *pb:5:0 .10 =listen2 *pb:5:1 .4 *pb:5:0 .20 =ask *pb:5:1 .4 *pb:5:0 .20 =kept "
          "Down Down Right .10 *pb:5:1 .20 =back *pb:5:0 .10 =after *pb:5:1 .4 *pb:5:0 .20 =reopened")
# the same with the mouse's middle button, in both control schemes (in 2.0 the mouse's own mask gives OK's button as Cross on a menu).
# OK may share any mouse button with another row (bindings.c may_share), so no row asks about it: the question it answers is Reset all's
OK_MOUSE = (TITLE + HELD_OPEN + up(3) + "Right .10 =cell Z .10 =listen *mb:2:1 .20 =bound *ini:bound .10 =held Up .10 =moved *mb:2:0 .6 "
            "*mb:2:1 .4 *mb:2:0 .10 =listen2 Escape .20 =esc Down Down .10 =onreset *mb:2:1 .4 *mb:2:0 .20 =askreset *mb:2:1 .4 *mb:2:0 .20 =noreset "
            "Right .10 *mb:2:1 .20 =back *mb:2:0 .10 =after *mb:2:1 .4 *mb:2:0 .20 =reopened")
# the control scheme 2.0 has other default keys (pad_sdl.c default_key): W A S D for the directions, Space for Cross
SCHEME_2_KEYS = {"Up": "W", "Down": "S", "Left": "A", "Right": "D", "Z": "Space", "+Z": "+Space"}


def in_scheme(script, scheme):
    """The script with the default keys of the control scheme: written for 1.0, its direction and Cross presses renamed for 2.0."""
    assert scheme in ("1.0", "2.0"), scheme
    return script if scheme == "1.0" else " ".join(SCHEME_2_KEYS.get(word, word) for word in script.split(" "))
# OK's own key in the START menu's Options, the other place the page is
OK_START = START + HELD_OPEN + up(3) + "Z .10 *key:J:1 .20 =bound *ini:bound *key:J:0 .6 Up J .10 =listen Escape .20 =esc"


def locked_out(ini):
    """The buttons a settings file ({section: {key: value}}) leaves without a key and without a mouse button: no menu can then be used or reached
    without a gamepad. No line, or `default`, is the default key."""
    return [b for b in ("cross", "triangle", "up", "down", "start")
            if ini.get("keyboard", {}).get(b) == "none" and ini.get("mouse", {}).get(b, "none") in ("none", "default")]


def moved(run, a, b):
    a, b = run.at(a), run.at(b)
    return abs(int(a["x"]) - int(b["x"])) + abs(int(a["z"]) - int(b["z"]))


# --- the checks ---

def check_keys(game, folder):
    """A key, a swap, a refusal, clear, reset and a mouse button on the title; each is in the file at once and acts in the menu after."""
    run = played(game, folder / "home", "keys", KEYS)
    o = run.at("open")
    assert o["sub"] == "1" and o["bind"] == "0,0,0" and run.table("open")[1:] == (("Up", 0), "1/17") and "Default: " in run.texts("open"), o
    assert run.cell("open", "Cross", 0) == "Z" and run.cell("open", "Triangle", 0) == "S" and run.cell("open", "Up", 1) == "-"
    assert {"Reset all", "Back"} <= set(run.texts("open"))
    assert "Press the new key." in run.texts("listen") and any(t.startswith("Esc: cancel") for t in run.texts("listen"))
    assert run.cell("key", "Cross", 0) == "K"
    assert normal(run.saved("start", "keyboard", "cross"), "Z")
    assert run.saved("key", "keyboard", "cross") == "K", f"the change is not in the settings file: {run.files.get('key')}"
    assert {"Already used by Cross.", "Swap the two?"} <= set(run.texts("ask")), run.texts("ask")
    question(run, "ask", "No")
    assert (run.cell("kept", "Cross", 0), run.cell("kept", "Circle", 0)) == ("K", "X") and run.files["kept"] == run.files["key"]
    question(run, "yes", "Yes")
    assert (run.cell("swapped", "Cross", 0), run.cell("swapped", "Circle", 0)) == ("X", "K")
    assert (run.saved("swapped", "keyboard", "cross"), run.saved("swapped", "keyboard", "circle")) == ("X", "K"), run.files["swapped"]
    assert "Cross must keep a key or mouse" in " ".join(run.texts("refused")) and run.cell("refused", "Cross", 0) == "X"
    assert run.cell("cleared", "L1", 0) == "-" and run.cell("reset", "L1", 0) == "Q"
    assert run.saved("l1", "keyboard", "l1") == "none" and normal(run.saved("cleared", "keyboard", "l1"), "Q"), run.files["cleared"]
    assert run.saved("cleared", "keyboard", "r1") == "none", run.files["cleared"]
    assert run.table("tenth")[1:] == (("R1", 0), "10/17"), run.table("tenth")[1:]      # the widest counts have two digits
    assert "Press the new mouse button." in run.texts("listenmouse")
    assert run.cell("mouse", "Cross", 1).startswith("Middle") and run.saved("mouse", "mouse", "cross") == "middle", run.files["mouse"]
    h = run.at("held")
    assert (h["sub"], h["page"], h["row"], h["title"]) == ("0", "1", "8", "6") and "Key bindings" in run.texts("held"), \
        f"Triangle, held as the page closed, closed the Options screen too: {h}"
    assert run.at("let")["late"] == "0000" and run.at("title")["title"] == "4"
    run.nothing_reached_the_game("open", "mouse", "let")
    assert run.at("oldkey")["title"] == "4" and run.at("newkey")["title"] == "6" and run.at("newmouse")["title"] == "6"
    assert run.live.code == 0
    return run


FEWEST = 15     # random presses may leave the page by Back: a run shorter than this shows too little


WAITING = ("Press the new key.", "Press the new mouse button.", "Press the new controller button.", "Let go of everything.")


def idle(run, mark):
    """The page waits for no press and asks nothing."""
    texts = run.texts(mark)
    return run.at(mark)["sub"] == "1" and not any(t in texts for t in (*WAITING, "Yes", "No"))


def check_ok_key(game, folder):
    """OK on its own, by keyboard: a key bound to OK and to nothing else does on the pages what Cross does, once it was let go and pressed again."""
    run = played(game, folder / "home", "ok key", OK_KEY)
    assert run.table("onok")[1:] == (("OK", 0), "17/17") and run.cell("onok", "OK", 0) == "Z", run.table("onok")
    assert run.cell("bound", "OK", 0) == "J" and run.saved("bound", "keyboard", "ok") == "J", f"OK's key is not in the settings file: {run.files.get('bound')}"
    assert idle(run, "bound"), f"OK's new key, held since it was bound, started a change: {run.texts('bound')}"
    assert idle(run, "held") and run.table("held")[1] == ("OK", 0), f"OK's new key, repeating while held since it was bound, started a change: {run.texts('held')}"
    assert idle(run, "moved") and run.table("moved")[1] == ("R3", 0), f"OK's new key, held since it was bound, started a change on the next row: {run.texts('moved')}"
    assert "Press the new key." in run.texts("listen"), f"OK's own key, let go and pressed again, started no change: {run.texts('listen')}"
    assert run.cell("select", "Select", 0) == "L" and run.saved("select", "keyboard", "select") == "L", run.files.get("select")
    assert {"Already used by Select.", "Swap the two?"} <= set(run.texts("ask")), run.texts("ask")
    question(run, "ask", "No")
    assert idle(run, "kept") and (run.cell("kept", "R2", 0), run.cell("kept", "Select", 0)) == ("2", "L"), f"OK did not answer No: {run.texts('kept')}"
    question(run, "yes", "Yes")
    assert idle(run, "swapped") and (run.cell("swapped", "R2", 0), run.cell("swapped", "Select", 0)) == ("L", "2"), f"OK did not answer Yes: {run.table('swapped')}"
    assert (run.saved("swapped", "keyboard", "r2"), run.saved("swapped", "keyboard", "select")) == ("L", "2"), run.files["swapped"]
    assert "Every row gets its default back." in " ".join(run.texts("onreset"))
    question(run, "askreset", "No")
    assert idle(run, "noreset") and run.cell("noreset", "OK", 0) == "J", f"OK on No reset the rows: {run.table('noreset')}"
    b = run.at("back")
    assert (b["sub"], b["page"], b["row"]) == ("0", "1", "8"), f"OK on Back did not close the page: {b['sub']} {b['page']} {b['row']}"
    assert run.at("after")["sub"] == "0", "OK's key, held on Back, opened the page again"
    assert run.at("reopened")["sub"] == "1", "OK on the row Key bindings did not open its page"
    c, p0, p1 = run.at("closed"), run.at("pic0"), run.at("pic1")
    assert (c["sub"], p0["row"], p1["row"], p1["sub"]) == ("0", "7", "7", "0"), (c["sub"], p0["row"], p1["row"])
    assert run.texts("pic0") != run.texts("pic1"), f"OK on the row above (Button pictures) changed nothing: {run.texts('pic1')}"
    assert (run.at("title")["title"], run.at("jtitle")["title"]) == ("4", "4"), "OK's own key chose an entry of the game's own menu"
    run.nothing_reached_the_game("bound", "listen", "swapped", "noreset", "reopened")
    assert run.at("jtitle")["leak"] == "0000" and run.live.code == 0
    return run


def check_ok_pad(game, folder):
    """OK on its own, by controller: the button Guide."""
    run = played(game, folder / "home", "ok pad", OK_PAD)
    assert run.table("cell")[1] == ("OK", 2) and "Press the new controller button." in run.texts("listen"), run.table("cell")[1]
    assert run.cell("bound", "OK", 2) == "Guide" and run.saved("bound", "gamepad", "ok") == "guide", f"OK's button is not in the settings file: {run.files.get('bound')}"
    assert idle(run, "bound") and idle(run, "held"), f"OK's new controller button, held since it was bound, started a change: {run.texts('held')}"
    assert idle(run, "moved") and run.table("moved")[1] == ("R3", 2), f"OK's new controller button, held since it was bound, started a change on the next row: {run.texts('moved')}"
    assert "Press the new controller button." in run.texts("listen2"), f"OK's own controller button, let go and pressed again, started no change: {run.texts('listen2')}"
    assert {"Already used by OK.", "Swap the two?"} <= set(run.texts("ask")), run.texts("ask")
    question(run, "ask", "No")
    assert idle(run, "kept") and (run.cell("kept", "R3", 2), run.cell("kept", "OK", 2)) == (run.cell("cell", "R3", 2), "Guide"), f"OK did not answer No: {run.table('kept')}"
    b = run.at("back")
    assert (b["sub"], b["page"], b["row"]) == ("0", "1", "8"), f"OK on Back did not close the page: {b['sub']} {b['page']} {b['row']}"
    assert run.at("after")["sub"] == "0", "OK's controller button, held on Back, opened the page again"
    assert run.at("reopened")["sub"] == "1", "OK on the row Key bindings did not open its page"
    run.nothing_reached_the_game("bound", "kept", "reopened")
    assert run.live.code == 0
    return run


def check_ok_mouse(game, folder, scheme="1.0"):
    """OK on its own, by the mouse: the middle button, in the control scheme given."""
    run = played(game, folder / "home", f"ok mouse {scheme}", in_scheme(OK_MOUSE, scheme), "--option", f"controls.scheme={scheme}")
    assert run.table("cell")[1] == ("OK", 1) and "Press the new mouse button." in run.texts("listen"), run.table("cell")[1]
    assert run.cell("bound", "OK", 1).startswith("Middle") and run.saved("bound", "mouse", "ok") == "middle", f"OK's mouse button is not in the settings file: {run.files.get('bound')}"
    assert idle(run, "bound") and idle(run, "held"), f"OK's new mouse button, held since it was bound, started a change: {run.texts('held')}"
    assert idle(run, "moved") and run.table("moved")[1] == ("R3", 1), f"OK's new mouse button, held since it was bound, started a change on the next row: {run.texts('moved')}"
    assert "Press the new mouse button." in run.texts("listen2"), f"OK's own mouse button, let go and pressed again, started no change: {run.texts('listen2')}"
    assert idle(run, "esc") and run.cell("esc", "R3", 1) == run.cell("cell", "R3", 1), f"Escape did not end the change: {run.texts('esc')}"
    assert "Every row gets its default back." in " ".join(run.texts("onreset")), run.texts("onreset")
    question(run, "askreset", "No")
    assert idle(run, "noreset") and run.cell("noreset", "OK", 1) == run.cell("bound", "OK", 1), f"OK did not answer No: {run.table('noreset')}"
    b = run.at("back")
    assert (b["sub"], b["page"], b["row"]) == ("0", "1", "8"), f"OK on Back did not close the page: {b['sub']} {b['page']} {b['row']}"
    assert run.at("after")["sub"] == "0", "OK's mouse button, held on Back, opened the page again"
    assert run.at("reopened")["sub"] == "1", "OK on the row Key bindings did not open its page"
    run.nothing_reached_the_game("bound", "noreset", "reopened")
    assert run.live.code == 0
    return run


def check_ok_start(game, folder):
    """OK on its own in the START menu's Options: the key J, let go and pressed again, starts the next change; the game gets nothing of it."""
    run = played(game, folder / "home", "ok start", OK_START)
    assert run.at("open")["main"] == "4" and run.cell("bound", "OK", 0) == "J" and run.saved("bound", "keyboard", "ok") == "J", run.files.get("bound")
    assert idle(run, "bound"), f"OK's new key, held since it was bound, started a change: {run.texts('bound')}"
    assert "Press the new key." in run.texts("listen") and run.table("listen")[1] == ("R3", 0), f"OK's own key, let go and pressed again, started no change: {run.texts('listen')}"
    assert idle(run, "esc") and run.at("esc")["main"] == "4", run.texts("esc")
    run.nothing_reached_the_game("bound", "listen", "esc")
    assert run.live.code == 0
    return run


def check_random(game, folder, seed, opening=TITLE, first="", fewest=FEWEST):
    """TWIN: with the page up the game's pad record is that of no input on every pass, whatever is pressed (the cue sounds are the page's own).
    `first`: presses on the page before the random ones."""
    run = played(game, folder / f"home{seed}", f"random {seed}", opening + HELD_OPEN + first + f"*rand:{seed}:600 =r *ini:r")
    run.nothing_reached_the_game("open", "r")
    assert locked_out(run.ini("r")) == [], f"seed {seed}: the random presses left no key for {locked_out(run.ini('r'))}: {run.files['r']}"
    assert run.live.code == 0 and run.rand and run.rand[0][0] == seed, run.live.text[-600:]
    passes = run.rand[0][1]
    assert passes >= fewest and int(run.at("r")["subn"]) >= passes, f"seed {seed}: the page was up for {passes} random passes only"
    return passes


# what the settings file calls a key or mouse button, as the player's script presses it (SDL's key names; the mouse's numbers)
MOUSE_BUTTONS = {"left": 1, "middle": 2, "right": 3}
USUAL = {"start": "Return", "up": "Up", "down": "Down", "cross": "Z", "triangle": "S", "l2": "1", "r2": "2"}


def press_of(ini, button):
    """The script's word for the button's key, else its mouse button, as a settings file ({section: {key: value}}) has them; None: neither."""
    key = ini.get("keyboard", {}).get(button, "default")
    key = USUAL[button] if key == "default" else key.removeprefix("moved:")
    if key != "none":
        return key.replace(" ", "_") + " "
    mouse = ini.get("mouse", {}).get(button, "none")
    assert mouse in ("none", "default", *MOUSE_BUTTONS), f"the settings file has a mouse button the script cannot press: {mouse}"
    return f"*mb:{MOUSE_BUTTONS[mouse]}:1 .4 *mb:{MOUSE_BUTTONS[mouse]}:0 .12 " if mouse in MOUSE_BUTTONS else None


def check_way_out(game, home, name, ini=None):
    """With the bindings a run left in its settings file, without a gamepad: Start leaves the title picture, Down and Cross reach and open
    Options, a button that turns the pages (R2, else L2) and Up reach the row, Cross opens the page, Triangle leaves it and then the screen.
    Returns what the file's own inputs could do: "page" (all of it), or "options" when no key or mouse button turns a page.
    `ini`: what the caller says the file has, for a planted fault."""
    if ini is None:
        ini = sections_of((home / "config/mml-pc/config-2.0.ini").read_text().splitlines())
    keys = {button: press_of(ini, button) for button in USUAL}
    for button in ("start", "up", "down", "cross", "triangle"):
        assert keys[button], f"{name}: no key and no mouse button for {button}: the menus cannot be used ({ini})"
    start, down_, cross, leave = keys["start"].strip(), keys["down"], keys["cross"], keys["triangle"]
    if "*mb" in start:
        start = None
    assert start, f"{name}: Start has a mouse button only: the script's wait for the title cannot press it"
    script = f"title~{start} .30 {down_}{down_}{cross}?options .30 =options "
    turn = keys["r2"] or keys["l2"]
    if turn:
        # R2 turns to Controls; L2 goes the other way round the pages, to the same one after as many presses as there are other pages
        script += (turn if keys["r2"] else turn * 3) + f".20 =controls {keys['up']}.10 =row {cross}.30 =open {leave}.20 =left "
    script += f"{leave}?title .20 =title"
    run = played(game, home, name, script)
    assert run.at("options")["title"] == "6", f"{name}: Start, Down and Cross did not open Options"
    if turn:
        assert (run.at("row")["page"], run.at("row")["row"]) == ("1", "8"), f"{name}: the row Key bindings was not reached: {run.at('row')['page']} {run.at('row')['row']}"
        assert run.at("open")["sub"] == "1", f"{name}: Cross did not open the page"
        assert run.at("left")["sub"] == "0", f"{name}: Triangle did not leave the page"
    assert run.at("title")["title"] == "4" and run.live.code == 0, f"{name}: Triangle did not leave Options"
    return "page" if turn else "options"


def test_keys_and_the_mouse_on_the_title_then_the_same_page_after_a_restart(game, tmp_path):
    first = check_keys(game, tmp_path)
    run = played(game, tmp_path / "home", "again", AGAIN)
    assert run.table("again") == first.table("mouse")       # the file gives the page as it was left
    assert "Every row gets its default back." in " ".join(run.texts("onreset"))
    question(run, "askreset", "No")
    assert run.cell("noreset", "Cross", 0) == "X" and all(run.ini("noreset").get(s) == first.ini("mouse").get(s) for s in ("keyboard", "mouse", "gamepad"))
    question(run, "yesreset", "Yes")
    assert run.table("defaults") == first.table("open")
    for section, key, usual in (("keyboard", "cross", "Z"), ("keyboard", "circle", "X"), ("keyboard", "r1", "W"), ("mouse", "cross", "none")):
        assert normal(run.saved("reset", section, key), usual), run.files["reset"]
    b = run.at("back")
    assert (b["sub"], b["page"], b["row"]) == ("0", "1", "8") and run.at("after")["sub"] == "0", f"Cross, held on Back, opened the page again: {b}"
    run.nothing_reached_the_game("defaults", "after")
    assert run.live.code == 0 and run.at("title")["title"] == "4"


def test_a_gamepad_button_a_swap_and_the_gamepad_taken_away(game, tmp_path):
    run = played(game, tmp_path / "home", "pad", PAD)
    assert run.table("cell")[1] == ("Cross", 2) and run.cell("cell", "Cross", 2) == "#" and run.cell("cell", "Up", 2) == "Up"
    assert "Press the new controller button." in run.texts("listen")
    assert {"Already used by L3.", "Swap the two?"} <= set(run.texts("ask")), run.texts("ask")
    question(run, "ask", "No")
    assert run.cell("swapped", "Cross", 2) == "L3" and run.saved("pad", "gamepad", "cross") == "leftstick", run.files["pad"]
    assert "Press the new controller button." in run.texts("listen2")
    assert "Nothing changed." in run.texts("unplugged") and "No controller is connected." in run.texts("nopad")
    assert run.at("closed")["sub"] == "0" and run.at("opens")["title"] == "6"
    run.nothing_reached_the_game("unplugged", "closed")
    assert run.live.code == 0


def test_every_way_out_of_a_wait(game, tmp_path):
    """The focus lost, five seconds without a press, Escape; and the window closed while a press is waited for keeps what was changed before."""
    run = played(game, tmp_path / "home", "exits", EXITS)
    assert "Press the new key." in run.texts("listen")
    for mark in ("nofocus", "timeout", "escape"):
        assert "Nothing changed." in run.texts(mark) and run.at(mark)["sub"] == "1" and run.cell(mark, "Up", 0) == "Up", (mark, run.texts(mark))
    assert run.cell("j", "Down", 0) == "J" and "Press the new key." in run.texts("last")
    assert "never" not in run.marks and run.live.code == 0, (run.live.code, run.live.text[-400:])
    text = next((tmp_path / "home/config").rglob("config-2.0.ini")).read_text()
    assert re.search(r"^down\s*=\s*J\s*$", text, re.M) and not re.search(r"^left\s*=\s*(?!Left\s*$)", text, re.M), text
    run.nothing_reached_the_game("escape", "last")


def check_start(game, folder):
    run = played(game, folder / "home", "start", IN_START)
    assert moved(run, "p0", "p1") > 0, "Up did not walk before the change: the walk shows nothing"
    o, s = run.at("open"), run.at("still")
    assert (o["sub"], o["main"]) == ("1", "4") and "Default: " in run.texts("open")
    assert (s["sub"], s["page"], s["main"], s["moves"]) == ("1", "1", "4", o["moves"]) and run.table("still") == run.table("open"), s
    assert run.cell("up", "Up", 0) == "I" and run.saved("up", "keyboard", "up") == "I", run.files.get("up")
    assert run.cell("fire", "Square", 1).startswith("Right") and run.saved("fire", "mouse", "square") == "right", run.files.get("fire")
    h = run.at("held")
    assert (h["sub"], h["page"], h["row"], h["main"]) == ("0", "1", "8", "4") and "Key bindings" in run.texts("held"), \
        f"Triangle, held as the page closed, closed the Options screen too: {h}"
    assert run.at("let")["late"] == "0000"
    run.nothing_reached_the_game("still", "fire", "let")
    assert moved(run, "q0", "q1") == 0 and moved(run, "q1", "q2") > 0, (moved(run, "q0", "q1"), moved(run, "q1", "q2"))
    assert run.at("q0")["fire"] == "00" and run.at("shot")["fire"] != "00", run.at("shot")
    assert run.live.code == 0
    return run


def test_a_key_and_a_mouse_button_from_start_then_walking_and_firing_with_them(game, tmp_path):
    check_start(game, tmp_path)


def check_rows(game, folder):
    """SHOWN = DONE: Start keeps its key; then each of twelve rows shows its new key, the file has it, and in the game that key presses that
    row's button and no other, and the old key presses nothing."""
    run = played(game, folder / "home", "rows", ROWS)
    s = run.at("startclear")
    assert "Start must keep a key or mouse" in " ".join(run.texts("startclear")) and run.cell("startclear", "Start", 0).startswith("Return") \
        and run.saved("startclear", "keyboard", "start") != "none", f"Start lost its only key: {run.texts('startclear')} {run.files['startclear']}"
    assert s["sub"] == "1"
    for mark, labels in (("low", ["Start", "Select", "L3", "R3"]), ("mid", ["L1", "R1", "L2", "R2"]), ("set", ["Left", "Right", "Circle", "Square", "L1", "R1"])):
        assert [run.cell(mark, label, 0) for label in labels] == [NEW[label] for label in labels], (mark, run.table(mark))
    assert {label: run.saved("set", "keyboard", label.lower()) for label in NEW} == NEW, run.files["set"]
    run.nothing_reached_the_game("set")
    assert run.at("out")["title"] == "4"
    for label in NEW:
        m = run.at("new" + label)
        assert int(m["pad"], 16) == BITS[label], f"the row {label} shows {NEW[label]}, and that key presses {m['pad']}"
        if label not in ("L3", "R3"):       # a digital pad's record has no L3 and R3
            assert int(m["seen"], 16) == BITS[label], f"the row {label} shows {NEW[label]}, and the game got {m['seen']} from that key"
    for key in OLD:
        m = run.at("old" + key)
        assert (m["pad"], m["seen"]) == ("0000", "0000"), f"{key} is in no row any more and presses {m['pad']} (the game got {m['seen']})"
    assert run.at("stillmenu")["title"] == "4", "an old key of Start still chose New Game"
    assert run.live.code == 0
    return run


def test_every_row_does_what_it_shows_and_start_keeps_a_key(game, tmp_path):
    check_rows(game, tmp_path)


def check_held_through(game, folder, script=HELD_THROUGH, column=0, shown="I"):
    """A new input of Up, held from the moment it is bound until the game plays again, walks only after it was let go."""
    run = played(game, folder / "home", "held through", script)
    assert run.cell("bound", "Up", column) == shown and run.at("closed")["sub"] == "0" and run.at("h0")["main"] != "4", run.table("bound")
    assert moved(run, "h0", "h1") == 0, f"Up's new input, never let go since it was bound, walked {moved(run, 'h0', 'h1')}"
    assert run.at("h1")["late"] == "0000" and moved(run, "h1", "h2") > 0, f"Up's new input, let go and pressed again, did not walk: {run.at('h1')['late']} {moved(run, 'h1', 'h2')}"
    assert run.files["a"] == run.files["b"], "a press in the game changed the settings file after the page closed"
    run.nothing_reached_the_game("bound")
    assert run.live.code == 0
    return run


def test_a_new_key_held_until_the_game_plays_again_walks_only_after_it_was_let_go(game, tmp_path):
    check_held_through(game, tmp_path)


def test_a_new_controller_button_held_until_the_game_plays_again_walks_only_after_it_was_let_go(game, tmp_path):
    check_held_through(game, tmp_path, HELD_THROUGH_PAD, 2, "Guide")


def test_ok_on_its_own_by_keyboard(game, tmp_path):
    check_ok_key(game, tmp_path)


def test_ok_on_its_own_by_controller(game, tmp_path):
    check_ok_pad(game, tmp_path)


@pytest.mark.parametrize("scheme", ["1.0", "2.0"])
def test_ok_on_its_own_by_the_mouse(game, tmp_path, scheme):
    check_ok_mouse(game, tmp_path, scheme)


def test_ok_on_its_own_in_the_start_menu(game, tmp_path):
    check_ok_start(game, tmp_path)


def test_the_scheme_2_script_presses_its_own_keys():
    """PLANTED in the helper: a script left as it was written would press 1.0's keys, which 2.0 does not have."""
    assert in_scheme("+Z .20 Up Down Z ?options 2 *mb:2:1", "2.0") == "+Space .20 W S Space ?options 2 *mb:2:1"
    assert in_scheme(OK_MOUSE, "1.0") == OK_MOUSE and in_scheme(OK_MOUSE, "2.0").split(" ").count("Z") == 0
    with pytest.raises(AssertionError):
        in_scheme(OK_MOUSE, "2")


def test_the_lock_out_reading_fails_on_a_file_without_start():
    """PLANTED in the checked thing itself, a settings file: the reading the random runs use must name the button."""
    assert locked_out({"keyboard": {"start": "none", "cross": "K"}}) == ["start"]
    assert locked_out({"keyboard": {"up": "none"}, "mouse": {"up": "default"}}) == ["up"]
    assert locked_out({"keyboard": {"up": "none"}, "mouse": {"up": "x1"}}) == [] and locked_out({}) == []


@pytest.mark.parametrize("layout, names", [("shapes", "####"), ("ybax", "ABXY"), ("xaby", "BAYX")])
def test_the_controller_column_has_the_names_of_button_pictures(game, tmp_path, layout, names):
    check_column(game, tmp_path, layout, names)


def check_column(game, folder, layout, names):
    """Cross, Circle, Square, Triangle: the game's four pictures, or the letters at the same places of the two other layouts."""
    run = played(game, folder / "home", layout, TITLE + HELD_OPEN, "--option", f"controls.button_pictures={layout}")
    shown = "".join(run.cell("open", label, 2) for label in ("Cross", "Circle", "Square", "Triangle"))
    assert shown == names, f"with the button pictures {layout} the Controller column shows {shown} for Cross, Circle, Square, Triangle, not {names}"
    assert run.cell("open", "Up", 2) == "Up"
    return run


@pytest.mark.parametrize("seed", [11, 23, 47])
def test_random_input_with_the_page_up_reaches_no_game_on_the_title(game, tmp_path, seed):
    print(f"seed {seed}: {check_random(game, tmp_path, seed)} random passes with the page up, none reached the game")


def test_random_input_with_the_page_up_reaches_no_game_in_start(game, tmp_path):
    print(f"seed 5: {check_random(game, tmp_path, 5, START)} random passes with the page up in START, none reached the game")


OK_FIRST = up(3) + "Z .10 J .20 " + down(3)       # OK gets the key J, one of the random keys: it then acts on the page as Cross does


@pytest.mark.parametrize("seed, first", [(11, ""), (23, ""), (47, ""), (61, OK_FIRST), (83, OK_FIRST), (97, OK_FIRST), (131, OK_FIRST), (151, OK_FIRST), (173, OK_FIRST)])
def test_after_random_input_the_page_and_the_options_can_still_be_left_and_confirmed(game, tmp_path, seed, first):
    """The reviewer's question: can the player end up unable to leave the page or to confirm, with bindings the page itself allows? Random
    presses on the page (OK's own key among them in six runs), then a new run with what they left in the settings file, played with the
    file's own keys and mouse buttons and no gamepad. A run whose presses left the page early counts here too (seed 61: 8 passes): what is
    checked is the file it left; the passes are printed."""
    passes = check_random(game, tmp_path, seed, TITLE, first, fewest=1)
    did = check_way_out(game, tmp_path / f"home{seed}", f"way out {seed}")
    print(f"WAY OUT seed {seed}{' with a key for OK' if first else ''}: {passes} random passes; then with the file's own inputs: {did}")


def test_the_way_out_fails_on_a_file_that_leaves_no_way(game, tmp_path):
    """PLANTED: a settings file without any input for Cross is named, and a way out whose key is not Triangle's (the caller's file says K,
    the program has S) does not leave the page."""
    assert press_of({"keyboard": {"cross": "none"}, "mouse": {"cross": "none"}}, "cross") is None
    assert press_of({"keyboard": {"cross": "none"}, "mouse": {"cross": "middle"}}, "cross").startswith("*mb:2:1")
    assert press_of({"keyboard": {"left": "moved:F"}}, "up") == "Up " and press_of({"keyboard": {"up": "Right Shift"}}, "up") == "Right_Shift "
    with pytest.raises(AssertionError, match="no key and no mouse button for cross") as found:
        check_way_out(game, tmp_path / "none", "planted none", {"keyboard": {"cross": "none"}, "mouse": {"cross": "none"}})
    print(f"PLANTED no input for Cross: {str(found.value).splitlines()[0][:200]}")
    with pytest.raises(AssertionError, match="Triangle did not leave the page") as found:      # the script presses K, which is no button of the program's
        check_way_out(game, tmp_path / "other", "planted other", {"keyboard": {"triangle": "K"}})
    print(f"PLANTED a key that is not Triangle's: {str(found.value).splitlines()[0][:200]}")


@pytest.mark.parametrize("fault", list(FAULTS))
def test_a_planted_fault_is_found(tmp_path, fault):
    faulty = build(tmp_path / "build", fault)
    checks = {"keys": lambda f: check_keys(faulty, f), "random": lambda f: check_random(faulty, f, 11), "rows": lambda f: check_rows(faulty, f),
              "ok key": lambda f: check_ok_key(faulty, f), "ok pad": lambda f: check_ok_pad(faulty, f), "ok mouse": lambda f: check_ok_mouse(faulty, f),
              "ok start": lambda f: check_ok_start(faulty, f), "held through": lambda f: check_held_through(faulty, f),
              "held through pad": lambda f: check_held_through(faulty, f, HELD_THROUGH_PAD, 2, "Guide"), "column": lambda f: check_column(faulty, f, "ybax", "ABXY")}
    for n, (check, words) in enumerate(FOUND_BY.get(fault, [("keys", FAULTS[fault][3])])):
        with pytest.raises(AssertionError) as found:
            checks[check](tmp_path / f"run{n}")
        said = str(found.value).splitlines()[0]
        print(f"PLANTED {fault} / {check}: {said[:300]}")
        assert words in said, said


def test_every_fault_has_its_check():
    assert FOUND_BY.keys() <= FAULTS.keys() and all(entry[3] or fault in FOUND_BY for fault, entry in FAULTS.items())
