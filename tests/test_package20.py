"""tools/pc/win/package20.py: the plan both sides carry out, the Linux side with a stand-in program, and the rules, each with what turns it red.
No game data: every log, card and archive here is made up."""
import io
import json
from pathlib import Path
import re
import subprocess
import sys
import tarfile
import zipfile

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/pc/win'))
import package20 as pk  # noqa: E402
import player20_run as p20  # noqa: E402

SCRIPT = (ROOT / 'tools/pc/win/package20.ps1').read_text(encoding='ascii')
FRAMES = 40
DIR = r'C:\MML1\mml-test'
PROGRAMS = {k: (Path(f'{k}.zip'), f'mml-{k}/Mega Man Legends.exe') for k in ('new', 'old10', 'old20')}


def a_plan(cases=pk.CASES, windows=True, cue=True, faults=()):
    return pk.plan(PROGRAMS, windows, cases, cue=cue, route_frames=FRAMES, faults=faults)


def card(fill):
    """A whole card with one made-up save whose checksums are right."""
    import mcd_ref
    import savesum_check
    c = mcd_ref.Card()
    c.fresh()
    _, first = c.create(pk.SAVE, 1)
    assert c.write(first, 0, savesum_check.seal(bytes((i * 7 + fill) & 0xFF for i in range(0x1F00)))) == 'OK'
    return bytes(c.img)


ENTRY = 'entry=0,1,10,-1,20,99'
VALUES = 'life=80 zenny=20 flags=ab items=cd'


ROOTS = {'windows': 'C:\\MML1\\mml-test\\p20', 'linux': '/tmp/x/p20'}
TITLE = 'Mega Man Legends 2.0 (0123456789ab)'


def trace_of(frames, letter='a', scale=1):
    return [f'pc_game: pass {n} ram={letter}{n:015x} scale={scale}' for n in range(1, frames + 2)]


def person_lines(run):
    out = ['pc_game: video=x11 renderer=opengl startup=1']
    if not run['args']:
        return out
    frames = int(run['args'][run['args'].index('--frames') + 1])
    return out + trace_of(frames, scale=2) + [f'pc_game: frames {frames} reached']


def place(side, path):
    """PATH of the plan as the program of that side writes it."""
    full = f'{ROOTS[side]}/{path}'
    return full.replace('/', '\\') if side == 'windows' else full


def lines_of(run):
    """What a good run of the plan prints."""
    if 'do' in run:
        return person_lines(run)
    ident, out = run['id'], []
    if run['window']:
        out.append('pc_game: video=windows renderer=vulkan (a card)')
    if ident in ('u10-make', 'two-make'):
        return [f'pc_game: saved {pk.SAVE} on card 1 at pass=3451 cd=32: result 0']         # it ends with the save, before its last pass
    if ident == 'u10-first':
        out.append('pc_game: settings copied once from the 1.0 file A to B')
    if ident in ('u20-make', 'paths-seed', 'two-first'):
        out += [f'pc_game: START world choice {ENTRY} pose=1,2,3,4 {VALUES}', 'pc_game: START packing entrance for stage=0']
    elif not re.search('make|first$|options|set$|route|far', ident):
        out += [f'pc_game: START world placed entry=0,0,0,0,0,0 pose=0,0,0,0 life=80 zenny=0 flags=1 items=1',
                f'pc_game: START world spawn {ENTRY} pose=0,0,0,0 {VALUES}', f'pc_game: START world placed {ENTRY} pose=10,-1,20,99 {VALUES}',
                'pc_game: main state 3 step 2 at pass=202 cd=6', 'pc_game: main state 3 step 2 at pass=2300 cd=11']
        if ident.startswith('paths-') or ident == 'two-new':
            out.append('pc_game: START packing entrance for stage=0')
    if ident in ('route', 'far'):
        out += ['pc_game: stage visit pass=7 stage=1 win=20 area=0 play=0', f"pc_game: stage visit pass=9 {'stage=12 win=31 area=0' if ident == 'far' else 'stage=0 win=20 area=1'} play=0",
                'pc_game: main state 1 step 0 at pass=8 cd=3']
    if '--trace-passes' in run['args']:
        out += [f"pc_game: pass {n} ram={'f' if ident == 'u20-other' and n > 2350 else 'a'}{n:015x} scale={3 if run['window'] else 1}" for n in range(1, run['frames'] + 2)]
    if '--ramhash' in run['args']:
        return out + ['pc_game: ramhash: 12 checkpoints written to C:/p20/build/u10-same.hash']         # it ends there, before its last pass
    return out + [f"pc_game: frames {run['frames']} reached"]


REFUSED = {
    'paths-locked-profile': 'pc_game: setup error: --card1: H/card1-2.0.mcd: Windows does not let the game write here. Allow your user to change '
                            'this folder and its files, or choose another memory card in the launcher',
    'paths-moved-profile': 'pc_game: setup error: --card1: H: this is a link to another folder, not a folder, or too deep. Choose a memory card in '
                           'the launcher whose folders are all real ones',
    'paths-too-long': "pc_game: setup error: data root: the path of the game's folder is too long. Move the folder to a shorter place, such as C:\\Games",
    'paths-no-disc': 'pc_game: C:\\p20\\gone\\D.chd: file not found. Choose it again.',
    'two-second': 'pc_game: setup error: --card1: card1-2.0.mcd: the card is already in use. Close the other copy of the game first',
    'two-import': 'pc_game: setup error: --card1: card1.mcd: the 1.0 card is in use. Close version 1.0 of the game first'}
REFUSED['paths-click'] = REFUSED['paths-moved-profile'] + '\n\nPress Enter to close this window.'


def ini_text(rows, disc='D.chd', **options):
    return pk.ini(disc, {**rows, 'options': {**rows.get('options', {}), **options}} if options else rows).encode()


def good(text, side):
    """{file: bytes} of a result archive in which every check holds."""
    plan = json.loads(text)
    files = {'side.json': json.dumps({'side': side, 'root': ROOTS[side], 'steps': len(plan['steps']), 'notes': [], 'own_before': 'x', 'own_after': 'x',
                                      'plan': pk.hashlib.sha256(text.encode()).hexdigest()}).encode()}
    for step in plan['steps']:
        for run in step.get('runs', []):
            ident = run['id']
            done = {'exit': 0, 'why': '', 'seconds': 1, 'sent': len(run['keys']), 'refused': 0}
            if 'do' in run:
                done.update(did=[[a['do'], 1.0] for a in run['do']], stuck='', title=TITLE,
                            said=['file not found. Choose it again.' for a in run['do'] if a['do'] == 'read'])
            said = lines_of(run)
            if ident in REFUSED:
                done['exit'], said = 2, [REFUSED[ident]]
            if step['op'] == 'click':
                done['held'] = True
            files[f'{ident}.out'] = '\r\n'.join(said).encode() + b'\r\n'
            files[f'{ident}.err'] = b''
            files[f'{ident}.json'] = json.dumps(done).encode()
        if step['op'] == 'keep':
            keep(files, step['name'], folder(step['name'], side))
    return files


def hash_file(last=11, word='1f116dc5', new=False, **other):
    """A --ramhash file with the checkpoints 0 to LAST; the last two hold the five pages as MJS 261230-124710-59f57f wrote them on Windows,
    1.0.3's or the NEW version's. OTHER: p<checkpoint>_<page>=value."""
    points = [{'n': n, 'pages': [word] * 512} for n in range(last + 1)]
    for point in points[10:]:
        for page, old, listed in ((139, '0af92a6f', '56c5bd1b'), (441, '52f0f91d', '730571ef'), (442, 'b131ce7e', '982a83a4'),
                                  (473, '1896c3f1', 'a4fcb96b'), (474, 'f96b69e3', 'fda75535')):
            point['pages'][page] = listed if new else old
    for key, value in other.items():
        point, page = key[1:].split('_')
        points[int(point)]['pages'][int(page)] = value
    return json.dumps({'schema': 1, 'checkpoints': points}).encode()


def new_ini(side):
    return f"{pk.OWN[side == 'windows']}/config-2.0.ini"


def folder(name, side='windows'):
    """What a kept folder holds after good runs."""
    if name.startswith('new-'):
        if name.endswith('-before'):
            return {new_ini(side): b''} if name == 'new-file-before' else {}
        return {new_ini(side): pk.ini(place(side, f"new/{'first/again' if name == 'new-moved' else 'first/disc' if name == 'new-second' else name[4:] + '/disc'}/{pk.DISC}"), {}).encode()}
    old, new = card(1), card(2)
    nine, ten = ({'controls.mouse_sensitivity': n} for n in ('9', '10'))
    if name.startswith('u10-') and name.endswith('build'):
        return {'u10-same.hash': hash_file(new=name == 'u10-new-build')}
    if name == 'u10-before':
        return {pk.INI10: ini_text(pk.SET10), pk.CARD10: old}
    if name.startswith('u10'):
        return {pk.INI10: ini_text(pk.SET10), pk.CARD10: old, pk.INI20: ini_text(pk.SET10), pk.CARD20: old}
    if name.startswith('u20'):
        return {pk.INI20: ini_text(pk.SET20, **(ten if name == 'u20-options' else nine)), pk.CARD20: old}
    if name == 'paths-seed':
        return {pk.CARD20: old}
    if name.startswith('paths-'):
        return {pk.CARD20: new}
    got = {pk.INI10: ini_text(pk.SET10), pk.CARD10: old, pk.INI20: ini_text(pk.SET20)}
    return got if name in ('two-a-before', 'two-a-import') else {**got, pk.CARD20: new}


def keep(files, name, content):
    for key in [k for k in files if k.startswith(f'keep-{name}/')]:
        del files[key]
    rows = []
    for n, (path, data) in enumerate(content.items()):
        files[f'keep-{name}/{n}'] = data
        rows.append({'path': path, 'size': len(data), 'sha': pk.hashlib.sha256(data).hexdigest(), 'kept': True})
    files[f'keep-{name}/index.json'] = b'\xef\xbb\xbf' + json.dumps({'files': rows}).encode()       # as Windows PowerShell writes UTF-8


def result(tmp_path, name, files, text):
    path = tmp_path / name
    with zipfile.ZipFile(path, 'w') as z:
        for key, data in files.items():
            z.writestr(key.replace('/', '\\') if name.startswith('win') else key, data)        # as .NET on Windows names them
    return pk.Result(path, text)


class Both(dict):
    """The Linux side of the routes; `new` is that of the first starts, a job of its own."""


def judged(tmp_path, change=None, cases=pk.CASES):
    text, linux_text, new_text = a_plan(cases), a_plan(['route', 'far'], windows=False), a_plan(['new'], windows=False)
    win, lin = good(text, 'windows'), Both(good(linux_text, 'linux'))
    lin.new = good(new_text, 'linux')
    if change:
        change(win, lin)
    rows = pk.judge(cases, result(tmp_path, 'win.zip', win, text), result(tmp_path, 'linux.zip', lin, linux_text), cue=True, route_frames=FRAMES,
                    new=result(tmp_path, 'new.zip', lin.new, new_text))
    return rows, {name for name, ok, _ in rows if not ok}


def test_every_check_holds_in_a_good_result(tmp_path):
    rows, red = judged(tmp_path)
    assert not red, red
    assert len({name for name, _, _ in rows}) == len(rows) > 100          # one name, one check
    assert pk.verdict(rows) == 0


def where(ident, win, lin):
    """`lin:` the routes' Linux side, `new:` that of the first starts, else Windows."""
    return {'lin': lin, 'new': getattr(lin, 'new', None)}.get(ident[:3] if ident[3:4] == ':' else '', win), ident[4 * (ident[3:4] == ':'):]


def said(ident, old, new, stream='out'):
    """The run IDENT printed NEW instead of OLD (a regular expression)."""
    def change(win, lin):
        side, key = where(ident, win, lin)
        text = side[f'{key}.{stream}'].decode()
        got, n = re.subn(old, new, text, flags=re.M)
        assert n, (ident, old)
        side[f'{key}.{stream}'] = got.encode()
    return change


def in_folder(ident, content):
    """The kept folder held CONTENT (or what it makes of the good one)."""
    def change(win, lin):
        side, key = where(ident, win, lin)
        keep(side, key, content(folder(key, 'linux' if ident != key else 'windows')) if callable(content) else content)
    return change


def left(name, path, data):
    """The kept folder NAME held DATA under PATH (None: no such file)."""
    def change(win, lin):
        content = folder(name)
        assert path in content or data is not None
        content[path] = data(content[path]) if callable(data) else data
        keep(win, name, {k: v for k, v in content.items() if v is not None})
    return change


def ended(ident, **kw):
    def change(win, lin):
        side, key = where(ident, win, lin)
        side[f'{key}.json'] = json.dumps({**json.loads(side[f'{key}.json']), **kw}).encode()
    return change


def cut_off(ident, after):
    """The run IDENT was stopped at its time limit behind the line AFTER, as package20.ps1 (Finish-Runs) records it."""
    def change(win, lin):
        head, line, _ = win[f'{ident}.out'].decode().partition(after)
        assert line, (ident, after)
        win[f'{ident}.out'], win[f'{ident}.err'] = (head + line).encode(), b''
        ended(ident, exit=-1, why='limit')(win, lin)
    return change


def both(*changes):
    return lambda win, lin: [change(win, lin) for change in changes]


def side_says(**kw):
    def change(win, lin):
        win['side.json'] = json.dumps({**json.loads(win['side.json']), **kw}).encode()
    return change


def torn(data):
    return data[:0x2184] + bytes([data[0x2184] ^ 0xFF]) + data[0x2185:]


def option(key, value):
    return lambda data: re.sub(rf'(?m)^{re.escape(key)}=.*$', f'{key}={value}', data.decode()).encode()


R = r'pc_game: frames \d+ reached'
SPAWN = r'(START world spawn .*)zenny=20'
SAME_RAM = 'up10: behind the load the RAM is the one 1.0.3 has, with the name of the place in the list'


def broken(change):
    """The --ramhash file with CHANGE(its checkpoints) made; its last checkpoint and the program's log stay as they are."""
    def edit(data):
        got = json.loads(data)
        change(got['checkpoints'])
        return json.dumps(got).encode()
    return edit


def swap(points):
    points[3], points[4] = points[4], points[3]


# files with a hole in them (review of m7-fin20win): on one side, on the other, and on both alike, where the files are equal
HOLES = {'a checkpoint is missing': lambda p: p.pop(5), 'a checkpoint is there twice': lambda p: p.insert(5, p[5]), 'two checkpoints change places': swap,
         'a checkpoint has no pages': lambda p: p[5].update(pages=[]), 'a checkpoint lacks one page': lambda p: p[5]['pages'].pop(),
         'a page is no hash': lambda p: p[5]['pages'].__setitem__(7, None)}
# what is wrong in the result, and the only checks it may turn red
WRONG = {
    'a step failed': (side_says(notes=['step 3 unpack: no']), {'every step of the plan was carried out'}),
    'another plan ran': (side_says(plan='0'), {'every step of the plan was carried out'}),
    'the user\'s folder changed': (side_says(own_after='y'), {'the Windows user\'s own player folder'}),
    '10 save failed': (said('u10-make', 'result 0', 'result 1'), {'up10: 1.0.3 saved the game'}),
    '10 old stops': (said('u10-old', R, 'x'), {'up10: 1.0.3 runs to its end'}),
    '10 old stays at the title': (said('u10-old', 'pass=2300', 'pass=1900'), {'up10: 1.0.3 plays its own save'}),
    '10 first start fails': (ended('u10-first', exit=2), {'up10: the first start of the new version'}),
    '10 silent import': (said('u10-first', 'settings copied once', 'x'), {'up10: the first start says it took the settings over'}),
    '10 a setting lost': (left('u10-first', pk.INI20, option('volume', '100')), {'up10: every changed setting was taken over'}),
    '10 the disc lost': (left('u10-first', pk.INI20, option('disc', 'E.chd')), {'up10: the disc was taken over'}),
    '10 new stops': (ended('u10-play', why='limit', exit=-1), {'up10: the new version plays, with the disc from the 1.0.3 settings'}),
    **{f'10 other RAM: {what}': (left('u10-new-build', 'u10-same.hash', data), {'up10: behind the load the RAM is the one 1.0.3 has, with the name of the place in the list'})
       for what, data in {'everywhere': hash_file(new=True, word='2f116dc5'), 'the list as in 1.0': hash_file(),
                          'one listed page as in 1.0': hash_file(new=True, p11_442='b131ce7e'), 'a listed page with a third value': hash_file(new=True, p10_139='00000001'),
                          'the page beside a listed one': hash_file(new=True, p11_440='00000001'), 'a listed page before the list': hash_file(new=True, p9_139='56c5bd1b'),
                          'another header': hash_file(new=True).replace(b'"schema": 1', b'"schema": 2')}.items()},
    **{f'10 RAM file, {who}: {what}': (both(*[left(f'u10-{x}-build', 'u10-same.hash', broken(change)) for x in sides]), {SAME_RAM})
       for what, change in HOLES.items() for who, sides in {'1.0.3': ['old'], 'the new version': ['new'], 'both alike': ['old', 'new']}.items()},
    '10 other RAM: 1.0.3 has a third value': (left('u10-old-build', 'u10-same.hash', hash_file(p11_474='00000001')),
                                              {'up10: behind the load the RAM is the one 1.0.3 has, with the name of the place in the list'}),
    '10 old save is stopped behind the save': (ended('u10-make', exit=-1, why='limit'), {'up10: 1.0.3 saved the game'}),
    '10 old comparison is stopped': (cut_off('u10-same-old', 'cd=11'), {'up10: 1.0.3 runs on to the saved area'}),
    '10 new comparison is stopped': (cut_off('u10-same-new', 'cd=11'), {'up10: the new version runs on to the saved area'}),
    '10 old comparison crashes behind its last line': (ended('u10-same-old', exit=3), {'up10: 1.0.3 runs on to the saved area'}),
    '10 new comparison crashes behind its last line': (ended('u10-same-new', exit=3), {'up10: the new version runs on to the saved area'}),
    '10 both comparisons end early, alike': (both(*[f for x in ('old', 'new') for f in (
        said(f'u10-same-{x}', '^pc_game: ramhash: 12 .*$', 'x'), left(f'u10-{x}-build', 'u10-same.hash', hash_file(last=7)))]),
        {'up10: 1.0.3 runs on to the saved area', 'up10: the new version runs on to the saved area', SAME_RAM}),
    '10 both files stop early, alike': (both(*[left(f'u10-{x}-build', 'u10-same.hash', hash_file(last=10, new=x == 'new')) for x in ('old', 'new')]),
                                        {'up10: 1.0.3 runs on to the saved area', 'up10: the new version runs on to the saved area', SAME_RAM}),
    '10 not in play': (said('u10-play', 'pass=2300', 'pass=1900'), {'up10: the loaded game is in play'}),
    '10 the 1.0 card written': (left('u10-after', pk.CARD10, torn), {'up10: the 1.0 settings and card are untouched'}),
    '10 the 1.0 settings written': (left('u10-after', pk.INI10, option('volume', '9')), {'up10: the 1.0 settings and card are untouched'}),
    '10 the 2.0 card torn': (left('u10-after', pk.CARD20, torn), {'up10: the 2.0 card is whole'}),
    '10 window stops': (said('u10-keys', R, 'x'), {'up10 window: the window ran to its end'}),
    '10 a key refused': (ended('u10-keys', refused=1), {'up10 window: the keys reached the window'}),
    '10 the key does nothing': (said('u10-keys', 'START world', 'x'), {'up10 window: the changed key chose Continue'}),
    '20 old options page': (ended('u20-set', exit=2), {'up20: the older test build\'s Options page'}),
    '20 old save stops': (said('u20-make', R, 'x'), {'up20: the older test build saved the game'}),
    '20 the old card torn': (left('u20-before', pk.CARD20, lambda d: d[:-1]), {'up20: the older card is whole', 'up20: the settings and the card are untouched'}),
    '20 new stops': (said('u20-play', R, 'x'), {'up20: the new version plays, with the disc from the settings'}),
    '20 another place': (said('u20-play', 'pose=10,-1,20', 'pose=11,-1,20'), {'up20: Continue has the saved zenny, life, items and place'}),
    '20 other zenny': (said('u20-play', SPAWN, r'\1zenny=21'), {'up20: Continue has the saved zenny, life, items and place'}),
    '20 not in play': (said('u20-play', 'pass=2300', 'pass=1900'), {'up20: the loaded game is in play'}),
    '20 the options unused': (said('u20-play', '^(pc_game: pass 2900 ram=)a', r'\1b'), {'up20: the game runs by the scheme and game options of the file'}),
    '20 options without effect': (said('u20-other', 'ram=f', 'ram=a'), {'up20: the other scheme alone plays another way'}),
    '20 the other scheme is stopped behind the first difference': (cut_off('u20-other', f'pc_game: pass 2351 ram=f{2351:015x} scale=1'),
                                                                   {'up20: the run with the other scheme'}),
    '20 the other scheme crashes behind its last pass': (ended('u20-other', exit=3), {'up20: the run with the other scheme'}),
    '20 the given settings are stopped': (cut_off('u20-given', f'pc_game: pass 2351 ram=a{2351:015x} scale=1'), {
        'up20: the run with the settings given by hand', 'up20: the game runs by the scheme and game options of the file'}),
    '20 the given settings are stopped behind the last pass': (ended('u20-given', exit=-1, why='limit'), {'up20: the run with the settings given by hand'}),
    '20 the settings written': (left('u20-after', pk.INI20, option('controls.scheme', '2.0')), {'up20: the settings and the card are untouched'}),
    '20 the card written': (left('u20-after', pk.CARD20, torn), {'up20: the settings and the card are untouched'}),
    '20 options page stops': (said('u20-options', R, 'x'), {'up20: the Options page'}),
    '20 stepped from the default': (left('u20-options', pk.INI20, option('controls.mouse_sensitivity', '6')),
                                    {'up20: the Options page steps on from the player\'s sensitivity'}),
    '20 a setting dropped': (left('u20-options', pk.INI20, option('graphics.resolution', '1x')), {'up20: and keeps the other settings'}),
    '20 the original renderer': (said('u20-keys', 'renderer=vulkan', 'renderer=original'), {'up20 window: the High renderer draws'}),
    '20 one pass at 1x': (said('u20-keys', '^(pc_game: pass 77 .*)scale=3', r'\1scale=1'), {'up20 window: every pass is drawn at 3x'}),
    '20 window stops': (ended('u20-keys', exit=1), {'up20 window: the window ran to its end'}),
    '20 a key not sent': (ended('u20-keys', sent=3), {'up20 window: the keys reached the window'}),
    '20 the key does nothing': (said('u20-keys', 'START world', 'x'), {'up20 window: the changed key chose Continue'}),
    '20 a choice not stored': (left('u20-before', pk.INI20, option('keyboard', 'x') and option('cross', 'X')),
                               {'up20: it holds the player\'s choices', 'up20: the settings and the card are untouched', 'up20: and keeps the other settings'}),
    '20 a save without the fight': (said('u20-make', 'zenny=20', 'zenny=0'), {
        'up20: the save has the zenny of the first fight', 'up20: Continue has the saved zenny, life, items and place',
        'up20 window: the changed key chose Continue'}),
    '10 a load without the fight': (said('u10-play', 'zenny=20', 'zenny=0'), {'up10: Continue has the zenny of the first fight',
                                                                            'up10 window: the changed key chose Continue'}),
    'path seed stops': (said('paths-seed', R, 'x'), {'paths: the save for these cases'}),
    'path locked, silent': (said('paths-locked-profile', 'Allow your user', 'x'), {'paths-locked-profile: ends with a message that says what to do'}),
    'path locked, but plays': (ended('paths-locked-profile', exit=0), {'paths-locked-profile: ends with a message that says what to do'}),
    'path moved, 2.0-test5.2\'s words': (said('paths-moved-profile', 'H: .*', 'H: card directory is a reparse point, not a directory, or too deep'),
                                        {'paths-moved-profile: ends with a message that says what to do'}),
    'path too long, silent': (said('paths-too-long', 'Move the folder', 'x'), {'paths-too-long: ends with a message that says what to do'}),
    'path no disc, silent': (said('paths-no-disc', 'file not found', 'x'), {'paths-no-disc: ends with a message that says what to do'}),
    'path no disc, no way out named': (said('paths-no-disc', ' Choose it again.', ''), {'paths-no-disc: ends with a message that says what to do'}),
    'path the window closed at once': (ended('paths-click', held=False), {'paths-click: after a double click the message stays until Enter'}),
    'path the window says nothing': (said('paths-click', 'link to another', 'x'), {'paths-click: after a double click the message stays until Enter'}),
    'path the window never closes': (ended('paths-click', why='limit'), {'paths-click: after a double click the message stays until Enter'}),
    'two no save is made': (said('two-make', '^pc_game: saved', 'x'), {'two: the older test build makes the save'}),
    'two old stops': (said('two-old', R, 'x'), {'two: 1.0.3 plays while the new version starts for the first time'}),
    'two the import is silent': (said('two-import', 'Close version', 'x'), {'two: that first start says to close 1.0.3'}),
    'two the import goes ahead': (left('two-a-import', pk.CARD20, card(3)), {'two: and makes no 2.0 card'}),
    'two old stops beside new': (ended('two-old-again', exit=3), {'two: 1.0.3 plays beside the new version'}),
    'two new stops': (said('two-new', R, 'x'), {'two: the new version plays beside 1.0.3'}),
    'two new loads another': (said('two-new', SPAWN, r'\1zenny=3'), {'two: from its own save'}),
    'two new saves nothing': (said('two-new', 'START packing', 'x'), {'two: and saves'}),
    'two the 1.0 card written': (left('two-a', pk.CARD10, torn), {'two: the 1.0 settings and card stay as they were'}),
    'two the new card torn': (left('two-a', pk.CARD20, torn), {'two: the new version\'s card beside 1.0.3 is whole'}),
    'two the settings written': (left('two-a', pk.INI20, option('controls.scheme', '2.0')), {'two: its settings are the player\'s'}),
    'two both play': (ended('two-second', exit=0), {'two: of two new copies one plays and the other says why not'}),
    'two the one that plays stops': (said('two-first', R, 'x'), {'two: of two new copies one plays and the other says why not'}),
    'two one is silent': (said('two-second', 'Close the other', 'x'), {'two: of two new copies one plays and the other says why not'}),
    'two the shared card torn': (left('two-b', pk.CARD20, b''), {'two: the card both wanted is whole'}),
    'two the shared settings written': (left('two-b', pk.INI20, option('disc', 'E')), {'two: and so are the settings'}),
    'two stops afterwards': (said('two-alone', R, 'x'), {'two: the profile plays on afterwards'}),
    'two the save is lost': (said('two-alone', 'START world', 'x'), {'two: with the save of the copy that played'}),
}
for _ident in pk.path_ids(True):
    _run = f'paths-{_ident}'
    WRONG[f'{_run} stops'] = (ended(_run, exit=2), {f'{_run}: starts and runs'})
    WRONG[f'{_run} loads nothing'] = (said(_run, 'START world', 'x'), {f'{_run}: loads the save'})
    WRONG[f'{_run} saves nothing'] = (left(_run, pk.CARD20, card(1)), {f'{_run}: saves again, a whole card'})
    WRONG[f'{_run} tears the card'] = (left(_run, pk.CARD20, torn), {f'{_run}: saves again, a whole card'})
for _run, _end in (('route', 'it plays in the first ruin'), ('far', 'it arrives in stage 12')):
    _ram, _where = f'{_run}: every pass has the RAM of the Linux program', f'{_run}: the same areas and states at the same passes'
    WRONG[f'{_run} stops'] = (said(_run, R, 'x'), {f'{_run}: the release program plays it to the end'})
    WRONG[f'{_run} stops on Linux'] = (said(f'lin:{_run}', R, 'x'), {f'{_run}: the Linux release program plays it too'})
    WRONG[f'{_run} one pass differs'] = (said(_run, 'pass 33 ram=a', 'pass 33 ram=b'), {_ram})
    WRONG[f'{_run} loses passes on both sides'] = (lambda win, lin, ident=_run: [said(i, '^pc_game: pass .*$', 'x')(win, lin) for i in (ident, f'lin:{ident}')],
                                                 {_ram})
    WRONG[f'{_run} comes a pass later'] = (said(_run, 'visit pass=7', 'visit pass=8'), {_where})
    WRONG[f'{_run} ends elsewhere on both sides'] = (lambda win, lin, ident=_run: [said(i, 'visit pass=9 stage=[0-9]+', 'visit pass=9 stage=3')(win, lin)
                                                                                for i in (ident, f'lin:{ident}')], {f'{_run}: {_end}'})


for _side, _at in (('windows', ''), ('linux', 'new:')):
    _new, _ini = f'new {_side}', new_ini(_side)
    _elsewhere = pk.ini(place(_side, 'new/elsewhere/' + pk.DISC), {}).encode()
    _alike = 'new: the first start plays the same passes on both systems'
    WRONG.update({
        f'{_new} an old settings file lies there': (in_folder(f'{_at}new-before', {_ini: b'[game]\n'}), {f'{_new}: the user folder is empty before it'}),
        f'{_new} an old 1.0 file lies there': (in_folder(f'{_at}new-bare-before', {'x/config.ini': b''}), {f'{_new}-bare: the user folder is empty before it'}),
        f'{_new} an old card lies there': (in_folder(f'{_at}new-folder-before', {'x/card1.mcd': b''}), {f'{_new}-folder: the user folder is empty before it'}),
        f'{_new} the empty file is not empty': (in_folder(f'{_at}new-file-before', {_ini: b'x'}), {f'{_new}-file: only the empty settings file is there before it'}),
        f'{_new} the empty file is not there': (in_folder(f'{_at}new-file-before', {}), {f'{_new}-file: only the empty settings file is there before it'}),
        f'{_new} Start is refused': (ended(f'{_at}new-first', stuck='start: the launcher stays', did=[['launcher', 1], ['browse', 1]],
                                           said=['cannot open config C:/x/config-2.0.ini: No error']), {f'{_new}: a disc is chosen and Start is pressed'}),
        f'{_new} a window without a version': (ended(f'{_at}new-first', title='Mega Man Legends 2.0'), {f'{_new}: a disc is chosen and Start is pressed'}),
        f'{_new} the settings are not written': (in_folder(f'{_at}new-first', {}), {f'{_new}: the settings file has the disc'}),
        f'{_new} the settings hold another disc': (in_folder(f'{_at}new-first', {_ini: _elsewhere}), {f'{_new}: the settings file has the disc'}),
        f'{_new} the comparison stops': (said(f'{_at}new-plain', R, 'x'), {f'{_new}: the comparison run without a launcher'}),
        f'{_new} the game stops': (said(f'{_at}new-first', R, 'x'), {f'{_new}: the game runs'}),
        f'{_new} the game has no window': (said(f'{_at}new-first', 'video=x11', 'video=dummy'), {f'{_new}: the game has a window'}),
        f'{_new} one pass differs': (said(f'{_at}new-first', 'pass 33 ram=a', 'pass 33 ram=b'), {f'{_new}: the game plays the same passes', _alike}),
        f'{_new} the second start asks again': (ended(f'{_at}new-second', stuck='start: the disc is not verified', did=[['launcher', 1]]),
                                                {f'{_new}: the second start knows the disc'}),
        f'{_new} the second start loses it': (in_folder(f'{_at}new-second', {_ini: b''}), {f'{_new}: and keeps it'}),
        f'{_new} the second start stops': (ended(f'{_at}new-second', exit=3), {f'{_new}: the second start runs'}),
        f'{_new} the second start has no window': (said(f'{_at}new-second', '^pc_game: video.*$', 'x'), {f'{_new}: the second start has a window'}),
        f'{_new} the second start differs': (said(f'{_at}new-second', 'pass 33 ram=a', 'pass 33 ram=b'), {f'{_new}: the second start plays the same passes'}),
        f'{_new} without an argument it is stuck': (ended(f'{_at}new-bare', stuck='browse: no', did=[['launcher', 1], ['close', 1]]),
                                                    {f'{_new}-bare: started without an argument'}),
        f'{_new} without an argument nothing is written': (in_folder(f'{_at}new-bare', {}), {f'{_new}-bare: the settings file has the disc'}),
        f'{_new} without an argument it crashes': (ended(f'{_at}new-bare', exit=3), {f'{_new}-bare: the game runs until its window is closed'}),
        f'{_new} the old place is not named': (ended(f'{_at}new-moved', said=['file not found']), {f'{_new}-moved: the launcher says that the file is gone'}),
        f'{_new} the old place stays': (in_folder(f'{_at}new-moved', {_ini: _elsewhere}), {f'{_new}-moved: the settings file has the new place'}),
        f'{_new} the disc cannot be chosen again': (ended(f'{_at}new-moved', stuck='browse: no'), {f'{_new}-moved: the disc is chosen again'}),
        f'{_new} it stops after the move': (said(f'{_at}new-moved', R, 'x'), {f'{_new}-moved: the game runs'}),
    })
    for _ident in ('folder', 'file'):
        WRONG.update({
            f'{_new} {_ident} is stuck': (ended(f'{_at}new-{_ident}', stuck='start: no'), {f'{_new}-{_ident}: a disc is chosen and Start is pressed'}),
            f'{_new} {_ident} is not written': (in_folder(f'{_at}new-{_ident}', {_ini: b''}), {f'{_new}-{_ident}: the settings file has the disc'}),
            f'{_new} {_ident} stops': (said(f'{_at}new-{_ident}', R, 'x'), {f'{_new}-{_ident}: the game runs'})})
WRONG['new: both systems lose passes alike'] = (both(*[said(f'{at}new-{run}', '^pc_game: pass (1|2) .*$', 'x') for at in ('', 'new:') for run in ('first', 'second', 'plain')]),
                                               {'new: and they are all there'})
WRONG['new: both systems swap two passes alike'] = (both(*[said(f'{at}new-{run}', r'^(pc_game: pass 1 [^\r\n]+\r?\n)(pc_game: pass 2 [^\r\n]+\r?\n)', r'\2\1')
                                                           for at in ('', 'new:') for run in ('first', 'second', 'plain')]),
                                                   {'new: and they are all there'})
WRONG['new: both systems repeat a pass alike'] = (both(*[said(f'{at}new-{run}', r'^pc_game: pass 2 ', 'pc_game: pass 1 ')
                                                         for at in ('', 'new:') for run in ('first', 'second', 'plain')]),
                                                 {'new: and they are all there'})
WRONG['new: both systems shift the pass numbers alike'] = (both(*[said(f'{at}new-{run}', r'^pc_game: pass 1 ', f'pc_game: pass {pk.FIRST + 2} ')
                                                                  for at in ('', 'new:') for run in ('first', 'second', 'plain')]),
                                                          {'new: and they are all there'})
WRONG['new: both systems add an extra pass alike'] = (both(*[said(f'{at}new-{run}', rf'^(pc_game: pass {pk.FIRST + 1} [^\r\n]+)',
                                                                  rf'\1\r\npc_game: pass {pk.FIRST + 2} ram=a{pk.FIRST + 2:015x} scale=2')
                                                             for at in ('', 'new:') for run in ('first', 'second', 'plain')]),
                                                     {'new: and they are all there'})
WRONG['the Linux plan was not finished'] = (lambda win, lin: lin.new.update({'side.json': json.dumps({**json.loads(lin.new['side.json']), 'notes': ['x']}).encode()}),
                                            {'every step of the Linux plan was carried out'})


@pytest.mark.parametrize('name', WRONG)
def test_a_wrong_result_turns_exactly_its_checks_red(tmp_path, name):
    change, want = WRONG[name]
    rows, red = judged(tmp_path, change)
    assert red == want
    assert pk.verdict(rows) == 1


def test_every_check_has_something_that_turns_it_red(tmp_path):
    rows, _ = judged(tmp_path)
    assert {name for name, _, _ in rows} == set().union(*(want for _, want in WRONG.values()))


def test_no_run_of_the_plan_can_break_off_unseen(tmp_path):
    """Every program the plan starts, on both sides, whether a check above names it or not."""
    names = [r['id'] for s in json.loads(a_plan())['steps'] for r in s.get('runs', [])] + ['lin:route', 'lin:far']
    names += ['new:' + r['id'] for s in json.loads(a_plan(['new'], windows=False))['steps'] for r in s.get('runs', [])]
    assert len(names) > 40
    for ident in names:
        for kw in ({'exit': -1, 'why': 'limit'}, {'exit': 3}):
            assert pk.verdict(judged(tmp_path, ended(ident, **kw))[0]) == 1, (ident, kw)


def test_an_empty_result_fails_everything_but_never_raises(tmp_path):
    text = a_plan()
    nothing = result(tmp_path, 'win.zip', {'side.json': b'{}'}, text)
    rows = pk.judge(pk.CASES, nothing, nothing, cue=True, route_frames=FRAMES, new=nothing)
    assert not [name for name, ok, _ in rows if ok]
    assert pk.verdict([]) == 1


# --- the plan ---------------------------------------------------------------------------------------------------------------------------

def test_the_plan_stays_in_its_own_folder_and_is_ascii():
    for windows in (True, False):
        text = a_plan(windows=windows)
        assert text.isascii()
        for step in json.loads(text)['steps']:
            paths = [step.get(k, '') for k in ('to', 'from')] + [r[k] for r in step.get('runs', []) for k in ('program', 'home')]
            paths += [a[1:] for r in step.get('runs', []) for a in r['args'] if a.startswith('@')]
            for path in paths:
                assert not re.search(r'^[/~\\]|^\w:|(^|/)\.\.(/|$)', path), path


def test_names_are_used_once_and_every_run_is_judged():
    steps = json.loads(a_plan())['steps']
    names = [r['id'] for s in steps for r in s.get('runs', [])] + ['keep ' + s['name'] for s in steps if s['op'] == 'keep']
    assert len(names) == len(set(names))
    source = (ROOT / 'tools/pc/win/package20.py').read_text()
    judge = source[source.index('# --- the checks'):]
    for name in names:
        ident = name.removeprefix('keep ')
        assert ident.startswith(('paths-', 'new-')) or f"'{ident}'" in judge, name      # both are judged by name: WRONG has each of theirs


def test_the_two_long_folders_have_their_length_whatever_the_package_is_called():
    for name in ('p', 'mml-pc-2.0-test5.2-f5c8f57529f8-windows-x86_64'):
        for work in (12, 25, 40):
            programs = {k: (v[0], f'{name}/Mega Man Legends.exe') for k, v in PROGRAMS.items()}
            steps = json.loads(pk.plan(programs, True, ['paths'], work=work))['steps']
            at = {r['id']: 'C' * work + '/p20/' + r['program'] for s in steps for r in s.get('runs', [])}
            assert [len(at[f'paths-{i}'].rpartition('/')[0]) for i in ('long', 'too-long')] == [218, 234]


def test_both_sides_know_every_step():
    for windows, known in ((True, set(re.findall(r"(?m)^        '(\w+)' \{", SCRIPT))),
                           (False, set(re.findall(r"op == '(\w+)'", (ROOT / 'tools/pc/win/package20.py').read_text())))):
        ops = {s['op'] for s in json.loads(a_plan(windows=windows, faults=[f for f in pk.FAULTS if windows or f.startswith('new-')]))['steps']}
        assert ops <= known, ops - known


@pytest.mark.parametrize('name', pk.FAULTS)
def test_each_fault_changes_the_plan_and_names_real_checks(tmp_path, name):
    assert a_plan(faults=[name]) != a_plan()
    rows, _ = judged(tmp_path)
    for red in pk.FAULTS[name].red:
        assert any(check.startswith(red) for check, _, _ in rows), red
    with pytest.raises(pk.SetupError):
        pk.plan(PROGRAMS, True, ['route'] if not name.startswith('route') else ['up10'], route_frames=FRAMES, faults=[name])


def test_a_fault_holds_only_when_exactly_its_checks_are_red(capsys):
    rows = [(f'{red} x', False, '') for red in pk.FAULTS['path-card'].red] + [('other', True, '')]
    assert pk.verdict(rows, ['path-card']) == 0
    assert pk.verdict(rows[1:], ['path-card']) == 1 and pk.verdict([*rows, ('more', False, '')], ['path-card']) == 1
    assert 'NOT CAUGHT' in capsys.readouterr().out


# --- the Linux side ---------------------------------------------------------------------------------------------------------------------

def test_the_linux_side_carries_out_the_plan_and_reads_back(tmp_path):
    body = ('#!/bin/sh\necho "home=$HOME args=$*"\nmkdir -p "$HOME/.config/mml-pc"; cat "$HOME/.config/mml-pc/config-2.0.ini"\n'
            'echo oops >&2\nexit 3\n').encode()
    with tarfile.open(tmp_path / 'new.zip', 'w:gz') as t:
        info = tarfile.TarInfo('mml-new/Mega Man Legends.exe')
        info.size, info.mode = len(body), 0o755
        t.addfile(info, io.BytesIO(body))
    disc = tmp_path / 'd.chd'
    disc.write_bytes(b'disc')
    p = pk.Plan({'new': PROGRAMS['new']}, False)
    exe = p.unpack('new', 'a/new')
    p.add('disc', to='a/disc/D.chd', file='D.chd')
    p.text(f'a/home/{pk.INI20}', pk.ini('@a/disc/D.chd', {}))
    p.run(pk.start('one', exe, 'a/home', 5, '--chd', '@a/disc/D.chd'))
    p.add('copy', **{'from': f'a/home/{pk.INI20}', 'to': 'a/home/copy'})
    p.add('flip', to='a/home/copy', at=0)
    p.keep('home', 'a/home')
    plan = tmp_path / 'plan.json'
    plan.write_text(p.dumps())
    assert pk.main(['linux', str(plan), '--zips', str(tmp_path), '--disc', str(disc), '--out', str(tmp_path / 'out.zip')]) == 0
    got = pk.Result(tmp_path / 'out.zip', p.dumps())
    assert got.same_plan and got.exit('one') == 3 and got.lines('one')[-1] == 'oops'
    assert '--frames 5' in got.lines('one')[0] and '/p20/a/disc/D.chd' in got.lines('one')[0]
    assert '/p20/a/disc/D.chd' in pk.settings(got.data('home', pk.INI20))['game.disc']
    assert got.data('home', 'copy')[1:] == got.data('home', pk.INI20)[1:] and got.data('home', 'copy')[0] == ord('[') ^ 0xFF
    assert not pk.Result(tmp_path / 'out.zip', 'other').same_plan


def test_the_linux_side_refuses_what_only_windows_can_do(tmp_path):
    (tmp_path / 'plan.json').write_text(json.dumps({'steps': [{'op': 'junction', 'to': 'a', 'from': 'b'}]}))
    (tmp_path / 'd').write_bytes(b'')
    args = ['linux', str(tmp_path / 'plan.json'), '--zips', str(tmp_path), '--out', str(tmp_path / 'o.zip')]
    assert pk.main([*args, '--disc', str(tmp_path / 'd')]) == 2
    assert pk.main([*args, '--disc', str(tmp_path / 'none')]) == 2


# --- the Windows script -----------------------------------------------------------------------------------------------------------------

def test_the_script_only_takes_a_digest_of_the_users_own_folder():
    # a person's start needs these: set in the script's own environment, to the case's made-up folder, and put back before anything else runs
    person = SCRIPT[SCRIPT.index("$person = 'HOME'"):SCRIPT.index('function Until')]
    values = re.findall(r'(?m)^ +\$env:(?:USERPROFILE|APPDATA|LOCALAPPDATA) = (.*)$', person)
    assert len(values) == 3 and all(v.startswith('At ') and '$r.home' in v for v in values)
    assert re.search(r"finally \{ foreach \(\$v in \$person\) \{ \[Environment\]::SetEnvironmentVariable\(\$v, \$kept\[\$v\]\) \} \}", SCRIPT)
    assert SCRIPT.count('Set-Person $r') == 1
    assert not re.search(r'Documents|USERPROFILE|LOCALAPPDATA|env:APPDATA', SCRIPT.replace(person, ''))
    assert SCRIPT.count("GetFolderPath('ApplicationData')") == 1
    own = SCRIPT[SCRIPT.index('function Own-Files'):SCRIPT.index('function Set-Player')]
    assert not re.search(r'(?i)copy|delete|remove|move|set-content|WriteAll', own)


def test_the_script_ends_only_its_own_programs():
    assert not re.search(r'(?i)stop-process|taskkill|get-process', SCRIPT)


def test_no_script_variable_hides_a_parameter():
    params = {x.lower() for x in re.findall(r'\$(\w+)', re.search(r'(?m)^param\(.*$', SCRIPT)[0])}
    assert params and not params & {x.lower() for x in re.findall(r'(?m)^\s*\$(\w+)\s*=', SCRIPT)}


# --- the command ------------------------------------------------------------------------------------------------------------------------

def archives(tmp_path):
    got = {}
    for name in ('new', 'old10', 'old20'):
        with zipfile.ZipFile(tmp_path / f'{name}.zip', 'w') as z:
            z.writestr(f'mml-{name}/Mega Man Legends.exe', b'MZ')
        got[name] = tmp_path / f'{name}.zip'
    with tarfile.open(tmp_path / 'new.tar.gz', 'w:gz') as t:
        info = tarfile.TarInfo('mml-new/Mega Man Legends')
        t.addfile(info, io.BytesIO(b''))
    got['linux'] = tmp_path / 'new.tar.gz'
    (tmp_path / 'MML.cue').write_text('FILE "MML.bin" BINARY')
    (tmp_path / 'MML.bin').write_bytes(b'')
    return got


def command(tmp_path, monkeypatch, *extra, change=None, rc=0, back=None, lost=False):
    """player20_run --package with both sides replaced by good results; the exit code and the staged inputs."""
    z, seen = archives(tmp_path), {}

    def step(label, wdir, lines, **kw):
        seen.update(kw['inputs'], wdir=wdir)
        text = kw['inputs']['plan/plan.json'].read_text()
        out = kw['outputs']['build/package20.zip']
        if back is not None:
            out.write_bytes(back)
        elif not rc:
            win = good(text, 'windows')
            if change:
                change(win, None)
            result(tmp_path, 'win.zip', win, text)
            out.write_bytes((tmp_path / 'win.zip').read_bytes())
        return rc, ['log']

    def linux_job(plan_file, archive, out, rerun, screen=False):
        assert screen == ('person' in plan_file.read_text())          # only the first starts need a hidden screen

        def collect():
            text = plan_file.read_text()
            if screen and lost:
                raise pk.SetupError('the Linux job x is lost')
            result(tmp_path, 'linux.zip', good(text, 'linux'), text)
            out.write_bytes((tmp_path / 'linux.zip').read_bytes())
        return collect
    monkeypatch.setattr(p20.rr, 'ROOT', tmp_path)
    monkeypatch.setattr(p20.rr.win, 'step', step)
    monkeypatch.setattr(p20, 'linux_job', linux_job)
    return p20.main(['--dir', DIR, '--package', str(z['new']), '--from', str(z['old10']), str(z['old20']), '--linux', str(z['linux']),
                     '--cue', str(tmp_path / 'MML.cue'), '--route-frames', str(FRAMES), *extra]), seen


def test_the_command_passes_on_good_results_and_stages_everything(tmp_path, monkeypatch):
    rc, seen = command(tmp_path, monkeypatch)
    assert rc == 0
    assert {'zip/new.zip', 'zip/old10.zip', 'zip/old20.zip', 'disks/MML.cue', 'disks/MML.bin', f'disks/{pk.DISC}', 'bin/package20.ps1'} <= set(seen)


def test_the_command_fails_on_one_red_check(tmp_path, monkeypatch, capsys):
    assert command(tmp_path, monkeypatch, change=ended('u10-play', exit=1))[0] == 1
    assert 'package20: FAIL (' in capsys.readouterr().out


@pytest.mark.parametrize('ident, after', [('u10-same-old', 'cd=11'), ('u10-same-new', 'cd=11'),
                                          ('u20-given', f'pc_game: pass 2351 ram=a{2351:015x} scale=1'),
                                          ('u20-other', f'pc_game: pass 2351 ram=f{2351:015x} scale=1')])
def test_the_command_fails_when_a_comparison_run_was_stopped(tmp_path, monkeypatch, capsys, ident, after):
    assert command(tmp_path, monkeypatch, change=cut_off(ident, after))[0] == 1
    assert 'package20: FAIL (' in capsys.readouterr().out


def test_a_planted_fault_has_to_be_caught(tmp_path, monkeypatch):
    assert command(tmp_path, monkeypatch, '--case', 'paths', '--fault', 'path-card')[0] == 1       # the good result: nothing was caught
    red = said('paths-all', 'START world', 'x'), left('paths-all', pk.CARD20, torn)
    assert command(tmp_path, monkeypatch, '--case', 'paths', '--fault', 'path-card', change=lambda w, lin: [f(w, lin) for f in red])[0] == 0


@pytest.mark.parametrize('kw', [{'rc': 1}, {'back': b'PK broken'}, {'back': b''}, {'lost': True}])
def test_no_verdict_is_a_setup_error(tmp_path, monkeypatch, kw):
    assert command(tmp_path, monkeypatch, **kw)[0] == 2


def linux_side(tmp_path, monkeypatch, plan='p', archive=b'a', rev='1' * 40, rerun=False, screen=False, submit=0, said='261226-000000-abcdef', state='done', status=0,
               makes=True):
    """linux_job itself, with git, the submitter, the waiter and `mjs status` replaced. Returns (the job's key, collect, the shared folder)."""
    (tmp_path / 'plan.json').write_text(plan)
    (tmp_path / 'new.tar.gz').write_bytes(archive)
    monkeypatch.setattr(p20, 'RUNS', tmp_path / 'runs')
    keys = []

    def run(argv, **kw):
        if '--key' not in argv:
            return subprocess.CompletedProcess(argv, 1)         # the waiter: only the job's state decides
        keys.append(argv[argv.index('--key') + 1])
        assert ('--gpu' in argv, '--game-data' in argv) == (screen, not screen)          # the image with the hidden screen, or the farm's route
        assert argv[2] == rev and str(tmp_path / 'runs' / keys[0]) in argv[-1]
        return subprocess.CompletedProcess(argv, submit, said + '\n', 'refused')

    def ask(argv, **kw):
        if argv[0] == 'git':
            return rev + '\n'
        if status:
            raise subprocess.CalledProcessError(status, argv)
        return json.dumps({'state': state})
    monkeypatch.setattr(p20.subprocess, 'run', run)
    monkeypatch.setattr(p20.subprocess, 'check_output', ask)
    collect = p20.linux_job(tmp_path / 'plan.json', tmp_path / 'new.tar.gz', tmp_path / 'out.zip', rerun, screen)
    if makes:
        (tmp_path / 'runs' / keys[0] / 'linux.zip').write_bytes(b'result')
    return keys[0], collect


def test_the_linux_job_is_found_again_only_for_the_same_inputs(tmp_path, monkeypatch):
    first, collect = linux_side(tmp_path, monkeypatch)
    collect()
    assert (tmp_path / 'out.zip').read_bytes() == b'result'
    assert [p.name for p in (tmp_path / 'runs' / first).iterdir()] == ['linux.zip']                  # no archive or plan stays behind
    assert linux_side(tmp_path, monkeypatch)[0] == first
    for other in ({'plan': 'q'}, {'archive': b'b'}, {'rev': '2' * 40}, {'rerun': True}, {'screen': True}):
        assert linux_side(tmp_path, monkeypatch, **other)[0] != first, other


@pytest.mark.parametrize('kw', [{'submit': 1}, {'said': 'no id'}, {'said': ''}])
def test_a_linux_job_that_was_not_submitted_is_an_error(tmp_path, monkeypatch, kw):
    with pytest.raises(pk.SetupError, match='not submitted'):
        linux_side(tmp_path, monkeypatch, **kw)


@pytest.mark.parametrize('kw', [{'state': s} for s in ('failed', 'cancelled', 'running', 'lost', '')] + [{'status': 1}, {'makes': False}])
def test_a_linux_job_without_a_result_gives_none(tmp_path, monkeypatch, kw):
    collect = linux_side(tmp_path, monkeypatch, **kw)[1]
    with pytest.raises((pk.SetupError, subprocess.CalledProcessError, OSError)):        # each is exit 2 in main
        collect()
    assert not (tmp_path / 'out.zip').exists()


def test_wrong_archives_and_arguments(tmp_path, monkeypatch):
    z = archives(tmp_path)
    monkeypatch.setattr(p20.rr, 'ROOT', tmp_path)
    monkeypatch.setattr(p20.rr.win, 'step', lambda *a, **k: pytest.fail('no job may start'))
    monkeypatch.setattr(p20, 'linux_job', lambda *a: pytest.fail('no job may start'))
    base = ['--dir', DIR, '--package']
    (tmp_path / 'broken.zip').write_bytes(b'PK')
    assert p20.main([*base, str(tmp_path / 'none.zip'), '--case', 'paths']) == 2
    assert p20.main([*base, str(tmp_path / 'broken.zip'), '--case', 'paths']) == 2
    assert p20.main([*base, str(z['new']), '--case', 'up20', '--from', str(z['old10'])]) == 2       # the older 2.0 archive is missing
    assert p20.main([*base, str(z['new']), '--case', 'new']) == 2
    assert p20.main([*base, str(z['new']), '--case', 'route']) == 2                                  # no Linux archive to compare with
    for argv in (['--dir', DIR, '--case', 'up10'], [*base, str(z['new']), '--no-disc'], [*base, str(z['new']), '--fault', 'none']):
        with pytest.raises(SystemExit) as stop:
            p20.main(argv)
        assert stop.value.code == 2


def ram_points(change=lambda points: None, schema=1):
    """A whole --ramhash file with one word everywhere and CHANGE(its checkpoints) made."""
    points = [{'n': n, 'pages': ['1f116dc5'] * 512} for n in range(12)]
    return json.dumps({'schema': schema, 'checkpoints': change(points) or points}).encode()


def page_is(value):
    return lambda points: points[4]['pages'].__setitem__(9, value)


NEW_RAM, OLD_RAM = 'u10-new-build/u10-same.hash', 'u10-old-build/u10-same.hash'
# the broken file and what the row has to say of it
RAM_FAULTS = {
    'missing': (None, 'empty or missing'),
    'empty': (b'', 'empty or missing'),
    'half written': (ram_points()[:20000], 'JSONDecodeError('),
    'not text': (b'\xff\xfe\x00', 'UnicodeDecodeError('),
    'no object': (b'[]', 'TypeError('),
    'no schema': (ram_points().replace(b'schema', b'scheme'), "KeyError('schema')"),
    'schema 2': (ram_points(schema=2), 'expected schema 1, got 2'),
    'schema true': (ram_points(schema=True), 'expected schema 1, got True'),
    'no list of checkpoints': (b'{"schema": 1, "checkpoints": 12}', 'TypeError('),
    'cut at checkpoint 7': (hash_file(last=7), 'expected 12 checkpoints, got 8'),
    'one checkpoint more': (hash_file(last=12), 'expected 12 checkpoints, got 13'),
    'all in reverse order': (ram_points(lambda p: p[::-1]), 'checkpoint 0 has n=11, expected 0'),
    'n is true': (ram_points(lambda p: p[1].update(n=True)), 'checkpoint 1 has n=True, expected 1'),
    'a checkpoint without its number': (ram_points(lambda p: p[2].pop('n') and None), "KeyError('n')"),
    'ten pages': (ram_points(lambda p: [q.update(pages=q['pages'][:10]) for q in p] and None), 'checkpoint 0 expected 512 pages, got 10'),
    'one page more': (ram_points(lambda p: p[3]['pages'].append('1f116dc5')), 'checkpoint 3 expected 512 pages, got 513'),
    'pages in one string': (ram_points(lambda p: p[3].update(pages='1' * 512)), 'checkpoint 3 expected 512 pages'),
    'no hash digits': (ram_points(page_is('zzzzzzzz')), "checkpoint 4 page 9 has invalid hash 'zzzzzzzz'"),
    'capital digits': (ram_points(page_is('1F116DC5')), "invalid hash '1F116DC5'"),
    'a line end behind the hash': (ram_points(page_is('1f116dc5\n')), 'invalid hash'),
    'a very long value': (ram_points(page_is('1' * 5000)), 'checkpoint 4 page 9 has invalid hash'),
}


@pytest.mark.parametrize('sides', [(NEW_RAM,), (OLD_RAM,), (NEW_RAM, OLD_RAM)], ids=['new', 'old', 'both alike'])
@pytest.mark.parametrize('what', RAM_FAULTS)
def test_same_ram_refuses_a_broken_file_and_names_it(what, sides):
    data, need = RAM_FAULTS[what]
    c = pk.Checks()
    pk.same_ram(c, 'ram', *(data if side in sides else ram_points() for side in (NEW_RAM, OLD_RAM)))
    (_, ok, detail), = c.rows
    assert not ok and need in detail
    assert [side for side in (NEW_RAM, OLD_RAM) if side in detail] == list(sides)


def test_same_ram_takes_the_whole_file_the_faults_start_from():
    c = pk.Checks()
    pk.same_ram(c, 'ram', ram_points(), ram_points())
    assert [ok for _, ok, _ in c.rows] == [True]


def test_check_up10_refuses_equal_empty_and_different_fault_ram_files_and_names_them(tmp_path):
    """Real entry (pk.judge via judged): equal empty RAM files and two files with different faults both fail and name the files."""
    ram_check = 'up10: behind the load the RAM is the one 1.0.3 has, with the name of the place in the list'
    empty = json.dumps({'schema': 1, 'checkpoints': []}).encode()
    short_pages = json.dumps({'schema': 1, 'checkpoints': [{'n': i, 'pages': ['1f116dc5'] * (511 if i == 3 else 512)} for i in range(12)]}).encode()

    d1, d2 = tmp_path / 'both-empty', tmp_path / 'diff-faults'
    d1.mkdir()
    d2.mkdir()
    rows1, red1 = judged(d1, both(
        left('u10-old-build', 'u10-same.hash', empty),
        left('u10-new-build', 'u10-same.hash', empty),
    ), cases=['up10'])
    assert ram_check in red1
    detail1 = next(d for n, ok, d in rows1 if n == ram_check)
    assert 'u10-new-build/u10-same.hash' in detail1 and 'u10-old-build/u10-same.hash' in detail1 and 'got 0' in detail1

    rows2, red2 = judged(d2, both(
        left('u10-new-build', 'u10-same.hash', empty),
        left('u10-old-build', 'u10-same.hash', short_pages),
    ), cases=['up10'])
    assert ram_check in red2
    detail2 = next(d for n, ok, d in rows2 if n == ram_check)
    assert 'u10-new-build/u10-same.hash' in detail2 and 'got 0' in detail2
    assert 'u10-old-build/u10-same.hash' in detail2 and 'checkpoint 3 expected 512 pages, got 511' in detail2
