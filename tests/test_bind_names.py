"""Every name the Key bindings page can show stands there whole, and a key or a mouse input has one name wherever the game names it
(docs/pc-options-pages.md, "Key bindings": "Names").

The list of names is not the program's: the keys are SDL's own table of scancode names (its source, bin/sdl3-src), less the three keys
the page refuses, written down here; the mouse's inputs and a controller's buttons are written down here too. Each is given to a row by
the settings file, sixteen at a time, and read from what the page draws (tests/pc_options_live.c, a mark's `drawn` and `high`) with the
cursor on its cell: the cell's text and the help line. The text boxes' names are what the font layer holds for them (the mark's `keys`).
Needs `make pc` and the disc.

PLANTED: FAULTS, each in a copy of one source linked in place of the real one; the check that is there for it must fail."""
import random
import re
import types
from pathlib import Path

import pytest

import test_bindings_page as page
from test_bindings_page import ROOT, down, in_scheme, played
from test_options_live import original

pytestmark = page.pytestmark

SMALLEST = 8.0      # the least height of letters made smaller to fit, in the game's pixels (two thirds of a line; the document's figure)
PICTURE = (320, 240)     # the game's picture, in its own pixels: the page is drawn in these at every window size
CUT_SIGN = ".."     # ends a text whose end is left out (the same document)
TIGHT_ROOM = 46     # the ink the narrowest strip of a text line holds (docs/design-2.0/glyphs.md, "Width available per strip": 48 less its edges)
SDL_NAMES = ROOT / "bin/sdl3-src/src/events/SDL_keymap.c"
REFUSED = {41: "Escape", 68: "F11", 158: "Return"}      # opens the menu; full screen; the second Return key, which no settings file can name
ROWS = "up down left right cross circle square triangle l1 r1 l2 r2 start select l3 r3".split()     # the page's rows from the top, as the settings file names them
LABELS = "Up Down Left Right Cross Circle Square Triangle L1 R1 L2 R2 Start Select L3 R3".split()
MOUSE = {"left": "Left click", "middle": "Middle click", "right": "Right click", "x1": "Side 1", "x2": "Side 2",
         **{f"button{n}": f"Mouse {n}" for n in range(6, 33)}, "wheel_up": "Wheel up", "wheel_down": "Wheel down"}
# a controller's inputs as the settings file names them, and what the page shows for each by the option Button pictures (docs/playing.md);
# `#` is one of the game's four pictures
PAD = "a b x y back guide start leftstick rightstick leftshoulder rightshoulder dpup dpdown dpleft dpright misc1 paddle1 paddle2 paddle3 paddle4 " \
      "touchpad misc2 misc3 misc4 misc5 misc6 left_trigger right_trigger".split()
COMMON = "Guide L3 R3 Up Down Left Right Misc1 Paddle1 Paddle2 Paddle3 Paddle4 Touchpad Misc2 Misc3 Misc4 Misc5 Misc6".split()
PAD_SHOWN = {"shapes": ["#", "#", "#", "#", "Select", COMMON[0], "Start", *COMMON[1:3], "L1", "R1", *COMMON[3:], "L2", "R2"],
             "ybax": ["A", "B", "X", "Y", "View", COMMON[0], "Menu", *COMMON[1:3], "LB", "RB", *COMMON[3:], "LT", "RT"],
             "xaby": ["B", "A", "Y", "X", "-", COMMON[0], "+", *COMMON[1:3], "L", "R", *COMMON[3:], "ZL", "ZR"]}
# names a player knows, written down: the whole one and the one for a narrow place (the text boxes' since 2.0-test4)
KNOWN = {"Left Shift": ("Left Shift", "L Shift"), "Right Shift": ("Right Shift", "R Shift"), "Return": ("Enter", "Enter"),
         "Keypad Enter": ("Keypad Enter", "KP Enter"), "Space": ("Space", "Space"), "Backspace": ("Backspace", "Bksp"),
         "left": ("Left click", "L-click"), "middle": ("Middle click", "Mid-click"), "right": ("Right click", "R-click"),
         "x1": ("Side 1", "Side 1"), "button9": ("Mouse 9", "Mouse 9"), "wheel_up": ("Wheel up", "Whl up"), "wheel_down": ("Wheel down", "Whl down")}
KNOWN_TIGHT = {"wheel_up": "Whl up", "wheel_down": "Whl dn", "left": "LMB", "Left Shift": "LShft", "Keypad 00": "K00"}
# the legends printed on keys that are the beginning of the key's name: the only brief names that may be one (any other is a cut)
LEGENDS = {"Insert": "Ins", "Delete": "Del", "CapsLock": "Caps", "Application": "App"}

FAULTS = {      # name: (file, the line as it is, the line with the fault): page.build plants them
    "a brief name too long for any column": (page.INPUT, '{"Backspace","Bksp"},', '{"Backspace","Backspace is the key over Enter"},'),
    "a name too wide is cut, not made smaller": (page.PAGE, "        size = LINE * room / natural;\n        if (size < SMALLEST) size = SMALLEST;\n", ""),
    # no name of the list comes near the least height, so the fault has a name that does: two files
    "letters smaller than the least": (page.INPUT, '{"Backspace","Bksp"},', '{"Backspace","Backspace is the key over Enter"},',
                                       (page.PAGE, "        if (size < SMALLEST) size = SMALLEST;\n", "")),
    # Start's two names make its row two lines high: counted in rows, the list would end a row early with the cursor below it
    "the cursor on Reset all loses the last row": (page.PAGE, "    if (page.top > last_top) page.top = last_top;", "    if (page.top > rows - shown) page.top = rows - shown;"),
    "the list's columns end right of its window": (page.PAGE, "right = (float)(list->x + list->w), need", "right = (float)(list->x + list->w) + 60.0f, need"),
    "two inputs with one brief name": (page.INPUT, '{"", "L-click", "Mid-click", "R-click", "Side 1", "Side 2"}', '{"", "L-click", "Mid-click", "L-click", "Side 1", "Side 2"}'),
    "the text boxes have another brief name": ("src/pc/features/input/glyph_input.c", 'snprintf(g->compact, sizeof(g->compact), "%s", n.brief);',
                                               'snprintf(g->compact, sizeof(g->compact), "%s", n.tight);'),
    "the page has the old mouse names": (page.MODEL, 'snprintf(out, size, "%s", input == PC_BIND_NONE ? "" : brief ? names.brief : names.whole);',
                                         'snprintf(out, size, "%s", input == PC_BIND_NONE ? "" : column == PC_BIND_MOUSE && input == 1 ? "Left button" : brief ? names.brief : names.whole);'),
}
FAULTS["a controller button without its written name"] = (
    page.MODEL, '    else snprintf(out, size, "%s", name);\n    if (size > 0) out[0] = (char)toupper((unsigned char)out[0]);\n',
    '    else snprintf(out, size, "%s", name);\n')
# the Keyboard column 40 pixels and its gap left of its place: its cells stand in the labels
FAULTS["a column begins in its neighbour"] = (page.PAGE, "    x[0] = (float)list->x + label + GAP;", "    x[0] = (float)list->x + label - 40.0f;")


# --- the list, by rules that are not the program's ---

def sdl_keys():
    """{scancode: name} of SDL's own table: every entry with a name."""
    text = SDL_NAMES.read_text()
    table = text[text.index("SDL_scancode_names[SDL_SCANCODE_COUNT] ="):]
    table = table[:table.index("};")]
    return {int(m[1]): m[2].replace('\\"', '"').replace("\\\\", "\\") for m in re.finditer(r'/\* (\d+) \*/ "((?:[^"\\]|\\.)*)"', table)}


def whole_key(name):
    return "Enter" if name == "Return" else name      # the page's name for the Return key (the document)


def keys():
    """The keys a player can bind: [(settings name, whole name)], in SDL's order."""
    return [(name, whole_key(name)) for code, name in sorted(sdl_keys().items()) if code not in REFUSED]


def chunks(names, size=len(ROWS)):
    """All of them, sixteen to a run: the last run takes the last sixteen, so that no row is left with a default another row's new input takes."""
    assert len(names) >= size
    return [names[i:i + size] if i + size <= len(names) else names[-size:] for i in range(0, len(names), size)]


def test_the_list_is_every_key_of_sdl_and_the_written_inputs():
    table = sdl_keys()
    assert all(table.get(code) == name for code, name in REFUSED.items()), {code: table.get(code) for code in REFUSED}
    assert (len(table), len(keys()), len(MOUSE), len(PAD)) == (246, 243, 34, 28)
    assert all(len(shown) == len(PAD) for shown in PAD_SHOWN.values())
    assert [len(c) for c in chunks(keys())] == [16] * 16 and {n for c in chunks(keys()) for n in c} == set(keys())
    assert [len(c) for c in chunks(list(MOUSE))] == [16] * 3 and {n for c in chunks(list(MOUSE)) for n in c} == set(MOUSE)


# --- reading a run ---

def marks(run):
    """{mark: (things, heights, keys)} from the run's own lines: a name may hold `]` or `|`, which the other tests' reading parts a line at.
    things: [(x, y, width, text)]; keys: the text boxes' [(whole, brief, tight)] of the eight buttons, or []."""
    out = {}
    for m in re.finditer(r"^mark (\S+) .* drawn=\[(.*)\] high=\[([^\]]*)\] keys=\[(.*)\]$", run.live.text, re.M):
        things = [(int(x), int(y), int(w), t) for x, y, w, t in re.findall(r"(-?\d+);(-?\d+);(\d+);(.*?)\|(?=-?\d+;-?\d+;\d+;|$)", m[2])]
        high = [float(h) for h in m[3].split("|") if h]
        assert len(things) == len(high), f"{run.name} {m[1]}: {len(things)} drawn things, {len(high)} heights"
        out[m[1]] = (things, high, [tuple(k.split("\x1f")) for k in m[4].split("\x02") if k])
    return out


def cell(things, high, label, column):
    """(the text of the row's cell in the column the cursor is in, its least height, the help's texts). The cursor's picture stands a letter
    cell left of the cell's text; the cell's second line stands under its first. The help window is everything below the list's last line."""
    heads = {t: x for x, _, _, t in things if t in ("Keyboard", "Mouse", "Controller")}
    lines = sorted({yy for x, yy, _, t in things if t in LABELS + ["OK"] and x < heads["Keyboard"] - 12})      # the rows in sight, by their labels
    rows = [yy for x, yy, _, t in things if t == label and x < heads["Keyboard"] - 12]
    assert len(rows) == 1, f"no row {label} in sight: {[t for _, _, _, t in things]}"
    y = rows[0]
    cursor = [x for x, yy, w, t in things if t == "#" and yy == y and x >= heads["Keyboard"] and w == 12]
    assert cursor, f"the cursor is not in the row {label}: {things}"
    left = min(cursor)
    below = min([yy for yy in lines if yy > y] + [min(yy for _, yy, _, t in things if t == "Reset all")])
    mine = [(yy, x, t, h) for (x, yy, w, t), h in zip(things, high) if y <= yy < below and x > left and (column > 0 or x < heads["Mouse"])]
    if column == 1:     # the mouse's cell ends where the controller's cursor place begins: every cell of that column begins one cell right of it
        # (smaller letters stand lower in their line: a text of a line is any that begins within it)
        last = [[x for x, yy, _, t in things if line <= yy < line + 12 and x >= heads["Controller"]] for line in lines if line != y]
        firsts = [min(xs) for xs in last if xs]
        assert firsts, f"no other row shows where the Controller column begins: {things}"
        edge = max(set(firsts), key=firsts.count) - 12
        mine = [m for m in mine if m[1] < edge]
    assert mine, f"the cell of {label} shows nothing: {things}"
    text = " ".join("".join(t for yy, x, t, h in sorted(mine) if (yy - y) // 12 == n) for n in sorted({(yy - y) // 12 for yy, *_ in mine}))
    help_top = max(yy for _, yy, _, t in things if t == "Back")
    return text, min(h for *_, h in mine), [t for x, yy, w, t in things if yy > help_top]


def pad_cell(things, label):
    """The text of the row's cell in the Controller column, whatever column the cursor is in: every text of the row's lines that begins at
    or right of that column's head (a row is known by its label LEFT of the Keyboard column: a button's name may be a row's label)."""
    heads = {t: x for x, _, _, t in things if t in ("Keyboard", "Mouse", "Controller")}
    assert len(heads) == 3, f"the three heads are not in sight: {things}"
    lines = sorted({yy for x, yy, _, t in things if t in LABELS + ["OK"] and x < heads["Keyboard"] - 12})
    rows = [yy for x, yy, _, t in things if t == label and x < heads["Keyboard"] - 12]
    assert len(rows) == 1, f"no row {label} in sight: {[t for _, _, _, t in things]}"
    below = min([yy for yy in lines if yy > rows[0]] + [min(yy for _, yy, _, t in things if t == "Reset all")])
    return "".join(t for yy, x, t in sorted((yy, x, t) for x, yy, _, t in things if rows[0] <= yy < below and x >= heads["Controller"]))


def check_pad(run, buttons, layout, where):
    """Each of the sixteen rows, in the picture with the cursor in that row, shows its controller button by the written name of the picture
    style (PAD_SHOWN), whole and alone in its cell. `buttons`: {row: button}. {row: the cell's text}."""
    wide, seen, shown = dict(zip(PAD, PAD_SHOWN[layout])), marks(run), {}
    assert set(buttons) == set(ROWS), f"{where}: no button written for the rows {sorted(set(ROWS) - set(buttons))}"
    for n, (row, label) in enumerate(zip(ROWS, LABELS)):
        assert f"r{n}" in seen, f"{where}: the run never came to row {n + 1}"
        shown[row] = pad_cell(seen[f"r{n}"][0], label)
        assert shown[row] == wide[buttons[row]], \
            f"{where}: the controller column of row {label} shows `{shown[row]}`, not `{wide[buttons[row]]}` ({buttons[row]}): {seen[f'r{n}'][0]}"
    return shown


def settings(section, names):
    return original.CONFIG + f"[{section}]\n" + "".join(f"{row}={name}\n" for row, name in zip(ROWS, names))


def apart(things, high, where):
    """No two drawn things share a pixel: the rule of the page test's nothing_runs_into_its_neighbour (two pixels of slack: places and sizes
    are rounded apart), on marks()' reading, which parts no name at its `]` or `|`: so no picture is left out. A picture with nothing in it,
    or a thing without a width or a height, would pass unseen, so it fails."""
    boxes = sorted(zip(things, high))
    assert boxes, f"{where}: nothing is drawn"
    assert all(w > 0 and h > 0 for (_, _, w, _), h in boxes), f"{where}: a drawn thing has no width or height: {boxes}"
    for i, ((x, y, w, text), h) in enumerate(boxes):
        for (x2, y2, _, text2), h2 in boxes[i + 1:]:
            assert not (y2 < y + h - 1 and y < y2 + h2 - 1 and x2 < x + w - 2), \
                f"{where}: `{text}` at {x},{y} ({w} wide, {h} high) and `{text2}` at {x2},{y2} run into each other"


def shown_rows(game, home, name, section, names, *options, pad=False, scheme="1.0", more=""):
    """One run: sixteen inputs given to the sixteen rows by the settings file, the page opened at the title, the cursor on each row in turn in
    the inputs' column. [(input, cell text, least height, help texts, every text of that picture)]. `pad`: the keys are all changed, so
    the way to the page is a controller's. `more`: other sections of the settings file."""
    column = ("keyboard", "mouse", "gamepad").index(section)
    ini = home / "config/mml-pc/config-2.0.ini"
    ini.parent.mkdir(parents=True, exist_ok=True)
    ini.write_text(settings(section, names) + more)
    script = ("*pad .20 " if pad else "") + in_scheme(page.TITLE + page.HELD_OPEN, scheme) + "Right " * column + ".6 =r0 " \
        + "".join(f"{in_scheme('Down', scheme)} .6 =r{n} " for n in range(1, len(ROWS)))
    run = played(game, home, name, script, "--option", f"controls.scheme={scheme}", *options)
    seen = marks(run)
    out = []
    for n, (label, given) in enumerate(zip(LABELS, names)):
        assert f"r{n}" in seen, f"{name}: the run never came to row {n + 1} (exit {run.live.code}):\n{run.trail()}\n{run.live.errors[-600:]}"
        things, high = seen[f"r{n}"][:2]
        assert all(h >= SMALLEST - 0.05 for h in high), f"{name} {label}: letters {min(high)} high, lower than the least ({SMALLEST}): {things}"
        outside = [(x, y, w, t) for (x, y, w, t), h in zip(things, high) if x < 0 or y < 0 or x + w > PICTURE[0] or y + h > PICTURE[1]]
        assert not outside, f"{name} {label}: drawn outside the picture of {PICTURE}: {outside}"
        cut = [t for _, _, _, t in things if t.endswith(CUT_SIGN)]
        assert not cut, f"{name} {label}: a text is cut: {cut}"
        apart(things, high, f"{name} {label}")
        out.append((given, *cell(things, high, label, column), [t for *_, t in things]))
    assert run.live.code == 0, f"{name}: exit {run.live.code}\n{run.live.errors[-600:]}"
    return out, run


def forms(run):
    """{(column, settings name): (whole, brief, tight, the tight one's width)} of every key and mouse input, as the program's own list has
    them (`*names`: the names the text boxes are made of)."""
    out = {}
    for line in run.live.text.splitlines():
        f = line.split("\x1f")
        if f[0] == "name" and len(f) == 11 and f[1] in ("0", "1") and not f[4]:
            out[int(f[1]), f[3]] = (f[6], f[8], f[10], float(f[9]))
    return out


def check_names(rows, want, where, known=KNOWN):
    """Each cell shows its input's whole name; or another text, and then the help has the whole one and the text is no beginning of it
    (a cut). {input: the cell's text}. `known`: the texts a player knows an input by (none: the reading of no_double alone)."""
    shown = {}
    for given, text, _, help_texts, _ in rows:
        whole = want[given]
        if text != whole:
            assert text not in ("", "-") and (not whole.startswith(text) or LEGENDS.get(given) == text), f"{where}: {given} shows `{text}`, a cut of `{whole}`"
            assert any(whole in t for t in help_texts), f"{where}: {given} shows `{text}` and the help has not the whole name `{whole}`: {help_texts}"
        if given in known:
            assert text in known[given], f"{where}: {given} shows `{text}`, a player knows it as {known[given]}"
        shown[given] = text
    return shown


def no_double(shown, where):
    """No two inputs with one name."""
    by_name = {}
    for given, text in shown.items():
        by_name.setdefault(text, []).append(given)
    double = {text: given for text, given in by_name.items() if len(given) > 1}
    assert not double, f"{where}: one name for two inputs: {double}"


@pytest.fixture(scope="module")
def game(tmp_path_factory):
    return page.build(tmp_path_factory.mktemp("bindnames"))


# --- the checks ---

def all_keys(game, folder):
    want, shown = dict(keys()), {}
    for n, chunk in enumerate(chunks(keys())):
        rows, _ = shown_rows(game, folder / f"keys{n}", f"keys {n}", "keyboard", [name for name, _ in chunk], pad=True)
        shown.update(check_names(rows, want, f"keys {n}"))
    assert set(shown) == set(want), sorted(set(want) - set(shown))
    return shown


def all_mouse(game, folder, known=KNOWN):
    shown = {}
    for n, chunk in enumerate(chunks(list(MOUSE))):
        rows, _ = shown_rows(game, folder / f"mouse{n}", f"mouse {n}", "mouse", chunk)
        shown.update(check_names(rows, MOUSE, f"mouse {n}", known))
    assert set(shown) == set(MOUSE), sorted(set(MOUSE) - set(shown))
    return shown


def test_every_key_and_mouse_input_is_shown_whole_and_none_has_anothers_name(game, tmp_path):
    shown = {**{("key", k): v for k, v in all_keys(game, tmp_path).items()}, **{("mouse", k): v for k, v in all_mouse(game, tmp_path).items()}}
    assert len(shown) == 243 + 34
    no_double(shown, "the page")
    print(f"NAMES {len(shown)} shown whole; by another text than the whole name: {sorted(v for (kind, k), v in shown.items() if v != dict(keys()).get(k, MOUSE.get(k)))}")


@pytest.mark.parametrize("layout", ["shapes", "ybax", "xaby"])
def test_every_controller_button_is_shown_whole_in_each_picture_style(game, tmp_path, layout):
    want = dict(zip(PAD, PAD_SHOWN[layout]))
    shown = {}
    for n, chunk in enumerate(chunks(PAD)):
        rows, _ = shown_rows(game, tmp_path / f"pad{n}", f"pad {layout} {n}", "gamepad", chunk, "--option", f"controls.button_pictures={layout}")
        for given, text, *_ in rows:
            assert text == want[given], f"pad {layout} {n}: {given} shows `{text}`, the document has `{want[given]}`"
            shown[given] = text
    assert set(shown) == set(PAD)
    no_double({k: v for k, v in shown.items() if v != "#"}, f"the controller's names ({layout})")


ON_PAGE = page.HELD_OPEN + "*names .6 =page " + down(4) + ".6 =cross " + down(1) + ".6 =circle " + down(1) + ".6 =square " + down(1) + ".6 =triangle " \
    + down(1) + ".6 =l1 " + down(1) + ".6 =r1 " + down(1) + ".6 =l2 " + down(1) + ".6 =r2 Right .6 =r2mouse " + "Up .6 =l2mouse " + "Up Up Up Up .6 =squaremouse"
FONT_ORDER = ["circle", "triangle", "cross", "square", "l1", "l2", "r1", "r2"]     # the game's eight button pictures (its font page)
DEFAULT_KEYS = {"1.0": {"circle": "X", "triangle": "S", "cross": "Z", "square": "A", "l1": "Q", "l2": "1", "r1": "W", "r2": "2"},      # docs/playing.md
                "2.0": {"circle": "Left Shift", "triangle": "E", "cross": "Space", "square": "F", "l1": "3", "l2": "Q", "r1": "4", "r2": "2"}}


def one_name(game, folder, scheme):
    """A new game to its first text box, the START menu, its Options and the page, by the scheme's default keys. The names the text boxes
    hold for the eight buttons are the page's: the whole one the cell's or the help's, the brief one the cell's where it is not the whole."""
    way = page.START if scheme == "1.0" else page.TITLE      # the scripts' way through a new game is written for 1.0's keys
    run = played(game, folder / "home", f"one name {scheme}", in_scheme(way + ON_PAGE, scheme), "--option", f"controls.scheme={scheme}")
    seen, listed = marks(run), forms(run)
    assert len(listed) == 243 + 34, f"the program lists {len(listed)} keys and mouse inputs that can be bound, the written list has {243 + 34}"
    places = ("read", "m0", "page") if scheme == "1.0" else ("page",)      # a text box, the START menu, the page
    for mark in places:
        assert mark in seen and len(seen[mark][2]) == 8, f"one name {scheme}: at `{mark}` the text boxes hold no key names: {seen.get(mark, [None] * 3)[2]}\n{run.trail()}"
    boxes = dict(zip(FONT_ORDER, seen[places[0]][2]))
    assert all(seen[mark][2] == seen[places[0]][2] for mark in places), "the names of the text boxes changed between the box, START and the page"
    for button, key in DEFAULT_KEYS[scheme].items():
        whole, brief, tight = boxes[button]
        things, high = seen[button][:2]
        text, _, help_texts = cell(things, high, LABELS[ROWS.index(button)], 0)
        assert whole == whole_key(key), f"{scheme}: the text boxes call {button}'s key `{whole}`, the document `{whole_key(key)}`"
        assert (whole, brief, tight) == listed[0, key][:3], f"{scheme} {button}: the text boxes have {(whole, brief, tight)}, the list {listed[0, key][:3]}"
        assert text in (whole, brief), f"{scheme} {button}: the page shows `{text}`, the text boxes `{whole}` or `{brief}`"
        assert text == whole or any(whole in t for t in help_texts), f"{scheme} {button}: the page shows `{text}` and its help has not `{whole}`: {help_texts}"
    if scheme == "2.0":     # the mouse: the left click is Square, the right one L2 and R2
        for mark, label, name in (("squaremouse", "Square", "left"), ("l2mouse", "L2", "right"), ("r2mouse", "R2", "right")):
            things, high = seen[mark][:2]
            text, _, help_texts = cell(things, high, label, 1)
            assert text in listed[1, name][:2] and text in KNOWN[name], f"2.0 {label}: the page shows `{text}`, the text boxes {listed[1, name][:2]}, a player knows {KNOWN[name]}"
            assert text == MOUSE[name] or any(MOUSE[name] in t for t in help_texts), f"2.0 {label}: the page shows `{text}` and its help has not `{MOUSE[name]}`: {help_texts}"
    # every form of every input, the list the text boxes are made of: none doubled, the known ones as written, and the tight one fits its strip
    for n, form in enumerate(("whole", "brief", "tight")):
        no_double({k: v[n] for k, v in listed.items()}, f"the {form} names")
    for name, (whole, brief) in KNOWN.items():
        column = 1 if name in MOUSE else 0
        assert listed[column, name][:2] == (whole, brief), f"{name}: the list has {listed[column, name][:2]}, a player knows {(whole, brief)}"
    for name, tight in KNOWN_TIGHT.items():
        assert listed[1 if name in MOUSE else 0, name][2] == tight, f"{name}: the tight name is `{listed[1 if name in MOUSE else 0, name][2]}`, written down `{tight}`"
    wide = {k: v for k, v in listed.items() if v[3] > TIGHT_ROOM}
    assert not wide, f"tight names wider than the narrowest strip ({TIGHT_ROOM}): a text line with one of them would show no key names at all: {wide}"
    assert run.live.code == 0
    return run


@pytest.mark.parametrize("scheme", ["1.0", "2.0"])
def test_a_button_has_one_name_in_the_text_boxes_start_and_the_page(game, tmp_path, scheme):
    one_name(game, tmp_path, scheme)


# --- PLANTED ---

def planted(tmp_path_factory, fault, check, words):
    entry = FAULTS[fault]
    bad = page.build(tmp_path_factory.mktemp("fault"), entry[:3], *entry[3:])
    with pytest.raises(AssertionError, match=words) as found:
        check(bad, tmp_path_factory.mktemp("run"))
    print(f"PLANTED {fault}: {str(found.value).splitlines()[0][:300]}")


def backspace_run(game, folder):
    """The run of all_keys that has Backspace, alone."""
    chunk = next(c for c in chunks(keys()) if ("Backspace", "Backspace") in c)
    rows, _ = shown_rows(game, folder / "keys", "keys", "keyboard", [name for name, _ in chunk], pad=True)
    check_names(rows, dict(keys()), "keys")


def longest_run(game, folder):
    """The sixteen keys with the longest names, of which not all can stand at the line's size in any column."""
    longest = sorted(keys(), key=lambda k: -len(k[1]))[:len(ROWS)]
    rows, _ = shown_rows(game, folder / "keys", "longest", "keyboard", [name for name, _ in longest], pad=True)
    check_names(rows, dict(keys()), "longest")
    return rows


def bars_run(game, folder):
    """Sixteen keys, first those whose shown name holds `]` or `|`: the pictures the page test's reading cannot part into their things."""
    bars = [k for k in keys() if "]" in k[1] or "|" in k[1]]
    assert len(bars) >= 2, f"SDL's table has {bars} with `]` or `|` in the name: the run would not be of such pictures"
    rest = [k for k in keys() if k not in bars][:len(ROWS) - len(bars)]
    rows, _ = shown_rows(game, folder / "keys", "bars", "keyboard", [name for name, _ in bars + rest], pad=True)
    shown = check_names(rows, dict(keys()), "bars")
    assert all(any(c in shown[name] for c in "]|") for name, _ in bars), f"bars: the names are shown without their `]` or `|`: {shown}"
    print(f"BARS {[(name, shown[name]) for name, _ in bars]}")


WAY = {"start": "start", "up": "dpup", "down": "dpdown", "right": "dpright", "cross": "a", "r2": "right_trigger"}     # the controller's way to the page


def any_three(seed):
    """Sixteen keys, sixteen mouse inputs and ten controller buttons by the seed, the controller's among them always one of the widest names:
    all three columns hold new names at once. The six rows the way to the page is walked by keep their controller buttons."""
    rng = random.Random(seed)
    free = [b for b in PAD if b not in WAY.values()]
    buttons = rng.sample(free, len(ROWS) - len(WAY))
    if not any(b.startswith(("paddle", "touchpad")) for b in buttons):
        buttons[0] = "touchpad"
    rows = [r for r in ROWS if r not in WAY]
    return (rng.sample([name for name, _ in keys()], len(ROWS)), rng.sample(list(MOUSE), len(ROWS)), dict(zip(rows, buttons)),
            ("shapes", "ybax", "xaby")[seed % 3])


def three(game, folder, seed, keys_column=None):
    """One run of any_three(seed), the cursor in the Keyboard column (`keys_column`; by default in the odd seeds) or the Mouse column: that
    column's cells by check_names, the Controller column's sixteen cells by check_pad in the same pictures."""
    key_names, mouse_names, buttons, layout = any_three(seed)
    keys_column = bool(seed % 2) if keys_column is None else keys_column
    pad = "[gamepad]\n" + "".join(f"{row}={button}\n" for row, button in buttons.items())
    if keys_column:
        more = "[mouse]\n" + "".join(f"{row}={name}\n" for row, name in zip(ROWS, mouse_names)) + pad
        rows, run = shown_rows(game, folder, f"three {seed}", "keyboard", key_names, "--option", f"controls.button_pictures={layout}", pad=True, more=more)
        shown = check_names(rows, dict(keys()), f"three {seed}")
    else:
        more = "[keyboard]\n" + "".join(f"{row}={name}\n" for row, name in zip(ROWS, key_names)) + pad
        rows, run = shown_rows(game, folder, f"three {seed}", "mouse", mouse_names, "--option", f"controls.button_pictures={layout}", pad=True, more=more)
        shown = check_names(rows, MOUSE, f"three {seed}")
    no_double(shown, f"three {seed}")
    cells = check_pad(run, {**WAY, **buttons}, layout, f"three {seed}")
    print(f"THREE {seed} ({layout}, {'keys' if keys_column else 'mouse'}): least letters {min(r[2] for r in rows)}, cells {[r[1] for r in rows]}, "
          f"controller {[cells[row] for row in ROWS]}")


@pytest.mark.parametrize("seed", [1, 2, 3, 4, 5, 6])
def test_any_names_in_all_three_columns_at_once_are_whole_and_in_the_picture(game, tmp_path, seed):
    """The reviewer's question, tried: new names in the three columns together, where the room is least. The keys' cells are read in the
    odd seeds, the mouse's in the even ones, the controller's sixteen in every one; the reading of every picture (no cut, no letters
    under the least, nothing outside the picture or in its neighbour) is shown_rows' own."""
    three(game, tmp_path, seed)


def test_any_three_is_the_same_by_its_seed_and_takes_no_button_of_the_way():
    assert any_three(3) == any_three(3) and any_three(3)[:2] != any_three(4)[:2]
    for seed in range(1, 7):
        key_names, mouse_names, buttons, layout = any_three(seed)
        assert len(set(key_names)) == len(set(mouse_names)) == 16 and len(set(buttons.values())) == 10
        assert not set(buttons) & set(WAY) and not set(buttons.values()) & set(WAY.values())
        assert any(b.startswith(("paddle", "touchpad")) for b in buttons.values())


def test_the_longest_names_are_all_whole(game, tmp_path):
    rows = longest_run(game, tmp_path)
    print(f"LONGEST: {[(given, text, high) for given, text, high, *_ in rows]}")


CHECKS = [
    ("a brief name too long for any column", backspace_run, "a text is cut"),
    ("a name too wide is cut, not made smaller", lambda game, folder: longest_run(game, folder), "a text is cut"),
    ("letters smaller than the least", backspace_run, "lower than the least"),
    ("the cursor on Reset all loses the last row", lambda game, folder: page.check_ok_key(game, folder), "no row OK in sight"),
    ("the list's columns end right of its window", backspace_run, "drawn outside the picture"),
    ("two inputs with one brief name", lambda game, folder: no_double(all_mouse(game, folder, known={}), "the page"), "one name for two inputs"),
    ("the text boxes have another brief name", lambda game, folder: one_name(game, folder, "2.0"), "the text boxes have"),
    ("the page has the old mouse names", lambda game, folder: all_mouse(game, folder), "left shows `Left button`"),
    ("a controller button without its written name", lambda game, folder: three(game, folder, 3), "the controller column of row"),
    ("a column begins in its neighbour", bars_run, "run into each other"),
]


def test_every_fault_has_its_check():
    assert FAULTS and {fault for fault, _, _ in CHECKS} == FAULTS.keys()
    for fault, check, words in CHECKS:
        assert callable(check) and words, fault


@pytest.mark.parametrize("fault, check, words", CHECKS)
def test_planted_faults_are_found(tmp_path_factory, fault, check, words):
    planted(tmp_path_factory, fault, check, words)


def test_names_with_a_bracket_or_a_bar_are_in_pictures_whose_neighbours_are_looked_at(game, tmp_path):
    bars_run(game, tmp_path)


def test_the_readings_fail_on_their_nearest_wrong_texts():
    """PLANTED in the readings themselves, without the program."""
    # a run's line (its form copied from a real one) with names that hold `|` and `]`: each thing is read whole, and one in its neighbour is found
    line = "mark r0 pass=625 overlay=[1/17|] drawn=[28;62;16;Up|93;62;12;#|105;62;28;KP |||140;62;8;]|183;62;8;-|40;158;60;Reset all|] " \
           "high=[12.0|12.0|12.0|12.0|12.0|12.0|] keys=[]"
    things, high, _ = marks(types.SimpleNamespace(name="x", live=types.SimpleNamespace(text=line)))["r0"]
    assert things == [(28, 62, 16, "Up"), (93, 62, 12, "#"), (105, 62, 28, "KP ||"), (140, 62, 8, "]"), (183, 62, 8, "-"), (40, 158, 60, "Reset all")]
    apart(things, high, "x")
    for wrong, words in (((105, 62, 40, "KP ||"), "`KP \\|\\|` at 105,62 .* and `]` at 140,62 run into each other"), ((105, 62, 0, "KP ||"), "no width or height")):
        with pytest.raises(AssertionError, match=words):
            apart([wrong if t[3] == "KP ||" else t for t in things], high, "x")
    with pytest.raises(AssertionError, match="nothing is drawn"):
        apart([], [], "x")
    help_texts = ["Left Shift", "Default: ", "X"]
    assert check_names([("Left Shift", "L Shift", 12.0, help_texts, [])], {"Left Shift": "Left Shift"}, "x") == {"Left Shift": "L Shift"}
    for text, texts, words in (("Left S", help_texts, "a cut of"), ("L Shift", ["Default: ", "X"], "the help has not"), ("-", help_texts, "a cut of"),
                               ("LShft", help_texts, "a player knows it as")):
        with pytest.raises(AssertionError, match=words):
            check_names([("Left Shift", text, 12.0, texts, [])], {"Left Shift": "Left Shift"}, "x")
    # a key's legend may begin its name; one letter more or less of it, or the same letters for another key, is a cut
    assert check_names([("Insert", "Ins", 12.0, ["Insert"], [])], {"Insert": "Insert"}, "x") == {"Insert": "Ins"}
    for given, text in (("Insert", "Inse"), ("Insert", "In"), ("Delete", "Dele"), ("Backspace", "Back")):
        with pytest.raises(AssertionError, match="a cut of"):
            check_names([(given, text, 12.0, [given], [])], {given: given}, "x")
    with pytest.raises(AssertionError, match="one name for two inputs"):
        no_double({"left": "L-click", "right": "L-click", "middle": "Mid-click"}, "x")
    things = [(100, 38, 61, "Keyboard"), (170, 38, 40, "Mouse"), (225, 38, 67, "Controller"), (28, 62, 16, "Up"), (100, 62, 12, "#"), (112, 62, 43, "Enter,"),
              (112, 74, 62, "KP Enter"), (182, 62, 8, "-"), (248, 62, 16, "Up"), (28, 86, 36, "Down"), (112, 90, 30, "Wide"), (182, 86, 8, "-"), (248, 86, 36, "Down"),
              (40, 160, 60, "Reset all"), (182, 160, 30, "Back"), (28, 190, 140, "Enter, Keypad Enter")]
    high = [12.0] * 10 + [8.0] + [12.0] * 5
    assert cell(things, high, "Up", 0) == ("Enter, KP Enter", 12.0, ["Enter, Keypad Enter"])
    lower = [(100, 38, 61, "Keyboard"), (170, 38, 40, "Mouse"), (225, 38, 67, "Controller"), (28, 62, 16, "Up"), (112, 62, 8, "-"), (170, 62, 12, "#"),
             (182, 62, 50, "Mouse 32"), (248, 62, 16, "Up"), (28, 74, 36, "Down"), (112, 74, 8, "-"), (182, 74, 8, "-"), (248, 77, 30, "Paddle1"),
             (40, 160, 60, "Reset all"), (182, 160, 30, "Back"), (28, 190, 50, "Mouse 32")]
    assert cell(lower, [12.0] * 11 + [9.0] + [12.0] * 3, "Up", 1) == ("Mouse 32", 12.0, ["Mouse 32"])
    # the controller's cell: a button's name that is another row's label (`Up`, `L1`) names no row, and a cell is its own row's only
    assert (pad_cell(lower, "Up"), pad_cell(lower, "Down")) == ("Up", "Paddle1")
    named = [(100, 38, 61, "Keyboard"), (170, 38, 40, "Mouse"), (225, 38, 67, "Controller"), (28, 62, 16, "Up"), (112, 62, 8, "-"), (182, 62, 8, "-"),
             (248, 62, 16, "L1"), (28, 74, 36, "Down"), (112, 74, 8, "-"), (182, 74, 8, "-"), (236, 74, 12, "#"), (40, 160, 60, "Reset all"), (182, 160, 30, "Back")]
    assert (pad_cell(named, "Up"), pad_cell(named, "Down")) == ("L1", "#")
    with pytest.raises(AssertionError, match="no row L1 in sight"):
        pad_cell(named, "L1")
