"""What the game's side of FSR 2.3 and 3.1 and the window's tell each other (src/pc/features/upscale/picture.c), without a card.
The running game is judged by tools/pc/upscale_play.py on a card.

The rules asked here, each worked out again in Python and tried in random orders too: a page shows the picture begun last BEFORE its last clear;
the size to enlarge to follows the window only when that has stood still, and never leaves what the card and the library can make; a failure is
said once and stays until it is taken back."""
import random
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/pc/features/upscale/picture.c"
STEADY = 10


def compiled(folder, source):
    out = folder / "picture"
    p = subprocess.run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-Iinclude", "-Isrc/pc/features/upscale", "tests/pc_upscale_picture.c",
                        str(source), "-o", str(out)], cwd=ROOT, capture_output=True, text=True)
    assert p.returncode == 0, p.stderr
    return out


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    return compiled(tmp_path_factory.mktemp("picture"), SOURCE)


def run(program, *words):
    p = subprocess.run([str(program), *words], capture_output=True, text=True, timeout=60)
    assert p.returncode == 0, p.stderr
    return p.stdout.splitlines(), p.stderr.splitlines()


def spoiled(folder, old, new):
    text = SOURCE.read_text()
    assert text.count(old) == 1, old
    path = folder / "picture.c"
    path.write_text(text.replace(old, new))
    return compiled(folder, path)


class Pages:
    """The rule in its own words: every page has a list of what was begun on it, with the clears so far; shown is the last one that a later clear confirmed."""

    def __init__(self):
        self.begun = {0: [], 1: []}

    def shown(self, page, clears):
        # a picture begun at count c is on the page while the count is c + 1; at c it still holds the one before it
        for at, serial, version, before in reversed(self.begun[page]):
            if clears == at + 1:
                return serial if version >= 0 else 0
            if clears == at:
                return before
            return 0
        return 0

    def begin(self, page, serial, clears, version):
        self.begun[page].append((clears, serial, version, self.shown(page, clears)))


def play(rng, length):
    pages, words, want, clears, serial = Pages(), [], [], [0, 0], 0
    page = 0
    for _ in range(length):
        if rng.random() < 0.9:
            page ^= 1           # the game flips; now and then it draws on the same page again
        serial += 1
        version = rng.choice((-1, 0, 1, 1, 1))
        pages.begin(page, serial, clears[page], version)
        words.append(f"begin:{page}:{serial}:{clears[page]}:{version}")
        if rng.random() < 0.9:
            clears[page] += 1   # a pass that draws nothing clears nothing
        for p in rng.sample((0, 1), 2):
            words.append(f"shown:{p}:{clears[p]}")
            want.append(f"shown {pages.shown(p, clears[p])}")
    return words, want


def test_a_page_shows_the_picture_its_last_clear_was_for(program, tmp_path):
    assert run(program, "shown:0:0", "begin:0:7:3:1", "shown:0:3", "shown:0:4", "shown:1:0", "begin:0:8:4:1", "shown:0:4", "shown:0:5", "forget", "shown:0:5")[0] == \
        ["shown 0", "shown 0", "shown 7", "shown 0", "shown 7", "shown 8", "shown 0"]
    seen = 0
    for seed in range(60):
        words, want = play(random.Random(seed), 60)
        assert run(program, *words)[0] == want, seed
        seen += sum(w != "shown 0" for w in want)
    assert seen > 2000
    # planted: the picture begun is taken for the one shown before the game cleared the page
    bad = spoiled(tmp_path, "    if (page[i].clears == clears) return;\n", "")
    words, want = play(random.Random(0), 60)
    assert run(bad, *words)[0] != want


def expected(windows, limit, drawn):
    """The size to enlarge to, by the rule in words: of the sizes the window had, the last that stood for STEADY pictures after its first, else the first one."""
    out = run_length = last = None
    for size in windows:
        if 0 in size:
            continue
        run_length = run_length + 1 if size == last else 0
        last = size
        if out is None or run_length >= STEADY:
            out = size
    return None if out is None else tuple(max(d, min(o, 8 * d, limit)) for o, d in zip(out, drawn))


def test_the_size_waits_for_the_window_and_stays_within_the_card(program, tmp_path):
    assert run(program, "output:640:480")[0] == ["output 0 0x0 0x0"]
    assert run(program, "window:1280:960:4096", "output:640:480", "window:0:0:4096", "output:640:480")[0] == ["output 1 640x480 1280x960"] * 2
    assert run(program, "window:300:200:4096", "output:640:480")[0] == ["output 1 640x480 640x480"]
    assert run(program, "window:9000:7000:8192", "output:640:480")[0] == ["output 1 640x480 5120x3840"]
    assert run(program, "window:9000:7000:4096", "output:1280:960")[0] == ["output 1 1280x960 4096x4096"]
    assert run(program, "window:640:480:1000", "output:1280:960")[0] == ["output 0 0x0 0x0"]
    asked = 0
    for seed in range(60):
        rng = random.Random(seed)
        limit, windows = rng.choice((2048, 4096, 16384)), []
        words, want = [], []
        for _ in range(12):
            size = rng.choice(((640, 480), (1280, 960), (1000, 300), (0, 0), (3840, 2160)))
            for _ in range(rng.choice((1, 3, STEADY, STEADY + 1, 30))):
                windows.append(size)
                words.append(f"window:{size[0]}:{size[1]}:{limit}")
            drawn = rng.choice(((640, 480), (960, 720), (1280, 960)))
            got = expected(windows, limit, drawn)
            words.append(f"output:{drawn[0]}:{drawn[1]}")
            want.append("output 0 0x0 0x0" if got is None else f"output 1 {drawn[0]}x{drawn[1]} {got[0]}x{got[1]}")
            asked += got is not None
        assert run(program, *words)[0] == want, seed
    assert asked > 500
    # planted: the size follows every size of a window that is being pulled
    bad = spoiled(tmp_path, "steady >= PC_UPSCALE_STEADY || out_w == 0", "1")
    assert run(bad, "window:640:480:4096", "window:1280:960:4096", "output:640:480")[0] == ["output 1 640x480 1280x960"]
    assert run(program, "window:640:480:4096", "window:1280:960:4096", "output:640:480")[0] == ["output 1 640x480 640x480"]


def test_a_failure_is_said_once_and_stays_until_it_is_taken_back(program):
    out, log = run(program, "failure", "want:0", "fail:no memory", "fail:another", "failure", "retry", "failure", "want:1", "fail:another", "failure")
    assert out == ["failure none", "failure no memory", "failure none", "failure another"]
    assert log == ["pc_game: FSR 2.3 stopped: no memory; the picture goes on without it", "pc_game: FSR 3.1 stopped: another; the picture goes on without it"]


def test_forgetting_takes_the_shift_away_too(program):
    assert run(program, "through", "went:1", "through", "forget", "through")[0] == ["through 0", "through 1", "through 0"]
