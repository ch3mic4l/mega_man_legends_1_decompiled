"""tools/pc/win/newstart20.py: finding Browse in a picture, reading a program's own texts, and the actions with a stand-in screen, each with what
stops it. The real launcher runs in package20.py's case `new` (docs/commands/release.md)."""
from pathlib import Path
import re
import struct
import subprocess
import sys
import zlib

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools/pc/win'), str(ROOT / 'tools/pc')]
import newstart20 as ns  # noqa: E402
import version20  # noqa: E402

LAUNCHER = (ROOT / 'src/pc/launcher/launcher.cpp').read_text()
SCRIPT = (ROOT / 'tools/pc/win/package20.ps1').read_text(encoding='ascii')
PAGE = (25, 31, 41)


def test_the_places_and_words_are_the_launchers():
    assert f'SDL_CreateWindow(title.c_str(), {ns.SIZE[0]}, {ns.SIZE[1]},' in LAUNCHER
    assert f'"{ns.VERIFIED}"' in LAUNCHER
    assert 'ImGui::Button("Start"' in LAUNCHER and 'FontSizeBase = 17' in LAUNCHER and 'WindowPadding = ImVec2(18, 14)' in LAUNCHER
    # Quit ends 18 from the right edge, Start stands left of it: each 5 letters' heights wide, 10 between them, 27 high, 14 from the bottom
    assert ns.START == (800 - 18 - 85 - 10 - 43, 660 - 14 - 14)


def test_windows_uses_the_same_places_and_words():
    size = 'x'.join(map(str, ns.SIZE))
    assert f"$size = '{size}'" in SCRIPT and f"$verified = '{ns.VERIFIED}'" in SCRIPT
    assert f'$y = {ns.BROWSE_TOP}; ' in SCRIPT and f'Click($w, {ns.START[0]}, {ns.START[1]})' in SCRIPT
    assert int(re.search(r'\$y \+= (\d+)', SCRIPT)[1]) < 27            # no step goes over the button
    ps_said = ', '.join("'" + s.replace("'", "''") + "'" for s in ns.SAID)
    assert f'$said = @({ps_said})' in SCRIPT
    assert 'foreach ($h in $said)' in SCRIPT and 'Said $s $h' in SCRIPT
    assert '; '.join(f'{k} = {v}' for k, v in ns.SECONDS.items()) in SCRIPT


@pytest.mark.parametrize('version', ['2.0', '2.0.1', '2.0-test5.3'])
def test_the_launchers_title_is_told_from_the_games(version):
    assert 'std::string(PC_APP_PREFIX " ") + pc_version()' in LAUNCHER
    windows = re.search(r"\$title = '\^(.*?)\$'", SCRIPT)[1]
    assert windows == ns.TITLE.pattern
    for commit in ('0123456789ab', '0123456789ab+dirty'):
        assert ns.TITLE.fullmatch(f'{version20.prefix(version)} {version} ({commit})')
    for other in (version20.title(version), f'{version20.prefix(version)} {version}', f'{version20.prefix(version)} (0123456789ab)'):
        assert not ns.TITLE.fullmatch(other)


def test_said_prefixes_match_game_config_and_folder_errors():
    cfg = (ROOT / 'src/pc/game/user_config.c').read_text()
    paths = (ROOT / 'src/pc/game/user_paths.c').read_text()
    sources = cfg + '\n' + paths
    for head in ns.SAID:
        assert f'"{head}' in sources, f'{head!r} not found in user_config.c or user_paths.c'
    for line in re.findall(r'snprintf\(err,\s*size,\s*"([^"]+)"', paths):
        assert any(line.startswith(head) for head in ns.SAID), f'uncollected folder error: {line!r}'
    for line in re.findall(r'snprintf\(err,\s*size,\s*"(cannot [^"]*config[^"]*)"', cfg):
        assert any(line.startswith(head) for head in ns.SAID), f'uncollected config error: {line!r}'


@pytest.mark.parametrize('rows, want', [
    ({(330, 357): ns.BUTTON}, 343), ({(330, 357): (45, 75, 121)}, 343),
    ({(300, 303): ns.BUTTON, (330, 357): ns.BUTTON}, 343),                # a thin line is no button
    ({}, None), ({(330, 340): ns.BUTTON}, None), ({(330, 357): (34, 55, 82)}, None),      # none, too thin, greyed out
    ({(100, 127): ns.BUTTON}, None)])                                       # above the page: the banner
def test_browse_is_found_by_its_colour(rows, want):
    got = ns.button_y(lambda y: next((c for (a, b), c in rows.items() if a <= y < b), PAGE))
    assert got == want


def test_the_picture_is_a_png():
    data = ns.png(2, 1, bytes([3, 2, 1, 0, 6, 5, 4, 0]))
    assert data[:8] == b'\x89PNG\r\n\x1a\n' and struct.unpack('>II', data[16:24]) == (2, 1)
    at = data.index(b'IDAT')
    assert zlib.decompress(data[at + 4:at + 4 + struct.unpack('>I', data[at - 4:at])[0]]) == b'\0\1\2\3\4\5\6'


def test_only_texts_the_program_made_are_read():
    program = (
        "import sys\n"
        "a = bytearray(b'cannot open ' + b'config /h: No error\\0')\n"
        "b = bytearray(b'cannot save ' + b'config /h: Permission denied\\0')\n"
        "c = bytearray(b'cannot create ' + b'player directory /h/mml-pc: Permission denied\\0')\n"
        "print(1, flush=True)\n"
        "sys.stdin.read()\n"
    )
    proc = subprocess.Popen([sys.executable, '-c', program], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    try:
        proc.stdout.readline()
        assert 'cannot open config /h: No error' in ns.texts(proc.pid, 'cannot open config ')
        assert 'cannot save config /h: Permission denied' in ns.texts(proc.pid, 'cannot save config ')
        assert 'cannot create player directory /h/mml-pc: Permission denied' in ns.texts(proc.pid, 'cannot create player directory ')
        assert ns.texts(proc.pid, 'no such text ' + 'anywhere') == [] or 'no such text' not in program
    finally:
        proc.communicate(b'', timeout=20)


class Proc:
    pid, returncode = 1, None

    def poll(self):
        return self.returncode


class Screen:
    """A launcher that behaves. BAD names what it does wrong."""

    def __init__(self, monkeypatch, bad='', known=False, deep=0):
        self.deep, self.pointer = deep, (0, 0)          # DEEP: so many times Up until the disc's folder is in the list
        self.bad, self.proc, self.chosen, self.game, self.closed, self.browsing, self.clicks, self.looks = bad, Proc(), known, False, [], False, [], 0
        monkeypatch.setattr(ns, 'texts', self.texts)
        now = [0.0]
        monkeypatch.setattr(ns.time, 'monotonic', lambda: now.__setitem__(0, now[0] + 0.5) or now[0])
        monkeypatch.setattr(ns.time, 'sleep', lambda s: now.__setitem__(0, now[0] + s))

    def texts(self, pid, head):
        if head == ns.VERIFIED:
            return [head] if self.chosen else []
        if head in ns.SAID:
            by_bad = {
                'refused': ('cannot open config ', 'cannot open config /h/config-2.0.ini: No error'),
                'save-refused': ('cannot save config ', 'cannot save config /h/config-2.0.ini: Permission denied'),
                'dir-refused': ('cannot create player directory ', 'cannot create player directory /h/mml-pc: Permission denied'),
                'folder-refused': ('cannot use the folder of ', 'cannot use the folder of /h/config-2.0.ini: Windows does not let the app look at it'),
            }
            want_head, msg = by_bad.get(self.bad, (None, None))
            return [msg] if head == want_head else []
        return ['CHD: /old: file not found'] if self.bad != 'silent' else []

    def windows(self):
        if self.bad == 'none' or self.closed:
            return []
        if self.bad == 'replaced' and self.looks < 1:           # SDL makes the window anew for its renderer
            self.looks += 1
            return [(6, 'Mega Man Legends 2.0 (0123456789ab)', (5, 6, 800, 660))]
        if self.game:
            return [(8, 'Mega Man Legends 2.0', (0, 0, 640, 480))]
        return [(7, 'Mega Man Legends 2.0 (0123456789ab)', (5, 6, 800, 700 if self.bad == 'size' else 660))]

    def picture(self, window, size):
        line = {True: bytes([*ns.BUTTON[::-1], 0]), False: bytes([*PAGE[::-1], 0])}
        rows = [line[330 <= y < 357 and self.bad != 'no-button'] for y in range(size[1])]
        if self.browsing:                                       # the row of Up; brighter while the pointer is on it, as Dear ImGui draws it
            rows[380:407] = [bytes([250, 150, 66, 0]) if 386 <= self.pointer[1] < 413 else line[True]] * 27
        return b''.join(row * size[0] for row in rows)

    def point(self, x, y):
        self.pointer = x, y

    def click(self, x, y):
        self.clicks.append((x, y))
        self.pointer = x, y
        if y == 6 + 343:
            self.browsing = True
        elif (x, y) == (5 + ns.START[0], 6 + ns.START[1]):
            if self.bad == 'dies':
                self.proc.returncode = 3
            self.game = self.chosen and self.bad not in ('refused', 'save-refused', 'dir-refused', 'folder-refused')
        elif self.browsing and 386 <= y < 413 and x < 300:
            self.deep -= 1
        elif self.browsing and self.deep == 0 and 420 <= y < 440 and self.bad != 'no-disc':
            self.chosen = True

    def close_window(self, window):
        self.closed.append(window)


def drive(monkeypatch, tmp_path, do, **kw):
    screen = Screen(monkeypatch, **kw)
    return ns.drive({'id': 'r', 'do': do}, screen.proc, screen, tmp_path, lambda p: '/root/' + p), screen


ALL = [{'do': 'launcher'}, {'do': 'browse', 'file': 'd/x.chd'}, {'do': 'start'}, {'do': 'close', 'after': 3}]


def test_a_person_gets_through(monkeypatch, tmp_path):
    got, screen = drive(monkeypatch, tmp_path, ALL)
    assert [x[0] for x in got['did']] == ['launcher', 'browse', 'start', 'close'] and not got['stuck'] and ns.TITLE.fullmatch(got['title'])
    assert got['chose'] == '/root/d/x.chd' and screen.closed == [8]
    assert {p.name for p in tmp_path.iterdir()} >= {'r-launcher.png', 'r-chosen.png', 'r-game.png'}


def test_up_is_found_again_after_a_click_on_it(monkeypatch, tmp_path):
    do = [{'do': 'launcher'}, {'do': 'browse', 'file': 'd/x.chd', 'up': 3}, {'do': 'start'}]
    got, screen = drive(monkeypatch, tmp_path, do, deep=3)
    assert not got['stuck'] and screen.deep == 0
    monkeypatch.setattr(Screen, 'point', lambda self, x, y: None)          # the pointer stays on the button, as in the first real run
    got, _ = drive(monkeypatch, tmp_path, do, deep=3)
    assert got['stuck'] == 'browse: no Up button in the picture'


def test_a_window_that_is_replaced_is_not_taken(monkeypatch, tmp_path):
    got, _ = drive(monkeypatch, tmp_path, ALL, bad='replaced')
    assert not got['stuck'] and [x[0] for x in got['did']] == ['launcher', 'browse', 'start', 'close']


def test_a_window_that_goes_away_before_the_click_is_told(monkeypatch, tmp_path):
    screen = Screen(monkeypatch, known=True)
    real = screen.texts
    monkeypatch.setattr(ns, 'texts', lambda pid, head: (screen.closed.append(7) if head == ns.VERIFIED else None) or real(pid, head))
    got = ns.drive({'id': 'r', 'do': [{'do': 'launcher'}, {'do': 'start'}]}, screen.proc, screen, tmp_path, str)
    assert "the launcher's window is gone" in got['stuck']


def test_a_known_disc_needs_no_choice(monkeypatch, tmp_path):
    got, _ = drive(monkeypatch, tmp_path, [{'do': 'launcher'}, {'do': 'read', 'head': 'CHD: '}, {'do': 'start'}], known=True)
    assert [x[0] for x in got['did']] == ['launcher', 'read', 'start'] and got['said'] == ['CHD: /old: file not found']


@pytest.mark.parametrize('bad, at, words', [
    ('none', 'launcher', 'not within'), ('size', 'launcher', 'its buttons lie elsewhere'), ('no-button', 'browse', 'no Browse button'),
    ('no-disc', 'browse', 'the disc is not verified'), ('refused', 'start', 'the launcher stays'),
    ('save-refused', 'start', 'the launcher stays'), ('dir-refused', 'start', 'the launcher stays'),
    ('folder-refused', 'start', 'the launcher stays'), ('dies', 'start', 'the program ended with 3')])
def test_each_thing_that_goes_wrong_stops_there(monkeypatch, tmp_path, bad, at, words):
    got, screen = drive(monkeypatch, tmp_path, ALL, bad=bad)
    assert got['stuck'].startswith(at + ': ') and words in got['stuck']
    assert at not in [x[0] for x in got['did']] and 'close' not in [x[0] for x in got['did']]
    expected_said = {
        'refused': ['cannot open config /h/config-2.0.ini: No error'],
        'save-refused': ['cannot save config /h/config-2.0.ini: Permission denied'],
        'dir-refused': ['cannot create player directory /h/mml-pc: Permission denied'],
        'folder-refused': ['cannot use the folder of /h/config-2.0.ini: Windows does not let the app look at it'],
    }
    if bad in expected_said:
        assert got['said'] == expected_said[bad] and screen.closed == [7]


def test_start_is_not_pressed_without_a_disc(monkeypatch, tmp_path):
    got, screen = drive(monkeypatch, tmp_path, [{'do': 'launcher'}, {'do': 'start'}])
    assert 'the disc is not verified' in got['stuck'] and not screen.clicks


def test_a_missing_text_and_an_unknown_action(monkeypatch, tmp_path):
    got, _ = drive(monkeypatch, tmp_path, [{'do': 'launcher'}, {'do': 'read', 'head': 'CHD: '}], bad='silent')
    assert "no text 'CHD: '" in got['stuck']
    with pytest.raises(KeyError):
        drive(monkeypatch, tmp_path, [{'do': 'dance'}])
