#!/usr/bin/env python3
"""The Skip Cutscene prompt in the running game (docs/pc-skip.md, "The prompt on screen"). Default: pictures of the prompt in real scenes, as PNG in
--out. --untouched: whole routes with menus, shop, saves, fights, title and demo, the option off against on: memory and picture must be equal in
every picture shown, and the prompt may be drawn only while the skip says so. --off-traces: the option-off runs alone, their traces in --out, to
compare two builds with cmp. Needs the disc and builds pc_game. The pictures are game data: --out inside the repository is refused."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import queue
import re
import shutil
import signal
import struct
import subprocess
import sys
import tempfile
import threading
import zlib

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from pc import probe_link  # noqa: E402
from pc import skip_compare as skip  # noqa: E402
from pc.compare_guard import Guard, Refused, Side, Started  # noqa: E402

PROGRAM = ROOT / 'build/pc/skip_prompt_probe'
WRAPS = ('pc_hook_frame', 'pc_frontend_wanted', 'pc_frontend_start', 'pc_pad_sdl_init', 'pc_pad_sdl_device', 'pc_skip_start', 'pc_overlay_layer_set',
         'pc_video_set_overlay', 'pc_video_present', 'SDL_RenderPresent')
START, CROSS = '30-34:8', '4000'
HALF = f'{START},60-150:{CROSS}'
ACTED = r'(?m)^PROMPT the option is on$'
DUMMY = {'SDL_VIDEO_DRIVER': 'dummy', 'SDL_RENDER_DRIVER': 'software', 'SDL_AUDIODRIVER': 'dummy', 'MML_PC_MISSING': 'abort'}
# name: the route, the scene, what the probe is told. XBOX360 is SDL's gamepad type 2.
SHOTS = {
    'pad': ('boss-kattelox', '00/02', {'DEVICE': 'pad'}),
    'pad-letters': ('boss-kattelox', '00/02', {'DEVICE': 'pad', 'PAD': '2', 'OPTION': 'controls.button_pictures=auto'}),
    'keyboard': ('boss-kattelox', '00/02', {'DEVICE': 'key'}),
    'mouse': ('boss-kattelox', '00/02', {'DEVICE': 'mouse'}),
}


def link():
    probe_link.link('tools/pc/skip_prompt_probe.c', PROGRAM, WRAPS, [
        '-std=gnu17', '-O2', '-Wall', '-Wextra', '-Werror', '-DVERSION_PC', '-funsigned-char', '-Iinclude', '-Isrc/pc', '-Isrc/pc/runtime',
        '-Isrc/pc/game', '-Isrc/pc/sdl', '-Isrc/pc/gpu', '-Ibuild/pc/sdl3/install/include'])


def prepared(command, trace, on, told):
    """The command and the environment of a run, and its own copy of the card (None: it has none)."""
    cmd, copy = skip.playable(command), None
    if '--card1' in cmd and '--card1-scratch' not in cmd:   # a route that saves on into its card: a copy for each run
        at = cmd.index('--card1') + 1
        card = ROOT / cmd[at]
        fd, copy = tempfile.mkstemp(prefix=f'{card.stem}-prompt', suffix='.mcd', dir=card.parent)
        os.close(fd)
        shutil.copyfile(card, copy)
        cmd[at] = str(Path(copy).relative_to(ROOT))
    if 'SCENE' in told:
        at = cmd.index('--frames') + 1
        cmd[at] = str(int(cmd[at]) + 45000)                 # PROMPT_END ends it
        told.setdefault('FROM', 'scene')                    # the route's own Start and OK in earlier scenes stay the game's
    if 'OPTION' in told:
        cmd += ['--option', told.pop('OPTION')]
    if on:
        cmd.append('--skip-cutscene')
    kept = {k: v for k, v in os.environ.items() if not k.startswith('PROMPT_')}     # one left over in the shell would end a run early
    env = {**kept, **DUMMY, 'PROMPT_TRACE': str(trace), **{'PROMPT_' + k: str(v) for k, v in told.items()}}
    return cmd, env, copy


def run(command, trace, on=True, timeout=2700, **told):
    """One run; `told` goes to the probe as PROMPT_*, but for OPTION, a --option of the game's. Returns its output."""
    cmd, env, copy = prepared(command, trace, on, told)
    try:
        p = subprocess.run(cmd, cwd=ROOT, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=timeout, text=True, errors='replace')
    finally:
        if copy:
            os.unlink(copy)
    if p.returncode != 0:
        raise RuntimeError(f'exit {p.returncode}: {p.stdout[-1500:]}')
    return p.stdout


class Served:
    """Many runs of one scene from one game start: the game plays its route once and stands at the scene's first pass; each run is a fork of it there,
    told what only the scene looks at (LATER); one told SCALE, FULL or OPTION (graphics.scaling) opens a window of its own there. `folder` gets the trace of the way to the scene, which begins the trace of every run."""
    LATER = {'HOLD', 'END', 'AFTER', 'FAULT', 'SEEN', 'SHOTS', 'SHOT_AT', 'SIZE', 'DEVICE', 'PAD', 'SCALE', 'FULL', 'OPTION'}

    def __init__(self, command, folder, timeout=2700, **told):
        assert 'SCENE' in told and 'OPTION' not in told and not told.keys() & self.LATER, told
        self.way, self.timeout = folder / 'way', timeout
        cmd, env, self.copy = prepared(command, self.way, True, {**told, 'SERVE': 1})
        env['SDL_HIDAPI_LIBUSB'] = '0'                      # its two threads would be lost in a fork; no run here has a USB pad
        self.lock, self.runs, self.said, self.over = threading.Lock(), {}, [], False
        self.game = subprocess.Popen(cmd, cwd=ROOT, env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                                     errors='replace', start_new_session=True)
        self.reader = threading.Thread(target=self.read, daemon=True)
        self.reader.start()

    def read(self):
        for line in self.game.stdout:
            done = re.fullmatch(r'DONE (\d+) (\d+)\n', line)
            if done:
                self.runs[int(done[1])].put(int(done[2]))
            else:
                self.said = [*self.said[-40:], line]
        with self.lock:                                     # the game is gone, and with it the end of every run that was not told
            self.over = True
            for waiting in self.runs.values():
                waiting.put(None)

    def play(self, folder, **told):
        """A run: (its output, its rows), as `run` with the same words gives them; its trace and output are left in `folder`."""
        assert told.keys() <= self.LATER and told.get('OPTION', 'graphics.scaling=').startswith('graphics.scaling='), told
        words = [f'{k}={v}' for k, v in {**told, 'TRACE': folder / 'trace'}.items()]
        assert not any(c in word for word in words for c in '\t\n'), words
        ended = queue.Queue()
        with self.lock:
            if self.over:
                raise RuntimeError('the game is over: ' + ''.join(self.said)[-1500:])
            number = len(self.runs)
            self.runs[number] = ended
            try:
                self.game.stdin.write('\t'.join([str(number), str(folder / 'said'), *words]) + '\n')
                self.game.stdin.flush()
            except OSError as why:
                raise RuntimeError(f'the game is over: {why}: ' + ''.join(self.said)[-1500:]) from why
        try:
            status = ended.get(timeout=self.timeout)
        except queue.Empty:
            raise RuntimeError(f'no end after {self.timeout} s') from None
        if status is None:
            raise RuntimeError('the game ended before the run: ' + ''.join(self.said)[-1500:])
        text = (folder / 'said').read_text(errors='replace') if (folder / 'said').exists() else ''
        if status != 0:
            raise RuntimeError(f'exit {status}: {text[-1500:]}')
        return text, rows(self.way) + rows(folder / 'trace')

    def close(self):
        """Ends the game and whatever run is still going."""
        self.game.stdin.close()
        try:
            self.game.wait(timeout=10)
        except subprocess.TimeoutExpired:
            os.killpg(self.game.pid, signal.SIGKILL)
            self.game.wait()
        self.reader.join()
        if self.copy:
            os.unlink(self.copy)


def rows(trace):
    """The pictures of a run: for each a dict; `t` is the vblank of the scene, None before it. A line that does not parse is an error."""
    if Path(trace).is_char_device():                        # /dev/full of the tests: reading it never ends and takes all the memory
        raise RuntimeError(f'{trace} is a device, no trace')
    out = []
    for line in Path(trace).read_text().splitlines():
        head = re.fullmatch(r'(\d+) ([01]) (\d+) (scene=.*)', line)
        fields = [f.split('=', 1) for f in head[4].split(' ')]
        row = {k: v for k, v in fields if k not in ('box', 'letters')}
        out.append({'pass': int(head[1]), 't': int(head[3]) if head[2] == '1' else None, 'scene': int(row['scene']), 'play': int(row['play']),
                    'show': int(row['show']), 'unseen': row['unseen'] == '1', 'asks': row['asks'] == '1',
                    'progress': float(row['progress']), 'ram': row['ram'], 'picture': row['picture'],
                    'drawn': tuple(map(float, row['drawn'].split(','))) if 'drawn' in row else None, 'ring': float(row.get('ring', 0)),
                    'pad': row.get('picture_of_button') == '1', 'text': row.get('text', '').split('|')[:-1],
                    'boxes': [tuple(map(int, v.split(','))) for k, v in fields if k == 'box'],
                    'letters': [tuple(map(int, v.split(','))) for k, v in fields if k == 'letters']})
    return out


def faults(trace):
    """What is wrong with the prompt in a run, for whatever its script did: a list of lines, empty when all is well."""
    out, boxes = [], []
    for r in trace:
        boxes = ([r['boxes']] + boxes)[:3]                  # the picture on show is up to two passes old
        where = f'pass {r["pass"]} t={r["t"]}'
        if (r['drawn'] is not None) != (r['show'] != 0 and r['scene'] >= 0):
            out.append(f'{where}: ' + ('not drawn' if not r['drawn'] else 'drawn while the skip is hidden' if not r['show'] else 'drawn outside a scene'))
        elif r['drawn']:
            if abs(r['ring'] - r['progress']) > 1e-4:
                out.append(f'{where}: ring {r["ring"]} of {r["progress"]}')
            top, bottom, _ = r['drawn']
            if not r['unseen'] and any(top < b[1] and bottom > b[0] for seen in boxes for b in seen):
                out.append(f'{where}: over a text box')
            if not r['unseen'] and any(top < b and bottom > a for a, b in r['letters']):    # as the GPU drew them
                out.append(f'{where}: over the letters in rows {r["letters"]}')
    return out


def spans(script, mask):
    """From when until when a button of `mask` is down in a HOLD script: vertical blanks of the scene, joined where they meet."""
    out = []
    for a, b, held in sorted((int(a), int(b), int(m, 16)) for a, b, m in re.findall(r'(\d+)-(\d+):([0-9a-f]+)', script)):
        if held & mask and out and a <= out[-1][1]:
            out[-1][1] = max(b, out[-1][1])
        elif held & mask:
            out.append([a, b])
    return out


def promises(trace, script):
    """What a player is told against what their buttons do, from the script alone (180 vertical blanks of OK skip, 300 without it end the prompt):
    the ring in every picture, the beginning of every skip, the end of every prompt. Returns the faults and how often each was looked at."""
    out, looked = [], {'ring': 0, 'skip': 0, 'end': 0}
    ok, start = spans(script, 0x4000), spans(script, 8)
    before, came, last = None, 0, 0                         # the picture before; the prompt came up; the last thing that keeps it up
    for r in trace:
        if r['t'] is None:
            continue
        t, shown = r['t'], r['drawn'] is not None and r['show'] == 1
        slack = 3 + (t - before['t'] if before else 0)      # the pad is read once a pass, and a picture is a pass old at most
        was = before is not None and before['drawn'] is not None and before['show'] == 1
        if shown and not was:
            came = last = t
            if not any(a <= t <= a + slack + 2 for a, _ in start):
                out.append(f't={t}: a prompt without Start')
        now = next(([a, b] for a, b in ok if a <= t < b), None)
        if shown:
            last = max([last, *(a for a, _ in start if a <= t), *(b for a, b in ok if b <= t and (b - a >= 30 or a <= came))])
            edge = any(abs(a - came) <= slack + 2 and a <= t <= b + slack for a, b in ok) or any(b <= t <= b + slack for _, b in ok)
            if not now and not edge and t - last > 300 + slack:
                out.append(f't={t}: still up, the last button was at {last}')
            if not edge:                                    # just let go, or pressed as the prompt came: either reading is right
                want = (t - now[0]) / 180 if now and now[0] > came else 0
                looked['ring'] += 1
                if abs(r['ring'] - want) > slack / 180:
                    out.append(f't={t}: the ring says {r["ring"]}, the buttons {want:.3f}')
        if was and not shown and r['show'] == 0 and r['scene'] >= 0 and r['play'] == 3 and not r['asks']:
            looked['end'] += 1
            if t - last < 300 - slack:
                out.append(f't={t}: gone too early, the last button was at {last}')
        if r['show'] == 2 and was:
            looked['skip'] += 1
            if not any(180 <= t - a <= 180 + slack + 3 and t <= b + slack for a, b in ok):
                out.append(f't={t}: a skip nobody held OK for')
        before = r
    return out, looked


def not_taken(folder, asked):
    """The vertical blanks asked for without a picture of their own, at them or up to 4 later: a list of lines."""
    have = [int(p.name.split('-')[0]) for p in folder.glob('*-prompt.ppm')]
    return [f'no picture at {t}' for t in asked if not any(t <= h <= t + 4 for h in have)]


def to_png(ppm, png):
    data = ppm.read_bytes()
    head = re.match(rb'P6\n(\d+) (\d+)\n255\n', data)
    w, h, body = int(head[1]), int(head[2]), data[head.end():]

    def chunk(tag, value):
        return struct.pack('>I', len(value)) + tag + value + struct.pack('>I', zlib.crc32(tag + value))

    lines = b''.join(b'\0' + body[y * w * 3:(y + 1) * w * 3] for y in range(h))
    png.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(lines))
                    + chunk(b'IEND', b''))


def side(trace, began, log, on, frames):
    """(a run for the guard: memory and picture of each row, its rows). It has to have ended at the --frames of its command, by the game's own line and by the
    last picture's pass (they count from 0), and to have every picture the probe says it wrote."""
    seen = rows(trace) if trace.is_file() else []
    told = re.findall(r'^pc_game: frames (\d+) reached$', log, re.M)
    wrote = re.findall(r'^PROMPT pictures (\d+)$', log, re.M)
    end = seen[-1]['pass'] + 1 if seen and told == [str(frames)] else None
    return Side('on' if on else 'off', [(r['ram'], r['picture']) for r in seen], program=PROGRAM, how=('--skip-cutscene',) if on else (), log=log, output=trace, began=began,
                expect=int(wrote[0]) if len(wrote) == 1 else -1, end=(end, frames)), seen


def compare(off, on, guard, name):
    """(verdict, detail) of one route, from what side() gives; the guard refuses runs that cannot be compared or are not whole. PROMPT: equal up to the first picture with the prompt, which a Start press of the route's own brought up."""
    try:
        guard.pair(name, off[0], on[0], same_program='the option is what differs', same_output='the option may change nothing', acted=ACTED)
    except Refused as why:
        return 'FINDING', str(why)
    off, on = off[1], on[1]
    bad = faults(on) + (['the prompt is drawn with the option off'] if any(r['drawn'] for r in off) else [])
    if bad:
        return 'FINDING', '; '.join(bad[:3])
    same = [(a['ram'], a['picture']) == (b['ram'], b['picture']) for a, b in zip(off, on)]
    first = same.index(False) if False in same else None
    prompt = next((i for i, r in enumerate(on) if r['drawn']), None)
    told = f'{len(off)} and {len(on)} pictures, {sum(r["drawn"] is not None for r in on)} with the prompt'
    if first is None:
        return 'PASS', told
    guard.only(name, first)
    # the press that brings the prompt up is kept from the game a pass or two before the first picture with the prompt
    return ('PROMPT' if prompt is not None and prompt <= first + 3 else 'FINDING'), f'{told}; the first difference is picture {first}, the first prompt {prompt}'


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--out', type=Path, help='the folder for the pictures or traces, outside the repository')
    ap.add_argument('--scene', action='append', metavar='MILESTONE:STAGE/MODE', help='pictures of these scenes, with a gamepad; repeatable')
    ap.add_argument('--at', default='45,100,150', help='the vertical blanks of the scene to take (default %(default)s: empty, filling, half)')
    ap.add_argument('--untouched', nargs='*', metavar='MILESTONE', help="skip_compare.py's routes, or the ones named")
    ap.add_argument('--off-traces', nargs='*', metavar='MILESTONE', help='likewise')
    ap.add_argument('--jobs', type=int, default=8)
    ap.add_argument('--timeout', type=float, default=1800)
    a = ap.parse_args(argv)
    asked = [int(t) for t in a.at.split(',')]
    routes = a.untouched if a.untouched is not None else a.off_traces
    if a.untouched is None and a.out is None:
        ap.error('--out is needed')
    if a.out is not None:
        a.out = a.out.resolve()
        if a.out.is_relative_to(ROOT):
            ap.error('--out: outside the repository')
        a.out.mkdir(parents=True, exist_ok=True)
    known = dict(skip.UNTOUCHED)
    if routes is not None and set(routes) - set(known):
        ap.error('not in the list: ' + ' '.join(sorted(set(routes) - set(known))))
    link()
    with tempfile.TemporaryDirectory(dir=ROOT / 'build/pc') as scratch, ThreadPoolExecutor(max_workers=a.jobs) as pool:
        scratch = Path(scratch)
        if routes is None:
            shots = SHOTS if not a.scene else {s.replace(':', '-').replace('/', ''): (*s.split(':'), {'DEVICE': 'pad'}) for s in a.scene}
            commands = skip.prepare([route for route, _, _ in shots.values()], a.jobs, a.timeout, PROGRAM)[3]

            def take(item):
                name, (route, scene, told) = item
                folder = scratch / name
                folder.mkdir()
                try:
                    run(commands[route], folder / 'trace', timeout=a.timeout, **{'SCENE': scene, 'HOLD': HALF, 'SHOTS': folder, 'SHOT_AT': a.at,
                                                                             'END': max(asked) + 5, 'SCALE': 3, 'QUICK': 1, **told})
                except (RuntimeError, subprocess.TimeoutExpired) as why:
                    return name, [str(why)[-300:]]
                for ppm in folder.glob('*-prompt.ppm'):
                    to_png(ppm, a.out / f'{name}-{ppm.name.split("-")[0]}.png')
                return name, not_taken(folder, asked) + faults(rows(folder / 'trace'))
            results = [('PASS' if not bad else 'FINDING', name, '; '.join(bad[:3])) for name, bad in pool.map(take, shots.items())]
        else:
            names = [name for name in known if not routes or name in routes]
            commands = skip.prepare(names, a.jobs, a.timeout, PROGRAM)[3]
            arms = [(name, on) for name in names for on in ((False, True) if a.untouched is not None else (False,))]

            def play(arm):
                name, on = arm
                trace = (a.out if a.untouched is None else scratch) / f'{name}-{int(on)}'
                began = Started(trace)
                try:
                    log = run(commands[name], trace, on, a.timeout, FROM='walk' if known[name] == 'play' else '')
                except (RuntimeError, subprocess.TimeoutExpired) as why:
                    return str(why)[-300:]
                cmd = commands[name]
                return side(trace, began, log, on, int(cmd[cmd.index('--frames') + 1]))
            guard = Guard('skip_prompt', 'pictures')
            runs = dict(zip(arms, pool.map(play, arms)))
            results = []
            for name in names:
                wrong = [runs[arm] for arm in arms if arm[0] == name and isinstance(runs[arm], str)]
                if wrong:
                    verdict = 'UNKNOWN', wrong[0]
                elif a.untouched is not None:
                    verdict = compare(runs[name, False], runs[name, True], guard, name)
                else:
                    verdict = 'PASS', 'traced'
                    try:
                        guard.whole(runs[name, False][0])
                    except Refused as why:
                        verdict = 'FINDING', str(why)
                results.append((verdict[0], name, verdict[1]))
            if a.untouched is not None:
                try:
                    print(guard.done(names), flush=True)
                except Refused as why:
                    results.append(('FINDING', 'all routes', str(why)))
    for verdict, name, detail in results:
        print(f'skip_prompt: {verdict} {name}: {detail}', flush=True)
    return int(any(verdict not in ('PASS', 'PROMPT') for verdict, _, _ in results))


if __name__ == '__main__':
    sys.exit(main())
