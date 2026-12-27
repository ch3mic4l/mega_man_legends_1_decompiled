#!/usr/bin/env python3
"""What a player gets at the start, whatever state the settings file, its folder or the disc is in (m7-inimsg20a).

One table of cases, CASES. Each is set up in a made-up player folder of its own (never the user's ~/.config/mml-pc), the real programs
are started there the way a player starts them, and the rules below judge what came back:

  plan      the cases as steps (JSON), the same for both systems
  linux     carries the plan out with build/pc/pc_game and build/pc/pc_launcher_demo (the launcher run by its test script, which clicks
            Browse, a disc and Start); tools/pc/win/start_cases.ps1 is the Windows side (the game only: that build has no scripted launcher)
  judge     one row per check; every expected text and value is written in this file, none comes from the program

  .venv/bin/python tools/pc/start_cases.py run --disc CHD --out DIR [--case ID]... [--pictures DIR]
                                                                                           plan + linux + judge (an MJS job)
  .venv/bin/python tools/pc/start_cases.py windows --dir 'C:\\MML1\\mml-<task>' [--exe build/win/pc_game.exe] [--case ID]... [--rerun]
                                                                                           one native Windows MJS job, then judge
  .venv/bin/python tools/pc/start_cases.py judge RESULT.json                               judge a kept result again
  .venv/bin/python tools/pc/start_cases.py list                                            the cases

It prints one `start-cases: CASE: CHECK: ok|FAIL (what was seen)` line per check, a table of what the player read in each case
(--table FILE, Markdown) and `start-cases: PASS` or `FAIL`. A case that was not carried out, a run without a result, a step that could not
be set up (a file that could not be made unreadable) and a check without its input are FAIL, never a pass. Exit 0 pass, 1 a failed check,
2 a setup error. No game data is kept: results hold the programs' text output and the made-up settings files.
"""
import argparse
import base64
import hashlib
import json
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
GAME = ROOT / 'build/pc/pc_game'
DEMO = ROOT / 'build/pc/pc_launcher_demo'
PLAYER = 65534          # the user the programs run as when the job is root, who reads and writes every file

INI, INI10 = 'cfg/mml-pc/config-2.0.ini', 'cfg/mml-pc/config.ini'
KEPT = INI + '.damaged'
CARD = 'data/mml-pc/card1-2.0.mcd'
DISC = 'disc/MML.chd'
HERE_DISC = 'cfg/mml-pc/MML.chd'        # a disc beside the settings: where the launcher's Browse opens
NO_VIDEO = 'mml-no-such-driver'         # the launcher's window cannot open: its one line shows that the start got as far as the launcher


def good(disc='@/' + DISC, extra=''):
    return f'# my settings\n[game]\ndisc={disc}\nscale=3\n[audio]\nvolume=35\n[keyboard]\ncross=K\n{extra}'


def kept(why, name=KEPT):
    return f'The settings file could not be read ({why}). The game starts with the default settings. The old file is kept as @/{name}'


STUCK = ('The settings file could not be read ({}) and could not be moved aside ({}). The game starts with the default settings and cannot '
         'save them.')
UNSAVED = 'The settings cannot be saved ({}). The game starts with the default settings.'
PRESS_AGAIN = 'These settings could not be saved ({}). Press Start again to play without saving them.'
NO_FOLDER = 'cannot open config @/cfg/mml-pc/config-2.0.ini: Not a directory'
NO_FILE = 'cannot open config @/cfg/mml-pc/config-2.0.ini: Permission denied'
NO_FOLDER_WINDOWS = 'cannot create player directory @/cfg/mml-pc: File exists'
LINKED = ('The settings file could not be read (it is a link to the 1.0 settings file). The game starts with the 1.0 settings. '
          'The old file is kept as @/cfg/mml-pc/config-2.0.ini.damaged')
NO_DISC = ('pc_game: No disc chosen yet. Start without --no-launcher and --headless to choose one in the launcher, or give --chd FILE or '
           '--cue FILE. See ')


def write(path, text=None, encoding='utf-8', raw=None):
    if raw is not None:
        return {'op': 'write', 'to': path, 'b64': base64.b64encode(raw).decode()}
    return {'op': 'write', 'to': path, 'text': text, 'encoding': encoding}


def case(ident, title, setup=(), *, notice='', again='', kept_file=None, kept_bytes=None, disc_in_file=False, flows=('game', 'launcher'),
         script='browse-start', result='Start', unsaved='', shown_again='', systems=('linux', 'windows'), direct=(), warns=False,
         head_args=(), extra=None, disc_status=None, plays=True, refusal=None, launcher_disc=True, cwd=None, program=None, values=None,
         head_says=None, windows=None):
    """`again` is what the second start says and, unless `head_says` is given, the third (headless, the one that makes the file).
    `windows`: the fields that are different there, each seen in a real Windows run (the reason is at the case)."""
    return dict(id=ident, title=title, setup=list(setup), notice=notice, again=again, kept_file=kept_file, kept_bytes=kept_bytes,
                disc_in_file=disc_in_file, flows=list(flows), script=script, result=result, unsaved=unsaved, shown_again=shown_again,
                systems=list(systems), direct=list(direct), warns=warns, head_args=list(head_args), extra=extra, disc_status=disc_status, plays=plays,
                refusal=refusal, launcher_disc=launcher_disc, cwd=cwd, program=program, values=values or {}, head_says=head_says,
                windows=dict(windows or {}))


BINARY = bytes(range(256)) * 2
HTML = b'<html>\n<body>404 Not Found</body>\n</html>\n'
ACCENT = 'disc/Jeux \u00e9t\u00e9/\u30ed\u30c3\u30af \u30de\u30f3.chd'


def cases():
    d = [{'op': 'disc', 'to': DISC}]
    here = [{'op': 'disc', 'to': HERE_DISC}]
    out = [
        case('first', 'first start, nothing there', d),
        case('good', 'settings with a disc', d + [write(INI, good())], disc_in_file=True, script='start'),
        case('from-1.0', 'only the 1.0 settings file', d + [write(INI10, good())], disc_in_file=True, script='start',
             values={'volume': '35'}),
        case('empty', 'an empty file', d + here + [write(INI, '')]),
        case('cut', 'cut in the middle of a line', d + here + [write(INI, good()[:good().index('volume=35') + 8])], disc_in_file=True,
             script='start', values={'volume': '3'}),
        case('cut-key', 'cut in the middle of a key', d + here + [write(INI, good()[:good().index('scale=3') + 3])], disc_in_file=True,
             script='start', warns=True),
        case('bom', 'saved with a byte-order mark', d + [write(INI, good().split('\n', 2)[2], 'utf-8-sig')], disc_in_file=True, script='start',
             values={'volume': '35'}),
        case('utf16', 'saved as UTF-16 (Notepad: Unicode)', d + [write(INI, good().replace('\n', '\r\n'), 'utf-16')], disc_in_file=True,
             script='start', values={'volume': '35'}),
        case('crlf', 'Windows line ends', d + [write(INI, good().replace('\n', '\r\n'))], disc_in_file=True, script='start',
             values={'volume': '35'}),
        case('unknown-keys', 'keys and sections this version does not know', d + [write(INI, good(extra='speed=9\n[future]\nnew=1\n'))],
             disc_in_file=True, script='start', warns=True, values={'volume': '35'}),
        case('out-of-range', 'values out of range', d + [write(INI, good().replace('scale=3', 'scale=99').replace('volume=35', 'volume=900'))],
             disc_in_file=True, script='start', warns=True, values={'volume': '100'}),
        case('binary', 'not a text file', d + here + [write(INI, raw=BINARY)], notice=kept('it is not a text file'), kept_file=KEPT,
             kept_bytes=BINARY),
        case('other-text', 'another program\'s text', d + here + [write(INI, raw=HTML)], notice=kept('nothing in it is a setting'),
             kept_file=KEPT, kept_bytes=HTML),
        case('folder', 'a folder with the file\'s name', d + here + [write(INI + '/inside.txt', 'mine')], notice=kept('it is a folder'),
             kept_file=KEPT + '/inside.txt', kept_bytes=b'mine'),
        case('read-only-file', 'a read-only file', d + [write(INI, good()), {'op': 'mode', 'to': INI, 'what': 'readonly'}],
             disc_in_file=True, script='start', values={'volume': '35'}),
        case('no-read-file', 'a file the player may not read', d + here + [write(INI, good()), {'op': 'mode', 'to': INI, 'what': 'noread'}],
             notice=kept('Permission denied'), kept_file=KEPT, kept_bytes=None),
        case('read-only-folder', 'a folder that takes no new file',
             d + here + [write(INI, raw=BINARY), {'op': 'mode', 'to': 'cfg/mml-pc', 'what': 'nowrite'}],
             notice=STUCK.format('it is not a text file', 'Permission denied'), again=STUCK.format('it is not a text file', 'Permission denied'),
             script='browse-start-twice', unsaved='*', shown_again=STUCK.format('it is not a text file', 'Permission denied'),
             kept_file=INI, kept_bytes=BINARY,
             # Windows: an entry that refuses new files in a folder does not refuse a new name for a file that is there. The damaged file
             # is moved aside as in any folder; the start that then has to make the new file says that it cannot.
             windows=dict(notice=kept('it is not a text file'), again='', head_says=UNSAVED.format(NO_FILE), kept_file=KEPT)),
        case('closed-folder', 'no rights to the folder', d + [write(INI, good()), {'op': 'mode', 'to': 'cfg/mml-pc', 'what': 'closed'}],
             notice=STUCK.format('Permission denied', 'Permission denied'), again=STUCK.format('Permission denied', 'Permission denied'),
             script='quit', result='Quit', shown_again=STUCK.format('Permission denied', 'Permission denied'), launcher_disc=False,
             # Windows: every right refused to everyone still lets the file get another name (see above); it cannot be read or made anew
             windows=dict(notice=kept('Permission denied'), again='', head_says=UNSAVED.format(NO_FILE), kept_file=KEPT, kept_bytes=None)),
        case('folder-is-file', 'the settings folder\'s place is a file', d + [write('cfg/mml-pc', 'keep')],
             notice=UNSAVED.format(NO_FOLDER), again=UNSAVED.format(NO_FOLDER), shown_again=UNSAVED.format(NO_FOLDER),
             script='quit', result='Quit', launcher_disc=False, kept_file='cfg/mml-pc', kept_bytes=b'keep',
             # Windows: a file under a file's name is simply not there, so reading finds no settings file and has nothing to say; the
             # start that makes the file meets the folder that cannot be made (in the launcher that is Start's own line)
             windows=dict(notice='', again='', head_says=UNSAVED.format(NO_FOLDER_WINDOWS))),
        case('link-to-1.0', 'the 2.0 file is a link to the 1.0 file', d + [write(INI10, good()), {'op': 'link', 'to': INI, 'target': 'config.ini'}],
             notice=LINKED, kept_file=KEPT, kept_bytes='link', disc_in_file=True, script='start',
             values={'volume': '35'}, systems=('linux',)),
        # the launcher is switched off, and still the first start opens it: a window's start has no terminal to say the notice on
        case('link-skip', 'the same link, the launcher switched off in the 1.0 settings',
             d + [write(INI10, good(extra='[launcher]\nskip=1\n')), {'op': 'link', 'to': INI, 'target': 'config.ini'}],
             notice=LINKED, kept_file=KEPT, kept_bytes='link', disc_in_file=True, flows=('game',), direct=('auto2',), systems=('linux',)),
        # the nearest start that must not open it: the same settings, nothing to say
        case('good-skip', 'settings with a disc, the launcher switched off', d + [write(INI, good(extra='[launcher]\nskip=1\n'))],
             disc_in_file=True, flows=('game',), direct=('auto1', 'auto2')),
        case('disc-gone', 'the disc was moved or deleted since', [write(INI, good())], script='quit', result='Quit', plays=False,
             disc_status='*', refusal='pc_game: @/disc/MML.chd: ', launcher_disc=False),
        case('skip-disc-gone', 'the launcher switched off in its own page, the disc moved or deleted since',
             [write(INI, good(extra='[launcher]\nskip=1\n'))], script='quit', result='Quit', plays=False, disc_status='*',
             refusal='pc_game: @/disc/MML.chd: ', launcher_disc=False),
        case('disc-accent', 'the disc in a folder with a space, an accent and Japanese letters',
             [{'op': 'disc', 'to': ACCENT}, write(INI, good('@/' + ACCENT))], disc_in_file=True, script='start'),
        case('other-cwd', 'started by a shortcut with another working folder', d + [write(INI, good()), {'op': 'folder', 'to': 'elsewhere'}],
             disc_in_file=True, script='start', cwd='elsewhere'),
        case('relative-disc', 'a disc path relative to the settings folder, started from another folder',
             here + [write(INI, good('MML.chd')), {'op': 'folder', 'to': 'elsewhere'}], disc_in_file=True, script='start', cwd='elsewhere'),
        case('program-alone', 'the program alone in a folder that takes no file (as run from inside the archive)',
             d + [write(INI, good()), {'op': 'program', 'to': 'alone/game'}, {'op': 'mode', 'to': 'alone', 'what': 'nowrite'}],
             disc_in_file=True, flows=('game',), program='alone/game', cwd='alone'),
        case('two', 'two copies at once, the settings damaged', d + [write(INI, raw=BINARY)], flows=('two',), kept_file=KEPT, kept_bytes=BINARY),
        case('no-launcher', 'no disc chosen, the launcher switched off', [], flows=('bypass',), plays=False),
        case('other-drive', 'the disc on another drive', d + [{'op': 'drive', 'letter': 'M', 'to': 'disc'}, write(INI, good('M:/MML.chd'))],
             disc_in_file=True, flows=('game',), systems=('windows',)),
        case('network', 'the disc on a network path', d + [write(INI, good('@unc/' + DISC))], disc_in_file=True, flows=('game',),
             systems=('windows',)),
    ]
    assert len({c['id'] for c in out}) == len(out)
    return out


# --- the plan ----------------------------------------------------------------------------------------------------------------------------

def game(ident, *args, video='dummy', cwd=None, program=None, env=None, limit=120):
    return {'id': ident, 'program': program or 'game', 'args': ['--play', '--no-audio', '--frames', '3', *args], 'video': video, 'cwd': cwd,
            'env': env or {}, 'limit': limit}


def demo(ident, script, shot=None, cwd=None):
    return {'id': ident, 'program': 'demo', 'args': ['--player', script, *([shot] if shot else [])], 'video': 'dummy', 'cwd': cwd, 'env': {},
            'limit': 120}


def plan(system, only=None):
    """The steps of every case of SYSTEM: its setup, then each flow in a fresh copy of that setup (folder CASE.FLOW)."""
    steps = []
    for c in cases():
        if system not in c['systems'] or (only and c['id'] not in only):
            continue
        for flow in c['flows']:
            if flow == 'launcher' and system != 'linux':
                continue
            name = f"{c['id']}.{flow}"
            env = {'HOME': c['extra'][5:]} if (c['extra'] or '').startswith('home:') else {}
            steps.append({'op': 'case', 'name': name})
            steps += [dict(s, case=name) for s in c['setup']]
            head = ['--headless', *c['head_args'], *([] if c['disc_in_file'] or not c['plays'] else ['--chd', '@/' + DISC])]
            kw = dict(cwd=c['cwd'], program=c['program'], env=env)
            if flow == 'game':
                # a start that has to go straight to the game gets a video driver that can show it; one that opened the launcher there
                # would wait for a click until the limit
                runs = [[game(r, video='dummy' if r in c['direct'] else NO_VIDEO, **kw)] for r in ('auto1', 'auto2')] + [[game('head', *head, **kw)]]
            elif flow == 'launcher':
                runs = [[demo('launch', c['script'], cwd=c['cwd'])], [game('head', '--headless', **kw)], [demo('again', 'quit', cwd=c['cwd'])],
                        [demo('shot', 'quit', '@/launcher.bmp', cwd=c['cwd'])]]
                if c['launcher_disc'] and not any(s.get('to') == HERE_DISC for s in c['setup']):
                    steps.append({'op': 'disc', 'to': 'cwd/MML.chd', 'case': name})        # no settings folder yet: Browse opens in the working folder
            elif flow == 'two':
                runs = [[game('head', *head, **kw), game('head2', *head, **kw)]]
            else:
                runs = [[game('bypass', '--no-launcher', **kw)], [game('headless', '--headless', **kw)], [game('bypass2', '--no-launcher', **kw)]]
            for n, together in enumerate(runs):
                steps.append({'op': 'run', 'case': name, 'runs': together})
                if n == 0:
                    steps.append({'op': 'keep', 'case': name, 'name': 'first'})
            steps.append({'op': 'keep', 'case': name, 'name': 'end'})
    return {'system': system, 'steps': steps}


# --- the Linux side ----------------------------------------------------------------------------------------------------------------------

class SetupError(RuntimeError):
    pass


def expand(text, root):
    return text.replace('@unc/', '//localhost/' + str(root).lstrip('/') + '/').replace('@/', str(root) + '/')


ENCODINGS = {'utf-8': lambda t: t.encode(), 'utf-8-sig': lambda t: b'\xef\xbb\xbf' + t.encode(), 'utf-16': lambda t: b'\xff\xfe' + t.encode('utf-16-le')}


def keep(root):
    rows = {}
    for path in sorted(root.rglob('*')):
        rel = path.relative_to(root).as_posix()
        if path.is_symlink() or rel.endswith('.bmp'):
            rows[rel] = {'kind': 'link' if path.is_symlink() else 'picture'}
        elif path.is_dir():
            rows[rel] = {'kind': 'folder'}
        else:
            try:
                data = path.read_bytes()
            except OSError as error:
                rows[rel] = {'kind': 'file', 'unread': type(error).__name__}
                continue
            rows[rel] = {'kind': 'file', 'size': len(data), 'sha': hashlib.sha256(data).hexdigest()}
            if len(data) <= 8192:
                rows[rel]['b64'] = base64.b64encode(data).decode()
    return rows


def linux(steps, disc, out, programs=None, pictures=None):
    programs = programs or {'game': GAME, 'demo': DEMO}
    for name, path in programs.items():
        if not Path(path).is_file():
            raise SetupError(f'{path} is not built')
    work = out / 'work'
    if work.exists():
        unlock(work)
        shutil.rmtree(work)
    work.mkdir(parents=True)
    root_user = os.geteuid() == 0
    for parent in [work, *work.parents]:            # the player of a root job must reach the work folder
        if root_user and parent.stat().st_mode & 0o005 != 0o005:
            parent.chmod(parent.stat().st_mode | 0o005)
    result = {'system': 'linux', 'cases': {}}
    locked, root, entry = [], None, None
    for step in steps:
        op = step['op']
        if op == 'case':
            root = work / step['name']
            (root / 'cwd').mkdir(parents=True)
            entry = result['cases'][step['name']] = {'root': str(root), 'runs': {}, 'kept': {}, 'errors': []}
            continue
        try:
            if op == 'write':
                path = root / step['to']
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(base64.b64decode(step['b64']) if 'b64' in step else ENCODINGS[step['encoding']](expand(step['text'], root)))
            elif op == 'folder':
                (root / step['to']).mkdir(parents=True, exist_ok=True)
            elif op == 'link':
                (root / step['to']).symlink_to(step['target'])
            elif op == 'disc':
                path = root / step['to']
                path.parent.mkdir(parents=True, exist_ok=True)
                path.symlink_to(disc)
            elif op == 'program':
                path = root / step['to']
                path.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(programs['game'], path)
            elif op == 'mode':
                path = root / step['to']
                path.chmod({'readonly': 0o444, 'noread': 0, 'nowrite': 0o555, 'closed': 0}[step['what']])
                locked.append(path)
            elif op == 'run':
                started = []
                for run in step['runs']:
                    env = {k: v for k, v in os.environ.items() if not k.startswith(('XDG_', 'MML_', 'SDL_'))}
                    env.update(HOME=str(root / 'home'), XDG_CONFIG_HOME=str(root / 'cfg'), XDG_DATA_HOME=str(root / 'data'),
                               SDL_VIDEO_DRIVER=run['video'], SDL_AUDIO_DRIVER='dummy', **{k: expand(v, root) for k, v in run['env'].items()})
                    who = {}
                    if root_user:
                        for path in [root, *root.rglob('*')]:
                            os.chown(path, PLAYER, PLAYER, follow_symlinks=False)
                        who = {'user': PLAYER, 'group': PLAYER, 'extra_groups': []}
                    exe = programs[run['program']] if run['program'] in programs else root / run['program']
                    args = [str(exe), *[expand(a, root) for a in run['args']]]
                    started.append((run, time.time(), subprocess.Popen(args, cwd=root / (run['cwd'] or 'cwd'), env=env, stdout=subprocess.PIPE,
                                                                       stderr=subprocess.PIPE, **who)))
                for run, began, process in started:
                    why = ''
                    try:
                        o, e = process.communicate(timeout=run['limit'])
                    except subprocess.TimeoutExpired:
                        process.kill()
                        o, e = process.communicate()
                        why = 'limit'
                    entry['runs'][run['id']] = {'exit': process.returncode, 'why': why, 'seconds': round(time.time() - began, 1),
                                                'out': o.decode('utf-8', 'replace'), 'err': e.decode('utf-8', 'replace')}
            elif op == 'keep':
                if root_user:       # read as the player's files are, whatever their mode
                    pass
                entry['kept'][step['name']] = keep(root)
            else:
                raise SetupError(f'the Linux side has no step {op}')
        except (OSError, KeyError, SetupError) as error:
            entry['errors'].append(f'{op} {step.get("to", "")}: {error}')
    unlock(work)
    if pictures is not None:        # the launcher as each case's player saw it
        pictures.mkdir(parents=True, exist_ok=True)
        for shot in sorted(work.glob('*/launcher.bmp')):
            shutil.copyfile(shot, pictures / f'{shot.parent.name}.bmp')
    shutil.rmtree(work)
    return result


def unlock(work):
    for path in [work, *work.rglob('*')]:
        if not path.is_symlink():
            try:
                path.chmod(0o755 if path.is_dir() else 0o644)
            except OSError:
                pass
    # a folder that was closed hid its files from the walk above
    for path in work.rglob('*'):
        if path.is_dir() and not path.is_symlink():
            path.chmod(0o755)


# --- the rules ---------------------------------------------------------------------------------------------------------------------------

IN_USE = {'linux': ": the card is in use by another instance (it holds the lock on the card's .lock file)",
          'windows': ': the card is already in use. Close the other copy of the game first'}
SAID = ('pc_game: The settings', 'pc_game: The 1.0 settings')


def said(run):
    """The lines about the settings that the start put on the terminal."""
    return [line[len('pc_game: '):] for line in run['err'].splitlines() if line.startswith(SAID)]


def fact(run, key):
    for line in run['out'].splitlines():
        if line.startswith(key + '='):
            return line[len(key) + 1:]
    return None


def played(run):
    return run['exit'] == 0 and not run['why'] and 'frames 3 reached' in run['out']


class Rows:
    def __init__(self):
        self.rows = []

    def add(self, case_name, check, ok, seen=''):
        self.rows.append((case_name, check, bool(ok), str(seen).replace('\n', ' | ')[:300]))


def about_files(run, root, allowed):
    """Lines a player reads that name a settings file, other than the expected ones: none may tell them to go to the file."""
    bad = []
    for line in (run['err'] + '\n' + run['out']).splitlines():
        if '.ini' not in line and 'mml-pc' not in line:
            continue
        text = line[len('pc_game: '):] if line.startswith('pc_game: ') else line
        if text in allowed or line.startswith(('pc_game: player config: ', 'open=', 'notice=', 'shown=', 'unsaved=', 'said=', 'loaded_', 'disc=', 'pc_game: settings copied once')):
            continue
        if line.startswith('pc_game: config ') and ': invalid ' in line and line.endswith('; using default'):
            continue
        # the card's own news, of a file the program made: nothing for the player to do
        if line.startswith('pc_game: card ') and ': there is no 1.0 card ' in line and line.endswith(': made a new, empty 2.0 card beside that name'):
            continue
        bad.append(line)
    return bad


def judge(result, only=None):
    rows = Rows()
    system = result['system']
    if system == 'windows':         # one form of every path: the program joins its names with /, Windows gives \
        rows.add('windows', 'the Windows user\'s own player folder is as it was', result.get('own') == 'same', result.get('own'))
        for got in result['cases'].values():
            got['native'] = got['root']
            got['root'] = got['root'].replace('\\', '/')
            for run in got['runs'].values():
                run['out'], run['err'] = (run[k].replace('\r\n', '\n').replace('\\', '/') for k in ('out', 'err'))
    for c in cases():
        if system not in c['systems'] or (only and c['id'] not in only):
            continue
        if system == 'windows':
            c = {**c, **c['windows']}
        in_use = IN_USE[system]
        for flow in c['flows']:
            if flow == 'launcher' and system != 'linux':
                continue
            name = f"{c['id']}.{flow}"
            got = result['cases'].get(name)
            if got is None:
                rows.add(name, 'carried out', False, 'no result for this case')
                continue
            root = got['root']
            rows.add(name, 'set up', not got['errors'], '; '.join(got['errors']))
            ex = lambda text: expand(text, root)        # noqa: E731
            notice, again = ex(c['notice']), ex(c['again'])
            runs, first, end = got['runs'], got['kept'].get('first'), got['kept'].get('end')
            wanted = {'game': ['auto1', 'auto2', 'head'], 'launcher': ['launch', 'head', 'again', 'shot'], 'two': ['head', 'head2'],
                      'bypass': ['bypass', 'headless', 'bypass2']}[flow]
            missing = [r for r in wanted if r not in runs or runs[r]['why']]
            rows.add(name, 'every start ended by itself', not missing and first is not None and end is not None, f'missing or stopped: {missing}')
            if missing or first is None or end is None:
                continue
            allowed = {t for t in (notice, again, ex(c['shown_again']), ex(c['head_says'] or '')) if t}
            if flow == 'two':
                allowed.add(ex(kept('it is not a text file')))
            for r in wanted:
                bad = about_files(runs[r], root, allowed)
                if flow == 'two':       # the copy that came second may not have the card the first one holds
                    # (the line begins with whichever of the program's two card checks met the lock first)
                    bad = [line for line in bad if not (line.startswith('pc_game: setup error: ') and line.endswith(': ' + ex('@/' + CARD) + in_use)
                                                        and line.count('mml-pc') == 1)]
                rows.add(name, f'{r}: no other line sends the player to a file', not bad, bad[:2])
            if flow == 'game':
                a1, a2, head = runs['auto1'], runs['auto2'], runs['head']
                for r, a in (('auto1', a1), ('auto2', a2)):
                    if r in c['direct']:
                        rows.add(name, f'{r}: the start goes straight to the game', played(a), a['out'][-100:] + a['err'][-200:])
                    else:
                        rows.add(name, f'{r}: the start reaches the launcher, not a refusal',
                                 a['exit'] == 2 and 'launcher: SDL_Init' in a['err'] and 'setup error: player settings' not in a['err'], a['err'][-200:])
                rows.add(name, 'the first start says exactly this, once', said(a1) == ([notice] if notice else []), said(a1))
                rows.add(name, 'the second start says', said(a2) == ([again] if again else []), said(a2))
                check_head(rows, name, c, head, end, ex)
            elif flow == 'launcher':
                launch, head, again_run = runs['launch'], runs['head'], runs['again']
                rows.add(name, 'the launcher answers', fact(launch, 'result') == c['result'],
                         f"result={fact(launch, 'result')} start={fact(launch, 'start')} said={fact(launch, 'said')} " + launch['err'][-150:])
                rows.add(name, 'the launcher shows the notice above Start', fact(launch, 'shown') == notice, fact(launch, 'shown'))
                rows.add(name, 'the terminal has the same notice', said(launch) == ([notice] if notice else []), said(launch))
                press = fact(launch, 'unsaved')
                rows.add(name, 'Start that cannot save says so and the second Start plays',
                         (press or '').startswith('These settings could not be saved (') and press.endswith('). Press Start again to play without saving them.')
                         if c['unsaved'] else press == '', press)
                rows.add(name, 'the next launcher shows', fact(again_run, 'shown') == ex(c['shown_again']), fact(again_run, 'shown'))
                rows.add(name, 'the launcher was pictured', end.get('launcher.bmp', {}).get('kind') == 'picture', sorted(end)[:6])
                for key, value in c['values'].items():
                    rows.add(name, f'the launcher has the file\'s {key}', fact(launch, 'loaded_' + key) == value, fact(launch, 'loaded_' + key))
                if c['disc_status'] is not None:
                    status = fact(launch, 'disc_status')
                    rows.add(name, 'the launcher opens on the disc page with the reason',
                             (status or '').startswith('disc page: ') and len(status) > 20 and 'verified' not in status and 'Select a CHD' not in status, status)
                if c['result'] == 'Start' and not c['unsaved']:
                    # the player goes on without touching a file: the next start plays with what the launcher saved
                    rows.add(name, 'after Start the game plays from the saved settings', played(head), head['err'][-300:])
                    rows.add(name, 'the player\'s card was made', end.get(CARD, {}).get('size') == 131072, end.get(CARD))
                elif c['result'] == 'Start':
                    rows.add(name, 'nothing could be saved, and the next start says why instead of playing a disc nobody chose',
                             head['exit'] == 2 and ex(NO_DISC) in head['err'] and said(head) == [ex(c['shown_again'])], head['err'][-300:])
            elif flow == 'two':
                for r in wanted:
                    rows.add(name, f'{r}: plays, or says that the other copy has the card',
                             played(runs[r]) or (runs[r]['exit'] == 2 and in_use in runs[r]['err']), runs[r]['err'][-300:])
                rows.add(name, 'at least one copy plays', any(played(runs[r]) for r in wanted), [runs[r]['exit'] for r in wanted])
                rows.add(name, 'one of them says the notice', sum(said(runs[r]) == [ex(kept('it is not a text file'))] for r in wanted) >= 1,
                         [said(runs[r]) for r in wanted])
            else:
                for r in wanted:
                    lines = [line for line in runs[r]['err'].splitlines() if line]
                    rows.add(name, f'{r}: one line that names no file and says what to do',
                             runs[r]['exit'] == 2 and len(lines) == 1 and lines[0].startswith(NO_DISC) and '.ini' not in lines[0], lines[:2])
                rows.add(name, 'a settings file was made for the launcher to fill', end.get(INI, {}).get('kind') == 'file', sorted(end)[:6])
            for step in c['setup']:         # nothing here may write the 1.0 file
                if step.get('to') == INI10 and 'text' in step:
                    # as the setup wrote it: the Windows side puts the folder's own \\ before the name
                    text = step['text'].replace('@/', got['native'] + '\\') if system == 'windows' else ex(step['text'])
                    want = hashlib.sha256(text.encode()).hexdigest()
                    rows.add(name, 'the 1.0 file is as it was', end.get(INI10, {}).get('sha') == want, end.get(INI10, {}).get('size'))
            if c['kept_file']:
                seen = end.get(c['kept_file'], {})
                if c['kept_bytes'] == 'link':
                    rows.add(name, 'the link is kept under the other name', seen.get('kind') == 'link', seen or sorted(end)[:8])
                    continue
                want = hashlib.sha256(c['kept_bytes']).hexdigest() if c['kept_bytes'] is not None else None
                rows.add(name, 'the old file is kept, every byte', seen.get('kind') == 'file' and (want is None or seen.get('sha') == want),
                         {k: v for k, v in seen.items() if k != 'b64'} or sorted(end)[:8])
                if want is None:        # a file nobody may read: kept under its new name, still unread
                    rows.add(name, 'the kept file is the unreadable one', seen.get('unread') is not None or seen.get('size', 0) > 0, seen.get('unread'))
    return rows


def check_head(rows, name, c, head, end, ex):
    again = ex(c['again'] if c['head_says'] is None else c['head_says'])
    rows.add(name, 'the third start says', said(head) == ([again] if again else []), said(head))
    if c['plays']:
        rows.add(name, 'the game plays', played(head), (head['out'][-150:] + head['err'][-300:]))
        rows.add(name, 'the player\'s card was made', end.get(CARD, {}).get('size') == 131072, end.get(CARD))
    else:
        refusal = ex(c['refusal'] or NO_DISC)
        rows.add(name, 'without a disc the start says why', head['exit'] == 2 and refusal in head['err'], head['err'][-300:])


def table(result, only=None):
    """What the player read, case by case: the first start's lines, as they came."""
    lines = ['| Case | Start | Exit | What the player read |', '| --- | --- | --- | --- |']
    for c in cases():
        for flow in c['flows']:
            got = result['cases'].get(f"{c['id']}.{flow}")
            if got is None or (only and c['id'] not in only):
                continue
            for ident, run in got['runs'].items():
                if ident == 'shot':
                    continue
                text = [line for line in run['err'].splitlines() if line.startswith('pc_game:') and 'launcher: SDL_Init' not in line]
                text += [line for line in run['out'].splitlines() if line.startswith(('shown=', 'unsaved=', 'result=', 'disc_status=')) and not line.endswith('=')]
                shown = ' / '.join(text).replace(got['root'], '~').replace('|', '\\|') or ('plays' if played(run) else 'the launcher opens' if 'launcher: SDL_Init' in run['err'] else '')
                lines.append(f"| {c['id']}: {c['title']} | {flow} {ident} | {run['exit']} | {shown[:700]} |")
    return '\n'.join(lines) + '\n'


def verdict(rows, table_text=None, table_file=None):
    for name, check, ok, seen in rows.rows:
        print(f"start-cases: {name}: {check}: {'ok' if ok else 'FAIL'}{'' if ok and not seen else f' ({seen})'}")
    bad = [r for r in rows.rows if not r[2]]
    if table_file and table_text:
        Path(table_file).write_text(table_text)
    if not rows.rows:
        print('start-cases: FAIL (no check was made)')
        return 1
    print(f"start-cases: {'FAIL' if bad else 'PASS'} ({len(rows.rows) - len(bad)} of {len(rows.rows)} checks, {len({r[0] for r in rows.rows})} case runs)")
    return int(bool(bad))


def windows(args):
    sys.path.append(str(ROOT / 'tools/pc/win'))
    import run_remote as rr
    folder = ROOT / 'build/win/start_cases'
    folder.mkdir(parents=True, exist_ok=True)
    text = json.dumps(plan('windows', args.case), indent=0)
    plan_file = folder / 'plan.json'
    if not plan_file.is_file() or plan_file.read_text() != text:
        plan_file.write_text(text)
    wdir = rr.target(args)
    command = r'powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File bin\start_cases.ps1 -Plan plan\plan.json -Out build\start_cases.json'
    rc, log = rr.win.step('start-cases', wdir, [command], home_only=True, rerun=args.rerun,
                          inputs={'bin/pc_game.exe': args.exe, 'bin/start_cases.ps1': ROOT / 'tools/pc/win/start_cases.ps1', 'plan/plan.json': plan_file,
                                  f'disks/{rr.DISC.name}': rr.DISC},
                          outputs={'build/start_cases.json': folder / 'result.json'}, memory='2G', limit='30m')
    print('\n'.join(log))
    if rc:
        raise SetupError('the Windows side did not finish its plan')
    return json.loads((folder / 'result.json').read_text(encoding='utf-8-sig'))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='command', required=True)
    r = sub.add_parser('run')
    r.add_argument('--disc', type=Path, required=True)
    r.add_argument('--out', type=Path, required=True)
    r.add_argument('--pictures', type=Path, help='keep each case\'s picture of the launcher there (CASE.launcher.bmp)')
    w = sub.add_parser('windows')
    w.add_argument('--dir', required=True)
    w.add_argument('--exe', type=Path, default=ROOT / 'build/win/pc_game.exe')
    w.add_argument('--rerun', action='store_true')
    w.add_argument('--out', type=Path)
    j = sub.add_parser('judge')
    j.add_argument('result', type=Path)
    sub.add_parser('list')
    for p in (r, w, j):
        p.add_argument('--case', action='append', choices=[c['id'] for c in cases()])
        p.add_argument('--table', type=Path)
    args = ap.parse_args(argv)
    try:
        if args.command == 'list':
            for c in cases():
                print(f"{c['id']}: {c['title']} ({', '.join(c['systems'])}; {', '.join(c['flows'])})")
            return 0
        if args.command == 'run':
            if not args.disc.is_file():
                raise SetupError(f'{args.disc}: no disc image')
            args.out.mkdir(parents=True, exist_ok=True)
            result = linux(plan('linux', args.case)['steps'], args.disc.resolve(), args.out.resolve(), pictures=args.pictures)
            (args.out / 'result.json').write_text(json.dumps(result))
        elif args.command == 'windows':
            result = windows(args)
            if args.out:
                args.out.mkdir(parents=True, exist_ok=True)
                (args.out / 'result.json').write_text(json.dumps(result))
        else:
            result = json.loads(args.result.read_text(encoding='utf-8-sig'))
        if not isinstance(result, dict) or not isinstance(result.get('cases'), dict) or result.get('system') not in ('linux', 'windows'):
            raise SetupError('not a result of this tool')
        return verdict(judge(result, args.case), table(result, args.case), args.table)
    except (OSError, ValueError, KeyError, SetupError, subprocess.SubprocessError) as error:
        print(f'start-cases: setup error: {error}', file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
