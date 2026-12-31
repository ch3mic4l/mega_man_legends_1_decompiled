#!/usr/bin/env python3
"""The published packages as a player has them (m7-winpack20a): one plan of steps, carried out on the Windows PC and on Linux, and the
rules that judge what came back. The command is player20_run.py --package (docs/commands/release.md); this module holds

  plan()     the steps, as JSON: unpack an archive, write a settings file, start a program, keep a folder's files
  linux()    carries the headless steps out with the Linux programs of the same archive set (package20.ps1 is the Windows side)
  judge()    one row per check. The expected values come from the older program, from the save that was made, from the settings a player
             wrote, or from the Linux side; never from the run that is being checked
  FAULTS     one planted fault per check: what must turn it red

  .venv/bin/python tools/pc/win/package20.py linux PLAN.json --zips DIR --disc CHD --out RESULT.zip     the Linux side (an MJS job)

No game data is printed or kept: the logs hold hashes and state lines, and a result archive stays under build/ (gitignored).
Exit 0 done, 2 a setup error.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import time
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.append(str(ROOT / 'tools/pc'))
sys.path.append(str(Path(__file__).resolve().parent))
import newstart20  # noqa: E402
import original  # noqa: E402
import savesum_check  # noqa: E402

CASES = ('new', 'up10', 'up20', 'paths', 'two', 'route', 'far')
CONFIG, DATA = '.config/mml-pc', '.local/share/mml-pc'
INI10, INI20 = f'{CONFIG}/config.ini', f'{CONFIG}/config-2.0.ini'
OWN = {True: 'AppData/Roaming/mml-pc', False: CONFIG}         # a person's settings folder on Windows (True) and on Linux: no HOME is set there
CARD10, CARD20 = f'{DATA}/card1.mcd', f'{DATA}/card1-2.0.mcd'
DISC = 'MEGAMAN_LEGENDS.chd'
SAVE = 'BASLUS-00603-DASH00'
NAMES = {'space': 'My games', 'accent': 'Jeux \u00e9t\u00e9', 'japanese': '\u30ed\u30c3\u30af\u30de\u30f3'}
ALL = 'My \u00e9t\u00e9 \u30ed\u30c3\u30af'
# Windows virtual key and scan code of the keys the windowed starts press
KEYS = {'START': (0x0D, 0x1C), 'DOWN': (0x28, 0x150), 'K': (0x4B, 0x25), 'SPACE': (0x20, 0x39)}


# --- the plan --------------------------------------------------------------------------------------------------------------------------

class SetupError(RuntimeError):
    pass


def file_sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def write_changed(path, text):
    """Leave an equal file alone: the job key holds the file times."""
    if not path.is_file() or path.read_text() != text:
        path.write_text(text)


def program(archive):
    """The program's path in a release archive, relative to the folder it is unpacked in."""
    try:
        if archive.name.endswith('.zip'):
            with zipfile.ZipFile(archive) as z:
                names = z.namelist()
        else:
            with tarfile.open(archive) as t:
                names = t.getnames()
        name, = [n for n in names if re.fullmatch(r'[^/]+/Mega Man Legends(\.exe)?', n)]
    except (OSError, ValueError, tarfile.TarError, zipfile.BadZipFile) as error:
        raise SetupError(f'{archive}: not a release archive with one program ({error})') from error
    return name


TITLE = 344           # the pass of CD file 9, the title, when START skips the intro at pass 235; 400 passes later it takes START
PLAY = 2000           # a Continue's play starts behind this pass, the title's own demo before it
CONTINUE_AT = ((400, 'START'), (700, 'DOWN'), (800, 'CROSS'), (1100, 'CROSS'), (1550, 'CROSS'), (1750, 'CROSS'))
CONTINUE = ['pass:235 START,6'] + [f'cd:9+{t} {k},4' for t, k in CONTINUE_AT]      # the first START skips the intro
WINDOW = 2700         # the same in a window, where the keys arrive some passes late
PLAYS = 3000          # by this pass a Continue has been in play for 600 passes


def ini(disc, sections):
    """A settings file as the program writes it. DISC is '@path' under the work folder: the side that carries the plan out fills it in."""
    text = f'[game]\ndisc={disc}\n' if disc else ''
    return text + ''.join(f'[{name}]\n' + ''.join(f'{k}={v}\n' for k, v in rows.items()) for name, rows in sections.items())


class Plan:
    def __init__(self, programs, windows):
        self.steps, self.programs, self.windows, self.case = [], programs, windows, None

    def add(self, op, **kw):
        self.steps.append({'op': op, 'case': self.case, **kw})

    def unpack(self, version, to):
        """VERSION's archive in the new folder TO, as Windows' own Extract All leaves it; the program's path."""
        archive, name = self.programs[version]
        self.add('unpack', zip=archive.name, to=to)
        return f'{to}/{name}'

    def text(self, to, text):
        self.add('write', to=to, text=text)

    def keep(self, name, home):
        self.add('keep', name=name, **{'from': home})

    def run(self, *runs):
        """RUNS at the same time. A run with a window needs the Windows side."""
        self.add('run', runs=list(runs))

    def person(self, run, cwd=None):
        """One start through the launcher. CWD: the folder it is started in, the program's own without it (Linux: its list shows that folder)."""
        self.add('person', runs=[{**run, 'cwd': cwd or folder_of(run['program'])}])

    def dumps(self):
        return json.dumps({'steps': self.steps}, indent=0)      # ASCII: other letters as \\u escapes


def start(ident, exe, home, frames, *args, lines=(), keys=(), window=False, limit=300, xdg=False, trace=('--trace-state', '--trace-passes')):
    base = ['--play', '--window' if window else '--headless', '--no-audio', '--frames', str(frames), *trace]
    if window:
        base.append('--no-launcher')
    for line in lines:
        moment, button = line.split(' ')
        base += ['--press', moment, button]
    return {'id': ident, 'program': exe, 'home': home, 'args': [*base, *args], 'frames': frames, 'window': window, 'limit': limit,
            'xdg': xdg, 'keys': [[p + (0 if down else 8), *KEYS[k], down] for p, k in keys for down in (1, 0)]}


def person(ident, exe, home, do, args=(), limit=90):
    """EXE as somebody starts it, launcher and all, with the actions DO (newstart20.py). `real`: the system's own way to the user folder."""
    return {'id': ident, 'program': exe, 'home': home, 'args': list(args), 'window': True, 'limit': limit, 'xdg': False, 'keys': [], 'real': True,
            'do': [{'do': 'launcher'}, *do]}


# What the player changed. 1.0 has bindings, display and sound settings; the options came with 2.0.
SET10 = {'keyboard': {'cross': 'K'}, 'display': {'fit': 'stretch', 'filter': 'linear'}, 'audio': {'volume': '35'}}
SET20 = {'keyboard': {'cross': 'K'}, 'options': {**original.ROWS, 'game.save_anywhere': 'on', 'controls.mouse_sensitivity': '9',
                                                 'graphics.renderer': 'high', 'graphics.resolution': '3x'}}
OK_KEYS = [(235, 'START')] + [(TITLE + 10 + t, 'K' if k == 'CROSS' else k) for t, k in CONTINUE_AT]
LAST = 11             # the last checkpoint of --ramhash: the file loaded for the saved area
RUIN = 3451           # the pass of the recorded route (pc_play_area2.press) where the save is made: 20 zenny from the first fight
ROUTE = 483262        # the passes of config/release_inputs/jev58-*.press
FAR = 95048           # and of config/pc_play_stage12door.press
ZENNY = '20'          # config/release_milestones.yaml, first-fights
# Title, Options, Controls, one step right on the mouse sensitivity, back: the page saves what it held plus one. The old scheme greys that row
# out, so these runs take the new one from the command line, which the page does not save.
OPTIONS = ['pass:235 START,6'] + [f'cd:9+{t} {k},4' for t, k in ((400, 'START'), (700, 'DOWN'), (800, 'DOWN'), (900, 'CROSS'), (1200, 'R2'),
                                                                (1300, 'DOWN'), (1360, 'RIGHT'), (1500, 'START'))]
NEW_SCHEME = ['--option', 'controls.scheme=2.0']
OLD_SCHEME = ['--option', 'controls.scheme=1.0']
OPTIONS_END = 2100
WANDER = [f'pass:{2340 + 60 * i} {k},30' for i, k in enumerate(('UP', 'L1', 'UP', 'SQUARE', 'RIGHT', 'UP', 'CROSS', 'L1', 'LEFT', 'SQUARE'))]


def ruin_route():
    text = (ROOT / 'config/pc_play_area2.press').read_text()
    head, cut, _ = text.partition(f'pass:{RUIN} ')
    if not cut:
        raise SetupError(f'config/pc_play_area2.press has no press at pass {RUIN}')
    return head


def menu_save(moment, first):
    """The START menu's Save, from FIRST on (`pass:` or `cd:9+` moments): START, five rows down, then the card screen's questions."""
    at = [0] + [400 + 100 * i for i in range(6)] + [1300 + 400 * i for i in range(7)]
    keys = ['START'] + ['DOWN'] * 5 + ['CROSS'] + ['CROSS'] * 4 + ['DOWN', 'DOWN', 'CROSS']
    return [f'{moment}{first + t} {k},4' for t, k in zip(at, keys)]


def folder_of(exe):
    return exe.rsplit('/', 1)[0]


def seed(p, exe, home, ident):
    """EXE plays the recorded route through the first fight and saves from the START menu into HOME's own card: a filled 2.0 card."""
    p.text(f'{ident}.press', ruin_route())
    p.run(start(ident, exe, home, 7700, '--press-file', f'@{ident}.press', lines=menu_save('pass:', RUIN + 1)))


def ramhash(ident):
    """The RAM's hash at every loaded file up to the saved area's own: a file under the program's own build folder."""
    return ['--ramhash', f'build/{ident}.hash', '--checkpoints', str(LAST)]


FIRST = 240            # passes of a new player's start: 8 s of the intro
SHORT = 30


def case_new(p):
    """Nobody's folder, the shipped program, its launcher: a disc is chosen, Start is pressed. Then the other states a first time can have."""
    exe, own = p.unpack('new', 'new/program'), OWN[p.windows]
    # every start has a folder of its own with `disc` and `home` in it: the launcher's own list on Linux opens in the settings folder once
    # there is one, and three times Up shows these two, the disc's folder first
    trace = lambda frames: ('--play', '--frames', str(frames), '--trace-state', '--trace-passes')           # noqa: E731
    choose = lambda file, up=0: [{'do': 'browse', 'file': file, 'up': up}, {'do': 'start'}]                 # noqa: E731
    disc = lambda name, at='disc': f'new/{name}/{at}/{DISC}'                                                # noqa: E731

    def home(name):
        p.add('disc', to=disc(name), file=DISC)
        p.add('folder', to=f'new/{name}/home/{own.rpartition("/")[0]}')
        if p.windows:
            for folder in ('AppData/Local', 'Desktop', 'Documents'):        # without a Desktop the system's file picker complains in a window of its own
                p.add('folder', to=f'new/{name}/home/{folder}')
        return f'new/{name}/home'
    first = home('first')
    p.keep('new-before', first)
    p.person(person('new-first', exe, first, choose(disc('first')), trace(FIRST)), cwd='new/first/disc')
    p.keep('new-first', first)
    p.person(person('new-second', exe, first, [{'do': 'start'}], trace(FIRST)))
    p.keep('new-second', first)
    p.run(start('new-plain', exe, 'new/plain', FIRST, '--chd', '@' + disc('first')))         # the same passes without launcher, window and user folder
    # a double click gives no argument at all: the game runs until its window is closed
    bare = home('bare')
    p.keep('new-bare-before', bare)
    p.person(person('new-bare', exe, bare, [*choose(disc('bare')), {'do': 'close', 'after': 3}]), cwd='new/bare/disc')
    p.keep('new-bare', bare)
    for name, make in (('folder', {'op': 'folder', 'to': f'new/folder/home/{own}'}), ('file', {'op': 'write', 'to': f'new/file/home/{own}/config-2.0.ini', 'text': ''})):
        there = home(name)
        p.add(**make)
        p.keep(f'new-{name}-before', there)
        p.person(person(f'new-{name}', exe, there, choose(disc(name), 3), trace(SHORT)))
        p.keep(f'new-{name}', there)
    p.add('move', **{'from': 'new/first/disc'}, to='new/first/again')
    p.person(person('new-moved', exe, first, [{'do': 'read', 'head': GONE}, *choose(disc('first', 'again'), 3)], trace(SHORT)))
    p.keep('new-moved', first)


GONE = 'file not found'          # so begins what the launcher says of a disc file that is not there


def case_up10(p):
    """1.0.3, played, saved and set up by the player; then the new package on the same profile."""
    home, disc = 'u10/home', '@u10/disc/' + DISC
    old, new = p.unpack('old10', 'u10/old'), p.unpack('new', 'u10/new')
    p.add('disc', to='u10/disc/' + DISC, file=DISC)
    p.text(f'{home}/{INI10}', ini(disc, SET10))
    p.text('u10.press', ruin_route())
    for exe in (old, new):
        p.add('folder', to=folder_of(exe) + '/build')
    p.run(start('u10-make', old, home, RUIN + 100, '--press-file', '@u10.press', '--save-at', f'pass:{RUIN}', '0', '--save-card', 'made.mcd',
                trace=('--trace-state',)))
    p.add('copy', **{'from': folder_of(old) + '/build/pc/cards/made.mcd'}, to=f'{home}/{CARD10}')
    p.run(start('u10-old', old, home, PLAYS, lines=CONTINUE, trace=('--trace-state',)))
    p.keep('u10-before', home)
    p.run(start('u10-first', new, home, 30))
    p.keep('u10-first', home)
    p.run(start('u10-play', new, home, PLAYS, lines=CONTINUE))
    # the unchanged game in both versions, each with its own card of that save: the same RAM behind the load
    p.add('copy', **{'from': f'{home}/{CARD10}'}, to=f'u10/same/{CARD10}')
    p.add('copy', **{'from': f'{home}/{CARD20}'}, to=f'u10/same/{CARD20}')
    p.run(start('u10-same-old', old, 'u10/same', PLAYS, '--chd', disc, *ramhash('u10-same'), lines=CONTINUE, trace=()))
    same = start('u10-same-new', new, 'u10/same', PLAYS, '--chd', disc, *original.options(renderer='original'), *ramhash('u10-same'),
                 lines=CONTINUE, trace=())
    original.checked(same['args'])
    p.run(same)
    if p.windows:
        p.run(start('u10-keys', new, home, WINDOW, keys=OK_KEYS, window=True))
    p.keep('u10-after', home)
    p.keep('u10-old-build', folder_of(old) + '/build')
    p.keep('u10-new-build', folder_of(new) + '/build')


def case_up20(p):
    """The test build before this one, played, saved and set up; then the new package on the same profile."""
    home, disc = 'u20/home', '@u20/disc/' + DISC
    old, new = p.unpack('old20', 'u20/old'), p.unpack('new', 'u20/new')
    p.add('disc', to='u20/disc/' + DISC, file=DISC)
    less = {**SET20['options'], 'controls.mouse_sensitivity': '8'}
    p.text(f'{home}/{INI20}', ini(disc, {**SET20, 'options': less}))
    p.run(start('u20-set', old, home, OPTIONS_END, *NEW_SCHEME, lines=OPTIONS))         # its own Options page makes the 8 a 9 and writes the file
    seed(p, old, home, 'u20-make')
    p.keep('u20-before', home)
    p.run(start('u20-play', new, home, PLAYS, lines=CONTINUE + WANDER))
    # the same settings given by hand to a new player with that card: the game has to run the same way, pass by pass
    given = [x for k, v in SET20['options'].items() for x in ('--option', f'{k}={v}')]
    p.add('copy', **{'from': f'{home}/{CARD20}'}, to=f'u20/given/{CARD20}')
    p.add('copy', **{'from': f'{home}/{CARD20}'}, to=f'u20/other/{CARD20}')
    p.run(start('u20-given', new, 'u20/given', PLAYS, '--chd', disc, *given, lines=CONTINUE + WANDER))
    given[given.index('controls.scheme=1.0')] = 'controls.scheme=2.0'
    p.run(start('u20-other', new, 'u20/other', PLAYS, '--chd', disc, *given, lines=CONTINUE + WANDER))
    if p.windows:
        p.run(start('u20-keys', new, home, WINDOW, keys=OK_KEYS, window=True))
    p.keep('u20-after', home)
    p.run(start('u20-options', new, home, OPTIONS_END, *NEW_SCHEME, lines=OPTIONS))
    p.keep('u20-options', home)


def path_cases():
    """[(id, program folder, profile folder, disc folder, set-up)] below paths/: each place alone under each name, then all together."""
    rows = []
    for name, text in NAMES.items():
        rows += [(f'program-{name}', text, 'home', 'disc'), (f'profile-{name}', 'program', text, 'disc'), (f'disc-{name}', 'program', 'home', text)]
    rows.append(('all', ALL, ALL + ' home', ALL + ' disc'))
    return rows


def deep_folder(length):
    """Folders in folders, `length` characters in all."""
    part, parts = 'a folder with a long name of forty letters', []
    while length > 2 * len(part):
        parts.append(part)
        length -= len(part) + 1
    return '/'.join(parts + ['and one more'.ljust(length, 'x')])


def case_paths(p):
    p.unpack('new', 'paths/seed')
    plain = f'paths/seed/{p.programs["new"][1]}'
    p.add('disc', to='paths/plain/' + DISC, file=DISC)
    options = {'keyboard': {'cross': 'K'}, 'options': dict(original.ROWS, **{'game.save_anywhere': 'on'})}
    p.text(f'paths/seed/home/{INI20}', ini('@paths/plain/' + DISC, options))
    seed(p, plain, 'paths/seed/home', 'paths-seed')
    p.keep('paths-seed', 'paths/seed/home')
    lines = CONTINUE + menu_save('pass:', 2500)

    def one(ident, prog, home, disc, before=(), after=(), disc_file=DISC, unpacked=None):
        top = f'paths/{ident}'
        exe = unpacked or p.unpack('new', f'{top}/{prog}')
        if disc is not None:
            p.add('disc', to=f'{top}/{disc}/{disc_file}', file=disc_file)
            if disc_file.endswith('.cue'):
                p.add('disc', to=f'{top}/{disc}/MML.bin', file='MML.bin')
        for step in before:
            p.add(**step)
        p.text(f'{top}/{home}/{INI20}', ini(f'@{top}/{disc or "gone"}/{disc_file}', options))
        p.add('copy', **{'from': f'paths/seed/home/{CARD20}'}, to=f'{top}/{home}/{CARD20}')
        for step in after:
            p.add(**step)
        p.run(start(f'paths-{ident}', exe, f'{top}/{home}', 7000, lines=lines, xdg=ident == 'all'))
        for step in after:
            if step['op'] == 'deny':
                p.add('allow', to=step['to'])
        p.keep(f'paths-{ident}', f'{top}/{home}')

    for row in path_cases():
        one(*row)
    if not p.windows:
        return
    deep = deep_folder(141)
    package = p.programs['new'][1].split('/')[0]
    for ident, length in (('long', 218), ('too-long', 234)):        # of the program's folder; the longest that starts has 229
        one(ident, deep_folder(length - len(package) - 1 - p.work - len(f'/p20/paths/{ident}/')), 'home', 'disc')
    one('long-profile', 'program', deep, 'disc')
    one('long-disc', 'program', 'home', deep)
    one('locked-program', 'program', 'home', 'disc', after=[{'op': 'deny', 'to': 'paths/locked-program/program'}])
    one('locked-profile', 'program', 'home', 'disc', after=[{'op': 'deny', 'to': 'paths/locked-profile/home'}])
    one('moved-profile', 'program', 'home', 'disc', before=[{'op': 'junction', 'from': 'paths/moved-profile/elsewhere', 'to': 'paths/moved-profile/home'}])
    p.add('click', runs=[start('paths-click', f'paths/moved-profile/program/{p.programs["new"][1]}', 'paths/moved-profile/home', 30, limit=60)])
    one('no-disc', 'program', 'home', None)
    if p.cue:
        one('cue', 'program', 'home', NAMES['accent'], disc_file='MML.cue')


def case_two(p):
    """Two copies at once on one profile. Each plays its own way and saves."""
    options = {'options': dict(original.ROWS, **{'game.save_anywhere': 'on'})}
    old, new = p.unpack('old10', 'two/old'), p.unpack('new', 'two/new')
    p.add('disc', to='two/disc/' + DISC, file=DISC)
    disc = '@two/disc/' + DISC
    p.text('two.press', ruin_route())
    for home in ('two/a', 'two/b'):
        p.text(f'{home}/{INI10}', ini(disc, SET10))
        p.text(f'{home}/{INI20}', ini(disc, options))
    p.add('folder', to=folder_of(old) + '/build')
    p.run(start('two-make', old, 'two/make', RUIN + 100, '--chd', disc, '--press-file', '@two.press', '--save-at', f'pass:{RUIN}', '0', '--save-card',
                'made.mcd', trace=('--trace-state',)))
    p.add('copy', **{'from': folder_of(old) + '/build/pc/cards/made.mcd'}, to=f'two/a/{CARD10}')
    p.keep('two-a-before', 'two/a')

    def save(ident, home):
        return start(ident, new, home, 7700, '--press-file', '@two.press', lines=menu_save('pass:', RUIN + 1))
    def beside(ident):
        return start(ident, old, 'two/a', 9000, lines=CONTINUE, trace=('--trace-state',))
    p.run(beside('two-old'), start('two-import', new, 'two/a', 30))         # the first start wants the 1.0 card, and 1.0.3 has it open
    p.keep('two-a-import', 'two/a')
    p.run(save('two-first', 'two/b'), save('two-second', 'two/b'))
    p.keep('two-b', 'two/b')
    p.run(start('two-alone', new, 'two/b', PLAYS, lines=CONTINUE))
    p.add('copy', **{'from': f'two/b/{CARD20}'}, to=f'two/a/{CARD20}')
    p.run(beside('two-old-again'), start('two-new', new, 'two/a', 7000, lines=CONTINUE + menu_save('pass:', 2500)))
    p.keep('two-a', 'two/a')


def case_route(p):
    """The longest recorded route with no settings file and no card: a new player's own defaults but for the controls. The buttons were recorded
    with the old scheme; with the new one they walk elsewhere, the player dies at pass 3245 and the rest is the title's demo."""
    exe = p.unpack('new', 'route/new')
    p.add('disc', to='route/disc/' + DISC, file=DISC)
    args = []
    for n, path in enumerate(sorted((ROOT / 'config/release_inputs').glob('jev58-*.press'))):
        p.text(f'route/{n}.press', path.read_text())
        args += ['--press-file', f'@route/{n}.press']
    p.run(start('route', exe, 'route/home', p.route_frames, '--chd', '@route/disc/' + DISC, *args, *OLD_SCHEME, limit=5400))


def case_far(p):
    """The recorded route that goes farthest from a new game: out of the ruin, the island, the city, the door of stage 12. It needs the options it
    was recorded with; with a new player's the same buttons walk elsewhere."""
    exe = p.unpack('new', 'far/new')
    p.add('disc', to='far/disc/' + DISC, file=DISC)
    p.text('far.press', (ROOT / 'config/pc_play_stage12door.press').read_text())
    far = start('far', exe, 'far/home', min(FAR, p.route_frames), '--chd', '@far/disc/' + DISC, '--press-file', '@far.press',
                *original.options(renderer='original'), limit=3600)
    original.checked(far['args'])
    p.run(far)


def plan(programs, windows, cases=CASES, cue=False, route_frames=ROUTE, faults=(), work=25):
    """`work` is the length of the job's own folder: the two long program folders are measured from the drive."""
    p = Plan(programs, windows)
    p.cue, p.route_frames, p.work = cue, route_frames, work
    for case in cases:
        p.case = case
        globals()[f'case_{case}'](p)
    for name in faults:
        FAULTS[name].plant(p)
    return p.dumps()


# --- the Linux side ---------------------------------------------------------------------------------------------------------------------

def own_run(run, root, back, display=None):
    """Start RUN; with DISPLAY as a person does: no driver is named, so SDL finds the screen and the sound (or none) itself."""
    env = {k: v for k, v in os.environ.items() if not k.startswith(('XDG_', 'SDL_')) and k not in ('DISPLAY', 'WAYLAND_DISPLAY', 'DBUS_SESSION_BUS_ADDRESS')}
    env.update({'HOME': str(root / run['home'])}, **{'DISPLAY': display} if display else {'SDL_VIDEO_DRIVER': 'dummy', 'SDL_AUDIO_DRIVER': 'dummy'})
    if run['xdg']:
        env.update(XDG_CONFIG_HOME=str(root / run['home'] / '.config'), XDG_DATA_HOME=str(root / run['home'] / '.local/share'))
    exe = root / run['program']
    args = [str(root / a[1:]) if a.startswith('@') else a for a in run['args']]
    began = time.monotonic()
    with open(back / f"{run['id']}.out", 'wb') as out, open(back / f"{run['id']}.err", 'wb') as err:
        proc = subprocess.Popen([str(exe), *args], cwd=root / run['cwd'] if 'cwd' in run else exe.parent, env=env, stdin=subprocess.DEVNULL, stdout=out, stderr=err)
    return proc, began


def person_run(run, root, back, screens):
    """One start through the launcher on a hidden screen of its own."""
    folder = back.parent / 'screen'
    folder.mkdir(exist_ok=True)
    with screens(folder) as (display, _):
        screen = newstart20.Screen(display)
        try:
            proc, began = own_run(run, root, back, display)
            try:
                got = newstart20.drive(run, proc, screen, back, lambda p: root / p)
            except BaseException:
                proc.kill()
                proc.wait()
                raise
            end_run(run, proc, began, back, **got)
        finally:
            screen.close()


def end_run(run, proc, began, back, **more):
    why = ''
    try:
        proc.wait(timeout=max(1, run['limit'] - (time.monotonic() - began)))
    except subprocess.TimeoutExpired:
        proc.kill()
        proc.wait()
        why = 'limit'
    (back / f"{run['id']}.json").write_text(json.dumps(
        {'exit': proc.returncode, 'why': why, 'seconds': round(time.monotonic() - began, 1), 'sent': 0, 'refused': 0, **more}))


def keep_files(top, folder):
    folder.mkdir()
    rows = []
    for path in sorted(p for p in top.rglob('*') if p.is_file()):
        data = path.read_bytes()
        kept = len(data) <= 1 << 20
        if kept:
            (folder / str(len(rows))).write_bytes(data)
        rows.append({'path': path.relative_to(top).as_posix(), 'size': len(data), 'sha': hashlib.sha256(data).hexdigest(), 'kept': kept})
    (folder / 'index.json').write_text(json.dumps({'files': rows}))


def linux(plan_file, zips, disc, out):
    """Carry the plan's steps out here. A step only Windows can do (keys in a window, a junction, Windows access rights) is not in a Linux plan."""
    steps = json.loads(plan_file.read_text())['steps']
    with tempfile.TemporaryDirectory(dir=os.environ.get('MML_TMPDIR')) as tmp:
        root, back = Path(tmp) / 'p20', Path(tmp) / 'p20out'
        root.mkdir()
        back.mkdir()
        for step in steps:
            op, to = step['op'], root / step.get('to', '.')
            to.parent.mkdir(parents=True, exist_ok=True)
            if op == 'unpack':
                with tarfile.open(zips / step['zip']) as t:
                    t.extractall(to, filter='data')
            elif op == 'folder':
                to.mkdir(parents=True, exist_ok=True)
            elif op == 'write':
                to.write_text(re.sub(r'(?m)^disc=@(.*)$', lambda m: f'disc={root / m[1]}', step['text']))
            elif op == 'copy':
                shutil.copyfile(root / step['from'], to)
            elif op == 'flip':
                data = bytearray(to.read_bytes())
                data[step['at']] ^= 0xFF
                to.write_bytes(data)
            elif op == 'disc':
                to.symlink_to(disc)
            elif op == 'keep':
                keep_files(root / step['from'], back / f"keep-{step['name']}")
            elif op == 'move':
                (root / step['from']).rename(to)
            elif op == 'deny':
                to.chmod(0o555)
                if os.access(to, os.W_OK):
                    raise SetupError(f'{to} is still writable: this user may write everywhere')
            elif op == 'person':
                import gpu_run
                person_run(step['runs'][0], root, back, gpu_run.hidden_screen)
            elif op == 'run':
                started = [(run, *own_run(run, root, back)) for run in step['runs']]
                for run, proc, began in started:
                    end_run(run, proc, began, back)
            else:
                raise SetupError(f'the Linux side has no step {op}')
        (back / 'side.json').write_text(json.dumps({'side': 'linux', 'root': str(root), 'steps': len(steps), 'notes': [], 'own_before': 'none', 'own_after': 'none',
                                                    'plan': hashlib.sha256(plan_file.read_bytes()).hexdigest()}))
        with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
            for path in sorted(back.rglob('*')):
                if path.is_file():
                    z.write(path, path.relative_to(back).as_posix())
    print(f'package20: {len(steps)} of {len(steps)} steps carried out')


# --- what came back ---------------------------------------------------------------------------------------------------------------------

class Result:
    """One side's result archive. A missing file is a failed check, never an exception: the plan may have ended early."""

    def __init__(self, path, plan_text=None):
        self.files = {}
        with zipfile.ZipFile(path) as z:
            for info in z.infolist():
                self.files[info.filename.replace('\\', '/')] = z.read(info)
        self.side = self.json('side.json')
        self.same_plan = plan_text is None or self.side.get('plan') == hashlib.sha256(plan_text.encode()).hexdigest()

    def json(self, name):
        try:
            return json.loads(self.files[name].decode('utf-8-sig'))
        except (KeyError, ValueError):
            return {}

    def lines(self, ident):
        """The run's own lines, both streams, without the carriage returns of the Windows program."""
        return [line.rstrip('\r') for part in ('out', 'err')
                for line in self.files.get(f'{ident}.{part}', b'').decode('utf-8', 'replace').split('\n') if line.rstrip('\r')]

    def exit(self, ident):
        got = self.json(f'{ident}.json')
        return got.get('why') or got.get('exit', 'no result')

    def kept(self, name):
        """{path: (sha256, bytes or None)} of a kept folder."""
        rows = self.json(f'keep-{name}/index.json').get('files', [])
        return {r['path']: (r['sha'], self.files.get(f'keep-{name}/{n}') if r['kept'] else None) for n, r in enumerate(rows)}

    def data(self, name, path):
        return (self.kept(name).get(path) or (None, None))[1] or b''


def found(lines, pattern):
    """The first match of PATTERN in LINES, or None."""
    return next((m for m in (re.search(pattern, line) for line in lines) if m), None)


def world(lines, event, after=None):
    """The first `START world EVENT` line as a dict (the first behind an AFTER line when it is given); {} without one."""
    on = after is None
    for line in lines:
        m = re.match(r'pc_game: START world (\w+) (.*)', line)
        if m and on and m[1] == event:
            return dict(x.split('=', 1) for x in m[2].split() if '=' in x)
        on = on or bool(m and m[1] == after)
    return {}


def settings(data):
    """{section.key: value} of a settings file's set (not commented) lines; an option's own name for [options]."""
    got, section = {}, ''
    for line in data.decode('utf-8', 'replace').splitlines():
        m = re.fullmatch(r'\[(\w+)\]', line.strip())
        if m:
            section = m[1]
        elif re.match(r'[\w.]+\s*=', line):
            key, value = (x.strip() for x in line.split('=', 1))
            got[key if section == 'options' else f'{section}.{key}'] = value
    return got


def card_fault(data):
    """None for a whole card with one game save whose own checksums are right, else what is wrong."""
    if len(data) != 131072:
        return f'{len(data)} bytes'
    try:
        saves = savesum_check.check_card(data)
    except (ValueError, IndexError) as error:
        return str(error)
    return None if saves == [(SAVE, [])] else f'saves {[(name, len(bad)) for name, bad in saves]}'


def passes(lines):
    """[(pass, RAM hash, scale)] of --trace-passes."""
    return [(int(m[1]), m[2], int(m[3])) for m in (re.fullmatch(r'pc_game: pass (\d+) ram=([0-9a-f]+) scale=(\d+)', x) for x in lines) if m]


class Checks:
    def __init__(self):
        self.rows = []

    def same(self, name, got, want):
        """GOT has to be WANT; an empty WANT proves nothing and fails."""
        ok = got == want and want not in (None, '', b'', {}, [])
        self.rows.append((name, ok, f'{short(got)}' if ok else f'got {short(got)}, want {short(want)}'))

    def true(self, name, ok, detail):
        self.rows.append((name, bool(ok), short(detail)))


def short(value):
    if isinstance(value, bytes):
        return f'{len(value)} bytes {hashlib.sha256(value).hexdigest()[:12]}'
    text = str(value)
    return text if len(text) <= 300 else text[:300] + '...'


# --- the checks -------------------------------------------------------------------------------------------------------------------------

PLACE = ('entry', 'zenny', 'life', 'flags', 'items')


def ran(c, name, side, ident, frames):
    """The run ended by itself at its last pass: nothing below may be read from a run that stopped early."""
    lines = side.lines(ident)
    c.true(name, side.exit(ident) == 0 and f'pc_game: frames {frames} reached' in lines,
           f"exit {side.exit(ident)}; {'reached' if f'pc_game: frames {frames} reached' in lines else 'last line: ' + (lines or ['nothing'])[-1]}")
    return lines


def hashed(c, name, side, ident, data):
    """The --ramhash run ended by itself behind its last checkpoint, and that is the last one in its file DATA. The program rewrites the file at
    every checkpoint, so two runs that broke off at the same place leave equal files."""
    done = found(side.lines(ident), rf'^pc_game: ramhash: {LAST + 1} checkpoints written to ')
    try:
        last = [x['n'] for x in json.loads(data)['checkpoints']][-1]
    except (ValueError, KeyError, TypeError, IndexError):
        last = None
    c.true(name, side.exit(ident) == 0 and done and last == LAST,
           f"exit {side.exit(ident)}; {'all written' if done else 'last line: ' + (side.lines(ident) or ['nothing'])[-1]}; last checkpoint {last}")


# A save made in the opening ruin is listed as "Ocean Tower" since edf3fe9c0b, where 1.0 lists an empty slot: the label's page and the drawing
# lists' pages {page: (1.0.3, 2.0)} hold that name when the last two files are loaded. The candidate built without pc_save_label_install()
# has 1.0.3's own values there (m7-fin20win), so the name is the whole difference.
LISTED = {139: ('0af92a6f', '56c5bd1b'), 441: ('52f0f91d', '730571ef'), 442: ('b131ce7e', '982a83a4'), 473: ('1896c3f1', 'a4fcb96b'),
          474: ('f96b69e3', 'fda75535')}


RAM_HASH = re.compile(r'^[0-9a-f]{8}$')
RAM_PAGES = 512


def ram_file(data, label):
    """Parse and validate a --ramhash file: schema 1, checkpoints 0..LAST in order, each with 512 8-hex-digit page hashes.
    Returns (doc, None) or (None, fault_message_naming_label)."""
    if not isinstance(data, (bytes, bytearray, str)) or not data:
        return None, f'{label}: empty or missing RAM file'
    try:
        got = json.loads(data)
    except ValueError as e:
        return None, f'{label}: unreadable JSON ({e})'
    if not isinstance(got, dict):
        return None, f'{label}: root must be a JSON object'
    schema = got.get('schema')
    if type(schema) is not int or schema != 1:
        return None, f'{label}: expected schema 1, got {schema!r}'
    points = got.get('checkpoints')
    if not isinstance(points, list):
        return None, f'{label}: checkpoints must be a list'
    if len(points) != LAST + 1:
        return None, f'{label}: expected {LAST + 1} checkpoints (0..{LAST}), got {len(points)}'
    for i, point in enumerate(points):
        if not isinstance(point, dict):
            return None, f'{label}: checkpoint {i} must be an object'
        n = point.get('n')
        if type(n) is not int or n != i:
            return None, f'{label}: checkpoint {i} has n={n!r}, expected {i}'
        pages = point.get('pages')
        if not isinstance(pages, list) or len(pages) != RAM_PAGES:
            got_n = len(pages) if isinstance(pages, list) else type(pages).__name__
            return None, f'{label}: checkpoint {i} expected {RAM_PAGES} pages, got {got_n}'
        bad_page = next((idx for idx, h in enumerate(pages) if not isinstance(h, str) or not RAM_HASH.fullmatch(h)), None)
        if bad_page is not None:
            return None, f'{label}: checkpoint {i} page {bad_page} has invalid hash {pages[bad_page]!r}'
    return got, None


def with_name(data, label='u10-old-build/u10-same.hash'):
    """1.0.3's --ramhash file DATA as the new version has to write it: those five pages with the name in them, nothing else changed. None: unreadable."""
    got, err = ram_file(data, label)
    if err:
        return None
    for point in got['checkpoints']:
        pages = point['pages']
        if all(pages[n] == old for n, (old, _) in LISTED.items()):
            for n, (_, new) in LISTED.items():
                pages[n] = new
    return got


def same_ram(c, name, new, old, new_file='u10-new-build/u10-same.hash', old_file='u10-old-build/u10-same.hash'):
    got, new_err = ram_file(new, new_file)
    old_doc, old_err = ram_file(old, old_file)
    faults = [e for e in (new_err, old_err) if e]
    if faults:
        c.true(name, False, '; '.join(faults))
        return
    for point in old_doc['checkpoints']:
        pages = point['pages']
        if all(pages[n] == old_h for n, (old_h, _) in LISTED.items()):
            for n, (_, new_h) in LISTED.items():
                pages[n] = new_h
    other = [(p['n'], n) for p, q in zip(got['checkpoints'], old_doc['checkpoints'])
             for n, (x, y) in enumerate(zip(p['pages'], q['pages'])) if x != y]
    c.true(name, got == old_doc, f'other pages (checkpoint, page): {other}')


def continued(lines):
    """Where Continue put the player: the saved values at the load, and the pose of the first pass in the area."""
    spawn, placed = world(lines, 'spawn'), world(lines, 'placed', after='spawn')
    return {**{k: spawn.get(k) for k in PLACE}, 'pose': placed.get('pose')} if spawn and placed else {}


def chosen(lines):
    """What the START menu's save held: the entrance it wrote is where Continue has to put the player."""
    got = world(lines, 'choice')
    return {**{k: got.get(k) for k in PLACE}, 'pose': ','.join(got.get('entry', '').split(',')[2:])} if got else {}


def in_play(lines):
    """The pass where the loaded game's own play step begins, or None."""
    return next((int(m[1]) for m in (re.match(r'pc_game: main state 3 step 2 at pass=(\d+) ', x) for x in lines) if m and int(m[1]) > PLAY), None)


def playing(c, name, lines):
    c.true(name, in_play(lines), f'play from pass {in_play(lines)} on')


def keyed(c, name, side, ident, frames, saved):
    """The window run, played with the player's own key for OK: a card loads only when that key arrives."""
    lines = ran(c, f'{name}: the window ran to its end', side, ident, frames)
    c.true(f'{name}: the keys reached the window', side.json(f'{ident}.json').get('sent') == 2 * len(OK_KEYS) and
           side.json(f'{ident}.json').get('refused') == 0, side.json(f'{ident}.json'))
    c.same(f'{name}: the changed key chose Continue', continued(lines), saved)
    return lines


def picked(side, path):
    """The place of the plan's PATH on that side, as a settings file may write it."""
    return f"{side.side.get('root', '')}/{path}".replace('\\', '/')


def pressed(c, name, side, ident):
    """The published program's launcher opened, the actions of the plan were done, and Start closed it."""
    got = side.json(f'{ident}.json')
    did = [x[0] for x in got.get('did', [])]
    c.true(name, 'start' in did and not got.get('stuck') and newstart20.TITLE.fullmatch(got.get('title', '')),
           f"{got.get('title')}: {', '.join(did)}" + (f"; stuck at {got.get('stuck')}; it says {got.get('said')}" if got.get('stuck') else ''))
    return got


def written(c, name, side, keep, path):
    """The settings file is there with the disc PATH in it."""
    data = side.data(keep, f"{OWN[side.side.get('side') == 'windows']}/config-2.0.ini")
    c.same(name, settings(data).get('game.disc', 'no settings file' if not data else 'no disc').replace('\\', '/'), picked(side, path))


def new_side(c, name, side):
    """One system's first starts. The disc's place comes from the plan, the passes from a run without launcher, window or user folder."""
    disc = lambda name, at='disc': f'new/{name}/{at}/{DISC}'                # noqa: E731
    first = f"{OWN[side.side.get('side') == 'windows']}/config-2.0.ini"
    for home in ('', '-bare', '-folder'):
        c.true(f'new {name}{home}: the user folder is empty before it', 'files' in side.json(f'keep-new{home}-before/index.json') and
               not side.kept(f'new{home}-before'), sorted(side.kept(f'new{home}-before')) or 'no file')
    before = side.kept('new-file-before')
    c.true(f'new {name}-file: only the empty settings file is there before it', list(before) == [first] and before[first][1] == b'', sorted(before))
    pressed(c, f'new {name}: a disc is chosen and Start is pressed', side, 'new-first')
    written(c, f'new {name}: the settings file has the disc', side, 'new-first', disc('first'))
    plain = passes(ran(c, f'new {name}: the comparison run without a launcher', side, 'new-plain', FIRST))
    for ident, what in (('first', 'the game'), ('second', 'the second start')):
        if ident == 'second':
            pressed(c, f'new {name}: the second start knows the disc', side, 'new-second')
            written(c, f'new {name}: and keeps it', side, 'new-second', disc('first'))
        lines = ran(c, f'new {name}: {what} runs', side, f'new-{ident}', FIRST)
        c.true(f'new {name}: {what} has a window', found(lines, r'^pc_game: video=(?!dummy|offscreen)\S+ renderer='), (found(lines, r'^pc_game: video=.*') or ['none'])[0])
        c.same(f'new {name}: {what} plays the same passes', rams(passes(lines)), rams(plain))
    pressed(c, f'new {name}-bare: started without an argument', side, 'new-bare')
    written(c, f'new {name}-bare: the settings file has the disc', side, 'new-bare', disc('bare'))
    did = [x[0] for x in side.json('new-bare.json').get('did', [])]
    c.true(f'new {name}-bare: the game runs until its window is closed', side.exit('new-bare') == 0 and did[-1:] == ['close'],
           f"exit {side.exit('new-bare')}; {', '.join(did)}")
    for ident in ('folder', 'file'):
        pressed(c, f'new {name}-{ident}: a disc is chosen and Start is pressed', side, f'new-{ident}')
        written(c, f'new {name}-{ident}: the settings file has the disc', side, f'new-{ident}', disc(ident))
        ran(c, f'new {name}-{ident}: the game runs', side, f'new-{ident}', SHORT)
    got = pressed(c, f'new {name}-moved: the disc is chosen again', side, 'new-moved')
    c.true(f'new {name}-moved: the launcher says that the file is gone', 'file not found. Choose it again.' in got.get('said', []), got.get('said'))
    written(c, f'new {name}-moved: the settings file has the new place', side, 'new-moved', disc('first', 'again'))
    ran(c, f'new {name}-moved: the game runs', side, 'new-moved', SHORT)


def rams(rows):
    """Pass and RAM of each pass; how large it is drawn is the window's affair."""
    return digest([row[:2] for row in rows])


def judge_new(c, win, lin):
    new_side(c, 'windows', win)
    new_side(c, 'linux', lin)
    ours, theirs = (passes(side.lines('new-first')) for side in (win, lin))
    c.same('new: the first start plays the same passes on both systems', rams(ours), rams(theirs))
    c.same('new: and they are all there', [p for p, _, _ in ours], list(range(1, FIRST + 2)))


def judge_up10(c, win, lin):
    ini10, card10 = win.kept('u10-before').get(INI10), win.kept('u10-before').get(CARD10)
    made = found(win.lines('u10-make'), r'^pc_game: saved (\S+) on card 1 .*: result (\d+)')
    c.true('up10: 1.0.3 saved the game', win.exit('u10-make') == 0 and made and made[1] == SAVE and made[2] == '0' and not card_fault(win.data('u10-before', CARD10)),
           f"exit {win.exit('u10-make')}; {made[0] if made else 'no save'}")
    playing(c, 'up10: 1.0.3 plays its own save', ran(c, 'up10: 1.0.3 runs to its end', win, 'u10-old', PLAYS))
    first = ran(c, 'up10: the first start of the new version', win, 'u10-first', 30)
    c.true('up10: the first start says it took the settings over', found(first, r'settings copied once from the 1\.0 file'), 'the line is there')
    got = settings(win.data('u10-first', INI20))
    want = {f'{s}.{k}': v for s, rows in SET10.items() for k, v in rows.items()}
    c.same('up10: every changed setting was taken over', {k: got.get(k) for k in want}, want)
    c.same('up10: the disc was taken over', got.get('game.disc'), settings(win.data('u10-before', INI10)).get('game.disc'))
    lines = ran(c, 'up10: the new version plays, with the disc from the 1.0.3 settings', win, 'u10-play', PLAYS)
    here = continued(lines)
    c.same('up10: Continue has the zenny of the first fight', here.get('zenny'), ZENNY)
    old_ram, new_ram = win.data('u10-old-build', 'u10-same.hash'), win.data('u10-new-build', 'u10-same.hash')
    hashed(c, 'up10: 1.0.3 runs on to the saved area', win, 'u10-same-old', old_ram)
    hashed(c, 'up10: the new version runs on to the saved area', win, 'u10-same-new', new_ram)
    same_ram(c, 'up10: behind the load the RAM is the one 1.0.3 has, with the name of the place in the list', new_ram, old_ram)
    playing(c, 'up10: the loaded game is in play', lines)
    after = win.kept('u10-after')
    c.true('up10: the 1.0 settings and card are untouched', ini10 and card10 and after.get(INI10) == ini10 and after.get(CARD10) == card10,
           f'{short((ini10 or [None])[0])} {short((card10 or [None])[0])}')
    c.same('up10: the 2.0 card is whole', card_fault(win.data('u10-after', CARD20)) or 'whole', 'whole')
    keyed(c, 'up10 window', win, 'u10-keys', WINDOW, here)


def judge_up20(c, win, lin):
    before, after, moved = win.kept('u20-before'), win.kept('u20-after'), win.kept('u20-options')
    ran(c, 'up20: the older test build\'s Options page', win, 'u20-set', OPTIONS_END)
    chose = settings(win.data('u20-before', INI20))
    want = {**{f'keyboard.{k}': v for k, v in SET20['keyboard'].items()}, **SET20['options']}
    c.same('up20: it holds the player\'s choices', {k: chose.get(k) for k in want}, want)
    made = ran(c, 'up20: the older test build saved the game', win, 'u20-make', 7700)
    saved = chosen(made)
    c.same('up20: the save has the zenny of the first fight', saved.get('zenny'), ZENNY)
    c.same('up20: the older card is whole', card_fault(win.data('u20-before', CARD20)) or 'whole', 'whole')
    lines = ran(c, 'up20: the new version plays, with the disc from the settings', win, 'u20-play', PLAYS)
    c.same('up20: Continue has the saved zenny, life, items and place', continued(lines), saved)
    playing(c, 'up20: the loaded game is in play', lines)
    given = passes(ran(c, 'up20: the run with the settings given by hand', win, 'u20-given', PLAYS))
    other = passes(ran(c, 'up20: the run with the other scheme', win, 'u20-other', PLAYS))
    c.same('up20: the game runs by the scheme and game options of the file', digest(passes(lines)), digest(given))
    split = next((x[0] for x, y in zip(given, other) if x[1] != y[1]), None)
    c.true('up20: the other scheme alone plays another way', split and split > PLAY, f'from pass {split} on')
    c.true('up20: the settings and the card are untouched', before.get(INI20) and before.get(INI20) == after.get(INI20) and
           before.get(CARD20) and before.get(CARD20) == after.get(CARD20), f'{short((before.get(INI20) or [None])[0])}')
    ran(c, 'up20: the Options page', win, 'u20-options', OPTIONS_END)
    old, new = settings(win.data('u20-before', INI20)), settings(win.data('u20-options', INI20))
    c.same('up20: the Options page steps on from the player\'s sensitivity', new.get('controls.mouse_sensitivity'),
           str(int(SET20['options']['controls.mouse_sensitivity']) + 1))
    c.same('up20: and keeps the other settings', {k: new.get(k) for k in old if k != 'controls.mouse_sensitivity'},
           {k: v for k, v in old.items() if k != 'controls.mouse_sensitivity'})
    shown = keyed(c, 'up20 window', win, 'u20-keys', WINDOW, saved)
    c.true('up20 window: the High renderer draws', found(shown, r'^pc_game: video=windows renderer=vulkan '), found(shown, r'^pc_game: video=.*') or 'no renderer line')
    c.same('up20 window: every pass is drawn at 3x', sorted({x[2] for x in passes(shown)}), [3])


def digest(rows):
    return f'{len(rows)} passes {hashlib.sha256(repr(rows).encode()).hexdigest()[:16]}' if rows else ''


def path_ids(cue):
    return [row[0] for row in path_cases()] + ['long', 'long-profile', 'long-disc', 'locked-program'] + (['cue'] if cue else [])


def judge_paths(c, win, lin, cue=False):
    seed_lines = ran(c, 'paths: the save for these cases', win, 'paths-seed', 7700)
    saved, card = chosen(seed_lines), win.kept('paths-seed').get(CARD20)
    for ident in path_ids(cue):
        name = f'paths-{ident}'
        lines, kept = win.lines(name), win.kept(name)
        c.true(f'{name}: starts and runs', win.exit(name) == 0 and 'pc_game: frames 7000 reached' in lines, f"exit {win.exit(name)}; {(lines or ['nothing'])[-1]}")
        c.same(f'{name}: loads the save', continued(lines), saved)
        c.true(f'{name}: saves again, a whole card', card and kept.get(CARD20) and kept[CARD20] != card and not card_fault(win.data(name, CARD20)) and
               found(lines, r'START packing'), card_fault(win.data(name, CARD20)) or short(kept.get(CARD20, [''])[0]))
    for ident, words in (('locked-profile', LOCKED), ('moved-profile', MOVED), ('no-disc', NO_DISC), ('too-long', TOO_LONG)):
        lines = win.lines(f'paths-{ident}')
        c.true(f'paths-{ident}: ends with a message that says what to do', win.exit(f'paths-{ident}') == 2 and found(lines, words),
               f"exit {win.exit(f'paths-{ident}')}; {lines[-1] if lines else 'nothing'}")
    text = ' '.join(win.lines('paths-click'))
    c.true('paths-click: after a double click the message stays until Enter', win.json('paths-click.json').get('held') and win.exit('paths-click') == 2 and
           re.search(MOVED, text), f"held {win.json('paths-click.json').get('held')}, exit {win.exit('paths-click')}; {text[-300:]}")


# what the messages have to tell the player to do (src/pc/win/card_host_win.c, src/pc/game/pc_main.c)
LOCKED = r'setup error: .*Allow your user to change this folder'
MOVED = r'setup error: .*link to another folder.*Choose a memory card in the launcher'
TOO_LONG = r'setup error: data root: .*too long\. Move the folder to a shorter place'
NO_DISC = r'pc_game: .*gone.*: file not found\. Choose it again\.'


def judge_two(c, win, lin):
    before, a, b = win.kept('two-a-before'), win.kept('two-a'), win.kept('two-b')
    made = found(win.lines('two-make'), r'^pc_game: saved (\S+) on card 1 .*: result (\d+)')
    c.true('two: the older test build makes the save', win.exit('two-make') == 0 and made and made[1] == SAVE and made[2] == '0', made[0] if made else 'no save')
    ran(c, 'two: 1.0.3 plays while the new version starts for the first time', win, 'two-old', 9000)
    lines = win.lines('two-import')
    c.true('two: that first start says to close 1.0.3', win.exit('two-import') == 2 and found(lines, OPEN10), f"exit {win.exit('two-import')}; {(lines or ['nothing'])[-1]}")
    c.true('two: and makes no 2.0 card', before.get(CARD10) and win.kept('two-a-import').get(CARD10) == before[CARD10] and not win.kept('two-a-import').get(CARD20),
           sorted(win.kept('two-a-import')))
    ran(c, 'two: 1.0.3 plays beside the new version', win, 'two-old-again', 9000)
    lines = ran(c, 'two: the new version plays beside 1.0.3', win, 'two-new', 7000)
    c.same('two: from its own save', continued(lines), chosen(win.lines('two-first') + win.lines('two-second')))
    c.true('two: and saves', found(lines, r'START packing'), 'the save was packed' if found(lines, r'START packing') else 'no save')
    c.true('two: the 1.0 settings and card stay as they were', before.get(INI10) and before.get(INI10) == a.get(INI10) and before.get(CARD10) and
           before.get(CARD10) == a.get(CARD10), short((a.get(CARD10) or [''])[0]))
    c.same('two: the new version\'s card beside 1.0.3 is whole', card_fault(win.data('two-a', CARD20)) or 'whole', 'whole')
    c.same('two: its settings are the player\'s', settings(win.data('two-a', INI20)), settings(win.data('two-a-before', INI20)))
    codes = sorted(str(win.exit(x)) for x in ('two-first', 'two-second'))
    refused = [x for x in ('two-first', 'two-second') if win.exit(x) != 0]
    ended = [x for x in ('two-first', 'two-second') if 'pc_game: frames 7700 reached' in win.lines(x)]
    c.true('two: of two new copies one plays and the other says why not', codes == ['0', '2'] and len(ended) == 1 and ended != refused and found(win.lines(refused[0]), IN_USE),
           f"exits {codes}, to the end {ended}; {' | '.join(win.lines(refused[0])[-2:]) if refused else 'both played'}")
    c.same('two: the card both wanted is whole', card_fault(win.data('two-b', CARD20)) or 'whole', 'whole')
    c.same('two: and so are the settings', settings(win.data('two-b', INI20)), settings(win.data('two-a-before', INI20)))
    lines = ran(c, 'two: the profile plays on afterwards', win, 'two-alone', PLAYS)
    c.same('two: with the save of the copy that played', continued(lines), chosen(win.lines('two-first') + win.lines('two-second')))


IN_USE = r'setup error: .*card is already in use\. Close the other copy of the game first'
OPEN10 = r'setup error: .*1\.0 card is in use\. Close version 1\.0 of the game first'


def as_linux(c, win, lin, name, frames):
    """The run NAME is the Linux release program's, pass by pass. Returns the areas it was in."""
    lines = ran(c, f'{name}: the release program plays it to the end', win, name, frames)
    ran(c, f'{name}: the Linux release program plays it too', lin, name, frames)
    ours, theirs = passes(lines), passes(lin.lines(name))
    bad = next((x[0] for x, y in zip(ours, theirs) if x != y), None)
    c.true(f'{name}: every pass has the RAM of the Linux program', len(ours) > frames - 10 and len(ours) == len(theirs) and bad is None,
           f'{len(ours)} and {len(theirs)} passes, first difference {bad}, last {ours[-1][:2] if ours else None}')
    visits = [[x for x in side.lines(name) if re.match(r'pc_game: (stage visit|main state) ', x)] for side in (win, lin)]
    c.same(f'{name}: the same areas and states at the same passes', digest(visits[0]), digest(visits[1]))
    return [m.groups() for m in (re.search(r' pass=(\d+) stage=(\d+) .*area=(\d+)', x) for x in visits[0] if 'stage visit' in x) if m]


def where(win, name, visits):
    places = list(dict.fromkeys(f'{stage}/{area}' for _, stage, area in visits))
    return f"{win.json(f'{name}.json').get('seconds')} s on Windows; stage/area {' '.join(places)}; last visit {visits[-1] if visits else None}"


def judge_route(c, win, lin, frames=ROUTE):
    visits = as_linux(c, win, lin, 'route', frames)
    c.true('route: it plays in the first ruin', visits and visits[-1][1:] == ('0', '1'), where(win, 'route', visits))


def judge_far(c, win, lin, frames=ROUTE):
    visits = as_linux(c, win, lin, 'far', min(FAR, frames))
    c.true('far: it arrives in stage 12', visits and visits[-1][1] == '12', where(win, 'far', visits))


# --- the planted faults -----------------------------------------------------------------------------------------------------------------

class Fault:
    """STEP put into the plan before (or behind) the run or keep NAME, or EDIT done to that run. RED: how the names of the checks that have
    to fail begin; no other check may."""

    def __init__(self, name, red, step=None, edit=None, behind=False):
        self.name, self.red, self.step, self.edit, self.behind = name, red, step, edit, behind

    def plant(self, p):
        for n, step in enumerate(p.steps):
            if self.name in [step.get('name'), *(r['id'] for r in step.get('runs', []))]:
                if self.edit:
                    self.edit(next(r for r in step['runs'] if r['id'] == self.name))
                else:
                    p.steps.insert(n + self.behind, {**(self.step(p) if callable(self.step) else self.step), 'case': step['case']})
                return
        raise SetupError(f'no step {self.name} in this plan')


def damaged(path):
    """One byte of the save itself, the low byte of its zenny, turned over: the card's own checksums no longer fit."""
    return {'op': 'flip', 'to': path, 'at': 0x2184}


def other_press(run):
    """The route's inputs without the first file: the game goes another way."""
    n = run['args'].index('--press-file')
    del run['args'][n:n + 2]


def on_both(*names):
    return [f'new {side}{name}' for side in ('windows', 'linux') for name in names]


FAULTS = {
    # the folder takes no new file: the shape of the fault every new Windows player of 2.0-test5.2 met, whose own package is the other control
    'new-refused': Fault('new-first', on_both(': a disc is chosen', ': the settings file has', ': the game', ': the second start', ': and keeps', '-moved') +
                         ['new: the first start', 'new: and they'], lambda p: {'op': 'deny', 'to': f'new/first/home/{OWN[p.windows].rpartition("/")[0]}'}),
    # the same in the other first states: nothing may be written where the settings go
    **{f'new-{name}-refused': Fault(f'new-{name}', on_both(*(f'-{name}: {what}' for what in ('started' if name == 'bare' else 'a disc is chosen', 'the settings file has', 'the game'))),
                                    lambda p, name=name: {'op': 'deny', 'to': f'new/{name}/home/' + (OWN[p.windows].rpartition('/')[0] if name == 'bare' else OWN[p.windows])})
       for name in ('bare', 'folder', 'file')},
    'new-left': Fault('new-before', on_both(': the user folder is empty'), lambda p: {
        'op': 'write', 'to': f'new/first/home/{OWN[p.windows]}/config-2.0.ini', 'text': ini('@new/first/disc/' + DISC, {})}),
    'new-forgotten': Fault('new-second', on_both(': the second start', ': and keeps', '-moved'),
                           lambda p: {'op': 'write', 'to': f'new/first/home/{OWN[p.windows]}/config-2.0.ini', 'text': ''}),
    'new-not-moved': Fault('new-moved', on_both('-moved'), {'op': 'disc', 'to': 'new/first/disc/' + DISC, 'file': DISC}),
    'up10-card': Fault('u10-first', ['up10: Continue has', 'up10: 1.0.3 runs on', 'up10: the new version runs on', 'up10: the loaded game', 'up10: the 1.0 settings and card', 'up10: the 2.0 card', 'up10 window: the changed key'], damaged(f'u10/home/{CARD10}')),
    'up10-settings': Fault('u10-first', ['up10: every changed setting', 'up10: the 1.0 settings and card', 'up10 window: the changed key'],
                           {'op': 'write', 'to': f'u10/home/{INI10}', 'text': ini('@u10/disc/' + DISC, {'keyboard': {'cross': 'Z'}})}),
    'up20-card': Fault('u20-play', ['up20: Continue has', 'up20: the loaded game', 'up20: the other scheme', 'up20: the settings and the card',
                                    'up20 window: the changed key'], damaged(f'u20/home/{CARD20}')),
    'up20-settings': Fault('u20-play', ['up20: the game runs by', 'up20: the settings and the card', 'up20: the Options page steps on', 'up20: and keeps',
                                       'up20 window: the changed key', 'up20 window: the High', 'up20 window: every pass'], {'op': 'write', 'to': f'u20/home/{INI20}', 'text': ini('@u20/disc/' + DISC, {})}),
    'path-disc-moved': Fault('paths-disc-japanese', ['paths-disc-japanese'], {'op': 'move', 'from': 'paths/disc-japanese/' + NAMES['japanese'],
                                                                           'to': 'paths/disc-japanese/elsewhere'}),
    'path-card': Fault('paths-all', ['paths-all: loads', 'paths-all: saves'], damaged(f'paths/all/{ALL} home/{CARD20}')),
    'path-unlocked': Fault('paths-locked-profile', ['paths-locked-profile'], {'op': 'allow', 'to': 'paths/locked-profile/home'}),
    'path-disc-there': Fault('paths-no-disc', ['paths-no-disc'], {'op': 'disc', 'to': 'paths/no-disc/gone/' + DISC, 'file': DISC}),
    'path-shorter': Fault('paths-too-long', ['paths-too-long'],
                          edit=lambda run: run.update(program='paths/seed/' + '/'.join(run['program'].split('/')[-2:]))),
    'path-click': Fault('paths-click', ['paths-click'], edit=lambda run: run.update(home='paths/program-space/home')),
    'two-import': Fault('two-import', ['two: that first start'], edit=lambda run: run.update(home='two/b')),
    'two-made': Fault('two-import', ['two: and makes no'], {'op': 'copy', 'from': f'two/a/{CARD10}', 'to': f'two/a/{CARD20}'}, behind=True),
    'two-card10': Fault('two-new', ['two: the 1.0 settings and card'], damaged(f'two/a/{CARD10}'), behind=True),
    'two-card20': Fault('two-new', ['two: the new version\'s card'], damaged(f'two/a/{CARD20}'), behind=True),
    'two-apart': Fault('two-second', ['two: of two new copies'], edit=lambda run: run.update(home='two/c')),
    'route-presses': Fault('route', ['route: every pass', 'route: the same areas', 'route: it plays in'], edit=other_press),
    'far-presses': Fault('far', ['far: every pass', 'far: the same areas', 'far: it arrives'], edit=other_press),
}


# --- the commands -----------------------------------------------------------------------------------------------------------------------

def judge(cases, win, lin, cue=False, route_frames=ROUTE, new=None):
    """LIN: the Linux side of the routes; NEW: that of the case `new`, which needs a hidden screen and is a job of its own."""
    c = Checks()
    c.true('every step of the plan was carried out', win.same_plan and win.side.get('steps') and not win.side.get('notes'), win.side.get('notes') or win.side.get('steps'))
    c.same('the Windows user\'s own player folder', win.side.get('own_after'), win.side.get('own_before'))
    if new:
        c.true('every step of the Linux plan was carried out', new.same_plan and new.side.get('steps') and not new.side.get('notes'), new.side.get('steps'))
    for case in cases:
        extra = {'paths': (cue,), 'route': (route_frames,), 'far': (route_frames,)}.get(case, ())
        globals()[f'judge_{case}'](c, win, new if case == 'new' else lin, *extra)
    return c.rows


def verdict(rows, faults=()):
    """Print a line per check; 0 when all hold. With planted FAULTS: 0 when exactly the checks they name are red."""
    red = [name for name, ok, _ in rows if not ok]
    for name, ok, detail in rows:
        print(f"package20: {name}: {'ok' if ok else 'FAIL'} ({detail})")
    if faults:
        due = [r for f in faults for r in FAULTS[f].red]
        good = all(any(x.startswith(r) for x in red) for r in due) and all(any(x.startswith(r) for r in due) for x in red)
        print(f"package20: planted {', '.join(faults)}: {'every named check is red, no other' if good else f'NOT CAUGHT as named: {red}, want {due}'}")
        return int(not good)
    print(f"package20: {'FAIL' if red or not rows else 'PASS'} ({len(rows)} checks, {len(red)} failed)")
    return int(bool(red) or not rows)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('side', choices=['linux'])
    ap.add_argument('plan', type=Path)
    ap.add_argument('--zips', type=Path, required=True, help='the folder with the release archives')
    ap.add_argument('--disc', type=Path, required=True)
    ap.add_argument('--out', type=Path, required=True)
    args = ap.parse_args(argv)
    try:
        linux(args.plan, args.zips, args.disc.resolve(strict=True), args.out)
    except (OSError, ValueError, SetupError, tarfile.TarError) as error:
        print(f'package20: {error}', file=sys.stderr)
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main())
