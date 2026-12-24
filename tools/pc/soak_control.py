"""State gates for the soak observer. Only pad input; committed routes stay read-only."""
import hashlib
import json
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import savesum_check
from game_run import card20_name

BUTTONS = dict(zip('SELECT L3 R3 START UP RIGHT DOWN LEFT L2 R2 L1 R1 TRIANGLE CIRCLE CROSS SQUARE'.split(),
                   (1 << i for i in range(16))))


def presses(path):
    result = []
    for line in path.read_text().splitlines():
        line = line.split('#')[0].strip()
        if not line:
            continue
        moment, chord = line.split()
        buttons, hold = chord.split(',')
        mask = sum(BUTTONS[b] for b in buttons.split('+'))
        numbers = tuple(map(int, re.findall(r'\d+', moment)))
        result.append((moment.split(':')[0], numbers, mask, int(hold)))
    return result


def given_card(directory):
    """The player's card path, where the seed goes: 2.0 only imports from it."""
    return directory / 'xdg/data/mml-pc/card1.mcd'


def played_card(directory):
    """The card file the game saves to."""
    return Path(card20_name(given_card(directory)))


def saved_card(path):
    """Facts only: header/directory XOR and all 22 save checksums, plus digest."""
    try:
        card = path.read_bytes()
    except FileNotFoundError:
        return None
    if len(card) != 131072 or card[:2] != b'MC':
        return None
    for i in range(16):
        frame = card[i*128:(i+1)*128]
        value = 0
        for b in frame:
            value ^= b
        if value:
            return None
    name = 'BASLUS-00603-DASH01'
    try:
        if savesum_check.check_card(card, name) != [(name, [])]:
            return None
        block = next(k for n,k in savesum_check.entries(card) if n == name)
        frame = card[block*128:(block+1)*128]
        if int.from_bytes(frame[4:8], 'little') != 8192 or frame[8:10] != b'\xff\xff':
            return None
    except (ValueError, KeyError):
        return None
    return hashlib.sha256(card[block*8192:block*8192+savesum_check.IMAGE]).hexdigest()


class Controller:
    """Every transition is logged. Deadlines fail the scenario instead of counting idle time."""
    def __init__(self, mode, root, directory, timeout_passes=40000):
        self.mode, self.directory = mode, directory
        # The repeatable ruins segment is the unmodified prefix through pass
        # 3600. The full boss route did not repeat across soft resets in pilots.
        self.route = [a for a in presses(root / 'config/pc_play_kattelox.press') if a[1][0] <= 3600]
        self.menu = presses(root / 'config/pc_play_savepoint.press')
        self.phase = 'boot'
        self.entered = self.base = self.cd_base = self.cycles = 0
        self.timeout = timeout_passes
        self.pending = []
        self.scheduled = []
        self.digest = self.last_digest = saved_card(given_card(directory))
        self.events = (directory / 'cycles.jsonl').open('w')
        self.failure = None
        self.positions = set()

    def transition(self, phase, s, **facts):
        self.events.write(json.dumps(dict(event=phase, cycle=self.cycles+1, state=s, **facts))+'\n')
        self.events.flush()
        self.phase, self.entered = phase, s['pass']

    def step(self, s):
        p = s['pass']
        if p-self.entered > self.timeout:
            self.failure = f'controller timeout in {self.phase} at pass {p}'
            return None
        # Gate the committed route as a unit after title readiness. Relative
        # source timings remain intact; later phases cannot overlap its presses.
        if self.phase == 'boot' and s['main'] == 3 and s['step'] == 2 and s['win'] == 20:
            self.base = p-203
            self.cd_base = s['cd']-6
            self.pending = list(self.route if self.mode == 'route' else self.menu)
            if self.mode == 'route':
                self.scheduled = [(self.base+a[1][0], a[2], a[3]) for a in self.route]
            self.transition('title', s)
        if self.phase == 'title' and s['win'] == (19 if self.mode == 'route' else 22) and s['main'] == 3 and s['step'] == 2:
            self.transition('active', s)
        if self.phase == 'active' and self.mode == 'menu' and s['main'] == 5:
            self.transition('support', s)
        if self.phase == 'support':
            digest = self.digest
            if digest and digest != self.last_digest:
                self.last_digest = digest
                self.pending = []
                self.transition('saved', s, save_sha256=digest, checksums='valid')
        if self.phase == 'saved' and s['main'] == 3 and s['screen'] == 0:
            self.transition('support_done', s)
            self.transition('reset', s)
            return BUTTONS['SELECT'] | BUTTONS['START'], 150
        if self.phase == 'saved' and p-self.entered > 120 and (p-self.entered) % 120 == 0:
            return BUTTONS['TRIANGLE'] if s['ask'] else BUTTONS['CROSS'], 6
        if self.phase == 'active' and self.mode == 'route':
            controlled = s['stage'] == 0 and s['hp'] > 0 and s['main'] == 3 and s['step'] == 2 and s['screen'] == 0 and not s['ask']
            if controlled and p-self.base >= 1000:
                self.positions.add((s['x'], s['z']))
            if not self.pending and controlled and not s['msg'] and len(self.positions) >= 16:
                span = max(x for x,z in self.positions)-min(x for x,z in self.positions) + max(z for x,z in self.positions)-min(z for x,z in self.positions)
                if span >= 512:
                    self.transition('gameplay_done', s, positions=len(self.positions), span=span)
                    self.transition('reset', s)
                    return BUTTONS['SELECT'] | BUTTONS['START'], 150
        if self.phase == 'reset' and s['win'] == 20 and s['main'] == 3 and s['step'] == 2:
            self.transition('attract', s)
        if self.phase == 'attract' and s['win'] == 26 and s['stage'] == 7:
            self.transition('attract_seen', s)
        if self.phase == 'attract_seen' and s['win'] == 20 and s['main'] == 3 and s['step'] == 2:
            self.transition('complete', s)
            self.cycles += 1
            self.positions.clear()
            self.transition('boot', s)
        if self.pending:
            kind, at, mask, hold = self.pending[0]
            if self.mode == 'menu':
                # The approach waits for controllable gameplay; save choices
                # wait for the SUPPORT overlay's completed initialization.
                if at[0] == 11 and not (s['main'] == 3 and s['step'] == 2 and s['hp'] > 0):
                    return 0, 0
                if at[0] == 13 and not (s['main'] == 5 and s['step'] == 5):
                    return 0, 0
            due = p >= self.base+at[0] if kind == 'pass' else s['cd'] >= self.cd_base+at[0] and s['since'] >= at[1]
            if due:
                self.pending.pop(0)
                if self.mode == 'route':
                    return 0, 0  # Already queued at title, with its exact future pass.
                return mask, hold
        return 0, 0

    def close(self):
        self.events.close()
