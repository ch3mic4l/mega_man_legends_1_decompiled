#!/usr/bin/env python3
"""A person at the launcher of the published Linux program (m7-newstart20a): the hidden screen's own mouse, pictures of the window, and the
texts the program has made. package20.py's case `new` uses it; package20.ps1 does the same on Windows, with the same actions:

  {'do': 'launcher'}               the launcher's window is open (its title holds the version; the game's does not)
  {'do': 'browse', 'file': PATH, 'up': N}
                                   press Browse and choose the disc. Linux: there is no system file picker in a job, so the launcher's own
                                   list opens, in the settings folder or, without one, where the program was started. Up is pressed N times;
                                   then the first row has to be the disc or the folder that holds only the disc
  {'do': 'read', 'head': TEXT}     the program has made a text that begins so; its whole text is kept
  {'do': 'start'}                  press Start; the launcher's window has to close
  {'do': 'close', 'after': S}      the game's window is open for S seconds; then close it with its X

The first action that fails ends the list: the picture and the launcher's own error text are kept and the window is closed.
The X11 protocol is spoken directly (the job image has no X client for Python); the XTEST extension makes real input events."""
import re
import socket
import struct
import time
import zlib

SIZE = (800, 660)               # src/pc/launcher/launcher.cpp, SDL_CreateWindow
BUTTON = (42, 78, 124)          # Dear ImGui's dark button on the launcher's page colour (style_for_scale)
BROWSE_X, BROWSE_TOP = 221, 275  # inside the left edge of Browse, left of its letters; below the banner
ASIDE = (790, 285)              # nothing lies there: a button under the pointer has another colour
START = (644, 632)              # the middle of Start: 5 letters' width of 17, beside Quit
SECONDS = {'launcher': 40, 'browse': 20, 'read': 10, 'start': 10, 'close': 40}
TITLE = re.compile(r'.+ 2\.\S+ \([0-9a-f]{12}(\+dirty)?\)')      # version20.py: prefix, version, commit; the game's title has no commit
SAID = (
    'cannot open config ',
    'cannot save config ',
    'cannot write config ',
    'cannot read config ',
    'cannot resolve config ',
    'cannot create player directory ',
    'cannot use the folder of ',
    'the player path is too long',
    "the app's own folder for settings and memory cards is not known",
    'player paths need absolute HOME',
    'the player card path is too long',
)
VERIFIED = 'Mega Man Legends (USA) disc verified.'


class Stuck(Exception):
    """The program did not do what the action needs."""


def button_y(row_of, height=SIZE[1], top=BROWSE_TOP):
    """The middle of the first button in a column of pixels: ROW_OF(y) is the (r, g, b) at BROWSE_X. None without one."""
    run = 0
    for y in range(top, height):
        if all(abs(a - b) <= 6 for a, b in zip(row_of(y), BUTTON)):
            run += 1
        elif run >= 18:
            return y - run // 2 - 1
        else:
            run = 0
    return None


def png(width, height, bgrx):
    rows = bytearray()
    for y in range(height):
        line = bgrx[y * width * 4:(y + 1) * width * 4]
        rgb = bytearray(width * 3)
        rgb[0::3], rgb[1::3], rgb[2::3] = line[2::4], line[1::4], line[0::4]
        rows += b'\0' + rgb

    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0)) +
            chunk(b'IDAT', zlib.compress(bytes(rows), 6)) + chunk(b'IEND', b''))


class Screen:
    """One connection to an X server on this machine."""

    def __init__(self, display):
        self.sock = socket.socket(socket.AF_UNIX)
        self.sock.settimeout(20)
        self.sock.connect(f"/tmp/.X11-unix/X{display.lstrip(':')}")
        self.sock.sendall(struct.pack('<BxHHHHxx', ord('l'), 11, 0, 0, 0))
        ok, words = struct.unpack('<BxxxxxH', self.read(8))
        body = self.read(words * 4)
        if ok != 1:
            raise OSError(f'the X server refuses: {body[:100]!r}')
        vendor, formats = struct.unpack_from('<H', body, 16)[0], body[21]
        self.root, = struct.unpack_from('<I', body, 32 + (vendor + 3 & ~3) + 8 * formats)
        name = b'XTEST'
        got = self.ask(98, 0, struct.pack('<Hxx', len(name)) + name)
        if not got[8]:
            raise OSError('the X server has no XTEST')
        self.xtest = got[9]

    def close(self):
        self.sock.close()

    def read(self, n):
        out = bytearray()
        while len(out) < n:
            part = self.sock.recv(n - len(out))
            if not part:
                raise OSError('the X server closed the connection')
            out += part
        return bytes(out)

    def send(self, opcode, data, body):
        body += bytes(-len(body) % 4)
        self.sock.sendall(struct.pack('<BBH', opcode, data, 1 + len(body) // 4) + body)

    def ask(self, opcode, data, body):
        """The reply; None when the server answers with an error (the window has just gone)."""
        self.send(opcode, data, body)
        while True:
            head = self.read(32)
            if head[0] == 1:
                return head + self.read(struct.unpack_from('<I', head, 4)[0] * 4)
            if head[0] == 0:
                return None

    def atom(self, name):
        return struct.unpack_from('<I', self.ask(16, 0, struct.pack('<Hxx', len(name)) + name.encode()), 8)[0]

    def windows(self):
        """[(window, title, (x, y, width, height))] of the visible top windows that have a title."""
        got = self.ask(15, 0, struct.pack('<I', self.root))
        out = []
        for window in struct.unpack_from(f"<{struct.unpack_from('<H', got, 16)[0]}I", got, 32):
            look, name, at = self.ask(3, 0, struct.pack('<I', window)), self.ask(20, 0, struct.pack('<5I', window, 39, 0, 0, 256)), \
                self.ask(14, 0, struct.pack('<I', window))
            if look and name and at and look[26] == 2:
                title = name[32:32 + struct.unpack_from('<I', name, 16)[0]].decode('utf-8', 'replace')
                if title:
                    out.append((window, title, struct.unpack_from('<hhHH', at, 12)))
        return out

    def picture(self, window, size):
        got = self.ask(73, 2, struct.pack('<IhhHHI', window, 0, 0, *size, 0xFFFFFFFF))
        return got[32:32 + size[0] * size[1] * 4] if got else None

    def fake(self, kind, detail, x=0, y=0):
        self.send(self.xtest, 2, struct.pack('<BBxxII8xhh8x', kind, detail, 0, self.root if kind == 6 else 0, x, y))

    def point(self, x, y):
        self.fake(6, 0, x, y)
        self.windows()                  # a reply: the server has taken the events

    def click(self, x, y):
        for dx in (3, 1, 0):            # a hand arrives; it does not appear on the button
            self.fake(6, 0, x + dx, y)
            time.sleep(0.05)
        self.fake(4, 1)
        time.sleep(0.1)
        self.fake(5, 1)
        self.windows()                  # a reply: the server has taken the events

    def close_window(self, window):
        event = struct.pack('<BBHIIIIIII', 33, 32, 0, window, self.atom('WM_PROTOCOLS'), self.atom('WM_DELETE_WINDOW'), 0, 0, 0, 0)
        self.send(25, 0, struct.pack('<II', window, 0) + event)
        self.windows()


def texts(pid, head):
    """Every text in the program's own writable memory that begins with HEAD. Its constants are not there, so a found text was made."""
    want, out = head.encode(), []
    with open(f'/proc/{pid}/maps') as maps, open(f'/proc/{pid}/mem', 'rb', 0) as mem:
        for line in maps:
            m = re.match(r'([0-9a-f]+)-([0-9a-f]+) rw-p \S+ \S+ 0\s*(\[heap\]|)$', line)
            if not m:
                continue
            low, high = int(m[1], 16), int(m[2], 16)
            for at in range(low, high, 1 << 24):
                try:
                    mem.seek(at)
                    data = mem.read(min(high - at, (1 << 24) + 1024))
                except (OSError, ValueError, OverflowError):
                    continue
                for hit in re.finditer(re.escape(want) + rb'[^\0]{0,600}', data):
                    text = hit[0].decode('utf-8', 'replace')
                    if text not in out:
                        out.append(text)
    return out


def drive(run, proc, screen, back, path_of):
    """Carry RUN's actions out on the program PROC. Returns {'did': [[action, seconds]], 'stuck': reason, 'said': [texts], 'title', 'chose'}."""
    got = {'did': [], 'stuck': '', 'said': [], 'title': '', 'chose': ''}
    window = None

    def until(seconds, look, what):
        end = time.monotonic() + seconds
        while True:
            seen = look()
            if seen:
                return seen
            if proc.poll() is not None:
                raise Stuck(f'{what}: the program ended with {proc.returncode}')
            if time.monotonic() > end:
                raise Stuck(f'{what}: not within {seconds} s')
            time.sleep(0.1)

    def launcher():
        return next((w for w in screen.windows() if TITLE.fullmatch(w[1])), None)

    def shot(name):
        now = next((w for w in screen.windows() if w[0] == window[0]), None) if window else None
        data = screen.picture(now[0], now[2][2:]) if now else None
        if data:
            (back / f"{run['id']}-{name}.png").write_bytes(png(*now[2][2:], data))
        return data

    def settled():
        """The launcher's window once it is the same one for a second: SDL replaces a new window when its renderer needs another kind."""
        old, since = None, 0
        def look():
            nonlocal old, since
            now = launcher()
            if not now or not old or now[0] != old[0]:
                old, since = now, time.monotonic()
                return None
            return now if time.monotonic() - since >= 1 else None
        return look

    def click(x, y):
        at = next((w[2] for w in screen.windows() if w[0] == window[0]), None)
        if not at:
            raise Stuck(f'the launcher\'s window is gone; there are {[w[1] for w in screen.windows()]}')
        screen.click(at[0] + x, at[1] + y)

    try:
        for action in run['do']:
            what, began = action['do'], time.monotonic()
            limit = SECONDS[what]
            if what == 'launcher':
                window = until(limit, settled(), 'the launcher\'s window')
                got['title'] = window[1]
                if window[2][2:] != SIZE:
                    raise Stuck(f'the launcher is {window[2][2:]}, not {SIZE}: its buttons lie elsewhere')
                shot('launcher')
            elif what == 'browse':
                data = shot('before-browse')
                y = data and button_y(lambda y: data[(y * SIZE[0] + BROWSE_X) * 4:][2::-1])
                if not y:
                    raise Stuck('no Browse button in the picture')
                click(256, y)
                at = window[2]
                time.sleep(1.5)
                for _ in range(action.get('up', 0)):
                    data = shot('browsing')
                    up = data and button_y(lambda y: data[(y * SIZE[0] + BROWSE_X) * 4:][2::-1], top=y + 20)
                    if not up:
                        raise Stuck('no Up button in the picture')
                    click(235, up)
                    screen.point(at[0] + ASIDE[0], at[1] + ASIDE[1])
                    time.sleep(0.3)
                shot('browsing')
                # the rows are as wide as the list's frame. Searched downwards, right of the buttons, again when a click has opened a folder.
                verified = len(texts(proc.pid, VERIFIED))
                for down in [*range(y + 60, START[1] - 40, 9)] * 3:
                    click(650, down)
                    time.sleep(0.15)
                    if len(texts(proc.pid, VERIFIED)) > verified:
                        break
                until(limit, lambda: VERIFIED in texts(proc.pid, VERIFIED), 'the disc is not verified')
                got['chose'] = str(path_of(action['file']))
                shot('chosen')
            elif what == 'read':
                got['said'] += until(limit, lambda: texts(proc.pid, action['head']), f"no text {action['head']!r}")
            elif what == 'start':
                until(SECONDS['browse'], lambda: VERIFIED in texts(proc.pid, VERIFIED), 'the disc is not verified')
                click(*START)
                until(limit, lambda: not launcher(), 'Start was pressed and the launcher stays')
                if proc.poll():         # its window is gone because the program is
                    raise Stuck(f'Start was pressed: the program ended with {proc.returncode}')
            elif what == 'close':
                window = until(limit, lambda: next((w for w in screen.windows() if not TITLE.fullmatch(w[1])), None), 'the game\'s window')
                time.sleep(action['after'])
                shot('game')
                screen.close_window(window[0])
            else:
                raise ValueError(f'no action {what}')
            got['did'].append([what, round(time.monotonic() - began, 1)])
    except Stuck as why:
        got['stuck'] = f'{what}: {why}'
        if proc.poll() is None:
            shot('stuck')
            for head in SAID:
                for line in texts(proc.pid, head):
                    if line not in got['said']:
                        got['said'].append(line)
            if window:
                screen.close_window(window[0])
    return got
