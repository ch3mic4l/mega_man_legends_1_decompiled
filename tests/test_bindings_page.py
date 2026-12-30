"""The Key bindings page of the Options screen, played in the running game (docs/pc-options-pages.md, "Key bindings").

tests/pc_options_live.c is the player: SDL events of a keyboard, a mouse and a gamepad through the program's own event loop, on the title's
Options and on the START menu's. What the page shows is read from what the Options layer draws (a mark's `drawn`), what the game got from its
own pad record (`seen`, `leak`, `late`), what was saved from the settings file at that moment (`*ini`). The expected keys, names and file
lines are written down here; none is taken from the program. Needs `make pc` and the disc.

PLANTED: the faults of FAULTS, each in a copy of one source file (one of them in two) linked in place of the real one; the checks of the real page must then fail, each
at its own line, each by the check that is there for it."""
import os
import random
import re
import shlex
import subprocess
from pathlib import Path

import pytest

import test_pc_overlay as overlay
from test_options_live import NEW_GAME, PROMPT, TEXT, WRAPS, original, play
from test_pc_overlay import BUILD, DISC, ROOT, SDL

pytestmark = pytest.mark.skipif(not (BUILD / "pc_game").is_file() or not DISC.is_file(), reason="make pc and the disc first")

LINE = 12       # a line of the game's text, in its pixels (the font page's cell; written down here, not read from the program)
HEAD_GAP = 5    # the least room between the head's count and Keyboard, in the game's pixels (a third of a letter cell)
SCREEN = "src/pc/features/options/options_screen.c"
PAGE = "src/pc/features/options/bindings_page.c"
MODEL = "src/pc/features/options/bindings.c"
PADS = "src/pc/sdl/pad_sdl.c"
INPUT = "src/pc/features/input/input.c"
MIDDLE = ("Middle click", "Mid-click")       # the middle button's whole name, and its brief one in a narrow column (docs/pc-options-pages.md, "Names")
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
    "OK's own mouse button is no press": (INPUT, "    if (ok && focused && source_down(ok_source)) mask |= PC_PAD_CROSS;\n    return mask;", "    return mask;", None),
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
    # m7-bindpage20afix2: Left and Right may be cleared on the page, Up and Down may not: a question must take them
    "a question takes Left and Right only": (PAGE, "if (pressed & (PC_PAD_LEFT | PC_PAD_RIGHT | PC_PAD_UP | PC_PAD_DOWN)) {",
                                             "if (pressed & (PC_PAD_LEFT | PC_PAD_RIGHT)) {", None),
    "a question does not take Up": (PAGE, "if (pressed & (PC_PAD_LEFT | PC_PAD_RIGHT | PC_PAD_UP | PC_PAD_DOWN)) {",
                                    "if (pressed & (PC_PAD_LEFT | PC_PAD_RIGHT | PC_PAD_DOWN)) {", None),
    "a question does not take Down": (PAGE, "if (pressed & (PC_PAD_LEFT | PC_PAD_RIGHT | PC_PAD_UP | PC_PAD_DOWN)) {",
                                      "if (pressed & (PC_PAD_LEFT | PC_PAD_RIGHT | PC_PAD_UP)) {", None),
    # m7-bindpage20afix3: R2 alone turns the Options screen to Controls, where the page is: it keeps a key or a mouse button of its own
    "R2 may lose its only key": (MODEL, "    if (bit == PC_PAD_R2) return 1;", "", None),
    "the right click R2 has with L2 counts as R2's own": (MODEL, "    if (pc_bind_row(row) == PC_PAD_R2 && has(t, row_of(PC_PAD_L2), PC_BIND_MOUSE, mouse)) return 0;\n",
                                                          "", None),
    "R2 keeps its input in a clear but not in a swap": (MODEL, "        if (!must_stay(row) || menu_hand(t, row)) continue;",
                                                        "        if (!must_stay(row) || menu_hand(t, row) || (pc_bind_row(row) == PC_PAD_R2 && !clear)) continue;", None),
    # m7-optsave20a: a binding whose save failed is saved again when the Options screen closes, and when the program ends
    "unwritable: the closing screen does not save a binding again": (SCREEN, "    if (!pc_options_menu_sub()) pc_bindings_page_keep();\n", "", None),
    "unwritable: the program's end does not save a binding again": (SCREEN, "        pc_bindings_page_keep();\n        keep_changes();\n", "        keep_changes();\n", None),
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
    "unwritable: the closing screen does not save a binding again": [("unwritable close", "is not in the settings file after the Options screen closed")],
    "unwritable: the program's end does not save a binding again": [("unwritable end", "is not in the settings file after the program's end")],
    "buttons reach the game": [("random", "reached the game")],
    # each question on its own: the first run asks only Reset all, the second comes to a swap first
    "a question takes Left and Right only": [("yes reset", "Reset all: the cursor did not go to Yes"), ("yes swap", "the swap: the cursor did not go to Yes"),
                                             ("yes reset pad", "Reset all: the cursor did not go to Yes"), ("yes swap pad", "the swap: the cursor did not go to Yes"),
                                             ("yes reset 2.0", "Reset all: the cursor did not go to Yes"), ("yes swap 2.0", "the swap: the cursor did not go to Yes")],
    "a question does not take Up": [("yes reset", "Reset all: the cursor did not go to Yes"), ("yes swap", "the swap: the cursor did not go to Yes")],
    "a question does not take Down": [("yes reset", "Reset all: the cursor did not go to Yes"), ("yes swap", "the swap: the cursor did not go to Yes")],
    "Start may lose its only key": [("rows", "Start lost its only key")],
    # the file each run leaves is played by its own inputs in a new run: no input is left that turns the Options pages
    "R2 may lose its only key": [("way 1.0", "no input is left for R2"), ("way 2.0", "no input is left for R2"), ("refusals 1.0", "R2 lost its only key")],
    "the right click R2 has with L2 counts as R2's own": [("way 2.0", "no input is left for R2"), ("refusals 2.0", "R2 lost its only key")],
    "R2 keeps its input in a clear but not in a swap": [("way 2.0", "no input is left for R2"), ("refusals 2.0", "R2 lost its only key")],
}


def build(folder, *parts):
    """The game with the player linked in (as test_pc_overlay.build_game). For a fault the changed copy of its file is an object of the link's
    own, named before the archives: it has every symbol of the real one, so the archive's copy is never taken (a fault that is not linked
    leaves the checks green, and its test fails)."""
    folder.mkdir(parents=True, exist_ok=True)
    commands = subprocess.run(["ninja", "-f", "build/pc/build.ninja", "-t", "commands", "build/pc/pc_game"], cwd=ROOT, capture_output=True, text=True, timeout=60)
    assert commands.returncode == 0, commands.stderr
    lines = commands.stdout.splitlines()
    extra = []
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

    def heights(self, mark):
        """The height of each of them, in the same order (letters made smaller to fit their cell are lower than a line)."""
        high = [float(h) for h in self.at(mark)["high"][1:-1].split("|") if h]
        assert len(high) == len(self.boxes(mark)), f"{self.name} {mark}: {len(high)} heights for {len(self.boxes(mark))} drawn things"
        return high

    def nothing_runs_into_its_neighbour(self, mark):
        """No two things share a pixel (two pixels of slack: both places and the sizes are rounded apart). Each is as high as the program drew
        it: a line's letters 12, smaller ones less. A thing without a width would pass unseen, so it fails."""
        boxes = sorted(zip(self.boxes(mark), self.heights(mark)))
        assert all(w > 0 and h > 0 for (_, _, w, _), h in boxes), f"{self.name} {mark}: a drawn thing has no width or height: {boxes}"
        for i, ((x, y, w, text), h) in enumerate(boxes):
            for (x2, y2, _, text2), h2 in boxes[i + 1:]:
                assert not (y2 < y + h - 1 and y < y2 + h2 - 1 and x2 < x + w - 2), \
                    f"{self.name} {mark}: `{text}` at {x},{y} ({w} wide, {h} high) and `{text2}` at {x2},{y2} run into each other"

    def texts(self, mark):
        return [t for _, _, t in self.drawn(mark)]

    def table(self, mark):
        """({label: [keyboard, mouse, controller]}, (label, column) under the cursor or None, the cursor's row of the rows, as the head has it). The first two
        columns are where their heads stand; a cell's text begins one letter cell right of there, where the cursor's picture goes. A cell of two lines
        reads as its lines with a blank between."""
        self.nothing_runs_into_its_neighbour(mark)
        items = self.drawn(mark)
        heads = sorted((x, t) for x, y, t in items if t in ("Keyboard", "Mouse", "Controller"))
        assert [t for _, t in heads] == ["Keyboard", "Mouse", "Controller"], f"{self.name} {mark}: the page is not up: {self.texts(mark)}"
        head_y = next(y for x, y, t in items if t == "Keyboard")
        sight = next((t for x, y, t in items if y == head_y and x < heads[0][0]), "")
        for x, y, w, t in self.boxes(mark):
            assert not (y == head_y and x < heads[0][0] and x + w + HEAD_GAP > heads[0][0]), \
                f"{self.name} {mark}: `{t}` at {x} ({w} wide) stands too near Keyboard at {heads[0][0]}"
        # a row begins where its label stands; a cell's second name stands a line lower, under the first, and letters made smaller to fit stand
        # with their feet on the line (so they begin up to a third of a line lower). The last head may begin left of its column
        # (bindings_page.c, columns()): that column begins where the cells of most rows do, a letter cell left of their texts
        bottom = head_y + 30 + 8 * LINE
        labels = sorted((y, t) for x, y, t in items if head_y < y < bottom and x < heads[0][0] and t != "#" and x == min(x for x, yy, _ in items if yy == y))
        cells = [(x, y, t) for x, y, t in items if head_y < y < bottom + LINE and x >= heads[0][0]]
        firsts = [min(x for x, yy, _ in cells if yy == y and x >= heads[2][0]) for y, _ in labels if any(yy == y and x >= heads[2][0] for x, yy, _ in cells)]
        last = max(set(firsts), key=firsts.count) - LINE if firsts else heads[2][0]
        starts = [heads[0][0], heads[1][0], last, 10000]
        rows, cursor = {}, None
        for n, (y, label) in enumerate(labels):
            until = labels[n + 1][0] if n + 1 < len(labels) else bottom
            parts = [["", "", ""] for _ in range((until - y) // LINE)]
            for x, yy, t in sorted(cells, key=lambda c: (c[1], c[0])):
                if not y <= yy < until:
                    continue
                column = max(c for c in range(3) if starts[c] <= x)
                if x == starts[column] and t == "#":
                    cursor = (label, column)
                else:
                    parts[(yy - y) // LINE][column] += t
            rows[label] = [" ".join(line[c] for line in parts if line[c]) for c in range(3)]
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
START = f"{NEW_GAME}{PROMPT}{TEXT}+A .2 - .10 play~Right,Z .20 =p0 +Up .12 =p1 - .20 menu~Return .20 =m0 Up =m1 Up =m2 Up .10 Z ?options .30 2 .20 Up .10 "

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
        + "".join(("*question " if label == "Select" else "") + hold(NEW[label], "new" + label) for label in NEW if label != "Start")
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
    assert run.cell("mouse", "Cross", 1) in MIDDLE and run.saved("mouse", "mouse", "cross") == "middle", run.files["mouse"]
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
    assert run.cell("bound", "OK", 1) in MIDDLE and run.saved("bound", "mouse", "ok") == "middle", f"OK's mouse button is not in the settings file: {run.files.get('bound')}"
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
    assert run.cell("fire", "Square", 1) in ("Right click", "R-click") and run.saved("fire", "mouse", "square") == "right", run.files.get("fire")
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
    assert "Start must keep a key or mouse" in " ".join(run.texts("startclear")) and run.cell("startclear", "Start", 0).startswith("Enter") \
        and run.saved("startclear", "keyboard", "start") != "none", f"Start lost its only key: {run.texts('startclear')} {run.files['startclear']}"
    assert s["sub"] == "1"
    for mark, labels in (("low", ["Start", "Select", "L3", "R3"]), ("mid", ["L1", "R1", "L2", "R2"]), ("set", ["Left", "Right", "Circle", "Square", "L1", "R1"])):
        assert [run.cell(mark, label, 0) for label in labels] == [NEW[label] for label in labels], (mark, run.table(mark))
    assert {label: run.saved("set", "keyboard", label.lower()) for label in NEW} == NEW, run.files["set"]
    run.nothing_reached_the_game("set")
    assert run.at("out")["title"] == "4"
    for label in NEW:
        m = run.at("new" + label)
        if label == "Select":       # at the title Select asks "Quit the game?" (quit-menu), which holds the game: the new key asked, once, and no other key did
            asked = re.findall(r"^mark question pass=(\d+)", run.live.text, re.M)
            assert len(asked) == 1 and int(run.at("newR2")["pass"]) < int(asked[0]) <= int(m["pass"]), \
                f"the row Select shows {NEW[label]}: the title's Quit question came at {asked}, R2's key at {run.at('newR2')['pass']}, Select's at {m['pass']}"
            continue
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


# --- Yes can always be answered (m7-bindpage20afix2): the player below presses only inputs that are still bound ---

ACTIONS = "Up Down Left Right Cross Circle Square Triangle L1 R1 L2 R2 Start Select L3 R3".split()      # the page's rows, from the top; OK follows them
# the default keys (docs/playing.md), as the script names them
KEYBOARD = {"Up": ["Up"], "Down": ["Down"], "Left": ["Left"], "Right": ["Right"], "Cross": ["Z"], "Circle": ["X"], "Square": ["A"], "Triangle": ["S"], "L1": ["Q"],
            "R1": ["W"], "L2": ["1"], "R2": ["2"], "Start": ["Return", "Keypad_Enter"], "Select": ["Right_Shift"], "L3": [], "R3": []}
# the controller's default buttons, each by the key whose button the script presses on it (pc_options_live.c, pad_key); *N: SDL's button N (the sticks)
CONTROLLER = {**{a: k[:1] for a, k in KEYBOARD.items()}, "L3": ["*7"], "R3": ["*8"]}
# control scheme 2.0's default keys (docs/playing.md; SCHEME_2_KEYS above has the five the older scripts press): the other buttons keep the keys of 1.0
KEYBOARD_2 = {**KEYBOARD, "Up": ["W"], "Down": ["S"], "Left": ["A"], "Right": ["D"], "Cross": ["Space"], "Circle": ["Left_Shift"], "Square": ["F"],
              "Triangle": ["E"], "L1": ["3"], "R1": ["4"], "L2": ["Q"]}
KEPT = ("Up", "Down", "Cross", "Triangle", "Start", "R2")     # the buttons that keep a key or mouse button (docs/playing.md, "Key bindings"); not read from the program
KEEP = "{0} must keep a key or mouse button of its own."
USED = "Used by {0}, which has no other. Change {0} first."
RESET_ALL, BACK, LINES_OF_PAGE = 16 + 1, 16 + 2, 16 + 3     # sixteen buttons and OK, then the page's two lines
PAIRS = [("Up", "Down"), ("Cross", "Triangle"), ("Down", "Triangle"), ("Up", "Cross"), ("Circle", "L1")]
SECTIONS = {0: "keyboard", 1: "mouse", 2: "gamepad"}
MOUSE_NAMES = {"2": "middle", "3": "right", "4": "x1", "5": "x2"}
MOUSE_NUMBERS = {"left": "1", **{name: number for number, name in MOUSE_NAMES.items()}}


def whole_name(key):
    """A key's name in full, from the name the scripts press it by (SDL's own, `_` for a blank); the page calls the Return key Enter
    (docs/pc-options-pages.md, "Key bindings"; written down here, not read from the program)."""
    return "Enter" if key == "Return" else key.replace("_", " ")


def brief_name(key):
    """Its name for a narrow column: the side or the keypad as one or two letters (the same document)."""
    name = whole_name(key)
    for long, short in (("Left ", "L "), ("Right ", "R "), ("Keypad ", "KP ")):
        if name.startswith(long):
            return short + name[len(long):]
    return name


def cell_shows(text, keys, texts, where):
    """The cell under the cursor shows every key's name, none cut: all by their whole names, or all by their brief ones (`R Shift`) where the
    column has no room for the whole ones; the help window then has the whole ones (bindings_page.c, draw_cell_help)."""
    want, brief = ", ".join(whole_name(k) for k in keys), ", ".join(brief_name(k) for k in keys)
    if text == want:
        return
    assert text == brief and any(want in t for t in texts), \
        f"{where} shows `{text}`, the edits give it `{want}` (or `{brief}`, with the whole names in the help: {texts})"


def test_a_cell_passes_only_with_whole_names_or_brief_ones_and_the_whole_in_the_help():
    """PLANTED in the check of a cell's text: the nearest texts that are not the wanted name, one for each thing the rule reads."""
    cell_shows("Right Shift", ["Right_Shift"], [], "x")
    cell_shows("R Shift", ["Right_Shift"], ["Select", "R Shift", "Default: ", "Right Shift"], "x")
    cell_shows("Enter, KP Enter", ["Return", "Keypad_Enter"], ["Enter, Keypad Enter"], "x")
    for text, texts in (("R Shift", ["R Shift", "Default: ", "Right"]),       # brief, and the help has not the whole name
                        ("Right S", ["Right S", "Right Shift"]),              # cut
                        ("Right S..", ["Right S..", "Right Shift"]),          # cut with the sign: still not the name
                        ("L Shift", ["L Shift", "Right Shift"]),              # another key's brief name
                        ("ight Shift", ["ight Shift", "Right Shift"]),        # the end of the name, not its beginning
                        ("", ["Right Shift"]), ("-", ["-", "Right Shift"]),   # nothing shown, a cleared cell
                        ("Right Shift, X", ["Right Shift, X"])):              # more than the name
        with pytest.raises(AssertionError, match="the edits give it `Right Shift`"):
            cell_shows(text, ["Right_Shift"], texts, "x")
    with pytest.raises(AssertionError, match="the edits give it `Enter, Keypad Enter`"):
        cell_shows("Return, Keypad Enter", ["Return", "Keypad_Enter"], ["Return, Keypad Enter"], "x")      # SDL's name for the key, not the page's


class Unbound(AssertionError):
    """The script would need an input that no button has any more: the trap this test is there for."""


class Player:
    """Writes the script of a player on the page and the checks of its marks. It keeps what each button's inputs are after every edit, by the
    page's rules as the documents have them (a clear empties the cell; a swap gives the cell the pressed input and its other row what the cell
    had), and presses a button only by an input that button still has: the controller's while one is plugged in, else a key, else a mouse
    button. With none left it raises Unbound. Every mark is checked against the program: the cursor's line and column, the cell's text, the
    settings file. `scheme`: the control scheme the game is started in, with its own default keys. Scheme 2.0 also gives the mouse two
    buttons of its own (the left click is Square, the right one L2 and R2): the player's table leaves them out, so it never presses them
    (a press that would need one raises Unbound) and a run in 2.0 edits the keys only; its file's mouse lines must still be the normal ones."""

    def __init__(self, pad=False, first=None, scheme="1.0", keys=None):
        assert scheme in ("1.0", "2.0") and not (pad and scheme == "2.0"), scheme
        self.scheme, self.usual = scheme, KEYBOARD if scheme == "1.0" else KEYBOARD_2
        self.pad = self.pad_at_start = pad
        self.first = first or os.environ.get("BINDPAGE_FIRST", "Up")       # the key of each question's first answer; `Down` for a run the other way
        self.asked = {}
        self.keys = {0: {a: list(k) for a, k in self.usual.items()}, 1: {a: [] for a in KEYBOARD}, 2: {a: list(k) for a, k in CONTROLLER.items()}}
        if keys is not None:       # what an earlier run left (a new run with its settings file)
            self.keys = {c: {a: list(k) for a, k in column.items()} for c, column in keys.items()}
        self.line = self.column = self.n = 0
        self.words, self.checks = [], []
        self.own_way = False       # the way to the page is in `words`, by the player's own inputs (way_in)

    @classmethod
    def of_file(cls, ini, scheme="1.0", pad_keys=None):
        """The player a settings file ({section: {key: value}}) leaves, read with nothing of the program: a key's line or its default, a mouse
        button's line (scheme 2.0's own mouse defaults are left out, as always). `pad_keys`: a controller is plugged in, with these buttons
        (the file's names for them are not read)."""
        p = cls(pad_keys is not None, scheme=scheme)
        for action in ACTIONS:
            key = ini.get("keyboard", {}).get(action.lower(), "default").removeprefix("moved:")
            if key not in ("default", ""):
                p.keys[0][action] = [] if key == "none" else [key.replace(" ", "_")]
            mouse = ini.get("mouse", {}).get(action.lower(), "default")
            assert mouse in ("default", "", "none", *MOUSE_NUMBERS), f"the settings file has a mouse button the player cannot press: {mouse}"
            p.keys[1][action] = [MOUSE_NUMBERS[mouse]] if mouse in MOUSE_NUMBERS else []
        if pad_keys is not None:
            p.keys[2] = {a: list(k) for a, k in pad_keys.items()}
        return p

    # what is bound

    def tap(self, column, name):
        """One press of an input, in the script's words."""
        if column == 2:
            return f"*pb:{name[1:]}:1 .4 *pb:{name[1:]}:0 .12" if name.startswith("*") else name
        if column == 1:
            return f"*mb:{name}:1 .4 *mb:{name}:0 .12"
        return f"*key:{name}:1 .4 *key:{name}:0 .12" if self.pad else name       # with a controller plugged in a plain word is its button

    def inputs(self, action):
        return [(c, self.keys[c][action][0]) for c in ((2, 0, 1) if self.pad else (0, 1)) if self.keys[c][action]]

    def can(self, action):
        return bool(self.inputs(action))

    def press(self, action):
        if not self.can(action):
            raise Unbound(f"no input is left for {action}: {self.keys}")
        self.words.append(self.tap(*self.inputs(action)[0]))

    def wait(self, passes):
        self.words.append(f".{passes}")

    def until(self, state, action):
        """The button every 16 passes until the game is there (the live player's STATE~KEY), by an input it still has."""
        if not self.can(action):
            raise Unbound(f"no input is left for {action}: {self.keys}")
        column, name = self.inputs(action)[0]
        word = (f"*pb:{name[1:]}" if name.startswith("*") else name) if column == 2 else f"*mb:{name}" if column == 1 else f"*key:{name}" if self.pad else name
        self.words.append(f"{state}~{word}")

    def held(self, action, passes):
        """The button down for so many passes."""
        if not self.can(action):
            raise Unbound(f"no input is left for {action}: {self.keys}")
        column, name = self.inputs(action)[0]
        if column == 2 and not name.startswith("*"):
            self.words += [f"+{name}", f".{passes}", "-"]
        else:
            kind = "pb" if column == 2 else "mb" if column == 1 else "key"
            name = name[1:] if column == 2 else name
            self.words += [f"*{kind}:{name}:1", f".{passes}", f"*{kind}:{name}:0"]
        self.wait(4)

    def state(self, kind, what, **wanted):
        """A mark whose line must have these values."""
        def check(run, mark):
            at = run.at(mark)
            got = {k: at[k] for k in wanted}
            assert got == wanted, f"{run.name} {mark}: {what}: {got}, wanted {wanted}"
        return self.mark(kind, check)

    # THE WAY (docs/pc-options-pages.md, "The way back to Reset all"): each step by an input the player still has

    def way_in(self, start_menu=False):
        """From a new run to the open page. Title: Start leaves the title picture, Down Down and Cross open Options. START menu: Start and Cross
        begin a new game and pass its first scene, Start opens the menu, Up Up Up and Cross open Options (Quit game lies below it). Then R2 turns to Controls, Up goes to
        the row Key bindings, Cross opens the page."""
        assert not self.words
        self.own_way = True
        self.until("title", "Start")
        self.wait(30)
        if start_menu:
            self.press("Start")
            self.words.append("?game")
            self.until("scene", "Cross")
            self.wait(60)
            self.press("Start")
            self.wait(30)
            self.held("Cross", 120)
            self.wait(10)
            self.until("free", "Cross")
            # the scene's last passes already read as play, then the next stage is loaded (main 2): wait until play has lasted
            for _ in range(3):
                self.until("play", "Cross")
                self.wait(40)
            self.until("play", "Cross")
            self.wait(20)
            self.state("played", "the game is not played", main="3")
            self.until("menu", "Start")
            self.wait(20)
            self.press("Up")
            self.press("Up")
            self.press("Up")
            self.wait(10)
        else:
            self.press("Down")
            self.press("Down")
        self.press("Cross")
        self.words.append("?options")
        self.wait(30)
        self.state("options", "Options is not up on its first page", page="0", sub="0")
        self.press("R2")
        self.wait(20)
        self.state("controls", "R2 did not turn to Controls", page="1", sub="0")
        self.press("Up")
        self.wait(10)
        self.state("row", "Up did not go to the row Key bindings", page="1", row="8", sub="0")
        self.press("Cross")
        self.wait(20)
        self.line = self.column = 0
        self.here("open")

    def way_out(self, start_menu=False):
        """From the open page back into the game: Triangle leaves the page, Triangle leaves Options. Title: Up Up and Cross begin a new game.
        START menu: Start closes the menu, and Up walks."""
        self.press("Triangle")
        self.wait(20)
        self.state("pageleft", "Triangle did not leave the page", page="1", row="8", sub="0")
        self.press("Triangle")
        self.words.append("?menu" if start_menu else "?title")
        self.wait(20)
        if start_menu:
            self.until("play", "Start")
            self.wait(30)
            a = self.state("walk", "the game is not played again", main="3")
            self.held("Up", 12)
            b = self.state("walked", "the game is not played again", main="3")
            self.checks.append((b, lambda run, mark: None if moved(run, a, b) > 0 else pytest.fail(f"{run.name}: back in the game, Up did not walk")))
        else:
            self.state("title", "Triangle did not leave Options for the title's menu", title="4")
            self.press("Up")
            self.press("Up")
            self.press("Cross")
            self.words.append("?game")       # a run that does not come there stops as `stuck`
            self.mark("game", lambda run, mark: run.at(mark))

    def mark(self, kind, check):
        """A mark, and its check: check(run, mark)."""
        self.n += 1
        name = f"{kind}{self.n}"
        self.words.append(f"={name}")
        self.checks.append((name, check))
        return name

    def here(self, kind, more=None):
        """A mark where the cursor must stand where the player thinks it does."""
        line, column = self.line, self.column

        def check(run, mark):
            at = run.at(mark)
            assert at["sub"] == "1", f"{run.name} {mark}: the page is not up"
            assert at["bind"].split(",")[:2] == [str(line), str(column)], f"{run.name} {mark}: the cursor is at {at['bind']}, the player's presses lead to {line},{column}"
            if more:
                more(run, mark)
        return self.mark(kind, check)

    # moving

    def goto(self, line):
        steps = (line - self.line) % LINES_OF_PAGE
        for _ in range(min(steps, LINES_OF_PAGE - steps)):
            self.press("Down" if steps <= LINES_OF_PAGE - steps else "Up")
        self.line = line

    def reach(self, column):
        return column == self.column or self.can("Right") or self.can("Left")

    def to_column(self, column):
        assert self.line < RESET_ALL
        while self.column != column:
            step = 1 if self.can("Right") else -1
            self.press("Right" if step == 1 else "Left")       # Unbound when neither is left
            self.column = (self.column + step) % 3

    def cell(self, action, column):
        self.goto(ACTIONS.index(action))
        self.to_column(column)

    # the edits

    def shown(self, action, column):
        """A check of the cell's text under the cursor: a key's name, `-` for none; a button's own picture or name is not compared."""
        keys = list(self.keys[column][action])

        def check(run, mark):
            text = run.cell(mark, action, column)
            if not keys:
                assert text == "-", f"{run.name} {mark}: {action} column {column} was cleared and shows `{text}`"
            elif column == 0:
                cell_shows(text, keys, run.texts(mark), f"{run.name} {mark}: {action}")
            else:
                assert text not in ("", "-"), f"{run.name} {mark}: {action} column {column} shows no input, the edits give it {keys}"
        return check

    def clear(self, action, column):
        self.cell(action, column)
        self.press("Square")
        self.keys[column][action] = []
        self.here("clear", self.shown(action, column))

    def refused(self, action, column, sentence, key=None, what=None):
        """An edit the page must refuse, with this sentence (the help window may break it into lines: the blanks are not compared): Square on
        the cell (a clear), or Cross and then `key`, which another button has (a swap that would be asked about). The cell and the cursor
        stay. `what`: the fault's name when it is not refused."""
        had = list(self.keys[column][action])
        self.cell(action, column)
        if key is None:
            self.press("Square")
        else:
            self.press("Cross")
            self.wait(10)
            self.words.append(self.tap(column, key))
        self.wait(20)
        what = what or (f"{action} lost its only key" if action in KEPT else f"the edit of {action} was not refused")

        def check(run, mark):
            texts = run.texts(mark)
            assert sentence.replace(" ", "") in "".join(texts).replace(" ", "") and "Swap the two?" not in texts, f"{run.name} {mark}: {what} ({'a clear' if key is None else 'the key ' + key}): the page says {[x for x in texts if ' ' in x][-4:]}, not `{sentence}`"
            if had and column == 0:
                cell_shows(run.cell(mark, action, column), had, texts, f"{run.name} {mark}: {what}: {action}")
        self.here("refused", check)

    def give(self, action, column, name):
        """A new input that no button has."""
        self.cell(action, column)
        self.press("Cross")
        self.wait(10)
        self.words.append(self.tap(column, name))
        self.wait(20)
        self.keys[column][action] = [name]
        self.here("give", self.shown(action, column))

    def answer_yes(self, what, words):
        """A question is up, its cursor on No: Up or Down takes it to Yes, Cross answers. Each question (`what`) takes the two by turns on a
        count of its own: in one run the swap is answered by both and Reset all by both, whatever order the two questions come in."""
        def asked(run, mark):
            assert set(words) <= set(run.texts(mark)), f"{run.name} {mark}: {what}: no question: {run.texts(mark)}"
            question(run, mark, "No")

        def on_yes(run, mark, key):
            try:
                question(run, mark, "Yes")
            except AssertionError as e:
                raise AssertionError(f"{run.name} {mark}: {what}: the cursor did not go to Yes by {key}: {e}") from None

        self.mark("ask", asked)
        self.asked[what] = self.asked.get(what, 0) + 1
        key = self.first if self.asked[what] % 2 else {"Up": "Down", "Down": "Up"}[self.first]
        self.press(key)
        self.mark("yes", lambda run, mark: on_yes(run, mark, key))
        self.press("Cross")
        self.wait(20)

    def swap(self, a, b, column):
        """The cell of `a` gets the input `b` has: the page asks, and Yes swaps the two."""
        assert self.keys[column][a] and self.keys[column][b] and a != b
        mine, other = self.keys[column][a][0], self.keys[column][b][0]
        self.cell(a, column)
        self.press("Cross")
        self.wait(10)
        self.words.append(self.tap(column, other))
        self.wait(20)
        self.answer_yes("the swap", [f"Already used by {b}.", "Swap the two?"])
        self.keys[column][a], self.keys[column][b] = [other], [mine]

        shows = self.shown(a, column)

        def swapped(run, mark):
            assert "Swap the two?" not in run.texts(mark), f"{run.name} {mark}: the swap's question is still up"
            shows(run, mark)
        self.here("swapped", swapped)

    def saved(self):
        """The settings file has what the player thinks the edits came to (so the player's own account of the rules is checked too)."""
        keys = {c: {a: list(k) for a, k in column.items()} for c, column in self.keys.items()}
        self.n += 1
        name = f"file{self.n}"
        self.words.append(f"*ini:{name}")
        usual_keys = self.usual

        def check(run, _):
            ini = run.ini(name)
            for column, section in SECTIONS.items():
                for action in ACTIONS:
                    value, now = ini.get(section, {}).get(action.lower()), keys[column][action]
                    usual = {0: usual_keys, 1: {}, 2: CONTROLLER}[column].get(action, [])
                    if now == usual:
                        ok = value in (None, "default", "", *(k.replace("_", " ") for k in usual[:1]))
                    elif not now:
                        ok = value == "none"
                    elif column == 0:
                        ok = value is not None and value.removeprefix("moved:") == now[0].replace("_", " ")
                    elif column == 1:
                        ok = value == MOUSE_NAMES[now[0]]
                    else:
                        ok = value not in (None, "default", "", "none")
                    assert ok, f"{run.name} {name}: {section}.{action.lower()} is {value!r} in the settings file, the edits give it {now} (default {usual}): {run.files[name]}"
        self.checks.append((name, check))

    def reset_all(self):
        """To Reset all, Cross, Yes: every default is back, in the file and for the next presses."""
        self.goto(RESET_ALL)
        self.press("Cross")
        self.answer_yes("Reset all", ["Reset all?"])
        self.keys = Player(self.pad, scheme=self.scheme).keys
        self.n += 1
        name = f"defaults{self.n}"
        self.words.append(f"*ini:{name}")
        usual_keys = self.usual

        def check(run, _):
            ini = run.ini(name)
            for section in SECTIONS.values():
                for key, value in ini.get(section, {}).items():
                    if key in [a.lower() for a in ACTIONS] + ["ok"]:
                        usual = usual_keys.get(key.capitalize(), []) if section == "keyboard" else []
                        assert value in ("default", "", *(k.replace("_", " ") for k in usual[:1])), f"{run.name} {name}: after Reset all, answered Yes, {section}.{key} is {value!r}: {run.files[name]}"
        self.checks.append((name, check))
        self.here("reset", lambda run, mark: None if "Reset all?" not in run.texts(mark) else pytest.fail(f"{run.name} {mark}: the question is still up"))

    def leave(self, by):
        """Out of the page by Triangle, or by Down to Back and Cross; then in again by Cross: the row Key bindings is still under the cursor."""
        if by == "back":
            self.goto(BACK)
            self.press("Cross")
        else:
            self.press("Triangle")
        self.wait(20)

        def left(run, mark):
            at = run.at(mark)
            assert (at["sub"], at["page"], at["row"]) == ("0", "1", "8"), f"{run.name} {mark}: the page was not left by {by}: sub {at['sub']} page {at['page']} row {at['row']}"
        self.mark("left", left)
        self.press("Cross")
        self.wait(20)
        self.line = self.column = 0
        self.here("again")

    def unplug(self):
        self.words += ["*unplug", ".10"]
        self.pad = False

    def play(self, game, home, name, opening=None):
        """`opening`: the way to the page (the title's Options; START for the START menu's, with the keys only)."""
        assert opening is None or not self.pad_at_start
        if self.own_way:
            assert opening is None
            opening = "*pad .20 " if self.pad_at_start else ""
        else:
            opening = ("*pad .20 " if self.pad_at_start else "") + in_scheme((opening or TITLE) + HELD_OPEN, self.scheme)
        run = played(game, home, name, opening + " ".join(self.words) + " =last", *(("--option", "controls.scheme=2.0") if self.scheme == "2.0" else ()))
        for mark, check in self.checks:
            check(run, mark)
        assert run.at("last")["leak"] == "0000" and run.live.code == 0, f"{name}: {run.at('last')['leak']} reached the game, exit {run.live.code}"
        return run


def clearable(p, column):
    """The cells of a column the page lets a player clear: every one that has an input, but a key that is the only key or mouse button of
    a button that must keep one."""
    return [a for a in ACTIONS if p.keys[column][a] and not (column == 0 and a in KEPT and not p.keys[1][a]) and not (column == 1 and a in KEPT and not p.keys[0][a])]


def sets_of(column, scheme="1.0"):
    """Each cell the page lets a player clear alone, then all of them together (Square, which clears, last)."""
    alone = clearable(Player(scheme=scheme), column)
    return [[a] for a in alone] + [[a for a in alone if a != "Square"] + ["Square"]]


def a_swap(p, column, n):
    """A swap the bindings still allow, the n-th pair first: in the column, else among the keys."""
    for c in (column, 0):
        for a, b in PAIRS[n % len(PAIRS):] + PAIRS[:n % len(PAIRS)]:
            if p.keys[c][a] and p.keys[c][b] and p.reach(c):
                return p.swap(a, b, c)
    raise AssertionError(f"no swap is possible: {p.keys}")


def check_yes(game, folder, what, pad, scheme="1.0"):
    """THE INVARIANT: for each set of cells the page lets a player clear (each alone, all together), by presses of inputs still bound alone:
    `reset`: the page is left (by Triangle and by Back in turn) and opened again, Reset all is reached, Yes is answered, every default is back.
    `swap`: a swap is asked for and answered Yes first; then the same."""
    column = 2 if pad else 0
    p = Player(pad, scheme=scheme)
    sets = sets_of(column, scheme)
    for n, cells in enumerate(sets):
        for action in cells:
            p.clear(action, column)
        if what == "swap":
            a_swap(p, column, n)
        p.saved()
        p.leave("back" if n % 2 else "triangle")
        p.reset_all()
    p.leave("triangle")
    p.play(game, folder / "home", f"yes {what}{' pad' if pad else ''}{' 2.0' if scheme == '2.0' else ''}")
    return len(sets), len(p.words)


@pytest.mark.parametrize("what", ["reset", "swap"])
@pytest.mark.parametrize("pad", [False, True], ids=["keyboard", "controller"])
def test_yes_can_be_answered_after_every_set_of_cells_the_page_lets_a_player_clear(game, tmp_path, what, pad):
    sets, words = check_yes(game, tmp_path, what, pad)
    print(f"YES {what} {'controller' if pad else 'keyboard'}: {sets} sets of cleared cells ({sets - 1} of one cell, one of all), {words} words of script; every question answered Yes by Up or Down")


def check_yes_random(game, folder, seed, pad, edits=14):
    """Random orders of clears and swaps (answered Yes), the page left and opened again now and then; then the file is compared, the page is
    left, opened, Reset all answered Yes. With a controller the edits are in its column and among the keys."""
    rng = random.Random(seed)
    p = Player(pad)
    done = []
    for _ in range(edits):
        columns = [c for c in ((0, 2) if pad else (0,)) if p.reach(c)]
        column = rng.choice(columns)
        clears = [("clear", a) for a in clearable(p, column)] if p.can("Square") else []
        bound = [a for a in ACTIONS if p.keys[column][a]]
        swaps = [("swap", a, b) for a in bound for b in bound if a != b]
        if not clears and not swaps:       # a controller with one button left: nothing to edit in its column
            continue
        kind = rng.choice([k for k, some in (("clear", clears), ("swap", swaps)) for _ in range(2 if k == "swap" else 1) if some])
        edit = rng.choice(clears if kind == "clear" else swaps)
        getattr(p, edit[0])(*edit[1:], column)
        done.append(" ".join([*edit, SECTIONS[column]]))
        if rng.random() < 0.2:
            p.leave(rng.choice(["triangle", "back"]))
    p.saved()
    p.leave(rng.choice(["triangle", "back"]))
    p.reset_all()
    p.leave("back")
    p.play(game, folder / f"home{seed}", f"yes random {seed}{' pad' if pad else ''}")
    return done


SEEDS = [(3, False), (17, False), (29, False), (41, False), (7, True), (19, True), (31, True)]
if os.environ.get("BINDPAGE_SEEDS"):       # more seeds for one job: `S` a keyboard run, `Sp` one with a controller
    SEEDS = [(int(s.rstrip("p")), s.endswith("p")) for s in os.environ["BINDPAGE_SEEDS"].split()]


@pytest.mark.parametrize("seed, pad", SEEDS)
def test_yes_can_be_answered_after_random_clears_and_swaps(game, tmp_path, seed, pad):
    done = check_yes_random(game, tmp_path, seed, pad, int(os.environ.get("BINDPAGE_EDITS", "14")))
    print(f"YES random seed {seed}{' controller' if pad else ''}: {len(done)} edits ({'; '.join(done)}); then Reset all answered Yes")


def test_yes_can_be_answered_by_mouse_buttons_that_are_up_and_down(game, tmp_path):
    """Up and Down may lose their keys once they have a mouse button: the questions then take the mouse's Up and Down. Left and Right are
    cleared too; a swap among the keys and Reset all are answered Yes, the page is left by Back."""
    p = Player()
    p.give("Up", 1, "2")
    p.give("Down", 1, "4")
    p.to_column(0)
    for action in ("Down", "Up", "Left", "Right"):
        p.clear(action, 0)
    p.swap("Cross", "Triangle", 0)
    p.saved()
    p.leave("back")
    p.reset_all()
    p.leave("triangle")
    p.play(game, tmp_path / "home", "yes mouse")
    print(f"YES mouse: Up the middle button, Down side button 1, no key for Up, Down, Left, Right; a swap and Reset all answered Yes ({len(p.words)} words)")


@pytest.mark.parametrize("what", ["reset", "swap"])
def test_yes_can_be_answered_in_control_scheme_2(game, tmp_path, what):
    """The invariant in control scheme 2.0, with that scheme's own keys (W and S are Up and Down, A and D Left and Right, Space is Cross): every
    key the page lets a player clear, alone and all together; Reset all (and a swap) answered Yes; the page left."""
    assert sets_of(0, "2.0") == sets_of(0)          # the same buttons may lose their key in both schemes: none of the kept ones has a mouse button in 2.0
    sets, words = check_yes(game, tmp_path, what, False, "2.0")
    print(f"YES scheme 2.0 {what}: {sets} sets of cleared keys, each followed by Yes to {'a swap and ' if what == 'swap' else ''}Reset all ({words} words)")


def test_the_scheme_2_run_fails_in_a_game_of_scheme_1(game, tmp_path):
    """PLANTED in the test: a player with the direction keys of scheme 2.0 in a game started in 1.0, where W is R1: the first mark after a press
    is not where the player thinks it is. (The other way round nothing is wrong: the arrow keys move in the menus of 2.0 too.)"""
    p = Player()
    p.keys[0].update({a: list(KEYBOARD_2[a]) for a in ("Up", "Down", "Left", "Right")})
    p.goto(BACK)        # one press of Up, over the page's first line
    p.here("wrong")
    with pytest.raises(AssertionError, match="the player's presses lead to") as found:
        p.play(game, tmp_path / "home", "planted scheme")
    print(f"PLANTED the keys of scheme 2.0 in scheme 1.0: {str(found.value).splitlines()[0][:200]}")


def test_yes_can_be_answered_in_the_start_menu(game, tmp_path):
    """The same page from the START menu of a game that is being played: Left and Right lose their keys, a swap and Reset all are answered
    Yes (one by Up, one by Down), the page is left by Back and by Triangle."""
    p = Player()
    p.clear("Left", 0)
    p.clear("Right", 0)
    p.swap("Cross", "Triangle", 0)
    p.saved()
    p.leave("back")
    p.swap("Circle", "L1", 0)
    p.reset_all()
    p.saved()
    p.leave("triangle")
    run = p.play(game, tmp_path / "home", "yes start", START)
    assert moved(run, "p0", "p1") > 0 and (run.at("open")["sub"], run.at("open")["main"], run.at("last")["main"]) == ("1", "4", "4"), \
        f"the page was not up in the START menu of a played game: {run.at('open')}"
    print(f"YES in the START menu: Left and Right without a key; two swaps and Reset all answered Yes ({len(p.words)} words)")


@pytest.mark.parametrize("what", ["reset", "swap"])
def test_yes_can_be_answered_by_the_keys_when_the_controller_is_unplugged_in_the_question(game, tmp_path, what):
    """The controller's Left and Right are cleared, a question is asked with the controller, which is then taken away: the keys answer Yes."""
    p = Player(True)
    p.clear("Left", 2)
    p.clear("Right", 2)
    if what == "swap":
        p.cell("Circle", 2)
        p.press("Cross")
        p.wait(10)
        p.words.append(p.tap(2, p.keys[2]["Square"][0]))
        p.wait(20)
        p.unplug()
        p.answer_yes("the swap", ["Already used by Square.", "Swap the two?"])
        p.keys[2]["Circle"], p.keys[2]["Square"] = p.keys[2]["Square"], p.keys[2]["Circle"]
        p.saved()
    p.goto(RESET_ALL)
    p.press("Cross")
    if what == "reset":
        p.unplug()
    p.answer_yes("Reset all", ["Reset all?"])
    p.keys = Player().keys
    p.saved()
    p.leave("triangle")
    p.play(game, tmp_path / "home", f"yes unplugged {what}")
    print(f"YES unplugged in the question ({what}): answered Yes by the keys, the defaults are back")


# --- the page is reached again (m7-bindpage20afix3): R2 keeps a key or a mouse button of its own, so a new run comes back to Reset all ---

def file_of(home):
    return sections_of((home / "config/mml-pc/config-2.0.ini").read_text().splitlines())


def back_to_reset_all(game, home, name, scheme="1.0", pad_keys=None, start_menu=False, ini=None):
    """THE DEFINITION: a new run with the settings file an earlier run left in `home`, by a player who has the inputs that file says and no
    others (Player.of_file), without a controller unless `pad_keys`: the page is reached through Options (way_in), Reset all is answered Yes
    and every default is back, the page is left and the game goes on (way_out). `ini`: what the caller says the file has, for a planted fault."""
    p = Player.of_file(file_of(home) if ini is None else ini, scheme, pad_keys)
    p.way_in(start_menu)
    p.reset_all()
    p.saved()
    p.way_out(start_menu)
    return p.play(game, home, name)


def r2_is_refused(p):
    """The edits that would leave R2 without a key or mouse button of its own are refused: a clear, and a swap with a row that has no key to
    give back (L3). After the swap 1.0 would leave R2 nothing at all (the sentence of a row's last input); 2.0 the right click it has with L2."""
    r2 = p.keys[0]["R2"][0]
    p.refused("R2", 0, KEEP.format("R2"))
    p.refused("L3", 0, (USED if p.scheme == "1.0" else KEEP).format("R2"), r2, "R2 lost its only key")


def check_way(game, folder, scheme):
    """Whatever the page answers: L2's key is cleared, Square is pressed on R2's key, and L3's key cell is given R2's key (a question that
    comes up is answered Yes). Nothing is checked in that run. Then the definition, with the file it left."""
    keys = KEYBOARD if scheme == "1.0" else KEYBOARD_2
    p = Player(scheme=scheme)
    p.clear("L2", 0)
    p.goto(ACTIONS.index("R2"))
    p.press("Square")
    p.wait(20)
    p.goto(ACTIONS.index("L3"))
    p.press("Cross")
    p.wait(10)
    # Up and Cross: Yes, if the swap is asked about. If it is refused they begin a change of the row above (Select), which gets the key K
    p.words += [keys["R2"][0], ".20", keys["Up"][0], ".5", keys["Cross"][0], ".20", "K", ".20"]
    p.words += [keys["Triangle"][0], ".20", keys["Triangle"][0], ".20"]
    p.checks = [c for c in p.checks if c[0].startswith("clear")][:1]                      # L2's clear alone is the player's own account
    p.play(game, folder / "home", f"way {scheme}, the edits")
    ini = file_of(folder / "home")
    run = back_to_reset_all(game, folder / "home", f"way {scheme}", scheme)
    return ini, run


@pytest.mark.parametrize("scheme", ["1.0", "2.0"])
def test_the_page_is_reached_again_after_l2_and_r2_lost_their_keys(game, tmp_path, scheme):
    """L2's key is cleared; R2's is asked to go by a clear and by a swap. A new run with that file reaches the page by the file's own keys
    and mouse buttons, answers Reset all Yes, leaves and begins a new game."""
    ini, run = check_way(game, tmp_path, scheme)
    keys = ini.get("keyboard", {})
    assert keys.get("l2") == "none" and keys.get("r2", "default") in ("default", "", "2") and keys.get("l3", "default") in ("default", ""), \
        f"the edits left another file than L2 without a key and R2 with its own: {ini}"
    print(f"WAY {scheme}: L2 without a key, R2 kept `2` against a clear and a swap; a new run with that file: {len(run.marks)} marks, "
          f"Options, Controls, the page, Reset all Yes, out, a new game")


def edits_of(kind):
    """(the sets of edits of a run each, the control scheme, a controller in the runs that edit). Each set is followed by a new run that walks
    the whole way with what the set left, answers Reset all Yes and makes the next set."""
    def clears(column, cells):
        return lambda p: [p.clear(a, column) for a in cells]

    def mouse(p):
        # the four buttons of the way that may go to the mouse (the left button is OK's and does not count): their keys are then cleared
        for action, button in (("R2", "2"), ("Start", "3"), ("Up", "4"), ("Down", "5")):
            p.give(action, 1, button)
        p.clear("R2", 0)
        p.refused("R2", 1, KEEP.format("R2"))       # its only input now
        for action in ("Start", "Down", "Up", "L2", "Left", "Right"):
            p.clear(action, 0)

    def together(column, scheme):
        def edit(p):
            r2_is_refused(p)
            p.swap("L1", "R2", 0)                              # a key given to another row: R2 gets that row's
            p.swap("Cross", "Triangle", 0)
            for a in [a for a in clearable(p, column) if a != "Square"] + ["Square"]:
                p.clear(a, column)
        return edit

    if kind == "mouse":
        return [mouse], "1.0", False
    scheme, column = ("2.0" if kind == "2.0" else "1.0"), (2 if kind == "controller" else 0)
    return [clears(column, cells) for cells in sets_of(column, scheme)[:-1]] + [together(column, scheme)], scheme, kind == "controller"


def check_again(game, folder, kind):
    """Every set of edits the page allows, each alone and all together: after each, a NEW RUN with the file it left walks the whole way (the
    definition above) before the next set is made in that same run. With a controller the edits are made with it; the next run is in turn
    without one (unplugged after the edits) and with it."""
    sets, scheme, pad = edits_of(kind)
    home, runs, pad_keys, fresh = folder / "home", 0, None, True
    for n, edit in enumerate(sets):
        p = Player(pad, scheme=scheme) if fresh else Player.of_file(file_of(home), scheme, pad_keys if pad else None)
        p.way_in()
        if not fresh:
            p.reset_all()
            p.saved()
        edit(p)
        p.saved()
        p.way_out()
        p.play(game, home, f"again {kind} {n}")
        pad_keys, fresh, runs = p.keys[2], False, runs + 1
        if pad and n % 2 == 0:       # the controller is gone after the edits: Reset all gives its buttons back too, the next set starts anew
            back_to_reset_all(game, home, f"again {kind} {n}, unplugged", scheme)
            fresh, runs = True, runs + 1
    back_to_reset_all(game, home, f"again {kind} last", scheme)
    return len(sets), runs + 1


def check_refusals(game, folder, scheme):
    p = Player(scheme=scheme)
    p.way_in()
    r2_is_refused(p)
    p.way_out()
    p.play(game, folder / "home", f"refusals {scheme}")


@pytest.mark.parametrize("kind", ["keyboard", "mouse", "controller", "2.0"])
def test_the_page_is_reached_again_from_a_new_run_after_every_set_of_edits(game, tmp_path, kind):
    sets, runs = check_again(game, tmp_path, kind)
    print(f"AGAIN {kind}: {sets} sets of edits, {runs} runs; each new run walked Start, Options, R2, Key bindings, Reset all Yes, out and a new game "
          f"with the inputs the file before it left")


def check_again_random(game, folder, seed, pad, scheme, edits=14):
    """Random clears, swaps and new keys (seeded), then a new run with the file: without the controller the edits were made with."""
    rng = random.Random(seed)
    p = Player(pad, scheme=scheme)
    p.way_in()
    done = []
    free = ["K", "J", "I", "O"]
    for _ in range(edits):
        columns = [c for c in ((0, 2) if pad else (0,)) if p.reach(c)]
        column = rng.choice(columns)
        clears = [("clear", a) for a in clearable(p, column)] if p.can("Square") else []
        bound = [a for a in ACTIONS if p.keys[column][a]]
        swaps = [("swap", a, b) for a in bound for b in bound if a != b]
        gives = [("give", a, free[-1]) for a in ACTIONS] if column == 0 and free else []
        kinds = [k for k, some in (("clear", clears), ("swap", swaps), ("swap", swaps), ("give", gives)) if some]
        if not kinds:
            continue
        kind = rng.choice(kinds)
        edit = rng.choice({"clear": clears, "swap": swaps, "give": gives}[kind])
        if kind == "give":
            p.give(edit[1], column, free.pop())
        else:
            getattr(p, edit[0])(*edit[1:], column)
        done.append(" ".join([*edit, SECTIONS[column]]))
        if rng.random() < 0.2:
            p.leave(rng.choice(["triangle", "back"]))
    p.saved()
    p.way_out()
    home = folder / f"home{seed}"
    p.play(game, home, f"again random {seed}, the edits")
    back_to_reset_all(game, home, f"again random {seed}", scheme)
    return done


AGAIN_SEEDS = [(5, False, "1.0"), (23, False, "1.0"), (11, True, "1.0"), (37, True, "1.0"), (13, False, "2.0"), (43, False, "2.0")]
if os.environ.get("BINDPAGE_AGAIN_SEEDS"):       # more seeds for one job: `S` keyboard, `Sp` with a controller, `Sm` control scheme 2.0
    AGAIN_SEEDS = [(int(s.rstrip("pm")), s.endswith("p"), "2.0" if s.endswith("m") else "1.0") for s in os.environ["BINDPAGE_AGAIN_SEEDS"].split()]


@pytest.mark.parametrize("seed, pad, scheme", AGAIN_SEEDS)
def test_the_page_is_reached_again_after_random_edits(game, tmp_path, seed, pad, scheme):
    done = check_again_random(game, tmp_path, seed, pad, scheme, int(os.environ.get("BINDPAGE_EDITS", "14")))
    print(f"AGAIN random seed {seed}{' controller' if pad else ''} scheme {scheme}: {len(done)} edits ({'; '.join(done)}); then a new run without "
          f"a controller walked the way to Reset all, Yes, and out")


@pytest.mark.parametrize("scheme", ["1.0", "2.0"])
def test_the_edits_that_would_leave_r2_without_an_input_are_refused(game, tmp_path, scheme):
    check_refusals(game, tmp_path, scheme)


@pytest.mark.parametrize("scheme", ["1.0", "2.0"])
def test_the_page_is_reached_again_through_the_start_menu(game, tmp_path, scheme):
    """The same way from the START menu of a played game: the edits are made there, and a new run begins a new game with what the file left,
    opens START, Options, Controls and the page, answers Reset all Yes, leaves, closes the menu and walks."""
    p = Player(scheme=scheme)
    p.way_in(True)
    r2_is_refused(p)
    for a in [a for a in clearable(p, 0) if a != "Square"] + ["Square"]:
        p.clear(a, 0)
    p.saved()
    p.way_out(True)
    p.play(game, tmp_path / "home", f"again start {scheme}, the edits")
    run = back_to_reset_all(game, tmp_path / "home", f"again start {scheme}", scheme, start_menu=True)
    opened = [m for m in run.marks if re.fullmatch(r"open\d+", m)]      # the player's marks carry their number (Player.mark)
    assert len(opened) == 1, f"the walk has not one mark where the page opens: {sorted(run.marks)}"
    assert run.at(opened[0])["main"] == "4", f"the page was not up in the START menu: {run.at(opened[0])['main']}"
    print(f"AGAIN START menu {scheme}: every key the page lets go cleared in the START menu; a new run: a new game, START, Options, R2, the page, "
          f"Reset all Yes, out, the menu closed, Up walks")


def test_the_way_fails_on_a_file_without_r2_and_on_a_player_with_a_wrong_key(game, tmp_path):
    """PLANTED in the definition's own player: a file whose R2 has no key and no mouse button is named before anything runs; a file whose R2
    has only the left button is pressed as the file says (the program repairs such a file: its R2 is the key 2, the left button confirms);
    and a player told that R2 is the key K (the program has 2) does not come to Controls."""
    none = {"keyboard": {"r2": "none", "l2": "none"}}
    with pytest.raises(Unbound, match="no input is left for R2") as found:
        back_to_reset_all(game, tmp_path / "none", "planted none", ini=none)
    print(f"PLANTED a file without an input for R2: {str(found.value).splitlines()[0][:160]}")
    with pytest.raises(Unbound, match="no input is left for R2"):       # scheme 2.0: the right click it has with L2 is not pressed for R2
        back_to_reset_all(game, tmp_path / "none2", "planted none 2.0", "2.0", ini=none)
    with pytest.raises(AssertionError, match="R2 did not turn to Controls") as found:
        back_to_reset_all(game, tmp_path / "other", "planted other", ini={"keyboard": {"r2": "K"}})
    print(f"PLANTED a key that is not R2's: {str(found.value).splitlines()[0][:200]}")
    (tmp_path / "old/config/mml-pc").mkdir(parents=True)
    (tmp_path / "old/config/mml-pc/config-2.0.ini").write_text(original.CONFIG + "[keyboard]\nl2=none\nr2=none\n")       # a file written before this rule
    run = back_to_reset_all(game, tmp_path / "old", "an old file, repaired", ini={"keyboard": {"l2": "none"}})
    print(f"REPAIRED an old file `l2=none r2=none`: the program gives R2 its key 2 back: {len(run.marks)} marks, Reset all answered Yes")


def test_the_player_of_the_yes_tests_refuses_a_press_nothing_is_bound_to():
    """PLANTED in the test's own player: a script that needs an input no button has fails, it is never written."""
    p = Player()
    p.keys[0]["Square"] = []
    with pytest.raises(Unbound, match="no input is left for Square"):
        p.clear("Left", 0)
    p = Player(True)
    p.keys[2]["Up"] = []
    p.goto(RESET_ALL)       # two lines up: the controller's Up is gone, the key's is taken
    assert p.words == ["*key:Up:1 .4 *key:Up:0 .12"] * 2
    assert sets_of(0)[:-1] == [["Left"], ["Right"], ["Circle"], ["Square"], ["L1"], ["R1"], ["L2"], ["Select"]] and len(sets_of(2)) == 17


def test_the_yes_tests_fail_on_a_settings_file_that_is_not_what_the_edits_give(game, tmp_path):
    """PLANTED in the test's own account of the rules: the player thinks a clear left the key (one wrong cell): the file's check fails; and it
    thinks Reset all left a cell changed: the next press's mark fails."""
    p = Player()
    p.clear("Circle", 0)
    p.keys[0]["Circle"] = ["X"]
    p.saved()
    with pytest.raises(AssertionError, match="keyboard.circle is 'none' in the settings file") as found:
        p.play(game, tmp_path / "file", "planted file")
    print(f"PLANTED a wrong cell in the player's table: {str(found.value).splitlines()[0][:200]}")
    p = Player()
    p.clear("Left", 0)
    p.reset_all()
    p.keys[0]["Down"], p.keys[0]["Up"] = ["Up"], ["Down"]        # as if Reset all had left Up and Down swapped
    p.goto(0)
    p.here("wrong")
    with pytest.raises(AssertionError, match="the player's presses lead to") as found:
        p.play(game, tmp_path / "moves", "planted moves")
    print(f"PLANTED a wrong table after Reset all: {str(found.value).splitlines()[0][:200]}")


# --- a settings file that cannot be written (m7-optsave20a) ---
# The file is replaced by a new one of its folder: a folder that takes no new file (mode 0555) refuses every save, and the program says each
# on stderr at once. Cross gets the key K (refused), the page is left (refused again), then the Options screen (the 300 passes after each
# give the test time to open the folder at the line it waits for), and the script ends.
NOT_SAVED = "pc_game: the key bindings were not saved: "
UNWRITABLE = TITLE + HELD_OPEN + down(4) + "Z .10 K .20 =key *ini:key S .300 =left *ini:left S ?title .300 =title *ini:title"
CHANGED, LEFT_PAGE, LEFT_OPTIONS, NEVER = 1, 2, 3, 0      # the refused save after which the folder is opened: the change's, the page's, the screen's


def check_unwritable(game, folder, opens_at):
    """The folder of the settings takes no new file until the program has said `opens_at` refused saves. Opened after the page's: the key is in the
    file once the Options screen has closed. After the screen's: once the program has ended. Never: four refused saves, the file as it was."""
    home = folder / "home"
    ini = home / "config/mml-pc/config-2.0.ini"
    ini.parent.mkdir(parents=True)
    ini.write_text(original.CONFIG)
    ini.parent.chmod(0o555)
    said = []

    def heard(line):
        if line.startswith(NOT_SAVED):
            said.append(line)
            if len(said) == opens_at:
                ini.parent.chmod(0o755)
    try:
        run = Run(play(game, home, UNWRITABLE, more={"LIVE_INI": str(ini)}, heard=heard), "unwritable")
    finally:
        ini.parent.chmod(0o755)
    assert run.at("title")["title"] == "4" and run.live.code == 0, f"the run did not leave Options: {run.trail()}"
    assert run.cell("key", "Cross", 0) == "K" and run.at("left")["sub"] == "0"
    at = {name: run.saved(name, "keyboard", "cross") for name in ("key", "left", "title")}
    at["end"] = sections_of(ini.read_text().splitlines()).get("keyboard", {}).get("cross")
    # the first moment at which the file has the key: the folder is open from the refused save before it
    first = {CHANGED: "left", LEFT_PAGE: "title", LEFT_OPTIONS: "end", NEVER: None}[opens_at]
    where = {"left": "the page was left", "title": "the Options screen closed", "end": "the program's end"}
    moments = ["key", "left", "title", "end"]
    for name in moments:
        if first is not None and moments.index(name) >= moments.index(first):
            assert at[name] == "K", f"the key whose save failed is not in the settings file after {where[name]}: {at} {said}"
        else:
            assert normal(at[name], "Z"), f"the folder took a file while it was shut ({name}): {at} {said}"
    refused = opens_at if opens_at != NEVER else 4      # never: at the change, the page's close, the screen's and the program's end
    assert len(said) == refused, f"the save was refused {len(said)} times, not {refused}: {said}"
    return run


@pytest.mark.parametrize("opens_at", [CHANGED, LEFT_PAGE, LEFT_OPTIONS, NEVER], ids=["after the change", "after the page", "after the screen", "never"])
def test_a_key_whose_save_failed_is_saved_when_options_closes_and_when_the_program_ends(game, tmp_path, opens_at):
    """After the change: the page's own save at its leaving puts the key in the file, as before m7-optsave20a."""
    check_unwritable(game, tmp_path, opens_at)


@pytest.mark.parametrize("fault", list(FAULTS))
def test_a_planted_fault_is_found(tmp_path, fault):
    entry = FAULTS[fault]
    faulty = build(tmp_path / "build", entry[:3], *entry[4:])
    checks = {"keys": lambda f: check_keys(faulty, f), "random": lambda f: check_random(faulty, f, 11, first="Q .10 W .10 "),    # L1 and R1 are let through by the fault, whatever the seed presses
              "rows": lambda f: check_rows(faulty, f),
              "unwritable close": lambda f: check_unwritable(faulty, f, LEFT_PAGE), "unwritable end": lambda f: check_unwritable(faulty, f, LEFT_OPTIONS),
              "ok key": lambda f: check_ok_key(faulty, f), "ok pad": lambda f: check_ok_pad(faulty, f), "ok mouse": lambda f: check_ok_mouse(faulty, f),
              "ok start": lambda f: check_ok_start(faulty, f), "held through": lambda f: check_held_through(faulty, f),
              "held through pad": lambda f: check_held_through(faulty, f, HELD_THROUGH_PAD, 2, "Guide"), "column": lambda f: check_column(faulty, f, "ybax", "ABXY"),
              "yes reset": lambda f: check_yes(faulty, f, "reset", False), "yes swap": lambda f: check_yes(faulty, f, "swap", False),
              "yes reset pad": lambda f: check_yes(faulty, f, "reset", True), "yes swap pad": lambda f: check_yes(faulty, f, "swap", True),
              "yes reset 2.0": lambda f: check_yes(faulty, f, "reset", False, "2.0"), "yes swap 2.0": lambda f: check_yes(faulty, f, "swap", False, "2.0"),
              "way 1.0": lambda f: check_way(faulty, f, "1.0"), "way 2.0": lambda f: check_way(faulty, f, "2.0"),
              "refusals 1.0": lambda f: check_refusals(faulty, f, "1.0"), "refusals 2.0": lambda f: check_refusals(faulty, f, "2.0")}
    for n, (check, words) in enumerate(FOUND_BY.get(fault, [("keys", FAULTS[fault][3])])):
        with pytest.raises(AssertionError) as found:
            checks[check](tmp_path / f"run{n}")
        said = str(found.value).splitlines()[0]
        print(f"PLANTED {fault} / {check}: {said[:300]}")
        assert words in said, said


def test_every_fault_has_its_check():
    assert FAULTS and FOUND_BY.keys() <= FAULTS.keys()
    for fault, entry in FAULTS.items():
        checks = FOUND_BY.get(fault, [("keys", entry[3])])
        assert checks and all(check and words for check, words in checks), fault
