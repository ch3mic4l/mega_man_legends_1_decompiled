"""The options pages' model and drawing (src/pc/features/options/options_menu.c; docs/pc-options-pages.md): tests/pc_options_menu.c
runs them over the real option table, built as shipped and with every feature in the build. No disc and no built game needed."""
import re
import subprocess
import textwrap

import pytest

from test_option_table import ROWS, IN_USE, LOOK, HIGH, ROOT, UNLISTED, CROSSHAIR_OFF, MARK, menu_order

PAGES = ["Controls", "Graphics", "Game"]
KEYS = {n + 1: [key for key in menu_order() if key.split(".")[0] == page.lower() and ROWS[key][3] != UNLISTED] for n, page in enumerate(PAGES)}       # top to bottom
LINES = 9  # of 12 pixels in the list window, 108 pixels high (the game's own; `layout` in tests/pc_options_menu.c)


@pytest.fixture(scope="module")
def programs(tmp_path_factory):
    out = tmp_path_factory.mktemp("optionsmenu")
    for name, later, joined in (("shipped", 0, 1), ("all", 1, 1), ("before", 0, 0)):      # before: a program whose picture path takes no upscaler
        p = subprocess.run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", f"-DPC_OPTION_LATER={later}",
                            f"-DPC_FSR_JOINED={joined}", "-Iinclude", "-Isrc/pc/runtime", "tests/pc_options_menu.c", "src/pc/features/options/options_menu.c",
                            "src/pc/features/options/option_table.c", "src/pc/features/smooth_edges.c", "src/pc/features/overlay/overlay.c",
                            "src/pc/features/overlay/overlay_font.c", "-lm", "-o", str(out / name)], cwd=ROOT, capture_output=True, text=True)
        assert p.returncode == 0, p.stderr
    return out


def run(programs, *steps, build="shipped"):
    p = subprocess.run([programs / build, *steps], capture_output=True, text=True, timeout=60)
    assert p.returncode == 0, p.stderr
    return [line.split(" ", 1) for line in p.stdout.splitlines()]


def states(lines):
    return [tuple(rest.split(" ", 2)) for kind, rest in lines if kind == "state"]


def of(lines, wanted):
    return [rest for kind, rest in lines if kind == wanted]


def test_the_shoulder_buttons_turn_the_pages_round(programs):
    assert [s[0] for s in states(run(programs, "r2", "r2", "r2", "r2", "l2", "l2"))] == ["1", "2", "3", "0", "3", "2"]
    assert states(run(programs, "l2r2")) == [("0", "-", "-")]
    assert states(run(programs, "r2", "down", "open", "r2"))[-1][:2] == ("1", KEYS[1][0])       # a visit starts anew


def test_the_games_page_takes_no_other_button(programs):
    lines = run(programs, *"up down left right cross circle square triangle start l1 r1".split())
    assert set(states(lines)) == {("0", "-", "-")} and not of(lines, "cue") and not of(lines, "changed")


@pytest.mark.parametrize("page", [1, 2, 3])
def test_the_cursor_visits_every_row_and_wraps(programs, page):
    keys = KEYS[page]
    seen = states(run(programs, *["r2"] * page, *["down"] * len(keys), "up"))[page - 1:]
    assert [s[1] for s in seen] == [*keys, keys[0], keys[-1]]


def test_a_held_direction_repeats_like_the_games(programs):
    cues = of(run(programs, "r2", "r2", "down*20"), "cue")
    assert cues == ["0 change", "0 change", "0 move", "14 move", "16 move", "18 move"]


@pytest.mark.parametrize("build", ["shipped", "all"])
@pytest.mark.parametrize("key", [key for key in ROWS if ROWS[key][3] != UNLISTED])
def test_only_a_usable_row_changes_and_never_past_its_ends(programs, build, key):
    page = PAGES.index(ROWS[key][3]) + 1
    there = [*["r2"] * page, *["down"] * KEYS[page].index(key)]
    ready = ["set:controls.scheme=2.0", "set:graphics.renderer=high", "set:graphics.upscaler=fsr1"]
    if key in ("controls.scheme", "graphics.renderer", "graphics.upscaler"):
        ready = [r for r in ready if key not in r]
    if key == "graphics.upscaler_quality":
        ready.append("set:graphics.upscaler=fsr2.3")
    values = ROWS[key][0]
    names = [str(n) for n in range(1, 11)] if ".." in values else [] if values == "-" else values.split("|")
    usable = bool(names) and (build == "all" or key in IN_USE)
    right = run(programs, *ready, *there, *["left"] * 12, *["right"] * 12, build=build)
    seen = [s[2] for s in states(right)][len(there):]
    if not usable:
        assert len(set(seen)) == 1 and not of(right, "changed")
        return
    assert seen[11] == names[0] and seen[12:12 + len(names) - 1] == names[1:] and seen[-1] == names[-1]
    assert set(of(right, "changed")) == {key}
    round_trip = [s[2] for s in states(run(programs, *ready, *there, *["left"] * 12, *["cross"] * len(names), build=build))]
    assert round_trip[-len(names):] == [*names[1:], names[0]]           # Cross goes on to the next value and round


@pytest.mark.parametrize("build", ["shipped", "all"])
@pytest.mark.parametrize("page", [1, 2, 3])
def test_every_page_fits_its_windows(programs, build, page):
    seen = set()
    for n, key in enumerate(KEYS[page]):
        items = [i.split(" ", 6) for i in of(run(programs, *["r2"] * page, *["down"] * n, "draw", build=build), "item")]
        # Graphics has 8 window and heading items, 2 scroll boxes, 9 label/value pairs,
        # 3 extra toggle values, a cursor and up to 2 help lines. Game has the same 8, 7 labels each with
        # its two values (off, on), a cursor and up to 2 help lines. Controls has ten rows since Crosshair, so it moves on like Graphics:
        # the same 8, 2 scroll boxes, the nine rows from the top (26: three sliders of 4, two toggles of 3, four pairs), a cursor, and
        # on a crosshair row the sample (2 fields, the mark's 4 boxes) beside the one line that says why the row is dark.
        assert len(items) <= {1: 8 + 2 + 26 + 1 + 6 + 1, 2: 34, 3: 8 + 7 * 3 + 1 + 2}[page]
        assert [i[0] for i in items[:3]] == ["1", "1", "1"]             # the three windows, then what lies in them
        texts = [i[6] for i in items if i[0] == "0"]
        assert texts[0] == "Options" and texts[1:3] == [PAGES[page - 1], f"{page + 1}/4"]
        first = max(0, n + 1 - LINES)                                   # a longer page moves on with the cursor
        shown = KEYS[page][first:first + LINES]
        seen.update(ROWS[k][4] for k in shown)
        assert key in shown and [t for t in texts if t in [ROWS[k][4] for k in KEYS[page]]] == [ROWS[k][4] for k in shown]
        bar = [list(map(float, i[1:5])) for i in items if i[0] != "0" and float(i[1]) > 292.1]
        if len(KEYS[page]) > LINES:                                     # ... and a bar in the margin says where it is
            line = 108 / len(KEYS[page])
            assert bar == [pytest.approx(want, abs=.11) for want in ([294, 62, 1, 108], [294, 62 + first * line, 1, LINES * line])], items
        else:
            assert bar == []
        for kind, x, y, w, h, *_ in items[3:]:
            x, y, w, h = map(float, (x, y, w, h))
            if x > 292.1 and [x, y, w, h] in bar:
                continue
            assert x >= 27.9 and x + w <= 292.1, items
            assert any(top - .1 <= y and y + h <= top + height + .1 for top, height in ((32, 12), (62, 108), (188, 24))), items
        cursor = [i for i in items if i[6] == "cursor"]
        label = [i for i in items if i[6] == ROWS[key][4]]
        if key.startswith("controls.crosshair"):
            hints = [i for i in items if i[0] == "0" and float(i[2]) >= 188]
            assert [i[6] for i in hints] == ["Needs control scheme 2.0"]
            assert all(float(i[1]) + float(i[3]) < 244 for i in hints)
        assert len(cursor) == 1 and cursor[0][2] == label[0][2]
        assert label[0][5] == ("128" if build == "shipped" and (key not in IN_USE or key in (*LOOK, *HIGH, "graphics.upscaler_quality")) else "255") or build == "all"
    assert seen == {ROWS[k][4] for k in KEYS[page]}                      # no row that the cursor cannot bring into the window


def test_a_greyed_row_says_why(programs):
    later = KEYS[2].index("graphics.upscaler_quality")
    assert all(key in IN_USE for key in KEYS[1] + KEYS[2])      # every row's feature is in the build
    for steps, reason in ((["r2", *["down"] * later], "Not included in this build"), (["down"], "Needs control scheme 2.0"), ([], None), (["up"], None)):
        texts = [i.split(" ", 6)[6] for i in of(run(programs, "r2", *steps, "draw", build="before"), "item")]
        assert [t for t in texts if t.startswith(("Not included", "Needs"))] == ([reason] if reason else []), steps


HIDDEN = []      # rows of the table whose feature is in no build yet: none since fsrlive20a
NOT_JOINED = ["graphics.upscaler_quality"]      # what the build "before" leaves out
NO_RENDERER = ["graphics.renderer", "graphics.resolution", "graphics.smooth_edges", "graphics.frame_rate", "graphics.steady_models"]      # and gone in a program built without it


@pytest.mark.parametrize("build", ["shipped", "all", "before"])
@pytest.mark.parametrize("page", [1, 2, 3])
def test_a_player_never_meets_a_row_whose_feature_is_not_in_the_build(programs, build, page):
    """The cursor goes once round the page. A row a player can wake (control scheme 2.0) stays, greyed and with its reason: for the player who
    chose scheme 1.0. A new player has scheme 2.0 (scheme-default), so none of their rows says it."""
    hidden = NOT_JOINED if build == "before" else HIDDEN
    want = [key for key in KEYS[page] if key not in hidden]
    seen = states(run(programs, "player", *["r2"] * page, *["down"] * len(want), "up", build=build))[page - 1:]
    assert [s[1] for s in seen] == [*want, want[0], want[-1]]
    for n, key in enumerate(want):
        texts = [i.split(" ", 6)[6] for i in of(run(programs, "player", *["r2"] * page, *["down"] * n, "draw", build=build), "item")]
        assert not [t for t in texts if t.startswith("Not included")], key
        if build != "all":
            assert not {ROWS[k][4] for k in hidden} & set(texts), key
            assert "Needs control scheme 2.0" not in texts, key
            old = [i.split(" ", 6)[6] for i in of(run(programs, "player", "set:controls.scheme=1.0", *["r2"] * page, *["down"] * n, "draw", build=build), "item")]
            assert ("Needs control scheme 2.0" in old) == (key in LOOK), key
            assert not [t for t in old if t.startswith("Not included")] and not {ROWS[k][4] for k in hidden} & set(old), key


def test_a_player_never_meets_the_renderers_rows_in_a_program_built_without_it(programs):
    """`norenderer`: the Renderer row's check says "Not included in this build" for every value, as renderer_opt.c does without Vulkan."""
    def page(*steps):
        want = [key for key in KEYS[2] if key not in (HIDDEN + NO_RENDERER if "norenderer" in steps else HIDDEN)]
        seen = [s[1] for s in states(run(programs, "player", *steps, "r2", "r2", *["down"] * 2 * len(KEYS[2])))[1:]]
        texts = {t for n in range(len(want)) for t in
                 (i.split(" ", 6)[6] for i in of(run(programs, "player", *steps, "r2", "r2", *["down"] * n, "draw"), "item"))}
        return want, seen[:len(want)], seen[len(want):2 * len(want)], texts
    want, first, again, texts = page("norenderer")
    assert first == again == want and len(want) == len(KEYS[2]) - 5 and not {t for t in texts if t.startswith("Not included")}
    assert not {ROWS[k][4] for k in NO_RENDERER} & texts and "Upscaler" in texts
    want, first, again, texts = page()
    assert first == again == want and set(NO_RENDERER) < set(want) and {ROWS[k][4] for k in NO_RENDERER} < texts
    assert not {t for t in texts if t.startswith("Not included")}
    # a developer run of the same program keeps every row, greyed with the reason
    lines = run(programs, "norenderer", "r2", "r2", *["down"] * KEYS[2].index("graphics.renderer"), "draw")
    assert states(lines)[-1][1] == "graphics.renderer" and "Not included in this build" in [i.split(" ", 6)[6] for i in of(lines, "item")]


def test_a_player_sees_unavailable_versions_but_cannot_choose_them(programs):
    there = [*["r2"] * 2, *["down"] * [k for k in KEYS[2] if k not in HIDDEN].index("graphics.upscaler")]
    walk = lambda *steps, build="before": [s[2] for s in states(run(programs, "player", *steps, build=build))][-6:]
    for renderer, why in (("original", "Needs the High resolution renderer"), ("high", "Not included in this build")):
        page = run(programs, "player", "set:graphics.renderer="+renderer, *there, "draw", build="before")
        assert [i.split(" ", 6)[5:] for i in of(page, "item") if "FSR " in i] == [
            ["128", "FSR 2.3/3.1: "+why]]
    assert walk(*there, *["right"] * 3, *["cross"] * 3) == ["fsr1", "fsr1", "fsr1", "off", "fsr1", "off"]
    assert walk("set:graphics.upscaler=fsr3.1", *there, *["right"] * 4, "left", "left") == ["fsr3.1"] * 4 + ["fsr1", "off"]      # chosen in another build
    there = [*["r2"] * 2, *["down"] * KEYS[2].index("graphics.upscaler")]
    for build in ("all", "shipped"):
        assert walk("set:graphics.renderer=high", *there, *["right"] * 3, *["cross"] * 3, build=build) == ["fsr1", "fsr2.3", "fsr3.1", "off", "fsr1", "fsr2.3"]


def test_sixty_and_the_temporal_versions_in_the_menu(programs):
    """Neither can be chosen over the other, by a direction or by Cross, and the help window says why in the game's font."""
    high = "set:graphics.renderer=high"
    at = lambda key: ["r2", "r2", *["down"] * KEYS[2].index(key)]
    def page(*steps):
        lines = run(programs, "player", high, *steps, "draw")
        return [s[2] for s in states(lines)], [i.split(" ", 6)[6] for i in of(lines, "item") if i.startswith("0 ") and float(i.split(" ")[2]) >= 187.9]
    for version in ("fsr2.3", "fsr3.1"):
        seen, help_text = page(f"set:graphics.upscaler={version}", *at("graphics.frame_rate"), "right", "right", "cross", "cross", "left")
        assert seen[-5:] == ["30"] * 5 and help_text[-1] == "FSR 2.3 and 3.1 work at 30 FPS"
        seen, help_text = page("set:graphics.frame_rate=60", f"set:graphics.upscaler={version}", *at("graphics.upscaler"))
        assert seen[-1] == version and help_text[-1] == "FSR 2.3/3.1: Works at 30 FPS"
    seen, help_text = page("set:graphics.frame_rate=60", *at("graphics.upscaler"), *["right"] * 3, *["cross"] * 2)
    assert seen[-5:] == ["fsr1", "fsr1", "fsr1", "off", "fsr1"] and help_text[-1] == "FSR 2.3/3.1: Works at 30 FPS"
    seen, help_text = page("set:graphics.upscaler=fsr1", *at("graphics.frame_rate"), "right", "left", "cross", "cross")
    assert seen[-4:] == ["60", "30", "60", "30"] and not any("work at 30" in t for t in help_text)


def test_key_bindings_is_a_row_in_use_that_waits_for_its_page(programs):
    """The row is live and says what it is for. Its page is the game's to give (options_screen.c): without one, Cross does nothing."""
    lines = run(programs, "r2", "up", "cross", "left", "right", "draw")
    assert set(states(lines)[1:]) == {("1", "controls.bindings", "-")} and not of(lines, "changed")       # [0]: the page turn, on its first row
    assert of(lines, "cue") == ["0 change", "0 move"]          # the page turn and the cursor, nothing after them
    assert "Change keys, mouse and controller buttons. Works at once." in " ".join(i.split(" ", 6)[6] for i in of(lines, "item"))     # on two lines


LINE_CHARS = 34     # "Draws the scene larger and shrinks" fills a line of the help window in the game's own font (a page of the game, m7-smoothtip20a)


def lines_of(text):
    """The lines draw_help makes of a text at LINE_CHARS letters a line (the made-up font here is narrower than the game's)."""
    return textwrap.wrap(text, LINE_CHARS, break_long_words=False, break_on_hyphens=False)


def test_every_help_text_fits_its_two_lines():
    """The window has two lines and draw_help leaves out what is past them: the last word of Smooth edges' text was once lost."""
    texts = [t for f in ("options/option_table.c", "smooth_edges.c", "renderer_opt.c", "render_scale.c", "steady_models.c") for t in
             re.findall(r'(?:\.help = |, |[?:] |return |trouble = )"([A-Z0-9][^"\n]* [^"\n]* [^"\n]*)"', (ROOT / "src/pc/features" / f).read_text())]
    assert len(texts) >= 21 and any(t.startswith("The graphics device stopped") for t in texts) and any("graphics memory" in t for t in texts) and any("jagged" in t for t in texts) and any(t.startswith("Only up to 4") for t in texts), texts
    assert not [t for t in texts if len(lines_of(t)) > 2]
    assert len(lines_of("Draws the scene larger and shrinks it. Up to 4 times the original resolution.")) == 3     # what the game cut


@pytest.mark.parametrize("value,help_text", [
    ("off", "Enlarges the picture with clean edges. Works at once."),
    ("fsr1", "Clean edges when the picture is enlarged. Works at once."),
    ("fsr2.3", "Enlarges the picture with clean edges. Works at once."),
    ("fsr3.1", "Enlarges the picture with clean edges. Works at once."),
])
@pytest.mark.parametrize("build,mode,reason", [
    ("before", "probe:-1", "FSR 2.3/3.1: Needs depth and motion data"),
    ("before", "", "FSR 2.3/3.1: Not included in this build"),
    ("before", "norenderer", "FSR 2.3/3.1: Not included in this build"),
    ("before", "probe:0", "FSR 2.3: unsupported GPU, 3.1: needs depth/motion"),
    ("before", "probe:1", "FSR 2.3: needs depth/motion, 3.1: unsupported GPU"),
    ("all", "probe:1", "FSR 3.1: Not supported by this graphics card"),
    ("all", "probe:0", "FSR 2.3: Not supported by this graphics card"),
    ("shipped", "probe:1", "FSR 3.1: Not supported by this graphics card"),
    ("shipped", "probe:0", "FSR 2.3: Not supported by this graphics card"),
])
def test_upscaler_help(programs, build, mode, reason, value, help_text):
    hidden = NO_RENDERER if mode == "norenderer" else []
    rows = [k for k in KEYS[2] if k not in hidden and (build != "before" or k not in NOT_JOINED)]
    steps = [mode] if mode else []
    lines = run(programs, "player", *steps, "set:graphics.renderer=high", "set:graphics.upscaler=" + value,
                "r2", "r2", *["down"] * rows.index("graphics.upscaler"), "draw", build=build)
    items = [i.split(" ", 6) for i in of(lines, "item")]
    help_items = [i for i in items if i[0] == "0" and float(i[2]) >= 187.9]
    assert [(i[6], i[5]) for i in help_items] == [(help_text, "255"), (reason, "128")]
    for y, item in zip((188, 200), help_items):
        x, top, width, height = map(float, item[1:5])
        assert x >= 27.9 and x + width <= 292.1 and y <= top <= y + 0.1 and 0 < height <= 12


def help_shown(programs, key, *steps):
    """The help window's text with the cursor on the row, in the build that has every feature."""
    page = PAGES.index(ROWS[key][3]) + 1
    items = [i.split(" ", 6) for i in of(run(programs, *steps, *["r2"] * page, *["down"] * KEYS[page].index(key), "draw", build="all"), "item")]
    return " ".join(i[6] for i in items if i[0] == "0" and float(i[2]) >= 187.9)


WORKS = {"now": "Works at once.", "on close": "Works when you leave Options.", "restart": "Works at the next start.", "next load": "Works from the next load."}
CROSSHAIR_CHARS = 27        # the sample of the crosshair takes the end of the window


@pytest.mark.parametrize("key", [key for key in ROWS if ROWS[key][3] != UNLISTED])
def test_every_row_and_value_says_what_it_does_and_when(programs, key):
    ready = ["set:controls.scheme=2.0", "set:graphics.renderer=high", "set:graphics.upscaler=fsr1"]
    if key == "graphics.upscaler_quality":
        ready.append("set:graphics.upscaler=fsr3.1")
    choice = "|" in ROWS[key][0]
    said = [help_shown(programs, key, *ready, *([f"set:{key}={v}"] if choice else [])) for v in ROWS[key][0].split("|")]
    for text in said:
        assert text.endswith(" " + WORKS[ROWS[key][5]]), text
        assert len(text) > len(WORKS[ROWS[key][5]]) + 10, text          # and something before it
        assert "crosshair" not in key or len(textwrap.wrap(text, CROSSHAIR_CHARS)) <= 2, text


def smooth_page(programs, *steps, build="all"):
    """(help text, brightness of the word On) with the cursor on Smooth edges."""
    there = [*["r2"] * 2, *["down"] * KEYS[2].index("graphics.smooth_edges")]
    items = [i.split(" ", 6) for i in of(run(programs, *steps, *there, "draw", build=build), "item")]
    y = next(i[2] for i in items if i[6] == "Smooth edges")
    return " ".join(i[6] for i in items if i[0] == "0" and float(i[2]) >= 187.9), next(i[5] for i in items if i[6] == "On" and i[2] == y)


@pytest.mark.parametrize("scale", range(1, 9))
def test_smooth_edges_says_what_it_does_at_every_scale(programs, scale):
    high = [f"scale:{scale}", "set:graphics.renderer=high"]
    offer = "Softens jagged edges. Works at once."
    assert smooth_page(programs, *high) == (offer, "128")
    said, on = smooth_page(programs, *high, "set:graphics.smooth_edges=on")
    assert said == (offer if scale <= 4 else "Only up to 4 times the original resolution")
    assert on == ("255" if scale <= 4 else "128")
    for build in ("all", "shipped"):
        assert smooth_page(programs, f"scale:{scale}", build=build)[0] == "Needs the High resolution renderer"


def test_the_games_page_only_gets_its_place(programs):
    assert [i.split(" ", 6)[6] for i in of(run(programs, "draw"), "item")] == ["L2", "General", "1/4", "R2"]


@pytest.mark.parametrize("page", [0, 1, 2, 3])
def test_the_place_keeps_clear_of_the_heading(programs, page):
    """The game's own "Options" lies from x 132 to 184 (tests/test_options_screen.py looks at the real one)."""
    items = [i.split(" ", 6) for i in of(run(programs, *["r2"] * page, "draw"), "item")]
    place = [i for i in items if i[0] != "1" and float(i[2]) < 50 and i[6] != "Options"]
    assert len(place) == 4 and all(float(x) + float(w) <= 130 or float(x) >= 186 for _, x, _, w, *_ in place), place


def test_the_play_timer_is_a_row_of_no_page(programs):
    """Seven rows on the Game page, Play timer not among them, whoever runs the program and whatever the option says."""
    assert len(KEYS[3]) == 7 and "game.play_timer" not in KEYS[3] and "controls.crosshair" in KEYS[1] and len(KEYS[1]) == 10
    for steps in ([], ["player"], ["set:game.play_timer=on"], ["player", "set:game.play_timer=off"]):
        for build in ("shipped", "all"):
            seen = [s[1] for s in states(run(programs, *steps, "r2", "r2", "r2", *["down"] * 8, build=build))[2:]]
            assert seen == [*KEYS[3], KEYS[3][0], KEYS[3][1]], (steps, build, seen)
            for n in range(7):
                texts = [i.split(" ", 6)[6] for i in of(run(programs, *steps, "r2", "r2", "r2", *["down"] * n, "draw", build=build), "item")]
                assert not [t for t in texts if "timer" in t.lower() or "play time" in t.lower()], (steps, n, texts)


def sample_marks(items):
    """The items of the aiming mark in the help window's sample: a faded mark is one mask (kind 5), an opaque one four boxes over the two
    24 by 24 fields (pc_overlay_cross). The fields themselves are not the mark."""
    return [i for i in items if i[0] == "5" or (i[0] == "2" and float(i[2]) >= 188 and (i[3], i[4]) != ("24.0", "24.0"))]


def test_crosshair_off_greys_its_three_rows_and_takes_the_mark_from_the_sample(programs):
    """Scheme 2.0: with Crosshair off the three rows are dark, cannot be changed and say why; the sample keeps its two fields and has no mark.
    The Crosshair row itself stays bright and brings the mark back at once. Under scheme 1.0 all four say the scheme and the sample has the default mark, as before, whatever Crosshair is stored as."""
    at = KEYS[1].index("controls.crosshair")
    assert KEYS[1][at:at + 4] == ["controls.crosshair", *MARK]
    for off in (False, True):
        ready = ["set:controls.scheme=2.0", *(["set:controls.crosshair=off"] if off else [])]
        for n, key in enumerate(KEYS[1][at:at + 4]):
            lines = run(programs, *ready, "r2", *["down"] * (at + n), "left", "right", "draw")
            items = [i.split(" ", 6) for i in of(lines, "item")]
            label, = [i for i in items if i[6] == ROWS[key][4]]
            hints = [i[6] for i in items if i[0] == "0" and float(i[2]) >= 188]
            marks = sample_marks(items)
            if key == "controls.crosshair":         # left, right: off, on
                assert label[5] == "255" and of(lines, "changed") == ([key] if off else [key, key]) and len(marks) == 4 and CROSSHAIR_OFF not in hints, (off, items)
            else:
                assert (label[5], hints == [CROSSHAIR_OFF], len(marks), bool(of(lines, "changed"))) == (("128", True, 0, False) if off else ("255", False, 4, True)), (off, key, items)
            assert [(i[3], i[4], i[5]) for i in items if i[0] == "2" and float(i[2]) >= 188][:2] == [("24.0", "24.0", "32"), ("24.0", "24.0", "224")]   # the sample's dark and bright fields
    lines = run(programs, "set:controls.scheme=2.0", "r2", *["down"] * at, "left", "draw")      # switched off on the page: at once
    assert not sample_marks([i.split(" ", 6) for i in of(lines, "item")]) and of(lines, "changed") == ["controls.crosshair"]
    for opacity, kinds in (("100", ["2"] * 4), ("50", ["5"])):        # both forms of a mark are counted, and with it off neither is drawn
        on, off = ([i.split(" ", 6) for i in of(run(programs, "set:controls.scheme=2.0", f"set:controls.crosshair_opacity={opacity}", *more, "r2", *["down"] * at, "draw"), "item")]
                   for more in ([], ["set:controls.crosshair=off"]))
        assert [i[0] for i in sample_marks(on)] == kinds and not sample_marks(off), (opacity, on, off)
    lines = run(programs, "set:controls.scheme=2.0", "r2", *["down"] * at, "left", "down", "draw")
    assert CROSSHAIR_OFF in [i.split(" ", 6)[6] for i in of(lines, "item")]
    for key in ["controls.crosshair", *MARK]:      # scheme 1.0: the scheme's reason, whatever Crosshair says
        for ready in ([], ["set:controls.crosshair=off"]):
            items = [i.split(" ", 6) for i in of(run(programs, "set:controls.scheme=1.0", *ready, "r2", *["down"] * KEYS[1].index(key), "draw"), "item")]
            assert [i[6] for i in items if i[0] == "0" and float(i[2]) >= 188] == ["Needs control scheme 2.0"], (key, ready)
            # the sample is as the three rows had it before there was a Crosshair row: under 1.0 it shows the default mark (a greyed row reads
            # as its `off`, which is On for Crosshair), whatever the file says; play under 1.0 has no mark at all (crosshair.c)
            assert [i[0] for i in sample_marks(items)] == ["2"] * 4, (key, ready, items)


def test_sample_only_on_crosshair_rows(programs):
    for index in range(10):
        lines = run(programs, "set:controls.scheme=2.0", "set:controls.crosshair_size=10",
                    "set:controls.crosshair_opacity=50", "r2", *(["down"] * index), "draw")
        items = [i.split(" ", 6) for i in of(lines, "item")]
        assert "50%" in [i[6] for i in items]
        patch = [(i[0], *map(float, i[1:5]), i[5]) for i in items if i[0] != "0" and float(i[2]) >= 188]
        assert patch == ([("2", 244, 188, 24, 24, "32"), ("2", 268, 188, 24, 24, "224"),
                          ("5", 256.5, 188.5, 23, 23, "255")] if index in (4, 5, 6, 7) else [])


@pytest.mark.parametrize("height", [240, 300, 480, 720, 1080, 1200, 1440, 2160])
def test_crosshair_shapes(programs, height):
    assert of(run(programs, f"shapes:{height}"), "shapes") == [str(height)]


def test_crosshair_pixels(programs):
    def compare(args, radius, color, alpha):
        data, = of(run(programs, "set:controls.scheme=2.0", *args, "pixels"), "pixels")
        pixels = bytes.fromhex(data)
        assert len(pixels) == 25 * 25 * 4
        for i in range(625):
            a, b = sorted((abs(i % 25 - 12), abs(i // 25 - 12)))
            expected = (0, 0, 0, 0)
            if a <= 1 and b <= radius:
                expected = (0, 0, 0, alpha)
            if a == 0 and b < radius:
                expected = (*(int((c * alpha + 127) // 255) for c in color), alpha)
            got = tuple(pixels[i * 4:i * 4 + 4])
            assert got == expected, (args, i % 25, i // 25, got, expected)

    compare([], 5, (255, 255, 255), 255)  # join's 11x3 and 9x1 bars, both directions
    for size in range(1, 11):
        for opacity in range(10, 101, 10):
            compare([f"set:controls.crosshair_size={size}", f"set:controls.crosshair_opacity={opacity}"],
                    size + 1, (255, 255, 255), (opacity * 255 + 50) // 100)
    for name, rgb in zip("white red orange yellow green cyan blue pink".split(),
                         (0xffffff, 0xff3030, 0xff9000, 0xfff000, 0x30ff40, 0x00ffff, 0x4070ff, 0xff70c0), strict=True):
        compare(["set:controls.crosshair_color=" + name], 5, rgb.to_bytes(3, "big"), 255)


def test_overlay_anchors(programs):
    assert of(run(programs, "anchors"), "anchors") == ["5"]
